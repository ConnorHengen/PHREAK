// Local x runs out from the corridor. Local z stays parallel to the main route.
// All entrances occupy a level section of the survey.
namespace hall {
struct Plan {
  int sector, span, side, gun, wall, deck;
  float height;
  const char *name;
};
constexpr Plan plans[] = {
    {1, 6, 1, 3, 120, 131, 9, "FUNICULAR / COUNTERWEIGHTS"},
    {2, 2, -1, 4, 127, 198, 10, "QUARANTINE / OBSERVATION"},
    {6, 4, -1, 5, 124, 129, 13, "WEATHER / RADIOSONDE"},
    {7, 4, 1, 6, 125, 133, 9, "WARD / NIGHT DISPENSARY"},
    {8, 4, -1, 7, 126, 130, 12, "RELAY / TRANSFORMERS"}};
const Plan *plan() {
  if (!g.cave.active)
    for (auto &p : plans)
      if (p.sector == g.level)
        return &p;
  return nullptr;
}
V center(const Plan &p) {
  auto *s = mission().path + p.span;
  float z = (s[0].z + s[1].z) * .5f;
  return route(z, p.side * (section(z).r + 6.f));
}
V point(const Plan &p, float x, float y, float z) {
  return center(p) + V{p.side * x, y, z};
}
V local(const Plan &p, V a) {
  V v = a - center(p);
  v.x *= p.side;
  return v;
}
bool contains(V a) {
  auto h = plan();
  if (!h)
    return false;
  V p = local(*h, a);
  if (p.x < .3f) {
    auto s = section(a.z);
    return abs(p.z) < 1.43f && (a.x - s.x) * h->side >= s.r - .55f;
  }
  return p.x < 17.68f && abs(p.z) < 8.68f && abs(p.x - 9) + abs(p.z) < 14.55f;
}
constexpr float rise = 3.6f;
bool onLift(V p) {
  return p.x >= 5 && p.x <= 7.6f && p.z >= -4.5f && p.z <= -1.9f;
}
float deck(V a) {
  if (!contains(a))
    return -100;
  auto &h = *plan();
  V p = local(h, a);
  float y = center(h).y;
  if (onLift(p))
    return y + g.hallLift;
  if (p.x >= 13 && p.x <= 15.4f && p.z >= -4.5f && p.z < 4.5f)
    return y + .18f * clamp(int((p.z + 4.5f) / .45f) + 1, 1, 20);
  if ((p.x >= 3 && p.x <= 15.4f && p.z >= 4.5f && p.z <= 6.5f) ||
      (p.x >= 3 && p.x <= 12.7f && p.z <= -4.5f && p.z >= -6.5f) ||
      (p.x >= 3 && p.x <= 5 && abs(p.z) < 4.5f))
    return y + rise;
  return -100;
}
V rack(const Plan &p) { return point(p, 11.65f, rise, -5.52f); }
bool atRack() {
  auto h = plan();
  return h && !g.hallTaken && (g.p - rack(*h)).len() < 1.45f;
}
bool panel() {
  auto h = plan();
  if (!h || g.hallDirection)
    return false;
  auto p = local(*h, g.p);
  return p.x >= 4.1f && p.x <= 7.65f && p.z >= -5.4f && p.z <= -1.9f &&
         (abs(p.y) < .15f || abs(p.y - rise) < .15f);
}
void move(float dt) {
  if (!g.hallDirection || !plan())
    return;
  auto p = local(*plan(), g.p);
  bool rider = onLift(p) && abs(p.y - g.hallLift) < .09f && abs(g.vy) < .1f;
  float old = g.hallLift;
  float next = clamp(old + dt * g.hallDirection * 1.7f, 0.f, rise);
  if (!rider && onLift(p) && p.y < old && next < p.y + 2.1f) {
    g.hallDirection = 1;
    return;
  }
  g.hallLift = next;
  if (rider)
    g.p.y += next - old;
  if (next == 0 || next == rise)
    g.hallDirection = 0;
}
bool blocked(V a) {
  auto h = plan();
  if (!h)
    return false;
  V p = local(*h, a);
  return (p.x < 0 && p.y > 3.52f) || p.y < -.21f || p.y > h->height ||
         hypot(p.x - 9, p.z) < 1.65f;
}
void draw(const Plan &p, V l, V r, float ceiling) {
  V o = center(p), u = X * float(p.side);
  auto at = [&](float x, float y, float z) {
    return o + u * x + Y * y + Z * z;
  };
  auto wall = [&](V a, V b, float h, int mat) {
    quad(a, b - a, Y * h, mat, 1.14, 2.25);
  };
  V a = l + (r - l) * ((o.z - 1.8f - l.z) / (r.z - l.z)),
    b = l + (r - l) * ((o.z + 1.8f - l.z) / (r.z - l.z));
  wall(l, a, ceiling, p.wall);
  wall(b, r, ceiling, p.wall);
  wall(a + Y * 3.6f, b + Y * 3.6f, ceiling - 3.6f, p.wall);
  for (auto q : {a, b}) {
    V end = at(0, 0, q.z - o.z);
    wall(q, end, 3.6f, 232);
    pipe(q, q + Y * 3.6f, .14, 6);
    pipe(q + Y * 3.4f, end + Y * 3.4f, .05, 94, 2);
  }
  for (float y : {0.f, 3.6f})
    surface(a + Y * y, b + Y * y, at(0, y, 1.8f), at(0, y, -1.8f), p.deck);
  pipe(a + Y * 3.51f, b + Y * 3.51f, .11, 94, 2);
  V corners[] = {at(0, 0, 1.8), at(0, 0, 6),   at(3, 0, 9),   at(15, 0, 9),
                 at(18, 0, 6),  at(18, 0, -6), at(15, 0, -9), at(3, 0, -9),
                 at(0, 0, -6),  at(0, 0, -1.8)};
  for (int i = 0; i < 10; i++) {
    V v = corners[i], w = corners[(i + 1) % 10], c = at(9, 0, 0);
    if (i < 9)
      wall(v, w, p.height, p.wall);
    else
      wall(v + Y * 3.6f, w + Y * 3.6f, p.height - 3.6f, p.wall);
    for (float y : {0.f, p.height}) {
      auto pt = [&](V pos) {
        return Point{pos + Y * y, pos.x * .4f, pos.z * .4f};
      };
      tri(pt(c), pt(v), pt(w), y ? 7 : p.deck, y ? .67 : 1.23);
    }
    pipe(v, v + Y * p.height, .19, 4);
    pipe(v + Y * (p.height - .6f), c + Y * (p.height - .6f), .14, 9);
    if (i < 9)
      pipe(v + Y * 4.97f, w + Y * 4.97f, .046, 94, 2);
  }
  auto slab = [&](float x, float z, float w, float d, float y, int mat) {
    V start = at(x, y, z), end = start + u * w;
    box((p.side > 0 ? start : end) - Y * .29f, {w, .29f, d}, mat, 1.1, 1.8);
    pipe(start - Y * .2f, end - Y * .2f, .045, 6);
  };
  slab(3, 4.5, 12.4, 2, rise, p.deck);
  slab(3, -6.5, 9.7, 2, rise, p.deck);
  slab(3, -4.5, 2, 9, rise, p.deck);
  for (int j = 0; j < 20; j++)
    slab(13, -4.5f + j * .45f, 2.4, .45, (j + 1) * .18f, 5);
  for (float x : {13.f, 15.4f})
    pipe(at(x, .9, -4.5), at(x, 4.5, 4.5), .048, 6);
  for (float x : {7.55f, 8.45f})
    pipe(at(x, 0, 4.27), at(x, 4.1, 4.27), .05, 6);
  for (int j = 0; j < 12; j++)
    pipe(at(7.55, .24 + j * .29, 4.27), at(8.45, .24 + j * .29, 4.27), .036, 4);
  slab(5, -4.5, 2.6, 2.6, g.hallLift, 9);
  for (float x : {5.f, 7.6f})
    pipe(at(x, 0, -1.91), at(x, p.height, -1.91), .082, 4);
  for (float y : {0.f, rise})
    quad(at(5, y + .85, -2.12), Z * .41, Y * .64, 230, 1.56);
  for (float x : {3.1f, 12.45f, 15.1f})
    pipe(at(x, 0, 5.95), at(x, rise, 5.95), .115, 4);
  for (float z : {6.52f, -6.52f}) {
    V v = at(3, rise, z), w = at(z < 0 ? 12.7 : 15.4, rise, z);
    pipe(v + Y * .89f, w + Y * .89f, .05, 4);
    for (int j = 0; j <= 6; j++) {
      V t = v + (w - v) * (j / 6.f);
      pipe(t, t + Y * .89f, .032, 4);
    }
  }
  V c = at(9, 0, 0);
  pipe(c, c + Y * .45f, 1.55, 9);
  if (p.sector == 6) {
    pipe(c, c + Y * 10, .25, 4);
    for (int i = 0; i < 5; i++) {
      V dir = X.yaw(clockTime * .43f + i * 1.257f);
      pipe(c + Y * 6, c + Y * 6 + dir * 2.8f, .08, 6);
      pipe(c + Y * 5.5f + dir * 2.8f, c + Y * 6.5f + dir * 2.8f, .36, 94, 2);
    }
  } else if (p.sector == 2 || p.sector == 7) {
    for (int i = 0; i < 3; i++) {
      V q = c + X.yaw(2.094f * i) * .76f;
      pipe(q, q + Y * 5.6f, .57, 39);
      pipe(q + Y * .72f, q + Y * 5.2f, .59, p.sector == 2 ? 14 : 127, 1.8);
    }
  } else {
    pipe(c, c + Y * p.height, 1.12, p.sector == 1 ? 4 : 9);
    for (int j = 0; j < 10; j++)
      pipe(c + Y * (.8f + j * .62f), c + Y * (1.f + j * .62f), 1.42,
           p.sector == 8 ? 94 : 6, 1.6);
  }
  V k = rack(p);
  box(k - V{.72, 0, .4}, {1.44, .81, .8}, 39);
  if (!g.hallTaken) {
    quad(k + V{-.68, .82, -.38}, X * 1.36, Z * .76, 94, 1.7);
    fieldGun(p.gun, k + Y * (1.19f + .04f * sin(3 * clockTime)), X, Y);
  }
}
} // namespace hall
