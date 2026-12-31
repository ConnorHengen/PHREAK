// Included inside divide. The prologue is opt-in for new saves only.
constexpr unsigned anchorage = 1u << 22, battery = 1u << 23, winch = 1u << 24,
                   radio = 1u << 25, motor = 1u << 26, aboard = 1u << 27,
                   returning = 1u << 28, arrived = 1u << 29;
V village() { return {2016, dem(2016, 300), 300}; }
V dock(bool high) {
  return high ? V{2016, dem(2016, 576), 528} : village() + Z * 44;
}
V cable(float t) {
  return dock(false) * (1 - t) + dock(true) * t - Y * (18 * t * (1 - t));
}
bool introduction() {
  return (g.ascent.flags & anchorage) && !(g.ascent.flags & arrived);
}
bool riding() { return (g.ascent.flags & aboard) != 0; }
V rescueFoot() { return village() + V{14, 0, -3.6f}; }
V rescueTop() { return village() + V{14, 4, -2.4f}; }
bool rescueDeck(V p) {
  V q = p - village();
  return q.y >= 3.72f && q.x >= 10 && q.x <= 21 && q.z >= -3 && q.z <= 9;
}
bool rescueLadder() {
  return min((g.p - rescueFoot()).len(), (g.p - rescueTop()).len()) < 1.1f;
}
struct Errand {
  unsigned flag;
  V offset;
  const char *label, *message;
};
constexpr Errand opening[] = {
    {battery,
     {-17, 0, 9},
     "CLINIC / FIND THE SPARE CELL",
     "CELL CHARGED / THE WINCH IS ON THE EAST GANTRY"},
    {winch,
     {18, 4, 6},
     "GANTRY / RELEASE THE WINCH",
     "BRAKE RELEASED / CHECK ON THE OPERATOR"},
    {radio,
     {11.5f, 4, 6},
     "REACH THE STRANDED OPERATOR",
     "SIX STILL UP THERE. TAKE MY RADIO. CALL THEM IN."},
    {motor,
     {-6, 0, 39},
     "DEPOT / START THE DRIVE",
     "DRIVE ONLINE / BOARD THE CARRIER"}};
const Errand *errand() {
  if (introduction())
    for (auto &e : opening)
      if (!(g.ascent.flags & e.flag))
        return &e;
  return nullptr;
}
V openingGoal() {
  auto e = errand();
  if (e && e->flag == winch && !rescueDeck(g.p))
    return rescueFoot();
  return e ? village() + e->offset : dock(riding());
}
bool nearDock() { return (g.p - dock(g.ascent.car[0] > .5f)).len() < 1.62f; }
bool openingUse() {
  auto e = errand();
  return e && (g.p - village() - e->offset).len() < 1.95f;
}
void board() {
  if (g.ascent.car[0] > .5f)
    g.ascent.flags |= returning;
  else
    g.ascent.flags &= ~returning;
  g.ascent.flags |= aboard;
  g.p = cable(g.ascent.car[0]);
  g.vy = 0;
}
bool advanceCar(float dt) {
  float &t = g.ascent.car[0];
  bool back = g.ascent.flags & returning;
  t = clamp(t + (back ? -1.f : 1.f) * dt / 23.f, 0.f, 1.f);
  g.p = cable(t);
  g.vy = 0;
  if (t != (back ? 0.f : 1.f))
    return false;
  g.ascent.flags &= ~(aboard | returning);
  g.ascent.flags |= arrived;
  g.p = g.p + Z * (back ? -2.2f : 2.2f);
  return true;
}
float anchorageHeight(float x, float z, float h) {
  if (z < 220 || z > 552 || abs(x - 2016) > 95)
    return h;
  float dx = abs(x - 2016);
  if (z <= 344) {
    float base = h + (village().y - h) * blend((72 - max(dx, abs(z - 300) - 16)) / 38);
    // Buttresses flank the camp. Fade before the cable crossing and DEM seam.
    float u=x-2016, v=z-300;
    auto spur = [&](float cx,float cz,float skew,float radius,float length,float rise){
      float across = abs(u-cx-skew*(v-cz))/radius;
      float along = abs(v-cz)/length;
      float edge = max(across,along*.74f+across*.45f);
      return rise*blend(1-edge)*(.84f+.16f*sin(.74f*u+.19f*v));
    };
    return base + (spur(-43, -7, .18f, 17, 34, 24) +
                   spur(46, 3, -.21f, 18, 27, 32) * blend((u - 30) / 8) +
                   spur(-29, 28, -.32f, 16, 12, 12)) *
                      blend((344 - z) / 10);
  }
  float t = clamp((z - 344) / 184, 0.f, 1.f);
  // Two interlocking rock spurs and the incised ice channel below the haul rope.
  // Only the landing aprons are level. Cross sections rejoin the survey on both banks.
  float u=x-2016;
  float cut=blend((z-348)/39)*blend((524-z)/52);
  float bend=9*sin((z-344)*.036f)-5*sin((z-348)*.084f);
  float side=u-bend;
  float shoulder=blend((abs(side)-5)/35);
  float rib=abs(sin(.14f*u+.067f*z+1.4f*sin(.04f*z)));
  float east=33*blend(1-abs(z-419+.58f*u)/42);
  float west=46*blend(1-abs(z-473-.71f*u)/53);
  float apron=blend((z-348)/176);
  float grade=dock(false).y+(dock(true).y-dock(false).y)*apron;
  float bed=grade+cut*(-49-13*cos(.066f*z)+shoulder*(34+(side>0?east:west))
                     +rib*(3+9*shoulder)+2*sin(.72f*u+.38f*z));
  // Keep the loading lip below the sloping cabin until the final docking point.
  if (z>452 && z<528 && dx<15) {
    float clearance=cable(t).y-5*blend((528-z)/12);
    bed-=max(0.f,bed-clearance)*blend((15-dx)/12);
  }
  float width=34-cut*(14+6*sin(.064f*z));
  float edge=blend((width+38-dx)/38);
  return h+(bed-h)*edge*blend((552-z)/18);
}

// East wing. Positions relative to the lower cable station's survey origin.
bool inLodge(V q) { return q.x >= 14 && q.x <= 29 && q.z >= 14 && q.z <= 34; }
struct Service {
  V at;
  const char *prompt, *response;
};
constexpr Service services[] = {
    {{24, 0, 19},
     "E / COLLECT RENTAL BOOTS",
     "RENTAL 03 / BOOTS ADDED TO GEAR"},
    {{26, 4, 29}, "E / WARM UP", "CORE TEMPERATURE RESTORED"},
    {{25, 4, 16},
     "E / MONITOR RESCUE BAND",
     "BASE TO HIGH CAMP / SIX SIGNALS. NO VOICE CONTACT."},
    {{19, 0, 32},
     "E / READ SERVICE LOG",
     "BRAKE SEIZED / SPARE CELL MOVED TO MEDICAL 01"}};
int serviceNear() {
  if (g.grip.mode || riding() || g.p.z > 336)
    return -1;
  V q = g.p - village();
  for (int i = 0; i < 4; ++i)
    if ((i || !(g.outfit.owned[3] & (1u << 2))) &&
        (q - services[i].at).len() < 1.8f)
      return i;
  return -1;
}
