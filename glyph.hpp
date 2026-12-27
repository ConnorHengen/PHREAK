bool sony(SDL_GameControllerType t) {
  return t == SDL_CONTROLLER_TYPE_PS3 || t == SDL_CONTROLLER_TYPE_PS4 ||
         t == SDL_CONTROLLER_TYPE_PS5;
}
bool playstation() {
  return pad.handle && sony(SDL_GameControllerGetType(pad.handle));
}
void icon(int x, int y, int button, bool ps) {
  U xbox[] = {0xff74eb61, 0xffff5248, 0xff46baff, 0xffffdc3b};
  U dual[] = {0xff8abadf, 0xffff6872, 0xfffb97d7, 0xff78e8b0};
  U c = ps ? dual[button] : xbox[button];
  for (int i = -12; i <= 12; i++)
    for (int j = -12; j <= 12; j++) {
      int r = i * i + j * j;
      if (r > 144)
        continue;
      bool glyph = false;
      if (ps) {
        if (button == 0)
          glyph = abs(abs(i) - abs(j)) < 2 && max(abs(i), abs(j)) <= 6;
        if (button == 1)
          glyph = r >= 29 && r <= 50;
        if (button == 2)
          glyph = max(abs(i), abs(j)) == 6;
        if (button == 3)
          glyph = (j >= -7 && j <= 5 && abs(2 * abs(i) - j - 7) <= 1) ||
                  (j == 5 && abs(i) <= 6);
      }
      rect(x + i, y + j, 1, 1, glyph ? c : r > 118 ? 0xff98a4af : ink);
    }
  if (!ps)
    label(x - 5, y - 6, string(1, "ABXY"[button]), 1.65, c);
}
