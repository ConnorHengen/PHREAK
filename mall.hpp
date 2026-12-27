// High Street station, concourse at 14m, cinema mezzanine at 18m.
bool atrium(V p) {
  return g.level == 5 && p.z >= 71 && p.z < 115 && abs(p.x) < 14;
}
float mallFloor(V p) {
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
bool mallBlocked(V p) {
  float x = abs(p.x);
  if (x > 12.65f && p.z < 112 && (p.x > 0 || p.z < 95))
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
  return hypot(x - 3.55f, p.z - 83) < 1.98f ||
         (p.y < 17.5f && p.z > 90.6f && p.z < 92.15f && p.x > 2.7f &&
          p.x < 8.3f);
}
void fountain(V o) {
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
  for (int s : {-1, 1}) {
    for (int row = 0; row < 3; ++row) {
      float x = s * (3.f + row * 4);
      box({x - .42f, 22.65, 71}, {.84f, .25f, 43}, 4, 1.6, 2);
      quad({x - .28f, 22.63f, 71}, X * .56f, Z * 43, 175, 1.5, 3);
    }
    for (float z : {76.f, 104.f}) {
      float x = s * 10.8f;
      pipe({x, 20, z}, {x, 23, z}, .045f, 4);
      box({x - 1.5f, 17.8f, z}, {3, 2.5f, .19f}, 4);
      quad({x - 1.46f, 17.86f, z - .03f}, X * 2.92f, Y * 2.36f,
           160 + (int(z) + (s > 0 ? 2 : 0)) % 4, 1.65f);
    }
    // Side galleries look across the fountain court.
    box({s < 0 ? -13.f : 9.7f, 17.68f, 79}, {3.3f, .32f, 8}, 4, 1.5, 2);
    V edge{9.7f * s, 18, 79};
    pipe(edge + Y, edge + Y + Z * 8, .057f, 4);
    pipe(edge + Y, edge + Y + X * (3.3f * s), .057f, 4);
    for (int k = 0; k < 9; k++)
      pipe(edge + Z * k, edge + Z * k + Y, .035f, 4);
    fountain({3.55f * s, 14, 83});
    V start{7.f * s, 14, 78};
    for (int j = 0; j < 24; j++) {
      float t = (j + fmod(clockTime * 4, 1.f)) / 24;
      if (s < 0)
        t = 1 - t;
      V p = start + V{-1.17f, t * 4 - .21f, t * 9};
      box(p, {2.34f, .22f, .38f}, 4, 1.2);
      box(p + Y * .22f, {2.34f, .012f, .044f}, 6, 1.9);
    }
    for (int edge : {-1, 1}) {
      V a = start + X * (edge * 1.2f), rise{0, 4, 9};
      quad(a, rise, Y * .9f, 120, 1.65, 1);
      pipe(a + Y * .94f, a + Y * .94f + rise, .085f, 9);
    }
    for (int j = 0; j < 5; j++) {
      float z = 72 + j * 8;
      V p{13.10f * s, 14, s < 0 ? z : z + 7.7f}, w = Z * (-7.7f * s);
      if (s < 0 && j >= 3)
        continue;
      quad(p, w, Y * 4, (j % 2) ? 174 : 173, 1.32);
      quad(p + Y * 4, w, Y * 3, 160 + (j + (s > 0 ? 2 : 0)) % 4, 1.75);
      quad(p + Y * 7, w, Y * .7f, 175, 2);
      box({s < 0 ? -13.35f : 12.95f, 14, z}, {.4f, 8, .25f}, 4, 1.5, 1);
    }
  }
  box({-13.9, 17.68, 87}, {27.8, .32, 7}, 4, 1.35, 2);
  quad({-13.9, 17.68, 86.98}, X * 27.8f, Y * .32f, 175, 2, 2);
  for (auto range : {pair<float, float>{-9.7, -8.2}, {-5.8, 5.8}, {8.2, 9.7}}) {
    V a{range.first, 18, 87};
    pipe(a + Y, a + Y + X * (range.second - range.first), .06, 4);
    for (float x = range.first; x < range.second; x += 1.2f)
      pipe({x, 18, 87}, {x, 19, 87}, .03, 4);
  }
  box({-13.9, 18, 93.9}, {27.8, 5, .15}, 9, 1, 2);
  quad({-4, 18.66, 93.84}, X * 8, Y * 4, 184 + int(clockTime * 3) % 8, 1.42);
  for (int j = 0; j < 3; j++)
    quad({-13.3f + j * 3, 18.54, 93.81}, X * 2.72, Y * 3.72, 164 + j, 1.35);
  quad({5, 18.36, 93.8}, X * 7, Y * 4.3, 167, 1.6);
  for (int i = 0; i < 3; ++i) {
    V p{3.1f + i * 1.64f, 14, 91};
    box(p, {1.52, 2.35, .8}, 4);
    quad(p - Z * .025f, X * 1.52, Y * 2.33, i ? 167 + i : 136, 1.3);
  }
}
