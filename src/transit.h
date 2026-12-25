// ============================================================================
//  4d. THE BUSES' TIMETABLE
//     Every route, branch, stop and trip of the city's transit agency, out of
//     cities/<name>.bus (tools/city_transit.py makes it from the open schedule).
//     Where a bus is follows from the clock alone, so everybody in a shared
//     world sees the same ones. Buses on the road: buses.h. Riding: riding.h.
//     Looking it up: bus_page.h.
// ============================================================================
struct Transit {
  static constexpr int DAY = 86400;
  struct Stop {
    int code;     // the number on its sign, 0 none
    vec2 p, at;   // where the agency has it; where the bus stands, and
    float yaw;    // how it is headed there
    std::string name;
    std::vector<std::pair<int, int>> by;  // ways that serve it, and as which of their stops
    std::vector<int> routes;
  };
  struct Route {
    std::string no;
    uint32_t ink;
  };
  struct Yard {  // a lane of a plaza or campus, which the pack has as asphalt only. from, to: metres along the half before and after it, below 0 none
    float from, to;
    std::vector<vec2> p;
    std::vector<float> d;
  };
  struct Way {  // items: halves of roads (road * 2, + 1 against its points), below 0 yard -1 - i
    int route = 0;
    std::string no, to;  // over the windshield: 2A, ARGYLE MALL VIA HALE & TRAFALGAR
    float a = 0, b = 0;  // where on the first item it begins, on the last it ends
    std::vector<int> item;
    struct At {
      int stop;
      float m;  // metres from its start
      bool time, on, off, skip;  // a time point; people get on, off; the bus does not come by
      mutable int pole = -1;     // of townStops()
    };
    std::vector<At> stop;
    std::vector<int> trip;  // by departure
    float len = 0;
    std::vector<float> base, enter;  // metres from its start to where each item begins, and to where the bus comes onto it: a yard joins a half on the way
    std::string sign() const { return no + " " + to; }
  };
  struct Trip {
    int way, t0, prof, mask, next, lead;  // t0: s after midnight. next: the trip this bus goes on with, lead: the way there; -1 none
  };
  bool on = false;
  std::vector<Stop> stop;
  std::vector<Route> route;
  std::vector<Yard> yard;
  std::vector<Way> way, lead;
  std::vector<std::vector<uint16_t>> prof;  // seconds from stop to stop and at the stop, in turn
  std::vector<Trip> trip;
  std::vector<int> before;  // the trip a bus comes from, -1 it comes out of the garage
  int first = 0;            // the day the schedule begins, in days since 1970
  std::vector<uint16_t> days;  // which services run on each of its days
  std::map<int, uint16_t> made;

