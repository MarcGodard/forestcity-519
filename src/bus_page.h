// ============================================================================
//  20c. LOOKING UP THE BUS
//     On the big map (M) the key T turns the buses on: every route in its
//     colour, their stops with number and name, when the next ones come, a
//     route by itself, and the way from here to any place on foot and by bus.
//     The plan is kept: a pin leads to the stop, on board the ride tells where
//     to get off. The phone (T) shows the stops close by and opens this.
// ============================================================================
struct BusPage {
  static constexpr float FOOT = 1.35f, ROUND = 1.28f;  // m/s on foot; how much longer a way is than the straight line
  bool on = false, wants = false;  // on: the map shows buses; wants: the phone asks for it
  int route = -1, stop = -1;       // what he has picked: one of transit.route, of transit.stop
  struct Leg {
    bool ride;
    int from, to;  // stops, -1: where he is, where he wants to go
    int trip = -1, date = 0, a = 0, b = 0;  // which stops of its way
    double dep, arr;
    vec2 p, q;
  };
  struct Plan {
    std::vector<Leg> leg;
    double dep = 0, arr = 0;
  };
  std::vector<Plan> plan;
  size_t at = 0;
  bool asked = false;  // a trip has been looked for
  vec2 goal{0, 0};
  std::string goalName;
  // the one he follows
  Plan go;
  size_t step = 0;
  bool follows = false;
  float nearest = 1e9f;  // how near he has been to where this leg begins or ends
  bool rode = false;     // on a bus until now
  int at_ = -1;
  float replanT = 0;

