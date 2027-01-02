// The summit is the origin of the survey, offset from legacy save coordinates.
// The DEM is immutable after startup. Worker threads only read this section.
namespace divide {
constexpr float summit = 2048, datum = 7000;
struct Pass {
  float x, z;
  int wall;
  const char *title, *message;
};
constexpr Pass passes[] = {{2016, 576, 120, "TALUS INTAKE",
                            "THE INTAKE IS PUMPING AIR INTO AN EMPTY HOTEL"},
                           {2296, 1104, 131, "CIRQUE EXCHANGE",
                            "THEY CUT THE RETURN LINE BEFORE THE EVACUATION"},
                           {1888, 1616, 122, "NORTH ARRAY",
                            "BROADCAST THE MISSING CREW LIST FROM THE SUMMIT"}};
constexpr V beacon{2048, 0, 2048};
float blend(float a) {
  a = clamp(a, 0.f, 1.f);
  return a * a * (3 - 2 * a);
}
float dem(float x, float z) {
  return ridge::sample(
             clamp(516 + (x - summit) / khumbu::metres, 1.f, 1021.f),
             clamp(529 - (z - summit) / khumbu::metres, 1.f, 1021.f)) -
         datum;
}
// Stations unlock the following field operation. Local Z points uphill.
constexpr V sites[] = {{2160, 0, 842}, {2080, 0, 1360}, {1940, 0, 1830}};
constexpr V controls[] = {{-3, 0, -7}, {3, 0, 7},  {-6, 0, 2},
                          {5, 0, -2},  {6, 0, -4}, {-6, 0, 5}};
constexpr const char *calls[] = {
    "ICEFALL / EXTEND BRIDGE", "CROSS / RECOVER FLIGHT LOG",
    "REFUGE / START HEATER",   "CHECK ON THE SURVIVOR",
    "SOUTH COL / POWER ARRAY", "ALIGN DISH WITH SUMMIT"};
constexpr const char *reports[] = {"BRIDGE LOCKED / CROSS THE FISSURE",
                                   "LOG RECOVERED / SIX CREW LEFT BEHIND",
                                   "SHELTER HEATING / FIND THE GUIDE",
                                   "GUIDE / THEY JAMMED OUR DISTRESS CHANNEL",
                                   "BATTERY CONNECTED / ALIGN THE DISH",
                                   "CHANNEL CLEAR / BROADCAST THE NAMES"};
V site(int i) {
  auto p = sites[i];
  p.y = dem(p.x, p.z);
  return p;
}
// Two stranded climbers per emergency beacon. Save independently of relays.
constexpr V camps[] = {{2076, 0, 721}, {2180, 0, 1245}, {1918, 0, 1735}};
constexpr unsigned rescued(int i) { return 1u << (15 + i); }
V camp(int i) {
  V p = camps[i];
  p.y = dem(p.x, p.z);
  return p;
}
int partyNear() {
  for (int i = 0; i < 3; i++)
    if (!(g.ascent.flags & rescued(i)) && (g.p - camp(i)).len() < 2.6f)
      return i;
  return -1;
}
int survivors() {
  int n = 0;
  for (int i = 0; i < 3; i++)
    if (g.ascent.flags & rescued(i))
      n += 2;
  return n;
}
constexpr unsigned bit(int n) { return 1u << (9 + n); }
int operation() {
  for (int i = 0; i < 3; i++) {
    if (!(g.ascent.flags & (1u << i)))
      break;
    for (int j = 2 * i; j < 2 * i + 2; j++)
      if (!(g.ascent.flags & bit(j)))
        return j;
  }
  return -1;
}
V target(int n) { return site(n / 2) + controls[n]; }
bool reach(int n) { return n >= 0 && (target(n) - g.p).len() < 1.85f; }
#include "anchorage.hpp"
bool sheltered(V p) {
  for(int i=0;i<3;i++){
    if(abs(p.z-camps[i].z-.8f)>2.62f) continue;
    V local=p-camp(i);
    if(abs(abs(local.x)-3.8f)<1.22f && local.y<2.35f) return true;
  }
  V l = p - village();
  if (inLodge(l) && (l.y < 3.8f || (l.z > 22 && l.y < 8)))
    return true;
  if ((abs(l.x + 16) < 6 && abs(l.z - 5) < 8 && l.y < 5) || riding())
    return true;
  V q = p - site(1);
  return (g.ascent.flags & bit(2)) && abs(q.x) < 8 && abs(q.z) < 5 && q.y < 4;
}
bool onDeck(V p) {
  return (g.ascent.flags & bit(0)) && abs(p.x - sites[0].x) <= 1.55f &&
         abs(p.z - sites[0].z) <= 5.5f;
}
float pad(int i) { return dem(passes[i].x, passes[i].z); }
V local(V p, int i) { return p - V{passes[i].x, pad(i), passes[i].z}; }
V point(int i, float x, float z) {
  return V{passes[i].x + x, pad(i), passes[i].z + z};
}
// Signed distance to the broken rock lips. Straight cuts only at the portals.
float lip(int i, float x, float z, float radius) {
  auto p = passes[i];
  float d = hypot(p.x - summit, p.z - summit) - radius;
  float irregular = 22 * sin(.034f * x + i) + 15 * cos(.029f * z) +
                    7 * sin(.093f * x + .07f * z);
  float mix = blend((max(abs(x - p.x), abs(z - p.z)) - 40) / 104);
  return (z - p.z) * (1 - mix) + (d + irregular) * mix;
}
// Integer metre samples exported with the station floors. Match GLB diagonals.
float profile[3][41][25];
float floorSample(int i, float x, float z) {
  if (z <= -20)
    return 0;
  if (z >= 20)
    return 12;
  return profile[i][int(z + 20)][int(x + 12)];
}
constexpr unsigned westCut = 1u << 18, eastCut = 1u << 19, defence = 1u << 21;
V crown() { return beacon + Y * dem(summit, summit); }
V switchBox(int sign) { return crown() + V{sign * 13.f, 0, sign * 4.f}; }
V ladderFoot() { return crown() - Z * 6.6f; }
V roof() { return crown() + Y * 6 - Z * 5.25f; }
bool cleared() {
  if ((g.ascent.flags & (westCut | eastCut)) == (westCut | eastCut))
    return true;
  if (!(g.ascent.flags & defence))
    return false;
  for (auto &e : (g.localTeam == 1 ? g.guards : g.teams[1].guards))
    if (e.hp > 0)
      return false;
  return true;
}
bool finalReady() { return (g.ascent.flags & 7) == 7 && operation() < 0; }
bool atLadder() {
  return (g.p - ladderFoot()).len() < 1.12f || (g.p - roof()).len() < 1.12f;
}
int nearCut() {
  for (int s : {-1, 1})
    if (!(g.ascent.flags & (s < 0 ? westCut : eastCut)) &&
        (g.p - switchBox(s)).len() < 1.95f)
      return s;
  return 0;
}
// Only the local four actors run AI. All other teams retain their exact state.
void transfer(State::Team &team) {
  swap(team.guards, g.guards);
  swap(team.injury, g.injury);
  swap(team.bodies, g.bodies);
  swap(team.minds, g.minds);
  swap(team.bills, g.bills);
  swap(team.shieldHits, g.shieldHits);
  swap(team.finish, g.finish);
  swap(team.taken, g.taken);
  swap(team.alarm, g.alarm);
}
void deploy() {
  int id = 0;
  if ((g.p - crown()).len() < (g.localTeam == 1 ? 105 : 85))
    id = 1;
  else if ((g.p - site(0)).len() < (g.localTeam == 2 ? 98 : 78))
    id = 2;
  else if ((g.p - site(2)).len() < (g.localTeam == 3 ? 98 : 78))
    id = 3;
  if (id == g.localTeam)
    return;
  if (taking >= 63 && taking < 71)
    taking = -1; // Never debit the incoming team's drops.
  transfer(g.teams[g.localTeam]);
  transfer(g.teams[id]);
  g.localTeam = id;
  if (!id || (g.initializedTeams & (1u << id)))
    return;
  g.initializedTeams |= 1u << id;
  if (id == 1)
    g.ascent.flags |= defence;
  constexpr V posts[][4] = {
      {{-6, 0, -10}, {8, 0, -5}, {-9, 0, 4}, {3, 0, 10}},
      {{-6, 0, 9}, {8, 0, 12}, {-1, 0, 15}, {-10, 0, 14}},
      {{-10, 0, -6}, {9, 0, 1}, {-7, 0, 11}, {11, 0, -9}}};
  V origin = id == 1 ? crown() : site(id == 2 ? 0 : 2);
  for (int i = 0; i < 4; i++) {
    g.guards[i] = Guard{origin + posts[id - 1][i]};
    g.guards[i].delay = 1.4f + i * .32f;
    auto &m = g.minds[i];
    m.home = g.guards[i].p;
    m.end = m.home + X * (i % 2 ? -3.f : 3.f);
    m.ready = true;
  }
}
struct Block {
  float x, z, w, d, h;
  int tile;
};
vector<Block> summitBlocks, stores[3], freight;
float coverTop(V p) {
  float top = -1e6f;
  auto scan = [&](V origin, const vector<Block> &blocks) {
    V q = p - origin;
    for (auto &b : blocks)
      if (abs(q.x - b.x) < b.w * .5f + .22f &&
          abs(q.z - b.z) < b.d * .5f + .22f)
        top = max(top, origin.y + b.h);
  };
  for(int i=0;i<3;i++){
    if(abs(p.z-camps[i].z) > 4.5f) continue;
    V origin=camp(i), q=p-origin;
    if(q.z>=-1.95f && q.z<=3.56f){
      float radius=1.51f-.28f*clamp((abs(q.z-.8f)-1.04f)/1.6f,0.f,1.f);
      float dx=abs(abs(q.x)-3.8f);
      if(abs(dx-radius)<.235f) top=max(top,origin.y+1.58f);
      if(dx<radius){
        float roofY=origin.y+1.44f+.88f*sqrt(max(0.f,radius*radius-dx*dx));
        if(p.y>=roofY-.22f) top=max(top,roofY);
      }
    }
    static const vector<Block> fixtures={
      {-4.89f,.275f,.64f,2.43f,.59f,7},{-4.89f,2.28f,.42f,1.04f,1.18f,4},
      {4.89f,.44f,.64f,2.88f,1.44f,7},{0,3.81f,.74f,.62f,1.26f,7}};
    scan(origin,fixtures);
  }
  if (abs(p.z - 552) < 8) scan(dock(true), freight);
  if (abs(p.z - summit) < 25)
    scan(crown(), summitBlocks);
  for (int i : {0, 2})
    if (abs(p.z - sites[i].z) < 21)
      scan(site(i), stores[i]);
  return top;
}
bool upperDeck(V q) { return q.y >= 5.7f && abs(q.x) <= 6 && abs(q.z) <= 6; }
float raw(float x, float z) {
  float r = hypot(x - summit, z - summit);
  float h = dem(x, z);
  // Glacial abrasion, rock ribs and wind-carved shelves.
  h += blend(r / 38) *
       (3.7f * sin(x * .08f + sin(z * .066f)) * cos(z * .092f) +
        1.6f * sin(x * .18f + z * .101f) + .38f * sin(x * .46f - z * .39f));
  for (int i = 0; i < 3; i++) {
    auto p = passes[i];
    float u = x - p.x, v = z - p.z;
    float flat = 1 - blend((max(abs(u), abs(v) - 8) - 20) / 64);
    float d = lip(i, x, z, r);
    float scarp = d >= 0 ? 23 * (1 - blend(d / 84)) : 0;
    h += scarp;
    float cut = abs(u) <= 12 ? floorSample(i, u, v) : (v >= 0 ? 23.f : 0.f);
    h += (pad(i) + cut - h) * flat;
  }
  // Blue ice tongue, transverse fissures and a saddle beyond the exchange.
  float ice = blend((z - 712) / 55) * blend((1008 - z) / 65);
  float w = x - 2150 - 66 * sin((z - 830) * .017f);
  h += ice * (.6f * sin(w * .45f) -
              13 * blend((abs(w) - 49) / 18) * blend((96 - abs(w)) / 22));
  for (int i = 0; i < 3; i++) {
    float dx = abs(x - sites[i].x), dz = abs(z - sites[i].z);
    if (dx > 45 || dz > 45)
      continue;
    float shelf = site(i).y;
    if (!i)
      shelf -= 8 * blend((5 - dz) / 2) * blend((17 - dx) / 5);
    h += (shelf - h) * blend((43 - max(dx, dz)) / 26);
  }
  // Carve a continuous shallow bowl from each lip to the runout. Feather
  // into the survey beyond the escape shoulders and below the debris field.
  for(int i:{0,2}){
    float xLocal=x-sites[i].x, zLocal=z-sites[i].z;
    if(abs(xLocal)>43 || zLocal<-136 || zLocal>-17)continue;
    float mask=blend((43-abs(xLocal))/24)*blend((136+zLocal)/35)*blend((-17-zLocal)/7);
    float shoulder=.008f*xLocal*xLocal;
    float chute=site(i).y+.36f*(zLocal+17)+shoulder+.16f*sin(xLocal*.45f+zLocal*.15f);
    h+=(chute-h)*mask;
  }
  for (int i = 0; i < 3; i++) {
    float r = hypot(x - camps[i].x, z - camps[i].z);
    if (r < 26)
      h += (camp(i).y - h) * blend((26 - r) / 18);
  }
  if (r < 58)
    h += (crown().y - h) * blend((58 - r) / 32);
  return anchorageHeight(x, z, h);
}
// The fine mesh and collision queries share the same two triangles per cell.
bool loadCrags();
float cragFloor(V p, float bed, bool *ice = nullptr);
// The slide leaves a high central tongue and a low crossing to either
// side. Apply it after streaming so worker threads never touch live flags.
inline int depositing=-1;
inline float depositProgress=0;
float runout(float x,float z){
  int k=z<1200?0:1;
  float u=x-sites[k*2].x,v=z-sites[k*2].z+74;
  if(abs(v)>13 || abs(u)>16)return 0;
  float amount=(g.ascent.flags & (1u<<(30+k)))?1.f:k==depositing?depositProgress:0.f;
  float crest=v-1.5f*sin(u*.38f);
  return amount*blend((16-abs(u))/9)*blend((11-abs(crest))/8)*
         (2.75f+.38f*sin(u*.91f+v*.57f));
}
float terrainAt(V p) {
  float x = floor(p.x), z = floor(p.z), a = p.x - x, b = p.z - z;
  auto bedAt=[](float u,float v){return raw(u,v)+runout(u,v);};
  float h = bedAt(x, z), k = bedAt(x + 1, z + 1);
  float bed = a > b ? h * (1 - a) + bedAt(x + 1, z) * (a - b) + k * b
               : h * (1 - b) + bedAt(x, z + 1) * (b - a) + k * a;
  return p.z < 350 && p.z > 240 && abs(p.x-2016)<80 ? cragFloor(p,bed) : bed;
}
struct Solid {
  V a, b;
  int tile;
  float gain;
  int latch;
};
vector<Solid> model[3];
// The suspended decks and the incline occupy the same horizontal coordinates.
float campSurface(V p, float h);
float caseTop(V, float);
float landingMesh(V p, float floor);
float supportAt(V p) {
  if (p.z >= 314 && p.z <= 334) {
    V q = p - village();
    if (q.x >= 10 && q.x < 14 && q.z >= 18)
      return village().y + min(4.f, (q.z - 18) / 3);
    if (inLodge(q) && q.y >= 3.68f)
      return landingMesh(p, campSurface(p, village().y + 4));
  }
  if (p.z < 320 && rescueDeck(p))
    return village().y + 4;
  if (abs(p.z - summit) < 7 && upperDeck(p - crown()))
    return crown().y + 6;
  if (onDeck(p) && p.y >= site(0).y - .38f)
    return site(0).y;
  float h = max(terrainAt(p), coverTop(p));
  if (p.z < 354)
    h = campSurface(p, h);
  for (int i = 0; i < 3; i++) {
    if (abs(p.x - passes[i].x) > 12 || abs(p.z - passes[i].z) > 20)
      continue;
    for (auto &b : model[i])
      if ((!b.latch || !(g.ascent.flags & b.latch)) && p.y >= b.b.y - .32f &&
          p.x >= b.a.x && p.x <= b.b.x && p.z >= b.a.z && p.z <= b.b.z)
        h = max(h, b.b.y);
  }
  return landingMesh(p, h);
}
float floorAt(V p) { return caseTop(p, supportAt(p)); }
V gradient(V p) {
  return {(terrainAt(p + X * .12f) - terrainAt(p - X * .12f)) / .24f, 0,
          (terrainAt(p + Z * .12f) - terrainAt(p - Z * .12f)) / .24f};
}
int room(V p) {
  for (int i = 0; i < 3; i++) {
    V q = local(p, i);
    if (abs(q.x) < 12 && abs(q.z) < 20)
      return i;
  }
  return -1;
}
// Four metre backdrop samples bridge the streamed mesh and the DEM skyline.
float horizon[705][513];
float farHeight(float x, float z) {
  float u = (x - 1024) * .25f, v = z * .25f;
  if (u < 0 || v < 0 || u >= 512 || v >= 704)
    return dem(x, z) + datum;
  int i = int(u), j = int(v);
  auto row = [&](int k) {
    return horizon[k][i] + (u - i) * (horizon[k][i + 1] - horizon[k][i]);
  };
  return row(j) + (v - j) * (row(j + 1) - row(j));
}
struct LodgeHull {
  V lo, hi;
};
vector<LodgeHull> lodgeHulls;
vector<Block> villageHulls;
bool build() {
  if (!loadCrags()) return false;
  ifstream lodge("assets/divide/lodge.txt");
  lodgeHulls.clear();
  LodgeHull box{};
  while (lodge >> box.lo.x >> box.lo.y >> box.lo.z >> box.hi.x >> box.hi.y >>
         box.hi.z)
    lodgeHulls.push_back(box);
  if (!lodge.eof() || lodgeHulls.empty())
    return false;
  ifstream campPlan("assets/divide/anchorage.txt");
  villageHulls.clear();
  Block hut{};
  while (campPlan >> hut.x >> hut.z >> hut.w >> hut.d >> hut.h >> hut.tile)
    villageHulls.push_back(hut);
  if (!campPlan.eof() || villageHulls.empty())
    return false;
  ifstream apron("assets/divide/apron.txt");
  freight.clear();
  while (apron >> hut.x >> hut.z >> hut.w >> hut.d >> hut.h >> hut.tile)
    freight.push_back(hut);
  if (!apron.eof() || freight.size()!=3) return false;
  ifstream cover("assets/divide/cover.txt");
  for (auto &list : stores)
    list.clear();
  int area;
  Block cargo{};
  while (cover >> area) {
    if ((area != 0 && area != 2) || !(cover >> cargo.x >> cargo.z >> cargo.w >>
                                      cargo.d >> cargo.h >> cargo.tile))
      return false;
    stores[area].push_back(cargo);
  }
  if (!cover.eof() || stores[0].empty() || stores[2].empty())
    return false;
  ifstream plan("assets/divide/crown.txt");
  Block part{};
  summitBlocks.clear();
  while (plan >> part.x >> part.z >> part.w >> part.d >> part.h >> part.tile)
    summitBlocks.push_back(part);
  if (!plan.eof() || summitBlocks.empty())
    return false;
  ifstream heights("assets/divide/floors.txt");
  for (auto &site : profile)
    for (auto &row : site)
      for (float &v : row)
        if (!(heights >> v) || !isfinite(v))
          return false;
  for (int j = 0; j <= 704; j++)
    for (int i = 0; i <= 512; i++)
      horizon[j][i] = raw(1024 + i * 4, j * 4) + datum;
  ifstream input("assets/divide/hulls.txt");
  for (auto &parts : model)
    parts.clear();
  int i;
  Solid b{};
  while (input >> i) {
    if (i < 0 || i >= 3 ||
        !(input >> b.a.x >> b.a.y >> b.a.z >> b.b.x >> b.b.y >> b.b.z >>
          b.tile >> b.gain >> b.latch))
      return false;
    V base = point(i, 0, 0);
    model[i].push_back({base + b.a, base + b.b, b.tile, b.gain, b.latch});
  }
  return input.eof() && !model[0].empty() && !model[1].empty() &&
         !model[2].empty();
}
bool open(const Solid &b) { return b.latch && (g.ascent.flags & b.latch); }
// Test the actual camera volume instead of treating its centre as a
// standing character with another 1.7 metres of clearance above its head.
bool campClear(V p, float height, float radius) {
  V q = p - village();
  if (!(g.ascent.flags & winch) && q.y + height > 4 && q.y < 6.6f &&
      abs(q.x - 13.2f) < .15f + radius && q.z > -3 - radius && q.z < 9 + radius)
    return false;
  if (q.y + height > 3.72f && q.y < 3.72f &&
      (inLodge(q) || (q.x >= 10 && q.x <= 21 && q.z >= -3 && q.z <= 9)))
    return false;
  for (auto &b : lodgeHulls)
    if (q.y + height > b.lo.y && q.y < b.hi.y - .001f &&
        q.x > b.lo.x - radius && q.x < b.hi.x + radius &&
        q.z > b.lo.z - radius && q.z < b.hi.z + radius)
      return false;
  for (auto &b : villageHulls)
    if (q.y < b.h - .001f && abs(q.x - b.x) < b.w * .5f + radius &&
        abs(q.z - b.z) < b.d * .5f + radius)
      return false;
  return true;
}
float campSurface(V p, float h) {
  V q = p - village();
  for (auto &b : lodgeHulls)
    if (q.y >= b.hi.y - .22f && q.x > b.lo.x - .21f && q.x < b.hi.x + .21f &&
        q.z > b.lo.z - .21f && q.z < b.hi.z + .21f)
      h = max(h, village().y + b.hi.y);
  for (auto &b : villageHulls)
    if (q.y >= b.h - .22f && abs(q.x - b.x) < b.w * .5f + .21f &&
        abs(q.z - b.z) < b.d * .5f + .21f)
      h = max(h, village().y + b.h);
  return h;
}
bool blocksLocker(V);
bool cameraClear(V p) {
  if(blocksLocker(p))return false;
  V ground=p;
  ground.y=terrainAt(p);
  if(p.y < ground.y+1.25f && snowContact(ground))
    ground.y+=powder::depthAt(ground)*(1-powder::sink(p.x,p.z));
  if (p.y < max(ground.y,floorAt(p)) + .23f)
    return false;
  if (p.z < 354)
    return campClear(p - Y * .12f, .24f, .12f);
  for (auto &section : model)
    for (auto &b : section)
      if (!open(b) && p.x > b.a.x - .12f && p.x < b.b.x + .12f &&
          p.z > b.a.z - .12f && p.z < b.b.z + .12f && p.y > b.a.y - .12f &&
          p.y < b.b.y + .12f)
        return false;
  return abs(p.z - summit) > 25 || valid(p);
}
bool valid(V p) {
  if(blocksLocker(p))return false;
  if (p.z < 354 && !campClear(p, 1.7f, .22f))
    return false;
  if (p.y < coverTop(p) - .02f)
    return false;
  if (abs(p.z - summit) < 25 && abs(p.x - summit) < 25) {
    V q = p - crown();
    if (abs(q.x) < 6.22f && abs(q.z) < 6.22f && q.y < 5.7f && q.y > 3.9f)
      return false;
    if (q.y > 5.7f && abs(q.x) < 6.25f && abs(q.z) < 6.25f &&
        (abs(q.x) > 4.85f || q.z > 4.85f ||
         (abs(q.x) > 3.65f && abs(q.z) < 2.7f)))
      return false;
    if (q.y > 5.7f && abs(q.x) < 1.1f && abs(q.z) < 1)
      return false;
    for (auto b : summitBlocks)
      if (q.y < b.h && abs(q.x - b.x) < b.w * .5f + .22f &&
          abs(q.z - b.z) < b.d * .5f + .22f)
        return false;
  }
  for (int i = 0; i < 3; i++) {
    if (abs(p.x - sites[i].x) > 18 || abs(p.z - sites[i].z) > 18)
      continue;
    V q = p - site(i);
    if (i == 1 && q.y < 4.5f &&
        ((abs(q.x) > 7.6f && abs(q.x) < 8.4f && abs(q.z) < 5.3f) ||
         (abs(q.z) > 4.6f && abs(q.z) < 5.4f && abs(q.x) > 1.3f &&
          abs(q.x) < 8.2f)))
      return false;
    if (i == 2 && hypot(q.x, q.z) < 2.6f)
      return false;
    for (int n = i * 2; n < i * 2 + 2; n++)
      if (q.y < 1.65f && abs(q.x - controls[n].x) < .78f &&
          abs(q.z - controls[n].z) < .59f)
        return false;
  }
  if (p.y + .34f < floorAt(p))
    return false;
  for (int i = 0; i < 3; i++) {
    V q = local(p, i);
    if (abs(q.x) > 14 || abs(q.z) > 23)
      continue;
    for (auto &b : model[i])
      if (!open(b) && p.x > b.a.x - .23 && p.x < b.b.x + .23 &&
          p.z > b.a.z - .23 && p.z < b.b.z + .23 && p.y < b.b.y - .02 &&
          p.y + 1.72 > b.a.y)
        return false;
  }
  return true;
}
int next() {
  for (int i = 0; i < 3; i++)
    if (!(g.ascent.flags & (1 << i)))
      return i;
  return 3;
}
V destination() {
  if (introduction())
    return openingGoal();
  for (int i = 0; i < 3; i++)
    if (!(g.ascent.flags & rescued(i)) && (g.p - camp(i)).len() < 55)
      return camp(i);
  int n = operation();
  if (n >= 0)
    return target(n);
  int i = next();
  if (i != 3)
    return point(i, 0, -22);
  if (!cleared())
    return switchBox(g.ascent.flags & westCut ? 1 : -1);
  return g.p.y < crown().y + 5.7f ? ladderFoot() : crown() + Y * 6;
}
float slopePose = 0;
float lockerHinge[11]{};
V uphill = Z;
bool iceSheet(float x, float z, float margin = 0) {
  float u = (x - 2009) / (5 + margin), v = (z - 289) / (4 + margin);
  float channel = x - 2150 - 66 * sin((z - 830) * .017f);
  return u * u + v * v < 1 || (z > 712 - margin && z < 1008 + margin &&
                               abs(channel) < 12 + margin + 5 * sin(z * .09f));
}
bool iceAt(V p) {
  if (onDeck(p) || room(p) >= 0)
    return false;
  float h = terrainAt(p);
  if (abs(p.y - h) > .18f)
    return false;
  if (p.z < 350 && p.z > 240 && abs(p.x - 2016) < 80) {
    bool ice = false;
    if (cragFloor(p, -1e6f, &ice) >= h - .001f)
      return ice;
  }
  // Match the actual rendered triangle, including the diagonal through a cell.
  float x = floor(p.x), z = floor(p.z);
  if (iceSheet(x + .5f, z + .5f))
    return true;
  float a = raw(x, z), c = raw(x + 1, z + 1);
  float b = p.x - x > p.z - z ? raw(x + 1, z) : raw(x, z + 1);
  float grade2 = (a - b) * (a - b) + (b - c) * (b - c);
  return grade2 > .5625f && grade2 <= 2.56f;
}
V skate(V step, V grad, float dt) {
  float grade = grad.len();
  anchored = (axesOut || (g.opened & picks)) && grade >= .75f && grade <= 11.431f;
  if (anchored) {
    glide = {};
    return step * .52f;
  }
  if (dt <= 0)
    return {};
  V target = step * (1 / dt);
  float drag = target.len() > .01f ? 2.1f : .48f;
  if (grade >= .75f) {
    V n = grad.unit();
    target = target - n * max(0.f, target.dot(n));
    drag = .85f;
  }
  float blend = 1 - exp(-drag * dt);
  glide = glide + (target - glide) * blend -
          grad * (8.8f * blend / (drag * sqrt(1 + grade * grade)));
  if (glide.len() > 10)
    glide = glide.unit() * 10;
  return glide * dt;
}
void move(V d) {
  if (d.len() < .00001f)
    return;
  float floor = floorAt(g.p);
  bool feet = abs(g.p.y - floor) < .09f && g.vy <= 0;
  V grad = onDeck(g.p) ? V{} : gradient(g.p + d.unit() * .13f);
  float grade = grad.len();
  // Anchored strokes already project the stick onto the slope in update().
  if (feet && !anchored && grade >= 1 && grade <= 11.431f) {
    float along = grad.dot(d);
    d = d * (d.len() / hypot(d.len(), along));
  }
  V q = g.p + d;
  float y = floorAt(q), diff = y - floor;
  if(feet && diff>0 && grade>=.75f && !axesOut && !(g.opened & picks) && iceAt({q.x,y,q.z}))
    return;
  if(!feet && y>q.y+.16f)return;
  // A box top is a landing, never a slope that can be walked up.
  if (feet && diff > .24f && y > terrainAt(q) + .05f)
    return;
  if (feet && diff < -.35f && (floor > terrainAt(g.p) + .4f || diff < -1.18f))
    feet = false;
  if (feet && abs(diff) > .24f && abs(diff) > d.len() * 11.431f + .001f)
    return;
  if (feet || (g.vy <= 0 && y > q.y && y - q.y <= .16f))
    q.y = y;
  if (divide::valid(q))
    g.p = q;
}
void pose(float dt) {
  V grad = onDeck(g.p) ? V{} : gradient(g.p);
  float grade = grad.len();
  float k = grade >= .999f && grade < 11.432f && abs(g.vy) < .02f
                ? clamp(.42f + atan(grade) * .38f, 0.f, 1.f)
                : 0;
  if (g.grip.mode || g.p.y > terrainAt(g.p) + .24f)
    k = 0;
  if(!g.grip.mode && iceAt(g.p)){
    anchored=(axesOut || (g.opened & picks)) && grade>=.75f && grade<=11.431f && abs(g.vy)<.02f;
    k=anchored?1.f:0.f;
  }else anchored=false;
  if (k > 0) {
    V n = grad.unit();
    if (slopePose < .05f || n.dot(uphill)<.35f)
      uphill = n;
    else
      uphill = uphill.yaw(
          clamp(atan2(n.x * uphill.z - n.z * uphill.x, n.dot(uphill)), -dt * 6,
                dt * 6));
  }
  float pitch=k>0 ? atan2(1.f,grade) : 0.f;
  facePitch+=(pitch-facePitch)*min(1.f,dt*16);
  if(g.grip.mode)facePitch=0;
  slopePose += (k - slopePose) * min(1.f, dt * 10);
}
float bodyYaw() {
  if (g.grip.mode)
    return atan2(g.grip.normal.x, g.grip.normal.z);
  if (anchored || slopePose > .05f)
    return atan2(uphill.x, uphill.z);
  return g.angle;
}
V hold(V foot, float height) {
  V a = foot, b = foot + uphill * 1.15f;
  for (int i = 0; i < 7; i++) {
    V m = (a + b) * .5f;
    if (floorAt(m) < g.p.y + height)
      a = m;
    else
      b = m;
  }
  a.y = min(g.p.y + height, floorAt(a)) + .06f;
  return a - uphill * .055f;
}
} // namespace divide
namespace divide {
#include "avalanche.hpp"
void start() {
  crew::reset();
  avalanche={};
  alpine::movement={};
  alpine::readyTime=alpine::raised=alpine::runLean=0;
  depositing=-1;
  powder::clear();
  g.ascent.flags = (1u << 20) | anchorage;
  g.p = village() - Z * 23;
  g.p.y = floorAt(g.p);
  g.outfit.owned[0] =
      1u << 2; // Nordic knit. Sport shades are in the rental locker.
  stroke={}; axePress=0; facePitch=swing=0; axesOut=anchored=false; glide={};
  edgePush = slopePose = edgeLean = swingTime = 0;
  fill_n(lockerHinge,11,0.f);
  taking = -1;
  takeLeft = doorTurn = 0;
  for (int k = 0; k < 4; k++) {
    V p = k == 3 ? point(2, -5, 25) : point(k, k == 1 ? 6 : -6, -6);
    if(k==0)p=point(0,-7,-17);
    p.y = floorAt(p);
    g.guards[k].p = p;
    if(k==0){
      auto &watch=g.minds[k];
      watch.home=p;
      watch.end=p+X*8.f;
      watch.ready=true;
    }
  }
}
const char *task(int i) {
  constexpr const char *jobs[] = {"CLIMB LEFT / RECOVER PUMP FUSE",
                                  "CLIMB RIGHT / RELEASE TRAM BRAKE",
                                  "CLIMB LEFT / RECOVER UPLINK KEY"};
  return jobs[i];
}
string objective() {
  if (riding())
    return g.ascent.flags & returning ? "RETURN TO SOUTH ANCHORAGE"
                                      : "CROSS THE RAVINE";
  if (auto e = errand())
    return e->flag == winch && !rescueDeck(g.p) ? "EAST GANTRY / CLIMB LADDER"
                                                : e->label;
  if (introduction())
    return "BOARD THE TALUS CARRIER";
  for (int i = 0; i < 3; i++)
    if (!(g.ascent.flags & rescued(i)) && (g.p - camp(i)).len() < 55)
      return "SOS / FIND THE RED BEACON";
  int n = operation();
  if (n >= 0)
    return calls[n];
  int i = next();
  if (i < 3 && room(g.p) == i && !(g.ascent.flags & (64u << i)))
    return task(i);
  if (i == 3 && !cleared())
    return "CUT BOTH FEEDS OR DEFEAT SECURITY";
  return i == 3 ? "CLIMB / BROADCAST FROM THE ROOF"
                : string(passes[i].title) + "  /  RESTORE RELAY";
}
int consoleNear() {
  int i = room(g.p);
  if (i < 0)
    return -1;
  return (local(g.p, i) - V{-4.5, 12, 14}).len() < 2.55 ? i : -1;
}
constexpr float ladderX[] = {-5, 5, -6};
constexpr float lockerX[] = {5, -5, 5};
V lower(int i) { return point(i, ladderX[i], -14.55f); }
V upper(int i) { return point(i, ladderX[i], -13.35f) + Y * 11.5f; }
V cache(int i) { return point(i, lockerX[i], 4) + Y * 11.5f; }
bool ladderNear(int i) {
  return i >= 0 && min((g.p - lower(i)).len(), (g.p - upper(i)).len()) < 1.15f;
}
bool cacheNear(int i) { return i >= 0 && (g.p - cache(i)).len() < 1.7f; }
bool atPeak() { return (g.p - crown() - Y * 6).len() < 2.7f; }
#include "field_pickups.hpp"
#include "team.hpp"
string promptText() {
  if (riding())
    return "";
  if (!g.grip.mode && rescueLadder())
    return "E / CLIMB GANTRY";
  if (g.grip.mode == 1)
    return "JUMP / PUSH OFF     USE / DROP";
  if (taking >= 0)
    return "";
  if (int d = depotNear(); d >= 0) {
    if(crouch && lockerOpen(d))return "E / CLOSE LOCKER";
    if(!lockerOpen(d))return "E / OPEN LOCKER";
    if(!stocked(d) && (d>=9 || nextPiece(d)<0))return "E / CLOSE LOCKER";
    int piece=selectedItem(d);
    if (piece<0)
      return d >= 3 && d < 6 ? "E / TAKE AMMO AND SODA" : "E / TAKE SODA";
    return string("E / TAKE ")+garment[piece/12][piece%12];
  }
  if (int i = fixtureNear(); i >= 0)
    return fixtureHint(i);
  if (int i = serviceNear(); i >= 0)
    return services[i].prompt;
  if (openingUse())
    return string("E / ") + errand()->label;
  if ((g.ascent.flags & motor) && nearDock())
    return "E / RIDE CARRIER";
  if (g.p.z < 350 && !(g.opened & picks)) {
    bool ice = false;
    cragFloor(g.p + Z.yaw(g.angle) * .65f, -1e6f, &ice);
    if (ice)
      return "BLUE ICE / AXES IN RENTAL LOCKER";
  }
  if (finalReady() && !g.grip.mode) {
    if (nearCut())
      return "E / ISOLATE JAMMER";
    if (atLadder())
      return cleared() ? "E / CLIMB TO TRANSMITTER" : "JAMMER ACTIVE";
  }
  if (partyNear() >= 0)
    return "E / RADIO FOR EXTRACTION";
  int n = operation();
  if (reach(n))
    return string("E / ") + calls[n];
  int r = room(g.p);
  if (g.grip.mode)
    return "MOVE TO CLIMB   /   E RELEASE";
  if (ladderNear(r))
    return "E   /   CLIMB SERVICE LADDER";
  if (cacheNear(r))
    return g.ascent.flags & (64u << r) ? "RESCUE LOCKER EMPTY"
           : r == 0                    ? "E   /   TAKE PUMP FUSE"
           : r == 1                    ? "E   /   RELEASE BRAKE"
                                       : "E   /   TAKE UPLINK KEY";
  int i = consoleNear();
  if (i >= 0 && !(g.ascent.flags & ((64u << i) | (1u << i))))
    return task(i);
  if (i >= 0)
    return (g.ascent.flags & (1 << i)) ? "E   /   REST AND SAVE"
                                       : "E   /   RESTORE RELAY";
  if (atPeak())
    return finalReady() && cleared() ? "E   /   BROADCAST" : "RELAYS OFFLINE";
  if (nearbyGun() >= 0)
    return "E   /   TAKE WEAPON";
  if(int who=listener();who>=0)return string("E / TALK TO ")+crew::cast[who].name;
  return lockedDepotHint();
}
} // namespace divide
