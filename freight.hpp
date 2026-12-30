// Chapter 01, west side of the relay mezzanine.
int heldCargo = -1;
bool cargoDirty = true;
void resetFreight() {
  heldCargo = -1;
  cargoDirty = true;
}
void syncCargo() {
  if (cargoDirty)
    freight::reset(g.freightRoom.cargo);
  cargoDirty = false;
}
V positionOf(freight::Vec p) { return {p.x, p.y, p.z}; }
void pushCargo(int i, V force, V point) {
  syncCargo();
  freight::impulse(i, {force.x, force.y, force.z}, {point.x, point.y, point.z});
}
bool freightAccess(V p) {
  if (p.z < 20.34f || p.z > 31.66f || p.y < 2.81f)
    return false;
  if (p.x > -7.34f)
    return (p.z > 21.35f && p.z < 23.65f) || (p.z > 28.55f && p.z < 30.65f);
  if (p.x < -18.66f)
    return g.freightRoom.door > 1.95f && p.x > -22.6f && p.z > 27.85f &&
           p.z < 30.65f;
  return abs(p.x + 14) > .87f || abs(p.z - 26) > .87f;
}
void freightHall() {
  auto &r = g.freightRoom;
  kits::draw("freight", [] {
    quad({-19, 3, 20}, X * 12, Z * 12, 5, 1, 2);
    quad({-19, 8, 20}, X * 12, Z * 12, 7, .48, 3);
    for (float z : {20.f, 32.f}) {
      quad({-19, 3, z}, X * 12, Y * 5, 52, .82, 3);
      for (float y : {6.4f, 6.84f})
        pipe({-19, y, z == 20 ? 20.3f : 31.7f},
             {-7, y, z == 20 ? 20.3f : 31.7f}, .18, 4);
    }
    for (int i = 0; i < 3; i++) {
      float x = -9.f - i * 4;
      box({x, 7.5, 20}, {.33, .5, 12}, 9);
      box({x, 7.4, 24}, {.34, .1, 4}, 94, 1.6);
      quad({x, 3.01, 20}, X * .15, Z * 12, 6, 1, .5);
    }
    box({-14.54, 3, 25.46}, {1.08, 5, 1.08}, 4, 1, 1.5);
    box({-14.56, 4, 25.44}, {1.12, .33, 1.12}, 6);
    quad({-13.43, 4.45, 25.5}, Z, Y, 104);
    quad({-19, 3, 20}, Z * 7.5, Y * 5, 7, 1, 2);
    quad({-19, 3, 31}, Z, Y * 5, 4, 1, 2);
    quad({-19, 5.8, 27.5}, Z * 3.5, Y * 2.2, 4);
  });
  if (kits::baking)
    return;
  quad({-19, 3 + r.door, 27.5}, Z * 3.5, Y * 2.8, 22);
  box({-18.94, 5.87, 27.5}, {.12, .18, 3.5}, r.flags ? 94 : 110, 2);
  box({-18.1, 3, 26.9}, {2.2, .05, 2.2}, 6);
  quad({-17.94, 3.055, 27.06}, X * 1.88, Z * 1.88, 14);
  for (float z : {27.f, 28.94f})
    quad({-17.95, 3.06, z}, X * 1.9, Z * .08, r.flags ? 94 : 110, 2);
  for (float y : {3.f, 5.81f})
    quad({-23, y, 27.5}, X * 4, Z * 3.5, 109, 1, 2);
  for (float z : {27.5f, 31.f})
    quad({-23, 3, z}, X * 4, Y * 2.81, 108, 1, 2);
  quad({-23, 3, 27.5}, Z * 3.5, Y * 2.81, 100, 1, 1.5);
  box({-22.95, 3, 28.5}, {.8, .9, 1.5}, 9);
  if (!(r.flags & 2))
    box({-22.86, 3.9, 28.9}, {.58, .42, .72}, 103, 1.45);
  for (int i = 0; i < freight::count; i++) {
    auto &t = r.cargo[i];
    auto q = t.q;
    V u{q[0], q[1], q[2]};
    auto axis = [&](V a) {
      return (a + u.cross(u.cross(a) + a * q[3]) * 2) * (2 * freight::radius);
    };
    V a = axis(X), b = axis(Y), c = axis(Z),
      p = positionOf(t.p) - (a + b + c) * .5;
    id = 400 + i;
    quad(p, a, b, 24);
    quad(p + c, a, b, 24);
    quad(p, b, c, 24, .87);
    quad(p + a, b, c, 24, .87);
    quad(p, a, c, 24);
    quad(p + b, a, c, 24, 1.25);
  }
  id = 0;
}

// Reconstruct visible surfaces only. Keep the light spill behind walls and
// the contact shadows beneath each moving load on the steel deck.
void freightLighting() {
  if (g.level || cam.x > -3 || cam.z < 18 || cam.z > 34)
    return;
  auto &r = g.freightRoom;
  for (int y = 0; y < H; y++) {
    V row = cameraAxis + upAxis * ((225 - y) / lens);
    for (int x = 0; x < W; x++) {
      int k = y * W + x;
      if (depth[k] <= 0)
        continue;
      V p = cam + (row + rightAxis * ((x - 400) / lens)) * (1 / depth[k]);
      if (p.x > -7 || p.z < 20 || p.z > 32)
        continue;
      float gain = .86f;
      if (p.y < 3.08f) {
        gain = 1.55f;
        for (auto &t : r.cargo) {
          V delta = positionOf(t.p) - p;
          gain *= min(1.f, .17f + delta.dot(delta) * 1.7f);
        }
      }
      V d = p - V{-18.6f, 5.6f, 29.25f};
      V pad = p - V{-17, 3.2, 28};
      float light =
          1 / (1 + .54f * d.dot(d)) + .82f / (1 + pad.dot(pad) * 1.5f);
      U c = shade(pixels[k], gain);
      pixels[k] = rgb((c >> 16 & 255) + light * (r.flags ? 9 : 152),
                      (c >> 8 & 255) + light * (r.flags ? 112 : 63),
                      (c & 255) + light * (r.flags ? 90 : 8));
    }
  }
}
