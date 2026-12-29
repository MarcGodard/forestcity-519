  // ---- a street below the tracks (underpass.h): the walls it goes down between, the pavements halfway up with a railing, the lid with its row of piers, lamps and the plate that says how high.
  // Its look comes from "rail_bridges" in the city's file: wall, col (the edge of the lid), paint (the walls below it), rail (the railing on it), banner (a coloured band along the edge),
  // sign (what the plate says).
  void townUnder(const TownTile &t, bool fine) {
    for (const Underpass &c : gTown.cuts)
      if (c.hi.x > t.x0 && c.hi.y > t.z0 && c.lo.x < t.x0 + Town::T && c.lo.y < t.z0 + Town::T) townCut(t, c, fine);
  }
  // The tracks below a street: the walls of the cutting, the floor under the lid, its underside and the wall over each mouth. The land goes on over it, see underpass.h.
  void townBore(const TownTile &t, const Underpass &c, bool fine) {
    const TownLook &k = gTown.looks[c.look];
    const Finish WALL = S(k.ink("wall", 0xb4b0a4), M_STONE, .9f, 0, .7f), EDGE = S(k.ink("col", 0xa8a498), M_STONE, .9f, 0, .6f), DARK = S(0x6a675e, M_STONE, .55f, 0, .6f), BAR = S(k.ink("rail", 0x9aa0a0), M_METAL, .6f, 0, .4f);
    MB m = mb();
    const float R = c.R, X = R + Underpass::WALL, end = c.s.back();
    const auto here = [&](float a) {
      const vec2 q = c.at(a, 0);
      return q.x >= t.x0 && q.y >= t.z0 && q.x < t.x0 + Town::T && q.y < t.z0 + Town::T;
    };
    const auto land = [&](float a, float o) {
      const vec2 q = c.at(a, o);
      return gTown.land(q.x, q.y);
    };
    const auto pt = [&](float a, float o, float y) {
      const vec2 q = c.at(a, o);
      return vec3{q.x, y, q.y};
    };
    const auto face = [&](vec3 a, vec3 b, vec3 d, vec3 e, vec3 want) { dot(cross(b - a, d - a), want) + dot(cross(d - a, e - a), want) > 0 ? m.quad(a, b, d, e) : m.quad(b, a, e, d); };
    const auto low = [&](float a) {  // underside of the lid
      float y = 1e9f;
      for (float o = -R; o <= R + .1f; o += R / 4) y = std::min(y, land(a, o));
      return y - Underpass::LID;
    };
    const auto floor_ = [&](float a, float o) { return lerp(land(a, o), c.deep(a), c.lidded(a) ? 1 : c.share(a)); };
    const auto rail = [&](vec3 a, vec3 b, float h) {
      const vec3 u{0, h, 0};
      m.st = BAR;
      m.cyl(a + u, b + u, .035f, .035f, fine ? 6 : 3, false);
      if (!fine) return;
      for (float f : {.12f, .56f}) m.cyl(a + u * f, b + u * f, .025f, .025f, 4, false);
      for (int i = 0, n = std::max(1, (int)roundf(len(b - a) / 2)); i < n; i++) m.cyl(lerp(a, b, (i + .5f) / n), lerp(a, b, (i + .5f) / n) + u, .035f, .035f, 5, false);
    };
    std::vector<float> cut{0, c.l0, c.l1, end};
    for (vec2 q : c.over)
      for (float a : {q.x, q.y}) cut.push_back(clampf(a, 0, end));
    for (float a = 4; a < end - 1; a += 4)
      if (fabsf(a - c.l0) > .5f && fabsf(a - c.l1) > .5f) cut.push_back(a);
    std::sort(cut.begin(), cut.end());
    for (size_t i = 1; i < cut.size(); i++) {
      const float a = cut[i - 1], b = cut[i], mid = (a + b) * .5f;
      if (!here(mid) || b - a < .01f) continue;
      const bool in = c.lidded(mid);
      const vec3 A = pt(a, 0, 0), D = pt(b, 0, 0) - A, side = norm(vec3{-D.z, 0, D.x});
      const float yaw = atan2f(D.z, D.x), L = len(D);
      for (float s : {-1.f, 1.f}) {
        const float ga = land(a, s * R), gb = land(b, s * R), fa = in ? c.deep(a) : floor_(a, s * (R - .01f)), fb = in ? c.deep(b) : floor_(b, s * (R - .01f));
        if (!in && std::max(ga - fa, gb - fb) < .3f) {  // no wall: the bed of the track lies as high as the land or higher
          m.st = S(0x5a5852, M_ROCK, .95f, 0, .5f);
          face(pt(a, s * R, std::min(fa, ga) - .3f), pt(b, s * R, std::min(fb, gb) - .3f), pt(b, s * R, fb), pt(a, s * R, fa), side * s);
          continue;
        }
        bool way = false;  // a bridge begins on top of it
        for (vec2 q : c.over) way |= mid > q.x && mid < q.y;
        const float up = way ? -.02f : CURB + .25f, ta = in ? low(a) + .05f : ga + up, tb = in ? low(b) + .05f : gb + up;
        const bool railed = !in && !way && std::max(ga - fa, gb - fb) > .9f;
        m.st = in ? DARK : WALL;
        face(pt(a, s * R, fa - .3f), pt(b, s * R, fb - .3f), pt(b, s * R, tb), pt(a, s * R, ta), side * -s);
        if (!in) {
          face(pt(a, s * X, ga - .3f), pt(b, s * X, gb - .3f), pt(b, s * X, tb), pt(a, s * X, ta), side * s);
          face(pt(a, s * R, ta), pt(b, s * R, tb), pt(b, s * X, tb), pt(a, s * X, ta), {0, 1, 0});
          if (railed) rail(pt(a, s * (R + .15f), ta), pt(b, s * (R + .15f), tb), 1.1f);
        }
        const float top = std::max(ta, tb) + (railed ? 1.1f : 0);  // else he steps over it
        if (fine) solid(SOL_BOX, pt(mid, s * (R + .15f), 0), {L * .5f + .06f, 0, .15f}, yaw, std::min(fa, fb) - .5f, top, top, SF_CONCRETE);
      }
      if (!in) continue;
      m.st = S(0x5a5852, M_ROCK, .95f, 0, .2f);  // .2: no snow falls there, see renderer.h
      face(pt(a, -R, c.deep(a)), pt(b, -R, c.deep(b)), pt(b, R, c.deep(b)), pt(a, R, c.deep(a)), {0, 1, 0});
      const float ua = low(a), ub = low(b);
      m.st = DARK;
      face(pt(a, -X, ua), pt(b, -X, ub), pt(b, X, ub), pt(a, X, ua), {0, -1, 0});
      if (fine) solid(SOL_BOX, pt(mid, 0, 0), {L * .5f + .02f, 0, X}, yaw, std::min(ua, ub), std::min(ua, ub) + .4f, std::min(ua, ub) + .4f, SF_CONCRETE);  // its top stays below the street
    }
    if (c.l1 - c.l0 < 1) return;  // a wall between two streets
    for (int e = 0; e < 2; e++) {  // over the two mouths
      const float a = e ? c.l1 : c.l0, s = e ? 1.f : -1.f;
      if (!here(a)) continue;
      const vec3 out = norm(pt(a + s, 0, 0) - pt(a, 0, 0));
      const float y0 = low(a) - .15f;
      const int n = std::max(1, (int)ceilf(2 * X / 3));
      for (int i = 0; i < n; i++) {
        const float o0 = lerp(-X, X, (float)i / n), o1 = lerp(-X, X, (i + 1.f) / n), t0 = land(a, o0) + CURB + .35f, t1 = land(a, o1) + CURB + .35f;
        const vec3 w = out * .35f, u0 = pt(a, o0, 0), u1 = pt(a, o1, 0), Y{0, 1, 0};
        m.st = EDGE;
        face(u0 + Y * y0, u1 + Y * y0, u1 + Y * t1, u0 + Y * t0, out);
        face(u0 - w + Y * y0, u1 - w + Y * y0, u1 - w + Y * t1, u0 - w + Y * t0, out * -1.f);
        face(u0 + Y * t0, u1 + Y * t1, u1 - w + Y * t1, u0 - w + Y * t0, Y);
        face(u0 + Y * y0, u1 + Y * y0, u1 - w + Y * y0, u0 - w + Y * y0, Y * -1.f);
        const vec3 p0 = u0 - w * .5f + Y * t0, e = u1 - w * .5f + Y * t1 - p0;  // a tall fence of dark pickets
        m.st = BAR;
        for (float h : {.15f, 1.35f}) m.cyl(p0 + Y * h, p0 + e + Y * h, .025f, .025f, 4, false);
        for (int j = 0, k = fine ? (int)roundf(len(e) / .16f) : 0; j < k; j++) m.cyl(p0 + e * ((j + .5f) / k), p0 + e * ((j + .5f) / k) + Y * 1.6f, j % 16 ? .011f : .03f, j % 16 ? .011f : .03f, 3, false);
        if (fine) solid(SOL_BOX, (u0 + u1) * .5f - w * .5f, {.18f, 0, (o1 - o0) * .5f + .02f}, atan2f(out.z, out.x), y0, std::max(t0, t1) + 1.6f, std::max(t0, t1) + 1.6f, SF_CONCRETE);
      }
    }
  }
  void townCut(const TownTile &t, const Underpass &c, bool fine) {
    if (c.rail) return townBore(t, c, fine);
    const TownLook &k = gTown.looks[c.look];
    const Finish WALL = S(k.ink("wall", 0xb4b0a4), M_STONE, .9f, 0, .7f), PAINT = S(k.ink("paint", 0xcfc6a0), M_STONE, .55f, 0, .8f), EDGE = S(k.ink("col", 0x8a867a), M_STONE, .9f, 0, .6f), BAR = S(0xb8bcbc, M_METAL, .5f, 0, .4f),
                 DARK = S(0x6a675e, M_STONE, .55f, 0, .6f), TOPRAIL = S(k.ink("rail", 0x9aa0a0), M_METAL, .6f, 0, .4f);
    MB m = mb();
    const float R = c.R, W = c.W, X = W + Underpass::WALL, B = R + Underpass::BERM, end = c.s.back();
    const auto here = [&](float a) {
      const vec2 q = c.at(a, 0);
      return q.x >= t.x0 && q.y >= t.z0 && q.x < t.x0 + Town::T && q.y < t.z0 + Town::T;
    };
    const auto land = [&](float a, float o) {
      const vec2 q = c.at(a, o);
      return gTown.land(q.x, q.y);
    };
    const auto pt = [&](float a, float o, float y) {
      const vec2 q = c.at(a, o);
      return vec3{q.x, y, q.y};
    };
    const auto face = [&](vec3 a, vec3 b, vec3 d, vec3 e, vec3 want) { dot(cross(b - a, d - a), want) + dot(cross(d - a, e - a), want) > 0 ? m.quad(a, b, d, e) : m.quad(b, a, e, d); };
    const auto low = [&](float a) { return std::min(land(a, 0), std::min(land(a, -W), land(a, W))) - Underpass::LID; };  // underside of the lid
    const auto block = [&](float a, float b, float o, float hw, float y0, float y1, int surf = SF_CONCRETE) {
      const vec3 p = pt(a, o, 0), q = pt(b, o, 0), d = q - p;
      if (fine) solid(SOL_BOX, (p + q) * .5f, {len(d) * .5f + .06f, 0, hw}, atan2f(d.z, d.x), y0, y1, y1, surf);
    };
    const auto railing = [&](vec3 a, vec3 b, float h, Finish f, bool bars) {  // along a wall, whose top runs from a to b
      const vec3 u{0, h, 0};
      m.st = f;
      m.cyl(a + u, b + u, .035f, .035f, fine ? 6 : 3, false);
      if (!fine) return;
      const float L = len(b - a);
      if (bars) {
        m.cyl(a + u * .12f, b + u * .12f, .025f, .025f, 4, false);
        for (float s = .15f; s < L; s += .3f) m.cyl(lerp(a, b, s / L) + u * .12f, lerp(a, b, s / L) + u, .013f, .013f, 3, false);
      } else
        m.cyl(a + u * .52f, b + u * .52f, .03f, .03f, 5, false);
      for (int i = 0, n = std::max(1, (int)roundf(L / 2)); i < n; i++) m.cyl(lerp(a, b, (i + .5f) / n), lerp(a, b, (i + .5f) / n) + u, .035f, .035f, 5, false);
    };
    std::vector<float> cut{c.l0, c.l1};
    for (float a = 0; a < end; a += 4)
      if (fabsf(a - c.l0) > .5f && fabsf(a - c.l1) > .5f) cut.push_back(a);
    std::vector<vec2> gap[2];  // from, to: where tracks on their own bridge leave over the wall, by side
    for (auto &r : gTown.rail) {
      if (!r.bridge) continue;
      const vec2 q{r.mid().x, r.mid().z};
      if (q.x < c.lo.x - 40 || q.y < c.lo.y - 40 || q.x > c.hi.x + 40 || q.y > c.hi.y + 40) continue;
      vec2 g[2] = {{1e9f, -1e9f}, {1e9f, -1e9f}};
      for (size_t i = 1; i < r.p.size(); i++) {
        const vec3 e = r.p[i] - r.p[i - 1], u = norm(flat(e)), n{-u.z, 0, u.x};
        for (float l = len(flat(e)), x = 0; x < l; x += .1f)
          for (float z : {-2.35f, 2.35f}) {
            const vec3 p = r.p[i - 1] + u * x + n * z;
            float a, o;
            if (!c.find(p.x, p.z, a, o) || fabsf(fabsf(o) - W - .15f) > .15f) continue;
            vec2 &k = g[o > 0];
            k = {std::min(k.x, a), std::max(k.y, a)};
          }
      }
      for (int s : {0, 1})
        if (g[s].x < g[s].y) gap[s].push_back(g[s]), cut.push_back(g[s].x), cut.push_back(g[s].y);
    }
    cut.push_back(end);
    std::sort(cut.begin(), cut.end());
    for (size_t i = 1; i < cut.size(); i++) {
      const float a = cut[i - 1], b = cut[i], mid = (a + b) * .5f;
      if (!here(mid) || b - a < .01f) continue;
      const bool in = c.lidded(mid);
      const float da = c.deep(a), db = c.deep(b), P = Underpass::share(Underpass::PATH);
      if (std::max(da, db) < .03f) continue;
      for (float s : {-1.f, 1.f}) {
        const vec2 rt = c.n[std::min(c.n.size() - 1, (size_t)(mid / end * c.n.size()))];
        const vec3 out = vec3{rt.x, 0, rt.y} * s, up{0, 1, 0};
        // the wall
        const bool under = std::any_of(gap[s > 0].begin(), gap[s > 0].end(), [&](vec2 g) { return mid > g.x && mid < g.y; });  // ends below the floor of the bridge, with no railing across the tracks
        const float rim = under ? -.6f : CURB + .3f;
        const float ga = land(a, s * W), gb = land(b, s * W), fa = ga - da * P, fb = gb - db * P, ta = in ? low(a) + .05f : ga + rim, tb = in ? low(b) + .05f : gb + rim;
        m.st = in ? DARK : WALL;
        if (in) {
          face(pt(a, s * W, fa - .2f), pt(b, s * W, fb - .2f), pt(b, s * W, fb + 1.5f), pt(a, s * W, fa + 1.5f), out * -1.f);
          m.st = PAINT;
          face(pt(a, s * W, fa + 1.5f), pt(b, s * W, fb + 1.5f), pt(b, s * W, tb), pt(a, s * W, ta), out * -1.f);
        } else {
          face(pt(a, s * W, fa - .2f), pt(b, s * W, fb - .2f), pt(b, s * W, tb), pt(a, s * W, ta), out * -1.f);
          face(pt(a, s * X, ga - .2f), pt(b, s * X, gb - .2f), pt(b, s * X, tb), pt(a, s * X, ta), out);
          face(pt(a, s * W, ta), pt(b, s * W, tb), pt(b, s * X, tb), pt(a, s * X, ta), up);
          if (!under) railing(pt(a, s * (W + .15f), ta), pt(b, s * (W + .15f), tb), .85f, BAR, false);
        }
        block(a, b, s * (W + .15f), .15f, std::min(fa, fb) - .5f, std::max(ta, tb) + (in || under ? 0 : .85f));
        // the edge of the pavement, a kerb at first and then a wall
        const float ra = land(a, s * R) - da, rb = land(b, s * R) - db, ha = da * (1 - P), hb = db * (1 - P), ua = land(a, s * B) - da * P + CURB + .2f * sat(ha / .4f), ub = land(b, s * B) - db * P + CURB + .2f * sat(hb / .4f);
        m.st = in ? DARK : WALL;
        face(pt(a, s * R, ra - .2f), pt(b, s * R, rb - .2f), pt(b, s * R, ub), pt(a, s * R, ua), out * -1.f);
        face(pt(a, s * B, fa), pt(b, s * B, fb), pt(b, s * B, ub), pt(a, s * B, ua), out);
        m.st = in ? PAINT : WALL;
        face(pt(a, s * R, ua), pt(b, s * R, ub), pt(b, s * B, ub), pt(a, s * B, ua), up);
        const bool tall = std::min(ha, hb) > .3f;
        if (tall) railing(pt(a, s * (R + .13f), ua), pt(b, s * (R + .13f), ub), .8f, BAR, false);
        if (std::max(ha, hb) > .12f) block(a, b, s * (R + .125f), .125f, std::min(ra, rb) - .3f, std::max(ua, ub) + (tall ? .8f : 0));
      }
    }
    if (c.l1 - c.l0 < 1) return;  // the tracks cross on a bridge, see townRailBridge()
    // the lid
    std::vector<float> lid{c.l0, c.l1};
    for (float a = c.l0 + 4; a < c.l1 - 1; a += 4) lid.push_back(a);
    for (vec2 q : c.over)
      for (float a : {q.x - 2.4f, q.x, q.y, q.y + 2.4f}) lid.push_back(clampf(a, c.l0, c.l1));
    std::sort(lid.begin(), lid.end());
    const auto street = [&](float a) {  // 1 a street up there, 2 the pavement beside it
      for (vec2 q : c.over)
        if (a > q.x - 2.4f && a < q.y + 2.4f) return a > q.x && a < q.y ? 1 : 2;
      return 0;
    };
    const auto around = [&](float a) {  // it goes on as what lies beside it
      for (float s : {-1.f, 1.f}) {
        const vec2 q = c.at(a, s * (X + 1.5f));
        if (const TownClass k = gTown.at(q.x, q.y); !Town::low(k) && k != TC_WATER) return k;
      }
      return TC_PAVED;
    };
    float worn = .4f, bd = 1e9f;  // of the street up there
    for (int id : gTown.roadsIn[(size_t)gTown.iz(t.z0 + 1) * gTown.nx + gTown.ix(t.x0 + 1)])
      if (const TownRoad &r = gTown.road[id]; r.atop)
        if (const float d = offRoad(r, c.at((c.l0 + c.l1) * .5f, 0)); d < bd) bd = d, worn = townWorn(r);
    const Mark top = mark();
    for (size_t i = 1; i < lid.size(); i++) {
      const float a = lid[i - 1], b = lid[i], mid = (a + b) * .5f;
      if (b - a < .02f || !here(mid)) continue;
      const int what = street(mid);
      const float y = what == 1 ? 0 : CURB;
      m.st = what == 1 ? townAsphalt(worn) : what == 2 ? townGround(TC_WALK) : townGround(around(mid));
      face(pt(a, -X, y), pt(b, -X, y), pt(b, X, y), pt(a, X, y), {0, 1, 0});
    }
    drape(top, false, true);
    for (size_t i = 1; i < lid.size(); i++) {
      const float a = lid[i - 1], b = lid[i], mid = (a + b) * .5f;
      if (b - a < .02f || !here(mid)) continue;
      const int what = street(mid);
      const float y = what == 1 ? 0 : CURB;
      if (what != 1)
        for (float e : {a, b})
          if (street(e + (e == a ? -.05f : .05f)) == 1) face(pt(e, -X, land(e, -X)), pt(e, X, land(e, X)), pt(e, X, land(e, X) + CURB), pt(e, -X, land(e, -X) + CURB), pt(e, 0, 0) - pt(mid, 0, 0));
      m.st = DARK;
      face(pt(a, -X, low(a)), pt(b, -X, low(b)), pt(b, X, low(b)), pt(a, X, low(a)), {0, -1, 0});
      if (!fine) continue;
      for (float s : {-1.f, 1.f}) {  // a wedge is level across, the land is not: as many as it takes
        const int n = std::max(1, std::min(6, (int)ceilf(fabsf(land(mid, s * X) - land(mid, 0)) / .12f)));
        for (int j = 0; j < n; j++) {
          const float o = s * X * (j + .5f) / n, ya = land(a, o) + y, yb = land(b, o) + y;
          const vec3 p = pt(a, o, 0), q = pt(b, o, 0), d = q - p;
          solid(SOL_WEDGE, (p + q) * .5f, {len(d) * .5f + .02f, 0, X * .5f / n + .01f}, atan2f(d.z, d.x) + (yb < ya ? PI : 0), std::min(low(a), low(b)), std::min(ya, yb), std::max(ya, yb) + .001f, what == 1 ? SF_ASPHALT : SF_CONCRETE);
        }
      }
    }
    // its two edges
    const std::string sign = k.get("sign", "");
    for (int e = 0; e < 2; e++) {
      const float a = e ? c.l1 : c.l0, s = e ? 1.f : -1.f;
      if (!here(a)) continue;
      const float y0 = low(a) - .12f, y1 = std::max(land(a, -W), land(a, W)) + CURB + .3f;
      const vec3 mid = pt(a, 0, 0), dir = norm(pt(a + s * .5f, 0, 0) - pt(a - s * .5f, 0, 0));
      const mat4 F = mAt(mid, atan2f(dir.z, dir.x));  // +x: out over the street; those who come see -z on their right
      lump(F, {-.3f, y0, -X}, {.02f, y1, X}, EDGE, 0);
      if (k.has("banner")) lump(F, {.02f, y0 + .1f, -W}, {.07f, y1 + .15f, W}, S(k.ink("banner", 0xa02028), M_PLAIN, .6f), 0);
      railing(pt(a - s * .14f, -X, y1), pt(a - s * .14f, X, y1), 1.f, TOPRAIL, true);
      if (fine) solid(SOL_BOX, {mid.x - dir.x * .14f, 0, mid.z - dir.z * .14f}, {.16f, 0, X}, atan2f(dir.z, dir.x), y0, y1 + 1, y1 + 1, SF_CONCRETE);
      if (!fine) continue;
      if (!sign.empty()) {  // over the lanes that go in: a yellow diamond with the height
        MB q = on(F, {.08f, y0 + .62f, -R * .5f}, {1, 0, 0});
        q.st = S(0xe8b818, M_PLAIN, .6f);
        q.quad({0, -.58f, .01f}, {.58f, 0, .01f}, {0, .58f, .01f}, {-.58f, 0, .01f});
        shopName(q, sign.c_str(), 0, 0, 0, .02f, .8f, .3f, 0x18181a, .1f);
      }
    }
    // the piers between the two directions
    if (R < 5.2f) return;
    const int n = std::max(1, (int)roundf((c.l1 - c.l0 - 1.4f) / 5.5f));
    for (int i = 0; i <= n; i++) {
      const float a = lerp(c.l0 + .7f, c.l1 - .7f, (float)i / n), next = lerp(c.l0 + .7f, c.l1 - .7f, (i + 1.f) / n);
      if (!here(a)) continue;
      const vec3 p = pt(a, 0, 0), d = norm(pt(a + .5f, 0, 0) - pt(a - .5f, 0, 0));
      const mat4 Y = mAt(p, atan2f(d.z, d.x));
      const float g = land(a, 0) - c.deep(a), h = low(a);
      const Finish P = i && i < n ? PAINT : EDGE;
      lump(Y, {-.38f, g - .2f, -.18f}, {.38f, h - .4f, .18f}, P, 12);
      lump(Y, {-.46f, g - .2f, -.23f}, {.46f, g + .55f, .23f}, P);
      lump(Y, {-.7f, h - .62f, -.26f}, {.7f, h - .38f, .26f}, P, 0);
      if (i < n) {
        const vec3 q = pt(next, 0, 0);
        const float l = len(q - p), h2 = low(next);
        for (float s : {-1.f, 1.f}) {
          m.st = P;
          face(pt(a, s * .26f, h - .42f), pt(next, s * .26f, h2 - .42f), pt(next, s * .26f, h2 + .02f), pt(a, s * .26f, h + .02f), vec3{-d.z, 0, d.x} * s);
          if (!fine) continue;
          const float u = l * .5f, y = (h + h2) * .5f;  // a lamp in every bay on either side
          lump(Y, {u - .3f, y - .3f, s * .34f - .08f}, {u + .3f, y - .16f, s * .34f + .08f}, S(0xffe2a8, M_GLOW, .5f, .5f), 0);
          if ((i & 1) == (s > 0)) lights.push_back({xform(Y, {u, y - .5f, s * 1.1f}), vec3{1, .80f, .50f} * 3.2f, 11, {0, 0, 0}, 0});
        }
        m.st = P;
        face(pt(a, -.26f, h - .42f), pt(next, -.26f, h2 - .42f), pt(next, .26f, h2 - .42f), pt(a, .26f, h - .42f), {0, -1, 0});
      }
      if (fine) solid(SOL_BOX, p, {.42f, 0, .2f}, atan2f(d.z, d.x), g - .3f, h, h, SF_CONCRETE);
      if (fine && (i == 0 || i == n)) {  // what the first one says to those who come: keep right
        MB q = on(Y, {i ? .47f : -.47f, g, 0}, {i ? 1.f : -1.f, 0, 0});
        for (int j = 0; j < 6; j++) q.st = S(j % 2 ? 0x18181a : 0xe8b818, M_PLAIN, .6f), q.quad({-.2f, .75f + j * .15f, .02f}, {.2f, .75f + j * .15f, .02f}, {.2f, .90f + j * .15f, .02f}, {-.2f, .90f + j * .15f, .02f});
        q.st = S(0xecebe6, M_PLAIN, .6f);
        q.bbox({-.24f, 1.75f, 0}, {.24f, 2.35f, .03f}, 0);
        q.st = S(0x18181a, M_PLAIN, .6f);
        q.quad({-.05f, 1.85f, .04f}, {.16f, 1.85f, .04f}, {.16f, 1.93f, .04f}, {-.05f, 1.93f, .04f});
        q.quad({-.12f, 1.95f, .04f}, {-.04f, 1.90f, .04f}, {.10f, 2.2f, .04f}, {.02f, 2.25f, .04f});
        q.st = S(0xffa020, M_PLAIN, .4f, .8f);
        q.cyl({0, 2.55f, 0}, {0, 2.55f, .06f}, .1f, .1f, 10);
      }
    }
  }
