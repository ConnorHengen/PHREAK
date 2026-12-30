float plumeNoise(float, float, float);
namespace optics {
unsigned char emission[N];
constexpr int sw = W / 4, sh = (H + 3) / 4;
U mirror[sw * sh];
bool wet = false;
// Reproject the opaque depth field through the pool plane. Resolve frontmost
// mirrored samples first and leave off-screen rays as ordinary water.
void reflect() {
  wet =
      g.level == 5 && cam.y > 13.93f && cam.x > 7 && cam.z > 56 && cam.z < 129;
  if (!wet)
    return;
  fill_n(mirror, sw * sh, 0);
  static float nearest[sw * sh];
  fill_n(nearest, sw * sh, 0.f);
  for (int y = 0; y < H; y += 2)
    for (int x = 0; x < W; x += 2) {
      int k = y * W + x;
      if (depth[k] <= 0)
        continue;
      float z = 1 / depth[k], v = (225 - y) * z / lens;
      float dy = cam.y - 13.93f + cameraAxis.y * z + upAxis.y * v;
      if (dy < .015f)
        continue;
      float d = z - 2 * dy * cameraAxis.y;
      if (d <= .1f)
        continue;
      int i = int((400 + (x - 400) * z / d) * .25f),
          j = int((225 - lens * (v - 2 * dy * upAxis.y) / d) * .25f);
      if (i < 0 || i >= sw || j < 0 || j >= sh)
        continue;
      int m = j * sw + i;
      if (nearest[m] == 0 || d < nearest[m]) {
        nearest[m] = d;
        mirror[m] = pixels[k];
      }
    }
}
// GGX distribution, Schlick Fresnel and Smith visibility. Return the scalar
// radiance multiplier also consumed by the Metal and D3D11 visibility passes.
float response(int t, float u, float v, int k, U color, V n, V view,
               float gain) {
  if (unsigned(t) >= 256)
    return gain;
  int i = t % 16 * 32 + min(31, int((u - floor(u)) * 32)),
      j = t / 16 * 32 + min(31, int((v - floor(v)) * 32));
  auto m = surfaceMaps + 3 * (j * 512 + i);
  int lum = max({(color >> 16) & 255, (color >> 8) & 255, color & 255});
  emission[k] = (m[2] * lum) / 255;
  if (m[2])
    return max(gain, 1 + emission[k] * .004f);
  if (m[0] > 173)
    return gain;
  V l{.36f, .87f, -.32f};
  V h = (view + l).unit();
  float nv = abs(n.dot(view)), nl = abs(n.dot(l)), nh = abs(n.dot(h));
  float rough = m[0] / 255.f, metal = m[1] / 255.f;
  float a2 = rough * rough * rough * rough, d = 1 + nh * nh * (a2 - 1);
  float g = (rough + 1) * (rough + 1) * .125f;
  float f0 = .04f + metal * (lum / 255.f - .04f),
        q = clamp(1 - abs(view.dot(h)), 0.f, 1.f);
  float spec = (f0 + (1 - f0) * q * q * q * q * q) * a2 /
               (12.566f * d * d * (nv * (1 - g) + g) * (nl * (1 - g) + g));
  return gain * (1 - .1f * metal) + min(.97f, spec * nl * .74f);
}
void bloom() {
  struct Light {
    float r, g, b;
  };
  static Light a[sh][sw], b[sh][sw];

  for (auto &row : a)
    fill_n(row, sw, Light{});
  bool lit = false;
  for (int k = 0; k < N; k++)
    if (emission[k] > 42) {
      U c = pixels[k];
      auto &p = a[k / W / 4][k % W / 4];
      float e = emission[k] / 4080.f;
      p.r += e * ((c >> 16) & 255);
      p.g += e * ((c >> 8) & 255);
      p.b += e * (c & 255);
      lit = true;
    }
  if (!lit)
    return;
  for (int pass = 0; pass < 4; pass++) {
    auto &src = pass % 2 ? b : a;
    auto &dst = pass % 2 ? a : b;
    for (int y = 0; y < sh; y++)
      for (int x = 0; x < sw; x++) {
        Light out{};
        for (int j = -2; j <= 2; ++j) {
          auto l = src[clamp(y + (pass % 2 ? j : 0), 0, sh - 1)]
                      [clamp(x + (pass % 2 ? 0 : j), 0, sw - 1)];
          float w = (3 - abs(j)) / 9.f;
          out.r += w * l.r;
          out.g += w * l.g;
          out.b += w * l.b;
        }
        dst[y][x] = out;
      }
  }
  for (int k = 0; k < N; k++) {
    auto l = a[k / W / 4][k % W / 4];
    if (l.r + l.g + l.b < 5)
      continue;
    U c = pixels[k];
    pixels[k] = rgb((c >> 16 & 255) + l.r * .59f, (c >> 8 & 255) + l.g * .59f,
                    (c & 255) + l.b * .59f);
  }
}
// Integrate a turbulent density volume front-to-back, clipped by opaque depth.
void burst() {
  if (g.level != 5 || g.blast <= 0)
    return;
  float age = 2 - g.blast, radius = 1.2f + age * 2.4f;
  V origin = (cam - V{0, 16.2f + age * 1.6f, 103.65f});
  for (int y = 0; y < H; y += 2)
    for (int x = 0; x < W; x += 2) {
      V ray = cameraAxis + rightAxis * ((x - 400) / lens) +
              upAxis * ((225 - y) / lens);
      V o = origin;
      o.x *= .38f;
      V d = ray;
      d.x *= .38f;
      float a = d.dot(d), b = o.dot(d),
            disc = b * b - a * (o.dot(o) - radius * radius);
      if (disc <= 0)
        continue;
      float start = max(0.f, (-b - sqrt(disc)) / a),
            end = (-b + sqrt(disc)) / a;
      int k = y * W + x;
      if (depth[k] > 0)
        end = min(end, 1 / depth[k]);
      if (end <= start)
        continue;
      float opacity = 0, heat = 0, step = (end - start) / 12;
      for (int j = 0; j < 12 && opacity < .98f; j++) {
        V p = o + d * (start + step * (j + .5f));
        float density =
            clamp(1 - p.len() / radius +
                      (plumeNoise(p.x * .9f, p.y - age * 3, p.z) - .55f) * 1.3f,
                  0.f, 1.f);
        float alpha = (1 - opacity) * min(.95f, density * step * 1.6f);
        heat += alpha * clamp(.63f - age * .88f + density * 1.21f, 0.f, 1.f);
        opacity += alpha;
      }
      if (opacity < .01f)
        continue;
      float h = heat / opacity;
      U flame =
          rgb(53 + 267 * h, 55 + 124 * h * h, 61 - 39 * h + 54 * h * h * h * h);
      for (int i : {k, k + 1, k + W, k + W + 1}) {
        if (depth[i] > 0 && start >= 1 / depth[i])
          continue;
        pixels[i] =
            composite(pixels[i], flame, opacity * min(1.f, g.blast * 3));
        emission[i] = int(heat * heat * 149);
      }
    }
}
} // namespace optics
