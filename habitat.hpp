void surface(V a, V b, V c, V d, int mat, float l = 1) {
  float u = (b - a).len() / 2.6f, v = (d - a).len() / 2.6f;
  tri({a, 0, v}, {b, u, v}, {c, u, 0}, mat, l);
  tri({a, 0, v}, {c, u, 0}, {d, 0, 0}, mat, l);
}
#include "game/fabrication.hpp"
#include "game/kits.hpp"
#include "game/massif.hpp"
#include "game/refuges.hpp"
#include "game/atriums.hpp"
#include "game/structures.hpp"
#include "game/envelope.hpp"
#include "architecture.hpp"
#include "annex.hpp"
#include "district.hpp"
#include "flank_draw.hpp"
#include "landmarks.hpp"
// A displaced snow skin over the existing hard floor. Fade at doors and
// survey seams so the mesh meets adjoining hard surfaces without cracks.
void snowBank(V l, V r, V L, V R) {
  int across = clamp(int(max(r.x - l.x, R.x - L.x) * 4), 12, 96);
  float length = L.z - l.z;
  if (l.z > cam.z + 49 || L.z < cam.z - 49)
    return;
  int rows = max(2, int(length * 4));
  Point strip[97];
  bool was = captureCover;
  captureCover = false;
  for (int j = 0; j <= rows; j++) {
    float t = float(j) / rows;
    V left = l + (L - l) * t, right = r + (R - r) * t;
    Point previous{}, diagonal{};
    for (int i = 0; i <= across; i++) {
      V p = left + (right - left) * (float(i) / across);
      float edge = clamp(
          min({t * length, (1 - t) * length, p.x - left.x, right.x - p.x}) *
              1.3f,
          0.f, 1.f);
      p.y += edge * powder::depthAt(p) * (1 - .94f * powder::sink(p.x, p.z));
      Point q{p, p.x * .44f, p.z * .44f};
      if (j && i) {
        tri(diagonal, strip[i], q, 48, 1);
        tri(diagonal, q, previous, 48, 1);
      }
      if (j)
        diagonal = strip[i];
      strip[i] = previous = q;
    }
  }
  captureCover = was;
}
void habitat() {
  if (!kits::baking){
    khumbu::ledges();
    landmarks();
  }
  if (g.level == 7)
    kits::draw("clinic", structure::clinic);
  if (g.level == 3)
    structure::rescue();
  const auto &m = mission();
  for (int i = 0; i < 9; i++) {
    auto a = m.path[i], b = m.path[i + 1];
    V l{a.x - a.r, a.y, a.z}, r = l + X * (2 * a.r), L{b.x - b.r, b.y, b.z},
                              R = L + X * (2 * b.r);
    int deck = !a.h ? 48 : i == 0 ? 5 : i >= 7 ? plan().ceiling : plan().deck;
    if (g.level == 4 && a.h)
      deck = 199;
    if (g.level == 7 && a.h && i < 3)
      deck = 196;
    if (g.level == 2 && a.h && i < 3)
      deck = 198;
    if (g.level == 5 && (i == 3 || i == 4))
      deck = 196;
    if (a.h)
      kits::draw("span" + to_string(i), [&] {
        surface(l, r, R, L, deck, deck == 196 ? .80f : 1.17f);
        structure::roof(a, b, i);
        if (!(g.level == 5 && (i == 3 || i == 4)))
          trusses(a, b, i);
      });
    else if (powder::deep())
      snowBank(l, r, L, R);
    else
      surface(l, r, R, L, deck, deck == 196 ? .80f : a.h ? 1.17f : 1.25f);

    for (int side : {-1, 1}) {
      if (g.level == 5 && i == 3 && side < 0) {
        quad(l, Z * 24, Y * 4, 199, 1, 2);
        quad(l + Y * 4, Z * 17.7f, Y * 5, 199, 1, 2);
        quad(l + Y * 4 + Z * 20.9f, Z * 3.1f, Y * 5, 199, 1, 2);
        quad(l + Y * 7.1f + Z * 17.7f, Z * 3.2f, Y * 1.9f, 199, 1, 2);
        continue;
      }
      if (g.level == 4 && i == 4 && side < 0) {
        for (auto seg :
             {pair<float, float>{85, 86.3f}, {89.7f, 99.3f}, {102.7f, 104}})
          quad({-16, -10, seg.first}, Z * (seg.second - seg.first), Y * 5, 122,
               1.2, 2);
        for (float z : {88.f, 101.f}) {
          box({-16.12f, -6.75f, z - 1.7f}, {.24f, 1.75f, 3.4f}, 7);
          quad({-15.97f, -6.68f, z - 1.59f}, Z * 3.18f, Y * 1.56f, 168, 1.4);
        }
        continue;
      }
      if (g.level == 5 && i == 4 && side > 0)
        continue;
      V p = side < 0 ? l : r, q = side < 0 ? L : R;
      if (auto h = hall::plan(); h && h->span == i && h->side == side) {
        hall::draw(*h, p, q, a.h);
        continue;
      }
      if (g.level >= 4 && i == 6 && side == spur().side) {
        drawFlank(a.h ? a.h : 5);
        continue;
      }
      if (i == room().span && side == room().side) {
        surface(p + Y * 3.5f, q + Y * 3.5f, q + Y * a.h, p + Y * a.h, 7);
        continue;
      }
      // Carry the descending terrain down to the same rock bed on both
      // sides, so higher spans have a solid silhouette from below.
      surface(p, q, q - Y * 30, p - Y * 30, 50, .68);
      if (!a.h) {
        mountain(a, b, side);
        pipe(p, p + Y * 2.8f, .07f, 6);
        pipe(p + Y * 2.8f, p + Y * 3, .14f, 63, 2);
      } else {
        kits::draw("wall" + to_string(2 * i + (side > 0)),
                   [&] { envelope::bay(p, q, side, a.h, cladding(i)); });
        if ((g.level == 2 || g.level == 6 || g.level == 3 || g.level == 9 ||
             (g.level == 7 && i == 1)) &&
            a.h <= 6 && (side > 0 || i % 2))
          for (int j = 0; j < 3; j++) {
            V start = p + (q - p) * ((j + .2f) / 3) - X * (side * .16f);
            glass(i * 6 + (side > 0 ? 3 : 0) + j, start + Y * .54f,
                  (q - p).unit() * min(2.3f, (q - p).len() * .19f), Y * 1.8f);
          }
      }
    }
    if (i == 0 || i == 8) {
      V edge = i == 0 ? l : L;
      float width = i == 0 ? a.r : b.r;
      quad(edge - Y * 30, X * (2 * width), Y * 30, 50, .63, 3);
    }
    if (a.h) {

      float tie = a.h + (g.level == 5 && i == 4 ? 2.7f : 0.f);
      float inset = tie > a.h ? 2.f : 0.f;
      pipe(l + Y * tie + X * inset, r + Y * tie - X * inset, .18f, 4);
      lamp(54 + i, route(a.z) + V{-1, tie - .38f, 0}, {2, .18, .35});
    }
    if (bulkhead(i)) {
      kits::draw("gate" + to_string(i), [&] {
        float high = max(a.h, m.path[i - 1].h);
        auto gate = portal(i);
        V mid{gate.x, a.y, a.z};
        float height = min(high - .16f, g.level == 7   ? 2.55f
                                        : g.level == 4 ? 3.76f
                                                       : 3.12f);
        for (float side : {-1.f, 1.f}) {
          V base = mid + X * (side * gate.r);
          float end = a.x + side * a.r;
          box({min(base.x, end), base.y, base.z - .16f},
              {abs(end - base.x), high, .32f}, cladding(i), 1.14, 2);
          box(base + V{-.12, 0, -.19}, {.24, height, .38}, 9, 1.3, .86);
          quad(base + V{-.094, .7, -.2}, X * .188, Y * .96, 6, 1.4, .65);
        }
        if (!a.h || !m.path[i - 1].h)
          envelope::facade(mid, gate.r, high, height, a.h ? -1.f : 1.f, a.r);
        V top = mid + V{-gate.r, height, 0};
        box(top - Z * .16f, {2 * gate.r, high - height, .32f}, plan().ceiling,
            1.1, 2);
        box(top + V{-.12, -.1, -.2}, {2 * gate.r + .24f, .23, .4}, 4, 1.2, 1);
        box(mid + V{-.72f, height - .09f, -.23f}, {1.44, .086, .46},
            i < 5 ? 94 : 110, 2.25);
      });
    }
  }
  kits::draw("plant", [&] {
    for (auto o : m.props) {
      V p{o.x, section(o.z).y, o.z};
      if (g.level == 4) {
        for (float y : {.3f, o.h - .5f})
          pipe(p + Y * y, p + Y * (y + .2f), o.r + .09f, 6);
        quad(p - X * o.r * .65f - Z * (o.r + .1f) + Y * 1.2f, X * o.r * 1.3f,
             Y * o.r * 1.3f, 141, 1.5);
      }
      pipe(p, p + Y * o.h, o.r, g.level == 1 ? 49 : 7, 1.16);
      if (g.level != 1)
        for (float y : {.2f, o.h - .2f})
          pipe(p + Y * y, p + Y * (y + .2f), o.r + .06f, 4);
      if (g.level == 3) {
        V u = p + Y * o.h;
        for (int i = 0; i < 8; i++)
          pipe(u, u + X.roll(i * pi / 4) * 2 + Z * .8f, .06, 9);
      }
    }
    for (int i : {0, 9}) {
      if (i == 0 || g.level != 3)
        continue;
      auto a = m.path[i];
      quad(route(a.z) - X * a.r, X * (2 * a.r), Y * 5, 54);
    }
  });
  if (kits::baking)
    return;
  terminal(consoleAt(1), true);
  terminal(consoleAt(2), false);
}
void weaponDrops() {
  for (int i = 0; i < 4; i++)
    if (!role(i) && g.guards[i].hp <= 0 && !(g.taken >> i & 1)) {
      int gun = gunType(i);
      V p = g.guards[i].p + V{-.2f, .16f + .025f * sin(clockTime * 3), .24f};
      if (divide::active())
        p = divide::taking == divide::firearm + i
                ? divide::itemPath(divide::taking)
                : divide::gunAt(i);
      if (gun >= 3) {
        fieldGun(gun, p + Y * .1f, X, Y);
        continue;
      }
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
