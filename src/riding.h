// ============================================================================
//  16c. RIDING THE BUS
//     He waits at a stop, the bus stops for him, he gets in at the front, pays,
//     sits down or stands, looks out, rings, and gets out at either door. The
//     mode is PM_RIDE: his place is one inside the bus (l), whoever drives it.
//     Others get in and out as well. The card at the stop and the one on board
//     are drawn here; looking up routes and trips is bus_page.h.
//     Fare: 3.50 in cash, good for 90 minutes on any bus (London Transit,
//     www.londontransit.ca/fares-and-passes/fares, read 2026-12-25).
// ============================================================================
struct Riding {
  static constexpr double GOOD = 90 * 60;
  static constexpr int SEATS = 30;
  enum Does { WALK, SIT, STAND };
  bool on = false;
  uint32_t gen = 0;
  Does does = WALK;
  vec3 l;              // his feet, in the frame of the bus
  float yaw = 0;       // his, against that of the bus
  float ph = 0, sp = 0, t = 0;
  int seat = -1, door = -1;  // door: on his way out by 0 the front, 1 the rear
  std::vector<vec3> way;
  double paid = -1e18;  // until then he has a transfer
  bool coin = false;    // fifty cents left over from the last fare: he counts his money in dollars
  bool enter = false;  // F, this tick
  float go = 0;         // along the aisle by W and S
  float busYaw = 0, said = 0, out = 0;
  size_t told = 0;
  // the list on the card
  bool open = false;
  size_t at = 0;
  float openT = 0, cardA = 0;
  int stop = -1;  // the stop he stands at
  float stood = 0;
  float lingers = 0;  // seconds the clock and the buses still wait for him after he has left the pole: a door may open a way off
  uint32_t duty = 0;  // the bus he drives for his job
  int pole = -1;      // and which of its poles
  uint32_t toDoor = 0;  // he walks to the front door of that bus by himself
  float doorT = 0, doorD = 0;
  bool paces = true;  // for tests: false as among others, where no clock slows down for him
  bool slow = false;  // for tests: life's pace all the time

  static vec3 seatAt(int s) { return riderAt(s) - vec3{0, .10f, 0}; }
  static vec3 doorAt(int d) { return {d ? -1.83f : 5.22f, .36f, 1.55f}; }
  static float floor_(float x) { return x < -2.5f ? .82f : .44f; }
  Buses::Run *bus() {
    for (auto &q : buses.run)
      if (q.on && q.gen == gen) return &q;
    return nullptr;
  }
  static Vehicle *car(uint32_t gen) {  // also one no driver of Traffic has any more
    for (auto &c : cars.v)
      if (c.on && c.gen == gen) return &c;
    return nullptr;
  }
  static bool afoot() { return (hero.mode == PM_FOOT || (hero.mode == PM_BOARD && len(hero.v) < 1)) && !hero.dead && !hero.busted; }
  static Vehicle *car(const Buses::Run &q) {
    const auto &a = traffic.ag[q.ag];
    return a.on && a.gen == q.gen && a.car >= 0 ? &cars.v[a.car] : nullptr;
  }
  static const Transit::Way &wayOf(const Buses::Halt &h) { return transit.way[transit.trip[h.trip].way]; }

