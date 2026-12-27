#pragma once
#include <array>
namespace freight {
struct Vec {
  float x = 0, y = 0, z = 0;
};
struct Item {
  Vec p, velocity, spin;
  float q[4] = {0, 0, 0, 1};
};
inline constexpr int count = 7;
using Cargo = std::array<Item, count>;
struct Snapshot {
  Cargo cargo{};
  unsigned flags = 0;
  float door = 0;
  Snapshot() {
    Vec points[count] = {{-11, 3.5, 23}, {-12, 3.5, 23}, {-12, 4.5, 23},
                         {-10, 3.5, 29}, {-13, 3.5, 29}, {-15, 3.5, 24},
                         {-9, 3.5, 23}};
    for (int i = 0; i < count; i++)
      cargo[i].p = points[i];
  }
};
inline constexpr Vec plate{-17, 3, 28};
inline constexpr float radius = .36f;
void reset(const Cargo &);
void step(Cargo &, float dt, int held, Vec destination);
void impulse(int i, Vec force, Vec point);
bool loaded(const Cargo &cargo, int held);
} // namespace freight
