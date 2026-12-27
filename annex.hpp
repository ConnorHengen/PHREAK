void annex() {
  auto &r = room();
  float w = r.depth;
  int walls[] = {7, 52, 53, 108};
  int floors[] = {5, 61, 109, 5};
  auto wall = [](float x, float a, float b, float h, float top, int mat,
                 float gain = 1) {
    if (room().side > 0)
      swap(a, b);
    V p = local(x, a, h);
    quad(p, local(x, b, h) - p, Y * (top - h), mat, gain);
  };
  auto end = [](float t, float x0, float x1, float h, int mat) {
    quad(local(x0, t), X * ((x1 - x0) * room().side), Y * h, mat, 1, 2);
  };
  surface(local(0, 0), local(w, 0), local(w, 1), local(0, 1), floors[g.level]);
  surface(local(0, 0, 3.5), local(w, 0, 3.5), local(w, 1, 3.5),
          local(0, 1, 3.5), 7, .66);
  end(0, 0, w, 3.5, walls[g.level]);
  end(1, 0, w, 3.5, walls[g.level]);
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
    wall(w, j * .125f, (j + 1) * .125f, 0, 3.5, walls[g.level]);
  for (float x : {1.f, w - 1.f}) {
    pipe(local(x, 0, 3.24), local(x, 1, 3.24), .10, 4);
    for (float t : {.16f, .49f, .83f}) {
      V a = local(x, t, 3.06);
      pipe(a, a + Z * .62f, .108f, g.level == 2 && !used() ? 63 : 110,
           1.55f + .32f * sin(clockTime * 9 + t));
    }
  }
  // Open lockers and paper trails lead to the emergency control.
  for (int i = 0; i < 4; i++) {
    float t = .075f + i * .066f;
    wall(w - .18, t, t + .064f, 0, 2.28f, i == 2 ? 101 : 100, 1.18);
  }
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
      wall(.1f, .32f + j * .095f, .407f + j * .095f, 1, 2.26,
           j == 1 && used() ? 60 : 53, 1.4);
  }
  wall(w - .25, .36, .60, .42, 2.34, 4);
  wall(w - .30, .40, .56, .92, 1.89,
       used()         ? 60
       : g.level == 1 ? 103
       : g.level == 3 ? 106
                      : 107,
       1.42);
  wall(w - .32, .42, .54, 1.93, 2.1, used() ? 60 : 110, 2);
  for (int i = 0; i < 7; i++) {
    V origin = local(w - .88f - .13f * i, .58f + .042f * i, .016f);
    quad(origin, X.yaw(.6f * i) * .28f, Z.yaw(.6f * i) * .36f, 105);
  }
  V center = local(w * .44f, .50f);
  if (!g.level) {
    for (int i = -1; i <= 1; i++) {
      V base = center + X * (i * .44f);
      pipe(base, base + Y * 2.85f, .21f, 4);
      pipe(base + Y * .62f, base + Y * .81f, .24f, 6);
      pipe(base + Y * 1.51f, base + Y * 1.78f, .23f, 39);
    }
  } else if (g.level == 3) {
    box(center + V{-.83, 0, -.56}, {1.66, .92, 1.12}, 4);
    box(center + V{-.58, .92, -.36}, {1.16, .61, .69}, 106);
    for (int side : {-1, 1})
      pipe(center + V{side * .4f, 1.52, 0}, center + V{side * .65f, 2.36, 0},
           .027f, 9);
  } else if (g.level == 2) {
    // An empty, fractured stasis chamber. A trail leads out through the second
    // hatch.
    pipe(center, center + Y * 3.48f, .78, 62);
    for (float h : {0.f, .32f, 2.53f, 3.19f})
      pipe(center + Y * h, center + Y * (h + .26f), .89, 33);
    for (int j = 0; j < 8; j++) {
      V column = center + X.yaw(j * pi / 4) * .79f;
      pipe(column, column + Y * 3.42f, .048, 4);
    }
    quad(center + V{-.85, .59, -.82}, X * 1.7f, Y * 1.92f, 93, 1.36);
    for (int j = 0; j < 11; j++) {
      V pos = local(2.85f - j * .19f, .57f + j * .025f, .022f);
      quad(pos, X * .72f, Z * .52f, 47, .88);
    }
    for (int j = 0; j < 6; j++) {
      V pt = local(w - .2f, .68f + j * .045f, 0);
      pipe(pt, pt + Y * 3.5f, .12f, used() ? 60 : 39);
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
    pipe(center + X * .82f + Y * 1.6f, center + X * .82f + Y * 2, .088f, 62);
    quad(center - X * .74f - Z * .9f + Y * .02f, X * 1.4, Z * 1.25, 47);
  }
}
