#define SDL_MAIN_HANDLED
#include "controls.hpp"
#include "dynamics.hpp"
#include <SDL.h>
bool crouch = false;
float zoom = 0, lens = 415;
unsigned char *title;
uint32_t dock[65536];
uint32_t equipment[65536];

#define STBI_ONLY_PNG
#include "vendor/stb_image.h"

#include "vendor/stb_easy_font.h"
#include "vendor/stb_image_write.h"

#include "vendor/cgltf.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <set>
#include <future>
#include <chrono>
#include <string>
#include <vector>
using namespace std;
using U = uint32_t;
constexpr int W = 800, H = 450, N = W * H, mid = N / 2 + W / 2;
constexpr float pi = 3.14159265f;
struct V {
  float x = 0, y = 0, z = 0;
  V operator+(V a) const { return {x + a.x, y + a.y, z + a.z}; }
  V operator-(V a) const { return {x - a.x, y - a.y, z - a.z}; }
  V operator*(float s) const { return {x * s, y * s, z * s}; }
  float dot(V b) const { return x * b.x + y * b.y + z * b.z; }
  float len() const { return sqrt(dot(*this)); }
  V unit() const { return *this * (1 / max(.00001f, len())); }
  V cross(V b) const {
    return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x};
  }
  V yaw(float a) const {
    return {x * cos(a) + z * sin(a), y, z * cos(a) - x * sin(a)};
  }
  V pitch(float a) const {
    return {x, y * cos(a) + z * sin(a), z * cos(a) - y * sin(a)};
  }
  V roll(float a) const {
    return {x * cos(a) - y * sin(a), y * cos(a) + x * sin(a), z};
  }
};
V X{1}, Y{0, 1}, Z{0, 0, 1}, cam;
float cool, yaw, pitch, clockTime, bob, kick, hurt, reloadTime, flash, stridePose;
unsigned char *glyphs;
U shellMaps[3][512*512];
U textiles[512*512], complexions[384*128];
U fabric[512*512], portraitTiles[384*256];
U utility[256 * 256];
U nightline[512 * 288];
U deck[256 * 64], cashAtlas[128 * 192];
float slideLeft = 0, slideRest = 0, newsTime = 0, hitBearing = 0;
V slideAxis{};
bool slideRequest = false;
void resetManeuver() {
  if (slideLeft > 0)
    crouch = false;
  slideRequest = false;
  slideLeft = slideRest = newsTime = 0;
}
U retail[4][512 * 512];
U cityAtlas[512 * 512];
U fractureMap[256 * 256];
U finishes[65536];
U tubing[128 * 128];
U pixels[N], atlas[65536];
float depth[N];
int ids[N], mats[N];
V normals[N];
U rgb(int r, int g, int b) {
  return 0xff000000 | (clamp(r, 0, 255) << 16) | (clamp(g, 0, 255) << 8) |
         clamp(b, 0, 255);
}
U composite(U back, U front, float a) {
  auto channel = [=](int shift) {
    return U(((back >> shift) & 255) * (1 - a) + ((front >> shift) & 255) * a)
           << shift;
  };
  return 0xff000000u | channel(16) | channel(8) | channel(0);
}
U shade(U c, float l, float f = 0) {
  return rgb((c >> 16 & 255) * l + 142 * f, (c >> 8 & 255) * l + 163 * f,
             (c & 255) * l + 168 * f);
}
// Oversized glass-only patch. Sampling about the hit clips fracture lines
// at the edges of the original display without moving the physical bezel.
void makeFractureMap() {
  unsigned seed = 721;
  auto rand01 = [&]() {
    seed = seed * 1664525u + 1013904223u;
    return float(seed >> 16) / 65536.f;
  };
  for (int y = 0; y < 256; y++)
    for (int x = 0; x < 256; x++) {
      int base = 10 + int(rand01() * 9) + y / 30;
      fractureMap[y * 256 + x] = rgb(base, base + 4, base + 7);
    }
  auto line = [](float x, float y, float u, float v, U tint) {
    int steps = int(hypot(u - x, v - y) * 2) + 1;
    for (int i = 0; i <= steps; i++) {
      int a = int(x + (u - x) * i / steps), b = int(y + (v - y) * i / steps);
      if (a > 0 && a < 256 && b >= 0 && b < 256) {
        fractureMap[b * 256 + a - 1] = 0xff07090b;
        fractureMap[b * 256 + a] = tint;
      }
    }
  };
  for (int i = 0; i < 15; i++) {
    float angle = (i + rand01() * .7f) * 2 * pi / 15, x = 128, y = 128;
    int segments = 3 + int(rand01() * 12);
    for (int j = 0; j < segments; j++) {
      float a = angle + (rand01() - .5f) * .69f, len = 5 + rand01() * 12;
      float u = x + cos(a) * len, v = y + sin(a) * len;
      line(x, y, u, v, j < 2 ? 0xffcbd4da : 0xff637079);
      if (rand01() < .35f)
        line(u, v, u + cos(a + 1) * len * .8f, v + sin(a + 1) * len * .8f,
             0xff495157);
      x = u;
      y = v;
    }
  }
  for (int y = -9; y <= 9; y++)
    for (int x = -9; x <= 9; x++) {
      float radius = hypot(float(x), float(y)) + 2 * rand01();
      if (radius < 8)
        fractureMap[(128 + y) * 256 + 128 + x] =
            radius < 6 ? 0xff040506 : 0xff858c91;
    }
}
#include "game/state.hpp"
#include "polar.hpp"
int tankCount() {
  return g.level == 2 ? 1 : g.level == nursery ? cylinders : 0;
}
int organismCount() { return g.level == nursery ? specimens : tankCount(); }
V tankAt(int i) { return g.level == 2 ? V{2, 0, 20} : vats[i]; }
#include "flank.hpp"

