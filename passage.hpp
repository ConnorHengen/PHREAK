struct Trigger {
  V center, half;
  bool contains(V p) const {
    auto d = p - center;
    return abs(d.x) <= half.x && abs(d.y) <= half.y && abs(d.z) <= half.z;
  }
};
V threshold() { return g.level ? route(mission().path[9].z) : V{0, 7, 49}; }
bool aboard() { return (g.level && g.p.z < 0) || g.p.z > threshold().z; }
bool tension() {
  if (aboard() || inRoom(g.p))
    return false;
  if (!g.level)
    return Trigger{{0, 4, 22}, {7, 6, 19}}.contains(g.p);
  for (int i : {1, 2, 3}) {
    V center = route(mission().spawns[i]);
    if (Trigger{center, {11, 6, 9}}.contains(g.p))
      return true;
  }
  return false;
}
bool lockerNear() {
  return !g.secret && (g.p - local(room().depth, .245f, 0)).len() < 1.85f;
}
bool cacheNear() {
  return g.secret == 1 &&
         (g.p - local(room().depth + 2.8f, .25f)).len() < 1.45f;
}
bool passageValid(V p) {
  bool entry = p.z < .5f;
  V d = p - (entry ? V{0, 0, -6} : threshold());
  if (abs(d.x) > 1.48f || d.z < .35f || d.z > 5.65f) {
    if (abs(d.x) > 1.48f)
      return false;
    if (entry)
      return d.z > 5.65f && (g.transit != 3 || g.gap >= 2.15f);
    return d.z < .35f && g.transit == 1 && g.gap >= 2.15f;
  }
  return entry || g.transit == 1 || g.transit == 2;
}
float exitHeight() {
  return g.transit == 1 || g.transit == 2 ? max(0.f, g.gap) : 0;
}
float entryHeight() { return g.transit == 3 ? g.gap : 3.3f; }
V doorOffset(int slot) {
  switch (slot) {
  case 30:
    return Y * g.lift;
  case 40:
    return Y * g.shutter;
  case 70:
    return Y * exitHeight();
  case 71:
    return Y * entryHeight();
  case 72:
    return Y * g.panelHeight;
  case 73:
    return Y * g.returnDoor;
  default:
    return {};
  }
}
void chamber(V p, float rear, float front, float width, bool arrival) {
  for (int s : {-1, 1}) {
    V edge = p + X * (s * 1.9f);
    quad(edge, Z * 6, Y * 3.3f, 52, 1, 2);
    for (float z : {.14f, 2.f, 4.f, 5.86f}) {
      V rail = edge + Z * z - X * (s * .08f);
      pipe(rail, rail + Y * 3.25, .07, 4);
    }
    pipe(edge + Y * .95 - X * (s * .13), edge + Y * .95 - X * (s * .13) + Z * 6,
         .06, 6);
    box(edge - X * (s > 0 ? .29f : 0) + Y * 3.05, {.29, .15, 6}, 94, 1.8);
  }
  for (float y : {0.f, 3.3f})
    quad(p + V{-1.9f, y, 0}, X * 3.8, Z * 6, y ? 7 : 5, 1, 1.9);
  for (int i : {0, 1}) {
    V base = p + Z * (6 * i);
    float h = i ? front : rear;
    id = i == arrival ? 70 + i : 0;
    quad(base - X * 1.9 + Y * h, X * 3.8, Y * 3.3, 54, 1.2);
    quad(base - X * 1.9 + Y * h + Z * (i ? -.02f : .02f), X * 3.8, Y * .16, 6,
         1, .7);
    id = 0;
    if (i == arrival) {
      for (int s : {-1, 1})
        quad(base + X * (s * 1.9f), X * (s * (width - 1.9f)), Y * 5, 7, 1, 2);
      quad(base - X * 1.9 + Y * 3.3, X * 3.8, Y * 1.7, 4);
    }
  }
}
void passages() {
  if (g.level)
    chamber({0, 0, -6}, 0, entryHeight(), mission().path[0].r, true);
  if (g.level != 3)
    chamber(threshold(), exitHeight(), 0, g.level ? 3 : 7, false);
}
