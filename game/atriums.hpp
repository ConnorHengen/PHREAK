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
    {2, 2, -1, 4, 127, 129, 10, "QUARANTINE / OBSERVATION"},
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
// Clockwise convex footprints, starting at the north jamb. Both the collision
// inset and the wall mesh use this survey, including the angled return walls.
using Outline = vector<V>;
const Outline &outline(const Plan &h) {
  static const Outline shapes[] = {{{0, 0, 1.8},
                                    {0, 0, 7},
                                    {4, 0, 9},
                                    {16, 0, 9},
                                    {22, 0, 5},
                                    {22, 0, -5},
                                    {16, 0, -9},
                                    {2, 0, -9},
                                    {0, 0, -7},
                                    {0, 0, -1.8}},
                                   {{0, 0, 1.8},
                                    {0, 0, 5},
                                    {3, 0, 9},
                                    {9, 0, 11},
                                    {14, 0, 10},
                                    {18, 0, 7},
                                    {20, 0, 3},
                                    {20, 0, -3},
                                    {18, 0, -7},
                                    {14, 0, -10},
                                    {9, 0, -11},
                                    {3, 0, -9},
                                    {0, 0, -5},
                                    {0, 0, -1.8}},
                                   {{0, 0, 1.8},
                                    {0, 0, 4},
                                    {2, 0, 8},
                                    {6, 0, 11},
                                    {12, 0, 11},
                                    {16, 0, 8},
                                    {19, 0, 4},
                                    {19, 0, -4},
                                    {16, 0, -8},
                                    {12, 0, -11},
                                    {6, 0, -11},
                                    {2, 0, -8},
                                    {0, 0, -4},
                                    {0, 0, -1.8}},
                                   {{0, 0, 1.8},
                                    {0, 0, 8},
                                    {14, 0, 12},
                                    {18, 0, 8},
                                    {18, 0, -7},
                                    {0, 0, -8},
                                    {0, 0, -1.8}},
                                   {{0, 0, 1.8},
                                    {0, 0, 6},
                                    {4, 0, 10},
                                    {20, 0, 10},
                                    {20, 0, -11},
                                    {7, 0, -11},
                                    {0, 0, -7},
                                    {0, 0, -1.8}}};
  return shapes[h.gun - 3];
}
bool upper(const Plan &h, V p) {
  // Each branch rejoins the old gallery at one or both ends.
  switch (h.sector) {
  case 1:
    return p.x >= 15.4f && p.x <= 20.5f && p.z >= 3 && p.z <= 5;
  case 2:
    return (p.x >= 9 && hypot(p.x - 9, p.z) <= 3.9f &&
            hypot(p.x - 9, p.z) >= 2.62f && p.x < 13) ||
           (p.x >= 8 && p.x <= 9 && abs(p.z) >= 2.62f && abs(p.z) <= 4.5f);
  case 6:
    return p.x >= 7 && p.x <= 11 && abs(p.z) >= 3.35f && abs(p.z) <= 4.5f;
  case 7:
    return p.x >= 9 && p.x <= 11 && abs(p.z) <= 4.5f;
  default:
    return p.x >= 10 && p.x <= 18.5f && p.z >= -8.5f && p.z <= -6.5f;
  }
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
  if (p.x > 22 || abs(p.z) > 12)
    return false;
  auto &path = outline(*h);
  for (size_t i = 1; i < path.size(); ++i) {
    V d = path[i] - path[i - 1], v = p - path[i - 1];
    if (d.z * v.x - d.x * v.z < .30f * d.len())
      return false;
  }
  return true;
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
    return y + rise * (p.z + 4.5f) / 9.f;
  if ((p.x >= 3 && p.x <= 15.4f && p.z >= 4.5f && p.z <= 6.5f) ||
      (p.x >= 3 && p.x <= 12.7f && p.z <= -4.5f && p.z >= -6.5f) ||
      (p.x >= 3 && p.x <= 5 && abs(p.z) < 4.5f))
    return y + rise;
  return upper(h, p) ? y + rise : -100;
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
bool fixture(const Plan &h, V p) {
  if (p.y > rise - .2f && h.sector == 7)
    return false;
  switch (h.sector) {
  case 1:
    return (abs(p.x - 9) < 1.44f && abs(p.z) < 1.78f) ||
           (p.x > 19 && abs(p.z) < 2);
  case 2:
    return hypot(p.x - 9, p.z) < 2.05f;
  case 6:
    return hypot(p.x - 9, p.z) < 1.8f;
  case 7:
    return abs(p.x - 9) < 2.3f && abs(p.z) < 1.1f;
  default:
    return abs(p.x - 9.8f) < 1.54f && abs(p.z) < 3.5f;
  }
}
// Rectangular structural members in arbitrary orientations.
void girder(V a, V b, float r, int mat, float light = 1) {
  V d = b - a, n = d.unit(), x = n.cross(abs(n.y) > .95f ? Z : Y).unit() * r,
    y = n.cross(x);
  V o = a - x - y;
  quad(o, d, x * 2, mat, .7f * light, 1.5);
  quad(o + y * 2, d, x * 2, mat, light, 1.5);
  quad(o, d, y * 2, mat, .84f * light, 1.5);
  quad(o + x * 2, d, y * 2, mat, light, 1.5);
  for (V v : {o, o + d})
    quad(v, x * 2, y * 2, mat, light);
}
bool blocked(V a) {
  auto h = plan();
  if (!h)
    return false;
  V p = local(*h, a);
  return (p.x < 0 && p.y > 3.52f) || p.y < -.21f || p.y > h->height ||
         fixture(*h, p);
}
void draw(const Plan &p, V l, V r, float ceiling) {
  V o = center(p), u = X * float(p.side);
  auto at = [&](float x, float y, float z) {
    return o + u * x + Y * y + Z * z;
  };
  int accent = p.sector == 1   ? 123
               : p.sector == 2 ? 127
               : p.sector == 6 ? 124
               : p.sector == 7 ? 121
                               : 122;
  kits::draw("atrium", [&] {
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
    const auto &path = outline(p);
    V hub = at(9, 0, 0);
    // Vault sections run from the spring line up to a raised lantern.
    auto roof = [&](V v, int j) {
      float t = j * .25f;
      float y = p.height + (p.sector == 6   ? 5 * sqrt(t)
                            : p.sector == 2 ? 3 * sin(t * pi * .5f)
                            : p.sector == 1 ? 2.8f * t
                            : p.sector == 8 ? 1.9f * t
                                            : .8f * t);
      return v + (hub - v) * (.77f * t) + Y * y;
    };
    for (size_t i = 0; i < path.size(); ++i) {
      auto pos = [&](V q) { return at(q.x, 0, q.z); };
      V v = pos(path[i]), w = pos(path[(i + 1) % path.size()]);
      V edge = w - v, n = Y.cross(edge).unit() * float(p.side);
      bool opening = i + 1 == path.size();
      float sill = opening ? rise : 0;
      auto band = [&](float lo, float hi, int mat, float gain) {
        quad(v + Y * lo, edge, Y * (hi - lo), mat, gain, 2.1);
      };
      if (!opening) {
        band(0, .4, 126, .78);
        band(.4, 1.45, accent, 1.25);
        band(1.45, 3.6, p.wall, 1.37);
        girder(v + Y * 1.45, w + Y * 1.45, .052, 232);
      }
      band(3.6, 5.7, p.wall, 1.46);
      band(5.7, 6.2, accent, 1.5);
      band(6.2, p.height, 126, .89);
      girder(v + Y * sill, v + Y * p.height, .19, 232);
      girder(v + Y * 5.7, w + Y * 5.7, .12, 232);
      int bays = max(1, int(edge.len() / 2.6f));
      for (int j = 0; j < bays; j++) {
        V f = v + edge * ((j + .5f) / bays) + n * .06f;
        V width = edge * (.76f / bays);
        V sillPoint = f - width * .5f + Y * 6.54f;
        if (p.sector == 6) {
          // Frosted clerestory with splayed mullions.
          quad(sillPoint, width, Y * 1.48, 49, 2);
          girder(f + Y * 6.5, f + Y * 8.05, .055, 232);
          girder(f - width * .5 + Y * 6.42, f + width * .5 + Y * 6.42, .078,
                 224, 1.8);
        } else if (p.sector == 7) {
          // Partitioned clerks' cabinets with alternating painted panels.
          quad(sillPoint, width, Y * 1.48, 133, 1.32);
          for (int k = 0; k < 3; k++) {
            V a = sillPoint + width * (k / 3.f) + n * .04;
            quad(a, width * .315, Y * 1.42, k == 1 ? 127 : 121, 1.55);
            girder(a + width * .12 + Y * .17 + n * .06,
                   a + width * .21 + Y * .17 + n * .06, .041, 232);
          }
        } else if (p.sector == 2) {
          quad(sillPoint, width, Y * 1.48, 126);
          quad(sillPoint + width * .08 + Y * .1 + n * .025, width * .84,
               Y * 1.28, j % 2 ? 60 : 95, 1.84);
        } else if (p.sector == 1) {
          girder(f + Y * 6, f + Y * 8.7, .17, 123);
          for (int sign : {-1, 1})
            girder(f + Y * 6.3, f + Y * 8.6 + width * (.5 * sign), .09, 232);
        } else {
          quad(sillPoint, width, Y * 1.48, 233, 1.35);
          for (float z : {.1f, .9f})
            quad(sillPoint + width * z + Y * 1.53, width * .09, Y * .21, 63,
                 1.8);
        }
        girder(f - width * .5f + Y * 6.29f, f + width * .5f + Y * 6.29f, .068,
               94, 2);
        if (!opening && j % 2 == 0) {
          V panel = f - edge.unit() * .41f + Y * 1.78f;
          int face = p.sector == 1   ? 62
                     : p.sector == 6 ? 60
                     : p.sector == 2 ? 95
                     : p.sector == 7 ? 127
                                     : 231;
          quad(panel, edge.unit() * .82f, Y * .9, face, 1.65);
          girder(panel + Y * .97, panel + Y * .97 + edge.unit() * .82, .067,
                 232);
        }
      }
      auto pt = [](V a) { return Point{a, a.x * .4f, a.z * .4f}; };
      tri(pt(hub), pt(v), pt(w), p.deck, 1.42);
      for (int j = 0; j < 4; ++j) {
        V e = roof(v, j), f = roof(w, j), g2 = roof(v, j + 1);
        surface(e, f, roof(w, j + 1), g2, j == 3 ? accent : 120,
                j == 3 ? 1.85f : 1.f);
        girder(e, g2, .145, 232);
        if (j == 1 || j == 3)
          girder(e, f, .11, 126);
      }
      V top = roof(v, 4), end = roof(w, 4);
      girder(top, end, .12, 94, 2);
      tri(pt(hub + Y * (top.y - hub.y)), pt(top), pt(end), 129, 2.3);
    }
  });
  auto slab = [&](float x, float z, float w, float d, float y, int mat) {
    V start = at(x, y, z), end = start + u * w;
    fabrication::span(start, u * w, Z * d, mat, 1.1);
    pipe(start - Y * .2f, end - Y * .2f, .045, 6);
  };
  slab(5, -4.5, 2.6, 2.6, g.hallLift, 9);
  kits::draw("gallery", [&] {
    slab(3, 4.5, 12.4, 2, rise, p.deck);
    slab(3, -6.5, 9.7, 2, rise, p.deck);
    slab(3, -4.5, 2, 9, rise, p.deck);
    fabrication::span(at(13, 0, -4.5), u * 2.4, Z * 9 + Y * rise, 5, 1.26);
    for (float x : {13.f, 15.4f})
      pipe(at(x, .9, -4.5), at(x, 4.5, 4.5), .048, 6);
    for (float x : {7.55f, 8.45f})
      pipe(at(x, 0, 4.27), at(x, 4.1, 4.27), .05, 6);
    for (int j = 0; j < 12; j++)
      pipe(at(7.55, .24 + j * .29, 4.27), at(8.45, .24 + j * .29, 4.27), .036,
           4);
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
  });
  V c = at(9, 0, 0);
  auto rail = [&](V a, V b) {
    girder(a + Y * .96f, b + Y * .96f, .041, 232);
    girder(a + Y * .49f, b + Y * .49f, .027, accent);
    for (int i = 0; i <= 2; ++i) {
      V f = a + (b - a) * (i * .5f);
      girder(f, f + Y * .96f, .036, 232);
    }
  };
  // Stringers and braced gallery cantilevers.
  for (float x : {13.f, 15.4f}) {
    girder(at(x, -.12, -4.5), at(x, 3.48, 4.5), .12, 232);
    for (int i = 0; i <= 5; i++) {
      V a = at(x, .72f * i, -4.5f + 1.8f * i);
      girder(a, a + Y * .9, .035, 232);
    }
  }
  for (float z : {-6.37f, 6.37f})
    for (float x : {3.32f, 8.33f, 12.38f}) {
      V f = at(x, 0, z);
      girder(f, f + Y * 3.31, .14, 126);
      girder(f + Y * 1.97, f + Y * 3.21 + Z * (z > 0 ? -1.48f : 1.48f), .092,
             232);
    }
  for (float z : {-4.48f, 4.48f})
    girder(at(3, 3.39, z), at(12.7, 3.39, z), .073, 94, 2);
  if (p.sector == 1) {
    slab(15.4, 3, 5.1, 2, rise, 131);
    rail(at(15.4, rise, 5), at(20.5, rise, 5));
    rail(at(20.5, rise, 5), at(20.5, rise, 3));
    // Winding drums with flanges, spokes and twin cables geared to the lift.
    for (float x : {9.f, 20.4f}) {
      V q = at(x, 1.62, 0);
      for (float z : {-1.22f, 1.22f}) {
        V f = q + Z * z;
        girder(f - Y * 1.62, f + Y * .24, .21, 123);
        pipe(f - Z * .1, f + Z * .1, 1.28, 122);
        for (int j = 0; j < 6; j++) {
          V spoke = u * cos(j * pi / 3 + g.hallLift * .82f) +
                    Y * sin(j * pi / 3 + g.hallLift * .82f);
          girder(f + Z * (z * .10), f + Z * (z * .10) + spoke * 1.18, .058,
                 123);
        }
      }
      pipe(q - Z * 1.68, q + Z * 1.68, .245, 4);
      pipe(q - Z * 1.11, q + Z * 1.11, .94, 9);
      for (int j = -5; j <= 5; j++) {
        V f = q + Z * (j * .18);
        pipe(f - Z * .048, f + Z * .048, .99, 4);
        if (abs(j) == 4) {
          V top = f - u * .98 + Y * 5.57;
          pipe(f - u * .98, top, .05, 4);
          pipe(top, at(6.3, 7.19, -3.2 + j * .22), .05, 4);
          pipe(at(6.3, 7.19, -3.2 + j * .22),
               at(6.3, g.hallLift, -3.2 + j * .22), .048, 4);
        }
      }
    }
    for (int j = 0; j < 3; j++) {
      float x = 6 + j * 6;
      girder(at(x, 7.97, -9), at(x, 7.97, 9), .18, 123);
      for (int k = -4; k < 4; k++) {
        girder(at(x, 7.97, k * 2), at(x, 9, k * 2 + 1), .08, 123);
        girder(at(x, 9, k * 2 + 1), at(x, 7.97, k * 2 + 2), .08, 123);
      }
      girder(at(x, 9, -8), at(x, 9, 8), .12, 232);
    }
    for (int i = 0; i < 6; i++) {
      float y = 5.35f - g.hallLift * .48f + i * .29f;
      box(at(8.16, y, -.64), {1.68, .26, 1.28}, 126, 1.2);
    }
    for (float z : {-.69f, .69f})
      girder(at(9, 0, z), at(9, 9, z), .09, 123);
  } else if (p.sector == 2) {
    // Horseshoe viewing walk around the pressure vessel.
    for (int s : {-1, 1})
      slab(8, s < 0 ? -4.5 : 2.62, 1, 1.88, rise, 131);
    auto arc = [&](int j, float r) {
      float a = (j - 8) * pi / 16;
      return c + Y * rise + (u * cos(a) + Z * sin(a)) * r;
    };
    for (int i = 0; i < 16; i++) {
      V a = arc(i, 2.62), b = arc(i + 1, 2.62), d = arc(i, 3.9),
        e = arc(i + 1, 3.9);
      surface(a, b, e, d, 131, 1.55);
      surface(a - Y * .24, b - Y * .24, e - Y * .24, d - Y * .24, 126);
      for (auto pair : {make_pair(a, b), make_pair(d, e)})
        quad(pair.first, pair.second - pair.first, Y * (-.24f), 232);
      girder(a + Y * .95, b + Y * .95, .045, 4);
      girder(a, b, .055, 94, 2);
      if (i % 2 == 0)
        girder(a, a + Y * .95, .04, 4);
    }
    pipe(c, c + Y * 7.75, .58, 9);
    for (int k = 0; k < 8; k++) {
      V a = c + X.yaw(k * pi * .25) * .88f;
      pipe(a + Y * .55, a + Y * 7.52, .127, k % 2 ? 224 : 127, 1.5);
    }
    for (int k = 0; k < 24; k++) {
      V a = c + X.yaw(k * pi / 12) * 1.53f,
        b = c + X.yaw((k + 1) * pi / 12) * 1.53f;
      quad(a, b - a, Y * 7.5, 116);
    }
    for (float y : {0.f, .48f, 3.15f, 5.62f, 7.12f})
      pipe(c + Y * y, c + Y * (y + .29), 1.67, 4);
    for (int i = 0; i < 12; i++) {
      V a = c + X.yaw(i * pi / 6) * 1.56f;
      girder(a, a + Y * 7.4, .065, 232);
      pipe(a + Y * .9, a + Y * 2.88, .042, 94, 2);
    }
    for (int s : {-1, 1}) {
      V f = c + Z * (s * .8f) + Y * 7.6;
      pipe(f, f + Y * 1.35, .27, 4);
      pipe(f + Y * 1.35, at(9, 8.95, s * 11), .27, 4);
    }
  } else if (p.sector == 6) {
    for (int s : {-1, 1}) {
      slab(7, s < 0 ? -4.5 : 3.35, 4, 1.15, rise, 129);
      rail(at(7, rise, s * 3.35), at(11, rise, s * 3.35));
    }
    pipe(c, c + Y * .5, 1.5, 9);
    pipe(c, c + Y * 8.44, .17, 4);
    for (int j = 0; j < 3; j++) {
      V leg = X.yaw(2 * pi * j / 3);
      girder(c + leg * 1.38, c + Y * 5, .12, 124);
      pipe(c + Y * 5.45, c + Y * 8.6 + leg * 10, .036, 4);
    }
    // Parabolic scanning dish, segmented reflective skin and receiver tripod.
    V axis = X.yaw(clockTime * .3f), normal = (axis + Y * .72f).unit();
    V tangent = normal.cross(Y).unit(), bit = normal.cross(tangent);
    V dish = c + Y * 8.44;
    auto dishPoint = [&](int j, float r) {
      return dish + (tangent * cos(j * pi / 10) + bit * sin(j * pi / 10)) * r +
             normal * (r * r * .14f);
    };
    for (int j = 0; j < 20; j++) {
      for (float r : {0.f, 1.f, 2.f})
        surface(dishPoint(j, r), dishPoint(j + 1, r), dishPoint(j + 1, r + 1),
                dishPoint(j, r + 1), 129, 1.9);
      girder(dishPoint(j, 3), dishPoint(j + 1, 3), .065, 94, 2);
      if (j % 5 == 0)
        girder(dishPoint(j, 3), dish + normal * 2.5, .05, 232);
    }
    pipe(dish + normal * 2.3, dish + normal * 2.83, .26, 123);
  } else if (p.sector == 7) {
    slab(9, -4.5, 2, 9, rise, 133);
    // Suspended pharmacy light and ceiling hangers.
    for (int j = 0; j < 24; j++) {
      V a = c + Y * 6.62 + X.yaw(j * pi / 12) * 3.72,
        b = c + Y * 6.62 + X.yaw((j + 1) * pi / 12) * 3.72;
      girder(a, b, .18, 133);
      girder(a - Y * .21, b - Y * .21, .074, 224, 2);
      if (j % 4 == 0)
        girder(a, a + Y * 3.35, .036, 232);
    }
    for (float x : {9.f, 11.f})
      for (float z : {-3.5f, 3.5f})
        girder(at(x, 0, z), at(x, rise, z), .115, 133);
    for (float x : {9.f, 11.f})
      rail(at(x, rise, -4.5), at(x, rise, 4.5));
    // Pharmacy island with curved ends, dispenser carousels and lamp canopy.
    for (float x : {7.8f, 10.2f}) {
      V q = at(x, 0, 0);
      pipe(q, q + Y * 1.12, .78, 127);
      pipe(q + Y * 1.1, q + Y * 1.18, .83, 121);
      pipe(q, q + Y * 3.32, .1, 4);
      for (int j = 0; j < 3; j++) {
        V shelf = q + Y * (1.23 + j * .45);
        pipe(shelf, shelf + Y * .04, .66, 4);
        for (int i = 0; i < 9; i++) {
          V jar = shelf + X.yaw(i * 2 * pi / 9) * .48f;
          pipe(jar, jar + Y * .24, .098, i % 3 ? 121 : 123, 1.6);
          pipe(jar + Y * .24, jar + Y * .29, .104, 122);
        }
      }
    }
    box(at(7.8, 0, -.73), {2.4, 1.11, 1.46}, 133, 1.38, 1.2);
    for (float z : {-.76f, .76f})
      girder(at(6.8, 2.95, z), at(11.2, 2.95, z), .09, 94, 2);
  } else {
    slab(10, -8.5, 8.5, 2, rise, 131);
    rail(at(10, rise, -8.5), at(18.5, rise, -8.5));
    rail(at(18.5, rise, -8.5), at(18.5, rise, -6.5));
    for (float z : {-2.25f, 0.f, 2.25f}) {
      V q = at(9.8, 0, z);
      pipe(q, q + Y * 4.3, .81, 9);
      for (int j = 0; j < 12; j++) {
        V ring = q + Y * (.33 + j * .31);
        pipe(ring, ring + Y * .17, 1.01, 122, 1.55);
      }
      for (float x : {-.57f, .57f}) {
        V f = q + u * x + Y * 4.3;
        pipe(f, f + Y * 1.79, .14, 4);
        for (int i = 0; i < 6; i++)
          pipe(f + Y * (i * .26), f + Y * (i * .26 + .13), .31, 121, 1.6);
        pipe(f + Y * 1.79, f + Y * 3.2 + u * (x * 2), .072, 6);
      }
    }
    for (float x : {8.09f, 11.51f})
      pipe(at(x, 7.5, -11), at(x, 7.5, 10), .105, 6);
  }
  V k = rack(p);
  box(k - V{.72, 0, .4}, {1.44, .81, .8}, 126, 1.35);
  for (float x : {-.69f, .69f}) {
    V a = k + X * x - Z * .38;
    girder(a, a + Y * 1.72, .055, 232);
    girder(a + Y * 1.72, a + Y * 1.72 + Z * .73, .05, 232);
  }
  girder(k + V{-.68, 1.7, .34}, k + V{.68, 1.7, .34}, .05,
         g.hallTaken ? 126 : 224, 1.7);
  quad(k + V{-.68, .81, -.39}, X * 1.36, Y * .88, 131, 1.45);
  if (!g.hallTaken) {
    quad(k + V{-.68, .82, -.38}, X * 1.36, Z * .76, 94, 1.7);
    fieldGun(p.gun, k + Y * (1.19f + .04f * sin(3 * clockTime)), X, Y);
  }
}
} // namespace hall
