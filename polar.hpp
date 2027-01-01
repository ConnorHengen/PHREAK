// Survey cross sections: z, centreline, elevation, half width, roof height (0
// outside).
struct Section {
  float z, x, y, r, h;
};
struct Pillar {
  float x, z, r, h;
};
struct Mission {
  const char *name;
  const char *task[3];
  const char *message;
  Section path[10];
  Pillar props[5];
  float spawns[4];
  int roles[4];
};
constexpr Mission missions[] = {
    {"02 / PLAZA UNDERPASS",
     {"FIND DR SEN AT THE ICE WINCH", "HACK THE BORE ELEVATOR",
      "ENTER QUARANTINE"},
     "SEN  /  THEY COPY OUR VOICES",
     {{0, 0, 0, 3, 0},
      {9, -2, 0, 6, 0},
      {17, -7, -2, 4, 0},
      {26, -4, -4, 7, 5},
      {36, 4, -4, 5, 4},
      {44, 9, -5, 3, 4},
      {54, 6, -8, 6, 6},
      {68, -4, -8, 9, 7},
      {75, -6, -8, 5, 4},
      {82, -5, -8, 3, 4}},
     {{-5, 11, 1, 3},
      {0, 27, 1.6, 4},
      {3, 33, 1.1, 3},
      {6, 56, 2, 5},
      {-10, 66, 1.4, 6}},
     {30, 19, 48, 73},
     {2, 1, 1, 0}},
    {"03 / LIVE CULTURE",
     {"GET THE GENOME KEY FROM DR VALE", "ERASE THE SPECIMEN ARCHIVE",
      "UNSEAL THE SURFACE LOCK"},
     "VALE  /  THE SAMPLES ARE AWAKE",
     {{0, 0, 0, 3, 4},
      {8, 1, 0, 4, 4},
      {16, 2, 0, 10, 7},
      {29, 3, 0, 10, 7},
      {39, -6, 2, 4, 4},
      {48, -12, 2, 7, 5},
      {59, -9, 2, 8, 6},
      {69, 0, 4, 5, 5},
      {77, 4, 4, 6, 5},
      {84, 4, 4, 3, 4}},
     {{0, 16, 2, 5},
      {6, 23, 2, 5},
      {-11, 46, 2, 5},
      {-7, 55, 2, 5},
      {-1, 69, 1.4, 4}},
     {20, 10, 42, 64},
     {2, 0, 1, 1}},
    {"10 / SKYLINE PIRATE TV",
     {"RECOVER THE PILOT ACCESS CODE", "HIJACK THE CITY FEED",
      "BROADCAST THE EVIDENCE"},
     "KIM  /  LAST FLIGHT INBOUND",
     {{0, 0, 0, 4, 4},
      {10, 0, 0, 5, 0},
      {24, 7, 3, 9, 0},
      {37, 14, 5, 5, 0},
      {49, 10, 5, 6, 5},
      {60, 3, 5, 4, 0},
      {72, -4, 7, 7, 0},
      {85, -12, 10, 11, 0},
      {96, -9, 10, 6, 0},
      {106, -7, 10, 4, 5}},
     {{1, 20, 1, 5},
      {14, 33, 1.3, 6},
      {9, 47, 1, 4},
      {-4, 76, 2, 8},
      {-8, 87, 1, 5}},
     {52, 17, 65, 93},
     {2, 1, 0, 1}},
#include "sectors.inc"
};
constexpr int campaign[] = {1, 2, 4, 5, 6, 7, 9, 8, 3};
int following(int l) {
  return l == 2 ? 4 : l == 7 ? 9 : l == 9 ? 8 : l == 8 ? 3 : l + 1;
}
bool specialist(int slot) { return (divide::active() && g.localTeam>0 && slot==2) || (g.level >= 4 && slot >= 2); }

