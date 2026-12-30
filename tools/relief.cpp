// 512 m square Terrain3D-compatible 16-bit little-endian height field.
#include <algorithm>
#include <cmath>
#include <fstream>
int main() {
  std::ofstream file("assets/everest.r16", std::ios::binary);
  struct Peak {
    double x, z, e, aspect;
  };
  for (int z = 0; z < 512; z++)
    for (int x = 0; x < 512; x++) {
      double y = 7;
      for (auto p : {Peak{197, 75, 49, .64}, Peak{305, 115, 56, .88},
                     Peak{170, 180, 61, .74}, Peak{335, 230, 68, .62},
                     Peak{227, 266, 42, .75}, Peak{192, 350, 54, .83},
                     Peak{295, 384, 61, .71}, Peak{214, 448, 80, .74}}) {
        double dx = x - p.x + 6 * sin(z * .085), dz = z - p.z;
        y = std::max(y, p.e - .72 * std::hypot(dx, p.aspect * dz));
      }
      y += 3.8 * sin(.163 * x + .07 * z) + 1.85 * sin(.49 * z + .13 * x) +
           1.2 * cos(.55 * x - .33 * z);
      int raw = std::clamp(int(1024 * y), 0, 65535);
      file.put(char(raw & 255));
      file.put(char(raw >> 8));
    }
  return !file;
}
