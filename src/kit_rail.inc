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
      auto flush = [&](vec3 q) { return !r.bridge && q.y < .3f && Town::low(gTown.at(q.x, q.z)); };
      MB m = mb();
      float along = 0;
      for (size_t i = 0; i + 1 < n; along += len(flat(r.p[i + 1] - r.p[i])), i++) {
        const vec3 mid = (r.p[i] + r.p[i + 1]) * .5f;
        if (mid.x < t.x0 || mid.z < t.z0 || mid.x >= t.x0 + Town::T || mid.z >= t.z0 + Town::T) continue;
        const vec3 na = side(i), nb = side(i + 1);
        const bool level = flush(mid);
        auto foot = [&](vec3 q) {  // where the ties lie: on a street nothing sticks out, on a lawn the bed does
          q = gTown.up(q);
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
          m.st = S(0x7c766e, M_ROCK, .95f);
          m.quad(a + na * 1.6f, b + nb * 1.6f, b - nb * 1.6f, a - na * 1.6f);
          const vec3 d{0, -.42f, 0};
          m.quad(a + na * 2.4f + d, b + nb * 2.4f + d, b + nb * 1.6f, a + na * 1.6f);
          m.quad(b - nb * 2.4f + d, a - na * 2.4f + d, a - na * 1.6f, b - nb * 1.6f);
        }
        const Finish shine = S(0xa8a6a2, M_METAL, .35f, 0, .5f), rust = S(0x5c4234, M_METAL, .8f);
        for (float s : {-1.f, 1.f}) fine ? bar(s * GAUGE - .037f, s * GAUGE + .037f, .02f, .17f, shine, rust) : bar(s * GAUGE - .05f, s * GAUGE + .05f, .05f, .17f, rust, rust);
        if (fine && !level) {
          const float yaw = atan2f(b.z - a.z, b.x - a.x);
          for (float s = .6f - fmodf(along, .6f); s < L; s += .6f) {
            MB k = mb();
            k.X = mAt(lerp(a, b, s / L), yaw);
            k.st = S(((int)((along + s) / .6f) * 7) % 5 ? 0x4a4038 : 0x5e5248, M_WOOD, .95f);
            k.bbox({-.11f, -.1f, -1.3f}, {.11f, .035f, 1.3f}, 4);
          }
        }
      }
      if (r.bridge) townRailBridge(t, r, fine);
    }
  }
  // Plate girders on both sides of an open floor, with piers where the span is long and nothing passes.
  void townRailBridge(const TownTile &t, const Town::Track &r, bool fine) {
    auto in = [&](vec3 q) { return q.x >= t.x0 && q.z >= t.z0 && q.x < t.x0 + Town::T && q.z < t.z0 + Town::T; };
    const Finish F = S(0x4c4a46, M_METAL, .75f, 0, .35f), R = S(0x6a5848, M_METAL, .8f, 0, .5f);
    const float W = 2.35f, up = .55f;
    for (size_t i = 0; i + 1 < r.p.size(); i++) {
      const vec3 a = gTown.up(r.p[i]), b = gTown.up(r.p[i + 1]), c = (a + b) * .5f, d = b - a;
      if (!in(c)) continue;
      const float L = len(flat(d)), yaw = atan2f(d.z, d.x), tilt = d.y / std::max(.1f, L);
      MB m = mb();
      m.X = mAt(c, yaw);
      m.X.m[1] = tilt;  // stands upright, runs with the track
      const float l = L * .5f + .06f;
      for (float s : {-1.f, 1.f}) {
        const float z = s * W;
        m.st = F;
        m.bbox({-l, -GIRDER, z - .05f}, {l, up, z + .05f});
        m.st = R;
        m.bbox({-l, up, z - .2f}, {l, up + .06f, z + .2f});
        m.bbox({-l, -GIRDER - .001f, z - .2f}, {l, -GIRDER + .06f, z + .2f});
        if (fine)
          for (int k = 0; k < 2; k++) m.bbox({-l + (k + .5f) * l, -GIRDER + .05f, z - .14f}, {-l + (k + .5f) * l + .05f, up, z + .14f}, 12);
      }
      m.st = F;
      m.bbox({-l, -.55f, -W}, {l, -.02f, W});  // the floor
      if (fine) {
        solid(SOL_WEDGE, {c.x, 0, c.z}, {l, 0, W + .1f}, yaw + (b.y < a.y ? PI : 0), std::min(a.y, b.y) - GIRDER, std::min(a.y, b.y), std::max(a.y, b.y) + .001f, SF_METAL);
        for (float s : {-1.f, 1.f}) {
          const vec3 q = xform(mAt({c.x, 0, c.z}, yaw), {0, 0, s * W});
          solid(SOL_BOX, q, {l, 0, .1f}, yaw, std::min(a.y, b.y) - GIRDER, std::max(a.y, b.y) + up, std::max(a.y, b.y) + up, SF_METAL);
        }
      }
    }
    if (r.low()) lowSigns(t, r, fine);
    townAlong(t, r.p, 11, 11, 22, [&](const TownRun &q, float, int) {
      const vec3 n{-q.d.z, 0, q.d.x};
      for (float o : {-3.f, 0.f, 3.f})
        for (float s : {-1.f, 0.f, 1.f})
          if (Town::low(gTown.at(q.p.x + n.x * s * 2 + q.d.x * o, q.p.z + n.z * s * 2 + q.d.z * o))) return;
      const bool wet = gTown.wet(q.p.x, q.p.z);
      const float g = wet ? gTown.waterAt(q.p.x, q.p.z) - 7 : gTown.lift(q.p) - .6f, y1 = gTown.up(q.p).y - GIRDER;
      if (y1 - g < 2.2f) return;
      const mat4 X = mAt({q.p.x, 0, q.p.z}, atan2f(q.d.z, q.d.x));
      const Finish P = S(0x9c968a, M_STONE, .9f, 0, .6f);
      lump(X, {-.8f, g, -2.5f}, {.8f, y1 - .5f, 2.5f}, P, 12);
      lump(X, {-1.1f, y1 - .5f, -2.9f}, {1.1f, y1, 2.9f}, P, 0);
      if (fine) solid(SOL_BOX, {q.p.x, 0, q.p.z}, {.8f, 0, 2.5f}, atan2f(q.d.z, q.d.x), g, y1, y1, SF_CONCRETE);
    });
  }
  // Stripes and the height on both faces, and thirty metres before it a bar with loose pipes that warns whoever is too tall.
  void lowSigns(const TownTile &t, const Town::Track &r, bool fine) {
    const vec3 a = gTown.up(r.p.front()), b = gTown.up(r.p.back()), c = gTown.up(r.mid());
    if (c.x < t.x0 || c.z < t.z0 || c.x >= t.x0 + Town::T || c.z >= t.z0 + Town::T) return;
    const float L = len(flat(b - a)), yaw = atan2f(b.z - a.z, b.x - a.x);
    const std::string high = fmt("%.1f M", r.room + .42f);  // what the sign says and what is there differ, as at the real one
    const Finish Y = S(0xe8b818, M_PLAIN, .6f), K = S(0x18181a, M_PLAIN, .7f);
    for (float s : {-1.f, 1.f}) {
      MB m = on(mAt(c, yaw), {0, -GIRDER, s * 2.41f}, {0, 0, s});
      for (int i = 0, n = (int)(L / .6f); i < n; i++) {
        const float x = -L * .5f + i * .6f;
        m.st = i % 2 ? Y : K;
        m.quad({x, .1f, .06f}, {x + .6f, .1f, .06f}, {x + .85f, .42f, .06f}, {x + .25f, .42f, .06f});
      }
      m.st = K;
      m.bbox({-1.05f, .45f, 0}, {1.05f, 1.4f, .1f}, 0);
      m.st = Y;
      m.bbox({-1, .5f, .1f}, {1, 1.35f, .115f}, 0);
      shopName(m, high.c_str(), 0, 0, .92f, .13f, 1.8f, .62f, 0x18181a, .1f);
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
      for (float left = 30; left > 0;) {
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
      const float w = under->hw + 1.6f;
      const Finish M = S(0x8a9094, M_METAL, .5f, 0, .4f);
      for (float e : {-1.f, 1.f}) {
        lump(X, {-.1f, -.4f, e * w - .1f}, {.1f, 4.6f, e * w + .1f}, M);
        if (fine) solid(SOL_BOX, xform(X, {0, 0, e * w}), {.1f, 0, .1f}, atan2f(d.z, d.x), g.y - .4f, g.y + 4.6f, g.y + 4.6f, SF_METAL, true);
      }
      lump(X, {-.08f, 4.4f, -w}, {.08f, 4.6f, w}, M, 0);
      for (float z = -under->hw + .4f; z < under->hw; z += .8f) {
        lump(X, {-.01f, 3.6f, z - .01f}, {.01f, 4.4f, z + .01f}, M, 0);
        for (int k = 0; k < 3; k++) lump(X, {-.04f, r.room + .06f + k * .22f, z - .3f}, {.04f, r.room + .28f + k * .22f, z + .3f}, k % 2 ? K : Y, 0);
      }
      MB m = on(X, {.09f, 4.55f, 0}, {1, 0, 0});
      m.st = Y;
      m.bbox({-1.7f, 0, 0}, {1.7f, .8f, .05f}, 0);
      shopName(m, ("LOW BRIDGE " + high).c_str(), 0, 0, .4f, .07f, 3.1f, .5f, 0x18181a, .1f);
    }
  }
  // Crossbuck, lights and a raised gate on the right of both ways to it.
  void townRailCross(const mat4 &X, const TownThing &q, bool fine) {
    for (float s : {-1.f, 1.f}) {
      const mat4 Y = X * mAt({s * (q.len * .5f + 4.6f), 0, -s * (q.hw + .9f)}, s > 0 ? 0 : PI);  // +x: to those who arrive
      if (const vec3 p = xform(Y, {0, 0, 0}); Town::low(gTown.at(p.x, p.z))) continue;  // another road runs there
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
      if (q.hw > 3.2f) {  // the gate stands up
        const float l = std::min(q.hw, 7.f);
        for (int i = 0, n = (int)(l / .8f); i < n; i++) lump(Y, {-.06f, 1.2f + i * .8f, .16f}, {-.01f, 1.2f + (i + 1) * .8f, .28f}, i % 2 ? R : W, 0);
      }
      if (fine) lumpSolid(Y, {-.3f, 0, -.25f}, {.12f, 4, .25f}, SF_METAL);
    }
  }
