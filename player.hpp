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
  chasing = playing && thirdPerson;
  if (!chasing)
    return;
  V eye = cam, axis = Z.pitch(pitch).yaw(yaw);
  float focus = max(zoom, (g.sip || handTime || hacking || cut) ? .54f : 0.f);
  V boom = X.yaw(yaw) * ((.69f - .17f * focus) * shoulder) -
           axis * (3.12f - 1.48f * focus) + Y * (.55f - .31f * focus);
  float action = g.sip ? clamp(min(g.sip, 2.25f - g.sip) * 4, 0.f, 1.f)
                 : hacking
                     ? 1.f
                     : clamp(max({handTime, g.dropTime, cut}) * 4, 0.f, 1.f);
  if (action > 0) {
    V side = X.yaw(yaw) * shoulder;
    V check = eye + side * 1.25f;
    if (!valid(check) && valid(eye - side * 1.25f))
      side = side * -1;
    boom = boom * (1 - action) +
           (side * 1.82f - Z.yaw(yaw) * .84f + Y * .23f) * action;
  }
  if (g.ride) {
    float t = min(1.f, g.rideTime / (g.ride == 3 ? 2.10f : 2.75f));
    t = t * (.35f + .65f * t);
    boom = chutePath(g.ride - 1, max(0.f, t - .14f)) + Y * 1.57f -
           Z * max(0.f, 1.62f - t * 11.6f) - eye;
  }
  for (int i = 1; i <= 40; i++) {
    V q = eye + boom * (i / 40.f);
    if (!g.ride &&
        (!valid(q) || q.y < ground(q) + .19f || q.y > ground(q) + 4.05f))
      break;
    cam = q;
  }
  // Keep the avatar in frame at a wall by raising the shoulder pivot.
  if ((cam - eye).len() < .98f)
    cam = cam + Y * .81f;
  V focusPoint =
      targeting.selected >= 0 ? targeting.point() : eye + axis * 10.f;
  V aim = (focusPoint - cam).unit();
  if (action > 0)
    aim =
        (aim * (1 - action) +
         (g.p + Y * (crouch ? .61f : 1.24f) + Z.yaw(yaw) * .31f - cam).unit() *
             action)
            .unit();
  if (g.ride)
    aim = (g.p + Y * .68f + Z.yaw(yaw) * 1.4f - cam).unit();
  yaw = atan2(aim.x, aim.z);
  pitch = asin(clamp(aim.y, -.999f, .999f)) -
          .075f * (1 - focus) * (targeting.selected < 0);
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
