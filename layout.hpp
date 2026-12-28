// Stable save IDs index these plans, independently of campaign order.
struct Plan {
  int entry, main, service, deck, ceiling;
  float bay, door;
  float offsets[4];
  int bench;
};
constexpr Plan plans[] = {
    {120, 122, 128, 128, 131, 0, 2, {}, 0},
    {49, 120, 7, 131, 7, .68, 2.15, {-3, 1, -1.1, 2.8}, 106},
    {121, 127, 121, 129, 120, .87, 2.65, {-3.6, 2.25, -2.7, 1.4}, 103},
    {123, 120, 124, 131, 7, 1.15, 2.5, {2.2, 3, -4, 2.5}, 106},
    {122, 120, 122, 135, 128, 1.65, 2.7, {-4.7, 3.7, -4, 3.2}, 107},
    {123, 7, 123, 131, 120, .88, 2.22, {4.4, -3, 2.7, 4.6}, 106},
    {124, 132, 124, 129, 124, 1.25, 2.5, {-4, 4.8, 3, -2.7}, 53},
    {125, 128, 125, 133, 128, 1.35, 2.4, {3.3, -3.2, -3, 3.2}, 103},
    {126, 132, 122, 130, 126, 1.45, 2.6, {-4, 3, 3.3, -4}, 53},
    {121, 127, 120, 134, 126, .85, 2.45, {3.45, 1.3, -2.7, 2.7}, 104}};
auto &plan() { return plans[g.level]; }
int cladding(int i) {
  return i < 2 ? plan().entry : i < 6 ? plan().main : plan().service;
}
struct Portal {
  float x, r;
};
Portal portal(int i) {
  auto a = mission().path[i];
  float half = min(a.r - .31f, plan().door);
  float shift = i == 7 || i == 8 ? 0
                                 : min(plan().bay, a.r - half - .27f) *
                                       ((i + g.level) % 2 ? 1 : -1);
  return {a.x + shift, half};
}
// Freestanding islands and half-height cover. Coordinates are relative to
// the survey center, so the same footprints work on angled approaches.
struct Island {
  int level;
  float z, offset, x, zhalf, height;
  int tile;
};
constexpr Island islands[] = {
    {0, 3.8f, 4.45, 1.34, .65, 1.2, 24}, {0, 25.6f, 1.55, 1, .52, 1.1, 120},
    {1, 21, 1.85, 1.25, .7, 1.1, 24},    {1, 60, -2.4, 1.65, .85, 2.35, 120},
    {2, 13, 1.1, 1.95, .52, 1.3, 108},   {2, 24, -2.3, 1.15, 2.8, 2.75, 127},
    {2, 51, 1.5, 1.8, .66, 1.22, 121},   {3, 27, -2.6, 2, .75, 1.42, 123},
    {3, 81, 3, 2.3, 1, 2.38, 120},       {3, 90, -2, 2.35, .7, 1, 24},
    {4, 36, -1.3, 1.5, 3.5, 2.65, 122},  {4, 53, -2.9, 1.9, .92, 1.3, 120},
    {4, 115, 2, 2.6, .75, 1.4, 122},     {4, 173, 0, 1.3, 2.9, 2.5, 120},
    {5, 31, -3, 2.2, .9, 1.1, 24},       {5, 51, 1.4, 1.65, 2.8, 2.42, 123},
    {5, 98, 9.5, 1.3, .7, 1.4, 7},       {5, 131, -1, 2.2, .77, 1.23, 123},
    {6, 26, 1.5, 1, 3.1, 2.55, 132},     {6, 36, 3, 1.85, .9, 1.1, 124},
    {6, 75, -2, 2.25, 1.14, 1.5, 120},   {6, 123, -1, 1.3, 3.8, 3.1, 132},
    {6, 181, 1.5, 1.8, 1, 2.4, 124},     {7, 27, -1, 1.2, 3, 2.7, 125},
    {7, 42, 2, 2, 1, 2.7, 128},          {7, 53, -2, 1.7, .93, 2.62, 125},
    {7, 76, 2, 2.35, 1, 1.13, 128},      {7, 120, 1, 1.22, 3.1, 2.9, 125},
    {7, 175, -1, 1.65, 2, 2.8, 128},     {8, 19, -1.8, 2, .7, 1.42, 122},
    {8, 46, 3.6, 1.5, 3, 3.8, 126},      {8, 64, -2, 1, 2.8, 3.2, 132},
    {8, 148, -2, 2.1, 3, 3.5, 126},      {8, 193, -1, 2, .73, 1.34, 122},
    {9, 19, -1.4, 1.8, .68, 1.13, 121},  {9, 48, -2.4, 1.9, .65, 1.15, 127},
    {9, 67, 1.8, 1.4, .65, 2, 120},      {9, 126, -2.7, 1.6, .6, 1.15, 121},
    {9, 143, 1, 1.2, 2, 2.5, 127}};
V anchor(const Island &b) {
  return g.level ? route(b.z, b.offset)
                 : V{b.offset, b.z > 20 ? 3.f : 0.f, b.z};
}
V workbench() {
  V p = route(mission().spawns[0], plan().offsets[0]);
  p.z += .83f;
  p.y = section(p.z).y;
  return p;
}
bool blockedIsland(V p) {
  for (auto &b : islands)
    if (b.level == g.level && p.y < anchor(b).y + b.height - .01f &&
        abs(p.z - b.z) < b.zhalf + .29f && abs(p.x - anchor(b).x) < b.x + .29f)
      return true;
  if (!g.level)
    return false;
  auto d = p - workbench();
  return abs(d.x) < 1.23f && abs(d.z) < .59f;
}
