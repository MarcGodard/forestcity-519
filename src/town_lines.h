// ============================================================================
//  4c. LINES ON THE ROADS OF A CITY PACK
//     The pack has every road in pieces, each with a width and lanes of its own.
//     Here the pieces are told what they run on into, and the edges of their
//     lanes are led from one to the next: straight on where nothing changes,
//     apart and together over some thirty metres where a lane begins or ends,
//     round the nose where the two directions part. Paint, wheel tracks and
//     traffic all go by the same edges.
// ============================================================================
struct TownHatch {
  vec2 from, to;
  int start, end, width;
  float gap(float x) const { return width * .1f * (end > start ? sat((x - start) / (end - start)) : 1); }
};
struct TownLine {
  const TownHatch *hatch = nullptr;
  // The stations: metres along the road, its middle there, and to the right of it. Distances from the middle count along n.
  std::vector<float> s;
  std::vector<vec3> c, n;
  // For each direction, all to the right of p: the edges between its lanes from the inner one outwards, one more than lanes, and the way each lane is driven.
  std::vector<std::vector<float>> cut[2], way[2];
  std::vector<float> nose;  // kerb side of a turn bay beside a raised median
  std::vector<std::pair<float, float>> refuge;
  bool island(float x) const {
    for (auto q : refuge) if (x >= q.first && x <= q.second) return true;
    return false;
  }
  std::vector<float> rim[2];  // the lines along the kerbs: right of p, left of p
  std::vector<float> ride[2];  // bicycle lane widths, without the buffer
  std::vector<float> buffer[2];
  float separation(int side, size_t k) const { return buffer[side].empty() ? 0 : buffer[side][k]; }
  bool on[2] = {false, false};  // at its ends the paint runs on into the next road
  // At each end, which sides continue past a minor junction.
  unsigned char bus[2] = {}, cycle[2] = {}, access[2] = {};
  float half[2] = {0, 0};       // of its width there: decks meet without a step
  float bare[2] = {0, 0};       // where it does so over a side street: metres without paint
  // A stop line parallel to the crossing, or square to the road where
  // there is no crossing. n points back up the approach.
  struct Stop {
    vec3 p, n;
    float back = 0;  // from this end along the middle of the road
    const Town::Ramp *walk = nullptr;
    float box = 0;   // space between the car stop and the bicycle stop
    float distance(vec3 q) const { return dot(q - p, n); }
  } stop[2];
  float crossover[2] = {};  // metres from the junction to a ladder on the through road
  float len() const { return s.back(); }
  // What it runs on into at the end of a direction: road * 2 + direction, or -1; lane i goes on as lane i + shift.
  int next[2] = {-1, -1}, shift[2] = {0, 0};
  float at(const std::vector<float> &v, float x) const {
    const size_t k = seg(x);
    return lerp(v[k - 1], v[k], sat((x - s[k - 1]) / std::max(1e-4f, s[k] - s[k - 1])));
  }
  size_t seg(float x) const { return std::min(s.size() - 1, (size_t)std::max<ptrdiff_t>(1, std::upper_bound(s.begin(), s.end(), x) - s.begin())); }
  vec3 point(float x, float off, vec3 *side = nullptr) const {
    const size_t k = seg(x);
    const float t = sat((x - s[k - 1]) / std::max(1e-4f, s[k] - s[k - 1]));
    const vec3 r = lerp(n[k - 1], n[k], t);
    if (side) *side = norm(r);
    return lerp(c[k - 1], c[k], t) + r * off;
  }
};

struct TownBusRow {
  vec2 from, to;
  const char *lanes;
  struct Run {
    short start, end, period;
  } curb[16], median[16];
};
static const TownBusRow londonBus[] = {
    {},
#include "london_transit.inc"
};

struct TownCrossride {
  vec2 mid;
  int angle, offset, style;
};
#include "london_crossrides.inc"

struct TownLines {
  Town &T;
  static constexpr float OPEN = 34;  // metres in which a lane begins or ends
  struct Half {                      // one direction of a road, seen by those who drive it
    int n = 0;                       // lanes
    float L = 0, bar = 0;
    int next = -1, prev = -1, k = 0;  // what follows, what comes before; lane i goes on as lane i + k
    bool plain = false;               // to what follows: nothing else meets there
    bool say = true;                  // long enough, or bent, so that the lanes go by its own middle: see say()
    std::vector<std::vector<vec3>> to[2];  // for its start and its end, by edge: the curve that leads there from the road before, or on
    std::vector<vec3> rim[2];
    bool known(int e, int j) const { return j < (int)to[e].size() && !to[e][j].empty(); }
  };
  std::vector<Half> half;
  std::vector<std::vector<std::pair<int, int>>> ends;  // by node: road and which end of it
  std::vector<std::array<vec3, 2>> across;             // by road and end: to the right of the road where it meets the next, the same for both
  std::set<std::array<float, 4>> ladders;              // endpoints of through crossings to stripe

  const TownRoad &road(int h) const { return T.road[h >> 1]; }
  float gap(int h) const { return road(h).back ? fabsf(road(h).mid) * .5f : 0; }
  float base(int h, int j) const {  // edge j as if the road were alone, to the right of its middle as he drives
    const TownRoad &r = road(h);
    const int n = half[h].n;
    return !r.back ? r.skew(false) + r.laneW(n) * (j - n * .5f) : r.skew(h & 1) + (j ? r.lane(j - 1, n) + r.laneW(n) * .5f : gap(h));
  }
  static float length(const TownRoad &r) {
    float L = 0;
    for (size_t i = 1; i < r.p.size(); i++) L += len(flat(r.p[i] - r.p[i - 1]));
    return L;
  }
  static vec3 spot(const TownRoad &r, float s) {
    for (size_t i = 1; i < r.p.size(); i++) {
      const float l = len(flat(r.p[i] - r.p[i - 1]));
      if (s <= l || i + 1 == r.p.size()) return flat(lerp(r.p[i - 1], r.p[i], l > 1e-4f ? sat(s / l) : 0));
      s -= l;
    }
    return flat(r.p[0]);
  }
  // On the way of h, s metres from where it starts; d: how it runs there, without the small bends.
  vec3 along(int h, float s, vec3 *d = nullptr, float reach = 6) const {
    const float L = half[h].L;
    const auto q = [&](float v) { return spot(road(h), h & 1 ? L - v : v); };
    if (d) *d = norm(q(std::min(L, s + reach)) - q(std::max(0.f, s - reach)));
    return q(s);
  }
  vec3 heading(int h, int e, float reach = 18) const {  // at its start or end
    const float L = half[h].L, a = std::min(L, reach);
    return e ? norm(along(h, L) - along(h, L - a)) : norm(along(h, a) - along(h, 0));
  }
  int node(int h, int e) const { return (h & 1) != e ? road(h).n1 : road(h).n0; }

