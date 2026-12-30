// All distances are metres. X follows the south ridge. Survey Z stays local
// so that walking back across the truss rejoins the original district.
namespace ridge {
const khumbu::Spur *entry() {
  if (!g.cave.active && !g.ascent.remote)
    for (auto &s : khumbu::spurs)
      if (s.level == g.level)
        return &s;
  return nullptr;
}
constexpr int interval = 320, start = 80;
int legs() {
  return g.level == 1 ? 32 : g.level == 5 ? 27 : g.level == 6 ? 25 : 22;
}
float summit() { return start + legs() * interval; }
float origin() {
  return g.level == 1 ? 5670 : g.level == 5 ? 6100 : g.level == 6 ? 6290 : 6710;
}
float axis() { return entry()->z; }
float apron(float z) { return khumbu::anchor(z).x + 3; }
float deck(float z) { return khumbu::anchor(z).y + entry()->rise; }
float cross(V p) { return p.z - axis(); }
int camp(float x) {
  return clamp(int(round((x - start) / interval)), 0, legs());
}
float station(int i) { return start + i * interval; }
float offset(float x) { return x - station(camp(x)); }
bool lab(int i) { return i == legs() || i % 5 == 0; }
float side(int i) { return i % 2 ? -1 : 1; }
bool bridge(V p) {
  return entry() && abs(cross(p)) <= 1.35f && p.x >= apron(p.z) &&
         p.x < start && p.y >= deck(p.z) - .7f;
}
bool on(V p) { return entry() && (p.x >= start || bridge(p)); }
float bridgeY(float x, float z) {
  return deck(z) +
         (deck(axis()) - deck(z)) * clamp((x - apron(z)) / 6, 0.f, 1.f) +
         .15f * max(0.f, x - 12);
}
float datum() { return bridgeY(start, axis()); }
float sample(float i, float j) {
  int a = int(i), b = int(j);
  float u = i - a, v = j - b;
  return (khumbu::at(a, b) * (1 - u) + khumbu::at(a + 1, b) * u) * (1 - v) +
         (khumbu::at(a, b + 1) * (1 - u) + khumbu::at(a + 1, b + 1) * u) * v;
}
// Flatten the central traverse and cut switchbacks into the measured relief.
// Preserve full DEM heights on the flanks.
float height(float x, float z) {
  float d = clamp(x - start, 0.f, summit() - start);
  float w = z - axis(), a = abs(w),
        j = 529 + (summit() - start - d) / khumbu::metres;
  float low = datum(), high = khumbu::at(516, 529) - origin();
  int n = int(d / interval);
  float u = d - n * interval;
  // Preserve the changing grade of the actual south approach. The surveyed
  // camps and the summit pin the endpoints, even above the steep icefall.
  auto stationHeight = [&](int i) {
    float entryHeight = sample(516, 529 + legs() * interval / khumbu::metres);
    float surveyed =
        sample(516, 529 + (legs() - i) * interval / khumbu::metres);
    float fraction =
        (surveyed - entryHeight) / (khumbu::at(516, 529) - entryHeight);
    return low + (high - low) * (.74f * i / legs() + .26f * fraction);
  };
  float foot = stationHeight(n);
  float grade = stationHeight(min(n + 1, legs())) - foot;
  float climb = clamp((u - 14) / 292.f, 0.f, 1.f);
  float bypass = clamp((a - 5) / 11, 0.f, 1.f);
  float lip = 144 + 8 * (n % 4);
  float step =
      bypass * clamp((u - lip + 12) / 24, 0.f, 1.f) + (1 - bypass) * (u >= lip);
  float h = foot + (grade - 5) * climb + 5 * step;

  float rough = clamp((a - 6) / 16, 0.f, 1.f);
  rough *= clamp((abs(offset(x)) - 14) / 9, 0.f, 1.f);
  h +=
      rough * (1.4f * sin(x * .133f + z * .3f) + .55f * cos(w * .6f - x * .2f));
  float dem = sample(516 - w / khumbu::metres, j) - origin();
  float mix = clamp((a - 26) / 60, 0.f, 1.f);
  return h + (dem - h) * mix;
}
float lip(int n) { return station(n) + 144 + 8 * (n % 4); }
float fissure(int n) { return station(n) + 68 + (n % 3) * 10; }
bool crack(float x, float w) {
  int n = int((x - start) / interval);
  return n >= 0 && n < legs() && x >= fissure(n) && x < fissure(n) + 6 &&
         abs(w) < 26 && abs(w - side(n) * 8) > 1.f && abs(w + side(n) * 18) > 2;
}
bool indoors(V p) {
  if (!entry() || p.x < start)
    return false;
  float d = offset(p.x), w = cross(p) * side(camp(p.x));
  if (lab(camp(p.x)) && d >= 6 && d <= 13 && w >= 5 && w <= 13.5f)
    return true;
  return d >= 1 && d <= 13 && w >= -5 && w <= 5;
}
bool blocked(V p) {
  int i = camp(p.x);
  float d = offset(p.x), w = cross(p) * side(i);
  if (lab(i) && w > 4.55f && w <= 14 && d > 5.55f && d < 13.45f) {
    if (w < 5.6f)
      return abs(d - 9.5f) > 1;
    return d < 6.46f || d > 12.54f || w > 13.05f || (d < 7.6f && w < 10) ||
           hypot(d - 9.5f, w - 10) < 1.1f;
  }
  if (d < .6f || d > 13.4f || abs(w) > 5.4f)
    return false;
  if (abs(w) > 4.55f || ((d < 1.5f || d > 12.5f) && abs(w) > .94f))
    return true;
  if (abs(d - 7) < .42f && w < .9f)
    return true;
  return (d > 2 && d < 5.8f && w < -3) || (d > 8 && d < 12 && w < -3) ||
         (abs(d - 5) < 1.6f && w > 3.5f);
}
float floorAt(V p) {
  if (p.x < start)
    return bridgeY(p.x, p.z);
  return height(p.x, p.z) - (crack(p.x, cross(p)) ? 19 : 0);
}
bool validAt(V p) {
  if (p.x < start)
    return bridge(p);
  return p.x <= summit() + 16 && abs(cross(p)) < 26 && !blocked(p) &&
         p.y >= floorAt(p) - .28f;
}
bool axes() {
  if (!entry() || g.p.x < start || g.grip.mode || abs(g.vy) > .01f)
    return false;
  int n = int((g.p.x - start) / interval);
  float d = lip(n) - g.p.x;
  return n < legs() && d > 0 && d < 2 && abs(cross(g.p)) < 5;
}
V console(int i) {
  return {station(i) + 5, height(station(i), axis()), axis() + 4 * side(i)};
}
bool atConsole() {
  return indoors(g.p) && (g.p - console(camp(g.p.x))).len() < 2.3f;
}
bool summitRadio() { return indoors(g.p) && camp(g.p.x) == legs(); }
struct Slide {
  int level = -1, leg = -1;
  float time = 0;
  bool hit = false;
} slide;
float front() { return 30 - (slide.time - 3) * 13; }
bool warning() {
  return slide.level == g.level && slide.time > 0 && slide.time < 8;
}
string hint() {
  if (g.p.x>=start && g.p.x<start+14 && indoors(g.p))return "E   /   ENTER EVEREST RANGE";
  if (axes())
    return "E   /   PLANT ICE AXES";
  if (atConsole())
    return summitRadio() ? "E   /   TRANSMIT AND RETURN"
                         : "E   /   WARM UP AND SAVE";
  if (warning())
    return "AVALANCHE   /   CLEAR THE GULLY";
  if (g.p.x < start)
    return "EVEREST   /   FOLLOW THE TRUSS";
  int i = camp(g.p.x);
  if (indoors(g.p))
    return i == legs() ? "SUMMIT   /   USE THE RADIO"
                       : "HEATED REFUGE   /   RADIO INSIDE";
  return to_string(int(origin() + g.p.y)) + " M   /   CAMP " + to_string(i) +
         "   /   " + to_string(int(max(0.f, summit() - g.p.x))) +
         " M TO SUMMIT";
}
} // namespace ridge
