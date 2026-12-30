// West mezzanine on High Street, two theatres off a shared lobby.
bool cinemaEntry(float z) { return z > 89 && z < 91.6f; }
bool inCinema(V p) {
  return g.level == 5 && p.y > 17.5f && p.x < -12.55f && p.z >= 72 && p.z < 94;
}
// Each bank descends toward its screen. Keep both centre aisles level.
float cinemaGrade(V p) {
  float d = abs(p.z - (p.z < 83 ? 77.5f : 88.5f));
  if (p.x >= -22.72f || p.x < -31.57f || d < .91f || d > 4.33f)
    return 0;
  return .17f * (5 - clamp(int((-22.72f - p.x) / 1.77f), 0, 4));
}
float venueTop(V p) {
  if (inCinema(p)) {
    if (p.x > -16.5f && p.z < 81.4f && p.z > 74.45f)
      return 19.12f;
    float side = abs(p.z - (p.z < 83 ? 77.5f : 88.5f));
    for (int row = 0; row < 5; ++row) {
      float dx = p.x + 23.6f + row * 1.77f;
      if (abs(dx) < .6f && side > .86f && side < 4.15f)
        return cinemaGrade(p) + (dx > -.06f ? 19.28f : 18.59f);
    }
  }
  if (g.level == 4 && p.x > -21.7f && p.x < -19.62f && p.z > 88.6f &&
      p.z < 100.4f) {
    for (float z : {90.f, 95.f, 99.f})
      if (p.z > z - .25f && p.z < z + 1.14f)
        return -7.19f;
    return -8.82f;
  }
  return -100;
}
bool cinemaWalk(V p) {
  if (p.x > -14.35f)
    return cinemaEntry(p.z);
  if (p.x < -36.58f || p.z < 72.36f || p.z > 93.64f)
    return false;
  float aisle = p.z < 83 ? 77.5f : 88.5f;
  if (abs(p.x + 21) < .43f)
    return abs(p.z - aisle) < .93f;
  if (p.x > -21) {
    if (p.y < 19.11f && p.x > -16.5f && p.z < 81.4f && p.z > 74.45f)
      return false;
    return hypot(p.x + 18, p.z - 83) > 1.1f;
  }
  if (abs(p.z - 83) < .32f || p.x < -36.2f)
    return false;
  // Side aisles and a continuous centre aisle.
  for (int row = 0; row < 5; row++)
    if (abs(p.x + 23.6f + row * 1.77f) < .6f && abs(p.z - aisle) > .86f &&
        abs(p.z - aisle) < 4.15f && p.y < venueTop(p) - .01f)
      return false;
  return true;
}
void westCinema() {
  if (g.level != 5 || cam.x > 6 || cam.z < 53 || cam.z > 110)
    return;
  kits::draw("foyer", [] {
    quad({-21, 18, 72}, X * 7, Z * 22, 196, .96, 2);
    quad({-21, 23, 72}, X * 7, Z * 22, 7, .7, 3);
    for (float z : {72.f, 94.f})
      quad({-37, 18, z}, X * 23, Y * 6, 199, .9, 3);
    for (float z : {74.f, 78.f, 82.f, 86.f, 90.f}) {
      box({-20.96, 22.65f, z}, {6.91, .23, .34}, 203);
      box({-20.6, 22.56f, z}, {6, .07, .11}, 94, 1.64);
    }
    palm({-18, 18, 83});
    box({-16.14, 18, 74.8}, {2.12, 1, 6.3}, 203, 1.4, 1.3);
    box({-16.19, 19, 74.76}, {2.17, .12, 6.4}, 196, 1.5);
    for (int j = 0; j < 3; j++) {
      V p{-16, 19.13f, 75.16f + 2 * j};
      box(p, {.43, .46, .64}, 9);
      quad(p - X * .012f, Z * .64, Y * .46, 18, 1.6);
      quad(p + V{1.87, .98, -.2}, Z * 1.85, Y * 1.24, 168 + j, 1.4);
    }
  });
  for (float z : {77.5f, 88.5f}) {
    for (int side : {-1, 1}) {
      float start = z + (side < 0 ? -5.5f : 1.25f);
      box({-21.1f, 18, start}, {.22, 5, 4.25}, 203, 1.14, 2);
      pipe({-20.88f, 18, z + side * 1.25f}, {-20.88f, 21, z + side * 1.25f},
           .093, 6);
    }
    box({-21.12f, 21, z - 1.25f}, {.25, 2, 2.5}, 9);
    for (int j = 0; j < (z < 83 ? 1 : 2); j++)
      box({-20.81f, 21.2f, z - .17f + j * .34f}, {.06, .64, .16}, 94, 2.1);
    if (cam.x > -14.3f || abs(cam.z - z) > 13)
      continue;
    quad({-36.71f, 18.85f, z - 4.3f}, Z * 8.6f, Y * 4.56f,
         z < 83 ? 184 + int(clockTime * 4) % 8 : 229, 1.43);
    kits::draw(z < 83 ? "screen-one" : "screen-two", [&] {
      structure::auditorium(z);
      quad({-37, 18, z - 5.5f}, X * 16, Z * 11, 128, .56, 2);
      quad({-37, 24, z - 5.5f}, X * 16, Z * 11, 9, .6, 2);
      quad({-37, 18, z - 5.5f}, Z * 11, Y * 6, 9, .72, 2);
      quad({-37, 18, 83}, X * 16, Y * 6, 128, .55, 2);
      box({-37, 18.65f, z - 4.59f}, {.26, 4.96, 9.18}, 4, .68);
      for (float s : {-1.f, 1.f}) {
        for (int i = 0; i < 5; i++) {
          float x = -23.6f - i * 1.77f;
          float lift = cinemaGrade({x, 18, z + s * 1.45f});
          box({x - .89f, 18, z + (s < 0 ? -4.33f : .91f)}, {1.77, lift, 3.42},
              128, .91, 1.25);
          box({x - .84f, 17.96f + lift, z + s * .91f - .03f}, {1.68, .04, .06},
              224, 1.2);
          for (int j = 0; j < 4; j++) {
            V seat{x, 18 + lift, z + s * (1.45f + j * .76f)};
            box(seat + V{-.31, 0, -.31}, {.62, .46, .62}, 39, .76);
            box(seat + V{-.36, .44, -.32}, {.66, .15, .64}, z < 83 ? 214 : 213,
                1.18);
            box(seat + V{.18, .44, -.32}, {.18, .84, .64}, z < 83 ? 214 : 213,
                1.1);
            pipe(seat + V{-.33, .7, .32}, seat + V{.25, .7, .32}, .046, 4);
          }
          box({x, 19.3f, z + s * 5.32f - .12f}, {.64, 1.7, .21}, 9);
          box({x, 21, z + s * 5.32f - .12f}, {.64, .06, .21}, 94, 1.4);
        }
      }
    });
  }
}
// Industrial west loop. Bottling and fermentation share the steam trunk.
bool brewHall(V p) {
  return g.level == 4 && p.z >= 85 && p.z <= 104 && p.x < -15.5f;
}
bool brewhouseDoor(float z) {
  return abs(z - 88) < 1.4f || abs(z - 101) < 1.4f;
}
bool brewWalk(V p) {
  if (p.x > -16.4f)
    return brewhouseDoor(p.z);
  if (p.x < -33.6f || p.z < 85.4f || p.z > 103.6f)
    return false;
  for (float x : {-30.f, -25.f})
    for (float z : {89.f, 94.5f, 100.f})
      if (hypot(p.x - x, p.z - z) < 2.14f)
        return false;
  return p.y >= venueTop(p) - .01f;
}
constexpr unsigned lineStopped = 1u << 27;
bool lineControl() {
  return g.level == 4 && (g.p - V{-19, -10, 89.36f}).len() < 1.32f;
}
void bottling() {
  if (g.level != 4 || cam.z < 63 || cam.z > 124)
    return;
  kits::draw("bottling", [] {
    structure::brewery();
    quad({-34, -10, 85}, X * 18, Z * 19, 203, 1.1, 2);
    quad({-34, -2, 85}, X * 18, Z * 19, 7, .72, 3);
    quad({-34, -10, 85}, Z * 19, Y * 8, 122, .9, 3);
    for (float z : {85.f, 104.f})
      quad({-34, -10, z}, X * 18, Y * 8, 122, 1.08, 3);
    for (float z : {89.f, 94.5f, 100.f}) {
      pipe({-34, -3, z}, {-16, -3, z}, .24, 6);
      for (float x : {-30.f, -25.f}) {
        V a{x, -10, z};
        for (float side : {-1.f, 1.f})
          pipe(a + X * side, a + X * side + Y * 1.52f, .14, 4);
        pipe(a + Y * 1.34f, a + Y * 5.48f, 1.69, 4, 1.34);
        for (float y : {1.32f, 2.f, 4.88f, 5.48f})
          pipe(a + Y * y, a + Y * (y + .13f), 1.73, 6, 1.25);
        for (int j = 0; j < 6; j++)
          pipe(a + Y * (5.56f + j * .14f), a + Y * (5.7f + j * .14f),
               1.66f * cos(j * .235f), 4);
        pipe(a + Y * 6.2f, a + Y * 7, .18, 6);
        pipe(a + Y * .55f, a + Y * 1.6f, .3, 7);
        pipe(a + Y * .6f, a + Y * .6f + X * 2, .11, 6);
        quad(a + V{1.73f, 2.45, -.92}, Z * 1.84, Y * 1.82, 141, 1.35);
      }
    }
    box({-21.3, -10, 89}, {1.32, 1, 11}, 7, 1.13, 2);
    for (float x : {-21.3f, -20.f})
      pipe({x, -8.86, 89}, {x, -8.86, 100}, .056, 4);
  });
  bool paused = g.survey[4] & lineStopped;
  for (int j = 0; j < 19; j++) {
    float z = 89.27f + fmod(j * .57f + (paused ? 0 : clockTime * .68f), 10.6f);
    for (float x : {-20.97f, -20.37f})
      packageModel({x, -8.98f, z}, 1, 0, 0);
  }
  for (float z : {90.f, 95.f, 99.f}) {
    box({-21.48, -8.38, z}, {1.73, 1.19, .89}, 4);
    pipe({-20.64f, -7.2f, z + .4f}, {-20.64f, -3, z + .4f}, .105, 6);
    box({-19.73, -7.68, z}, {.03, .084, .78}, paused ? 12 : 15, 2);
  }
  box({-20.04, -9.12, 89}, {.16, .79, .8}, 9);
  quad({-19.86, -9.07, 89.04}, Z * .72, Y * .67, paused ? 21 : 18, 1.65);
}
