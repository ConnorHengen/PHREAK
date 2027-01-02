// Four persistent encounter slots per sector. Coordinates use the local survey.
enum Frame {
  Scout,
  Strider,
  Carrier,
  Beast,
  Kite,
  Bomber,
  Hound,
  Rail,
  Hunter,
  Beam,
  Roller,
  Seeker,
  Rider,
  Eel,
  Syringe,
  Triplet,
  Stilt,
  Viper,
  Trap,
  Battery,
  Bailiff,
  Jet,
  Crane,
  Mother,
  Champion
};
struct Encounter {
  int level, slot;
  Frame frame;
  const char *name;
  float z, offset, height, scale;
  int hp;
  float speed, range, period;
};
constexpr Encounter encounters[] = {
    {-1,6,Seeker,"CABLE TRACKER",337,-27,2.15f,.84f,36,2.1f,8,3.6f},
    {-1,7,Bomber,"MORAINE BOMBER",708,26,3.15f,1.f,59,1.28f,12,3.25f},
    {-1,8,Viper,"REFUGE VIPER",1348,36,2.65f,.95f,78,1.7f,12,2.65f},
    {-1,9,Triplet,"COL BATTERY",1818,-111,1.25f,1.f,108,0,16,3.1f},
    {-1,0,Scout,"GANTRY WATCH",293,-29,2.3f,.77f,32,1.5f,9,3.8f},
    {-1,1,Hound,"HOIST K9",323,-34,.54f,.87f,48,2.45f,2,2},
    {-1,2,Roller,"INTAKE PATROL",542,-32,.56f,.9f,58,2,10,2.65f},
    {-1,3,Kite,"FISSURE EYE",835,114,2.42f,.93f,64,2,11,2.9f},
    {-1,4,Hunter,"CIRQUE SENTRY",1080,248,1.34f,.95f,86,1.6f,11,3.4f},
    {-1,5,Beam,"ARRAY SENSOR",1594,-156,1.46f,.98f,94,0,15,2.4f},
    {0, 1, Hound, "CUSTOMS K9", -15, 18, .54, .87, 51, 2.4, 2, 2},
    {4, 4, Scout, "PIPE INSPECTOR", 128, -2, 2, .85, 54, 1.7, 10, 2.6},
    {5, 4, Roller, "TRANSIT PATROL", 166, 2, .55, .89, 62, 2, 9, 2.3},
    {6, 4, Seeker, "WEATHER EYE", 181, -2, 2, .92, 61, 1.9, 10, 2.45},
    {7, 4, Hound, "NIGHT WATCH", 126, -2, .57, 1, 72, 3, 2, 1.65},
    {7, 5, Beam, "WARD SENSOR", 179, 2, 1.55, .86, 54, 0, 12, 2.2},
    {9, 4, Syringe, "INFUSER", 42, 1, 1.62, .83, 57, 2, 8, 2},
    {9, 5, Hunter, "QUARANTINE", 150, -2, 1.32, .9, 86, 1.7, 10, 2.7},
    {8, 4, Hound, "BREAKER K9", 92, 2, .58, 1, 79, 3, 2, 1.65},
    {8, 5, Kite, "RELAY PATROL", 212, -2, 2.45, 1, 86, 1.6, 13, 2.35},
    {3, 2, Scout, "MAST EYE", 82, 2, 2.34, .93, 68, 1.8, 11, 2.5},
    {3, 4, Roller, "RELAY CART", 34, 1, .59, 1, 70, 1.9, 8, 2.3},
    {3, 5, Hunter, "UPLINK GUARD", 95, 1, 1.3, 1, 95, 1.35, 11, 2.85},
    {0, 3, Scout, "YARD EYE", -10, -5.4, 2, .76, 32, 1.5, 9, 3.6},
    {1, 3, Hound, "TRACKER", 42, -1, .54, .89, 56, 2.7, 2, 1.8},
    {2, 3, Roller, "SAMPLE CART", 16, 2, .56, .85, 42, 1.7, 7, 3},
    {4, 3, Scout, "INSPECTOR", 29, 1, 2, .79, 42, 1.6, 11, 3},
    {5, 3, Seeker, "LOST PROPERTY", 59, -1, 1.7, .8, 49, 1.6, 9, 2.8},
    {6, 3, Hound, "TRACKER", 104, -1, .54, .89, 62, 3, 2, 1.8},
    {7, 3, Scout, "WARD EYE", 65, 1, 2, .75, 45, 1.6, 11, 3},
    {9, 3, Hound, "TRACKER", 69, -1, .54, .89, 65, 3, 2, 1.7},
    {8, 3, Seeker, "BUS WATCH", 114, 1, 2, .89, 58, 1.9, 10, 2.6},
    {3, 3, Hound, "RIDGE HOUND", 45, 2, .54, .89, 66, 3, 2, 1.75},
    {0, 0, Roller, "BAGGAGE TUG", -7, 20, .55, .92, 58, 1.4, 8, 2.8},
    {1, 0, Scout, "LAMPREY", 13, 1, 2, .73, 38, 1, 11, 3},
    {1, 1, Beast, "RIME APE", 59, 2, .97, 1.25, 112, 2, 2, 1.7},
    {1, 2, Strider, "METER MAID", 71, -2, 1.58, 1.13, 136, 1, 13, 2.5},
    {2, 0, Hound, "SNIFFER", 26, 1, .45, .77, 47, 3.7, 1.55, 1.4},
    {2, 1, Syringe, "PHLEBOTOMIST", 52, 3, 1.63, .72, 43, 2, 6, 1.9},
    {2, 2, Beam, "EYELET", 72, -2, 1.47, .65, 35, 0, 11, 2},
    {4, 0, Roller, "KEG ROACH", 60, 2, .55, .89, 48, 1.8, 7, 2},
    {4, 1, Crane, "PALLET KING", 95, -20.5, 1.52, 1.36, 175, 1.28, 3.1, 2},
    {4, 2, Trap, "MASH MOUTH", 144, -2, .25, 1.28, 84, 0, 3, 1.7},
    {5, 0, Rider, "COURIER", 42, 2, .83, 1, 74, 4.6, 8, 2.3},
    {5, 1, Eel, "DRAIN SNAKE", 87, 33, .55, .93, 58, 2.4, 2, 1.9},
    {5, 2, Mother, "WEIR QUEEN", 83, 59.5, 1.1, 1.68, 202, 0, 13, 2.5},
    {6, 0, Kite, "CROSSWIND", 40, -1, 3, .93, 55, 1.4, 14, 2.2},
    {6, 1, Bomber, "HAILMAKER", 65, -2, 3.6, 1.34, 105, .82, 15, 3},
    {6, 2, Carrier, "SNOWPRESS", 147, 2, 2.24, 1.64, 218, .62, 14, 3.1},
    {7, 0, Seeker, "WAKE BELL", 33, -3, 1.65, .67, 34, 2.3, 9, 2},
    {7, 1, Triplet, "FOLDOUT", 100, 7.5, 1.56, .76, 55, 0, 11, 2.9},
    {7, 2, Hunter, "ORDERLY", 151, 1, 1.34, .94, 86, 1.65, 10, 2.55},
    {9, 0, Stilt, "CUSTODIAN", 86, 3, 1.8, .85, 68, 2.35, 8, 1.9},
    {9, 1, Bailiff, "REPOSSESSOR", 118, -1, 1.54, 1.19, 164, 2.1, 12, 2.6},
    {8, 0, Rail, "CABLE BUG", 36, -2, 2.6, .8, 45, 1.7, 12, 2.35},
    {8, 1, Jet, "FLUE DIVER", 74, 2, 2.65, .94, 103, 1.85, 13, 2.2},
    {8, 2, Champion, "THE EXECUTOR", 181, -2, 1.55, 1.4, 214, 1.05, 12, 2.65},
    {3, 0, Viper, "CUTLASS", 24, 2, 3.35, 1.12, 93, 1.55, 15, 2.55},
    {3, 1, Battery, "FLOODLIGHT", 69, -3, 1.6, 1.06, 90, 0, 14, 2.9}};
