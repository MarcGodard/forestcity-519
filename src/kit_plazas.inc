  // Outdoor shopping centres keep the ordinary trading hours and doors.
  void plazaWalk(MB m, const TownHouse &h, float w, float depth) {
    int n = int(ceilf(w / 4));
    for (int i = 0; i < n; i++) {
      float a = w * i / n, b = w * (i + 1) / n;
      vec3 p = xform(m.X, {(a + b) * .5f, 0, depth * .65f});
      float y = gTown.lift(p) - h.base + .012f;
      m.st = S(0xd3c9b7, M_SIDEWALK, .88f);
      m.bbox({a, y - .34f, 0}, {b, y, depth});
      hold(m, {a, y - .34f, 0}, {b, y, depth}, SF_CONCRETE, false);
    }
  }
  void plazaWindow(MB m, const TownHouse &h, const Town::Shop *s, float x, float a, bool fine, bool vacant = false) {
    float r = x + a, l = x - a;
    float y = gTown.lift(xform(m.X, {x, 0, 1})) - h.base;
    const Finish frame = S(0xa5aca8, M_METAL, .42f), dark = S(0x303335, M_PLAIN, .62f);
    m.st = dark;
    m.bbox({l - .1f, y - .19f, .09f}, {r + .1f, 3.72f, .23f});
    if (vacant) {
      glassWall(m, l, r, y, 3.6f, .24f, 3, y, 3.6f, 5);
    } else {
      float q = windowRoom(s, int(x) & 3);
      float u = (q < 0 ? 9 * 25.2f : q) + 3;
      m.st = shopGlass(s, s ? s->trade : 'S', unsigned(x * 71));
      // The shop shader's ceiling is three metres above the sill.
      m.quadUV({l, y, .24f}, {r, y, .24f}, {r, 3.6f, .24f}, {l, 3.6f, .24f}, {u, 0, u + 2 * a, 2.96f});
    }
    m.st = frame;
    for (float dx : {-1.28f, 0.f, 1.28f}) m.box({x + dx, y + 1.18f, .28f}, {.05f, 1.18f, .052f});
    m.box({x, y + 2.36f, .28f}, {a, .049f, .056f});
    if (!fine) return;
    for (float z : {-1.f, 1.f}) {
      int count = std::max(1, int(roundf((a - 1.28f) / 1.57f)));
      m.st = frame;
      for (int j = 0; j <= count; j++) {
        float d = x + z * lerp(1.28f, a, float(j) / count);
        m.box({d, 2.94f + y / 2, .28f}, {.037f, .68f - y / 2, .047f});
        if (j) m.box({d, y + 1.23f, .28f}, {.037f, 1.23f, .047f});
      }
      m.box({x + z * .64f, y + .132f, .28f}, {.64f, .132f, .05f});
      m.box({x + z * .64f, y + 1.07f, .32f}, {.64f, .05f, .035f});
      m.st = dark;
      m.box({x + z * .16f, y + 1.02f, .37f}, {.021f, .29f, .033f});
      m.st = S(0xe4dfd3, M_PLAIN, .87f);
      m.box({x + z * (a + 1.28f) / 2, y + .14f, .27f}, {(a - 1.28f) / 2, .15f, .058f});
    }
    m.st = S(0x38383b, M_PLAIN, .94f);
    m.box({x, y + .034f, 1.12f}, {1.48f, .014f, .71f});
    if (s && !vacant && a > 4.5f && s->sells != 'h' && s->sells != 'c') {
      bool sale = s->sells == 'w';
      m.st = S(sale ? 0xb43031 : 0xd8572b, M_PLAIN, .79f);
      m.box({l + 1.07f, y + 1.42f, .336f}, {.62f, .43f, .01f});
      shopName(m, sale ? "SALE" : "SPECIALS", 0, l + 1.07f, y + 1.42f, .36f, 1.1f, .25f, 0xfff7dc);
    }
  }
  // Keep the surveyed boards in older packs in step with the names at the till.
  static const char *plazaRows(const mat4 &X, const TownLook &k) {
    if (gTown.file == "london-on" && len(vec2{X.m[12] - 6233, X.m[14] + 2333}) < 35) {
      if (k.is("rows", "SPRINGBANK SLEEP")) return "SOUTHWEST MATTRESS CO.";
      if (k.is("rows", "TALBOT MENSWEAR")) return "SOHO THREADS";
      if (k.is("rows", "FORKS WORKWEAR")) return "HURON THREADS";
      if (k.is("rows", "LOONIE LANE")) return "TOONIE TOWN";
    }
    return k.get("rows");
  }
#include "kit_argyle.inc"
#include "kit_sherwood.inc"
  bool townPlaza(const TownHouse &h, bool fine) {
    if (h.kind != TB_STORE && h.kind != TB_ROW) return false;
    for (auto &p : gTown.plazas) {
      if (!p.fits(h) || h.shop.size() != p.front.size()) continue;
      townSherwood(h, p, fine);
      return true;
    }
    return false;
  }
