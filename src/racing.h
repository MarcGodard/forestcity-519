// ============================================================================
//  16d. RACING AT THE SPEEDWAY
//     Friday nights from May to September: the lamps burn, he signs in at the
//     shed in the infield, brings a late model or rents the house car, turns
//     two laps against the clock, runs a heat of 8 laps and a feature of 20,
//     and is paid by where he comes in. The others drive the same car by the
//     same physics (driveCar in crash.h) with their own eyes for a gap: they
//     lift, run high or low, lean on each other, push too hard and spin. On all
//     other days, ten to eight, the track is open for laps with a clock.
//     Who does not sign in sees the same show from the stands.
//     Races among friends, and laps against theirs: rivals.h, which borrows the
//     track, the drivers, the flags and the clock from here.
// ============================================================================
static int crewPaint();  // tale_oval.h: the race car his crew brings along, as a number of RACER, or -1
struct Speedway {
  enum Stage { IDLE, OPEN, WARM, QUALI, WAIT, PACE, GREEN, CAUTION, OVER };
  enum Flag { F_NONE, F_GREEN, F_YELLOW, F_WHITE, F_CHECKER };
  static constexpr int FIELD = 16, HEAT = 8, HEAT_LAPS = 8, LAPS = 20;
  static constexpr long FEE = 60, RENT = 240, BEND = 500, PRACTICE = 90;
  static constexpr float OUT_S = 104, OUT_LEFT = 6.5f;  // where the way out of the pits meets the track, north of the pit wall
  static constexpr float GONE = 99;  // to the left of the line: towed away
  static constexpr float PACE_V = 23, HOT = 1.58f;  // metres a second behind the pace car; side grip of the best driver's car, see profile()
  static constexpr vec2 SHED{-13710, 5932};  // before the long side of the technical shed
  struct Entry {
    std::string name;  // of a friend, see rivals.h
    int paint = 0, car = -1, hint = -1, laps = -1, place = 0, grid = 0;
    uint32_t gen = 0;
    bool you = false, out = false, home = false, spun = false, far_ = false;  // far_: he has been on the other side of the track since he was last at the line
    float skill = .8f, s = 0, left = 0, lapT = 0, last = 0, best = 0, quali = 0, t = 0;  // t: when he finished
    float lane = 0, want = 0, think = 0, nerve = 1, push = 0, snap = 0, stopT = 0, wrong = 0, mu = HOT, thr = 0, wave = 0, slow = 0, cap = 0;  // cap: never faster than this, 0: as fast as he can
    float prog() const { return laps + s / gTown.oval.round; }
  };
  Stage stage = IDLE;
  Flag flag = F_NONE;
  std::vector<Entry> e;
  std::vector<int> order;  // as they run
  int laps = 0, session = 0, showDay = -1;  // session: 1 heat, 2 feature
  float t = 0, flagT = 0, clean = 0, cheerT = 0, stuck = 0, outT = 0, paceLeft = 0, pitT = 0, light = 0, told = 0;
  int pace = -1, crew = -1;
  float led = 0, inT = 0;  // metres behind the pace car since it came out; seconds since it went in
  std::vector<uint32_t> ours;  // cars that were put here: none of them is his own, wherever he takes it
  uint32_t paceGen = 0;
  float paceS = 0, paceV = 0, paceLane = 0;
  bool lost = false, paceIn = false, renting = false, signedIn = false, last_ = false;
  long won = 0, paid = 0;  // paid: fee and rent, his again until there is a result for them
  int sector = -1;
  // his own, in the save
  float best = 0;             // seconds for a lap, in a late model
  int starts = 0, wins = 0, top = 0, day = 0, ahead8 = 0;  // day: the last race night he took part in; ahead8: in its feature 1 before number 8, 2 behind her, 0 no telling
  // his clock on open days
  float lapT = 0, lap = 0, lapBest = 0, prevS = 0, off = 0;
  int hint = -1;
  bool rolling = false;
  Rng r{519};

  // ---- when ----
  static bool here() { return gTown.on && gTown.oval.on; }
  static bool season(int d) {
    int y, m, q;
    Env::dateOf(d, y, m, q);
    return m >= 5 && m <= 9;
  }
  static bool raceDay(int d) { return Env::weekday(d) == 5 && season(d); }
  static constexpr float FROM = 17, TILL = 21.5f;  // sign in, hours
  static bool dry() { return gEnv.rain < .1f && gEnv.wet < .35f; }
  static bool night() { return raceDay(gEnv.day) && gEnv.hour >= FROM && gEnv.hour < 23.5f && dry(); }
  static bool openHours() { return !raceDay(gEnv.day) && gEnv.hour >= 10 && gEnv.hour < 20 && gEnv.snow < .1f; }
  bool racing() const { return stage >= PACE && stage <= CAUTION; }
  Vehicle *car(Entry &q) const { return q.car >= 0 && cars.v[q.car].on && cars.v[q.car].gen == q.gen && fabsf(cars.v[q.car].p.x) < 1e6f && fabsf(cars.v[q.car].p.z) < 1e6f ? &cars.v[q.car] : nullptr; }
  Entry *me() {
    for (auto &q : e)
      if (q.you) return &q;
    return nullptr;
  }
  bool owns(int id, uint32_t gen) const {  // so that Game::nobodys() leaves them alone
    if (pace == id && paceGen == gen) return true;
    for (auto &q : e)
      if (q.car == id && q.gen == gen) return true;
    return false;
  }

  // ---- how fast one can go: along the line and beside it, for so much grip ----
  static constexpr int OFFS = 6;
  static float offAt(int k) { static const float o[OFFS] = {-8, -5.2f, -2.6f, 0, 1.6f, 4.5f}; return o[k]; }
  struct Profile {
    float mu = 0, lap = 0;
    std::vector<float> v[OFFS];
  };
  std::map<int, Profile> prof;  // by grip in hundredths
  const Profile &profile(float mu) {
    const int key = (int)lroundf(mu * 100);
    Profile &p = prof[key];
    if (p.mu > 0) return p;
    p.mu = key / 100.f;
    const Oval &O = gTown.oval;
    const int N = (int)(O.round / 2);
    const float ds = O.round / N;
    for (int k = 0; k < OFFS; k++) {
      std::vector<float> v(N), g(N), c(N);
      for (int i = 0; i < N; i++) {
        float b;
        vec2 way, sl;
        const vec2 q = O.place(i * ds, offAt(k), &way, &b);
        O.grid(q.x, q.y, &sl);
        const float bank = std::max(0.f, -(sl.x * way.y - sl.y * way.x));  // falls to the left
        c[i] = b / std::max(.2f, 1 - b * offAt(k));
        g[i] = 9.81f * (p.mu + bank) / (1 - p.mu * bank);
        v[i] = std::min(48.f, sqrtf(g[i] / std::max(c[i], 1e-4f)));
      }
      for (int round = 0; round < 2; round++) {
        for (int i = 0; i < N; i++) {
          const float left = sqrtf(std::max(0.f, 1 - powf(v[i] * v[i] * c[i] / g[i], 2))), a = std::min(.65f * g[i] * left, 5.3f) - .5f * 1.2f * .92f * v[i] * v[i] / 1270;
          v[(i + 1) % N] = std::min(v[(i + 1) % N], sqrtf(std::max(1.f, v[i] * v[i] + 2 * ds * a)));
        }
        for (int i = N - 1; i >= 0; i--) {
          const int j = (i + 1) % N;
          const float left = sqrtf(std::max(0.f, 1 - powf(v[j] * v[j] * c[j] / g[j], 2)));
          v[i] = std::min(v[i], sqrtf(v[j] * v[j] + 2 * ds * (1.8f + 6.5f * left)));
        }
      }
      if (offAt(k) == 0)
        for (float q : v) p.lap += ds / q;
      p.v[k] = v;
    }
    return p;
  }
  float limit(const Profile &p, float s, float off) const {
    const std::vector<float> &a0 = p.v[0];
    const int N = (int)a0.size();
    s = fmodf(s / gTown.oval.round, 1.f);
    if (s < 0) s += 1;
    const float u = s * N;
    const int i = std::min(N - 1, (int)u), j = (i + 1) % N;
    int k = 0;
    while (k + 2 < OFFS && offAt(k + 1) < off) k++;
    const float t_ = sat((off - offAt(k)) / (offAt(k + 1) - offAt(k)));
    return lerp(lerp(p.v[k][i], p.v[k][j], u - i), lerp(p.v[k + 1][i], p.v[k + 1][j], u - i), t_);
  }

  // Two abreast: the line hugs the wall down the straights and the grass in the turns, so whoever is outside keeps to the wall there and runs high here.
  static float abreast(float s, bool outside) {
    const vec2 w = gTown.oval.wide(s);
    const float in = std::min(w.y - 1.9f, std::max(0.f, 3.8f - w.x));
    return outside ? std::max(in - 3.4f, .4f - w.x) : in;
  }

