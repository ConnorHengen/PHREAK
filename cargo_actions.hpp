bool inFreight() { return !g.level && g.p.x < -7 && g.p.z > 20 && g.p.z < 32; }
bool canTakeCargo() {
  return inFreight() && target.target >= 400 &&
         target.target < 400 + freight::count &&
         (target.p - g.p - Y * (crouch ? 1.02f : 1.57f)).len() < 2.55f &&
         (positionOf(g.freightRoom.cargo[target.target - 400].p) - g.p).len() <
             3.15f;
}
bool canResupply() {
  return inFreight() && g.freightRoom.flags == 1 && g.p.x < -20.6f;
}
bool freightAction() {
  if (heldCargo >= 0)
    heldCargo = -1;
  else if (canTakeCargo()) {
    heldCargo = target.target - 400;
    announce("FIRE TO THROW   /   USE TO RELEASE");
  } else if (canResupply()) {
    g.hp = min(100, g.hp + 35);
    g.reserve += guns[g.weapon].capacity;
    g.freightRoom.flags |= 2;
    saveGame();
    announce("MEDICAL SUPPLIES   /   AMMO RECOVERED");
  } else
    return false;
  typing = false;
  handTime = .36f;
  sound(135, .14, .4);
  return true;
}
void updateFreight(float dt) {
  if (g.level || g.p.z < 14 || g.p.z > 36) {
    heldCargo = -1;
    return;
  }
  syncCargo();
  auto &r = g.freightRoom;
  V hand =
      g.p + Y * (crouch ? 1.02f : 1.57f) + Z.pitch(g.look).yaw(g.angle) * 1.64f;
  if (heldCargo >= 0 &&
      (!inFreight() || (positionOf(r.cargo[heldCargo].p) - g.p).len() > 3.6f))
    heldCargo = -1;
  auto previous = r.cargo;
  freight::step(r.cargo, dt, heldCargo, {hand.x, hand.y, hand.z});
  for (int i = 0; i < freight::count; i++) {
    auto &box = r.cargo[i];
    float loss =
        positionOf(previous[i].velocity).len() - positionOf(box.velocity).len();
    if (i != heldCargo && loss > 1.45f)
      soundAt(positionOf(box.p), 82 + 7 * i, .14f + .018f * loss, .29f,
              min(1.6f, loss * .27f));
  }
  if (!r.flags && freight::loaded(r.cargo, heldCargo)) {
    r.flags = 1;
    saveGame();
    announce("WEIGHT VERIFIED   /   STORES UNLOCKED");
    soundAt({-19, 4, 29}, 76, 1.5, .4, 2);
  }
  if (r.flags)
    r.door = min(2.8f, r.door + dt * 1.6f);
}
bool bumpCargo(V next, V motion) {
  for (int i = 0; i < freight::count; i++) {
    if (i == heldCargo)
      continue;
    V center = positionOf(g.freightRoom.cargo[i].p);
    V offset = center - next;
    if (offset.y < -.34f || offset.y > 1.86f)
      continue;
    offset.y = 0;
    if (offset.dot(offset) < .36f && motion.dot(offset) > 0) {
      pushCargo(i, motion * 28, center);
      return true;
    }
  }
  return false;
}
