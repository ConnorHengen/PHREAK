namespace alpine {
vector<Vertex> pieces[123];
// Override the procedural rig without changing simulation timings.
struct Tuning {
  float stroke = 4.6f, flutter = 7, rung = 9, kickAngle = .044f,
        kickDistance = .038f, muzzleRise = .12f;
  float reload[9] = {0, .08f, .33f, .81f, 1, .94f, .56f, .13f, 0};
} motion;
void tune() {
  ifstream f("assets/motion.txt");
  Tuning t;
  if (!(f >> t.stroke >> t.flutter >> t.rung >> t.kickAngle >> t.kickDistance >>
        t.muzzleRise))
    return;
  for (float &v : t.reload)
    if (!(f >> v) || !(v >= 0 && v <= 1))
      return;
  if (t.stroke > 0 && t.stroke <= 15 && t.flutter > 0 && t.flutter <= 20 &&
      t.rung > 0 && t.rung <= 18 && abs(t.kickAngle) < .2f &&
      abs(t.kickDistance) < .2f && abs(t.muzzleRise) < .4f &&
      t.reload[0] == 0 && t.reload[8] == 0)
    motion = t;
}
bool load() {
  tune();
  int w, h, n;
  auto face=stbi_load("assets/divide/mira-face.png",&w,&h,&n,3);
  if(!face || w!=384 || h!=256){
    stbi_image_free(face);
    return false;
  }
  for(int k=0;k<w*h;k++)
    portraitTiles[k]=rgb(face[3*k],face[3*k+1],face[3*k+2]);
  stbi_image_free(face);
  const char* maps[]={"assets/divide/shell.png","assets/divide/shell-normal.png",
                      "assets/divide/shell-orm.png"};
  for(int m=0;m<3;++m){
    auto pixels=stbi_load(maps[m],&w,&h,&n,3);
    if(!pixels || w!=512 || h!=512){
      stbi_image_free(pixels);
      return false;
    }
    for(int j=0;j<w*h;++j)
      shellMaps[m][j]=rgb(pixels[3*j],pixels[3*j+1],pixels[3*j+2]);
    stbi_image_free(pixels);
  }
  auto tones=stbi_load("assets/divide/crew-skin.png",&w,&h,&n,3);
  if(!tones || w!=384 || h!=128){stbi_image_free(tones);return false;}
  for(int i=0;i<w*h;++i)complexions[i]=rgb(tones[i*3],tones[i*3+1],tones[i*3+2]);
  stbi_image_free(tones);
  auto cloth=stbi_load("assets/textiles.png",&w,&h,&n,3);
  if(!cloth || w!=512 || h!=512){stbi_image_free(cloth);return false;}
  for(int i=0;i<w*h;i++)textiles[i]=rgb(cloth[i*3],cloth[i*3+1],cloth[i*3+2]);
  stbi_image_free(cloth);
  auto data = stbi_load("assets/alpine.png", &w, &h, &n, 3);
  if (!data || w != 512 || h != 512)
    return false;
  for (int i = 0; i < 512*512; i++)
    fabric[i] = rgb(data[3 * i], data[3 * i + 1], data[3 * i + 2]);
  stbi_image_free(data);
  auto knit=stbi_load("assets/divide/thermal.png",&w,&h,&n,3);
  if (!knit || w!=128 || h!=128) {
    stbi_image_free(knit);
    return false;
  }
  for(int y=0;y<128;++y)
    for(int x=0;x<128;++x){
      auto c=knit+3*(y*128+x);
      fabric[(384+y)*512+384+x]=rgb(c[0],c[1],c[2]);
    }
  stbi_image_free(knit);
  cgltf_data *m = nullptr;
  cgltf_options opt{};
  if (cgltf_parse_file(&opt, "assets/mira.glb", &m))
    return false;
  unique_ptr<cgltf_data, decltype(&cgltf_free)> owner(m, cgltf_free);
  if (m->skins_count != 1 || m->skins[0].joints_count != 22 ||
      cgltf_load_buffers(&opt, m, "assets/mira.glb") || cgltf_validate(m) ||
      m->meshes_count != 123)
    return false;
  for (int i = 0; i < 123; i++) {
    if (m->meshes[i].primitives_count != 1)
      return false;
    auto &pr = m->meshes[i].primitives[0];
    auto pos = cgltf_find_accessor(&pr, cgltf_attribute_type_position, 0),
         uv = cgltf_find_accessor(&pr, cgltf_attribute_type_texcoord, 0),
         normals = cgltf_find_accessor(&pr,cgltf_attribute_type_normal,0),
         weights = cgltf_find_accessor(&pr,cgltf_attribute_type_weights,0),
         j = cgltf_find_accessor(&pr, cgltf_attribute_type_joints, 0);
    if (!pos || !uv || !j || !normals || normals->count!=pos->count)
      return false;
    size_t count = pr.indices ? pr.indices->count : pos->count;
    if (!count || count > ((i<64 || i>=76)?6000:4500) || count % 3 || pr.type != cgltf_primitive_type_triangles)
      return false;
    for (size_t index = 0; index < count; index++) {
      size_t k =
          pr.indices ? cgltf_accessor_read_index(pr.indices, index) : index;
      if (k >= pos->count || k >= j->count || k >= uv->count)
        return false;
      float a[4], b[4], c[4];
      cgltf_accessor_read_float(pos, k, a, 4);
      cgltf_accessor_read_float(uv, k, b, 4);
      cgltf_accessor_read_float(j, k, c, 4);
      if (!(c[0] >= 0 && c[0] < 22 && b[0] >= 0 && b[0] < 1 && b[1] >= 0 &&
            b[1] < 1))
        return false;
      Vertex vertex{{a[0],a[1],a[2]},b[0],b[1],0};
      if (!skinWeights(vertex,weights,k,c)) return false;
      float n[3];
      if(!cgltf_accessor_read_float(normals,k,n,3)) return false;
      vertex.normal={n[0],n[1],n[2]};
      if(!(abs(vertex.normal.len()-1)<.01f)) return false;
      pieces[i].push_back(vertex);
    }
  }

  return true;
}
struct Strand {
  float offset = 0, speed = 0;
  void tick(float force, float dt) {
    speed += dt * (force - 64 * offset - 6.2f * speed);
    offset = clamp(offset + speed * dt, -.89f, .89f);
  }
};
Strand sway, trail, pack;
struct TailBend {float side=0, back=0;} bends[7];
struct Movement {
  V air{},rollAxis{};
  float takeoffY=0;
  bool inFlight=false;
  float snow=0, roll=0, stumble=0, camera=0, grip=0;
  float tuck() const {return sin(pi*roll);}
} movement;
float lastTurn;
// Crossfade hand targets independently of locomotion. Avoid restarting
// the transition on secondary passes (reflections and aiming).
float gripMix[6]{};
float readyTime=0,raised=0,runLean=0;
float gait = 0, swim = 0, climb = 0, airborne = 0;
// A pair of rungs per cycle. Drive the pose by distance so reversing
// direction or pausing on a ladder keeps the planted limb in place.
struct Contact { float height, pull; };
Contact ladderContact(int side, bool hand) {
  bool station = abs(g.grip.top.y - g.grip.base.y - 11.5f) < .01f;
  float pitch = station ? .34f : .33f;
  float first = station ? .25f : .18f;
  float y = g.p.y - g.grip.base.y;
  float offset = first + (hand ? 4 * pitch : .08f);
  float phase = .25f + y / (2 * pitch) + ((side > 0) == hand ? .5f : 0.f);
  float t = phase - floor(phase);
  float u = clamp((t - .5f) * 2, 0.f, 1.f);
  float reach = u * u * (3 - 2 * u);
  return {offset + 2 * pitch * (.25f + reach - t), .115f * sin(pi * u)};
}
float reloadPose() {
  float t = clamp(reloadTime / guns[g.weapon].reload, 0.f, 1.f);
  float u = (1 - t) * 8;
  int i = min(7, int(u));
  return motion.reload[i] + (motion.reload[i + 1] - motion.reload[i]) * (u - i);
}
void tick(float dt) {
  float facing = divide::active() ? divide::bodyYaw() : g.angle;
  float turn = clamp(remainder(facing - lastTurn, 2 * pi) / dt, -6.f, 6.f);
  lastTurn = facing;
  static V prev{};
  V velocity = (g.p - prev) * (1 / max(dt, .001f));
  prev = g.p;
  if (velocity.len() > 16)
    velocity = {};
  V local = velocity.yaw(-facing);
  auto approach = [&](float &weight, bool active) {
    weight += clamp(float(active) - weight, -dt * 8, dt * 9);
  };
  approach(gait, stridePose != 0 && !g.grip.mode && !immersed(g.p) &&
                     abs(g.vy) < .1f);
  runLean+=(gait*clamp((local.z-2.4f)/4.f,0.f,1.f)-runLean)*(1-exp(-dt*10.f));
  approach(climb, g.grip.mode != 0);
  for(int mode=0;mode<6;++mode)
    gripMix[mode]+=(float(g.grip.mode==mode)-gripMix[mode])*(1-exp(-dt*14.f));
  approach(swim, immersed(g.p) && g.vy <= 0);
  approach(airborne, abs(g.vy) > .1f && !g.grip.mode && !g.ride);
  auto &m=movement;
  m.roll=max(0.f,m.roll-dt/.64f);
  m.stumble=max(0.f,m.stumble-dt/.46f);
  m.grip+=(float(g.grip.mode!=0)-m.grip)*(1-exp(-dt*10));
  m.camera+=(.16f*sin(m.stumble*pi)+.27f*m.tuck()-m.camera)*(1-exp(-dt*14));
  pack.tick(-local.y*3.f+sin(2*stridePose)*gait*7.f,dt);
  sway.tick(turn * 9 - local.x * 6 + sin(stridePose) * 31, dt);
  trail.tick(clamp(-g.vy * 7, -44.f, 44.f) + abs(local.z) * 7 +
                 (stridePose ? 11 * cos(stridePose * 2) : 0),
             dt);
  // Propagate changes from the tie to the tip independently of render rate.
  TailBend target{sway.offset,trail.offset};
  for(auto &link:bends){
    float follow=1-exp(-dt*32);
    link.side+=(target.side-link.side)*follow;
    link.back+=(target.back-link.back)*follow;
    target=link;
  }
}
float previewTime = 0;
int actorIndex;
void piece(int i, const Basis *rig, bool actor = false, int head = -1,bool talking=false,bool eyewear=false,int tone=-1) {
  auto &part = pieces[i];
  for (int k = 0; k < part.size(); k += 3) {

    // The permanent mesh uses atlas tile 13 only for blonde hair.
    // Knits expose side locks. The hood exposes only the front fringe.
    bool hair = i == 100 && int(part[k].u * 4) + 4 * int(part[k].v * 4) == 13;
    if (hair && head == 10 && (part[k].p.z < .073f || part[k].p.y < 1.62f))
      continue;
    bool knit = hair && ((head >= 2 && head <= 6) || head == 10);
    float hairline = head == 10 ? 1.746f : 1.713f;
    if (knit && min({part[k].p.y, part[k + 1].p.y, part[k + 2].p.y}) >= hairline)
      continue;
    int tile=int(part[k].u*4)+4*int(part[k].v*4);
    bool eye=(i==0 || i>=102) && (tile==8 || tile==11 || tile==0) &&
             abs(part[k].p.x)<.09f && abs(part[k].p.y-1.641f)<.012f;
    float blink=eye ? clamp(1.f-abs(remainderf((fittingRoom?previewTime:clockTime)+1.2f,4.17f))*9.f,0.f,1.f) : 0.f;
    bool mouth=talking && tile==3;
    Point p[3];
    for (int j = 0; j < 3; j++) {
      auto v = part[k + j];
      if(mouth && v.p.y<1.582f)
        v.p.y-=.004f*(1+sin(clockTime*36));
      if(blink>0){
        float lid=1.639f+.12f*(abs(v.p.x)-.04f);
        v.p.y+=(lid-v.p.y)*blink*(tile==0?.79f:.99f);
      }
      if(hair && (head==8 || head==9)){
        float band=clamp(1-abs(v.p.y-1.696f)/.060f,0.f,1.f);
        v.p.x*=1-.085f*band;
        v.p.z*=1-.16f*band;
      }
      if (knit){
        // Tuck the fringe behind the band before it reaches the brim.
        float tuck=clamp((v.p.y-1.607f)/.045f,0.f,1.f);
        tuck=tuck*tuck*(3-2*tuck);
        v.p.x*=1-.155f*tuck;
        v.p.z*=1-(head==10?.12f:.355f)*tuck;
        v.p.y=min(v.p.y,hairline);
      }
      if(hair && eyewear && v.p.z>.035f){
        // Sweep loose tips around the hinge, clear of the lens and cheek.
        float tuck=clamp((1.704f-v.p.y)/.059f,0.f,1.f);
        tuck*=tuck*(3-2*tuck);
        v.p.x+=(copysign(.085f,v.p.x)-v.p.x)*tuck*.94f;
        v.p.z-=(v.p.z-.047f)*tuck*.96f;
      }
      p[j] = {v.pose(rig), v.u * 4, v.v * 4, v.posedNormal(rig)};
      if (actor)
        id = 100 + actorIndex * 32 + v.joint;
    }
    if (!knit && !blink && !mouth && !(hair && eyewear))
      gpu::skinTriangle(&part[k]);
    int swatch=int(p[0].u)+4*int(p[0].v);
    int material=234+swatch;
    if(((i>=25 && i<=36)||(i>=88 && i<100)) && swatch>=0 && swatch<12) material=66+swatch;
    if(i==1 || i==2){
      if(swatch==14) material=78;
      else if(swatch==0) material=79;
    }
    if((i==0 || i==100 || i>=102) && (part[k].joint==5 || part[k].joint==4)){
      switch(swatch){
      case 12: material=26; break; // skin
      case 13: material=27; break; // hair
      case 0: material=28; break;  // brows and lashes
      case 3: material=29; break;  // lips
      case 8: material=30; break;  // iris
      case 11: material=31; break;
      }
    }
    if(i>=3 && i<=12 && (swatch==i-1 || (i>=9 && swatch==0)))material=258+i-3;
    if(i>=114 && i<=118)material=258+swatch;
    if(i==24 || i==87){
      if(swatch==11)material=273;
      if(swatch==0 && part[k].p.y>1.413f)material=270;
    }
    if(tone>=0 && swatch==12)material=274+tone;
    if(i==120 && swatch==5 && part[k].p.y<1.31f)material=235;
    if(i==122 && swatch==10)material=273;
    tri(p[0],p[1],p[2],material,1.f);
  }
}
void avatar(const Basis *rig, const int *worn, bool live,int glasses=-2) {
  if(glasses==-2)glasses=g.outfit.eyewear();
  if(glasses>=0 && (worn[0]<0 || worn[0]>=2))piece(1+glasses,rig);
  if(worn[1]==11)piece(118,rig);
  piece(0, rig, false, worn[0]);
  piece(100,rig,false,worn[0],false,glasses>=0);
  if(!live || !divide::usingAxes() || handTime || immersed(g.p) || g.sip || divide::taking>=0)piece(101,rig);
  for (int i = 0; i < 5; i++)
    if (worn[i] >= 0) {
      if(i==4 && live){
        Basis straps[22];
        copy_n(rig,22,straps);
        for(auto &b:straps)b.o=b.o+b.y*clamp(pack.offset*.25f,-.035f,.035f);
        gpu::skeleton(straps);
        piece(1+i*12+worn[i],straps);
        gpu::skeleton(rig);
      } else piece(1+i*12+worn[i],rig);
    }
    else if (i >= 1 && i <= 3)
      piece(60 + i, rig);
  if (worn[0] == 10)
    return;
  // Bury the entire root ring in the scalp. The first span stays rigid.
  bool tucked=worn[0]>=2 && worn[0]<=6;
  V a=rig[5].point({0,tucked?1.616f:1.669f,-.105f});
  Point previous[11];
  V across=rig[5].x;
  for (int j = 0; j < 7; j++) {
    float t = j / 6.f;
    V d = {live ? (bends[j].side * 1.82f + movement.snow*.17f*sin(clockTime*3))*t : 0.f, -.52f - t,
           -.83f + t * .92f - (live ? bends[j].back * t * 1.65f : 0)};
    V b = a + (rig[5].point(d.unit() * .078f) - rig[5].o);
    // Transport the section frame along the simulated strand to avoid twisting.
    V axis=(b-a).unit(), front=axis.cross(across).unit();
    across=front.cross(axis).unit();
    Point next[11];
    constexpr float widths[]={.049f,.032f,.034f,.054f,.057f,.044f,.024f,.003f};
    for(int k=0;k<=10;k++){
      float angle=2*pi*k/10;
      V n=across*cos(angle)+front*sin(angle);
      if(!j)previous[k]={a+n*widths[0],.1f+.08f*k,.05f,n};
      next[k]={b+n*widths[j+1],.1f+.08f*k,.05f+.125f*(j+1),n};
      if(k){
        int material=j==1?234:27;
        tri(previous[k-1],previous[k],next[k],material,1.f);
        tri(previous[k-1],next[k],next[k-1],material,1.f);
      }
    }
    copy_n(next,11,previous);
    a = b;
  }
}

// Use a relaxed pose on the equipment turntable. No animation state changes.
void showcase(float angle, int single = -1,const int *preview=nullptr,int glasses=-2) {
  Basis pose[22]{};
  for (int b = 0; b < 22; b++) {
    int s = b >= 14 ? 1 : -1, first = s < 0 ? 6 : 14;
    auto place = [&](V p) {
      float breath = sin(previewTime * 1.83f);
      float shift = sin(previewTime * 1.19f);
      if (b == 5)
        p=pivot[5]+(p-pivot[5]).pitch(.12f+.021f*breath).yaw(-.18f+.085f*shift);
      if (b < 10 || (b >= 14 && b < 18)) {
        p.x += .012f*shift;
        p.y += .008f*breath*clamp((p.y-.94f)*2,0.f,1.f);
      } else
        p.x += .012f*shift*clamp((p.y-.18f)/.74f,0.f,1.f);
      if (b >= first && b < first + 4)
        p = pivot[first + 1] + (p - pivot[first + 1]).roll(-s * 1.395f);
      if (b >= first + 4)
        p.x *= 1.07f;
      return p.yaw(angle);
    };
    V a = place({});
    pose[b] = {a, place(X) - a, place(Y) - a, place(Z) - a};
  }
  bool wasFitting=fittingRoom;
  fittingRoom=single<0;
  if (single < 0)
    avatar(pose, preview ? preview : g.outfit.worn, false,glasses);
  else
    piece(single, pose);
  fittingRoom=wasFitting;
}
void bake() {
  filesystem::create_directories("assets/icons");
  viewmodel = true;
  for (int i = 0; i < 60; i++) {
    fill_n(depth, N, 0);
    fill_n(pixels, N, 0);
    float angle = (i >= 48 ? 0.f : pi) + .42f;
    int row = i / 12;
    float middle[] = {i<2?1.642f:1.69f, 1.13f, .565f, .16f, 1.25f},
          size[] = {i<2?.25f:.56f, 1.15f, 1.08f, .63f, .85f};
    // Perspective projection using the same rigid bind pose as the live
    // preview.
    viewmodel = false;
    cam = {0, middle[row], -3};
    yaw = pitch = 0;
    lens = 995 / size[row];
    showcase(angle, i + 1);
    unsigned char img[96 * 96 * 4]{};
    for (int y = 0; y < 96; y++)
      for (int x = 0; x < 96; x++) {
        int a = 0, r = 0, b = 0, green = 0;
        for (int v = 0; v < 4; v++)
          for (int u = 0; u < 4; u++) {
            int k = 400 - 192 + x * 4 + u + (225 - 192 + y * 4 + v) * W;
            if (depth[k] <= 0)
              continue;
            U c = pixels[k];
            a++;
            r += c >> 16 & 255;
            green += c >> 8 & 255;
            b += c & 255;
          }
        auto *d = img + 4 * (x + y * 96);
        if (a) {
          d[0] = r / a;
          d[1] = green / a;
          d[2] = b / a;
          d[3] = a * 255 / 16;
        }
      }
    stbi_write_png(("assets/icons/" + to_string(i) + ".png").c_str(), 96, 96, 4,
                   img, 384);
  }
}
} // namespace alpine