  // ---- cars on the track ----
  int put(int kind, float s, float off, vec3 col, float v) {
    const Oval &O = gTown.oval;
    vec2 way;
    const vec2 q = O.place(s, off, &way);
    const float yaw = atan2f(way.y, way.x);
    for (auto &c : cars.v)  // whoever stands there gives way
      if (c.on && c.id != hero.veh && !c.guest && !owns(c.id, c.gen) && len(vec2{c.p.x, c.p.z} - q) < 3.5f) cars.remove(c.id);
    const int i = cars.spawn(kind, {q.x, gTown.lift(q.x, q.y) + CURB, q.y}, yaw, VM_SIM, col);
    if (i < 0) return -1;
    Vehicle &c = cars.v[i];
    c.p.y = gTown.lift(q.x, q.y) + .03f;
    if (kind == VK_STOCK) ours.push_back(c.gen);
    c.mission = true, c.engine = true, c.driver = DR_RACER, c.fuel = 1;
    c.v = c.fwd() * v;
    c.gear = v > 20 ? 3 : 1;
    for (int w = 0; w < 4; w++) c.wv[w] = v / c.s().wheelR;
    return i;
  }
  void clearField(bool all = true) {
    for (auto &q : e)
      if (Vehicle *c = car(q); c && !q.you) {
        if (c->id != hero.veh) cars.remove(c->id);
        q.car = -1;
      }
    if (pace >= 0 && cars.v[pace].on && cars.v[pace].gen == paceGen && pace != hero.veh) cars.remove(pace);
    pace = -1;
    if (all) e.clear(), order.clear();
  }
  // Moves his car to a place on the track, standing or rolling.
  void seat(Vehicle &c, float s, float off, float v) {
    const Oval &O = gTown.oval;
    vec2 way, sl;
    const vec2 q = O.place(s, off, &way);
    O.grid(q.x, q.y, &sl);
    c.p = {q.x, gTown.lift(q.x, q.y) + .03f, q.y};
    const vec3 n = Town::normal(sl);
    c.q = qbasis(norm(projPlane({way.x, 0, way.y}, n)), n);
    c.v = c.fwd() * v, c.w = {0, 0, 0}, c.mode = VM_SIM, c.idle = 0, c.steer = 0;
    c.gear = v > 20 ? 3 : 1;
    for (int w = 0; w < 4; w++) c.wv[w] = v / c.s().wheelR, c.susp[w] = SUSP_REST;
  }
  void enter(int id) {  // the player at the wheel of car id, wherever he was
    if (hero.veh == id) return;
    if (hero.veh >= 0) cars.v[hero.veh].driver = DR_NONE;
    player.toFoot(cars.v[id].p + vec3{0, .3f, 0}, cars.v[id].yaw());
    cars.v[id].stolen = true;  // no theft
    player.target = id, player.takeWheel();
    cars.v[id].stolen = false;
    player.wire = 0;
    player.board = true;
  }

  // ---- the evening ----
  void field(bool withHim) {  // who has come tonight
    e.clear();
    Rng q{(uint32_t)(gEnv.day * 7919 + 13)};
    std::vector<int> who;
    for (int i = 0; i < STOCK_RENT; i++) who.push_back(i);
    for (int i = (int)who.size() - 1; i > 0; i--) std::swap(who[i], who[q.i(i + 1)]);
    if (const auto k = std::find(who.begin(), who.end(), 1); withHim && k - who.begin() >= FIELD - 1) std::swap(*k, who[FIELD - 2]);  // number 8 is there whenever he is
    for (int i = 0; i < FIELD - withHim; i++) {
      Entry a;
      a.paint = who[i], a.skill = RACER[who[i]].skill;
      a.mu = HOT * (.90f + .10f * a.skill);
      a.quali = profile(a.mu).lap * q.r(1.004f, 1.022f);
      e.push_back(a);
    }
    if (withHim) {
      Entry a;
      a.you = true, a.paint = STOCK_RENT;
      if (hero.veh >= 0) a.car = hero.veh, a.gen = cars.v[hero.veh].gen, a.paint = stockOf(cars.v[hero.veh].col);
      e.push_back(a);
    }
  }
  // The grid of a session, two by two, already rolling behind the pace car on the back stretch.
  void line(int which) {
    session = which, laps = which == 1 ? HEAT_LAPS : LAPS;
    std::vector<int> by;
    for (int i = 0; i < (int)e.size(); i++) by.push_back(i);
    std::sort(by.begin(), by.end(), [&](int a, int b) { return (e[a].quali > 0 ? e[a].quali : 99) < (e[b].quali > 0 ? e[b].quali : 99); });
    if (which == 1) {  // every other one runs in his heat, by time
      std::vector<int> mine;
      int at = 0;
      for (size_t i = 0; i < by.size(); i++)
        if (e[by[i]].you) at = (int)i & 1;
      for (size_t i = at; i < by.size(); i += 2) mine.push_back(by[i]);
      by = mine;
    } else {  // a heat won or lost counts for more than a lap, and the first six start the other way round, to give the stands something to see
      std::stable_sort(by.begin(), by.end(), [&](int a, int b) { return (e[a].place ? e[a].place : 5) < (e[b].place ? e[b].place : 5); });
      if (by.size() > 6) std::reverse(by.begin(), by.begin() + 6);
    }
    order = by;
    const float R = gTown.oval.round, head = R * .57f;  // the whole field on the back stretch, where the wall keeps its distance
    if (pace >= 0 && cars.v[pace].on && cars.v[pace].gen == paceGen) cars.remove(pace);
    for (auto &q : e)
      if (!q.you)
        if (Vehicle *c = car(q)) cars.remove(c->id), q.car = -1;
    pace = put(VK_SALOON, head + 16, 0, {.93f, .93f, .92f}, PACE_V);
    if (pace >= 0) paceGen = cars.v[pace].gen;
    paceS = head + 16, paceV = PACE_V, paceLane = 0, paceIn = false;
    for (size_t i = 0; i < by.size(); i++) {
      Entry &q = e[by[i]];
      const float s = head - (i / 2) * 9.f - (i & 1) * 1.2f, off = abreast(s, i & 1);
      if (q.you) {
        if (Vehicle *c = car(q)) seat(*c, s, off, PACE_V), Places::mend(*c), enter(c->id);
      } else {
        q.left = off, q.car = put(VK_STOCK, s, off, stockPaint(q.paint), PACE_V);
        if (q.car >= 0) q.gen = cars.v[q.car].gen;
      }
      q.grid = (int)i, q.laps = -1, q.hint = -1, q.out = q.car < 0, q.home = q.spun = false, q.lapT = q.last = q.best = q.t = 0;
      q.lane = q.want = off, q.think = r.f() * .3f, q.nerve = 1, q.push = q.snap = q.stopT = q.wrong = q.slow = 0;
      q.s = s;
    }
    for (int i = 0; i < (int)e.size(); i++)
      if (std::find(by.begin(), by.end(), i) == by.end()) e[i].out = true;
    stage = PACE, flag = F_YELLOW, t = 0, flagT = 0, led = inT = 0, last_ = false, clean = 0;
  }

