#include "game/navigation.hpp"
void unitTick(float dt) {
  for (auto &e : encounters) {
    if (!presentUnit(e))
      continue;
    auto &s = g.unit(e.slot);
    if (s.damage >= e.hp)
      continue;
    Frame k = e.frame;
    V home = originOf(e);
    if (!s.ready) {
      s.base = home;
      s.ready = true;
      s.yaw = pi;
    }
    s.flash = max(0.f, s.flash - dt);
    V c = unitCenter(e), delta = g.p + Y * (crouch ? .7f : 1.19f) - c;
    float distance = delta.len();
    if (distance > 31)
      continue;
    s.phase += dt;
    bool sees = distance < max(e.range + 4, 11.f) && !hiddenFrom(c) &&
                !concealed(c, c + delta) && !hacking && !g.transit;
    for (int i = 1; sees && i < 16; i++)
      if (!valid(c + delta * (i / 16.f)))
        sees = false;
    if (sees)
      s.yaw = atan2(delta.x, delta.z);
    if (e.speed > 0) {
      V toward = Z.yaw(s.yaw);
      V path = home + X * (2 * sin(s.phase * .8f)) - s.base;
      if (!divide::active() && !sees && g.alarm > 0 && !airborne(k) && !aquatic(k) &&
          distance < 11) {
        static V course[10][6]{};
        auto &dir = course[g.level][e.slot];
        if (s.phase <= dt || int(s.phase * 4) != int((s.phase - dt) * 4) ||
            (dir.dot(dir) == 0 && int(s.phase * 4) == 0))
          dir = navigation::steer(s.base, g.p);
        if (dir.dot(dir) > 0) {
          path = dir;
          s.yaw = atan2(dir.x, dir.z);
        }
      }
      if (sees) {
        path = distance > e.range * .63f ? toward
                                         : X.yaw(s.yaw) * sin(s.phase * 2);
        if (k == Rail || k == Kite || k == Viper || k == Bomber)
          path = X * (home.x + 3.7f * sin(s.phase * e.speed) - s.base.x);
        if (k == Rider)
          path = toward * (distance < 2 ? -1.f : 1.f);
        if (e.range <= 3.1f && distance < e.range * .78f)
          path = {};
      }
      path.y = 0;
      if (path.len() > .04f) {
        V q = s.base + path.unit() * (dt * e.speed);
        float y = aquatic(k) ? home.y : ground(q);
        if (abs(y - s.base.y) < .35f && (q - home).len() < 10 && valid(q) &&
            (!aquatic(k) || deepWater(q))) {
          q.y = y;
          if (!airborne(k) && !aquatic(k))
            stepTrack(20 + e.slot, s.base, q);
          s.base = q;
        }
      }
    }
    if (!sees || distance > e.range) {
      s.timer = 0;
      continue;
    }
    float period = e.period * (k == Champion && s.damage > e.hp / 2 ? .58f : 1);
    float prev = s.timer;
    s.timer += dt;
    if (prev < period - .5f && s.timer >= period - .5f)
      soundAt(c, e.range <= 3.1f ? 94 : 660, .19, .37);
    if (s.timer < period)
      continue;
    s.timer = 0;
    if (e.range <= 3.1f) {
      incoming(c);
      g.hp -= e.hp > 100 ? 14 : 8;
      pad.pulse(3);
      soundAt(c, 93, .25, .78);
      if (g.hp <= 0) {
        session = false;
        menu(4);
        return;
      }
    } else {
      int volley = k == Triplet || k == Hunter || k == Bailiff  ? 3
                   : k == Battery || k == Viper || k == Carrier ? 2
                                                                : 1;
      for (int j = 0; j < volley; j++) {
        V velocity = delta.unit().yaw((j - (volley - 1) * .5f) * .095f) *
                     (k == Bomber ? 5.f
                      : k == Beam ? 16.f
                                  : 9.f);
        projectiles[7 + e.slot * 3 + j] = {c, velocity, 3.4f, 0xff57f4ff};
      }
      soundAt(c, k == Bomber ? 80 : 310, .22, .46);
    }
  }
}
