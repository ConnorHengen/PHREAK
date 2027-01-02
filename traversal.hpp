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
  if (auto h = hall::plan(); h && hall::contains(g.p)) {
    out = {hall::point(*h, 8, 0, 3.93f), hall::point(*h, 8, hall::rise, 4.87f)};
    return (g.p - out.bottom).len() < 1 || (g.p - out.top).len() < 1;
  }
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
  g.vy = jumpBuffer = 0;
  if (!divide::active() || !thirdPerson) {
    g.angle = 0;
    g.look = down ? -.6f : .44f;
  }
  targeting = {};
  sound(194, .12, .26);
}
bool iceWall() {
  if (!g.cave.active || g.grip.mode)
    return false;
  int n = hollow::shelf(g.p.z) + 1;
  return n <= g.cave.phase && 14 * n - g.p.z < 1.22f && abs(g.vy) < .01f &&
         abs(g.p.x - 100) < 5;
}
void plantAxes() {
  if(khumbu::nearIce()){
    auto f=khumbu::face(g.p.z);V a=khumbu::anchor(g.p.z);
    mountLadder({a-X*.55,a+Y*f->rise+X*.92});
    g.grip.normal=X; g.grip.mode=4;g.angle=pi*.5f;
    return;
  }
  int n = hollow::shelf(g.p.z) + 1;
  mountLadder({{g.p.x, (n - 1) * hollow::rise, 14 * n - .41f},
               {g.p.x, n * hollow::rise, 14 * n + .73f}});
  g.grip.mode = 4;
}
float ladderCooldown = 0;
V ladderImpulse{};
bool catchRungs(Ladder l, V approach) {
  V q = g.p - l.bottom;
  if (q.y < .03f || g.p.y > l.top.y - .18f || abs(q.x) > .49f || q.z < -.5f ||
      q.z > .38f || approach.z < .25f || ladderCooldown > 0)
    return false;
  float h = g.p.y;
  mountLadder(l);
  g.p.y = h;
  return true;
}
void jumpGrab(V approach) {
  using namespace divide;
  if (catchRungs({rescueFoot(), rescueTop()}, approach))
    return;
  for (int i = 0; i < 3; i++)
    if (catchRungs({lower(i), upper(i)}, approach))
      return;
  if (finalReady() && cleared())
    catchRungs({ladderFoot(), roof()}, approach);
}
// Catch a near-vertical ice lip beyond the slope controller's walking range.
// Keep the current hand contact, never snap to a predefined route.
bool catchIceWall(V face) {
  if (!divide::active() || !(divide::axesOut || (g.opened & divide::picks)) || g.grip.mode || ladderCooldown ||
      immersed(g.p) || g.vy > 0 || g.vy < -10 || g.p.z > 350)
    return false;
  for (float d : {.36f, .49f, .62f, .75f}) {
    V rim = g.p + face * d;
    bool ice = false;
    rim.y = divide::cragFloor(rim, -1e6f, &ice);
    if (!ice || rim.y < g.p.y + 1.68f ||
        abs(divide::terrainAt(rim) - rim.y) > .05f || !valid(rim) ||
        abs(ground(rim) - rim.y) > .09f)
      continue;
    V base = g.p;
    base.y = ground(g.p);
    g.grip = {4, base, rim, face};
    detachCover();
    g.vy = jumpBuffer = 0;
    divide::glide = alpine::movement.air = {};
    targeting = {};
    return true;
  }
  return false;
}
void gripTick(float push, float dt, float side = 0) {
  auto &r = g.grip;
  if (!divide::active() || !thirdPerson)
    g.angle = atan2(r.normal.x, r.normal.z);
  if (r.mode == 4) {
    float prev = g.p.y;
    g.p.y = clamp(prev + push * dt * 1.27f, r.base.y, r.top.y - 1.45f);
    if(divide::active()){
      // Traverse sideways only while both the wall and landing continue.
      if(side!=0){
        V delta=Y.cross(r.normal)*(side*dt);
        V rim=r.top+delta;
        bool icy=false;
        float height=divide::cragFloor(rim,-1e6f,&icy);
        if(icy && abs(height-r.top.y)<.08f && valid(rim) && abs(ground(rim)-height)<.09f){
          g.p=g.p+delta;
          r.base=r.base+delta;
          r.top={rim.x,height,rim.z};
        }
      }
      if(jumpBuffer && g.p.y < r.top.y-1.46f){
        ladderImpulse=r.normal*(-3.f);
        ladderCooldown=.4f;
        releaseGrip();
        g.vy=3.f;
        return;
      }
    }else if (g.cave.active)
      g.p.x = clamp(g.p.x + side * dt, 95.2f, 104.8f);
    else if (range3d::active(g.p)) {
      float limit = g.p.x < 640 ? 105.f : 34.f;
      float mid = range3d::channel(g.p.x);
      float z = clamp(g.p.z - side * dt, mid - limit, mid + limit);
      float x = range3d::iceX(g.p.x, z);
      V a{x - .56f, 0, z}, b{x + .92f, 0, z};
      a.y = range3d::floorY(a);
      b.y = range3d::floorY(b);
      g.p = {a.x, g.p.y + a.y - r.base.y, z};
      r.base = a;
      r.top = b;
    } else if (g.p.x >= ridge::start) {
      float z =
          clamp(g.p.z - side * dt, ridge::axis() - 4.9f, ridge::axis() + 4.9f);
      g.p.z = r.base.z = r.top.z = z;
    } else if (auto f = khumbu::face(g.p.z)) {
      float z = clamp(g.p.z - side * dt, f->z - 2.45f, f->z + 2.45f);
      V a = khumbu::anchor(z);
      g.p.y += a.y - r.base.y;
      r.base = a - X * .55;
      r.top = a + Y * f->rise + X * .92;
      g.p.x = r.base.x;
      g.p.z = z;
    }
    if (int(prev * 3) != int(g.p.y * 3))
      sound(684, .14, .73);
    if (g.p.y >= r.top.y - 1.46f || (g.cave.active && jumpBuffer)) {
      if(g.cave.active)r.top.x = g.p.x;
      r.base = g.p;
      r.mode = 3;
      jumpBuffer = 0;
    } else if (push < 0 && g.p.y <= r.base.y)
      releaseGrip();
    return;
  }
  if (r.mode == 5) {
    float t = min(1.f, r.progress += dt * 2.8f);
    g.p = r.base + (r.top - r.base) * t + Y * (.32f * sin(pi * t));
    if (t >= 1) {
      r.base = g.p;
      r.top = g.p + r.normal * .67f + Y * 1.65f;
      r.mode = 2;
      r.progress = 0;
    }
    return;
  }
  if (r.mode == 1) {
    if (divide::active() && jumpBuffer && g.p.y < r.top.y - .38f) {
      ladderImpulse = X * (side * 3.f) - r.normal * 4.f;
      ladderCooldown = .38f;
      releaseGrip();
      g.vy = 5.6f;
      return;
    }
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
    if (jumpBuffer && abs(side) > .52f) {
      V dir = Y.cross(r.normal) * (side > 0 ? 1.f : -1.f);
      for (float reach : {2.1f, 1.55f, 1.f}) {
        V h = r.base + dir * reach, t = r.top + dir * reach;
        bool clear = valid(t) && abs(ground(t) - t.y) < .06f;
        for (int i = 1; clear && i <= 10; i++)
          clear = valid(r.base + dir * (i * .1f * reach));
        if (clear && ground(h) < h.y + .05f) {
          r.top = h;
          r.progress = 0;
          r.mode = 5;
          jumpBuffer = 0;
          sound(135, .18, .42);
          return;
        }
      }
    }
    if (abs(side) > .13f) {
      V shift = Y.cross(r.normal) * (side * dt * 1.42f);
      V hang = r.base + shift, top = r.top + shift;
      if (valid(hang) && valid(top) && abs(ground(top) - top.y) < .07f &&
          ground(hang) < hang.y + .05f) {
        g.p = r.base = hang;
        r.top = top;
      } else {
        V tangent = Y.cross(r.normal) * (side > 0 ? 1.f : -1.f);
        for (float dir : {-1.f, 1.f}) {
          V n = tangent * dir, corner = r.base +
                                        r.normal * (dir < 0 ? .58f : -.21f) +
                                        tangent * (dir < 0 ? .37f : -.35f);
          V landing = corner + n * .67f + Y * 1.65f;
          if (valid(corner) && valid(landing) &&
              ground(corner) < corner.y + .05f &&
              abs(ground(landing) - landing.y) < .06f) {
            r.normal = n;
            r.top = landing;
            r.base = g.p = corner;
            break;
          }
        }
      }
    }
    if (jumpBuffer) {
      jumpBuffer = 0;
      r.mode = 3;
      r.progress=0;
    }
  } else {
    float rate=divide::active() ? 1.f/(.31f+.21f*max(0.f,r.top.y-r.base.y)) : 2.44f;
    float t = min(1.f, r.progress += dt * rate);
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
      if (g.cave.active) {
        g.hp = min(100, g.hp + 18);
        saveGame();
      }
      footfall(outside(g.p), false);
    }
  }
}
void tryLedge(V d, float h,float reach=.67f) {
  if (!g.cave.active && !g.grip.mode && g.vy > 0 && h - g.p.y > .33f &&
      h - g.p.y < .95f && d.dot(d) > 0 && heldCargo < 0 && !immersed(g.p)) {
    V n = d.unit(), dest = g.p + n * (divide::active()?reach:.64f);
    dest.y = h;
    if (n.dot(Z.yaw(g.angle)) > .65f && valid(dest) &&
        abs(ground(dest) - h) < .05f) {
      detachCover();
      g.grip = {3, g.p, dest, n};
      g.vy = jumpBuffer = 0;
      targeting = {};
      return;
    }
  }
  if (g.grip.mode || g.vy > 0 || g.vy < (divide::active()?-9.2f:-4.f) || h - g.p.y < (divide::active()?.84f:1.36f) ||
      h - g.p.y > (divide::active()?1.86f:1.81f) || g.p.y - ground(g.p) < (divide::active()?.12f:.45f) || heldCargo >= 0 ||
      immersed(g.p) || !d.dot(d))
    return;
  V n = d.unit(), dest = g.p + n * reach;
  dest.y = h;
  if ((!divide::active() && n.dot(Z.yaw(g.angle)) < .56f) || !valid(dest) ||
      abs(ground(dest) - h) > .06f)
    return;
  V hold = g.p;
  hold.y = h - 1.65f;
  if (!valid(hold) || (divide::active() && ground(hold)>hold.y+.04f))
    return;
  detachCover();
  crouch = false;
  g.grip = {2, hold, dest, n};
  if(divide::active()){
    divide::swingTime=.72f;
    alpine::movement.air={};
  }
  g.p = hold;
  g.vy = jumpBuffer = 0;
  targeting = {};
  sound(124, .1, .32);
}
