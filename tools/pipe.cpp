// Offline seamless steel atlas. Horizontal axis follows the pipe run.
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../vendor/stb_image_write.h"
#include <cmath>
#include <algorithm>
int main() {
  unsigned char pixels[128][128][3];
  unsigned seed = 27;
  auto noise = [&]() {
    seed = seed * 1664525 + 1013904223;
    return int(seed >> 24) - 128;
  };
  for (int y = 0; y < 128; y++) {
    int grain = noise() / 10;
    for (int x = 0; x < 128; x++) {
      int u = x % 64, v = y % 64, m = x / 64 + 2 * (y / 64);
      double a = v * 6.283185 / 64;
      double l = .67 + .21 * cos(a) + .43 * pow(.5 + .5 * cos(2 * a - .6), 16);
      int c = int((119 + noise() / 11 + grain) * l);
      if (u == 2 || u == 59)
        c /= 2;
      if (u == 3 || u == 60)
        c += 42;
      if (u < 2 || u > 60)
        c += 15;
      if (m == 1)
        c = c * 2 / 3;
      int rust = std::max(0, int(22 * sin(a * 5 + u * .3) + noise() / 4 - 22));
      if (m == 2)
        rust += 25;
      if (m == 3)
        c = (u + v / 2) % 16 < 8 ? 155 : 32;
      int rgb[] = {c + rust, c - rust / 2, c + 9 - rust};
      if (m == 3 && c > 100) {
        rgb[0] = 202;
        rgb[2] = 37;
      }
      for (int i = 0; i < 3; i++)
        pixels[y][x][i] = std::clamp(rgb[i], 0, 255);
    }
  }
  return !stbi_write_png("assets/pipe.png", 128, 128, 3, pixels, 384);
}
