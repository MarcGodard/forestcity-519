// ============================================================================
//  11i. TRADES
//     Work with working vehicles, again and again and better with practice.
//     Trucking: a trailer is taken up and set down as in life, the tractor
//     backs under its nose; loads go from dock to dock, paid by the way, the
//     time and what the load has been through. Places and goods are the tables
//     below. City packs only; jobs are for his own game, others online would
//     not see the trailer.
// ============================================================================
struct Trades {
  enum Kind { HAUL, PLOW, TOW, BINS, FIRE, KINDS };
  // ---- kept in the save ----
  int done[KINDS] = {};
  float care[KINDS] = {1, 1, 1, 1, 1};  // how he has brought it in of late, 0 to 1
  long earned = 0;

  Rng r{(uint32_t)time(nullptr) * 31u + 11};
  int as = -1;  // the job he is on, below 0 none
  void reset(const int *d, const float *c, long sum) {
    std::copy(d, d + KINDS, done), std::copy(c, c + KINDS, care), earned = sum;
    drop();
    for (auto &q : lent)
      if (!of(q)) q = Missions::Slot();
    swept.clear();
    board.clear(), streets.clear(), calls.clear(), spared = 0, wait = 0, stage = BED_UP, cargo = bed = Missions::Slot();
  }
  void drop() {
    if (as == FIRE) as = -1, fireOut();
    if (as == BINS) as = -1, crewIn(of(lorry)), rounds.kept = -1;
    if (CastMember &b = missions.act[1]; as == TOW && b.on) b.walk(b.p + yawDir(b.yaw - 1.6f) * 40.f, 1.5f, true);
    if (CastMember &a = missions.act[0]; as == TOW && a.on) a.walk(a.p + yawDir(a.yaw + 1.6f) * 40.f, 1.5f, true);  // he finds another way
    for (auto *q : {&rig, &called}) {
      if (Vehicle *c = of(*q); c && (q->i != cargo.i || q->gen != cargo.gen)) c->mission = c->locked = false;
      *q = Missions::Slot();
    }
    for (auto *q : {&paper.other[0], &paper.other[1], &paper.tail})
      if (Vehicle *c = of(*q)) c->mission = false;
    if (paper.on) paper = Paper();
    levers.on = false;
    as = -1, st = 0, away = 0, quitT = 0, wait = 0, told_ = false;
  }
  // T, and T again within four seconds.
  bool giveUp(const char *a, const char *b, float mark, float dt) {
    quitT = std::max(0.f, quitT - dt);
    if (!gKeys.retry.hit || missions.talking()) return false;
    gKeys.retry = false;
    if (quitT > 0) return failed(a, b, mark), true;
    quitT = 4, gDash.hint("T again: give up this job", 4);
    return false;
  }
  // True while he sits in the truck of the job; else he is told where it is, and after a while it is over.
  template <class F>
  bool truckLost(const Vehicle *c, float dt, F &&fits) {
    if (c) return away = 0, true;
    away += dt;
    const Vehicle *b = nullptr;
    for (auto &q : cars.v)
      if (q.on && fits(q) && !q.wrecked && q.driver == DR_NONE && (!b || len(q.p - hero.p) < len(b->p - hero.p))) b = &q;
    if (away > 90) return failed("JOB OVER", "No truck, no work", .3f), false;
    gDash.timer = 90 - away;
    if (tractor() || plough() || packer() || wrecker()) {  // another truck for work: it has none for him as long as the first job is open
      static const char *JOB[] = {"The load", "The plow job", "The tow job", "The garbage round"};
      if (quitT <= 0) gDash.hint(std::string(JOB[as]) + " is still open.  T: give it up", .2f);
      return missions.noGoal(std::string(JOB[as]) + " is still open: go back to its truck"), false;
    }
    if (!b || len(b->p - hero.p) > 150) return missions.noGoal("Get back in the truck, or the job is over"), false;
    gDash.task = "Get back in the truck", gDash.goalOn = true, gDash.goal = b->p;
    return gDash.blip(b->p, 0x4aa8ff, BI_CAR, true), false;
  }
  void finish(int k, long sum, const std::string &word) {
    if (k == HAUL) stamps.earn(Stamps::HAUL);
    if (k == BINS) stamps.earn(Stamps::BINS);
    if (k == FIRE) stamps.earn(Stamps::FIRE);
    done[k]++, care[k] = clampf(care[k] * .8f + shape * .2f, 0, 1), earned += sum;
    drop();
    missions.quit("");
    missions.restT = .5f;
    places.pay(sum, word.c_str());
  }
  std::string promoted(int k, int was) const { return rank(k) > was ? std::string(" By the way, you are ") + rankName(rank(k)) + " now. Better work for you." : ""; }
  static Vehicle *of(Missions::Slot s) { return s.i >= 0 && cars.v[s.i].on && cars.v[s.i].gen == s.gen ? &cars.v[s.i] : nullptr; }
  static vec3 ground(vec2 p) { return {p.x, gTown.lift(p.x, p.y), p.y}; }
  // How far he has come in a trade: 0 new, 1, 2, 3. Rough hands are not given the good work.
  int rank(int k) const { return done[k] >= 15 && care[k] > .75f ? 3 : done[k] >= 7 && care[k] > .65f ? 2 : done[k] >= 2 ? 1 : 0; }
  static const char *rankName(int n) {
    static const char *N[] = {"new on the job", "a regular", "trusted", "one of the best"};
    return N[n];
  }

