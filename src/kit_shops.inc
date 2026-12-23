  // ---- shops of a city pack: each has its name over its own door, in the order they stand in along the wall ----
  // Two thousand names would fill the atlas many times over: all are set from four alphabets.
  const Town::Shop *shopNow = nullptr;  // the one shopLite() is building; else a made-up one from fascias()
  struct Type {
    vec4 uv[96];
    float w[96];  // in heights of a line
  };
  inline static Type tType[4];
  static void paintTypes() {
    static const char *const font[] = {F_HELV, F_ROCK, F_FUTURA, F_COPPER};
    for (int k = 0; k < 4; k++) {
      Type &t = tType[k];
      for (auto &w : t.w) w = .3f;
      for (const char *c = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.'-&"; *c; c++) {
        const char s[2] = {*c, 0};
        const float px = k ? 44 : 56;
        if (k) {
          CFStringRef fn = CFStringCreateWithCString(nullptr, font[k], kCFStringEncodingUTF8), str = CFStringCreateWithCString(nullptr, s, kCFStringEncodingUTF8);
          CTFontRef f = CTFontCreateWithName(fn, 44, nullptr);
          const void *ks[] = {kCTFontAttributeName}, *vs[] = {f};
          CFDictionaryRef d = CFDictionaryCreate(nullptr, ks, vs, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
          CFAttributedStringRef a = CFAttributedStringCreate(nullptr, str, d);
          CTLineRef ln = CTLineCreateWithAttributedString(a);
          t.w[*c - 32] = ((float)CTLineGetTypographicBounds(ln, nullptr, nullptr, nullptr) + 3) / px;
          CFRelease(ln);
          CFRelease(a);
          CFRelease(d);
          CFRelease(f);
          CFRelease(fn);
          CFRelease(str);
          t.uv[*c - 32] = gAtlas.add((int)ceilf(t.w[*c - 32] * px), (int)px, [&](Paint &p) { p.text(s, font[k], 44, p.w * .5f, 22, 0xffffff, p.w - 1); });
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
    for (char c : s) {
      if (c < 32 || c > 126) continue;
      const float q = t.w[c - 32] * h;
      if (t.uv[c - 32].z > 0) decal(m, {at, y - h * .5f, z}, {q, 0, 0}, {0, h, 0}, t.uv[c - 32], emis, rgb(ink));
      at += q;
    }
  }
  // A name as large as fits w x h, on two lines where that makes it larger.
  static void shopName(MB &m, const char *name, int type, float x, float y, float z, float w, float h, unsigned ink, float emis = .06f) {
    const Type &t = tType[type];
    const std::string s = name;
    float one = std::min(h, w / std::max(.1f, typeW(t, s, 1))), two = 0;
    size_t cut = 0;
    for (size_t i = s.find(' '); i != std::string::npos; i = s.find(' ', i + 1))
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
  static Fascia shopLook(const Town::Shop &s) { return shopLook(gTown.text(s.name), s.trade); }
  static std::vector<int> shopsOn(const TownHouse &h, int wall) {
    std::vector<int> o;
    for (size_t i = 0; i < h.shop.size(); i++)
      if (h.shop[i].wall == wall) o.push_back((int)i);
    return o;
  }
  // Bays of about `unit` metres. The real ones stand where they are mapped, deal(k) fills the others: art below zero is shop -1 - art of the house.
  template <class F>
  static std::vector<Module> shopBays(const TownHouse &h, std::vector<int> s, float w, float unit, F &&deal) {
    const int most = std::max(1, (int)(w / 3.5f));
    while ((int)s.size() > most) s.erase(s.begin() + s.size() / 2);
    const int n = (int)s.size(), k = std::max(std::max(1, n), std::min(most, (int)roundf(w / unit)));
    std::vector<int> art(k, 1 << 20);
    for (int i = 0, last = -1; i < n; i++) {
      last = std::min(k - (n - i), std::max(last + 1, (int)(h.shop[s[i]].x * k)));
      art[last] = -1 - s[i];
    }
    std::vector<Module> o;
    for (int j = 0; j < k; j++) o.push_back({MD_SHOP, j * w / k, w / k, art[j] < 0 ? art[j] : deal(j)});
    return o;
  }
  // One shop has the whole of a wide low wall: a portal in its colours with large letters, and doors under it.
  void bigShop(MB &m, const Town::Shop &s, const Lot &l, float w, float H) {
    const Fascia f = shopLook(s);
    const float p = std::min(w * .42f, 8.f), c = clampf(s.x * w, p + .3f, w - p - .3f), top = H + 1.1f, door = std::min(3.f, H * .5f), z = .5f;
    m.st = wallOf(l);
    flatWall(m, 0, w, 0, H);
    m.st = S(f.bg, M_PLAIN, .6f);
    for (float q : {-1.f, 1.f}) {
      const float a = q < 0 ? c - p : c + p - 1.1f;
      m.bbox({a, 0, -.02f}, {a + 1.1f, door, z}, 16);
      hold(m, {a, 0, 0}, {a + 1.1f, door, z}, SF_BRICK, false);
    }
    m.bbox({c - p, door, -.4f}, {c + p, top, z}, 0);
    m.st = S(f.trim, M_PLAIN, .6f);
    m.bbox({c - p - .1f, top, -.5f}, {c + p + .1f, top + .18f, z + .1f}, 0);
    m.st = S(0xffffff, M_SHOPWIN, .1f);
    const float a = c - p + 1.1f, b = c + p - 1.1f, u = 9 * 25.2f + 3;
    m.quadUV({a, 0, .06f}, {b, 0, .06f}, {b, door, .06f}, {a, door, .06f}, {u, 0, u + b - a, door});
    if (!farView) {
      m.st = S(0x2a2c2e, M_METAL, .5f, 0, .4f);
      for (int i = 0, n = std::max(2, (int)((b - a) / 1.6f)); i <= n; i++) m.bbox({lerp(a, b, (float)i / n) - .035f, 0, .06f}, {lerp(a, b, (float)i / n) + .035f, door, .14f}, 28);
      m.bbox({a, 2.2f, .06f}, {b, 2.28f, .13f}, 16);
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
            m.bbox({a - .14f, 0, 0}, {a + 3.74f, t + .14f, z * .6f}, 16);
            m.st = S(0xa02018, M_METAL, .45f, 0, .2f);
            for (int q = 0; q < 5; q++) m.bbox({a, t * q / 5 + .02f, 0}, {a + 3.6f, t * (q + 1) / 5 - .02f, z * .8f}, 16);
            m.st = S(0x20282e, M_METAL, .1f, 0, .5f);
            for (int q = 0; q < 3; q++) m.bbox({a + .3f + q * 1.1f, t * .64f, 0}, {a + 1.1f + q * 1.1f, t * .76f, z * .85f}, 16);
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
