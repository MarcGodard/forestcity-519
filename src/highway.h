// ============================================================================
//  4a. BESIDE THE HIGHWAYS OF A CITY PACK
//     The pack ends a highway at its outer lines, then come a hand of gravel and
//     grass. Here the hard shoulders of the 401, the 402 and their ramps are cut
//     out of that land, as is the paved middle of the 401 with the line its
//     concrete wall runs along. The land keeps its height: only what it is
//     changes, so wheels, feet and snow agree with the picture.
//     Drawn by kit_highway.inc.
// ============================================================================
struct TownSides {
  struct Quad {
    vec2 p[4];  // turned so that the inside lies to the left of each edge
    vec2 lo, hi;
    bool stone;  // gravel
  };
  struct Edge {  // the outer edge of a shoulder
    int road;
    std::vector<vec2> p, n;  // n: away from the road
    float wide;              // from the asphalt to that edge
  };
  struct Middle {  // of the 401: its wall, and to both sides of it the inner edges of the asphalt
    std::vector<vec2> p, a, b;
    std::vector<bool> wall;  // from this point to the next
  };
  std::vector<std::vector<Quad>> in;  // by tile
  std::vector<std::vector<int>> rims;  // edges by tile
  std::vector<Edge> edge;
  std::vector<Middle> middle;
  int nx = 0, nz = 0;
  float x0 = 0, z0 = 0;
  static constexpr float T = 256, WIDE = 3.1f;

