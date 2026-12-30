// Snapshot only on the simulation thread. The worker reads immutable authored
// data and its private copy. A new request cannot publish an older result.
struct Payload {
  State state;
  lighting::Map probes;
};
future<Payload> pendingSector;
bool synchronousTest = false;
bool prepared = false;
int previousRoom(int level) {
  int prev = 0;
  for (int next : campaign) {
    if (next == level)
      return prev;
    prev = next;
  }
  return -1;
}
bool upPanel() {
  float z = g.p.z - threshold().z;
  return g.transit == 1 && z > .4f && z <= 2.4f && heldCargo < 0;
}
bool returnPanel() {
  return !g.transit && visits.has(previousRoom(g.level)) && g.p.z < -1.6f &&
         g.p.z > -4.55f && heldCargo < 0;
}
State buildSector(int level) {
  State n{};
  n.level = level;
  if (n.level == 2)
    n.brood.members[0].p = {2, 1.68f, 20};
  n.open = n.feed = n.lamp = 1;
  auto &m = missions[n.level - 1];
  for (int i = 0; i < 4; i++) {
    float z = m.spawns[i];
    int j = 0;
    while (j < 8 && m.path[j + 1].z <= z)
      j++;
    auto a = m.path[j], b = m.path[j + 1];
    float f = (z - a.z) / (b.z - a.z);
    n.guards[i].p = {a.x + (b.x - a.x) * f + plans[n.level].offsets[i],
                     a.y + (b.y - a.y) * f, z};
    n.guards[i].hp =
        (m.roles[i] == 1 ? 96 : 75) + (n.level >= 4 && i >= 2 ? 24 : 0);
  }
  return n;
}
void prepareSector() {
  int dest = g.returning ? previousRoom(g.level) : following(g.level);
  bool cave = g.level == 8 && !g.returning && !g.cave.cleared;
  bool visited = visits.has(dest);
  State saved = visited ? visits.rooms[dest] : State{};
  auto task = [dest, cave, visited, saved]() {
    return Payload{visited ? saved : buildSector(dest),
                   lighting::read(cave ? 10 : dest)};
  };
  try {
    pendingSector = async(launch::async, task);
  } catch (const system_error &) {
    pendingSector = async(launch::deferred, task);
  }
  prepared = true;
}
void beginTransfer() {
  g.transit = g.level == 3 ? 5 : 1;
  g.gap = 0;
  sealSound();
  announce(g.level == 3 ? "BURST SENT   /   WAIT FOR RESPONSE"
                        : "LINK LIVE   /   BOARD AIRLOCK");
}
void transferTick(float dt) {
  if (g.secret == 2 && bypass())
    g.returnDoor = min(2.5f, g.returnDoor + dt * 1.65f);
  if (g.secret == 1)
    g.panelHeight = min(2.5f, g.panelHeight + dt * 1.65f);
  if (!g.transit)
    return;
  if (g.transit == 5) {
    g.gap += dt;
    if (g.gap >= 2 && g.gap - dt < 2)
      announce(tapeCount() == 10 ? "KIM   /   I AM READING ALL FORTY NAMES"
                                 : "PILOT   /   EVERY FLAT IS WATCHING");
    if (g.gap >= 5) {
      g.transit = 6;
      saveGame();
      announce("EVAC READY   /   USE TERMINAL TO LEAVE");
    }
    return;
  }
  if (g.transit == 1) {
    g.gap = min(3.3f, g.gap + 2.1f * dt);
    if (Trigger{threshold() + V{0, 1, 4}, {1.6f, 2, 1.6f}}.contains(g.p)) {
      g.transit = 2;
      sealSound();
      prepareSector();
    }
  } else if (g.transit == 2) {
    if (!prepared)
      prepareSector();
    g.gap -= dt * 2.1f;
    if (g.gap <= -.95f) {
      if (!synchronousTest && pendingSector.wait_for(chrono::seconds(0)) ==
                                  future_status::timeout) {
        g.gap = -.95f;
        return;
      }
      auto next = pendingSector.get();
      lighting::active = std::move(next.probes);
      if (g.level == 8 && !g.returning && !g.cave.cleared) {
        g.cave.active = true;
        g.cave.anchor = g.p;
        g.cave.beast = hollow::perch(0);
        g.p = {100, 0, 2};
        g.angle = g.look = g.vy = 0;
        g.transit = 0;
        prepared = false;
        detachCover();
        resetManeuver();
        targeting = {};
        g.grip = {};
        for (auto &p : projectiles)
          p = {};
        g.hp = max(75, g.hp);
        g.reserve = max(g.reserve, 3 * guns[g.weapon].capacity);
        saveGame();
        announce("BLACK ICE   /   FOUR SHELVES TO THE MAST");
        return;
      }
      auto old = g;
      visits.remember();
      V offset = g.returning ? g.p + Z * 6 : g.p - threshold();
      detachCover();
      g = next.state;
      resetManeuver();
      g.outfit = old.outfit;
      g.ascent=old.ascent;
      g.credits = old.credits;
      g.ruptured = old.ruptured;
      g.met = old.met;
      copy_n(old.bag, 3, g.bag);
      copy_n(old.survey, 10, g.survey);
      charge[0] = charge[1] = 0;
      for (auto &p : projectiles)
        p = {};
      prepared = false;
      g.returning = old.returning;
      g.p = g.returning ? threshold() + offset : offset - Z * 6;
      g.gap = 0;
      g.angle = old.angle;
      g.look = old.look;
      g.vy = old.vy;
      g.lamp = old.lamp;
      g.hp = old.hp;
      g.cold = old.cold;
      g.evidence = old.evidence;
      g.weapon = old.weapon;
      copy_n(old.magazines, 5, g.magazines);
      copy_n(old.reserves, 5, g.reserves);
      g.ammo = old.ammo;
      g.reserve = old.reserve;
      copy_n(old.loaded, 3, g.loaded);
      copy_n(old.stock, 3, g.stock);
      g.transit = 3;
      targeting = {};
      resetFreight();
      for (auto &s : shards)
        s.life = 0;
      for (auto &d : drops)
        d = {};
      sealSound();
      saveGame();
      announce(g.level ? mission().name : "01 / DEAD AIR");
    }
  } else if (g.transit == 3) {
    g.gap = min(3.3f, g.gap + dt * 2.1f);
    if (g.gap >= 3.3f && (!g.returning || g.p.z < threshold().z - .55f)) {
      g.returning = false;
      g.transit = 0;
    }
  }
}