auto &mission() { return missions[clamp(g.level - 1, 0, 8)]; }
Section section(float z) {
  auto *p = mission().path;
  int i = 0;
  while (i < 8 && z >= p[i + 1].z)
    i++;
  auto a = p[i], b = p[i + 1];
  float t = clamp((z - a.z) / (b.z - a.z), 0.f, 1.f);
  return {z, a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
          a.r + (b.r - a.r) * t, a.h};
}
V route(float z, float dx = 0) {
  auto a = section(z);
  return {a.x + dx, a.y, z};
}
bool flankValid(V);
namespace ridge {bool on(V);bool indoors(V);}
namespace range3d {bool active(V);bool inside(V);}
namespace divide { bool sheltered(V); }
bool outside(V p) {
  if(divide::active())return divide::room(p)<0 && !divide::sheltered(p);
  if(range3d::active(p))return !range3d::inside(p);
  if (ridge::on(p)) return !ridge::indoors(p);
  if (g.cave.active)
    return false;
  if (g.level == 5 && flankValid(p))
    return false;
  if (g.level ? p.z < 0 : p.z > 49)
    return false;
  return g.level ? section(p.z).h == 0 : p.z < -1 || p.z >= 36;
}
int role(int i) { return g.level ? mission().roles[i] : 0; }
int gunType(int i) {
  if(divide::active()&&g.localTeam>0)return i==2?5:i==3?3:1;
  if (g.level && i > 0 && role(i) == 0) {
    constexpr int kit[] = {0, 3, 4, 7, 4, 5, 5, 6, 7, 6};
    return kit[g.level];
  }
  return (i + 1 + g.level) % 3;
}
V consoleAt(int step) {
  auto a = mission().path[step == 1 ? 7 : 9];
  return route(a.z + (step == 1 ? 2.4f : -2.f), step == 1 ? 2.2f : 0);
}
V goal() { return g.step ? consoleAt(g.step) : g.guards[0].p; }
bool bulkhead(int i) {
  return i > 0 && mission().path[i].h != mission().path[i - 1].h;
}
#include "layout.hpp"
bool routeValid(V p) {
  for (int i = 1; i < 9; i++) {
    auto &gate = mission().path[i];
    if (bulkhead(i) && abs(p.z - gate.z) < .42f &&
        abs(p.x - portal(i).x) > portal(i).r - .33f)
      return false;
  }
  auto a = section(p.z);
  if (p.z < .5f || p.z > mission().path[9].z - .5f ||
      abs(p.x - a.x) > a.r - .48f || p.y + .2f < a.y)
    return false;
  for (auto o : mission().props)
    if (hypot(p.x - o.x, p.z - o.z) < o.r + .35f &&
        p.y < section(o.z).y + o.h - .01f)
      return false;
  for (int i : {1, 2}) {
    V q = consoleAt(i);
    if (abs(q.x - p.x) < .8 && abs(q.z + .3f - p.z) < .65)
      return false;
  }
  return true;
}
int nearbyGun() {
  for (int i = 0; i < 4; i++)
    if (!role(i) && g.guards[i].hp <= 0 && !(g.taken >> i & 1) &&
        (g.guards[i].p - g.p).len() < 1.9f)
      return i;
  return -1;
}
float handTime = 0;
bool typing = false;
unsigned char *treadMap;
U arctic[65536], firnTile[128*128];
bool hacking = false;
int hackIndex = 0;
float cut = 0;
int codeLength() { return min(6, 3 + g.level); }
int codeBit(int i) {
  constexpr int sequence[10][6] = {{0, 2, 3},          {2, 0, 3, 1},
                                   {1, 3, 0, 2, 1},    {2, 1, 3, 0, 3, 2},
                                   {3, 2, 0, 1, 2, 0}, {0, 2, 1, 3, 1, 2},
                                   {1, 2, 0, 3, 3, 1}, {3, 0, 2, 1, 0, 3},
                                   {2, 1, 0, 2, 3, 1}, {0, 3, 1, 2, 0, 2}};
  return sequence[g.level][i];
}
bool draft(V v) {
  for (int i = 0; i < 54; i++)
    if (g.fixtures[i] && (g.breaches[i] - v - Y * 1.45f).len() < 3.8f)
      return true;
  return false;
}
