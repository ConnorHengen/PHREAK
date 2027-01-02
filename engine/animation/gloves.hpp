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
// Metres from the centre of the palm. Same tool in the locker and both views.
void iceTool(V p, V f, float angle=0) {
  V side = Y.cross(f).unit();
  V shaft=Y*cos(angle)+f*sin(angle);
  f=f*cos(angle)-Y*sin(angle);
  auto at = [&](float h, float z) { return p + shaft * h + f * z; };
  pipe(at(-.095, 0), at(.091, 0), .018, 128);
  for (int i = -4; i <= 4; i++)
    pipe(at(.02 * i, 0), at(.02 * i + .006, 0), .020, 130);
  pipe(at(-.094, -.006), at(-.105, .042), .017, 129);
  pipe(at(.08, 0), at(.235, -.052), .016, 123);
  pipe(at(.224, -.05), at(.35, -.018), .015, 123);
  pipe(at(.073, 0), at(.093, -.004), .021, 129);
  pipe(at(.31, -.028), at(.354, -.018), .022, 128);
  // Forged tapered blade with separate spine, adze and teeth.
  auto segment = [&](float z, float h, float r, float w, float z2, float h2,
                     float r2, float w2) {
    V a = at(h, z), b = at(h2, z2);
    for (int i = 0; i < 4; i++) {
      auto corner = [&](V c, float radius, float width, int k) {
        return c + shaft * (k % 4 < 2 ? radius : -radius) +
               side * ((k + 1) % 4 < 2 ? width : -width);
      };
      V l = corner(a, r, w, i), m = corner(a, r, w, i + 1),
        n = corner(b, r2, w2, i + 1), o = corner(b, r2, w2, i);
      float light = i == 0 ? 1.45f : i == 2 ? .61f : 1.04f;
      tri({l, .08, .1}, {m, .08, .38}, {n, .43, .38}, 128, light * 1.55f);
      tri({l, .08, .1}, {n, .43, .38}, {o, .43, .1}, 128, light * 1.55f);
    }
  };
  segment(-.105, .32, .001, .035, -.045, .345, .017, .013);
  segment(-.045, .345, .017, .013, .027, .35, .022, .013);
  segment(.027, .35, .022, .013, .115, .332, .013, .006);
  segment(.115, .332, .013, .006, .188, .277, .001, .001);
  for (int i = 0; i < 5; i++) {
    float z = .107 + i * .012, h = .326 - i * .009;
    segment(z - .01, h - .016, .001, .001, z, h, .006, .005);
  }
  pipe(at(.35, -.014) - side * .017, at(.35, -.014) + side * .017, .008, 123);
}
void gloves(V gun, float reload, bool snack = false, float tilt = 0) {
  bool action = handTime > 0;
  bool scrambling = divide::active() && divide::slopePose>.05f;
  for (int side : {1, -1}) {
    if (snack && side < 0)
      continue;
    if (!immersed(g.p) && !g.grip.mode && !scrambling && !divide::axesOut && side < 0 && !action && !g.weapon &&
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
    if (g.grip.mode == 4 || (divide::usingAxes() && !action && !immersed(g.p))) {
      if(!scrambling && !g.grip.mode)pos={side*.205f,-.162f,.49f};
      float lift=divide::stroke.lift(side);
      if(g.grip.mode==4 || divide::anchored)pos={side*.18f,-.13f+.11f*lift,.43f-.09f*lift};
      float chop=divide::chop(side);
      pos=pos+V{-side*.11f,.12f,.14f}*chop;
      iceTool(pos+V{-side*.034f,.01f,.032f},Z.yaw(-side*.12f),chop*1.38f-.48f*lift);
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
                                : divide::usingAxes() ? 1.12f : .65f;
          if (finger == 0 && !action && !divide::usingAxes())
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
      tri(q[0], q[1], q[2], tile == 7 ? (jacket==11?273:234 + sleeve) : 48 + tile, 1.45f);
    }
  }
}
