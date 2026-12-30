// Industrial runs, cable towers, observation dishes, bunks and switchgear.
void district() {
  if (g.level == 9)
    return;
  kits::draw("utilities", [] {
    auto &m = mission();
    for (int j = 0; j < 9; j++) {
      auto a = m.path[j], b = m.path[j + 1];
      for (int sign : {-1, 1}) {
        V p = route(a.z, sign * (a.r - .18f)),
          q = route(b.z, sign * (b.r - .18f));
        if (j == 6 && sign == spur().side)
          continue;
        if (j == room().span && room().side == sign)
          continue;
        if (g.level == 4) {
          for (float y : {2.9f, 3.4f, 3.9f})
            pipe(p + Y * y, q + Y * y, .195, 4);
          V center = route(a.z) + Y * (a.h - .55);
          pipe(center - X * a.r, center + X * a.r, .18, 7);
        } else if (g.level == 5 && !a.h) {
          V top = p + Y * 7;
          pipe(p, top, .18, 9);
          for (int k = 0; k < 10; k++) {
            auto cable = [&](float t) {
              return top + (q - p) * t - Y * (6 * t * (1 - t));
            };
            pipe(cable(k * .1f), cable((k + 1) * .1f), .045, 9);
          }
          if (sign > 0)
            box(top + V{-.9, -2.6, 0}, {1.8, 2.35, 1.7}, 52, 1, 2);
        } else if (g.level == 6) {
          V hub = p + Y * 2.8;
          pipe(p, hub, .07, 9);
          for (int k = 0; k < 16; k++) {
            auto rim = [&](int n) {
              return hub - X * (sign * .68f) +
                     V{0, cos(n * pi / 8.f), sin(n * pi / 8.f)} * 1.14f;
            };
            tri({hub, .5, .5}, {rim(k), 0, 0}, {rim(k + 1), 1, 0}, 4, 1.3);
          }
        } else if (g.level == 7) {
          for (int k = 1; k <= 4; k++) {
            V bed = p + (q - p) * (k * .2f);
            for (float y : {.4f, 1.56f}) {
              V along = (q - p).unit() * 2.05;
              V end = bed + Y * y;
              quad(end, along, X * (-sign * .92f), 102);
              pipe(end, end + along, .064, 7);
            }
            pipe(bed, bed + Y * 2.25, .05, 9);
          }
        } else if (g.level == 8 && a.h) {
          for (int k = 1; k < 5; k++) {
            V c = p + (q - p) * (.2f * k);
            quad(c, (q - p).unit() * 1.6f, Y * 2.3, 53, 1.3);
            pipe(c + Y * 2.4, c + Y * (a.h - .4), .12, 4);
          }
        }
      }
    }
  });
}
