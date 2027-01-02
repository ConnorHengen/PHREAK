vector<Vertex> mitten;
V wrists[17];
bool readGlove() {
  cgltf_data *m = nullptr;
  cgltf_options opts{};
  if (cgltf_parse_file(&opts, "assets/glove.glb", &m) ||
      cgltf_load_buffers(&opts, m, "assets/glove.glb") || cgltf_validate(m) ||
      !m->skins_count || m->skins->joints_count != 17)
    return false;
  for (int i = 0; i < 17; i++) {
    float t[16];
    cgltf_node_transform_world(m->skins->joints[i], t);
    wrists[i] = {t[12], t[13], t[14]};
  }
  auto attr = [&](cgltf_attribute_type t) {
    return cgltf_find_accessor(m->meshes->primitives, t, 0);
  };
  auto p = attr(cgltf_attribute_type_position),
       uv = attr(cgltf_attribute_type_texcoord),
       j = attr(cgltf_attribute_type_joints);
  if (!p || !uv || !j)
    return false;
  for (size_t i = 0; i < p->count; i++) {
    float a[4], b[4], c[4];
    cgltf_accessor_read_float(p, i, a, 4);
    cgltf_accessor_read_float(uv, i, b, 4);
    cgltf_accessor_read_float(j, i, c, 4);
    if (c[0] >= 17)
      return false;
    mitten.push_back({{a[0], a[1], a[2]}, b[0], b[1], int(c[0])});
  }
  cgltf_free(m);
  return true;
}
void gloves(V gun, float reload, bool snack = false, float tilt = 0) {
  bool action = handTime > 0;
  bool scrambling = divide::active() && divide::slopePose>.05f;
  for (int side : {1, -1}) {
    if (snack && side < 0)
      continue;
    if (!immersed(g.p) && !g.grip.mode && !scrambling && side < 0 && !action && !g.weapon &&
        !reload)
      continue;
    V pos = gun + (side > 0 ? V{.053, -.123, -.04} : V{-.064, -.106, .146});
    if (immersed(g.p)) {
      float t = clockTime * alpine::motion.stroke + (side < 0 ? pi : 0);
      pos = {side * (.18f + .11f * sin(t)), -.19f + .089f * sin(t),
             .44f + .14f * cos(t)};
    } else if (g.grip.mode || scrambling)
      pos = {side * .182f,
             -.046f + (g.grip.mode == 1 || scrambling
                           ? .087f * side * sin(g.p.y * alpine::motion.rung)
                           : .064f),
             .39f};
    else if (action)
      pos = {side * (typing ? .116f : .069f),
             -.118f - .022f * cos(handTime * 6),
             .36f + .09f * sin(handTime * 3)};
    else if (side < 0)
      pos.y += .095f * sin(reload * pi);
    if (g.grip.mode == 4) {
      pos.y += side * .076f * sin(g.p.y * alpine::motion.rung);
      V pick = pos + Y * .148f;
      pipe(pos - Y * .12f, pick, .013, 39);
      pipe(pick - Z * .035, pick + Z * .115, .017, 6);
    }
    for (int i = 0; i < mitten.size(); i += 3) {
      Point q[3];
      int tile = 0;
      for (int k = 0; k < 3; k++) {
        auto [p, u, v, b, other, blend, normal, third, fourth, w3, w4] = mitten[i + k];
        if (b >= 2) {
          int finger = (b - 2) / 3;
          float curl = immersed(g.p) ? .12f
                       : action ? (typing ? .22f + .20f * sin(handTime * 26 +
                                                              finger * 2 + side)
                                          : .31f + .27f * cos(handTime * 8))
                                : .65f;
          if (finger == 0 && !action)
            curl = .36f + kick * .25f;
          for (int n = b; n >= finger * 3 + 2; n--) {
            V d = (p - wrists[n]).pitch(-curl);
            if (finger == 4)
              d = d.roll(.39f);
            p = wrists[n] + d;
          }
        }
        p.x *= side;
        p = p.pitch(action ? -1.42f : -1.05f)
                .roll(action ? 0 : side * 1.15f)
                .yaw(-side * .22f);
        tile = int(u * 4) + int(v * 4) * 4;
        q[k] = {pos + p.pitch(tilt), u * 4, v * 4};
      }
      int jacket = g.outfit.worn[1];
      int sleeve = jacket < 0                             ? 15
                   : (jacket % 3 == 0 || jacket % 4 == 1) ? 0
                                                          : (jacket + 1) % 12;
      tri(q[0], q[1], q[2], tile == 7 ? 234 + sleeve : 48 + tile, 1.45f);
    }
  }
}
