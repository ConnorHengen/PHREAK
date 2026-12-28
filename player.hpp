float obstacleTop(V);
bool thirdPerson = true, chasing = false, braced = false;
float shoulder = 1;
V rail;
bool lowWall(V p) {
  float h = obstacleTop(p) - g.p.y;
  return h >= .82f && h <= 1.51f;
}
void detachCover() {
  if (braced)
    crouch = false;
  braced = false;
}
bool takeCover() {
  if (abs(g.vy) > .01f || immersed(g.p) || g.ride || g.transit)
    return false;
  for (int j = 1; j <= 18; j++)
    for (V n : {X, X * -1, Z, Z * -1}) {
      if (n.dot(Z.yaw(g.angle)) < .45f)
        continue;
      V p = g.p + n * (j * .06f);
      if (!lowWall(p))
        continue;
      V edge = p - n * .065f;
      if (!valid(edge) || abs(ground(edge) - g.p.y) > .1f)
        continue;
      g.p = edge;
      rail = n;
      braced = crouch = true;
      return true;
    }
  return false;
}
bool hiddenFrom(V p) {
  return braced && crouch && (p - g.p).unit().dot(rail) > .28f;
}
void followPlayer() {
  chasing = false;
  if (!playing || !thirdPerson || zoom > .05f || handTime > 0 || cut ||
      hacking || g.sip || g.ride || immersed(g.p))
    return;
  V boom = X.yaw(yaw) * (.69f * shoulder) - Z.pitch(pitch).yaw(yaw) * 3.12f +
           Y * .55f;
  V eye = cam;
  for (int i = 1; i <= 40; i++) {
    V p = eye + boom * (i / 40.f);
    if (!valid(p) || p.y < ground(p) + .22f || p.y > ground(p) + 3.45f)
      break;
    cam = p;
  }
  if ((cam - eye).len() < 1.1f) {
    cam = eye;
    return;
  }
  chasing = true;
  pitch = clamp(pitch - .115f, -1.51f, 1.51f);
}
bool clearShot(V hit) {
  if (!chasing)
    return true;
  V muzzle = g.p + Y * (crouch ? .96f : 1.48f), d = hit - muzzle;
  int steps = min(300, int(d.len() * 9));
  for (int i = 1; i < steps; i++) {
    V p = muzzle + d * (float(i) / steps);
    if ((hit - p).len() > .42f && !valid(p))
      return false;
  }
  return true;
}
void finishTick(int i, float dt) {
  auto &f = g.finish[i];
  f.age += dt;
  if (f.age < f.duration)
    return;
  guard(g.guards[i], i, -1, 0, false, false, true);
  impulse(i, f.hit, f.ray, f.weapon);
  f = {};
}
