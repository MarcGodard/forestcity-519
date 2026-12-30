  // Part of Kit. The width of a leaf is between the jambs, like the solid that falls with it.
  static int yardKind(int style) {
    return style < 4 ? PR_FENCE + style : style == 4 ? int(PR_FENCE3) : PR_VINYL + style - 5;
  }
  static Finish yardTimber(int style) {
    return S(style == 1 ? 0x928a7d : style == 8 ? 0x946c4b : 0xac8057, M_WOOD, .83f);
  }
  static void yardPost(MB &m, int style, float x) {
    const float h = PROPS[PR_ENDPOST + style].h;
    if (style == 2 || style == 4) {
      m.st = S(0x858d91, M_METAL, .42f, 0, .56f);
      m.cyl({x, -.09f, 0}, {x, h - .025f, 0}, .034f, .034f, 6, false);
      m.cyl({x, h - .03f, 0}, {x, h, 0}, .042f, .029f, 6);
      return;
    }
    const bool white = style == 5 || style == 7, black = style == 6 || style == 8;
    const float w = style == 6 ? .035f : style == 5 ? .064f : .055f;
    m.st = white ? S(0xdcdcd6, M_PLAIN, .4f) : black ? S(0x242528, M_METAL, .4f) : yardTimber(style);
    const size_t at = m.out->v.size();
    m.bbox({x - w, -.1f, -w}, {x + w, h - .024f, w}, 4 | 8);
    if (m.st.mat == M_WOOD)
      for (size_t i = at; i < m.out->v.size(); i++) std::swap(m.out->v[i].uv.x, m.out->v[i].uv.y);
    if (!white) m.st = S(0x29282a, M_METAL, .42f);
    m.box({x, h - .012f, 0}, {w + .009f, .012f, w + .009f}, 4);
  }
  static void yardBoards(MB &m, int style, float r, float bottom, float h, bool leaf) {
    const bool vinyl = style == 5, slats = style == 8;
    const Finish wood = yardTimber(style), white = S(0xe2e1db, M_PLAIN, .45f), dark = S(0x292a2c, M_METAL, .4f);
    const float top = h - (leaf ? .08f : .023f), d = vinyl ? .033f : .019f;
    if (vinyl) {
      m.st = S(0xdddcd5, M_PLAIN, .52f);
      m.box({0, (top + bottom) * .5f, 0}, {r, (top - bottom) * .5f, d}, 4 | 8);
      m.st = S(0xadaea9);
      int n = int(2 * r / .2f + .5f);
      for (int i = 1; i < n; i++) {
        float x = r * (2.f * i / n - 1);
        m.bbox({x - .004f, bottom, -d - .002f}, {x + .004f, top, d + .002f}, 15);
      }
    } else {
      m.st = wood;
      const size_t at = m.out->v.size();
      m.bbox({-r, bottom, -d}, {r, top, d}, leaf ? 0 : 1 | 2);
      // Grain runs with the cut. One face covers all the boards in a bay.
      if (!slats)
        for (size_t i = at; i < m.out->v.size(); i++) std::swap(m.out->v[i].uv.x, m.out->v[i].uv.y);
    }
    m.st = vinyl ? white : slats ? dark : S(wood.col * .84f, M_WOOD, .84f);
    if (slats && !leaf) m.box({0, h * .5f, 0}, {.023f, h * .5f, .035f}, 4 | 8);
    for (float y : {top - .047f, bottom + .107f})
      m.box({0, y, 0}, {r, slats ? .025f : .052f, d + .021f}, leaf ? 0 : 1 | 2);
    if (!leaf && !vinyl) m.box({0, h - .015f, 0}, {r, .018f, .052f}, 1 | 2 | 4);
  }
  static void yardBars(MB &m, int style, float r, float bottom, float h) {
    const bool iron = style == 6;
    m.st = iron ? S(0x1e2022, M_METAL, .35f) : style == 7 ? S(0xdad9ce) : yardTimber(style);
    const float w = iron ? .011f : .045f, d = iron ? .011f : .014f;
    const int n = int(2 * r / (iron ? .117f : .15f));
    for (int i = 0; i < n; i++) {
      const float x = r * ((2.f * i + 1) / n - 1);
      if (iron) {
        m.bbox({x - w, bottom, -d}, {x + w, h - .025f, d}, 4 | 8);
      } else {
        const float y = h - .06f;
        m.bbox({x - w, bottom, -d}, {x + w, y, d}, 4 | 8);
        for (float s : {-1.f, 1.f}) {
          m.quad({x - s * w, y, s * d}, {x + s * w, y, s * d}, {x, h, s * d}, {x, h, s * d});
          m.quad({x + s * w, y, s * d}, {x + s * w, y, -s * d}, {x, h, -s * d}, {x, h, s * d});
        }
      }
    }
    for (float y : {bottom + .09f, h - (iron ? .029f : .21f)})
      m.box({0, y, iron ? 0.f : -.034f}, {r, iron ? .022f : .043f, .022f});
    if (iron) m.box({0, h - .17f, 0}, {r, .014f, .018f}, 1 | 2);
  }
  static void yardWire(MB &m, float r, float bottom, float h, bool leaf) {
    m.st = S(0x939a9c, M_METAL, .42f, 0, .54f);
    for (float y : {bottom, h - .026f}) m.cyl({-r, y, 0}, {r, y, 0}, .021f, .021f, 5, leaf);
    if (leaf)
      for (float x : {-.978f * r, .978f * r}) m.cyl({x, bottom, 0}, {x, h - .026f, 0}, .021f, .021f, 6);
    m.st = S(0x939a9e, M_FENCE, .45f, 0, 1);
    m.quadUV({-r, bottom, 0}, {r, bottom, 0}, {r, h - .026f, 0}, {-r, h - .026f, 0}, {0, 0, 2 * r, h - .026f - bottom});
  }
  static void yardHardware(MB &m, int style, float r, float h, bool wire) {
    const bool iron = style == 6;
    const Finish black = S(0x242426, M_METAL, .4f, 0, .3f);
    m.st = wire ? S(0x838c90, M_METAL, .4f, 0, .6f) : iron || style == 8 ? black : style == 5 || style == 7 ? S(0xd6d6cb) : yardTimber(style);
    const float y = std::min(h - .15f, 1.06f), z = wire || iron ? -.02f : -.062f;
    if (!wire)
      for (float x : {-.95f * r, .95f * r}) m.box({x, h * .5f, 0}, {.05f * r, h * .5f - .09f, .044f});
    if (wire || iron) {
      m.cyl({-r + .05f, .19f, z}, {r - .05f, h - .19f, z}, .011f, .011f, 5, false);
    } else {
      const mat4 X = m.X;
      const float dx = r - .05f, dy = h * .5f - .19f;
      m.X = X * mTrans({0, h * .5f, z}) * mQuat(qaxis({0, 0, 1}, atan2f(dy, dx)));
      m.box({0, 0, 0}, {sqrtf(dx * dx + dy * dy), .05f, .018f});
      m.X = X;
    }
    m.st = black;
    for (float b : {.26f, h - .27f}) {
      m.cyl({-r - .015f, b - .06f, .042f}, {-r - .015f, b + .06f, .042f}, .017f, .017f, 5);
      m.box({-r + .073f, b, .048f}, {.098f, .026f, .008f});
    }
    m.box({r - .026f, y, .047f}, {.076f, .018f, .014f});
    m.box({r - .089f, y - .06f, .049f}, {.02f, .115f, .005f});
    m.box({r - .09f, y - .07f, .11f}, {.012f, .082f, .012f});
    for (float at : {y, y - .14f}) m.box({r - .09f, at, .074f}, {.012f, .012f, .026f}, 16 | 32);
  }
  // Broken stems at the row, boughs thrown over the grass to both sides.
  void crushedHedge() {
    MB m = mb();
    Rng q(67);
    const float r = PROPS[PR_CRUSHED].r;
    const vec3 leaf = rgb(0x34492a), wood = rgb(0x5a4632);
    for (int i = 0; i < 15; i++) {
      const float side = i & 1 ? 1.f : -1.f, x = -r + 2 * r * (i + q.r(.2f, .8f)) / 15, up = q.r(.12f, .75f), L = q.r(.22f, .62f);
      const vec3 g = norm(vec3{q.r(-.6f, .6f), up, side}), o{x, -.03f, q.r(-.12f, .12f)};
      m.st = S(wood * q.r(.7f, 1.25f), M_WOOD, .9f);
      m.cyl(o, o + g * L, q.r(.010f, .017f), .005f, 5);
      if (i % 3 == 0) m.st = S(rgb(0xb79a6c), M_WOOD, .8f), m.cyl(o + g * L, o + g * (L + .012f), .008f, .001f, 5);  // fresh where it broke
    }
    for (int i = 0; i < 116; i++) {
      const float side = i & 1 ? 1.f : -1.f, x = -r + 2 * r * (i + q.r(0, 1)) / 116, out = q.r(0, .38f), s = q.r(.22f, .44f);
      const vec3 g = norm(vec3{q.r(-.9f, .9f), q.r(-.05f, .75f), side}), w = norm(cross(g, norm(vec3{q.r(-.35f, .35f), 1, q.r(-.35f, .35f)})));
      const vec3 o{x, q.r(.02f, .16f) * (1 - out), side * out - side * .10f};
      m.st = S(leaf * q.r(.55f, 1.1f), M_LEAF, .9f, 0, LEAF_BOUGH);
      leafCard(m, o, g * s, w * (s * .62f), {0, s * .16f, 0}, [&](vec3) { return norm(vec3{0, 1, side * .3f}); }, [&](vec3 v) { return lerp(.5f, 1.f, sat(v.y * 4)); }, 1);
    }
  }
  void yardPanel(int k) {
    MB m = mb();
    const bool post = k >= PR_ENDPOST, leaf = !post && k >= PR_WICKET;
    const int style = k >= PR_WICKET ? (k - PR_WICKET) % 9 : k >= PR_VINYL ? k - PR_VINYL + 5 : k == PR_FENCE3 ? 4 : k - PR_FENCE;
    const float r = PROPS[k].r, h = PROPS[k].h, bottom = leaf ? .105f : .043f;
    const bool wire = style == 2 || style == 4, metal = wire || style == 6;
    if (post) yardPost(m, style, 0);
    else if (k == PR_FENCE_END) {
      Rng q(61);
      clipped({-r - .03f, 0}, {r + .03f, 0}, .36f, 1.42f, 0x34492a, q, 0);
    } else {
      if (wire) yardWire(m, r, bottom, h, leaf);
      else if (style == 6 || style == 7 || style == 3) yardBars(m, style, r, bottom, h);
      else yardBoards(m, style, r, bottom, h, leaf);
      if (leaf) yardHardware(m, style, r, h, wire);
      else {
        yardPostStart = m.out->v.size();
        yardPost(m, style, -r);
      }
    }
    solid(SOL_BOX, {0, 0, 0}, {r, 0, k == PR_FENCE_END ? .3f : .055f}, 0, 0, h, h,
          k == PR_FENCE_END ? SF_GRASS : metal ? SF_METAL : SF_WOOD, post || metal || style == 7);
  }
  void yardSpan(int k, vec2 a, vec2 b) {
    const vec2 d = b - a, p = (a + b) * .5f;
    const float low = gTown.lift(a.x, a.y), high = gTown.lift(b.x, b.y);
    prop(k, {p.x, CURB + (high + low) * .5f - gTown.lift(p.x, p.y), p.y}, atan2f(d.y, d.x));
    props.back().size.x = len(d) * .5f / PROPS[k].r;
    props.back().lean.x = (high - low) * .5f;
  }
  void yardGate(int style, vec2 a, vec2 b, bool pair, bool open) {
    const float width = len(b - a) * (pair ? .5f : 1) - (pair ? .087f : .15f);
    if (width < .35f) return;
    const vec2 d = norm(b - a), out{-d.y, d.x};
    for (int i = 0; i < (pair ? 2 : 1); i++) {
      const vec2 u = d * (i ? -1.f : 1.f), hinge = (i ? b : a) + (open ? out * .098f : u * .075f);
      const vec2 along = open ? out * .6f - u * .8f : u;
      yardSpan((width > 1.62f ? PR_WIDE : PR_WICKET) + style, hinge, hinge + along * width);
      props.back().lean.y = float(i);  // hardware on the same face of both leaves
    }
  }
  void townFences(const TownTile &t) {
    using F = TownTile::Fence;
    const auto clear = [&](vec2 p) {
      if (doorstep(p) || oddClear(p) || Mall::approach(p)) return false;
      if (const float up = gTown.roadOver(p); up > .15f && up < 2.4f) return false;  // it would stick out of the asphalt of a bridge or its ramp
      for (auto &q : gTown.patios) {
        const vec2 d = p - q.p;
        if (fabsf(dot(d, q.out)) < q.depth * .5f + 1.35f && fabsf(cross2(d, q.out)) < q.width * .5f + 1.35f) return false;
      }
      return true;
    };
    // Each bay brings its first post. Only a free end or a gate needs another.
    std::set<std::array<int, 2>> posts;
    const auto key = [](vec2 p) { return std::array<int, 2>{int(lroundf(p.x * 32)), int(lroundf(p.y * 32))}; };
    struct End { vec2 p; int style; float yaw; };
    std::vector<End> ends;
    // The mapped runs at Saint Mary's are open iron pickets along Lyle.
    vec2 gate{}, out{};
    float frontage = 0;
    for (const auto &h : t.house)
      if (h.kind == TB_CHURCH && gTown.looks[h.look].has("mary")) {
        const TownFront front = townFront(h, gTown.looks[h.look], true);
        const vec3 p = front.at(front.a, 0, 0);
        gate = {p.x, p.z}, out = {front.X.m[0], front.X.m[2]}, frontage = front.b + 1;
      }
    const auto iron = [&](const TownTile::Fence &q) {
      const vec2 mid = (q.a + q.b) * .5f - gate;
      return frontage > 0 && dot(mid, out) > 1 && dot(mid, out) < 10 && fabsf(cross2(mid, out)) < frontage;
    };
    for (auto &q : t.fence) {
      const int kind = q.kind & F::STYLE, style = kind == 2 && iron(q) ? 6 : kind;
      if (style > 8 || walled(q)) continue;
      const vec2 d = q.b - q.a;
      const float L = len(d), yaw = atan2f(d.y, d.x);
      if (L < .12f) continue;
      if (q.kind & (F::WICKET | F::DOUBLE)) {
        if (!clear((q.a + q.b) * .5f)) continue;
        yardGate(style, q.a, q.b, q.kind & F::DOUBLE, q.kind & F::OPEN);
        ends.push_back({q.a, style, yaw});
        ends.push_back({q.b, style, yaw});
        continue;
      }
      const int n = std::max(1, (int)lroundf(L / 2.4f));
      bool row = false;
      for (int i = 0; i < n; i++) {
        const vec2 a = q.a + d * (float(i) / n), b = q.a + d * (float(i + 1) / n), p = (a + b) * .5f;
        const TownClass on = gTown.at(p.x, p.y);
        if (on == TC_WALK || on == TC_PATH || on == TC_ROAD || !clear(p)) {
          if (row) ends.push_back({a, style, yaw});
          row = false;
          continue;
        }
        yardSpan(yardKind(style), a, b);
        if (style != 3 && !row) posts.insert(key(a));
        row = style != 3;
      }
      if (row) ends.push_back({q.b, style, yaw});
    }
    for (auto &e : ends)
      if (posts.insert(key(e.p)).second) prop(PR_ENDPOST + e.style, {e.p.x, CURB, e.p.y}, e.yaw);
  }
