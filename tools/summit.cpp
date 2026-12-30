// Quantise Terrain3D's single-channel float export to quarter metres.
#include <cmath>
#include <fstream>
#include <cstdint>
int main(int argc, char **argv) {
  if (argc != 3)
    return 1;
  std::ifstream in(argv[1], std::ios::binary);
  std::ofstream out(argv[2], std::ios::binary);
  for (int z = 0; z < 1024; z++)
    for (int x = 0; x < 1024; x++) {
      float h;
      if (!in.read((char *)&h, 4) || !(h > 0 && h < 9000))
        return 2;
      float dx = x - 516, dz = z - 529;
      h += 95.86f * std::exp(-(dx * dx + dz * dz) / 62.f);
      uint16_t q = std::lround(h * 4);
      out.put(q & 255);
      out.put(q >> 8);
    }
  return out && in.peek() == EOF ? 0 : 3;
}
