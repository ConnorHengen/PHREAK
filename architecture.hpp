void furnishings() {
  kits::draw("casework", [&] {
    for (auto &b : islands)
      if (b.level == g.level) {
        V c = anchor(b);
        float base =
            g.level ? min(section(b.z - b.zhalf).y, section(b.z + b.zhalf).y)
                    : c.y;
        V corner{c.x - b.x, base - .04f, c.z - b.zhalf};
        float h = c.y + b.height - corner.y;
        fabrication::casework(corner, {2 * b.x, h, 2 * b.zhalf}, b.tile, 1.14f,
                              b.tile == 24 ? 1.36f : 1.8f);
        box(corner + V{-.045f, h - .07f, -.045f},
            {2 * b.x + .09f, .11f, 2 * b.zhalf + .09f}, 9, 1.2, 1);
        if (b.height >= 2.3f) {
          // Recessed steel service bays with concrete end cheeks.
          for (float side : {-1.f, 1.f}) {
            V a = c + X * (side * (b.x - .16f)) - Z * (b.zhalf + .08f);
            box(a - X * .12f, {.24f, b.height - .08f, .16f}, 232, 1.2f, .92f);
            V rail = c + X * (side * .39f) - Z * (b.zhalf + .15f);
            rail.y = section(rail.z - .46f).y;
            pipe(rail, {rail.x, c.y + b.height + .56f, rail.z}, .049f, 6,
                 1.48f);
            V bend{rail.x, c.y + b.height + .56f, rail.z};
            pipe(bend, bend + Z * .41f, .05f, 110, 1.4f);
            pipe(bend + Z * .41f, bend + Z * .41f - Y * .56f, .048f, 6);
          }
          V rung = c - Z * (b.zhalf + .16f);
          for (float y = c.y + b.height - .14f; y > section(rung.z - .46f).y;
               y -= .333f) {
            rung.y = y;
            pipe(rung - X * .39f, rung + X * .39f, .043f, 4, 1.78f);
          }
          for (float z = -b.zhalf + .55f; z < b.zhalf - .4f; z += 1.05f)
            for (float side : {-1.f, 1.f}) {
              V q = c + X * (side * (b.x + .012f)) + Z * (z - .48f) + Y * .52f;
              quad(q, Z * .96f, Y * .96f, 231, 1.26f);
              quad(q + Y * 1.02f, Z * .96f, Y * .57f, 233, 1.18f);
            }
        }
        if (b.tile == 24)
          continue;
        for (int side : {-1, 1}) {
          V a = c + V{-.57f, b.height - .96f, side * (b.zhalf + .012f)};
          if (b.height >= 2.3f && side < 0)
            continue;
          quad(a, X * 1.14f, Y * .8f,
               b.height < 1.5 ? 111
               : g.level == 7 ? 100
               : g.level == 8 ? 53
                              : 104,
               1.35);
        }
      }
  });
  if (!g.level)
    return;
  V p = workbench();
  kits::draw("bench", [&] {
    V console = p + V{-.34f, .95f, -.26f};
    fabrication::casework(console, {.68, .55, .44}, 9, 1.15, .86);
    quad(console + V{.025, .036, -.009}, X * .63, Y * .47, 16, 1.3);
    quad(p + V{-.34, .958, -.51}, X * .68, Z * .26, 17, 1.24);
    box(p + V{-.34, .91, -.52}, {.68, .04, .3}, 9);
    fabrication::casework(p + V{-.94, -.17, -.31}, {1.88, 1.05, .62},
                          plan().service, 1.1, 1.6);
    box(p + V{-.99, .88, -.34}, {1.98, .07, .68}, 9);
    box(p + V{-.91, .95, -.24}, {.52, .51, .44}, 4);
    quad(p + V{-.9, .96, -.25}, X * .5, Y * .49, plan().bench, 1.6);
    quad(p + V{.12, .96, -.21}, X * .45, Z * .39, 105);
    pipe(p + V{.77, .95, 0}, p + V{.77, 2.29, 0}, .034, 9);
  });
  pipe(p + V{.77, 2.29, 0}, p + V{.77, 2.62, 0}, .083, used() ? 94 : 110, 2.2);
}
// Entry and processing halls have different overhead support systems.
void trusses(Section a, Section b, int i) {
  int count = max(1, int((b.z - a.z) / 6));
  for (int k = 0; k < count; k++) {
    float z = a.z + (b.z - a.z) * (k + .5f) / count;
    auto lane = section(z);
    V top = route(z) + Y * (a.h - .16f);
    if (g.level == 2 || g.level == 9) {
      for (int s : {-1, 1})
        box(top + V{s * lane.r * .38f, -.12, -.95}, {.47, .14, 1.9}, 94, 1.61);
    } else if (g.level == 4 || g.level == 5 || g.level == 8) {
      V left = top - X * (lane.r - 1);
      box(left + V{0, -.11, -.1}, {2 * lane.r - 2, .18, .2}, 4, 1.32, 1);
      for (int s : {-1, 1})
        pipe(top + X * (s * (lane.r - 2.6f)),
             top + X * (s * (lane.r - .36f)) - Y * 1.68f, .126, 7);
    } else if (g.level == 7 && i > 1) {
      box(top + V{-.62, -.18, -.22}, {1.24, .22, .44}, 110, 1.55);
    } else {
      for (int s : {-1, 1})
        pipe(top + X * (s * (lane.r - 1.4f)),
             top + X * (s * (lane.r - .24f)) - Y * (a.h * .33f), .134, 9);
    }
  }
}
