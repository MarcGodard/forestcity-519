// ============================================================================
//  11a''. GOLFERS ON THEIR WAY
//     Up to three carts with people in them, near the player only: real vehicles steered along the paths of golf.h. Whoever takes one, or hits it hard, has it: from then on it is one of the
//     strays of traffic.h.
// ============================================================================
struct GolfCarts {
  static constexpr int MOST = 3;
  static constexpr float NEAR_ = 60, FAR_ = 170, GONE = 210, KEEP_RIGHT = .8f, PACE = 3.7f;  // metres, m/s
  struct Run {
    int car = -1;
    uint32_t gen = 0;
    std::vector<vec2> path;  // what lies before it, to the right of the middle of the paths
    int way = 0;             // the last one in path, + 1 << 16 when driven from its end
    float rest = 0, stuck = 0, wait = 0, back = 0;  // seconds: they play, it does not move, somebody is in its way, it backs off
    bool end = false;  // path ends where the paths do
  };
  std::vector<Run> run;
  std::vector<int> near_;
  float look = 0, next = 0;
  Rng r{717};

  static vec2 at(const Golf::Way &w, bool back, size_t i) { return back ? w.p[w.p.size() - 1 - i] : w.p[i]; }
  static vec2 clear(vec2 p) {  // past a tree or a row of parked carts, not through it
    for (auto &w : Golf::rows()) {
      const vec2 d = p - w.at, e = w.step * (float)(w.n - 1);
      if (fabsf(d.x) > 30 || fabsf(d.y) > 30) continue;
      const vec2 q = d - e * sat(dot(d, e) / dot(e, e));
      if (const float l = ::len(q); l < 2.8f && l > .1f) p = p + q * ((2.8f - l) / l);
    }
    const TownTile &t = gTown.get(gTown.ix(p.x), gTown.iz(p.y));
    const auto round_ = [&](vec2 q) {
      if (const float l = ::len(p - q); l < 1.5f && l > .02f) p = q + (p - q) * (1.5f / l);
    };
    for (auto &q : t.tree) round_(q.p);
    for (auto &q : t.fixed) round_(q.p);
    return p;
  }
  static void append(std::vector<vec2> &o, int way, float from) {  // from: metres along it
    const Golf::Way &w = Golf::ways()[way & 0xffff];
    const bool back = way >> 16;
    float s = 0;
    for (size_t i = 0; i + 1 < w.p.size(); i++) {
      const vec2 a = at(w, back, i), b = at(w, back, i + 1);
      const float L = ::len(b - a);
      if (L < .01f) continue;
      const vec2 u = (b - a) * (1 / L), n = vec2{-u.y, u.x} * KEEP_RIGHT;
      const int k = std::max(1, (int)(L / 3));
      for (int j = 0; j <= k; j++)
        if (const float q = L * j / k; s + q >= from) o.push_back(clear(a + u * q + n));
      s += L;
    }
  }
  std::vector<int8_t> known;  // of each path: 1 a cart gets along it both ways, 0 it does not, -1 not asked yet
  bool good(int i) {
    if (known.empty()) known.assign(Golf::ways().size(), -1);
    if (known[i] < 0) {
      known[i] = 1;
      for (int e = 0; e < 2 && known[i]; e++) {
        std::vector<vec2> p;
        append(p, i | e << 16, 0);
        for (size_t k = 0; k + 1 < p.size() && known[i]; k++)
          if (const vec2 d = p[k + 1] - p[k]; ::len(d) > .3f && !Golf::fits(p[k], atan2f(d.y, d.x))) known[i] = 0;
      }
    }
    return known[i];
  }
  bool extend(Run &q) {  // the next path at the end of the last one. False: there is none
    const Golf::Way &w = Golf::ways()[q.way & 0xffff];
    const int e = q.way >> 16 ? 0 : 1;
    int n = 0, to[4];
    for (int k : w.next[e])
      if (k >= 0 && good(k & 0xffff)) to[n++] = k;
    if (!n) return false;
    q.way = to[r.i(n)];
    append(q.path, q.way, 0);
    return true;
  }
  void let(Run &q) {  // no longer ours
    Vehicle &v = cars.v[q.car];
    if (v.driver == DR_CIVIL) v.in = VehCtl(), v.in.brk = 1;
    traffic.stray.push_back({q.car, v.gen, gTime});
    q.car = -1;
  }
  void put(vec3 c, bool sudden) {
    if (near_.empty()) return;
    const int i = near_[r.i((int)near_.size())];
    const Golf::Way &w = Golf::ways()[i];
    Run q;
    q.way = i | (r.chance(.5f) ? 1 << 16 : 0);
    append(q.path, q.way, r.f() * std::max(0.f, w.len - 4));
    if (q.path.size() < 2) return;
    const vec2 a = q.path[0], d = q.path[1] - a;
    const vec3 p{a.x, gTown.height(a.x, a.y), a.y};
    const float D = ::len(flat(p - c)), yaw = atan2f(d.y, d.x);
    if (D < (sudden ? 25 : NEAR_) || D > FAR_ || !tileReady(p) || (!sudden && traffic.seen(p, 262)) || !Golf::fits(a, yaw)) return;
    int free_ = 0;
    for (auto &v : cars.v) {
      free_ += !v.on;
      if (v.on && ::len(flat(v.p - p)) < 8) return;
    }
    if (free_ <= Traffic::KEEP) return;
    q.car = cars.spawn(VK_CART, p + vec3{0, .03f, 0}, yaw, VM_SIM, BAGGED);
    if (q.car < 0) return;
    Vehicle &v = cars.v[q.car];
    const auto works = [](const Look &l) { return (l.wear & (WR_BELT | WR_BADGE | WR_VEST | WR_APRON | WR_BRASS | WR_POUCH | WR_PATCH)) != 0; };
    for (int k = 0; k < 40 && (works(CarArt::crewLook(v.gen, DR_CIVIL)) || works(CarArt::crewLook((v.gen * 2654435761u >> 11) % (CarArt::CREW - 1) * 31 + 5, DR_CIVIL))); k++) v.gen = ++cars.gens;  // nobody golfs in the vest or apron of his job
    v.driver = DR_CIVIL, v.engine = true, q.gen = v.gen;
    run.push_back(q);
  }
  // Something it would run into within a few metres.
  static bool blocked(const Vehicle &c, float reach) {
    const auto hit = [&](vec3 p, float wide, float more) {
      const vec3 l = c.local(p);
      return l.x > 0 && l.x < reach + more && fabsf(l.z) < wide && fabsf(l.y) < 2;
    };
    if (!hero.riding() && hit(hero.p, 1.1f, 0)) return true;
    for (auto &v : cars.v)
      if (v.on && v.id != c.id && fabsf(v.p.x - c.p.x) < 12 && fabsf(v.p.z - c.p.z) < 12) {
        const vec3 h = v.s().half;
        for (float x : {-1.f, 0.f, 1.f})
          if (hit(v.at({x * h.x, 0, 0}), .62f + h.z, .6f)) return true;
      }
    for (auto &n : life.npc)
      if (n.on && fabsf(n.p.x - c.p.x) < 7 && fabsf(n.p.z - c.p.z) < 7 && hit(n.p, 1, 0)) return true;
    return false;
  }
  void turnBack(Run &q, vec2 p, vec2 f) {  // the other way on the path it stands on
    float best = 12;
    int way = -1;
    float from = 0;
    for (int i : near_)
      for (int e = 0; e < 2; e++) {
        const Golf::Way &w = Golf::ways()[i];
        float s = 0;
        for (size_t k = 0; k + 1 < w.p.size(); k++) {
          const vec2 a = at(w, e, k), d = at(w, e, k + 1) - a;
          const float L = ::len(d), t = sat(dot(p - a, d) / std::max(1e-4f, L * L)), D = ::len(a + d * t - p);
          if (D < best - .01f && dot(d, f) < 0) best = D, way = i | e << 16, from = s + L * t;
          s += L;
        }
      }
    if (way >= 0) q.path.clear(), q.way = way, q.end = false, append(q.path, way, from + 3);
  }
  void drive(Run &q, float dt) {
    Vehicle &c = cars.v[q.car];
    c.in = VehCtl();
    if (q.rest > 0) {
      c.in.brk = 1;
      if ((q.rest -= dt) <= 0 && q.end) {  // back the way it came
        q.path.clear(), q.way ^= 1 << 16, q.end = false;
        append(q.path, q.way, 3);
        if (q.path.empty()) extend(q);
      }
      return;
    }
    const vec2 p{c.p.x, c.p.z};
    if (q.back > 0) {
      c.in.thr = -.5f, q.stuck = 0;
      if ((q.back -= dt) <= 0) turnBack(q, p, {c.fwd().x, c.fwd().z});
      return;
    }
    if (q.stuck > 3 || q.wait > 6 + (q.gen & 3)) {  // two who meet do not wait equally long
      q.back = 1.6f, q.wait = 0;
      return;
    }
    const float v = c.speed(), ahead = 2.4f + .45f * fabsf(v);
    while (q.path.size() < 12 && !q.end)
      if (!extend(q)) q.end = true;
    size_t drop = 0;
    while (drop < q.path.size() && ::len(q.path[drop] - p) < ahead) drop++;
    q.path.erase(q.path.begin(), q.path.begin() + drop);
    if (q.path.empty()) return void(q.rest = r.r(20, 70));  // a green: they play
    const vec3 l = c.local({q.path[0].x, c.p.y, q.path[0].y});
    const float off = atan2f(l.z, l.x);
    float want = PACE * (1 - .62f * sat(fabsf(off) / .8f)), steer = Pilot::wheel(c, 2 * l.z / std::max(4.f, l.x * l.x + l.z * l.z));
    if (l.x < .3f) steer = l.z < 0 ? -1.f : 1.f, want = 1.5f;  // turns round
    if (blocked(c, 2.2f + 1.1f * std::max(0.f, v))) want = 0, q.wait += dt;
    else q.wait = 0;
    q.stuck = want > .5f && fabsf(v) < .25f ? q.stuck + dt : std::max(0.f, q.stuck - dt);
    c.in.steer = steer;
    c.in.thr = want > v ? sat((want - v) * .9f + .12f) : 0;
    c.in.brk = want <= 0 ? 1 : v > want + .5f ? sat((v - want) * .4f) : 0;
  }
  void step(float dt) {
    next -= dt;  // before anything returns: with no cart about the rest runs once a second
    if (!gTown.on || (run.empty() && (look += dt) < 1)) return;
    static vec3 was{1e9f, 0, 0};
    const vec3 c = hero.p;
    const bool sudden = ::len(flat(c - was)) > 200;  // began here, or came by the map: they are there already
    was = c;
    const bool open = Golf::open();
    if (look >= 1 || (look += dt) >= 1 || sudden) {
      look = 0;
      near_.clear();
      const auto &all = Golf::ways();
      if (open)
        for (int i = 0; i < (int)all.size(); i++)
          if (all[i].len > 12 && all[i].lo.x < c.x + FAR_ && all[i].hi.x > c.x - FAR_ && all[i].lo.y < c.z + FAR_ && all[i].hi.y > c.z - FAR_ && good(i)) near_.push_back(i);
      fresh = sudden ? 3 : std::max(0, fresh - 1);
    }
    for (size_t i = 0; i < run.size();) {
      Run &q = run[i];
      Vehicle &v = cars.v[q.car];
      if (!v.on || v.gen != q.gen) q.car = -1;
      else if (v.driver != DR_CIVIL || v.mission || v.wrecked || v.health < .85f || v.up().y < .6f || (v.hitT < .1f && v.hitV > 2.5f)) let(q);
      else {
        const float d = ::len(flat(v.p - c));
        if (player.target != q.car && (d > GONE + 60 || ((d > GONE || !open || q.wait > 40) && d > 25 && !traffic.seen(v.p, 262)))) cars.remove(q.car), q.car = -1;
        else if (player.target != q.car) drive(q, dt);
      }
      if (q.car < 0) run.erase(run.begin() + i);
      else i++;
    }
    if (next > 0 || !open || near_.empty() || (int)run.size() >= std::min(MOST, 1 + (int)near_.size() / 4)) return;
    next = fresh ? .1f : 2.5f;
    put(c, fresh > 0);
  }
  int fresh = 0;
};
static GolfCarts golfCarts;
