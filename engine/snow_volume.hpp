// Sparse metre tiles, 5 cm columns, twelve strata. Values are units of
// snow mass, with separate loose and compacted fractions per voxel.
struct SnowVolume {
  static constexpr int width = 20, layers = 12, loose = 48;
  struct Cell {
    unsigned char mass = loose, ice = 0;
  };
  Cell cells[width][width][layers];
  float surface[width][width]{};
  void settle(int x, int z) {
    auto &column = cells[z][x];
    for (int y = 1; y < layers; y++) {
      Cell &a = column[y - 1], &b = column[y];
      int gap = max(0, loose + int(a.ice) * 2 / 3 - int(a.mass));
      int moved = min(gap, int(b.mass) - b.ice);
      a.mass += moved;
      b.mass -= moved;
    }
    float height = 0;
    for (auto c : column)
      height += (c.mass - c.ice + c.ice / 3.f) / loose;
    surface[z][x] = (layers - height) / layers;
  }
  void compact(float x, float z, float c, float s, float strength) {
    for (int j = 0; j < width; j++)
      for (int i = 0; i < width; i++) {
        float dx = (i + .5f) / width - x, dz = (j + .5f) / width - z;
        float u = (dx * c - dz * s) / .11f, v = (dx * s + dz * c) / .225f;
        float force = clamp(1.3f - u * u - v * v, 0.f, 1.f);
        if (!force)
          continue;
        int side = clamp(i + (dx >= 0 ? 3 : -3), 0, width - 1);
        int row = clamp(j + (dz >= 0 ? 2 : -2), 0, width - 1);
        int load = int(strength * force * 2.7f);
        for (int k = layers - 1; k >= 0 && load > 0; --k) {
          Cell &p = cells[j][i][k], &q = cells[row][side][k];
          int moved = min(load, int(p.mass) - p.ice);
          int pushed = min(moved / 5, 128 - int(q.mass));
          p.mass -= pushed;
          p.ice += moved - pushed;
          q.mass += pushed;
          load -= moved;
        }
        settle(i, j);
        settle(side, row);
      }
  }
  float compression(float x, float z) const {
    float u = clamp(x * width - .5f, 0.f, width - 1.001f);
    float v = clamp(z * width - .5f, 0.f, width - 1.001f);
    int i = int(u), j = int(v);
    auto line = [&](int r) {
      return surface[r][i] + (u - i) * (surface[r][i + 1] - surface[r][i]);
    };
    return line(j) + (v - j) * (line(j + 1) - line(j));
  }
};
