// ============================================================================
//  16b. BUSES THAT RUN THEIR LINES
//     Which bus is where follows from transit.h and the clock. Those near the
//     player are drivers of Traffic (Agent::bus is their place in run) who know
//     their way street by street and their stops; they hurry a little when they
//     are late, dawdle when early and wait at time points. On plazas and
//     campuses, where the pack has asphalt but no lanes, they follow a line of
//     their own (Traffic::T_YARD).
//     Alone the clock goes twenty times as fast as life and a bus does not: then
//     there are as many as the timetable has at one moment, with the right signs
//     in the right streets, and as soon as he waits at a stop or rides, the
//     clock goes as in life (Env::calm) and they are on time.
// ============================================================================
static void busFlee(const Vehicle &c);  // riding.h
struct Buses {
  static constexpr float NEAR = 385, GONE = 430, POLE = 1.45f;  // NEAR, GONE: wide enough apart for a street he can see all along, where one may appear beyond Traffic::SIGHT only. POLE: the front axle past the place of a stop when the door is at its pole
  using Agent = Traffic::Agent;
  struct Halt {
    int stop, trip, k, item;
    float m;          // where its front axle stands
    double arr, dep;  // on the clock of Transit::now()
    bool time, on, off, first, last;
  };
  struct Run {
    bool on = false;
    uint32_t gen = 0;
    int ag = -1, trip = -1, date = 0;  // the last trip its way has been laid for
    std::vector<int> item;             // as in Transit::Way
    std::vector<float> base, enter, half;  // half: length of that item
    std::vector<uint8_t> ok;           // from which lanes it can go on, by place among those of the street, 128 the one in the middle
    std::vector<Halt> stop;
    float len = 0, m = 0;              // m: how far its front axle is
    size_t it = 0, next = 0;
    double clock = 0;                  // its own, see top
    float late = 0, dwell = 0, need = 0, open = 0, held = 0, blocked = 0, stuck = 0, still = 0, creep = 0, dares = 0;
    float side = 0, sideT = 0, passed = 0;  // on a plaza: how far left of its line it goes round something, and wants to
    // dares: seconds left to go across whoever comes, after long waiting; stuck: seconds in a lane that does not go its way; still: seconds it has stood other than at a stop
    bool here = false, going = false, serve = false, asked = false, bell = false, keep = false, clear = true, turns = false;  // turns: far too late, it goes back from here; here: stands at its stop; bell: somebody on board wants out; keep: the player is on board or about to be
    vec3 slip;                         // off its line on a plaza, and how far that has worn off
    int aboard = 0;
    const Halt *to() const { return next < stop.size() ? &stop[next] : nullptr; }
  };
  std::vector<Run> run = std::vector<Run>(96);
  std::vector<std::vector<int>> lanes;  // of each half, from the middle outwards, without the one to turn left from
  std::vector<std::pair<int, int>> active;  // trips under way and their dates
  std::set<std::pair<int, int>> gone;       // whose bus is wrecked or stolen
  std::set<std::pair<int, int>> called;     // which have been at the pole he stands at
  double lookT = -1e9;
  long tick = 0;
  int waiting = -1;  // the pole he stands at, of townStops()
  static int poleId(const Halt &h) { return transit.way[transit.trip[h.trip].way].stop[h.k].pole; }
  bool follow = false;  // he goes by a plan of the page, see bus_page.h
  struct Mine {         // the ride of it that is on, or comes next once he stands at its stop
    int from = -1, to = -1, trip = -1, date = 0, a = 0;
    double dep = 0;
    vec3 pole;
  } mine;
  bool comes() const {  // the bus he waits for is about, only late
    for (auto &q : run)
      for (size_t i = q.next; q.on && i < q.stop.size(); i++)
        if (q.stop[i].trip == mine.trip && q.stop[i].k == mine.a) return true;
    return false;
  }
  bool serves(const Run &q) const {  // it still goes from there to where he gets off
    if (mine.to < 0 || !q.to() || transit.way[transit.trip[q.to()->trip].way].no != transit.way[transit.trip[mine.trip].way].no) return false;
    for (size_t i = q.next; i < q.stop.size(); i++)
      if (q.stop[i].stop == mine.to) return true;
    return false;
  }
  Rng r{4711};

  bool tell = false;  // for tests: why one is gone
  void say(const char *why, const Run &q, const Agent &a) const {
    if (!tell) return;
    fprintf(stderr, "bus %s: %s at %.1f %.1f, stage %d lane %d%s half %d s %.1f of %.1f plan %d, item %zu of %zu is %d then %d, m %.0f, next stop %zu of %zu at %.0f, late %.0f, on %d v %.1f\n", q.stop.empty() ? "" : transit.way[transit.trip[q.stop[std::min(q.next, q.stop.size() - 1)].trip].way].no.c_str(), why, a.p.x, a.p.z, a.st, a.plan[0], gMap.lane[a.plan[0]].link ? " link" : "",
            halfOf(a.plan[0]), a.s, gMap.lane[a.plan[0]].len, a.plan[1], q.it, q.item.size(), q.item[q.it], q.it + 1 < q.item.size() ? q.item[q.it + 1] : -999, q.m, q.next, q.stop.size(), q.next < q.stop.size() ? q.stop[q.next].m : 0, q.late, a.on, a.v);
  }
  static uint32_t hash(uint32_t a, uint32_t b) { return (a * 2654435761u ^ b * 40503u) * 2246822519u >> 7; }
  static int halfOf(int l) { return gMap.lane[l].road * 2 + gMap.lane[l].against; }
  static int bit(int l) { return gMap.lane[l].bay ? 128 : 1 << std::min(6, gMap.lane[l].idx); }
  void init() {
    lanes.assign(gTown.road.size() * 2, {});
    for (int i = 0; i < (int)gMap.lane.size(); i++)
      if (const Lane &l = gMap.lane[i]; !l.link && !l.bay && !l.counter) lanes[l.road * 2 + l.against].push_back(i);
  }
  Run *of(const Agent &a) { return a.bus >= 0 ? &run[a.bus] : nullptr; }

  static bool seen(vec3 p, float reach) { return Traffic::seen(p, reach); }

