void terminal(V p, bool relay) {
  id = relay ? 10 : 20;
  box(p + V{-.58, 0, 0}, {1.16, 1.65, .6}, 4);
  int mask = g.damage >> (relay ? 0 : 3);
  for (int j = 0; j < 3; j++) {
    id++;
    float bottom[] = {.96f, .62f, .02f}, height[] = {.68f, .34f, .60f};
    quad(p + V{-.57f, bottom[j], -.012f}, X * 1.14f, Y * height[j],
         16 + j + ((mask >> j & 1) ? 3 : 0));
  }
  id = 0;
}
#include "cold.hpp"
#include "fixtures.hpp"
#include "sentry.hpp"
#include "interceptor.hpp"
#include "lockers.hpp"
#include "habitat.hpp"
#include "steam.hpp"
#include "lab_draw.hpp"
#include "hollow.hpp"
#include "threats.hpp"
#include "targeting.hpp"
#include "galleries.hpp"
#include "yard.hpp"
#include "passage.hpp"
#include "freight.hpp"
#include "aquatic.hpp"
#include "court.hpp"
#include "mall.hpp"
#include "locals.hpp"
#include "plaza.hpp"
#include "snacks.hpp"
#include "wings.hpp"
#include "archive.hpp"
#include "caches.hpp"
void arrivalDeck() {
  kits::draw("receiving-hall", [] {
    for (int s : {-1, 1}) {
      float x = s * 7;
      if (s < 0) {

        quad({x, 0, -1}, Z * 22, Y * 8, 1, 1, 3);
        quad({x, 3, 24}, Z * 4, Y * 5, 1, 1, 3);
        quad({x, 3, 31}, Z, Y * 5, 1, 1, 3);
        quad({x, 5, 20}, Z * 12, Y * 3, 1, 1, 3);
        for (float z : {21.f, 28.f}) {
          quad({x, 3.02, z}, X * .45, Z * 3, 6, 1, .55);
          box({x, 4.97, z}, {.12, .13, 3}, 110, 1.7);
        }
      } else {
        quad({x, 0, -1}, Z * 2, Y * 8, 1, 1, 3);
        quad({x, 3.5f, 1}, Z * 17, Y * 4.5f, 1, 1, 3);
        quad({x, 0, 18}, Z * 14, Y * 8, 1, 1, 3);
      }
      quad({x * .995f, 5, 20}, Z * 12, Y * 2, 13, 1, 2);
      for (int z = 0; z <= 32; z += 4) {
        if (s > 0 && (z == 4 || z == 16))
          continue;
        box({x * .96f - .16f, 0, float(z)}, {.32, 8, .35}, 0, 1, 2);
        pipe({x * .91f, 0, float(z)}, {x * .91f, 8, float(z)}, .105, 4);
      }
      for (int i = 0; i < 3; i++)
        pipe({x * .83f, 7 - i * .38f, 0}, {x * .83f, 7 - i * .38f, 32}, .145,
             4);
      box({s < 0 ? -7.f : 2.f, 0, 32}, {5, 10, 4}, 7, .9, 3);
      pipe({s * 1.98f, 3, 34}, {s * 1.98f, 12, 34}, .12, 4);
      pipe({s * 6.7f, 8, 36}, {s * 6.7f, 8, 48}, .06, 4);
      for (int z = 36; z <= 48; z += 2)
        pipe({s * 6.7f, 7, float(z)}, {s * 6.7f, 8, float(z)}, .045, 4);
      for (int i = 0; i < 8; i++) {
        if (s < 0 && i < 3)
          continue;
        float f = 10 + (i * 13 % 7);
        box({s * 19.f, -2, 20.f + i * 5}, {6, f, 5}, 2, 1, 3);
        quad({s < 0 ? -12.99f : 18.99f, 5, 20.f + i * 5}, Z * 5, Y * (f - 8),
             13, 1, 2);
        pipe({s * 11.f, 0, 23.f + i * 7}, {s * 11.f, f + 6, 23.f + i * 7}, .82,
             2);
      }
    }
  });
  kits::draw("receiving", [] {
    box({-7, -.35, -1}, {14, .35, 21}, 128, 1, 2);
    quad({-6, 0, 8}, {6, 0, 0}, {0, 3, 12}, 5, 1.3, 2);
    for (float x : {-6.f, -.16f}) {
      quad({x, 0, 8}, X * .16, {0, 3, 12}, 6, 1, .8);
      pipe({x, .92, 8}, {x, 3.92, 20}, .045, 4);
      for (int i = 0; i <= 6; i++)
        pipe({x, i * .5f, 8.f + i * 2}, {x, i * .5f + .92f, 8.f + i * 2}, .035,
             4);
    }
    box({-7, 0, 20}, {14, 3, 12}, 1, 1, 3);
    quad({-7, 3.005, 20}, X * 14, Z * 12, 131, 1.1, 2);
    box({-7, 0, 36}, {14, 7, 13}, 2, 1, 3);
    quad({-7, 7.005, 36}, X * 14, Z * 13, 48, 1, 2);
  });
}
#include "range_draw.hpp"
#include "divide_draw.hpp"
void world() {
  if (divide::active() && !kits::baking) {
    divide::draw();
    dispenseModel();
  } else {
    if ((!g.level || g.ascent.remote) && !kits::baking) {
      id = 0;
      range3d::draw();
      if (g.ascent.remote || cam.z < -80)
        return;
    }
    if (!kits::baking && ridge::entry()) {
      id = 0;
      ridge::draw();
      if (cam.x > 125)
        return;
    }
    id = 0;
    drawingCabin = true;
    passages();
    drawingCabin = false;
    plazaWorld();
    runway();
    mall();
    westCinema();
    bottling();
    aquaticHall();
    dispenseModel();
    furnishings();
    drawTape();
    cabinets();
    mentor();
    annex();
    if (g.level)
      habitat();
    else {
      arrivalDeck();
      id = 30;
      for (float side : {-1.f, 1.f}) {
        V a{side * 1.67f, g.lift + .85f, 34};
        box(a - V{.07f, .05f, .245f}, {.14, .63, .49}, 9);
        quad(a - X * (side * .075f) - Z * (side * .22f), Z * (side * .44f),
             Y * .52f, 230, g.stage ? 1.65f : .6f);
        for (int k : {0, 1}) {
          V light = a - X * (side * .083f) + Y * (k ? .13f : .39f) +
                    Z * (side * .17f);
          pipe(light, light + Y * .04f, .022f, g.stage == (k ? 3 : 1) ? 94 : 9,
               2);
        }
      }
      box({-2, g.lift - .32f, 32}, {4, .32, 4}, 5, 1.5, 2);
      for (float x : {-2.f, 1.9f}) {
        pipe({x, g.lift + 1, 32}, {x, g.lift + 1, 36}, .06, 6);
        for (int z : {32, 34, 36})
          pipe({x, g.lift, float(z)}, {x, g.lift + 1, float(z)}, .045, 6);
      }
      id = 0;
      freightHall();
      for (float x : {-7.f, 7.f}) {
        for (int j = 0; j < 8; j++)
          glass(j + (x > 0 ? 8 : 0), {x * .998f, 3, -1 + j * 2.5f}, Z * 2.49f,
                Y * 3);
      }
      yard();
      quad({-7, 8, -1}, X * 14, Z * 33, 7, .7, 3);
      for (int i = 1; i < 32; i += 5) {
        box({-7, 7.4f, float(i)}, {14, .6, .25}, 4, 1, 2);
        lamp(54 + i / 5, {-1.5, 7.30f, float(i)}, {3, .09, .38});
      }
      for (int i = 0; i < 5; i++) {
        float x = 3.5f + i % 2 * 1.7f, z = 5 + i * 2.7f;
        id = 50 + i;
        pipe({x, 0, z}, {x, 4, z}, .76, 7);
        for (float h : {.2f, 2.f, 3.7f})
          pipe({x, h, z}, {x, h + .12f, z}, .79, 6);
        pipe({x, 4, z}, {x, 8, z}, .2, 4);
        id = 0;
      }
      for (int i = 0; i < 9; i++) {
        float x = -22.f + i * 5;
        box({x, 0, 60}, {5, 12.f + i % 4, 6}, 2, 1, 3);
        quad({x, 8, 59.99}, X * 5, Y * 4, 13, 1, 2);
      }
      for (float x : {-4.f, 4.f}) {
        pipe({x, 7, 46}, {x, 19, 46}, .15, 4);
        for (int i = 0; i < 7; i++)
          pipe({x - 1, 13.f + i * .8f, 46}, {x + 1, 13.f + i * .8f, 46}, .06,
               9);
      }
      // The relay feeds two exhaust fans above the lift bay.
      for (float side : {-1.f, 1.f}) {
        V hub{side * 4.f, 6.2f, 31.84f};
        pipe(hub, hub + Z * .13f, 1.1f, 9, .48f);
        for (int i = 0; i < 6; i++) {
          float angle = i * pi / 3 + (g.stage ? clockTime * side * 3 : 0);
          V blade = X.roll(angle), edge = Y.roll(angle);
          quad(hub - Z * .02f - edge * .14f, blade * 1.02f, edge * .28f, 7,
               1.7f);
        }
        pipe(hub - Z * .12f, hub, .23f, 4);
        box(hub + V{-.35, -1.38, 0}, {.7, .12, .1}, g.stage ? 15 : 12, 2);
      }
      terminal(panel, true);
      terminal(exitPort, false);
      for (int i = 0; i < 5; i++)
        if (!(g.loot >> i & 1)) {
          V p = items[i] + Y * (.28f + .06f * sin(clockTime * 3));
          box(p - V{.26, 0, .15}, {.52, .32, .3}, i % 2 ? 11 : 6, 1.6);
          if (i % 2) {
            quad(p + V{-.14, .11, -.16}, X * .28, Y * .09, 12, 2);
            quad(p + V{-.045, .02, -.161}, X * .09, Y * .28, 12, 2);
          }
        }
    }
    galleryWorld();
    sentries();
    drawUnits();
    tracks();
    weaponDrops();
    drawLocals();
    for (int i = 0; i < 4; i++)
      guard(g.guards[i], i);
    lab();
  }
  for (auto &st : g.stains)
    if (st.size > 0) {
      V a = X * st.size, b = Z * st.size;
      if (g.level)
        b.y = section(st.position.z + st.size * .5f).y -
              section(st.position.z - st.size * .5f).y;
      else if (st.position.z > 8 && st.position.z < 20 && st.position.x < 0 &&
               st.position.x >= -6)
        b.y = .25f * st.size;
      alienStain = st.tile >= 256;
      quad(st.position - (a + b) * .5f, a, b, st.tile % 256, .84f);
      alienStain = false;
    }
  marking = true;
  for (auto h : g.hits)
    if (h.n.len() > .1) {
      V a = h.n.cross(abs(h.n.y) > .9 ? X : Y).unit() * .095f, b = h.n.cross(a);
      id = h.object;
      quad(h.p + doorOffset(id) - (a + b) * .5f, a, b, h.t, .25);
    }
  id = 0;
  marking = false;
}
