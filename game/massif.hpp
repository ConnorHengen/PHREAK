#include "vendor/Terrain3D/grid.hpp"
#include "game/khumbu.hpp"
#include "game/expedition.hpp"
#include "game/range.hpp"
#include "game/divide.hpp"
namespace relief {
unsigned char data[512 * 512 * 2];
bool load() {
  ifstream file("assets/everest.r16", ios::binary);
  return khumbu::load() && file.read(reinterpret_cast<char *>(data), sizeof(data)) &&
         file.peek() == EOF;
}
float sample(float x, float z) {
  constexpr int origin[] = {0, 36, 82, 339, 90, 108, 201, 210, 245, 225};
  int i = clamp(int(x + 256), 0, 511),
      j = clamp(int(z + origin[g.level]), 0, 511);
  int k = (j * 512 + i) * 2;
  return (data[k] + 256 * data[k + 1]) / 1024.f;
}
} // namespace relief
// The height field starts at the survey cut. Larger sample intervals carry the
// ridgeline into the fog without tessellating the whole mountain at boot scale.
void mountain(Section a, Section b, int side) {
  constexpr int width = 7;
  constexpr float offset[] = {0, 1.8, 4, 7, 12, 20, 35, 54};
  constexpr float altitude[] = {0, 1.6, 4.5, 3.7, 8, 15, 19, 32};
  int rows = clamp(int(ceil((b.z - a.z) / 2)), 2, 26);
  Point vertices[(width + 1) * 27];
  for (int j = 0; j <= rows; j++) {
    float t = float(j) / rows;
    V edge{a.x + (b.x - a.x) * t + side * (a.r + (b.r - a.r) * t),
           a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
    for (int i = 0; i <= width; i++) {
      float d = offset[i], seed = side * 2.38f + g.level;
      float ridge = sin(edge.z * .186f + seed + d * .18f) +
                    .51f * sin(edge.z * .49f + seed - d * .91f) +
                    .27f * cos(edge.z * 1.4f + d);
      V v = edge + V{side * d, altitude[i] * (1 + .31f * ridge), 0};
      // Blend from the surveyed play boundary into the shared massif.
      float blend = clamp((d - 1.8f) / 25.f, 0.f, 1.f);
      v.y += (max(edge.y + 2.f, relief::sample(v.x, v.z)) - v.y) * blend;
      // Windward cornice and a low, open valley rim opposite it.
      if (side < 0)
        v.y =
            edge.y + min(.7f, d * .22f) - d * .43f + ridge * min(d * .1f, 1.6f);
      else {
        v.y = edge.y + min(d * .62f, 6.f) + ridge * min(d * .23f, 1.1f) +
              blend * min(5.f, v.y * .13f);
        if (auto f = khumbu::face(edge.z); f && d <= 7)
          v.y = min(v.y, edge.y + f->rise - .36f);
        if (auto f = ridge::entry(); f && abs(edge.z - f->z) < 5 && d > 1)
          v.y = min(v.y, edge.y + f->rise - 1.5f);
      }
      vertices[j * (width + 1) + i] = {v, (d + v.y * .32f) * .26f,
                                       edge.z * .26f};
    }
  }
  terrain3d::grid(width, rows, [&](int i, int j, int k) {
    auto x = vertices[i], y = vertices[j], z = vertices[k];
    V n = (y.p - x.p).cross(z.p - x.p).unit();
    float snow = abs(n.y);
    tri(x, y, z, snow > .74f ? 252 : snow > .57f ? 49 : 50, .79f + snow * .54f);
  });
}