#include "evidence.hpp"
U trimSheet[512*512];
unsigned char fieldMaps[3][512*512*3];
unsigned char surfaceMaps[512 * 512 * 3];
#include "engine/renderer/clinic.hpp"
#include "engine/renderer/raster.hpp"
struct Vertex {
  V p;
  float u, v;
  int joint;
  int other = 0;
  float blend = 0;
  V normal{};
  int third=0, fourth=0;
  float w3=0, w4=0;
  V posedNormal(const Basis *rig) const {
    auto rotate = [&](int j) {
      return rig[j].x*normal.x + rig[j].y*normal.y + rig[j].z*normal.z;
    };
    V n=rotate(joint);
    if (!blend) return n;
    V sum=n+(rotate(other)-n)*blend;
    if (w3) sum=sum+(rotate(third)-n)*w3;
    if (w4) sum=sum+(rotate(fourth)-n)*w4;
    return sum.unit();
  }
  V pose(const Basis *rig) const {
    V a = rig[joint].point(p);
    if (!blend) return a;
    V sum=a+(rig[other].point(p)-a)*blend;
    if (w3) sum=sum+(rig[third].point(p)-a)*w3;
    if (w4) sum=sum+(rig[fourth].point(p)-a)*w4;
    return sum;
  }
};
bool skinWeights(Vertex &v, const cgltf_accessor *weights, size_t k, float *j) {
  float w[4];
  if (!weights || !cgltf_accessor_read_float(weights,k,w,4) ||
      !(abs(w[0]+w[1]+w[2]+w[3]-1)<.001f)) return false;
  for (int i=0;i<4;++i) {
    if (!(j[i]>=0 && j[i]<22 && j[i]==int(j[i]) && w[i]>=0)) return false;
    for(int k=i;k>0 && w[k]>w[k-1];--k){
      swap(w[k],w[k-1]); swap(j[k],j[k-1]);
    }
  }
  v.third=int(j[2]); v.fourth=int(j[3]); v.w3=w[2]; v.w4=w[3];
  v.joint=int(j[0]);
  v.other=int(j[1]);
  v.blend=w[1];
  return true;
}
vector<Vertex> mesh;
V pivot[22];

