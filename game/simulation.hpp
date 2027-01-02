namespace divide {
void tickTake(float dt) {
  if (taking >= 0 && (takeLeft -= dt) <= 0) {
    if (taking >= parcel) {
      int d = taking - parcel;
      g.opened |= rationBit(d);
      g.bag[0] += d >= 6 && d <= 9 ? 2 : 1;
      if (d >= 3 && d < 6)
        g.reserve += guns[g.weapon].capacity;
      announce(d >= 3 && d < 6 ? "RESUPPLIED / SODA AND AMMO"
                               : "FIZZ SODA / IN BAG");
    } else if (taking >= salvage) {
      g.ammoDrops &= ~(1u << (taking - salvage));
      g.reserve += guns[g.weapon].capacity;
      announce("SALVAGE / AMMO");
    } else if (taking >= wallet) {
      int k = taking - wallet;
      g.credits += g.bills[k];
      g.bills[k] = 0;
      announce("WALLET / " + to_string(g.credits));
    } else if (taking >= firearm) {
      int k = taking - firearm;
      g.taken |= 1 << k;
      equip(gunType(k));
      g.reserve += guns[g.weapon].capacity;
      announce(string("RECOVERED / ") + guns[g.weapon].name);
    } else if (taking >= clothing) {
      int piece = taking - clothing;
      g.outfit.owned[piece / 12] |= 1u << (piece % 12);
      announce(string("GEAR / ") + garment[piece / 12][piece % 12]);
    } else {
      if (taking == 0)
        g.outfit.owned[3] |= 1u << 2;
      if (taking == 1) {
        g.outfit.owned[0] |= 1;
      }
      if (taking == 2)
        { g.opened |= picks; axesOut=true; }
      announce(taking == 0   ? services[0].response
               : taking == 1 ? "SPORT SHADES / GEAR"
                             : "ICE AXES / BLUE ICE ACCESS");
    }
    taking = -1;
    saveGame(false);
  }
}
} // namespace divide
// Metres from takeoff to the landing surface. Discard the last tick's
// ground penetration so the safe limit is independent of step size.
int landingDamage(float metres, bool roll) {
  if(metres<=3.f) return 0;
  float t=clamp((metres-3.f)/7.f,0.f,1.f);
  int hp=max(1,int(100.f*t*(.55f+.45f*t)+.5f));
  return roll ? max(1,hp/2) : hp;
}
void update(float dt, Pad::Stick move = pad.move(), bool runHeld = pad.held(SDL_CONTROLLER_BUTTON_LEFTSTICK)) {
  if (divide::active()) {
    // The upper cable station issues a spare pair for missed rentals and older saves.
    if((g.ascent.flags & divide::arrived) && !(g.opened & divide::picks)){
      g.opened|=divide::picks;
      announce("STATION ICE PICKS / EQUIP IN INVENTORY");
    }
    divide::teamTick(dt);
    g.journeySeconds += dt;
    powder::settleWeather(dt,spindrift(g.p),outside(g.p));
    int previous = g.localTeam;
    divide::deploy();
    if (previous != g.localTeam) {
      targeting = {};
      for (int j = 0; j < 4; j++)
        projectiles[j] = {};
      if (g.localTeam == 2)
        crew::speech.start(1,"PATROL ON THE FAR BANK. STAY LOW.");
      if (g.localTeam == 3)
        crew::speech.start(1,"THE DISH IS GUARDED. USE THE POWER BANKS.");
    }
    divide::pose(dt);
    float remaining=divide::swing;
    divide::swing=max(0.f,remaining-dt);
    if(remaining>.21f && divide::swing<=.21f && divide::axesOut &&
       !divide::anchored && !g.grip.mode && divide::slopePose<.05f){
      V d=target.p-(g.p+Y*(crouch?.96f:1.35f));
      if(d.len()<1.55f && d.dot(Z.yaw(g.angle))>0 && target.target){
        impact(traceShoulder(target),68);
        sound(80,.135f,.65f);
        pad.pulse(2);
      }
    }
    auto &slide = divide::avalanche;
    if (slide.trigger()) {
      announce("AVALANCHE / MOVE SIDEWAYS OUT OF THE CHUTE");
      soundAt(slide.debris[8].p, 72, 1.8f, .86f);
      pad.pulse(2);
    }
    if (slide.zone >= 0 && slide.age < 0 && slide.age + dt >= 0)
      soundAt(slide.debris[8].p, 48, 4.f, 1.f);
    if (slide.advance(dt)) {
      g.hp -= 32;
      g.cold=min(1.f,g.cold+.19f);
      hurt=.9f;
      pad.pulse(4);
      if(g.grip.mode)releaseGrip();
      if(g.hp<=0){session=false;menu(4);return;}
    }
    {
      using namespace divide;
      doorTurn += clamp(float(openLocker()) - doorTurn, -4 * dt, 4 * dt);
      for (int d = 0; d < 11; d++)
        lockerHinge[d] +=
            clamp(float(lockerOpen(d)) - lockerHinge[d], -dt * 3.6f, dt * 3.6f);
      tickTake(dt);
    }
  }
  range3d::tick(dt);
  ridge::tick(dt);if(g.hp<=0)return;
  boomReach += (1-boomReach)*min(1.f,dt*7.f);
  divide::edgeLean=max(0.f,divide::edgeLean-dt*4);
  divide::swingTime=max(0.f,divide::swingTime-dt);
  hall::move(dt);
  alpine::tick(dt);
  for (int i = 0; i < 10; ++i)
    if ((g.ammoDrops >> i & 1) && (g.p - g.unit(i).base).len() < 1.36f) {
      if(divide::active()){
        if(divide::taking<0 && !g.grip.mode && !g.dropTime && !divide::riding() && !handTime)
          divide::beginTake(divide::salvage+i,g.unit(i).base+Y*.12f);
        continue;
      }
      g.ammoDrops &= ~(1u << i);
      g.reserve += guns[g.weapon].capacity;
      sound(632, .132, .24);
      announce("SALVAGE   /   " + string(guns[g.weapon].name) + " AMMO");
    }
  for (int j : {0, 1})
    g.hatches[j] +=
        clamp(float(g.opened >> j & 1) - g.hatches[j], -dt * 3, dt * 3);
  slideRest = max(0.f, slideRest - dt);
  newsTime = max(0.f, newsTime - dt);
  if (slideLeft > 0) {
    slideLeft = max(0.f, slideLeft - dt);
    if (!slideLeft)
      crouch = false;
  }
  if (!(g.survey[g.level] & tapeFlag) && (g.p - tapeSite()).len() < .88f) {
    g.survey[g.level] |= tapeFlag;
    newsTime = 5.5f;
    g.reserve += guns[g.weapon].capacity;
    sound(1540, .13, .12);
    sound(470, .38, .3);
    pad.pulse(0);
  }

  if (g.level == 5 && g.bridge > 0 && g.bridge < 1) {
    g.bridge = min(1.f, g.bridge + dt * .37f);
    if (g.bridge == 1) {
      soundAt({-10, 18, 81}, 180, .35, .65);
      announce("SKYBRIDGE OPEN");
    }
  }
  g.arcDelay = max(0.f, g.arcDelay - dt);
  if (g.ride) {
    rideTick(dt);
    return;
  }
  if (!g.level && !(g.loot & cacheMask) && g.p.y >= 2.96f &&
      (g.p - dockCache).len() < 1.06f) {
    g.loot |= cacheMask;
    g.reserve += guns[g.weapon].capacity;
    g.credits += 3;
    announce("DOCK CACHE   /   AMMO AND 3 DOLLARS");
  }
  communityTick(dt);
  snackTick(dt);
  transferTick(dt);
  field::survey();
  updateFreight(dt);
  scatter(dt);
  if (g.callTime > 0) {
    float old = g.callTime;
    g.callTime = max(0.f, g.callTime - dt);
    if (old > 8 && g.callTime <= 8) {
      hear(speaker(), 28);
      soundAt(speaker(), 833, .45, .15, 4);
    }
  }
  if(!divide::active())labTick(dt);
  if (g.level >= 4 && !(g.loot & supplyBit) && (g.p - supply()).len() < 1.35f) {
    g.loot |= supplyBit;
    g.hp = min(100, g.hp + 20);
    g.reserve += guns[g.weapon].capacity;
    announce(string(spur().label) + "   /   RESUPPLIED");
  }
  if (!jamming() || g.p.z < 84 || g.p.z > 96)
    salvo = 0;
  else {
    float period =
        sentryDamage(0) >= 60 || sentryDamage(1) >= 60 ? 1.69f : 2.48f;
    salvo += dt;
    if (salvo >= period - .58f && salvo - dt < period - .58f)
      soundAt(interceptor(), 1180, .42, .12, 3.6);
    if (salvo >= period) {
      salvo = 0;
      for (int i : {0, 1})
        if (sentryDamage(i) < 60) {
          V source = turbine(i) - Y * .56f;
          projectiles[5 + i] = {source, (g.p + Y * 1.2f - source).unit() * 6.4f,
                                2.4f, 0xff57f4ff};
          soundAt(source, 139, .34, .56, 3.2);
        }
    }
  }
  if (g.level >= 4 && !hacking)
    for (int i : {0, 1}) {
      V foot = securityHub(i);
      foot.y = ground(mount(i));
      V d = g.p - foot;
      bool sees = !hiddenFrom(foot) && sentryDamage(i) < 60 && d.len() < 15 &&
                  !inRoom(g.p);
      for (int k = 2; sees && k < 24; k++) {
        V p = foot + d * (k / 24.f);
        p.y = ground(p);
        if ((p - foot).len() > .73f && !valid(p))
          sees = false;
      }
      if (!sees) {
        charge[i] = 0;
        continue;
      }
      float last = charge[i];
      charge[i] += dt;
      if (last < 1 && charge[i] >= 1)
        soundAt(foot, 1250, .35, 0, 2);
      if (charge[i] > 2.1f) {
        soundAt(foot, 173, .27, .68, 2);
        charge[i] = 0;
        if (i) {
          V origin = securityHub(i);
          projectiles[4] = {origin, (g.p + Y * 1.21f - origin).unit() * 8.4f,
                            2.f, 0xff57f4ff};
          continue;
        }
        incoming(foot);
        pad.pulse(3);
        g.hp -= 8;
        if (g.hp <= 0) {
          session = false;
          menu(4);
          return;
        }
      }
    }
  if (g.cave.active)
    beastTick(dt);
  else
    unitTick(dt);
  if (g.hp <= 0)
    return;
  for (auto &p : projectiles)
    if (p.age > 0) {
      p.age -= dt;
      p.p = p.p + p.v * dt;
      V feet = p.p;
      if (slabBlocks(feet)) {
        p.age = 0;
        continue;
      }
      if (&p < &projectiles[7])
        feet.y = ground(feet);
      if (!valid(feet) &&
          (&p != &projectiles[4] || (feet - mount(1)).len() > .75f)) {
        p.age = 0;
        continue;
      }
      if ((p.p - g.p - Y * (crouch ? .65f : 1.23f)).len() < .54f) {
        p.age = 0;
        incoming(g.p - p.v);
        g.hp -= 12;
        pad.pulse(3);
        sound(175, .32, .86);
        if (g.hp <= 0) {
          session = false;
          menu(4);
          return;
        }
      }
    }
  g.fear = max(0.f, g.fear - dt);
  g.alarm = max(0.f, g.alarm - dt);
  survival(dt);
  if (hacking || cut > 0)
    return;
  drawTime = max(0.f, drawTime - dt);
  jumpBuffer = max(0.f, jumpBuffer - dt);
  for (auto &d : drops)
    if (d.age > 0) {
      d.age -= dt;
      d.v.y -= 8 * dt;
      d.p = d.p + d.v * dt;
    }

  for (float &t : g.leaks)
    t = max(0.f, t - dt);
  if (g.open)
    g.shutter = min(4.f, g.shutter + 2 * dt);
  const auto *k = SDL_GetKeyboardState(nullptr);
  auto down = [&](SDL_Scancode s) { return int(k[s]); };
  auto look = pad.look();
  bool aim = pad.axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT) > .3f ||
             down(SDL_SCANCODE_LCTRL);
  if (divide::active() && (divide::usingAxes() || divide::slopePose > .05f || g.grip.mode))
    aim = false;
  alpine::readyTime=max(0.f,alpine::readyTime-dt);
  bool ready=aim || alpine::readyTime>0 || reloadTime>0;
  alpine::raised+=clamp(float(ready)-alpine::raised,-dt*3.6f,dt*9);
  zoom += clamp(float(aim) - zoom, -dt * 7, dt * 7);
  float turn = dt * (1 - zoom * .55f) * (.85f + pad.sensitivity * .46f);
  if (!targeting.track(!g.grip.mode &&
                           (!divide::active() || (!divide::axesOut && divide::slopePose < .05f)) &&
                           pad.axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT) > .3f,
                       look, dt)) {
    g.angle += look.x * turn;
    g.look = clamp(g.look - look.y * turn * .75f, -1.48f, 1.48f);
  }
  V dir{move.x + down(SDL_SCANCODE_D) - down(SDL_SCANCODE_A), 0,
        -move.y + down(SDL_SCANCODE_W) - down(SDL_SCANCODE_S)};
  if (dir.len() > 1)
    dir = dir.unit();
  bool climbingIce=g.grip.mode==4 || (divide::active() && !g.grip.mode && divide::anchored);
  if(climbingIce){
    divide::stroke.plant(divide::axePress,dir);
    dir=divide::stroke.advance(dt);
    slideRequest=false;
  }else divide::stroke={};
  divide::axePress=0;
  bool sprint =
      k[SDL_SCANCODE_LSHIFT] || runHeld;
  if(!thirdPerson && divide::active() && divide::slopePose>.05f){
    float wall=divide::bodyYaw();
    g.angle=wall+clamp(remainder(g.angle-wall,2*pi),-.72f,.72f);
  }
  if(g.grip.mode || g.ascent.riding || divide::riding() || g.vy==0 || immersed(g.p))
    alpine::movement.inFlight=false;
  if(divide::active()&&divide::riding()){
    jumpBuffer=0;
    float before = g.ascent.car[0];
    if(divide::advanceCar(dt)){
      saveGame();
      announce(g.p.z>450?"TALUS INTAKE / RESTORE THE LINE":"SOUTH ANCHORAGE");
    }else if(divide::introduction()){
      float now = g.ascent.car[0];
      if(before < .16f && now >= .16f) crew::speech.start(0,"THE LAST CAR CAME DOWN EMPTY.");
      if(before < .48f && now >= .48f) crew::speech.start(0,"SIX BEACONS. TWO AT EACH STATION.");
      if(before < .79f && now >= .79f) crew::speech.start(0,"START AT TALUS. GET THE RELAY BACK.");
    }
  }else if (g.ascent.riding) {
    jumpBuffer = 0;
  } else if (g.grip.mode || (dir.z>.1f && catchIceWall(Z.yaw(g.angle)))) {
    gripTick(dir.z, dt, dir.x);
  } else {
    if (slideRequest && !alpine::movement.roll) {
      slideRequest = false;
      if (!slideRest && !braced && !immersed(g.p) && !g.transit &&
          g.stage != 2 && abs(g.vy) < .01f && heldCargo < 0 &&
          dir.len() > .2f) {
        slideAxis = dir.unit().yaw(g.angle);
        slideLeft = .46f;
        slideRest = 1.35f;
        crouch = true;
        sound(138, .44, .91, 0, 1.6);
        sound(74, .24, .24);
      }
    }
    float moveYaw = divide::active() && divide::slopePose > .25f
                        ? divide::bodyYaw()
                        : g.angle;
    V motion = dir.yaw(moveYaw) * (dt * (crouch   ? 2
                                         : sprint ? (aim ? 5.7f : 7.65f)
                                         : aim    ? 2.7f
                                                  : 4));
    if (powder::deep() && snowContact(g.p) && outside(g.p) && abs(g.vy) < .01f) {
      V probe=g.p;
      if(divide::active() && motion.len()>.0001f)
        probe=probe+motion.unit()*.43f;
      float loose = 1 - powder::sink(probe.x, probe.z);
      if(!divide::active() || abs(g.p.y-divide::terrainAt(g.p))<.08f)
        motion = motion * (1 - (divide::active()?.68f:.36f) * powder::depthAt(probe) * loose);
    }
    auto &m=alpine::movement;
    if(divide::active()){
      bool grounded=abs(g.vy)<.01f && abs(ground(g.p)-g.p.y)<.09f;
      float deep=0;
      if(grounded && snowContact(g.p) && outside(g.p) && abs(g.p.y-divide::terrainAt(g.p))<.08f){
        V front=g.p+(motion.len()>.0001f?motion.unit():gaitAxis)*.44f;
        deep=clamp(powder::depthAt(front)*(1-powder::sink(front.x,front.z))*1.7f,0.f,1.f);
      }
      m.snow+=(deep-m.snow)*(1-exp(-dt*8));
      if(grounded){
        m.air=motion*(1/max(.0001f,dt));
        if(m.roll>0)motion=m.rollAxis*(dt*(1.4f+2.8f*m.tuck()));
        else motion=motion*(1-.62f*m.stumble);
      }else if(!ladderCooldown && !immersed(g.p)){
        if(dt>0)m.air=m.air+(motion*(1/dt)-m.air)*(1-exp(-dt*3.8f));
        motion=m.air*dt;
      }
    }
    if (slideLeft > 0) {
      if (jumpBuffer || immersed(g.p)) {
        slideLeft = 0;
        crouch = false;
      } else
        motion = slideAxis * (dt * (3.2f + 13 * slideLeft));
    }
    if (braced) {
      float push = motion.dot(rail);
      if (push < -.6f * dt || jumpBuffer > 0 || !lowWall(g.p + rail * .14f))
        detachCover();
      else {
        crouch = !aim;
        motion = motion - rail * push;
        if (!lowWall(g.p + motion + rail * .14f))
          motion = {};
      }
    }
    if (g.stage == 2) {
      float delta = g.descending ? max(3 - g.lift, -dt * 1.5f)
                                 : min(7 - g.lift, dt * 1.5f);
      g.lift += delta;
      g.p.y += delta;
      motion = {};
      if (g.descending && g.lift <= 3) {
        g.descending = false;
        g.stage = 1;
        saveGame();
        announce("RECEIVING   /   LOWER LANDING");
      } else if (g.lift >= 7) {
        g.stage = 3;
        saveGame();
        announce("ROOFTOP   /   SIGNAL LOCKED");
      }
    }
    bool pushingEdge=false;
    if(divide::active()){
      divide::anchored=false;
      if(abs(g.vy)<.01f && divide::iceAt(g.p)){
        V gradient=divide::gradient(g.p);
        motion=divide::skate(motion,gradient,dt);
        if(divide::anchored){
          // Constant surface speed regardless of grade, sprint or inertia.
          V up=gradient.unit();
          motion=(Y.cross(up)*dir.x+up*(dir.z/sqrt(1+gradient.dot(gradient))))*(1.27f*dt);
        }
        if(dt>0)m.air=motion*(1/dt);
      }else divide::glide=m.air;
    }
    V stepStart = g.p;
    bool planted = abs(g.vy) < .001f && abs(ground(g.p) - g.p.y) < .011f;
    if (divide::active() && ladderCooldown > 0) {
      ladderCooldown = max(0.f, ladderCooldown - dt);
      motion = motion * .25f + ladderImpulse * dt;
    }
    if (divide::active() && !alpine::movement.roll && abs(g.vy) > .02f)
      jumpGrab(dir.yaw(moveYaw));
    if (divide::active() && !m.roll && !g.grip.mode && (motion.len() > .0001f || g.vy<0) &&
        !ladderCooldown) {
      V axis = motion.len()>.0001f?motion.unit():Z.yaw(g.angle);
      if (planted && !divide::iceAt(g.p) && !sprint && !jumpBuffer && !slideLeft && !immersed(g.p)) {
        V ahead = g.p + axis * .28f;
        if (ground(ahead) < g.p.y - 1.18f) {
          divide::edgeLean = min(1.f, divide::edgeLean + dt * 11);
          pushingEdge=true;
          divide::edgePush += dt;
          if(divide::edgePush < .48f || crouch)
            motion = {};
        }
      } else if (!planted) {
        for (float reach : {.4f,.51f,.62f,.73f,.84f,.95f}) {
          V probe = g.p + axis * reach + Y * 1.88f;
          float top = ground(probe);
          if (top - g.p.y > .32f && top - g.p.y < 1.86f) {
            V rim=probe; rim.y=top;
            V span=Y.cross(axis)*.115f;
            if(abs(ground(rim+span)-top)>.12f || abs(ground(rim-span)-top)>.12f ||
               abs(ground(rim+axis*.16f)-top)>.12f)continue;
            tryLedge(axis, top,reach);
            if (g.grip.mode) {
              divide::swingTime = g.grip.mode == 2 ? .72f : 0.f;
              break;
            }
          }
        }
      }
    }
    if(!pushingEdge)divide::edgePush=0;
    // A short downward sweep catches a lip when the player steps backwards
    // off a platform while still facing it. Sprint and deliberate drops bypass it.
    if(divide::active() && !g.grip.mode && !ladderCooldown && !sprint &&
       !slideLeft && dir.z<-.5f && g.vy<0 && g.vy>-8.5f){
      V face=Z.yaw(g.angle);
      V lip=g.p+face*.67f+Y*1.85f;
      tryLedge(face,ground(lip));
    }
    motion.z += beltSpeed(g.p) * dt;
    bool wet = immersed(g.p);
    if (wet) {
      motion = motion * .56f;
      if (currentPool(g.p))
        motion = motion + currentFlow(g.p) * dt;
      crouch = false;
    }
    for (V d : {X * motion.x, Z * motion.z}) {
      if (g.grip.mode)
        break;
      V q = g.p + d;
      if (wet && g.vy <= 0 && !deepWater(q) && !shallows(q)) {
        q.y = 14;
        if (valid(q)) {
          g.p = q;
          g.vy = 0;
        }
      } else
        walkAxis(d);
    }
    if (!g.grip.mode) {
      // Follow a walkable descent without converting each step into free fall.
      followSlope(planted, wet);
      // A short step-off window preserves running jumps at the lip of a ledge.
      if (wet || g.stage == 2 || g.vy > 0)
        ledgeGrace = 0;
      else if (g.p.y <= ground(g.p) + .005f)
        ledgeGrace = .095f;
      else
        ledgeGrace = max(0.f, ledgeGrace - dt);
      if (jumpBuffer > 0 && ledgeGrace > 0 && g.p.y > ground(g.p) + .005f) {
        g.vy = 6.85f;
        ledgeGrace = jumpBuffer = 0;
        crouch = false;
        sound(145, .085, .45);
      }
      // Keep the launch point through the ascent and apex. A jump back
      // onto the launch floor cannot count as a fall.
      if(!m.inFlight) m.takeoffY=g.p.y;
      m.inFlight=true;
      g.vy -= 18 * dt;
      g.p.y += g.vy * dt;
      if (g.vy > 0 && !fitsLanding(g.p)) {
        g.p.y = raisedFloor(g.p) - 2.04f;
        g.vy = 0;
      }
      if (g.vy > 0 && g.p.y > 1.55f)
        for (int i = 0; i < tankCount(); ++i) {
          V d = g.p - tankAt(i);
          if (g.brood.members[i].age && d.x * d.x + d.z * d.z < 2.25f &&
              d.y < 3.34f) {
            g.p.y = tankAt(i).y + 1.55f;
            g.vy = 0;
          }
        }
      if (!wet && immersed(g.p))
        waterSound(4);
      if (g.vy <= 0 &&
          g.p.y <=
              ground(g.p) + ((deepWater(g.p) || shallows(g.p)) ? .035f : 0.f)) {
        // Bound stale height samples (moving platforms, repositioning) by
        // the maximum free fall consistent with the landing speed.
        float drop=min(m.takeoffY-ground(g.p),g.vy*g.vy/36.f);
        m.inFlight=false;
        if (g.vy < -6 && !immersed(g.p))
          footfall(outside(g.p), true);
        bool roll=divide::active() && g.vy < -8.4f && g.vy > -14.f &&
                  !immersed(g.p) && !crouch && sprint && dir.z>.6f &&
                  !aim && !slideLeft && !handTime && heldCargo<0;
        if(roll){
          V axis=Z.yaw(moveYaw);
          for(float ahead:{.45f,.95f,1.5f,2.f}){
            V q=g.p+axis*ahead;
            if(!valid(q)||abs(ground(q)-ground(g.p))>.29f)roll=false;
          }
          if(roll){m.roll=1;m.rollAxis=axis;jumpBuffer=0;}
        }
        if(divide::active() && !roll && g.vy < -7.25f && !immersed(g.p))
          m.stumble=clamp((-g.vy-7.f)/4,.2f,1.f);
        int damage=landingDamage(drop,roll);
        if(divide::active() && damage && !deepWater(g.p) && !immersed(g.p)){
          g.hp -= damage;
          hurt = max(hurt,.85f);
          pad.pulse(4);
          sound(68,.3f,.76f);
          if(g.hp<=0){session=false;menu(4);return;}
        }
        bool landing=g.vy < -3.f;
        g.p.y = ground(g.p);
        g.vy = 0;
        float prev = bob;
        V actual = g.p - stepStart;
        actual.y = 0;
        if (actual.len() > .0001f)
          gaitAxis = actual.unit();
        if(divide::active() && (actual.len()>.0001f || landing) &&
           snowContact(g.p) && outside(g.p) && !immersed(g.p) && abs(g.p.y-divide::terrainAt(g.p))<.08f){
          float pace=sprint?1.92f:2.54f;
          V sway=gaitAxis.cross(Y)*(landing || slideLeft ? 0.f:.046f);
          powder::plough(landing?g.p:stepStart+sway*sin(bob),
                         g.p+sway*sin(bob+actual.len()*pace),
                         landing?.34f:slideLeft?.32f:.212f);
          if(landing || int(bob*3)!=int((bob+actual.len()*pace)*3)){
            V right=gaitAxis.cross(Y);
            for(int k=0;k<(landing?18:6);k++){
              float sign=k%2?1.f:-1.f;
              V dir=landing?Z.yaw(k*2.4f):right*sign;
              drops[nextDrop++%192]={g.p+dir*.21f+Y*(powder::depthAt(g.p)*.86f),
                dir*(.65f+.18f*(k%4))+Y*(1.4f+.26f*(k%5))-gaitAxis*.44f,
                .26f+.025f*(k%5),0xffd6ecffu};
            }
          }
        }
        gaitLength += ((crouch   ? .18f
                        : sprint ? .43f
                                 : .27f) -
                       gaitLength) *
                      min(1.f, dt * 12);
        bob += actual.len() * (sprint ? 1.92f : 2.54f)*(1+.20f*m.snow);
        gaitLength*=1-.95f*m.snow*dt;
        stridePose = actual.len() > .001f ? bob : 0;
        if (int(prev / pi) != int(bob / pi)) {
          bool snow = outside(g.p);
          if (immersed(g.p))
            waterSound(4);
          else if (!slideLeft)
            footfall(snow, sprint && !crouch && !aim);
          if (snow) {
            int foot = g.footsteps % 2;
            float bearing=divide::active()?atan2(gaitAxis.x,gaitAxis.z):g.angle;
            V pos = g.p + X.yaw(bearing) * (foot ? .108f : -.108f);
            pos.y = ground(pos) + .021f;
            g.prints[g.footsteps++ % 80] = {pos, bearing, 1, foot};
            stampSnow(pos, bearing, foot, sprint);
          }
        }
        if (jumpBuffer > 0 && g.stage != 2 && !m.roll) {
          if(divide::active() && dt>0)m.air=actual*(1/dt);
          // Clear the 1.22 m pool lip even at the trough of the swell.
          bool swimming = immersed(g.p);
          g.vy = swimming ? 7.55f : 6.85f;
          if (swimming)
            waterSound(4);
          ledgeGrace = jumpBuffer = 0;
          crouch = false;
          sound(145, .085, .45);
        }
      }
    }
  }
  for (int i = 0; i < 5; i++)
    if (!g.level && !(g.loot >> i & 1) && (items[i] - g.p).len() < 1) {
      if (i % 2) {
        if (g.hp >= 100)
          continue;
        g.hp = min(100, g.hp + 35);
        announce("MED KIT   +35");
      } else {
        g.reserve += guns[g.weapon].capacity * 3 / 2;
        announce("AMMO   /   " + string(guns[g.weapon].name));
      }
      typing = false;
      handTime = .36f;
      g.loot |= 1 << i;
    }
  if (!g.cave.active) {
    V oldFeet[4];
    for (int i = 0; i < 4; i++)
      oldFeet[i] = g.guards[i].p;
    for (auto &e : g.guards) {
      auto &inj = g.injury[&e - g.guards];
      inj.flinch = max(0.f, inj.flinch - 5 * dt);
      if (e.hp <= 0) {
        int slot = int(&e - g.guards);
        if (g.finish[slot].duration)
          finishTick(slot, dt);
        else if (g.bodies[slot].active)
          stepBody(slot, dt);
        else
          e.fall = min(1.f, e.fall + dt * 2.7f);
        continue;
      }
      int kind = role(&e - g.guards);
      int slot = int(&e - g.guards);
      if (kind == 2) {
        V approach = g.p - e.p;
        faceToward(slot,
                   approach.len() < 3.25f || g.fear > .1f ? heading(approach)
                                                          : 0.f,
                   dt);
        e.phase = 0;
        continue;
      }
      V d = g.p - e.p;
      bool intakeWatch=divide::active() && !g.localTeam && slot==0 && g.minds[slot].ready;
      if(divide::active()&&(g.localTeam || intakeWatch))
        g.minds[slot].scan=max(0.f,g.minds[slot].scan-dt*2.5f);
      if (hiddenFrom(e.p))
        continue;
      if (g.level) {
        if (!aware(slot, dt))
          continue;
      } else {
        bool field=divide::active()&&(g.localTeam || intakeWatch);
        float sight=field && slot==2?21.f:14.f;
        if(field && crouch && g.alarm<=0)sight*=.55f;
        if(abs(d.y)>1.8f || d.len()>(g.alarm>0?22:sight)||!lineClear(e.p,g.p)){
          if(field && slot!=2 && g.minds[slot].ready && d.len()<48){
            auto &m=g.minds[slot];
            V to=(m.back?m.home:m.end)-e.p;
            if(to.len()<.15f)m.back=!m.back;
            else{
              V q=e.p+to.unit()*(dt*.88f);
              if(valid(q)&&abs(ground(q)-e.p.y)<.08f){
                e.p=q;e.p.y=ground(q);e.phase+=dt*4;faceToward(slot,heading(to),dt);
              }else m.back=!m.back;
            }
          }
          continue;
        }
        if(field){
          faceToward(slot,heading(d),dt);
          auto &raise=g.minds[slot].scan;
          raise=min(1.f,raise+dt*5.5f);
          if(raise<.95f)continue;
        }
      }
      bool special = specialist(int(&e - g.guards));
      bool spitter = special && kind == 1;
      bool marksman = special && kind == 0;
      bool rush = rusher(slot) && !inj.limp && d.len() < 6 && d.len() > 1.1f;
      bool brace = shieldUnit(slot) && !inj.arm;
      if (rush && e.delay > .82f) {
        e.delay -= dt;
        if (e.delay <= .82f)
          soundAt(e.p, 65, .4, .44, 2.4);
        continue;
      }
      if (kind == 1 && d.len() < 9 && e.phase < .001f)
        sound(78, .43f, .53f, -d.unit().dot(X.yaw(g.angle)));
      if (d.len() > (marksman    ? 12.f
                     : spitter   ? 7.f
                     : kind == 1 ? 1.1f
                                 : 3.f)) {
        V pursuit = V{d.x, 0, d.z}.unit();
        // Healthy hunters arc around a target before closing for a bite.
        if (!rush && g.level && kind == 1 && !spitter && !inj.limp &&
            d.len() > 3 && d.len() < 9) {
          V flank = pursuit.yaw(slot % 2 ? .58f : -.58f);
          V probe = e.p + flank * .45f;
          if (valid(probe) && abs(ground(probe) - e.p.y) < .16f)
            pursuit = flank;
        }
        V q =
            e.p + pursuit * (dt * (rush        ? 6.35f
                                   : brace     ? .82f
                                   : inj.limp  ? .55f
                                   : kind == 1 ? (g.level == 2 && used() ? 1.1f
                                                  : d.len() < 4          ? 3.8f
                                                                         : 2.5f)
                                               : 1.3f));
        if (valid(q) && abs(ground(q) - e.p.y) < .08f) {
          e.p = q;
          e.p.y = ground(q);
          e.phase += dt * (kind == 1 ? 10 : 6);
        }
      }
      if ((g.level || (divide::active()&&g.localTeam)) && kind == 0 && !brace && !marksman && !inj.limp &&
          d.len() <= 3 && e.delay > .55f) {
        V side = V{d.z, 0, -d.x}.unit() * (slot % 2 ? 1.f : -1.f);
        V next = e.p + side * (dt * 1.45f);
        if (valid(next) && abs(ground(next) - e.p.y) < .11f) {
          e.p = next;
          e.p.y = ground(next);
          e.phase += dt * 6;
        }
      }
      if (g.level && marksman && !inj.limp && d.len() < 5 && e.delay > .65f) {
        V retreat = e.p - V{d.x, 0, d.z}.unit() * (dt * 1.2f);
        if (valid(retreat) && abs(ground(retreat) - e.p.y) < .08f) {
          e.p = retreat;
          e.p.y = ground(retreat);
          e.phase += dt * 6;
        }
      }
      if (brace && d.len() > 3.3f)
        continue;
      if (kind == 1 && d.len() > (spitter ? 9.f : 1.65f))
        continue;
      if (kind == 0 && e.delay > .42f && e.delay - dt <= .42f) {
        soundAt(e.p + Y * 1.4f, marksman ? 1660 : 802, .18, .18, 3.1);
      }
      if ((e.delay -= dt) <= 0) {
        e.delay = special                     ? 3.2f
                  : inj.arm                   ? 2.8f
                  : kind == 0 && g.level == 5 ? 1.24f
                                              : 1.7f;
        if (spitter) {
          auto origin = e.p + Y * 1.56f;
          projectiles[&e - g.guards] = {origin,
                                        (g.p + Y * 1.23f - origin).unit() * 7.f,
                                        1.52f, 0xffbaff18};
          soundAt(origin, 314, .44, .77);
          continue;
        }
        if (kind == 0 && slideLeft > .07f && slideLeft < .4f) {
          sound(1140, .22, .64, slot % 2 ? .86f : -.86f);
          continue;
        }
        incoming(e.p);
        pad.pulse(3);
        g.hp -= marksman ? 17 : kind == 1 ? 14 : 6;
        sound(110, .18, .66, -d.unit().dot(X.yaw(g.angle)) * .8f);
        if (g.hp <= 0) {
          session = false;
          menu(4);
          return;
        }
      }
    }
    for (int i = 0; i < 4; i++)
      if (g.guards[i].hp > 0)
        stepTrack(i, oldFeet[i], g.guards[i].p);
    for (int i = 0; i < 4; i++)
      guardMotion[i] = (g.guards[i].p - oldFeet[i]).len() > .0001f
                           ? .07f
                           : max(0.f, guardMotion[i] - dt);
  }
  if (reloadTime > 0 && (reloadTime -= dt) <= 0) {
    int count = min(guns[g.weapon].capacity - g.ammo, g.reserve);
    g.reserve -= count;
    g.ammo += count;
    reloadTime = 0;
    sound(260, .09, .6);
  }
  kick = max(0.f, kick - dt * 7);
  hurt = max(0.f, hurt - dt * 2);
  cool -= dt;
  if (!flashPending)
    flash -= dt;
}
