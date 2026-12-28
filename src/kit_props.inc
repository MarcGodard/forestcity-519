// Part of struct Kit, included by world_kit.h.
  // ---- street furniture (local frame: +x forward, +z right, y up) ----
  // ---- shape helpers ----
  using Fuv = std::function<vec3(float, float)>;
  // Smooth surface sampled from f(u,v) over the unit square, normals from finite differences; r maps u,v to texture space.
  static void patch(MB &m, int nu, int nv, const Fuv &f, vec4 r = {0, 0, 1, 1}) {
    const float e = .01f;
    uint32_t b = (uint32_t)m.out->v.size();
    for (int j = 0; j <= nv; j++)
      for (int i = 0; i <= nu; i++) {
        float u = (float)i / nu, v = (float)j / nv;
        vec3 du = f(std::min(1.f, u + e), v) - f(std::max(0.f, u - e), v), dv = f(u, std::min(1.f, v + e)) - f(u, std::max(0.f, v - e));
        m.vert(f(u, v), cross(du * 50.f, dv * 50.f), {lerp(r.x, r.z, u), lerp(r.y, r.w, v)});
      }
    for (int j = 0; j < nv; j++)
      for (int i = 0; i < nu; i++) {
        uint32_t k = b + j * (nu + 1) + i;
        m.tri(k, k + 1, k + nu + 2);
        m.tri(k, k + nu + 2, k + nu + 1);
      }
  }
  // Revolved profile: p = (radius, height along d). Repeat a point to keep an edge hard.
  static void lathe(MB &m, vec3 c, vec3 d, const std::vector<vec2> &p, int seg) {
    vec3 u = fabsf(d.y) < .9f ? norm(cross(d, vec3{0, 1, 0})) : vec3{1, 0, 0}, w = cross(d, u);
    int n = (int)p.size();
    for (int j = 0; j + 1 < n; j++) {
      vec2 t = p[j + 1] - p[j];
      if (len(t) < 1e-5f) continue;
      auto nr = [&](int a, int b) {
        vec2 q = p[std::min(b, n - 1)] - p[std::max(a, 0)];
        if (len(q) < 1e-5f) q = t;
        return norm(vec2{q.y, -q.x});
      };
      bool h0 = j > 0 && len(p[j] - p[j - 1]) < 1e-5f, h1 = j + 2 < n && len(p[j + 2] - p[j + 1]) < 1e-5f;
      vec2 n0 = h0 ? norm(vec2{t.y, -t.x}) : nr(j - 1, j + 1), n1 = h1 ? norm(vec2{t.y, -t.x}) : nr(j, j + 2);
      uint32_t b = (uint32_t)m.out->v.size();
      for (int i = 0; i <= seg; i++) {
        float a = TAU * i / seg;
        vec3 q = u * cosf(a) + w * sinf(a);
        m.vert(c + q * p[j].x + d * p[j].y, q * n0.x + d * n0.y, {a * p[j].x, p[j].y});
        m.vert(c + q * p[j + 1].x + d * p[j + 1].y, q * n1.x + d * n1.y, {a * p[j].x, p[j + 1].y});
      }
      for (int i = 0; i < seg; i++) {
        uint32_t k = b + i * 2;
        m.tri(k, k + 1, k + 3);
        m.tri(k, k + 3, k + 2);
      }
    }
  }
  static void decal(MB &m, vec3 a, vec3 r, vec3 u, vec4 uv, float emis = 0, vec3 tint = {1, 1, 1}) {
    m.st = S(tint, M_SIGN, .55f, emis);
    m.quadUV(a, a + r, a + r + u, a + u, uv);
  }
  static float tab(const std::vector<vec2> &t, float x) {
    if (x <= t[0].x) return t[0].y;
    for (size_t i = 1; i < t.size(); i++)
      if (x <= t[i].x) return lerp(t[i - 1].y, t[i].y, (x - t[i - 1].x) / (t[i].x - t[i - 1].x));
    return t.back().y;
  }

  inline static vec4 tPolice, tTaxi, tPlate, tMail, tNews[4], tPay, tOneWay, tMetro, tBus, tAds[8], tTags[8], tPosters[12], tMural, tGraf, tGhost[3], tBoard,
      tHot, tWork, tMenu, tCabDoor, tPoliceDoor, tVan, tTruck, tBlade[8], tPole[2], tBanner, tBanner2, tDock, tSteel, tFlag, tDJ, tShuttle, tChalk[2], tCrown,
      tFresh, tMeter, tCD, tHydro;
  static vec3 mix3(unsigned a, unsigned b, float t) { return lerp(rgb(a), rgb(b), t); }
  static unsigned hex(vec3 c) { return (unsigned)(sat(c.x) * 255) << 16 | (unsigned)(sat(c.y) * 255) << 8 | (unsigned)(sat(c.z) * 255); }
  static void banded(Paint &p, const char *s, const char *font, float size, float x, float y, unsigned lo, unsigned hi, float maxW, float rot,
                     int n = 14) {  // lettering with a vertical colour fade
    for (int i = 0; i < n; i++) {
      float h = size * .95f, a = y - h * .5f + h * i / n;
      CGContextSaveGState(p.g);
      CGContextClipToRect(p.g, CGRectMake(0, i ? a : 0, p.w, i + 1 < n ? h / n + 1 : p.h));
      p.text(s, font, size, x, y, hex(mix3(lo, hi, (float)i / (n - 1))), maxW, 0, 0, 0, rot);
      CGContextRestoreGState(p.g);
    }
  }
  static void star(Paint &p, unsigned c, float x, float y, float r, int n = 5, float in = .42f, float rot = PI / 2) {
    std::vector<vec2> q;
    for (int i = 0; i < n * 2; i++) {
      float a = rot + PI * i / n, k = i & 1 ? r * in : r;
      q.push_back({x + cosf(a) * k, y + sinf(a) * k});
    }
    p.poly(c, q);
  }
  // Old wall paint: mortar lines show through and whole bricks have shed their colour. nx, ny = bricks across, courses up.
  static void weather(Paint &p, int nx, int ny, int seed, float amt) {
    Rng r(seed);
    float bw = p.w / nx, bh = p.h / ny;
    std::vector<vec4> sp;
    for (int i = 0; i < 26; i++) sp.push_back({r.r(0, (float)nx), r.r(0, (float)ny), r.r(3, 15), r.r(.3f, 1)});
    CGContextSaveGState(p.g);
    CGContextSetBlendMode(p.g, kCGBlendModeClear);
    for (int j = 0; j < ny; j++) {
      CGContextFillRect(p.g, CGRectMake(0, j * bh, p.w, 1.0f));
      float o = j & 1 ? .5f : 0;
      for (int i = -1; i < nx; i++) {
        float k = amt * .10f;
        for (auto &q : sp) {
          float dx = (i - q.x) * .55f, dy = (j - q.y) * .30f, d = sqrtf(dx * dx + dy * dy);
          if (d < q.z * .45f) k += amt * q.w * (1 - d / (q.z * .45f));
        }
        if (j < 5) k += .35f * amt;
        if (r.chance(k)) CGContextFillRect(p.g, CGRectMake((i + o) * bw, j * bh, bw * (r.chance(.3f) ? .5f : 1.f), bh));
      }
    }
    CGContextRestoreGState(p.g);
  }
  // Signs collected and packed tightly, tallest first, into whole sheets of the atlas. A painting function runs once to measure, once per sheet to paint, and
  // once more to hand out the UVs.
  struct Sheet {
    struct Item {
      int w, h, page, x, y;
    };
    static const int W = 2040;
    std::vector<Item> it;
    std::vector<int> high;
    std::vector<vec4> uv;
    size_t k = 0;
    int pass = -1;
    Paint *to = nullptr;
    vec4 add(int w, int h, const std::function<void(Paint &)> &fn) {
      if (pass < 0) {
        it.push_back({w, h, 0, 0, 0});
        return {};
      }
      const Item &i = it[k++];
      const float n = 1.f / Atlas::N;
      if (pass == (int)high.size()) {
        vec4 u = uv[i.page];
        return {u.x + i.x * n, u.y - i.y * n, u.x + (i.x + w - 1) * n, u.y - (i.y + h - 1) * n};
      }
      if (i.page == pass) {
        CGContextSaveGState(to->g);
        CGContextTranslateCTM(to->g, i.x, i.y);
        CGContextClipToRect(to->g, CGRectMake(0, 0, w, h));
        Paint p{to->g, (float)w, (float)h};
        fn(p);
        CGContextRestoreGState(to->g);
      }
      return {};
    }
    void layout(int first) {  // first: rows left on the atlas page in use
      std::vector<int> o(it.size());
      for (size_t i = 0; i < o.size(); i++) o[i] = (int)i;
      std::stable_sort(o.begin(), o.end(), [&](int a, int b) { return it[a].h > it[b].h; });
      std::vector<Item> shelf;
      high = {0};
      for (int i : o) {
        Item &q = it[i];
        Item *f = nullptr;
        for (auto &s : shelf)
          if (s.x + q.w <= W) {
            f = &s;
            break;
          }
        if (!f) {
          size_t p = 0;
          while (p < high.size() && high[p] + q.h > (p ? W : first)) p++;
          if (p == high.size()) high.push_back(0);
          shelf.push_back({0, q.h, (int)p, 0, high[p]});
          high[p] += q.h + 8;
          f = &shelf.back();
        }
        q.page = f->page;
        q.x = f->x;
        q.y = f->y;
        f->x += q.w + 8;
      }
    }
  };
  void pack(void (Kit::*paint)(Sheet &)) {
    Sheet s;
    (this->*paint)(s);
    s.layout(Atlas::N - 4 - gAtlas.cy - (gAtlas.cx > 4 ? gAtlas.rowH + 8 : 0));
    s.uv.resize(s.high.size());
    for (size_t i = 0; i <= s.high.size(); i++) {
      s.pass = (int)i;
      s.k = 0;
      if (i == s.high.size())
        (this->*paint)(s);
      else if (s.high[i])
        s.uv[i] = gAtlas.add(Sheet::W, s.high[i] - 8, [&](Paint &p) {
          s.to = &p;
          (this->*paint)(s);
        });
    }
  }
  void paintProps() { pack(&Kit::props_); }
  void props_(Sheet &A) {
    tGhost[0] = A.add(1340, 560, [](Paint &p) {
      p.all(0xd9c79a);
      p.fill(0x1f3c4c, 0, 400, 1340, 160);
      p.fill(0xa8402c, 0, 388, 1340, 14);
      p.fill(0x1f3c4c, 0, 0, 1340, 84);
      p.text("HOROWITZ BROS.", F_ROCK, 130, 670, 480, 0xeedfb4, 1240);
      p.text("PICKLES", F_ROCK, 290, 800, 244, 0xa8402c, 980, 0, 0x4a1c14, 14);
      p.text("SOUR * HALF SOUR * KRAUT * SINCE 1911", F_COND, 50, 670, 42, 0xeedfb4, 1260);
      p.fill(0x7a5a30, 90, 120, 170, 230);
      for (int i = 0; i < 5; i++) p.fill(0x5a4020, 90 + i * 40.f, 120, 5, 230);
      p.fill(0x2a2a28, 84, 160, 182, 12);
      p.fill(0x2a2a28, 84, 300, 182, 12);
      for (int i = 0; i < 4; i++) p.disc(0x4c7a34, 115 + i * 40.f, 356, 17, 40);
      weather(p, 79, 94, 5, .30f);
    });
    tGhost[1] = A.add(1340, 560, [](Paint &p) {
      p.all(0x2f5a46);
      p.frame(0xe4d6a4, 22, 9);
      p.text("Knicker Seltzer", F_BRUSH, 210, 560, 400, 0xefe2b4, 960, 0, 0x12281e, 12);
      p.text("THE PEOPLE'S FIZZ", F_COPPER, 92, 550, 240, 0xe0a83c, 920);
      p.text("5c", F_ROCK, 160, 300, 112, 0xefe2b4, 300);
      p.text("AT ALL FOUNTAINS", F_COND, 58, 660, 112, 0xefe2b4, 480);
      p.fill(0x9cc4b8, 1120, 80, 120, 250);
      p.disc(0x9cc4b8, 1180, 330, 60, 50);
      p.fill(0xb8bcb8, 1160, 370, 40, 100);
      p.fill(0xb8bcb8, 1100, 440, 84, 22);
      p.fill(0xe0a83c, 1120, 140, 120, 96);
      p.text("KNICKER", F_COND, 32, 1180, 188, 0x12281e, 108);
      weather(p, 79, 94, 11, .34f);
    });
    tGhost[2] = A.add(1340, 560, [](Paint &p) {
      p.all(0xcfc2a2);
      p.fill(0x7a2a22, 0, 330, 1340, 230);
      p.text("J. KESSLER & SONS", F_COPPER, 150, 670, 446, 0xf0e2bc, 1240);
      p.text("TRUNKS", F_ROCK, 170, 370, 210, 0x26364a, 600);
      p.text("VALISES", F_ROCK, 170, 970, 210, 0x26364a, 600);
      p.text("REPAIRS WHILE YOU WAIT   *   TAKE ELEVATOR", F_COND, 58, 670, 66, 0x7a2a22, 1200);
      weather(p, 79, 94, 17, .30f);
    });
    tMural = A.add(1800, 520, [](Paint &p) {  // Block Party '02: skyline, sun and an elevated train
      for (int i = 0; i < 26; i++) {
        vec3 c = i < 13 ? mix3(0xf08a3c, 0xd8486a, i / 12.f) : mix3(0xd8486a, 0x2c2a6e, (i - 13) / 12.f);
        p.col(c);
        CGContextFillRect(p.g, CGRectMake(0, i * 20.f, 1800, 21));
      }
      for (int i = 0; i < 24; i++) {
        float a = PI * i / 24;
        p.poly(0xffc85a, {{900, 70}, {900 + cosf(a) * 1400, 70 + sinf(a) * 1400}, {900 + cosf(a + .065f) * 1400, 70 + sinf(a + .065f) * 1400}}, .22f);
      }
      p.disc(0xffd46a, 900, 130, 210);
      p.disc(0xffe9a8, 900, 130, 180);
      Rng r(9);
      for (int L = 0; L < 2; L++)
        for (int i = 0; i < 40; i++) {
          float x = i * 46.f - 20, h = L ? r.r(70, 190) : r.r(140, 270);
          p.fill(L ? 0x17122e : 0x46336e, x, 0, 47, h);
          if (i % 7 == 3) {
            p.fill(L ? 0x17122e : 0x46336e, x + 14, h, 18, 14);
            p.poly(L ? 0x17122e : 0x46336e, {{x + 10, h + 14}, {x + 36, h + 14}, {x + 23, h + 30}});
          }
          for (int k = 0; k < 15; k++)
            if (r.chance(L ? .5f : .25f)) p.fill(L ? 0xffd270 : 0xe89a7a, x + 7 + (k % 3) * 13, 78 + (k / 3) * 22.f, 6, 9);
        }
      p.fill(0x0e0b1c, 0, 46, 1800, 14);
      for (int i = 0; i < 26; i++) {
        p.fill(0x0e0b1c, i * 72.f, 0, 10, 50);
        p.line(0x0e0b1c, i * 72.f, 46, i * 72.f + 36, 14, 5);
        p.line(0x0e0b1c, i * 72.f + 72, 46, i * 72.f + 36, 14, 5);
      }
      for (int i = 0; i < 6; i++) {
        float x = 120 + i * 262.f;
        p.fill(0xb9bfc4, x, 60, 254, 62);
        p.fill(0x8a9096, x, 60, 254, 10);
        for (int k = 0; k < 7; k++) p.fill(k % 3 == 1 ? 0x5a6068 : 0xffe6a0, x + 12 + k * 34.f, 80, 24, 28);
        unsigned tc[] = {0x3ad0e8, 0xf23c78, 0x7ee04a, 0xf7d02c, 0xb070ff, 0xff7a2a};
        const char *tn[] = {"KROM", "ZEPH", "DUSK", "TRE", "RAD", "SK8"};
        p.text(tn[i], F_MARK, 62, x + 126, 88, tc[i], 150, 0, 0x14101e, 9, .04f);
      }
      p.text("BLOCK PARTY '02", F_FUTURA, 250, 912, 322, 0x120a26, 1660, 0, 0x120a26, 54, .02f);
      p.text("BLOCK PARTY '02", F_FUTURA, 250, 900, 336, 0xe5186f, 1660, 0, 0xe5186f, 34, .02f);
      banded(p, "BLOCK PARTY '02", F_FUTURA, 250, 900, 336, 0xffc030, 0xfffbe8, 1660, .02f);
      for (int i = 0; i < 9; i++) star(p, 0xfff3c8, 110 + i * 200.f, i & 1 ? 486.f : 462.f, 13, 4, .22f);
      weather(p, 81, 34, 3, .05f);
    });
    tGraf = A.add(1700, 520, [](Paint &p) {  // the park wall: a crew piece, a rat on a board and a boombox
      for (int i = 0; i < 26; i++) {
        p.col(mix3(0x183a5c, 0x2fa0a8, i / 25.f));
        CGContextFillRect(p.g, CGRectMake(0, i * 20.f, 1700, 21));
      }
      Rng r(23);
      for (int i = 0; i < 40; i++) {
        float x = r.r(0, 1700), y = r.r(330, 520);
        p.disc(0x7ad8d0, x, y, r.r(20, 70), -1, .35f);
      }
      for (int i = 0; i < 30; i++) p.disc(0xf6f1dc, i * 58.f + r.r(-14, 14), r.r(12, 46), r.r(34, 62));
      for (int i = 0; i < 60; i++) p.disc(i & 1 ? 0xf7d02c : 0xf23c78, r.r(0, 1700), r.r(60, 520), r.r(3, 8));
      for (int i = 0; i < 7; i++) star(p, 0xfff6d0, r.r(60, 1640), r.r(420, 500), r.r(12, 24), 4, .25f);
      const char *L[] = {"O", "R", "C", "H", "A", "R", "D"};
      float lx = 460;
      float rot[] = {.10f, -.06f, .07f, -.05f, .04f, -.08f, .09f};
      for (int pass = 0; pass < 4; pass++)
        for (int i = 0; i < 7; i++) {
          float x = lx + i * 142.f, y = 292 + (i & 1 ? 20.f : -10.f);
          if (pass == 0) {
            for (int k = 10; k >= 0; k--) p.text(L[i], F_FUTURA, 330, x + 5 * k, y - 5 * k, 0x14102c, 230, 0, 0x14102c, 46, rot[i]);
          }
          if (pass == 1) p.text(L[i], F_FUTURA, 330, x, y, 0xfff6e0, 230, 0, 0xfff6e0, 40, rot[i]);
          if (pass == 2) p.text(L[i], F_FUTURA, 330, x, y, 0x5a1470, 230, 0, 0x5a1470, 26, rot[i]);
          if (pass == 3) {
            banded(p, L[i], F_FUTURA, 330, x, y, 0xf2288a, 0xffd63a, 230, rot[i], 12);
            p.disc(0xfffbe8, x - 38, y + 84, 16, 9, .9f);
          }
        }
      // boombox, right
      float bx = 1470, by = 60;
      p.fill(0x14102c, bx - 12, by - 12, 224, 194);
      p.fill(0xd8dde2, bx, by, 200, 150);
      p.fill(0x8f979e, bx, by + 108, 200, 42);
      for (float q : {48.f, 152.f}) {
        p.disc(0x14102c, bx + q, by + 54, 42);
        p.disc(0xf23c78, bx + q, by + 54, 32);
        p.disc(0x14102c, bx + q, by + 54, 17);
        p.disc(0xf7d02c, bx + q, by + 54, 7);
      }
      p.fill(0x14102c, bx + 76, by + 112, 48, 32);
      p.fill(0x7ee04a, bx + 82, by + 118, 36, 20);
      p.line(0x14102c, bx + 20, by + 164, bx + 20, by + 206, 14);
      p.line(0x14102c, bx + 180, by + 164, bx + 180, by + 206, 14);
      p.line(0x14102c, bx + 20, by + 206, bx + 180, by + 206, 14);
      for (int i = 0; i < 3; i++) p.ring(0xfff6e0, bx - 40 - i * 4.f, by + 60, 20 + i * 18.f, 5);
      // rat pushing a skateboard, left
      p.line(0x14102c, 60, 86, 330, 86, 20);
      p.line(0xf7d02c, 62, 88, 328, 88, 10);
      for (float q : {105.f, 285.f}) {
        p.disc(0x14102c, q, 66, 20);
        p.disc(0xff7a2a, q, 66, 12);
      }
      for (float w : {1.f, 0.f}) {
        unsigned c = w > 0 ? 0x14102c : 0x9a8f98;
        float e = w * 9;
        p.line(w > 0 ? 0x14102c : 0xe89ab0, 110, 150, 30, 210, 10 + e);
        p.line(w > 0 ? 0x14102c : 0xe89ab0, 30, 210, 46, 270, 9 + e);
        p.disc(c, 180, 170, 74 + e, 62 + e);
        p.disc(c, 258, 250, 52 + e, 44 + e);
        p.poly(c, {{250, 210 - e}, {346 + e * 1.6f, 236}, {262, 290 + e}});
        p.disc(c, 222, 306, 28 + e);
        p.disc(c, 286, 306, 22 + e);
        p.line(c, 150, 120, 140, 96, 22 + e);
        p.line(c, 216, 122, 226, 96, 22 + e);
        p.line(c, 226, 190, 300, 170, 16 + e);
      }
      p.disc(0xe89ab0, 222, 306, 16);
      p.disc(0xffffff, 278, 262, 13);
      p.disc(0x14102c, 283, 262, 7);
      p.disc(0xf23c78, 346, 238, 9);
      p.poly(0xd8301f, {{206, 284}, {300, 292}, {292, 330}, {226, 326}});
      p.poly(0xd8301f, {{290, 292}, {346, 288}, {344, 300}, {292, 304}});
      p.text(gTown.say("shirt", "NYC").c_str(), F_IMPACT, 26, 252, 309, 0xffffff, 60, 0, 0, 0, .05f);
      weather(p, 79, 34, 8, .04f);
    });
    tGate = A.add(256, 256, [](Paint &p) {
      CGContextScaleCTM(p.g, .5f, .5f);
      p.w = p.h = 512;
      p.all(0x8a8f92);
      for (int i = 0; i < 32; i++) {
        p.fill(0x5d6265, 0, i * 16.f, 512, 4);
        p.fill(0xa8adb0, 0, i * 16.f + 10, 512, 3);
      }
      p.text("zeph was here", F_CHALK, 56, 250, 70, 0x2a4a9a, 300, 0, 0, 0, -.04f);
    });
    tBus = A.add(300, 460, [](Paint &p) {
      p.all(0x12121c);
      p.fill(0xe8481f, 0, 0, 300, 460);
      p.disc(0xffc93a, 150, 270, 118);
      p.fill(0x22222c, 104, 190, 92, 168);
      p.fill(0x8fd0c8, 114, 278, 72, 66);
      for (int r = 0; r < 4; r++)
        for (int c = 0; c < 3; c++) p.fill(0xdadada, 116 + c * 25.f, 252 - r * 16.f, 19, 10);
      p.text("FLIP IT.", F_FUTURA, 72, 150, 420, 0xffffff, 270);
      p.text("NOW WITH 32 RINGTONES", F_HELV, 24, 150, 60, 0xffffff, 270);
      p.text("borough wireless", F_HELV, 24, 150, 26, 0x22222c, 270);
    });
    struct Bl {
      const char *s;
      unsigned bg, fg, ed;
      const char *f;
    } bl[] = {{"RECORDS", 0x16161c, 0xf5a21c, 0xd8301f, F_FUTURA}, {"PIZZA", 0xc21d1d, 0xffffff, 0x1a7a3c, F_IMPACT},
              {"LIQUORS", 0x40101c, 0xffe27a, 0xff4060, F_ROCK},   {"HOTEL", 0x14305c, 0xffffff, 0x60c0ff, F_COPPER},
              {"TATTOO", 0x101010, 0xff3a30, 0xd8d8d8, F_COPPER},  {"DONUTS", 0xf4f0e4, 0xd8306a, 0xf28a30, F_ROCK},
              {"PARKING", 0x1a7a3c, 0xffffff, 0xf5c518, F_COND},   {"COMICS", 0x1f3f9a, 0xffe04a, 0xd8301f, F_IMPACT}};
    for (int i = 0; i < 8; i++)
      tBlade[i] = A.add(130, 460, [&](Paint &p) {
        p.all(bl[i].bg);
        p.frame(bl[i].ed, 9, 7);
        int n = (int)strlen(bl[i].s);
        float st = 410.f / n;
        for (int k = 0; k < n; k++) {
          char b[2] = {bl[i].s[k], 0};
          p.text(b, bl[i].f, std::min(st * 1.12f, 84.f), 65, 435 - st * (k + .5f), bl[i].fg, 92);
        }
      });
    for (int i = 0; i < 2; i++)
      tPole[i] = A.add(170, 460, [&](Paint &p) {
        p.all(i ? 0x2b1d4a : 0xe5186f);
        p.disc(i ? 0xf26430 : 0xffc93a, 85, 250, 74);
        star(p, 0xfff6e0, 85, 250, 54);
        p.text("BLOCK", F_FUTURA, 60, 85, 408, 0xffffff, 146);
        p.text("PARTY", F_FUTURA, 60, 85, 356, 0xffffff, 146);
        p.text("OCT 12", F_IMPACT, 50, 85, 120, 0xffe04a, 140);
        p.text("W 47TH ST.", F_COND, 30, 85, 66, 0xffffff, 146);
        p.fill(0xffffff, 12, 24, 146, 5);
      });
    tDock = A.add(512, 460, [](Paint &p) {
      p.all(0x3a5a4c);
      for (int i = 0; i < 24; i++) {
        p.fill(0x243a30, 0, i * 19.2f, 512, 4);
        p.fill(0x557a68, 0, i * 19.2f + 12, 512, 3);
      }
      p.text("NO PARKING", F_COND, 80, 256, 380, 0xf4efe0, 440);
      p.text("LOADING ZONE", F_COND, 52, 256, 318, 0xf4efe0, 440);
      p.text("DUSK", F_IMPACT, 190, 250, 160, 0xb070ff, 420, 0, 0x180830, 24, -.06f);
    });
    tSteel = A.add(200, 460, [](Paint &p) {
      p.all(0x4a5f6a);
      p.frame(0x33444e, 6, 8);
      p.fill(0x3b4e58, 26, 250, 148, 170);
      p.fill(0x3b4e58, 26, 40, 148, 180);
      p.disc(0xc9ccd0, 172, 226, 9);
      p.fill(0xd8d4c8, 60, 330, 78, 54);
      p.text("NO", F_COND, 24, 99, 370, 0xb3141b, 70);
      p.text("MENUS", F_COND, 22, 99, 345, 0xb3141b, 70);
      p.text("ZEPH", F_CHALK, 58, 96, 140, 0xf0f0f0, 150, 0, 0, 0, .1f);
    });
    struct Ad {
      const char *a, *b, *c;
      unsigned bg, f1, f2;
      const char *fn;
    } ads[] = {{"1000 HOURS FREE", "GET ONLINE!", "blazing 56K dial-up", 0x1846a0, 0xffe04a, 0xffffff, F_FUTURA},
               {"MP3 PLAYER", "64 MEGABYTES", "holds almost 20 songs", 0xf2f2ee, 0xd8301f, 0x222222, F_HELV},
               {"BLOCK PARTY", "SAT OCT 12 2002", "DJs - skate jam - open hydrant", 0xe85d22, 0xfff3d0, 0x181818, F_IMPACT},
               {"FRESH KICKS", "NINTH AVE.", "fat laces included", 0x1b1b1b, 0xf5c518, 0xffffff, F_IMPACT},
               {"DVD IS HERE", "BE KIND, REWIND", "(still renting VHS)", 0x6a1b7a, 0x7df0d0, 0xffffff, F_ROCK},
               {"MANGO SODA", "ICE COLD", "50c", 0xf4a51c, 0xb3141b, 0xffffff, F_BRUSH},
               {"DOG DAYS", "SUMMER MIXTAPE", "vol. 6 out now", 0xb3141b, 0xffffff, 0xf5c518, F_FUTURA},
               {"LUCKY LOTTO", "$14 MILLION", "hey, you never know", 0x0d6b3a, 0xffe04a, 0xffffff, F_COPPER}};
    for (int i = 0; i < 8; i++)
      tAds[i] = A.add(500, 242, [&](Paint &p) {
        Ad &q = ads[i];
        CGContextScaleCTM(p.g, 500 / 620.f, 242 / 300.f);
        p.w = 620;
        p.h = 300;
        p.all(q.bg);
        if (i % 3 == 0) p.disc(q.f1, 520, 210, 120, 120, .18f);
        if (i % 3 == 1)
          for (int k = -4; k < 12; k++) p.line(q.f1, k * 70.f, 0, k * 70.f + 160, 300, 3);
        if (i % 3 == 2)
          for (int k = 0; k < 18; k++) {
            float a = TAU * k / 18;
            p.poly(q.f1, {{310, 150}, {310 + cosf(a) * 500, 150 + sinf(a) * 500}, {310 + cosf(a + .14f) * 500, 150 + sinf(a + .14f) * 500}}, .16f);
          }
        p.text(q.a, q.fn, 110, 310, 196, q.f1, 570, 0, 0x101010, 8);
        p.text(q.b, F_COND, 58, 310, 104, q.f2, 540);
        p.text(q.c, F_HELV, 30, 310, 42, q.f2, 540);
      });
    const char *po[][3] = {{"LOST CAT", "answers to 'Switch'", "555-0142"},
                           {"DRUM & BASS", "FRIDAYS @ THE LOFT", "$5 b4 11"},
                           {"GUITAR", "LESSONS", "555-0117"},
                           {"MOVING?", "MAN w/ VAN", "555-0199"},
                           {"OPEN MIC", "TUES 9PM", "BASEMENT"},
                           {"SKATE JAM", "SAT NOON", "THE BLOCK"},
                           {"ROOM 4 RENT", "NO PETS NO DRUMS", "555-0171"},
                           {"PUNK MATINEE", "4 BANDS  ALL AGES", "SUN 3PM $6"},
                           {"DJ KROM", "ALL VINYL SET", "BLOCK PARTY '02"},
                           {"BREAK BATTLE", "2 V 2  CASH PRIZE", "ST. ANN'S GYM"},
                           {"MIXTAPE 6", "DOG DAYS", "OUT NOW"},
                           {"PSYCHIC", "$5 SPECIAL", "WALK IN"}};
    unsigned pc[] = {0xf4f0e2, 0x20d08a, 0xf0e060, 0xf08a5a, 0x9ac0f0, 0xf05a78, 0xe8e0d0, 0xf0f0f0, 0xf7b32b, 0x7ee0d0, 0xd8301f, 0xc8a0f0};
    for (int i = 0; i < 12; i++)
      tPosters[i] = A.add(180, 250, [&](Paint &p) {
        p.all(pc[i]);
        p.text(po[i][0], F_IMPACT, 60, 90, 215, 0x141414, 164);
        p.fill(0x141414, 14, 84, 152, 100);
        unsigned c = pc[i];
        if (i == 0) {
          p.disc(c, 90, 126, 32, 26);
          p.poly(c, {{60, 140}, {64, 172}, {82, 148}});
          p.poly(c, {{120, 140}, {116, 172}, {98, 148}});
          p.disc(0x141414, 78, 130, 5);
          p.disc(0x141414, 102, 130, 5);
        } else if (i % 4 == 1) {
          for (int k = 0; k < 9; k++) p.fill(c, 24 + k * 15.f, 94, 10, 18 + 60 * fabsf(sinf(k * 1.7f + i)));
        } else if (i % 4 == 2) {
          p.disc(c, 90, 134, 42);
          p.disc(0x141414, 90, 134, 15);
          p.disc(c, 90, 134, 4);
          for (int k = 0; k < 3; k++) p.ring(0x141414, 90, 134, 21 + k * 6.f, 1.5f);
        } else if (i % 4 == 3)
          star(p, c, 90, 132, 46, 7, .5f);
        else if (i == 5 || i == 9) {
          p.line(c, 40, 120, 140, 120, 9);
          p.disc(c, 58, 106, 9);
          p.disc(c, 122, 106, 9);
          star(p, c, 90, 152, 18);
        } else {
          p.fill(c, 40, 98, 100, 56);
          p.poly(c, {{30, 152}, {150, 152}, {90, 180}});
          p.fill(0x141414, 78, 98, 24, 36);
        }
        p.text(po[i][1], F_COND, 30, 90, 62, 0x141414, 160);
        p.text(po[i][2], F_COND, 34, 90, 28, 0x141414, 160);
      });
    tFlag = A.add(400, 210, [](Paint &p) {
      for (int i = 0; i < 13; i++) p.fill(i & 1 ? 0xf2efe6 : 0xa82432, 0, i * 210.f / 13, 400, 210.f / 13 + .5f);
      p.fill(0x26305c, 0, 6 * 210.f / 13, 160, 210);
      for (int j = 0; j < 9; j++)
        for (int i = 0; i < (j & 1 ? 5 : 6); i++) star(p, 0xf2efe6, 13 + i * 26.6f + (j & 1 ? 13.3f : 0), 6 * 210.f / 13 + 11 + j * 11.4f, 5);
    });
    for (int i = 0; i < 2; i++)
      tChalk[i] = A.add(520, 250, [&](Paint &p) {
        if (i == 0) {
          const char *n[] = {"1", "2", "3", "4", "5", "6", "7", "8"};
          vec2 q[] = {{0, 0}, {1, 0}, {2, .5f}, {2, -.5f}, {3, 0}, {4, .5f}, {4, -.5f}, {5, 0}};
          for (int k = 0; k < 8; k++) {
            float x = 14 + q[k].x * 78, y = 86 + q[k].y * 78;
            unsigned c = k % 3 == 0 ? 0xf7a8c0 : k % 3 == 1 ? 0xf4f0e0 : 0x9ad8f0;
            p.col(rgb(c));
            CGContextSetLineWidth(p.g, 7);
            CGContextStrokeRect(p.g, CGRectMake(x, y, 76, 76));
            p.text(n[k], F_CHALK, 48, x + 38, y + 38, c, 60);
          }
        } else {
          p.text("SK8 OR DIE", F_CHALK, 96, 260, 176, 0xf7d060, 500, 0, 0, 0, .05f);
          p.text("i <3 orchard st", F_CHALK, 50, 240, 84, 0x9ad8f0, 420, 0, 0, 0, -.04f);
          star(p, 0xf7a8c0, 470, 80, 40);
          p.ring(0xf4f0e0, 54, 60, 34, 7);
        }
      });
    struct Tag {
      const char *s;
      unsigned c, o;
      const char *f;
      float r;
    } tg[] = {{"KROM", 0x3ad0e8, 0x10103a, F_MARK, .08f},       {"ZEPH 1", 0xf23c78, 0x2a0a20, F_CHALK, -.05f}, {"SK8 NYC", 0xf7d02c, 0x1a1a1a, F_MARK, .03f},
              {"OLLIE", 0x7ee04a, 0x103010, F_FUTURA, -.06f},   {"DUSK", 0xb070ff, 0x180830, F_IMPACT, .1f},    {"TRE 02", 0xff7a2a, 0x2a1000, F_MARK, -.1f},
              {"no comply", 0xf0f0f0, 0x202020, F_BRUSH, .05f}, {"RAD!", 0xe23030, 0xffffff, F_FUTURA, .12f}};
    for (int i = 0; i < 8; i++)
      tTags[i] = A.add(480, 200, [&](Paint &p) {
        p.text(tg[i].s, tg[i].f, 150, 244, 94, 0x000000, 400, 0, 0x000000, 26, tg[i].r);
        p.text(tg[i].s, tg[i].f, 150, 240, 100, tg[i].c, 400, 0, tg[i].o, 20, tg[i].r);
        banded(p, tg[i].s, tg[i].f, 150, 240, 100, tg[i].c, hex(mix3(tg[i].c, 0xffffff, .55f)), 400, tg[i].r, 8);
      });
    paintWindows(A);
    tBoard = A.add(800, 210, [](Paint &p) {
      p.all(0xf5b81c);
      for (int i = 0; i < 16; i++) p.fill(i % 2 ? 0x111114 : 0xf5b81c, i * 50.f, 0, 50, 26);
      for (int i = 0; i < 16; i++) p.fill(i % 2 ? 0xf5b81c : 0x111114, i * 50.f, 184, 50, 26);
      p.text(gTown.say("shirt", "NYC").c_str(), F_IMPACT, 190, 400, 105, 0xd8301f, 420, 0, 0xfff4e0, 18);
      p.disc(0x111114, 110, 105, 50);
      p.disc(0xfff4e0, 110, 105, 34);
      p.disc(0x111114, 690, 105, 50);
      p.disc(0xfff4e0, 690, 105, 34);
    });
    const char *nn[] = {"THE DAILY BLOCK", "NIGHT OWL", "BOROUGH NEWS", "FREE WEEKLY"};
    unsigned nc[] = {0xb92020, 0x1f5fae, 0xd8a01c, 0x2c7a3c};
    for (int i = 0; i < 4; i++)
      tNews[i] = A.add(200, 200, [&](Paint &p) {
        p.all(nc[i]);
        p.text(nn[i], F_COND, 40, 100, 165, 0xffffff, 184);
        p.fill(0xe8e4d8, 20, 14, 160, 116);
        p.text(i == 3 ? "SKATE ISSUE" : i == 1 ? "RAT RACE" : "HEAT WAVE!", F_IMPACT, 44, 100, 100, 0x111111, 148);
        p.fill(0x6a6a66, 28, 24, 66, 52);
        for (int k = 0; k < 5; k++) p.fill(0x888880, 102, 26 + k * 10.f, 70, 4);
      });
    tMenu = A.add(200, 200, [](Paint &p) {
      p.all(0xffffff);
      p.text("HOT DOG  1.00", F_HELV, 26, 100, 165, 0x111111, 184);
      p.text("PRETZEL  1.00", F_HELV, 26, 100, 125, 0x111111, 184);
      p.text("KNISH  1.50", F_HELV, 26, 100, 85, 0x111111, 184);
      p.text("SODA  .75", F_HELV, 26, 100, 45, 0xc21d1d, 184);
    });
    tWork = A.add(200, 200, [](Paint &p) {
      p.poly(0x111111, {{100, 0}, {200, 100}, {100, 200}, {0, 100}});
      p.poly(0xf07818, {{100, 8}, {192, 100}, {100, 192}, {8, 100}});
      p.text("ROAD", F_COND, 42, 100, 128, 0x111111, 120);
      p.text("WORK", F_COND, 42, 100, 88, 0x111111, 130);
    });
    tShuttle = A.add(300, 200, [](Paint &p) {
      p.all(0xf6f3ea);
      p.fill(0x141414, 0, 150, 300, 50);
      p.text("SERVICE CHANGE", F_HELV, 30, 150, 175, 0xffffff, 270);
      p.text("NO TRAINS", F_COND, 58, 150, 112, 0xb3141b, 270);
      p.text("THIS WEEKEND. TAKE SHUTTLE", F_HELV, 20, 150, 66, 0x141414, 270);
      p.text("...OR JUST SKATE", F_MARK, 32, 150, 28, 0x1f5fae, 260);
    });
    tCD = A.add(300, 200, [](Paint &p) {
      p.all(0xf7e04a);
      p.text("CDs $5", F_MARK, 92, 150, 136, 0xd8301f, 270);
      p.text("3 FOR $12  * DVD $10", F_MARK, 36, 150, 50, 0x141414, 276);
    });
    tDJ = A.add(620, 200, [](Paint &p) {
      p.all(0x14141c);
      for (int i = 0; i < 31; i++) {
        float h = 14 + 120 * fabsf(sinf(i * .73f) * cosf(i * .31f));
        p.fill(i % 3 ? 0x7a50e0 : 0x40e0ff, i * 20.f + 3, 0, 14, h, .55f);
      }
      p.text("DJ KROM", F_FUTURA, 130, 310, 112, 0xffffff, 560, 0, 0xe5186f, 14);
      p.text("ALL VINYL  *  NO REQUESTS", F_COND, 30, 310, 26, 0xffe04a, 520);
    });
    tHydro = A.add(220, 200, [](Paint &p) {
      p.all(0xf4f0e2);
      p.text("FREE", F_IMPACT, 96, 110, 134, 0xd8301f, 200);
      p.text("works great!", F_MARK, 34, 110, 54, 0x141414, 200);
    });
    tVan = A.add(880, 190, [](Paint &p) {
      p.text("KIM'S SEAFOOD", F_COPPER, 98, 560, 122, 0xf4f0e0, 620);
      p.text("FRESH DAILY  *  WHOLESALE  *  555-0163", F_HELV, 30, 560, 44, 0xf4f0e0, 620);
      p.disc(0xf2a03c, 120, 100, 76, 44);
      p.poly(0xf2a03c, {{180, 100}, {236, 148}, {226, 100}, {236, 52}});
      p.disc(0x101820, 78, 112, 8);
      p.line(0x35567c, 104, 76, 104, 124, 5);
      for (int i = 0; i < 3; i++) p.line(0x35567c, 124 + i * 18.f, 84, 134 + i * 18.f, 116, 4);
    });
    tTruck = A.add(620, 190, [](Paint &p) {
      p.all(0xe6e3da);
      p.poly(0x1a7a3c, {{0, 0}, {620, 0}, {620, 60}, {0, 26}});
      p.poly(0xf2a01c, {{0, 26}, {620, 60}, {620, 76}, {0, 38}});
      p.text("DELUCA & SONS", F_ROCK, 82, 310, 138, 0xb3141b, 560);
      p.text("PRODUCE  *  BROOKLYN NY", F_COND, 34, 310, 82, 0x1a4a2c, 440);
    });
    tBanner = A.add(1240, 180, [](Paint &p) {
      p.all(0xf7f1de);
      p.fill(0xe5186f, 0, 0, 1240, 18);
      p.fill(0xe5186f, 0, 162, 1240, 18);
      p.text("BLOCK PARTY '02", F_FUTURA, 130, 620, 100, 0xe5186f, 900, 0, 0x2b1d4a, 10);
      p.text("DJs * SKATE JAM * FOOD * OCT 12 * WEST 47TH ST.", F_COND, 32, 620, 34, 0x2b1d4a, 900);
      for (float x : {100.f, 1140.f}) {
        star(p, 0xf7b32b, x, 92, 58);
        star(p, 0xe5186f, x, 92, 30);
      }
    });
    tBanner2 = A.add(1000, 180, [](Paint &p) {
      p.all(0x1f5fae);
      p.frame(0xffe04a, 8, 8);
      p.text("STREET CLOSED", F_IMPACT, 110, 500, 116, 0xffffff, 900);
      p.text("SAT 10AM - 10PM   *   SKATERS WELCOME, SLOW DOWN FOR GRANDMA", F_COND, 34, 500, 42, 0xffe04a, 920);
    });
    if (gTown.on)
      tMail = A.add(256, 160, [](Paint &p) {
        p.all(0xc8141e);
        p.fill(0xf6f4ee, 0, 0, 256, 44);
        p.fill(0x1d3f86, 0, 0, 256, 30);
        p.text("MAIL", F_HELV, 52, 128, 116, 0xf6f4ee, 230);
        p.text("POSTE", F_HELV, 40, 128, 68, 0xf6f4ee, 230);
      });
    else
    tMail = A.add(256, 160, [](Paint &p) {
      p.all(0x1e3f7d);
      p.text("U.S. MAIL", F_HELV, 44, 128, 100, 0xffffff, 230);
      p.fill(0xc23030, 0, 34, 256, 12);
      p.fill(0xffffff, 0, 48, 256, 6);
    });
    tMetro = A.add(640, 130, [](Paint &p) {
      p.all(0x141414);
      p.fill(0xffffff, 0, 112, 640, 5);
      p.text("47 Street", F_HELV, 58, 24, 62, 0xffffff, 410, -1);
      unsigned c[] = {0x1f5fae, 0x1f5fae, 0x3a8a3c};
      const char *l[] = {"2", "5", "9"};
      for (int i = 0; i < 3; i++) {
        p.disc(c[i], 474 + i * 62.f, 56, 27);
        p.text(l[i], F_HELV, 40, 474 + i * 62.f, 56, 0xffffff);
      }
    });
    tHot = A.add(420, 130, [](Paint &p) {
      p.all(0xf5c518);
      p.fill(0xc21d1d, 0, 0, 420, 24);
      p.fill(0xc21d1d, 0, 106, 420, 24);
      p.text("HOT DOGS  PRETZELS", F_COND, 58, 210, 66, 0xc21d1d, 396);
    });
    tCabDoor = A.add(420, 130, [](Paint &p) {
      p.text(gTown.say("taxi", "NYC TAXI").c_str(), F_HELV, 62, 24, 90, 0x111111, 300, -1);
      p.text("$2.00 Initial  30c per 1/5 mile", F_HELV, 22, 24, 34, 0x111111, 372, -1);
      p.disc(0x111111, 366, 90, 34);
      p.text("4G21", F_HELV, 26, 366, 90, 0xf0b010, 56);
    });
    tFresh = A.add(420, 130, [](Paint &p) {
      p.all(0xf4f0e2);
      p.frame(0x1a7a3c, 6, 6);
      p.text("FRESH  4 / $1.00", F_MARK, 64, 210, 66, 0xb3141b, 380);
    });
    tCrown = A.add(420, 130, [](Paint &p) {
      p.all(0x5a4a3a);
      p.fill(0x2c241c, 0, 0, 420, 8);
      p.fill(0x2c241c, 0, 122, 420, 8);
      p.text("SHIPPING & RECEIVING", F_COPPER, 60, 210, 66, 0xf0e6cc, 390);
    });
    tOneWay = A.add(360, 110, [](Paint &p) {
      p.all(0x101010);
      p.poly(0xffffff, {{12, 40}, {270, 40}, {270, 12}, {348, 55}, {270, 98}, {270, 70}, {12, 70}});
      p.text("ONE WAY", F_HELV, 26, 140, 55, 0x101010, 230);
    });
    tPoliceDoor = A.add(640, 100, [](Paint &p) {
      p.fill(0x1c4494, 0, 68, 640, 16);
      p.text("POLICE", F_HELV, 58, 210, 32, 0x1c4494, 330);
      p.text("DIAL 911", F_HELV, 26, 520, 32, 0x1c4494, 200);
    });
    tPay = A.add(256, 96, [](Paint &p) {
      p.all(0x1d3e8c);
      p.text("PHONE", F_HELV, 60, 128, 48, 0xffffff, 230);
    });
    tPolice = A.add(640, 80, [](Paint &p) {
      p.all(0x2456a8);
      p.text("POLICE LINE   DO NOT CROSS", F_HELV, 52, 320, 40, 0xffffff, 600);
    });
    tTaxi = A.add(256, 80, [](Paint &p) {
      p.all(0xf7e27a);
      p.text("4G21", F_HELV, 60, 128, 40, 0x111111, 150);
      p.text("OFF", F_HELV, 20, 34, 40, 0x6a5a20, 50);
      p.text("DUTY", F_HELV, 20, 222, 40, 0x6a5a20, 50);
    });
    tPlate = A.add(200, 100, [](Paint &p) {
      p.all(0xe9891c);
      p.text("BLK PRTY", F_HELV, 44, 100, 46, 0x1c2c5a, 180);
      p.text("NEW YORK", F_HELV, 18, 100, 84, 0x1c2c5a, 180);
    });
    tMeter = A.add(100, 100, [](Paint &p) {
      p.all(0xd8dcdc);
      p.fill(0xb3141b, 8, 60, 84, 32);
      p.text("EXPIRED", F_HELV, 18, 50, 76, 0xffffff, 78);
      p.text("25c 15MIN", F_HELV, 16, 50, 36, 0x111111, 84);
    });
  }

  static Finish streetLampGlass(float glow = .55f, unsigned colour = 0xffe2b0) {
    return S(colour, M_GLOW, .5f, glow, 1);  // parameter 1 follows the street lights, including a power cut
  }
  void greyLamp(int arms, unsigned col = 0xa8b0b4) {  // nine metres of galvanised steel, an arm over the road or one to each side
    MB m = mb();
    const Finish G = S(col, M_METAL, .5f, 0, .4f);
    m.st = G;
    m.cyl({0, 0, 0}, {0, 8.3f, 0}, .1f, .06f, 10);
    for (int k = 0; k < arms; k++) {
      const float s = k ? -1.f : 1.f;
      std::vector<vec3> a;
      for (int i = 0; i <= 6; i++) a.push_back({s * i / 6 * 2.1f, 8.2f + sinf(i / 6.f * PI * .5f) * .72f, 0});
      m.st = G;
      m.tube(a, .035f, 6);
      m.box({s * 2.3f, 8.9f, 0}, {.38f, .07f, .14f});
      m.st = streetLampGlass();
      m.box({s * 2.32f, 8.82f, 0}, {.28f, .02f, .1f});
    }
    solid(SOL_CYL, {0, 0, 0}, {.12f, 0, .12f}, 0, 0, 8, 8, SF_METAL, true);
  }
  void lamp(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    m.st = S(0x24302c, M_METAL, .5f, 0, .2f);
    m.cyl({0, 0, 0}, {0, .5f, 0}, .17f, .13f, 12);
    m.cyl({0, .5f, 0}, {0, 7.2f, 0}, .085f, .06f, 10);
    std::vector<vec3> a;
    for (int i = 0; i <= 8; i++) {
      float t = i / 8.f;
      a.push_back({t * 2.1f, 7.2f + sinf(t * PI * .5f) * .75f, 0});
    }
    m.tube(a, .04f, 8);
    m.box({2.3f, 7.9f, 0}, {.38f, .07f, .14f});
    m.st = streetLampGlass();
    m.box({2.32f, 7.82f, 0}, {.28f, .02f, .1f});
    if (x != 0 || z != 0) emit.push_back({6, xform(m.X, {2.32f, 7.7f, 0})});
    solid(SOL_CYL, {x, 0, z}, {.12f, 0, .12f}, 0, 0, 7, 7, SF_METAL, true);
  }
  void hydrant(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    const unsigned red = gTown.on ? 0xd8b020 : 0xb8261c;  // London's are yellow
    m.st = S(red, M_METAL, .45f);
    m.cyl({0, 0, 0}, {0, .06f, 0}, .19f, .19f, 14);
    m.cyl({0, .06f, 0}, {0, .56f, 0}, .115f, .105f, 14);
    m.st = gTown.on ? S(red, M_METAL, .45f) : S(0xc9ccd0, M_METAL, .4f, 0, .8f);
    m.cyl({0, .56f, 0}, {0, .6f, 0}, .15f, .15f, 14);
    m.ball({0, .6f, 0}, {.125f, .12f, .125f}, 14, 8);
    m.cyl({0, .7f, 0}, {0, .78f, 0}, .035f, .03f, 6);
    m.st = S(red, M_METAL, .45f);
    m.cyl({0, .42f, -.2f}, {0, .42f, .2f}, .055f, .055f, 10);
    m.cyl({0, .4f, 0}, {.2f, .4f, 0}, .08f, .08f, 12);
    if (gTown.on) m.st = S(0x1f7a58, M_METAL, .5f), m.cyl({.13f, .4f, 0}, {.17f, .4f, 0}, .095f, .095f, 12);
    solid(SOL_CYL, {x, 0, z}, {.17f, 0, .17f}, 0, 0, .86f, .86f, SF_METAL, true);
    if (yaw != 0) {
      emit.push_back({0, vec3{x, CURB + .4f, z} + yawDir(yaw) * .22f});
    }
  }
  void mailbox(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    if (gTown.on) {  // a Canadian one: a red chest, its lid falling away to the front
      const vec2 e[] = {{-.29f, .1f}, {.29f, .1f}, {.29f, 1.08f}, {.2f, 1.3f}, {-.29f, 1.38f}};
      m.st = S(0xc8141e, M_CARPAINT, .4f);
      for (int i = 0; i < 5; i++) {
        const vec2 a = e[i], b = e[(i + 1) % 5];
        m.quad({a.x, a.y, .27f}, {a.x, a.y, -.27f}, {b.x, b.y, -.27f}, {b.x, b.y, .27f});
      }
      for (float s : {1.f, -1.f}) {
        const auto P = [&](int i) { return vec3{e[i].x, e[i].y, .27f * s}; };
        s > 0 ? (m.quad(P(0), P(1), P(2), P(4)), m.quad(P(2), P(3), P(4), P(4))) : (m.quad(P(1), P(0), P(4), P(2)), m.quad(P(3), P(2), P(4), P(4)));
      }
      m.st = S(0x2a2c30, M_METAL, .5f);
      for (float a : {-.22f, .22f})
        for (float b : {-.2f, .2f}) m.box({a, .05f, b}, {.03f, .05f, .03f});
      m.st = S(0xb8bcc0, M_METAL, .35f, 0, .8f);
      m.box({.255f, 1.2f, 0}, {.03f, .05f, .2f});  // the flap
      sign(xform(m.X, {-.27f, .5f, .282f}), xdir(m.X, {.54f, 0, 0}), {0, .36f, 0}, tMail);
      sign(xform(m.X, {.27f, .5f, -.282f}), xdir(m.X, {-.54f, 0, 0}), {0, .36f, 0}, tMail);
      sign(xform(m.X, {.302f, .5f, .25f}), xdir(m.X, {0, 0, -.5f}), {0, .34f, 0}, tMail);
      solid(SOL_BOX, {x, 0, z}, {.3f, 0, .28f}, yaw, 0, 1.4f, 1.4f, SF_METAL, true);
      return;
    }
    m.st = S(0x1e3f7d, M_CARPAINT, .4f);
    m.roundBox({0, .68f, 0}, {.29f, .46f, .27f}, .03f);
    std::vector<Ring> r;
    for (int i = 0; i <= 1; i++) r.push_back({{i ? .29f : -.29f, 1.12f, 0}, {0, .24f, 0}, {0, 0, .27f}, rgb(0x1e3f7d), M_CARPAINT, .4f});
    m.loft(r.data(), 2, 20);
    for (float a : {-.22f, .22f})
      for (float b : {-.2f, .2f}) m.box({a, .11f, b}, {.03f, .11f, .03f});
    m.st = S(0x16305e, M_METAL, .5f);
    m.box({.3f, 1.16f, 0}, {.02f, .07f, .2f});
    sign(xform(m.X, {-.22f, .62f, .275f}), xdir(m.X, {.44f, 0, 0}), {0, .28f, 0}, tMail);
    sign(xform(m.X, {.22f, .62f, -.275f}), xdir(m.X, {-.44f, 0, 0}), {0, .28f, 0}, tMail);
    solid(SOL_BOX, {x, 0, z}, {.3f, 0, .28f}, yaw, 0, 1.4f, 1.4f, SF_METAL, true);
  }
  void newsbox(float x, float z, float yaw, int k) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    unsigned c[] = {0xb92020, 0x1f5fae, 0xd8a01c, 0x2c7a3c};
    m.st = S(c[k & 3], M_CARPAINT, .4f);
    m.roundBox({0, .72f, 0}, {.22f, .36f, .22f}, .02f);
    m.box({0, .18f, 0}, {.05f, .18f, .05f});
    m.box({0, .02f, 0}, {.2f, .02f, .2f});
    sign(xform(m.X, {.225f, .42f, .19f}), xdir(m.X, {0, 0, -.38f}), {0, .6f, 0}, tNews[k & 3]);
    solid(SOL_BOX, {x, 0, z}, {.23f, 0, .23f}, yaw, 0, 1.22f, 1.22f, SF_METAL, true);
  }
  void trash(float x, float z) {
    MB m = mb();
    m.X = mAt({x, CURB, z});
    m.st = S(0x1f5a34, M_METAL, .5f);
    for (int i = 0; i < 20; i++) {
      float a = TAU * i / 20;
      m.cyl({cosf(a) * .24f, .04f, sinf(a) * .24f}, {cosf(a) * .32f, .86f, sinf(a) * .32f}, .012f, .012f, 4, false);
    }
    for (float h : {.06f, .45f, .86f}) {
      float r = lerp(.24f, .32f, h / .86f);
      std::vector<vec3> p;
      for (int i = 0; i <= 20; i++) {
        float a = TAU * i / 20;
        p.push_back({cosf(a) * r, h, sinf(a) * r});
      }
      for (int i = 0; i < 20; i++) m.cyl(p[i], p[i + 1], .017f, .017f, 5, false);
    }
    m.st = S(0x20201f, M_CLOTH, .5f);
    m.cyl({0, .05f, 0}, {0, .78f, 0}, .2f, .29f, 12);
    Rng r((int)(x * 7 + z));
    for (int i = 0; i < 7; i++) {
      m.st = S(i & 1 ? 0xe8e2d2 : 0x9c6b3c, M_PLAIN);
      m.X = mAt({x + r.r(-.15f, .15f), CURB + .82f + r.r(0, .06f), z + r.r(-.15f, .15f)}, r.r(0, 6)) * mQuat(qaxis(r.dir(), 1));
      m.box({0, 0, 0}, {.07f, .05f, .05f});
    }
    solid(SOL_CYL, {x, 0, z}, {.32f, 0, .32f}, 0, 0, 1.0f, 1.0f, SF_METAL, true);
  }
  void payphone(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    m.st = S(0xaab0b4, M_METAL, .35f, 0, .85f);
    m.cyl({0, 0, 0}, {0, 1.1f, 0}, .06f, .06f, 10);
    m.box({-.2f, 1.55f, 0}, {.03f, .5f, .36f});
    for (float s : {-.36f, .36f}) m.box({.02f, 1.55f, s}, {.24f, .5f, .02f});
    m.box({.02f, 2.06f, 0}, {.26f, .03f, .38f});
    m.st = S(0x202226, M_METAL, .4f, 0, .3f);
    m.roundBox({-.08f, 1.5f, 0}, {.1f, .3f, .16f}, .02f);
    m.st = S(0x111111, M_RUBBER, .5f);
    m.cyl({.04f, 1.36f, -.11f}, {.04f, 1.62f, -.11f}, .028f, .028f, 8);
    for (float s : {-.385f, .385f}) sign(xform(m.X, {s < 0 ? .24f : -.2f, 1.72f, s}), xdir(m.X, {s < 0 ? -.44f : .44f, 0, 0}), {0, .2f, 0}, tPay, .12f);
    sign(xform(m.X, {-.235f, 1.18f, -.33f}), xdir(m.X, {0, 0, .66f}), {0, .25f, 0}, tPay, .10f);
    sign(xform(m.X, {-.235f, 1.46f, -.22f}), xdir(m.X, {0, 0, .44f}), {0, .55f, 0}, tPosters[3]);
    decal(m, {.025f, 1.70f, .14f}, {0, 0, -.28f}, {0, .09f, 0}, tPay, .1f);
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
    for (int i = 0; i < 12; i++) m.box({.022f, 1.60f - (i / 3) * .055f, .09f - (i % 3) * .05f}, {.006f, .018f, .017f});
    m.box({.022f, 1.30f, .04f}, {.006f, .04f, .06f});
    std::vector<vec3> cd;
    for (int i = 0; i <= 6; i++) {
      float t = i / 6.f;
      cd.push_back({.05f + .05f * sinf(t * PI), 1.36f - .22f * sinf(t * PI * .9f), lerp(-.11f, .08f, t)});
    }
    m.st = S(0x8a8e92, M_METAL, .3f, 0, .9f);
    for (int i = 0; i < 6; i++) m.cyl(cd[i], cd[i + 1], .008f, .008f, 5, false);
    for (float q : {1.36f, 1.62f}) {
      m.st = S(0x111111, M_RUBBER, .5f);
      m.cyl({.03f, q, -.11f}, {.075f, q, -.11f}, .034f, .034f, 10);
    }
    solid(SOL_BOX, {x, 0, z}, {.26f, 0, .38f}, yaw, 0, 2.2f, 2.2f, SF_METAL, true);
  }
  void bench(float x, float z, float yaw, const char *name = "Park Bench") {
    float by = ground(x, z, 3).y;
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    m.st = S(0x6b4a2a, M_WOOD, .7f);
    for (int i = 0; i < 4; i++) m.box({0, .45f, -.18f + i * .13f}, {.95f, .02f, .055f});
    for (int i = 0; i < 3; i++) m.box({0, .58f + i * .13f, .27f + i * .025f}, {.95f, .05f, .015f});
    m.st = S(0x23282a, M_METAL, .5f, 0, .3f);
    for (float s : {-.85f, 0.f, .85f}) {
      m.box({s, .22f, -.12f}, {.025f, .22f, .025f});
      m.box({s, .42f, .26f}, {.025f, .42f, .025f});
      m.box({s, .425f, .05f}, {.025f, .015f, .24f});
      if (s != 0) {
        m.box({s * 1.06f, .66f, .03f}, {.025f, .015f, .25f});
        m.box({s * 1.06f, .54f, -.19f}, {.02f, .12f, .02f});
      }
    }
    solid(SOL_BOX, {x, 0, z}, {.95f, 0, .25f}, yaw, 0, by + .47f, by + .47f, SF_WOOD, true);
    vec3 f = yawDir(yaw), r{-f.z, 0, f.x};
    vec3 c = vec3{x, by + .47f, z} - r * .24f;
    rail({c - f * .95f, c + f * .95f}, SF_WOOD, name);
  }
  static void picnicBoards(MB m) {
    m.st = S(0x8a5c34, M_WOOD, .7f);
    for (int i = 0; i < 5; i++) m.box({0, .74f, -.3f + i * .15f}, {1.0f, .022f, .068f});
    for (float s : {-.72f, .72f})
      for (int i = 0; i < 2; i++) m.box({0, .44f, s + (i - .5f) * .15f}, {1.0f, .022f, .068f});
    m.st = S(0x5a3c22, M_WOOD, .8f);
    for (float s : {-.75f, .75f}) {
      m.box({s, .38f, 0}, {.03f, .05f, .78f});
      m.box({s, .68f, 0}, {.03f, .04f, .36f});
      for (float q : {-1.f, 1.f}) {
        mat4 X = m.X;
        m.X = m.X * mTrans({s, .36f, q * .36f}) * mQuat(qaxis({1, 0, 0}, -q * .42f));
        m.box({0, 0, 0}, {.035f, .39f, .05f});
        m.X = X;
      }
    }
  }
  void picnic(float x, float z, float yaw) {
    float by = ground(x, z, 3).y;
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    picnicBoards(m);
    solid(SOL_BOX, {x, 0, z}, {1.0f, 0, .37f}, yaw, 0, by + .76f, by + .76f, SF_WOOD, true);
    for (float s : {-.72f, .72f})
      solid(SOL_BOX, vec3{x, 0, z} + vec3{-sinf(yaw) * s, 0, cosf(yaw) * s}, {1.0f, 0, .14f}, yaw, 0, by + .46f, by + .46f, SF_WOOD, true);
    vec3 f = yawDir(yaw), r{-f.z, 0, f.x}, c{x, by + .765f, z};
    rail({c - r * .36f - f, c - r * .36f + f}, SF_WOOD, "Picnic Table");
    rail({c + r * .36f - f, c + r * .36f + f}, SF_WOOD, "Picnic Table");
  }
  void tree(float x, float z, float h, unsigned leaf, int seed, bool pit = true, int leaves = 620) {
    Rng r(seed);
    float by = ground(x, z, 3).y;
    MB m = mb();
    m.X = mAt({x, by, z}, r.r(0, 6));
    if (pit) {
      m.st = S(0x3b2c20, M_ROOF);
      m.box({0, .01f, 0}, {.6f, .012f, .6f});
      m.st = S(0x2a2e2c, M_METAL, .6f);
      for (int s = 0; s < 4; s++) {
        float a = s * PI / 2;
        m.cyl({cosf(a) * .6f - sinf(a) * .6f, .02f, sinf(a) * .6f + cosf(a) * .6f}, {cosf(a) * .6f + sinf(a) * .6f, .02f, sinf(a) * .6f - cosf(a) * .6f}, .02f,
              .02f, 5);
      }
    }
    if (gTown.on && seed > 30 && seed < 34) {  // the street trees of a city pack
      grownTree(PR_TREE_A + seed - 31);
      solid(SOL_CYL, {x, 0, z}, {.16f, 0, .16f}, 0, 0, by + 3, by + 3, SF_WOOD, true);
      return;
    }
    m.st = S(0x4a3a2c, M_WOOD, .9f, 0, 1);
    vec3 p{0, 0, 0};
    float rad = .13f;
    std::vector<vec3> tips;
    vec3 d{0, 1, 0};
    for (int i = 0; i < 5; i++) {
      vec3 q = p + d * (h * .11f);
      m.cyl(p, q, rad, rad * .88f, 9, false);
      rad *= .88f;
      p = q;
      d = norm(d + vec3{r.r(-.12f, .12f), .3f, r.r(-.12f, .12f)});
    }
    for (int b = 0; b < 9; b++) {
      float a = TAU * b / 9 + r.r(-.3f, .3f);
      vec3 q = p - vec3{0, r.r(0, h * .12f), 0}, e = norm(vec3{cosf(a), r.r(.5f, 1.4f), sinf(a)});
      float R0 = rad * .55f;
      for (int i = 0; i < 3; i++) {
        vec3 n = q + e * (h * r.r(.08f, .12f));
        m.cyl(q, n, R0, R0 * .65f, 6, false);
        R0 *= .65f;
        q = n;
        e = norm(e + r.dir() * .45f + vec3{0, .15f, 0});
        tips.push_back(q);
      }
    }
    vec3 lc = rgb(leaf);
    vec3 ctr = p + vec3{0, h * .16f, 0};
    for (int i = 0; i < leaves; i++) {
      vec3 t = tips[r.i((int)tips.size())] + r.dir() * r.r(.05f, h * .13f);
      vec3 n = norm(norm(t - ctr) + r.dir() * .7f), u = norm(cross(n, r.dir())), w = cross(n, u);
      float s = r.r(.16f, .30f) * (leaves < 500 ? 1.2f : 1);
      float k = r.r(.7f, 1.15f);
      m.st = S(vec3{lc.x * k, lc.y * k * r.r(.9f, 1.1f), lc.z * k}, M_LEAF, .8f);
      vec2 o{(float)r.i(9), (float)r.i(9)};
      vec3 nn = norm(norm(t - ctr) * 1.3f + n * .4f);
      uint32_t a = m.vert(t - u * s - w * s, nn, {o.x, o.y});
      m.vert(t + u * s - w * s, nn, {o.x + 1, o.y});
      m.vert(t + u * s + w * s, nn, {o.x + 1, o.y + 1});
      m.vert(t - u * s + w * s, nn, {o.x, o.y + 1});
      m.tri(a, a + 1, a + 2);
      m.tri(a, a + 2, a + 3);
    }
    solid(SOL_CYL, {x, 0, z}, {.16f, 0, .16f}, 0, 0, by + 3, by + 3, SF_WOOD, true);
  }
  void planter(vec3 lo, vec3 hi, const char *name, int seed) {
    ledge(lo, hi, S(0x9a938a, M_STONE, .8f, 0, .1f), SF_CONCRETE, name, S(0xb5afa4, M_STONE, .6f, 0, .4f), false);
    MB m = mb();
    m.st = S(0x3b2c20, M_ROOF);
    m.bbox({lo.x + .22f, hi.y - .02f, lo.z + .22f}, {hi.x - .22f, hi.y + .012f, hi.z - .22f});
    Rng r(seed);
    for (int i = 0; i < 460; i++) {
      vec3 p{r.r(lo.x + .3f, hi.x - .3f), hi.y + r.r(.03f, .30f), r.r(lo.z + .3f, hi.z - .3f)};
      vec3 n = norm(r.dir() + vec3{0, .8f, 0}), u = norm(cross(n, r.dir())), w = cross(n, u);
      float s = r.r(.055f, .11f);
      m.st = S(r.chance(.12f) ? rgb(0xd8566a) : rgb(0x4c6e2c) * r.r(.7f, 1.3f), M_LEAF);
      m.quadUV(p - u * s - w * s, p + u * s - w * s, p + u * s + w * s, p - u * s + w * s, {0, 0, 1, 1});
    }
  }
  void cone(float x, float z) {
    float y = ground(x, z, 2).y;
    MB m = mb();
    m.X = mAt({x, y, z});
    m.st = S(0xf06a14, M_PLAIN, .5f);
    m.box({0, .015f, 0}, {.17f, .015f, .17f});
    m.cyl({0, .03f, 0}, {0, .3f, 0}, .12f, .068f, 14, false);
    m.cyl({0, .44f, 0}, {0, .66f, 0}, .042f, .02f, 14);
    m.st = S(0xf2f0ea, M_PLAIN, .4f);
    m.cyl({0, .3f, 0}, {0, .44f, 0}, .068f, .042f, 14, false);
  }
  void sawhorse(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, 0, z}, yaw);
    m.st = S(0x2456a8, M_WOOD, .7f);
    m.box({0, .83f, 0}, {1.3f, .1f, .03f});
    for (float s : {-1.f, 1.f})
      for (float q : {-1.f, 1.f}) {
        mat4 X = m.X;
        m.X = X * mTrans({s, .42f, q * .16f}) * mQuat(qaxis({1, 0, 0}, -q * .36f));
        m.box({0, 0, 0}, {.045f, .44f, .025f});
        m.X = X;
      }
    for (float s : {-1.f, 1.f}) sign(xform(m.X, {-1.25f * s, .74f, .034f * s}), xdir(m.X, {2.5f * s, 0, 0}), {0, .18f, 0}, tPolice);
    solid(SOL_BOX, {x, 0, z}, {1.3f, 0, .12f}, yaw, 0, .93f, .93f, SF_WOOD, true);
    vec3 f = yawDir(yaw), c{x, .93f, z};
    rail({c - f * 1.3f, c + f * 1.3f}, SF_WOOD, "Police Barricade");
  }
  void jersey(float x, float z, float yaw, float L, unsigned col, int tag) {
    MB m = mb();
    m.X = mAt({x, 0, z}, yaw);
    m.st = S(col, M_STONE, .85f, 0, 1);
    float h = L * .5f;
    vec2 pr[] = {{.3f, 0}, {.3f, .08f}, {.12f, .33f}, {.08f, .8f}};
    for (int s = -1; s <= 1; s += 2)
      for (int i = 0; i < 3; i++) {
        vec3 a{-h * s, pr[i].y, pr[i].x * s}, b{h * s, pr[i].y, pr[i].x * s}, c{h * s, pr[i + 1].y, pr[i + 1].x * s}, d{-h * s, pr[i + 1].y, pr[i + 1].x * s};
        m.quad(a, b, c, d);
      }
    m.quad({-h, .8f, .08f}, {h, .8f, .08f}, {h, .8f, -.08f}, {-h, .8f, -.08f});
    for (int s = -1; s <= 1; s += 2)
      for (int i = 0; i < 3; i++)
        m.quad({h * s, pr[i].y, pr[i].x * s}, {h * s, pr[i].y, -pr[i].x * s}, {h * s, pr[i + 1].y, -pr[i + 1].x * s}, {h * s, pr[i + 1].y, pr[i + 1].x * s});
    if (tag >= 0)
      for (float s : {-1.f, 1.f})
        sign(xform(m.X, {-.8f * s, .34f, .123f * s}), xdir(m.X, {1.6f * s, 0, 0}), xdir(m.X, {0, .44f, -.037f * s}), tTags[(tag + (s > 0)) & 7]);
    solid(SOL_BOX, {x, 0, z}, {h, 0, .14f}, yaw, 0, .8f, .8f, SF_CONCRETE, true);
    vec3 f = yawDir(yaw), c{x, .8f, z};
    rail({c - f * h, c + f * h}, SF_CONCRETE, "Jersey Barrier");
  }
  void kicker(float x, float z, float yaw, float L, float w, float h, float by = 0) {  // plywood launch ramp on cinder blocks, rises along +x
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    m.st = S(0xc49a62, M_PLY, .55f);
    m.quad({-L, .005f, w}, {L, h, w}, {L, h, -w}, {-L, .005f, -w});
    m.st = S(0x8d6a40, M_WOOD, .8f);
    for (float s : {-1.f, 1.f}) {
      vec3 a{-L, 0, w * s}, b{L, 0, w * s}, c{L, h, w * s};
      uint32_t i = m.vert(a, {0, 0, s}, {0, 0});
      m.vert(b, {0, 0, s}, {2 * L, 0});
      m.vert(c, {0, 0, s}, {2 * L, h});
      m.tri(i, i + 1, i + 2);
    }
    m.quad({L, 0, w}, {L, 0, -w}, {L, h, -w}, {L, h, w});
    m.st = S(0xb8bcc0, M_METAL, .35f, 0, .9f);
    m.quad({-L - .12f, .003f, w}, {-L + .25f, .012f + h * .25f / (2 * L), w}, {-L + .25f, .012f + h * .25f / (2 * L), -w}, {-L - .12f, .003f, -w});
    solid(SOL_WEDGE, {x, 0, z}, {L, 0, w}, yaw, by, by, by + h, SF_WOOD, true);
  }
  void quarter(float x, float z, float yaw, float L, float w, float h, float deck, const char *name,
               float by = CURB) {  // x,z = centre of the transition; rises along +x
    int si = solid(SOL_QUARTER, {x, 0, z}, {L, 0, w}, yaw, by, by, by + h, SF_WOOD);
    const Solid s = sol[si];
    MB m = mb();
    m.X = mAt({x, 0, z}, yaw);
    const int N = 18;
    std::vector<vec2> pr;
    float amax = asinf(2 * L / s.R);
    for (int i = 0; i <= N; i++) {
      float a = amax * i / N;
      pr.push_back({-L + s.R * sinf(a), by + s.R - s.R * cosf(a)});
    }
    m.st = S(0xb08a5a, M_PLY, .5f);
    float run = 0;
    for (int i = 0; i < N; i++) {
      float a0 = amax * i / N, a1 = amax * (i + 1) / N, r2 = run + len(pr[i + 1] - pr[i]);
      vec3 n0{-sinf(a0), cosf(a0), 0}, n1{-sinf(a1), cosf(a1), 0};
      uint32_t k = m.vert({pr[i].x, pr[i].y + .004f, w}, n0, {run, w});
      m.vert({pr[i + 1].x, pr[i + 1].y + .004f, w}, n1, {r2, w});
      m.vert({pr[i + 1].x, pr[i + 1].y + .004f, -w}, n1, {r2, -w});
      m.vert({pr[i].x, pr[i].y + .004f, -w}, n0, {run, -w});
      m.tri(k, k + 1, k + 2);
      m.tri(k, k + 2, k + 3);
      run = r2;
    }
    m.st = S(0x7c5c38, M_WOOD, .8f);
    for (float q : {-1.f, 1.f})
      for (int i = 0; i < N; i++) m.quad({pr[i].x, by, w * q}, {pr[i + 1].x, by, w * q}, {pr[i + 1].x, pr[i + 1].y, w * q}, {pr[i].x, pr[i].y, w * q});
    float x0 = L, x1 = L + 2 * deck;
    m.st = S(0xa27e50, M_WOOD, .7f);
    m.quad({x0, by + h, w}, {x1, by + h, w}, {x1, by + h, -w}, {x0, by + h, -w});
    m.st = S(0x6a4c2e, M_WOOD, .8f);
    m.quad({x1, by, w}, {x1, by, -w}, {x1, by + h, -w}, {x1, by + h, w});
    for (float q : {-1.f, 1.f}) m.quad({x0, by, w * q}, {x1, by, w * q}, {x1, by + h, w * q}, {x0, by + h, w * q});
    solid(SOL_BOX, vec3{x, 0, z} + yawDir(yaw) * (L + deck), {deck, 0, w}, yaw, by, by + h, by + h, SF_WOOD);
    m.st = S(0xc8ccd0, M_METAL, .28f, 0, .95f);
    m.cyl({L, by + h - .01f, -w}, {L, by + h - .01f, w}, .032f, .032f, 10);
    vec3 f = yawDir(yaw), r{-f.z, 0, f.x}, c = vec3{x, by + h + .02f, z} + f * L;
    rail({c - r * w, c + r * w}, SF_METAL, name);
  }
  void fence(vec3 a, vec3 b, float h) {
    MB m = mb();
    vec3 d = b - a;
    float L = len(d);
    d = norm(d);
    m.st = S(0x9aa0a2, M_METAL, .4f, 0, .8f);
    int n = std::max(1, (int)(L / 3));
    for (int i = 0; i <= n; i++) {
      vec3 p = lerp(a, b, (float)i / n);
      m.cyl(p, p + vec3{0, h, 0}, .035f, .035f, 8);
    }
    m.cyl(a + vec3{0, h, 0}, b + vec3{0, h, 0}, .025f, .025f, 6, false);
    m.cyl(a + vec3{0, .05f, 0}, b + vec3{0, .05f, 0}, .015f, .015f, 5, false);
    m.st = S(0xa8aeb0, M_FENCE);
    m.quadUV(a, b, b + vec3{0, h, 0}, a + vec3{0, h, 0}, {0, 0, L, h});
    float yaw = atan2f(d.z, d.x);
    solid(SOL_BOX, (a + b) * .5f, {L * .5f, 0, .05f}, yaw, 0, a.y + h, a.y + h, SF_METAL, true);
  }
  void busShelter(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    m.st = S(0x2a2e30, M_METAL, .4f, 0, .5f);
    for (float a : {-2.f, 2.f})
      for (float b : {-.6f, .6f}) m.box({a, 1.2f, b}, {.04f, 1.2f, .04f});
    m.roundBox({0, 2.46f, 0}, {2.2f, .07f, .85f}, .03f);
    m.box({0, .5f, .35f}, {1.3f, .03f, .18f});
    for (float a : {-1.f, 1.f}) m.box({a, .25f, .35f}, {.03f, .25f, .03f});
    m.box({2, 1.35f, 0}, {.06f, .95f, .62f});
    vec4 uv = tBus;
    sign(xform(m.X, {2.065f, .45f, .55f}), xdir(m.X, {0, 0, -1.1f}), {0, 1.75f, 0}, uv, .18f);
    sign(xform(m.X, {1.935f, .45f, -.55f}), xdir(m.X, {0, 0, 1.1f}), {0, 1.75f, 0}, uv, .18f);
    MB g(&glass);
    g.X = m.X;
    g.st = S(0x8fb0a8, M_PANE, .1f);
    g.quad({-2, .3f, .6f}, {2, .3f, .6f}, {2, 2.35f, .6f}, {-2, 2.35f, .6f});
    g.quad({-2, .3f, -.6f}, {-2, .3f, .6f}, {-2, 2.35f, .6f}, {-2, 2.35f, -.6f});
    vec3 f = yawDir(yaw), r{-f.z, 0, f.x}, c{x, 0, z};
    solid(SOL_BOX, c + r * .5f, {2.05f, 0, .12f}, yaw, 0, 2.6f, 2.6f, SF_METAL, true);
    solid(SOL_BOX, c + f * 2.f, {.08f, 0, .62f}, yaw, 0, 2.6f, 2.6f, SF_METAL, true);
  }
  // Those of a city pack, their open side -z like the one above. The poster of an end hangs on the prop's tag.
  void townShelter(bool core) {
    const float W = core ? 1.75f : 2, D = core ? .7f : .6f, H = core ? 2.25f : 2.1f;
    MB m = mb();
    const Finish frame = core ? S(0x1c1e20, M_METAL, .5f, 0, .3f) : S(0xa4aaac, M_METAL, .5f, 0, .4f);
    m.st = frame;
    for (float x : {-W, W})
      for (float z : {-D, D}) core ? m.bbox({x - .05f, 0, z - .05f}, {x + .05f, H, z + .05f}, 12) : m.cyl({x, 0, z}, {x, H, z}, .05f, .05f, 7, false);
    m.box({0, .5f, .35f}, {1.3f, .03f, .18f});
    for (float x : {-1.f, 1.f}) m.box({x, .25f, .35f}, {.03f, .25f, .03f});
    if (core) {
      const float X = 2.1f, Z = 1.2f, y = H + .14f, r = .9f, t = y + .7f;
      m.bbox({-X, H, -Z}, {X, y, Z}, 8);
      const auto arch = [&](vec3 a, vec3 b) {  // bars in a pane: a sill, two uprights, a bow between them
        const vec3 d = norm(b - a), Y{0, 1, 0};
        const float w = len(b - a) * .5f - .1f;
        const vec3 c = (a + b) * .5f;
        m.cyl(a + Y * .75f, b + Y * .75f, .02f, .02f, 4, false);
        for (float s : {-1.f, 1.f}) m.cyl(c + d * (s * w) + Y * .12f, c + d * (s * w) + Y * 1.6f, .018f, .018f, 4, false);
        for (int i = 0; i < 5; i++) {
          const float p = PI * i / 5, q = PI * (i + 1) / 5;
          m.cyl(c + d * (cosf(p) * w) + Y * (1.6f + sinf(p) * .5f), c + d * (cosf(q) * w) + Y * (1.6f + sinf(q) * .5f), .018f, .018f, 4, false);
        }
      };
      for (int i = 0; i < 3; i++) arch({-W + i * W / 1.5f, 0, D}, {-W + (i + 1) * W / 1.5f, 0, D});
      for (float s : {-W / 3, W / 3}) m.bbox({s - .03f, 0, D - .03f}, {s + .03f, H, D + .03f}, 12);
      arch({-W, 0, -D}, {-W, 0, D});
      arch({W, 0, -D}, {W, 0, D});
      m.st = S(0x6e7274, M_PLAIN, .5f);
      m.quad({-X, y, Z}, {X, y, Z}, {r, t, 0}, {-r, t, 0});
      m.quad({X, y, -Z}, {-X, y, -Z}, {-r, t, 0}, {r, t, 0});
      for (float s : {-1.f, 1.f}) m.quad({s * X, y, s * Z}, {s * X, y, -s * Z}, {s * r, t, 0}, {s * r, t, 0});
    } else {
      const float X = W + .25f, Z = D + .25f;
      const auto at = [&](int i, float x) { return vec3{x, H + sinf(PI * i / 6) * .45f, -cosf(PI * i / 6) * Z}; };
      for (float z : {-Z, Z}) m.bbox({-X, H - .06f, z - .03f}, {X, H + .02f, z + .03f});
      for (float x : {-X, X}) {
        m.bbox({x - .03f, H - .06f, -Z}, {x + .03f, H, Z});
        for (int i = 0; i < 6; i++) m.cyl(at(i, x), at(i + 1, x), .03f, .03f, 4, false);
      }
      m.st = S(0xc8ccca, M_PLAIN, .4f);
      for (int i = 0; i < 6; i++) {
        const vec3 a = at(i, -X), b = at(i, X), c = at(i + 1, X), d = at(i + 1, -X);
        m.quad(d, c, b, a), m.quad(a, b, c, d);
        for (vec3 p : {a, b}) {  // the ends
          const vec3 q = p.x < 0 ? d : c, u{p.x, H, p.z}, v{p.x, H, q.z};
          m.quad(u, v, q, p), m.quad(v, u, p, q);
        }
      }
    }
    const float t = .012f;
    m.st = S(0x2458a8, M_PLAIN, .5f);  // tape, so that nobody walks into the glass
    m.bbox({-W, 1.1f, D - t}, {W, 1.16f, D + t}, 3);
    for (float x : {-W, W}) m.bbox({x - t, 1.1f, -D}, {x + t, 1.16f, D}, 48);
    MB g(&glass);
    g.st = S(0x8fb0a8, M_PANE, .1f);
    g.quad({-W, .2f, D}, {W, .2f, D}, {W, H - .1f, D}, {-W, H - .1f, D});
    for (float x : {-W, W}) g.quad({x, .2f, -D}, {x, .2f, D}, {x, H - .1f, D}, {x, H - .1f, -D});
    solid(SOL_BOX, {0, 0, D - .05f}, {W + .05f, 0, .1f}, 0, 0, 2.6f, 2.6f, SF_METAL, true);
    for (float x : {-W, W}) solid(SOL_BOX, {x, 0, 0}, {.08f, 0, D}, 0, 0, 2.6f, 2.6f, SF_METAL, true);
  }
  static void cartWheel(MB &m, vec3 h, float q) {  // pressed steel disc with holes and a red hub cap, on the outer face of a tyre; q is the side
    vec3 d{0, 0, q * .006f};
    m.st = S(0xd0d4d6, M_METAL, .35f, 0, .5f);
    m.cyl(h, h + d, .185f, .18f, 24);
    m.st = S(0x18181a, M_RUBBER, .8f);
    for (int i = 0; i < 6; i++) {
      float a = TAU * i / 6;
      vec3 o{cosf(a) * .115f, sinf(a) * .115f, 0};
      m.cyl(h + o, h + o + d * 1.4f, .036f, .036f, 10);
    }
    m.st = S(0xc21d1d, M_PLAIN, .35f);
    m.cyl(h, h + d * 5, .052f, .04f, 12);
  }
  void hotdog(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    m.st = S(0xaab0b4, M_PLAIN, .28f, 0, .75f);
    m.roundBox({0, .75f, 0}, {.85f, .38f, .42f}, .03f);
    m.box({0, 1.16f, 0}, {.9f, .03f, .47f});
    m.box({-.3f, 1.26f, .1f}, {.3f, .08f, .2f});
    m.st = S(0x18181a, M_RUBBER, .8f);
    for (float s : {-.45f, .45f})
      for (float q : {-.44f, .44f}) m.cyl({s, .26f, q - .035f}, {s, .26f, q + .035f}, .26f, .26f, 24);
    for (float s : {-.45f, .45f})
      for (float q : {-1.f, 1.f}) cartWheel(m, {s, .26f, q * .474f}, q);
    for (float s : {-1.f, 1.f}) sign(xform(m.X, {-.75f * s, .5f, .425f * s}), xdir(m.X, {1.5f * s, 0, 0}), {0, .46f, 0}, tHot);
    sign(xform(m.X, {.86f, .5f, .3f}), xdir(m.X, {0, 0, -.6f}), {0, .6f, 0}, tMenu);
    m.st = S(0xb0b4b8, M_METAL, .3f, 0, .9f);
    m.cyl({.4f, 1.15f, 0}, {.4f, 2.7f, 0}, .022f, .022f, 8);
    for (int i = 0; i < 12; i++) {
      float a = TAU * i / 12, b = TAU * (i + 1) / 12;
      m.st = S(i & 1 ? 0xf5c518 : 0x2456a8, M_CLOTH);
      vec3 t{.4f, 2.75f, 0}, p{.4f + cosf(a) * 1.15f, 2.3f, sinf(a) * 1.15f}, q{.4f + cosf(b) * 1.15f, 2.3f, sinf(b) * 1.15f};
      vec3 n = norm(cross(q - t, p - t));
      uint32_t k = m.vert(t, n, {0, 0});
      m.vert(p, n, {1, 0});
      m.vert(q, n, {0, 1});
      m.tri(k, k + 1, k + 2);
      vec3 dn{0, -.14f, 0};
      m.quad(p + dn, q + dn, q, p);
    }
    for (int i = 0; i < 6; i++) {
      m.st = S(i & 1 ? 0xc21d1d : 0xe8c020, M_PLAIN, .3f);
      m.cyl({.35f + i * .08f, 1.19f, -.25f}, {.35f + i * .08f, 1.37f, -.25f}, .028f, .018f, 8);
    }
    solid(SOL_BOX, {x, 0, z}, {.9f, 0, .48f}, yaw, 0, 1.3f, 1.3f, SF_METAL, true);
    emit.push_back({3, xform(m.X, {-.3f, 1.35f, .1f})});
  }
  void dumpster(float x, float z, float yaw, unsigned c, int tag) {  // low two-yard container, both long rims can be ground
    const float by = ground(x, z, 2).y, H = 1.0f;
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    m.st = S(c, M_METAL, .6f);
    for (float s : {-1.f, 1.f}) {
      m.quad({-1.f * s, .13f, .72f * s}, {1.f * s, .13f, .72f * s}, {1.05f * s, H - .06f, .8f * s}, {-1.05f * s, H - .06f, .8f * s});
      for (float q : {-.7f, 0.f, .7f}) m.box({q, .54f, .765f * s}, {.04f, .40f, .035f});
      sign(xform(m.X, {-.62f * s, .2f, .815f * s}), xdir(m.X, {1.24f * s, 0, 0}), {0, .52f, 0}, tTags[(tag + (s > 0 ? 0 : 2)) & 7]);
      m.box({1.08f * s, .72f, 0}, {.05f, .05f, .5f});
    }
    m.box({0, .53f, 0}, {1.02f, .40f, .72f});
    m.st = S(0x8a9094, M_METAL, .4f, 0, .6f);
    for (float s : {-1.f, 1.f}) m.box({0, H - .03f, .8f * s}, {1.08f, .03f, .035f});
    m.st = S(0x1c1e1e, M_PLAIN, .6f);
    for (float s : {-.53f, .53f}) m.box({s, H - .035f, 0}, {.51f, .03f, .765f});
    m.st = S(0x18181a, M_RUBBER, .7f);
    for (float a : {-.8f, .8f})
      for (float b : {-.55f, .55f}) m.cyl({a, .08f, b - .04f}, {a, .08f, b + .04f}, .08f, .08f, 8);
    solid(SOL_BOX, {x, 0, z}, {1.05f, 0, .8f}, yaw, 0, by + H, by + H, SF_METAL, true);
    vec3 f = yawDir(yaw), r{-f.z, 0, f.x}, k{x, by + H + .005f, z};
    for (float s : {-.8f, .8f}) rail({k + r * s - f * 1.05f, k + r * s + f * 1.05f}, SF_METAL, "Dumpster");
  }
  void manhole(float x, float z, bool steam) {
    MB m = mb();
    m.st = S(0x3a3634, M_METAL, .55f, 0, .6f);
    m.cyl({x, .001f, z}, {x, .008f, z}, .42f, .42f, 24);
    m.st = S(0x24211f, M_METAL, .7f, 0, .4f);
    for (int i = -3; i <= 3; i++)
      for (int j = -3; j <= 3; j++)
        if (i * i + j * j < 11) m.box({x + i * .1f, .009f, z + j * .1f}, {.03f, .004f, .03f});
    if (steam) emit.push_back({2, {x, .02f, z}});
  }
  void steamStack(float x, float z) {
    MB m = mb();
    m.X = mAt({x, 0, z});
    for (int i = 0; i < 7; i++) {
      m.st = S(i & 1 ? 0xf2efe8 : 0xf06a14, M_PLAIN, .5f);
      float a = i * .42f, b = a + .42f;
      m.cyl({0, a, 0}, {0, b, 0}, .27f, .27f, 18, i == 6);
    }
    m.st = S(0xf06a14, M_PLAIN);
    m.cyl({0, 0, 0}, {0, .06f, 0}, .5f, .42f, 18);
    solid(SOL_CYL, {x, 0, z}, {.3f, 0, .3f}, 0, 0, 3, 3, SF_METAL, true);
    emit.push_back({2, {x, 2.95f, z}});
  }
  void subway(float x0, float x1, float z0, float z1) {  // stair opening runs along x, entered from the west end
    MB m = mb();
    float y = CURB;
    m.st = S(0x6a6a66, M_STONE, .8f, 0, .1f);
    m.quad({x0, -3, z0}, {x1, -3, z0}, {x1, y, z0}, {x0, y, z0});
    m.quad({x1, -3, z1}, {x0, -3, z1}, {x0, y, z1}, {x1, y, z1});
    m.quad({x1, -3, z0}, {x1, -3, z1}, {x1, y, z1}, {x1, y, z0});
    m.st = S(0x8a8a84, M_SIDEWALK, .8f);
    int n = 16;
    for (int i = 0; i < n; i++) {
      float xa = lerp(x0, x1, (float)i / n), h = y - (i + 1) * .19f;
      m.bbox({xa, h - .3f, z0}, {xa + (x1 - x0) / n + .02f, h, z1}, 4);
    }
    Finish gr = S(0x1f5a3c, M_METAL, .42f);
    m.st = gr;
    auto side = [&](vec3 a, vec3 b, const char *nm) {
      vec3 d = norm(b - a);
      float L = len(b - a);
      m.st = S(0x9a9488, M_STONE, .8f, 0, .4f);
      mat4 X = mTrans((a + b) * .5f) * mQuat(qbasis(d, {0, 1, 0}));
      m.X = X;
      m.box({0, .1f, 0}, {L * .5f + .08f, .1f, .09f});
      m.st = gr;
      m.box({0, .98f, 0}, {L * .5f + .06f, .035f, .045f});
      m.box({0, .32f, 0}, {L * .5f, .02f, .02f});
      int k = (int)(L / .14f);
      for (int i = 0; i <= k; i++) m.box({-L * .5f + L * i / k, .62f, 0}, {.009f, .34f, .009f});
      for (int i = 0; i <= 3; i++) m.box({-L * .5f + L * i / 3, .55f, 0}, {.035f, .5f, .035f});
      m.X = mat4();
      vec3 u{0, 1.015f, 0};
      solid(SOL_BOX, (a + b) * .5f, {L * .5f, 0, .07f}, atan2f(d.z, d.x), 0, a.y + 1.01f, a.y + 1.01f, SF_METAL, true);
      rail({a + u, b + u}, SF_METAL, nm);
    };
    side({x0, y, z0}, {x1, y, z0}, "Subway Rail");
    side({x0, y, z1}, {x1, y, z1}, "Subway Rail");
    side({x1, y, z0}, {x1, y, z1}, "Subway Rail");
    solid(SOL_BOX, {(x0 + x1) * .5f, 0, (z0 + z1) * .5f}, {(x1 - x0) * .5f, 0, (z1 - z0) * .5f}, 0, 0, y + .96f, y + .96f, SF_WOOD, true);
    for (int i = 0; i < 4; i++) {
      float a = lerp(x0 + .06f, x1 - .06f, i * .25f), b = lerp(x0 + .06f, x1 - .06f, (i + 1) * .25f) - .015f;
      m.st = S(rgb(i % 2 ? 0xb8905c : 0xa88250), M_PLY, .6f);
      m.bbox({a, y + .925f, z0 + .05f}, {b, y + .945f + (i % 2) * .015f, z1 - .05f});
    }
    m.st = S(0x7a5a38, M_WOOD, .9f);
    for (float x = x0 + .3f; x < x1; x += 1.2f) m.bbox({x, y + .84f, z0 + .05f}, {x + .09f, y + .925f, z1 - .05f});  // boarded over while the station is closed
    for (float z : {z0, z1}) {
      m.st = gr;
      m.cyl({x0, y, z}, {x0, y + 2.6f, z}, .06f, .05f, 10);
      m.st = S(0x5cff9a, M_GLOW, .4f, .10f);
      m.ball({x0, y + 2.78f, z}, {.2f, .2f, .2f}, 18, 12);
      m.st = gr;
      m.cyl({x0, y + 2.56f, z}, {x0, y + 2.62f, z}, .12f, .12f, 12);
    }
    {
      float zc = (z0 + z1) * .5f;
      m.st = S(0xd8dcd4, M_CARPAINT, .3f);
      m.bbox({x1 - .06f, -2.9f, z0}, {x1 - .02f, -.9f, z1});
      m.st = S(0x1f5a3c, M_CARPAINT, .3f);
      m.bbox({x1 - .07f, -1.25f, z0}, {x1 - .05f, -1.1f, z1});
      m.st = S(0x0a0a0c, M_PLAIN);
      m.bbox({x1 - .08f, -2.9f, zc - .5f}, {x1 - .05f, -1.35f, zc + .5f});
      m.st = S(0xfff0c8, M_GLOW, .5f, .2f);
      m.box({x1 - .35f, -.75f, zc}, {.05f, .03f, .3f});
    }
    {
      auto ch = sag({x0, y + .92f, z0}, {x0, y + .92f, z1}, .10f, 10);
      m.st = S(0xb8bcc0, M_METAL, .35f, 0, .8f);
      for (int i = 0; i < 10; i++) m.cyl(ch[i], ch[i + 1], .014f, .014f, 5, false);
      decal(m, {x0 - .02f, y + .30f, z0 + .42f}, {0, 0, z1 - z0 - .84f}, {0, .52f, 0}, tShuttle);
      m.st = S(0x8a8e92, M_METAL, .5f);
      m.bbox({x0 - .015f, y + .28f, z0 + .40f}, {x0 + .01f, y + .84f, z1 - .40f});
      solidBox({x0 - .05f, 0, z0}, {x0 + .05f, y + .95f, z1}, SF_METAL, true);
    }
    m.st = S(0x141414, M_METAL, .5f);
    m.bbox({x0 - .03f, y + 1.95f, z0}, {x0 + .03f, y + 2.35f, z1});
    sign({x0 - .035f, y + 1.97f, z0}, {0, 0, z1 - z0}, {0, .36f, 0}, tMetro, .10f);
    sign({x0 + .035f, y + 1.97f, z1}, {0, 0, z0 - z1}, {0, .36f, 0}, tMetro, .10f);
  }
  void boombox(vec3 p, float yaw) {
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(0x24262a, M_METAL, .4f, 0, .3f);
    m.roundBox({0, .17f, 0}, {.36f, .16f, .1f}, .02f);
    for (float s : {-.22f, .22f}) {
      m.st = S(0x9aa0a6, M_METAL, .3f, 0, .9f);
      m.cyl({s, .15f, .1f}, {s, .15f, .115f}, .115f, .115f, 18);
      m.st = S(0x101012, M_CLOTH);
      m.cyl({s, .15f, .112f}, {s, .15f, .12f}, .095f, .095f, 18);
    }
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
    m.box({0, .13f, .1f}, {.08f, .06f, .012f});
    m.box({0, .28f, .1f}, {.3f, .02f, .01f});
    std::vector<vec3> h{{-.3f, .33f, 0}, {-.3f, .43f, 0}, {.3f, .43f, 0}, {.3f, .33f, 0}};
    m.tube(h, .014f, 6);
    m.cyl({.3f, .33f, -.05f}, {.55f, .85f, -.05f}, .005f, .004f, 5);
  }

  // ---- block-party dressing and kerb clutter ----
  static std::vector<vec3> sag(vec3 a, vec3 b, float drop, int n) {
    std::vector<vec3> p;
    for (int i = 0; i <= n; i++) {
      float t = (float)i / n;
      p.push_back(lerp(a, b, t) - vec3{0, drop * 4 * t * (1 - t), 0});
    }
    return p;
  }
  void wire(const std::vector<vec3> &p, float r, unsigned c = 0x15161a) {
    MB m = mb();
    m.st = S(c, M_PLAIN, .7f);
    for (size_t i = 0; i + 1 < p.size(); i++) m.cyl(p[i], p[i + 1], r, r, 4, false);
  }
  void stringLights(vec3 a, vec3 b, float drop) {
    int n = std::max(6, (int)(len(b - a) / .62f));
    auto p = sag(a, b, drop, n);
    wire(p, .010f);
    MB m = mb();
    static const unsigned c[] = {0xffc870, 0xffc870, 0xff6a5a, 0xffc870, 0x70c8ff, 0xffc870, 0x9aff8a};
    for (int i = 1; i < n; i++) {
      m.st = S(0x202020, M_PLAIN);
      m.box(p[i] - vec3{0, .03f, 0}, {.012f, .025f, .012f}, 12);
      m.st = S(c[i % 7], M_GLOW, .4f, .12f);
      m.ball(p[i] - vec3{0, .09f, 0}, {.036f, .046f, .036f}, 6, 4);
    }
  }
  void pennants(vec3 a, vec3 b, float drop, int seed) {
    int n = std::max(6, (int)(len(b - a) / .42f));
    auto p = sag(a, b, drop, n);
    wire(p, .008f, 0xe8e4d8);
    MB m = mb();
    Rng r(seed);
    static const unsigned c[] = {0xe5186f, 0xf7b32b, 0x1f8fb0, 0xf26430, 0x7a50e0, 0x3fae5a};
    vec3 d = norm(b - a), s = norm(cross(d, vec3{0, 1, 0}));
    for (int i = 0; i < n; i++) {
      m.st = S(c[(i + seed) % 6], M_CLOTH, .9f);
      vec3 q = lerp(p[i], p[i + 1], .08f), w = lerp(p[i], p[i + 1], .92f), t = (q + w) * .5f - vec3{0, .42f, 0} + s * r.r(-.12f, .12f),
           nn = norm(cross(w - q, t - q));
      uint32_t k = m.vert(q, nn, {0, 0});
      m.vert(w, nn, {1, 0});
      m.vert(t, nn, {.5f, 1});
      m.tri(k, k + 1, k + 2);
    }
  }
  // Vinyl banner hung between two cables, printed on both sides. a = lower left corner for a viewer facing it, r = width vector.
  void banner(vec3 a, vec3 r, float h, vec4 uv) {
    MB m = mb();
    vec3 n = norm(cross(r, vec3{0, 1, 0}));
    for (float s : {1.f, -1.f}) {
      m.st = S({1, 1, 1}, M_SIGN, .6f, .02f);
      patch(
          m, 24, 2,
          [&](float u, float v) {
            float k = s > 0 ? u : 1 - u;
            return a + r * k + vec3{0, h * v, 0} + n * (.07f * sinf(k * 17) * (1 - v * .6f) + s * .006f);
          },
          uv);
    }
  }
  void sneakers(vec3 p, unsigned c, int seed) {
    MB m = mb();
    Rng rr(seed);
    m.st = S(0xe8e4d8, M_CLOTH);
    for (float s : {-1.f, 1.f}) {
      float drop = .38f + (s > 0 ? .10f : 0);
      vec3 q = p + vec3{0, -drop, s * .06f};
      m.st = S(0xe8e4d8, M_CLOTH);
      m.cyl(p, q, .006f, .006f, 4, false);
      m.X = mTrans(q) * mYaw(rr.r(0, 6)) * mQuat(qaxis({0, 0, 1}, -1.15f));
      m.st = S(c, M_CLOTH, .7f);
      Ring b[] = {{{-.04f, -.03f, 0}, {.05f, 0, 0}, {0, 0, .042f}, rgb(c)},
                  {{-.03f, -.10f, 0}, {.06f, 0, 0}, {0, 0, .045f}, rgb(c)},
                  {{.02f, -.15f, 0}, {.11f, 0, 0}, {0, 0, .048f}, rgb(c)},
                  {{.025f, -.175f, 0}, {.12f, 0, 0}, {0, 0, .048f}, rgb(c)}};
      m.loft(b, 4, 10);
      m.st = S(0xf4f0e6, M_PLAIN, .5f);
      m.box({.025f, -.19f, 0}, {.13f, .016f, .05f});
      m.X = mat4();
    }
  }
  void meter(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    m.st = S(0x8d9396, M_METAL, .45f, 0, .7f);
    m.cyl({0, 0, 0}, {0, 1.12f, 0}, .032f, .032f, 8, false);
    m.cyl({0, 0, 0}, {0, .03f, 0}, .07f, .06f, 10);
    m.st = S(0x6a7074, M_METAL, .4f, 0, .6f);
    m.roundBox({0, 1.22f, 0}, {.065f, .10f, .085f}, .02f);
    m.st = S(0x9aa4a8, M_METAL, .3f, 0, .8f);
    m.cyl({-.055f, 1.32f, 0}, {.055f, 1.32f, 0}, .086f, .086f, 14);
    for (float s : {-1.f, 1.f}) decal(m, {.058f * s, 1.29f, .05f * s}, {0, 0, -.10f * s}, {0, .09f, 0}, tMeter);
    solid(SOL_CYL, {x, 0, z}, {.045f, 0, .045f}, 0, 0, CURB + 1.4f, CURB + 1.4f, SF_METAL, true);
  }
  void kerbBin(int kind) {
    MB m = mb();
    Rng r(kind * 7 + 1);
    const auto tub = [&](float w, float d, float h, float in, unsigned col, float rim) {  // open, narrower at its foot
      m.st = S(col, M_PLAIN, .45f);
      for (int i = 0; i < 4; i++) {
        const float a = i * PI / 2;
        const float hw = i & 1 ? d : w, hd = i & 1 ? w : d, c = cosf(a), s = sinf(a);
        const auto P = [&](float x, float y, float z) { return vec3{x * c + z * s, y, z * c - x * s}; };
        m.quad(P(-hw * in, .01f, hd * in), P(hw * in, .01f, hd * in), P(hw, h, hd), P(-hw, h, hd));
        m.quad(P(hw - .012f, h, hd - .012f), P(hw * in, .05f, hd * in - .012f), P(-hw * in, .05f, hd * in - .012f), P(-hw + .012f, h, hd - .012f));
        m.quad(P(-hw - rim, h - .03f, hd + rim), P(hw + rim, h - .03f, hd + rim), P(hw + rim, h, hd + rim), P(-hw - rim, h, hd + rim));
        m.quad(P(-hw - rim, h, hd + rim), P(hw + rim, h, hd + rim), P(hw - .012f, h, hd - .012f), P(-hw + .012f, h, hd - .012f));
      }
    };
    if (kind == PR_BLUEBOX) {
      tub(.26f, .19f, .33f, .86f, 0x27528f, .012f);
      static const unsigned c[] = {0xb9b4a6, 0x9a7f58, 0xd8d6cf, 0x8fa39a, 0xa6402f, 0x6d7f93, 0xcfc7b2, 0x4f6b4a};
      for (int i = 0; i < 16; i++) {  // papers, tins, bottles, cartons
        m.X = mAt({r.r(-.19f, .19f), r.r(.20f, .34f), r.r(-.12f, .12f)}, r.r(0, 6)) * mQuat(qaxis(norm(r.dir() + vec3{.01f, 0, 0}), r.r(-.8f, .8f)));
        m.st = S(c[r.i(8)], M_PLAIN, r.chance(.4f) ? .3f : .85f);
        if (i % 3 == 0)
          m.cyl({0, -.08f, 0}, {0, .09f, 0}, .034f, i % 2 ? .034f : .014f, 7);
        else
          m.box({0, 0, 0}, {r.r(.04f, .10f), i % 3 == 1 ? .006f : r.r(.03f, .06f), r.r(.05f, .12f)});
      }
      m.X = mat4();
    } else if (kind == PR_GREENBIN) {
      tub(.17f, .19f, .42f, .82f, 0x3d6b3a, .015f);
      m.st = S(0x355f33, M_PLAIN, .45f);
      m.box({0, .445f, 0}, {.195f, .022f, .21f});
      m.box({0, .475f, .05f}, {.14f, .012f, .11f});
      m.st = S(0x26282a, M_PLAIN, .6f);
      m.box({0, .53f, -.17f}, {.13f, .012f, .012f});
      for (float x : {-.13f, .13f}) m.box({x, .49f, -.17f}, {.012f, .045f, .012f}), m.cyl({x * 1.3f - .015f, .07f, -.16f}, {x * 1.3f + .015f, .07f, -.16f}, .07f, .07f, 9);
    } else {
      m.st = S(0x4a4d50, M_PLAIN, .5f);
      m.cyl({0, .01f, 0}, {0, .62f, 0}, .20f, .255f, 16);
      m.cyl({0, .60f, 0}, {0, .65f, 0}, .275f, .275f, 16);
      m.cyl({0, .65f, 0}, {0, .71f, 0}, .27f, .12f, 16);
      m.box({0, .73f, 0}, {.07f, .012f, .015f});
      for (float s : {-1.f, 1.f}) m.box({s * .27f, .50f, 0}, {.02f, .02f, .06f});
    }
  }
  void garbage(float x, float z, int n, int seed, float r0 = .55f) {  // black bags heaped at the kerb, plus a broken-down box
    MB m = mb();
    Rng r(seed);
    float by = ground(x, z, 1).y;
    for (int i = 0; i < n; i++) {
      float a = r.r(0, TAU), d = i < n * 2 / 3 ? r.r(.1f, r0) : r.r(0, .2f), s = r.r(.20f, .30f), y = by + (i < n * 2 / 3 ? 0 : .30f);
      vec3 c{x + cosf(a) * d * 1.3f, y, z + sinf(a) * d * .55f};
      vec3 col = rgb(r.chance(.75f) ? 0x17181b : r.chance(.5f) ? 0xd8d8d2 : 0x2c4a7a);
      m.X = mAt(c, r.r(0, 6));
      m.st = S(col, M_PLAIN, .28f);
      float ph = r.r(0, 6);
      patch(m, 12, 7, [&](float u, float v) {
        float t = u * TAU, h = v < .82f ? sinf(v / .82f * PI * .86f + .12f) : lerp(.30f, .10f, (v - .82f) / .10f) + (v > .93f ? .12f : 0.f),
              w = 1 + .10f * sinf(t * 3 + ph) + .07f * sinf(t * 7 + ph + v * 5);
        return vec3{cosf(t) * h * s * w, s * 1.75f * powf(v, .85f), sinf(t) * h * s * w};
      });
      m.X = mat4();
    }
    if (r.chance(.8f)) {
      m.X = mAt({x + r0 * 1.5f, by, z}, r.r(-.4f, .4f)) * mQuat(qaxis({0, 0, 1}, .28f));
      m.st = S(0xa87c4c, M_PLAIN, .9f);
      m.box({0, .32f, 0}, {.03f, .32f, .30f});
      m.st = S(0xc8a878, M_PLAIN, .9f);
      m.box({.032f, .32f, 0}, {.002f, .32f, .025f});
      m.X = mat4();
    }
    solid(SOL_BOX, {x, 0, z}, {r0 * 1.35f + .12f, 0, r0 * .55f + .18f}, 0, 0, by + .42f, by + .42f, SF_CONCRETE, true);
  }
  void crate(MB &m, vec3 p, float yaw, unsigned c, int fill = 0) {  // milk crate; fill 1 records, 2 fruit
    mat4 X = m.X;
    m.X = X * mAt(p, yaw);
    m.st = S(c, M_PLAIN, .5f);
    const float h = .14f, w = .165f;
    for (float s : {-1.f, 1.f}) {
      m.box({0, h, s * w}, {w, .02f, .007f});
      m.box({s * w, h, 0}, {.007f, .02f, w});
      for (float y : {.025f, h * 2 - .02f}) {
        m.box({0, y, s * w}, {w, .022f, .008f});
        m.box({s * w, y, 0}, {.008f, .022f, w});
      }
      for (int i = -2; i <= 2; i++) {
        m.box({i * w * .49f, h, s * w}, {.012f, h, .007f}, 12);
        m.box({s * w, h, i * w * .49f}, {.007f, h, .012f}, 12);
      }
    }
    m.box({0, .012f, 0}, {w, .010f, w});
    Rng r((int)(p.x * 31 + p.z * 17 + p.y * 7) + 9);
    static const unsigned rc[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0xf4f0e4, 0x1a7a3c, 0x222228, 0xe5186f};
    if (fill == 1)
      for (int i = 0; i < 9; i++) {
        m.st = S(rc[r.i(7)], M_PLAIN, .6f);
        m.box({-.13f + i * .032f, .19f, 0}, {.008f, .155f, .15f});
      }
    if (fill == 2) {
      static const unsigned fc[] = {0xe8861c, 0xc21d1d, 0x7ab040, 0xf2c230};
      unsigned q = fc[r.i(4)];
      for (int i = 0; i < 9; i++) {
        m.st = S(rgb(q) * r.r(.85f, 1.1f), M_PLAIN, .45f);
        m.ball({-.10f + (i % 3) * .10f, .25f + r.r(0, .03f), -.10f + (i / 3) * .10f}, {.055f, .052f, .055f}, 8, 5);
      }
    }
    m.X = X;
  }
  void bikeRack(float x, float z, float yaw, int bikes) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    static const unsigned fc[] = {0xd8301f, 0x2f8fd0, 0x3a3e42};
    for (int i = 0; i < 3; i++) {
      float q = (i - 1) * .75f;
      m.st = S(0x9aa0a4, M_METAL, .35f, 0, .85f);
      std::vector<vec3> a;
      for (int k = 0; k <= 8; k++) {
        float t = PI * k / 8;
        a.push_back({q, .62f + sinf(t) * .24f, -cosf(t) * .24f});
      }
      a.insert(a.begin(), {q, 0, -.24f});
      a.push_back({q, 0, .24f});
      m.tube(a, .024f, 7);
      if (i >= bikes) continue;
      // a locked ten-speed leaning on the hoop
      mat4 X = m.X;
      m.X = X * mTrans({q + .10f, 0, 0}) * mYaw(PI / 2) * mQuat(qaxis({1, 0, 0}, .13f));
      m.st = S(0x18181a, M_RUBBER, .8f);
      for (float w : {-.50f, .52f}) {
        vec3 o{w, .33f, 0};
        for (int k = 0; k < 18; k++) {
          float s = TAU * k / 18, t = TAU * (k + 1) / 18;
          m.st = S(0x18181a, M_RUBBER, .8f);
          m.cyl(o + vec3{cosf(s) * .32f, sinf(s) * .32f, 0}, o + vec3{cosf(t) * .32f, sinf(t) * .32f, 0}, .014f, .014f, 5, false);
          m.st = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
          if (k % 2 == 0) m.cyl(o, o + vec3{cosf(s) * .30f, sinf(s) * .30f, 0}, .0025f, .0025f, 3, false);
        }
        m.cyl(o - vec3{0, 0, .05f}, o + vec3{0, 0, .05f}, .02f, .02f, 6);
      }
      m.st = S(fc[i], M_CARPAINT, .3f);
      vec3 bb{-.06f, .29f, 0}, st{-.17f, .80f, 0}, hd{.35f, .78f, 0}, rw{-.50f, .33f, 0}, fw{.52f, .33f, 0};
      m.cyl(bb, st, .015f, .015f, 6);
      m.cyl(st - vec3{0, .05f, 0}, hd, .015f, .015f, 6);
      m.cyl(bb, hd - vec3{0, .08f, 0}, .017f, .017f, 6);
      m.cyl(bb, rw, .010f, .010f, 5);
      m.cyl(st - vec3{0, .05f, 0}, rw, .009f, .009f, 5);
      m.cyl(hd + vec3{.0f, .06f, 0}, fw, .012f, .011f, 5);
      m.st = S(0x18181a, M_RUBBER, .7f);
      m.roundBox(st + vec3{-.02f, .06f, 0}, {.12f, .022f, .05f}, .018f);
      vec3 hb = hd + vec3{.03f, .10f, 0};
      m.cyl(hb - vec3{0, 0, .20f}, hb + vec3{0, 0, .20f}, .012f, .012f, 6);
      for (float s : {-.20f, .20f}) m.tube({hb + vec3{0, 0, s}, hb + vec3{.10f, -.02f, s}, hb + vec3{.09f, -.13f, s}, hb + vec3{0, -.15f, s}}, .012f, 5);
      m.st = S(0x8a9094, M_METAL, .3f, 0, .9f);
      m.cyl(bb - vec3{0, 0, .035f}, bb + vec3{0, 0, .012f}, .09f, .09f, 14);
      m.cyl(bb + vec3{-.12f, -.12f, .06f}, bb + vec3{.12f, .12f, -.06f}, .010f, .010f, 4);
      m.st = S(0xf2c21a, M_RUBBER, .6f);
      std::vector<vec3> lk;
      for (int k = 0; k <= 9; k++) {
        float t = TAU * k / 9;
        lk.push_back({-.02f + cosf(t) * .11f, .62f + sinf(t) * .11f, -.05f + sinf(t * 2) * .03f});
      }
      m.tube(lk, .011f, 5);
      m.X = X;
    }
    solid(SOL_BOX, {x, 0, z}, {.85f, 0, bikes ? .55f : .28f}, yaw, 0, CURB + .88f, CURB + .88f, SF_METAL, true);
  }
  // ---- fixtures of the wider city, built at the origin with y = 0 on the sidewalk ----
  void signPost() {
    MB m = mb();
    m.st = S(0x5a625e, M_METAL, .55f, 0, .4f);
    m.box({0, 1.3f, 0}, {.022f, 1.3f, .03f}, 4);
    for (float s : {-1.f, 1.f}) {
      decal(m, {.026f * s, 1.95f, .155f * s}, {0, 0, -.31f * s}, {0, .45f, 0}, tNoPark);
    }
    solid(SOL_CYL, {0, 0, 0}, {.05f, 0, .05f}, 0, 0, 2.6f, 2.6f, SF_METAL, true);
  }
  // Three metres of sidewalk shed. The wall is at x = 0, the road beyond x = 4.
  void shedBay() {
    MB m = mb();
    Finish pipe = S(0x9aa0a0, M_METAL, .5f, 0, .7f);
    m.st = pipe;
    for (float x : {.35f, 3.6f})
      for (float z : {-1.5f, 1.5f}) {
        m.cyl({x, 0, z}, {x, 2.95f, z}, .045f, .045f, 7, false);
        m.box({x, .03f, z}, {.12f, .03f, .12f}, 4);
        solid(SOL_CYL, {x, 0, z}, {.07f, 0, .07f}, 0, 0, 2.95f, 2.95f, SF_METAL, true);
      }
    m.cyl({3.6f, 1.9f, -1.5f}, {3.6f, 2.9f, 1.5f}, .022f, .022f, 5, false);
    m.cyl({3.6f, 2.9f, -1.5f}, {3.6f, 1.9f, 1.5f}, .022f, .022f, 5, false);
    for (float x : {.35f, 2.f, 3.6f}) m.box({x, 2.92f, 0}, {.05f, .07f, 1.5f}, 48);
    m.st = S(0x6a4c2e, M_WOOD, .9f);
    m.bbox({.1f, 3.0f, -1.5f}, {3.85f, 3.14f, 1.5f}, 48);
    solidBox({.1f, 3.0f, -1.5f}, {3.85f, 3.14f, 1.5f}, SF_WOOD);
    m.st = S(0x2f5a8a, M_PLY, .8f);
    m.bbox({3.8f, 3.14f, -1.5f}, {3.86f, 4.15f, 1.5f}, 4 | 48);
    decal(m, {3.87f, 3.3f, 1.35f}, {0, 0, -2.7f}, {0, .64f, 0}, tShed);
    m.st = S(0xffe2b0, M_GLOW, .5f, .4f);
    m.box({2, 2.82f, 0}, {.05f, .03f, .3f});
  }
  void newsstand() {  // kiosk facing +x with a wall of magazines under a raised shutter
    MB m = mb();
    m.st = S(0x24453a, M_METAL, .5f, 0, .2f);
    m.bbox({-.95f, 0, -1.9f}, {-.85f, 2.5f, 1.9f});
    for (float z : {-1.9f, 1.8f}) m.bbox({-.95f, 0, z}, {.75f, 2.5f, z + .1f});
    m.bbox({-1.05f, 2.5f, -2.0f}, {1.0f, 2.62f, 2.0f});
    m.st = S(0x1c342c, M_METAL, .5f);
    m.quad({.75f, 2.4f, 1.9f}, {.75f, 2.4f, -1.9f}, {1.65f, 2.75f, -1.9f}, {1.65f, 2.75f, 1.9f});
    m.st = S(0x5a4a38, M_WOOD, .8f);
    m.bbox({-.85f, 0, -1.8f}, {.6f, .85f, 1.8f}, 4);
    decal(m, {-.6f, .87f, 1.78f}, {0, 0, -3.56f}, {0, 1.6f, 0}, tMags, .045f);
    m.st = S(0x2a221c, M_WOOD, .8f);
    for (int j = 0; j < 5; j++) m.bbox({-.6f, .87f + j * .32f, -1.8f}, {-.56f, .89f + j * .32f, 1.8f}, 48);
    m.st = S(0x3a2a20, M_CLOTH, .9f);
    m.box({-.35f, 1.35f, .1f}, {.14f, .32f, .24f}, 4);
    m.st = S(0x8a5a40, M_SKIN, .7f);
    m.ball({-.33f, 1.84f, .1f}, {.115f, .14f, .105f}, 10, 8);
    m.st = S(0x1c2430, M_CLOTH, .9f);
    m.ball({-.35f, 1.92f, .1f}, {.125f, .085f, .115f}, 10, 6);
    Rng r(5);
    for (int i = 0; i < 6; i++) {
      float z = 1.5f - i * .6f;
      m.st = S(0xd8d4c8, M_PLAIN, .9f);
      m.bbox({.15f, .85f, z - .4f}, {.5f, .85f + r.r(.06f, .2f), z}, 4);
    }
    for (int i = 0; i < 2; i++) {
      vec4 u = tMags;
      float t = (u.w - u.y) * .2f;
      u.y += t * (2 + i);
      u.w = u.y + t;
      decal(m, {.612f, .12f + i * .36f, 1.7f}, {0, 0, -3.4f}, {0, .33f, 0}, u);
    }
    decal(m, {1.655f, 2.66f, 1.6f}, {0, 0, -3.2f}, {0, .3f, 0}, tNewsTop, .1f);
    for (float s : {-1.f, 1.f}) decal(m, {s > 0 ? -.8f : .6f, .4f, 1.905f * s}, {1.4f * s, 0, 0}, {0, 1.9f, 0}, tBus, .1f);
    m.st = S(0xffe2b0, M_GLOW, .5f, .3f);
    m.box({.3f, 2.46f, 0}, {.05f, .02f, 1.2f});
    solidBox({-.95f, 0, -1.9f}, {.65f, 2.6f, 1.9f}, SF_METAL);
  }
  void foodCart() {  // coffee and doughnuts out of a steel box on wheels; the hatch is on -z
    MB m = mb();
    m.st = S(0xaab0b4, M_PLAIN, .28f, 0, .75f);
    m.bbox({-1.25f, .35f, -.7f}, {1.25f, 1.05f, .7f});
    m.bbox({-1.25f, 1.05f, .5f}, {1.25f, 2.15f, .7f});
    for (float x : {-1.25f, 1.05f}) m.bbox({x, 1.05f, -.7f}, {x + .2f, 2.15f, .5f});
    m.st = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
    m.bbox({-1.32f, 2.15f, -.76f}, {1.32f, 2.24f, .76f});
    m.quad({1.2f, 2.12f, -.72f}, {-1.2f, 2.12f, -.72f}, {-1.2f, 2.45f, -1.35f}, {1.2f, 2.45f, -1.35f});
    m.st = S(0x18181a, M_RUBBER, .8f);
    for (float x : {-.75f, .75f})
      for (float z : {-.66f, .6f}) m.cyl({x, .27f, z}, {x, .27f, z + .08f}, .27f, .27f, 24);
    for (float x : {-.75f, .75f}) {
      cartWheel(m, {x, .27f, -.66f}, -1);
      cartWheel(m, {x, .27f, .68f}, 1);
    }
    m.st = S(0xc8b48c, M_PLAIN, .6f, .05f);
    m.quad({1.05f, 1.06f, .49f}, {-1.05f, 1.06f, .49f}, {-1.05f, 2.14f, .49f}, {1.05f, 2.14f, .49f});
    static const unsigned dc[] = {0xc88a44, 0x6a3a1c, 0xf28ab0, 0xe0a050};
    for (int j = 0; j < 2; j++) {
      m.st = S(0xa8acae, M_METAL, .3f, 0, .8f);
      m.box({-.2f, 1.2f + j * .28f, -.45f + j * .12f}, {.75f, .01f, .16f});
      for (int i = 0; i < 9; i++)
        for (int k = 0; k < 2; k++) {
          m.st = S(dc[(i + j + k) % 4], M_PLAIN, .6f);
          m.cyl({-.85f + i * .165f, 1.215f + j * .28f, -.52f + j * .12f + k * .14f}, {-.85f + i * .165f, 1.25f + j * .28f, -.52f + j * .12f + k * .14f}, .06f,
                .055f, 7);
        }
    }
    m.st = S(0x9aa0a4, M_METAL, .25f, 0, .95f);
    m.cyl({.8f, 1.05f, -.3f}, {.8f, 1.6f, -.3f}, .14f, .14f, 12);
    decal(m, {1.2f, .42f, -.71f}, {-2.4f, 0, 0}, {0, .58f, 0}, tCoffee, .04f);
    decal(m, {-1.2f, 1.2f, .71f}, {2.4f, 0, 0}, {0, .58f, 0}, tCoffee, .04f);
    solid(SOL_BOX, {0, 0, 0}, {1.28f, 0, .72f}, 0, 0, 2.2f, 2.2f, SF_METAL, true);
    emit.push_back({3, {.8f, 1.7f, -.3f}});
  }
  void roundPlanter() {
    MB m = mb();
    m.st = S(0x9a948a, M_STONE, .8f, 0, 1);
    lathe(m, {0, 0, 0}, {0, 1, 0}, {{.34f, 0}, {.5f, .5f}, {.54f, .5f}, {.54f, .6f}, {.44f, .6f}, {.42f, .54f}, {0, .54f}}, 14);
    Rng r(3);
    foliage(m, {0, .85f, 0}, {.42f, .34f, .42f}, 60, r, .15f, .25f);
    solid(SOL_CYL, {0, 0, 0}, {.52f, 0, .52f}, 0, 0, .6f, .6f, SF_CONCRETE, true);
  }
  void vent(vec3 p, float yaw) {
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(0x1a1b1c, M_METAL, .7f);
    m.quad({-1.5f, .006f, .55f}, {1.5f, .006f, .55f}, {1.5f, .006f, -.55f}, {-1.5f, .006f, -.55f});
    m.st = S(0x6a6e6e, M_METAL, .5f, 0, .5f);
    for (int i = 0; i <= 20; i++) m.bbox({-1.5f + i * .148f, .006f, -.55f}, {-1.46f + i * .148f, .016f, .55f}, 4 | 48);
    for (float z : {-.57f, 0.f, .55f}) m.bbox({-1.5f, .006f, z}, {1.5f, .018f, z + .03f}, 4);
  }
  // Subway stairs at a corner: steps go down along +x between green railings, shut by a folding gate. p is the middle, at the kerb side. The street next to it
  // names the station.
  void station(vec3 p, float yaw) {
    const vec4 name = tStation[clampi((int)roundf(47 - p.z / ST_P), ST_LO, ST_HI) - ST_LO];
    MB m = mb();
    m.X = mAt(p, yaw);
    const float L = 2.2f, w = .72f;
    Finish gr = S(0x1f5a3c, M_METAL, .42f);
    vec3 c{0, 0, .95f};
    m.X = m.X * mTrans(c);
    m.st = S(0x0c0d0e, M_PLAIN, .9f);
    m.quad({-L, .008f, w}, {L, .008f, w}, {L, .008f, -w}, {-L, .008f, -w});
    m.st = S(0x9a9488, M_STONE, .8f, 0, .4f);
    for (float z : {-w, w}) m.box({0, .12f, z}, {L + .08f, .12f, .08f}, 4);
    m.box({L, .12f, 0}, {.08f, .12f, w}, 4);
    for (int i = 0; i < 5; i++) {
      m.st = S(rgb(0x8a8a84) * (1 - i * .19f), M_SIDEWALK, .8f);
      m.bbox({-L + i * .3f, .009f, -w}, {-L + i * .3f + .27f, .012f, w}, 4);
    }
    m.st = gr;
    auto rails_ = [&](vec3 a, vec3 b) {
      vec3 d = b - a;
      float l = len(d);
      vec3 u = d / l;
      m.cyl(a + vec3{0, 1.02f, 0}, b + vec3{0, 1.02f, 0}, .035f, .035f, 7);
      m.cyl(a + vec3{0, .34f, 0}, b + vec3{0, .34f, 0}, .018f, .018f, 5, false);
      int n = (int)(l / .15f);
      for (int i = 0; i <= n; i++) {
        vec3 q = a + u * (l * i / n);
        m.box(q + vec3{0, .66f, 0}, {.01f, .34f, .01f}, 12);
      }
      vec3 A = xform(m.X, a + vec3{0, 1.05f, 0}), B = xform(m.X, b + vec3{0, 1.05f, 0});
      rail({A, B}, SF_METAL, "Subway Rail");
      vec3 k = xform(m.X, (a + b) * .5f);
      solid(SOL_BOX, k, {l * .5f, 0, .06f}, atan2f(B.z - A.z, B.x - A.x), 0, p.y + 1.05f, p.y + 1.05f, SF_METAL, true);
    };
    rails_({-L, 0, -w}, {L, 0, -w});
    rails_({-L, 0, w}, {L, 0, w});
    rails_({L, 0, -w}, {L, 0, w});
    rails_({-L, 0, -w}, {-L, 0, w});
    m.st = S(0x8a8e92, M_METAL, .5f, 0, .5f);
    for (int i = 0; i < 9; i++)
      for (float s : {-1.f, 1.f}) {
        float z = -w + (i + .5f) * w * 2 / 9;
        m.cyl({-L, .1f, z - s * .08f}, {-L, 1.0f, z + s * .08f}, .008f, .008f, 4, false);
      }
    vec3 k = xform(m.X, {0, 0, 0});
    solid(SOL_BOX, k, {L, 0, w}, yaw, 0, p.y + 1.02f, p.y + 1.02f, SF_METAL, true);
    for (float z : {-w, w}) {
      m.st = gr;
      m.cyl({-L, 0, z}, {-L, 2.4f, z}, .055f, .045f, 8);
      m.cyl({-L, 2.36f, z}, {-L, 2.42f, z}, .11f, .11f, 10);
      m.st = S(z < 0 ? 0x5cff9a : 0xff5a4a, M_GLOW, .4f, .10f);
      m.ball({-L, 2.58f, z}, {.18f, .18f, .18f}, 12, 8);
    }
    m.st = S(0x141414, M_METAL, .5f);
    m.bbox({-L - .03f, 1.75f, -w}, {-L + .03f, 2.1f, w});
    decal(m, {-L - .035f, 1.77f, -w}, {0, 0, 2 * w}, {0, .3f, 0}, name, .10f);
    decal(m, {-L + .035f, 1.77f, w}, {0, 0, -2 * w}, {0, .3f, 0}, name, .10f);
  }
  // DJ table, two decks and a mixer, speaker stacks at each end. Local +z faces the crowd.
  void djSet(float x, float z, float yaw) {
    float by = ground(x, z, 1).y;
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    m.st = S(0x2a2c30, M_METAL, .5f, 0, .3f);
    for (float a : {-1.05f, 1.05f})
      for (float b : {-.3f, .3f}) m.cyl({a, 0, b}, {a, .9f, b}, .022f, .022f, 6, false);
    m.st = S(0x8a6a48, M_PLY, .6f);
    m.box({0, .92f, 0}, {1.15f, .022f, .38f});
    m.st = S(0x14141c, M_CLOTH, .9f);
    patch(m, 30, 2, [](float u, float v) { return vec3{lerp(-1.17f, 1.17f, u), lerp(.02f, .945f, v), .39f + .018f * sinf(u * 60) * (1 - v)}; });
    decal(m, {-1.05f, .30f, .422f}, {2.1f, 0, 0}, {0, .58f, 0}, tDJ, .05f);
    for (float s : {-.62f, .62f}) {
      m.st = S(0x9a9ea2, M_METAL, .35f, 0, .8f);
      m.roundBox({s, .985f, 0}, {.225f, .042f, .175f}, .012f);
      m.st = S(0x2a2a2e, M_METAL, .4f, 0, .5f);
      m.cyl({s - .04f, 1.027f, 0}, {s - .04f, 1.040f, 0}, .152f, .150f, 24);
      m.st = S(0x0c0c0e, M_PLAIN, .22f);
      m.cyl({s - .04f, 1.040f, 0}, {s - .04f, 1.044f, 0}, .148f, .148f, 24);
      m.st = S(s < 0 ? 0xd8301f : 0xf5c518, M_PLAIN, .6f);
      m.cyl({s - .04f, 1.044f, 0}, {s - .04f, 1.046f, 0}, .05f, .05f, 14);
      m.st = S(0xd8dcde, M_METAL, .2f, 0, .9f);
      m.cyl({s + .17f, 1.03f, -.10f}, {s + .17f, 1.09f, -.10f}, .028f, .022f, 8);
      m.cyl({s + .17f, 1.08f, -.10f}, {s + .06f, 1.062f, .06f}, .006f, .005f, 5);
    }
    m.st = S(0x1a1b1f, M_METAL, .4f, 0, .3f);
    m.roundBox({0, .985f, 0}, {.15f, .045f, .175f}, .01f);
    m.st = S(0xe8e8e4, M_PLAIN, .4f);
    for (int i = 0; i < 3; i++) m.box({-.08f + i * .08f, 1.036f, .09f - i * .02f}, {.014f, .010f, .007f});
    for (int i = 0; i < 8; i++) {
      m.st = S(i & 1 ? 0xc8ccd0 : 0xd8301f, M_PLAIN, .4f);
      m.cyl({-.10f + (i % 4) * .066f, 1.03f, -.05f - (i / 4) * .06f}, {-.10f + (i % 4) * .066f, 1.05f, -.05f - (i / 4) * .06f}, .013f, .011f, 7);
    }
    m.st = S(0x60ff90, M_GLOW, .4f, .1f);
    for (int i = 0; i < 5; i++) m.box({.115f, 1.034f, -.02f + i * .02f}, {.008f, .002f, .006f});
    for (float s : {-1.f, 1.f}) {
      float sx = s * 1.68f;
      for (int k = 0; k < 2; k++) {
        float y = .43f + k * .84f;
        m.st = S(0x191a1d, M_PLAIN, .7f);
        m.roundBox({sx, y, 0}, {.33f, .41f, .27f}, .025f);
        auto cone = [&](float cy, float r) {
          m.st = S(0x2c2e33, M_PLAIN, .5f);
          lathe(m, {sx, cy, .268f}, {0, 0, 1},
                {{r * 1.12f, 0}, {r * 1.12f, .012f}, {r, .014f}, {r, .014f}, {r * .9f, .02f}, {r * .35f, -.05f}, {r * .32f, -.03f}, {0, -.012f}}, 20);
        };
        if (k == 0)
          cone(y, .24f);
        else {
          cone(y - .10f, .19f);
          m.st = S(0x0c0c0e, M_PLAIN, .6f);
          m.box({sx, y + .23f, .27f}, {.24f, .085f, .006f});
          m.st = S(0x9a9ea2, M_METAL, .3f, 0, .8f);
          m.box({sx, y + .23f, .277f}, {.03f, .05f, .004f});
        }
        m.st = S(0x8a8e92, M_METAL, .4f, 0, .8f);
        for (float a : {-.31f, .31f})
          for (float b : {-.39f, .39f}) m.box({sx + a, y + b, .262f}, {.03f, .03f, .012f});
      }
      solid(SOL_BOX, xform(m.X, {sx, 0, 0}), {.33f, 0, .27f}, yaw, 0, by + 1.68f, by + 1.68f, SF_WOOD, true);
    }
    crate(m, {-.55f, 0, -.72f}, .1f, 0xc21d1d, 1);
    crate(m, {.35f, 0, -.78f}, -.2f, 0x1f5fae, 1);
    crate(m, {.35f, .285f, -.78f}, -.1f, 0xf2c21a, 1);
    solid(SOL_BOX, {x, 0, z}, {1.17f, 0, .40f}, yaw, 0, by + .95f, by + .95f, SF_WOOD, true);
    wire({xform(m.X, {1.35f, .1f, -.2f}), xform(m.X, {1.1f, .02f, -.5f}), xform(m.X, {2.6f, .02f, -1.0f}), xform(m.X, {5.2f, .02f, -.6f})}, .012f);
    boombox(xform(m.X, {1.68f, 1.68f, 0}), yaw);
  }
  void popTent(float x, float z, float yaw) {  // party canopy
    float by = ground(x, z, .3f).y;
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    const float a = 2.2f, b0 = -1.55f, b1 = 1.05f, h = 2.45f;
    m.st = S(0xd4d8da, M_METAL, .4f, 0, .7f);
    for (float s : {-a, a})
      for (float q : {b0, b1}) {
        m.cyl({s, 0, q}, {s, h, q}, .022f, .022f, 6, false);
        m.box({s, .01f, q}, {.06f, .01f, .06f});
        solid(SOL_CYL, xform(m.X, {s, 0, q}), {.04f, 0, .04f}, 0, 0, by + h, by + h, SF_METAL, true);
      }
    vec3 ap{0, h + .72f, (b0 + b1) * .5f}, c[] = {{-a, h, b0}, {a, h, b0}, {a, h, b1}, {-a, h, b1}};
    for (int i = 0; i < 4; i++) {
      m.st = S(i & 1 ? 0xf2efe4 : 0x1f8fb0, M_CLOTH, .9f);
      vec3 p = c[i], q = c[(i + 1) % 4], n = cross(q - p, ap - p);
      if (n.y < 0) n = -n;
      uint32_t k = m.vert(p, n, {0, 0});
      m.vert(q, n, {1, 0});
      m.vert(ap, n, {0, 1});
      m.tri(k, k + 1, k + 2);
      int nf = i & 1 ? 6 : 10;
      for (int j = 0; j < nf; j++) {
        vec3 u = lerp(p, q, (float)j / nf), v = lerp(p, q, (j + 1.f) / nf);
        m.st = S(j & 1 ? 0xf2efe4 : 0xe5186f, M_CLOTH, .9f);
        m.quad(u - vec3{0, .24f, 0}, v - vec3{0, .24f, 0}, v, u);
      }
    }
  }
  void roadSign(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, 0, z}, yaw);
    m.st = S(0x9aa0a2, M_METAL, .5f, 0, .7f);
    for (float s : {-.4f, .4f}) {
      m.cyl({-.45f, .02f, s}, {.45f, .02f, -s}, .018f, .018f, 6);
    }
    m.cyl({0, .02f, 0}, {0, .75f, 0}, .025f, .025f, 6);
    for (float s : {-1.f, 1.f}) decal(m, {.03f * s, .55f, .52f * s}, {0, 0, -1.04f * s}, {0, 1.04f, 0}, tWork);
    m.st = S(0xf06a14, M_CLOTH);
    for (float q : {-.3f, .3f}) m.box({0, 1.72f, q}, {.004f, .13f, .16f});
    m.st = S(0x9aa0a2, M_METAL, .5f, 0, .7f);
    for (float q : {-.18f, .18f}) m.cyl({0, 1.45f, q * .5f}, {0, 1.86f, q}, .012f, .012f, 5);
    solid(SOL_BOX, {x, 0, z}, {.10f, 0, .45f}, yaw, 0, 1.6f, 1.6f, SF_METAL, true);
  }
  void sidewalkSale(float x, float z, float yaw) {  // folding table of bootleg CDs and sunglasses. Front = local +z
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    m.st = S(0x3a3c40, M_METAL, .5f, 0, .4f);
    for (float a : {-.8f, .8f}) {
      m.cyl({a, 0, -.28f}, {a, .76f, .28f}, .014f, .014f, 5, false);
      m.cyl({a, 0, .28f}, {a, .76f, -.28f}, .014f, .014f, 5, false);
    }
    m.st = S(0x7a2a5a, M_CLOTH, .9f);
    m.box({0, .775f, 0}, {.95f, .012f, .36f});
    patch(m, 16, 1, [](float u, float v) { return vec3{lerp(-.95f, .95f, u), lerp(.44f, .775f, v), .362f + .015f * sinf(u * 40) * (1 - v)}; });
    decal(m, {-.42f, .46f, .385f}, {.84f, 0, 0}, {0, .29f, 0}, tCD);
    Rng r(5);
    static const unsigned c[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0xf4f0e4, 0x1a7a3c, 0x222228, 0xe5186f};
    for (int i = 0; i < 10; i++)
      for (int j = 0; j < 4; j++) {
        m.st = S(c[r.i(7)], M_PLAIN, .25f);
        mat4 X = m.X;
        m.X = X * mTrans({-.84f + i * .135f, .80f, -.24f + j * .15f}) * mQuat(qaxis({1, 0, 0}, .35f));
        m.box({0, 0, 0}, {.058f, .005f, .062f});
        m.X = X;
      }
    for (int i = 0; i < 5; i++)
      for (int j = 0; j < 3; j++) {
        vec3 p{.56f + j * .13f, .80f, -.24f + i * .11f};
        m.st = S(0x0c0c10, M_CARPAINT, .3f);
        for (float s : {-.026f, .026f}) m.cyl(p + vec3{s, 0, 0}, p + vec3{s, .006f, .008f}, .023f, .023f, 8);
      }
    solid(SOL_BOX, {x, 0, z}, {.96f, 0, .37f}, yaw, 0, CURB + .79f, CURB + .79f, SF_WOOD, true);
  }
  void couch(float x, float z, float yaw) {  // free to a good home; seat front edge grinds
    float by = ground(x, z, 1).y;
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    Finish f = S(0x8a5a3a, M_CLOTH, .95f), d = S(0x6a4028, M_CLOTH, .95f);
    m.st = d;
    m.roundBox({0, .22f, 0}, {.98f, .16f, .40f}, .04f);
    m.st = f;
    for (float s : {-.46f, .46f}) {
      m.roundBox({s, .44f, -.05f}, {.45f, .09f, .36f}, .05f);
      m.roundBox({s, .68f, .30f}, {.45f, .24f, .10f}, .06f);
    }
    for (float s : {-1.f, 1.f}) m.roundBox({s * 1.02f, .38f, 0}, {.12f, .28f, .42f}, .06f);
    m.st = d;
    m.roundBox({0, .52f, .42f}, {1.02f, .36f, .05f}, .03f);
    m.st = S(0x2a1c12, M_WOOD);
    for (float a : {-.9f, .9f})
      for (float b : {-.33f, .33f}) m.box({a, .03f, b}, {.03f, .04f, .03f});
    decal(m, {.30f, .56f, .175f}, {-.52f, 0, 0}, {0, .40f, .02f}, tHydro);
    vec3 fw = yawDir(yaw), rt{-fw.z, 0, fw.x}, c{x, 0, z};
    solid(SOL_BOX, c - rt * .06f, {.92f, 0, .36f}, yaw, 0, by + .52f, by + .52f, SF_WOOD, true);
    solid(SOL_BOX, c + rt * .38f, {1.1f, 0, .11f}, yaw, 0, by + .89f, by + .89f, SF_WOOD, true);
    for (float s : {-1.02f, 1.02f}) solid(SOL_BOX, c + fw * s, {.12f, 0, .42f}, yaw, 0, by + .66f, by + .66f, SF_WOOD, true);
  }
  void aFrame(float x, float z, float yaw, vec4 uv) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    for (float s : {-1.f, 1.f}) {
      m.st = S(0x5a3c22, M_WOOD, .7f);
      vec3 a{s * .26f, .02f, -.32f * s}, r{0, 0, .64f * s}, u{-s * .22f, .92f, 0};
      m.quad(a, a + r, a + r + u, a + u);
      decal(m, a + r + vec3{s * .006f, .05f, -.03f * s}, {0, 0, -.58f * s}, u * .9f, uv);
    }
    solid(SOL_BOX, {x, 0, z}, {.26f, 0, .32f}, yaw, 0, CURB + .94f, CURB + .94f, SF_WOOD, true);
  }
  void fruitStand(float x, float z, float w) {  // tiered produce boxes against the deli front (north side, faces +z)
    MB m = mb();
    m.X = mAt({x, CURB, z});
    m.st = S(0x1a7a3c, M_WOOD, .7f);
    for (int j = 0; j < 3; j++) m.box({0, .22f + j * .17f, -.30f - j * .24f}, {w * .5f, .22f + j * .17f, .13f});
    Rng r(6);
    static const unsigned fc[] = {0xe8861c, 0xc21d1d, 0x7ab040, 0xf2c230, 0x6a2a4a, 0xf0a08a, 0x3f7a2a};
    int n = (int)(w / .44f);
    for (int j = 0; j < 3; j++)
      for (int i = 0; i < n; i++) {
        float cx = -w * .5f + (i + .5f) * w / n, y = .44f + j * .34f, zz = -.30f - j * .24f;
        m.st = S(0xb8905c, M_WOOD, .8f);
        for (float s : {-1.f, 1.f}) {
          m.box({cx, y + .05f, zz + s * .115f}, {w / n * .47f, .05f, .008f});
          m.box({cx + s * w / n * .46f, y + .05f, zz}, {.008f, .05f, .115f});
        }
        vec3 c = rgb(fc[(i * 3 + j * 2) % 7]);
        for (int k = 0; k < 10; k++) {
          m.st = S(c * r.r(.82f, 1.12f), M_PLAIN, .45f);
          m.ball({cx + ((k % 5) - 2) * .078f, y + .07f + r.r(0, .035f), zz + (k / 5 ? .05f : -.05f)}, {.046f, .044f, .046f}, 7, 4);
        }
      }
    decal(m, {-w * .3f, .12f, -.165f}, {w * .6f, 0, 0}, {0, .24f, 0}, tFresh);
    solidBox({x - w * .5f, 0, z - .9f}, {x + w * .5f, CURB + .55f, z - .16f}, SF_WOOD, true);
  }
  void gumball(float x, float z, unsigned c) {
    MB m = mb();
    m.X = mAt({x, CURB, z});
    m.st = S(0x2a2c30, M_METAL, .5f, 0, .4f);
    m.cyl({0, 0, 0}, {0, .04f, 0}, .15f, .13f, 12);
    m.cyl({0, .04f, 0}, {0, .72f, 0}, .025f, .025f, 7, false);
    m.st = S(c, M_CARPAINT, .3f);
    m.roundBox({0, .82f, 0}, {.10f, .11f, .10f}, .02f);
    m.cyl({0, 1.20f, 0}, {0, 1.26f, 0}, .10f, .06f, 14);
    Rng r((int)(x * 9));
    static const unsigned g[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0xf4f0e4, 0x3fae5a, 0xe5186f};
    for (int i = 0; i < 34; i++) {
      m.st = S(g[r.i(6)], M_CARPAINT, .3f);
      vec3 d = r.dir();
      m.ball(vec3{0, 1.05f, 0} + vec3{d.x * .115f, d.y * .11f, d.z * .115f}, {.03f, .03f, .03f}, 6, 4);
    }
    MB gl(&glass);
    gl.X = m.X;
    gl.st = S(0xb0c4c4, M_PANE, .05f);
    gl.ball({0, 1.06f, 0}, {.155f, .15f, .155f}, 14, 9);
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
    m.cyl({0, .82f, .10f}, {0, .82f, .125f}, .035f, .035f, 10);
    solid(SOL_CYL, {x, 0, z}, {.13f, 0, .13f}, 0, 0, CURB + 1.26f, CURB + 1.26f, SF_METAL, true);
  }
  void polePennant(float x, float z, float y, float side, int k) {  // festival banner on a lamp post, facing up and down the street
    MB m = mb();
    m.st = S(0x24302c, M_METAL, .5f, 0, .2f);
    for (float q : {y, y + 1.62f}) m.cyl({x, q, z}, {x, q, z + side * .78f}, .018f, .018f, 6);
    for (float s : {-1.f, 1.f}) {
      float a = side > 0 ? .12f : -.72f;
      decal(m, {x + s * .012f, y + .02f, z + (s > 0 ? a + .60f : a)}, {0, 0, s > 0 ? -.60f : .60f}, {0, 1.58f, 0}, tPole[k & 1], 0, {.78f, .78f, .78f});
    }
  }
  // Clothes line: shirts, trousers and a sheet pegged along a sagging cord.
  void laundry(vec3 a, vec3 b, int seed) {
    Rng r(seed);
    auto p = sag(a, b, .35f, 24);
    wire(p, .008f, 0xd8d4c8);
    MB m = mb();
    vec3 d = norm(flat(b - a)), n = norm(cross(d, vec3{0, 1, 0}));
    static const unsigned c[] = {0xe8e4d8, 0x3a5a9a, 0xb83a3a, 0xe0b84a, 0x5a8a6a, 0xe5a0b0, 0x2c2e36, 0x6ab0d0};
    float s = 1, L = len(b - a);
    while (s < L - 1.4f) {
      int k = r.i(3);
      float w = k == 0 ? 1.1f : .62f, h = k == 0 ? 1.0f : k == 1 ? .72f : .95f;
      float t0 = s / L, t1 = (s + w) / L;
      auto top = [&](float u) {
        float t = lerp(t0, t1, u);
        return lerp(a, b, t) - vec3{0, .35f * 4 * t * (1 - t), 0};
      };
      m.st = S(c[r.i(8)], M_CLOTH, .9f);
      float ph = r.r(0, 6), sw = r.r(.04f, .16f);
      auto piece = [&](float u0, float u1, float v0, float v1) {
        patch(m, 4, 3, [&](float u, float v) {
          float U = lerp(u0, u1, u), V = lerp(v0, v1, v);
          return top(U) - vec3{0, V * h, 0} + n * (V * (sw + .05f * sinf(U * 7 + ph)));
        });
      };
      if (k == 0)
        piece(0, 1, 0, 1);
      else if (k == 1) {
        piece(.2f, .8f, 0, 1);
        piece(0, .2f, .02f, .42f);
        piece(.8f, 1, .02f, .42f);
      } else {
        piece(.15f, .85f, 0, .32f);
        piece(.15f, .47f, .32f, 1);
        piece(.53f, .85f, .32f, 1);
      }
      s += w + r.r(.15f, .5f);
    }
  }
  // Flat artwork on the pavement.
  void groundArt(vec3 c, vec3 r, vec3 u, vec4 uv, float y = .006f) {
    sign({c.x - (r.x + u.x) * .5f, c.y + y, c.z - (r.z + u.z) * .5f}, r, u, uv, 0, {.92f, .92f, .92f});
  }