  // ---- at the wheel ----
  float gapTo(const Entry &a, float s) const {  // metres round the track from him to s, -half .. half
    float d = s - a.s;
    const float R = gTown.oval.round;
    while (d > R * .5f) d -= R;
    while (d < -R * .5f) d += R;
    return d;
  }
  static float p_bend(float s) {
    float k;
    gTown.oval.place(s, 0, nullptr, &k);
    return k;
  }
  // Place of whoever runs next before him behind the pace car, wherever that is.
  float nextTo(const Entry &q, float &room_) const {
    const float R = gTown.oval.round;
    const auto far_ = [&](float s) { const float d = fmodf(s - q.s + 2 * R, R); return d < 1 ? R : d; };
    float at = paceS, d = pace >= 0 && !paceIn ? far_(paceS) : 1e9f;
    room_ = 11;
    for (auto &o : e)
      if (&o != &q && !o.out && !o.spun && !(o.you && lost))
        if (const float k = far_(o.s); k < d) d = k, at = o.s, room_ = 9;
    return d > R * .5f ? q.s + (paceIn ? 11 : R * .45f) : at;
  }
  struct Near {
    float ds, dl, v, brakes;  // brakes: metres a second he will have lost by the time one sees it
    bool dead;
  };
  void drive(Entry &q, float dt) {
    Vehicle *c = car(q);
    if (!c) return;
    const Oval &O = gTown.oval;
    const float v = std::max(0.f, dot(c->v, c->fwd())), R = O.round;
    if (!q.you && hero.veh == c->id) return;  // he has taken it, see track()
    if (!q.you) c->driver = DR_RACER;
    c->engine = true, c->in = VehCtl();
    if (q.out) {
      c->in.brk = v > 1 ? .5f : 1;
      return;
    }
    vec2 way;
    O.place(q.s, q.left, &way);
    const float face = dot(vec2{c->fwd().x, c->fwd().z}, way);
    if (face < .2f && racing()) {  // the wrong way round: lets the smoke clear, then turns on the spot
      q.stopT += dt;
      if (q.stopT < 1.2f + q.skill) return void(c->in.brk = 1);
      const float turn = cross2({c->fwd().x, c->fwd().z}, way) > 0 ? 1.f : -1.f;
      c->in.steer = turn, c->in.thr = v < 7 ? .75f : .1f;
      return;
    }
    // who is about
    std::vector<Near> near;
    for (auto &o : e)
      if (&o != &q && o.left < GONE)
        if (Vehicle *k = car(o))
          if (const float d = gapTo(q, o.s); d > -14 && d < 60) near.push_back({d, o.left - q.left, dot(k->v, vec3{way.x, 0, way.y}), k->in.brk > .1f ? 1.2f : 0, o.out || o.spun || (o.you && lost)});
    if (guest)
      if (const float d = gapTo(q, guestS); d > -14 && d < 60) near.push_back({d, guestLeft - q.left, guestV, 0, guestV < 12});
    if (pace >= 0 && paceLeft < 6 && cars.v[pace].on)
      if (const float d = gapTo(q, paceS); d > -14 && d < 60) near.push_back({d, paceLeft - q.left, paceV, 0, paceV < 5});
    const Profile &p = profile(clampf(q.mu * q.nerve, .9f, 1.6f));
    const vec2 room = O.wide(q.s);
    float vmax = 99, cap = 99;
    const float lo = .5f - std::min(room.x, std::min(O.wide(q.s + v * .55f).x, O.wide(q.s + v * 1.1f).x)), hi = std::min(room.y, std::min(O.wide(q.s + v * .5f).y, O.wide(q.s + v).y)) - 1.6f;
    if (stage == PACE || stage == CAUTION || q.home) {  // in line: behind the one before him, no passing
      const bool two = stage == PACE && !q.home;
      const int me_ = q.grid;
      float ahead = paceS, room_ = me_ == 1 && two ? 12 : 11;
      if (two) {
        if (paceIn) ahead = q.s + room_;
        for (auto &o : e)  // the next one before him in his row
          if (!o.out && !o.spun && o.grid < me_ && (o.grid & 1) == (me_ & 1) && gapTo(q, o.s) > 0 && gapTo(q, o.s) < std::max(gapTo(q, ahead), 12.f)) ahead = o.s, room_ = 8.6f;
      } else
        ahead = nextTo(q, room_);
      q.want = q.home ? -5 : two ? abreast(q.s + v * .5f, me_ & 1) : -.8f;
      const float g = gapTo(q, ahead) - room_;
      cap = q.home ? 20 : clampf((paceIn ? PACE_V : clampf(paceV, 10, PACE_V)) + g * .9f, 0, stage == CAUTION && t < 9 ? 21 : 36);
      if (q.home) vmax = 20;
      else vmax = cap;
      for (auto &k : near)  // nobody drives into a car that stands
        if (k.dead && k.ds > -3 && k.ds < 50) {
          const float at = k.dl + q.left;
          const bool in = at - 3.4f < lo || (at + 3.4f < hi && k.dl < 0);  // by on the side he is on already, if there is one
          if (fabsf(at - q.want) < 3.4f) q.want = in ? at + 3.4f : at - 3.4f;
          vmax = std::min(vmax, 13 + k.ds * .2f);
        }
    } else {
      if ((q.think -= dt) <= 0) {  // where to go: the lane that costs least
        q.think = .16f + .14f * r.f();
        const float lanes[] = {q.want, 0, 3.1f, -2.9f, -5.8f};
        float bestC = 1e9f, pick = q.want;
        const float base = limit(p, q.s + v * .8f, 0);
        for (int n = 0; n < 5; n++) {
          const float l = clampf(lanes[n], lo, hi);
          float cost = std::max(0.f, base - limit(p, q.s + v * .8f, l)) * .55f + fabsf(l - q.lane) * .16f + (n ? .12f : 0) + fabsf(l) * .035f;
          for (auto &k : near) {
            const float at = q.left + k.dl, side = fabsf(at - l);
            if (side > 2.55f) {
              if (fabsf(k.ds) < 5.4f && (at - q.left) * (l - at) > 0) cost += 30;  // through somebody
              continue;
            }
            const float closing = v - k.v, need = 6.5f + std::max(0.f, closing) * (k.dead ? 2.6f : 1.1f);
            if (fabsf(k.ds) < 5.6f) cost += 40;
            else if (k.ds > 0 && k.ds < need + 9) cost += (k.dead ? 14 : 3.2f + .5f * std::max(0.f, closing)) * (1 - (k.ds - 5) / (need + 4.5f));
            else if (k.ds < 0 && k.ds > -8 && closing < 1) cost += 2.2f;
          }
          if (cost < bestC) bestC = cost, pick = l;
        }
        // From a standing start they come to the first turn all together: two by two through it, and only then every man for himself.
        q.want = among && q.laps <= 0 && (q.s < O.round * .30f || q.s > O.round * .8f) ? clampf(abreast(q.s + v * .5f, q.grid & 1), lo, hi) : pick;
      }
      for (auto &k : near) {
        const float side = fabsf(k.dl);
        if (k.ds > 0 && side < 2.05f) {  // on his bumper
          const float g = k.ds - 5.05f;
          vmax = std::min(vmax, std::max(k.dead ? 0.f : 6.f, k.v + (k.dead ? sqrtf(std::max(0.f, 14 * (g - 2))) : std::max(-2.5f, std::min(5.f, .95f * (g - 1.f))) - k.brakes)));
        }
      }
      // he is no machine: now and then a turn too fast, or the tail that will not wait
      if ((q.push -= dt) < 0) {
        q.push = r.r(3, 9);
        const float u = r.f();
        q.nerve = u < .035f * (1.35f - q.skill) ? r.r(1.09f, 1.17f) : r.r(.965f, .965f + .02f + .03f * q.skill);
        if (u > .9965f + .003f * q.skill) q.snap = r.r(.25f, .5f);
      }
    }
    bool close_ = false;
    for (auto &k : near) {  // whoever is beside him has a right to his own strip of track, if he is far enough beside him
      const float side = fabsf(k.dl);
      if (fabsf(k.ds) > 6.2f || side > 3.2f || side < .3f || k.dead) continue;
      close_ = true;
      const bool behind = k.ds > 2.2f;  // only his nose is there: he is the one to give up the corner
      if (k.dl > 0) {  // the other one is inside
        if (k.ds > -2.6f) q.want = std::min(q.want, q.left + k.dl - 2.6f);
        if (q.want < lo - .3f || (behind && lo > q.left - .8f)) vmax = std::min(vmax, std::max(8.f, k.v - 2.5f));  // and the wall comes nearer
      } else {
        if (k.ds > -2.6f) q.want = std::max(q.want, q.left + k.dl + 2.6f);
        if (behind && hi < q.left - .3f) vmax = std::min(vmax, std::max(8.f, k.v - 2.5f));  // and the turn has no more room on the inside
      }
    }
    q.want = clampf(q.want, lo, hi);
    const float curve = smooth(.006f, .016f, p_bend(q.s)), slew = lerp(2.9f, 1.7f, curve) * sat(v / 12) * dt;
    q.lane += clampf(q.want - q.lane, -slew, slew);
    // eyes ahead on the line
    const float La = clampf(5.5f + v * .42f, 7, 26);
    float bend;
    const vec2 to = O.place(q.s + La, q.lane), nowP = O.place(q.s, q.lane, nullptr, &bend);
    (void)nowP;
    const vec3 l = c->local({to.x, c->p.y, to.y});
    const float d2 = std::max(9.f, l.x * l.x + l.z * l.z), k = 2 * l.z / d2 + .012f * clampf(q.left - q.lane, -2, 2);  // to the right; the second half: or he cuts every turn, and there is a wall
    const VehSpec &sp = c->s();
    const float wb = sp.axF - sp.axR, lock = std::min(sp.steer, atanf(wb * 9.81f * sp.grip * sp.hold * c->slick * 1.12f / std::max(v * v, 1.f)) + .055f);
    const float slip = V2(*c) > 6 ? atan2f(dot(c->v, c->right()), std::max(3.f, v)) : 0;
    c->in.steer = clampf((atanf(wb * k) + .0006f * v * v * k * wb + slip * .25f) / lock, -1, 1);
    if (q.cap > 0) vmax = std::min(vmax, q.cap);
    const float vt = std::min(vmax, (stage == GREEN || stage == QUALI || q.cap > 0) && !q.home ? limit(p, q.s + v * .10f, q.lane) * (fabsf(q.left - q.lane) > 1.2f ? .95f : 1) * (close_ ? .98f : 1) * (t < 9 ? .97f : 1) : 99);
    const float dv = vt - v;
    q.thr = damp(q.thr, dv > 0 ? sat(.18f + dv * .55f) : 0, dv > 0 ? 7 : 14, dt);
    c->in.thr = q.thr;
    c->in.brk = dv < -.6f ? std::min(vmax < 15 ? 1 : 1 - .55f * curve, -dv * (stage == GREEN ? .32f : .12f)) : 0;
    if (fabsf(slip) > .22f) c->in.thr *= .35f;
    if ((q.snap -= dt) > 0 && bend > .012f) c->in.hand = true, c->in.thr = 1;
  }
  // Somebody who laps alone, not in e: his Entry needs car, gen, mu, skill and cap. Every tick before the cars move, while nobody races.
  void solo(Entry &q, float dt) {
    const Vehicle *c = car(q);
    if (!c || racing()) return;
    q.s = gTown.oval.along({c->p.x, c->p.z}, &q.left, &q.hint);
    drive(q, dt);
  }
  static float V2(const Vehicle &c) { return len(flat(c.v)); }
  void drivePace(float dt) {
    if (pace < 0 || !cars.v[pace].on || cars.v[pace].gen != paceGen) return void(pace = -1);
    Vehicle &c = cars.v[pace];
    if (hero.veh == pace) return void((c.mission = false, c.driver = DR_PLAYER, c.in = VehCtl(), pace = -1));  // he has taken it
    const Oval &O = gTown.oval;
    const float v = std::max(0.f, dot(c.v, c.fwd())), R = O.round;
    float left;
    static int hint_ = -1;
    paceS = O.along({c.p.x, c.p.z}, &left, &hint_), paceLeft = left;
    c.driver = DR_RACER, c.engine = true, c.in = VehCtl();
    c.lights |= VL_HEAD;
    const bool lit = stage == CAUTION || stage == PACE;
    if (lit && !paceIn && fmodf(gTime * 2.2f, 1.f) < .5f) c.lights |= VL_LEFT | VL_RIGHT;
    float want = 0, vt = stage == CAUTION && t < 25 ? 16 : PACE_V;  // slow at first: they catch up
    if (paceIn) {  // low out of turn four, behind the pit wall, and there it stays
      static const float at[][2] = {{0, 19}, {40, 19}, {R * .69f, 0}, {R * .74f, 5.4f}, {R * .79f, 7.5f}, {R * .85f, 10.5f}, {R * .89f, 14}, {R * .94f, 18}, {R, 19}};
      const float q = paceS < R * .3f ? std::min(paceS, 40.f) : paceS;
      for (int i = 0; i < 8; i++)
        if (q >= at[i][0] && q <= at[i + 1][0]) want = lerp(at[i][1], at[i + 1][1], (q - at[i][0]) / std::max(1.f, at[i + 1][0] - at[i][0]));
      if (paceS > 40 && paceS < R * .69f) want = left > 8 ? 19 : 0;
      vt = left > 6 ? 14 : paceS > R * .67f ? 19 : 28;
      if (left > 8 && paceS > 15 && paceS < R * .5f) vt = 0;
    }
    paceLane += clampf(want - paceLane, -5 * dt, 5 * dt);
    const vec2 to = O.place(paceS + 6 + v * .4f, paceLane);
    const vec3 l = c.local({to.x, c.p.y, to.y});
    c.in.steer = Pilot::wheel(c, 2 * l.z / std::max(9.f, l.x * l.x + l.z * l.z));
    c.in.thr = sat((vt - v) * .4f), c.in.brk = v > vt + 1 ? sat((v - vt) * .2f) : vt <= 0 ? 1.f : 0.f;
    paceV = v;
    if (paceIn && left < 8 && v < 2) {  // hit on its way in: it may not stay where they race
      if ((stuck += dt) > 2.5f) cars.remove(pace), pace = -1, stuck = 0;
    } else if (paceIn)
      stuck = 0;
  }

