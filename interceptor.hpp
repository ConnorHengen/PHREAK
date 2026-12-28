// Skyline has no fixed sentries. Its two saved damage bytes track the fans.
constexpr unsigned relayFlag = 1u << 28;
bool alternativeFeed() { return g.survey[5] & relayFlag; }
bool jamming() {
  return g.level == 3 && g.step == 2 && !g.transit &&
         (sentryDamage(0) < 60 || sentryDamage(1) < 60);
}
float salvo = 0;
V interceptor() {
  return route(93.4f, 1.85f * sin(clockTime * .97f)) +
         Y * (3.32f + .46f * sin(clockTime * 2.1f));
}
V turbine(int side) {
  return interceptor() + X * (side ? 1.49f : -1.49f) +
         Y * (sentryDamage(side) >= 60 ? -.46f : .08f);
}
void runway() {
  if (g.level != 3 || cam.z < 67)
    return;
  // Snow poles and twin threshold lights continue to the transmitter.
  for (float s : {-1.f, 1.f}) {
    for (int j = 0; j < 6; j++) {
      float z = 86.f + 1.71f * j;
      V a = route(z, s * (section(z).r - .65f));
      pipe(a, a + Y * 1.16f, .072, 6);
      pipe(a + Y * 1.16f, a + Y * 1.45f, .083, jamming() ? 63 : 94, 2.3f);
    }
  }
  if (!jamming())
    return;
  V hub = interceptor(), aim = (g.p + Y * 1.3f - hub).unit();
  id = 742;
  pipe(hub - Y * .37f, hub + Y * .32f, .73, 7);
  pipe(hub + Y * .32f, hub + Y * .51f, .5, 39);
  pipe(hub, hub + aim * .84f, .34, 9);
  pipe(hub + aim * .84f, hub + aim * .92f, .2, salvo > 1.2f ? 63 : 94, 2.4f);
  for (int i : {0, 1}) {
    bool live = sentryDamage(i) < 60;
    V fan = turbine(i);
    id = 742;
    pipe(hub, fan, .175, 39);
    pipe(hub + Y * .27f, fan + Y * .27f, .069, 4);
    id = 740 + i;
    pipe(fan - Y * .36f, fan + Y * .31f, .53, live ? 6 : 9, 1.3);
    pipe(fan - Y * .135f, fan + Y * .1f, .55, live ? 63 : 9, live ? 2.4 : .55);
    if (!live)
      continue;
    for (int k = 0; k < 3; k++) {
      V v = X.yaw(clockTime * 22 + pi * k / 3) * .66f;
      pipe(fan + Y * .38f - v, fan + Y * .38f + v, .055, 4);
    }
    pipe(fan - Y * .37f, fan - Y * .56f, .24, 94, 1.7);
  }
  id = 0;
}
