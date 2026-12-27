// Site-specific landmarks sit outside the traversable envelope.
void landmarks() {
  if (g.level == 1) {
    for (int i = 0; i < 3; i++) {
      V a = route(7, -4) + Y * (2.f + i * .48f);
      V b = route(17, -3.8f) + Y * (3.f + i * .48f);
      V c = route(26, -7) + Y * (3.f + i * .48f);
      pipe(a - Y * (2.f + i * .48f), a, .19f, 4);
      pipe(b - Y * (3.f + i * .48f), b, .19f, 4);
      pipe(a, b, .19f, 4);
      pipe(b, c, .19f, 4);
      for (int j = 0; j < 8; j++) {
        V x = a + (b - a) * (j / 8.f);
        pipe(x, x + (b - a) * .014f, .23f, 6);
      }
    }
    for (int i = 0; i < 14; i++) {
      float z = 12 + i * .91f, side = i % 2 ? -1.f : 1.f;
      V foot = route(z, side * (section(z).r + 4.6f)) - Y * 6;
      V tip = foot + Y * (13 + sin(i * 2.f) + cos(i * 4.f)) +
              X * (side * sin(i * 1.3f));
      for (int j = 0; j < 7; j++) {
        V a = X.yaw(j * 2 * pi / 7), b = X.yaw((j + 1) * 2 * pi / 7);
        V shoulder = foot + Y * 8;
        surface(foot + a * 4, foot + b * 4, shoulder + b * 2.6,
                shoulder + a * 2.6, 49, .86f);
        tri({shoulder + a * 2.6, 0, 0}, {shoulder + b * 2.6, 1, 0},
            {tip, .5, 1}, 49, 1.f + .28f * sin(j * 4.f));
      }
    }
  } else if (g.level == 2) {
    // Suspended medical rails with pulsing decontamination lamps.
    for (float z : {16.f, 23.f, 48.f, 55.f}) {
      V a = route(z);
      float r = section(z).r;
      pipe(a - X * r + Y * 3.8f, a + X * r + Y * 3.8f, .12f, 4);
      for (int i : {-1, 1}) {
        V top = a + X * (i * r * .59f) + Y * 3.8f;
        pipe(top, top - Y * 1.4f, .035f, 39);
        pipe(top - Y * 1.4f, top - Y * 1.82f, .17f, 63,
             .8f + .6f * sin(clockTime * 4 + z));
      }
    }
  } else {
    if (g.level >= 4) {
      district();
      return;
    }
    // Parabolic antenna, with the feed suspended on three struts.
    V base = route(85, -8.2f);
    pipe(base, base + Y * 11, .55f, 7);
    V center = base + Y * 10;
    auto dish = [&](float r, int i) {
      return center +
             V{r * cos(i * pi / 12), r * sin(i * pi / 12), -r * r * .078f}
                 .pitch(-.7f)
                 .yaw(-.55f);
    };
    V focus = center + V{0, 0, -4}.pitch(-.7f).yaw(-.55f);
    for (int i = 0; i < 24; i++) {
      for (int j = 0; j < 4; j++)
        surface(dish(j, i), dish(j + 1, i), dish(j + 1, i + 1), dish(j, i + 1),
                52, .9f);
      pipe(center, dish(4, i), .037f, 4);
      if (i % 8 == 0)
        pipe(dish(4, i), focus, .06f, 4);
    }
    pipe(focus, focus + Y * .49f, .24f, 63, 1.5f);
  }
}