  // ---- race control ----
  void wave(Flag f, const char *what = nullptr, unsigned col = 0xffffff) {
    if (flag == f) return;
    flag = f, flagT = 0;
    if (what && (me() || nearby(260))) gDash.say(what, "", col, 1.6f);
    if (f == F_GREEN || f == F_CHECKER) cheer(f == F_CHECKER ? .8f : .5f);
  }
  static bool seated() {  // he has come to look on
    const Kit::OvalStand s = Kit::ovalSeats();
    const vec2 m = (s.a0 + s.a1 + s.b0 + s.b1) * .25f;
    return hero.mode == PM_FOOT && len(vec2{hero.p.x, hero.p.z} - m) < 32;
  }
  static bool nearby(float r) { return here() && len(vec2{hero.p.x, hero.p.z} - vec2{-13695, 5917}) < r; }
  void cheer(float g) {
    if (cheerT > 0) return;
    cheerT = 4;
    const vec2 s = Kit::ovalStand(330, 540);
    noiseAt(SX_CHEER, {s.x, gTown.land(s.x, s.y) + 1, s.y}, g * 1.6f);
  }
  void track(float dt) {  // where everybody is
    const Oval &O = gTown.oval;
    for (auto &q : e) {
      Vehicle *c = car(q);
      if (c && !q.you && hero.veh == c->id) c->mission = false, c->driver = DR_PLAYER, c->in = VehCtl(), q.car = -1, c = nullptr;  // he has taken it
      if (!c && !q.you) q.out = stage != WAIT && stage != QUALI;
      if (!c) continue;
      if (q.out && !q.you) {
        if (q.left < GONE) q.s = O.along({c->p.x, c->p.z}, &q.left, &q.hint), q.spun = false;
        continue;
      }
      const float was = q.s;
      q.s = O.along({c->p.x, c->p.z}, &q.left, &q.hint);
      q.lapT += dt;
      if (was > O.round * .8f && q.s < O.round * .2f) {
        if (q.laps >= 0 && stage != PACE) {
          q.last = q.lapT;
          if (stage == GREEN || stage == QUALI) {
            if (q.you && q.last > 12) stamps.earn(Stamps::LAP_TIME);
            if (q.best <= 0 || q.last < q.best) q.best = q.last;
            if (q.you && c->kind == VK_STOCK && q.last > 12 && (best <= 0 || q.last < best)) best = q.last;
          }
        }
        q.laps++;
        if (stage == CAUTION && &q == leader()) laps++;  // a lap behind the pace car is run once more
        q.lapT = 0;
      } else if (was < O.round * .2f && q.s > O.round * .8f)
        q.laps--;  // back over the line
      if (!q.you && racing() && q.left < -O.wide(q.s).x - 7) {  // over the wall
        tow(q);
        continue;
      }
      const float v = V2(*c);
      q.slow = stage == GREEN && !q.home && v < 15 ? q.slow + dt : std::max(0.f, q.slow - dt);
      if (q.slow > 7 && !q.you) q.out = true;  // something is broken, he limps along the wall
      q.stopT = v < 5 ? q.stopT + dt : std::max(0.f, q.stopT - dt * 2);
      vec2 way;
      O.place(q.s, q.left, &way);
      const bool on = q.left < O.wide(q.s).y + 1.5f && q.left > -O.wide(q.s).x - 2;
      const float face = dot(vec2{c->fwd().x, c->fwd().z}, way);
      q.spun = on && (q.stopT > .8f || (face < .3f && v < 14)) && stage != QUALI;
      c->lee = 1;
      for (auto &o : e)  // another one's wake: a little less air up to 25 m behind, a good deal at his bumper
        if (&o != &q)
          if (const float d = gapTo(q, o.s); d > 3 && d < 25 && fabsf(o.left - q.left) < 1.6f) c->lee = std::min(c->lee, lerp(.72f, 1.f, (d - 3) / 22));
      if (!q.you && (c->health < .12f || c->wrecked || c->broken >> VP_WHEEL_FL & 15 || c->up().y < .3f)) q.out = true;
      if (q.you && !q.out && racing() && (c->wrecked || c->health <= 0 || c->broken >> VP_WHEEL_FL & 15 || q.stopT > 25)) q.out = true, outT = 0, gDash.say("OUT OF THE RACE", "The crew will have it ready for the next one", 0xff8a5a, 4);
    }
    if (racing()) {
      const auto ahead = [&](int a, int b) {
        const Entry &x = e[a], &y = e[b];
        if (x.home != y.home) return x.home;
        if (x.home) return x.t < y.t;
        if (x.out != y.out) return !x.out;
        return x.prog() > y.prog();
      };
      if (stage == GREEN) std::stable_sort(order.begin(), order.end(), ahead);
      for (size_t i = 0; i < order.size(); i++) e[order[i]].place = (int)i + 1;
    }
  }
  void tow(Entry &q) {  // off the track, once nobody looks or it has lain there long enough
    if (Vehicle *c = car(q); c && !q.you) {
      const int i = (int)(&q - e.data());
      const vec2 p = {-13733.f + 5.2f * (i % 4), 5836.f + 9.f * (i / 4)};
      c->p = {p.x, gTown.lift(p.x, p.y) + .05f, p.y}, c->q = qaxis({0, 1, 0}, -1.2f), c->v = c->w = {0, 0, 0}, c->driver = DR_NONE, c->in = VehCtl(), c->mode = VM_SIM;
      q.out = true, q.spun = false, q.left = GONE;
    }
  }
  void caution() {
    if (stage != GREEN) return;
    stage = CAUTION, clean = t = led = inT = 0, paceIn = false;
    wave(F_YELLOW, "YELLOW FLAG", 0xffd23a);
    if (Entry *q = me(); q && !q->out) gDash.hint("Yellow: slow down, single file, no passing", 5);
    lead();
  }
  const Entry *leader() const {
    for (int i : order)
      if (!e[i].out) return &e[i];
    return nullptr;
  }
  void lead() {  // the pace car, out ahead of whoever leads
    const float R = gTown.oval.round;
    const Entry *lead = leader();
    float s = lead ? lead->s + 130 : 0;  // he comes at forty metres a second and has to see it first
    for (int n = 0; n < 12; n++)
      for (auto &q : e)
        if (car(q))
          if (const float d = fabsf(fmodf(q.s - s + 2.5f * R, R) - R * .5f); d < 11) s += 12 - d;
    if (pace >= 0 && cars.v[pace].on && cars.v[pace].gen == paceGen) Places::mend(cars.v[pace]), seat(cars.v[pace], s, 1.2f, PACE_V);
    else if ((pace = put(VK_SALOON, s, 1.2f, {.93f, .93f, .92f}, PACE_V)) >= 0) paceGen = cars.v[pace].gen;
    paceLane = 1.2f, paceS = fmodf(s, R);
  }
  void finish() {
    if (stage == OVER) return;
    stage = OVER, t = 0;
    for (auto &q : e) q.home = true;  // nobody races on
    std::stable_partition(order.begin(), order.end(), [&](int i) { return !e[i].out; });
    for (size_t i = 0; i < order.size(); i++) e[order[i]].place = (int)i + 1;
    Entry *q = me();
    if (!q) return;
    day = gEnv.day, ahead8 = 0;  // one evening a night, heat or not
    if (session == 2 && !q->out)
      for (auto &a : e)
        if (!a.you && a.paint == 1 && !a.out) ahead8 = q->place < a.place ? 1 : 2;
    static const long purse[] = {1500, 900, 700, 550, 450, 400, 350, 300, 260, 230, 200, 180, 160, 150, 150, 150}, heat[] = {200, 120, 80, 50, 0, 0, 0, 0};
    const long p = session == 2 ? purse[std::min(15, q->place - 1)] : heat[std::min(7, q->place - 1)];
    won += p, paid = 0;
    if (p) places.pay(p);
    const std::string nth = fmt("%d%s", q->place, q->place % 10 == 1 && q->place != 11 ? "ST" : q->place % 10 == 2 && q->place != 12 ? "ND" : q->place % 10 == 3 && q->place != 13 ? "RD" : "TH");
    gDash.say(q->place == 1 ? session == 2 ? "YOU WON THE FEATURE" : "YOU WON THE HEAT" : nth + (session == 2 ? " IN THE FEATURE" : " IN THE HEAT"), p ? "$" + commas(p) : q->best > 0 ? fmt("Best lap %.3f", q->best) : "", q->place == 1 ? 0xffd23a : 0xf2f0ea, 5);
    if (session == 2) {
      starts++;
      if (q->place == 1) wins++;
      if (!top || q->place < top) top = q->place;
    }
    if (q->place <= 3) karma.add(1, "On the podium");
  }
  void leave(bool said = true) {  // he is done here, whatever he was doing
    const bool near = nearby(560);
    for (auto &q : e)
      if (Vehicle *c = car(q)) c->lee = 1;
    if (signedIn && renting)
      if (Entry *q = me())
        if (Vehicle *c = car(*q)) {
          const long bill = std::min(BEND, (long)((1 - c->health) * 900 / 10) * 10);
          if (bill >= 50 && said && crew < 0) {
            const long pay = std::min(bill, hero.cash);
            hero.cash -= pay, places.spent += pay;
            gDash.say("BENT", fmt("$%s off your deposit for the house car", commas(pay).c_str()), 0xff8a5a, 4);
          }
          if (hero.veh == c->id && (hero.dead || hero.busted)) c->mission = false;  // it stays where it is, and he comes to where one comes then
          else if (hero.veh == c->id) player.toFoot(near ? vec3{SHED.x, gTown.lift(SHED.x, SHED.y) + CURB, SHED.y} : c->p + c->right() * -2, -PI / 2), player.board = true;
          if (hero.veh != c->id) cars.remove(c->id);
          if (Entry *me_ = me()) me_->car = -1;
        }
    signedIn = renting = false, paid = 0, crew = -1;
    clearField();
    stage = IDLE, flag = F_NONE, among = false;
    gDash.clearJob();
  }

