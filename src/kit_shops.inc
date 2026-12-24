  // ---- what the plough leaves behind the kerbs in winter. Built only once snow lies ----
  // The banks themselves are also what a wheel feels, see Snow::bank().
  struct Bank {
    vec2 a, b, n;  // along the kerb, and away from the road
    float top;
  };
  static float bankHigh(vec2 p, float far) {  // broken here and there, where people have cut through
    const float n = sinf(p.x * .31f + sinf(p.y * .13f) * 2) + sinf(p.y * .37f + sinf(p.x * .11f) * 2) + .5f * sinf(p.x * 1.3f - p.y * 1.1f);
    return smooth(-1.1f, .5f, n) * far * (1 + .35f * sinf(p.x * 5.7f + p.y * 4.9f));  // and lumpy
  }
  static std::vector<Bank> banksOf(const TownTile &t) {
    std::vector<Bank> o;
    for (vec4 e : t.edge[0]) {
      const vec2 a{e.x, e.y}, b{e.z, e.w}, d = norm(b - a), mid = (a + b) * .5f;
      vec2 n{-d.y, d.x};
      const auto land = [&](float o) {
        const TownClass k = (TownClass)t.hit(mid.x + n.x * o, mid.y + n.y * o);
        return k == TC_WALK || k == TC_GRASS || k == TC_YARD || k == TC_PAVED || k == TC_WOOD;
      };
      if (!land(.15f)) n = n * -1.f;
      if (!land(.15f) || !land(.8f)) continue;
      bool main = false;
      for (int id : gTown.roadsIn[(size_t)gTown.iz(t.z0 + 1) * gTown.nx + gTown.ix(t.x0 + 1)])
        if (const TownRoad &r = gTown.road[id]; r.rank <= 3 && !r.tunnel() && offRoad(r, mid) < r.hw + 3) {
          main = true;
          break;
        }
      o.push_back({a, b, n, main ? .45f : .28f});
    }
    return o;
  }
  static bool packedRoad(const TownRoad &r) { return r.rank > 4 && !r.tunnel() && !r.high(); }  // ploughed, never salted: driven hard and white
  // A white skin over the side streets, worn thin where the wheels run. The shader knows it as paint of kind 1; uv: metres from the middle, metres to the nearer end;
  // roughness: a tenth of its half width. Wider than the road, as asphalt often is; past the kerb the land hides it.
  void townPacked(const TownTile &t) {
    const Mark from = mark();
    MB m = mb();
    for (int id : gTown.roadsIn[(size_t)gTown.iz(t.z0 + 1) * gTown.nx + gTown.ix(t.x0 + 1)]) {
      const TownRoad &r = gTown.road[id];
      if (!packedRoad(r)) continue;
      const size_t n = r.p.size();
      const auto side = [&](size_t i) {
        const vec3 u = norm(flat(r.p[std::max<size_t>(i, 1)] - r.p[std::max<size_t>(i, 1) - 1])), v = norm(flat(r.p[std::min(i + 1, n - 1)] - r.p[std::min(i + 1, n - 1) - 1])), h = norm(u + v);
        return vec3{-h.z, 0, h.x} / std::max(.5f, dot(h, u));
      };
      float L = 0, at = 0;
      for (size_t i = 1; i < n; i++) L += len(flat(r.p[i] - r.p[i - 1]));
      const float a = std::max(1.f, gMap.node[r.n0].rx * .8f), b = std::max(1.f, gMap.node[r.n1].rx * .8f), w = std::min(9.f, r.hw + 2.5f);
      m.st = S(0x3c3c40, M_PAINT, w * .1f, 0, 1);
      for (size_t i = 1; i < n; i++) {
        const vec3 P = flat(r.p[i - 1]), D = flat(r.p[i]) - P, n0 = side(i - 1), n1 = side(i);
        const float l = len(D), s0 = std::max(0.f, a - at), s1 = std::min(l, L - b - at);
        const float was = at;
        at += l;
        if (s1 - s0 < .05f) continue;
        const int k = std::max(1, (int)ceilf((s1 - s0) / 9));
        for (int j = 0; j < k; j++) {
          const float x0 = lerp(s0, s1, (float)j / k), x1 = lerp(s0, s1, (j + 1.f) / k);
          const vec3 q = P + D * ((x0 + x1) * .5f / l);
          if (q.x < t.x0 || q.z < t.z0 || q.x >= t.x0 + Town::T || q.z >= t.z0 + Town::T) continue;
          const vec3 up{0, .012f, 0}, A = P + D * (x0 / l) + up, B = P + D * (x1 / l) + up, u = lerp(n0, n1, x0 / l) * w, v = lerp(n0, n1, x1 / l) * w;
          const float e0 = std::min(was + x0 - a, L - b - was - x0), e1 = std::min(was + x1 - a, L - b - was - x1);
          const uint32_t v0 = m.vert(A + u, {0, 1, 0}, {w, e0});
          m.vert(B + v, {0, 1, 0}, {w, e1}), m.vert(B - v, {0, 1, 0}, {-w, e1}), m.vert(A - u, {0, 1, 0}, {-w, e0});
          for (uint32_t c : {0u, 1u, 2u, 0u, 2u, 3u}) mesh.i.push_back(v0 + c);
        }
      }
    }
    drape(from);
  }
  void townBanks(const TownTile &t) {
    townPacked(t);
    MB m = mb();
    auto snow = [&](vec3 p, vec3 n, float dirt) {
      m.st = S(lerp(vec3{.86f, .88f, .92f}, vec3{.58f, .57f, .56f}, dirt), M_PLAIN, .95f);
      m.vert(p, n, {p.x, p.z});
    };
    for (const Bank &e : banksOf(t)) {
      const float L = len(e.b - e.a);
      const int k = std::max(1, (int)(L / .9f));
      const uint32_t v0 = (uint32_t)mesh.v.size();
      for (int i = 0; i <= k; i++) {
        const vec2 q = e.a + (e.b - e.a) * ((float)i / k);
        const vec3 p{q.x, CURB + gTown.lift(q.x, q.y), q.y}, o{e.n.x, 0, e.n.y}, Y{0, 1, 0};
        const float h = bankHigh(q, e.top), w = .5f + h * 1.8f;
        snow(p + o * .03f - Y * .02f, norm(o * -1.f + Y * .6f), 1);
        snow(p + o * (.03f + w * .35f) + Y * h, norm(Y - o * .15f), .12f);
        snow(p + o * (.03f + w) - Y * .02f, norm(Y + o * .5f), 0);
      }
      for (int i = 0; i < k; i++)
        for (int j = 0; j < 2; j++) {
          const uint32_t q = v0 + i * 3 + j;
          for (uint32_t c : {q, q + 1, q + 4, q, q + 4, q + 3}) mesh.i.push_back(c);
        }
    }
    // What was pushed off a parking lot: a heap on the grass past the end of a row, one for some 2500 m2. Snow only, one drives through it
    for (auto &r : gTown.stalls) {
      if (r.p.x < t.x0 + 4 || r.p.y < t.z0 + 4 || r.p.x > t.x0 + Town::T - 4 || r.p.y > t.z0 + Town::T - 4) continue;
      const int own = abs((int)(r.p.x * 7) * 31 + (int)(r.p.y * 7) * 17);
      if (own % 100 >= r.n) continue;
      const vec2 far = r.p + r.u * (r.n * TownStalls::W), in = r.v * 3.f, back = r.v * (TownStalls::D + 3.6f);
      for (vec2 c : {r.p - r.u * 3.6f + in, far + r.u * 3.6f + in, r.p + r.u * 4.f + back, far - r.u * 4.f + back}) {
        bool ok = true;
        for (int i = 0; i < 9 && ok; i++) {
          const vec2 q = i < 8 ? c + vec2{cosf(i * TAU / 8), sinf(i * TAU / 8)} * 2.9f : c;
          const TownClass k = (TownClass)t.hit(q.x, q.y);
          ok = k == TC_GRASS || k == TC_YARD;
        }
        for (auto &h : t.house)
          for (size_t i = 0; i < h.p.size() && ok; i++) {
            const vec2 a = h.p[i], e = h.p[(i + 1) % h.p.size()] - a, w = c - a;
            ok = len(w - e * clampf(dot(w, e) / std::max(.01f, dot(e, e)), 0, 1)) > 3.4f;
          }
        if (!ok) continue;
        const uint32_t v0 = (uint32_t)mesh.v.size();
        const auto at = [&](float R, float y, int i) {
          const float a = i * TAU / 10, f = R * (1 + .16f * sinf(i * 2.4f + own));
          const vec2 q = c + vec2{cosf(a), sinf(a)} * f;
          return vec3{q.x, CURB + gTown.lift(q.x, q.y) + y * (1 + .18f * sinf(i * 3.7f + own)), q.y};
        };
        for (int j = 0; j < 2; j++)
          for (int i = 0; i < 10; i++) snow(at(j ? 1.5f : 2.9f, j ? 1.15f : -.05f, i), norm(vec3{cosf(i * TAU / 10), j ? 1.6f : 1, sinf(i * TAU / 10)}), j ? .1f : .5f);
        snow(at(0, 1.8f, 0), {0, 1, 0}, 0);
        for (uint32_t i = 0; i < 10; i++) {
          const uint32_t n = (i + 1) % 10, a = v0 + i, b = v0 + n;
          for (uint32_t q : {a, a + 10, b + 10, a, b + 10, b, a + 10, v0 + 20, b + 10}) mesh.i.push_back(q);
        }
        break;
      }
    }
  }
  // ---- shops of a city pack: each has its name over its own door, in the order they stand in along the wall ----
  // Two thousand names would fill the atlas many times over: all are set from four alphabets.
  const Town::Shop *shopNow = nullptr;  // the one shopLite() is building; else a made-up one from fascias()
  const Town::Shop *shopSide = nullptr;  // the one whose side wall it is, round the corner from its door
  struct Type {
    vec4 uv[96];
    float w[96];  // in heights of a line
    float more;   // room in a line for what hangs under it, in heights
    float pad;    // that a picture is wider than its letter, on each side, in heights
  };
  static const int TYPES = 15;
  inline static Type tType[TYPES];
  static void paintTypes() {
    static const char *const font[] = {F_HELV, F_ROCK, F_FUTURA, F_COPPER, F_SCRIPT, F_BRUSH, F_COMIC, F_ROUND, F_GEO, F_THIN, F_BOOK, F_STENCIL, F_UNCIAL, F_FAT, F_MARK};
    for (int k = 0; k < TYPES; k++) {
      Type &t = tType[k];
      for (auto &w : t.w) w = .3f;
      const bool small = k > 3;
      const float px = small ? 72 : k ? 44 : 56, rim = small ? 9 : 0;
      if (small) t.more = 1.3f * 72 / 44 - 1, t.pad = rim / px, t.w[0] = .17f;  // small letters look smaller than capitals
      t.w['~' - 32] = small ? .62f : 1;
      for (const char *c = small ? "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.'-&!+" : "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.'-&"; *c; c++) {
        const char s[2] = {*c, 0};
        if (k) {
          CFStringRef fn = CFStringCreateWithCString(nullptr, font[k], kCFStringEncodingUTF8), str = CFStringCreateWithCString(nullptr, s, kCFStringEncodingUTF8);
          CTFontRef f = CTFontCreateWithName(fn, 44, nullptr);
          const void *ks[] = {kCTFontAttributeName}, *vs[] = {f};
          CFDictionaryRef d = CFDictionaryCreate(nullptr, ks, vs, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
          CFAttributedStringRef a = CFAttributedStringCreate(nullptr, str, d);
          CTLineRef ln = CTLineCreateWithAttributedString(a);
          t.w[*c - 32] = ((float)CTLineGetTypographicBounds(ln, nullptr, nullptr, nullptr) + (small ? 0 : 3)) / px;
          CFRelease(ln);
          CFRelease(a);
          CFRelease(d);
          CFRelease(f);
          CFRelease(fn);
          CFRelease(str);
          t.uv[*c - 32] = gAtlas.add((int)ceilf(t.w[*c - 32] * px + 2 * rim), (int)px, [&](Paint &p) { p.text(s, font[k], 44, p.w * .5f, px * .5f, 0xffffff, p.w - 1); });
        } else
          t.w[*c - 32] = letterW(*c), t.uv[*c - 32] = tLetter[*c - 32];
      }
    }
  }
  static float typeW(const Type &t, const std::string &s, float h) {
    float w = 0;
    for (char c : s) w += (c >= 32 && c < 127 ? t.w[c - 32] : .3f) * h;
    return w;
  }
  static void typeSet(MB &m, const Type &t, const std::string &s, float x, float y, float z, float h, unsigned ink, float emis) {  // its middle at (x, y)
    float at = x - typeW(t, s, h) * .5f;
    int no = 0;
    for (char c : s) {
      if (c < 32 || c > 126) continue;
      const float q = t.w[c - 32] * h;
      if (t.uv[c - 32].z > 0) decal(m, {at - t.pad * h, y - h * .5f, z + (t.pad > 0 ? .002f * (no++ & 1) : 0)}, {q + 2 * t.pad * h, 0, 0}, {0, h, 0}, t.uv[c - 32], emis, rgb(ink));
      at += q;
    }
  }
  // A name as large as fits w x h, on two lines where that makes it larger.
  static void shopName(MB &m, const char *name, int type, float x, float y, float z, float w, float h, unsigned ink, float emis = .06f, bool wrap = true) {
    type = clampi(type, 0, TYPES - 1);
    const Type &t = tType[type];
    std::string s = name;
    if (type < 4)
      for (char &c : s) c = (char)toupper((unsigned char)c);  // these have capitals only
    h *= 1 + t.more;
    float one = std::min(h, w / std::max(.1f, typeW(t, s, 1))), two = 0;
    size_t cut = 0;
    for (size_t i = s.find(' '); wrap && i != std::string::npos; i = s.find(' ', i + 1))
      if (const float q = std::min(h * .55f, w / std::max(typeW(t, s.substr(0, i), 1), typeW(t, s.substr(i + 1), 1))); q > two) two = q, cut = i;
    if (two > one * 1.2f) {
      typeSet(m, t, s.substr(0, cut), x, y + two * .43f, z, two, ink, emis);
      typeSet(m, t, s.substr(cut + 1), x, y - two * .43f, z, two, ink, emis);
    } else
      typeSet(m, t, s, x, y, z, one, ink, emis);
  }
  // Board, letters and trim by the name: every branch of a chain gets the same. Chains draw from a list of their own, in colours none of the known ones wears.
  static Fascia shopLook(const char *name, char trade) {
    struct C {
      unsigned bg, fg, trim;
    };
    static const C own[] = {{0x1d3a2c, 0xf0e6c8, 0xb89858}, {0x7a2a24, 0xf4ead0, 0xd8c8a0}, {0x24344e, 0xf0ece0, 0xa8b4c0}, {0xe8e2d2, 0x2a2622, 0x8a4a3a}, {0x1e1e22, 0xf0ece4, 0x8a8a8c}, {0xd8a838, 0x2a2018, 0x5a3a20},
                            {0x2f6a78, 0xf4f4ec, 0xd8d8cc}, {0x5a3a28, 0xf0dcb4, 0xc8a060}, {0xf2efe6, 0x8a2a28, 0x8a2a28}, {0x3f5f3a, 0xf4f0dc, 0xd8d0a8}, {0x8a4a68, 0xf8ecec, 0xe8d0d8}, {0xc8602c, 0xfaf2e2, 0x5a2a1a},
                            {0xf0ece0, 0x24446a, 0x24446a}, {0x3a3a44, 0xe8c878, 0xe8c878}, {0x9ab0a8, 0x20302c, 0xf0f0e8}, {0x641e2e, 0xe8d8b8, 0xc8a878}, {0xb8c8d4, 0x20283a, 0x20283a}, {0x2a5a58, 0xf0e8d0, 0xe0b060}},
                   chain[] = {{0x4a2f50, 0xf0e6d0, 0xb8a080}, {0x24505a, 0xf2e6d2, 0xd89868}, {0x6e5232, 0xf6ecd8, 0x33261a}, {0x2c2e33, 0xc8d8d0, 0x88a098}, {0x6f7e68, 0xfaf6ea, 0x35402f},
                              {0x8e5a44, 0xf8eee0, 0x40302a}, {0x7a5e78, 0xf6eef4, 0x40304a}, {0xcfc5ae, 0x33302a, 0x7a6a50}, {0x414a2c, 0xece4c0, 0xb0a868}, {0x5c6674, 0xf4f2ec, 0xd0a878}};
    if (trade == 'm') return {trade, name, "", 0xa8201c, 0xf6f0e0, 0xd8b050, 2, 5};  // firefighters
    if (trade == 'i') return {trade, name, "", 0x1f3a34, 0xf2efe4, 0x9a9e98, 2, 5};   // what belongs to everybody
    unsigned h = 2166136261u;
    for (const char *c = name; *c; c++) h = (h ^ (uint8_t)*c) * 16777619u;
    h ^= h >> 15;
    const bool ch = trade < 'a';
    const C &c = ch ? chain[h % 10] : own[h % 18];
    return {(char)(trade | 32), name, "", c.bg, c.fg, c.trim, (int)(h >> 8) % 4, 5};
  }
  static Fascia shopLook(const Town::Shop &s) {
    Fascia f = shopLook(gTown.text(s.name), s.trade);
    if (const TownLook *k = gTown.front(s.name)) {  // as it is
      f.bg = k->ink("bg", f.bg);
      f.fg = k->ink("fg", f.fg);
      f.trim = k->ink("trim", f.trim);
      f.font = clampi((int)k->num("font", f.font), 0, TYPES - 1);
      f.awn = k->has("awn") ? (int)k->ink("awn", 0) : -1;
      if (k->has("say")) f.name = k->get("say");
    }
    return f;
  }
  static std::vector<int> shopsOn(const TownHouse &h, int wall) {
    std::vector<int> o;
    for (size_t i = 0; i < h.shop.size(); i++)
      if (h.shop[i].wall == wall) o.push_back((int)i);
    return o;
  }
  // The bays Town::settle() has dealt out; deal(k) fills those nobody has: art below zero is shop -1 - art of the house.
  template <class F>
  static std::vector<Module> shopBays(const TownHouse &h, const std::vector<int> &s, float w, F &&deal) {
    const int k = std::max(1, h.shop[s[0]].bays);
    std::vector<int> art(k, 1 << 20);
    for (int i : s) art[std::min(k - 1, h.shop[i].bay)] = -1 - i;
    std::vector<Module> o;
    if (h.shop[s[0]].share > 0) {
      for (int i : s) o.push_back({MD_SHOP, (h.shop[i].x - h.shop[i].share * .5f) * w, h.shop[i].share * w, -1 - i});
      return o;
    }
    for (int j = 0; j < k; j++) o.push_back({MD_SHOP, j * w / k, w / k, art[j] < 0 ? art[j] : deal(j)});
    return o;
  }
  // One shop has the whole of a wide low wall: a portal in its colours with large letters, and doors under it.
  void bigShop(MB &m, const Town::Shop &s, const Lot &l, float w, float H, float y0) {  // y0: of the ground at the doors
    Fascia f = shopLook(s);
    if (worn.set) {  // a plain wall round the doors, the colour is in the letters
      const Fascia g = wornLook(f, s.trade < 'a');
      f.bg = worn.ink("face", 0xd8d0c0), f.trim = worn.ink("crown", 0xe4dfd2);
      f.fg = light(f.bg) > .5f ? light(g.bg) < .4f ? g.bg : 0x26262a : 0xf4f2ec;
    }
    const float p = std::min(w * .42f, worn.set ? worn.num("pw", 12) * .5f : 8.f), c = clampf(s.x * w, p + .3f, w - p - .3f), top = H + (worn.set ? worn.num("raise", 1.8f) : 1.1f), door = y0 + std::min(3.f, H * .5f), z = .5f;
    m.st = wallOf(l);
    flatWall(m, 0, w, 0, H);
    m.st = S(rgb(f.bg) * .8f, M_STONE, .75f, 0, .4f);  // its colour goes on along the wall
    if (H > 4)
      for (vec2 q : {vec2{0, c - p}, vec2{c + p, w}})
        if (q.y - q.x > 1) m.bbox({q.x, H - 1.15f, 0}, {q.y, H - .6f, .13f}, 16);
    m.st = S(f.bg, M_PLAIN, .6f);
    for (float q : {-1.f, 1.f}) {
      const float a = q < 0 ? c - p : c + p - 1.1f;
      m.bbox({a, y0 - 1, -.02f}, {a + 1.1f, door, z}, 16);
      hold(m, {a, y0, 0}, {a + 1.1f, door, z}, SF_BRICK, false);
    }
    m.bbox({c - p, door, -.4f}, {c + p, top, z}, 0);
    m.st = S(f.trim, M_PLAIN, .6f);
    m.bbox({c - p - .1f, top, -.5f}, {c + p + .1f, top + .18f, z + .1f}, 0);
    m.st = S(0xffffff, M_SHOPWIN, .1f);
    const float a = c - p + 1.1f, b = c + p - 1.1f, u = windowRoom(&s, abs((int)(l.seed * 4)) & 3) + 3;
    m.quadUV({a, y0, .06f}, {b, y0, .06f}, {b, door, .06f}, {a, door, .06f}, {u, 0, u + b - a, door - y0});
    if (!farView) {
      m.st = S(0x2a2c2e, M_METAL, .5f, 0, .4f);
      for (int i = 0, n = std::max(2, (int)((b - a) / 1.6f)); i <= n; i++) m.bbox({lerp(a, b, (float)i / n) - .035f, y0, .06f}, {lerp(a, b, (float)i / n) + .035f, door, .14f}, 28);
      m.bbox({a, y0 + 2.2f, .06f}, {b, y0 + 2.28f, .13f}, 16);
      m.st = S(rgb(l.trim) * .8f, M_STONE, .8f, 0, 1);
      if (c - p > .4f) m.bbox({0, 0, 0}, {c - p, .8f, .07f}, 16 | 4);
      if (w - c - p > .4f) m.bbox({c + p, 0, 0}, {w, .8f, .07f}, 16 | 4);
    }
    shopName(m, gTown.text(s.name), f.font, c, (door + top) * .5f, z + (farView ? .5f : .07f), 2 * p - 1, std::min(1.5f, (top - door) * .62f), f.fg, .12f);  // from afar too: it is what one steers by
  }
  // Boards on a wall that is no shop front: offices, flats, landmarks.
  void shopBoards(const TownHouse &h, float up) {
    if (h.shop.empty() || farView || h.y0 > 0) return;
    const TownLook *k = &gTown.looks[h.look];
    if (!k->has("facade"))
      if (const TownLook *q = townUsual(h)) k = q;
    const float z = std::max(.1f, std::max(k->num("pd", 0), k->num("out", k->has("facade") ? .25f : 0)) + .06f), y = std::min(up, h.H - 1);
    townWalls(h, [&](MB &m, float w, int e, vec3, vec3) {
      float from = .2f;
      for (int i : shopsOn(h, e)) {
        const Town::Shop &s = h.shop[i];
        const Fascia f = shopLook(s);
        if (s.trade == 'm' && y > 2.6f) {  // doors of the engines
          const int n = std::min(4, (int)((w - .8f) / 4.2f));
          for (int k = 0; k < n; k++) {
            const float a = w * .5f + (k - n * .5f) * 4.2f + .3f, t = y - .25f;
            m.st = S(0xe8e4da, M_PLAIN, .6f);
            m.bbox({a - .14f, 0, 0}, {a + 3.74f, t + .14f, z * .3f}, 16);
            m.st = S(0xa02018, M_METAL, .45f, 0, .2f);
            for (int q = 0; q < 5; q++) m.bbox({a, t * q / 5 + .02f, 0}, {a + 3.6f, t * (q + 1) / 5 - .02f, z}, 16);
            m.st = S(0x20282e, M_METAL, .1f, 0, .5f);
            for (int q = 0; q < 3; q++) m.bbox({a + .3f + q * 1.1f, t * .64f, 0}, {a + 1.1f + q * 1.1f, t * .76f, z + .03f}, 16);
          }
        }
        const float q = std::min(w - .4f, clampf(typeW(tType[f.font], gTown.text(s.name), .42f) + .5f, 1.8f, 6.5f)), x = std::max(from, clampf(s.x * w - q * .5f, .2f, w - q - .2f));
        if (x + q > w - .1f || q < 1.2f) continue;
        from = x + q + .3f;
        m.st = S(f.bg, M_PLAIN, .55f);
        m.bbox({x, y, 0}, {x + q, y + .72f, z}, 0);
        m.st = S(f.trim, M_PLAIN, .55f);
        m.bbox({x - .03f, y - .05f, 0}, {x + q + .03f, y, z + .03f}, 0);
        shopName(m, gTown.text(s.name), f.font, x + q * .5f, y + .36f, z + .04f, q - .3f, .5f, f.fg);
      }
    });
  }
  // A business in a house has a board on the lawn.
  void shopLawn(const TownHouse &h) {
    if (h.shop.empty() || farView) return;
    townWalls(h, [&](MB &, float w, int e, vec3 o, vec3 r) {
      const vec3 out = cross(r, vec3{0, 1, 0});
      int k = 0;
      for (int i : shopsOn(h, e)) {
        const Town::Shop &s = h.shop[i];
        for (float d = 5; d > 1.2f; d -= .5f) {
          const vec3 p = o + r * std::max(1.f, w - 1.3f - k * 2.2f) + out * d;
          bool clear = true;
          for (float q : {-1.f, 0.f, 1.f})
            for (float f : {-.6f, 1.2f}) {
              const vec3 c = p + r * q + out * f;
              const TownClass t = gTown.at(c.x, c.z);
              clear &= t == TC_GRASS || t == TC_YARD || t == TC_PAVED || t == TC_WOOD;
            }
          if (!clear) continue;
          prop(PR_LAWNSIGN, p, atan2f(r.z, r.x), (uint32_t)s.name | (uint32_t)(uint8_t)s.trade << 16);
          break;
        }
        if (++k > 1) break;
      }
    });
  }
  void shopCanopy(const TownHouse &h, const TownBox &b, float y) {  // petrol: the name on both long sides of the roof over the pumps
    if (h.shop.empty()) return;
    const Fascia f = shopLook(h.shop[0]);
    for (float s : {-1.f, 1.f})
      for (int side = 0; side < 2; side++) {
        const float a = side ? b.b : b.a, d = side ? b.a : b.b;
        const vec2 n = side ? b.u * s : vec2{-b.u.y, b.u.x} * s, r{n.y, -n.x};
        const vec2 c = b.c + n * d - r * a;
        MB m = facade({c.x, 0, c.y}, {r.x, 0, r.y}, {n.x, 0, n.y});
        m.st = S(f.bg, M_PLAIN, .5f);
        m.bbox({-.06f, y + .12f, -.02f}, {2 * a + .06f, y + .84f, .08f}, 16);
        if (!farView && !side) shopName(m, gTown.text(h.shop[0].name), f.font, a, y + .48f, .12f, 2 * a - 1, .62f, f.fg, .2f);
      }
  }
