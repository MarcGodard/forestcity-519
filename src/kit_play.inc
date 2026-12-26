  // ---- playgrounds and skate parks. What stands where was worked out by tools/city_play.py: "set" in the text of the thing lists it, nine numbers each:
  //      kind, x, z, degrees, and five of its own. Kinds as numbered there. Everything stands on ground the bake has made level, at the height of the curb.
  enum PlayKind {
    PK_FRAME = 1, PK_SWING, PK_RIDER, PK_SPINNER, PK_DOME, PK_NET, PK_BEAM, PK_SLIDE, PK_BENCH, PK_BIN, PK_MONKEY, PK_SEESAW, PK_HOUSE, PK_SPLASH,
    PK_BANK = 20, PK_QUARTER, PK_LEDGE, PK_BAR, PK_STAIRS, PK_DECK, PK_ROOF, PK_DISC, PK_ARC, PK_HUBBA, PK_RAMP
  };
  struct PlayHue {
    unsigned post, slide, roof, trim;
  };
  static vec3 faded(unsigned h) {  // by the sun
    const vec3 c = rgb(h);
    const float l = c.x * .3f + c.y * .59f + c.z * .11f;
    return (vec3{l, l, l} * .26f + c * .74f) * .82f;
  }
  static const PlayHue &playHue(int i) {  // coated steel and moulded plastic, some summers old
    static const PlayHue h[] = {{0x34486a, 0x2f7f8a, 0x2f6f7c, 0xb9a878}, {0x39563f, 0x3f7a48, 0x50603c, 0xb7a57c}, {0x5c4a38, 0x3c6650, 0x3c5c46, 0xa88a58},
                                {0x6e322e, 0xb09868, 0x74352f, 0xb8ab8c}, {0x55595c, 0x3a5e92, 0x37547e, 0xb0793a}, {0x2c3d5c, 0xa85a34, 0x2f466c, 0xa6a89e}};
    return h[(unsigned)i % 6];
  }
  // ---- the soft ground of a pit: townLand() asks for each corner of sand ----
  struct Pit {
    std::vector<vec2> p;
    Finish f;
    bool wood = false;  // colours the floor of a wood, not a pit of its own
  };
  static Finish softly(const TownLook &k, const char *key) {
    static const std::pair<const char *, Finish> f[] = {
        {"sand", S(0x9c8d74, M_GRASS, .95f, 0, .6f)}, {"gravel", S(0x9a968c, M_GRASS, .95f, 0, .9f)}, {"rubber", S(0x4f4a48, M_GRASS, .9f, 0, .5f)},
        {"earth", S(0x5f503c, M_GRASS, .95f, 0, .4f)}, {"litter", S(0x574934, M_GRASS, .95f, 0, .7f)}, {"mulch", S(0x4c3828, M_GRASS, .97f, 0, 1)}, {"dirt", S(0x73644e, M_GRASS, .95f, 0, .5f)}, {"oldcourt", S(0x566058, M_PLAIN, .95f)}, {"grit", S(0x6c6860, M_GRASS, .95f, 0, .9f)}};
    for (auto &q : f)
      if (k.is(key, q.first)) return q.second;
    return f[3].second;
  }
  static std::vector<vec2> playLine(const TownLook &k, const char *key) {
    const auto n = k.nums(key);
    std::vector<vec2> o;
    for (size_t i = 0; i + 1 < n.size(); i += 2) o.push_back({n[i], n[i + 1]});
    return o;
  }
  static std::vector<Pit> playPits(const TownTile &t) {
    std::vector<Pit> o;
    for (auto &q : gTown.thing) {
      if (q.p.x < t.x0 - Town::T || q.p.y < t.z0 - Town::T || q.p.x > t.x0 + 2 * Town::T || q.p.y > t.z0 + 2 * Town::T) continue;
      const TownLook &k = gTown.looks[q.look];
      if (k.is("type", "ground")) o.push_back({playLine(k, "p"), softly(k, "soft"), k.num("wood", 0) > 0});  // may be as large as a parking lot
      if (q.p.x < t.x0 - 40 || q.p.y < t.z0 - 40 || q.p.x > t.x0 + Town::T + 40 || q.p.y > t.z0 + Town::T + 40) continue;
      if (!k.is("type", "playground") || k.has("wet")) continue;
      const unsigned chips[] = {0x7d6047, 0x6e543e, 0x7c6a56};
      o.push_back({playLine(k, "pit"), k.is("soft", "sand") ? S(0x9c8d74, M_GRASS, .95f, 0, .6f) : k.is("soft", "gravel") ? S(0x9a968c, M_GRASS, .95f, 0, .9f) : k.is("soft", "rubber") ? S(0x4f4a48, M_GRASS, .9f, 0, .5f) : S(chips[abs((int)q.p.x) % 3], M_GRASS, .97f, 0, 1)});
    }
    return o;
  }
  static bool inSoft(const Pit &q, vec2 v) {
    bool in = false;
    for (size_t i = 0, j = q.p.size() - 1; i < q.p.size(); j = i++) {
      const vec2 a = q.p[i], b = q.p[j], e = b - a;
      if (len(v - a - e * clampf(dot(v - a, e) / std::max(.001f, dot(e, e)), 0, 1)) < .12f) return true;  // its corners are the pit's own
      if ((a.y > v.y) != (b.y > v.y) && v.x < (b.x - a.x) * (v.y - a.y) / (b.y - a.y) + a.x) in = !in;
    }
    return in;
  }
  static void sheet2(MB &m, vec3 a, vec3 b, vec3 c, vec3 d) { m.quad(a, b, c, d), m.quad(d, c, b, a); }  // thin: seen from both sides
  // Highest thing put here since a mark: what a ledge on a deck stands on.
  float playFoot(const Mark &from, float x, float z) const {
    float y = CURB, u, v;
    for (size_t i = from.s; i < sol.size(); i++)
      if (sol[i].surf == SF_CONCRETE && sol[i].t == SOL_BOX && sol[i].hx > .9f && sol[i].hz > .9f && sol[i].local(x, z, u, v)) y = std::max(y, sol[i].yb);
    return y;
  }
  void playBox(const mat4 &X, vec3 lo, vec3 hi, int surf, bool thin = true) {  // solid in the frame of X
    const vec3 c = xform(X, (lo + hi) * .5f);
    solid(SOL_BOX, {c.x, 0, c.z}, (hi - lo) * .5f, atan2f(X.m[2], X.m[0]), X.m[13] + lo.y, X.m[13] + hi.y, X.m[13] + hi.y, surf, thin);
  }
  // A kerb of concrete or timber along a line, its two upper edges to be ground.
  void playKerb(const std::vector<vec2> &p, bool wood, bool fine) {
    if (p.size() < 2) return;
    const float h = wood ? .22f : .27f, hw = wood ? .1f : .14f, y = CURB + h;
    const bool shut = len(p.front() - p.back()) < .05f;
    const size_t n = p.size();
    std::vector<vec3> side[2];
    for (size_t i = 0; i < n; i++) {
      const vec2 a = norm(i ? p[i] - p[i - 1] : shut ? p[0] - p[n - 2] : p[1] - p[0]), b = norm(i + 1 < n ? p[i + 1] - p[i] : shut ? p[1] - p[0] : p[n - 1] - p[n - 2]), d = norm(a + b);
      const float w = hw / std::max(.5f, dot(a, d));
      side[0].push_back({p[i].x - d.y * w, y, p[i].y + d.x * w}), side[1].push_back({p[i].x + d.y * w, y, p[i].y - d.x * w});
    }
    MB m = mb();
    m.st = wood ? S(0x7a6248, M_WOOD, .9f) : S(0x938e83, M_PLAIN, .9f);
    const vec3 g{0, h + .06f, 0};
    for (size_t i = 0; i + 1 < n; i++) {
      const vec3 a = side[1][i], b = side[1][i + 1], c = side[0][i + 1], d = side[0][i];
      m.quad(d, c, b, a);
      if (!fine) continue;
      sheet2(m, a - g, b - g, b, a), sheet2(m, c - g, d - g, d, c);
      if (!shut && !i) sheet2(m, a - g, d - g, d, a);
      if (!shut && i + 2 == n) sheet2(m, b - g, c - g, c, b);
      const vec2 e = p[i + 1] - p[i], q = (p[i] + p[i + 1]) * .5f;
      solid(SOL_BOX, {q.x, 0, q.y}, {len(e) * .5f, 0, hw}, atan2f(e.y, e.x), 0, y, y, wood ? SF_WOOD : SF_CONCRETE, true);
    }
    if (fine)
      for (auto &s : side) {
        if (shut) s.pop_back();
        rail(s, wood ? SF_WOOD : SF_CONCRETE, "Playground Curb", shut);
      }
  }
  // ---- posts and platforms. x: down the main slide, which ends on the concrete that leads in; s: 1, or -1 for its mirror image ----
  void playFrame(const mat4 &X, int size, float s, int seed, const PlayHue &c, bool fine) {
    MB m = mb();
    m.X = X;
    const int seg = fine ? 9 : 4;
    const Finish post = S(faded(c.post), M_PLAIN, .46f), slide = S(faded(c.slide), M_PLAIN, .46f), roof = S(faded(c.roof), M_PLAIN, .55f), trim = S(faded(c.trim), M_PLAIN, .55f), deckF = S(0x57534d, M_PLAIN, .8f), bar = S(faded(c.post), M_METAL, .5f, 0, .2f);
    const auto P = [&](float x, float y, float z) { return vec3{x, y, z * s}; };
    const auto pole = [&](vec3 a, vec3 b, float r, Finish f) {
      m.st = f;
      m.cyl(a, b, r, r, seg, false);
    };
    const auto legs = [&](float x, float z, float h) {
      for (float i : {-.6f, .6f})
        for (float j : {-.6f, .6f}) {
          pole(P(x + i, -.4f, z + j), P(x + i, h, z + j), .055f, post);
          if (!fine) continue;
          m.ball(P(x + i, h, z + j), {.055f, .03f, .055f}, 9, 4);
          playBox(X, P(x + i, 0, z + j) - vec3{.05f, 0, .05f}, P(x + i, h, z + j) + vec3{.05f, 0, .05f}, SF_METAL);
        }
    };
    const auto deck = [&](float x, float z, float h, float hx = .6f) {
      m.st = deckF;
      m.box(P(x, h - .035f, z), {hx, .035f, .6f});
      if (fine) playBox(X, P(x, h - .1f, z) - vec3{hx + .01f, 0, .6f}, P(x, h, z) + vec3{hx + .01f, 0, .6f}, SF_METAL);  // a finger's breadth into the slide: no seam to fall through
    };
    // A side of a deck closed off: a plastic panel, or bars.
    const auto guard = [&](vec2 a, vec2 b, float h, int kind) {
      const vec3 A = P(a.x, h, a.y), B = P(b.x, h, b.y), d = norm(B - A), n = norm(cross(d, vec3{0, 1, 0}));
      if (kind == 0) {
        m.st = (seed + (int)(a.x * 5)) % 3 ? slide : trim;
        const vec3 lo = A + d * .07f + vec3{0, .09f, 0}, hi = B - d * .07f + vec3{0, .09f, 0}, up{0, .74f, 0}, t = n * .012f;
        sheet2(m, lo + t, hi + t, hi + up + t, lo + up + t);
      } else if (fine) {
        for (float y : {.1f, .88f}) pole(A + vec3{0, y, 0}, B + vec3{0, y, 0}, .017f, bar);
        const int k = (int)(len(B - A) / .11f);
        for (int i = 1; i < k; i++) {
          const vec3 q = lerp(A, B, (float)i / k);
          m.st = bar;
          m.cyl(q + vec3{0, .1f, 0}, q + vec3{0, .88f, 0}, .009f, .009f, 5, false);
        }
      } else {
        m.st = bar;
        m.box((A + B) * .5f + vec3{0, .88f, 0}, {fabsf(B.x - A.x) * .5f + .02f, .03f, fabsf(B.z - A.z) * .5f + .02f});
      }
      if (fine) {
        const vec3 lo{std::min(A.x, B.x) - .03f, h, std::min(A.z, B.z) - .03f}, hi{std::max(A.x, B.x) + .03f, h + .9f, std::max(A.z, B.z) + .03f};
        playBox(X, lo, hi, SF_METAL);
      }
    };
    const auto cap = [&](float x, float z, float y) {  // roof of four slopes
      const float e = .84f, r = .58f;
      m.st = roof;
      const vec3 t = P(x, y + r, z);
      const vec2 k[] = {{-e, -e}, {e, -e}, {e, e}, {-e, e}};
      for (int i = 0; i < 4; i++) {
        const vec2 a = k[i], b = k[(i + 1) % 4];
        const vec3 A = P(x + a.x, y, z + a.y), B = P(x + b.x, y, z + b.y), A2 = lerp(A, t, .82f) + vec3{0, .05f, 0}, B2 = lerp(B, t, .82f) + vec3{0, .05f, 0};
        sheet2(m, A, B, B2, A2);
        if (!fine) continue;
        sheet2(m, A - vec3{0, .07f, 0}, B - vec3{0, .07f, 0}, B, A);
      }
      m.box(P(x, y + r * .82f + .05f, z), {.16f, .035f, .16f});
    };
    const auto ladder = [&](vec3 a, vec3 b, vec3 w, float half) {  // a: its foot, b: the edge of the deck; bowed outwards
      vec3 last[2];
      const int n = 6;
      for (int i = 0; i <= n; i++) {
        const float t = (float)i / n;
        const vec3 q = lerp(a, b, t) + vec3{0, .22f * sinf(PI * t), 0} + norm(flat(a - b)) * (.12f * sinf(PI * t));
        for (int e = 0; e < 2; e++) {
          const vec3 r = q + w * (e ? half : -half);
          if (i) pole(last[e], r, .02f, trim);
          last[e] = r;
        }
        if (fine && i && i < n) pole(q - w * half, q + w * half, .016f, trim);
      }
    };
    // ---- the main tower and its slide: two chutes side by side, wide enough for a board ----
    const float h = size == 1 ? 1.2f : 1.5f, run = h * 1.9f, top = size == 1 ? 3.0f : 2.55f;
    legs(0, 0, top), deck(0, 0, h);
    const float hw = .5f, x0 = .6f, x1 = x0 + run;
    m.st = slide;
    const auto at = [&](float u, float z, float up) {  // on the bed: straight, with a soft start and end
      return P(lerp(x0, x1 + .06f, u), std::max(.03f, h * (1 - u)) + .012f + up, z);
    };
    const int n = fine ? 10 : 3;
    for (int i = 0; i < n; i++) {
      const float a = (float)i / n, b = (i + 1.f) / n;
      sheet2(m, at(a, hw, 0), at(b, hw, 0), at(b, -hw, 0), at(a, -hw, 0));
      for (float z : {-hw, hw}) {
        const float o = z < 0 ? -.05f : .05f;
        sheet2(m, at(a, z, 0), at(b, z, 0), at(b, z + o, .15f), at(a, z + o, .15f));
        if (fine) sheet2(m, at(a, z + o, .15f), at(b, z + o, .15f), at(b, z + o * 1.7f, .13f), at(a, z + o * 1.7f, .13f));
      }
      if (fine) sheet2(m, at(a, 0, 0), at(b, 0, 0), at(b, 0, .02f), at(a, 0, .02f));  // where the two meet
    }
    if (fine) {
      const vec3 q = xform(X, P(x0 + run * .5f, 0, 0));
      solid(SOL_WEDGE, {q.x, 0, q.z}, {run * .5f, 0, hw}, atan2f(X.m[2], X.m[0]) + PI, CURB - .1f, CURB + .015f, CURB + h, SF_METAL, true);
      for (float z : {-.55f, .55f}) pole(P(.62f, h, z), P(.62f, h + .95f, z), .02f, bar);
      pole(P(.62f, h + .95f, -.55f), P(.62f, h + .95f, .55f), .02f, bar);
      for (float z : {-.4f, .4f}) pole(P(x0 + run * .55f, 0, z), P(x0 + run * .55f, h * .45f, z), .024f, bar);
    }
    if (size == 1) {
      cap(0, 0, top);
      ladder(P(-1.75f, 0, 0), P(-.6f, h, 0), {0, 0, 1}, .28f);
      guard({-.6f, -.6f}, {.6f, -.6f}, h, 0);
      if (fine) {
        pole(P(-.1f, -.3f, 1.35f), P(-.1f, 2.7f, 1.35f), .022f, trim);  // to slide down
        pole(P(-.1f, 2.7f, 1.35f), P(-.1f, 2.7f, .6f), .022f, trim);
        for (float x : {-.6f, .25f}) pole(P(x, h + .1f, .6f), P(x + .35f, h + .1f, .6f), .017f, bar), pole(P(x, h + .88f, .6f), P(x + .35f, h + .88f, .6f), .017f, bar);
      }
      return;
    }
    // ---- a step down to a second deck, a bridge, a third with a roof and a spiral slide ----
    const float hb = 1.2f, xc = -3.6f;
    guard({-.6f, -.6f}, {.6f, -.6f}, h, 0), guard({-.6f, .6f}, {.6f, .6f}, h, 1);
    for (float z : {-.6f, .6f}) {
      pole(P(-1.8f, -.4f, z), P(-1.8f, 2.3f, z), .055f, post);
      if (fine) playBox(X, P(-1.8f, 0, z) - vec3{.05f, 0, .05f}, P(-1.8f, 2.3f, z) + vec3{.05f, 0, .05f}, SF_METAL);
    }
    deck(-1.2f, 0, hb), guard({-1.8f, .6f}, {-.6f, .6f}, hb, 0);
    m.st = deckF;
    m.box(P(-.6f, h - .17f, 0), {.02f, .13f, .6f});
    // steps up to it
    for (int i = 0; i < 6; i++) {
      m.st = deckF;
      const float y = hb * (i + 1) / 7, z = -.6f - 1.5f * (1 - (i + 1) / 7.f);
      m.box(P(-1.2f, y, z), {.42f, .02f, .13f});
    }
    for (float x : {-1.64f, -.76f}) {
      pole(P(x, .02f, -2.1f), P(x, hb, -.6f), .03f, bar);
      pole(P(x, .85f, -2.1f), P(x, hb + .85f, -.6f), .02f, bar);
      pole(P(x, 0, -2.1f), P(x, .85f, -2.1f), .02f, bar);
    }
    if (fine) {
      const vec3 q = xform(X, P(-1.2f, 0, -1.35f));
      solid(SOL_WEDGE, {q.x, 0, q.z}, {.75f, 0, .42f}, atan2f(X.m[2], X.m[0]) + PI / 2 * s, CURB - .1f, CURB, CURB + hb, SF_METAL, true);
    }
    const int planks = fine ? 9 : 3;  // the bridge sags a little
    for (int i = 0; i < planks; i++) {
      const float t = (i + .5f) / planks, x = lerp(-1.8f, -3.0f, t), y = lerp(hb, h, t) - .06f * sinf(PI * t);
      m.st = trim;
      m.box(P(x, y - .025f, 0), {.6f / planks - .008f, .025f, .5f});
    }
    if (fine) {
      const vec3 q = xform(X, P(-2.4f, 0, 0));
      solid(SOL_WEDGE, {q.x, 0, q.z}, {.6f, 0, .5f}, atan2f(X.m[2], X.m[0]) + PI, CURB + hb - .12f, CURB + hb, CURB + h, SF_METAL, true);
    }
    for (float z : {-.55f, .55f}) {
      pole(P(-1.8f, hb + .85f, z), P(-3.0f, h + .85f, z), .02f, bar);
      if (fine) {
        for (int i = 1; i < 9; i++) {
          const float t = i / 9.f, x = lerp(-1.8f, -3.0f, t);
          pole(P(x, lerp(hb, h, t), z), P(x, lerp(hb, h, t) + .85f, z), .009f, bar);
        }
        playBox(X, P(-2.4f, hb, z) - vec3{.6f, 0, .02f}, P(-2.4f, hb + 1.1f, z) + vec3{.6f, 0, .02f}, SF_METAL);
      }
    }
    legs(xc, 0, 3.35f), deck(xc, 0, h), cap(xc, 0, 3.35f);
    ladder(P(-5.7f, 0, 0), P(-4.2f, h, 0), {0, 0, 1}, .3f);
    {  // round once and a quarter, a closed tube
      const float R = .74f, r = fine ? .39f : .4f;
      const int k = fine ? 18 : 6, sg = fine ? 11 : 6;
      const auto c3 = [&](float u) {
        if (u < .1f) return P(xc, h + .41f - u * .3f, .55f + u * 5);
        const float t = (u - .1f) / .9f, a = t * TAU * 1.2f;
        return P(xc + R - R * cosf(a), lerp(h + .38f, .46f, t), 1.05f + R * sinf(a));
      };
      std::vector<vec3> ring, prev;
      for (int i = 0; i <= k; i++) {
        const float u = (float)i / k;
        const vec3 q = c3(u), d = norm(c3(std::min(1.f, u + .01f)) - c3(std::max(0.f, u - .01f))), w = norm(cross(d, vec3{0, 1, 0})), v = cross(w, d);
        ring.clear();
        for (int j = 0; j < sg; j++) ring.push_back(q + (w * cosf(TAU * j / sg) + v * sinf(TAU * j / sg)) * r);
        for (int j = 0; j < sg && i; j++) {
          const int e = (j + 1) % sg;
          m.st = slide;
          m.quad(prev[e], prev[j], ring[j], ring[e]), m.quad(ring[e], ring[j], prev[j], prev[e]);
        }
        if (fine && i && i % 4 == 0) {  // flanges where its pieces are bolted
          m.st = S(faded(c.slide) * .8f, M_PLAIN, .5f);
          m.cyl(q - d * .02f, q + d * .02f, r + .03f, r + .03f, sg, false);
        }
        prev = ring;
      }
      pole(P(xc + R, -.3f, 1.05f), P(xc + R, 1.9f, 1.05f), .055f, post);
      for (float a : {.35f, .8f}) pole(P(xc + R, h * (1.1f - a), 1.05f), c3(.1f + a * .9f) - vec3{0, .3f, 0}, .025f, bar);
      if (fine) {
        const vec3 q = xform(X, P(xc + R, 0, 1.05f));
        solid(SOL_CYL, {q.x, 0, q.z}, {1.05f, 0, 1.05f}, 0, CURB, CURB + 1.7f, CURB + 1.7f, SF_METAL, true);
      }
    }
    if (size == 2) {
      guard({xc - .6f, -.6f}, {xc + .6f, -.6f}, h, 1);
      return;
    }
    // ---- and a high one on the other side, with bars to swing along from it ----
    const float zd = -2.4f, hd = 1.8f;
    legs(xc, zd, 3.75f), deck(xc, zd, hd), cap(xc, zd, 3.75f);
    for (int i = 0; i < planks; i++) {
      const float t = (i + .5f) / planks;
      m.st = trim;
      m.box(P(xc, lerp(h, hd, t) - .025f, lerp(-.6f, -1.8f, t)), {.5f, .025f, .6f / planks - .008f});
    }
    if (fine) {
      const vec3 q = xform(X, P(xc, 0, -1.2f));
      solid(SOL_WEDGE, {q.x, 0, q.z}, {.6f, 0, .5f}, atan2f(X.m[2], X.m[0]) - PI / 2 * s, CURB + h - .12f, CURB + h, CURB + hd, SF_METAL, true);
    }
    for (float x : {xc - .55f, xc + .55f}) {
      pole(P(x, h + .85f, -.6f), P(x, hd + .85f, -1.8f), .02f, bar);
      if (fine)
        for (int i = 1; i < 9; i++) pole(P(x, lerp(h, hd, i / 9.f), -.6f - 1.2f * i / 9), P(x, lerp(h, hd, i / 9.f) + .85f, -.6f - 1.2f * i / 9), .009f, bar);
    }
    guard({xc - .6f, zd - .6f}, {xc - .6f, zd + .6f}, hd, 0);
    m.st = S(0x8d8272, M_PLAIN, .9f);  // a climbing wall with holds
    sheet2(m, P(xc - .55f, 0, zd - 1.5f), P(xc + .55f, 0, zd - 1.5f), P(xc + .55f, hd, zd - .62f), P(xc - .55f, hd, zd - .62f));
    if (fine) {
      Rng r(seed + 5);
      for (int i = 0; i < 16; i++) {
        const float t = (i / 2 + .6f) / 8.6f;
        m.st = i % 3 ? slide : trim;
        m.ball(P(xc - .38f + (i & 1) * .5f + r.r(0, .25f), hd * t, zd - 1.5f + .88f * t - .02f), {.06f, .045f, .045f}, 7, 4);
      }
      playBox(X, P(xc, 0, zd - 1.0f) - vec3{.55f, 0, .3f}, P(xc, hd - .3f, zd - 1.0f) + vec3{.55f, 0, .3f}, SF_WOOD);
    }
    for (float z : {zd - .42f, zd + .42f}) pole(P(xc + .6f, 2.35f, z), P(-.45f, 2.35f, z), .028f, bar), pole(P(-.45f, -.3f, z), P(-.45f, 2.35f, z), .05f, post);
    for (int i = 0, k = fine ? 8 : 3; i < k; i++) pole(P(lerp(xc + .85f, -.6f, i / (k - 1.f)), 2.33f, zd - .42f), P(lerp(xc + .85f, -.6f, i / (k - 1.f)), 2.33f, zd + .42f), .016f, trim);
    if (fine)
      for (float z : {zd - .42f, zd + .42f}) playBox(X, P(-.45f, 0, z) - vec3{.05f, 0, .05f}, P(-.45f, 2.35f, z) + vec3{.05f, 0, .05f}, SF_METAL);
  }
  static constexpr float SWING_H = 2.38f, SWING_BAY = 3.1f;
  // Seats of a swing set in its frame: z along the beam. They are drawn where they hang by Swings, play.h.
  static float swingSeat(int bays, int i) { return (i / 2 - (bays - 1) * .5f) * SWING_BAY + (i & 1 ? .68f : -.68f); }
  // One chain-hung seat, b set to the frame, a: how far it is swung out.
  static void swingHang(MB &b, float z, float a, bool bucket, bool fine) {
    const float L = bucket ? 1.72f : 1.86f, sa = sinf(a), ca = cosf(a);
    const auto at = [&](float along, float down, float side) { return vec3{sa * down + ca * along, SWING_H - ca * down + sa * along, z + side}; };
    b.st = S(0x9a9c9c, M_METAL, .5f, 0, .5f);
    for (float e : {-.25f, .25f}) b.cyl(at(0, .03f, e), at(0, L - (bucket ? .2f : .04f), e * .92f), .008f, .008f, fine ? 5 : 3, false);
    b.st = S(0x1f2022, M_PLAIN, .75f);
    if (bucket) {
      sheet2(b, at(-.13f, L, -.15f), at(.13f, L, -.15f), at(.13f, L, .15f), at(-.13f, L, .15f));
      for (float e : {-1.f, 1.f}) {
        sheet2(b, at(-.13f, L, .15f * e), at(.13f, L, .15f * e), at(.15f, L - .22f, .23f * e), at(-.15f, L - .22f, .23f * e));
        sheet2(b, at(.14f * e, L - .11f, -.19f), at(.14f * e, L - .11f, .19f), at(.15f * e, L - .22f, .23f), at(.15f * e, L - .22f, -.23f));
      }
      return;
    }
    for (int i = 0; i < 4; i++) {  // a strap of rubber hangs in a bow
      const float p = -.23f + .115f * i, q = p + .115f, up = .16f * p * p / .053f, uq = .16f * q * q / .053f;
      sheet2(b, at(-.07f, L - up * .4f, p), at(-.07f, L - uq * .4f, q), at(.07f, L - uq * .4f, q), at(.07f, L - up * .4f, p));
    }
  }
  void playSwing(const mat4 &X, int bays, const PlayHue &c, bool fine) {
    MB m = mb();
    m.X = X;
    const float half = bays * SWING_BAY * .5f;
    const Finish f = S(faded(c.post), M_PLAIN, .48f);
    m.st = f;
    m.cyl({0, SWING_H + .03f, -half - .1f}, {0, SWING_H + .03f, half + .1f}, .044f, .044f, fine ? 9 : 4);
    for (int i = 0; i <= bays; i++) {
      const float z = -half + i * SWING_BAY;
      for (float x : {-.92f, .92f}) {
        m.st = f;
        m.cyl({x, -.35f, z}, {0, SWING_H + .03f, z}, .036f, .036f, fine ? 8 : 4, false);
        if (fine) playBox(X, {x * .8f - .07f, 0, z - .05f}, {x * .8f + .07f, 1.6f, z + .05f}, SF_METAL);
      }
    }
  }
  void playThing(const mat4 &X, int kind, const float *v, const PlayHue &c, bool fine) {  // the small ones
    MB m = mb();
    m.X = X;
    const int sg = fine ? 9 : 4;
    const Finish post = S(faded(c.post), M_PLAIN, .48f), slide = S(faded(c.slide), M_PLAIN, .48f), trim = S(faded(c.trim), M_PLAIN, .55f), steel = S(0x9a9ea0, M_METAL, .45f, 0, .4f), rope = S(0x3a3c40, M_PLAIN, .9f);
    const auto pole = [&](vec3 a, vec3 b, float r, Finish f) {
      m.st = f;
      m.cyl(a, b, r, r, sg, false);
    };
    if (kind == PK_RIDER) {  // on a coil: a horse, a car or a bee, all of flat plastic boards
      static const unsigned col[] = {0x9a3c30, 0x37648a, 0xb48a34, 0x4a7a48, 0x7a5a86, 0xa66a34};
      const unsigned b = col[(unsigned)((int)v[0] + (int)v[1] * 2) % 6];
      m.st = steel;
      vec3 last{.09f, 0, 0};
      for (int i = 1, n = fine ? 40 : 6; i <= n; i++) {
        const float a = TAU * 5 * i / n;
        const vec3 q{.09f * cosf(a), .4f * i / n, .09f * sinf(a)};
        m.cyl(last, q, .012f, .012f, fine ? 5 : 3, false);
        last = q;
      }
      m.st = S(faded(b), M_PLAIN, .5f);
      m.box({0, .52f, 0}, {.36f, .13f, .018f}), m.box({.3f, .74f, 0}, {.13f, .14f, .018f}), m.box({.4f, .8f, 0}, {.1f, .06f, .018f}), m.box({-.34f, .64f, 0}, {.04f, .1f, .018f});
      m.st = S(0x2a2c2e, M_PLAIN, .6f);
      m.box({-.06f, .66f, 0}, {.17f, .015f, .12f});
      pole({.2f, .8f, -.17f}, {.2f, .8f, .17f}, .014f, steel), pole({.12f, .43f, -.2f}, {.12f, .43f, .2f}, .014f, steel);
      if (fine) playBox(X, {-.35f, 0, -.12f}, {.4f, .7f, .12f}, SF_METAL);
    } else if (kind == PK_SPINNER) {
      m.st = S(0x6a6258, M_PLAIN, .8f);
      m.cyl({0, .1f, 0}, {0, .2f, 0}, 1.15f, 1.15f, fine ? 24 : 8);
      m.st = slide;
      m.cyl({0, .11f, 0}, {0, .21f, 0}, 1.18f, 1.18f, fine ? 24 : 8, false);
      for (int i = 0; i < 4; i++) {
        const vec3 d = yawDir(i * PI / 2 + .3f), o = d * 1.02f, w{-d.z * .22f, 0, d.x * .22f};
        pole(o - w + vec3{0, .2f, 0}, o - w + vec3{0, .85f, 0}, .018f, steel), pole(o + w + vec3{0, .2f, 0}, o + w + vec3{0, .85f, 0}, .018f, steel), pole(o - w + vec3{0, .85f, 0}, o + w + vec3{0, .85f, 0}, .018f, steel);
      }
      if (fine) {
        const vec3 q = xform(X, {0, 0, 0});
        solid(SOL_CYL, {q.x, 0, q.z}, {1.18f, 0, 1.18f}, 0, CURB, CURB + .21f, CURB + .21f, SF_METAL, true);
      }
    } else if (kind == PK_DOME) {
      const float R = 1.95f;
      const int n = 8;
      const auto at = [&](int j, int i) {
        const float e = j * .42f + .02f, a = TAU * (i + j * .5f) / n;
        return vec3{R * cosf(e) * cosf(a), R * .86f * sinf(e), R * cosf(e) * sinf(a)};
      };
      for (int j = 0; j < 4; j++)
        for (int i = 0; i < n; i++) {
          if (j) pole(at(j, i), at(j, i + 1), .018f, j & 1 ? trim : post);
          if (j < 3) pole(at(j, i), at(j + 1, i), .018f, post), pole(at(j, i), at(j + 1, i + n - 1), .018f, post);
        }
      if (fine)
        for (int k = 0; k < 2; k++) {
          const float r = k ? 1.05f : 1.6f, h = k ? 1.45f : .8f;
          const vec3 q = xform(X, {0, 0, 0});
          solid(SOL_CYL, {q.x, 0, q.z}, {r, 0, r}, 0, CURB, CURB + h, CURB + h, SF_METAL, true);
        }
    } else if (kind == PK_NET) {  // ropes from a mast to four feet
      const float H = 4.1f, R = 2.9f;
      pole({0, -.3f, 0}, {0, H, 0}, .07f, post);
      const int n = fine ? 9 : 4;
      const auto at = [&](int s_, float t) {
        const vec3 d = yawDir(s_ * PI / 2 + PI / 4);
        return d * (R * (1 - t)) + vec3{0, .1f + (H - .15f) * t, 0};
      };
      for (int s_ = 0; s_ < 4; s_++) {
        m.st = rope;
        m.cyl(at(s_, 0), at(s_, 1), .018f, .018f, fine ? 5 : 3, false);
        for (int i = 1; i < n; i++) m.cyl(at(s_, (float)i / n), at(s_ + 1, (float)i / n), .012f, .012f, fine ? 4 : 3, false);
        if (fine)
          for (float f : {.25f, .5f, .75f}) m.cyl(lerp(at(s_, 0), at(s_ + 1, 0), f) + vec3{0, H / n * .8f, 0}, at(s_, 1), .010f, .010f, 4, false);
        m.st = S(0x8a867c, M_PLAIN, .9f);
        m.cyl(at(s_, 0) - vec3{0, .3f, 0}, at(s_, 0) + vec3{0, .02f, 0}, .12f, .1f, sg);
      }
      if (fine) playBox(X, {-.08f, 0, -.08f}, {.08f, H, .08f}, SF_METAL);
    } else if (kind == PK_BEAM) {
      const vec3 p[] = {{-2.2f, .3f, -.6f}, {-.7f, .3f, .7f}, {.7f, .3f, -.6f}, {2.2f, .3f, .7f}};
      for (int i = 0; i < 3; i++) {
        const vec3 d = norm(p[i + 1] - p[i]), w = vec3{-d.z, 0, d.x} * .05f, y{0, .06f, 0};
        m.st = trim;
        const vec3 a = p[i], b = p[i + 1];
        m.quad(a + w, b + w, b - w, a - w), sheet2(m, a + w - y, b + w - y, b + w, a + w), sheet2(m, a - w - y, b - w - y, b - w, a - w);
        if (!fine) continue;
        const vec3 q = xform(X, (a + b) * .5f), e = xdir(X, b - a);
        solid(SOL_BOX, {q.x, 0, q.z}, {len(b - a) * .5f, 0, .05f}, atan2f(e.z, e.x), CURB, CURB + .3f, CURB + .3f, SF_METAL, true);
        rail({xform(X, a), xform(X, b)}, SF_METAL, "Balance Beam");
      }
      for (auto &q : p) pole({q.x, -.2f, q.z}, {q.x, .25f, q.z}, .045f, post);
    } else if (kind == PK_SLIDE) {
      const float h = 1.3f, x0 = -.7f, x1 = 1.9f;
      m.st = slide;
      const int n = fine ? 8 : 3;
      for (int i = 0; i < n; i++) {
        const auto at = [&](float u, float z, float y) { return vec3{lerp(x0, x1, u), std::max(.05f, h * (1 - u) + .1f * sinf(u * PI * 3) * u) + y, z}; };
        const float a = (float)i / n, b = (i + 1.f) / n;
        sheet2(m, at(a, .26f, 0), at(b, .26f, 0), at(b, -.26f, 0), at(a, -.26f, 0));
        for (float z : {-.26f, .26f}) sheet2(m, at(a, z, 0), at(b, z, 0), at(b, z * 1.2f, .14f), at(a, z * 1.2f, .14f));
      }
      m.st = post;
      m.box({-.9f, h - .02f, 0}, {.22f, .025f, .3f});
      for (float z : {-.28f, .28f}) {
        pole({-1.5f, 0, z}, {-1.05f, h, z}, .024f, post), pole({-1.05f, h, z}, {-1.0f, h + .75f, z}, .02f, post), pole({-1.0f, h + .75f, z}, {-.65f, h + .3f, z}, .02f, post);
        pole({-.7f, 0, z}, {-.7f, h, z}, .028f, post);
      }
      for (int i = 1; i < 5; i++) pole({-1.5f + .09f * i, h * i / 5, -.28f}, {-1.5f + .09f * i, h * i / 5, .28f}, .018f, trim);
      if (fine) {
        const vec3 q = xform(X, {(x0 + x1) * .5f, 0, 0});
        solid(SOL_WEDGE, {q.x, 0, q.z}, {(x1 - x0) * .5f, 0, .27f}, atan2f(X.m[2], X.m[0]) + PI, CURB - .1f, CURB + .02f, CURB + h, SF_METAL, true);
        playBox(X, {-1.12f, 0, -.3f}, {-.7f, h, .3f}, SF_METAL);
      }
    } else if (kind == PK_MONKEY) {
      for (float z : {-.42f, .42f}) {
        pole({-1.8f, 2.05f, z}, {1.8f, 2.05f, z}, .03f, post);
        for (float x : {-1.8f, 1.8f}) {
          pole({x, -.3f, z}, {x, 2.05f, z}, .045f, post);
          if (fine) playBox(X, {x - .05f, 0, z - .05f}, {x + .05f, 2.05f, z + .05f}, SF_METAL);
        }
      }
      for (int i = 0, k = fine ? 11 : 4; i < k; i++) pole({-1.65f + 3.3f * i / (k - 1), 2.05f, -.42f}, {-1.65f + 3.3f * i / (k - 1), 2.05f, .42f}, .016f, trim);
      for (float x : {-1.8f, 1.8f})
        for (float y : {.45f, .85f}) pole({x, y, -.42f}, {x, y, .42f}, .018f, trim);
    } else if (kind == PK_SEESAW) {
      const float a = .17f;
      pole({0, -.2f, 0}, {0, .5f, 0}, .06f, post);
      pole({-1.7f * cosf(a), .52f - 1.7f * sinf(a), 0}, {1.7f * cosf(a), .52f + 1.7f * sinf(a), 0}, .04f, trim);
      for (float e : {-1.f, 1.f}) {
        const vec3 q{e * 1.55f * cosf(a), .57f + e * 1.55f * sinf(a), 0};
        m.st = slide;
        m.box(q, {.17f, .02f, .13f});
        pole(q + vec3{-e * .27f, .28f, -.18f}, q + vec3{-e * .27f, .28f, .18f}, .014f, post), pole(q + vec3{-e * .27f, -.03f, 0}, q + vec3{-e * .27f, .28f, 0}, .014f, post);
      }
      if (fine) playBox(X, {-1.6f, 0, -.08f}, {1.6f, .5f, .08f}, SF_METAL);
    } else if (kind == PK_HOUSE) {
      for (float x : {-.75f, .75f})
        for (float z : {-.65f, .65f}) pole({x, -.2f, z}, {x, 1.55f, z}, .045f, post);
      m.st = slide;
      sheet2(m, {-.75f, .1f, -.65f}, {.75f, .1f, -.65f}, {.75f, .8f, -.65f}, {-.75f, .8f, -.65f});
      sheet2(m, {-.75f, .1f, -.65f}, {-.75f, .1f, .65f}, {-.75f, .8f, .65f}, {-.75f, .8f, -.65f});
      m.st = trim;
      sheet2(m, {.1f, .1f, .65f}, {.75f, .1f, .65f}, {.75f, .8f, .65f}, {.1f, .8f, .65f});
      m.box({0, .42f, -.42f}, {.6f, .02f, .16f});
      m.st = S(faded(c.roof), M_PLAIN, .55f);
      for (float e : {-1.f, 1.f}) sheet2(m, {-.95f, 1.5f, .85f * e}, {.95f, 1.5f, .85f * e}, {.95f, 2.05f, 0}, {-.95f, 2.05f, 0});
      if (fine) playBox(X, {-.8f, 0, -.7f}, {.8f, .85f, -.6f}, SF_WOOD), playBox(X, {-.8f, 0, -.6f}, {-.7f, .85f, .7f}, SF_WOOD), playBox(X, {.1f, 0, .6f}, {.8f, .85f, .7f}, SF_WOOD);
    } else if (kind == PK_SPLASH) {  // hoops and posts that spray in summer; dry
      const float R = std::min(v[0], 6.f);
      static const unsigned col[] = {0x6f93a4, 0x8fa88a, 0xb09a70};
      for (int i = 0; i < 3; i++) {
        const vec3 q = yawDir(i * 2.1f) * (R * .38f);
        m.st = S(col[i], M_PLAIN, .85f);
        m.cyl({q.x, -.05f, q.z}, {q.x, .012f, q.z}, R * (.5f - .07f * i), R * (.5f - .07f * i), fine ? 28 : 8);
      }
      if (!fine) return;
      for (int i = 0; i < 3; i++) {
        const vec3 o{0, 0, (i - 1) * 1.15f};
        vec3 last = o + vec3{-.95f, 0, 0};
        for (int k = 1; k <= 12; k++) {
          const float a = PI * k / 12;
          const vec3 q = o + vec3{-.95f * cosf(a), 1.95f * sinf(a), 0};
          pole(last, q, .035f, i & 1 ? trim : slide);
          last = q;
        }
        for (float x : {-.95f, .95f}) playBox(X, o + vec3{x - .05f, 0, -.05f}, o + vec3{x + .05f, 1.5f, .05f}, SF_METAL);
      }
      for (int i = 0; i < 2; i++) {
        const vec3 q{(i ? 1 : -1) * R * .55f, 0, (i ? -1 : 1) * R * .4f};
        pole(q, q + vec3{0, 2.3f, 0}, .055f, post);
        m.st = trim;
        m.ball(q + vec3{0, 2.38f, 0}, {.2f, .14f, .2f}, 12, 7);
        playBox(X, q - vec3{.06f, 0, .06f}, q + vec3{.06f, 2.3f, .06f}, SF_METAL);
      }
    }
  }
  // ---- concrete to skate. x is the way up of banks, the way down of stairs; v: length, width, height, platform behind, own ----
  static Finish skateStone(float shade = 1) { return S(rgb(0x979287) * shade, M_PLAIN, .55f); }  // below the roughness that snow lies on: swept, as its grip says
  void coping(vec3 a, vec3 b, const char *name, bool fine) {
    if (!fine) return;
    MB m = mb();
    m.st = S(0x8f8c86, M_METAL, .42f, 0, .6f);
    m.cyl(a - vec3{0, .018f, 0}, b - vec3{0, .018f, 0}, .026f, .026f, 8);
    rail({a + vec3{0, .008f, 0}, b + vec3{0, .008f, 0}}, SF_METAL, name);
  }
  void skateRise(const mat4 &X, bool round, bool ply, const float *v, const char *name, bool fine) {  // bank or quarter pipe with the platform behind it
    const float L = v[0] * .5f, W = v[1] * .5f, H = v[2], D = v[3], yaw = atan2f(X.m[2], X.m[0]), by = X.m[13];
    const vec3 q = xform(X, {0, 0, 0});
    const int surf = ply ? SF_WOOD : SF_CONCRETE, n = !round ? 1 : fine ? 14 : 4;
    MB m = mb();
    m.X = X;
    const Finish face = ply ? S(0xa58458, M_PLY, .55f) : skateStone(), flank = ply ? S(0x7c6244, M_WOOD, .8f) : skateStone(.9f);
    const float R = (4 * L * L + H * H) / (2 * H), am = round ? asinf(std::min(1.f, 2 * L / R)) : 0;
    const auto pr = [&](int i) { return round ? vec2{-L + R * sinf(am * i / n), R - R * cosf(am * i / n)} : vec2{-L + 2 * L * i / n, H * i / n}; };
    float run = 0;
    for (int i = 0; i < n; i++) {
      const vec2 a = pr(i), b = pr(i + 1);
      const float a0 = round ? am * i / n : atan2f(H, 2 * L), a1 = round ? am * (i + 1) / n : a0, r2 = run + len(b - a);
      m.st = face;
      const uint32_t k = m.vert({a.x, a.y + .004f, W}, {-sinf(a0), cosf(a0), 0}, {run, W});
      m.vert({b.x, b.y + .004f, W}, {-sinf(a1), cosf(a1), 0}, {r2, W}), m.vert({b.x, b.y + .004f, -W}, {-sinf(a1), cosf(a1), 0}, {r2, -W}), m.vert({a.x, a.y + .004f, -W}, {-sinf(a0), cosf(a0), 0}, {run, -W});
      m.tri(k, k + 1, k + 2), m.tri(k, k + 2, k + 3);
      run = r2;
      m.st = flank;
      for (float z : {-W, W}) sheet2(m, {a.x, -.06f, z}, {b.x, -.06f, z}, {b.x, b.y, z}, {a.x, a.y, z});
    }
    if (fine) solid(round ? SOL_QUARTER : SOL_WEDGE, {q.x, 0, q.z}, {L, 0, W}, yaw, by - .1f, by, by + H, surf);
    if (D > 0) {
      m.st = face;
      m.quad({L, H, W}, {L + D, H, W}, {L + D, H, -W}, {L, H, -W});
      m.st = flank;
      for (float z : {-W, W}) sheet2(m, {L, -.06f, z}, {L + D, -.06f, z}, {L + D, H, z}, {L, H, z});
      sheet2(m, {L + D, -.06f, W}, {L + D, -.06f, -W}, {L + D, H, -W}, {L + D, H, W});
      if (fine) playBox(X, {L - .01f, -.1f, -W}, {L + D, H, W}, surf, false);
      if (H > 1.15f) {  // nobody falls off the back
        m.st = S(0x2c2f31, M_METAL, .55f, 0, .2f);
        const float x = L + D - .06f;
        for (float y : {.55f, 1.05f}) m.cyl({x, H + y, -W + .05f}, {x, H + y, W - .05f}, .022f, .022f, fine ? 7 : 3, false);
        for (int i = 0, k = std::max(2, (int)(W * 2 / 1.6f)); i <= k; i++) m.cyl({x, H, lerp(-W + .05f, W - .05f, (float)i / k)}, {x, H + 1.05f, lerp(-W + .05f, W - .05f, (float)i / k)}, .022f, .022f, fine ? 7 : 3, false);
        if (fine) playBox(X, {x - .03f, H, -W}, {x + .03f, H + 1.05f, W}, SF_METAL);
      }
    } else if (v[4] == 0)
      sheet2(m, {L, -.06f, W}, {L, -.06f, -W}, {L, H, -W}, {L, H, W});
    if (fine && !ply && W > 1.6f) {  // painted over again and again
      const uint32_t h = (uint32_t)(fabsf(q.x) * 13 + fabsf(q.z) * 7);
      for (int i = 0, k = W > 4 ? 3 : 1; i < k; i++)
        if ((h >> i * 3) % 5) {
          const float w = std::min(1.9f, W * .8f), z = k == 1 ? -w * .5f : W - .5f - w - i * (2 * W - 1 - w) / (k - 1), u0 = .3f, u1 = .3f + std::min(.5f, w * .46f / std::max(.4f, sqrtf(4 * L * L + H * H)));
          const auto at = [&](float u) { return round ? vec3{-L + R * sinf(am * u), R - R * cosf(am * u) + .012f, z} : vec3{-L + 2 * L * u, H * u + .012f, z}; };
          decal(m, at(u0), {0, 0, w}, at(u1) - at(u0), tTags[(h + i * 3) & 7]);
        }
    }
    if (round || D > 0) coping(xform(X, {L, H, -W}), xform(X, {L, H, W}), name, fine);
  }
  void skateBox(const mat4 &X, float L, float W, float H, bool steel, const char *name, bool fine) {
    MB m = mb();
    m.X = X;
    m.st = skateStone(.95f);
    m.bbox({-L * .5f, -.06f, -W * .5f}, {L * .5f, H, W * .5f}, 4 | 8);
    m.st = skateStone(1.04f);
    m.quad({-L * .5f, H, W * .5f}, {L * .5f, H, W * .5f}, {L * .5f, H, -W * .5f}, {-L * .5f, H, -W * .5f});
    if (!fine) return;
    playBox(X, {-L * .5f, -.1f, -W * .5f}, {L * .5f, H, W * .5f}, SF_CONCRETE);
    for (float z : {-W * .5f, W * .5f}) {
      if (steel) {
        m.st = S(0x807d78, M_METAL, .45f, 0, .55f);
        m.bbox({-L * .5f - .003f, H - .045f, z - .004f}, {L * .5f + .003f, H + .003f, z + .004f}), m.bbox({-L * .5f, H - .003f, z > 0 ? z - .045f : z}, {L * .5f, H + .003f, z > 0 ? z : z + .045f});
      }
      rail({xform(X, {-L * .5f, H + .004f, z}), xform(X, {L * .5f, H + .004f, z})}, steel ? SF_METAL : SF_CONCRETE, name);
    }
  }
  void skateBar(const mat4 &X, float L, float H, float drop, const char *name, bool fine) {
    MB m = mb();
    m.X = X;
    m.st = S(0x3f4346, M_METAL, .4f, 0, .5f);
    const auto y = [&](float x) { return H - drop * (x / L + .5f); };
    const float r = .027f;
    m.cyl({-L * .5f, y(-L * .5f) - r, 0}, {L * .5f, y(L * .5f) - r, 0}, r, r, fine ? 10 : 4);
    for (int i = 0, n = std::max(1, (int)(L / 1.7f)); i <= n; i++) {
      const float x = lerp(-L * .5f + .12f, L * .5f - .12f, (float)i / n);
      m.cyl({x, drop > 0 ? y(x) - H : -.05f, 0}, {x, y(x) - r, 0}, .022f, .022f, fine ? 8 : 3, false);
      if (fine && drop <= 0) m.box({x, .004f, 0}, {.07f, .006f, .07f});
    }
    if (!fine) return;
    rail({xform(X, {-L * .5f, y(-L * .5f), 0}), xform(X, {L * .5f, y(L * .5f), 0})}, SF_METAL, name);
  }
  void skateStairs(const mat4 &X, float L, float W, float H, int n, bool fine) {
    MB m = mb();
    m.X = X;
    for (int i = 0; i < n; i++) {  // n risers, the last down to the ground
      const float x0 = -L * .5f + L * i / n, x1 = x0 + L / n, y = H * (n - 1 - i) / n;
      m.st = skateStone(i & 1 ? .97f : 1.02f);
      if (y > .01f) m.bbox({x0, -.06f, -W * .5f}, {x1, y, W * .5f}, 4 | 1);
      m.st = skateStone(.84f);
      m.quad({x0, y, W * .5f}, {x0, y, -W * .5f}, {x0, y + H / n, -W * .5f}, {x0, y + H / n, W * .5f});
      if (fine && y > .01f) playBox(X, {x0, -.1f, -W * .5f}, {x1, y, W * .5f}, SF_CONCRETE);
    }
  }
  void skateHubba(const mat4 &X, float L, float W, float H, const char *name, bool fine) {  // a ledge that goes down beside stairs
    const float up = .32f, h0 = H + up, h1 = up;
    MB m = mb();
    m.X = X;
    m.st = skateStone(.93f);
    for (float z : {-W * .5f, W * .5f}) sheet2(m, {-L * .5f, -.06f, z}, {L * .5f, -.06f, z}, {L * .5f, h1, z}, {-L * .5f, h0, z});
    for (float e : {-1.f, 1.f}) sheet2(m, {L * .5f * e, -.06f, W * .5f}, {L * .5f * e, -.06f, -W * .5f}, {L * .5f * e, e < 0 ? h0 : h1, -W * .5f}, {L * .5f * e, e < 0 ? h0 : h1, W * .5f});
    m.st = skateStone(1.05f);
    m.quad({-L * .5f, h0, W * .5f}, {L * .5f, h1, W * .5f}, {L * .5f, h1, -W * .5f}, {-L * .5f, h0, -W * .5f});
    if (!fine) return;
    const vec3 q = xform(X, {0, 0, 0});
    solid(SOL_WEDGE, {q.x, 0, q.z}, {L * .5f, 0, W * .5f}, atan2f(X.m[2], X.m[0]) + PI, X.m[13] - .1f, X.m[13] + h1, X.m[13] + h0, SF_CONCRETE, true);
    for (float z : {-W * .5f, W * .5f}) coping(xform(X, {-L * .5f, h0, z}), xform(X, {L * .5f, h1, z}), name, true);
  }
  void skateRoof(const mat4 &X, float L, float W, float H, const char *name, bool fine) {  // up one side and down the other
    float v[] = {L * .5f, W, H, 0, 1};
    skateRise(X * mTrans({-L * .25f, 0, 0}), false, false, v, name, fine);
    skateRise(X * mTrans({L * .25f, 0, 0}) * mQuat(qaxis({0, 1, 0}, PI)), false, false, v, name, fine);
  }
  // A bowl: transitions along a convex line of corners p, seen from above, floor level with the ground round it and the platform on a bank of earth.
  void skateBowl(const std::vector<float> &n, const char *name, bool fine) {
    if (n.size() < 5 + 8) return;
    const float H = n[0], T = n[1], D = n[2], B = n[3], R = (T * T + H * H) / (2 * H), am = asinf(std::min(1.f, T / R));
    const int open = (int)n[4], c = (int)(n.size() - 5) / 2;
    std::vector<vec2> p;
    for (int i = 0; i < c; i++) p.push_back({n[5 + i * 2], n[6 + i * 2]});
    float area = 0;
    for (int i = 0; i < c; i++) area += p[i].x * p[(i + 1) % c].y - p[(i + 1) % c].x * p[i].y;
    const float sg = area > 0 ? 1.f : -1.f;
    std::vector<vec2> mit;  // from each corner inwards: one metre off both its sides
    const auto shut = [&](int i) { return !(open >> ((i % c + c) % c) & 1); };
    const auto in = [&](int i) {
      const vec2 e = norm(p[(i + 1) % c] - p[i % c]);
      return vec2{-e.y, e.x} * sg;
    };
    for (int i = 0; i < c; i++) {
      const vec2 a = in(i + c - 1), b = in(i), h = norm(a + b);
      mit.push_back(!shut(i) ? a * 1.f : !shut(i + c - 1) ? b * 1.f : h * (1 / std::max(.4f, dot(a, h))));  // a wall that ends at an opening ends square
    }
    MB m = mb();
    const int N = fine ? 14 : 4;
    const auto at = [&](int i, float d, float y) {
      const vec2 q = p[i % c] + mit[i % c] * d;
      return vec3{q.x, CURB + y, q.y};
    };
    const auto face = [&](vec3 a, vec3 b, vec3 cc, vec3 d) { cross(b - a, cc - a).y >= 0 ? m.quad(a, b, cc, d) : m.quad(d, cc, b, a); };
    const auto wall = [&](int i, int e) {  // the end of a wall beside an opening
      m.st = skateStone(.9f);
      for (int k = 0; k < N; k++) {
        const float a0 = am * k / N, a1 = am * (k + 1) / N;
        sheet2(m, at(e, T - R * sinf(a0), -.06f), at(e, T - R * sinf(a1), -.06f), at(e, T - R * sinf(a1), R - R * cosf(a1)), at(e, T - R * sinf(a0), R - R * cosf(a0)));
      }
      sheet2(m, at(e, 0, -.06f), at(e, -D, -.06f), at(e, -D, H), at(e, 0, H));
      m.st = S(0x6c7e40, M_GRASS, .95f);
      sheet2(m, at(e, -D, -.06f), at(e, -D - B, -.06f), at(e, -D - B, -.05f), at(e, -D, H));
    };
    static std::atomic<int> rings{0};
    const int id = ++rings;
    std::vector<int> rise;
    for (int i = 0; i < c; i++) {
      if (!shut(i)) continue;
      m.st = skateStone();
      for (int k = 0; k < N; k++) {
        const float a0 = am * k / N, a1 = am * (k + 1) / N, s0 = T - R * sinf(a0), s1 = T - R * sinf(a1), y0 = R - R * cosf(a0), y1 = R - R * cosf(a1);
        const vec2 w = in(i);
        const vec3 n0{w.x * sinf(a0), cosf(a0), w.y * sinf(a0)}, n1{w.x * sinf(a1), cosf(a1), w.y * sinf(a1)}, A = at(i, s0, y0 + .004f), Bb = at(i + 1, s0, y0 + .004f), C = at(i + 1, s1, y1 + .004f), Dd = at(i, s1, y1 + .004f);
        const uint32_t v = m.vert(A, n0, {A.x, A.z});
        m.vert(Bb, n0, {Bb.x, Bb.z}), m.vert(C, n1, {C.x, C.z}), m.vert(Dd, n1, {Dd.x, Dd.z});
        if (dot(cross(Bb - A, C - A), n0) > 0)
          m.tri(v, v + 1, v + 2), m.tri(v, v + 2, v + 3);
        else
          m.tri(v, v + 2, v + 1), m.tri(v, v + 3, v + 2);
      }
      face(at(i, 0, H), at(i + 1, 0, H), at(i + 1, -D, H), at(i, -D, H));
      m.st = S(0x6c7e40, M_GRASS, .95f);
      face(at(i, -D, H), at(i + 1, -D, H), at(i + 1, -D - B, -.05f), at(i, -D - B, -.05f));
      if (!shut(i + c - 1)) wall(i, i);
      if (!shut(i + 1)) wall(i, i + 1);
      if (!fine) continue;
      const vec2 a = p[i], b = p[(i + 1) % c], e = b - a, w = in(i), mid = (a + b) * .5f;
      const float yaw = atan2f(-w.y, -w.x), half = len(e) * .5f;
      const int q = solid(SOL_QUARTER, {mid.x + w.x * T * .5f, 0, mid.y + w.y * T * .5f}, {T * .5f, 0, half}, yaw, CURB - .1f, CURB, CURB + H, SF_CONCRETE);
      sol[q].ring = id;
      const auto P2 = [&](int k, float d) {
        const vec3 v = at(k, d, 0);
        return vec2{v.x, v.z};
      };
      sol[solidPoly({P2(i, 0), P2(i + 1, 0), P2(i + 1, -D), P2(i, -D)}, CURB - .1f, CURB + H, SF_CONCRETE)].ring = id;
      const vec2 g = mid - w * (D + B * .5f);
      solid(SOL_WEDGE, {g.x, 0, g.y}, {B * .5f, 0, half + (D + B * .5f) * .22f}, yaw + PI, CURB - .1f, CURB, CURB + H, SF_GRASS);
    }
    if (!fine) return;
    std::vector<vec3> lip;  // the coping, round in one piece from one side of the opening to the other
    int first = 0;
    while (first < c && shut(first + c - 1)) first++;
    for (int i = 0; i <= c; i++) {
      lip.push_back(at(first + i, 0, H + .008f));
      if (!shut(first + i)) break;
    }
    m.st = S(0x8f8c86, M_METAL, .42f, 0, .6f);
    for (size_t i = 0; i + 1 < lip.size(); i++) m.cyl(lip[i] - vec3{0, .026f, 0}, lip[i + 1] - vec3{0, .026f, 0}, .026f, .026f, 8);
    if (lip.size() > 1) rail(lip, SF_METAL, name);
  }
  // ---- what stands on grounds measured by hand ("grounds" in tools/cities/<name>.play.json): things of wood, each at the height of the land where it is ----
  // hut: w d h, metal 1; shelter: w d h on posts; pile: branches leant together, r h; stumps: a ring of n, radius r; seat: a log, length r; hoop: height
  static float fract(float v) { return v - floorf(v); }
  void townYard(const mat4 &X, const TownThing &q, const TownLook &k, bool fine) {
    const Mark one = mark();
    MB m = mb();
    m.X = X;
    const std::string s = k.get("kind");
    const float w = k.num("w", 3) * .5f, d = k.num("d", 3) * .5f, h = k.num("h", 2.2f), r = k.num("r", 2);
    const unsigned col = k.ink("col", 0x7a6248);
    const Finish wood = S(col, M_WOOD, .9f), bark = S(0x6a5844, M_WOOD, .95f), roof = S(k.ink("roofcol", 0x8a8478), M_ROOF, .9f);
    const int seg = fine ? 9 : 5;
    if (s == "hut" || s == "shelter") {
      if (s == "hut") {
        const Finish f = k.num("metal", 0) > 0 ? S(col, M_METAL, .6f, 0, .25f) : wood;
        m.st = f;
        m.bbox({-w, -.4f, -d}, {w, h, d}, 0);
        m.st = S(rgb(col) * .55f, M_WOOD, .9f);
        m.bbox({w - .02f, .05f, -.45f}, {w + .04f, std::min(h - .2f, 1.95f), .45f}, 0);
        if (fine) playBox(X, {-w, 0, -d}, {w, h, d}, k.num("metal", 0) > 0 ? SF_METAL : SF_WOOD, false);
      } else
        for (float i : {-1.f, 1.f})
          for (float j : {-1.f, 1.f}) {
            const vec3 p{i * (w - .15f), 0, j * (d - .15f)};
            m.st = wood;
            m.cyl(p - vec3{0, .4f, 0}, p + vec3{0, h, 0}, .09f, .09f, seg, false);
            if (fine) playBox(X, p - vec3{.09f, 0, .09f}, p + vec3{.09f, h, .09f}, SF_WOOD);
          }
      if (const float up = k.num("rise", 0); up > 0)
        ridge(X * mTrans({0, 0, 0}), -w, w, 0, d, h, up, roof, wood, .2f);
      else
        m.st = roof, m.bbox({-w - .12f, h, -d - .12f}, {w + .12f, h + .08f, d + .12f}, 0);
    } else if (s == "pile") {
      m.st = bark;
      for (int i = 0, n = fine ? 26 : 12; i < n; i++) {
        const float a = TAU * i / n, q = r * (.85f + .3f * fract(i * .618f));
        m.cyl({cosf(a) * q, -.1f, sinf(a) * q}, {cosf(a + 2.6f) * .25f, h * (.85f + .25f * fract(i * .37f)), sinf(a + 2.6f) * .25f}, .07f, .035f, fine ? 6 : 4, false);
      }
      if (fine) solid(SOL_CYL, xform(X, vec3{0, 0, 0}), {r * .7f, 0, r * .7f}, 0, CURB - .1f, CURB + h * .7f, CURB + h * .7f, SF_WOOD, true);
    } else if (s == "stumps") {
      for (int i = 0, n = (int)k.num("n", 7); i < n; i++) {
        const float a = TAU * i / n + .3f, t = .3f + .16f * fract(i * .618f);
        const vec3 p{cosf(a) * r, 0, sinf(a) * r};
        m.st = bark;
        m.cyl(p - vec3{0, .1f, 0}, p + vec3{0, t, 0}, .21f, .2f, seg);
        if (fine) playBox(X, p - vec3{.17f, 0, .17f}, p + vec3{.17f, t, .17f}, SF_WOOD);
      }
    } else if (s == "seat") {
      m.st = bark;
      m.cyl({-r * .5f, .2f, 0}, {r * .5f, .2f, 0}, .22f, .2f, seg);
      if (fine) playBox(X, {-r * .5f, 0, -.18f}, {r * .5f, .41f, .18f}, SF_WOOD);
    } else if (s == "post") {
      m.st = S(k.ink("col", 0x6a6e70), M_METAL, .6f);
      m.cyl({0, -.3f, 0}, {0, h, 0}, .035f, .035f, seg, true);
      if (fine) playBox(X, {-.04f, 0, -.04f}, {.04f, h, .04f}, SF_METAL);
    } else if (s == "gate") {  // a field gate, open or shut as it is turned
      m.st = S(k.ink("col", 0x2c2e30), M_METAL, .6f);
      for (float i : {-w, w}) m.cyl({i, -.3f, 0}, {i, h, 0}, .06f, .06f, seg);
      for (int i = 0; i < 5; i++) m.cyl({-w, .25f + i * (h - .4f) / 4, 0}, {w, .25f + i * (h - .4f) / 4, 0}, .025f, .025f, 5, false);
      if (fine) playBox(X, {-w, 0, -.05f}, {w, h, .05f}, SF_METAL);
    } else if (s == "rack") {  // for bicycles
      m.st = S(0x6c7072, M_METAL, .5f, 0, .4f);
      for (float y : {.12f, .75f}) m.cyl({-w, y, 0}, {w, y, 0}, .025f, .025f, 6);
      for (int i = 0, n = (int)(w * 2 / .3f); i <= n; i++) m.cyl({-w + w * 2 * i / n, 0, 0}, {-w + w * 2 * i / n, .75f, 0}, .014f, .014f, 4, false);
      if (fine) playBox(X, {-w, 0, -.05f}, {w, .78f, .05f}, SF_METAL);
    } else if (s == "hoop") {
      m.st = S(0x55595a, M_METAL, .6f);
      m.cyl({0, -.4f, 0}, {0, h + .3f, 0}, .06f, .05f, seg, false);
      m.cyl({0, h, 0}, {.8f, h + .2f, 0}, .035f, .035f, seg, false);
      m.st = S(0xb8b8b2, M_PLAIN, .8f);
      m.bbox({.78f, h - .1f, -.85f}, {.82f, h + .9f, .85f}, 0);
      m.st = S(0xa04a2c, M_METAL, .6f);
      vec3 l{};
      for (int i = 0; i <= 12; i++) {
        const vec3 p{1.05f + .23f * cosf(TAU * i / 12), h + .05f, .23f * sinf(TAU * i / 12)};
        if (i) m.cyl(l, p, .012f, .012f, 5, false);
        l = p;
      }
      if (fine) playBox(X, {-.07f, 0, -.07f}, {.07f, h, .07f}, SF_METAL);
    }
    playPiece(one, Wrecks::pieceOf(q, -1), {X.m[12], CURB, X.m[14]});
    // round logs or boulders along a line: rims of beds and of places to play
    const auto line = playLine(k, "line");
    const bool stone = k.num("stone", 0) > 0;
    const vec2 o{X.m[12], X.m[14]};
    for (size_t i = 0; i + 1 < line.size(); i++) {
      const vec2 a = line[i] - o, b = line[i + 1] - o, e = b - a;
      const float L = len(e), t = k.num("t", .17f), one = stone ? t * 2.1f : 2.6f;
      if (L < .1f) continue;
      const int n = std::max(1, (int)roundf(L / one));
      for (int j = 0; j < n; j++) {
        const vec2 p = a + e * ((j + .04f) / n), q = a + e * ((j + .96f) / n), c = (p + q) * .5f;
        const float v = fract((i * 7 + j) * .618f), f = t * (.85f + .3f * v);
        if (stone) {
          m.st = S(rgb(0x6c675c) * (.85f + .3f * v), M_STONE, .95f);
          m.ball({c.x, f * .35f, c.y}, {f * 1.15f, f * .9f, f}, fine ? 7 : 5, fine ? 5 : 3);
        } else {
          m.st = S(rgb(0x6c5840) * (.8f + .35f * v), M_WOOD, .95f);
          m.cyl({p.x, f * .8f, p.y}, {q.x, f * .8f, q.y}, f, f * .93f, seg);
        }
      }
      if (fine) solid(SOL_BOX, {o.x + (a.x + b.x) * .5f, 0, o.y + (a.y + b.y) * .5f}, {L * .5f, 0, t * .8f}, atan2f(e.y, e.x), CURB - .1f, CURB + t * 1.6f, CURB + t * 1.6f, stone ? SF_CONCRETE : SF_WOOD, true);
    }
  }
  // One piece of it is drawn, from there on: its solids get its number, and if it is a wreck it lies there bent and burnt and stops nobody.
  void playPiece(const Mark &from, int id, vec3 c) {
    if (id < 0) return;
    if (!gWrecks.of(id).down) {
      for (size_t i = from.s; i < sol.size(); i++) sol[i].house = id;
      return;
    }
    sol.resize(from.s), rails.resize(from.r);
    const float w = id % 61 * .7f;
    for (size_t i = from.v; i < mesh.v.size(); i++) {
      Vtx &v = mesh.v[i];
      const float x = v.p.x - c.x, z = v.p.z - c.z, y = std::max(0.f, v.p.y - c.y), a = w + 1.6f * sinf(x * .9f + w) + 1.3f * sinf(z * 1.1f + w * 2), k = .5f + .5f * sinf(x * 1.7f + z * 2.3f + w);
      const float lie = y / (1 + .35f * y);  // tall ones do not reach further than they are long
      v.p = {v.p.x + cosf(a) * lie * .8f, c.y + std::min(v.p.y - c.y, .04f) + y * (.07f + .16f * k), v.p.z + sinf(a) * lie * .8f};
      v.n = norm(v.n + vec3{0, .5f, 0});
      const float s = .30f + .55f * (.5f + .5f * sinf(x * 2.9f - z * 2.1f + w * 3)) * (.6f + .4f * k);  // soot
      static const float soot[] = {30, 27, 25};
      for (int j = 0; j < 3; j++) v.c[j] = (uint8_t)lerp((float)v.c[j], soot[j], s);
      v.m[1] = std::max<uint8_t>(v.m[1], 200);
    }
  }
  void townPlay(const TownThing &q, const TownLook &k, bool fine) {
    const Mark from = mark();
    const bool park = k.is("type", "skatepark");
    const PlayHue &hue = playHue((int)k.num("hue", 0));
    const char *name = park ? k.get("map") : "Playground Ledge";
    const auto set = k.nums("set");
    const float up = gTown.lift(q.p.x, q.p.y);
    struct Later {
      vec2 p;
      float yaw;
      int kind;
    };
    std::vector<Later> later;
    char key[8];
    for (int i = 0; i < 4; i++)
      if (snprintf(key, sizeof key, "kerb%d", i); k.has(key)) playKerb(playLine(k, key), k.num("wood", 0) > 0, fine);
    for (int i = 0; i < 4; i++)
      if (snprintf(key, sizeof key, "bowl%d", i); k.has(key)) skateBowl(k.nums(key), name, fine);
    for (size_t i = 0; i + 8 < set.size(); i += 9) {
      const float *s = &set[i], *v = s + 4;
      const int kind = (int)s[0];
      const float yaw = s[3] * PI / 180;
      const mat4 X = mAt({s[1], kind >= PK_BANK ? kind == PK_STAIRS || kind == PK_HUBBA || kind == PK_BANK || (kind == PK_BAR && v[1] > .5f) ? CURB : playFoot(from, s[1], s[2]) : CURB, s[2]}, yaw);
      const Mark one = mark();
      switch (kind) {
        case PK_FRAME: playFrame(X, (int)v[0], v[1] < 0 ? -1.f : 1.f, (int)v[2], hue, fine); break;
        case PK_SWING: playSwing(X, (int)v[0], hue, fine); break;
        case PK_BENCH:
        case PK_BIN: later.push_back({{s[1], s[2]}, yaw, kind}); break;
        case PK_BANK: skateRise(X, false, false, v, name, fine); break;
        case PK_QUARTER: skateRise(X, true, false, v, name, fine); break;
        case PK_RAMP: skateRise(X, true, true, v, name, fine); break;
        case PK_LEDGE:
        case PK_DECK: skateBox(X, v[0], v[1], v[2], kind == PK_LEDGE, name, fine); break;
        case PK_BAR: v[1] > .5f ? skateBar(X * mTrans({0, v[1], 0}), v[0], .55f, v[1], name, fine) : skateBar(X, v[0], v[1], 0, name, fine); break;
        case PK_STAIRS: skateStairs(X, v[0], v[1], v[2], std::max(2, (int)v[3]), fine); break;
        case PK_HUBBA: skateHubba(X, v[0], v[1], v[2], name, fine); break;
        case PK_ROOF: skateRoof(X, v[0], v[1], v[2], name, fine); break;
        case PK_DISC: {
          MB m = mb();
          m.X = X;
          m.st = S(0x9a8c80, M_PLAIN, .85f);
          m.cyl({0, -.06f, 0}, {0, v[2], 0}, v[0], v[0], fine ? 28 : 8);
          if (!fine) break;
          solid(SOL_CYL, {s[1], 0, s[2]}, {v[0], 0, v[0]}, 0, CURB - .1f, CURB + v[2], CURB + v[2], SF_CONCRETE, true);
          std::vector<vec3> e;
          for (int j = 0; j < 24; j++) e.push_back(xform(X, vec3{v[0] * cosf(TAU * j / 24), v[2] + .004f, v[0] * sinf(TAU * j / 24)}));
          rail(e, SF_CONCRETE, name, true);
        } break;
        case PK_ARC: {  // a curved ledge round (x, z): radius, degrees, height, width
          const int n = std::max(3, (int)(v[1] / 7));
          MB m = mb();
          m.X = X;
          std::vector<vec3> e[2];
          for (int j = 0; j <= n; j++) {
            const vec3 d = yawDir(v[1] * PI / 180 * j / n), a = d * v[0], b = d * (v[0] + v[3]), h{0, v[2], 0}, o{0, -.06f, 0};
            e[0].push_back(xform(X, a + h + vec3{0, .004f, 0})), e[1].push_back(xform(X, b + h + vec3{0, .004f, 0}));
            if (!j) sheet2(m, a + o, b + o, b + h, a + h);
            if (j == n) {
              sheet2(m, a + o, b + o, b + h, a + h);
              break;
            }
            const vec3 d2 = yawDir(v[1] * PI / 180 * (j + 1) / n), a2 = d2 * v[0], b2 = d2 * (v[0] + v[3]);
            m.st = skateStone(.93f);
            sheet2(m, a + o, a2 + o, a2 + h, a + h), sheet2(m, b + o, b2 + o, b2 + h, b + h);
            m.st = skateStone(1.04f);
            m.quad(a + h, a2 + h, b2 + h, b + h);
            if (!fine) continue;
            const vec3 A = xform(X, (a + b) * .5f), Bb = xform(X, (a2 + b2) * .5f), w = Bb - A;
            solid(SOL_BOX, {(A.x + Bb.x) * .5f, 0, (A.z + Bb.z) * .5f}, {len(w) * .5f + .03f, 0, v[3] * .5f}, atan2f(w.z, w.x), CURB - .1f, CURB + v[2], CURB + v[2], SF_CONCRETE, true);
          }
          if (fine)
            for (auto &r : e) rail(r, SF_METAL, name);
        } break;
        default: playThing(X, kind, v, hue, fine);
      }
      if (kind == PK_SWING && !fine) {
        MB m = mb();
        m.X = X;
        for (int j = 0; j < (int)v[0] * 2; j++) swingHang(m, swingSeat((int)v[0], j), 0, (int)v[1] >> (j / 2) & 1, false);
      }
      if (!park && kind < PK_SPLASH) playPiece(one, Wrecks::pieceOf(q, (int)(i / 9)), {s[1], CURB, s[2]});
    }
    raise(from, up);
    if (!fine) return;
    for (auto &b : later)
      if (b.kind == PK_BENCH)
        bench(b.p.x, b.p.y, b.yaw + PI / 2);
      else
        prop(PR_TRASH, {b.p.x, CURB, b.p.y}, b.yaw);
  }
