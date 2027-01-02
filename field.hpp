// Survey strips follow the authored path, including its bends and changes in
// height.
namespace field {
int page, cursor, district, row, cell;
bool grid;
float turn = 0, zoom = 0;
int gunSlot(int i) { return i < 3 ? i : i - 3; }
bool weaponSlot(int i) { return i < 3 || i >= 6; }
bool available(int i) {
  if(i==11)return divide::active() && (g.opened & divide::picks);
  return weaponSlot(i) ? (g.outfit.guns & (1u << gunSlot(i))) != 0
                       : g.bag[i - 3] > 0;
}
int sector(int n) { return n ? campaign[n - 1] : 0; }
int ordinal() {
  for (int n = 1; n < 10; n++)
    if (sector(n) == g.level)
      return n;
  return 0;
}
float progress() {
  if (!g.level)
    return clamp((g.p.z + 22.f) / 71.f, 0.f, .999f);
  auto &p = mission().path;
  int i = 0;
  while (i < 8 && g.p.z >= p[i + 1].z)
    ++i;
  return clamp((i + (g.p.z - p[i].z) / (p[i + 1].z - p[i].z)) / 9.f, 0.f,
               .999f);
}
void survey() { g.survey[g.level] |= 1u << int(progress() * 27); }
void open() {
  survey();
  page = 1;
  grid = false;
  row = cell = 0;
  turn = zoom = 0;
  district = ordinal();
  cursor = divide::axesOut ? 11 : g.weapon < 3 ? g.weapon : g.weapon + 3;
  menu(5);
}
void key(SDL_Keycode k) {
  if(page==2 && (k==SDLK_EQUALS || k==SDLK_MINUS)){
    zoom=clamp(zoom+(k==SDLK_EQUALS?.25f:-.25f),0.f,1.f);
    return;
  }
  if (k == SDLK_ESCAPE && page == 2 && grid) {
    grid = false;
    return;
  }
  if (k == SDLK_ESCAPE || k == SDLK_TAB || k == SDLK_m) {
    resume();
    return;
  }
  int d = (k == SDLK_DOWN) - (k == SDLK_UP);
  int h = (k == SDLK_RIGHT) - (k == SDLK_LEFT);
  if (k == SDLK_q || k == SDLK_e || (h && page != 2 && page != 1)) {
    page = (page + ((k == SDLK_q || h < 0) ? 3 : 1)) % 4;
    grid = false;
  } else if (page == 2) {
    if (k == SDLK_r)
      turn += 1.57f;
    else if (grid) {
      if (k == SDLK_RETURN) {
        if (g.outfit.selected(row,cell) == cell)
          g.outfit.remove(row,cell);
        else if (!g.outfit.wear(row, cell)) {
          sound(123, .11);
          return;
        }
        grid = false;
      } else
        cell = (cell + 12 + h + d * 4) % 12;
    } else if (d)
      row = (row + d + 5) % 5;
    else if (h || k == SDLK_RETURN) {
      grid = true;
      cell = max(0, g.outfit.worn[row]);
    }
  } else if ((page == 0 || page == 3) && d)
    district = clamp(district + d, 0, 9);
  else if (page == 1 && (h || d))
    cursor = (cursor + 12 + h + 4 * d) % 12;
  else if (k == SDLK_RETURN && page == 1) {
    if (!available(cursor)) {
      sound(120, .1);
      return;
    }
    if(cursor==11){
      divide::axesOut=!divide::axesOut;
      reloadTime=flash=::zoom=0;
      targeting={};
      if(divide::axesOut)catchIceWall(Z.yaw(g.angle));
    } else if (weaponSlot(cursor))
      equip(gunSlot(cursor));
    else {
      int k = cursor - 3;
      if (!g.bag[k]) {
        sound(135, .14);
        return;
      }
      g.snack = k;
      --g.bag[k];
      g.sip = 2.25f;
    }
    resume();
    return;
  } else
    return;
  sound(615, .055, .25);
}
void draw() {
  constexpr U steel = 0xff304959, dark = 0xff081620;
  using namespace ice;
  bars(page);
  if (divide::active() && (page == 0 || page == 3)) {
    label(70, 95, page ? "TRANSMISSIONS" : "SOUTH FACE", 1.7, cyan);
    for (int i = 0; i < 3; i++) {
      bool live = g.ascent.flags & (1 << i);
      label(70, 130 + 54 * i, divide::passes[i].title, 1.56,
            live ? cyan : cream);
      label(70, 149 + 54 * i, live ? "ONLINE   /   BYPASS OPEN" : "OFFLINE",
            1.25, live ? cream : amber);
      if (page == 3 && live)
        label(290, 130 + 54 * i, divide::passes[i].message, 1.12);
    }
    if (!page) {
      for (int y = 0; y < 124; y++)
        for (int x = 0; x < 176; x++) {
          float h = divide::raw(816 + x * 14, 2160 - y * 16);
          int light = clamp(int((h + 200) * .066f), 0, 144);
          rect(360 + 2 * x, 97 + 2 * y, 2, 2,
               int(h / 25) % 4 ? rgb(18 + light, 36 + light, 82 + light)
                               : steel);
        }
      auto marker = [](V p, int r, U c) {
        rect(360 + int((p.x - 816) / 7) - r, 97 + int((2160 - p.z) / 8) - r,
             2 * r, 2 * r, c);
      };
      for (int i = 0; i < 3; i++)
        marker(divide::point(i, 0, 0), 4,
               g.ascent.flags & (1 << i) ? cyan : cream);
      for(int i=0;i<3;i++)marker(divide::camps[i],3,g.ascent.flags&divide::rescued(i)?cyan:0xffff4747);
      label(70,289,"SOS / "+to_string(divide::survivors())+" OF 6 LOCATED",1.25,cream);
      for(auto p:divide::sites)marker(p,3,steel);
      marker(divide::village(),3,steel);
      marker(divide::destination(),5,cyan);
      marker(divide::beacon, 4, cream);
      marker(g.p, 3, amber);
    }
    int elapsed=int(g.journeySeconds);
    label(70,344,"ACTIVE TIME  "+to_string(elapsed/3600)+"H "+to_string(elapsed/60%60)+"M",1.15,cream);
    label(70, 317, divide::objective(), 1.25, amber);
    return;
  }
  if (page == 0) {
    for (int n = 0; n < 10; n++) {
      int l = sector(n), y = 95 + 26 * n;
      bool known = g.survey[l] != 0;
      if (n == district)
        rect(65, y - 4, 280, 22, steel);
      rect(72, y, 9, 9, l == g.level ? amber : known ? cyan : steel);
      if (g.survey[l] & dispatch::sent)
        rect(318, y, 7, 9, cyan);
      if (g.survey[l] & tapeFlag)
        rect(331, y, 7, 9, amber);
      label(93, y,
            known ? (l ? missions[l - 1].name : "01 / FREIGHT DOCK")
                  : "-- / NO SIGNAL",
            1.45f, n == ordinal() ? amber : cream);
    }
    int l = sector(district);
    if (l == g.level && range3d::active(g.p)) {
      using namespace range3d;
      label(372, 95, "EVEREST   /   VALLEY SURVEY", 1.6f, cyan);
      float left = clamp(g.p.x - 420, -450.f, peak - 850);
      auto mx = [&](float x) { return 375 + int((x - left) * .4f); };
      auto my = [](float z) { return 223 - int((z - centre) * .56f); };
      for (int i = 0; i < 340; i++) {
        float x = left + i * 2.5f;
        for (int y = -92; y < 93; y += 4) {
          float z = centre + y / .56f;
          float d = abs(z - channel(x));
          if (d > 145)
            continue;
          rect(375 + i, 223 - y, 1, 4,
               ravine(x, z) ? dark
               : d < 6      ? cyan
               : d < 80     ? steel
                            : 0xff19293b);
        }
      }
      for (int i = 0; i < 3; i++) {
        int u = mx(sites[i].x);
        if (u < 375 || u > 715)
          continue;
        rect(u - 5, 218, 10, 10, (g.ascent.flags & (1 << i)) ? cyan : cream);
        label(u - 13, 194, i == 0 ? "BASE" : i == 1 ? "RAIL" : "LAB", 1.2f);
        if (i == 1) {
          rect(u, 139, 2, 80, cream);
          label(u - 17, 125, "BAY 07", 1.15, amber);
        }
      }
      for (int n = 1; n <= 16; n++) {
        V p = origin(n);
        int x = mx(p.x);
        if (x >= 375 && x <= 715)
          rect(x - 4, my(p.z) - 4, 8, 8, cyan);
      }
      int x = mx(g.p.x), y = my(g.p.z);
      rect(x - 4, y - 4, 9, 9, amber);
      for (int i = 0; i < 14; i++)
        rect(x + int(sin(g.angle) * i), y - int(cos(g.angle) * i), 2, 2, amber);
      label(372, 329, objective(), 1.38, cream);
      label(372, 349,
            string(g.ascent.flags & 1 ? "CRAMPONS  " : "") +
                (g.ascent.flags & 2 ? "AXES  " : "") +
                (g.ascent.flags & 4 ? "RELAY ONLINE" : ""),
            1.36, cyan);
    } else if (l == g.level && ridge::on(g.p)) {
      int n = clamp(int((g.p.x - ridge::start) / ridge::interval), 0,
                    ridge::legs() - 1);
      label(372, 95, "EVEREST   /   SOUTH RIDGE", 1.6f, cyan);
      label(372, 122,
            "CAMP " + to_string(n) + "   >   " +
                (n + 1 == ridge::legs() ? string("SUMMIT") : to_string(n + 1)),
            1.65f, cream);
      auto px = [&](float x) {
        return 390 + int(clamp(x - ridge::station(n), 0.f, 320.f));
      };
      rect(390, 174, 320, 104, steel);
      rect(px(ridge::fissure(n)), 174, 6, 104, dark);
      for (float w : {8.f, -18.f})
        rect(px(ridge::fissure(n)) - 2, 222 + int(w * 2 * ridge::side(n)), 10,
             7, cyan);
      rect(px(ridge::lip(n)), 196, 5, 60, cream);
      rect(635, 174, 27, 104, 0xffa43a57);
      for (int x : {390, 698})
        rect(x, 216, 12, 20, cyan);
      rect(px(g.p.x) - 4, 222 + int(ridge::cross(g.p) * 2), 8, 8, amber);
      label(372, 292, "CYAN  /  REFUGE + BRIDGES", 1.4f, cyan);
      label(372, 315, "WHITE  /  ICE FACE      RED  /  SLIDE", 1.4f, cream);
      label(372, 340,
            to_string(int(ridge::origin() + g.p.y)) + " M   /   " +
                to_string(int(max(0.f, ridge::summit() - g.p.x))) + " M LEFT",
            1.5f, amber);
    } else {
      label(372, 95, "SURVEY   /   STREET TRACE", 1.5f, cyan);
      auto point = [l](float t) {
        if (!l)
          return V{0, 0, t * 71 - 22};
        int j = min(8, int(t * 9));
        auto &p = missions[l - 1].path;
        float f = t * 9 - j;
        return V{p[j].x + (p[j + 1].x - p[j].x) * f,
                 p[j].y + (p[j + 1].y - p[j].y) * f, 0};
      };
      int seen = 0;
      for (int i = 0; i < 216; i++) {
        float t = i / 216.f;
        bool known = g.survey[l] & (1u << (i / 8));
        if (known)
          ++seen;
        if (!known)
          continue;
        V a = point(t);
        rect(545 + int(a.x * 5), 323 - i * 9 / 10, 10, 4,
             a.y > 1 ? cream : cyan);
      }
      if (l == g.level) {
        int x = 550 + clamp(int(g.p.x * 5), -155, 155),
            y = 324 - int(progress() * 194);
        for (int i = 0; i < 17; i++)
          rect(x + int(i * sin(g.angle)), y - int(i * cos(g.angle)), 3, 3,
               amber);
        rect(x - 4, y - 4, 9, 9, amber);
      }
      if (l == 5 && g.ruptured)
        label(372, 314, "MAIN CLOSED / POOL EAST", 1.4f, amber);
      label(372, 340, to_string(seen * 100 / 216) + "%   MAPPED", 1.5f, amber);
    }
  } else if (page == 1) {
    photo(35, 87, 280);
    for (int i = 0; i < 12; i++) {
      int x = 333 + i % 4 * 103, y = 91 + i / 4 * 59;
      glass(x, y, 94, 54, i == cursor);
      if (available(i)) {
        item(x + 16, y - 5, 64, 60 + i);
        if (!weaponSlot(i))
          type(x + 59, y + 34, "x" + to_string(g.bag[i - 3]), 16);
      }
    }
    glass(330, 272, 406, 89);
    if (!available(cursor)) {
      type(360, 300, "EMPTY SLOT", 20);
      return;
    }
    item(337, 275, 84, 60 + cursor);
    if(cursor==11){
      type(430,287,"ICE PICKS",22);
      type(430,322,divide::axesOut?"STOW PICKS":"EQUIP FOR STEEP ICE",15);
      return;
    }
    type(426, 283,
         weaponSlot(cursor) ? guns[gunSlot(cursor)].name : goods[cursor - 3],
         20, cream, 214);
    type(648, 284,
         weaponSlot(cursor) ? to_string(gunSlot(cursor) == g.weapon
                                            ? g.ammo
                                            : g.clip(gunSlot(cursor))) +
                                  " / " +
                                  to_string(gunSlot(cursor) == g.weapon
                                                ? g.reserve
                                                : g.supply(gunSlot(cursor)))
                            : "x" + to_string(g.bag[cursor - 3]),
         19, cream, 80);
    type(429, 318,
         weaponSlot(cursor) ? "EQUIP WEAPON"
         : cursor == 3      ? "RESTORES 20 HP"
         : cursor == 4      ? "25 HP AND WARMTH"
                            : "RESTORES 45 HP",
         15, cream, 285);
  } else if (page == 2) {
    for (int i = 0; i < 320; i++) {
      float a = i * pi / 160;
      rect(135 + int(90 * cos(a)), 359 + int(10 * sin(a)), 5, 3, 0xffccccff);
    }
    auto preview=g.outfit;
    if(grid)preview.wear(row,cell);
    constexpr float focus[]={1.665f,1.25f,.685f,.18f,1.245f};
    turntable(pi + .26f + turn + (row == 4 ? pi : 0),preview.worn,zoom,focus[row],preview.eyewear());
    type(43, 129, pad.active ? "RS ZOOM" : "+/- ZOOM", 12, cream);
    type(43, 94, pad.active ? "LEFT STICK" : "R", 13,
         cream);
    type(43, 111, "ROTATE", 12, cream);
    for (int j = 0; j < 5; j++) {
      int y = 103 + j * 50;
      glass(250, y, 155, 42, j == row);
      int worn=j==0 && g.outfit.worn[j]<0 ? g.outfit.eyewear() : g.outfit.worn[j];
      if(worn>=0)item(252,y-1,44,j*12+worn);
      type(300, y + 13, slotName[j], 16, cream, 97);
    }
    for (int i = 0; i < 12; i++) {
      int x = 426 + (i % 4) * 82, y = 98 + (i / 4) * 64;
      glass(x, y, 74, 57, grid && cell == i);
      if (g.outfit.has(row, i))
        item(x + 6, y - 2, 62, row * 12 + i);
      if (i == g.outfit.selected(row,i))
        rect(x + 25, y + 52, 22, 3, cyan);
    }
    int n = grid ? cell : row==0 && g.outfit.worn[0]<0 ? g.outfit.eyewear() : g.outfit.worn[row];
    glass(423, 297, 321, 62);
    if (n < 0)
      type(445, 319, row == 0 || row == 4 ? "NONE" : "THERMAL BASE", 16);
    else if (g.outfit.has(row, n)) {
      item(428, 298, 60, row * 12 + n);
      type(493, 308, garment[row][n], 18, cream, 238);
      type(494, 334,
           n == g.outfit.selected(row,n) ? "SELECT TO REMOVE" : "SELECT TO EQUIP", 13,
           cyan);
    } else
      type(454, 319, "SEARCH GEAR VAULTS", 16);
  } else {
    label(84, 110, "ACTIVE LEAD", 2, cyan);
    const char *dock[] = {"OPEN THE FREIGHT SHUTTER", "CONNECT THE FEEDER",
                          "RESTORE THE EXCHANGE", "REACH THE ROOF"};
    label(84, 156,
          g.level ? mission().task[clamp(g.step, 0, 2)]
                  : dock[!g.open    ? 0
                         : !g.feed  ? 1
                         : !g.stage ? 2
                                    : 3],
          1.7f);
    label(84, 184, feeds[g.level].lead, 1.45f, cream);
    label(84, 218, "LAST CONTACT", 2, cyan);
    int logLevel = sector(district);
    ice::type(345, 218,
              g.survey[logLevel] & dispatch::sent ? "RETURN LINE   /   SENT"
              : g.survey[logLevel] & tapeFlag     ? "TAKE TAPE TO ENTRY HANDSET"
                                                  : "RETURN LINE   /   NO TAPE",
              14, amber, 365);
    ice::type(84, 258,
              g.survey[logLevel] & dispatch::sent
                  ? dispatch::routes[logLevel].reply
              : g.level && g.step ? mission().message
                                  : "NO TRANSMISSION",
              14, cream, 624);
    if (g.survey[g.level] & callLogged)
      label(84, 287, tenants[g.level].name, 1.45f, cyan);
    badge(632, 95, 3);
    label(506, 106, "TAPES  " + to_string(tapeCount()) + " / 10", 1.46, amber);
    int chapter = sector(district);
    label(84, 310, chapter ? missions[chapter - 1].name : "01 / FREIGHT DOCK",
          1.46, amber);
    label(505, 310, "UP DOWN   ARCHIVE", 1.33, cream);
    label(84, 340,
          (g.survey[chapter] & tapeFlag)
              ? string(feeds[chapter].recording)
              : "FIND TAPE   /   " + string(feeds[chapter].hint),
          1.36, cyan);
    label(400, 287,
          g.secret == 2 ? "LOCAL RECORDS   RECOVERED"
                        : "LOCAL RECORDS   MISSING",
          1.28f, amber);
  }
}
} // namespace field
