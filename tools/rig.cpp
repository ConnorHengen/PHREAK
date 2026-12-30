#include "json.hpp"
#include <cmath>
#include <fstream>
using namespace std;
using J = nlohmann::json;
J g;
vector<unsigned char> bytes, joints;
vector<float> pos, uv, weights, inv;
struct P {
  float x, y, z;
};
vector<P> piv;
int bone(string name, int parent, float x, float y, float z = 0) {
  int i = piv.size();
  P p{};
  if (parent >= 0) {
    p = piv[parent];
    g["nodes"][parent]["children"].push_back(i);
  }
  piv.push_back({x, y, z});
  g["nodes"].push_back({{"name", "mixamorig:" + name},
                        {"translation", {x - p.x, y - p.y, z - p.z}}});
  g["skins"][0]["joints"].push_back(i);
  inv.insert(inv.end(), {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, -x, -y, -z, 1});
  return i;
}
struct Ring {
  float h, r, d, z = 0;
};
int sides=16;
void shape(int b, int t, vector<Ring> a, int side = 0) {
  auto v = [&](int i, int k) {
    auto [h, r, d, z] = a[i];
    auto [x, y, w] = piv[b];
    float l = k * 6.283185f / sides, u = r * cos(l);
    pos.insert(pos.end(), {x + (side ? h * side : u), y + (side ? u : h),
                           w + z + d * sin(l)});
    uv.insert(uv.end(), {(t % 4 + .04f + .92f * k / sides) / 4,
                         (t / 4 + .96f - .92f * i / (a.size() - 1)) / 4});
    joints.insert(joints.end(), {(unsigned char)b, 0, 0, 0});
    weights.insert(weights.end(), {1, 0, 0, 0});
  };
  for (int i = 1; i < a.size(); i++)
    for (int k = 0; k < sides; k++) {
      v(i - 1, k);
      v(i, k);
      v(i, k + 1);
      v(i - 1, k);
      v(i, k + 1);
      v(i - 1, k + 1);
    }
}
// Chamfered hard-shell accessories in bind-joint space.
void panel(int b,int t,float x,float y,float z,float w,float h,float d){
  auto start=pos.size();
  int save=sides;sides=8;
  shape(b,t,{{-h,0,0},{-h,w*.8f,d*.8f},{-h*.78f,w,d},{h*.78f,w,d},{h,w*.8f,d*.8f},{h,0,0}});
  sides=save;
  for(size_t j=start;j<pos.size();j+=3){
    auto roundEdge=[](float a){return copysignf(powf(abs(a),.36f),a);};
    pos[j]=piv[b].x+x+w*roundEdge((pos[j]-piv[b].x)/w);
    pos[j+1]+=y;
    pos[j+2]=piv[b].z+z+d*roundEdge((pos[j+2]-piv[b].z)/d);
  }
}
// Variable-section loft along an offset centre line in joint space.
struct Section {float x,y,z,w,d;};
void sweep(int b,int t,const vector<Section>& path){
  vector<Ring> rings;
  for(auto p:path) rings.push_back({p.y,p.w,p.d,p.z});
  auto start=pos.size();
  int old=sides;
  sides=10;
  shape(b,t,rings);
  int row[]={0,1,1,0,1,0};
  for(int i=0;i+1<int(path.size());++i)
    for(int k=0;k<sides*6;++k)
      pos[start+3*(i*sides*6+k)]+=path[i+row[k%6]].x;
  sides=old;
}
template <class T> int add(vector<T> &a, int n, string type) {
  int i = g["accessors"].size(), len = a.size() * sizeof(T);
  g["bufferViews"].push_back(
      {{"buffer", 0}, {"byteOffset", bytes.size()}, {"byteLength", len}});
  bytes.insert(bytes.end(), (unsigned char *)a.data(),
               (unsigned char *)a.data() + len);
  g["accessors"].push_back({{"bufferView", i},
                            {"componentType", sizeof(T) == 1 ? 5121 : 5126},
                            {"count", a.size() / n},
                            {"type", type}});
  return i;
}
int main(int argc, char **) {
  bool hands = argc > 1;
  if(hands)sides=10;
  if (!hands) {
    bone("Hips", -1, 0, .93);
    bone("Spine", 0, 0, 1.04);
    bone("Spine1", 1, 0, 1.18);
    bone("Spine2", 2, 0, 1.33);
    bone("Neck", 3, 0, 1.48);
    bone("Head", 4, 0, 1.55);
    shape(0, 8, {{-.1, 0, 0}, {-.06, .17, .105}, {.11, .16, .12}});
    shape(1, 9, {{-.06, .18, .13}, {.015, .18, .13}, {.02, .14, .11}});
    shape(2, 11,
          {{-.16, .15, .11},
           {.04, .18, .13},
           {.2, .22, .14},
           {.27, .17, .10},
           {.31, .055, .06}});
    panel(2,1,0,.076,-.153,.153,.166,.047);
    panel(2,10,0,.08,-.201,.096,.108,.025);
    shape(3,7,{{.071,.18,.145},{.108,.162,.148},{.168,.148,.136},{.176,.09,.112}});
    shape(5,1,{{.112,.145,.157},{.14,.145,.159},{.19,.128,.14},{.236,.088,.093},{.25,0,0}});
    panel(5,4,0,.082,.117,.106,.035,.03);
    for(int side:{-1,1}){
      panel(5,1,side*.118,.063,0,.036,.065,.058);
      panel(5,5,side*.058,.009,.113,.031,.04,.044);
      panel(3,1,side*.196,.072,0,.088,.065,.132);
      panel(3,6,side*.196,.067,.122,.054,.042,.014);
      panel(2,3,side*.106,-.084,.13,.065,.064,.044);
      panel(2,7,side*.126,.117,.116,.027,.147,.034);
      panel(2,10,side*.126,.101,.151,.03,.023,.008);
    }
    // Twin rebreather bottles, regulator harness and helmet receivers.
    for(int s:{-1,1}){
      float x=.074f*s;
      sweep(2,7,{{x,-.121,-.166,.012,.012},{x,-.108,-.166,.061,.059},
                 {x,.174,-.166,.061,.059},{x,.196,-.166,.045,.046},
                 {x,.21,-.166,.018,.018},{x,.239,-.166,.018,.018}});
      for(float y:{-.064f,.119f}) panel(2,1,x,y,-.166,.065,.014,.064);
      sweep(2,9,{{x,.23,-.166,.014,.014},{s*.124f,.273,-.119,.016,.016},
                 {s*.137f,.305,-.013,.016,.016},{s*.136f,.278,.095,.016,.016},
                 {s*.1f,.228,.139,.016,.016},{s*.064f,.146,.158,.015,.015}});
      panel(5,10,s*.146,.065,.008,.009,.034,.031);
    }
    panel(2,1,0,.019,-.226,.034,.162,.013);
    shape(4, 8, {{-.06, .085, .08}, {.13, .08, .08}});
    shape(5, 9,
          {{-.03, 0, 0}, {0, .082, .105}, {.13, .105, .105}, {.22, .07, .075}});
    shape(5, 12, {{.066, .101, .112}, {.114, .108, .12}});
    shape(5, 8,
          {{.105, .12, .134},
           {.13, .122, .132},
           {.20, .091, .105},
           {.225, .05, .06},
           {.23, 0, 0}});
    shape(5, 14,
          {{-.01, 0, 0, .105},
           {0, .052, .046, .11},
           {.057, .053, .045, .11},
           {.07, 0, 0, .11}});
    for (int s : {-1, 1}) {
      string n = s < 0 ? "Right" : "Left";
      int a = bone(n + "Shoulder", 3, s * .09, 1.40);
      bone(n + "Arm", a, s * .205, 1.405);
      bone(n + "ForeArm", a + 1, s * .50, 1.405);
      bone(n + "Hand", a + 2, s * .75, 1.405);
      shape(a + 1, 8,
            {{-.067, 0, 0},
             {-.04, .083, .09},
             {.055, .088, .092},
             {.18, .064, .069},
             {.26, .074, .069},
             {.318, .044, .05},
             {.33, 0, 0}},
            s);
      shape(a + 2, 11,
            {{-.04, 0, 0},
             {0, .066, .061},
             {.084, .069, .06},
             {.245, .045, .046}},
            s);
      shape(a + 3, 9,
            {{-.04, .049, .046},
             {.08, .055, .048},
             {.145, .034, .036},
             {.16, 0, 0}},
            s);
      int b = bone(n + "UpLeg", 0, s * .094, .93);
      bone(n + "Leg", b, s * .094, .5);
      bone(n + "Foot", b + 1, s * .094, .10);
      bone(n + "ToeBase", b + 2, s * .094, .04, .156);
      panel(b,3,s*.087,-.195,0,.039,.094,.081);
      panel(b+1,1,0,-.042,.077,.073,.08,.029);
      panel(b+2,7,0,-.087,.05,.077,.018,.15);
      panel(a+2,1,0,0,.052,.059,.048,.036);
      shape(b, 8,
            {{-.478, 0, 0},
             {-.438, .072, .082},
             {-.29, .088, .091},
             {-.24, .099, .11},
             {-.08, .093, .102},
             {.05, .079, .088},
             {.08, 0, 0}});
      shape(b + 1, 8,
            {{-.32, .063, .07},
             {-.17, .082, .091},
             {-.066, .077, .08},
             {.02, .078, .084},
             {.055, 0, 0}});
      shape(b + 1, 9,
            {{-.43, .055, .063}, {-.24, .071, .076}, {-.22, .079, .079}});
      shape(b + 2, 9,
            {{-.10, 0, 0, .049},
             {-.099, .072, .143, .049},
             {-.034, .07, .14, .049},
             {.034, .059, .074},
             {.075, .06, .066}});
    }
  } else {
    bone("ForeArm", -1, 0, -.18);
    bone("Hand", 0, 0, 0);
    shape(0, 7, {{0, .052, .05}, {.14, .041, .036}, {.18, .04, .033}});
    shape(1, 11,
          {{-.035, .042, .034},
           {0, .04, .03},
           {.05, .049, .025},
           {.093, .045, .021},
           {.104, 0, 0}});
    const char *names[] = {"Index", "Middle", "Ring", "Pinky", "Thumb"};
    for (int i = 0; i < 5; i++) {
      float x = i == 4 ? -.042f : (i - 1.5f) * .023f,
            y = i == 4 ? .034f : .087f;
      int parent = 1;
      for (int j = 0; j < 3; j++) {
        float h = (i == 3   ? .79f
                   : i == 4 ? .87f
                   : i == 1 ? 1.06f
                            : 1.f) *
                  (j == 0 ? .04f : .026f);
        int b = bone(string("Hand") + names[i] + to_string(j + 1), parent, x, y,
                     .003f);
        shape(b, 11,
              {{-.006f, 0, 0},
               {0, .012f, .013f},
               {h * .78f, .011f, .012f},
               {h, .009f, .009f},
               {h + .004f, 0, 0}});
        parent = b;
        y += h;
      }
    }
  }
  if(!hands){
    // Store the actual patrol swatch in the GLB for DCC preview.
    for(size_t i=0;i<uv.size();i+=2){
      int t=int(uv[i]*4)+4*int(uv[i+1]*4);
      int m=t==12?4:t==14?5:t==9?2:t==11?3:t;
      uv[i]=(m%4+fmodf(uv[i]*4,1))/4;
      uv[i+1]=(m/4+fmodf(uv[i+1]*4,1))/4;
    }
  }
  add(pos, 3, "VEC3");
  for (int i = 0; i < 3; i++) {
    float low = 10, high = -10;
    for (int j = i; j < pos.size(); j += 3) {
      low = min(low, pos[j]);
      high = max(high, pos[j]);
    }
    g["accessors"][0]["min"].push_back(low);
    g["accessors"][0]["max"].push_back(high);
  }
  add(uv, 2, "VEC2");
  add(joints, 4, "VEC4");
  add(weights, 4, "VEC4");
  add(inv, 16, "MAT4");
  g["skins"][0]["inverseBindMatrices"] = 4;
  g["scenes"][0]["nodes"] = {0, piv.size()};
  g["scene"] = 0;
  g["nodes"].push_back({{"mesh", 0}, {"skin", 0}});
  auto &m = g["meshes"][0]["primitives"][0];
  m["attributes"] = {
      {"POSITION", 0}, {"TEXCOORD_0", 1}, {"JOINTS_0", 2}, {"WEIGHTS_0", 3}};
  m["material"] = 0;
  g["materials"][0]["doubleSided"] = true;
  g["materials"][0]["pbrMetallicRoughness"]["baseColorTexture"]["index"] = 0;
  g["textures"][0]["source"] = 0;
  g["images"][0]["uri"] = hands ? "arctic.png" : "patrol.png";
  g["asset"]["version"] = "2.0";
  g["buffers"][0]["byteLength"] = bytes.size();
  string j = g.dump();
  while (j.size() % 4)
    j += ' ';
  ofstream f(hands ? "assets/glove.glb" : "assets/warden.glb", ios::binary);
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
