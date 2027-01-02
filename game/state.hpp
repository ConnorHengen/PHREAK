struct Guard {
  V p;
  int hp = 75;
  float delay = 1, phase = 0, fall = 0;
};
struct Hole {
  V p, n;
  int t = 0, object = 0;
};
#include "combat.hpp"
#include "specimens.hpp"
enum Behavior { Patrol, Investigate, Search, Engaged };
struct Mind {
  V home, end, last;
  float timer = 0, scan = 0;
  Behavior mode = Patrol;
  bool ready = false, back = false;
};
#include "wardrobe.hpp"
struct State {
  V p{0, 0, -19};
  float angle = 0, look = 0, vy = 0, lift = 3;
  int hp = 100, ammo = 12, reserve = 36, stage = 0, loot = 0, damage = 0,
      holes = 0;
  Guard guards[4] = {{{1, 0, 11}}, {{-4, 3, 25}}, {{4, 3, 29}}, {{1, 7, 43}}};
  Hole hits[256]{};
  int open = 0, feed = 0, broken = 0;
  float shutter = 0, leaks[5]{};
  int lamp = 0;
  int weapon = 0, loaded[3] = {12, 30, 6}, stock[3] = {36, 90, 24};
  Injury injury[4]{};
  Stain stains[48]{};
  int stainCount = 0;
  int level = 0, step = 0, taken = 0;
  float cold = 0, coldTick = 0;
  struct Print {
    V p;
    float angle, life;
    int side;
  } prints[80]{};
  unsigned footsteps = 0;
  struct Body {
    V p[14]{}, velocity[14]{};
    float age = 0, left = 0;
    bool active = false;
  } bodies[4]{};
  bool fixtures[64]{};
  V breaches[64]{};
  float fear = 0, alarm = 0;
  unsigned evidence = 0;
  freight::Snapshot freightRoom{};
  int transit = 0, secret = 0;
  float gap = 0, panelHeight = 0, returnDoor = 0;
  Brood brood{};
  Mind minds[4]{};
  float callTime = 0;
  int credits = 2;
  bool sold = false, blackout = false;
  unsigned survey[10]{};
  int bag[3]{}, snack = 0;
  float sip = 0, dropTime = 0;
  V chute{};
  int bills[4]{};
  bool ruptured = false;
  float blast = 0;
  struct Local {
    float progress = 0, wait = 0, phase = 0, facing = 0;
    bool back = false;
  } locals[12]{};
  unsigned met = 0;
  // Pixel of first impact in each 128-square screen, carried in checkpoints.
  struct Fracture {
    unsigned char x = 64, y = 64;
  };
  Fracture glassHit[2]{};
  bool roofDark = false;
  int ride = 0;
  float rideTime = 0;
  int shieldHits[4]{};
  struct Finish {
    float age = 0, duration = 0;
    int joint = 0, weapon = 0;
    V hit{}, ray{};
  } finish[4]{};
  float arcDelay = 0;
  float bridge = 0;
  bool relayLive = false;
  alignas(4) unsigned char sales[4]{};
  bool descending = false, returning = false;
  struct Grip {
    int mode = 0; // free, ladder, hanging, pulling up
    V base{}, top{}, normal{};
    float progress = 0;
  } grip;
  struct Unit {
    V base{};
    float timer = 0, phase = 0, yaw = 0, flash = 0;
    int damage = 0;
    bool ready = false;
  } units[4]{};
  Outfit outfit;
  unsigned opened = 0, smashed = 0, ammoDrops = 0;
  float hatches[2]{};
  struct Cave {
    bool active = false, cleared = false;
    int phase = 0, hp = 140;
    float retreat = 0, beat = 0, flash = 0;
    V anchor{}, beast{}, from{};
  } cave;
  // Appended fields preserve the exact PHRP checkpoint prefix.
  float hallLift = 0;
  int hallDirection = 0;
  bool hallTaken = false;
  int magazines[5] = {6, 24, 5, 10, 40}, reserves[5] = {24, 72, 15, 30, 120};
  Unit reinforcements[2]{};
  Local summitCrew[3]{};
  Local &resident(int i) { return i < 12 ? locals[i] : summitCrew[i - 12]; }
  Unit &unit(int i) { return i < 4 ? units[i] : i<6 ? reinforcements[i - 4] : patrols[i-6]; }
  int &clip(int i) { return i < 3 ? loaded[i] : magazines[i - 3]; }
  int &supply(int i) { return i < 3 ? stock[i] : reserves[i - 3]; }
  struct Ascent {
    unsigned flags = 0;
    float party = .012f, car[2]{}, slide = 0;
    int riding = 0;
    bool back = false, hit = false, remote = false;
  } ascent;
  struct Team {
    Guard guards[4]{};
    Injury injury[4]{};
    Body bodies[4]{};
    Mind minds[4]{};
    int bills[4]{},shieldHits[4]{};
    Finish finish[4]{};
    int taken=0;
    float alarm=0;
  } teams[4]{};
  int localTeam=0;
  unsigned initializedTeams=1;
  float journeySeconds=0;
  Unit patrols[4]{};
} g;
namespace divide {
bool active(){return g.ascent.flags & (1u<<20);}
int room(V);
float floorAt(V);
extern float slopePose;
inline bool axesOut=false, anchored=false;
inline float swing=0, facePitch=0;
inline int strikeSide=1;
struct AxeStroke {
  int last=0, queued=0;
  float startStep=0;
  float phase=1, duration=.21f, interval=1;
  V direction{}, next{};
  void plant(int side,V stick){
    if(!side || side==(queued?queued:last) || stick.len()<.15f)return;
    if(phase<1 && !queued){
      // Preserve the remainder of this pull, blending straight into the next.
      queued=side;
      next=stick;
      duration=.105f;
      return;
    }
    if(queued)return;
    startStep=last ? 1.f : 0.f;
    last=side;
    direction=stick;
    duration=clamp(interval,.12f,.21f);
    interval=phase=0;
  }
  V advance(float dt){
    if(dt<=0)return {};
    interval+=dt;
    V travel{};
    float left=dt;
    while(left>0 && phase<1){
      float used=min(left,(1-phase)*duration);
      float end=used>=(1-phase)*duration ? 1.f : phase+used/duration;
      // Integrate a 38 cm pull with immediate drive and a soft finish.
      auto distance=[](float t){return t+t*t*(1-t);};
      travel=travel+direction*(distance(end)-distance(phase));
      phase=end;
      left-=used;
      if(phase>=1 && queued){
        startStep=1;
        last=queued;
        queued=0;
        direction=next;
        duration=.125f;
        phase=interval=0;
      }
    }
    return travel*(.38f/(1.27f*dt));
  }
  float lift(int side)const{
    return last==side && phase<1 ? sin(pi*phase) : 0.f;
  }
  float step(int side)const{
    if(!last)return 0;
    float t=phase*phase*(3-2*phase);
    return side*last*(startStep*(1-t)-t);
  }
};
inline AxeStroke stroke;
inline int axePress=0;
inline bool usingAxes(){
  return active() && (g.grip.mode==4 || (!g.grip.mode && (anchored || (axesOut && slopePose<.05f))));
}
inline float chop(int side){
  return side==strikeSide ? sin(pi*clamp(swing/.42f,0.f,1.f)) : 0.f;
}
inline V glide{};
bool iceAt(V p);
inline float edgePush=0, edgeLean=0, swingTime=0;
float bodyYaw();
extern int taking;
V itemPath(int);
constexpr unsigned picks = 1u << 27;
extern V uphill;
V hold(V,float);
}
struct Visits {
  unsigned mask = 0;
  State rooms[10];
  bool has(int level) const { return level >= 0 && (mask & (1u << level)); }
  void remember() {
    rooms[g.level] = g;
    mask |= 1u << g.level;
  }
} visits;
