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
float yaw, pitch, clockTime, bob, kick, hurt, reloadTime, flash, stridePose;
unsigned char *glyphs;
U fabric[65536];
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
struct Guard {
  V p;
  int hp = 75;
  float delay = 1, phase = 0, fall = 0;
};
struct Hole {
  V p, n;
  int t = 0, object = 0;
};
#include "combat.hpp"
#include "specimens.hpp"
enum Behavior { Patrol, Investigate, Search, Engaged };
struct Mind {
  V home, end, last;
  float timer = 0, scan = 0;
  Behavior mode = Patrol;
  bool ready = false, back = false;
};
#include "wardrobe.hpp"
struct State {
  V p{0, 0, -19};
  float angle = 0, look = 0, vy = 0, lift = 3;
  int hp = 100, ammo = 12, reserve = 36, stage = 0, loot = 0, damage = 0,
      holes = 0;
  Guard guards[4] = {{{1, 0, 11}}, {{-4, 3, 25}}, {{4, 3, 29}}, {{1, 7, 43}}};
  Hole hits[256]{};
  int open = 0, feed = 0, broken = 0;
  float shutter = 0, leaks[5]{};
  int lamp = 0;
  int weapon = 0, loaded[3] = {12, 30, 6}, stock[3] = {36, 90, 24};
  Injury injury[4]{};
  Stain stains[48]{};
  int stainCount = 0;
  int level = 0, step = 0, taken = 0;
  float cold = 0, coldTick = 0;
  struct Print {
    V p;
    float angle, life;
    int side;
  } prints[80]{};
  unsigned footsteps = 0;
  struct Body {
    V p[14]{}, velocity[14]{};
    float age = 0, left = 0;
    bool active = false;
  } bodies[4]{};
  bool fixtures[64]{};
  V breaches[64]{};
  float fear = 0, alarm = 0;
  unsigned evidence = 0;
  freight::Snapshot freightRoom{};
  int transit = 0, secret = 0;
  float gap = 0, panelHeight = 0, returnDoor = 0;
  Brood brood{};
  Mind minds[4]{};
  float callTime = 0;
  int credits = 2;
  bool sold = false, blackout = false;
  unsigned survey[10]{};
  int bag[3]{}, snack = 0;
  float sip = 0, dropTime = 0;
  V chute{};
  int bills[4]{};
  bool ruptured = false;
  float blast = 0;
  struct Local {
    float progress = 0, wait = 0, phase = 0, facing = 0;
    bool back = false;
  } locals[12]{};
  unsigned met = 0;
  // Pixel of first impact in each 128-square screen, carried in checkpoints.
  struct Fracture {
    unsigned char x = 64, y = 64;
  };
  Fracture glassHit[2]{};
  bool roofDark = false;
  int ride = 0;
  float rideTime = 0;
  int shieldHits[4]{};
  struct Finish {
    float age = 0, duration = 0;
    int joint = 0, weapon = 0;
    V hit{}, ray{};
  } finish[4]{};
  float arcDelay = 0;
  float bridge = 0;
  bool relayLive = false;
  alignas(4) unsigned char sales[4]{};
  bool descending = false, returning = false;
  struct Grip {
    int mode = 0; // free, ladder, hanging, pulling up
    V base{}, top{}, normal{};
    float progress = 0;
  } grip;
  struct Unit {
    V base{};
    float timer = 0, phase = 0, yaw = 0, flash = 0;
    int damage = 0;
    bool ready = false;
  } units[4]{};
  Outfit outfit;
  unsigned opened = 0, smashed = 0, ammoDrops = 0;
  float hatches[2]{};
  struct Cave {
    bool active = false, cleared = false;
    int phase = 0, hp = 140;
    float retreat = 0, beat = 0, flash = 0;
    V anchor{}, beast{}, from{};
  } cave;
} g;
struct Visits {
  unsigned mask = 0;
  State rooms[10];
  bool has(int level) const { return level >= 0 && (mask & (1u << level)); }
  void remember() {
    rooms[g.level] = g;
    mask |= 1u << g.level;
  }
} visits;
#include "polar.hpp"
int tankCount() {
  return g.level == 2 ? 1 : g.level == nursery ? cylinders : 0;
}
int organismCount() { return g.level == nursery ? specimens : tankCount(); }
V tankAt(int i) { return g.level == 2 ? V{2, 0, 20} : vats[i]; }
#include "flank.hpp"

#include "evidence.hpp"
struct Point {
  V p;
  float u, v;
};
int id;
bool playing = false;
bool viewmodel, marking;
#include "snow.hpp"
V cameraAxis, rightAxis, upAxis;
U blurred[65536];
U detail[65536];
bool alienStain = false;
bool drawingCabin = false;
bool crtGlass(float u, int y) {
  float dx = max(0.f, abs(125 * u + 1 - 59) - 36),
        dy = max(0.f, abs(y - 42.f) - 24);
  return dx * dx + dy * dy < 16;
}
void raster(Point a, Point b, Point c, int t, float light, V norm) {
  auto project = [](Point q) {
    float w = 1 / q.p.z;
    return Point{
        {400 + lens * q.p.x * w, 225 - lens * q.p.y * w, w}, q.u * w, q.v * w};
  };
  a = project(a);
  b = project(b);
  c = project(c);
  V p = a.p, d = b.p - p, e = c.p - p;
  float den = d.x * e.y - d.y * e.x;
  if (abs(den) < .001f)
    return;
  int left = max(0, int(min({p.x, b.p.x, c.p.x}))),
      right = min(W - 1, int(max({p.x, b.p.x, c.p.x})));
  int top = max(0, int(min({p.y, b.p.y, c.p.y}))),
      bottom = min(H - 1, int(max({p.y, b.p.y, c.p.y})));
  for (int y = top; y <= bottom; y++)
    for (int x = left; x <= right; x++) {
      float i = ((x - p.x) * e.y - (y - p.y) * e.x) / den,
            j = ((y - p.y) * d.x - (x - p.x) * d.y) / den, k = 1 - i - j;
      if (min({i, j, k}) < -.00001f)
        continue;
      int index = x + y * W;
      float w = p.z * k + b.p.z * i + c.p.z * j;
      if (w <= depth[index])
        continue;
      float z = 1 / w, u = (a.u * k + b.u * i + c.u * j) * z,
            v = (a.v * k + b.v * i + c.v * j) * z;
      int tx = t % 4 * 64 + 2 + int((u - floor(u)) * 60),
          ty = t / 4 * 64 + 2 + int((v - floor(v)) * 60);
      float intensity = light, coverage = 1;
      U color =
          t >= 16 ? 0 : (z > 6 && t == 5 ? blurred : atlas)[ty * 256 + tx];
      if (t >= 250 && t <= 253) {
        // Tiled, streaked guard hairs, dark skin, packed snow and blue ice.
        int a = int((u - floor(u)) * 128), b = int((v - floor(v)) * 128);
        int grain = int((unsigned(a + b * 128) * 2654435761u) >> 28);
        if (t < 252) {
          int tuft = ((a + b / 12) * 73 % 47) - 23;
          int f = grain + tuft - b / 6;
          color = t == 250 ? rgb(217 + f, 227 + f, 241 + f)
                           : rgb(44 + f, 53 + f, 72 + f);
        } else {
          int k = arctic[(b / 2) * 256 + a / 2] & 255;
          float seam =
              abs(sin(u * 13 + sin(v * 4 + u * 2) + .75f * sin(11 * v + u)));
          int glow = grain + k / 4 + (t == 253 && seam < .035f ? 16 : 0);
          color = t == 252 ? rgb(116 + glow, 149 + glow, 181 + glow)
                           : rgb(9 + glow, 54 + glow, 104 + glow);
        }
      } else if (t >= 234 && t < 250) {
        int tile = t - 234;
        color = fabric[(tile / 4 * 64 + int(63 * (v - floor(v)))) * 256 +
                       tile % 4 * 64 + int(63 * (u - floor(u)))];
      } else if (t >= 230 && t <= 233) {
        int tile = t - 230;
        color =
            utility[(128 * (tile / 2) + 2 + int(124 * (v - floor(v)))) * 256 +
                    128 * (tile % 2) + 2 + int(124 * (u - floor(u)))];
      } else if (t == 229) {
        int f = int(clockTime * 6) % 16;
        color = nightline[(f / 4 * 72 + int(71 * (v - floor(v)))) * 512 +
                          128 * (f % 4) + int(127 * (u - floor(u)))];
      } else if (t >= 226 && t <= 228)
        color = cashAtlas[128 * ((t - 226) * 64 + int(63 * (v - floor(v)))) +
                          int(127 * (u - floor(u)))];
      else if (t == 225)
        color = deck[192 + int(63 * (u - floor(u))) +
                     256 * int(63 * (v - floor(v)))];
      else if (t == 224)
        color = 0xff94faff;
      else if (t >= 160 && t < 224) {
        int slot = (t - 160) % 16;
        int x = 2 + int((u - floor(u)) * 123),
            y = 2 + int((v - floor(v)) * 123);
        color = retail[(t - 160) / 16]
                      [(slot / 4 * 128 + y) * 512 + slot % 4 * 128 + x];
        if ((t == 200 || t == 201) && ((color >> 8) & 255) < 42)
          continue;
        // Replace the manufacturer's suggested price with the plaza flat rate.
        if ((t == 168 || t == 169) && x >= 99 && x < 121 && y >= 45 && y < 61) {
          int digit = (x - 99) / 10;
          int ch = digit == 0 ? '$' : '1';
          bool ink = digit < 2 && y >= 47 && y < 59 &&
                     glyphs[(ch / 16 * 12 + y - 47) * 192 + ch % 16 * 12 +
                            (x - 99) % 10];
          color = ink ? 0xff80ff86 : 0xff112224;
        }
        if (t >= 176 && t < 184 && y % 3 == 0)
          intensity *= .78f;
      } else if (t == 154 || t == 155) {
        auto hit = g.glassHit[t - 154];
        int gx = clamp(128 + int(u * 127) - hit.x, 0, 255);
        int gy = clamp(128 + int(v * 127) - hit.y, 0, 255);
        color = fractureMap[gy * 256 + gx];
      } else if (t == 153) {
        // World coordinates keep ripples continuous across slide panels and fan
        // caps.
        V point = cam + (cameraAxis + rightAxis * ((x - 400) / lens) +
                         upAxis * ((225 - y) / lens)) *
                            z;
        float a = point.x + .43f * point.z, b = point.z + 1.27f * point.y;
        float wave =
            sin(a * 3.7f + clockTime * 1.95f + sin(b * 2 + clockTime)) * .58f +
            sin(b * 5.4f - a * 1.9f - clockTime * 2.56f) * .42f;
        float streak = 1 - abs(sin(6 * a - 3 * b + wave * 2.5f + clockTime));
        float shine = streak * streak * streak * streak * streak;
        float grazing = 1 - abs(norm.dot((point - cam).unit()));
        float foam = shine * 74 + grazing * grazing * 49 + wave * 18;
        U under = pixels[index];
        float pass = depth[index] > 0 ? .38f : .13f;
        color = rgb(8 + foam + pass * (under >> 16 & 255),
                    99 + foam + pass * (under >> 8 & 255),
                    136 + foam + pass * (under & 255));
        intensity = 1;
      } else if (t == 152) {
        unsigned noise = (unsigned(index) * 2654435761u) ^
                         unsigned(clockTime * 24) * 16777619u;
        noise = (noise ^ (noise >> 14)) * 2246822519u;
        int grey = noise >> 25;
        color = rgb(grey, grey, grey + 20);
      } else if (t >= 136 && t < 152) {
        int tile = t - 136, x = 1 + int((u - floor(u)) * 125),
            y = 1 + int((v - floor(v)) * 125);
        color = cityAtlas[(tile / 4 * 128 + y) * 512 + tile % 4 * 128 + x];
      } else if (t >= 120 && t < 136) {
        int slot = t - 120;
        color =
            finishes[(slot / 4 * 64 + min(63, int((v - floor(v)) * 64))) * 256 +
                     slot % 4 * 64 + min(63, int((u - floor(u)) * 64))];
      } else if (t >= 116 && t <= 118) {
        U old = pixels[index];
        float edge = 1 - abs(norm.dot(cameraAxis));
        float sheen = clamp(edge * edge + .06f, 0.f, .76f);
        if (t == 116 && id >= 500) {
          float stripe = abs(norm.x - .38f);
          if (stripe < .065f || v < .036f || v > .976f)
            sheen = .62f;
        }
        float pass = .74f - sheen * .46f;
        if (t == 117) {
          float ripple = abs(sin(32 * v - clockTime * 3 + u * .65f));
          sheen = .03f + .27f * pow(ripple, 18.f);
          pass = .66f;
        }
        if (t == 118) {
          pass = .55f;
          sheen = .25f + .65f * pow(abs(2 * u - 1), 6.f);
        }
        color = rgb((old >> 16 & 255) * pass + sheen * 112,
                    (old >> 8 & 255) * pass + 40 + sheen * 124,
                    (old & 255) * pass + 45 + sheen * 132);
      } else if (t >= 112) {
        int slot = t - 112;
        color =
            tubing[(slot / 2 * 64 + min(63, int((v - floor(v)) * 64))) * 128 +
                   slot % 2 * 64 + min(63, int((u - floor(u)) * 64))];
      } else if (t >= 96) {
        color =
            evidenceAtlas[((t - 96) / 4 * 64 + 1 + int((v - floor(v)) * 62)) *
                              256 +
                          (t - 96) % 4 * 64 + 1 + int((u - floor(u)) * 62)];
      } else if (t >= 80) {
        int tx = 1 + int((u - floor(u)) * 62),
            ty = 1 + int((v - floor(v)) * 62);
        color = detail[((t - 80) / 4 * 64 + ty) * 256 + (t - 80) % 4 * 64 + tx];
      } else if (t >= 64) {
        if (!powder::sample(u, v, coverage, intensity))
          continue;
        color = 0xffb9d3ef;
      } else if (t >= 48) {
        color =
            arctic[((t - 48) / 4 * 64 + 1 + int((v - floor(v)) * 62)) * 256 +
                   (t - 48) % 4 * 64 + 1 + int((u - floor(u)) * 62)];
        if (t == 48)
          intensity = .99f;
        if (t == 63)
          intensity *= 1.6f;
      } else if (t >= 32) {
        int sx = (t - 32) % 4 * 64 + 1 + int((u - floor(u)) * 62);
        int sy = (t - 32) / 4 * 64 + 1 + int((v - floor(v)) * 62);
        color = patrol[sy * 256 + sx];
        if (t >= 44) {
          if ((color >> 8 & 255) > 60)
            continue;
          if (alienStain)
            color = 0xff69941a;
        }
      } else if (t >= 22) {
        int x = ((t - 22) % 2) * 128 + 1 + int((u - floor(u)) * 126);
        int y = ((t - 22) / 2) * 128 + 1 + int((v - floor(v)) * 126);
        color = dock[y * 256 + x];
        intensity = light;
      } else if (t >= 16) {
        int region = (t - 16) % 3;
        int yy = region == 0   ? 1 + int(v * 78)
                 : region == 1 ? 80 + int(v * 46)
                               : 129 + int(v * 125);
        color = equipment[clamp(yy, 0, 255) * 256 + (t >= 19 ? 128 : 0) +
                          clamp(1 + int(u * 125), 0, 127)];
        intensity = t == 16 && crtGlass(u, yy)
                        ? 1.42f + .09f * sin(clockTime * 21 + yy * .2f)
                        : 1.13f;
      } else if (marking) {
        float r = hypot(u - .5f, v - .5f);
        if (r > .44f + (color & 31) * .002f)
          continue;
        intensity = r < .26f ? .06f : r < .31f ? 1.6f : .44f;
      } else if (!viewmodel && t != 12 && t != 15) {
        V world = cam + (cameraAxis + rightAxis * ((x - 400) / lens) +
                         upAxis * ((225 - y) / lens)) *
                            z;
        if (!drawingCabin && !g.level && world.z < 32) {
          float pool = abs(remainder(world.z - 1, 5.f));
          float edge = max(0.f, 1 - abs(world.x) * .145f);
          intensity *=
              .46f + edge * (.85f - .21f * pool) + .17f * max(0.f, world.x - 4);
          if (world.z > 20 && !g.stage)
            intensity *= .67f;
          if (world.y < .18f)
            intensity *= .58f + 2.3f * world.y;
        }
        if (norm.y * norm.y > .65f)
          for (auto &enemy : g.guards) {
            V delta = world - enemy.p;
            intensity *= min(1.f, .36f + delta.dot(delta) * 1.8f);
          }
      }
      if (!drawingCabin && g.level && !viewmodel && !outside(cam) && t != 63 &&
          t != 16 && t < 136) {
        intensity *= .46f + .32f * abs(sin((cam.z + z * cameraAxis.z) * .24f));
      }
      if (t == 56) {
        color = rgb((color >> 16 & 255) * .58f, (color >> 8 & 255) * 1.12f,
                    (color & 255) * .72f);
      }
      if (g.lamp && !viewmodel && t < 64) {
        float cone =
            max(0.f, 1.f - ((x - 400) * (x - 400) + (y - 225) * (y - 225)) /
                               (lens * lens * .17f));
        intensity += cone * cone * (g.level && !drawingCabin ? .37f : 1.7f) /
                     (1 + .025f * z * z);
      }
      if (id >= 100 && id < 228) {
        int enemy = (id - 100) / 32, bone = (id - 100) % 32;
        auto &inj = g.injury[enemy];
        if (inj.count) {
          V hit = cam + (cameraAxis + rightAxis * ((x - 400) / lens) +
                         upAxis * ((225 - y) / lens)) *
                            z;
          for (int m = 0; m < min(inj.count, 24); m++) {
            auto &mark = inj.marks[m];
            if (mark.joint != bone)
              continue;
            V d = hit - bones[enemy][bone].point(mark.local);
            float size = mark.gun == 2 ? .157f : mark.gun == 1 ? .092f : .124f;
            if (d.dot(d) > size * size)
              continue;
            int ix = clamp(int(32 + d.dot(rightAxis) * 31 / size), 0, 63),
                iy = clamp(int(32 - d.dot(upAxis) * 31 / size), 0, 63);
            U stain = patrol[(192 + iy) * 256 + ix + 64 * (mark.gun == 2)];
            if ((stain >> 8 & 255) < 115)
              color = 0xffb51217;
            if (d.dot(d) < size * size * .095f)
              color = 0xff17090a;
          }
        }
      }
      if (!viewmodel && g.level == 5 && (t == 196 || t == 198) &&
          abs(norm.y) > .9f) {
        float wx = cam.x + (cameraAxis.x + rightAxis.x * ((x - 400) / lens) +
                            upAxis.x * ((225 - y) / lens)) *
                               z;
        float wz = cam.z + (cameraAxis.z + rightAxis.z * ((x - 400) / lens) +
                            upAxis.z * ((225 - y) / lens)) *
                               z;
        float grid =
            min(abs(remainder(wx + .26f * wz, 4.f)), abs(remainder(wz, 6.f)));
        intensity *= .71f + .31f * clamp(grid * 3, 0.f, 1.f);
        if (wz > 87 && wz < 94 && abs(wx) < 14)
          intensity *= .74f;
      }
      float fog = min(.96f, z * z *
                                (g.level && outside(cam)
                                     ? .00062f * (min(g.level, 3) + 1)
                                     : .00038f));
      U src = shade(color, intensity * (1 - fog), fog);
      if (t >= 116 && t <= 118)
        src = color;
      if (t == 224)
        src = 0xff94faff;
      if (t == 64 || t == 65) {
        U old = pixels[index];
        auto mix = [&](int shift) {
          return ((src >> shift) & 255) * coverage +
                 ((old >> shift) & 255) * (1 - coverage);
        };
        pixels[index] = rgb(mix(16), mix(8), mix(0));
        continue;
      }
      pixels[index] = src;
      if (t >= 116 && t <= 118 && id == 0)
        continue;
      depth[index] = w;
      ids[index] = id;
      mats[index] = t;
      normals[index] = norm;
    }
}
struct WaterFace {
  Point a, b, c;
  float light;
};
vector<WaterFace> waterFaces;
bool resolvingWater = false;
void tri(Point a, Point b, Point c, int t, float light) {
  if (t == 153 && !resolvingWater) {
    waterFaces.push_back({a, b, c, light});
    return;
  }
  V n = (b.p - a.p).cross(c.p - a.p).unit();
  if (!viewmodel)
    light *= .65f + .42f * abs(n.dot(V{.36f, .87f, -.32f}));
  Point in[] = {a, b, c}, out[5];
  int count = 0;
  for (auto &q : in)
    if (!viewmodel)
      q.p = (q.p - cam).yaw(-yaw).pitch(-pitch);
  for (int i = 0; i < 3; i++) {
    auto l = in[i], r = in[(i + 1) % 3];
    bool A = l.p.z >= .045, B = r.p.z >= .045;
    if (A)
      out[count++] = l;
    if (A != B) {
      float h = (.045f - l.p.z) / (r.p.z - l.p.z);
      out[count++] = {l.p + (r.p - l.p) * h, l.u + (r.u - l.u) * h,
                      l.v + (r.v - l.v) * h};
    }
  }
  for (int i = 2; i < count; i++)
    raster(out[0], out[i - 1], out[i], t, light, n);
}
void quad(V p, V a, V b, int t, float l = 1, float scale = 0) {
  float u = scale ? a.len() / scale : .999f,
        v = scale ? b.len() / scale : .999f;
  Point A{p, 0, v}, B{p + a, u, v}, C{p + a + b, u, 0}, D{p + b, 0, 0};
  tri(A, B, C, t, l);
  tri(A, C, D, t, l);
}
void box(V p, V s, int t, float l = 1, float scale = 0) {
  V a = X * s.x, b = Y * s.y, c = Z * s.z;
  quad(p, a, b, t, l, scale);
  quad(p + c, a, b, t, l, scale);
  quad(p, c, b, t, l * .87f, scale);
  quad(p + a, c, b, t, l * .87f, scale);
  quad(p, a, c, t, l * .55f, scale);
  quad(p + b, a, c, t, l, scale);
}
void pipe(V a, V b, float r, int t, float light = 1) {
  V d = b - a, u = d.cross(abs(d.unit().y) > .9f ? X : Y).unit() * r,
    v = d.unit().cross(u);
  for (int i = 0; i < 12; i++) {
    auto edge = [&](float k) {
      return u * cos(k * pi / 6) + v * sin(k * pi / 6);
    };
    V p = edge(i), q = edge(i + 1);
    if (viewmodel) {
      quad(a + p, q - p, d, t, light * (.78f + .22f * cos(i * pi / 6)));
      for (V o : {a, b})
        tri({o, .5, .5}, {o + p, 0, 0}, {o + q, 1, 0}, t, light);
      continue;
    }
    int mat = t == 4 ? 114 : t == 7 ? 112 : t == 9 ? 113 : t == 6 ? 115 : t;
    float run = d.len() / clamp(12.56f * r, .65f, 3.3f);
    float rings = max(1.f, round(6.28f * r / 2.f));
    float v0 = i * rings / 12, v1 = (i + 1) * rings / 12;
    float gain = light * (.83f + .17f * cos(i * pi / 6));
    Point A{a + p, 0, v0}, B{a + q, 0, v1}, C{b + q, run, v1},
        D{b + p, run, v0};
    tri(A, B, C, mat, gain);
    tri(A, C, D, mat, gain);
    auto cap = [&](V center, V offset) {
      return Point{center + offset, .5f + .49f * offset.dot(u) / (r * r),
                   .5f + .49f * offset.dot(v) / (r * r)};
    };
    for (V o : {a, b})
      tri({o, .5, .5}, cap(o, p), cap(o, q),
          mat == 153   ? 153
          : mat >= 112 ? 9
                       : t,
          light);
  }
}
struct Vertex {
  V p;
  float u, v;
  int joint;
};
vector<Vertex> mesh;
V pivot[22];

