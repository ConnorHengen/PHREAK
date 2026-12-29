struct Person {
  int district, outfit;
  V a, b;
  const char *name, *line, *again;
};
constexpr Person people[] = {{0,
                              3,
                              {5.45, 0, -19},
                              {5.45, 0, -14},
                              "LEN / LEAD CLIMBER",
                              "I COUNTED FORTY BOARDING CAR SIX",
                              "THE TAPE IS ON THE HIGH STACK TO YOUR LEFT"},
                             {4,
                              1,
                              {-4, -10, 88},
                              {-4, -10, 94},
                              "DAN / ROPE TEAM",
                              "WE SHIPPED THE LAST BATCH TO THE CLINIC",
                              "THE INSPECTION HATCH IS STILL OPEN"},
                             {5,
                              0,
                              {-1, 14, 76},
                              {-5, 14, 74},
                              "MAVIS / CLIMBER",
                              "THE WEST ESCALATOR ONLY RUNS DOWN",
                              "CLIMB THE GREEN PLINTHS BY THE DELI"},
                             {5,
                              2,
                              {-12.35, 14, 74},
                              {-12.35, 14, 76},
                              "RAY / DELI",
                              "BRIDGE CONTROLS ARE UP ON THE LEFT",
                              "TWO DOLLARS. AT THE COUNTER."},
                             {5,
                              1,
                              {4, 18, 92},
                              {-4, 18, 92},
                              "IRA / ROUTE SETTER",
                              "PATCH THE BOX OFFICE TO BYPASS ROOF SECURITY",
                              "YOU CAN GET OUT THROUGH THE POOL"},
                             {5,
                              0,
                              {10.5, 14, 75},
                              {10.5, 14, 83},
                              "JO / RIDGE SCOUT",
                              "I USED TO WALK TO THE STATION FROM HERE",
                              "THE BOILER IS KNOCKING AGAIN"},
                             {5,
                              1,
                              {17.4, 14, 103},
                              {17.4, 14, 111},
                              "SAL / LIFEGUARD",
                              "NO RUNNING. EVEN DURING EVACUATIONS.",
                              "STAY LEFT OF THE SLIDE FOR THE EXIT"},
                             {5,
                              3,
                              {29, 14, 98},
                              {34, 14, 98},
                              "ADA / ICE CLIMBER",
                              "THE GAUGE ONLY GOES UP TO SAFE",
                              "THE DRAIN CONNECTS BOTH BOILER BAYS"},
                             {7,
                              0,
                              {-1, 0, 12},
                              {-1, 0, 16},
                              "BEV / BELAYER",
                              "I GOT TWELVE OF THEM OUT OF THE WARD",
                              "LISTEN BEFORE OPENING A DOOR"},
                             {5,
                              3,
                              {38, 14, 108},
                              {38, 14, 101},
                              "CAL / DRAINS",
                              "THAT IS NOT AN ECHO",
                              "FOLLOW THE WATER TO THE NEXT GRILLE"},
                             {9,
                              2,
                              {-3.2, 0, 16},
                              {-3.2, 0, 21},
                              "SOL / RESCUE CLIMBER",
                              "THOSE WRISTBANDS ARE TRAM TICKETS",
                              "THEY MOVE WHEN YOU BREAK THE GLASS"},
                             {5,
                              3,
                              {11.6, 18, 83},
                              {11.6, 18, 85.9},
                              "MEL / SUMMIT TEAM",
                              "I LEFT A COPY AT THE END OF THIS RAIL",
                              "MIND THE WEST GATE WHEN IT OPENS"},
                             {6,
                              3,
                              {4, 3.5, 46},
                              {.5, 3.166667, 48.0},
                              "SATO / WEATHER CREW",
                              "THE BALLOON HAS A CAMERA",
                              "THE WEST LAB HAS A LIFT"},
                             {8,
                              1,
                              {-16, -6.4, 86},
                              {-13, -4.8, 91},
                              "ELI / POWER CREW",
                              "KEEP LOW ON THE RIDGE",
                              "THE SPARE COILS ARE UPSTAIRS"},
                             {3,
                              3,
                              {-14, 10, 86},
                              {-13, 10, 91},
                              "KAI / MAST CREW",
                              "THEY ARE TRACKING YOUR FOOTPRINTS",
                              "MOVE WHILE THE WIND IS UP"}};
constexpr int headCount = sizeof people / sizeof *people;
static_assert(headCount <= 15);
V positionAt(int i) {
  auto &p = people[i];
  return p.a + (p.b - p.a) * g.resident(i).progress;
}
bool atDeli() {
  return g.level == 5 && g.p.x < -9.25f && g.p.x > -11.5f && g.p.z > 73 &&
         g.p.z < 77 && g.p.y < 15;
}
int neighbour() {
  for (int i = 0; i < headCount; i++)
    if (g.level == people[i].district && (positionAt(i) - g.p).len() < 1.86f)
      return i;
  return -1;
}
bool panicAt(V p) {
  return (g.alarm > 0 && (g.p - p).len() < 19) ||
         (g.level == 5 && g.blast > 0 && p.z > 85);
}
void drawLocals() {
  for (int i = 0; i < headCount; i++) {
    auto &p = people[i];
    if (g.level != p.district)
      continue;
    Guard actor{positionAt(i)};
    V delta = actor.p - cam;
    if (delta.len() > 23 || cameraAxis.dot(delta) < -.5f)
      continue;
    actor.phase = g.resident(i).phase;
    guard(actor, 0, p.outfit, g.resident(i).facing, panicAt(actor.p));
  }
  for (int i = 0; i < 4; i++)
    if (g.bills[i] > 0) {
      V p = g.guards[i].p + Y * (.40f + .037f * sin(clockTime * 3));
      V w = rightAxis * .46f;
      quad(p - w * .5f, w, upAxis * .23f, 225 + clamp(g.bills[i], 1, 3), 1.25);
    }
}