  // ---- vehicles that wait for whoever wants to work ----
  struct Stand {
    int kind;
    const char *map;
    vec2 at;
    float yaw;  // degrees
    unsigned col;
  };
  static const std::vector<Stand> &stands() {
    struct Hall {
      vec2 at;
      float yaw;
    };
    static const std::vector<Stand> none, london = [] {
      std::vector<Stand> o = {
#include "trades_places.inc"
      };
      for (const Hall &h : std::vector<Hall>{
#define HALLS
#include "trades_places.inc"
#undef HALLS
           })
        o.push_back({VK_PUMPER, "FIRE STATION", h.at, h.yaw, 0xb4141a});
      if (const Kit::Garage *s = Kit::shed()) {  // no work, only there, nose to the door
        const vec3 p = s->at({-1.75f, 0, 0});
        o.push_back({VK_CART, nullptr, {p.x, p.z}, s->yaw * 180 / PI, 0x2f5c3e});
      }
      return o;
    }();
    return gTown.file == "london-on" ? london : none;
  }
  static const int STANDS = 48;
  Missions::Slot lent[STANDS];
  void init() const {
    for (auto &s : stands())
      if (s.map) chart.fixed.push_back({ground(s.at) + vec3{0, 1, 0}, s.kind == VK_PUMPER ? 0xff5a3au : 0xffb03au, s.kind == VK_PUMPER ? BI_FIRE : BI_TRUCK, false, s.map});
  }
  static bool own(const Vehicle &c) { return c.his || missions.his(c) || c.id == player.target; }
  static void clearAround(vec3 p, float yaw, int kind) {  // nothing of the street's stands where one of ours is put
    for (auto &c : cars.v)
      if (c.on && c.id != hero.veh && !c.mission && !own(c) && fabsf(c.p.y - p.y) < 3 && meet(p, yawDir(yaw), VEH[kind].half, c.p, norm(flat(c.fwd()) + vec3{1e-4f, 0, 0}), c.s().half)) cars.remove(c.id);
  }
  // A vehicle at p as soon as the ground there is loaded; it takes the place of the farthest one if the list is full.
  static int put(int kind, vec3 p, float yaw, vec3 col) {
    if (len(flat(p - hero.p)) > 150 || !Driver::loaded(p)) return -1;
    clearAround(p, yaw, kind);
    for (auto &c : cars.v)
      if (c.on && own(c) && fabsf(c.p.y - p.y) < 3 && meet(p, yawDir(yaw), VEH[kind].half, c.p, norm(flat(c.fwd()) + vec3{1e-4f, 0, 0}), c.s().half)) {
        gDash.hint("Your car is in the way here", .3f);
        return -1;
      }
    int i = cars.spawn(kind, p, yaw, VM_PARKED, col);
    if (i < 0) {
      int far_ = -1;
      for (auto &c : cars.v)
        if (c.on && !c.mission && !c.his && c.id != hero.veh && c.driver != DR_COP && len(c.p - hero.p) > 60 && (far_ < 0 || len(c.p - hero.p) > len(cars.v[far_].p - hero.p))) far_ = c.id;
      if (far_ < 0) return -1;
      cars.remove(far_), i = cars.spawn(kind, p, yaw, VM_PARKED, col);
    }
    if (i >= 0) cars.v[i].mission = true, cars.v[i].fuel = .9f, cars.v[i].run[0] = ploughs(kind, cars.v[i].col), cars.v[i].locked = false;  // blade up
    return i;
  }
  void yards() {
    const auto &L = stands();
    for (size_t i = 0; i < L.size() && i < STANDS; i++) {
      const vec3 p = L[i].map ? ground(L[i].at) : vec3{L[i].at.x, gTown.height(L[i].at.x, L[i].at.y) + .02f, L[i].at.y};
      const float d = len(flat(p - hero.p));
      Vehicle *c = of(lent[i]);
      if (c && c->wrecked && c->id != hero.veh && as < 0) {
        c->mission = false, lent[i] = Missions::Slot();
        continue;
      }
      if (c && len(flat(c->p - p)) > 6) {  // he has it. Another one comes once he is well away
        if (c->id != hero.veh && as < 0 && d > 300) c->mission = false, lent[i] = Missions::Slot();
        continue;
      }
      if (!L[i].map && !c && gWrecks.of(Kit::shedHouse).down) continue;  // its garage lies in ruins
      if (!c && lent[i].i >= 0 && d < 250) continue;
      if (!c && (lent[i] = Missions::Slot(), d < 145 && d > 12))
        if (const int k = put(L[i].kind, p, L[i].yaw * PI / 180, rgb(L[i].col)); k >= 0) lent[i] = {k, cars.v[k].gen};
    }
  }

