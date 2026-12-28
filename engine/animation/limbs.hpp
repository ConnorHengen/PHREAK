// Bind axes are +Y up for legs and +/-X along each arm.
Basis jointFrame(V joint, V bind, V x, V y, V z) {
  return {joint - x * bind.x - y * bind.y - z * bind.z, x, y, z};
}
V hinge(V root, V end, float a, float b, V pole) {
  V d = end - root, axis = d.unit();
  float len = max(.001f, d.len());
  float along = clamp((len * len + a * a - b * b) / (2 * len), -a, a);
  V bend = (pole - axis * axis.dot(pole)).unit();
  return root + axis * along + bend * sqrt(max(0.f, a * a - along * along));
}
V gaitAxis{0, 0, 1};
float gaitLength = .26f;
bool immersed(V);
extern int heldCargo;
void packageModel(V, int, float, float);
void legs(Basis *rig, const Guard &e, float angle, bool hero, bool still,
          float scale) {
  V f = Z.yaw(angle), r = X.yaw(angle);
  for (int side : {-1, 1}) {
    int i = side < 0 ? 10 : 18;
    V hip = rig[i].point(pivot[i]);
    float phase = e.phase + (side < 0 ? pi : 0);
    float lift = still ? 0 : max(0.f, cos(phase));
    float swing = still ? 0 : sin(phase) * (hero ? gaitLength : .245f);
    V foot = e.p + r * (side * (hero && crouch ? .19f : .116f)) +
             (hero ? gaitAxis : f) * swing;
    float floorY = ground(foot);
    foot.y = e.p.y + (.10f + .15f * lift) * scale +
             clamp(floorY - e.p.y, -.21f, .24f);
    if (hero && (abs(g.vy) > .1f || g.ride || immersed(g.p) || slideLeft)) {
      foot = e.p + r * (side * .14f) + Y * .14f;
      if (g.ride || slideLeft)
        foot = foot + f * (side > 0 ? .7f : .35f);
      else if (immersed(g.p))
        foot = foot - f * .52f + Y * (.24f + .16f * sin(clockTime * 7) * side);
      else
        foot = foot + f * (side * .27f) + Y * (side > 0 ? .3f : .09f);
    }
    if (hero && g.grip.mode)
      foot =
          e.p + r * (side * .18f) + f * .26f +
          Y * (.31f - (g.grip.mode == 1 ? .17f * side * sin(g.p.y * 9) : 0.f));
    V delta = foot - hip;
    if (delta.len() > .829f * scale)
      foot = hip + delta.unit() * (.829f * scale);
    V knee =
        hinge(hip, foot, .43f * scale, .40f * scale, f + r * (side * .32f));
    for (int j = 0; j < 2; j++) {
      V a = j ? knee : hip, y = (a - (j ? foot : knee)).unit(),
        z = r.cross(y).unit();
      rig[i + j] = jointFrame(a, pivot[i + j], y.cross(z), y * scale, z);
    }
    rig[i + 2] = rig[i + 3] = jointFrame(foot, pivot[i + 2], r, Y, f);
  }
}
void reach(Basis *rig, int side, V wrist, float angle) {
  int i = side < 0 ? 7 : 15;
  V shoulder = rig[i].point(pivot[i]), r = X.yaw(angle);
  V d = wrist - shoulder;
  if (d.len() > .526f)
    wrist = shoulder + d.unit() * .526f;
  V elbow = hinge(shoulder, wrist, .278f, .25f, r * (side * .55f) - Y);
  for (int j = 0; j < 2; j++) {
    V a = j ? elbow : shoulder, x = ((j ? wrist : elbow) - a).unit() * side;
    V z = x.cross(abs(x.y) > .96f ? r : Y).unit();
    rig[i + j] = jointFrame(a, pivot[i + j], x, z.cross(x), z);
  }
  rig[i + 2] = rig[i + 1];
}
