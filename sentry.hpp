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
void sentries() {
  if (g.level < 4)
    return;
  for (int i : {0, 1}) {
    V foot = mount(i), hub = foot + Y * 2.15f;
    bool dead = sentryDamage(i) >= 60;
    pipe(foot - Y * .24, hub, .14, 9);
    pipe(foot, foot + Y * .41, .34, 6);
    id = 240 + i;
    pipe(hub - Y * .26, hub + Y * .22, .39, 7);
    V aim = dead ? V{0, -.7f, .7f} : (cam - hub).unit();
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
