namespace range3d {
void interact() {
  auto &r = g.ascent;
  if (r.riding || g.grip.mode)
    return;
  if (r.remote && ((g.p - stop(2)).len() < 3.2f || radio(g.p))) {
    r.remote = false;
    g.p = {ridge::start - 2.f,
           ridge::bridgeY(ridge::start - 2.f, ridge::axis()), ridge::axis()};
    g.angle = -pi * .5f;
    g.vy = 0;
    return;
  }
  if (radio(g.p) && g.p.x < peak - 10) {
    g.cold = 0;
    saveGame();
    return;
  }
  if (panel()) {
    int i = nearest(g.p.x);
    if (i && !(r.flags & (1 << (i - 1)))) {
      announce(objective());
      return;
    }
    r.flags |= 1u << i;
    g.cold = 0;
    saveGame();
    sound(604, .19, .5);
    announce(objective());
  } else if (auto car = lineAt()) {
    if (!(r.flags & (1 << abs(car))))
      return;
    r.riding = car;
    r.car[abs(car) - 1] = car > 0 ? 0 : 1;
    g.vy = 0;
    detachCover();
    sound(89, .85, .6);
  } else if (ice(g.p) && (r.flags & 2)) {
    float x = g.p.x - cliff(g.p.x, g.p.z);
    V a{x - .56f, 0, g.p.z}, b{x + .92f, 0, g.p.z};
    a.y = floorY(a);
    b.y = floorY(b);
    mountLadder({a, b});
    g.grip.normal = X;
    g.grip.mode = 4;
  } else if (g.p.x > peak - 10) {
    r.flags |= 8;
    g.p = stop(2);
    g.vy = g.cold = 0;
    saveGame();
    announce("SUMMIT SIGNAL SENT");
  }
}
void tick(float dt) {
  if (!active(g.p))
    return;
  auto &r = g.ascent;
  float old = r.party;
  r.party = clamp(old + (r.back ? -dt : dt) * .0027f, 0.f, 1.f);
  if (r.party == 0 || r.party == 1)
    r.back = !r.back;
  for (int j = 0; j < 3; j++)
    stepTrack(26 + j, walker(j, old), walker(j, r.party));
  if (int car = r.riding) {
    int i = abs(car) - 1;
    float &t = r.car[i];
    t = clamp(t + (car > 0 ? dt : -dt) / 24, 0.f, 1.f);
    g.p = rideAt(i, t);
    g.vy = jumpBuffer = 0;
    if ((t == 0 && car < 0) || (t == 1 && car > 0)) {
      r.riding = 0;
      g.p.z += 2.1f;
      sound(315, .17, .6);
      announce(names[i + int(t)]);
    }
    return;
  }
  if (g.p.x > 121 && g.p.x < 167 && !r.slide) {
    r.slide = .001f;
    announce("AVALANCHE   /   MOVE OUT OF THE CHUTE");
    sound(70, 1, .7);
  }
  if (r.slide > 0 && r.slide < 8) {
    r.slide += dt;
    if (abs(g.p.x - 146) < 14 && abs(g.p.z - centre - (r.slide - 5) * 23) < 4 &&
        !r.hit) {
      r.hit = true;
      hurt = 1;
      g.hp -= 30;
      pad.pulse(4);
    }
  }
  if (g.p.y < surfaceY(g.p.x, g.p.z) - 7) {
    g.p = stop(1);
    g.vy = 0;
    g.hp -= 20;
    hurt = 1;
    announce("RESCUE LINE   /   FREIGHT");
  }
  if (g.hp <= 0) {
    session = false;
    menu(4);
  }
}
} // namespace range3d
namespace ridge {
void interact() {
  if (g.p.x >= start && g.p.x < start + 14 && indoors(g.p)) {
    g.ascent.remote = true;
    g.ascent.flags |= 7;
    g.p = range3d::origin(range3d::link()) + X * 2;
    g.vy = 0;
    g.angle = pi * .5f;
    announce("EVEREST   /   RETURN VIA ANY UPLINK");
    return;
  }
  if (axes()) {
    float x = lip(int((g.p.x - start) / interval)), z = g.p.z;
    mountLadder({{x - .56f, height(x - .56f, z), z},
                 {x + .92f, height(x + .92f, z), z}});
    g.grip.normal = X;
    g.grip.mode = 4;
    g.angle = pi * .5f;
  } else if (atConsole()) {
    sound(660, .14f, .5f);
    g.cold = 0;
    g.hp = min(100, g.hp + 30);
    if (summitRadio()) {
      auto f = entry();
      g.p = khumbu::anchor(f->z) + Y * f->rise + X * .92;
      g.angle = -pi * .5f;
      g.vy = 0;
      g.reserve += guns[g.weapon].capacity;
      saveGame();
      announce("SUMMIT SIGNAL SENT   /   RETURNED TO TRAILHEAD");
    } else
      saveGame();
  }
}
void tick(float dt) {
  if ((g.ascent.flags & 16) && entry() && g.p.x >= start && g.p.x < start + 1) {
    g.ascent.remote = true;
    g.p = range3d::origin(range3d::link()) + X * 2;
    g.vy = 0;
    announce("EVEREST   /   RETURN VIA ANY UPLINK");
    return;
  }
  if (!on(g.p) || g.p.x < start) {
    slide = {};
    return;
  }
  int n = int((g.p.x - start) / interval);
  float d = g.p.x - station(n);
  if (slide.level != g.level || slide.leg != n)
    slide = {g.level, n};
  if (d > 226 && d < 279 && !slide.time) {
    slide.time = .001f;
    announce("SNOW SLAB BREAKING   /   CLEAR THE GULLY");
    sound(68, 1, .9);
  }
  if (warning()) {
    float last = slide.time;
    slide.time += dt;
    if (last < 3 && slide.time >= 3) {
      sound(48, 2, 1);
      pad.pulse(4);
    }
    if (!slide.hit && d >= 245 && d <= 272 &&
        abs(cross(g.p) * side(n) - front()) < 3) {
      slide.hit = true;
      g.hp -= 32;
      hurt = 1;
      g.cold = min(1.f, g.cold + .35f);
      pad.pulse(4);
      sound(103, .45, .8);
    }
  }
  if (g.p.y < height(g.p.x, g.p.z) - 5) {
    g.p = {station(n) + .3f, height(station(n), axis()), axis()};
    g.vy = 0;
    g.grip = {};
    g.hp -= 24;
    hurt = 1;
    announce("CREVASSE FALL   /   SAFETY LINE RECOVERED");
  }
  if (g.hp <= 0) {
    session = false;
    menu(4);
  }
}
} // namespace ridge
namespace divide {
void use() {
  if (riding())
    return;
  if (!g.grip.mode && rescueLadder()) {
    mountLadder({rescueFoot(), rescueTop()});
    return;
  }
  if (taking >= 0 || g.dropTime)
    return;
  if (!g.grip.mode) {
    if (int d = depotNear(); d >= 0) {
      if(!lockerOpen(d) || (!stocked(d) && (d>=9 || nextPiece(d)<0)) || crouch){
        g.opened^=lockerBit(d);
        sound(196,.18,.36);
        saveGame(false);
        return;
      }
      int i = selectedItem(d);
      if (i<0)
        beginTake(parcel + d, parcelAt(d));
      else {
        beginTake(clothing + i, pieceAt(d, i));
      }
      return;
    }
  }
  if (int i = fixtureNear(); i >= 0) {
    if (i == 1) {
      if (int item = lockerItem(); item >= 0) {
        taking = item;
        takeLeft = handTime = .7f;
      } else if (!brokenUnit(i))
        g.opened ^= door;
      sound(193, .19, .31);
    } else if (brokenUnit(i))
      announce("OUT OF SERVICE");
    else if (i == 0) {
      g.opened ^= muted;
      sound(520, .09, .25);
    } else if (!g.credits || g.sales[3] >= 30)
      announce(g.credits ? "SOLD OUT" : "ONE DOLLAR REQUIRED");
    else {
      --g.credits;
      ++g.sales[3];
      g.snack = 2;
      g.dropTime = 1;
      g.chute = village() + unitsAt[2] - Z * .52f;
      sound(175, .21, .54);
    }
    return;
  }
  if (int i = serviceNear(); i >= 0) {
    if (i == 0) {
      taking = 0;
      takeLeft = handTime = .7f;
      return;
    }
    if (i == 1)
      g.cold = 0;
    sound(i == 2 ? 760 : 320, .18, .38);
    announce(services[i].response);
    return;
  }
  if (openingUse()) {
    auto e = errand();
    g.ascent.flags |= e->flag;

    sound(420, .22, .48);
    saveGame();
    if(e->flag==radio)converse(0,true);
    else announce(e->message);
    return;
  }
  if ((g.ascent.flags & motor) && nearDock()) {
    detachCover();
    board();
    sound(82, .6, .45);
    return;
  }
  if (introduction() && room(g.p) >= 0) {
    announce(objective());
    return;
  }
  int party = partyNear();
  if (party >= 0) {
    g.ascent.flags |= rescued(party);
    g.cold = 0;
    sound(690, .24, .42);
    saveGame();
    int who=listener();
    converse(who>=5 && (who-5)/2==party?who:5+party*2,true);
    announce(to_string(survivors()) + " OF 6 LOCATED / GEAR AT CAMP");
    return;
  }
  int n = operation();
  if (reach(n)) {
    g.ascent.flags |= bit(n);
    if (n == 3)
      g.hp = min(100, g.hp + 25);
    saveGame();
    sound(420+n*48,.32,.5);
    if(n==3)converse(1,true);
    else announce(reports[n]);
    return;
  }
  int r=room(g.p);
  if(g.grip.mode){releaseGrip();return;}
  if(finalReady()&&nearCut()){
    g.ascent.flags|=nearCut()<0?westCut:eastCut;
    sound(105,.38,.65);
    saveGame();
    announce(cleared()?"JAMMER OFFLINE / SOUTH LADDER":"ONE CIRCUIT STILL LIVE");
    return;
  }
  if(finalReady()&&cleared()&&atLadder()){
    mountLadder({ladderFoot(),roof()});
    return;
  }
  if(ladderNear(r)){
    mountLadder({lower(r),upper(r)});
    announce("RESCUE CACHE   /   JUMP THE BROKEN SPAN");
    return;
  }
  if (cacheNear(r)) {
    if (!(g.ascent.flags & (64u << r))) {
      g.ascent.flags |= 64u << r;

      sound(780, .19, .45);
      announce(r == 0   ? "PUMP FUSE AND GEAR AVAILABLE"
               : r == 1 ? "BRAKE RELEASED / GEAR AVAILABLE"
                        : "UPLINK KEY AND GEAR AVAILABLE");
      saveGame();
    }
    return;
  }
  int i = consoleNear();
  if (i >= 0) {
    if (!(g.ascent.flags & ((64u << i) | (1u << i)))) {
      announce(task(i));
      return;
    }
    bool fresh = !(g.ascent.flags & (1 << i));
    if (fresh && (i != next() || operation() >= 0)) {
      announce(objective());
      return;
    }
    g.ascent.flags |= (1 << i) | (8 << i);
    g.cold = 0;
    g.hp = min(100, g.hp + 35);
    saveGame();
    sound(540, .23, .5);
    announce(fresh ? "RELAY ONLINE   /   BYPASS OPEN" : "REFUGE   /   SAVED");
  } else if (atPeak() && finalReady() && cleared()) {
    session = false;
    menu(3);
    cinema::pending = 2;
  } else if(int who=listener();who>=0)converse(who);
}
} // namespace divide
void action() {
  if (divide::active()) {
    using namespace divide;
    if (taking >= 0 || g.dropTime)
      return;
    int k = nearbyGun();
    if (k >= 0 && !g.grip.mode && !riding() && depotNear() < 0)
      beginTake(firearm + k, gunAt(k));
    else
      divide::use();
    return;
  }
  if (range3d::active(g.p)) {
    range3d::interact();
    return;
  }
  if (ridge::on(g.p)) {
    ridge::interact();
    return;
  }
  if (khumbu::nearIce()) {
    plantAxes();
    return;
  }
  if (g.cave.active) {
    if (hollow::exitNear()) {
      g.p = g.cave.anchor;
      g.cave.active = false;
      g.transit = 2;
      g.gap = -.94f;
      g.vy = g.angle = g.look = 0;
      prepareSector();
    } else if (iceWall())
      plantAxes();
    return;
  }
  if (hall::atRack()) {
    int k = hall::plan()->gun;
    g.hallTaken = true;
    equip(k);
    saveGame();
    announce(string("ARMORY   /   ") + guns[k].name);
    return;
  }
  if (hall::panel()) {
    g.hallDirection = g.hallLift < .2f ? 1 : -1;
    sealSound();
    return;
  }
  int boxId = cabinetNear();
  if (boxId >= 0) {
    g.opened ^= 1u << boxId;
    int n = (g.opened >> boxId & 1) ? claim(boxId) : 0;
    sound(208, .19, .52);
    if (n) {
      saveGame();
      announce(
          "GEAR +" + to_string(n) +
          (boxId ? "   /   PANTS BOOTS PACKS" : "   /   HEADWEAR JACKETS"));
    } else
      announce(g.opened >> boxId & 1 ? "LOCKER EMPTY" : "LOCKER CLOSED");
    return;
  }
  if (upPanel()) {
    g.transit = 2;
    sealSound();
    prepareSector();
    return;
  }
  if (returnPanel()) {
    g.returning = true;
    g.transit = 2;
    g.gap = 3.3f;
    g.angle = pi;
    sealSound();
    prepareSector();
    return;
  }
  Ladder ladder;
  if (ladderNear(ladder)) {
    mountLadder(ladder);
    return;
  }
  if (lineControl()) {
    g.survey[4] ^= lineStopped;
    typing = true;
    handTime = .48f;
    sound(128, .37, .54);
    announce(g.survey[4] & lineStopped ? "FILLER   /   STANDBY"
                                       : "FILLER   /   RUNNING");
    return;
  }
  if (atWinch()) {
    if (!g.bridge) {
      g.bridge = .001f;
      handTime = .36f;
      sound(83, .65, .64);
      announce("STAND CLEAR   /   BRIDGE EXTENDING");
    }
    return;
  }
  if (atBooth()) {
    if (!g.relayLive) {
      g.relayLive = true;
      g.survey[5] |= relayFlag;
      handTime = .65f;
      typing = true;
      sound(620, .23);
      announce("CINEMA RETURN LINE   /   ROOF BACKUP READY");
    }
    return;
  }
  if (startLane() >= 0) {
    g.ride = startLane() + 1;
    g.rideTime = 0;
    crouch = false;
    sound(560, .16);
    return;
  }
  if (guideNear()) {
    handTime = .37f;
    announce(!g.level ? "SHAMAN   /   PUMP 3. OPEN BOTH GEAR LOCKERS."
             : g.level == 1
                 ? "SHAMAN   /   HOLD FORWARD AT A LEDGE. JUMP TO CLIMB."
             : g.level == 5
                 ? "SHAMAN   /   FIND THE WEST WINCH. CROSS FOR THE CACHE."
                 : "SHAMAN   /   BREAK THE TWO FANS ABOVE THE MAST.");
    return;
  }
  if (atDeli()) {
    if (g.credits < 2) {
      announce("RAY   /   TWO DOLLARS PLEASE");
      return;
    }
    g.credits -= 2;
    g.bag[2] += 2;
    announce("RAY   /   TWO BARS. LUNCH IS SERVED.");
    sound(760, .15);
    return;
  }
  if (int i = neighbour(); i >= 0) {
    if (panicAt(positionAt(i))) {
      announce("GET DOWN");
      return;
    }
    announce(i == 4 && g.relayLive ? "IRA   /   THE ROOF CAN USE OUR LINE NOW"
             : i == 0 && (g.survey[0] & tapeFlag)
                 ? "LEN   /   GOOD. TAKE THAT TO SEN"
             : i == 2 && g.bridge >= 1
                 ? "MAVIS   /   THE CROSSING IS OPEN AGAIN"
             : i == 7 && g.ruptured ? "ADA   /   GO ROUND THE EAST BOILERS"
             : (g.met & (1u << i))  ? people[i].again
                                    : people[i].line);
    g.met |= 1u << i;
    return;
  }
  if (handset()) {
    if (dispatch::ready()) {
      dispatch::begin();
      return;
    }
    auto &contact = tenants[g.level];
    bool repeat = (g.survey[g.level] & callLogged) != 0;
    g.survey[g.level] |= callLogged;
    announce(repeat ? contact.reply : contact.first);
    soundAt(kiosk(), 462, .25f, .38f);
    return;
  }
  if (shopping() || counter() >= 0) {
    if (g.dropTime || !remainingStock())
      return;
    if (!g.credits) {
      announce("INSUFFICIENT FUNDS   /   ONE DOLLAR");
      return;
    }
    --g.credits;
    g.snack = product();
    g.chute = counter() < 0 ? kiosk() : V{3.86f + counter() * 1.64f, 14, 91};
    ++g.sales[counter() + 1];
    g.sold = g.sales[0] >= 30;
    typing = true;
    g.dropTime = 1;
    sound(175, .21, .54);
    announce("PAYMENT ACCEPTED");
    return;
  }
  if (nearSpeaker()) {
    g.callTime = 9;
    typing = true;
    handTime = .65f;
    sound(620, .14);
    announce("REMOTE PA   /   TEST IN ONE SECOND");
    return;
  }
  if (g.transit == 6 && (g.p - goal()).len() < 2.4f) {
    session = false;
    menu(3);
    cinema::pending = 2;
    return;
  }
  if (lockerNear()) {
    g.secret = 1;
    sealSound();
    announce("GEAR VAULT   /   CHECK BOTH WALLS");
    return;
  }
  if (cacheNear()) {
    if (bypass())
      sealSound();
    g.secret = 2;
    g.reserve += guns[g.weapon].capacity;
    saveGame();
    const char *logs[] = {"LOG 01   /   SEN FOUND A SECOND SIGNAL",
                          "LOG 02   /   THE ICE REPEATS OUR CALLS",
                          "LOG 03   /   VALE DESTROYED THE ORIGINAL",
                          "LOG 04   /   THE PILOT NEVER TOOK OFF",
                          "ORTIZ   /   THE STRAIN SURVIVES SALT",
                          "LIN   /   CHECK THE EMPTY CARS",
                          "BASU   /   THE ECHO CAME FIRST",
                          "REED   /   BED 12 IS EMPTY AGAIN",
                          "OKAFOR   /   DO NOT GIVE THEM A BEARING",
                          "MORI   /   TWO HATCHED BEFORE THE FREEZE"};
    announce(logs[g.level]);
    return;
  }
  if (freightAction())
    return;
  if (nearPanel() && !used()) {
    caption = 4;
    g.evidence |= 1u << g.level;
    if (!g.level)
      for (auto &leak : g.leaks)
        leak = 15;
    if (g.level >= 4) {
      g.hp = min(100, g.hp + 35);
      g.reserve += guns[g.weapon].capacity;
    }
    if (g.level == 1)
      g.hp = 100;
    if (g.level == 3)
      g.cold = 0;
    typing = true;
    handTime = .7f;
    saveGame();
    announce(room().result);
    return;
  }
  int i = nearbyGun();
  if (i >= 0) {
    int gun = gunType(i);
    g.taken |= 1 << i;
    equip(gun);
    g.reserve += guns[gun].capacity;
    typing = false;
    handTime = .52f;
    announce(string("RECOVERED  /  ") + guns[gun].name);
    return;
  }
  if (!g.level) {
    use();
    typing = true;
    handTime = .92f;
    return;
  }
  typing = true;
  handTime = .92f;
  if (g.level) {
    if (!g.step) {
      typing = false;
      handTime = .48f;
      g.step++;
      saveGame();
      if (g.level == 1 && (g.evidence & 1))
        announce("SEN  /  I HEARD THE PURGE");
      else if (g.level == 2 && (g.evidence & 2))
        announce("VALE  /  SEN SENT YOU");
      else if (g.level == 3 && (g.evidence & 4))
        announce("KIM  /  THEY STOPPED SCREAMING");
      else
        announce(mission().message);
    } else if (g.step == 1) {
      hacking = true;
      hackIndex = 0;
      handTime = 1;
      if (!thirdPerson) {
        g.look = -.37f;
        g.angle = atan2(goal().x - g.p.x, goal().z - g.p.z);
      }
    } else if (jamming() && !alternativeFeed()) {
      g.reserve = max(g.reserve, guns[g.weapon].capacity * 2);
      sound(350, .2, .44);
      announce("AMMO READY   /   HIT THE TWO LIT FANS");
    } else
      beginTransfer();
  }
}
void survival(float dt) {
  if (!inRoom(g.p))
    caption = 4;
  else
    caption = max(0.f, caption - dt);
  cut = max(0.f, cut - dt);
  if (hacking)
    handTime = .7f + .2f * sin(clockTime * 6);
  else
    handTime = max(0.f, handTime - dt);
  float previousCold = g.cold;
  bool exposed = outside(g.p) || draft(g.p);
  if(divide::active())exposed=outside(g.p);
  if (ridge::on(g.p))
    exposed = !ridge::indoors(g.p);
  float exposure=.0026f;
  if(divide::active()&&exposed){
    float insulation=0;
    for(int row=0;row<4;row++)if(g.outfit.worn[row]>=0)
      insulation+=row==1?.23f:row==2?.12f:.06f;
    exposure*= (.82f+.31f*spindrift(g.p))*(1-insulation);
  }
  g.cold =
      clamp(g.cold + dt * (exposed ? (divide::active()?exposure:range3d::active(g.p)
                                          ? (g.p.x > 420 ? .0038f : .004f)
                                      : ridge::on(g.p) ? .0065f
                                      : g.level == 3 && used()
                                          ? .008f
                                          : .016f + .004f * min(3, g.level))
                                   : -.055f),
            0.f, 1.f);
  thermalCue(previousCold, g.cold);
  if (g.cold >= 1) {
    if ((g.coldTick -= dt) <= 0) {
      pad.pulse(4);
      g.hp -= 5;
      hurt = .84f;
      g.coldTick = 1;
      sound(83, .31f, .32f);
      if (g.hp <= 0) {
        session = false;
        menu(4);
      }
    }
  }
}
void hackKey(int direction) {
  if (!hacking)
    return;
  if (direction != codeBit(hackIndex)) {
    hackIndex = 0;
    sound(72, .22, .5);
    return;
  }
  sound(620 + hackIndex * 96, .08);
  if (++hackIndex == codeLength()) {
    hacking = false;
    handTime = .42f;
    g.step = 2;
    saveGame();
    announce(jamming() ? "JAMMER INBOUND   /   TARGET BOTH FANS"
                       : "ROOT ACCESS GRANTED");
  }
}
