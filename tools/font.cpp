#include "../vendor/stb_easy_font.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../vendor/stb_image_write.h"
unsigned char img[96][192];
int main() {
  for (int i = 32; i < 127; i++) {
    char text[2] = {(char)i, 0};
    struct F {
      float x, y, z;
      unsigned col;
    };
    F data[512];
    int n = stb_easy_font_print(0, 0, text, nullptr, data, sizeof data);
    for (int j = 0; j < n; j++) {
      F *a = data + j * 4;
      for (int y = a[0].y; y < a[2].y; y++)
        for (int x = a[0].x; x < a[2].x; x++)
          img[i / 16 * 12 + y][i % 16 * 12 + x] = 255;
    }
  }
  stbi_write_png("assets/console.png", 192, 96, 1, img, 192);
}
