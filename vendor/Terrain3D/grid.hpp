// Native port of Terrain3DMesher::_generate_mesh, Terrain3D v1.1.0-stable.
// See LICENSE.txt. Replaces Godot RID and PackedArray with a triangle sink.
namespace terrain3d {
template <class Emit> void grid(int width, int depth, Emit emit) {
  for (int y = 0; y < depth; y++)
    for (int x = 0; x < width; x++) {
      int bl = y * (width + 1) + x, br = bl + 1, tl = bl + width + 1,
          tr = tl + 1;
      if ((x + y) % 2 == 0) {
        emit(bl, tr, tl);
        emit(bl, br, tr);
      } else {
        emit(bl, br, tl);
        emit(tl, br, tr);
      }
    }
}
} // namespace terrain3d
