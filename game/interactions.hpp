bool nearLift(V p) { return p.z >= 32 && p.z <= 36 && abs(p.x) < 1.8; }
float obstacleTop(V p) {
  if(divide::active())return divide::coverTop(p);
  if (inCinema(p) || brewHall(p))
    return venueTop(p);
  float top = terraceTop(p);
  if (atrium(p))
    top = max(top, fountainTop(p));
  for (int i = 0; i < tankCount(); ++i) {
    V d = p - tankAt(i);
    if (g.brood.members[i].age && d.x * d.x + d.z * d.z < 2.25f)
      top = max(top, tankAt(i).y + .41f);
  }
  if (g.level) {
    V d = p - workbench();
    if (abs(d.x) < 1.23f && abs(d.z) < .59f)
      top = max(top, workbench().y + (d.x < .45f ? 1.5f : .95f));
    for (auto o : mission().props)
      if (hypot(p.x - o.x, p.z - o.z) < o.r + .35f)
        top = max(top, section(o.z).y + o.h);
  }
  if (!g.level)
    for (V a : dockCrates)
      if (p.x > a.x - .3f && p.x < a.x + 1.8f && p.z > a.z - .3f &&
          p.z < a.z + 1.8f)
        top = max(top, a.y + 1.5f);
  for (auto &b : islands)
    if (b.level == g.level && abs(p.z - b.z) < b.zhalf + .29f &&
        abs(p.x - anchor(b).x) < b.x + .29f)
      top = max(top, anchor(b).y + b.height);
  return top;
}
float ground(V p) {
 if(divide::active())return divide::floorAt(p);
  if(range3d::active(p))return range3d::floorY(p);
  if(ridge::on(p))return ridge::floorAt(p);
  float shelf=khumbu::terrace(p);if(shelf>-900)return shelf;
  if (g.cave.active)
    return hollow::rise * hollow::shelf(p.z);
  float hDeck = raisedFloor(p);
  if (hDeck > -50 && p.y >= hDeck - .21f)
    return hDeck;
  if (hall::contains(p))
    return hall::center(*hall::plan()).y;
  if (inCinema(p) || brewHall(p)) {
    float h = venueTop(p);
    if (h > -50 && p.y >= h - .24f)
      return h;
    return inCinema(p) ? 18+cinemaGrade(p) : -10;
  }
  if (bath(p) || shallows(p))
    return deckHeight(p);
  float h = obstacleTop(p);
  if (h > -50 && p.y >= h - .24f)
    return h;
  if (atrium(p))
    return mallFloor(p);
  if (g.level)
    return section(p.z).y;
  if (p.z >= 36)
    return 7;
  if (p.z >= 32)
    return g.lift;
  if (p.z >= 20)
    return 3;
  if (p.x >= -6 && p.x <= 0 && p.z > 8)
    return (p.z - 8) * .25f;
  return 0;
}
bool valid(V p) {
 if(divide::active())return divide::valid(p);
  if(range3d::active(p))return range3d::validAt(p);
  if (ridge::on(p))
    return ridge::validAt(p);
  if (ridge::on(g.p) && p.x > 0 && p.x < ridge::start && abs(p.x - g.p.x) < 1 &&
      abs(p.z - g.p.z) < 1 && p.x >= ridge::apron(p.z))
    return false;
  float shelf = khumbu::terrace(p);
  if (shelf > -900)
    return p.y >= shelf - .21f;
  if (khumbu::face(p.z) && p.x > khumbu::anchor(p.z).x - .6f &&
      p.x < khumbu::anchor(p.z).x && p.y >= section(p.z).y + 2)
    return true;
  if (g.cave.active)
    return hollow::walk(p);
  if (slabBlocks(p))
    return false;
  if (hall::contains(p))
    return !hall::blocked(p);
  if (customs(p))
    return insideCustoms(p);
  if (inCinema(p))
    return cinemaWalk(p);
  if (brewHall(p))
    return brewWalk(p);
  if (bath(p))
    return bathValid(p);
  if (shallows(p))
    return true;
  if (g.level == 5) {
    for (V tree : trees)
      if (p.y < 16 && hypot(p.x - tree.x, p.z - tree.z) < 1.08f)
        return false;
    if (p.x >= 13.48f && p.z >= 95 && p.z <= 115)
      return eastFloor(p);
    if (g.ruptured && p.x >= -14 && p.z > 103.62f && p.z < 106.38f)
      return false;
    if (p.x < -11.35f && p.z > 73 && p.z < 77 && p.y < 16)
      return false;
  }
  if (atrium(p) && mallBlocked(p))
    return false;
  V d = p - kiosk();
  if (abs(d.x) < 1 && d.z > -.3f && d.z < 1.1f)
    return false;
  if (blockedIsland(p))
    return false;
  for (int i = 0; i < tankCount(); ++i) {
    V a = tankAt(i);
    V d = p - a;
    if (abs(abs(d.x) - 1.14f) < .24f && abs(d.z) < .24f)
      return false;
    if (d.x * d.x + d.z * d.z < 2.25f &&
        (!g.brood.members[i].age || p.y < a.y + .4f))
      return false;
  }
  if (flankValid(p))
    return true;
  if ((g.level && p.z < .5f) || (g.level != 3 && p.z > threshold().z - .5f))
    return passageValid(p);
  if (g.level >= 4)
    for (int i : {0, 1}) {
      V d = mount(i) - p;
      if (d.x * d.x + d.z * d.z < .42f)
        return false;
    }
  if (annexCollision(p))
    return true;
  if (g.level)
    return routeValid(p);
  if (p.x < -6.33f && p.z >= 20 && p.z < 32)
    return freightAccess(p);
  if (abs(p.x) > 6.34 || blockedDock(p) || p.z > 49 || ground(p) > p.y + .18f)
    return false;
  if (p.z >= 32 && p.z < 36 && abs(p.x) > 1.72)
    return false;
  for (V q : {panel, exitPort, gateSwitch, feeder})
    if (abs(p.x - q.x) < .82 && abs(p.z - q.z - .3) < .78)
      return false;
  for (int i = 0; i < 5; i++)
    if ((V{3.5f + i % 2 * 1.7f, 0, 5 + i * 2.7f} - V{p.x, 0, p.z}).len() < 1.03)
      return false;
  return true;
}
#include "traversal.hpp"
string prompt() {
 if(divide::active())return divide::promptText();
  if (g.grip.mode == 4)
    return "MOVE UP   /   ICE AXES";
  if (g.grip.mode == 1)
    return "E   /   RELEASE     MOVE TO CLIMB";
  if (g.grip.mode == 2)
    return pad.active ? "E   /   DROP     JUMP TO PULL UP"
                      : "SPACE   /   PULL UP     E   /   DROP";
  if (g.grip.mode)
    return "";
  if (g.sip > 0 || g.dropTime > 0 || handTime > 0 || cut > 0 || hacking)
    return "";
  if (g.ride)
    return "";
  if(range3d::active(g.p))return range3d::hint();
  if(ridge::on(g.p))return ridge::hint();
  Ladder ladder;
  if (hall::atRack())
    return string("E   /   TAKE ") + guns[hall::plan()->gun].name;
  if (hall::panel())
    return g.hallLift < .2f ? "E   /   LIFT UP" : "E   /   LIFT DOWN";
  int cabinetId = cabinetNear();
  if (cabinetId >= 0)
    return (g.opened >> cabinetId & 1) ? "E   /   CLOSE LOCKER"
           : cabinetId                 ? "E   /   PANTS   BOOTS   PACKS"
                                       : "E   /   HEADWEAR   JACKETS";
  if (g.cave.active)
    return hollow::exitNear() ? "E   /   LEAVE BLACK ICE"
           : iceWall()        ? "E   /   PLANT ICE AXES"
                              : "";
  if(khumbu::nearIce())return "E   /   PLANT ICE AXES";
  if (upPanel())
    return "E   /   LIFT UP";
  if (returnPanel())
    return "E   /   DOWN TO PREVIOUS FLOOR";
  if (ladderNear(ladder))
    return "E   /   CLIMB LADDER";
  if (lineControl())
    return g.survey[4] & lineStopped ? "E   /   START FILLER"
                                     : "E   /   STOP FILLER";
  if (atWinch())
    return g.bridge == 0  ? "E   /   EXTEND SKYBRIDGE"
           : g.bridge < 1 ? "BRIDGE IN MOTION"
                          : "SKYBRIDGE OPEN";
  if (atBooth())
    return g.relayLive ? "NEWS FEED CONNECTED" : "E   /   PATCH CINEMA FEED";
  if (startLane() >= 0)
    return "E   /   RIDE FLUME";
  if (tankCount() && target.target >= 500 && target.target < 500 + tankCount())
    return "SHOOT GLASS   /   LIVE SPECIMEN";
  if (guideNear())
    return "E   /   ASK THE SHAMAN";
  if (atDeli())
    return "E   /   DELI LUNCH   2 DOLLARS";
  if (int i = neighbour(); i >= 0)
    return string("E   /   TALK   ") + people[i].name;
  if (handset() && dispatch::ready())
    return "E   /   TRANSMIT CAR SIX TAPE";
  if (handset())
    return string("E   /   CALL   ") + tenants[g.level].name;
  if (shopping() || counter() >= 0)
    return remainingStock() ? string("E  /  ") + goods[product()] +
                                  "   $1   CASH " + to_string(g.credits) +
                                  "   LEFT " + to_string(remainingStock())
                            : "SOLD OUT";
  if (lockerNear())
    return "E   /   OPEN GEAR VAULT";
  if (cacheNear())
    return "E   /   READ FIELD LOG";
  if (g.transit == 6 && (g.p - goal()).len() < 2.4f)
    return "E   /   EVACUATE";
  if (g.transit && g.transit != 1)
    return "";
  if (heldCargo >= 0)
    return "E   /   RELEASE";
  if (canTakeCargo())
    return "E   /   LIFT CARGO";
  if (canResupply())
    return "E   /   RESUPPLY";
  if (nearSpeaker())
    return "E   /   PING REMOTE PA";
  if (nearPanel() && !used())
    return string("E   /   ") + room().action;
  int loot = nearbyGun();
  if (loot >= 0)
    return string("E   /   TAKE ") + guns[gunType(loot)].name;
  if (g.level) {
    if (needsPanel() || g.transit == 1 || (g.p - goal()).len() > 2.4f)
      return "";
    if (jamming())
      return alternativeFeed() ? "E   /   ROUTE VIA CINEMA"
                               : "E   /   RESUPPLY   /   SHOOT BOTH FANS";
    return !g.step       ? "E   /   TALK"
           : g.step == 1 ? "E   /   INJECT CODE"
                         : "E   /   LINK";
  }

  if (!g.open && (g.p - gateSwitch).len() < 2)
    return g.broken & 1 ? "E   /   CRANK SHUTTER" : "E   /   OPEN BAY 07";
  if (!g.feed && (g.p - feeder).len() < 2)
    return g.broken & 2 ? "E   /   BRIDGE FEED" : "E   /   CONNECT FEED";
  if (!g.feed && (g.p - panel).len() < 2)
    return "E   /   DIAGNOSE";
  if ((g.p - panel).len() < 2 && g.stage == 0)
    return (g.damage & 7) ? "E   /   BYPASS RELAY" : "E   /   RESTORE POWER";
  if (nearLift(g.p) && abs(g.p.y - g.lift) < .1f &&
      (g.stage == 1 || g.stage == 3))
    return g.stage == 1 ? "E   /   LIFT UP" : "E   /   LIFT DOWN";
  if (!g.transit && (g.p - exitPort).len() < 2 && g.stage == 3)
    return g.damage & 56 ? "E   /   PATCH SIGNAL" : "E   /   TRANSMIT";
  return "";
}

