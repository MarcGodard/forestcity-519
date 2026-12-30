  // ---- what the plough leaves behind the kerbs in winter. Built only once snow lies ----
  // The banks themselves are also what a wheel feels, see Snow::bank().
  struct Bank {  // half a metre of it
    vec2 a, b, n;     // along the kerb, and away from the road
    vec2 na, nb;      // n at either end
    float ha, hb, wa, wb;  // height and width there
    int row;          // pieces with the same number hang together
  };
  static float lumps(float x, float y, uint32_t seed) {  // smooth, 0 .. 1, a metre from one to the next
    const auto h = [&](int a, int b) {
      uint32_t k = (uint32_t)a * 73856093u ^ (uint32_t)b * 19349663u ^ seed * 83492791u;
      k = (k ^ k >> 15) * 2246822519u, k = (k ^ k >> 13) * 3266489917u;
      return ((k ^ k >> 16) & 0xffff) / 65535.f;
    };
    const int a = (int)floorf(x), b = (int)floorf(y);
    float u = x - a, v = y - b;
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
    return lerp(lerp(h(a, b), h(a + 1, b), u), lerp(h(a, b + 1), h(a + 1, b + 1), u), v);
  }
  static std::vector<std::pair<vec2, vec2>> crossings(const TownTile &t) {  // where people cross: the middle of the road, and along it
    std::vector<std::pair<vec2, vec2>> gap;
    for (auto &q : gTown.rampsAt(t.x0 + 1, t.z0 + 1)) {
      const vec2 u = norm(q.b - q.a);
      for (vec2 p : {q.a, q.b}) gap.push_back({p, {-u.y, u.x}});
    }
    for (int id : gTown.roadsIn[(size_t)gTown.iz(t.z0 + 1) * gTown.nx + gTown.ix(t.x0 + 1)]) {
      const TownRoad &r = gTown.road[id];
      if (r.tunnel()) continue;
      for (int k = 0; k < 2; k++) {
        const Junction &J = gMap.node[k ? r.n1 : r.n0];
        if (J.in.size() < 3 && !J.signal) continue;
        float s = J.rx < 1 ? 0 : J.rx + 2.6f;
        for (size_t i = 1; i < r.p.size(); i++) {
          const vec3 A = r.p[k ? r.p.size() - i : i - 1], D = flat(r.p[k ? r.p.size() - i - 1 : i] - A);
          const float l = len(D);
          if (s <= l && l > .01f) {
            const vec2 p{A.x + D.x * s / l, A.z + D.z * s / l}, u = vec2{D.x, D.z} * (1 / l);
            if (!mappedCrossing(p, {-u.y, u.x})) gap.push_back({p, u});
            break;
          }
          s -= l;
        }
      }
    }
    return gap;
  }
  // The kerbs of a tile come as loose short pieces. They are strung together first: on a bend each piece for itself would lay its snow across that of the next.
  static std::vector<Bank> banksOf(const TownTile &t) {
    struct Piece {
      vec2 a, b, n;
      float top;
      bool used = false;
    };
    std::vector<Piece> e;
    const auto gap = crossings(t);
    std::vector<int> main;
    for (int id : gTown.roadsIn[(size_t)gTown.iz(t.z0 + 1) * gTown.nx + gTown.ix(t.x0 + 1)])
      if (const TownRoad &r = gTown.road[id]; r.rank <= 3 && !r.tunnel()) main.push_back(id);
    for (vec4 q : t.edge[0]) {
      const vec2 a{q.x, q.y}, b{q.z, q.w}, d = norm(b - a), mid = (a + b) * .5f;
      if (len(b - a) < .02f) continue;
      vec2 n{-d.y, d.x};
      const auto land = [&](float o) {
        const TownClass k = (TownClass)t.hit(mid.x + n.x * o, mid.y + n.y * o);
        return k == TC_WALK || k == TC_GRASS || k == TC_YARD || k == TC_PAVED || k == TC_WOOD;
      };
      const bool flip = !land(.15f);
      if (flip) n = n * -1.f;
      if (!land(.15f) || !land(.8f) || t.hit(mid.x - n.x * .15f, mid.y - n.y * .15f) == TC_APRON) continue;
      bool big = false;
      for (int id : main)
        if (offRoad(gTown.road[id], mid) < gTown.road[id].hw + 3) {
          big = true;
          break;
        }
      e.push_back(flip ? Piece{b, a, n, big ? .50f : .30f} : Piece{a, b, n, big ? .50f : .30f});  // all with the land on the same hand, so ends meet beginnings
    }
    std::unordered_map<uint64_t, std::vector<int>> from, to;
    const auto key = [&](vec2 q) { return (uint64_t)(uint32_t)(int)lroundf((q.x - t.x0) * 20 + 100) << 32 | (uint32_t)(int)lroundf((q.y - t.z0) * 20 + 100); };
    for (int i = 0; i < (int)e.size(); i++) from[key(e[i].a)].push_back(i), to[key(e[i].b)].push_back(i);
    std::vector<Bank> o;
    int row = 0;
    const auto string = [&](int i) {
      std::vector<vec2> p{e[i].a};
      std::vector<float> at{0}, top{e[i].top};
      while (i >= 0) {
        e[i].used = true;
        p.push_back(e[i].b), at.push_back(at.back() + len(e[i].b - e[i].a)), top.push_back(e[i].top);
        int next = -1;
        if (auto f = from.find(key(e[i].b)); f != from.end())
          for (int k : f->second)
            if (!e[k].used && dot(e[k].n, e[i].n) > .2f) next = k;
        i = next;
      }
      const float L = at.back();
      if (L < 1.6f) return;
      const auto rim = [&](vec2 q) { return std::min(std::min(q.x - t.x0, t.x0 + Town::T - q.x), std::min(q.y - t.z0, t.z0 + Town::T - q.y)) < .3f; };  // it goes on in the next tile
      const bool open0 = rim(p[0]), open1 = rim(p.back());
      size_t c = 0;
      const auto on = [&](float s, float *high = nullptr) {
        s = clampf(s, 0, L);
        while (c + 2 < p.size() && at[c + 1] < s) c++;
        while (c && at[c] > s) c--;
        const float k = (s - at[c]) / std::max(.001f, at[c + 1] - at[c]);
        if (high) *high = lerp(top[c], top[c + 1], k);
        return p[c] + (p[c + 1] - p[c]) * k;
      };
      const int n = std::max(2, (int)ceilf(L / .5f));
      vec2 q0, n0;
      float h0 = 0, w0 = 0;
      for (int k = 0; k <= n; k++) {
        const float s = L * k / n;
        float high;
        const vec2 q = on(s, &high), d1 = norm(on(s + .15f) - on(s - .9f)), d2 = norm(on(s + .9f) - on(s - .15f)), d = norm(d1 + d2 + vec2{1e-6f, 0});
        const vec2 m{-d.y, d.x};
        const float in = (d1.x * d2.y - d1.y * d2.x) / .75f;  // how fast it bends towards the land: there is less room there
        float h = high * (.50f + .75f * lumps(q.x * .17f, q.y * .17f, 1)) * smooth(.06f, .20f, lumps(q.x * .11f, q.y * .11f, 2));  // broken here and there, where people have cut through
        h *= .84f + .32f * lumps(q.x * 1.1f, q.y * 1.1f, 3);
        if (!open0) h *= smooth(0, 1.5f, s + .1f);
        if (!open1) h *= smooth(0, 1.5f, L - s + .1f);
        for (auto &g : gap) {
          const vec2 v = q - g.first;
          if (dot(v, v) < 400) h *= smooth(1.5f, 2.8f, fabsf(dot(v, g.second)));
        }
        float w = .30f + h * 2.1f;
        if (in > 0) w = std::min(w, .7f / in);
        if (k && (h > .03f || h0 > .03f)) o.push_back({q0, q, norm(n0 + m), n0, m, h0, h, w0, w, row});
        else if (k) row++;
        q0 = q, n0 = m, h0 = h, w0 = w;
      }
      row++;
    };
    for (int i = 0; i < (int)e.size(); i++)
      if (!e[i].used && !to.count(key(e[i].a))) string(i);
    for (int i = 0; i < (int)e.size(); i++)
      if (!e[i].used) string(i);  // islands, all round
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
    const float SOOT = .5f;  // the shader knows ploughed snow by it
    const auto snow = [&](vec3 p, vec3 n, float dirt) {
      m.st = S(lerp(vec3{.77f, .785f, .81f}, vec3{.42f, .435f, .46f}, dirt), M_PLAIN, .95f, 0, SOOT);
      return m.vert(p, n, {p.x, p.z});
    };
    // Steep and dirty where the blade went along, a round lumpy back, and a gentle slope towards the houses
    static const float X[7] = {0, .07f, .20f, .38f, .56f, .78f, 1}, H[7] = {-.05f, .50f, .88f, 1, .86f, .42f, -.05f}, D[7] = {1, .75f, .42f, .20f, .10f, .05f, .12f};
    const std::vector<Bank> all = banksOf(t);
    std::vector<vec3> P;
    for (size_t i = 0, k; i < all.size(); i = k) {
      for (k = i; k < all.size() && all[k].row == all[i].row;) k++;
      P.clear();
      const int n = (int)(k - i) + 1;
      for (int s = 0; s < n; s++) {
        const Bank &b = all[s ? i + s - 1 : i];
        const vec2 q = s ? b.b : b.a, d = s ? b.nb : b.na;
        const float h = s ? b.hb : b.ha, w = s ? b.wb : b.wa, y0 = CURB + gTown.lift(q.x, q.y);
        for (int j = 0; j < 7; j++) {
          vec2 v = q + d * (.02f + w * X[j]);
          const float a = lumps(v.x * 2.1f, v.y * 2.1f, 5) - .5f, c = lumps(v.x * 2.7f + 9, v.y * 2.7f, 6) - .5f, in = j && j < 6 ? sat(h * 4) : 0;
          v = v + d * (in * .16f * c);
          P.push_back({v.x, y0 + h * H[j] + in * (.10f + .30f * h) * a, v.y});
        }
      }
      uint32_t v0 = 0;
      for (int s = 0; s < n; s++)
        for (int j = 0; j < 7; j++) {
          const auto at = [&](int a, int b) { return P[(size_t)std::max(0, std::min(n - 1, a)) * 7 + std::max(0, std::min(6, b))]; };
          const vec3 u = at(s + 1, j) - at(s - 1, j), v = at(s, j + 1) - at(s, j - 1);
          vec3 q = norm(cross(v, u) + vec3{0, 1e-5f, 0});
          if (q.y < 0) q = q * -1.f;
          const vec3 &p = at(s, j);
          const uint32_t x = snow(p, q, sat(D[j] + .5f * (lumps(p.x * .7f, p.z * .7f, 7) - .5f)));
          if (!s && !j) v0 = x;
        }
      for (int s = 0; s + 1 < n; s++)
        for (uint32_t j = 0; j < 6; j++) {
          const uint32_t q = v0 + s * 7 + j;
          for (uint32_t c : {q, q + 1, q + 8, q, q + 8, q + 7}) mesh.i.push_back(c);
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
        const int N = 22, M = 8;
        const auto at = [&](int j, int i) {
          const float a = i * TAU / N, u = (float)j / M, f = 2.9f * u * (1 + .13f * sinf(i * TAU / N * 3 + own) + .07f * sinf(i * TAU / N * 5 + own * 2));
          const vec2 q = c + vec2{cosf(a), sinf(a)} * f;
          const float y = j == M ? -.06f : 1.7f * powf(std::max(0.f, 1 - u * u), .85f) * (.80f + .4f * lumps(q.x * .8f, q.y * .8f, own)) + .30f * (lumps(q.x * 1.9f, q.y * 1.9f, own + 1) - .5f);
          return vec3{q.x, CURB + gTown.lift(q.x, q.y) + y, q.y};
        };
        for (int j = 0; j <= M; j++)
          for (int i = 0; i < N; i++) {
            const vec3 p = at(j, i), n = norm(cross(at(j, i + 1) - at(j, i - 1), at(std::min(M, j + 1), i) - at(std::max(0, j - 1), i)) + vec3{0, 1e-4f, 0});
            snow(p, j ? n * (n.y < 0 ? -1.f : 1.f) : vec3{0, 1, 0}, sat(.12f + .5f * powf((float)j / M, 3) + .5f * (lumps(p.x * .6f, p.z * .6f, 7) - .5f)));
          }
        for (int j = 0; j < M; j++)
          for (int i = 0; i < N; i++) {
            const uint32_t a = v0 + j * N + i, b = v0 + j * N + (i + 1) % N;
            for (uint32_t q : {a, a + N, b + N, a, b + N, b}) mesh.i.push_back(q);
          }
        break;
      }
    }
  }
  // ---- shops of a city pack: each has its name over its own door, in the order they stand in along the wall ----
  // Two thousand names would fill the atlas many times over: all are set from four alphabets.
  const Town::Shop *shopNow = nullptr;  // the one shopLite() is building; else a made-up one from fascias()
  struct Type {
    vec4 uv[96];
    float w[96];  // in heights of a line
    float more;   // room in a line for what hangs under it, in heights
    float pad;    // that a picture is wider than its letter, on each side, in heights
    float lo[96], hi[96];  // where its paint begins and ends, from the middle of the line, in heights
  };
  static const int TYPES = 15;
  inline static Type tType[TYPES];
  static void paintTypes() {
    for (auto &[name, front] : gTown.fronts)
      if (front.is("mark", "lazer")) front.sign = gAtlas.add(960, 640, paintLazerQuest);
    static const char *const font[] = {F_HELV, F_ROCK, F_FUTURA, F_COPPER, F_SCRIPT, F_BRUSH, F_COMIC, F_ROUND, F_GEO, F_THIN, F_BOOK, F_STENCIL, F_UNCIAL, F_FAT, F_MARK};
    for (int k = 0; k < TYPES; k++) {
      Type &t = tType[k];
      for (auto &w : t.w) w = .3f;
      const bool small = k > 3;
      const float px = small ? 72 : k ? 44 : 56, rim = small ? 9 : 0;
      if (small) t.more = 1.3f * 72 / 44 - 1, t.pad = rim / px, t.w[0] = .17f;  // small letters look smaller than capitals
      t.w['~' - 32] = small ? .62f : k ? 1 : letterW('S');  // the dollar sign takes the place of an S
      for (const char *c = small ? "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.'-&!+/" : "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.'-&"; *c; c++) {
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
        const vec4 &q = t.uv[*c - 32];
        const uint8_t *px = gAtlas.page[(size_t)q.x];
        const int N = Atlas::N, x0 = (int)(fract1(q.x) * N), x1 = (int)(fract1(q.z) * N), y0 = (int)(q.w * N), y1 = (int)(q.y * N);  // y0: the upper row
        int top = y1, foot = y0;
        for (int y = y0; y <= y1; y++)
          for (int x = x0; x <= x1; x++)
            if (px[((size_t)y * N + x) * 4 + 3] > 96) top = std::min(top, y), foot = std::max(foot, y);
        t.hi[*c - 32] = .5f - (float)(top - y0) / (y1 - y0 + 1), t.lo[*c - 32] = .5f - (float)(foot + 1 - y0) / (y1 - y0 + 1);
      }
    }
  }
  static float typeW(const Type &t, const std::string &s, float h) {
    float w = 0;
    for (char c : s) w += (c >= 32 && c < 127 ? t.w[c - 32] : .3f) * h;
    return w;
  }
  static vec2 inkOf(const Type &t, const std::string &s) {  // foot and top of its paint from the middle of the line, in heights
    vec2 o{0, 0};
    for (char c : s)
      if (c > 32 && c < 127 && t.uv[c - 32].z > 0) o = {std::min(o.x, t.lo[c - 32]), std::max(o.y, t.hi[c - 32])};
    return o;
  }
  struct Line {  // of a name on a building: lower left corner of its paint, along it, up it
    std::string of;
    int no;
    vec3 a, r, u;
  };
  inline static thread_local std::vector<Line> *written = nullptr;  // for the script word "letters", see linux/letters.inc
  inline static thread_local std::string signOf;
  inline static thread_local int signNo = 0;
  static void typeSet(MB &m, const Type &t, const std::string &s, float x, float y, float z, float h, unsigned ink, float emis) {  // its middle at (x, y)
    if (written) {
      const vec2 q = inkOf(t, s) * h;
      const float w = typeW(t, s, h);
      written->push_back({signOf, signNo, xform(m.X, {x - w * .5f, y + q.x, z}), xdir(m.X, {w, 0, 0}), xdir(m.X, {0, q.y - q.x, 0})});
    }
    float at = x - typeW(t, s, h) * .5f;
    int no = 0;
    for (char c : s) {
      if (c < 32 || c > 126) continue;
      const float q = t.w[c - 32] * h;
      if (t.uv[c - 32].z > 0) decal(m, {at - t.pad * h, y - h * .5f, z + (t.pad > 0 ? .002f * (no++ % 3) : 0)}, {q + 2 * t.pad * h, 0, 0}, {0, h, 0}, t.uv[c - 32], emis, rgb(ink));
      at += q;
    }
  }
  // A name as large as fits w x h, on two lines where that makes it larger.
  static void shopName(MB &m, const char *name, int type, float x, float y, float z, float w, float h, unsigned ink, float emis = .06f, bool wrap = true, float wrapHeight = 1e9f) {
    if (written) signOf = name, signNo++;
    type = clampi(type, 0, TYPES - 1);
    const Type &t = tType[type];
    std::string s = name;
    if (type < 4)
      for (char &c : s) c = (char)toupper((unsigned char)c);  // these have capitals only
    const float size = h * (1 + t.more), one = std::min(size, w / std::max(.1f, typeW(t, s, 1)));
    float two = one * 1.2f, upper = 0, lower = 0;  // wrap only for a gain of at least a fifth
    size_t cut = std::string::npos;
    for (size_t i = s.find(' '); wrap && i != std::string::npos; i = s.find(' ', i + 1)) {
      const std::string a = s.substr(0, i), b = s.substr(i + 1);
      const float wide = std::max(typeW(t, a, 1), typeW(t, b, 1));
      const float q = std::min(size * .55f, w / std::max(.1f, wide));
      if (q <= two) continue;
      // The extra room in a glyph is transparent. Fit the paint of both lines
      // and a gap between them in the original height, centred about y.
      const vec2 u = inkOf(t, a), l = inkOf(t, b);
      const float top = u.y - u.x, bottom = l.y - l.x, gap = .18f * std::max(top, bottom);
      const float height = top + gap + bottom;
      if (height <= 0) continue;
      if (const float fit = std::min(q, std::min(h, wrapHeight) / height); fit > two) {
        two = fit, cut = i;
        upper = height * .5f - u.y;
        lower = -height * .5f - l.x;
      }
    }
    if (cut != std::string::npos) {
      typeSet(m, t, s.substr(0, cut), x, y + two * upper, z, two, ink, emis);
      typeSet(m, t, s.substr(cut + 1), x, y + two * lower, z + .004f, two, ink, emis);  // letters are pictures with an empty rim: where two overlap in one plane the empty one is painted over the other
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
    Fascia f = shopLook(gTown.text(s.name), s.trade == 'u' ? 'g' : s.trade == 'U' ? 'G' : s.trade);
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
  void bigShop(MB &m, const Town::Shop &s, const Lot &l, float w, float H, const TownHouse &h, vec2 start, vec2 end) {
    Fascia f = shopLook(s);
    if (worn.set) {  // a plain wall round the doors, the colour is in the letters
      const Fascia g = wornLook(f, s.trade < 'a');
      f.bg = worn.ink("face", 0xd8d0c0), f.trim = worn.ink("crown", 0xe4dfd2);
      f.fg = light(f.bg) > .5f ? light(g.bg) < .4f ? g.bg : 0x26262a : 0xf4f2ec;
    }
    const float p = std::min(w * .42f, worn.set ? worn.num("pw", 12) * .5f : 8.f), c = clampf(s.x * w, p + .3f, w - p - .3f);
    // The entrance stands in front of a solid wall. Set it at the pavement here, even uphill from the main floor.
    const vec2 along = (end - start) * (1 / w), at = start + along * c + vec2{-along.y, along.x} * .3f;
    const float y0 = h.y0 > 0 ? 0 : gTown.lift(at.x, at.y) - h.base;
    const float door = y0 + std::min(3.f, H * .5f), top = std::max(door + 1.5f, H + (worn.set ? worn.num("raise", 1.8f) : 1.1f)), z = .5f;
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
    m.st = shopGlass(&s, s.trade, s.name * 31u);
    const float a = c - p + 1.1f, b = c + p - 1.1f, own_ = windowRoom(&s, abs((int)(l.seed * 4)) & 3), u = (own_ < 0 ? 9 * 25.2f : own_) + 3;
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
    if (k->is("boards", "none")) return;
    if (!k->has("facade"))
      if (const TownLook *q = townUsual(h)) k = q;
    const float z = std::max(.1f, std::max(k->num("pd", 0), k->num("out", k->has("facade") ? .25f : 0)) + .06f), up_ = std::min(up, h.H - 1);
    townWalls(h, [&](MB &m, float w, int e, vec3, vec3 r) {
      float from = .2f, y = up_;
      if (k->has("fascia") && w > 5 && townShows(h, *k, e, r)) {
        const auto list = shopsOn(h, e);
        const float bay = w / std::max(1, (int)list.size());
        const float height = k->num("fasciaheight", 1);
        const float y = k->num("G", 4.5f) - (k->has("awning") ? 1.06f : height * .5f);
        int j = 0;
        for (int i : list) {
          const Town::Shop &s = h.shop[i];
          float centre = (j++ + .5f) * bay;
          if (k->has("hangar") && e == 0) {
            if (k->is("seatname", gTown.text(s.name))) continue;
            if (k->is("seatname2", gTown.text(s.name))) centre = s.x * w;
          }
          shopName(m, gTown.text(s.name), 3, centre, y, k->num("awning", .36f) + .04f, bay * .85f, height * .56f, 0xeee4cf);
        }
        return;
      }
      for (int i : shopsOn(h, e)) {
        const Town::Shop &s = h.shop[i];
        // A tenant with a hand-placed board still shares the wall with
        // neighbours who need their generated signs.
        if (k->has("boardname") && k->is("boardname", gTown.text(s.name))) continue;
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
        const float q = std::min(w - .4f, clampf(typeW(tType[f.font], gTown.text(s.name), .42f) + .5f, 1.8f, 6.5f)), want = clampf(s.x * w - q * .5f, .2f, w - q - .2f);
        if (q < 1.2f) continue;
        float x = std::max(from, want);
        if (x + q > w - .1f) {  // the row is full: the next one over it
          if (y + 1.6f > h.H) continue;
          y += .85f, x = want;
        }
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
    if (h.shop.empty() || farView || gTown.looks[h.look].is("boards", "none")) return;
    townWalls(h, [&](MB &m, float w, int e, vec3 o, vec3 r) {
      const vec3 out = cross(r, vec3{0, 1, 0});
      int k = 0;
      for (int i : shopsOn(h, e)) {
        const Town::Shop &s = h.shop[i];
        bool set = false;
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
          set = true;
          break;
        }
        if (!set && w > 1.8f) {  // no lawn: a plate on the wall
          const Fascia f = shopLook(s);
          const float x = clampf(w - 1.1f - k * 1.7f, .9f, w - .9f), y = k && w < 3.6f ? 2.2f : 1.55f;  // no room beside the first: over it
          m.st = S(f.bg, M_PLAIN, .55f);
          m.bbox({x - .8f, y, 0}, {x + .8f, y + .6f, .06f}, 0);
          shopName(m, f.name, f.font, x, y + .3f, .07f, 1.45f, .46f, f.fg);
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
        const Fascia g = shopLook(h.shop[std::min<size_t>(side, h.shop.size() - 1)]);  // who shares the pumps has the short sides
        if (!farView && (!side || h.shop.size() > 1)) shopName(m, g.name, g.font, a, y + .48f, .12f, 2 * a - 1, .62f, f.fg, .2f);
      }
  }
