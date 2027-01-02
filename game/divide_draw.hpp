namespace divide {
using Key = pair<int, int>;
struct Patch {
  float grid[17][17], low = 1e6f, high = -1e6f;
  float cover[17][17]{};
  explicit Patch(Key key) {
    for (int j = 0; j <= 16; j++)
      for (int i = 0; i <= 16; i++) {
        float y = raw(key.first * 16 + i, key.second * 16 + j);
        grid[j][i] = y;
        low = min(low, y);
        high = max(high, y);
      }
    // Test the original bed, never the normal of a footprint or an LOD.
    for(int j=0;j<=16;++j)for(int i=0;i<=16;++i){
      float x=key.first*16+i,z=key.second*16+j;
      auto bed=[&](int a,int b){
        return a<0||b<0||a>16||b>16 ? raw(x+a-i,z+b-j) : grid[b][a];
      };
      float grade=0;
      for(int side:{-1,1}){
        float dx=bed(i+side,j)-grid[j][i], dz=bed(i,j+side)-grid[j][i];
        grade=max(grade,sqrt(dx*dx+dz*dz));
      }
      float clearance=10;
      auto apron=[&](float cx,float cz,float w,float d){
        clearance=min(clearance,max(abs(x-cx)-w,abs(z-cz)-d));
      };
      apron(2000,303.5f,6,9.5f);
      apron(2035.5f,324,9.5f,10);
      for(auto &a:passes)apron(a.x,a.z,12,20);
      for(auto &a:sites)apron(a.x,a.z,8,6);
      cover[j][i]=iceSheet(x,z,1.5f)?0.f:blend((.75f-grade)/.28f)*blend(clearance/2.5f);
    }
  }
};
using Batch = map<Key, Patch>;
Batch tiles;
future<Batch> pending;
void stream() {
  if (pending.valid() &&
      pending.wait_for(chrono::seconds(0)) == future_status::ready)
    tiles.merge(pending.get());
  int u = int(floor(cam.x / 16)), v = int(floor(cam.z / 16));
  auto dist = [&](Key key) {
    return max(abs(u - key.first), abs(v - key.second));
  };
  for (auto it = tiles.begin(); it != tiles.end();)
    if (dist(it->first) > 12)
      it = tiles.erase(it);
    else
      ++it;
  // Seed the full visible ring on arrival or teleport. During ordinary
  // traversal prefetch two rings beyond the last drawable patch.
  bool coldStart=!tiles.count(Key{u,v});
  vector<Key> todo;
  for (int j = -11; j <= 11; j++)
    for (int i = -11; i <= 11; i++) {
      Key key{u + i, v + j};
      if (tiles.count(key))
        continue;
      if (dist(key) <= (coldStart?9:3))
        tiles.try_emplace(key, key);
      else if (!pending.valid())
        todo.push_back(key);
    }
  if (!todo.empty()) {
    sort(todo.begin(), todo.end(),
         [&](Key l, Key r) { return dist(l) < dist(r); });
    if (todo.size() > 128)
      todo.resize(128);
    pending = async(launch::async, [todo] {
      Batch b;
      for (auto k : todo)
        b.try_emplace(k, k);
      return b;
    });
  }
  auto spacing = [&](int x, int z) {
    for (const auto &pass : passes)
      if (abs(x + 8 - pass.x) < 22 && abs(z + 8 - pass.z) < 30)
        return 1;
    float nearEdge = max(abs(x + 8 - cam.x), abs(z + 8 - cam.z)) - 8;
    return nearEdge < 40 ? 1 : nearEdge < 80 ? 2 : nearEdge < 112 ? 4 : 8;
  };
  for (auto &[key, tile] : tiles) {
    int d = dist(key);
    if (d > 9)
      continue;
    int x = key.first * 16, z = key.second * 16;
    if (d > 1 && !fabrication::visible(
                     {float(x + 8), (tile.low + tile.high) * .5f, float(z + 8)},
                     13 + (tile.high - tile.low) * .5f))
      continue;
    int step = spacing(x, z);
    // Both patches must sample the same edge even when one is coarser.
    int west = spacing(x - 16, z), east = spacing(x + 16, z);
    int south = spacing(x, z - 16), north = spacing(x, z + 16);
    auto height = [&](int i, int j) {
      float h = tile.grid[j][i];
      V p{float(x + i), h, float(z + j)};
      // Blend onto the actual parent triangles before dropping vertices.
      // Absolute distance keeps shared boundary heights identical.
      float radius = max(abs(cam.x - p.x), abs(cam.z - p.z));
      for (int stride : {2, 4, 8}) {
        float end = stride == 2 ? 40.f : stride == 4 ? 80.f : 112.f;
        if (radius <= end - 24)
          break;
        int a = min(i / stride * stride, 16 - stride),
            b = min(j / stride * stride, 16 - stride);
        float u = float(i - a) / stride, v = float(j - b) / stride;
        float A = tile.grid[b][a], B = tile.grid[b][a + stride],
              C = tile.grid[b + stride][a + stride],
              D = tile.grid[b + stride][a];
        float parent =
            A + (B - A) * u + (D - A) * v + (A + C - B - D) * min(u, v);
        h += (parent - h) * blend((radius - end + 24) / 24);
      }
      float fade = clamp((42.f - max(abs(cam.x - p.x), abs(cam.z - p.z))) / 12,
                         0.f, 1.f);
      if(fade>0 && tile.cover[j][i]>0)
        h+=fade*tile.cover[j][i]*powder::depthAt(p);
      return h+runout(p.x,p.z);
    };
    auto vertex = [&](int i, int j) {
      int sx = j == 0 ? south : j == 16 ? north : step;
      int sz = i == 0 ? west : i == 16 ? east : step;
      float h = height(i, j);
      if (i % sx) {
        int a = i - i % sx;
        h = height(a, j) +
            (height(a + sx, j) - height(a, j)) * (float(i - a) / sx);
      } else if (j % sz) {
        int a = j - j % sz;
        h = height(i, a) +
            (height(i, a + sz) - height(i, a)) * (float(j - a) / sz);
      }
      return V{float(x + i), h, float(z + j)};
    };
    auto face = [](V a, V b, V c, float track=0.f,int surface=0) {
      V n = (b - a).cross(c - a).unit();
      bool inside = room((a + b + c) * (1.f / 3)) >= 0;
      if (inside)
        return;
      int mat = abs(n.y) < .53f  ? (a.z < 630 ? 255 : 50)
                : abs(n.y) < .8f ? 253
                                 : 48;
      // The backdrop is continuous firn. The separate cliff meshes carry
      // exposed bedrock. A single projection keeps snow across LOD boundaries.
      bool firn = a.z < 352 && abs(a.x - 2016) < 160;
      if(surface)mat=surface;
      auto uv = [&](V p) {
        // Keep one continuous snow projection across the basin boundary,
        // terrain LODs and the higher-resolution displaced track mesh.
        if (mat == 48)
          return Point{p, p.x*.049f + p.z*.083f + p.y*.067f,
                          p.x*.083f - p.z*.049f - p.y*.037f};
        if (firn)
          return Point{p, (p.x + .45f * abs(p.y-village().y))*.136f,
                          (p.z - .28f * p.y)*.136f};
        // Drop the normal's dominant axis so cliff triangles retain UV area.
        bool top = abs(n.y) >= max(abs(n.x), abs(n.z));
        float u = top || abs(n.z) > abs(n.x) ? p.x : p.z;
        float v = top ? p.z : p.y;
        float scale = .105f;
        if(mat==255)
          return Point{p, u * .12f, v * .24f};
        return Point{p, u * scale, v * scale};
      };
      float drift = .055f * sin(a.x * .072f + a.z * .034f) +
                    .045f * sin(a.z * .133f - a.y * .16f);
      float shade = .8f + .45f * abs(n.y) + .22f * n.x + drift;
      if(track!=0 && mat==48){
        shade=clamp(.99f-.45f*track+.22f*n.x-.16f*n.z+drift,.39f,1.36f);
      }
      tri(uv(a), uv(b), uv(c), mat, shade);
    };
    for (int j = 0; j < 16; j += step)
      for (int i = 0; i < 16; i += step) {
        V a = vertex(i, j), b = vertex(i + step, j),
          c = vertex(i + step, j + step), e = vertex(i, j + step);
        float base=tile.grid[j][i], farBed=tile.grid[j+step][i+step];
        float dx=(tile.grid[j][i+step]-base)/step,dz=(farBed-tile.grid[j][i+step])/step;
        float ex=(tile.grid[j+step][i]-base)/step,ez=(farBed-tile.grid[j+step][i])/step;
        auto material=[&](float grade){
          if(iceSheet(a.x+step*.5f,a.z+step*.5f))return 253;
          return grade>2.56f?(a.z<630?255:50):grade>.5625f?253:48;
        };
        int m1=material(dx*dx+dz*dz),m2=material(ex*ex+ez*ez);
        // Use the same world-space displacement on both sides of every seam.
        if (step == 1 && (m1==48 || m2==48) && powder::lookup(a.x, a.z) && !sheltered(a) &&
            abs(a.x - cam.x) < 12 && abs(a.z - cam.z) < 12 &&
            abs(tile.grid[j][i]+runout(a.x,a.z) - terrainAt(a)) < .08f && room(a) < 0) {
          constexpr int cuts = powder::cuts;
          auto snowHeight=[&](int x,int z,V v){
            return max(0.f,v.y-tile.grid[z][x]-runout(v.x,v.z));
          };
          float ha=snowHeight(i,j,a),hb=snowHeight(i+1,j,b),
                hc=snowHeight(i+1,j+1,c),he=snowHeight(i,j+1,e);
          V prev[cuts + 1];
          for (int row = 0; row <= cuts; row++) {
            V left{}, diag{};
            for (int col = 0; col <= cuts; col++) {
              float u = float(col) / cuts, v = float(row) / cuts;
              V p = a + (b - a) * u + (e - a) * v + (a + c - b - e) * min(u, v);
              float fade=blend((11-max(abs(p.x-cam.x),abs(p.z-cam.z)))/3);
              float blanket=ha+(hb-ha)*u+(he-ha)*v+(ha+hc-hb-he)*min(u,v);
              if((col>=row && m1!=48)||(row>=col && m2!=48))fade=0;
              p.y-=fade*blanket*powder::sink(p.x,p.z);
              if (row && col) {
                float track=fade*powder::sink(p.x-.5f/cuts,p.z-.5f/cuts);
                face(diag, prev[col], p,track,col>=row?m1:m2);
                face(diag, p, left,track,col>row?m1:m2);
              }
              if (row)
                diag = prev[col];
              prev[col] = left = p;
            }
          }
        } else {
          face(a, b, c,0,m1);
          face(a, c, e,0,m2);
        }
      }
  }
}
struct StationFace {
  Point p[3];
  int tile;
  float light;
};
struct StationMesh {
  int fixture = -1;
  bool hatch = false;
  vector<StationFace> triangles;
  V center{};
  float radius = 0;
};
using Building = vector<StationMesh>;
Building readStation(int i) {
  const char *paths[] = {
      "assets/divide/intake.glb",  "assets/divide/exchange.glb",
      "assets/divide/array.glb",   "assets/divide/icefall.glb",
      "assets/divide/refuge.glb",  "assets/divide/col.glb",
      "assets/divide/span.glb",    "assets/divide/bivouac.glb",
      "assets/divide/crown.glb",   "assets/divide/anchorage.glb",
      "assets/divide/carrier.glb", "assets/divide/terminal.glb",
      "assets/divide/shutter.glb", "assets/divide/crags.glb"};
  cgltf_options opts{};
  cgltf_data *data = nullptr;
  if (cgltf_parse_file(&opts, paths[i], &data))
    return {};
  unique_ptr<cgltf_data, decltype(&cgltf_free)> cleanup(data, cgltf_free);
  if (cgltf_load_buffers(&opts, data, paths[i]) || cgltf_validate(data))
    return {};
  Building out;
  for (size_t n = 0; n < data->nodes_count; n++) {
    auto &node = data->nodes[n];
    if (!node.mesh)
      continue;
    float m[16];
    cgltf_node_transform_world(&node, m);
    StationMesh mesh;
    if (i == 9 && node.name) {
      string key = node.name;
      if(key.find("Mess • tea bar")==0)mesh.fixture=3;
      if(key.find("Equipment issue")==0)mesh.fixture=4;
      if(key.find("Summit band")==0)mesh.fixture=5;
      if (key == "Mess television")
        mesh.fixture = 0;
      if (key == "Rental locker" || key == "Rental door")
        mesh.fixture = 1;
      mesh.hatch = key == "Rental door";
      if (key == "Nutrition dispenser")
        mesh.fixture = 2;
    }
    if(i==0 && node.name){
      string key=node.name;
      if(key=="Drop light")mesh.fixture=6;
      if(key=="Drop light.001")mesh.fixture=7;
    }
    V lo{1e6f, 1e6f, 1e6f}, hi = lo * (-1.f);
    for (size_t j = 0; j < node.mesh->primitives_count; j++) {
      auto &pr = node.mesh->primitives[j];
      auto pos = cgltf_find_accessor(&pr, cgltf_attribute_type_position, 0);
      auto uv = cgltf_find_accessor(&pr, cgltf_attribute_type_texcoord, 0);
      int tile, gain;
      if (!pr.indices || !pos || !uv || !pr.material || !pr.material->name ||
          pr.type != cgltf_primitive_type_triangles || pr.indices->count % 3 ||
          sscanf(pr.material->name, "atlas_%d_%d", &tile, &gain) != 2 ||
          tile < 0 || tile > 255)
        return {};
      for (size_t k = 0; k < pr.indices->count; k += 3) {
        StationFace f{};
        f.tile = tile;
        f.light = gain * .01f;
        for (int c = 0; c < 3; c++) {
          auto idx = cgltf_accessor_read_index(pr.indices, k + c);
          float a[3], b[2];
          if (!cgltf_accessor_read_float(pos, idx, a, 3) ||
              !cgltf_accessor_read_float(uv, idx, b, 2))
            return {};
          auto coord = [&](int l) {
            return m[l] * a[0] + m[l + 4] * a[1] + m[l + 8] * a[2] + m[l + 12];
          };
          f.p[c] = {{coord(0), coord(1), coord(2)}, b[0], b[1]};
        }
        for (auto &v : f.p) {
          lo = {min(lo.x, v.p.x), min(lo.y, v.p.y), min(lo.z, v.p.z)};
          hi = {max(hi.x, v.p.x), max(hi.y, v.p.y), max(hi.z, v.p.z)};
        }
        mesh.triangles.push_back(f);
      }
    }
    if (!mesh.triangles.empty()) {
      mesh.center = (lo + hi) * .5f;
      mesh.radius = (hi - lo).len() * .5f;
      out.push_back(std::move(mesh));
    }
  }
  return out;
}
// The same triangles drive the visible rock surface and slope traversal.
// Stable after startup. Four-metre bins avoid scanning whole ridges per step.
Building crags;
vector<const StationFace *> outcrop[28][40];
// Index broad horizontal faces once, independently of render residency.
// Door leaves, steep trim and overhead faces above the boots are excluded.
struct Landing {
  V a, b, c;
};
map<pair<int, int>, vector<Landing>> landings;
void indexLandings(int asset, V base) {
  for (auto &m : readStation(asset)) {
    if (m.hatch)
      continue;
    for (auto &f : m.triangles) {
      V a = base + f.p[0].p, b = base + f.p[1].p, c = base + f.p[2].p;
      V n = (b - a).cross(c - a);
      if (abs(n.y) < .18f || abs(n.y) < .94f * n.len())
        continue;
      if (asset == 9 && min({a.y, b.y, c.y}) < base.y + .15f)
        continue;
      for (int x = int(floor(min({a.x, b.x, c.x}))); x <= max({a.x, b.x, c.x});
           ++x)
        for (int z = int(floor(min({a.z, b.z, c.z})));
             z <= max({a.z, b.z, c.z}); ++z)
          landings[{x, z}].push_back({a, b - a, c - a});
    }
  }
}
float landingMesh(V p, float floorY) {
  auto it = landings.find({int(floor(p.x)), int(floor(p.z))});
  if (it == landings.end())
    return floorY;
  for (auto &f : it->second) {
    V d = p - f.a;
    float det = f.b.x * f.c.z - f.b.z * f.c.x;
    float u = (d.x * f.c.z - d.z * f.c.x) / det,
          v = (f.b.x * d.z - f.b.z * d.x) / det;
    if (u < 0 || v < 0 || u + v > 1)
      continue;
    float y = f.a.y + u * f.b.y + v * f.c.y;
    if (y <= p.y + .11f && y > floorY + .055f)
      floorY = y;
  }
  return floorY;
}
bool loadCrags() {
  landings.clear();
  indexLandings(9, village());
  for (int i = 0; i < 3; i++)
    indexLandings(i, point(i, 0, 0));
  crags = readStation(13);
  for (auto &row : outcrop)
    for (auto &bin : row)
      bin.clear();
  for (auto &mesh : crags)
    for (auto &f : mesh.triangles) {
      int x0 = 39, x1 = 0, z0 = 27, z1 = 0;
      for (auto &v : f.p) {
        int x = int(floor((v.p.x + 80) / 4)), z = int(floor((v.p.z + 60) / 4));
        if (x < 0 || x >= 40 || z < 0 || z >= 28)
          return false;
        x0 = min(x0, x);
        x1 = max(x1, x);
        z0 = min(z0, z);
        z1 = max(z1, z);
      }
      for (int j = z0; j <= z1; ++j)
        for (int i = x0; i <= x1; ++i)
          outcrop[j][i].push_back(&f);
    }
  return !crags.empty();
}
float cragFloor(V p, float bed, bool *ice) {
  V q = p - village();
  int i = int(floor((q.x + 80) / 4)), j = int(floor((q.z + 60) / 4));
  if (i < 0 || i >= 40 || j < 0 || j >= 28)
    return bed;
  for (auto f : outcrop[j][i]) {
    V a = f->p[0].p, b = f->p[1].p - a, c = f->p[2].p - a, d = q - a;
    float det = b.x * c.z - b.z * c.x;
    if (abs(det) < .000001f)
      continue;
    float u = (d.x * c.z - d.z * c.x) / det, v = (b.x * d.z - b.z * d.x) / det;
    if (u >= -.00001f && v >= -.00001f && u + v <= 1.00001f) {
      float h = village().y + a.y + u * b.y + v * c.y;
      if (h > bed) {
        bed = h;
        if (ice)
          *ice = f->tile == 49;
      }
    }
  }
  return bed;
}
void drawCrags() {
  V base = village();
  for (auto &mesh : crags) {
    V center = base + mesh.center;
    if ((center - cam).len() > 140 + mesh.radius ||
        !fabrication::visible(center, mesh.radius))
      continue;
    for (auto &f : mesh.triangles) {
      auto a = f.p[0], b = f.p[1], c = f.p[2];
      a.p = a.p + base;
      b.p = b.p + base;
      c.p = c.p + base;
      tri(a, b, c, f.tile, f.light);
    }
  }
}
struct Station {
  Building faces;
  future<Building> job;
  void submit(int i) {
    V base = i == 11   ? village()
             : i == 12 ? cable(g.ascent.car[0])
             : i == 14 ? village() + Y * ((g.ascent.flags & winch) ? 2.7f : 0.f)
             : i == 13 ? dock(true)
             : i == 10 ? crown()
             : i >= 7  ? camp(i - 7)
             : i < 3   ? point(i, 0, 0)
                       : site((i - 3) % 3);
    float d = (cam - base).len();
    if (d > 300) {
      faces.clear();
      return;
    }
    if (faces.empty()) {
      if (!job.valid())
        job = async(launch::async, readStation, i >= 10 ? i - 2 : min(i, 7));
      if (d > 205 && job.wait_for(chrono::seconds(0)) != future_status::ready)
        return;
      faces = job.get();
      if (faces.empty())
        throw runtime_error("Invalid station GLB " + to_string(i));
    }
    if (d > 205 || !fabrication::visible(base + Y * 14, i == 11 ? 65 : 40))
      return;
    for (auto &mesh : faces) {
      if (!fabrication::visible(base + mesh.center, mesh.radius))
        continue;
      int unit = mesh.fixture;
      bool broken = unit >= 0 && brokenUnit(unit);
      if (mesh.hatch && broken)
        continue;
      if (unit >= 0)
        id = 860 + unit;
      for (auto &f : mesh.triangles) {
        auto p = [&](int n) {
          auto v = f.p[n];
          if (mesh.hatch) {
            V hinge{15.63f, 0, 23.99f};
            v.p = hinge + (v.p - hinge).yaw(doorTurn * 1.54f);
          }
          v.p = v.p + base;
          return v;
        };
        int t = f.tile;
        bool damageable=unit>=0 && (unit<3 || unit>=6 || t==16);
        id=damageable ? 860+unit : 0;
        if(broken && damageable){
          if(t==229)t=256; // Cropped shattered glass, no second bezel.
          else if(t==16)t=19;
          else if(t==168)t=169;
          else if(unit>=6)t=4;
        } else if(t==229 && (g.opened & muted))t=257;
        tri(p(0),p(1),p(2),t,broken && damageable && unit!=0 ? .48f : f.light);
      }
      id = 0;
    }
  }
} stations[15];
V itemPath(int i) {
  V start = i>=clothing ? origin : village() + items[i];
  if (taking != i)
    return start;
  float t = clamp(1 - takeLeft / .7f, 0.f, 1.f);
  V hand = g.p + Y * 1.16f + Z.yaw(g.angle) * .43f + X.yaw(g.angle) * .26f;
  V hip = g.p + Y * .89f + X.yaw(g.angle) * .22f;
  float reach = blend((t - .18f) / .39f);
  float stash = blend((t - .57f) / .43f);
  return start + (hand - start) * reach + Y * (.14f * sin(reach * pi)) +
         (hip - hand) * stash;
}
void depotModels() {
  for (int d = 0; d < 11; d++) {
    V foot = depotAt(d);
    if ((foot - cam).len() > 110)
      continue;
    {
      box(foot + V{-.5f,0,.24f}, {1,1.91f,.04f},124);
      for(float x:{-.5f,.47f})
        box(foot+V{x,0,-.26f},{.03f,1.91f,.5f},127);
      for(float y:{.01f,.41f,1.54f,1.87f})
        box(foot+V{-.47f,y,-.255f},{.94f,.035f,.495f},120);
      pipe(foot+V{-.47f,1.47f,0},foot+V{.47f,1.47f,0},.018f,123);
      V a=foot+V{-.495f,.025f,-.27f},
        w=X.yaw(lockerHinge[d]*1.73f)*.99f,h=Y*1.84f;
      V normal = Y.cross(w).unit();
      quad(a, w, h, 124);
      quad(a + normal * .032f, w, h, 124);
      quad(a + w, normal * .032f, h, 120);
      quad(a + h, w, normal * .032f, 123);
      for (float y : {.19f, .94f, 1.65f})
        pipe(a + Y * y, a + Y * (y + .11f), .023f, 123);
      V latch = a + w * .87f + normal * .061f + Y * .84f;
      pipe(latch, latch + Y * .19f, .023f, 123);
      for (int j = 0; j < 6; j++)
        quad(a + w * .2f + normal * .036f + Y * (1.48f + .032f * j), w * .6f,
             Y * .013f, 126, .38f);
      quad(latch-w*.034f+normal*.021f+Y*.245f,w*.068f,Y*.035f,
           available(d) ? 110 : 63,1.6f);
      if (!lockerOpen(d) && lockerHinge[d] < .01f)
        continue;
    }
    if (stocked(d)) {
      V p = taking == parcel + d ? itemPath(taking) : parcelAt(d);
      packageModel(p, 0, 0, 0);
      if (d >= 6 && d <= 9)
        packageModel(p + X * .085f, 0, 0, 0);
      if (d >= 3 && d < 6) {
        box(p + V{.06f, 0, 0}, {.065f, .122f, .05f}, 123);
        pipe(p + V{.06f, .124f, .024f}, p + V{.125f, .124f, .024f}, .012f, 121);
      }
    }
    if(d>=9)continue;
    for(int i:kitsAt[d]){
      if(i<0 || g.outfit.has(i/12,i%12))continue;
      bool held = taking == clothing + i;
      V at = pieceAt(d,i);
      bool extra = i == kitsAt[d][5];
      int row = i/12;
      if(row==1 || row==2 || (extra && row!=0)){
        V hook={at.x,foot.y+1.47f,at.z};
        pipe(hook,hook+Z*(foot.z-at.z)+Y*.018f,.011f,123);
        for(float sign:{-1.f,1.f})
          pipe(hook,hook+V{sign*(extra?.083f:.154f),-.116f,0},.009f,123);
      }
      float scale=displayScale[row];
      if(extra && row!=0) scale=row==3?.58f:row==4?.52f:.65f;
      // Hang the spare garment edge-on between the two front hangers.
      float angle=extra && row!=0 ? pi*.5f : row==4 ? 0.f : pi;
      V centre=held?itemPath(taking):at;
      if(held)scale*=clamp(takeLeft/.14f,.03f,1.f);
      Basis bind[22];
      for(auto &b:bind)
        b={centre-Y*(centreY[row]*scale),X.yaw(angle)*scale,Y*scale,Z.yaw(angle)*scale};
      alpine::piece(row==1 || row==2 ? 76+i-12 : i+1,bind);
    }
  }
  for (int i = 0; i < 10; ++i)
    if (g.ammoDrops >> i & 1) {
      V p =
          taking == salvage + i ? itemPath(taking) : g.unit(i).base + Y * .12f;
      box(p - V{.06f, .1f, .035f}, {.12f, .19f, .07f}, 123);
      for(float x:{-.045f,.045f})
        box(p+V{x-.005f,-.095f,-.038f},{.01f,.174f,.076f},33);
      box(p+V{-.064f,-.104f,-.04f},{.128f,.014f,.08f},4);
      for (float z : {-.017f, .017f})
        pipe(p + V{-.05f, .09f, z}, p + V{.05f, .09f, z}, .015f, 121);
    }
}
void rentalItems() {
  for (int i = 0; i < 3; i++) {
    if (itemOwned(i) || (i && !openLocker()))
      continue;
    V at = itemPath(i);
    float t = taking == i ? clamp(1 - takeLeft / .7f, 0.f, 1.f) : 0.f;
    float scale = 1 - clamp((t - .78f) / .22f, 0.f, 1.f);
    if (i == 2) {
      for (float d : {-.17f, .17f}) {
        iceTool(at+X*d+Y*.105f,X);
      }
    } else {
      Basis bind[22];
      V r = X.yaw(i ? pi : -pi * .5f) * scale,
        f = Z.yaw(i ? pi : -pi * .5f) * scale;
      for (auto &b : bind)
        b = {at - Y * ((i ? 1.62f : 0.f) * scale), r, Y * scale, f};
      alpine::piece(i ? 1 : 39, bind);
    }
  }
}
void draw() {
  auto drawTeammate=[](int i){
    Guard member;
    auto &m=crew::moves[i];
    member.p=teamPosition(i);
    member.phase=m.step;
    guard(member,0,crew::cast[i].face,m.yaw,m.panic>0,false,false,i);
  };
  id = 0;
  stream();
  if (cam.z < 700) {
    drawCrags();
    for (int i = 11; i < 15; i++)
      stations[i].submit(i);
    if ((cam - village()).len() < 90) {
      rentalItems();
      drawTeammate(0);
    }
    if (abs(cam.z - 436) < 200)
      for (float x : {-1.2f, 1.2f})
        for (int j = 0; j < 32; j++) {
          V offset{x, 4.5, 0};
          pipe(cable(j / 32.f) + offset, cable((j + 1) / 32.f) + offset, .048,
               4);
        }
  }
  for (int i = 0; i < 3; i++) {
    stations[i + 7].submit(i + 7);
    if ((cam - camp(i)).len() > 100)
      continue;
    for (int j : {-1, 1}) {
      drawTeammate(5+i*2+(j>0));
    }
    // Located teams shelter in place until extraction.
    if (g.ascent.flags & rescued(i)) continue;
    V light = camp(i) + Y * 6 + Z * 3.8f;
    quad(light - rightAxis * .33f, rightAxis * .66f, upAxis * .45f, 110, 2.5f);
  }
  for (int i = 3; i < 6; i++)
    stations[i].submit(i);
  if (g.ascent.flags & bit(0))
    stations[6].submit(6);
  if ((cam - site(1)).len() < 80) {
    drawTeammate(1);
  }
  for (int n = 0; n < 6; n++) {
    V p = target(n) + Y * 1.9f;
    if ((p - cam).len() < 65 && operation() == n)
      quad(p - rightAxis * .23f, rightAxis * .46f, upAxis * .22f, 63, 2.4f);
  }
  for (int i = 0; i < 3; i++) {
    stations[i].submit(i);
    if ((cam - point(i, 0, 0)).len() > 150)
      continue;
    for (auto &b : model[i])
      if (b.latch && !open(b))
        box(b.a, b.b - b.a, b.tile, b.gain, 0);
    drawTeammate(2+i);
  }
  for (int k = 0; k < 4; k++)
    if (g.bills[k]) {
      V p = taking == wallet + k ? itemPath(taking) : moneyAt(k);
      int notes=clamp(g.bills[k],1,3);
      for(int j=0;j<notes;j++){
        V right=rightAxis*cos(.12f*j)+upAxis*sin(.12f*j);
        V up=upAxis*cos(.12f*j)-rightAxis*sin(.12f*j);
        quad(p+rightAxis*(.027f*j)-cameraAxis*(.002f*j)-right*.108f-up*.052f,
             right*.216f,up*.104f,225+notes,1.25f);
      }
    }
  for (int k = 0; k < 4; k++)
    if ((g.guards[k].p - cam).len() < 90)
      guard(g.guards[k], k);
  drawUnits();
  depotModels();
  if (avalanche.zone >= 0 && avalanche.age >= 0) {
    float fade = blend((6 - avalanche.age) * .7f);
    for (auto &s : avalanche.debris) {
      float r = s.radius * fade;
      if (r < .01f || !fabrication::visible(s.p, 4))
        continue;
      V p = s.p + Y * (r * .4f), a = p - X * r, b = p + X * r,
        c = p - Z * (r * 1.4f), d = p + Z * r;
      V top = p + Y * (r * (1 + .25f * sin(s.p.x + avalanche.age * 6)));
      for(auto edge:{pair{a,c},pair{c,b},pair{b,d},pair{d,a}}){
        tri({edge.first,0,0},{edge.second,1,0},{top,.5f,1},48,1.15f);
        tri({edge.second,1,0},{edge.first,0,0},{p-Y*r,.5f,1},48,.8f);
      }
      for(int j=0;j<4;j++){
        float t=avalanche.age*5+j*1.8f+s.p.x;
        V q=top+V{sin(t)*r,abs(cos(t))*r,cos(t)*r};
        quad(q,rightAxis*(r*.095f),upAxis*(r*.09f),48,1.2f);
      }
    }
  }
  weaponDrops();
  stations[10].submit(10);
  if ((cam - crown()).len() < 70) {
    for (int s : {-1, 1}) {
      V p = switchBox(s) + V{-.42f, .78f, -.42f};
      quad(p, X * .84f, Y * .64f,
           (g.ascent.flags & (s < 0 ? westCut : eastCut)) ? 4 : 16, 1.9f);
    }
    V p = crown() + V{-.7f, 6.7f, -.84f};
    quad(p, X * 1.4f, Y * .83f, cleared() ? 16 : 4, 2);
  }
  id = 0;
}
} // namespace divide
