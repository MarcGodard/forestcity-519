// ---- trains of a city pack -----------------------------------------------------
// Where every train is follows from the day and hour of Env::railHour() alone, so a replay, and everybody in a shared world, sees the same one. The lines are found by walking along the
// tracks of the pack. The gates of the level crossings (kit_rail.inc builds the posts), the traffic in front of them, bell and horn follow from the trains.
struct RailRide {  // the train he is on, see rails.h: how (0: none), which run on which line, and the car
  int on = 0, id = 0, line = 0, car = 0;
};
static RailRide gRail;
struct Trains {
  static constexpr float LOCO = 22, CAR = 18, NEVER = 1e9f;
  static const int STAGE = 6;  // which car of the holiday train opens
  enum Kind : uint8_t { FREIGHT, COACHES, HOLIDAY };
  struct Line {
    std::vector<vec3> p;   // tops of the rails, in the order trains run
    std::vector<float> d;  // metres along
    float ref = 0, v = 11;  // ref: the place the times of the table are for
    float len() const { return d.empty() ? 0 : d.back(); }
  };
  // What runs. The clock of the game goes 20 times as fast as life (an hour is three minutes) and trains move in real seconds, so the table keeps the hour of a train and not its
  // journey (among others, where the clock is that of life, trains keep this fast day for themselves: Env::rail): passenger trains stand at the station from their arrival to their departure by the game's clock, which is 15 to 30 seconds. Freight has no public times; it is
  // spread by hand so that trains on one track keep apart. As many as in life where that leaves room: ten a day over Richmond Street is one in seven minutes of play. The 52 a
  // day of the main line past the station would never open a gate, so 24 of them run.
  // Passenger times: the open schedule of VIA Rail (GTFS, November 2026 to March 2027). GO trains stopped coming in October 2023. Freight a day and speeds: Transport Canada,
  // Grade Crossings Inventory 2023: Richmond Street 10 at 25 mph, the main line 52 at 50 mph (36 west of the station), Oxford Street East and Highbury 8 at 35 mph, Horton
  // Street 6 at 10 mph and further south 25 mph.
  enum Way { CP, WEST, EAST, NORTH_W, NORTH_E, SOUTH, WAYS };  // CP: over Richmond Street. WEST, EAST: the main line. NORTH: the line over Oxford Street East and Highbury, on from or to the
                                                               // main line. SOUTH: to St. Thomas
  struct Entry {
    Way way;
    float at, off;  // hours: at the reference, and when it leaves; off 0: runs through, below 0: stands across the street for that many real seconds and backs up meanwhile
    int no, cars;   // number of a passenger train
    const char *to;
  };
  static const Entry *plan(int &n) {
    static const Entry e[] = {
        {EAST, 6.42f, 6.43f, 82, 5, "Toronto"},      {EAST, 7.42f, 7.58f, 70, 5, "Toronto"},    {WEST, 9.10f, 9.18f, 71, 5, "Windsor"},    {NORTH_E, 9.87f, 9.97f, 84, 3, "Toronto"},
        {EAST, 10.65f, 10.78f, 72, 5, "Toronto"},    {WEST, 13.72f, 13.83f, 73, 5, "Windsor"},  {EAST, 15.58f, 15.68f, 76, 5, "Toronto"},  {WEST, 18.45f, 18.55f, 83, 5, "London"},
        {EAST, 19.53f, 19.63f, 78, 5, "Toronto"},    {WEST, 20.02f, 20.12f, 75, 5, "Windsor"},  {NORTH_W, 21.63f, 21.72f, 87, 3, "Sarnia"}, {WEST, 21.87f, 21.95f, 79, 5, "Windsor"},
        {WEST, 6.5f, 0, 0, 84},  {WEST, 12.3f, 0, 0, 72},  {WEST, 16, 0, 0, 90},     {EAST, .5f, 0, 0, 78},     {EAST, 13.2f, 0, 0, 88},   {EAST, 17.5f, 0, 0, 70},
        {NORTH_W, 23.5f, 0, 0, 38}, {NORTH_W, 2, 0, 0, 44}, {NORTH_W, 4, 0, 0, 30}, {NORTH_E, 3, 0, 0, 36}, {NORTH_E, 5.5f, 0, 0, 42}, {NORTH_E, 8.6f, 0, 0, 32},
        {CP, 1.1f, 0, 0, 96},    {CP, 3.5f, 0, 0, 108},    {CP, 5.9f, 0, 0, 72},     {CP, 8.3f, 0, 0, 92},     {CP, 10.7f, 0, 0, 84},     {CP, 13.1f, 0, 0, 110},
        {CP, 15.5f, 0, 0, 78},   {CP, 17.9f, -100, 0, 84}, {CP, 20.3f, 0, 0, 88},   {CP, 22.7f, 0, 0, 101},
        {SOUTH, .8f, 0, 0, 22},  {SOUTH, 4.8f, 0, 0, 30},  {SOUTH, 8.8f, 0, 0, 18},  {SOUTH, 12.8f, 0, 0, 26},  {SOUTH, 16.8f, 0, 0, 32},  {SOUTH, 20.8f, 0, 0, 24}};
    n = (int)(sizeof e / sizeof *e);
    return e;
  }
  static constexpr float FEAST = 20.75f;  // when the holiday train stands across Richmond Street
  struct Train {
    int line, id, entry = 0;
    float head, v;
    int locos, cars;
    Kind kind;
    float mid(int i) const { return head - (i < locos ? (i + .5f) * LOCO : locos * LOCO + (i - locos + .5f) * CAR); }
    float tail() const { return head - locos * LOCO - cars * CAR; }
    int n() const { return locos + cars; }
  };
  struct Cross {
    vec3 p, f;  // f: along the road
    float half, hw, shut = 0, gate[2] = {5, 5}, post[2] = {};  // gate: how far off, from where f points in [1]; post: how far aside, 0 none
    bool bare = false;  // the pack has none here, though road and track meet: post and cross are drawn as well
    std::vector<std::pair<int, float>> on;  // line, metres along it
    bool was = false;
    float ring = 0;
  };
  std::vector<Line> line;
  std::vector<Cross> cross;
  float same[WAYS][WAYS];  // what to add to a place on the second line to have it on the first, NEVER when they share no rails
  struct OnLane {
    int first;
    float second, stop, clear;  // where to stop before it, and how far behind its middle a car is out of the way
  };
  std::vector<OnLane> lanes;  // by lane: the crossing on it and where, -1 none
  static const int MOST = 64;
  Train run[MOST];
  int runs = 0;
  bool built = false;
  long tick = 0;
  int said = -1;  // a crossing whose gates have just begun to fall near him: somebody says something, see wildlife.h
  float lastHead[8] = {};
  int lastId[8] = {};
  float clatter = 0;

