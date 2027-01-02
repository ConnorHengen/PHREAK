constexpr U cream = 0xfff3efd7, cyan = 0xff57f4ff, amber = 0xffffda32,
            ink = 0xff0a171d;
void rect(int x, int y, int w, int h, U c) {
  for (int j = max(0, y); j < min(H, y + h); j++)
    if (x < W && x + w > 0)
      fill(pixels + j * W + max(0, x), pixels + j * W + min(W, x + w), c);
}
#include "glacier.hpp"
void label(int x, int y, string s, float scale, U color = cream,
           float slant = 0) {
  ice::type(x, y, s, max(9, int(scale * 7.55f)), color,
            min(W - x, int(s.size() * scale * 5.65f + 6)));
}
#include "engine/renderer/display.hpp"
vector<string> choices() {
  if (screen == 6)
    return {"RESOLUTION   /   " + video::resolution(),
            string("SHADOWS   /   ") + (gpu::shadows ? "ON" : "OFF"),
            string("DITHER   /   ") + (gpu::dither ? "ON" : "OFF"),
            string("VSYNC   /   ") + (video::sync ? "ON" : "OFF"),
            string("PERFORMANCE   /   ") + (gpu::diagnostics ? "ON" : "OFF"),
            "TOGGLE FULLSCREEN",
            "BACK"};
  if (screen == 1)
    return {"MOUSE   /   " + to_string(sensitivity),
            "STICK   /   " + to_string(pad.sensitivity),
            "VOLUME   /   " + to_string(volume),
            string("VIBRATION  /  ") + (pad.vibration ? "ON" : "OFF"),
            "GRAPHICS",
            "CONTROLS",
            "BACK"};
  if (screen == 7)
    return {"OPENING FILM", "FIELD MANUAL", "BACK"};
  if (screen == 0 && !session)
    return {"NEW GAME", "CONTINUE", "OPTIONS", "EXTRAS", "CREDITS", "QUIT"};
  if (screen == 2 || screen == 8)
    return {"BACK"};
  if (screen == 3 || screen == 4)
    return {"LOAD GAME", "NEW GAME", "MAIN MENU"};
  vector<string> r = {"CONTINUE", "NEW GAME", "LOAD GAME",
                      "OPTIONS",  "CREDITS",  "QUIT"};
  if (session)
    r.insert(r.begin() + 1, "SAVE GAME");
  return r;
}
bool titleScreen() { return screen == 0 && !session; }
int menuHit(int x, int y) {
  bool start = titleScreen();
  int top = start ? 172 : 186, step = start ? 43 : 29;
  int row = (y - top) / step;
  if (x < (start ? 269 : 51) || x >= (start ? 531 : 350) || y < top ||
      row >= int(choices().size()) || (y - top) % step >= (start ? 35 : 24))
    return -1;
  return row;
}
void titleDraw() {
  copy_n(ice::summit, N, pixels);
  for (int n = 0; n < 155; n++) {
    int x = int(n * 59 + clockTime * (10 + n % 17)) % W,
        y = int(n * 113 + clockTime * (19 + n % 31)) % H;
    ice::dot(x, y, cream, .55f);
    if (n % 5 == 0)
      ice::dot(x + 1, y + 1, cream, .32f);
  }
  auto rows = choices();
  for (int i = 0; i < int(rows.size()); i++) {
    int y = 172 + 43 * i;
    bool active = selection == i;
    ice::glass(269, y, 262, 35, active, 19);
    float w = 0;
    for (char c : rows[i])
      w += (c == ' ' ? 10 : c == 'I' ? 11 : c == 'M' || c == 'W' ? 26 : 20);
    ice::type(398 - int(w * .5f), y + 6, rows[i], 23);
    if (active)
      for (int s : {-1, 1})
        for (int j = -9; j <= 9; j++)
          rect(400 + s * (148 + int(3 * sin(clockTime * 6))) -
                   (s > 0 ? 14 - abs(j) : 0),
               y + 17 + j, 15 - abs(j), 1, amber);
  }
  if (noticeTime > 0)
    ice::type(18, 425, notice, 14, cream, 246);
}
SDL_Window *window;
void activate() {
  auto s = choices()[selection];
  if (s == "GRAPHICS") {
    menu(6);
    return;
  }
  if (screen == 6 && selection != 5) {
    if (selection == 6)
      menu(1);
    else
      video::change(window, selection);
    return;
  }
  sound(620, .06);
  if (s == "CONTINUE" && session)
    resume();
  else if (s == "CONTINUE" || s == "LOAD GAME")
    restore();
  else if (s == "SAVE GAME")
    saveGame();
  else if (s == "NEW GAME") {
    cinema::pending = 1;
    visits.mask = 0;
    targeting = {};
    resetFreight();
    for (auto &p : projectiles)
      p = {};
    detachCover();
    resetManeuver();
    powder::clear();
    g = State{};
    divide::start();
    for (auto &d : drops)
      d = {};
    hacking = false;
    handTime = cut = 0;
    jumpBuffer = drawTime = 0;
    crouch = false;
    zoom = 0;
    kick = cool = reloadTime = flash = hurt = 0;
    resume();
    saveGame();
    announce("SOUTH ANCHORAGE / DISTRESS CALL");
  } else if (s == "OPTIONS")
    menu(1);
  else if (s == "QUIT")
    running = false;
  else if (s == "CREDITS")
    menu(8);
  else if (s == "EXTRAS")
    menu(7);
  else if (s == "OPENING FILM")
    cinema::pending = 1;
  else if (s == "FIELD MANUAL" || s == "CONTROLS")
    menu(2);
  else if (s.starts_with("MOUSE"))
    sensitivity = sensitivity % 10 + 1;
  else if (s.starts_with("STICK"))
    pad.sensitivity = pad.sensitivity % 10 + 1;
  else if (s.starts_with("VIBRATION")) {
    pad.vibration = !pad.vibration;
    if (!pad.vibration)
      pad.stop();
    else
      pad.pulse(0);
  } else if (s.starts_with("VOLUME"))
    volume = (volume + 1) % 11;
  else if (s.starts_with("TOGGLE"))
    SDL_SetWindowFullscreen(window,
                            SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN
                                ? 0
                                : SDL_WINDOW_FULLSCREEN_DESKTOP);
  else
    menu(0);
}
void bezel(int x, int y, int w, int h) { ice::glass(x, y, w, h); }
#include "glyph.hpp"
void badge(int x, int y, int k) {
  for (int j = 0; j < 32; j++)
    for (int i = 0; i < 32; i++) {
      U pixel = deck[k * 64 + i * 2 + j * 512];
      if (pixel)
        rect(x + i, y + j, 1, 1, pixel);
    }
}
#include "field.hpp"
void sightPicture(){
  if(!opticActive())return;
  int radius=g.weapon==5?198:174;
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
    int dx=x-400,dy=y-225,r2=dx*dx+dy*dy;
    U &c=pixels[y*W+x];
    if(r2>radius*radius){
      if(g.weapon==5)c=0xff04060a;
      if(r2<(radius+10)*(radius+10))c=0xff161c29;
      if(r2<(radius+2)*(radius+2))c=0xff718798;
    }else{
      float f=float(r2)/(radius*radius);
      c=composite(c,0xff09182c,.43f*f*f*f);
    }
  }
  if(g.weapon==5){
    for(int s:{-1,1})for(int j=4;j<radius;j++){
      int w=j>114?3:1;
      rect(400+s*j,225-w/2,1,w,ink);
      rect(400-w/2,225+s*j,w,1,ink);
      if(j%24==0 && j<114){
        rect(400+s*j,221,1,9,ink);rect(396,225+s*j,9,1,ink);
      }
    }
    label(425,343,"4X",1.3f,cream);
  }else for(int j=0;j<120;j++){
    float a=j*pi/60;
    if(abs(sin(2*a))>.32f)rect(399+int(23*cos(a)),224+int(23*sin(a)),2,2,0xffff4937);
  }
  rect(399,224,3,3,0xffff3926);
}
void trailRadar(){
  using namespace divide;
  constexpr int cx=76,cy=368,R=58;
  V right=X.yaw(g.angle),forward=Z.yaw(g.angle);
  // Cache one-metre terrain samples independently of camera rotation.
  static float h[145][145];
  static unsigned char walls[145][145];
  static int ox=-10000,oz=-10000;
  if(abs(g.p.x-ox)>10 || abs(g.p.z-oz)>10){
    ox=int(g.p.x);oz=int(g.p.z);
    for(int j=0;j<145;j++)for(int i=0;i<145;i++)h[j][i]=farHeight(ox+i-72,oz+j-72);
    memset(walls,0,sizeof walls);
    auto wall=[&](V a,V b){
      for(int z=max(0,int(a.z-oz+72));z<=min(144,int(b.z-oz+72));z++)
        for(int x=max(0,int(a.x-ox+72));x<=min(144,int(b.x-ox+72));x++)
          walls[z][x]=1;
    };
    V base=village();
    if(abs(base.z-oz)<120){
      for(auto &box:lodgeHulls)wall(base+box.lo,base+box.hi);
      for(auto &box:villageHulls){
        V c=base+V{box.x,0,box.z},r={box.w*.5f,0,box.d*.5f};
        wall(c-r,c+r);
      }
    }
    for(auto &station:model)for(auto &box:station)
      if(box.b.y-box.a.y>1.2f)wall(box.a,box.b);
  }
  for(int y=-R;y<=R;y++)for(int x=-R;x<=R;x++){
    int d=x*x+y*y;
    if(d>R*R)continue;
    V p=g.p+right*float(x)-forward*float(y);
    int i=int(p.x-ox+72),j=int(p.z-oz+72);
    float z=h[j][i];
    float relief=clamp(.37f+.29f*(h[j-1][i]-h[j+1][i]),0.f,1.f);
    U c=composite(0xff101632,0xff666899,relief);
    if(int(floor(z/5))!=int(floor(h[j][i+1]/5)))c=0xff9294bb;
    if(walls[j][i])c=0xffb6aee2;
    pixels[(cy+y)*W+cx+x]=d>56*56?0xffddd6ff:d>54*54?0xff704df1:c;
  }
  auto pin=[&](V p,int type){
    V d=p-g.p;
    float a=d.dot(right),b=-d.dot(forward),r=sqrt(a*a+b*b);
    if(r>50 && type!=0)return;
    float scale=50/max(50.f,r);
    int x=cx+int(a*scale),y=cy+int(b*scale);
    if(type==0){
      for(int j=-6;j<=6;j++){
        int w=6-abs(j);rect(x-w,y+j,w*2+1,1,ink);
        if(w>=2)rect(x-w+2,y+j,2*w-3,1,amber);
      }
    }else if(type==1){
      rect(x-4,y-4,9,9,ink);rect(x-2,y-3,5,7,cyan);rect(x-1,y,3,4,ink);
    }else if(type==2){
      rect(x-4,y-4,9,9,ink);rect(x-3,y-1,7,3,cream);rect(x-1,y-3,3,7,cream);
    }else {rect(x-2,y-2,5,5,ink);rect(x-1,y-1,3,3,0xffff5646);}
  };
  for(int i=0;i<11;i++)if(!lockerOpen(i)||stocked(i))pin(depotAnchor(i),1);
  for(int i=0;i<3;i++)if(!(g.ascent.flags&rescued(i)))pin(camp(i),2);
  for(int i=0;i<4;i++)if(g.guards[i].hp>0 && targeting.seen[i])pin(g.guards[i].p,3);
  pin(destination(),0);
  for(int j=0;j<13;j++){
    int w=j/2;rect(cx-w,cy-7+j,2*w+1,1,ink);
    if(w>0 && j<11)rect(cx-w+1,cy-7+j,2*w-1,1,cream);
  }
}

