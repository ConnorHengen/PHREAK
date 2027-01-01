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
    if(storm>.7f){
      // The mountain panorama has no scene depth. Fade its skyline into the storm front.
      float skyMist=clamp((storm-.7f)*.96f,0.f,.96f);
      for(int k=0;k<N;++k)if(depth[k]==0) pixels[k]=composite(pixels[k],0xffafc4d9,skyMist);
      float veil=clamp((storm-.7f)*.21f,0.f,.6f)*(.56f+.44f*gust);
      for(int y=0;y<H;y+=2){
        float sheet=.62f+.22f*sin(y*.035f+wind*.67f)+.16f*cos(y*.083f-wind*.35f);
        for(int x=0;x<W;x+=2){
          int u=(x/3+int(y*.41f-wind*19))&127,v=(y/2+int(wind*3))&127;
          float cloud=clamp((float(firnTile[v*128+u]>>16&255)-176.f)/68.f,.1f,1.f);
          float a=veil*(.22f+.78f*sheet*cloud)*clamp(1-depth[y*W+x]*3,0.f,1.f);
          for(int k:{0,1,W,W+1}){
            int index=y*W+x+k;
            if(depth[index]<.25f)pixels[index]=composite(pixels[index],0xffb8cde1,a);
          }
        }
      }
    }
    // The wind carries low plumes across the slope. Project each plume
    // into the depth buffer so it disappears behind rocks and the player.
    if(storm>.8f){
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
        float opacity=.34f*(.3f+.7f*gust)*clamp((storm-.8f)*.7f,0.f,1.f);
        for(int y=max(0,int(cy-h));y<min(H,int(cy+h));++y)
          for(int x=max(0,int(cx-w));x<min(W,int(cx+w));++x){
            int k=y*W+x;
            float u=(x-cx)/w,v=(y-cy)/h;
            float a=max(0.f,1-u*u-v*v)*opacity;
            if(depth[k]*z<1)pixels[k]=composite(pixels[k],0xffe6f5ff,a);
          }
      }
    }
    auto wrap=[](float a,float size){return a-size*floor(a/size+.5f);};
    for(int i=0;i<int(1900+storm*2300);i++){
      int layer=i%3;
      float size=8+layer*10;
      V p={wrap(i*13.327f+wind*(.77f+.023f*(i%19))-cam.x,size),
           wrap(i*7.741f-clockTime*(1.2f+.12f*(i%13))-cam.y,size),
           wrap(i*3.479f-clockTime*.41f-cam.z,size)};
      float z=p.dot(cameraAxis);
      if(z<.42f)continue;
      float x=W*.5f+lens*p.dot(rightAxis)/z,y=H*.5f-lens*p.dot(upAxis)/z;
      if(x<0||x>=W||y<0||y>=H)continue;
      float opacity=clamp((size*.5f-p.len())*.72f,0.f,.94f)/(1+.25f*layer);
      int streak=2+int((1+gust)*storm*4/(1+z));
      for(int j=0;j<streak;j++){
        int u=int(x+rightAxis.x*j),v=int(y+j*.48f);
        if(u<0||u>=W||v>=H)break;
        int k=v*W+u;
        if(depth[k]*z<1) pixels[k]=composite(pixels[k],0xfff1faff,opacity*(1-.65f*j/streak));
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
// A fixed crystal field keeps the ice attached to the lens during turns.
// Cold controls the advancing front, so warming retraces the same branches.
void frost() {
  if(g.cold<.04f)return;
  struct LensIce {
    float edge[N]{}, veins[N]{};
    unsigned seed=139;
    float rand01(){
      seed=1664525u*seed+1013904223u;
      return float(seed>>16)/65536.f;
    }
    void branch(float x,float y,float angle,int length,int order){
      float dx=cos(angle),dy=sin(angle);
      for(int j=0;j<length;j++){
        x+=dx;y+=dy;
        if(x<0||x>=W||y<0||y>=H)break;
        int k=int(y)*W+int(x);
        float strength=(.46f+.18f*order)*(1-.58f*j/length);
        veins[k]=max(veins[k],strength);
        if(order && int(x)+1<W)veins[k+1]=max(veins[k+1],strength*.44f);
        if(order && j>2 && j%(3+order)==0)
          for(float side:{-1.f,1.f})
            branch(x,y,angle+side*(.87f+.21f*rand01()),
                   int((length-j)*(.21f+.25f*rand01())),order-1);
      }
    }
    LensIce(){
      for(int i=0;i<220;i++){
        bool vertical=i%4<2, far=i%2;
        float x=vertical?rand01()*W:far?W-1:0;
        float y=vertical?(far?H-1:0):rand01()*H;
        float angle=vertical?(far?-1:1)*pi*.5f:far?pi:0;
        branch(x,y,angle+1.3f*(rand01()-.5f),int(24+rand01()*118),2);
      }
      for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        float u=abs(2.f*x/W-1),v=abs(2.f*y/H-1);
        float a=u*u,b=v*v;
        float noise=float(firnTile[(y&127)*128+(x&127)]>>16&255)-215;
        edge[y*W+x]=max(0.f,1.f-sqrt(sqrt(a*a+b*b))+.0019f*noise);
      }
    }
  };
  static const LensIce ice;
  for(int k=0;k<N;k++){
    float vein=ice.veins[k];
    float front=.55f*g.cold-ice.edge[k];
    if(front<-.085f)continue;
    float a=clamp(front*2.f,0.f,1.f);
    float crystal=vein*clamp((front+.085f)*10.f,0.f,1.f);
    U c=composite(pixels[k],0xff4579a6,a*.51f);
    pixels[k]=composite(c,0xffdbf7ff,min(.94f,.29f*a*a+crystal)*min(1.f,g.cold*4));
  }
}
