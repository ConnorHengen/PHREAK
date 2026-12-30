void annex() {
  auto &r = room();
  // Wall-mounted sample flasks above a steel rail. Each glass shell breaks
  // independently.
  for (int i = 0; i < 6; i++) {
    V p = local(.78f + i * .56f, .024f, 1.09f);
    box(p - V{.27, .08, .18}, {.54, .08, .36}, 4);
    pipe(p, p + Y * .09f, .146, 6);
    if (g.smashed >> i & 1)
      continue;
    id = 820 + i;
    pipe(p + Y * .09f, p + Y * .56f, .126, 116, 1.4);
    pipe(p + Y * .56f, p + Y * .62f, .136, 39);
    pipe(p + Y * .14f, p + Y * .34f, .078, i % 2 ? 94 : 63, 1.6);
    id = 0;
  }
  float w = r.depth;

  auto wall = [](float x, float a, float b, float h, float top, int mat,
                 float gain = 1) {
    if (room().side > 0)
      swap(a, b);
    V p = local(x, a, h);
    V width = local(x, b, h) - p;
    if (mat == 107 || mat == 103 || mat == 106 || mat == 97 || mat == 96 ||
        mat == 99 || mat == 98) {
      float size = min(width.len(), top - h);
      p = p + width.unit() * ((width.len() - size) * .5f);
      width = width.unit() * size;
      top = h + size;
    }
    quad(p, width, Y * (top - h), mat, gain,
         mat >= 120 || mat == 7 || mat == 108 || mat == 52 ? 2.5f
         : mat == 53                                       ? 1.8f
                                                           : 0.f);
  };
  auto end = [](float t, float x0, float x1, float h, int mat) {
    quad(local(x0, t), X * ((x1 - x0) * room().side), Y * h, mat, 1, 2);
  };
  kits::draw("annex", [&] {
    surface(local(0, 0), local(w, 0), local(w, 1), local(0, 1), plan().deck);
    surface(local(0, 0, 3.5), local(w, 0, 3.5), local(w, 1, 3.5),
            local(0, 1, 3.5), 7, .66);
    end(0, 0, w, 3.5, plan().service);
    end(1, 0, w, 3.5, plan().service);
    wall(0, 0, .08, 0, 3.5, 108);
    wall(0, .27, .73, 0, 3.5, 52);
    wall(0, .92, 1, 0, 3.5, 108);
    for (float t : {.08f, .73f}) {
      wall(0, t, t + .19f, 2.45, 3.5, 111);
      wall(-.08, t, t + .19f, 2.5, 3.42, r.sign, 1.8);
      for (float u : {t, t + .19f})
        pipe(local(0, u), local(0, u, 2.5), .082, 6);
    }
    for (int j = 0; j < 8; j++)
      if (j != 1 && j != 2 && (!bypass() || (j != 5 && j != 6)))
        wall(w, j * .125f, (j + 1) * .125f, 0, 3.5, plan().service);
    for (float x : {1.f, w - 1.f})
      pipe(local(x, 0, 3.24), local(x, 1, 3.24), .10, 4);
  });
  for (float x : {1.f, w - 1.f}) {
    for (float t : {.16f, .49f, .83f}) {
      V a = local(x, t, 3.06);
      pipe(a, a + Z * .62f, .108f, g.level == 2 && !used() ? 63 : 110,
           1.55f + .32f * sin(clockTime * 9 + t));
    }
  }
  // Recessed steel door and a continuous lintel with deep jambs.
  wall(w, .125, .375, 2.5, 3.5, 111);
  V axis = X * room().side;
  auto slab = [&](V a, V b, float h, float depth, int material) {
    V d = b - a, back = axis * depth;
    quad(a, d, Y * h, material, 1, 2);
    quad(a + back, d, Y * h, material, .84, 2);
    for (V edge : {a, b})
      quad(edge, back, Y * h, 4);
    for (float y : {0.f, h})
      quad(a + Y * y, d, back, 6, 1, 1);
  };
  for (float t : {.08f, .73f}) {
    slab(local(0, t, 2.45), local(0, t + .19f, 2.45), 1.05, .34, 111);
    for (float u : {t, t + .19f})
      quad(local(0, u), axis * .34, Y * 2.45, 4, 1, 1);
  }
  for (float t : {.125f, .375f})
    quad(local(w - .2f, t), axis * .56, Y * 2.5, 4, 1, 1);
  quad(local(w - .2, .125, 2.5), local(w, .375) - local(w, .125), axis * .56,
       6);
  id = 72;
  if (g.panelHeight < 2.5f) {
    V a = local(w - .14, .125, g.panelHeight),
      b = local(w - .14, .375, g.panelHeight);
    slab(a, b, 2.5f - g.panelHeight, .22, 22);
    if (g.panelHeight < .6f)
      pipe(a + (b - a) * .15 + Y * 1.77 - axis * .04,
           b - (b - a) * .15 + Y * 1.77 - axis * .04, .045, 94, 2);
  }
  id = 0;
  float farEnd = bypass() ? .875f : .375f;
  kits::draw("back-office", [&] {
    for (float y : {0.f, 3.5f})
      surface(local(w, .125, y), local(w + 4, .125, y), local(w + 4, farEnd, y),
              local(w, farEnd, y), y ? 7 : 109);
    for (float t : {.125f, farEnd})
      end(t, w, w + 4, 3.5, 52);
    wall(w + 4, .125, farEnd, 0, 3.5, 7);
  });
  if (bypass()) {
    wall(w, .625, .875, 2.5, 3.5, 111);
    id = 73;
    if (g.returnDoor < 2.5f)
      slab(local(w, .625, g.returnDoor), local(w, .875, g.returnDoor),
           2.5f - g.returnDoor, .24, 22);
    id = 0;
    wall(w + 3.95, .58, .82, .4, 2.65, 104, 1.3);
    for (float t : {.42f, .64f, .8f}) {
      V p = local(w + 2, t, 3.2);
      pipe(p - X * .7, p + X * .7, .084, 94, 1.7);
    }
  }
  kits::draw("workstation", [&] {
    wall(w + 3.96, .17, .33, .45, 2.5, 104, 1.4);
    wall(w + 3.94, .16, .34, 2.6, 2.75, 110, 2);
    V desk = local(w + 3.35, .25);
    box(desk - V{.37, 0, .55}, {.74, .87, 1.1}, 9);
    box(desk + V{-.29, .87, -.36}, {.58, .4, .72}, 106, 1.6);
    if (!bypass())
      wall(w - .15, .67, .89, .84, 2.37, 104, 1.36);
    if (g.level == 1) {
      V rail = local(.16, .31, 2.75);
      pipe(rail, local(.16, .68, 2.75), .05, 4);
      for (int i = 0; i < 9; i++)
        wall(.20f + .04f * (i % 2), .31f + i * .028f, .338f + i * .028f, .37,
             2.72, 82, .8 + .3 * (i % 2));
    }
    if (g.level == 3) {
      for (int j = 0; j < 4; j++)
        wall(.1f, .32f + j * .095f, .407f + j * .095f, 1, 2.26, 53, 1.4);
    }
    wall(w - .25, .36, .60, .42, 2.34, 4);
    wall(w - .30, .40, .56, .92, 1.89,
         g.level == 9 || g.level == 2 || g.level == 6 ? 53
         : g.level == 1 || g.level == 7               ? 103
         : g.level == 3 || g.level == 5               ? 106
                                                      : 107,
         1.42);
  });
  wall(w - .32, .42, .54, 1.93, 2.1, used() ? 94 : 110, 2);
  for (int i = 0; i < 7; i++) {
    V origin = local(w - .88f - .13f * i, .58f + .042f * i, .016f);
    quad(origin, X.yaw(.6f * i) * .28f, Z.yaw(.6f * i) * .36f, 105);
  }
  kits::draw("exhibit", [&] {
    V center = local(w * .44f, .50f);
    if (!g.level || g.level == 4 || g.level == 8) {
      for (int i = -1; i <= 1; i++) {
        V base = center + X * (i * .44f);
        pipe(base, base + Y * 2.85f, .21f, 4);
        pipe(base + Y * .62f, base + Y * .81f, .24f, 6);
        pipe(base + Y * 1.51f, base + Y * 1.78f, .23f, 39);
      }
    } else if (g.level == 3 || g.level == 5 || g.level == 6) {
      box(center + V{-.83, 0, -.56}, {1.66, .92, 1.12}, 4);
      box(center + V{-.58, .92, -.36}, {1.16, .61, .69}, 106);
      for (int side : {-1, 1})
        pipe(center + V{side * .4f, 1.52, 0}, center + V{side * .65f, 2.36, 0},
             .027f, 9);
    } else if (g.level == 2 || g.level == 9) {
      // An empty, fractured stasis chamber. A trail leads out through the
      // second hatch.
      pipe(center, center + Y * 3.48f, .78, 7);
      for (float h : {0.f, .32f, 2.53f, 3.19f})
        pipe(center + Y * h, center + Y * (h + .26f), .89, 33);
      for (int j = 0; j < 8; j++) {
        V column = center + X.yaw(j * pi / 4) * .79f;
        pipe(column, column + Y * 3.42f, .048, 4);
      }
      quad(center + V{-.85, .59, -.82}, X * 1.7f, Y * 1.92f, 93, 1.36);
      for (int j = 0; j < 11; j++) {
        V pos = local(2.85f - j * .19f, .57f + j * .025f, .022f);
        quad(pos, X * .72f, Z * .52f, 105, .88);
      }
    } else {
      for (int x : {-1, 1})
        for (int z : {-1, 1}) {
          V p = center + V{x * .67f, 0, z * .35f};
          pipe(p, p + Y * .83f, .037f, 4);
        }
      box(center + V{-.922, .77, -.47}, {1.844, .20, .94}, 102);
      box(center + V{-.82, .97, -.38}, {.34, .12, .75}, 81);
      pipe(center + X * .85f, center + X * .85f + Y * 2.14f, .022f, 4);
      pipe(center + X * .82f + Y * 1.6f, center + X * .82f + Y * 2, .088f, 9);
      quad(center - X * .74f - Z * .9f + Y * .02f, X * 1.4, Z * 1.25, 105);
    }
  });
}