  // ==== trucking ====
  struct Dock {
    vec2 p;     // where the middle of a trailer stands that is backed in, as Traffic::homeCars() has it
    float yaw;  // degrees, out of the wall
    const char *name;
    int hard;   // from which rank on
  };
  static const std::vector<Dock> &docks() {
    static const std::vector<Dock> none, london = {
#define DOCKS
#include "trades_places.inc"
#undef DOCKS
    };
    return gTown.file == "london-on" ? london : none;
  }
  struct Goods {
    const char *what;
    float frail, heavy, pays;  // what a knock does; tonnes more or less than sixteen for the trailer and what is in it, as a share of the whole rig; times the usual rate
    int rank;
  };
  static const std::vector<Goods> &goods() {
    static const std::vector<Goods> L = {{"Paper towels", .4f, -.25f, 1, 0}, {"Road salt in bags", .15f, .30f, 1.1f, 0}, {"Flat-pack wardrobes", .8f, -.05f, 1.1f, 0}, {"Canned tomatoes", .6f, .22f, 1.1f, 0}, {"Winter tires", .2f, .05f, 1, 0},
                                         {"Maple syrup in glass", 1.1f, .12f, 1.3f, 1}, {"Kegs for the patios", .7f, .26f, 1.2f, 1}, {"Gearboxes", .5f, .30f, 1.25f, 1}, {"Butter tarts, a lot", 1.2f, -.20f, 1.3f, 1},
                                         {"Window glass", 1.7f, .10f, 1.6f, 2}, {"Eggs", 1.8f, -.10f, 1.6f, 2}, {"A pipe organ in parts", 1.9f, -.05f, 1.9f, 3}, {"Hospital scanners", 2.0f, 0, 2.0f, 3}};
    return L;
  }
  struct Load {
    int from = -1, to = -1, good = 0;
    float way = 0, fetch = 0;
    long pay = 0;
    vec3 a, b;  // the lane before each
  };
  std::vector<Load> board;
  std::future<std::vector<Load>> seek;
  Load load;
  Missions::Slot rig;  // the trailer of the job
  int st = 0, tries = 0;  // 0 to fetch, 1 under way
  float clock = 0, whole = 0, shape = 1, away = 0, quitT = 0, sayT = 0, knockT = 0, lowT = 0, health = 1;
  bool back_ = false;
  Missions::Slot spared_;
  uint32_t spared = 0;  // gen of the trailer just let go: it does not catch again before he has pulled out
  float wait = 0;       // seconds left of the work with legs and hoses
  bool raise = false;   // which work that is

  static vec2 outOf(const Dock &d) { return {cosf(d.yaw * PI / 180), sinf(d.yaw * PI / 180)}; }
  static Vehicle *tractor() { return hero.riding() && hero.veh >= 0 && cars.v[hero.veh].kind == VK_SEMI && !cars.v[hero.veh].wrecked ? &cars.v[hero.veh] : nullptr; }

