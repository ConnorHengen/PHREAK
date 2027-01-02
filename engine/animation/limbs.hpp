namespace divide { float terrainAt(V); }
bool outside(V);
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
// Cyclic ankle tracks in stride space. Phase zero is mid swing.
// The support half moves backwards under the pelvis with the sole planted.
struct StepKey { float travel, clearance, toe; };
StepKey anklePose(float phase, float run, float low) {
  static constexpr StepKey walk[]={
    {0,.64f,-.31f},{.68f,.38f,-.06f},{1,.09f,.18f},{.55f,0,0},
    {0,0,0},{-.55f,0,0},{-1,.12f,-.25f},{-.78f,.57f,-.57f}};
  static constexpr StepKey sprint[]={
    {-.21f,1.28f,-.69f},{.64f,.81f,-.25f},{1,.33f,.10f},{.65f,0,0},
    {0,0,0},{-.72f,.04f,-.12f},{-1,.55f,-.65f},{-.94f,1.22f,-.92f}};
  static constexpr StepKey sneak[]={
    {0,.39f,-.18f},{.59f,.30f,-.05f},{1,.04f,.04f},{.48f,0,0},
    {0,0,0},{-.48f,0,0},{-1,.04f,-.08f},{-.62f,.29f,-.26f}};
  float u=phase*(4/pi);
  int i=int(floor(u));
  u-=floor(u);
  auto channel=[&](float StepKey::*field){
    auto sample=[&](const StepKey *track){
      auto at=[&](int k){return track[(i+k)&7].*field;};
      float a=at(-1),b=at(0),c=at(1),d=at(2);
      return b+.5f*u*(c-a+u*(2*a-5*b+4*c-d+u*(3*(b-c)+d-a)));
    };
    float w=sample(walk);
    float upright=w+run*(sample(sprint)-w);
    return upright+low*(sample(sneak)-upright);
  };
  return {channel(&StepKey::travel),max(0.f,channel(&StepKey::clearance)),
          channel(&StepKey::toe)};
}
void legs(Basis *rig, const Guard &e, float angle, bool hero, bool still,
          float scale) {
  V f = Z.yaw(angle), r = X.yaw(angle);
  for (int side : {-1, 1}) {
    int i = side < 0 ? 10 : 18;
    V hip = rig[i].point(pivot[i]);
    float phase = e.phase + (side < 0 ? pi : 0);
    float stride=hero?gaitLength:.245f;
    StepKey key=anklePose(phase,clamp((stride-.27f)/.16f,0.f,1.f),
                          hero?clamp((.27f-stride)/.09f,0.f,1.f):0.f);
    float weight=still?0.f:hero?alpine::gait:1.f;
    float lift=key.clearance*weight;
    V foot=e.p+r*(side*(hero && crouch?.19f:.116f))+
           (hero?gaitAxis:f)*(key.travel*stride*weight);
    float floorY = ground(foot);
    foot.y = e.p.y + (.10f + .15f * lift) * scale +
             clamp(floorY - e.p.y, -.21f, .24f);
    if(hero && divide::active() && lift>0 && outside(e.p) &&
       abs(e.p.y-divide::terrainAt(e.p))<.08f){
      float loose=clamp(1-powder::sink(foot.x,foot.z),0.f,1.f);
      foot.y+=lift*min(.19f,powder::depthAt(foot)*.42f)*loose;
    }
    V stance = foot;
    if (hero && (alpine::airborne || g.ride || alpine::swim || slideLeft)) {
      foot = e.p + r * (side * .14f) + Y * .14f;
      if (g.ride || slideLeft)
        foot = foot + f * (side > 0 ? .7f : .35f);
      else if (alpine::swim > alpine::airborne)
        foot =
            foot - f * .52f +
            Y * (.24f + .16f * sin(clockTime * alpine::motion.flutter) * side);
      else
        foot =
            foot + f * (side * .22f) +
            Y * ((side > 0 ? .24f : .06f) + clamp(g.vy * .017f, -.06f, .12f));
      if (!g.ride && !slideLeft)
        foot = stance + (foot - stance) * max(alpine::airborne, alpine::swim);
    }
    if (hero && alpine::climb) {
      V hold = e.p + r * (side * .18f) + f * .26f +
               Y * (.31f - ((g.grip.mode == 1 || g.grip.mode == 4)
                                ? .19f * side * sin(g.p.y * alpine::motion.rung)
                                : .08f * side * sin((g.p.x + g.p.z) * 9)));
      if (g.grip.mode == 1) {
        auto contact = alpine::ladderContact(side, false);
        hold = e.p + r * (side * .16f) + f * (.29f - contact.pull) +
               Y * contact.height;
      }
      foot = foot + (hold - foot) * alpine::climb;
    }
    if (hero && divide::active() && divide::slopePose > .05f) {
      V h = divide::hold(e.p + r * (side * .14f),
                         .28f - .19f * side * sin(g.p.y*alpine::motion.rung));
      V contact=(h-e.p).yaw(-angle);
      contact.z=clamp(contact.z,.16f,.36f);
      contact.y=clamp(contact.y,.12f,.51f);
      h=e.p+contact.yaw(angle);
      foot = foot + (h - foot) * divide::slopePose;
    }
    bool iceStep=hero && (g.grip.mode==4 || divide::anchored);
    if(iceStep){
      // The opposite boot comes up while the supporting leg extends.
      auto &stroke=divide::stroke;
      float lift=stroke.lift(-side), step=stroke.step(side);
      foot=e.p+r*(side*.166f+.075f*stroke.direction.x*step)
              +f*(.236f-.13f*lift)
              +Y*(.324f+.144f*step*stroke.direction.z+.084f*lift);
    }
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
    float pitch = key.toe*weight;
    if (hero) {
      float grade = ground(foot + f * .14f) - ground(foot - f * .07f);
      if (abs(grade) < .15f)
        pitch += atan2(grade, .21f) * (1 - min(lift, 1.f));

      pitch += (-.48f - pitch) * alpine::airborne;
      pitch += (-.94f - pitch) * alpine::swim;
      pitch += (-.13f - pitch) * alpine::climb;
      if(iceStep)pitch=-.12f-.42f*divide::stroke.lift(-side);
    }
    V toe = f * cos(pitch) + Y * sin(pitch);
    rig[i + 2] = rig[i + 3] = jointFrame(foot, pivot[i + 2], r, toe.cross(r), toe);
  }
}
void reach(Basis *rig, int side, V wrist, float angle) {
  int i = side < 0 ? 7 : 15;
  V shoulder = rig[i].point(pivot[i]), r = X.yaw(angle);
  V d = wrist - shoulder;
  if (d.len() > .526f)
    wrist = shoulder + d.unit() * .526f;
  V pole=r*(side*.38f)-Y;
  if(d.y<-.28f)pole=pole-Z.yaw(angle)*.95f;
  V elbow = hinge(shoulder, wrist, .278f, .25f, pole);
  for (int j = 0; j < 2; j++) {
    V a = j ? elbow : shoulder, x = ((j ? wrist : elbow) - a).unit() * side;
    V forward=Z.yaw(angle);
    V z=(forward-x*x.dot(forward)).unit();
    if(abs(x.dot(forward))>.94f)z=x.cross(Y).unit();
    rig[i + j] = jointFrame(a, pivot[i + j], x, z.cross(x), z);
  }
  rig[i + 2] = rig[i + 1];
}