  float roadLen(int id) const {
    float l = 0;
    const auto &p = gTown.road[id].p;
    for (size_t i = 1; i < p.size(); i++) l += len(flat(p[i] - p[i - 1]));
    return l;
  }
  void measure(Way &w) {
    if (w.item.empty()) return;
    float m = -w.a;
    w.base.clear();
    for (int q : w.item) w.base.push_back(m), m += q < 0 ? yard[-1 - q].d.back() : roadLen(q >> 1);
    w.len = w.base.empty() ? 0 : w.b < 0 ? m : w.base.back() + w.b;
    // a yard leaves the half before it, and joins the one after it, on the way: those count only as far as they are driven
    for (size_t i = 0; i < w.item.size(); i++)
      if (w.item[i] < 0) {
        const Yard &y = yard[-1 - w.item[i]];
        float cut = i && y.from >= 0 ? roadLen(w.item[i - 1] >> 1) - y.from : 0;
        for (size_t k = i; k < w.item.size(); k++) w.base[k] -= cut;
        if (i + 1 < w.item.size() && y.to >= 0)
          for (size_t k = i + 1; k < w.item.size(); k++) w.base[k] -= y.to;
        w.len -= cut + (i + 1 < w.item.size() && y.to >= 0 ? y.to : 0);
      }
    w.enter = w.base;
    for (size_t i = 0; i < w.item.size(); i++)
      if (!i) w.enter[i] = 0;
      else if (const int q = w.item[i - 1]; q < 0 && w.item[i] >= 0) w.enter[i] += std::max(0.f, yard[-1 - q].to);
  }
  bool open() {
    *this = Transit();
    if (!gTown.on || getenv("GRIDLOCK_NOBUS")) return false;
    const std::string path = Town::folder() + "/" + gTown.file + ".bus";
    FILE *f = fopen(path.c_str(), "rb");
    if (!f) return false;
    std::vector<uint8_t> z, b;
    fseek(f, 0, SEEK_END);
    z.resize((size_t)ftell(f));
    rewind(f);
    const bool ok = fread(z.data(), 1, z.size(), f) == z.size();
    fclose(f);
    uint32_t h[3] = {};
    if (ok && z.size() > 12) memcpy(h, z.data(), 12);
    if (memcmp(h, "GRDB", 4) || h[1] != 1 || h[2] > 64u << 20 || (b = Town::inflate_(z.data() + 12, z.size() - 12, h[2])).empty()) return fprintf(stderr, "%s cannot be read\n", path.c_str()), false;
    uint32_t stamp = 2166136261u;
    for (auto &r : gTown.road)
      for (int v : {r.n0, r.n1}) stamp = (stamp ^ (uint32_t)v) * 16777619u;
    Town::In in{b.data(), b.data() + b.size()};
    if (in.g<uint32_t>() != stamp) return fprintf(stderr, "%s is not of this city pack, so no buses run: python3 tools/city_transit.py %s\n", path.c_str(), gTown.file.c_str()), false;
    first = (int)in.g<uint32_t>();
    const auto word = [&] { return in.s(in.g<uint8_t>()); };
    days.resize(in.g<uint16_t>());
    for (auto &d : days) d = in.g<uint16_t>();
    stop.resize(in.g<uint16_t>());
    for (auto &s : stop) {
      s.code = in.g<uint16_t>();
      s.p.x = in.g<float>(), s.p.y = in.g<float>(), s.at.x = in.g<float>(), s.at.y = in.g<float>();
      s.yaw = in.g<int8_t>() / 40.f;
      s.name = word();
    }
    route.resize(in.g<uint8_t>());
    for (auto &r : route) r.no = word(), r.ink = in.g<uint32_t>();
    const auto items = [&](Way &w) {
      w.a = in.g<float>(), w.b = in.g<float>();
      w.item.resize(in.g<uint16_t>());
      for (int &q : w.item)
        if ((q = in.g<uint16_t>()) == 65535) q = -1 - in.g<uint16_t>();
    };
    way.resize(in.g<uint16_t>());
    for (auto &w : way) {
      w.route = in.g<uint8_t>(), w.no = word(), w.to = word();
      items(w);
      w.stop.resize(in.g<uint16_t>());
      for (auto &q : w.stop) {
        q.stop = in.g<uint16_t>(), q.m = in.g<float>();
        const int k = in.g<uint8_t>();
        q.time = k & 1, q.on = k & 2, q.off = k & 4, q.skip = k & 8;
      }
    }
    prof.resize(in.g<uint16_t>());
    for (auto &p : prof) {
      p.resize(in.g<uint16_t>());
      for (auto &q : p) q = in.g<uint16_t>();
    }
    yard.resize(in.g<uint16_t>());
    for (auto &y : yard) {
      y.from = in.g<float>(), y.to = in.g<float>();
      y.p.resize(in.g<uint16_t>());
      y.d.assign(1, 0);
      for (size_t i = 0; i < y.p.size(); i++) {
        y.p[i].x = in.g<float>(), y.p[i].y = in.g<float>();
        if (i) y.d.push_back(y.d.back() + len(y.p[i] - y.p[i - 1]));
      }
    }
    lead.resize(in.g<uint16_t>());
    for (auto &w : lead) items(w);
    trip.resize(in.g<uint32_t>());
    for (auto &t : trip) t.way = in.g<uint16_t>();
    for (auto &t : trip) t.t0 = (int)in.g<uint32_t>();
    for (auto &t : trip) t.prof = in.g<uint16_t>();
    for (auto &t : trip) t.mask = in.g<uint16_t>();
    for (size_t i = 0; i < trip.size(); i++)
      if (const int k = in.g<uint16_t>(); k) trip[i].next = (int)i + k;
      else trip[i].next = -1;
    for (auto &t : trip) t.lead = (int16_t)in.g<uint16_t>();
    const int halves = (int)gTown.road.size() * 2;
    bool good = in.p == in.e;
    for (auto &w : way) good = good && w.route < (int)route.size();
    for (auto *l : {&way, &lead})
      for (auto &w : *l) {
        good &= l == &lead || !w.item.empty();
        for (int q : w.item) good &= q < 0 ? -1 - q < (int)yard.size() && yard[-1 - q].p.size() > 1 : q < halves;
        for (auto &q : w.stop) good &= q.stop < (int)stop.size();
      }
    for (auto &t : trip) good &= t.way < (int)way.size() && t.prof < (int)prof.size() && t.next < (int)trip.size() && t.lead < (int)lead.size() && (t.next < 0 || t.lead >= 0) && prof[t.prof].size() + 2 == way[t.way].stop.size() * 2;
    if (!good) return fprintf(stderr, "%s is damaged\n", path.c_str()), *this = Transit(), false;
    for (auto &w : way) measure(w);
    for (auto &w : lead) measure(w);
    before.assign(trip.size(), -1);
    for (size_t i = 0; i < trip.size(); i++) {
      way[trip[i].way].trip.push_back((int)i);
      if (trip[i].next >= 0) before[trip[i].next] = (int)i;
    }
    for (size_t i = 0; i < way.size(); i++)
      for (size_t k = 0; k < way[i].stop.size(); k++)
        if (auto &q = way[i].stop[k]; !q.skip) {
          Stop &s = stop[q.stop];
          s.by.push_back({(int)i, (int)k});
          if (q.on && std::find(s.routes.begin(), s.routes.end(), way[i].route) == s.routes.end()) s.routes.push_back(way[i].route);
        }
    for (auto &s : stop) std::sort(s.routes.begin(), s.routes.end());
    return on = true;
  }

