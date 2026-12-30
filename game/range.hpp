// Shared survey. x runs uphill in metres, z runs west. Dock floor = 5520m.
namespace range3d {
constexpr float centre = -176, peak = 10240;
constexpr int pitchM = 32;
constexpr V sites[] = {{-384, -156, centre}, {0, 0, centre}, {384, 80, centre}};
constexpr const char *names[] = {"BASE CAMP", "FREIGHT TERMINAL",
                                 "KHUMBU ICEFALL"};
bool active(V p) {
  return (!g.level || g.ascent.remote) && !g.cave.active && p.z <= -21.5f;
}
int nearest(float x) { return x < -192 ? 0 : x < 192 ? 1 : 2; }
float balance(float a) { return clamp(a, 0.f, 1.f); }
float dem(float x, float z) {
  return ridge::sample(516 - (z - centre) / khumbu::metres,
                       529 + (peak - x) / khumbu::metres) -
         5520;
}
float grade(float x) {
  if (x < -384)
    return -156;
  if (x <= 0)
    return -156 * balance((-x - 32) / 320);
  if (x <= 416)
    return 80 * balance((x - 32) / 320);
  float t = balance((x - 416) / (peak - 416));
  return 80 + (.76f * t + .24f * (dem(x, centre) - dem(416, centre)) /
                              (dem(peak, centre) - dem(416, centre))) *
                  (dem(peak, centre) - 80);
}
float channel(float x) {
  return centre + balance((x - 420) / 80) * balance((peak - x) / 100) *
                      (48 * sin(x * .004f) + 25 * sin(x * .014f));
}
// Uplink shelters occupy the same coordinates regardless of entry district.
int link() {
  return g.level == 1 ? 1 : g.level == 5 ? 3 : g.level == 6 ? 4 : 6;
}
int post(float x) { return clamp(int(round(x / 640)), 1, 16); }
V origin(int n) { return {640.f * n, grade(640.f * n), channel(640.f * n)}; }
V relative(V p) {
  int i = post(p.x);
  V d = p - origin(i);
  d.z *= ridge::side(i);
  return d;
}
bool radio(V p) { return (relative(p) - V{5, 0, 4}).len() < 2.3f; }
float split(float z) { return 220 + 12 * sin(z * .049f); }
bool ravine(float x, float z) {
  return abs(x - split(z)) < 4 && abs(z - centre - 54) > 3 &&
         abs(z - centre + 39) > 3;
}
float iceX(float x, float z) {
  float base = x < 640 ? 298.f : floor(x / 640) * 640 + 318;
  return base + 5 * sin(z * .08f);
}
float cliff(float x, float z) { return x - iceX(x, z); }
float surfaceY(float x, float z) {
  float w = z - channel(x), a = abs(w);
  float mask = balance((a - 6) / 55);
  float land = grade(x);
  float relief = dem(x, z) - dem(x, centre);
  float ripple =
      sin(x * .064f + w * .085f) * 2 + cos(x * .027f - w * .11f) * 2.6f;
  float h = land + mask * (clamp(relief * .13f, -18.f, 18.f) + ripple);
  float d = cliff(x, z);
  // The first headwall needs axes. Higher ones taper into a side traverse.
  float steep = x < 640 ? 1 : balance((58 - a) / 22);
  h += (d >= 0 ? 6.f : 0.f) * balance(1 - d / 68) * steep;
  float edge = balance((a - 95 - 14 * sin(x * .05f)) / 60);
  h += edge * edge * 39 + max(0.f, -x - 442) * 1.75f;
  float foundation = balance((max(abs(x - sites[nearest(x)].x), a) - 23) / 10);
  h = land + (h - land) * foundation;
  // Graded terminal approach, connecting directly to the original freight yard.
  h *= balance((max(abs(x) - 8, centre - z)) / 18);
  if (x > 550) {
    V c = origin(post(x));
    float f = balance((max(abs(x - c.x), abs(z - c.z)) - 16) / 12);
    h = c.y + (h - c.y) * f;
  }
  return h;
}
float floorY(V p) { return surfaceY(p.x, p.z) - (ravine(p.x, p.z) ? 22 : 0); }
V sitePoint(int i, float x, float z) { return sites[i] + V{x, 0, z}; }
V console(int i) { return sitePoint(i, -3, 6); }
V stop(int i) { return sitePoint(i, 0, -12); }
bool inside(V p) {
  if (p.x > 550) {
    V d = relative(p);
    return d.x > 1 && d.x < 13 && abs(d.z) < 5;
  }
  V d = p - sites[nearest(p.x)];
  return abs(d.x) < 7 && abs(d.z - 5) < 6;
}
bool solid(V p) {
  if (p.x > 550) {
    V q = relative(p);
    float d = q.x, w = q.z;
    if (d < .6f || d > 13.4f || abs(w) > 5.4f)
      return false;
    return abs(w) > 4.55f || ((d < 1.5f || d > 12.5f) && abs(w) > .94f) ||
           (abs(d - 7) < .42f && w < .9f) || (d > 2 && d < 5.8f && w < -3) ||
           (d > 8 && d < 12 && w < -3) || (abs(d - 5) < 1.6f && w > 3.5f);
  }
  int i = nearest(p.x);
  V d = p - sites[i];
  float x = d.x, z = d.z;
  if (abs(x) > 7.42 || z < -1.42 || z > 11.42)
    return false;
  if (abs(x) > 6.52)
    return true;
  if (z < -.5 || z > 10.5)
    return abs(x) > 1.31;
  if (abs(x + 3) < 1.44f && abs(z - 6) < .95f)
    return true;
  if (i == 0)
    return abs(x) > 4.9f && z > 1 && z < 9;
  if (i == 1)
    return x > 2 && x < 5.9 && z > 2 && z < 8;
  return hypot(x - 3.6f, z - 5) < 1.9f;
}
bool validAt(V p) {
  if (p.z > -48 &&
      (g.ascent.remote || ((g.ascent.flags & 16) && !(g.ascent.flags & 4))))
    return false;
  if (p.z > -24 && abs(p.x) > 2.65)
    return false;
  if (p.z > -60 && abs(p.x) > 6.45)
    return false;
  if (p.x > peak + 18 || p.x < -446 || abs(p.z - channel(p.x)) > 155)
    return false;
  if (p.x > 170 && !(g.ascent.flags & 1))
    return false;
  if (p.x > 307 && !(g.ascent.flags & 2))
    return false;
  if (p.x > 419 && !(g.ascent.flags & 4))
    return false;
  return !solid(p) && p.y >= floorY(p) - .32f;
}
bool ice(V p) {
  float d = cliff(p.x, p.z);
  return active(p) && d < 0 && d > -2.1f &&
         abs(p.z - channel(p.x)) < (p.x < 640 ? 105 : 34) && abs(g.vy) < .01f;
}
V rideAt(int line, float t) {
  V p = stop(line) * (1 - t) + stop(line + 1) * t;
  p.y += sin(pi * t) * 34;
  return p;
}
V walker(int j, float progress) {
  float x = -381 + progress * 760 - j * 2;
  float z = centre + 17 + sin(x * .041f) * 6 +
            balance((x - 128) / 55) * balance((299 - x) / 52) * 37;
  float approach = balance((x - 164) / 30) * balance((267 - x) / 24);
  z += approach * (centre + 54 - z);
  return {x, surfaceY(x, z), z};
}
} // namespace range3d
namespace range3d {
bool panel() { return (g.p - console(nearest(g.p.x))).len() < 2.8f; }
int lineAt() {
  for (int i : {0, 1, 2})
    if ((g.p - stop(i)).len() < 3.2f)
      return i == 1 ? (sin(g.angle) > 0 ? 2 : -1) : i == 0 ? 1 : -2;
  return 0;
}
string objective() {
  if (g.p.x > 520)
    return "SUMMIT   /   FOLLOW THE POLES";
  if (!(g.ascent.flags & 1))
    return "BASE CAMP   /   GET CRAMPONS";
  if (!(g.ascent.flags & 2))
    return "FREIGHT   /   COLLECT AXES";
  if (!(g.ascent.flags & 4))
    return "ICE LAB   /   RESTORE POWER";
  return "FREIGHT   /   NORTH TO BAY 07";
}
string hint() {
  if (g.ascent.riding)
    return "CABLE CAR   /   " +
           string(names[g.ascent.riding > 0 ? g.ascent.riding
                                            : -g.ascent.riding - 1]);
  int i = nearest(g.p.x);
  if (g.ascent.remote && ((g.p - stop(2)).len() < 3.2f || radio(g.p)))
    return "E   /   RETURN TO DISTRICT";
  if (radio(g.p) && g.p.x < peak - 10)
    return "E   /   WARM UP AND SAVE";
  if (g.p.z > -58 && !(g.ascent.flags & 4))
    return "BAY 07   /   POWER THE ICE LAB";
  if (panel()) {
    if (i && !(g.ascent.flags & (1 << (i - 1))))
      return objective();
    if (g.ascent.flags & (1 << i))
      return "E   /   WARM UP AND SAVE";
    return i == 0   ? "E   /   TAKE CRAMPONS"
           : i == 1 ? "E   /   TAKE AXES + POWER LINE"
                    : "E   /   START ICEFALL RELAY";
  }
  if (auto car = lineAt()) {
    if (!(g.ascent.flags & (1 << abs(car))))
      return "RESTORE POWER AT UPPER STATION";
    return "E   /   RIDE TO " + string(names[car > 0 ? car : -car - 1]);
  }
  if (ice(g.p) && (g.ascent.flags & 2))
    return "E   /   PLANT ICE AXES";
  if (g.p.x > peak - 10)
    return "E   /   SEND SUMMIT SIGNAL AND RETURN";
  if (g.ascent.slide > 0 && g.ascent.slide < 8)
    return "AVALANCHE   /   LEAVE THE CHUTE";
  if (g.p.x > 520)
    return to_string(int(peak - g.p.x)) + " M TO SUMMIT";
  if (abs(g.p.x - 218) < 42)
    return "ICE BRIDGES   /   NORTH 54 M OR SOUTH 39 M";
  if (inside(g.p))
    return "USE THE GREEN TERMINAL";
  return "";
}
} // namespace range3d
