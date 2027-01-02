// Front end shared by the reference rasterizer and the native visibility pass.
#include "device.hpp"
namespace gpu {
Frame frame;
bool nativeLighting = false;
bool capture = false, dither = true, shadows = true, diagnostics = false;
unsigned current = 0, rows = 0, skinBase = 0;
struct Source {
  V p;
  int joint;
};
Source bind[3];
bool skin = false;
vector<Vertex> submitted;
vector<unsigned char> seen;
U previous[N];
constexpr int clothTile[]={16,17,18,19,20,21,116,117,118,119,64,65,152,153,154,155};
bool enabled[256]{};
vector<U> tiles;
void pack(int first, int count, const U *src, int stride, int cols, int side,
          int inset) {
  for (int i = 0; i < count; i++) {
    int t = first + i;
    enabled[t] = true;
    for (int y = 0; y < 128; y++)
      for (int x = 0; x < 128; x++) {
        int ss = side - 2 * inset;
        int sx = i % cols * side + inset + x * ss / 128,
            sy = i / cols * side + inset + y * ss / 128;
        tiles[(128 * (t / 16) + y) * atlasSide + 128 * (t % 16) + x] =
            src[sy * stride + sx];
      }
  }
}
void materials() {
  tiles.resize(atlasSide * atlasSide);
  pack(0, 16, atlas, 256, 4, 64, 2);
  pack(22, 4, dock, 256, 2, 128, 1);
  pack(26, 6, portraitTiles, 384, 3, 128, 1);
  pack(32, 12, patrol, 512, 4, 128, 2);
  pack(48, 16, arctic, 256, 4, 64, 1);
  pack(48, 1, firnTile, 128, 1, 128, 0);
  enabled[56] = false;
  pack(80, 16, detail, 256, 4, 64, 1);
  pack(96, 16, evidenceAtlas, 256, 4, 64, 1);
  pack(112, 4, tubing, 128, 2, 64, 1);
  pack(120, 16, finishes, 256, 4, 64, 1);
  for (int row = 0; row < 4; row++) {
    enabled[156 + row] = true;
    for (int y = 0; y < 128; y++)
      for (int x = 0; x < 128; x++)
        tiles[(9 * 128 + y) * atlasSide + (12 + row) * 128 + x] =
            trimSheet[(row * 128 + y) * 512 + x * 4];
  }
  pack(136, 16, cityAtlas, 512, 4, 128, 1);
  for (int i = 0; i < 4; i++)
    pack(160 + i * 16, 16, retail[i], 512, 4, 128, 2);
  for (int i : {168, 169, 176, 177, 178, 179, 180, 181, 182, 183, 200, 201})
    enabled[i] = false;
  pack(230, 4, utility, 256, 2, 128, 1);
  pack(66, 14, shellMaps[0], 512, 4, 128, 2);
  pack(234, 16, fabric, 512, 4, 128, 3);
  enabled[223] = false;
  for(int i=0;i<3;i++){
    pack(176+i,1,complexions+i*128,384,1,128,1);
    enabled[176+i]=false;
  }
  // Reuse atlas locations of CPU-only effects without enabling those effects.
  for(int i=0;i<16;i++){
    int t=clothTile[i];
    pack(t,1,textiles+i%4*128+i/4*128*512,512,1,128,2);
    enabled[t]=false;
  }
}
void row(V axis, const Basis &b) {
  frame.constants.rows[rows++] = {axis.dot(b.x), axis.dot(b.y), axis.dot(b.z),
                                  axis.dot(b.o - cam)};
}
void palette(const Basis &b) {
  row(rightAxis, b);
  row(upAxis, b);
  row(cameraAxis, b);
}
void start() {
  frame.constants.source = {};
  submitted.clear();
  frame.vertices.clear();
  frame.count = frame.culled = frame.skinned = 0;
  if (!capture)
    return;
  fill(frame.visible.begin(), frame.visible.end(), Pixel{});
  rows = 0;
  palette({{}, X, Y, Z});
  frame.constants.projection = {lens / 400, lens / 225, dither ? 1.f : 0.f, 0};
}
void skeleton(const Basis *rig) {
  skinBase = 0;
  if (!capture || rows + 66 > 3072)
    return;
  skinBase = rows;
  for (int j = 0; j < 22; j++)
    palette(rig[j]);
}
template <class T> void skinTriangle(const T *vertices) {
  // Mixed-weight triangles already have world positions from the hit pass.
  if (!capture || !skinBase || vertices[0].blend || vertices[1].blend || vertices[2].blend)
    return;
  for (int j = 0; j < 3; j++)
    bind[j] = {vertices[j].p, vertices[j].joint};
  skin = true;
}
void submit(Point a, Point b, Point c, int tile) {
  current = 0;
  bool cloth=tile>=258 && tile<277;
  if(cloth)tile=tile>=274 ? 176+tile-274 : clothTile[tile-258];
  if (capture && !viewmodel && !marking && unsigned(tile) < 256 &&
      (cloth || enabled[tile]) &&
      !(id >= 100 && id < 228 && g.injury[(id - 100) / 32].count)) {
    current = unsigned(submitted.size() / 3 + 1);
    int j = 0;
    for (auto &v : {a, b, c}) {
      V p = skin ? bind[j].p : v.p;
      unsigned base = skin ? skinBase + 3 * bind[j].joint : 0;
      submitted.push_back({{p.x, p.y, p.z, float(base)},
                           {v.u, v.v, float(tile), float(current)}});
      ++j;
    }
  }
  skin = false;
}
void finish(bool gameplay) {
  if (!capture)
    return;
  seen.assign(submitted.size() / 3 + 1, 0);
  if (!gameplay)
    return;
  for (int i = 0; i < N; i++) {
    auto &v = frame.visible[i];
    if (!v.tag)
      continue;
    if (previous[i] != pixels[i]) {
      v.tag = 0;
      continue;
    }
    seen[v.tag] = 1;
  }
  for (unsigned i = 1; i < seen.size(); i++)
    if (seen[i]) {
      auto p = submitted.begin() + 3 * (i - 1);
      frame.vertices.insert(frame.vertices.end(), p, p + 3);
      if (p->position.w)
        frame.skinned++;
    }
}
} // namespace gpu
