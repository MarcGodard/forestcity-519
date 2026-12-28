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
      case 'w': return S(c, M_BRICK, .8f, 0, .75f);  // painted over
      case 't': return S(c, M_BRICK, .85f, 0, 1);  // 1: long flat stones
      case 'k': return S(c, M_ROOF, .9f, 0, .5f);
      case 'p': return S(c, M_STONE, .9f, 0, .055f);  // render, see the shader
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
    // the rest is for kit_house_parts.inc
    bool old = false, dark = false;
    int year = 0, leaf = 0, sill = 0;  // sill: 0 stone, 1 bricks, 2 cast
    float panes = 0;                   // how the glass is divided
    unsigned sash = 0, awning = 0, spout = 0;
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
    q.brick = q.wall[0] == 'b' || q.wall[0] == 't';  // under its paint too
    q.year = h.plan.year, q.old = q.year < 1946;
    Rng own(h.seed * 97 + 41), coat(h.seed * 131 + 3);
    if (coat.chance(q.old ? .07f : .03f)) {
      static const char *paints[] = {"w.e2ded2", "w.d6d2c8", "w.a8a8a4", "w.6a6e72"};
      const char *c = paints[coat.i(4)];
      for (std::string *w : {&q.wall, &q.up, &q.gable, &q.back})
        if ((*w)[0] == 'b') *w = c;
    }
    q.panes = own.f();
    const float s = own.f(), l = own.f(), w = own.f();
    q.sill = q.old ? s < .75f ? 0 : 1 : q.year < 1995 ? s < .7f ? 1 : 2 : 2;
    q.leaf = q.year > 1995 ? l < .5f ? 1 : l < .8f ? 0 : 2 : q.old ? l < .5f ? 1 : l < .72f ? 0 : 3 : l < .35f ? 0 : l < .65f ? 2 : 3;
    q.sash = q.old && w < .10f ? 0x4a3a30 : q.old && w < .18f ? 0x2e4238 : w > .9f && q.year > 2005 ? 0x1f2022 : q.trim == 0x4a3a30 || q.trim == 0x26282a ? q.trim : 0xe9e8e2;
    q.dark = dot(homeClad(q.wall).col, vec3{.3f, .55f, .15f}) < .3f;
    static const unsigned shade[] = {0xd8d6cc, 0x3c5a48, 0x6a3430, 0x4a5a6c, 0xb8a880};
    if (q.year >= 1940 && q.year < 1972 && own.chance(.2f)) q.awning = shade[own.i(5)];
    q.spout = own.chance(.6f) ? q.trim : q.dark ? 0x4a3a30 : 0xd8d6cc;
    return q;
  }
  static int homeUnits(const TownHouse &h, float w) {  // doors in a wall of a row
    const float U = gTown.homely[h.plan.style - 1].num("unit", 0);
    return U > 0 && w > 4.4f ? std::max(1, (int)roundf(w / U)) : 0;
  }
  // A row can face a lawn even with a parking lane behind it.
  static bool homeUnitDrive(vec2 gate, vec2 out) {
    bool drive = false;
    for (float t : {.6f, 1.3f, 2.3f, 3.3f}) {
      const vec2 p = gate + out * t;
      const TownClass ground = gTown.at(p.x, p.y);
      if (ground == TC_LOT || ground == TC_ROAD || ground == TC_SETT) drive = true;
      else if (ground != TC_APRON && ground != TC_WALK && ground != TC_PAVED) return false;
    }
    return drive;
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
    if (fine && homeCut) homeSash(m, q, x, y, ww, wh, v, cell, brick, grand);
    m.lod = fine && homeCut ? 2 : 0;
    if (fine) {
      m.st = S(q.trim, M_PLAIN, .6f);
      const float t = brick ? .05f : q.old ? .11f : .07f;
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
    homeGlass(m, a, b, y, y + wh, .045f, cell, v);
    m.lod = 0;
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
  void homeRoof(const mat4 &X, float x0, float x1, float z0, float z1, float y, float rise, float ov, int form, Finish roof, Finish end, unsigned trim, bool fine, const std::vector<TownHouse::Box> *all = nullptr, size_t self = 0, float clip = 0) {  // clip: that share of the gables leans back as a small hip  // always closed on every side: roofs run into each other, what is hidden costs little
    MB m = mb();
    m.X = X;
    const bool across = form == 1 || (form == 2 && z1 - z0 > x1 - x0);
    // p: along the ridge, q: across it
    const float p0 = across ? z0 : x0, p1 = across ? z1 : x1, q0 = across ? x0 : z0, q1 = across ? x1 : z1, b = (q1 - q0) * .5f, c = (q0 + q1) * .5f;
    const float e = y - ov * rise / std::max(.5f, b), P0 = p0 - (form == 2 ? ov : ov * .7f), P1 = p1 + (form == 2 ? ov : ov * .7f), Q0 = q0 - ov, Q1 = q1 + ov;
    const float in = form == 2 ? std::min(b * .92f, (p1 - p0) * .5f) : p0 - P0, R0 = form == 2 ? p0 + in : P0, R1 = form == 2 ? p1 - in : P1;
    const auto v = [&](float p, float h, float q) { return across ? vec3{q, h, p} : vec3{p, h, q}; };
    const auto face = [&](vec3 a, vec3 b, vec3 c, vec3 d) { across ? slope(m, b, a, d, c) : slope(m, a, b, c, d); };
    const auto hidden = [&](vec3 k) {  // under the roof of another part: a board there would lie on that roof as a white line
      for (size_t i = 0; all && i < all->size(); i++) {
        const auto &o = (*all)[i];
        const float dx = std::min(k.x - o.x0, o.x1 - k.x) + (o.form == 0 ? .35f : 0), dz = std::min(k.z - o.z0, o.z1 - k.z) + (o.form == 1 ? .35f : 0), hx = (o.x1 - o.x0) * .5f, hz = (o.z1 - o.z0) * .5f, half = std::max(.5f, o.form == 1 ? hx : o.form == 0 ? hz : std::min(hx, hz));
        if (i == self || dx < .1f || dz < .1f) continue;
        const float up = o.form == 3 ? 0 : std::max(.35f, std::min(o.rise, half * 1.35f)) * std::min(1.f, (o.form == 1 ? dx : o.form == 0 ? dz : std::min(dx, dz)) / half);
        if (o.eave + up > k.y + (i < self ? -.12f : .03f)) return true;  // of two alike the first keeps its boards
      }
      return false;
    };
    const auto bare = [&](vec3 a, vec3 b, auto &&draw) {  // what of the edge from a to b lies open
      const int n = all && all->size() > 1 ? std::max(1, (int)ceilf(len(b - a) / .3f)) : 1;
      for (int i = 0, k; i < n; i = k + 1) {
        for (k = i; k < n && !hidden(lerp(a, b, (k + .5f) / n)); k++) {
        }
        if (k > i) draw(lerp(a, b, (float)i / n), lerp(a, b, (float)k / n));
      }
    };
    m.st = roof;
    const float hk = y + rise - (y + rise - e) * clip, qk = (Q1 - c) * clip, S0 = P0 + qk * .9f, S1 = P1 - qk * .9f;
    if (clip > 0) {
      face(v(P0, e, Q1), v(P1, e, Q1), v(P1, hk, c + qk), v(P0, hk, c + qk)), face(v(P1, e, Q0), v(P0, e, Q0), v(P0, hk, c - qk), v(P1, hk, c - qk));
      face(v(P0, hk, c + qk), v(P1, hk, c + qk), v(S1, y + rise, c), v(S0, y + rise, c)), face(v(P1, hk, c - qk), v(P0, hk, c - qk), v(S0, y + rise, c), v(S1, y + rise, c));
      face(v(P1, hk, c + qk), v(P1, hk, c - qk), v(S1, y + rise, c), v(S1, y + rise, c)), face(v(P0, hk, c - qk), v(P0, hk, c + qk), v(S0, y + rise, c), v(S0, y + rise, c));
    } else {
      face(v(P0, e, Q1), v(P1, e, Q1), v(R1, y + rise, c), v(R0, y + rise, c));
      face(v(P1, e, Q0), v(P0, e, Q0), v(R0, y + rise, c), v(R1, y + rise, c));
    }
    if (form == 2) {
      face(v(P1, e, Q1), v(P1, e, Q0), v(R1, y + rise, c), v(R1, y + rise, c));
      face(v(P0, e, Q0), v(P0, e, Q1), v(R0, y + rise, c), v(R0, y + rise, c));
    } else {
      const auto wall = [&](vec3 a, vec3 b, vec3 c) { across ? m.quad(b, a, c, c) : m.quad(a, b, c, c); };
      m.st = end;
      wall(v(p1 - .012f, y - .1f, q1), v(p1 - .012f, y - .1f, q0), v(p1 - .012f, y + .3f, c)), wall(v(p0 + .012f, y - .1f, q0), v(p0 + .012f, y - .1f, q1), v(p0 + .012f, y + .3f, c));
      if (clip > 0) {
        const auto cut = [&](vec3 a, vec3 b, vec3 g, vec3 d) { across ? m.quad(b, a, d, g) : m.quad(a, b, g, d); };
        const float w = b * clip, h = y + rise * (1 - clip);
        cut(v(p1, y, q1), v(p1, y, q0), v(p1, h, c - w), v(p1, h, c + w)), cut(v(p0, y, q0), v(p0, y, q1), v(p0, h, c + w), v(p0, h, c - w));
      } else {
        wall(v(p1, y, q1), v(p1, y, q0), v(p1, y + rise, c));
        wall(v(p0, y, q0), v(p0, y, q1), v(p0, y + rise, c));
      }
      m.st = S(trim, M_PLAIN, .7f);
      for (float s : {1.f, -1.f})  // boards along both edges
        for (float g : {1.f, -1.f}) {
          const float p = s > 0 ? P1 + .012f : P0 - .012f;
          const vec3 d{0, .16f, 0};
          bare(v(p, e - .02f, c + g * (Q1 - c)), v(p, hk - .02f, c + g * qk), [&](vec3 a, vec3 t) { (s * g > 0) != across ? m.quad(a - d, t - d, t, a) : m.quad(t - d, a - d, a, t); });
        }
    }
    m.st = S(trim, M_PLAIN, .8f);  // gutter boards, and what is under the eaves
    for (int s = 0; s < 2 && fine; s++) {
      const float q = s ? Q0 : Q1;
      const vec3 u{0, .16f, 0};
      const auto gutter = [&](vec3 p, vec3 r) {
        const vec3 lo{std::min(p.x, r.x), std::min(p.y, r.y), std::min(p.z, r.z)}, hi{std::max(p.x, r.x), std::max(p.y, r.y), std::max(p.z, r.z)};
        m.lod = 1;
        m.bbox(lo, {hi.x, hi.y - .018f, hi.z}, 8);
        const Finish keep = m.st;
        m.st = S(0x2a2826, M_PLAIN, .9f);
        m.quad({lo.x, hi.y - .05f, hi.z}, {hi.x, hi.y - .05f, hi.z}, {hi.x, hi.y - .05f, lo.z}, {lo.x, hi.y - .05f, lo.z});
        m.st = keep, m.lod = 0;
      };
      const vec3 rim{0, .03f, 0}, lip = v(0, .162f, s ? -.115f : .115f), end_ = v(s ? -.115f : .115f, .162f, 0);
      bare(v(P0, e - .15f, q), v(P1, e - .15f, q), [&](vec3 a, vec3 b) {
        (s == 0) != across ? m.quad(a, b, b + u, a + u) : m.quad(b, a, a + u, b + u);
        gutter(a + rim, b + lip);
      });
      if (form != 2) continue;
      bare(v(s ? P0 : P1, e - .15f, Q1), v(s ? P0 : P1, e - .15f, Q0), [&](vec3 f, vec3 g) {
        (s == 0) != across ? m.quad(f, g, g + u, f + u) : m.quad(g, f, f + u, g + u);
        gutter(f + rim, g + end_);
      });
    }
    m.st.col = m.st.col * .82f;
    const float d = fine ? e - .15f : e;  // no gutter boards far away: it closes at the edge of the roof
    const float A = form == 2 ? P0 : p0, B = form == 2 ? P1 : p1;
    if (form != 2)  // under the edges that stand out over the gables it goes up with the roof
      for (int s = 0; s < 4; s++) {
        const float o = s & 1 ? P1 : P0, i = s & 1 ? p1 : p0, q = s & 2 ? Q1 : Q0, g = s & 2 ? qk : -qk;
        const vec3 a = v(o, e - .02f, q), b = v(i, e - .02f, q), t = v(i, hk - .02f, c + g), r = v(o, hk - .02f, c + g);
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
  // A walk can pass under a landing and out the other side.
  bool stepRoom(const mat4 &X, float a, float b, float d) const {
    const int n = std::max(1, (int)ceilf((b - a) * 2));
    for (int i = 0; i <= n; i++)
      for (float z = d + .1f; z > 0; z -= .4f) {
        const vec3 p = xform(X, {lerp(a, b, (float)i / n), 0, z});
        const TownClass k = gTown.at(p.x, p.z);
        if (k == TC_WALK || k == TC_PATH || k == TC_APRON || k == TC_ROAD || k == TC_SETT) return false;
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
    if (homeHead < 2.95f && kind == "hood") kind = "steps";  // the eaves are just above the door: no room for a roof of its own
    const bool deep = kind == "porch" || kind == "half" || kind == "posts" || kind == "arch" || kind == "over";
    if (!deep) a = x - .85f, b = x + .85f;
    if (!stepRoom(m.X, a, b, d)) return 0;
    const float top = std::min(b0 + 2.55f, b0 + F - .12f), y = b0 - .03f;
    const bool turned = q.old && q.year < 1912 && r.chance(.55f), tapered = q.old && q.year >= 1905 && r.chance(.6f);
    // On the side of a hill the ground can fall more than a storey below the landing.
    const auto ground = [&](float u, float v) {
      const vec3 p = xform(m.X, {u, 0, v});
      return gTown.lift(p.x, p.z) - homeNow->base;
    };
    if (fine || deep) {
      const float bottom = std::min({-1.2f, ground(a, d) - .4f, ground(x, d) - .4f, ground(b, d) - .4f});
      m.st = kind == "porch" || kind == "half" ? S(0x7c766c, M_PLY, .8f) : stone;
      m.bbox({a, kind == "porch" || kind == "half" ? y - .14f : bottom, 0}, {b, y, d}, 16 | 4);
      if (kind == "porch" || kind == "half") m.st = base, m.bbox({a + .08f, bottom, 0}, {b - .08f, y - .14f, d - .12f}, 16 | 12);
      hold(m, {a, bottom, 0}, {b, y, d}, SF_CONCRETE, false);
    }
    int n = 0;
    if (fine) {
      const float below = std::min(0.f, ground(x, d + 1));
      const int want = std::max(1, (int)ceilf((y - below) / .2f) - 1);
      n = std::min(6, want);
      while (below < -.3f && n < std::min(12, want) && homeRoom(m.X, x - .75f, x + .75f, d + (n + 1) * .29f)) n++;
      while (n && !stepRoom(m.X, x - .75f, x + .75f, d + n * .29f)) n--;
      const float end = d + n * .29f, g0 = std::min(0.f, ground(x, end));
      const float bottom = std::min({-1.4f, ground(x, d) - .4f, ground(x - .7f, end) - .4f, ground(x + .7f, end) - .4f, g0 - .4f});
      m.st = stone;
      for (int i = 1; i <= n; i++) {
        const vec3 low{x - .7f, bottom, d + (i - 1) * .29f}, high{x + .7f, y - (y - g0) * i / (n + 1), d + i * .29f};
        m.bbox(low, high, 16 | 4), hold(m, low, high, SF_CONCRETE, false);
      }
      const vec3 foot = xform(m.X, {x, 0, d + n * .29f}), dir = xform(m.X, {x, 0, d + n * .29f + 1}) - foot;
      homeWay.push_back({homeNow, {foot.x, foot.z}, {dir.x, dir.z}});
      homeWelcome(m, q, *homeNow, x, b0, a, b, d, deep, top);
    }
    if (deep) {
      const bool piers = q.k->num("pier", 0) > 0 && r.chance(q.k->num("pier", 0)), stoneFoot = kind == "posts" && q.wall[0] == 't';
      const int k = std::max(1, (int)roundf((b - a) / (kind == "porch" ? 2.5f : 3.2f)));
      const float t = kind == "arch" ? .19f : kind == "posts" || piers ? .11f : .075f;
      for (int i = 0; i <= k; i++) {
        const float p = lerp(a + .24f, b - .24f, (float)i / k);
        if (piers || stoneFoot) m.st = base, m.bbox({p - .22f, y, d - .46f}, {p + .22f, y + .95f, d - .02f}, 4);
        m.st = trim;
        const float y0 = y + (piers || stoneFoot ? .95f : 0), zc = d - .24f;
        if (fine) m.lod = 2;
        m.bbox({p - t, y0, zc - t}, {p + t, top, zc + t}, 12 | 16);
        if (fine) {
          m.lod = 1;
          if (piers || stoneFoot) {
            m.st = stone;
            m.bbox({p - .27f, y0 - .015f, zc - .27f}, {p + .27f, y0 + .055f, zc + .27f}, 4);
            m.st = trim;
          }
          if (turned && !piers) {  // turned on a lathe, with a bracket to either side under the beam
            for (vec4 g : {vec4{0, .075f, .7f, .075f}, vec4{.7f, .05f, .78f, .085f}, vec4{.78f, .085f, .86f, .05f}, vec4{.86f, .072f, 1.75f, .045f}, vec4{1.75f, .08f, 1.83f, .08f}, vec4{1.83f, .07f, top - y0, .07f}}) m.cyl({p, y0 + g.x, zc}, {p, y0 + g.z, zc}, g.y, g.w, 8, false);
            for (float s : {-1.f, 1.f})
              if (i + s >= 0 && i + s <= k)
                for (float z : {1.f, -1.f}) z > 0 == s > 0 ? m.quad({p, top - .42f, zc + .015f * z}, {p + s * .1f, top - .36f, zc + .015f * z}, {p + s * .4f, top, zc + .015f * z}, {p, top, zc + .015f * z}) : m.quad({p + s * .1f, top - .36f, zc + .015f * z}, {p, top - .42f, zc + .015f * z}, {p, top, zc + .015f * z}, {p + s * .4f, top, zc + .015f * z});
          } else if (tapered && (piers || kind == "porch" || kind == "half")) {  // a square column that narrows, on its pier
            const float A = piers ? .15f : .12f, B = A * .68f;
            for (int s = 0; s < 4; s++) {
              const vec2 e{s == 0 ? 0.f : s == 1 ? 1.f : s == 2 ? 0.f : -1.f, s == 0 ? 1.f : s == 1 ? 0.f : s == 2 ? -1.f : 0.f}, u{e.y, -e.x};
              const auto P = [&](float R, float o, float Y) { return vec3{p + e.x * R + u.x * o * R, Y, zc + e.y * R + u.y * o * R}; };
              m.quad(P(A, -1, y0), P(A, 1, y0), P(B, 1, top), P(B, -1, top));
            }
            m.bbox({p - A - .02f, y0, zc - A - .02f}, {p + A + .02f, y0 + .07f, zc + A + .02f}, 4), m.bbox({p - B - .03f, top - .07f, zc - B - .03f}, {p + B + .03f, top, zc + B + .03f}, 8);
          } else {
            m.bbox({p - t, y0, zc - t}, {p + t, top, zc + t}, 12);
            m.bbox({p - t - .025f, y0, zc - t - .025f}, {p + t + .025f, y0 + .1f, zc + t + .025f}, 4), m.bbox({p - t - .025f, top - .08f, zc - t - .025f}, {p + t + .025f, top, zc + t + .025f}, 8);
          }
          m.lod = 0;
        }
        if (fine && !(kind == "posts" || kind == "arch" || kind == "over") && i < k) {  // a rail, open where one comes up
          const float e = lerp(a + .24f, b - .24f, (i + 1.f) / k);
          if (x > p && x < e) continue;
          for (float h : {.12f, .82f}) m.bbox({p, y + h, d - .28f}, {e, y + h + .055f, d - .20f}, 3);
          m.lod = 1;
          const int bars = std::max(2, (int)((e - p - .1f) / .125f));
          for (int j = 1; j < bars; j++) {
            const float z = lerp(p, e, (float)j / bars);
            m.bbox({z - .018f, y + .17f, d - .258f}, {z + .018f, y + .82f, d - .222f}, 12);
          }
          m.lod = 2;
          for (float z = p + .36f; z < e - .15f; z += .36f) m.quad({z - .035f, y + .23f, d - .23f}, {z + .035f, y + .23f, d - .23f}, {z + .035f, y + .82f, d - .23f}, {z - .035f, y + .82f, d - .23f});
          m.lod = 0;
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
    if (fine && n && (kind == "rail" || (n > 2 && !deep))) {  // iron rails up the steps
      m.st = S(0x24262a, M_METAL, .5f, 0, .3f);
      for (float s : {-1.f, 1.f}) {
        const float z = d + n * .29f, foot = ground(x + s * .74f, z);
        m.cyl({x + s * .74f, y + .85f, .1f}, {x + s * .74f, y + .85f, d}, .02f, .02f, 4, false), m.cyl({x + s * .74f, y + .85f, d}, {x + s * .74f, foot + .9f, z}, .02f, .02f, 4, false);
        m.cyl({x + s * .74f, y, d}, {x + s * .74f, y + .85f, d}, .02f, .02f, 4, false), m.cyl({x + s * .74f, foot, z}, {x + s * .74f, foot + .9f, z}, .02f, .02f, 4, false);
      }
    }
    return d;
  }
  void homeLeaf(MB &m, const HomeStyle &q, float x, float b0, bool fine, unsigned paint) {
    if (fine && homeCut) {
      homeEntryDoor(m, q, x, b0, paint);
      m.lod = 2;
      homeLeaf(m, q, x, b0, false, paint);
      m.lod = 0;
      return;
    }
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
  // How far below the floor of the house the drive meets this door. A garage has its own slab, as low as the drive.
  float gateFoot(const MB &m, const TownHouse &h, float x0, float w) const {
    float low = 0;
    for (float k : {.1f, .5f, .9f}) low = std::min(low, homeLand(m, h, x0 + w * k, .12f));
    return low;
  }
  // The lawn comes down to a drive in a green slope, at its upper end too, and some drives stop short of the wall. Concrete over that and down to the drive.
  void homeApron(MB m, const TownHouse &h, float x0, float w) {
    const auto at = [&](float x, float z) { const vec3 p = xform(m.X, {x, 0, z}); return vec2{p.x, p.z}; };
    float z = .1f;
    for (; z < 1.6f; z += .1f)
      if (const vec2 p = at(x0 + w * .5f, z); gTown.at(p.x, p.y) == TC_LOT) break;
    if (z >= 1.6f) return;
    const float x1 = x0 + w, e = z + .06f, f = e + .55f;
    const auto lawn = [&](float x, float z) { return CURB + homeLand(m, h, x, z) + .025f; };
    const auto drive = [&](float x, float z) { return gTown.lotRise(at(x0 + w * .5f, f)) + homeLand(m, h, x, z) + .012f; };
    m.st = S(0x9a968c, M_SIDEWALK, .88f);
    m.quad({x0, lawn(x0, e), e}, {x1, lawn(x1, e), e}, {x1, lawn(x1, .1f), .01f}, {x0, lawn(x0, .1f), .01f});
    m.quad({x0, drive(x0, f), f}, {x1, drive(x1, f), f}, {x1, lawn(x1, e), e}, {x0, lawn(x0, e), e});
  }
  void homeGate(MB m, const HomeStyle &q, float x0, float w, bool fine, bool panes, float foot = 0) {
    if (foot < 0) {
      const vec3 a = xform(m.X, {x0, 0, 0}), b = xform(m.X, {x0 + w, 0, 0});
      dropped.push_back({a.x, a.z, b.x, b.z});  // no foundation wall before it
      homeSunk = foot;
      m.X = m.X * mTrans({0, foot, 0});
    }
    if (fine && homeCut) {
      homeGateDoor(m, q, x0, w, panes);
      homeSunk = 0, m.lod = 2;
      homeGate(m, q, x0, w, false, panes);
      return;
    }
    homeSunk = 0;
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
  // Where the garage door of the i-th unit of a row begins, -1 for none. The downhill end of a row can be a storey above the yard.
  float homeUnitGate(const MB &m, const TownHouse &h, const TownLook &k, vec2 a, vec2 d, vec2 out, float U, float T, int i) const {
    const float x = i * U + (i & 1 ? .35f : U - 2.95f);
    const bool g = k.num("unit_garage", 0) > 0 && U > 5.4f && T > 4 && fabsf(homeLand(m, h, x + 1.3f, .3f)) < .45f && homeUnitDrive(a + d * (x + 1.3f), out);
    return g ? x : -1;
  }
  void townStyled(const TownHouse &h, bool fine) {
    const TownHouse::Plan &P = h.plan;
    const HomeStyle q = homeStyle(h);
    const TownLook &k = *q.k;
    Rng r = q.r, own((uint32_t)h.seed * 83 + 7);
    r.next();
    homeNow = &h, homeSkin.clear(), homeHole.clear();
    const HomeFest fest = homeFest(h);
    const float side = own.f(), cooler = own.f(), bins = own.f(), ivy = own.f(), frieze = own.f();
    bool backed = false, metered = false, cooled = false, binned = false, sided = false;
    const size_t n = h.p.size();
    const vec2 a0 = h.p[(h.main + 1) % n], b0_ = h.p[h.main], u0 = norm(b0_ - a0), o0{-u0.y, u0.x};
    MB W = facade({a0.x, CURB, a0.y}, {u0.x, 0, u0.y}, {o0.x, 0, o0.y});
    const mat4 X = W.X;
    const auto &B = P.box[0];
    const bool face = k.num("face", 0) > 0, rowed = k.num("unit", 0) > 0, old = P.year < 1946, shut = r.chance(k.num("shutter", 0)), panes = r.chance(.45f), round_ = r.chance(k.num("half_round", 0));
    const Finish wall = homeClad(q.wall), up = homeClad(q.up), back = homeClad(q.back), gable = homeClad(q.gable);
    const float dormers = r.f(), gablets = r.f(), stacks = r.f(), bays = r.f(), split = r.f();
    std::string entry = q.entry;
    const float half0 = std::max(.5f, (B.form == 1 ? B.x1 - B.x0 : B.form == 0 ? B.z1 - B.z0 : std::min(B.x1 - B.x0, B.z1 - B.z0)) * .5f), ov_ = std::min(old ? .38f : P.year > 2011 ? .32f : .45f, half0 * .5f);
    const float drop = B.form == 3 ? .1f : ov_ * std::max(.35f, std::min(B.rise, half0 * 1.35f)) / half0;  // so much lower than the wall ends the gutter hangs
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
        for (auto &q : run)
          if (fine) homeSkin.push_back({m.st, q.x, q.y, y0, std::min(y1, q.z - .06f)});  // or its edge comes through the roof of a wing; the gables reach down for it
          else flatWall(m, q.x, q.y, y0, std::min(y1, q.z - .06f));
      };
      homeCut = fine;
      const auto done = [&] {
        homeSkins(m, old ? .15f + .4f * ivy : .1f * ivy);
        homeCut = false;
      };
      const float front_ = dot(out, o0), z = dot(mid, o0);
      const int floors = T < 4.2f ? 1 : T < 7.3f ? 2 : 3;
      // A mapped drive may only lead to a parking space. A garage door needs level access.
      const bool gate = (int)e == P.gate && fabsf(homeLand(m, h, P.gx + P.gw * .5f, .3f)) < .5f;
      const bool door = (int)e == P.door, front = door || gate || (front_ > .75f && z > (B.z0 + B.z1) * .5f - 1);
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
      if (fine || b0 > .8f) {
        float from = 0;
        const auto part = [&](float x0, float x1) {
          flatWall(m, x0, x1, 0, foot, .03f);
          if (b0 > .8f) flatWall(m, x0, x1, foot, b0);
        };
        const auto past = [&](float g0, float g1) {  // a garage door goes down through it
          if (g0 > from) part(from, g0);
          from = std::max(from, g1);
        };
        if (gate) past(P.gx - .1f, P.gx + P.gw + .1f);
        const int row = rowed && front ? homeUnits(h, w) : 0;
        for (int i = 0; i < row; i++)
          if (const float g0 = homeUnitGate(m, h, k, a, d, out, w / row, T, i); g0 >= 0) past(g0 - .1f, g0 + 2.7f);
        if (from < w) part(from, w);
      }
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
      homeHead = T - drop - b0;
      if (units) {  // a row: the same house again and again
        const float U = w / units;
        for (int i = 0; i < units; i++) {
          const float x0 = i * U, dx = homeUnitDoor(w, units, i), s = i & 1 ? -1.f : 1.f;
          Rng c((uint32_t)(h.seed * 31 + i * 7 + e));
          if (front) {
            const float gateX = homeUnitGate(m, h, k, a, d, out, U, T, i);
            const bool g = gateX >= 0;
            homeLeaf(m, q, dx, b0, fine, homeInk(homePick(k, "paint", c.f(), "33271f")));
            const float D = homeEntry(m, q, entry, dx, U, b0, F, x0 + .1f, x0 + U - .1f, floors > 1, fine);
            if (g)
              homeApron(m, h, gateX, 2.6f), homeGate(m, q, gateX, 2.6f, fine, panes, gateFoot(m, h, gateX, 2.6f));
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
        done();
        continue;
      }
      std::vector<vec2> shut_;  // nothing else fits there on the ground floor
      if (gate) {
        const bool twin = P.gw > 4 && P.year > 1994 && split < .35f;
        const float sunk = gateFoot(m, h, P.gx, P.gw);
        homeApron(m, h, P.gx, P.gw);
        if (twin)
          homeGate(m, q, P.gx, P.gw * .5f - .18f, fine, panes, sunk), homeGate(m, q, P.gx + P.gw * .5f + .18f, P.gw * .5f - .18f, fine, panes, sunk);
        else
          homeGate(m, q, P.gx, P.gw, fine, panes, sunk);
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
        for (auto &s : run)
          if (x > s.x - .01f && x < s.y + .01f) homeHead = s.z - drop - b0;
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
      const bool eaves = B.form == 2 || (B.form == 0 && fabsf(front_) > .7f) || (B.form == 1 && fabsf(front_) < .3f);
      const auto spouts = [&] {  // where the eaves are, not under a gable
        if (!fine || w < 2.6f || !eaves) return;
        const bool left = ((h.seed >> 3) + e) & 1;
        for (int s = 0; s < (w > 11 ? 2 : 1); s++) {
          const bool l = left != (s == 1);
          const float x = l ? .16f : w - .16f;
          if (gate && x > P.gx - .2f && x < P.gx + P.gw + .2f) continue;
          homeSpout(m, q.spout, x, (l ? run.front().z : run.back().z) - drop, ov_, l ? 1.f : -1.f);
        }
      };
      if (w < 1.9f) {
        done();
        continue;
      }
      const auto open = [&](float x, float half) {
        for (vec2 s : shut_)
          if (x + half > s.x && x - half < s.y) return false;
        return x - half > .3f && x + half < w - .3f;
      };
      const std::string &K = q.win;
      const float sill_ = K == "tall" ? .7f : K == "sash" ? .8f : .95f, tall_ = std::min(F - sill_ - .35f, K == "tall" ? 1.8f : K == "sash" ? 1.45f : 1.3f), ww = K == "tall" ? .88f : K == "sash" ? .95f : K == "slider" ? 1.35f : 1.1f;
      if (tall_ < .5f) {
        spouts(), done();
        continue;
      }
      if (fine && !front) {
        const bool flank = fabsf(front_) < .75f, towards = dot(d, o0) > 0;  // towards: the street end is at its right
        const auto fromStreet = [&](float s) { return towards ? w - s : s; };
        if (flank && !sided && w > 5.5f && side < (old ? .6f : .4f)) {  // the side door, on a step or three
          const float x = fromStreet(w * (.38f + .3f * side));
          // Only put in a side entrance where a short flight can reach the yard.
          const float land = homeLand(m, h, x, 1);
          if (land < b0 - .08f && land > -.65f && homeLand(m, h, x, 0) < b0 &&
              (homeLawn(m, x - .8f, x + .8f, .2f, 1.3f) || homeRoom(m.X, x - .7f, x + .7f, 1))) {
            const int k = std::max(1, (int)ceilf((b0 - land) / .2f) - 1);
            const float run = (k - 1) * .27f;
            for (float turn : {0.f, 1.f, -1.f}) {  // Straight out, or down the wall to keep the walk clear.
              const float left = x - .62f - (turn < 0 ? run : 0), right = x + .62f + (turn > 0 ? run : 0);
              if (left < 0 || right > w || !stepRoom(m.X, left, right, turn ? .75f : .75f + run)) continue;
              const float foot = homeLand(m, h, x + turn * (.62f + run), turn ? .4f : .75f + run);
              if (foot >= b0 || foot < land - .35f) continue;
              sided = true;
              HomeStyle g = q;
              g.leaf = q.leaf == 3 ? 3 : 1, g.win = "sash";
              homeLeaf(m, g, x, b0, true, own.chance(.5f) ? 0xe4e2da : q.paint);
              shut_.push_back({std::min(left, x - .8f), std::max(right, x + .8f)});
              m.st = S(0x928e85, M_STONE, .9f, 0, 1);
              for (int i = 0; i < k; i++) {
                const float u = i ? x + turn * (.62f + (i - .5f) * .27f) : x, half = turn && i ? .135f : .62f;
                const vec3 low{u - half, std::min(-.8f, foot - .5f), turn || !i ? 0 : .75f + (i - 1) * .27f};
                const vec3 high{u + half, lerp(b0 - .04f, foot, (float)i / k), turn ? .75f : .75f + i * .27f};
                m.bbox(low, high, 16 | 4);
                hold(m, low, high, SF_CONCRETE, false);
              }
              break;
            }
            if (sided && own.chance(.5f) && T - drop > b0 + 2.95f) {
              m.st = q.roof;
              slope(m, {x - .8f, b0 + 2.42f, .7f}, {x + .8f, b0 + 2.42f, .7f}, {x + .8f, b0 + 2.72f, .02f}, {x - .8f, b0 + 2.72f, .02f});
              m.st = S(q.trim, M_PLAIN, .6f);
              m.bbox({x - .8f, b0 + 2.32f, 0}, {x + .8f, b0 + 2.42f, .68f}, 16);
            }
          }
        }
        const auto spot = [&](float x, float half) {
          for (vec2 s : shut_)
            if (x + half > s.x && x - half < s.y) return false;
          return x - half > .1f && x + half < w - .1f;
        };
        if (flank && !metered && w > 3.5f && (h.seed + e) % 3 != 0) metered = true, homeMeters(m, h, fromStreet(1.1f), T - drop, old && B.form == 3);
        if (front_ < -.75f && !backed && w > 5) {  // the way out into the garden
          backed = true;
          const float x = w * (.3f + .4f * side);
          HomeStyle g = q;
          g.win = "slider", g.panes = .9f;
          if (!homeTerrace(m, h, x, b0, P.year > 1958)) {  // no way out where there is no garden
          } else if (P.year > 1958) homeWindow(m, g, x, b0 + .03f, 1.7f, 2.02f, .1f, cell + 60, true, brick, false);
          else homeLeaf(m, q, x, b0, true, q.paint);
          if (homeRoom(m.X, x - .8f, x + .8f, 1)) shut_.push_back({x - 1.1f, x + 1.1f});
        }
        if (!cooled && w > 4 && cooler < (P.year > 1970 ? .85f : .6f) && (flank ? h.seed & 1 : true)) {
          const float x = flank ? fromStreet(w * .74f) : w * (.3f + .4f * ivy);
          if (spot(x, .6f)) cooled = true, homeCooler(m, h, x, own);
        }
        if (flank && !binned && w > 6 && bins < .5f) {
          const float x = fromStreet(2.9f) - .5f;
          if (spot(x + .5f, .9f)) binned = true, homeBins(m, h, x, own);
        }
        if (old && lo.mat == M_BRICK && w > 5 && ivy < .07f) homeIvy(m, fromStreet(.1f) - (towards ? 2.8f : 0), fromStreet(.1f) + (towards ? 0 : 2.8f), T * .85f, own);
      }
      if (old && B.form != 1 && front && frieze < .7f && run.size() < 3 && z < B.z1 + .3f && F - drop > 2.92f) {  // a broad board under the eaves, brackets on the richer ones
        m.st = S(q.trim, M_PLAIN, .65f);
        for (auto &s : run) {
          const float t = s.z - drop - .2f;
          m.bbox({s.x, t - .26f, 0}, {s.y, t + .06f, .045f}, 16);
          if (fine && P.year < 1908 && frieze < .3f) {
            m.lod = 1;
            const int k = std::max(2, (int)((s.y - s.x) / .75f));
            for (int i = 0; i <= k; i++) {
              const float x = lerp(s.x + .1f, s.y - .1f, (float)i / k);
              m.bbox({x - .045f, t - .3f, .045f}, {x + .045f, t - .1f, .15f}, 16 | 8), m.bbox({x - .045f, t - .1f, .045f}, {x + .045f, t + .04f, .27f}, 16 | 8);
            }
            m.lod = 0;
          }
        }
      }
      if (fine && fest.eaves && front && (B.form == 2 || (B.form == 0) == (front_ > .75f)))
        for (auto &s : run) homeString(m, {s.x - ov_ * .6f, s.z - drop - .14f, ov_ + .13f}, {s.y + ov_ * .6f, s.z - drop - .14f, ov_ + .13f}, {0, 0, 1}, fest.pal);
      for (int f = 0; f < floors; f++) {
        float sill = sill_, tall = tall_;
        if (f == floors - 1 && eaves) {  // below the soffit, which hangs lower than the wall is high
          const float over = sill + tall - (F - drop - (old && B.form != 1 ? .44f : .2f));
          if (over > 0) sill -= std::min(over, .3f), tall = std::max(.5f, tall - std::max(0.f, over - .3f));
          if (f && tall < .72f) continue;  // half a storey has its light from the gables and the roof, not through slits under the eaves
        }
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
                const float half = P.dx < w * .5f ? (w * .5f + .1f + w - .3f) * .5f : (w * .5f - .1f + .3f) * .5f, bx = entry == "half" && doorZ > 1.9f ? half : x;  // beside a half porch it has the other half
                if (best && i == 0 && bays < k.num("bay", 0) && L > 2.9f && floors > 1 && (doorZ < 1.9f || (entry == "half" && w > 5.6f)) && homeRoom(m.X, bx - 1, bx + 1, 1)) {
                  homeBay(m, q, lo, bx, b0, b0 + F - .2f, y, tall, v, cell + 11, fine, br);
                } else {
                  homeWindow(m, q, x, y - low, wx, tall + low, v - low, cell + c * 2, fine, br, face && br);
                  if (q.awning && best && !i && floors == 1 && doorZ < 1.9f) homeAwning(m, q, x, y + tall, wx);
                }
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
      } else if (fine && !front && b0 > .4f) {
        m.lod = 1;
        for (float x = 1.7f; x < w - 1.2f; x += 4.3f)
          if (open(x, .5f)) {
            m.st = S(0x20282e, M_PLAIN, .15f), flatWall(m, x - .36f, x + .36f, .1f, foot - .07f, .034f);
            m.st = S(q.sash, M_PLAIN, .6f), m.bbox({x - .4f, .07f, .03f}, {x + .4f, .1f, .05f}, 19), m.bbox({x - .4f, foot - .07f, .03f}, {x + .4f, foot - .04f, .05f}, 19), m.bbox({x - .02f, .1f, .03f}, {x + .02f, foot - .07f, .045f}, 28);
          }
        m.lod = 0;
      }
      spouts(), done();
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
        const float t = fine ? .17f : .04f + .01f * i;  // behind the glass of a window that sits in the wall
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
      const float clip = !i && c.form < 2 && rise > 1.7f && !rowed && q.gable[0] != 't' && P.year > 1911 && P.year < 1950 && (h.seed * 2654435761u >> 20) % 100 < 20 ? .3f : 0;
      homeRoof(X, c.x0, c.x1, c.z0, c.z1, c.eave, rise, std::min(ov, half * .5f), c.form, q.roof, c.form == 0 && old && q.brick && gablets < .85f ? up : gable, q.trim, fine, &P.box, i, clip);
      const float pitch = rise / std::max(.4f, half);
      if (fine && !i && rise > 1 && !rowed) homeVents(mbAt(X), h, (c.x0 + c.x1) * .5f, c.eave + rise, (c.z0 + c.z1) * .5f, (c.form == 1 ? c.z1 - c.z0 : c.x1 - c.x0) * (c.form == 2 ? .22f : .5f), pitch, c.form != 1);
      if (c.form == 1 && rise > 1.9f && c.z0 < B.z0 + .3f) {  // the gable at the back
        MB m = on(X, {c.x1, 0, c.z0}, {0, 0, -1});
        const float w = c.x1 - c.x0, y = std::max(c.eave + rise * .16f, c.eave < 4.2f ? 3.f : 0), t = std::min(1.35f, (c.eave + rise - y) * .5f);
        if (t > .5f) homeWindow(m, q, w * .5f, y, std::min(1.f, w * .14f), t, 4.2f, h.seed % 67 + 37, fine, false, false);
      }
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
      } else if (sloped && !rowed && gablets < k.num("gablet", 0) && P.box.size() < 3 && (P.box.size() < 2 || P.box[1].z1 < c.z1 + .3f)) {  // a small gable in the wall, over the door or beside it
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
      homeStack(m, {cx + s * 1.6f - .75f, B.eave, cz - .35f}, {cx + s * 1.6f + .75f, top + .55f, cz + .35f}, old, fine);
    else if (st == "front" && B.form != 1) {  // up the wall beside the door, wider at its foot
      const vec2 dw = homeDoor(h, nullptr) - a0;
      const float x = dot(dw, u0) < cx ? B.x1 - 1.1f : B.x0 + 1.1f;
      if (homeRoom(X, x - .5f, x + .5f, B.z1 + .5f)) {
        m.bbox({x - .75f, -1, B.z1 - .1f}, {x + .75f, B.eave * .6f, B.z1 + .5f}, 4 | 16);
        homeStack(m, {x - .42f, B.eave * .6f, B.z1 - .1f}, {x + .42f, top + .8f, B.z1 + .42f}, old, fine);
      }
    } else if (st == "brick" && s < 0 ? B.x0 > -2 : st == "brick") {  // up a side wall, between the windows
      const float x = s < 0 ? B.x0 : B.x1, z = lerp(B.z0, B.z1, B.form == 0 ? .5f : .4f);
      homeStack(m, {std::min(x, x + s * .38f), -.8f, z - .45f}, {std::max(x, x + s * .38f), B.eave + (B.form == 0 ? B.rise : B.rise * .5f) + (old ? 1.2f : .8f), z + .45f}, old, fine);
    } else
      homeStack(m, {cx + s * (B.x1 - B.x0) * .3f - .33f, B.eave, cz - .33f}, {cx + s * (B.x1 - B.x0) * .3f + .33f, top + (old ? 1.15f : .75f), cz + .33f}, old, fine);
  }
