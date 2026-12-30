void drawFlank(float height) {
  kits::draw("service-loop", [&] {
    auto &s = spur();
    float f[] = {.1f, .26f, s.bend, .74f, .9f};
    for (int i = 0; i < 4; i++) {
      float u = f[i], v = f[i + 1];
      V a = flankPoint(u, i == 0 || i == 3 ? 0 : bulge(u)),
        b = flankPoint(v, i == 0 || i == 3 ? 0 : bulge(v));
      V c = flankPoint(v, bulge(v) + 4), d = flankPoint(u, bulge(u) + 4),
        h = Y * 3.2f;
      surface(a, b, c, d, plan().deck);
      surface(a + h, b + h, c + h, d + h, 7, .65);
      surface(d, c, c + h, d + h, plan().service);
      pipe(d + Y * 2.83, c + Y * 2.83, .1, 4);
      if (i == 1 || i == 2)
        surface(a, b, b + h, a + h, 7);
      else {
        V edge = i == 0 ? a : b, outer = i == 0 ? d : c;
        surface(edge, outer, outer + h, edge + h, 4);
        V end = i == 0 ? b : a;
        surface(end, end + X * (s.side * bulge(i == 0 ? v : u)),
                end + X * (s.side * bulge(i == 0 ? v : u)) + h, end + h, 7);
        pipe(a + Y * 2.87, b + Y * 2.87, .09, 110, 1.7);
      }
    }
    for (auto span : {pair{0.f, .1f}, pair{.26f, .74f}, pair{.9f, 1.f}}) {
      V a = flankPoint(span.first, 0), b = flankPoint(span.second, 0);
      surface(a, b, b + Y * 3.2, a + Y * 3.2, 7);
    }
    V a = flankPoint(0, 0), b = flankPoint(1, 0);
    surface(a + Y * 3.2, b + Y * 3.2, b + Y * height, a + Y * height, 7);
  });
  if (!(g.loot & supplyBit)) {
    V c = supply();
    box(c - V{.4, 0, .36}, {.8, .53, .72}, 24);
    box(c + V{-.28, .53, -.22}, {.56, .34, .44}, 103, 1.55);
  }
}
