// Bits 0..26 chart the route. Bit 30 tracks the handset.
constexpr unsigned tapeFlag = 1u << 29;
struct Dispatch {
  const char *lead, *recording, *hint;
};
constexpr Dispatch feeds[] = {
    {"LEN WANTS THE MISSING TRAM ON THE EVENING NEWS.",
     "LEN / CAR SIX LEFT WITH FORTY NIGHT WORKERS.", "UPPER FREIGHT STACK"},
    {"SEN HEARD THE DRIVER AFTER THE LINE WENT DEAD.",
     "SEN / SAME COUGH. SAME PAUSE. IT WAS A LOOP.", "WINCH APPROACH"},
    {"VALE KEPT THE ORIGINAL INTAKE RECORDS.",
     "VALE / THE LAB BOOKED FORTY BEDS BEFORE THE CRASH.", "INTAKE BENCH"},
    {"THE ROOF ANTENNA CAN REACH EVERY HOME IN THE CITY.",
     "KIM / I HAVE THE PASSENGER LIST. READ IT ON AIR.", "LAST ROOF BARRIER"},
    {"THE CULTURE CAME FROM AN INDUSTRIAL WATER LINE.",
     "ORTIZ / I SIGNED THE RELEASE. THEY CALLED IT YEAST.",
     "FERMENTER CATWALK"},
    {"LIN CUT THE TRAM LINE TO STOP A SECOND DEPARTURE.",
     "LIN / CAR SIX IS PARKED UNDER THE CINEMA.", "EAST GALLERY"},
    {"THE STORM WARNING KEPT RESCUE AIRCRAFT AWAY.",
     "BASU / NO WIND AT THE PAD. THE READINGS WERE COPIED.", "WEATHER DECK"},
    {"REED HID THE SURVIVORS IN THE CLOSED DORMITORY.",
     "REED / TWELVE CAN WALK. SEND STRETCHERS FOR THE REST.", "NIGHT WARD"},
    {"THE EMERGENCY CHANNEL IS CARRYING A FALSE ALL CLEAR.",
     "OKAFOR / USE THE OLD TV MAST. IT IS OFF THEIR GRID.", "RELAY APPROACH"},
    {"TRACE THE MISSING PASSENGERS THROUGH THE NURSERY.",
     "VALE / THE PATIENT NUMBERS MATCH THE TRAM TICKETS.", "NURSERY ENTRY"}};
int tapeCount() {
  int n = 0;
  for (auto bits : g.survey)
    if (bits & tapeFlag)
      ++n;
  return n;
}
V tapeSite() {
  if (!g.level)
    return dockCache + X * .57f;
  if (g.level == 5)
    return {11.36f, 18, 80.64f};
  constexpr int station[] = {0, 21, 13, 90, 53, 0, 36, 76, 193, 19};
  for (auto &b : islands)
    if (b.level == g.level && b.z == station[g.level])
      return anchor(b) + Y * b.height;
  return {};
}
void drawTape() {
  if (g.survey[g.level] & tapeFlag)
    return;
  V p = tapeSite();
  if ((cam - p).len() > 34)
    return;
  box(p - V{.28, 0, .19}, {.56, .095, .38}, 39, 1.28);
  box(p - V{.26, -.06, .2}, {.52, .024, .4}, 94, 1.9);
  V w = X.yaw(clockTime * 1.5f) * .49f;
  quad(p - w * .5f + Y * (.23f + .05f * sin(clockTime * 3)), w, Y * .34f, 225,
       1.55);
}
