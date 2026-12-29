// Coordinates include the underside of each suspended floor. The same spans
// drive steps, the walkable surface, camera clearance and projectile clipping.
struct Span {
  int level;
  float x, z, w, d, low, high;
  int mat;
  bool contains(V p) const {
    return p.x >= x && p.x <= x + w && p.z >= z && p.z <= z + d;
  }
  int steps() const { return max(1, int(ceil(abs(high - low) / .18f))); }
  float at(V p) const {
    int n = steps();
    return low + (high - low) * clamp(int((p.z - z) * n / d) + 1, 1, n) / n;
  }
};
constexpr Span landings[] = {
    // Customs: split stairs and a bridge above the outbound belt.
    {0, 8.8, -19, 2.6, 7, 0, 3.24, 5},
    {0, 8.8, -12, 14.7, 2.8, 3.24, 3.24, 5},
    {0, 20.5, -20.5, 3, 8.5, 3.24, 3.24, 131},
    {0, 13, -20.5, 7.5, 3, 3.24, 3.24, 131},
    {0, 12.9, -17.5, 2.4, 5.5, 3.24, 0, 5},
    // Brewery: inspection deck above the filler with access at both doors.
    {4, -19.4, 86, 2.1, 7, -10, -6.76, 5},
    {4, -22.45, 93, 5.15, 2.4, -6.76, -6.76, 7},
    {4, -19.4, 95.4, 2.1, 7, -6.76, -10, 5},
    // High Street return stairs to the upper promenade.
    {5, -4.22, 94, 2.44, 6.6, 18, 21.24, 133},
    {5, 4.78, 94, 2.44, 6.6, 18, 21.24, 133},
    {5, -8, 100.6, 16, 1.8, 21.24, 21.24, 196},
    // Nursery: a clean-room gallery with two ends and a transverse crossover.
    {9, 10.8, 110, 2, 6.8, 0, 3.06, 127},
    {9, 10.8, 116.8, 2, 7.3, 3.06, 3.06, 127},
    {9, -4.8, 121.8, 15.6, 2.3, 3.06, 3.06, 5},
    {9, -4.8, 115, 2, 6.8, 0, 3.06, 127},
};
bool customs(V p) { return !g.level && p.x > 6.33f && p.z < -2 && p.z > -22; }
bool insideCustoms(V p) {
  if (p.x > 24.62f || p.z < -21.58f || p.z > -2.4f)
    return false;
  if (p.x < 7.42f)
    return (p.z > -20.65f && p.z < -17.35f) || (p.z > -8.65f && p.z < -5.35f);
  for (float x : {15.9f, 18.6f})
    if (hypot(p.x - x, p.z + 17) < .48f)
      return false;
  for (float x : {9.1f, 20.9f, 23.15f})
    if (abs(p.x - x) < .47f && abs(p.z + 9.54f) < .47f)
      return false;
  return true;
}
float raisedFloor(V p) {
  float floor = hall::deck(p);
  if (g.level == 5 && abs(p.x) <= 8 && p.z >= 102.4f &&
      p.z <= 102.4f + .92f * cos(p.x * pi / 16))
    return 21.24f;
  for (auto &s : landings)
    if (s.level == g.level && s.contains(p))
      floor = max(floor, s.at(p));
  return floor;
}
bool slabBlocks(V p) {
  float y = raisedFloor(p);
  return p.y < y - .21f && p.y > y - .39f;
}
bool fitsLanding(V p) {
  float h = raisedFloor(p);
  return p.y >= h - .21f || p.y + 1.72f <= h - .31f;
}
void galleryWorld() {
  for (auto &s : landings) {
    if (s.level != g.level || abs(cam.z - s.z) > 44)
      continue;
    int n = s.steps();
    float step = s.d / n;
    for (int i = 0; i < n; i++) {
      float top = s.low + (s.high - s.low) * (i + 1) / n;
      V a{s.x, top - .29f, s.z + i * step};
      box(a, {s.w, .29f, step + .002f}, s.mat, .96, 1.7);
      if (n > 1) {
        quad(a + Y * .294f, X * s.w, Z * .055, 6, 1.6, 1);
      }
    }
    for (int side : {0, 1}) {
      V a{s.x + side * s.w, s.low, s.z}, b{a.x, s.high, s.z + s.d};
      if (n == 1) {
        a = {s.x, s.low, s.z + side * s.d};
        b = a + X * s.w;
      }
      pipe(a - Y * .24f, b - Y * .24f, .083, 9);
      pipe(a - Y * .32f, b - Y * .32f, .026, 94, 1.52);
      if (n > 1) {
        for (int j = 0; j <= 4; j++) {
          V p = a + (b - a) * (j * .25f);
          pipe(p - Y * .14f, p + Y * .91f, .046, 4);
        }
        pipe(a + Y * .91f, b + Y * .91f, .058, 6);
      }
    }
  }
  if (g.level || cam.z > 13)
    return;
  quad({7, 0, -22}, X * 18, Z * 20, 131, 1.23, 2);
  quad({7, 8, -22}, X * 18, Z * 20, 7, .76, 3);
  for (float z : {-22.f, -2.f})
    box({7, 0, z - .04f}, {18, 8, .08}, 232, 1.1, 2.2);
  box({25, 0, -22}, {.22, 8, 20}, 232, 1.15, 2);
  for (float x : {9.1f, 20.9f, 23.15f}) {
    box({x - .17f, 0, -9.71f}, {.34, 3.2, .34}, 4);
    box({x - .24f, 0, -9.78f}, {.48, .42, .48}, 6);
  }
  for (float z : {-20.f, -16.f, -12.f, -8.f, -4.f}) {
    box({7, 7.27f, z}, {18, .73, .32}, 9, 1.08, 2);
    box({10, 7.16f, z}, {11, .11, .33}, 94, 1.75);
    pipe({7, 6.8f, z}, {25, 6.8f, z}, .13, 4);
    for (int j = 0; j < 3; j++) {
      V a{24.97f, 0, z - 1.6f + j * 1.25f};
      quad(a + Y * .43f, Z * 1.2, Y * 1.24, 231, 1.46);
      quad(a + Y * 1.75f, Z * 1.2, Y * .69, 233, 1.35);
    }
    quad({24.96f, 3.8f, z - 1.94f}, Z * 3.88, Y * 2.42, 13, 1.5);
  }
  for (float x : {15.9f, 18.6f}) {
    pipe({x, 0, -17}, {x, 6.72f, -17}, .18, 4);
    for (int j = 0; j < 8; j++) {
      V a{x, .3f + j * .69f, -17};
      pipe(a, a + Y * .082f, .27, 6);
    }
  }
  for (int i = 0; i < 26; i++) {
    V a{16, .105f, -15.8f + i * .49f};
    pipe(a, a + X * 2.55f, .092f, 4);
  }
  for (int j = 0; j < 3; j++) {
    V a{16.56f, .2f, -15.54f + fmod(clockTime * .73f + j * 4, 11.8f)};
    box(a, {1.32, .68, .95}, 24, 1.28f);
    quad(a + V{.11, .13, -.01}, X * .48, Y * .34, 105, 1.4f);
  }
  for (float z : {-19.f, -7.f}) {
    box({6.72f, 4, z - 2.2f}, {.57, .46, 4.4}, 6, 1.13f, 1.4);
    for (float side : {-2.11f, 2.11f})
      pipe({7, 0, z + side}, {7, 4, z + side}, .145, 4);
    box({6.63f, 3.82f, z - 1.74f}, {.72, .14, 3.48}, 94, 1.58f);
  }
}
