  // ---- what the houses of kit_styles.inc are made of close by: openings cut into the wall, frames, gutters, what hangs on walls and lies on porches, paths and drives ----
  // Close by a wall has real holes with the glass behind its face; from some thirty metres on (Vtx::lod) it is whole again with the glass laid on it, as holes of
  // a hand's depth would tear where points are merged. All of it is looks, but for steps and what one would stub a toe on. What each house has is chance by its seed.
  enum HomeTime { HT_BARE, HT_GREEN, HT_PUMPKIN, HT_LIGHTS };
  static int homeTime(int day) {  // what is out before the doors: chairs and flowers, pumpkins, strings of light
    int y, m, d;
    Env::dateOf(day, y, m, d);
    const int q = m * 100 + d;
    return q >= 1121 || q < 110 ? HT_LIGHTS : q >= 1008 && q < 1105 ? HT_PUMPKIN : q >= 510 && q < 1008 ? HT_GREEN : HT_BARE;
  }
  struct HomeSkin {
    Finish st;
    float x0, x1, y0, y1;
  };
  std::vector<HomeSkin> homeSkin;  // of the wall being built
  std::vector<vec4> homeHole;      // x from, to, y from, to
  bool homeCut = false;            // windows drawn now go into that wall
  float homeSunk = 0;              // the garage door drawn now stands so much lower than the wall
  void homeSkins(MB m, float soot) {  // soot: under sills and eaves, see stained()
    std::vector<float> X, Y;
    for (auto &h : homeHole) X.push_back(h.x), X.push_back(h.y), Y.push_back(h.z), Y.push_back(h.w);
    const auto tidy = [](std::vector<float> v, float lo, float hi) {
      v.push_back(lo), v.push_back(hi);
      std::sort(v.begin(), v.end());
      std::vector<float> o;
      for (float f : v)
        if (f >= lo && f <= hi && (o.empty() || f - o.back() > .002f)) o.push_back(f);
      o.back() = hi;
      return o;
    };
    float top = 0;
    for (auto &s : homeSkin) top = std::max(top, s.y1);
    for (auto &s : homeSkin) {
      m.st = s.st, m.lod = 0;
      if (X.empty()) {
        flatWall(m, s.x0, s.x1, s.y0, s.y1);
        continue;
      }
      if (s.x1 - s.x0 < .01f || s.y1 - s.y0 < .01f) continue;
      m.lod = 2;
      flatWall(m, s.x0, s.x1, s.y0, s.y1);
      m.lod = 1;
      const auto xs = tidy(X, s.x0, s.x1), ys = tidy(Y, s.y0, s.y1);
      // The ends of the wall are whole pieces, for the wall round the corner has other cuts: behind the seam lies a strip, or the sky glints through it
      std::vector<int> at(xs.size() * ys.size(), -1);
      const bool dirty = s.st.mat == M_BRICK || (s.st.mat == M_STONE && s.st.param < .1f);
      const auto pt = [&](size_t i, size_t j) {
        int &k = at[j * xs.size() + i];
        if (k < 0) {
          if (dirty) {
            float d = ys[j] > top - .02f ? .7f : 0;
            for (auto &h : homeHole)
              if (fabsf(ys[j] - h.z) < .01f && xs[i] > h.x - .01f && xs[i] < h.y + .01f) d = 1;
            m.st.rough = .45f * (1 - soot * d);
          }
          k = (int)m.vert({xs[i], ys[j], 0}, {0, 0, 1}, {xs[i], ys[j]});
        }
        return (uint32_t)k;
      };
      const size_t last = xs.size() - 2;
      for (size_t i = 0; i <= last; i++) {
        if (i == 0 || i == last) {
          bool in = false;
          for (auto &h : homeHole) in |= h.x < xs[i + 1] - .001f && h.y > xs[i] + .001f && h.z < s.y1 && h.w > s.y0;
          if (!in) {
            flatWall(m, xs[i], xs[i + 1], s.y0, s.y1);
            const float e = i ? xs[i] : xs[i + 1];
            if (last) flatWall(m, std::max(s.x0, e - .03f), std::min(s.x1, e + .03f), s.y0, s.y1, -.008f);
            continue;
          }
        }
        for (size_t j = 0; j + 1 < ys.size(); j++) {
          const float x = (xs[i] + xs[i + 1]) * .5f, y = (ys[j] + ys[j + 1]) * .5f;
          bool in = false;
          for (auto &h : homeHole) in |= x > h.x && x < h.y && y > h.z && y < h.w;
          if (in) continue;
          const uint32_t a = pt(i, j), b = pt(i + 1, j), c = pt(i + 1, j + 1), d = pt(i, j + 1);
          m.tri(a, b, c), m.tri(a, c, d);
        }
      }
    }
    homeSkin.clear(), homeHole.clear();
  }
  // The four inner faces of a hole.
  static void homeReveal(MB &m, float a, float b, float y0, float y1, float D) {
    m.quad({a, y0, 0}, {a, y0, -D}, {a, y1, -D}, {a, y1, 0});
    m.quad({b, y0, -D}, {b, y0, 0}, {b, y1, 0}, {b, y1, -D});
    m.quad({a, y1, -D}, {b, y1, -D}, {b, y1, 0}, {a, y1, 0});
    m.quad({a, y0, 0}, {b, y0, 0}, {b, y0, -D}, {a, y0, -D});
  }
  // Glass of a window in one piece, so that one curtain hangs behind all of its lights.
  static void homeGlass(MB &m, float a, float b, float y0, float y1, float z, int cell, float v) {
    m.st = S(0xffffff, M_WINDOW, .1f);
    const float u = cell * 3.1f + (3.1f - std::min(3.08f, b - a)) * .5f;
    m.quadUV({a, y0, z}, {b, y0, z}, {b, y1, z}, {a, y1, z}, {u, v, u + std::min(3.08f, b - a), v + y1 - y0});
  }
  void homeSash(MB m, const HomeStyle &q, float x, float y, float ww, float wh, float v, int cell, bool brick, bool grand) {
    const float a = x - ww * .5f, b = x + ww * .5f, D = brick ? .11f : .045f;
    const auto front = [&](float x0, float x1, float y0, float y1, float z) { flatWall(m, x0, x1, y0, y1, z); };
    homeHole.push_back({a, b, y, y + wh});
    m.lod = 1;
    m.st = brick ? homeClad(q.wall) : S(q.trim, M_PLAIN, .65f);
    if (brick) m.st.col = m.st.col * .92f;
    homeReveal(m, a, b, y, y + wh, D);
    homeGlass(m, a, b, y, y + wh, -D + .012f, cell, v);
    // the sash
    const float f = q.old ? .062f : .05f, z = -D + (q.old ? .045f : .05f);
    m.st = S(q.sash, M_PLAIN, .5f);
    m.bbox({a, y, -D}, {b, y + f * 1.2f, z}, 1 | 2 | 4 | 16), m.bbox({a, y + wh - f, -D}, {b, y + wh, z}, 1 | 2 | 8 | 16);
    m.bbox({a, y + f, -D}, {a + f, y + wh - f, z}, 1 | 28), m.bbox({b - f, y + f, -D}, {b, y + wh - f, z}, 2 | 28);
    const auto post = [&](float p, float h) { m.bbox({p - h, y + f, -D}, {p + h, y + wh - f, z - .006f}, 28); };
    const auto bar = [&](float p, float h, float x0, float x1) { m.bbox({x0, p - h, -D}, {x1, p + h, z - .006f}, 19); };
    const bool wide = ww > 1.75f;
    if (q.win == "tall" || q.win == "sash") {
      if (wide) post(a + ww * .27f, .045f), post(b - ww * .27f, .045f);
      if (!wide || q.old) wide ? (bar(y + wh * .52f, .024f, a + f, a + ww * .27f), bar(y + wh * .52f, .024f, b - ww * .27f, b - f)) : bar(y + wh * .5f, .026f, a + f, b - f);
      if (wide && q.old && q.panes < .5f) bar(y + wh * .74f, .03f, a + ww * .27f, b - ww * .27f);  // the light over a wide pane, often leaded
      if (!wide && q.panes > .72f) front(x - .012f, x + .012f, y + wh * .52f, y + wh - f, z - .02f);
    } else if (q.win == "grid") {
      const int n = wide ? 2 : 1;
      for (int i = 0; i < n; i++) {
        const float l = a + ww * i / n, r = a + ww * (i + 1) / n;
        if (i) post(l, .035f);
        if (q.panes < .6f)  // bars between the panes of the glass
          for (int k = 1; k < 3; k++) front(lerp(l, r, k / 3.f) - .009f, lerp(l, r, k / 3.f) + .009f, y + f, y + wh - f, -D + .018f);
        if (q.panes < .6f)
          for (int k = 1; k < (wh > 1.2f ? 4 : 3); k++) front(l + .03f, r - .03f, y + wh * k / (wh > 1.2f ? 4 : 3) - .009f, y + wh * k / (wh > 1.2f ? 4 : 3) + .009f, -D + .018f);
        else if (!i && !wide) post(x, .028f);
      }
    } else if (wide)  // a fixed pane, and one to open at one or both sides
      q.panes < .5f ? (post(a + ww * .24f, .035f), post(b - ww * .24f, .035f)) : post(q.panes < .75f ? a + ww * .3f : b - ww * .3f, .035f);
    else
      post(x + .01f, .028f);
    // what frames the hole
    if (brick) {
      m.st = q.sill == 0 ? S(0xaaa394, M_STONE, .85f, 0, 1) : q.sill == 1 ? S(homeClad(q.wall).col * .82f, M_BRICK, .85f, 0, .6f) : S(0xa8a59c, M_PLAIN, .85f);
      m.bbox({a - (q.sill == 1 ? 0 : .07f), y - (q.old ? .11f : .075f), -.02f}, {b + (q.sill == 1 ? 0 : .07f), y, .045f}, 16);
      const float t = y + wh;
      if (q.k->num("arch", 0) > 0) {  // bricks on edge, a little higher in the middle
        const Finish c = S(homeClad(q.wall).col * (q.sill == 0 ? .84f : .74f), M_PLAIN, .9f);
        const int n = std::max(5, (int)(ww / .16f)) | 1;
        for (int i = 0; i < n; i++) {
          const float l = lerp(a - .1f, b + .1f, (float)i / n), r = lerp(a - .1f, b + .1f, (i + 1.f) / n), s = 1 - fabsf((i + .5f) / n * 2 - 1);
          m.st = c, m.st.col = c.col * (.88f + .2f * ((i * 37 + cell * 11) % 10) * .1f);
          front(l + .006f, r - .006f, t + .008f, t + .24f + .05f * s, .012f);
        }
      } else if (grand || q.sill == 0) {
        m.st = S(0xb0a996, M_STONE, .8f, 0, 1);
        m.bbox({a - .13f, t, 0}, {b + .13f, t + .2f, .035f}, 16);
      } else {  // a course of bricks standing over it
        const int n = std::max(4, (int)(ww / .11f));
        m.st = S(homeClad(q.wall).col * .72f, M_PLAIN, .92f);
        for (int i = 0; i < n; i++) front(lerp(a, b, (float)i / n) + .006f, lerp(a, b, (i + 1.f) / n) - .006f, t + .006f, t + .2f, .006f);
      }
    } else {
      const float c = q.old ? .115f : .06f, o = q.old ? .028f : .02f;
      m.st = S(q.trim, M_PLAIN, .65f);
      m.bbox({a - c, y, 0}, {a, y + wh, o}, 28), m.bbox({b, y, 0}, {b + c, y + wh, o}, 28);
      m.bbox({a - c - (q.old ? .03f : 0), y + wh, 0}, {b + c + (q.old ? .03f : 0), y + wh + c * 1.15f, o + (q.old ? .02f : 0)}, 16);
      m.bbox({a - c - .02f, y - (q.old ? .06f : c), 0}, {b + c + .02f, y, o + (q.old ? .04f : 0)}, 16);
    }
  }
  // Every front door as it was built, for whoever moves behind it later (burgle.h). Tiles are built on other threads.
  struct FrontDoor {
    mat4 X;  // x along the wall, y up from the threshold, z out of the leaf; the middle of the door is 0
    int leaf = 0;
    vec3 lamp{0, 0, 0}, cloth;  // lamp: its bulb, y 0: there is none
    vec4 pane() const { return leaf == 1 ? vec4{-.31f, .31f, 1.0f, 1.92f} : vec4{-.33f, .33f, .97f, 1.94f}; }
    bool curtain() const { return leaf == 1 || leaf == 3; }
    vec3 at() const { return xform(X, {0, 0, 0}); }
  };
  static constexpr float SPY = 1.55f;  // height of the spy hole
  static std::mutex &doorLock() {
    static std::mutex m;
    return m;
  }
  static std::map<std::pair<int, int>, FrontDoor> &frontDoors() {  // by the place in quarter metres: a tile built again finds its own
    static std::map<std::pair<int, int>, FrontDoor> m;
    return m;
  }
  static std::pair<int, int> doorKey(vec3 p) { return {(int)floorf(p.x * 4), (int)floorf(p.z * 4)}; }
  static bool frontDoor(vec3 p, FrontDoor &o) {  // the one within reach of p
    std::lock_guard<std::mutex> l(doorLock());
    const auto &m = frontDoors();
    float best = 1.2f;
    const auto k = doorKey(p);
    for (int i = -5; i < 6; i++)
      for (auto it = m.lower_bound({k.first + i, k.second - 5}); it != m.end() && it->first.first == k.first + i && it->first.second < k.second + 6; ++it)
        if (const float d = len(flat(it->second.at() - p)); d < best) best = d, o = it->second;
    return best < 1.2f;
  }
  // Two halves of cloth behind the glass of a door, in folds. left, right: how far each is drawn aside, 0..1. lit: light behind them.
  static void doorCurtain(MB &m, vec4 r, float z, vec3 c, float left, float right, float lit) {
    const float mid = (r.x + r.y) * .5f;
    for (int s = 0; s < 2; s++) {
      const float a = s ? r.y : r.x, w = (mid - a) * (1 - .8f * (s ? right : left));
      for (int i = 0; i < 12; i++) {
        const float u = a + w * i / 12, v = a + w * (i + 1) / 12;
        static const float K[] = {.96f, .88f, .76f, .87f};
        m.st = S(c * K[i & 3], M_PLAIN, .35f, lit * K[i & 3]);  // smooth, as seen through a pane
        const float x0 = std::min(u, v), x1 = std::max(u, v);
        m.quad({x0, r.z, z}, {x1, r.z, z}, {x1, r.w, z}, {x0, r.w, z});  // not flatWall(): it leaves out what is as narrow as a fold drawn aside
      }
    }
  }
  void homeEntryDoor(MB m, const HomeStyle &q, float x, float b0, unsigned paint) {
    const bool high = q.old && q.win == "tall" && homeHead > 2.75f;  // a light over the door, below the eaves
    const float D = .1f, t = b0 + 2.1f, top = high ? t + .36f : t;
    homeHole.push_back({x - .48f, x + .48f, b0, top});
    m.lod = 1;
    m.st = S(q.trim, M_PLAIN, .6f);
    homeReveal(m, x - .48f, x + .48f, b0, top, D);
    m.bbox({x - .59f, b0, 0}, {x - .48f, top, .03f}, 28), m.bbox({x + .48f, b0, 0}, {x + .59f, top, .03f}, 28), m.bbox({x - .62f, top, 0}, {x + .62f, top + .13f, .045f}, 16);
    const float z = -D + .045f;
    if (high) {
      m.bbox({x - .48f, t, -D}, {x + .48f, t + .05f, z}, 19);
      homeGlass(m, x - .48f, x + .48f, t + .05f, top, -D + .01f, (int)(x * 7) + 3, 1.75f);
    }
    const vec3 c = rgb(paint);
    const auto face = [&](float x0, float x1, float y0, float y1, float zz, float k) { m.st = S(c * k, M_PLAIN, .4f), flatWall(m, x + x0, x + x1, b0 + y0, b0 + y1, zz); };
    const auto panel = [&](float x0, float x1, float y0, float y1) { face(x0, x1, y0, y1, z + .002f, .55f), face(x0 + .012f, x1 - .012f, y0 + .014f, y1 - .01f, z + .003f, .93f), face(x0 + .035f, x1 - .035f, y0 + .037f, y1 - .033f, z + .004f, 1.06f); };
    face(-.48f, .48f, 0, 2.1f, z, 1);
    const auto pane = [&](float x0, float x1, float y0, float y1) {
      m.st = S(q.trim, M_PLAIN, .5f), flatWall(m, x + x0 - .025f, x + x1 + .025f, b0 + y0 - .025f, b0 + y1 + .025f, z + .003f);
      homeGlass(m, x + x0, x + x1, b0 + y0, b0 + y1, z + .006f, (int)(x * 7) + 5, 1.2f);
    };
    switch (q.leaf) {
      case 0:  // six panels
        for (float s : {-1.f, 1.f}) panel(s < 0 ? -.4f : .05f, s < 0 ? -.05f : .4f, .16f, .78f), panel(s < 0 ? -.4f : .05f, s < 0 ? -.05f : .4f, .9f, 1.62f), panel(s < 0 ? -.4f : .05f, s < 0 ? -.05f : .4f, 1.72f, 1.98f);
        break;
      case 1:  // glass above
        for (float s : {-1.f, 1.f}) panel(s < 0 ? -.4f : .05f, s < 0 ? -.05f : .4f, .16f, .82f);
        pane(-.31f, .31f, 1.0f, 1.92f);
        break;
      case 2:  // three small lights
        for (float s : {-1.f, 1.f}) panel(s < 0 ? -.4f : .05f, s < 0 ? -.05f : .4f, .16f, 1.5f);
        for (int i = -1; i < 2; i++) pane(i * .25f - .085f, i * .25f + .085f, 1.68f, 1.94f);
        break;
      default:  // a storm door of white metal before it
        pane(-.33f, .33f, .95f, 1.94f), pane(-.33f, .33f, .2f, .84f);
        m.st = S(0xe4e4e0, M_PLAIN, .4f);
        m.bbox({x - .47f, b0 + .02f, z}, {x - .36f, b0 + 2.08f, z + .03f}, 28), m.bbox({x + .36f, b0 + .02f, z}, {x + .47f, b0 + 2.08f, z + .03f}, 28);
        for (float y : {.02f, .86f, 1.98f}) m.bbox({x - .36f, b0 + y, z}, {x + .36f, b0 + y + .1f, z + .03f}, 19);
    }
    FrontDoor f;
    static const unsigned cloth[] = {0xcfc6b2, 0xb9bcb8, 0xc2ad8c, 0x9fa9a6};
    f.X = mTrans({0, homeNow->base, 0}) * m.X * mTrans({x, b0, z}), f.leaf = q.leaf, f.cloth = rgb(cloth[abs((int)(x * 7) + (int)(paint >> 3)) & 3]);
    if (f.curtain()) {
      MB o = m;
      o.X = m.X * mTrans({x, b0, z}), doorCurtain(o, f.pane(), .008f, f.cloth, 0, 0, 0);
    } else {
      m.st = S(0xb0a488, M_METAL, .3f, 0, .8f), m.cyl({x, b0 + SPY, z}, {x, b0 + SPY, z + .008f}, .017f, .014f, 12);
      m.st = S(0x08090a, M_PLAIN, .08f), m.cyl({x, b0 + SPY, z + .007f}, {x, b0 + SPY, z + .009f}, .0095f, .0095f, 10);
    }
    {
      std::lock_guard<std::mutex> l(doorLock());
      frontDoors()[doorKey(f.at())] = f;
    }
    m.st = S(0xb0a488, M_METAL, .3f);
    m.bbox({x + .39f, b0 + .97f, z}, {x + .44f, b0 + 1.09f, z + .06f}, 16);
    m.st = S(0x8a877e, M_STONE, .9f, 0, 1);
    m.bbox({x - .5f, b0 - .06f, -D}, {x + .5f, b0 + .012f, .05f}, 16 | 4);
  }
  void homeGateDoor(MB m, const HomeStyle &q, float x0, float w, bool panes) {
    const float D = .13f, y1 = 2.16f;
    homeHole.push_back({x0, x0 + w, homeSunk + .02f, homeSunk + y1});
    m.lod = 1;
    m.st = S(q.trim, M_PLAIN, .6f);
    homeReveal(m, x0, x0 + w, .02f, y1, D);
    m.bbox({x0 - .1f, .02f, 0}, {x0, y1, .025f}, 28), m.bbox({x0 + w, .02f, 0}, {x0 + w + .1f, y1, .025f}, 28), m.bbox({x0 - .1f, y1, 0}, {x0 + w + .1f, y1 + .12f, .025f}, 16);
    const float z = -D + .03f;
    const vec3 c = rgb(q.gate);
    m.st = S(c, M_PLAIN, .5f);
    flatWall(m, x0, x0 + w, .02f, y1, z);
    const int n = std::max(3, (int)roundf(w / (q.year > 1990 ? .6f : .78f)));
    for (int j = 0; j < 4; j++) {
      m.st = S(c * .45f, M_PLAIN, .7f);
      if (j) flatWall(m, x0, x0 + w, .02f + j * .535f - .006f, .02f + j * .535f + .006f, z + .001f);
      for (int i = 0; i < n; i++) {
        const float a = x0 + w * i / n + .06f, b = x0 + w * (i + 1) / n - .06f, y = .02f + j * .535f + .075f, t = y + .385f;
        if (j == 3 && panes) {
          m.st = S(0x1c2328, M_PLAIN, .12f), flatWall(m, a, b, y + .02f, t, z + .002f);
          m.st = S(c * .9f, M_PLAIN, .5f), flatWall(m, (a + b) * .5f - .01f, (a + b) * .5f + .01f, y + .02f, t, z + .003f);
          continue;
        }
        m.st = S(c * .72f, M_PLAIN, .6f), flatWall(m, a, b, y, t, z + .001f);
        m.st = S(c * 1.03f, M_PLAIN, .5f), flatWall(m, a + .012f, b - .012f, y + .006f, t - .02f, z + .002f);
      }
    }
    m.st = S(0x1a1a1a, M_RUBBER, .9f);
    m.bbox({x0, .0f, z - .02f}, {x0 + w, .035f, z + .02f}, 19);
  }

  // Three sides of glass that stand out of the wall, under a roof of their own.
  void homeBay(MB m, const HomeStyle &q, Finish wall, float x, float b0, float top, float y, float tall, float v, int cell, bool fine, bool brick) {
    const float H = 1.28f, h = .72f, D = .68f;
    const vec2 p[] = {{x - H, 0}, {x - h, D}, {x + h, D}, {x + H, 0}};
    std::vector<HomeSkin> skin;
    std::vector<vec4> hole;
    skin.swap(homeSkin), hole.swap(homeHole);
    const vec3 n0 = xdir(m.X, {0, 0, 1}), r0 = xdir(m.X, {1, 0, 0});
    for (int i = 0; i < 3; i++) {
      const vec2 e = p[i + 1] - p[i], u = norm(e);
      const float w = len(e);
      MB s = facade(xform(m.X, {p[i].x, 0, p[i].y}), r0 * u.x + n0 * u.y, r0 * -u.y + n0 * u.x);
      s.st = wall;
      flatWall(s, 0, w, -1, 0);
      if (fine) homeSkin.push_back({wall, 0, w, 0, top});
      else flatWall(s, 0, w, 0, top);
      homeWindow(s, q, w * .5f, y, i == 1 ? .98f : .52f, tall, v, cell + i * 2, fine, brick, false);
      if (fine) homeSkins(s, q.old ? .3f : 0);
      s.st = S(q.trim, M_PLAIN, .65f);
      s.bbox({-.03f, top - .2f, 0}, {w + .03f, top + .02f, .05f}, 16);
      if (fine) {
        s.lod = 1;
        for (float z : {-.02f, w - .05f}) s.bbox({z, b0 - .1f, 0}, {z + .07f, top - .2f, .02f}, 28);
      }
    }
    skin.swap(homeSkin), hole.swap(homeHole);
    m.st = q.roof;
    const float o = .14f, up = top + .5f;
    const auto P = [&](int i, bool high) { return high ? vec3{lerp(x, p[i].x, .55f), up, .03f} : vec3{x + (p[i].x - x) * (1 + o / H), top + .01f, p[i].y > 0 ? p[i].y + o : .02f}; };
    for (int i = 0; i < 3; i++) slope(m, P(i, false), P(i + 1, false), P(i + 1, true), P(i, true));
    m.st = S(q.trim, M_PLAIN, .8f);
    m.quad({x - H, top - .01f, .01f}, {x + H, top - .01f, .01f}, {x + h + o, top - .01f, D + o}, {x - h - o, top - .01f, D + o});
    hold(m, {x - 1.05f, 0, 0}, {x + 1.05f, top, D}, SF_BRICK, false);
  }

  // ---- on the walls ----
  void homeSpout(MB m, unsigned col, float x, float top, float ov, float way) {  // from the gutter to the wall and down it, its foot kicked out
    m.st = S(col, M_PLAIN, .45f);
    m.cyl({x, top - .1f, std::max(.08f, ov)}, {x, top - .42f, .05f}, .04f, .04f, 5, false);
    m.bbox({x - .042f, .2f, .015f}, {x + .042f, top - .4f, .078f}, 28);
    m.lod = 1;
    m.cyl({x, .24f, .05f}, {x + way * .05f, .07f, .42f}, .045f, .045f, 5, false);
    for (float y = 1.1f; y < top - .6f; y += 1.9f) m.bbox({x - .062f, y, .01f}, {x + .062f, y + .035f, .083f}, 16);
  }
  float homeLand(const MB &m, const TownHouse &h, float x, float z) const {  // the ground out there, as high as this wall sees it
    const vec3 p = xform(m.X, {x, 0, z});
    return clampf(gTown.lift(p.x, p.z) - h.base, -1.2f, 1.2f);
  }
  bool homeLawn(const MB &m, float x0, float x1, float z0, float z1) const {
    for (float x : {x0, x1})
      for (float z : {z0, z1}) {
        const vec3 p = xform(m.X, {x, 0, z});
        if (!green({p.x, p.z})) return false;
      }
    const vec3 c = xform(m.X, {(x0 + x1) * .5f, 0, (z0 + z1) * .5f});
    for (auto &t : gTown.get(gTown.ix(c.x), gTown.iz(c.z)).tree) {
      const vec3 d{t.p.x - m.X.m[12], 0, t.p.y - m.X.m[14]};
      const float u = dot(d, xdir(m.X, {1, 0, 0})), w = dot(d, xdir(m.X, {0, 0, 1})), o = t.size > 132 ? .6f : .35f;
      if (u > x0 - o && u < x1 + o && w > z0 - o && w < z1 + o) return false;
    }
    return true;
  }
  void homeCooler(MB m, const TownHouse &h, float x, Rng &r) {
    if (!homeLawn(m, x - .5f, x + .5f, .15f, 1.2f)) return;
    const float g = std::min(homeLand(m, h, x, .3f), homeLand(m, h, x, 1.1f)), s = r.r(.34f, .4f), H = r.r(.68f, .92f), z = .3f + s;
    const unsigned c = r.chance(.6f) ? 0xb4b2a6 : 0x7e8286;
    m.st = S(0x9a978e, M_STONE, .9f, 0, 1);
    m.bbox({x - s - .08f, g - .3f, z - s - .08f}, {x + s + .08f, g + .07f, z + s + .08f}, 4);
    m.st = S(c, M_PLAIN, .55f);
    m.bbox({x - s, g + .07f, z - s}, {x + s, g + .07f + H, z + s}, 4);
    m.lod = 1;
    m.st = S(rgb(c) * .42f, M_PLAIN, .8f);
    for (float y = g + .16f; y < g + H - .08f; y += .055f) {
      m.quad({x - s + .05f, y, z + s + .004f}, {x + s - .05f, y, z + s + .004f}, {x + s - .05f, y + .026f, z + s + .004f}, {x - s + .05f, y + .026f, z + s + .004f});
      m.quad({x + s + .004f, y, z + s - .05f}, {x + s + .004f, y, z - s + .05f}, {x + s + .004f, y + .026f, z - s + .05f}, {x + s + .004f, y + .026f, z + s - .05f});
      m.quad({x - s - .004f, y, z - s + .05f}, {x - s - .004f, y, z + s - .05f}, {x - s - .004f, y + .026f, z + s - .05f}, {x - s - .004f, y + .026f, z - s + .05f});
    }
    m.st = S(0x202224, M_METAL, .6f, 0, .2f);
    m.cyl({x, g + .07f + H, z}, {x, g + .075f + H + .006f, z}, s * .8f, s * .8f, 12);
    m.st = S(0x2a2c2e, M_PLAIN, .8f);  // its pipes, into the wall
    m.cyl({x - s * .6f, g + .3f, z - s}, {x - s * .6f, g + .45f, 0}, .03f, .03f, 5, false);
    m.lod = 0;
    hold(m, {x - s, g, z - s}, {x + s, g + H, z + s}, SF_METAL);
  }
  void homeMeters(MB m, const TownHouse &h, float x, float top, bool old) {
    const float g = homeLand(m, h, x, .2f);
    m.lod = 1;
    m.st = S(0x8c9092, M_METAL, .5f, 0, .35f);
    m.bbox({x - .13f, 1.2f, 0}, {x + .13f, 1.68f, .11f}, 16);
    m.cyl({x, 1.46f, .1f}, {x, 1.46f, .2f}, .095f, .08f, 10);
    m.cyl({x, 1.66f, .06f}, {x, top - (old ? -.1f : .3f), .06f}, .027f, .027f, 6, false);
    m.cyl({x, g - .1f, .06f}, {x, 1.22f, .06f}, .022f, .022f, 6, false);
    const float y = x + .62f;  // gas
    m.st = S(0x9ea09a, M_PLAIN, .55f);
    m.bbox({y - .15f, g + .42f, .07f}, {y + .15f, g + .74f, .27f}, 0);
    m.cyl({y - .1f, g - .1f, .15f}, {y - .1f, g + .95f, .15f}, .02f, .02f, 6, false), m.cyl({y + .1f, g + .72f, .15f}, {y + .1f, g + .95f, .15f}, .02f, .02f, 6, false), m.cyl({y + .1f, g + .95f, .15f}, {y + .1f, g + .95f, -.02f}, .02f, .02f, 6, false);
    m.st = S(0xc2a23a, M_PLAIN, .6f);
    m.bbox({y - .13f, g + .82f, .12f}, {y - .07f, g + .88f, .18f}, 0);
  }
  void homeBins(MB m, const TownHouse &h, float x, Rng &r) {  // where they live between two collection days
    if (!homeLawn(m, x - .3f, x + 1.3f, .1f, .9f)) return;
    const float g = homeLand(m, h, x + .4f, .4f);
    if (r.chance(.8f)) {
      m.st = S(0x2f8a3e, M_PLAIN, .5f);
      m.bbox({x - .2f, g - .1f, .12f}, {x + .2f, g + .62f, .56f}, 4), m.bbox({x - .22f, g + .62f, .1f}, {x + .22f, g + .69f, .6f}, 4);
    }
    x += .62f;
    if (r.chance(.75f)) {
      m.st = S(0x3c4044, M_PLAIN, .55f);
      m.cyl({x, g - .1f, .36f}, {x, g + .7f, .36f}, .21f, .26f, 10, false), m.cyl({x, g + .7f, .36f}, {x, g + .77f, .36f}, .28f, .2f, 10);
      x += .66f;
    }
    if (r.chance(.6f)) {
      m.st = S(0x2558a8, M_PLAIN, .55f);
      m.bbox({x - .26f, g - .05f, .12f}, {x + .26f, g + .36f, .52f}, 4 | 8);
      m.st = S(0x16305c, M_PLAIN, .8f), m.bbox({x - .24f, g + .1f, .14f}, {x + .24f, g + .28f, .5f}, 4);
    }
  }
  // Behind the house: a deck or some slabs, a table, a barbecue under its cover.
  bool homeTerrace(MB m, const TownHouse &h, float x, float b0, bool deck) {  // false: there is no room for as much as a step
    if (!homeRoom(m.X, x - .8f, x + .8f, 1)) return false;
    Rng r(h.seed * 59 + 23);  // its own: what stands there goes with the season, and nothing else may change by it
    const float a = x - r.r(1.3f, 2.2f), b = x + r.r(1.4f, 2.6f), d = r.r(2.4f, 3.4f);
    const bool room = homeLawn(m, a, b, .3f, d + .3f) && homeLawn(m, x - .2f, x + .2f, d * .5f, d * .5f);
    const float g = room ? homeLand(m, h, x, d * .5f) : 0, y = deck ? b0 - .06f : g + .04f;
    if (!room || r.chance(.25f)) {  // steps alone
      m.st = S(0x928e85, M_STONE, .9f, 0, 1);
      m.bbox({x - .8f, -.8f, 0}, {x + .8f, b0 - .05f, .8f}, 16 | 4), m.bbox({x - .8f, -.8f, .8f}, {x + .8f, (b0 - .05f) * .5f, 1.1f}, 16 | 4);
      hold(m, {x - .8f, 0, 0}, {x + .8f, b0 - .05f, .8f}, SF_CONCRETE, false);
      hold(m, {x - .8f, 0, .8f}, {x + .8f, (b0 - .05f) * .5f, 1.1f}, SF_CONCRETE, false);
      return true;
    }
    static const unsigned wood[] = {0x8a7250, 0x6e6458, 0x7a4e34, 0x9a948a};
    const unsigned c = wood[r.i(4)];
    if (deck) {
      m.st = S(c, M_WOOD, .85f);
      m.bbox({a, y - .1f, 0}, {b, y, d}, 16), m.bbox({a + .1f, g - .5f, .1f}, {b - .1f, y - .1f, d - .1f}, 16 | 12);
      hold(m, {a, 0, 0}, {b, y, d}, SF_WOOD, false);
      if (y - g > .5f) {
        m.lod = 1;
        for (float z : {.1f, .95f}) m.bbox({a, y + z - .04f, d - .07f}, {b, y + z, d - .02f}, 0);
        for (float p = a + .03f; p < b; p += .14f) m.bbox({p, y, d - .06f}, {p + .035f, y + .92f, d - .03f}, 12);
        m.lod = 0;
      }
    } else {
      m.st = S(0x8a857a, M_STONE, .9f, 0, .3f);
      m.bbox({a, y - .6f, 0}, {b, y, d}, 16 | 4);
      m.st = S(0x928e85, M_STONE, .9f, 0, 1);
      m.bbox({x - .7f, g, 0}, {x + .7f, b0 - .05f, .9f}, 16 | 4);
      hold(m, {x - .7f, 0, 0}, {x + .7f, b0 - .05f, .9f}, SF_CONCRETE, false);
    }
    if (r.chance(.6f)) {
      const float X = a + .5f, Z = d - .5f;
      m.st = S(0x1c1d1f, M_PLAIN, r.chance(.5f) ? .9f : .35f);
      m.bbox({X - .32f, y + .1f, Z - .24f}, {X + .32f, y + .82f, Z + .24f}, 4), m.bbox({X - .58f, y + .78f, Z - .2f}, {X + .58f, y + .82f, Z + .2f}, 0);
      m.cyl({X - .34f, y + .86f, Z}, {X + .34f, y + .86f, Z}, .24f, .24f, 10);
    }
    if (homeTime(gEnv.day) == HT_GREEN && r.chance(.7f)) {
      const vec3 t{lerp(x, b, .55f), y, d * .55f};
      m.st = S(0x5a5650, M_METAL, .5f, 0, .2f);
      m.cyl(t + vec3{0, .68f, 0}, t + vec3{0, .72f, 0}, .52f, .52f, 14), m.cyl(t, t + vec3{0, .7f, 0}, .04f, .04f, 6, false);
      for (float s : {-1.f, 1.f}) homeChair(m, t + vec3{s * .85f, 0, 0}, -s * PI * .5f, 0x4a4c50, false);
      if (r.chance(.55f)) {
        static const unsigned shade[] = {0x7a2a2c, 0x2c4a3a, 0xc8b890, 0x2c4460};
        m.st = S(0xd8d6d0, M_PLAIN, .5f);
        m.cyl(t + vec3{0, .7f, 0}, t + vec3{0, 2.35f, 0}, .02f, .02f, 6, false);
        m.st = S(shade[r.i(4)], M_CLOTH, .9f);
        r.chance(.5f) ? m.cyl(t + vec3{0, 1.95f, 0}, t + vec3{0, 2.38f, 0}, 1.25f, .03f, 8, true) : m.cyl(t + vec3{0, 1.2f, 0}, t + vec3{0, 2.4f, 0}, .11f, .04f, 7, true);
      }
    }
    return true;
  }
  void homeIvy(MB m, float x0, float x1, float top, Rng &r) {
    const float w = x1 - x0;
    const int n = std::min(230, (int)(w * top * 9));
    for (int i = 0; i < n; i++) {
      const float u = r.f(), y = top * powf(r.f(), 1.25f), lim = top * (.45f + .55f * sinf(u * PI)) * (.8f + .2f * sinf(u * 23));
      if (y > lim) continue;
      const vec3 o{x0 + w * u, y - .2f, .03f + r.r(0, .06f)}, g = norm(vec3{r.r(-.6f, .6f), 1, .12f}), s = norm(cross(g, {0, 0, 1}));
      const float k = r.r(.26f, .46f), c = r.r(.8f, 1.2f);
      m.st = S(vec3{.10f * c, .18f * c, .05f}, M_LEAF, .9f, 0, LEAF_BOUGH);
      leafCard(m, o, g * (k * 1.6f), s * (k * .7f), {0, 0, .05f}, [&](vec3) { return norm(vec3{0, .35f, 1}); }, [&](vec3) { return lerp(.55f, 1.f, y / top); }, .3f + .6f * i / n);
    }
  }
  void homeAwning(MB &m, const HomeStyle &q, float x, float top, float w) {  // of painted aluminium, over the wide window of a bungalow
    const float a = x - w * .5f - .12f, b = x + w * .5f + .12f, d = .72f, y = top + .16f, e = top - .3f;
    m.st = S(q.awning, M_CORRUGATE, .5f, 0, .5f);
    m.quad({a, e, d}, {b, e, d}, {b, y, .01f}, {a, y, .01f});
    m.quad({b, e, d}, {a, e, d}, {a, y, .01f}, {b, y, .01f});
    m.st = S(rgb(q.awning) * .8f, M_PLAIN, .5f);
    m.bbox({a, e - .13f, d - .01f}, {b, e, d}, 8);
    m.quad({a, e, .01f}, {a, e, d}, {a, y, .01f}, {a, y, .01f}), m.quad({b, e, d}, {b, e, .01f}, {b, y, .01f}, {b, y, .01f});
  }
  void homeVents(MB m, const TownHouse &h, float cx, float ridge, float cz, float half, float pitch, bool along) {  // on the slope behind the ridge, and a pipe through it
    Rng r(h.seed * 17 + 5);
    const auto at = [&](float u, float d) { return along ? vec3{cx + u, ridge - d * pitch, cz - d} : vec3{cx - d, ridge - d * pitch, cz + u}; };
    m.st = S(0x3a3a3a, M_PLAIN, .7f);
    if (h.plan.year > 1945)
      for (float u : {-half * .35f, half * .3f}) {
        const vec3 p = at(u, .6f);
        m.bbox(p - vec3{.17f, .2f, .17f}, p + vec3{.17f, .17f, .17f}, 4);
      }
    m.st = S(0x55565a, M_PLAIN, .6f);
    const vec3 p = at(half * r.r(-.6f, .6f), 1.1f);
    m.cyl(p - vec3{0, .2f, 0}, p + vec3{0, .42f, 0}, .05f, .05f, 6);
    if (r.chance(.07f)) {  // a dish that nobody took down
      const vec3 q = at(half * .8f, .2f);
      m.st = S(0x9a9ca0, M_PLAIN, .5f);
      m.cyl(q - vec3{0, .1f, 0}, q + vec3{0, .5f, 0}, .02f, .02f, 5, false);
      m.cyl(q + vec3{0, .5f, 0}, q + vec3{.09f, .56f, .12f}, .06f, .27f, 12);
    }
  }
  // A chimney: the shaft, two courses that stand out, a slab with its flues.
  void homeStack(MB &m, vec3 lo, vec3 hi, bool old, bool fine) {
    m.bbox(lo, hi, 4);
    if (!fine) return;
    const Finish keep = m.st;
    const float d = .045f;
    m.bbox({lo.x - d, hi.y - .22f, lo.z - d}, {hi.x + d, hi.y - .02f, hi.z + d}, 0);
    m.st = S(0x8c8a84, M_STONE, .9f, 0, 1);
    m.bbox({lo.x - .02f, hi.y - .02f, lo.z - .02f}, {hi.x + .02f, hi.y + .06f, hi.z + .02f}, 4);
    m.st = S(old ? 0x9a5a40 : 0xa88464, M_PLAIN, .85f);
    const bool two = hi.x - lo.x > 1 || hi.z - lo.z > .8f, x = hi.x - lo.x > hi.z - lo.z;
    const vec3 c{(lo.x + hi.x) * .5f, hi.y, (lo.z + hi.z) * .5f};
    for (float s : {-1.f, 1.f}) {
      const vec3 p = two ? c + (x ? vec3{s * .24f, 0, 0} : vec3{0, 0, s * .22f}) : c;
      m.cyl(p, p + vec3{0, old ? .34f : .2f, 0}, .11f, old ? .095f : .11f, 8, false);
      if (!two) break;
    }
    m.st = keep;
  }

  // ---- porches and doors ----
  void homeChair(MB m, vec3 at, float yaw, unsigned col, bool rocker) {  // in front of it is +z of its own
    const mat4 X = m.X;
    m.X = X * (mTrans(at) * mQuat(qaxis({0, 1, 0}, yaw)));
    m.st = S(col, M_PLY, .7f);
    const float s = rocker ? .42f : .34f;
    for (float x : {-.27f, .27f}) {
      m.bbox({x - .025f, 0, .22f}, {x + .025f, .56f, .28f}, 4), m.bbox({x - .025f, 0, -.28f}, {x + .025f, .56f, -.23f}, 4);
      m.bbox({x - .055f, .56f, -.3f}, {x + .055f, .59f, .33f}, 0);
    }
    m.quad({-.25f, s, .3f}, {.25f, s, .3f}, {.25f, s - .08f, -.22f}, {-.25f, s - .08f, -.22f});
    m.bbox({-.25f, s - .07f, .28f}, {.25f, s, .31f}, 0);
    for (int i = 0; i < 4; i++) {
      const float x = -.235f + i * .125f;
      m.quad({x, s - .06f, -.2f}, {x + .105f, s - .06f, -.2f}, {x + .105f, .98f - fabsf(i - 1.5f) * .05f, -.44f}, {x, .98f - fabsf(i - 1.5f) * .05f, -.44f});
      m.quad({x + .105f, s - .06f, -.215f}, {x, s - .06f, -.215f}, {x, .98f - fabsf(i - 1.5f) * .05f, -.455f}, {x + .105f, .98f - fabsf(i - 1.5f) * .05f, -.455f});
    }
    m.X = X;
  }
  static vec3 bloom(Rng &r) {
    static const unsigned c[] = {0xc8283c, 0xe8e4dc, 0xd860a0, 0xf0b820, 0x7848a8, 0xe07028};
    return rgb(c[r.i(6)]);
  }
  void homePot(MB m, vec3 at, float R, Rng &r, int time) {  // a tub, with what the season leaves in it
    static const unsigned c[] = {0x9a5638, 0x3a3c40, 0x6e6a62, 0x2e4a5a};
    m.st = S(c[r.i(4)], M_PLAIN, .8f);
    m.cyl(at, at + vec3{0, R * 1.5f, 0}, R * .72f, R, 9, false);
    m.st = S(0x2e241c, M_PLAIN, .95f);
    m.cyl(at + vec3{0, R * 1.38f, 0}, at + vec3{0, R * 1.4f, 0}, R * .93f, R * .93f, 9);
    if (time != HT_GREEN && !r.chance(.35f)) return;
    leaves(m, at + vec3{0, R * 1.45f, 0}, R * 1.5f, time == HT_GREEN, r);
  }
  void leaves(MB m, vec3 at, float R, bool flowers, Rng &r) {  // a low cushion of green
    const int n = 9;
    for (int i = 0; i < n; i++) {
      const float a = i * 2.4f + r.r(-.3f, .3f), e = r.r(.4f, 1.35f), k = r.r(.8f, 1.2f);
      const vec3 g = norm(vec3{cosf(a) * cosf(e), sinf(e), sinf(a) * cosf(e)}), w = norm(cross(g, r.dir()));
      m.st = S(vec3{.11f * k, .2f * k, .05f}, M_LEAF, .9f, 0, LEAF_BOUGH);
      leafCard(m, at, g * (R * r.r(.8f, 1.15f)), w * (R * .42f), {0, R * .1f, 0}, [&](vec3) { return norm(g + vec3{0, .6f, 0}); }, [&](vec3 p) { return lerp(.5f, 1.f, sat((p.y - at.y) / R)); }, .5f);
    }
    if (!flowers) return;
    const uint8_t keep = m.lod;
    m.lod = 1;
    const vec3 c = bloom(r);
    for (int i = 0; i < 9; i++) {
      const float a = r.r(0, TAU), d = R * sqrtf(r.f()) * .8f, s = r.r(.028f, .045f);
      const vec3 p = at + vec3{cosf(a) * d, R * r.r(.55f, .95f), sinf(a) * d};
      m.st = S(c * r.r(.75f, 1.1f), M_PLAIN, .8f);
      m.quad(p + vec3{-s, 0, s}, p + vec3{s, 0, s}, p + vec3{s, s, -s}, p + vec3{-s, s, -s});
      m.quad(p + vec3{-s, -s, s * .3f}, p + vec3{s, -s, s * .3f}, p + vec3{s, s * .7f, 0}, p + vec3{-s, s * .7f, 0});
    }
    m.lod = keep;
  }
  void homePumpkin(MB m, vec3 at, float R, bool face, float turn, Rng &r) {
    const vec3 c = rgb(r.chance(.12f) ? 0xd8cdb4 : 0xc8641c) * r.r(.85f, 1.1f);
    const int seg = 14, ring = 5;
    m.st = S(c, M_PLAIN, .55f);
    const uint32_t v = (uint32_t)m.out->v.size();
    for (int j = 0; j <= ring; j++)
      for (int i = 0; i <= seg; i++) {
        const float a = PI * j / ring - PI / 2, t = TAU * i / seg + turn, k = i & 1 ? .93f : 1.f;
        const vec3 n{cosf(a) * cosf(t), sinf(a), cosf(a) * sinf(t)};
        m.st.col = c * (i & 1 ? .78f : 1.f);
        m.vert(at + vec3{n.x * R * k, R * .8f + n.y * R * .8f * (j == ring ? .84f : 1), n.z * R * k}, n, {t, a});
      }
    for (uint32_t j = 0; j < (uint32_t)ring; j++)
      for (uint32_t i = 0; i < (uint32_t)seg; i++) {
        const uint32_t k = v + j * (seg + 1) + i;
        m.tri(k, k + seg + 1, k + seg + 2), m.tri(k, k + seg + 2, k + 1);
      }
    m.st = S(0x5a5a30, M_PLAIN, .9f);
    m.cyl(at + vec3{0, R * 1.42f, 0}, at + vec3{R * .12f, R * 1.85f, 0}, R * .13f, R * .09f, 5);
    if (!face) return;
    m.st = S(0x2a1404, M_GLOW, .8f, 0);  // cut out, a candle behind it
    m.st.col = {.95f, .5f, .1f};
    const float z = R * 1.0f, y = R * .8f;
    for (float s : {-1.f, 1.f}) m.quad(at + vec3{s * .32f * R - .14f * R, y + .16f * R, z * .97f}, at + vec3{s * .32f * R + .14f * R, y + .16f * R, z * .97f}, at + vec3{s * .32f * R, y + .44f * R, z * .93f}, at + vec3{s * .32f * R, y + .44f * R, z * .93f});
    for (int i = -2; i < 2; i++) m.quad(at + vec3{i * .24f * R, y - (i == -2 || i == 1 ? .2f : .34f) * R, z * (i == -2 || i == 1 ? .96f : 1.01f)}, at + vec3{(i + .85f) * .24f * R, y - (i == -2 || i == 1 ? .2f : .34f) * R, z * (i == -2 || i == 1 ? .96f : 1.01f)}, at + vec3{(i + .85f) * .24f * R, y - .06f * R, z * .99f}, at + vec3{i * .24f * R, y - .06f * R, z * .99f});
  }
  // A string of small lights from a to b; dark glass by day. From afar one band of their light.
  static vec3 bulbOf(int pal, int i) {
    static const unsigned many[] = {0xff3020, 0x30c040, 0x3060ff, 0xffb020, 0xc040d0};
    return pal == 0 ? rgb(0xffd8a0) : pal == 1 ? rgb(many[i % 5]) : pal == 2 ? rgb(0xc8dcff) : pal == 3 ? rgb(0x3868ff) : pal == 4 ? rgb(i & 1 ? 0xff7a18 : 0x9038e0) : rgb(i & 1 ? 0xff2818 : 0x28b040);
  }
  void homeString(MB m, vec3 a, vec3 b, vec3 out, int pal, float step = .2f, float sag = 0) {
    const float L = len(b - a);
    const int n = std::max(2, (int)(L / step));
    m.lod = 1;
    const vec3 u = norm(b - a), w = norm(cross(out, u)), o = norm(out);
    const auto at = [&](float f) { const vec3 p = lerp(a, b, f); return vec3{p.x, p.y - sag * (1 - powf(fabsf(fmodf(f * L / 1.2f, 1.f) * 2 - 1), 2.f)), p.z}; };
    for (int i = 0; i <= n; i++) {
      const vec3 p = at((float)i / n);
      m.st = S(bulbOf(pal, i) * (pal == 0 || pal == 2 ? .7f : .5f), M_GLOW, .5f, 0);
      const float s = .021f;
      const uint32_t v = m.vert(p + o * (s * 1.7f), o, {0, 0});
      m.vert(p - u * s - w * s, o, {0, 0}), m.vert(p + u * s - w * s, o, {0, 0}), m.vert(p + u * s + w * s, o, {0, 0}), m.vert(p - u * s + w * s, o, {0, 0});
      for (uint32_t k = 0; k < 4; k++) m.tri(v, v + 1 + k, v + 1 + (k + 1) % 4);
    }
    m.lod = 2;
    const int parts = std::max(1, (int)(L / 1.2f));
    vec3 c{0, 0, 0};
    for (int i = 0; i < 10; i++) c = c + bulbOf(pal, i) * .1f;
    m.st = S(c * .24f, M_GLOW, .5f, 0);
    for (int i = 0; i < parts; i++) {
      const vec3 p = at((float)i / parts) + o * .02f, q = at((i + 1.f) / parts) + o * .02f, h = w * .022f;
      m.quad(p - h, q - h, q + h, p + h);
    }
  }
  void homeWreath(MB m, vec3 at, float R) {  // on a door, looking along z
    for (int i = 0; i < 16; i++) {
      const float a = TAU * i / 16;
      const vec3 d{cosf(a), sinf(a), 0}, t{-d.y, d.x, 0};
      m.st = S(vec3{.05f, .12f, .05f}, M_LEAF, .9f, 0, LEAF_FIR);
      leafCard(m, at + d * R * .8f - t * (R * .35f), t * (R * .75f) + d * (R * .1f), d * (R * .34f), {0, 0, .05f}, [&](vec3) { return vec3{0, .2f, 1}; }, [&](vec3) { return .9f; }, .9f);
    }
    m.st = S(0xa81820, M_CLOTH, .7f);
    for (float s : {-1.f, 1.f}) m.quad(at + vec3{-.02f, -R - .02f, .06f}, at + vec3{.02f, -R - .02f, .06f}, at + vec3{s * R * .5f + .05f, -R - .16f * R + .06f, .07f}, at + vec3{s * R * .5f - .05f, -R - .16f * R + .12f, .07f});
    m.bbox(at + vec3{-.03f, -R - .04f, .04f}, at + vec3{.03f, -R + .03f, .08f}, 16);
    for (int i = 0; i < 7; i++) m.st = S(0xb82028, M_PLAIN, .3f), m.ball(at + vec3{cosf(i * .9f + .3f) * R * .82f, sinf(i * .9f + .3f) * R * .82f, .06f}, {.02f, .02f, .02f}, 5, 3);
  }
  struct HomeFest {  // how a house takes part this month
    int time = HT_BARE, pal = 0;
    bool eaves = false, rail = false, wreath = false, lawn = false, gourds = false;
  };
  static HomeFest homeFest(const TownHouse &h) {
    HomeFest f;
    f.time = homeTime(gEnv.day);
    Rng r(h.seed * 71 + 29);
    const float keen = r.f(), hue = r.f();
    f.pal = f.time == HT_PUMPKIN ? 4 : hue < .42f ? 0 : hue < .74f ? 1 : hue < .88f ? 2 : hue < .93f ? 3 : 5;
    if (f.time == HT_LIGHTS) f.eaves = keen < .34f, f.rail = keen < .22f || (keen > .34f && keen < .44f), f.wreath = r.chance(keen < .5f ? .7f : .25f), f.lawn = r.chance(keen < .34f ? .4f : .06f);
    if (f.time == HT_PUMPKIN) f.gourds = keen < .55f, f.rail = keen < .13f, f.wreath = r.chance(.12f), f.lawn = keen < .2f;
    return f;
  }
  // Everything round the door at x of wall m; the floor of the porch, b0 high, goes from a to b and d far out.
  void homeWelcome(MB m, const HomeStyle &q, const TownHouse &h, float x, float b0, float a, float b, float d, bool deep, float beam) {
    Rng r(h.seed * 43 + 17);
    const HomeFest f = homeFest(h);
    m.lod = 1;
    const float side = b - x > x - a ? -1.f : 1.f;  // the narrow side of the door
    const bool near_ = std::min(b - x, x - a) > .8f;
    // lamp, number, letters
    m.st = S(q.year > 1990 || r.chance(.6f) ? 0x1c1c1e : 0xa88a50, M_METAL, .5f, 0, .2f);
    const float lx = x - side * .82f, ly = b0 + 1.86f;
    m.bbox({lx - .05f, ly - .02f, 0}, {lx + .05f, ly + .16f, .05f}, 16), m.bbox({lx - .07f, ly + .1f, .05f}, {lx + .07f, ly + .13f, .19f}, 16);
    m.st = S(0xffe2b4, M_GLOW, .5f, 0);
    if (r.chance(.5f)) m.st.mat = M_PLAIN;  // off
    else lights.push_back({xform(m.X, {lx, ly - .1f, .5f}), vec3{1.f, .74f, .44f} * 1.5f, 5, {0, 0, 0}, 0});
    m.bbox({lx - .048f, ly - .08f, .072f}, {lx + .048f, ly + .1f, .168f}, 8);
    {
      std::lock_guard<std::mutex> l(doorLock());
      if (const auto it = frontDoors().find(doorKey(xform(m.X, {x, b0, -.055f}))); it != frontDoors().end()) it->second.lamp = {lx - x, ly + .01f - b0, .12f + .055f};
    }
    char no[8];
    snprintf(no, sizeof no, "%d", 10 + (h.seed * 7 % 880));
    if (near_ || deep) shopName(m, no, 0, x + side * .78f, b0 + 1.7f, .02f, .32f, .13f, q.brick || q.dark ? 0xe8e6de : 0x202224, 0);
    if (q.year < 1986 && r.chance(.85f)) {  // newer streets have boxes for all at the corner
      m.st = S(r.chance(.7f) ? 0x1e1f22 : 0x7c7e80, M_METAL, .6f, 0, .15f);
      const float bx = x + side * .8f;
      m.bbox({bx - .18f, b0 + 1.16f, 0}, {bx + .18f, b0 + 1.4f, .11f}, 16), m.bbox({bx - .19f, b0 + 1.38f, 0}, {bx + .19f, b0 + 1.42f, .14f}, 16);
    }
    if (f.wreath) homeWreath(m, {x, b0 + 1.5f, -.03f}, .2f);
    m.st = S(r.chance(.5f) ? 0x3c352c : 0x5a4a34, M_CLOTH, .95f);
    if (r.chance(.7f)) m.bbox({x - .38f, b0 - .03f, .1f}, {x + .38f, b0 - .012f, .55f}, 4);
    const float y = b0 - .03f;
    if (deep) {
      static const unsigned wood[] = {0x7a5a3c, 0xd8d6ce, 0x3a5a48, 0x8a2c24, 0x2c2e32, 0x4a6a80};
      const unsigned c = wood[r.i(6)];
      const float from = x > (a + b) * .5f ? a + .5f : x + 1.1f, to = x > (a + b) * .5f ? x - 1.1f : b - .5f;  // the wide side
      if (to - from > .7f && f.time != HT_BARE ? r.chance(.8f) : r.chance(.35f)) {
        homeChair(m, {from + .25f, y, .62f}, r.r(-.25f, .35f), c, r.chance(.4f));
        if (to - from > 1.9f) {
          homeChair(m, {from + 1.5f, y, .62f}, r.r(-.4f, .2f), c, false);
          m.st = S(c, M_PLY, .7f);
          m.bbox({from + .72f, y + .4f, .4f}, {from + 1.04f, y + .43f, .74f}, 0), m.bbox({from + .85f, y, .54f}, {from + .91f, y + .4f, .6f}, 12);
        } else if (r.chance(.5f))
          homePot(m, {to - .1f, y, .4f}, .17f, r, f.time);
      } else if (to - from > .7f && r.chance(.3f)) {  // left there since moving in
        m.st = S(0x9a7a50, M_PLAIN, .9f);
        m.bbox({from, y, .1f}, {from + .5f, y + .34f, .5f}, 4), m.bbox({from + .06f, y + .34f, .14f}, {from + .42f, y + .6f, .46f}, 4);
      }
      if (f.time == HT_GREEN && r.chance(.45f))
        for (float t : {a + (b - a) * .18f, b - (b - a) * .18f}) {  // baskets under the beam
          const vec3 p{t, beam - .62f, d - .24f};
          m.st = S(0x3a2c20, M_PLAIN, .95f);
          m.cyl(p - vec3{0, .13f, 0}, p, .09f, .16f, 8, true);
          m.st = S(0x2a2a2a, M_METAL, .6f);
          m.cyl(p, p + vec3{0, .62f, 0}, .006f, .006f, 3, false);
          leaves(m, p, .27f, true, r);
        }
    }
    if (f.gourds) {
      const int n = 1 + r.i(3);
      for (int i = 0; i < n; i++) {
        const float s = i & 1 ? -1.f : 1.f, R = r.r(.11f, .19f);
        homePumpkin(m, {x + s * r.r(.56f, .7f), y, d - .22f - (i / 2) * .3f}, R, r.chance(.5f), r.r(0, 1), r);
      }
      if (deep && r.chance(.35f)) {  // straw, and stalks of corn at the post
        m.st = S(0x86744a, M_WOOD, .95f);
        m.bbox({b - .95f, y, d - .75f}, {b - .2f, y + .36f, d - .34f}, 4);
        homePumpkin(m, {b - .6f, y + .36f, d - .55f}, .15f, true, .3f, r);
      }
    } else if (f.time == HT_GREEN && near_ && r.chance(.5f))
      homePot(m, {x + side * .66f, y, std::max(.3f, d - .3f)}, .15f, r, f.time);
    m.lod = 0;
    if (deep && f.rail) homeString(m, {a, beam + .1f, d + .075f}, {b, beam + .1f, d + .075f}, {0, 0, 1}, f.pal, .16f, .12f);
  }

  // ---- what stands behind: a garage where the drive ends at it, else a garden shed ----
  void homeShed(const TownHouse &h, bool fine) {
    Rng r(h.seed * 7 + 5);
    const TownBox bx = townRoom(h.p);
    const int age = houseAge(h);
    const bool worn = age == TA_OLD && r.chance(.6f);
    static const unsigned walls[] = {0xe4e2da, 0xd4ccb8, 0xb8bab4, 0x8c948c, 0xc8c2b0, 0x9a8a74, 0x7a4438}, wood[] = {0x8a7458, 0x6e6458, 0x7c5a40, 0x9a9488};
    const bool planks = bx.a * bx.b < 6 && r.chance(.6f);
    const Finish wall = planks ? S(wood[r.i(4)], M_WOOD, .9f) : worn && r.chance(.3f) ? S(brown(rgb(0xb89e6a)), M_BRICK, .85f, 0, .6f) : siding(walls[r.i(worn ? 7 : 5)]);
    HomeStyle q{&gTown.looks[h.look], r};
    q.trim = r.chance(.75f) ? 0xe8e6de : 0x5a4a3c, q.sash = q.trim, q.gate = r.chance(.6f) ? 0xe4e2da : r.chance(.5f) ? 0xc4b8a0 : 0x6a5444;
    q.year = age == TA_NEW ? 2005 : age == TA_OLD ? 1920 : 1970, q.old = age == TA_OLD, q.win = "slider", q.panes = .6f, q.leaf = 0, q.brick = wall.mat == M_BRICK;
    q.wall = "b.b89e6a";
    const float H = clampf(h.H - .5f, 2.2f, 2.75f);
    const size_t n = h.p.size();
    int gate = -1, door = h.main;
    float most = 2.9f;
    for (size_t e = 0; e < n; e++) {
      const vec2 a = h.p[(e + 1) % n], b = h.p[e], c = (a + b) * .5f;
      const float w = len(b - a);
      if (w <= most) continue;
      const vec2 out = vec2{-(b - a).y, (b - a).x} * (1 / w);
      if (const TownClass k = gTown.at((c + out * 1.6f).x, (c + out * 1.6f).y); k == TC_LOT || k == TC_ROAD) gate = (int)e, most = w;
    }
    if (gate >= 0) door = (gate + 1) % (int)n;
    homeSkin.clear(), homeHole.clear();
    townWalls(h, [&](MB &m, float w, int e, vec3, vec3) {
      m.st = wall;
      if (fine) homeSkin.push_back({wall, 0, w, 0, H});
      else flatWall(m, 0, w, 0, H);
      homeCut = fine;
      if (e == gate) {
        const float gw = std::min(w - .6f, w > 5.4f ? 4.9f : 2.5f);
        if (worn && gw < 3) {  // two leaves of planks on hinges
          const float x = (w - gw) * .5f;
          m.st = S(q.gate == 0xe4e2da ? 0xb4b0a4 : q.gate, M_PLAIN, .85f);
          m.bbox({x, .04f, 0}, {x + gw, 2.05f, .05f}, 16);
          m.st = S(m.st.col * .6f, M_PLAIN, .9f);
          m.lod = fine ? 1 : 2;
          if (fine)
            for (float p = x + .16f; p < x + gw - .05f; p += .16f) flatWall(m, p, p + .012f, .05f, 2.04f, .052f);
          m.lod = 0;
          m.st = S(q.trim, M_PLAIN, .8f);
          for (float y : {.25f, 1.0f, 1.75f}) m.bbox({x + .02f, y, .05f}, {x + gw * .5f - .02f, y + .11f, .075f}, 16), m.bbox({x + gw * .5f + .02f, y, .05f}, {x + gw - .02f, y + .11f, .075f}, 16);
        } else
          homeGate(m, q, (w - gw) * .5f, gw, fine, r.chance(.35f));
      } else if (e == door && w > 1.7f) {
        const float x = w * .5f, d = gate < 0 && w > 2.2f ? .72f : .42f;
        m.st = S(q.trim, M_PLAIN, .8f);
        m.bbox({x - d - .07f, .06f, 0}, {x + d + .07f, 2.06f, .03f}, 16);
        m.st = planks ? S(wall.col * .85f, M_WOOD, .9f) : S(q.gate, M_PLAIN, .7f);
        m.bbox({x - d, .08f, .03f}, {x + d, 1.99f, .06f}, 16);
        if (fine) {
          m.lod = 1;
          m.st = S(0x2a2a2a, M_METAL, .6f);
          if (d > .5f) flatWall(m, x - .008f, x + .008f, .08f, 1.99f, .062f);
          m.bbox({x + (d > .5f ? .05f : .3f), 1.0f, .06f}, {x + (d > .5f ? .09f : .34f), 1.16f, .1f}, 16);
          m.lod = 0;
        }
      } else if (w > 2.4f && ((h.seed >> 2) + e) & 1)
        homeWindow(m, q, w * .5f, 1.1f, .8f, .62f, 1.4f, h.seed % 97 * 7 + e, fine, q.brick, false);
      if (fine) homeSkins(m, worn ? .4f : .1f);
      homeCut = false;
    });
    const Finish roof = houseRoof(h, r.r(0, 1));
    townSpare(h, bx, CURB + H, tarred(roof));
    townGable(bx, CURB + H, bx.b * r.r(.38f, .62f), .22f, roof, wall, r.chance(.12f));
    if (fine) townSolid(h, 0, CURB + H + bx.b * .3f);
  }

  // ---- on the ground before the houses: everything here is laid over the land by drape() ----
  struct HomeWay {
    const TownHouse *h;
    vec2 foot, out;  // where the steps end
  };
  std::vector<HomeWay> homeWay;
  const TownHouse *homeNow = nullptr;  // the one being built
  float homeHead = 9;                 // from the floor to the gutter over its door
  MB mbAt(const mat4 &X) {
    MB m = mb();
    m.X = X;
    return m;
  }
  void groundQuad(MB &m, vec2 a, vec2 b, vec2 c, vec2 d, float ya, float yc, bool level = false) {  // a, b at ya; c, d at yc; seen from above whichever way round
    const auto P = [](vec2 p, float y) { return vec3{p.x, y, p.y}; };
    const vec3 v[4] = {P(a, ya), P(b, ya), P(c, yc), P(d, yc)};
    vec3 n = cross(v[1] - v[0], v[2] - v[0]);
    if (dot(n, n) < 1e-10f) n = cross(v[2] - v[0], v[3] - v[0]);
    if (dot(n, n) < 1e-10f) return;
    n = norm(n);
    const bool up = n.y > 0;
    if (!up) n = n * -1.f;
    if (level) n = {0, 1, 0};  // lit like the lawn it belongs to
    const uint32_t i = m.vert(v[0], n, a);
    m.vert(v[1], n, b), m.vert(v[2], n, c), m.vert(v[3], n, d);
    up ? (m.tri(i, i + 1, i + 2), m.tri(i, i + 2, i + 3)) : (m.tri(i, i + 2, i + 1), m.tri(i, i + 3, i + 2));
  }
  void homeDrive(const TownHouse &h, const Drive &d) {
    Rng r(h.seed * 61 + 3);
    const bool gate = h.plan.gate != 255, narrow = d.half < 1.7f;
    const float u = r.f(), from = gate ? .02f : std::min(0.f, d.from) + .08f;  // stay on the strip, clear of the lawn
    const int y = h.plan.year;
    enum { OLD, FRESH, SLABS, STONES, TRACKS, GRAVEL } kind = OLD;
    if (y < 1955 && narrow) kind = u < .20f ? TRACKS : u < .40f ? SLABS : u < .52f ? GRAVEL : u < .62f ? STONES : u < .74f ? FRESH : OLD;
    else if (y < 1985) kind = u < .26f ? SLABS : u < .34f ? STONES : u < .56f ? FRESH : OLD;
    else kind = u < .20f ? SLABS : u < .36f ? STONES : u < .66f ? FRESH : OLD;
    const auto lot = [&](vec2 p) { return gTown.at(p.x, p.y) == TC_LOT; };
    struct Row {
      float s, e[2];
    };
    std::vector<Row> row;
    const vec2 side{-d.out.y, d.out.x};
    for (float s = from; s < 34; s += .75f) {
      if (!lot(d.at(s, 0))) break;
      Row q{s, {0, 0}};
      for (int k = 0; k < 2; k++) {
        const float g = k ? 1.f : -1.f;
        float e = std::max(.3f, d.half - .6f);
        while (e < d.half + .9f && lot(d.at(s, g * e))) e += .07f;
        if (e >= d.half + .9f) e = d.half + .1f;  // no lawn there but the drive next door
        q.e[k] = e;
      }
      row.push_back(q);
    }
    if (row.size() < 4) return;
    MB m = mb();
    const float lie = gTown.lotRise(d.at(row[row.size() / 2].s, 0)) + .010f + .006f * ((h.seed * 2654435761u >> 16) % 7) / 6;  // two that share a strip do not lie in one plane
    const auto band = [&](const Row &a, const Row &b, float l0, float r0, float l1, float r1, float Y) { groundQuad(m, d.at(a.s, l0), d.at(a.s, r0), d.at(b.s, r1), d.at(b.s, l1), Y, Y); };
    const unsigned stone[] = {0x6e5648, 0x6a584c, 0x745c4c};
    for (size_t i = 0; i + 1 < row.size(); i++) {
      const Row &a = row[i], &b = row[i + 1];
      if (kind != OLD) {
        const bool strip = kind == TRACKS;
        m.st = kind == FRESH ? S(0x2c2c2e, M_ASPHALT, .92f) : kind == SLABS ? S(0x8e8a80, M_SIDEWALK, .88f) : kind == STONES ? S(stone[h.seed % 3], M_BRICK, .9f, 0, .5f) : kind == GRAVEL ? S(0x77736a, M_ROCK, .95f, 0, .5f) : townGround(TC_YARD);
        band(a, b, -a.e[0], a.e[1], -b.e[0], b.e[1], lie);
        if (strip) {
          m.st = S(0x8a867c, M_SIDEWALK, .88f);
          for (float g : {-.78f, .78f}) band(a, b, g - .29f, g + .29f, g - .29f, g + .29f, lie + .010f);
        }
      }
    }
  }
  void homePaths(const TownTile &t) {
    std::vector<vec3> tree;
    for (auto &q : t.tree) tree.push_back({q.p.x, q.p.y, q.size > 132 ? .75f : .4f});
    for (auto &q : t.fixed) tree.push_back({q.p.x, q.p.y, .35f});
    for (auto &w : homeWay) {
      const TownHouse &h = *w.h;
      Rng r(h.seed * 67 + 9);
      const vec2 side{-w.out.y, w.out.x};
      const bool old = h.plan.year < 1950;
      const float half = old ? .48f : .56f;
      const auto open = [&](vec2 p, vec2 across) {
        for (float s : {-half, half})
          if (!green(p + across * s)) return false;
        for (auto &q : tree)
          if (len(vec2{q.x, q.y} - p) < half + q.z) return false;
        return true;
      };
      const auto run = [&](vec2 p, vec2 dir, float most) {  // how far over the lawn until something paved comes, below 0: never
        const vec2 across{-dir.y, dir.x};
        for (float s = .1f; s < most; s += .25f) {
          const vec2 q = p + dir * s;
          if (open(q, across)) continue;
          const TownClass c = gTown.at((q + dir * .4f).x, (q + dir * .4f).y);
          return c == TC_WALK || c == TC_PAVED || c == TC_LOT || c == TC_PATH || c == TC_APRON || c == TC_ROAD ? s + .35f : -1.f;
        }
        return -1.f;
      };
      const float straight = run(w.foot, w.out, 22);
      Drive d;
      float turn = -1, way = 1, before = .62f;
      if (houseDrive(h, d) && (straight < 0 || !old || r.chance(.25f))) {
        const vec2 c = w.foot + w.out * before;
        way = dot(d.at(3, 0) - c, side) > 0 ? 1.f : -1.f;
        turn = run(c, side * way, 11);
        if (turn > 0 && gTown.at((c + side * (way * (turn + .3f))).x, (c + side * (way * (turn + .3f))).y) != TC_LOT) turn = -1;
      }
      const bool bend = turn > 0 && (straight < 0 || straight > 5 || !old);
      if (!bend && straight < 0) continue;
      MB m = mb();
      const int kind = r.i(4);
      m.st = kind == 0 ? S(0x6a5448, M_BRICK, .9f, 0, .5f) : kind == 1 ? S(0x7e7a70, M_STONE, .9f, 0, .15f) : S(0x908c82, M_SIDEWALK, .88f);
      const auto lay = [&](vec2 p, vec2 dir, float L) {
        const vec2 a{-dir.y * half, dir.x * half};
        for (float s = 0; s < L; s += 1.2f) {
          const float e = std::min(L, s + 1.2f);
          groundQuad(m, p + dir * s - a, p + dir * s + a, p + dir * e + a, p + dir * e - a, CURB + .018f, CURB + .018f);
        }
      };
      if (bend) {
        lay(w.foot - w.out * .05f, w.out, before + half + .05f);
        lay(w.foot + w.out * before + side * (way * half), side * way, turn - half);
      } else
        lay(w.foot - w.out * .05f, w.out, straight + .05f);
    }
  }
  // What stands on the lawn in December and in October: a cone of lights, pumpkins by the path.
  void homeLawnThings(const TownTile &t) {
    for (auto &w : homeWay) {
      const HomeFest f = homeFest(*w.h);
      if (!f.lawn) continue;
      Rng r(w.h->seed * 101 + 13);
      const vec2 side{-w.out.y, w.out.x}, c = w.foot + w.out * r.r(1.2f, 2.6f) + side * (r.chance(.5f) ? r.r(1.7f, 2.8f) : -r.r(1.7f, 2.8f));
      bool ok = true;
      for (float a : {0.f, 1.57f, 3.14f, 4.71f}) ok = ok && green(c + vec2{cosf(a), sinf(a)} * .7f);
      for (auto &q : t.tree) ok = ok && len(q.p - c) > 1.3f;
      if (!ok) continue;
      MB m = mb();
      if (f.time == HT_LIGHTS) {
        const float H = r.r(1.3f, 2.1f), R = H * .3f;
        const vec3 o{c.x, CURB, c.y};
        m.st = S(0x2c3a30, M_METAL, .6f);
        m.lod = 1;
        for (int i = 0; i < 6; i++) m.cyl(o + vec3{cosf(i * TAU / 6) * R, 0, sinf(i * TAU / 6) * R}, o + vec3{0, H, 0}, .006f, .006f, 3, false);
        m.lod = 0;
        vec3 at{0, 0, 0};
        for (int i = 0; i <= 42; i++) {
          const float k = i / 42.f, a = k * TAU * 7;
          const vec3 p = o + vec3{cosf(a) * R * (1 - k), H * k + .04f, sinf(a) * R * (1 - k)};
          if (i) homeString(m, at, p, vec3{cosf(a), .2f, sinf(a)}, f.pal, .1f);
          at = p;
        }
      } else
        for (int i = 0; i < 3; i++) homePumpkin(m, {c.x + r.r(-.5f, .5f), CURB, c.y + r.r(-.5f, .5f)}, r.r(.14f, .24f), false, r.r(0, 3), r);
    }
  }
  void homeGrounds(const TownTile &t) {
    homePaths(t);
    homeLawnThings(t);
    homeWay.clear();
    for (auto &h : t.house) {
      Drive d;
      if (h.plan.style && houseDrive(h, d)) homeDrive(h, d);
    }
  }
