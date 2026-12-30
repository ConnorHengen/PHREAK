#include <cmath>
#include "vendor/Effekseer/SIMD/Vec3f.h"
#include "vendor/Effekseer/Noise/Effekseer.PerlinNoise.h"
// Cache the Effekseer noise field. Ray samples need just eight reads rather
// than evaluating three noise octaves for every march step.
namespace {
struct Volume {
  static constexpr int side = 48;
  float field[side][side][side];
  Volume() {
    Effekseer::PerlinNoise noise(7357);
    for (int z = 0; z < side; z++)
      for (int y = 0; y < side; y++)
        for (int x = 0; x < side; x++)
          field[z][y][x] = noise.OctaveNoise(
              3, Effekseer::SIMD::Vec3f(x * .16f, y * .16f, z * .16f));
  }
};
const Volume volume;
} // namespace
float plumeNoise(float x, float y, float z) {
  auto axis = [](float &p) {
    p *= 6.25f;
    int i = int(std::floor(p));
    p -= i;
    return (i % Volume::side + Volume::side) % Volume::side;
  };
  int a = axis(x), b = axis(y), c = axis(z);
  auto plane = [&](int k) {
    auto row = [&](int j) {
      auto r = volume.field[k][j];
      return r[a] + (r[(a + 1) % Volume::side] - r[a]) * x;
    };
    float l = row(b);
    return l + (row((b + 1) % Volume::side) - l) * y;
  };
  float l = plane(c);
  return l + (plane((c + 1) % Volume::side) - l) * z;
}
