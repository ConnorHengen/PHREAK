// Offline GLB wardrobe compiler. Shares the game's 22 rigid bind joints.
#define main legacyRig
#include "rig.cpp"
#undef main
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../vendor/stb_image_write.h"
void oval(int b, int t, float x, float y, float z, float w, float h, float d) {
  auto start = pos.size();
  shape(b, t,
        {{-h, 0, 0},
         {-.67f * h, w * .78f, d * .78f},
         {0, w, d},
         {.74f * h, w * .76f, d * .76f},
         {h, 0, 0}});
  for (int j = start; j < pos.size(); j += 3) {
    pos[j] += x;
    pos[j + 1] += y;
    pos[j + 2] += z;
  }
}
void finish(string name) {
  int i = g["meshes"].size();
  int a = add(pos, 3, "VEC3");
  for (int k = 0; k < 3; k++) {
    float l = 10, h = -10;
    for (int j = k; j < pos.size(); j += 3) {
      l = min(l, pos[j]);
      h = max(h, pos[j]);
    }
    g["accessors"][a]["min"].push_back(l);
    g["accessors"][a]["max"].push_back(h);
  }
  auto &m = g["meshes"][i];
  m["name"] = name;
  m["primitives"][0]["attributes"] = {{"POSITION", a},
                                      {"TEXCOORD_0", add(uv, 2, "VEC2")},
                                      {"JOINTS_0", add(joints, 4, "VEC4")},
                                      {"WEIGHTS_0", add(weights, 4, "VEC4")}};
  m["primitives"][0]["material"] = 0;
  g["nodes"].push_back({{"name", name}, {"mesh", i}, {"skin", 0}});
  if (i == 0 || i >= 61)
    g["scenes"][0]["nodes"].push_back(22 + i);
  pos.clear();
  uv.clear();
  weights.clear();
  joints.clear();
}
int main() {
  bone("Hips", -1, 0, .93);
  bone("Spine", 0, 0, 1.04);
  bone("Spine1", 1, 0, 1.18);
  bone("Spine2", 2, 0, 1.33);
  bone("Neck", 3, 0, 1.48);
  bone("Head", 4, 0, 1.55);
  for (int s : {-1, 1}) {
    string n = s < 0 ? "Right" : "Left";
    int a = bone(n + "Shoulder", 3, s * .09, 1.4);
    bone(n + "Arm", a, s * .205, 1.405);
    bone(n + "ForeArm", a + 1, s * .50, 1.405);
    bone(n + "Hand", a + 2, s * .75, 1.405);
    int b = bone(n + "UpLeg", 0, s * .094, .93);
    bone(n + "Leg", b, s * .094, .5);
    bone(n + "Foot", b + 1, s * .094, .10);
    bone(n + "ToeBase", b + 2, s * .094, .04, .156);
  }
  g["skins"][0]["inverseBindMatrices"] = add(inv, 16, "MAT4");
  g["scenes"][0]["nodes"] = {0};
  g["scene"] = 0;
  shape(4, 12, {{-.08, .06, .06}, {.14, .054, .054}});
  shape(5, 12,
        {{-.019, 0, 0, .074},
         {.003, .067, .079, .042},
         {.061, .108, .108, .022},
         {.139, .122, .116, .012},
         {.212, .104, .099},
         {.26, 0, 0}});
  oval(5, 13, 0, .166, -.042, .145, .145, .139);
  oval(5, 12, 0, .074, .126, .018, .032, .018);
  oval(5, 3, 0, .036, .123, .032, .006, .008);
  for (int s : {-1, 1}) {
    oval(5, 12, s * .11, .079, 0, .022, .034, .018);
    oval(5, 11, s * .048, .104, .122, .026, .011, .008);
    oval(5, 8, s * .048, .104, .128, .010, .011, .005);
    oval(5, 0, s * .047, .124, .121, .031, .004, .007);
    oval(5, 13, s * .084, .142, .111, .011, .104, .012);
    oval(5, 13, s * .097, .175, .095, .033, .104, .031);
    oval(5, 13, s * .058, .232, .067, .065, .063, .056);
    shape(s < 0 ? 9 : 17, 12,
          {{-.045, 0, 0}, {0, .036, .034}, {.086, .024, .045}, {.134, 0, 0}},
          s);
  }
  finish("Mira");
  for (int i = 0; i < 12; i++) {
    int t = i;
    if (i < 2) {
      for (int s : {-1, 1}) {
        oval(5, 0, s * .064, .105, .129, .077, .044, .026);
        oval(5, 14, s * .064, .108, .14, .068, .036, .024);
        oval(5, 0, s * .117, .103, .07, .013, .014, .084);
      }
      if (i)
        shape(5, 1, {{.076, .147, .174}, {.127, .147, .176}});
    } else if (i <= 6) {
      shape(5, t,
            {{.129, .155, .175, -.01},
             {.163, .16, .178, -.01},
             {.217, .15, .168, -.012},
             {.314, .114, .11},
             {.363, 0, 0}});
      shape(5, i == 2 ? 11 : 0,
            {{.144, .162, .181, -.01}, {.17, .164, .182, -.01}});
      if (i < 5)
        oval(5, t, 0, .346, 0, .052, .052, .052);
      else
        oval(5, t, .136, .148, -.136, .038, .092, .046);
    } else if (i == 7) {
      for (int s : {-1, 1})
        oval(5, t, s * .148, .09, 0, .046, .073, .07);
      oval(5, 0, 0, .285, -.01, .154, .031, .044);
    } else if (i == 8 || i == 9) {
      shape(5, t, {{.14, .157, .18}, {.18, .158, .176}});
      if (i == 9)
        oval(5, 11, 0, .16, .183, .048, .035, .026);
    } else if (i == 10) {
      shape(5, 0,
            {{-.06, .12, .14},
             {.065, .144, .171},
             {.142, .16, .18},
             {.245, .145, .165},
             {.322, 0, 0}});
      oval(5, 14, 0, .11, .168, .116, .041, .02);
    } else
      shape(4, 7, {{-.08, .118, .124}, {.03, .117, .134}, {.106, .119, .145}});
    finish("Head_" + to_string(i));
  }
  for (int i = 0; i < 12; i++) {
    int t = (i + 1) % 12, a = i % 3 == 0 ? 0 : t;
    float w = .168f + .009f * (i % 4);
    shape(2, t,
          {{-.222f, .168, .118},
           {-.19f, .174, .125},
           {-.147f, .149, .11},
           {-.064f, w, .119},
           {.065f, w + .024f, .159, .017},
           {.163f, .213, .128},
           {.233, .158, .113},
           {.273, .072, .079}});
    shape(3, a,
          {{.059, .198, .131},
           {.128, .131, .128},
           {.174, .134, .119},
           {.178, .06, .079}});
    oval(2, 11, 0, .02, .158, .007, .206, .009);
    for (int s : {-1, 1}) {
      int b = s < 0 ? 7 : 15;
      float r = .069f + .007f * (i % 4);
      shape(b, a,
            {{-.082, 0, 0},
             {-.04, r, r},
             {.049, r + .018f, r + .018f},
             {.14, r, r},
             {.24, r, r},
             {.33, .052, .058}},
            s);
      shape(b + 1, i % 4 == 1 ? 0 : a,
            {{-.046, .048, .058},
             {.043, r, r},
             {.17, .059, .063},
             {.249, .045, .047}},
            s);
      shape(b, i % 2 ? 11 : t,
            {{.125, r + .004f, r + .004f}, {.157, r + .004f, r + .004f}}, s);
      if (i % 3 == 2)
        oval(2, 0, s * .09, -.086, .107, .055, .066, .023);
    }
    finish("Jacket_" + to_string(i));
  }
  for (int i = 0; i < 12; i++) {
    shape(0, i, {{-.109, .159, .095}, {-.035, .19, .116}, {.072, .157, .105}});
    shape(0, 0, {{.037, .179, .126}, {.081, .169, .111}});
    for (int b : {10, 18}) {
      float w = .087f + .005f * (i % 4);
      shape(b, i,
            {{-.469, .069, .075},
             {-.365, .081, .082},
             {-.139, w, .102},
             {-.012, w, .101},
             {.046, .061, .066}});
      shape(b + 1, i,
            {{-.35, .057, .065},
             {-.17, .076, .083},
             {-.028, .073, .077},
             {.046, .065, .065}});
      if (i % 3 != 1)
        oval(b, i % 3 ? 11 : 0, 0, -.407, .062, .065, .083, .04);
      if (i % 2)
        oval(b, i, b == 10 ? -.08 : .08, -.205, 0, .046, .092, .077);
    }
    finish("Trousers_" + to_string(i));
  }
  for (int i = 0; i < 12; i++) {
    for (int b : {12, 20}) {
      float h = .1f + .046f * (i % 5);
      shape(b, i,
            {{-.075, .091, .166, .06},
             {-.019, .092, .164, .061},
             {.044, .08, .108, .022},
             {h, .082, .083}});
      shape(b, 0, {{-.1, .093, .169, .062}, {-.064, .096, .17, .062}});
      shape(b, i % 2 ? 11 : 0, {{h - .025f, .086, .09}, {h, .086, .09}});
      oval(b, 11, 0, .052, .106, .052, .017, .04);
    }
    finish("Boots_" + to_string(i));
  }
  for (int i = 0; i < 12; i++) {
    int t = (i + 8) % 12;
    float h = .18f + (i % 4) * .026f, w = .139f + (i % 3) * .017f;
    oval(2, t, 0, .067, -.203, w, h, .114);
    oval(2, i % 2 ? t : 1, 0, .02, -.286, w * .79, .101, .054);
    for (int s : {-1, 1}) {
      oval(2, 0, s * .122, .085, .117, .025, .226, .045);
      oval(2, 11, s * .122, .103, .161, .024, .029, .007);
      oval(2, 0, s * .092, .056, -.304, .015, h * .74, .021);
      if (i % 3)
        oval(2, 11, s * w, .028, -.213, .037, .096, .045);
    }
    if (i % 2)
      oval(2, 7, 0, h + .071, -.21, .23, .059, .063);
    finish("Pack_" + to_string(i));
  }
  // Seamless thermal base set. Keep all 60 outer pieces addressable.
  shape(2, 15,
        {{-.225, .18, .122},
         {-.177, .163, .111},
         {-.098, .131, .097},
         {-.01, .144, .107},
         {.081, .183, .139, .012},
         {.149, .192, .12},
         {.224, .179, .104},
         {.262, .067, .073}});
  shape(2, 10, {{-.223, .182, .125}, {-.207, .178, .124}});
  for (int side : {-1, 1}) {
    int b = side < 0 ? 7 : 15;
    shape(b, 15,
          {{-.07, 0, 0},
           {-.045, .057, .06},
           {.014, .078, .077},
           {.13, .062, .064},
           {.275, .048, .048},
           {.32, .044, .046}},
          side);
    shape(b + 1, 15,
          {{-.03, .048, .05},
           {.074, .055, .056},
           {.218, .038, .037},
           {.263, .035, .037}},
          side);
    shape(b + 1, 10, {{.242, .037, .04}, {.263, .037, .04}}, side);
  }
  finish("Thermal crew");
  shape(0, 15,
        {{-.121, .155, .088},
         {-.064, .187, .122},
         {.04, .177, .114},
         {.089, .151, .107}});
  for (int b : {10, 18}) {
    shape(b, 15,
          {{-.46, .063, .064},
           {-.405, .068, .074},
           {-.26, .079, .088},
           {-.133, .099, .112},
           {-.05, .098, .103},
           {.027, .081, .084}});
    shape(b + 1, 15,
          {{-.41, .044, .049},
           {-.29, .054, .056},
           {-.153, .074, .085, -.01},
           {-.062, .063, .071},
           {.039, .064, .066}});
    shape(b, 10, {{-.406, .069, .075}, {-.397, .069, .076}});
  }
  finish("Thermal tights");
  for (int b : {12, 20})
    shape(b, 15,
          {{-.099, .058, .128, .059},
           {-.047, .062, .132, .059},
           {.01, .054, .081, .024},
           {.079, .048, .053}});
  finish("Thermal socks");
  int palette[] = {0x262438, 0x19ced0, 0x305ba6, 0xc82c44, 0x777389, 0x873acb,
                   0xfd5236, 0xffb427, 0x214d5e, 0x619277, 0x45445b, 0xd6e1ed,
                   0xefad7d, 0xf7bd54, 0x494482, 0x403a54};
  unsigned char atlas[256 * 256 * 3];
  for (int y = 0; y < 256; y++)
    for (int x = 0; x < 256; x++) {
      int t = y / 64 * 4 + x / 64;
      float u = x % 64, v = y % 64;
      float l = .86 + .09 * cos(u * .21) + .14 * sin(v * .052) +
                .06 * sin(u * 2.9 + v * .21);
      if (t < 12)
        l += .17 * cos(v * .39) - .2 * (int(v) % 16 == 8);
      if (t == 15)
        l = .73 + .31 * pow(sin(u * .049), 4) + .14 * sin(v * .19) +
            .19 * (int(u) % 32 == 3);
      if (t == 13)
        l += .16 * cos(u * 1.7) + .19 * sin(v * .15);
      if (t == 14)
        l = .68 + 1.15 * exp(-pow((v + u * .42 - 39) / 9, 2));
      for (int k = 0; k < 3; k++)
        atlas[(y * 256 + x) * 3 + k] =
            clamp(int((palette[t] >> (16 - k * 8) & 255) * l), 0, 255);
    }
  stbi_write_png("assets/alpine.png", 256, 256, 3, atlas, 768);
  g["materials"][0]["doubleSided"] = true;
  g["materials"][0]["pbrMetallicRoughness"]["baseColorTexture"]["index"] = 0;
  g["textures"][0]["source"] = 0;
  g["images"][0]["uri"] = "alpine.png";
  g["asset"]["version"] = "2.0";
  g["buffers"][0]["byteLength"] = bytes.size();
  string j = g.dump();
  while (j.size() % 4)
    j += ' ';
  ofstream f("assets/mira.glb", ios::binary);
  auto put = [&](unsigned x) { f.write((char *)&x, 4); };
  put(0x46546c67);
  put(2);
  put(28 + j.size() + bytes.size());
  put(j.size());
  put(0x4e4f534a);
  f << j;
  put(bytes.size());
  put(0x004e4942);
  f.write((char *)bytes.data(), bytes.size());
}
