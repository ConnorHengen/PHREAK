float plumeNoise(float, float, float);
namespace optics {
unsigned char emission[N];
constexpr int sw = W / 4, sh = (H + 3) / 4;
U mirror[sw * sh];
bool wet = false;
// Independent planar pass. Clip at the waterline and the reflected near
// plane before dividing. Submit before the main camera's frustum test.
float inverseDepth[sw * sh];
constexpr float plane = 13.93f;
void beginMirror() {
  wet = g.level == 5 && !g.cave.active && cam.y > plane && cam.x > 7 &&
        cam.z > 56 && cam.z < 129;
  if (!wet)
    return;
  if (gpu::tiles.empty())
    gpu::materials();
  fill_n(mirror, sw * sh, 0);
  fill_n(inverseDepth, sw * sh, 0.f);
}
void reflectedTriangle(Point a, Point b, Point c, int t, float gain) {
  if (unsigned(t) >= 256 || t == 153 || (t >= 116 && t <= 118))
    return;
  if (max({a.p.y, b.p.y, c.p.y}) <= plane)
    return;
  Point q[6] = {a, b, c}, out[6];
  int count = 3;
  auto clip = [&](auto distance) {
    int n = 0;
    for (int i = 0; i < count; i++) {
      Point l = q[i], r = q[(i + 1) % count];
      float x = distance(l.p), y = distance(r.p);
      if (x >= 0)
        out[n++] = l;
      if ((x >= 0) != (y >= 0)) {
        float h = x / (x - y);
        out[n++] = {l.p + (r.p - l.p) * h, l.u + h * (r.u - l.u),
                    l.v + h * (r.v - l.v)};
      }
    }
    count = n;
    copy_n(out, n, q);
  };
  clip([](V p) { return p.y - plane; });
  for (int i = 0; i < count; i++) {
    V d = q[i].p - cam;
    d.y = 2 * plane - q[i].p.y - cam.y;
    q[i].p = {d.dot(rightAxis), d.dot(upAxis), d.dot(cameraAxis)};
  }
  clip([](V p) { return p.z - .045f; });
  for (int i = 0; i < count; i++) {
    V &p = q[i].p;
    p = {100 + .25f * lens * p.x / p.z, 56.25f - .25f * lens * p.y / p.z,
         1 / p.z};
    q[i].u *= p.z;
    q[i].v *= p.z;
  }
  for (int i = 2; i < count; i++) {
    Point l = q[0], m = q[i - 1], r = q[i];
    V o = l.p, d = m.p - o, e = r.p - o;
    int x0 = max(0, int(min({o.x, m.p.x, r.p.x}))),
        x1 = min(sw - 1, int(max({o.x, m.p.x, r.p.x})));
    int y0 = max(0, int(min({o.y, m.p.y, r.p.y}))),
        y1 = min(sh - 1, int(max({o.y, m.p.y, r.p.y})));
    float det = d.x * e.y - d.y * e.x;
    if (x0 > x1 || y0 > y1 || abs(det) < .001f)
      continue;
    for (int y = y0; y <= y1; y++)
      for (int x = x0; x <= x1; x++) {
        float dx = x + .5f - o.x, dy = y + .5f - o.y;
        float v = (dx * e.y - dy * e.x) / det, w = (dy * d.x - dx * d.y) / det,
              u = 1 - v - w;
        if (min({u, v, w}) < 0)
          continue;
        int k = y * sw + x;
        float z = o.z + v * d.z + w * e.z;
        if (z <= inverseDepth[k])
          continue;
        auto tex = [&](float f) {
          float t = f / z;
          return int((t - floor(t)) * 128);
        };
        int tx = tex(l.u * u + m.u * v + r.u * w),
            ty = tex(l.v * u + m.v * v + r.v * w);
        U color = gpu::tiles[(128 * (t / 16) + ty) * gpu::atlasSide +
                             128 * (t % 16) + tx];
        if ((t == 200 || t == 201) && ((color >> 8) & 255) < 42)
          continue;
        if (!color)
          color = t == 224 ? 0xff94faff : 0xff70899b;
        inverseDepth[k] = z;
        mirror[k] = shade(color, gain * .85f);
      }
  }
}
// GGX distribution, Schlick Fresnel and Smith visibility. Return the scalar
// radiance multiplier also consumed by the Metal and D3D11 visibility passes.
int fieldOffset(int t,float u,float v){
  return 3*((256*(t-254)+int((v-floor(v))*256))*512+int((u-floor(u))*512));
}
float response(int t, float u, float v, int k, U color, V n, V view,
               float gain) {
  if (unsigned(t) >= 256)
    return gain;
  int i = t % 16 * 32 + min(31, int((u - floor(u)) * 32)),
      j = t / 16 * 32 + min(31, int((v - floor(v)) * 32));
  auto m = surfaceMaps + 3 * (j * 512 + i);
  unsigned char properties[3];
  if(t==254 || t==255){
    int offset=fieldOffset(t,u,v);
    auto packed=fieldMaps[2]+offset;
    auto normal=fieldMaps[1]+offset;
    properties[0]=packed[1]; properties[1]=packed[2]; properties[2]=0;
    m=properties;
    V axis=abs(n.y)>.95f ? Z : Y;
    V tangent=axis.cross(n).unit();
    n=(tangent*(normal[0]-127.5f)+n.cross(tangent)*(normal[1]-127.5f)+n*(normal[2]-127.5f)).unit();
    gain*=packed[0]/255.f*(.81f+.29f*abs(n.dot(V{.36f,.87f,-.32f})));
  }
  int lum = max({(color >> 16) & 255, (color >> 8) & 255, color & 255});
  emission[k] = (m[2] * lum) / 255;
  if (m[2])
    return max(gain, 1 + emission[k] * .004f);
  if (m[0] > 173)
    return gain;
  view = view.unit();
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
