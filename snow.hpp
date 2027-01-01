// A metre of snow plus a one-texel apron for central differences.
namespace powder {
#include "engine/snow_volume.hpp"
constexpr int R = 64, S = R + 2;
struct Tile {
  SnowVolume volume;
  int x, z, level = -1;
  float height, slope;
  unsigned stamp;
  signed char relief[S * S]{};
  signed char nx[S * S]{}, nz[S * S]{};
  void imprint(V p, float angle, int side, float strength) {
    float c = cos(angle), s = sin(angle);
    if(divide::active())volume.compact(p.x-x,p.z-z,c,s,strength);
    for (int j = 0; j < S; j++)
      for (int i = 0; i < S; i++) {
        float dx = x + (i - .5f) / R - p.x, dz = z + (j - .5f) / R - p.z;
        float u = (dx * c - dz * s) / .20f, v = (dx * s + dz * c) / .39f;
        float toe = clamp(v, -.24f, .21f);
        float width = 1.12f - .24f * v + .15f * cos(12 * v);
        float r = sqrt(u * u * width * width + 4 * (v - toe) * (v - toe));
        if (r > .86f)
          continue;
        float pressure = clamp((.55f - r) * 6, 0.f, 1.f) * .52f;
        if (abs(u) < .5f && abs(v) < .5f) {
          auto a =
              treadMap + 4 * (clamp(int((.5f - v) * 128), 0, 127) * 128 +
                              64 * side + clamp(int((u + .5f) * 64), 0, 63));
          pressure += max(0.f, (127 - a[3]) / 190.f);
        }
        auto &h = relief[j * S + i];
        if (pressure > 0)
          h = max(-120, int(h - pressure * strength));
        else if (h >= 0)
          h = min(25, int(h + strength * .085f * (.86f - r) * 3));
      }
    for (int j = 1; j <= R; j++)
      for (int i = 1; i <= R; i++) {
        int k = j * S + i;
        nx[k] = clamp(relief[k - 1] - relief[k + 1], -127, 127);
        nz[k] = clamp(relief[k - S] - relief[k + S], -127, 127);
      }
  }
};
Tile tiles[512], *active;
unsigned serial;
void clear() {
  for (auto &t : tiles)
    t.level = -1;
}
void press(V p, float angle, int side, float slope, float strength) {
  for (int z = int(floor(p.z - .37f)); z <= floor(p.z + .37f); z++)
    for (int x = int(floor(p.x - .37f)); x <= floor(p.x + .37f); x++) {
      float y = p.y + slope * (z - p.z);
      Tile *best = tiles;
      for (auto &t : tiles) {
        if (t.level == g.level && t.x == x && t.z == z &&
            abs(t.height - y) < .09f) {
          best = &t;
          break;
        }
        if (t.level < 0 || t.stamp < best->stamp)
          best = &t;
      }
      if (best->level != g.level || best->x != x || best->z != z ||
          abs(best->height - y) >= .09f) {
        *best = {};
        best->level = g.level;
        best->x = x;
        best->z = z;
        best->height = y;
        best->slope = slope;
      }
      best->stamp = ++serial;
      best->imprint(p, angle, side, strength);
    }
}
bool sample(float u, float v, float &coverage, float &light, const Tile *tile) {
  int k = (1 + clamp(int((1 - v) * R), 0, R - 1)) * S + 1 +
          clamp(int(u * R), 0, R - 1);
  auto &t = *tile;
  int h = t.relief[k], x = t.nx[k], z = t.nz[k];
  if (!h && !x && !z)
    return false;
  coverage = min(.96f, (abs(h) + abs(x) + abs(z)) * .041f);
  light = clamp(1.f + h * .004f +
                    V{float(x), 46, float(z)}.unit().dot(V{-.4f, 0, .27f}),
                .25f, 1.53f);
  return true;
}
// Index only the visible mountain patch before dispatching raster workers.
// The simulation owns the tiles. Readers never mutate them.
Tile *patch[128][128]{};
bool deep() {
  return divide::active() || (!g.cave.active && (range3d::active(g.p) || g.level == 1 || g.level == 5 || g.level == 6 ||
                            g.level == 8 || g.level == 3));
}
void indexTiles() {
  for (auto &row : patch)
    fill_n(row, 128, nullptr);
  for (auto &t : tiles)
    if (t.level == g.level && abs(t.x - cam.x) < 61 && abs(t.z - cam.z) < 61)
      patch[t.x & 127][t.z & 127] = &t;
}
Tile *lookup(float x, float z) {
  int i = int(floor(x)), j = int(floor(z));
  auto t = patch[i & 127][j & 127];
  return t && t->level == g.level && t->x == i && t->z == j ? t : nullptr;
}
float sink(float x, float z) {
  Tile *t = lookup(x, z);
  if (!t)
    return 0;
  int a = 1 + clamp(int((x - t->x) * R), 0, R - 1),
      b = 1 + clamp(int((z - t->z) * R), 0, R - 1);
  if(divide::active())return clamp(2.5f*t->volume.compression(x-t->x,z-t->z)-t->relief[b*S+a]/300.f,-.35f,1.f);
  return clamp(-t->relief[b * S + a] / 90.f, 0.f, 1.f);
}
float depthAt(V p) {
  float base = g.level == 1 ? .23f : g.level == 3 ? .46f : .34f;
  if(divide::active())base=.32f+.32f*clamp((p.z-300)/1600,0.f,1.f);
  return base * (.88f + .27f * sin(p.x * .78f + p.z * .41f) +
                 .19f * sin(p.z * 1.18f - p.x * .4f));
}
} // namespace powder
