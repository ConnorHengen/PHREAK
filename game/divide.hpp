// The summit is the origin of the survey, offset from legacy save coordinates.
// The DEM is immutable after startup. Worker threads only read this section.
namespace divide {
constexpr float summit = 2048, datum = 7000;
struct Pass {
  float x, z;
  int wall;
  const char *title, *message;
};
constexpr Pass passes[] = {{2016, 576, 120, "TALUS INTAKE",
                            "THE INTAKE IS PUMPING AIR INTO AN EMPTY HOTEL"},
                           {2296, 1104, 131, "CIRQUE EXCHANGE",
                            "THEY CUT THE RETURN LINE BEFORE THE EVACUATION"},
                           {1888, 1616, 122, "NORTH ARRAY",
                            "BROADCAST THE MISSING CREW LIST FROM THE SUMMIT"}};
constexpr V beacon{2048, 0, 2048};
float blend(float a) {
  a = clamp(a, 0.f, 1.f);
  return a * a * (3 - 2 * a);
}
float dem(float x, float z) {
  return ridge::sample(
             clamp(516 + (x - summit) / khumbu::metres, 1.f, 1021.f),
             clamp(529 - (z - summit) / khumbu::metres, 1.f, 1021.f)) -
         datum;
}
float pad(int i) { return dem(passes[i].x, passes[i].z); }
V local(V p, int i) { return p - V{passes[i].x, pad(i), passes[i].z}; }
V point(int i, float x, float z) {
  return V{passes[i].x + x, pad(i), passes[i].z + z};
}
// Signed distance to the broken rock lips. Straight cuts only at the portals.
float lip(int i, float x, float z, float radius) {
  auto p = passes[i];
  float d = hypot(p.x - summit, p.z - summit) - radius;
  float irregular = 22 * sin(.034f * x + i) + 15 * cos(.029f * z) +
                    7 * sin(.093f * x + .07f * z);
  float mix = blend((max(abs(x - p.x), abs(z - p.z)) - 40) / 104);
  return (z - p.z) * (1 - mix) + (d + irregular) * mix;
}
float ramp(float z) { return clamp((z + 12) * .5f, 0.f, 12.f); }
float raw(float x, float z) {
  float r = hypot(x - summit, z - summit);
  float h = dem(x, z);
  // Glacial abrasion, rock ribs and wind-carved shelves.
  h += blend(r / 38) *
       (3.7f * sin(x * .08f + sin(z * .066f)) * cos(z * .092f) +
        1.6f * sin(x * .18f + z * .101f) + .38f * sin(x * .46f - z * .39f));
  for (int i = 0; i < 3; i++) {
    auto p = passes[i];
    float u = x - p.x, v = z - p.z;
    float flat = 1 - blend((max(abs(u), abs(v) - 8) - 20) / 64);
    float d = lip(i, x, z, r);
    float scarp = d >= 0 ? 23 * (1 - blend(d / 84)) : 0;
    h += scarp;
    float cut = abs(u) <= 12 ? ramp(v) : (v >= 0 ? 23.f : 0.f);
    h += (pad(i) + cut - h) * flat;
  }
  // Blue ice tongue, transverse fissures and a saddle beyond the exchange.
  float ice = blend((z - 712) / 55) * blend((1008 - z) / 65);
  float w = x - 2150 - 66 * sin((z - 830) * .017f);
  h += ice * (.6f * sin(w * .45f) -
              13 * blend((abs(w) - 49) / 18) * blend((96 - abs(w)) / 22));
  return h;
}
// The fine mesh and collision queries share the same two triangles per cell.
float floorAt(V p) {
  float x = floor(p.x), z = floor(p.z), a = p.x - x, b = p.z - z;
  float h = raw(x, z), k = raw(x + 1, z + 1);
  return a > b ? h * (1 - a) + raw(x + 1, z) * (a - b) + k * b
               : h * (1 - b) + raw(x, z + 1) * (b - a) + k * a;
}
V gradient(V p) {
  return {(floorAt(p + X * .12f) - floorAt(p - X * .12f)) / .24f, 0,
          (floorAt(p + Z * .12f) - floorAt(p - Z * .12f)) / .24f};
}
int room(V p) {
  for (int i = 0; i < 3; i++) {
    V q = local(p, i);
    if (abs(q.x) < 12 && abs(q.z) < 20)
      return i;
  }
  return -1;
}
struct Solid {
  V a, b;
  int tile;
  float gain;
  int latch;
};
vector<Solid> model[3];
void build() {
  for (int i = 0; i < 3; i++) {
    auto &parts = model[i];
    parts.clear();
    auto add = [&](float x, float y, float z, float w, float h, float l,
                   int tile, float gain = 1.15f, int latch = 0) {
      V a = point(i, x, z) + Y * y;
      parts.push_back({a, a + V{w, h, l}, tile, gain, latch});
    };
    int m = passes[i].wall;
    // Buttressed entrance, inset clerestory, shelter canopy and insulated
    // doors.
    for (float s : {-1.f, 1.f}) {
      for (int j = 0; j < 3; j++) {
        float x = s * (3.6f + 3.3f * j);
        add(x - .31, 0, -20.54, .62, 16, .65, 6);
        add(x - .48, 0, -20.86, .96, 2, .91, 4);
        add(x - .47, 2, -20.81, .94, .34, .86, 110);
        add(x - 1.3, 6, -20.29, 2.6, 2.2, .15, 168);
        add(x - 1.3, 8.2, -20.49, 2.6, .21, .32, 6);
        add(x - 1.13, 3.25, -20.36, 2.26, .12, .32, 63, 2.3);
      }
      add(s * 3 - .14, 0, -23, .28, 4.8, .28, 6);
      add(s * 3 - .18, .85, -23.08, .36, .4, .45, 110);
      add(s * 8 - .22, 5, -6, .44, 12, .44, 4);
      add(s * 9 - 1.22, 4.5, -6, 2.44, .23, .46, 63, 2.3);
    }
    add(-4, 4.65, -23.54, 8, .36, 3.6, 4);
    add(-3.88, 4.5, -23.4, 7.76, .15, .2, 63, 2);
    add(-12, 9, -20.65, 24, .7, .86, 4);
    add(-12, 10, -20.35, 24, 1.2, .58, 110);
    for (int j = -3; j <= 3; j++) {
      add(j * 3 - .65, 0, -20.46, 1.3, 1.14, .42, 6);
      if (!j)
        parts.pop_back();
    }
    // Two staggered blast doors cut through a buried concrete powerhouse.
    for (float x : {-12.f, 11.5f})
      add(x, 0, -20, .5, 23, 40, m);
    for (float z : {-20.f, 19.5f}) {
      float y = z < 0 ? 0 : 12;
      add(-12, y, z, 10, 23 - y, .5, m);
      add(2, y, z, 10, 23 - y, .5, m);
      add(-2, y + 4, z, 4, 19 - y, .5, m);
      for (float x : {-2.2f, 2.f})
        add(x, y, z - .18, .2, 4, .86, 110);
      add(-2, y + 3.7, z - .24, 4, .2, 1, 63, 2);
    }
    add(-2, 12, 19.6, 4, 3.7, .32, 4, 1, 1 << i);
    add(-12, 22.5, -20, 24, .5, 40, 50);
    // Switchback baffles: turn left at the intake, right at the exchange.
    float s = i == 1 ? -1.f : 1.f;
    add(s > 0 ? -3 : -11.5, 0, -11, 14.5, 7, .6, m);
    add(s > 0 ? -11.5 : -3, 0, 9, 14.5, 17, .6, m);
    add(-1.56, 0, -11.2, 3.12, 3.8, 1, 110, 1, 8 << i);
    parts[parts.size() - 3].b.x = passes[i].x - 1.55f;
    parts[parts.size() - 3].a.x = passes[i].x + (s > 0 ? -3.f : -11.5f);
    add(1.55, 0, -11, s > 0 ? 9.95 : 1.45, 7, .6, m);
    // Terminal bays, cable runs, ribbed retaining walls and work lights.
    add(-6, 12, 14, 3, 1, 1.5, 6);
    add(-5.5, 13, 14.6, 2, 1.42, .8, 4);
    add(-5.35, 13.14, 14.54, 1.7, 1.07, .06, 16 + i, 1.9);
    for (int j = -3; j <= 3; j++) {
      float z = j * 5.f;
      for (float x : {-11.5f, 10.9f})
        add(x, 0, z, .6, 22.6, .58, 6);
      add(-11.4, 19, z, 22.8, .52, .48, 7);
      add(-3, 18.8, z, 6, .2, .36, 63, 2);
    }
    if (i == 0) {
      for (int j = 0; j < 3; j++) {
        add(4 + j * 2, 0, -18, 1.6, 2.8, 5, 4);
        add(4 + j * 2, 2.8, -18, 1.6, .28, 5, 110);
      }
    } else if (i == 1) {
      for (int j = 0; j < 4; j++)
        for (int k = 0; k <= j % 3; k++)
          add(-10 + 1.65 * j, k * 1.5, -18, 1.5, 1.5, 2.6, 24);
      add(-10, 6, -17, 20, .6, 1, 110);
    } else {
      for (float x : {4.f, 6.f, 8.f}) {
        add(x, 12, 14, 1.8, 4, 4, 6);
        for (int j = 0; j < 6; j++)
          add(x + .12, 12.4 + .52 * j, 13.92, 1.5, .36, .08, j % 2 ? 17 : 16);
      }
    }
  }
}
bool open(const Solid &b) { return b.latch && (g.ascent.flags & b.latch); }
bool valid(V p) {
  if (p.y + .34f < floorAt(p))
    return false;
  for (int i = 0; i < 3; i++) {
    V q = local(p, i);
    if (abs(q.x) > 14 || abs(q.z) > 23)
      continue;
    for (auto &b : model[i])
      if (!open(b) && p.x > b.a.x - .23 && p.x < b.b.x + .23 &&
          p.z > b.a.z - .23 && p.z < b.b.z + .23 && p.y < b.b.y - .02 &&
          p.y + 1.72 > b.a.y)
        return false;
  }
  return true;
}
int next() {
  for (int i = 0; i < 3; i++)
    if (!(g.ascent.flags & (1 << i)))
      return i;
  return 3;
}
V destination() {
  int i = next();
  return i == 3 ? beacon : point(i, 0, -22);
}
float slopePose = 0;
V uphill = Z;
void move(V d) {
  if (d.len() < .00001f)
    return;
  float floor = floorAt(g.p);
  bool feet = abs(g.p.y - floor) < .09f && g.vy <= 0;
  V grad = gradient(g.p + d.unit() * .13f);
  float grade = grad.len();
  if (feet && grade >= 1 && grade <= 11.431f) {
    float along = grad.dot(d);
    d = d * (d.len() / hypot(d.len(), along));
  }
  V q = g.p + d;
  float y = floorAt(q), diff = y - floor;
  if (feet && abs(diff) > d.len() * 11.431f + .001f)
    return;
  if (feet)
    q.y = y;
  if (divide::valid(q))
    g.p = q;
}
void pose(float dt) {
  V grad = gradient(g.p);
  float grade = grad.len();
  float k = grade >= .999f && grade < 11.432f && abs(g.vy) < .02f
                ? clamp(.42f + atan(grade) * .38f, 0.f, 1.f)
                : 0;
  if (k > 0)
    uphill = grad.unit();
  slopePose += (k - slopePose) * min(1.f, dt * 10);
}
V hold(V foot, float height) {
  V a = foot, b = foot + uphill * 1.15f;
  for (int i = 0; i < 7; i++) {
    V m = (a + b) * .5f;
    if (floorAt(m) < g.p.y + height)
      a = m;
    else
      b = m;
  }
  a.y = min(g.p.y + height, floorAt(a)) + .06f;
  return a - uphill * .055f;
}
} // namespace divide
namespace divide {
void start() {
  g.ascent.flags = 1u << 20;
  g.p = point(0, 0, -27);
  g.p.y = floorAt(g.p);
  slopePose = 0;
  for (int k = 0; k < 4; k++) {
    V p = k == 3 ? point(2, -5, 25) : point(k, k == 1 ? 6 : -6, -6);
    p.y = floorAt(p);
    g.guards[k].p = p;
  }
}
string objective() {
  int i = next();
  return i == 3 ? "TRANSMIT FROM THE SUMMIT"
                : string(passes[i].title) + "  /  RESTORE RELAY";
}
int consoleNear() {
  int i = room(g.p);
  if (i < 0)
    return -1;
  return (local(g.p, i) - V{-4.5, 12, 14}).len() < 2.55 ? i : -1;
}
bool atPeak() { return hypot(g.p.x - summit, g.p.z - summit) < 3; }
string promptText() {
  int i = consoleNear();
  if (i >= 0)
    return (g.ascent.flags & (1 << i)) ? "E   /   REST AND SAVE"
                                       : "E   /   RESTORE RELAY";
  if (atPeak())
    return next() == 3 ? "E   /   BROADCAST" : "RELAYS OFFLINE";
  if (nearbyGun() >= 0)
    return "E   /   TAKE WEAPON";
  if (room(g.p) >= 0) {
    int k = room(g.p);
    if ((local(g.p, k) - V{6, 3, -6}).len() < 2.6f)
      return "E   /   SPEAK TO CLIMBER";
  }
  return "";
}
} // namespace divide
