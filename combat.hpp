struct Gun {
  const char *name;
  int capacity, damage, pellets;
  float cycle, reload, recoil, frequency, spread;
};
constexpr Gun guns[] = {{"P12 PISTOL", 12, 29, 1, .21f, 1, .85f, 165, 0},
                        {"V30 SMG", 30, 17, 1, .089f, 1.35f, .58f, 235, 9},
                        {"M6 TWIN", 6, 16, 9, .82f, 1.65f, 1.65f, 84, 39},
                        {"R6 MAGNUM", 6, 67, 1, .44f, 1.46f, 1.44f, 114, 0},
                        {"C24 CARBINE", 24, 24, 1, .119f, 1.48f, .72f, 285, 5},
                        {"S5 LONGSHOT", 5, 126, 1, .91f, 2.05f, 1.8f, 76, 0},
                        {"ION DRIVER", 10, 46, 1, .31f, 1.73f, .47f, 768, 0},
                        {"F40 CYCLONE", 40, 9, 4, .15f, 2.24f, .92f, 128, 25}};
constexpr int weaponCount = sizeof guns / sizeof guns[0];
int gunIcon(int i) { return i < 3 ? 60 + i : 63 + i; }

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
U patrol[512*512];
float jumpBuffer, drawTime;
struct Drop {
  V p, v;
  float age = 0;
  U color = 0;
};
Drop drops[192];
Drop projectiles[37];
unsigned nextDrop;
void spray(V p, V dir, int count, float speed, bool alien = false) {
  for (int i = 0; i < count; i++) {
    float a = i * 2.4f;
    V d = dir * (-.5f - i % 4 * .15f) + Y * (.7f + sin(a)) +
          dir.cross(Y).unit() * cos(a);
    drops[nextDrop++ % 192] = {
        p - dir * .07f, d * speed, .32f + .026f * (i % 8),
        alien ? 0xff91be24u : (i % 2 ? 0xffda1722u : 0xff650812u)};
  }
}
void particles() {
  for (auto &d : drops)
    if (d.age > 0) {
      V p = (d.p - cam).yaw(-yaw).pitch(-pitch);
      if (p.z < .15f)
        continue;
      int x = 400 + lens * p.x / p.z, y = 225 - lens * p.y / p.z;
      V v = d.v.yaw(-yaw).pitch(-pitch);
      float length = clamp(8.f / p.z, 1.f, 4.f);
      float scale = length / max(.1f, hypot(v.x, v.y));
      for (int j = 0; j <= int(length); j++) {
        int u = x + int(j * v.x * scale / length),
            w = y - int(j * v.y * scale / length);
        if (u < 1 || u >= W - 1 || w < 1 || w >= H - 1)
          continue;
        int k = w * W + u;
        if (depth[k] * p.z < 1) {
          float alpha = min(.95f, d.age * 7);
          pixels[k] = composite(pixels[k], d.color, alpha);
          if (j < length * .6f && p.z < 7 && depth[k + 1] * p.z < 1)
            pixels[k + 1] =
                composite(pixels[k + 1], shade(d.color, .72), alpha);
        }
      }
    }
}
