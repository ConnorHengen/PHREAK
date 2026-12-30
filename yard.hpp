// Loading dock. The same bounds drive rendering, guard sight and collision.
constexpr V dockCrates[] = {{-5, 0, -16}, {-3.5, 0, -16}, {-5, 1.5, -16},
                            {2, 0, -12},  {3.5, 0, -12},  {3.5, 1.5, -12},
                            {-2, 0, -9},  {4, 0, -6}};
constexpr V gateSwitch{-3, 0, -2}, feeder{4, 0, 18};
constexpr V dockCache{-4.24f, 3, -15.25f};
constexpr int cacheMask = 1 << 12;
bool blockedDock(V p) {
  if (p.z < -21.5)
    return true;
  if (abs(p.z + 1) < .4f && (abs(p.x) > 1.65f || g.shutter < 1.9f))
    return true;
  if (p.x < -3.75f && p.z > -7.3 && p.z < -1)
    return true;
  for (V o : dockCrates)
    if (p.y < o.y + 1.49f && p.x > o.x - .3f && p.x < o.x + 1.8f &&
        p.z > o.z - .3f && p.z < o.z + 1.8f)
      return true;
  return false;
}
void station(V p, int code, bool active) {
  id = code;
  box(p + V{-.46f, .5f, 0}, {.92f, 1.18f, .47f}, 4);
  quad(p + V{-.44f, .60f, -.015f}, X * .88f, Y * .94f,
       g.broken & (1 << (code - 41)) ? 21 : 18);
  box(p + V{-.35f, 1.55f, -.04f}, {.7f, .09f, .04f}, active ? 15 : 12, 2.4f);
  id = 0;
}
constexpr V dockRung{4.25f, 0, -12.46f};
void yard() {
  if (kits::baking || cam.z < 8) {
    structure::hoist();
    kits::draw("apron", [&] {
      quad({-7, 0, -22}, X * 14, Z * 21, 48, 1, 4);
      for (float x:{-7.f,3.f}) box({x,0,-22},{4,6,.45f},7);
      box({-3,4,-22},{6,2,.45},7);
      for (int side : {-1, 1}) {
        float x = side * 7;
        if (side < 0)
          quad({x, 0, -22}, Z * 21, Y * 9, 2, .92f, 3);
        else {
          for (auto span : {pair<float, float>{-22, 1}, {-17, 8}, {-5, 4}})
            box({6.98f, 0, span.first}, {.12f, 4, span.second}, 232, 1.1, 2);
          quad({x, 4, -22}, Z * 21, Y * 5, 2, .92f, 3);
        }
        quad({x * .998f, 4, -22}, Z * 21, Y * 2, 13, 1, 3);
        for (int j = 0; j < 5; j++) {
          float z = -21 + j * 4.5f;
          pipe({x * .96f, 0, z}, {x * .96f, 10, z}, .12f, 4);
          pipe({x * .96f, 6, z}, {x * .80f, 6, z}, .07f, 4);
          box({x * .80f - .3f, 5.8f, z - .17f}, {.6f, .18f, .34f}, 12, 2.6f);
        }
        for (int j = 0; j < 4; j++) {
          V foot{side * (4.f + j), 0, 3.f + j * 5};
          pipe(foot, foot + Y * (15 + j * 2), .8f, 2);
          pipe(foot + Y * (14 + j * 2), foot + Y * (14.6f + j * 2), .84f, 4);
        }
      }
    });
    if (!(g.loot & cacheMask)) {
      box(dockCache - V{.27f, 0, .19f}, {.54f, .31f, .38f}, 4, 1.3);
      box(dockCache - V{.28f, -.28f, .2f}, {.56f, .08f, .4f}, 6, 1.5);
      quad(dockCache + V{-.18f, .04f, -.195f}, X * .36f, Y * .22f, 207, 1.6);
    }
    kits::draw("gantry", [&] {
      V railBase = dockRung + Z * .31f;
      for (float side : {-1.f, 1.f}) {
        V a = railBase + X * (side * .39f);
        pipe(a, a + Y * 3.55f, .052f, 6, 1.4f);
        pipe(a + Y * 3.55f, a + Y * 3.55f + Z * .45f, .052f, 110, 1.45f);
        pipe(a + Y * 3.55f + Z * .45f, a + Y * 3 + Z * .45f, .05f, 6);
      }
      for (int i = 0; i < 9; ++i) {
        V a = railBase + Y * (.19f + i / 3.f);
        pipe(a - X * .39f, a + X * .39f, .043f, 4, 1.75f);
      }
      for (V o : dockCrates)
        box(o, {1.5, 1.5, 1.5}, 24);
      box({-7, 0, -7}, {3, 3.6, 6}, 1, 1, 3);
      quad({-6.95, .95, -7.02}, X * 2.88f, Y * 1.95f, 23, 1.5);
      quad({-3.98, .95, -6.95}, Z * 5.9f, Y * 1.95f, 23, 1.4, 2.9);
      for (int i = 0; i < 4; ++i) {
        V a{-3.97f, .28f, -6.91f + i * 1.43f};
        quad(a, Z * 1.36f, Y * 1.36f, 231, 1.26f);
        quad(a + Y * 1.42f, Z * 1.36f, Y * .71f, 233, 1.32f);
        quad(a + Y * 2.2f, Z * 1.36f, Y * .98f, 232, 1.18f);
      }
      box({-7, 3.55, -7.25}, {3.25, .21, 6.25}, 4);
      for (int j = 0; j < 3; j++)
        for (int i = 0; i < 16; i++) {
          auto cable = [&](float t) {
            return V{-7 + 14 * t, 8.f + j * .35f - 4 * t * (1 - t),
                     -4.f - j * 4};
          };
          pipe(cable(i / 16.f), cable((i + 1) / 16.f), .032, 9);
        }
    });
  }
  for (float x : {-7.f, 2.f})
    quad({x, 0, -1}, X * 5, Y * 8, 2, .85, 3);
  quad({-2, 4, -1}, X * 4, Y * 4, 2, 1, 3);
  for (float x : {-2.15f, 2.f})
    box({x, 0, -1.22}, {.15, 4.2, .28}, 4);
  box({-2.2, 4, -1.35}, {4.4, .25, .42}, 6, 1, 1);
  id = 40;
  quad({-2, g.shutter, -1.03f}, X * 4, Y * 4, 22);
  id = 0;
  station(gateSwitch, 41, g.open);
  station(feeder, 42, g.feed);
}
