int campaignTest() {
  for(int k=-10;k<=10;k++){
    float run=max(k,0)/10.f, low=max(-k,0)/10.f;
    auto prev=anklePose(0,run,low);
    for(int i=1;i<=2048;i++){
      float t=2*pi*i/2048.f;
      auto p=anklePose(t,run,low), q=anklePose(t-2*pi,run,low);
      if(!(abs(q.travel-p.travel)<.00001f && abs(q.clearance-p.clearance)<.00001f &&
           abs(q.toe-p.toe)<.00001f && abs(prev.travel-p.travel)<.01f &&
           abs(prev.clearance-p.clearance)<.01f && abs(prev.toe-p.toe)<.01f &&
           p.clearance>=0 && p.clearance<1.5f))return 694;
      prev=p;
    }
  }
  {
    powder::SnowVolume snow;
    auto mass=[&](){
      int sum=0;
      for(auto &row:snow.cells)for(auto &column:row)for(auto cell:column){
        if(cell.mass<cell.ice)return -1;
        sum+=cell.mass;
      }
      return sum;
    };
    int initial=mass();
    bool ridge=false;
    for(int j=0;j<12;j++)snow.compact(.5f,.5f,1,0,85);
    for(auto &row:snow.surface)for(float h:row)ridge |= h<0;
    if(!ridge)return 711;
    if(initial!=mass() || snow.compression(.5f,.5f)<.1f ||
       snow.compression(.01f,.01f)!=0)return 710;
  }
  synchronousTest = true;
  for (auto path : {"assets/movies/opening.mp4", "assets/movies/ending.mp4"}) {
    unique_ptr<Movie, decltype(&movieClose)> film(movieOpen(path), movieClose);
    double dt = 0;
    for (int frame = 0; frame < 3; frame++)
      if (!movieNext(film.get(), &dt) || dt <= 0)
        return 277;
  }
  SDL_Init(SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER);
  static Uint16 motors[2]{};
  SDL_VirtualJoystickDesc desc{};
  desc.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
  desc.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
  desc.naxes = SDL_CONTROLLER_AXIS_MAX;
  desc.nbuttons = SDL_CONTROLLER_BUTTON_MAX;
  desc.Rumble = [](void *, Uint16 low, Uint16 high) {
    motors[0] = low;
    motors[1] = high;
    return 0;
  };
  int virtualIndex = SDL_JoystickAttachVirtualEx(&desc);
  if (virtualIndex >= 0)
    pad.handle = SDL_GameControllerOpen(virtualIndex);
  if (!pad.handle)
    return 21;
  auto joy = SDL_GameControllerGetJoystick(pad.handle);
  SDL_JoystickSetVirtualAxis(joy, SDL_CONTROLLER_AXIS_LEFTX, 2000);
  SDL_JoystickUpdate();
  if (pad.move().x != 0)
    return 22;
  SDL_JoystickSetVirtualAxis(joy, SDL_CONTROLLER_AXIS_LEFTX, 30000);
  SDL_JoystickSetVirtualAxis(joy, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 32767);
  SDL_JoystickUpdate();
  if (pad.move().x < .8f || !pad.shot() || pad.shot())
    return 23;
  {
    auto start = g;
    slideRequest = true;
    update(.01f);
    if (!crouch || slideLeft <= 0 || g.p.x <= start.p.x)
      return 228;
    for (int i = 0; i < 50; i++)
      update(.01f);
    if (crouch || slideLeft > 0 || slideRest <= 0)
      return 229;
    g = start;
    resetManeuver();
    bob = stridePose = 0;
  }
  pad.pulse(1);
  if (motors[0] != 9500)
    return 92;
  pad.pulse(3);
  pad.pulse(0);
  if (motors[0] != 62500)
    return 93;
  pad.stop();
  pad.vibration = false;
  pad.pulse(2);
  if (motors[0] != 0)
    return 94;
  pad.vibration = true;
  pad.close();
  SDL_JoystickDetachVirtual(virtualIndex);
  savePath = "test-checkpoint.dat";
  if (eyelid(0, 1, 0) != eyelid(0, 1, 2.7f) ||
      eyelid(75, 1, 0) == eyelid(75, 1, 2.7f))
    return 146;
  if (crtGlass(.03f, 32) || crtGlass(.85f, 32) || crtGlass(.45f, 9) ||
      !crtGlass(.45f, 38))
    return 137;
  score.titleTarget = 0;
  score.target = 1;
  for (int i = 0; i < 120000; i++)
    score.sample();
  if (score.blend < .99f)
    return 138;
  score.target = 0;
  for (int i = 0; i < 500000; i++)
    score.sample();
  if (score.blend > .01f || score.titleMix > .01f)
    return 254;
  short buffer[1024]{};
  mixer.gain = 1;
  mixer.wind = 1;
  mixer.mix(buffer, 512);
  if (!any_of(buffer, buffer + 1024, [](short v) { return v != 0; }))
    return 31;
  if (valid({0, 0, -1}))
    return 32;
  g.p = {-3, 0, -3};
  use();
  for (int i = 0; i < 220; i++)
    update(.01f);
  if (!valid({0, 0, -1}))
    return 33;
  g.p = {4, 0, 17};
  use();
  if (!g.feed)
    return 34;
  for (int i = 0; i < 3; i++) {
    g.p = i == 2 ? V{-2, 3, 21} : V{0, 0, 2};
    g.angle = i == 1 ? .1f : 0;
    playing = i;
    scene();
    overlay();
    for (auto &c : pixels)
      c = SDL_SwapBE32((c << 8) | 255);
    stbi_write_png(("frame" + to_string(i) + ".png").c_str(), W, H, 4, pixels,
                   W * 4);
  }
  g.p = {0, 3, 27};
  g.angle = 0;
  g.look = -.09f;
  scene();
  auto record = [](const char *path) {
    vector<U> out(N);
    for (int i = 0; i < N; i++)
      out[i] = SDL_SwapBE32((pixels[i] << 8) | 255);
    stbi_write_png(path, W, H, 4, out.data(), W * 4);
  };
  record("live.png");
  {
    auto old = g;
    bool tp = thirdPerson, run = playing;
    g = State{};
    divide::start();
    playing = thirdPerson = true;
    auto shoot = [&](V p, float a, float l, const char *name) {
      g.p = p;
      g.p.y = ground(p);
      g.angle = a;
      g.look = l;
      scene();
      record(name);
    };
    shoot(g.p, 0, .22, "divide-start.png");
    {
      auto old=g;
      auto camera=thirdPerson;
      thirdPerson=false;
      g.p=divide::teamHome(0)-Z*2.15f;
      g.angle=g.look=0;
      divide::teamTick(1);
      divide::converse(0);
      crew::tick(.2f);
      if(!crew::speech.revealing() || crew::speech.cursor<1)return 178;
      crew::speech.advance();
      scene();crew::panel();record("operator-talk.png");
      crew::speech.advance();
      if(crew::speech.active())return 179;
      for(int i=0;i<11;++i){
        g.p=divide::teamHome(i)-Z*1.95f;
        divide::teamTick(1);
        if(!divide::valid(divide::teamHome(i)))SDL_Log("Check crew home %d",i);
        scene();
        string name="crew-"+to_string(i)+".png";
        record(name.c_str());
      }
      crew::reset();g=old;thirdPerson=camera;scene();
    }
    {
      float saved=clockTime; bool chase=thirdPerson;
      divide::axesOut=true;
      thirdPerson=false;
      scene();record("axe-view.png");
      auto encounterState=g;
      g.unit(0).ready=true;
      g.unit(0).base=cam+cameraAxis*5-Y*encounter(0)->height;
      Hit target{800,4,unitCenter(*encounter(0)),Z};
      impact(target,500);
      impact(target,500);
      int bursts=0;
      for(auto &c:clouds)if(c.born==clockTime)++bursts;
      if(bursts!=1)return 177;
      g=encounterState;
      clockTime+=.19f;scene();record("robot-burst.png");
      for(auto &c:clouds)c={};
      thirdPerson=chase;clockTime=saved;
      divide::glide=X*4;
      if(divide::skate({},V{},.1f).x<.3f || divide::anchored)return 171;
      if(divide::skate({},Z*2,.1f).len()>.001f || !divide::anchored)return 172;
      divide::axesOut=false;
      if(divide::skate({},Z*2,.1f).z>=0 || divide::anchored)return 173;
      divide::glide={};
      auto before=g;
      g.opened|=divide::picks;
      if(divide::skate({},Z*2,.1f).len()>.001f || !divide::usingAxes())return 804;
      divide::anchored=false;
      int ammoBefore=g.ammo;
      cycleWeapon(-1);
      if(!divide::axesOut)return 805;
      cool=0;
      fire();
      if(!divide::swing || g.ammo!=ammoBefore || divide::strikeSide!=1)return 806;
      cool=0;
      fire(-1);
      if(divide::strikeSide!=-1 || g.ammo!=ammoBefore)return 808;
      divide::AxeStroke stroke;
      stroke.plant(-1,Z);
      if(stroke.advance(.17f).z<=0)return 809;
      stroke.advance(.18f);
      stroke.plant(-1,X);
      if(stroke.advance(.01f).len()>0)return 810;
      stroke.plant(1,X);
      if(stroke.advance(.17f).x<=0)return 811;
      divide::AxeStroke rapid;
      float ascent=0;
      for(int n=0;n<8;n++){
        rapid.plant(n%2?1:-1,Z);
        for(int j=0;j<12;j++)ascent+=rapid.advance(.01f).z*.0127f;
      }
      if(ascent<2.55f || rapid.step(-1)==rapid.step(1))return 815;
      Outfit fit;
      fit.owned[0]=4095;
      for(int hat=2;hat<12;hat++){
        if(!fit.wear(0,0)||!fit.wear(0,hat)||fit.eyewear()!=0)return 812;
        if(!fit.wear(0,1)||fit.worn[0]!=hat||fit.eyewear()!=1)return 813;
        fit.remove(0,1);
        if(fit.eyewear()!=-1||fit.worn[0]!=hat)return 814;
      }
      if(getenv("EVEREST_FIT_CHECK")){
        float angle=g.angle;
        g.angle=0;
        divide::swing=0;
        scene();overlay();record("pick-carry.png");
        divide::swing=.21f;
        scene();record("pick-swing.png");
        divide::swing=0;
        cam=g.p+V{.68f,1.27f,2.3f};
        lens=910; yaw=pi+.29f; pitch=0;
        fill_n(depth,N,0);fill_n(pixels,N,0xff263347);
        Guard pose{g.p};
        guard(pose,0,3,0,false,true);
        record("pick-fit.png");
        g.angle=angle;
      }
      cool=divide::swing=0;
      cycleWeapon(1);
      if(divide::axesOut || g.weapon!=before.weapon)return 807;
      g=before;
      V shelf=divide::depotAt(9)+Y*1.91f;
      g.p=shelf-Z*.9f-Y*1.54f;
      g.vy=-2;
      tryLedge(Z,shelf.y,.9f);
      if(g.grip.mode!=2)return 174;
      jumpBuffer=.1f;
      for(int i=0;i<70 && g.grip.mode;++i)gripTick(0,1.f/60);
      if(g.grip.mode || (g.p-shelf).len()>.01f)return 175;
      g=before;
      V ice{2009,0,289};ice.y=divide::terrainAt(ice);
      if(!divide::iceAt(ice)||snowContact(ice))return 176;
      scene();
    }
    {
      float time=clockTime,cold=g.cold;
      clockTime=94.f;scene();record("clear-pass.png");
      clockTime=19.f;scene();record("storm-pass.png");
      for(auto [level,file]:{pair{.29f,"rime-light.png"},pair{.57f,"rime-medium.png"},pair{.94f,"frozen-pass.png"}}){
        g.cold=level;scene();frost();record(file);
      }
      int weapon=g.weapon; float oldZoom=zoom;
      g.cold=0;zoom=1;
      for(int w:{4,5}){
        g.weapon=w;scene();overlay();
        record(w==5?"sight-rifle.png":"sight-carbine.png");
      }
      zoom=oldZoom;g.weapon=weapon;
      for(int i=0;i<4;i++){
        g.cold=i*.3f;scene();overlay();
        string name="hud-"+to_string(i)+".png";record(name.c_str());
      }
      g.cold=cold;clockTime=time;
    }
    {
      V start=g.p;
      auto saved=g;
      float oldBob=bob;
      for(int j=0;j<165;++j){
        update(.01f,{0,-1});
        if(j%8==0) powder::indexTiles();
      }
      g.look=-.34f;
      scene();
      record("powder-walk.png");
      thirdPerson=false;
      shoot(start,0,-.65f,"snow-track.png");
      for(int j=1;j<=32;++j){
        float z=start.z+j*.1f;
        if(powder::sink(start.x,z)<.6f || min(powder::sink(start.x+.36f,z),powder::sink(start.x-.36f,z))>=0 ||
           powder::sink(start.x+.7f,z)!=0)return 714;
      }
      shoot(start+V{1,0,1.4f},-.87f,-.78f,"snow-bank.png");
      stringstream checkpoint;
      powder::saveTracks(checkpoint);
      powder::clear();
      powder::loadTracks(checkpoint);
      powder::indexTiles();
      float packed=powder::sink(start.x,start.z+1);
      if(packed<.55f)return 715;
      powder::settleWeather(24.f,3.f,true);
      if(powder::sink(start.x,start.z+1)>packed*.45f || powder::coating<.9f)return 716;
      shoot(start,0,-.65f,"snow-refill.png");
      powder::settleWeather(12.f,0,false);
      if(powder::coating>.01f)return 717;
      g=saved;
      bob=oldBob;
      stridePose=0;
      powder::clear();
      auto initial=g;
      int hp=g.hp;
      for(int jump=0;jump<3;jump++){
        jumpBuffer=.14f;
        update(.01f,{},false);
        if(g.vy<=0)return 731;
        for(int frame=0;frame<120 && g.vy!=0;frame++)update(.01f,{},false);
        if(g.hp!=hp || g.vy!=0 || abs(g.p.y-initial.p.y)>.05f)return 732;
      }
      g.p.y+=.04f;
      g.vy=-6.9f;
      update(.01f);
      if(g.hp!=hp || g.vy!=0)return 712;
      g.p.y+=.04f;
      g.vy=-12.f;
      update(.01f);
      if(g.hp!=hp || g.vy!=0)return 713; // high speed alone is harmless
      if(landingDamage(3,false)||landingDamage(10,false)!=100)return 724;
      for(int cm=301;cm<=1000;++cm)
        if(landingDamage(cm*.01f,false)<landingDamage((cm-1)*.01f,false))return 721;
      auto dropTest=[&](float height,bool run){
        g=initial;
        alpine::movement={};
        g.p.y=ground(g.p)+height;
        for(int frame=0;frame<150;++frame){
          update(.01f,{0,run?-1.f:0.f},run);
          if(g.vy==0)break;
        }
        return hp-g.hp;
      };
      if(dropTest(3,false)!=0)return 722;
      int damage=dropTest(4,false);
      if(damage!=landingDamage(4,false)||dropTest(6,false)<=damage)return 723;
      dropTest(4,true);
      if(!alpine::movement.roll || hp-g.hp>=damage)return 719;
      thirdPerson=true;
      for(int frame=0;frame<68;++frame){
        update(.01f,{0,-1},true);
        if(frame==29){
          g.look=-.27f;
          scene();
          record("shoulder-roll.png");
        }
      }
      if(alpine::movement.roll || g.p.z-initial.p.z<1.f)return 720;
      alpine::movement={};
      powder::clear();
      g=initial;
      hurt=0;
      thirdPerson=true;
      g.look=.22f;
    }
    if(!divide::introduction()||!valid(g.p))return 650;
    {
      auto initial = g;
      auto &slide = divide::avalanche;
      for (int i = 0; i < 2; i++) {
        g.p = divide::sites[i * 2] - Z * 51;
        g.p.y = ground(g.p);
        if (!slide.trigger() || slide.advance(.5f))
          return 696;
        V runout=divide::sites[i*2]-Z*74;
        float before=divide::terrainAt(runout);
        int hits = 0;
        for (int j = 0; j < 550; j++) {
          if (j == 214) {
            V here = g.p;
            shoot(here - Z * 4, 0, .28f,
                  i ? "snow-slide.png" : "icefall-slide.png");
            g.p = here;
          }
          hits += slide.advance(1.f / 60);
        }
        if(divide::terrainAt(runout)<before+2.f ||
           divide::runout(runout.x+17,runout.z)!=0)return 718;
        if (hits != 1 || slide.zone != -1 ||
            !(g.ascent.flags & slide.flag(i)) || slide.trigger())
          return 697;
        g.ascent.flags &= ~slide.flag(i);
        if (!slide.trigger())
          return 698;
        g.p.x += 16;
        g.p.y = ground(g.p);
        for (int j = 0; j < 550; j++)
          if (slide.advance(1.f / 60))
            return 699;
      }
      g = initial;
      slide = {};
    }
    {
      auto initial = g;
      for(int region:{0,2}){
        g=initial;
        g.ascent.flags&=~(divide::bit(0)|divide::bit(3));
        g.p=divide::site(region);
        divide::deploy();
        if(g.localTeam!=(region?3:2))return 797;
        g.guards[0].hp=36;
        g.ascent.flags|=divide::bit(region?3:0);
        divide::deploy();
        if(g.guards[0].hp!=36)return 798;
      }
      g=initial;
      for(int d=0;d<11;++d){
        g.p=divide::depotAt(d);
        if(!divide::blocksLocker(g.p) || divide::lockerOpen(d))return 795;
        if(!divide::available(d) && (divide::depotNear()==d || !*divide::lockedDepotHint()))return 796;
      }
      g=initial;
      g.ascent.flags |= divide::radio | divide::bit(3);
      for (int i = 0; i < 3; i++)
        g.ascent.flags |= (64u << i) | (1u << i) | divide::rescued(i);
      for (int d = 0; d < 11; d++) {
        V foot = divide::depotAt(d);
        g.p = foot - Z * .8f;
        float floor = ground(g.p);
        g.p.y = floor;
        if (!valid(g.p) ||
            abs(ground(foot) - foot.y - 1.91f) > .025f) {
          fprintf(stderr, "case %d invalid approach or lid\n", d);
          return 689;
        }
        if (divide::depotNear() != d)
          return 682;
        {
          divide::use();
          if (!divide::lockerOpen(d) || valid(foot))
            return 694;
          divide::lockerHinge[d] = 1;
        }
        auto lookAtSlot = [&](V slot) {
          V v=slot-g.p-Y*1.58f;
          g.angle=atan2(v.x,v.z);
          g.look=atan2(v.y,hypot(v.x,v.z));
        };
        if(d==0){
          bool tp=thirdPerson;
          thirdPerson=false;
          shoot(foot-Z*2.12f,0,-.29f,"locker-stock.png");
          thirdPerson=tp;
          g.p=foot-Z*.8f;
          g.p.y=ground(g.p);
        }
        lookAtSlot(divide::parcelAt(d));
        int before = g.bag[0];
        divide::use();
        divide::tickTake(.4f);
        if (g.bag[0] != before || divide::taking != divide::parcel + d)
          return 683;
        divide::tickTake(.31f);
        if (g.bag[0] <= before || divide::stocked(d))
          return 684;
        if (d >= 9) { divide::use(); continue; }
        for (int j=0;j<6;++j) {
          int id=divide::kitsAt[d][d==0?j:5-j];
          if (id < 0)
            continue;
          if (d==0 && divide::nextPiece(d) != id)
            return 685;
          if (id == 13) {
            bool perspective = thirdPerson;
            thirdPerson = false;
            shoot(foot - Z * 1.48f, 0, -.28f, "locker-display.png");
            thirdPerson = perspective;
            g.p = foot - Z * .8f;
            g.p.y = ground(g.p);
          }
          lookAtSlot(divide::pieceAt(d,id));
          divide::use();
          divide::tickTake(.36f);
          if (divide::taking != divide::clothing + id ||
              g.outfit.has(id / 12, id % 12))
            return 686;
          if (id == 13)
            shoot(foot - Z * 1.38f + X * .55f, 0, -.18f, "locker-full.png");
          if (id == 13)
            shoot(foot - Z * 1.28f, 0, -.46f, "depot-reach.png");
          divide::tickTake(.35f);
          if (!g.outfit.has(id / 12, id % 12))
            return 687;
        }
        {
          divide::use();
          if (divide::lockerOpen(d))
            return 695;
          divide::lockerHinge[d]=0;
        }
      }
      handTime = 0;
      g = initial;
      g.guards[0].hp = 0;
      g.guards[0].p = g.p + Z;
      g.taken = 0;
      action();
      if (divide::taking != divide::firearm || g.taken)
        return 690;
      divide::tickTake(.71f);
      if (!(g.taken & 1) || g.weapon != gunType(0))
        return 691;
      g.bills[0] = 2;
      handTime = 0;
      communityTick(.01f);
      if (divide::taking != divide::wallet || g.bills[0] != 2)
        return 692;
      divide::tickTake(.71f);
      if (g.bills[0] || g.credits != initial.credits + 2)
        return 693;
      handTime=0;
      g=initial;
    }
    V baseCamp = divide::village();
    for(float side:{-1.f,1.f}) {
      float peak=0;
      for(int x=33;x<=56;++x)
        peak=max(peak,divide::terrainAt(baseCamp+X*(side*x))-baseCamp.y);
      if(peak<10)return 671;
    }
    shoot(baseCamp+V{-3,0,-16},-1.01f,.28f,"west-ridge.png");
    g.p = baseCamp + V{12, 0, 17};
    g.vy = 0;
    for (int j = 0; j < 150; ++j)
      divide::move(Z * .1f);
    if (abs(g.p.y - baseCamp.y - 4) > .02f)
      return 665;
    for (int j = 0; j < 75; ++j)
      divide::move(V{.1f, 0, 0});
    if (g.p.x - baseCamp.x < 19 || !divide::sheltered(g.p))
      return 666;
    // Start at the upper landing and reach each service by walking.
    auto walkTo = [&](float x, float z) {
      V target = baseCamp + V{x, 0, z};
      for (int step = 0; step < 300; ++step) {
        V d = target - g.p;
        d.y = 0;
        if (d.len() < .06f)
          return true;
        divide::move(d.unit() * .1f);
      }
      return false;
    };
    if (!walkTo(19.5f, 28) || !walkTo(26, 28) || !walkTo(26, 29) ||
        divide::serviceNear() != 1)
      return 667;
    if (!walkTo(26, 28) || !walkTo(19.5f, 28) || !walkTo(19.5f, 16) ||
        !walkTo(25, 16) || divide::serviceNear() != 2 || divide::sheltered(g.p))
      return 668;
    g.p = baseCamp + V{19.5f, 0, 12};
    if (!walkTo(19.5f, 19) || !walkTo(24, 19) || divide::serviceNear() != 0)
      return 669;
    if (!walkTo(19.5f, 19) || !walkTo(19.5f, 32) ||
        divide::serviceNear() != 3 || !walkTo(19.5f, 36))
      return 670;
    shoot(baseCamp + V{7, 0, 10}, .88f, .24f, "south-arrival.png");
    shoot(baseCamp + V{19, 0, 27}, .82f, 0, "plant-room.png");
    shoot(baseCamp + V{18, 0, 19}, 1.5f, 0, "rental.png");
    shoot(baseCamp + V{17, 4, 31}, 2.05f, 0, "south-lodge.png");
    shoot(baseCamp + V{19, 4, 20}, 2.1f, .12f, "terrace.png");
    shoot(divide::village()+V{-16,0,-7},0,.1f,"anchorage-clinic.png");
    shoot(divide::village()+V{-16,0,1},-.63f,-.09f,"triage.png");
    if (clinic::gain(divide::village()+V{-17,3,5}) <=
        clinic::gain(divide::village()+V{-21,.5f,5})) return 663;
    for(int n=20;n<=164;++n){
      V car=divide::cable(n/184.f);
      if (divide::terrainAt(car)>car.y-1.5f) return 664;
    }
    {
      auto old = g;
      g.p = divide::rescueFoot() + Y * .54f;
      jumpGrab(Z);
      if (g.grip.mode != 1)
        return 672;
      g.angle = 2.6f;
      gripTick(1, .01f);
      if (abs(g.angle - 2.6f) > .001f || abs(divide::bodyYaw()) > .01f)
        return 673;
      jumpBuffer = .1f;
      gripTick(0, .01f);
      if (g.grip.mode || g.vy <= 0)
        return 674;
      ladderCooldown = 0;
      g.p = baseCamp + V{25, 1.18f, 20};
      if (!valid(g.p) || abs(ground(g.p) - baseCamp.y - 1.16f) > .03f)
        return 675;
      g.p = baseCamp + V{16.3f, 0, 23};
      divide::use();
      if (!divide::openLocker())
        return 676;
      divide::doorTurn = 1;
      shoot(baseCamp + V{16.3f, 0, 22}, 0, -.18f, "rental-locker.png");
      divide::doorTurn = 0;
      g.opened |= divide::picks;
      if(!field::available(11))return 801;
      if(divide::cameraClear(baseCamp+V{25,1.20f,19.32f}))return 802;
      for (int k = 3; k <= 7; ++k){
        impact({860+k,16,baseCamp+Y,Z*(-1.f)},1);
        if(!divide::brokenUnit(k))return 803;
      }
      for (int k = 0; k < 3; k++) {
        auto at = baseCamp + divide::unitsAt[k];
        impact({860 + k, 16, at + Y, Z * (-1.f)}, 1);
        if (!divide::brokenUnit(k))
          return 677 + k;
      }
      shoot(baseCamp + V{23, 4, 28}, .13f, .04f, "damaged-lounge.png");
      g = old;
      g.p = baseCamp + V{27, 4, 32};
      divide::use();
      if (g.credits != 1 || g.sales[3] != 1 || !g.dropTime)
        return 680;
      snackTick(1.1f);
      if (g.bag[2] != 1)
        return 681;
      g.p = baseCamp + V{23, 4, 28};
      flash = .09f;
      alpine::raised=1;
      characterBlend.mode=-1;
      shoot(g.p, .13f, .04f, "lounge-flash.png");
      alpine::raised=0;
      flash = 0;
      shoot(g.p, .13f, .04f, "lounge-carry.png");
      g = old;
    }
    V shutter=divide::village()+V{13.2f,4,4};
    if(valid(shutter))return 657;
    for(auto &e:divide::opening){
      if(e.flag==divide::winch){
        g.p=divide::rescueFoot();
        divide::use();
        float startY = g.p.y;
        auto planted = alpine::ladderContact(-1,true);
        g.p.y += .1f;
        auto later = alpine::ladderContact(-1,true);
        if(abs(planted.height-later.height-.1f)>.001f || later.pull>.001f)return 659;
        g.p.y=startY;
        for(int i=0;i<160&&g.grip.mode;i++)gripTick(1,1.f/60);
        if(!divide::rescueDeck(g.p)||!valid(g.p))return 651;
        shoot(g.p,0,0,"rescue-gantry.png");
      }
      g.p=divide::village()+e.offset-Z;
      if(!valid(g.p)||!divide::openingUse())return 652;
      divide::use();
      if(!(g.ascent.flags&e.flag))return 653;
      if(e.flag==divide::winch&&!valid(shutter))return 658;
    }
    for(int trip=0;trip<3;trip++){
      g.p=divide::dock(trip==1);
      divide::use();
      if(!divide::riding())return 654;
      for(int j=0;j<240&&divide::riding();j++){
        divide::advanceCar(.1f);
        if(trip==0&&j==115){
          saveGame();g=State{};restore();
          if(!divide::riding())return 655;
          scene();record("skycar.png");
        }
      }
      if(divide::riding()||divide::introduction()||!valid(g.p)||abs(ground(g.p)-g.p.y)>.1){fprintf(stderr,"Dock %d elevation %f ground %f valid %d\n",trip,g.p.y,ground(g.p),valid(g.p));return 656;}
    }
    if(mesh.size()>4500 || mesh.size()<3600)return 660;
    for(auto &piece:alpine::pieces)
      if(piece.empty() || piece.size()>6000)return 661;
    for(auto &b:divide::freight){
      auto p=divide::dock(true)+V{b.x,0,b.z};
      if(valid(p)||abs(divide::coverTop(p)-p.y-b.h)>.01f)return 662;
    }
    // Inspect the patrol from just inside the entrance, looking across the ladder.
    thirdPerson=false;
    shoot(divide::point(0,0,-17.8f),-1.4f,-.06f,"talus-watch.png");
    thirdPerson=true;
    shoot(divide::point(1, 0, -31), 0, .18, "divide-vault.png");
    shoot(divide::point(0, -6, -5), .68, .16, "divide-intake.png");
    shoot(divide::point(2, -1, 4), -.48, .27, "divide-array.png");
    shoot({2110, 0, 837}, .37, .28, "divide-moraine.png");
    for (int i = 0; i < 3; i++) {
      auto at = [&](float x, float z) {
        V p = divide::point(i, x, z);
        p.y = ground(p);
        return p;
      };
      g.p = divide::lower(i);
      if (!valid(g.p) || !divide::ladderNear(i))
        return 620;
      mountLadder({divide::lower(i), divide::upper(i)});
      for (int n = 0; n < 350 && g.grip.mode; n++)
        gripTick(1, 1.f / 60, 0);
      if (g.grip.mode || !valid(g.p) || abs(ground(g.p) - g.p.y) > .01f)
        return 621;
      V below = at(divide::ladderX[i], -13.35f);
      if (!valid(below) || ground(below) > g.p.y - 10)
        return 622;
      shoot(g.p, 0, -.15f,
            i == 0   ? "service-intake.png"
            : i == 1 ? "service-exchange.png"
                     : "service-array.png");
      if (valid(at(0, 19.6f)) || valid(at(0, -10.8f)))
        return 611;
      float side = i == 1 ? 1 : -1;
      // Jump from the takeoff mark to the opposite landing using the
      // movement controller and gravity, then check the objective console.
      V launch = divide::point(i, i == 2 ? -.5f : -5.f,
                               i == 0   ? -5.5f
                               : i == 1 ? -6.5f
                                        : -1.5f) +
                 Y * 11.5f;
      g.p = launch;
      if (!valid(g.p) || abs(ground(g.p) - g.p.y) > .01f)
        return 623;
      g.vy = 6.85f;
      for (int tick = 0; tick < 48; tick++) {
        divide::move(Z * (4.f / 60));
        g.vy -= 18.f / 60;
        g.p.y += g.vy / 60;
        if (g.vy <= 0 && g.p.y <= ground(g.p)) {
          g.p.y = ground(g.p);
          g.vy = 0;
          break;
        }
      }
      if (g.vy || abs(launch.y - g.p.y) > .02f || g.p.z - launch.z < 2.5f)
        return 624;
      g.p = divide::cache(i) - Z * .7f;
      if (!valid(g.p) || !divide::cacheNear(i) ||
          abs(ground(g.p) - g.p.y) > .02f)
        return 625;
      g.p = at(0, -23);
      for (V dest : {at(0, -15), at(5 * side, -15), at(5 * side, -5),
                     at(-5 * side, 4), at(-5 * side, 12.8), at(-4.4, 12.8)}) {
        V d = dest - g.p;
        d.y = 0;
        // The controller slows on a scramble. Steer until arrival with a
        // bounded time allowance rather than assuming a flat walking speed.
        int steps = int(d.len() * 60) + 10;
        while (steps-- > 0 && d.len() > .02f) {
          divide::move(d.unit() * min(.065f, d.len()));
          d = dest - g.p;
          d.y = 0;
        }
        if ((g.p - dest).len() > .12f)
          return 612 + i;
      }
      if (divide::consoleNear() != i)
        return 616;
      g.ascent.flags |= 9 << i;
      if (divide::operation() != 2 * i)
        return 626;
      shoot(divide::site(i) - Z * 14, 0, .05f,
            i == 0   ? "icefall.png"
            : i == 1 ? "glacier-refuge.png"
                     : "col.png");
      for (int n = i * 2; n < i * 2 + 2; n++) {
        g.p = divide::target(n) - Z;
        if (!divide::reach(n) || !valid(g.p) || abs(ground(g.p) - g.p.y) > .01f)
          return 627;
        g.ascent.flags |= divide::bit(n);
        if (n == 0) {
          g.p = divide::site(0) - Z * 6;
          for (int t = 0; t < 240; t++)
            divide::move(Z * .05f);
          if (g.p.z < divide::site(0).z + 5.8f ||
              abs(g.p.y - divide::site(0).y) > .05f)
            return 628;
          shoot(divide::site(0) - Z * 10, 0, -.1f, "bridge.png");
        }
        if (n == 2 && !divide::sheltered(g.p))
          return 629;
      }
      shoot(divide::camp(i)-Z*10,0,.06f,i==0?"sos.png":i==1?"sos2.png":"sos3.png");
      g.p=divide::camp(i);
      if(!valid(g.p)||divide::partyNear()!=i)return 631;
      for(float side:{-1.f,1.f}){
        V bay=g.p+X*(side*3.8f);
        if(!divide::sheltered(bay)||divide::sheltered(bay-Z*3))return 691;
        if(valid(bay+X*1.5f)||valid(bay+X*(side*1.09f)))return 692;
        for(int step=-8;step<=14;step++)
          if(!valid(bay+Z*(step*.25f)))return 693;
      }
      if(!i){
        auto old=g;
        shoot(g.p-X*3.8f-Z*3,0,.04f,"medical-tunnel.png");
        g=old;
      }
      g.ascent.flags|=divide::rescued(i);
      if(divide::partyNear()!=-1||divide::survivors()!=2*i+2)return 632;
      if (divide::operation() != -1)
        return 630;
      if (!valid(at(0, 19.6f)) || !valid(at(0, -10.8f)))
        return 617;
    }
    // Restoring a previous-generation summit save must not clone the
    // summit team when the player returns to Talus.
    {
      auto legacy = g;
      legacy.ascent.flags |= divide::defence;
      legacy.guards[1].hp = 42;
      ofstream out(savePath, ios::binary);
      out.write("PHRR", 4);
      out.write((char *)&legacy, offsetof(State, teams));
      decltype(visits.mask) mask = 0;
      out.write((char *)&mask, sizeof mask);
      out.close();
      restore();
      if (g.localTeam != 1 || g.guards[1].hp != 42)
        return 646;
      g.p = divide::point(0, 0, -23);
      divide::deploy();
      if (g.localTeam != 0 || g.guards[1].hp != 0 || g.taken != 15)
        return 647;
      g = legacy;
      g.ascent.flags &= ~divide::defence;
    }
    g.guards[1].hp = 27;
    g.injury[1].limp = true;
    g.bills[0] = 3;
    g.taken = 1;
    g.journeySeconds = 632;
    for (int region : {0, 2}) {
      g.p = divide::site(region) - Z * 11;
      divide::deploy();
      if (g.localTeam != (region == 0 ? 2 : 3) || g.guards[1].hp != 75 ||
          g.taken)
        return 640;
      for (auto e : g.guards)
        if (!valid(e.p))
          return 641;
      V cargo =
          divide::site(region) + (region == 0 ? V{-6, 0, -10} : V{-5, 0, -11});
      if (valid(cargo) || !lowWall(cargo) || !valid(cargo + Y * 1.56f))
        return 648;
      g.guards[1].hp = 39 + region;
      shoot(g.p, 0, .05f, region ? "col-watch.png" : "crossing-watch.png");
    }
    g.p = divide::crown() - Z * 21;
    divide::deploy();
    if (!divide::finalReady() || divide::cleared())
      return 633;
    shoot(g.p, 0, .22f, "summit-yard.png");
    for (auto &e : g.guards) {
      if (!valid(e.p))
        return 634;
      e.hp = 0;
    }
    divide::deploy();
    if (!divide::cleared())
      return 635;
    saveGame();
    g = State{};
    restore();
    if (g.localTeam != 1 || g.journeySeconds != 632)
      return 642;
    g.p = divide::point(0, 0, -23);
    divide::deploy();
    if (g.localTeam || g.guards[1].hp != 27 || !g.injury[1].limp ||
        g.bills[0] != 3 || g.taken != 1 || !divide::cleared())
      return 643;
    for (int region : {2, 0}) {
      g.p = divide::site(region) - Z * 11;
      divide::deploy();
      if (g.guards[1].hp != 39 + region)
        return 644;
    }
    g.p = divide::crown() - Z * 21;
    divide::deploy();
    if (!divide::cleared() || g.guards[0].hp)
      return 645;
    g.guards[0].hp = 75;
    for (int sign : {-1, 1}) {
      g.p = divide::switchBox(sign) - Z;
      if (!valid(g.p) || divide::nearCut() != sign || divide::cleared())
        return 636;
      g.ascent.flags |= sign < 0 ? divide::westCut : divide::eastCut;
    }
    g.p = divide::ladderFoot();
    if (!valid(g.p) || !divide::cleared() || !divide::atLadder() ||
        divide::atPeak())
      return 637;
    mountLadder({divide::ladderFoot(), divide::roof()});
    for (int tick = 0; tick < 200 && g.grip.mode; tick++)
      gripTick(1, 1.f / 60);
    if (g.grip.mode || abs(ground(g.p) - g.p.y) > .01f)
      return 638;
    for (int k = 0; k < 60; k++)
      divide::move(Z * .06f);
    if (!divide::atPeak())
      return 639;
    shoot(g.p, 0, .1f, "summit-radio.png");
    int previousScreen = screen;
    playing = false;
    screen = 3;
    overlay();
    record("summit-report.png");
    screen = previousScreen;
    g = old;
    thirdPerson = tp;
    playing = run;
  }
  {
    using namespace range3d;
    auto before = g;
    bool run = playing, view = thirdPerson;
    playing = true;
    thirdPerson = false;
    g = State{};
    auto photo = [&](V p, float yaw, const char *filename) {
      g.p = p;
      g.p.y = floorY(p);
      g.angle = yaw;
      g.look = .05f;
      scene();
      record(filename);
    };
    photo(sitePoint(0, 8, -21), -.4f, "base-exterior.png");
    photo(sitePoint(0, 0, -9), 0, "start-valley.png");
    photo(sitePoint(0, 0, 1), -.51, "lodge.png");
    photo(sitePoint(1, -10, -13), .51, "railhead.png");
    photo(sitePoint(2, 10, -15), -.41, "glacier-lab.png");
    photo(sitePoint(1, 0, 1), .55f, "freight-floor.png");
    photo(sitePoint(2, 0, 1), .62f, "ice-lab-core.png");
    photo(sitePoint(1, 203, 54), pi * .5, "icefield.png");
    if (validAt({180, 100, centre}) || pages.size() > 200)
      return 511;
    for (int i = 0; i < 3; i++) {
      g.p = sitePoint(i, -3, 4.3);
      if (!range3d::panel() || !valid(g.p) || outside(g.p))
        return 512 + i;
      g.ascent.flags |= 1 << i;
    }
    for (int line : {1, 2, -2, -1}) {
      g.p = stop(line > 0 ? line - 1 : -line);
      g.angle = line > 0 ? pi * .5f : -pi * .5f;
      range3d::interact();
      if (line == 1) {
        for (int k = 0; k < 120; k++)
          range3d::tick(.1f);
        g.look = -.27f;
        scene();
        record("gondola.png");
      }
      if (g.ascent.riding != line)
        return 515;
      for (int j = 0; j < 245; j++)
        range3d::tick(.1f);
      if (g.ascent.riding || nearest(g.p.x) != (line > 0 ? line : -line - 1))
        return 516;
    }
    g.p = {297, 0, centre};
    g.p.x -= cliff(g.p.x, centre) + 1;
    g.p.y = floorY(g.p);
    range3d::interact();
    if (g.grip.mode != 4)
      return 517;
    for (int j = 0; j < 750 && g.grip.mode; j++)
      gripTick(1, .01f);
    if (g.grip.mode || !valid(g.p) || abs(g.p.y - ground(g.p)) > .1)
      return 518;
    // The former rear wall is now a two-way connection to the campaign.
    g.ascent.flags = 16;
    if (valid({0, 0, -46}))
      return 519;
    g.ascent.flags |= 7;
    g.p = {0, 0, -55};
    for (int i = 0; i < 350; i++)
      walkAxis(Z * .1f);
    if (g.p.z < -20.1f)
      return 520;
    for (int i = 0; i < 350; i++)
      walkAxis(Z * -.1f);
    if (g.p.z > -54.9f)
      return 521;
    for (float w : {-39.f, 54.f}) {
      g.p = {180, 0, centre + w};
      g.p.y = floorY(g.p);
      for (int i = 0; i < 750; i++) {
        walkAxis(X * .1f);
        g.p.y = ground(g.p);
      }
      if (g.p.x < 254)
        return 522;
    }
    g.level = 1;
    g.p = {ridge::start + .2f, ridge::datum(), ridge::axis()};
    ridge::tick(.01);
    if (!g.ascent.remote || !valid(g.p))
      return 523;
    g.p = range3d::origin(1) + V{5, 0, -2.8};
    range3d::interact();
    if (g.ascent.remote || !valid(g.p))
      return 524;
    g = before;
    playing = run;
    thirdPerson = view;
  }
  {
    auto prior = g;
    bool view = thirdPerson, run = playing;
    playing = thirdPerson = true;
    for (auto f : khumbu::spurs) {
      g = State{};
      g.level = f.level;
      g.p = khumbu::anchor(f.z) - X * .9f;
      g.angle = pi * .5f;
      if (!valid(g.p) || !khumbu::nearIce())
        return 410 + f.level;
      action();
      if (g.grip.mode != 4)
        return 420 + f.level;
      for (int i = 0; i < 800 && g.grip.mode; i++) {
        gripTick(1, .01f, i < 25 ? .5f : 0);
        if (i == 140 && f.level == 3) {
          scene();
          record("axe-ascent.png");
        }
      }
      if (g.grip.mode || !valid(g.p) || abs(g.p.y - ground(g.p)) > .02f)
        return 430 + f.level;
      thirdPerson = false;
      g.angle = -.94f;
      g.look = .21f;
      scene();
      record(("everest" + to_string(f.level) + ".png").c_str());
      // Walk from the ice shelf all the way onto the glacier.
      g.p = khumbu::anchor(f.z) + X * .92f + Y * f.rise;
      for (int j = 0; g.p.x < ridge::start + 2; j++) {
        if (j > 1000)
          return 440 + f.level;
        walkAxis(X * .1f);
        g.p.y = ground(g.p);
      }
      if (!ridge::indoors(g.p) || outside(g.p))
        return 450 + f.level;
      for (int i = 0; i < ridge::legs(); i++) {
        float x = ridge::fissure(i);
        V rim{x + 2, 0, f.z};
        rim.y = ridge::height(rim.x, rim.z);
        if (ground(rim) > rim.y - 18)
          return 460;
        rim.z += ridge::side(i) * 8;
        if (abs(ground(rim) - ridge::height(rim.x, rim.z)) > .01f)
          return 461;
        g.p = {ridge::lip(i) - 1, 0, f.z};
        g.p.y = ground(g.p);
        action();
        if (g.grip.mode != 4)
          return 462;
        for (int t = 0; t < 500 && g.grip.mode; t++)
          gripTick(1, .01f);
        if (g.grip.mode || !valid(g.p) || abs(ground(g.p) - g.p.y) > .01f)
          return 463;
      }
      g.p = ridge::console(ridge::legs()) -
            Z * (ridge::side(ridge::legs()) * 1.2f);
      if (!valid(g.p) || !ridge::summitRadio() || !ridge::atConsole() ||
          abs(ground(g.p) + ridge::origin() - 8848.75f) > .1f)
        return 464;
      if (f.level == 1) {
        auto viewAt = [&](float x, float w, float angle, float look,
                          const char *name) {
          g.p = {x, ridge::height(x, f.z + w), f.z + w};
          g.angle = angle;
          g.look = look;
          scene();
          record(name);
        };
        viewAt(100, 16, -2.18f, .11f, "refuge.png");
        viewAt(89.5f, 4, 0, .025f, "observatory.png");
        for (int j = 0; j < 38; j++) {
          walkAxis(Z * .1f);
        }
        if (!ridge::indoors(g.p) || ridge::cross(g.p) < 7.6f || outside(g.p))
          return 468;
        viewAt(82, 0, .85f, -.08f, "radio.png");
        viewAt(138, 7, pi * .5f, .04f, "serac.png");
        viewAt(311, 0, pi * .5f, .22f, "slide.png");
        auto oldSlide = ridge::slide;
        auto oldNotice = notice;
        float oldHurt = hurt;
        g.p = {ridge::station(0) + 257, 0, f.z};
        g.p.y = ground(g.p);
        int life = g.hp;
        ridge::tick(.01f);
        if (!ridge::warning() || g.hp != life)
          return 465;
        for (int j = 0; j < 515; j++)
          ridge::tick(.01f);
        scene();
        record("avalanche.png");
        for (int j = 0; j < 55; j++)
          ridge::tick(.01f);
        if (g.hp != life - 32)
          return 466;
        g.p = {ridge::fissure(0) + 2, 0, f.z};
        g.p.y = ground(g.p);
        ridge::tick(.01f);
        if (!valid(g.p) || g.hp != life - 56 || g.p.x > ridge::start + 1)
          return 467;
        ridge::slide = oldSlide;
        notice = oldNotice;
        hurt = oldHurt;
      }
      thirdPerson = true;
    }
    g = prior;
    thirdPerson = view;
    playing = run;
  }
  if (navigation::steer({0, 0, -18}, {0, 0, -15}).z <= 0)
    return 301;
  for (auto &r : landings) {
    float halfway = r.at({r.x, 0, r.z + r.d * .5f});
    if (abs(halfway - (r.low + r.high) * .5f) > .001f)
      return 302;
  }
  {
    auto old = g;
    bool before = playing;
    for (auto &h : hall::plans) {
      g = State{};
      g.level = h.sector;
      g.p = hall::point(h, 6, 0, -3);
      if (!hall::panel() || !valid(g.p))
        return 281;
      action();
      for (int j = 0; j < 220; j++)
        hall::move(.01f);
      if (abs(g.p.y - hall::center(h).y - hall::rise) > .02f)
        return 282;
      action();
      for (int j = 0; j < 220; j++)
        hall::move(.01f);
      if (abs(g.p.y - hall::center(h).y) > .02f)
        return 283;
      Ladder l;
      g.p = hall::point(h, 8, 0, 3.93);
      if (!ladderNear(l) || !valid(l.top) ||
          abs(ground(l.top) - l.top.y) > .02f)
        return 284;
      for (int j = 0; j < 180; j++) {
        V step = hall::point(h, 14, 0, -4.5f + j * .05f);
        step.y = hall::deck(step);
        if (!valid(step))
          return 285;
      }
      g.p = hall::point(h, 1, 0, -.5);
      g.angle = h.side * pi * .5f;
      g.look = .21f;
      scene();
      record(("entry" + to_string(h.sector) + ".png").c_str());
      if (h.sector == 6)
        record("weather-atrium.png");
      g.p = hall::point(h, 3.9, hall::rise, .9);
      g.look = h.sector == 6 ? .52f : -.25f;
      scene();
      record(("gallery" + to_string(h.sector) + ".png").c_str());
      g.p = hall::rack(h);
      // Walk each new extension out from the original balcony.
      for (int j = 0; j <= 80; j++) {
        float t = j / 80.f;
        V q{};
        switch (h.sector) {
        case 1:
          q = {15 + 5 * t, 0, 4.8};
          break;
        case 2: {
          float a = (t - .5f) * pi;
          q = {9 + 3.2f * cos(a), 0, 3.2f * sin(a)};
          break;
        }
        case 6:
          q = {9, 0, 4.8f - t};
          break;
        case 7:
          q = {10, 0, 5 - 10 * t};
          break;
        default:
          q = {11 + 7 * t, 0, -7.4};
          break;
        }
        V pos = hall::point(h, q.x, hall::rise, q.z);
        if (!valid(pos) || abs(hall::deck(pos) - pos.y) > .02f)
          return 291;
      }
      action();
      if (g.weapon != h.gun || !g.hallTaken)
        return 286;
    }
    g = old;
    playing = before;
    drawTime = noticeTime = 0;
  }
  {
    auto prior = playing;
    int tab = screen;
    noticeTime = 0;
    playing = false;
    screen = 0;
    overlay();
    record("main-menu.png");
    screen = tab;
    playing = prior;
  }
  auto previous = g;
  g = State{};
  noticeTime = 0;
  scene();
  overlay();
  record("dock.png");
  {
    auto saved = g;
    g.p = {0, 0, -20};
    g.angle = 0;
    g.look = .54f;
    scene();
    record("hoist.png");
    g = saved;
  }
  {
    auto old = g;
    for (auto &e : encounters) {
      g = State{};
      if (e.level == -1)
        divide::start();
      else
        g.level = e.level;
      V base = originOf(e);
      if (!valid(base)) {
        fprintf(stderr, "blocked %s %.2f %.2f %.2f\n", e.name, base.x, base.y,
                base.z);
        return 245;
      }
      if (e.level == -1 || e.frame == Mother || e.frame == Carrier ||
          e.frame == Strider || e.frame == Jet) {
        g.p = base - Z * (e.frame == Strider ? 2.95f : 4.7f);
        g.p.y = ground(g.p);
        V d = unitCenter(e) - g.p - Y * 1.57f;
        g.angle = 0;
        g.look = atan2(d.y, d.z);
        scene();
        record((string(e.name) + ".png").c_str());
        if (e.frame == Mother && !targeting.seen[Targeting::extra + e.slot])
          return 246;
      }
      auto i = Targeting::extra + e.slot;
      if (!targeting.hostile(i))
        return 241;
      impact({800 + e.slot, 0, unitCenter(e), Y}, 300);
      if (targeting.hostile(i))
        return 242;
    }
    g = old;
    targeting = {};
    noticeTime = 0;
    for (auto &d : drops)
      d = {};
    for (auto &s : shards)
      s.life = 0;
    g.p = {10, 0, -19.3f};
    for (int i = 0; i < 200; ++i) {
      walkAxis(Z * .04f);
      g.p.y = ground(g.p);
    }
    if (abs(g.p.y - 3.24f) > .01f)
      return 243;
    g.angle = 1.88f;
    g.look = -.28f;
    scene();
    record("customs.png");
    for (auto &span : landings) {
      g.level = span.level;
      V p{span.x + span.w * .5f, span.low, span.z + span.d * .5f};
      p.y = span.at(p);
      if (!valid(p) || abs(ground(p) - p.y) > .01f) {
        fprintf(stderr, "deck %d at %.1f %.1f\n", g.level, p.x, p.z);
        return 247;
      }
    }
    g = old;
    g.p = {17.25f, 0, -11};
    if (!valid(g.p) || ground(g.p) != 0 || !slabBlocks(g.p + Y * 2.98f))
      return 244;
    g = old;
  }
  {
    auto saved = g;
    g.p = tapeSite();
    update(.01f);
    if (tapeCount() != 1)
      return 225;
    scene();
    overlay();
    record("dispatch.png");
    g = saved;
    newsTime = 0;
  }
  noticeTime = 0;
  scene();
  overlay();
  record("plaza.png");
  {
    auto before = g;
    bool run = playing;
    playing = thirdPerson = true;
    g.p = {-1.25f, 0, -13};
    scene();
    overlay();
    record("third.png");
    V beforeCam = cam, beforeAim = cameraAxis;
    g.p.y += 1.24f;
    scene();
    if (!chasing || (cam - beforeCam - Y * 1.24f).len() > .08f)
      return 288;
    g.p.y -= 1.24f;
    scene();
    auto keep = shotFaces;
    shotFaces.clear();
    if (!clearShot({10, 2, -10}))
      return 289;
    shotFaces.push_back({{-5, 0, -12}, {5, 0, -12}, {0, 6, -12}, 0, 7});
    auto clipped = traceShoulder({100, 0, {-1, 1.5, -8}, Y});
    if (clipped.target != 0 || abs(clipped.p.z + 12) > .01f)
      return 290;
    shotFaces = std::move(keep);
    auto stable = [&]() {
      return (cam - beforeCam).len() < .001f &&
             (cameraAxis - beforeAim).len() < .001f;
    };
    g.sip = 1.13f;
    scene();
    if (!chasing || !stable())
      return 233;
    record("drink-third.png");
    g.sip = 0;
    handTime = .52f;
    typing = true;
    scene();
    if (!chasing || !stable())
      return 234;
    typing = false;
    scene();
    if (!stable())
      return 237;
    typing = true;
    hacking = true;
    scene();
    if (!stable())
      return 238;
    hacking = false;
    record("use-third.png");
    handTime = 0;
    typing = false;
    g.bills[0] = 3;
    g.guards[0].p = g.p + Z * 1.85f + X * .79f;
    g.guards[0].hp = 0;
    g.guards[0].fall = 1;
    g.look = -.5f;
    scene();
    record("credits.png");
    g.look = 0;
    g.bills[0] = 0;
    g.guards[0] = before.guards[0];
    scene();
    if (!chasing)
      return 212;
    g.p.z = -10;
    if (!takeCover() || !hiddenFrom(g.p + Z * 3) || hiddenFrom(g.p - Z * 3))
      return 213;
    scene();
    overlay();
    record("cover.png");
    detachCover();
    g.p = {1, 0, 6};
    g.guards[0].p = {1.6, 0, 10};
    g.guards[1].p = {.51, 0, 11};
    scene();
    cool = 0;
    arcCaster();
    if (arcs != 2 || g.guards[0].hp != 27 || g.guards[1].hp != 35)
      return 215;
    scene();
    overlay();
    record("arc.png");
    cool = 0;
    arcCaster();
    if (g.guards[0].hp != 27)
      return 216;
    impact({102, 0, targeting.center(0), Y});
    finishTick(0, .18f);
    if (g.bodies[0].active || g.finish[0].joint != 2)
      return 217;
    finishTick(0, .18f);
    if (!g.bodies[0].active)
      return 218;
    arcs = 0;
    cool = 0;
    playing = run;
    thirdPerson = false;
    g = before;
    scene();
  }
  field::survey();
  if (!g.survey[0])
    return 180;
  field::district = 0;
  field::draw();
  record("survey.png");
  field::page = 1;
  field::draw();
  record("inventory.png");
  {
    auto old = g;
    field::page = 2;
    field::draw();
    record("gear.png");
    {
      auto savedCam=cam;
      float oldYaw=yaw,oldPitch=pitch,oldLens=lens;
      cam={0,1.663f,-1.2f};
      yaw=pitch=0;
      lens=1110;
      fill_n(depth,N,0);
      fill_n(pixels,N,0xff263347);
      alpine::showcase(pi+.36f);
      record("mira-profile.png");
      if (getenv("EVEREST_FIT_CHECK")) {
        auto saved = g.outfit;
        for(int hat=-1;hat<12;++hat){
          g.outfit.worn[0]=hat;
          g.outfit.lenses=hat>=2 ? 1+hat%2 : 0;
          g.outfit.owned[0]|=3;
          fill_n(depth,N,0);fill_n(pixels,N,0xff263347);
          alpine::showcase(pi+.29f);
          if(hat==2){
            record("knit-front.png");
            for(int j=0;j<2;j++){
              fill_n(depth,N,0);fill_n(pixels,N,0xff263347);
              alpine::showcase(pi+.18f+(j?1.57f:.9f));
              record(j?"knit-side.png":"knit-angle.png");
            }
            fill_n(depth,N,0);fill_n(pixels,N,0xff263347);
            alpine::showcase(pi+.29f);
          }
          string filename="hat-"+to_string(hat+1)+".png";
          record(filename.c_str());
        }
        g.outfit.worn[0]=-1;
        g.outfit.lenses=0;
        for(int side=0;side<5;side++){
          fill_n(depth,N,0);
          fill_n(pixels,N,0xff263347);
          alpine::showcase(pi+(side-2)*.7f+.18f);
          string file="portrait-"+to_string(side)+".png";
          record(file.c_str());
        }
        cam={0,.92f,-3};
        lens=620;
        for(int i=-1;i<12;++i){
          for(auto &slot:g.outfit.worn)slot=i;
          for(int side=0;side<4;++side){
            fill_n(depth,N,0);
            fill_n(pixels,N,0xff53647a);
            alpine::showcase(pi+side*pi/2);
            string file="fit-"+to_string(i+1)+"-"+to_string(side)+".png";
            record(file.c_str());
          }
        }
        g.outfit=saved;
      }
      cam=savedCam;
      yaw=oldYaw; pitch=oldPitch; lens=oldLens;
    }
    for (int hat : {2, 10}) {
      g.outfit.worn[0] = hat;
      field::draw();
      record(hat == 2 ? "knit.png" : "hood.png");
    }
    g.outfit.worn[0] = -1;
    if (g.outfit.wear(1, 7))
      return 248;
    for (auto &m : g.outfit.owned)
      m = 4095;
    field::row = 1;
    field::grid = true;
    field::cell = 3;
    field::key(SDLK_RETURN);
    if (g.outfit.worn[1] != 3)
      return 249;
    field::draw();
    record("collection.png");
    saveGame();
    g.outfit = {};
    restore();
    if (g.outfit.worn[1] != 3 || !g.outfit.has(4, 11))
      return 252;
    field::page = 1;
    field::cursor = 5;
    g.bag[2] = 12;
    field::draw();
    record("snacks.png");
    g = old;
    field::row = field::cursor = 0;
  }
  field::page = 3;
  scene();
  field::draw();
  record("journal.png");
  field::page = 0;
  float originalTime = clockTime;
  for (int i = 0; i < 10; i++) {
    g.level = i;
    g.p = kiosk() - Z * 1.35f;
    if (i)
      g.p.y = section(g.p.z).y;
    if (!valid(g.p) || !shopping())
      return 170 + i;
  }
  g.level = 0;
  clockTime = 6.5f;
  if (channel() != 150)
    return 165;
  clockTime = 8;
  if (channel() != 152)
    return 166;
  clockTime = 9;
  if (channel() < 176 || channel() > 183)
    return 167;
  clockTime = originalTime;
  g.p = kiosk() - Z * 1.4f;
  g.hp = 45;
  if (!shopping() || !valid(g.p))
    return 161;
  action();
  if (g.sold || remainingStock() != 29 || g.hp != 45 || g.credits != 1 ||
      !g.dropTime)
    return 162;
  snackTick(1);
  if (g.bag[0] != 1)
    return 183;
  field::page = 1;
  field::cursor = 3;
  field::draw();
  record("bag.png");
  field::key(SDLK_RETURN);
  if (!g.sip || g.bag[0])
    return 184;
  snackTick(.65f);
  scene();
  record("can.png");
  snackTick(.75f);
  scene();
  record("sip.png");
  snackTick(1);
  if (g.hp != 65 || g.sip)
    return 185;
  field::page = 0;
  {
    auto old = g;
    g.credits = 31;
    for (int j = 0; j < 29; j++) {
      action();
      snackTick(1);
    }
    if (!g.sold || g.credits != 2 || g.bag[0] != 29)
      return 230;
    action();
    if (g.dropTime || g.credits != 2)
      return 231;
    g = old;
  }
  g.p = kiosk() - Z * 1.15f - X;
  if (!handset())
    return 181;
  action();
  if (!(g.survey[0] & callLogged))
    return 182;
  {
    auto old = g;
    bool prior = playing;
    g.survey[0] |= tapeFlag;
    action();
    if (screen != 9 || playing)
      return 274;
    while (dispatch::dial > 17)
      dispatch::key(SDLK_LEFT);
    dispatch::key(SDLK_RETURN);
    if (!(g.survey[0] & dispatch::sent) || g.credits != old.credits + 2)
      return 275;
    action();
    if (g.credits != old.credits + 2)
      return 276;
    playing = prior;
    g = old;
  }
  auto panel = displayPanel(0);
  g.p = kiosk() - Z * 2.1f;
  g.angle = 0;
  g.look = .51f;
  scene();
  if (target.target != 600 || target.t != channel())
    return 202;
  impact({0, 4, panel.origin - X * .03f, Z});
  if (g.blackout)
    return 198;
  impact({600, channel(), panel.origin + X * .375f + Y * .81f, Z});
  if (channel() != 154 || channel(1) == 155 ||
      abs(int(g.glassHit[0].x) - 32) > 1 || abs(int(g.glassHit[0].y) - 32) > 1)
    return 163;
  scene();
  record("broken-display.png");
  if (target.target != 600 || target.t != 154)
    return 199;
  g.level = 3;
  g.transit = 5;
  if (channel(1) != 151 || channel() != 154)
    return 200;
  impact({601, 151, displayPanel(1).origin, Z});
  if (channel(1) != 155)
    return 201;
  g = State{};
  noticeTime = 0;
  g.p = {1, 0, 1};
  g.angle = .56f;
  scene();
  if (target.target != 50)
    return 35;
  fire();
  if (!concealed({1, 1.5f, 2}, {1, 1.5f, 9}))
    return 36;
  kick = flash = cool = 0;
  g.angle = .19f;
  g.lamp = 1;
  scene();
  record("steam.png");
  g = previous;
  scene();
  if (target.target != 11)
    return 5;
  fire();
  kick = flash = 0;
  scene();
  record("broken.png");
  if (g.damage != 1)
    return 6;
  savePath = "test-checkpoint.dat";
  g.p = {0, 3, 28};
  action();
  handTime = 0;
  g = State{};
  restore();
  if (g.stage != 1 || g.damage != 1)
    return 9;
  g.p = {0, 3, 27};
  for (int i = 0; i < 2; i++) {
    g.look = i ? -.56f : -.38f;
    kick = cool = 0;
    scene();
    if (target.target != 12 + i)
      return 24 + i;
    fire();
  }
  if (g.damage != 7)
    return 26;
  g.p = {0, 3, 33};
  action();
  if (g.stage != 2)
    return 2;
  for (int i = 0; i < 300; i++)
    update(.01f);
  if (g.stage != 3 || abs(g.p.y - 7) > .01f)
    return 10;
  filesystem::remove(savePath);
  action();
  for (int i = 0; i < 300; ++i)
    update(.01f);
  if (g.stage != 1 || g.lift != 3 || !valid({0, 3, 31.8f}))
    return 215;
  action();
  for (int i = 0; i < 300; ++i)
    update(.01f);
  if (g.stage != 3 || g.lift != 7)
    return 216;
  g.p = {0, 7, 45};
  action();
  auto travel = [&]() {
    if (g.transit != 1 || valid(threshold()))
      return false;
    for (int i = 0; i < 165; i++)
      transferTick(.01f);
    if (!valid(threshold()))
      return false;
    g.p = threshold() + V{.4, 0, 3};
    int level = g.level;
    if (tension())
      return false;
    if (!level) {
      g.angle = 0;
      g.look = 0;
      handTime = 0;
      scene();
      overlay();
      record("airlock.png");
    }
    transferTick(.01f);
    if (g.transit != 2 || !prepared)
      return false;
    saveGame();
    restore();

    for (int i = 0; i < 225; i++)
      transferTick(.01f);
    if (level == 8 && g.cave.active) {

      scene();
      overlay();
      record("black-ice.png");
      if (!targeting.seen[Targeting::extra + 3])
        return false;
      for (int n = 0; n < 4; n++) {
        impact({803, 250, g.cave.beast + Y, Z}, 160);
        if (n == 3)
          break;
        for (int j = 0; j < 410; j++)
          beastTick(.01f);
        g.p = {100, n * hollow::rise, 14.f * (n + 1) - .66f};
        g.vy = 0;
        if (!iceWall())
          return false;
        action();
        for (int j = 0; j < 180 && g.grip.mode; j++)
          gripTick(1, .01f);
        if (g.grip.mode || hollow::shelf(g.p.z) != n + 1)
          return false;
      }
      g.p = {100, hollow::rise * 3, 54};
      if (!hollow::exitNear())
        return false;
      action();
      transferTick(.01f);
    }
    if (g.level != following(level) || abs(g.p.z + 3) > .01 ||
        abs(g.p.x - .4f) > .01 || g.transit != 3)
      return false;
    if (!level) {
      for (int j = 0; j < 104; j++)
        transferTick(.01f);
      scene();
      overlay();
      record("arrival.png");
    }
    for (int i = 0; i < 170; i++)
      transferTick(.01f);
    return valid({0, 0, 0}) && !cut;
  };
  if (!travel())
    return 128;
  if (g.level != 1)
    return 3;
  if (!returnPanel())
    return 217;
  g.sales[0] = 13;
  action();
  saveGame();
  restore();
  for (int j = 0; j < 400; ++j)
    transferTick(.01f);
  if (g.level || !valid(threshold()) || g.stage != 3)
    return 218;
  g.p = {0, 7, 45};
  transferTick(.01f);
  handTime = 0;
  action();
  if (!travel() || g.sales[0] != 13)
    return 219;
  g.sales[0] = 0;
  if (pad.key(SDL_CONTROLLER_BUTTON_A, true) != SDLK_SPACE ||
      pad.key(SDL_CONTROLLER_BUTTON_Y, true) != SDLK_e ||
      !sony(SDL_CONTROLLER_TYPE_PS5) || sony(SDL_CONTROLLER_TYPE_XBOXONE))
    return 61;
  for (int level : campaign) {
    if (g.level != level)
      return 62;
    {
      auto saved = g;
      bool found = false;
      for (auto &b : islands)
        if (serviceFace(b)) {
          Ladder l = serviceLadder(b);
          g.p = l.bottom;
          if (!ladderNear(l))
            continue;
          found = true;
          mountLadder(l);
          for (int j = 0; j < 220 && g.grip.mode; j++) {
            gripTick(1, .01f);
            if (level == 1 && j == 34) {
              bool was = thirdPerson;
              for (bool view : {false, true}) {
                thirdPerson = view;
                scene();
                record(view ? "ladder-third.png" : "ladder.png");
              }
              thirdPerson = was;
            }
          }
          if ((g.p - l.top).len() > .01f)
            return 220;
          mountLadder(l);
          for (int j = 0; j < 220 && g.grip.mode; j++)
            gripTick(-1, .01f);
          if ((g.p - l.bottom).len() > .01f)
            return 221;
          if (level == 1) {
            g.p = l.bottom + Z * .16f;
            g.p.y = l.top.y - 1.56f;
            g.vy = -1;
            walkAxis(Z * .05f);
            if (g.grip.mode != 2)
              return 222;
            V held = g.p;
            for (int j = 0; j < 10; j++)
              gripTick(0, .01f, 1);
            if ((g.p - held).len() < .08f)
              return 253;
            jumpBuffer = .1f;
            for (int j = 0; j < 50 && g.grip.mode; j++)
              gripTick(0, .01f);
            if (g.grip.mode || abs(g.p.y - l.top.y) > .01f)
              return 223;
          }
          break;
        }
      if (!found) {
        fprintf(stderr, "no ladder %d\n", level);
        return 224;
      }
      g = saved;
    }
    if (level == 4 || level == 5) {
      auto before = g;
      auto preview = [&](V p, float angle, float pitch, const char *name) {
        g.p = p;
        g.angle = angle;
        g.look = pitch;
        scene();
        record(name);
      };
      if (level == 4) {
        preview({-18.1, -10, 87.4}, -.71f, .19f, "bottling.png");
        g.p = {-19, -10, 89.36f};
        action();
        if (!(g.survey[4] & lineStopped))
          return 235;
        handTime = 0;
        for (float z : {88.f, 101.f})
          for (float x = -14; x > -23; x -= .1f)
            if (!valid({x, -10, z}))
              return 236;
      } else {
        preview({-15, 18, 90}, -2.35f, .08f, "foyer.png");
        preview({-22.8, 18, 77.5}, -pi * .5f, .13f, "screen1.png");
        preview({-22.8, 18, 88.5}, -pi * .5f, .13f, "screen2.png");
        preview({43, 14, 88}, 2.02f, .07f, "river.png");
        preview({0, 14, 78}, .38f, .13f, "court.png");
        for (float x = -10; x > -19; x -= .1f)
          if (!valid({x, 18, 90}))
            return 237;
        for (float z : {77.5f, 88.5f})
          for (float x = -19; x > -35; x -= .1f)
            if (!valid({x, 18, z}))
              return 238;
        for (float x = 39; x < 46; x += .1f)
          if (!valid({x, 14, 88}))
            return 239;
        g.p = {46.5, 12.78, 83};
        if (!immersed(g.p) || currentFlow(g.p).len() < 1)
          return 240;
      }
      g = before;
    }
    if (!valid(tapeSite()) || abs(ground(tapeSite()) - tapeSite().y) > .01f) {
      fprintf(stderr, "tape %d invalid\n", level);
      return 224;
    }
    for (auto &e : g.guards)
      if (!valid(e.p)) {
        fprintf(stderr, "spawn %d %f %f\n", level, e.p.x, e.p.z);
        return 63;
      }
    {
      auto original = g;
      g.p = route(1);
      for (int i = 1; i < 4; i++) {
        planPatrol(i);
        auto start = g.guards[i].p;
        advance(i, g.minds[i].end, 1, .01f);
        if ((start - g.guards[i].p).len() < .001f) {
          fprintf(stderr, "stuck patrol %d %d\n", level, i);
          return 155;
        }
        hear(start, 1);
        if (g.minds[i].mode != Investigate)
          return 156;
        g = original;
      }
      g = original;
    }
    if (level == 2) {
      auto before = g;
      g.weapon = 0;
      if (!shieldUnit(1))
        return 210;
      for (int j = 0; j < 3; j++) {
        impact({721, 120, g.guards[1].p + Y, Z});
        if (g.injury[1].arm != (j == 2))
          return 211;
      }
      g = before;
      g.p = {2, 0, 16.7};
      g.angle = 0;
      g.look = .02f;
      scene();
      overlay();
      record("live-tank.png");
      if (target.target != 500)
        return 203;
      impact(target);
      for (int i = 0; i < 130; i++)
        labTick(.01f);
      auto &bug = g.brood.members[0];
      if (bug.age < 1.2f || bug.p.z >= 19)
        return 204;
      g.look = -.62f;
      scene();
      record("released.png");
      g = before;
    }
    if (level == 5) {
      auto saved = g;
      g.p = {0, 14, 73};
      g.angle = 0;
      g.look = .13f;
      scene();
      record("mall.png");
      for (bool collapsed : {false, true}) {
        g.ruptured = collapsed;
        for (float x : {-3.f, 6.f}) {
          g.p = {x, 18, 91.25};
          auto pace = [](V step, int count) {
            for (int j = 0; j < count; ++j) {
              walkAxis(step);
              g.p.y = ground(g.p);
            }
          };
          pace(Z * .05f, 205);
          if (abs(g.p.z - 101.5f) > .04f || abs(g.p.y - 21.24f) > .01f)
            return 292;
          pace(X * (x < 0 ? .05f : -.05f), 180);
          if (abs(g.p.x - (x < 0 ? 6 : -3)) > .04f)
            return 293;
          pace(Z * (-.05f), 205);
          if (abs(g.p.z - 91.25f) > .04f || abs(g.p.y - 18) > .01f)
            return 294;
        }
      }
      g = saved;
      g.p = {0, 21.24f, 102.88f};
      g.angle = 0;
      g.look = -.43f;
      scene();
      record("promenade.png");
      g.p = {0, 18, 87.8f};
      g.look = .16;
      scene();
      record("stairways.png");
      g = saved;
      g.angle = 0;
      g.p = {-1, 14, 74.6f};
      g.look = -.06f;
      g.locals[2].facing = pi;
      scene();
      record("shopper.png");
      g.p = {26, 14, 93};
      g.angle = pi;
      g.look = .16f;
      scene();
      record("waterpark.png");
      if (!optics::wet || count_if(begin(optics::mirror), end(optics::mirror),
                                   [](U p) { return p != 0; }) < 50)
        return 303;
      g.p = {27, 14, 93.6f};
      g.look = -.32f;
      scene();
      record("pool-reflection.png");
      {
        auto stored = g;
        g.p = {0, 14, 98};
        g.angle = 0;
        g.look = .15f;
        g.ruptured = true;
        g.blast = 1.41f;
        scene();
        record("steam-burst.png");
        g = stored;
      }
      for (int i = 0; i < 3; i++) {
        g.p = {17, 14, 98};
        for (int j = 0; j < 575; j++) {
          walkAxis(Z * (-.04f));
          g.p.y = ground(g.p);
        }
        if (abs(g.p.z - 75) > .06f || abs(g.p.y - 18) > .06f)
          return 212;
        for (int j = 0; j < 175 + 100 * (i == 2 ? 1 : 2 * i); j++)
          walkAxis(X * .04f);
        action();
        if (g.ride != 1 + i)
          return 205;
        for (int j = 0; j < 120; j++)
          rideTick(.01f);
        scene();
        record(i == 2 ? "tube.png" : i ? "ride.png" : "blue.png");
        if (i == 2) {
          bool old = playing;
          thirdPerson = playing = true;
          scene();
          if (!chasing)
            return 241;
          record("tube-third.png");
          thirdPerson = false;
          playing = old;
        }
        while (g.ride)
          rideTick(.01f);
        if (!immersed(g.p) || !valid(g.p))
          return 206;
        for (int j = 0; j < 55; j++)
          update(.01f);
        if (!immersed(g.p) || g.p.y > 13.1f)
          return 208;
        g.p = {26, 12.78f, 91.75f};
        g.p.y = ground(g.p);
        jumpBuffer = .14f;
        for (int f = 0; f < 41; f++)
          update(.01f);
        if (g.p.y < 14.06f)
          return 271;
        for (int f = 0; f < 12; ++f)
          walkAxis(Z * .04f);
        for (int f = 0; f < 55; f++)
          update(.01f);
        if (g.p.z <= 92 || immersed(g.p) || abs(g.p.y - 14) > .02f)
          return 272;
      }
      g = saved;
      g.angle = 0;
      g.look = .13f;
      g.p = {-6, 18, 87.6f};
      scene();
      record("cinema.png");
      for (float z : {77.5f, 88.5f}) {
        g.p = {-22, 18, z};
        g.angle = -pi * .5f;
        g.look = .08;
        scene();
        record(z < 83 ? "theatre-a.png" : "theatre-b.png");
        for (int step = 0; step < 240; step++) {
          walkAxis(X * (-.05f));
          g.p.y = ground(g.p);
        }
        if (g.p.x > -33.95f)
          return 295;
      }
      g.p = {-9.1f, 14, 71.9f};
      g.look = .24f;
      g.angle = -.19f;
      scene();
      record("terraces.png");
      g.p = {-11.8f, 18, 81.65f};
      action();
      if (g.bridge <= 0)
        return 219;
      g.bridge = 1;
      handTime = 0;
      for (float x = -11; x <= 11; x += .1f) {
        V q{x, 18, crossingZ};
        if (!valid(q) || ground(q) != 18)
          return 220;
      }
      for (auto t : terraces) {
        V q{t.x + t.w * .5f, t.top, t.z + .7f};
        if (!valid(q) || ground(q) != t.top)
          return 221;
      }
      g.p = {-7.4f, 18, 91.1f};
      action();
      if (!g.relayLive)
        return 222;
      handTime = 0;
      typing = false;
      g.p = {-9, 18, 80.65f};
      g.angle = 1.05f;
      g.look = -.18f;
      scene();
      record("crossing.png");
      g = saved;
      g.p = {0, 14, 85};
      g.angle = 1.25f;
      scene();
      record("shops.png");
      for (int side : {-1, 1}) {
        V rider{7.f * side, side > 0 ? 14.f : 18.f, side > 0 ? 78.f : 87.f};
        for (int j = 0; j < 600; j++) {
          rider.z += beltSpeed(rider) * .01f;
          if (!valid(rider))
            return 186;
          rider.y = ground(rider);
        }
        if (abs(rider.y - (side > 0 ? 18.f : 14.f)) > .06f)
          return 187;
      }
      g.credits = 3;
      for (int k = 0; k < 3; k++) {
        g.p = {3.86f + 1.64f * k, 14, 89.9f};
        int count = g.bag[k];
        if (!valid(g.p) || counter() != k)
          return 188;
        action();
        snackTick(1);
        if (g.bag[k] != count + 1 || g.credits != 2 - k)
          return 189;
      }
      action();
      if (g.dropTime || g.credits)
        return 190;
      saveGame();
      g.bag[1] = 0;
      restore();
      if (!g.bag[1])
        return 191;
      g.p = {0, 14, 97};
      if (!valid({0, 14, 105}))
        return 192;
      communityTick(.01f);
      if (!g.ruptured || valid({0, 14, 105}))
        return 193;
      g.ruptured = false;
      restore();
      if (!g.ruptured || valid({0, 14, 105}))
        return 194;
      communityTick(2.1f);
      auto walk = [](V a, V b) {
        for (int j = 0; j <= 250; ++j)
          if (!valid(a + (b - a) * (j / 250.f)))
            return false;
        return true;
      };
      for (float x : {-15.f, 17.5f, 38.f}) {
        if (!walk({0, 14, 99.2f}, {x, 14, 99.2f}) ||
            !walk({x, 14, 99.2f}, {x, 14, 112}) ||
            !walk({x, 14, 112}, {0, 14, 112}))
          return 195;
      }
      g.p = {14.9f, 14, 98};
      g.angle = .87f;
      g.look = .08f;
      scene();
      record("pool.png");
      g.p = {38, 14, 98};
      g.angle = 0;
      scene();
      record("drain.png");
      g.p = {0, 14, 98};
      scene();
      record("ruptured-main.png");
      g.bills[1] = 3;
      g.p = g.guards[1].p;
      g.credits = 0;
      communityTick(.01f);
      communityTick(.01f);
      if (g.credits != 3 || g.bills[1])
        return 196;
      g.p = {-11, 14, 75};
      int beforeLunch = g.bag[2];
      action();
      if (g.credits != 1 || g.bag[2] != beforeLunch + 2)
        return 197;
      g = saved;
    }
    if (level == nursery) {
      auto original = g;
      g.p = {-3, 0, 31.7};
      g.angle = 0;
      g.look = .045;
      g.hp = 100;
      g.weapon = 0;
      g.ammo = 12;
      zoom = kick = flash = handTime = drawTime = cool = noticeTime = 0;
      scene();
      overlay();
      record("nursery.png");
      if (target.target != 500 || targeting.seen[4])
        return 147;
      fire();
      for (int i = 0; i < 8; i++) {
        V inside = tankAt(i) + Y * .41f;
        if (i && valid(inside))
          return 225;
        if (i)
          g.brood.members[i].age = 2;
        if (!valid(inside) || abs(ground(inside) - .41f) > .01f)
          return 226;
        if (i)
          g.brood.members[i].age = 0;
      }
      auto &s = g.brood.members[0];
      if (!s.age || s.hp != 58 || g.brood.members[1].age)
        return 148;
      auto tick = [](int frames) {
        while (frames--) {
          labTick(.01f);
          scatter(.01f);
        }
      };
      tick(27);
      kick = flash = 0;
      g.look = -.14;
      scene();
      overlay();
      record("rupture.png");
      saveGame();
      g.brood = {};
      restore();
      if (s.age < .26f || s.age > .29f)
        return 149;
      tick(94);
      auto dist = (g.p - s.p).len();
      tick(50);
      if ((g.p - s.p).len() >= dist || s.p.y != 0)
        return 150;
      g.look = atan2(.39f - 1.57f, s.p.z - g.p.z);
      scene();
      overlay();
      record("crawler.png");
      if (!targeting.seen[4])
        return 151;
      tick(110);
      if (g.hp == 100)
        return 152;
      impact({520, 91, s.p + Y * .42f, Z});
      if (s.hp > 0)
        return 153;
      auto end = s.p;
      tick(20);
      if ((s.p - end).len() > .001f)
        return 154;
      g = original;
      for (auto &d : drops)
        d = {};
      targeting = {};
      hurt = noticeTime = 0;
    }
    {
      auto saved = g;
      float z = mission().spawns[0];
      g.p = route(z - 5, plan().offsets[0] * .62f);
      V eye = g.guards[0].p - g.p;
      g.angle = atan2(eye.x, eye.z);
      g.look = atan2(eye.y - .4f, hypot(eye.x, eye.z));
      noticeTime = 0;
      scene();
      overlay();
      record(("contact" + to_string(level) + ".png").c_str());
      g = saved;
    }
    // Sweep reachable intervals at quarter-metre spacing, from entry to exit.
    array<bool, 241> reachable{};
    reachable[120] = true;
    for (float z = 2; z < mission().path[9].z - 2.5f; z += .25f) {
      array<bool, 241> next{};
      for (int i = 1; i < 240; i++) {
        V q{(i - 120) * .25f, section(z).y, z};
        next[i] =
            valid(q) && (reachable[i] || reachable[i - 1] || reachable[i + 1]);
      }
      reachable = next;
      if (none_of(next.begin(), next.end(), [](bool b) { return b; })) {
        fprintf(stderr, "route %d %.2f\n", level, z);
        return 64;
      }
    }
    if (level >= 4) {
      for (int j = 0; j <= 100; j++) {
        float t = .18f + .64f * j / 100;
        if (!valid(flankPoint(t, bulge(t) + 2)))
          return 144;
      }
      for (float t : {.18f, .82f})
        for (float d = -.6f; d < bulge(t) + 2; d += .1f)
          if (!valid(flankPoint(t, d)))
            return 145;
      if (level == 4) {
        auto saved = g;
        g.p = flankPoint(.21f, bulge(.21f) + 2);
        V delta = supply() - g.p;
        g.angle = atan2(delta.x, delta.z);
        g.look = -.1;
        scene();
        overlay();
        record("flank.png");
        g = saved;
      }
      auto old = g;
      for (int i : {0, 1}) {
        if (level == 4) {
          V hub = securityHub(i);
          g.p = hub - Z * 2.8f;
          g.p.y = section(g.p.z).y;
          g.angle = 0;
          g.look = atan2(hub.y - g.p.y - 1.57f, 2.8f);
          targeting = {};
          scene();
          if (!targeting.track(true, {}, .01f) ||
              targeting.selected != Targeting::machines + i)
            return 227;
          targeting = {};
        }
        if (valid(mount(i)))
          return 141;
        for (int j = 0; j < 3; j++)
          impact({240 + i, 7, mount(i) + Y * 2, X});
        if (sentryDamage(i) < 60)
          return 142;
      }
      g = old;
    }
    for (int step = 0; step < 3; step++) {
      cut = handTime = noticeTime = 0;
      if (needsPanel()) {
        g.p = local(room().depth - 1.4f, .48f);
        if (!valid(g.p) || prompt().empty())
          return 139;
        action();
        if (needsPanel())
          return 140;
        handTime = 0;
      }
      V destination = goal();
      g.p = destination - Z * 1.53f;
      g.p.y = ground(g.p);
      if (!valid(g.p)) {
        g.p = destination - X * 1.6f;
        g.p.y = ground(g.p);
      }
      if (!valid(g.p) || prompt().empty()) {
        fprintf(stderr, "goal %d %d\n", level, step);
        return 65;
      }
      g.angle = atan2(destination.x - g.p.x, destination.z - g.p.z);
      g.look = -.21;
      if (!step) {
        auto prev = g;
        g.p = route(level == 3 ? 81 : level == 2 ? 8 : 5);
        g.angle = level == 2 ? 0 : level == 3 ? -1.16f : -.45f;
        g.look = level == 3 ? .67f : .11f;
        scene();
        overlay();
        record(("vista" + to_string(level) + ".png").c_str());
        g = prev;
        scene();
        overlay();
        record(("scientist" + to_string(level) + ".png").c_str());
      }
      if (step == 1) {
        auto saved = g;
        int alien = role(1) == 1 ? 1 : 2;
        g.p = g.guards[alien].p - Z * 3;
        g.p.y = ground(g.p);
        g.angle = 0;
        g.look = -.14f;
        scene();
        overlay();
        record(("sector" + to_string(level) + ".png").c_str());
        if (level == 5) {
          V head = bones[alien][5].point({0, 1.69, .16});
          impact({100 + alien * 32 + 5, 88, head, Z});
          finishTick(alien, .5f);
          if (g.guards[alien].hp > 0 || !g.bodies[alien].active)
            return 143;
          for (auto &drop : drops)
            drop = {};
        }
        g = saved;
      }
      if (level == 3 && step == 2) {
        auto old = g;
        g.p = route(88);
        V delta = interceptor() - g.p - Y * 1.57f;
        g.angle = atan2(delta.x, delta.z);
        g.look = asin(delta.unit().y);
        scene();
        overlay();
        record("interceptor.png");
        if (!jamming())
          return 226;
        for (int i : {0, 1})
          for (int k = 0; k < 4; k++)
            impact({740 + i, 6, turbine(i), Z});
        if (jamming())
          return 227;
        g = old;
        g.survey[5] |= relayFlag;
      }
      action();
      if (step == 1) {
        if (!hacking)
          return 71;
        scene();
        overlay();
        record("typing.png");
        hackKey((codeBit(0) + 1) % 4);
        if (hackIndex)
          return 72;
        for (int j = 0; j < codeLength(); j++)
          hackKey(codeBit(j));
        if (hacking || g.step != 2)
          return 73;
      }
    }
    if (level != 3) {
      if (!travel())
        return 129;
    } else {
      for (int j = 0; j < 510; j++)
        transferTick(.01f);
      if (g.transit != 6)
        return 130;
      action();
    }
  }
  if (screen != 3)
    return 66;
  resume();
  g = State{};
  cut = handTime = noticeTime = 0;
  g.guards[0].hp = 0;
  g.p = g.guards[0].p;
  if (nearbyGun() != 0)
    return 67;
  action();
  if (nearbyGun() != -1 || g.weapon != 1)
    return 68;
  g.p = {0, 0, -8};
  survival(45);
  if (g.cold < .7f)
    return 69;
  for (int i = 0; i < 8; i++)
    g.prints[i] = {{i % 2 ? .12f : -.12f, .02f, -7.5f + i * .48f}, 0, 1, i % 2};
  for (auto &f : g.prints)
    if (f.life > 0)
      stampSnow(f.p, f.angle, f.side, false);
  g.look = -.7f;
  scene();
  overlay();
  record("exposure.png");
  {
    auto save = g;
    g = State{};
    g.level = 6;
    g.p = route(49);
    g.look = -.46f;
    g.angle = -.72f;
    for (int j = 0; j < 15; j++) {
      V p = route(50 + j * .49f, j % 2 ? .11f : -.11f);
      stampSnow(p, 0, j % 2, true);
    }
    auto seq = powder::serial;
    for (int j = 0; j < 10; ++j)
      stepTrack(7, route(51 + j * .07f), route(51 + (j + 1) * .07f));
    if (powder::serial <= seq)
      return 287;
    scene();
    record("drifts.png");
    g = save;
  }
  g.cold = 0;
  pad.active = true;
  scene();
  overlay();
  record("xbox.png");
  pad.active = false;
  g.cold = .72f;
  for (int i = 0; i < 4; i++) {
    icon(170 + 150 * i, 185, i, false);
    icon(170 + 150 * i, 260, i, true);
  }
  record("glyphs.png");
  g.p = {0, 0, 3};
  survival(16);
  if (g.cold > .01f)
    return 70;
  handTime = drawTime = noticeTime = 0;
  filesystem::remove(savePath);
  g = State{};
  for (float speed : {3.f, 6.f}) {
    g.p = {-3, 2.75f, 19};
    for (int i = 0; i < 40; i++) {
      walkAxis(Z * (-speed / 60));
      followSlope(true, false);
      if (abs(g.p.y - ground(g.p)) > .001f)
        return 250;
    }
    if (abs(g.p.z - (19 - speed * 40 / 60)) > .001f)
      return 251;
  }
  // A jump is consumed once, even across multiple simulation steps.
  g = State{};
  jumpBuffer = .14f;
  for (int i = 0; i < 32; i++)
    update(.01f);
  if (g.p.y < .9f)
    return 41;
  for (int i = 0; i < 85; i++)
    update(.01f);
  if (g.p.y != 0 || g.vy != 0)
    return 42;
  g.p = {-2.8f, 0, -17};
  jumpBuffer = .14f;
  for (int j = 0; j < 65; j++) {
    if (j < 42)
      walkAxis(Z * .037f);
    update(.01f);
  }
  if (abs(g.p.y - 1.5f) > .02f)
    return 207;
  jumpBuffer = .14f;
  for (int j = 0; j < 64; j++) {
    if (j < 60)
      walkAxis(X * (-.03f));
    update(.01f);
  }
  if (abs(g.p.y - 3) > .05f || !(g.loot & cacheMask)) {
    fprintf(stderr, "dock landing %.2f %.2f %.2f loot %d\n", g.p.x, g.p.y,
            g.p.z, g.loot);
    return 209;
  }
  g = State{};
  g.ammo = 7;
  equip(1);
  g.ammo = 17;
  equip(2);
  equip(0);
  if (g.ammo != 7)
    return 43;
  for (int i = 0; i < weaponCount; i++) {
    g = State{};
    g.p = {1, 0, 8.1f};
    g.look = -.076f;
    g.open = g.feed = 1;
    g.shutter = 4;
    equip(i);
    zoom = kick = drawTime = flash = cool = noticeTime = 0;
    playing = true;
    for (auto &d : drops)
      d = {};
    scene();
    overlay();
    record(("weapon" + to_string(i) + ".png").c_str());
    fire();
    if (!g.injury[0].count || g.ammo != guns[i].capacity - 1)
      return 44 + i;
    if (i == 2 && g.injury[0].count < 2)
      return 47;
    for (int t = 0; t < 5; t++)
      update(.01f);
    flash = kick = 0;
    scene();
    record(("strike" + to_string(i) + ".png").c_str());
    if (i == 0) {
      for (auto &drop : drops)
        drop = {};
      scene();
      record("wound.png");
    }
    if (i == 1) {
      int count = g.injury[0].count;
      saveGame();
      g = State{};
      restore();
      filesystem::remove(savePath);
      if (g.weapon != 1 || g.ammo != 29 || g.injury[0].count != count)
        return 48;
    }
  }
  g = State{};
  g.p = {1, 0, 8.1f};
  g.look = -.35f;
  g.angle = .032f;
  scene();
  cool = 0;
  fire();
  if (!g.injury[0].limp)
    return 49;
  impact({107, 32, bones[0][7].point(pivot[7]), Y});
  if (!g.injury[0].arm)
    return 50;
  for (int m = 0; m < 64; m++)
    impact({110, 32, bones[0][10].point(pivot[10]), Y});
  if (g.stainCount < 64)
    return 51;
  for (int t = 0; t < 40; t++)
    update(.01f);
  scene();
  for (auto &d : drops)
    d = {};
  kick = noticeTime = flash = 0;
  g = State{};
  g.p = {1, 0, 6};
  g.look = .018;
  kick = 0;
  scene();
  if (target.target != 105)
    return 7;
  cool = 0;
  fire();
  if (g.guards[0].hp > 0)
    return 8;
  if (g.bodies[0].active || g.finish[0].joint != 5)
    return 214;
  finishTick(0, .18f);
  if (!g.bodies[0].active)
    return 80;
  auto &body = g.bodies[0];
  float standing = body.p[4].y;
  for (int i = 0; i < 50; i++)
    stepBody(0, .01f);
  g.look = -.22f;
  kick = flash = 0;
  scene();
  record("fall.png");
  if (body.p[4].y >= standing)
    return 81;
  saveGame();
  V saved = body.p[4];
  body = {};
  restore();
  filesystem::remove(savePath);
  if (!body.active || (body.p[4] - saved).len() > .001f)
    return 82;
  for (int i = 0; i < 420; i++)
    stepBody(0, .01f);
  for (auto v : body.p)
    if (!isfinite(v.y) || v.y < ground(v) || v.y > .8f)
      return 83;
  g.p = {2.65f, 0, 10};
  g.angle = -.77f;
  g.look = -.59f;
  scene();
  record("settled.png");
  g = State{};
  g.p = {0, 0, 1};
  g.open = 1;
  g.shutter = 4;
  for (int i = 0; i < 3; i++)
    g.guards[i].p = {1.2f * i, 0, 7};
  g.guards[3].p = {4.5f, 0, 11};
  scene();
  if (targeting.seen[3])
    return 84;
  auto aim = [](float x) { return targeting.track(true, {x, 0}, .01f); };
  if (!aim(0) || targeting.selected != 0)
    return 85;
  aim(1);
  aim(1);
  if (targeting.selected != 1)
    return 86;
  aim(0);
  aim(1);
  if (targeting.selected != 2)
    return 87;
  aim(0);
  aim(-1);
  if (targeting.selected != 1)
    return 88;
  for (int i = 0; i < 30; i++)
    aim(0);
  zoom = 1;
  scene();
  overlay();
  record("lock.png");
  thirdPerson = true;
  playing = true;
  targeting.track(true, {0, -.25f}, .01f);
  scene();
  overlay();
  record("shoulder.png");
  if (!chasing || target.target != 137) {
    fprintf(stderr, "head %d\n", target.target);
    return 232;
  }
  thirdPerson = false;
  targeting.track(false, {}, .01f);
  if (targeting.selected != -1)
    return 89;
  g.angle = pi;
  scene();
  if (aim(0))
    return 90;
  g.level = 1;
  g.angle = 0;
  targeting = {}; // The visibility buffer belongs to the previous district.
  targeting.seen[0] = true;
  for (int i = 1; i < 4; i++)
    g.guards[i].hp = 0;
  if (aim(0))
    return 91;
  targeting = {};
  g = State{};
  zoom = 0;
  flash = 0;
  noticeTime = 0;
  g.p = {0, 7, 37};
  g.angle = .4;
  g.stage = 3;
  playing = true;
  scene();
  overlay();
  for (auto &c : pixels)
    c = SDL_SwapBE32((c << 8) | 255);
  stbi_write_png("roof.png", W, H, 4, pixels, W * 4);
  g = State{};
  g.p = {-5, 0, 2};
  g.angle = -pi / 2;
  g.look = .86f;
  scene();
  record("window.png");
  if (target.target < 300 || target.target >= 354)
    return 95;
  impact(target);
  if (!draft(g.p))
    return 96;
  scene();
  record("breach.png");
  g.angle = 0;
  g.look = atan2(7.30f - 1.57f, 3.f);
  g.p = {0, 0, 3};
  scene();
  if (target.target < 354 || target.target >= 364)
    return 97;
  impact(target);
  saveGame();
  g = State{};
  restore();
  filesystem::remove(savePath);
  if (!g.fixtures[55])
    return 98;
  for (int l = 0; l < 10; l++) {
    g = State{};
    g.level = l;
    g.shutter = 4;
    g.open = g.feed = 1;
    for (int i = 0; i < 4; i++)
      g.guards[i].p = {0, 0, 100};
    for (float t : {.17f, .83f})
      for (float x = -.7f; x < 1.3f; x += .05f)
        if (!valid(local(x, t)))
          return 100 + l;
    for (float t = .17f; t < .84f; t += .01f)
      if (!valid(local(1, t)))
        return 104 + l;
    g.p = local(1, .25f);
    g.angle = atan2(devicePos().x - g.p.x, devicePos().z - g.p.z);
    g.look = -.16f;
    caption = 3;
    noticeTime = handTime = 0;
    scene();
    overlay();
    record(("annex" + to_string(l) + ".png").c_str());
    float w = room().depth;
    g.p = local(w - 1.25f, .25f);
    if (valid(local(w + 1, .25f)) || !lockerNear())
      return 131;
    action();
    for (int j = 0; j < 170; j++)
      transferTick(.01f);
    for (float x = w - 1; x < w + 2.45f; x += .1f)
      if (!valid(local(x, .25f)))
        return 132;
    for (int j : {0, 1}) {
      g.p = local(w + 1.24f, j ? .32f : .18f);
      g.angle = j ? 0 : pi;
      if (!l && !j) {
        g.p = local(w + 1.24f, .25f);
        g.look = -.18f;
        scene();
        overlay();
        record("locker.png");
        g.p = local(w + 1.24f, .18f);
      }
      if (!valid(g.p) || cabinetNear() != j) {
        fprintf(stderr, "cabinet %d %d\n", l, j);
        return 155;
      }
      action();
      if (!l && !j) {
        g.p = local(w + 1.24f, .25f);
        g.hatches[0] = 1;
        scene();
        overlay();
        record("opened.png");
      }
      if (!g.outfit.has(j ? 4 : 1, g.level + 1))
        return 156;
      action();
    }
    g.p = local(w + 2, .25f);
    if (!cacheNear())
      return 133;
    action();
    restore();
    if (g.opened || !g.outfit.has(0, l + 1) || !g.outfit.has(4, l + 1))
      return 157;
    if (g.secret != 2 || cacheNear())
      return 134;
    if (bypass()) {
      for (int j = 0; j < 170; j++)
        transferTick(.01f);
      for (float t = .25f; t < .77f; t += .01f)
        if (!valid(local(w + 2, t)))
          return 135;
      for (float x = w + 2; x > w - 1; x -= .1f)
        if (!valid(local(x, .75f)))
          return 136;
    }
    g.p = local(room().depth - 1.4f, .48f);
    if (prompt().empty())
      return 108 + l;
    action();
    if (!used())
      return 112 + l;
    if (l == 0 && g.leaks[2] < 14)
      return 116;
    if (l == 3) {
      screen = 3;
      playing = false;
      scene();
      overlay();
      record("epilogue.png");
    }
    restore();
    if (!used())
      return 117;
    filesystem::remove(savePath);
  }
  g = State{};
  resetFreight();
  playing = true;
  cut = kick = zoom = noticeTime = handTime = 0;
  crouch = false;
  g.open = g.feed = 1;
  g.p = {-7.6, 3, 22};
  g.angle = -.92;
  g.look = -.19;
  auto runFreight = [](int frames) {
    while (frames--)
      updateFreight(1.f / 90);
  };
  runFreight(140);
  scene();
  overlay();
  record("freight.png");
  if (!valid({-7, 3, 22}) || valid({-7, 3, 26}) || valid({-20, 3, 29}))
    return 118;
  g.p = {-9, 3, 21.2};
  g.angle = 0;
  g.look = -.59;
  scene();
  if (!canTakeCargo())
    return 119;
  impact(target);
  runFreight(2);
  if (g.freightRoom.cargo[6].velocity.z < .2f)
    return 126;
  resetFreight();
  g.freightRoom = {};
  runFreight(140);
  scene();
  action();
  if (heldCargo != 6)
    return 120;
  runFreight(40);
  int rounds = g.ammo;
  fire();
  runFreight(7);
  if (g.ammo != rounds || heldCargo != -1 ||
      g.freightRoom.cargo[6].velocity.z < 1)
    return 121;
  resetFreight();
  g.freightRoom = {};
  runFreight(140);
  handTime = 0;
  scene();
  action();
  for (int i = 0; i < 300; i++) {
    float f = (i + 1) / 300.f;
    g.p = {-9 - 8 * max(0.f, 2 * f - 1), 3, 21.2f + 5.4f * min(1.f, 2 * f)};
    g.look = -.05f;
    runFreight(1);
  }
  runFreight(60);
  if (heldCargo != 6 || g.freightRoom.flags)
    return 122;
  action();
  runFreight(210);
  if (!valid({-20, 3, 29}) || g.freightRoom.flags != 1)
    return 123;
  g.freightRoom = {};
  restore();
  runFreight(210);
  if (!freight::loaded(g.freightRoom.cargo, -1) || !valid({-20, 3, 29}))
    return 124;
  g.p = {-21, 3, 29};
  g.hp = 50;
  scene();
  action();
  restore();
  if (g.hp != 85 || canResupply() || g.freightRoom.flags != 3)
    return 125;
  {
    ofstream legacy(savePath, ios::binary);
    legacy.write("PHR8", 4);
    legacy.write((char *)&g, offsetof(State, freightRoom));
  }
  g.hp = 1;
  restore();
  if (g.hp != 85 || g.freightRoom.flags || g.freightRoom.door)
    return 127;
  filesystem::remove(savePath);
  return 0;
}