  // ---- laying its way ----
  void add(Run &q, const Transit::Way &w, int trip, int date) {
    if (w.item.empty()) return;  // it stays where it is
    const float m0 = q.item.empty() ? 0 : q.len;
    size_t i = 0;
    if (!q.item.empty() && w.item[0] >= 0 && q.item.back() == w.item[0] && fabsf(q.base.back() + w.a - q.len) < 6) i = 1;  // on along the same street
    const size_t first = q.item.size() - i;
    for (; i < w.item.size(); i++) {
      q.item.push_back(w.item[i]);
      q.base.push_back(m0 + w.base[i]), q.enter.push_back(m0 + w.enter[i]);
      q.half.push_back(w.item[i] < 0 ? transit.yard[-1 - w.item[i]].d.back() : transit.roadLen(w.item[i] >> 1));
    }
    q.len = m0 + w.len;
    if (trip >= 0) {
      q.trip = trip, q.date = date;
      const double day = date * (double)Transit::DAY;
      for (size_t k = 0; k < w.stop.size(); k++) {
        const auto &s = w.stop[k];
        if (s.skip) continue;
        Halt h{s.stop, trip, (int)k, 0, m0 + s.m, day + transit.when(trip, (int)k, false), day + transit.when(trip, (int)k), s.time, s.on, s.off, k == 0, k + 1 == w.stop.size()};
        size_t j = first;
        while (j + 1 < q.item.size() && q.enter[j + 1] <= h.m) j++;
        const TownStop *t = poleOf(w, (int)k);
        if (t && t->road >= 0 && (q.item[j] < 0 || q.item[j] >> 1 != t->road))  // the pole stands on the piece before or behind
          for (size_t i_ = first, near = 40; i_ < q.item.size(); i_++)
            if (q.item[i_] >= 0 && q.item[i_] >> 1 == t->road)
              if (const float off = fabsf(h.m - clampf(h.m, q.enter[i_], q.base[i_] + q.half[i_])); off < near) near = (size_t)off, j = i_;
        if (q.item[j] >= 0) {
          if (t && t->road == q.item[j] >> 1) {  // where its pole has been put up
            float at = 0, best = 1e9f, on = 0;
            const auto &p = gTown.road[t->road].p;
            for (size_t n = 1; n < p.size(); n++) {
              const vec3 e = flat(p[n] - p[n - 1]), o = flat(t->p - p[n - 1]);
              const float l = std::max(len(e), 1e-3f), u = clampf(dot(o, e) / l, 0, l), d = len(o - e * (u / l));
              if (d < best) best = d, on = at + u;
              at += l;
            }
            h.m = q.base[j] + (q.item[j] & 1 ? at - on : on);
          }
          const int l = lanes[q.item[j]].empty() ? -1 : lanes[q.item[j]].back(), n = l < 0 ? 0 : gMap.lane[l].n1;
          h.m = clampf(h.m + POLE, std::max(q.enter[j] + 1, j ? 0.f : -1e9f), std::max(q.enter[j] + 1, q.base[j] + q.half[j] - (gMap.node[n].rx < 1 ? 1.f : gMap.node[n].rx + 11)));
        } else
          h.m = clampf(h.m + POLE, q.enter[j], q.base[j] + q.half[j]);
        if (!q.stop.empty()) h.m = std::max(h.m, q.stop.back().m + (h.first ? 0 : 3));
        h.item = (int)j;
        q.stop.push_back(h);
      }
    }
    fit(q);
  }
  void fit(Run &q) {  // the lanes from which it can go on
    q.ok.assign(q.item.size(), 255);
    std::vector<uint8_t> halts(q.item.size(), 0);
    for (auto &h : q.stop) halts[h.item] = 1;
    for (int i = (int)q.item.size() - 1; i >= 0; i--) {
      const int h = q.item[i];
      if (h < 0 || lanes[h].empty()) continue;
      const int out = bit(lanes[h].back());
      if (i + 1 == (int)q.item.size()) {
        q.ok[i] = (uint8_t)out;
        continue;
      }
      const int n = q.item[i + 1];
      if (n < 0) {
        const auto &p = transit.yard[-1 - n].p;
        vec3 d;
        gMap.at(lanes[h].back(), gMap.lane[lanes[h].back()].len * sat(transit.yard[-1 - n].from / q.half[i]), &d);
        const vec2 e = p[std::min<size_t>(2, p.size() - 1)] - p[0];
        q.ok[i] = (uint8_t)(d.x * e.y - d.z * e.x < 0 ? bit(lanes[h][0]) : out);
        continue;
      }
      int any = 0, good = 0, red = 0;
      std::vector<int> from = lanes[h];
      if (gMap.bayOf[h] >= 0) from.push_back(gMap.bayOf[h]);
      for (int a : from) {
        if (gMap.lane[a].red) red |= bit(a);
        for (auto *v : {&gMap.lane[a].next, &gMap.lane[a].bus})
          for (int k : *v)
            if (const int b = gMap.lane[k].next[0]; halfOf(b) == n && !gMap.lane[b].counter && (!gMap.lane[b].bay || q.ok[i + 1] & 128)) any |= bit(a), good |= q.ok[i + 1] & bit(b) ? bit(a) : 0;
      }
      // Get into the red lane unless the next turn needs another one.
      const int use = good && q.half[i + 1] < 160 && !halts[i + 1] ? good : any;
      q.ok[i] = (uint8_t)(use & red ? use & red : use ? use : 255);
    }
  }
  void more(Run &q) {  // the trip after this one, and the way there
    const Transit::Trip &t = transit.trip[q.trip];
    if (t.next < 0) return;
    const int n = t.next, d = q.date;
    add(q, transit.lead[t.lead], -1, 0), add(q, transit.way[transit.trip[n].way], n, d);
  }

  // ---- where it is ----
  float metre(const Run &q, const Agent &a) const {
    if (a.st == Traffic::T_YARD) return q.m;
    const Lane &l = gMap.lane[a.plan[0]];
    if (l.link) return q.it + 1 < q.item.size() ? q.enter[q.it + 1] : q.len;
    return q.base[q.it] + a.s / std::max(l.len, .1f) * q.half[q.it];
  }
  float along(const Run &q, size_t i, int l, float m) const { return clampf((m - q.base[i]) / std::max(q.half[i], .1f), 0, 1) * gMap.lane[l].len; }
  // A point of its line on a plaza, or of the lane where that leaves or joins the street.
  vec3 raw(const Run &q, float m) const {
    size_t i = q.it ? q.it - 1 : 0;
    while (i + 1 < q.item.size() && q.enter[i + 1] <= m) i++;
    if (q.item[i] >= 0) return lanes[q.item[i]].empty() ? vec3{} : gMap.at(lanes[q.item[i]].back(), along(q, i, lanes[q.item[i]].back(), m));
    const Transit::Yard &y = transit.yard[-1 - q.item[i]];
    const float s = clampf(m - q.base[i], 0, y.d.back());
    const size_t k = std::min(y.d.size() - 1, std::max<size_t>(1, std::upper_bound(y.d.begin(), y.d.end(), s) - y.d.begin()));
    const vec2 e = y.p[k] - y.p[k - 1], p = y.p[k - 1] + e * ((s - y.d[k - 1]) / std::max(1e-3f, y.d[k] - y.d[k - 1])), u = norm(e + vec2{1e-6f, 0});
    const vec2 o = p + vec2{-u.y, u.x} * 1.5f;
    return {o.x, gTown.lift(o.x, o.y), o.y};
  }
  vec3 line(const Run &q, float m) const {
    vec3 p;
    for (float o : {-3.f, -1.5f, 0.f, 1.5f, 3.f}) p += raw(q, clampf(m + o, 0, q.len));
    return p * .2f;
  }
  // Nobody comes along the street so near that it could not turn out of it, or into it, there.
  bool free(const Run &q, vec3 at, const Agent &me) const {
    for (auto &a : traffic.ag) {
      if (!a.on || &a == &me || a.v < 1.5f || fabsf(a.p.y - at.y) > 4 || (me.st == Traffic::T_DRIVE && dot(a.dir, me.dir) > .8f)) continue;  // who goes along with it in the street passes beside or behind it
      const vec3 d = flat(at - a.p);
      const float x = dot(d, a.dir), z = fabsf(d.x * a.dir.z - d.z * a.dir.x);
      if (x > -4 && x < a.v * 3.6f + 9 && z < 5) return false;
    }
    if (hero.veh >= 0) {
      const Vehicle &c = cars.v[hero.veh];
      const vec3 d = flat(at - c.p), f = c.fwd();
      if (const float x = dot(d, f), v = len(c.v); v > 1.5f && x > -4 && x < v * 3.6f + 9 && fabsf(d.x * f.z - d.z * f.x) < 5) return false;
    }
    return true;
  }