#include "alpine.hpp"
#include "gloves.hpp"
bool load() {
  int w, h, n;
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
  auto suit = stbi_load("assets/patrol.png", &w, &h, &n, 3);
  if (!suit || w != 256 || h != 256)
    return false;
  for (int i = 0; i < 65536; i++)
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
       j = attr(cgltf_attribute_type_joints);
  if (!p || !uv || !j)
    return false;
  for (size_t i = 0; i < (pr.indices ? pr.indices->count : p->count); i++) {
    auto k = pr.indices ? cgltf_accessor_read_index(pr.indices, i) : i;
    float a[4], b[4], c[4];
    cgltf_accessor_read_float(p, k, a, 4);
    cgltf_accessor_read_float(uv, k, b, 4);
    cgltf_accessor_read_float(j, k, c, 4);
    mesh.push_back({{a[0], a[1], a[2]}, b[0], b[1], int(c[0])});
  }
  cgltf_free(m);
  return true;
}
#include "ragdoll.hpp"
#include "limbs.hpp"
float guardMotion[4]{};
float eyelid(int hp, int index, float now) {
  if (hp <= 0)
    return .045f;
  return 1 - .94f * max(0.f, 1 - abs(remainder(now + index, 3.7f)) * 12);
}
bool shieldUnit(int i) { return g.level > 0 && !role(i) && i == 1; }
bool rusher(int i) { return g.level > 0 && role(i) == 1 && !specialist(i); }
void guard(Guard &e, int index, int outfit = -1, float facing = 0,
           bool scared = false, bool hero = false, bool poseOnly = false) {
  bool local = outfit >= 0;
  State::Body plain{};
  Injury neutral{};
  neutral.facing = facing;
  Basis jointsLocal[22]{};
  auto &rig = local ? jointsLocal : bones[index];
  auto &body = local ? plain : g.bodies[index];
  int attachment = 0;
  auto &state = local ? neutral : g.injury[index];
  bool alien = !local && role(index) == 1,
       scientist = local || role(index) == 2;
  bool elite = specialist(index);
  float breath = sin(clockTime * 3 + index) * .009f * (1 - e.fall);
  bool working =
      !local && scientist && (g.p - e.p).len() > 3.25f && g.fear < .1f;
  bool searching = g.level && !scientist && g.minds[index].mode == Search;
  float swipe = alien && e.hp > 0 ? clamp((e.delay - 1.18f) * 3, 0.f, 1.f) : 0;
  float shield = local ? (scared ? .8f : 0) : scientist ? min(1.f, g.fear) : 0;
  float lunge = alien && e.hp > 0 ? max(0.f, 1 - abs(e.delay - .18f) * 4) : 0;
  if (!local && e.hp > 0 && !g.level)
    state.facing = atan2(cam.x - e.p.x, cam.z - e.p.z);
  bool swimming = hero && immersed(e.p),
       useHands =
           hero && (handTime > 0 || hacking || cut || heldCargo >= 0 ||
                    g.grip.mode || g.ride || swimming || g.sip || g.dropTime);
  auto world = [&](V p) {
    if (hero && g.ride) {
      p.y -= .68f;
      p.z -= .28f * (p.y - .5f);
    }
    if (hero && handTime > 0 && !typing && !hacking) {
      float bend = sin(min(1.f, handTime / .52f) * pi);
      p.y -= .21f * bend * min(p.y, 1.f);
      p.z += .34f * bend * max(0.f, p.y - .8f);
    }
    if (body.active)
      return rig[attachment].point(p);
    if (hero && slideLeft > 0) {
      float lean = sin(pi * slideLeft / .46f);
      p.z += lean * (.52f - p.y * .53f);
      p.y *= 1 - .22f * lean;
    }
    if (hero && crouch) {
      p.z += .22f * max(0.f, p.y - .85f);
      p.y -= .55f * clamp(p.y, 0.f, 1.f);
    }
    if (!local && g.finish[index].duration > 0) {
      auto &f = g.finish[index];
      float t = min(1.f, f.age / f.duration);
      t = t * (2 - t);
      bool knee = (f.joint >= 10 && f.joint <= 13) || f.joint >= 18;
      float upper = max(0.f, p.y - .85f);
      if (f.joint == 5)
        p.z -= t * (upper * .24f + max(0.f, p.y - 1.42f) * .76f);
      else if (knee) {
        p.x += (f.joint >= 18 ? .28f : -.28f) * t * p.y;
        p.y -= .48f * t * min(p.y, 1.f);
        p.z += .32f * t * upper;
      } else if (f.joint >= 6)
        p.x += (f.joint >= 14 ? -.62f : .62f) * t * upper;
      else {
        p.z += .55f * t * upper;
        p.y -= .3f * t * upper;
      }
    }
    if (local && !hero && !scared && p.y > 1.5f && (g.p - e.p).len() < 2.1f) {
      p.z += .15f * sin(clockTime * 4.8f) * max(0.f, p.y - 1.5f);
    }
    if (local && !hero && p.y > 1.5f) {
      p.x *= .86f;
      p.y = 1.52f + (p.y - 1.5f) * .91f;
      p.z *= .9f;
    }
    if (working)
      p.z += .145f * max(0.f, p.y - 1);
    if (searching && alien)
      p.y -= .17f * max(0.f, p.y - .7f);
    p.y -= shield * .23f * clamp(p.y, 0.f, 1.f);
    if (alien && rusher(index))
      p.y *= .84f;
    if (alien) {
      p.z += .14f * max(0.f, p.y - .85f) + .19f * swipe;
      p.y -= lunge * .14f * min(1.f, p.y);
    }
    p.y += breath * max(0.f, p.y - .8f);
    p.y += .022f * abs(sin(e.phase));
    p.z -= state.flinch * .1f * max(0.f, p.y - .9f);
    return e.p + p.pitch(e.fall * 1.50f).yaw(state.facing) +
           Y * (.15f * e.fall);
  };
  if (body.active)
    bindBody(index);
  else
    for (int b = 0; b < 22; b++) {
      auto pose = [&](V p) {
        int base = b >= 14 ? 14 : 6, s = base == 14 ? 1 : -1;
        float step = scientist && !local ? 0 : sin(e.phase) * s;
        if (b == 5 && (working || searching))
          p = pivot[5] +
              (p - pivot[5]).pitch(working ? -.25f : .15f * sin(clockTime * 4));
        if (b >= base + 4) {
          if (b >= base + 5 && (!hero || e.phase != 0))
            p = pivot[base + 5] +
                (p - pivot[base + 5]).pitch(max(0.f, cos(e.phase) * s) * .65f);
          p = pivot[base + 4] +
              (p - pivot[base + 4]).pitch(-.46f * step + .10f * s);
          p = pivot[base + 4] + (p - pivot[base + 4]).roll(s * .071f);
        } else if (b >= base) {
          V origin = pivot[base + 1];
          V elbow = origin + (pivot[base + 2] - origin)
                                 .roll(-s * (.66f + .65f * e.fall))
                                 .yaw(-s * 1.43f);
          if (b >= base + 2)
            p = elbow +
                (p - pivot[base + 2]).roll(s * (.20f - e.fall)).yaw(-s * 2.11f);
          else
            p = origin +
                (p - origin).roll(-s * (.66f + .65f * e.fall)).yaw(-s * 1.43f);
        }
        if (b >= base && b < base + 4) {
          float lower = hero      ? -g.look + reloadTime * .64f - kick * .11f
                        : local   ? .98f - shield * 1.63f
                        : working ? .32f + .074f * sin(clockTime * 8 + s * 1.7f)
                        : scientist ? 1.12f - shield * 1.87f -
                                          (!local && g.step && s > 0 ? .91f : 0)
                        : alien     ? .66f - swipe * 1.1f + .29f * step
                                    : 0;
          if (alien)
            p = pivot[base + 1] +
                (p - pivot[base + 1]).yaw(s * (.52f - .41f * swipe));
          p = pivot[base + 1] +
              (p - pivot[base + 1])
                  .pitch(-lower + .19f * step + .12f * state.flinch);
        }
        return world(p);
      };
      auto &o = rig[b];
      // Sample non-linear bends around the joint, not the actor origin.
      if ((hero && crouch) || (!local && g.finish[index].duration > 0)) {
        V a = b == 5 ? V{0, 1.67, 0} : pivot[b], c = pose(a);
        V u = (pose(a + X * .025f) - c) * 40,
          v = (pose(a + Y * .025f) - c) * 40,
          w = (pose(a + Z * .025f) - c) * 40;
        o = {c - u * a.x - v * a.y - w * a.z, u, v, w};
        continue;
      }
      V center = pose({});
      o = {center, pose(X) - center, pose(Y) - center, pose(Z) - center};
    }
  if (!body.active && e.hp > 0) {
    legs(rig, e, state.facing, hero,
         local ? e.phase == 0 : scientist || guardMotion[index] <= 0,
         alien && rusher(index) ? .84f : 1.f);
    if (useHands) {
      for (int side : {-1, 1}) {
        V p{side * .145f, 1.23f, .46f};
        if (g.grip.mode)
          p = {side * .24f,
               1.67f + (g.grip.mode == 1 || g.grip.mode == 4
                            ? .24f * side * sin(g.p.y * 9)
                        : g.grip.mode == 3
                            ? clamp(g.grip.top.y - g.p.y - 1.67f, -.81f, 0.f)
                            : .07f * side * sin((g.p.x + g.p.z) * 9)),
               .35f};
        else if (g.sip) {
          float sip = clamp(min(2.25f - g.sip, g.sip) * 1.7f, 0.f, 1.f);
          p = {side * .075f, 1.11f + sip * (side > 0 ? .4f : .21f),
               .38f - .13f * sip};
        } else if (swimming)
          p = {side * .52f, 1.25f + .15f * sin(clockTime * 4),
               .31f * cos(clockTime * 4) * side};
        else if (g.ride)
          p = {side * .38f, 1.9f, .18f};
        else if (typing || hacking || g.dropTime)
          p.y += .056f * sin(clockTime * 21 + side * 1.57f);
        else if (heldCargo < 0)
          p.y = .91f;
        reach(rig, side, world(p), state.facing);
      }
    }
  }
  if (poseOnly)
    return;
  auto region = [&](int b) {
    attachment = b;
    id = local ? 710 : 100 + index * 32 + b;
  };
  if (hero) {
    id = 710;
    alpine::avatar(rig, g.outfit.worn, true);
    V hand = rig[17].point(pivot[17]), axis = Z.pitch(g.look).yaw(g.angle);
    if (g.grip.mode == 4)
      for (int k : {9, 17}) {
        V a = rig[k].point(pivot[k]), b = a + Y * .36f;
        pipe(a - Y * .085f, b, .023, 39);
        pipe(b - Z * .07f, b + Z * .19f, .032, 6);
      }
    if (g.sip)
      packageModel(hand - Y * .038f, g.snack, g.sip < 1.7f ? -.8f : 0,
                   g.sip < 1.7f);
    if (!useHands) {
      axis = Z.pitch(g.look + kick * .12f - reloadTime * .42f).yaw(g.angle);
      V up = Y.pitch(g.look + kick * .12f - reloadTime * .42f).yaw(g.angle);
      pipe(hand, hand - up * .145f, .041, 9);
      if (g.weapon) {
        pipe(hand + axis * .09f,
             hand + axis * .09f - up * (g.weapon == 1 ? .19f : .09f), .043, 7);
        pipe(hand - axis * .11f, hand - axis * .29f, .046, 9);
        pipe(hand + up * .075f, hand + up * .075f + axis * .15f, .024, 4);
      }
      pipe(hand - axis * .14, hand + axis * .21, .073, 39);
      pipe(hand,
           hand + axis * (g.weapon == 0   ? .31f
                          : g.weapon == 1 ? .48f
                                          : .68f),
           g.weapon == 2 ? .061 : .036, 9);
      if (flash > 0)
        pipe(hand + axis * .31, hand + axis * .83, .068, 63, 3);
    }

    id = 0;
    return;
  }
  if (scientist || alien) {
    bool guide = local && outfit == 4;
    int variant = local ? outfit : g.level % 4;
    int kit[] = {guide   ? 11
                 : alien ? 10
                         : (2 + variant),
                 guide   ? 8
                 : alien ? (elite ? 10 : 7)
                         : variant + 1,
                 guide   ? 9
                 : alien ? 10
                         : variant + 4,
                 guide   ? 8
                 : alien ? 4
                         : variant,
                 guide   ? 5
                 : alien ? 2
                         : variant + 1};
    alpine::actorIndex = index;
    id = local ? 710 : 100 + index * 32;
    for (int j = 0; j < 5; j++)
      alpine::piece(1 + j * 12 + kit[j], rig, !local);
    region(5);
    auto joint = [&](float x, float y, float z) {
      return rig[5].point({x, y, z});
    };
    pipe(joint(0, 1.51, 0), joint(0, 1.74, 0), .11f, guide ? 246 : 39, 1.34);
    pipe(joint(0, 1.56, .026), joint(0, 1.69, .026), .114f, guide ? 246 : 245,
         1.34);
    pipe(joint(-.102, 1.66, .116), joint(.102, 1.66, .116), .031, 248, 1.52);
    if (guide) {
      pipe(joint(0, 1.73, 0), joint(0, 1.85, 0), .148, 242, 1.6);
      pipe(joint(0, 1.59, .113), joint(0, 1.47, .14), .057, 245);
    }
    for (int hand : {9, 17}) {
      region(hand);
      V a = rig[hand].point(pivot[hand]);
      pipe(a, a + Y * .079, .054, 39);
      if (hand == 17 && guide) {
        pipe(a - Y * .97, a + Y * .96, .023, 4);
        pipe(a + Y * .93, a + Y * 1.09, .06, 94, 2);
      } else if (hand == 17 && (alien || local)) {
        pipe(a - Y * .23, a + Y * .31, .018, 6);
        pipe(a + Y * .31 - X * .094, a + Y * .31 + X * .123, .027, 4);
      }
    }
    id = 0;
    return;
  }
  for (int i = 0; i + 2 < mesh.size(); i += 3) {
    Point points[3];
    int tile = 0, b = mesh[i].joint;
    for (int k = 0; k < 3; k++) {
      auto v = mesh[i + k];
      tile = int(v.u * 4) + 4 * int(v.v * 4);
      points[k] = {rig[v.joint].point(v.p), v.u * 4, v.v * 4};
    }
    region(b);
    int material = tile == 12   ? 4
                   : tile == 14 ? 5
                   : tile == 9  ? 2
                   : tile == 11 ? 3
                                : 0;
    if (b == 5 && tile == 8)
      material = index % 2 ? 1 : 9;
    if ((b == 10 || b == 18) && tile == 8 && index % 2)
      material = 9;
    if (b == 2)
      material = 8;
    if ((b == 7 || b == 15) && tile == 8)
      material = index % 2 ? 9 : 0;
    tri(points[0], points[1], points[2], 32 + material,
        tile == 12 ? 2.1f : 1.55f);
  }
  auto face = [&](V p, float w, float h, int m) {
    quad(world(p), world(p + X * w) - world(p), world(p + Y * h) - world(p),
         32 + m, 1.35f);
  };
  region(2);
  face({-.145, 1.09, .129}, .29, .29, 8);
  region(0);
  for (float x : {-.13f, .02f})
    face({x, .94, .13}, .11, .115, 3);
  region(5);
  for (int s : {-1, 1}) {
    pipe(world({s * .083f, 1.58f, .067f}), world({s * .083f, 1.58f, .123f}),
         .035f, 39);
    pipe(world({s * .105f, 1.65f, 0}), world({s * .125f, 1.65f, 0}), .052f, 33);
  }
  face({-.048, 1.55, .159}, .096, .07, 5);
  face({-.091, 1.62, .122}, .182, .053, 4);
  if (g.level == 1 || g.level == 5) {
    // Heated collar and rebreather on ice patrol. Reflective shoulder webbing
    // on transit security.
    region(2);
    if (g.level == 1) {
      pipe(world({0, 1.41f, 0}), world({0, 1.52f, 0}), .198f, 81, 1.4f);
      for (float x : {-.115f, .115f})
        pipe(world({x, 1.14f, -.16f}), world({x, 1.45f, -.16f}), .065f, 4);
    } else {
      for (float x : {-.137f, .137f})
        pipe(world({x, 1.15f, .139f}), world({x, 1.43f, .112f}), .031, 110,
             1.7);
    }
    region(5);
  }
  if (shieldUnit(index) && e.hp > 0 && !state.arm) {
    id = 720 + index;
    auto plate = [&](float x, float y, float w, float h, int tile) {
      V a = world({x, y, .44f});
      quad(a, world({x + w, y, .44f}) - a, world({x, y + h, .44f}) - a, tile,
           1.54);
    };
    plate(-.39f, .48f, .78f, .90f, 120);
    plate(-.39f, 1.38f, .78f, .092f, 6);
    plate(-.39f, .4f, .78f, .08f, 4);
    region(5);
  }
  if (elite) {
    for (int s : {-1, 1})
      pipe(world({s * .16f, 1.45, 0}), world({s * .255f, 1.45, 0}), .104f, 55);
    pipe(world({0, 1.3, .57}), world({0, 1.3, 1.09}), .032, 39);
    pipe(world({0, 1.39, .55}), world({0, 1.39, .76}), .047, 42);
  }
  for (int b : {10, 18}) {
    region(b);
    float x = b == 10 ? -.094f : .094f;
    const auto &basis = bones[index][b];
    quad(basis.point({x - .059f, .447, .099}), basis.x * .118f, basis.y * .132f,
         33, 1.4f);
  }
  if (e.hp <= 0) {
    id = 0;
    return;
  }
  region(9);
  if (e.hp > 0 && (!g.level || g.minds[index].mode == Engaged) &&
      e.delay > 1.59f)
    pipe(world({0, 1.30f, .86f}), world({0, 1.30f, 1.02f}), .093f, 12, 3);
  pipe(world({0, 1.30f, .45f}),
       world({0, 1.30f, gunType(index) == 0 ? .68f : .86f}), .043f, 42);
  if (gunType(index) == 2)
    pipe(world({0, 1.23f, .45f}), world({0, 1.23f, .86f}), .036f, 43);
  pipe(world({0, 1.26f, .57f}), world({0, 1.08f, .61f}), .037f, 33);
  id = 0;
}
V items[] = {{-3, 0, 6}, {3, 0, 13}, {-3, 3, 22}, {3, 3, 27}, {-2, 7, 39}};
V panel{0, 3, 29}, exitPort{0, 7, 46};
void terminal(V p, bool relay) {
  id = relay ? 10 : 20;
  box(p + V{-.58, 0, 0}, {1.16, 1.65, .6}, 4);
  int mask = g.damage >> (relay ? 0 : 3);
  for (int j = 0; j < 3; j++) {
    id++;
    float bottom[] = {.96f, .62f, .02f}, height[] = {.68f, .34f, .60f};
    quad(p + V{-.57f, bottom[j], -.012f}, X * 1.14f, Y * height[j],
         16 + j + ((mask >> j & 1) ? 3 : 0));
  }
  id = 0;
}
#include "cold.hpp"
#include "fixtures.hpp"
#include "sentry.hpp"
#include "interceptor.hpp"
#include "lockers.hpp"
#include "habitat.hpp"
#include "steam.hpp"
#include "lab_draw.hpp"
#include "hollow.hpp"
#include "threats.hpp"
#include "targeting.hpp"
#include "galleries.hpp"
#include "yard.hpp"
#include "passage.hpp"
#include "freight.hpp"
#include "aquatic.hpp"
#include "court.hpp"
#include "mall.hpp"
#include "locals.hpp"
#include "plaza.hpp"
#include "snacks.hpp"
#include "wings.hpp"
#include "archive.hpp"
#include "caches.hpp"
void world() {
  id = 0;
  drawingCabin = true;
  passages();
  drawingCabin = false;
  plazaWorld();
  runway();
  mall();
  westCinema();
  bottling();
  aquaticHall();
  dispenseModel();
  furnishings();
  drawTape();
  cabinets();
  mentor();
  annex();
  if (g.level)
    habitat();
  else {
    box({-7, -.35, -1}, {14, .35, 21}, 128, 1, 2);
    quad({-6, 0, 8}, {6, 0, 0}, {0, 3, 12}, 5, 1.3, 2);
    for (float x : {-6.f, -.16f}) {
      quad({x, 0, 8}, X * .16, {0, 3, 12}, 6, 1, .8);
      pipe({x, .92, 8}, {x, 3.92, 20}, .045, 4);
      for (int i = 0; i <= 6; i++)
        pipe({x, i * .5f, 8.f + i * 2}, {x, i * .5f + .92f, 8.f + i * 2}, .035,
             4);
    }
    box({-7, 0, 20}, {14, 3, 12}, 1, 1, 3);
    quad({-7, 3.005, 20}, X * 14, Z * 12, 131, 1.1, 2);
    box({-7, 0, 36}, {14, 7, 13}, 2, 1, 3);
    quad({-7, 7.005, 36}, X * 14, Z * 13, 48, 1, 2);
    id = 30;
    for (float side : {-1.f, 1.f}) {
      V a{side * 1.67f, g.lift + .85f, 34};
      box(a - V{.07f, .05f, .245f}, {.14, .63, .49}, 9);
      quad(a - X * (side * .075f) - Z * (side * .22f), Z * (side * .44f),
           Y * .52f, 230, g.stage ? 1.65f : .6f);
      for (int k : {0, 1}) {
        V light =
            a - X * (side * .083f) + Y * (k ? .13f : .39f) + Z * (side * .17f);
        pipe(light, light + Y * .04f, .022f, g.stage == (k ? 3 : 1) ? 94 : 9,
             2);
      }
    }
    box({-2, g.lift - .32f, 32}, {4, .32, 4}, 5, 1.5, 2);
    for (float x : {-2.f, 1.9f}) {
      pipe({x, g.lift + 1, 32}, {x, g.lift + 1, 36}, .06, 6);
      for (int z : {32, 34, 36})
        pipe({x, g.lift, float(z)}, {x, g.lift + 1, float(z)}, .045, 6);
    }
    id = 0;
    for (int s : {-1, 1}) {
      float x = s * 7;
      if (s < 0) {
        freightHall();
        quad({x, 0, -1}, Z * 22, Y * 8, 1, 1, 3);
        quad({x, 3, 24}, Z * 4, Y * 5, 1, 1, 3);
        quad({x, 3, 31}, Z, Y * 5, 1, 1, 3);
        quad({x, 5, 20}, Z * 12, Y * 3, 1, 1, 3);
        for (float z : {21.f, 28.f}) {
          quad({x, 3.02, z}, X * .45, Z * 3, 6, 1, .55);
          box({x, 4.97, z}, {.12, .13, 3}, 110, 1.7);
        }
      } else {
        quad({x, 0, -1}, Z * 2, Y * 8, 1, 1, 3);
        quad({x, 3.5f, 1}, Z * 17, Y * 4.5f, 1, 1, 3);
        quad({x, 0, 18}, Z * 14, Y * 8, 1, 1, 3);
      }
      for (int j = 0; j < 8; j++)
        glass(j + (s > 0 ? 8 : 0), {x * .998f, 3, -1 + j * 2.5f}, Z * 2.49f,
              Y * 3);
      quad({x * .995f, 5, 20}, Z * 12, Y * 2, 13, 1, 2);
      for (int z = 0; z <= 32; z += 4) {
        if (s > 0 && (z == 4 || z == 16))
          continue;
        box({x * .96f - .16f, 0, float(z)}, {.32, 8, .35}, 0, 1, 2);
        pipe({x * .91f, 0, float(z)}, {x * .91f, 8, float(z)}, .105, 4);
      }
      for (int i = 0; i < 3; i++)
        pipe({x * .83f, 7 - i * .38f, 0}, {x * .83f, 7 - i * .38f, 32}, .145,
             4);
      box({s < 0 ? -7.f : 2.f, 0, 32}, {5, 10, 4}, 7, .9, 3);
      pipe({s * 1.98f, 3, 34}, {s * 1.98f, 12, 34}, .12, 4);
      pipe({s * 6.7f, 8, 36}, {s * 6.7f, 8, 48}, .06, 4);
      for (int z = 36; z <= 48; z += 2)
        pipe({s * 6.7f, 7, float(z)}, {s * 6.7f, 8, float(z)}, .045, 4);
      for (int i = 0; i < 8; i++) {
        if (s < 0 && i < 3)
          continue;
        float f = 10 + (i * 13 % 7);
        box({s * 19.f, -2, 20.f + i * 5}, {6, f, 5}, 2, 1, 3);
        quad({s < 0 ? -12.99f : 18.99f, 5, 20.f + i * 5}, Z * 5, Y * (f - 8),
             13, 1, 2);
        pipe({s * 11.f, 0, 23.f + i * 7}, {s * 11.f, f + 6, 23.f + i * 7}, .82,
             2);
      }
    }
    yard();
    quad({-7, 8, -1}, X * 14, Z * 33, 7, .7, 3);
    for (int i = 1; i < 32; i += 5) {
      box({-7, 7.4f, float(i)}, {14, .6, .25}, 4, 1, 2);
      lamp(54 + i / 5, {-1.5, 7.30f, float(i)}, {3, .09, .38});
    }
    for (int i = 0; i < 5; i++) {
      float x = 3.5f + i % 2 * 1.7f, z = 5 + i * 2.7f;
      id = 50 + i;
      pipe({x, 0, z}, {x, 4, z}, .76, 7);
      for (float h : {.2f, 2.f, 3.7f})
        pipe({x, h, z}, {x, h + .12f, z}, .79, 6);
      pipe({x, 4, z}, {x, 8, z}, .2, 4);
      id = 0;
    }
    for (int i = 0; i < 9; i++) {
      float x = -22.f + i * 5;
      box({x, 0, 60}, {5, 12.f + i % 4, 6}, 2, 1, 3);
      quad({x, 8, 59.99}, X * 5, Y * 4, 13, 1, 2);
    }
    for (float x : {-4.f, 4.f}) {
      pipe({x, 7, 46}, {x, 19, 46}, .15, 4);
      for (int i = 0; i < 7; i++)
        pipe({x - 1, 13.f + i * .8f, 46}, {x + 1, 13.f + i * .8f, 46}, .06, 9);
    }
    // The relay feeds two exhaust fans above the lift bay.
    for (float side : {-1.f, 1.f}) {
      V hub{side * 4.f, 6.2f, 31.84f};
      pipe(hub, hub + Z * .13f, 1.1f, 9, .48f);
      for (int i = 0; i < 6; i++) {
        float angle = i * pi / 3 + (g.stage ? clockTime * side * 3 : 0);
        V blade = X.roll(angle), edge = Y.roll(angle);
        quad(hub - Z * .02f - edge * .14f, blade * 1.02f, edge * .28f, 7, 1.7f);
      }
      pipe(hub - Z * .12f, hub, .23f, 4);
      box(hub + V{-.35, -1.38, 0}, {.7, .12, .1}, g.stage ? 15 : 12, 2);
    }
    terminal(panel, true);
    terminal(exitPort, false);
    for (int i = 0; i < 5; i++)
      if (!(g.loot >> i & 1)) {
        V p = items[i] + Y * (.28f + .06f * sin(clockTime * 3));
        box(p - V{.26, 0, .15}, {.52, .32, .3}, i % 2 ? 11 : 6, 1.6);
        if (i % 2) {
          quad(p + V{-.14, .11, -.16}, X * .28, Y * .09, 12, 2);
          quad(p + V{-.045, .02, -.161}, X * .09, Y * .28, 12, 2);
        }
      }
  }
  galleryWorld();
  sentries();
  drawUnits();
  tracks();
  weaponDrops();
  drawLocals();
  for (int i = 0; i < 4; i++)
    guard(g.guards[i], i);
  lab();
  for (auto &st : g.stains)
    if (st.size > 0) {
      V a = X * st.size, b = Z * st.size;
      if (g.level)
        b.y = section(st.position.z + st.size * .5f).y -
              section(st.position.z - st.size * .5f).y;
      else if (st.position.z > 8 && st.position.z < 20 && st.position.x < 0 &&
               st.position.x >= -6)
        b.y = .25f * st.size;
      alienStain = st.tile >= 256;
      quad(st.position - (a + b) * .5f, a, b, st.tile % 256, .84f);
      alienStain = false;
    }
  marking = true;
  for (auto h : g.hits)
    if (h.n.len() > .1) {
      V a = h.n.cross(abs(h.n.y) > .9 ? X : Y).unit() * .095f, b = h.n.cross(a);
      id = h.object;
      quad(h.p + doorOffset(id) - (a + b) * .5f, a, b, h.t, .25);
    }
  id = 0;
  marking = false;
}
struct Hit {
  int target, t;
  V p, n;
};
Hit target, pellets[9];
V discharge[4];
int arcs = 0;
bool dischargeRequested = false;
#include "player.hpp"
void renderScene() {
  for (int y = 0; y < H; y++)
    fill_n(pixels + y * W, W, rgb(90 + y * .45, 125 + y * .32, 145 + y * .21));
  fill_n(depth, N, 0);
  fill_n(ids, N, 0);
  lens = 415 + zoom * 168;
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
  if (g.cave.active)
    hollow::draw();
  else {
    world();
    fixtureLight();
    freightLighting();
  }
  drawShards();
  resolvingWater = true;
  id = 0;
  for (auto &w : waterFaces)
    tri(w.a, w.b, w.c, 153, w.light);
  resolvingWater = false;
  waterFaces.clear();
  targeting.observe();
  if (!g.cave.active)
    snowfall();
  vapor();
  particles();
  auto &gun = guns[g.weapon];
  for (int i = 0; i < gun.pellets; i++) {
    float angle = i * 2.4f + clockTime * 6;
    float r = gun.spread * (1 - .48f * zoom) *
              (i               ? (.46f + .07f * i)
               : g.weapon == 1 ? .65f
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
  if (chasing) {
    Guard hero{g.p};
    hero.phase = abs(g.vy) > .1f ? 1.17f : stridePose;
    guard(hero, 0, 3, g.angle, false, true);
    id = 0;
    return;
  }
  if (!playing || g.ride || immersed(g.p))
    return;
  lens = 415;
  viewmodel = true;
  id = 0;
  V p{.155f - .155f * zoom + .008f * sin(bob * .5f),
      -.151f + .067f * zoom - .075f * reloadTime + .007f * cos(bob) +
          .025f * kick,
      .39f - .055f * kick};
  p.y -= drawTime * .62f + (g.weapon == 1 ? .032f * zoom : 0);
  if (g.sip > 0) {
    drinkModel();
    viewmodel = false;
    return;
  }
  gloves(p, reloadTime);
  if (g.grip.mode) {
    viewmodel = false;
    return;
  }
  if (handTime > 0) {
    viewmodel = false;
    return;
  }
  box(p + V{-.035, -.14, 0}, {.07, .14, .074}, 9);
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
  } else {
    box(p + V{-.04, -.027, -.037}, {.08, .052, .29}, 9, 1.55);
    pipe(p + Y * .02f - Z * .045f, p + Y * .02f + Z * .31f, .037, 9, 1.7);
    for (int s : {-1, 1})
      box(p + V{s * .025f - .006f, .045, -.03}, {.012, .023, .025}, 4, 1.6);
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
  if (flash > 0)
    for (int i = 0; i < 8; i++) {
      V d = X.roll(i * pi / 4);
      tri({p + Z * .315f, .5, .5}, {p + Z * .32f + d * .041f, .1, 0},
          {p + Z * .45f + d * (i % 2 ? .071f : .145f) + Y * .045f, .8, .8}, 12,
          3);
    }
  viewmodel = false;
}
// Dither the 3D scene to RGB555 before compositing text and indicators.
void scene() {
  renderScene();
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
    }
}
bool session = false;
#include "audio.hpp"
string savePath, notice;
float noticeTime, cool;
bool running = true;
int screen, selection;
void announce(string s) {
  notice = s;
  noticeTime = 3;
  sound(950, .15);
}
void saveGame() {
  ofstream f(savePath, ios::binary);
  f.write("PHRP", 4);
  f.write((char *)&g, sizeof g);
  f.write((char *)&visits.mask, sizeof visits.mask);
  for (int i = 0; i < 10; ++i)
    if (visits.has(i))
      f.write((char *)&visits.rooms[i], sizeof g);
  announce(f ? "CHECKPOINT STORED" : "SAVE FAILED");
}
void menu(int n) {
  pad.stop();
  targeting = {};
  screen = n;
  selection = 0;
  playing = false;
  SDL_SetRelativeMouseMode(SDL_FALSE);
}
void resume() {
  playing = session = true;
  SDL_SetRelativeMouseMode(SDL_TRUE);
}
#include "transfer.hpp"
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
      (string(header, 4) == "PHRP" || string(header, 4) == "PHRO" ||
       string(header, 4) == "PHRN" || string(header, 4) == "PHRM" ||
       string(header, 4) == "PHRL" || string(header, 4) == "PHRK" ||
       string(header, 4) == "PHRJ" || string(header, 4) == "PHRI" ||
       string(header, 4) == "PHRH" || string(header, 4) == "PHRG" ||
       string(header, 4) == "PHRF" || string(header, 4) == "PHRE" ||
       string(header, 4) == "PHRD" || string(header, 4) == "PHRC" ||
       string(header, 4) == "PHRB" || string(header, 4) == "PHRA" ||
       string(header, 4) == "PHR9" || string(header, 4) == "PHR8" ||
       string(header, 4) == "PHR7" || string(header, 4) == "PHR6" ||
       string(header, 4) == "PHR5" || string(header, 4) == "PHR4" ||
       string(header, 4) == "PHR3" || string(header, 4) == "PHR2") &&
      readState(header[3] == 'O'   ? offsetof(State, opened)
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
    if (tmp.transit < 0 || tmp.transit > 6 || tmp.transit == 4 ||
        (tmp.transit == 2 && tmp.level == 3 && !tmp.returning))
      return;
    if (tmp.ride < 0 || tmp.ride > 3 || tmp.weapon < 0 || tmp.weapon >= 3 ||
        tmp.snack < 0 || tmp.snack >= 3)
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
      size_t span = header[3] == 'O'   ? offsetof(State, opened)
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
    for (auto &f : g.prints)
      if (f.life > 0 && (f.side == 0 || f.side == 1) && abs(f.p.x) < 500 &&
          abs(f.p.z) < 500 && isfinite(f.angle))
        stampSnow(f.p, f.angle, f.side, false);
    if (header[3] < 'O')
      g.outfit.guns = 7;
    for (int i = 0; i < 5; i++)
      if (!g.outfit.has(i, g.outfit.worn[i]))
        g.outfit.worn[i] = 0;
    if (g.level == 2 && !g.brood.members[0].age)
      g.brood.members[0].p = tankAt(0) + Y * 1.68f;
    for (auto &d : drops)
      d = {};
    drawTime = jumpBuffer = 0;
    reloadTime = kick = hurt = cool = flash = 0;
    resume();
    announce("CHECKPOINT RESTORED");
  } else
    announce("NO CHECKPOINT");
}
void equip(int next) {
  next = (next + 3) % 3;
  if (next == g.weapon)
    return;
  g.loaded[g.weapon] = g.ammo;
  g.stock[g.weapon] = g.reserve;
  g.outfit.guns |= 1u << next;
  g.weapon = next;
  g.ammo = g.loaded[next];
  g.reserve = g.stock[next];
  reloadTime = flash = kick = 0;
  drawTime = .21f;
  sound(445, .14, .6);
}
void cycleWeapon(int direction) {
  for (int j = 1; j <= 3; j++) {
    int i = (g.weapon + direction * j + 6) % 3;
    if (g.outfit.guns & (1 << i)) {
      equip(i);
      return;
    }
  }
}
void impact(Hit, int overrideDamage = 0);
void reload() {
  if (g.reserve && g.ammo < guns[g.weapon].capacity && !reloadTime) {
    reloadTime = guns[g.weapon].reload;
    sound(410, .15, .55);
  }
}
#include "cargo_actions.hpp"
#include "patrol.hpp"
void fire() {
  if (braced && crouch)
    return;
  if (target.target && !clearShot(target.p)) {
    announce("MUZZLE BLOCKED");
    return;
  }
  if (heldCargo >= 0) {
    pushCargo(heldCargo, cameraAxis * 86,
              positionOf(g.freightRoom.cargo[heldCargo].p));
    heldCargo = -1;
    cool = .48f;
    sound(90, .19, .45);
    return;
  }
  if (cool > 0 || reloadTime || drawTime > 0)
    return;
  if (!g.ammo) {
    reload();
    cool = .3;
    sound(200, .045);
    return;
  }
  --g.ammo;
  pad.pulse(g.weapon);
  g.alarm = 3;
  hear(g.p, 23);
  g.fear = 1;
  const auto &gun = guns[g.weapon];
  cool = gun.cycle;
  flash = .054f;
  kick = gun.recoil;
  sound(gun.frequency,
        g.weapon == 2   ? .42f
        : g.weapon == 1 ? .11f
                        : .21f,
        .68f);
  // Separate breech, shell and room return. Delays run on the mixer clock.
  sound(2370, .038, .65, .16, .58, .023);
  sound(g.weapon == 2 ? 486 : 1780, .086, .28, .55, .39,
        g.weapon == 2 ? .31f : .17f);
  if (!outside(g.p)) {
    sound(gun.frequency * .72f, .27, .78, -.45, .56,
          atrium(g.p) ? .11f : .052f);
    sound(103, .32, .54, .44, .33, atrium(g.p) ? .18f : .085f);
  }
  for (int i = 0; i < gun.pellets; i++)
    impact(pellets[i]);
}
float ground(V);
#include "lab_actions.hpp"
void impact(Hit hit, int overrideDamage) {
  if (g.cave.active) {
    auto &c = g.cave;
    if (hit.target != 803 || c.retreat > 0 || c.cleared ||
        hollow::shelf(g.p.z) != c.phase)
      return;
    c.hp -= overrideDamage ? overrideDamage : guns[g.weapon].damage;
    c.flash = .11f;
    spray(hit.p, (hit.p - cam).unit(), 12, 2, false);
    if (c.hp <= 0) {
      targeting = {};
      c.beat = 0;
      projectiles[18] = {};
      if (c.phase == 3) {
        c.cleared = true;
        c.hp = 0;
        saveGame();
        announce("BLACK ICE   /   EXIT UNSEALED");
      } else {
        c.from = c.beast;
        ++c.phase;
        c.retreat = 4;
        c.hp = 140;
        g.reserve += guns[g.weapon].capacity;
        announce("FOLLOW THE YETI   /   USE AXES AT ICE WALL");
      }
    }
    return;
  }
  if (hit.target >= 820 && hit.target < 826) {
    unsigned mask = 1u << (hit.target - 820);
    if (!(g.smashed & mask)) {
      g.smashed |= mask;
      fixtureBurst(hit.p, hit.n, false);
      waterSound(5);
      g.alarm = 2;
    }
    return;
  }
  if (hit.target >= 800 && hit.target < 804) {
    int slot = hit.target - 800;
    auto e = encounter(slot);
    auto &s = g.units[slot];
    if (!e || s.damage >= e->hp)
      return;
    s.damage += overrideDamage ? overrideDamage : guns[g.weapon].damage;
    s.flash = .11f;
    if (aquatic(e->frame) || e->frame == Beast || e->frame == Trap)
      spray(hit.p, (hit.p - cam).unit(), 17, 2, true);
    else
      fixtureBurst(hit.p, hit.n, true);
    soundAt(hit.p, s.damage >= e->hp ? 76 : 427, .31, .59);
    if (s.damage >= e->hp) {
      if (targeting.selected == Targeting::extra + slot)
        targeting.selected = -1;
      announce(string(e->name) + "   /   CLEAR");
      if (e->speed > 0 && !aquatic(e->frame) && e->frame != Beast &&
          ((g.level * 5 + slot * 7 + int(s.phase)) % 3 != 0)) {
        if (!s.ready) {
          s.base = originOf(*e);
          s.ready = true;
        }
        g.ammoDrops |= 1u << slot;
      }
      ++g.credits;
    }
    return;
  }
  if (hit.target >= 740 && hit.target <= 742) {
    if (!jamming())
      return;
    int i = hit.target - 740;
    fixtureBurst(hit.p, hit.n, true);
    if (i == 2 || sentryDamage(i) >= 60) {
      soundAt(hit.p, 860, .15, .33, 2);
      return;
    }
    int amount = min(60 - sentryDamage(i), guns[g.weapon].damage);
    g.loot += amount << (8 * i);
    soundAt(hit.p, 227, .23, .58, 3);
    if (sentryDamage(i) >= 60) {
      sound(61, .73, .71, 0, 2.2);
      pad.pulse(2);
      announce(jamming() ? "FAN LOST   /   FIRE RATE UP"
                         : "SIGNAL CLEAR   /   REACH THE MAST");
      if (!jamming()) {
        for (int n = 0; n < 6; n++)
          fixtureBurst(interceptor() + X * (n * .39f - 1), Y, true);
        projectiles[5] = projectiles[6] = {};
      }
    }
    return;
  }

  if (hit.target >= 720 && hit.target < 724) {
    int i = hit.target - 720;
    auto &inj = g.injury[i];
    inj.flinch = 1;
    if (g.weapon == 2 || ++g.shieldHits[i] >= 3)
      inj.arm = true;
    fixtureBurst(hit.p, hit.n, true);
    soundAt(hit.p, 480, .24, .6, 2.1f);
    return;
  }
  if (hit.target == 710) {
    g.alarm = 4;
    return;
  }
  if (labHit(hit))
    return;
  auto [object, t, p, n] = hit;
  if (object == 600 || object == 601) {
    int slot = object - 600;
    bool &dark = slot ? g.roofDark : g.blackout;
    if (!dark) {
      dark = true;
      auto panel = displayPanel(slot);
      V relative = p - panel.origin;
      g.glassHit[slot].x = clamp(int(relative.x * 127 / panel.width), 0, 127);
      g.glassHit[slot].y =
          clamp(int((1 - relative.y / panel.height) * 127), 0, 127);
      fixtureBurst(p, n, true);
      soundAt(p, 230, .23, .8);
    }
    return;
  }
  if (object == 240 || object == 241) {
    int i = object - 240;
    if (g.level >= 4 && sentryDamage(i) < 60) {
      g.loot += (overrideDamage > 0 ? overrideDamage : guns[g.weapon].damage)
                << (8 * i);
      fixtureBurst(p, n, true);
      soundAt(p, 418, .21, .7);
      if (sentryDamage(i) >= 60)
        announce("SENTRY OFFLINE");
    }
    return;
  }
  if (object >= 400 && object < 400 + freight::count) {
    pushCargo(object - 400, (p - cam).unit() * (g.weapon == 2 ? 4.f : 18.f), p);
    sound(121, .12, .5);
    return;
  }
  if (object >= 300 && object < 364) {
    int slot = object - 300;
    if (!g.fixtures[slot]) {
      g.fixtures[slot] = true;
      g.breaches[slot] = p;
      fixtureBurst(p, n, slot >= 54);
      sound(slot >= 54 ? 350 : 1330, .38f, .81f);
      announce(slot >= 54 ? "LIGHT OFFLINE" : "BREACH   /   COLD AIR");
    }
    return;
  }
  if (object >= 50 && object < 55) {
    g.leaks[object - 50] = 9;
    sound(1800, .52, .97f);
    announce("PRESSURE LOSS");
  }
  if (object == 41 || object == 42) {
    g.broken |= 1 << (object - 41);
    sound(720, .28, .86);
    announce("CONTACTS BLOWN  /  MANUAL OVERRIDE");
    return;
  }
  if (object >= 100 && object < 228) {
    if (role((object - 100) / 32) == 2) {
      g.fear = 2;
      announce("HOLD FIRE   /   LAB CREW");
      return;
    }
    int index = (object - 100) / 32, joint = (object - 100) % 32;
    auto &e = g.guards[index];
    auto &inj = g.injury[index];
    bool head = joint == 5, leg = (joint >= 10 && joint <= 13) || joint >= 18,
         arm = joint >= 6 && !leg;
    inj.marks[inj.count++ % 24] = {bones[index][joint].local(p), joint,
                                   g.weapon};
    bool alive = e.hp > 0;
    int damage = overrideDamage ? overrideDamage : guns[g.weapon].damage;
    if (alive) {
      e.hp -= head ? 999 : (arm || leg) ? damage * 2 / 3 : damage;
      inj.flinch = 1;
      inj.limp |= leg;
      inj.arm |= arm;
      if (e.hp <= 0)
        g.bills[index] = 1 + (g.level + index) % 3;
      if (e.hp <= 0)
        announce(head               ? "HEADSHOT"
                 : role(index) == 1 ? "CONTACT DOWN"
                                    : "WARDEN DOWN");
    }
    if (e.hp <= 0) {
      if (targeting.selected == index)
        targeting.selected = -1;
      if (alive)
        g.finish[index] = {0,     head ? .16f : leg ? .39f : arm ? .24f : .31f,
                           joint, g.weapon,
                           p,     (p - cam).unit()};
      else if (!g.finish[index].duration)
        impulse(index, p, (p - cam).unit(), g.weapon);
    }
    float power = (head         ? 1.45f
                   : leg || arm ? .72f
                                : 1.f) *
                  (g.weapon == 1   ? .72f
                   : g.weapon == 2 ? 1.16f
                                   : 1.f);
    spray(p, (p - cam).unit(), int((g.weapon == 2 ? 16 : 36) * power),
          power * 2.4f, false);
    soundAt(p, head ? 278 : 162, .19, .72, 1.35);
    V floorPoint = e.p + V{(p.x - e.p.x) * 1.4f, 0, (p.z - e.p.z) * 1.4f};
    floorPoint.y = ground(floorPoint) + .014f;
    g.stains[g.stainCount++ % 48] = {floorPoint, .54f * power,
                                     (head || g.weapon == 2 ? 47 : 46) + 0};
    return;
  }
  if ((object >= 11 && object <= 13) || (object >= 21 && object <= 23)) {
    int zone = object % 10 - 1;
    g.damage |= 1 << (zone + (object >= 20 ? 3 : 0));
    announce(zone == 0   ? "CRT SHATTERED"
             : zone == 1 ? "KEYS JAMMED"
                         : "BREAKER TRIPPED");
    sound(240, .15, .88);
    return;
  }
  if (object != 99 && n.len() > .1f) {
    if (t == 54 || t == 22 || t == 5 || t == 7)
      soundAt(p, 755 + g.weapon * 85, .27, .35, .72);
    else if (t <= 3)
      soundAt(p, 178, .105, .86, .8);
    g.hits[g.holes++ % 256] = {p - doorOffset(object), n, t < 4 ? 0 : 9,
                               object};
  }
}
void arcCaster() {
  if (g.arcDelay > 0 || cool > 0 || reloadTime || handTime || cut || g.ride ||
      g.transit || heldCargo >= 0 || (braced && crouch))
    return;
  arcs = 0;
  V from = cam;
  int usedMask = 0;
  for (int link = 0; link < 3; link++) {
    int pick = -1;
    float best = link ? 5.5f : 18.f;
    for (int i = 0; i < Targeting::count; i++) {
      if ((usedMask & (1 << i)) || !targeting.seen[i] || !targeting.hostile(i))
        continue;
      V end = targeting.center(i), d = end - from;
      if (d.len() >= best || (!link && d.unit().dot(cameraAxis) < .945f))
        continue;
      if (link ? !lineClear(from - Y * 1.24f, end - Y * 1.24f)
               : !clearShot(end))
        continue;
      best = d.len();
      pick = i;
    }
    if (pick < 0)
      break;
    from = discharge[arcs++] = targeting.center(pick);
    usedMask |= 1 << pick;
    if (pick >= Targeting::extra) {
      impact({800 + pick - Targeting::extra, 0, from, Y}, 48 - 8 * link);
      continue;
    }
    if (pick >= Targeting::machines) {
      impact(
          {(g.level == 3 ? 740 : 240) + pick - Targeting::machines, 0, from, Y},
          48 - 8 * link);
      continue;
    }
    if (pick >= 4) {
      impact({510 + pick - 4, 0, from, Y}, 48 - 8 * link);
      continue;
    }
    impact({102 + 32 * pick, 0, from, Y}, 48 - 8 * link);
    g.guards[pick].delay = max(1.65f, g.guards[pick].delay);
  }
  if (!arcs) {
    announce("ARC   /   NO LOCK");
    return;
  }
  g.arcDelay = 5;
  cool = .35f;
  g.alarm = 3;
  hear(g.p, 20);
  pad.pulse(2);
  sound(1240, .23, .44);
  sound(91, .33, .4);
}
bool nearLift(V p) { return p.z >= 32 && p.z <= 36 && abs(p.x) < 1.8; }
float obstacleTop(V p) {
  if (inCinema(p) || brewHall(p))
    return venueTop(p);
  float top = terraceTop(p);
  if (atrium(p))
    top = max(top, fountainTop(p));
  for (int i = 0; i < tankCount(); ++i) {
    V d = p - tankAt(i);
    if (g.brood.members[i].age && d.x * d.x + d.z * d.z < 2.25f)
      top = max(top, tankAt(i).y + .41f);
  }
  if (g.level) {
    V d = p - workbench();
    if (abs(d.x) < 1.23f && abs(d.z) < .59f)
      top = max(top, workbench().y + (d.x < .45f ? 1.5f : .95f));
    for (auto o : mission().props)
      if (hypot(p.x - o.x, p.z - o.z) < o.r + .35f)
        top = max(top, section(o.z).y + o.h);
  }
  if (!g.level)
    for (V a : dockCrates)
      if (p.x > a.x - .3f && p.x < a.x + 1.8f && p.z > a.z - .3f &&
          p.z < a.z + 1.8f)
        top = max(top, a.y + 1.5f);
  for (auto &b : islands)
    if (b.level == g.level && abs(p.z - b.z) < b.zhalf + .29f &&
        abs(p.x - anchor(b).x) < b.x + .29f)
      top = max(top, anchor(b).y + b.height);
  return top;
}
float ground(V p) {
  if (g.cave.active)
    return hollow::rise * hollow::shelf(p.z);
  float hDeck = raisedFloor(p);
  if (hDeck > -50 && p.y >= hDeck - .21f)
    return hDeck;
  if (inCinema(p) || brewHall(p)) {
    float h = venueTop(p);
    if (h > -50 && p.y >= h - .24f)
      return h;
    return inCinema(p) ? 18 : -10;
  }
  if (bath(p) || shallows(p))
    return deckHeight(p);
  float h = obstacleTop(p);
  if (h > -50 && p.y >= h - .24f)
    return h;
  if (atrium(p))
    return mallFloor(p);
  if (g.level)
    return section(p.z).y;
  if (p.z >= 36)
    return 7;
  if (p.z >= 32)
    return g.lift;
  if (p.z >= 20)
    return 3;
  if (p.x >= -6 && p.x <= 0 && p.z > 8)
    return (p.z - 8) * .25f;
  return 0;
}
bool valid(V p) {
  if (g.cave.active)
    return hollow::walk(p);
  if (slabBlocks(p))
    return false;
  if (customs(p))
    return insideCustoms(p);
  if (inCinema(p))
    return cinemaWalk(p);
  if (brewHall(p))
    return brewWalk(p);
  if (bath(p))
    return bathValid(p);
  if (shallows(p))
    return true;
  if (g.level == 5) {
    for (V tree : trees)
      if (p.y < 16 && hypot(p.x - tree.x, p.z - tree.z) < 1.08f)
        return false;
    if (p.x >= 13.48f && p.z >= 95 && p.z <= 115)
      return eastFloor(p);
    if (g.ruptured && p.x >= -14 && p.z > 103.62f && p.z < 106.38f)
      return false;
    if (p.x < -11.35f && p.z > 73 && p.z < 77 && p.y < 16)
      return false;
  }
  if (atrium(p) && mallBlocked(p))
    return false;
  V d = p - kiosk();
  if (abs(d.x) < 1 && d.z > -.3f && d.z < 1.1f)
    return false;
  if (blockedIsland(p))
    return false;
  for (int i = 0; i < tankCount(); ++i) {
    V a = tankAt(i);
    V d = p - a;
    if (abs(abs(d.x) - 1.14f) < .24f && abs(d.z) < .24f)
      return false;
    if (d.x * d.x + d.z * d.z < 2.25f &&
        (!g.brood.members[i].age || p.y < a.y + .4f))
      return false;
  }
  if (flankValid(p))
    return true;
  if ((g.level && p.z < .5f) || (g.level != 3 && p.z > threshold().z - .5f))
    return passageValid(p);
  if (g.level >= 4)
    for (int i : {0, 1}) {
      V d = mount(i) - p;
      if (d.x * d.x + d.z * d.z < .42f)
        return false;
    }
  if (annexCollision(p))
    return true;
  if (g.level)
    return routeValid(p);
  if (p.x < -6.33f && p.z >= 20 && p.z < 32)
    return freightAccess(p);
  if (abs(p.x) > 6.34 || blockedDock(p) || p.z > 49 || ground(p) > p.y + .18f)
    return false;
  if (p.z >= 32 && p.z < 36 && abs(p.x) > 1.72)
    return false;
  for (V q : {panel, exitPort, gateSwitch, feeder})
    if (abs(p.x - q.x) < .82 && abs(p.z - q.z - .3) < .78)
      return false;
  for (int i = 0; i < 5; i++)
    if ((V{3.5f + i % 2 * 1.7f, 0, 5 + i * 2.7f} - V{p.x, 0, p.z}).len() < 1.03)
      return false;
  return true;
}
#include "traversal.hpp"
string prompt() {
  if (g.grip.mode == 4)
    return "MOVE UP   /   ICE AXES";
  if (g.grip.mode == 1)
    return "E   /   RELEASE     MOVE TO CLIMB";
  if (g.grip.mode == 2)
    return pad.active ? "E   /   DROP     JUMP TO PULL UP"
                      : "SPACE   /   PULL UP     E   /   DROP";
  if (g.grip.mode)
    return "";
  if (g.sip > 0 || g.dropTime > 0 || handTime > 0 || cut > 0 || hacking)
    return "";
  if (g.ride)
    return "";
  Ladder ladder;
  int cabinetId = cabinetNear();
  if (cabinetId >= 0)
    return (g.opened >> cabinetId & 1) ? "E   /   CLOSE LOCKER"
           : cabinetId                 ? "E   /   PANTS   BOOTS   PACKS"
                                       : "E   /   HEADWEAR   JACKETS";
  if (g.cave.active)
    return hollow::exitNear() ? "E   /   LEAVE BLACK ICE"
           : iceWall()        ? "E   /   PLANT ICE AXES"
                              : "";
  if (upPanel())
    return "E   /   LIFT UP";
  if (returnPanel())
    return "E   /   DOWN TO PREVIOUS FLOOR";
  if (ladderNear(ladder))
    return "E   /   CLIMB LADDER";
  if (lineControl())
    return g.survey[4] & lineStopped ? "E   /   START FILLER"
                                     : "E   /   STOP FILLER";
  if (atWinch())
    return g.bridge == 0  ? "E   /   EXTEND SKYBRIDGE"
           : g.bridge < 1 ? "BRIDGE IN MOTION"
                          : "SKYBRIDGE OPEN";
  if (atBooth())
    return g.relayLive ? "NEWS FEED CONNECTED" : "E   /   PATCH CINEMA FEED";
  if (startLane() >= 0)
    return "E   /   RIDE FLUME";
  if (tankCount() && target.target >= 500 && target.target < 500 + tankCount())
    return "SHOOT GLASS   /   LIVE SPECIMEN";
  if (guideNear())
    return "E   /   ASK THE SHAMAN";
  if (atDeli())
    return "E   /   DELI LUNCH   2 DOLLARS";
  if (int i = neighbour(); i >= 0)
    return string("E   /   TALK   ") + people[i].name;
  if (handset())
    return string("E   /   CALL   ") + tenants[g.level].name;
  if (shopping() || counter() >= 0)
    return remainingStock() ? string("E  /  ") + goods[product()] +
                                  "   $1   CASH " + to_string(g.credits) +
                                  "   LEFT " + to_string(remainingStock())
                            : "SOLD OUT";
  if (lockerNear())
    return "E   /   OPEN GEAR VAULT";
  if (cacheNear())
    return "E   /   READ FIELD LOG";
  if (g.transit == 6 && (g.p - goal()).len() < 2.4f)
    return "E   /   EVACUATE";
  if (g.transit && g.transit != 1)
    return "";
  if (heldCargo >= 0)
    return "E   /   RELEASE";
  if (canTakeCargo())
    return "E   /   LIFT CARGO";
  if (canResupply())
    return "E   /   RESUPPLY";
  if (nearSpeaker())
    return "E   /   PING REMOTE PA";
  if (nearPanel() && !used())
    return string("E   /   ") + room().action;
  int loot = nearbyGun();
  if (loot >= 0)
    return string("E   /   TAKE ") + guns[gunType(loot)].name;
  if (g.level) {
    if (needsPanel() || g.transit == 1 || (g.p - goal()).len() > 2.4f)
      return "";
    if (jamming())
      return alternativeFeed() ? "E   /   ROUTE VIA CINEMA"
                               : "E   /   RESUPPLY   /   SHOOT BOTH FANS";
    return !g.step       ? "E   /   TALK"
           : g.step == 1 ? "E   /   INJECT CODE"
                         : "E   /   LINK";
  }

  if (!g.open && (g.p - gateSwitch).len() < 2)
    return g.broken & 1 ? "E   /   CRANK SHUTTER" : "E   /   OPEN BAY 07";
  if (!g.feed && (g.p - feeder).len() < 2)
    return g.broken & 2 ? "E   /   BRIDGE FEED" : "E   /   CONNECT FEED";
  if (!g.feed && (g.p - panel).len() < 2)
    return "E   /   DIAGNOSE";
  if ((g.p - panel).len() < 2 && g.stage == 0)
    return (g.damage & 7) ? "E   /   BYPASS RELAY" : "E   /   RESTORE POWER";
  if (nearLift(g.p) && abs(g.p.y - g.lift) < .1f &&
      (g.stage == 1 || g.stage == 3))
    return g.stage == 1 ? "E   /   LIFT UP" : "E   /   LIFT DOWN";
  if (!g.transit && (g.p - exitPort).len() < 2 && g.stage == 3)
    return g.damage & 56 ? "E   /   PATCH SIGNAL" : "E   /   TRANSMIT";
  return "";
}

