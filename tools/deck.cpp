#include <initializer_list>
// Compile from the repository root with c++ tools/deck.cpp -o deck
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../vendor/stb_image_write.h"
#include <cmath>
unsigned char sheet[64][256][4];
void bar(int x, int y, int w, int h, int c) {
  for (int j = y; j < y + h; j++)
    for (int i = x; i < x + w; i++) {
      auto &p = sheet[j][i];
      p[0] = c >> 16;
      p[1] = c >> 8;
      p[2] = c;
      p[3] = 255;
    }
}
int main() {
  constexpr int hi = 0xe9ffff, mid = 0x67cbdf, low = 0x357087, black = 0x102538,
                gold = 0xffbc49;
  for (int k = 0; k < 3; k++) {
    int x = 64 * k + 4;
    bar(x + 8, 23, 28, 12, low);
    bar(x + 7, 21, 29, 10, mid);
    bar(x + 8, 21, 28, 3, hi);
    bar(x + 10, 18, 4, 3, hi);
    bar(x + 21, 34, 9, 5, mid);
    bar(x + 23, 34, 5, 3, black);
    for (int j = 0; j < 15; j++)
      bar(x + 11 - j / 4, 32 + j, 9, 1, j % 3 ? mid : low);
    for (int j = 0; j < 3; j++)
      bar(x + 12 + 3 * j, 25, 1, 5, black);
    if (k == 0) {
      bar(x + 36, 22, 10, 8, hi);
      bar(x + 42, 19, 3, 4, hi);
    }
    if (k == 1) {
      bar(x, 25, 10, 4, hi);
      bar(x, 25, 3, 14, hi);
      bar(x + 29, 31, 7, 17, gold);
      bar(x + 36, 24, 17, 5, hi);
      bar(x + 39, 21, 8, 12, mid);
      bar(x + 24, 15, 9, 6, low);
    }
    if (k == 2) {
      bar(x, 22, 12, 14, mid);
      bar(x + 35, 21, 21, 4, hi);
      bar(x + 35, 27, 21, 4, mid);
      bar(x + 32, 31, 17, 6, gold);
      for (int j = 0; j < 4; j++)
        bar(x + 34 + 4 * j, 31, 1, 6, low);
    }
  }
  bar(192, 0, 64, 64, black);
  for (int i = 0; i < 64; i++)
    bar(194, i, 60, 1, i % 3 ? 0x263749 : 0x293d53);
  bar(196, 4, 56, 3, hi);
  bar(196, 8, 56, 13, gold);
  bar(201, 12, 30, 5, black);
  bar(196, 25, 56, 23, black);
  bar(215, 32, 18, 9, low);
  for (int x : {207, 241})
    for (int j = -8; j <= 8; j++)
      for (int i = -8; i <= 8; i++) {
        int r = i * i + j * j;
        if (r <= 64)
          bar(x + i, 36 + j, 1, 1, r < 10 ? black : r < 38 ? hi : low);
      }
  for (int i = 0; i < 6; i++)
    bar(202 + 8 * i, 53, 5, 6, mid);
  return !stbi_write_png("assets/deck.png", 256, 64, 4, sheet, 1024);
}