  // ---- days ----
  // Which services run. Outside of the schedule the same kind of day: public holidays of Ontario as those in it (the others of them run as a Sunday), and from May to August
  // weekdays as those between the terms, when the trips for schools and colleges stay away.
  int services(int date) const {
    if (days.empty()) return 0;
    if (date >= first && date < first + (int)days.size()) return days[date - first];
    int y, m, d;
    Env::dateOf(date, y, m, d);
    const auto same = [&](auto &&fits) {  // the commonest of such days
      std::map<int, int> n;
      int best = 0;
      for (size_t i = 0; i < days.size(); i++)
        if (fits(first + (int)i))
          if (const int c = ++n[days[i]]; c > n[best] || !best) best = days[i];
      return best;
    };
    const auto md = [&](int q, int &a, int &b) { int c; Env::dateOf(q, c, a, b); };
    if ((m == 12 && (d == 25 || d == 26)) || (m == 1 && d == 1) || (m == 12 && d == 31 && Env::weekday(date) % 6))
      if (const int s = same([&](int q) { int a, b; md(q, a, b); return a == m && b == d; })) return s;
    const auto plain = [&](int q) { int a, b; md(q, a, b); return !Week::holiday(q) && !(a == 12 && (b == 25 || b == 26 || b == 31)); };
    const int w = Week::holiday(date) ? 0 : Env::weekday(date);
    if (w == 0 || w == 6) return same([&](int q) { return plain(q) && Env::weekday(q) == w; });
    const auto work = [&](int q) { return plain(q) && Env::weekday(q) % 6; };
    if (m < 5 || m > 8) return same(work);
    int few = 0;  // of all workdays the one with the fewest services
    for (size_t i = 0; i < days.size(); i++)
      if (work(first + (int)i) && (!few || __builtin_popcount(days[i]) < __builtin_popcount(few))) few = days[i];
    return few;
  }
  int on_(int date) {
    const auto i = made.find(date);
    if (i != made.end()) return i->second;
    if (made.size() > 64) made.clear();
    return made[date] = (uint16_t)services(date);
  }
  bool runs(int t, int date) { return trip[t].mask & on_(date); }
  static const char *kind(int date) {  // for the page
    return Week::holiday(date) ? "Holiday" : Env::weekday(date) == 0 ? "Sunday" : Env::weekday(date) == 6 ? "Saturday" : "Weekday";
  }