  long owed() const { return signedIn && stage != OPEN ? paid : 0; }  // what a save of this moment gives back
  void quit() {  // he goes to play elsewhere
    if (!signedIn) return;
    hero.cash += owed();
    leave(false);
  }
  void clear() {  // another game is loaded
    if (hero.veh >= 0) cars.v[hero.veh].lee = 1;
    signedIn = renting = false, stage = IDLE, flag = F_NONE, among = false, paid = session = 0;
    gTown.oval.calm = false;
    clearField();
    rolling = false, lap = lapBest = lapT = 0, saidDay = showDay = -1;
  }

  // ---- signing in ----
  void desk() {
    const vec3 p{SHED.x, gTown.lift(SHED.x, SHED.y) + CURB, SHED.y};
    if (!desks || missions.cur >= 0 || hero.dead || hero.busted || places.dipT >= 0 || signedIn || !near2(p, hero.p, hero.veh >= 0 ? 9 : 5, 3)) return;
    if (hero.veh >= 0 && V2(cars.v[hero.veh]) > 2) return;
    const Vehicle *his = hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
    crew = crewPaint();
    const bool own = his && his->kind == VK_STOCK && std::find(ours.begin(), ours.end(), his->gen) == ours.end(), free_ = own || crew >= 0;
    if (gEnv.live && night()) return gDash.hint("Racing among others is not open yet. Come on another day for open laps.", .2f);
    if (night() && gEnv.hour < TILL) {
      if (day == gEnv.day) return gDash.hint("You have raced tonight. Come back next Friday.", .2f);
      if (hero.heat > 0) return gDash.hint("Lose the police first. They do not race here.", .2f);
      const long price = FEE + (free_ ? 0 : RENT);
      gDash.hint(free_ ? fmt("E: sign in for tonight, $%ld%s. Two laps for time, a heat and the feature", FEE, own ? "" : ". Earl has your car ready") : fmt("E: sign in, $%ld, and $%ld for the house car. What you bend is yours to pay, up to $%ld", FEE, RENT, BEND), .2f);
      if (!gKeys.act) return;
      gKeys.act = false;
      if (!places.spend(price)) return;
      renting = !own, paid = price;
      places.dip([this, own] {
        if (!begin(own)) back();
      });
      return;
    }
    if (openHours()) {
      if (own) return;
      gDash.hint(crew >= 0 ? std::string("E: open laps in your car, number 1. Earl keeps the clock") : fmt("E: open laps in the house car, $%ld. What you bend is yours to pay, up to $%ld. Your own car goes for free", PRACTICE, BEND), .2f);
      if (!gKeys.act) return;
      gKeys.act = false;
      if (crew < 0 && !places.spend(PRACTICE)) return;
      renting = true, paid = crew < 0 ? PRACTICE : 0;
      places.dip([this] {
        clearField(), stage = IDLE;
        Entry a;
        a.you = true, a.paint = crew >= 0 ? crew : STOCK_RENT;
        a.car = put(VK_STOCK, OUT_S, OUT_LEFT, stockPaint(a.paint), 0);
        if (a.car < 0) return back();
        a.gen = cars.v[a.car].gen;
        e.push_back(a);
        enter(a.car);
        signedIn = true, stage = OPEN;
        gDash.say("OPEN TRACK", "Lefts only. Get out of the car when you are done", 0x7af08a, 4);
      });
      return;
    }
    gDash.hint(raceDay(gEnv.day) ? !dry() ? "Rained out today. Racing on the next dry Friday" : gEnv.hour < FROM ? "Racing tonight. Sign in from 5 to 9:30 PM" : "Sign in closed at 9:30 PM. The next races are on Friday"
               : gEnv.snow >= .1f ? "Closed until the snow is gone" : "Open laps from 10 AM to 8 PM. Racing on Fridays, May to September", .2f);
  }
  void back() {  // nothing came of it
    hero.cash += paid, places.spent -= paid, paid = 0, renting = false;
    gDash.hint("No car to be had just now. Your money is back", 4);
  }
  bool begin(bool own) {  // in the dark
    if (own && hero.veh < 0) return false;
    clearField(), stage = IDLE;
    int id = own ? hero.veh : -1;
    field(true);
    Entry *q = me();
    if (!own) {
      id = put(VK_STOCK, OUT_S, OUT_LEFT, stockPaint(crew >= 0 ? crew : STOCK_RENT), 0);
      if (id < 0) return clearField(), false;
    } else
      seat(cars.v[id], OUT_S, OUT_LEFT, 0);
    q->car = id, q->gen = cars.v[id].gen, q->paint = stockOf(cars.v[id].col), q->quali = 0;
    Places::mend(cars.v[id]);
    enter(id);
    signedIn = true, won = session = 0;
    stage = QUALI, t = 0, flag = F_NONE, q->laps = -1, q->hint = -1, q->best = 0, q->s = OUT_S;
    gDash.say("TIME TRIALS", "One lap to warm up, then two that count", 0xffd23a, 4);
    wave(F_GREEN);
    return true;
  }

