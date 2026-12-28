void beastTick(float dt) {
  auto &c = g.cave;
  if (c.cleared)
    return;
  c.flash = max(0.f, c.flash - dt);
  if (c.retreat > 0) {
    c.retreat = max(0.f, c.retreat - dt);
    float t = 1 - c.retreat / 4;
    V top = hollow::perch(c.phase), lip{top.x, top.y, 14.f * c.phase + .42f};
    V base = lip - Z * 1.28f - Y * hollow::rise;
    if (t < .39f)
      c.beast = c.from + (base - c.from) * (t / .39f);
    else if (t < .68f) {
      float u = (t - .39f) / .29f;
      c.beast = base + Y * (hollow::rise * u) + Z * (1.28f * u * u * u);
    } else
      c.beast = lip + (top - lip) * ((t - .68f) / .32f);
    return;
  }
  if (hollow::shelf(g.p.z) != c.phase || g.grip.mode)
    return;
  V d = g.p - c.beast;
  d.y = 0;
  c.beat += dt;
  if (c.beat < 1.42f && d.len() > 2.1f) {
    V q = c.beast + d.unit() * dt * (1.85f + .31f * c.phase);
    if (abs(q.x - 100) < 4.55f && q.z > 14 * c.phase + 1.25f)
      c.beast = q;
  }
  if (c.beat >= 1.42f && c.beat - dt < 1.42f)
    soundAt(c.beast, 77, .64, .55, 3);
  if (c.beat > 2.32f) {
    c.beat = 0;
    V source = c.beast + Y * 1.64f;
    if (d.len() < 3.2f) {
      if (g.p.y < c.beast.y + .65f) {
        incoming(c.beast);
        g.hp -= 18;
        pad.pulse(3);
        if (g.hp <= 0) {
          session = false;
          menu(4);
        }
      }
    } else
      projectiles[18] = {source,
                         (g.p + Y * 1.14f - source).unit() * (6.4f + c.phase),
                         3.f, 0xff57f4ff};
    soundAt(source, 61, .47, .67, 4);
  }
}
