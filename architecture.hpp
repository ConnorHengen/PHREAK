void furnishings() {
  for (auto &b : islands)
    if (b.level == g.level) {
      V c = anchor(b);
      float base = g.level
                       ? min(section(b.z - b.zhalf).y, section(b.z + b.zhalf).y)
                       : c.y;
      V corner{c.x - b.x, base - .04f, c.z - b.zhalf};
      float h = c.y + b.height - corner.y;
      box(corner, {2 * b.x, h, 2 * b.zhalf}, b.tile, 1.14f,
          b.tile == 24 ? 1.36f : 1.8f);
      box(corner + V{-.045f, h - .07f, -.045f},
          {2 * b.x + .09f, .11f, 2 * b.zhalf + .09f}, 9, 1.2, 1);
      if (b.tile == 24)
        continue;
      for (int side : {-1, 1}) {
        V a = c + V{-.57f, b.height - .96f, side * (b.zhalf + .012f)};
        quad(a, X * 1.14f, Y * .8f,
             b.height < 1.5 ? 111
             : g.level == 7 ? 100
             : g.level == 8 ? 53
                            : 104,
             1.35);
      }
    }
  if (!g.level)
    return;
  V p = workbench();
  V console = p + V{-.34f, .95f, -.26f};
  box(console, {.68, .55, .44}, 9);
  quad(console + V{.025, .036, -.009}, X * .63, Y * .47, 16, 1.3);
  quad(p + V{-.34, .958, -.51}, X * .68, Z * .26, 17, 1.24);
  box(p + V{-.34, .91, -.52}, {.68, .04, .3}, 9);
  box(p + V{-.94, -.17, -.31}, {1.88, 1.05, .62}, plan().service, 1.1, 1.6);
  box(p + V{-.99, .88, -.34}, {1.98, .07, .68}, 9);
  box(p + V{-.91, .95, -.24}, {.52, .51, .44}, 4);
  quad(p + V{-.9, .96, -.25}, X * .5, Y * .49, plan().bench, 1.6);
  quad(p + V{.12, .96, -.21}, X * .45, Z * .39, 105);
  pipe(p + V{.77, .95, 0}, p + V{.77, 2.29, 0}, .034, 9);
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