  // ---- how to get there ----
  struct Day {
    int date = -1;
    std::vector<std::vector<int>> trip;           // by way: those of that day, by departure
    std::vector<std::vector<std::vector<int>>> t;  // when each of them leaves its stops
  };
  Day day[2];
  Day &of(int date) {
    for (auto &d : day)
      if (d.date == date) return d;
    Day &d = day[day[0].date > day[1].date];
    d = Day();
    d.date = date;
    d.trip.resize(transit.way.size()), d.t.resize(transit.way.size());
    for (size_t w = 0; w < transit.way.size(); w++)
      for (int t : transit.way[w].trip)
        if (transit.runs(t, date)) {
          const auto &p = transit.prof[transit.trip[t].prof];
          std::vector<int> o{transit.trip[t].t0};
          for (size_t k = 0; k + 1 < p.size() + 1 && k + 1 <= p.size(); k += 2) o.push_back(o.back() + p[k] + p[k + 1]);
          d.trip[w].push_back(t), d.t[w].push_back(std::move(o));
        }
    return d;
  }
  static float walk(vec2 a, vec2 b) { return len(a - b) * ROUND / FOOT; }
  // Earliest arrival with one ride, two, three (rounds after Delling, Pajor and Werneck): out of each round the way that is quicker than all before.
  std::vector<Plan> find(vec2 from, vec2 to, double now) {
    const size_t N = transit.stop.size();
    const double NEVER = 1e18;
    struct Was {
      int stop = -1, trip = -1, date = 0, a = 0, b = 0;
      double dep = 0;
      int foot = -1;  // on foot from that stop first
    };
    std::vector<std::vector<double>> best(4, std::vector<double>(N, NEVER));
    std::vector<std::vector<Was>> was(4, std::vector<Was>(N));
    std::vector<char> hot(N, 0);
    for (size_t i = 0; i < N; i++)
      if (const float w = walk(from, transit.stop[i].p); w < 1300) best[0][i] = now + w, hot[i] = 1;
    const int today = (int)floor(now / Transit::DAY);
    std::vector<Plan> out;
    double reach = now + walk(from, to);
    for (int r = 1; r < 4; r++) {
      best[r] = best[r - 1];
      std::vector<char> next(N, 0);
      for (size_t w = 0; w < transit.way.size(); w++) {
        const auto &s = transit.way[w].stop;
        bool any = false;
        for (auto &q : s) any |= hot[q.stop];
        if (!any) continue;
        for (int date : {today - 1, today}) {
          const Day &d = of(date);
          const auto &T = d.t[w];
          if (T.empty()) continue;
          const double base = date * (double)Transit::DAY;
          int cur = -1, a = 0;
          for (size_t k = 0; k < s.size(); k++) {
            const int st = s[k].stop;
            if (cur >= 0 && s[k].off && !s[k].skip)
              if (const double t = base + T[cur][k]; t < best[r][st] && t < reach) best[r][st] = t, was[r][st] = {s[a].stop, d.trip[w][cur], date, a, (int)k, base + T[cur][a], -1}, next[st] = 1;
            if (hot[st] && s[k].on && !s[k].skip && k + 1 < s.size()) {
              const double from_ = best[r - 1][st] + (r > 1 ? 45 : 20) - base;
              int c = cur;
              for (int i = 0; i < (int)T.size(); i++)
                if (T[i][k] >= from_ && (c < 0 || T[i][k] < T[c][k])) c = i;
              if (c != cur) cur = c, a = (int)k;
            }
          }
        }
      }
      // over to other stops on foot
      std::vector<std::pair<int, double>> came;
      for (size_t i = 0; i < N; i++)
        if (next[i]) came.push_back({(int)i, best[r][i]});
      for (auto &c : came)
        for (size_t i = 0; i < N; i++) {
          if (fabsf(transit.stop[i].p.x - transit.stop[c.first].p.x) > 330 || (int)i == c.first) continue;
          const float d = len(transit.stop[i].p - transit.stop[c.first].p);
          if (d > 330) continue;
          if (const double t = c.second + d * ROUND / FOOT; t < best[r][i]) best[r][i] = t, was[r][i] = {c.first, -1, 0, 0, 0, 0, c.first}, next[i] = 1;
        }
      int end = -1;
      double arr = reach;
      for (auto &c : came)
        if (const double t = c.second + walk(transit.stop[c.first].p, to); t < arr - 30 && walk(transit.stop[c.first].p, to) < 1500) arr = t, end = c.first;
      if (end >= 0) {
        Plan p;
        p.arr = reach = arr;
        std::vector<Leg> l{{false, end, -1, -1, 0, 0, 0, best[r][end], arr, transit.stop[end].p, to}};
        int s = end, q = r;
        bool ok = true;
        while (q > 0 && ok) {
          while (q > 0 && best[q - 1][s] <= best[q][s] && was[q][s].stop < 0) q--;
          if (!q) break;
          const Was w = was[q][s];
          if (w.stop < 0) { ok = false; break; }
          if (w.foot >= 0) {
            l.push_back({false, w.stop, s, -1, 0, 0, 0, best[q][w.stop], best[q][s], transit.stop[w.stop].p, transit.stop[s].p});
            s = w.stop;
            continue;
          }
          l.push_back({true, w.stop, s, w.trip, w.date, w.a, w.b, w.dep, w.date * (double)Transit::DAY + transit.when(w.trip, w.b, false), transit.stop[w.stop].p, transit.stop[s].p});
          s = w.stop, q--;
          ok = l.size() < 12;
        }
        if (ok) {
          const float foot = walk(from, transit.stop[s].p);
          const double first = l.back().ride ? l.back().dep : now + foot;
          l.push_back({false, -1, s, -1, 0, 0, 0, std::max(now, first - foot - 60), first, from, transit.stop[s].p});
          p.leg.assign(l.rbegin(), l.rend());
          p.dep = p.leg[0].dep;
          for (size_t i = 0; i < p.leg.size(); i++)  // to the very pole
            if (const Leg &e = p.leg[i]; e.ride) {
              const auto &w = transit.way[transit.trip[e.trip].way];
              if (const TownStop *b = poleOf(w, e.a)) p.leg[i].p = {b->p.x, b->p.z}, i ? void(p.leg[i - 1].q = p.leg[i].p) : void();
              if (const TownStop *b = poleOf(w, e.b)) p.leg[i].q = {b->p.x, b->p.z}, i + 1 < p.leg.size() ? void(p.leg[i + 1].p = p.leg[i].q) : void();
            }
          out.push_back(p);
        }
      }
      hot = next;
    }
    return out;
  }
  void seek(vec2 to, const std::string &name) {
    goal = to, goalName = name, asked = true, route = stop = -1, at = 0;
    const vec2 from{hero.p.x, hero.p.z};
    plan = find(from, to, Transit::now());
    if (!plan.empty()) {  // and the next one after the quickest
      const double t = plan.back().leg[1].dep;
      for (auto &p : find(from, to, t + 60 - walk(from, plan.back().leg[1].p)))
        if (p.arr > plan.back().arr + 60 && plan.size() < 4) {
          plan.push_back(p);
          break;
        }
    }
    std::sort(plan.begin(), plan.end(), [](const Plan &a, const Plan &b) { return a.arr < b.arr; });
  }
  static std::string line(const Leg &l) { return l.trip < 0 ? "" : transit.way[transit.trip[l.trip].way].no; }

