void stampSnow(V p, float angle, int side, bool running) {
  float slope = g.level ? (section(p.z + .1f).y - section(p.z - .1f).y) * 5 : 0;
  powder::press(p, angle, side, slope,
                (running ? 78 : 62) + min(5, g.level) * 8);
}
void stepTrack(int walker, V a, V b) {
  static float distance[32]{};
  static int side[32]{};
  if (!outside(b) || g.cave.active)
    return;
  V d = b - a;
  float len = d.len();
  if (len < .0001f || len > .4f)
    return;
  distance[walker] += len;
  if (distance[walker] < .56f)
    return;
  distance[walker] = 0;
  int foot = side[walker] ^= 1;
  float angle = atan2(d.x, d.z);
  V p = b + X.yaw(angle) * (foot ? .105f : -.105f);
  p.y = ground(p) + .021f;
  if (abs(p.y - b.y) < .32f)
    stampSnow(p, angle, foot, len > .025f);
}
void tracks() {
  if (powder::deep())
    return;
  for (auto &t : powder::tiles) {
    if (t.level != g.level)
      continue;
    V o{float(t.x), t.height, float(t.z)};
    if ((o - cam).len() > 30)
      continue;
    powder::active = &t;
    quad(o, X, Z + Y * t.slope, 64);
  }
}
void snowfall() {
  if (!outside(cam))
    return;
  int storm = 1 + min(g.level, 3);
  for (int i = 0; i < storm * 430; i++) {
    int y = (i * 137 + int(clockTime * (90 + i % 170))) % H;
    int x = (i * 317 + int(clockTime * storm * (65 + i % 75))) % W;
    for (int j = 0; j <= i % 3; j++) {
      int k = (y + j / 2) % H * W + (x + j) % W;
      if (depth[k] < .4f)
        pixels[k] = shade(pixels[k], .52f, .71f);
    }
  }
}
void frost() {
  if (g.cold < .04f)
    return;
  static float reach[N], fracture[N];
  static bool ready = false;
  if (!ready) {
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        reach[y * W + x] = 174 + 13 * sin(x * .043f + y * .061f) +
                           7 * sin(x * .121f - y * .13f);
        fracture[y * W + x] = abs(
            sin((x + y * .71f) * .089f + sin(y * .15f) * .36f + sin(x * .08f)));
      }
    ready = true;
  }
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float d = min(min(x, W - 1 - x) * .55f, float(min(y, H - 1 - y)));
      float edge = reach[y * W + x];
      if (d > g.cold * edge)
        continue;
      U c = arctic[(y % 64) * 256 + 192 + x % 64];
      float crust = g.cold - d / edge;
      float branch = fracture[y * W + x];
      float a = min(.96f, crust * (.32f + 1.03f * (c & 255) / 255.f) +
                              (branch < .052f ? crust * .48f : 0.f));
      pixels[y * W + x] = shade(pixels[y * W + x], 1 - a, a * 1.26f);
    }
}
