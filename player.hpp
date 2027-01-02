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
// Obstructions shorten the boom immediately. Ease out once clearance returns.
float boomReach = 1;
float sightBlend(){
  bool ready=playing && (g.weapon==4 || g.weapon==5) && zoom>.83f &&
    !reloadTime && !drawTime && !handTime && !g.grip.mode && !g.ride &&
    !g.sip && !immersed(g.p) && !(divide::active() && (divide::axesOut || divide::slopePose>.05f));
  float t=ready?clamp((zoom-.3f)/.7f,0.f,1.f):0.f;
  return t*t*(3-2*t);
}
bool opticActive(){return sightBlend()>.8f;}
float sightLens(){
  float base=415+168*zoom;
  return base+sightBlend()*(415*(g.weapon==5?4:2)-base);
}
void followPlayer() {
  chasing = playing && thirdPerson;
  if (!chasing) {
    boomReach = 1;
    return;
  }
  V eye = cam, axis = Z.pitch(pitch).yaw(yaw);
  float focus = zoom;
  V boom = X.yaw(yaw) * ((.69f - .17f * focus) * shoulder) -
           axis * (3.12f - 1.48f * focus) + Y * (.55f - .31f * focus);
  if(divide::active()){
    auto &m=alpine::movement;
    boom=boom+(Y*.23f-X.yaw(yaw)*(.31f*shoulder))*m.grip;
    boom=boom-Y*m.camera-axis*(.18f*m.tuck());
  }
  if (g.ride) {
    float t = min(1.f, g.rideTime / (g.ride == 3 ? 2.10f : 2.75f));
    t = t * (.35f + .65f * t);
    boom = chutePath(g.ride - 1, max(0.f, t - .14f)) + Y * 1.57f -
           Z * max(0.f, 1.62f - t * 11.6f) - eye;
  }
  // Sweep the near plane as well as the lens on steep side slopes.
  V rim=X.yaw(yaw)*.115f;
  auto clearLens=[&](V q){
    if(!divide::cameraClear(q))return false;
    if(q.y>divide::terrainAt(q)+2.6f)return true;
    return q.y>max(divide::terrainAt(q-rim),divide::terrainAt(q+rim))+.15f;
  };
  float clear = 0;
  for (int i = 1; i <= 40; i++) {
    V q = eye + boom * (i / 40.f);
    if (!g.ride && (divide::active() ? !clearLens(q)
                                     : (!valid(q) || q.y < ground(q) + .19f)))
      break;
    clear = i / 40.f;
  }
  if(divide::active() && clear<1 && clear>0){
    float blocked=clear+.025f;
    for(int j=0;j<4;j++){
      float probe=(clear+blocked)*.5f;
      if(clearLens(eye+boom*probe))clear=probe;
      else blocked=probe;
    }
  }
  boomReach = g.ride ? 1.f : min(boomReach, clear);
  cam = eye + boom * boomReach;
  // Keep the avatar in frame at a wall by raising the shoulder pivot.
  float clearance = (cam - eye).len();
  V lift = Y * (.81f * clamp(1.f - clearance / 1.18f, 0.f, 1.f));
  if(!divide::active())cam=cam+lift;
  else if(lift.y>0){
    for(int j=0;j<8 && clearLens(cam+lift*.125f);++j)cam=cam+lift*.125f;
  }
  V focusPoint =
      targeting.selected >= 0 ? targeting.point() : eye + axis * 10.f;
  V aim = (focusPoint - cam).unit();
  if (g.ride)
    aim = (g.p + Y * .68f + Z.yaw(yaw) * 1.4f - cam).unit();
  yaw = atan2(aim.x, aim.z);
  pitch = asin(clamp(aim.y, -.999f, .999f)) -
          .075f * (1 - focus) * (targeting.selected < 0);
}
// Segment/triangle intersection, retaining material and surface normal so
// hitting real cover creates the same decal as a direct shot.
Hit traceShoulder(Hit goal) {
  if (!chasing)
    return goal;
  V start = g.p + Y * (crouch ? .96f : 1.48f);
  V d = goal.p - start;
  float length = d.len();
  if (length < .12f)
    return goal;
  float nearest = 1 - .025f / length;
  V middle = start + d * .5f;
  V half = {abs(d.x) * .5f + .001f, abs(d.y) * .5f + .001f,
            abs(d.z) * .5f + .001f};
  for (auto &f : shotFaces) {
    auto separate = [](float a, float b, float c, float m, float r) {
      return (a < m - r && b < m - r && c < m - r) ||
             (a > m + r && b > m + r && c > m + r);
    };
    if (separate(f.a.y, f.b.y, f.c.y, middle.y, half.y) ||
        separate(f.a.x, f.b.x, f.c.x, middle.x, half.x) ||
        separate(f.a.z, f.b.z, f.c.z, middle.z, half.z))
      continue;
    V e = f.b - f.a, h = f.c - f.a, q = d.cross(h);
    float det = e.dot(q);
    if (abs(det) < 1e-6f)
      continue;
    V s = start - f.a;
    float u = s.dot(q) / det;
    if (u < 0 || u > 1)
      continue;
    V r = s.cross(e);
    float v = d.dot(r) / det;
    if (v < 0 || u + v > 1)
      continue;
    float t = h.dot(r) / det;
    if (t <= .035f / length || t >= nearest)
      continue;
    nearest = t;
    V n = e.cross(h).unit();
    if (n.dot(d) > 0)
      n = n * (-1);
    goal = {f.object, f.material, start + d * t + n * .003f, n};
  }
  return goal;
}
bool clearShot(V hit) { return traceShoulder({-1, 0, hit, {}}).target == -1; }
void finishTick(int i, float dt) {
  auto &f = g.finish[i];
  f.age += dt;
  if (f.age < f.duration)
    return;
  guard(g.guards[i], i, -1, 0, false, false, true);
  impulse(i, f.hit, f.ray, f.weapon);
  f = {};
}
