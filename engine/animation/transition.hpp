// Preserve outgoing poses in character space so turning the camera or
// moving the root cannot drag a previous frame through world space.
struct PoseTransition {
  Basis previous[22]{}, from[22]{};
  int mode = -1;
  float start = 0, duration = 0;
  V last{};
  void apply(Basis *rig, V root, float yaw) {
    int next = g.grip.mode        ? g.grip.mode
               : immersed(g.p)    ? 6
               : slideLeft > 0    ? 7
               : crouch           ? 8
               : abs(g.vy) > .35f ? 9
               : stridePose       ? 10
                                  : 11;
    if ((root - last).len() > 2 || clockTime < start)
      mode = -1;
    if (next != mode) {
      duration = mode < 0    ? 0.f
                 : next == 3 ? .105f
                 : next == 6 ? .25f
                 : next == 9 ? .09f
                             : .155f;
      start = clockTime;
      copy_n(previous, 22, from);
      mode = next;
    }
    last = root;
    float t = duration ? clamp((clockTime - start) / duration, 0.f, 1.f) : 1.f;
    t = t * t * (3 - 2 * t);
    for (int i = 0; i < 22; i++) {
      auto &b = rig[i];
      Basis local{(b.o - root).yaw(-yaw), b.x.yaw(-yaw), b.y.yaw(-yaw),
                  b.z.yaw(-yaw)};
      if (t < 1) {
        auto &a = from[i];
        auto mix = [&](V u, V v) { return u + (v - u) * t; };
        V anchor = mix(a.point(pivot[i]), local.point(pivot[i]));
        V x = mix(a.x, local.x), y = mix(a.y, local.y), z = x.cross(y);
        if (z.dot(z) > .01f) {
          local.x = x.unit() * local.x.len();
          local.y = z.cross(x).unit() * local.y.len();
          local.z = z.unit() * local.z.len();
          local.o = local.o + (anchor - local.point(pivot[i]));
          b = {root + local.o.yaw(yaw), local.x.yaw(yaw), local.y.yaw(yaw),
               local.z.yaw(yaw)};
        }
      }
      previous[i] = local;
    }
  }
} characterBlend;