bool immersed(V);
#include "engine/animation/alpine.hpp"
#include "engine/animation/gloves.hpp"
bool load() {
  int w, h, n;
  int layer=0;
  for(auto path:{"assets/divide/field.png","assets/divide/field-normal.png","assets/divide/field-orm.png"}){
    auto map=stbi_load(path,&w,&h,&n,3);
    if(!map || w!=512 || h!=512){stbi_image_free(map);return false;}
    memcpy(fieldMaps[layer++],map,sizeof(fieldMaps[0]));
    stbi_image_free(map);
  }
  auto trim = stbi_load("assets/trim.png", &w, &h, &n, 3);
  if (!trim || w != 512 || h != 512) {
    stbi_image_free(trim);
    return false;
  }
  for (int k = 0; k < 512 * 512; k++)
    trimSheet[k] = rgb(trim[k * 3], trim[k * 3 + 1], trim[k * 3 + 2]);
  stbi_image_free(trim);
  auto mapData = stbi_load("assets/surfaces.png", &w, &h, &n, 3);
  if (!mapData || w != 512 || h != 512) {
    stbi_image_free(mapData);
    return false;
  }
  memcpy(surfaceMaps, mapData, sizeof(surfaceMaps));
  stbi_image_free(mapData);
  auto art = stbi_load("assets/deck.png", &w, &h, &n, 4);
  if (!art || w != 256 || h != 64) {
    stbi_image_free(art);
    return false;
  }
  for (int i = 0; i < w * h; i++)
    deck[i] =
        art[i * 4 + 3] ? rgb(art[i * 4], art[i * 4 + 1], art[i * 4 + 2]) : 0;
  stbi_image_free(art);
  auto panelArt = stbi_load("assets/utility.png", &w, &h, &n, 3);
  if (!panelArt || w != 256 || h != 256) {
    stbi_image_free(panelArt);
    return false;
  }
  for (int i = 0; i < w * h; ++i)
    utility[i] = rgb(panelArt[i * 3], panelArt[i * 3 + 1], panelArt[i * 3 + 2]);
  stbi_image_free(panelArt);
  auto movie = stbi_load("assets/nightline.png", &w, &h, &n, 3);
  if (!movie || w != 512 || h != 288) {
    stbi_image_free(movie);
    return false;
  }
  for (int i = 0; i < w * h; i++)
    nightline[i] = rgb(movie[i * 3], movie[i * 3 + 1], movie[i * 3 + 2]);
  stbi_image_free(movie);
  auto cash = stbi_load("assets/credits.png", &w, &h, &n, 3);
  if (!cash || w != 128 || h != 192) {
    stbi_image_free(cash);
    return false;
  }
  for (int i = 0; i < w * h; i++)
    cashAtlas[i] = rgb(cash[i * 3], cash[i * 3 + 1], cash[i * 3 + 2]);
  stbi_image_free(cash);
  if (!alpine::load() || !readGlove())
    return false;
  treadMap = stbi_load("assets/tread.png", &w, &h, &n, 4);
  if (!treadMap || w != 128 || h != 128)
    return false;
  const char *sheets[] = {"assets/mall.png", "assets/reels.png",
                          "assets/court.png", "assets/people.png"};
  for (int i = 0; i < 4; ++i) {
    auto sheet = stbi_load(sheets[i], &w, &h, &n, 3);
    if (!sheet || w < 512 || h < 512) {
      stbi_image_free(sheet);
      return false;
    }
    for (int y = 0; y < 512; y++)
      for (int x = 0; x < 512; x++) {
        int sums[3]{}, count = 0;
        for (int a = y * h / 512; a < (y + 1) * h / 512; ++a)
          for (int b = x * w / 512; b < (x + 1) * w / 512; ++b) {
            for (int k = 0; k < 3; k++)
              sums[k] += sheet[(a * w + b) * 3 + k];
            ++count;
          }
        retail[i][512 * y + x] =
            rgb(sums[0] / count, sums[1] / count, sums[2] / count);
      }
    stbi_image_free(sheet);
  }
  makeFractureMap();
  auto ad = stbi_load("assets/plaza.png", &w, &h, &n, 3);
  if (!ad || w < 512 || h < 512) {
    stbi_image_free(ad);
    return false;
  }
  // Box-filter the source into a fixed 16 x 128-square runtime atlas.
  for (int y = 0; y < 512; ++y)
    for (int x = 0; x < 512; ++x) {
      unsigned sum[3]{}, count = 0;
      for (int j = y * h / 512; j < (y + 1) * h / 512; ++j)
        for (int i = x * w / 512; i < (x + 1) * w / 512; ++i) {
          for (int k = 0; k < 3; ++k)
            sum[k] += ad[(j * w + i) * 3 + k];
          ++count;
        }
      cityAtlas[y * 512 + x] =
          rgb(sum[0] / count, sum[1] / count, sum[2] / count);
    }
  stbi_image_free(ad);
  auto paint = stbi_load("assets/finishes.png", &w, &h, &n, 3);
  if (!paint || w != 256 || h != 256)
    return false;
  for (int i = 0; i < 65536; i++)
    finishes[i] = rgb(paint[i * 3], paint[i * 3 + 1], paint[i * 3 + 2]);
  stbi_image_free(paint);
  auto metal = stbi_load("assets/pipe.png", &w, &h, &n, 3);
  if (!metal || w != 128 || h != 128)
    return false;
  for (int i = 0; i < 128 * 128; i++)
    tubing[i] = rgb(metal[i * 3], metal[i * 3 + 1], metal[i * 3 + 2]);
  stbi_image_free(metal);
  auto props = stbi_load("assets/evidence.png", &w, &h, &n, 3);
  if (!props || w != 256 || h != 256)
    return false;
  for (int i = 0; i < 65536; i++)
    evidenceAtlas[i] = rgb(props[3 * i], props[3 * i + 1], props[3 * i + 2]);
  stbi_image_free(props);
  auto extra = stbi_load("assets/crew.png", &w, &h, &n, 3);
  if (!extra || w != 256 || h != 256)
    return false;
  for (int i = 0; i < 65536; i++)
    detail[i] = rgb(extra[3 * i], extra[3 * i + 1], extra[3 * i + 2]);
  stbi_image_free(extra);
  auto ice = stbi_load("assets/arctic.png", &w, &h, &n, 3);
  if (!ice || w != 256 || h != 256)
    return false;
  for (int i = 0; i < 65536; i++)
    arctic[i] = rgb(ice[i * 3], ice[i * 3 + 1], ice[i * 3 + 2]);
  stbi_image_free(ice);
  auto firn=stbi_load("assets/divide/firn.png",&w,&h,&n,3);
  if(!firn || w!=128 || h!=128){
    stbi_image_free(firn);
    return false;
  }
  for(int i=0;i<128*128;i++)
    firnTile[i]=rgb(firn[i*3],firn[i*3+1],firn[i*3+2]);
  stbi_image_free(firn);
  auto suit = stbi_load("assets/patrol.png", &w, &h, &n, 3);
  if (!suit || w != 512 || h != 512)
    return false;
  for (int i = 0; i < 512*512; i++)
    patrol[i] = rgb(suit[i * 3], suit[i * 3 + 1], suit[i * 3 + 2]);
  stbi_image_free(suit);
  auto yardData = stbi_load("assets/dock.png", &w, &h, &n, 3);
  if (!yardData || w != 256 || h != 256)
    return false;
  for (int i = 0; i < 65536; i++)
    dock[i] = rgb(yardData[i * 3], yardData[i * 3 + 1], yardData[i * 3 + 2]);
  stbi_image_free(yardData);
  title = stbi_load("assets/title.png", &w, &h, &n, 1);
  if (!title || w != 256 || h != 64)
    return false;
  auto tex = stbi_load("assets/equipment.png", &w, &h, &n, 3);
  if (!tex || w != 256 || h != 256)
    return false;
  for (int i = 0; i < 65536; i++)
    equipment[i] = rgb(tex[3 * i], tex[3 * i + 1], tex[3 * i + 2]);
  stbi_image_free(tex);
  glyphs = stbi_load("assets/console.png", &w, &h, &n, 1);
  if (!glyphs || w != 192 || h != 96)
    return false;
  auto data = stbi_load("assets/exchange.png", &w, &h, &n, 4);
  if (!data || w != 256 || h != 256)
    return false;
  for (int i = 0; i < 65536; i++)
    atlas[i] = rgb(data[i * 4], data[i * 4 + 1], data[i * 4 + 2]);
  stbi_image_free(data);
  for (int y = 1; y < 255; y++)
    for (int x = 1; x < 255; x++) {
      int r = 0, g = 0, b = 0;
      for (int i = -1; i <= 1; i++)
        for (int j = -1; j <= 1; j++) {
          U c = atlas[x + i + (y + j) * 256];
          r += c >> 16 & 255;
          g += c >> 8 & 255;
          b += c & 255;
        }
      blurred[x + y * 256] = rgb(r / 9, g / 9, b / 9);
    }
  cgltf_options opts{};
  cgltf_data *m = nullptr;
  if (cgltf_parse_file(&opts, "assets/warden.glb", &m) ||
      cgltf_load_buffers(&opts, m, "assets/warden.glb") || cgltf_validate(m) ||
      m->skins_count != 1 || m->skins->joints_count != 22)
    return false;
  for (int i = 0; i < 22; i++) {
    float a[16];
    cgltf_node_transform_world(m->skins->joints[i], a);
    pivot[i] = {a[12], a[13], a[14]};
  }
  auto &pr = m->meshes->primitives[0];
  auto attr = [&](cgltf_attribute_type t) {
    return cgltf_find_accessor(&pr, t, 0);
  };
  auto p = attr(cgltf_attribute_type_position),
       uv = attr(cgltf_attribute_type_texcoord),
       j = attr(cgltf_attribute_type_joints), weights = attr(cgltf_attribute_type_weights);
  auto normal=attr(cgltf_attribute_type_normal);
  if (!p || !uv || !j)
    return false;
  for (size_t i = 0; i < (pr.indices ? pr.indices->count : p->count); i++) {
    auto k = pr.indices ? cgltf_accessor_read_index(pr.indices, i) : i;
    float a[4], b[4], c[4];
    cgltf_accessor_read_float(p, k, a, 4);
    cgltf_accessor_read_float(uv, k, b, 4);
    cgltf_accessor_read_float(j, k, c, 4);
    Vertex v{{a[0],a[1],a[2]},b[0],b[1],0};
    if (!skinWeights(v,weights,k,c)) { cgltf_free(m); return false; }
    if(normal && cgltf_accessor_read_float(normal,k,a,3))
      v.normal={a[0],a[1],a[2]};
    mesh.push_back(v);
  }
  cgltf_free(m);
  return true;
}
#include "engine/animation/ragdoll.hpp"
#include "engine/animation/limbs.hpp"
#include "engine/animation/arsenal.hpp"
#include "game/voices.hpp"
#include "engine/animation/actors.hpp"
#include "game/world.hpp"
struct Hit {
  int target, t;
  V p, n;
};
Hit target, pellets[9];
V discharge[4];
int arcs = 0;
bool dischargeRequested = false;
#include "player.hpp"
#include "engine/renderer/render.hpp"
bool session = false;
#include "audio.hpp"
string savePath, notice;
float noticeTime;
bool running = true;
int screen, selection;
void announce(string s) {
  notice = s;
  noticeTime = 3;
  sound(950, .15);
}
void saveGame(bool notify = true) {
  ofstream f(savePath, ios::binary);
  f.write("PHRT", 4);
  f.write((char *)&g, sizeof g);
  f.write((char *)&visits.mask, sizeof visits.mask);
  for (int i = 0; i < 10; ++i)
    if (visits.has(i))
      f.write((char *)&visits.rooms[i], sizeof g);
  if(divide::active())powder::saveTracks(f);
  if (!f || notify) announce(f ? "CHECKPOINT STORED" : "SAVE FAILED");
}
void menu(int n) {
  pad.stop();
  targeting = {};
  screen = n;
  selection = 0;
  playing = false;
  SDL_SetRelativeMouseMode(SDL_FALSE);
  SDL_ShowCursor(SDL_DISABLE);
}
void resume() {
  playing = session = true;
  SDL_SetRelativeMouseMode(SDL_TRUE);
}
#include "engine/streaming/transfer.hpp"
void restore() {
  ifstream f(savePath, ios::binary);
  char header[4];
  State tmp;
  auto readState = [&](size_t bytes) -> bool {
    char *out = reinterpret_cast<char *>(&tmp);
    if (header[3] >= 'M' || bytes <= offsetof(State, brood))
      return bool(f.read(out, bytes));
    // The two free crawlers followed six tubes before the expansion.
    constexpr size_t split = offsetof(State, brood) + 6 * sizeof(Specimen);
    constexpr size_t skip = 2 * sizeof(Specimen);
    if (!f.read(out, split) ||
        !f.read(out + split + skip, bytes - split - skip))
      return false;
    for (int i : {4, 5})
      if (!tmp.brood.members[i].age)
        tmp.brood.members[i].p = vats[i] + Y * 1.68f;
    return true;
  };
  if (f.read(header, 4) &&
      (string(header, 4) == "PHRT" || string(header, 4) == "PHRS" || string(header, 4) == "PHRR" || string(header, 4) == "PHRQ" || string(header, 4) == "PHRP" ||
       string(header, 4) == "PHRO" || string(header, 4) == "PHRN" ||
       string(header, 4) == "PHRM" || string(header, 4) == "PHRL" ||
       string(header, 4) == "PHRK" || string(header, 4) == "PHRJ" ||
       string(header, 4) == "PHRI" || string(header, 4) == "PHRH" ||
       string(header, 4) == "PHRG" || string(header, 4) == "PHRF" ||
       string(header, 4) == "PHRE" || string(header, 4) == "PHRD" ||
       string(header, 4) == "PHRC" || string(header, 4) == "PHRB" ||
       string(header, 4) == "PHRA" || string(header, 4) == "PHR9" ||
       string(header, 4) == "PHR8" || string(header, 4) == "PHR7" ||
       string(header, 4) == "PHR6" || string(header, 4) == "PHR5" ||
       string(header, 4) == "PHR4" || string(header, 4) == "PHR3" ||
       string(header, 4) == "PHR2") &&
      readState(header[3] == 'S' ? offsetof(State, patrols) : header[3] == 'R' ? offsetof(State, teams) : header[3] == 'Q' ? offsetof(State, ascent) : header[3] == 'P'   ? offsetof(State, hallLift)
                : header[3] == 'O' ? offsetof(State, opened)
                : header[3] == '2' ? offsetof(State, open)
                : header[3] == '3' ? offsetof(State, weapon)
                : header[3] == '4' ? offsetof(State, level)
                : header[3] == '5' ? offsetof(State, bodies)
                : header[3] == '6' ? offsetof(State, fixtures)
                : header[3] == '7' ? offsetof(State, evidence)
                : header[3] == '8' ? offsetof(State, freightRoom)
                : header[3] == '9' ? offsetof(State, transit)
                : header[3] == 'A' ? offsetof(State, brood)
                : header[3] == 'N' ? offsetof(State, outfit)
                : header[3] == 'M' ? offsetof(State, units)
                : header[3] == 'L' ? offsetof(State, descending)
                : header[3] == 'K' ? offsetof(State, sales)
                : header[3] == 'J' ? offsetof(State, bridge)
                : header[3] == 'I' ? offsetof(State, finish)
                : header[3] == 'H' ? offsetof(State, ride)
                : header[3] == 'G' ? offsetof(State, glassHit)
                : header[3] == 'F' ? offsetof(State, bills)
                : header[3] == 'E' ? offsetof(State, bag)
                : header[3] == 'D' ? offsetof(State, survey)
                : header[3] == 'C' ? offsetof(State, credits)
                : header[3] == 'B' ? offsetof(State, minds)
                                   : sizeof tmp)) {
    if (header[3] == '2') {
      tmp.open = tmp.feed = 1;
      tmp.shutter = 4;
    }
    if(tmp.localTeam<0||tmp.localTeam>=4||!isfinite(tmp.journeySeconds)||tmp.journeySeconds<0)return;
    if(header[3]=='R' && (tmp.ascent.flags&(1u<<20)) && (tmp.ascent.flags&divide::defence)){
      // Pre-S saves lost the station actors when the summit spawned.
      // Leave the evacuated stations empty instead of inventing loot.
      tmp.localTeam=1;
      tmp.initializedTeams=3;
      tmp.teams[0].taken=15;
      for(auto &e:tmp.teams[0].guards){e.hp=0;e.fall=1;}
    }
    if (tmp.transit < 0 || tmp.transit > 6 || tmp.transit == 4 ||
        (tmp.transit == 2 && tmp.level == 3 && !tmp.returning))
      return;
    if (tmp.ascent.riding < -2 || tmp.ascent.riding > 2 || (tmp.ascent.remote && tmp.level != 1 && tmp.level != 3 && tmp.level != 5 && tmp.level != 6))return;
    if (tmp.ride < 0 || tmp.ride > 3 || tmp.weapon < 0 ||
        tmp.weapon >= weaponCount || tmp.snack < 0 || tmp.snack >= 3)
      return;
    if (header[3] < '4') {
      tmp.loaded[0] = tmp.ammo;
      tmp.stock[0] = tmp.reserve;
    }
    static Visits restored;
    restored.mask = 0;
    if (header[3] >= 'M') {
      if (!f.read((char *)&restored.mask, sizeof restored.mask) ||
          restored.mask >= 1024)
        return;
      size_t span = header[3] == 'S' ? offsetof(State, patrols) : header[3] == 'R' ? offsetof(State, teams) : header[3] == 'Q' ? offsetof(State, ascent) : header[3] == 'P'   ? offsetof(State, hallLift)
                    : header[3] == 'O' ? offsetof(State, opened)
                    : header[3] == 'M' ? offsetof(State, units)
                    : header[3] == 'N' ? offsetof(State, outfit)
                                       : sizeof g;
      for (auto &room : restored.rooms)
        room = State{};
      for (int i = 0; i < 10; ++i)
        if (restored.has(i) && (!f.read((char *)&restored.rooms[i], span) ||
                                restored.rooms[i].level != i))
          return;
      if (tmp.returning && tmp.transit == 2 &&
          !restored.has(previousRoom(tmp.level)))
        return;
    }
    if (tmp.level < 0 || tmp.level > 9 || tmp.step < 0 || tmp.step > 2)
      return;
    hacking = false;
    handTime = cut = 0;
    crew::reset();
    divide::axesOut=divide::anchored=false; divide::glide={};
    divide::taking = -1;
    divide::avalanche={};
    divide::depositing=-1;
    alpine::movement={};
    targeting = {};
    resetFreight();
    prepared = false;
    for (auto &p : projectiles)
      p = {};
    charge[0] = charge[1] = 0;
    detachCover();
    if (header[3] < 'L' && tmp.sold)
      tmp.sales[0] = 1;
    tmp.sold = tmp.sales[0] >= 30;
    resetManeuver();
    powder::clear();
    visits = restored;
    g = tmp;
    if(divide::active())powder::loadTracks(f);
    else for (auto &f : g.prints)
      if (f.life > 0 && (f.side == 0 || f.side == 1) && abs(f.p.x) < 10300 &&
          abs(f.p.z) < 500 && isfinite(f.angle))
        stampSnow(f.p, f.angle, f.side, false);
    if (header[3] < 'O')
      g.outfit.guns = 7;
    for (int i = 0; i < 5; i++)
      if (!g.outfit.has(i, g.outfit.worn[i]))
        g.outfit.worn[i] = -1;
    if (g.level == 2 && !g.brood.members[0].age)
      g.brood.members[0].p = tankAt(0) + Y * 1.68f;
    for (auto &d : drops)
      d = {};
    divide::taking = -1;
    divide::takeLeft = 0;
    divide::doorTurn = divide::openLocker() ? 1 : 0;
    handTime = 0;
    drawTime = jumpBuffer = 0;
    reloadTime = kick = hurt = cool = flash = 0;
    resume();
    announce("CHECKPOINT RESTORED");
  } else
    announce("NO CHECKPOINT");
}
#include "engine/media/playback.hpp"
#include "game/dispatch.hpp"
#include "game/weapons.hpp"
#include "game/interactions.hpp"
#include "game/simulation.hpp"
#include "game/ui/interface.hpp"
#include "tests/campaign.hpp"
#include "tests/render_check.hpp"
int main(int argc, char **argv) {
  SDL_SetMainReady();
  bool test = argc > 1 && string(argv[1]) == "--test";
  thirdPerson = !test;
  char *base = SDL_GetBasePath();
  if (base) {
    filesystem::current_path(base);
    SDL_free(base);
  }
  if (!load() || !score.load() || !relief::load()) {
    fprintf(stderr, "Error reading game assets\n");
    return 1;
  }
  if (!clinic::load(divide::village().y)) {
    fprintf(stderr,"Missing or invalid clinic lighting volume\n");
    return 1;
  }
  if (!divide::build()) { fprintf(stderr, "Invalid station hulls\n"); return 1; }
  if (argc > 1 && string(argv[1]) == "--bake-kits") {
    filesystem::create_directories("assets/kits");
    kits::baking = true;
    g.level = 0;
    yard();

    range3d::buildings();
    if (argc > 2 && string(argv[2]) == "valley")
      return 0;
    galleryWorld();
    annex();
    passages();
    furnishings();
    arrivalDeck();
    freightHall();
    for (int level = 1; level <= 9; level++) {
      g.level = level;
      cam = route(82);
      habitat();
      galleryWorld();
      annex();
      passages();
      lab();
      furnishings();
      if (level >= 4)
        district();
      if (level == 8)
        hollow::draw();
      if (level == 4)
        bottling();
      if (level == 5) {
        mall();
        aquaticHall();
        cam = {-20, 18, 82};
        westCinema();
      }
    }
    return 0;
  }
  if (argc > 1 && string(argv[1]) == "--icons") {
    alpine::bake();
    bakeGuns();
    return 0;
  }
  if (argc > 1 && string(argv[1]) == "--bake-lighting")
    return lighting::bake() ? 0 : 1;
  if (!ice::init()) {
    fprintf(stderr, "Missing menu art\n");
    return 1;
  }
  if (test)
    return campaignTest();
  if (argc > 1 && string(argv[1]) == "--render-check")
    return renderCheck();
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER))
    return 1;
  char *dir = SDL_GetPrefPath("NorthCoast", "PHREAK");
  if (!dir)
    return 1;
  savePath = string(dir) + "checkpoint.dat";
  SDL_free(dir);
