// The top bit travels with each district's existing survey record.
namespace dispatch {
constexpr unsigned sent = 1u << 31;
struct Line {
  const char *service;
  const char *reply;
  int channel;
};
constexpr Line routes[] = {
    {"FREIGHT", "VENN / I FOUND THEIR TIMECARDS IN THE INCINERATOR.", 17},
    {"TUNNEL", "NIX / THE DRIVER IS ALIVE. I CAN HEAR HIM KNOCKING.", 31},
    {"INTAKE", "DR WU / I HAVE THEIR DENTAL FILES. SENDING COPIES.", 9},
    {"BROADCAST", "DOT / EVERY STATION HAS A COPY. GO LIVE.", 44},
    {"BREWERY", "ORTIZ / WE CUT THE INTAKE BEFORE THE NIGHT SHIFT.", 22},
    {"TRANSIT", "LIN / CAR SIX IS EMPTY. THERE IS BLOOD ON THE STAIRS.", 36},
    {"WEATHER", "BASU / THE RESCUE PILOT HAS THE REAL WEATHER NOW.", 12},
    {"NIGHT WARD", "REED / TWELVE WALKING. TWO MORE ON THE LIFT.", 39},
    {"MAST", "OKAFOR / WE CAN KEEP YOU ON AIR FOR ELEVEN MINUTES.", 26},
    {"NURSERY", "NELL / THE LAST TWO TANKS HAVE CHILDREN IN THEM.", 6}};
int dial;
bool ready() { return (g.survey[g.level] & (sent | tapeFlag)) == tapeFlag; }
int count() {
  int n = 0;
  for (auto s : g.survey)
    n += bool(s & sent);
  return n;
}
int error() { return abs(dial - routes[g.level].channel); }
void begin() {
  dial = 24;
  menu(9);
}
void key(SDL_Keycode k) {
  if (k == SDLK_ESCAPE) {
    resume();
    return;
  }
  if (k == SDLK_RETURN) {
    if (error()) {
      sound(92, .16);
      return;
    }
    if (ready()) {
      g.survey[g.level] |= sent | callLogged;
      g.credits += 2;
      saveGame();
      announce(routes[g.level].reply);
      noticeTime = 6;
    }
    resume();
    return;
  }
  int step = (k == SDLK_RIGHT) - (k == SDLK_LEFT) +
             5 * ((k == SDLK_UP) - (k == SDLK_DOWN));
  if (step) {
    dial = clamp(dial + step, 0, 48);
    sound(220 + 12 * (48 - error()), .055);
    if (!error())
      pad.pulse(0);
  }
}
} // namespace dispatch
