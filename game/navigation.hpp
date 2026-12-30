#include <Recast.h>
namespace navigation {
// Rebuild a short-range walk graph only when an agent loses its direct route.
// Sample the same doors, obstacles and floor heights as the movement code.
V steer(V base, V goal) {
  constexpr int n = 25, center = n * n / 2;
  constexpr float cell = .5f;
  float lo[] = {-6.25f, -8, -6.25f}, hi[] = {6.25f, 8, 6.25f};
  rcContext ctx(false);
  rcHeightfield raw;
  rcCompactHeightfield mesh;
  if (!rcCreateHeightfield(&ctx, raw, n, n, lo, hi, cell, .1f))
    return {};
  for (int k = 0; k < n * n; k++) {
    V p = base + V{(k % n - n / 2) * cell, 0, (k / n - n / 2) * cell};
    p.y = ground(p);
    int h = int(round((p.y - base.y + 8) * 10));
    if (h < 2 || h >= 159 || !valid(p) || !fitsLanding(p))
      continue;
    if (!rcAddSpan(&ctx, raw, k % n, k / n, h - 1, h, RC_WALKABLE_AREA, 1))
      return {};
  }
  if (!rcBuildCompactHeightfield(&ctx, 17, 3, raw, mesh) ||
      !mesh.cells[center].count)
    return {};
  int queue[n * n] = {center}, first[n * n]{}, end = 1, best = center;
  first[center] = center;
  auto score = [&](int i) {
    V v = base + V{(i % n - n / 2) * cell, 0, (i / n - n / 2) * cell} - goal;
    return v.dot(v);
  };
  for (int j = 0; j < end; j++) {
    int i = queue[j];
    if (score(i) < score(best))
      best = i;
    auto span = mesh.spans[mesh.cells[i].index];
    for (int d = 0; d < 4; d++) {
      if (rcGetCon(span, d) == RC_NOT_CONNECTED)
        continue;
      int next = i + rcGetDirOffsetX(d) + n * rcGetDirOffsetY(d);
      if (first[next])
        continue;
      first[next] = i == center ? next + 1 : first[i];
      queue[end++] = next;
    }
  }
  if (best == center)
    return {};
  int k = first[best] - 1;
  return V{float(k % n - n / 2), 0, float(k / n - n / 2)};
}
} // namespace navigation
