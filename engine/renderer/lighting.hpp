namespace lighting {
// Irradiance probes. Bake by sampling the authored floor plan from
// eight directions. Red is direct illumination, green is ambient visibility.
constexpr int nx = 320, nz = 512;
struct Map {
  int level = -1;
  vector<U> texels;
  float sample(float x, float z) const {
    if (texels.empty())
      return 1;
    float u = 2 * x + 128, v = (z + 28) * 16 / 9;
    if (!(u >= 0 && v >= 0 && u < nx - 1 && v < nz - 1))
      return 1;
    int i = int(v) * nx + int(u);
    u -= int(u);
    v -= int(v);
    auto read = [&](int k) { return float(texels[k] & 255); };
    return ((read(i) * (1 - u) + read(i + 1) * u) * (1 - v) +
            (read(i + nx) * (1 - u) + read(i + nx + 1) * u) * v) /
           192.f;
  }
};
Map active;
string path(int level) { return "assets/light/" + to_string(level) + ".png"; }
Map read(int level) {
  int w, h, n;
  auto data = stbi_load(path(level).c_str(), &w, &h, &n, 3);
  Map m{level, {}};
  if (data && w == nx && h == nz) {
    m.texels.resize(nx * nz);
    for (int i = 0; i < nx * nz; i++)
      m.texels[i] = unsigned((.72f * data[i * 3] + .28f * data[i * 3 + 1]));
  }
  stbi_image_free(data);
  return m;
}
bool bake() {
  filesystem::create_directories("assets/light");
  for (int l = 0; l <= 10; l++) {
    g.level = l == 10 ? 8 : l;
    g.cave.active = l == 10;
    vector<unsigned char> solid(nx * nz), out(nx * nz * 3);
    vector<V> lights;
    for (int j = 0; j < nz; j++)
      for (int i = 0; i < nx; i++) {
        V p{(i - 128) * .5f, 0, j * .5625f - 28};
        p.y = ground(p);
        solid[j * nx + i] = !valid(p);
      }
    if (l == 10) {
      for (int j = 0; j < 4; j++)
        for (float x : {95.3f, 104.7f})
          lights.push_back({x, 0, 2.f + j * 14});
    } else if (l) {
      for (auto &a : mission().path)
        if (a.h > 0)
          lights.push_back({a.x, 0, a.z});
    } else
      for (int j = -3; j < 9; j++)
        lights.push_back({0, 0, 1.f + j * 5});
    for (int j = 0; j < nz; j++)
      for (int i = 0; i < nx; i++) {
        int k = j * nx + i;
        float sky = 1;
        for (int dz = -1; dz <= 1; dz++)
          for (int dx = -1; dx <= 1; dx++)
            if (dx || dz)
              for (int r = 1; r <= 6; r++) {
                int x = i + dx * r, z = j + dz * r;
                if (x < 0 || z < 0 || x >= nx || z >= nz)
                  break;
                if (solid[z * nx + x]) {
                  sky -= (7 - r) / 48.f;
                  break;
                }
              }
        float pool = 0;
        V pos{(i - 128) * .5f, 0, j * .5625f - 28};
        for (auto light : lights) {
          V d = light - pos;
          pool = max(pool, 1.f / (1 + .12f * d.dot(d)));
        }
        out[3 * k] = int(174 + 68 * pool);
        out[3 * k + 1] = int(94 + 104 * clamp(sky, 0.f, 1.f));
        out[3 * k + 2] = solid[k] ? 255 : 0;
      }
    if (!stbi_write_png(path(l).c_str(), nx, nz, 3, out.data(), nx * 3))
      return false;
  }
  return true;
}
void select() {
  int level = g.cave.active ? 10 : g.level;
  if (active.level != level)
    active = read(level);
}
// Trace the visible depth field toward the light. Keep the sampling segment
// short to avoid treating far foreground silhouettes as nearby occluders.
void illuminate() {
  if (!gpu::shadows)
    return;
  V light = g.p + Y * 2.3f + X.yaw(g.angle) * .53f;
  float energy = g.lamp ? .56f : 0.f;
  if (flash > 0)
    energy += 1.1f;
  if (g.cave.active) {
    light = g.cave.beast + Y * 3;
    energy += .34f;
  }
  for (auto &shot : projectiles)
    if (shot.age > 0 && (shot.p - cam).len() < 8) {
      light = shot.p;
      energy = 1.1f;
      break;
    }
  if (energy == 0)
    return;
  V q = (light - cam).yaw(-yaw).pitch(-pitch);
  // Retain the opaque depth snapshot even when HUD or glass later masks
  // a receiver. Water composites against CPU-lit colour in the pool area.
  bool defer = gpu::capture && gpu::nativeLighting && g.level != 5;
  if (defer) {
    gpu::frame.constants.source = {q.x, q.y, q.z, energy};
    for (int k = 0; k < N; k++)
      gpu::frame.visible[k].inverseDepth = depth[k];
  }
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      int k = y * W + x;
      if (depth[k] < .063f)
        continue;
      float z = 1 / depth[k];
      V p{(x - 400) * z / lens, (225 - y) * z / lens, z}, d = q - p;
      float dist = d.dot(d);
      if (dist >= 49)
        continue;
      if (defer && gpu::frame.visible[k].tag && gpu::previous[k] == pixels[k]) {
        gpu::frame.visible[k].deferred = 1;
        continue;
      }
      float gain = energy * (1 - dist / 49) / (1 + .25f * dist);
      float shadow = 0;
      for (int i = 1; i <= 9; i++) {
        V a = p + d * (i * .095f);
        if (a.z < .15f)
          break;
        int u = int(400 + lens * a.x / a.z), v = int(225 - lens * a.y / a.z);
        if (u < 0 || u >= W || v < 0 || v >= H)
          break;
        float w = depth[v * W + u];
        if (w > 0 && a.z - 1 / w > .085f && a.z - 1 / w < .68f) {
          // A depth-tested penumbra grows with distance from the receiver.
          int radius = 1 + i / 3;
          for (int off : {-radius, 0, radius})
            for (int dy : {-radius, 0, radius}) {
              float sample =
                  depth[clamp(v + dy, 0, H - 1) * W + clamp(u + off, 0, W - 1)];
              if (sample > 0 && a.z - 1 / sample > .065f &&
                  a.z - 1 / sample < .78f)
                shadow += 1.f / 9;
            }
          break;
        }
      }
      float factor = 1 + gain * (1.f - 1.31f * shadow);
      pixels[k] = shade(pixels[k], factor);
      if (gpu::capture && gpu::frame.visible[k].tag) {
        gpu::previous[k] = pixels[k];
        gpu::frame.visible[k].light *= factor;
      }
    }
}
} // namespace lighting
