void equip(int next) {
  divide::axesOut=false; divide::swing=0;
  next = (next + weaponCount) % weaponCount;
  if (next == g.weapon)
    return;
  g.clip(g.weapon) = g.ammo;
  g.supply(g.weapon) = g.reserve;
  g.outfit.guns |= 1u << next;
  g.weapon = next;
  g.ammo = g.clip(next);
  g.reserve = g.supply(next);
  reloadTime = flash = kick = 0;
  drawTime = .21f;
  sound(445, .14, .6);
}
void cycleWeapon(int direction) {
  bool tools=divide::active() && (g.opened & divide::picks);
  int slots=weaponCount+int(tools);
  int start=tools && divide::axesOut ? weaponCount : g.weapon;
  for(int j=1;j<=slots;j++){
    int i=(start+direction*j+slots)%slots;
    if(i==weaponCount){
      divide::axesOut=true;
      reloadTime=flash=drawTime=0;
      targeting={};
      sound(445,.12,.4);
      return;
    }
    if (g.outfit.guns & (1 << i)) {
      equip(i);
      return;
    }
  }
}
void impact(Hit, int overrideDamage = 0);
void reload() {
  if(divide::axesOut)return;
  if (g.reserve && g.ammo < guns[g.weapon].capacity && !reloadTime) {
    reloadTime = guns[g.weapon].reload;
    sound(410, .15, .55);
  }
}
#include "cargo_actions.hpp"
#include "patrol.hpp"
void fire(int hand=1) {
  if(divide::usingAxes()){
    if(g.grip.mode || divide::anchored || divide::taking>=0 || cool>0 || alpine::movement.roll>0)return;
    cool=.52f;
    divide::strikeSide=hand;
    divide::swing=.42f;
    sound(164,.19f,.36f);
    return;
  }
  if (divide::active() && (divide::axesOut || divide::taking >= 0 || divide::slopePose > .05f || alpine::movement.roll>0))
    return;
  if (braced && crouch)
    return;
  if (heldCargo >= 0) {
    pushCargo(heldCargo, cameraAxis * 86,
              positionOf(g.freightRoom.cargo[heldCargo].p));
    heldCargo = -1;
    cool = .48f;
    sound(90, .19, .45);
    return;
  }
  if (cool > 0 || reloadTime || drawTime > 0)
    return;
  if (!g.ammo) {
    reload();
    cool = .3;
    sound(200, .045);
    return;
  }
  --g.ammo;
  pad.pulse(g.weapon < 3    ? g.weapon
            : g.weapon == 4 ? 1
            : g.weapon == 6 ? 0
                            : 2);
  g.alarm = 3;
  hear(g.p, 23);
  g.fear = 1;
  const auto &gun = guns[g.weapon];
  cool = gun.cycle;
  flash = .09f;
  alpine::readyTime=.87f;
  alpine::raised=1;
  flashPending = true;
  kick = gun.recoil;
  if (g.weapon == 6) {
    sound(1280, .23, .04, 0, .8);
    sound(392, .34, .11, 0, .48, .05);
  }
  if (g.weapon == 5)
    sound(91, .53, .87, .16, 1.3, .03);
  if (g.weapon == 7)
    sound(574, .14, .43, -.15, .52, .051);
  sound(gun.frequency,
        g.weapon == 2   ? .42f
        : g.weapon == 1 ? .11f
                        : .21f,
        .68f);
  // Separate breech, shell and room return. Delays run on the mixer clock.
  sound(2370, .038, .65, .16, .58, .023);
  sound(g.weapon == 2 ? 486 : 1780, .086, .28, .55, .39,
        g.weapon == 2 ? .31f : .17f);
  if (!outside(g.p)) {
    sound(gun.frequency * .72f, .27, .78, -.45, .56,
          atrium(g.p) ? .11f : .052f);
    sound(103, .32, .54, .44, .33, atrium(g.p) ? .18f : .085f);
  }
  for (int i = 0; i < gun.pellets; i++) {
    Hit shot = pellets[i];
    if (!shot.target && shot.n.len() < .1f)
      shot.p = cam + cameraAxis * 100;
    impact(traceShoulder(shot));
  }
}
float ground(V);
#include "lab_actions.hpp"
void impact(Hit hit, int overrideDamage) {
  if (divide::active() && hit.target >= 860 && hit.target <= 867) {
    int i = hit.target - 860;
    if (!divide::brokenUnit(i)) {
      g.smashed |= divide::damageBit(i);
      fixtureBurst(hit.p, hit.n, true);
      soundAt(hit.p, 340, .32, .48);
    }
    return;
  }
  if (g.cave.active) {
    auto &c = g.cave;
    if (hit.target != 803 || c.retreat > 0 || c.cleared ||
        hollow::shelf(g.p.z) != c.phase)
      return;
    c.hp -= overrideDamage ? overrideDamage : guns[g.weapon].damage;
    c.flash = .11f;
    spray(hit.p, (hit.p - cam).unit(), 12, 2, false);
    if (c.hp <= 0) {
      targeting = {};
      c.beat = 0;
      projectiles[18] = {};
      if (c.phase == 3) {
        c.cleared = true;
        c.hp = 0;
        saveGame();
        announce("BLACK ICE   /   EXIT UNSEALED");
      } else {
        c.from = c.beast;
        ++c.phase;
        c.retreat = 4;
        c.hp = 140;
        g.reserve += guns[g.weapon].capacity;
        announce("FOLLOW THE YETI   /   USE AXES AT ICE WALL");
      }
    }
    return;
  }
  if (hit.target >= 820 && hit.target < 826) {
    unsigned mask = 1u << (hit.target - 820);
    if (!(g.smashed & mask)) {
      g.smashed |= mask;
      fixtureBurst(hit.p, hit.n, false);
      waterSound(5);
      g.alarm = 2;
    }
    return;
  }
  if (hit.target >= 800 && hit.target < 810) {
    int slot = hit.target - 800;
    auto e = encounter(slot);
    auto &s = g.unit(slot);
    if (!e || s.damage >= e->hp)
      return;
    s.damage += overrideDamage
                    ? overrideDamage
                    : guns[g.weapon].damage * (g.weapon == 6 ? 2 : 1);
    if (g.weapon == 6 && !overrideDamage)
      s.timer = 0;
    s.flash = .11f;
    if (aquatic(e->frame) || e->frame == Beast || e->frame == Trap)
      spray(hit.p, (hit.p - cam).unit(), 17, 2, true);
    else
      fixtureBurst(hit.p, hit.n, true);
    soundAt(hit.p, s.damage >= e->hp ? 76 : 427, .31, .59);
    if (s.damage >= e->hp) {
      if(!aquatic(e->frame) && e->frame!=Beast && e->frame!=Trap)robotBlast(unitCenter(*e));
      if (targeting.selected == Targeting::extra + slot)
        targeting.selected = -1;
      announce(string(e->name) + "   /   CLEAR");
      if (e->speed > 0 && !aquatic(e->frame) && e->frame != Beast &&
          ((g.level * 5 + slot * 7 + int(s.phase)) % 3 != 0)) {
        if (!s.ready) {
          s.base = originOf(*e);
          s.ready = true;
        }
        g.ammoDrops |= 1u << slot;
      }
      ++g.credits;
    }
    return;
  }
  if (hit.target >= 740 && hit.target <= 742) {
    if (!jamming())
      return;
    int i = hit.target - 740;
    fixtureBurst(hit.p, hit.n, true);
    if (i == 2 || sentryDamage(i) >= 60) {
      soundAt(hit.p, 860, .15, .33, 2);
      return;
    }
    int amount = min(60 - sentryDamage(i), guns[g.weapon].damage);
    g.loot += amount << (8 * i);
    soundAt(hit.p, 227, .23, .58, 3);
    if (sentryDamage(i) >= 60) {
      robotBlast(hit.p);
      sound(61, .73, .71, 0, 2.2);
      pad.pulse(2);
      announce(jamming() ? "FAN LOST   /   FIRE RATE UP"
                         : "SIGNAL CLEAR   /   REACH THE MAST");
      if (!jamming()) {
        for (int n = 0; n < 6; n++)
          fixtureBurst(interceptor() + X * (n * .39f - 1), Y, true);
        projectiles[5] = projectiles[6] = {};
      }
    }
    return;
  }

  if (hit.target >= 720 && hit.target < 724) {
    int i = hit.target - 720;
    auto &inj = g.injury[i];
    inj.flinch = 1;
    if (g.weapon == 2 || g.weapon == 5 || g.weapon == 3 ||
        ++g.shieldHits[i] >= 3)
      inj.arm = true;
    fixtureBurst(hit.p, hit.n, true);
    soundAt(hit.p, 480, .24, .6, 2.1f);
    return;
  }
  if (hit.target == 710) {
    g.alarm = 4;
    return;
  }
  if (labHit(hit))
    return;
  auto [object, t, p, n] = hit;
  if (object == 600 || object == 601) {
    int slot = object - 600;
    bool &dark = slot ? g.roofDark : g.blackout;
    if (!dark) {
      dark = true;
      auto panel = displayPanel(slot);
      V relative = p - panel.origin;
      g.glassHit[slot].x = clamp(int(relative.x * 127 / panel.width), 0, 127);
      g.glassHit[slot].y =
          clamp(int((1 - relative.y / panel.height) * 127), 0, 127);
      fixtureBurst(p, n, true);
      soundAt(p, 230, .23, .8);
    }
    return;
  }
  if (object == 240 || object == 241) {
    int i = object - 240;
    if (g.level >= 4 && sentryDamage(i) < 60) {
      g.loot += (overrideDamage > 0 ? overrideDamage : guns[g.weapon].damage)
                << (8 * i);
      fixtureBurst(p, n, true);
      soundAt(p, 418, .21, .7);
      if (sentryDamage(i) >= 60) {
        robotBlast(p);
        announce("SENTRY OFFLINE");
      }
    }
    return;
  }
  if (object >= 400 && object < 400 + freight::count) {
    pushCargo(object - 400, (p - cam).unit() * (g.weapon == 2 ? 4.f : 18.f), p);
    sound(121, .12, .5);
    return;
  }
  if (object >= 300 && object < 364) {
    int slot = object - 300;
    if (!g.fixtures[slot]) {
      g.fixtures[slot] = true;
      g.breaches[slot] = p;
      fixtureBurst(p, n, slot >= 54);
      sound(slot >= 54 ? 350 : 1330, .38f, .81f);
      announce(slot >= 54 ? "LIGHT OFFLINE" : "BREACH   /   COLD AIR");
    }
    return;
  }
  if (object >= 50 && object < 55) {
    g.leaks[object - 50] = 9;
    sound(1800, .52, .97f);
    announce("PRESSURE LOSS");
  }
  if (object == 41 || object == 42) {
    g.broken |= 1 << (object - 41);
    sound(720, .28, .86);
    announce("CONTACTS BLOWN  /  MANUAL OVERRIDE");
    return;
  }
  if (object >= 100 && object < 228) {
    if (role((object - 100) / 32) == 2) {
      g.fear = 2;
      announce("HOLD FIRE   /   LAB CREW");
      return;
    }
    int index = (object - 100) / 32, joint = (object - 100) % 32;
    auto &e = g.guards[index];
    auto &inj = g.injury[index];
    bool head = joint == 5, leg = (joint >= 10 && joint <= 13) || joint >= 18,
         arm = joint >= 6 && !leg;
    inj.marks[inj.count++ % 24] = {bones[index][joint].local(p), joint,
                                   g.weapon};
    bool alive = e.hp > 0;
    int damage = overrideDamage ? overrideDamage : guns[g.weapon].damage;
    if (alive) {
      e.hp -= head ? 999 : (arm || leg) ? damage * 2 / 3 : damage;
      inj.flinch = 1;
      inj.limp |= leg;
      inj.arm |= arm;
      if (e.hp <= 0)
        g.bills[index] = 1 + (g.level + index) % 3;
      if (e.hp <= 0)
        announce(head               ? "HEADSHOT"
                 : role(index) == 1 ? "CONTACT DOWN"
                                    : "WARDEN DOWN");
    }
    if (e.hp <= 0) {
      if (targeting.selected == index)
        targeting.selected = -1;
      if (alive)
        g.finish[index] = {0,     head ? .16f : leg ? .39f : arm ? .24f : .31f,
                           joint, g.weapon,
                           p,     (p - cam).unit()};
      else if (!g.finish[index].duration)
        impulse(index, p, (p - cam).unit(), g.weapon);
    }
    float power = (head         ? 1.45f
                   : leg || arm ? .72f
                                : 1.f) *
                  (g.weapon == 1   ? .72f
                   : g.weapon == 2 ? 1.16f
                                   : 1.f);
    spray(p, (p - cam).unit(), int((g.weapon == 2 ? 16 : 36) * power),
          power * 2.4f, false);
    soundAt(p, head ? 278 : 162, .19, .72, 1.35);
    V floorPoint = e.p + V{(p.x - e.p.x) * 1.4f, 0, (p.z - e.p.z) * 1.4f};
    floorPoint.y = ground(floorPoint) + .014f;
    g.stains[g.stainCount++ % 48] = {floorPoint, .54f * power,
                                     (head || g.weapon == 2 ? 47 : 46) + 0};
    return;
  }
  if ((object >= 11 && object <= 13) || (object >= 21 && object <= 23)) {
    int zone = object % 10 - 1;
    g.damage |= 1 << (zone + (object >= 20 ? 3 : 0));
    announce(zone == 0   ? "CRT SHATTERED"
             : zone == 1 ? "KEYS JAMMED"
                         : "BREAKER TRIPPED");
    sound(240, .15, .88);
    return;
  }
  if (object != 99 && n.len() > .1f) {
    if (t == 54 || t == 22 || t == 5 || t == 7)
      soundAt(p, 755 + g.weapon * 85, .27, .35, .72);
    else if (t <= 3)
      soundAt(p, 178, .105, .86, .8);
    g.hits[g.holes++ % 256] = {p - doorOffset(object), n, t < 4 ? 0 : 9,
                               object};
  }
}
void arcCaster() {
  if (g.arcDelay > 0 || cool > 0 || reloadTime || handTime || cut || g.ride ||
      g.transit || heldCargo >= 0 || (braced && crouch))
    return;
  arcs = 0;
  V from = cam;
  int usedMask = 0;
  for (int link = 0; link < 3; link++) {
    int pick = -1;
    float best = link ? 5.5f : 18.f;
    for (int i = 0; i < Targeting::count; i++) {
      if ((usedMask & (1 << i)) || !targeting.seen[i] || !targeting.hostile(i))
        continue;
      V end = targeting.center(i), d = end - from;
      if (d.len() >= best || (!link && d.unit().dot(cameraAxis) < .945f))
        continue;
      if (link ? !lineClear(from - Y * 1.24f, end - Y * 1.24f)
               : !clearShot(end))
        continue;
      best = d.len();
      pick = i;
    }
    if (pick < 0)
      break;
    from = discharge[arcs++] = targeting.center(pick);
    usedMask |= 1 << pick;
    if (pick >= Targeting::extra) {
      impact({800 + pick - Targeting::extra, 0, from, Y}, 48 - 8 * link);
      continue;
    }
    if (pick >= Targeting::machines) {
      impact(
          {(g.level == 3 ? 740 : 240) + pick - Targeting::machines, 0, from, Y},
          48 - 8 * link);
      continue;
    }
    if (pick >= 4) {
      impact({510 + pick - 4, 0, from, Y}, 48 - 8 * link);
      continue;
    }
    impact({102 + 32 * pick, 0, from, Y}, 48 - 8 * link);
    g.guards[pick].delay = max(1.65f, g.guards[pick].delay);
  }
  if (!arcs) {
    announce("ARC   /   NO LOCK");
    return;
  }
  g.arcDelay = 5;
  cool = .35f;
  g.alarm = 3;
  hear(g.p, 20);
  pad.pulse(2);
  sound(1240, .23, .44);
  sound(91, .33, .4);
}
