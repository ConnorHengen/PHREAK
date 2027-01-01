// Build the station's 4 x 4 atlas of 64px architectural materials.
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../vendor/stb_image_write.h"
#include <algorithm>
#include <cmath>
int main() {
  unsigned char out[256][256][3];
  const int paint[][3] = {
      {87, 102, 103}, {187, 207, 193}, {126, 60, 38}, {187, 134, 53},
      {67, 108, 133}, {112, 80, 61},   {52, 70, 77},  {77, 129, 119},
      {83, 84, 83},   {120, 143, 145}, {67, 59, 53},  {79, 93, 103},
      {45, 66, 83},   {100, 72, 62},   {58, 96, 89},  {82, 74, 65}};
  unsigned seed = 43;
  auto noise = [&]() {
    seed = 1664525 * seed + 1013904223;
    return int(seed >> 24) - 128;
  };
  for (int t = 0; t < 16; t++)
    for (int x = 0; x < 64; x++) {
      int streak = noise() / 9;
      for (int y = 0; y < 64; y++) {
        int u = x, v = y;
        if (t == 5 || t == 13)
          u %= 8;
        if (t == 1 || t == 9 || t == 14) {
          u %= 16;
          v %= 16;
        }
        if (t == 6 || t == 12)
          u %= 16;
        if (t == 8 || t == 10) {
          u %= 32;
          v %= 32;
        }
        int patina =
            noise() / 8 +
            int(5 * sin(x * .3 + y * .19) + 4 * sin(x * .52 - y * .13)) +
            streak * (64 - y) / 85;
        int light = (u == 0 || v == 0) ? -48 : (u == 1 || v == 1) ? 23 : 0;
        if (t == 0 || t == 2 || t == 3 || t == 4 || t == 7 || t == 11 ||
            t == 15) {
          int d = std::min({x, y, 63 - x, 63 - y});
          if (d == 3)
            light = -22;
          if (d == 4)
            light = 19;
          int dx = std::min(x, 63 - x) - 6, dy = std::min(y, 63 - y) - 6;
          if (dx * dx + dy * dy <= 2)
            light = dy < 0 ? 52 : -49;
        }
        if ((t == 0 || t == 2 || t == 4 || t == 6) && y > 42 && y < 56 &&
            u > 6 && u < 57)
          light += y % 3 ? -31 : 13;
        if (t == 7 && y > 22 && y < 36)
          light += y == 25 ? 82 : -32;
        if (t == 10 || t == 15)
          light += ((x + y) % 8 < 2 && (x - y + 64) % 8 < 5) ? 23 : 0;
        if (t == 11 && y % 8 < 3 && x % 16 > 3)
          light -= 43;
        if (t == 12 && u > 3 && u < 13)
          light += y % 4 ? -27 : 10;
        if (t == 13 || t == 5)
          patina += int(9 * sin(x * 1.9 + .4 * sin(y * .21)));
        if (t == 14 && ((u - 8) * (u - 8) + (v - 8) * (v - 8) < 23))
          light -= 16;
        if(t==0 || t==2 || t==4 || t==7){
          // Returned edges, recessed label plate and pressed vent lips.
          int rim=std::min({x,y,63-x,63-y});
          patina=patina/3+int(8*cos(.061*y)+5*sin(.12*x));
          if(rim==2)light+=x<3||y<3?68:-42;
          if(rim==3)light+=x<4||y<4?26:-20;
          if(x>15 && x<49 && y>9 && y<19){
            light-=34;
            if(y==10 || x==16)light-=39;
            if(y==18 || x==48)light+=69;
            if(x>20 && x<44 && y>12 && y<16)light+=x%4?65:28;
          }
          if(y>42 && y<56 && x>6 && x<57 && t!=7)
            light+=y%3==1?-32:y%3==0?34:0;
        }
        for (int c = 0; c < 3; c++)
          out[y + t / 4 * 64][x + t % 4 * 64][c] =
              std::clamp(paint[t][c] + patina + light, 6, 245);
      }
    }
  return !stbi_write_png("assets/finishes.png", 256, 256, 3, out, 768);
}