  // ---- the lines ----
  static float gap(vec3 a, vec3 b) { return len(flat(a - b)); }
  static std::vector<vec3> trace(vec2 at, vec2 to) {  // from one end of the map to the other along the track nearest to a place, going the way of to
    const vec3 q{at.x, 0, at.y};
    int first = -1;
    float bd = 25;
    for (size_t i = 0; i < gTown.rail.size(); i++)
      for (auto &p : gTown.rail[i].p)
        if (const float d = gap(p, q); d < bd) bd = d, first = (int)i;
    if (first < 0) return {};
    std::vector<char> used(gTown.rail.size());
    used[first] = 1;
    std::vector<vec3> way = gTown.rail[first].p;
    for (int end = 0; end < 2; end++) {
      std::reverse(way.begin(), way.end());
      for (;;) {
        const vec3 e = way.back();
        size_t k = way.size() - 1;
        while (k && gap(way[k], e) < 25) k--;
        const vec3 u = norm(flat(e - way[k]) + vec3{1e-4f, 0, 0});
        float best = -9;
        int id = -1;
        bool flip = false;
        for (size_t i = 0; i < gTown.rail.size(); i++) {
          const auto &r = gTown.rail[i].p;
          if (used[i] || r.size() < 2) continue;
          for (bool f : {false, true}) {
            const float g = gap(f ? r.back() : r.front(), e);
            if (g > 100) continue;  // a gap: under a road, where the map has none
            const size_t a = std::min<size_t>(r.size() - 1, 6);
            const float c = dot(norm(flat((f ? r[r.size() - 1 - a] : r[a]) - e)), u);
            if (c < (g < 1.5f ? .96f : .995f)) continue;
            const float s = c - (g > 1.5f ? 1 : 0) + std::min<size_t>(r.size(), 100) * 1e-4f;
            if (s > best) best = s, id = (int)i, flip = f;
          }
        }
        if (id < 0) break;
        used[id] = 1;
        std::vector<vec3> r = gTown.rail[id].p;
        if (flip) std::reverse(r.begin(), r.end());
        way.insert(way.end(), r.begin() + (gap(r[0], e) < 1.5f), r.end());
      }
    }
    const vec3 g = way.back() - way.front();
    if (g.x * to.x + g.z * to.y < 0) std::reverse(way.begin(), way.end());
    return way;
  }
  static size_t nearPoint(const std::vector<vec3> &w, vec2 at) {
    size_t o = 0;
    float bd = NEVER;
    for (size_t i = 0; i < w.size(); i++)
      if (const float d = gap(w[i], {at.x, 0, at.y}); d < bd) bd = d, o = i;
    return o;
  }
  void add(const std::vector<vec3> &way, vec2 ref, float v) {
    Line l;
    l.v = v;
    float along = 0;
    const size_t r = nearPoint(way, ref);
    for (size_t i = 0; i < way.size(); i++) {
      const vec3 p = way[i];
      along += i ? gap(p, way[i - 1]) : 0;
      if (i == r) l.ref = along;
      const bool flush = p.y < .3f && !gTown.bore(p.x, p.z) && !gTown.lidded(p.x, p.z) && Town::low(gTown.at(p.x, p.z));  // as townRails() lays them
      l.p.push_back(gTown.onLand(p) + vec3{0, flush ? .04f : p.y > .3f ? .27f : CURB + .23f, 0});
      l.d.push_back(along);
    }
    // the streets dip where they cross downtown and the rails with them: the train takes such a dip gently
    std::vector<float> y(l.p.size());
    for (size_t i = 0, a = 0, b = 0; i < l.p.size(); i++) {
      while (l.d[i] - l.d[a] > 13) a++;
      while (b + 1 < l.p.size() && l.d[b + 1] - l.d[i] < 13) b++;
      float sum = 0;
      for (size_t k = a; k <= b; k++) sum += l.p[k].y;
      y[i] = clampf(sum / (b - a + 1), l.p[i].y - .03f, l.p[i].y + .40f);
    }
    for (size_t i = 0; i < y.size(); i++) l.p[i].y = y[i];
    line.push_back(std::move(l));
  }
  // Streets that meet the tracks where the pack has no crossing, as downtown, where the real ones dip under the main line and those of the pack do not.
  void bare() {
    const size_t had = cross.size();
    for (int w : {CP, WEST, EAST, NORTH_W, SOUTH}) {
      const Line &l = line[w];
      for (size_t i = 1; i < l.p.size(); i++) {
        const vec3 a = l.p[i - 1], e = l.p[i] - a;
        if (a.x < gTown.x0 || a.z < gTown.z0 || a.x >= gTown.x1 || a.z >= gTown.z1) continue;
        for (int id : gTown.roadsIn[(size_t)gTown.iz(a.z) * gTown.nx + gTown.ix(a.x)]) {
          const TownRoad &r = gTown.road[id];
          if (r.dips && gTown.lidded(a.x, a.z)) continue;
          for (size_t k = 1; k < r.p.size(); k++) {
            const vec3 b = r.p[k - 1], f = r.p[k] - b;
            const float q = e.x * f.z - e.z * f.x;
            if (fabsf(q) < 1e-4f) continue;
            const float t = ((b.x - a.x) * f.z - (b.z - a.z) * f.x) / q, u = ((b.x - a.x) * e.z - (b.z - a.z) * e.x) / q;
            if (t < 0 || t > 1 || u < 0 || u > 1) continue;
            const vec3 at = a + e * t;
            if (const float dy = at.y - gTown.lift(at) - lerp(b.y, r.p[k].y, u); dy > 2.4f || dy < -1.5f) continue;
            const vec3 d = norm(flat(f));
            bool known = false;
            for (size_t c = 0; c < cross.size() && !known; c++) {
              Cross &o = cross[c];
              const float along = dot(flat(at - o.p), o.f), off = len(flat(at - o.p) - o.f * along);
              known = c < had ? gap(o.p, at) < 24 : fabsf(dot(o.f, d)) > .8f && fabsf(along) < 26 && off < 14;
              if (!known || c < had) continue;
              const float lo = std::min(-o.half, along), hi = std::max(o.half, along);  // another track of the same crossing, or the other half of the road
              o.p += o.f * ((lo + hi) * .5f), o.half = (hi - lo) * .5f;
              o.hw = std::max(o.hw, off + r.hw);
            }
            if (known) continue;
            Cross c;
            c.p = gTown.up({at.x, 0, at.z}), c.f = d, c.half = .1f, c.hw = r.hw, c.bare = true;
            cross.push_back(c);
          }
        }
      }
    }
  }
  void build() {
    built = true;
    if (!gTown.on || gTown.file != "london-on") return;
    const vec2 station{242, 290}, junction{2433, -305.3f};
    std::vector<vec3> w = trace({-120, 430}, {-1, 0}), e = trace({-250, 487}, {1, 0}), n = trace({4694, -2439}, {1, 0});
    add(trace({-215, -1137}, {1, 0}), {-215, -1137}, 11.2f);
    add(w, station, 16);
    add(e, station, 16);
    // the northern line leaves the main one at a switch east of the station
    n.erase(n.begin(), n.begin() + nearPoint(n, junction));
    std::vector<vec3> in(n.rbegin(), n.rend()), out(e.begin(), e.begin() + nearPoint(e, {2414, -301.6f}));
    in.insert(in.end(), w.begin() + nearPoint(w, junction) + 1, w.end());
    out.insert(out.end(), n.begin(), n.end());
    add(in, station, 16);
    add(out, station, 16);
    std::vector<vec3> s = trace({1443, 499}, {0, 1});
    s.erase(s.begin(), s.begin() + nearPoint(s, {3500, -270}));  // made up in the middle of the yard
    add(s, {1281, 108}, 9);
    for (auto &l : line)
      if (l.p.size() < 100) return line.clear();
    for (int a = 0; a < WAYS; a++)
      for (int b = 0; b < WAYS; b++) {
        same[a][b] = a == b ? 0 : NEVER;
        const Line &A = line[a], &B = line[b];
        for (size_t i = 0; i < B.p.size() && same[a][b] >= NEVER; i += 40)  // made of the same points
          for (size_t k = 0; k < A.p.size(); k++)
            if (A.p[k].x == B.p[i].x && A.p[k].z == B.p[i].z) {
              same[a][b] = A.d[k] - B.d[i];
              break;
            }
      }
    for (auto &t : gTown.thing) {
      if (!gTown.looks[t.look].is("type", "railcross")) continue;
      Cross c;
      c.p = gTown.up({t.p.x, 0, t.p.y});
      c.f = yawDir(t.yaw);
      c.half = t.len * .5f, c.hw = t.hw;
      cross.push_back(c);  // those without trains stand open, but need their gates drawn
    }
    bare();
    for (auto &c : cross)
      if (c.bare) {  // sidings count too: one gate before all of it
        float lo = -c.half, hi = c.half;
        for (auto &s : gCross.strip) {
          const vec3 d = flat(s.p - c.p);
          if (const float u = dot(d, c.f); fabsf(u) < 26 && len(d - c.f * u) < c.hw + 4) lo = std::min(lo, u), hi = std::max(hi, u);
        }
        c.p += c.f * ((lo + hi) * .5f), c.half = (hi - lo) * .5f + 1;
        c.p = gTown.up({c.p.x, 0, c.p.z});
      }
    for (auto &c : cross)
      for (int s : {0, 1}) c.gate[s] = gCross.gate(c.p, c.f, c.half, c.hw, s ? 1.f : -1.f), c.post[s] = Crossings::post(c.p, c.f, c.hw, s ? 1.f : -1.f, c.gate[s]);
    for (auto &c : cross)
      for (size_t i = 0; i < line.size(); i++) {
        float bd = c.half + 9, at = 0;
        for (size_t k = 0; k < line[i].p.size(); k++)
          if (const float d = gap(line[i].p[k], c.p); d < bd && fabsf(line[i].p[k].y - c.p.y) < 2.6f) bd = d, at = line[i].d[k];
        if (bd < c.half + 9) c.on.push_back({(int)i, at});
      }
    lanes.assign(gMap.lane.size(), {-1, 0, 0, 0});
    for (size_t i = 0; i < gMap.lane.size(); i++) {
      const Lane &l = gMap.lane[i];
      if (l.p.size() < 2 || l.p.size() != l.d.size()) continue;
      for (size_t c = 0; c < cross.size(); c++) {
        if (cross[c].on.empty() || gap(cross[c].p, l.p[0]) > l.len + 20) continue;
        for (size_t k = 1; k < l.p.size(); k++) {
          const vec3 a = flat(l.p[k - 1]), e = flat(l.p[k]) - a, w = flat(cross[c].p) - a;
          const float t = clampf(dot(w, e) / std::max(.01f, dot(e, e)), 0, 1), off = len(w - e * t);
          if (off < cross[c].hw + 1 && t > 0 && t < 1 && fabsf(dot(norm(e), cross[c].f)) > .8f) {
            const bool from = dot(e, cross[c].f) < 0;  // he comes from where f points
            lanes[i] = {(int)c, l.d[k - 1] + len(e) * t, cross[c].gate[from] + .8f, cross[c].gate[!from]};
          }
        }
      }
    }
  }

