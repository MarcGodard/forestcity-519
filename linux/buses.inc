// Lines of a GRIDLOCK_SHOTS list for the buses, included by play.inc:
//   buscheck  every way over the lanes of the pack: where none leads on, stops whose pole stands elsewhere
//   busride route hour minutes [k]  goes along with the k-th bus that leaves on that route (2A, 10 ...) from hour on, unseen, for so many minutes at most: when it is at each stop against the timetable
//   bustake name code hour route stops  he waits at the stop with that number, rides that many stops and gets off, by the keys; pictures name_0.ppm and on
//   busmap name x z hour  the map with the buses, and a trip from there to Argyle Mall
//   buswatch x z hour minutes  the buses that stand near there, every ten seconds, and who holds them up
//   busrest hour  shop doors behind stops and who gets the keys, a bus stolen, one knocked, a shift as its driver
//   buspace 0  a late bus does not slow the clock from here on, as among others
//   busends hour  every way a ride can end, one after the other: where he is then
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
              for (int k : *n) ok |= Buses::halfOf(gMap.lane[k].next[0]) == h, clean |= Buses::halfOf(gMap.lane[k].next[0]) == h && !traffic.geo[k].shut;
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
  // Pictures of a ride as he takes it, by the keys: at the stop, the bus comes, on board, out by the door. name_0.ppm and on.
  static void shot(const char *name, const char *what, int w = 1600, int h = 900) {
    static int n = 0;
    static std::string was;
    if (was != name) was = name, n = 0;
    View v;
    for (int i = 0; i < 24; i++) v = game.advance(1 / 60.f, true), i > 20 ? game.draw(v, 1 / 60.f, 0, w, h, 1) : void();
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
  static void run(float s) {
    for (int i = 0; i < s * 60; i++) game.advance(1 / 60.f, true);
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
      game.advance(1 / 60.f, true);
      q = riding.bus();
      if (!q) continue;
      if (q->next >= goal && !q->bell && !q->here && q->to()->m - q->m < 160) tap(K_ACT), shot(name, "rang");
      if (q->next >= goal && q->here && q->open > .8f && !q->going && riding.door < 0) shot(name, "to the door"), tap(K_ENTER);
    }
    run(.5f);
    shot(name, "out again");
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
        tap(K_T), run(.2f), tap(K_T), tap(K_T), run(.2f), tap(K_ACT), run(4);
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
      fprintf(stderr, "busends: %s: on %d mode %d dead %d busted %d hp %.2f at %.1f %.1f, %.2f over the ground, ride %u, keep %d, calm %d, page %d\n", WHAT[k], riding.on, (int)hero.mode, hero.dead, hero.busted, hero.hp, hero.p.x, hero.p.z, hero.p.y - g, gRideGen, (int)std::count_if(buses.run.begin(), buses.run.end(), [](const Buses::Run &r) { return r.on && r.keep; }), gEnv.calm, (int)game.mode);
      run(9);
      fprintf(stderr, "busends:   later: mode %d dead %d busted %d at %.0f %.0f\n", (int)hero.mode, hero.dead, hero.busted, hero.p.x, hero.p.z);
    }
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
