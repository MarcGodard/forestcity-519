  // ---- the casino: a hall (see kit_landmarks.inc) with "rooms" casino. What can be played stands in casinoSpots(), for the furniture here and for the games in casino.h ----
  enum CasinoGame { CG_SLOT, CG_CARDS, CG_WHEEL, CG_BAR };
  struct CasinoSpot {
    int game;
    float x, z, face;  // on the frame of hallAt(): where the thing stands, and which way it looks: 0 further in, turning right
  };
  static const std::vector<CasinoSpot> &casinoSpots() {
    static const std::vector<CasinoSpot> all = [] {
      std::vector<CasinoSpot> o;
      const float q = PI * .5f;
      for (int i = 0; i < 24; i++)
        if (i % 5 != 4) o.push_back({CG_SLOT, 3.2f + i * 1.02f, -14.5f, q});  // in fours, along the walls
      for (int i = 0; i < 14; i++)
        if (i % 5 != 4) o.push_back({CG_SLOT, 14.f + i * 1.02f, 14.5f, -q});
      for (int i = 0; i < 9; i++)
        if (i % 5 != 4) o.push_back({CG_SLOT, 29.5f, -13.2f + i * 1.02f, PI});
      for (float s : {-1.f, 1.f})
        for (int i = 0; i < 9; i++)
          if (i % 5 != 4)
            for (float e : {-1.f, 1.f}) o.push_back({CG_SLOT, 23.4f + e * .42f, s * (3.6f + i * 1.02f), e < 0 ? PI : 0});  // two islands, back to back
      for (int i = 0; i < 3; i++) {
        o.push_back({i == 1 ? CG_WHEEL : CG_CARDS, 10.f + i * 4, -7.0f, -q});
        o.push_back({i == 1 ? CG_CARDS : CG_WHEEL, 10.f + i * 4, -3.4f, q});
      }
      for (int i = 0; i < 4; i++) o.push_back({CG_BAR, 15.f + 3.3f * cosf(i * q), 7.2f + 3.3f * sinf(i * q), i * q});
      return o;
    }();
    return all;
  }
  void casinoRooms(const Ward &w) {
    const mat4 X = hallAt(w);
    const float N = w.N, L = w.L, R = w.R, C = w.H - .35f;
    const Finish black = S(0x17181c, M_PLAIN, .4f), walnut = S(0x5a3420, M_WOOD, .45f), felt = S(0x96934b, M_PLAIN, .55f), chrome = S(0xc8ccd0, M_METAL, .2f, 0, .8f), blue = S(0x2c5a80, M_PLAIN, .45f), stone = S(0x7c7a80, M_PLAIN, .5f), cedar = S(0xb87840, M_WOOD, .45f);
    auto box = [&](vec3 lo, vec3 hi, Finish f, int surf = -1) {
      lump(X, lo, hi, f, 0);
      if (surf >= 0) lumpSolid(X, lo, hi, surf);
    };
    auto sign = [&](vec3 p, vec3 n, const char *s, unsigned bg, float h, float wide, float glow = .6f) {
      MB m = on(X, p, n);
      m.st = S(bg, M_PLAIN, .4f, .08f);
      m.bbox({-wide * .5f, -h * .8f, 0}, {wide * .5f, h * .8f, .05f}, 0);
      shopName(m, s, 0, 0, 0, .09f, wide - h * .5f, h, 0xf8f0d8, glow);
    };
    {  // carpet: fans of orange, gold and grey, strewn with pebbles
      MB m = mb();
      m.X = X;
      Rng r(77);
      static const unsigned c[] = {0xc8502a, 0xd0a030, 0x6a6870, 0xc8502a, 0x8a3420};
      for (float x = 1; x < N - .8f; x += 1.7f)
        for (float z = -L + 1; z < R - .8f; z += 1.7f) {
          const float a0 = r.r(0, TAU), q = r.r(.5f, .85f);
          const unsigned col = c[r.i(5)];
          for (int k = 0; k < 4; k++) {
            const float a = a0 + k * .42f, y = .016f + k * .0005f;
            const vec3 o{x + r.r(-.05f, .05f), y, z}, u{cosf(a), 0, sinf(a)}, v{cosf(a + .3f), 0, sinf(a + .3f)};
            m.st = S(rgb(col) * (1 - k * .13f), M_PLAIN, .5f);
            m.quad(o + v * q, o + u * q, o + u * (q * .3f), o + v * (q * .3f));
          }
        }
    }
    for (float x : {8.f, 20.f})
      for (float z : {-9.6f, 11.2f}) box({x - .45f, 0, z - .45f}, {x + .45f, C, z + .45f}, stone, SF_CONCRETE);
    auto stool = [&](vec3 p, Finish seat) {
      MB m = mb();
      m.X = X;
      m.st = chrome;
      m.cyl(p, p + vec3{0, .02f, 0}, .2f, .2f, 10);
      m.cyl(p, p + vec3{0, .6f, 0}, .03f, .03f, 6, false);
      m.st = seat;
      m.cyl(p + vec3{0, .6f, 0}, p + vec3{0, .7f, 0}, .2f, .21f, 12);
    };
    int n = 0;
    for (auto &q : casinoSpots()) {
      const vec3 at{q.x, 0, q.z}, u{cosf(q.face), 0, sinf(q.face)}, v{-u.z, 0, u.x};  // u: to the player
      const mat4 Y = X * mAt(at, -0.f + q.face);
      auto part = [&](vec3 lo, vec3 hi, Finish f, int surf = -1) {
        lump(Y, lo, hi, f, 0);
        if (surf >= 0) lumpSolid(Y, lo, hi, surf);
      };
      if (q.game == CG_SLOT) {
        static const unsigned trim[] = {0xff5a2a, 0x2ab8ff, 0xff3a9a, 0xffc020, 0x5aff7a, 0xa06aff};
        const unsigned c = trim[n * 7 % 6];
        part({-.4f, 0, -.38f}, {.4f, .75f, .38f}, black);
        part({-.4f, .75f, -.38f}, {.52f, .86f, .38f}, S(0x2a2c34, M_METAL, .3f, 0, .5f));  // where the buttons are
        part({.30f, .87f, -.3f}, {.48f, .885f, .3f}, S(c, M_GLOW, .4f, .3f));
        part({-.4f, .86f, -.38f}, {.05f, 2.35f, .38f}, black);
        lumpSolid(Y, {-.4f, 0, -.38f}, {.45f, 2.3f, .38f}, SF_METAL);
        MB m = on(Y, {.06f, 0, 0}, {1, 0, 0});
        m.st = S(c, M_GLOW, .5f, .55f);
        m.bbox({-.36f, .93f, 0}, {.36f, 1.62f, .012f}, 0);
        m.bbox({-.36f, 1.68f, 0}, {.36f, 2.3f, .012f}, 0);
        m.st = S(0x0c0e18, M_PLAIN, .15f, .05f);
        m.bbox({-.32f, .97f, .012f}, {.32f, 1.58f, .02f}, 0);
        static const unsigned reel[] = {0xe03a2a, 0xf0c030, 0x3aa05a, 0xf0ece0, 0x3a78d8};
        for (int a = 0; a < 3; a++)
          for (int b = 0; b < 3; b++) {
            m.st = S(reel[(n * 5 + a * 3 + b * 2 + a * b) % 5], M_GLOW, .5f, .35f);
            m.bbox({-.27f + a * .19f, 1.02f + b * .18f, .02f}, {-.11f + a * .19f, 1.16f + b * .18f, .026f}, 0);
          }
        static const char *const name[] = {"BLACK SQUIRREL", "GOOSE CHASE", "TRUCK EATER", "MAPLE GOLD", "THE FORKS", "TREE TRUNKS", "BUS 2 LATE", "KING OF DUNDAS"};
        shopName(m, name[n % 8], 0, 0, 1.99f, .03f, .66f, .15f, 0x101018, .1f);
        stool(at + u * .95f, n % 3 ? blue : S(0x8a2c2c, M_PLAIN, .45f));
      } else if (q.game == CG_BAR) {
        stool(at + u * .55f + v * .0f, S(0xa02c2c, M_PLAIN, .45f)), stool(at + u * .55f + v * 1.3f, S(0xa02c2c, M_PLAIN, .45f)), stool(at + u * .55f - v * 1.3f, S(0xa02c2c, M_PLAIN, .45f));
      } else {  // a half round table, the dealer behind its straight side
        const Finish top = q.game == CG_WHEEL ? S(0x1f6a48, M_PLAIN, .55f) : felt;
        MB m = mb();
        m.X = Y;
        const int k = 10;
        for (int i = 0; i < k; i++) {
          const float a = -PI * .5f + PI * i / k, b = -PI * .5f + PI * (i + 1) / k;
          auto P = [&](float t, float r, float y) { return vec3{cosf(t) * r * .95f - .35f, y, sinf(t) * r * 1.25f}; };
          m.st = top;
          m.quad(P(a, 0, .95f), P(b, 0, .95f), P(b, 1, .95f), P(a, 1, .95f));
          m.quad(P(a, 1, .95f), P(b, 1, .95f), P(b, 0, .95f), P(a, 0, .95f));
          m.st = black;
          for (int f = 0; f < 2; f++) {
            const float r0 = f ? 1.12f : .98f, r1 = f ? 1.12f : 1.12f, y0 = f ? .84f : .98f, y1 = .98f;
            m.quad(P(b, r0, y0), P(a, r0, y0), P(a, r1, y1), P(b, r1, y1)), m.quad(P(a, r0, y0), P(b, r0, y0), P(b, r1, y1), P(a, r1, y1));
          }
        }
        part({-.36f, .82f, -1.25f}, {-.28f, .96f, 1.25f}, walnut);
        part({-.3f, 0, -.45f}, {.2f, .85f, .45f}, walnut);
        lumpSolid(Y, {-.36f, 0, -1.25f}, {.6f, .97f, 1.25f}, SF_WOOD);
        if (q.game == CG_CARDS) {
          for (int i = 0; i < 5; i++) {
            const float a = (i - 2) * .55f;
            for (int c = 0; c < 2; c++) part({cosf(a) * .42f - .35f + c * .03f, .95f, sinf(a) * .75f + c * .07f - .04f}, {cosf(a) * .42f - .26f + c * .03f, .956f + c * .002f, sinf(a) * .75f + c * .07f + .03f}, S(0xf4f2ec, M_PLAIN, .5f));
          }
          part({-.28f, .95f, -.3f}, {-.16f, 1.0f, .3f}, S(0xa0282c, M_PLAIN, .4f));  // chips
        } else {
          m.st = walnut;
          m.cyl({-.05f, .95f, -.75f}, {-.05f, 1.02f, -.75f}, .34f, .36f, 18);
          for (int i = 0; i < 18; i++) {
            const float a = TAU * i / 18, b = TAU * (i + .92f) / 18;
            m.st = S(i == 0 ? 0x1f8a48 : i % 2 ? 0xb02028 : 0x141416, M_PLAIN, .35f);
            const vec3 o{-.05f, 1.026f, -.75f};
            auto P = [&](float t, float r) { return o + vec3{cosf(t) * r, 0, sinf(t) * r}; };
            m.quad(P(b, .3f), P(a, .3f), P(a, .18f), P(b, .18f));
          }
          m.st = chrome;
          m.cyl({-.05f, 1.02f, -.75f}, {-.05f, 1.12f, -.75f}, .05f, .02f, 8);
          for (int i = 0; i < 12; i++) part({-.2f + (i % 3) * .16f, .95f, -.2f + (i / 3) * .3f}, {-.08f + (i % 3) * .16f, .954f, .04f + (i / 3) * .3f}, S(i % 2 ? 0xb02028 : 0x141416, M_PLAIN, .5f));
        }
        for (float s : {-1.f, 0.f, 1.f}) stool(at + u * (1.15f - .25f * fabsf(s)) + v * (s * .85f), blue);
        lump(Y, {-.5f, C - .75f, -.9f}, {.3f, C - .68f, .9f}, black, 0);  // a lamp of its own
        lump(Y, {-.45f, C - .76f, -.85f}, {.25f, C - .75f, .85f}, S(0xffe0a8, M_GLOW, .5f, .5f), 0);
      }
      n++;
    }
    {  // the bar round its bottles, with a floor for those who work there and a gap on the far side from the door
      MB m = mb();
      m.X = X;
      const vec3 c{15, 0, 7.2f};
      const int SEG = 30, GAP = 2;
      const float w_ = TAU / SEG, a0 = PI * .25f + GAP * w_ * .5f;
      const auto ring = [&](float r0, float r1, float y0, float y1, Finish q) {
        m.st = q;
        const auto P = [&](float a, float r, float y) { return c + vec3{cosf(a) * r, y, sinf(a) * r}; };
        for (int i = 0; i < SEG - GAP; i++) {
          const float a = a0 + i * w_, b = a + w_;
          m.quad(P(b, r1, y0), P(a, r1, y0), P(a, r1, y1), P(b, r1, y1));
          m.quad(P(a, r0, y0), P(b, r0, y0), P(b, r0, y1), P(a, r0, y1));
          m.quad(P(b, r0, y1), P(b, r1, y1), P(a, r1, y1), P(a, r0, y1));
          m.quad(P(a, r0, y0), P(a, r1, y0), P(b, r1, y0), P(b, r0, y0));
        }
        const float e = a0 + (SEG - GAP) * w_;
        m.quad(P(a0, r1, y0), P(a0, r0, y0), P(a0, r0, y1), P(a0, r1, y1));
        m.quad(P(e, r0, y0), P(e, r1, y0), P(e, r1, y1), P(e, r0, y1));
      };
      ring(2.62f, 2.8f, 0, 1.05f, cedar);
      ring(2.40f, 3.05f, 1.05f, 1.12f, black);
      ring(2.24f, 2.62f, .74f, .78f, walnut);  // where glasses and shaker stand
      for (int i = 0; i < SEG - GAP; i++) lumpSolid(X * mAt(c, a0 + (i + .5f) * w_), {2.40f, 0, -3.05f * w_ * .5f}, {2.98f, 1.15f, 3.05f * w_ * .5f}, SF_WOOD);
      for (int i = 0; i < 24; i++) {
        const float a = a0 + (i + 1) * (TAU - GAP * w_) / 25;
        const vec3 p = c + vec3{cosf(a) * 2.42f, .78f, sinf(a) * 2.42f};
        m.st = S(i % 4 ? 0xc8d4d8 : 0xa8acb0, i % 4 ? M_PLAIN : M_METAL, .15f, .06f);
        m.cyl(p, p + vec3{0, i % 4 ? .11f : .19f, 0}, .034f, .042f, 8);
      }
      for (float a : {0.f, PI * .5f, PI, PI * 1.5f}) lights.push_back({xform(X, c + vec3{cosf(a) * 2.5f, 2.25f, sinf(a) * 2.5f}), vec3{1, .86f, .68f} * 2.4f, 4.5f, {0, 0, 0}, 0});  // on faces, from over the counter
      m.st = S(0x2a2420, M_PLAIN, .4f);
      m.cyl(c, c + vec3{0, 2.1f, 0}, .8f, .8f, 14);
      m.st = S(0xffb858, M_GLOW, .5f, .7f);
      m.cyl(c + vec3{0, C - .5f, 0}, c + vec3{0, C - .36f, 0}, 2.9f, 2.9f, 32, false);
      m.cyl(c + vec3{0, C - .36f, 0}, c + vec3{0, C - .5f, 0}, 2.7f, 2.7f, 32, false);
      Rng r(5);
      for (int i = 0; i < 40; i++) {
        const float a = r.r(0, TAU), y = i % 2 ? 1.35f : 1.75f;
        static const unsigned g[] = {0x3a7a3a, 0xc88a2a, 0x8a3a1a, 0xd8e0e0, 0x2a5a8a};
        m.st = S(g[r.i(5)], M_PLAIN, .15f, .1f);
        m.cyl(c + vec3{cosf(a) * .86f, y, sinf(a) * .86f}, c + vec3{cosf(a) * .86f, y + .28f, sinf(a) * .86f}, .04f, .02f, 6);
      }
      solid(SOL_CYL, xform(X, c), {.9f, 0, .9f}, 0, 0, CURB + 2.1f, CURB + 2.1f, SF_WOOD);
    }
    // the desk at the door, the cashier's cage at the far end, a lounge with games on the wall
    box({3.6f, 0, -8}, {4.3f, 1.1f, -4}, walnut, SF_WOOD);
    sign({3.58f, .6f, -6}, {-1, 0, 0}, "WELCOME", 0x10162c, .3f, 2.4f);
    box({N - 1.6f, 0, -3}, {N - 1.4f, 1.1f, 3}, walnut, SF_WOOD);
    for (float z = -3; z <= 3.01f; z += .3f) box({N - 1.52f, 1.1f, z - .015f}, {N - 1.49f, 2.4f, z + .015f}, chrome);
    box({N - 1.6f, 2.4f, -3}, {N - 1.4f, C, 3}, black);
    lumpSolid(X, {N - 1.6f, 0, -3}, {N - 1.4f, C, 3}, SF_METAL);
    sign({N - 1.62f, 2.8f, 0}, {-1, 0, 0}, "CASHIER", 0x8a1c22, .34f, 2.6f);
    for (int i = 0; i < 3; i++) {
      const float x = 5.2f + i * 2.5f;
      box({x, 1.4f, R - .12f}, {x + 2.2f, 2.65f, R - .03f}, black);
      MB m = on(X, {x + 1.1f, 1.45f, R - .13f}, {0, 0, -1});
      m.st = S(0xffffff, M_SCREEN, .4f, .35f, (3 + i * 2) / 16.f);
      m.quadUV({-1.05f, 0, 0}, {1.05f, 0, 0}, {1.05f, 1.15f, 0}, {-1.05f, 1.15f, 0}, {0, 0, 1, 1});
      for (float z : {9.6f, 12.2f}) {
        box({x + .5f, 0, z}, {x + 1.5f, .42f, z + .9f}, S(0x3a2c28, M_PLAIN, .5f), SF_WOOD);
        box({x + .5f, .42f, z}, {x + 1.5f, .95f, z + .2f}, S(0x3a2c28, M_PLAIN, .5f));
      }
    }
    sign({8.4f, 3.0f, R - .05f}, {0, 0, -1}, "SPORTS LOUNGE", 0x10162c, .26f, 3.4f);
    sign({.44f, 2.6f, 9}, {1, 0, 0}, "RIDOUT TAVERN", 0x17191c, .26f, 3);
    sign({.44f, 2.6f, -9}, {1, 0, 0}, "KNOW YOUR LIMIT", 0x1a5a48, .26f, 3.2f);
  }