  // ---- the timetable ----
  static bool feastDay(int day) {
    int y, m, d;
    Env::dateOf(day, y, m, d);
    return m == 12 || (m == 11 && d > 20);
  }
  // Metres from where it stands, t real seconds after it came to a stand, dw how long it does.
  static float halting(float t, float v, float dw, bool back) {
    const float a = v > 12 ? .5f : .25f, td = v / a, half = v * td * .5f;
    if (t < -td) return -half + v * (t + td);
    if (t < 0) return -.5f * a * t * t;
    if (t < dw) return back ? -80 * (smooth(.13f, .42f, t / dw) - smooth(.62f, .91f, t / dw)) : 0;
    t -= dw;
    return t < td ? .5f * a * t * t : half + v * (t - td);
  }
  // ---- a train that has been shot at ----
  // The table stays what it is for everybody. A train that brakes only loses time on it, as long as he plays alone: all of it follows from the moment it was hit, so a replay shows the same.
  static constexpr float BRAKE = 1.1f, STAND = 75, START = 34;  // m/s2 of an emergency stop; seconds it stands and takes to get going again
  struct Mark {
    int car;
    vec3 p, n;  // in the frame of that car
    float r, t;  // t: when, a replay begins before it
  };
  struct Hurt {
    int id = -1, line = 0;
    std::vector<double> stop;               // when the brakes went on, in hours of the rail clock
    std::vector<Mark> mark;
    std::vector<std::pair<int, float>> burn;  // car, seconds of smoke left: over 25 there are flames
    bool rung = false;                        // the fire engine has been sent for
  };
  std::vector<Hurt> hurt;
  static inline uint32_t (*engine)(vec3 p, float flames) = nullptr;  // sends one there: set to Fires::call() where fire.h is known
  struct Struck {
    int run = -1, car = 0;
    vec3 p, n;
  };
  const Hurt *woundOf(int id) const {
    for (auto &h : hurt)
      if (h.id == id) return &h;
    return nullptr;
  }
  static float lost(float t, float v, float &rate) {  // seconds behind the table, t after the brakes went on
    rate = 1;
    if (t <= 0) return 0;
    const float T = std::max(1.f, v / BRAKE);
    if (t < T) return rate = 1 - t / T, t * t / (2 * T);
    if (t < T + STAND) return rate = 0, t - T * .5f;
    const float u = t - T - STAND, was = T * .5f + STAND;
    if (u < START) return rate = u / START, was + u - u * u / (2 * START);
    return was + START * .5f;
  }
  // How far a round gets before it goes into a train, or best.
  float ray(vec3 o, vec3 d, float best, Struck *hit = nullptr) const {
    for (int i = 0; i < runs; i++) {
      const Train &t = run[i];
      const float s = nearS[t.line];
      if (nearD[t.line] > 460 || t.head < s - 480 || t.tail() > s + 480) continue;
      for (int j = std::max(0, nearest(t, s + 480)); j <= std::min(t.n() - 1, nearest(t, s - 480)); j++) {
        if (const float m = t.mid(j); m < 10 || m > line[t.line].len() - 10) continue;
        const Pose q = pose(t, j);
        const vec3 e = q.c - o;
        const float along = dot(e, d);
        if (along < -12 || along > best + 12 || dot(e, e) - along * along > 150) continue;
        const quat Q = qbasis(q.f, {0, 1, 0});
        const vec3 a = qrot(qconj(Q), e * -1.f), v = qrot(qconj(Q), d);
        const auto box = [&](vec3 lo, vec3 up) {
          const float A[] = {a.x, a.y, a.z}, V[] = {v.x, v.y, v.z}, L[] = {lo.x, lo.y, lo.z}, U[] = {up.x, up.y, up.z};
          float t0 = 0, t1 = best;
          int k = -1;
          for (int c = 0; c < 3; c++) {
            if (fabsf(V[c]) < 1e-6f) {
              if (A[c] < L[c] || A[c] > U[c]) return;
              continue;
            }
            float x = (L[c] - A[c]) / V[c], y = (U[c] - A[c]) / V[c];
            if (x > y) std::swap(x, y);
            if (x > t0) t0 = x, k = c;
            t1 = std::min(t1, y);
          }
          if (t0 > t1 || t0 >= best) return;
          best = t0;
          if (hit) *hit = {i, j, a + v * t0, k == 0 ? vec3{-sgn(v.x), 0, 0} : k == 1 ? vec3{0, -sgn(v.y), 0} : vec3{0, 0, -sgn(v.z)}};
        };
        if (j < t.locos) {
          const float w = j ? -1.f : 1.f;  // the second one faces back
          box({-10.3f, .9f, -1.5f}, {10.3f, 1.75f, 1.5f}), box({-9.6f, 1.7f, -.95f}, {9.6f, 4.15f, .95f});
          box({std::min(w * 5.2f, w * 7.6f), 1.7f, -1.5f}, {std::max(w * 5.2f, w * 7.6f), 4.5f, 1.5f});
        } else {
          const int look = t.kind == COACHES ? (int)M_COACH : lookOf(t, j);
          box({-8.6f, .95f, -1.3f}, {8.6f, 1.22f, 1.3f});
          if (look == M_TANK)  // round
            box({-8, 2.05f, -1.36f}, {8, 3.45f, 1.36f}), box({-7.8f, 1.4f, -1.f}, {7.8f, 4.1f, 1.f});
          else if (look == M_HOPPER) {  // its ends slope
            box({-8.4f, 2.85f, -1.5f}, {8.4f, 4.2f, 1.5f}), box({-6.2f, 1.2f, -1.5f}, {6.2f, 2.9f, 1.5f});
            for (int i = 0; i < 3; i++) box({-6.9f - .7f * i, 1.55f + .55f * i, -1.5f}, {6.9f + .7f * i, 2.9f, 1.5f});
          } else {
            const float z = look == M_FLAT ? 1.24f : 1.5f;
            box({-8.6f, 1.2f, -z}, {8.6f, look == M_FLAT ? 3.65f : look == M_COACH ? 4.6f : 4.25f, z});
          }
        }
      }
    }
    return best;
  }
  // A round has gone into a car. size 0 a bullet, .3 one of 25 mm, 1 a shell.
  void struck(const Struck &s, float size) {
    if (s.run < 0) return;
    const Train &t = run[s.run];
    Hurt *h = const_cast<Hurt *>(woundOf(t.id));
    if (!h) {
      if (hurt.size() > 11) hurt.erase(hurt.begin());
      hurt.push_back({}), h = &hurt.back();
      h->id = t.id, h->line = t.line;
    }
    if (h->mark.size() > 79) h->mark.erase(h->mark.begin());
    h->mark.push_back({s.car, s.p, s.n, size > .9f ? .34f : size > 0 ? .10f : .022f, gTime});
    if (size <= 0) return;
    auto b = std::find_if(h->burn.begin(), h->burn.end(), [&](const std::pair<int, float> &q) { return q.first == s.car; });
    if (b == h->burn.end()) h->burn.push_back({s.car, 0.f}), b = h->burn.end() - 1;
    b->second = std::min(120.f, b->second + (size > .9f ? 80.f : 7.f));
    if (gEnv.live) return;  // among others the train is the same for everybody, and it does not know him
    const double now = gEnv.railDate() * 24.0 + gEnv.railHour();
    while (!h->stop.empty() && h->stop.back() > now) h->stop.pop_back();  // the clock has been set back
    const float past = h->stop.empty() ? NEVER : (float)(now - h->stop.back()) * 60 / Env::FAST;
    if (past > line[t.line].v / BRAKE + STAND + START) h->stop.push_back(now), h->rung = false, noiseAt(SX_SCRAPE, pose(t, s.car).c, 1, .45f);
  }
  void smoulder(float dt) {
    Rng &r = debris.r;
    for (auto &h : hurt)
      for (int i = 0; i < runs; i++)
        if (run[i].id == h.id && nearD[h.line] < 420)
          for (auto &b : h.burn) {
            if (b.second <= 0) continue;
            b.second -= dt;
            const Train &t = run[i];
            const Pose q = pose(t, b.first);
            if (gap(q.c, hero.p) > 420) continue;
            vec3 at = q.c + vec3{0, 3.2f, 0};
            for (auto &m : h.mark)
              if (m.car == b.first && m.r > .05f) at = q.c + qrot(qbasis(q.f, {0, 1, 0}), m.p);  // out of the last hole
            if (engine && !h.rung && fabsf(t.v) < .1f && !h.stop.empty() && b.second > 25) h.rung = true, engine(gTown.up({at.x, 0, at.z}), .6f);  // once it stands, or the engine would drive to where it was
            const vec3 v = norm(flat(q.f)) * t.v;
            if (b.second > 25 && r.chance(.5f)) fx.fire(at + vec3{r.r(-.5f, .5f), r.r(0, .5f), r.r(-.5f, .5f)}, v + vec3{0, r.r(1.5f, 3.f), 0}, r.r(.6f, 1.2f), .6f);
            if (r.chance(b.second > 25 ? .40f : .10f)) fx.smoke(at + vec3{0, .8f, 0}, v * .7f + vec3{r.r(-.4f, .4f), 2.4f, r.r(-.4f, .4f)}, b.second > 25 ? 2.6f : 1.f, .9f, 5);
          }
  }

