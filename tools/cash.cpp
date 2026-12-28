#include <algorithm>
// Run from repository root. Three denominations on one 128x192 sheet.
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../vendor/stb_image_write.h"
#include <cmath>
#include <initializer_list>
unsigned char pixels[192][128][3];
int main() {
  const int digits[3][5] = {{2, 6, 2, 2, 7}, {7, 1, 7, 4, 7}, {7, 1, 7, 1, 7}};
  for (int k = 0; k < 3; k++)
    for (int y = 0; y < 64; y++)
      for (int x = 0; x < 128; x++) {
        int ink = k == 0 ? 0x124937 : k == 1 ? 0x21456b : 0x672835;
        int tone = k == 0 ? 0x80b487 : k == 1 ? 0x8baac5 : 0xd49071;
        int paper = 0xffefbc;
        int edge = std::min(std::min(x, 127 - x), std::min(y, 63 - y));
        int c = edge < 3 ? paper
                : edge < 7 || edge == 9
                    ? ink
                    : ((y + int(3 * sin(.43 * x + .2 * y))) % 5 ? paper : tone);
        float r = hypot(x - 64, (y - 32) * .88);
        if (r < 19)
          c = r > 16 ? ink : tone;
        if (x >= 55 && x < 73 && y >= 17 && y < 47 &&
            (digits[k][(y - 17) / 6] & (4 >> ((x - 55) / 6))))
          c = ink;
        for (int left : {13, 89}) {
          if (x >= left && x < left + 26 && y > 11 && y < 52) {
            c = ink;
            if (y % 4 == 0 && y > 41)
              c = tone;
            if (x > left + 6 && x < left + 19 && y >= 17 && y < 37 &&
                (digits[k][(y - 17) / 4] & (4 >> ((x - left - 7) / 4))))
              c = paper;
          }
        }
        if (x == 82 || x == 83)
          c = y % 7 < 5 ? 0xe7ae39 : ink;
        for (int i = 0; i < 3; i++)
          pixels[k * 64 + y][x][i] = (c >> (16 - 8 * i)) & 255;
      }
  return !stbi_write_png("assets/credits.png", 128, 192, 3, pixels, 384);
}
