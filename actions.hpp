void enterLevel(int level) {
  targeting = {};
  auto old = g;
  g = State{};
  g.level = level;
  g.open = g.feed = 1;
  g.weapon = old.weapon;
  g.ammo = old.ammo;
  g.reserve = old.reserve;
  copy_n(old.stock, 3, g.stock);
  copy_n(old.loaded, 3, g.loaded);
  g.hp = min(100, old.hp + 20);
  g.p = route(2);
  g.lamp = 1;
  for (int i = 0; i < 4; i++) {
    auto &e = g.guards[i];
    e.p = route(mission().spawns[i], i % 2 ? -1.f : 1.f);
    e.hp = role(i) == 1 ? 96 : 75;
  }
  for (auto &d : drops)
    d = {};
  cut = 1.55f;
  handTime = 0;
  kick = reloadTime = zoom = jumpBuffer = flash = 0;
  saveGame();
  announce(mission().name);
}
void action() {
  int i = nearbyGun();
  if (i >= 0) {
    int gun = gunType(i);
    g.taken |= 1 << i;
    equip(gun);
    g.reserve += guns[gun].capacity;
    typing = false;
    handTime = .52f;
    announce(string("RECOVERED  /  ") + guns[gun].name);
    return;
  }
  if (!g.level) {
    use();
    typing = true;
    handTime = .92f;
    return;
  }
  typing = true;
  handTime = .92f;
  if (g.level) {
    if (!g.step) {
      typing = false;
      handTime = .48f;
      g.step++;
      saveGame();
      announce(mission().message);
    } else if (g.step == 1) {
      hacking = true;
      hackIndex = 0;
      handTime = 1;
      g.look = -.37f;
      g.angle = atan2(goal().x - g.p.x, goal().z - g.p.z);
    } else if (g.level < 3)
      enterLevel(g.level + 1);
    else {
      session = false;
      menu(3);
    }
  }
}
void survival(float dt) {
  cut = max(0.f, cut - dt);
  if (hacking)
    handTime = .7f + .2f * sin(clockTime * 6);
  else
    handTime = max(0.f, handTime - dt);
  bool exposed = outside(g.p);
  g.cold = clamp(g.cold + dt * (exposed ? .016f + .004f * g.level : -.055f),
                 0.f, 1.f);
  if (g.cold >= 1) {
    if ((g.coldTick -= dt) <= 0) {
      g.hp -= 5;
      hurt = .84f;
      g.coldTick = 1;
      sound(83, .31f, .32f);
      if (g.hp <= 0) {
        session = false;
        menu(4);
      }
    }
  }
  for (auto &f : g.prints)
    f.life = max(0.f, f.life - dt * (1 + g.level) * .015f);
}
void hackKey(bool up) {
  if (!hacking)
    return;
  if (up != codeBit(hackIndex)) {
    hackIndex = 0;
    sound(72, .22, .5);
    return;
  }
  sound(620 + hackIndex * 96, .08);
  if (++hackIndex == codeLength()) {
    hacking = false;
    handTime = .42f;
    g.step = 2;
    saveGame();
    announce("ROOT ACCESS GRANTED");
  }
}
