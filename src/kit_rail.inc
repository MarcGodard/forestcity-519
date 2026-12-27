  // ---- railways of a city pack: track, banks, bridges, level crossings. Heights come from tools/city_rail.py ----
  static constexpr float GIRDER = 1.0f, GAUGE = .72f;  // DECK in tools/city_rail.py: from the underside of a bridge to its track; half way between the rails
  void townRails(const TownTile &t, bool fine) {
    for (auto &r : gTown.rail) {
      if (r.hi.x < t.x0 || r.hi.y < t.z0 || r.lo.x >= t.x0 + Town::T || r.lo.y >= t.z0 + Town::T) continue;
      TownRoad bank{};
      bank.hw = 2.7f;
      bank.p = r.p;
      if (!r.bridge && bank.high()) townDeck(t, bank, fine, true);
      const size_t n = r.p.size();
      auto side = [&](size_t i) {
        const vec3 d = norm(flat(r.p[std::min(i + 1, n - 1)] - r.p[i ? i - 1 : 0]));
        return vec3{-d.z, 0, d.x};
      };
      auto flush = [&](vec3 q) { return !r.bridge && q.y < .3f && !gTown.bore(q.x, q.z) && !gTown.lidded(q.x, q.z) && Town::low(gTown.at(q.x, q.z)); };
      MB m = mb();
      float along = 0;
      for (size_t i = 0; i + 1 < n; along += len(flat(r.p[i + 1] - r.p[i])), i++) {
        const vec3 mid = (r.p[i] + r.p[i + 1]) * .5f;
        if (mid.x < t.x0 || mid.z < t.z0 || mid.x >= t.x0 + Town::T || mid.z >= t.z0 + Town::T) continue;
        const vec3 na = side(i), nb = side(i + 1);
        const bool level = flush(mid);
        float along_;
        const Underpass *bore = gTown.bore(mid.x, mid.z, &along_);
        const bool dry = bore && bore->lidded(along_);
        const float par = dry ? .2f : 0;  // no snow falls there, see renderer.h
        auto foot = [&](vec3 q) {  // where the ties lie: on a street nothing sticks out, on a lawn the bed does
          q = gTown.onLand(q);
          q.y += level ? -.13f : r.p[i].y > .3f || r.bridge ? .1f : CURB + .06f;
          return q;
        };
        const vec3 a = foot(r.p[i]), b = foot(r.p[i + 1]);
        const float L = len(flat(b - a));
        // a bar along the track, from o0 to o1 sideways and y0 to y1 above the ties
        auto bar = [&](float o0, float o1, float y0, float y1, Finish top, Finish face) {
          const vec3 u0{0, y0, 0}, u1{0, y1, 0};
          m.st = top;
          m.quad(a + na * o1 + u1, b + nb * o1 + u1, b + nb * o0 + u1, a + na * o0 + u1);
          m.st = face;
          m.quad(a + na * o1 + u0, b + nb * o1 + u0, b + nb * o1 + u1, a + na * o1 + u1);
          m.quad(b + nb * o0 + u0, a + na * o0 + u0, a + na * o0 + u1, b + nb * o0 + u1);
        };
        if (level) {
          const Finish R = S(0x35353a, M_PLAIN, .9f);
          bar(-1.5f, -GAUGE - .1f, .1f, .16f, R, R), bar(-GAUGE + .12f, GAUGE - .12f, .1f, .16f, R, R), bar(GAUGE + .1f, 1.5f, .1f, .16f, R, R);
        } else if (!r.bridge) {
          m.st = S(0x7c766e, M_ROCK, .95f, 0, par);
          m.quad(a + na * 1.6f, b + nb * 1.6f, b - nb * 1.6f, a - na * 1.6f);
          const vec3 d{0, -.42f, 0};
          m.quad(a + na * 2.4f + d, b + nb * 2.4f + d, b + nb * 1.6f, a + na * 1.6f);
          m.quad(b - nb * 2.4f + d, a - na * 2.4f + d, a - na * 1.6f, b - nb * 1.6f);
        }
        const Finish shine = S(0xa8a6a2, M_METAL, .35f, 0, .5f), rust = S(0x5c4234, M_METAL, dry ? .4f : .8f);
        for (float s : {-1.f, 1.f}) fine ? bar(s * GAUGE - .037f, s * GAUGE + .037f, .02f, .17f, shine, rust) : bar(s * GAUGE - .05f, s * GAUGE + .05f, .05f, .17f, rust, rust);
        if (fine && !level) {
          const float yaw = atan2f(b.z - a.z, b.x - a.x);
          for (float s = .6f - fmodf(along, .6f); s < L; s += .6f) {
            MB k = mb();
            k.X = mAt(lerp(a, b, s / L), yaw);
            k.st = S(((int)((along + s) / .6f) * 7) % 5 ? 0x4a4038 : 0x5e5248, M_WOOD, .95f, 0, par);
            k.bbox({-.11f, -.1f, -1.3f}, {.11f, .035f, 1.3f}, 4);
          }
        }
      }
      if (r.bridge) townRailBridge(t, r, fine);
    }
  }
  // A bridge by its "kind": girder, plates on both sides that stand up over the floor by "deep" less its own metre; slab, concrete with a railing; arch, a hole through a wall
  // of stone; decktruss, a lattice under the track. "col" and "wall" are its colours. Piers where the span is long and nothing passes.
  void townRailBridge(const TownTile &t, const Town::Track &r, bool fine) {
    auto in = [&](vec3 q) { return q.x >= t.x0 && q.z >= t.z0 && q.x < t.x0 + Town::T && q.z < t.z0 + Town::T; };
    const TownLook &k = gTown.looks[r.look];
    const std::string kind = k.get("kind", "girder");
    const float H = k.num("deck", GIRDER);  // from its track down to where there is room to pass
    const bool stone = kind == "slab" || kind == "arch";
    const unsigned col = k.ink("col", 0x4c4a46);
    const Finish F = stone ? S(k.ink(kind == "arch" ? "wall" : "col", 0xa8a08e), M_STONE, .9f, 0, .6f) : S(col, M_METAL, .75f, 0, .35f), R = stone ? F : S(rgb(col) * 1.25f, M_METAL, .8f, 0, .5f);
    const float W = 2.35f, up = stone ? .35f : clampf(k.num("deep", 1.5f) - GIRDER, .25f, 1.3f);
    const vec3 A = gTown.onLand(r.p.front()), B = gTown.onLand(r.p.back());
    for (size_t i = 0; i + 1 < r.p.size(); i++) {
      const vec3 a = gTown.onLand(r.p[i]), b = gTown.onLand(r.p[i + 1]), c = (a + b) * .5f, d = b - a;
      if (!in(c)) continue;
      const float L = len(flat(d)), yaw = atan2f(d.z, d.x), tilt = d.y / std::max(.1f, L);
      MB m = mb();
      m.X = mAt(c, yaw);
      m.X.m[1] = tilt;  // stands upright, runs with the track
      const float l = L * .5f + .06f;
      for (float s : {-1.f, 1.f}) {
        const float z = s * W;
        m.st = F;
        m.bbox({-l, -H, z - (stone ? .2f : .05f)}, {l, up, z + (stone ? .2f : .05f)});
        if (!stone) {
          m.st = R;
          m.bbox({-l, up, z - .2f}, {l, up + .06f, z + .2f});
          m.bbox({-l, -H - .001f, z - .2f}, {l, -H + .06f, z + .2f});
          if (fine)
            for (int j = 0; j < 2; j++) m.bbox({-l + (j + .5f) * l, -H + .05f, z - .14f}, {-l + (j + .5f) * l + .05f, up, z + .14f}, 12);
        } else if (fine && kind == "slab") {  // a railing of upright bars
          m.st = S(0x9aa0a4, M_METAL, .5f, 0, .4f);
          m.bbox({-l, up + 1.0f, z - .03f}, {l, up + 1.06f, z + .03f});
          for (float x = -l + .1f; x < l; x += .3f) m.bbox({x - .015f, up, z - .015f}, {x + .015f, up + 1.0f, z + .015f}, 12);
        }
        if (kind == "decktruss") {
          const float y = -H - 3.6f;
          m.st = F;
          m.bbox({-l, y - .15f, z - .15f}, {l, y + .15f, z + .15f});
          m.cyl({-l, y, z}, {-l, -H, z}, .1f, .1f, 5, false);
          m.cyl({-l, i % 2 ? y : -H, z}, {l, i % 2 ? -H : y, z}, .09f, .09f, 5, false);
          if (s > 0) m.cyl({-l, y, -W}, {-l, y, W}, .08f, .08f, 5, false);
        }
      }
      m.st = F;
      m.bbox({-l, -.55f, -W}, {l, -.02f, W});  // the floor
      if (fine) {
        solid(SOL_WEDGE, {c.x, 0, c.z}, {l, 0, W + .1f}, yaw + (b.y < a.y ? PI : 0), std::min(a.y, b.y) - H, std::min(a.y, b.y), std::max(a.y, b.y) + .001f, SF_METAL);
        for (float s : {-1.f, 1.f}) {
          const vec3 q = xform(mAt({c.x, 0, c.z}, yaw), {0, 0, s * W});
          solid(SOL_BOX, q, {l, 0, .1f}, yaw, std::min(a.y, b.y) - H, std::max(a.y, b.y) + up, std::max(a.y, b.y) + up, SF_METAL);
        }
      }
    }
    if (kind == "arch" && in((A + B) * .5f)) {  // the corners of the opening are filled to a round
      const float L = len(flat(B - A)), rise = std::min(L * .5f, r.room * .55f);
      const mat4 X = mAt((A + B) * .5f, atan2f(B.z - A.z, B.x - A.x));
      MB m = mb();
      m.X = X;
      m.st = F;
      const int n = 10;
      for (int i = 0; i < n; i++) {
        const float x0 = -L * .5f + L * i / n, x1 = x0 + L / n;
        auto y = [&](float x) { return -H - rise * (1 - sqrtf(std::max(0.f, 1 - 4 * x * x / (L * L)))); };
        const float yb = std::min(y(x0), y(x1)) * .5f + std::max(y(x0), y(x1)) * .5f;
        m.bbox({x0, yb, -W - .2f}, {x1, -H, W + .2f});
      }
    }
    if (r.low()) lowSigns(t, r, fine);
    townAlong(t, r.p, 11, 11, 22, [&](const TownRun &q, float, int) {
      const vec3 n{-q.d.z, 0, q.d.x};
      for (float o : {-3.f, 0.f, 3.f})
        for (float s : {-1.f, 0.f, 1.f})
          if (Town::low(gTown.at(q.p.x + n.x * s * 2 + q.d.x * o, q.p.z + n.z * s * 2 + q.d.z * o))) return;
      const bool wet = gTown.wet(q.p.x, q.p.z);
      const float g = wet ? gTown.waterAt(q.p.x, q.p.z) - 7 : gTown.lift(q.p) - .6f, y1 = gTown.onLand(q.p).y - H;
      if (y1 - g < 2.2f) return;
      const mat4 X = mAt({q.p.x, 0, q.p.z}, atan2f(q.d.z, q.d.x));
      const Finish P = S(0x9c968a, M_STONE, .9f, 0, .6f);
      lump(X, {-.8f, g, -2.5f}, {.8f, y1 - .5f, 2.5f}, P, 12);
      lump(X, {-1.1f, y1 - .5f, -2.9f}, {1.1f, y1, 2.9f}, P, 0);
      if (fine) solid(SOL_BOX, {q.p.x, 0, q.p.z}, {.8f, 0, 2.5f}, atan2f(q.d.z, q.d.x), g, y1, y1, SF_CONCRETE);
    });
  }
  // Talbot Street as it is: a free beam with stripes and the height before either face, which takes the blow, and on the way there a mast whose arm holds three loose boards.
  void lowSigns(const TownTile &t, const Town::Track &r, bool fine) {
    const vec3 a = gTown.onLand(r.p.front()), b = gTown.onLand(r.p.back()), c = gTown.onLand(r.mid());
    if (c.x < t.x0 || c.z < t.z0 || c.x >= t.x0 + Town::T || c.z >= t.z0 + Town::T) return;
    const float H = gTown.looks[r.look].num("deck", GIRDER), L = len(flat(b - a)) + 2, yaw = atan2f(b.z - a.z, b.x - a.x);
    const std::string high = fmt("%.1f M", r.room + .42f);  // what the sign says and what is there differ, as at the real one
    const Finish Y = S(0xe8b818, M_PLAIN, .6f), K = S(0x18181a, M_PLAIN, .7f), G = S(0x8a9094, M_METAL, .5f, 0, .4f), I = S(0x4a3e38, M_METAL, .7f);
    for (float s : {-1.f, 1.f}) {
      const mat4 X = mAt(c, yaw);
      const float z = s * 4.9f;
      lump(X, {-L * .5f, -H, z - .15f}, {L * .5f, -H + .6f, z + .15f}, I, 0);
      for (float e : {-1.f, 1.f}) lump(X, {e * L * .5f - .15f, -H - r.room - .4f, z - .15f}, {e * L * .5f + .15f, -H + .6f, z + .15f}, I);
      if (fine) solid(SOL_BOX, xform(X, {0, 0, z}), {L * .5f, 0, .15f}, yaw, c.y - H, c.y - H + .6f, c.y - H + .6f, SF_METAL);
      MB m = on(X, {0, -H, z + s * .15f}, {0, 0, s});
      for (int i = 0, n = (int)(L / .3f); i < n; i++) {
        m.st = i % 2 ? Y : K;
        m.quad({-L * .5f + i * .3f, .03f, .02f}, {-L * .5f + (i + 1) * .3f, .03f, .02f}, {-L * .5f + (i + 1) * .3f, .57f, .02f}, {-L * .5f + i * .3f, .57f, .02f});
      }
      m.st = K;
      m.bbox({-.85f, -.02f, 0}, {.85f, .92f, .06f}, 0);
      m.st = Y;
      m.bbox({-.8f, .03f, .06f}, {.8f, .87f, .075f}, 0);
      shopName(m, high.c_str(), 0, 0, .45f, .09f, 1.5f, .5f, 0x18181a, .1f);
    }
    const TownRoad *under = nullptr;
    size_t at = 1;
    float bd = 6;
    for (auto &q : gTown.road)
      if (q.low)
        for (size_t k = 1; k < q.p.size(); k++) {
          const vec3 p = flat(q.p[k - 1]), e = flat(q.p[k]) - p, w = flat(c) - p;
          if (const float d = len(w - e * clampf(dot(w, e) / std::max(.01f, dot(e, e)), 0, 1)); d < bd) bd = d, under = &q, at = k;
        }
    if (!under) return;
    for (float s : {-1.f, 1.f}) {
      const auto &P = under->p;
      size_t i = s > 0 ? at - 1 : at;  // walks along the road, which bends
      vec3 q = flat(P[i]), d{0, 0, 0};
      {
        const vec3 e = flat(P[at] - P[at - 1]);
        q = flat(P[at - 1]) + e * clampf(dot(flat(c) - flat(P[at - 1]), e) / std::max(.01f, dot(e, e)), 0, 1);
      }
      for (float left = 40; left > 0;) {
        const bool more = s > 0 ? i + 1 < P.size() : i > 0;
        const vec3 to = more ? flat(P[s > 0 ? i + 1 : i - 1]) : q + d * left;
        const float l = len(to - q);
        if (l > .05f) d = norm(to - q);
        if (!more || l >= left) {
          q = q + d * left;
          break;
        }
        q = to, left -= l, s > 0 ? i++ : i--;
      }
      const vec3 g = gTown.up(q);
      const mat4 X = mAt(g, atan2f(d.z, d.x));  // +x: towards those who come
      const float w = -under->hw - 1.1f;  // to the right of those who come
      lump(X, {-.13f, -.4f, w - .13f}, {.13f, 5.6f, w + .13f}, G);
      if (fine) solid(SOL_BOX, xform(X, {0, 0, w}), {.13f, 0, .13f}, atan2f(d.z, d.x), g.y - .4f, g.y + 5.6f, g.y + 5.6f, SF_METAL, true);
      lump(X, {-.08f, 5.2f, w}, {.08f, 5.36f, .4f}, G, 0);
      for (int i = 0; i < 3; i++) {
        const float z = lerp(w + 2.0f, -.5f, i * .5f);
        for (float e : {-.4f, .4f}) lump(X, {-.01f, r.room + .7f, z + e - .01f}, {.01f, 5.2f, z + e + .01f}, G, 0);
        lump(X, {-.03f, r.room + .1f, z - .55f}, {.03f, r.room + .7f, z + .55f}, Y, 0);
        for (int j = 0; j < 3; j++) lump(X, {-.034f, r.room + .1f, z - .55f + j * .4f}, {.034f, r.room + .7f, z - .37f + j * .4f}, K, 0);
      }
      MB m = on(X, {.14f, 1.9f, w}, {1, 0, 0});
      m.st = Y;
      m.bbox({-.75f, 0, 0}, {.75f, 1.8f, .04f}, 0);
      shopName(m, "CAUTION", 0, 0, 1.5f, .06f, 1.3f, .3f, 0x18181a, .1f);
      shopName(m, high.c_str(), 0, 0, .95f, .06f, 1.3f, .5f, 0x18181a, .1f);
      shopName(m, "LOW SUBWAY", 0, 0, .35f, .06f, 1.35f, .26f, 0x18181a, .1f);
    }
  }
  // A through truss: the train runs between two lattices tied across the top. w long, h high, over the track nearest to it.
  void townRailTruss(const mat4 &X, const TownLook &k, bool fine) {
    const vec3 c = xform(X, {0, 0, 0});
    vec3 at{0, 0, 0}, d{1, 0, 0};  // it stands square on the nearest track, whatever its own place and direction say
    float bd = 12;
    for (auto &r : gTown.rail)
      if (r.bridge)
        for (size_t i = 1; i < r.p.size(); i++) {
          const vec3 a = r.p[i - 1], e = r.p[i] - a;
          const float u = clampf(dot(flat(c - a), flat(e)) / std::max(.01f, dot(flat(e), flat(e))), 0, 1);
          if (const float o = len(flat(a + e * u - c)); o < bd) bd = o, at = gTown.onLand(a + e * u), d = gTown.onLand(r.p[i]) - gTown.onLand(a);
        }
    if (bd >= 12) return;
    mat4 Y = mAt(at, atan2f(d.z, d.x));  // x along the track
    Y.m[1] = d.y / std::max(.1f, len(flat(d)));  // and with its slope, as townRailBridge()
    const float L = k.num("w", 50) * .5f, H = k.num("h", 8), W = 2.9f;
    const int n = std::max(3, (int)k.num("panels", 7));
    MB m = mb();
    m.X = Y;
    const Finish F = S(k.ink("col", 0x4a2d22), M_METAL, .8f, 0, .4f);
    auto x = [&](int i) { return -L + 2 * L * i / n; };
    auto bar = [&](vec3 a, vec3 b, float r) {
      m.st = F;
      m.cyl(a, b, r, r, fine ? 4 : 3, false);
    };
    for (float z : {-W, W}) {
      m.st = F;
      m.bbox({-L, -.7f, z - .25f}, {L, .1f, z + .25f});
      m.bbox({x(1), H - .5f, z - .25f}, {x(n - 1), H, z + .25f});
      bar({-L, 0, z}, {x(1), H - .25f, z}, .28f), bar({L, 0, z}, {x(n - 1), H - .25f, z}, .28f);
      for (int i = 1; i < n; i++) {
        bar({x(i), 0, z}, {x(i), H - .3f, z}, .16f);
        if (i + 1 < n) i < n / 2 ? bar({x(i), H - .3f, z}, {x(i + 1), 0, z}, .13f) : bar({x(i), 0, z}, {x(i + 1), H - .3f, z}, .13f);
      }
    }
    for (int i = 1; i < n; i++) {
      bar({x(i), H - .3f, -W}, {x(i), H - .3f, W}, .14f);
      if (i + 1 < n) bar({x(i), H - .3f, -W}, {x(i + 1), H - .3f, W}, .07f), bar({x(i), H - .3f, W}, {x(i + 1), H - .3f, -W}, .07f);
    }
  }
  // Crossbuck and lights on the right of both ways to it; the gates move, see trains.h.
  // On a wide road a second pair of lights reaches over the traffic.
  // The gate swings on the track side of the arm. trains.h lights the lenses.
  static float railArm(float hw, float side) { return hw >= 6 && side > 4 ? std::min(5.f, side - 1.6f) : 0; }
  void townRailCross(const mat4 &X, const TownThing &q, bool fine) {
    for (float s : {-1.f, 1.f}) {
      const vec3 c{q.p.x, 0, q.p.y}, f = yawDir(q.yaw);
      const float off = gCross.gate(c, f, q.len * .5f, q.hw, s), side = Crossings::post(c, f, q.hw, s, off);
      if (side <= 0) continue;
      const mat4 Y = X * mAt({s * off, 0, -s * side}, s > 0 ? 0 : PI);  // +x: to those who arrive
      const Finish M = S(0xb4b8ba, M_METAL, .5f, 0, .4f), W = S(0xecebe6, M_PLAIN, .6f), R = S(0xc02024, M_PLAIN, .6f), K = S(0x1c1c1e, M_PLAIN, .7f);
      MB m = mb();
      m.X = Y;
      m.st = M;
      m.cyl({0, 0, 0}, {0, 4.1f, 0}, .07f, .07f, fine ? 8 : 5);
      lump(Y, {-.45f, 0, -.3f}, {-.1f, 1.25f, .3f}, M, 4);
      for (float e : {-1.f, 1.f}) {  // the cross: white with a red rim
        const vec3 a{.1f + e * .012f, 3.7f, 0}, d = vec3{0, .62f * e, .62f};
        const vec3 w = norm(vec3{0, -d.z, d.y});
        for (int f = 0; f < 2; f++) {
          const float k = f ? .055f : .1f, l = f ? .93f : 1;
          const vec3 o{f * .006f, 0, 0};
          m.st = f ? W : R;
          m.quad(a + o - d * l - w * k, a + o + d * l - w * k, a + o + d * l + w * k, a + o - d * l + w * k);
          m.quad(a + o + d * l - w * k, a + o - d * l - w * k, a + o - d * l + w * k, a + o + d * l + w * k);
        }
      }
      if (fine)
        for (float e : {-1.f, 1.f}) {
          m.st = K;
          m.cyl({.08f, 2.75f, e * .38f}, {.11f, 2.75f, e * .38f}, .25f, .25f, 14);
          m.st = S(0x7a1418, M_PLAIN, .3f, .1f);
          m.cyl({.11f, 2.75f, e * .38f}, {.15f, 2.75f, e * .38f}, .13f, .13f, 12);
        }
      lump(Y, {.02f, 2.7f, -.4f}, {.08f, 2.8f, .4f}, K, 0);
      if (const float z = railArm(q.hw, side); z > 0) {
        m.st = M;
        m.cyl({0, 4.1f, 0}, {0, 7.55f, 0}, .07f, .07f, 6);
        m.bbox({0, 6.4f, -.08f}, {.32f, 6.54f, .08f});
        m.bbox({.19f, 6.4f, 0}, {.32f, 6.54f, z + .65f});
        strut(m, {.25f, 6.5f, z + .55f}, {0, 7.38f, 0}, .07f, .07f);
        for (float e : {-1.f, 1.f}) {
          const float a = z + e * .44f;
          m.st = K;
          m.bbox({.22f, 6.05f, a - .05f}, {.31f, 6.42f, a + .05f});
          m.cyl({.2f, 6.05f, a}, {.34f, 6.05f, a}, .31f, .31f, fine ? 12 : 8);
          if (fine) {
            m.st = S(0x571318, M_PLAIN, .3f);
            m.cyl({.34f, 6.05f, a}, {.39f, 6.05f, a}, .16f, .16f, 10);
          }
        }
      }
      if (fine) lumpSolid(Y, {-.3f, 0, -.25f}, {.12f, 4, .25f}, SF_METAL);
    }
  }
