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
