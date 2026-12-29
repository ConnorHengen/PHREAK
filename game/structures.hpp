// Cross-section sampled at the same stations for the roof skin, end caps
// and structural ribs. The pool has a lower spring line than the mall.
namespace structure {
using hall::girder;
void lantern(float x, float y, float z, float radius, float depth, float height,
             int bays, int skin) {
  auto curve = [&](int k, float along) {
    float a = k * pi / 16;
    return V{x - radius * cos(a), y + height * sin(a), z + along};
  };
  for (int k = 0; k < 16; k++) {
    V a = curve(k, 0), b = curve(k + 1, 0);
    quad(a, b - a, Z * depth, skin, 1.32f, 5);
    girder(a, a + Z * depth, .075, 232);
    for (int j = 0; j <= bays; j++) {
      V d = Z * (depth * j / bays);
      girder(a + d, b + d, .135, 196);
      if (j == 0 || j == bays) {
        V base{x, y, z + d.z};
        tri({base, .5, 1}, {a + d, k / 16.f, 1 - sin(k * pi / 16)},
            {b + d, (k + 1) / 16.f, 1 - sin((k + 1) * pi / 16)}, 129, 1.5);
      }
    }
  }
  for (int s : {-1, 1}) {
    V rim{x + s * radius, y, z};
    girder(rim, rim + Z * depth, .21, 232);
    for (int j = 0; j < bays; j++) {
      V t = rim + Z * (depth * j / bays);
      girder(t - Y * 1.35, t - X * (s * 1.6f), .14, 196);
    }
  }
}
void hoist() {
  // Twin rails carry a traversing trolley over the receiving apron.
  for (float x : {-6.61f, 6.61f})
    girder({x, 8, -22}, {x, 8, -1}, .2, 123);
  for (float z : {-11.f, -8.8f}) {
    girder({-6.6, 8.32, z}, {6.6, 8.32, z}, .18, 123);
    girder({-6.6, 9.58, z}, {6.6, 9.58, z}, .13, 123);
    for (int j = 0; j < 12; j++) {
      V a{-6.6f + j * 1.1f, 8.32f, z};
      girder(a, a + V{.55, 1.26, 0}, .075, 123);
      girder(a + V{.55, 1.26, 0}, a + X * 1.1, .075, 123);
    }
  }
  V top{3.7f * sin(clockTime * .19f), 8.38f, -9.9f};
  V pallet = top - Y * (3.48f + .38f * sin(clockTime * .48f));
  box(top - V{1, .3, 1.36}, {2, .54, 2.72}, 126, 1.4, 1);
  pipe(top - Y * .48 - Z * .85, top - Y * .48 + Z * .85, .4, 4);
  box(pallet - V{1.26, 0, .93}, {2.52, 1.53, 1.86}, 8, 1.26, 1.55);
  for (float dx : {-.93f, .93f}) {
    V p = pallet + X * dx;
    girder(p - Z * 1.04, p + Z * 1.04, .08, 123);
    for (float dz : {-.98f, .98f}) {
      V b = p + Z * dz;
      girder(b, b + Y * 1.52, .047, 126);
      pipe(b + Y * 1.52, top + Z * dz + X * (dx * .33), .029, 4);
    }
  }
}
void promenade() {
  lantern(0, 23, 71, 14, 44, 5.4, 8, 197);
  // Bowed glass balustrade around the third floor outlook.
  auto lip = [](int j) {
    float t = j / 20.f;
    return V{-8 + 16 * t, 21.24f, 102.4f + .92f * sin(t * pi)};
  };
  for (int j = 0; j < 20; j++) {
    V a = lip(j), b = lip(j + 1);
    V l{a.x, a.y, 102.4f}, r{b.x, b.y, 102.4f};
    if (j)
      surface(l, r, b, a, 196, 1.4);
    else
      tri({l, 0, 0}, {r, 1, 0}, {b, 1, 1}, 196, 1.4);
    surface(l - Y * .27, r - Y * .27, b - Y * .27, a - Y * .27, 133, .94);
    quad(a - Y * .27, b - a, Y * .27, 203, 1.35);
    quad(a, b - a, Y * .96, 116);
    girder(a + Y, b + Y, .055, 6);
    girder(a - Y * .25, b - Y * .25, .045, 224, 1.7);
    if (j % 2 == 0)
      girder(a, a + Y, .044, 232);
  }
  for (int side : {-1, 1}) {
    float x = side * 8.f;
    girder({x, 21.26, 100.6}, {x, 26.4, 100.6}, .11, 232);
    girder({x, 22.22, 100.6}, {x, 22.22, 102.4}, .05, 6);
    for (float z : {99.f, 104.f}) {
      V p{side * 11.f, 22.56f, z};
      for (int k = 0; k < 8; k++) {
        V branch = X.yaw(k * pi * .25f) * 1.18f;
        girder(p, p + branch - Y * .52, .054, 6);
        pipe(p + branch - Y * .52, p + branch - Y * .84, .123, 224, 1.8);
      }
      pipe(p, p + Y * 3.85, .034, 4);
    }
  }
}
void auditorium(float z) {
  // Stepped acoustic baffles leave both aisles and the screen clear.
  for (int side : {-1, 1}) {
    for (int j = 0; j < 7; j++) {
      V p{-35.9f + j * 2.06f, 18.24f, z + side * 5.42f};
      V d{1.86f, 0, -side * .32f};
      quad(p, d, Y * 4.86, z < 83 ? 122 : 124, 1.04, 1.9);
      quad(p + d, Z * (side * .32f), Y * 4.86, 126, .82);
      girder(p + Y * 4.88, p + d + Y * 4.88, .045, 224, 1.1);
      girder(p, p + Y * 4.87, .065, 232);
    }
  }
  for (int j = 0; j < 5; j++) {
    V p{-33.8f + 2.52f * j, 23.67f, z - 5.2f};
    girder(p, p + Z * 10.4, .22, 126);
  }
  V lens{-21.64, 22.18f, z};
  box(lens - V{.04, .38, .58}, {.64, .76, 1.16}, 126);
  pipe(lens, lens - X * .37, .24, 4);
  pipe(lens - X * .37, lens - X * .4, .18, 224, 2);
}
void brewery() {
  // Pair of overhead collection headers, with a drop to each fermenter.
  for (float x : {-30.f, -25.f}) {
    pipe({x, -3.17, 85}, {x, -3.17, 104}, .28, 6);
    for (float z : {89.f, 94.5f, 100.f}) {
      V a{x, -3.17f, z};
      pipe(a, a - Y * 2.8, .21, 4);
      for (int s : {-1, 1})
        pipe(a + Z * (s * .46f), a + Z * (s * .46f + .11f), .36, 6);
    }
  }
  for (float z : {86.f, 91.75f, 97.25f, 103.f}) {
    girder({-34, -2.32, z}, {-16, -2.32, z}, .18, 126);
    for (int j = 0; j < 9; j++) {
      V a{-33.8f + j * 1.96f, -2.32f, z};
      girder(a, a + V{.98, -1.05, 0}, .075, 122);
      girder(a + V{.98, -1.05, 0}, a + X * 1.96, .075, 122);
    }
    girder({-34, -3.37, z}, {-16, -3.37, z}, .086, 232);
  }
}
void clinic() {
  // Jointed surgical lights on a ceiling track.
  for (float z : {26.f, 32.f, 38.f}) {
    auto s = section(z);
    V a = route(z) + Y * (s.h - .21f);
    girder(a - X * (s.r - 1), a + X * (s.r - 1), .114, 121);
    for (int sign : {-1, 1}) {
      V b = a + X * (sign * 2.4f), c = b + V{sign * 1.24f, -.68f, .77f};
      pipe(b, c, .086, 4);
      pipe(c, c - Y * .48, .075, 4);
      V f = c - Y * .48;
      pipe(f, f - Y * .18, .71, 121);
      for (int j = 0; j < 6; j++) {
        V l = f + X.yaw(j * pi / 3) * .44f;
        pipe(l - Y * .18, l - Y * .22, .162, 224, 2);
      }
    }
  }
}
void rescue() {
  // Mast outside the playable rim, with guy lines and a beacon.
  V a{-25, 8, 86};
  for (int j = 0; j < 3; j++) {
    V d = X.yaw(j * 2 * pi / 3), e = X.yaw((j + 1) * 2 * pi / 3);
    for (int k = 0; k < 8; k++) {
      V t = a + Y * (k * 2);
      girder(t + d, t + d + Y * 2, .114, k % 2 ? 121 : 122);
      girder(t + d, t + e + Y * 2, .058, 232);
      girder(t + e, t + d, .06, 232);
    }
  }
  pipe(a + Y * 16, a + Y * 19, .132, 4);
  pipe(a + Y * 19, a + Y * 19.48, .27, 63, 1.9f + .7f * sin(clockTime * 4));
  for (float z : {86.f, 94.f})
    for (float x : {-15.f, -7.f}) {
      V q{x, section(z).y, z};
      pipe(q, q + Y * .48, .065, 4);
      pipe(q + Y * .48, q + Y * .62, .133, 224, 2);
    }
}
} // namespace structure

