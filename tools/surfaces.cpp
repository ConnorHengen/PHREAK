// Build the 16 x 16 material lookup atlas. R roughness G metalness B emission.
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "vendor/stb_image_write.h"
#include <algorithm>
#include <cmath>
int main() {
  static unsigned char png[512 * 512 * 3];
  for (int y = 0; y < 512; y++)
    for (int x = 0; x < 512; x++) {
      int t = x / 32 + y / 32 * 16, u = x % 32, v = y % 32;
      bool steel = t == 4 || t == 5 || t == 6 || t == 7 || t == 9 || t == 33 ||
                   t == 42 || t == 43 || (t >= 112 && t <= 115) || t == 126 ||
                   t == 131 || t == 232 || t == 233 || t == 156 || t == 158 ||
                   t == 159;
      bool tile = t == 129 || t == 196 || t == 198 || t == 203 || t == 157;
      int grain = ((u * 13 + v * 97 + u * v * 3) % 19) - 9;
      int emit =
          t == 224 || t == 12 || t == 15 ? 255
          : t == 63
              ? int(245 * std::max(0., 1 - std::hypot(u - 16, v - 16) / 15))
          : t == 16 || t == 60 || t == 95 || (t >= 176 && t <= 191) || t == 229
              ? 145
              : 0;
      auto a = png + (y * 512 + x) * 3;
      a[0] = (steel  ? 110
              : tile ? 86
                     : 205) +
             grain + (steel && v % 8 == 0 ? 18 : 0);
      a[1] = steel ? 188 + grain : 0;
      a[2] = emit;
    }
  return !stbi_write_png("assets/surfaces.png", 512, 512, 3, png, 1536);
}