void use() {
  if (prompt().empty())
    return;
  if (!g.open) {
    g.open = 1;
    sound(88, 1.6, .35);
    announce("BAY 07   /   CLEAR TO ENTER");
    return;
  }
  if (!g.feed) {
    if ((g.p - feeder).len() >= 2) {
      announce("FEED OFFLINE  /  CHECK TANK ROW");
      return;
    }
    g.feed = 1;
    saveGame();
    announce("FEED CONNECTED");
    return;
  }
  if (!g.stage) {
    g.stage = 1;
    saveGame();
    announce("POWER ONLINE   /   LIFT ENABLED");
  } else if (nearLift(g.p)) {
    g.descending = g.stage == 3;
    g.stage = 2;
    sound(95, .5, .18);
  } else {
    beginTransfer();
  }
}
#include "community.hpp"
#include "actions.hpp"
namespace field {
void survey();
}
void snackTick(float dt) {
  if (g.dropTime > 0) {
    g.dropTime = max(0.f, g.dropTime - dt);
    if (!g.dropTime) {
      ++g.bag[g.snack];
      announce(string(goods[g.snack]) + "   /   IN BAG");
    }
  }
  if (g.sip > 0) {
    float before = g.sip;
    g.sip = max(0.f, g.sip - dt);
    if (before > 1.7f && g.sip <= 1.7f)
      sound(1260, .085, .42);
    if (before > .85f && g.sip <= .85f) {
      sound(g.snack == 2 ? 385 : 146, .24, .48);
      g.hp = min(100, g.hp + (g.snack == 2 ? 45 : g.snack ? 25 : 20));
      g.cold = g.snack == 1 ? 0 : max(0.f, g.cold - .3f);
    }
  }
}
void rideTick(float dt) {
  int lane = g.ride - 1;
  g.rideTime += dt;
  float t = min(1.f, g.rideTime / (lane == 2 ? 2.10f : 2.75f));
  t = t * (.35f + .65f * t);
  g.p = chutePath(lane, t);
  g.vy = 0;
  V dir = chutePath(lane, t + .01f) - g.p;
  g.angle = atan2(dir.x, dir.z);
  g.look = -.32f - .18f * sin(pi * t);
  if (t >= 1) {
    g.ride = 0;
    g.vy = -4;
    g.look = 0;
    waterSound(4);
  }
}
float ledgeGrace = 0;
void followSlope(bool planted, bool wet) {
  if (!planted || wet)
    return;
  float drop = g.p.y - ground(g.p);
  if (drop > 0 && drop <= .21f)
    g.p.y -= drop;
}
void walkAxis(V d) {
 if(divide::active()){divide::move(d);return;}
  if (range3d::active(g.p)) {
    if (valid(g.p + d))
      g.p = g.p + d;
    return;
  }
  if (ridge::on(g.p)) {
    V next = g.p + d;
    if (valid(next))
      g.p = next;
    return;
  }
  V q = g.p + d;
  if (inFreight() && d.dot(d) > 0 && bumpCargo(q, d))
    return;
  if (!g.level && g.lift > 3 && nearLift(g.p) && q.z < 32)
    return;
  if (valid(q) && fitsLanding(q)) {
    g.p = q;
    return;
  }
  // Catch the last few centimetres only on a rising jump into a usable top.
  float h = g.cave.active ? ground(q) : max(obstacleTop(q), raisedFloor(q));
  if (!g.cave.active || hollow::shelf(q.z) <= g.cave.phase)
    tryLedge(d, h);
  if (g.vy > 0 && h > q.y && h - q.y < .35f && d.dot(d) > 0) {
    q.y = h;
    if (valid(q)) {
      g.p = q;
      g.vy = 0;
      sound(101, .14, .7);
    }
  }
}
void incoming(V source) {
  V d = source - g.p;
  hitBearing = atan2(d.x, d.z);
  hurt = 1;
}
#include "unit_ai.hpp"
#include "hollow_ai.hpp"
