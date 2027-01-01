namespace divide { float terrainAt(V); }
void stampSnow(V p, float angle, int side, bool running) {
  float slope = !divide::active() && g.level ? (section(p.z + .1f).y - section(p.z - .1f).y) * 5 : 0;
  powder::press(p, angle, side, slope,
                (running ? 78 : 62) + min(5, g.level) * 8);
}
void stepTrack(int walker, V a, V b) {
  static float distance[32]{};
  static int side[32]{};
  if (!outside(b) || g.cave.active)
    return;
  V d = b - a;
  float len = d.len();
  if (len < .0001f || len > .4f)
    return;
  if(divide::active() && abs(b.y-divide::terrainAt(b))<.09f)
    powder::plough(a,b,.18f);
  distance[walker] += len;
  if (distance[walker] < .56f)
    return;
  distance[walker] = 0;
  int foot = side[walker] ^= 1;
  float angle = atan2(d.x, d.z);
  V p = b + X.yaw(angle) * (foot ? .105f : -.105f);
  p.y = ground(p) + .021f;
  if (abs(p.y - b.y) < .32f)
    stampSnow(p, angle, foot, len > .025f);
}
void tracks() {
  if (powder::deep())
    return;
  for (auto &t : powder::tiles) {
    if (t.level != g.level)
      continue;
    V o{float(t.x), t.height, float(t.z)};
    if ((o - cam).len() > 30)
      continue;
    powder::active = &t;
    quad(o, X, Z + Y * t.slope, 64);
  }
}
float spindrift(V p) {
  float front =
      .5f + .32f * sin(clockTime * .047f) + .18f * sin(clockTime * .126f);
  return .24f + front * 1.48f + clamp((p.z - 320) / 720, 0.f, 2.4f);
}
void snowfall() {
  if (!outside(cam))
    return;
  float storm = divide::active() ? spindrift(cam) : 1 + min(g.level, 3);
  if(divide::active()){
    // Recycle world-space flakes in three camera-centred volumes. Each
    // layer falls at its own speed and samples the same moving gust front.
    float gust=.5f+.5f*sin(clockTime*1.18f+cam.z*.033f);
    float wind=clockTime*(2.f+clamp((cam.z-320)/300,0.f,5.f))
               -1.4f*cos(clockTime*1.18f+cam.z*.033f);
    // Low drifting spindrift crosses the ground in gusts. Depth is
    // inverse distance, so the closest objects stay legible in whiteouts.
    if(storm>1.35f){
      float veil=clamp((storm-1.35f)*.31f,0.f,.8f)*(.35f+.65f*gust);
      for(int y=0;y<H;y+=2){
        float sheet=.55f+.45f*sin(y*.054f+wind*.67f);
        for(int x=0;x<W;x+=2){
          float a=veil*(.63f+.37f*sheet)*clamp(1-depth[y*W+x]*4,0.f,1.f);
          for(int k:{0,1,W,W+1}){
            int index=y*W+x+k;
            if(depth[index]<.25f)pixels[index]=shade(pixels[index],1-a,a);
          }
        }
      }
    }
    // The wind carries low plumes across the slope. Project each plume
    // into the depth buffer so it disappears behind rocks and the player.
    if(storm>1.1f){
      for(int j=0;j<18;j++){
        V p=cam+cameraAxis*(4.f+(j%7)*2.2f);
        p.x=floor(p.x/24)*24+fmod(24.f+wind*1.6f+j*7.73f,24.f);
        p.z=floor(p.z/6)*6+fmod(j*2.64f,6.f);
        p.y=divide::terrainAt(p)+.48f;
        V v=p-cam;
        float z=v.dot(cameraAxis);
        if(z<3 || z>22)continue;
        int cx=400+int(lens*v.dot(rightAxis)/z),cy=225-int(lens*v.dot(upAxis)/z);
        float w=1.85f*lens/z,h=.29f*lens/z;
        float opacity=.19f*gust*clamp((storm-1.f)*.55f,0.f,1.f);
        for(int y=max(0,int(cy-h));y<min(H,int(cy+h));++y)
          for(int x=max(0,int(cx-w));x<min(W,int(cx+w));++x){
            int k=y*W+x;
            float u=(x-cx)/w,v=(y-cy)/h;
            float a=max(0.f,1-u*u-v*v)*opacity;
            if(depth[k]*z<1)pixels[k]=shade(pixels[k],1-a,a);
          }
      }
    }
    auto wrap=[](float a,float size){return a-size*floor(a/size+.5f);};
    for(int i=0;i<int(1400+storm*1300);i++){
      int layer=i%3;
      float size=8+layer*10;
      V p={wrap(i*13.327f+wind*(.77f+.023f*(i%19))-cam.x,size),
           wrap(i*7.741f-clockTime*(1.2f+.12f*(i%13))-cam.y,size),
           wrap(i*3.479f-clockTime*.41f-cam.z,size)};
      float z=p.dot(cameraAxis);
      if(z<.42f)continue;
      float x=W*.5f+lens*p.dot(rightAxis)/z,y=H*.5f-lens*p.dot(upAxis)/z;
      if(x<0||x>=W||y<0||y>=H)continue;
      float opacity=clamp((size*.5f-p.len())*.48f,0.f,.7f)/(1+.46f*layer);
      int streak=1+int((1+gust)*storm*2/(1+z));
      for(int j=0;j<streak;j++){
        int u=int(x+rightAxis.x*j),v=int(y+j*.48f);
        if(u<0||u>=W||v>=H)break;
        int k=v*W+u;
        if(depth[k]*z<1) pixels[k]=shade(pixels[k],1-opacity,opacity);
      }
    }
    return;
  }
  float wind = clockTime * 94 + sin(clockTime * .65f) * 26;
  for (int i = 0; i < storm * 430; i++) {
    int y = (i * 137 + int(clockTime * (90 + i % 170))) % H;
    int x =
        (i * 317 +
         int(wind * (.75f + (i % 75) * .01f) + sin(i + clockTime) * 11) + W) %
        W;
    for (int j = 0; j <= i % 3 + int(storm * .48f); j++) {
      int k = (y + j / 2) % H * W + (x + j) % W;
      if (depth[k] < .4f)
        pixels[k] = shade(pixels[k], .52f, .71f);
    }
  }
}
void frost() {
  if (g.cold < .04f)
    return;
  static float reach[N], fracture[N];
  static bool ready = false;
  if (!ready) {
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        reach[y * W + x] = 174 + 13 * sin(x * .043f + y * .061f) +
                           7 * sin(x * .121f - y * .13f);
        fracture[y * W + x] = abs(
            sin((x + y * .71f) * .089f + sin(y * .15f) * .36f + sin(x * .08f)));
      }
    ready = true;
  }
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float d = min(min(x, W - 1 - x) * .55f, float(min(y, H - 1 - y)));
      float edge = reach[y * W + x];
      if (d > g.cold * edge)
        continue;
      U c = arctic[(y % 64) * 256 + 192 + x % 64];
      float crust = g.cold - d / edge;
      float branch = fracture[y * W + x];
      float a = min(.96f, crust * (.32f + 1.03f * (c & 255) / 255.f) +
                              (branch < .052f ? crust * .48f : 0.f));
      pixels[y * W + x] = shade(pixels[y * W + x], 1 - a, a * 1.26f);
    }
}
