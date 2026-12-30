#pragma once
#include <SDL.h>
#include <cstdint>
#include <memory>
#include <vector>

namespace gpu {
constexpr unsigned width = 800, height = 450, atlasSide = 2048;
struct Vec {
  float x, y, z, w;
};
struct Vertex {
  Vec position, tex;
}; // bind xyz, palette row, uv, tile, primitive
struct Globals {
  Vec viewport, projection, source;
  Vec rows[3072];
};
struct Pixel {
  uint32_t tag;
  float light;
  float inverseDepth = 0;
  uint32_t deferred = 0;
};
struct Frame {
  Globals constants{};
  std::vector<Vertex> vertices;
  std::vector<Pixel> visible = std::vector<Pixel>(width * height);
  unsigned count = 0, culled = 0, skinned = 0;
};
static_assert(sizeof(Vertex) == 32 && sizeof(Globals) < 65536);
struct Device {
  virtual ~Device() = default;
  virtual bool draw(SDL_Renderer *, const Frame &) = 0;
  virtual const char *name() const = 0;
};
#if defined(_WIN32) || defined(__APPLE__)
std::unique_ptr<Device> create(SDL_Renderer *, const uint32_t *);
#else
inline std::unique_ptr<Device> create(SDL_Renderer *, const uint32_t *) {
  return {};
}
#endif
} // namespace gpu