  static vec2 xz(vec3 q) { return {q.x, q.z}; }
  template <class F>
  void tiles(vec2 lo, vec2 hi, F &&f) const {
    const auto c = [](float v, int n) { return std::max(0, std::min(n - 1, (int)floorf(v / T))); };
    for (int b = c(lo.y - z0, nz); b <= c(hi.y - z0, nz); b++)
      for (int a = c(lo.x - x0, nx); a <= c(hi.x - x0, nx); a++) f((size_t)b * nx + a);
  }
  void put(vec2 a, vec2 b, vec2 c, vec2 d, bool stone = false) {
    Quad q{{a, b, c, d}, a, a, stone};
    float s = 0;
    for (int i = 0; i < 4; i++) {
      const vec2 u = q.p[i], v = q.p[(i + 1) % 4];
      s += u.x * v.y - u.y * v.x;
      q.lo = {std::min(q.lo.x, u.x), std::min(q.lo.y, u.y)}, q.hi = {std::max(q.hi.x, u.x), std::max(q.hi.y, u.y)};
    }
    if (fabsf(s) < .02f) return;
    if (s < 0) std::swap(q.p[1], q.p[3]);
    for (int i = 0; i < 4; i++) {  // in a tight bend the inner side folds over
      const vec2 e = q.p[(i + 1) % 4] - q.p[i], w = q.p[(i + 2) % 4] - q.p[i];
      if (e.x * w.y - e.y * w.x < -1e-3f) return;
    }
    tiles(q.lo, q.hi, [&](size_t t) { in[t].push_back(q); });
  }
  // road: all of the city, text: names by number
  template <class Text>
  void build(const std::vector<TownRoad> &road, Text &&text, float x0_, float z0_, int nx_, int nz_) {
    x0 = x0_, z0 = z0_, nx = nx_, nz = nz_;
    in.assign((size_t)nx * nz, {}), rims.assign((size_t)nx * nz, {});
    edge.clear(), middle.clear();
    std::vector<uint8_t> kind(road.size());  // 1 the 401, 2 the 402, 3 one of their ramps, 4 a parkway: gravel only
    std::map<int, bool> joins;
    for (size_t i = 0; i < road.size(); i++) {
      const char *s = text(road[i].name);
      kind[i] = road[i].back || road[i].p.size() < 2 ? 0 : !strcmp(s, "HIGHWAY 401") ? 1 : !strcmp(s, "HIGHWAY 402") ? 2 : !road[i].rank ? 4 : 0;
      if (kind[i] == 1 || kind[i] == 2) joins[road[i].n0] = joins[road[i].n1] = true;
    }
    for (int more = 0; more < 3; more++)  // a ramp is in several pieces
      for (size_t i = 0; i < road.size(); i++)
        if (!kind[i] && road[i].rank == 1 && !road[i].back && road[i].p.size() > 1 && (joins.count(road[i].n0) || joins.count(road[i].n1))) kind[i] = 3, joins[road[i].n0] = joins[road[i].n1] = true;
    for (size_t i = 0; i < road.size(); i++) {
      if (!kind[i]) continue;
      const TownRoad &r = road[i];
      Edge e;
      const size_t n = r.p.size();
      const float w = kind[i] < 3 ? WIDE : kind[i] == 3 ? 2.2f : 2.7f;
      e.road = (int)i, e.wide = w;
      const auto side = [&](size_t k) {
        const vec2 d = norm(xz(r.p[std::min(k + 1, n - 1)]) - xz(r.p[k ? k - 1 : 0]));
        const vec2 one = norm(xz(r.p[std::min(k + 1, n - 1)]) - xz(r.p[std::min(k, n - 2)]));
        return vec2{-d.y, d.x} * (1 / std::max(.8f, d.x * one.x + d.y * one.y));
      };
      for (size_t k = 0; k < n; k++) {
        const vec2 u0 = side(k), c0 = xz(r.p[k]);
        e.p.push_back(c0 + u0 * (r.hw + w)), e.n.push_back(u0);
        const float y0 = k ? r.p[k - 1].y : 1, y1 = r.p[k].y, LOW = .05f;
        if (k && w > 0 && std::min(y0, y1) <= LOW) {  // up to where its bank begins
          const float f0 = y0 > LOW ? (y0 - LOW) / (y0 - y1) : 0, f1 = y1 > LOW ? (LOW - y0) / (y1 - y0) : 1;
          const vec2 q0 = xz(r.p[k - 1]), v0 = e.n[k - 1], q = q0 + (c0 - q0) * f0, v = v0 + (u0 - v0) * f0, c = q0 + (c0 - q0) * f1, u = v0 + (u0 - v0) * f1;
          const auto strip = [&](float a, float b, bool stone) { put(q + v * a, c + u * a, c + u * b, q + v * b, stone); };
          const float h = r.hw - .4f;
          if (kind[i] < 4)
            strip(h, r.hw + w, false);
          else
            strip(h, r.hw + .5f, false), strip(r.hw + .5f, r.hw + w, true);
          if (kind[i] == 2 || kind[i] == 3)
            strip(-h, -r.hw - .9f, false);
          else if (kind[i] == 4)
            strip(-h, -r.hw - 1.6f, true);
        }
      }
      for (size_t k = 1; k < n; k++) {
        const vec2 a = e.p[k - 1], b = e.p[k];
        tiles({std::min(a.x, b.x) - 4, std::min(a.y, b.y) - 4}, {std::max(a.x, b.x) + 4, std::max(a.y, b.y) + 4}, [&](size_t t) {
          if (rims[t].empty() || rims[t].back() != (int)edge.size()) rims[t].push_back((int)edge.size());
        });
      }
      edge.push_back(std::move(e));
    }
    // The middle of the 401, along those who drive east
    std::vector<int> east, west;
    for (size_t i = 0; i < road.size(); i++)
      if (kind[i] == 1) (road[i].p.back().x > road[i].p[0].x ? east : west).push_back((int)i);
    std::vector<bool> done(road.size());
    for (int first : east) {
      if (done[first] || std::any_of(east.begin(), east.end(), [&](int j) { return road[j].n1 == road[first].n0; })) continue;
      Middle m;
      for (int i = first; i >= 0 && !done[i];) {
        done[i] = true;
        const TownRoad &r = road[i];
        for (size_t k = 1; k < r.p.size(); k++) {
          const vec2 a = xz(r.p[k - 1]), e = xz(r.p[k]) - a;
          const float l = len(e);
          if (l < .1f) continue;
          const vec2 d = e * (1 / l), left{d.y, -d.x};
          const int c = std::max(1, (int)roundf(l / 10));
          for (int j = 0; j < c; j++) {
            const vec2 q = a + e * ((float)j / c);
            float best = 60, hw = 0;
            bool up = false;
            bool high = lerp(r.p[k - 1].y, r.p[k].y, (float)j / c) > .3f;
            for (int o : west) {
              const auto &p = road[o].p;
              for (size_t g = 1; g < p.size(); g++) {  // where the line across meets it
                const vec2 u = xz(p[g - 1]) - q, v = xz(p[g]) - q;
                const float s = dot(u, d), t = dot(v, d);
                if ((s < 0) == (t < 0) || fabsf(s - t) < 1e-3f) continue;
                const float f = s / (s - t), w = dot(u + (v - u) * f, left);
                if (w > 0 && w < best) best = w, hw = road[o].hw, up = lerp(p[g - 1].y, p[g].y, f) > .3f;
              }
            }
            if (best > 45) {
              if (!m.wall.empty()) m.wall.back() = false;
              continue;
            }
            m.a.push_back(q + left * r.hw), m.b.push_back(q + left * std::max(r.hw + .4f, best - hw));
            m.wall.push_back(!high && !up && best - hw - r.hw > 1.5f);
          }
        }
        int next = -1;
        for (int j : east)
          if (road[j].n0 == r.n1) next = j;
        i = next;
      }
      const int n = (int)m.a.size();
      for (int i = 0; i < n; i++) {  // the two halves get wider and narrower in steps, a wall does not
        vec2 s{0, 0};
        float w = 0;
        for (int j = std::max(0, i - 6); j <= std::min(n - 1, i + 6); j++)
          if (fabsf((float)(j - i)) <= std::min(i, n - 1 - i)) s = s + (m.a[j] + m.b[j]) * .5f, w++;
        m.p.push_back(s * (1 / w));
      }
      for (int i = 0; i + 1 < n; i++)
        if (len(m.p[i + 1] - m.p[i]) > 25) m.wall[i] = false;
        else if (m.wall[i]) {
          const vec2 d = norm(m.p[i + 1] - m.p[i]), o{d.y * .4f, -d.x * .4f};
          put(m.a[i] - o, m.a[i + 1] - o, m.b[i + 1] + o, m.b[i] + o);
        }
      if (n) m.wall[n - 1] = false;
      middle.push_back(std::move(m));
    }
  }
  static bool inside(const Quad &q, vec2 p, float room = 0) {
    for (int i = 0; i < 4; i++) {
      const vec2 e = norm(q.p[(i + 1) % 4] - q.p[i]), w = p - q.p[i];
      if (e.x * w.y - e.y * w.x < -room) return false;
    }
    return true;
  }
  // Before the triangles of t are sorted into its cells.
  void cut(TownTile &t) const {
    const int a = (int)((t.x0 - x0) / T + .5f), b = (int)((t.z0 - z0) / T + .5f);
    if (a < 0 || b < 0 || a >= nx || b >= nz || in.empty() || in[(size_t)b * nx + a].empty()) return;
    cutQuads(t, in[(size_t)b * nx + a], TC_HARD);
  }
  // A stair flight also needs a clean cut through the bank. Its caller supplies
  // the walking slope in place of the triangles inside the quadrilateral.
  static void cutQuads(TownTile &t, const std::vector<Quad> &Q, TownClass fill) {
    struct Pt {
      vec2 p;
      float up, dip = 0;
    };
    using Poly = std::vector<Pt>;
    TownLayer hard[2] = {{fill, {}, {}, {}, false}, {fill, {}, {}, {}, true}};
    const auto fan = [](TownLayer &l, const Poly &p) {
      const uint32_t v = (uint32_t)l.v.size();
      for (auto &q : p) l.v.push_back(q.p), l.up.push_back((uint8_t)clampf(q.up + .5f, 0, 255)), l.dip.push_back((int16_t)lrintf(q.dip));
      for (uint32_t i = 1; i + 1 < p.size(); i++) l.i.insert(l.i.end(), {v, v + i, v + i + 1});
    };
    const auto size = [](const Poly &p) {
      float s = 0;
      for (size_t i = 2; i < p.size(); i++) s += (p[i - 1].p.x - p[0].p.x) * (p[i].p.y - p[0].p.y) - (p[i - 1].p.y - p[0].p.y) * (p[i].p.x - p[0].p.x);
      return fabsf(s);
    };
    Poly in_, out;
    const auto split = [&](const Poly &p, vec2 o, vec2 e) {  // to the left of the line, and the rest
      in_.clear(), out.clear();
      for (size_t i = 0; i < p.size(); i++) {
        const Pt &u = p[i], &v = p[(i + 1) % p.size()];
        const float s = e.x * (u.p.y - o.y) - e.y * (u.p.x - o.x), w = e.x * (v.p.y - o.y) - e.y * (v.p.x - o.x);
        if (s >= 0) in_.push_back(u);
        if (s <= 0) out.push_back(u);
        if ((s < 0 && w > 0) || (s > 0 && w < 0)) {
          const float k = s / (s - w);
          const Pt c{u.p + (v.p - u.p) * k, lerp(u.up, v.up, k), lerp(u.dip, v.dip, k)};
          in_.push_back(c), out.push_back(c);
        }
      }
    };
    std::vector<Poly> todo, rest;
    for (auto &l : t.layer) {
      if (fill == TC_LOT) {
        if ((l.k != TC_GRASS && l.k != TC_YARD) || !l.dip.empty()) continue;
      } else if (fill == TC_N) {
        if (l.k != TC_PATH && l.k != TC_GRASS && l.k != TC_BANK) continue;
      } else if (l.k != TC_GRAVEL && l.k != TC_BANK && l.k != TC_GRASS && l.k != TC_YARD && l.k != TC_WOOD && l.k != TC_FARM && l.k != TC_PAVED && l.k != TC_SAND && l.k != TC_PITCH) continue;
      std::vector<uint32_t> keep;
      TownLayer more{l.k, {}, {}, {}, false};
      const float level = l.k == TC_GRAVEL ? 0 : 255;
      for (size_t i = 0; i + 2 < l.i.size(); i += 3) {
        const uint32_t *c = &l.i[i];
        const vec2 A = l.v[c[0]], B = l.v[c[1]], C = l.v[c[2]], lo{std::min({A.x, B.x, C.x}), std::min({A.y, B.y, C.y})}, hi{std::max({A.x, B.x, C.x}), std::max({A.y, B.y, C.y})};
        bool cut = false;
        for (auto &q : Q) {
          if (q.lo.x > hi.x || q.lo.y > hi.y || q.hi.x < lo.x || q.hi.y < lo.y) continue;
          if (!cut) {
            const auto up = [&](int k) { return l.up.empty() ? level : (float)l.up[c[k]]; };
            const auto dip = [&](int k) { return l.dip.empty() ? 0.f : (float)l.dip[c[k]]; };
            todo.assign(1, {{A, up(0), dip(0)}, {B, up(1), dip(1)}, {C, up(2), dip(2)}}), cut = true;
          }
          rest.clear();
          for (auto &p : todo) {
            Poly now = p;
            std::vector<Poly> off;
            for (int e = 0; e < 4 && now.size() > 2; e++) {
              split(now, q.p[e], q.p[(e + 1) % 4] - q.p[e]);
              if (out.size() > 2 && size(out) > 2e-4f) off.push_back(out);
              now = in_;
            }
            if (now.size() > 2 && size(now) > 2e-4f) {
              if (fill != TC_N) fan(hard[q.stone], now);
              rest.insert(rest.end(), off.begin(), off.end());
            } else
              rest.push_back(p);
          }
          todo.swap(rest);
        }
        if (!cut)
          keep.insert(keep.end(), {c[0], c[1], c[2]});
        else
          for (auto &p : todo) fan(more, p);
      }
      if (more.i.empty() && keep.size() == l.i.size()) continue;
      const uint32_t v = (uint32_t)l.v.size();
      const bool bank = !l.up.empty();
      l.v.insert(l.v.end(), more.v.begin(), more.v.end());
      if (!l.dip.empty()) l.dip.insert(l.dip.end(), more.dip.begin(), more.dip.end());
      if (bank) l.up.insert(l.up.end(), more.up.begin(), more.up.end());
      for (uint32_t i : more.i) keep.push_back(v + i);
      l.i.swap(keep);
    }
    for (auto &l : hard)
      if (!l.i.empty()) {
        if (std::all_of(l.dip.begin(), l.dip.end(), [](int16_t d) { return !d; })) l.dip.clear();  // away from water: what has a dip is drawn as the bank of a creek
        t.layer.push_back(std::move(l));
      }
  }
  void clear(TownTile &t) const {  // what stood there
    const int a = (int)((t.x0 - x0) / T + .5f), b = (int)((t.z0 - z0) / T + .5f);
    if (a < 0 || b < 0 || a >= nx || b >= nz || in.empty() || in[(size_t)b * nx + a].empty()) return;
    const std::vector<Quad> &Q = in[(size_t)b * nx + a];
    const auto on = [&](vec2 p, float room) { return std::any_of(Q.begin(), Q.end(), [&](const Quad &q) { return inside(q, p, room); }); };
    t.tree.erase(std::remove_if(t.tree.begin(), t.tree.end(), [&](const TownTile::Tree &q) { return on(q.p, 2.5f); }), t.tree.end());
    t.fence.erase(std::remove_if(t.fence.begin(), t.fence.end(), [&](const TownTile::Fence &q) { return on((q.a + q.b) * .5f, .6f) || on(q.a, .3f) || on(q.b, .3f); }), t.fence.end());
    t.wall.erase(std::remove_if(t.wall.begin(), t.wall.end(), [&](const TownTile::Wall &q) { return !q.p.empty() && on(q.p[q.p.size() / 2], .6f); }), t.wall.end());
  }
};
