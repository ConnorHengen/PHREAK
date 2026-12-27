void tracks() {
  for (auto &f : g.prints)
    if (f.life > 0) {
      V a = X.yaw(f.angle) * .18f, b = Z.yaw(f.angle) * .36f;
      if (g.level) {
        float slope = (section(f.p.z + .1f).y - section(f.p.z - .1f).y) * 5;
        a.y = slope * a.z;
        b.y = slope * b.z;
      }
      printAngle = f.angle;
      quad(f.p - (a + b) * .5f, a, b, 64 + f.side, f.life);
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
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float d = min(min(x, W - 1 - x) * .55f, float(min(y, H - 1 - y)));
      if (d > g.cold * 135)
        continue;
      U c = arctic[(y % 64) * 256 + 192 + x % 64];
      float a = (g.cold - d / 135) * (.16f + .74f * (c & 255) / 255.f);
      pixels[y * W + x] = shade(pixels[y * W + x], 1 - a, a * 1.26f);
    }
}
