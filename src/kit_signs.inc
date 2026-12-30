  // ---- road signs of a city pack, as Ontario has them. Where the city has one on its own map the pack says so (tools/city_signs.py); speed limits, no parking, schools
  // and the arrows on islands go by the roads. One kind of prop for all, PR_ROADSIGN: which face hangs on it is its tag. ----
  enum SignFace { SG_ONEWAY_R, SG_ONEWAY_L, SG_NOENTRY, SG_STOPAHEAD, SG_LIGHTAHEAD, SG_YIELDAHEAD, SG_CURVE_R, SG_CURVE_L, SG_SLOW_R, SG_SLOW_L, SG_BENDS_R, SG_BENDS_L, SG_BOARD, SG_BOARD_B, SG_BOARD_L, SG_BOARD_R,  // in the order of the pack
                  SG_NOPARK, SG_NOSTOP, SG_SCHOOL, SG_KEEP, SG_MAX, SG_N = SG_MAX + 11 };  // SG_MAX + n: n times ten km/h
  inline static vec4 tSignFace[SG_N];
  static vec2 signSize(int f) {  // metres
    if (f <= SG_ONEWAY_L) return {.90f, .30f};
    if (f == SG_NOENTRY) return {.60f, .60f};
    if (f == SG_SLOW_R || f == SG_SLOW_L) return {.86f, 1.32f};
    if (f <= SG_BENDS_L) return {.86f, .86f};
    if (f == SG_BOARD) return {.75f, .75f};
    if (f <= SG_BOARD_R) return {.75f, 1.05f};
    if (f <= SG_NOSTOP) return {.30f, .45f};
    if (f == SG_SCHOOL) return {.75f, .75f};
    return {.60f, .75f};
  }
  static bool signCut(int f) { return (f >= SG_STOPAHEAD && f <= SG_BENDS_L) || f == SG_SCHOOL; }  // not a plain rectangle
  static void paintSigns() {
    static const unsigned Y = 0xf0b414, K = 0x141416, W_ = 0xf0f0ec, RED = 0xb8161c, GREEN = 0x1c7a40;
    for (int f = 0; f < SG_N; f++) {
      if (f == SG_MAX) continue;
      const vec2 s = signSize(f);
      const float k = 200 / std::max(.45f, s.x);
      tSignFace[f] = gAtlas.add((int)(s.x * k), (int)(s.y * k), [&](Paint &p) {
        const float w = p.w, h = p.h;
        const auto head = [&](unsigned c, float x, float y, float a, float r) {
          const auto R_ = [&](float u, float v) { return vec2{x + (u * cosf(a) - v * sinf(a)) * r, y + (u * sinf(a) + v * cosf(a)) * r}; };
          p.poly(c, {R_(1, 0), R_(-.55f, .8f), R_(-.55f, -.8f)});
        };
        const auto way = [&](std::vector<vec2> q, float lw) {  // a bent arrow
          for (size_t i = 1; i < q.size(); i++) p.line(K, q[i - 1].x, q[i - 1].y, q[i].x, q[i].y, lw);
          const vec2 e = q.back(), d = e - q[q.size() - 2];
          head(K, e.x, e.y, atan2f(d.y, d.x), lw * 1.35f);
        };
        if (f <= SG_ONEWAY_L) {
          const float s = f == SG_ONEWAY_R ? 1.f : -1.f, m = w * .5f;
          p.all(K);
          p.frame(W_, 3, 2);
          p.poly(W_, {{m - s * w * .43f, h * .28f}, {m + s * w * .22f, h * .28f}, {m + s * w * .22f, h * .72f}, {m - s * w * .43f, h * .72f}});
          p.poly(W_, {{m + s * w * .20f, h * .08f}, {m + s * w * .45f, h * .5f}, {m + s * w * .20f, h * .92f}});
          p.text("ONE WAY", F_COND, h * .30f, m - s * w * .1f, h * .5f, K, w * .56f);
          return;
        }
        if (f == SG_NOENTRY) {
          p.all(W_);
          p.disc(RED, w * .5f, h * .5f, w * .47f);
          p.fill(W_, w * .16f, h * .42f, w * .68f, h * .16f);
          return;
        }
        if (f <= SG_BENDS_L) {
          const float m = w * .5f, y = h - m;
          p.poly(K, {{m, y - m + 1}, {w - 1, y}, {m, h - 1}, {1, y}});
          const float e = m * .93f;
          p.poly(Y, {{m, y - e}, {m + e, y}, {m, y + e}, {m - e, y}});
          const float s = f == SG_CURVE_L || f == SG_SLOW_L || f == SG_BENDS_L ? -1.f : 1.f;
          if (f == SG_STOPAHEAD || f == SG_YIELDAHEAD) {
            way({{m, y - m * .62f}, {m, y - m * .28f}}, m * .12f);
            if (f == SG_STOPAHEAD) {
              std::vector<vec2> o;
              for (int i = 0; i < 8; i++) o.push_back({m + cosf(TAU * (i + .5f) / 8) * m * .38f, y + m * .28f + sinf(TAU * (i + .5f) / 8) * m * .38f});
              p.poly(W_, o);
              for (auto &q : o) q = {m + (q.x - m) * .9f, y + m * .28f + (q.y - y - m * .28f) * .9f};
              p.poly(RED, o);
            } else {
              p.poly(RED, {{m - m * .38f, y + m * .5f}, {m + m * .38f, y + m * .5f}, {m, y - m * .1f}});
              p.poly(W_, {{m - m * .2f, y + m * .4f}, {m + m * .2f, y + m * .4f}, {m, y + m * .08f}});
            }
          } else if (f == SG_LIGHTAHEAD) {
            p.fill(K, m - m * .19f, y - m * .52f, m * .38f, m * 1.04f);
            p.disc(0xd8201c, m, y + m * .33f, m * .13f), p.disc(0xf8d030, m, y, m * .13f), p.disc(0x20a050, m, y - m * .33f, m * .13f);
          } else if (f == SG_BENDS_R || f == SG_BENDS_L)
            way({{m, y - m * .62f}, {m, y - m * .34f}, {m + s * m * .24f, y - m * .06f}, {m + s * m * .24f, y + m * .1f}, {m, y + m * .3f}, {m, y + m * .5f}}, m * .15f);
          else
            way({{m - s * m * .1f, y - m * .58f}, {m - s * m * .1f, y - m * .02f}, {m, y + m * .22f}, {m + s * m * .26f, y + m * .38f}}, m * .16f);
          if (f == SG_SLOW_R || f == SG_SLOW_L) {
            const float a = w * .22f, b = w * .78f, t = h - w + w * .06f;
            p.fill(Y, a, 0, b - a, t);
            p.fill(K, a + 2, 2, b - a - 4, t - 4), p.fill(Y, a + 5, 5, b - a - 10, t - 10);
            p.text("40", F_HELV, t * .56f, m, t * .60f, K, w * .4f);
            p.text("km/h", F_HELV, t * .22f, m, t * .20f, K, w * .4f);
          }
          return;
        }
        if (f <= SG_BOARD_R) {
          p.all(Y);
          const float n = w / 4, y0 = h - w;
          for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
              if ((i + j) & 1) p.fill(K, i * n, y0 + j * n, n, n);
          p.fill(K, 0, y0 - 2, w, 3);
          if (y0 > 4) {
            if (f != SG_BOARD_L) way({{w * .4f, y0 * .5f}, {w * .78f, y0 * .5f}}, y0 * .22f);
            if (f != SG_BOARD_R) way({{w * .6f, y0 * .5f}, {w * .22f, y0 * .5f}}, y0 * .22f);
          }
          return;
        }
        if (f <= SG_NOSTOP) {
          p.all(W_);
          p.frame(K, 3, 1.5f);
          const float m = w * .5f, y = h - m, r = w * .37f;
          if (f == SG_NOPARK)
            p.text("P", F_HELV, r * 1.55f, m, y, K);
          else {
            std::vector<vec2> o;
            for (int i = 0; i < 8; i++) o.push_back({m + cosf(TAU * (i + .5f) / 8) * r * .62f, y + sinf(TAU * (i + .5f) / 8) * r * .62f});
            p.poly(K, o);
          }
          p.ring(RED, m, y, r, r * .2f);
          p.line(RED, m - r * .7f, y + r * .7f, m + r * .7f, y - r * .7f, r * .2f);
          way({{w * .5f, h * .14f}, {w * .78f, h * .14f}}, h * .035f), way({{w * .5f, h * .14f}, {w * .22f, h * .14f}}, h * .035f);
          return;
        }
        if (f == SG_SCHOOL) {
          p.poly(K, {{1, 1}, {w - 1, 1}, {w - 1, h * .56f}, {w * .5f, h - 1}, {1, h * .56f}});
          p.poly(0xc2dc28, {{6, 6}, {w - 6, 6}, {w - 6, h * .54f}, {w * .5f, h - 8}, {6, h * .54f}});
          for (int i = 0; i < 2; i++) {  // two children walking
            const float x = w * (i ? .64f : .36f), g = i ? .92f : 1.f, q = h * .60f * g;
            p.disc(K, x, q, h * .055f);
            p.poly(K, {{x - w * .05f, q - h * .07f}, {x + w * .05f, q - h * .07f}, {x + w * (i ? .085f : .05f), q - h * .28f}, {x - w * (i ? .085f : .05f), q - h * .28f}});
            p.line(K, x - w * .02f, q - h * .27f, x - w * .07f, q - h * .44f, w * .035f), p.line(K, x + w * .02f, q - h * .27f, x + w * .08f, q - h * .43f, w * .035f);
            p.line(K, x - w * .04f, q - h * .10f, x - w * .10f, q - h * .22f, w * .025f), p.line(K, x + w * .04f, q - h * .10f, x + w * .11f, q - h * .19f, w * .025f);
          }
          return;
        }
        p.all(W_);
        p.frame(K, 5, 3);
        if (f == SG_KEEP) {  // round the island on its right
          p.poly(K, {{w * .16f, h * .90f}, {w * .40f, h * .90f}, {w * .40f, h * .62f}, {w * .28f, h * .44f}, {w * .16f, h * .62f}});
          way({{w * .34f, h * .10f}, {w * .34f, h * .26f}, {w * .66f, h * .48f}, {w * .66f, h * .68f}}, w * .10f);
          p.poly(K, {{w * .49f, h * .66f}, {w * .83f, h * .66f}, {w * .66f, h * .90f}});
          return;
        }
        p.text("MAXIMUM", F_HELV, h * .145f, w * .5f, h * .84f, K, w * .84f);
        p.text(std::to_string((f - SG_MAX) * 10).c_str(), F_HELV, h * .50f, w * .5f, h * .47f, K, w * .82f);
        p.text("km/h", F_HELV, h * .135f, w * .5f, h * .13f, K, w * .6f);
      });
    }
  }
  static float signFoot(int f) { return f == SG_KEEP ? .95f : f >= SG_BOARD && f <= SG_BOARD_R ? 1.35f : f <= SG_ONEWAY_L ? 2.2f : f == SG_NOPARK || f == SG_NOSTOP ? 2.05f : 1.95f; }
  void signProto() {  // the post, as high as the highest face needs
    lump(mAt({0, 0, 0}, 0), {-.055f, 0, -.025f}, {-.005f, 2.6f, .025f}, S(0x9aa0a2, M_METAL, .5f, 0, .5f));
    solid(SOL_CYL, {-.03f, 0, 0}, {.05f, 0, .05f}, 0, 0, 2.6f, 2.6f, SF_METAL, true);
  }
  void signFace(int f) {
    if (f < 0 || f >= SG_N) return;
    const vec2 s = signSize(f);
    const float y = signFoot(f);
    MB m = mb();
    const auto face = [&](float x, float y0, float w, float h, vec4 uv) { decal(m, {x, y0, w * .5f}, {0, 0, -w}, {0, h, 0}, uv, .03f); };
    const Finish back = S(0x9a9ea0, M_METAL, .55f, 0, .3f);
    m.st = back;
    if (!signCut(f))
      m.bbox({-.003f, y, -s.x * .5f}, {.012f, y + s.y, s.x * .5f}, 2);
    else {
      const float t = y + s.y, w = s.x * .5f;
      if (f == SG_SCHOOL)
        m.quad({0, y, -w}, {0, y, w}, {0, y + s.y * .56f, w}, {0, y + s.y * .56f, -w}), m.quad({0, y + s.y * .56f, -w}, {0, y + s.y * .56f, w}, {0, t, 0}, {0, t, 0});
      else
        m.quad({0, t - w, -w}, {0, t - 2 * w, 0}, {0, t - w, w}, {0, t, 0});
      if (f == SG_SLOW_R || f == SG_SLOW_L) m.quad({0, y, -w * .56f}, {0, y, w * .56f}, {0, t - 2 * w + .1f, w * .56f}, {0, t - 2 * w + .1f, -w * .56f});
    }
    face(.022f, y, s.x, s.y, tSignFace[f]);
    if (f == SG_KEEP) {  // yellow and black below it: the nose of the island
      const float a = .30f, h0 = .25f, h1 = .85f;
      m.st = back;
      m.bbox({-.003f, h0, -a * .5f}, {.012f, h1, a * .5f}, 2);
      MB w = on(mAt({0, 0, 0}, 0), {.013f, h0, a * .5f}, {1, 0, 0});
      w.st = S(0xf0b414, M_PLAIN, .55f, .03f);
      w.quad({0, 0, .004f}, {a, 0, .004f}, {a, h1 - h0, .004f}, {0, h1 - h0, .004f});
      w.st = S(0x141416, M_PLAIN, .55f);
      for (int i = 0; i < 4; i++) {
        const float v = -.10f + i * .19f, hi = h1 - h0;
        w.quad({0, clampf(v + .15f, 0, hi), .012f}, {a, clampf(v, 0, hi), .012f}, {a, clampf(v + .09f, 0, hi), .012f}, {0, clampf(v + .24f, 0, hi), .012f});
      }
    }
  }
  static int limitOf(const TownRoad &r) { return (int)lroundf(r.spd * 3.6f / .97f / 10) * 10; }
  void townSignposts(const TownTile &t, const std::vector<int> &ids) {
    std::vector<vec2> had, mine;
    for (auto &q : props) had.push_back({q.p.x, q.p.z});
    // p: where it should be, away: which way to look for ground that will hold it, n: which way it looks
    const auto put = [&](int f, vec2 p, vec2 away, vec2 n, float reach, bool island = false) {
      if (f < 0 || f >= SG_N) return false;
      for (float e = 0; e <= reach; e += .3f) {
        const vec2 q = p + away * e;
        if (q.x < t.x0 || q.y < t.z0 || q.x >= t.x0 + Town::T || q.y >= t.z0 + Town::T) return false;
        const TownClass k = gTown.at(q.x, q.y);
        if (Town::low(k) || k == TC_WATER || k == TC_BANK || gTown.sunk(q.x, q.y) > .05f) continue;
        if (!island && Town::low(gTown.at(q.x + n.x * .5f, q.y + n.y * .5f))) continue;
        bool ok = true;
        for (vec2 o : had) ok &= len(o - q) > (island ? .8f : 1.1f);
        if (f >= SG_NOPARK && !island)
          for (vec2 o : mine) ok &= len(o - q) > 6;  // one does not hide the next
        for (auto &o : t.tree) ok &= len(o.p - q) > .9f;
        for (auto &h : t.house)
          if (h.y0 <= 0 && ok && len(h.p[0] - q) < 90) ok = clearOf(h, q, .5f);
        if (!ok || gTown.onCrossing(q, 2, true)) continue;
        prop(PR_ROADSIGN, {q.x, CURB, q.y}, atan2f(n.y, n.x), (uint32_t)f + 1);
        had.push_back(q), mine.push_back(q);
        return true;
      }
      return false;
    };
    const auto right = [](vec2 d) { return vec2{-d.y, d.x}; };
    for (auto &q : t.fixed) {
      if (q.kind < TownTile::FX_SIGN || q.kind > TownTile::FX_SIGN_END) continue;
      const vec2 n{cosf(q.yaw), sinf(q.yaw)}, f = n * -1.f;
      const int k = q.kind - TownTile::FX_SIGN;
      put(k, q.p, k <= SG_ONEWAY_L || (k >= SG_BOARD && k <= SG_BOARD_R) ? f : right(f), n, 4);
    }
    // a point s metres along a road from either end, and the way there
    const auto along = [](const TownRoad &r, bool rev, float s, vec2 &p, vec2 &d) {
      const size_t n = r.p.size();
      for (size_t i = 1; i < n; i++) {
        const vec3 A = r.p[rev ? n - i : i - 1], B = r.p[rev ? n - 1 - i : i];
        const vec2 e{B.x - A.x, B.z - A.z};
        const float l = len(e);
        if (l < .01f) continue;
        d = e * (1 / l), p = vec2{A.x, A.z} + d * s;
        if (s <= l) return true;
        s -= l;
      }
      return false;
    };
    const auto here = [&](vec2 p, float m) { return p.x > t.x0 - m && p.y > t.z0 - m && p.x < t.x0 + Town::T + m && p.y < t.z0 + Town::T + m; };
    std::vector<vec2> school;
    for (auto &q : gTown.poi)
      if (q.kind == 4 && here(q.p, 150)) school.push_back(q.p);
    for (int id : ids) {
      const TownRoad &r = gTown.road[id];
      if (r.high() || r.tunnel() || r.ring() || r.p.size() < 2 || r.name == 0) continue;
      float L = 0;
      for (size_t i = 1; i < r.p.size(); i++) L += len(flat(r.p[i] - r.p[i - 1]));
      const int limit = limitOf(r);
      vec2 p, d;
      for (int rev = 0; rev < 2; rev++) {
        if (!(rev ? r.back : r.fwd)) continue;
        const uint32_t u = (uint32_t)(id * 2 + rev) * 2654435761u;
        const int node = rev ? r.n1 : r.n0;
        const float rx = gMap.node[node].rx, end = L - gMap.node[rev ? r.n0 : r.n1].rx;
        if (r.rank <= 5 && limit >= 20 && limit <= 100 && L > 60) {
          bool gate = false;
          for (int l : gMap.node[node].in)
            if (const int j = gMap.lane[l].road; j >= 0 && j < (int)gTown.road.size() && j != id) {
              const TownRoad &o = gTown.road[j];
              gate |= o.name == r.name ? limitOf(o) != limit : o.rank <= 3 && (r.rank < 5 ? (u >> 24) < 150 : limit <= 40);
            }
          const float s = rx + (r.rank < 5 ? 38 : 16);
          if (gate && s < end - 8 && along(r, rev, s, p, d)) put(SG_MAX + limit / 10, p + right(d) * (r.hw + (r.town() ? .9f : 2.6f)), right(d), d * -1.f, 5);
          for (float s = 700; r.rank < 5 && s < end - 150; s += 900)
            if (along(r, rev, s, p, d)) put(SG_MAX + limit / 10, p + right(d) * (r.hw + (r.town() ? .9f : 2.6f)), right(d), d * -1.f, 5);
        }
        if (!school.empty() && r.rank >= 2 && r.rank <= 5)
          for (vec2 c : school) {
            float was = 0;
            for (float s = 0; s < end && along(r, rev, s, p, d); s += 6) {
              const float D = len(p - c);
              if (s > rx + 10 && was > 115 && D <= 115 && dot(c - p, d) > 0) {
                put(SG_SCHOOL, p + right(d) * (r.hw + .9f), right(d), d * -1.f, 5);
                break;
              }
              was = D;
            }
          }
        if (r.town() && (r.rank <= 3 || r.core()) && r.rank >= 2) {  // both kerbs: each side is somebody's right one, but for a one way street
          for (int side = 0; side < (r.fwd && r.back ? 1 : 2); side++) {
            int k = 0;
            for (float s = rx + 20 + (u >> 27); s < end - 14; s += r.core() ? 33 : 47, k++) {
              if (((u >> 8) + k * 7919u) % 100 > 62) continue;
              if (!along(r, rev, s, p, d) || !here(p, 12)) continue;
              const vec2 o = right(d) * (side ? -1.f : 1.f);
              if (kerbParks(r, rev != side, rev ? L - s : s)) continue;
              put(((u >> 4) + (r.core() ? 0 : 1)) % 3 ? SG_NOPARK : SG_NOSTOP, p + o * (r.hw + .75f), o, norm(o * -.45f - d), 3);
            }
          }
        }
      }
      if (r.fwd && r.back && r.rank >= 2 && r.rank <= 4) {  // noses of islands: on along the middle until it is no road any more
        const auto isle = [&](vec2 q) {
          const TownClass k = gTown.at(q.x, q.y);
          return k == TC_GRASS || k == TC_PAVED || k == TC_WALK;
        };
        const auto amid = [&](vec2 q, vec2 o) {  // it does not lie square on the middle line
          float a = 0, b = 0;
          while (a < 4 && isle(q - o * (a + .2f))) a += .2f;
          while (b < 4 && isle(q + o * (b + .2f))) b += .2f;
          return a < 4 && b < 4 ? q + o * ((b - a) * .5f) : q;
        };
        for (int rev = 0; rev < 2; rev++) {
          bool was = true;
          float last = -100;
          for (float s = 0; s < L && along(r, rev, s, p, d); s += 1) {
            if (!here(p, 8)) {
              was = true;
              continue;
            }
            const bool now_ = isle(p);
            if (now_ && !was && s - last > 25 && isle(p + d * 2) && isle(p + d * 4)) last = s, put(SG_KEEP, amid(p + d * 1.2f, right(d)), d, d * -1.f, 1.8f, true);
            was = now_;
          }
        }
      }
    }
  }
  static bool clearOf(const TownHouse &h, vec2 q, float room) {
    for (size_t i = 0; i < h.p.size(); i++) {
      const vec2 a = h.p[i], e = h.p[(i + 1) % h.p.size()] - a;
      if (len(q - a - e * clampf(dot(q - a, e) / std::max(.01f, dot(e, e)), 0, 1)) < room) return false;
    }
    return true;
  }
