  // ---- houses of a city pack by the part of town they stand in: "houses" in its JSON, one line of the pack's text for each kind, see Town::homely ----
  // Where a house stands, its storeys, roof, garage and door are its own (TownHouse::plan, from tools/city_houses.py). Which wall, colour, porch it has is chance out of the shares of its kind.
  // Shares: "value:weight,value:weight". Walls: b.colour brick, s. boards, k. shingles, p. plaster, t. split stone, "=" as the wall below.
  //   wall up gable back   ground floor, floors above it, gable ends, and (face=1: only the front is dressed) the other sides
  //   roof trim paint gate   colours of shingles, window frames, front door, garage door
  //   win     tall | sash | grid | picture | slider     entry  steps hood gable posts porch half rail over arch belt
  //   gablet dormer chimney shutter bay half_round pier   chance of each. stack: brick (up the side wall) wall front wide pipe
  //   base    height of the ground floor. mix: how much neighbours differ, 1 as much as anybody. arch, rake: old window heads, boards along the gable. unit, unit_garage: rows
  static float homeShare(const TownLook &k, const char *key, float usual = 0) { return k.num(key, usual); }
  static std::string homePick(const TownLook &k, const char *key, float u, const char *usual) {
    const char *s = k.get(key, usual);
    float all = 0;
    for (int pass = 0; pass < 2; pass++) {
      float at = 0;
      for (const char *p = s; *p;) {
        const char *e = p + strcspn(p, ":,"), *n = p + strcspn(p, ",");
        const float w = *e == ':' ? (float)atof(e + 1) : 1;
        at += w;
        if (pass && u * all <= at) return std::string(p, e);
        p = *n ? n + 1 : n;
      }
      all = at;
    }
    return "";
  }
  static unsigned homeInk(const std::string &s) { return (unsigned)strtoul(s.c_str() + (s.size() > 1 && s[1] == '.' ? 2 : 0), nullptr, 16); }
  static vec3 brown(vec3 c) {  // baked clay in this sun comes out far redder than on any photograph
    const float l = dot(c, vec3{.3f, .55f, .15f});
    return lerp(vec3{l, l, l}, c, c.x > c.y * 1.35f ? .64f : .86f) * .94f;
  }
  static Finish homeClad(const std::string &s) {
    const unsigned c = homeInk(s);
    switch (s.empty() ? 's' : s[0]) {
      case 'b': return S(brown(rgb(c)), M_BRICK, .85f, 0, .6f);
      case 't': return S(c, M_BRICK, .85f, 0, 1);  // 1: long flat stones
      case 'k': return S(c, M_ROOF, .9f, 0, .5f);
      case 'p': return S(c, M_PLAIN, .9f);
      default: return siding(c);
    }
  }
  struct HomeStyle {
    const TownLook *k;
    Rng r;
    std::string wall, up, gable, back, entry, win;
    Finish roof;
    unsigned trim, paint, gate;
    bool brick;
  };
  static HomeStyle homeStyle(const TownHouse &h) {
    HomeStyle q{&gTown.homely[h.plan.style - 1], Rng(h.seed * 29 + 11)};
    const TownLook &k = *q.k;
    // Those who were built together look alike: within some ninety metres the same draw decides, and each house strays from it as far as "mix" lets it.
    const float mix = k.num("mix", 1);
    const int gx = (int)floorf(h.p[0].x / 90), gz = (int)floorf(h.p[0].y / 90);
    Rng kin((uint32_t)(gx * 7349 + gz * 91193 + h.plan.style * 577));
    const auto u = [&](float most = 1) {
      const float a = kin.f(), b = q.r.f(), m = std::min(mix, most);
      const float v = m >= 1 ? b : a + (b - .5f) * m;
      return v - floorf(v);
    };
    q.wall = homePick(k, "wall", u(), "s.dedcd6");
    q.up = homePick(k, "up", u(), "=");
    if (q.up == "=") q.up = q.wall;
    q.gable = homePick(k, "gable", u(), "=");
    if (q.gable == "=") q.gable = q.up;
    q.back = k.num("face", 0) > 0 ? homePick(k, "back", u(), "=") : "=";
    if (q.back == "=") q.back = k.num("face", 0) > 0 && !k.has("back") ? q.up : q.wall;
    q.roof = S(homeInk(homePick(k, "roof", u(), "3d3d3b")), M_ROOF, .95f, 0, .5f);
    q.roof.col = q.roof.col * q.r.r(.92f, 1.08f);
    q.trim = homeInk(homePick(k, "trim", u(), "ecebe4"));
    q.paint = homeInk(homePick(k, "paint", q.r.f(), "33271f"));
    q.gate = homeInk(homePick(k, "gate", u(), "e8e6de"));
    q.entry = homePick(k, "entry", u(), "steps");
    q.win = k.get("win", "sash");
    q.brick = q.wall[0] == 'b' || q.wall[0] == 't';
    return q;
  }
  static int homeUnits(const TownHouse &h, float w) {  // doors in a wall of a row
    const float U = gTown.homely[h.plan.style - 1].num("unit", 0);
    return U > 0 && w > 4.4f ? std::max(1, (int)roundf(w / U)) : 0;
  }
  static float homeUnitDoor(float w, int n, int i) { return (i + (i & 1 ? .8f : .2f)) * w / n; }  // two and two beside each other
  // The front door of a house with a plan: its foot on the wall, and along that wall to the right.
  static vec2 homeDoor(const TownHouse &h, vec2 *side) {
    const size_t n = h.p.size();
    const vec2 a = h.p[(h.plan.door + 1) % n], b = h.p[h.plan.door % n];
    const float w = std::max(.1f, len(b - a));
    const vec2 r = (b - a) * (1 / w);
    if (side) *side = r;
    const int k = homeUnits(h, w);
    return a + r * (k ? homeUnitDoor(w, k, k / 2) : std::min(h.plan.dx, w));
  }
  void homeWindow(MB &m, const HomeStyle &q, float x, float y, float ww, float wh, float v, int cell, bool fine, bool brick, bool grand) {
    const float a = x - ww * .5f, b = x + ww * .5f;
    const int lights = fine ? std::max(1, (int)ceilf(ww / 1.45f)) : 1;
    if (fine) {
      m.st = S(q.trim, M_PLAIN, .6f);
      const float t = brick ? .07f : .11f;
      m.bbox({a - t, y - t, 0}, {b + t, y, brick ? .13f : .1f}, 16);
      m.bbox({a - t, y + wh, 0}, {b + t, y + wh + t, .1f}, 16);
      m.bbox({a - t, y, 0}, {a, y + wh, .1f}, 28);
      m.bbox({b, y, 0}, {b + t, y + wh, .1f}, 28);
      for (int i = 1; i < lights; i++) m.bbox({a + ww * i / lights - .035f, y, 0}, {a + ww * i / lights + .035f, y + wh, .09f}, 28);
      if (q.win == "slider" && lights == 1) m.bbox({x - .03f, y, 0}, {x + .03f, y + wh, .088f}, 28);
      if (q.win == "tall" || q.win == "sash") m.bbox({a, y + wh * .5f - .03f, 0}, {b, y + wh * .5f + .03f, .086f}, 19);
      if (q.win == "grid") m.bbox({a, y + wh * .66f - .025f, 0}, {b, y + wh * .66f + .025f, .086f}, 19);
      if (brick && q.k->num("arch", 0) > 0) {  // a head of bricks on edge, higher in the middle
        m.st = homeClad(q.wall);
        m.st.col = m.st.col * 1.12f;
        m.bbox({a - .12f, y + wh + t, 0}, {b + .12f, y + wh + .26f, .05f}, 16);
        m.bbox({a + ww * .2f, y + wh + .26f, 0}, {b - ww * .2f, y + wh + .34f, .05f}, 20);
      } else if (brick && grand) {
        m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
        m.bbox({a - .15f, y + wh + t, 0}, {b + .15f, y + wh + .3f, .06f}, 16);
      }
    }
    m.st = S(0xffffff, M_WINDOW, .1f);
    for (int i = 0; i < lights; i++) {
      const float p = a + ww * i / lights, s = a + ww * (i + 1) / lights, u = (cell + i) * 3.1f + (3.1f - (s - p)) * .5f;
      m.quadUV({p, y, .045f}, {s, y, .045f}, {s, y + wh, .045f}, {p, y + wh, .045f}, {u, v, u + s - p, v + wh});
    }
  }
  // A gable that looks out of the front (z) with its ridge going back: middle x, half width g, eaves y, rise, from z0 at the wall back to z1. The wall under it is someone else's.
  void homeGable(const mat4 &X, float x, float g, float y, float rise, float z0, float z1, float ov, Finish roof, Finish end, unsigned trim, bool rake, bool fine) {
    MB m = mb();
    m.X = X;
    const float e = y - ov * rise / g, f = z0 + ov * .8f, G = g + ov;
    m.st = roof;
    slope(m, {x + G, e, f}, {x + G, e, z1}, {x, y + rise, z1}, {x, y + rise, f});
    slope(m, {x - G, e, z1}, {x - G, e, f}, {x, y + rise, f}, {x, y + rise, z1});
    m.st = end;
    m.quad({x - g, y, z0}, {x + g, y, z0}, {x, y + rise, z0}, {x, y + rise, z0});
    m.st = S(trim, M_PLAIN, .7f);
    m.quad({x - G, e - .01f, z1}, {x + G, e - .01f, z1}, {x, y + rise - .03f, f - .01f}, {x, y + rise - .03f, f - .01f});  // seen from below: the soffit of the overhang, near enough
    if (!fine) return;
    const float t = rake ? .24f : .16f;  // the board along the edge
    for (float s : {-1.f, 1.f}) {
      const vec3 p{x + s * G, e - .02f, f + .012f}, q{x, y + rise - .02f, f + .012f}, d{0, t, 0};
      s < 0 ? m.quad(p - d, q - d, q, p) : m.quad(q - d, p - d, p, q);
    }
  }
  // Plain and hipped roofs over a box; along: the ridge runs along x.
  void homeRoof(const mat4 &X, float x0, float x1, float z0, float z1, float y, float rise, float ov, int form, Finish roof, Finish end, unsigned trim, bool fine) {  // always closed on every side: roofs run into each other, what is hidden costs little
    MB m = mb();
    m.X = X;
    const bool across = form == 1 || (form == 2 && z1 - z0 > x1 - x0);
    // p: along the ridge, q: across it
    const float p0 = across ? z0 : x0, p1 = across ? z1 : x1, q0 = across ? x0 : z0, q1 = across ? x1 : z1, b = (q1 - q0) * .5f, c = (q0 + q1) * .5f;
    const float e = y - ov * rise / std::max(.5f, b), P0 = p0 - (form == 2 ? ov : ov * .7f), P1 = p1 + (form == 2 ? ov : ov * .7f), Q0 = q0 - ov, Q1 = q1 + ov;
    const float in = form == 2 ? std::min(b * .92f, (p1 - p0) * .5f) : p0 - P0, R0 = form == 2 ? p0 + in : P0, R1 = form == 2 ? p1 - in : P1;
    const auto v = [&](float p, float h, float q) { return across ? vec3{q, h, p} : vec3{p, h, q}; };
    const auto face = [&](vec3 a, vec3 b, vec3 c, vec3 d) { across ? slope(m, b, a, d, c) : slope(m, a, b, c, d); };
    m.st = roof;
    face(v(P0, e, Q1), v(P1, e, Q1), v(R1, y + rise, c), v(R0, y + rise, c));
    face(v(P1, e, Q0), v(P0, e, Q0), v(R0, y + rise, c), v(R1, y + rise, c));
    if (form == 2) {
      face(v(P1, e, Q1), v(P1, e, Q0), v(R1, y + rise, c), v(R1, y + rise, c));
      face(v(P0, e, Q0), v(P0, e, Q1), v(R0, y + rise, c), v(R0, y + rise, c));
    } else {
      const auto wall = [&](vec3 a, vec3 b, vec3 c) { across ? m.quad(b, a, c, c) : m.quad(a, b, c, c); };
      m.st = end;
      wall(v(p1, y, q1), v(p1, y, q0), v(p1, y + rise, c));
      wall(v(p0, y, q0), v(p0, y, q1), v(p0, y + rise, c));
      m.st = S(trim, M_PLAIN, .7f);
      for (float s : {1.f, -1.f})  // boards along both edges
        for (float g : {1.f, -1.f}) {
          const float p = s > 0 ? P1 + .012f : P0 - .012f;
          const vec3 a = v(p, e - .02f, c + g * (Q1 - c)), t = v(p, y + rise - .02f, c), d{0, .16f, 0};
          (s * g > 0) != across ? m.quad(a - d, t - d, t, a) : m.quad(t - d, a - d, a, t);
        }
    }
    m.st = S(trim, M_PLAIN, .8f);  // gutter boards, and what is under the eaves
    for (int s = 0; s < 2 && fine; s++) {
      const float q = s ? Q0 : Q1;
      const vec3 a = v(P0, e - .15f, q), b = v(P1, e - .15f, q), u{0, .16f, 0};
      (s == 0) != across ? m.quad(a, b, b + u, a + u) : m.quad(b, a, a + u, b + u);
      if (form != 2) continue;
      const vec3 f = v(s ? P0 : P1, e - .15f, Q1), g = v(s ? P0 : P1, e - .15f, Q0);
      (s == 0) != across ? m.quad(f, g, g + u, f + u) : m.quad(g, f, f + u, g + u);
    }
    m.st.col = m.st.col * .82f;
    const float d = fine ? e - .15f : e;  // no gutter boards far away: it closes at the edge of the roof
    const float A = form == 2 ? P0 : p0, B = form == 2 ? P1 : p1;
    if (form != 2)  // under the edges that stand out over the gables it goes up with the roof
      for (int s = 0; s < 4; s++) {
        const float o = s & 1 ? P1 : P0, i = s & 1 ? p1 : p0, q = s & 2 ? Q1 : Q0;
        const vec3 a = v(o, e - .02f, q), b = v(i, e - .02f, q), t = v(i, y + rise - .02f, c), r = v(o, y + rise - .02f, c);
        cross(b - a, t - a).y < 0 ? slope(m, a, b, t, r) : slope(m, b, a, r, t);
      }
    const vec3 a = v(A, d, Q0), g = v(B, d, Q0), k = v(B, d, Q1), l = v(A, d, Q1);
    across ? m.quad(l, k, g, a) : m.quad(a, g, k, l);
  }
  bool homeRoom(const mat4 &X, float x0, float x1, float z) const {  // green or paved for a porch down there?
    for (float x : {x0, (x0 + x1) * .5f, x1}) {
      const vec3 p = xform(X, {x, 0, z});
      const TownClass c = gTown.at(p.x, p.z);
      if (c != TC_YARD && c != TC_GRASS && c != TC_PAVED) return false;
    }
    return true;
  }
  // The way in at x of a wall (m), w wide, whose floor is b0 above the ground. lo, hi: how far to either side a porch may go. Returns how deep it is.
  float homeEntry(MB &m, const HomeStyle &q, std::string kind, float x, float w, float b0, float F, float lo, float hi, bool two, bool fine) {
    Rng r = q.r;
    const Finish trim = S(q.trim, M_PLAIN, .6f), stone = S(0x9c988e, M_STONE, .85f, 0, .5f), base = q.brick ? homeClad(q.wall) : stone;
    float d = kind == "porch" || kind == "half" ? 2.3f : kind == "posts" || kind == "arch" ? 1.6f : kind == "over" ? 1.5f : kind == "gable" ? 1.25f : 1.15f;
    float a = kind == "porch" ? lo : kind == "half" ? (x < w * .5f ? lo : std::max(lo, w * .5f)) : x - (kind == "over" ? 2.2f : 1.45f), b = kind == "porch" ? hi : kind == "half" ? (x < w * .5f ? std::min(hi, w * .5f) : hi) : x + (kind == "over" ? 2.2f : 1.45f);
    a = std::max(a, lo), b = std::min(b, hi);
    const float need = kind == "steps" || kind == "rail" || kind == "hood" || kind == "belt" ? 0 : 2.1f;
    if (need > 0 && (b - a < need || x - a < .8f || b - x < .8f || !homeRoom(m.X, a + .1f, b - .1f, d + .6f))) kind = "hood", d = 1.15f;
    const bool deep = kind == "porch" || kind == "half" || kind == "posts" || kind == "arch" || kind == "over";
    if (!deep) a = x - .85f, b = x + .85f;
    const float top = std::min(b0 + 2.55f, b0 + F - .12f), y = b0 - .03f;
    if (fine || deep) {
      m.st = kind == "porch" || kind == "half" ? S(0x7c766c, M_PLY, .8f) : stone;
      m.bbox({a, kind == "porch" || kind == "half" ? y - .14f : -1.2f, 0}, {b, y, d}, 16 | 4);
      if (kind == "porch" || kind == "half") m.st = base, m.bbox({a + .08f, -1.2f, 0}, {b - .08f, y - .14f, d - .12f}, 16 | 12);
      hold(m, {a, 0, 0}, {b, y, d}, SF_CONCRETE, false);
    }
    const int n = std::max(1, (int)ceilf(y / .2f) - 1);
    if (fine) {
      m.st = stone;
      for (int i = 1; i <= std::min(n, 6); i++) m.bbox({x - .7f, -1.2f, d + (i - 1) * .29f}, {x + .7f, y * (1 - (float)i / (n + 1)), d + i * .29f}, 16 | 4);
      hold(m, {x - .7f, 0, d}, {x + .7f, y * .5f, d + std::min(n, 6) * .29f}, SF_CONCRETE, false);
    }
    if (deep) {
      const bool piers = q.k->num("pier", 0) > 0 && r.chance(q.k->num("pier", 0)), stoneFoot = kind == "posts" && q.wall[0] == 't';
      const int k = std::max(1, (int)roundf((b - a) / (kind == "porch" ? 2.5f : 3.2f)));
      const float t = kind == "arch" ? .19f : kind == "posts" || piers ? .11f : .075f;
      for (int i = 0; i <= k; i++) {
        const float p = lerp(a + .24f, b - .24f, (float)i / k);
        if (piers || stoneFoot) m.st = base, m.bbox({p - .22f, y, d - .46f}, {p + .22f, y + .95f, d - .02f}, 4);
        m.st = trim;
        m.bbox({p - t, y + (piers || stoneFoot ? .95f : 0), d - .24f - t}, {p + t, top, d - .24f + t}, fine ? 12 : 12 | 16);
        if (fine && !(kind == "posts" || kind == "arch" || kind == "over") && i < k) {  // a rail, open where one comes up
          const float e = lerp(a + .24f, b - .24f, (i + 1.f) / k);
          if (x > p && x < e) continue;
          for (float h : {.16f, .82f}) m.bbox({p, y + h, d - .27f}, {e, y + h + .07f, d - .21f}, 0);
          for (float z = p + .36f; z < e - .15f; z += .36f) m.quad({z - .025f, y + .23f, d - .23f}, {z + .025f, y + .23f, d - .23f}, {z + .025f, y + .82f, d - .23f}, {z - .025f, y + .82f, d - .23f});
        }
      }
      m.st = trim;
      m.bbox({a - .08f, top, 0}, {b + .08f, top + .24f, d + .06f}, 16 | 8);
      const float room = two ? F + b0 + .75f - top - .24f : .22f;  // up to the sills of the windows above
      const bool peak = (kind == "posts" || kind == "arch") && b - a < 4.2f && r.chance(.6f) && two;
      if (peak)
        homeGable(m.X, (a + b) * .5f, (b - a) * .5f, top + .24f, std::min((b - a) * .28f, 1.f), d, 0, .12f, q.roof, homeClad(q.gable), q.trim, false, fine);
      else {
        const float up = std::max(.12f, std::min(room, kind == "porch" ? .85f : .5f)), o = .22f, Y = top + .24f;
        m.st = q.roof;
        slope(m, {a - o, Y - .02f, d + o}, {b + o, Y - .02f, d + o}, {b + o * .2f, Y + up, .02f}, {a - o * .2f, Y + up, .02f});
        m.quad({b + o * .2f, Y - .1f, .02f}, {a - o * .2f, Y - .1f, .02f}, {a - o * .2f, Y + up, .02f}, {b + o * .2f, Y + up, .02f});  // its back, higher than the eaves of a low house
        m.quad({a - o, Y - .02f, .02f}, {a - o, Y - .02f, d + o}, {a - o * .2f, Y + up, .02f}, {a - o * .2f, Y + up, .02f});
        m.quad({b + o, Y - .02f, d + o}, {b + o, Y - .02f, .02f}, {b + o * .2f, Y + up, .02f}, {b + o * .2f, Y + up, .02f});
      }
    } else if (kind == "gable") {  // a steep little roof over the door
      m.st = homeClad(q.wall);
      for (float s : {-1.f, 1.f}) m.bbox({x + s * .98f - .2f, 0, 0}, {x + s * .98f + .2f, b0 + 2.2f, .5f}, 16 | 4);
      homeGable(m.X, x, 1.18f, b0 + 2.2f, 1.25f, .5f, 0, .14f, q.roof, homeClad(q.gable), q.trim, true, fine);
    } else if (kind == "hood") {
      if (r.chance(.5f))
        homeGable(m.X, x, .85f, b0 + 2.36f, .42f, .95f, 0, .1f, q.roof, homeClad(q.gable), q.trim, false, fine);
      else {
        m.st = trim;
        m.bbox({x - .95f, b0 + 2.4f, 0}, {x + .95f, b0 + 2.52f, .95f}, 16 | 8);
        m.st = q.roof;
        slope(m, {x - 1.02f, b0 + 2.51f, 1.02f}, {x + 1.02f, b0 + 2.51f, 1.02f}, {x + 1.02f, b0 + 2.86f, .02f}, {x - 1.02f, b0 + 2.86f, .02f});
      }
      if (fine) {
        m.st = trim;
        for (float s : {-1.f, 1.f}) m.bbox({x + s * .8f - .04f, b0 + 1.9f, 0}, {x + s * .8f + .04f, b0 + 2.4f, .08f}, 28), m.bbox({x + s * .8f - .04f, b0 + 2.3f, 0}, {x + s * .8f + .04f, b0 + 2.4f, .8f}, 24);
      }
    }
    if (fine && (kind == "rail" || (n > 2 && !deep))) {  // iron rails up the steps
      m.st = S(0x24262a, M_METAL, .5f, 0, .3f);
      for (float s : {-1.f, 1.f}) {
        const float z = d + std::min(n, 6) * .29f;
        m.cyl({x + s * .74f, y + .85f, .1f}, {x + s * .74f, y + .85f, d}, .02f, .02f, 4, false), m.cyl({x + s * .74f, y + .85f, d}, {x + s * .74f, .9f, z}, .02f, .02f, 4, false);
        m.cyl({x + s * .74f, y, d}, {x + s * .74f, y + .85f, d}, .02f, .02f, 4, false), m.cyl({x + s * .74f, 0, z}, {x + s * .74f, .9f, z}, .02f, .02f, 4, false);
      }
    }
    return d;
  }
  void homeLeaf(MB &m, const HomeStyle &q, float x, float b0, bool fine, unsigned paint) {
    m.st = S(q.trim, M_PLAIN, .6f);
    m.bbox({x - .62f, b0, 0}, {x + .62f, b0 + 2.3f, .16f}, 20);
    m.st = S(paint, M_PLAIN, .45f);
    m.bbox({x - .48f, b0 + .02f, .16f}, {x + .48f, b0 + 2.1f, fine ? .2f : .32f}, 20);
    if (!fine) return;
    m.st = S(rgb(paint) * .7f, M_PLAIN, .5f);
    for (float s : {-1.f, 1.f})
      for (int k = 0; k < 2; k++) m.bbox({x + s * .23f - .15f, b0 + .25f + k * .72f, .2f}, {x + s * .23f + .15f, b0 + .8f + k * .72f, .206f}, 28 | 3);
    m.st = S(0xffffff, M_WINDOW, .1f);
    m.quadUV({x - .34f, b0 + 1.74f, .212f}, {x + .34f, b0 + 1.74f, .212f}, {x + .34f, b0 + 1.98f, .212f}, {x - .34f, b0 + 1.98f, .212f}, {x * 3.1f + 1.2f, 1.7f, x * 3.1f + 1.9f, 1.95f});
    m.st = S(0xb8a878, M_METAL, .3f);
    m.bbox({x + .36f, b0 + .98f, .2f}, {x + .42f, b0 + 1.06f, .25f}, 16);
  }
  void homeGate(MB &m, const HomeStyle &q, float x0, float w, bool fine, bool panes) {
    const Finish frame = S(q.trim, M_PLAIN, .6f);
    m.st = frame;
    m.bbox({x0 - .12f, .02f, 0}, {x0 + w + .12f, 2.3f, .1f}, 20);
    m.st = S(q.gate, M_PLAIN, .55f);
    m.bbox({x0, .02f, 0}, {x0 + w, 2.16f, .17f}, 20);
    if (!fine) return;
    m.st = S(rgb(q.gate) * .72f, M_PLAIN, .6f);
    for (int k = 1; k < 4; k++) m.bbox({x0, k * .54f - .012f, .17f}, {x0 + w, k * .54f + .012f, .18f}, 16);
    const int n = std::max(2, (int)roundf(w / 1.25f));
    for (int i = 1; i < n; i++) m.bbox({x0 + w * i / n - .02f, .02f, .17f}, {x0 + w * i / n + .02f, 2.16f, .176f}, 28);
    if (!panes) return;
    m.st = S(0x20282e, M_PLAIN, .15f);
    for (int i = 0; i < n; i++) m.quad({x0 + w * i / n + .14f, 1.72f, .183f}, {x0 + w * (i + 1) / n - .14f, 1.72f, .183f}, {x0 + w * (i + 1) / n - .14f, 2.04f, .183f}, {x0 + w * i / n + .14f, 2.04f, .183f});
  }
  void townStyled(const TownHouse &h, bool fine) {
    const TownHouse::Plan &P = h.plan;
    const HomeStyle q = homeStyle(h);
    const TownLook &k = *q.k;
    Rng r = q.r;
    r.next();
    const size_t n = h.p.size();
    const vec2 a0 = h.p[(h.main + 1) % n], b0_ = h.p[h.main], u0 = norm(b0_ - a0), o0{-u0.y, u0.x};
    MB W = facade({a0.x, CURB, a0.y}, {u0.x, 0, u0.y}, {o0.x, 0, o0.y});
    const mat4 X = W.X;
    const auto &B = P.box[0];
    const bool face = k.num("face", 0) > 0, rowed = k.num("unit", 0) > 0, old = P.year < 1946, shut = r.chance(k.num("shutter", 0)), panes = r.chance(.45f), round_ = r.chance(k.num("half_round", 0));
    const Finish wall = homeClad(q.wall), up = homeClad(q.up), back = homeClad(q.back), gable = homeClad(q.gable);
    const float dormers = r.f(), gablets = r.f(), stacks = r.f(), bays = r.f(), split = r.f();
    std::string entry = q.entry;
    float doorZ = 0;
    for (size_t e = 0; e < n; e++) {
      const vec2 a = h.p[(e + 1) % n], b = h.p[e];
      const float w = len(b - a);
      if (w < .06f) continue;
      const vec2 d = (b - a) * (1 / w), out{-d.y, d.x}, mid = (a + b) * .5f - a0;
      MB m = facade({a.x, CURB, a.y}, {d.x, 0, d.y}, {out.x, 0, out.y});
      std::vector<vec3> run;  // pieces of the wall: from, to, and how high the roof over them begins
      {
        std::vector<float> at{0, w};
        if (P.box.size() > 1)
          for (auto &q : P.box)
            for (int k = 0; k < 4; k++) {
              const float du = k < 2 ? dot(d, u0) : dot(d, o0), s = ((k == 0 ? q.x0 : k == 1 ? q.x1 : k == 2 ? q.z0 : q.z1) - (k < 2 ? dot(a - a0, u0) : dot(a - a0, o0))) / (fabsf(du) < .5f ? 1e9f : du);
              if (s > .3f && s < w - .3f) at.push_back(s);
            }
        std::sort(at.begin(), at.end());
        for (size_t k = 1; k < at.size(); k++) {
          if (at[k] - at[k - 1] < .02f) continue;
          const float t = h.top((int)e, (at[k] + at[k - 1]) * .5f / w);
          if (!run.empty() && fabsf(run.back().z - t) < .05f)
            run.back().y = at[k];
          else
            run.push_back({at[k - 1], at[k], t});
        }
      }
      float T = 0;
      for (auto &q : run) T = std::max(T, q.z);
      const auto under = [&](float x0, float x1, float y) {  // does the wall go up that far there?
        for (auto &q : run)
          if (x1 > q.x && x0 < q.y && q.z < y) return false;
        return true;
      };
      const auto skin = [&](float y0, float y1) {
        for (auto &q : run) flatWall(m, q.x, q.y, y0, std::min(y1, q.z));
      };
      const float front_ = dot(out, o0), z = dot(mid, o0);
      const int floors = T < 4.2f ? 1 : T < 7.3f ? 2 : 3;
      const bool gate = (int)e == P.gate, door = (int)e == P.door, front = door || gate || (front_ > .75f && z > (B.z0 + B.z1) * .5f - 1);
      const float b0 = floors == 1 && T - 2.62f > k.num("base", .45f) ? std::min(1.35f, T - 2.62f) : k.num("base", .45f), F = (T - b0) / floors;  // a raised bungalow stands on its cellar
      bool street = false;  // the side of a corner house is nobody's blind wall
      if (!front && front_ > -.75f && w > 4)
        for (float t = 3; t < 17 && !street; t += 2) {
          const vec2 p = (a + b) * .5f + out * t;
          const TownClass k_ = gTown.at(p.x, p.y);
          street = k_ == TC_ROAD || k_ == TC_SETT;
          if (k_ == TC_LOT && t > 5) break;
        }
      const bool dressed = front || street || !face;
      const Finish &lo = dressed ? wall : back;
      const Finish hi = dressed ? up : q.back == q.wall ? up : back;
      const float foot = std::min(b0, .55f);
      m.st = b0 > .8f ? lo : S(0x8e8a82, M_STONE, .9f, 0, .5f);
      if (fine || b0 > .8f) flatWall(m, 0, w, 0, foot, .03f);
      if (b0 > .8f) flatWall(m, 0, w, foot, b0);
      if (floors > 1 && (hi.mat != lo.mat || len(hi.col - lo.col) > .001f)) {
        m.st = lo;
        skin(fine || b0 > .8f ? foot : 0, b0 + F);
        m.st = hi;
        skin(b0 + F, T);
        if (fine && front && run.size() < 2) m.st = S(q.trim, M_PLAIN, .7f), m.bbox({0, b0 + F - .1f, 0}, {w, b0 + F + .06f, .05f}, 16);
      } else {
        m.st = lo;
        skin(fine || b0 > .8f ? foot : 0, T);
      }
      const bool brick = lo.mat == M_BRICK, brickUp = hi.mat == M_BRICK;
      const int cell = (h.seed % 97) * 41 + (int)e * 7;
      const int units = rowed && (front || front_ < -.75f) ? homeUnits(h, w) : 0;
      if (units) {  // a row: the same house again and again
        const float U = w / units;
        for (int i = 0; i < units; i++) {
          const float x0 = i * U, dx = homeUnitDoor(w, units, i), s = i & 1 ? -1.f : 1.f;
          Rng c((uint32_t)(h.seed * 31 + i * 7 + e));
          if (front) {
            const bool g = k.num("unit_garage", 0) > 0 && U > 5.4f && T > 4;
            homeLeaf(m, q, dx, b0, fine, homeInk(homePick(k, "paint", c.f(), "33271f")));
            const float D = homeEntry(m, q, entry, dx, U, b0, F, x0 + .1f, x0 + U - .1f, floors > 1, fine);
            if (g)
              homeGate(m, q, s > 0 ? x0 + U - 2.95f : x0 + .35f, 2.6f, fine, panes);
            else
              homeWindow(m, q, x0 + U * (s > 0 ? .66f : .34f), b0 + .85f, 1.9f, 1.35f, .85f, cell + i * 3, fine, brick, false);
            if (fine && !g) bed.push_back({&h, a, b, out, x0 + .1f, x0 + U - .1f, {{dx - 1.1f, dx + 1.1f}}});
            (void)D;
          } else
            homeWindow(m, q, x0 + U * .5f, b0 + .55f, 1.8f, 1.6f, .55f, cell + i * 3, fine, brick, false);
          for (int f = 1; f < floors; f++)
            for (float t : {.27f, .73f})
              if (under(x0 + U * t - .7f, x0 + U * t + .7f, b0 + f * F + 2.05f)) homeWindow(m, q, x0 + U * t, b0 + f * F + .85f, 1.25f, 1.15f, f * 3.3f + .85f, cell + i * 3 + (t > .5f), fine, brickUp, false);
          if (fine && i) m.st = S(q.trim, M_PLAIN, .7f), m.bbox({x0 - .05f, b0, 0}, {x0 + .05f, under(x0 - .1f, x0 + .1f, T - .05f) ? T : h.low(), .06f}, 28);
        }
        continue;
      }
      std::vector<vec2> shut_;  // nothing else fits there on the ground floor
      if (gate) {
        const bool twin = P.gw > 4 && P.year > 1994 && split < .35f;
        if (twin)
          homeGate(m, q, P.gx, P.gw * .5f - .18f, fine, panes), homeGate(m, q, P.gx + P.gw * .5f + .18f, P.gw * .5f - .18f, fine, panes);
        else
          homeGate(m, q, P.gx, P.gw, fine, panes);
        shut_.push_back({P.gx - .3f, P.gx + P.gw + .3f});
      }
      if (door) {
        const float x = clampf(P.dx, .7f, std::max(.7f, w - .7f));
        homeLeaf(m, q, x, b0, fine, q.paint);
        if (fine && k.num("half_round", 0) > 0 && w > 5) {  // light beside the door
          m.st = S(0xffffff, M_WINDOW, .1f);
          for (float s : {-1.f, 1.f}) m.quadUV({x + s * .82f - .13f, b0 + .3f, .05f}, {x + s * .82f + .13f, b0 + .3f, .05f}, {x + s * .82f + .13f, b0 + 2.1f, .05f}, {x + s * .82f - .13f, b0 + 2.1f, .05f}, {cell * 3.1f + 1.4f, .9f, cell * 3.1f + 1.66f, 2.6f});
        }
        float lo_ = .05f, hi_ = w - .05f;
        if (gate) (P.gx > x ? hi_ : lo_) = P.gx > x ? P.gx - .25f : P.gx + P.gw + .25f;
        if (entry == "over" && hi_ - lo_ < 4) entry = "hood";
        doorZ = homeEntry(m, q, entry, x, w, b0, F, lo_, hi_, floors > 1, fine);
        shut_.push_back({x - 1.05f, x + 1.05f});
        const bool wide = (entry == "porch" || entry == "half") && doorZ > 1.9f;
        if (fine) {
          Bed g{&h, a, b, out, .1f, w - .1f, {{x - (wide ? 1.f : 1.55f), x + (wide ? 1.f : 1.55f)}}};
          if (wide && entry == "porch" && !gate) g.a = a + out * doorZ, g.b = b + out * doorZ;
          if (gate) g.gap.push_back({P.gx - .3f, P.gx + P.gw + .3f});
          if (!wide || (entry == "porch" && !gate)) bed.push_back(g);
        }
      } else if (front && fine && w > 2.4f) {
        bed.push_back({&h, a, b, out, .1f, w - .1f, {}});
        if (gate) bed.back().gap.push_back({P.gx - .3f, P.gx + P.gw + .3f});
      }
      if (w < 1.9f) continue;
      const auto open = [&](float x, float half) {
        for (vec2 s : shut_)
          if (x + half > s.x && x - half < s.y) return false;
        return x - half > .3f && x + half < w - .3f;
      };
      const std::string &K = q.win;
      const float sill = K == "tall" ? .7f : K == "sash" ? .8f : .95f, tall = std::min(F - sill - .35f, K == "tall" ? 1.8f : K == "sash" ? 1.45f : 1.3f), ww = K == "tall" ? .88f : K == "sash" ? .95f : K == "slider" ? 1.35f : 1.1f;
      if (tall < .5f) continue;
      for (int f = 0; f < floors; f++) {
        const float y = b0 + f * F + sill, v = f * 3.3f + sill;
        const bool br = f ? brickUp : brick;
        if (front) {
          if (!f) {
            // what is left of the wall beside door and garage gets the window of the front room, or two
            std::vector<vec2> free{{.35f, w - .35f}};
            for (vec2 s : shut_) {
              std::vector<vec2> o;
              for (vec2 g : free) {
                if (s.x > g.x) o.push_back({g.x, std::min(g.y, s.x)});
                if (s.y < g.y) o.push_back({std::max(g.x, s.y), g.y});
              }
              free = o;
            }
            float most = 0;
            for (vec2 g : free) most = std::max(most, g.y - g.x);
            int c = 0;
            for (vec2 g : free) {
              const float L = g.y - g.x;
              if (L < 1.25f) continue;
              const bool best = L >= most - .01f;
              const float big = K == "tall" ? 1.5f : K == "picture" ? 2.5f : K == "sash" ? 2.1f : 2.f;
              const int many = L > 6.2f ? 2 : 1;
              for (int i = 0; i < many; i++, c++) {
                const float wx = std::min(L / many - .35f, best && i == 0 ? big : ww), x = g.x + L * (i + .5f) / many, low = best && i == 0 && K != "tall" ? .15f : 0;
                if (best && i == 0 && bays < k.num("bay", 0) && L > 2.9f && floors > 1 && doorZ < 1.9f && homeRoom(m.X, x - 1, x + 1, 1)) {  // a bay
                  const float hw = 1.15f, dp = .65f;
                  m.st = lo;
                  m.bbox({x - hw, -1, 0}, {x + hw, b0 + F - .2f, dp}, 16 | 12);
                  m.st = q.roof;
                  slope(m, {x - hw - .15f, b0 + F - .22f, dp + .15f}, {x + hw + .15f, b0 + F - .22f, dp + .15f}, {x + hw, b0 + F + .25f, .02f}, {x - hw, b0 + F + .25f, .02f});
                  MB t = m;
                  const vec3 o = xform(m.X, {0, 0, dp});
                  t.X.m[12] = o.x, t.X.m[14] = o.z;
                  homeWindow(t, q, x, y, 1.7f, tall, v, cell + 11, fine, br, false);
                  hold(m, {x - hw, 0, 0}, {x + hw, b0 + F, dp}, SF_BRICK, false);
                } else
                  homeWindow(m, q, x, y - low, wx, tall + low, v - low, cell + c * 2, fine, br, face && br);
              }
            }
          } else {
            const int c = std::max(1, (int)(w / (K == "tall" || K == "sash" ? 2.7f : 3.1f)));
            for (int i = 0; i < c; i++) {
              const float x = (i + .5f) * w / c;
              if (x < .85f || x > w - .85f || !under(x - .8f, x + .8f, y + tall + .1f)) continue;
              homeWindow(m, q, x, y, c == 1 && w > 3.4f ? 1.9f : ww, tall, v, cell + 20 + i * 2, fine, br, face && br);
              if (fine && shut) {
                m.st = S(q.paint, M_CORRUGATE, .7f, 0, 1);
                for (float s : {-1.f, 1.f}) m.bbox({x + s * (ww * .5f + .28f) - .16f, y - .05f, 0}, {x + s * (ww * .5f + .28f) + .16f, y + tall + .05f, .06f}, 28);
              }
            }
          }
        } else {
          const bool rear = front_ < -.75f || street;
          const int c = std::max(1, (int)(w / (rear ? 3.4f : old ? 4.2f : face ? 6.5f : 4.8f)));
          for (int i = 0; i < c; i++) {
            const float x = (i + .5f) * w / c;
            if ((f || open(x, .6f)) && under(x - .7f, x + .7f, y + tall + .1f)) homeWindow(m, q, x, y + (rear || old ? 0 : .3f), rear ? ww + .2f : std::min(ww, .95f), rear || old ? tall : tall - .3f, v, cell + 30 + f * 9 + i, fine, br, false);
          }
        }
      }
      if (b0 > .8f && !gate) {  // light for the cellar
        m.st = S(0x20282e, M_PLAIN, .15f);
        for (float x = 1.4f; x < w - 1.2f; x += 3.6f)
          if (open(x, .6f)) m.quad({x - .5f, .45f, .05f}, {x + .5f, .45f, .05f}, {x + .5f, .95f, .05f}, {x - .5f, .95f, .05f});
      }
    }
    // ---- the roofs
    const float ov = old ? .38f : P.year > 2011 ? .32f : .45f;
    // One lid over the whole outline at the lowest eaves, and on it every part that is higher with walls of its own: closed however badly parts and outline fit.
    const float low = h.low();
    townRoof(h, CURB + low - .08f, tarred(q.roof));
    for (size_t i = 0; i < P.box.size(); i++) {
      TownHouse::Box c = P.box[i];
      if (low < c.eave - .03f) {  // the sides of what rises above a lower part
        MB m = mb();
        m.X = X;
        m.st = homeClad(face ? q.back : q.up);
        const float t = .04f + .01f * i;
        m.bbox({c.x0 + t, low - .3f, c.z0 + t}, {c.x1 - t, c.eave, c.z1 - t}, 12);
      }
      const float deep = c.form == 1 ? c.x1 - c.x0 : c.z1 - c.z0;
      if (i && c.eave < B.eave + .05f) {  // A wing that sticks out on one side only ends inside the main part, closed as any other. One that is higher, or sticks out on two sides, stays whole.
        const float above = B.eave - c.eave, far = .06f;
        const bool l = c.x0 < B.x0 - far, r = c.x1 > B.x1 + far, bk = c.z0 < B.z0 - far, f = c.z1 > B.z1 + far;
        const auto in = [&](bool side) {  // how far: to where its ridge meets the other roof, or just through the wall of a higher part
          const float half = (side ? B.x1 - B.x0 : B.z1 - B.z0) * .5f, s = B.form == 3 || B.form == (side ? 0 : 1) ? 0 : B.rise / std::max(.5f, half);
          return above > .5f ? .15f : std::min(half, s > .05f ? std::max(.4f, (c.rise - above) / s + .3f) : 1.2f);
        };
        if (l + r + bk + f == 1) {
          if (f) c.z0 = std::max(c.z0, B.z1 - in(false));
          if (bk) c.z1 = std::min(c.z1, B.z0 + in(false));
          if (r) c.x0 = std::max(c.x0, B.x1 - in(true));
          if (l) c.x1 = std::min(c.x1, B.x0 + in(true));
        }
      }
      c.rise *= std::min(1.f, (c.form == 1 ? c.x1 - c.x0 : c.z1 - c.z0) / std::max(.1f, deep));
      c.x0 += .03f * i, c.x1 -= .03f * i, c.z0 += .03f * i, c.z1 -= .03f * i, c.eave -= .02f * i;  // no two faces in one plane
      if (c.form == 3) {
        MB m = mb();
        m.X = X;
        m.st = S(0x55534f, M_ROOF, .95f);
        m.quad({c.x0 - .25f, c.eave, c.z1 + .25f}, {c.x1 + .25f, c.eave, c.z1 + .25f}, {c.x1 + .25f, c.eave, c.z0 - .25f}, {c.x0 - .25f, c.eave, c.z0 - .25f});
        m.st = S(q.trim, M_PLAIN, .8f);
        m.bbox({c.x0 - .25f, c.eave - .22f, c.z0 - .25f}, {c.x1 + .25f, c.eave - .01f, c.z1 + .25f}, 8);
        continue;
      }
      const float half = c.form == 1 ? (c.x1 - c.x0) * .5f : c.form == 0 ? (c.z1 - c.z0) * .5f : std::min(c.x1 - c.x0, c.z1 - c.z0) * .5f;
      const float rise = std::max(.35f, std::min(c.rise, half * 1.35f));
      homeRoof(X, c.x0, c.x1, c.z0, c.z1, c.eave, rise, std::min(ov, half * .5f), c.form, q.roof, c.form == 0 && old && q.brick && gablets < .85f ? up : gable, q.trim, fine);
      const float pitch = rise / std::max(.4f, half);
      if (c.form == 0 && rise > 1.9f && !rowed)  // a room under the roof has its light from the ends
        for (int s = 0; s < 2; s++) {
          MB m = on(X, s ? vec3{c.x1, 0, c.z1} : vec3{c.x0, 0, c.z0}, {s ? 1.f : -1.f, 0, 0});
          const float w = c.z1 - c.z0, y = std::max(c.eave + rise * .16f, c.eave < 4.2f ? 3.f : 0), t = std::min(1.35f, (c.eave + rise - y) * .5f), ww = std::min(1.f, w * .14f);
          if (t < .5f) continue;
          if (w > 7.5f && rise > 2.6f)
            for (float f : {.4f, .6f}) homeWindow(m, q, w * f, y, ww, t, 4.2f, h.seed % 71 + 30 + s * 3 + (f > .5f), fine, false, false);
          else
            homeWindow(m, q, w * .5f, y, ww, t, 4.2f, h.seed % 71 + 30 + s, fine, false, false);
        }
      const bool faces = c.z1 > B.z1 - .3f;
      if (c.form == 1 && faces && c.x1 - c.x0 > 3) {  // the gable over the street
        MB m = W;
        const vec3 o = xform(X, {c.x0, 0, c.z1});
        m.X.m[12] = o.x, m.X.m[14] = o.z;
        const float w = c.x1 - c.x0;
        if (fine && old && k.num("rake", 0) > 0 && q.gable != q.up) m.st = S(q.trim, M_PLAIN, .7f), m.bbox({0, c.eave - .14f, 0}, {w, c.eave + .06f, .07f}, 16);
        if (q.gable[0] == 't' && old && fine) {  // half timber
          m.st = homeClad("p.dcd6c4");
          m.quad({.1f, c.eave + .05f, .03f}, {w - .1f, c.eave + .05f, .03f}, {w * .5f, c.eave + rise - .05f, .03f}, {w * .5f, c.eave + rise - .05f, .03f});
          m.st = S(0x3a2c22, M_PLAIN, .8f);
          for (int j = 1; j < 7; j++) {
            const float x = w * j / 7, t = rise * (1 - fabsf(x / w * 2 - 1));
            if (t > .4f) m.bbox({x - .06f, c.eave + .05f, .03f}, {x + .06f, c.eave + t - .15f, .06f}, 28);
          }
          m.bbox({0, c.eave - .02f, .03f}, {w, c.eave + .14f, .07f}, 16);
        }
        if (rise > 1.9f && old) {
          const float y = std::max(c.eave + rise * .14f, (c.eave < 4.2f ? 3.3f : 0)), s = std::min(1.3f, (c.eave + rise - y) * .5f);
          if (s > .5f) homeWindow(m, q, w * .5f, y, std::min(.95f, w * .16f), s, 4.2f, h.seed % 89 + 60, fine, false, false);
        } else if (rise > 1.3f && fine && !rowed && !i) {  // a louvre
          m.st = S(q.trim, M_CORRUGATE, .7f, 0, .4f);
          m.bbox({w * .5f - .22f, c.eave + rise * .42f, 0}, {w * .5f + .22f, c.eave + rise * .42f + .5f, .05f}, 16);
        }
      }
      if (i) continue;
      const bool sloped = c.form == 0 || c.form == 2;
      const float w = c.x1 - c.x0;
      if (rowed && sloped && gablets < k.num("gablet", 0)) {
        const int m = homeUnits(h, w);
        for (int j = 0; j < m; j++) {
          const float g = std::min(w / m * .3f, 1.7f), R = std::min(g * .9f, rise * .8f);
          homeGable(X, c.x0 + (j + .5f) * w / m, g, c.eave, R, c.z1 + .02f, c.z1 - R / pitch - .1f, .2f, q.roof, gable, q.trim, false, fine);
        }
      } else if (sloped && !rowed && gablets < k.num("gablet", 0) && P.box.size() < 3) {  // a small gable in the wall, over the door or beside it
        const float g = std::min(w * .24f, old ? 1.6f : 2.1f), R = std::min(g * (old ? 1.2f : .85f), rise * .85f);
        const vec2 dw = homeDoor(h, nullptr) - a0;
        float x = dot(dw, u0);
        if (P.year > 1920) x = x < (c.x0 + c.x1) * .5f ? c.x1 - g - .5f : c.x0 + g + .5f;
        x = clampf(x, c.x0 + g + .3f, c.x1 - g - .3f);
        if (w > 5) homeGable(X, x, g, c.eave, R, c.z1 + .03f, c.z1 - R / pitch - .1f, .24f, q.roof, gable, q.trim, old, fine);
        if (round_ && fine && w > 5 && R > 1.25f) {
          MB m = W;
          const vec3 o = xform(X, {0, 0, c.z1 + .03f});
          m.X.m[12] = o.x, m.X.m[14] = o.z;
          homeWindow(m, q, x, c.eave + .22f, .7f, R * .42f, 4.2f, h.seed % 83 + 40, fine, false, false);
        }
      }
      if (sloped && dormers < k.num("dormer", 0) && rise > 1.9f && w > 5.5f) {
        const bool two = w > 8.5f && P.year < 1949 && dormers < k.num("dormer", 0) * .5f;
        for (int j = 0; j < (two ? 2 : 1); j++) {
          const float x = two ? lerp(c.x0, c.x1, j ? .72f : .28f) : (c.x0 + c.x1) * .5f, g = two ? .75f : 1.05f, z = c.z1 - .9f, y = c.eave + .9f * pitch, H = std::min(1.25f, rise - .9f * pitch - .3f), R = g * .55f;
          if (H < .7f) continue;
          const float backz = std::max((c.z0 + c.z1) * .5f, c.z1 - (.9f * pitch + H + R) / pitch);
          MB m = mb();
          m.X = X;
          m.st = homeClad(q.gable[0] == 'b' ? "s.dedcd6" : q.gable);
          m.bbox({x - g, y - .2f, backz}, {x + g, y + H, z}, 12 | 16);
          homeGable(X, x, g, y + H, R, z, backz, .18f, q.roof, m.st, q.trim, false, fine);
          MB t = W;
          const vec3 o = xform(X, {0, 0, z});
          t.X.m[12] = o.x, t.X.m[14] = o.z;
          homeWindow(t, q, x, y + .18f, g * 1.35f, H - .3f, 4.2f, h.seed % 79 + 50 + j, fine, false, false);
        }
      }
    }
    if (!fine) return;
    for (auto &c : h.part) {
      Poly p;
      vec2 mid{0, 0};
      for (uint8_t i : c) p.push_back(h.p[i]), mid = mid + h.p[i] * (1.f / c.size());
      const float x = dot(mid - a0, u0), z = dot(mid - a0, o0);
      float t = 0;
      for (auto &b : P.box)
        if (x > b.x0 && x < b.x1 && z > b.z0 && z < b.z1) t = std::max(t, b.eave + b.rise * .5f);
      solidPoly(p, 0, CURB + (t > 0 ? t : h.H - .4f), SF_BRICK);
    }
    if (rowed || stacks >= k.num("chimney", 0)) return;
    MB m = mb();
    m.X = X;
    const std::string st = k.get("stack", "brick");
    const float top = B.eave + B.rise, cx = (B.x0 + B.x1) * .5f, cz = (B.z0 + B.z1) * .5f, s = split < .5f ? -1.f : 1.f;
    const Finish bricks = q.wall[0] == 'b' ? homeClad(q.wall) : homeClad(old ? "b.84483a" : "b.7c4636");
    m.st = bricks;
    if (st == "pipe") {
      m.st = S(0x8a8e90, M_METAL, .5f, 0, .3f);
      m.cyl({cx + s * 1.2f, top - B.rise * .5f, cz - .6f}, {cx + s * 1.2f, top + .35f, cz - .6f}, .075f, .075f, 6);
    } else if (st == "wide")
      m.bbox({cx + s * 1.6f - .75f, B.eave, cz - .35f}, {cx + s * 1.6f + .75f, top + .55f, cz + .35f}, 4);
    else if (st == "front" && B.form != 1) {  // up the wall beside the door, wider at its foot
      const vec2 dw = homeDoor(h, nullptr) - a0;
      const float x = dot(dw, u0) < cx ? B.x1 - 1.1f : B.x0 + 1.1f;
      if (homeRoom(X, x - .5f, x + .5f, B.z1 + .5f)) {
        m.bbox({x - .75f, -1, B.z1 - .1f}, {x + .75f, B.eave * .6f, B.z1 + .5f}, 4 | 16);
        m.bbox({x - .42f, B.eave * .6f, B.z1 - .1f}, {x + .42f, top + .8f, B.z1 + .42f}, 4);
      }
    } else if (st == "brick" && s < 0 ? B.x0 > -2 : st == "brick") {  // up a side wall, between the windows
      const float x = s < 0 ? B.x0 : B.x1, z = lerp(B.z0, B.z1, B.form == 0 ? .5f : .4f);
      m.bbox({std::min(x, x + s * .38f), -.8f, z - .45f}, {std::max(x, x + s * .38f), B.eave + (B.form == 0 ? B.rise : B.rise * .5f) + (old ? 1.2f : .8f), z + .45f}, 4);
    } else
      m.bbox({cx + s * (B.x1 - B.x0) * .3f - .33f, B.eave, cz - .33f}, {cx + s * (B.x1 - B.x0) * .3f + .33f, top + (old ? 1.15f : .75f), cz + .33f}, 4);
  }
