// Test against the same plume volume used for the particle field.
V plume(int i) {
  return V{3.5f + i % 2 * 1.7f, 0, 5 + i * 2.7f} + V{-1.8f, 1.5f, 0};
}
bool concealed(V a, V b) {
  V d = b - a;
  for (int i = 0; i < 5; i++)
    if (g.leaks[i] > 0) {
      V c = plume(i);
      float u = clamp((c - a).dot(d) / max(.001f, d.dot(d)), 0.f, 1.f);
      if ((c - (a + d * u)).len() < 1.55f)
        return true;
    }
  return false;
}
constexpr V streetVents[]={{-1.6f,0,-13.4f},{4.9f,0,-8.3f},{-5.8f,0,-17.2f}};
void vapor() {
  for (int i = 0; i < (g.level ? 5 : 8); i++) {
    bool street = i>=5;
    float pressure = street ? .42f+.24f*sin(clockTime*1.6f+i) : g.leaks[i];
    if (pressure > 0) {
      for (int j = 0; j < 68; j++) {
        float t = fmod(clockTime * .83f + j * .618f, 1.f);
        V p = street ? streetVents[i-5] +
          V{t*(.48f+sin(j*1.3f)*.5f),.08f+2.25f*t,t*.48f*cos(j*2.6f)}
          : plume(i) + V{1.06f - t * 2.6f,
                           -.55f + t * 1.35f + sin(j * 3.2f) * t,
                           cos(j * 1.8f) * t};
        V q = (p - cam).yaw(-yaw).pitch(-pitch);
        if (q.z <= .16f)
          continue;
        int cx = W / 2 + lens * q.x / q.z, cy = H / 2 - lens * q.y / q.z;
        int r = clamp(int(lens * (.09f + .52f * t) / q.z), 1, 150);
        for (int y = max(0, cy - r); y <= min(H - 1, cy + r); y++)
          for (int x = max(0, cx - r); x <= min(W - 1, cx + r); x++) {
            int k = y * W + x;
            float f =
                1 - float((x - cx) * (x - cx) + (y - cy) * (y - cy)) / (r * r);
            if (f <= 0 || depth[k] * q.z > 1)
              continue;
            float a = f * (1 - t) * .52f * min(1.f, pressure);
            pixels[k] = shade(pixels[k], 1 - a, a * 1.27f);
          }
      }
    }
}
}
