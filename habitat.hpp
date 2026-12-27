void surface(V a, V b, V c, V d, int mat, float l = 1) {
  float u = max(1.f, (b - a).len() / 3), v = max(1.f, (d - a).len() / 3);
  tri({a, 0, v}, {b, u, v}, {c, u, 0}, mat, l);
  tri({a, 0, v}, {c, u, 0}, {d, 0, 0}, mat, l);
}
#include "annex.hpp"
#include "landmarks.hpp"
void habitat() {
  landmarks();
  const auto &m = mission();
  for (int i = 0; i < 9; i++) {
    auto a = m.path[i], b = m.path[i + 1];
    V l{a.x - a.r, a.y, a.z}, r = l + X * (2 * a.r), L{b.x - b.r, b.y, b.z},
                              R = L + X * (2 * b.r);
    surface(l, r, R, L, a.h ? (g.level == 2 ? 61 : 5) : 48, a.h ? .94f : 1.25f);
    for (int side : {-1, 1}) {
      V p = side < 0 ? l : r, q = side < 0 ? L : R;
      if (i == room().span && side == room().side) {
        surface(p + Y * 3.5f, q + Y * 3.5f, q + Y * a.h, p + Y * a.h, 7);
        continue;
      }
      if (!a.h) {
        V peak = p + Y * (5 + 3 * sin(i * 5.f + side)) + X * (side * 4.f);
        V end = q + Y * (5 + 3 * sin((i + 1) * 5.f + side)) + X * (side * 4.f);
        surface(p, q, end, peak, g.level == 1 ? 49 : 50);
        pipe(p, p + Y * 2.8f, .07f, 6);
        pipe(p + Y * 2.8f, p + Y * 3, .14f, 63, 2);
      } else {
        V w = Y * (a.h * .63f), inset = X * (-side * 1.2f);
        surface(p, q, q + w, p + w, g.level == 1 ? 49 : 52);
        surface(p + w, q + w, q + Y * a.h + inset, p + Y * a.h + inset, 7, .6);
        pipe(p, p + w, .15f, 4);
        pipe(p + w, p + Y * a.h + inset, .16f, 4);
        for (float h : {.3f, .6f})
          pipe(p + w - Y * h, q + w - Y * h, .086f, 4);
        for (int j = 0; j < 3; j++) {
          V start = p + (q - p) * ((j + .2f) / 3) - X * (side * .16f);
          glass(i * 6 + (side > 0 ? 3 : 0) + j, start + Y * .54f,
                (q - p) * .19f, Y * 1.8f);
        }
      }
    }
    if (a.h) {
      surface(l + Y * a.h, r + Y * a.h, R + Y * a.h, L + Y * a.h, 7, .42);
      pipe(l + Y * a.h, r + Y * a.h, .18f, 4);
      lamp(54 + i, route(a.z) + V{-1, a.h - .38f, 0}, {2, .18, .35});
    }
    if (i == 0 || a.h != m.path[i - 1].h) {
      for (int side : {-1, 1}) {
        V base = route(a.z) + X * (side * 2.25f);
        pipe(base, base + Y * 3.6f, .19f, 6);
      }
      pipe(route(a.z) + V{-2.25, 3.6, 0}, route(a.z) + V{2.25, 3.6, 0}, .23f,
           4);
    }
  }
  for (auto o : m.props) {
    V p{o.x, section(o.z).y, o.z};
    pipe(p, p + Y * o.h, o.r, g.level == 1 ? 49 : g.level == 2 ? 62 : 7, 1.16);
    for (float y : {.2f, o.h - .2f})
      pipe(p + Y * y, p + Y * (y + .2f), o.r + .06f, 4);
    if (g.level == 3) {
      V u = p + Y * o.h;
      for (int i = 0; i < 8; i++)
        pipe(u, u + X.roll(i * pi / 4) * 2 + Z * .8f, .06, 9);
    }
  }
  for (int i : {0, 9}) {
    if (i == 0 || g.level < 3)
      continue;
    auto a = m.path[i];
    quad(route(a.z) - X * a.r, X * (2 * a.r), Y * 5, 54);
  }
  terminal(consoleAt(1), true);
  terminal(consoleAt(2), false);
}
void weaponDrops() {
  for (int i = 0; i < 4; i++)
    if (!role(i) && g.guards[i].hp <= 0 && !(g.taken >> i & 1)) {
      int gun = gunType(i);
      V p = g.guards[i].p + V{-.2f, .16f + .025f * sin(clockTime * 3), .24f};
      pipe(p, p + X * (gun ? .65f : .29f), .046f, 42, 1.8f);
      pipe(p, p - Y * .15f, .036f, 33);
      if (gun == 2) {
        pipe(p + Y * .072f, p + Y * .072f + X * .65f, .04f, 42);
        pipe(p - X * .24f, p, .067f, 43);
      }
      if (gun == 1)
        box(p + V{.14, -.14, -.04}, {.08, .22, .08}, 33);
    }
}