  // Trailer and tractor by hand, on a job or not.
  void couple(float dt) {
    Vehicle *c = tractor();
    if (!c) return void(wait = 0);
    if (Vehicle *t = cars.mate(*c)) {
      const float v = fabsf(c->speed());
      if (wait > 0) {
        if (v > .6f) return void(wait = 0);
        gDash.own(raise ? "Hoses and lights on, winding up the legs..." : "Legs down, hoses off...");
        if (fmodf(wait, .5f) < dt) noiseAt(SX_CLICK, t->at({4.6f, .8f, -1.2f}), .5f, .6f);
        t->run[0] = raise ? std::min(t->run[0], sat(wait / 4)) : std::max(t->run[0], 1 - sat(wait / 4));
        if ((wait -= dt) > 0) return;
        t->run[0] = raise ? 0 : 1;
        if (!raise) {
          c->tow = t->tow = -1, spared = t->gen;
          t->mission |= as == HAUL, t->driver = DR_NONE;
          if (!t->mission) t->stolen = true;
          noiseAt(SX_AIRBRAKE, c->at(HITCH), .8f);
          if (as != HAUL) gDash.hint("The trailer stands on its own. Pull out slowly", 3);
        } else
          noiseAt(SX_AIRBRAKE, c->at(HITCH), .5f, 1.2f);
        return;
      }
      if (t->run[0] > .02f) {  // still on its legs
        if (v > .5f) {
          for (Vehicle *q : {c, t}) q->v -= flat(q->v) * std::min(1.f, 1.2f * dt);
          if (fx.r.chance(.3f)) fx.sparks(t->at({4.6f, .06f, fx.r.chance(.5f) ? .78f : -.78f}), t->v * .4f, 2);
          if (fmodf(gTime, .35f) < dt) noiseAt(SX_SCRAPE_CAR, t->at({4.6f, .1f, 0}), .5f, .8f);
          gDash.hint("The legs are still down. Stop, and press E", .2f);
        } else {
          gDash.own("E: hoses on, legs up");
          if (gKeys.act) gKeys.act = false, wait = 4, raise = true;
        }
        return;
      }
      const bool docked = as == HAUL && st == 1 && of(rig) == t && home(*t, nullptr);
      if (v < .3f && (docked || c->in.hand)) {
        gDash.own(docked ? "On the dock. E: legs down, drop the trailer" : "E: legs down, drop the trailer");
        if (gKeys.act) gKeys.act = false, wait = 4, raise = false;
      } else if (v < .1f && as < 0 && told < 2 && stood(dt) > 1.2f)
        gDash.hint("To drop the trailer: hold the handbrake, then E", 5), told++, still = -1e9f;
      return;
    }
    wait = 0;
    // alone: is there one behind him?
    const vec3 f = c->fwd();
    Vehicle *t = nullptr;
    float bd = 14;
    for (auto &o : cars.v)
      if (o.on && o.kind == VK_TRAILER && !o.wrecked && !cars.mate(o))
        if (const float d = len(flat(o.at(KINGPIN) - c->at(HITCH))); d < bd && fabsf(o.p.y - c->p.y) < 1.5f) bd = d, t = &o;
    if (!t) return void(spared = 0);
    const vec3 l = c->local(t->at(KINGPIN)) - HITCH;
    const float bend = wrapPi(t->yaw() - c->yaw()), v = dot(c->v - t->v, f);
    if (spared == t->gen) {
      if (l.x < -1.4f) spared = 0;
      else if (l.x < .15f) return gDash.hint("Pull out slowly", .2f);
    }
    if (l.x > 1 || fabsf(bend) > 1.2f) return;
    if (fabsf(l.z) < .42f && l.x > -.30f && fabsf(bend) < .62f && v < .2f) {
      if (v < -2.6f) return;  // too hard: the solver has it
      cars.couple(c->id, t->id);
      t->mode = VM_SIM, t->idle = 0, t->run[0] = 1, t->mission |= as == HAUL && of(rig) == t;
      spared = 0;
      noiseAt(SX_CLANK, c->at(HITCH), 1, .5f), noiseAt(SX_THUD, c->at(HITCH), .8f, .7f);
      c->jolt = std::max(c->jolt, .2f);
      return;
    }
    if (l.x < 0) {
      const float off = l.z;  // the pin, seen by him facing forward
      gDash.hint(fmt("Back under the trailer: %.1f m", -l.x) + (fabsf(off) > .3f ? fmt(", pin %.1f m to the %s", fabsf(off), off < 0 ? "driver's side" : "passenger side") : ", pin in line") +
                     (fabsf(bend) > .3f ? fmt(", %d degrees askew", (int)(fabsf(bend) * 57.3f)) : ""), .2f);
    }
  }
  int told = 0;
  float still = 0;
  float stood(float dt) { return still += dt; }

