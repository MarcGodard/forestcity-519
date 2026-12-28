#pragma once
// ============================================================================
//  4a. BESIDE THE HIGHWAYS OF A CITY PACK
//     The pack ends a highway at its outer lines, then come a hand of gravel
//     and grass. Here the hard shoulders of the 401, the 402 and their ramps
//     are cut out of that land, as is the paved middle of the 401 with the line
//     its concrete wall runs along. The land keeps its height: only what it is
//     changes, so wheels, feet and snow agree with the picture.
//     Drawn by kit_highway.inc.
// ============================================================================
struct TownSides {
  struct Quad {
    vec2 p[4]; // turned so that the inside lies to the left of each edge
    vec2 lo, hi;
    bool stone; // gravel
  };
  struct Edge { // the outer edge of a shoulder
    int road;
    std::vector<vec2> p, n; // n: away from the road
    float wide;             // from the asphalt to that edge
  };
  struct Middle { // of the 401: its wall, and to both sides of it the inner
                  // edges of the asphalt
    std::vector<vec2> p, a, b;
    std::vector<bool> wall; // from this point to the next
  };
  std::vector<std::vector<Quad>> in;  // by tile
  std::vector<std::vector<int>> rims; // edges by tile
  std::vector<Edge> edge;
  std::vector<Middle> middle;
  int nx = 0, nz = 0;
  float x0 = 0, z0 = 0;
  static constexpr float T = 256, WIDE = 3.1f;

  static vec2 xz(vec3 q);
  template <class F> void tiles(vec2 lo, vec2 hi, F &&f) const {
    const auto c = [](float v, int n) {
      return std::max(0, std::min(n - 1, (int)floorf(v / T)));
    };
    for (int b = c(lo.y - z0, nz); b <= c(hi.y - z0, nz); b++)
      for (int a = c(lo.x - x0, nx); a <= c(hi.x - x0, nx); a++)
        f((size_t)b * nx + a);
  }
  void put(vec2 a, vec2 b, vec2 c, vec2 d, bool stone = false);

