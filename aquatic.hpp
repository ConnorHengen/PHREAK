// Palm Springs: the former spectator pool opens north into a second hall.
#include "river.hpp"
bool bath(V p) {
  return g.level == 5 && p.x >= 14 && p.x <= 65 && p.z >= 71 && p.z < 95;
}
bool deepWater(V p) {
  return currentPool(p) ||
         (bath(p) && p.x > 20 && p.x < 38 && p.z > 82 && p.z < 92);
}
bool shallows(V p) {
  return g.level == 5 && p.x > 18.4f && p.x < 25.6f && p.z > 100.4f &&
         p.z < 109.6f;
}
bool immersed(V p) { return (deepWater(p) || shallows(p)) && p.y < 13.95f; }
float deckHeight(V p) {
  if (deepWater(p))
    return 12.78f + .055f * sin(clockTime * 3.2f);
  if (shallows(p))
    return 13.36f;
  if (p.z < 76 && p.x < 37)
    return 18;
  if (p.x < 19 && p.z < 84)
    return 14 + (84 - p.z) * .5f;
  return 14;
}
constexpr float columnZ[] = {72.f, 78.f, 84.f, 90.f, 94.f};
bool bathValid(V p) {
  if (min(abs(p.x - 15.f), abs(p.x - 40.f)) < .52f)
    for (float z : columnZ)
      if (hypot(min(abs(p.x - 15.f), abs(p.x - 40.f)), p.z - z) < .52f)
        return false;
  if (p.x < 14.45f || p.x > 64.55f || p.z < 71.45f)
    return false;
  if (abs(p.x - 41) < .36f && (p.z < 85.3f || p.z > 90.7f))
    return false;
  if (p.x > 41) {
    if (hypot(p.x - 53, abs(p.z - 83) - 2.54f) < 1 || radiusAt(p) < .37f)
      return false;
    if (hypot(abs(p.x - 53) - 10, abs(p.z - 83) - 10) < 1)
      return false;
    if (p.z < 74.14f &&
        ((p.x > 45.68f && p.x < 48.7f) || (p.x > 59.68f && p.x < 62.7f)))
      return false;
  }
  if (p.z > 94.55f && (p.x < 16 || p.x > 26))
    return false;
  if (p.x > 18.7f && p.x < 19.3f && p.z > 76 && p.z < 83.8f)
    return false;
  if (p.y > 17.6f && p.z > 75.68f && p.z < 76.4f && p.x >= 19)
    return false;
  return p.y + .22f >= deckHeight(p);
}
V chutePath(int lane, float t) {
  if (lane == 2)
    return {28 + .97f * sin(3 * pi * t), 18 - 4.36f * t * (2 - t), 76 + 14 * t};
  float x = lane ? 32 : 24;
  return {x + (lane ? 2.35f * sin(2 * pi * t) : 1.4f * sin(pi * t)),
          18 - 4.18f * t * t, 76 + 11 * t};
}
int startLane() {
  if (!bath(g.p) || g.p.y < 17.9f || g.p.z < 74 || g.p.z >= 76)
    return -1;
  for (int j = 0; j < 3; j++)
    if (abs(g.p.x - chutePath(j, 0).x) < 1.2f)
      return j;
  return -1;
}
void poolSurface(float x, float z, float w, float d) {
  quad({x, 12, z}, X * w, Z * d, 198, 1.1, 2);
  for (float i : {x, x + w})
    quad({i, 12, z}, Z * d, Y * 2, 198, 1, 2);
  for (float i : {z, z + d})
    quad({x, 12, i}, X * w, Y * 2, 198, 1, 2);
  quad({x, 13.93f, z}, X * w, Z * d, 153, 1, 2);
}
void aquaticHall() {
  if (g.level != 5 || cam.z < 53 || cam.z > 122)
    return;
  poolSurface(20, 82, 18, 10);
  kits::draw("natatorium", [] {
    auto floor = [](float x, float z, float w, float d) {
      quad({x, 14, z}, X * w, Z * d, 196, .88, 3);
    };
    for (int j = 0; j < 9; j++)
      for (float z : {81.76f, 92.24f})
        quad({20.f + 2 * j, 14.012f, z - .24f}, X * 2, Z * .48, 157, 1.48);
    for (int j = 0; j < 5; j++)
      for (float x : {19.76f, 38.24f})
        quad({x - .24f, 14.012f, 82.f + 2 * j}, Z * 2, X * .48, 157, 1.48);
    floor(14, 71, 27, 11);
    floor(14, 82, 6, 10);
    floor(38, 82, 3, 10);
    floor(14, 92, 27, 3);
    structure::lantern(27.5, 24, 71, 13.5, 24, 3.85, 6, 129);
    quad({14, 14, 71}, Z * 24, Y * 10, 198, .82, 3);
    quad({41, 14, 71}, Z * 14, Y * 10, 198, .82, 3);
    quad({41, 14, 91}, Z * 4, Y * 10, 198, .82, 3);
    quad({41, 18, 85}, Z * 6, Y * 6, 198, .82, 3);
    quad({40.96, 18.1, 91}, Z * -6, Y * 3, 204, 1.3);

    quad({14, 14, 71}, X * 27, Y * 10, 199, 1, 3);
    quad({14, 22, 95}, X * 27, Y * 2, 199, 1, 3);
    quad({32, 18.6, 71.06}, X * (-7), Y * 4.6, 204, 1.22);
    for (float z : columnZ) {
      pipe({14, 23.45f, z}, {41, 23.45f, z}, .16, 4);
      for (float x : {15.f, 40.f}) {
        pipe({x, 14, z}, {x, 23.45f, z}, .22, 203);
        pipe({x, 21, z}, {x + (x < 20 ? 3 : -3), 23.45f, z}, .12, 4);
      }
    }
    box({14, 14, 71}, {23, 4, 5}, 198, 1.16, 2);
    fabrication::span({14, 14, 84}, X * 5, {0, 4, -8}, 196);
    for (int j = 1; j < 24; j++)
      quad(V{14, 14.006f, 84} + V{0, 4, -8} * (j / 24.f), X * 5,
           V{0, 4, -8} * .005, 203, 1.22, 1);
    // Curved extraction cowls, recessed louvres and the perimeter air manifold.
    for (float z : {74.f, 80.f, 93.f}) {
      quad({40.98, 17.32f, z - 1.44f}, Z * 2.88, Y * .72, 158, 1.33);
      V hub{40.94f, 20, z};
      for (int k = 0; k < 16; k++) {
        V a = Y.pitch(k * pi / 8), b = Y.pitch((k + 1) * pi / 8);
        surface(hub + a * 1.42, hub + b * 1.42, hub + b * 1.19 - X * .48,
                hub + a * 1.19 - X * .48, 203);
        quad(hub + a * 1.19 - X * .48, (b - a) * 1.19, X * .46, 126, .66, 1);
      }
      for (int k = -5; k <= 5; k++) {
        float w = sqrt(1.4f - .04f * k * k);
        quad(hub + Y * (.20f * k) - Z * w - X * .12, Z * (2 * w),
             Y * .12 - X * .12, 232, .91, 1);
      }
    }
    pipe({40.4, 22, 71}, {40.4, 22, 95}, .24, 7);
  });
  // Ventilation rotors stay live behind the protective slats.
  for (float z : {74.f, 80.f, 93.f}) {
    V hub{40.89f, 20, z};
    for (int blade = 0; blade < 6; blade++) {
      float phase = clockTime * (z == 80 ? -1.64f : 2.25f) + blade * pi / 3;
      V a = Y.pitch(phase), b = Z.pitch(phase);
      surface(hub + a * .14, hub + a * 1.15 + b * .12, hub + a * .98 + b * .52,
              hub + b * .15, 232, 1.34);
    }
    pipe(hub, hub - X * .14, .23, 4);
  }
  conservatory();
  for (float x : {14.5f, 18.9f})
    pipe({x, 15, 84}, {x, 19, 76}, .064, 4);
  for (float x : {19.f, 27.f, 36.f}) {
    pipe({x, 18, 75.9f}, {x, 19.1f, 75.9f}, .056, 4);
  }
  for (auto r : {pair<float, float>{19, 23}, {25, 27}, {29, 31}, {33, 37}})
    pipe({r.first, 19.1f, 75.9f}, {r.second, 19.1f, 75.9f}, .065, 4);
  for (int lane : {0, 1, 2}) {
    for (int i = 0; i < 36; i++) {
      V a = chutePath(lane, i / 36.f), b = chutePath(lane, (i + 1) / 36.f);
      if (lane == 2 && i < 18) {
        for (int k = 0; k < 10; k++) {
          auto rim = [](int n) {
            return V{1.14f * cos(pi * n / 10), .84f + 1.24f * sin(pi * n / 10),
                     0};
          };
          quad(a + rim(k), rim(k + 1) - rim(k), b - a, i % 6 ? 203 : 94,
               i % 6 ? 1.22f : 1.9f);
        }
      }
      if (i % 10 == 4)
        pipe({a.x, 12, a.z}, a - Y * .04f, .115, 4);
      quad(a - X * .86f, X * 1.72f, b - a, 153, 1.12);
      if (!(i % 4))
        for (float side : {-1.f, 1.f})
          pipe(a + X * (side * .86f), a + Y * .85f + X * (side * 1.14f), .044,
               196);
      for (float s : {-1.f, 1.f}) {
        V p = a + X * (s * .86f);
        quad(p, b - a, Y * .84f + X * (s * .28f), lane ? 203 : 198, 1.34);
        quad(p + Y * .84f + X * (s * .28f), b - a, X * (s * .12f), 196, 1);
      }
    }
  }
  for (float x : {21.f, 25.f, 29.f, 33.f, 37.f}) {
    pipe({x, 19, 76}, {x, 22.4f, 76}, .052, 4);
  }
  for (int row = 0; row < 2; row++)
    for (int j = 0; j < 20; j++) {
      float x = 16 + j * 1.17f, y = 21 + .017f * (j - 10) * (j - 10),
            z = 79 + row * 10;
      tri({{x, y, z}, 0, 0}, {{x + 1.1f, y + .017f * (2 * j - 19), z}, 1, 0},
          {{x + .55f, y - .96f, z}, .5f, 1},
          j % 3 == 0   ? 203
          : j % 3 == 1 ? 215
                       : 196,
          1.55);
    }
  for (int j = 0; j < 4; j++) {
    V root{22.f + j * 4.5f, 14, 92.55f};
    pipe(root, root + Y * 2, .065, 4);
    for (int k = 0; k < 25; k++) {
      float t = (k + fmod(clockTime * 19, 1.f)) / 25;
      V p = root + Y * (2 + t - 3.12f * t * t) - Z * (t * 3);
      quad(p - X * .04f, X * .08f, Z * .16f - Y * (t * .22f), 153, 1.28);
    }
  }
}
