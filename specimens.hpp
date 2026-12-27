constexpr int nursery = 9, cylinders = 6, specimens = 8;
struct Specimen {
  V p{};
  float age = 0, yaw = 0, gait = 0, bite = 0, hit = 0;
  int hp = 64;
};
constexpr V vats[cylinders] = {{-3, 0, 36}, {3, 0, 39},  {-3, 0, 43},
                               {3, 0, 50},  {1, 0, 115}, {7, 0, 120}};
struct Brood {
  Specimen members[specimens]{};
  Brood() {
    for (int i = 0; i < specimens; i++) {
      auto &s = members[i];
      s.hp = i % 2 ? 90 : 58;
      if (i < cylinders)
        s.p = vats[i] + Y * 1.68;
      else {
        s.p = i == 6 ? V{1, 0, 24} : V{4, 0, 128};
        s.age = 3;
      }
      s.yaw = pi;
    }
  }
};
