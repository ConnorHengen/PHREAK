bool playstation();
namespace ice {
unsigned char *font, *portrait, *sky, *sprite[72];
U summit[N];
bool init() {
  int sw, sh, channels;
  auto image = stbi_load("assets/everest.png", &sw, &sh, &channels, 3);
  if (!image)
    return false;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      auto src = image + 3 * ((y * sh / H) * sw + x * sw / W);
      summit[y * W + x] = rgb(src[0], src[1], src[2]);
    }
  stbi_image_free(image);
  auto get = [](string path, int w, int h, int channels) {
    int a, b, n;
    auto p =
        stbi_load(("assets/" + path + ".png").c_str(), &a, &b, &n, channels);
    if (!p || a != w || b != h)
      return (unsigned char *)nullptr;
    return p;
  };
  font = get("icefont", 576, 288, 1);
  portrait = get("mira", 384, 384, 3);
  sky = get("summit", 800, 450, 3);
  for (int i = 0; i < 72; i++)
    if (!(sprite[i] = get("icons/" + to_string(i), 96, 96, 4)))
      return false;
  return font && portrait && sky;
}
U blend(U a, U b, float t) {
  t = clamp(t, 0.f, 1.f);
  auto channel = [&](int s) {
    return ((a >> s) & 255) * (1 - t) + ((b >> s) & 255) * t;
  };
  return rgb(channel(16), channel(8), channel(0));
}
void dot(int x, int y, U c, float a = 1) {
  if (x < 0 || y < 0 || x >= W || y >= H)
    return;
  U &v = pixels[y * W + x];
  v = blend(v, c, a);
}
void background() {
  for (int i = 0; i < N; i++)
    pixels[i] = rgb(sky[i * 3], sky[i * 3 + 1], sky[i * 3 + 2]);
}
void photo(int x, int y, int w, bool close = false) {
  for (int j = 0; j < w; j++)
    for (int i = 0; i < w; i++) {
      int u = i * (close ? 228 : 384) / w + (close ? 79 : 0),
          v = j * (close ? 228 : 384) / w + (close ? 29 : 0);
      auto p = portrait + (v * 384 + u) * 3;
      float edge = min({i, j, w - 1 - i, w - 1 - j}) / float(close ? 4 : 22);
      dot(x + i, y + j, rgb(p[0], p[1], p[2]), edge);
    }
}
void item(int x, int y, int w, int n) {
  for (int j = 0; j < w; j++)
    for (int i = 0; i < w; i++) {
      auto p = sprite[n] + 4 * ((j * 96 / w) * 96 + i * 96 / w);
      if (p[3])
        dot(x + i, y + j, rgb(p[0], p[1], p[2]), p[3] / 255.f);
    }
}
void glass(int x, int y, int w, int h, bool red = false, int slope = 5) {
  int r = min(13, h / 3);
  for (int j = -4; j < h + 4; j++) {
    float a = float(j) / h;
    int k = x + int((.5f - a) * slope);
    float dy = max(0.f, float(max(r - j, j - h + r)));
    for (int i = -4; i < w + 4; i++) {
      float dx = max(0.f, float(max(r - i, i - w + r)));
      float d = r - sqrt(dx * dx + dy * dy);
      U neon = red ? 0xffff1447 : 0xff7769ff;
      if (d < 0)
        dot(k + i, y + j, neon, (1 + d * .23f) * .72f);
      else {
        U c =
            blend(red ? 0xff8e0527 : 0xff080b38, red ? 0xfffc1629 : 0xff3d3987,
                  .19 + .3 * cos(a * 6.28) + .25 * i / w);
        c = blend(c, neon, .64f * max(0.f, 1 - d * .17f));
        if (d < 1.6f)
          c = blend(neon, 0xffffffff, .57 + .35 * cos(i * .044 + j * .12));
        if (j == 2)
          c = blend(c, 0xffffffff, .5f);
        dot(k + i, y + j, c, .94);
      }
    }
  }
}
void type(int x, int y, string s, int height, U tint = 0xffffffff,
          int width = 800) {
  auto advance = [](char c) {
    return c == ' ' ? 10 : strchr("I1./:'", c) ? 11 : strchr("MWQ", c) ? 26 : 20;
  };
  int len = 0;
  for (char c : s)
    len += advance(c);
  float sx = min(height / 23.f, width / float(max(1, len)));
  float pen = x;
  for (unsigned char c : s) {
    if (c >= 128)
      continue;
    int glyph = c == '%' ? '%' : c;
    for (int j = 0; j < height + (c == 'Q' ? height/4 : 0); j++)
      for (int i = 0; i < int(32 * sx); i++) {
        int u = i / sx, v = min(35,6 + j * 23 / height);
        float alpha =
            font[(glyph / 16 * 36 + v) * 576 + glyph % 16 * 36 + u] / 255.f;
        if (alpha < .03f)
          continue;
        dot(pen + i + 1, y + j + 2, 0xff04021a, alpha);
        dot(pen + i, y + j,
            shade(tint, j < height / 2 ? 1.f : .68f + .31f * j / height),
            alpha);
      }
    pen += advance(c) * sx;
  }
}
void turntable(float angle,const int *preview,float zoom,float focus,int glasses) {
  static U bg[N];
  copy_n(pixels, N, bg);
  V old = cam;
  float a = yaw, b = pitch, l = lens;
  // Four quarter-pixel offsets soften hair wisps and thin clothing seams.
  static unsigned sums[220*H][3];
  for(auto &s:sums)fill_n(s,3,0u);
  yaw = pitch = 0;
  lens = 508*(1+2*zoom);
  float centre=.932f+(focus-.932f)*3*zoom/(1+2*zoom);
  // Contact shadows follow the projected soles as the preview turns.
  if(zoom<.12f)for(float foot:{-.101f,.101f}){
    V toe=V{foot,0,.05f}.yaw(angle);
    float sx=140+toe.x*lens/(3.4f+toe.z);
    float sy=225+centre*lens/(3.4f+toe.z);
    for(int y=340;y<367;++y)for(int x=85;x<195;++x){
      float u=(x-sx)/20,v=(y-sy)/4;
      float alpha=.62f*max(0.f,1-u*u-v*v)*(1-zoom/.12f);
      bg[y*W+x]=composite(bg[y*W+x],0xff070923,alpha);
    }
  }
  id = 0;
  for(float dx:{-.25f,.25f}) for(float dy:{-.25f,.25f}){
    fill_n(depth,N,0);
    cam={dx*3.4f/lens,centre+dy*3.4f/lens,-3.4f};
    alpine::showcase(angle,-1,preview,glasses);
    for(int y=0;y<H;y++)for(int x=0;x<220;x++){
      int k=y*W+x+290;
      U c=y>=87 && y<365 && depth[k]>0?pixels[k]:bg[y*W+x+30];
      auto &s=sums[y*220+x];
      s[0]+=c>>16&255; s[1]+=c>>8&255; s[2]+=c&255;
    }
  }
  for(int y=0;y<H;y++)for(int x=0;x<220;x++){
    auto &s=sums[y*220+x];
    bg[y*W+x+30]=rgb(s[0]/4,s[1]/4,s[2]/4);
  }
  copy_n(bg, N, pixels);
  cam = old;
  yaw = a;
  pitch = b;
  lens = l;
  fill_n(depth, N, 0);
}
void bars(int tab) {
  background();
  glass(24, 69, 752, 312, false, 10);
  const char *names[] = {"MAP", "INVENTORY", "GEAR", "JOURNAL"};
  for (int i = 0; i < 4; i++) {
    int x = 81 + i * 163;
    glass(x, 20, 151, 34, tab == i, 17);
    type(x + 14, 27, names[i], 19, 0xffffffff, 124);
  }
  type(25, 28, pad.active ? (playstation() ? "L1" : "LB") : "Q", 17);
  type(746, 28, pad.active ? (playstation() ? "R1" : "RB") : "E", 17);
  glass(126, 397, 548, 32);
  type(147, 405,
       pad.active ? "BUMPERS  /  PAGE      D PAD  /  MOVE      A  /  SELECT    "
                    "  B  /  BACK"
                  : "Q E  /  PAGE       ARROWS  /  MOVE       ENTER  /  SELECT "
                    "      TAB  /  BACK",
       14, 0xffffffff, 511);
}
} // namespace ice
