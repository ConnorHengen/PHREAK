bool labHit(Hit h) {
  if (!tankCount() || h.target < 500 || h.target >= 520 + specimens)
    return false;
  int i = h.target % 10;
  if (i >= organismCount())
    return false;
  auto &s = g.brood.members[i];
  if (h.target < 510) {
    if (s.age || i >= cylinders)
      return true;
    s.age = .001;
    waterSound(5);
    V d = g.p - tankAt(i);
    d.y = 0;
    s.yaw = atan2(d.x, d.z);
    for (int k = 0; k < 9; k++) {
      V a = X.yaw(k * 2 * pi / 9);
      fixtureBurst(tankAt(i) + a * 1.12 + Y * (.74f + (k % 4) * .66f), a,
                   false);
    }
    soundAt(h.p, 1540, .55, .86, 2.4);
    soundAt(h.p, 88, 1.65, .94, 2);
    g.alarm = 4;
    announce("CONTAINMENT LOST");
  } else if (s.age && s.hp > 0) {
    bool eye = h.target >= 520;
    s.hp -= eye ? 999 : guns[g.weapon].damage;
    s.hit = 1;
    spray(h.p, (h.p - cam).unit(), 22, 2.3, true);
    soundAt(h.p, eye ? 380 : 150, .31, .63);
    if (s.hp <= 0) {
      if (targeting.selected == 4 + i)
        targeting.selected = -1;
      announce("SPECIMEN NEUTRALIZED");
    }
  }
  return true;
}
float ground(V);
bool valid(V);
void labTick(float dt) {
  if (!tankCount())
    return;
  for (int i = 0; i < organismCount(); i++) {
    auto &s = g.brood.members[i];
    if (!s.age)
      continue;
    s.age += dt;
    s.hit = max(0.f, s.hit - dt * 5);
    if (i < tankCount() && s.age < 1.1f) {
      float t = s.age;
      s.p = tankAt(i) + Z.yaw(s.yaw) * (1.91f * min(1.f, t / .82f)) +
            Y * (max(.36f, 1.68f + .9f * t - 4.9f * t * t) +
                 .16f * max(0.f, sin((t - .62f) * 9)));
      continue;
    }
    s.p.y = ground(s.p);
    if (s.hp <= 0)
      continue;
    V delta = g.p - s.p;
    delta.y = 0;
    if (delta.len() > 25)
      continue;
    s.bite = max(0.f, s.bite - dt);
    s.yaw = atan2(delta.x, delta.z);
    if (delta.len() < 1.23f && abs(g.p.y - s.p.y) < .95f) {
      if (!s.bite) {
        s.bite = 1.65;
        g.hp -= i % 2 ? 13 : 8;
        hurt = 1;
        pad.pulse(3);
        soundAt(s.p, 133, .33, .62, 1.8);
        if (g.hp <= 0) {
          session = false;
          menu(4);
          return;
        }
      }
      continue;
    }
    float speed = (i % 2 ? .72f : 1.06f) * (used() ? .61f : 1.f);
    for (float turn : {0.f, .55f, -.55f, 1.21f, -1.21f, 1.62f, -1.62f}) {
      V next = s.p + Z.yaw(s.yaw + turn) * (speed * dt);
      if (!valid(next))
        continue;
      float old = s.gait;
      s.gait += dt * speed * 8;
      if (int(old / pi) != int(s.gait / pi))
        soundAt(next, 225, .14, .72, .64);
      s.p = next;
      break;
    }
  }
}