  // ---- following it ----
  void take(const Plan &p) {
    go = p, step = 0, follows = true, at_ = -1, rode = false, replanT = 0;
    gDash.say("YOUR TRIP", "There at " + Transit::clock(p.arr), 0x7af08a, 3);
  }
  void stopIt() {
    if (follows) gDash.pinOn = false;
    follows = false, buses.mine = Buses::Mine();
  }
  void tick(float dt) {
    buses.follow = follows, buses.mine = Buses::Mine();
    if (!follows) return;
    if (hero.dead || hero.busted || hero.riding() || step >= go.leg.size()) return stopIt();
    const Leg &l = go.leg[step];
    const double now = Transit::now();
    replanT -= dt;
    const auto far_ = [](vec2 p) { return len(vec2{hero.p.x, hero.p.z} - p); };
    if (riding.on) rode = true, at_ = -1;  // where he is on foot counts anew from where he gets off
    else if (rode) {
      rode = false;
      if (l.ride && far_(l.q) < 70) return void(step++);
      replanT = 0;
      return again();  // too early, too late, or out of another bus
    }
    const auto next_ = [&](const Leg &r) { buses.mine = {r.from, r.to, r.trip, r.date, r.a, r.dep, {r.p.x, gTown.lift(r.p.x, r.p.y), r.p.y}}; };
    if (l.ride) next_(l);
    if (!riding.on) {  // forgotten: the clock is not to go at life's pace for it for ever
      const float d = len(vec2{hero.p.x, hero.p.z} - (l.ride ? l.p : l.q));
      if (at_ != (int)step) at_ = (int)step, nearest = d;
      nearest = std::min(nearest, d);
      if (d > nearest + 160) return gDash.hint("You have left your bus trip", 4), stopIt();
    }
    if (l.ride) {
      if (riding.on) {
        const Buses::Run *q = riding.bus();
        const Buses::Halt *h = q ? q->to() : nullptr;
        bool goes = false, was = false;
        if (h)
          for (size_t i = 0; i < q->stop.size(); i++) (i < q->next ? was : goes) |= q->stop[i].stop == l.to;
        gDash.pinOn = true, gDash.pin = {l.q.x, gTown.lift(l.q.x, l.q.y), l.q.y};
        if (h && h->stop == l.to && !q->here && !q->bell && !riding.open) gDash.hint("Your stop is next. [E] ring the bell", .2f);
        else if (h && h->stop == l.to && !q->here) gDash.hint("Your stop is next", .2f);
        if (h && !goes && !riding.open && !(q->here && !q->going)) gDash.hint(std::string(was ? "You missed your stop. " : "This bus does not go to your stop. ") + (q->bell ? "Get off at the next one" : "[E] ring the bell"), .2f);
        return;
      }
      if (len(vec2{hero.p.x, hero.p.z} - l.p) > 130 || now > l.dep + (buses.comes() ? 1200 : 240)) again();
      return;
    }
    if (riding.on) {  // on board before he was at the pole
      const Buses::Run *q = riding.bus();
      if (step + 1 < go.leg.size() && go.leg[step + 1].ride && q && (next_(go.leg[step + 1]), buses.serves(*q))) step++;
      return;
    }
    gDash.pinOn = true, gDash.pin = {l.q.x, gTown.lift(l.q.x, l.q.y), l.q.y};
    const float d = len(vec2{hero.p.x, hero.p.z} - l.q);
    if (l.to < 0 && d < 22) return gDash.say("YOU ARE THERE", goalName, 0x7af08a, 3), stopIt();
    if (l.to >= 0 && d < 9) step++;
    else if (step + 1 < go.leg.size() && now > go.leg[step + 1].dep + 60) again();
  }
  void again() {  // missed: from here, now
    if (replanT > 0) return;
    at_ = -1;
    replanT = 6;
    auto p = find({hero.p.x, hero.p.z}, goal, Transit::now());
    if (p.empty()) {
      if (len(vec2{hero.p.x, hero.p.z} - goal) > 25) go.leg = {{false, -1, -1, -1, 0, 0, 0, Transit::now(), Transit::now() + walk({hero.p.x, hero.p.z}, goal), {hero.p.x, hero.p.z}, goal}}, step = 0;
      return;
    }
    go = p.back(), step = 0;
    gDash.hint("Another way: " + line(go.leg[1]) + " at " + Transit::clock(go.leg[1].dep), 4);
  }
  std::string now_() const {  // in one line, for the phone and the card
    if (!follows || step >= go.leg.size()) return "";
    const Leg &l = go.leg[step];
    const float d = len(vec2{hero.p.x, hero.p.z} - l.q);
    if (l.ride) return riding.on ? "Get off at " + transit.stop[l.to].name : "Take the " + line(l) + " at " + Transit::clock(l.dep);
    return l.to < 0 ? "On foot to " + goalName + fmt(", %.0f m", d) : fmt("Walk %.0f m to stop %d", d, transit.stop[l.to].code) + (step + 1 < go.leg.size() ? ": " + line(go.leg[step + 1]) + " at " + Transit::clock(go.leg[step + 1].dep) : "");
  }

