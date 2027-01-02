bool flashPending = false;
void renderScene() {
  flashPending = false;
  for (int y = 0; y < H; y++)
    fill_n(pixels + y * W, W, rgb(90 + y * .45, 125 + y * .32, 145 + y * .21));
  fill_n(depth, N, 0);
  fill_n(optics::emission, N, 0);
  fill_n(ids, N, 0);
  lens = sightLens();
  cam = g.p + Y * ((g.ride          ? .8f
                    : immersed(g.p) ? 1.56f
                    : crouch        ? 1.02f
                                    : 1.57f) +
                   .035f * sin(bob));
  yaw = g.angle;
  pitch = g.look + kick * .05f;
  followPlayer();
  cameraAxis = Z.pitch(pitch).yaw(yaw);
  rightAxis = X.yaw(yaw);
  upAxis = Y.pitch(pitch).yaw(yaw);
  khumbu::draw();
  if(divide::active())copy_n(pixels,N,mountainSky);
  lighting::select();
  gpu::start();
  gpu::frame.constants.projection.w =
      divide::active()          ? (outside(g.p) ? .000029f + .00049f*pow(spindrift(g.p),2.65f) : .00029f)
      : range3d::active(g.p)    ? .000103f
      : ridge::on(g.p)          ? .00023f
      : g.level && outside(cam) ? .00062f * (min(g.level, 3) + 1)
                                : .00038f;
  if (powder::deep())
    powder::indexTiles();
  shotFaces.clear();
  captureCover = chasing;
  optics::beginMirror();
  if (gpu::tiles.empty())
    gpu::materials();
  tiles::reset();
  collect = true;
  if (g.cave.active)
    hollow::draw();
  else
    world();
  captureCover = false;
  flushBands();
  if (!g.cave.active) {
    fixtureLight();
    freightLighting();
  }
  lighting::illuminate();
  drawShards();
  resolvingWater = true;
  id = 0;
  stable_sort(waterFaces.begin(), waterFaces.end(),
              [](auto &a, auto &b) { return a.distance > b.distance; });
  for (auto &w : waterFaces) {
    id = w.object;
    tri(w.a, w.b, w.c, w.material, w.light);
  }
  id = 0;
  resolvingWater = false;
  waterFaces.clear();
  optics::burst();
  optics::bloom();
  targeting.observe();
  if (!g.cave.active)
    snowfall();
  vapor();
  particles();
  drawBlasts();
  auto &gun = guns[g.weapon];
  for (int i = 0; i < gun.pellets; i++) {
    float angle = i * 2.4f + clockTime * 6;
    float r = (divide::usingAxes()?0.f:gun.spread) * (1 - .48f * zoom) *
              (i                                  ? (.46f + .07f * i)
               : (g.weapon == 1 || g.weapon == 4) ? .65f
                                                  : 0.f);
    int dx = int(r * cos(angle)), dy = int(r * sin(angle)),
        k = mid + dx + dy * W;
    V ray = cameraAxis + rightAxis * (dx / lens) - upAxis * (dy / lens);
    pellets[i] = depth[k] > 0
                     ? Hit{ids[k], mats[k], cam + ray * (1 / depth[k] - .003f),
                           normals[k]}
                     : Hit{};
  }
  target = pellets[0];
  for (auto &p : projectiles)
    if (p.age > 0)
      pipe(p.p, p.p - p.v * .023, .086, p.color == 0xff57f4ff ? 224 : 88, 3);
  for (int i = 1; i < 4; i++)
    if (g.minds[i].mode == Engaged && specialist(i) && !role(i) &&
        g.guards[i].hp > 0 && g.guards[i].delay < .62f && targeting.seen[i]) {
      V origin = g.guards[i].p + Y * 1.32f;
      pipe(origin, cam + cameraAxis * .55f - Y * .16f, .006, 63, 1.8);
    }

  if (g.arcDelay > 4.73f) {
    V origin = chasing ? g.p + Y * 1.32f
                       : cam + cameraAxis * .42f + rightAxis * .15f - Y * .13f;
    for (int i = 0; i < arcs; i++) {
      V a = origin;
      for (int j = 1; j <= 12; j++) {
        V b = origin + (discharge[i] - origin) * (j / 12.f);
        if (j < 12)
          b.y += .086f * sin(clockTime * 110 + j * 13.4f);
        pipe(a, b, .032, 224, 3);
        a = b;
      }
      origin = discharge[i];
    }
  }
  if(opticActive())return;
  if (chasing) {
    Guard hero{g.p};
    if(divide::active() && !g.grip.mode){
      float offset=divide::anchored ? .405f : .29f*divide::slopePose;
      hero.p=hero.p+(Y*sin(divide::facePitch)-divide::uphill*cos(divide::facePitch))*offset;
    }
    hero.phase = abs(g.vy) > .1f ? 1.17f : (alpine::gait ? bob : stridePose);
    guard(hero, 0, 3, divide::active() ? divide::bodyYaw() : g.angle, false,
          true);
    id = 0;
    return;
  }
  if (!playing || g.ride)
    return;
  lens = 415;
  viewmodel = true;
  id = 0;
  if (immersed(g.p) || g.grip.mode || (divide::active() && (divide::usingAxes() || divide::slopePose>.05f))) {
    gloves({}, 0);
    viewmodel = false;
    return;
  }
  V p{.155f - .155f * zoom + .008f * sin(bob * .5f),
      -.151f + .067f * zoom - .103f * alpine::reloadPose() + .007f * cos(bob) +
          .025f * kick,
      .39f - .055f * kick};
  p.y -= .07f*(1-alpine::raised) + drawTime * .62f + (g.weapon == 1 ? .032f * zoom : 0);
  if (g.sip > 0) {
    drinkModel();
    viewmodel = false;
    return;
  }
  gloves(p, reloadTime / guns[g.weapon].reload);
  if (g.grip.mode) {
    viewmodel = false;
    return;
  }
  if (handTime > 0) {
    viewmodel = false;
    return;
  }
  if (g.weapon >= 3) {
    p.y -= zoom * (g.weapon == 5 ? .067f : .036f);
    fieldGun(g.weapon, p, Z, Y, kick, alpine::reloadPose(), true);
    viewmodel = false;
    return;
  }
  box(p + V{-.035, -.14, 0}, {.07, .14, .074}, 9);
  // Side controls, transverse pins and guard in the first-person grip frame.
  for(float z:{.015f,.09f})
    pipe(p+V{-.05f,.005f,z},p+V{.05f,.005f,z},.006,4,1.4);
  box(p+V{-.052,.014,.008},{.014,.014,.05},33);
  box(p+V{-.011,-.085,.051},{.022,.009,.09},33);
  box(p+V{-.011,-.08,.132},{.022,.051,.01},33);
  if (g.weapon == 2) {
    for (int sign : {-1, 1}) {
      V offset = X * (.032f * sign);
      pipe(p + offset - Z * .035f, p + offset + Z * .65f, .032f, 42, 1.4);
      pipe(p + offset - Z * .037f, p + offset - Z * .036f, .019f, 33, .55f);
    }
    pipe(p - Y * .042f, p - Y * .042f + Z * .34f, .053f, 43, 1.5);
    for (int j = 0; j < 6; j++)
      pipe(p - Y * .042f + Z * (.16f + j * .021f),
           p - Y * .042f + Z * (.17f + j * .021f), .056f, 43, .75);
    for(float side:{-1.f,1.f}){
      V lug=p+X*(side*.032f);
      pipe(lug+Z*.55f,lug+Z*.577f,.037,33);
      pipe(lug+Z*.63f,lug+Z*.65f,.034,4);
    }
    pipe(p + Y * .035f, p + Y * .035f + Z * .64f, .007, 33);
    box(p + V{-.006, .038, .61}, {.012, .016, .012}, 12, 2);
  } else if (g.weapon == 1) {
    box(p + V{-.047, -.041, -.04}, {.094, .081, .39}, 42, 1.4);
    pipe(p + Z * .34f, p + Z * .6f, .032f, 33);
    for (int j = 0; j < 12; j++)
      box(p + V{-.038, .041, .024f * j}, {.076, .009, .013}, 33, 1.7);
    for (int side : {-1, 1})
      box(p + V{side * .03f - .005f, .05, -.015}, {.01, .044, .04}, 33);
    box(p + V{-.035, .091, -.015}, {.07, .009, .04}, 42);
    box(p + V{-.004, .05, .27}, {.008, .028, .01}, 38, 2);
    box(p + V{-.023, -.24, .165}, {.046, .21, .063}, 33);
    for(int j=0;j<5;j++)
      pipe(p+Z*(.37f+j*.032f),p+Z*(.386f+j*.032f),.039,42);
    box(p+V{-.027,-.244,.16},{.054,.018,.073},4);
  } else {
    box(p + V{-.04, -.027, -.037}, {.08, .052, .29}, 9, 1.55);
    pipe(p + Y * .02f - Z * .045f, p + Y * .02f + Z * .31f, .037, 9, 1.7);
    for (int s : {-1, 1})
      box(p + V{s * .025f - .006f, .045, -.03}, {.012, .023, .025}, 4, 1.6);
    box(p+V{-.021,.049,.067},{.042,.009,.066},33);
    box(p+V{-.016,.055,.073},{.032,.005,.052},4);
    box(p + V{-.005, .055, .21}, {.01, .016, .01}, 6, 1.7);
    box(p + V{-.039, -.02, -.05}, {.078, .062, .016}, 9, .6);
    box(p + V{-.023, -.009, -.052}, {.046, .038, .01}, 14, .65);
    for (int s : {-1, 1}) {
      box(p + V{s * .025f - .007f, .044, -.047}, {.014, .024, .02}, 9);
      box(p + V{s * .025f - .003f, .055, -.048}, {.006, .006, .002}, 12, 2.4);
      for (int j = 0; j < 8; j++)
        box(p + V{s * .041f - .002f, -.017, -.027f + .009f * j},
            {.004, .05, .004}, 9, .58);
    }
  }
  if (g.weapon)
    p.z += .29f;
  muzzleBurst(p + Z * .315f, Z, Y, g.weapon);
  viewmodel = false;
}
// Dither the 3D scene to RGB555 before compositing text and indicators.
void scene() {
  renderScene();
  if (gpu::capture)
    for (int i = 0; i < N; i++)
      if (gpu::previous[i] != pixels[i] || depth[i] == 0)
        gpu::frame.visible[i].tag = 0;
  if (!gpu::dither)
    return;
  constexpr int pattern[] = {0, 8,  2, 10, 12, 4, 14, 6,
                             3, 11, 1, 9,  15, 7, 13, 5};
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      U &p = pixels[y * W + x];
      int bias = pattern[(y % 4) * 4 + x % 4] / 2;
      auto channel = [&](int shift) {
        return min(248, int((p >> shift) & 255) + bias) & 248;
      };
      p = rgb(channel(16), channel(8), channel(0));
      if (gpu::capture)
        gpu::previous[y * W + x] = p;
    }
}
