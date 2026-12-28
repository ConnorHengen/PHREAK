// High Street. Freight terraces lead up from receiving to the west landing.
// These bounds drive the visible plinths, foot contact and mantle checks.
struct Terrace {
  float x, z, w, d, top;
};
constexpr Terrace terraces[] = {{-10.92f, 72.45f, 2.32f, 1.48f, 15.05f},
                                {-10.28f, 74.88f, 1.84f, 1.56f, 16.06f},
                                {-11.27f, 77.30f, 2.31f, 1.52f, 17.08f}};
float terraceTop(V p) {
  if (g.level == 5)
    for (auto t : terraces)
      if (p.x > t.x - .14f && p.x < t.x + t.w + .14f && p.z > t.z - .14f &&
          p.z < t.z + t.d + .14f)
        return t.top;
  return -100;
}
constexpr float crossingZ = 80.65f;
bool crossingLane(V p) { return g.bridge >= 1 && abs(p.z - crossingZ) < .8f; }
bool atWinch() {
  return g.level == 5 && !g.transit &&
         (g.p - V{-12.45, 18, 81.65}).len() < 1.45f;
}
bool atBooth() {
  return g.level == 5 && !g.transit && (g.p - V{-7.4, 18, 91.58}).len() < 1.6f;
}
bool ticketCounter(V p) {
  return p.y > 17.5f && p.x > -11.85f && p.x < -4.67f && p.z > 91.56f &&
         p.z < 94;
}
void highCrossing() {
  for (auto t : terraces) {
    V a{t.x, 14, t.z};
    float h = t.top - 14;
    box(a, {t.w, h - .14f, t.d}, 203, 1.22, 1.5);
    box(a + Y * (h - .14f), {t.w, .14f, t.d}, 196, 1.45);
    box(a + V{.07f, h - .125f, -.012f}, {t.w - .14f, .064f, .026f}, 6, 1.96);
    for (float x : {.11f, t.w - .11f}) {
      V foot = a + V{x, 0, -.04};
      pipe(foot, foot + Y * (h - .14f), .047, 4);
    }
    quad(a + V{.25f, h - .84f, -.02f}, X * (t.w - .5f), Y * .54f, 7, 1.35);
  }
  // Rack drives extend both trusses. The gates stay locked until they meet.
  for (float s : {-1.f, 1.f}) {
    float run = 9.7f * g.bridge;
    V a{s * 9.7f, 18, crossingZ};
    if (run > .001f) {
      box(a + V{s > 0 ? -run : 0, -.205, -1.05}, {run, .205, 2.1}, 196, .87,
          max(1.f, run * .5f));
      for (float z : {-1.f, 1.f}) {
        V rim = a + Z * z, end = rim - X * (run * s);
        pipe(rim + Y, end + Y, .053, 4);
        pipe(rim + Y * .54, end + Y * .54, .026, 4);
        pipe(rim - Y * .155, end - Y * .155, .052, 94, 1.55);
        for (float d = 0; d < run; d += 1.2f) {
          V post = rim - X * (d * s);
          pipe(post, post + Y, .034, 4);
        }
      }
    }
    if (g.bridge < 1) {
      V gate = a + Y * (1 - g.bridge) - Z;
      pipe(gate, gate + Z * 2, .072, 6);
    }
    for (float z : {-1.f, 1.f}) {
      V foot = a + Z * z;
      pipe(foot, foot + Y * 1.16f, .085, 4);
      pipe(foot + Y * 1.16f, foot + Y * 1.26f, .08, g.bridge >= 1 ? 15 : 12, 2);
    }
  }
  box({-12.96, 18, 81.25}, {.46, 1.48, .8}, 4);
  quad({-12.48, 18.73, 82}, Z * -.7, Y * .65, 18, 1.52);
  box({-12.49, 19.42, 81.31}, {.035, .065, .68}, g.bridge >= 1 ? 15 : 12, 2);
}
void boxOffice() {
  // Recessed sales windows, underlit canopy, ticket rolls and return monitor.
  box({-11.55, 18, 91.86}, {6.55, 1.02, 2}, 203, 1.25, 2);
  box({-11.63, 19.02, 91.78}, {6.71, .1, 2.1}, 196, 1.3, 2);
  box({-11.7, 20.51, 91.52}, {6.9, .45, 2.33}, 199, 1.15, 2);
  for (float x : {-11.5f, -9.36f, -7.22f, -5.08f})
    pipe({x, 19.1, 91.94}, {x, 20.51, 91.94}, .047, 4);
  for (int i = 0; i < 3; i++) {
    float x = -11.38f + i * 2.14f;
    box({x, 20.55, 91.49}, {1.9, .054, .04}, 94, 1.8);
    quad({x, 19.18, 93.78}, X * 1.89f, Y * 1.19f, 7, 1.22);
    box({x + .19f, 19.13, 92.29}, {.59, .43, .48}, 9);
    quad({x + .23f, 19.19, 92.28}, X * .51f, Y * .31f,
         g.relayLive ? 176 + int(clockTime * 6) % 8 : 18, 1.65);
    pipe({x + 1.13f, 19.26, 92.17}, {x + 1.43f, 19.26, 92.17}, .14, 196);
  }
  box({-7.82, 19.12, 91.81}, {.84, .68, .36}, 4);
  quad({-7.77, 19.18, 91.79}, X * .74f, Y * .55f, 18, 1.5);
  box({-7.77, 19.81, 91.82}, {.74, .05, .1}, g.relayLive ? 15 : 12, 2);
}
