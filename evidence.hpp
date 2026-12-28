// Annex coordinates measure distance away from the main wall and along the
// corridor.
struct Annex {
  int span, side, sign;
  float depth;
  const char *name;
  const char *inscription;
  const char *action;
  const char *result;
};
constexpr Annex rooms[] = {
    {-1, 1, 97, 5, "PUMP 3", "SHIFT NOTE / THEY FOLLOW THE HISS", "PURGE TANKS",
     "PRESSURE RELEASED   /   MOVE NOW"},
    {6, -1, 96, 6, "MED BAY", "TRIAGE / SIX SUITS. FIVE HEARTBEATS.",
     "USE TRAUMA KIT", "WOUNDS TREATED"},
    {2, 1, 98, 7, "ISOLATION", "LAST ENTRY / IT LEARNED MY BADGE CODE",
     "VENT SEDATIVE", "SPECIMENS SLOWED"},
    {4, -1, 99, 5, "RESCUE", "MANIFEST / LEAVE A SEAT FOR SEN",
     "RADIO THE PILOT", "HEAT PACKS ONLINE"},
    {4, 1, 97, 7, "DESALINATION", "FILTERS / ORGANIC RESIDUE",
     "OPEN MALT VALVE", "INTAKE DRAINED"},
    {4, -1, 99, 6, "BRAKE HOUSE", "CABLE LOAD / 13 PASSENGERS", "ARM THE BRAKE",
     "CABLE BRAKE ARMED"},
    {4, 1, 98, 8, "SIGNAL LAB", "ECHO DELAY / NEGATIVE", "ISOLATE THE RETURN",
     "ECHO CAPTURED"},
    {4, -1, 96, 7, "INFIRMARY", "BED 12 / NO PULSE", "TRANSFER OXYGEN",
     "WARD STABLE"},
    {4, 1, 97, 6, "BUS B", "SURGE / DISCONNECT FIRST", "PULL THE BREAKER",
     "CIRCUIT SAFE"},
    {4, 1, 98, 7, "PERFUSION", "SPECIMENS RESPOND TO FOOTSTEPS",
     "CUT NUTRIENT FLOW", "PUMPS OFF   /   BROOD WEAKENED"}};
bool needsPanel() {
  return g.level >= 4 && g.step == 1 && !(g.evidence & (1u << g.level));
}
const Annex &room() { return rooms[g.level]; }
float startZ() { return g.level ? mission().path[room().span].z : 1; }
float endZ() { return g.level ? mission().path[room().span + 1].z : 18; }
float wallX(float z) {
  if (!g.level)
    return 7;
  auto a = section(z);
  return a.x + room().side * a.r;
}
V local(float x, float t, float h = 0) {
  float z = startZ() + t * (endZ() - startZ());
  return {wallX(z) + room().side * x, h + (g.level ? section(z).y : 0), z};
}
bool used() { return (g.evidence >> g.level) & 1; }
V devicePos() { return local(room().depth - .6f, .48f); }
bool nearPanel() { return (g.p - devicePos()).len() < 1.84f; }
bool inRoom(V v) {
  if (g.cave.active)
    return false;
  return v.z > startZ() && v.z < endZ() &&
         (v.x - wallX(v.z)) * room().side > .15f;
}
bool bypass() { return g.level == 1 || g.level == 2 || g.level >= 4; }
bool annexCollision(V p) {
  if (p.z < startZ() || p.z > endZ())
    return false;
  float side = (p.x - wallX(p.z)) * room().side,
        t = (p.z - startZ()) / (endZ() - startZ());
  if (bypass() && g.returnDoor >= 2.2f && side >= room().depth - .94f &&
      side < room().depth + 2.9f && t > .16f && t < .84f &&
      (side > room().depth + .35f || t > .66f))
    return true;
  if (g.panelHeight >= 2.2f && side >= room().depth - .94f &&
      side < room().depth + 2.9f && t > .16f && t < .34f)
    return true;
  if (side < -.76f || side > room().depth - .94f || t < .042f || t > .958f)
    return false;
  if (side < .39f && !((t > .108f && t < .24f) || (t > .76f && t < .892f)))
    return false;
  if (side > 1.43f && side < room().depth - 2.15f && t > .405f && t < .59f)
    return false;
  return !g.level || p.y + .18f >= section(p.z).y;
}
float caption = 0;
U evidenceAtlas[65536];
