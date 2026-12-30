// Exercise the actual draw packet without requiring an OS window or a GPU.
int renderCheck() {
  gpu::materials();
  // A rear primitive must survive at an uncovered edge or after reset.
  tiles::reset();
  BatchFace wall{};
  wall.a.p = {0, 0, .5f};
  wall.b.p = {128, 0, .5f};
  wall.c.p = {0, 128, .5f};
  BatchFace rear{};
  rear.a.p = {16, 16, .2f};
  rear.b.p = {23, 16, .2f};
  rear.c.p = {16, 23, .2f};
  if (tiles::reject(wall) || !tiles::reject(rear))
    return 10;
  rear.c.p.x = 127;
  if (tiles::reject(rear))
    return 11;
  tiles::reset();
  rear.c.p.x = 16;
  if (tiles::reject(rear))
    return 12;
  kits::Mesh test;
  kits::sink = &test.faces;
  pipe({0, 0, 20}, {0, 1, 20}, .05, 4);
  kits::sink = nullptr;
  test.batch();
  if (test.batches.size() != 1 || test.faces.size() != 48 ||
      test.lod.size() != 24)
    return 13;
  // Geometry above the main frustum must still reach the pool.
  cam = {25, 15, 88};
  cameraAxis = Z.pitch(-.28f);
  rightAxis = X;
  upAxis = Y.pitch(-.28f);
  lens = 415;
  g.level = 5;
  optics::beginMirror();
  optics::reflectedTriangle({{24, 22, 106}, 0, 0}, {{26, 22, 106}, 1, 0},
                            {{25, 23, 106}, .5, 1}, 196, 1);
  if (none_of(begin(optics::mirror), end(optics::mirror),
              [](U c) { return c != 0; }))
    return 9;
  g.level = 0;
  gpu::capture = true;
  playing = true;
  thirdPerson = true;
  for (int i = 0; i <= 10; i++) {
    auto map = lighting::read(i);
    if (map.texels.empty() || map.level != i)
      return 5;
  }
  for (int i = 0; i < 5; i++) {
    g.angle = i * .035f;
    stridePose = i * .13f;
    auto begin = chrono::steady_clock::now();
    scene();
    overlay();
    gpu::finish(true);
    auto &f = gpu::frame;
    int marked = 0;
    for (auto p : f.visible)
      if (p.tag) {
        if (p.tag > gpu::submitted.size() / 3 || !isfinite(p.light))
          return 6;
        ++marked;
      }
    if (!f.skinned || f.vertices.empty() || !f.culled || !marked)
      return 7;
    for (auto &v : f.vertices)
      if (v.position.w + 2 >= gpu::rows || v.tex.z < 0 || v.tex.z > 255)
        return 8;
    fprintf(stderr, "Occluded triangles %u\n", tiles::hidden);
    fprintf(stderr,
            "Dock frame %d: %.2f ms CPU, %u culled, %zu submitted, %u skinned, "
            "%d shaded samples\n",
            i,
            chrono::duration<double, milli>(chrono::steady_clock::now() - begin)
                .count(),
            f.culled, f.vertices.size() / 3, f.skinned, marked);
  }
  gpu::nativeLighting = true;
  g.lamp = 1;
  scene();
  gpu::finish(true);
  int receivers = 0;
  for (auto hit : gpu::frame.visible)
    if (hit.tag && hit.deferred) {
      if (hit.inverseDepth <= 0 || !isfinite(hit.inverseDepth))
        return 14;
      receivers++;
    }
  if (!receivers || gpu::frame.constants.source.w <= 0)
    return 15;
  gpu::nativeLighting = false;
  gpu::capture = false;
  return 0;
}