  // How a trailer stands to a place at a dock, as the driver sees it.
  struct Lie {
    float gap, off, bend;  // metres to the wall; to the passenger side of the middle; radians
  };
  Lie lie(const Vehicle &t, const Dock &d) const {
    const vec2 v = outOf(d), u{-v.y, v.x}, wall = d.p - v * (VEH[VK_TRAILER].half.x + .5f);
    const vec3 e = t.at({-VEH[VK_TRAILER].half.x, 1, 0});
    const vec2 w = vec2{e.x, e.z} - wall;
    return {dot(w, v), dot(w, u), wrapPi(t.yaw() - d.yaw * PI / 180)};
  }
  bool home(const Vehicle &t, Lie *o) const {
    if (load.to < 0) return false;
    const Lie l = lie(t, docks()[load.to]);
    if (o) *o = l;
    return l.gap < 1.0f && l.gap > -1 && fabsf(l.off) < .65f && fabsf(l.bend) < .085f;
  }
  // The place at the wall is his: the town's own trailer does not stand there.
  void hold(const Dock &d) {
    for (int i : traffic.near_) {
      Traffic::Spot &k = traffic.spot[i];
      if (k.kind < 0 || len(vec2{k.p.x, k.p.z} - d.p) > 2) continue;
      if (k.car >= 0) {
        if (life.seen(k.p) && len(k.p - hero.p) < 60) continue;
        cars.remove(k.car);
      }
      k.gone = gTime;
    }
  }
  Vehicle *fetchable() {
    if (Vehicle *t = of(rig)) return t;
    const Dock &d = docks()[load.from];
    const vec3 p = ground(d.p);
    for (auto &c : cars.v)
      if (c.on && c.kind == VK_TRAILER && !cars.mate(c) && !c.wrecked && len(flat(c.p - p)) < 1.5f) {
        c.mission = true, rig = {c.id, c.gen};
        break;
      }
    if (!of(rig)) hold(d);
    if (!of(rig))
      if (const int i = put(VK_TRAILER, p, d.yaw * PI / 180, {1, 1, 1}); i >= 0) rig = {i, cars.v[i].gen};
    if (Vehicle *t = of(rig)) return t->run[0] = 1, t->run[1] = goods()[load.good].heavy, t;
    return nullptr;
  }

