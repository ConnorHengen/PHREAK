// Two recesses face each other across the records vestibule.
V cabinet(int j) {
  V p = local(room().depth + 1.24f, j ? .375f : .125f);
  p.z += (j ? 1 : -1) * (-.18f);
  return p;
}
int cabinetNear() {
  if (g.panelHeight < 2.2f ||
      abs((g.p.x - wallX(g.p.z)) * room().side - room().depth - 1.24f) > .74f)
    return -1;
  int choice = -1;
  float best = 1.9f;
  for (int j : {0, 1}) {
    V d = cabinet(j) - g.p;
    if (abs(d.x) > 1.36f || abs(d.y) > .85f)
      continue;
    float score = d.len() - .7f * Z.yaw(g.angle).dot(d.unit());
    if (score < best) {
      best = score;
      choice = j;
    }
  }
  return choice;
}
int claim(int j) {
  int count = 0;
  for (int i = j ? 2 : 0; i < (j ? 5 : 2); i++) {
    unsigned mask = (1u << (g.level + 1)) | (!g.level ? 1u << 11 : 0);
    for (int b = 1; b < 12; b++)
      if ((mask >> b & 1) && !g.outfit.has(i, b))
        ++count;
    g.outfit.owned[i] |= mask;
  }
  return count;
}
void cabinets() {
  for (int j : {0, 1}) {
    V o = cabinet(j);
    if ((cam - o).len() > 28)
      continue;
    float s = j ? -1.f : 1.f;
    V front = Z * s;
    // Continuous recessed jambs and hinge barrels, fixed to the cabinet.
    for (float side : {-1.f, 1.f}) {
      V post = o + X * (side * .47f) + front * .31f;
      pipe(post, post + Y * 2.06, .034, 4);
      if (side < 0)
        for (float h : {.18f, 1.64f})
          pipe(post + Y * h, post + Y * (h + .19f), .053, 6);
    }
    box(o - V{.46, 0, .15}, {.92, 2.05, .3}, 9);
    for (float y : {.1f, .74f, 1.42f, 2.01f})
      box(o + Y * y + front * .18f - V{.45, 0, .14}, {.9, .045, .28}, 4);
    for (float x : {-.45f, .41f})
      box(o + X * x + front * .18f - Z * .14f, {.04, 2, .28}, 6);
    if (!g.outfit.has(j ? 2 : 0, g.level + 1)) {
      for (float y : {.79f, 1.47f})
        box(o + Y * y + front * .2f - V{.26, 0, .11}, {.52, .29, .22},
            j ? 239 : 235, 1.45);
    }
    float a = g.hatches[j] * 1.51f;
    V hinge = o + front * .34f - X * .46f,
      span = (X * cos(a) + front * sin(a)) * .92f,
      normal = front * cos(a) - X * sin(a);
    quad(hinge, span, Y * 2, 100, 1.24);
    quad(hinge + normal * .052f, span, Y * 2, 100, 1.28);
    quad(hinge + span, normal * .052f, Y * 2, 4);
    for (float h : {0.f, 2.f})
      quad(hinge + Y * h, span, normal * .052, 232);
    for (int vent = 0; vent < 4; vent++) {
      V start = hinge + span * .16 + normal * .058 + Y * (.19f + .064f * vent);
      quad(start, span * .68, Y * .035 + normal * .028, 126, .81);
    }
    V handle = hinge + span * .86f + normal * .09f;
    pipe(handle + Y * .8f, handle + Y * 1.23f, .033, 6);
    V lamp = hinge + span * .24f + normal * .07f + Y * 1.62f;
    pipe(lamp, lamp + span * .51f, .043,
         g.outfit.has(j ? 2 : 0, g.level + 1) ? 9 : 94, 2);
  }
}
