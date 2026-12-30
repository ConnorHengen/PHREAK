namespace divide {
using Key = pair<int, int>;
struct Patch {
  float grid[17][17], low = 1e6f, high = -1e6f;
  explicit Patch(Key key) {
    for (int j = 0; j <= 16; j++)
      for (int i = 0; i <= 16; i++) {
        float y = raw(key.first * 16 + i, key.second * 16 + j);
        grid[j][i] = y;
        low = min(low, y);
        high = max(high, y);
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
    if (dist(it->first) > 10)
      it = tiles.erase(it);
    else
      ++it;
  vector<Key> todo;
  for (int j = -9; j <= 9; j++)
    for (int i = -9; i <= 9; i++) {
      Key key{u + i, v + j};
      if (tiles.count(key))
        continue;
      if (dist(key) <= 2)
        tiles.try_emplace(key, key);
      else if (!pending.valid())
        todo.push_back(key);
    }
  if (!todo.empty()) {
    sort(todo.begin(), todo.end(),
         [&](Key l, Key r) { return dist(l) < dist(r); });
    if (todo.size() > 64)
      todo.resize(64);
    pending = async(launch::async, [todo] {
      Batch b;
      for (auto k : todo)
        b.try_emplace(k, k);
      return b;
    });
  }
  for (auto &[key, tile] : tiles) {
    int d = dist(key);
    if (d > 8)
      continue;
    int x = key.first * 16, z = key.second * 16;
    if (d > 1 && !fabrication::visible(
                     {float(x + 8), (tile.low + tile.high) * .5f, float(z + 8)},
                     13 + (tile.high - tile.low) * .5f))
      continue;
    int step = d <= 1 ? 1 : d <= 3 ? 2 : d <= 5 ? 4 : 8;
    for (int i = 0; i < 3; i++)
      if (abs(x + 8 - passes[i].x) < 22 && abs(z + 8 - passes[i].z) < 30)
        step = 1;
    auto vertex = [&](int i, int j) {
      V p{float(x + i), tile.grid[j][i], float(z + j)};
      if (d < 3 && room(p) < 0)
        p.y += .16f * powder::depthAt(p) * (1 - powder::sink(p.x, p.z));
      return p;
    };
    auto face = [](V a, V b, V c) {
      V n = (b - a).cross(c - a).unit();
      bool inside = room((a + b + c) * (1.f / 3)) >= 0;
      if (inside)
        return;
      int mat = inside           ? ((int(floor(a.x)) % 8 == 0) ? 6 : 5)
                : abs(n.y) < .51 ? 50
                : abs(n.y) < .83 ? 253
                                 : 48;
      auto uv = [&](V p) {
        return Point{p, (abs(n.x) > .67f ? p.z : p.x) * .44f,
                     (abs(n.y) > .51f ? p.z : p.y) * .44f};
      };
      tri(uv(a), uv(b), uv(c), mat,
          inside ? 1.15f : .88f + .37f * abs(n.y) + .29f * n.x);
    };
    for (int j = 0; j < 16; j += step)
      for (int i = 0; i < 16; i += step) {
        V a = vertex(i, j), b = vertex(i + step, j),
          c = vertex(i + step, j + step), e = vertex(i, j + step);
        face(a, b, c);
        face(a, c, e);
        if (d > 0 && d <= 6) {
          auto skirt = [](V l, V r) {
            surface(l, r, r - Y * 4, l - Y * 4, 50, .8);
          };
          if (!i)
            skirt(a, e);
          if (!j)
            skirt(a, b);
          if (i + step == 16)
            skirt(b, c);
          if (j + step == 16)
            skirt(e, c);
        }
      }
  }
}
struct StationFace {
  Point p[3];
  int tile;
  float light;
};
using Building = vector<StationFace>;
Building readStation(int i) {
  const char *paths[] = {
      "assets/divide/intake.glb", "assets/divide/exchange.glb",
      "assets/divide/array.glb",  "assets/divide/icefall.glb",
      "assets/divide/refuge.glb", "assets/divide/col.glb",
      "assets/divide/span.glb"};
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
        out.push_back(f);
      }
    }
  }
  return out;
}
struct Station {
  Building faces;
  future<Building> job;
  void submit(int i) {
    V base = i < 3 ? point(i, 0, 0) : site((i - 3) % 3);
    float d = (cam - base).len();
    if (d > 300) {
      faces.clear();
      return;
    }
    if (faces.empty()) {
      if (!job.valid())
        job = async(launch::async, readStation, i);
      if (d > 150 && job.wait_for(chrono::seconds(0)) != future_status::ready)
        return;
      faces = job.get();
      if (faces.empty())
        throw runtime_error("Invalid station GLB " + to_string(i));
    }
    if (d > 150 || !fabrication::visible(base + Y * 14, 40))
      return;
    for (auto &f : faces) {
      auto p = [&](int n) {
        auto v = f.p[n];
        v.p = v.p + base;
        return v;
      };
      tri(p(0), p(1), p(2), f.tile, f.light);
    }
  }
} stations[7];
void draw() {
  id = 0;
  stream();
  for (int i = 3; i < 6; i++)
    stations[i].submit(i);
  if (g.ascent.flags & bit(0))
    stations[6].submit(6);
  if ((cam - site(1)).len() < 80) {
    Guard guide;
    guide.p = target(3) + X * 1.4;
    guard(guide, 0, 2, -pi * .5f);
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
    Guard npc;
    npc.p = point(i, 6, -6);
    npc.p.y = floorAt(npc.p);
    guard(npc, 0, i + 1, -pi * .5f);
  }
  for (int k = 0; k < 4; k++)
    if (g.bills[k]) {
      V p = g.guards[k].p + Y * .24;
      quad(p - rightAxis * .2, rightAxis * .4, upAxis * .24,
           225 + clamp(g.bills[k], 1, 3), 1.25);
    }
  for (int k = 0; k < 4; k++)
    if ((g.guards[k].p - cam).len() < 90)
      guard(g.guards[k], k);
  weaponDrops();
  V mast = beacon + Y * floorAt(beacon);
  if ((mast - cam).len() < 115) {
    pipe(mast, mast + Y * 10, .18, 6);
    box(mast + V{-.65, 0, -.76}, {1.3, 1.65, .58}, 4);
    quad(mast + V{-.5, .67, -.78}, X, Y * .77, 16, 2);
  }
  id = 0;
}
} // namespace divide
