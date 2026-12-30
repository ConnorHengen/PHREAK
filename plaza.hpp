// The concession and public address receiver share a steel plinth.
V kiosk() {
  if (!g.level)
    return {4.98f, 0, -14.7f};
  auto a = section(5);
  return route(5, (a.r - 1.13f) * (mission().path[1].x > 0 ? -1 : 1));
}
// The service handset has a private return line independent of the TV.
constexpr unsigned callLogged = 1u << 30;
struct Resident {
  const char *name, *first, *reply;
};
constexpr Resident tenants[] = {
    {"MRS VENN / RENT CONTROL", "MY FLAT WAS HERE BEFORE THE DOCK",
     "SHUTTER SWITCH IS ON YOUR LEFT"},
    {"NIX / TUNNEL BUSKER", "THE ECHO SINGS A VERSE AHEAD",
     "SEN HAS A RECORDING OF IT"},
    {"DR WU / DENTAL CLINIC", "FORTY FILES WERE DELETED",
     "VALE KEEPS THE ORIGINAL"},
    {"DOT / PIRATE RADIO", "WE HAVE NINE THOUSAND LISTENERS",
     "MAKE IT TEN THOUSAND"},
    {"ORTIZ / MASTER BREWER", "THE INTAKE IS STILL RUNNING",
     "DRAIN THE TANKS BEFORE SECOND SHIFT"},
    {"LIN / TRAM INSPECTOR", "THE LAST CAR NEVER CHECKED IN",
     "THE BRAKE HOUSE LOST POWER"},
    {"BASU / WEATHER STATION", "THEY DISABLED OUR INSTRUMENTS", "USE THE BACKUP BEACON"},
    {"REED / NIGHT NURSE", "ALL THE BEDS ARE STILL WARM",
     "THE WING WOKE UP AT ONCE"},
    {"OKAFOR / LINE ENGINEER", "THE TRANSMITTER IS DRAWING TOO MUCH",
     "GROUND IT BEFORE YOU LEAVE"},
    {"NELL / TANK CLEANER", "THEY TAP BACK THROUGH THE GLASS",
     "KEEP YOUR FIRE OFF THE TANKS"}};
