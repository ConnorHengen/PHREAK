// Static security mounts use two bytes of the sector loot field. The dock
// pickup mask is only active in Dead Air.
float charge[2]{};
V mount(int i) {
  auto &path = mission().path;
  int span = i ? 7 : 1;
  float z = path[span].z * .55f + path[span + 1].z * .45f;
  return route(z, (i ? 1 : -1) * (section(z).r - 1.05f));
}
int sentryDamage(int i) { return (g.loot >> (8 * i)) & 255; }
V securityHub(int i) {
  V base = mount(i);
  if (!i)
    return base + Y * 2.15f;
  if (sentryDamage(i) >= 60)
    return base + Y * .48f;
  float travel = 1.55f + 1.12f * sin(clockTime * 1.46f);
  return base - X * travel + Y * (2.08f + .39f * sin(clockTime * 2.4f));
}
void sentries() {
  if (g.level < 4)
    return;
  for (int i : {0, 1}) {
    V foot = mount(i), hub = securityHub(i);
    bool dead = sentryDamage(i) >= 60;
    if (!i)
      pipe(foot - Y * .24, hub, .14, 9);
    pipe(foot, foot + Y * .41, .34, 6);
    id = 240 + i;
    if (i) {
      for (float side : {-1.f, 1.f}) {
        V motor = hub + X * (side * .54f);
        pipe(hub, motor, .093, 39);
        pipe(motor - Y * .11f, motor + Y * .11f, .214, 7);
        if (!dead) {
          V blade = X.yaw(clockTime * 27) * .26;
          pipe(motor + Y * .13f - blade, motor + Y * .13f + blade, .035, 9);
          pipe(motor - Y * .09f, motor - Y * .15f, .15, 44, 2);
        }
      }
    }
    pipe(hub - Y * .26, hub + Y * .22, .39, 7);
    V aim = dead ? V{0, -.7f, .7f} : (g.p + Y * 1.25f - hub).unit();
    pipe(hub, hub + aim * .86, .096, 39);
    pipe(hub + aim * .65, hub + aim * .9, .13, 9);
    pipe(hub + Y * .22, hub + Y * .35, .14,
         dead            ? 9
         : charge[i] > 1 ? 63
                         : 110,
         dead ? .6 : 1.9);
    id = 0;
  }
}