  // ---- the clock ----
  static double now() { return gEnv.day * (double)DAY + gEnv.hour * 3600.; }  // on the watch of the game, in seconds
  // When a trip is at its k-th stop, in seconds after midnight; leave: when it goes on from there.
  int when(int t, int k, bool leave = true) const {
    const auto &p = prof[trip[t].prof];
    int s = trip[t].t0;
    for (int i = 0; i < k; i++) s += p[2 * i] + (i + 1 < k || leave ? p[2 * i + 1] : 0);
    return s;
  }
  int end(int t) const { return when(t, (int)way[trip[t].way].stop.size() - 1, false); }
  double first_(double now) {  // when the next trip of all begins
    for (int date = (int)floor(now / DAY) - 1, k = 0; k < 9; date++, k++)
      for (int t = 0; t < (int)trip.size(); t++)
        if (const double at = date * (double)DAY + trip[t].t0; at > now && runs(t, date)) return at;
    return now;
  }
  // Metres along its way by the timetable, s seconds after midnight.
  float metres(int t, double s) const {
    const Way &w = way[trip[t].way];
    const auto &p = prof[trip[t].prof];
    double at = trip[t].t0;
    if (s <= at) return w.stop[0].m;
    for (size_t k = 0; k + 1 < w.stop.size(); k++) {
      const float a = w.stop[k].m, b = w.stop[k + 1].m;
      if (s < at + p[2 * k]) return lerp(a, b, (float)((s - at) / p[2 * k]));
      at += p[2 * k];
      if (s < at + p[2 * k + 1]) return b;
      at += p[2 * k + 1];
    }
    return w.stop.back().m;
  }
  // The place m metres along a way.
  vec2 place(const Way &w, float m, vec2 *dir = nullptr) const {
    size_t i = std::upper_bound(w.enter.begin(), w.enter.end(), m) - w.enter.begin();
    i = i ? i - 1 : 0;
    const int q = w.item[i];
    float s = m - w.base[i];
    const auto on = [&](size_t n, auto &&p) {
      float at = 0;
      for (size_t k = 1; k < n; k++) {
        const vec2 a = p(k - 1), e = p(k) - a;
        const float l = len(e);
        if (s <= at + l || k + 1 == n) {
          if (dir) *dir = norm(e + vec2{1e-6f, 0});
          return a + e * clampf((s - at) / std::max(l, 1e-4f), 0, 1);
        }
        at += l;
      }
      return p(0);
    };
    if (q < 0) return on(yard[-1 - q].p.size(), [&](size_t k) { return yard[-1 - q].p[k]; });
    const auto &p = gTown.road[q >> 1].p;
    return on(p.size(), [&](size_t k) { const vec3 &v = p[q & 1 ? p.size() - 1 - k : k]; return vec2{v.x, v.z}; });
  }

  // ---- what comes next ----
  struct Come {
    int trip, date, k;
    double t;  // on the clock of now()
  };
  std::vector<Come> next(int s, double from, int most, double within = DAY) {
    std::vector<Come> o;
    const int today = (int)floor(from / DAY);
    for (auto &b : stop[s].by) {
      const Way &w = way[b.first];
      if (!w.stop[b.second].on || b.second + 1 == (int)w.stop.size()) continue;
      for (int date : {today - 1, today, today + 1})
        for (int t : w.trip) {
          const double at = date * (double)DAY + when(t, b.second);
          if (at < from || at > from + within || !runs(t, date)) continue;
          o.push_back({t, date, b.second, at});
        }
    }
    const auto less = [](const Come &a, const Come &b) { return a.t != b.t ? a.t < b.t : a.trip < b.trip; };
    if ((int)o.size() > most) std::partial_sort(o.begin(), o.begin() + most, o.end(), less), o.resize(most);
    else std::sort(o.begin(), o.end(), less);
    return o;
  }
  static std::string clock(double t) { return Env::clock((float)(fmod(t, DAY) / 3600)); }
};
static Transit transit;