bool handset() {
  V d = g.p - kiosk();
  return !g.transit && abs(d.x) < 1.55f && d.z < 0 && d.z > -1.8f &&
         abs(d.y) < 1 && d.x < -.72f;
}
bool shopping() {
  V d = g.p - kiosk();
  return !g.transit && d.x>=-.72f && d.z < 0 && d.len() < 2.15f;
}
bool medical() { return g.level == 2 || g.level == 7 || g.level == 9; }
struct BroadcastPanel {
  V origin;
  float width,height;
};
BroadcastPanel displayPanel(int slot){
  if(slot==1)return {consoleAt(2)+V{-1.9f,2,1.78f},3.8f,1.8f};
  return {kiosk()+V{-.75f,2.22f,.015f},1.5f,1.08f};
}
int channel(int slot=0) {
  if (slot ? g.roofDark : g.blackout)
    return 154+slot;
  if (g.level == 3 && g.transit >= 5)
    return 151;
  float t = fmod(clockTime, 9.f);
  return t < 6 ? 176 + int(clockTime * 6) % 8 : t < 7 ? 150 : 152;
}
void drawPanel(int slot){
  auto screen=displayPanel(slot);
  int material=channel(slot);
  id=600+slot;
  quad(screen.origin,X*screen.width,Y*screen.height,material,
       material==154 || material==155 ? .9f : 1.55f);
  id=0;
}
// A relay visible above the customs gate and again from the exposed spans.
void relayMast(V base) {
  for (float side : {-1.f, 1.f}) {
    V leg = base + X * side * 1.6f;
    pipe(leg, base + Y * 19, .16f, 4);
    for (int j = 0; j < 5; j++) {
      V a = leg + Y * (3 * j) - X * (side * j * .25f);
      pipe(a, a + Y * 3 - X * (side * (2.95f - .5f * j)), .07f, 4);
    }
  }
  pipe(base + Y * 14, base + Y * 24, .14f, 4);
  for (float y : {13.f, 17.f})
    pipe(base + Y * y, base + Y * (y + .45f), 1.32f, 4);
  box(base + V{-.22f, 24, -.22f}, {.44f, .48f, .44f}, 15,
      sin(clockTime * 4) > 0 ? 3.f : .45f);
}
void dockStreet() {
  for (V v : streetVents) {
    box(v + V{-.65f, .01f, -.4f}, {1.3f, .028f, .8f}, 9);
    for (int i = 0; i < 9; ++i)
      box(v + V{-.6f + i * .14f, .04f, -.4f}, {.05f, .025f, .8f}, 4);
  }
  relayMast({-4, 8, 14});
  // The depot sits under the inhabited ring. Set each upper wing back
  // behind the transit viaduct, leaving a slot for the broadcast mast.
  for (int side : {-1,1}) {
    float x=side<0?-21.f:2.f;
    int floors=side<0?4:6;
    for(int j=0;j<floors;j++){
      V a{x,8.f+3.25f*j,4.f+(j/2)*2.25f};
      box(a,{19,3.25,6},120,.87,4);
      box(a+V{0,0,-.65},{19,.24,1},4,1.1,3);
      for(int k=0;k<6;k++){
        V bay=a+V{.46f+k*3.04f,.63,-.04};
        quad(bay,X*2.58,Y*1.86,13,(k+j*3+side)%4==0?1.68f:.72f);
        pipe(bay+X*1.29,bay+X*1.29+Y*1.86,.045,9);
      }
      if(j%2==1){
        V deck=a+V{0,.21,-1.26};
        box(deck,{19,.16,1.3},196,1.1,4);
        pipe(deck+Y*1.1,deck+X*19+Y*1.1,.058,4);
        for(int i=0;i<=10;i++)pipe(deck+X*(i*1.9f),deck+X*(i*1.9f)+Y*1.1,.04,4);
      }
    }
  }
  // Elevated commuter line. Endpoints disappear behind the two facades.
  for (float y : {8.8f, 11.2f})
    box({-8, y, -2.6f}, {16, .2f, .6f}, 4, 1, 2);
  float train = fmod(clockTime, 19.f) * 5.f - 21;
  if (train < 8)
    for (int j = 0; j < 3; ++j) {
      V car{train + j * 4.3f, 9, -2.55f};
      box(car, {4.16f, 2.16f, 1.5f}, 120, 1, 2);
      for (int k = 0; k < 4; ++k)
        box(car + V{.18f + k, .82f, -.04f}, {.76f, .84f, .05f}, 12, 1.65f);
    }
}
void plazaWorld() {
  V a = kiosk() - X * .71f;
  // Recess the receiver and machine behind a shared curved kick plate.
  for (float x : {.015f, 1.405f}) {
    V post = a + X * x;
    pipe(post, post + Y * 3.34, .056, 4);
    pipe(post + Y * .12, post + Y * 2.08, .022, 224, 1.45);
  }
  for (int j = 0; j < 8; j++) {
    float r = j * pi / 8, b = (j + 1) * pi / 8;
    V c = a + V{.71, 3.35, .37};
    V p = c + X * (.81 * cos(r)) + Y * (.24 * sin(r)),
      q = c + X * (.81 * cos(b)) + Y * (.24 * sin(b));
    quad(p - Z * .55, q - p, Z * 1.14, 232, 1.06);
    pipe(p - Z * .55, q - Z * .55, .035, medical() ? 127 : 123);
  }
  fabrication::casework(a, {1.42f, 2.15f, .8f}, 4, 1.12, 1.45);
  quad(a + V{.04f, .08f, -.02f}, X * 1.34f, Y * 2,
       g.level == 4 ? 168
       : medical()  ? 169
                    : 136,
       g.sold ? .42f : 1.35f);
  box(a + V{.12f, .04f, -.04f}, {1.18f, .04f, .05f}, g.sold ? 4 : 15, 2);
  box(a + V{-.08f, 1.04f, -.09f}, {.21f, .51f, .11f}, 4);
  box(a + V{-.03f, 1.11f, -.15f}, {.1f, .33f, .09f}, 6);
  box(a + V{-.04f, 1.48f, -.11f}, {.13f, .035f, .04f},
      g.survey[g.level] & callLogged ? 4 : 15, 2);
  id = 0;
  fabrication::casework(a + V{-.12f, 2.15f, .04f}, {1.66f, 1.22f, .65f}, 4,
                        1.17, 1.1);
  drawPanel(0);
  if (!g.level) {
    dockStreet();
    quad({-3, 4, -1.6f}, X * 6, Y * 4, 140, 1.7);
    for (int side : {-1, 1}) {
      quad({side * 6.94f, 6, -22}, Z * 21, Y * 15, 144, 1.55, 5);
      for (int j = 0; j < 4; j++)
        quad({side * 6.9f, .2f, (-20.f + j * 4.5f) + (side > 0 ? 4 : 0)},
             Z * (-4 * side), Y * 3.7f, j%2?145:199,
             1.35);
    }
    quad({-5, 1.5, -16.02f}, X * 1.5, Y * 1.5, 24, 1.1);
    quad({-2, 0, -9.02f}, X * 1.5, Y * 1.5, 141, 1.4);
    return;
  }
  const int posters[] = {140, 162, 143, 151, 141, 194, 193, 147, 150, 143};
  auto &m = mission();
  // Distinct service details stay above the walking route.
  if(g.level==4){
    for(float z:{24.f,28.f,32.f,36.f}){
      V hub=route(z)+Y*4.5f;
      for(float s:{-1.f,1.f}){
        pipe(hub+X*(s*2),hub+X*(s*2)+Y*1.72f,.63f,6,1.5f);
        pipe(hub+X*(s*2),hub+X*(s*2)+Y*.13f,.72f,4,1.5f);
      }
      pipe(hub-X*2,hub+X*2,.12f,4);
    }
  }
  if(g.level==7 || g.level==2){
    for(float z:{10.f,13.f,16.f,19.f,22.f})
      basket(route(z,-section(z).r+1.65f)+Y*(section(z).h-.08f));
  }
  if (g.level == 5 || g.level == 6 || g.level == 3) {
    auto a = m.path[g.level == 3 ? 7 : 2];
    relayMast({a.x + 26, a.y - 3, a.z + 22});
  }
  for (int j = 0; j < 9; j++) {
    auto b = m.path[j], c = m.path[j + 1];
    for (int s : {-1, 1}) {
      if (g.level == 5 && (j == 3 || j == 4))
        continue;
      if ((j == room().span && s == room().side) ||
          (g.level >= 4 && j == 6 && s == spur().side))
        continue;
      V start{b.x + s * b.r, b.y, b.z}, end{c.x + s * c.r, c.y, c.z};
      if (!b.h) {
        if (s < 0) continue; // Open valley on the Everest side.
        if (auto f=ridge::entry(); f && f->z>=b.z && f->z<=c.z) continue;
        quad(start + X * (s * 9) - Y * 12, end - start, Y * 34, 144, 1.45, 6);
      } else if (s == (j % 2 ? 1 : -1)) {
        V span = end - start;
        float w = min(b.h * .60f - .55f, span.len() * .4f);
        quad(start + span * .5f - span.unit() * (w * .5f) - X * (s * .08f) +
                 Y * .55f,
             span.unit() * w, Y * w, j % 3 == 1 ? 145 : posters[g.level], 1.45);
      }
    }
  }
  if (g.level == 3) {
    V p = consoleAt(2) + Z * 1.8f;
    box(p - X * 2 - Y * .1f + Y * 2, {4, 2, .14f}, 4);
    drawPanel(1);
  }
}
