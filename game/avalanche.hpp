// Runouts in the glacier approach and the South Col. Only completion is
// persistent. Reloading during a release restores the warning interval.
struct Slab {
  V p;
  float speed, radius;
};
struct Avalanche {
  Slab debris[72]{};
  int zone = -1;
  float age = 0;
  bool hit = false;
  static unsigned flag(int k) { return 1u << (30 + k); }
  bool trigger() {
    if (zone >= 0 || riding() || sheltered(g.p) || room(g.p) >= 0)
      return false;
    for (int k = 0; k < 2; k++) {
      V gate = sites[k * 2] - Z * 51;
      if ((g.ascent.flags & flag(k)) || abs(g.p.x - gate.x) > 22 ||
          abs(g.p.z - gate.z) > 5)
        continue;
      zone = k;
      age = -2.35f;
      hit = false;
      for (int j = 0; j < 72; j++) {
        int lane = j % 18;
        V p = gate + X * ((lane - 8.5f) * 1.02f) +
              Z * (21 + (j / 18) * 1.7f + sin(lane * 2.f));
        p.y = terrainAt(p);
        debris[j] = {p, 6.5f + .32f * (j % 7), .72f + .11f * (j % 5)};
      }
      return true;
    }
    return false;
  }
  bool advance(float dt) {
    if (zone < 0)
      return false;
    age += dt;
    if (age < 0)
      return false;
    depositing=zone;
    depositProgress=blend((age-3.5f)/2.5f);
    if (age >= 6) {
      depositing=-1;
      g.ascent.flags |= flag(zone);
      zone = -1;
      return false;
    }
    bool impact = false;
    for (auto &s : debris) {
      V grad = gradient(s.p);
      float grade = clamp(grad.z, -1.f, 2.f);
      s.speed =
          clamp(s.speed + dt * (3.5f + 4 * grade - .033f * s.speed * s.speed),
                4.f, 17.f);
      s.p.z -= dt * s.speed;
      s.p.x -= dt * clamp(grad.x, -1.4f, 1.4f);
      s.p.y = terrainAt(s.p);
      if (!hit && (s.p - g.p).len() < s.radius + 1.1f && !sheltered(g.p) &&
          room(g.p) < 0)
        hit = impact = true;
    }
    return impact;
  }
} avalanche;