  // ---- the load board ----
  static bool lowOn(const std::vector<RoadMap::Leg> &w) {
    for (auto &q : w)
      if (const int n = gMap.lane[q.lane].road; n >= 0 && n < (int)gTown.road.size() && gTown.road[n].low) return true;
    return false;
  }
  static float length(const std::vector<vec3> &w) {
    float l = 0;
    for (size_t i = 1; i < w.size(); i++) l += len(w[i] - w[i - 1]);
    return l;
  }
  static vec3 laneBy(const Dock &d) {  // the lane one leaves for it: nearest to the ground before the nose of the trailer
    const vec2 q = d.p + outOf(d) * 24.f;
    float s;
    const int l = gMap.nearest(ground(q), &s, {0, 0, 0}, false, 160);
    return l < 0 ? ground(q) : gMap.at(l, s);
  }
  void ask() {  // three loads, the ways worked out beside the game
    if (seek.valid()) return;
    std::vector<Load> o;
    const int n = rank(HAUL);
    const auto &D = docks();
    if (D.size() < 3) return;
    std::vector<std::pair<float, int>> near_;
    for (int i = 0; i < (int)D.size(); i++)
      if (D[i].hard <= n) near_.push_back({len(D[i].p - vec2{hero.p.x, hero.p.z}), i});
    std::sort(near_.begin(), near_.end());
    for (int k = 0; k < 60 && o.size() < 9; k++) {
      Load q;
      q.from = near_[r.i(near_.size() < 3 || near_[1].first > 1500 + 700 * n ? 1 : n ? 3 : 2)].second;
      std::vector<std::pair<float, int>> to;  // a new driver is not sent through the whole town
      for (auto &e : near_)
        if (const float d = len(D[e.second].p - D[q.from].p); d > 700) to.push_back({d, e.second});
      std::sort(to.begin(), to.end());
      if (to.empty()) continue;
      int many = 0;
      while (many < (int)to.size() && to[many].first < 2600 + 2400 * n) many++;
      q.to = to[r.i(std::min(std::max(many, 5), (int)to.size()))].second;
      do q.good = r.i((int)goods().size());
      while (goods()[q.good].rank > n);
      o.push_back(q);
    }
    const Vehicle *c = missions.mine();
    seek = std::async(std::launch::async, [o, me = hero.p, head = c ? c->fwd() : vec3{0, 0, 0}, n] {
      std::vector<Load> b;
      for (Load q : o) {
        bool same = false;
        for (auto &e : b) same |= e.good == q.good || e.to == q.to;
        if (same || b.size() >= 3) continue;
        std::vector<RoadMap::Leg> w0, w1;
        q.a = laneBy(docks()[q.from]), q.b = laneBy(docks()[q.to]);
        q.fetch = length(gMap.route(me, q.a, head, &w0)), q.way = length(gMap.route(q.a, q.b, {0, 0, 0}, &w1));
        if (q.way < 500 || lowOn(w0) || lowOn(w1)) continue;  // no dispatcher sends a truck under those bridges
        // a little under what a minute of driving people earns, and backing in is paid as well
        q.pay = lroundf(((q.way + q.fetch * .7f) / 9.f + 150) / 60 * 46 * goods()[q.good].pays * (1 + .08f * n) / 5) * 5;
        b.push_back(q);
      }
      return b;
    });
  }
  bool asked = false;
  float askT = 0;
  void offer(float dt) {  // sitting in a tractor without a job
    Vehicle *c = tractor();
    if (!c || missions.cur >= 0 || missions.restT > 0 || hero.heat > 0 || docks().empty()) {
      if (!c) asked = false;
      return void(askT = 0);
    }
    if (seek.valid() && seek.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
      board = seek.get();
      if (asked) page();
      asked = false;
    }
    if (cars.mate(*c) || gigs.phone()) return;
    askT += dt;
    if (askT < 8 || len(c->v) < .5f) gDash.hint(asked ? "Asking dispatch..." : "E: ask dispatch for a load", .2f);
    if (gDash.owned() || !gKeys.act) return;
    gKeys.act = false;
    if (gEnv.live) return gDash.hint("Loads are for your own game: others here would not see the trailer", 4);
    if (!asked) asked = true, ask();
  }
  static std::string far_(float m) { return Gigs::dist(m); }
  void page() {
    gigs.row.clear();
    for (size_t i = 0; i < board.size(); i++) gigs.row.push_back({Gigs::TRADE + (int)i, fmt("$%ld  %s, %s", board[i].pay, goods()[board[i].good].what, far_(board[i].way).c_str()), nullptr});
    if (board.empty()) gigs.row.push_back({Gigs::AWAY, "Nothing just now. Ask again", nullptr});
    else gigs.row.push_back({Gigs::AWAY, "None of these", nullptr});
    gigs.title = "LOAD BOARD", gigs.at = 0, gigs.pageT = -6;
    snd.play(SX_PAGER, .5f);
  }
#include "trades_plough.inc"
#include "trades_tow.inc"
#include "trades_repo.inc"
#include "trades_bins.inc"
#include "trades_fire.inc"
  void take(int k) {
    if (k >= 30) return chosen(k - 30);
    if (k >= 20) return takeCall(k - 20);
    if (k >= 10) return takeStreet(k - 10);
    if (k < 0 || k >= (int)board.size() || !tractor() || missions.cur >= 0) return;
    load = board[k];
    board.clear();
    missions.sideBegin(Missions::TRADE);
    drop();
    as = HAUL;
    shape = 1, back_ = false, tries = 0, knockT = sayT = 0;
    clock = whole = (load.fetch + load.way) / 7.f + 300;
    gigs.feelStart();
    const Goods &g = goods()[load.good];
    static const char *S[] = {"Bev here. Trailer is on the wall, all loaded.", "Bev here. They are waiting for it, but nobody cries over five minutes.", "Bev here. Back in gently, they just painted the bumpers."};
    gDash.talk("DISPATCH", std::string(S[r.i(3)]) + (g.frail > 1 ? " And it breaks, so easy on the brakes." : g.heavy > .2f ? " It is a heavy one, brake early." : ""));
  }
  void failed(const char *a, const std::string &b, float mark) {
    if (as >= 0) care[as] = clampf(care[as] * .8f + mark * .2f, 0, 1);
    if (Vehicle *t = of(rig)) t->stolen = true;
    drop();
    missions.quit("");
    gDash.say(a, b, 0xff5a4a, 3.5f);
  }
  void hurt(float by) { shape = std::max(0.f, shape - by * goods()[load.good].frail); }
  void haul(float dt) {
    const Goods &g = goods()[load.good];
    const Dock &A = docks()[load.from], &B = docks()[load.to];
    Vehicle *c = tractor(), *t = fetchable();
    clock -= dt, sayT = std::max(0.f, sayT - dt);
    if (giveUp("LOAD GIVEN UP", st ? "Somebody else fetches the trailer" : "Bev finds another driver", st ? .3f : .8f, dt)) return;
    if (st == 1 && (!t || t->wrecked || t->health < .04f)) return failed("LOAD LOST", "The insurance people would like a word", 0);
    if (clock < -600) return failed("LOAD CANCELLED", "They have sent the night shift home", .2f);
    if (!truckLost(c, dt, [](const Vehicle &q) { return q.kind == VK_SEMI; })) return;
    gDash.timer = std::max(0.f, clock);
    const bool on = t && cars.mate(*c) == t;
    gDash.thenOn = !on, gDash.then = load.b;
    if (t) hold(B);
    if (!on) {
      if (cars.mate(*c)) return missions.noGoal("Drop this trailer first: hold the handbrake, then E");
      const vec3 nose = t ? t->at(KINGPIN) : ground(A.p + outOf(A) * 9.f);
      const bool close = len(flat(nose - hero.p)) < 70;
      missions.goal(close ? nose + yawDir(t ? t->yaw() : A.yaw * PI / 180) * 3.f : load.a, st ? "Go back for your trailer" : std::string("Fetch the trailer with ") + low(g.what) + ": " + A.name, 1.5f, close);
      return;
    }
    if (!st) {
      if (t->run[0] > .02f) return missions.noGoal("Connect the trailer");
      st = 1, gigs.feelStart(), health = t->health, back_ = false, tries = 0;
      gDash.hint("Easy out of the yard: the trailer cuts the corner. T: give up the load", 6);
    }
    feel(*c, *t, dt);
    gDash.meter = shape, gDash.meterName = shape > .92f ? "LOAD: NOT A SCRATCH" : shape > .6f ? "LOAD: SHAKEN" : shape > .25f ? "LOAD: DAMAGED" : "LOAD: MOSTLY PIECES";
    const vec2 v = outOf(B);
    const float d = len(vec2{t->p.x, t->p.z} - B.p);
    const bool close = d < 75;
    const vec3 wall = ground(B.p - v * 7.6f);
    missions.goal(close ? wall : load.b, std::string(close ? "Back the trailer onto the free dock: " : "Bring ") + (close ? B.name : low(g.what) + " to " + B.name), 1.4f, close);
    if (!close) return;
    // the free place, laid out on the ground as they paint it
    for (float s : {-1.f, 1.f})
      for (float x : {2.f, 9.f, 16.f}) beacons.add(ground(B.p + v * x + vec2{-v.y, v.x} * (s * 1.9f)), .10f, 0xffd040, false);
    const bool now = t->speed() < -.25f;
    if (now && !back_ && d < 45) tries++;
    if (now) back_ = true;
    else if (t->speed() > .5f) back_ = false;
    Lie l;
    if (!home(*t, &l) && d < 45 && fabsf(l.bend) < 1.2f)
      gDash.hint(fmt("%.1f m to the wall", std::max(0.f, l.gap)) + (fabsf(l.off) > .3f ? fmt(", tail %.1f m too far to the %s", fabsf(l.off), l.off > 0 ? "passenger side" : "driver's side") : ", in line") +
                     (fabsf(l.bend) > .06f ? fmt(", %d degrees askew", (int)ceilf(fabsf(l.bend) * 57.3f)) : ""), .2f);
  }
  static std::string low(const char *s) {
    std::string o = s;
    o[0] = (char)tolower(o[0]);
    return o;
  }
  // Called when the trailer of the job stands alone again.
  bool finished() {
    Vehicle *t = of(rig);
    if (as != HAUL || st != 1 || !t || cars.mate(*t) || !home(*t, nullptr) || spared != t->gen) return false;
    const float late = std::max(0.f, -clock), on = clampf(1 - late / 400, .5f, 1), whole_ = .35f + .65f * shape;
    const int n = rank(HAUL);
    const bool neat = tries <= 1, clean = shape > .92f;
    const long bonus = lroundf(load.pay * ((neat ? .15f : 0) + (clean ? .15f : 0) + (late <= 0 ? .1f : 0)) / 5) * 5, sum = std::max(20L, lroundf(load.pay * on * whole_)) + bonus;
    const std::string word = std::string(neat ? "in at the first go" : fmt("in at go %d", tries)) + (clean ? ", not a scratch" : shape > .6f ? ", a bit shaken" : ", they are sorting the pieces") + (late > 0 ? ", late" : ", on time");
    finish(HAUL, sum, word);
    if (clean) karma.add(1, "A load brought in whole");
    static const char *G[] = {"Look at that. You could post a letter in that gap.", "Beautiful. I told them you were good.", "That was so gentle the forklift guy did not wake up."},
                      *O[] = {"It is in. It counts.", "Well, it is there. So is most of the load.", "They found the box marked FRAGILE. All over."};
    gDash.talk("DISPATCH", std::string(neat && clean ? G[r.i(3)] : shape > .6f ? O[0] : O[1 + r.i(2)]) + promoted(HAUL, n));
    return true;
  }
  void feel(const Vehicle &c, const Vehicle &t, float dt) {
    float bad;
    const int f = gigs.feel(dt, bad, 6.2f);  // the brake key alone gives 5.3 and must not cost him
    knockT = std::max(0.f, knockT - dt);
    float hit = 0;
    if (t.hitT < dt * 1.5f && t.hitV > 1.6f) hit = t.hitV * .035f;
    if (health - t.health > .01f) hit = std::max(hit, (health - t.health) * 1.5f);
    health = t.health;
    if ((f & 1 || hit > 0) && knockT <= 0) {
      hurt(clampf(std::max(f & 1 ? .06f + bad * .5f : 0.f, hit), .03f, .5f)), knockT = 1;
      if (sayT <= 0) gDash.hint("Something fell over back there", 2.5f), sayT = 6;
    } else if (f & 2 && knockT <= 0) {
      hurt(.03f);
      if (sayT <= 0) gDash.hint("Easy: the load is shifting", 2.5f), sayT = 8;
    } else if (f & 4) {
      hurt(.004f);
      if (sayT <= 0) gDash.hint("Too fast for the sign. The truck writes it all down", 2.5f), sayT = 12;
    }
    if (t.up().y < .8f) hurt(dt);
    (void)c;
  }
  // A truck of four metres and a bridge that is lower.
  void warn(float dt) {
    if (const Vehicle *q = tractor(), *b = q ? cars.mate(*q) : nullptr; b && len(q->v) < 1.5f)
      for (auto &e : trains.cross)
        if (fabsf(e.p.x - b->p.x) < 25 && fabsf(e.p.z - b->p.z) < 25)
          if (const vec3 l = b->local(e.p); fabsf(l.x) < b->s().half.x + 4 && fabsf(l.z) < 6) gDash.hint(e.shut > .02f ? "A TRAIN: your trailer is on the tracks. Drive!" : "Your trailer is on the tracks", .3f);
    const Vehicle *c = tractor();
    if (!c || (lowT -= dt) > 0) return;
    lowT = .5f;
    float s;
    const int l = gMap.nearest(c->p, &s, c->fwd(), false, 9);
    if (l < 0 || len(c->v) < 3) return;
    const auto bad = [](int k) {
      const int n = gMap.lane[k].road;
      return n >= 0 && n < (int)gTown.road.size() && gTown.road[n].low;
    };
    if (bad(l)) gDash.hint("LOW BRIDGE ahead: this truck does not fit under", 3), lowT = 3;
  }

  // ---- every tick ----
  void step(float dt) {  // before the jobs, so that E is for the truck he sits in
    if (!gTown.on) return;
    yards();
    if (as >= 0 && missions.cur != Missions::TRADE) {  // knocked out, arrested, another game
      drop();
    }
    towing(dt), sweep(dt);
    if (hero.dead || hero.busted) return;
    if (!tractor() || len(tractor()->v) > .3f) still = 0;
    warn(dt);
    couple(dt);
    if (finished()) return;
    offer(dt), plougher(dt), tower(dt), binman(), fireman(dt);
  }
  void job(float dt) {  // as Missions::TRADE
    if (as == HAUL) haul(dt);
    else if (as == PLOW) ploughing(dt);
    else if (as == TOW) towJob(dt);
    else if (as == BINS) round_(dt);
    else if (as == FIRE) fireJob(dt);
    else missions.quit("");
  }
};
static Trades trades;
void Missions::trade(float dt) { trades.job(dt); }
static void tradeTake(int k) { trades.take(k); }
static const bool gHallsKnown = (fires.hall = Trades::hallAt, fires.nearestHall = Trades::hallNear, Trains::engine = [](vec3 p, float flames) { return fires.call(p, flames); }, true);
