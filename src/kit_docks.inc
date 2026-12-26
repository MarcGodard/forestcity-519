  // ---- truck yards: what lies on the ground round plants, and the places at docks that jobs use (trades.h) ----
  // Paved ground near a plant is no plaza: worn asphalt, or concrete poured in bays. The same one for all of a plant.
  static bool yardAt(vec2 p, Finish &f) {
    const TownHouse *b = nullptr;
    float bd = 80;
    housesNear(p, 80, [&](const TownHouse &h) {
      if ((h.kind != TB_PLANT && h.kind != TB_STORE) || h.p.size() < 4 || h.y0 > 0) return;
      vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
      for (const vec2 &q : h.p) lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)}, hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
      if ((hi.x - lo.x) * (hi.y - lo.y) < 1300) return;
      const vec2 d{std::max({lo.x - p.x, 0.f, p.x - hi.x}), std::max({lo.y - p.y, 0.f, p.y - hi.y})};
      if (const float l = len(d); l < bd) bd = l, b = &h;
    });
    if (!b) return false;
    f = (b->seed & 3) == 0 ? S(0x86837a, M_SIDEWALK, .92f, 0, .8f) : S(0x48484a, M_ASPHALT, .93f);
    return true;
  }
  struct DockAt {
    vec2 p;
    float yaw;
    const char *name;
    int hard;
  };
  static const std::vector<DockAt> &docksAt() {
    static const std::vector<DockAt> none, london = {
#define DOCKS
#include "trades_places.inc"
#undef DOCKS
    };
    return gTown.file == "london-on" ? london : none;
  }
  // Along the wall behind such a place: roller doors with numbers and rubber, painted bays, a strip of concrete for the legs of trailers, oil and tyres.
  void townDocks(const TownTile &t) {
    for (auto &k : docksAt()) {
      if (k.p.x < t.x0 || k.p.y < t.z0 || k.p.x >= t.x0 + Town::T || k.p.y >= t.z0 + Town::T) continue;
      const vec2 v{cosf(k.yaw * PI / 180), sinf(k.yaw * PI / 180)}, foot = k.p - v * (8.08f + .5f);
      vec2 A, u;
      float L = 0, at = 0, bd = 2;
      housesNear(k.p, 40, [&](const TownHouse &h) {
        for (size_t i = 0; i < h.p.size(); i++) {
          const vec2 a = h.p[i], e = h.p[(i + 1) % h.p.size()] - a;
          const float l = len(e);
          if (l < 4 || fabsf(dot(e, v)) > .05f * l) continue;
          const float s = dot(foot - a, e) / l, d = fabsf(dot(foot - a, v));
          if (s > 0 && s < l && d < bd) bd = d, A = a, u = e * (1 / l), L = l, at = s;
        }
      });
      if (L <= 0) continue;
      const float W_ = 3.9f;
      const int n0 = -std::min(5, (int)((at - 2.2f) / W_)), n1 = std::min(5, (int)((L - 2.2f - at) / W_));
      Rng q((uint32_t)(int)floorf(k.p.x) * 31u + (uint32_t)(int)floorf(k.p.y));
      const auto on = [&](float s, float x) { return A + u * s + v * x; };
      const auto clear = [&](float s, float x) {
        const vec2 p = on(s, x);
        const TownClass c = gTown.at(p.x, p.y);
        return c == TC_PAVED || c == TC_LOT || c == TC_YARD || c == TC_GRAVEL;
      };
      MB m = mb();
      const auto flat_ = [&](float s0, float s1, float x0, float x1, float y) {  // a piece of ground
        vec2 a = on(s0, x0), b = on(s1, x0), c = on(s1, x1), d = on(s0, x1);
        if (u.x * v.y - u.y * v.x > 0) std::swap(a, b), std::swap(c, d);
        m.quad({a.x, y, a.y}, {b.x, y, b.y}, {c.x, y, c.y}, {d.x, y, d.y});
      };
      const float s0 = at + n0 * W_ - W_ * .5f, s1 = at + n1 * W_ + W_ * .5f;
      m.st = S(0x8f8c83, M_SIDEWALK, .9f, 0, .8f);
      for (float x : {.02f, 11.2f}) flat_(s0, s1, x, x + 3.2f, .010f);  // before the wall, and where the legs come down
      for (int i = n0; i <= n1 + 1; i++) {
        const float s = at + (i - .5f) * W_;
        m.st = S(0xc8992c, M_PAINT, .75f);
        for (float x = .3f; x < 16.5f; x += 2.7f)
          if (clear(s, x + 1.3f)) flat_(s - .06f, s + .06f, x, x + 2.7f, .022f);
      }
      const mat4 wall = mTrans({0, 0, 0});
      (void)wall;
      for (int i = n0; i <= n1; i++) {
        const float s = at + i * W_;
        for (float z : {-1.03f, 1.03f}) {  // where the wheels always run
          m.st = S(0x2c2c2d, M_PAINT, .9f);
          if (clear(s, 9)) flat_(s + z - .26f, s + z + .26f, 1.6f, 7.5f + q.r(0, 5), .016f);
        }
        m.st = S(0x1d1c1b, M_PAINT, .5f);
        for (int e = q.i(3); e > 0; e--) {
          const float a = s + q.r(-.8f, .8f), x = 14 + q.r(-1.5f, 5), r = q.r(.12f, .38f);
          if (clear(a, x)) flat_(a - r, a + r * .9f, x, x + r * q.r(1.2f, 2.2f), .024f);
        }
        // on the wall, in its own axes: x along it as one reads, y up, z out
        const vec2 c = on(s, .02f);
        MB w = mb();
        w.X = mAt({c.x, 0, c.y}, atan2f(v.y, v.x)) * mQuat(qbasis({0, 0, -1}, {0, 1, 0}));
        w.st = S(0x26282a, M_PLAIN, .85f);  // the shelter round the door
        w.bbox({-1.65f, 1.10f, 0}, {-1.25f, 4.05f, .22f}), w.bbox({1.25f, 1.10f, 0}, {1.65f, 4.05f, .22f}), w.bbox({-1.65f, 3.75f, 0}, {1.65f, 4.15f, .24f});
        w.st = S(0xd8d8d2, M_METAL, .5f, 0, .15f);
        for (int r = 0; r < 6; r++) w.bbox({-1.25f, 1.24f + r * .42f, 0}, {1.25f, 1.24f + r * .42f + .405f, .06f});
        w.st = S(0x8a8780, M_STONE, .9f, 0, .5f);
        w.bbox({-1.75f, 0, 0}, {1.75f, 1.16f, .05f});
        w.st = S(0x0e0e0f, M_PLAIN, .9f);
        for (float x : {-1.0f, 1.0f}) w.bbox({x - .14f, .72f, .05f}, {x + .14f, 1.16f, .17f});  // bumpers
        w.st = S(0xc8992c, M_PLAIN, .6f);
        for (float x : {-1.62f, 1.62f}) w.bbox({x - .05f, .05f, .05f}, {x + .05f, 1.10f, .07f});
        w.st = S(0xf2f2ee, M_PLAIN, .5f);
        w.bbox({-.42f, 4.22f, 0}, {.42f, 4.92f, .05f});
        shopName(w, std::to_string(i - n0 + 1).c_str(), 0, 0, 4.57f, .056f, .6f, .52f, 0x16181a, .02f);
        w.st = S(0x2f7a3c, M_GLOW, .4f, .3f), w.box({1.86f, 1.75f, .06f}, {.05f, .05f, .03f});  // lamp beside it
      }
    }
  }
  // The pack knows no apron before some fire stations: concrete over the lawn there, from the door past the truck to the road.
  void townAprons(const TownTile &t) {
    struct Hall {
      vec2 at;
      float yaw;
    };
    static const std::vector<Hall> all = {
#define HALLS
#include "trades_places.inc"
#undef HALLS
    };
    if (gTown.file != "london-on") return;
    for (auto &k : all) {
      if (k.at.x < t.x0 || k.at.y < t.z0 || k.at.x >= t.x0 + Town::T || k.at.y >= t.z0 + Town::T) continue;
      const vec2 v{cosf(k.yaw * PI / 180), sinf(k.yaw * PI / 180)}, u{-v.y, v.x};
      const float STEP = .5f, W_ = .25f;
      float end = 0;
      while (end < 45 && gTown.at((k.at + v * end).x, (k.at + v * end).y) != TC_ROAD) end += STEP;
      if (end >= 45) continue;
      MB m = mb();
      m.st = S(0x8e8a80, M_SIDEWALK, .88f);
      for (float x = -10; x < end; x += STEP) {
        const vec2 o = k.at + v * x;
        for (int a = -11, b; a < 11; a = b + 1) {
          for (b = a; b < 11 && green(o + v * (STEP * .5f) + u * ((b + .5f) * W_)); b++) {}
          if (b > a) groundQuad(m, o + u * (a * W_), o + u * (b * W_), o + v * STEP + u * (b * W_), o + v * STEP + u * (a * W_), CURB + .018f, CURB + .018f);
        }
      }
    }
  }
