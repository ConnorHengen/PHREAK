constexpr const char *goods[] = {"FIZZ SODA", "BREW 9 BEER", "POWER BRICK"};
int localProduct() { return g.level == 4 ? 1 : medical() ? 2 : 0; }
int counter() {
  if (g.level != 5 || g.p.y >= 16 || g.p.z < 89 || g.p.z > 91)
    return -1;
  for (int i = 0; i < 3; i++)
    if (abs(g.p.x - 3.86f - 1.64f * i) < .82f)
      return i;
  return -1;
}
int remainingStock() { return max(0, 30 - g.sales[counter() + 1]); }
int product() { return counter() >= 0 ? counter() : localProduct(); }
void packageModel(V bottom, int kind, float tilt, float pop) {
  V up = Y.pitch(tilt), front = Z.pitch(tilt);
  if (kind == 2) {
    box(bottom - V{.036, 0, .012}, {.072, .13, .024}, 9, 1.4);
    V a = bottom - V{.036, 0, .013};
    Point A{a, .06f, .25f}, B{a + X * .072f, .06f, .015f},
        C{a + X * .072f + Y * .13f, .93f, .015f}, D{a + Y * .13f, .93f, .25f};
    tri(A, B, C, 169, 1.5f);
    tri(A, C, D, 169, 1.5f);
    if (pop > .5f)
      box(bottom + V{-.028, .13, -.009}, {.056, .035, .018}, 24);
    return;
  }
  V top = bottom + up * .132f;
  for (int j = 0; j < 16; j++) {
    auto vertex = [&](int k) {
      float a = (k - 8) * pi / 8;
      return bottom + (X * sin(a) - front * cos(a)) * .037f;
    };
    V p = vertex(j), q = vertex(j + 1);
    float a = j / 8.f, b = (j + 1) / 8.f;
    Point A{p, a, 1}, B{q, b, 1}, C{q + up * .132f, b, 0},
        D{p + up * .132f, a, 0};
    float l = 1.1f + .48f * cos((j - 6) * pi / 8);
    tri(A, B, C, 170 + kind, l);
    tri(A, C, D, 170 + kind, l);
  }
  pipe(bottom - up * .005f, bottom, .038f, 4, 1.6);
  pipe(top, top + up * .006f, .038f, 4, 1.7);
  if (pop > .4f)
    pipe(top + up * .006f - front * .017f, top + up * .007f - front * .017f,
         .011, 9, .35);
  V tab = top + up * .009f;
  pipe(tab, tab + front * (.023f * (1 - pop)) + up * (.026f * pop), .005f, 4,
       2);
}
void dispenseModel() {
  if (g.dropTime <= 0)
    return;
  float t = 1 - g.dropTime;
  V p = g.chute + V{0, .36f - .22f * min(1.f, t * t * 6), -.09f - .14f * t};
  if (t > .62f && divide::active()) {
    float u = (t - .62f) / .38f;
    V dest = g.p + Y * (1.25f - u * .36f) + Z.yaw(g.angle) * .42f +
             X.yaw(g.angle) * .26f;
    p = p + (dest - p) * u;
  } else if (t > .62f)
    p = p + (cam + cameraAxis * .38f - Y * .23f - p) * ((t - .62f) / .38f);
  packageModel(p, g.snack, 0, 0);
}
void drinkModel() {
  float t = 2.25f - g.sip;
  float pop = clamp((t - .47f) * 6, 0.f, 1.f);
  float lift = clamp(min((t - .72f) * 2, (2.15f - t) * 3), 0.f, 1.f);
  V p{.083f - .072f * lift,
      -.174f + .146f * lift - max(0.f, .32f - t) - max(0.f, t - 2) * 1.4f,
      .43f - .145f * lift};
  float tilt = g.snack == 2 ? 0 : 1.52f * lift;
  gloves(p + V{-.005, .106, .04}, 0, true, tilt);
  packageModel(p, g.snack, tilt, pop);
}
