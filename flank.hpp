// Span six has a separate service route. Its floor follows the local grade.
// Offsets are measured from the surveyed edge, positive towards the outside.
struct Spur {
  int side;
  float reach, bend;
  const char *label;
};
constexpr Spur spurs[] = {{-1, 6, .42f, "INSPECTION SUMP"},
                          {1, 9, .60f, "WINCH SHELTER"},
                          {-1, 10, .36f, "LISTENING POST"},
                          {1, 7, .55f, "LAUNDRY"},
                          {1, 8, .46f, "SPARE TRANSFORMER"}};
auto &spur() { return spurs[g.level - 4]; }
float flankZ(float t) {
  auto *p = mission().path;
  return p[6].z + (p[7].z - p[6].z) * t;
}
V flankPoint(float t, float offset, float y = 0) {
  float z = flankZ(t);
  return route(z, spur().side * (section(z).r + offset)) + Y * y;
}
float bulge(float t) {
  float peak = spur().bend;
  return (spur().reach - 4) *
         min((t - .1f) / (peak - .1f), (.9f - t) / (.9f - peak));
}
bool flankValid(V p) {
  if (g.level < 4 || p.z < flankZ(.1f) || p.z > flankZ(.9f))
    return false;
  float t = (p.z - flankZ(0)) / (flankZ(1) - flankZ(0));
  auto a = section(p.z);
  float d = (p.x - a.x) * spur().side - a.r;
  if (t < .125f || t > .875f || p.y + .2f < a.y || d < -.7f ||
      d > bulge(t) + 3.55f)
    return false;
  return t < .235f || t > .765f || d > bulge(t) + .38f;
}
V supply() { return flankPoint(spur().bend, spur().reach - 2); }
constexpr int supplyBit = 1 << 16;
