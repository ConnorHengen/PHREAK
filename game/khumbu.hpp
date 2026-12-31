namespace divide {
float farHeight(float, float);
}
namespace ridge {
float axis();
float summit();
} // namespace ridge
// Terrain3D RF export, 1024 samples square. Local x east, z north.
// The south approach is registered separately from the interior surveys.
extern unsigned char fieldMaps[3][512*512*3];
namespace khumbu {
constexpr int size = 1024;
constexpr float metres = 33.75f;
uint16_t heights[size * size];
bool load() {
  ifstream in("assets/khumbu.r16", ios::binary);
  return in.read((char *)heights, sizeof heights) && in.peek() == EOF;
}
float at(int x, int y) { return heights[y * size + x] * .25f; }
// Render a perspective height field in front-to-back column order.
// Only the sky colour is written, keeping remote peaks out of aim/depth IDs.
void draw() {
  if (g.cave.active || (!outside(cam) && !outside(g.p)))
    return;
  constexpr float base[] = {5520, 5670, 5850, 6710, 5960,
                            6100, 6290, 6380, 6590, 6480};
  float cx = 516 + cam.x / metres,
        cy = 829 - (base[g.level] - 5520) * .072f - cam.z / metres;
  float eye = base[g.level] + cam.y;
  float turn = .94f;
  if (range3d::active(g.p)) {
    cx = 516 - (cam.z + 176) / metres;
    cy = 529 + (10240 - cam.x) / metres;
    turn = -pi * .5f;
    eye = 5520 + cam.y;
  }
  if (ridge::on(g.p)) {
    float t = clamp((cam.x - 20) / 60, 0.f, 1.f);
    turn += (-pi * .5f - turn) * t;
    cx += (516 - (cam.z - ridge::axis()) / metres - cx) * t;
    cy += (529 + (ridge::summit() - cam.x) / metres - cy) * t;
  }
  if (divide::active()) {
    cx = 516 + (cam.x - 2048) / metres;
    cy = 529 - (cam.z - 2048) / metres;
    eye = 7000 + cam.y;
    turn = 0;
  }
  float cp = cos(pitch), sp = sin(pitch);
  // Summit is west of the central line of travel.
  V ahead = Z.yaw(yaw + turn), right = X.yaw(yaw + turn);
  for (int y = 0; y < H; y++) {
    float h = clamp(.97f - ((225 - y) / lens + pitch) * 1.02f, 0.f, 1.f);
    fill_n(pixels + y * W, W, rgb(31 + 161 * h, 69 + 146 * h, 136 + 99 * h));
  }
  for (int x = 0; x < W; x++) {
    float screen = (x - 400) / lens;
    V ray = ahead + right * screen;
    int bottom = H;
    U previous = 0;
    float lastDepth = -100;
    bool mountain = divide::active();
    for (float d = mountain ? 1.5f : 22; d < 1170 && bottom > 0;
         d +=
         mountain ? clamp(d * .021f, .065f, 1.25f) : max(.68f, d * .003f)) {
      float u = cx + d * ray.x, v = cy - d * ray.z;
      if (u < 2 || v < 2 || u >= size - 3 || v >= size - 3)
        break;
      int i = int(u), j = int(v);
      float s = u - i, t = v - j;
      float a = at(i, j), b = at(i + 1, j), c = at(i, j + 1),
            e = at(i + 1, j + 1);
      float h = (a + (b - a) * s) * (1 - t) + (c + (e - c) * s) * t;
      if (mountain && d < 24) {
        float px = cam.x + d * metres * ray.x, pz = cam.z + d * metres * ray.z;
        float mix = clamp((24 - d) / 10, 0.f, 1.f);
        float local = divide::farHeight(px, pz);
        h += (local - h) * mix;
      }
      float slope = (h - eye) / (d * metres), depth = cp + slope * sp;
      if (depth <= .01f)
        continue;
      int y = max(0, int(225 - lens * (slope * cp - sp) / depth));
      if (y >= bottom)
        continue;
      V n = V{(a - b) * (1 - t) + (c - e) * t, metres,
              (c - a) * (1 - s) + (e - b) * s}
                .unit();
      if (mountain) {
        // Centre the lighting stencil across both sides of a survey cell.
        auto normalAt = [&](int x, int z) {
          return V{at(x - 1, z) - at(x + 1, z), 2 * metres,
                   at(x, z + 1) - at(x, z - 1)};
        };
        V nearRow = normalAt(i, j) * (1 - s) + normalAt(i + 1, j) * s;
        V farRow = normalAt(i, j + 1) * (1 - s) + normalAt(i + 1, j + 1) * s;
        n = (nearRow * (1 - t) + farRow * t).unit();
        if (d < 24) {
          float px = cam.x + d * metres * ray.x,
                pz = cam.z + d * metres * ray.z;
          float mix = clamp((24 - d) / 10, 0.f, 1.f);
          V detail{
              divide::farHeight(px - 6, pz) - divide::farHeight(px + 6, pz), 12,
              divide::farHeight(px, pz - 6) - divide::farHeight(px, pz + 6)};
          n = (n * (1 - mix) + detail.unit() * mix).unit();
        }
      }
      float sun = clamp(n.dot({-.81, .52, -.28}), 0.f, 1.f);
      float snow = clamp((n.y - .64f) * 4 + (h - 6750) * .00038f, 0.f, 1.f);
      float haze = mountain ? clamp(.12f + d * .008f, .12f, .8f)
                            : clamp(d * .00067f, .05f, .57f);
      float r = 34 + 64 * sun + snow * (65 + 108 * sun);
      float g = 48 + 60 * sun + snow * (78 + 72 * sun);
      float b2 = 79 + 40 * sun + snow * (88 + 50 * sun);
      U col = composite(rgb(r, g, b2), rgb(138, 179, 226), haze);
      int span = bottom - y;
      bool continuous =
          mountain && span > 1 && d - lastDepth < max(.2f, d * .04f);
      while (bottom > y) {
        --bottom;
        float f = float(bottom-y)/span;
        U pixel = continuous ? composite(col, previous, f) : col;
        if (mountain && d<24) {
          // A near-vertical cliff can span dozens of pixels between depth samples.
          // Project each row onto the rock rather than stretching the crest colour.
          float distance = (continuous ? d+(lastDepth-d)*f : d)*metres;
          float screenY = (225-bottom)/lens;
          float altitude = eye + distance*(sp+screenY*cp)/max(.1f,cp-screenY*sp);
          float along=abs(ray.z)>abs(ray.x)?cam.x+distance*ray.x:cam.z+distance*ray.z;
          int tx=int(15*along+3*altitude)&511;
          int ty=int(15*altitude-2*along)&255;
          int sample=fieldMaps[0][3*((256+ty)*512+tx)+1];
          float gain=1+clamp((24-d)*.08f,0.f,1.f)*(1-.72f*snow)*(sample-84)*.006f;
          pixel=shade(pixel,gain);
        }
        pixels[bottom*W+x]=pixel;
      }
      previous = col;
      lastDepth = d;
    }
  }
}
struct Spur {
  int level;
  float z, rise;
};
constexpr Spur spurs[] = {{1, 13, 4.8}, {5, 26, 6}, {6, 51, 5.4}, {3, 90, 7.5}};
const Spur *face(float z) {
  if (!g.cave.active)
    for (auto &f : spurs)
      if (f.level == g.level && abs(z - f.z) <= 3.25f)
        return &f;
  return nullptr;
}
V anchor(float z) {
  auto a = section(z);
  return {a.x + a.r, a.y, z};
}
float terrace(V p) {
  auto f = face(p.z);
  if (!f || abs(p.z - f->z) > 2.72f)
    return -1000;
  V a = anchor(p.z);
  return p.x >= a.x - .05f && p.x <= a.x + 4.4f ? a.y + f->rise : -1000;
}
bool nearIce() {
  auto f = face(g.p.z);
  if (!f || abs(g.p.z - f->z) > 2.5f || g.grip.mode || abs(g.vy) > .01f)
    return false;
  V d = anchor(g.p.z) - g.p;
  return d.x >= .4f && d.x < 1.95f && abs(d.y) < .27f;
}
void ledges() {
  for (auto f : spurs)
    if (f.level == g.level) {
      for (int j = 0; j < 16; j++) {
        float z = f.z - 3.2f + j * .4f;
        V a = anchor(z), b = anchor(z + .4f);
        auto point = [&](V v, int k) {
          float t = k / 7.f;
          return v + Y * (f.rise * t) +
                 X * (.11f + .16f * sin(3 * v.z + 2 * t) * sin(pi * t));
        };
        for (int k = 0; k < 7; k++) {
          surface(point(a, k), point(b, k), point(b, k + 1), point(a, k + 1),
                  k == 6 ? 252 : 253, 1.33);
        }
        V cap = a + Y * f.rise, end = b + Y * f.rise;
        surface(cap - X * .16, end - X * .16, end + X * 4.8, cap + X * 4.8, 252,
                1.44);
        if (j % 4 == 1) {
          V bolt = point(a, 1) - X * .09;
          pipe(bolt, bolt + Y * .65, .046, 6, 1.8);
          pipe(bolt + Y * .18, bolt + Y * .44, .05, 110, 2);
        }
        if (!j || j == 15) {
          V v = j ? b : a;
          quad(v, X * 4.8, Y * f.rise, 50, 1.18, 2);
        }
      }
    }
}
} // namespace khumbu
