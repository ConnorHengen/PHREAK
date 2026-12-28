// Two caches per district plus the Customs loft. Values are saved in Outfit.
V cacheLocation(int j) {
  if (j == 2)
    return {22.32f, 3.24f, -19.6f};
  if (j == 1)
    return local(room().depth + 2, .25f);
  return tapeSite() + X * .38f;
}
int firstSlot(int j) { return j == 1 ? 2 : 0; }
int endSlot(int j) { return j == 0 ? 2 : 5; }
int rewardIndex(int j) { return j == 2 ? 11 : g.level + 1; }
bool collected(int j) { return g.outfit.has(firstSlot(j), rewardIndex(j)); }
void parcels() {
  for (int j = 0; j < (g.level ? 2 : 3); j++) {
    if (collected(j))
      continue;
    V p = cacheLocation(j);
    if ((p - cam).len() > 26)
      continue;
    box(p + V{-.21, .02, -.128}, {.42, .25, .256}, 231, 1.45);
    box(p + V{-.218, .24, -.136}, {.436, .048, .272}, 4);
    for (float x : {-.139f, .107f})
      box(p + V{x, 0, -.145}, {.035, .292, .29}, 6);
    pipe(p + Y * .29, p + Y * .314, .063, 94, 2.2f);
  }
}
bool hasGuide() {
  return g.level == 0 || g.level == 1 || g.level == 5 || g.level == 8;
}
V teacher() { return !g.level ? V{-2, 0, -13} : route(6, -1.45); }
bool guideNear() { return hasGuide() && (g.p - teacher()).len() < 2; }
void mentor() {
  if (!hasGuide() || (teacher() - cam).len() > 28)
    return;
  Guard elder{teacher()};
  V d = g.p - elder.p;
  guard(elder, 0, 4, atan2(d.x, d.z));
}
