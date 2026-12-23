  // ---- what a road crew puts up where a road leaves the map: ever plainer hints to turn round, on every road one more or fewer by its size, and all of them easy to
  // drive over. The signs up to the border stand in the city's own tiles, what closes the road stands past it (edge.h), where no traffic goes. ----
  static void diamond(MB &m, unsigned col, std::initializer_list<const char *> line) {
    for (int k = 0; k < 2; k++) {
      const float s = k ? .56f : .60f, z = .012f * k;
      m.st = S(k ? col : 0x18181a, M_PLAIN, .55f, k ? .06f : 0);
      m.quad({-s, 0, z}, {0, -s, z}, {s, 0, z}, {0, s, z});
      if (!k) m.st = S(0x9aa0a2, M_METAL, .5f), m.quad({s, 0, -.01f}, {0, -s, -.01f}, {-s, 0, -.01f}, {0, s, -.01f});
    }
    float y = (line.size() - 1) * .115f;
    for (const char *q : line) typeSet(m, tType[0], q, 0, y, .03f, line.size() > 2 ? .17f : .22f, 0x18181a, .02f), y -= .23f;
  }
  void deadEndProp(int k) {
    const mat4 X = mAt({0, 0, 0}, 0);
    const Finish steel = S(0x8c9094, M_METAL, .55f, 0, .4f), wood = S(0x8a7658, M_WOOD, .9f);
    if (k == PR_BARRIER || k == PR_BARRIER_OLD) {  // along x, stripes on both faces
      const bool old = k == PR_BARRIER_OLD;
      for (float x : {-.95f, .95f}) {
        lump(X, {x - .04f, 0, -.04f}, {x + .04f, 1.5f, .04f}, old ? wood : steel);
        lump(X, {x - .04f, 0, -.42f}, {x + .04f, .07f, .42f}, old ? wood : steel);
      }
      const unsigned ink[] = {old ? 0xb8794au : 0xf0701au, old ? 0x45403au : 0x18181au};
      for (float y : {.42f, .82f, 1.22f}) {
        if (old && y < .5f) continue;  // that board is gone
        lump(X, {-1.2f, y, -.055f}, {1.2f, y + .24f, .055f}, S(old ? 0x7a6a52 : 0xc8c8c4, M_PLAIN, .8f), 0);
        for (float e : {1.f, -1.f}) {
          MB m = on(X, {0, y, e * .058f}, {0, 0, e});
          for (int i = -1; i < 10; i++) {
            const auto at = [](float x) { return clampf(x, -1.18f, 1.18f); };
            const float a = -1.2f + i * .24f, b = a + .24f, s = .22f;
            m.st = S(ink[i & 1], M_PLAIN, .6f, i & 1 || old ? 0 : .06f);
            if (at(b + s) - at(a) > .01f) m.quad({at(a), .01f, 0}, {at(b), .01f, 0}, {at(b + s), .23f, 0}, {at(a + s), .23f, 0});
          }
        }
      }
      if (!old)
        for (float x : {-.95f, .95f}) {
          lump(X, {x - .07f, 1.5f, -.05f}, {x + .07f, 1.6f, .05f}, S(0x2a2a2c, M_PLAIN, .6f));
          MB m = mb();
          m.st = S(0xc87818, M_PLAIN, .3f);
          m.cyl({x, 1.70f, -.045f}, {x, 1.70f, .045f}, .09f, .09f, 10);
        }
      solid(SOL_BOX, {0, 0, 0}, {1.2f, 0, .06f}, 0, 0, 1.45f, 1.45f, SF_WOOD, true);
      return;
    }
    if (k == PR_SHUT) {  // on two posts beside the road
      for (float z : {-.6f, .6f}) lump(X, {-.05f, 0, z - .04f}, {.02f, 2.2f, z + .04f}, wood);
      MB m = on(X, {.03f, .95f, 0}, {1, 0, 0});
      m.st = S(0x18181a, M_PLAIN, .6f);
      m.bbox({-.92f, 0, -.02f}, {.92f, 1.2f, 0});
      m.st = S(0xe6e4dc, M_PLAIN, .6f, .05f);
      m.bbox({-.88f, .04f, 0}, {.88f, 1.16f, .01f}, 16);
      typeSet(m, tType[0], "ROAD CLOSED", 0, .84f, .02f, .21f, 0x18181a, .02f);
      typeSet(m, tType[0], "LOCAL TRAFFIC", 0, .5f, .02f, .17f, 0x18181a, .02f);
      typeSet(m, tType[0], "ONLY", 0, .24f, .02f, .17f, 0x18181a, .02f);
      solid(SOL_BOX, {0, 0, 0}, {.04f, 0, .64f}, 0, 0, 2.2f, 2.2f, SF_WOOD, true);
      return;
    }
    lump(X, {-.04f, 0, -.035f}, {.03f, 2.75f, .035f}, k == PR_NOEXIT ? wood : steel);
    solid(SOL_CYL, {0, 0, 0}, {.05f, 0, .05f}, 0, 0, 2.75f, 2.75f, SF_METAL, true);
    MB m = on(X, {.04f, 2.2f, 0}, {1, 0, 0});
    if (k == PR_MAX40) {
      m.st = S(0x18181a, M_PLAIN, .6f);
      m.bbox({-.32f, -.45f, -.012f}, {.32f, .45f, 0});
      m.st = S(0xecebe4, M_PLAIN, .6f, .05f);
      m.bbox({-.30f, -.43f, 0}, {.30f, .43f, .008f}, 16);
      typeSet(m, tType[0], "MAXIMUM", 0, .31f, .016f, .11f, 0x18181a, .02f);
      typeSet(m, tType[0], "40", 0, .03f, .016f, .38f, 0x18181a, .02f);
      typeSet(m, tType[0], "km/h", 0, -.31f, .016f, .12f, 0x18181a, .02f);
    } else if (k == PR_SHUTAHEAD)
      diamond(m, 0xf07818, {"ROAD", "CLOSED", "AHEAD"});
    else if (k == PR_DEADEND)
      diamond(m, 0xe8b818, {"DEAD", "END"});
    else
      diamond(m, 0xcaa640, {"NO", "EXIT"});
  }
  // Every hint of every road: s metres past the border (below 0: before it), off metres to the right of the middle of the road as one leaves, turn about its own heading.
  struct Hint {
    int kind;
    vec2 p;
    float yaw;
  };
  static const std::vector<Hint> &deadEnds() {
    static const std::vector<Hint> all = [] {
      std::vector<Hint> o;
      Rng r{519};
      for (auto &w : gTown.ways) {
        const auto along = [&](float s, vec2 &p, vec2 &d) {  // out along the way, or back along the road
          const std::vector<vec2> &q = s < 0 ? w.back : w.p;
          float left = fabsf(s);
          for (size_t i = 1; i < q.size(); i++) {
            const vec2 e = q[i] - q[i - 1];
            const float l = len(e);
            if (left <= l && l > .01f) {
              d = e * ((s < 0 ? -1.f : 1.f) / l), p = q[i - 1] + e * (left / l);
              return true;
            }
            left -= l;
          }
          return false;
        };
        const auto put = [&](int kind, float s, float off, bool flat_ = false) {
          vec2 p, d;
          if (!along(s, p, d)) return;
          const vec2 right{-d.y, d.x};
          vec2 at = p + right * off;
          if (s < 0) {  // in the city: on the grass at the shoulder, clear of what is there
            bool ok = false;
            for (float k = 0; k < 40 && !ok; k += 8) {
              if (!along(s - k, p, d)) return;
              at = p + vec2{-d.y, d.x} * off;
              ok = !Town::low(gTown.at(at.x, at.y)) && gTown.at(at.x, at.y) != TC_WATER && clearOfRoads(at, .8f) && clearOfHouses(at, 1.5f);
              for (auto &q : gTown.get(gTown.ix(at.x), gTown.iz(at.y)).tree) ok &= len(q.p - at) > 2;
            }
            if (!ok) return;
          }
          const float to = atan2f(-d.y, -d.x);  // signs look at him who comes, boards lie across his way
          o.push_back({kind, at, to + (flat_ ? PI / 2 : 0) + r.r(-.09f, .09f)});
        };
        const float side = w.hw + 2.6f;
        const bool out = w.yellow <= 0;  // else nobody comes this way: it leads into the city
        const auto row = [&](float s, int kind) {  // across the road from edge to edge, room for a walker beside each
          const int n = std::max(2, (int)floorf((2 * w.hw + 1) / 3.5f));
          for (int i = 0; i < n; i++) put(kind, s + r.r(-.5f, .5f), (i - (n - 1) * .5f) * 3.5f, true);
        };
        if (w.rank > 3) {
          put(PR_NOEXIT, -70, side);
          put(PR_BARRIER_OLD, 70, -.5f, true);
          continue;
        }
        if (out) {
          put(w.rank < 3 ? PR_DEADEND : PR_NOEXIT, w.rank < 3 ? -250 : -150, side);
          put(PR_SHUTAHEAD, w.rank < 3 ? -150 : -70, side);
          if (w.rank < 2) put(PR_SHUTAHEAD, -150, -side);
          if (w.rank < 3) put(PR_MAX40, -70, side);
          put(PR_SHUT, 18, w.hw + 1.9f);
          const int n = w.rank < 3 ? 7 : 3;
          for (int i = 0; i < n; i++)
            for (float e : {1.f, -1.f})
              if (!r.chance(.08f)) put(PR_DRUM, 30 + i * 6 + r.r(-.6f, .6f), e * lerp(w.hw - .2f, std::min(w.hw - .4f, 2.3f), i / (n - 1.f)) + r.r(-.15f, .15f));  // one or two are missing by now
        }
        row(w.rank < 3 ? 84 : 66, w.rank < 3 ? PR_BARRIER : i2old(r));
      }
      return o;
    }();
    return all;
  }
  static int i2old(Rng &r) { return r.chance(.5f) ? PR_BARRIER : PR_BARRIER_OLD; }
  void deadEndsIn(float X, float Z) {  // of one tile, in the city or past it. Heights from the ground there
    for (auto &h : deadEnds())
      if (h.p.x >= X && h.p.y >= Z && h.p.x < X + Town::T && h.p.y < Z + Town::T) prop(h.kind, {h.p.x, gTown.past(h.p.x, h.p.y) ? 0 : CURB, h.p.y}, h.yaw);
  }