  // ---- in and out ----
  bool pay(const char *no) {
    if (gear.on(Gear::PASS)) stamps.earn(Stamps::FARE);
    if (Transit::now() < paid || gear.on(Gear::PASS)) return true;
    const long d = coin ? 3 : 4;
    if (hero.cash < d) return gDash.talk("DRIVER", "Sorry, it's $3.50. There's a bank machine around the corner."), false;
    stamps.earn(Stamps::FARE);
    hero.cash -= d, coin = !coin;
    snd.play(SX_CASH, .5f);
    paid = Transit::now() + GOOD;
    gDash.hint("$3.50 paid. Your transfer is good until " + Transit::clock(paid), 4);
    (void)no;
    return true;
  }
  void board(Buses::Run &q, const Vehicle &c) {
    if (pay(wayOf(*q.to()).no.c_str())) enters(q, c);
  }
  void enters(Buses::Run &q, const Vehicle &c) {
    on = true, gen = q.gen, door = -1, seat = -1, open = false, out = 0;
    q.keep = true, q.held = 1.5f, q.need = 0;
    told = q.next;
    l = c.local(hero.p);
    l.y = .36f;
    yaw = wrapPi(hero.yaw - c.yaw()), busYaw = c.yaw();
    player.aiming = false;
    hero.mode = PM_RIDE, hero.veh = -1;
    player.sinceMode = 0;
    gRideGen = gen;
    way = {{5.22f, .44f, 1.0f}, {5.05f, .44f, .45f}};
    does = WALK, t = 0;
    choose(gBusLook[gen].seats);
    mcam.mode = 0;
  }
  void choose(uint32_t seats) {  // a free seat by a window, else any, else he stands
    int best = -1;
    float bs = 1e9f;
    for (int s = 0; s < SEATS; s++)
      if (!(seats >> s & 1)) {
        const vec3 p = seatAt(s);
        const float k = fabsf(p.x - std::min(l.x, 3.f)) + (s >> 1 & 1 ? 0 : 3) + (p.z < 0 ? .5f : 0);
        if (k < bs) bs = k, best = s;
      }
    seat = best;
    if (seat < 0) return way.push_back({1.25f, .44f, .1f});  // between two who may stand there
    const vec3 p = seatAt(seat);
    if (p.x < -2.5f && l.x > -2.5f) way.push_back({-2.2f, .44f, 0}), way.push_back({-2.9f, .82f, 0});
    if (p.x > -2.5f && l.x < -2.5f) way.push_back({-2.9f, .82f, 0}), way.push_back({-2.2f, .44f, 0});
    way.push_back({p.x + .15f, floor_(p.x), 0});
  }
  void leaveBy(int d) {
    door = d, does = WALK, seat = -1, open = false;
    way.clear();
    if (l.x < -2.5f) way.push_back({-2.9f, .82f, 0}), way.push_back({-2.2f, .44f, 0});
    else way.push_back({l.x, .44f, .05f});
    way.push_back({doorAt(d).x, .44f, d ? .1f : .45f});
    way.push_back(doorAt(d));
    way.push_back(doorAt(d) + vec3{0, -.2f, 1.0f});
  }
  void toStreet(vec3 p, float y) {
    end();
    player.toFoot(p, y);
    hero.v = {0, 0, 0};
  }
  void end() {
    if (Buses::Run *q = on ? bus() : nullptr) q->keep = false, q->held = 0;
    on = false, gRail.on = 0, gRideGen = 0, open = false, way.clear();
  }
  // Out of it at once, onto the pavement: when the bus is wrecked, before the game is put away.
  void drop() {
    if (gRail.on) gRail.on = 0, player.toFoot(Player::freeNear(onLand(hero.p + vec3{0, .5f, 0}), hero.p.y + 1), hero.yaw);
    if (!on) return;
    const Vehicle *c = car(gen);
    vec3 p = c ? c->p : hero.p, d = c ? norm(flat(c->fwd()) + vec3{1e-4f, 0, 0}) : yawDir(hero.yaw);
    float s = 0, off = VEH[VK_BUS].half.z + 1.4f;
    if (const int l = gMap.nearest(p, &s, d, false, 14); l >= 0) p = gMap.at(l, s, &d), off = gMap.road[gMap.lane[l].road].hw - gMap.aside(l, s) + 1.3f;
    p += norm(vec3{-d.z, 0, d.x}) * off;
    p = Player::freeNear(onLand(p + vec3{0, .5f, 0}), p.y + 1);
    toStreet(p, hero.yaw);
  }