namespace structure {
// Follow the changing centreline and elevation of each main-route span.
void roof(Section a, Section b, int i) {
  if (g.level == 5 && (i == 3 || i == 4))
    return;
  bool clean = g.level == 2 || g.level == 9,
       plant = g.level == 8 || g.level == 4;
  bool arch = a.h >= 5 && min(a.r, b.r) >= 5;
  float height = !arch          ? 0
                 : g.level == 6 ? 3.6f
                 : plant        ? 2.25f
                 : clean        ? 1.55f
                                : 1.1f;
  auto sectionAt = [&](float t, int k) {
    float f = k / 8.f;
    float peak = plant   ? 1 - abs(2 * f - 1)
                 : clean ? min(1.f, min(f, 1 - f) * 4)
                         : sin(f * pi);
    float width = a.r + (b.r - a.r) * t;
    return V{a.x + (b.x - a.x) * t + width * (2 * f - 1),
             a.y + (b.y - a.y) * t + a.h + peak * height,
             a.z + (b.z - a.z) * t};
  };
  if (!arch) {
    surface(sectionAt(0, 0), sectionAt(0, 8), sectionAt(1, 8), sectionAt(1, 0),
            plan().ceiling, .8);
    return;
  }
  int ribs = max(2, int((b.z - a.z) / 5));
  for (int k = 0; k < 8; k++) {
    V l = sectionAt(0, k), r = sectionAt(0, k + 1), L = sectionAt(1, k),
      R = sectionAt(1, k + 1);
    bool skylight = (k == 3 || k == 4) && (clean || g.level == 6);
    surface(l, r, R, L, skylight ? 129 : plan().ceiling, skylight ? 1.85 : .97);
    for (float t : {0.f, 1.f}) {
      V x = sectionAt(t, k), y = sectionAt(t, k + 1);
      float base = a.y + (b.y - a.y) * t + a.h;
      V bottom{x.x, base, x.z}, end{y.x, base, y.z};
      // End diaphragms enclose unequal roof profiles at each station.
      V shift = Z * (t ? -.015f : .015f);
      if (x.y > base + .001f)
        tri({bottom + shift, 0, 1}, {x + shift, 0, 0}, {y + shift, 1, 0}, 126,
            1);
      if (y.y > base + .001f)
        tri({bottom + shift, 0, 1}, {y + shift, 1, 0}, {end + shift, 1, 1}, 126,
            1);
    }
    for (int j = 0; j <= ribs; j++) {
      float t = float(j) / ribs;
      girder(sectionAt(t, k), sectionAt(t, k + 1), .11, plant ? 122 : 232);
    }
    if (k == 2 || k == 6) {
      girder(l, L, .116, 232);
      girder(l - Y * .145, L - Y * .145, .034, clean ? 224 : 123, 1.7);
    }
  }
}
} // namespace structure