  // ---- the timetable near him ----
  static bool steady() { return gEnv.live || gEnv.calm; }
  bool under(int t, int date) const {  // somebody drives it already
    for (auto &q : run)
      if (q.on)
        for (auto &h : q.stop)
          if (h.trip == t && q.date - date < 2 && date - q.date < 2) return (int)(&h - q.stop.data()) >= 0 && lastOf(q, t) >= q.next;
    return false;
  }
  static size_t lastOf(const Run &q, int t) {
    size_t n = 0;
    for (size_t i = 0; i < q.stop.size(); i++)
      if (q.stop[i].trip == t) n = i + 1;
    return n;
  }
  static bool street(int t) { return transit.way[transit.trip[t].way].item[0] >= 0; }  // begins at a kerb, where nobody can wait for long
  static double begins(int t) {  // from then on it stands at its first stop, not for long: others need the place
    const int b = transit.before[t], t0 = transit.trip[t].t0;
    if (b < 0 || street(t)) return std::max<double>(t0 - 125, b < 0 ? 0 : transit.end(b) + 60);
    return std::max<double>(t0 - 300, std::min<double>(t0, transit.end(b) + 90 + transit.lead[transit.trip[b].lead].len / 7));
  }
  void look(double now) {
    if (fabs(now - lookT) < (steady() ? 5 : 40)) return;
    lookT = now;
    active.clear();
    const int today = (int)floor(now / Transit::DAY);
    for (int date : {today - 1, today}) {
      const double s = now - date * (double)Transit::DAY;
      for (int t = 0; t < (int)transit.trip.size(); t++)
        if (transit.trip[t].t0 > s + 1600) break;  // they are in order
        else if (transit.trip[t].t0 > s - 3 * 3600 && transit.runs(t, date) && s >= begins(t) - 10 && s <= transit.end(t) + 5) active.push_back({t, date});
    }
  }
  // The first trip of the day: how it comes to its first stop, over the streets that lead there, the straightest each time.
  Transit::Way from(int t, float most) const {
    Transit::Way w;
    const Transit::Way &first = transit.way[transit.trip[t].way];
    if (first.item[0] < 0) return w;
    float left = most - first.a;
    std::vector<int> back;
    for (int h = first.item[0]; left > 0 && back.size() < 30 && !lanes[h].empty();) {
      int best = -1;
      float bs = -9;
      for (int a : gMap.node[gMap.lane[lanes[h][0]].n0].in)
        for (auto *v : {&gMap.lane[a].next, &gMap.lane[a].bus})
         for (int k : *v)
          if (!gMap.lane[a].counter && !gMap.lane[gMap.lane[k].next[0]].counter && halfOf(gMap.lane[k].next[0]) == h && gMap.lane[k].turn != 2 && std::find(back.begin(), back.end(), halfOf(a)) == back.end())
            if (const float s = (gMap.lane[k].turn == 0) - .5f * gMap.lane[a].bay - .1f * gTown.road[gMap.lane[a].road].rank; s > bs) bs = s, best = halfOf(a);
      if (best < 0) break;
      back.push_back(h = best), left -= transit.roadLen(h >> 1);
    }
    if (back.empty()) return w;
    w.item.assign(back.rbegin(), back.rend());
    w.item.push_back(first.item[0]);
    w.a = left < 0 ? std::min(-left, transit.roadLen(w.item[0] >> 1) - 1) : 0, w.b = first.a;
    transit.measure(w);
    return w;
  }
  bool spawn(int t, int date, double now, bool open) {
    if (gone.count({t, date})) return false;
    int k = -1;
    for (size_t i = 0; i < run.size() && k < 0; i++)
      if (!run[i].on) k = (int)i;
    if (k < 0) return false;
    Run &q = run[k];
    q = Run();
    q.on = true, q.clock = now;
    float pre = 0;
    const double wait = transit.trip[t].t0 + date * (double)Transit::DAY - now;
    if (street(t) && wait > -60) add(q, from(t, 900), -1, 0), pre = q.len;
    add(q, transit.way[transit.trip[t].way], t, date);
    more(q);
    float m = pre + transit.metres(t, now - date * (double)Transit::DAY);
    if (m <= pre + transit.way[transit.trip[t].way].stop[0].m + .1f) m = q.stop[0].m;
    if (!open && pre > 0 && m == q.stop[0].m) {  // from as far as he may see one come from, if there is time
      const float to = std::max(5.f, m - 130 - (float)std::max(0., wait - 40) * 7);
      const vec3 c = hero.p;
      while (m > to) {
        q.it = 0;
        while (q.it + 1 < q.item.size() && q.enter[q.it + 1] <= m - 5) q.it++;
        if (len(flat(raw(q, m - 5) - c)) > 303) break;
        m -= 5;
      }
    }
    if (waiting >= 0)  // it found no room on the road before: then it is a little late, and not already past him
      for (auto &h : q.stop)
        if (h.trip == t && poleId(h) == waiting && h.m < m + 2 && h.dep > now - 240 && !called.count({t, date})) m = std::max(0.f, h.m - 90 - 70 * (tick / 30 % 5));  // from where he does not see it come out of nothing
    q.next = 0;
    while (q.next + 1 < q.stop.size() && q.stop[q.next].m < m - 2) q.next++;
    const Agent *a = nullptr;
    for (float o : {0.f, -5.f, 5.f, -13.f, 13.f, -27.f}) {
      if (o > 0 && m + o > q.stop[q.next].m) continue;  // not past the stop it still has to serve: somebody may stand there for it
      const float at = clampf(m + o, 0, q.len);
      q.it = 0;
      while (q.it + 1 < q.item.size() && q.enter[q.it + 1] <= at) q.it++;
      q.m = at;
      if (len(flat(raw(q, at) - hero.p)) > GONE - 30) continue;  // it would leave again at once
      a = q.item[q.it] < 0 ? yardPut(k, open) : lanePut(k, at, open);
      if (a) break;
    }
    if (!a) {
      if (tell && tick % 600 == 0) fprintf(stderr, "bus %s: no room for it at %.0f m, before its first stop at %.0f\n", transit.way[transit.trip[t].way].no.c_str(), m, pre);
      return q.on = false;
    }
    q.gen = a->gen, q.ag = (int)(a - traffic.ag.data());
    if (float &v = traffic.ag[q.ag].v; true) v = std::min(v, sqrtf(2.2f * std::max(0.f, q.stop[q.next].m - q.m)));  // it can still stop there
    const float h = (float)(now / 3600 - 24 * floor(now / 86400));
    const float full = (h > 6.5f && h < 9.5f) || (h > 14 && h < 18.5f) ? .55f : h > 9 && h < 20 ? .35f : .14f;
    q.aboard = 0;
    uint32_t seats = 0;
    if (q.next)
      for (int s = 0; s < 30; s++)
        if (hash(t, 100 + s) % 1000 < full * 1000) seats |= 1u << s, q.aboard++;
    sign(q, seats);
    return true;
  }
  void sign(Run &q, uint32_t seats) {
    BusLook &o = gBusLook[q.gen];
    const Halt *h = q.to();
    const Transit::Way &w = transit.way[transit.trip[h ? h->trip : q.trip].way];
    o.no = w.no, o.to = w.to, o.seats = seats, o.seen = gTime;
  }
  const Agent *lanePut(int k, float m, bool open) {
    Run &q = run[k];
    const auto &l = lanes[q.item[q.it]];
    if (l.empty()) return nullptr;
    int id = l.back();
    for (int i : l)
      if (q.ok[q.it] & bit(i)) id = i;
    for (auto &h : q.stop)
      if (h.item == (int)q.it && h.m > m - 1 && h.m < m + 90) id = l.back();
    const float s = along(q, q.it, id, m);
    if (!traffic.put(id, s, open, 0, k)) return nullptr;
    for (auto &a : traffic.ag)
      if (a.on && a.bus == k && a.gen == cars.gens) return &a;
    return nullptr;
  }
  const Agent *yardPut(int k, bool open) {
    Run &q = run[k];
    const vec3 p = line(q, q.m), b = line(q, std::max(0.f, q.m - 5)), d = norm(flat(p - b) + vec3{1e-5f, 0, 0});
    const float D = len(flat(p - hero.p));
    if ((hero.veh < 0 ? Traffic::over(p - d * VEH[VK_BUS].axF, d) : D < 13) || (!open && D < Traffic::SIGHT && Traffic::seen(p, Traffic::SIGHT))) return nullptr;
    int s = -1;
    for (int i = 0; i < Traffic::AG; i++)
      if (const Agent &o = traffic.ag[i]; !o.on) s = s < 0 ? i : s;
      else if (len(flat(o.p - p)) < 13 + VEH[o.kind].half.x) return nullptr;
    if (s < 0) return nullptr;
    Agent &a = traffic.ag[s];
    a = Agent();
    a.on = true, a.kind = VK_BUS, a.st = Traffic::T_YARD, a.gen = ++cars.gens, a.col = cars.paintFor(VK_BUS), a.bus = k, a.at = traffic.tick;
    int l = -1;
    for (size_t i = 0; i < q.item.size() && l < 0; i++)
      if (const int h = q.item[(q.it + i) % q.item.size()]; h >= 0 && !lanes[h].empty()) l = lanes[h].back();
    a.plan[0] = std::max(0, l);  // a lane it will come to: others look there
    a.A = 1.15f, a.rude = .1f, a.zeal = .4f, a.F = p, a.dir = d;
    a.T = p - d * (VEH[VK_BUS].axF - VEH[VK_BUS].axR), a.p = a.T - d * VEH[VK_BUS].axR;
    return &a;
  }
  void around(bool open) {
    if (lanes.empty()) init();
    const double now = Transit::now();
    look(now);
    const vec3 c = hero.p;
    int due = 0, have = 0;
    static std::vector<std::pair<int, int>> near;
    near.clear();
    for (auto &e : active) {
      const double s = now - e.second * (double)Transit::DAY;
      if (s < begins(e.first) || s > transit.end(e.first)) continue;
      const Transit::Way &w = transit.way[transit.trip[e.first].way];
      const vec2 p = transit.place(w, transit.metres(e.first, s));
      if (len(p - vec2{c.x, c.z}) < NEAR) near.push_back(e), due++;
    }
    for (auto &q : run) have += q.on && len(flat(traffic.ag[q.ag].p - c)) < NEAR;
    for (auto &e : near)
      if ((steady() || open || have < due) && !under(e.first, e.second)) have += spawn(e.first, e.second, now, open);
  }