  // ---- every tick ----
  void keys(const Input &in) {
    enter = in.hit[K_ENTER];
    go = in.along();
    if (fabsf(go) < .3f) go = 0;
  }
  void step(float dt) {
    if (!transit.on) return;
    folk(dt);
    gBusOffer = false, gRideList = on && open;
    said = std::max(0.f, said - dt);
    if (on && hero.mode != PM_RIDE) end();
    if (hero.mode == PM_RIDE && !on && !gRail.on) player.toFoot(hero.p, hero.yaw);
    if (on) ride(dt);
    else if (!gigs.phone() && !(gigs.asks && missions.cur == Missions::GIG) && afoot()) boards(dt), planned();
    else toDoor = 0;
  }
  void ask(float dt) {
    if (!transit.on) return;
    wait(dt);
    if (missions.cur == Missions::BUS && missions.bus.trip >= 0 && hero.veh >= 0) duty = cars.v[hero.veh].gen;
    else if (duty && missions.cur != Missions::BUS) Buses::empty(duty), duty = 0;
    gEnv.calm = !gEnv.live && (on || gRail.on || buses.waiting >= 0 || buses.follow || slow || gTown.oval.calm || (missions.cur == Missions::BUS && missions.bus.trip >= 0));
    const Buses::Run *q = on ? bus() : nullptr;
    gEnv.pace = q && paces ? clampf(1 - (q->late - 20) / 200, .35f, 1) : 1;
  }
  void ride(float dt) {
    Buses::Run *q = bus();
    Vehicle *c = car(gen);
    if (!q || !c || c->wrecked || c->fireT > 0 || c->up().y < .5f) {  // a knock is no end: the same bus drives on
      const bool hard = c && (c->wrecked || c->fireT > 0 || c->up().y < .5f);
      drop();
      if (hard) hero.hurt(.25f);
      gDash.talk("DRIVER", hard ? "Everybody out! Is everyone okay?" : "Sorry, folks, that's it for this bus. The next one will take your transfer.");
      return;
    }
    const auto &a = traffic.ag[q->ag];
    if (a.st == Traffic::T_HIT && len(c->v) < .5f && said <= 0) gDash.talk("DRIVER", "Sorry, everyone. Is anybody hurt?"), said = 12;
    q->keep = true;
    t += dt;
    // the bus turns, and with it he and what he sees
    const float turn = wrapPi(c->yaw() - busYaw);
    busYaw = c->yaw();
    if (fabsf(turn) < .5f) mcam.yaw = wrapPi(mcam.yaw + turn);
    if (hero.dead) {
      const vec3 v = c->v;
      drop();
      hero.v = v * .3f;
      return;
    }
    BusLook &o = gBusLook[gen];
    const Buses::Halt *h = q->to();
    const bool stands = q->here && !q->going && q->open > .7f && a.v < .1f;
    gRideOut = stands;
    if (seat >= 0 && o.seats >> seat & 1 && does != SIT) seat = -1, way.clear(), choose(o.seats);
    sp = 0;
    if (does == WALK) {
      q->held = std::max(q->held, door >= 0 || t < 3 ? .6f : 0.f);
      if (!way.empty()) {
        const vec3 e = way[0] - l;
        const float d = len(flat(e)), v = 1.25f * dt;
        if (d > .03f) yaw = lerpAng(yaw, atan2f(e.z, e.x), 1 - expf(-10 * dt));
        l = d <= v ? way[0] : l + vec3{e.x / d * v, clampf(e.y, -1.6f * dt, 1.6f * dt), e.z / d * v};
        sp = 1.25f;
        if (d <= v) way.erase(way.begin());
      } else if (door >= 0) {
        vec3 p = c->at(l + vec3{0, .2f, 0});
        p.y = W.ground(p.x, p.z, p.y + .6f).y;
        const float y = c->yaw() + PI / 2;
        toStreet(Player::roomAt(p) ? p : Player::freeNear(p, p.y + 1), y);
        mcam.yaw = y;
        return;
      } else
        does = seat >= 0 ? SIT : STAND;
    } else if (does == STAND) {
      const float f = cosf(wrapPi(mcam.yaw - c->yaw())) >= 0 ? go : -go;  // the way he looks is forward
      if (go != 0) {
        l.x = clampf(l.x + f * 1.1f * dt, -4.9f - BUS_MORE, 4.4f), sp = 1.1f;
        l.z = damp(l.z, 0, 6, dt);
        yaw = lerpAng(yaw, f > 0 ? 0 : PI, 1 - expf(-8 * dt));
      } else
        yaw = lerpAng(yaw, PI / 2, 1 - expf(-3 * dt)), l.z = damp(l.z, .16f, 3, dt);
      l.y = lerp(.44f, .82f, smooth(-2.4f, -2.8f, l.x));
    } else {
      l = seatAt(seat), yaw = 0;
    }
    ph += sp * dt * TAU / cycleOf(player.look, sp);
    // what he can do
    if ((gEnv.live || !paces) && stands && h && h->time && !h->first && !h->last && q->late > 720 && door < 0) {  // as real ones do. The next is not far behind then
      q->turns = true;
      gDash.talk("DRIVER", fmt("Sorry, folks, I'm %.0f minutes down, so I turn back here. The next one takes your transfer.", q->late / 60), 5);
      leaveBy(0);
    }
    const bool phone = gigs.phone();  // then they are for that
    if (phone) open = enter = false;
    if (door < 0 && does != WALK && !phone) {
      if (open) list(*q);
      else if (stands) {
        q->held = std::max(q->held, q->dwell < 6 ? .1f : 0.f);
        gDash.hint(std::string(h && h->stop == buses.mine.to ? "Your stop.  [E] get off" : "E: get off") + (fabsf(l.x - doorAt(0).x) < fabsf(l.x - doorAt(1).x) ? " by the front door, [F] by the rear door" : " by the rear door, [F] by the front door"), .2f);
        const int nearest = fabsf(l.x - doorAt(0).x) < fabsf(l.x - doorAt(1).x) ? 0 : 1;
        if (gKeys.act) return gKeys.act = false, leaveBy(nearest);
        if (enter) return enter = false, leaveBy(1 - nearest);
      } else {
        if (q->still > 80) {  // nothing moves
          if (said <= 0) gDash.talk("DRIVER", "We're stuck here for a while, folks. I'll let you off if you'd rather walk."), said = 60;
          gDash.hint("E: get off here", .2f);
          if (gKeys.act) return gKeys.act = false, leaveBy(0);
        }
        if (gKeys.act) {
          gKeys.act = false;
          if (!q->bell && h) q->bell = true, snd.play(SX_BELL, .7f, 0, 1.15f);
        }
        if (enter) {
          if (does == SIT) does = STAND, l = {seatAt(seat).x + .15f, floor_(seatAt(seat).x), 0}, seat = -1, t = 0;
          else way.clear(), choose(o.seats), does = seat >= 0 ? WALK : STAND, t = 3;
        }
      }
      if (gKeys.retry && door < 0 && !open) gKeys.retry = false, open = true, at = mineIn(ahead(*q)), openT = 0, snd.play(SX_CLICK, .5f, 0, 1.4f);
    }
    if (!phone) gKeys.act = gKeys.retry = false;  // or the bank they drive past would take it
    if (h && told != q->next) {  // called out like in the real one
      told = q->next;
      if (!h->first) gDash.talk("NEXT STOP", transit.stop[h->stop].name, 3.2f);
    }
    if (h && h->last && transit.trip[h->trip].next < 0 && q->here) {  // to the garage
      q->held = 1;
      if (said <= 0) gDash.talk("DRIVER", "Last stop, folks. This one's going back to the garage."), said = 14;
      if ((out += dt) > 25 && door < 0) leaveBy(0);
    } else
      out = 0;
    const float aside = does == SIT ? 0 : CarArt::sideStep((int)((gen * 2654435761u) >> 8), o.seats, l.x);  // past those who stand in the aisle
    hero.p = c->at(l + vec3{0, 0, aside}), hero.v = c->v, hero.yaw = c->yaw() + yaw;
  }
  Skel skel() const {
    NpcS n;
    n.id = 7, n.p = hero.p, n.yaw = hero.yaw, n.phase = ph, n.speed = sp;
    if (does == SIT) n.pose = PK_SIT, n.a = 0;
    Snap *none = nullptr;
    static const Snap s{};
    (void)none;
    return npcSkel(n, player.look, s);
  }
  bool view(View &v, float yaw_, float pitch, int mode, const Snap &s) const {
    if (!on && s.mode != PM_RIDE) return false;
    const VehS *b = nullptr;
    for (auto &q : s.veh_)
      if (q.kind == VK_BUS && q.gen == gRideGen) b = &q;
    const vec3 d = yawDir(yaw_) * cosf(pitch) - vec3{0, sinf(pitch), 0};
    if (mode == 0 || !b) {
      v.eye = s.sk.j[J_HEAD] + vec3{0, .06f, 0};
      v.at = v.eye + d * 6.f;
      v.fov = 1.12f;
      v.live = false;
    } else {
      const float R = mode == 1 ? 13 : 20;
      const vec3 o = b->p + vec3{0, 2.2f, 0};
      const vec3 k = norm(vec3{-d.x, std::max(.12f, -d.y + .18f), -d.z});
      v.eye = o + k * std::max(6.f, std::min(R, W.ray(o + k * 6.f, k, R) + 5.5f));
      v.at = o;
      v.fov = 1.0f;
    }
    v.keep = s.pos;
    return true;
  }

