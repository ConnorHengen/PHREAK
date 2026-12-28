// Only visible hostile pixels from the last world pass are eligible.
// Weapon models and the HUD have not yet written to the depth buffer.
struct Targeting {
  static constexpr int machines = 4 + specimens, extra = machines + 2,
                       count = extra + 4;
  int selected = -1;
  bool latched = false;
  float vertical = 0, lateral = 0;
  V point() const {
    V base = center(selected);
    if (selected >= 4)
      return base;
    V head = bones[selected][5].point({0, 1.665f, 0});
    if (role(selected) == 1)
      base.y = g.guards[selected].p.y + (rusher(selected) ? 1.01f : 1.22f);
    V p = vertical > 0 ? base + (head - base) * vertical
                       : base + Y * (vertical * .76f);
    return p + X.yaw(g.angle) * (lateral * (vertical > .85f ? .078f : .205f));
  }
  bool seen[count]{};
  bool hostile(int i) const {
    if (g.cave.active)
      return i == extra + 3 && !g.cave.cleared && g.cave.retreat <= 0 &&
             hollow::shelf(g.p.z) == g.cave.phase;
    if (i < 4)
      return role(i) != 2 && g.guards[i].hp > 0;
    if (i >= extra) {
      auto e = encounter(i - extra);
      return e && g.units[i - extra].damage < e->hp;
    }
    if (i >= machines)
      return (g.level >= 4 || jamming()) && sentryDamage(i - machines) < 60;
    auto &s = g.brood.members[i - 4];
    return i - 4 < organismCount() && s.age >= 1.1f && s.hp > 0;
  }
  V center(int i) const {
    if (g.cave.active)
      return g.cave.beast + Y * 1.61f;
    if (i >= extra) {
      auto e = encounter(i - extra);
      return e ? unitCenter(*e) : V{};
    }
    if (i >= machines)
      return g.level == 3 ? turbine(i - machines) : securityHub(i - machines);
    return i < 4 ? g.guards[i].p + Y * 1.24f
                 : g.brood.members[i - 4].p + Y * .38f;
  }
  void observe() {
    for (int i = 0; i < count; i++) {
      seen[i] = false;
      if (!hostile(i) || concealed(cam, center(i)))
        continue;
      V p = (center(i) - cam).yaw(-yaw).pitch(-pitch);
      if (p.z < .1f || p.len() > 28)
        continue;
      float sx = 400 + lens * p.x / p.z, sy = 225 - lens * p.y / p.z;
      if (sx < 0 || sx >= W || sy < 0 || sy >= H)
        continue;
      for (int y = -2; y <= 2; y++)
        for (int x = -1; x <= 1; x++) {
          int u = int(sx + x * .086f * lens / p.z),
              v = int(sy + y * .085f * lens / p.z);
          if (u >= 0 && u < W && v >= 0 && v < H) {
            int hit = ids[u + v * W] - 100;
            if (i >= extra ? hit == 700 + i - extra
                : i >= machines
                    ? hit == (g.level == 3 ? 640 : 140) + i - machines
                : i < 4 ? (hit >= 0 && hit / 32 == i)
                        : (hit == 410 + i - 4 || hit == 420 + i - 4))
              seen[i] = true;
          }
        }
    }
  }
  bool track(bool held, Pad::Stick stick, float dt) {
    if (!held || handTime > 0 || hacking || cut > 0) {
      selected = -1;
      vertical = lateral = 0;
      latched = false;
      return false;
    }
    V eye = g.p + Y * (crouch ? 1.02f : 1.57f);
    auto visible = [&](int i) {
      return seen[i] && hostile(i) && !concealed(eye, center(i));
    };
    auto direction = [&](int i) {
      return (center(i) - eye).unit().yaw(-g.angle).pitch(-g.look);
    };
    if (selected >= 0 && (!visible(selected) || direction(selected).z < .55f))
      selected = -1;
    float magnitude = hypot(stick.x, stick.y);
    if (magnitude < .32f)
      latched = false;
    if (selected < 0) {
      float best = cos(19.f * pi / 180);
      for (int i = 0; i < count; i++)
        if (visible(i)) {
          float score = direction(i).z;
          if (score > best) {
            best = score;
            selected = i;
          }
        }
      vertical = lateral = 0;
      latched = false;
    } else if (!latched && magnitude > .78f) {
      latched = true;
      int choice = selected;
      float best = 1e6f;
      V from = direction(selected);
      for (int i = 0; i < count; i++)
        if (i != selected && visible(i)) {
          V to = direction(i);
          if (to.z < .55f)
            continue;
          float x = to.x / to.z - from.x / from.z,
                y = from.y / from.z - to.y / to.z;
          float dist = hypot(x, y);
          if (dist < .001f)
            continue;
          float alignment = (stick.x * x + stick.y * y) / (magnitude * dist);
          float score = dist + 1.3f * (1 - alignment);
          if (alignment > .5f && score < best) {
            best = score;
            choice = i;
          }
        }
      if (choice != selected)
        vertical = lateral = 0;
      else {
        vertical = clamp(-stick.y / .22f, -1.f, 1.f);
        lateral = clamp(stick.x / .48f, -1.f, 1.f);
      }
      selected = choice;
    }
    if (selected < 0)
      return false;
    // Stick values have already passed the radial dead zone and response curve.
    if (!latched) {
      vertical = clamp(-stick.y / .22f, -1.f, 1.f);
      lateral = clamp(stick.x / .48f, -1.f, 1.f);
    }
    V d = point() - eye;
    float blend = 1 - exp(-19 * dt);
    g.angle += remainder(atan2(d.x, d.z) - g.angle, 2 * pi) * blend;
    g.look = clamp(g.look + (atan2(d.y, hypot(d.x, d.z)) - g.look) * blend,
                   -1.48f, 1.48f);
    return true;
  }
} targeting;