void use() {
  if (prompt().empty())
    return;
  if (!g.open) {
    g.open = 1;
    sound(88, 1.6, .35);
    announce("BAY 07   /   CLEAR TO ENTER");
    return;
  }
  if (!g.feed) {
    if ((g.p - feeder).len() >= 2) {
      announce("FEED OFFLINE  /  CHECK TANK ROW");
      return;
    }
    g.feed = 1;
    saveGame();
    announce("FEED CONNECTED");
    return;
  }
  if (!g.stage) {
    g.stage = 1;
    saveGame();
    announce("POWER ONLINE   /   LIFT ENABLED");
  } else if (nearLift(g.p)) {
    g.descending = g.stage == 3;
    g.stage = 2;
    sound(95, .5, .18);
  } else {
    beginTransfer();
  }
}
#include "community.hpp"
#include "actions.hpp"
namespace field {
void survey();
}
void snackTick(float dt) {
  if (g.dropTime > 0) {
    g.dropTime = max(0.f, g.dropTime - dt);
    if (!g.dropTime) {
      ++g.bag[g.snack];
      announce(string(goods[g.snack]) + "   /   IN BAG");
    }
  }
  if (g.sip > 0) {
    float before = g.sip;
    g.sip = max(0.f, g.sip - dt);
    if (before > 1.7f && g.sip <= 1.7f)
      sound(1260, .085, .42);
    if (before > .85f && g.sip <= .85f) {
      sound(g.snack == 2 ? 385 : 146, .24, .48);
      g.hp = min(100, g.hp + (g.snack == 2 ? 45 : g.snack ? 25 : 20));
      g.cold = g.snack == 1 ? 0 : max(0.f, g.cold - .3f);
    }
  }
}
void rideTick(float dt) {
  int lane = g.ride - 1;
  g.rideTime += dt;
  float t = min(1.f, g.rideTime / (lane == 2 ? 2.10f : 2.75f));
  t = t * (.35f + .65f * t);
  g.p = chutePath(lane, t);
  g.vy = 0;
  V dir = chutePath(lane, t + .01f) - g.p;
  g.angle = atan2(dir.x, dir.z);
  g.look = -.32f - .18f * sin(pi * t);
  if (t >= 1) {
    g.ride = 0;
    g.vy = -4;
    g.look = 0;
    waterSound(4);
  }
}
float ledgeGrace = 0;
void followSlope(bool planted, bool wet) {
  if (!planted || wet)
    return;
  float drop = g.p.y - ground(g.p);
  if (drop > 0 && drop <= .21f)
    g.p.y -= drop;
}
void walkAxis(V d) {
  V q = g.p + d;
  if (inFreight() && d.dot(d) > 0 && bumpCargo(q, d))
    return;
  if (!g.level && g.lift > 3 && nearLift(g.p) && q.z < 32)
    return;
  if (valid(q) && fitsLanding(q)) {
    g.p = q;
    return;
  }
  // Catch the last few centimetres only on a rising jump into a usable top.
  float h = g.cave.active ? ground(q) : max(obstacleTop(q), raisedFloor(q));
  if (!g.cave.active || hollow::shelf(q.z) <= g.cave.phase)
    tryLedge(d, h);
  if (g.vy > 0 && h > q.y && h - q.y < .35f && d.dot(d) > 0) {
    q.y = h;
    if (valid(q)) {
      g.p = q;
      g.vy = 0;
      sound(101, .14, .7);
    }
  }
}
void incoming(V source) {
  V d = source - g.p;
  hitBearing = atan2(d.x, d.z);
  hurt = 1;
}
#include "unit_ai.hpp"
#include "hollow_ai.hpp"
void update(float dt) {
  alpine::tick(dt);
  for (int i = 0; i < 4; i++)
    if ((g.ammoDrops >> i & 1) && (g.p - g.units[i].base).len() < 1.36f) {
      g.ammoDrops &= ~(1u << i);
      g.reserve += guns[g.weapon].capacity;
      sound(632, .132, .24);
      announce("SALVAGE   /   " + string(guns[g.weapon].name) + " AMMO");
    }
  for (int j : {0, 1})
    g.hatches[j] +=
        clamp(float(g.opened >> j & 1) - g.hatches[j], -dt * 3, dt * 3);
  slideRest = max(0.f, slideRest - dt);
  newsTime = max(0.f, newsTime - dt);
  if (slideLeft > 0) {
    slideLeft = max(0.f, slideLeft - dt);
    if (!slideLeft)
      crouch = false;
  }
  if (!(g.survey[g.level] & tapeFlag) && (g.p - tapeSite()).len() < .88f) {
    g.survey[g.level] |= tapeFlag;
    newsTime = 5.5f;
    g.reserve += guns[g.weapon].capacity;
    sound(1540, .13, .12);
    sound(470, .38, .3);
    pad.pulse(0);
  }

  if (g.level == 5 && g.bridge > 0 && g.bridge < 1) {
    g.bridge = min(1.f, g.bridge + dt * .37f);
    if (g.bridge == 1) {
      soundAt({-10, 18, 81}, 180, .35, .65);
      announce("SKYBRIDGE OPEN");
    }
  }
  g.arcDelay = max(0.f, g.arcDelay - dt);
  if (g.ride) {
    rideTick(dt);
    return;
  }
  if (!g.level && !(g.loot & cacheMask) && g.p.y >= 2.96f &&
      (g.p - dockCache).len() < 1.06f) {
    g.loot |= cacheMask;
    g.reserve += guns[g.weapon].capacity;
    g.credits += 3;
    announce("DOCK CACHE   /   AMMO AND 3 DOLLARS");
  }
  communityTick(dt);
  snackTick(dt);
  transferTick(dt);
  field::survey();
  updateFreight(dt);
  scatter(dt);
  if (g.callTime > 0) {
    float old = g.callTime;
    g.callTime = max(0.f, g.callTime - dt);
    if (old > 8 && g.callTime <= 8) {
      hear(speaker(), 28);
      soundAt(speaker(), 833, .45, .15, 4);
    }
  }
  labTick(dt);
  if (g.level >= 4 && !(g.loot & supplyBit) && (g.p - supply()).len() < 1.35f) {
    g.loot |= supplyBit;
    g.hp = min(100, g.hp + 20);
    g.reserve += guns[g.weapon].capacity;
    announce(string(spur().label) + "   /   RESUPPLIED");
  }
  if (!jamming() || g.p.z < 84 || g.p.z > 96)
    salvo = 0;
  else {
    float period =
        sentryDamage(0) >= 60 || sentryDamage(1) >= 60 ? 1.69f : 2.48f;
    salvo += dt;
    if (salvo >= period - .58f && salvo - dt < period - .58f)
      soundAt(interceptor(), 1180, .42, .12, 3.6);
    if (salvo >= period) {
      salvo = 0;
      for (int i : {0, 1})
        if (sentryDamage(i) < 60) {
          V source = turbine(i) - Y * .56f;
          projectiles[5 + i] = {source, (g.p + Y * 1.2f - source).unit() * 6.4f,
                                2.4f, 0xff57f4ff};
          soundAt(source, 139, .34, .56, 3.2);
        }
    }
  }
  if (g.level >= 4 && !hacking)
    for (int i : {0, 1}) {
      V foot = securityHub(i);
      foot.y = ground(mount(i));
      V d = g.p - foot;
      bool sees = !hiddenFrom(foot) && sentryDamage(i) < 60 && d.len() < 15 &&
                  !inRoom(g.p);
      for (int k = 2; sees && k < 24; k++) {
        V p = foot + d * (k / 24.f);
        p.y = ground(p);
        if ((p - foot).len() > .73f && !valid(p))
          sees = false;
      }
      if (!sees) {
        charge[i] = 0;
        continue;
      }
      float last = charge[i];
      charge[i] += dt;
      if (last < 1 && charge[i] >= 1)
        soundAt(foot, 1250, .35, 0, 2);
      if (charge[i] > 2.1f) {
        soundAt(foot, 173, .27, .68, 2);
        charge[i] = 0;
        if (i) {
          V origin = securityHub(i);
          projectiles[4] = {origin, (g.p + Y * 1.21f - origin).unit() * 8.4f,
                            2.f, 0xff57f4ff};
          continue;
        }
        incoming(foot);
        pad.pulse(3);
        g.hp -= 8;
        if (g.hp <= 0) {
          session = false;
          menu(4);
          return;
        }
      }
    }
  if (g.cave.active)
    beastTick(dt);
  else
    unitTick(dt);
  if (g.hp <= 0)
    return;
  for (auto &p : projectiles)
    if (p.age > 0) {
      p.age -= dt;
      p.p = p.p + p.v * dt;
      V feet = p.p;
      if (slabBlocks(feet)) {
        p.age = 0;
        continue;
      }
      if (&p < &projectiles[7])
        feet.y = ground(feet);
      if (!valid(feet) &&
          (&p != &projectiles[4] || (feet - mount(1)).len() > .75f)) {
        p.age = 0;
        continue;
      }
      if ((p.p - g.p - Y * (crouch ? .65f : 1.23f)).len() < .54f) {
        p.age = 0;
        incoming(g.p - p.v);
        g.hp -= 12;
        pad.pulse(3);
        sound(175, .32, .86);
        if (g.hp <= 0) {
          session = false;
          menu(4);
          return;
        }
      }
    }
  g.fear = max(0.f, g.fear - dt);
  g.alarm = max(0.f, g.alarm - dt);
  survival(dt);
  if (hacking || cut > 0)
    return;
  drawTime = max(0.f, drawTime - dt);
  jumpBuffer = max(0.f, jumpBuffer - dt);
  for (auto &d : drops)
    if (d.age > 0) {
      d.age -= dt;
      d.v.y -= 8 * dt;
      d.p = d.p + d.v * dt;
    }

  for (float &t : g.leaks)
    t = max(0.f, t - dt);
  if (g.open)
    g.shutter = min(4.f, g.shutter + 2 * dt);
  const auto *k = SDL_GetKeyboardState(nullptr);
  auto down = [&](SDL_Scancode s) { return int(k[s]); };
  auto move = pad.move(), look = pad.look();
  bool aim = pad.axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT) > .3f ||
             down(SDL_SCANCODE_LCTRL);
  zoom += clamp(float(aim) - zoom, -dt * 7, dt * 7);
  float turn = dt * (1 - zoom * .55f) * (.85f + pad.sensitivity * .46f);
  if (!targeting.track(!g.grip.mode &&
                           pad.axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT) > .3f,
                       look, dt)) {
    g.angle += look.x * turn;
    g.look = clamp(g.look - look.y * turn * .75f, -1.48f, 1.48f);
  }
  V dir{move.x + down(SDL_SCANCODE_D) - down(SDL_SCANCODE_A), 0,
        -move.y + down(SDL_SCANCODE_W) - down(SDL_SCANCODE_S)};
  if (dir.len() > 1)
    dir = dir.unit();
  bool sprint =
      k[SDL_SCANCODE_LSHIFT] || pad.held(SDL_CONTROLLER_BUTTON_LEFTSTICK);
  if (g.grip.mode) {
    gripTick(dir.z, dt, dir.x);
  } else {
    if (slideRequest) {
      slideRequest = false;
      if (!slideRest && !braced && !immersed(g.p) && !g.transit &&
          g.stage != 2 && abs(g.vy) < .01f && heldCargo < 0 &&
          dir.len() > .2f) {
        slideAxis = dir.unit().yaw(g.angle);
        slideLeft = .46f;
        slideRest = 1.35f;
        crouch = true;
        sound(138, .44, .91, 0, 1.6);
        sound(74, .24, .24);
      }
    }
    V motion = dir.yaw(g.angle) * (dt * (crouch   ? 2
                                         : aim    ? 2.7f
                                         : sprint ? 6
                                                  : 4));
    if (slideLeft > 0) {
      if (jumpBuffer || immersed(g.p)) {
        slideLeft = 0;
        crouch = false;
      } else
        motion = slideAxis * (dt * (3.2f + 13 * slideLeft));
    }
    if (braced) {
      float push = motion.dot(rail);
      if (push < -.6f * dt || jumpBuffer > 0 || !lowWall(g.p + rail * .14f))
        detachCover();
      else {
        crouch = !aim;
        motion = motion - rail * push;
        if (!lowWall(g.p + motion + rail * .14f))
          motion = {};
      }
    }
    if (g.stage == 2) {
      float delta = g.descending ? max(3 - g.lift, -dt * 1.5f)
                                 : min(7 - g.lift, dt * 1.5f);
      g.lift += delta;
      g.p.y += delta;
      motion = {};
      if (g.descending && g.lift <= 3) {
        g.descending = false;
        g.stage = 1;
        saveGame();
        announce("RECEIVING   /   LOWER LANDING");
      } else if (g.lift >= 7) {
        g.stage = 3;
        saveGame();
        announce("ROOFTOP   /   SIGNAL LOCKED");
      }
    }
    V stepStart = g.p;
    bool planted = abs(g.vy) < .001f && abs(ground(g.p) - g.p.y) < .011f;
    motion.z += beltSpeed(g.p) * dt;
    bool wet = immersed(g.p);
    if (wet) {
      motion = motion * .56f;
      if (currentPool(g.p))
        motion = motion + currentFlow(g.p) * dt;
      crouch = false;
    }
    for (V d : {X * motion.x, Z * motion.z}) {
      if (g.grip.mode)
        break;
      V q = g.p + d;
      if (wet && !deepWater(q) && !shallows(q)) {
        q.y = 14;
        if (valid(q)) {
          g.p = q;
          g.vy = 0;
        }
      } else
        walkAxis(d);
    }
    if (!g.grip.mode) {
      // Follow a walkable descent without converting each step into free fall.
      followSlope(planted, wet);
      // A short step-off window preserves running jumps at the lip of a ledge.
      if (wet || g.stage == 2 || g.vy > 0)
        ledgeGrace = 0;
      else if (g.p.y <= ground(g.p) + .005f)
        ledgeGrace = .095f;
      else
        ledgeGrace = max(0.f, ledgeGrace - dt);
      if (jumpBuffer > 0 && ledgeGrace > 0 && g.p.y > ground(g.p) + .005f) {
        g.vy = 6.85f;
        ledgeGrace = jumpBuffer = 0;
        crouch = false;
        sound(145, .085, .45);
      }
      g.vy -= 18 * dt;
      g.p.y += g.vy * dt;
      if (g.vy > 0 && !fitsLanding(g.p)) {
        g.p.y = raisedFloor(g.p) - 2.04f;
        g.vy = 0;
      }
      if (g.vy > 0 && g.p.y > 1.55f)
        for (int i = 0; i < tankCount(); ++i) {
          V d = g.p - tankAt(i);
          if (g.brood.members[i].age && d.x * d.x + d.z * d.z < 2.25f &&
              d.y < 3.34f) {
            g.p.y = tankAt(i).y + 1.55f;
            g.vy = 0;
          }
        }
      if (!wet && immersed(g.p))
        waterSound(4);
      if (g.p.y <=
          ground(g.p) + ((deepWater(g.p) || shallows(g.p)) ? .035f : 0.f)) {
        if (g.vy < -6 && !immersed(g.p))
          footfall(outside(g.p), true);
        g.p.y = ground(g.p);
        g.vy = 0;
        float prev = bob;
        V actual = g.p - stepStart;
        actual.y = 0;
        if (actual.len() > .0001f)
          gaitAxis = actual.unit();
        gaitLength = crouch ? .18f : sprint ? .34f : .27f;
        bob += actual.len() * (sprint ? 2.13f : 2.54f);
        stridePose = actual.len() > .001f ? bob : 0;
        if (int(prev / pi) != int(bob / pi)) {
          bool snow = outside(g.p);
          if (immersed(g.p))
            waterSound(4);
          else if (!slideLeft)
            footfall(snow, sprint && !crouch && !aim);
          if (snow) {
            int foot = g.footsteps % 2;
            V pos = g.p + X.yaw(g.angle) * (foot ? .108f : -.108f);
            pos.y = ground(pos) + .021f;
            g.prints[g.footsteps++ % 80] = {pos, g.angle, 1, foot};
            stampSnow(pos, g.angle, foot, sprint);
          }
        }
        if (jumpBuffer > 0 && g.stage != 2) {
          g.vy = immersed(g.p) ? 3.2f : 6.85f;
          ledgeGrace = jumpBuffer = 0;
          crouch = false;
          sound(145, .085, .45);
        }
      }
    }
  }
  for (int i = 0; i < 5; i++)
    if (!g.level && !(g.loot >> i & 1) && (items[i] - g.p).len() < 1) {
      if (i % 2) {
        if (g.hp >= 100)
          continue;
        g.hp = min(100, g.hp + 35);
        announce("MED KIT   +35");
      } else {
        g.reserve += guns[g.weapon].capacity * 3 / 2;
        announce("AMMO   /   " + string(guns[g.weapon].name));
      }
      typing = false;
      handTime = .36f;
      g.loot |= 1 << i;
    }
  if (!g.cave.active) {
    V oldFeet[4];
    for (int i = 0; i < 4; i++)
      oldFeet[i] = g.guards[i].p;
    for (auto &e : g.guards) {
      auto &inj = g.injury[&e - g.guards];
      inj.flinch = max(0.f, inj.flinch - 5 * dt);
      if (e.hp <= 0) {
        int slot = int(&e - g.guards);
        if (g.finish[slot].duration)
          finishTick(slot, dt);
        else if (g.bodies[slot].active)
          stepBody(slot, dt);
        else
          e.fall = min(1.f, e.fall + dt * 2.7f);
        continue;
      }
      int kind = role(&e - g.guards);
      int slot = int(&e - g.guards);
      if (kind == 2) {
        V approach = g.p - e.p;
        faceToward(slot,
                   approach.len() < 3.25f || g.fear > .1f ? heading(approach)
                                                          : 0.f,
                   dt);
        e.phase = 0;
        continue;
      }
      V d = g.p - e.p;
      if (hiddenFrom(e.p))
        continue;
      if (g.level) {
        if (!aware(slot, dt))
          continue;
      } else {
        if (abs(d.y) > 1.8f || d.len() > (g.alarm > 0 ? 22 : 14) ||
            !lineClear(e.p, g.p))
          continue;
      }
      bool special = specialist(int(&e - g.guards));
      bool spitter = special && kind == 1;
      bool marksman = special && kind == 0;
      bool rush = rusher(slot) && !inj.limp && d.len() < 6 && d.len() > 1.1f;
      bool brace = shieldUnit(slot) && !inj.arm;
      if (rush && e.delay > .82f) {
        e.delay -= dt;
        if (e.delay <= .82f)
          soundAt(e.p, 65, .4, .44, 2.4);
        continue;
      }
      if (kind == 1 && d.len() < 9 && e.phase < .001f)
        sound(78, .43f, .53f, -d.unit().dot(X.yaw(g.angle)));
      if (d.len() > (marksman    ? 12.f
                     : spitter   ? 7.f
                     : kind == 1 ? 1.1f
                                 : 3.f)) {
        V pursuit = V{d.x, 0, d.z}.unit();
        // Healthy hunters arc around a target before closing for a bite.
        if (!rush && g.level && kind == 1 && !spitter && !inj.limp &&
            d.len() > 3 && d.len() < 9) {
          V flank = pursuit.yaw(slot % 2 ? .58f : -.58f);
          V probe = e.p + flank * .45f;
          if (valid(probe) && abs(ground(probe) - e.p.y) < .16f)
            pursuit = flank;
        }
        V q =
            e.p + pursuit * (dt * (rush        ? 6.35f
                                   : brace     ? .82f
                                   : inj.limp  ? .55f
                                   : kind == 1 ? (g.level == 2 && used() ? 1.1f
                                                  : d.len() < 4          ? 3.8f
                                                                         : 2.5f)
                                               : 1.3f));
        if (valid(q) && abs(ground(q) - e.p.y) < .08f) {
          e.p = q;
          e.p.y = ground(q);
          e.phase += dt * (kind == 1 ? 10 : 6);
        }
      }
      if (g.level && kind == 0 && !brace && !marksman && !inj.limp &&
          d.len() <= 3 && e.delay > .55f) {
        V side = V{d.z, 0, -d.x}.unit() * (slot % 2 ? 1.f : -1.f);
        V next = e.p + side * (dt * 1.45f);
        if (valid(next) && abs(ground(next) - e.p.y) < .11f) {
          e.p = next;
          e.p.y = ground(next);
          e.phase += dt * 6;
        }
      }
      if (g.level && marksman && !inj.limp && d.len() < 5 && e.delay > .65f) {
        V retreat = e.p - V{d.x, 0, d.z}.unit() * (dt * 1.2f);
        if (valid(retreat) && abs(ground(retreat) - e.p.y) < .08f) {
          e.p = retreat;
          e.p.y = ground(retreat);
          e.phase += dt * 6;
        }
      }
      if (brace && d.len() > 3.3f)
        continue;
      if (kind == 1 && d.len() > (spitter ? 9.f : 1.65f))
        continue;
      if (kind == 0 && e.delay > .42f && e.delay - dt <= .42f) {
        soundAt(e.p + Y * 1.4f, marksman ? 1660 : 802, .18, .18, 3.1);
      }
      if ((e.delay -= dt) <= 0) {
        e.delay = special                     ? 3.2f
                  : inj.arm                   ? 2.8f
                  : kind == 0 && g.level == 5 ? 1.24f
                                              : 1.7f;
        if (spitter) {
          auto origin = e.p + Y * 1.56f;
          projectiles[&e - g.guards] = {origin,
                                        (g.p + Y * 1.23f - origin).unit() * 7.f,
                                        1.52f, 0xffbaff18};
          soundAt(origin, 314, .44, .77);
          continue;
        }
        if (kind == 0 && slideLeft > .07f && slideLeft < .4f) {
          sound(1140, .22, .64, slot % 2 ? .86f : -.86f);
          continue;
        }
        incoming(e.p);
        pad.pulse(3);
        g.hp -= marksman ? 17 : kind == 1 ? 14 : 6;
        sound(110, .18, .66, -d.unit().dot(X.yaw(g.angle)) * .8f);
        if (g.hp <= 0) {
          session = false;
          menu(4);
          return;
        }
      }
    }
    for (int i = 0; i < 4; i++)
      guardMotion[i] = (g.guards[i].p - oldFeet[i]).len() > .0001f
                           ? .07f
                           : max(0.f, guardMotion[i] - dt);
  }
  if (reloadTime > 0 && (reloadTime -= dt) <= 0) {
    int count = min(guns[g.weapon].capacity - g.ammo, g.reserve);
    g.reserve -= count;
    g.ammo += count;
    reloadTime = 0;
    sound(260, .09, .6);
  }
  kick = max(0.f, kick - dt * 7);
  hurt = max(0.f, hurt - dt * 2);
  cool -= dt;
  flash -= dt;
}
constexpr U cream = 0xfff3efd7, cyan = 0xff57f4ff, amber = 0xffffda32,
            ink = 0xff0a171d;
