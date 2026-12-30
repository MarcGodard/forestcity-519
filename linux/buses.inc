// Lines of a GRIDLOCK_SHOTS list for the buses, included by play.inc:
//   buscheck  every way over the lanes of the pack: where none leads on, stops whose pole stands elsewhere
//   busride route hour minutes [k]  goes along with the k-th bus that leaves on that route (2A, 10 ...) from hour on, unseen, for so many minutes at most: when it is at each stop against the timetable
//   bustake name code hour route stops  he waits at the stop with that number, rides that many stops (-1: walks through the full bus instead) and gets off, by the keys; pictures name_0.ppm and on
//   busmap name x z hour  the map with the buses, and a trip from there to Argyle Mall
//   buswatch x z hour minutes  the buses that stand near there, every ten seconds, and who holds them up
//   busrest hour  shop doors behind stops and who gets the keys, a bus stolen, one knocked, a shift as its driver
//   buspace 0  a late bus does not slow the clock from here on, as among others
//   busends hour  every way a ride can end, one after the other: where he is then
//   bushop what hour [route]  on foot, by the keys: queue (the second bus at a stop), first (route at the stop where it begins, whose name has the word after the route), first40 (the same, from 40 s before as after a skip), late (a bus 100 s late, waited for), skip (the same, a later one chosen from the list)
//   busjob hour  the driver's job at that hour, its signs later on, and how many buses looking through the lines takes away
//   busforget hour  a trip begun and left on foot
//   bustrip name hour x z x2 z2 how  a trip planned on the map from there to there, by the keys: how 0 as told, 1 past his stop, 2 off early
//   busnose hour  two buses nose to nose
//   busasks hour  another player beside him at a stop, and the phone on board while he has an order
//   buskeys hour  at an open bus door that is also a bank, a job, an old lady, a pick-up and a bell: is what the screen says what E does
//   busnext code hour [n]  what the sign at the stop with that number says
struct BusTake {
  static void check() {
    if (!transit.on) return void(fprintf(stderr, "buscheck: no timetable\n"));
    if (buses.lanes.empty()) buses.init();
    int far1[10] = {};
    int links = 0, broken = 0, yards = 0, poles = 0, off = 0, far_ = 0, shift = 0, alien = 0;
    for (auto &l : gMap.lane) links += (int)l.bus.size();
    std::set<std::pair<int, int>> told;
    for (auto *v : {&transit.way, &transit.lead})
      for (auto &w : *v) {
        Buses::Run q;
        buses.add(q, w, -1, 0);
        for (size_t i = 0; i + 1 < q.item.size(); i++) {
          const int g = q.item[i], h = q.item[i + 1];
          yards += g < 0;
          if (g < 0 || h < 0) continue;
          bool ok = false, clean = false;
          std::vector<int> from = buses.lanes[g];
          if (gMap.bayOf[g] >= 0) from.push_back(gMap.bayOf[g]);
          for (int a : from)
            for (auto *n : {&gMap.lane[a].next, &gMap.lane[a].bus})
              for (int k : *n) if (!gMap.lane[gMap.lane[k].next[0]].counter) ok |= Buses::halfOf(gMap.lane[k].next[0]) == h, clean |= Buses::halfOf(gMap.lane[k].next[0]) == h && !traffic.geo[k].shut;
          if (!ok && told.insert({g, h}).second) broken++, fprintf(stderr, "buscheck: no lane from %s into %s at %.0f %.0f, %s\n", gMap.road[g >> 1].name, gMap.road[h >> 1].name, gMap.lane[from[0]].p.back().x, gMap.lane[from[0]].p.back().z, w.sign().c_str());
          if (gMap.road[g >> 1].kind == RK_BRIDGE && gTown.road[g >> 1].low) alien++;
        }
        for (size_t i = 0; i < w.item.size(); i++)
          if (w.item[i] >= 0 && gTown.road[w.item[i] >> 1].low) far_++;
      }
    for (int t = 0; t < (int)transit.way.size(); t++) {
      const auto &w = transit.way[t];
      if (w.trip.empty()) continue;
      Buses::Run q;
      buses.add(q, w, w.trip[0], transit.first);
      for (auto &h : q.stop) {
        const TownStop *s = poleOf(w, h.k);
        poles++;
        const float m = w.stop[h.k].m;
        if (!s || (s->road >= 0 && q.item[h.item] >= 0 && s->road != q.item[h.item] >> 1)) off++;
        if (s) {
          const float d = len(flat(buses.raw(q, h.m - Buses::POLE) - s->p));
          far1[std::min(9, (int)(d / 5))]++;
          static std::set<std::pair<int, int>> was;
          if (d > 14 && was.insert({h.stop, q.item[h.item]}).second)
            fprintf(stderr, "buscheck: pole of #%d %s is %.0f m from the door of %s: pole on road %d at %.0f of %.0f, bus on %d from %.0f to %.0f at %.0f, stop at %.0f, node rx %.1f\n", transit.stop[h.stop].code, transit.stop[h.stop].name.c_str(), d, w.no.c_str(), s->road, 0.f, s->road >= 0 ? transit.roadLen(s->road) : 0.f, q.item[h.item], q.enter[h.item], q.base[h.item] + q.half[h.item], h.m, m, q.item[h.item] >= 0 && !buses.lanes[q.item[h.item]].empty() ? gMap.node[gMap.lane[buses.lanes[q.item[h.item]].back()].n1].rx : -1.f);
        }
        if (fabsf(h.m - m - Buses::POLE) > 25) shift++, fprintf(stderr, "buscheck: %s stops %.0f m from where #%d %s is\n", w.sign().c_str(), h.m - m, transit.stop[h.stop].code, transit.stop[h.stop].name.c_str());
      }
    }
    for (int i = 0; i < 10; i++) fprintf(stderr, "buscheck: %d stops with the door %d to %d m from the pole\n", far1[i], i * 5, i * 5 + 5);
    int none = 0;
    for (size_t i = 0; i < transit.stop.size(); i++) {
      const TownStop *s = stopOf((int)i);
      none += !s || s->road < 0;
      if (s && len(vec2{s->p.x, s->p.z} - transit.stop[i].p) > 30) fprintf(stderr, "buscheck: pole of #%d %s stands %.0f m off\n", transit.stop[i].code, transit.stop[i].name.c_str(), len(vec2{s->p.x, s->p.z} - transit.stop[i].p));
    }
    int bare = 0, begin = 0;
    for (int t = 0, last = -1; t < (int)transit.trip.size(); t++) {
      static std::set<int> was;
      if (!Buses::street(t) || !was.insert(transit.trip[t].way).second) continue;
      begin++, last = t;
      if (const auto w = buses.from(t, 900); w.len < 200) bare++, fprintf(stderr, "buscheck: %s begins on the street at #%d and only %.0f m lead there\n", transit.way[transit.trip[t].way].sign().c_str(), transit.stop[transit.way[transit.trip[t].way].stop[0].stop].code, w.len);
      (void)last;
    }
    fprintf(stderr, "buscheck: %d ways begin on the street, %d with nowhere to come from\n", begin, bare);
    fprintf(stderr, "buscheck: %zu ways, %d paths of their own, %d places without a lane, %d yards passed; %d stops of ways, %d with a pole on another street, %d moved over 25 m; %d of %zu poles off the street; under low bridges %d\n", transit.way.size(), links, broken, yards, poles, off, shift, none, transit.stop.size(), far_);
  }
  static void chain(const Traffic::Agent &a) {  // who holds him up, and who holds up that one
    const Traffic::Agent *o = &a;
    fprintf(stderr, "busride:     acc %.2f, rail crossing %.0f m, leaves the street in %.1f, lat %.1f to %.1f, want %.2f, free %.1f %.1f, squeeze %.0f, back %.1f, panic %.0f, way %.0f\n", a.acc, trains.halt(a.plan, Traffic::WAY, a.s + 2, a.v, 1e9f, 0, 12), a.bus >= 0 && buses.run[a.bus].it + 1 < buses.run[a.bus].item.size() ? buses.run[a.bus].enter[buses.run[a.bus].it + 1] - buses.run[a.bus].m : 0, a.lat, a.latT, a.want, a.cd[0], a.cd[2], a.squeeze, a.back_, a.panic, a.way);
    for (auto &q : traffic.ob)
      if (const vec3 e = q.p - a.p; len(e) < 22 && len(e) > .5f && dot(e, a.dir) > 0) {
        const Traffic::Agent *n = q.who < Traffic::AG ? &traffic.ag[q.who] : nullptr;
        fprintf(stderr, "busride:       %.0f ahead %.1f right: %d %s, %s, lane %d lat %.1f to %.1f v %.1f wait %.0f\n", dot(e, a.dir), dot(e, vec3{-a.dir.z, 0, a.dir.x}), q.who, n ? VEH[n->kind].name : "", dot(q.f, a.dir) < -.7f ? "towards him" : "", n ? n->plan[0] : -1, n ? n->lat : 0, n ? n->latT : 0, len(q.v), n ? n->wait : 0);
      }
    for (int k = 0; k < 9; k++) {
      const int f = o->foe >= 0 ? o->foe : o->whom;
      if (f >= 2000 && f - 2000 < NPC_N) {
        const auto &n = life.npc[f - 2000];
        fprintf(stderr, "busride:     by somebody on foot at %.1f %.1f, mode %d, act %d, heads %.1f %.1f, slow %.2f, v %.2f, stands for a car %.1f s, link %d, mate %d, stun %.1f, cool %.1f\n", n.p.x, n.p.z, n.mode, n.act, n.dir.x, n.dir.z, n.slow, len(n.v), n.lets, n.link, n.mate, n.stun, n.cool);
      }
      if (f < 0 || f >= Traffic::AG) return void(fprintf(stderr, "busride:     by %d\n", f));
      o = &traffic.ag[f];
      fprintf(stderr, "busride:     by %d %s%s at %.0f %.0f, lane %d%s, %.0f to its end, plan %d, stage %d, v %.1f, why %c, foe %d, whom %d, halt %d, wait %.0f, lat %.1f to %.1f, squeeze %.0f\n", f, VEH[o->kind].name, o->bus >= 0 ? " of a line" : "", o->p.x, o->p.z, o->plan[0], gMap.lane[o->plan[0]].link ? " link" : "", gMap.lane[o->plan[0]].len - o->s, o->plan[1], o->st, o->v, o->why ? o->why : '-', o->foe, o->whom, o->halt, o->wait, o->lat, o->latT, o->squeeze);
      if (o == &a) return;
    }
  }
  static int pick(const std::string &no, double from, int k, int &date) {
    date = gEnv.day;
    std::vector<std::pair<int, int>> o;
    for (int t = 0; t < (int)transit.trip.size(); t++)
      if (transit.way[transit.trip[t].way].no == no && transit.trip[t].t0 >= from && transit.runs(t, date)) o.push_back({transit.trip[t].t0, t});
    return k < (int)o.size() ? o[k].second : -1;
  }
  static void ride(const char *no, float hour, float minutes, int k) {
    int date;
    const int t = pick(no, hour * 3600, k, date);
    if (t < 0) return void(fprintf(stderr, "busride: none of %s\n", no));
    const auto &w = transit.way[transit.trip[t].way];
    fprintf(stderr, "busride: %s, trip %d at %s, %zu stops, %.1f km, ends %s\n", w.sign().c_str(), t, Env::clock(transit.trip[t].t0 / 3600.f).c_str(), w.stop.size(), w.len / 1000, Env::clock(transit.end(t) / 3600.f).c_str());
    gEnv.hour = (transit.trip[t].t0 - 135) / 3600.f;
    gEnv.calm = true;
    buses.tell = true;
    const TownStop *s = poleOf(w, 0);
    vec3 at = s->p + vec3{30, 40, 0};
    ::W.stream(at, {0, 0, 0}, true);
    player.toFoot(at, 0);
    traffic.last = {1e6f, 0, 0};
    game.advance(1 / 60.f, true);
    buses.around(true);
    bool begun = false;
    size_t told = 0;
    float worst = 0, sum = 0, still = 0;
    int n = 0, lost = 0, waits = 0;
    std::map<std::pair<int, int>, std::pair<float, std::string>> held;
    float stood = 0;
    struct Sum {
      std::map<std::pair<int, int>, std::pair<float, std::string>> &h;
      float &s;
      ~Sum() {
        std::vector<std::pair<float, std::string>> o;
        for (auto &q : h) o.push_back(q.second);
        std::sort(o.rbegin(), o.rend());
        fprintf(stderr, "busride: stood %.0f s other than at stops\n", s);
        for (size_t i = 0; i < o.size() && i < 10; i++) fprintf(stderr, "busride:   %4.0f s  %s\n", o[i].first, o[i].second.c_str());
      }
    } sum_{held, stood};
    const double t0 = Net::real();
    for (int f = 0; f < minutes * 3600; f++) {
      riding.slow = true;
      hero.hp = 1;
      if (!riding.on) player.toFoot(at, 0);
      game.advance(1 / 60.f, true);
      Buses::Run *q = nullptr;
      for (auto &o : buses.run)
        if (o.on)
          for (auto &h : o.stop)
            if (h.trip == t && (int)(&h - o.stop.data()) >= (int)o.next && o.stop[std::min(o.next, o.stop.size() - 1)].trip == t) q = &o;
      if (q && !begun && len(flat(traffic.ag[q->ag].p - s->p)) > 60) q->keep = true, q = nullptr, lost = 0;  // still on the trip before, or on its way here
      if (!q) {
        if (lost % 1800 == 1799) {
          const double now = Transit::now(), s = now - date * (double)Transit::DAY;
          fprintf(stderr, "busride: where is it? %s, it begins %.0f s from now, leaves %.0f s from now, active %d, driven %d, gone %d, its place %.0f m off, begun %d\n", Transit::clock(now).c_str(), Buses::begins(t) - s, transit.trip[t].t0 - s, (int)std::count(buses.active.begin(), buses.active.end(), std::make_pair(t, date)), buses.under(t, date), (int)buses.gone.count({t, date}), len(transit.place(w, transit.metres(t, s)) - vec2{hero.p.x, hero.p.z}), begun);
        }
        if (++lost == 60 * 420) return void(fprintf(stderr, "busride: %s is gone after stop %zu, at %.0f %.0f\n", no, told, at.x, at.z));
        continue;
      }
      if (!begun)
        while (told < q->stop.size() && q->stop[told].trip != t) told++;
      lost = 0, begun = true;
      q->keep = true;
      const auto &a = traffic.ag[q->ag];
      if (!riding.on) hero.p = a.p, traffic.last = a.p;  // he is taken there, but the street stays as it is
      if (!riding.on && a.car >= 0) riding.enters(*q, cars.v[a.car]), riding.way.clear();
      at = a.p + vec3{0, 40, 0};
      if (a.v < .1f && !q->here) {
        if ((still += 1 / 60.f) > 45 && (still = 0, waits++ < 40)) fprintf(stderr, "busride: %s stands since 45 s at %.1f %.1f, stage %d, lane %d%s, item %zu of %zu, ok %d, plan %d, why %c, foe %d, hold %.0f, halt %d, clear %d blocked %.0f, off %.1f\n", no, a.p.x, a.p.z, a.st, a.plan[0], gMap.lane[a.plan[0]].link ? " link" : "", q->it, q->item.size(), q->ok[q->it], a.plan[1], a.why ? a.why : '-', a.foe, a.cd[1], a.halt, q->clear, q->blocked, a.lat), chain(a), still = 0;
      } else if (a.v > 1 || q->here)
        still = 0;
      if (a.v < .3f && !q->here && !(a.halt == Traffic::H_BUS && a.haltS - a.s < 2)) {  // where the time goes
        const int nd = gMap.lane[a.plan[0]].n1;
        const bool red = gMap.node[nd].signal;
        auto &w = held[{(int)(a.p.x / 60), (int)(a.p.z / 60)}];
        w.first += 1 / 60.f, w.second = (red ? "light " : "no light ") + std::string(1, a.why ? a.why : '-') + (a.foe >= 0 && a.foe < 1000 ? fmt(" behind %s v %.1f why %c", VEH[traffic.ag[a.foe].kind].name, traffic.ag[a.foe].v, traffic.ag[a.foe].why ? traffic.ag[a.foe].why : '-') : fmt(" foe %d", a.foe)) + ", " + gMap.nameAt(a.p) + fmt(" %.0f %.0f", a.p.x, a.p.z);
        stood += 1 / 60.f;
        if (const int s_ = (int)(w.first * 60 + .5f); s_ == 80 * 60 || s_ == 200 * 60) fprintf(stderr, "busride: %d s here, stage %d, item %d, still %.0f, dares %.0f, blocked %.0f, creeps %.0f, squeeze %.0f, v %.1f\n", s_ / 60, a.st, q->item[q->it], q->still, q->dares, q->blocked, q->creep, a.squeeze, a.v), chain(a);
      }
      while (told < q->next && q->stop[told].trip == t) {
        const auto &h = q->stop[told++];
        const float late = (float)(q->clock - h.dep);
        if (!h.first) worst = std::max(worst, fabsf(late)), sum += late, n++;
        fprintf(stderr, "busride: %-4s %3zu %s%s %-44s due %s, %+4.0f s, off its place %.1f m\n", no, told, h.time ? "T" : " ", q->stop[told - 1].last ? "E" : " ", transit.stop[h.stop].name.c_str(), Env::clock((float)(fmod(h.dep, 86400) / 3600)).c_str(), late, len(flat(cars.v[std::max(0, a.car)].p - a.p)));
        if (h.last) return void(fprintf(stderr, "busride: %s ran its way, worst %.0f s, mean %+.0f s over %d stops; %.0f s of game in %.0f s\n", w.sign().c_str(), worst, sum / std::max(1, n), n, f / 60.f, Net::real() - t0));
      }
    }
    fprintf(stderr, "busride: %s time is up at stop %zu of %zu, worst %.0f s, mean %+.0f s; %.0f s\n", w.sign().c_str(), told, w.stop.size(), worst, sum / std::max(1, n), Net::real() - t0);
  }
  static inline std::function<void(View &)> aim;
  // Pictures of a ride as he takes it, by the keys: at the stop, the bus comes, on board, out by the door. name_0.ppm and on.
  static void shot(const char *name, const char *what, int w = 1600, int h = 900) {
    static int n = 0;
    static std::string was;
    if (was != name) was = name, n = 0;
    View v;
    for (int i = 0; i < 24; i++) v = game.advance(1 / 60.f, true), aim ? aim(v) : void(), i > 20 ? game.draw(v, 1 / 60.f, 0, w, h, 1) : void();
    const std::string f = fmt("%s_%d.ppm", name, n++);
    std::vector<uint8_t> px((size_t)w * h * 3);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    if (FILE *o = fopen(f.c_str(), "wb")) {
      fprintf(o, "P6 %d %d 255\n", w, h);
      for (int r = h - 1; r >= 0; r--) fwrite(&px[(size_t)r * w * 3], 1, (size_t)w * 3, o);
      fclose(o);
    }
    fprintf(stderr, "bustake: %s %s, %s, cash %ld, mode %d at %.1f %.1f\n", f.c_str(), what, Env::clock(gEnv.hour).c_str(), hero.cash, (int)hero.mode, hero.p.x, hero.p.z);
  }
  static void tap(int k) {
    game.in.hit[k] = game.in.down[k] = true;
    game.advance(1 / 60.f, true);
    game.in.hit[k] = game.in.down[k] = false;
  }
  static inline Listen ear;  // $GRIDLOCK_HEAR: the ride as a WAV file, from the open door on
  static inline bool hears = false;
  static void on() {
    game.advance(1 / 60.f, true);
    if (hears) ear.hear(1 / 60.f);
  }
  static void run(float s) {
    for (int i = 0; i < s * 60; i++) on();
  }
  // He goes from one end of the aisle to the other in a full bus, seen from above the driver: every .3 s a picture.
  static void aisle(const char *name) {
    gBusLook[riding.gen].seats = (1u << 30) - 1;
    run(8);
    const int was = mcam.mode;
    for (int i = 0; i < 24; i++) {
      Vehicle *c = Riding::car(riding.gen);
      if (!c) return void(fprintf(stderr, "busaisle: the bus is gone\n"));
      mcam.mode = 1, mcam.yaw = c->yaw() + PI;
      for (int k = 0; k < 18; k++) {
        gBusLook[riding.gen].seats = (1u << 30) - 1;
        game.in.down[K_UP] = i > 1;
        View v = game.advance(1 / 60.f, true);
        if (k < 16) continue;
        v.eye = c->at({1.7f, 2.45f, -.05f}), v.at = c->at({-1.6f, 1.0f, 0}), v.fov = 1.1f, v.live = false;
        game.draw(v, 1 / 60.f, 0, 1200, 700, 1);
      }
      std::vector<uint8_t> px(1200 * 700 * 3);
      glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
      glPixelStorei(GL_PACK_ALIGNMENT, 1);
      glReadPixels(0, 0, 1200, 700, GL_RGB, GL_UNSIGNED_BYTE, px.data());
      if (FILE *o = fopen(fmt("%s_a%02d.ppm", name, i).c_str(), "wb")) {
        fprintf(o, "P6 1200 700 255\n");
        for (int r = 699; r >= 0; r--) fwrite(&px[(size_t)r * 3600], 1, 3600, o);
        fclose(o);
      }
      fprintf(stderr, "busaisle %d: at %.2f %.2f\n", i, riding.l.x, c->local(hero.p).z);
    }
    game.in.down[K_UP] = false, mcam.mode = was;
  }
  static void take(const char *name, int code, float hour, const char *no, int stops) {
    int s = -1;
    for (int i = 0; i < (int)transit.stop.size(); i++)
      if (transit.stop[i].code == code) s = i;
    const TownStop *p = s < 0 ? nullptr : stopOf(s);
    if (!p) return void(fprintf(stderr, "bustake: no stop %d\n", code));
    gEnv.hour = hour;
    hero.cash = 40, riding.paid = -1e18;
    const vec3 at = onLand(p->p - p->n * 1.3f + p->d * 1.5f + vec3{0, .5f, 0});
    ::W.stream(at, {0, 0, 0}, true);
    player.toFoot(at, atan2f(-p->d.z, -p->d.x));
    mcam.yaw = cam.yaw = hero.yaw;
    traffic.last = {1e6f, 0, 0};
    buses.tell = true;
    run(1.5f);
    shot(name, "at the stop");
    Buses::Run *q = nullptr;
    bool seen = false;
    for (int i = 0; i < 60 * 60 * 25 && !riding.on; i++) {
      hero.hp = 1;
      game.advance(1 / 60.f, true);
      q = nullptr;
      for (auto &o : buses.run)
        if (o.on && o.to() && o.to()->stop == s && Riding::wayOf(*o.to()).no == no) q = &o;
      if (!q) continue;
      if (!seen && q->to()->m - q->m < 28) seen = true, shot(name, "it comes");
      if (q->here && q->open > .9f) {
        fprintf(stderr, "bustake: at %.0f of %.0f, agent %d car %d stage %d on %d at %.0f %.0f, %.0f m from him, late %.0f\n", q->m, q->to()->m, q->ag, traffic.ag[q->ag].car, traffic.ag[q->ag].st, traffic.ag[q->ag].on, traffic.ag[q->ag].p.x, traffic.ag[q->ag].p.z, len(traffic.ag[q->ag].p - hero.p), q->late);
        shot(name, "doors open");
        if (getenv("GRIDLOCK_HEAR") && !hears) hears = true, ear.name = "bus-" + std::to_string(code), ear.parts = 4;
        const Vehicle *c = Riding::car(*q);
        if (!c) continue;
        player.toFoot(onLand(c->at(Riding::doorAt(0) + vec3{0, .3f, .6f})), c->yaw() - PI / 2);
        run(.1f);
        fprintf(stderr, "bustake: %s\n", gDash.tip.c_str());
        tap(K_ACT);
        fprintf(stderr, "bustake: on %d mode %d cash %ld, bus %+.0f s\n", riding.on, (int)hero.mode, hero.cash, q->late);
      }
    }
    if (!riding.on) return void(fprintf(stderr, "bustake: nobody took him along\n"));
    run(2);
    shot(name, "walking in");
    if (stops < 0) return aisle(name);
    run(9);
    shot(name, "in the seat");
    mcam.yaw += PI / 2, shot(name, "out to the side");
    mcam.yaw += PI, mcam.pitch = .1f, shot(name, "across the aisle");
    mcam.mode = 1, mcam.pitch = .2f, shot(name, "from outside");
    mcam.mode = 0;
    tap(K_ENTER), run(1), shot(name, "standing"), tap(K_ENTER), run(5);
    q = riding.bus();
    const size_t goal = q ? q->next + stops : 0;
    for (int i = 0; i < 60 * 60 * 15 && riding.on; i++) {
      on();
      q = riding.bus();
      if (!q) continue;
      if (q->next >= goal && !q->bell && !q->here && q->to()->m - q->m < 160) tap(K_ACT), shot(name, "rang");
      if (q->next >= goal && q->here && q->open > .8f && !q->going && riding.door < 0) shot(name, "to the door"), tap(K_ENTER);
    }
    run(.5f);
    shot(name, "out again");
    if (hears) run(8), hears = false, ear.done();
    fprintf(stderr, "bustake: transfer until %s\n", Transit::clock(riding.paid).c_str());
  }
  static void map(const char *name, float x, float z, float hour) {
    gEnv.hour = hour;
    player.toFoot(onLand({x, 60, z}), 0);
    traffic.last = {1e6f, 0, 0};
    run(1);
    busPage.wants = true;
    game.advance(1 / 60.f, true);
    run(1);
    shot(name, "every route");
    chart.mag = chart.magTo = chart.least();
    run(.3f), shot(name, "the whole city");
    busPage.route = 0, run(.2f), shot(name, "one route");
    chart.mag = chart.magTo = 1.4f, chart.look = {-50, -100}, busPage.route = -1, busPage.stop = -1;
    run(.3f);
    for (int i = 0; i < (int)transit.stop.size(); i++)
      if (transit.stop[i].code == 1501) busPage.stop = i;
    shot(name, "a stop");
    const double t0 = Net::real();
    busPage.seek({6200, -2170}, "ARGYLE MALL");
    fprintf(stderr, "busmap: %zu ways found in %.0f ms\n", busPage.plan.size(), (Net::real() - t0) * 1000);
    for (auto &p : busPage.plan) {
      fprintf(stderr, "busmap: %s to %s:", Transit::clock(p.dep).c_str(), Transit::clock(p.arr).c_str());
      for (auto &l : p.leg)
        if (l.ride) fprintf(stderr, " [%s %s #%d to #%d %s]", BusPage::line(l).c_str(), Transit::clock(l.dep).c_str(), transit.stop[l.from].code, transit.stop[l.to].code, Transit::clock(l.arr).c_str());
        else fprintf(stderr, " walk %.0f min", (l.arr - l.dep) / 60);
      fprintf(stderr, "\n");
    }
    chart.mag = chart.magTo = .12f, chart.look = {3000, -1000};
    run(.3f), shot(name, "a trip");
    if (!busPage.plan.empty()) busPage.take(busPage.plan[0]);
    game.mode = Game::PLAY;
    run(1);
    fprintf(stderr, "busmap: %s\n", busPage.now_().c_str());
    gKeys.retry = true;
    run(.5f), shot(name, "the phone");
  }
  // The keys at a stop with a shop door behind it, a bus that is stolen, one that is knocked, and the driver's shift.
  static void rest(float hour) {
    gEnv.hour = hour;
    int doors = 0, phone = 0, box = 0, card = 0, tried = 0;
    for (auto &s : townStops()) {
      if (s.road < 0 || doors >= 12) continue;
      bool any = false;
      for (auto &q : gTown.poi) any |= len(q.p - vec2{s.p.x, s.p.z}) < 25;
      if (!any || ++tried > 400) continue;
      player.toFoot(onLand(s.p + s.n * -1.3f + vec3{0, .5f, 0}), 0);
      traffic.last = {1e6f, 0, 0};
      ::W.stream(hero.p, {0, 0, 0}, true);
      run(.3f);
      const Shopping::Door *d = nullptr;
      for (auto &q : shopping.door)
        if (q.sells && len(flat(q.p - s.p)) < 9) d = &q;
      if (!d) continue;
      doors++;
      const std::string name = gTown.text(d->name);
      run(1.5f), tap(K_ACT), run(.1f);
      const bool a = riding.open;
      riding.open = false;
      player.toFoot(onLand(d->p + vec3{0, .5f, 0}), 0);
      run(1);
      const bool his = Keys::spoken(Keys::STOP);
      hero.cash = 200, karma.box = false;
      tap(K_T), run(.2f);
      phone += gigs.phone(), box += karma.box, card += a;
      fprintf(stderr, "busrest: #%d and %s, %.1f m: E at the pole %s; at the door the keys are %s, T: %s; %s\n", transit.stop[s.of].code, name.c_str(), len(flat(d->p - s.p)), a ? "opens the list" : "does something else", his ? "the shop's" : "free", karma.box ? "the box" : gigs.phone() ? "the phone" : "nothing", gDash.tip.c_str());
      gigs.row.clear();
    }
    for (int k = 0; k < 2; k++) {  // stolen, knocked
      gEnv.hour = hour;
      gigs.row.clear(), riding.drop();
      player.toFoot(onLand({-52, 60, -185}), 0);
      traffic.last = {1e6f, 0, 0};
      Buses::Run *q = nullptr;
      Vehicle *c = nullptr;
      for (int i = 0; i < 60 * 400 && !c; i++) {
        hero.hp = 1;
        game.advance(1 / 60.f, true);
        for (auto &o : buses.run)
          if (o.on && !c && o.here && o.open > .9f && Riding::car(o) && len(traffic.ag[o.ag].p - hero.p) < 90 && gBusLook[o.gen].seats) c = Riding::car(o), q = &o;
      }
      if (!c) {
        fprintf(stderr, "busrest: no bus\n");
        continue;
      }
      const uint32_t gen = c->gen;
      const auto state = [&](const char *w) {
        int seats = 0, out = 0;
        for (uint32_t b = gBusLook[gen].seats; b; b &= b - 1) seats++;
        for (auto &g : riding.crowd)
          if (g.gen == gen || !g.gen)
            for (auto &p : g.who) out += p.on;
        fprintf(stderr, "busrest: %s: driver %d, at %.0f %.0f, %.1f m/s, sign %s, %d seated, %d on foot beside it, doors %.1f, riding %d mode %d\n", w, c->driver, c->p.x, c->p.z, len(c->v), gBusLook[gen].to.c_str(), seats, out, gBusLook[gen].door[0], riding.on, (int)hero.mode);
      };
      if (k == 0) {
        state("before the theft");
        player.toFoot(onLand(c->at({c->s().half.x - 1.5f, .3f, -c->s().half.z - .9f})), c->yaw() + PI / 2);
        mcam.yaw = hero.yaw;
        traffic.last = hero.p;
        for (int i = 0; i < 40 && hero.mode == PM_FOOT; i++) run(.3f), tap(K_ENTER);
        fprintf(stderr, "busrest: F: mode %d, near %d, his %d, %.1f m\n", (int)hero.mode, player.nearVeh, c->id, len(c->p - hero.p));
        for (int i = 0; i < 5; i++) run(2), state("stolen");
        player.toFoot(c->p + vec3{0, 0, 9}, 0);
      } else {
        riding.enters(*q, *c), run(9);
        state("on board");
        c->mode = VM_SIM, c->v += c->right() * 3.f;
        for (int i = 0; i < 5; i++) run(3), state("knocked");
      }
    }
    riding.drop();
    if (const TownStop *s = stopOf(0); s)
      for (auto &t : townStops())
        if (t.of >= 0 && transit.stop[t.of].code == 1501) {
          vec3 d;
          float at = 0;
          const int l = gMap.nearest(t.p, &at, t.d);
          const vec3 p = gMap.at(l, std::max(8.f, at - 40), &d);
          ::W.stream(p, {0, 0, 0}, true);
          const int i = cars.spawn(VK_BUS, onLand(p + vec3{0, 1, 0}) + vec3{0, .3f, 0}, atan2f(d.z, d.x));
          player.enter(i);
          run(1.5f), tap(K_ACT), run(.5f);
          auto &b = missions.bus;
          fprintf(stderr, "busrest: shift %d: %s, trip %d, %zu to choose from, %zu stops, now %s\n", missions.cur, b.name.c_str(), b.trip, b.near.size(), b.stops.size(), Transit::clock(Transit::now()).c_str());
          for (int n = 0; n < 6 && missions.cur == Missions::BUS; n++) {
            Vehicle &v = cars.v[hero.veh];
            const vec3 d = missions.mark[1], p = missions.mark[0] - d * v.s().door.x;
            const std::string name = b.stops[b.stop].name;
            const TownStop *q = nullptr;
            for (auto &t : townStops())
              if (t.of >= 0 && transit.stop[t.of].name == name && (!q || len(flat(t.p - missions.mark[0])) < len(flat(q->p - missions.mark[0])))) q = &t;
            ::W.stream(p, {0, 0, 0}, true);
            v.q = qaxis({0, 1, 0}, -atan2f(d.z, d.x)), v.p = onLand(p + vec3{0, 1.5f, 0}) + vec3{0, .8f, 0}, v.v = v.w = {0, 0, 0};
            const double due = b.stops[b.stop].dep;
            const int was = b.served;
            const float off = q ? len(flat(q->p - missions.mark[0])) : -1;
            run(8);
            fprintf(stderr, "busrest:   %s, pole %.1f m from the mark, due %s, now %s, served %d, aboard %d, seats %x, cash %ld\n", name.c_str(), off, Transit::clock(due).c_str(), Transit::clock(Transit::now()).c_str(), b.served - was, b.aboard, gBusLook[v.gen].seats, hero.cash);
          }
          return;
        }
  }
  // Buses about a place, every ten seconds, from the pavement there.
  static void watch(float x, float z, float hour, float minutes) {
    gEnv.hour = hour;
    player.toFoot(onLand({x, 60, z}), 0);
    traffic.last = {1e6f, 0, 0};
    for (int i = 0; i < minutes * 3600; i++) {
      hero.hp = 1;
      game.advance(1 / 60.f, true);
      if (i % 600) continue;
      for (auto &q : buses.run)
        if (const auto &a = traffic.ag[q.ag == -1 ? 0 : q.ag]; q.on && a.v < 1 && len(a.p - hero.p) < 60 && q.to()) {
          fprintf(stderr, "buswatch: %d s, %s, %s, next %s %s in %.0f m, here %d for %.0f s, leaves in %.0f s, stage %d, still %.0f, creeps %.0f, late %.0f\n", i / 60, Transit::clock(Transit::now()).c_str(), Riding::wayOf(*q.to()).sign().c_str(), transit.stop[q.to()->stop].name.c_str(), q.to()->first ? "(first)" : q.to()->time ? "(time)" : "", q.to()->m - q.m, q.here, q.dwell, q.to()->dep - q.clock, a.st, q.still, q.creep, q.late);
          if (!q.here) chain(a);
        }
    }
  }
  // Does the clock keep up when it goes slowly? 100 seconds of life, tick by tick.
  static void clock() {
    const float h0 = gEnv.hour;
    for (float h : {0.f, 8.f, 12.f, 16.f, 20.f, 23.9f})
      for (float pace : {1.f, .6f, .35f}) {
        const int day = gEnv.day;
        gEnv.hour = h, gEnv.calm = true, gEnv.pace = pace;
        for (int i = 0; i < 100 / DT; i++) gEnv.pass(gEnv.rate() * DT);
        fprintf(stderr, "busclock: from %4.1f h at %.2f: %6.1f s, wanted %5.1f\n", h, pace, (gEnv.hour - h + 24 * (gEnv.day - day)) * 3600, 100 * pace);
        gEnv.day = day;
      }
    gEnv.hour = h0, gEnv.calm = false, gEnv.pace = 1;
  }
  // Whatever can end a ride: he must be on his feet afterwards, on the ground and himself.
  static void ends(float hour) {
    static const char *WHAT[] = {"front door", "rear door", "ahead three stops", "dies", "arrested", "bus wrecked", "bus burns", "saved", "game put away", "loaded", "blown off", "bus gone"};
    for (int k = 0; k < 12; k++) {
      gEnv.hour = hour;
      hero.dead = hero.busted = false, hero.hp = 1, hero.heat = 0, hero.cash = 40;
      game.mode = Game::PLAY;
      riding.drop();
      player.toFoot(onLand({-52, 60, -185}), 0);
      traffic.last = {1e6f, 0, 0};
      const SaveData before = saves.take();
      Buses::Run *q = nullptr;
      for (int i = 0; i < 60 * 200 && !riding.on; i++) {
        hero.hp = 1;
        game.advance(1 / 60.f, true);
        for (auto &o : buses.run)
          if (o.on && !riding.on && o.to() && !o.to()->last && Riding::car(o) && len(traffic.ag[o.ag].p - hero.p) < 90) riding.enters(o, *Riding::car(o)), q = &o;
      }
      if (!riding.on || !q) {
        fprintf(stderr, "busends: no bus\n");
        continue;
      }
      run(13);
      q = riding.bus();
      if (!q) continue;
      Vehicle *c = Riding::car(*q);
      if (k < 2) {
        for (int i = 0; i < 60 * 240 && riding.on; i++) {
          game.advance(1 / 60.f, true);
          if (!riding.on || !(q = riding.bus())) break;
          if (riding.does != Riding::WALK && q->here && q->open > .8f && !q->going) {
            const int near = fabsf(riding.l.x - Riding::doorAt(0).x) < fabsf(riding.l.x - Riding::doorAt(1).x) ? 0 : 1;
            tap(near == k ? K_ACT : K_ENTER);
          } else if (!q->bell && !q->here && riding.does != Riding::WALK) tap(K_ACT);
        }
      } else if (k == 2) {
        while (riding.on && riding.does == Riding::WALK) run(.1f);
        tap(K_T), run(.2f), tap(K_NAVD), tap(K_NAVD), run(.2f), tap(K_ACT), run(4);
      } else if (k == 3) hero.hurt(9), run(.5f);
      else if (k == 4) hero.busted = true, hero.deadT = 0, run(.5f);
      else if (k == 5) c->wrecked = true;
      else if (k == 6) c->fireT = 5;
      else if (k == 7) {
        SaveData d;
        const bool ok = Saves::parse(Saves::text(saves.take()), d);
        fprintf(stderr, "busends: saved %d at %.0f %.0f, mode %d\n", ok, hero.p.x, hero.p.z, (int)hero.mode);
        game.load(d, false);
      } else if (k == 8) riding.drop();
      else if (k == 9) game.load(before, false);
      else if (k == 10) c->v = {0, 12, 0}, c->w = {5, 0, 0}, c->mode = VM_SIM;
      else if (k == 11) buses.leave(*q, traffic.ag[q->ag]);
      run(3);
      const float g = ::W.ground(hero.p.x, hero.p.z, hero.p.y + 1).y;
      float at_ = 0;
      if (const int ln = gMap.nearest(hero.p, &at_, {0, 0, 0}, false, 30); ln >= 0) {
        vec3 d;
        const vec3 e = flat(hero.p - gMap.at(ln, at_, &d));
        const float off = dot(e, vec3{-d.z, 0, d.x}), hw = gMap.road[gMap.lane[ln].road].hw;
        fprintf(stderr, "busends:   %.1f m from the middle of the nearest lane, kerbs at %.1f and %.1f: %s\n", off, hw - gMap.aside(ln, at_), -hw - gMap.aside(ln, at_), off < hw - gMap.aside(ln, at_) && off > -hw - gMap.aside(ln, at_) ? "ON THE ROAD" : "off the road");
      }
      fprintf(stderr, "busends: %s: on %d mode %d dead %d busted %d hp %.2f at %.1f %.1f, %.2f over the ground, ride %u, keep %d, calm %d, page %d\n", WHAT[k], riding.on, (int)hero.mode, hero.dead, hero.busted, hero.hp, hero.p.x, hero.p.z, hero.p.y - g, gRideGen, (int)std::count_if(buses.run.begin(), buses.run.end(), [](const Buses::Run &r) { return r.on && r.keep; }), gEnv.calm, (int)game.mode);
      run(9);
      fprintf(stderr, "busends:   later: mode %d dead %d busted %d at %.0f %.0f\n", (int)hero.mode, hero.dead, hero.busted, hero.p.x, hero.p.z);
    }
  }
  // ---- on foot, by the keys ----
  static void stand(const TownStop &s) {
    const vec3 at = onLand(s.p - s.n * 1.3f + s.d * 1.5f + vec3{0, .5f, 0});
    ::W.stream(at, {0, 0, 0}, true);
    gigs.row.clear(), riding.end();
    hero.cash = 200;
    player.toFoot(at, atan2f(-s.d.z, -s.d.x));
    traffic.last = {1e6f, 0, 0};
    run(1);
  }
  // From where he is to the front door of that bus on his own feet, and E. How long it took, or -1.
  static float walkTo(uint32_t gen) {
    const vec3 from = hero.p;
    float t = 0, off = -1;
    std::string how;
    for (; t < 40 && !riding.on; t += 1 / 60.f) {
      const Vehicle *c = Riding::car(gen);
      const Buses::Run *q = nullptr;
      for (auto &o : buses.run)
        if (o.on && o.gen == gen) q = &o;
      if (!c || !q || !q->here || q->going) {
        how = "its doors shut";
        break;
      }
      const vec3 e = flat(c->at(Riding::doorAt(0) + vec3{0, 0, .7f}) - hero.p);
      if (off < 0) off = len(e);
      mcam.yaw = cam.yaw = atan2f(e.z, e.x);
      game.in.down[K_UP] = len(e) > .5f;
      if (gDash.tip.rfind("E: get on", 0) == 0 && gDash.tipT > 0 && len(e) < 1.5f) game.in.down[K_UP] = false, how = gDash.tip, tap(K_ACT);
      else game.advance(1 / 60.f, true);
      hero.hp = 1;
    }
    game.in.down[K_UP] = false;
    fprintf(stderr, "bushop:   the door was %.1f m from him, %s after %.1f s (%s), he is at %.1f m from where he began\n", off, riding.on ? "ON BOARD" : "not on board", t, how.c_str(), len(flat(hero.p - from)));
    return riding.on ? t : -1;
  }
  static int poleOfTrip(int t, int k) { return transit.way[transit.trip[t].way].stop[k].pole; }
  static void hop(const std::string &what, float hour, const char *no, const char *at_ = "") {
    gEnv.hour = hour, hero.hp = 1;
    if (what == "first" || what == "first40") {
      int date, t = -1;
      for (int k = 0; t < 0 || transit.stop[transit.way[transit.trip[t].way].stop[0].stop].name.find(at_) == std::string::npos; k++)
        if ((t = pick(no, hour * 3600, k, date)) < 0) return void(fprintf(stderr, "bushop: no %s from %s\n", no, at_));
      buses.tell = true;
      const TownStop *s = poleOf(transit.way[transit.trip[t].way], 0);
      gEnv.hour = (transit.trip[t].t0 - (what == "first" ? 100 : 40)) / 3600.f;
      stand(*s);
      for (int i = 0; i < 60 * 600; i++) {
        game.advance(1 / 60.f, true), hero.hp = 1;
        if (i % 1200 == 0)
          for (auto &q : buses.run)
            if (const auto &b = traffic.ag[std::max(0, q.ag)]; q.on && q.to() && q.late > 200)
              fprintf(stderr, "bushop:     LATE %s trip %d stop %zu in %.2f m, stage %d v %.2f acc %.2f here %d open %.1f dwell %.0f held %.1f serve %d still %.0f blocked %.0f age %.0f foe %d late %.0f at %.0f %.0f\n", Riding::wayOf(*q.to()).no.c_str(), q.to()->trip, q.next, q.to()->m - q.m, b.st, b.v, b.acc, q.here, q.open, q.dwell, q.held, q.serve, q.still, q.blocked, b.age, b.foe, q.late, b.p.x, b.p.z);
        for (auto &q : buses.run) {
          if (q.on && q.trip >= 0 && q.to() && i % 300 == 0 && len(traffic.ag[q.ag].p - hero.p) < 200 && Riding::wayOf(*q.to()).no == no)
            fprintf(stderr, "bushop:     %s, trip %d stop %zu in %.0f m, %.0f m from him, v %.1f, here %d for %.0f, open %.1f, going %d, serve %d, car %d, still %.0f, foe %d, halt %d\n", Transit::clock(Transit::now()).c_str(), q.to()->trip, q.next, q.to()->m - q.m, len(traffic.ag[q.ag].p - hero.p), traffic.ag[q.ag].v, q.here, q.dwell, q.open, q.going, q.serve, traffic.ag[q.ag].car, q.still, traffic.ag[q.ag].foe, traffic.ag[q.ag].halt);
          if (q.on && q.here && q.open > .6f && !q.going && q.to() && !q.to()->last && q.to()->first && Riding::wayOf(*q.to()).no == no && Riding::car(q)) {
            const vec3 d = Riding::car(q)->at(Riding::doorAt(0));
            fprintf(stderr, "bushop: first stop of the %s, #%d %s: the door is %.1f m from the pole, due %s, now %s\n", no, transit.stop[q.to()->stop].code, transit.stop[q.to()->stop].name.c_str(), len(flat(d - s->p)), Transit::clock(q.to()->dep).c_str(), Transit::clock(Transit::now()).c_str());
            walkTo(q.gen), run(12);
            fprintf(stderr, "bushop:   12 s later on %d, does %d\n", riding.on, (int)riding.does);
            return riding.end(), player.toFoot(hero.p, 0);
          }
        }
      }
      fprintf(stderr, "bushop: no %s came to its first stop, trip %d of %s, now %s, pole at %.0f %.0f\n", no, t, Transit::clock(transit.trip[t].t0).c_str(), Transit::clock(Transit::now()).c_str(), s->p.x, s->p.z);
      for (auto &q : buses.run)
        if (q.on && q.to()) fprintf(stderr, "bushop:   %s trip %d, stop %zu of %zu first %d in %.0f m, here %d, late %.0f, %.0f m from him, still %.0f blocked %.0f stage %d v %.1f car %d\n", Riding::wayOf(*q.to()).no.c_str(), q.to()->trip, q.next, q.stop.size(), q.to()->first, q.to()->m - q.m, q.here, q.late, len(traffic.ag[q.ag].p - hero.p), q.still, q.blocked, traffic.ag[q.ag].st, traffic.ag[q.ag].v, traffic.ag[q.ag].car);
      return;
    }
    // the busiest poles of that hour
    std::map<int, int> n;
    for (int t = 0; t < (int)transit.trip.size(); t++)
      if (transit.runs(t, gEnv.day))
        for (size_t k = 1; k + 1 < transit.way[transit.trip[t].way].stop.size(); k++)
          if (const int w = transit.when(t, (int)k); w > hour * 3600 && w < hour * 3600 + 1500 && !transit.way[transit.trip[t].way].stop[k].skip) n[poleOfTrip(t, (int)k)]++;
    std::vector<std::pair<int, int>> l;
    for (auto &q : n) l.push_back({-q.second, q.first});
    std::sort(l.begin(), l.end());
    int done = 0;
    for (size_t j = 0; j < l.size() && j < 12 && done < 3; j++) {
      const TownStop *s = nullptr;
      for (auto &q : townStops())
        if (q.id == l[j].second) s = &q;
      if (!s || s->road < 0) continue;
      gEnv.hour = hour;
      stand(*s);
      if (what == "queue") {
        bool ok = false;
        for (int i = 0; i < 60 * 500 && !ok; i++) {
          game.advance(1 / 60.f, true), hero.hp = 1;
          for (auto &q : buses.run)
            if (q.on && q.here && q.to() && Buses::poleId(*q.to()) == s->id && Riding::car(q)) {
              const float d = len(flat(Riding::car(q)->at(Riding::doorAt(0)) - s->p));
              if (d < 9) q.held = 1;  // the first one stays until there is a second
              else if (q.open > .6f && !q.going && !q.to()->last) {
                fprintf(stderr, "bushop: queue at #%d %s, the %s opens %.1f m from the pole\n", transit.stop[s->of].code, transit.stop[s->of].name.c_str(), Riding::wayOf(*q.to()).no.c_str(), d);
                run(1), walkTo(q.gen), ok = true, done++;
                break;
              }
            }
        }
        if (!ok) fprintf(stderr, "bushop: no queue at #%d\n", transit.stop[s->of].code);
        riding.end(), player.toFoot(hero.p, 0);
        continue;
      }
      // a bus on its way to him that stops before: held there until it is 100 s late
      int trip = -1, date = 0;
      double due = 0;
      for (int i = 0; i < 60 * 900 && trip < 0; i++) {
        game.advance(1 / 60.f, true), hero.hp = 1;
        for (auto &q : buses.run) {
          if (!q.on || !q.here || !q.to() || trip >= 0) continue;
          for (size_t k = q.next + 1; k < q.stop.size() && k < q.next + 4; k++)
            if (q.stop[k].trip == q.to()->trip && !q.stop[k].last && Buses::poleId(q.stop[k]) == s->id) {
              trip = q.stop[k].trip, date = q.date, due = q.stop[k].dep;
              for (int m = 0; m < 60 * 400 && q.on && q.here && q.late < 105; m++) q.held = 2, game.advance(1 / 60.f, true), hero.hp = 1;
              fprintf(stderr, "bushop: %s: the %s of %s is %.0f s late, now %s, at #%d %s\n", what.c_str(), transit.way[transit.trip[trip].way].no.c_str(), Transit::clock(due).c_str(), q.late, Transit::clock(Transit::now()).c_str(), transit.stop[s->of].code, transit.stop[s->of].name.c_str());
              break;
            }
        }
      }
      if (trip < 0) continue;
      done++;
      run(1.5f), tap(K_ACT), run(.1f);
      if (!riding.open) fprintf(stderr, "bushop:   E opens no list, the keys are a shop's %d\n", Keys::spoken(Keys::STOP));
      size_t at = 0;
      for (size_t i = 0; i < riding.come.size(); i++)
        if (riding.come[i].trip == trip) at = i;
      if (what == "skip") {  // the next one of the list that a skip leads to
        while (at + 1 < riding.come.size() && riding.come[at].date * (double)Transit::DAY + transit.when(riding.come[at].trip, riding.come[at].k) - 40 < Transit::now() + 30) at++;
      }
      if (riding.come.empty()) continue;
      const Transit::Come c = riding.come[at];
      for (size_t i = 0; i < at; i++) tap(K_NAVD);
      const std::string t0 = Transit::clock(Transit::now());
      gDash.tip.clear();
      tap(K_ACT), run(3);
      fprintf(stderr, "bushop:   he chose the %s of %s (list said %s): %s to %s, hint: %s\n", transit.way[transit.trip[c.trip].way].no.c_str(), Transit::clock(c.date * (double)Transit::DAY + transit.when(c.trip, c.k)).c_str(), Transit::clock(c.t).c_str(), t0.c_str(), Transit::clock(Transit::now()).c_str(), gDash.tip.c_str());
      bool got = false;
      for (int i = 0; i < 60 * 400 && !got; i++) {
        game.advance(1 / 60.f, true), hero.hp = 1;
        for (auto &q : buses.run)
          if (q.on && q.here && q.open > .6f && !q.going && q.to() && q.to()->trip == c.trip && Buses::poleId(*q.to()) == s->id && Riding::car(q) && !got) {
            fprintf(stderr, "bushop:   it is here after %d s, %.0f s late\n", i / 60, q.late);
            got = true, walkTo(q.gen);
          }
      }
      if (!got) fprintf(stderr, "bushop:   IT NEVER CAME\n");
      riding.end(), player.toFoot(hero.p, 0);
    }
  }
  static void job(float hour) {
    gEnv.hour = hour;
    for (auto &t : townStops()) {
      if (t.of < 0 || transit.stop[t.of].code != 1501) continue;
      vec3 d;
      float at = 0;
      const int l = gMap.nearest(t.p, &at, t.d);
      const vec3 p = gMap.at(l, std::max(8.f, at - 40), &d);
      ::W.stream(p, {0, 0, 0}, true);
      const int i = cars.spawn(VK_BUS, onLand(p + vec3{0, 1, 0}) + vec3{0, .3f, 0}, atan2f(d.z, d.x));
      player.enter(i);
      run(3);
      const uint32_t gen = cars.v[i].gen;
      gDash.line.clear();
      tap(K_ACT), run(.2f);
      auto &b = missions.bus;
      std::string said;
      for (auto &q : gDash.line) said += q.who + ": " + q.text + " / ";
      const auto on = [] { int n = 0; for (auto &q : buses.run) n += q.on; return n; };
      const size_t gone = buses.gone.size();
      const int before = on();
      fprintf(stderr, "busjob: %s, %s: job %d, %s, trip %d of day %+d, %zu to choose from; said: %s\n", Env::date(gEnv.day).c_str(), Transit::clock(Transit::now()).c_str(), missions.cur, b.name.c_str(), b.trip, b.date - gEnv.day, b.near.size(), said.c_str());
      if (missions.cur != Missions::BUS) {
        run(3), gDash.line.clear(), tap(K_ACT), run(.2f);
        return void(fprintf(stderr, "busjob:   E again: job %d, %s\n", missions.cur, gDash.line.empty() ? "nothing said" : gDash.line[0].text.c_str()));
      }
      for (int k = 0; k < 6; k++) run(.9f), tap(K_T), fprintf(stderr, "busjob:   T: %s\n", b.name.c_str());
      fprintf(stderr, "busjob:   after six T: %zu trips gone (%zu before), %d buses about (%d)\n", buses.gone.size(), gone, on(), before);
      for (int n = 0; n < 2 && missions.cur == Missions::BUS; n++) {
        Vehicle &v = cars.v[hero.veh];
        const vec3 d = missions.mark[1], p = missions.mark[0] - d * v.s().door.x;
        ::W.stream(p, {0, 0, 0}, true);
        v.q = qaxis({0, 1, 0}, -atan2f(d.z, d.x)), v.p = onLand(p + vec3{0, 1.5f, 0}) + vec3{0, .8f, 0}, v.v = v.w = {0, 0, 0};
        const std::string name = b.stops[b.stop].name;
        const double due = b.stops[b.stop].dep;
        run(8);
        fprintf(stderr, "busjob:   %s, due %s, now %s, served %d, %zu gone, his trip among them %d\n", name.c_str(), Transit::clock(due).c_str(), Transit::clock(Transit::now()).c_str(), b.served, buses.gone.size(), (int)buses.gone.count({b.trip, b.date}));
      }
      run(1), tap(K_ACT), run(1);
      fprintf(stderr, "busjob:   shift over: job %d, sign '%s'\n", missions.cur, gBusLook[gen].to.c_str());
      run(130);
      const auto o = gBusLook.find(gen);
      return void(fprintf(stderr, "busjob:   130 s later: sign '%s'\n", o == gBusLook.end() ? "A RANDOM ONE" : o->second.to.c_str()));
    }
  }
  static void forget(float hour) {
    gEnv.hour = hour;
    player.toFoot(onLand({-52, 60, -185}), 0);
    traffic.last = {1e6f, 0, 0};
    run(1);
    busPage.seek({6200, -2170}, "ARGYLE MALL");
    if (busPage.plan.empty()) return void(fprintf(stderr, "busforget: no plan\n"));
    busPage.take(busPage.plan[0]);
    const vec3 from = hero.p;
    run(1);
    fprintf(stderr, "busforget: %s, calm %d\n", busPage.now_().c_str(), gEnv.calm);
    float near = 1e9f, yaw = 0, best = -1;
    for (int k = 0; k < 16; k++) {  // away from the stop, where there is room
      const vec3 d = yawDir(k * TAU / 16);
      const vec2 to = busPage.go.leg[0].q;
      const float room = std::min(260.f, ::W.ray(hero.p + vec3{0, 1.2f, 0}, d, 260)) - 80 * dot(norm(vec2{to.x - hero.p.x, to.y - hero.p.z}), vec2{d.x, d.z});
      if (room > best) best = room, yaw = k * TAU / 16;
    }
    vec3 was = hero.p;
    for (int i = 0; i < 60 * 400 && busPage.follows; i++) {
      const vec2 to = busPage.go.leg[busPage.step].q;
      const float d = len(vec2{hero.p.x, hero.p.z} - to);
      near = std::min(near, d);
      mcam.yaw = cam.yaw = yaw, game.in.down[K_UP] = game.in.down[K_MANUAL] = true;
      game.advance(1 / 60.f, true), hero.hp = 1;
      if (i % 90 == 89) {
        if (len(flat(hero.p - was)) < 2) yaw += 1.1f;  // round whatever stands there
        was = hero.p;
      }
      if (i % 900 == 0) fprintf(stderr, "busforget:   %d s: %.0f m from the stop, nearest %.0f, step %zu, calm %d, %s\n", i / 60, d, near, busPage.step, gEnv.calm, Transit::clock(Transit::now()).c_str());
    }
    game.in.down[K_UP] = game.in.down[K_MANUAL] = false;
    fprintf(stderr, "busforget: follows %d, he went %.0f m, nearest was %.0f, hint: %s\n", busPage.follows, len(flat(hero.p - from)), near, gDash.tip.c_str());
    run(25);
    const double t = Transit::now();
    run(10);
    fprintf(stderr, "busforget: later calm %d, 10 s of life are %.0f s of clock\n", gEnv.calm, Transit::now() - t);
  }
  // One trip planned on the map, by the keys: 0 as told, 1 he sleeps past his stop, 2 he gets off early on purpose, 3 he starts at the far end of the bus and reads the list. Long walks are cut short, after the first steps.
  static void trip(const char *name, float hour, vec2 from, vec2 to, int how) {
    const bool pics = *name != '-';
    const auto shoot = [&](const char *w) { if (pics) shot(name, w); };
    gEnv.hour = hour, hero.cash = 60, riding.paid = -1e18, buses.tell = true;
    ::W.stream(onLand({from.x, 60, from.y}), {0, 0, 0}, true);
    player.toFoot(Player::freeNear(onLand({from.x, 60, from.y}), 60), 0);
    traffic.last = {1e6f, 0, 0};
    run(1);
    tap(K_METHOD), run(.3f);
    if (!busPage.on) tap(K_T);
    run(.3f);
    chart.mag = chart.magTo = 1, chart.look = to, chart.cur = {ink.W * .5f, ink.H * .5f};
    busPage.press(chart.view(), chart.cur);
    if (busPage.plan.empty()) return void(fprintf(stderr, "bustrip %s: no plan\n", name));
    run(1.5f), shoot("the plan");
    for (auto &l : busPage.plan[busPage.at].leg)
      if (l.ride) fprintf(stderr, "bustrip %s: %s %s #%d to #%d %s\n", name, BusPage::line(l).c_str(), Transit::clock(l.dep).c_str(), transit.stop[l.from].code, transit.stop[l.to].code, Transit::clock(l.arr).c_str());
      else fprintf(stderr, "bustrip %s: walk %.0f m\n", name, len(l.p - l.q));
    busPage.take(busPage.plan[busPage.at]), busPage.on = false;
    tap(K_METHOD), run(.2f);
    game.mode = Game::PLAY;
    std::string tip, at, big;
    float side = 0, stuck = 0, off = 0, rideT = 0;
    vec3 was = hero.p;
    size_t begun = 0;
    bool rode = false, listed = false, early = false, slept = false, stoodThere = false, doors = false;
    for (int i = 0; i < 60 * 60 * 60 && busPage.follows; i++) {
      hero.hp = 1, hero.heat = 0;
      if (i % 1800 == 0 && !riding.on && buses.mine.to >= 0) {
        fprintf(stderr, "bustrip %s:   he %.1f m from the pole, stop %d, waiting %d\n", name, len(flat(buses.mine.pole - hero.p)), riding.stop, buses.waiting);
        for (auto &q : buses.run)
          for (size_t k = 0; q.on && k < q.stop.size(); k++)
            if (q.stop[k].trip == buses.mine.trip && q.stop[k].k == buses.mine.a) {
              const auto &a = traffic.ag[q.ag];
              fprintf(stderr, "bustrip %s:   his bus at %.0f %.0f, %.0f m to go, %zu of %zu, late %.0f, v %.1f why %c still %.0f here %d on trip %d, st %d halt %d %.1f lane %d of %d, foe %d whom %d, lat %.1f, he %.1f %.1f ahead of its nose\n", name, a.p.x, a.p.z, q.stop[k].m - q.m, q.next, k, q.late, a.v, a.why ? a.why : '-', q.still, q.here, q.to() && q.to()->trip == buses.mine.trip, a.st, a.halt, a.haltS - a.s, a.haltLane, a.plan[0], a.foe, a.whom, a.lat, dot(hero.p - a.F, a.dir), dot(hero.p - a.F, vec3{-a.dir.z, 0, a.dir.x}));
            }
      }
      const std::string t = gDash.tipT > 0 ? gDash.tip : "", n = busPage.now_().substr(0, 5);
      if (t != tip || n != at) fprintf(stderr, "bustrip %s: %s step %zu %-14s | %s\n", name, Transit::clock(Transit::now()).c_str(), busPage.step, n.c_str(), t.c_str()), tip = t, at = n;
      const auto has = [&](const char *w) { return gDash.tipT > 0 && gDash.tip.find(w) != std::string::npos; };
      const bool idle = i % 30 == 0 && !places.busy();
      game.in.down[K_UP] = false;
      if (riding.on) {
        rideT += 1 / 60.f, off = 0;
        if (!rode) rode = true, rideT = 0, begun = riding.bus() ? riding.bus()->next : 0;
        const Buses::Run *q = riding.bus();
        if (rideT > 12 && !listed && riding.door < 0) {
          listed = true, shoot("on board"), tap(K_T), run(.4f), shoot("the list"), tap(K_T), run(.2f);
          continue;
        }
        if (idle && q && rideT > 12 && riding.door < 0) {
          const bool his = q->to() && q->to()->stop == buses.mine.to;
          slept |= has("You missed");
          if (how == 1 && !slept) {}
          else if (how == 2 && !early) {
            if (q->next > begun + 1 && !his) {
              if (gRideOut) early = true, tap(K_ACT);
              else if (!q->bell && !q->here) tap(K_ACT);
            }
          } else if (has("ring the bell")) shoot("the bell"), tap(K_ACT);
          else if (has("Your stop.") || (slept && gRideOut)) shoot("his stop"), tap(K_ACT);
        }
        on();
        continue;
      }
      if (rode) rode = slept = false, listed = true, fprintf(stderr, "bustrip %s: off the bus at %.0f %.0f, follows %d, %s\n", name, hero.p.x, hero.p.z, busPage.follows, busPage.now_().c_str());
      off += 1 / 60.f;
      const auto &l = busPage.go.leg[std::min(busPage.step, busPage.go.leg.size() - 1)];
      if (l.ride) {
        if (!stoodThere && has("bus")) stoodThere = true, shoot("at the pole");
        if (idle && has("skip the wait")) tap(K_ACT), run(2);
        else if (idle && has("E: get on")) {
          if (has("front door") && !doors) {
            doors = true, shoot("the bus is there");
            for (int d : {1, 0}) {
              aim = [d](View &v) {
                for (auto &q : buses.run)
                  if (const Vehicle *c = q.on && q.here && buses.serves(q) ? Riding::car(q) : nullptr) v.at = c->at({Riding::doorAt(d).x, 1.25f, .6f}), v.eye = c->at({Riding::doorAt(d).x + 1.3f, 1.65f, 4.4f}), v.fov = 1.0f, v.live = false;
              };
              shoot(d ? "the rear doorway" : "the front doorway");
            }
            aim = nullptr;
            continue;
          }
          tap(K_ACT), run(.5f), shoot("on his way in");
        }
        const TownStop *pole_ = riding.pole >= 0 && buses.mine.to >= 0 ? poleOf(transit.way[transit.trip[buses.mine.trip].way], buses.mine.a) : nullptr;
        const vec3 spot = pole_ ? pole_->p - pole_->n * 1.6f + pole_->d * 1.5f : buses.mine.pole;  // on the sidewalk side of it
        const float pd = len(flat(spot - hero.p));
        if (pd > .8f && !has("front door") && pd < 40) mcam.yaw = cam.yaw = atan2f(spot.z - hero.p.z, spot.x - hero.p.x), game.in.down[K_UP] = true;
        on();
        continue;
      }
      const vec2 h{hero.p.x, hero.p.z}, d = l.q - h;
      if (len(d) > 40 && off > 6) {
        const vec2 p = l.q - norm(d) * 22;
        ::W.stream(onLand({p.x, 60, p.y}), {0, 0, 0}, true);
        player.toFoot(Player::freeNear(onLand({p.x, 60, p.y}), 60), 0), traffic.last = {1e6f, 0, 0};
        fprintf(stderr, "bustrip %s: (%.0f m of the walk left out)\n", name, len(d) - 22);
      }
      if (i % 60 == 0) stuck = len(flat(hero.p - was)) < .4f ? stuck + 1 : 0, was = hero.p, side = stuck > 0 ? (int)stuck % 4 < 2 ? 1.2f : -1.2f : 0;
      if (stuck > 25) stuck = 0, player.toFoot(Player::freeNear(onLand({l.q.x, 60, l.q.y}), 60), 0), fprintf(stderr, "bustrip %s: (put beside what stood in his way)\n", name);
      mcam.yaw = cam.yaw = atan2f(l.q.y - hero.p.z, l.q.x - hero.p.x) + side, game.in.down[K_UP] = true;
      on();
    }
    game.in.down[K_UP] = false;
    run(.2f), shoot("the end");
    fprintf(stderr, "bustrip %s: RESULT %s, %.0f m from the place, tip %s\n", name, len(vec2{hero.p.x, hero.p.z} - to) < 26 ? "THERE" : busPage.follows ? "time is up" : "LOST", len(vec2{hero.p.x, hero.p.z} - to), gDash.tip.c_str());
  }
  static void nose(float hour) {
    gEnv.hour = hour;
    int done = 0;
    std::map<int, std::pair<int, float>> of;  // of each half a trip about now and where that half begins on its way
    for (int t = 0; t < (int)transit.trip.size(); t++) {
      if (!transit.runs(t, gEnv.day) || transit.trip[t].t0 > hour * 3600 || transit.end(t) < hour * 3600 + 900) continue;
      const auto &w = transit.way[transit.trip[t].way];
      for (size_t i = 1; i + 3 < w.item.size(); i++)
        if (w.item[i] >= 0) of[w.item[i]] = {t, w.base[i]};
    }
    for (auto &e : of) {
      if (e.first & 1 || !of.count(e.first | 1) || done >= 4) continue;
      const auto &a_ = buses.lanes[e.first], &b_ = buses.lanes[e.first | 1];
      if (a_.size() != 1 || b_.size() != 1 || gMap.lane[a_[0]].len < 130 || gMap.lane[a_[0]].len > 400 || gMap.bayOf[e.first] >= 0 || gMap.bayOf[e.first | 1] >= 0) continue;
      vec3 d;
      const vec3 at = gMap.at(a_[0], gMap.lane[a_[0]].len * .5f, &d);
      const vec3 side = onLand(at + vec3{-d.z, 0, d.x} * 16.f + vec3{0, .5f, 0});
      ::W.stream(side, {0, 0, 0}, true);
      player.toFoot(side, 0);
      traffic.last = {1e6f, 0, 0};
      run(.5f);
      for (auto &o : traffic.ag)  // an empty street
        if (Buses::Run none; o.on && len(o.p - at) < 90) buses.leave(none, o);
      const Traffic::Agent *g[2] = {};
      int id[2] = {-1, -1};
      const double now = Transit::now();
      for (int k = 0; k < 2; k++) {
        const int half = e.first | k, t = of[half].first, l = buses.lanes[half][0];
        int slot = -1;
        for (size_t i = 0; i < buses.run.size() && slot < 0; i++)
          if (!buses.run[i].on) slot = (int)i;
        auto &q = buses.run[slot];
        q = Buses::Run(), q.on = true, q.clock = now;
        buses.add(q, transit.way[transit.trip[t].way], t, gEnv.day), buses.more(q);
        while (q.it + 1 < q.item.size() && q.item[q.it] != half) q.it++;
        const float s = gMap.lane[l].len * .5f - 2;
        q.m = q.base[q.it] + q.half[q.it] * s / gMap.lane[l].len;
        while (q.next + 1 < q.stop.size() && q.stop[q.next].m < q.m + 40) q.next++;
        q.keep = true;
        g[k] = buses.lanePut(slot, q.m, true);
        for (auto &o : traffic.ag)
          if (o.on && o.bus == slot && !g[k]) g[k] = &o;
        if (!g[k]) {
          q.on = false;
          continue;
        }
        q.gen = g[k]->gen, q.ag = id[k] = (int)(g[k] - traffic.ag.data());
        buses.sign(q, 0);
      }
      if (id[0] < 0 || id[1] < 0) {
        fprintf(stderr, "busnose: no room at %.0f %.0f\n", at.x, at.z);
        for (auto &q : buses.run) q.keep = false;
        continue;
      }
      done++;
      for (int k = 0; k < 2; k++) {  // both over the middle, and too near to swing out
        auto &o = traffic.ag[id[k]];
        o.lat = o.latT = -2.f, o.v = 0;
      }
      const uint32_t gen[2] = {traffic.ag[id[0]].gen, traffic.ag[id[1]].gen};
      const auto gap = [&] { return dot(traffic.ag[id[1]].p - traffic.ag[id[0]].p, traffic.ag[id[0]].dir); };
      fprintf(stderr, "busnose: %s at %.0f %.0f, %.0f m wide, middles %.1f m apart\n", gMap.road[e.first >> 1].name, at.x, at.z, gMap.road[e.first >> 1].hw * 2, gap());
      int past = -1;
      for (int i = 0; i < 60 * 150 && past < 0; i++) {
        game.advance(1 / 60.f, true), hero.hp = 1;
        const auto &a = traffic.ag[id[0]], &b = traffic.ag[id[1]];
        if (a.gen != gen[0] || b.gen != gen[1] || !a.on || !b.on) {
          fprintf(stderr, "busnose:   one is gone after %d s\n", i / 60);
          break;
        }
        if (gap() < -13) past = i / 60;
        if (i % 600 == 0) fprintf(stderr, "busnose:   %d s: %.1f m apart, lat %.1f %.1f, v %.1f %.1f, foe %d %d, back %.1f %.1f push %.1f %.1f\n", i / 60, gap(), a.lat, b.lat, a.v, b.v, a.foe, b.foe, a.back_, b.back_, a.push, b.push);
      }
      fprintf(stderr, "busnose:   %s\n", past < 0 ? "NOT PAST EACH OTHER" : fmt("past each other after %d s", past).c_str());
      for (auto &q : buses.run) q.keep = false;
    }
  }
  static void asks(float hour) {
    gEnv.hour = hour;
    for (auto &t : townStops())
      if (t.of >= 0 && transit.stop[t.of].code == 1501) {
        stand(t);
        break;
      }
    run(1.5f);
    const auto phase = net.phase;
    const auto by = [&](const char *w) {
      for (int i = 0; i < 40; i++) {  // the line to the server is not there: he stands there all the same
        net.phase = Net::IN, friends.there = true;
        Net::Guest &g = net.guest[77];
        g.name = "Rob", g.here = true, g.now.p = hero.p + vec3{1.5f, 0, 0}, g.now.v = {0, 0, 0}, g.now.inside = false;
        riding.ask(DT), friends.step(DT);
        gTime += DT;
      }
      fprintf(stderr, "busasks: %s: tip '%s', keys spoken before the stop %d, list %d\n", w, gDash.tip.c_str(), Keys::spoken(Keys::STOP), riding.open);
    };
    by("another player beside him");
    gKeys.act = true;
    riding.ask(DT), friends.step(DT);
    fprintf(stderr, "busasks: E: list %d, the key is %s\n", riding.open, gKeys.act.hit ? "left over" : "used");
    gKeys.act = false;
    by("after that");
    net.guest.clear(), net.phase = phase, friends.there = false;
    run(1), tap(K_ACT), run(.1f);
    fprintf(stderr, "busasks: alone again, E: list %d\n", riding.open);
    if (riding.open) tap(K_T);
    Buses::Run *q = nullptr;
    for (int i = 0; i < 60 * 300 && !riding.on; i++) {
      game.advance(1 / 60.f, true), hero.hp = 1;
      for (auto &o : buses.run)
        if (!riding.on && o.on && o.here && o.to() && !o.to()->last && Riding::car(o) && len(traffic.ag[o.ag].p - hero.p) < 90) riding.enters(o, *Riding::car(o)), q = &o;
    }
    if (!q) return void(fprintf(stderr, "busasks: no bus\n"));
    run(14);
    for (int i = 0; i < 60 * 60 && riding.bus() && (riding.bus()->here || riding.does == Riding::WALK); i++) game.advance(1 / 60.f, true);
    if (!riding.on || !riding.bus()) return void(fprintf(stderr, "busasks: ride ended early\n"));
    missions.cur = Missions::GIG, gigs.as = Gigs::COURIER, gigs.job.resize(1);
    gigs.job[0].who = "Ann", gigs.job[0].to.p = gigs.job[0].from.p = hero.p + vec3{900, 0, 0};
    tap(K_T);
    const size_t n = riding.ahead(*riding.bus()).size();
    tap(K_NAVU);  // wraps from the first stop to Other apps
    fprintf(stderr, "busasks: on %d does %d door %d, list %d at %zu of %zu, job %d, phone rows %zu\n", riding.on, (int)riding.does, riding.door, riding.open, riding.at, n, missions.cur, gigs.row.size());
    tap(K_ACT);
    for (auto &r : gigs.row) fprintf(stderr, "busasks: phone on board with an order: %s\n", r.s.c_str());
    gigs.job.clear(), gigs.row.clear(), missions.quit(""), gigs.as = Gigs::OFF;
  }
  static void keys(float hour) {
    gEnv.hour = hour;
    for (auto &t : townStops())
      if (t.of >= 0 && transit.stop[t.of].code == 1501) {
        stand(t);
        break;
      }
    Buses::Run *q = nullptr;
    for (int i = 0; i < 60 * 600 && !q; i++) {
      game.advance(1 / 60.f, true), hero.hp = 1;
      for (auto &o : buses.run)
        if (!q && o.on && o.here && o.open > .9f && !o.going && o.to() && !o.to()->last && Riding::car(o) && len(traffic.ag[o.ag].p - hero.p) < 40) q = &o;
    }
    if (!q) return void(fprintf(stderr, "buskeys: no bus\n"));
    static const char *WHAT[] = {"nothing else", "bank", "shift", "old lady", "pick up", "bell"};
    int wrong = 0;
    for (int k = 0; k < 6; k++)
      for (int look = 0; look < 2; look++) {  // away from the bus, at it
        const Vehicle &c = *Riding::car(*q);
        const vec3 s = onLand(c.at(Riding::doorAt(0) + vec3{0, .5f, .9f}));
        const float yaw = c.yaw() + (look ? -PI / 2 : PI / 2);
        const auto wait = [&](int n) {
          for (int i = 0; i < n; i++) {
            q->held = 3, q->dwell = 3, q->going = false;
            game.advance(1 / 60.f, true), hero.hp = 1;
          }
        };
        riding.end(), game.mode = Game::PLAY, hero.cash = 100, riding.paid = -1e18, shopping.restT = 0, shopping.teller.clear();
        gigs.row.clear(), gigs.offer.clear(), gigs.job.clear(), gigs.as = Gigs::OFF;
        if (missions.cur >= 0) missions.quit("");
        deeds.ladySt = 0, deeds.ladyT = 1e6f, deeds.lady.on = false;
        player.toFoot(s, yaw), mcam.yaw = cam.yaw = yaw;
        wait(40);
        const vec3 away = s + vec3{900, 0, 0};
        auto &job = const_cast<Work::Job &>(Work::jobs()[24]);
        const vec2 was = job.at;
        const int shifts = work.shifts;
        shopping.door.clear();  // the one case at a time
        if (k == 1) shopping.door.push_back({s, 'm', gTown.poi.empty() ? 0 : gTown.poi[0].name, 1, 0, nullptr});
        if (k == 2) job.at = {s.x, s.z}, work.day = 0;
        if (k == 3) deeds.lady.put(C_FARE, s + c.fwd() * 1.5f, 0), deeds.a = deeds.lady.p, deeds.b = deeds.a + c.right() * 9.f, deeds.ladySt = 1;
        if (k > 3) {
          missions.cur = Missions::GIG, gigs.as = Gigs::COURIER, gigs.job.resize(1), gigs.clock = gigs.whole = 900;
          auto &o = gigs.job[0];
          o = Gigs::Order(), o.who = "Ann", o.what = "a soup", o.from.name = "Kitchen", o.to.name = "Ann";
          o.from.p = o.from.road = k == 4 ? s : away, o.to.p = o.to.road = k == 4 ? away : s, gigs.aboard = k == 5;
        }
        const long cash = hero.cash;
        wait(40);
        const std::string tip = gDash.tipT > 0 ? gDash.tip : "";
        q->held = 3, tap(K_ACT);
        std::string did = riding.on ? "on the bus" : "";
        if (!shopping.teller.empty() || game.mode != Game::PLAY) did += " bank";
        if (work.shifts != shifts || places.dipT >= 0) did += " shift";
        if (deeds.ladySt == 2) did += " old lady";
        if (k == 4 && gigs.aboard) did += " pick up";
        if (k == 5 && (gigs.job.empty() || gigs.job[0].done)) did += " bell";
        const bool bus = tip.rfind("E: get on", 0) == 0, ok = riding.on == bus && !did.empty() && (k == 0 || bus == (look && k < 4));
        wrong += !ok;
        fprintf(stderr, "buskeys: %-12s looks %s: '%s', E: %s, cash %+ld%s\n", WHAT[k], look ? "at the bus" : "away      ", tip.c_str(), did.c_str(), hero.cash - cash, ok ? "" : "  WRONG");
        job.at = was;
        wait(5);
        if (places.dipT >= 0) wait(240);
      }
    fprintf(stderr, "buskeys: %d wrong\n", wrong);
  }
  static bool line(const char *l) {
    if (char n[200], r[20]; true) {
      int c, k;
      float h_, x, z;
      if (sscanf(l, "bustake %199s %d %f %19s %d", n, &c, &h_, r, &k) == 5) return take(n, c, h_, r, k), true;
      if (sscanf(l, "busmap %199s %f %f %f", n, &x, &z, &h_) == 4) return map(n, x, z, h_), true;
    }
    char no[20];
    float h, m;
    int k = 0, code;
    if (float x_, z_; sscanf(l, "buswatch %f %f %f %f", &x_, &z_, &h, &m) == 4) return watch(x_, z_, h, m), true;
    if (char w[20], r[20] = "2A", a[40] = ""; sscanf(l, "bushop %19s %f %19s %39s", w, &h, r, a) >= 2) return hop(w, h, r, a), true;
    if (sscanf(l, "busjob %f", &h) == 1) return job(h), true;
    if (sscanf(l, "busforget %f", &h) == 1) return forget(h), true;
    {
      char n_[200];
      vec2 a, b;
      int how = 0;
      if (sscanf(l, "bustrip %199s %f %f %f %f %f %d", n_, &h, &a.x, &a.y, &b.x, &b.y, &how) >= 6) return trip(n_, h, a, b, how), true;
    }
    if (sscanf(l, "busnose %f", &h) == 1) return nose(h), true;
    if (sscanf(l, "buskeys %f", &h) == 1) return keys(h), true;
    if (sscanf(l, "busasks %f", &h) == 1) return asks(h), true;
    if (sscanf(l, "busends %f", &h) == 1) return ends(h), true;
    if (int on; sscanf(l, "buspace %d", &on) == 1) return riding.paces = on, true;
    if (sscanf(l, "busrest %f", &h) == 1) return rest(h), true;
    if (!strncmp(l, "busclock", 8)) return clock(), true;
    if (!strncmp(l, "buscheck", 8)) return check(), true;
    if (sscanf(l, "busride %19s %f %f %d", no, &h, &m, &k) >= 3) return ride(no, h, m, k), true;
    k = 8;
    if (sscanf(l, "busnext %d %f %d", &code, &h, &k) >= 2) {
      gEnv.hour = h;
      for (int i = 0; i < (int)transit.stop.size(); i++)
        if (transit.stop[i].code == code) {
          fprintf(stderr, "busnext: #%d %s, %s\n", code, transit.stop[i].name.c_str(), Env::date(gEnv.day).c_str());
          for (auto &c : transit.next(i, Transit::now(), k)) fprintf(stderr, "busnext:   %s  %s\n", Transit::clock(c.t).c_str(), transit.way[transit.trip[c.trip].way].sign().c_str());
        }
      return true;
    }
    return false;
  }
};
