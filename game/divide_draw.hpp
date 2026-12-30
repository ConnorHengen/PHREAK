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
    auto vertex = [&](int i, int j) {
      V p{float(x + i), tile.grid[j][i], float(z + j)};
      if (d < 3 && room(p) < 0)
        p.y += .16f * powder::depthAt(p) * (1 - powder::sink(p.x, p.z));
      return p;
    };
    auto face = [](V a, V b, V c) {
      V n = (b - a).cross(c - a).unit();
      bool inside = room((a + b + c) * (1.f / 3)) >= 0;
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
void draw() {
  id = 0;
  stream();
  for (int i = 0; i < 3; i++) {
    if ((cam - point(i, 0, 0)).len() > 145)
      continue;
    for (auto b : model[i])
      if (!open(b))
        box(b.a, b.b - b.a, b.tile, b.gain, (b.b - b.a).len() > 5 ? 2.8f : 0);
    auto p = [&](float x, float y, float z) { return point(i, x, z) + Y * y; };
    // Paired mains, pipe saddles and hoists above the ramp.
    for (int s : {-1, 1}) {
      for (int k = 0; k < 3; k++)
        pipe(p(10 * s, 15 + k, -19), p(10 * s, 15 + k, 19), .29, 4);
      for (int k = -2; k <= 2; k++) {
        pipe(p(10 * s, 15, k * 6), p(10 * s, 19, k * 6), .1, 6);
        pipe(p(10 * s, 18, k * 6), p(6 * s, 19, k * 6), .15, 6);
      }
    }
    if (i == 1) {
      // A sequence of uneven rock vaults covers the approach to the station.
      for (int j = 0; j < 8; j++)
        for (int k = 0; k < 10; k++) {
          auto vault = [&](int j, int k) {
            float a = k * pi / 10;
            return p((8 + .7f * sin(j)) * cos(a), -1 + (8 + cos(j)) * sin(a),
                     -20 - j);
          };
          surface(vault(j, k), vault(j + 1, k), vault(j + 1, k + 1),
                  vault(j, k + 1), k % 3 ? 50 : 253, .97);
        }
    }
    if (i == 2)
      for (int j = -1; j <= 1; j++) {
        V mast = p(j * 6, 23, 2);
        pipe(mast, mast + Y * (13 - j * j * 5), .21, 6);
        for (int a = 0; a < 4; a++)
          pipe(mast + Y * (7 - a) - X * 2, mast + Y * (7 - a) + X * 2, .09, 4);
      }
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
