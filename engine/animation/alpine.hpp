namespace alpine {
vector<Vertex> pieces[61];
bool load() {
  int w, h, n;
  auto data = stbi_load("assets/alpine.png", &w, &h, &n, 3);
  if (!data || w != 256 || h != 256)
    return false;
  for (int i = 0; i < 65536; i++)
    fabric[i] = rgb(data[3 * i], data[3 * i + 1], data[3 * i + 2]);
  stbi_image_free(data);
  cgltf_data *m = nullptr;
  cgltf_options opt{};
  if (cgltf_parse_file(&opt, "assets/mira.glb", &m) ||
      cgltf_load_buffers(&opt, m, "assets/mira.glb") || cgltf_validate(m) ||
      m->meshes_count != 61)
    return false;
  for (int i = 0; i < 61; i++) {
    auto &pr = m->meshes[i].primitives[0];
    auto pos = cgltf_find_accessor(&pr, cgltf_attribute_type_position, 0),
         uv = cgltf_find_accessor(&pr, cgltf_attribute_type_texcoord, 0),
         j = cgltf_find_accessor(&pr, cgltf_attribute_type_joints, 0);
    if (!pos || !uv || !j)
      return false;
    for (size_t k = 0; k < pos->count; k++) {
      float a[4], b[4], c[4];
      cgltf_accessor_read_float(pos, k, a, 4);
      cgltf_accessor_read_float(uv, k, b, 4);
      cgltf_accessor_read_float(j, k, c, 4);
      if (c[0] >= 22)
        return false;
      pieces[i].push_back({{a[0], a[1], a[2]}, b[0], b[1], int(c[0])});
    }
  }
  cgltf_free(m);
  return true;
}
struct Strand {
  float offset = 0, speed = 0;
  void tick(float force, float dt) {
    speed += dt * (force - 64 * offset - 6.2f * speed);
    offset = clamp(offset + speed * dt, -.89f, .89f);
  }
};
Strand sway, trail;
float lastTurn;
void tick(float dt) {
  float turn = clamp(remainder(g.angle - lastTurn, 2 * pi) / dt, -6.f, 6.f);
  lastTurn = g.angle;
  static V prev{};
  V velocity = (g.p - prev) * (1 / max(dt, .001f));
  prev = g.p;
  if (velocity.len() > 16)
    velocity = {};
  V local = velocity.yaw(-g.angle);
  sway.tick(turn * 9 - local.x * 6 + sin(stridePose) * 31, dt);
  trail.tick(clamp(-g.vy * 7, -44.f, 44.f) + abs(local.z) * 7 +
                 (stridePose ? 11 * cos(stridePose * 2) : 0),
             dt);
}
int actorIndex;
void piece(int i, const Basis *rig, bool actor = false) {
  auto &part = pieces[i];
  for (int k = 0; k < part.size(); k += 3) {
    Point p[3];
    for (int j = 0; j < 3; j++) {
      auto v = part[k + j];
      p[j] = {rig[v.joint].point(v.p), v.u * 4, v.v * 4};
      if (actor)
        id = 100 + actorIndex * 32 + v.joint;
    }
    V n = (p[1].p - p[0].p).cross(p[2].p - p[0].p).unit();
    gpu::skinTriangle(&part[k]);
    tri(p[0], p[1], p[2], 234 + int(p[0].u) + 4 * int(p[0].v),
        1.04f + .4f * abs(n.z) + .21f * abs(n.x));
  }
}
void avatar(const Basis *rig, const int *worn, bool live) {
  piece(0, rig);
  for (int i = 0; i < 5; i++)
    piece(1 + i * 12 + worn[i], rig);
  if (worn[0] == 10)
    return;
  V a = rig[5].point({0, 1.681, -.158});
  for (int j = 0; j < 7; j++) {
    float t = j / 6.f;
    V d = {live ? sway.offset * t * 1.82f : 0.f, -.34f - t,
           -.96f + t * .76f - (live ? trail.offset * t * 1.65f : 0)};
    V b = a + (rig[5].point(d.unit() * .074f) - rig[5].o);
    pipe(a, b, .056f - .005f * j, j == 1 ? 39 : 247, 1.32);
    a = b;
  }
}
// Use a relaxed pose on the equipment turntable. No animation state changes.
void showcase(float angle, int single = -1) {
  Basis pose[22]{};
  for (int b = 0; b < 22; b++) {
    int s = b >= 14 ? 1 : -1, first = s < 0 ? 6 : 14;
    auto place = [&](V p) {
      if (b >= first && b < first + 4)
        p = pivot[first + 1] + (p - pivot[first + 1]).roll(-s * 1.37f);
      if (b >= first + 4)
        p.x *= 1.18f;
      return p.yaw(angle);
    };
    V a = place({});
    pose[b] = {a, place(X) - a, place(Y) - a, place(Z) - a};
  }
  if (single < 0)
    avatar(pose, g.outfit.worn, false);
  else
    piece(single, pose);
}
void bake() {
  filesystem::create_directories("assets/icons");
  viewmodel = true;
  for (int i = 0; i < 60; i++) {
    fill_n(depth, N, 0);
    fill_n(pixels, N, 0);
    float angle = (i >= 48 ? 0.f : pi) + .42f;
    int row = i / 12;
    float middle[] = {1.69f, 1.13f, .565f, .16f, 1.25f},
          size[] = {.56f, 1.15f, 1.08f, .63f, .85f};
    // Perspective projection using the same rigid bind pose as the live
    // preview.
    viewmodel = false;
    cam = {0, middle[row], -3};
    yaw = pitch = 0;
    lens = 995 / size[row];
    showcase(angle, i + 1);
    unsigned char img[96 * 96 * 4]{};
    for (int y = 0; y < 96; y++)
      for (int x = 0; x < 96; x++) {
        int a = 0, r = 0, b = 0, green = 0;
        for (int v = 0; v < 4; v++)
          for (int u = 0; u < 4; u++) {
            int k = 400 - 192 + x * 4 + u + (225 - 192 + y * 4 + v) * W;
            if (depth[k] <= 0)
              continue;
            U c = pixels[k];
            a++;
            r += c >> 16 & 255;
            green += c >> 8 & 255;
            b += c & 255;
          }
        auto *d = img + 4 * (x + y * 96);
        if (a) {
          d[0] = r / a;
          d[1] = green / a;
          d[2] = b / a;
          d[3] = a * 255 / 16;
        }
      }
    stbi_write_png(("assets/icons/" + to_string(i) + ".png").c_str(), 96, 96, 4,
                   img, 384);
  }
}
} // namespace alpine