  // ---- on the map ----
  std::vector<std::vector<vec2>> shape;            // of each way
  std::vector<std::vector<int>> ways;              // of each route: those with trips, the commonest first
  void build() {
    if (!shape.empty()) return;
    ways.resize(transit.route.size());
    for (size_t w = 0; w < transit.way.size(); w++) {
      std::vector<vec2> p;
      const auto &q = transit.way[w];
      for (float m = 0; m < q.len; m += 9) {
        const vec2 a = transit.place(q, m);
        while (p.size() > 1) {  // straight on: the point between can go
          const vec2 u = norm(p.back() - p[p.size() - 2] + vec2{1e-6f, 0}), v = a - p[p.size() - 2];
          if (fabsf(u.x * v.y - u.y * v.x) > 1.2f || dot(u, v) < 0) break;
          p.pop_back();
        }
        p.push_back(a);
      }
      p.push_back(transit.place(q, q.len));
      shape.push_back(p);
      ways[q.route].push_back((int)w);
    }
    for (auto &r : ways) std::stable_sort(r.begin(), r.end(), [](int a, int b) { return transit.way[a].trip.size() > transit.way[b].trip.size(); });
  }
  static unsigned ink_(int r) {  // the agency's colour, light enough for a dark map
    unsigned c = transit.route[r].ink;
    float m = std::max({(c >> 16) & 255, (c >> 8) & 255, c & 255}) / 255.f, k = m < .7f ? .7f / std::max(.1f, m) : 1;
    const auto f = [&](int s) { return (unsigned)std::min(255.f, ((c >> s) & 255) * k + (m < .7f ? 20 : 0)) << s; };
    return f(16) | f(8) | f(0);
  }
  void poly(const Chart::Eye &e, const std::vector<vec2> &p, float w, vec4 c) const {
    for (size_t i = 1; i < p.size(); i++) {
      const vec2 a = e.to(p[i - 1]), b = e.to(p[i]);
      if (std::max(a.x, b.x) < -9 || std::max(a.y, b.y) < -9 || std::min(a.x, b.x) > ink.W + 9 || std::min(a.y, b.y) > ink.H + 9) continue;
      ink.line(a, b, w, c);
    }
  }
  std::vector<vec2> part(const Leg &l) const {  // of its way
    const auto &w = transit.way[transit.trip[l.trip].way];
    std::vector<vec2> p;
    for (float m = w.stop[l.a].m; m < w.stop[l.b].m; m += 12) p.push_back(transit.place(w, m));
    p.push_back(transit.place(w, w.stop[l.b].m));
    return p;
  }
  int hover(const Chart::Eye &e, vec2 cur) const {
    int best = -1;
    float bd = 11;
    if (e.k < .1f && route < 0) return -1;
    for (size_t i = 0; i < transit.stop.size(); i++) {
      if (route >= 0 && std::find(transit.stop[i].routes.begin(), transit.stop[i].routes.end(), route) == transit.stop[i].routes.end()) continue;
      if (const float d = len(e.to(transit.stop[i].p) - cur); d < bd) bd = d, best = (int)i;
    }
    return best;
  }
  // Under the names.
  void under(const Chart::Eye &e) {
    if (!on || !transit.on) return;
    build();
    const float w = clampf(e.k * 9, 1.6f, 5);
    const bool trip = asked && !plan.empty();
    for (size_t r = 0; r < ways.size(); r++) {
      const bool mine = route == (int)r, dim = (route >= 0 && !mine) || trip || (stop >= 0 && std::find(transit.stop[stop].routes.begin(), transit.stop[stop].routes.end(), (int)r) == transit.stop[stop].routes.end());
      if (dim && (trip || route >= 0) && e.k > .5f) continue;
      const float o = (r % 5 - 2.f) * w * .55f;  // side by side where they share a street
      Chart::Eye k = e;
      k.mid = k.mid + vec2{o, o};
      for (int i : ways[r]) poly(k, shape[i], mine ? w + 2 : w, Ink::C(ink_((int)r), dim ? .16f : .92f));
    }
    if (route >= 0)
      for (int i : ways[route]) poly(e, shape[i], w + 1.5f, Ink::C(ink_(route)));
    if (trip)
      for (auto &l : plan[at].leg)
        if (l.ride) poly(e, part(l), 9, Ink::C(Ink::NIGHT, .8f)), poly(e, part(l), 6, Ink::C(ink_(transit.way[transit.trip[l.trip].way].route)));
        else {
          const vec2 a = e.to(l.p), b = e.to(l.q);
          const int n = std::max(1, (int)(len(b - a) / 9));
          for (int i = 0; i <= n; i++) ink.disc(a.x + (b.x - a.x) * i / n, a.y + (b.y - a.y) * i / n, 2.4f, Ink::C(0xffffff));
        }
    if (e.k < .1f && route < 0) return;
    const float R_ = clampf(e.k * 7, 2.2f, 6);
    for (size_t i = 0; i < transit.stop.size(); i++) {
      const auto &s = transit.stop[i];
      if (route >= 0 && std::find(s.routes.begin(), s.routes.end(), route) == s.routes.end()) continue;
      const vec2 q = e.to(s.p);
      if (q.x < -9 || q.y < -9 || q.x > ink.W + 9 || q.y > ink.H + 9) continue;
      ink.disc(q.x, q.y, R_ + 1.3f, Ink::C(Ink::NIGHT)), ink.disc(q.x, q.y, R_, Ink::C((int)i == stop ? Menu::MINT : 0xffffff, trip ? .5f : 1));
    }
  }
  // Panels, over everything.
  void over(const Chart::Eye &e, vec2 cur) {
    if (!on || !transit.on) return;
    const int today = gEnv.day - (gEnv.hour < 3);
    float x = 18, y = 78;
    const float w = 340;
    if (asked) return trips(x, y, w);
    const int rows = ((int)transit.route.size() + 7) / 8;
    const float step = std::min(36.f, 168.f / std::max(1, rows));
    chart.panel(x, y, w, 52 + rows * step);
    ink.text(FN_CAPS, 20, x + 14, y + 21, Ink::C(Menu::MINT), "BUSES");
    ink.fit(FN_BODY, 16, x + w - 14, y + 21, Ink::C(Menu::SOFT), std::string(Transit::kind(today)) + ", " + Env::date(today, false), w - 110, 1);
    for (int i = 0; i < (int)transit.route.size(); i++) {
      const float u = x + 12 + (i % 8) * 40, v = y + 42 + (i / 8) * step;
      Menu::spot(u - 2, v - 2, 40, step, 400 + i);
      const bool focus = chart.focus == 400 + i;
      if (focus || route == i) ink.box(u - 2, v - 2, 40, step, 6, Ink::C(Menu::MINT));
      ink.box(u, v, 36, step - 4, 5, Ink::C(focus ? Menu::MINT : route == i ? Menu::DARK : ink_(i)));
      ink.fit(FN_CAPS, 16, u + 18, v + step * .5f - 2, Ink::C(route == i && !focus ? Menu::MINT : Menu::DARK), transit.route[i].no, 34, 0);
    }
    y += 60 + rows * step;
    if (stop >= 0) return times(x, y, w);
    if (route >= 0) return about(x, y, w, today);
    if (chart.covered()) return;
    const int s = hover(e, cur);
    if (s >= 0) {
      const auto &q = transit.stop[s];
      std::string r;
      for (int k : q.routes) r += (r.empty() ? "" : ", ") + transit.route[k].no;
      const std::string a = fmt("%d  ", q.code) + q.name;
      const float tw = 300, hx = clampf(cur.x + 18, 18, ink.W - tw - 254);
      cur.y = std::max(124.f, cur.y);
      ink.box(hx, cur.y - 52, tw, 42, 5, Ink::C(Ink::NIGHT, .94f));
      ink.fit(FN_CAPS, 16, hx + 11, cur.y - 38, Ink::C(Menu::MINT), a, tw - 22);
      ink.fit(FN_BODY, 15, hx + 11, cur.y - 21, Ink::C(Menu::WHITE), r, tw - 22);
    }
  }
  void about(float x, float y, float w, int today) {
    const auto &l = ways[route];
    struct Row {
      std::string no, to;
      int n = 0, a = 1 << 30, b = 0;
    };
    std::vector<Row> o;
    for (int i : l) {
      const auto &q = transit.way[i];
      Row *r = nullptr;
      for (auto &k : o)
        if (k.no == q.no && k.to == q.to) r = &k;
      if (!r) o.push_back({q.no, q.to}), r = &o.back();
      for (int t : q.trip)
        if (transit.runs(t, today)) r->n++, r->a = std::min(r->a, transit.trip[t].t0), r->b = std::max(r->b, transit.trip[t].t0);
    }
    std::stable_sort(o.begin(), o.end(), [](const Row &a, const Row &b) { return a.n > b.n; });
    const float room = ink.H - 94 - y;
    const bool compact = o.size() * 34 > room;
    const float step = compact ? 22 : 34;
    if (o.size() * step > room) o.resize((size_t)(room / step));
    chart.panel(x, y, w, 16 + o.size() * step);
    float q = y + 17;
    for (auto &r : o) {
      ink.fit(FN_CAPS, 16, x + 14, q, Ink::C(Menu::MINT), r.no, 36);
      const std::string hours = !r.n ? "Not today" : r.n < 2 ? Env::clock(r.a / 3600.f) + ", once" : Env::clock(r.a / 3600.f) + " to " + Env::clock(r.b / 3600.f) + fmt(", %d buses", r.n);
      ink.fit(FN_BODY, 15, x + 58, q, Ink::C(Ink::PAPER), r.to, w - (compact ? 216 : 72));
      ink.fit(FN_BODY, 15, x + (compact ? w - 150 : 58), q + (compact ? 0 : 16), Ink::C(Menu::SOFT), hours, compact ? 138 : w - 72);
      q += step;
    }
  }
  double timesT = -1e18;
  int timesOf = -1;
  std::vector<Transit::Come> come;
  void times(float x, float y, float w) {
    const auto &s = transit.stop[stop];
    if (timesOf != stop || fabs(Transit::now() - timesT) > 30) timesOf = stop, timesT = Transit::now(), come = transit.next(stop, timesT, 11);
    chart.panel(x, y, w, 62 + std::max<size_t>(1, come.size()) * 24);
    ink.text(FN_CAPS, 20, x + 14, y + 22, Ink::C(Menu::MINT), fmt("%d", s.code));
    const float nw = ink.width(FN_CAPS, 20, fmt("%d", s.code)) + 24;
    ink.fit(FN_BODY, 16, x + nw, y + 22, Ink::C(Ink::PAPER), s.name, w - nw - 12);
    float q = y + 50;
    if (come.empty()) ink.text(FN_BODY, 15, x + 14, q, Ink::C(Ink::PAPER), "No bus within a day");
    for (auto &c : come) {
      const auto &v = transit.way[transit.trip[c.trip].way];
      ink.text(FN_CAPS, 16, x + 14, q, Ink::C(Menu::MINT), v.no);
      ink.fit(FN_BODY, 15, x + 56, q, Ink::C(Ink::PAPER), v.to, w - 140);
      ink.text(FN_BODY, 15, x + w - 14, q, Ink::C(Menu::SOFT), Transit::clock(c.t), 1);
      q += 24;
    }
  }
  void trips(float x, float y, float w) {
    auto destination = ink.fold(FN_BODY, 16, "To " + goalName, w - 32);
    const bool compact = destination.size() > 1;
    const float step = compact ? 37 : 42, ride = compact ? 39 : 44, walkStep = compact ? 22 : 26;
    float h = 0;
    if (plan.empty()) h = 34;
    else for (auto &l : plan[at].leg) h += l.ride ? ride : walkStep;
    const float room = ink.H - 76 - y - 78 - plan.size() * step - h - (plan.empty() ? 8 : 58);
    const int lines = 1 + std::max(0, (int)(room / 18));
    if ((int)destination.size() > lines) destination.resize(lines), destination.back() += "...";
    const float top = y + 78 + (destination.size() - 1) * 18, start = top + plan.size() * step;
    chart.panel(x, y, w, start - y + h + (plan.empty() ? 8 : 58));
    ink.text(FN_CAPS, 20, x + 16, y + 27, Ink::C(Menu::MINT), "BUS TRIPS");
    Menu::tab(310, x + w - 112, y + 9, 100, 36, chart.focus == 310, "ROUTES");
    for (size_t i = 0; i < destination.size(); i++)
      ink.fit(FN_BODY, 16, x + 16, y + 58 + i * 18, Ink::C(Menu::WHITE), destination[i], w - 32);
    if (plan.empty()) {
      const float foot = walk({hero.p.x, hero.p.z}, goal);
      ink.text(FN_BODY, 16, x + 16, start + 12, Ink::C(Menu::SOFT), foot < 1500 ? fmt("Walk in %.0f min", std::max(1.f, foot / 60)) : "No bus goes there now");
      return;
    }
    for (size_t i = 0; i < plan.size(); i++) {
      const Plan &p = plan[i];
      std::string r;
      for (auto &l : p.leg)
        if (l.ride) r += (r.empty() ? "" : ", ") + line(l);
      Menu::row(300 + i, x + 12, top + i * step, w - 24, step - 5, chart.focus == 300 + (int)i,
                Transit::clock(p.dep) + " to " + Transit::clock(p.arr), r, Menu::ACTION, 17, i == at);
    }
    float q = start + 15;
    for (auto &l : plan[at].leg) {
      if (l.ride) {
        ink.fit(FN_CAPS, 17, x + 14, q, Ink::C(Menu::MINT), line(l), 40);
        ink.fit(FN_BODY, 15, x + 58, q, Ink::C(Menu::WHITE), Transit::clock(l.dep) + "  " + transit.stop[l.from].name + fmt("  #%d", transit.stop[l.from].code), w - 72);
        ink.fit(FN_BODY, 15, x + 58, q + 19, Ink::C(Menu::SOFT), Transit::clock(l.arr) + "  off at " + transit.stop[l.to].name, w - 72);
        q += ride;
      } else {
        const int min = std::max(1, (int)roundf((float)(l.arr - l.dep) / 60));
        ink.text(FN_BODY, 16, x + 14, q, Ink::C(Menu::SOFT), fmt("Walk %d min", min) + (l.to < 0 ? " to destination" : fmt(" to stop %d", transit.stop[l.to].code)));
        q += walkStep;
      }
    }
    Menu::tab(311, x + 12, start + h + 6, w - 24, 40, chart.focus == 311, "TAKE THIS TRIP");
  }
  int choose(int id, int dx, int dy) const {
    if (asked) {
      if (plan.empty()) return 310;
      if (id < 300 || id >= 400) return 300 + at;
      int n = (int)plan.size(), i = id == 310 ? 0 : id == 311 ? n + 1 : id - 299;
      i = (i + dx + dy + n + 2) % (n + 2);
      return i == 0 ? 310 : i == n + 1 ? 311 : 299 + i;
    }
    const int n = (int)transit.route.size();
    if (!n) return 0;
    if (id < 400) return 400 + std::max(0, route);
    return 400 + (id - 400 + dx + 8 * dy + 9 * n) % n;
  }
  void select(int id) {
    if (id >= 400 && id - 400 < (int)transit.route.size()) {
      route = route == id - 400 ? -1 : id - 400;
      stop = -1;
    } else if (id == 310) asked = false, plan.clear(), chart.pick = 0;
    else if (id == 311 && at < plan.size()) take(plan[at]), on = false, chart.pick = 0;
    else if (id >= 300 && id - 300 < (int)plan.size()) at = id - 300, frame();
  }
  // The whole way between the panel and the legend.
  void frame() const {
    vec2 lo{std::min(hero.p.x, goal.x), std::min(hero.p.z, goal.y)}, hi{std::max(hero.p.x, goal.x), std::max(hero.p.z, goal.y)};
    const auto add = [&](vec2 p) { lo = {std::min(lo.x, p.x), std::min(lo.y, p.y)}, hi = {std::max(hi.x, p.x), std::max(hi.y, p.y)}; };
    if (at < plan.size())
      for (auto &l : plan[at].leg) {
        add(l.p), add(l.q);
        if (l.ride)
          for (vec2 p : part(l)) add(p);
      }
    chart.fit(lo, hi, 384, 110, ink.W - 274, ink.H - 108);
  }
  // One frame on the map with ENTER or a click. True: it was for the buses.
  bool press(const Chart::Eye &e, vec2 cur) {
    if (!on || !transit.on) return false;
    if (const int s = hover(e, cur); s >= 0) return stop = stop == s ? -1 : s, asked = false, plan.clear(), true;
    const vec2 w = e.back(cur);
    if (asked && !plan.empty() && len(e.to(goal) - cur) < 16) return take(plan[at]), on = false, true;
    std::string n = gMap.nameAt({w.x, gTown.lift(w.x, w.y), w.y});
    float bd = 14;
    vec2 to = w;
    for (auto &b : chart.fixed)
      if (b.name && chart.shown(b))
        if (const float d = len(e.to({b.p.x, b.p.z}) - cur); d < bd) bd = d, n = b.name, to = {b.p.x, b.p.z};
    if (gDash.pinOn && len(e.to({gDash.pin.x, gDash.pin.z}) - cur) < 16) to = {gDash.pin.x, gDash.pin.z};
    seek(to, n.empty() ? "that place" : n), frame();
    return true;
  }
  void toggle() { on = !on, route = stop = -1, asked = false, plan.clear(); }
  // For the phone: the stops around him, nearest first, each with its next bus.
  struct Nearby {
    int stop;
    float metres;
    int way;
    double when;
  };
  std::vector<Nearby> nearby;
  int requested = -1;
  void close() {
    std::vector<std::pair<float, int>> o;
    for (size_t i = 0; i < transit.stop.size(); i++)
      if (const float d = len(transit.stop[i].p - vec2{hero.p.x, hero.p.z}); d < 900 && !transit.stop[i].routes.empty()) o.push_back({d, (int)i});
    std::sort(o.begin(), o.end());
    nearby.clear();
    for (size_t i = 0; i < o.size() && nearby.size() < 5; i++) {
      const auto c = transit.next(o[i].second, Transit::now(), 1);
      nearby.push_back({o[i].second, o[i].first, c.empty() ? -1 : transit.trip[c[0].trip].way, c.empty() ? 0 : c[0].t});
    }
  }
};
static BusPage busPage;
static void busUnder(const Chart &c) { busPage.under(c.eye); }
static void busOver(const Chart &c) { busPage.over(c.eye, c.cur); }
static bool busPress(const Chart &c) { return busPage.press(c.view(), c.cur); }
static bool busShown() { return busPage.on; }
static bool busCan() { return transit.on; }