  // ---- every tick ----
  void step(float dt) {
    tick++;
    const double now = Transit::now();
    if (lookT > now + 60 || lookT < now - 600) lookT = -1e9;
    if (gone.size() > 200) gone.clear();
    if (waiting < 0) called.clear();
    for (size_t k = 0; k < run.size(); k++)
      if (run[k].on) drive(run[k], (int)k, now, dt);
    if (tick % 30 == 0) around(false);
    if (tick % 1200 == 0) {
      for (auto &c : cars.v)  // as long as there is the bus there is its sign
        if (const auto i = c.on ? gBusLook.find(c.gen) : gBusLook.end(); i != gBusLook.end()) i->second.seen = gTime;
      for (auto &a : traffic.ag)
        if (const auto i = a.on ? gBusLook.find(a.gen) : gBusLook.end(); i != gBusLook.end()) i->second.seen = gTime;
      for (auto i = gBusLook.begin(); i != gBusLook.end();) i = i->second.seen < gTime - 90 || i->second.seen > gTime + 1 ? gBusLook.erase(i) : std::next(i);
    }
  }
  // At which of its stops does it stop? Where somebody waits or wants out: hardly ever at all of them.
  bool wants(const Run &q, const Halt &h) const {
    if (h.first || h.last || q.bell || poleId(h) == waiting) return true;
    if (q.clock < h.dep - (h.time ? 10 : 45)) return true;  // too early
    if (q.late > 90 && q.late < 1e4f) return h.time;
    const float o = (float)(q.clock / 3600 - 24 * floor(q.clock / 86400));
    return hash(h.trip * 131 + h.k, q.date) % 100 < (o > 6.5f && o < 19 ? 46u : 26u);
  }
  bool awaited(const Run &q) const {  // still to come to the pole he stands at: set anew by its timetable it would be past him
    for (size_t i = q.next; waiting >= 0 && i < q.stop.size(); i++)
      if (poleId(q.stop[i]) == waiting) return true;
    return false;
  }
  void drive(Run &q, int k, double now, float dt) {
    Agent &a = traffic.ag[q.ag];
    if (!a.on || a.gen != q.gen || a.bus != k) {
      say("lost", q, a);
      if (const Halt *h = q.to()) gone.insert({h->trip, q.date});
      for (auto &c : cars.v)
        if (c.on && c.gen == q.gen && c.kind == VK_BUS) {  // stolen
          if (c.driver == DR_PLAYER) busFlee(c), had = {c.gen, q.to() ? q.to()->trip : -1, q.date};
          empty(q.gen);
        }
      q.on = false;
      return;
    }
    gBusLook[q.gen].seen = gTime;
    q.clock += steady() && !gEnv.live ? dt * gEnv.pace : dt;
    if (steady())
      if (const double off = now - q.clock; fabs(off) < 1.5) q.clock = now;
      else if (fabs(off) < 150 || gEnv.live) q.clock += clampf((float)off, -.4f * dt, .4f * dt);
    const float D = len(flat(a.p - hero.p));
    if (!q.keep && (D > GONE || (D > 60 && (tick + k) % 40 == 0 && !Traffic::seen(a.p, Traffic::SIGHT) && (a.wait > 60 || q.blocked > 60 || (((steady() && fabsf(q.late) > 240) || q.late > 420) && !awaited(q)))))) return leave(q, a);
    if (a.st != Traffic::T_DRIVE && a.st != Traffic::T_YARD) return;
    if (a.st == Traffic::T_DRIVE && !gMap.lane[a.plan[0]].link) {
      const int h = halfOf(a.plan[0]);
      if (q.item[q.it] != h) {
        if (q.it + 1 < q.item.size() && q.item[q.it + 1] == h) q.it++;
        else if (!find(q, a)) return astray(q, a);
      }
    }
    const float m = metre(q, a);
    q.m = m;
    // on time?
    if (const Halt *h = q.to()) {
      const Halt *p = q.next ? &q.stop[q.next - 1] : nullptr;
      const double t = !p || p->last ? h->arr : lerp((float)(p->dep - h->arr), 0, sat((m - p->m) / std::max(1.f, h->m - p->m))) + h->arr;
      const double by = q.clock - t;
      q.late = h->first ? 0 : (float)(by > 0 ? std::max(0., by - (h->dep - h->arr)) : by);  // what it will wait there anyway is no delay
    }
    if (q.next < q.stop.size() && !q.here && m > q.stop[q.next].m + 3 && a.halt != Traffic::H_BUS) pass(q);
    if (q.next >= q.stop.size()) {
      if (!q.keep) astray(q, a);
      return;
    }
    Halt &h = q.stop[q.next];
    if (q.serve && !q.here && a.v < .05f && h.m - m > 1 && h.m - m < (a.st == Traffic::T_YARD ? 55 : 36) && (a.st == Traffic::T_YARD ? q.blocked > 3 : a.halt == Traffic::H_BUS && a.haltLane == a.plan[0] && q.still > 5 && a.foe >= 0 && a.foe < Traffic::AG && traffic.ag[a.foe].bus >= 0 && traffic.ag[a.foe].halt == Traffic::H_BUS)) {
      h.m = m, a.haltS = a.s;  // another bus stands at the pole: the door opens behind it
    }
    if (!q.asked && h.m - m < 95) q.asked = true, q.serve = wants(q, h);
    if (q.bell || poleId(h) == waiting) q.serve = q.asked = true;
    const bool stands = a.v < .05f && (a.st == Traffic::T_YARD ? q.serve && h.m - m < 1 : a.halt == Traffic::H_BUS && a.haltLane == a.plan[0] && a.haltS - a.s < 1.3f && fabsf(h.m - m) < 6);  // not still at the one before
    BusLook &o = gBusLook[q.gen];
    if (stands && !q.here) {
      q.here = true, q.going = false, q.dwell = 0;
      const uint32_t x = hash(h.trip * 7 + 3, h.k);
      q.need = poleId(h) == waiting ? 14 : 3.2f + (x % 5) * 1.1f;  // he may have to walk a bus's length to it, or all of a terminal
      if (a.car >= 0) noiseAt(SX_AIRBRAKE, a.p, .7f), noiseAt(SX_BUSDOOR, a.p, 1);
    }
    if (q.here) {
      q.dwell += dt;
      a.haltT = .5f;
      a.wait = 0;
      const double till = h.time || h.first ? h.dep : h.last ? 0 : h.dep - 15;
      if (q.dwell > q.need && q.clock >= till && !q.held) {
        if (!q.going && a.car >= 0) noiseAt(SX_BUSDOOR, a.p, .9f, .93f);
        q.going = true;
      }
      q.open = clampf(q.open + (q.going ? -dt : dt) / .9f, 0, 1);
      if (q.going && q.open <= 0) {
        q.here = q.going = false;
        a.haltT = 0;
        pass(q);
      }
    }
    q.held = std::max(0.f, q.held - dt);
    o.door[0] = q.open, o.door[1] = q.open;
    q.stuck = a.st == Traffic::T_DRIVE && a.v < .3f && a.plan[1] < 0 && !q.here && !gMap.lane[a.plan[0]].link ? q.stuck + dt : 0;
    q.still = q.here || a.v > 2 ? 0 : a.v < .3f ? q.still + dt : q.still;
    q.creep = std::max(0.f, q.creep - dt);
    q.dares = q.blocked > 15 ? 10 : std::max(0.f, q.dares - dt);
    if (a.v < .3f && q.creep <= 0 && q.still > 25 && a.foe >= 2000 && a.foe < 3000) q.creep = 9;
    // held up by somebody who stands: it blows its horn, he backs off a little, and so does whoever is behind him. Of two buses the later one
    if (a.st == Traffic::T_DRIVE && q.still > 9 && (tick + k) % 90 == 0 && a.foe >= 0 && a.foe < Traffic::AG)
      if (auto &f = traffic.ag[a.foe]; f.on && f.st == Traffic::T_DRIVE && f.v < .1f && f.slow > 6 && f.back_ <= 0 && f.halt == Traffic::H_NONE && dot(f.dir, a.dir) < .7f && (f.bus < 0 || f.gen > a.gen)) {
        f.push = .8f;
        traffic.blow(a, .5f);
      }
    if (a.st == Traffic::T_DRIVE && q.still > 20 && (tick + k) % 90 == 0 && a.foe >= 1000)  // beside a parked car on a narrow street: whoever faces it there backs off
      for (auto &f : traffic.ag) {
        const vec3 e = flat(f.p - a.p);
        const float x = dot(e, a.dir);
        if (f.on && f.st == Traffic::T_DRIVE && f.v < .3f && f.wait > 8 && x > 0 && x < 34 && fabsf(dot(e, vec3{-a.dir.z, 0, a.dir.x})) < 5.5f && dot(f.dir, a.dir) < -.7f && f.halt == Traffic::H_NONE && f.back_ <= 0) f.push = .8f;
      }
    if (q.still > 35 && (tick + k) % 60 == 0) loosen(q.ag);
    a.A = q.late > 40 ? 1.45f : 1.15f;
    // off the street?
    if (a.st == Traffic::T_DRIVE && q.it + 1 < q.item.size() && q.item[q.it + 1] < 0 && !gMap.lane[a.plan[0]].link) {
      if (const float left = q.enter[q.it + 1] - m; left < 60) {
        if ((tick + k) % 12 == 0) q.clear = q.dares > 0 || free(q, raw(q, q.enter[q.it + 1] + 1), a);
        q.blocked = left < 3 && a.v < .1f ? q.blocked + dt : 0;
        if ((left < .4f || (left < 9 && q.still > 4 && q.clear)) && !q.here) {  // its lane may end a little before
          q.it++, q.m = q.enter[q.it];
          a.st = Traffic::T_YARD, a.halt = Traffic::H_NONE, a.haltLane = -1;
          q.slip = a.F - line(q, q.m), q.slip.y = 0, q.blocked = 0;
        }
      }
    }
  }
  // Cars that wait for each other for ever would hold it up for ever: one of them that nobody sees goes, the one furthest on first.
  void loosen(int me) {
    int l[48] = {me}, n = 1;
    for (int k = 0; k < n; k++)
      for (int o : {traffic.ag[l[k]].foe, traffic.ag[l[k]].whom})
        if (o >= 0 && o < Traffic::AG && n < 48 && traffic.ag[o].on && traffic.ag[o].v < .5f && std::find(l, l + n, o) == l + n) l[n++] = o;
    while (--n > 0) {
      Agent &o = traffic.ag[l[n]];
      const vec3 e = o.p - mcam.eye;
      const bool front = dot(flat(e), flat(hero.look)) > .3f * len(flat(e)) * len(flat(hero.look));
      if (o.bus >= 0 || o.st != Traffic::T_DRIVE || o.wait < 20 || len(e) < 5 || (front && len(e) < Traffic::SIGHT && ::W.clear(mcam.eye, o.p + vec3{0, 1.2f, 0}))) continue;
      say("lets one go", run[traffic.ag[me].bus], o);
      return traffic.drop(o);
    }
  }
  void pass(Run &q) {  // that stop is behind it
    const Halt was = q.stop[q.next];
    if (poleId(was) == waiting) called.insert({was.trip, q.date});
    const uint32_t seats = was.last ? 0 : gBusLook[q.gen].seats;
    q.next++;
    q.asked = q.serve = q.bell = false;
    if (q.turns && !q.keep) q.next = q.stop.size();
    if (!was.last || q.next >= q.stop.size()) return;
    more(q), sign(q, seats);
    if (!q.keep && street(q.stop[q.next].trip) && q.stop[q.next].dep - q.clock > 240) q.next = q.stop.size();  // the driver takes his break elsewhere
  }
  bool find(Run &q, const Agent &a) const {  // on which part of its way is it?
    const int h = halfOf(a.plan[0]);
    for (size_t o = 0; o < 14; o++)
      for (int s : {1, -1})
        if (const long i = (long)q.it + s * (long)o; i >= 0 && i < (long)q.item.size() && q.item[i] == h) return q.it = (size_t)i, true;
    return false;
  }
  void leave(Run &q, Agent &a) {
    say("out of sight", q, a);
    traffic.drop(a);
    q.on = false;
  }
  static void empty(uint32_t gen) {
    BusLook &o = gBusLook[gen];
    o.no = "", o.to = "NOT IN SERVICE", o.seats = 0, o.door[0] = o.door[1] = 0, o.seen = gTime;
  }
  struct Had {
    uint32_t gen = 0;
    int trip = -1, date = 0;
  } had;  // the bus he took from its driver, and what it was doing
  void taken(int trip, int date) {  // the player drives that one
    gone.insert({trip, date});
    for (auto &q : run)
      if (q.on && q.to() && q.to()->trip == trip && !q.keep && !Traffic::seen(traffic.ag[q.ag].p, Traffic::SIGHT)) leave(q, traffic.ag[q.ag]);
  }
  void astray(Run &q, Agent &a) {  // no way on: out of service, and off as anybody else
    say("astray", q, a);
    if (a.st == Traffic::T_YARD && q.item[q.it] < 0) {
      if (len(flat(a.p - hero.p)) > 30 && !Traffic::seen(a.p, Traffic::SIGHT)) leave(q, a);
      return;
    }
    if (const Halt *h = q.to()) gone.insert({h->trip, q.date});
    empty(q.gen);
    a.bus = -1, a.halt = Traffic::H_NONE, a.haltLane = -1, a.latT = 0;
    q.on = false;
    if (a.st == Traffic::T_DRIVE) traffic.extend(a, 0);
  }

