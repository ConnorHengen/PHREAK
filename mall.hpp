#include "crossing.hpp"
// High Street station, concourse at 14m, cinema mezzanine at 18m.
bool atrium(V p) {
  return g.level == 5 && p.z >= 71 && p.z < 115 && abs(p.x) < 14;
}
float mallFloor(V p) {
  if (p.y > 17.5f && crossingLane(p))
    return 18;
  if (p.y > 17.5f && abs(p.x) >= 9.7f && p.z >= 79 && p.z < 87)
    return 18;
  if (p.z >= 78 && p.z < 87 && abs(abs(p.x) - 7) < 1.18f)
    return 14 + (p.z - 78) * 4 / 9;
  if (p.z >= 87 && p.z <= 94 && abs(p.x) < 13.6f && p.y > 17.5f)
    return 18;
  return 14;
}
float beltSpeed(V p) {
  if (!atrium(p) || abs(abs(p.x) - 7) >= 1.14f || p.z < 78 || p.z > 87.5f ||
      abs(p.y - mallFloor(p)) > .15f)
    return 0;
  return p.x > 0 ? 1.5f : -1.5f;
}
float fountainTop(V p) {
  float r = hypot(abs(p.x) - 3.55f, p.z - 83);
  if (r >= 1.98f || p.y > 17.5f)
    return -100;
  return r < .82f ? 15.62f : r < 1.1f ? 14.65f : 14.56f;
}
bool mallBlocked(V p) {
  float x = abs(p.x);
  if (p.y >= 17.78f && p.z >= 93.52f && p.z <= 95.2f &&
      (abs(p.x - 6) < 1.13f || abs(p.x + 3) < 1.13f))
    return false;
  if (ticketCounter(p) || p.y < terraceTop(p) - .01f)
    return true;
  if (p.y > 17.5f && p.x < -12.18f && abs(p.z - 81.65f) < .65f)
    return true;
  if (p.y > 17.5f && crossingLane(p) && x < 12.6f)
    return false;
  if (g.bridge >= 1 && p.y > 17.5f && x < 10 && abs(p.z - crossingZ) < 1.16f)
    return true;
  if (p.y > 17.5f && p.x < -9.55f && p.x > -11.4f && p.z >= 79 && p.z < 79.4f)
    return false;
  if (p.y < 17.5f && abs(p.z - 93) < .59f &&
      (abs(x - 8.6f) < .56f || abs(x - 2.5f) < .56f))
    return true;
  if (!(p.x > 0 && eastDoor(p.z)) && x > 12.65f && p.z < 112 &&
      (p.x > 0 || p.z < 95))
    return true;
  if (p.y > 17.5f && p.z >= 79 && p.z < 87 && x > 9.3f &&
      (x < 10 || p.z < 79.35f))
    return true;
  if (p.y > 17.5f && p.z >= 87 && p.z < 95 &&
      (p.z > 93.6f || (p.z < 87.32f && abs(x - 7) > 1.08f && x < 10)))
    return true;
  if (p.z >= 78 && p.z < 87 && abs(x - 7) < 1.48f &&
      (abs(x - 7) > 1.15f || mallFloor(p) > p.y + .22f))
    return true;
  return p.y < fountainTop(p) - .01f ||
         (p.y < 17.5f && p.z > 90.6f && p.z < 92.15f && p.x > 2.7f &&
          p.x < 8.3f);
}
void fountain(V o) {
  for (int j = 0; j < 24; j++) {
    V a = X.yaw(j * pi / 12) * 1.64f, b = X.yaw((j + 1) * pi / 12) * 1.64f;
    pipe(o + a + Y * .5f, o + b + Y * .5f, .074, 6);
    if (j % 3 == 0)
      pipe(o + a * .88f + Y * .53f, o + a * .88f + Y * .59f, .061, 94, 1.8);
  }
  pipe(o + Y * .57f, o + Y * .65f, .95f, 203, 1.45);
  falls(o + Y * .54f, .78f, .65f);
  pipe(o, o + Y * .48f, 1.64f, 4, 1.8f);
  pipe(o + Y * .48f, o + Y * .52f, 1.5f, 153, 1.35f);
  pipe(o + Y * .51f, o + Y * 1.5f, .23f, 4);
  pipe(o + Y * 1.5f, o + Y * 1.62f, .63f, 6);
  for (int i = 0; i < 8; i++) {
    V ray = X.yaw(pi * i / 4);
    for (int j = 0; j < 10; j++) {
      float t = (j + fmod(clockTime * 13 + i * .37f, 1.f)) * .1f;
      V p = o + ray * (.12f + 1.24f * t) + Y * (1.6f + 2.5f * t - 3.6f * t * t);
      quad(p - X * .038f, X * .076f, Y * .12f, 153, 1.45f);
    }
  }
}
void mall() {
  if (g.level != 5 || cam.z < 45 || cam.z > 132)
    return;
  kits::draw("promenade", structure::promenade);
  wing();
  highCrossing();
  boxOffice();
  kits::draw("clerestory", [] {
    // Clerestory, suspended brass lights and tile-faced piers.
    for (float z : {72.f, 80.f, 88.f, 96.f, 104.f, 112.f}) {
      // Keep the old light rails out of the upper ramp and eye line.
      if (z < 95)
        box({-14, 22.54f, z}, {28, .45f, .25f}, 196, 1, 2);
      else
        for (float side : {-1.f, 1.f})
          hall::girder({side * 14, 22.75, z}, {side * 9.6f, 22.75, z}, .15,
                       196);
      for (float side : {-1.f, 1.f}) {
        V top{side * 9.8f, 22.5f, z};
        pipe(top, top - Y * 1.25f, .034f, 4);
        pipe(top - Y * 1.25f, top - Y * 1.51f, .48f, 6, 1.78f);
        pipe(top - Y * 1.51f, top - Y * 1.56f, .43f, 94, 1.9f);
        pipe({12.8f * side, 19, z}, top, .135f, 4);
      }
    }
    for (float x : {-6.f, 0.f, 6.f})
      box({x, 22.7, 71}, {.16, .26, 23}, 196, 1, 2);
  });
  box({-12, 14, 73.3}, {.55, 1, 3.4}, 199, 1.15);
  box({-12.1, 15, 73.25}, {.75, .1, 3.5}, 196);
  for (int s : {-1, 1}) {
    kits::draw(s < 0 ? "west-gallery" : "east-gallery", [&] {
      // Side galleries look across the fountain court.
      fabrication::span({s < 0 ? -13.f : 9.7f, 18, 79}, X * 3.3, Z * 8, 196,
                        1.3);
      V edge{9.7f * s, 18, 79};
      pipe(edge + Y, edge + Y + Z * .65f, .057f, 4);
      pipe(edge + Y + Z * 2.65f, edge + Y + Z * 8, .057f, 4);
      pipe(edge + Y + X * (s < 0 ? -1.8f : 0.f), edge + Y + X * (3.3f * s),
           .057f, 4);
      for (int k : {0, 3, 4, 5, 6, 7, 8})
        pipe(edge + Z * k, edge + Z * k + Y, .035f, 4);
    });
    fountain({3.55f * s, 14, 83});
    V start{7.f * s, 14, 78};
    fabrication::span(start - X * 1.17, X * 2.34, V{0, 4, 9}, 5, 1.25);
    // Flush brass bands travel on the same incline as the character.
    for (int j = 0; j < 24; j++) {
      float t = (j + fmod(clockTime * 4, 1.f)) / 24;
      if (s < 0)
        t = 1 - t;
      V p = start - X * 1.17 + V{0, 4, 9} * t + Y * .008f;
      quad(p, X * 2.34, V{0, 4, 9} * min(.006f, 1.f - t), 6, 1.84, .53);
    }
    for (int edge : {-1, 1}) {
      V a = start + X * (edge * 1.2f), rise{0, 4, 9};
      quad(a, rise, Y * .9f, 120, 1.65, 1);
      pipe(a + Y * .94f, a + Y * .94f + rise, .085f, 9);
    }
    kits::draw(s < 0 ? "west-shops" : "east-shops", [&] {
      for (int j = 0; j < 3; j++) {
        float z = 72 + j * 8;
        V p{13.10f * s, 14, s < 0 ? z : z + 7.7f}, w = Z * (-7.7f * s);
        box({s < 0 ? -13.17f : 12.83f, 14, z}, {.34f, 7, .38f}, 196, 1, 1.7);
        box({s < 0 ? -13.2f : 11.7f, 17.72f, z}, {1.5f, .24f, 7.9f}, 203, 1.3,
            2);
        box({s < 0 ? -11.85f : 11.75f, 17.68f, z}, {.13f, .09f, 7.9f}, 94,
            1.45f);
        // Recessed displays around a paired centre entrance with a fluted
        // canopy.
        V inward = X * (-.30f * s), along = w.unit();
        for (float station : {.28f, 2.58f, 3.83f, 5.08f, 7.43f}) {
          V foot = p + along * station + inward;
          hall::girder(foot, foot + Y * 3.45, .045, 232);
          if (station == 2.58f || station == 5.08f)
            hall::girder(foot + Y * .88 + inward * .22,
                         foot + Y * 1.58 + inward * .22, .027, 6);
        }
        for (float a : {.28f, 5.08f}) {
          V c = p + along * a + inward;
          quad(c, along * 2.31, Y * .34, 159, 1.18);
          quad(c + Y * .34, along * 2.31, inward * (-1), 196, 1.2, .75);
        }
        for (int panel = 0; panel < 4; panel++)
          quad(p + inward * 2 + Y * 2.82 + w * (panel * .25f), w * .25, Y * .41,
               156, 1.26);
        for (int k = 0; k < 5; k++) {
          V c = p + Y * (3.23f + .09f * k) + inward * (1.f + .35f * k);
          hall::girder(c, c + w, .041, k == 0 ? 224 : 203, 1.25);
        }
        quad(p, w, Y * 4, 192 + (j + (s > 0 ? 2 : 0)) % 4, 1.16);
        if (s < 0 && j == 2) {
          quad(p + Y * 4, Z * .72f, Y * 3.8f, 199, 1.1, 2);
          quad(p + Y * 4 + Z * 3.92f, Z * 3.79f, Y * 3.8f, 199, 1.1, 2);
          quad(p + Y * 7.05f + Z * .72f, Z * 3.2f, Y * .92f, 167, 1.7);
          for (float z : {88.72f, 91.92f})
            pipe({-13, 18, z}, {-13, 21.1f, z}, .079, 6);
        } else
          quad(p + Y * 4, w, Y * 3.8f, 199, 1.12, 2.6);
        box({s < 0 ? -13.35f : 12.95f, 14, z}, {.4f, 8, .25f}, 4, 1.5, 1);
      }
    });
  }
  for (float x : {-8.6f, -2.5f, 2.5f, 8.6f}) {
    box({x - .22f, 14, 92.9f}, {.44f, 3.7f, .44f}, 196, 1.05f, 1);
    box({x - .34f, 14, 92.78f}, {.68f, .65f, .68f}, 203, 1.2f);
  }
  fabrication::span({-13.9, 18, 87}, X * 27.8, Z * 7, 196, 1.3);
  quad({-13.9, 17.68, 86.98}, X * 27.8f, Y * .32f, 203, 1.3, 2);
  for (auto range : {pair<float, float>{-9.7, -8.2}, {-5.8, 5.8}, {8.2, 9.7}}) {
    V a{range.first, 18, 87};
    pipe(a + Y, a + Y + X * (range.second - range.first), .06, 4);
    for (float x = range.first; x < range.second; x += 1.2f)
      pipe({x, 18, 87}, {x, 19, 87}, .03, 4);
  }
  box({-1.75, 18, 93.9}, {6.5, 5, .15}, 126, 1, 2);
  for (float door : {-3.f, 6.f}) {
    box({door < 0 ? -13.9f : 7.25f, 18, 93.9},
        {door < 0 ? 9.65f : 6.65f, 5, .15}, 126, 1, 2);
    box({door - 1.25f, 21.45, 93.9}, {2.5, 1.55, .15}, 133, 1, 2);
    hall::girder({door - 1.25f, 21.48, 93.8}, {door + 1.25f, 21.48, 93.8}, .063,
                 224, 2);
  }
  quad({-1.61, 18.96, 93.84}, X * 6.21, Y * 3.3,
       g.relayLive ? 176 + int(clockTime * 6) % 8
                   : 184 + int(clockTime * 3) % 8,
       1.42);
  quad({7.34, 18.36, 93.8}, X * 5.3, Y * 4.3, 167, 1.6);
  for (int i = 0; i < 3; ++i) {
    V p{3.1f + i * 1.64f, 14, 91};
    box(p, {1.52, 2.35, .8}, 4);
    quad(p - Z * .025f, X * 1.52, Y * 2.33, i ? 167 + i : 136, 1.3);
  }
}
