// Survey strips follow the authored path, including its bends and changes in
// height.
namespace field {
int page, cursor, district;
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
  page = 0;
  district = ordinal();
  cursor = g.weapon;
  menu(5);
}
void key(SDL_Keycode k) {
  if (k == SDLK_ESCAPE || k == SDLK_TAB || k == SDLK_m) {
    resume();
    return;
  }
  int d = (k == SDLK_DOWN) - (k == SDLK_UP);
  if (k == SDLK_LEFT || k == SDLK_RIGHT)
    page = (page + (k == SDLK_LEFT ? 3 : 1)) % 4;
  else if ((page == 0 || page == 3) && d)
    district = clamp(district + d, 0, ordinal());
  else if (page == 1 && d)
    cursor = (cursor + d + 6) % 6;
  else if (k == SDLK_RETURN && page == 1) {
    if (cursor < 3)
      equip(cursor);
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
  } else if (k == SDLK_RETURN && page == 2)
    g.lamp = !g.lamp;
  else
    return;
  sound(615, .055, .25);
}
void draw() {
  constexpr U steel = 0xff304959, dark = 0xff081620;
  for (int i = 0; i < N; i++)
    pixels[i] = shade(pixels[i], .24f);
  bezel(36, 23, 728, 404);
  rect(50, 37, 700, 376, dark);
  const char *tabs[] = {"CITY MAP", "INVENTORY", "EQUIPMENT", "JOURNAL"};
  for (int i = 0; i < 4; i++) {
    int x = 58 + i * 172;
    rect(x, 46, 167, 32, i == page ? cyan : steel);
    label(x + 13, 54, tabs[i], 1.8f, i == page ? dark : cream);
  }
  rect(59, 365, 682, 2, steel);
  label(68, 381,
        pad.active ? "BUMPERS   PAGE     D PAD   SELECT     SELECT   CLOSE"
                   : "LEFT RIGHT   PAGE     UP DOWN   SELECT     TAB   CLOSE",
        1.45f, cyan);
  if (page == 0) {
    for (int n = 0; n < 10; n++) {
      int l = sector(n), y = 95 + 26 * n;
      bool known = g.survey[l] != 0;
      if (n == district)
        rect(65, y - 4, 280, 22, steel);
      rect(72, y, 9, 9, l == g.level ? amber : known ? cyan : steel);
      if (g.survey[l] & tapeFlag)
        rect(331, y, 7, 9, amber);
      label(93, y,
            known ? (l ? missions[l - 1].name : "01 / FREIGHT DOCK")
                  : "-- / NO SIGNAL",
            1.45f, n == ordinal() ? amber : cream);
    }
    int l = sector(district);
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
      rect(545 + int(a.x * 5), 323 - i * 9 / 10, 10, 4, a.y > 1 ? cream : cyan);
    }
    if (l == g.level) {
      int x = 550 + clamp(int(g.p.x * 5), -155, 155),
          y = 324 - int(progress() * 194);
      for (int i = 0; i < 17; i++)
        rect(x + int(i * sin(g.angle)), y - int(i * cos(g.angle)), 3, 3, amber);
      rect(x - 4, y - 4, 9, 9, amber);
    }
    if (l == 5 && g.ruptured)
      label(372, 314, "MAIN CLOSED / POOL EAST", 1.4f, amber);
    label(372, 340, to_string(seen * 100 / 216) + "%   MAPPED", 1.5f, amber);
  } else if (page == 1) {
    for (int i = 0; i < 6; i++) {
      int y = 96 + 43 * i;
      rect(74, y, 294, 38, i == cursor ? steel : 0xff122431);
      label(86, y + 11, i < 3 ? guns[i].name : goods[i - 3], 1.65f,
            i == cursor ? amber : cream);
      string count =
          i < 3 ? to_string(i == g.weapon ? g.ammo : g.loaded[i]) + " / " +
                      to_string(i == g.weapon ? g.reserve : g.stock[i])
                : "X " + to_string(g.bag[i - 3]);
      label(265, y + 12, count, 1.55f, cyan);
    }
    if (cursor >= 3) {
      label(405, 112, goods[cursor - 3], 2, cyan);
      label(405, 157,
            cursor == 3   ? "20 HP"
            : cursor == 4 ? "25 HP   /   WARM UP"
                          : "45 HP",
            1.75f);
      label(405, 208,
            cursor == 3   ? "CITRUS   /   330 ML"
            : cursor == 4 ? "BREW 9   /   330 ML"
                          : "OAT BAR   /   65 G",
            1.5f, amber);
      label(405, 308, pad.active ? "CONFIRM   USE" : "ENTER   USE", 1.7f);
      return;
    }
    auto &gun = guns[cursor];
    badge(625, 102, cursor);
    label(407, 115, "WEAPON DATA", 2, cyan);
    label(407, 162, "MAGAZINE   " + to_string(gun.capacity), 1.8f);
    label(407, 198,
          "DAMAGE   " + to_string(gun.damage) + " X " + to_string(gun.pellets),
          1.8f);
    label(407, 234, "RPM   " + to_string(int(60 / gun.cycle)), 1.8f);
    label(407, 308, pad.active ? "CONFIRM   EQUIP" : "ENTER   EQUIP", 1.7f,
          amber);
  } else if (page == 2) {
    label(84, 112, "PERSONAL SYSTEMS", 2, cyan);
    label(84, 163,
          "HEALTH   " + to_string(g.hp) + "     COLD   " +
              to_string(int(g.cold * 100)) + "%",
          2);
    label(84, 206, "CASH   " + to_string(g.credits), 2);
    label(84, 249, g.sold ? "CONCESSION   EMPTY" : "CONCESSION   IN STOCK",
          1.8f);
    label(84, 302, g.lamp ? "LAMP   ON" : "LAMP   OFF", 2, amber);
    label(315, 304, pad.active ? "CONFIRM   TOGGLE" : "ENTER   TOGGLE", 1.6f);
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
    label(84, 258, g.level && g.step ? mission().message : "NO TRANSMISSION",
          1.55f);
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
