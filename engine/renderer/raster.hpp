struct Point {
  V p;
  float u, v;
  V normal{};
};
int id;
bool playing = false;
bool viewmodel, marking, fittingRoom;
U mountainSky[N];
#include "snow.hpp"
V cameraAxis, rightAxis, upAxis;
U blurred[65536];
U detail[65536];
bool alienStain = false;
bool drawingCabin = false;
bool crtGlass(float u, int y) {
  float dx = max(0.f, abs(125 * u + 1 - 59) - 36),
        dy = max(0.f, abs(y - 42.f) - 24);
  return dx * dx + dy * dy < 16;
}
#include "engine/renderer/scene.hpp"
float ground(V);
bool valid(V);
#include "engine/renderer/lighting.hpp"
#include "jobs.hpp"
#include "optics.hpp"
struct BatchFace {
  Point a, b, c;
  int t, id;
  V norm;
  float light;
  unsigned tag;
  bool drawingCabin, marking, alienStain;
  powder::Tile *snow;
};
// Conservative, current-frame tile depth. Only fully covered tiles can
// occlude a later triangle. Near-plane clipping happens before this pass.
namespace tiles {
constexpr int side = 8, cols = W / side, rows = (H + side - 1) / side;
float depthMin[cols * rows];
unsigned hidden = 0;
void reset() {
  fill_n(depthMin, cols * rows, 0.f);
  hidden = 0;
}
bool reject(const BatchFace &f) {
  V a = f.a.p, b = f.b.p, c = f.c.p;
  int x0 = max(0, int(min({a.x, b.x, c.x})) / side),
      x1 = min(cols - 1, int(max({a.x, b.x, c.x})) / side);
  int y0 = max(0, int(min({a.y, b.y, c.y})) / side),
      y1 = min(rows - 1, int(max({a.y, b.y, c.y})) / side);
  float closest = max({a.z, b.z, c.z}) * 1.001f;
  bool covered = true;
  for (int y = y0; y <= y1 && covered; y++)
    for (int x = x0; x <= x1; x++)
      if (depthMin[y * cols + x] < closest) {
        covered = false;
        break;
      }
  if (covered) {
    ++hidden;
    return true;
  }
  if (x1 - x0 < 2 || y1 - y0 < 2 || f.marking || f.id != 0 ||
      unsigned(f.t) >= 256 || !gpu::enabled[f.t] || (f.t >= 44 && f.t <= 47) ||
      f.t == 200 || f.t == 201)
    return false;
  V d = b - a, e = c - a;
  float det = d.x * e.y - d.y * e.x;
  if (abs(det) < 1.f)
    return false;
  float inv = 1.f / det;
  // Worst barycentric coordinates over the tile, using affine gradients.
  float rx = 4.f * (abs(e.y) + abs(e.x)) * abs(inv);
  float ry = 4.f * (abs(d.x) + abs(d.y)) * abs(inv);
  float rz = 4.f * (abs(e.y - d.y) + abs(d.x - e.x)) * abs(inv);
  float dz =
      abs((d.z * e.y - e.z * d.y) * inv) + abs((e.z * d.x - d.z * e.x) * inv);
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++) {
      float dx = x * side + 3.5f - a.x, dy = y * side + 3.5f - a.y;
      float u = (dx * e.y - dy * e.x) * inv, v = (dy * d.x - dx * d.y) * inv;
      if (u > rx && v > ry && 1 - u - v > rz) {
        float &z = depthMin[y * cols + x];
        z = max(z, (a.z + d.z * u + e.z * v - 4.f * dz) * .999f);
      }
    }
  return false;
}
} // namespace tiles
constexpr int bandRows = 18;
vector<BatchFace> bands[(H + bandRows - 1) / bandRows];
bool collect = false;
// A depth-only pass avoids material evaluation behind opaque surfaces.
// No cutouts, glass, water or decals can contribute to this bound.
float opaqueLimit[N];
template <bool prepass = false, bool checkLimit = false>
void rasterBand(const BatchFace &face, int low, int high);
void flushBands() {
  collect = false;
  gpu::jobs().run(unsigned(size(bands)), [](unsigned j) {
    int low = j * bandRows, high = min(H, low + bandRows) - 1;
    fill(opaqueLimit + low * W, opaqueLimit + (high + 1) * W, 0.f);
    for (const auto &f : bands[j])
      if (!f.marking && unsigned(f.t) < 256 && gpu::enabled[f.t] &&
          f.t != 200 && f.t != 201)
        rasterBand<true>(f, low, high);
    for (const auto &f : bands[j])
      rasterBand<false, true>(f, low, high);
    bands[j].clear();
  });
}
void raster(Point a, Point b, Point c, int t, float light, V norm) {
  auto project = [](Point q) {
    float w = 1 / q.p.z;
    return Point{
        {400 + lens * q.p.x * w, 225 - lens * q.p.y * w, w}, q.u * w, q.v * w, q.normal*w};
  };
  a = project(a);
  b = project(b);
  c = project(c);
  BatchFace f{a,
              b,
              c,
              t,
              id,
              norm,
              light,
              gpu::current,
              drawingCabin,
              marking,
              alienStain,
              powder::active};
  if (!collect) {
    rasterBand(f, 0, H - 1);
    return;
  }
  if (tiles::reject(f))
    return;
  int first = max(0, int(min({a.p.y, b.p.y, c.p.y})));
  int last = min(H - 1, int(max({a.p.y, b.p.y, c.p.y})));
  if (last < first)
    return;
  for (int j = first / bandRows; j <= last / bandRows; j++)
    bands[j].push_back(f);
}
template <bool prepass, bool checkLimit>
void rasterBand(const BatchFace &face, int low, int high) {
  const auto &[a, b, c, t, id, norm, light, tag, drawingCabin, marking,
               alienStain, snow] = face;
  V p = a.p, d = b.p - p, e = c.p - p;
  float den = d.x * e.y - d.y * e.x;
  if (abs(den) < .001f)
    return;
  int left = max(0, int(min({p.x, b.p.x, c.p.x}))),
      right = min(W - 1, int(max({p.x, b.p.x, c.p.x})));
  int top = max(0, int(min({p.y, b.p.y, c.p.y}))),
      bottom = min(H - 1, int(max({p.y, b.p.y, c.p.y})));
  const bool smooth = a.normal.dot(a.normal)>0;
  const float fogDensity = gpu::frame.constants.projection.w;
  bool exterior = fogDensity > .0004f || fogDensity < .0003f;
  for (int y = max(top, low); y <= min(bottom, high); y++) {
    int x0 = left, x1 = right;
    if (right - left > 16) {
      float lo = float(right), hi = float(left);
      auto intersect = [&](V q, V r) {
        if (y < min(q.y, r.y) || y > max(q.y, r.y) || q.y == r.y)
          return;
        float x = q.x + (r.x - q.x) * ((y - q.y) / (r.y - q.y));
        lo = min(lo, x);
        hi = max(hi, x);
      };
      intersect(a.p, b.p);
      intersect(b.p, c.p);
      intersect(c.p, a.p);
      if (lo <= hi) {
        x0 = max(x0, int(lo) - 1);
        x1 = min(x1, int(hi) + 1);
      }
    }
    for (int x = x0; x <= x1; x++) {
      float i = ((x - p.x) * e.y - (y - p.y) * e.x) / den,
            j = ((y - p.y) * d.x - (x - p.x) * d.y) / den, k = 1 - i - j;
      if (min({i, j, k}) < -.00001f)
        continue;
      int index = x + y * W;
      float w = p.z * k + b.p.z * i + c.p.z * j;
      if constexpr (prepass) {
        opaqueLimit[index] = max(opaqueLimit[index], w);
        continue;
      }
      if constexpr (checkLimit) {
        if (w * 1.00001f < opaqueLimit[index])
          continue;
      }
      if (w <= depth[index])
        continue;
      float z = 1 / w, u = (a.u * k + b.u * i + c.u * j) * z,
            v = (a.v * k + b.v * i + c.v * j) * z;
      int tx = t % 4 * 64 + 2 + int((u - floor(u)) * 60),
          ty = t / 4 * 64 + 2 + int((v - floor(v)) * 60);
      float intensity = light, coverage = 1, shellGloss = 0;
      U color =
          t >= 16 ? 0 : (z > 6 && t == 5 ? blurred : atlas)[ty * 256 + tx];
      if(t>=274 && t<277){
        color=complexions[(1+int(126*(v-floor(v))))*384+(t-274)*128+1+int(126*(u-floor(u)))];
      }else if(t>=258 && t<274){
        int slot=t-258;
        color=textiles[(slot/4*128+2+int(124*(v-floor(v))))*512+slot%4*128+2+int(124*(u-floor(u)))];
      }else if(t>=26 && t<=31){
        int tile=t-26;
        int sx=tile%3*128+1+int(126*(u-floor(u)));
        int sy=tile/3*128+1+int(126*(v-floor(v)));
        color=portraitTiles[sy*384+sx];
      } else if (t==254 || t==255) {
        int offset=optics::fieldOffset(t,u,v);
        auto c=fieldMaps[0]+offset;
        color=rgb(c[0],c[1],c[2]);
      } else if (t >= 156 && t <= 159) {
        int tx = int(512 * (u - floor(u))), ty = int(128 * (v - floor(v)));
        color = trimSheet[((t - 156) * 128 + ty) * 512 + tx];
      } else if (t >= 250 && t <= 253) {
        // Tiled, streaked guard hairs, dark skin, packed snow and blue ice.
        int a = int((u - floor(u)) * 128), b = int((v - floor(v)) * 128);
        int grain = int((unsigned(a + b * 128) * 2654435761u) >> 28);
        if (t < 252) {
          int tuft = ((a + b / 12) * 73 % 47) - 23;
          int f = grain + tuft - b / 6;
          color = t == 250 ? rgb(217 + f, 227 + f, 241 + f)
                           : rgb(44 + f, 53 + f, 72 + f);
        } else {
          int k = arctic[(b / 2) * 256 + a / 2] & 255;
          float seam =
              abs(sin(u * 13 + sin(v * 4 + u * 2) + .75f * sin(11 * v + u)));
          int glow = grain + k / 4 + (t == 253 && seam < .035f ? 16 : 0);
          color = t == 252 ? rgb(116 + glow, 149 + glow, 181 + glow)
                           : rgb(9 + glow, 54 + glow, 104 + glow);
        }
      } else if (t >= 234 && t < 250) {
        int tile = t - 234;
        color = fabric[(tile / 4 * 128 + 3 + int(122 * (v - floor(v)))) * 512 +
                       tile % 4 * 128 + 3 + int(122 * (u - floor(u)))];
      } else if (t >= 230 && t <= 233) {
        int tile = t - 230;
        color =
            utility[(128 * (tile / 2) + 2 + int(124 * (v - floor(v)))) * 256 +
                    128 * (tile % 2) + 2 + int(124 * (u - floor(u)))];
      } else if(t==229 || t==256 || t==257){
        int sx=int(123*(u-floor(u))), sy=123-int(123*(v-floor(v)));
        int frame=int(clockTime*8)%51;
        if(t==256)color=equipment[(13+sy*54/123)*256+145+sx*77/123];
        else if(t==257)color=rgb(14,21,30);
        else if(frame>=48){
          unsigned n=(sx+sy*127u+int(clockTime*35)*17011u)*2654435761u;
          int l=36+((n^(n>>11))&127);
          color=rgb(l,l,l+8);
        }else{
          color=retail[1][(frame%8/4*128+sy+2)*512+frame%4*128+sx+2];
          intensity=sy%3 ? 1.18f : .89f;
        }
      } else if (t >= 226 && t <= 228)
        color = cashAtlas[128 * ((t - 226) * 64 + int(63 * (v - floor(v)))) +
                          int(127 * (u - floor(u)))];
      else if (t == 225)
        color = deck[192 + int(63 * (u - floor(u))) +
                     256 * int(63 * (v - floor(v)))];
      else if (t == 224)
        color = 0xff94faff;
      else if (t >= 160 && t < 224) {
        int slot = (t - 160) % 16;
        int x = 2 + int((u - floor(u)) * 123),
            y = 2 + int((v - floor(v)) * 123);
        color = retail[(t - 160) / 16]
                      [(slot / 4 * 128 + y) * 512 + slot % 4 * 128 + x];
        if ((t == 200 || t == 201) && ((color >> 8) & 255) < 42)
          continue;
        // Replace the manufacturer's suggested price with the plaza flat rate.
        if ((t == 168 || t == 169) && x >= 99 && x < 121 && y >= 45 && y < 61) {
          int digit = (x - 99) / 10;
          int ch = digit == 0 ? '$' : '1';
          bool ink = digit < 2 && y >= 47 && y < 59 &&
                     glyphs[(ch / 16 * 12 + y - 47) * 192 + ch % 16 * 12 +
                            (x - 99) % 10];
          color = ink ? 0xff80ff86 : 0xff112224;
        }
        if (t >= 176 && t < 184 && y % 3 == 0)
          intensity *= .78f;
      } else if (t == 154 || t == 155) {
        auto hit = g.glassHit[t - 154];
        int gx = clamp(128 + int(u * 127) - hit.x, 0, 255);
        int gy = clamp(128 + int(v * 127) - hit.y, 0, 255);
        color = fractureMap[gy * 256 + gx];
      } else if (t == 153) {
        // World coordinates keep ripples continuous across slide panels and fan
        // caps.
        V point = cam + (cameraAxis + rightAxis * ((x - 400) / lens) +
                         upAxis * ((225 - y) / lens)) *
                            z;
        float a = point.x + .43f * point.z, b = point.z + 1.27f * point.y;
        float wave =
            sin(a * 3.7f + clockTime * 1.95f + sin(b * 2 + clockTime)) * .58f +
            sin(b * 5.4f - a * 1.9f - clockTime * 2.56f) * .42f;
        float streak = 1 - abs(sin(6 * a - 3 * b + wave * 2.5f + clockTime));
        float shine = streak * streak * streak * streak * streak;
        float grazing = 1 - abs(norm.dot((point - cam).unit()));
        float foam = shine * 74 + grazing * grazing * 49 + wave * 18;
        U under = pixels[index];
        float pass = depth[index] > 0 ? .38f : .13f;
        color = rgb(8 + foam + pass * (under >> 16 & 255),
                    99 + foam + pass * (under >> 8 & 255),
                    136 + foam + pass * (under & 255));
        if (optics::wet && abs(point.y - 13.93f) < .018f &&
            abs(norm.y) > .98f) {
          U refl =
              optics::mirror[clamp(y / 4 + int(wave * 2), 0, optics::sh - 1) *
                                 optics::sw +
                             x / 4];
          if (refl)
            color = composite(color, refl, .21f + .52f * grazing * grazing);
        }
        intensity = 1;
      } else if (t == 152) {
        unsigned noise = (unsigned(index) * 2654435761u) ^
                         unsigned(clockTime * 24) * 16777619u;
        noise = (noise ^ (noise >> 14)) * 2246822519u;
        int grey = noise >> 25;
        color = rgb(grey, grey, grey + 20);
      } else if (t >= 136 && t < 152) {
        int tile = t - 136, x = 1 + int((u - floor(u)) * 125),
            y = 1 + int((v - floor(v)) * 125);
        color = cityAtlas[(tile / 4 * 128 + y) * 512 + tile % 4 * 128 + x];
      } else if (t >= 120 && t < 136) {
        int slot = t - 120;
        color =
            finishes[(slot / 4 * 64 + min(63, int((v - floor(v)) * 64))) * 256 +
                     slot % 4 * 64 + min(63, int((u - floor(u)) * 64))];
      } else if (t >= 116 && t <= 118) {
        U old = pixels[index];
        float edge = 1 - abs(norm.dot(cameraAxis));
        float sheen = clamp(edge * edge + .06f, 0.f, .76f);
        if (t == 116 && id >= 500) {
          float stripe = abs(norm.x - .38f);
          if (stripe < .065f || v < .036f || v > .976f)
            sheen = .62f;
        }
        float pass = .74f - sheen * .46f;
        if (t == 117) {
          float ripple = abs(sin(32 * v - clockTime * 3 + u * .65f));
          sheen = .03f + .27f * pow(ripple, 18.f);
          pass = .66f;
        }
        if (t == 118) {
          pass = .55f;
          sheen = .25f + .65f * pow(abs(2 * u - 1), 6.f);
        }
        color = rgb((old >> 16 & 255) * pass + sheen * 112,
                    (old >> 8 & 255) * pass + 40 + sheen * 124,
                    (old & 255) * pass + 45 + sheen * 132);
      } else if (t >= 112) {
        int slot = t - 112;
        color =
            tubing[(slot / 2 * 64 + min(63, int((v - floor(v)) * 64))) * 128 +
                   slot % 2 * 64 + min(63, int((u - floor(u)) * 64))];
      } else if (t >= 96) {
        color =
            evidenceAtlas[((t - 96) / 4 * 64 + 1 + int((v - floor(v)) * 62)) *
                              256 +
                          (t - 96) % 4 * 64 + 1 + int((u - floor(u)) * 62)];
      } else if (t >= 80) {
        int tx = 1 + int((u - floor(u)) * 62),
            ty = 1 + int((v - floor(v)) * 62);
        color = detail[((t - 80) / 4 * 64 + ty) * 256 + (t - 80) % 4 * 64 + tx];
      } else if (t >= 66) {
        int tile=t-66;
        int at=(128*(tile/4)+2+int((v-floor(v))*124))*512+
               128*(tile%4)+2+int((u-floor(u))*124);
        color=shellMaps[0][at];
        U nm=shellMaps[1][at], orm=shellMaps[2][at];
        float relief=(float((nm>>8)&255)-float((nm>>16)&255))/512.f;
        intensity*=((orm>>16)&255)/255.f*(1.f+relief);
        shellGloss=(1.f-((orm>>8)&255)/255.f)*(.65f+(orm&255)/255.f);
      } else if (t >= 64) {
        if (!powder::sample(u, v, coverage, intensity, snow))
          continue;
        color = 0xffb9d3ef;
      } else if (t >= 48) {
        color =
            arctic[((t - 48) / 4 * 64 + 1 + int((v - floor(v)) * 62)) * 256 +
                   (t - 48) % 4 * 64 + 1 + int((u - floor(u)) * 62)];
        if (t == 48) {
          auto snowSample=[](float x,float y){
            x=(x-floor(x))*128; y=(y-floor(y))*128;
            int i=int(x)&127,j=int(y)&127,right=(i+1)&127,next=(j+1)&127;
            x-=floor(x); y-=floor(y);
            return composite(composite(firnTile[128*j+i],firnTile[128*j+right],x),
                         composite(firnTile[128*next+i],firnTile[128*next+right],x),y);
          };
          intensity = .99f;
          if(viewmodel || !powder::deep() || !divide::active()) color=snowSample(u,v);
          if (powder::deep() && !viewmodel) {
            V world = cam + (cameraAxis + rightAxis * ((x - 400) / lens) +
                             upAxis * ((225 - y) / lens)) *
                                z;
            float wx = world.x, wz = world.z;
            if (divide::active()) {
              float a = wx * .049f + wz * .083f + world.y * .067f;
              float b = wx * .083f - wz * .049f - world.y * .037f;
              U drift=snowSample(a,b);
              U powderGrain=snowSample(a*2.16f+b*.62f,b*2.16f-a*.62f);
              color=composite(drift,powderGrain,.32f);
              intensity *= .86f + .12f * abs(norm.y)+.055f*(light-1);
            }
            if (auto tile = powder::lookup(wx, wz)) {
              if(divide::active() && tile->disturbed && z<12){
                float cut=tile->pathDepth(wx,wz)*clamp((12.f-z)*.25f,0.f,1.f);
                intensity*=1-.39f*cut;
                color=composite(color,0xff789fcbu,max(0.f,cut)*.32f);
              }
              float weight = 0, shade = 1;
              if (powder::sample(wx - tile->x, 1 - (wz - tile->z), weight,
                                 shade, tile))
                intensity *= 1 + weight * (shade - 1);
            }
          }
        }
        if (t == 63)
          intensity *= 1.6f;
      } else if (t >= 32) {
        int sx = (t - 32) % 4 * 128 + 2 + int((u - floor(u)) * 124);
        int sy = (t - 32) / 4 * 128 + 2 + int((v - floor(v)) * 124);
        color = patrol[sy * 512 + sx];
        if (t >= 44) {
          if ((color >> 8 & 255) > 60)
            continue;
          if (alienStain)
            color = 0xff69941a;
        }
      } else if (t >= 22) {
        int x = ((t - 22) % 2) * 128 + 1 + int((u - floor(u)) * 126);
        int y = ((t - 22) / 2) * 128 + 1 + int((v - floor(v)) * 126);
        color = dock[y * 256 + x];
        intensity = light;
      } else if (t >= 16) {
        int region = (t - 16) % 3;
        int yy = region == 0   ? 1 + int(v * 78)
                 : region == 1 ? 80 + int(v * 46)
                               : 129 + int(v * 125);
        color = equipment[clamp(yy, 0, 255) * 256 + (t >= 19 ? 128 : 0) +
                          clamp(1 + int(u * 125), 0, 127)];
        intensity = t == 16 && crtGlass(u, yy)
                        ? 1.42f + .09f * sin(clockTime * 21 + yy * .2f)
                        : 1.13f;
      } else if (marking) {
        float r = hypot(u - .5f, v - .5f);
        if (r > .44f + (color & 31) * .002f)
          continue;
        intensity = r < .26f ? .06f : r < .31f ? 1.6f : .44f;
      } else if (!viewmodel && t != 12 && t != 15) {
        V world = cam + (cameraAxis + rightAxis * ((x - 400) / lens) +
                         upAxis * ((225 - y) / lens)) *
                            z;
        if (!drawingCabin && !g.level && world.z >= -22 && world.z < 32) {
          float pool = abs(remainder(world.z - 1, 5.f));
          float edge = max(0.f, 1 - abs(world.x) * .145f);
          intensity *=
              .46f + edge * (.85f - .21f * pool) + .17f * max(0.f, world.x - 4);
          if (world.z > 20 && !g.stage)
            intensity *= .67f;
          if (world.y < .18f)
            intensity *= .58f + 2.3f * world.y;
        }

        if (norm.y * norm.y > .65f)
          for (auto &enemy : g.guards) {
            V delta = world - enemy.p;
            intensity *= min(1.f, .36f + delta.dot(delta) * 1.8f);
          }
      }
      if (!viewmodel && cam.z>250 && cam.z<345 && z<45 && t!=16 && t!=63) {
        V p=cam+(cameraAxis+rightAxis*((x-400)/lens)+upAxis*((225-y)/lens))*z;
        intensity*=clinic::gain(p);
      }
      if (abs(norm.y) > .65f && !viewmodel && !marking && id == 0 && t != 153) {
        float uScreen = (x - 400) / lens, vScreen = (225 - y) / lens;
        intensity *= lighting::active.sample(
            cam.x +
                z * (cameraAxis.x + rightAxis.x * uScreen + upAxis.x * vScreen),
            cam.z + z * (cameraAxis.z + rightAxis.z * uScreen +
                         upAxis.z * vScreen));
      }
      if (!drawingCabin && g.level && !viewmodel && !exterior && t != 63 &&
          t != 16 && t < 136) {
        intensity *= .46f + .32f * abs(sin((cam.z + z * cameraAxis.z) * .24f));
      }
      if (t == 56) {
        color = rgb((color >> 16 & 255) * .58f, (color >> 8 & 255) * 1.12f,
                    (color & 255) * .72f);
      }
      if (g.lamp && !viewmodel && t < 64) {
        float cone =
            max(0.f, 1.f - ((x - 400) * (x - 400) + (y - 225) * (y - 225)) /
                               (lens * lens * .17f));
        intensity += cone * cone * (g.level && !drawingCabin ? .37f : 1.7f) /
                     (1 + .025f * z * z);
      }
      if (id >= 100 && id < 228) {
        int enemy = (id - 100) / 32, bone = (id - 100) % 32;
        auto &inj = g.injury[enemy];
        if (inj.count) {
          V hit = cam + (cameraAxis + rightAxis * ((x - 400) / lens) +
                         upAxis * ((225 - y) / lens)) *
                            z;
          for (int m = 0; m < min(inj.count, 24); m++) {
            auto &mark = inj.marks[m];
            if (mark.joint != bone)
              continue;
            V d = hit - bones[enemy][bone].point(mark.local);
            float size = mark.gun == 2 ? .157f : mark.gun == 1 ? .092f : .124f;
            if (d.dot(d) > size * size)
              continue;
            int ix = clamp(int(32 + d.dot(rightAxis) * 31 / size), 0, 63),
                iy = clamp(int(32 - d.dot(upAxis) * 31 / size), 0, 63);
            U stain = patrol[(384 + iy*2) * 512 + ix*2 + 128 * (mark.gun == 2)];
            if ((stain >> 8 & 255) < 115)
              color = 0xffb51217;
            if (d.dot(d) < size * size * .095f)
              color = 0xff17090a;
          }
        }
      }
      if (!viewmodel && g.level == 5 && (t == 196 || t == 198) &&
          abs(norm.y) > .9f) {
        float wx = cam.x + (cameraAxis.x + rightAxis.x * ((x - 400) / lens) +
                            upAxis.x * ((225 - y) / lens)) *
                               z;
        float wz = cam.z + (cameraAxis.z + rightAxis.z * ((x - 400) / lens) +
                            upAxis.z * ((225 - y) / lens)) *
                               z;
        float grid =
            min(abs(remainder(wx + .26f * wz, 4.f)), abs(remainder(wz, 6.f)));
        intensity *= .71f + .31f * clamp(grid * 3, 0.f, 1.f);
        if (wz > 87 && wz < 94 && abs(wx) < 14)
          intensity *= .74f;
      }
      if (smooth) {
        // Normals are divided by depth during projection. Normalization cancels
        // the common perspective denominator after barycentric interpolation.
        V n=(a.normal*k+b.normal*i+c.normal*j).unit();
        if(n.z>0)n=n*(-1);
        float key=max(0.f,n.dot({-.43f,.59f,-.68f}));
        float rim=max(0.f,n.dot({.83f,.52f,.19f}));
        float glint=max(0.f,n.dot({-.23f,.32f,-.919f}));
        float g2=glint*glint, g4=g2*g2, g8=g4*g4, g16=g8*g8;
        float strength=(t==26 || t==246)?.10f:t==27?.24f:t==249?.84f:.49f;
        if(t>=66 && t<80) strength=shellGloss;
        bool coated=divide::active() && id==710 && !viewmodel && powder::coating>.01f &&
                  (t==27 || (t>=234 && t<=249) || (t>=66 && t<78));
        if(coated){
          float flecks=.8f+.2f*sin(u*148+sin(v*101)*5);
          float snowLine=clamp(n.y*.91f+.19f,0.f,1.f);
          color=composite(color,0xffe3f1ff,powder::coating*snowLine*flecks);
        }
        // Broad studio key and restrained edge light. Keep skin out of the
        // hard white specular response used for glass.
        float satin=(t==249 || t==27) ? .19f*g8 : 0.f;
        float fill=max(0.f,n.dot({.81f,.23f,-.53f}));
        intensity*=.40f+.57f*key+.19f*fill+.36f*rim*rim+strength*g16*g8+satin;
        if(fittingRoom && t!=30 && t!=31){
          float bounce=fill*(1-key)*.095f;
          color=composite(color,0xff8391c4,bounce);
          color=composite(color,0xffffce92,rim*rim*.085f);
        }
      } else if (!viewmodel && t != 64 && t != 65)
        intensity = optics::response(t, u, v, index, color, norm,
                                     (cameraAxis * (-1) +
                                      rightAxis * ((400 - x) / lens) +
                                      upAxis * ((y - 225) / lens)),
                                     intensity);
      if(divide::active() && !viewmodel && t!=223 && t!=224 && t!=63){
        // Compress highlight luminance before the RGB8 write, keeping hue.
        float peak=max({color>>16&255u,color>>8&255u,color&255u})*intensity;
        if(peak>185.f) intensity*=(185.f+66.f*(peak-185.f)/(peak-119.f))/peak;
        if(!smooth) intensity*=.94f-.15f*clamp(fogDensity*510.f,0.f,1.f);
      }
      float optical=fittingRoom?0.f:z*z*fogDensity;
      float fog=min(.97f,optical/(1.f+optical));
      U src = shade(color, intensity * (1 - fog), fog);
      // Match the distant DEM before a streamed patch leaves the active ring.
      bool farRock = divide::active() && z>84 && (t==48||t==50||t==253||t==255);
      if(farRock){
        float f=clamp((z-84)/48,0.f,1.f);
        src=composite(src,mountainSky[index],f*f*(3-2*f));
      }
      if (t >= 116 && t <= 118)
        src = color;
      if (t == 223 && (id == 710 || viewmodel))
        src = 0xffffdc73;
      if (t == 224)
        src = 0xff94faff;
      if (t == 64 || t == 65) {
        U old = pixels[index];
        auto mix = [&](int shift) {
          return ((src >> shift) & 255) * coverage +
                 ((old >> shift) & 255) * (1 - coverage);
        };
        pixels[index] = rgb(mix(16), mix(8), mix(0));
        continue;
      }
      if (gpu::capture) {
        auto &hit = gpu::frame.visible[index];
        hit.tag = (farRock || (id==710 && powder::coating>.01f && smooth)) ? 0 : tag;
        hit.light = intensity;
        hit.deferred = 0;
        gpu::previous[index] = src;
      }
      pixels[index] = src;
      if (t >= 116 && t <= 118 && id == 0)
        continue;
      depth[index] = w;
      ids[index] = id;
      mats[index] = t;
      normals[index] = norm;
    }
  }
}
struct TransparentFace {
  Point a, b, c;
  float light;
  int material, object;
  float distance;
};
vector<TransparentFace> waterFaces;
bool resolvingWater = false;
// Keep solid world triangles before frustum culling. A shoulder shot can
// intersect cover that lies outside the camera's view.
struct ShotFace {
  V a, b, c;
  int object, material;
};
vector<ShotFace> shotFaces;
bool captureCover = false;
namespace kits {
struct Face {
  Point a, b, c;
  int tile;
  float gain;
};
vector<Face> *sink = nullptr;
bool baking = false;
} // namespace kits
void rememberCover(Point a, Point b, Point c, int t) {
  if (captureCover && !marking && t != 64 && t != 153 && t != 12 && t != 15 &&
      !(id >= 100 && id < 228) && id != 710 && !(id >= 800 && id < 810))
    shotFaces.push_back({a.p, b.p, c.p, id, t});
}
void tri(Point a, Point b, Point c, int t, float light) {
  if (kits::sink) {
    kits::sink->push_back({a, b, c, t, light});
    return;
  }
  if (kits::baking)
    return;
  if (optics::wet && collect && !viewmodel)
    optics::reflectedTriangle(a, b, c, t, light);
  rememberCover(a, b, c, t);
  if ((t == 153 || (t >= 116 && t <= 118)) && !viewmodel && !resolvingWater) {
    waterFaces.push_back(
        {a, b, c, light, t, id, (a.p + b.p + c.p - cam * 3).dot(cameraAxis)});
    return;
  }
  V n = (b.p - a.p).cross(c.p - a.p).unit();
  if (!viewmodel && a.normal.dot(a.normal)==0)
    light *= .65f + .42f * abs(n.dot(V{.36f, .87f, -.32f}));
  Point in[] = {a, b, c}, out[5];
  int count = 0;
  for (auto &q : in)
    if (!viewmodel) {
      q.p = (q.p - cam).yaw(-yaw).pitch(-pitch);
      if(q.normal.dot(q.normal)>0)
        q.normal=q.normal.yaw(-yaw).pitch(-pitch);
    }
  ++gpu::frame.count;
  auto outsidePlane = [&](V p) {
    int mask = p.z < .045f;
    if (p.x * lens < -401 * p.z)
      mask |= 2;
    if (p.x * lens > 401 * p.z)
      mask |= 4;
    if (p.y * lens < -226 * p.z)
      mask |= 8;
    if (p.y * lens > 226 * p.z)
      mask |= 16;
    return mask;
  };
  if (outsidePlane(in[0].p) & outsidePlane(in[1].p) & outsidePlane(in[2].p)) {
    gpu::skin = false;
    ++gpu::frame.culled;
    return;
  }
  gpu::submit(a, b, c, t);
  for (int i = 0; i < 3; i++) {
    auto l = in[i], r = in[(i + 1) % 3];
    bool A = l.p.z >= .045, B = r.p.z >= .045;
    if (A)
      out[count++] = l;
    if (A != B) {
      float h = (.045f - l.p.z) / (r.p.z - l.p.z);
      out[count++] = {l.p + (r.p - l.p) * h, l.u + (r.u - l.u) * h,
                      l.v + (r.v - l.v) * h, l.normal+(r.normal-l.normal)*h};
    }
  }
  for (int i = 2; i < count; i++)
    raster(out[0], out[i - 1], out[i], t, light, n);
}
void quad(V p, V a, V b, int t, float l = 1, float scale = 0) {
  float u = scale ? a.len() / scale : .999f,
        v = scale ? b.len() / scale : .999f;
  Point A{p, 0, v}, B{p + a, u, v}, C{p + a + b, u, 0}, D{p + b, 0, 0};
  tri(A, B, C, t, l);
  tri(A, C, D, t, l);
}
void box(V p, V s, int t, float l = 1, float scale = 0) {
  V a = X * s.x, b = Y * s.y, c = Z * s.z;
  quad(p, a, b, t, l, scale);
  quad(p + c, a, b, t, l, scale);
  quad(p, c, b, t, l * .87f, scale);
  quad(p + a, c, b, t, l * .87f, scale);
  quad(p, a, c, t, l * .55f, scale);
  quad(p + b, a, c, t, l, scale);
}
void pipe(V a, V b, float r, int t, float light = 1) {
  V d = b - a, u = d.cross(abs(d.unit().y) > .9f ? X : Y).unit() * r,
    v = d.unit().cross(u);
  float nearZ = min((a - cam).dot(cameraAxis), (b - cam).dot(cameraAxis)) - r;
  int step = !viewmodel && !kits::baking && !id && !captureCover &&
                     nearZ > 10 && r * lens < nearZ * 2.8f
                 ? 2
                 : 1;
  for (int i = 0; i < 12; i += step) {
    auto edge = [&](float k) {
      return u * cos(k * pi / 6) + v * sin(k * pi / 6);
    };
    V p = edge(i), q = edge(i + step);
    if (viewmodel) {
      quad(a + p, q - p, d, t, light * (.78f + .22f * cos(i * pi / 6)));
      for (V o : {a, b})
        tri({o, .5, .5}, {o + p, 0, 0}, {o + q, 1, 0}, t, light);
      continue;
    }
    int mat = t == 4 ? 114 : t == 7 ? 112 : t == 9 ? 113 : t == 6 ? 115 : t;
    float run = d.len() / clamp(12.56f * r, .65f, 3.3f);
    float rings = max(1.f, round(6.28f * r / 2.f));
    float v0 = i * rings / 12, v1 = (i + step) * rings / 12;
    float gain = light * (.83f + .17f * cos(i * pi / 6));
    Point A{a + p, 0, v0}, B{a + q, 0, v1}, C{b + q, run, v1},
        D{b + p, run, v0};
    tri(A, B, C, mat, gain);
    tri(A, C, D, mat, gain);
    auto cap = [&](V center, V offset) {
      return Point{center + offset, .5f + .49f * offset.dot(u) / (r * r),
                   .5f + .49f * offset.dot(v) / (r * r)};
    };
    for (V o : {a, b})
      tri({o, .5, .5}, cap(o, p), cap(o, q),
          mat == 153   ? 153
          : mat >= 112 ? 9
                       : t,
          light);
  }
}