  // ---- ahead to a stop ----
  std::vector<const Buses::Halt *> ahead(const Buses::Run &q) const {
    std::vector<const Buses::Halt *> o;
    for (size_t i = q.next + q.here; i < q.stop.size() && q.stop[i].trip == q.stop[std::min(q.next, q.stop.size() - 1)].trip; i++) o.push_back(&q.stop[i]);
    return o;
  }
  static size_t mineIn(const std::vector<const Buses::Halt *> &o) {  // where he gets off by his plan, else the next one
    for (size_t i = 0; i < o.size(); i++)
      if (o[i]->stop == buses.mine.to) return i;
    return 0;
  }
  void list(Buses::Run &q) {
    const auto o = ahead(q);
    openT += DT;
    if (o.empty() || openT > 14 || enter) return void(open = enter = false);
    const size_t n = o.size() + 1;  // the last: his phone
    at = std::min(at, n - 1);
    if (gKeys.retry) gKeys.retry = false, at = (at + 1) % n, openT = 0, snd.play(SX_CLICK, .4f, 0, 1.6f);
    if (go != 0 && fmodf(openT, .16f) < DT) at = (size_t)std::max(0, std::min((int)n - 1, (int)at - (go > 0 ? 1 : -1))), openT = fmodf(openT, .16f);
    if (!gKeys.act) return;
    gKeys.act = false, open = false;
    if (at == o.size()) return gigs.open(missions.cur == Missions::GIG);
    const Buses::Halt h = *o[at];
    const TownStop *p = poleOf(wayOf(h), h.k);
    places.dip([this, h, p] {
      // The rest of a ride he skips follows the route, even round the corners.
      if (p && on && stamps.live)
        if (const auto *b = bus()) stamps.book.bus += std::max(0.f, h.m - b->m);
      rideTo(h.stop, h.arr, p);
    });
  }
  // The ride is over and he stands at that stop. Alone the clock goes on by it; among others it is everybody's.
  void rideTo(int s, double when, const TownStop *p) {
    if (!gEnv.live) gEnv.pass((float)std::max(0., (when - Transit::now()) / 60));
    if (!p) return drop();
    const vec3 k = onLand(p->p - p->n * p->wait + p->d * 1.2f + vec3{0, .6f, 0});
    end();
    W.stream(k, {0, 0, 0}, true);
    player.toFoot(Player::freeNear(k, k.y + 1), atan2f(p->d.z, p->d.x));
    mcam.yaw = hero.yaw;
    gDash.say(transit.stop[s].name, Transit::clock(Transit::now()), 0xffc020, 3);
  }

