// Survey sections are the building centreline. Sweep a closed profile along
// the two eaves. Different occupancies use different spandrels and soffits.
namespace envelope {
using hall::girder;
void bay(V a, V b, int side, float h, int wall) {
  V axis = X * side, run = b - a;
  bool lab = g.level == 2 || g.level == 7 || g.level == 9;
  bool works = g.level == 4 || g.level == 8;
  float neck = lab ? .77f : works ? .61f : .69f;
  float cut = lab ? .54f : works ? 1.25f : .95f;
  // Skirting, recessed field, fascia, sloping shoulder, roof return, outer
  // skin.
  V profile[] = {axis * .48 - Y * .37,
                 Y * (-.37),
                 axis * (-.1f) + Y * .09,
                 axis * (-.1f) + Y * .28,
                 Y * .37,
                 Y * (neck * h - .25),
                 axis * (-.08f) + Y * (neck * h - .18),
                 axis * (-.08f) + Y * (neck * h),
                 axis * (-cut) + Y * (h - .26),
                 Y * h,
                 axis * .48 + Y * h};
  int finish[] = {126,
                  232,
                  126,
                  232,
                  wall,
                  232,
                  lab ? 127 : works ? 122 : 124,
                  plan().ceiling,
                  232,
                  126,
                  120};
  for (int j = 0; j < 11; j++) {
    V start = profile[j], end = profile[(j + 1) % 11];
    quad(a + start, run, end - start, finish[j],
         j == 4   ? 1.18f
         : j == 7 ? .83f
                  : 1.f,
         2.25);
  }
  // Recessed service strip and column capitals follow the actual sloping run.
  int bays = max(1, int(run.len() / 4.8f));
  for (int j = 0; j < bays; j++) {
    V v = a + run * (float(j) / bays), d = run * (1.f / bays);
    V head = v + profile[7];
    girder(v, head, .115, 232);
    girder(head, v + profile[8], .126, works ? 123 : 232);
    if (!fabrication::visible(head + d * .5, d.len() * .5 + h))
      continue;
    V p = head + d * .17 - axis * .056 - Y * .091;
    girder(p, p + d * .66, .038, lab ? 224 : works ? 6 : 129, 1.67);
    if (works) {
      V foot = v + Y * .38;
      girder(foot, head + d * .19, .085, 122);
      girder(foot + d, head + d * .81, .085, 122);
    }
  }
}
// Stepped-back upper facade and cantilevered entrance canopy. The gate's
// original clear width and height also define the underside of the canopy.
void facade(V mid, float half, float high, float clear, float facing,
            float radius) {
  V out = Z * facing;
  if (!fabrication::visible(mid + Y * high, radius * 2 + high + 9))
    return;
  int skin = g.level == 5 ? 196 : g.level == 1 ? 120 : g.level == 8 ? 122 : 124;
  int count = max(3, int(radius * .8f));
  for (int floor = 0; floor < 2; floor++) {
    V start =
        mid - X * radius + Y * (high + floor * 3.2f) - out * (floor * .67f);
    float width = 2 * radius / count;
    for (int j = 0; j < count; j++) {
      V a = start + X * (width * j);
      quad(a, X * width, Y * 3.2, skin, 1.03, 2.4);
      girder(a, a + Y * 3.2, .12, 232);
      V w = a + Y * .76 + X * .16 + out * .035;
      quad(w, X * (width - .32f), Y * 1.86, g.level == 5 ? 13 : 129, 1.6);
      girder(w, w + X * (width - .32f), .087, 232);
      girder(w + X * (width * .5f - .16f),
             w + X * (width * .5f - .16f) + Y * 1.86, .038, 126);
    }
    fabrication::span(start + Y * 3.2 - out * .67, X * (radius * 2), out * 1.07,
                      skin);
  }
  V lintel = mid + Y * (clear + .48f);
  fabrication::span(lintel - X * (half + .61), X * (half * 2 + 1.22f),
                    out * 2.32, 232);
  for (int s : {-1, 1}) {
    V p = lintel + X * (s * (half + .33f));
    girder(p - Y * .31, p - Y * .31 + out * 2.26, .048, 224, 1.8);
    pipe(p + Y * 1.44, p + out * 2.15, .055, 4);
  }
}
} // namespace envelope
