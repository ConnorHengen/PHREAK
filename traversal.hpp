// Approach a service ladder at either landing. Keep both endpoints outside
// the collision margin until the player's boots clear the coping.
struct Ladder {
  V bottom, top;
};
Ladder serviceLadder(const Island &b) {
  V c = anchor(b);
  V foot = c - Z * (b.zhalf + .46f);
  foot.y = section(foot.z).y;
  return {foot, c + Y * b.height - Z * (b.zhalf - .4f)};
}
bool serviceFace(const Island &b) {
  return g.level && b.level == g.level && b.height >= 2.3f;
}
bool ladderNear(Ladder &out) {
  if (g.transit || heldCargo >= 0 || slideLeft || abs(g.vy) > .01f)
    return false;
  if (!g.level) {
    out = {dockRung, dockRung + Y * 3 + Z * .86f};
    return (g.p - out.bottom).len() < 1.f || (g.p - out.top).len() < 1.f;
  }
  for (auto &b : islands)
    if (serviceFace(b)) {
      auto l = serviceLadder(b);
      if ((g.p - l.bottom).len() > 1.02f && (g.p - l.top).len() > 1.02f)
        continue;
      if (!valid(l.bottom) || !valid(l.top) ||
          abs(ground(l.top) - l.top.y) > .1f)
        continue;
      out = l;
      return true;
    }
  return false;
}
void releaseGrip() {
  g.grip = {};
  g.vy = jumpBuffer = 0;
}
void mountLadder(Ladder l) {
  detachCover();
  crouch = false;
  bool down = g.p.y > l.top.y - .2f;
  g.grip = {1, l.bottom, l.top, Z};
  g.p = l.bottom;
  if (down)
    g.p.y = l.top.y - .17f;
  g.vy = jumpBuffer = g.angle = 0;
  g.look = down ? -.6f : .44f;
  targeting = {};
  sound(194, .12, .26);
}
void gripTick(float push, float dt, float side = 0) {
  auto &r = g.grip;
  g.angle = atan2(r.normal.x, r.normal.z);
  if (r.mode == 1) {
    float old = g.p.y;
    g.p.y += push * dt * 2.25f;
    if (int((old - r.base.y) * 3) != int((g.p.y - r.base.y) * 3))
      sound(172, .08, .15);
    if (g.p.y <= r.base.y && push < 0) {
      g.p = r.base;
      releaseGrip();
    } else if (g.p.y >= r.top.y || jumpBuffer) {
      if (g.p.y >= r.top.y - .38f)
        g.p = r.top;
      releaseGrip();
    }
  } else if (r.mode == 2) {
    if (abs(side) > .13f) {
      V shift = Y.cross(r.normal) * (side * dt * 1.42f);
      V hang = r.base + shift, top = r.top + shift;
      if (valid(hang) && valid(top) && abs(ground(top) - top.y) < .07f &&
          ground(hang) < hang.y + .05f) {
        g.p = r.base = hang;
        r.top = top;
      }
    }
    if (jumpBuffer) {
      jumpBuffer = 0;
      r.mode = 3;
    }
  } else {
    float t = min(1.f, r.progress += dt * 2.44f);
    auto ease = [](float u) {
      u = clamp(u, 0.f, 1.f);
      return u * u * (3 - 2 * u);
    };
    g.p = r.base + Y * ((r.top.y - r.base.y) * ease(t * 1.32f));
    V across = r.top - r.base;
    across.y = 0;
    g.p = g.p + across * ease((t - .52f) / .48f);
    if (t >= 1) {
      g.p = r.top;
      releaseGrip();
      footfall(outside(g.p), false);
    }
  }
}
void tryLedge(V d, float h) {
  if (g.grip.mode || g.vy > 0 || g.vy < -4 || h - g.p.y < 1.36f ||
      h - g.p.y > 1.81f || g.p.y - ground(g.p) < .45f || heldCargo >= 0 ||
      immersed(g.p) || !d.dot(d))
    return;
  V n = d.unit(), dest = g.p + n * .67f;
  dest.y = h;
  if (n.dot(Z.yaw(g.angle)) < .56f || !valid(dest) ||
      abs(ground(dest) - h) > .06f)
    return;
  V hold = g.p;
  hold.y = h - 1.65f;
  if (!valid(hold))
    return;
  detachCover();
  crouch = false;
  g.grip = {2, hold, dest, n};
  g.p = hold;
  g.vy = jumpBuffer = 0;
  targeting = {};
  sound(124, .1, .32);
}