  // ---- lanes and stops, for ponder() ----
  bool mind(int i, float dt) {
    Agent &a = traffic.ag[i];
    Run &q = run[a.bus];
    const Lane &l = gMap.lane[a.plan[0]];
    if (l.link || a.panic > 0) return false;
    if (q.item[q.it] != halfOf(a.plan[0])) return false;
    const float m = metre(q, a);
    const Halt *h = q.to();
    const float D = h ? h->m - m : 1e9f;
    const int right = lanes[q.item[q.it]].back();
    if (h && q.serve && a.halt == Traffic::H_NONE && D > -2.2f && D < std::max(45.f, a.v * a.v / 2.6f + 15)) {
      int to = -1;
      if (h->item == (int)q.it) {
        if (a.plan[0] == right || D < 11) to = a.plan[0];
      } else if (h->item == (int)q.it + 1 && a.plan[2] >= 0 && a.plan[2] == lanes[q.item[q.it + 1]].back())
        to = a.plan[2];
      if (to >= 0) {
        a.halt = Traffic::H_BUS, a.haltLane = to, a.haltT = 1;
        a.haltS = along(q, h->item, to, h->m);
        a.haltLat = gMap.lane[to].right >= 0 ? 0 : std::max(0.f, gMap.road[gMap.lane[to].road].hw - gMap.aside(to, a.haltS) - VEH[VK_BUS].half.z - .3f);
        if (const TownRoad &t = gTown.road[gMap.lane[to].road]; t.bike[gMap.lane[to].against].kind == 3) a.haltLat = traffic.kerbRoom(a, to, a.haltS, a.haltLat);
      }
    }
    if (a.halt != Traffic::H_NONE || (fabsf(a.lat - a.latT) > .5f && q.stuck < 5)) return false;
    const bool leaves = q.it + 1 < q.item.size() && q.item[q.it + 1] < 0;
    const float left = leaves ? q.enter[q.it + 1] - m : q.base[q.it] + q.half[q.it] - m;
    const int me = bit(a.plan[0]), want = h && q.serve && h->item == (int)q.it && D > 0 && D < 170 ? bit(right) : left < 280 && !(q.ok[q.it] & me) ? q.ok[q.it] : 0;
    if (!want || want & me) return false;
    int side = 0, far_ = 99;  // the nearest of them
    for (int b = 0; b < 8; b++)
      if (want >> b & 1) {
        const int o = (b == 7 ? -1 : b) - (l.bay ? -1 : l.idx);
        if (o && abs(o) < far_) far_ = abs(o), side = o;
      }
    const int to = side > 0 ? l.right : l.left >= 0 ? l.left : gMap.bayOf[q.item[q.it]];
    if (to < 0 || !side) return false;
    if (traffic.change(i, to, -99)) return true;
    a.askLane = to, a.sig = side > 0 ? VL_RIGHT : VL_LEFT, a.sigT = 1;
    if (left < 26 && q.stuck > 5) {  // he has asked long enough: slowly over, everybody sees him
      const Lane &t = gMap.lane[to];
      vec3 p, d;
      float s = clampf(a.s / l.len * t.len, .5f, t.len - .5f);
      traffic.eval(to, s, p, d);
      s = clampf(s + dot(a.F - p, d), .5f, t.len - .5f);
      traffic.eval(to, s, p, d);
      if (fabsf(dot(a.F - p, vec3{-d.z, 0, d.x})) > (q.stuck > 14 ? 14 : 5)) return false;  // after long waiting it turns from where it is, over the lanes beside it
      q.stuck = 0;
      a.plan[0] = to, a.s = s, a.lat = dot(a.F - p, vec3{-d.z, 0, d.x}), a.latT = 0, a.askLane = -1, a.back[0] = a.back[1] = -1, a.squeeze = 5;
      traffic.extend(a, 0);
      traffic.sort();
      return true;
    }
    return false;
  }
  int way(const Agent &a, int slot) {  // see busWay
    const Run &q = run[a.bus];
    size_t i = q.it;
    for (int k = 0; k <= slot; k++) {
      if (a.plan[k] < 0) return -1;
      if (gMap.lane[a.plan[k]].link) continue;
      if (k || q.item[i] != halfOf(a.plan[k])) i++;
    }
    if (gMap.lane[a.plan[0]].link && i > q.it + 1 && slot < 2) i = q.it + 1;
    if (i + 1 >= q.item.size() || q.item[i] != halfOf(a.plan[slot]) || q.item[i + 1] < 0) return i + 1 >= q.item.size() || q.item[i] == halfOf(a.plan[slot]) ? -1 : -1;
    int best = -1;
    float bs = -1;
    const auto &on = lanes[q.item[i + 1]];
    bool halts = false;
    for (size_t k = q.next; k < q.stop.size() && k < q.next + 3; k++) halts |= q.stop[k].item == (int)i + 1 && q.stop[k].m < q.enter[i + 1] + 130;
    for (auto *v : {&gMap.lane[a.plan[slot]].next, &gMap.lane[a.plan[slot]].bus})
      for (int k : *v) {
        const int b = gMap.lane[k].next[0];
        if (halfOf(b) != q.item[i + 1] || gMap.lane[b].counter) continue;
        const float s = (q.ok[i + 1] & bit(b) ? 4 : gMap.lane[b].bay ? -.5f : 0) + (halts && !on.empty() && b == on.back() ? 5 : 0) + (gMap.lane[b].bay ? 0 : .1f * gMap.lane[b].idx);
        if (s > bs) bs = s, best = k;
      }
    return best;
  }
  float goes(const Agent &a, float post) const {
    const Run &q = run[a.bus];
    float v = q.late > 45 ? post + 5 : q.late > 10 ? post + 1 : q.late > -15 ? post - 3 : post * std::max(.7f, .94f + q.late * .004f);
    if (q.it + 1 < q.item.size() && q.item[q.it + 1] < 0)
      if (const float d = q.enter[q.it + 1] - q.m; d < 90) v = std::min(v, sqrtf(16 + 2 * 1.1f * std::max(0.f, d - 1)) * 3.6f);
    return std::max(v, 14.f);
  }
  // ---- where there are no lanes ----
  void yard(int i, float dt) {
    Agent &a = traffic.ag[i];
    if (a.bus < 0) return void(len(flat(a.p - hero.p)) > 30 && !Traffic::seen(a.p, Traffic::SIGHT) ? traffic.drop(a) : (void)0);
    Run &q = run[a.bus];
    const VehSpec &sp = VEH[VK_BUS];
    const float nose = sp.half.x - sp.axF;
    a.age += dt, a.sigT = std::max(0.f, a.sigT - dt);
    while (q.it + 1 < q.item.size() && q.item[q.it + 1] < 0 && q.m >= q.enter[q.it + 1]) q.it++;
    float top = 6;
    const vec3 p0 = line(q, q.m), p1 = line(q, q.m + 5), p2 = line(q, q.m + 10);
    const vec3 d0 = norm(flat(p1 - p0) + vec3{1e-5f, 0, 0}), d1 = norm(flat(p2 - p1) + vec3{1e-5f, 0, 0});
    if (const float c = dot(d0, d1); c < .96f) top = lerp(2.6f, 5, sat(c));
    if (q.dares > 0) top = std::min(top, 2.f);
    float want = a.v < top ? a.A * (1 - powf(a.v / top, 4)) : -1.5f;
    if (const Halt *h = q.to(); h && q.serve && h->m > q.m - 2) want = std::min(want, q.here ? -1.f : halt(std::max(0.f, h->m - q.m), a.v));
    if (q.next >= q.stop.size()) want = std::min(want, halt(std::max(0.f, q.len - q.m), a.v));
    const bool joins = q.it + 1 < q.item.size() && q.item[q.it + 1] >= 0;
    const float J = joins ? q.enter[q.it + 1] - q.m : 1e9f;
    if (J < 40 && J > 2) {
      if ((tick + i) % 12 == 0) q.clear = q.dares > 0 || free(q, raw(q, q.enter[q.it + 1] + 1), a);
      if (!q.clear) want = std::min(want, halt(std::max(0.f, J - nose - 3.5f), a.v));
    }
    // whatever stands before it
    bool parked = false;  // a vehicle that stands
    int by = -1;
    const auto look_ = [&](float far_, float side) {
      float gap = 99;
      parked = false;
    for (float s = 1; s < far_; s += 1.5f) {
      const vec3 on = line(q, q.m + s), d = norm(flat(line(q, q.m + s + 1) - on) + vec3{1e-5f, 0, 0}), p = on + vec3{d.z, 0, -d.x} * lerp(q.side, side, sat(s / 9));
      const int x0 = (int)floorf((p.x - 8) / 20), x1 = (int)floorf((p.x + 8) / 20), z0 = (int)floorf((p.z - 8) / 20), z1 = (int)floorf((p.z + 8) / 20);
      for (int x = x0; x <= x1; x++)
        for (int z = z0; z <= z1; z++)
          for (int o = traffic.cell[(x & 31) * 32 + (z & 31)]; o >= 0; o = traffic.ob[o].next) {
            const auto &b = traffic.ob[o];
            if (b.who == i || b.who == 1000 + a.car || fabsf(b.p.y - p.y) > 3 || dot(flat(b.p - a.p), a.dir) < 1 || (q.dares > 0 && b.who >= 2000 && b.who < 3000)) continue;
            if (deep(p, d, .8f, sp.half.z + .15f, b.p, b.f, b.hx, b.hz) > 0) {
              if (s - nose < gap) by = b.who, parked = b.who < 2000 && len(b.v) < .3f;
              gap = std::min(gap, s - nose);
            }
          }
      if (gap < 99) break;
    }
    return gap;
    };
    const float sight = 14 + a.v * 1.6f + nose, gap = look_(sight, q.sideT), keeps = parked ? 9.5f : 1.6f;  // room to swing out behind it
    a.foe = gap < 99 ? by : -1;
    if (by >= 0 && by < Traffic::AG && gap < 99 && q.blocked > 12 && (tick + i) % 90 == 0)  // a queue across its way: it leaves a gap
      if (auto &f = traffic.ag[by]; f.bus < 0 && f.st == Traffic::T_DRIVE && f.v < .1f && f.back_ <= 0) f.push = .8f, traffic.blow(a, .4f);
    if (!((tick + i) % 30)) {  // round it, if it stands and there is room beside it
      if (q.sideT != 0 && look_(sight + 14, 0) > 90 && q.m > q.passed) q.sideT = 0;
      if (gap < 99 && q.blocked > 5)
        for (float o : {3.4f, -3.4f, 4.6f, -4.6f})
          if (const vec3 up{0, 1.2f, 0}; look_(sight + 20, o) > 90 && ::W.clear(p0 + up, line(q, q.m + 14) + vec3{d0.z, 0, -d0.x} * (o * 1.4f) + up)) {
            q.sideT = o, q.passed = q.m + 22;
            break;
          }
    }
    q.side += clampf(q.sideT - q.side, -.35f * a.v * dt, .35f * a.v * dt);
    if (gap < 99) want = std::min(want, halt(std::max(0.f, gap - keeps), a.v));
    q.blocked = a.v < .1f && !q.here && a.age > 3 ? q.blocked + dt : 0;
    a.acc += clampf(want - a.acc, -26 * dt, 9 * dt);
    a.v = std::max(0.f, a.v + a.acc * dt);
    if (a.v < .1f && want <= 0) a.v = 0, a.acc = std::max(a.acc, 0.f);
    const float go = a.v * dt;
    q.m = std::min(q.m + go, q.len), a.odo += go;
    q.slip = q.slip * std::max(0.f, 1 - go / 7);
    const vec3 was = a.dir;
    a.F = line(q, q.m) + q.slip + vec3{d0.z, 0, -d0.x} * q.side;
    a.F.y = gTown.lift(a.F.x, a.F.z);
    const float wb = sp.axF - sp.axR;
    a.T.y = gTown.lift(a.T.x, a.T.z);
    vec3 e = a.F - a.T;
    const float h = std::max(.1f, len(flat(e))), r_ = wb / sqrtf(1 + (e.y / h) * (e.y / h));
    a.T = {a.F.x - e.x / h * r_, a.T.y, a.F.z - e.z / h * r_};
    a.dir = norm(a.F - a.T);
    a.p = a.T - a.dir * sp.axR;
    a.steer = damp(a.steer, clampf(wrapPi(atan2f(d0.z, d0.x) - atan2f(a.dir.z, a.dir.x)), -sp.steer, sp.steer), 6, dt);
    a.roll = damp(a.roll, 0, 6, dt), a.dive = damp(a.dive, 0, 6, dt);
    (void)was;
    const float turn = d0.x * d1.z - d0.z * d1.x;
    a.lights = (a.acc < -.4f || a.v < .05f ? VL_BRAKE : 0) | (gEnv.dim() ? VL_HEAD : 0) | (joins && J < 30 ? (turn < -.1f ? VL_LEFT : VL_RIGHT) : 0);
    if (!joins || q.m < q.enter[q.it + 1] + 6) return;
    // on the street again
    const int half = q.item[q.it + 1];
    if (lanes[half].empty()) return;
    int l = lanes[half].back();
    float best = 1e9f, s = 0;
    for (int c : lanes[half]) {
      if (!(q.ok[q.it + 1] & bit(c)) && q.ok[q.it + 1]) continue;
      const float at = along(q, q.it + 1, c, q.m);
      if (const float d = len(flat(gMap.at(c, at) - a.F)); d < best) best = d, l = c, s = at;
    }
    vec3 p, d;
    traffic.eval(l, s, p, d);
    s = clampf(s + dot(a.F - p, d), .1f, gMap.lane[l].len - .1f);
    traffic.eval(l, s, p, d);
    q.it++;
    a.st = Traffic::T_DRIVE, a.plan[0] = l, a.back[0] = a.back[1] = -1, a.s = s, a.lat = dot(a.F - p, vec3{-d.z, 0, d.x}), a.latV = 0, a.latT = 0, a.halt = Traffic::H_NONE, a.haltLane = -1;
    a.F.y = p.y, a.ticket = ++traffic.tickets, a.at = traffic.tick, a.wait = 0;
    traffic.extend(a, 0);
  }
};
static Buses buses;
static int busWay(const Traffic::Agent &a, int slot) { return buses.way(a, slot); }
static float busGoes(const Traffic::Agent &a, float post) { return buses.goes(a, post); }
static bool busMind(int i, float dt) { return buses.mind(i, dt); }
static void busYard(int i, float dt) { buses.yard(i, dt); }
static float busHold(const Traffic::Agent &a) {
  const Buses::Run &q = buses.run[a.bus];
  return q.clear || q.it + 1 >= q.item.size() || q.item[q.it + 1] >= 0 ? 99 : q.enter[q.it + 1] - q.m - 1;
}
static void busBack(Traffic::Agent &a) {
  Buses::Run &q = buses.run[a.bus];
  q.here = q.going = false, q.open = 0;
  if (!buses.find(q, a)) buses.astray(q, a);
}
static bool busCreeps(const Traffic::Agent &a) { return buses.run[a.bus].creep > 0; }
static void busStep(float dt) { buses.step(dt); }
static void busFill() {
  for (auto &q : buses.run)
    if (q.on && !(traffic.ag[q.ag].on && traffic.ag[q.ag].gen == q.gen)) buses.say("swept away", q, traffic.ag[q.ag]), q.on = false;
  buses.around(true);
}