void overlay() {
  if (!playing && screen == 9) {
    using namespace ice;
    background();
    glass(78, 68, 644, 310);
    type(118, 98, "CAR SIX   /   " + string(dispatch::routes[g.level].service),
         25);
    type(118, 148, "ALIGN THE CARRIER TO SEND THE RECORDING", 15, cyan);
    int error = dispatch::error();
    for (int i = 0; i < 49; i++) {
      int h = i % 5 ? 9 : 19;
      rect(132 + 11 * i, 220 - h, 2, h, cream);
    }
    rect(132 + 11 * dispatch::dial, 181, 4, 52, amber);
    rect(132, 251, 532, 9, ink);
    rect(132, 251, 532 - 11 * error, 9, error ? cyan : amber);
    type(132, 278,
         error ? "SIGNAL   " + to_string(100 - error * 2) + "%"
               : "LOCKED   /   TRANSMIT",
         19, cream);
    type(132, 335,
         pad.active ? "D PAD   TUNE      CONFIRM   SEND      CANCEL   EXIT"
                    : "ARROWS   TUNE      ENTER   SEND      ESC   EXIT",
         15, cream, 540);
    return;
  }
  if (!playing && titleScreen()) {
    titleDraw();
    return;
  }
  if (!playing && screen == 5) {
    field::draw();
    return;
  }
  if (!playing) {
    ice::background();
    ice::glass(25, 29, 751, 373, false, 15);
    if (screen != 2 && screen != 3)
      ice::photo(414, 49, 332);
    ice::type(65, 58, "FUTURE EVEREST", 35, 0xfff7f6ff, 314);
    ice::type(68, 135,
              screen == 7   ? "EXTRAS"
              : screen == 8 ? "CREDITS"
              : screen == 6 ? "GRAPHICS"
              : screen == 1 ? "OPTIONS"
              : screen == 2 ? "CONTROLS"
              : screen == 3 ? "BROADCAST COMPLETE"
              : screen == 4 ? "SIGNAL LOST"
              : session     ? "PAUSED"
                            : "CAR SIX   /   MEGA PLAZA 07",
              17, 0xffa9eaff, 312);
    auto list = choices();
    for (int i = 0; i < list.size(); i++) {
      int y = 186 + i * 29;
      ice::glass(56, y, 291, 24, i == selection, 12);
      ice::type(72, y + 4, list[i], 16, cream, 255);
    }
    if (!session && screen == 0)
      ice::type(403, 406, "SIX CLIMBERS MISSING. ONE OPEN CHANNEL.", 13, cream,
                349);
    if (screen == 3 && divide::active()) {
      int found = divide::survivors();
      ice::type(65,310,"CREW LOCATED   " + to_string(found) + " / 6",16,cyan);
      ice::type(65,340,found==6?"ALL THREE CAMPS CONFIRMED":"SEARCH TEAMS STILL IN THE FIELD",14,cream,306);
      bezel(412,113,354,192);
      label(430,136,"SUMMIT   /   LAST TRANSMISSION",1.6,cyan);
      const char *places[]={"ICEFALL","CIRQUE","SOUTH COL"};
      for(int i=0;i<3;i++){
        bool contact=(g.ascent.flags&divide::rescued(i))!=0;
        label(430,172+i*29,string(places[i])+(contact?"   /   PICKUP REQUESTED":"   /   NO CONTACT"),1.42,contact?cyan:amber);
      }
      bool bypass=(g.ascent.flags&(divide::westCut|divide::eastCut))==(divide::westCut|divide::eastCut);
      label(430,265,bypass?"JAMMER   /   FEEDS DISCONNECTED":"SECURITY   /   YARD CLEAR",1.42,cream);
      bezel(412,310,354,83);
      label(428,327,"BASE   /   WE HAVE THE FLIGHT LOG",1.44,cyan);
      label(428,355,found==6?"DISPATCH   /   BRING THEM HOME":found?"PILOT   /   SEND THE OTHER NAMES":"PILOT   /   START AT THE ICEFALL",1.41,amber);
    } else if (screen == 3) {
      ice::type(65, 310,
                "RETURN LINE   " + to_string(dispatch::count()) + " / 10", 16,
                cyan);
      ice::type(65, 340,
                dispatch::count() == 10  ? "TEN DISTRICTS REBROADCAST THE TAPE"
                : dispatch::count() >= 5 ? "THE WARD GETS A RESCUE CHANNEL"
                                         : "THE RETURN LINE FALLS SILENT",
                14, cream, 306);
      bezel(412, 113, 354, 192);
      label(430, 136, "FLIGHT 07   /   LAST CONTACT", 1.65, cyan);
      label(430, 172,
            g.evidence & 8 ? "KIM   /   I SEE THE FLARE"
                           : "KIM   /   NO REPLY FROM BASE",
            1.48);
      label(430, 201,
            g.evidence & 4 ? "VALE   /   THE WARD IS STILL"
                           : "VALE   /   KEEP IT OFF THE SHIP",
            1.48);
      label(430, 230,
            g.evidence & 2 ? "SEN   /   TRAUMA KIT RECOVERED"
                           : "SEN   /   MED BAY UNTOUCHED",
            1.48);
      label(430, 265,
            (g.evidence & 12) == 12 ? "PILOT   /   CLEARED TO LAND"
                                    : "PILOT   /   HOLDING OFFSHORE",
            1.52, amber);
      bezel(412, 310, 354, 83);
      label(428, 327,
            "CAR SIX   /   " + to_string(tapeCount()) + " OF 10 TAPES", 1.55,
            cyan);
      label(428, 355,
            tapeCount() == 10  ? "ALL FORTY NAMES READ ON AIR"
            : tapeCount() >= 5 ? "CITY ORDERS A PUBLIC INQUIRY"
                               : "TRANSIT DENIES THE MANIFEST",
            1.43, amber);
    }
    if (screen == 8) {
      ice::type(66, 250, "MIRA   /   FUTURE EVEREST", 18);
      ice::type(66, 286, "SOUTH FACE   /   SUMMIT RELAY", 15, cyan);
      ice::type(66, 316, "SDL   /   JOLT PHYSICS", 15);
      ice::type(66, 343, "CGLTF   /   STB   /   H264BSD   /   MINIMP4", 13,
                cream, 322);
    }
    if (screen == 2) {
      label(45, 240, "WASD MOVE    SHIFT RUN    SPACE JUMP", 2);
      label(45, 268, "CTRL AIM   RMB/R RELOAD   E USE", 2);
      label(45, 296, "F LIGHT    F5 SAVE    F9 LOAD    ESC PAUSE", 2);
      for (int i = 0; i < 4; i++) {
        icon(55 + i * 140, 323, i, playstation());
        label(74 + i * 140, 318,
              array<string, 4>{"JUMP", "CROUCH", "RELOAD", "USE"}[i], 1.5);
      }
      label(45, 342, "1-8 / WHEEL / BUMPERS   SWITCH WEAPON", 1.5);
      label(45, 365,
            "V VIEW    Z SHOULDER    G ARC    Q COVER    SPRINT + CROUCH SLIDE",
            1.45, cyan);
      label(45, 386,
            "D PAD     UP VIEW    LEFT SHOULDER    RIGHT ARC    DOWN COVER",
            1.45, cream);
    }
    if (pad.active) {
      icon(60, 418, 0, playstation());
      label(80, 413, "CONNECT", 1.5);
      icon(196, 418, 1, playstation());
      label(215, 413, "BACK", 1.5);
    } else
      label(46, 416,
            pad.active ? "D-PAD  SELECT      A  CONNECT     B  BACK"
                       : "[ UP / DOWN ] SELECT       [ ENTER ] CONNECT",
            1.5);
  } else {
    sightPicture();
    if (inRoom(g.p) && !cut && !hacking && caption > 0) {
      bezel(178, 85, 444, 61);
      label(193, 98, room().name, 1.7, amber);
      label(193, 121, used() ? room().result : room().inscription, 1.48, cream);
    }
    if (hacking) {
      bezel(195, 96, 410, 122);
      label(216, 116, "PLAZA 07  /  MIRROR THE SIGNAL", 1.7, cyan);
      for (int i = 0; i < codeLength(); i++) {
        int d = codeBit(i), x = 400 - 57 * (codeLength() - 1) / 2 + 57 * i;
        U tint = i < hackIndex ? cyan : i == hackIndex ? amber : cream;
        ice::glass(x - 21, 139, 42, 39, i == hackIndex);
        for (int j = -11; j <= 11; j++) {
          int half = j < 0 ? j + 11 : 3;
          int a = (d % 2 ? -j : j);
          if (d < 2)
            rect(x - half, 158 + a, 2 * half + 1, 1, tint);
          else
            rect(x + a, 158 - half, 1, 2 * half + 1, tint);
        }
      }
      label(214, 189, "ARROWS / D-PAD     MATCH IN ORDER", 1.55);
    }
    ice::glass(14, 12, 193, 51);
    ice::photo(18, 14, 48, true);
    for (int j = 0; j < 10; j++) {
      rect(71 + 12 * j, 21, 11, 10, 0xff373575);
      rect(71 + 12 * j, 21, clamp(g.hp - j * 10, 0, 10), 10, 0xff60eaff);
    }
    rect(71, 36, 119, 6, 0xff502453);
    rect(71, 36, int(119 * clamp(1 - g.cold, 0.f, 1.f)), 6, 0xffff2762);
    ice::type(71, 46,
              to_string(g.hp) + " HP     " +
                  (outside(g.p) ? "EXPOSED" : "SHELTER"),
              11, cream, 122);
    ice::glass(231, 12, 245, 27);
    const char *compass[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    int face = int(round(g.angle * 4 / pi));
    for (int i = -2; i <= 2; i++)
      ice::type(249 + (i + 2) * 48, 18,
                compass[(face + i + 80) % 8 < 0 ? ((face + i) % 8 + 8) % 8
                                                : (face + i + 80) % 8],
                15, i ? cream : amber);
    if (!g.cave.active && !g.secret && inRoom(g.p)) {
      V d = local(room().depth, .25f) - g.p;
      label(252, 91, "GEAR VAULT   /   " + to_string(int(d.len())) + " M", 1.6f,
            amber);
    }
    if (g.cave.active) {
      label(302, 58,
            "BLACK ICE  /  YETI " + to_string(g.cave.phase + 1) + " OF 4", 1.5,
            cream);
      rect(303, 76, 192, 5, 0xff17112b);
      rect(303, 76, 192 * g.cave.hp / 140, 5, amber);
    } else if (divide::active()) {
      V v = divide::destination() - g.p;
      v.y = 0;
      label(22, 68,
            to_string(int(g.p.y + divide::datum)) + " M   /   " +
                to_string(int(v.len())) + " M TO TARGET",
            1.44, cyan);
      float bearing = remainder(atan2(v.x, v.z) - g.angle, 2 * pi);
      label(390 + clamp(int(140 * bearing), -300, 300), 69,
            abs(bearing) < .1 ? "V"
            : bearing < 0     ? "<<"
                              : ">>",
            2, amber);
    } else if (range3d::active(g.p)) {
      label(22, 68,
            string(range3d::names[range3d::nearest(g.p.x)]) + "   /   " +
                to_string(int(g.p.y + 5520)) + " M",
            1.5, cyan);
    } else if (ridge::on(g.p)) {
      label(22,68,"UPHILL   /   E",1.5,cyan);
    } else if (g.level && !cut && !(jamming() && g.p.z > 81)) {
      V delta = (needsPanel()     ? devicePos()
                 : g.transit == 1 ? threshold()
                                  : goal()) -
                g.p;
      float bearing = remainder(atan2(delta.x, delta.z) - g.angle, 2 * pi);
      label(22, 68,
            string(mission().name) + "   " + to_string(int(delta.len())) + " M",
            1.45, cyan);
      label(390 + clamp(int(140 * bearing), -300, 300), 70,
            bearing < -.08f  ? "<<"
            : bearing > .08f ? ">>"
                             : "V",
            2, amber);
    }
    if (hurt > 0) {
      rect(0, 0, W, 6, 0xffdb5432);
      rect(0, H - 6, W, 6, 0xffdb5432);
    }
    if(!opticActive())for (int s : {-1, 1}) {
      rect(399 + 7 * s, 225, 4, 1, cream);
      rect(400, 224 + 7 * s, 1, 4, cream);
    }
    if (targeting.selected >= Targeting::extra) {
      int i = targeting.selected - Targeting::extra;
      if (auto e = encounter(i)) {
        label(322, 86, e->name, 1.5f, cream);
        rect(322, 103, 156 * max(0, e->hp - g.unit(i).damage) / e->hp, 3,
             amber);
      }
    }
    if (targeting.selected >= 0 && targeting.seen[targeting.selected]) {
      V q = (targeting.point() - cam).yaw(-yaw).pitch(-pitch);
      if (q.z > .1f) {
        int x = 400 + sightLens() * q.x / q.z,
            y = 225 - sightLens() * q.y / q.z;
        for (int a : {-1, 1})
          for (int b : {-1, 1}) {
            rect(x + 16 * a - (a > 0 ? 7 : 0), y + 16 * b, 9, 2, cyan);
            rect(x + 16 * a, y + 16 * b - (b > 0 ? 7 : 0), 2, 9, cyan);
          }
      }
    }
    if (!ridge::on(g.p) && jamming() && g.p.z > 81) {
      bezel(222, 46, 356, 46);
      label(240, 56,
            alternativeFeed() ? "INTERCEPTOR   /   CINEMA BYPASS READY"
                              : "INTERCEPTOR   /   SHOOT BOTH FANS",
            1.45, cream);
      for (int i : {0, 1}) {
        rect(242 + 163 * i, 76, 149, 5, 0xff314559);
        rect(242 + 163 * i, 76, (60 - sentryDamage(i)) * 149 / 60, 5, amber);
      }
    }
    string objectives[] = {"01   /   CLIMB RAMP   >   RESTORE RELAY",
                           "02   /   BOARD FREIGHT LIFT", "03   /   ASCENDING",
                           "04   /   TRANSMIT FROM ROOF"};
    ice::glass(498, 12, 284, 41);
    ice::type(510, 25,
              divide::active()?divide::objective():range3d::active(g.p) ? range3d::objective() :
              ridge::on(g.p)   ? "REACH THE SUMMIT RADIO"
              : g.cave.active  ? (g.cave.cleared ? "REACH THE UPPER EXIT"
                                  : g.cave.phase > hollow::shelf(g.p.z)
                                      ? "FOLLOW   /   CLIMB THE ICE"
                                      : "DODGE ICE   /   JUMP THE SLAM")
              : g.transit == 1 ? "BOARD AIRLOCK BEYOND TERMINAL"
              : g.transit == 2 ? "PRESSURE CYCLE"
              : g.transit == 6 ? "EVAC READY   /   RETURN TO TERMINAL"
              : g.transit == 5 ? "AWAIT RESCUE"
              : needsPanel()   ? room().action
              : g.level        ? mission().task[g.step]
              : !g.open        ? "BAY 07   /   PANEL LEFT OF SHUTTER"
              : !g.feed        ? "FEED   /   END OF RIGHT TANK ROW"
                               : objectives[g.stage],
              14, cream, 256);
    if (hurt > .06f) {
      float a = hitBearing - g.angle;
      for (int i = -12; i <= 12; i++) {
        float b = a + i * .021f;
        rect(398 + int(75 * sin(b)), 223 - int(75 * cos(b)), 4, 4, 0xffff5832);
      }
    }
    if (hall::contains(g.p) && !hacking)
      ice::type(232, 66, hall::plan()->name, 14, cyan, 373);
    if (newsTime > 0) {
      bezel(142, 92, 516, 66);
      badge(153, 109, 3);
      label(195, 106,
            "CAR SIX   /   " + to_string(tapeCount()) + " OF 10    + AMMO",
            1.42, amber);
      label(195, 130, feeds[g.level].recording, 1.23, cream);
    }
    if (slideRest > 0) {
      rect(352, 274, 96, 3, ink);
      rect(352, 274, int(96 * (1 - slideRest / 1.35f)), 3, cyan);
    }

    if(divide::active() && !cut)trailRadar();
    int ax=divide::active()?144:16;
    ice::glass(ax, 395, 143, 36);
    ice::type(ax+11, 401, pad.active ? "RIGHT    ARC" : "G    ARC", 14);
    rect(ax+10, 421, int(116 * clamp(1 - g.arcDelay / 5, 0.f, 1.f)), 3, cyan);
    bool axes=divide::usingAxes();
    if(divide::active() && (g.opened & divide::picks)){
      ice::glass(498,373,61,53,axes);
      ice::item(501,372,55,71);
    }
    for (int i = 0; i < 3; i++) {
      int w = clamp(g.weapon - 1, 0, weaponCount - 3) + i;
      ice::glass(567 + i * 69, 373, 61, 53, !axes && g.weapon == w);
      if (g.outfit.guns & (1 << w))
        ice::item(570 + i * 69, 372, 55, gunIcon(w));
    }
    if(axes)ice::type(534,350,divide::anchored || g.grip.mode==4?"ICE GRIP":"ICE PICKS",15);
    else ice::type(583, 350,
              string(guns[g.weapon].name) + "    " + to_string(g.ammo) + " / " +
                  to_string(g.reserve),
              15, cream, 184);
    if (inFreight() && !g.freightRoom.flags)
      label(202, 76, "STORES   /   PLACE CARGO ON STRIPED PAD", 1.55, amber);
    auto hint = prompt();
    if (pad.active && !hint.empty() && !reloadTime) {
      icon(302, 316, 3, playstation());
      hint[0] = ' ';
    }
    if (pad.active && !g.level && !g.open) {
      icon(40, 78, 0, playstation());
      label(60, 72, "JUMP", 1.5);
      icon(132, 78, 3, playstation());
      label(152, 72, "USE", 1.5);
    }
    label(300, 310, reloadTime ? "RELOADING" : hint, 2, amber);
  }
  if (g.level == 5 && g.ruptured && g.p.z >= 95 && g.p.z <= 114 && g.p.x < 14 &&
      !hacking && playing)
    label(266, 62, "BRAKE HOUSE   /   POOL", 1.5f, amber);
  if (playing && g.level == 2 && !g.brood.members[0].age &&
      target.target != 500 && g.p.z > 8 && g.p.z < 25)
    label(240, 65, "LIVE TANK   /   GLASS BREAKABLE", 1.5f, amber);
  if (playing && !handTime && !hacking && !cut) {
    if (currentPool(g.p))
      label(272, 98, "PALM SPRINGS   /   RIVER", 1.45f, cyan);
    else if (inCinema(g.p))
      label(242, 98,
            g.p.x > -21  ? "CINEMA 7   /   FOYER"
            : g.p.z < 83 ? "01   /   LOST VALLEY"
                         : "02   /   NIGHT SERVICE",
            1.54f, amber);
    else if (g.level == 5 && g.p.y > 17.6f && g.p.z > 87 && g.p.z < 94)
      label(245, 98, "WEST   /   SCREENS 1 AND 2", 1.46f, amber);
    if (brewHall(g.p))
      label(258, 98, "BREW 9   /   BOTTLING", 1.52f, amber);
    else if (g.level == 4 && g.p.z > 84 && g.p.z < 104)
      label(240, 98, "WEST   /   FERMENTATION HALL", 1.52f, amber);
  }
  if (playing && g.level == 5 && g.p.x > 14 && g.p.z >= 95 && g.p.z < 105)
    label(240, 65, "FLUMES   /   NORTH THROUGH ARCH", 1.5f, cyan);
  if (playing && braced) {
    rect(260, 332, 281, 25, ink);
    label(268, 338,
          crouch ? (pad.active ? "LT  PEEK    DOWN  EXIT"
                               : "CTRL  PEEK    Q  EXIT")
                 : "EXPOSED",
          1.6, cyan);
  }
  if (playing && noticeTime > 0 && !cut && !hacking)
    label(divide::active()?294:214, 414, notice, 1.48, cyan);
  if(playing && !cut)frost();
}

namespace crew {
void tick(float dt){
 if(!speech.active())return;
 auto &s=speech;
 if(!s.revealing()){
   s.hold+=dt;
   if(s.hold>3.5f)s={};
   return;
 }
 s.cursor=min(float(s.line.size()),s.cursor+dt*32);
 s.beat-=dt;
 if(s.beat<=0){
   int pos=min(int(s.cursor),int(s.line.size())-1);
   s.beat=.14f+.024f*((pos+s.who)%4);
   if(s.line[pos]=='.'){s.beat=.32f;return;}
   if(phreak_audio::device){
     SDL_LockAudioDevice(phreak_audio::device);
     auto &mix=phreak_audio::mixer;
     mix.voices[mix.next++%16]={0,int(44100*s.beat*.92f),
       cast[s.who].pitch*(.93f+.05f*(pos%4)),0,0,.78f,0,true};
     SDL_UnlockAudioDevice(phreak_audio::device);
   }
 }
}
void panel(){
 if(!speech.active())return;
 auto &speaker=cast[speech.who];
 ice::glass(68,303,664,121);
 ice::type(94,315,string(speaker.name)+"   /   "+speaker.role,17,0xff83eaff,380);
 ice::type(504,316,string(pad.active?(playstation()?"TRIANGLE":"Y"):"E")+
     (speech.revealing()?" REVEAL":" CLOSE")+"   /   "+(pad.active?(playstation()?"CIRCLE":"B"):"ESC")+" SKIP",13,0xfffbda73,202);
 size_t begin=0,end=size_t(speech.cursor);
 for(int row=0;row<3 && begin<end;row++){
   size_t stop=speech.line.size();
   if(stop>begin+40)stop=speech.line.rfind(' ',begin+40);
   ice::type(94,341+row*23,speech.line.substr(begin,min(end,stop)-begin),17,0xffffffff,606);
   begin=stop+1;
 }
}
}
