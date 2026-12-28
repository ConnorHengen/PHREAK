// Patrol routes are bounded by the same collision queries as the player.
float heading(V d) { return atan2(d.x, d.z); }
void faceToward(int i, float angle, float dt) {
  float &yaw = g.injury[i].facing;
  yaw += clamp(remainder(angle - yaw, 2 * pi), -dt * 4.4f, dt * 4.4f);
}
bool lineClear(V a, V b) {
  if (concealed(a + Y * 1.5f, b + Y * 1.5f))
    return false;
  V d = b - a;
  int steps = max(2, int(d.len() * 3));
  for (int k = 1; k < steps; k++) {
    V p = a + d * (float(k) / steps);
    if (!valid(p) && !(braced && !crouch && lowWall(p) && valid(p + Y * 1.56f)))
      return false;
  }
  return true;
}
void hear(V point, float radius) {
  if (!g.level)
    return;
  for (int i = 1; i < 4; i++) {
    auto &m = g.minds[i];
    if (g.guards[i].hp <= 0 || m.mode == Engaged ||
        (point - g.guards[i].p).len() > radius)
      continue;
    m.mode = Investigate;
    m.last = point;
    m.timer = 8;
  }
}
bool nearSpeaker() {
  return g.level && g.step && !g.transit && g.callTime <= 0 &&
         (workbench() - g.p).len() < 1.9f;
}
V speaker() { return route(mission().spawns[1], -plan().offsets[1] * .6f); }
void planPatrol(int i) {
  auto &e = g.guards[i];
  auto &m = g.minds[i];
  m.home = e.p;
  m.end = e.p;
  float best = 0;
  for (float angle : {.35f, -.35f, 1.25f, -1.25f, 2.85f, -2.85f}) {
    V v = Z.yaw(angle + (i % 2 ? pi : 0));
    for (int j = 1; j <= 24; j++) {
      V p = e.p + v * (j * .25f);
      p.y = ground(p);
      if (!valid(p) || (p - g.guards[0].p).len() < 2.1f)
        break;
      if (j > best) {
        m.end = p;
        best = j;
      }
    }
  }
  m.ready = true;
  g.injury[i].facing = heading(m.end - e.p);
}
bool advance(int i, V goal, float stride, float dt) {
  auto &e = g.guards[i];
  V d = goal - e.p;
  d.y = 0;
  if (d.len() < .28f)
    return false;
  for (float offset : {0.f, .54f, -.54f, 1.1f, -1.1f}) {
    V dir = d.unit().yaw(offset);
    V next = e.p + dir * (stride * dt);
    next.y = ground(next);
    if (!valid(next) || abs(next.y - e.p.y) > .12f)
      continue;
    faceToward(i, heading(dir), dt);
    e.p = next;
    int foot = int(e.phase / pi);
    e.phase += stride * dt * 4.4f;
    if (int(e.phase / pi) != foot)
      soundAt(e.p, role(i) == 1 ? 246 : 94, .13, .48, .72);
    return true;
  }
  return false;
}
bool aware(int i, float dt) {
  auto &e = g.guards[i];
  auto &m = g.minds[i];
  auto &inj = g.injury[i];
  if (!m.ready)
    planPatrol(i);
  V d = g.p - e.p;
  bool alarm = m.mode != Patrol;
  bool seen = abs(d.y) < 3.5f && d.len() < (alarm ? 22 : 14) &&
              (alarm || inj.flinch > 0 || d.len() < 3.2f ||
               Z.yaw(inj.facing).dot(d.unit()) > .15f) &&
              lineClear(e.p, g.p);
  if (seen) {
    if (m.mode != Engaged) {
      soundAt(e.p, role(i) == 1 ? 76 : 478, .34, .46);
      e.delay = max(e.delay, .58f);
    }
    m.mode = Engaged;
    m.last = g.p;
    m.timer = 6;
    faceToward(i, heading(d), dt);
    return abs(remainder(heading(d) - inj.facing, 2 * pi)) < .48f;
  }
  if (m.mode == Engaged)
    m.mode = Investigate;
  m.timer -= dt;
  float speed = inj.limp ? .42f : role(i) == 1 ? 1.38f : .95f;
  if (m.mode == Investigate) {
    if (m.timer <= 0 || !advance(i, m.last, speed * 1.35f, dt)) {
      m.mode = Search;
      m.timer = 2.8f;
      m.scan = inj.facing;
    }
  } else if (m.mode == Search) {
    faceToward(i, m.scan + sin(m.timer * 3) * 1.12f, dt);
    if (m.timer <= 0) {
      m.mode = Patrol;
      m.back = true;
    }
  } else if (m.timer <= 0) {
    if (!advance(i, m.back ? m.home : m.end, speed, dt)) {
      m.timer = 1.25f + i * .31f;
      m.back = !m.back;
      m.scan = inj.facing;
    }
  } else
    faceToward(i, m.scan + .52f * sin(m.timer * 2.5f), dt);
  return false;
}