  void table(float hour) {
    const int day = gEnv.railDate();
    float slot[MOST], own[MOST], pace[MOST];  // the head of each by the table, and with nobody in its way: where and how fast
    struct Lead {
      int run, line;
      float tail, was, v;  // was: the tail by the table
    } lead[MOST];  // who is late, also past the end of its line: nobody behind it may jump forward when it is gone
    int leads = 0;
    runs = 0;
    int n;
    const Entry *e = plan(n);
    const float sec = 60 / Env::FAST;  // real seconds in a game hour
    for (int i = 0; i < n; i++)
      for (int k = -1; k < 2 && runs < MOST; k++) {  // no journey takes longer than a day
        const Line &l = line[e[i].way];
        const bool feast = e[i].way == CP && e[i].at == 20.3f && feastDay(gEnv.live ? gEnv.day : day + k);
        const int id = (day + k) * n + i;
        float t = (hour - k * 24 - (feast ? FEAST : e[i].at)) * sec;
        const float due = t;
        float slow = 1;
        if (const Hurt *h = gEnv.live ? nullptr : woundOf(id))
          for (double at : h->stop) {
            float rate;
            t -= lost((float)(day * 24.0 + hour - at) * sec, l.v, rate), slow *= rate;
          }
        const float dw = feast ? 70 : e[i].off < 0 ? -e[i].off : (e[i].off - e[i].at) * sec;
        Train q;
        q.line = e[i].way, q.id = id, q.entry = i;
        q.kind = feast ? HOLIDAY : e[i].no ? COACHES : FREIGHT;
        q.locos = q.kind == FREIGHT ? 2 : 1, q.cars = feast ? 14 : e[i].cars;
        q.head = 0;
        const bool stands = feast || e[i].off != 0;
        const float at = l.ref + (!stands ? 0 : feast ? -q.mid(STAGE) : q.tail() * (e[i].no ? -.5f : -.4f)) - (e[i].no == 79 ? 90 : 0);  // 79 comes in close behind 87
        q.head = at + (stands ? halting(t, l.v, dw, e[i].off < 0) : l.v * t);
        q.v = stands ? (halting(t + .1f, l.v, dw, e[i].off < 0) - halting(t - .1f, l.v, dw, e[i].off < 0)) * 5 : l.v;
        q.v *= slow;
        const float table_ = at + (stands ? halting(due, l.v, dw, e[i].off < 0) : l.v * due);
        const bool there = q.head > 0 && q.tail() < l.len();
        if (t < due && leads < MOST) lead[leads++] = {there ? runs : -1, q.line, q.tail(), table_ - (q.head - q.tail()), q.v};
        if (there) slot[runs] = table_, own[runs] = q.head, pace[runs] = q.v, run[runs++] = q;
      }
    for (int pass = 0; leads && pass < 3; pass++)  // who comes behind one that is late, on any line over the same rails, slows down and stays 60 m behind it, or as near as the table has them
      for (int i = 0; i < runs; i++) {
        float head = own[i], v = pace[i];
        for (int k = 0; k < leads; k++) {
          const Lead &o = lead[k];
          const float to = same[run[i].line][o.line], gap_ = o.was + to - slot[i];
          if (o.run == i || to >= NEVER || gap_ <= 0) continue;
          const float G = std::min(60.f, gap_), B = std::min(120.f, gap_ - G), lim = o.tail + to - G, x = own[i] - (lim - B);
          if (x <= 0) continue;
          const float free_ = B > .1f ? expf(-x / B) : 0;
          if (lim - B * free_ < head) head = lim - B * free_, v = pace[i] * free_ + o.v * (1 - free_);
        }
        if (head >= own[i]) continue;
        run[i].head = head, run[i].v = v;
        int k = 0;
        while (k < leads && lead[k].run != i) k++;
        if (k == MOST) continue;
        lead[k] = {i, run[i].line, run[i].tail(), slot[i] - (run[i].head - run[i].tail()), v};
        leads = std::max(leads, k + 1);
      }
  }
  vec3 on(const Line &l, float s) const {
    s = clampf(s, 0, l.len());
    const size_t k = std::min(l.d.size() - 1, std::max<size_t>(1, std::lower_bound(l.d.begin(), l.d.end(), s) - l.d.begin()));
    const float e = l.d[k] - l.d[k - 1];
    return lerp(l.p[k - 1], l.p[k], e > 1e-4f ? (s - l.d[k - 1]) / e : 0);
  }
  struct Pose {
    vec3 c, f;  // f: along, with its rise
  };
  Pose pose(const Train &t, int i) const {
    const Line &l = line[t.line];
    const float s = t.mid(i), h = i < t.locos ? 7.f : 6.f;
    const vec3 a = on(l, s - h), b = on(l, s + h);
    return {(a + b) * .5f, norm(b - a)};
  }
  static float dist(const Line &l, vec3 p, float &s) {  // to the line, and where along it that is
    float bd = NEVER;
    for (size_t k = 0; k < l.p.size(); k += 4)
      if (const float d = gap(l.p[k], p); d < bd) bd = d, s = l.d[k];
    return bd;
  }
  // Gates begin to fall 14 s before the engine and rise behind the last car.
  float shutAt(const Cross &c) const {
    float k = 0;
    for (auto &q : c.on)
      for (int i = 0; i < runs; i++)
        if (run[i].line == q.first) {
          const float v = line[q.first].v, to = q.second - run[i].head, past = run[i].tail() - q.second;
          k = std::max(k, std::min(sat((v * 14 - to) / (v * 4)), sat(1 - (past - 5) / (v * 3))));
        }
    return k;
  }

  // ---- what others ask ----
  // For a driver whose bumper is at s on the first of his next lanes: metres to where he has to stop, NEVER when he need not. gapTo, vTo: of who drives ahead: nobody waits on the
  // rails for a queue to move.
  float halt(const int *plan, int n, float s, float v, float gapTo, float vTo, float body) const {
    if (lanes.empty()) return NEVER;
    const float far_ = std::max(50.f, v * v * .25f + v * 1.5f);
    float off = -s;
    for (int k = 0; k < n && plan[k] >= 0 && off < far_; k++) {
      if (const auto &q = lanes[plan[k]]; q.first >= 0) {
        const Cross &c = cross[q.first];
        const float d = off + q.second - q.stop;
        if (d > -1.5f && d < far_) {
          if (c.shut > .02f && v * v / (2 * std::max(d, .1f)) < 6) return std::max(d, 0.f);
          if (vTo < 2.5f && gapTo > d && gapTo < d + q.stop + q.clear + body + 1 && v * v / (2 * std::max(d, .1f)) < 4) return std::max(d, 0.f);
        }
      }
      off += gMap.lane[plan[k]].len;
    }
    return NEVER;
  }
  bool on(int id, float a, float b) const {  // are the rails between these two places of a lane?
    return id >= 0 && id < (int)lanes.size() && lanes[id].first >= 0 && b > lanes[id].second - lanes[id].stop && a < lanes[id].second + lanes[id].clear;
  }
  // Metres somebody on this lane can go back before he is on the rails. rear: where his back is.
  float behind(int id, float rear) const {
    if (id < 0 || id >= (int)lanes.size() || lanes[id].first < 0) return NEVER;
    const float d = rear - lanes[id].second - lanes[id].clear;
    return d < -2 * lanes[id].clear ? NEVER : std::max(0.f, d);
  }
  // The train that keeps a crossing shut. left: real seconds until its last car is over, below 0 when it stands.
  const Train *blocks(const Cross &c, float &left) const {
    const Train *o = nullptr;
    left = 0;
    for (auto &q : c.on)
      for (int i = 0; i < runs; i++)
        if (const Train &t = run[i]; t.line == q.first && t.head > q.second - 14 * line[q.first].v && t.tail() < q.second) o = &t, left = fabsf(t.v) < 1 || t.v < 0 ? -1 : (q.second - t.tail()) / line[q.first].v;
    return o;
  }
  static const Entry *nextOut(float hour) {  // the next passenger train to leave
    int n;
    const Entry *e = plan(n), *o = nullptr;
    for (int k = 0; k < 2 && !o; k++, hour = -1)
      for (int i = 0; i < n; i++)
        if (e[i].no && e[i].no != 83 && e[i].off > hour && (!o || e[i].off < o->off)) o = e + i;
    return o;
  }
  bool bars(vec3 p, vec3 dir) const {  // somebody on foot: wait here?
    for (auto &c : cross) {
      if (c.shut < .1f || fabsf(p.x - c.p.x) > 30 || fabsf(p.z - c.p.z) > 30) continue;
      if (gCross.brink(p, dir)) return true;
    }
    return false;
  }
  // Is there a train within r of p? out: the way out of it. front: before the engine. V: how fast it goes, along f.
  bool touch(vec3 p, float r, vec3 &out, bool &front, vec3 &vel) const {
    for (int i = 0; i < runs; i++) {
      if (!close[i]) continue;
      const Train &t = run[i];
      const int k = std::max(0, std::min(t.n() - 1, nearest(t, nearS[t.line])));
      for (int j = std::max(0, k - 2); j <= std::min(t.n() - 1, k + 2); j++) {
        const Pose q = pose(t, j);
        const vec3 f = norm(flat(q.f)), n{-f.z, 0, f.x}, d = p - q.c;
        const float u = dot(d, f), w = dot(d, n), L = (j < t.locos ? LOCO : CAR) * .5f - (j ? 0 : .5f);
        if (d.y > 4.3f || d.y < -2 || fabsf(u) > L + r || fabsf(w) > 1.55f + r) continue;
        vel = f * t.v;
        front = !j && u > L - 1.2f;
        out = n * (sgn(w) * (1.55f + r - fabsf(w)));
        return true;
      }
    }
    return false;
  }
  static int nearest(const Train &t, float s) {
    const float back = t.head - s;
    return (int)floorf(back < t.locos * LOCO ? back / LOCO : t.locos + (back - t.locos * LOCO) / CAR);
  }
  bool close[MOST] = {};
  float nearS[8] = {}, nearD[8] = {};