  // ---- at a stop ----
  std::vector<Transit::Come> come;
  float comeT = 0;
  void wait(float dt) {
    int s = -1;
    float best = 8;
    if (!on && afoot()) {
      static int k = 0, last = -1;
      if (k++ % 20 == 0) {
        last = -1;
        for (auto &q : townStops())
          if (q.of >= 0)
            if (const float d = len(hero.p - (q.p + q.d * 2.9f)); d < best) best = d, last = q.of, pole = q.id;
      }
      s = last;
    }
    stood = s >= 0 && len(flat(hero.v)) < 1.8f ? stood + dt : s < 0 ? 0 : stood;
    if (s < 0 || stood < .4f) s = -1;
    if (s != stop) stop = s, comeT = 0, open = open && on;
    if (on) lingers = 0;
    if (stop >= 0) buses.waiting = pole, lingers = 20;
    else if ((lingers -= dt) <= 0) buses.waiting = -1;
    if (stop < 0) return;
    if ((comeT -= dt) <= 0) {
      comeT = 1;
      const double now = Transit::now();
      come = transit.next(stop, now - 1200, 60);
      come.erase(std::remove_if(come.begin(), come.end(), [&](Transit::Come &c) {
        if (transit.way[transit.trip[c.trip].way].stop[c.k].pole != pole) return true;  // stops at another pole of this stop
        if (buses.gone.count({c.trip, c.date})) return true;
        for (auto &q : buses.run) {  // one that is about: it may be late, or have been here and gone
          if (!q.on) continue;
          for (size_t i = 0; i < q.stop.size(); i++)
            if (q.stop[i].trip == c.trip && q.stop[i].k == c.k) {
              if (i < q.next) return true;
              if (q.to()->trip == c.trip && q.late > 30) c.t += q.late;
              return c.t < now - 20 && !q.here;
            }
        }
        return c.t < now - 20;
      }), come.end());
      std::stable_sort(come.begin(), come.end(), [](const Transit::Come &a, const Transit::Come &b) { return a.t < b.t; });
      if (come.size() > 5) come.resize(5);
    }
    if (Keys::spoken(Keys::STOP) || missions.talking()) return void(open = false);
    if (open) {
      openT += dt;
      Keys::claim(Keys::STOP);
      if (openT > 14 || come.empty()) return void(open = false);
      at = std::min(at, come.size() - 1);
      if (gKeys.retry.hit) gKeys.retry = false, at = (at + 1) % come.size(), openT = 0, snd.play(SX_CLICK, .4f, 0, 1.6f);
      if (gKeys.act.hit) {
        gKeys.act = false, open = false;
        const auto &c = come[at];
        skip(c.trip, c.date, c.k);
      }
    } else if (!come.empty() && !gigs.phone()) {
      Keys::claim(Keys::STOP);
      if (gKeys.act.hit) gKeys.act = false, open = true, at = 0, openT = 0, snd.play(SX_CLICK, .5f, 0, 1.4f);
    }
  }
  static void skip(int trip, int date, int k) {
    const double till = date * (double)Transit::DAY + transit.when(trip, k) - 40;  // by the timetable: all of them are set anew by that
    if (gEnv.live) return gDash.hint("Among others the clock is everybody's: this one takes real minutes", 3.5f);
    if (till <= Transit::now()) return gDash.hint("That one is on its way already", 3);
    places.dip([till] {
      gEnv.pass((float)((till - Transit::now()) / 60));
      traffic.last = {1e6f, 0, 0};  // the street as it is at that hour
    });
  }
  // At the pole where the bus of his trip stops: E is for that, whatever shop is behind him.
  void planned() {
    const auto &m = buses.mine;
    if (m.to < 0 || gBusOffer || gDash.owned() || places.busy() || missions.talking() || len(flat(m.pole - hero.p)) > 7) return;
    double t = m.dep;
    for (auto &c : come)
      if (c.trip == m.trip && c.date == m.date) t = c.t;
    const std::string no = transit.way[transit.trip[m.trip].way].no;
    const int min = (int)ceil((t - Transit::now()) / 60);
    const bool can = !gEnv.live && m.dep - 40 > Transit::now() + 30;
    gDash.own(can ? fmt("E: skip the wait for the %s, %d min", no.c_str(), min) : min > 1 ? fmt("Your bus, the %s, comes in %d min", no.c_str(), min) : "Your bus, the " + no + ", is due");
    Keys::claim(Keys::BUS);
    if (gKeys.act.hit && can) skip(m.trip, m.date, m.a);
    gKeys.act.hit = false;
  }
  // He stands at the open door of a bus: then E is for that, wherever the pole is. Between it and a shop, or anything else that wants E, it goes by which way he looks.
  // From further along its side E takes him to that door.
  void boards(float dt) {
    if (toDoor && !player.led) toDoor = 0;  // a key of his own
    for (auto &q : buses.run) {
      if (!q.on || !q.here || q.going || q.open < .6f || !q.to() || q.to()->last) continue;
      Vehicle *c = car(q);
      const vec3 p = c ? c->local(hero.p) : vec3{};
      if (!c || p.z < 1) continue;
      const bool his = buses.serves(q), at_ = len(flat(p - doorAt(0))) <= 2.4f;
      if (!at_ && (p.z > 8 || fabsf(p.x) > 24 || (buses.mine.to >= 0 ? !his : stop < 0 || Buses::poleId(*q.to()) != pole))) continue;
      if (toDoor && toDoor != q.gen) continue;
      if (!his && !toDoor && Keys::spoken(Keys::BUS) && dot(yawDir(hero.yaw), c->right()) > -.5f) return;
      gBusOffer = true;
      buses.waiting = Buses::poleId(*q.to()), lingers = 20;
      q.held = std::max(q.held, q.dwell < 9 ? .1f : 0.f);
      if (!at_) {
        const vec3 e = onLand(c->at({doorAt(0).x, .5f, 2.2f}));
        beacons.add(e, .5f, 0x4aa8ff);
        Keys::claim(Keys::BUS);
        if (!toDoor) {
          gDash.own("E: get on the " + wayOf(*q.to()).no + ", front door");
          if (!gKeys.act.hit) return;
          gKeys.act = false, toDoor = q.gen, doorT = 0, doorD = 1e9f;
          if (hero.mode == PM_BOARD) player.leaveBoard();
        } else {
          gDash.own("To the front door.  Any key: stop");
          if (gKeys.act.hit) {
            gKeys.act = false, toDoor = 0;
            return;
          }
        }
        const float d = len(flat(e - hero.p));
        // Close along its side: there no tree or bench is in his way.
        if (d < doorD - .15f) doorD = d, doorT = 0;
        if ((doorT += dt) > 1.6f) return void(toDoor = 0);  // a tree, a bench: the rest is up to him
        player.lead(norm(flat((fabsf(p.x - doorAt(0).x) > 1.2f ? c->at({p.x + 1.2f * sgn(doorAt(0).x - p.x), 0, 1.85f}) : e) - hero.p)));
        return;
      }
      gDash.own("E: get on the " + wayOf(*q.to()).no + (gear.on(Gear::PASS) ? ", with your pass" : Transit::now() < paid ? ", with your transfer" : ", $3.50"));
      Keys::claim(Keys::BUS);
      if (gKeys.act.hit || toDoor) gKeys.act = false, toDoor = 0, board(q, *c);
      return;
    }
  }

