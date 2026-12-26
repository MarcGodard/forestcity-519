// The words of trades.h for play.inc, inside struct Take.
//   docks  every place of a trailer at a wall in the whole city: how much room there is before it, whether a truck gets there from a lane
struct Yardage {  // what a truck can stand on round a place, by squares of a metre
  static constexpr int N = 220;
  vec2 mid;
  std::vector<uint8_t> free_ = std::vector<uint8_t>(N * N);
  bool at(float x, float z) const {
    const int i = (int)floorf(x - mid.x) + N / 2, k = (int)floorf(z - mid.y) + N / 2;
    return i >= 0 && k >= 0 && i < N && k < N && free_[k * N + i];
  }
  void survey(vec2 c, bool grass = false) {
    mid = {floorf(c.x), floorf(c.y)};
    std::vector<const TownTile *> t;
    for (int b = gTown.iz(c.y - N / 2); b <= gTown.iz(c.y + N / 2); b++)
      for (int a = gTown.ix(c.x - N / 2); a <= gTown.ix(c.x + N / 2); a++) t.push_back(&gTown.get(a, b));
    for (int k = 0; k < N; k++)
      for (int i = 0; i < N; i++) {
        const TownClass q = gTown.at(mid.x + i - N / 2 + .5f, mid.y + k - N / 2 + .5f);
        free_[k * N + i] = q == TC_ROAD || q == TC_LOT || q == TC_YARD || q == TC_PAVED || q == TC_GRAVEL || q == TC_WALK || (grass && q == TC_GRASS);
      }
    const auto bar = [&](vec2 p, float r) {
      for (int k = (int)floorf(p.y - r - mid.y) + N / 2; k <= (int)floorf(p.y + r - mid.y) + N / 2; k++)
        for (int i = (int)floorf(p.x - r - mid.x) + N / 2; i <= (int)floorf(p.x + r - mid.x) + N / 2; i++)
          if (i >= 0 && k >= 0 && i < N && k < N) free_[k * N + i] = 0;
    };
    const auto line = [&](vec2 a, vec2 b, float r) {
      const int n = (int)(len(b - a) * 1.5f) + 1;
      for (int i = 0; i <= n; i++) bar(a + (b - a) * ((float)i / n), r);
    };
    for (auto *q : t) {
      for (auto &h : q->house)
        if (h.y0 < 4)
          for (size_t i = 0; i < h.p.size(); i++) line(h.p[i], h.p[(i + 1) % h.p.size()], .3f);
      for (auto &f : q->fence) line(f.a, f.b, .2f);
      for (auto &f : q->fixed) bar(f.p, .3f);
      for (auto &f : q->tree) bar(f.p, .4f);
      for (auto &w : q->wall)
        for (size_t i = 0; i + 1 < w.p.size(); i++) line(w.p[i], w.p[i + 1], .2f);
    }
    for (auto &r : gTown.stalls)
      if (len(r.p - c) < N)
        for (float d = 1; d < TownStalls::D; d += 1.5f) line(r.p + r.v * d, r.p + r.v * d + r.u * (r.n * TownStalls::W), .5f);
  }
  // Metres from a to the nearest place that is `to`, with r metres of room on both sides; -1: no way.
  template <class F>
  float way(vec2 a, int r, F &&to) const {
    std::vector<int> d(N * N, -1), q;
    std::vector<uint8_t> ok(N * N);
    for (int k = r; k < N - r; k++)
      for (int i = r; i < N - r; i++) {
        bool f = true;
        for (int y = -r; y <= r && f; y++)
          for (int x = -r; x <= r && f; x++)
            if (x * x + y * y <= r * r + 1) f = free_[(k + y) * N + i + x];
        ok[k * N + i] = f;
      }
    const int s = ((int)floorf(a.y - mid.y) + N / 2) * N + (int)floorf(a.x - mid.x) + N / 2;
    if (s < 0 || s >= N * N || !ok[s]) return -1;
    d[s] = 0, q.push_back(s);
    for (size_t n = 0; n < q.size(); n++) {
      const int e = q[n], i = e % N, k = e / N;
      if (to(vec2{mid.x + i - N / 2 + .5f, mid.y + k - N / 2 + .5f})) return (float)d[e];
      for (int o : {1, -1, N, -N})
        if (const int g = e + o; i > 0 && i < N - 1 && k > 0 && k < N - 1 && ok[g] && d[g] < 0) d[g] = d[e] + 1, q.push_back(g);
    }
    return -1;
  }
};
static void docks() {
  int all = 0;
  for (int b = 0; b < gTown.nz; b++)
    for (int a = 0; a < gTown.nx; a++) {
      std::vector<Traffic::Spot> o;
      traffic.homeCars(a, b, o);
      for (auto &k : o) {
        if (k.kind != VK_TRAILER) continue;
        all++;
        Yardage y;
        const vec2 p{k.p.x, k.p.z}, v{cosf(k.yaw), sinf(k.yaw)}, u{-v.y, v.x};
        y.survey(p);
        float ahead = 0;
        for (const float H = VEH[VK_TRAILER].half.x; ahead < 60; ahead++) {
          bool ok = true;
          for (float z : {-1.8f, -.6f, .6f, 1.8f}) {
            const vec2 e = p + v * (H + 1 + ahead) + u * z;
            ok = ok && y.at(e.x, e.y);
          }
          if (!ok) break;
        }
        int in = 0, of = 0;
        for (float x = 10; x < 34; x++)
          for (float z = -16; z <= 16; z++) {
            const vec2 e = p + v * (8 + x) + u * z;
            in += y.at(e.x, e.y), of++;
          }
        int lane = -1;
        const float w = y.way(p + v * 22.f, 2, [&](vec2 e) {
          if (gTown.at(e.x, e.y) != TC_ROAD) return false;
          float s;
          lane = gMap.nearest({e.x, gTown.lift(e.x, e.y), e.y}, &s, {0, 0, 0}, false, 5);
          return lane >= 0 && gTown.road[gMap.lane[lane].road].rank < 7;
        });
        const TownRoad *r = lane >= 0 ? &gTown.road[gMap.lane[lane].road] : nullptr;
        printf("dock %.1f %.1f %.1f ahead %.0f apron %.2f way %.0f %s rank %d low %d col %06x\n", k.p.x, k.p.z, k.yaw * 57.29578f, ahead, (float)in / of, w, r ? gTown.text(r->name) : "-", r ? r->rank : -1, r ? r->low : 0, (int)(k.col.x * 255) << 16 | (int)(k.col.y * 255) << 8 | (int)(k.col.z * 255));
        fflush(stdout);
      }
    }
  fprintf(stderr, "docks: %d\n", all);
}
//   tradeto=m,off,deg  on a job with a truck: him in the tractor before the trailer to fetch, m metres of air between, or the whole rig before the free dock, its tail m metres from the wall, off to the side and askew
//   backup=v  backs up with the keys, at most v m/s, under the trailer or onto the dock (give a span)
//   tradelog=s  what the job is doing, every s seconds (give a span)
static void place(Vehicle &c, vec2 p, float yaw) {
  c.p = {p.x, gTown.lift(p.x, p.y), p.y};
  vec2 s;
  gTown.lift(p.x, p.y, &s);
  c.q = qbasis(norm(projPlane(yawDir(yaw), Town::normal(s))), Town::normal(s));
  c.v = c.w = {0, 0, 0}, c.mode = VM_SIM, c.idle = 0;
}
static void tradeTo(float m, float off, float deg) {
  Vehicle *c = Trades::tractor();
  if (!c || trades.as != Trades::HAUL) return void(fprintf(stderr, "tradeto: no truck on a job\n"));
  Vehicle *t = cars.mate(*c);
  const Trades::Dock &d = Trades::docks()[t ? trades.load.to : trades.load.from];
  const vec2 v = Trades::outOf(d), u{-v.y, v.x};
  const float yaw = d.yaw * PI / 180 + deg * PI / 180;
  const vec2 f{cosf(yaw), sinf(yaw)};
  ::W.stream({d.p.x, gTown.lift(d.p.x, d.p.y), d.p.y}, {0, 0, 0}, true);
  if (t) {
    const float H = VEH[VK_TRAILER].half.x;
    const vec2 p = d.p - v * (H + .5f) + v * m + u * off + f * H;
    place(*t, p, yaw);
    const vec2 k = p + f * (KINGPIN.x - HITCH.x);
    place(*c, k, yaw);
  } else
    place(*c, d.p + v * (KINGPIN.x + m) + u * off + f * (m > 0 ? -HITCH.x : 0), yaw);
  hero.p = c->p, mcam.yaw = yaw;
}
static void backUp(float top, bool *want, int i) {
  Vehicle *c = Trades::tractor();
  if (!c || trades.load.to < 0) return;
  Vehicle *t = cars.mate(*c);
  const VehSpec &s = c->s();
  const float V = std::max(.6f, -c->speed()), wb = s.axF - s.axR;
  float turn = 0, left = 0;  // yaw a second he wants, metres to go
  if (t) {
    if (trades.wait > 0 || t->run[0] > 0) return;
    const Trades::Lie l = trades.lie(*t, Trades::docks()[trades.load.to]);
    const float bend = wrapPi(c->yaw() - t->yaw()), th = atanf(l.off * .16f), dth = clampf(.35f * (th - l.bend), -.12f, .12f) * V, h = asinf(clampf(-dth * TOW / V, -.6f, .6f));
    turn = 1.1f * (h - bend) * V + dth;
    left = l.gap - .35f;
  } else {
    const Vehicle *b = trades.of(trades.rig);
    if (!b) return;
    const vec3 l = c->local(b->at(KINGPIN)) - HITCH;
    const float bend = wrapPi(b->yaw() - c->yaw());
    turn = clampf(1.2f * bend - .5f * l.z, -.3f, .3f) * V;
    left = -l.x + 1;
  }
  const float st = atanf(-wb * turn / V), lock = std::min(1.f, st / s.steer);
  (void)lock;
  want[K_RIGHT] = c->steer < st - .02f, want[K_LEFT] = c->steer > st + .02f;
  const float go = std::min(top, sqrtf(std::max(0.f, 2 * .35f * left)));
  if (left < .05f) want[K_OLLIE] = true;
  else want[K_DOWN] = -c->speed() < go, want[K_UP] = -c->speed() > go + .4f && i % 2 == 0;
}
static void tradeLog(float t) {
  const Vehicle *c = hero.veh >= 0 ? &cars.v[hero.veh] : nullptr, *b = c ? cars.mate(*c) : nullptr;
  static std::string said[4];
  const std::string now[4] = {gDash.task, gDash.tipT > 0 ? gDash.tip : "", gDash.big.empty() ? "" : gDash.big.front().a + ", " + gDash.big.front().b, gDash.line.empty() ? "" : gDash.line.front().text};
  std::string s = fmt("trade %.1f as %d.%d at %.0f %.0f", t, trades.as, trades.st, hero.p.x, hero.p.z);
  if (c) s += fmt(" %s v %.1f hp %.2f up %.2f y %+.2f run %.2f", c->name(), c->speed(), c->health, c->up().y, c->p.y - gTown.lift(c->p.x, c->p.z), c->run[0]);
  if (!c)
    for (auto &q : cars.v)
      if (q.on && q.kind == VK_WORK && len(q.p - hero.p) < 14) s += fmt(" | from a %s: %.2f ahead, %.2f to its right", q.name(), q.local(hero.p).x, q.local(hero.p).z);
  if (b && b->kind == VK_TRAILER) {
    s += fmt(" | trailer bend %.0f legs %.1f hp %.2f up %.2f", wrapPi(b->yaw() - c->yaw()) * 57.3f, b->run[0], b->health, b->up().y);
    if (const Trades::Lie l = trades.load.to >= 0 ? trades.lie(*b, Trades::docks()[trades.load.to]) : Trades::Lie{99, 99, 99}; fabsf(l.gap) < 60) s += fmt(" gap %.2f off %.2f askew %.1f", l.gap, l.off, l.bend * 57.3f);
  }
  if (c && trades.as == Trades::BINS) {
    for (auto &h : trades.hand) s += fmt(" hand %d set %u item %d has %d t %.0f", h.off, h.set, h.item, h.has, h.t);
    const vec3 m = c->at({-4.3f, 0, 0});
    float d = 1e9f;
    const Rounds::Set *b = nullptr;
    for (auto &q : rounds.set)
      if (q.shown && Rounds::open(q, Trades::binsOf(*c)) && len(q.p - m) < d) d = len(q.p - m), b = &q;
    if (b) s += fmt(" next %.1f m laid %d of %d", d, b->laid, b->n);
  }
  if (trades.paper.on) s += fmt(" | sheet %s, %s, turn %d, place %d, seen %.2f most %.2f wrong %d", trades.paper.what.c_str(), trades.paper.plate.c_str(), trades.paper.twist, trades.paper.where, trades.paper.seen, trades.paper.most, trades.paper.wrong);
  if (const Vehicle *q = Trades::of(trades.paper.tail)) s += fmt(" | tail %.0f m, v %.1f, ghost %d", len(q->p - hero.p), len(q->v), missions.drv[0].ghost);
  if (player.led || trades.levers.on) s += fmt(" | led %d levers on %d there %d", player.led, trades.levers.on, trades.levers.there);
  if (trades.stage) s += fmt(" | bed %d along %.2f", trades.stage, trades.along);
  if (const Vehicle *k = Trades::of(trades.cargo)) s += fmt(" cargo %s at %.2f %+.2f %.2f up %.2f hp %.2f", k->name(), k->p.x, k->p.y - gTown.lift(k->p.x, k->p.z), k->p.z, k->up().y, k->health);
  int kept = 0, all = 0;
  for (auto &q : cars.v) kept += q.on && q.mission, all += q.on;
  s += fmt(" | cars %d kept %d rain %.1f hour %.1f houses %d of %d", all, kept, gEnv.rain, gEnv.hour, trades.houses, trades.aim);
  s += fmt(" | shape %.2f share %.2f clock %.0f done %d %d %d care %.2f $%ld", trades.shape, trades.share, trades.clock, trades.done[0], trades.done[1], trades.done[2], trades.care[std::max(0, trades.as)], hero.cash);
  static const char *N[] = {"task", "tip", "big", "line"};
  for (int i = 0; i < 4; i++)
    if (now[i] != said[i]) s += fmt(" %s '%s'", N[i], now[i].substr(0, 150).c_str()), said[i] = now[i];
  for (auto &q : gigs.row) s += " [" + q.s + "]";
  fprintf(stderr, "%s\n", s.c_str());
}
//   riglane  the truck of the job, with its trailer, onto the lane nearest to it, on the way to where it has to go
//   towto=m,off,deg  the tow truck before the car of the call, m metres from the end of its deck to the car; towhook  him on foot where the cable goes on; towside=-1  he takes the levers on the street side; towman=x,z  somebody stands there, in axes of the truck; towdrop  the truck to where the car goes
//   sweepall=v  takes the city's truck over its street, strip by strip from the middle outwards, at v m/s (give a span)
//   tradeset=k,n  as if he had done n jobs of trade k; tradepick=k  takes the k-th of the page that is open
static void rigLane() {
  Vehicle *c = hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
  if (!c || !gDash.goalOn) return;
  Vehicle *t = cars.mate(*c);
  float s;
  const int l = gMap.nearest(c->p, &s, {0, 0, 0}, false, 200);
  if (l < 0) return;
  const auto w = gMap.route(gMap.at(l, s), gDash.goal, {0, 0, 0});
  if (w.size() < 2) return;
  vec3 d;
  const int k = gMap.nearest(w[0], &s, norm(flat(w[1] - w[0])), false, 20);
  const vec3 p = gMap.at(k, std::max(s, 24.f), &d);
  ::W.stream(p, {0, 0, 0}, true);
  const float yaw = atan2f(d.z, d.x);
  place(*c, {p.x, p.z}, yaw);
  if (t) place(*t, {p.x - d.x * (KINGPIN.x - HITCH.x), p.z - d.z * (KINGPIN.x - HITCH.x)}, yaw);
  hero.p = c->p, mcam.yaw = yaw;
}
static void towTo(float m, float off, float deg) {
  Vehicle *t = Trades::wrecker(), *c = Trades::of(trades.called);
  if (!t || trades.as != Trades::TOW) return void(fprintf(stderr, "towto: no call\n"));
  const vec3 at = c ? c->p : trades.call.at;
  ::W.stream(at, {0, 0, 0}, true);
  const float yaw = atan2f(trades.call.dir.z, trades.call.dir.x) + deg * PI / 180;
  const vec3 f = yawDir(yaw), p = at + f * (VEH[trades.call.kind].half.x + m - TowDeck::foot()) + vec3{-f.z, 0, f.x} * off;
  place(*t, {p.x, p.z}, yaw), hero.p = t->p, mcam.yaw = yaw;
}
static void towHook() {
  if (Vehicle *t = Trades::of(trades.bed), *c = Trades::of(trades.cargo); t && c) player.toFoot(onLand(c->p + t->fwd() * (c->s().half.x + .3f) + vec3{0, .6f, 0}), t->yaw());
}
//   towkind=k  the calls on the page are all for a car of kind k; towcam=w,x,z,y,fov  looks at the hook (w 0), the drum (1), the middle of the car (2) or its wheel on the left (3) from x m nearer the cab, z to the right and y up (give a span)
static void towCam(View &v, const float *n) {
  const Vehicle *t = Trades::of(trades.bed), *c = Trades::of(trades.cargo);
  if (!t || !c) return;
  const int e = !trades.nose;
  const vec3 h = c->at(carArt.info[c->kind].pull[e][0]), d = t->at(TowDeck::at(t->run[0], {TowDeck::DRUM, TowDeck::DRUM_Y, 0}));
  v.at = n[0] > 2.5f ? c->at({c->s().axF, c->s().wheelR, -c->s().track}) : n[0] > 1.5f ? c->p + vec3{0, .5f, 0} : n[0] > .5f ? d : h;
  v.eye = v.at + flat(t->fwd()) * n[1] + flat(t->right()) * n[2] + vec3{0, n[3], 0}, v.fov = n[4] > 0 ? n[4] : .8f;
  static const Vehicle *told = nullptr;
  if (told != c) {
    told = c;
    for (int k : {(int)VK_SEDAN, (int)VK_COMPACT, (int)VK_SPORT, (int)VK_MUSCLE, (int)VK_SUV, (int)VK_POLICE, (int)VK_VAN, (int)VK_CROSS, (int)VK_PICKUP, (int)VK_SALOON, (int)VK_HATCH, (int)VK_MINIVAN})
      for (int q = 0; q < 2; q++) {
        const vec3 a = carArt.info[k].pull[q][0], b = carArt.info[k].pull[q][1];
        fprintf(stderr, "towfit %s %s: half %.2f, hook at %.2f %.2f, without bumper %.2f %.2f, nose %.2f m before the drum, hind wheels %.2f m on the deck\n", VEH[k].name, q ? "tail" : "nose", VEH[k].half.x, a.x, a.y, b.x, b.y, TowDeck::DRUM - Trades::restOf(k, !q) - VEH[k].half.x, Trades::restOf(k, !q) - (q ? VEH[k].axF : -VEH[k].axR) - TowDeck::TAIL);
      }
  }
}
static void sweepAll(float v, float dt) {
  Vehicle *c = Trades::plough();
  if (!c || trades.as != Trades::PLOW) return;
  static float s = 0;
  static size_t road = 0, strip = 0;
  static const Trades::Street *of_ = nullptr;
  static std::string name;
  if (name != trades.street.name) name = trades.street.name, s = 0, road = strip = 0;
  (void)of_;
  if (road >= trades.street.road.size()) return;
  const TownRoad &q = gTown.road[trades.street.road[road]];
  const int n = std::max(1, (int)ceilf((q.hw - .3f) / 2.3f));
  float L = 0;
  for (size_t i = 1; i < q.p.size(); i++) L += len(flat(q.p[i] - q.p[i - 1]));
  s += v * dt;
  if (s > L) {
    s = 0;
    if (++strip >= (size_t)n * 2) strip = 0, road++;
    return;
  }
  const bool back = strip & 1;
  const float o = 1.2f + 2.3f * (strip / 2), g = back ? L - s : s;
  float at = 0;
  for (size_t i = 1; i < q.p.size(); i++) {
    const vec3 e = flat(q.p[i] - q.p[i - 1]);
    const float l = len(e);
    if (at + l >= g || i + 1 == q.p.size()) {
      const vec3 d = e / std::max(.01f, l) * (back ? -1.f : 1.f), p = q.p[i - 1] + e * sat((g - at) / std::max(.01f, l)) + vec3{-d.z, 0, d.x} * std::min(o, q.hw - 1.3f);
      const quat was = c->q;
      place(*c, {p.x, p.z}, atan2f(d.z, d.x));
      (void)was;
      c->v = d * v, hero.p = c->p, mcam.yaw = lerpAng(mcam.yaw, c->yaw(), .06f);
      return;
    }
    at += l;
  }
}
//   binrun  puts the garbage truck before one house after the other and lets the two work (give a span)
static void binRun(int i) {
  Vehicle *c = Trades::packer();
  if (!c || trades.as != Trades::BINS || i % 60) return;
  for (auto &h : trades.hand)
    if (h.off || h.set) return;
  const int kind = Trades::binsOf(*c);
  const Rounds::Set *b = nullptr;
  for (auto &o : rounds.set)
    if (o.shown && Rounds::open(o, kind) && (!b || len(o.p - hero.p) < len(b->p - hero.p))) b = &o;
  fprintf(stderr, "binrun: houses %d of %d, things %d, %zu laid out, next %.0f m\n", trades.houses, trades.aim, trades.things, rounds.set.size(), b ? len(b->p - hero.p) : -1.f);
  vec3 p = Trades::ground(trades.area), d{1, 0, 0};
  if (b) p = gMap.at(b->lane, b->s + 6.8f, &d);
  else ::W.stream(p, {0, 0, 0}, true);
  if (!b && len(flat(p - hero.p)) < 100) return;
  place(*c, {p.x, p.z}, atan2f(d.z, d.x)), hero.p = c->p, mcam.yaw = c->yaw();
}
//   rigat=x,z,deg  the truck he sits in, somewhere
//   reposet=t,w,seen  the next sheet he takes: which turn it has, see Trades::ASKS and on, and at which of the three places the car stands
static void repoSet(int t, int w, float seen) {  // seen: 1 everybody looks while he winches, 2 when it is up (give a span)
  if (seen > 0 && trades.paper.on && (seen < 2 ? trades.stage == Trades::BED_WINCH : trades.stage == Trades::BED_FULL)) trades.paper.seen = seen;
  if (t >= 0) trades.paperNext.twist = t;
  if (w >= 0) trades.paperNext.where = w;
}
//   towgap  while anything moves: the smallest distance from his trunk, legs and head, and from his arms, to the deck and to the car on it, by stage of the work, told at the end of the span and at each new stage
static float boxGap(vec3 l, vec3 lo, vec3 hi) { return len(l - vec3{clampf(l.x, lo.x, hi.x), clampf(l.y, lo.y, hi.y), clampf(l.z, lo.z, hi.z)}); }
static void towGap(float t_, bool last_) {
  static int stage = -1, joint = 0;
  static vec3 at_;
  static float run_ = 0, along_ = 0, deck = 99, car = 99, hands = 99, others = 99, y0 = 99, y1 = 0;
  static const char *N[] = {"up", "down", "hook", "winch", "back", "full", "tip", "off", "home"};
  const Vehicle *t = Trades::of(trades.bed), *c = Trades::of(trades.cargo);
  if (stage >= 0 && (trades.stage != stage || last_)) {
    fprintf(stderr, "towgap %.1f %s: body to deck %.2f, arms to deck %.2f, body to car %.2f, others %.2f, deck %.2f to %.2f out (joint %d at %.2f %.2f %.2f)\n", t_, N[stage], deck, hands, car, others, y0, y1, joint, at_.x, at_.y, at_.z);
    deck = car = hands = others = y0 = 99, y1 = 0;
  }
  const bool fresh = stage != trades.stage;
  stage = trades.stage;
  if (!t) return;
  const bool moves = t->run[0] != run_ || trades.along != along_;
  run_ = t->run[0], along_ = trades.along;
  if (!moves || fresh) return;
  y0 = std::min(y0, t->run[0]), y1 = std::max(y1, t->run[0]);
  const auto toDeck = [&](vec3 p) {  // in the axes of the deck as if it lay flat
    const vec3 l = t->local(p);
    const float a = TowDeck::tip(t->run[0]), x = l.x - TowDeck::PX, y = l.y - TowDeck::PY;
    return boxGap({TowDeck::PX + TowDeck::slide(t->run[0]) + cosf(a) * x + sinf(a) * y, TowDeck::PY - sinf(a) * x + cosf(a) * y, l.z}, {TowDeck::TAIL - .16f, TowDeck::TOP - .2f, -1.202f}, {TowDeck::HEAD, TowDeck::TOP + .1f, 1.202f});
  };
  const auto toCar = [&](vec3 p) {
    const vec3 h = c->s().half;
    return boxGap(c->local(p), {-h.x, c->s().cy - h.y, -h.z}, {h.x, c->s().cy + h.y, h.z});
  };
  if (hero.mode == PM_FOOT)
    for (int k = 0; k < J_N; k++) {
      const vec3 p = player.sk.j[k];
      const bool hand = k == J_SHL + 1 || k == J_SHR + 1 || k == J_SHL + 2 || k == J_SHR + 2;
      if (k == J_PML || k == J_PMR) continue;
      if (!hand && toDeck(p) - .11f < deck) joint = k, at_ = t->local(p);
      (hand ? hands : deck) = std::min(hand ? hands : deck, toDeck(p) - (hand ? .04f : .11f));
      if (c && !hand) car = std::min(car, toCar(p) - .11f);
    }
  const auto near_ = [&](vec3 p) {
    for (float h : {.3f, .9f, 1.4f}) others = std::min(others, std::min(toDeck(p + vec3{0, h, 0}), c ? toCar(p + vec3{0, h, 0}) : 99.f) - .2f);
  };
  for (auto &n : life.npc)
    if (n.on && n.rag < 0) near_(n.p);
  for (auto &a : missions.act)
    if (a.on) near_(a.p);
}
//   calls  how many calls and sheets there are to have, asked in thirty places of the town
static void callsAll() {
  const vec3 was = hero.p;
  Rng q{7};
  int few = 0, sheets = 0, n = 0;
  for (int k = 0; k < 400 && n < 30; k++) {
    const Lane &l = gMap.lane[q.i((int)gMap.lane.size())];
    if (l.link || l.road < 0 || l.road >= (int)gTown.road.size() || gTown.road[l.road].rank < 3 || gTown.road[l.road].rank > 6 || !gTown.road[l.road].town()) continue;
    hero.p = l.p[0], trades.findCalls(), n++;
    int s = 0;
    for (auto &c : trades.calls) s += c.repo;
    few += trades.calls.size() < 3, sheets += s;
    fprintf(stderr, "calls at %.0f %.0f: %zu, a sheet %d\n", hero.p.x, hero.p.z, trades.calls.size(), s);
  }
  hero.p = was;
  fprintf(stderr, "calls: %d places, %d with fewer than three, %d sheets\n", n, few, sheets);
}
//   bars=x,z,r  what stands in the way of a truck on every lane there, where he is near enough for the ground to be loaded
static void bars(float x, float z, float r_) {
  for (size_t l = 0; l < gMap.lane.size(); l++) {
    const Lane &e = gMap.lane[l];
    for (float s = 0; s < e.len; s += 1.5f) {
      vec3 d;
      const vec3 p = gMap.at((int)l, s, &d);
      if (fabsf(p.x - x) > r_ || fabsf(p.z - z) > r_) continue;
      const vec3 q{-d.z, 0, d.x};
      for (float w : {-1.3f, 0.f, 1.3f})
        for (float h : {.9f, 1.6f, 2.4f, 3.4f}) {
          const vec3 a = p + q * w + vec3{0, W.ground(p.x, p.z, p.y + .6f).y - p.y + h, 0};
          const vec3 b = gMap.at((int)l, std::min(e.len, s + 1.5f)) + q * w;
          vec3 f = b - p - q * w;
          f.y = W.ground(b.x, b.z, b.y + .6f).y + h - a.y;
          const float n = len(f);
          if (n < .3f) continue;
          if (const float t = W.ray(a, f / n, n); t < n - .02f) fprintf(stderr, "bar lane %zu road %d s %.1f at %.1f %.1f %.1f, aside %.1f, %.1f up, %.2f of %.2f\n", l, e.road, s, a.x, a.y, a.z, w, h, t, n);
        }
    }
  }
}
