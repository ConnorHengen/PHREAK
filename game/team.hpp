// Included in divide after the campaign geometry and mission flags.
V teamHome(int i) {
  if (!i)
    return village() + opening[2].offset;
  if (i == 1)
    return target(3) + X * 1.4f;
  if (i < 5) {
    V p = point(i - 2, 6, i == 3 ? -12 : -6);
    p.y = floorAt(p);
    return p;
  }
  return camp((i - 5) / 2) + X * (i % 2 ? -1.3f : 1.3f) + Z;
}
V teamPosition(int i) {
  return teamHome(i) + (i == 0 ? X : Z) * crew::moves[i].offset;
}
bool assisted(int i) {
  unsigned flag = i == 0   ? radio
                  : i == 1 ? bit(3)
                  : i < 5  ? 1u << (i - 2)
                           : rescued((i - 5) / 2);
  return g.ascent.flags & flag;
}
int listener() {
  int best = -1;
  float score = 2.45f;
  for (int i = 0; i < 11; ++i) {
    V d = teamPosition(i) - g.p;
    if (abs(d.y) > .85f || d.len() > 2.35f ||
        (i >= 2 && i < 5 && room(g.p) != i - 2))
      continue;
    if (!divide::valid(g.p + d * .5f))
      continue;
    float alignment = d.unit().dot(Z.yaw(g.angle));
    if (alignment < .22f && d.len() > .7f)
      continue;
    float cost = d.len() - .8f * alignment;
    if (cost < score) {
      best = i;
      score = cost;
    }
  }
  return best;
}
void converse(int i, bool fresh = false) {
  auto &p = crew::cast[i];
  if (fresh)
    crew::visits[i] = 0;
  bool memory = assisted(i) && crew::visits[i]++ % 2;
  crew::speech.start(i, memory ? p.memory : assisted(i) ? p.after : p.before);
}
void teamTick(float dt) {
  for (int i = 0; i < 11; i++) {
    auto &m = crew::moves[i];
    V here = teamPosition(i), d = g.p - here;
    if (d.dot(d) > 35 * 35)
      continue;
    bool speaking = crew::speech.who == i;
    float homeYaw = i == 0 ? 2.9f : (i >= 5 && i % 2 ? 1 : -1) * pi * .5f;
    if (!m.ready) {
      m.ready = true;
      m.yaw = homeYaw;
    }
    m.panic = max(0.f, m.panic - dt);
    if ((flash > 0 && d.len() < 13) || g.fear > .65f)
      m.panic = 2.8f;
    bool close = speaking || d.len() < 3.2f;
    float aim =
        close ? atan2(d.x, d.z) : homeYaw + .28f * sin(clockTime * .75f + i);
    float phase = clockTime * (.56f + i * .027f) + i;
    float goal = m.panic > 0 ? -.35f
                 : i < 2 || (!assisted(i) && i >= 5)
                     ? 0.f
                     : .58f * clamp(2 * sin(phase), -1.f, 1.f);
    float step = clamp(goal - m.offset, -dt * .72f, dt * .72f);
    if (!close && abs(step) > .00001f) {
      V travel = (i ? Z : X) * step;
      V to = here + travel;
      if (divide::valid(to) && abs(floorAt(to) - to.y) < .10f) {
        m.offset += step;
        m.step += abs(step) * 7;
        aim = atan2(travel.x, travel.z);
      } else
        m.step = 0;
    } else
      m.step = 0;
    m.yaw += clamp(remainderf(aim - m.yaw, 2 * pi), -dt * 4, dt * 4);
  }
}
