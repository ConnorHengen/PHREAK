struct Shard {
  V p, v;
  float life;
  bool hot;
};
Shard shards[140];
unsigned shardCursor;
void fixtureBurst(V point, V n, bool hot) {
  if (n.dot(cam - point) < 0)
    n = n * -1;
  for (int i = 0; i < 28; i++) {
    float phase = 2.4f * i;
    shards[shardCursor++ % 140] = {
        point,
        n * (.45f + .08f * (i % 9)) +
            V{cos(phase) * 1.5f, sin(phase) * 1.7f + .8f, cos(i * .7f)},
        .34f + (i % 8) * .06f, hot};
  }
}
void scatter(float dt) {
  for (auto &s : shards)
    if (s.life > 0) {
      s.life -= dt;
      s.v.y -= 9.8f * dt;
      s.p = s.p + s.v * dt;
    }
}
void drawShards() {
  for (auto &s : shards)
    if (s.life > 0) {
      V q = (s.p - cam).yaw(-yaw).pitch(-pitch);
      if (q.z < .18f)
        continue;
      int x = 400 + lens * q.x / q.z, y = 225 - lens * q.y / q.z;
      for (int i = 0; i < (s.hot ? 5 : 3); i++) {
        int j = y + i, k = x + i / 3;
        if (k >= 0 && k < W && j >= 0 && j < H && depth[j * W + k] * q.z < 1)
          pixels[j * W + k] =
              composite(pixels[j * W + k],
                        s.hot ? (i < 2 ? 0xfffff8c6 : 0xffff8529) : 0xffb8e6fa,
                        min(s.hot ? 1.f : .69f, s.life * 5));
      }
    }
}
void glass(int slot, V p, V width, V height) {
  id = 300 + slot;
  quad(p, width, height, g.fixtures[slot] ? 93 : 92, 1.17f);
  id = 0;
}
void lamp(int slot, V p, V size) {
  id = 300 + slot;
  box(p, size, g.fixtures[slot] ? 95 : 94,
      g.fixtures[slot] ? .6f : 1.8f + .38f * sin(clockTime * 13 + slot));
  id = 0;
}
void fixtureLight() {
  for (int slot = 54; slot < 64; slot++)
    if (g.fixtures[slot]) {
      V pos = g.breaches[slot];
      V screen = (pos - cam).yaw(-yaw).pitch(-pitch);
      if (screen.z < -8 || screen.z > 45)
        continue;
      for (int k = 0; k < N; k++) {
        if (depth[k] == 0 || abs(1 / depth[k] - screen.z) > 8)
          continue;
        float dx = (k % W - 400) / lens / depth[k] - screen.x,
              dy = (225 - k / W) / lens / depth[k] - screen.y,
              dz = 1 / depth[k] - screen.z;
        float factor = clamp((dx * dx + dy * dy + dz * dz) * .011f, .22f, 1.f);
        if (factor < 1)
          pixels[k] = shade(pixels[k], factor);
      }
    }
}
