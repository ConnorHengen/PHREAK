// Particle order: hips, shoulders, head, elbows, wrists, knees, ankles, chest.
float ground(V);
bool valid(V);
constexpr int joints[] = {10, 18, 7, 15, 5, 8, 16, 9, 17, 11, 19, 12, 20, 2};
constexpr float radii[] = {.11, .11, .115, .115, .145, .065, .065,
                           .09, .09, .08,  .08,  .1,   .1,   .15};
void startBody(int index) {
  auto &body = g.bodies[index];
  auto &rig = bones[index];
  for (int i = 0; i < 14; i++) {
    int b = joints[i];
    V p = b == 5 ? V{0, 1.67, 0} : b == 2 ? V{0, 1.22, 0} : pivot[b];
    body.p[i] = rig[b].point(p);
  }
  body.active = true;
}
void impulse(int index, V hit) {
  auto &body = g.bodies[index];
  if (!body.active)
    startBody(index);
  body.age = 0;
  float power = g.weapon == 2 ? .91f : g.weapon == 1 ? 1.85f : 3.25f;
  V ray = (hit - cam).unit();
  for (int i = 0; i < 14; i++) {
    V delta = body.p[i] - hit;
    body.velocity[i] =
        body.velocity[i] +
        (ray + Y * .14f) *
            (power * (.16f + .95f / (1 + delta.dot(delta) * 15)));
    if (body.velocity[i].len() > 7)
      body.velocity[i] = body.velocity[i].unit() * 7;
  }
}
void stepBody(int index, float elapsed) {
  auto &body = g.bodies[index];
  if (!body.active || body.age > 4)
    return;
  constexpr float dt = 1.f / 120;
  body.left += elapsed;
  while (body.left >= dt) {
    body.left -= dt;
    body.age += dt;
    V prev[14];
    auto &p = body.p;
    for (int i = 0; i < 14; i++) {
      prev[i] = p[i];
      p[i] = p[i] + body.velocity[i] * (dt * .994f) - Y * (13 * dt * dt);
    }
    auto link = [&](int a, int b, float lo, float hi) {
      V d = p[b] - p[a];
      float l = d.len();
      if (l < .00001f)
        return;
      V c = d * ((l - clamp(l, lo, hi)) * .5f / l);
      p[a] = p[a] + c;
      p[b] = p[b] - c;
    };
    auto fixed = [&](int a, int b, float len) { link(a, b, len, len); };
    for (int iter = 0; iter < 10; iter++) {
      fixed(0, 1, .188);
      fixed(2, 3, .41);
      fixed(0, 3, .562);
      fixed(1, 2, .562);
      for (int s = 0; s < 2; s++) {
        fixed(s, 2 + s, .488);
        fixed(s, 13, .305);
        fixed(2 + s, 13, .276);
        link(2 + s, 4, .29, .37);
        fixed(2 + s, 5 + s, .295);
        fixed(5 + s, 7 + s, .25);
        link(2 + s, 7 + s, .22, .544);
        link(13, 5 + s, .235, .58);
        link(13, 7 + s, .22, .79);
        fixed(s, 9 + s, .43);
        fixed(9 + s, 11 + s, .4);
        link(s, 11 + s, .42, .828);
        link(13, 9 + s, .49, .735);
      }
      fixed(13, 4, .45);
      link(9, 10, .16, 1);
      link(11, 12, .18, 1.5);
      for (int i = 0; i < 14; i++) {
        V q = p[i];
        q.y = max(q.y, prev[i].y);
        if (!valid(q)) {
          p[i].x = prev[i].x;
          p[i].z = prev[i].z;
        }
        p[i].y = max(p[i].y, ground(p[i]) + radii[i] +
                                 (i == 4 && role(index) == 1 ? .07f : 0.f));
      }
    }
    for (int i = 0; i < 14; i++) {
      V v = (p[i] - prev[i]) * (1 / dt);
      if (p[i].y <= ground(p[i]) + radii[i] + .002f)
        v = v * .68f;
      body.velocity[i] = v.len() > 9 ? v.unit() * 9 : v;
    }
  }
}
void bindBody(int index) {
  auto &p = g.bodies[index].p;
  auto &rig = bones[index];
  V hips = (p[0] + p[1]) * .5f, shoulders = (p[2] + p[3]) * .5f;
  V y = (shoulders - hips).unit(), z = (p[3] - p[2]).cross(y).unit(),
    x = y.cross(z).unit();
  auto frame = [](V anchor, V origin, V x, V y, V z) {
    return Basis{anchor - x * origin.x - y * origin.y - z * origin.z, x, y, z};
  };
  Basis spine = frame(hips, {0, .93, 0}, x, y, z);
  for (int b = 0; b < 22; b++)
    rig[b] = spine;
  auto perpendicular = [&](V axis) {
    V hint = abs(axis.dot(z)) > .94f ? y : z;
    return (hint - axis * axis.dot(hint)).unit();
  };
  V up = (p[4] - shoulders).unit(), front = perpendicular(up);
  rig[5] = frame(p[4], {0, 1.67, 0}, up.cross(front), up, front);
  for (int s = 0; s < 2; s++) {
    int arm = 7 + 8 * s, leg = 10 + 8 * s;
    for (int k = 0; k < 2; k++) {
      int a = (k ? 5 : 2) + s;
      V horizontal = (p[5 + 2 * k + s] - p[a]).unit() * (s ? 1.f : -1.f);
      front = perpendicular(horizontal);
      rig[arm + k] = frame(p[a], pivot[arm + k], horizontal,
                           front.cross(horizontal), front);
      int start = k ? 9 + s : s;
      up = (p[start] - p[9 + 2 * k + s]).unit();
      front = perpendicular(up);
      rig[leg + k] =
          frame(p[start], pivot[leg + k], up.cross(front), up, front);
    }
    rig[arm + 2] = rig[arm + 1];
    rig[leg + 2] = rig[leg + 3] = rig[leg + 1];
  }
}