#ifdef _WIN32
  SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "direct3d11",
                          SDL_HINT_OVERRIDE);
#elif defined(__APPLE__)
  SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "metal", SDL_HINT_OVERRIDE);
#endif
  window = SDL_CreateWindow("FUTURE EVEREST", SDL_WINDOWPOS_CENTERED,
                            SDL_WINDOWPOS_CENTERED, 1280, 720,
                            SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
  SDL_ShowCursor(SDL_DISABLE);
  auto renderer = SDL_CreateRenderer(
      window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  if (!renderer) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Renderer", SDL_GetError(),
                             window);
    return 1;
  }
  SDL_RenderSetLogicalSize(renderer, W, H);
  SDL_RendererInfo info{};
  SDL_GetRendererInfo(renderer, &info);
#ifdef _WIN32
  if (string(info.name) != "direct3d11")
    return 2;
#elif defined(__APPLE__)
  if (string(info.name) != "metal")
    return 2;
#endif
  auto tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                               SDL_TEXTUREACCESS_STREAMING, W, H);
  if (!tex)
    return 3;
  video::init(renderer, window, savePath + ".video");
  if (argc > 1 && string(argv[1]) == "--profile-expedition") {
    if (!video::device) {
      fprintf(stderr, "Native Metal or DirectX 11 device required.\n");
      return 7;
    }
    divide::start();
    playing = session = thirdPerson = true;
    const char *areas[] = {"base", "lodge", "glacier", "summit"};
    bool pass = true;
    for (int zone = 0; zone < 4; zone++) {
      V starts[] = {divide::village() - Z * 23,
                    divide::village() + V{23, 4, 28}, divide::site(0) - Z * 14,
                    divide::crown() - Z * 17};
      vector<double> samples;
      g.p = starts[zone];
      g.p.y = ground(g.p);
      for (int i = -60; i < 300; ++i) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev))
          if (ev.type == SDL_QUIT)
            return 1;
        auto start = SDL_GetPerformanceCounter();
        clockTime += 1.f / 30;
        g.angle = .82f * sin(i * .021f);
        g.look = .06f * sin(i * .053f);
        alpine::tick(1.f / 30);
        gpu::capture = gpu::nativeLighting = true;
        scene();
        overlay();
        video::present(window, tex, 1.f / 30, start);
        if (!video::device || !gpu::frame.skinned)
          return 7;
        if (i >= 0)
          samples.push_back(1000. * (SDL_GetPerformanceCounter() - start) /
                            SDL_GetPerformanceFrequency());
      }
      sort(samples.begin(), samples.end());
      int missed = int(samples.end() -
                       upper_bound(samples.begin(), samples.end(), 1000. / 30));
      fprintf(stderr,
              "%s %s frame ms p50 %.2f p95 %.2f p99 %.2f max %.2f over budget "
              "%d/300\n",
              video::backend(), areas[zone], samples[149], samples[284],
              samples[296], samples.back(), missed);
      pass = pass && missed == 0;
    }
    video::device.reset();
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return pass ? 0 : 8;
  }
  bool checkGPU = argc > 1 && string(argv[1]) == "--gpu-smoke";
  if (checkGPU) {
    playing = session = true;
    gpu::diagnostics = true;
  }
  SDL_AudioSpec spec{};
  spec.freq = 44100;
  spec.channels = 2;
  spec.callback = audioCallback;
  spec.format = AUDIO_S16SYS;
  spec.samples = 512;
  if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
    device = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
    if (device)
      SDL_PauseAudioDevice(device, 0);
  }
  pad.connect();
  auto last = SDL_GetPerformanceCounter();
  while (running) {
    auto now = SDL_GetPerformanceCounter();
    float elapsed = float(now - last) / SDL_GetPerformanceFrequency();
    float dt = min(.08f, elapsed);
    last = now;
    if (playing || screen != 5)
      clockTime += dt;
    noticeTime -= dt;
    SDL_Event ev;
    bool shoot = false;
    while (SDL_PollEvent(&ev)) {
      if (ev.type == SDL_CONTROLLERDEVICEADDED)
        pad.connect();
      if (ev.type == SDL_CONTROLLERDEVICEREMOVED &&
          pad.owns(ev.cdevice.which)) {
        if (playing)
          menu(0);
        pad.close();
        pad.connect();
      }
      if (ev.type == SDL_CONTROLLERAXISMOTION && abs(ev.caxis.value) > 9000)
        pad.active = true;
      if (ev.type == SDL_MOUSEBUTTONDOWN || ev.type == SDL_KEYDOWN ||
          (ev.type == SDL_MOUSEMOTION && (ev.motion.xrel || ev.motion.yrel)))
        pad.active = false;
      if (ev.type == SDL_QUIT)
        running = false;
      if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_FOCUS_GAINED)
        SDL_ShowCursor(SDL_DISABLE);
      if (ev.type == SDL_WINDOWEVENT &&
          ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST && playing)
        menu(0);
      if (!playing && (screen == 5 || screen == 9) &&
          (ev.type == SDL_MOUSEMOTION || ev.type == SDL_MOUSEBUTTONDOWN))
        continue;
      if (ev.type == SDL_MOUSEMOTION && (hacking || cut > 0) && playing)
        continue;
      if (ev.type == SDL_MOUSEMOTION) {
        if (playing) {
          g.angle += ev.motion.xrel * sensitivity * .00036f * (1 - .55f * zoom);
          g.look = clamp(g.look - ev.motion.yrel * sensitivity * .00036f *
                                      (1 - .55f * zoom),
                         -1.48f, 1.48f);
        } else if (int row = menuHit(ev.motion.x, ev.motion.y); row >= 0)
          selection = row;
      }
      if (playing && !g.sip && !hacking && ev.type == SDL_MOUSEBUTTONDOWN &&
          ev.button.button == SDL_BUTTON_RIGHT && !divide::usingAxes())
        reload();
      if (ev.type == SDL_MOUSEBUTTONDOWN &&
          ev.button.button == SDL_BUTTON_LEFT) {
        if (playing)
          shoot = true;
        else if (int row = menuHit(ev.button.x, ev.button.y); row >= 0) {
          selection = row;
          activate();
        }
      }
      if (playing && !g.sip && ev.type == SDL_MOUSEWHEEL && ev.wheel.y)
        cycleWeapon(ev.wheel.y > 0 ? -1 : 1);
      SDL_Keycode key;
      if (ev.type == SDL_CONTROLLERBUTTONDOWN && pad.owns(ev.cbutton.which)) {
        pad.active = true;
        int b = ev.cbutton.button;
        key = pad.key(b, playing);
        if(playing && !hacking && b==SDL_CONTROLLER_BUTTON_RIGHTSTICK &&
           pad.held(SDL_CONTROLLER_BUTTON_LEFTSTICK))key=SDLK_x;
        if (playing && hacking) {
          if (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT)
            key = SDLK_LEFT;
          if (b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT)
            key = SDLK_RIGHT;
        }
        if (playing && !hacking) {
          if (b == SDL_CONTROLLER_BUTTON_DPAD_UP)
            key = SDLK_v;
          if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN)
            key = SDLK_q;
          if (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT)
            key = SDLK_z;
          if (b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT)
            key = SDLK_g;
        }
        if (b == SDL_CONTROLLER_BUTTON_BACK ||
            b == SDL_CONTROLLER_BUTTON_TOUCHPAD)
          key = SDLK_TAB;
        if (!playing && (screen == 5 || screen == 9)) {
          if (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER)
            key = SDLK_q;
          if (b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)
            key = SDLK_e;
          if (b == SDL_CONTROLLER_BUTTON_Y)
            key = SDLK_r;
          if (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT)
            key = SDLK_LEFT;
          if (b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT)
            key = SDLK_RIGHT;
        }
      } else if (ev.type == SDL_KEYDOWN && !ev.key.repeat)
        key = ev.key.keysym.sym;
      else
        continue;
      if(playing && crew::speech.active()){
        if(key==SDLK_e || key==SDLK_RETURN){
          crew::speech.advance();
          continue;
        }
        if(key==SDLK_ESCAPE || key==SDLK_c){
          crew::speech={};
          continue;
        }
      }
      if (key == SDLK_F3) {
        video::change(window, 4);
        continue;
      }
      if (!playing && screen == 9) {
        dispatch::key(key);
        continue;
      }
      if (!playing && screen == 5) {
        field::key(key);
        continue;
      }
      if (playing && g.sip > 0 && key != SDLK_ESCAPE)
        continue;
      if (playing && !g.dropTime && (key == SDLK_TAB || key == SDLK_m) &&
          !hacking && !cut && !handTime && !g.transit) {
        field::open();
        continue;
      }
      if (playing && hacking) {
        if (key == SDLK_ESCAPE || key == SDLK_c) {
          hacking = false;
          handTime = 0;
        } else if (key == SDLK_UP || key == SDLK_DOWN || key == SDLK_LEFT ||
                   key == SDLK_RIGHT)
          hackKey(key == SDLK_UP     ? 0
                  : key == SDLK_DOWN ? 1
                  : key == SDLK_LEFT ? 2
                                     : 3);
        continue;
      }
      if (key == SDLK_ESCAPE) {
        if (screen == 2 && !playing)
          menu(1);
        else if (playing || screen)
          menu(0);
        else if (session)
          resume();
      } else if (!playing) {
        int count = choices().size();
        if (key == SDLK_DOWN || key == SDLK_UP) {
          selection = (selection + (key == SDLK_UP ? count - 1 : 1)) % count;
          sound(560, .05);
        }
        if (key == SDLK_RETURN)
          activate();
      } else {
        if (g.grip.mode && key != SDLK_v) {
          if (key == SDLK_e || key == SDLK_c){
            if(divide::active() && (g.grip.mode==2 || g.grip.mode==4)){ladderImpulse={};ladderCooldown=.4f;}
            releaseGrip();
          }
          if (key == SDLK_SPACE)
            jumpBuffer = .14f;
          continue;
        }
        if(key==SDLK_x && divide::active() && !g.sip && !handTime){
          if(g.opened & divide::picks){
            divide::axesOut=!divide::axesOut;
            reloadTime=flash=0;
            targeting={};
            if(divide::axesOut)catchIceWall(Z.yaw(g.angle));
            announce(divide::axesOut?"ICE AXES":"AXES STOWED");
          }else announce("FIND AXES IN RENTAL LOCKER");
          continue;
        }
        if (key == SDLK_g)
          dischargeRequested = true;
        if (key == SDLK_v) {
          thirdPerson = !thirdPerson;
          announce(thirdPerson ? "CHASE CAMERA" : "FIRST PERSON");
        }
        if (key == SDLK_z)
          shoulder = -shoulder;
        if (key == SDLK_q) {
          if (braced)
            detachCover();
          else if (!takeCover())
            announce("FACE LOW COVER");
        }
        if (key == SDLK_c && !braced &&
            (pad.held(SDL_CONTROLLER_BUTTON_LEFTSTICK) ||
             SDL_GetKeyboardState(nullptr)[SDL_SCANCODE_LSHIFT])) {
          slideRequest = true;
          continue;
        }
        if (slideLeft && (key == SDLK_c || key == SDLK_q || key == SDLK_e))
          continue;
        if (key == SDLK_c && braced) {
          detachCover();
          continue;
        }
        if (key == SDLK_SPACE)
          jumpBuffer = .14f;
        if (key >= SDLK_1 && key <= SDLK_8)
          if (g.outfit.guns & (1 << (key - SDLK_1)))
            equip(key - SDLK_1);
        if (key == SDLK_LEFT || key == SDLK_RIGHT)
          cycleWeapon(key == SDLK_LEFT ? -1 : 1);
        if (key == SDLK_f) {
          g.lamp = !g.lamp;
          sound(370, .06, .42);
        }
        if (key == SDLK_c)
          crouch = !crouch;
        if (key == SDLK_e && !prompt().empty()) {
          action();
          if (!crew::speech.active() && !g.grip.mode && thirdPerson && playing && !g.ride &&
              !g.dropTime && !handTime && !cut && !hacking) {
            handTime = .38f;
            typing = true;
          }
        }
        if (key == SDLK_r)
          reload();
        if (key == SDLK_F5)
          saveGame();
        if (key == SDLK_F9)
          restore();
      }
    }
    if (cinema::pending) {
      cinema::play(renderer, tex);
      last = SDL_GetPerformanceCounter();
      continue;
    }
    if (!playing && screen == 5 && field::page == 2) {
      alpine::previewTime += dt;
      float spin = pad.move().x;
      field::zoom=clamp(field::zoom-pad.look().y*dt*1.4f,0.f,1.f);
      field::turn = remainder(field::turn + spin * dt * 3.4f, 2 * pi);
    }
    bool rightEdge=pad.shot();
    static bool leftHeld=false;
    float lt=pad.axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT);
    bool left=lt>.42f || (leftHeld && lt>.2f) ||
              SDL_GetKeyboardState(nullptr)[SDL_SCANCODE_LCTRL] ||
              (SDL_GetMouseState(nullptr,nullptr)&SDL_BUTTON_RMASK);
    int axeHand=left && !leftHeld ? -1 : (rightEdge || shoot ? 1 : 0);
    leftHeld=left;
    divide::axePress=playing && !hacking && !cut ? axeHand : 0;
    if (rightEdge && playing)
      shoot = true;
    if (playing)
      for (float remaining = dt; remaining > 0 && playing; remaining -= .01f)
        update(min(.01f, remaining));
    if(playing)crew::tick(dt);
    gpu::capture = playing && bool(video::device);
    gpu::nativeLighting = gpu::capture;
    auto drawStart = SDL_GetPerformanceCounter();
    scene();
    if (playing && dischargeRequested && !hacking && !immersed(g.p))
      arcCaster();
    dischargeRequested = false;
    if (playing && (g.weapon == 1 || g.weapon == 4 || g.weapon == 7) &&
        (pad.trigger ||
         (SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_LMASK)))
      shoot = true;
    if (playing && !g.ride && !immersed(g.p) && !g.sip && !g.dropTime &&
        (divide::usingAxes() ? axeHand!=0 : shoot) && !g.grip.mode && !handTime && !hacking && !cut)
      fire(axeHand);
    overlay();
    if(playing)crew::panel();
    ambience();
    video::present(window, tex, elapsed, drawStart);
    if (checkGPU) {
      SDL_Log("GPU smoke %s: %zu vertices, %u skinned", video::backend(),
              gpu::frame.vertices.size(), gpu::frame.skinned);
      if (!video::device || !gpu::frame.skinned)
        return 7;
      running = false;
    }
  }
  if (device)
    SDL_CloseAudioDevice(device);
  pad.close();
  video::device.reset();
  SDL_DestroyTexture(tex);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  fprintf(stderr, "Future Everest shut down normally.\n");
  return 0;
}