  // ---- others who get on and off ----
  struct Crowd {
    uint32_t gen = 0;
    size_t halt = 0;
    int off = 0, seats = 0;
    float t = 0;
    bool open = false;
    CastMember who[7];  // the first four get on, the others off
    bool in[7] = {};
  };
  Crowd crowd[4];
  void folk(float dt) {
    for (auto &w : crowd) {
      bool busy = false;
      for (auto &p : w.who) {
        const bool was = p.on;
        if (p.on) p.step(dt);
        if (p.on && len(p.p - hero.p) > 160) p.on = false;
        busy |= p.on;
        if (was && !p.on && &p - w.who < 4 && w.in[&p - w.who])  // he is inside now
          if (const auto o = gBusLook.find(w.gen); o != gBusLook.end())
            for (int k = 0, s = Buses::hash(w.gen, (uint32_t)(&p - w.who)) % 24; k < SEATS; k++, s = (s + 7) % SEATS)
              if (!(o->second.seats >> s & 1) && !(on && gen == w.gen && s == seat)) {
                o->second.seats |= 1u << s;
                break;
              }
      }
      if (!w.gen) continue;
      Buses::Run *q = nullptr;
      for (auto &r : buses.run)
        if (r.on && r.gen == w.gen) q = &r;
      Vehicle *c = q ? car(*q) : nullptr;
      if (!c || q->next != w.halt || len(c->p - hero.p) > 90) {
        for (int i = 0; i < 4; i++)
          if (w.who[i].on && !w.in[i]) w.who[i].walk(w.who[i].p + yawDir(w.who[i].yaw) * 25, 1.3f, true), w.in[i] = false;
        w.gen = 0;
        continue;
      }
      if (q->here && q->open > .7f && !q->going) {
        w.t += dt;
        if (!w.open) {
          w.open = true;
          BusLook &o = gBusLook[w.gen];
          for (int i = 0, s = 23; i < w.off && s >= 0; s--)
            if (o.seats >> s & 1 && !(on && gen == w.gen && s == seat)) {
              o.seats &= ~(1u << s);
              CastMember &p = w.who[4 + i];
              p.put(C_FARE, c->at(vec3{-1.83f, .3f, 2.0f + .7f * i}), c->yaw() + PI / 2, Buses::hash(w.gen, s));
              const vec3 along = c->fwd() * (i & 1 ? 1.f : -1.f);
              p.walk(p.p + c->right() * 1.6f + along * (28.f + 6 * i), 1.35f, true);
              i++;
            }
        }
        bool more = false;
        for (int i = 0; i < 4; i++)
          if (w.who[i].on) {
            if (!w.in[i] && w.t > 1.2f * i) w.in[i] = true, w.who[i].walk(c->at({5.22f, 0, 1.75f}), 1.5f, true);
            more = true;
          }
        if (more && w.t < 14) q->held = std::max(q->held, .2f);
      }
      (void)busy;
    }
    static int tick = 0;
    if (++tick % 15) return;
    for (auto &q : buses.run) {  // a bus comes to a stop near him: whoever waits there
      if (!q.on || !q.serve || q.here || !q.to() || !car(q)) continue;
      const auto &h = *q.to();
      if (h.m - q.m > 110 || h.m - q.m < 25) continue;
      Crowd *w = nullptr;
      for (auto &o : crowd)
        if (o.gen == q.gen) w = &o;
      if (w) continue;
      for (auto &o : crowd) {
        bool busy = o.gen;
        for (auto &p : o.who) busy |= p.on;
        if (!busy) w = &o;
      }
      const TownStop *s = poleOf(wayOf(h), h.k);
      if (!w || !s || len(s->p - hero.p) > 85 || !Driver::loaded(s->p)) continue;
      *w = Crowd();
      w->gen = q.gen, w->halt = q.next;
      const float hr = gEnv.hour, busy = hr > 6.5f && hr < 19 ? 1.f : .45f;
      const uint32_t x = Buses::hash(h.trip * 13 + 5, h.k);
      w->off = h.off ? h.last ? 3 : (int)(x % 100 < 60 * busy) + (int)(x / 100 % 100 < 30 * busy) : 0;
      const int n = h.on && !h.last ? (int)(x / 7 % 100 < 70 * busy) + (int)(x / 11 % 100 < 40 * busy) + (int)(x / 13 % 100 < 20 * busy) : 0;
      for (int i = 0; i < n; i++) {
        const vec3 p = s->p - s->n * (s->wait + .4f * (i & 1)) + s->d * (1.6f - 1.1f * i);
        if (buses.seen(onLand(p + vec3{0, .5f, 0}), 200) || len(flat(p - hero.p)) < .8f) continue;  // nobody comes out of thin air
        w->who[i].put(C_FARE, p + vec3{0, .5f, 0}, atan2f(s->n.z, s->n.x), x + i);
      }
    }
  }