bool presentUnit(const Encounter &e){return e.level==(divide::active()?-1:g.level);}
const Encounter *encounter(int slot) {
  for (auto &e : encounters)
    if (presentUnit(e) && e.slot == slot)
      return &e;
  return nullptr;
}
bool aquatic(Frame k) { return k == Eel || k == Mother; }
bool airborne(Frame k) {
  return k == Scout || k == Kite || k == Bomber || k == Rail || k == Seeker ||
         k == Syringe || k == Viper || k == Jet;
}
V originOf(const Encounter &e) {
  if(e.level==-1){
    V p{2048+e.offset,0,e.z};
    p.y=divide::terrainAt(p); p.y=divide::floorAt(p);
    return p;
  }
  if (!e.level)
    return {e.offset, 0, e.z};
  if (aquatic(e.frame))
    return {e.offset, 13.35f, e.z};
  if (e.slot >= 3 || (e.level == 3 && e.slot == 2))
    for (float dz : {0.f, 1.5f, -1.5f, 3.f, -3.f})
      for (float side : {e.offset, -e.offset, 0.f, 2.f, -2.f}) {
        V p = route(e.z + dz, side);
        if (valid(p))
          return p;
      }
  return route(e.z, e.offset);
}
V unitCenter(const Encounter &e) {
  auto &s = g.unit(e.slot);
  V p = s.ready ? s.base : originOf(e);
  float y = e.height;
  if (airborne(e.frame) || aquatic(e.frame))
    y += sin(s.phase * 2) * (e.frame == Jet ? .88f : .17f);
  return p + Y * y;
}
struct RobotCloud {
  V p;
  float born = -10;
};
RobotCloud clouds[8];
void robotBlast(V p) {
  static unsigned next = 0;
  clouds[next++ % 8] = {p, clockTime};
}
void drawBlasts() {
  for (auto cloud : clouds) {
    float t = clockTime - cloud.born;
    if (t < 0 || t >= 1)
      continue;
    V c = cloud.p + Y * (t * t * .95f) - cam;
    float z = c.dot(cameraAxis), r = .23f + .89f * (1 - exp(-7 * t));
    if (z + r <= .02f)
      continue;
    float nearZ = max(.02f, z - r);
    float cx = W * .5f + lens * c.dot(rightAxis) / max(.02f, z);
    float cy = H * .5f - lens * c.dot(upAxis) / max(.02f, z);
    float size = r * (lens + max(abs(cx - W * .5f), abs(cy - H * .5f))) / nearZ;
    for (int y = max(0, int(cy - size)); y < min(H, int(cy + size) + 1); y++)
      for (int x = max(0, int(cx - size)); x < min(W, int(cx + size) + 1);
           x++) {
        V ray = cameraAxis + rightAxis * ((x - W * .5f) / lens) -
                upAxis * ((y - H * .5f) / lens);
        int k = y * W + x;
        float a = ray.dot(ray), b = ray.dot(c),
              disc = b * b - a * (c.dot(c) - r * r);
        if (disc <= 0)
          continue;
        float start = max(.02f, (b - sqrt(disc)) / a),
              end =
                  min(depth[k] > 0 ? 1 / depth[k] : 1e5f, (b + sqrt(disc)) / a);
        if (end <= start)
          continue;
        float stride = (end - start) / 8;
        U col = pixels[k];
        for (int j = 0; j < 8; j++) {
          V q = (ray * (end - stride * (j + .5f)) - c) * (1 / r);
          int u = int(180 + q.x * 43 + q.z * 19),
              v = int(180 + q.y * 43 - q.z * 23 - t * 36);
          float noise =
              float((firnTile[(v & 127) * 128 + (u & 127)] >> 16) & 255) / 255;
          // Overlap expanding gas lobes, with texture advected up through them.
          float density = .63f - q.dot(q);
          for (V offset :
               {V{-.49f, .17f, .13f}, V{.43f, .28f, -.17f}, V{.08f, .49f, .2f},
                V{-.2f, -.4f, -.26f}, V{.4f, -.29f, .19f}}) {
            V local = q - offset;
            density = max(density, .64f - local.dot(local) * 2.9f);
          }
          float detail =
              float(
                  (firnTile[((2 * v + u) & 127) * 128 + ((2 * u - v) & 127)] >>
                   8) &
                  255) /
              255;
          density += (noise - .81f) * 2.15f + (detail - .81f) * 1.45f;
          density = min(density, 3 * (1 - q.dot(q)));
          if (density <= 0)
            continue;
          float heat = clamp(density + .53f - 2.1f * t, 0.f, 1.f);
          U fire = rgb(48 + heat * 470, 43 + heat * heat * 204,
                       46 + heat * heat * heat * 98);
          col = composite(col, fire,
                          clamp(density * stride / r * 4 * (1 - t), 0.f, 1.f));
        }
        pixels[k] = col;
      }
  }
}
void drawUnits() {
  for (auto &e : encounters) {
    if (!presentUnit(e))
      continue;
    auto &s = g.unit(e.slot);
    V c = unitCenter(e);
    if ((c - cam).len() > 43)
      continue;
    if (s.damage >= e.hp) {
      if (!aquatic(e.frame)) {
        V p = s.base + Y * .07f;
        if (!divide::active() && (g.ammoDrops >> e.slot & 1)) {
          V a = p + Y * (.21f + .046f * sin(clockTime * 4));
          box(a - V{.19, 0, .12}, {.38, .19, .24}, 4);
          for (float x : {-.14f, .1f})
            box(a + X * x - Z * .126f, {.042, .20, .252}, 94, 2);
        }
        for (int j = 0; j < 5; j++) {
          V axis = X.yaw(j * 2.4f);
          pipe(p + axis * .12f, p + axis * (.36f + .063f * j), .082f,
               j % 2 ? 9 : 39);
        }
      }
      continue;
    }
    Frame k = e.frame;
    id = 800 + e.slot;
    float f = e.scale, phase = s.phase;
    float facing = s.ready ? s.yaw : pi;
    V front = Z.yaw(facing) * f, right = X.yaw(facing) * f, up = Y * f;
    auto point = [&](float x, float y, float z) {
      return c + right * x + up * y + front * z;
    };
    auto tube = [&](V a, V b, float r, int t) {
      pipe(a, b, r * f, t, s.flash > 0 ? 2.6f : 1.25f);
    };
    bool flesh = k == Beast || aquatic(k) || k == Trap;
    int skin = flesh                       ? (k == Beast ? 81 : 88)
               : k == Hunter || k == Crane ? 6
               : k == Champion             ? 39
                                           : 7;
    int glow = s.timer > (k == Champion && s.damage > e.hp / 2 ? e.period * .58f
                                                               : e.period) -
                             .53f
                   ? 63
                   : (s.damage > e.hp / 2 ? 110 : 94);
    // Tapered, chamfered hulls. A full atlas cell covers each panel.
    auto shell = [&](V center, float w, float h, float d, int plate) {
      auto rim = [&](int i, float height, float taper) {
        float a = (i + .5f) * pi / 4;
        return center + right * (w * taper * sin(a)) +
               front * (d * taper * cos(a)) + up * height;
      };
      for (int j = 0; j < 8; j++) {
        V a = rim(j, -h, .77), b = rim(j, 0, 1), cc = rim(j, h, .72);
        V u = rim(j + 1, -h, .77), v = rim(j + 1, 0, 1),
          w1 = rim(j + 1, h, .72);
        auto panel = [&](V l, V r, V top, V other, int t, float gain) {
          tri({l, 0, .999}, {r, .999, .999}, {other, .999, 0}, t, gain);
          tri({l, 0, .999}, {other, .999, 0}, {top, 0, 0}, t, gain);
        };
        panel(a, u, b, v, plate, .94);
        panel(b, v, cc, w1, j % 4 == 1 && !flesh ? 233 : plate, 1.36);
        tri({cc, 0, 0}, {w1, 1, 0}, {center + up * h, .5, 1}, plate, 1.45);
        tri({a, 0, 0}, {u, 1, 0}, {center - up * h, .5, 1}, plate, .71);
      }
    };
    bool large = k == Carrier || k == Strider || k == Crane || k == Champion;
    int plate = flesh                        ? skin
                : k == Carrier || k == Crane ? 231
                : k == Bailiff               ? 39
                                             : 232;
    shell(c, large ? .63f : .41f, large ? .34f : .265f,
          k == Carrier ? .93f : .43f, plate);
    float nose = k == Carrier ? .87f : .41f;
    V visor = c + front * nose + up * .05f;
    tube(visor - right * .19f, visor + right * .19f, .078, 9);
    quad(visor - right * .147f + front * .079f - up * .028f, right * .294f,
         up * .056f, glow, 2.45);
    if (!flesh && (c-cam).len()<19.f) {
      for(float side:{-1.f,1.f}){
        V housing=visor+right*(side*.205f);
        tube(housing-front*.093f,housing+front*.043f,.064f,4);
        tube(housing+front*.043f,housing+front*.059f,.046f,33);
        tube(housing+front*.059f,housing+front*.062f,.031f,glow);
        float shoulder=side*(large?.475f:.302f);
        for(int fin=0;fin<5;fin++){
          float z=-.19f+.063f*fin;
          tube(point(shoulder,.148f,z),point(shoulder*1.23f,.009f,z),.018f,33);
        }
      }
    }
    if (large) {
      for (int side : {-1, 1}) {
        V mount = point(side * .48f, .09f, .25f);
        tube(mount, mount + front * .52f, .092, 4);
        tube(mount + front * .47f, mount + front * .57f, .115, 6);
        tube(mount + front * .56f, mount + front * .584f, .071, glow);
        tube(point(side * .39f, .17f, -.14f), point(side * .39f, .55f, -.14f),
             .04, 9);
      }
    }
    if (k == Hunter || k == Bailiff || k == Jet || k == Champion ||
        k == Beast || k == Rider) {
      V h = c + up * (k == Rider ? .68f : .47f);
      shell(h, .234f, .191f, .216f, skin);
      quad(h - front * (-.226f) - right * .154f - up * .01f, right * .308f,
           up * .046f, glow, 2.42);
    }
    tube(c + front * .24f, c + front * .39f, .135f, glow);
    if (aquatic(k) || k == Trap) {
      for (int j = 0; j < (k == Eel ? 4 : 8); j++) {
        V axis = front.yaw(j * pi / (k == Eel ? 2 : 4)), a = c;
        for (int n = 1; n <= 5; n++) {
          V b = a + axis * .235f + up * (.14f * sin(phase * 4 + n + j) - .05f);
          tube(a, b, .14f - .018f * n, 89);
          a = b;
        }
      }
      tube(c, c + up * .49f, .1, 88);
      V eye = c + up * .5f;
      shell(eye, .23, .217, .225, 89);
      quad(eye + front * .224f - right * .133f - up * .133f, right * .266f,
           up * .266f, 91, 1.74);
    } else if (k == Beam || k == Triplet || k == Battery) {
      tube(c - Y * e.height, c, .13, 9);
      for (int j = -1; j <= 1; j++)
        if (!j || k == Triplet || (k == Battery && j > 0))
          tube(point(j * .2f, 0, .12),
               point(j * .2f, 0,
                     k == Triplet ? .28f + min(.48f, s.timer * .44f) : .76f),
               .078, 6);
    } else
      for (int side : {-1, 1}) {
        V u = right * side;
        if (k == Kite || k == Bomber || k == Viper) {
          V tip = c + u * (k == Bomber ? .98f : 1.36f) -
                  front * (k == Viper ? .87f : .22f);
          tri({c + front * .63f, 0, 0}, {tip, 1, .5}, {c - front * .67f, 0, 1},
              232, 1.5);
          tube(tip - front * .36f, tip + front * .26f,
               k == Bomber ? .22f : .11f, 7);
          tube(tip - front * .4f, tip - front * .36f, .105, 94);
        } else if (k == Roller || k == Rider) {
          V axle = c + front * (side * .47f) - up * (k == Rider ? .49f : .26f);
          tube(c, axle, .16, 6);
          tube(axle - right * .18f, axle + right * .18f, .34, 9);
          tube(axle - right * .19f, axle + right * .19f, .17, 7);
          if (k == Rider) {
            tube(c, c + up * .52f, .21, 39);
            tube(c + up * .49f, c + up * .78f, .16, 7);
            tube(c + up * .44f, point(side * .24, .17, .45), .086, 39);
          }
        } else if (airborne(k) && k != Jet) {
          V pod = c + u * (k == Rail ? .72f : .47f);
          tube(c, pod, .073, 4);
          tube(pod - up * .23f, pod + up * .19f, .13, skin);
          tube(pod - up * .28f, pod - up * .23f, .09, 94);
          if (k == Syringe)
            tube(pod, pod + front * .86f - up * .45f, .027, 7);
          if (k == Scout || k == Rail)
            tube(pod, pod + up * .56f, .026, 4);
          if (k == Seeker)
            tube(pod, pod + front * .46f, .08, 6);
        } else {
          int pairs = k == Carrier || k == Hound ? 2 : 1;
          for (int n = 0; n < pairs; n++) {
            float z = pairs == 1 ? 0 : n ? .44f : -.44f;
            float swing = side * (n ? -1 : 1) * sin(phase * 5);
            V hip = point(side * .23f, -.12f, z),
              foot = point(side * .39f,
                           k == Jet
                               ? -.84f
                               : -e.height / f + .09f + .12f * max(0.f, swing),
                           z + .2f * swing);
            V knee = (hip + foot) * .5f + front * (k == Strider ? -.33f : .21f);
            tube(hip, knee, k == Stilt ? .07f : .13f, skin);
            tube(knee, foot, .09, skin);
            if (large) {
              tube(knee - right * .174f, knee + right * .174f, .154, 9);
              tube(knee - right * .18f, knee + right * .18f, .104, 6);
              tube(knee, (knee + foot) * .5f, .139, 4);
              tube(foot - up * .04f, foot + up * .07f, .17, 9);
            }
            tube(foot - front * .1f, foot + front * .15f, .097, skin);
          }
          if (pairs == 2) {
            tube(c - front * .5f, c + front * .48f, .25, skin);
            continue;
          }
          V elbow = point(side * .53f, -.11f, .11);
          tube(c, elbow, .15, skin);
          float extension =
              k == Crane || k == Beast
                  ? .54f * max(0.f, 1 - abs(e.period - s.timer) * 3)
                  : 0.f;
          V hand = elbow + front * ((k == Crane ? .91f : .52f) + extension);
          tube(elbow, hand, .095, skin);
          if (k == Crane || k == Beast)
            tube(hand, hand + up * .46f, .092, skin);
          if (k == Champion || k == Bailiff)
            tube(elbow, elbow + up * .57f, .18, 6);
          if (k == Jet)
            tube(elbow, elbow - up * .52f, .095, 94);
          tube(c + up * .2f, c + up * (k == Stilt ? .75f : .54f), .17, skin);
        }
      }
    id = 0;
  }
}