  // ---- every tick ----
  bool among = false, desks = true;  // among: rivals.h has the track; desks: nobody else asks at the shed
  bool ghostOn = false;
  float ghostGap = 0;  // seconds behind the lap he races
  bool robot = false;  // a test drives his car as well
  bool guest = false, booked = false;  // booked: a story has the track, said anew every tick
  float guestS = 0, guestLeft = 0, guestV = 0;
  void steer(float dt) {  // before the cars move
    if (among || (e.empty() && pace < 0)) return;
    guest = false;  // he drives about among them without having signed in: the gate is open during the show
    if (hero.veh >= 0 && hero.veh != pace && std::none_of(e.begin(), e.end(), [](const Entry &a) { return a.car == hero.veh; })) {
      const Vehicle &c = cars.v[hero.veh];
      const Oval &O = gTown.oval;
      if (O.in(c.p.x, c.p.z) && Oval::inside(O.wall, c.p.x, c.p.z)) {
        static int hint_ = -1;
        vec2 way;
        guest = true, guestS = O.along({c.p.x, c.p.z}, &guestLeft, &hint_);
        O.place(guestS, 0, &way), guestV = dot(c.v, vec3{way.x, 0, way.y});
      }
    }
    drivePace(dt);
    for (auto &a : e)
      if (!a.you || robot) drive(a, dt);
  }
  void step(float dt) {
    if (!here()) return;
    if (among) {
      gTown.oval.shut = racing() || stage == OVER, gTown.oval.calm = false, gTown.oval.crowd = 0;
      cheerT = std::max(0.f, cheerT - dt), flagT += dt, t += dt;
      light = damp(light, gEnv.night() > .15f ? 1.f : 0.f, 1.2f, dt);
      return clock(dt);
    }
    gTown.oval.shut = racing() && signedIn, gTown.oval.calm = false;
    gTown.oval.crowd = full();
    cheerT = std::max(0.f, cheerT - dt);
    flagT += dt;
    const bool near = nearby(560);
    light = damp(light, (night() || (racing() && gEnv.dim())) && gEnv.night() > .15f ? 1.f : 0.f, 1.2f, dt);
    if (!near) {
      if (signedIn && !nearby(900)) leave(false);
      else if (!signedIn && !e.empty()) clearField(), stage = IDLE, flag = F_NONE;
      return tell();
    }
    Entry *q = me();
    if (signedIn) {
      Vehicle *c = q ? car(*q) : nullptr;
      if (!c || hero.dead || hero.busted) return leave(false);
      if (hero.veh != c->id && hero.mode != PM_ENTER) {
        pitT += dt;
        if (racing() || stage == QUALI || stage == WAIT || stage == OPEN) gDash.hint(stage == OPEN ? "Done for the day? The house car stays here" : "Back in the car, or you are out", .3f);
        if (pitT > (stage == OPEN ? 4 : 12)) return leave();
      } else
        pitT = 0;
    } else if (stage == IDLE) {  // the show, once a night, for whoever goes to look on and has not raced himself
      if (!gEnv.live && night() && gEnv.hour > 18.5f && showDay != gEnv.day && day != gEnv.day && places.dipT < 0 && seated()) showDay = gEnv.day, field(false), line(2);
    } else if (gEnv.live)
      clearField(), stage = IDLE, flag = F_NONE;
    gTown.oval.calm = signedIn ? stage != OPEN : booked || (racing() && nearby(260));
    if (stage == IDLE && !booked) flag = F_NONE;
    booked = false;
    desk();
    t += dt;
    track(dt);
    clock(dt);
    q = me();
    if (q && q->out && racing() && (outT += dt) > 6) finish();
    const float R = gTown.oval.round;
    switch (stage) {
      case QUALI: {
        if (!q) break;
        gDash.task = q->laps < 0 ? "Warm up: once round to the line" : fmt("Time trial, lap %d of 2", q->laps + 1);
        if (q->laps == 1 && flag != F_WHITE) wave(F_WHITE, "ONE TO GO", 0xffffff);
        if (q->laps >= 2) {
          q->quali = q->best;
          int ahead = 1;
          for (auto &a : e) ahead += !a.you && a.quali < q->quali;
          wave(F_CHECKER);
          gDash.say(fmt("%.3f SECONDS", q->quali), fmt("%d of %d on the time sheet", ahead, (int)e.size()), 0xffd23a, 4);
          stage = WAIT, t = 0;
        } else if (const Vehicle *c = car(*q); c && (c->health <= 0 || c->broken >> VP_WHEEL_FL & 15 || q->stopT > 40)) {
          q->quali = q->best > 0 ? q->best : 99, stage = WAIT, t = 0;  // broken or parked: they race all the same, he from the back
          gDash.say("NO TIME", "The crew will have it ready for the heat", 0xff8a5a, 4);
        }
        break;
      }
      case WAIT:
        gDash.task = "Heat race next: 8 cars, 8 laps";
        if (session == 1) gDash.task = "Feature next: 16 cars, 20 laps";
        if (t > 5) gDash.hint(session == 1 ? "E: to the grid for the feature" : "E: to the grid for your heat", .2f);
        if (t > 5 && gKeys.act) {
          gKeys.act = false;
          const int n = session == 1 ? 2 : 1;
          places.dip([this, n] { line(n); });
        }
        break;
      case PACE:
      case CAUTION: {
        const Entry *lead = leader();
        if (!lead) {
          finish();
          break;
        }
        lost = false;  // he trails so far that the line goes by him
        if (q && !q->out) {
          float room_;
          lost = fmodf(nextTo(*q, room_) - q->s + 2 * R, R) > 45;
          if (lost && told <= 0) told = 15, gDash.hint(fmt("Back in line, number %d. They will not wait", RACER[q->paint].no), 4);
        }
        // The pace car comes in after a set way and the green after a set time at the most, whatever anybody does.
        if (!paceIn && (pace < 0 || (paceV < 3 && t > 3 && (stuck += dt) > 4))) stuck = 0, this->lead();  // somebody ran into it
        led += paceV * dt;
        const float at_ = paceS / R;
        if (!paceIn && ((led > (stage == PACE ? 40 : R) && at_ > .55f && at_ < .70f) || t > (stage == PACE ? 45 : 100))) paceIn = true;
        for (auto &a : e) {
          if (!a.you && a.stopT > 6) a.wrong += dt;
          if (((a.out && onTrack(a)) || (a.wrong > 5 && !a.out)) && !a.you && car(a) && t > 4 && (paceIn || t > 12 || len(car(a)->p - hero.p) > 70)) tow(a);
        }
        bool line_ = false, others = false;
        for (auto &a : e) others |= !a.out && !a.you;
        for (auto &a : e) line_ |= !a.out && !(a.you && others) && R - a.s < 28;
        inT = paceIn ? inT + dt : 0;
        if (paceIn && (line_ || inT > 20)) {
          const bool first = stage == PACE;
          stage = GREEN, t = 0, lost = false;
          if (first)
            for (auto &a : e) a.laps = -1;
          else
            laps = std::max(laps, lead->laps + 3);  // over the line now, then two laps of racing at least: nobody wins behind the pace car
          wave(F_GREEN, "GREEN FLAG", 0x5fe07a);
        }
        break;
      }
      case GREEN: {
        int most = -1, running = 0;
        for (int i : order) {
          Entry &a = e[i];
          if (a.out) continue;
          running++;
          if (a.laps >= laps && !a.home && (last_ || a.laps >= laps)) a.home = true, a.t = t, last_ = true;
          else if (last_ && !a.home && a.s < 30 && a.lapT < 1) a.home = true, a.t = t + 1000 * (laps - a.laps);  // laps down, but at the flag
          most = std::max(most, a.laps);
        }
        if (last_ && flag != F_CHECKER) wave(F_CHECKER, "CHEQUERED FLAG", 0xffffff), t = std::max(t, 0.f), clean = 0;
        else if (!last_ && most == laps - 1 && flag != F_WHITE) wave(F_WHITE, "WHITE FLAG", 0xffffff);
        else if (!last_ && flag == F_WHITE && most < laps - 1) flag = F_GREEN;
        if (!last_) {
          for (auto &a : e)
            if ((a.spun && a.stopT > (a.you ? 2.2f : 1.4f) && onTrack(a)) || (a.out && car(a) && onTrack(a) && !a.you)) {
              caution();
              break;
            }
        } else {
          clean += dt;
          bool all = true;
          for (int i : order) all &= e[i].home || e[i].out;
          if ((q && !q->out ? q->home && clean > 6 : all || clean > 30) || clean > 60) finish();
        }
        if (!running) finish();
        break;
      }
      case OVER:
        if (t > 7) {
          if (!signedIn) {
            if (t > 14) clearField(), stage = IDLE, flag = F_NONE;
          } else if (session == 2)
            leave();
          else {
            for (auto &a : e)
              if (!a.you)
                if (Vehicle *c = car(a)) cars.remove(c->id), a.car = -1;
            if (pace >= 0 && cars.v[pace].on && cars.v[pace].gen == paceGen) cars.remove(pace), pace = -1;
            for (auto &a : e)
              if (!a.place) a.place = 1 + r.i(8);  // the other heat
            stage = WAIT, t = 0, flag = F_NONE;
          }
        }
        break;
      default:
        break;
    }
    told = std::max(0.f, told - dt);
    if (q && racing() && !q->out) {
      gDash.task = stage == GREEN ? "" : stage == PACE ? "Hold your place behind the pace car" : "Caution: hold your place";
      gDash.goalOn = false;
    }
    tell();
  }
  bool onTrack(const Entry &a) const { return a.left < gTown.oval.wide(a.s).y + 1.5f && a.left > -gTown.oval.wide(a.s).x - 2; }
  // His clock whenever the track is open, in whatever he drives.
  void clock(float dt) {
    if (stage == QUALI || racing() || !(among ? stage == OPEN : openHours()) || hero.veh < 0) return void(rolling = false);
    const Vehicle &c = cars.v[hero.veh];
    const Oval &O = gTown.oval;
    const vec2 p{c.p.x, c.p.z};
    if (!O.in(p.x, p.y) || !Oval::inside(O.wall, p.x, p.y)) return void(rolling = false);
    float left;
    const float s = O.along(p, &left, &hint);
    const bool on = left < O.wide(s).y + 2;
    lapT += dt;
    if (!on) off += dt;
    if (rolling && off > 1.5f) rolling = false;  // no short cut through the infield
    if (sector < 0 || (int)(s / O.round * 4) == (sector + 1) % 4) {
      sector = (int)(s / O.round * 4);
      if (sector == 0 && prevS > O.round * .7f) {
        if (rolling && c.p.y > -99) {
          lap = lapT;
          if (lap > 12) stamps.earn(Stamps::LAP_TIME);
          const bool stock = c.kind == VK_STOCK;
          if (lapBest <= 0 || lap < lapBest) lapBest = lap;
          if (stock && lap > 12 && (best <= 0 || lap < best)) {
            best = lap;
            if (missions.cur < 0) gDash.say(fmt("%.3f", lap), "Your best lap here", 0x7af08a, 3);
          }
        }
        rolling = true, lapT = 0, off = 0;
      }
    } else if ((int)(s / O.round * 4) != sector)
      sector = -1, rolling = false;
    prevS = s;
  }
  // One line in the evening of a race, wherever he is: the radio of a car, or the phone.
  int saidDay = -1;
  void tell() {
    if (gEnv.live || !raceDay(gEnv.day) || saidDay == gEnv.day || gEnv.hour < 15.5f || gEnv.hour > 20.5f || !dry() || missions.talking() || !gDash.line.empty() || !gDash.big.empty()) return;
    const bool drives = hero.veh >= 0 && hero.mode == PM_CAR;
    if (!drives && gEnv.hour < 16.5f) return;
    saidDay = gEnv.day;
    gDash.talk(drives ? "RADIO" : "PHONE", drives ? "Friday night, folks. Late models under the lights at Delaware Speedway tonight, out Gideon Drive. Sign in from five to half past nine." : "Delaware Speedway: racing tonight, 1640 Gideon Drive. Sign in from 5 to 9:30 PM, house car for rent.");
  }

