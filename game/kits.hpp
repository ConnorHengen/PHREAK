// GLB positions in campaign metres. _SURFACE stores tile, lighting and baked
// AO.
namespace kits {
struct Vertex {
  float x, y, z, u, v, tile, gain, ao;
};
static_assert(sizeof(Vertex) == 32);
using Cell = array<int, 3>;
Cell cell(V p) {
  return {int(floor(p.x * 4)), int(floor(p.y * 4)), int(floor(p.z * 4))};
}
void writeKit(string path, const vector<Face> &fs) {
  set<Cell> solid;
  for (auto f : fs) {
    V a = f.a.p, u = f.b.p - a, v = f.c.p - a;
    int n = clamp(int(max(u.len(), v.len()) * 6), 1, 180);
    for (int i = 0; i <= n; i++)
      for (int j = 0; j <= n - i; j++)
        solid.insert(cell(a + (u * i + v * j) * (1.f / n)));
  }
  vector<Vertex> data;
  V lo{1e6, 1e6, 1e6}, hi = lo * (-1);
  for (auto f : fs) {
    V a = f.a.p, b = f.b.p, c = f.c.p, n = (b - a).cross(c - a).unit(),
      m = (a + b + c) * (1.f / 3);
    float ao = 1;
    for (V axis : {X, Y, Z}) {
      V tangent = axis - n * axis.dot(n);
      if (tangent.len() < .25f)
        continue;
      for (int side : {-1, 1})
        for (int sign : {-1, 1})
          for (float dist : {.38f, .66f})
            if (solid.count(cell(m + n * (side * dist) +
                                 tangent.unit() * (sign * .32f))))
              ao -= .011f;
    }
    for (Point p : {f.a, f.b, f.c}) {
      auto [x, y, z] = p.p;
      lo = {min(lo.x, x), min(lo.y, y), min(lo.z, z)};
      hi = {max(hi.x, x), max(hi.y, y), max(hi.z, z)};
      data.push_back({x, y, z, p.u, p.v, float(f.tile), f.gain, ao});
    }
  }
  auto bounds = [](V p) {
    ostringstream s;
    s.precision(9);
    s << "[" << p.x << "," << p.y << "," << p.z << "]";
    return s.str();
  };
  U bytes = data.size() * sizeof(Vertex);
  ostringstream j;
  j << R"({"asset":{"version":"2.0"},"scene":0,"scenes":[{"nodes":[0]}],"nodes":[{"mesh":0}],"meshes":[{"primitives":[{"attributes":{"POSITION":0,"TEXCOORD_0":1,"_SURFACE":2}}]}],"buffers":[{"byteLength":)"
    << bytes << R"(}],"bufferViews":[{"buffer":0,"byteStride":32,"byteLength":)"
    << bytes << R"(}],"accessors":[)";
  for (int offset : {0, 12, 20}) {
    if (offset)
      j << ",";
    j << R"({"bufferView":0,"componentType":5126,"byteOffset":)" << offset
      << R"(,"count":)" << data.size() << R"(,"type":")"
      << (offset == 12 ? "VEC2" : "VEC3") << "\"";
    if (!offset)
      j << ",\"min\":" << bounds(lo) << ",\"max\":" << bounds(hi);
    j << "}";
  }
  string json = j.str() + "]}";
  while (json.size() % 4)
    json += ' ';
  U len = json.size(),
    head[] = {0x46546c67, 2, 28 + len + bytes, len, 0x4e4f534a},
    bin[] = {bytes, 0x004e4942};
  ofstream out(path, ios::binary);
  out.exceptions(ios::badbit | ios::failbit);
  out.write((char *)head, sizeof head) << json;
  out.write((char *)bin, 8).write((char *)data.data(), bytes);
}
bool readKit(const string &path, vector<Face> &fs) {
  cgltf_options opts{};
  cgltf_data *m = nullptr;
  if (cgltf_parse_file(&opts, path.c_str(), &m))
    return false;
  bool ok = false;
  if (!cgltf_load_buffers(&opts, m, path.c_str()) && !cgltf_validate(m) &&
      m->meshes_count == 1 && m->meshes->primitives_count == 1) {
    auto &p = *m->meshes->primitives;
    auto pos = cgltf_find_accessor(&p, cgltf_attribute_type_position, 0),
         uv = cgltf_find_accessor(&p, cgltf_attribute_type_texcoord, 0);
    cgltf_accessor *surf = nullptr;
    for (size_t i = 0; i < p.attributes_count; i++)
      if (string(p.attributes[i].name) == "_SURFACE")
        surf = p.attributes[i].data;
    if (pos && uv && surf && surf->type == cgltf_type_vec3 &&
        p.type == cgltf_primitive_type_triangles) {
      size_t count = p.indices ? p.indices->count : pos->count;
      ok = count && count % 3 == 0;
      for (size_t i = 0; ok && i < count; i += 3) {
        Point v[3];
        float s[3]{};
        for (int k = 0; k < 3; k++) {
          auto idx =
              p.indices ? cgltf_accessor_read_index(p.indices, i + k) : i + k;
          float a[3]{}, b[2]{};
          ok = ok && cgltf_accessor_read_float(pos, idx, a, 3) &&
               cgltf_accessor_read_float(uv, idx, b, 2) &&
               cgltf_accessor_read_float(surf, idx, s, 3) && s[0] >= 0 &&
               s[0] < 256;
          v[k] = {{a[0], a[1], a[2]}, b[0], b[1]};
        }
        fs.push_back({v[0], v[1], v[2], int(s[0]), s[1] * s[2]});
      }
    }
  }
  cgltf_free(m);
  return ok;
}
map<string, vector<Face>> cache;
template <class F> void draw(string name, F build) {
  string path = "assets/kits/" + to_string(g.level) + "-" + name + ".glb";
  auto [it, fresh] = cache.try_emplace(path);
  auto &fs = it->second;
  if (baking) {
    fs.clear();
    sink = &fs;
    build();
    sink = nullptr;
    if (fs.empty())
      return;
    writeKit(path, fs);
    auto count = fs.size();
    fs.clear();
    if (!readKit(path, fs) || fs.size() != count)
      throw runtime_error(path);
    return;
  }
  if (fresh && !readKit(path, fs)) {
    fs.clear();
    fprintf(stderr, "Using source geometry for %s\n", path.c_str());
  }
  if (fs.empty()) {
    build();
    return;
  }
  for (auto &f : fs)
    tri(f.a, f.b, f.c, f.tile, f.gain);
}
} // namespace kits
