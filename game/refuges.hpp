namespace ridge {
void shelter(int i,V o,bool instruments,bool summitStation){
  float s = side(i);
  auto p = [&](float x, float y, float z) { return o + V{x, y, z * s}; };
  auto block = [&](float x, float y, float z, float a, float b, float c,
                   int mat, float light = 1.1f) {
    box(p(x, y, z), {a, b, s * c}, mat, light);
  };
  int wall = i % 3 == 0 ? 120 : i % 3 == 1 ? 122 : 131;
  float peak = i % 3 == 0 ? 5.6f : 4.6f;
  block(.7, -.3, -5.3, 12.6, .34, 10.6, 5);
  for (float k : {-1.f, 1.f}) {
    if (k < 0 || !instruments)
      block(1, 0, k * 5, 12, 3.2, .26 * k, wall);
    surface(p(.25, 3.15, 5.65 * k), p(13.75, 3.15, 5.65 * k), p(13.75, peak, 0),
            p(.25, peak, 0), 7);
    for (float x = 1; x <= 13; x += 3) {
      pipe(p(x, 0, 4.77 * k), p(x, 3.1, 4.77 * k), .12, 6);
      pipe(p(x, 3.1, 4.77 * k), p(x, peak - .14, 0), .11, 6);
      pipe(p(x, 0, 5.3 * k), p(x, 3.15, 5.3 * k), .14, 4);
    }
    for (float x : {1.f, 13.f}) {
      block(x - .15, 0, 1.29 * k, .3, 3.2, 3.8 * k, wall);
      block(x - .22, 0, 1.29 * k, .44, 2.55, .13 * k, 110, 1.6);
    }
  }
  for (float x : {1.f, 13.f}) {
    block(x - .15, 2.55, -1.3, .3, .65, 2.6, 7);
    block(x - .24, 2.6, -.87, .48, .13, 1.74, 63, 2.6);
    tri({p(x, 3.18, -5.4), 0, 1}, {p(x, 3.18, 5.4), 3, 1},
        {p(x, peak, 0), 1.5, 0}, wall, 1);
  }
  block(6.9, 0, -5, .2, 3.2, 5.6, wall);
  for (float x : {4.f, 10.f}) {
    block(x - 1.2, 2.91, -.17, 2.4, .14, .34, 63, 2.6);
    pipe(p(x, 3, 0), p(x, peak, 0), .04, 6);
  }
  // Summit and survey stations have a connected instrument chamber.
  if (instruments) {
    block(1, 0, 5, 7.2, 3.2, .26, wall);
    block(10.8, 0, 5, 2.2, 3.2, .26, wall);
    block(8.2, 2.55, 5, 2.6, .65, .26, 7);
    for (float x : {6.f, 13.f}) {
      block(x - .12, 0, 5, .24, 3.3, 5.6, wall);
      block(x - .12, 0, 10.6, .24, 1.1, 3, 7);
      block(x - .12, 2.45, 10.6, .24, .85, 3, 7);
      for (float z : {10.6f, 12.f, 13.4f})
        pipe(p(x, 1, z), p(x, 2.53, z), .075, 6);
    }
    block(6, 0, 13.5, 7, 3.3, .22, wall);
    block(6, 0, 5, 2, 3.3, .24, wall);
    block(6, -.26, 5, 7, .32, 8.5, 5);
    block(5.8, 3.24, 4.9, 7.4, .17, 8.9, 7);
    // Faceted radome and rotating weather antenna.
    V c = p(9.5, 3.4, 9.6);
    auto rim = [&](int j, int row) {
      float a = row * pi / 10;
      return c + X.yaw(j * pi / 8) * (3.45f * cos(a)) + Y * (3.45f * sin(a));
    };
    for (int j = 0; j < 16; j++)
      for (int r = 0; r < 5; r++) {
        V a = rim(j, r), b = rim(j + 1, r), d = rim(j, r + 1),
          e = rim(j + 1, r + 1);
        surface(a, b, e, d, 131, 1.1f + .28f * sin(j * .6f));
        if (j % 4 == 0)
          pipe(a, d, .066, 6);
      }
    V pivot = p(9.5, 1.35, 10);
    pipe(p(9.5, 0, 10), pivot, .72, 6);
    V aim = X.yaw(clockTime * .45f);
    pipe(pivot, pivot + Y * .72, .19, 4);
    pipe(pivot + Y * .72 - aim * 1.16, pivot + Y * .72 + aim * 1.16, .24, 7);
    for (int j = 0; j < 3; j++) {
      block(6.25, .02, 6.1 + j * 1.25, 1, 1.85, 1.19, 4);
      quad(p(7.27, .99, 6.16 + j * 1.25), Z * s, Y * .72, 16 + j, 1.7);
    }
    block(8.18, 2.52, 4.89, 2.64, .12, .4, 63, 2.6);
  }
  // Radio counter, instrument housing, keyboard, heater and supply racks.
  block(3.7, 0, 3.8, 2.6, .88, 1, 4);
  block(4.38, .88, 4, 1.24, 1.1, .75, 6);
  quad(p(4.49, 1.08, 3.98), X * 1.02, Y * .76, 16, 1.85);
  block(4.48, .9, 3.78, 1, .06, .29, 17);
  for (int j = 0; j < 3; j++) {
    block(2.35, .16 + j * .81, -4.68, 3.15, .16, 1.35, 6);
    block(2.48, .33 + j * .81, -4.6, 2.8, .29, 1.17, i % 3 == 1 ? 24 : 131);
  }
  for (float x : {8.7f, 10.2f, 11.5f}) {
    pipe(p(x, .12, -4), p(x, 2.06, -4), .46, i % 3 == 2 ? 4 : 6);
    pipe(p(x, 1.48, -4), p(x, 1.68, -4), .47, 110, 2);
    pipe(p(x, 2, -4), p(x, 2.34, -4), .092, 4);
  }
  pipe(p(8.7, 2.33, -4), p(11.5, 2.33, -4), .09, 4);
  for (int j = 0; j < 4; j++)
    block(9, .5 + .15 * j, -3.49, 2, .07, .09, 63, 2);
  float h = summitStation ? 16 : i % 3 == 1 ? 10 : 6;
  pipe(p(10, 3, -3), p(10, h, -3), .124, 6);
  pipe(p(10, h, -3), p(10, h + .4, -3), .18, 110, 3);
  for (int j = 0; j < i % 3 + 1; j++)
    pipe(p(10, h - 1 - j, -4.4), p(10, h - 1 - j, -1.6), .07, 6);
}
void hut(int i){
  shelter(i,{station(i),height(station(i),axis()),axis()},lab(i),i==legs());
}
void approach() {
  for (int j = -1; j < 1; j++) {
    float z = axis() + j * 1.45f;
    auto point = [](float t, float z) {
      float x = apron(z) + (start - apron(z)) * t;
      return V{x, bridgeY(x, z) + .05f, z};
    };
    for (int k = 0; k < 24; k++) {
      float t = k / 24.f, b = (k + 1) / 24.f;
      V a = point(t, z), c = point(b, z), d = point(b, z + 1.45),
        e = point(t, z + 1.45);
      surface(a, c, d, e, 5);
      V u = j ? a : e, v = j ? c : d;
      pipe(u - Y * .25, v - Y * .25, .22, 4);
      pipe(u, u + Y * 1.08, .055, 6);
      pipe(u + Y, v + Y, .055, 110, 1.7);
      pipe(u - Y * 1.8, v, .078, 6);
      pipe(u - Y * 1.8, v - Y * 1.8, .09, 4);
      if (k % 6 == 2)
        pipe(u - Y * 22, u, .32, 6);
    }
  }
}
// Broken seracs just beyond the walkable margins. The windward wall
// alternates with exposed overlooks to the valley.
void seracs(int x, int k) {
  float phase = sin(x * .49f + k * 7);
  if (phase < -.55f || sin(x * .019f) * k < -.48f)
    return;
  float z = axis() + k * (31 + phase * 1.7f);
  V o{float(x), height(x, z) - 3, z};
  float h = 9 + 5 * cos(.131f * x) + 4 * phase;
  V tilt{2 * phase, h, -1.45f * k};
  for (int i = 0; i < 7; i++) {
    auto radial = [](int i) { return X.yaw(i * 2 * pi / 7); };
    auto rim = [&](int i) {
      return o + tilt + radial(i) * (1.8f + .72f * phase) +
             Y * sin(i * 2 * pi / 7) * 1.65f;
    };
    V a = o + radial(i) * 4, b = o + radial(i + 1) * 4, c = rim(i + 1),
      d = rim(i);
    surface(a, b, c, d, (i + x) % 3 ? 253 : 49, .78f + .11f * i);
    tri({c, 0, 0}, {d, 1, 0}, {o + tilt + Y * 1.85, .5, 1}, 252, 1.4);
  }
}
void crossing(int n) {
  float x = fissure(n);
  for (int k : {1, -1}) {
    float w = side(n) * (k > 0 ? 8 : -18);
    for (int edge : {-1, 1}) {
      float z = axis() + w + edge * (k > 0 ? 1.04f : 1.9f);
      V a{x - .4f, height(x - .4f, z), z}, b{x + 6.4f, height(x + 6.4f, z), z};
      pipe(a - Y * .11, b - Y * .11, .16, 4);
      pipe(a + Y, b + Y, .04, 110, 1.45);
      for (int j = 0; j <= 4; j++) {
        V p = a + (b - a) * (j * .25f);
        pipe(p - Y * .18, p + Y * 1.1, .06, 6);
      }
      surface(a, b, b - Y * 19, a - Y * 19, 50, .66);
    }
  }
}
void draw() {
  if (!entry())
    return;
  if (cam.x < start + 50)
    approach();
  if(g.ascent.flags&16)return;
  if (cam.x < start - 60)
    return;
  float z = axis();
  for (int i = 0; i <= legs(); i++)
    if (abs(cam.x - station(i)) < 65)
      hut(i);
  for (int i = 0; i < legs(); i++)
    if (abs(cam.x - fissure(i)) < 48)
      crossing(i);
  int left = max(start, int(cam.x) - 58),
      right = min(int(summit()) + 17, int(cam.x) + 60);
  for (int x = left; x < right; x++) {
    int n = (x - start) / interval;
    bool face = x + 1 == lip(n);
    for (int w = -26; w < 26; w++) {
      bool gap = crack(x, w + .5f);
      auto point = [&](int a, int b) {
        float y = height(a, z + b);
        if (face && a == x + 1)
          y -= 5 * (1 - clamp((abs(b) - 5) / 11.f, 0.f, 1.f));
        V v{float(a), y, z + b};
        if (abs(offset(a)) > 14 && abs(a - fissure(n) - 3) > 5)
          v.y += powder::depthAt(v) * (1 - .94f * powder::sink(v.x, v.z));
        return v;
      };
      V a = point(x, w), b = point(x + 1, w), c = point(x + 1, w + 1),
        d = point(x, w + 1);
      if (face && abs(w) < 17)
        surface(b, c, {c.x, height(c.x, c.z) + .5f, c.z},
                {b.x, height(b.x, b.z) + .5f, b.z}, 253, 1.4);
      if (gap) {
        if (x == fissure(n))
          surface(a, d, d - Y * 19, a - Y * 19, 253);
        if (x + 1 == fissure(n) + 6)
          surface(b, c, c - Y * 19, b - Y * 19, 253);
        continue;
      }
      bool span = x >= fissure(n) && x < fissure(n) + 6;
      if (span)
        surface(a, b, c, d, 5, 1.3);
      else {
        auto uv = [](V v) { return Point{v, v.x * .44f, v.z * .44f}; };
        int mat = abs(w) > 17 ? 252 : 48;
        tri(uv(a), uv(b), uv(c), mat, 1.16);
        tri(uv(a), uv(c), uv(d), mat, 1.16);
      }
    }
    for (int k : {-1, 1}) {
      if (x % 5 == 0)
        seracs(x, k);
      for (int w = 26; w < 92; w += 6) {
        auto flank = [&](float x, int r) {
          return V{x, height(x, z + k * r), z + k * r};
        };
        V a = flank(x, w), b = flank(x + 1, w), c = flank(x + 1, w + 6),
          d = flank(x, w + 6);
        surface(a, b, c, d, abs(a.y - d.y) > 4 ? 50 : 252, .96);
      }
    }
    if (x % 16 == 0 && abs(offset(x)) > 14) {
      float w = (x > lip(n) - 38 && x < lip(n) + 32) ? 4 : side(n) * 8;
      V a{float(x), height(x, z + w), z + w};
      pipe(a, a + Y * 2.7, .05, 6);
      pipe(a + Y * 2, a + Y * 2.6, .065, 110, 2.3);
    }
  }
  if (warning() && slide.time > 3)
    for (int i = 0; i < 58; i++) {
      float x = station(slide.leg) + 246 + (i * 7 % 25),
            w = side(slide.leg) * (front() + sin(i * 4.f) * 2);
      V a{x, height(x, z + w), z + w};
      pipe(a, a + Y * (1.7f + sin(i * .8f + slide.time * 6)), 1.27, 252, 1.55);
    }
}
} // namespace ridge