void rect(int x, int y, int w, int h, U c) {
  for (int j = max(0, y); j < min(H, y + h); j++)
    if (x < W && x + w > 0)
      fill(pixels + j * W + max(0, x), pixels + j * W + min(W, x + w), c);
}
#include "glacier.hpp"
void label(int x, int y, string s, float scale, U color = cream,
           float slant = 0) {
  ice::type(x, y, s, max(9, int(scale * 7.55f)), color,
            min(W - x, int(s.size() * scale * 5.65f + 6)));
}
vector<string> choices() {
  if (screen == 1)
    return {"MOUSE   /   " + to_string(sensitivity),
            "STICK   /   " + to_string(pad.sensitivity),
            "VOLUME   /   " + to_string(volume),
            string("VIBRATION  /  ") + (pad.vibration ? "ON" : "OFF"),
            "TOGGLE FULLSCREEN",
            "CONTROLS",
            "BACK"};
  if (screen == 2)
    return {"BACK"};
  if (screen == 3 || screen == 4)
    return {"LOAD GAME", "NEW GAME", "MAIN MENU"};
  vector<string> r = {"CONTINUE", "NEW GAME", "LOAD GAME",
                      "OPTIONS",  "CREDITS",  "QUIT"};
  if (session)
    r.insert(r.begin() + 1, "SAVE GAME");
  return r;
}
SDL_Window *window;
void activate() {
  auto s = choices()[selection];
  sound(620, .06);
  if (s == "CONTINUE" && session)
    resume();
  else if (s == "CONTINUE" || s == "LOAD GAME")
    restore();
  else if (s == "SAVE GAME")
    saveGame();
  else if (s == "NEW GAME") {
    visits.mask = 0;
    targeting = {};
    resetFreight();
    for (auto &p : projectiles)
      p = {};
    detachCover();
    resetManeuver();
    powder::clear();
    g = State{};
    for (auto &d : drops)
      d = {};
    hacking = false;
    handTime = cut = 0;
    jumpBuffer = drawTime = 0;
    crouch = false;
    zoom = 0;
    kick = cool = reloadTime = flash = hurt = 0;
    resume();
    saveGame();
    announce("PLAZA 07   /   PIRATE THE CITY FEED");
  } else if (s == "OPTIONS")
    menu(1);
  else if (s == "QUIT")
    running = false;
  else if (s == "CREDITS" || s == "CONTROLS")
    menu(2);
  else if (s.starts_with("MOUSE"))
    sensitivity = sensitivity % 10 + 1;
  else if (s.starts_with("STICK"))
    pad.sensitivity = pad.sensitivity % 10 + 1;
  else if (s.starts_with("VIBRATION")) {
    pad.vibration = !pad.vibration;
    if (!pad.vibration)
      pad.stop();
    else
      pad.pulse(0);
  } else if (s.starts_with("VOLUME"))
    volume = (volume + 1) % 11;
  else if (s.starts_with("TOGGLE"))
    SDL_SetWindowFullscreen(window,
                            SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN
                                ? 0
                                : SDL_WINDOW_FULLSCREEN_DESKTOP);
  else
    menu(0);
}
void bezel(int x, int y, int w, int h) { ice::glass(x, y, w, h); }
#include "glyph.hpp"
void badge(int x, int y, int k) {
  for (int j = 0; j < 32; j++)
    for (int i = 0; i < 32; i++) {
      U pixel = deck[k * 64 + i * 2 + j * 512];
      if (pixel)
        rect(x + i, y + j, 1, 1, pixel);
    }
}
#include "field.hpp"
void overlay() {
  if (!playing && screen == 5) {
    field::draw();
    return;
  }
  if (!playing) {
    ice::background();
    ice::glass(25, 29, 751, 373, false, 15);
    if (screen != 2 && screen != 3)
      ice::photo(414, 49, 332);
    ice::type(65, 58, "PHREAK", 65, 0xfff7f6ff, 314);
    ice::type(68, 135,
              screen == 1   ? "OPTIONS"
              : screen == 2 ? "CONTROLS"
              : screen == 3 ? "BROADCAST COMPLETE"
              : screen == 4 ? "SIGNAL LOST"
              : session     ? "PAUSED"
                            : "CAR SIX   /   MEGA PLAZA 07",
              17, 0xffa9eaff, 312);
    auto list = choices();
    for (int i = 0; i < list.size(); i++) {
      int y = 186 + i * 29;
      ice::glass(56, y, 291, 24, i == selection, 12);
      ice::type(72, y + 4, list[i], 16, cream, 255);
    }
    if (!session && screen == 0)
      ice::type(403, 406, "FORTY BOARDED. THE TRAIN ARRIVED EMPTY.", 13, cream,
                349);
    if (screen == 3) {
      bezel(412, 113, 354, 192);
      label(430, 136, "FLIGHT 07   /   LAST CONTACT", 1.65, cyan);
      label(430, 172,
            g.evidence & 8 ? "KIM   /   I SEE THE FLARE"
                           : "KIM   /   NO REPLY FROM BASE",
            1.48);
      label(430, 201,
            g.evidence & 4 ? "VALE   /   THE WARD IS STILL"
                           : "VALE   /   KEEP IT OFF THE SHIP",
            1.48);
      label(430, 230,
            g.evidence & 2 ? "SEN   /   TRAUMA KIT RECOVERED"
                           : "SEN   /   MED BAY UNTOUCHED",
            1.48);
      label(430, 265,
            (g.evidence & 12) == 12 ? "PILOT   /   CLEARED TO LAND"
                                    : "PILOT   /   HOLDING OFFSHORE",
            1.52, amber);
      bezel(412, 310, 354, 83);
      label(428, 327,
            "CAR SIX   /   " + to_string(tapeCount()) + " OF 10 TAPES", 1.55,
            cyan);
      label(428, 355,
            tapeCount() == 10  ? "ALL FORTY NAMES READ ON AIR"
            : tapeCount() >= 5 ? "CITY ORDERS A PUBLIC INQUIRY"
                               : "TRANSIT DENIES THE MANIFEST",
            1.43, amber);
    }
    if (screen == 2) {
      label(45, 240, "WASD MOVE    SHIFT RUN    SPACE JUMP", 2);
      label(45, 268, "CTRL AIM   RMB/R RELOAD   E USE", 2);
      label(45, 296, "F LIGHT    F5 SAVE    F9 LOAD    ESC PAUSE", 2);
      for (int i = 0; i < 4; i++) {
        icon(55 + i * 140, 323, i, playstation());
        label(74 + i * 140, 318,
              array<string, 4>{"JUMP", "CROUCH", "RELOAD", "USE"}[i], 1.5);
      }
      label(45, 342, "1-3 / WHEEL / BUMPERS   SWITCH WEAPON", 1.5);
      label(45, 365,
            "V VIEW    Z SHOULDER    G ARC    Q COVER    SPRINT + CROUCH SLIDE",
            1.45, cyan);
      label(45, 386,
            "D PAD     UP VIEW    LEFT SHOULDER    RIGHT ARC    DOWN COVER",
            1.45, cream);
    }
    if (pad.active) {
      icon(60, 418, 0, playstation());
      label(80, 413, "CONNECT", 1.5);
      icon(196, 418, 1, playstation());
      label(215, 413, "BACK", 1.5);
    } else
      label(46, 416,
            pad.active ? "D-PAD  SELECT      A  CONNECT     B  BACK"
                       : "[ UP / DOWN ] SELECT       [ ENTER ] CONNECT",
            1.5);
  } else {
    frost();
    if (inRoom(g.p) && !cut && !hacking && caption > 0) {
      bezel(178, 85, 444, 61);
      label(193, 98, room().name, 1.7, amber);
      label(193, 121, used() ? room().result : room().inscription, 1.48, cream);
    }
    if (hacking) {
      bezel(195, 96, 410, 122);
      label(216, 116, "PLAZA 07  /  MIRROR THE SIGNAL", 1.7, cyan);
      for (int i = 0; i < codeLength(); i++) {
        label(230 + 57 * i, 151, codeBit(i) ? "UP" : "DN", 2,
              i < hackIndex    ? cyan
              : i == hackIndex ? amber
                               : cream);
      }
      label(214, 189, "ARROWS / D-PAD     MATCH IN ORDER", 1.55);
    }
    ice::glass(14, 12, 193, 51);
    ice::photo(18, 14, 48, true);
    for (int j = 0; j < 10; j++) {
      rect(71 + 12 * j, 21, 11, 10, 0xff373575);
      rect(71 + 12 * j, 21, clamp(g.hp - j * 10, 0, 10), 10, 0xff60eaff);
    }
    rect(71, 36, 119, 6, 0xff502453);
    rect(71, 36, int(119 * clamp(1 - g.cold, 0.f, 1.f)), 6, 0xffff2762);
    ice::type(71, 46,
              to_string(g.hp) + " HP     " +
                  (outside(g.p) ? "EXPOSED" : "SHELTER"),
              11, cream, 122);
    ice::glass(231, 12, 245, 27);
    const char *compass[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    int face = int(round(g.angle * 4 / pi));
    for (int i = -2; i <= 2; i++)
      ice::type(249 + (i + 2) * 48, 18,
                compass[(face + i + 80) % 8 < 0 ? ((face + i) % 8 + 8) % 8
                                                : (face + i + 80) % 8],
                15, i ? cream : amber);
    if (!g.cave.active && !g.secret && inRoom(g.p)) {
      V d = local(room().depth, .25f) - g.p;
      label(252, 91, "GEAR VAULT   /   " + to_string(int(d.len())) + " M", 1.6f,
            amber);
    }
    if (g.cave.active) {
      label(302, 58,
            "BLACK ICE  /  YETI " + to_string(g.cave.phase + 1) + " OF 4", 1.5,
            cream);
      rect(303, 76, 192, 5, 0xff17112b);
      rect(303, 76, 192 * g.cave.hp / 140, 5, amber);
    } else if (g.level && !cut && !(jamming() && g.p.z > 81)) {
      V delta = (needsPanel()     ? devicePos()
                 : g.transit == 1 ? threshold()
                                  : goal()) -
                g.p;
      float bearing = remainder(atan2(delta.x, delta.z) - g.angle, 2 * pi);
      label(22, 68,
            string(mission().name) + "   " + to_string(int(delta.len())) + " M",
            1.45, cyan);
      label(390 + clamp(int(140 * bearing), -300, 300), 70,
            bearing < -.08f  ? "<<"
            : bearing > .08f ? ">>"
                             : "V",
            2, amber);
    }
    if (hurt > 0) {
      rect(0, 0, W, 6, 0xffdb5432);
      rect(0, H - 6, W, 6, 0xffdb5432);
    }
    for (int s : {-1, 1}) {
      rect(399 + 7 * s, 225, 4, 1, cream);
      rect(400, 224 + 7 * s, 1, 4, cream);
    }
    if (targeting.selected >= Targeting::extra) {
      int i = targeting.selected - Targeting::extra;
      if (auto e = encounter(i)) {
        label(322, 86, e->name, 1.5f, cream);
        rect(322, 103, 156 * max(0, e->hp - g.units[i].damage) / e->hp, 3,
             amber);
      }
    }
    if (targeting.selected >= 0 && targeting.seen[targeting.selected]) {
      V q = (targeting.point() - cam).yaw(-yaw).pitch(-pitch);
      if (q.z > .1f) {
        int x = 400 + (415 + 168 * zoom) * q.x / q.z,
            y = 225 - (415 + 168 * zoom) * q.y / q.z;
        for (int a : {-1, 1})
          for (int b : {-1, 1}) {
            rect(x + 16 * a - (a > 0 ? 7 : 0), y + 16 * b, 9, 2, cyan);
            rect(x + 16 * a, y + 16 * b - (b > 0 ? 7 : 0), 2, 9, cyan);
          }
      }
    }
    if (jamming() && g.p.z > 81) {
      bezel(222, 46, 356, 46);
      label(240, 56,
            alternativeFeed() ? "INTERCEPTOR   /   CINEMA BYPASS READY"
                              : "INTERCEPTOR   /   SHOOT BOTH FANS",
            1.45, cream);
      for (int i : {0, 1}) {
        rect(242 + 163 * i, 76, 149, 5, 0xff314559);
        rect(242 + 163 * i, 76, (60 - sentryDamage(i)) * 149 / 60, 5, amber);
      }
    }
    string objectives[] = {"01   /   CLIMB RAMP   >   RESTORE RELAY",
                           "02   /   BOARD FREIGHT LIFT", "03   /   ASCENDING",
                           "04   /   TRANSMIT FROM ROOF"};
    ice::glass(498, 12, 284, 41);
    ice::type(510, 25,
              g.cave.active    ? (g.cave.cleared ? "REACH THE UPPER EXIT"
                                  : g.cave.phase > hollow::shelf(g.p.z)
                                      ? "FOLLOW   /   CLIMB THE ICE"
                                      : "DODGE ICE   /   JUMP THE SLAM")
              : g.transit == 1 ? "BOARD AIRLOCK BEYOND TERMINAL"
              : g.transit == 2 ? "PRESSURE CYCLE"
              : g.transit == 6 ? "EVAC READY   /   RETURN TO TERMINAL"
              : g.transit == 5 ? "AWAIT RESCUE"
              : needsPanel()   ? room().action
              : g.level        ? mission().task[g.step]
              : !g.open        ? "BAY 07   /   PANEL LEFT OF SHUTTER"
              : !g.feed        ? "FEED   /   END OF RIGHT TANK ROW"
                               : objectives[g.stage],
              14, cream, 256);
    if (hurt > .06f) {
      float a = hitBearing - g.angle;
      for (int i = -12; i <= 12; i++) {
        float b = a + i * .021f;
        rect(398 + int(75 * sin(b)), 223 - int(75 * cos(b)), 4, 4, 0xffff5832);
      }
    }
    if (newsTime > 0) {
      bezel(142, 92, 516, 66);
      badge(153, 109, 3);
      label(195, 106,
            "CAR SIX   /   " + to_string(tapeCount()) + " OF 10    + AMMO",
            1.42, amber);
      label(195, 130, feeds[g.level].recording, 1.23, cream);
    }
    if (slideRest > 0) {
      rect(352, 274, 96, 3, ink);
      rect(352, 274, int(96 * (1 - slideRest / 1.35f)), 3, cyan);
    }

    ice::glass(16, 395, 143, 36);
    ice::type(27, 401, pad.active ? "RIGHT    ARC" : "G    ARC", 14);
    rect(26, 421, int(116 * clamp(1 - g.arcDelay / 5, 0.f, 1.f)), 3, cyan);
    for (int i = 0; i < 3; i++) {
      ice::glass(567 + i * 69, 373, 61, 53, g.weapon == i);
      if (g.outfit.guns & (1 << i))
        ice::item(570 + i * 69, 372, 55, i + 60);
    }
    ice::type(583, 350,
              string(guns[g.weapon].name) + "    " + to_string(g.ammo) + " / " +
                  to_string(g.reserve),
              15, cream, 184);
    if (inFreight() && !g.freightRoom.flags)
      label(202, 76, "STORES   /   PLACE CARGO ON STRIPED PAD", 1.55, amber);
    auto hint = prompt();
    if (pad.active && !hint.empty() && !reloadTime) {
      icon(302, 316, 3, playstation());
      hint[0] = ' ';
    }
    if (pad.active && !g.level && !g.open) {
      icon(40, 78, 0, playstation());
      label(60, 72, "JUMP", 1.5);
      icon(132, 78, 3, playstation());
      label(152, 72, "USE", 1.5);
    }
    label(300, 310, reloadTime ? "RELOADING" : hint, 2, amber);
  }
  if (g.level == 5 && g.ruptured && g.p.z >= 95 && g.p.z <= 114 && g.p.x < 14 &&
      !hacking && playing)
    label(266, 62, "BRAKE HOUSE   /   POOL", 1.5f, amber);
  if (playing && g.level == 2 && !g.brood.members[0].age &&
      target.target != 500 && g.p.z > 8 && g.p.z < 25)
    label(240, 65, "LIVE TANK   /   GLASS BREAKABLE", 1.5f, amber);
  if (playing && !handTime && !hacking && !cut) {
    if (currentPool(g.p))
      label(272, 98, "PALM SPRINGS   /   RIVER", 1.45f, cyan);
    else if (inCinema(g.p))
      label(242, 98,
            g.p.x > -21  ? "CINEMA 7   /   FOYER"
            : g.p.z < 83 ? "01   /   LOST VALLEY"
                         : "02   /   NIGHT SERVICE",
            1.54f, amber);
    else if (g.level == 5 && g.p.y > 17.6f && g.p.z > 87 && g.p.z < 94)
      label(245, 98, "WEST   /   SCREENS 1 AND 2", 1.46f, amber);
    if (brewHall(g.p))
      label(258, 98, "BREW 9   /   BOTTLING", 1.52f, amber);
    else if (g.level == 4 && g.p.z > 84 && g.p.z < 104)
      label(240, 98, "WEST   /   FERMENTATION HALL", 1.52f, amber);
  }
  if (playing && g.level == 5 && g.p.x > 14 && g.p.z >= 95 && g.p.z < 105)
    label(240, 65, "FLUMES   /   NORTH THROUGH ARCH", 1.5f, cyan);
  if (playing && braced) {
    rect(260, 332, 281, 25, ink);
    label(268, 338,
          crouch ? (pad.active ? "LT  PEEK    DOWN  EXIT"
                               : "CTRL  PEEK    Q  EXIT")
                 : "EXPOSED",
          1.6, cyan);
  }
  if (playing && noticeTime > 0 && !cut && !hacking)
    label(214, 414, notice, 1.48, cyan);
}
int main(int argc, char **argv) {
  SDL_SetMainReady();
  bool test = argc > 1 && string(argv[1]) == "--test";
  thirdPerson = !test;
  char *base = SDL_GetBasePath();
  if (base) {
    filesystem::current_path(base);
    SDL_free(base);
  }
  if (!load() || !score.load()) {
    fprintf(stderr, "Error reading game assets\n");
    return 1;
  }
  if (argc > 1 && string(argv[1]) == "--icons") {
    alpine::bake();
    return 0;
  }
  if (!ice::init()) {
    fprintf(stderr, "Missing menu art\n");
    return 1;
  }
  if (test) {
    SDL_Init(SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER);
    static Uint16 motors[2]{};
    SDL_VirtualJoystickDesc desc{};
    desc.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
    desc.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
    desc.naxes = SDL_CONTROLLER_AXIS_MAX;
    desc.nbuttons = SDL_CONTROLLER_BUTTON_MAX;
    desc.Rumble = [](void *, Uint16 low, Uint16 high) {
      motors[0] = low;
      motors[1] = high;
      return 0;
    };
    int virtualIndex = SDL_JoystickAttachVirtualEx(&desc);
    if (virtualIndex >= 0)
      pad.handle = SDL_GameControllerOpen(virtualIndex);
    if (!pad.handle)
      return 21;
    auto joy = SDL_GameControllerGetJoystick(pad.handle);
    SDL_JoystickSetVirtualAxis(joy, SDL_CONTROLLER_AXIS_LEFTX, 2000);
    SDL_JoystickUpdate();
    if (pad.move().x != 0)
      return 22;
    SDL_JoystickSetVirtualAxis(joy, SDL_CONTROLLER_AXIS_LEFTX, 30000);
    SDL_JoystickSetVirtualAxis(joy, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 32767);
    SDL_JoystickUpdate();
    if (pad.move().x < .8f || !pad.shot() || pad.shot())
      return 23;
    {
      auto start = g;
      slideRequest = true;
      update(.01f);
      if (!crouch || slideLeft <= 0 || g.p.x <= start.p.x)
        return 228;
      for (int i = 0; i < 50; i++)
        update(.01f);
      if (crouch || slideLeft > 0 || slideRest <= 0)
        return 229;
      g = start;
      resetManeuver();
      bob = stridePose = 0;
    }
    pad.pulse(1);
    if (motors[0] != 9500)
      return 92;
    pad.pulse(3);
    pad.pulse(0);
    if (motors[0] != 62500)
      return 93;
    pad.stop();
    pad.vibration = false;
    pad.pulse(2);
    if (motors[0] != 0)
      return 94;
    pad.vibration = true;
    pad.close();
    SDL_JoystickDetachVirtual(virtualIndex);
    savePath = "test-checkpoint.dat";
    if (eyelid(0, 1, 0) != eyelid(0, 1, 2.7f) ||
        eyelid(75, 1, 0) == eyelid(75, 1, 2.7f))
      return 146;
    if (crtGlass(.03f, 32) || crtGlass(.85f, 32) || crtGlass(.45f, 9) ||
        !crtGlass(.45f, 38))
      return 137;
    score.titleTarget = 0;
    score.target = 1;
    for (int i = 0; i < 120000; i++)
      score.sample();
    if (score.blend < .99f)
      return 138;
    score.target = 0;
    for (int i = 0; i < 500000; i++)
      score.sample();
    if (score.blend > .01f || score.titleMix > .01f)
      return 254;
    short buffer[1024]{};
    mixer.gain = 1;
    mixer.wind = 1;
    mixer.mix(buffer, 512);
    if (!any_of(buffer, buffer + 1024, [](short v) { return v != 0; }))
      return 31;
    if (valid({0, 0, -1}))
      return 32;
    g.p = {-3, 0, -3};
    use();
    for (int i = 0; i < 220; i++)
      update(.01f);
    if (!valid({0, 0, -1}))
      return 33;
    g.p = {4, 0, 17};
    use();
    if (!g.feed)
      return 34;
    for (int i = 0; i < 3; i++) {
      g.p = i == 2 ? V{-2, 3, 21} : V{0, 0, 2};
      g.angle = i == 1 ? .1f : 0;
      playing = i;
      scene();
      overlay();
      for (auto &c : pixels)
        c = SDL_SwapBE32((c << 8) | 255);
      stbi_write_png(("frame" + to_string(i) + ".png").c_str(), W, H, 4, pixels,
                     W * 4);
    }
    g.p = {0, 3, 27};
    g.angle = 0;
    g.look = -.09f;
    scene();
    auto record = [](const char *path) {
      vector<U> out(N);
      for (int i = 0; i < N; i++)
        out[i] = SDL_SwapBE32((pixels[i] << 8) | 255);
      stbi_write_png(path, W, H, 4, out.data(), W * 4);
    };
    record("live.png");
    {
      auto prior = playing;
      int tab = screen;
      playing = false;
      screen = 0;
      overlay();
      record("main-menu.png");
      screen = tab;
      playing = prior;
    }
    auto previous = g;
    g = State{};
    noticeTime = 0;
    scene();
    overlay();
    record("dock.png");
    {
      auto old = g;
      for (auto &e : encounters) {
        g = State{};
        g.level = e.level;
        V base = originOf(e);
        if (!valid(base)) {
          fprintf(stderr, "blocked %s %.2f %.2f %.2f\n", e.name, base.x, base.y,
                  base.z);
          return 245;
        }
        if (e.frame == Mother || e.frame == Carrier || e.frame == Strider ||
            e.frame == Jet) {
          g.p = base - Z * (e.frame == Strider ? 2.95f : 4.7f);
          g.p.y = ground(g.p);
          V d = unitCenter(e) - g.p - Y * 1.57f;
          g.angle = 0;
          g.look = atan2(d.y, d.z);
          scene();
          record((string(e.name) + ".png").c_str());
          if (e.frame == Mother && !targeting.seen[Targeting::extra + e.slot])
            return 246;
        }
        auto i = Targeting::extra + e.slot;
        if (!targeting.hostile(i))
          return 241;
        impact({800 + e.slot, 0, unitCenter(e), Y}, 300);
        if (targeting.hostile(i))
          return 242;
      }
      g = old;
      targeting = {};
      noticeTime = 0;
      for (auto &d : drops)
        d = {};
      for (auto &s : shards)
        s.life = 0;
      g.p = {10, 0, -19.3f};
      for (int i = 0; i < 200; ++i) {
        walkAxis(Z * .04f);
        g.p.y = ground(g.p);
      }
      if (abs(g.p.y - 3.24f) > .01f)
        return 243;
      g.angle = 1.88f;
      g.look = -.28f;
      scene();
      record("customs.png");
      for (auto &span : landings) {
        g.level = span.level;
        V p{span.x + span.w * .5f, span.low, span.z + span.d * .5f};
        p.y = span.at(p);
        if (!valid(p) || abs(ground(p) - p.y) > .01f) {
          fprintf(stderr, "deck %d at %.1f %.1f\n", g.level, p.x, p.z);
          return 247;
        }
      }
      g = old;
      g.p = {17.25f, 0, -11};
      if (!valid(g.p) || ground(g.p) != 0 || !slabBlocks(g.p + Y * 2.98f))
        return 244;
      g = old;
    }
    {
      auto saved = g;
      g.p = tapeSite();
      update(.01f);
      if (tapeCount() != 1)
        return 225;
      scene();
      overlay();
      record("dispatch.png");
      g = saved;
      newsTime = 0;
    }
    noticeTime = 0;
    scene();
    overlay();
    record("plaza.png");
    {
      auto before = g;
      bool run = playing;
      playing = thirdPerson = true;
      g.p = {-1.25f, 0, -13};
      scene();
      overlay();
      record("third.png");
      V beforeCam = cam, beforeAim = cameraAxis;
      auto stable = [&]() {
        return (cam - beforeCam).len() < .001f &&
               (cameraAxis - beforeAim).len() < .001f;
      };
      g.sip = 1.13f;
      scene();
      if (!chasing || !stable())
        return 233;
      record("drink-third.png");
      g.sip = 0;
      handTime = .52f;
      typing = true;
      scene();
      if (!chasing || !stable())
        return 234;
      typing = false;
      scene();
      if (!stable())
        return 237;
      typing = true;
      hacking = true;
      scene();
      if (!stable())
        return 238;
      hacking = false;
      record("use-third.png");
      handTime = 0;
      typing = false;
      g.bills[0] = 3;
      g.guards[0].p = g.p + Z * 1.85f + X * .79f;
      g.guards[0].hp = 0;
      g.guards[0].fall = 1;
      g.look = -.5f;
      scene();
      record("credits.png");
      g.look = 0;
      g.bills[0] = 0;
      g.guards[0] = before.guards[0];
      scene();
      if (!chasing)
        return 212;
      g.p.z = -10;
      if (!takeCover() || !hiddenFrom(g.p + Z * 3) || hiddenFrom(g.p - Z * 3))
        return 213;
      scene();
      overlay();
      record("cover.png");
      detachCover();
      g.p = {1, 0, 6};
      g.guards[0].p = {1.6, 0, 10};
      g.guards[1].p = {.51, 0, 11};
      scene();
      cool = 0;
      arcCaster();
      if (arcs != 2 || g.guards[0].hp != 27 || g.guards[1].hp != 35)
        return 215;
      scene();
      overlay();
      record("arc.png");
      cool = 0;
      arcCaster();
      if (g.guards[0].hp != 27)
        return 216;
      impact({102, 0, targeting.center(0), Y});
      finishTick(0, .18f);
      if (g.bodies[0].active || g.finish[0].joint != 2)
        return 217;
      finishTick(0, .18f);
      if (!g.bodies[0].active)
        return 218;
      arcs = 0;
      cool = 0;
      playing = run;
      thirdPerson = false;
      g = before;
      scene();
    }
    field::survey();
    if (!g.survey[0])
      return 180;
    field::district = 0;
    field::draw();
    record("survey.png");
    field::page = 1;
    field::draw();
    record("inventory.png");
    {
      auto old = g;
      field::page = 2;
      field::draw();
      record("gear.png");
      if (g.outfit.wear(1, 7))
        return 248;
      for (auto &m : g.outfit.owned)
        m = 4095;
      field::row = 1;
      field::grid = true;
      field::cell = 3;
      field::key(SDLK_RETURN);
      if (g.outfit.worn[1] != 3)
        return 249;
      field::draw();
      record("collection.png");
      saveGame();
      g.outfit = {};
      restore();
      if (g.outfit.worn[1] != 3 || !g.outfit.has(4, 11))
        return 252;
      field::page = 1;
      field::cursor = 5;
      g.bag[2] = 12;
      field::draw();
      record("snacks.png");
      g = old;
      field::row = field::cursor = 0;
    }
    field::page = 3;
    scene();
    field::draw();
    record("journal.png");
    field::page = 0;
    float originalTime = clockTime;
    for (int i = 0; i < 10; i++) {
      g.level = i;
      g.p = kiosk() - Z * 1.35f;
      if (i)
        g.p.y = section(g.p.z).y;
      if (!valid(g.p) || !shopping())
        return 170 + i;
    }
    g.level = 0;
    clockTime = 6.5f;
    if (channel() != 150)
      return 165;
    clockTime = 8;
    if (channel() != 152)
      return 166;
    clockTime = 9;
    if (channel() < 176 || channel() > 183)
      return 167;
    clockTime = originalTime;
    g.p = kiosk() - Z * 1.4f;
    g.hp = 45;
    if (!shopping() || !valid(g.p))
      return 161;
    action();
    if (g.sold || remainingStock() != 29 || g.hp != 45 || g.credits != 1 ||
        !g.dropTime)
      return 162;
    snackTick(1);
    if (g.bag[0] != 1)
      return 183;
    field::page = 1;
    field::cursor = 3;
    field::draw();
    record("bag.png");
    field::key(SDLK_RETURN);
    if (!g.sip || g.bag[0])
      return 184;
    snackTick(.65f);
    scene();
    record("can.png");
    snackTick(.75f);
    scene();
    record("sip.png");
    snackTick(1);
    if (g.hp != 65 || g.sip)
      return 185;
    field::page = 0;
    {
      auto old = g;
      g.credits = 31;
      for (int j = 0; j < 29; j++) {
        action();
        snackTick(1);
      }
      if (!g.sold || g.credits != 2 || g.bag[0] != 29)
        return 230;
      action();
      if (g.dropTime || g.credits != 2)
        return 231;
      g = old;
    }
    g.p = kiosk() - Z * 1.15f - X;
    if (!handset())
      return 181;
    action();
    if (!(g.survey[0] & callLogged))
      return 182;
    auto panel = displayPanel(0);
    g.p = kiosk() - Z * 2.1f;
    g.angle = 0;
    g.look = .51f;
    scene();
    if (target.target != 600 || target.t != channel())
      return 202;
    impact({0, 4, panel.origin - X * .03f, Z});
    if (g.blackout)
      return 198;
    impact({600, channel(), panel.origin + X * .375f + Y * .81f, Z});
    if (channel() != 154 || channel(1) == 155 ||
        abs(int(g.glassHit[0].x) - 32) > 1 ||
        abs(int(g.glassHit[0].y) - 32) > 1)
      return 163;
    scene();
    record("broken-display.png");
    if (target.target != 600 || target.t != 154)
      return 199;
    g.level = 3;
    g.transit = 5;
    if (channel(1) != 151 || channel() != 154)
      return 200;
    impact({601, 151, displayPanel(1).origin, Z});
    if (channel(1) != 155)
      return 201;
    g = State{};
    noticeTime = 0;
    g.p = {1, 0, 1};
    g.angle = .56f;
    scene();
    if (target.target != 50)
      return 35;
    fire();
    if (!concealed({1, 1.5f, 2}, {1, 1.5f, 9}))
      return 36;
    kick = flash = cool = 0;
    g.angle = .19f;
    g.lamp = 1;
    scene();
    record("steam.png");
    g = previous;
    scene();
    if (target.target != 11)
      return 5;
    fire();
    kick = flash = 0;
    scene();
    record("broken.png");
    if (g.damage != 1)
      return 6;
    savePath = "test-checkpoint.dat";
    g.p = {0, 3, 28};
    action();
    handTime = 0;
    g = State{};
    restore();
    if (g.stage != 1 || g.damage != 1)
      return 9;
    g.p = {0, 3, 27};
    for (int i = 0; i < 2; i++) {
      g.look = i ? -.56f : -.38f;
      kick = cool = 0;
      scene();
      if (target.target != 12 + i)
        return 24 + i;
      fire();
    }
    if (g.damage != 7)
      return 26;
    g.p = {0, 3, 33};
    action();
    if (g.stage != 2)
      return 2;
    for (int i = 0; i < 300; i++)
      update(.01f);
    if (g.stage != 3 || abs(g.p.y - 7) > .01f)
      return 10;
    filesystem::remove(savePath);
    action();
    for (int i = 0; i < 300; ++i)
      update(.01f);
    if (g.stage != 1 || g.lift != 3 || !valid({0, 3, 31.8f}))
      return 215;
    action();
    for (int i = 0; i < 300; ++i)
      update(.01f);
    if (g.stage != 3 || g.lift != 7)
      return 216;
    g.p = {0, 7, 45};
    action();
    auto travel = [&]() {
      if (g.transit != 1 || valid(threshold()))
        return false;
      for (int i = 0; i < 165; i++)
        transferTick(.01f);
      if (!valid(threshold()))
        return false;
      g.p = threshold() + V{.4, 0, 3};
      int level = g.level;
      if (tension())
        return false;
      if (!level) {
        g.angle = 0;
        g.look = 0;
        handTime = 0;
        scene();
        overlay();
        record("airlock.png");
      }
      transferTick(.01f);
      if (g.transit != 2 || !prepared)
        return false;
      saveGame();
      restore();

      for (int i = 0; i < 225; i++)
        transferTick(.01f);
      if (level == 8 && g.cave.active) {

        scene();
        overlay();
        record("black-ice.png");
        if (!targeting.seen[Targeting::extra + 3])
          return false;
        for (int n = 0; n < 4; n++) {
          impact({803, 250, g.cave.beast + Y, Z}, 160);
          if (n == 3)
            break;
          for (int j = 0; j < 410; j++)
            beastTick(.01f);
          g.p = {100, n * hollow::rise, 14.f * (n + 1) - .66f};
          g.vy = 0;
          if (!iceWall())
            return false;
          action();
          for (int j = 0; j < 180 && g.grip.mode; j++)
            gripTick(1, .01f);
          if (g.grip.mode || hollow::shelf(g.p.z) != n + 1)
            return false;
        }
        g.p = {100, hollow::rise * 3, 54};
        if (!hollow::exitNear())
          return false;
        action();
        transferTick(.01f);
      }
      if (g.level != following(level) || abs(g.p.z + 3) > .01 ||
          abs(g.p.x - .4f) > .01 || g.transit != 3)
        return false;
      if (!level) {
        for (int j = 0; j < 104; j++)
          transferTick(.01f);
        scene();
        overlay();
        record("arrival.png");
      }
      for (int i = 0; i < 170; i++)
        transferTick(.01f);
      return valid({0, 0, 0}) && !cut;
    };
    if (!travel())
      return 128;
    if (g.level != 1)
      return 3;
    if (!returnPanel())
      return 217;
    g.sales[0] = 13;
    action();
    saveGame();
    restore();
    for (int j = 0; j < 400; ++j)
      transferTick(.01f);
    if (g.level || !valid(threshold()) || g.stage != 3)
      return 218;
    g.p = {0, 7, 45};
    transferTick(.01f);
    handTime = 0;
    action();
    if (!travel() || g.sales[0] != 13)
      return 219;
    g.sales[0] = 0;
    if (pad.key(SDL_CONTROLLER_BUTTON_A, true) != SDLK_SPACE ||
        pad.key(SDL_CONTROLLER_BUTTON_Y, true) != SDLK_e ||
        !sony(SDL_CONTROLLER_TYPE_PS5) || sony(SDL_CONTROLLER_TYPE_XBOXONE))
      return 61;
    for (int level : campaign) {
      if (g.level != level)
        return 62;
      {
        auto saved = g;
        bool found = false;
        for (auto &b : islands)
          if (serviceFace(b)) {
            Ladder l = serviceLadder(b);
            g.p = l.bottom;
            if (!ladderNear(l))
              continue;
            found = true;
            mountLadder(l);
            for (int j = 0; j < 220 && g.grip.mode; j++) {
              gripTick(1, .01f);
              if (level == 1 && j == 34) {
                bool was = thirdPerson;
                for (bool view : {false, true}) {
                  thirdPerson = view;
                  scene();
                  record(view ? "ladder-third.png" : "ladder.png");
                }
                thirdPerson = was;
              }
            }
            if ((g.p - l.top).len() > .01f)
              return 220;
            mountLadder(l);
            for (int j = 0; j < 220 && g.grip.mode; j++)
              gripTick(-1, .01f);
            if ((g.p - l.bottom).len() > .01f)
              return 221;
            if (level == 1) {
              g.p = l.bottom + Z * .16f;
              g.p.y = l.top.y - 1.56f;
              g.vy = -1;
              walkAxis(Z * .05f);
              if (g.grip.mode != 2)
                return 222;
              V held = g.p;
              for (int j = 0; j < 10; j++)
                gripTick(0, .01f, 1);
              if ((g.p - held).len() < .08f)
                return 253;
              jumpBuffer = .1f;
              for (int j = 0; j < 50 && g.grip.mode; j++)
                gripTick(0, .01f);
              if (g.grip.mode || abs(g.p.y - l.top.y) > .01f)
                return 223;
            }
            break;
          }
        if (!found) {
          fprintf(stderr, "no ladder %d\n", level);
          return 224;
        }
        g = saved;
      }
      if (level == 4 || level == 5) {
        auto before = g;
        auto preview = [&](V p, float angle, float pitch, const char *name) {
          g.p = p;
          g.angle = angle;
          g.look = pitch;
          scene();
          record(name);
        };
        if (level == 4) {
          preview({-18.1, -10, 87.4}, -.71f, .19f, "bottling.png");
          g.p = {-19, -10, 89.36f};
          action();
          if (!(g.survey[4] & lineStopped))
            return 235;
          handTime = 0;
          for (float z : {88.f, 101.f})
            for (float x = -14; x > -23; x -= .1f)
              if (!valid({x, -10, z}))
                return 236;
        } else {
          preview({-15, 18, 90}, -2.35f, .08f, "foyer.png");
          preview({-22.8, 18, 77.5}, -pi * .5f, .13f, "screen1.png");
          preview({-22.8, 18, 88.5}, -pi * .5f, .13f, "screen2.png");
          preview({43, 14, 88}, 2.02f, .07f, "river.png");
          preview({0, 14, 78}, .38f, .13f, "court.png");
          for (float x = -10; x > -19; x -= .1f)
            if (!valid({x, 18, 90}))
              return 237;
          for (float z : {77.5f, 88.5f})
            for (float x = -19; x > -35; x -= .1f)
              if (!valid({x, 18, z}))
                return 238;
          for (float x = 39; x < 46; x += .1f)
            if (!valid({x, 14, 88}))
              return 239;
          g.p = {46.5, 12.78, 83};
          if (!immersed(g.p) || currentFlow(g.p).len() < 1)
            return 240;
        }
        g = before;
      }
      if (!valid(tapeSite()) || abs(ground(tapeSite()) - tapeSite().y) > .01f) {
        fprintf(stderr, "tape %d invalid\n", level);
        return 224;
      }
      for (auto &e : g.guards)
        if (!valid(e.p)) {
          fprintf(stderr, "spawn %d %f %f\n", level, e.p.x, e.p.z);
          return 63;
        }
      {
        auto original = g;
        g.p = route(1);
        for (int i = 1; i < 4; i++) {
          planPatrol(i);
          auto start = g.guards[i].p;
          advance(i, g.minds[i].end, 1, .01f);
          if ((start - g.guards[i].p).len() < .001f) {
            fprintf(stderr, "stuck patrol %d %d\n", level, i);
            return 155;
          }
          hear(start, 1);
          if (g.minds[i].mode != Investigate)
            return 156;
          g = original;
        }
        g = original;
      }
      if (level == 2) {
        auto before = g;
        g.weapon = 0;
        if (!shieldUnit(1))
          return 210;
        for (int j = 0; j < 3; j++) {
          impact({721, 120, g.guards[1].p + Y, Z});
          if (g.injury[1].arm != (j == 2))
            return 211;
        }
        g = before;
        g.p = {2, 0, 16.7};
        g.angle = 0;
        g.look = .02f;
        scene();
        overlay();
        record("live-tank.png");
        if (target.target != 500)
          return 203;
        impact(target);
        for (int i = 0; i < 130; i++)
          labTick(.01f);
        auto &bug = g.brood.members[0];
        if (bug.age < 1.2f || bug.p.z >= 19)
          return 204;
        g.look = -.62f;
        scene();
        record("released.png");
        g = before;
      }
      if (level == 5) {
        auto saved = g;
        g.p = {0, 14, 73};
        g.angle = 0;
        g.look = .13f;
        scene();
        record("mall.png");
        g.p = {-1, 14, 74.6f};
        g.look = -.06f;
        g.locals[2].facing = pi;
        scene();
        record("shopper.png");
        g.p = {26, 14, 93};
        g.angle = pi;
        g.look = .16f;
        scene();
        record("waterpark.png");
        for (int i = 0; i < 3; i++) {
          g.p = {17, 14, 98};
          for (int j = 0; j < 575; j++) {
            walkAxis(Z * (-.04f));
            g.p.y = ground(g.p);
          }
          if (abs(g.p.z - 75) > .06f || abs(g.p.y - 18) > .06f)
            return 212;
          for (int j = 0; j < 175 + 100 * (i == 2 ? 1 : 2 * i); j++)
            walkAxis(X * .04f);
          action();
          if (g.ride != 1 + i)
            return 205;
          for (int j = 0; j < 120; j++)
            rideTick(.01f);
          scene();
          record(i == 2 ? "tube.png" : i ? "ride.png" : "blue.png");
          if (i == 2) {
            bool old = playing;
            thirdPerson = playing = true;
            scene();
            if (!chasing)
              return 241;
            record("tube-third.png");
            thirdPerson = false;
            playing = old;
          }
          while (g.ride)
            rideTick(.01f);
          if (!immersed(g.p) || !valid(g.p))
            return 206;
          for (int j = 0; j < 55; j++)
            update(.01f);
          if (!immersed(g.p) || g.p.y > 13.1f)
            return 208;
        }
        g = saved;
        g.angle = 0;
        g.look = .13f;
        g.p = {-6, 18, 87.6f};
        scene();
        record("cinema.png");
        g.p = {-9.1f, 14, 71.9f};
        g.look = .24f;
        g.angle = -.19f;
        scene();
        record("terraces.png");
        g.p = {-11.8f, 18, 81.65f};
        action();
        if (g.bridge <= 0)
          return 219;
        g.bridge = 1;
        handTime = 0;
        for (float x = -11; x <= 11; x += .1f) {
          V q{x, 18, crossingZ};
          if (!valid(q) || ground(q) != 18)
            return 220;
        }
        for (auto t : terraces) {
          V q{t.x + t.w * .5f, t.top, t.z + .7f};
          if (!valid(q) || ground(q) != t.top)
            return 221;
        }
        g.p = {-7.4f, 18, 91.1f};
        action();
        if (!g.relayLive)
          return 222;
        handTime = 0;
        typing = false;
        g.p = {-9, 18, 80.65f};
        g.angle = 1.05f;
        g.look = -.18f;
        scene();
        record("crossing.png");
        g = saved;
        g.p = {0, 14, 85};
        g.angle = 1.25f;
        scene();
        record("shops.png");
        for (int side : {-1, 1}) {
          V rider{7.f * side, side > 0 ? 14.f : 18.f, side > 0 ? 78.f : 87.f};
          for (int j = 0; j < 600; j++) {
            rider.z += beltSpeed(rider) * .01f;
            if (!valid(rider))
              return 186;
            rider.y = ground(rider);
          }
          if (abs(rider.y - (side > 0 ? 18.f : 14.f)) > .06f)
            return 187;
        }
        g.credits = 3;
        for (int k = 0; k < 3; k++) {
          g.p = {3.86f + 1.64f * k, 14, 89.9f};
          int count = g.bag[k];
          if (!valid(g.p) || counter() != k)
            return 188;
          action();
          snackTick(1);
          if (g.bag[k] != count + 1 || g.credits != 2 - k)
            return 189;
        }
        action();
        if (g.dropTime || g.credits)
          return 190;
        saveGame();
        g.bag[1] = 0;
        restore();
        if (!g.bag[1])
          return 191;
        g.p = {0, 14, 97};
        if (!valid({0, 14, 105}))
          return 192;
        communityTick(.01f);
        if (!g.ruptured || valid({0, 14, 105}))
          return 193;
        g.ruptured = false;
        restore();
        if (!g.ruptured || valid({0, 14, 105}))
          return 194;
        communityTick(2.1f);
        auto walk = [](V a, V b) {
          for (int j = 0; j <= 250; ++j)
            if (!valid(a + (b - a) * (j / 250.f)))
              return false;
          return true;
        };
        for (float x : {-15.f, 17.5f, 38.f}) {
          if (!walk({0, 14, 99.2f}, {x, 14, 99.2f}) ||
              !walk({x, 14, 99.2f}, {x, 14, 112}) ||
              !walk({x, 14, 112}, {0, 14, 112}))
            return 195;
        }
        g.p = {14.9f, 14, 98};
        g.angle = .87f;
        g.look = .08f;
        scene();
        record("pool.png");
        g.p = {38, 14, 98};
        g.angle = 0;
        scene();
        record("drain.png");
        g.p = {0, 14, 98};
        scene();
        record("ruptured-main.png");
        g.bills[1] = 3;
        g.p = g.guards[1].p;
        g.credits = 0;
        communityTick(.01f);
        communityTick(.01f);
        if (g.credits != 3 || g.bills[1])
          return 196;
        g.p = {-11, 14, 75};
        int beforeLunch = g.bag[2];
        action();
        if (g.credits != 1 || g.bag[2] != beforeLunch + 2)
          return 197;
        g = saved;
      }
      if (level == nursery) {
        auto original = g;
        g.p = {-3, 0, 31.7};
        g.angle = 0;
        g.look = .045;
        g.hp = 100;
        g.weapon = 0;
        g.ammo = 12;
        zoom = kick = flash = handTime = drawTime = cool = noticeTime = 0;
        scene();
        overlay();
        record("nursery.png");
        if (target.target != 500 || targeting.seen[4])
          return 147;
        fire();
        for (int i = 0; i < 8; i++) {
          V inside = tankAt(i) + Y * .41f;
          if (i && valid(inside))
            return 225;
          if (i)
            g.brood.members[i].age = 2;
          if (!valid(inside) || abs(ground(inside) - .41f) > .01f)
            return 226;
          if (i)
            g.brood.members[i].age = 0;
        }
        auto &s = g.brood.members[0];
        if (!s.age || s.hp != 58 || g.brood.members[1].age)
          return 148;
        auto tick = [](int frames) {
          while (frames--) {
            labTick(.01f);
            scatter(.01f);
          }
        };
        tick(27);
        kick = flash = 0;
        g.look = -.14;
        scene();
        overlay();
        record("rupture.png");
        saveGame();
        g.brood = {};
        restore();
        if (s.age < .26f || s.age > .29f)
          return 149;
        tick(94);
        auto dist = (g.p - s.p).len();
        tick(50);
        if ((g.p - s.p).len() >= dist || s.p.y != 0)
          return 150;
        g.look = atan2(.39f - 1.57f, s.p.z - g.p.z);
        scene();
        overlay();
        record("crawler.png");
        if (!targeting.seen[4])
          return 151;
        tick(110);
        if (g.hp == 100)
          return 152;
        impact({520, 91, s.p + Y * .42f, Z});
        if (s.hp > 0)
          return 153;
        auto end = s.p;
        tick(20);
        if ((s.p - end).len() > .001f)
          return 154;
        g = original;
        for (auto &d : drops)
          d = {};
        targeting = {};
        hurt = noticeTime = 0;
      }
      {
        auto saved = g;
        float z = mission().spawns[0];
        g.p = route(z - 5, plan().offsets[0] * .62f);
        V eye = g.guards[0].p - g.p;
        g.angle = atan2(eye.x, eye.z);
        g.look = atan2(eye.y - .4f, hypot(eye.x, eye.z));
        noticeTime = 0;
        scene();
        overlay();
        record(("contact" + to_string(level) + ".png").c_str());
        g = saved;
      }
      // Sweep reachable intervals at quarter-metre spacing, from entry to exit.
      array<bool, 241> reachable{};
      reachable[120] = true;
      for (float z = 2; z < mission().path[9].z - 2.5f; z += .25f) {
        array<bool, 241> next{};
        for (int i = 1; i < 240; i++) {
          V q{(i - 120) * .25f, section(z).y, z};
          next[i] = valid(q) &&
                    (reachable[i] || reachable[i - 1] || reachable[i + 1]);
        }
        reachable = next;
        if (none_of(next.begin(), next.end(), [](bool b) { return b; })) {
          fprintf(stderr, "route %d %.2f\n", level, z);
          return 64;
        }
      }
      if (level >= 4) {
        for (int j = 0; j <= 100; j++) {
          float t = .18f + .64f * j / 100;
          if (!valid(flankPoint(t, bulge(t) + 2)))
            return 144;
        }
        for (float t : {.18f, .82f})
          for (float d = -.6f; d < bulge(t) + 2; d += .1f)
            if (!valid(flankPoint(t, d)))
              return 145;
        if (level == 4) {
          auto saved = g;
          g.p = flankPoint(.21f, bulge(.21f) + 2);
          V delta = supply() - g.p;
          g.angle = atan2(delta.x, delta.z);
          g.look = -.1;
          scene();
          overlay();
          record("flank.png");
          g = saved;
        }
        auto old = g;
        for (int i : {0, 1}) {
          if (level == 4) {
            V hub = securityHub(i);
            g.p = hub - Z * 2.8f;
            g.p.y = section(g.p.z).y;
            g.angle = 0;
            g.look = atan2(hub.y - g.p.y - 1.57f, 2.8f);
            targeting = {};
            scene();
            if (!targeting.track(true, {}, .01f) ||
                targeting.selected != Targeting::machines + i)
              return 227;
            targeting = {};
          }
          if (valid(mount(i)))
            return 141;
          for (int j = 0; j < 3; j++)
            impact({240 + i, 7, mount(i) + Y * 2, X});
          if (sentryDamage(i) < 60)
            return 142;
        }
        g = old;
      }
      for (int step = 0; step < 3; step++) {
        cut = handTime = noticeTime = 0;
        if (needsPanel()) {
          g.p = local(room().depth - 1.4f, .48f);
          if (!valid(g.p) || prompt().empty())
            return 139;
          action();
          if (needsPanel())
            return 140;
          handTime = 0;
        }
        V destination = goal();
        g.p = destination - Z * 1.53f;
        g.p.y = ground(g.p);
        if (!valid(g.p)) {
          g.p = destination - X * 1.6f;
          g.p.y = ground(g.p);
        }
        if (!valid(g.p) || prompt().empty()) {
          fprintf(stderr, "goal %d %d\n", level, step);
          return 65;
        }
        g.angle = atan2(destination.x - g.p.x, destination.z - g.p.z);
        g.look = -.21;
        if (!step) {
          auto prev = g;
          g.p = route(level == 3 ? 81 : level == 2 ? 8 : 5);
          g.angle = level == 2 ? 0 : level == 3 ? -1.16f : -.45f;
          g.look = level == 3 ? .67f : .11f;
          scene();
          overlay();
          record(("vista" + to_string(level) + ".png").c_str());
          g = prev;
          scene();
          overlay();
          record(("scientist" + to_string(level) + ".png").c_str());
        }
        if (step == 1) {
          auto saved = g;
          int alien = role(1) == 1 ? 1 : 2;
          g.p = g.guards[alien].p - Z * 3;
          g.p.y = ground(g.p);
          g.angle = 0;
          g.look = -.14f;
          scene();
          overlay();
          record(("sector" + to_string(level) + ".png").c_str());
          if (level == 5) {
            V head = bones[alien][5].point({0, 1.69, .16});
            impact({100 + alien * 32 + 5, 88, head, Z});
            finishTick(alien, .5f);
            if (g.guards[alien].hp > 0 || !g.bodies[alien].active)
              return 143;
            for (auto &drop : drops)
              drop = {};
          }
          g = saved;
        }
        if (level == 3 && step == 2) {
          auto old = g;
          g.p = route(88);
          V delta = interceptor() - g.p - Y * 1.57f;
          g.angle = atan2(delta.x, delta.z);
          g.look = asin(delta.unit().y);
          scene();
          overlay();
          record("interceptor.png");
          if (!jamming())
            return 226;
          for (int i : {0, 1})
            for (int k = 0; k < 4; k++)
              impact({740 + i, 6, turbine(i), Z});
          if (jamming())
            return 227;
          g = old;
          g.survey[5] |= relayFlag;
        }
        action();
        if (step == 1) {
          if (!hacking)
            return 71;
          scene();
          overlay();
          record("typing.png");
          hackKey(!codeBit(0));
          if (hackIndex)
            return 72;
          for (int j = 0; j < codeLength(); j++)
            hackKey(codeBit(j));
          if (hacking || g.step != 2)
            return 73;
        }
      }
      if (level != 3) {
        if (!travel())
          return 129;
      } else {
        for (int j = 0; j < 510; j++)
          transferTick(.01f);
        if (g.transit != 6)
          return 130;
        action();
      }
    }
    if (screen != 3)
      return 66;
    resume();
    g = State{};
    cut = handTime = noticeTime = 0;
    g.guards[0].hp = 0;
    g.p = g.guards[0].p;
    if (nearbyGun() != 0)
      return 67;
    action();
    if (nearbyGun() != -1 || g.weapon != 1)
      return 68;
    g.p = {0, 0, -8};
    survival(45);
    if (g.cold < .7f)
      return 69;
    for (int i = 0; i < 8; i++)
      g.prints[i] = {
          {i % 2 ? .12f : -.12f, .02f, -7.5f + i * .48f}, 0, 1, i % 2};
    for (auto &f : g.prints)
      if (f.life > 0)
        stampSnow(f.p, f.angle, f.side, false);
    g.look = -.7f;
    scene();
    overlay();
    record("exposure.png");
    g.cold = 0;
    pad.active = true;
    scene();
    overlay();
    record("xbox.png");
    pad.active = false;
    g.cold = .72f;
    for (int i = 0; i < 4; i++) {
      icon(170 + 150 * i, 185, i, false);
      icon(170 + 150 * i, 260, i, true);
    }
    record("glyphs.png");
    g.p = {0, 0, 3};
    survival(16);
    if (g.cold > .01f)
      return 70;
    handTime = drawTime = noticeTime = 0;
    filesystem::remove(savePath);
    g = State{};
    for (float speed : {3.f, 6.f}) {
      g.p = {-3, 2.75f, 19};
      for (int i = 0; i < 40; i++) {
        walkAxis(Z * (-speed / 60));
        followSlope(true, false);
        if (abs(g.p.y - ground(g.p)) > .001f)
          return 250;
      }
      if (abs(g.p.z - (19 - speed * 40 / 60)) > .001f)
        return 251;
    }
    // A jump is consumed once, even across multiple simulation steps.
    g = State{};
    jumpBuffer = .14f;
    for (int i = 0; i < 32; i++)
      update(.01f);
    if (g.p.y < .9f)
      return 41;
    for (int i = 0; i < 85; i++)
      update(.01f);
    if (g.p.y != 0 || g.vy != 0)
      return 42;
    g.p = {-2.8f, 0, -17};
    jumpBuffer = .14f;
    for (int j = 0; j < 65; j++) {
      if (j < 42)
        walkAxis(Z * .037f);
      update(.01f);
    }
    if (abs(g.p.y - 1.5f) > .02f)
      return 207;
    jumpBuffer = .14f;
    for (int j = 0; j < 64; j++) {
      if (j < 60)
        walkAxis(X * (-.03f));
      update(.01f);
    }
    if (abs(g.p.y - 3) > .05f || !(g.loot & cacheMask)) {
      fprintf(stderr, "dock landing %.2f %.2f %.2f loot %d\n", g.p.x, g.p.y,
              g.p.z, g.loot);
      return 209;
    }
    g = State{};
    g.ammo = 7;
    equip(1);
    g.ammo = 17;
    equip(2);
    equip(0);
    if (g.ammo != 7)
      return 43;
    for (int i = 0; i < 3; i++) {
      g = State{};
      g.p = {1, 0, 8.1f};
      g.look = -.076f;
      g.open = g.feed = 1;
      g.shutter = 4;
      equip(i);
      zoom = kick = drawTime = flash = cool = noticeTime = 0;
      playing = true;
      for (auto &d : drops)
        d = {};
      scene();
      overlay();
      record(("weapon" + to_string(i) + ".png").c_str());
      fire();
      if (!g.injury[0].count || g.ammo != guns[i].capacity - 1)
        return 44 + i;
      if (i == 2 && g.injury[0].count < 2)
        return 47;
      for (int t = 0; t < 5; t++)
        update(.01f);
      flash = kick = 0;
      scene();
      record(("strike" + to_string(i) + ".png").c_str());
      if (i == 0) {
        for (auto &drop : drops)
          drop = {};
        scene();
        record("wound.png");
      }
      if (i == 1) {
        int count = g.injury[0].count;
        saveGame();
        g = State{};
        restore();
        filesystem::remove(savePath);
        if (g.weapon != 1 || g.ammo != 29 || g.injury[0].count != count)
          return 48;
      }
    }
    g = State{};
    g.p = {1, 0, 8.1f};
    g.look = -.35f;
    g.angle = .032f;
    scene();
    cool = 0;
    fire();
    if (!g.injury[0].limp)
      return 49;
    impact({107, 32, bones[0][7].point(pivot[7]), Y});
    if (!g.injury[0].arm)
      return 50;
    for (int m = 0; m < 64; m++)
      impact({110, 32, bones[0][10].point(pivot[10]), Y});
    if (g.stainCount < 64)
      return 51;
    for (int t = 0; t < 40; t++)
      update(.01f);
    scene();
    for (auto &d : drops)
      d = {};
    kick = noticeTime = flash = 0;
    g = State{};
    g.p = {1, 0, 6};
    g.look = .018;
    kick = 0;
    scene();
    if (target.target != 105)
      return 7;
    cool = 0;
    fire();
    if (g.guards[0].hp > 0)
      return 8;
    if (g.bodies[0].active || g.finish[0].joint != 5)
      return 214;
    finishTick(0, .18f);
    if (!g.bodies[0].active)
      return 80;
    auto &body = g.bodies[0];
    float standing = body.p[4].y;
    for (int i = 0; i < 50; i++)
      stepBody(0, .01f);
    g.look = -.22f;
    kick = flash = 0;
    scene();
    record("fall.png");
    if (body.p[4].y >= standing)
      return 81;
    saveGame();
    V saved = body.p[4];
    body = {};
    restore();
    filesystem::remove(savePath);
    if (!body.active || (body.p[4] - saved).len() > .001f)
      return 82;
    for (int i = 0; i < 420; i++)
      stepBody(0, .01f);
    for (auto v : body.p)
      if (!isfinite(v.y) || v.y < ground(v) || v.y > .8f)
        return 83;
    g.p = {2.65f, 0, 10};
    g.angle = -.77f;
    g.look = -.59f;
    scene();
    record("settled.png");
    g = State{};
    g.p = {0, 0, 1};
    g.open = 1;
    g.shutter = 4;
    for (int i = 0; i < 3; i++)
      g.guards[i].p = {1.2f * i, 0, 7};
    g.guards[3].p = {4.5f, 0, 11};
    scene();
    if (targeting.seen[3])
      return 84;
    auto aim = [](float x) { return targeting.track(true, {x, 0}, .01f); };
    if (!aim(0) || targeting.selected != 0)
      return 85;
    aim(1);
    aim(1);
    if (targeting.selected != 1)
      return 86;
    aim(0);
    aim(1);
    if (targeting.selected != 2)
      return 87;
    aim(0);
    aim(-1);
    if (targeting.selected != 1)
      return 88;
    for (int i = 0; i < 30; i++)
      aim(0);
    zoom = 1;
    scene();
    overlay();
    record("lock.png");
    thirdPerson = true;
    playing = true;
    targeting.track(true, {0, -.25f}, .01f);
    scene();
    overlay();
    record("shoulder.png");
    if (!chasing || target.target != 137) {
      fprintf(stderr, "head %d\n", target.target);
      return 232;
    }
    thirdPerson = false;
    targeting.track(false, {}, .01f);
    if (targeting.selected != -1)
      return 89;
    g.angle = pi;
    scene();
    if (aim(0))
      return 90;
    g.level = 1;
    g.angle = 0;
    targeting = {}; // The visibility buffer belongs to the previous district.
    targeting.seen[0] = true;
    for (int i = 1; i < 4; i++)
      g.guards[i].hp = 0;
    if (aim(0))
      return 91;
    targeting = {};
    g = State{};
    zoom = 0;
    flash = 0;
    noticeTime = 0;
    g.p = {0, 7, 37};
    g.angle = .4;
    g.stage = 3;
    playing = true;
    scene();
    overlay();
    for (auto &c : pixels)
      c = SDL_SwapBE32((c << 8) | 255);
    stbi_write_png("roof.png", W, H, 4, pixels, W * 4);
    g = State{};
    g.p = {-5, 0, 2};
    g.angle = -pi / 2;
    g.look = .86f;
    scene();
    record("window.png");
    if (target.target < 300 || target.target >= 354)
      return 95;
    impact(target);
    if (!draft(g.p))
      return 96;
    scene();
    record("breach.png");
    g.angle = 0;
    g.look = atan2(7.30f - 1.57f, 3.f);
    g.p = {0, 0, 3};
    scene();
    if (target.target < 354 || target.target >= 364)
      return 97;
    impact(target);
    saveGame();
    g = State{};
    restore();
    filesystem::remove(savePath);
    if (!g.fixtures[55])
      return 98;
    for (int l = 0; l < 10; l++) {
      g = State{};
      g.level = l;
      g.shutter = 4;
      g.open = g.feed = 1;
      for (int i = 0; i < 4; i++)
        g.guards[i].p = {0, 0, 100};
      for (float t : {.17f, .83f})
        for (float x = -.7f; x < 1.3f; x += .05f)
          if (!valid(local(x, t)))
            return 100 + l;
      for (float t = .17f; t < .84f; t += .01f)
        if (!valid(local(1, t)))
          return 104 + l;
      g.p = local(1, .25f);
      g.angle = atan2(devicePos().x - g.p.x, devicePos().z - g.p.z);
      g.look = -.16f;
      caption = 3;
      noticeTime = handTime = 0;
      scene();
      overlay();
      record(("annex" + to_string(l) + ".png").c_str());
      float w = room().depth;
      g.p = local(w - 1.25f, .25f);
      if (valid(local(w + 1, .25f)) || !lockerNear())
        return 131;
      action();
      for (int j = 0; j < 170; j++)
        transferTick(.01f);
      for (float x = w - 1; x < w + 2.45f; x += .1f)
        if (!valid(local(x, .25f)))
          return 132;
      for (int j : {0, 1}) {
        g.p = local(w + 1.24f, j ? .32f : .18f);
        g.angle = j ? 0 : pi;
        if (!l && !j) {
          g.p = local(w + 1.24f, .25f);
          g.look = -.18f;
          scene();
          overlay();
          record("locker.png");
          g.p = local(w + 1.24f, .18f);
        }
        if (!valid(g.p) || cabinetNear() != j) {
          fprintf(stderr, "cabinet %d %d\n", l, j);
          return 155;
        }
        action();
        if (!l && !j) {
          g.p = local(w + 1.24f, .25f);
          g.hatches[0] = 1;
          scene();
          overlay();
          record("opened.png");
        }
        if (!g.outfit.has(j ? 4 : 1, g.level + 1))
          return 156;
        action();
      }
      g.p = local(w + 2, .25f);
      if (!cacheNear())
        return 133;
      action();
      restore();
      if (g.opened || !g.outfit.has(0, l + 1) || !g.outfit.has(4, l + 1))
        return 157;
      if (g.secret != 2 || cacheNear())
        return 134;
      if (bypass()) {
        for (int j = 0; j < 170; j++)
          transferTick(.01f);
        for (float t = .25f; t < .77f; t += .01f)
          if (!valid(local(w + 2, t)))
            return 135;
        for (float x = w + 2; x > w - 1; x -= .1f)
          if (!valid(local(x, .75f)))
            return 136;
      }
      g.p = local(room().depth - 1.4f, .48f);
      if (prompt().empty())
        return 108 + l;
      action();
      if (!used())
        return 112 + l;
      if (l == 0 && g.leaks[2] < 14)
        return 116;
      if (l == 3) {
        screen = 3;
        playing = false;
        scene();
        overlay();
        record("epilogue.png");
      }
      restore();
      if (!used())
        return 117;
      filesystem::remove(savePath);
    }
    g = State{};
    resetFreight();
    playing = true;
    cut = kick = zoom = noticeTime = handTime = 0;
    crouch = false;
    g.open = g.feed = 1;
    g.p = {-7.6, 3, 22};
    g.angle = -.92;
    g.look = -.19;
    auto runFreight = [](int frames) {
      while (frames--)
        updateFreight(1.f / 90);
    };
    runFreight(140);
    scene();
    overlay();
    record("freight.png");
    if (!valid({-7, 3, 22}) || valid({-7, 3, 26}) || valid({-20, 3, 29}))
      return 118;
    g.p = {-9, 3, 21.2};
    g.angle = 0;
    g.look = -.59;
    scene();
    if (!canTakeCargo())
      return 119;
    impact(target);
    runFreight(2);
    if (g.freightRoom.cargo[6].velocity.z < .2f)
      return 126;
    resetFreight();
    g.freightRoom = {};
    runFreight(140);
    scene();
    action();
    if (heldCargo != 6)
      return 120;
    runFreight(40);
    int rounds = g.ammo;
    fire();
    runFreight(7);
    if (g.ammo != rounds || heldCargo != -1 ||
        g.freightRoom.cargo[6].velocity.z < 1)
      return 121;
    resetFreight();
    g.freightRoom = {};
    runFreight(140);
    handTime = 0;
    scene();
    action();
    for (int i = 0; i < 300; i++) {
      float f = (i + 1) / 300.f;
      g.p = {-9 - 8 * max(0.f, 2 * f - 1), 3, 21.2f + 5.4f * min(1.f, 2 * f)};
      g.look = -.05f;
      runFreight(1);
    }
    runFreight(60);
    if (heldCargo != 6 || g.freightRoom.flags)
      return 122;
    action();
    runFreight(210);
    if (!valid({-20, 3, 29}) || g.freightRoom.flags != 1)
      return 123;
    g.freightRoom = {};
    restore();
    runFreight(210);
    if (!freight::loaded(g.freightRoom.cargo, -1) || !valid({-20, 3, 29}))
      return 124;
    g.p = {-21, 3, 29};
    g.hp = 50;
    scene();
    action();
    restore();
    if (g.hp != 85 || canResupply() || g.freightRoom.flags != 3)
      return 125;
    {
      ofstream legacy(savePath, ios::binary);
      legacy.write("PHR8", 4);
      legacy.write((char *)&g, offsetof(State, freightRoom));
    }
    g.hp = 1;
    restore();
    if (g.hp != 85 || g.freightRoom.flags || g.freightRoom.door)
      return 127;
    filesystem::remove(savePath);
    return 0;
  }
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
  window = SDL_CreateWindow("PHREAK / DEAD AIR", SDL_WINDOWPOS_CENTERED,
                            SDL_WINDOWPOS_CENTERED, 1280, 720,
                            SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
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
    float dt = min(.08f, float(now - last) / SDL_GetPerformanceFrequency());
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
      if (ev.type == SDL_WINDOWEVENT &&
          ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST && playing)
        menu(0);
      if (!playing && screen == 5 &&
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
        } else if (ev.motion.x < 325 && ev.motion.y >= 186 &&
                   ev.motion.y < 186 + 29 * choices().size())
          selection = (ev.motion.y - 186) / 29;
      }
      if (playing && !g.sip && !hacking && ev.type == SDL_MOUSEBUTTONDOWN &&
          ev.button.button == SDL_BUTTON_RIGHT)
        reload();
      if (ev.type == SDL_MOUSEBUTTONDOWN &&
          ev.button.button == SDL_BUTTON_LEFT) {
        if (playing)
          shoot = true;
        else if (ev.button.x >= 44 && ev.button.x < 325 && ev.button.y >= 186 &&
                 ev.button.y < 186 + 29 * choices().size()) {
          selection = (ev.button.y - 186) / 29;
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
        if (!playing && screen == 5) {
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
        } else if (key == SDLK_UP || key == SDLK_DOWN)
          hackKey(key == SDLK_UP);
        continue;
      }
      if (key == SDLK_ESCAPE) {
        if (playing || screen)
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
          if (key == SDLK_e || key == SDLK_c)
            releaseGrip();
          if (key == SDLK_SPACE)
            jumpBuffer = .14f;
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
        if (key >= SDLK_1 && key <= SDLK_3)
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
          if (!g.grip.mode && thirdPerson && playing && !g.ride &&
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
    if (pad.shot() && playing)
      shoot = true;
    if (playing)
      for (float remaining = dt; remaining > 0 && playing; remaining -= .01f)
        update(min(.01f, remaining));
    scene();
    if (playing && dischargeRequested && !hacking && !immersed(g.p))
      arcCaster();
    dischargeRequested = false;
    if (playing && g.weapon == 1 &&
        (pad.trigger ||
         (SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_LMASK)))
      shoot = true;
    if (playing && !g.ride && !immersed(g.p) && !g.sip && !g.dropTime &&
        shoot && !g.grip.mode && !handTime && !hacking && !cut)
      fire();
    overlay();
    ambience();
    SDL_UpdateTexture(tex, nullptr, pixels, W * 4);
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, tex, nullptr, nullptr);
    SDL_RenderPresent(renderer);
  }
  if (device)
    SDL_CloseAudioDevice(device);
  pad.close();
  SDL_Quit();
  return 0;
}
