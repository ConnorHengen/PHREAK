// A circular current carries swimmers around the east conservatory.
constexpr V oasis{53, 14, 83};
float radiusAt(V p) { return hypot(p.x - oasis.x, p.z - oasis.z); }
bool currentPool(V p) {
  if (g.level != 5 || p.x < 42)
    return false;
  float r = radiusAt(p);
  return r > 4.25f && r < 8.75f;
}
V currentFlow(V p) {
  V d = p - oasis;
  d.y = 0;
  return V{-d.z, 0, d.x}.unit() * 1.66f + d.unit() * ((6.5f - d.len()) * .52f);
}
void palm(V);
void falls(V a, float radius, float height) {
  pipe(a, a + Y * height, .105, 4);
  V crown = a + Y * height;
  pipe(crown, crown + Y * .1f, radius, 6);
  for (int j = 0; j < 24; j++) {
    V dir = X.yaw(j * pi / 12), next = X.yaw((j + .91f) * pi / 12);
    V top = crown + dir * radius;
    V bottom = a + dir * (radius + .22f + .04f * sin(clockTime * 6 + j));
    quad(top, (next - dir) * radius, bottom - top, 153, 1.27, 1.2);
    V foam = bottom + Y * (.03f + .043f * abs(sin(j + clockTime * 5)));
    quad(foam, (next - dir) * radius, Y * .06f, 94, 1.12);
  }
}
void conservatory() {
  if (!kits::baking && cam.x < 21)
    return;
  kits::draw("conservatory", [] {
    quad({41, 24, 71}, X * 24, Z * 24, 197, .9, 10);
    for (float z : {71.f, 95.f})
      quad({41, 14, z}, X * 24, Y * 10, 198, 1.15, 3);
    quad({65, 14, 71}, Z * 24, Y * 10, 199, 1.14, 3);
    for (float z : {72.f, 77.f, 83.f, 89.f, 94.f}) {
      pipe({41, 23.6f, z}, {65, 23.6f, z}, .18, 4);
      pipe({64.7f, 14, z}, {64.7f, 23.6f, z}, .17, 4);
    }
    for (int j = 0; j < 64; j++) {
      V a = X.yaw(2 * pi * j / 64), b = X.yaw(2 * pi * (j + 1) / 64);
      auto ring = [&](float inner, float outer, float y, int tile, float gain) {
        auto point = [&](V d, float r) {
          if (r == 12)
            r /= max(abs(d.x), abs(d.z));
          V p = oasis + d * r + Y * y;
          return Point{p, p.x * .44f, p.z * .44f};
        };
        auto l = point(a, inner), r = point(b, inner), u = point(a, outer),
             v = point(b, outer);
        tri(l, r, u, tile, gain);
        tri(u, v, r, tile, gain);
      };
      ring(0, 4.25, 0, 196, .98);
      ring(8.75, 12, 0, 196, .98);
      ring(4.25, 8.75, -.07f, 153, 1.16);
      ring(4.25, 8.75, -2, 198, 1.14);
      for (float radius : {4.25f, 8.75f}) {
        V edge = oasis + a * radius;
        quad(edge, (b - a) * radius, Y * -2, 198, 1.12, 1.5);
        pipe(edge, edge + (b - a) * radius, .064, 6);
      }
    }
  });
  for (int j = 0; j < 64; j++) {
    V flow = X.yaw(j * 2.4f - clockTime * .26f);
    V p = oasis + flow * (4.75f + (j % 8) * .44f) - Y * .049f;
    quad(p, flow * .036f, flow.yaw(-pi * .5f) * .33f, 94, 1.2);
  }
  for (float x : {43.f, 63.f})
    for (float z : {73.f, 93.f})
      palm({x, 14, z});
  for (float s : {-1.f, 1.f})
    palm(oasis + Z * (s * 2.54f));
  falls(oasis, 1.2, 2.74);
  for (float x : {46.f, 60.f})
    for (int k = 0; k < 3; k++) {
      V p{x + k * .84f, 14, 72.24f};
      box(p, {.71, .36, 1.55}, 203, 1.3);
      quad(p + Y * .38, X * .71, Y * .51f + Z * .45, 196, 1.2);
    }
  quad({64.93, 18, 79}, Z * 8, Y * 4, 204, 1.34);
}
