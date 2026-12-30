namespace range3d {
// Static heights are paged in 32 m cells. Only footprints displace the live
// mesh.
struct Chunk {
  float y[33][33];
  unsigned frame;
};
map<pair<int, int>, Chunk> pages;
unsigned frame;
void terrain() {
  ++frame;
  int bx = int(floor(cam.x / 32)), bz = int(floor(cam.z / 32));
  for (int i = bx - 4; i <= bx + 4; i++)
    for (int j = bz - 4; j <= bz + 4; j++) {
      if (j >= 0)
        continue;
      int x = i * 32, z = j * 32;
      V mid{float(x + 16), surfaceY(x + 16, z + 16), float(z + 16)};
      float r = (mid - cam).len();
      if (r > 171 || (!fabrication::visible(mid, 44) && r > 45))
        continue;
      int step = r < 34 ? 1 : r < 70 ? 2 : 4;
      auto [it, added] = pages.try_emplace({i, j});
      Chunk &tile = it->second;
      tile.frame = frame;
      if (added)
        for (int u = 0; u <= 32; u++)
          for (int v = 0; v <= 32; v++)
            tile.y[u][v] = floorY({float(x + u), 0, float(z + v)});
      auto point = [&](int u, int v) {
        V p{float(x + u), tile.y[u][v], float(z + v)};
        if (!inside(p) &&
            (abs(p.x - sites[nearest(p.x)].x) > 8 || abs(p.z - centre - 5) > 7))
          p.y += powder::depthAt(p) * (1 - .94f * powder::sink(p.x, p.z));
        return Point{p, p.x * .44f, p.z * .44f};
      };
      for (int u = 0; u < 32; u += step)
        for (int v = 0; v < 32 && z + v < -22; v += step) {
          int t = min(v + step, -22 - z);
          Point a = point(u, v), b = point(u + step, v), c = point(u + step, t),
                d = point(u, t);
          V normal = (b.p - a.p).cross(d.p - a.p).unit();
          float light = .85f + .42f * abs(normal.y) + .26f * normal.x;
          int mat = abs(normal.y) < .6f ? 253 : 48;
          tri(a, b, c, mat, light);
          tri(a, c, d, mat, light);
          if (!u || !v || u + step == 32 || t == 32) {
            auto skirt = [](Point a, Point b) {
              surface(a.p, b.p, b.p - Y * 3, a.p - Y * 3, 252);
            };
            if (!u)
              skirt(a, d);
            if (!v)
              skirt(a, b);
            if (u + step == 32)
              skirt(b, c);
            if (t == 32)
              skirt(c, d);
          }
        }
    }
  for (auto it = pages.begin(); it != pages.end();)
    if (frame - it->second.frame > 6)
      it = pages.erase(it);
    else
      ++it;
}
void building(int i) {
  V o = sites[i];
  auto p = [&](float x, float y, float z) { return o + V{x, y, z}; };
  auto b = [&](float x, float y, float z, float w, float h, float d, int m,
               float l = 1.15f) { box(p(x, y, z), {w, h, d}, m, l); };
  float h = i == 1 ? 7 : 3.6f;
  int wall = i == 0 ? 120 : i == 1 ? 7 : 131;
  b(-7, -.36, -1, 14, .42, 12, 5);
  for (float z : {-1.f, 11.f}) {
    for (float x : {-7.f, 1.7f})
      b(x, 0, z - .14, 5.3, h, .28, wall);
    b(-1.7, 2.85, z - .14, 3.4, h - 2.85, .28, wall);
    b(-1.4, 2.75, z - .24, 2.8, .1, .48, 63, 2);
    for (float x : {-1.78f, 1.62f})
      b(x, 0, z - .27, .16, 2.8, .54, 110);
  }
  for (float s : {-1.f, 1.f}) {
    b(7 * s - .12, 0, -1, .24, 1.35, 12, wall);
    b(7 * s - .12, 2.5, -1, .24, h - 2.5, 12, wall);
    for (int j = 0; j < 4; j++) {
      float z = -1 + 3 * j;
      b(7 * s - .06, 1.35, z, .12, 1.15, 3, 168);
      b(7 * s - .21, 0, z, .42, h, .33, 6);
    }
  }
  b(-4.1, 0, 5.4, 2.2, 1, 1.2, 6);
  b(-3.75, 1, 6, 1.5, 1.24, .56, 4);
  quad(p(-3.59, 1.22, 5.99), X * 1.18, Y * .84, 16 + i, 1.7);
  b(-3.5, 1, 5.44, 1, .08, .48, 17);
  if (i == 0) {
    // Alpine lodge, exposed rafters and two sleeping bays.
    for (float s : {-1.f, 1.f}) {
      surface(p(0, 6, -2), p(0, 6, 12), p(8 * s, 3.25, 12), p(8 * s, 3.25, -2),
              4);
      for (float z : {-1.f, 11.f})
        tri({p(0, 6, z), 0, 0}, {p(7 * s, h, z), 2, 1}, {p(0, h, z), 0, 1}, 120,
            1.25);
      for (int j = 0; j <= 4; j++)
        pipe(p(0, 5.8, -1 + j * 3), p(7 * s, 3.4, -1 + j * 3), .13, 6);
      for (float z : {1.4f, 5.5f})
        for (float y : {.4f, 1.78f}) {
          b(5.9 * s - .75, y, z, 1.5, .22, 3, 131);
          b(5.9 * s - .65, y + .22, z, 1.3, .22, .52, 252);
        }
    }
    pipe(p(4, 0, 9), p(4, 7, 9), .21, 6);
  } else if (i == 1) {
    // Sawtooth freight shed, suspended hoist and cargo conveyors.
    for (int j = 0; j < 3; j++) {
      float z = -1 + j * 4;
      surface(p(-7, h, z), p(7, h, z), p(7, h + 2, z + 4), p(-7, h + 2, z + 4),
              7);
      b(-7, h, z + 3.95, 14, 2, .1, 168);
      for (float x : {-7.f, 7.f})
        tri({p(x, h, z), 0, 0}, {p(x, h, z + 4), 2, 0},
            {p(x, h + 2, z + 4), 2, 1}, 7, 1);
    }
    b(-6.9, 5.9, 4, 13.8, .55, .72, 110);
    for (float x : {3.f, 5.f})
      pipe(p(x, 2.6, 4), p(x, 6, 4), .065, 4);
    b(2.5, 1.1, 3, 3, 1.6, 2, 24);
    for (int j = 0; j < 15; j++)
      pipe(p(2.4, .92, 2.3 + j * .36), p(5.55, .92, 2.3 + j * .36), .14, 6);
  } else {
    // Ice monitoring station with segmented dome and sampling core.
    b(-7, h, -1, 14, .25, 12, 7);
    auto shell = [&](int j, int k) {
      float a = k * pi / 12;
      return p(0, h + .2 + 5 * sin(a), 5) + X.yaw(j * pi / 10) * (5 * cos(a));
    };
    for (int j = 0; j < 20; j++)
      for (int k = 0; k < 6; k++)
        surface(shell(j, k), shell(j + 1, k), shell(j + 1, k + 1),
                shell(j, k + 1), k == 1 ? 168 : 131, 1.3);
    pipe(p(3.6, 0, 5), p(3.6, h, 5), 1.35, 253);
    for (float y : {0.f, .5f, 2.9f, 3.4f})
      pipe(p(3.6, y, 5), p(3.6, y + .2, 5), 1.54, 6);
  }
  for (float z : {1.f, 8.f})
    b(-1, h - .22, z, 2, .13, .36, 63, 2.3);
}
void buildings() {
  for (int i = 0; i < 3; i++)
    if (kits::baking || (sites[i] - cam).len() < 130)
      kits::draw(i == 0   ? "base-lodge"
                 : i == 1 ? "freight-shed"
                          : "ice-lab",
                 [i] { building(i); });
}
void draw() {
  if (cam.z > 15)
    return;
  terrain();
  if (!g.level)
    buildings();
  else
    for (int i = 0; i < 3; i++)
      if ((sites[i] - cam).len() < 130)
        building(i);
  for (int i = 1; i <= 16; i++)
    if (abs(cam.x - i * 640) < 95)
      ridge::shelter(i, origin(i), false, i == 16);
  if (cam.z > -105) {
    for (float x : {-7.f, 3.f})
      box({x, 0, -48}, {4, 5, .65}, 7);
    box({-3, 3.8, -48}, {6, 1.2, .65}, 7);
    if (g.ascent.remote || ((g.ascent.flags & 16) && !(g.ascent.flags & 4)))
      box({-3, 0, -48}, {6, 3.8, .43}, 110);
    for (float x : {-7.f, 7.f})
      quad({x, -1, -60}, Z * 38, Y * 6, 120);
  }
  for (float w : {54.f, -39.f}) {
    float z = centre + w;
    if (abs(cam.x - 220) < 110)
      for (float k : {-2.5f, 2.5f}) {
        for (int j = 190; j < 250; j += 3) {
          V a{float(j), surfaceY(j, z + k), z + k},
              b{float(j + 3), surfaceY(j + 3, z + k), z + k};
          pipe(a, a + Y * 1.3, .07, 6);
          pipe(a + Y, b + Y, .05, 110, 1.6);
        }
      }
  }
  for (int i = 0; i < 2; i++) {
    if (cam.x < sites[i].x - 100 || cam.x > sites[i + 1].x + 100)
      continue;
    for (int j = 0; j < 32; j++) {
      V a = rideAt(i, j / 32.f), b = rideAt(i, (j + 1) / 32.f);
      if ((cam - a).len() > 95)
        continue;
      for (float w : {-.7f, .7f})
        pipe(a + V{0, 4, w}, b + V{0, 4, w}, .065, 4);
      if (j % 8 == 0) {
        V foot = a + Z * 2;
        foot.y = floorY(foot);
        pipe(foot, a + Z * 2 + Y * 4.5, .26, 6);
        pipe(a + Z * 2 + Y * 4, a - Z + Y * 4, .17, 110);
      }
    }
    V a = rideAt(i, g.ascent.car[i]);
    if ((a - cam).len() < 92) {
      box(a - V{1.7, .21, 1.7}, {3.4, .22, 3.4}, 5);
      box(a + V{-1.7, 2.8, -1.7}, {3.4, .24, 3.4}, 110);
      for (float s : {-1.f, 1.f})
        for (float t : {-1.f, 1.f}) {
          V b = a + V{s * 1.6f, 0, t * 1.6f};
          pipe(b, b + Y * 2.85, .07, 6);
          pipe(b + Y * 2.85, a + Y * 4, .07, 4);
        }
    }
  }
  for (int i = 0; i < 3; i++) {
    Guard walkerModel;
    walkerModel.p = walker(i, g.ascent.party);
    if ((walkerModel.p - cam).len() < 55) {
      walkerModel.phase = clockTime * 5 + i;
      guard(walkerModel, 0, i + 1, g.ascent.back ? -pi * .5f : pi * .5f);
    }
  }
  // Fractured buttresses on the windward wall, clear of the walking surface.
  for (int x = int(cam.x) - 76; x < int(cam.x) + 76; x++)
    if (x % 9 == 0) {
      float z = channel(x) - 92 - 9 * cos(.15f * x);
      V foot{float(x), surfaceY(x, z) - 4, z};
      V tip = foot + V{3 * sin(.21f * x), 16 + 9 * cos(.08f * x), 4};
      for (int j = 0; j < 6; j++) {
        V a = X.yaw(j * pi / 3), b = X.yaw((j + 1) * pi / 3);
        surface(foot + a * 6, foot + b * 6, tip + b * 1.4, tip + a * 1.4,
                j % 3 ? 253 : 50, .83 + .11 * j);
        tri({tip + a * 1.4, 0, 0}, {tip + b * 1.4, 1, 0},
            {tip + Y * 1.5, .5, 1}, 252, 1.35);
      }
    }
  for (int x = int(cam.x) - 68; x < cam.x + 68; x++)
    if (x % 18 == 0 && abs(x - 640 * post(x)) > 16) {
      float z = channel(x) + ((x > 153 && x < 265) ? 54 : 8);
      V a{float(x), surfaceY(x, z), z};
      pipe(a, a + Y * 2.6, .07, 6);
      pipe(a + Y * 2, a + Y * 2.58, .09, 110, 2);
    }
}
} // namespace range3d
