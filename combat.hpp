struct Gun {
  const char *name;
  int capacity, damage, pellets;
  float cycle, reload, recoil, frequency, spread;
};
constexpr Gun guns[] = {{"P12 PISTOL", 12, 29, 1, .21f, 1, .85f, 165, 0},
                        {"V30 SMG", 30, 17, 1, .089f, 1.35f, .58f, 235, 9},
                        {"M6 TWIN", 6, 16, 9, .82f, 1.65f, 1.65f, 84, 39}};
struct Wound {
  V local;
  int joint = 0, gun = 0;
};
struct Injury {
  Wound marks[24]{};
  int count = 0;
  float facing = 0, flinch = 0;
  bool limp = false, arm = false;
};
struct Stain {
  V position;
  float size = 0;
  int tile = 0;
};
struct Basis {
  V o, x, y, z;
  V local(V p) const {
    V v = p - o;
    return {v.dot(x), v.dot(y), v.dot(z)};
  }
  V point(V p) const { return o + x * p.x + y * p.y + z * p.z; }
};
Basis bones[4][22];
U patrol[65536];
float jumpBuffer, drawTime;
struct Drop {
  V p, v;
  float age = 0;
};
Drop drops[192];
unsigned nextDrop;
void spray(V p, V dir, int count, float speed) {
  for (int i = 0; i < count; i++) {
    float a = i * 2.4f;
    V d = dir * (-.5f - i % 4 * .15f) + Y * (.7f + sin(a)) + X * cos(a);
    drops[nextDrop++ % 192] = {p, d * speed, .17f + .02f * (i % 8)};
  }
}
void particles() {
  for (auto &d : drops)
    if (d.age > 0) {
      V p = (d.p - cam).yaw(-yaw).pitch(-pitch);
      if (p.z < .15f)
        continue;
      int x = 400 + lens * p.x / p.z, y = 225 - lens * p.y / p.z;
      for (int a = 0; a < clamp(int(7 / p.z), 1, 4); a++)
        for (int b = 0; b < 2; b++) {
          if (x + b < 0 || x + b >= W || y + a < 0 || y + a >= H)
            continue;
          int k = (y + a) * W + x + b;
          if (depth[k] * p.z < 1)
            pixels[k] = 0xff8b1517;
        }
    }
}