  // road: all of the city, text: names by number
  template <class Text>
  void build(const std::vector<TownRoad> &road, Text &&text, float x0_,
             float z0_, int nx_, int nz_) {
    x0 = x0_, z0 = z0_, nx = nx_, nz = nz_;
    in.assign((size_t)nx * nz, {}), rims.assign((size_t)nx * nz, {});
    edge.clear(), middle.clear();
    std::vector<uint8_t> kind(
        road.size()); // 1 the 401, 2 the 402, 3 one of their ramps, 4 a
                      // parkway: gravel only
    std::map<int, bool> joins;
    for (size_t i = 0; i < road.size(); i++) {
      const char *s = text(road[i].name);
      kind[i] = road[i].back || road[i].p.size() < 2 ? 0
                : !strcmp(s, "HIGHWAY 401")          ? 1
                : !strcmp(s, "HIGHWAY 402")          ? 2
                : !road[i].rank                      ? 4
                                                     : 0;
      if (kind[i] == 1 || kind[i] == 2)
        joins[road[i].n0] = joins[road[i].n1] = true;
    }
    for (int more = 0; more < 3; more++) // a ramp is in several pieces
      for (size_t i = 0; i < road.size(); i++)
        if (!kind[i] && road[i].rank == 1 && !road[i].back &&
            road[i].p.size() > 1 &&
            (joins.count(road[i].n0) || joins.count(road[i].n1)))
          kind[i] = 3, joins[road[i].n0] = joins[road[i].n1] = true;
    for (size_t i = 0; i < road.size(); i++) {
      if (!kind[i])
        continue;
      const TownRoad &r = road[i];
      Edge e;
      const size_t n = r.p.size();
      const float w = kind[i] < 3 ? WIDE : kind[i] == 3 ? 2.2f : 2.7f;
      e.road = (int)i, e.wide = w;
      const auto side = [&](size_t k) {
        const vec2 d =
            norm(xz(r.p[std::min(k + 1, n - 1)]) - xz(r.p[k ? k - 1 : 0]));
        const vec2 one =
            norm(xz(r.p[std::min(k + 1, n - 1)]) - xz(r.p[std::min(k, n - 2)]));
        return vec2{-d.y, d.x} * (1 / std::max(.8f, d.x * one.x + d.y * one.y));
      };
      for (size_t k = 0; k < n; k++) {
        const vec2 u0 = side(k), c0 = xz(r.p[k]);
        e.p.push_back(c0 + u0 * (r.hw + w)), e.n.push_back(u0);
        const float y0 = k ? r.p[k - 1].y : 1, y1 = r.p[k].y, LOW = .05f;
        if (k && w > 0 &&
            std::min(y0, y1) <= LOW) { // up to where its bank begins
          const float f0 = y0 > LOW ? (y0 - LOW) / (y0 - y1) : 0,
                      f1 = y1 > LOW ? (LOW - y0) / (y1 - y0) : 1;
          const vec2 q0 = xz(r.p[k - 1]), v0 = e.n[k - 1],
                     q = q0 + (c0 - q0) * f0, v = v0 + (u0 - v0) * f0,
                     c = q0 + (c0 - q0) * f1, u = v0 + (u0 - v0) * f1;
          const auto strip = [&](float a, float b, bool stone) {
            put(q + v * a, c + u * a, c + u * b, q + v * b, stone);
          };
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
        tiles({std::min(a.x, b.x) - 4, std::min(a.y, b.y) - 4},
              {std::max(a.x, b.x) + 4, std::max(a.y, b.y) + 4}, [&](size_t t) {
                if (rims[t].empty() || rims[t].back() != (int)edge.size())
                  rims[t].push_back((int)edge.size());
              });
      }
      edge.push_back(std::move(e));
    }
    // The middle of the 401, along those who drive east
    std::vector<int> east, west;
    for (size_t i = 0; i < road.size(); i++)
      if (kind[i] == 1)
        (road[i].p.back().x > road[i].p[0].x ? east : west).push_back((int)i);
    std::vector<bool> done(road.size());
    for (int first : east) {
      if (done[first] || std::any_of(east.begin(), east.end(), [&](int j) {
            return road[j].n1 == road[first].n0;
          }))
        continue;
      Middle m;
      for (int i = first; i >= 0 && !done[i];) {
        done[i] = true;
        const TownRoad &r = road[i];
        for (size_t k = 1; k < r.p.size(); k++) {
          const vec2 a = xz(r.p[k - 1]), e = xz(r.p[k]) - a;
          const float l = len(e);
          if (l < .1f)
            continue;
          const vec2 d = e * (1 / l), left{d.y, -d.x};
          const int c = std::max(1, (int)roundf(l / 10));
          for (int j = 0; j < c; j++) {
            const vec2 q = a + e * ((float)j / c);
            float best = 60, hw = 0;
            bool up = false;
            bool high = lerp(r.p[k - 1].y, r.p[k].y, (float)j / c) > .3f;
            for (int o : west) {
              const auto &p = road[o].p;
              for (size_t g = 1; g < p.size();
                   g++) { // where the line across meets it
                const vec2 u = xz(p[g - 1]) - q, v = xz(p[g]) - q;
                const float s = dot(u, d), t = dot(v, d);
                if ((s < 0) == (t < 0) || fabsf(s - t) < 1e-3f)
                  continue;
                const float f = s / (s - t), w = dot(u + (v - u) * f, left);
                if (w > 0 && w < best)
                  best = w, hw = road[o].hw,
                  up = lerp(p[g - 1].y, p[g].y, f) > .3f;
              }
            }
            if (best > 45) {
              if (!m.wall.empty())
                m.wall.back() = false;
              continue;
            }
            m.a.push_back(q + left * r.hw),
                m.b.push_back(q + left * std::max(r.hw + .4f, best - hw));
            m.wall.push_back(!high && !up && best - hw - r.hw > 1.5f);
          }
        }
        int next = -1;
        for (int j : east)
          if (road[j].n0 == r.n1)
            next = j;
        i = next;
      }
      const int n = (int)m.a.size();
      for (int i = 0; i < n; i++) { // the two halves get wider and narrower in
                                    // steps, a wall does not
        vec2 s{0, 0};
        float w = 0;
        for (int j = std::max(0, i - 6); j <= std::min(n - 1, i + 6); j++)
          if (fabsf((float)(j - i)) <= std::min(i, n - 1 - i))
            s = s + (m.a[j] + m.b[j]) * .5f, w++;
        m.p.push_back(s * (1 / w));
      }
      for (int i = 0; i + 1 < n; i++)
        if (len(m.p[i + 1] - m.p[i]) > 25)
          m.wall[i] = false;
        else if (m.wall[i]) {
          const vec2 d = norm(m.p[i + 1] - m.p[i]), o{d.y * .4f, -d.x * .4f};
          put(m.a[i] - o, m.a[i + 1] - o, m.b[i + 1] + o, m.b[i] + o);
        }
      if (n)
        m.wall[n - 1] = false;
      middle.push_back(std::move(m));
    }
  }
  static bool inside(const Quad &q, vec2 p, float room = 0);

  // Before the triangles of t are sorted into its cells.
  void cut(TownTile &t) const;

  void clear(TownTile &t) const;
};
