// Night service. 16 frames of a tram crossing the skyline behind rain.
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../vendor/stb_image_write.h"
#include <cmath>
unsigned char reel[288][512][3];
int main() {
  for (int f = 0; f < 16; f++)
    for (int y = 0; y < 72; y++)
      for (int x = 0; x < 128; x++) {
        int c = 0x152345 + y * 0x020101;
        if (hypot(x - 93, y - 26) < 13)
          c = 0xffda9d;
        for (int layer = 0; layer < 3; layer++) {
          int u = (x + layer * f * 2) % 128, b = u / 16;
          if (y > 16 + layer * 12 + (b * b + 5 * b + layer * 7) % 17 &&
              u % 16 < 14)
            c = u % 4 < 2 && y % 5 == 1 && (b + y / 3) % 3
                    ? 0xffb455
                    : 0x273854 - layer * 0x090c10;
        }
        int t = x + 100 - 14 * f;
        if (y > 41 && y < 57 && t >= 0 && t < 94) {
          c = y < 45                 ? 0xf09653
              : y < 52 && t % 10 < 8 ? 0xa8fffe
              : y == 53              ? 0xec5336
                                     : 0x2d4454;
          if (t > 89 && y > 48)
            c = 0xffffd4;
        }
        if (y == 57 || y == 60 || (y > 57 && x % 33 < 3))
          c = 0x121025;
        if ((5 * x + y + f * 9) % 47 == 0)
          c = 0x96adc6;
        for (int j = 0; j < 3; j++)
          reel[72 * (f / 4) + y][128 * (f % 4) + x][j] = c >> (16 - j * 8);
      }
  return !stbi_write_png("assets/nightline.png", 512, 288, 3, reel, 1536);
}
