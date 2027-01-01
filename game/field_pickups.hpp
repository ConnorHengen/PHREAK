// Gear IDs match the wardrobe and the GLB primitive order (offset by one).
// Each depot exposes the first unclaimed piece of its kit. Ownership is
// persistent, while an unfinished reach can safely be abandoned on reload.
constexpr int kitsAt[9][6] = {{1, 13, 25, 37, 49, 3},  {4, 14, 26, 39, 50, 15},
                              {5, 16, 27, 40, 51, 28}, {7, 17, 29, 41, 52, 42},
                              {8, 18, 30, 43, 53, 19}, {9, 20, 31, 44, 54, 32},
                              {6, 21, 33, 45, 55, 56}, {10, 22, 34, 46, 57, 58},
                              {11, 23, 35, 47, 59, -1}};
constexpr bool completeKit() {
  bool seen[60]{};
  for (int i : {0, 2, 12, 24, 36, 38, 48})
    seen[i] = true;
  for (auto &row : kitsAt)
    for (int i : row)
      if (i != -1) {
        if (i < 0 || i >= 60 || seen[i])
          return false;
        seen[i] = true;
      }
  for (bool present : seen)
    if (!present)
      return false;
  return true;
}
static_assert(completeKit());
int nextPiece(int depot) {
  for (int i : kitsAt[depot])
    if (i >= 0 && !g.outfit.has(i / 12, i % 12))
      return i;
  return -1;
}
V depotAnchor(int d) {
  int r = d % 3;
  if (d < 3)
    return cache(r) + X * (lockerX[r] > 0 ? -1.18f : 1.18f) - Z * .32f;
  if (d < 6)
    return point(r, -2.25f, 12) + Y * 11.5f; // relay deck
  if (d < 9)
    return camp(r) + X * .65f;
  if (d == 9)
    return village() + opening[2].offset - X * .78f;
  return target(3) - X * .95f;
}
V depotAt(int d) {
  V p = depotAnchor(d);
  p.y = supportAt(p);
  return p;
}
bool available(int d) {
  if (d == 9)
    return g.ascent.flags & radio;
  if (d == 10)
    return g.ascent.flags & bit(3);
  int r = d % 3;
  return g.ascent.flags & (d < 3 ? (64u << r) : d < 6 ? (1u << r) : rescued(r));
}
// The lower cabinet bits, axe and TV flags share this saved field.
unsigned rationBit(int d) { return 1u << (8 + d); }
constexpr unsigned lockerBit(int d) { return 1u << (19 + d); }
bool lockerOpen(int d) { return d >= 6 || (g.opened & lockerBit(d)); }
bool blocksLocker(V p) {
  for (int d = 0; d < 6; d++) {
    if (!available(d))
      continue;
    V q = p - depotAnchor(d);
    if (abs(q.x) < .53f && abs(q.z) < .44f) {
      float h = p.y - depotAt(d).y;
      if (h > -.25f && h < 1.87f)
        return true;
    }
  }
  return false;
}
bool stocked(int d) { return !(g.opened & rationBit(d)); }
V parcelAt(int d) { return depotAt(d) + V{-.31f, .34f, -.16f}; }
float caseTop(V p, float h) {
  for (int d = 0; d < 11; d++) {
    if (!available(d))
      continue;
    V q = p - depotAnchor(d);
    if (abs(q.x) < .46f && abs(q.z) < .29f) {
      float base = depotAt(d).y;
      if (p.y >= base - .04f)
        h = max(h, base + (d < 6 ? 1.91f : .37f));
    }
  }
  return h;
}
int depotNear() {
  for (int d = 0; d < 11; d++)
    if (available(d) && abs(g.p.z - depotAnchor(d).z) < 1.62f &&
        (g.p - depotAt(d)).len() < 1.62f &&
        (d < 6 || stocked(d) || (d < 9 && nextPiece(d) >= 0)))
      return d;
  return -1;
}
constexpr int clothing = 3, firearm = 63, wallet = 67, salvage = 71,
              parcel = 77;
// Match each display to its lowest vertex, including folded (horizontal)
// trousers. Cache once because the bind mesh is immutable during play.
constexpr float centreY[] = {1.68f, 1.23f, .58f, .15f, 1.27f};
constexpr float displayScale[] = {.84f, .44f, .39f, .62f, .57f};
V pieceAt(int d, int i) {
  static float offsets[60]{};
  int row = i / 12;
  if (!offsets[i]) {
    float low = 2;
    for (auto &v : alpine::pieces[i + 1])
      low = min(low, row == 2 ? v.p.z : v.p.y - centreY[row]);
    offsets[i] = .337f - low * displayScale[row];
  }
  if (d < 6) {
    int row = i / 12;
    float y = row == 0   ? 1.68f
              : row == 1 ? 1.12f
              : row == 2 ? .94f
              : row == 3 ? .5f
                         : 1.14f;
    return depotAt(d) + Y * y - Z * .045f;
  }
  return depotAt(d) + Y * offsets[i];
}
V origin;
void beginTake(int kind, V at) {
  taking = kind;
  origin = at;
  takeLeft = handTime = .7f;
  typing = false;
}
V gunAt(int k) { return g.guards[k].p + V{-.2f, .16f, .24f}; }
V moneyAt(int k) { return g.guards[k].p + V{.24f, .12f, -.16f}; }