  // ---- what is to be seen beside the cars ----
  void draw(MB &b, const View &v) {
    if (!here() || !nearby(900)) return;
    const Oval &O = gTown.oval;
    const float n = light * gEnv.night();
    static GpuMesh lens;
    if (!lens.n) {
      Mesh m;
      MB k(&m);
      k.st = S(0xfff4dc, M_GLOW, .5f, 1);
      k.ball({0, 0, 0}, {.20f, .20f, .20f}, 8, 5);
      lens.upload(m);
    }
    const auto lamp = [&](vec2 p, float h, vec2 to, int k, float power) {
      const float y = gTown.lift(p.x, p.y) + h - .55f;
      const vec2 d = norm(to - p), sd{-d.y, d.x};
      const vec3 at{p.x + d.x * .5f, y, p.y + d.y * .5f};
      for (int i = 0; i < k * 2; i++) {
        const float z = (i % k - (k - 1) * .5f) * .72f;
        R.inst(&lens, mTrans(at + vec3{sd.x * z, (i / k ? -.45f : .45f) - .12f, sd.y * z}), {1, 1, 1, 0});
      }
      const vec3 g{to.x, gTown.lift(to.x, to.y), to.y};
      if (len(at - v.eye) < 420) R.light(at, vec3{1.f, .95f, .84f} * (power * n), 58, norm(g - at), .30f);
    };
    if (n > .02f) {
      for (auto &p : O.poleIn) lamp(p, 17, O.place(O.along(p), -4), 3, 15);
      for (auto &p : O.poleOut) lamp(p, 13.5f, O.place(O.along(p), 0), 2, 12);
      for (float z : {5862.f, 5985.f})  // what spills into the infield
        if (len(vec3{-13705, 0, z} - v.eye) < 420) R.light({-13705, gTown.land(-13705, z) + 24, z}, vec3{1.f, .95f, .84f} * (7 * n), 100);
    }
    if (len(vec2{v.eye.x, v.eye.z} - vec2{O.line[0].x, O.line[0].y}) > 400) return;
    if (O.shut) {  // the gate every car came in by
      std::vector<vec2> g;
      for (auto &p : O.wall)
        if (Kit::ovalGate(p)) g.push_back(p);
      if (g.size() > 1) {
        std::sort(g.begin(), g.end(), [](vec2 p, vec2 q) { return p.x < q.x; });
        const vec2 out = norm(g.back() - g.front()) * 1.6f, a = g.front() - out, c = g.back() + out;
        const float y0 = gTown.land(a.x, a.y), y1 = gTown.land(c.x, c.y);
        b.st = S(0x9aa2a4, M_METAL, .5f, 0, .3f);
        for (float h : {.45f, 1.f, 1.55f, 2.1f}) b.cyl({a.x, y0 + h, a.y}, {c.x, y1 + h, c.y}, .035f, .035f, 6, false);
        for (int i = 0; i <= 6; i++) {
          const vec2 p = lerp(a, c, i / 6.f);
          const float y = lerp(y0, y1, i / 6.f);
          b.cyl({p.x, y + .1f, p.y}, {p.x, y + 2.1f, p.y}, .03f, .03f, 6, false);
        }
      }
    }
    // the man with the flags
    if (flag != F_NONE || night()) {
      const vec2 l = O.place(0, 0), w = O.place(0, -O.wide(0).x - 1.4f), d = norm(w - l), c = w + d * (Kit::OVAL_THICK + .55f);
      const float y = gTown.land(w.x, w.y) + 2.5f;
      const vec3 o{c.x, y, c.y}, out{-d.x, 0, -d.y}, side{-d.y, 0, d.x};
      const bool waving = flagT < 7 || flag == F_CHECKER;
      const float a = waving ? 1.15f + .75f * sinf(gTime * 7) : -.5f;
      const vec3 sh = o + vec3{0, 1.42f, 0} + side * .22f, hand = sh + side * (.55f * cosf(a) * .8f) + vec3{0, .55f * sinf(a), 0} + out * .25f, tip = hand + norm(hand - sh) * .8f;
      b.st = S(0x23262b, M_CLOTH, .85f);
      for (float q : {-.1f, .1f}) b.cyl(o + side * q, o + side * q + vec3{0, .86f, 0}, .075f, .095f, 7, false);
      b.st = S(0xe8e6de, M_CLOTH, .85f);
      b.cyl(o + vec3{0, .84f, 0}, o + vec3{0, 1.46f, 0}, .16f, .19f, 9);
      b.cyl(sh, hand, .05f, .04f, 6), b.cyl(o + vec3{0, 1.42f, 0} - side * .22f, o + vec3{0, .95f, 0} - side * .30f + out * .2f, .05f, .04f, 6);
      b.st = S(0xc08a6c, M_PLAIN, .7f);
      b.ball(o + vec3{0, 1.66f, 0}, {.095f, .12f, .1f}, 9, 6), b.ball(hand, {.045f, .045f, .045f}, 6, 4);
      b.st = S(0x1a1b1e, M_CLOTH, .8f);
      b.ball(o + vec3{0, 1.73f, 0}, {.105f, .07f, .11f}, 8, 4);
      if (flag != F_NONE) {
        b.st = S(0xb09060, M_WOOD, .8f);
        b.cyl(hand, tip, .012f, .012f, 5);
        const unsigned col = flag == F_GREEN ? 0x1f9a44 : flag == F_YELLOW ? 0xf2c81e : 0xf4f3ee;
        const vec3 along = norm(tip - hand), fly = norm(waving ? cross(along, out) * (cosf(gTime * 7) > 0 ? -1.f : 1.f) : vec3{0, -1, 0});
        const vec4 uv = Kit::tOval[10];
        vec3 pa = hand + along * .15f, pb = tip;
        for (int i = 0; i < 6; i++) {
          const float w0 = .06f * sinf(gTime * 13 - i * 1.1f) * i / 3;
          const vec3 qa = pa + fly * .13f + out * w0, qb = pb + fly * .13f + out * w0;
          for (int s = 0; s < 2; s++) {
            const vec4 u{lerp(uv.x, uv.z, i / 6.f), uv.y, lerp(uv.x, uv.z, (i + 1) / 6.f), uv.w};
            if (flag == F_CHECKER) b.st = S(0xffffff, M_SIGN, .8f), s ? b.quadUV(qa, pa, pb, qb, u) : b.quadUV(pa, qa, qb, pb, u);
            else b.st = S(col, M_CLOTH, .8f), s ? b.quad(qa, pa, pb, qb) : b.quad(pa, qa, qb, pb);
          }
          pa = qa, pb = qb;
        }
      }
    }
    // caution lamps round the wall
    if (flag == F_YELLOW && fmodf(gTime * 1.6f, 1.f) < .55f)
      for (float s : {.09f, .28f, .47f, .62f, .80f}) {
        const vec2 p = O.place(O.round * s, -O.wide(O.round * s).x - 1.7f);
        const vec3 q{p.x, gTown.land(p.x, p.y) + 1.45f, p.y};
        b.st = S(0xffb21e, M_GLOW, .5f, 1);
        b.ball(q, {.11f, .11f, .11f}, 8, 5);
        R.light(q, vec3{1.f, .62f, .1f} * (1.2f + 2 * gEnv.night()), 9);
      }
    crowd(v);
  }
  // People on the benches: seated stand-ins, most of them on race nights, a handful of friends and crew on open days.
  static float full() { return night() ? smooth(17, 19, gEnv.hour) * .62f : openHours() ? .012f : 0; }
  void crowd(const View &v) {
    const float full = this->full();
    if (full <= 0) return;
    const Kit::OvalStand s = Kit::ovalSeats();
    const vec2 m = (s.a0 + s.b1) * .5f;
    const float D = len(v.eye - vec3{m.x, s.y1, m.y});
    if (D > 380) return;
    static std::vector<mat4> at[2 * SITTERS + 2 * FANS];
    static std::vector<float> tone[2 * SITTERS + 2 * FANS];
    for (auto &q : at) q.clear();
    for (auto &q : tone) q.clear();
    struct One { float d, tone; int m; mat4 at; };
    static std::vector<One> all;
    all.clear();
    for (int r_ = 0; r_ < s.rows; r_++)
      for (int k = 0; k < 74; k++) {
        const uint32_t h = (uint32_t)(r_ * 131 + k * 7 + gEnv.day * 977) * 2654435761u;
        const float u = (k + .5f + .25f * ((h >> 5 & 7) / 7.f - .5f)) / 74;
        // They come with their families and friends: threes and fours side by side and a gap, not one here and one there. Full in the middle, thinner at the ends and at the top
        const uint32_t party = (uint32_t)(r_ * 61 + (k + r_ * 2) / 4 * 13 + gEnv.day * 991) * 2246822519u;
        const float empty = .05f + .30f * (2 * u - 1) * (2 * u - 1) + .16f * r_ / s.rows;
        if (full < .1f ? (h >> 12 & 1023) / 1023.f > full : (party >> 12 & 1023) / 1023.f < empty || (h >> 12 & 1023) / 1023.f > full * 1.5f) continue;
        if (Kit::ovalAisle(u)) continue;
        vec3 look, p = s.seat(r_, u, &look);
        const bool up = cheerT > .3f + (h >> 22 & 7) * .12f && (h >> 20 & 3);  // on their feet when there is something to see
        p.y += .14f + (up ? .06f * fabsf(sinf(gTime * 6 + (h & 63))) : 0);
        const float d = len(p + vec3{0, .4f, 0} - v.eye);
        const vec3 to = hero.p - v.eye, off = p - v.eye;
        if (d < 1.6f || (hero.veh < 0 && len(to) < 9 && (len(p - hero.p) < 1.5f || len(flat(off - to * clampf(dot(off, to) / std::max(.01f, dot(to, to)), 0, 1))) < .95f))) continue;  // nobody in his lap or between him and the camera
        const int who = (h >> 8) & 0xffff, m_ = d < 14 ? (d < 5 ? 0 : SITTERS) + (up ? SEATED + who % (SITTERS - SEATED) : who % SEATED) : 2 * SITTERS + (up ? FANS : 0) + who % FANS;
        all.push_back({d, .7f + .3f * ((h >> 16 & 31) / 31.f), m_, mAt(p, atan2f(look.z, look.x) + ((h >> 26 & 15) / 15.f - .5f) * .5f)});  // tone: or the same few people read as noise
      }
    std::sort(all.begin(), all.end(), [](const One &a, const One &b) { return a.d < b.d; });  // nearest first: whoever is hidden is not lit
    for (const One &o : all) at[o.m].push_back(o.at), tone[o.m].push_back(o.tone);
    bool made = D > 60;  // one of the near ones is built a picture, once he comes close
    for (int m_ = 0; m_ < 2 * SITTERS + 2 * FANS; m_++) {  // one shape after the other: each is one draw
      const GpuMesh *g = m_ < 2 * SITTERS ? sitter(m_, made) : fan(m_ - 2 * SITTERS);
      for (size_t i = 0; i < at[m_].size(); i++) R.inst(g, at[m_][i], {tone[m_][i], tone[m_][i], tone[m_][i], 0});
    }
  }
  // People on the benches close by, near and middle detail: hands on their knees, arms folded, a cup in the hand, elbows on their knees, or up and shouting.
  static constexpr int SEATED = 16, SITTERS = 20;
  static const GpuMesh *sitter(int m_, bool &made) {
    static GpuMesh g[2 * SITTERS];
    if (g[m_].n) return &g[m_];
    if (made) return &carArt.rider[m_ / SITTERS][m_ % CarArt::RIDERS];
    made = true;
    const int n = m_ % SITTERS, pose = n < SEATED ? n % 4 : 4;
    BodyIn b;
    b.pelvis = {-.05f, pose == 4 ? .34f : 0, 0}, b.up = {0, 1, 0}, b.hipR = b.shR = {0, 0, 1};
    const float lean = pose == 3 ? .42f : pose == 4 ? .03f : -.12f;
    b.spine = {sinf(lean), cosf(lean), 0};
    b.look = norm(vec3{1, pose == 3 ? .02f : -.08f, .35f * sinf(n * 2.4f)});
    for (int q = 0; q < 2; q++) {
      const float o = q ? 1.f : -1.f;
      const vec3 an{pose == 4 ? .02f : (q ? .36f : .31f) + .03f * sinf(n * 1.7f), -.56f + ANKLE, o * (.11f + .02f * (n % 3))};
      vec3 ha{.20f, .095f, o * .10f}, el{-.4f, -1, o * .6f};
      if (pose == 1) ha = {q ? .20f : .23f, q ? .27f : .23f, o * -.09f}, el = {.1f, -1, o * .9f};
      if (pose == 2 && q) ha = {.30f, .30f, .12f}, el = {-.1f, -1, .5f};
      if (pose == 3) ha = {.44f, .16f, o * .035f}, el = {.2f, -1, o * .5f};
      if (pose == 4) ha = {.14f + .1f * q, (n & 1) == q ? 1.22f : 1.05f, o * .30f}, el = {.2f, -.2f, o * 1.f};
      (q ? b.anR : b.anL) = an, (q ? b.toeR : b.toeL) = an + norm(vec3{1, 0, o * .18f}) * .15f;
      (q ? b.kneeR : b.kneeL) = {1, .6f, o * .12f}, (q ? b.haR : b.haL) = ha, (q ? b.elbR : b.elbL) = el;
      (q ? b.pmR : b.pmL) = pose == 0 ? vec3{0, -.07f, 0} : vec3{0, 0, 0};
    }
    Mesh m;
    MB k(&m);
    drawPerson(k, solveBody(b), CarArt::crewLook(n * 53 + 29, DR_CIVIL), m_ / SITTERS);
    if (pose == 2) {
      k.st = S(n & 4 ? 0xc22a22 : 0xeeeae0, M_PLAIN, .6f);
      k.cyl({.345f, .27f, .11f}, {.345f, .39f, .11f}, .031f, .040f, 10);
    }
    g[m_].upload(m);
    return &g[m_];
  }
  // Somebody on a bench as one sees him from across the track: about 150 triangles, hips at the origin. The second half of them stand.
  static constexpr int FANS = 16;
  static const GpuMesh *fan(int n) {
    static GpuMesh g[2 * FANS];
    if (g[0].n) return &g[n];
    static const unsigned top[] = {0x8a2f2a, 0x2c4a78, 0xd8d4c8, 0x23262b, 0x3f6a4a, 0xc8702a, 0x7a7f86, 0x5a3a6a, 0xb8a270, 0x1f5f6a, 0xe2e0da, 0x6a2430, 0x34383e, 0x4a6fa0, 0x9a9890, 0xd0b030},
                          leg[] = {0x2a3550, 0x23262b, 0x3a4a68, 0x6a5a44, 0x44484e}, skin[] = {0xd8a88a, 0xc89070, 0x8a5a40, 0xe0b898, 0x5a3a2a}, hair[] = {0x2a1e16, 0x5a3c22, 0xa88a50, 0x8a8a88, 0x1a1512};
    for (int j = 0; j < 2 * FANS; j++) {
      const int i = j % FANS, pose = i * 7 % 4;
      const bool up = j >= FANS;
      Mesh m;
      MB b(&m);
      const float lean = .06f * sinf(i * 2.1f), wide = .19f + .03f * (i % 3);
      const vec3 hip{0, up ? .34f : 0, 0}, neck{(up ? 0 : pose == 3 ? .20f : -.10f) + lean * 2, hip.y + (pose == 3 && !up ? .45f : .50f), 0}, head{neck.x + .03f, neck.y + .18f, 0};
      b.st = S(top[i], M_CLOTH, .85f);
      b.cyl(hip + vec3{-.02f, -.06f, 0}, neck, wide * .92f, wide * .75f, 7);
      for (float z : {-1.f, 1.f}) {
        const vec3 sh = neck + vec3{0, -.05f, z * wide}, el = up ? sh + vec3{.08f, .18f, z * .14f} : pose == 3 ? vec3{.30f, .12f, z * .16f} : vec3{.06f, .20f, z * (wide + .06f)},
                   ha = up ? sh + vec3{.12f, .45f, z * .12f} : pose == 0 ? vec3{.30f, .08f, z * .10f} : pose == 1 ? vec3{.20f, .24f, z * -.08f} : pose == 2 && z > 0 ? vec3{.30f, .30f, .12f} : vec3{.38f, .14f, z * .04f};
        b.cyl(sh, el, .055f, .05f, 5, false), b.cyl(el, ha, .048f, .04f, 5);
      }
      b.st = S(leg[i % 5], M_CLOTH, .9f);
      for (float z : {-.10f, .10f}) {
        if (up) b.cyl(hip + vec3{0, -.04f, z}, {.02f, -.54f, z * 1.2f}, .085f, .055f, 5);
        else b.cyl(hip + vec3{0, -.04f, z}, {.42f, -.04f, z * 1.4f}, .085f, .07f, 5), b.cyl({.42f, -.04f, z * 1.4f}, {.40f, -.54f, z * 1.4f}, .065f, .05f, 5);
      }
      b.st = S(skin[i * 3 % 5], M_PLAIN, .7f);
      b.ball(head, {.095f, .12f, .08f}, 7, 5);
      b.st = i % 4 == 1 ? S(top[(i + 5) % FANS], M_CLOTH, .8f) : S(hair[i * 2 % 5], M_CLOTH, .9f);
      b.ball(head + vec3{-.025f, .035f, 0}, {.10f, .105f, .09f}, 7, 4);
      if (i % 4 == 1) b.bbox(head + vec3{.05f, .055f, -.06f}, head + vec3{.17f, .07f, .06f});
      g[j].upload(m);
    }
    return &g[n];
  }
  // Position, laps and times at the edge of the picture; the order of the first ten when he races.
  void show(bool help) {
    hud.aside = 0;
    if (!here() || help) return;
    Entry *q = me();
    const bool lapping = rolling && hero.veh >= 0;
    if (!racing() && stage != QUALI && !lapping) return;
    if (racing() && !q && !nearby(300)) return;
    if (missions.cur < 0) hud.aside = 198;
    const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    float x = 26, y = missions.cur >= 0 ? 108 : 28;  // below what the job wants
    const auto row = [&](const char *a, const std::string &b, unsigned c) {
      ink.text(FN_CAPS, 13, x + 12, y + 17, C(0xb8bcc0), a);
      ink.text(FN_STEN, 21, x + 176, y + 19, C(c), b, 1);
      y += 24;
    };
    const auto secs = [](float t) { return t > 0 ? fmt("%.3f", t) : std::string("--.---"); };
    if (racing() || stage == QUALI) {
      const int lead = order.empty() ? 0 : std::max(0, e[order[0]].laps);
      const unsigned f = flag == F_GREEN ? 0x2fbf5a : flag == F_YELLOW ? 0xf2c81e : 0xf4f3ee;
      const int rows = racing() ? std::min(16, (int)order.size()) : 0;
      ink.box(x, y, 190, 34 + (q ? 74 : 0) + rows * 17 + 8, 8, C(0x101418, .72f));
      ink.box(x, y, 190, 6, 3, C(f));
      y += 8;
      ink.text(FN_CAPS, 16, x + 12, y + 17, C(0xf4f3ee), stage == QUALI ? std::string("TIME TRIAL") : fmt("LAP %d OF %d", std::min(laps, lead + (stage == GREEN)), laps));
      y += 26;
      if (q) row("LAP", secs(q->lapT), 0xf4f3ee), row("LAST", secs(q->last), 0xd8dcde), row("BEST", secs(q->best), 0x7af08a);
      y += 4;
      for (int i = 0; i < rows; i++) {
        const Entry &a = e[order[i]];
        const Entry &l = e[order[0]];
        const vec3 c = stockPaint(a.paint);
        ink.box(x + 32, y + 5.5f, 22, 13, 2, {c.x, c.y, c.z, 1});
        ink.text(FN_CAPS, 12, x + 12, y + 13, C(a.you ? 0xffd23a : 0xc8ccd0), fmt("%d", i + 1));
        ink.text(FN_CAPS, 11, x + 43, y + 12.5f, C(RACER[a.paint].ink), fmt("%d", RACER[a.paint].no), 0);
        ink.text(FN_CAPS, 12, x + 62, y + 13, C(a.you ? 0xffd23a : a.out ? 0x7c8084 : 0xe8eaec), a.you ? "YOU" : a.name.empty() ? std::string(RACER[a.paint].who).substr(3) : a.name.substr(0, 11));
        const float gap = (l.prog() - a.prog());
        ink.text(FN_CAPS, 11, x + 180, y + 13, C(0xa8acb0), a.out ? "OUT" : i == 0 ? "" : gap >= 1 ? fmt("%d L", (int)gap) : fmt("%.1f", gap * 18.8f), 1);
        y += 17;
      }
      return;
    }
    ink.box(x, y, 190, ghostOn ? 106 : 82, 8, C(0x101418, .72f));
    y += 4;
    row("LAP", secs(lapT), 0xf4f3ee), row("LAST", secs(lap), 0xd8dcde), row("BEST", secs(lapBest), 0x7af08a);
    if (ghostOn) row("GAP", fmt("%+.2f", ghostGap), ghostGap < 0 ? 0x7af08a : 0xff8a5a);
  }
};
static Speedway speedway;
