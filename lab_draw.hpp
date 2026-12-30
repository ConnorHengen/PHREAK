// Each body is built in a local frame shared by its swim, tumble and gait.
void organism(int i) {
  auto &s = g.brood.members[i];
  bool shell = i % 2, alive = s.hp > 0;
  float t = s.age, phase = t == 0 ? clockTime * 1.6f + i : s.gait;
  float turn = t == 0     ? -.6f
               : t < 1.1f ? -.6f + 6.883185f * min(1.f, t / .88f)
                          : 0;
  V center = s.p + Y * (t == 0     ? .13f * sin(phase)
                        : t < 1.1f ? 0
                        : alive    ? .36f + .035f * sin(phase * 2)
                                   : .13f);
  auto point = [&](V v) {
    if (!alive)
      v.y *= .48f;
    return center + v.pitch(turn)
                        .roll(t > 0 && t < 1.1f ? sin(t * 5.71f) * 1.65f : 0)
                        .yaw(s.yaw);
  };
  auto lump = [&](V c, V r, int mat, float l) {
    auto vertex = [&](int j, int k) {
      float a = j * pi / 5, b = (k - 3) * pi / 6;
      return Point{point(c + V{cos(a) * cos(b) * r.x, sin(b) * r.y,
                               sin(a) * cos(b) * r.z}),
                   j * .1f, k / 6.f};
    };
    for (int j = 0; j < 10; j++)
      for (int k = 0; k < 6; k++) {
        auto a = vertex(j, k), b = vertex(j + 1, k), c = vertex(j + 1, k + 1),
             d = vertex(j, k + 1);
        tri(a, b, c, mat, l);
        tri(a, c, d, mat, l);
      }
  };
  id = 510 + i;
  int flesh = shell ? 56 : 88;
  float glow = alive ? 1.6f + s.hit * 3 : .65f;
  lump({0, 0, -.1}, {shell ? .46f : .31f, .29, .62}, flesh, glow);
  for (int j = 0; j < 5; j++) {
    float width = (shell ? .49f : .32f) - .033f * j;
    lump({0, .15f - .016f * j, .17f - j * .155f},
         {width, .23f - .018f * j, .17}, shell ? 89 : 90, glow);
  }
  for (int side : {-1, 1}) {
    for (int j = 0; j < (shell ? 3 : 4); j++) {
      float a = phase + j * 2.45f + (side < 0 ? pi : 0);
      float z = .33f - .206f * j;
      V hip{side * .21f, 0, z}, knee{side * (shell ? .65f : .54f),
                                     alive ? .16f : -.08f, z + .12f * cos(a)};
      V foot{side * (shell ? .78f : .68f), -.35f + .15f * max(0.f, sin(a)),
             z + .23f * cos(a)};
      pipe(point(hip), point(knee), .067, 89, 1.55);
      lump(knee, {.081, .08, .081}, flesh, glow);
      pipe(point(knee), point(foot), .035, 90, 1.45);
      pipe(point(foot), point(foot + V{-side * .076f, 0, .11}), .021, 39);
    }
    V jaw{side * .18f, -.09, .49},
        tip{side * (.19f + .05f * sin(phase)), 0, .73};
    pipe(point(jaw), point(tip), .056, 89, 1.8);
    pipe(point(tip), point(tip + V{-side * .13f, .04, .06}), .029, 81);
  }
  id = 520 + i;
  lump({0, .012, .4}, {.243, .21, .23}, flesh, glow);
  for (int k = -1; k <= 1; k++) {
    lump({k * .124f, .095f - .04f * abs(k), .577f - .04f * abs(k)},
         {.076, .079, .06}, 91, 1.5);
    if (alive)
      lump({k * .124f, .095f - .04f * abs(k), .63f - .04f * abs(k)},
           {.026, .047, .019}, 63, 2.4);
  }
  id = 0;
}
void lab() {
  if (!tankCount())
    return;
  kits::draw("pressure-line", [] {
    for (int i = 0; i < tankCount(); i++) {
      V p = tankAt(i);
      // Short feed branches from the pressure line to the tank collars.
      V header = p + Y * (section(p.z).h - .6f);
      V outlet = header + X * ((section(p.z).x - p.x) * .77f);
      pipe(header, outlet, .14, 4);
      for (float y : {3.78f, 4.04f})
        pipe(p + Y * y, p + Y * (y + .095f), .43, 127);
      pipe(header - Y * .25, header + Y * .25, .41, 232);
      pipe(outlet, outlet + Y * .61, .15, 4);
      for (float h : {0.f, 3.34f}) {
        pipe(p + Y * h, p + Y * (h + .38f), 1.25, 7);
        pipe(p + Y * (h + .14f), p + Y * (h + .24f), 1.28, 6);
      }
      pipe(p + Y * 3.72, p + Y * (g.level == 2 ? 7 : 6), .33, 9);
      for (int side : {-1, 1}) {
        V a = p + X * (1.14f * side);
        pipe(a, a + Y * 3.47, .072, 9);
      }
      pipe(p + Y * .375, p + Y * .41, 1.13, 94, 1.5);
    }
  });
  if (kits::baking)
    return;
  for (int i = 0; i < tankCount(); i++)
    for (int side : {-1, 1}) {
      V a = tankAt(i) + X * (1.14f * side);
      pipe(a + Y * .44, a + Y * 3.28, .04, g.brood.members[i].age ? 63 : 94, 2);
    }
  for (int i = 0; i < organismCount(); i++)
    if ((g.brood.members[i].p - cam).len() < 42)
      organism(i);
  for (int i = 0; i < tankCount(); i++) {
    V p = tankAt(i);
    float t = g.brood.members[i].age;
    if ((p - cam).len() > 52)
      continue;
    if (!t) {
      for (int j = 0; j < 25; j++) {
        float h = fmod(j * .341f + clockTime * .55f, 2.84f);
        V bubble = p + V{.71f * cos(j * 4.f), .44f + h, .77f * sin(j * 4.f)};
        quad(bubble, rightAxis * .025, upAxis * .035, 94, 2);
      }
      id = 500 + i;
      for (int j = 0; j < 32; j++) {
        V a = X.yaw(j * pi / 16) * 1.12, b = X.yaw((j + 1) * pi / 16) * 1.12;
        if ((a + b).dot(cam - p - a) < 0)
          continue;
        quad(p + a + Y * .40, b - a, Y * 2.94, 116);
      }
      id = 0;
    } else {
      float radius = min(2.55f, .9f + t * 2.25f);
      for (int j = 0; j < 26; j++) {
        auto edge = [&](int k) {
          return p + Y * .012 +
                 X.yaw(k * pi / 13) *
                     (radius * (1 + .044f * sin(k * 2 * pi * 9 / 26) +
                                .051f * cos(k * 2 * pi * 5 / 26)));
        };
        tri({p + Y * .012, .5, .5}, {edge(j), 0, 0}, {edge(j + 1), 1, 0}, 117,
            .9);
      }
      // A short pressure pulse breaks into falling sheets and a trailing spray.
      for (int j = 0; j < 32; j++) {
        float a = j * pi / 16;
        V dir = X.yaw(a);
        float f = t - .09f * (1 + sin(5 * a));
        if (f > 0 && f < 1.15f) {
          float reach = min(1.f, f * 2.9f);
          auto stream = [&](float u, float offset) {
            float r = 1.09f + u * (1.15f + .41f * sin(7 * a));
            float h = .5f +
                      max(0.f, 1 - f * 1.17f) * (1.62f + .48f * cos(a * 4)) *
                          (1 - u * u) -
                      .67f * u * u;
            return p + dir.yaw(offset) * r + Y * max(.025f, h);
          };
          for (int k = 0; k < 4; k++) {
            float u = k * .25f * reach, v = u + .25f * reach,
                  width = .17f * (1 - f * .76f);
            V a0 = stream(u, 0), a1 = stream(u, width), b0 = stream(v, 0),
              b1 = stream(v, width);
            tri({a0, 0, 0}, {a1, 1, 0}, {b1, 1, 1}, 118, 1);
            tri({a0, 0, 0}, {b1, 1, 1}, {b0, 0, 1}, 118, 1);
          }
        }
        // Broken rim and fallen splinters remain after the spray dissipates.
        V rim = p + dir * 1.12;
        float tooth = .08f + .26f * (.5f + .5f * cos(9 * a));
        for (int top : {0, 1}) {
          V base = rim + Y * (top ? 3.34f : .4f);
          tri({base, 0, 1}, {base + dir.yaw(pi / 2) * .19, 1, 1},
              {base + Y * (top ? -tooth : tooth) + dir.yaw(pi / 2) * .09, .5,
               0},
              118, 1);
        }
        if (t > .5f) {
          V shard = p + dir * (1.48f + .71f * abs(sin(11 * a))) + Y * .024;
          tri({shard, 0, 0}, {shard + dir * .15, 1, 0},
              {shard + dir.yaw(.66) * .09, .5, 1}, 118, 1);
        }
      }
      if (t < 1.5f)
        for (int j = 0; j < 120; j++) {
          float f = t - (j % 25) * .022f;
          if (f < 0)
            continue;
          V dir = X.yaw(j * 2.4f);
          float h = .52f + (j % 17) * .157f - 5 * f * f;
          if (h < 0)
            continue;
          V a = p + dir * (1.12f + f * (1.4f + j % 7 * .29f)) + Y * h;
          quad(a, rightAxis * .055, dir * .11 - Y * (.13f + f * .24f), 116);
        }
    }
  }
}
