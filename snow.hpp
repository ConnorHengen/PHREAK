// A metre of snow plus a one-texel apron for central differences.
namespace powder {
#include "engine/snow_volume.hpp"
constexpr int R = 64, S = R + 2;
// Duplicate boundary vertices so both sides of a metre seam receive
// exactly the same swept contact, including the displaced shoulder.
constexpr int cuts = 16;
struct Tile {
  float bed[cuts+1][cuts+1]{};
  bool disturbed=false;
  float pathDepth(float xWorld,float zWorld) const {
    float u=(xWorld-x)*cuts,v=(zWorld-z)*cuts;
    int i=clamp(int(u),0,cuts-1),j=clamp(int(v),0,cuts-1);
    auto line=[&](int row){
      auto &h=bed[row];
      return h[i]+(h[i+1]-h[i])*(u-i);
    };
    return line(j)+(line(j+1)-line(j))*(v-j);
  }
  SnowVolume volume;
  int x, z, level = -1;
  float height, slope;
  unsigned stamp;
  signed char relief[S * S]{};
  signed char nx[S * S]{}, nz[S * S]{};
  void imprint(V p, float angle, int side, float strength) {
    float c = cos(angle), s = sin(angle);
    if(divide::active())volume.compact(p.x-x,p.z-z,c,s,strength);
    for (int j = 0; j < S; j++)
      for (int i = 0; i < S; i++) {
        float dx = x + (i - .5f) / R - p.x, dz = z + (j - .5f) / R - p.z;
        float u = (dx * c - dz * s) / .20f, v = (dx * s + dz * c) / .39f;
        float toe = clamp(v, -.24f, .21f);
        float width = 1.12f - .24f * v + .15f * cos(12 * v);
        float r = sqrt(u * u * width * width + 4 * (v - toe) * (v - toe));
        if (r > .86f)
          continue;
        float pressure = clamp((.55f - r) * 6, 0.f, 1.f) * .52f;
        if (abs(u) < .5f && abs(v) < .5f) {
          auto a =
              treadMap + 4 * (clamp(int((.5f - v) * 128), 0, 127) * 128 +
                              64 * side + clamp(int((u + .5f) * 64), 0, 63));
          pressure += max(0.f, (127 - a[3]) / 190.f);
        }
        auto &h = relief[j * S + i];
        if (pressure > 0)
          h = max(-120, int(h - pressure * strength));
        else if (h >= 0)
          h = min(25, int(h + strength * .085f * (.86f - r) * 3));
      }
    for (int j = 1; j <= R; j++)
      for (int i = 1; i <= R; i++) {
        int k = j * S + i;
        nx[k] = clamp(relief[k - 1] - relief[k + 1], -127, 127);
        nz[k] = clamp(relief[k - S] - relief[k + S], -127, 127);
      }
  }
};
Tile tiles[512], *active;
unsigned serial;
float coating=0,falling=0;
// Integrate snowfall independently of rendering. Amortize settlement across
// the cache so a blizzard never rewrites all 512 snow volumes on one frame.
void settleWeather(float dt,float storm,bool exposed) {
  coating=clamp(coating+dt*(exposed?.016f*storm:-.094f),0.f,1.f);
  falling+=dt*(.45f+storm*.65f);
  constexpr float interval=2.f/512;
  static unsigned cursor=0;
  while(falling>=interval){
    falling-=interval;
    Tile &t=tiles[cursor++%512];
    if(t.level<0)continue;
    bool live=false;
    for(auto &row:t.bed)for(float &h:row){
      h*=.954f;
      live|=abs(h)>.012f;
    }
    for(int k=0;k<S*S;++k){
      t.relief[k]=int(t.relief[k]*.966f);
      t.nx[k]=int(t.nx[k]*.966f);
      t.nz[k]=int(t.nz[k]*.966f);
      live|=t.relief[k]!=0;
    }
    for(auto &row:t.volume.surface)for(float &h:row)h*=.95f;
    if(!live)t.level=-1;
  }
}
// Optional save trailer. Only the long-lived furrows need to survive a
// checkpoint. Keep the resolution of the displacement grid at tile borders.
void saveTracks(ostream &out){
  out.write("SN01",4);
  unsigned char frost=(unsigned char)(coating*255);
  out.put(char(frost));
  for(auto &t:tiles)if(t.level==g.level && t.disturbed){
    out.write((char*)&t.x,sizeof t.x);
    out.write((char*)&t.z,sizeof t.z);
    for(auto &row:t.bed)for(float h:row)out.put(char(int(h*120)+64));
  }
}
void loadTracks(istream &in){
  char magic[4];
  if(!in.read(magic,4) || string(magic,4)!="SN01")return;
  int frost=in.get();
  if(frost<0)return;
  coating=frost/255.f;
  for(auto &t:tiles){
    int x,z;
    if(!in.read((char*)&x,sizeof x)||!in.read((char*)&z,sizeof z))break;
    if(x<0||x>10000||z<0||z>10000)return;
    t={};
    for(auto &row:t.bed)for(float &h:row){
      int v=in.get();
      if(v<0)return;
      h=clamp((v-64)/120.f,-.25f,.9f);
    }
    t.x=x;t.z=z;t.disturbed=true;t.level=g.level;t.stamp=++serial;
  }
}
void clear() {
  coating=falling=0;
  for (auto &t : tiles)
    t.level = -1;
}
template<class Apply>
void visit(V p, float slope, float radius, Apply apply) {
  for (int z = int(floor(p.z - radius)); z <= floor(p.z + radius); z++)
    for (int x = int(floor(p.x - radius)); x <= floor(p.x + radius); x++) {
      float y = p.y + slope * (z - p.z);
      Tile *best = tiles;
      for (auto &t : tiles) {
        if (t.level == g.level && t.x == x && t.z == z &&
            (divide::active() || abs(t.height - y) < .09f)) {
          best = &t;
          break;
        }
        if (t.level < 0 || t.stamp < best->stamp)
          best = &t;
      }
      if (best->level != g.level || best->x != x || best->z != z ||
          (!divide::active() && abs(best->height - y) >= .09f)) {
        *best = {};
        best->level = g.level;
        best->x = x;
        best->z = z;
        best->height = y;
        best->slope = slope;
      }
      best->stamp = ++serial;
      apply(*best);
    }
}
void press(V p, float angle, int side, float slope, float strength) {
  visit(p,slope,.37f,[&](Tile &t){t.imprint(p, angle, side, strength);});
}
// Sweep the entire path, independently of footfall events. Positive values
// are compressed depth fractions. Negative values bank powder at the edges.
void plough(V a,V b,float radius) {
  V d=b-a;
  d.y=0;
  float distance2=d.dot(d);
  if(distance2>1.f)return; // teleports and respawns
  float span=radius+.23f;
  visit((a+b)*.5f,0,span+.5f*sqrt(distance2),[&](Tile &tile){
    int x0=max(0,int(floor((min(a.x,b.x)-span-tile.x)*cuts)));
    int x1=min(cuts,int(ceil((max(a.x,b.x)+span-tile.x)*cuts)));
    int z0=max(0,int(floor((min(a.z,b.z)-span-tile.z)*cuts)));
    int z1=min(cuts,int(ceil((max(a.z,b.z)+span-tile.z)*cuts)));
    for(int j=z0;j<=z1;j++)for(int i=x0;i<=x1;i++){
      V q={tile.x+float(i)/cuts-a.x,0,tile.z+float(j)/cuts-a.z};
      float t=clamp(q.dot(d)/max(distance2,.000001f),0.f,1.f);
      float r=(q-d*t).len();
      // Wind-packed clumps break up the edge. Use global sample positions
      // so the shape stays fixed when the walker turns or backtracks.
      float x=tile.x+float(i)/cuts,z=tile.z+float(j)/cuts;
      r+=.017f*sin(x*16+z*8)+.012f*sin(z*23-x*6);
      if(r>=span)continue;
      float &value=tile.bed[j][i];
      float u=clamp((r-radius+.10f)/.18f,0.f,1.f);
      float pressure=(.73f+.065f*sin(x*11-z*5))*(1-u*u*(3-2*u));
      if(pressure>0)value=max(value,pressure);
      else if(value<=0)value=min(value,-.23f*sin(pi*(r-radius-.08f)/.15f));
      tile.disturbed=true;
    }
  });
}
bool sample(float u, float v, float &coverage, float &light, const Tile *tile) {
  int k = (1 + clamp(int((1 - v) * R), 0, R - 1)) * S + 1 +
          clamp(int(u * R), 0, R - 1);
  auto &t = *tile;
  int h = t.relief[k], x = t.nx[k], z = t.nz[k];
  if (!h && !x && !z)
    return false;
  coverage = min(.96f, (abs(h) + abs(x) + abs(z)) * .041f);
  light = clamp(1.f + h * .004f +
                    V{float(x), 46, float(z)}.unit().dot(V{-.4f, 0, .27f}),
                .25f, 1.53f);
  return true;
}
// Index only the visible mountain patch before dispatching raster workers.
// The simulation owns the tiles. Readers never mutate them.
Tile *patch[128][128]{};
bool deep() {
  return divide::active() || (!g.cave.active && (range3d::active(g.p) || g.level == 1 || g.level == 5 || g.level == 6 ||
                            g.level == 8 || g.level == 3));
}
void indexTiles() {
  for (auto &row : patch)
    fill_n(row, 128, nullptr);
  for (auto &t : tiles)
    if (t.level == g.level && abs(t.x - cam.x) < 61 && abs(t.z - cam.z) < 61)
      patch[t.x & 127][t.z & 127] = &t;
}
Tile *lookup(float x, float z) {
  int i = int(floor(x)), j = int(floor(z));
  auto t = patch[i & 127][j & 127];
  return t && t->level == g.level && t->x == i && t->z == j ? t : nullptr;
}
float sink(float x, float z) {
  Tile *t = lookup(x, z);
  if (!t)
    return 0;
  int a = 1 + clamp(int((x - t->x) * R), 0, R - 1),
      b = 1 + clamp(int((z - t->z) * R), 0, R - 1);
  if(divide::active()){
    float path=t->pathDepth(x,z);
    float boot=2.5f*t->volume.compression(x-t->x,z-t->z)-t->relief[b*S+a]/300.f;
    return clamp(path+boot*(1-max(0.f,path)),-.3f,.97f);
  }
  return clamp(-t->relief[b * S + a] / 90.f, 0.f, 1.f);
}
float depthAt(V p) {
  float base = g.level == 1 ? .23f : g.level == 3 ? .46f : .34f;
  if(divide::active()){
    float drift=.075f*sin(p.x*.42f+p.z*.24f)+.06f*sin(p.z*.79f-p.x*.17f);
    return .385f+drift+.18f*clamp((p.z-300)/1600,0.f,1.f);
  }
  return base * (.88f + .27f * sin(p.x * .78f + p.z * .41f) +
                 .19f * sin(p.z * 1.18f - p.x * .4f));
}
} // namespace powder