  // ---- each tick, before the vehicles move ----
  void step(float dt) {
    if (!built) build();
    if (line.empty()) return;
    table(gEnv.railHour());
    const vec3 me = hero.p;
    if (tick % 30 == 0)
      for (size_t i = 0; i < line.size(); i++) nearD[i] = dist(line[i], me, nearS[i]);
    for (int i = 0; i < runs; i++) close[i] = nearD[run[i].line] < 160 && run[i].head > nearS[run[i].line] - 160 && run[i].tail() < nearS[run[i].line] + 160;
    if (tick % 4 == 0) {
      said = -1;
      for (size_t i = 0; i < cross.size(); i++) {
        Cross &c = cross[i];
        const float d = gap(c.p, me);
        c.shut = d < 700 ? shutAt(c) : 0;
        const bool now = c.shut > 0;
        if (now && !c.was && d < 60) said = (int)i;
        c.was = now;
        if (now && d < 110 && (c.ring -= 4 * dt) <= 0) c.ring = .42f, noiseAt(SX_BELL, c.p + vec3{0, 3, 0}, .16f, .62f);
      }
    }
    rattle(me);
    sounds(me, dt);
    if (!hurt.empty()) smoulder(dt);
    const int was = beneath;
    if (beneath) beneath--;
    for (int i = 0; i < runs; i++)
      if (close[i]) shove(run[i], me);
    if (was == 60 && beneath == 59 && hero.veh >= 0) through(cars.v[hero.veh]);  // out from under it just now
    tick++;
  }
  // Along open track, tie by tie. The springs of a car do the rest, see underWheel(); two wheels get a knock from here, never one that throws the rider.
  void ties(Vehicle &c, vec3 f, float v) {
    const VehSpec &s = c.s();
    const bool two = s.cls == VC_MOTO || s.cls == VC_BICYCLE, mine = c.driver == DR_PLAYER;
    const float low = c.p.y - s.half.y * (two ? 0.f : .5f);
    for (int k : {0, 1}) {
      vec3 q = c.p + f * (k ? s.axF : s.axR);
      q.y = low;
      float a, w, a0, w0;
      if (!gTies.at(q, a, w) || !gTies.at(q - c.v * dt_, a0, w0) || fabsf(a - a0) > 2) continue;
      const bool rail = (fabsf(w) < .72f) != (fabsf(w0) < .72f), tie = floorf(a / Ties::STEP) != floorf(a0 / Ties::STEP);
      if (!rail && !tie) continue;
      const float hard = rail ? 1.f : .55f, go = sat(v / 11);
      noiseAt(SX_CURB, q, (.05f + .22f * go) * hard * (mine ? 1 : .6f), (two ? 1.1f : .75f) + .05f * k);
      if (mine) c.jolt = std::max(c.jolt, (.05f + .075f * go) * hard);
      if (!two || c.mode != VM_SIM || !c.contact[k ? 0 : 2]) continue;
      Bike &b = gBikes[c.id];
      const int n = (int)floorf(a / Ties::STEP);
      const float odd = .6f + .8f * Crossings::hash(n * 2 + k);  // no two alike
      b.vy = std::max(b.vy, (.16f + .30f * go) * hard * odd);
      b.thV += (k ? 1.f : -1.f) * (.10f + .22f * go) * hard * odd;
      b.s -= b.s * (rail ? .02f : .007f);
    }
  }
  // Over the rails: a clunk and a small kick for every axle, by speed and by the state of the crossing. The rest is the springs' work, see underWheel(). For two wheels it is noise and a
  // shake: they follow the ground stiffly, and a bump of 3 cm would throw them.
  void rattle(vec3 me) {
    for (auto &c : cars.v) {
      if (!c.on || fabsf(c.p.x - me.x) > 60 || fabsf(c.p.z - me.z) > 60) continue;
      const vec3 f = c.fwd();
      const float v = fabsf(dot(c.v, f));
      if (v > .8f) ties(c, f, v);
      if (v < .5f || !gCross.near(c.p.x, c.p.z) || c.p.y > terrainY(c.p.x, c.p.z) + 1.5f) continue;
      const VehSpec &s = c.s();
      for (float ax : {s.axF, s.axR}) {
        const vec3 q = c.p + f * ax;
        const float k = gCross.passed(q - c.v * dt_, q);
        if (k <= 0) continue;
        const bool car = s.cls == VC_CAR, mine = c.driver == DR_PLAYER;
        noiseAt(SX_CURB, q, (.05f + .55f * k * sat(v / 17)) * (car ? 1 : .6f) * (mine ? 1 : .6f), (car ? s.mass > 4000 ? .6f : .78f : 1.15f) + .06f * k);
        if (k * v > 12) noiseAt(SX_THUD, q, .35f * sat(k * v / 25), .6f);
        if (mine) c.jolt = std::max(c.jolt, std::min(.14f, k * v * .008f));
        if (!car || c.mode != VM_SIM || !(c.contact[0] || c.contact[1] || c.contact[2] || c.contact[3])) continue;
        const float dv = k * std::min(.34f, .04f + .018f * v);
        c.v.y += dv * .5f;
        c.w += ::cross(f * ax, vec3{0, 1, 0}) * (dv * .5f / 2.2f);
      }
    }
  }
  static constexpr float dt_ = 1 / 120.f;
  // He is out from under it. Counts on the far side of a moving train, once for each.
  void through(const Vehicle &c) {
    for (int i = 0; i < runs; i++) {
      const Train &t = run[i];
      if (t.id != over_ || !close[i]) continue;
      const Pose q = pose(t, std::max(0, std::min(t.n() - 1, nearest(t, nearS[t.line]))));
      const vec3 f = norm(flat(q.f));
      if (dot(c.p - q.c, vec3{-f.z, 0, f.x}) * side_ > 0 || fabsf(t.v) < 3 || paid == t.id || c.wrecked) return;
      paid = t.id;
      hero.cash += 500;
      gDash.say("UNDER THE TRAIN", "+$500");
      return;
    }
  }
  void sounds(vec3 me, float dt) {
    for (int i = 0; i < runs; i++) {
      const Train &t = run[i];
      const Line &l = line[t.line];
      if (nearD[t.line] > 1500 || t.head < 0 || t.tail() > l.len()) continue;
      snd.run(RUN_WHEELS, on(l, clampf(nearS[t.line], t.tail(), t.head)), fabsf(t.v));
      snd.run(RUN_LOCO, on(l, t.head - LOCO * .5f) + vec3{0, 3, 0}, std::max(.02f, fabsf(t.v)));
    }
    for (size_t i = 0; i < line.size(); i++) {
      const Train *t = nullptr;
      for (int k = 0; k < runs; k++)
        if (run[k].line == (int)i && (!t || fabsf(run[k].head - nearS[i]) < fabsf(t->head - nearS[i]))) t = &run[k];
      if (!t || nearD[i] > 4000) continue;
      if (lastId[i] == t->id && t->head - lastHead[i] < 50)
        for (auto &c : cross)
          for (auto &q : c.on)
            if (q.first == (int)i && lastHead[i] < q.second - 17 * line[i].v && t->head >= q.second - 17 * line[i].v && gap(c.p, me) < 4000 && !c.bare) noiseAt(SX_LOCO, on(line[i], t->head) + vec3{0, 4, 0}, 1.2f, i ? 1.06f : 1);
      lastId[i] = t->id, lastHead[i] = t->head;
    }
    if ((clatter -= dt) > 0) return;
    clatter = 1.15f;
    float slowest = 99;
    for (int i = 0; i < runs; i++)
      if (close[i] && fabsf(run[i].v) > 1) {
        const Train &t = run[i];
        slowest = std::min(slowest, fabsf(t.v));
        noiseAt(SX_WHEELS, on(line[t.line], clampf(nearS[t.line], t.tail(), t.head)) + vec3{0, .6f, 0}, .75f * sat(fabsf(t.v) / 8), lerp(.85f, 1.05f, fabsf(t.v) / 15));
      }
    if (slowest < 99) clatter = std::min(3.f, CAR / slowest);  // one car after the other over the joint
  }
  // Between the wheels of a wagon there is room for a car lower than its floor.
  static constexpr float BOGIE = 4.3f, FLOOR = 1.10f;  // metres from the end of a wagon to where its wheels end; above the rails, which lie 4 to 10 cm above the road
  static bool low(const Vehicle &c) { return c.s().cls == VC_CAR && c.s().cy + c.s().half.y < 1.2f && c.up().y > .9f; }
  static float top(const Vehicle &c) {
    float y = -NEVER;
    for (float x : {-.7f, .2f}) for (float z : {-.5f, .5f}) y = std::max(y, c.at({x, c.s().cy + c.s().half.y, z}).y);
    return y;
  }
  int beneath = 0, side_ = 0, over_ = -1, paid = -1;  // his car: ticks since it was last under a wagon, counted down; the side it came from; which train; the last one that paid
  float pressed = 0;  // how far the floor has pushed his roof in on this pass
  // There is a hand of air at best, and nobody comes over the rails that level: it always takes some roof along, and more when the springs lift him. He can drive on.
  void roof(Vehicle &c, float high) {
    const VehSpec &s = c.s();
    const float lift = std::max(0.f, high + .09f), want = std::min(.16f + lift * .6f, .20f);
    if (want > pressed + .015f) {
      float full = 0;
      for (float x : {-.65f, -.2f, .25f}) {
        const vec3 at{x, s.cy + s.half.y, .42f};  // the half beside him: over his own head there is no room, it would come through
        dent(c, -1, at, {0, -1, 0}, want + latticeAt(s, c.d, at).y, full);  // what the one beside it has not pushed in already
      }
      c.health = std::max(std::min(c.health, .45f), c.health - (want - pressed) * .5f);
      pressed = want;
    }
    if (lift > .12f && !(c.broken >> VP_GLASS_F & 1)) {  // crushed: the screens go with it
      for (int g : {VP_GLASS_F, VP_GLASS_R}) tearOff(c, g, c.v * .1f + vec3{0, 1, 0});
      noiseAt(SX_CRASH, c.p, .6f, .8f);
    }
    if (c.sndT[2] > 0) return;
    c.sndT[2] = .035f;
    const vec3 at = c.at({debris.r.r(-.6f, .4f), s.cy + s.half.y, debris.r.r(-.5f, .5f)});
    fx.sparks(at, c.v * .5f, 6 + (int)(lift * 60));
    noiseAt(SX_SCRAPE_CAR, at, .4f + want, debris.r.r(.9f, 1.1f));
  }
  // Hit by thousands of tons: the whole side that is struck goes in, not one spot of it. dir: the way it is pushed, wide: half the width that is struck. Over 40 km/h nothing of it drives on.
  void crush(Vehicle &c, vec3 at, vec3 dir, float wide, float bang) {
    static std::map<uint32_t, float> last;  // when each was hit: what is thrown off and pulled back by its other half is not hit anew
    if (last.size() > 200) last.clear();
    if (const auto q = last.find(c.gen); q != last.end() && gTime - q->second < 1.5f) return;
    last[c.gen] = gTime;
    cars.hurt(c.id, at, dir, clampf((bang - 2) * .075f, .05f, std::max(.05f, c.health - .05f)) / (armoured(c.kind) ? 1.f : frail(c.kind)));  // the last bit stays: it smokes and stutters instead of blowing up at once
    if (c.id == hero.veh && hero.mode == PM_BIKE) hero.hurt(bang > 8 ? 9 : bang * .09f);  // as on foot, see rails()
    if (c.id == hero.veh && hero.mode == PM_CAR && !armoured(c.kind)) hero.hurt(clampf((bang - 5) * .055f, 0, .85f) * (c.s().mass > 4000 ? .5f : 1));  // who sits in it feels it: at 60 km/h he is lucky to get out
    if (c.wrecked || c.s().cls != VC_CAR || armoured(c.kind) || bang < 5) return;
    const vec3 m = qrot(qconj(c.q), dir), side{-dir.z, 0, dir.x};
    const float depth = clampf((bang - 4) * .06f, .05f, .7f);
    float full = 0;
    for (int go = 0; go < 3; go++)  // in passes: the skin spreads each push over its neighbours
      for (float a : {0.f, -.7f, .7f, -.35f, .35f})
        for (float y : {-.25f, .35f}) dent(c, -1, c.local(at + side * (a * wide) + vec3{0, y, 0}), m, depth / 3, full);
    if (bang < 9) return;
    for (int p = VP_GLASS_F; p < VP_WHEEL_FL; p++)
      if (!(c.broken >> p & 1)) tearOff(c, p, dir * 3.f + vec3{0, 2, 0});
    for (int b : {VP_BUMP_F, VP_BUMP_R}) c.loose |= 1u << b;
    if (bang > 11)  // and without the wheels of that side it goes nowhere
      for (int w = 0; w < 4; w++)
        if (const vec3 h = wheelHub(c.kind, w, 0, nullptr); fabsf(m.z) > fabsf(m.x) ? h.z * m.z < 0 : h.x * m.x < 0)
          if (!(c.broken >> (VP_WHEEL_FL + w) & 1)) tearOff(c, VP_WHEEL_FL + w, dir * 4.f + vec3{0, 3, 0});
    fx.dust(at, dir * 2.f, 1);
    fx.sparks(at, dir * 5.f, 40);
  }
  // Whatever stands on the rails is thrown aside; whoever drives into the side of a train stops there.
  void shove(const Train &t, vec3 me) {
    const int k = nearest(t, nearS[t.line]);
    for (int j = std::max(0, k - 7); j <= std::min(t.n() - 1, k + 7); j++) {
      const Pose q = pose(t, j);
      const vec3 f = norm(flat(q.f)), n{-f.z, 0, f.x};
      const float L = (j < t.locos ? LOCO : CAR) * .5f;
      for (auto &c : cars.v) {
        if (!c.on || (c.guest && !c.wrecked) || fabsf(c.p.x - q.c.x) > 20 || fabsf(c.p.z - q.c.z) > 20) continue;
        const vec3 d = c.p - q.c, cf = flat(c.fwd()), cr = flat(c.right()), h = c.s().half;
        if (d.y > 4 || d.y < -2.5f) continue;
        const float u = dot(d, f), w = dot(d, n), eu = fabsf(dot(cf, f)) * h.x + fabsf(dot(cr, f)) * h.z, ew = fabsf(dot(cf, n)) * h.x + fabsf(dot(cr, n)) * h.z;
        const float pu = L + eu - fabsf(u), pw = 1.55f + ew - fabsf(w), s = sgn(w);
        if (pu <= 0 || pw <= 0) continue;
        const float high = top(c) - q.c.y - FLOOR;
        if (j >= t.locos && low(c) && high < (pw > .5f ? .6f : .25f)) {  // deep under it he is not thrown back out for a bounce
          const float room = L - BOGIE - eu - fabsf(u);
          const bool his = cars.culprit(c) == DR_PLAYER;
          if (room > 0) {
            if (his && (!beneath || over_ != t.id)) side_ = w > 0 ? 1 : -1, over_ = t.id;
            if (his && !beneath) pressed = 0;
            if (his) beneath = 60;
            if (his && fabsf(w) < 1.5f && len(c.v) > 4) roof(c, high);
            if (high > 0 && fabsf(w) < 1.3f) c.p.y -= std::min(high, .02f), c.v.y = std::min(c.v.y, 0.f);  // the floor holds him down
            continue;
          }
          if (pw > .5f) {  // the wheels reach him: they take him along, and he slides out to the nearer side
            if (c.mode == VM_RAIL) c.lane = -1, c.in = VehCtl(), c.in.brk = 1;
            c.mode = VM_SIM, c.idle = 0;
            const float a = sgn(u), bang = (dot(c.v, f) - t.v) * a;
            c.p -= f * (a * std::min(-room, .15f));
            if (bang > 0) c.v -= f * (bang * a);
            if (const float o = 3 - dot(c.v, n) * s; o > 0 && fabsf(t.v) > 1) c.v += n * (s * o);
            if (bang < 3) {  // a brush at the way out still counts
              if (his && beneath) beneath = 60;
              continue;
            }
            if (his) beneath = 0, paid = t.id;  // nothing for one it has hit
            const vec3 at = c.p + f * (a * eu) + vec3{0, .6f, 0};
            crush(c, at, f * -a, ew, bang + 3);  // under the wheels it is worse than before the engine
            gEvents.push(EV_CRASH, at, bang, c.id, -1);
            noiseAt(SX_CRASH, at, 1, .55f);
            continue;
          }
        }
        if (c.mode != VM_SIM) {
          if (c.mode == VM_RAIL) c.lane = -1, c.in = VehCtl(), c.in.brk = 1;
          c.mode = VM_SIM;
        }
        c.idle = 0;
        float bang;
        const bool ahead = !j && u > L - 2;
        const vec3 at = c.p - (ahead ? f * eu : n * (s * ew)) + vec3{0, .8f, 0};
        if (ahead) {
          bang = t.v - dot(c.v, f);
          c.p += f * std::min(pu, .15f);
          if (bang > 0) c.v += f * bang + n * (s * std::min(4.f, bang * .4f)), c.w.y += s * bang * .08f;
        } else {
          bang = -dot(c.v, n) * s;
          c.p += n * (s * std::min(pw, .12f));
          if (bang > 0) c.v += n * (s * bang * 1.15f);
          c.v += f * ((t.v - dot(c.v, f)) * .01f);
        }
        if (bang < 3) continue;
        if (cars.culprit(c) == DR_PLAYER) paid = t.id;
        crush(c, at, ahead ? f : n * s, std::min(ahead ? ew : eu, 1.5f), bang);
        gEvents.push(EV_CRASH, at, bang, c.id, -1);
        noiseAt(SX_CRASH, at, sat(bang / 14), .7f);
      }
    }
  }

