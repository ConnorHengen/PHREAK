// The concession and public address receiver share a steel plinth.
V kiosk() { return g.level ? route(5, mission().path[1].x > 0 ? -2.15f : 2.15f) : V{2.45f, 0, -14.7f}; }
bool shopping() {
  V d = g.p - kiosk();
  return !g.sold && !g.transit && d.z < 0 && d.len() < 2.15f;
}
bool medical() { return g.level == 2 || g.level == 7 || g.level == 9; }
int channel() {
  if (g.blackout)
    return 139;
  if (g.level == 3 && g.transit >= 5)
    return 151;
  float t = fmod(clockTime, 9.f);
  return t < 6 ? 138 : t < 7 ? 150 : 152;
}
void plazaWorld() {
  V a = kiosk() - X * .71f;
  box(a, {1.42f, 2.15f, .8f}, 4);
  quad(a + V{.04f, .08f, -.02f}, X * 1.34f, Y * 2, medical() ? 137 : 136,
       g.sold ? .42f : 1.35f);
  box(a + V{.12f, .04f, -.04f}, {1.18f, .04f, .05f}, g.sold ? 4 : 15, 2);
  id = 600;
  box(a + V{-.12f, 2.15f, .04f}, {1.66f, 1.22f, .65f}, 4);
  quad(a + V{-.04f, 2.22f, .015f}, X * 1.5f, Y * 1.08f, channel(), 1.55);
  id = 0;
  if (!g.level) {
    quad({-3, 4, -1.6f}, X * 6, Y * 4, 140, 1.7);
    for (int side : {-1, 1}) {
      quad({side * 6.94f, 6, -22}, Z * 21, Y * 15, 144, 1.55, 5);
      for (int j = 0; j < 4; j++)
        quad({side * 6.9f, .2f, -20.f + j * 4.5f}, Z * 4, Y * 3.7f,
             side < 0 ? 146 - j % 2 : 141 + j % 3, 1.35);
    }
    quad({-5, 1.5, -16.02f}, X * 1.5, Y * 1.5, 142, 1.3);
    quad({-2, 0, -9.02f}, X * 1.5, Y * 1.5, 141, 1.4);
    return;
  }
  const int posters[] = {140, 142, 143, 151, 141, 146, 142, 147, 150, 143};
  auto &m = mission();
  for (int j = 0; j < 9; j++) {
    auto b = m.path[j], c = m.path[j + 1];
    for (int s : {-1, 1}) {
      if ((j == room().span && s == room().side) ||
          (g.level >= 4 && j == 6 && s == spur().side))
        continue;
      V start{b.x + s * b.r, b.y, b.z}, end{c.x + s * c.r, c.y, c.z};
      if (!b.h) {
        quad(start + X * (s * 9) - Y * 12, end - start, Y * 34, 144, 1.45, 6);
      } else if (s == (j % 2 ? 1 : -1)) {
        V span = end - start;
        float w = min(b.h * .60f - .55f, span.len() * .4f);
        quad(start + span * .5f - span.unit() * (w * .5f) - X * (s * .08f) +
                 Y * .55f,
             span.unit() * w, Y * w, j % 3 == 1 ? 145 : posters[g.level], 1.45);
      }
    }
  }
  if (g.level == 3) {
    V p = consoleAt(2) + Z * 1.8f;
    box(p - X * 2 - Y * .1f + Y * 2, {4, 2, .14f}, 4);
    quad(p - X * 1.9f + Y * 2 - Z * .02f, X * 3.8f, Y * 1.8f,
         g.transit >= 5 ? 151 : 138, 1.6);
  }
}
