// The Black Ice traverse occupies the link between Bus B and the rescue mast.
namespace hollow {
constexpr float rise = 2.65f;
int shelf(float z) { return clamp(int(z / 14), 0, 3); }
V perch(int n) { return {100 + (n % 2 ? 2.f : -1.f), rise * n, 10.f + n * 14}; }
bool exitNear() {
  return g.cave.active && g.cave.cleared &&
         (g.p - V{100, 3 * rise, 55}).len() < 2.3f;
}
float edge(float z) { return 6.25f + .65f * sin(z * .47f); }
bool walk(V p) {
  return p.z > .1f && p.z < 56 && abs(p.x - 100) < edge(p.z) - .29f &&
         p.y + .19f >= rise * shelf(p.z);
}
void beast() {
  auto &c = g.cave;
  V o = c.beast, d = g.p - o;
  float angle = c.retreat > 0 ? 0 : atan2(d.x, d.z);
  V f = Z.yaw(angle), r = X.yaw(angle);
  float cycle = c.retreat ? clockTime * 11 : c.beat * 6;
  float swing = sin(cycle), bounce = .13f * abs(swing);
  float windup = clamp((c.beat - 1.42f) * 2, 0.f, 1.f);
  if (c.cleared) {
    o.y -= .32f;
    f = Z;
    r = X;
  }
  auto at = [&](float x, float y, float z) {
    return o + r * x + (c.cleared ? Y * z + Z * y : Y * y + f * z);
  };
  // Faceted ring mesh with taper, longitudinal fur and independent shoulder
  // swing.
  auto mass = [&](V a, V b, float width, float depth, int mat = 250) {
    V axis = (b - a).unit(), u = axis.cross(f);
    if (u.len() < .12f)
      u = axis.cross(r);
    u = u.unit();
    V v = axis.cross(u);
    auto pt = [&](int i, int j) {
      float q = i * pi / 5, t = j * .25f,
            k = j == 0 || j == 4 ? .24f
                : j == 2         ? 1.f
                                 : .82f;
      return Point{a + (b - a) * t +
                       (u * (width * cos(q)) + v * (depth * sin(q))) * k,
                   i * .2f, 1 - t};
    };
    for (int i = 0; i < 10; i++)
      for (int j = 0; j < 4; j++) {
        auto A = pt(i, j), B = pt(i + 1, j), C = pt(i + 1, j + 1),
             D = pt(i, j + 1);
        float shade =
            (c.flash > 0 ? 1.7f : .83f) + .24f * sin(i * .628f) + j * .06f;
        tri(A, B, C, mat, shade);
        tri(A, C, D, mat, shade);
      }
  };
  id = c.cleared ? 0 : 803;
  mass(at(0, .62, -.4), at(0, 2.57 + bounce, .26), .94, .64);
  mass(at(0, 1.24, .27), at(0, 2.17 + bounce, .57), .64, .3, 251);
  for (int side : {-1, 1}) {
    float s = side, k = s * swing;
    V shoulder = at(.85 * s, 2.03 + bounce, .13),
      elbow = at(1.23 * s, 1.18 + .37 * k + windup, .38 + k * .46f);
    V fist = at(1.13 * s,
                .22 + max(0.f, k) * (c.retreat ? 2.4f : .6f) + windup * 2.51f,
                .84 + .5 * k);
    mass(shoulder + Y * .43, elbow, .48, .46);
    mass(elbow + Y * .17, fist, .34, .38);
    mass(fist + Y * .28, fist - Y * .17, .27, .29, 251);
    for (int i = -1; i <= 1; i++)
      pipe(fist + r * (.12f * i), fist + r * (.12f * i) + f * .29f - Y * .13,
           .069, 251);
    V knee = at(s * .47, .61, .07 - k * .25f),
      foot = at(s * .5, .12, -.29f - k * .4f);
    mass(at(.34 * s, 1.29, -.35), knee, .36, .38);
    mass(knee + Y * .1, foot, .25, .3);
    mass(foot - f * .22, foot + f * .41, .22, .14, 251);
  }
  V skull = at(0, 2.28 + bounce, .66);
  mass(skull - Y * .52, skull + Y * .58, .51, .47);
  mass(skull + f * .36 - Y * .39, skull + f * .43 + Y * .26, .38, .24, 251);
  mass(skull + f * .53 - Y * .28, skull + f * .6, .28, .18, 9);
  for (float s : {-1.f, 1.f}) {
    V eye = skull + r * (s * .17) + f * .63 + Y * .07;
    pipe(eye, eye + f * .055, .052, 12, 3);
    pipe(eye - r * (.12 * s) + Y * .055, eye + r * (s * .19) + Y * .16, .076,
         251);
    pipe(eye - Y * .25, eye - Y * .39, .04, 250, 1.45);
    for (int j = 0; j < 6; j++) {
      V tip = skull + r * (s * (.38f + .026f * j)) - Y * (.06f * j) + f * .21;
      mass(tip + Y * .23, tip - Y * .42 + r * (.09 * s), .12, .145);
    }
  }
  id = 0;
}
void draw() {
  kits::draw("cascade", [] {
    for (int n = 0; n < 4; n++) {
      float z = n * 14, y = n * rise;
      quad({92, y, z}, X * 16, Z * 14, 252, 1, 3);
      // A frozen cascade closes the roof gap above each climb. Facets follow
      // the exact wall samples on both shelves so the sky cannot leak through.
      if (n) {
        for (float sign : {-1.f, 1.f}) {
          auto seam = [&](int l) {
            float w = edge(z) + (l == 1 ? .65f * sin(z) : l == 2 ? -1.f : 0.f);
            return V{100 + sign * (l == 3 ? 0 : w),
                     y + (l == 3 ? 9.f : l * 3.f) + .6f * sin(z * 1.7f) * l, z};
          };
          for (int l = 0; l < 3; l++)
            surface(seam(l), seam(l + 1), seam(l + 1) - Y * rise,
                    seam(l) - Y * rise, 49, 1.35);
          for (int k = 0; k < 8; ++k) {
            V base = seam(3) + (seam(2) - seam(3)) * (k * .125f);
            V tip = base - Y * (rise + .4f + .68f * sin(k * 4.f + n)) - Z * .36;
            for (int side = 0; side < 5; ++side) {
              V a = X.yaw(side * 2 * pi / 5) * .42,
                b = X.yaw((side + 1) * 2 * pi / 5) * .42;
              tri({base + a, 0, 0}, {base + b, 1, 0}, {tip, .5, 1}, 49,
                  1.16 + .33 * cos(side * 2.f));
            }
          }
        }
      }
      if (n) {
        quad({92, y - rise, z}, X * 16, Y * rise, 253, 1.2, 2.7);
        for (int k = 0; k < 13; k++) {
          V a{94.f + k, y, z - .025f};
          pipe(a, a + X * .95, .065, 252, 1.72);
        }
      }
      for (int j = 0; j < 7; j++) {
        float a = z + j * 2;
        for (float s : {-1.f, 1.f}) {
          auto vertex = [&](float b, int l) {
            float w = edge(b) + (l == 1 ? .65f * sin(b) : l == 2 ? -1.f : 0.f);
            return V{100 + s * (l == 3 ? 0 : w),
                     y + (l == 3 ? 9.f : l * 3.f) + (.6f * sin(b * 1.7f) * l),
                     b};
          };
          for (int l = 0; l < 3; l++)
            surface(vertex(a, l), vertex(a + 2, l), vertex(a + 2, l + 1),
                    vertex(a, l + 1), 253, .69f + .29f * sin(a + s + l));
          V high = vertex(a, 2);
          for (int k = 0; k < 3; k++) {
            V tip = high - X * (s * k * .29f) + Z * (k * .24f);
            for (int i = 0; i < 6; i++)
              tri({tip + X.yaw(i * pi / 3) * .19, 0, 0},
                  {tip + X.yaw((i + 1) * pi / 3) * .19, 1, 0},
                  {tip - Y * (1.2f + .85f * sin(a + k)), .5, 1}, 253, 1.56);
          }
        }
      }
      if (n)
        quad({92, y + 5.7f, z}, X * 16, Y * 7, 253, .57, 3);
      for (float side : {-1.f, 1.f}) {
        V lamp{100 + side * 4.7f, y, z + 2};
        pipe(lamp, lamp + Y * .74, .12, 4);
        pipe(lamp + Y * .74, lamp + Y * 1.03, .15, 12, 2);
      }
    }
    for (float z : {0.f, 56.f})
      quad({92, 0, z}, X * 16, Y * 19, 253, .77, 3);
    box({98.4, 3 * rise, 55.7}, {3.2, 3.4, .28}, 22);
  });
  if (kits::baking)
    return;
  pipe({98.5, 3 * rise + 3, 55.6}, {101.5, 3 * rise + 3, 55.6}, .065,
       g.cave.cleared ? 94 : 12, 2);
  beast();
}
} // namespace hollow
