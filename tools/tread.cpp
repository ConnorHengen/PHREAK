#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../vendor/stb_image_write.h"
#include <algorithm>
#include <cmath>
using namespace std;
unsigned char pixels[128][128][4];
float tread(float x, float y) {
  float r = hypot(x * (1 + .18f * y), y);
  float rim = exp(-pow((r - .95f) * 13, 2));
  return rim * .24f - clamp((.94f - r) * 10, 0.f, 1.f) *
                          (.65f + .13f * cos(39 * y + abs(x) * 4));
}
int main() {
  for (int j = 0; j < 128; j++)
    for (int i = 0; i < 128; i++) {
      float x = ((i % 64) - 32) / 24.f * (i < 64 ? 1 : -1), y = (j - 64) / 56.f;
      x += .14f * sin(5 * y);
      float dx =
                (tread(x - .04, y) - tread(x + .04, y)) * 3 * (i < 64 ? 1 : -1),
            dy = (tread(x, y - .02) - tread(x, y + .02)) * 3;
      float l = 127 / sqrt(1 + dx * dx + dy * dy);
      auto &p = pixels[j][i];
      p[0] = 128 + l * dx;
      p[1] = 128 + l * dy;
      p[2] = 128 + l;
      p[3] = clamp(128.f + 130 * tread(x, y), 0.f, 255.f);
    }
  stbi_write_png("assets/tread.png", 128, 128, 4, pixels, 512);
}
