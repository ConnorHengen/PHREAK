// Same local grip frame in both cameras, racks, floor drops and thumbnails.
void muzzleBurst(V tip, V axis, V up, int gun) {
  if (flash <= 0)
    return;
  V right = up.cross(axis);
  float size = (gun == 2 ? .195f : .135f) * clamp(flash / .065f, .4f, 1.f);
  for (int j = 0; j < 10; ++j) {
    float a = j * .2f * pi + clockTime * 31;
    V d = right * cos(a) + up * sin(a), tangent = up * cos(a) - right * sin(a);
    V core = tip + axis * .035f;
    tri({core - tangent * size * .26f, 0, 0},
        {core + tangent * size * .26f, 1, 0},
        {core + (axis * .81f + d * (j % 2 ? .52f : 1.f)) * size, .5f, 1},
        gun == 6 ? 224 : 223, 3);
  }
}
void fieldGun(int model, V origin, V forward, V up, float cycle = 0,
              float reload = 0, bool held = false) {
  float recovery = held ? clamp(cool / guns[model].cycle, 0.f, 1.f) : 0.f;
  float turn = 1 - recovery;
  float rotor = turn * turn * (3 - 2 * turn);
  V right = up.cross(forward).unit();
  auto pt = [&](float z, float y = 0, float x = 0) {
    return origin + forward * z + up * y + right * x;
  };
  auto tube = [&](float z, float end, float radius, int mat, float y = 0,
                  float x = 0, float gain = 1.25f) {
    pipe(pt(z, y, x), pt(end, y, x), radius, mat, gain);
  };
  auto block = [&](float z, float end, float y, float h, float width, int t,
                   float x = 0) {
    V a = pt(z, y, x - width * .5f), r = right * width, u = up * h,
      d = forward * (end - z);
    quad(a, r, u, t, 1.3);
    quad(a + d, r, u, t, 1.1);
    quad(a, d, u, t, 1.18);
    quad(a + r, d, u, t, 1.45);
    quad(a + u, r, d, t, 1.65);
    quad(a, r, d, t, .77);
  };
  pipe(pt(0), pt(-.035, -.15), .04, 33);
  block(-.065, .195, -.033, .087, .085, 42);
  // Receiver pins, guard and safety lever use the same local frame on
  // the ground, in the shooter's hand and in the inventory render.
  for(float z:{-.029f,.062f,.124f})
    pipe(pt(z,.012f,-.045f),pt(z,.012f,.045f),.007f,4,1.52f);
  block(.017,.096,-.089,.009,.024,33);
  block(.087,.097,-.084,.057,.025,33);
  pipe(pt(.052,-.033),pt(.042,-.07),.006,4);
  block(-.042,.012,.028,.013,.014,110,-.044);
  if(model<3){
    float end=model==0?.31f:model==1?.48f:.68f;
    tube(.17,end,.026,9);
    tube(end-.044f,end,.033,33);
    tube(end,end+.003f,.019,9,0,0,.38f);
    block(end-.052,end-.031,.028,.031,.009,4);
    for(int side:{-1,1})
      block(-.056,-.025,.051,.028,.009,33,side*.024f);
    if(!model){
      block(-.062,.27,.025,.033,.069,9);
      for(int i=0;i<6;i++)
        block(-.05+i*.009,-.046+i*.009,.023,.036,.073,33);
    }else{
      block(-.285,-.05,-.024,.059,.052,33);
      block(-.305,-.27,-.096,.145,.061,9);
      if(model==1){
        block(.116,.177,-.21f-.1f*reload,.19,.051,33);
        for(int i=0;i<8;i++)
          block(.18+i*.023,.196+i*.023,-.04,.082,.073,i%2?42:9);
      }else{
        tube(.15,.58,.022,33,-.049);
        for(int i=0;i<9;i++)
          tube(.21+i*.019,.225+i*.019,.045,43,-.049);
      }
    }
    if(held)muzzleBurst(pt(end),forward,up,model);
    return;
  }
  if (model == 3) { // break-action service revolver
    tube(.055, .165, .071, 43);
    for (int i = 0; i < 6; i++) {
      float a = i * pi / 3 + rotor * pi / 3;
      tube(.05, .171, .014, 9, sin(a) * .065, cos(a) * .065);
    }
    tube(.14, .421, .031, 42, .025);
    block(.151, .4, -.027, .024, .042, 33);
    block(.39, .41, .053, .024, .009, 6);
    block(-.048, -.023, .056, .022, .04, 9);
  } else {
    block(-.245, -.04, -.039, .088, .069, 33);
    block(-.26, -.236, -.082, .145, .078, 9);
    if (model == 4) { // recessed reflex sight and ribbed magazine
      block(.126, .20, -.205f - reload * .16f, .19, .06, 9);
      block(.184, .419, -.035, .088, .089, 43);
      tube(.4, .644, .022, 42);
      for (int i = 0; i < 7; i++)
        block(.195 + i * .03, .209 + i * .03, -.04, .098, .095, 33);
      for (int s : {-1, 1})
        block(-.049, -.018, .045, .061, .008, 9, s * .034f);
      block(-.05, -.018, .102, .008, .075, 42);
      block(.39, .404, .056, .016, .009, 94);
    } else if (model == 5) { // marksman rifle
      tube(.18, .85, .021, 42);
      tube(.8, .91, .034, 33);
      block(.07, .15, -.13 - reload * .1, .115, .062, 33);
      block(.18, .53, -.044, .048, .073, 43);
      block(-.043, .176, .048, .026, .044, 9);
      tube(-.11, .28, .035, 33, .106);
      for (float a : {-.115f, .185f})
        tube(a, a + .092, .051, 42, .106);
      tube(-.117, -.116, .041, 14, .106, 0, 1.8);
      pipe(pt(.04, .03, .04), pt(.04 - sin(turn * pi) * .088, .07, .105), .018,
           9);
    } else if (model == 6) { // twin capacitor rails
      tube(.05, .52, .068, 39);
      for (int s : {-1, 1}) {
        tube(.12, .667, .038, 42, .02, .075 * s);
        tube(.16, .68, .015, 224, .055, .075 * s, 2);
      }
      for (int i = 0; i < 6; i++)
        tube(.21 + .048 * i, .235 + .048 * i, .075, 224, 0, 0,
             .35f + 1.5f * turn);
      tube(.03, .22, .045, 6, -.093 - reload * .1);
    } else { // rotary flechette cluster
      tube(.05, .25, .102, 9);
      for (int i = 0; i < 5; i++) {
        float a = 2 * pi * i / 5 + rotor * 2 * pi / 5;
        tube(.22, .61, .027, 42, .063 * sin(a), .063 * cos(a));
      }
      tube(.46, .52, .098, 43);
      pipe(pt(.13, -.14 - reload * .12, -.112),
           pt(.13, -.14 - reload * .12, .112), .089, 33);
      block(.02, .14, .09, .019, .05, 6);
    }
  }
  if (held && flash > 0) {
    float len = model == 3   ? .42f
                : model == 5 ? .91f
                : model == 6 ? .68f
                             : .63f;
    muzzleBurst(pt(len), forward, up, model);
  }
}
void bakeGuns() {
  viewmodel = true;
  lens = 910;
  id = 0;
  for (int model = 3; model < 8; model++) {
    fill_n(depth, N, 0);
    fill_n(pixels, N, 0);
    V f = X.yaw(-.24f).roll(.36f), up = Y.roll(.36f);
    fieldGun(model, Z * 3 - f * (model == 5 ? .27f : .16f), f, up);
    unsigned char icon[96 * 96 * 4]{};
    for (int y = 0; y < 96; y++)
      for (int x = 0; x < 96; x++) {
        int r = 0, g = 0, b = 0, n = 0;
        for (int j = 0; j < 4; j++)
          for (int i = 0; i < 4; i++) {
            int k = (33 + y * 4 + j) * W + 208 + x * 4 + i;
            if (depth[k] > 0) {
              auto c = pixels[k];
              r += c >> 16 & 255;
              g += c >> 8 & 255;
              b += c & 255;
              n++;
            }
          }
        auto d = icon + (x + 96 * y) * 4;
        if (n) {
          d[0] = r / n;
          d[1] = g / n;
          d[2] = b / n;
          d[3] = n * 255 / 16;
        }
      }
    stbi_write_png(("assets/icons/" + to_string(63 + model) + ".png").c_str(),
                   96, 96, 4, icon, 384);
  }
  viewmodel = false;
}