  // ---- what they look like. Origin on the rails, x forwards ----
  enum { M_LOCO, M_LOCO2, M_BOX, M_TANK, M_HOPPER, M_FLAT, M_COACH, M_COACHIN, M_COACHLIT, M_LAMPS, M_LAMPS2, M_OPEN, M_ALL };
  GpuMesh mesh[M_ALL];
  bool shaped = false;
  // Which wagon car j of a freight train is, and in what colour.
  static int lookOf(const Train &t, int j, int *paint = nullptr) {
    Rng r((uint32_t)(t.id * 131 + j * 17 + t.line));
    const int look = t.kind == HOLIDAY ? j == STAGE ? M_OPEN : M_BOX : M_BOX + ((t.id + j / 5) % 3 ? r.i(4) : 2 + r.i(2) * (r.f() < .8f));
    if (paint) *paint = r.i(8);
    return look;
  }
  static void under(MB &m, float L, bool engine = false) {  // floor, bogies, couplers. Between the bogies of a wagon there is just room for a very low car, see low()
    m.st = S(0x26262a, M_METAL, .85f);
    if (engine)
      m.bbox({-L, .95f, -1.3f}, {L, 1.2f, 1.3f});
    else {
      const float x = CAR * .5f - BOGIE;
      for (float s : {-1.f, 1.f}) m.bbox({std::min(s * x, s * L), .95f, -1.3f}, {std::max(s * x, s * L), 1.2f, 1.3f});
      m.bbox({-x, FLOOR, -1.3f}, {x, 1.22f, 1.3f});
    }
    if (engine)
      m.bbox({-L - .5f, .85f, -.15f}, {L + .5f, 1.05f, .15f});
    else
      for (float s : {-1.f, 1.f}) m.bbox({std::min(s * (L - 3), s * (L + .5f)), .85f, -.15f}, {std::max(s * (L - 3), s * (L + .5f)), 1.05f, .15f});
    for (float s : {-1.f, 1.f}) {
      const float x = s * (L - 2.3f);
      for (float z : {-.82f, .82f}) {
        m.st = S(0x2c2826, M_METAL, .9f);
        m.bbox({x - 1.35f, .35f, z * 1.2f - .09f}, {x + 1.35f, .75f, z * 1.2f + .09f});
        m.st = S(0x5a5450, M_METAL, .5f, 0, .4f);
        for (float e : {-.9f, .9f}) m.cyl({x + e, .46f, z - .07f}, {x + e, .46f, z + .07f}, .46f, .46f, 12);
      }
    }
  }
  static void bulb(MB &m, vec3 p, unsigned c, float r) {
    m.st = S(c, M_GLOW, .5f, .8f);
    m.ball(p, {r, r, r}, 4, 2);
  }
  void shape() {
    shaped = true;
    for (int i = 0; i < M_ALL; i++) {
      Mesh d;
      MB m(&d);
      if (i == M_LOCO || i == M_LOCO2) {  // hood unit, invented colours
        const Finish A = S(i == M_LOCO ? 0x7a2420 : 0x3a4a5c, M_METAL, .5f, 0, .15f), B = S(0xd8c890, M_PLAIN, .5f), G = S(0x14181c, M_METAL, .15f, 0, .8f);
        under(m, 10.4f, true);
        m.st = A;
        m.bbox({-10.2f, 1.2f, -1.5f}, {10.2f, 1.75f, 1.5f});
        m.bbox({-9.6f, 1.75f, -.95f}, {5.2f, 4.15f, .95f});
        m.bbox({5.2f, 1.75f, -1.5f}, {7.6f, 4.5f, 1.5f});
        m.bbox({7.6f, 1.75f, -.95f}, {9.7f, 3.1f, .95f});
        m.st = B;
        for (float z : {-1.51f, 1.51f}) m.bbox({-10.2f, 1.42f, z - .01f}, {10.2f, 1.58f, z + .01f});
        m.bbox({10.2f, .5f, -1.4f}, {10.45f, 1.3f, 1.4f});
        m.st = G;
        m.bbox({7.58f, 3.3f, -1.3f}, {7.64f, 4.2f, -.1f}), m.bbox({7.58f, 3.3f, .1f}, {7.64f, 4.2f, 1.3f});
        for (float z : {-1.51f, 1.51f}) m.bbox({5.6f, 3.3f, z - .02f}, {7.2f, 4.2f, z + .02f});
        m.st = S(0x202226, M_METAL, .8f);
        for (float x = -9; x < -4; x += 1.5f) m.cyl({x, 4.1f, 0}, {x, 4.3f, 0}, .6f, .6f, 12);
        m.bbox({-2, 4.15f, -.5f}, {1.5f, 4.4f, .5f});
        for (float z : {-.96f, .96f})
          for (float x = -8.6f; x < 4; x += 1.4f) m.bbox({x, 2.1f, z - .02f}, {x + 1.1f, 3.7f, z + .02f});
        m.st = S(0xc8c8c4, M_METAL, .4f);
        for (float z : {-1.45f, 1.45f}) m.bbox({-10, 2.65f, z - .02f}, {5.2f, 2.7f, z + .02f});
        m.st = S(0xfff4d8, M_GLOW, .3f, .9f);
        for (float z : {-.2f, .2f}) m.cyl({7.6f, 4.35f, z}, {7.7f, 4.35f, z}, .12f, .12f, 10);
      }
      if (i == M_BOX || i == M_OPEN) {
        under(m, 8.6f);
        m.st = S(0xb8b8b8, M_CARPAINT, .8f);
        if (i == M_BOX) {
          m.bbox({-8.5f, 1.2f, -1.48f}, {8.5f, 4.3f, 1.48f});
          for (float z : {-1.5f, 1.5f})
            for (float x = -8.2f; x < 8.4f; x += 1.02f) m.bbox({x, 1.25f, z - .03f}, {x + .12f, 4.2f, z + .03f});
          m.st = S(0x8a8a8a, M_CARPAINT, .8f);
          for (float z : {-1.55f, 1.55f}) m.bbox({-1.6f, 1.4f, z - .03f}, {1.6f, 4.05f, z + .03f});
        } else {  // the stage: open on both sides, warm inside, a band
          m.bbox({-8.5f, 1.2f, -1.48f}, {-5.5f, 4.3f, 1.48f}), m.bbox({5.5f, 1.2f, -1.48f}, {8.5f, 4.3f, 1.48f});
          m.bbox({-5.5f, 4.1f, -1.48f}, {5.5f, 4.3f, 1.48f}), m.bbox({-5.5f, 1.2f, -1.48f}, {5.5f, 1.35f, 1.48f});
          m.st = S(0xffe8c0, M_GLOW, .5f, .10f);
          m.bbox({-5.5f, 4.02f, -1.2f}, {5.5f, 4.1f, 1.2f});
          for (float x : {-5.49f, 5.46f}) m.bbox({x, 1.35f, -1.3f}, {x + .03f, 4.02f, 1.3f});
          for (int k = 0; k < 4; k++) {
            const float x = -3.6f + k * 2.3f;
            static const unsigned coat[] = {0xa02028, 0x206038, 0x283878, 0xb89040};
            m.st = S(0x20202a, M_CLOTH);
            for (float z : {-.1f, .1f}) m.cyl({x, 1.35f, z}, {x, 2.2f, z}, .08f, .1f, 7);
            m.st = S(coat[k], M_CLOTH);
            m.cyl({x, 2.15f, 0}, {x, 2.8f, 0}, .19f, .22f, 9);
            for (float z : {-.27f, .27f}) m.cyl({x, 2.72f, z * .9f}, {x + .22f, 2.35f, z}, .06f, .05f, 6);
            m.st = S(0xc89878, M_SKIN);
            m.ball({x, 2.98f, 0}, {.11f, .14f, .11f}, 9, 6);
            m.st = S(0xb02028, M_CLOTH);
            m.cyl({x, 3.04f, 0}, {x - .05f, 3.3f, 0}, .12f, .02f, 8);
            m.st = S(k == 2 ? 0xe8e0d0 : 0x8a4a20, M_WOOD, .4f);
            if (k == 2)
              m.cyl({x + .5f, 1.5f, -.3f}, {x + .5f, 2.1f, -.3f}, .28f, .28f, 12), m.cyl({x + .5f, 1.6f, .3f}, {x + .5f, 2.2f, .3f}, .22f, .22f, 12);
            else
              m.bbox({x + .2f, 2.2f, -.3f}, {x + .3f, 2.5f, .1f}), m.bbox({x + .23f, 2.38f, .1f}, {x + .27f, 2.44f, .7f});
          }
        }
      }
      if (i == M_TANK) {
        under(m, 8.4f);
        m.st = S(0x9a9a9a, M_CARPAINT, .5f);
        m.cyl({-7.6f, 2.75f, 0}, {7.6f, 2.75f, 0}, 1.45f, 1.45f, 18, false);
        m.ball({-7.6f, 2.75f, 0}, {.6f, 1.45f, 1.45f}, 18, 8), m.ball({7.6f, 2.75f, 0}, {.6f, 1.45f, 1.45f}, 18, 8);
        m.st = S(0x34343a, M_METAL, .7f);
        m.cyl({0, 4.1f, 0}, {0, 4.45f, 0}, .5f, .5f, 12);
        m.bbox({-1.6f, 4.15f, -.7f}, {1.6f, 4.2f, .7f});
      }
      if (i == M_HOPPER) {
        under(m, 8.6f);
        m.st = S(0xa0a0a0, M_CARPAINT, .8f);
        TankArt::prism(m, {{-8.4f, 4.2f}, {-8.4f, 2.9f}, {-6.2f, 1.2f}, {6.2f, 1.2f}, {8.4f, 2.9f}, {8.4f, 4.2f}}, -1.48f, 1.48f);
        for (float z : {-1.5f, 1.5f})
          for (float x = -6; x < 6.1f; x += 2) m.bbox({x, 1.3f, z - .05f}, {x + .14f, 4.2f, z + .05f});
        m.st = S(0x3a3a3e, M_METAL, .8f);
        for (float x = -6; x < 7; x += 3) m.cyl({x, 4.2f, 0}, {x, 4.32f, 0}, .45f, .45f, 10);
      }
      if (i == M_FLAT) {  // two containers, the upper one shorter
        under(m, 8.6f);
        m.st = S(0xa8a8a8, M_CARPAINT, .7f);
        m.bbox({-7.6f, 1.2f, -1.22f}, {7.6f, 3.65f, 1.22f});
        for (float z : {-1.23f, 1.23f})
          for (float x = -7.4f; x < 7.5f; x += .6f) m.bbox({x, 1.35f, z - .03f}, {x + .28f, 3.5f, z + .03f}, 4);
      }
      if (i == M_COACH) {
        under(m, 8.8f);
        m.st = S(0xc4c8ca, M_METAL, .35f, 0, .5f);
        m.bbox({-8.8f, 1.2f, -1.48f}, {8.8f, 3.7f, 1.48f});
        m.cyl({-8.8f, 3.55f, 0}, {8.8f, 3.55f, 0}, 1.4f, 1.4f, 14);
        m.st = S(0x2a5a50, M_PLAIN, .5f);
        for (float z : {-1.5f, 1.5f}) m.bbox({-8.8f, 1.5f, z - .02f}, {8.8f, 1.9f, z + .02f});
        m.st = S(0x141a20, M_METAL, .1f, 0, .9f);
        for (float z : {-1.5f, 1.5f}) m.bbox({-7.6f, 2.4f, z - .02f}, {7.6f, 3.25f, z + .02f});
      }
      if (i == M_COACHIN) {  // the one he sits in: walls with holes for windows, two and two seats, racks. Seats as in rails.h
        under(m, 8.8f);
        const Finish skin = S(0xc4c8ca, M_METAL, .35f, 0, .5f), in = S(0xd8d4c8, M_PLAIN, .7f), cloth = S(0x34506a, M_CLOTH, .95f), dark = S(0x3a3c42, M_PLAIN, .8f);
        m.st = dark, m.bbox({-8.8f, 1.2f, -1.48f}, {8.8f, 1.3f, 1.48f});
        for (float s : {-1.f, 1.f}) {
          const auto wall = [&](float x0, float x1, float y0, float y1) {
            m.st = skin, m.bbox({x0, y0, std::min(s * 1.45f, s * 1.48f)}, {x1, y1, std::max(s * 1.45f, s * 1.48f)});
            m.st = in, m.bbox({x0, y0, std::min(s * 1.40f, s * 1.45f)}, {x1, y1, std::max(s * 1.40f, s * 1.45f)});
          };
          wall(-8.8f, 8.8f, 1.2f, 2.12f), wall(-8.8f, 8.8f, 3.12f, 3.7f);
          wall(-8.8f, -7.45f, 2.12f, 3.12f), wall(7.29f, 8.8f, 2.12f, 3.12f);
          for (int k = 0; k < 8; k++) wall(-6.75f + (k + .5f) * 1.67f - .11f, -6.75f + (k + .5f) * 1.67f + .11f, 2.12f, 3.12f);
          m.st = S(0x2a5a50, M_PLAIN, .5f), m.bbox({-8.8f, 1.5f, std::min(s * 1.48f, s * 1.52f)}, {8.8f, 1.9f, std::max(s * 1.48f, s * 1.52f)});
          m.st = S(0xaeb2b4, M_METAL, .4f, 0, .5f), m.bbox({-8.2f, 3.2f, std::min(s * .95f, s * 1.4f)}, {8.2f, 3.23f, std::max(s * .95f, s * 1.4f)});
          m.st = S(0xffe8c0, M_GLOW, .5f, .25f), m.bbox({-8, 3.66f, std::min(s * .3f, s * .42f)}, {8, 3.68f, std::max(s * .3f, s * .42f)});
          for (int k = 0; k < 9; k++) {
            const float x = -6.75f + k * 1.67f - .12f;
            for (float z : {.52f, 1.02f}) {
              m.st = cloth;
              m.roundBox({x + .05f, 1.68f, s * z}, {.25f, .07f, .23f}, .04f);
              m.roundBox({x - .27f, 2.08f, s * z}, {.06f, .42f, .22f}, .05f);
              m.st = S(0xd8d8d2, M_CLOTH, .9f), m.bbox({x - .215f, 2.30f, s * z - .13f}, {x - .205f, 2.48f, s * z + .13f});
              m.st = dark, m.bbox({x - .2f, 1.3f, s * z - .04f}, {x + .2f, 1.62f, s * z + .04f});
            }
            m.st = dark, m.bbox({x - .2f, 1.88f, s * .24f}, {x + .22f, 1.92f, s * .29f});
          }
        }
        m.st = in, m.bbox({-8.8f, 3.69f, -1.45f}, {8.8f, 3.73f, 1.45f});
        for (float x : {-8.8f, 8.72f}) {
          m.bbox({x, 1.3f, -1.45f}, {x + .08f, 3.7f, -.42f}), m.bbox({x, 1.3f, .42f}, {x + .08f, 3.7f, 1.45f}), m.bbox({x, 3.3f, -.42f}, {x + .08f, 3.7f, .42f});
          m.st = dark, m.bbox({x, 1.3f, -.42f}, {x + .05f, 3.3f, .42f}), m.st = in;
        }
        m.st = skin;
        for (int k = 0; k < 9; k++) {  // the round of the roof, only its upper half
          const float a = PI * k / 9, e = PI * (k + 1) / 9;
          const vec3 p{0, 3.7f + .95f * sinf(a), 1.48f * cosf(a)}, q{0, 3.7f + .95f * sinf(e), 1.48f * cosf(e)};
          m.quad(p + vec3{-8.8f, 0, 0}, q + vec3{-8.8f, 0, 0}, q + vec3{8.8f, 0, 0}, p + vec3{8.8f, 0, 0});
          m.quad(p + vec3{8.8f, 0, 0}, q + vec3{8.8f, 0, 0}, q + vec3{-8.8f, 0, 0}, p + vec3{-8.8f, 0, 0});
        }
      }
      if (i == M_COACHLIT) {
        m.st = S(0xffe8b8, M_GLOW, .5f, .4f);
        for (float z : {-1.53f, 1.53f})
          for (int k = 0; k < 9; k++) m.bbox({-7.4f + k * 1.67f, 2.5f, z - .01f}, {-6.1f + k * 1.67f, 3.18f, z + .01f});
      }
      if (i == M_LAMPS || i == M_LAMPS2) {  // strings round the edges of a car; from afar fewer and bigger
        static const unsigned C[] = {0xe83038, 0x30c050, 0x3060e0, 0xffd860};
        const bool far = i == M_LAMPS2;
        const float st = far ? 1.7f : .56f, q = far ? .15f : .065f;
        int k = 0;
        for (float z : {-1.6f, 1.6f}) {
          for (float y : {1.3f, 4.36f})
            for (float x = -8.4f; x < 8.5f; x += st) bulb(m, {x, y, z}, C[k++ & 3], q);
          for (float x : {-8.4f, -4.2f, 0.f, 4.2f, 8.4f})
            for (float y = 1.3f + st; y < 4.2f; y += st) bulb(m, {x, y, z}, C[k++ & 3], q);
          k++;
        }
      }
      mesh[i].upload(d);
    }
  }
  void draw(MB &b, const Snap &s, const View &v) {
    if (line.empty()) return;
    if (!shaped) shape();
    table(s.rail);
    const bool dark = gEnv.lamps() || gEnv.rain > .3f;
    for (size_t i = 0; i < line.size(); i++) {
      float at = 0;
      if (dist(line[i], v.eye, at) > 800) continue;
      for (int k = 0; k < runs; k++) {
        const Train &t = run[k];
        if (t.line != (int)i || t.tail() > at + 1100 || t.head < at - 1100) continue;
        for (int j = 0; j < t.n(); j++) {
          const float mid = t.mid(j);
          if (fabsf(mid - at) > 1100 || mid < 10 || mid > line[i].len() - 10) continue;
          const Pose q = pose(t, j);
          const float d = len(q.c - v.eye);
          if (d > 800) continue;
          const bool turn = t.locos == 2 && j == 1;  // the second engine faces back
          const mat4 X = mTrans(q.c) * mQuat(qbasis(turn ? -q.f : q.f, {0, 1, 0}));
          // between him and the camera it is drawn thin, as a car would be; from the inside views it stays whole
          R.thin = v.live && d < 40 ? (int)(3 * inTheWay(q.c, qbasis(q.f, {0, 1, 0}), {0, 2.7f, 0}, {CAR * .5f, 1.7f, 1.5f}, v, v.live, [](float) { return 4.4f; }) + .5f) : 0;
          if (j < t.locos)
            R.inst(&mesh[t.line == CP ? M_LOCO : M_LOCO2], X);
          else if (t.kind == COACHES) {
            const bool his = gRail.on && gRail.id == t.id && gRail.line == t.line && gRail.car == j;
            R.inst(&mesh[his ? M_COACHIN : M_COACH], X);
            if (his) R.light(q.c + vec3{0, 3.2f, 0}, vec3{1.f, .92f, .78f} * (dark ? 1.5f : .5f), 9);
            else if (dark) R.inst(&mesh[M_COACHLIT], X);
          } else {
            static const vec3 paint[] = {rgb(0x7a3a28), rgb(0x8a8a86), rgb(0x3a5a48), rgb(0x34507a), rgb(0xa06a2c), rgb(0x2c2c30), rgb(0xb8b4a8), rgb(0x5a2a30)};
            int col = 0;
            const int look = lookOf(t, j, &col);
            const vec3 c = t.kind == HOLIDAY ? rgb(j & 1 ? 0x7a1c20 : 0x1c4a30) : paint[col];
            R.inst(&mesh[look], X, {c.x, c.y, c.z, 1});
          }
          if (const Hurt *h = d < 260 ? woundOf(t.id) : nullptr)
            for (auto &m : h->mark)
              if (m.car == j && gTime >= m.t) {
                b.X = mTrans(q.c) * mQuat(qbasis(q.f, {0, 1, 0}));
                if (m.r > .05f) b.st = S(0x6a6662, M_METAL, .6f, 0, .5f), b.cyl(m.p - m.n * .05f, m.p + m.n * .035f, m.r * 1.35f, m.r * 1.12f, 11);
                b.st = S(0x060505, M_PLAIN, .95f), b.cyl(m.p - m.n * .05f, m.p + m.n * .045f, m.r, m.r * .96f, 11);
                b.X = mat4();
              }
          if (t.kind == HOLIDAY && dark) {
            R.inst(&mesh[d < 45 ? M_LAMPS : M_LAMPS2], X);
            if (d < 70) R.light(q.c + vec3{0, 3, 0}, j == STAGE ? vec3{2.6f, 2.1f, 1.3f} : rgb(j % 3 == 0 ? 0xe83038 : j % 3 == 1 ? 0x30c050 : 0x4060ff) * 1.6f, j == STAGE ? 16 : 10);
          }
          if (!j && dark && d < 400) R.light(q.c + q.f * 11 + vec3{0, 4.2f, 0}, {3.2f, 3.0f, 2.5f}, 90, norm(q.f - vec3{0, .05f, 0}), .95f);
        }
      }
    }
    R.thin = 0;
    for (auto &c : cross)
      if (gap(c.p, v.eye) < 260) gates(b, c, shutAt(c), s.t);
  }
  // Places as in townRailCross(), kit_rail.inc.
  void gates(MB &b, const Cross &c, float shut, float t) {
    if (shut > 0) Kit::bridgeLit(b, c.p, t);
    const mat4 X = mAt(c.p + vec3{0, CURB, 0}, atan2f(c.f.z, c.f.x));
    for (float s : {-1.f, 1.f}) {
      if (c.post[s > 0] <= 0) continue;
      const mat4 Y = X * mAt({s * c.gate[s > 0], 0, -s * c.post[s > 0]}, s > 0 ? 0 : PI);
      b.X = Y;
      const bool lit = shut > 0;
      if (lit)
        for (float e : {-1.f, 1.f})
          if ((fmodf(t, 1.f) < .5f) == (e > 0)) {
            b.st = S(0xff2018, M_GLOW, .3f, 1);
            b.cyl({.14f, 2.75f, e * .38f}, {.17f, 2.75f, e * .38f}, .15f, .15f, 10);
            if (const float z = Kit::railArm(c.hw, c.post[s > 0]); !c.bare && z > 0)
              b.cyl({.38f, 6.05f, z + e * .44f}, {.41f, 6.05f, z + e * .44f}, .17f, .17f, 10);
          }
      if (c.bare) {
        b.st = S(0xb4b8ba, M_METAL, .5f, 0, .4f);
        b.cyl({0, 0, 0}, {0, 4.1f, 0}, .07f, .07f, 7);
        b.st = S(0x1c1c1e, M_PLAIN, .7f);
        for (float e : {-1.f, 1.f}) b.cyl({.08f, 2.75f, e * .38f}, {.11f, 2.75f, e * .38f}, .25f, .25f, 12);
        b.st = S(0xecebe6, M_PLAIN, .6f);
        for (float e : {-1.f, 1.f}) {
          b.X = Y * mTrans({.1f + e * .012f, 3.7f, 0}) * mQuat(qaxis({1, 0, 0}, e * PI * .25f));
          b.box({0, 0, 0}, {.01f, .08f, .85f});
        }
        b.X = Y;
      }
      if (c.hw <= 3.2f) continue;
      const float a = smooth(0, 1, shut) * PI * .5f, l = std::min(c.post[s > 0] - .9f, 9.f);
      const vec3 d{0, cosf(a), sinf(a)}, w{0, -sinf(a), cosf(a)}, o{-.035f, 1.2f, .22f};
      const int n = (int)(l / .8f);
      for (int i = 0; i < n; i++) {
        b.X = Y * mTrans(o + d * ((i + .5f) * .8f)) * mQuat(qbasis({1, 0, 0}, d));
        b.st = S(i % 2 ? 0xc02024 : 0xecebe6, M_PLAIN, .6f);
        b.box({0, 0, 0}, {.025f, .4f, .06f});
      }
      b.X = Y;
      if (lit)
        for (float k : {.35f, .68f, 1.f}) b.st = S(0xff2018, M_GLOW, .3f, k == 1 || fmodf(t, 1.f) < .5f ? 1 : .3f), b.ball(o + d * (l * k) - w * .1f, {.05f, .05f, .05f}, 6, 4);
    }
    b.X = mat4();
  }
};
static Trains trains;
