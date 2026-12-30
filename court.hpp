// High Street's east doors and service ring.
bool eastDoor(float z) {
  return (z > 96.4f && z < 99.6f) || (z > 110.4f && z < 113.6f);
}
bool eastFloor(V p) {
  if (p.z < 95.4f && p.x > 16 && p.x < 26)
    return true;
  if (p.z < 95.4f || p.z > 114.6f || p.x > 40.6f || p.y < 13.8f)
    return false;
  if (p.x < 14.4f)
    return eastDoor(p.z);
  if ((abs(p.x - 28) < .42f || abs(p.x - 35) < .42f) && p.z > 99.5f &&
      p.z < 110.5f)
    return false;
  if (abs(p.z - 105) < .45f && p.x > 27.8f && p.x < 35.2f)
    return false;
  for (float z : {101.6f, 108.4f})
    if (hypot(p.x - 31.6f, p.z - z) < 1.76f)
      return false;
  return true;
}
constexpr V trees[] = {{-4.3, 14, 77}, {4.3, 14, 77}, {-9.2, 14, 93},
                       {9.2, 14, 93},  {16, 14, 101}, {26.8, 14, 109}};
void palm(V p) {
  pipe(p, p + Y * .7f, .78, 203, 1.65);
  pipe(p + Y * .63f, p + Y * .77f, .84, 196, 1.2);
  pipe(p + Y * .77f, p + Y * .79f, .73, 9);
  V crown = p + V{.24f, 3.85f, 0};
  pipe(p + Y * .7f, crown, .145, 202, 1.5);
  for (int i = 0; i < 13; i++) {
    V axis = X.yaw(i * 2.4f), w = Z.yaw(i * 2.4f) * .88f;
    V tip = axis * (1.55f + .32f * (i % 3)) + Y * (.48f * (i % 4) - 1.14f);
    V last = crown;
    for (int k = 1; k <= 4; k++) {
      float f = k * .25f;
      V next = crown + tip * f + Y * (sin(f * pi) * .63f);
      Point a{last - w * .5f, 0, (k - 1) * .25f}, b{a.p + w, 1, a.v},
          c{next + w * .5f, 1, f}, d{next - w * .5f, 0, f};
      tri(a, b, c, 200, 1.48);
      tri(a, c, d, 200, 1.48);
      last = next;
    }
    quad(p + Y * .44f + axis * .55f - w * .45f, w, Y * .8f, 201, 1.25);
  }
}
void basket(V top) {
  V p = top - Y * 1.18f;
  pipe(p, top, .025, 4);
  pipe(p, p + Y * .26, .4, 203, 1.6);
  for (int k = 0; k < 3; k++) {
    V w = X.yaw(k * pi / 3) * 1.55f;
    quad(p - w * .5f - Y * 1.1f, w, Y * 1.48f, 201, 1.25);
  }
}
void wing() {
  for (V p : trees)
    palm(p);
  for (int i = -3; i <= 3; i++)
    basket({i * 2.83f, 17.88f, 86.83f});
  for (float z : {76.f, 84.f, 91.f})
    for (float s : {-1.f, 1.f})
      basket({s * 11.7f, 22.9f, z});
  kits::draw("east-ring", [] {
    for (int i = 0; i < 3; i++) {
      float x = i == 0   ? 14
                : i == 1 ? 28
                         : 35,
            w = i == 0   ? 14
                : i == 1 ? 7
                         : 6,
            h = i == 0 ? 8 : 5;
      int t = i == 0 ? 198 : i == 1 ? 199 : 206;
      if (i == 0) {
        for (float z : {95.f, 109.6f})
          quad({14, 14, z}, X * 14, Z * 5.4f, 198, 1, 2.4);
        quad({14, 14, 100.4f}, X * 4.4f, Z * 9.2f, 198, 1, 2.4);
        quad({25.6f, 14, 100.4f}, X * 2.4f, Z * 9.2f, 198, 1, 2.4);
        quad({14, 14, 95}, X * 2, Y * 8, 198, 1, 2);
        quad({26, 14, 95}, X * 2, Y * 8, 198, 1, 2);
        quad({16, 20, 95}, X * 10, Y * 2, 198, 1, 2);
        quad({18, 19, 95.1f}, X * 6, Y * 2.94f, 204, 1.25);
      } else
        quad({x, 14, 95}, X * w, Z * 20, t, 1.12, 2.4);
      quad({x, 14 + h, 95}, X * w, Z * 20, i == 0 ? 197 : t, .92, 3);
      for (float z : {95.f, 115.f})
        if (i || z > 95)
          quad({x, 14, z}, X * w, Y * h, t, 1.1, 2.5);
    }
    quad({41, 14, 95}, Z * 20, Y * 5, 206, 1.1, 2);
    for (float x : {14.f, 28.f, 35.f}) {
      float h = x == 14 ? 9 : x == 28 ? 8 : 5;
      for (auto r : {pair<float, float>{95, 1}, {100, 10}, {114, 1}})
        quad({x, 14, r.first}, Z * r.second, Y * h, x == 35 ? 206 : 199, 1.1,
             2);
      for (float z : {96.f, 110.f})
        quad({x, 17.2f, z}, Z * 4, Y * (h - 3.2f), 199, 1, 2);
    }
    quad({13.94f, 17.24f, 100}, Z * (-4), Y * 2.6, 204, 1.36);
    quad({27.94f, 17.24f, 100}, Z * (-4), Y * 2.3, 205, 1.33);
    // Deep door returns link the changing rooms, maintenance aisle and pumps.
    for (float x : {14.f, 28.f, 35.f})
      for (float z : {96.f, 110.f}) {
        for (float edge : {z, z + 4}) {
          V p{x, 14, edge};
          hall::girder(p, p + Y * 3.25, .135, 232);
          hall::girder(p + Y * .2, p + Y * 2.86, .078, 203, 1.42);
        }
        fabrication::span({x - .31f, 17.42f, z}, X * .62, Z * 4, 126);
        hall::girder({x - .27f, 17.09f, z + .4f}, {x - .27f, 17.09f, z + 3.6f},
                     .039, 224);
      }
  });
  poolSurface(18.4f, 100.4f, 7.2f, 9.2f);
  for (int j = 0; j < 3; j++) {
    V a{19.4f + j * 2.6f, 14, 105};
    pipe(a - Y, a + Y * 1.8f, .07, 4);
    pipe(a + Y * 1.8f, a + Y * 2, .8f, 203, 1.25);
    for (int k = 0; k < 20; k++) {
      V edge = a + Y * 1.8f + X.yaw(pi * k / 10) * .78f;
      quad(edge, rightAxis * .04f, Y * (-2.f), 153, 1.12);
    }
  }
  kits::draw("pump-room", [] {
    for (float z : {101.6f, 108.4f}) {
      V p{31.6, 14, z};
      pipe(p, p + Y * 4.7f, 1.4f, 7, 1.45);
      for (float h : {.2f, 2.f, 4.3f})
        pipe(p + Y * h, p + Y * (h + .14f), 1.46, 6, 1.54);
      pipe(p + Y * 4, p + Y * 4 - X * 3.6, .26, 4);
    }
    box({28, 14, 104.9}, {7, 5, .2}, 199, 1, 2);
    quad({37.1, 14.04, 95}, X * 2.2, Z * 20, 153, .47, 3);
    for (float z = 96; z < 115; z += 3) {
      for (float x : {35.3f, 40.7f})
        pipe({x, 14, z}, {x, 18.65f, z}, .18, 4);
      pipe({35, 18.65f, z}, {41, 18.65f, z}, .21, 4);
      box({37.7, 18.33, z}, {.95, .16, .19}, 12, 1.6);
    }
  });
  if (!g.ruptured) {
    pipe({-14, 20, 105}, {14, 20, 105}, .72f, 4);
    for (float x : {-10.f, -4.f, 4.f, 10.f})
      pipe({x, 20, 105}, {x, 23, 105}, .11, 4);
  } else {
    float fall = clamp(g.blast - .95f, 0.f, 1.f);
    for (float s : {-1.f, 1.f}) {
      pipe({14 * s, 19, 105}, {s * 1.3f, 14.8f + fall * 5, 105}, .72f, 4);
      for (int j = 0; j < 7; j++) {
        float h = 2.5f + .77f * sin(j * 4.f);
        V p{j * 2.f * s - (s < 0 ? 2.f : 0.f), 14 + fall * 6, 104};
        box(p, {2, h, 2}, j % 2 ? 120 : 199, 1, 1.6);
        pipe(p + Y * h, p + Y * (h + 1) + X * 1.7f, .13, 9);
      }
    }
    quad({-14, 16.1f + fall * 6, 105}, X * 28, Y * 7, 120, .55, 2);
    quad({-12, 15.1, 103.94}, X * 3, Y * 1.8, 205, 1.45);
    quad({9, 15.1, 103.94}, X * 3, Y * 1.8, 204, 1.45);
  }
}