  void match() {
    for (size_t i = 0; i < T.road.size(); i++)
      for (int d = 0; d < 2; d++) {
        Half &h = half[i * 2 + d];
        h = Half();
        h.n = d ? T.road[i].back : T.road[i].fwd;
        h.L = length(T.road[i]);
      }
    struct Pair {
      float cost;
      int a, b;
    };
    std::vector<Pair> l;
    for (size_t nd = 0; nd < ends.size(); nd++) {
      l.clear();
      const int deg = (int)ends[nd].size();
      bool round = false;  // where a road meets a roundabout it ends: what lies across the circle is another
      for (auto &x : ends[nd]) round |= T.road[x.first].ring();
      for (auto &x : ends[nd])
        for (auto &y : ends[nd]) {
          const int a = x.first * 2 + !x.second, b = y.first * 2 + y.second;  // comes in by x, leaves by y
          if (x.first == y.first || !half[a].n || !half[b].n || road(a).ring() != road(b).ring()) continue;
          if (round && (!road(a).ring() || deg > 2)) continue;
          if (road(a).tunnel() != road(b).tunnel() && !(deg == 2 && road(a).name == road(b).name && road(a).bike[a & 1].kind && road(b).bike[b & 1].kind)) continue;
          const bool part = !road(a).back != !road(b).back;  // the halves of a divided road leave the common middle at a flat angle, and only then run beside each other
          const float turn = acosf(clampf(dot(heading(a, 1, part ? 50 : 18), heading(b, 0, part ? 50 : 18)), -1, 1));
          if (turn > (part ? .7f : deg == 2 ? 2.2f : .6f)) continue;
          l.push_back({turn + (road(a).name == road(b).name ? 0 : .25f) + .1f * abs(road(a).rank - road(b).rank), a, b});
        }
      std::sort(l.begin(), l.end(), [](const Pair &a, const Pair &b) { return a.cost != b.cost ? a.cost < b.cost : a.a != b.a ? a.a < b.a : a.b < b.b; });
      for (auto &q : l)
        if (half[q.a].next < 0 && half[q.b].prev < 0) half[q.a].next = q.b, half[q.b].prev = q.a;
      for (auto &x : ends[nd]) {
        const int a = x.first * 2 + !x.second, b = half[a].n ? half[a].next : -1;
        if (b < 0) continue;
        int more = 0;  // roads there that are none of these: the two halves of a divided road count as one
        for (auto &y : ends[nd]) {
          const int in = y.first * 2 + !y.second, out = y.first * 2 + y.second;
          const bool same = y.first == a >> 1 || y.first == b >> 1 || (half[in].n && half[in].next == (a ^ 1)) || (half[out].n && half[out].prev == (b ^ 1));
          more += !same;
        }
        half[a].plain = !more && !T.node[nd].signal;
      }
    }
  }
  // A lane to turn left from is counted with its direction where nobody has measured the road: it lies in the middle.
  void middle() {
    for (auto &r : T.road)
      for (int d : {0, 1}) {
        int &n = d ? r.back : r.fwd;
        const int o = d ? r.fwd : r.back;
        if (r.left[d] != 1 || r.left[!d] || !o || n <= o || n < 2 || r.mid != 0) continue;
        n--, r.mid = 3.4f, r.left[d] = 0, r.bay[d] = true;
        r.hw = std::max(r.hw, std::max(n, o) * 3.f + 2);
      }
  }
  // A few metres of road with lanes of their own between two that agree are a flaw of the map.
  void mend() {
    for (size_t i = 0; i < T.road.size(); i++) {
      TownRoad &r = T.road[i];
      const Half &h = half[i * 2];
      if (r.dips || h.L > 30 || h.prev < 0 || h.next < 0 || !half[h.prev].plain || !h.plain) continue;
      const int a = h.prev, b = h.next;
      const TownRoad &A = road(a), &B = road(b);
      if (!A.back != !r.back || !B.back != !r.back || half[a].n != half[b].n || half[a ^ 1].n != half[b ^ 1].n) continue;
      if (r.fwd == half[a].n && r.back == half[a ^ 1].n) continue;
      if (r.bike[0].kind || r.bike[1].kind) continue;
      r.fwd = half[a].n, r.back = half[a ^ 1].n, r.mid = fabsf(A.mid) < fabsf(B.mid) ? A.mid : B.mid, r.hw = std::min(A.hw, B.hw);
      for (int d : {0, 1}) r.left[d] = r.right[d] = 0, r.bay[d] = false;
    }
  }
  // What nobody would paint: a lane that begins and ends again within a hundred metres, and a middle that closes between two lanes to turn from just to open again.
  void calm() {
    for (size_t i = 0; i < T.road.size(); i++) {
      TownRoad &r = T.road[i];
      if (r.dips) continue;  // its walls are measured for the lanes it has
      for (int d : {0, 1}) {
        Half &h = half[i * 2 + d];
        if (!h.n || h.L > 110 || h.prev < 0 || h.next < 0 || !half[h.prev].plain || !h.plain) continue;
        const int m = std::max(half[h.prev].n, half[h.next].n);
        if (h.n > m) (d ? r.back : r.fwd) = h.n = m, r.left[d] = r.right[d] = 0;
      }
    }
    const auto turns = [&](int h) { return road(h).back && road(h).fwd && road(h).mid > 2.5f; };
    for (int h = 0; h < (int)half.size(); h++) {
      if (!half[h].n || !turns(h)) continue;
      std::vector<int> gone;
      float L = 0;
      int q = half[h].next;
      while (q >= 0 && !turns(q) && road(q).back && road(q).fwd && fabsf(road(q).mid) < .1f && !road(q).dips && (L += half[q].L) < 60) gone.push_back(q), q = half[q].next;
      if (gone.empty() || q < 0 || !turns(q) || L >= 60) continue;
      // A green bicycle lane runs through the junction. There is no
      // middle turn lane beside it, even with one on both approaches.
      if (std::any_of(gone.begin(), gone.end(), [&](int g) { return road(g).bike[0].green || road(g).bike[1].green; })) continue;
      // Do not infer a turn lane at the expense of a surveyed bicycle lane.
      const float mid = std::min(road(h).mid, road(q).mid);
      if (std::any_of(gone.begin(), gone.end(), [&](int g) {
            const auto &r = road(g);
            return (r.bike[0].kind || r.bike[1].kind) && 2 * r.cars() < 2.9f * (r.fwd + r.back) + mid + .5f;
          })) continue;
      for (int g : gone) {
        TownRoad &r = T.road[g >> 1];
        r.mid = mid;
        r.hw = std::max(r.hw, std::max(r.fwd, r.back) * 3.f + r.mid * .5f + .25f);
      }
      // whose it is goes by the road it runs on from without a junction between
      const auto same = [&](int from, int to) {
        const TownRoad &a = road(from);
        TownRoad &b = T.road[to >> 1];
        for (int d : {0, 1}) b.bay[(to & 1) ^ d] = a.bay[(from & 1) ^ d];
      };
      for (int a = h; half[a].plain && a != q; a = half[a].next)
        if (half[a].next != q) same(a, half[a].next);
      for (int b = q, a = half[b].prev; a != h && half[a].plain; b = a, a = half[a].prev) same(b, a);
    }
  }
  // The map sometimes counts a bicycle lane as a car lane.
  void cycleRows() {
    for (int h = 0; h < (int)half.size(); h += 2) {
      auto &r = T.road[h >> 1];
      const auto &m = half[h];
      const int a = m.prev, b = m.next;
      if (a < 0 || b < 0 || r.ring() || r.dips || r.mid || r.hw > 6.5f || m.L > 240) continue;
      if (r.name != road(a).name || r.name != road(b).name || T.node[r.n1].signal || (r.back && T.node[r.n0].signal)) continue;
      if (r.left[0] || r.right[0] || r.left[1] || r.right[1] || r.bike[0].kind || r.bike[1].kind) continue;
      const auto &p = road(a).bike[a & 1], &q = road(b).bike[b & 1];
      if (!p.kind || p.kind != q.kind || dot(heading(a, 1), heading(b, 0)) < .88f) continue;
      if (r.fwd == 2 && r.back == 2 && half[a].n == 1 && half[b].n == 1 && half[a ^ 1].n == 1 && half[b ^ 1].n == 1) {
        const auto &x = road(a).bike[!(a & 1)], &y = road(b).bike[!(b & 1)];
        if ((x.kind == p.kind || road(a).right[!(a & 1)]) && (y.kind == p.kind || road(b).right[!(b & 1)]) && (x.kind || y.kind)) {
          r.fwd = r.back = 1;
          r.bike[0] = r.bike[1] = {std::min(p.w, q.w), p.gap, p.kind, false};
        }
      } else if (!r.back && r.fwd == 3 && half[a].n == 2 && half[b].n == 2 && r.hw < 5.f && m.L <= 180 && r.hw >= 3.35f + p.gap * .5f) r.fwd = 2;
    }
    // Extra asphalt at a side street or a ramp can be a shoulder or
    // a bicycle lane. Check through counts on both sides of the flare.
    for (int h = 0; h < (int)half.size(); h += 2) {
      auto &r = T.road[h >> 1];
      const auto &m = half[h];
      const int a = m.prev, b = m.next;
      if (a < 0 || b < 0 || r.fwd != 2 || r.back != 2 || r.dips || r.ring()) continue;
      if (r.left[0] || r.left[1] || r.right[0] || r.right[1] || T.node[r.n0].signal || T.node[r.n1].signal) continue;
      if (!r.bike[0].kind || !r.bike[1].kind || r.laneW(2) > 3 || m.L > 500) continue;
      const auto single = [&](int i) {
        const auto &q = road(i);
        return q.name == r.name && q.back && q.fwd == 1 + q.left[0] + q.right[0] && q.back == 1 + q.left[1] + q.right[1];
      };
      if (!single(a) || !single(b)) continue;
      r.fwd = r.back = 1;
      if (r.mid > 0 && m.L < 36 && !road(a).mid && !road(b).mid) r.mid = 0;
      r.hw = std::min(r.hw, std::max(road(a).hw, road(b).hw));
      r.hw = std::max(r.hw, 3.55f + fabsf(r.mid) * .5f + std::max(r.taken(0), r.taken(1)));
    }
    // A split bridge and its short approach can both have the default width.
    for (int h = 0; h < (int)half.size(); h += 2) {
      auto &r = T.road[h >> 1];
      if (!r.bridge() || r.back || r.fwd != 1 || r.hw > 2.05f || r.bike[0].kind) continue;
      for (int e : {0, 1}) {
        const int a = e ? half[h].prev : half[h].next, q = e ? half[h].next : half[h].prev;
        if (a < 0 || q < 0 || road(q).back || half[q].n != 1 || half[q].L > 45 || road(q).hw > 2.05f) continue;
        const int b = e ? half[q].next : half[q].prev;
        if (b < 0 || road(a).name != r.name || road(b).name != r.name || road(q).name != r.name) continue;
        const auto &p = road(a).bike[a & 1], &u = road(b).bike[b & 1];
        if (p.kind != 1 || u.kind != 1) continue;
        auto &approach = T.road[q >> 1];
        r.hw = approach.hw = 2.5f;
        r.bike[0] = approach.bike[0] = {std::min(p.w, u.w), 0, 1, false};
        break;
      }
    }
    // Follow the same treatment across a missed piece or a turn bay.
    for (int h = 0; h < (int)half.size(); h++) {
      const auto &m = half[h];
      auto &r = T.road[h >> 1];
      const int a = m.prev, d = h & 1;
      if (!m.n || a < 0 || r.bike[d].kind || r.ring() || r.name != road(a).name) continue;
      const auto &p = road(a).bike[a & 1];
      if (!p.kind) continue;
      int b = m.next;
      if (r.right[d] && b >= 0 && road(b).name == r.name && road(b).right[b & 1] && !road(b).bike[b & 1].kind && m.L + half[b].L < 175)
        b = half[b].next;
      const bool end = b < 0 && p.kind == 3 && r.bike[!d].kind == 3 && r.right[d] && m.n == 1;
      if (!end && (b < 0 || r.name != road(b).name || dot(heading(a, 1), heading(b, 0)) < .82f)) continue;
      const auto &q = end ? r.bike[!d] : road(b).bike[b & 1];
      if (p.kind != q.kind) continue;
      if (r.right[d]) {
        if (m.L > 145 || (p.kind != 3 && (r.right[d] != 1 || (m.n < 2 && m.L > 40)))) continue;
      } else if (r.back || m.L > 180) continue;
      const float spare = 2 * r.hw - 2.72f * (r.fwd + r.back) - fabsf(r.mid) - (r.back ? .5f : 0);
      const float w = std::min({p.w, q.w, spare / (r.back ? 2 : 1) - p.gap});
      if (w >= 1.19f) r.bike[d] = {w, p.gap, p.kind, p.green && q.green};
    }
  }
  bool reserved(int h, int i) const {
    return road(h).dedicated(h & 1, i);
  }
  // A short approach with a left bay can lose a through lane on the far side.
  void outlets() {
    for (int h = 0; h < (int)half.size(); h++) {
      auto &m = half[h];
      auto &r = T.road[h >> 1];
      const int d = h & 1, a = m.prev, b = m.next;
      if (m.n != 1 || m.L > 60 || a < 0 || b < 0 || !m.plain || !T.node[node(h, 0)].signal) continue;
      if (!r.bay[!d] || r.mid < 2.5f || half[h ^ 1].n != 2 || 2 * r.cars() - r.mid < 12.5f) continue;
      if (!r.arrows[d].empty() || r.left[d] || r.right[d] || r.dips || !r.back) continue;
      if (road(a).name != r.name || road(b).name != r.name || !*T.text(r.name)) continue;
      const auto through = [&](int x) { return half[x].n - road(x).left[x & 1] - road(x).right[x & 1]; };
      if (through(a) == 2 && through(b) == 2) (d ? r.back : r.fwd) = m.n = 2;
    }
  }
  // The turn has its own road up to the far side of a divided crossing.
  void leftBranches() {
    for (auto &turn : T.road) {
      if (turn.rank != 1 || turn.back || turn.fwd != 1 || *T.text(turn.name) || !T.node[turn.n1].signal) continue;
      const int id = (int)(&turn - T.road.data());
      const float L = half[2 * id].L;
      if (L < 60 || L > 300) continue;
      for (auto [start, end] : ends[turn.n0]) {
        const auto &r = T.road[start];
        if (end || r.rank || r.back || r.fwd < 2 || r.bike[1].kind) continue;
        int h = start * 2;
        if (!T.node[r.n1].signal) h = half[h].next;
        if (h < 0 || (h & 1) || !T.node[road(h).n1].signal || road(h).back || road(h).rank) continue;
        auto &last = T.road[h >> 1];
        const vec3 u = heading(h, 1), v = flat(turn.p.back() - last.p.back());
        if (u.x * v.z - u.z * v.x > -6 || len(v) > 42) continue;
        if (std::none_of(ends[last.n1].begin(), ends[last.n1].end(), [&](auto q) { return node(2 * q.first + q.second, 1) == turn.n1; })) continue;
        for (int i : {start, h >> 1}) T.road[i].leftBranch = id;
        turn.channel = turn.yellow = true;
        turn.arrows[0] = "L";
        if (last.left[0] == 1 && last.fwd > 2) half[h].n = --last.fwd;
        last.left[0] = 0;
        last.arrows[0].assign(last.fwd, 'T');
        if (last.right[0]) last.arrows[0].back() = 'R';
        break;
      }
    }
  }
  void rapidTransit() {
    if (T.file != "london-on") return;
    for (size_t k = 1; k < sizeof(londonBus) / sizeof(*londonBus); k++) {
      const auto &q = londonBus[k];
      for (int id : T.roadsIn[(size_t)T.iz(q.from.y) * T.nx + T.ix(q.from.x)]) {
        auto &r = T.road[id];
        for (int d : {0, 1}) {
          const int h = id * 2 + d;
          if (!half[h].n) continue;
          const vec3 a = along(h, 0), b = along(h, half[h].L);
          if (len(vec2{a.x, a.z} - q.from) > 2 || len(vec2{b.x, b.z} - q.to) > 2) continue;
          std::string row(q.lanes);
          const int n = (int)row.size(), other = d ? r.fwd : r.back;
          if (2 * r.cars() - fabsf(r.mid) < (n + other) * 2.8f) continue;
          if (row.front() == 'M') r.medianBus = true, row.front() = 'B';
          half[h].n = (d ? r.back : r.fwd) = n;
          r.transit[d] = (uint16_t)k;
          r.arrows[d] = row;
          if (row.front() == 'B') r.left[d] = 0;
          if (row.back() == 'B' || row.back() == 'R') r.right[d] = row.back() == 'R';
        }
      }
    }
  }
  // The survey skips very short pieces. Both neighbours must agree.
  void busRows() {
    for (int h = 0; h < (int)half.size(); h++) {
      const auto &m = half[h];
      const int a = m.prev, b = m.next;
      if (m.n < 2 || m.L >= 13 || a < 0 || b < 0 || T.node[node(h, 0)].signal || T.node[node(h, 1)].signal) continue;
      const auto &r = road(h);
      if (r.name != road(a).name || r.name != road(b).name || !r.arrows[h & 1].empty()) continue;
      const bool right = reserved(a, half[a].n - 1) && reserved(b, half[b].n - 1);
      const bool left = !r.back && m.n >= 3 && reserved(a, 0) && reserved(b, 0);
      if (!left && !right) continue;
      auto &row = T.road[h >> 1].arrows[h & 1];
      row.assign(m.n, 'T');
      if (right) row.back() = 'B';
      if (left) row.front() = 'B';
    }
  }
  // A left turn across two carriageways still needs its lane between the signals.
  void betweenSignals() {
    for (int h = 0; h < (int)half.size(); h += 2) {
      Half &m = half[h];
      const int a = m.prev, b = m.next;
      auto &r = T.road[h >> 1];
      if (!m.n || r.back || m.L > 26 || a < 0 || b < 0 || r.ring() || !T.node[r.n0].signal || !T.node[r.n1].signal) continue;
      const auto &before = road(a);
      const int d = a & 1, l = before.left[d] + (before.bay[d] && before.mid > 2.5f);
      if (!l || l > 2 || half[a].L < 30 || r.bike[1].kind || r.right[0]) continue;
      if (T.bars(a, h) || before.arrows[d].find('B') != std::string::npos || r.arrows[0].find('B') != std::string::npos) continue;
      const vec3 u = heading(a, 1);
      const auto left = [&](int from) {
        for (auto q : ends[node(from, 1)]) {
          const int to = 2 * q.first + q.second;
          if (q.first == from >> 1 || !half[to].n || T.bars(from, to)) continue;
          const vec3 v = heading(to, 0);
          if (u.x * v.z - u.z * v.x < -.6f) return true;
        }
        return false;
      };
      if (left(a) || !left(h)) continue;
      const int through = half[a].n - before.left[d] - before.right[d];
      if (through < 1 || through > 3 || through + l <= m.n) continue;
      m.n = r.fwd = through + l;
      r.left[0] = l;
      r.hw = std::max(r.hw, 1.5f * m.n + r.taken(0) * .5f);
    }
  }
  // Which lane of the wider one goes on as the first of the other: as the map says, else those that lie most nearly ahead.
  int pick(int a, int b) const {
    const int na = half[a].n, nb = half[b].n, big = na > nb ? a : b, few = std::min(na, nb), more = abs(na - nb);
    if (!more) return 0;
    if (nb == na + 1 && road(b).turnAcrossBus(b & 1) && reserved(a, na - 1)) return 0;
    if (na > nb && T.node[node(a, 1)].signal) {
      const int d = a & 1, l = road(a).left[d];
      if (l && road(b).left[b & 1] == l && half[b].L <= 26 && T.node[node(b, 1)].signal) return 0;
      if (l && road(a).right[d] && more >= l) return -l;
    }
    if (!T.node[node(a, 1)].signal) {
      if (reserved(a, na - 1) && reserved(b, nb - 1)) return nb - na;
      if (reserved(a, 0) && reserved(b, 0)) return 0;
      // Keep a continuing right turn and its bicycle lane together.
      if (half[a].plain && rightBay(b) && carriesTurn(a, b)) return nb - na;
    }
    const TownRoad &r = road(big);
    if (!r.back && r.bike[0].kind && !r.right[0] && !r.left[0] && half[big].L < 30) {
      const int to = half[big].next;
      if (to >= 0 && half[to].n == half[big].n && road(to).left[to & 1]) return nb - na;
    }
    int k = 0;
    if (const int l = r.left[a & 1]; na > nb && big == a && l && road(b).left[b & 1] >= l && !T.node[node(a, 1)].signal)
      k = 0;  // the lane to turn left from goes on up to the crossing, so it is one on the right that ends
    else if (const int l = r.left[big & 1], q = r.right[big & 1]; l + q > 0 && l <= more)
      k = std::max(l, more - q);
    else if (nb > na && road(a).back && !road(b).back && road(a).mid > 2.5f)
      k = 1;  // the lane in the middle, now with its own direction
    else if (!road(a).back == !road(b).back) {
      const vec3 m = norm(heading(a, 1) + heading(b, 0)), n{-m.z, 0, m.x};
      const vec3 o = along(a, half[a].L);
      const float u = dot(along(a, std::max(0.f, half[a].L - 25)) - o, n), v = dot(along(b, std::min(half[b].L, 25.f)) - o, n);
      float best = 1e9f;
      for (int q = 0; q <= more; q++) {
        const float x = u + (base(a, na > nb ? q : 0) + base(a, (na > nb ? q : 0) + few)) * .5f, y = v + (base(b, na > nb ? 0 : q) + base(b, (na > nb ? 0 : q) + few)) * .5f;
        if (fabsf(x - y) < best - .3f) best = fabsf(x - y), k = q;
      }
    }
    return na > nb ? -k : k;
  }
  static std::vector<vec3> curve(vec3 a, vec3 u, vec3 b, vec3 v) {
    std::vector<vec3> o;
    const float L = len(b - a);
    const int m = std::max(6, (int)(L / 3));
    for (int i = 0; i <= m; i++) {
      const float t = (float)i / m, t2 = t * t, t3 = t2 * t;
      o.push_back(a * (2 * t3 - 3 * t2 + 1) + u * (L * (t3 - 2 * t2 + t)) + b * (3 * t2 - 2 * t3) + v * (L * (t3 - t2)));
    }
    return o;
  }
  // How far from where a runs into b its own edges hold: they are led on from there.
  float hold(int h, int a, int b) const {
    const bool first = h == a, plain = half[a].plain;
    const int o = first ? b : a, nd = node(a, 1);
    const int n = half[h].n, m = half[o].n;
    const float g = gap(h), q = gap(o), far_ = road(h).rank < 2 ? 1.8f : 1;
    float d;
    if (!road(h).back != !road(o).back)  // the two directions part
      d = road(h).back ? 10 : 45;
    else if (n == m && fabsf(g - q) < .3f)
      d = plain ? 20 : 30;
    else if (fabsf(g - q) >= .3f && (!plain || (g > q ? road(h).mid : road(o).mid) < 0))  // the lane to turn from is there up to the junction, a kerb up to its end
      d = g > q ? 8 : 40;
    else
      d = !plain ? 25 : n > m || (n == m && g > q) ? 35 : 10;
    if (T.node[nd].signal && road(h).back == road(o).back) d = std::max(d, 14.f);
    d *= far_;
    if (!road(h).back == !road(o).back && acosf(clampf(dot(heading(a, 1), heading(b, 0)), -1, 1)) > .6f) d = std::min(d, 7.f);  // round a corner, not across it
    const bool other = first ? half[h].prev >= 0 : half[h].next >= 0;
    return std::min(d, half[h].L * (other ? .5f : .8f));
  }
  // Too short to have a say in where its lanes run, unless the street swings aside there: a curve from one neighbour with a say to the other would lead over the kerb.
  bool shortOne(int h) const { return !half[h].say; }
  void say() {
    const auto off = [&](int h) {
      int a = h, b = h;
      for (int n = 0; n < 9 && (a == h || !half[a].say); n++) a = half[a].prev;
      for (int n = 0; n < 9 && (b == h || !half[b].say); n++) b = half[b].next;
      if (!half[a].say || !half[b].say) return 0.f;
      const vec3 m = along(h, half[h].L * .5f);
      const auto c = curve(along(a, half[a].L - std::min(20.f, half[a].L * .5f)), heading(a, 1), along(b, std::min(20.f, half[b].L * .5f)), heading(b, 0));
      float d = 1e9f;
      for (size_t i = 1; i < c.size(); i++) {
        const vec3 u = flat(c[i] - c[i - 1]), w = flat(m - c[i - 1]);
        d = std::min(d, len(w - u * clampf(dot(w, u) / std::max(1e-4f, dot(u, u)), 0, 1)));
      }
      return d;
    };
    for (int i = 0; i < (int)half.size(); i++) {
      auto &h = half[i];
      h.say = h.L >= 36 || h.prev < 0 || h.next < 0 || (h.L >= 15 && (road(i).mid < -1 || reserved(i, 0) || reserved(i, h.n - 1) || road(i).bike[0].kind || road(i).bike[1].kind));
    }
    for (int h = 0; h < (int)half.size(); h++) {
      if (half[h].say) continue;
      int worst = h;
      float d = off(h);
      for (int q = half[h].next, n = 0; n < 9 && q != h && !half[q].say; q = half[q].next, n++)
        if (const float e = off(q); e > d + .01f) d = e, worst = q;
      // A short fork begins in the middle of the undivided road.
      if (!road(worst).back && road(worst).bike[0].kind && half[worst].L < 20 &&
          (road(half[worst].prev).back || road(half[worst].next).back)) continue;
      if (d > 1.5f) half[worst].say = half[worst ^ 1].say = true;
    }
  }
  void lead() {
    say();
    for (auto &h : half)
      for (auto &q : h.to) q.assign(h.n + 1, {});
    for (int k = 0; k < 2 * (int)half.size(); k++) {  // the long ones first; then what begins on a short one
      const int a = k % (int)half.size();
      if (!half[a].n || half[a].next < 0 || shortOne(a) != (k >= (int)half.size())) continue;
      const int next = half[a].next;
      // A short two way link across a divided road can pinch the bus lane to a point.
      if (T.node[node(a, 1)].signal && !reserved(next, half[next].n - 1) &&
          (road(a).turnAcrossBus(a & 1) || (!road(a).back && reserved(a, half[a].n - 1) && road(next).back && half[next].L < 26))) continue;
      for (int j = 0; j <= half[a].n; j++) {
        if (half[a].known(1, j)) continue;
        // this edge from here to the next road that is long enough to have a say
        std::vector<std::pair<int, int>> way{{a, j}};
        int h = a, e = j;
        bool ok = true;
        float turned = 0;
        do {
          const int b = half[h].next, k = half[h].k;
          const int lo = std::max(0, k), hi = lo + std::min(half[h].n, half[b].n);
          e += k;
          if (!road(h).back == !road(b).back) turned += acosf(clampf(dot(heading(h, 1), heading(b, 0)), -1, 1));
          if (e < lo || e > hi || b == a) {
            ok = false;
            break;
          }
          h = b;
          way.push_back({h, e});
        } while (shortOne(h) && way.size() < 9);
        size_t stop = way.size();
        if (!ok || turned > 2.2f || (way.size() > 2 && turned > .7f) || way.size() > 8) {  // it ends on the way: as far as the first short one then, or not at all
          if (way.size() < 2) continue;
          stop = 2;
        }
        const int b = way[stop - 1].first, l = way[stop - 1].second, a2 = way[stop - 2].first;
        const float D = hold(a, a, way[1].first), E = hold(b, a2, b);
        vec3 u, v;
        const vec3 p = along(a, half[a].L - D, &u), q = along(b, E, &v);
        const auto c = curve(p + vec3{-u.z, 0, u.x} * base(a, j), u, q + vec3{-v.z, 0, v.x} * base(b, l), v);
        half[a].to[1][j] = c;
        for (size_t i = 1; i < stop; i++) {
          half[way[i].first].to[0][way[i].second] = c;
          if (i + 1 < stop) half[way[i].first].to[1][way[i].second] = c;
        }
      }
    }
  }
  // By road and end: the metres in which it gets as wide, or as narrow, as what it runs on into. As grows() in tools/city_roads.py lays the asphalt.
  std::vector<std::array<float, 2>> grow;
  void grows() {
    grow.assign(T.road.size(), {0, 0});
    for (size_t n = 0; n < ends.size(); n++) {
      if (ends[n].size() != 2 || T.node[n].signal || ends[n][0].first == ends[n][1].first) continue;
      auto a = ends[n][0], b = ends[n][1];
      if (T.road[a.first].hw > T.road[b.first].hw) std::swap(a, b);
      const TownRoad &A = T.road[a.first], &B = T.road[b.first];
      if (B.hw - A.hw < .3f || !A.back != !B.back || A.bridge() || B.bridge() || A.tunnel() || B.tunnel() || A.ring() || B.ring() || A.dips || B.dips) continue;
      const auto &c = half[b.first * 2].L < 30 && half[a.first * 2].L > 30 ? a : b;
      grow[c.first][c.second] = OPEN * (B.rank < 2 ? 1.8f : 1);
    }
    for (size_t i = 0; i < grow.size(); i++) {
      auto &g = grow[i];
      const float most = half[i * 2].L * (g[0] > 0 && g[1] > 0 ? .48f : .9f);
      for (float &m : g) m = std::min(m, most);
    }
  }
  // Rims: the lines along the kerbs go by the kerbs, whatever the lanes do.
  void rims() {
    for (int a = 0; a < (int)half.size(); a++) {
      const int b = half[a].n ? half[a].next : -1;
      if (b < 0) continue;
      float D = std::min(25.f, half[a].L * .5f), E = std::min(25.f, half[b].L * .5f);
      if (const float m = grow[a >> 1][!(a & 1)], q = grow[b >> 1][b & 1]; m > 0 || q > 0) D = m > 0 ? m : .5f, E = q > 0 ? q : .5f;  // as the asphalt does
      vec3 u, v;
      const vec3 p = along(a, half[a].L - D, &u), q = along(b, E, &v);
      half[a].rim[1] = half[b].rim[0] = curve(p + vec3{-u.z, 0, u.x} * verge(a), u, q + vec3{-v.z, 0, v.x} * verge(b), v);
      // the lane in the middle runs on as the first of this half: from the yellow line on its far side
      if (road(a).back && !road(b).back && road(a).mid > 2.5f && half[a].k > 0) {
        const float d = hold(a, a, b), e = hold(b, a, b);
        const vec3 p = along(a, half[a].L - d, &u), q = along(b, e, &v);
        half[b].to[0][half[a].k - 1] = curve(p - vec3{-u.z, 0, u.x} * gap(a), u, q + vec3{-v.z, 0, v.x} * base(b, half[a].k - 1), v);
      }
    }
  }
  // Where that curve crosses the line through c along n, nearest to `usual`.
  static bool meet(const std::vector<vec3> &q, vec3 c, vec3 n, float usual, float &off) {
    const vec3 d{n.z, 0, -n.x};
    float best = 12;
    for (size_t i = 1; i < q.size(); i++) {
      const float s = dot(flat(q[i - 1] - c), d), t = dot(flat(q[i] - c), d);
      if ((s > .02f && t > .02f) || (s < -.02f && t < -.02f)) continue;
      const vec3 x = lerp(q[i - 1], q[i], fabsf(s - t) > 1e-5f ? sat(s / (s - t)) : 0);
      const float o = dot(flat(x - c), n) / dot(n, n);
      if (fabsf(o - usual) < best) best = fabsf(o - usual), off = o;
    }
    return best < 12;
  }
  float verge(int h) const {  // the line right of the outermost lane: along the edge of the asphalt, or of the bicycle lane
    const TownRoad &r = road(h);
    return r.hw - (r.bike[h & 1].kind ? r.taken(h & 1) : .5f);
  }
  float room(int h, int side) const {  // from the outermost lane to the line along the kerb; side 0: his left, of a one way road
    const TownRoad &r = road(h);
    const float w = side ? verge(h) - base(h, half[h].n) : base(h, 0) + (r.yellow && !r.bike[1].kind ? r.hw - .25f : verge(h ^ 1));
    return std::max(.02f, w);
  }
  // On a through road a lone marked walk is often a pedestrian
  // crossover. The pack also uses two lines for unspecified markings.
  // On quiet streets look for studs or a crossing set well back from
  // the junction. Narrow streets usually keep two lines closer in.
  bool loneWalk(const Town::Ramp &q, const TownRoad &r, int nd, float back) const {
    if (r.rank > 2 && r.fwd + r.back == 2 && !r.core() && !(q.flags & 2) && back < (r.hw < 4.5f ? 12 : 9)) return false;
    const vec3 p = T.node[nd].p;
    const vec2 u = norm(q.b - q.a);
    // Keep pairs and the lines round the corners of a four-way junction.
    for (const auto &w : T.rampsAt(p.x, p.z)) {
      if (!(w.flags & 1) || len((w.a + w.b) * .5f - vec2{p.x, p.z}) > 20) continue;
      if (len(w.a - q.a) < .01f && len(w.b - q.b) < .01f) continue;
      if (fabsf(dot(u, norm(w.b - w.a))) > .8f || (ends[nd].size() > 3 && back < 11)) return false;
    }
    return true;
  }
  void crossings(size_t id, TownLine &l) {
    const auto &r = T.road[id];
    if (r.atop || r.tunnel() || T.uncrossed(r, l.len())) return;
    const Town::Ramp *walk[2] = {};
    for (int e : {0, 1}) {
      const int nd = e ? r.n1 : r.n0;
      const auto &node = T.node[nd];
      if (node.p.y > .3f) continue;
      // A plaza or campus entrance need not be a road on the map.
      const float measured = half[2 * id + !e].bar;
      if (!node.signal && r.halt(e) && measured > 0 && measured < l.len() - 2) {
        const float x = e ? l.len() - measured : measured;
        const vec3 d = norm(flat(l.point(x + 1, 0) - l.point(x - 1, 0)));
        l.stop[e] = {l.point(x, 0), e ? -d : d, measured};
        continue;
      }
      if (ends[nd].size() < 3) continue;
      // At a pedestrian crossover the side street stops. Both directions
      // on the through road yield at the same ladder, without a stop bar.
      const bool yield = !node.signal && !r.halt(e);
      if (yield) {
        const int next = l.next[!e];
        if (!r.back || next < 0 || !road(next).back || road(next).halt(next & 1) || r.rank > 4 ||
            std::none_of(ends[nd].begin(), ends[nd].end(), [&](auto a) { return T.road[a.first].halt(a.second); })) continue;
      }
      float radius = 0;
      for (auto [id, end] : ends[nd]) radius = std::max(radius, T.road[id].hw);
      // The last piece of an approach may start just before the bar
      // where the lane count changes. Only trust a mapped crossing
      // there, with a straight continuation behind it.
      const bool shortArm = l.len() < radius + 10;
      if (shortArm) {
        const int prev = half[2 * id + !e].prev;
        if (!node.signal || prev < 0 || !half[prev].plain || l.len() < radius + 4) continue;
      }
      // Follow this arm to the crossing, even if the two streets meet at a
      // sharp angle or their centre lines meet well inside a wide junction.
      const float guess = radius + 2.6f;
      float limit = node.signal ? guess + 18 : yield ? 20 : radius + 14;
      const vec3 mid = l.point(e ? l.len() - guess : guess, 0);
      const vec3 mouth = e ? l.c.back() : l.c.front(), out = norm(flat(mid - mouth));
      // An acute corner sets the crossing well back, even on a narrow
      // road. Allow for the flare before the two kerbs meet.
      if (node.signal && ends[nd].size() >= 4)
        for (auto [id, end] : ends[nd]) {
          const auto &p = T.road[id].p;
          if (p.size() < 2) continue;
          const float turn = dot(out, norm(flat(p[end ? p.size() - 2 : 1] - mouth)));
          if (turn > .55f && turn < .95f) {
            limit += 7;
            break;
          }
        }
      const bool split = node.signal && dot(mouth - vec3{node.group.x, 0, node.group.y}, out) > 5;
      float best = 1e9f;
      for (const auto &q : T.rampsAt(mid.x, mid.z)) {
        if (yield && !(q.flags & 1)) continue;
        if (!node.signal && r.rank > 4 && !(q.flags & 1)) continue;
        const vec3 a{q.a.x, 0, q.a.y}, b{q.b.x, 0, q.b.y}, u = norm(b - a);
        vec3 n{-u.z, 0, u.x};
        for (size_t k = 1; k < l.s.size(); k++) {
          const size_t i = e ? l.s.size() - k : k - 1, j = e ? i - 1 : i + 1;
          const float from = e ? l.len() - l.s[i] : l.s[i];
          if (from > limit) break;
          const vec3 d = norm(flat(l.c[j] - l.c[i]));
          if (dot(n, d) < 0) n = -n;
          const float cos_ = dot(n, d);
          if (cos_ < .5f) continue;
          const float s = dot(a - l.c[i], n) / cos_, at = from + s;
          if (s < 0 || s > fabsf(l.s[j] - l.s[i]) || at < (split ? 0.f : 1.f) || at > limit) continue;
          if (shortArm && (!(q.flags & 1) || at < radius * .7f)) continue;
          if (!node.signal && at < radius * .55f) continue;
          const vec3 p = l.c[i] + d * s;
          if (l.point(e ? l.len() - at : at, 0).y > .6f || dot(p - a, u) < -1 || dot(p - b, u) > 1) continue;
          // On a flared approach the sidewalk can be well behind the
          // nominal corner. A distant walk must span both sides of this
          // road and leave room for the lane behind the stop line.
          if (!node.signal && !yield && at > radius + 8 &&
              (cos_ < .8f || std::min(dot(p - a, u), dot(b - p, u)) < r.hw * .7f || at + 8 > l.len())) continue;
          if (yield) {
            if (cos_ > .8f && dot(p - a, u) > 2 && dot(b - p, u) > 2 &&
                (!(q.flags & 4) || loneWalk(q, r, nd, at))) {
              l.crossover[e] = at;
              walk[e] = &q;
            }
            continue;
          }
          const float score = fabsf(at - guess) + 6 * (1 - cos_);
          const float back = at + 2.15f / cos_;
          if (score >= best || back > l.len() + (shortArm ? 2.15f : 1.f)) continue;
          l.stop[e] = {p + n * 2.15f, n, back, &q};
          best = score;
        }
      }
      if (yield || shortArm) continue;
      // Where two bicycle routes meet at the head of a green passage
      // through a double junction, riders queue in front of the cars.
      auto &stop = l.stop[e];
      if (stop.walk && (stop.walk->flags & 1) && node.signal && r.bike[!e].kind &&
          r.back && !r.high() && dot(out, stop.n) > .85f && stop.back + 14 < l.len()) {
        bool green = false, turn = false;
        for (auto [id, end] : ends[nd]) {
          const auto &w = T.road[id];
          if (w.bike[0].green && w.bike[1].green && T.uncrossed(w, half[2 * id].L)) green = true;
          if (w.name != r.name && w.bike[!end].kind) turn = true;
        }
        if (green && turn) {
          stop.box = 4;
          stop.p = stop.p + stop.n * stop.box;
          stop.back += stop.box / dot(out, stop.n);
        }
      }
      // At a stop sign on a collector or larger road there is usually
      // a bar even without a marked walk. Keep it off quiet side streets.
      if (!node.signal && r.rank <= 4 && !l.stop[e].back) {
        const float back = radius + 4.2f, x = e ? l.len() - back : back;
        const vec3 d = norm(flat(l.point(x + 1, 0) - l.point(x - 1, 0)));
        l.stop[e] = {l.point(x, 0), e ? -d : d, back};
      }
      // Where a turn lane splits off first, a crossing can lie just
      // inside this node. Stop before the split without adding another.
      if (!split || l.stop[e].back) continue;
      bool slip = false;
      for (auto [id, end] : ends[nd]) {
        const TownRoad &w = T.road[id];
        if (!w.back && w.fwd == 1 && !*T.text(w.name)) slip = true;
      }
      for (const auto &q : T.rampsAt(mouth.x, mouth.z)) {
        const vec3 a{q.a.x, 0, q.a.y}, b{q.b.x, 0, q.b.y}, u = norm(b - a), n{-u.z, 0, u.x};
        if (fabsf(dot(n, out)) < .75f) continue;
        const float d = dot(mouth - a, n) / dot(n, out);
        const vec3 p = mouth - out * d;
        if (d >= 0 && d < (slip ? 20.f : 2.f) && dot(p - a, u) >= 0 && dot(p - b, u) <= 0) {
          l.stop[e] = {mouth + out * 2.15f, out, 2.15f};
          break;
        }
      }
    }
    // A side street just before the lights can see the ladder at
    // the lights. The stop bar there takes priority over yield teeth.
    for (int e : {0, 1})
      if (l.crossover[e] && l.stop[!e].walk && l.len() - l.crossover[e] < l.stop[!e].back + 7)
        l.crossover[e] = 0;
    // Two nearby side streets can find the same crossing between them.
    if (l.crossover[0] && l.crossover[1] && fabsf(l.crossover[0] + l.crossover[1] - l.len()) < .5f)
      l.crossover[l.crossover[0] < l.crossover[1] ? 1 : 0] = 0;
    for (int e : {0, 1})
      if (l.crossover[e] && (walk[e]->flags & 4)) {
        const auto &q = *walk[e];
        ladders.insert({q.a.x, q.a.y, q.b.x, q.b.y});
      }
  }
  void continuations(int id, TownLine &l) const {
    const TownRoad &r = T.road[id];
    for (int e : {0, 1}) {
      const int nd = e ? r.n1 : r.n0;
      if (T.node[nd].signal || r.halt(e) || l.stop[e].back || r.ring()) continue;
      for (int side : {0, 1}) {
        const int d = side && r.back, h = 2 * id + d;
        const bool along = e != d;
        const int b = along ? half[h].next : half[h].prev;
        if (b < 0 || road(b).halt(along == bool(b & 1)) || road(b).ring()) continue;
        const TownRoad &w = road(b);
        if (ends[nd].size() > 2 && ((w.name != r.name && r.rank != w.rank) || dot(heading(h, along), heading(b, !along)) < .85f)) continue;
        const bool left = side && !r.back;
        if (left && w.back) continue;
        const int bit = 1 << side;
        if (r.bike[side].kind && w.bike[left ? 1 : b & 1].kind) l.cycle[e] |= bit;
        if (reserved(h, left ? 0 : half[h].n - 1 - r.turnAcrossBus(d)) &&
            reserved(b, left ? 0 : half[b].n - 1 - w.turnAcrossBus(b & 1))) l.bus[e] |= bit;
        if (!((l.cycle[e] | l.bus[e]) & bit)) continue;
        const vec3 u = heading(id * 2, e);
        for (auto [j, end] : ends[nd]) {
          if (j == id || j == b >> 1) continue;
          const vec3 v = heading(j * 2, end) * (end ? -1.f : 1.f);
          if (dot(vec3{-u.z, 0, u.x}, v) * (side ? -1 : 1) > .35f) l.access[e] |= bit;
        }
      }
    }
  }
  // The inner rail of a walk across a side street must clear the bus lane.
  void sideWalk(Town::Ramp &q) const {
    if (q.flags != 5) return;
    const vec2 p = (q.a + q.b) * .5f, u = norm(q.b - q.a);
    float shift = 0;
    for (int id : T.roadsIn[(size_t)T.iz(p.y) * T.nx + T.ix(p.x)]) {
      const auto &r = T.road[id];
      if (!r.line) continue;
      const auto &l = *r.line;
      for (int e : {0, 1}) {
        if (!(l.bus[e] & l.access[e])) continue;
        const vec3 c = e ? l.c.back() : l.c.front();
        const vec2 d = p - vec2{c.x, c.z};
        if (fabsf(dot(d, u)) > 4) continue;
        const vec3 n = e ? l.n.back() : l.n.front();
        const vec2 v = norm(vec2{n.x, n.z});
        if (fabsf(dot(v, u)) > .25f) continue;
        const float a = dot(d, v), step = r.hw + 1.55f - fabsf(a);
        if (step <= fabsf(shift) || step > 2.8f || !(l.bus[e] & l.access[e] & (1 << (a < 0)))) continue;
        shift = dot(d, vec2{-u.y, u.x}) < 0 ? -step : step;
      }
    }
    if (shift) {
      const vec2 delta = vec2{-u.y, u.x} * shift;
      q.a = q.a + delta, q.b = q.b + delta;
    }
  }
  // Follow the asphalt taper from city_roads.half. The outer car
  // lane may start or merge well beyond the end of that taper.
  void bicycle(int id, int side, TownLine &l) const {
    const auto &r = T.road[id];
    const auto &bike = r.bike[side];
    const int d = side && r.back, h = 2 * id + d;
    const float sg = side ? -1.f : 1.f, L = l.len();
    auto &width = l.ride[side];
    auto &rim = l.rim[side];
    width.assign(l.s.size(), bike.w);
    if (bike.gap) l.buffer[side].assign(l.s.size(), bike.gap);
    if (L < .01f) return;
    float growEnd[2] = {};
    for (int e : {0, 1}) {
      const int b = e != d ? half[h].next : half[h].prev;
      const int f = (b & 1) ^ (e == d);
      const bool join = l.cycle[e] & (1 << side);
      const bool split = b >= 0 && !r.back != !road(b).back;
      float gap = bike.gap, curb = r.hw, w = bike.w, reach = std::min(20.f, L * .5f);
      if (b >= 0) {
        const auto &next = road(b);
        if (join) {
          const auto &other = next.bike[side && !r.back ? 1 : b & 1];
          w = (w + other.w) * .5f;
          gap = std::min(gap, other.gap);
          if (!split) curb = std::min((r.hw + next.hw) * .5f, std::min(r.hw, next.hw) + .55f);
        }
        if (grow[id][e] > 0) growEnd[e] = next.hw - r.hw, curb = r.hw;
        else if (grow[b >> 1][f] > 0) curb = r.hw;
      }
      for (size_t k = 0; k < l.s.size(); k++) {
        const float x = e ? L - l.s[k] : l.s[k];
        if (x > L * .5f) continue;
        const float t = smooth(0, std::min(14.f, L * .5f), x);
        width[k] = lerp(w, bike.w, t);
        if (bike.gap) l.buffer[side][k] = lerp(gap, bike.gap, t);
        if (split) continue;
        const float paved = lerp(curb, r.hw, smooth(0, reach, x));
        rim[k] = sg * (paved - width[k] - l.separation(side, k));
      }
    }
    for (int e : {0, 1})
      if (growEnd[e])
        for (size_t k = 0; k < l.s.size(); k++)
          rim[k] += sg * growEnd[e] * (1 - smooth(0, grow[id][e], e ? L - l.s[k] : l.s[k]));
  }
  struct Fit {
    std::shared_ptr<TownLine> line;
    std::vector<bool> own;
    std::vector<float> move[2];
  };
  std::map<int, Fit> fit;
  static float outer(const TownRoad &r, const TownLine &l, int side, size_t k) {
    return side && !r.back ? l.way[0].front()[k] : l.way[side].back()[k];
  }
  // The surveyed kerbs can be several metres off the road on the map.
  // Keep the bicycle lane on the asphalt. Use spare width where the
  // through lanes have already spread out to pass a turn bay.
  void measure(int id, Fit &f) const {
    const auto &r = T.road[id];
    const auto &l = *f.line;
    for (int d : {0, 1}) {
      if (l.ride[d].empty()) continue;
      auto &move = f.move[d];
      move.resize(l.s.size());
      if (r.high() || r.atop || r.tunnel()) continue;
      const float sg = d ? -1 : 1;
      for (size_t k = 0; k < l.s.size(); k++) {
        const float line = sg * l.rim[d][k], edge = line + l.separation(d, k) + l.ride[d][k];
        const auto paved = [&](float x) {
          const vec3 p = l.c[k] + l.n[k] * (sg * x);
          const auto kind = T.at(p.x, p.z);
          return kind == TC_ROAD || kind == TC_SETT || kind == TC_DECK;
        };
        if (!paved(edge - .55f)) {
          float x = .5f;
          while (x < 3.6f && !paved(edge - x - .25f)) x += .2f;
          if (x < 3.6f) move[k] = -x;
        } else {
          const float want = std::min(2.5f, sg * outer(r, l, d, k) + 1.4f - line);
          while (move[k] + .2f < want && paved(edge + move[k])) move[k] += .2f;
        }
      }
      // Carry the correction along the road instead of following every notch.
      for (int e : {0, 1})
        for (size_t j = 1; j < move.size(); j++) {
          const size_t k = e ? move.size() - j - 1 : j, a = e ? k + 1 : k - 1;
          const float reach = fabsf(l.s[k] - l.s[a]) * .14f;
          if (move[a] < -reach) move[k] = std::min(move[k], move[a] + reach);
        }
    }
    if (!f.move[0].empty() && !f.move[1].empty()) {
      for (size_t k = 0; k < l.s.size(); k++)
        for (int d : {0, 1}) {
          if (f.move[!d][k] > -.5f || f.move[d][k] < 0) continue;
          const float sg = d ? -1 : 1;
          float &out = f.move[d][k];
          while (out + .25f <= -f.move[!d][k]) {
            const vec3 p = l.c[k] + l.n[k] * (l.rim[d][k] + sg * (l.separation(d, k) + l.ride[d][k] + out + .25f));
            if (T.at(p.x, p.z) != TC_ROAD) break;
            out += .25f;
          }
        }
    }
    // A gap in the kerb is no reason to swerve into a driveway.
    for (const int d : {0, 1}) {
      auto &v = f.move[d];
      for (int e : {0, 1})
        for (size_t j = 1; j < v.size(); j++) {
          const size_t k = e ? v.size() - j - 1 : j, a = e ? k + 1 : k - 1;
          if (v[k] > 0) v[k] = std::min(v[k], std::max(0.f, v[a]) + fabsf(l.s[k] - l.s[a]) * .14f);
        }
    }
  }
  // Follow the kerb past a short fork, whose centre starts at the
  // centre of the undivided street.
  void fork(int id, TownLine &l) {
    const auto &r = T.road[id];
    if (r.back || !r.bike[0].kind || r.bike[1].kind || l.len() > 22) return;
    const auto &m = half[2 * id];
    const int a = m.prev, b = m.next;
    if (a < 0 || b < 0 || !road(a).back == !road(b).back || !l.cycle[0] || !l.cycle[1]) return;
    auto &A = *fit.at(a >> 1).line, &B = *fit.at(b >> 1).line;
    const float back = std::min(18.f, A.len() * .5f), ahead = std::min(18.f, B.len() * .5f);
    const auto edge = [&](const TownLine &q, int h, float x) {
      const float t = h & 1 ? q.len() - x : x;
      return flat(q.point(t, q.at(q.rim[h & 1], t)));
    };
    const vec3 p = edge(A, a, A.len() - back), q = edge(B, b, ahead);
    const auto c = curve(p, norm(p - edge(A, a, A.len() - back - 4)), q, norm(edge(B, b, ahead + 4) - q));
    const auto follow = [&](TownLine &w, int d, float x, float y) {
      for (size_t k = 0; k < w.s.size(); k++) {
        const float s = d ? w.len() - w.s[k] : w.s[k];
        if (s < x || s > y) continue;
        float &off = w.rim[d][k];
        meet(c, w.c[k], w.n[k], off, off);
      }
    };
    follow(A, a & 1, A.len() - back, A.len());
    follow(l, 0, 0, l.len());
    follow(B, b & 1, 0, ahead);
  }
  // Follow a turn bay back from its stop line. A short shared turn
  // at a driveway just gets dashes along the kerb.
  bool rightBay(int h) const {
    if (h < 0 || half[h].n < 2) return false;
    const auto &r = road(h);
    return r.right[h & 1] == 1 && r.bike[h & 1].kind && r.bike[h & 1].kind < 3;
  }
  bool carriesTurn(int a, int b) const {
    return rightBay(a) || (half[a].n >= half[b].n && road(a).bike[a & 1].kind == road(b).bike[b & 1].kind && half[a].L < 55 && rightBay(half[a].prev));
  }
  void turnBays() {
    for (auto &[id, f] : fit)
      for (int d : {0, 1}) {
        const int h = id * 2 + d;
        if (!rightBay(h) || (f.line->cycle[!d] & (1 << d))) continue;
        int a = h;
        float length = half[h].L;
        while (length < 160 && half[a].prev >= 0 && half[half[a].prev].plain) {
          const int b = half[a].prev;
          if (!carriesTurn(b, a)) break;
          a = b;
          length += half[a].L;
        }
        if (length < 22) continue;
        for (;;) {
          T.road[a >> 1].bike[a & 1].inside = true;
          if (a == h) break;
          a = half[a].next;
        }
      }
  }
  // The last lane fans out across the dashed stripe to turn right.
  void turnBay(int id, int d, TownLine &l) const {
    const auto &r = T.road[id];
    if (!r.outside(d)) return;
    const float sg = d ? -1.f : 1.f;
    const auto &m = half[id * 2 + d];
    const auto beside = [&](int h) { return h >= 0 && road(h).outside(h & 1); };
    for (size_t k = 0; k < l.s.size(); k++) {
      const float x = d ? l.len() - l.s[k] : l.s[k], reach = std::min(26.f, l.len() * (beside(m.next) ? 1.f : .66f));
      const float t = beside(m.prev) && half[m.prev].plain ? 1 : smooth(0, reach, x);
      auto &way = l.way[d];
      const float through = sg * way[way.size() - 2][k], edge = sg * l.rim[d][k];
      const float w = l.ride[d][k] + l.separation(d, k);
      // On a fork the bicycle stripe ends before the turn lane does.
      const float turn = edge - 1.35f;
      const float stripe = std::max(through + 1.28f, (through + turn) * .5f);
      l.rim[d][k] = sg * lerp(edge, stripe, t);
      const bool continues = m.next >= 0 && m.plain && road(m.next).right[m.next & 1] && !beside(m.next);
      const float fan = continues ? t * smooth(0, std::min(20.f, l.len() * .6f), l.len() - x) : t;
      way.back()[k] = lerp(way.back()[k], sg * (turn + w), fan);
      l.cut[d].back()[k] = lerp(l.cut[d].back()[k], sg * (edge + w), fan);
    }
  }
  // A kerb correction on one piece also moves the ends of the
  // continuing lanes on the next. Work in metres along the common normal.
  void joinLanes(int h, TownLine &a) {
    const int next = half[h].next, d = h & 1, e = next & 1;
    if (next < 0 || !a.on[!d] || T.node[node(h, 1)].signal) return;
    const auto it = fit.find(next >> 1);
    if (it == fit.end()) return;
    auto &b = *it->second.line;
    if (!b.on[e] || (!road(h).back && road(h).bike[1].kind) || (!road(next).back && road(next).bike[1].kind)) return;
    const size_t i = d ? 0 : a.s.size() - 1, j = e ? b.s.size() - 1 : 0;
    const float u = (d ? -1 : 1) * len(a.n[i]), v = (e ? -1 : 1) * len(b.n[j]);
    if (fabsf(u * v) < .01f || dot(a.n[i], b.n[j]) / (u * v) < .999f) return;
    const int n = half[h].n, m = half[next].n, shift = half[h].k;
    const int first = std::max(0, -shift), last = std::min(n, m - shift);
    const auto blend = [](TownLine &l, std::vector<float> &line, int end, float delta, int side, bool outer) {
      const float reach = std::min(l.len(), 18.f);
      for (size_t k = 0; k < l.s.size(); k++) {
        const float x = end ? l.len() - l.s[k] : l.s[k];
        if (x >= reach) continue;
        float move = delta * (1 - smooth(0, reach, x));
        if (outer && !l.ride[side].empty()) {
          const float limit = l.rim[side][k] + (side ? 1.28f : -1.28f);
          move = side ? std::max(move, limit - line[k]) : std::min(move, limit - line[k]);
        }
        line[k] += move;
      }
    };
    const auto align = [&](std::vector<float> &x, std::vector<float> &y, bool edge, int k) {
      const float p = x[i] * u, q = y[j] * v;
      if (fabsf(p - q) < .04f) return;
      float target = (p + q) * .5f;
      const bool right = !edge && k == n - 1 && !road(h).outside(d);
      const bool out = !edge && k + shift == m - 1 && !road(next).outside(e);
      if (right && !a.ride[d].empty()) target = std::min(target, u * a.rim[d][i] - fabsf(u) * 1.28f);
      if (out && !b.ride[e].empty()) target = std::min(target, v * b.rim[e][j] - fabsf(v) * 1.28f);
      blend(a, x, !d, (target - p) / u, d, right);
      blend(b, y, e, (target - q) / v, e, out);
    };
    for (int k = first; k < last; k++) {
      align(a.way[d][k], b.way[e][k + shift], false, k);
      if (k > first || (!k && !shift && road(h).back && road(next).back))
        align(a.cut[d][k], b.cut[e][k + shift], true, k);
    }
  }
  void fitLanes() {
    turnBays();
    for (auto &[id, f] : fit) fork(id, *f.line);
    Town::Glance glance;
    for (auto &[id, f] : fit) measure(id, f);
    // The section normal is longer on the outside of a bend.
    // Match in world metres and blend back to the surveyed kerb.
    for (auto &[id, f] : fit) {
      const auto &r = T.road[id];
      const auto &l = *f.line;
      for (int d : {0, 1})
        for (int e : {0, 1}) {
          if (!(l.cycle[e] & (1 << d))) continue;
          const int a = d && r.back, h = id * 2 + a, b = e != a ? half[h].next : half[h].prev;
          if (id >= (b >> 1)) continue;
          auto &g = fit.at(b >> 1);
          const int side = d && !r.back ? 1 : b & 1, end = (b & 1) ^ (e == a);
          const auto radius = [](const Fit &f, int d, int e) {
            const auto &q = *f.line;
            const size_t k = e ? q.s.size() - 1 : 0;
            return ((d ? -1 : 1) * q.rim[d][k] + f.move[d][k]) * len(q.n[k]);
          };
          const float p = radius(f, d, e), q = radius(g, side, end);
          const bool narrow = (e ? f.move[d].back() : f.move[d].front()) < 0 || (end ? g.move[side].back() : g.move[side].front()) < 0;
          const float joint = narrow ? std::min(p, q) : (p + q) * .5f;
          const auto blend = [&](Fit &f, int d, int e, float from) {
            const auto &q = *f.line;
            const float shift = (joint - from) / len(e ? q.n.back() : q.n.front());
            for (size_t k = 0; k < q.s.size(); k++) {
              const float x = e ? q.len() - q.s[k] : q.s[k];
              f.move[d][k] += shift * (1 - smooth(0, std::min(q.len(), 18.f), x));
            }
          };
          blend(f, d, e, p);
          blend(g, side, end, q);
        }
    }
    for (auto &[id, f] : fit) {
      auto &l = *f.line;
      const auto &r = T.road[id];
      for (int d : {0, 1})
        for (size_t k = 0; k < f.move[d].size(); k++) l.rim[d][k] += (d ? -1 : 1) * f.move[d][k];
      if (l.ride[0].empty() && l.ride[1].empty()) continue;
      // Move the driving lines and their paint together. A merging
      // lane can be narrower than the car following its neighbour.
      for (size_t k = 0; k < l.s.size(); k++) {
        const float a = outer(r, l, 1, k), b = outer(r, l, 0, k);
        const float lo = l.ride[1].empty() ? 0 : l.rim[1][k] + 1.28f - a;
        const float hi = l.ride[0].empty() ? 0 : l.rim[0][k] - 1.28f - b;
        if (lo <= 0 && hi >= 0) continue;
        const float left = std::max(lo, std::min(0.f, hi)), right = std::min(hi, std::max(0.f, lo));
        const auto adjust = [&](float &x) { x += b - a < .1f ? left + right : lerp(left, right, sat((x - a) / (b - a))); };
        for (int d : {0, 1}) {
          for (auto &v : l.way[d]) adjust(v[k]);
          for (auto &v : l.cut[d]) adjust(v[k]);
          if (!r.bike[d].kind && !l.rim[d].empty()) adjust(l.rim[d][k]);
        }
      }
      for (int d : {0, 1}) turnBay(id, d, l);
    }
    for (auto &[id, f] : fit)
      for (int d : {0, 1})
        if (half[id * 2 + d].n) joinLanes(id * 2 + d, *f.line);
    for (auto &[id, f] : fit) {
      auto &l = *f.line;
      islands(T.road[id], l);
      thinLine(l, f.own);
    }
  }
  // The pack counts a left bay and the island beside it as one width.
  void islands(const TownRoad &r, TownLine &l) const {
    if (!r.fwd || r.rank > 4 || (r.back ? !r.mid : !r.yellow || r.bike[1].kind) || r.high() || r.atop || r.tunnel()) return;
    const size_t n = l.s.size();
    const bool bay = r.mid > 2.5f && r.bay[0] != r.bay[1];
    std::vector<float> edge[2];
    for (auto &v : edge) v.assign(n, -100);
    bool raised = false;
    for (size_t k = 0; k < n; k++) {
      const float lo = r.back ? l.way[1][0][k] : l.rim[1][k] - .3f, hi = l.way[0][0][k];
      for (float x = lo + .1f; x < hi; x += .2f) {
        const vec3 p = l.c[k] + l.n[k] * x;
        const auto kind = T.at(p.x, p.z);
        if (kind != TC_PAVED && kind != TC_GRASS && kind != TC_WALK) continue;
        raised = true;
        edge[0][k] = std::max(edge[0][k], x + .32f);
        edge[1][k] = std::max(edge[1][k], .32f - x);
      }
    }
    if (!raised) return;
    const auto lead = [&](std::vector<float> &v, float rate) {
      for (int d : {0, 1})
        for (size_t j = 1; j < n; j++) {
          const size_t k = d ? n - 1 - j : j, b = d ? k + 1 : k - 1;
          v[k] = std::max(v[k], v[b] - rate * fabsf(l.s[k] - l.s[b]));
        }
    };
    if (!r.back) {
      auto &rim = l.rim[1];
      for (size_t k = 0; k < n; k++) edge[0][k] = std::max(0.f, edge[0][k] - rim[k]);
      lead(edge[0], .13f);
      for (size_t k = 0; k < n; k++) {
        const float from = std::min(l.on[0] ? l.s[k] : 6.f, l.on[1] ? l.len() - l.s[k] : 6.f);
        rim[k] += smooth(0, 6, from) * clampf(edge[0][k], 0, std::max(0.f, l.way[0][0][k] - rim[k] - .98f));
        edge[0][k] = rim[k];
      }
    } else if (r.mid > 2.5f && !bay) {
      for (size_t k = 0; k < n; k++) {
        if (edge[0][k] + edge[1][k] < .9f) continue;
        const float x = l.s[k];
        if (l.refuge.empty() || x - 4 > l.refuge.back().second) l.refuge.emplace_back(x - 4, x + 4);
        else l.refuge.back().second = x + 4;
      }
    }
    for (int d : {0, 1}) {
      auto &C = l.cut[d];
      if (C.empty()) continue;
      const float sg = d ? -1 : 1;
      const bool own = bay && r.bay[d];
      std::vector<float> shift(n);
      for (size_t k = 0; k < n; k++)
        shift[k] = std::max(0.f, edge[d][k] + (own ? 2.75f : 0) - sg * C.front()[k]);
      lead(shift, .09f);
      for (size_t k = 0; k < n; k++) {
        const float in = sg * C.front()[k], width = sg * C.back()[k] - in;
        const float room = std::min(1.85f, width - 2.63f * (C.size() - 1));
        if (room <= 0 || shift[k] < .025f) continue;
        const float blend = std::min(l.on[0] ? l.s[k] : 18.f, l.on[1] ? l.len() - l.s[k] : 18.f);
        float step = std::min(room, shift[k]) * smooth(0, 14, blend);
        if (!l.ride[d].empty()) {
          const float car = sg * l.way[d].back()[k], weight = 1 - sat((car - in) / width);
          if (weight > 0) step = std::min(step, std::max(0.f, sg * l.rim[d][k] - car - 1.28f) / weight);
        }
        const float move = sg * step;
        const auto adjust = [&](float &x) { x += move * (1 - sat((sg * x - in) / width)); };
        for (auto &v : C) adjust(v[k]);
        for (auto &v : l.way[d]) adjust(v[k]);
      }
    }
    if (!bay) return;
    const int d = r.bay[1];
    const float sg = d ? -1 : 1;
    lead(edge[d], .18f);
    l.nose.resize(n);
    for (size_t k = 0; k < n; k++)
      l.nose[k] = sg * std::min(sg * l.cut[d][0][k], std::max(sg * l.cut[!d][0][k], edge[d][k]));
  }
  void hatching(const TownRoad &r, TownLine &l) const {
    if (T.file != "london-on" || (r.bike[1].kind && !r.back)) return;
    for (const auto &q : londonHatch) {
      const vec3 a = l.c.front(), b = l.c.back();
      if (len(vec2{a.x, a.z} - q.from) > 2 || len(vec2{b.x, b.z} - q.to) > 2) continue;
      if (q.width > 0) {
        if (r.fwd != 3 || r.back || r.left[0] != 1 || r.bike[0].kind) continue;
        auto &c = l.cut[0];
        for (size_t k = 0; k < l.s.size(); k++) {
          const float w = q.gap(l.s[k]);
          // Share the taper between the verge and the three lanes.
          const float lane = (c[3][k] - c[0][k] - .6f * w) / 3;
          c[0][k] -= .2f * w;
          c[3][k] += .2f * w;
          c[1][k] = c[0][k] + lane + w * .5f;
          c[2][k] = c[3][k] - lane;
          l.way[0][0][k] = c[0][k] + lane * .5f;
          l.way[0][1][k] = c[2][k] - lane * .5f;
          l.way[0][2][k] = c[2][k] + lane * .5f;
        }
      } else {
        if (!r.fwd || !r.back || r.bay[0] || r.bay[1]) continue;
        if (!q.width && r.fwd == 1 && r.back == 1 && !r.mid) {
          for (size_t k = 0; k < l.s.size() && l.s[k] < q.end; k++) {
            const float w = 1.4f * sat((q.end - l.s[k]) / (q.end - q.start));
            for (int d : {0, 1}) {
              auto &c = l.cut[d];
              const float add = std::max(0.f, w - fabsf(c[0][k])) * (d ? -1 : 1);
              c[0][k] += add;
              c[1][k] += add;
              l.way[d][0][k] += add;
            }
          }
        }
      }
      l.hatch = &q;
      break;
    }
  }
  void draw(size_t id) {
    TownRoad &r = T.road[id];
    if (r.p.size() < 2) return;
    auto out = std::make_shared<TownLine>();
    TownLine &o = *out;
    const float L = half[id * 2].L;
    // stations: every point of the road, and close together near its ends
    std::vector<float> s{0};
    std::vector<bool> own{true};
    for (size_t i = 1; i < r.p.size(); i++) {
      const float a = s.back(), b = a + len(flat(r.p[i] - r.p[i - 1]));
      if (b - a < .05f && i + 1 < r.p.size()) continue;
      if (i + 1 == r.p.size() && b - a < .05f && s.size() > 1) {
        s.back() = b;
        continue;
      }
      bool near_ = false;
      for (int d : {0, 1}) near_ |= half[id * 2 + d].next >= 0 || half[id * 2 + d].prev >= 0;
      const int m = std::max(1, (int)ceilf((b - a) / 4));
      const bool median = r.rank <= 4 && (r.mid != 0 || r.yellow);
      for (int k = 1; k < m && (near_ || median); k++)
        if (const float x = lerp(a, b, (float)k / m); median || x < 90 || x > L - 90 || r.bike[0].kind || r.bike[1].kind) s.push_back(x), own.push_back(false);
      s.push_back(b), own.push_back(true);
    }
    const size_t n = s.size();
    o.s = s, o.c.resize(n), o.n.resize(n);
    {
      float at = 0;
      size_t i = 1;
      for (size_t k = 0; k < n; k++) {
        while (i + 1 < r.p.size() && at + len(flat(r.p[i] - r.p[i - 1])) < s[k] - 1e-3f) at += len(flat(r.p[i] - r.p[i - 1])), i++;
        const float l = std::max(1e-4f, len(flat(r.p[i] - r.p[i - 1])));
        o.c[k] = lerp(r.p[i - 1], r.p[i], sat((s[k] - at) / l));
      }
    }
    for (size_t k = 0; k < n; k++) {
      const vec3 u = k ? norm(flat(o.c[k] - o.c[k - 1])) : norm(flat(o.c[1] - o.c[0])), v = k + 1 < n ? norm(flat(o.c[k + 1] - o.c[k])) : u, h = norm(u + v);
      o.n[k] = vec3{-h.z, 0, h.x} / std::max(.5f, dot(h, u));
      if (k == 0 || k + 1 == n)
        if (const vec3 w = across[id][k ? 1 : 0]; dot(w, w) > 0) o.n[k] = w / std::max(.5f, fabsf(dot(vec3{w.z, 0, -w.x}, u)));
    }
    for (int e : {0, 1}) {  // where the halves of a road part, it turns slowly from square to the common road to square to its own, else those lines would cross
      const int q = (int)id * 2, b = e ? half[q].next : half[q].prev;
      if (r.back || b < 0 || !road(b).back) continue;
      const float far_ = std::min(40.f, L * .8f);
      const vec3 w = across[id][e];
      for (size_t k = 0; k < n; k++)
        if (const float x = e ? L - s[k] : s[k]; x < far_) {
          const vec3 d = norm(flat(o.c[std::min(k + 1, n - 1)] - o.c[k ? k - 1 : 0])), own_{-d.z, 0, d.x}, m = norm(lerp(w, own_, smooth(0, far_, x)));
          o.n[k] = m / std::max(.5f, dot(m, own_));
        }
    }
    for (int d = 0; d < 2; d++) {
      const int h = (int)id * 2 + d, N = half[h].n;
      if (!N) continue;
      o.next[d] = half[h].next, o.shift[d] = half[h].k;
      o.cut[d].assign(N + 1, std::vector<float>(n)), o.way[d].assign(N, std::vector<float>(n));
      const float sg = d ? -1.f : 1.f;
      // an edge that no curve leads to at one end begins there at the nearest that has one, or beside it where a junction lies between
      int from[2][8];
      float open[2] = {0, 0};
      for (int e : {0, 1}) {
        for (int j = 0; j <= N; j++) {
          from[e][j] = -1;
          if (half[h].known(e, j)) continue;
          for (int q = 0; q <= N; q++)
            if (half[h].known(e, q) && (from[e][j] < 0 || abs(q - j) < abs(from[e][j] - j))) from[e][j] = q;
        }
        const int a = e ? h : half[h].prev;
        if (a < 0 || half[a].next < 0 || !half[a].plain) continue;
        // A counterflow lane carries on up to the crossing. Only the
        // approaching lanes are counted on the piece under the lights.
        const int b = half[a].next;
        if (reserved(a, 0) && !road(a).back && !road(a).medianBus && !reserved(b, 0) && half[b].L < 30 && T.node[node(b, 1)].signal) continue;
        open[e] = std::min(OPEN * (r.rank < 2 ? 1.8f : 1), L * .9f);
      }
      bool begins[2] = {false, false};
      for (int e : {0, 1})
        for (int j = 0; j <= N; j++) begins[e] |= from[e][j] >= 0;
      if (begins[0] && begins[1])
        for (float &q : open) q = std::min(q, L * .48f);
      std::vector<float> v(N + 1), led(N + 1), w(N);
      for (size_t k = 0; k < n; k++) {
        const float x = d ? L - s[k] : s[k];
        for (int j = 0; j <= N; j++) {
          led[j] = base(h, j);
          for (int e : {0, 1})
            if (half[h].known(e, j)) {
              const auto &q = half[h].to[e][j];
              float off;
              if ((e ? L - x : x) < len(flat(q.back() - q[0])) + 8 && meet(q, o.c[k], o.n[k] * sg, led[j], off)) led[j] = off;
            }
        }
        v = led;
        float f[2];
        for (int e : {0, 1}) {
          f[e] = open[e] > 0 ? smooth(0, open[e], e ? L - x : x) : 1;
          for (int j = 0; j <= N; j++)
            if (const int b = from[e][j]; b >= 0) v[j] += (led[b] - base(h, b)) * (1 - smooth(L * .25f, L * .75f, e ? L - x : x)) - (1 - f[e]) * (base(h, j) - base(h, b));
        }
        for (int j = 1; j <= N; j++) v[j] = std::max(v[j], v[j - 1]);
        for (int i = 0; i < N; i++) {
          w[i] = (v[i] + v[i + 1]) * .5f;
          const float own = w[i];
          for (int e : {0, 1})  // whoever comes into a lane that begins, or leaves one that ends, does so from the next lane, not from the line
            if (const int j = from[e][i] >= 0 ? i : i + 1; from[e][j] >= 0) {
              const int b = from[e][j], q = b > i ? std::min(b, N - 1) : std::max(0, b - 1);
              // The right turn starts in the car lane, across the red blocks.
              if (!e && open[e] > 0 && i == N - 1 && r.turnAcrossBus(d) && q == i - 1)
                w[i] += (1 - smooth(0, std::min(open[e], 28.f), x)) * (w[i - 2] - own);
              else w[i] += (1 - f[e]) * ((v[q] + v[q + 1]) * .5f - own);
            }
        }
        for (int j = 0; j <= N; j++) o.cut[d][j][k] = v[j] * sg;
        for (int i = 0; i < N; i++) o.way[d][i][k] = w[i] * sg;
      }
    }
    for (int side = 0; side < 2; side++) {  // along the kerbs
      const int h = (int)id * 2 + (side && r.back ? 1 : 0), q = side && !r.back ? 0 : 1;
      if (!half[h].n) continue;
      o.rim[side].resize(n);
      const float usual = room(h, q);
      float at[2] = {usual, usual};
      for (int e : {0, 1}) {
        const int b = e ? half[h].next : half[h].prev;
        if (b < 0) continue;
        const bool part = !road(b).back != !r.back;
        at[e] = q == 0 && part ? .06f : (usual + room(b, q)) * .5f;
        if (q == 0 && part && r.back) at[e] = usual;
      }
      for (size_t k = 0; k < n; k++) {
        const float x = side && r.back ? L - s[k] : s[k], e0 = lerp(at[0], usual, smooth(0, std::min(30.f, L * .5f), x)), e1 = lerp(at[1], usual, smooth(0, std::min(30.f, L * .5f), L - x)), m = x < L * .5f ? e0 : e1;
        if (q == 0) {
          o.rim[side][k] = o.cut[0][0][k] - m;
          continue;
        }
        const float sg = side ? -1.f : 1.f, edge = verge(h);
        float off = edge;
        for (int e : {0, 1})
          if (const auto &c = half[h].rim[e]; !c.empty() && (e ? L - x : x) < 63) meet(c, o.c[k], o.n[k] * sg, edge, off);
        o.rim[side][k] = (r.bike[side].kind ? off : std::max(off, o.cut[side].back()[k] * sg)) * sg;
      }
    }
    for (int e : {0, 1}) {
      const int h = (int)id * 2 + (r.fwd ? 0 : 1), b = (h & 1) != e ? half[h].next : half[h].prev;
      o.half[e] = b >= 0 && r.high() && road(b).high() && !road(b).back == !r.back ? (r.hw + road(b).hw) * .5f : r.hw;
    }
    // paint that runs on
    for (int e : {0, 1}) {
      const int h = (int)id * 2;
      const bool f = (e ? half[h].next : half[h].prev) >= 0, b = !r.back || (e ? half[h ^ 1].prev : half[h ^ 1].next) >= 0;
      const int nd = e ? r.n1 : r.n0;
      if (!f || !b || T.node[nd].signal) continue;
      const int nx = e ? half[h].next : half[h].prev, bk = !r.back ? -1 : e ? half[h ^ 1].prev : half[h ^ 1].next;
      const bool plain = e ? half[h].plain : half[half[h].prev].plain;
      float w = 0;
      if (!plain) {
        for (auto &y : ends[nd])
          if (y.first != (int)id && y.first != nx >> 1 && (bk < 0 || y.first != bk >> 1)) {
            const TownRoad &z = T.road[y.first];
            const int hz = y.first * 2 + (z.fwd ? 0 : 1);
            const vec3 a = heading(hz, y.second), c = heading(h, e);
            if (fabsf(dot(a, c)) < .8f) w = std::max(w, (z.hw + 1.5f) / std::max(.5f, sqrtf(1 - dot(a, c) * dot(a, c))));
          }
        if (r.rank > 1 && T.road[nx >> 1].rank != r.rank) continue;  // it leaves the better road
      }
      o.on[e] = true, o.bare[e] = std::min(w, L * .4f);
    }
    hatching(r, o);
    crossings(id, o);
    continuations((int)id, o);
    for (int d : {0, 1})
      if (r.bike[d].kind && !o.rim[d].empty()) bicycle((int)id, d, o);
    r.line = out;
    const auto cycle = [&](int h) { return h >= 0 && (road(h).bike[0].kind || road(h).bike[1].kind); };
    const auto &a = half[2 * id], &b = half[2 * id + 1];
    if (!cycle(2 * (int)id) && !cycle(a.next) && !cycle(a.prev) && !cycle(b.next) && !cycle(b.prev)) {
      islands(r, o);
      thinLine(o, own);
    } else {
      auto &f = fit[(int)id];
      f.line = out;
      f.own = std::move(own);
    }
  }
  static void thinLine(TownLine &o, const std::vector<bool> &own) {
    const auto &s = o.s;
    const size_t n = s.size();
    const float error = .026f;
    // leave out stations that lie on the line between their neighbours
    std::vector<size_t> keep{0};
    const auto each = [&](auto &&fn) {
      if (!o.nose.empty()) fn(o.nose);
      for (int d : {0, 1}) {
        for (auto &q : o.cut[d]) fn(q);
        for (auto &q : o.way[d]) fn(q);
        if (!o.rim[d].empty()) fn(o.rim[d]);
        if (!o.ride[d].empty()) fn(o.ride[d]);
        if (!o.buffer[d].empty()) fn(o.buffer[d]);
      }
    };
    for (size_t k = 1; k + 1 < n; k++) {
      bool need = own[k];
      if (!need)
        for (size_t j = k; j > keep.back() && !need; j--) {
          const size_t a = keep.back(), b = k + 1;
          const float t = (s[j] - s[a]) / std::max(1e-4f, s[b] - s[a]);
          const vec3 N_ = lerp(o.n[a], o.n[b], t);
          need |= len(N_ - o.n[j]) > .003f;
          each([&](std::vector<float> &q) { need |= fabsf(lerp(q[a], q[b], t) - q[j]) > error; });
        }
      if (need) keep.push_back(k);
    }
    keep.push_back(n - 1);
    const auto thin = [&](auto &v) {
      for (size_t i = 0; i < keep.size(); i++) v[i] = v[keep[i]];
      v.resize(keep.size());
    };
    thin(o.s), thin(o.c), thin(o.n);
    each([&](std::vector<float> &q) { thin(q); });
  }
  // The arrows of the city's file, "arrows=x z to lanes;": to the road they were read off. Which lane each of them goes into is settled where they are drawn.
  void arrows() {
    for (auto &r : T.road) r.arrows[0].clear(), r.arrows[1].clear(), r.marks.clear();
    const size_t at = T.look.find("\narrows=");
    if (at == std::string::npos) return;
    const char *p = T.look.c_str() + at + 8;
    float x, z, to;
    char w[16];
    for (int n = 0; sscanf(p, "%f %f %f %15[^;];%n", &x, &z, &to, w, &n) == 4; p += n) {
      const vec3 c{x, 0, z}, f{sinf(to * PI / 180), 0, -cosf(to * PI / 180)};
      const std::string row(w);
      const bool buses = row.find('B') != std::string::npos && row.find_first_not_of("BT") == std::string::npos;
      int best = -1;
      float bd = 1e9f, bs = 0;
      for (int dx = -1; dx < 2; dx++)
        for (int dz = -1; dz < 2; dz++)
          for (int id : T.roadsIn[(size_t)std::max(0, std::min(T.nz - 1, T.iz(z + dz * 20))) * T.nx + std::max(0, std::min(T.nx - 1, T.ix(x + dx * 20)))])
            for (int h : {id * 2, id * 2 + 1}) {
              if (!half[h].n) continue;
              const auto inner = [&](int h) { return w[0] == '-' && w[1] == 'L' && w[2] && half[h].n == w[2] - '0'; };
              if (w[0] == '-') {
                float s = 0;
                const TownRoad &r = T.road[id];
                for (size_t k = 1; k < r.p.size(); k++) {
                  const vec3 a = flat(r.p[k - 1]), e = flat(r.p[k]) - a;
                  const float L = len(e), t = clampf(dot(c - a, e) / std::max(.01f, dot(e, e)), 0, 1), d = len(c - a - e * t);
                  if (d < std::min(bd, 12.f) && ((r.mid > 2.5f && r.back) || inner(h)) && dot(e, f) * (h & 1 ? -1.f : 1.f) > .8f * L) bd = d, best = h, bs = s + t * L;
                  s += L;
                }
              } else if (const vec3 e = flat(along(h, half[h].L)) - c; len(e) < 32 && half[h].L > 12 && dot(heading(h, 1), f) > .85f) {
                // A bus row is at the actual end of a street piece. A
                // surveyed arrow is at the junction, often across a median.
                if (buses && len(e) > 2) continue;
                const float d = buses ? len(e) : dot(e, f) + len(e) * .1f;
                if (d < bd) bd = d, best = h;
              }
            }
      if (best < 0) continue;
      TownRoad &r = T.road[best >> 1];
      if (w[0] == '-') {
        const bool mid = r.mid > 2.5f && r.back;
        const int both = r.bay[0] == r.bay[1] ? 2 : r.bay[1];
        bool had = false;
        for (auto &o : r.marks)
          if (mid && fabsf(o.s - bs) < 7) o.d = both, had = true;  // one each way at the same place
        if (!had) r.marks.push_back({bs, w[1] == 'B' ? both : best & 1, !mid});
      } else
        r.arrows[best & 1] = w;
    }
  }
  void marks() {
    // One stays away where the road has it otherwise than the photograph: inside a crossing, against those whose lane it is, in a lane that never leads to the left.
    const auto turns = [&](int h, float go) {
      for (int k = 0; h >= 0; k += half[h].k, h = half[h].next, go += h < 0 ? 0 : half[h].L) {
        const TownRoad &r = road(h);
        const std::string &a = r.arrows[h & 1];
        if (k < 0 || k < r.left[h & 1] || (k < (int)a.size() && a[k] == 'L')) return true;
        if (go > 400) break;
      }
      return false;
    };
    const auto box = [&](int nd) {  // metres from its middle that belong to a crossing, stop line and all
      float o = 0;
      for (auto &x : ends[nd]) o = std::max(o, T.road[x.first].hw);
      return ends[nd].size() < 3 ? 0 : o + 5;
    };
    for (size_t i = 0; i < T.road.size(); i++) {
      TownRoad &r = T.road[i];
      const float L = half[i * 2].L, a = box(r.n0) + 2, b = box(r.n1) + 2;
      r.marks.erase(std::remove_if(r.marks.begin(), r.marks.end(), [&](const TownRoad::Mark &m) {
        const float far_ = m.d < 2 ? 0 : 3.2f;
        return m.s < a + far_ || m.s > L - b - far_ || (m.inner ? !turns((int)i * 2 + m.d, m.d ? m.s : L - m.s) : m.d < 2 && r.bay[!m.d] && !r.bay[m.d]);
      }), r.marks.end());
    }
  }
  void crossrides() {
    // Only the copy in the tile of the midpoint draws the crossing.
    const auto owner = [&](const Town::Ramp &q) -> Town::Ramp * {
      const vec2 p = (q.a + q.b) * .5f;
      for (auto &w : T.ramps[(size_t)T.iz(p.y) * T.nx + T.ix(p.x)])
        if (len(w.a - q.a) < .01f && len(w.b - q.b) < .01f) return &w;
      return nullptr;
    };
    // A protected track can continue as a painted lane across the
    // junction. Carry each side along its parallel ladder.
    for (size_t nd = 0; nd < ends.size(); nd++) {
      if (!T.node[nd].signal || T.node[nd].calm) continue;
      const vec2 centre = T.node[nd].group;
      for (auto [id, e] : ends[nd]) {
        const auto &r = T.road[id];
        if (r.bike[0].kind != 3 && r.bike[1].kind != 3) continue;
        const vec3 d = heading(2 * id, e);
        bool through = false;
        for (auto [j, f] : ends[nd]) {
          const auto &w = T.road[j];
          if (w.name != r.name || !(w.bike[0].kind || w.bike[1].kind)) continue;
          if (dot(d, heading(2 * j, f)) * (e == f ? -1 : 1) > .9f) through = true;
        }
        if (!through) continue;
        for (auto &q : T.ramps[(size_t)T.iz(centre.y) * T.nx + T.ix(centre.x)]) {
          const vec2 mid = (q.a + q.b) * .5f, u = norm(q.b - q.a), n{-u.y, u.x};
          if ((q.flags & 5) != 1 || len(mid - centre) > 23 || fabsf(dot(u, {d.x, d.z})) < .94f) continue;
          const float side = dot(mid - centre, {-d.z, d.x});
          if (fabsf(side) < 6 || r.bike[side < 0].kind != 3 || fabsf(dot(mid - centre, u)) > 6) continue;
          if (auto *w = owner(q)) w->ride = dot(centre - mid, n) > 0 ? 255 : -255;
        }
      }
    }
    // A path shared with bicycles need not have a separate green crossing.
    // Look for a set of them alongside ladders at the same lights. The path
    // is rounded to metres and can take a shortcut across a corner.
    std::vector<Town::Ramp *> found;
    for (auto &path : T.paths) {
      if (path.kind) continue;
      for (size_t i = 1; i < path.p.size(); i++) {
        const vec2 a = path.p[i - 1], b = path.p[i], v = b - a, p = (a + b) * .5f;
        if (len(v) < 5) continue;
        for (auto &q : T.ramps[(size_t)T.iz(p.y) * T.nx + T.ix(p.x)]) {
          if ((q.flags & 5) != 1 || len(q.b - q.a) < 9) continue;
          const vec2 mid = (q.a + q.b) * .5f, u = norm(q.b - q.a), n{-u.y, u.x};
          const float h = dot(v, u);
          if (fabsf(h) < .95f * len(v) || fabsf(dot(mid - p, u)) + len(q.b - q.a) * .25f > fabsf(h) * .5f) continue;
          if (fabsf(dot(a + v * (dot(mid - a, u) / h) - mid, n)) > 3.4f) continue;
          if (auto *w = owner(q); w && std::find(found.begin(), found.end(), w) == found.end()) found.push_back(w);
        }
      }
    }
    for (auto *q : found) {
      const vec2 mid = (q->a + q->b) * .5f, u = norm(q->b - q->a), n{-u.y, u.x};
      vec2 centre{};
      float best = 35;
      for (const auto &j : T.node)
        if (j.signal && !j.calm && len(j.group - mid) < best) centre = j.group, best = len(centre - mid);
      if (best >= 35 || fabsf(dot(centre - mid, n)) < 5 || fabsf(dot(centre - mid, u)) > len(q->b - q->a) * .5f + 3) continue;
      // Where an on-road lane goes through the lights in this direction,
      // cyclists already have a passage separate from the sidewalk.
      bool lane = false;
      for (int id : T.roadsIn[(size_t)T.iz(centre.y) * T.nx + T.ix(centre.x)]) {
        const auto &r = T.road[id];
        if (!(r.bike[0].kind || r.bike[1].kind) || !T.node[r.n0].signal || !T.node[r.n1].signal) continue;
        if (len(T.node[r.n0].group - centre) > 1 || len(T.node[r.n1].group - centre) > 1) continue;
        if (fabsf(dot(norm(flat(r.p.back() - r.p.front())), vec3{u.x, 0, u.y})) > .9f) lane = true;
      }
      if (lane) continue;
      for (auto *other : found) {
        const vec2 p = (other->a + other->b) * .5f;
        if (len(centre - p) < 35 && len(mid - p) > 10) q->ride = dot(centre - mid, n) > 0 ? 255 : -255;
      }
    }
  }
  void measuredCrossings() {
    if (T.file != "london-on") return;
    for (const auto &q : londonWalks) {
      const vec2 p = (q.a + q.b) * .5f;
      if (!T.onCrossing(p, 2, true)) T.addRamp(q);
    }
    // Apply the reading to every tile that checks for a parallel bike lane.
    for (const auto &r : londonCrossrides) {
      const float a = r.angle * (PI / 180);
      const vec2 u{cosf(a), sinf(a)};
      for (int z = T.iz(r.mid.y - 50); z <= T.iz(r.mid.y + 50); z++)
        for (int x = T.ix(r.mid.x - 50); x <= T.ix(r.mid.x + 50); x++)
          for (auto &q : T.ramps[(size_t)z * T.nx + x]) {
            if (!(q.flags & 1) || len((q.a + q.b) * .5f - r.mid) > 1) continue;
            const float d = dot(norm(q.b - q.a), u);
            if (fabsf(d) < .98f) continue;
            q.ride = d > 0 ? r.offset : -r.offset;
            if (r.style) q.flags = (q.flags & 3) | (r.style == 2 ? 8 : 0);
          }
    }
  }
  explicit TownLines(Town &t) : T(t) {
    half.resize(T.road.size() * 2), ends.resize(T.node.size()), across.resize(T.road.size());
    for (size_t i = 0; i < T.road.size(); i++)
      if (T.road[i].p.size() > 1) ends[T.road[i].n0].push_back({(int)i, 0}), ends[T.road[i].n1].push_back({(int)i, 1});
    middle();
    match();
    mend();
    match();
    cycleRows();
    for (size_t h = 0; h < half.size(); h++) half[h].n = h & 1 ? road((int)h).back : road((int)h).fwd;
    calm();
    match();
    for (auto &r : T.road) r.yellow = r.twin;
    for (bool more = true; more;) {  // the yellow line on the left of a one way road that is half of a divided one goes on as far as that does
      more = false;
      for (int a = 0; a < (int)half.size(); a++) {
        const int b = half[a].n ? half[a].next : -1;
        if (b < 0) continue;
        TownRoad &A = T.road[a >> 1], &B = T.road[b >> 1];
        if (A.back && B.back) continue;
        // a two way road that parts into halves, not one that only goes on one way
        const int other = A.back ? half[a ^ 1].prev : B.back ? half[b ^ 1].next : -1;
        const bool two = other >= 0 && !road(other).back;
        if (!half[a].plain && !two) continue;
        for (TownRoad *q : {&A, &B})
          if (!q->back && !q->yellow && !q->ring() && (two || A.yellow || B.yellow)) q->yellow = more = true;
      }
    }
    // a bridge is not surveyed: as wide as what leads up to it
    for (size_t i = 0; i < T.road.size(); i++) {
      TownRoad &r = T.road[i];
      if (!r.bridge() || !r.high()) continue;
      float w = 1e9f;
      for (int e : {0, 1}) {
        const int q = e ? half[i * 2].next : half[i * 2].prev;
        w = std::min(w, q >= 0 && !road(q).back == !r.back ? road(q).hw : 0);
      }
      if (w <= r.hw) continue;
      const vec3 m = spot(r, half[i * 2].L * .5f);
      const auto high = [&](vec3 p, bool atop) { return atop ? T.onLand(p).y : p.y + T.plain(p.x, p.z); };  // not up(): it asks tiles for banks, and there are none yet while a city loads
      for (int j : T.roadsIn[(size_t)T.iz(m.z) * T.nx + T.ix(m.x)]) {  // room for the other carriageway
        const TownRoad &o = T.road[j];
        if (j == (int)i || !o.high()) continue;
        for (size_t k = 1; k < o.p.size(); k++) {
          const vec3 a = flat(o.p[k - 1]), e = flat(o.p[k]) - a;
          const float t = clampf(dot(m - a, e) / std::max(.01f, dot(e, e)), 0, 1);
          if (fabsf(high(lerp(o.p[k - 1], o.p[k], t), o.atop) - high(r.p[r.p.size() / 2], r.atop)) < 3) w = std::min(w, len(m - a - e * t) * .5f - .15f);
        }
      }
      r.hw = std::max(r.hw, w);
    }
    arrows();
    // A measured right arrow also reserves the last lane for that turn.
    for (int h = 0; h < (int)half.size(); h++) {
      auto &r = T.road[h >> 1];
      const int d = h & 1, n = half[h].n;
      const auto &row = r.arrows[d];
      if (n < 2 || !T.node[node(h, 1)].signal || (int)row.size() != n + r.bay[d] || row.back() != 'R' || r.right[d]) continue;
      if (r.left[d] + 1 < n && row.find('T') != std::string::npos && row.find('B') == std::string::npos) r.right[d] = 1;
    }
    leftBranches();
    outlets();
    rapidTransit();
    busRows();
    betweenSignals();
    for (int a = 0; a < (int)half.size(); a++)
      if (half[a].n && half[a].next >= 0) {
        const int b = half[a].next;
        half[a].k = pick(a, b);
        const TownRoad &A = road(a), &B = road(b);
        const vec3 u = heading(a, 1), v = heading(b, 0), m = !A.back == !B.back ? norm(u + v) : A.back ? u : v, n{-m.z, 0, m.x};
        across[a >> 1][!(a & 1)] = a & 1 ? -n : n;
        across[b >> 1][b & 1] = b & 1 ? -n : n;
      }
    // At a fork the return traffic may meet a different branch.
    for (int h = 0; h < (int)half.size(); h += 2) {
      if (road(h).back || !road(h).bike[0].kind) continue;
      for (int e : {0, 1}) {
        const int b = e ? half[h].next : half[h].prev;
        if (b >= 0 && road(b).back && road(b).bike[b & 1].kind)
          across[h >> 1][e] = across[b >> 1][(b & 1) ^ !e] * (b & 1 ? -1.f : 1.f);
      }
    }
    crossrides();
    measuredCrossings();
    for (auto &r : T.road)  // where the map has more lanes by now than fit beside it
      if (r.bike[0].kind + r.bike[1].kind && r.laneW(std::max(r.fwd, r.back)) < 2.7f) r.bike[0] = r.bike[1] = {};
    lead();
    grows();
    rims();
    for (size_t a = 0; (a = T.look.find("\nbar=", a)) != std::string::npos; ++a) {
      unsigned id, e;
      float d;
      if (sscanf(T.look.c_str() + a + 5, "%u %u %f", &id, &e, &d) == 3 && id < T.road.size() && e < 2)
        half[2 * id + !e].bar = d;
    }
    {
      Town::Glance glance;
      for (size_t i = 0; i < T.road.size(); i++) draw(i);
    }
    fitLanes();
    // Keep the copies on both sides of a tile edge in agreement.
    for (auto &tile : T.ramps)
      for (auto &q : tile) {
        if ((q.flags & 4) && ladders.count({q.a.x, q.a.y, q.b.x, q.b.y})) q.flags &= ~4;
        sideWalk(q);
      }
    marks();
  }
};
void Town::paint() { TownLines{*this}; }
static bool busLane(const TownRoad &r, int d, size_t i) {
  return r.dedicated(d, i) && r.line && i + 1 < r.line->cut[d].size();
}
// Metres free between the outer lane and the kerb, s metres along r. side 0: to the right of p.
static float kerbRoom(const TownRoad &r, int side, float s) {
  if (!r.line || r.bike[side].kind) return 0;
  const TownLine &l = *r.line;
  const auto &C = l.cut[r.back && side ? 1 : 0];
  if (C.empty()) return 0;
  return r.back ? r.hw - fabsf(l.at(C.back(), s)) : r.hw - (side ? -l.at(C[0], s) : l.at(C.back(), s));
}
static bool kerbParks(const TownRoad &r, int side, float s) {
  if (!r.town() || r.high() || r.tunnel() || r.ring() || r.rank < 2 || r.rank > 5 || r.spd > 17 || r.mid < 0) return false;
  const int d = r.back ? side : 0;
  if (busLane(r, d, side && !r.back ? 0 : (d ? r.back : r.fwd) - 1)) return false;
  if (kerbRoom(r, side, s) > 2.25f) return true;
  // on a narrow street of houses those who drive go round them, as anywhere: on one side of it only
  return r.rank == 5 && r.fwd && r.back && r.cars() >= 4 && !r.bike[side].kind && (r.cars() >= 5.2f || side == (r.name & 1));
}
