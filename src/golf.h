// ============================================================================
//  11a'. GOLF CARTS
//     At the golf courses of a city pack: a row of carts by the clubhouse, as
//     parking spaces of traffic.h, and a few with golfers on the cart paths
//     round the player. By day from the middle of April to the end of October,
//     not in heavy rain. Places: golf_places.inc, from tools/city_golf.py. The
//     vehicle itself is VK_CART, see car_cart.inc. The one of the park has its
//     garage in the bandshell, see Kit::shed().
// ============================================================================
struct Golf {
  struct Row {
    vec2 at, step;
    int n;
    float yaw;  // degrees
  };
  struct Way {
    std::vector<vec2> p;
    vec2 lo, hi;
    float len = 0;
    int next[2][4] = {{-1, -1, -1, -1}, {-1, -1, -1, -1}};  // from its beginning and its end: which path, and + 1 << 16 when one drives it from its end
  };
  static const std::vector<Row> &rows() {
    static const std::vector<Row> none, london = {
#define GOLF_ROWS
#include "golf_places.inc"
#undef GOLF_ROWS
    };
    return gTown.file == "london-on" ? london : none;
  }
  static const std::vector<Way> &ways() {
    static const std::vector<Way> all = [] {
      std::vector<Way> o;
      if (gTown.file != "london-on") return o;
      constexpr int NIL = 1 << 30;
      static const int q[] = {
#include "golf_places.inc"
      };
      Way w;
      const int N = sizeof q / sizeof *q;
      for (int i = 0; i < N;) {
        if (q[i] != NIL) {
          w.p.push_back(vec2{(float)q[i], (float)q[i + 1]} * .1f), i += 2;
          continue;
        }
        w.lo = w.hi = w.p[0];
        for (size_t k = 0; k < w.p.size(); k++) {
          w.lo = {std::min(w.lo.x, w.p[k].x), std::min(w.lo.y, w.p[k].y)}, w.hi = {std::max(w.hi.x, w.p[k].x), std::max(w.hi.y, w.p[k].y)};
          if (k) w.len += ::len(w.p[k] - w.p[k - 1]);
        }
        o.push_back(w), w = Way(), i++;
      }
      std::map<std::pair<int, int>, std::vector<int>> at;
      const auto key = [](vec2 p) { return std::pair<int, int>((int)lroundf(p.x * 10), (int)lroundf(p.y * 10)); };
      for (int i = 0; i < (int)o.size(); i++) at[key(o[i].p[0])].push_back(i), at[key(o[i].p.back())].push_back(i | 1 << 16);
      for (int i = 0; i < (int)o.size(); i++)
        for (int e = 0; e < 2; e++) {
          int n = 0;
          for (int k : at[key(e ? o[i].p.back() : o[i].p[0])])
            if (k != (i | e << 16) && n < 4) o[i].next[e][n++] = k;
        }
      return o;
    }();
    return all;
  }
  static bool season(int day) {
    int y, m, d;
    Env::dateOf(day, y, m, d);
    return m * 100 + d >= 415 && m < 11;
  }
  static bool open() { return season(gEnv.day) && gEnv.hour >= 7 && gEnv.hour < 20.5f && gEnv.night() < .15f && gEnv.rain < .5f && gEnv.snow < .05f; }
  // Room for a cart to stand there: no road or water, no wall, post or tree.
  static bool fits(vec2 p, float yaw) {
    const vec3 h = VEH[VK_CART].half;
    const vec2 f{cosf(yaw), sinf(yaw)}, s{-f.y, f.x};
    for (float x : {-h.x, 0.f, h.x})
      for (float z : {-h.z, h.z}) {
        const vec2 e = p + f * x + s * z;
        const TownClass c = gTown.at(e.x, e.y);
        if (c == TC_ROAD || c == TC_WATER || c == TC_DECK) return false;
      }
    const auto hit = [&](vec2 e, float r) { return fabsf(dot(e - p, f)) < h.x + r && fabsf(dot(e - p, s)) < h.z + r; };
    for (int b = gTown.iz(p.y - 25); b <= gTown.iz(p.y + 25); b++)
      for (int a = gTown.ix(p.x - 25); a <= gTown.ix(p.x + 25); a++) {
        const TownTile &t = gTown.get(a, b);
        for (auto &q : t.fixed)
          if (hit(q.p, .3f)) return false;
        for (auto &q : t.tree)
          if (hit(q.p, .35f)) return false;
        for (auto &q : t.house)
          if (len(q.p[0] - p) < 120 && Kit::inWalls(p, f, {h.x + .3f, h.z + .3f}, q.p)) return false;
      }
    return true;
  }
};
