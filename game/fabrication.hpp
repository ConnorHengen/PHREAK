// A closed extruded section with a recessed underside, folded edge and bevel.
// Top and bottom elevations come from the same coordinates used by collision.
namespace fabrication {
void span(V origin, V width, V run, int material, float light = 1) {
  auto section = [&](V p) {
    V w = width.unit();
    return array<V, 8>{p,
                       p + width,
                       p + width + w * .045 - Y * .06,
                       p + width + w * .045 - Y * .19,
                       p + width - w * .08 - Y * .29,
                       p + w * .08 - Y * .29,
                       p - w * .045 - Y * .19,
                       p - w * .045 - Y * .06};
  };
  auto a = section(origin), b = section(origin + run);
  quad(origin, width, run, material, light, 1.65);
  for (int j = 1; j < 8; j++) {
    int k = (j + 1) % 8;
    quad(a[j], a[k] - a[j], run,
         j == 4             ? 126
         : j == 2 || j == 6 ? 232
                            : 120,
         j == 4 ? .72f : 1.32f, 1.47);
  }
  for (auto &cap : {a, b}) {
    V c = (cap[0] + cap[1]) * .5 - Y * .14;
    auto uv = [&](V p) {
      return Point{p, (p - c).dot(width.unit()), (p - c).y * 2};
    };
    for (int j = 0; j < 8; ++j)
      tri(uv(c), uv(cap[j]), uv(cap[(j + 1) % 8]), 232, 1.22);
  }
  if (abs(run.y) > .05f) {
    // Tread stripes lie on a continuous inclined face.
    int count = max(1, int(round(abs(run.y) / .18f)));
    for (int j = 0; j < count; j++) {
      V start = origin + run * ((j + .1f) / count) + Y * .004;
      quad(start, width, run * (.19f / count), 6, 1.64, .52);
      quad(start + run * (.19f / count), width, run * (.11f / count), 126, .64,
           .6);
    }
  }
}
bool visible(V c, float radius) {
  if (kits::baking || optics::wet)
    return true;
  V d = c - cam;
  float z = d.dot(cameraAxis);
  return z + radius > .045f &&
         abs(d.dot(rightAxis)) * lens <=
             401 * z + radius * sqrt(lens * lens + 401 * 401) &&
         abs(d.dot(upAxis)) * lens <=
             226 * z + radius * sqrt(lens * lens + 226 * 226);
}
} // namespace fabrication

namespace fabrication {
// Bevelled equipment shell with inset toe, face rails and a rolled top lip.
// Keep its outer extents identical to the original equipment footprint.
void casework(V base, V size, int material, float gain, float repeat) {
  float w = size.x, d = size.z, h = size.y;
  float r = min({.115f, w * .18f, d * .18f, h * .12f});
  auto corner = [&](int i, float y, float inset) {
    float l = inset, b = d - inset, s = w - inset;
    V ring[] = {{l + r, y, l}, {s - r, y, l}, {s, y, l + r}, {s, y, b - r},
                {s - r, y, b}, {l + r, y, b}, {l, y, b - r}, {l, y, l + r}};
    return base + ring[i % 8];
  };
  float height[] = {0, r * .8f, 1.34f * r, h - r, h - r * .47f, h};
  float recess[] = {r * .41f, r * .41f, 0, 0, r * .08f, r * .56f};
  for (int j = 0; j < 8; j++) {
    for (int k = 0; k < 5; k++) {
      auto point = [&](int n, int band) {
        V p = corner(n, height[band], recess[band]);
        return Point{p,
                     ((j == 0 || j == 4) ? p.x - base.x
                      : j % 2            ? (n - j) * r
                                         : p.z - base.z) /
                         repeat,
                     (h - height[band]) / repeat};
      };
      auto a = point(j, k), b = point(j + 1, k), c = point(j + 1, k + 1),
           e = point(j, k + 1);
      int t = k == 2 ? material : k == 0 ? 126 : 232;
      float light = gain * (j % 2 ? .83f : 1.f);
      tri(a, b, c, t, light);
      tri(a, c, e, t, light);
    }
    for (int k : {0, 5}) {
      auto vertex = [&](V p) {
        return Point{p, (p.x - base.x) / repeat, (p.z - base.z) / repeat};
      };
      V c = base + V{w * .5f, height[k], d * .5f};
      tri(vertex(c), vertex(corner(j, height[k], recess[k])),
          vertex(corner(j + 1, height[k], recess[k])), material, gain);
    }
  }
}
} // namespace fabrication