  void flee(const Vehicle &c) {  // somebody else sits at the wheel now: whoever was on board gets out by the rear door
    const auto o = gBusLook.find(c.gen);
    if (o == gBusLook.end()) return;
    int n = 0;
    for (int s = 0; s < SEATS; s++) n += o->second.seats >> s & 1;
    Crowd *w = nullptr;
    for (auto &k : crowd)
      if (k.gen == c.gen) w = &k;
    for (auto &k : crowd)
      if (!w && !k.gen) w = &k;
    if (!w) return;
    *w = Crowd();
    for (int i = 0; i < std::min(n, 7); i++) {
      const float side = i & 1 ? 1.f : -1.f;
      w->who[i].put(C_FARE, c.at({(i % 3 ? -1.83f : 5.22f) - .4f * (i / 3), .3f, 1.9f + .55f * (i / 2)}), c.yaw() + PI / 2, Buses::hash(c.gen, i));
      w->who[i].walk(w->who[i].p + c.right() * (3.f + i) + c.fwd() * side * (24.f + 5 * i), 2.6f, true);
    }
  }
  void draw(MB &b, const Snap &s, const View &v) const {
    for (auto &w : crowd)
      for (auto &p : w.who) p.draw(b, s, v, false);
  }

  // ---- on the screen ----
  void show(bool help) {
    const bool want = transit.on && (on || (stop >= 0 && stood > .4f)) && !help && !missions.talking() && !hero.dead && !hero.busted && !gigs.phone();
    cardA = damp(cardA, want ? 1.f : 0.f, 11, 1 / 60.f);
    if (cardA < .03f || !want) return;
    Ink::Dim dim(ink, cardA);
    const float w = 330, X = ink.W - 28, x = X - w;
    const vec4 pale = Ink::C(Ink::PAPER), soft = Ink::C(Ink::PAPER, .62f), amber = Ink::C(0xffa81c);
    if (on) {
      const Buses::Run *q = bus();
      if (!q || !q->to()) return;
      const auto &way_ = wayOf(*q->to());
      const auto o = ahead(*q);
      const size_t from = open ? (at > 5 ? at - 5 : 0) : 0, n = std::min<size_t>(o.size() + open - from, open ? 9 : 4), his = mineIn(o);
      const bool marks = his < o.size() && o[his]->stop == buses.mine.to;
      const float h = 74 + n * 25 + (open ? 34 : 0), y = hud.cornerY + 40;
      ink.plate(x, y, w, h, .84f, 8);
      hud.take(x, y, w, h);
      head(x, y, w, way_.no, way_.to);
      if (q->bell || (q->here && !q->going)) ink.text(FN_CAPS, 13, X - 14, y + 56, Ink::C(0xff5a4a), q->here ? "DOORS OPEN" : "STOP REQUESTED", 1);
      ink.text(FN_BODY, 14, x + 14, y + 56, soft, open ? "Ride on to" : "Next stops");
      float r = y + 76;
      for (size_t j = from; j < from + n; j++, r += 25) {
        const size_t i = !open && marks && his >= n && j + 1 == n ? his : j;  // the last line is for his, however far
        const bool mine = marks && i == his;
        if (open && i == at) ink.box(x + 8, r - 12, w - 16, 24, 5, Ink::C(0xffa81c, .22f));
        if (i == o.size()) {
          ink.text(FN_BODY, 16, x + 14, r, pale, "Take out the phone");
          continue;
        }
        float in_ = 0;
        if (mine) {
          const std::string s = i ? "GET OFF" : "NEXT: GET OFF";
          const float sw = ink.width(FN_CAPS, 12, s) + 12;
          ink.box(x + 12, r - 9, sw, 18, 4, amber);
          ink.text(FN_CAPS, 12, x + 18, r + .5f, Ink::C(Ink::NIGHT), s);
          in_ = sw + 6;
        }
        ink.fit(FN_BODY, 16, x + 14 + in_, r, mine ? amber : i == from && !open ? pale : Ink::C(Ink::PAPER, .8f), transit.stop[o[i]->stop].name, w - 100 - in_);
        ink.text(FN_BODY, 15, X - 14, r, soft, Transit::clock(o[i]->arr + (q->late > 45 ? q->late : 0)), 1);
      }
      if (open) foot(x + 14, r + 8, at == o.size() ? "Phone" : "Go there", "Next");
      return;
    }
    const auto &s = transit.stop[stop];
    const size_t n = come.size();
    const float h = 88 + std::max<size_t>(1, n) * 25 + 32, y = hud.cornerY + 40;
    ink.plate(x, y, w, h, .84f, 8);
    hud.take(x, y, w, h);
    ink.text(FN_CAPS, 22, x + 14, y + 24, amber, s.code ? fmt("%d", s.code) : "BUS");
    const float nw = ink.width(FN_CAPS, 22, s.code ? fmt("%d", s.code) : "BUS") + 26;
    ink.fit(FN_BODY, 17, x + nw, y + 24, pale, s.name, w - nw - 12);
    std::string r;
    for (int k : s.routes) r += (r.empty() ? "" : ", ") + transit.route[k].no;
    ink.fit(FN_BODY, 14, x + 14, y + 48, soft, r.empty() ? "Nobody gets on here" : "Routes " + r, w - 90);
    ink.text(FN_BODY, 14, X - 14, y + 48, soft, Env::clock(gEnv.hour), 1);
    float q = y + 76;
    if (!n) ink.text(FN_BODY, 16, x + 14, q, pale, "No more buses today"), q += 25;
    for (size_t i = 0; i < n; i++, q += 25) {
      const auto &w_ = transit.way[transit.trip[come[i].trip].way];
      if (open && i == at) ink.box(x + 8, q - 12, w - 16, 24, 5, Ink::C(0xffa81c, .22f));
      ink.text(FN_CAPS, 15, x + 14, q, amber, w_.no);
      ink.fit(FN_BODY, 15, x + 58, q, pale, w_.to, w - 150);
      const int m = (int)floor((come[i].t - Transit::now()) / 60);
      ink.text(FN_BODY, 15, X - 14, q, soft, m < 1 ? "now" : m < 60 ? fmt("%d min", m) : Transit::clock(come[i].t), 1);
    }
    if (open) foot(x + 14, q + 8, gEnv.live ? "Wait" : "Skip the wait", "Next");
    else {
      float k = x + 14;
      if (n && !Keys::spoken(Keys::STOP)) {
        k += ink.key(k, q + 8, "E", 13) + 7;
        ink.text(FN_BODY, 15, k, q + 8.5f, soft, gEnv.live ? "Choose one" : "Skip the wait");
      }
      k = X - 14 - ink.width(FN_BODY, 15, "Routes, trips") - 7 - 24;
      k += ink.key(k, q + 8, "M", 13) + 7;
      ink.text(FN_BODY, 15, k, q + 8.5f, soft, "Routes, trips");
    }
  }
  static void head(float x, float y, float w, const std::string &no, const std::string &to) {  // like the sign of the bus
    ink.box(x + 8, y + 8, w - 16, 34, 4, Ink::C(0x0c0c0b));
    ink.text(FN_CAPS, 22, x + 18, y + 25.5f, Ink::C(0xffa81c), no);
    const float nw = ink.width(FN_CAPS, 22, no) + 30;
    ink.fit(FN_CAPS, 15, x + nw, y + 25.5f, Ink::C(0xffa81c), to, w - nw - 16);
  }
  static void foot(float x, float y, const char *e, const char *t_) {
    float k = x;
    k += ink.key(k, y, "E", 14, Ink::CAB) + 7;
    ink.text(FN_BODY, 16, k, y + .5f, Ink::C(Ink::PAPER), e);
    k += ink.width(FN_BODY, 16, e) + 20;
    k += ink.key(k, y, "T", 14) + 7;
    ink.text(FN_BODY, 16, k, y + .5f, Ink::C(Ink::PAPER), t_);
  }
};
static Riding riding;
static void busFlee(const Vehicle &c) { riding.flee(c); }
