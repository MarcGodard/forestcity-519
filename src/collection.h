// ============================================================================
//  COLLECTION DAY
//     What stands at the kerb of the side streets on the day it is fetched, the
//     two trucks that come for it and the people on their steps. As in London
//     since 2024 and 2026: green bins and blue boxes every week, garbage every
//     second one, out by seven in the morning and not before six the evening
//     before. A split truck takes garbage and green bins, another the blue boxes.
//     The city's six zones are not drawn: each square of 900 m has its weekday.
//     Trucks are Agents of traffic.h, the crew are puppets of street_life.h.
//     What is out follows from place and day, so that all in one world see it;
//     which of it has been fetched is everybody's own.
// ============================================================================
enum Refuse { RF_BAG, RF_CAN, RF_GREEN, RF_TINS, RF_PAPER, RF_CAN0, RF_BLUE0, RF_N };  // the last two empty; a green bin looks the same with its lid shut

// One of them on its foot, its handle or longer side along z.
static void refuse(MB &b, int kind) {
  switch (kind) {
    case RF_BAG:
      b.st = S(0x17181a, M_PLAIN, .28f);
      b.ball({0, .21f, 0}, {.23f, .22f, .25f}, 9, 6);
      b.ball({.05f, .15f, .07f}, {.22f, .15f, .21f}, 8, 5);
      b.cyl({0, .40f, 0}, {.02f, .47f, .01f}, .045f, .02f, 6, false);
      b.cyl({.02f, .47f, .01f}, {.03f, .54f, .02f}, .02f, .07f, 6, false);
      break;
    case RF_CAN:
    case RF_CAN0:
      b.st = S(0x3c4044, M_PLAIN, .55f);
      b.cyl({0, .02f, 0}, {0, .66f, 0}, .205f, .25f, 14, kind == RF_CAN);
      b.cyl({0, .63f, 0}, {0, .68f, 0}, .27f, .27f, 14, kind == RF_CAN);
      for (float z : {-.27f, .27f}) b.box({0, .55f, z}, {.06f, .015f, .025f});
      if (kind == RF_CAN) {
        b.st = S(0x17181a, M_PLAIN, .28f);
        b.ball({0, .68f, 0}, {.23f, .16f, .23f}, 9, 5);
      } else {
        b.st = S(0x101112, M_PLAIN, .8f);
        b.cyl({0, .05f, 0}, {0, .06f, 0}, .2f, .2f, 12);
      }
      break;
    case RF_GREEN: {
      b.st = S(0x2f8a3e, M_PLAIN, .5f);
      const Ring r[] = {{{0, .05f, 0}, {.145f, 0, 0}, {0, 0, .165f}, rgb(0x2a7d38), M_PLAIN, .5f}, {{0, .50f, 0}, {.185f, 0, 0}, {0, 0, .21f}, rgb(0x2f8a3e), M_PLAIN, .5f}};
      b.loft(r, 2, 12, true, .5f);
      b.st = S(0x256e32, M_PLAIN, .45f);
      b.roundBox({0, .535f, 0}, {.20f, .035f, .225f}, .02f);
      b.box({.205f, .49f, 0}, {.012f, .045f, .05f});  // its latch
      b.st = S(0x17181a, M_PLAIN, .6f);
      b.cyl({-.10f, .57f, 0}, {-.10f, .60f, 0}, .018f, .018f, 5);
      b.cyl({-.10f, .60f, -.13f}, {-.10f, .60f, .13f}, .014f, .014f, 6);
      for (float z : {-.17f, .17f}) b.cyl({-.13f, .06f, z - .02f}, {-.13f, .06f, z + .02f}, .06f, .06f, 9);
      break;
    }
    default: {
      const bool up = kind != RF_BLUE0;
      const auto y = [&](float h) { return up ? h : .33f - h; };  // left upside down, or the wind has it
      const vec3 lo{.17f, 0, .24f}, hi{.21f, 0, .29f};
      b.st = S(0x1f5fb4, M_PLAIN, .5f);
      for (int i = 0; i < 4; i++) {
        const auto at = [&](int c, bool top) {
          const vec3 &e = top ? hi : lo;
          return vec3{(c == 0 || c == 3 ? 1.f : -1.f) * e.x, y(top ? .33f : .01f), (c < 2 ? 1.f : -1.f) * e.z};
        };
        const vec3 p = at(i, false), q = at((i + 1) % 4, false), u = at((i + 1) % 4, true), v = at(i, true);
        b.quad(p, q, u, v), b.quad(v, u, q, p);
      }
      b.box({0, y(.015f), 0}, {.17f, .012f, .24f});
      for (float z : {-1.f, 1.f}) b.box({0, y(.32f), z * .295f}, {.21f, .014f, .014f});
      for (float x : {-1.f, 1.f}) b.box({x * .215f, y(.32f), 0}, {.014f, .014f, .30f});
      if (!up) break;
      if (kind == RF_PAPER) {
        b.st = S(0xb08a5c, M_PLAIN, .85f);
        b.box({.03f, .34f, -.04f}, {.13f, .16f, .20f});
        b.box({-.10f, .37f, .06f}, {.02f, .22f, .18f});
        b.st = S(0xe4e2da, M_PLAIN, .8f);
        b.box({.12f, .33f, .14f}, {.05f, .10f, .10f});
      } else {
        static const unsigned c[] = {0xc9ced2, 0x4f9a62, 0xd8dfe4, 0xb3302a, 0xe9e6dc, 0x9fb8c8, 0xd9a62a};
        for (int i = 0; i < 11; i++) {
          const float x = -.13f + .065f * (i % 5), z = -.2f + .1f * (i * 3 % 5), h = .30f + .05f * (i * 5 % 4);
          b.st = S(c[i % 7], i % 3 ? M_PLAIN : M_METAL, .35f);
          b.cyl({x, h - .16f, z}, {x + .04f * ((i % 3) - 1), h + .05f, z + .05f * ((i % 2) * 2 - 1)}, .038f, .03f, 6);
        }
      }
    }
  }
}

struct Rounds {
  enum State : uint8_t { OUT, HELD, DONE, GONE, FLY };  // full at the kerb; in somebody's hands; empty again; no more; hit by a car
  struct Item {
    uint8_t kind = 0;
    State st = OUT, was = OUT;  // was: before it flew, or if he let go of it now
    bool his = false;           // somebody of the crew has his eye on it
    vec3 p, v, home;
    float yaw = 0, tilt = 0, spin = 0;
  };
  struct Set {  // what one house puts out
    vec3 p, along;
    int lane = -1, n = 0;
    float s = 0;
    uint32_t id = 0;
    int tile = -1, slot = -1;  // slot: its place in Snap::house
    bool shown = false, laid = false;
    Item it[6];
    float long_() const { return n * .34f + .1f; }  // half the row
  };
  // A truck and its crew are one thing. On the step a man is part of the truck, drawn with it (Vehicle::crew) and in nobody's way; he is one of the people of
  // street_life.h only from step to step. What parts him from the truck for good makes him somebody on the pavement, and the truck goes on without him.
  struct Man {
    enum { RIDE, OFF, GO, LIFT, HAUL, TIP, BACK, SET, HOME, UP };
    bool on = false;  // still of the crew
    Look look;
    int lk = 0, npc = -1, id = 0, st = RIDE, set = -1, a = -1, b = -1, take = 0;  // a, b: what he carries, items of that set
    float t = 0;
    vec3 from;
  };
  struct Duty {  // one truck: 0 garbage and green bins, 1 blue boxes. A truck that is none of the two has no crew and makes no stops
    uint32_t gen = 0;
    int ag = -1, lane = -1;
    float s0 = 0, s1 = 0, t = 0, pack = 0, stuck = 0;  // the houses it has stopped for; pack: how far the blade is, 0 at rest; stuck: seconds it has not got ten metres away from mark between two stops
    vec3 mark;
    bool load = false, stop = false, seen = false;  // stop: it stands before them; seen: he may see it, so nothing happens there without people
    Man man[2];
    int crew() const { return man[0].on + man[1].on; }
    bool off() const { return man[0].npc >= 0 || man[1].npc >= 0; }
  } duty[2];
  struct Pose {  // where the truck is, with or without a slot in `cars`
    vec3 p;
    quat q;
    vec3 at(vec3 a) const { return p + qrot(q, a); }
    vec3 local(vec3 a) const { return qrot(qconj(q), a - p); }
    float yaw() const {
      const vec3 f = qrot(q, {1, 0, 0});
      return atan2f(f.z, f.x);
    }
    static Pose of(const Traffic::Agent &a) {
      if (a.car >= 0) return {cars.v[a.car].p, cars.v[a.car].q};
      return {a.p, qbasis(a.dir, {0, 1, 0})};
    }
  };
  static constexpr float STOP = 40;  // seconds one stop may last before the crew goes back to the truck
  std::vector<Set> set;
  std::map<int, int> have;                  // tiles, and the day for which they were laid out
  std::map<int, std::vector<Set>> wish;     // by tile: what would stand there if no neighbour were in the way
  std::map<int, std::vector<Kit::Drive>> drive;
  std::map<uint32_t, double> fetched[2];    // house * 2 + truck: when, in hours. His own world and that with others: two calendars
  Rng r{8642};
  long tick = 0;
  double was = -1;  // the time of the last look at it, and in which world
  int wishDay = -1;
  bool wasLive = false, more = false;  // more: tiles still to lay out
  vec3 at{1e6f, 0, 0};
  int kept = -1;  // the kind of truck (0, 1) whose round the player drives, see trades_bins.inc: near keptAt nothing of it goes by itself
  vec3 keptAt;
  bool keeps_(const Set &o, int truck) const { return truck == kept && len(flat(o.p - keptAt)) < 500; }
  // His round begins: what nobody was seen to fetch stands there again.
  void hold(int truck, vec3 p) {
    kept = truck, keptAt = p;
    for (auto &o : set)
      if (keeps_(o, truck) && !fetched[gEnv.live].count(o.id * 2 + truck))
        for (int i = 0; i < o.n; i++)
          if (Item &m = o.it[i]; truckOf(m.kind) == truck && (m.st == DONE || m.st == GONE)) {
            m.st = OUT, m.kind = m.kind == RF_CAN0 ? (uint8_t)RF_CAN : m.kind == RF_BLUE0 ? (uint8_t)RF_TINS : m.kind;
            if (o.laid) m.p = m.home;
          }
  }
  int stops = 0, taken = 0;  // for tests, and off: no trucks
  bool off = false;

  // ---- the calendar ----
  // The day whose collection concerns this hour: from six in the evening on it is tomorrow's.
  static double hours() { return gEnv.day * 24. + gEnv.hour; }
  static int dayFor() { return gEnv.day + (gEnv.hour >= 18); }
  static bool holiday(int day) {
    int y, m, d;
    Env::dateOf(day, y, m, d);
    return (m == 12 && d == 25) || (m == 1 && d == 1);
  }
  static bool due(vec3 p, int day) {
    const int w = Env::weekday(day), a = (int)floorf(p.x / 900), b = (int)floorf(p.z / 900);
    if (holiday(day)) return false;
    return w - 1 == (((a + 2 * b) % 5) + 5) % 5;
  }
  static bool garbageWeek(vec3 p, int day) { return ((day + 3) / 7 + (int)floorf(p.x / 900)) & 1; }
  static bool sideStreet(int lane) {
    const Lane &l = gMap.lane[lane];
    if (!gTown.on || l.link || l.road < 0 || l.road >= (int)gTown.road.size()) return false;
    const TownRoad &q = gTown.road[l.road];
    return q.rank > 4 && q.fwd + q.back <= 2 && l.right < 0 && !q.tunnel() && !q.bridge() && !q.dips;
  }
  static bool working() { return gTown.on && gEnv.hour > 7 && gEnv.hour < 15 && hero.heat <= 0; }
  static float when(int lane, int truck) { return 7.3f + 7.4f * Rng((uint32_t)lane * 2654435761u + truck * 977u + 5).f(); }  // when a truck nobody saw has been there
  static int truckOf(int kind) { return kind == RF_TINS || kind == RF_PAPER || kind == RF_BLUE0; }

  // ---- what stands there ----
  // Where each house would put its things follows from the map and the day alone. Where two are in each other's way the one with the lower number has it, so
  // all players see the same, whichever way they came.
  const std::vector<Kit::Drive> &drives(int k) {
    const auto f = drive.find(k);
    if (f != drive.end()) return f->second;
    auto &o = drive[k];
    Kit::Drive d;
    for (const TownHouse &h : gTown.get(k % gTown.nx, k / gTown.nx).house)
      if (Kit::houseDrive(h, d)) o.push_back(d);
    return o;
  }
  template <class F>
  static void round9(int k, F f) {  // the tile and those about it
    const int a = k % gTown.nx, b = k / gTown.nx;
    for (int j = std::max(0, b - 1); j <= std::min(gTown.nz - 1, b + 1); j++)
      for (int i = std::max(0, a - 1); i <= std::min(gTown.nx - 1, a + 1); i++) f(j * gTown.nx + i);
  }
  void ask(int tile) {
    auto &all = wish[tile];
    const TownTile &t = gTown.get(tile % gTown.nx, tile / gTown.nx);
    const int day = dayFor();
    std::vector<const Kit::Drive *> way;
    std::vector<vec3> post;  // x, z and how far off to stay
    bool looked = false;
    for (const TownHouse &h : t.house) {
      if (h.kind != TB_HOUSE || h.y0 > 0 || h.p.size() < 3 || h.main >= (int)h.p.size()) continue;
      const vec2 u = h.p[(h.main + 1) % h.p.size()], w = h.p[h.main], e = w - u;
      const float L = len(e);
      if (L < 3) continue;
      const vec2 out{-e.y / L, e.x / L}, mid = (u + w) * .5f;
      if (!due({mid.x, 0, mid.y}, day)) continue;
      if (!looked) {
        looked = true;
        round9(tile, [&](int k) {
          for (auto &d : drives(k)) way.push_back(&d);
          const TownTile &o = gTown.get(k % gTown.nx, k / gTown.nx);
          for (auto &f : o.fixed) post.push_back({f.p.x, .45f, f.p.y});
          for (auto &f : o.tree) post.push_back({f.p.x, .35f, f.p.y});
        });
      }
      Rng q((uint32_t)h.seed * 7919u + (uint32_t)((int)floorf(mid.x * 3) * 31 + (int)floorf(mid.y * 3)));
      Set o;
      o.id = q.next() >> 1;
      q = Rng(o.id + (uint32_t)day * 40503u);
      if (q.chance(.12f)) continue;  // away, or forgot
      const auto put = [&](int kind) {
        if (o.n < 6) o.it[o.n++].kind = (uint8_t)kind;
      };
      if (garbageWeek({mid.x, 0, mid.y}, day)) {
        if (q.chance(.3f)) put(RF_CAN);
        for (int k = q.i(3) + (o.n == 0); k > 0; k--) put(RF_BAG);
      }
      if (q.chance(.72f)) put(RF_GREEN);
      if (q.chance(.86f)) put(RF_TINS);
      if (q.chance(.62f)) put(RF_PAPER);
      if (!o.n) continue;
      const float half = o.long_();
      Kit::Drive d;
      const vec2 b0 = Kit::houseDrive(h, d) ? d.at(d.to, d.half + half + .5f) : mid + out * 7.f;
      float s = 0;
      o.lane = gMap.nearest({b0.x, 0, b0.y}, &s, {0, 0, 0}, false, 26);
      if (o.lane < 0 || !sideStreet(o.lane)) continue;
      const Lane &l = gMap.lane[o.lane];
      const float hw = gMap.road[l.road].hw;
      bool ok = false;
      for (float by : {0.f, 1.6f, -1.6f, 3.2f, -3.2f, 5.f, -5.f, 7.f, -7.f}) {
        const float x = s + by;
        if (x < 6 + half || x > l.len - 6 - half) continue;
        vec3 dir;
        const vec3 c = gMap.at(o.lane, x, &dir), rt{-dir.z, 0, dir.x};
        o.p = c + rt * (hw - gMap.aside(o.lane, x) + .72f), o.along = dir, o.s = x;
        if (dot(vec3{b0.x, 0, b0.y} - flat(c), rt) < 0) break;  // on the left of a street one way: not from this side
        ok = true;
        for (float y = -half; ok && y < half + .4f; y += .4f) {
          const vec3 g = o.p + dir * std::min(y, half);
          const TownClass k = gTown.at(g.x, g.z);
          ok = k != TC_ROAD && k != TC_SETT && k != TC_LOT && k != TC_APRON;
          for (auto &f : post) ok = ok && len(vec2{f.x - g.x, f.z - g.z}) > f.y + .3f;
          for (auto *f : way) {  // a drive reaches to the street, whatever the map says lies there
            const vec2 v = vec2{g.x, g.z} - f->a;
            const float far_ = dot(v, f->out);
            ok = ok && (far_ < 0 || far_ > f->to + 12 || fabsf(dot(v, vec2{-f->out.y, f->out.x})) > f->half + .25f);
          }
        }
        if (ok) break;
      }
      if (!ok) continue;
      for (int i = 0; i < o.n; i++) {
        Item &m = o.it[i];
        const vec3 rt{-o.along.z, 0, o.along.x};
        m.home = o.p + o.along * ((i - (o.n - 1) * .5f) * .68f + q.r(-.05f, .05f)) + rt * q.r(-.10f, .16f);
        m.yaw = atan2f(-rt.z, -rt.x) + q.r(-.35f, .35f);
      }
      all.push_back(o);
    }
  }
  bool lay(int tile, int &work) {  // false: more to do before, next time
    bool ready = true;
    round9(tile, [&](int k) {
      if (wish.count(k)) return;
      const vec3 c{gTown.x0 + (k % gTown.nx) * Town::T, 0, gTown.z0 + (k / gTown.nx) * Town::T};
      bool today = false;
      for (float x : {0.f, Town::T - .1f})
        for (float z : {0.f, Town::T - .1f}) today |= due(c + vec3{x, 0, z}, dayFor());
      if (!today) return void(wish[k]);
      round9(k, [&](int e) {
        if (!drive.count(e) && work-- > 0) drives(e);
        ready &= drive.count(e) > 0;
      });
      if (!ready || work-- <= 0) ready = false;
      else ask(k);
    });
    if (!ready) return false;
    have[tile] = dayFor();
    for (Set o : wish[tile]) {
      bool ok = true;
      round9(tile, [&](int k) {
        for (auto &z : wish[k]) ok = ok && (z.lane != o.lane || z.id >= o.id || fabsf(z.s - o.s) > z.long_() + o.long_() + .3f);
      });
      if (!ok) continue;
      for (int i = 0; i < o.n; i++) {
        const auto &f = fetched[gEnv.live];
        if (const auto e = f.find(o.id * 2 + truckOf(o.it[i].kind)); e != f.end() && e->second <= hours() && e->second > hours() - 24) empty(o.it[i]);
      }
      o.tile = tile;
      set.push_back(o);
    }
    return true;
  }
  static void empty(Item &m) {
    m.st = m.kind == RF_BAG ? GONE : DONE;
    if (m.kind == RF_CAN) m.kind = RF_CAN0;
    if (m.kind == RF_TINS || m.kind == RF_PAPER) m.kind = RF_BLUE0;
  }
  void fetch_(Set &o, Item &m) {
    if (m.st == GONE || m.st == DONE) return;
    fetched[gEnv.live][o.id * 2 + truckOf(m.kind)] = hours();
    taken++;
    empty(m);
  }
  static float floorAt(vec3 p) {
    const float y = W.ground(p.x, p.z, p.y + .7f).y;
    return Snow::lies() ? y + Snow::bank(p.x, p.z) * .8f : y;
  }
  void lie(Set &o) {
    o.laid = true;
    o.p.y = gTown.lift(o.p.x, o.p.z) + .4f;
    for (int i = 0; i < o.n; i++) {
      Item &m = o.it[i];
      m.home.y = o.p.y;
      m.home.y = floorAt(m.home);
      m.p = m.home;
    }
    o.p.y = o.it[0].p.y;
  }
  bool busy(const Set &o) const {
    for (auto &d : duty)
      for (auto &m : d.man)
        if (m.npc >= 0 && m.set >= 0 && &set[m.set] == &o) return true;
    return false;
  }
  static bool hidden(vec3 p) { return len(p - hero.p) > 150 || !Traffic::seen(p, 150); }
  void layMore(int work) {  // the tiles round him, one small step after the other
    for (int b = gTown.iz(hero.p.z - 260); b <= gTown.iz(hero.p.z + 260); b++)
      for (int a = gTown.ix(hero.p.x - 260); a <= gTown.ix(hero.p.x + 260); a++)
        if (const int k = b * gTown.nx + a; !have.count(k) && !lay(k, work)) return;
    more = false;
  }
  void keep() {  // which tiles are laid out, and what has come or gone while nobody looked
    const int day = dayFor();
    const bool leap = gEnv.live != wasLive || hours() < was - 1e-3 || hours() > was + .1;  // slept, worked, joined others or left them: all as it is at that hour
    was = hours(), wasLive = gEnv.live;
    if (leap)
      for (auto &d : duty) {
        recall(d);
        if (d.gen && (gEnv.hour < 7 || gEnv.hour > 15) && traffic.ag[d.ag].on && traffic.ag[d.ag].gen == d.gen) traffic.drop(traffic.ag[d.ag]);  // home at this hour
      }
    if (leap || wishDay != day) wish.clear(), wishDay = day;
    if (leap) have.clear(), set.clear();
    if (std::none_of(duty, duty + 2, [](const Duty &d) { return d.off(); }))  // else somebody holds a thing of one of them
      for (auto e = have.begin(); e != have.end();) {  // tile by tile: far away, or the bins of another day and nobody looks
        const vec3 c{gTown.x0 + (e->first % gTown.nx + .5f) * Town::T, 0, gTown.z0 + (e->first / gTown.nx + .5f) * Town::T};
        bool go = len(flat(c - hero.p)) > 700;
        if (!go && e->second != day) {
          go = true;
          for (auto &o : set) go = go && (o.tile != e->first || !o.shown || hidden(o.p));
        }
        if (go) {
          const int tile = e->first;
          set.erase(std::remove_if(set.begin(), set.end(), [&](const Set &o) { return o.tile == tile; }), set.end());
          e = have.erase(e);
        } else
          ++e;
      }
    if (wish.size() > 300) wish.clear();
    if (drive.size() > 300) drive.clear();
    for (auto &f : fetched)
      if (f.size() > 4000) f.clear();
    more = true;
    layMore(leap ? 100000 : 1);
    record();
    const float h = gEnv.hour;
    for (auto &o : set) {
      const bool want = h >= 18 || h < 17;
      if (h > 7 && h < 18)
        for (int k = 0; k < 2; k++)
          if (h > when(o.lane, k) || h > 15.2f) {
            if (!open(o, k) || busy(o) || keeps_(o, k) || (o.shown && !leap && !hidden(o.p))) continue;
            for (int i = 0; i < o.n; i++)
              if (waits(o.it[i], o, k)) empty(o.it[i]);
          }
      if (want != o.shown && !busy(o) && (leap || hidden(o.p))) o.shown = want;
    }
  }
  // Full, nobody's yet, and still where it was put out. What a car has carried off lies there until the evening.
  static bool waits(const Item &m, const Set &o, int truck) { return truckOf(m.kind) == truck && m.st == OUT && !m.his && (!o.laid || len(flat(m.p - m.home)) < 2.5f); }
  static bool open(const Set &o, int truck) {
    for (int i = 0; i < o.n; i++)
      if (waits(o.it[i], o, truck)) return true;
    return false;
  }
  // The nearest houses get a place in every picture, so that a replay shows their things as they were then.
  void record() {
    int free_[HOUSE_N], n = 0;
    bool used[HOUSE_N] = {};
    static std::vector<std::pair<float, int>> q;
    q.clear();
    for (size_t i = 0; i < set.size(); i++) {
      Set &o = set[i];
      const float d = len(flat(o.p - hero.p));
      if (!o.shown || d > 95) o.slot = -1;
      if (o.slot >= 0) used[o.slot] = true;
      else if (o.shown && d < 80) q.push_back({d, (int)i});
    }
    for (int i = HOUSE_N - 1; i >= 0; i--)
      if (!used[i]) free_[n++] = i;
    std::sort(q.begin(), q.end());
    for (size_t i = 0; i < q.size() && n; i++) set[q[i].second].slot = free_[--n];
  }
  void write(Snap &s) {
    for (auto &o : set) {
      if (o.slot < 0) continue;
      if (!o.laid) lie(o);
      HouseS &z = s.house[o.slot];
      z.id = o.id;
      for (int i = 0; i < o.n; i++) {
        const Item &m = o.it[i];
        if (m.st != GONE && m.st != HELD) z.it[i] = {m.p, m.yaw, m.tilt, m.kind};
      }
    }
  }
  int left(int lane, int truck) const {  // houses still waiting along a lane
    int n = 0;
    for (auto &o : set) n += o.shown && o.lane == lane && open(o, truck);
    return n;
  }

  // ---- the trucks ----
  // One of each about, begun where nobody sees it on a street that still waits for it.
  void send() {
    if (off || !working() || gTown.road.empty()) return;
    for (int k = 0; k < 2; k++) {
      bool out = k == kept;
      for (auto &a : traffic.ag) out |= a.on && hauls(a.kind, a.col) == k + 1;
      for (auto &c : cars.v) out |= c.on && hauls(c.kind, c.col) == k + 1 && len(c.p - hero.p) < 300;
      if (out || set.empty()) continue;
      for (int i = 0; i < 6; i++) {
        const Set &o = set[r.i((int)set.size())];
        const float d = len(flat(o.p - hero.p));
        if (d < 45 || d > 270 || !o.shown || !open(o, k) || left(o.lane, k) < 3) continue;
        if (!traffic.put(o.lane, r.r(8, std::max(9.f, gMap.lane[o.lane].len * .5f)), false, k + 1)) continue;
        traffic.sort();
        recall(duty[k]);
        Duty &q = duty[k] = Duty();
        for (int e = 0; e < Traffic::AG; e++)
          if (auto &a = traffic.ag[e]; a.on && hauls(a.kind, a.col) == k + 1) q.ag = e, q.gen = a.gen;
        for (auto &m : q.man) m.on = true, m.look = clothes(), m.lk = gWardrobe.put(m.look);
        break;
      }
    }
  }
  bool on(const Traffic::Agent &a) const {  // on its round: with a crew
    const int k = hauls(a.kind, a.col) - 1;
    return k >= 0 && duty[k].gen == a.gen && duty[k].crew() > 0;
  }
  bool keeps(const Traffic::Agent &a) const { return on(a) && ((working() && duty[hauls(a.kind, a.col) - 1].stuck < 150) || duty[hauls(a.kind, a.col) - 1].off()); }  // not to be taken away just because nobody looks, unless it is stuck
  bool slow(const Traffic::Agent &a) const {  // he looks for the next house
    const int k = hauls(a.kind, a.col) - 1;
    return working() && on(a) && sideStreet(a.plan[0]) && left(a.plan[0], k) > 0;
  }
  // Asked now and then while it drives: where to stop next. It pulls up just past the last of two or three houses, their things behind it.
  void next(Traffic::Agent &a) {
    const int k = hauls(a.kind, a.col) - 1;
    Duty &d = duty[k];
    if (!working() || !on(a) || d.off() || !sideStreet(a.plan[0])) return;
    const Lane &l = gMap.lane[a.plan[0]];
    const float tail = VEH[VK_TRUCK].half.x + VEH[VK_TRUCK].axF + .35f, brake = a.s + a.v * a.v / 2.6f + 1.5f, most = l.len - traffic.noseOf(a) - 1.6f;
    float s0 = 1e9f, s1 = 0, past = d.lane == a.plan[0] ? d.s1 : -1;  // past: there it has been, whatever it left
    for (auto &o : set)
      if (o.lane == a.plan[0] && o.s > std::max(past, brake - tail - 3) && o.shown && open(o, k)) s0 = std::min(s0, o.s);
    if (s0 > a.s + 45) return;
    for (auto &o : set)
      if (o.lane == a.plan[0] && o.s >= s0 && o.s < s0 + 13 && o.s > past && o.shown && open(o, k)) s1 = std::max(s1, o.s);
    float s = std::min(most, std::max(brake, s1 + tail + .6f));
    for (auto &c : cars.v) {  // with room to pull out again before whatever stands at the kerb
      if (!c.on || c.mode == VM_RAIL || len(c.p - a.p) > 80) continue;
      float x = 0;
      if (gMap.nearest(c.p, &x, a.dir, false, 7) != a.plan[0] || x < a.s) continue;
      const vec3 e = c.p - gMap.at(a.plan[0], x);
      if (dot(vec3{-a.dir.z, 0, a.dir.x}, e) > -2.4f && x - c.s().half.x < s + traffic.noseOf(a) + 13) s = std::min(s, x - c.s().half.x - traffic.noseOf(a) - 13);
    }
    if (s < brake || s + 14 < s1) return;
    d.lane = a.plan[0], d.s0 = s0 - .1f, d.s1 = s1 + .1f, d.t = 0, d.load = d.stop = false;
    a.halt = Traffic::H_ROUND, a.haltLane = a.plan[0], a.haltS = s, a.haltT = 1e9f;
    a.haltLat = traffic.kerbRoom(a, a.plan[0], s, std::max(0.f, gMap.road[l.road].hw - gMap.aside(a.plan[0], s) - VEH[VK_TRUCK].half.z - .30f));
  }

  // ---- the crew ----
  static vec3 stepAt(const Pose &c, int k) { return c.at({-3.98f, .45f, k ? .90f : -.90f}); }
  Look clothes() {
    Look l = randomLook(r);
    l.topT = gEnv.season == 3 ? 5 : gEnv.season == 1 ? 0 : 1;
    l.top = l.top2 = rgb(r.chance(.5f) ? 0x2c3e34 : 0x33383f);
    l.pants = rgb(0x26292e);
    l.skirt = l.open = l.stripes = l.phones = false;
    l.shoeT = 2, l.shoe = rgb(0x5a4630);
    l.hatT = gEnv.season == 3 ? 1 : 2, l.hat = rgb(0x23272c);
    l.wear = WR_VEST;
    l.bag = l.hold = 0;
    l.longS = gEnv.season != 1;
    if (gEnv.season == 3) l.wear |= WR_GLOVES, l.glove = rgb(0x2a2c30);
    l.part = PART_DRESSED;  // for the season already
    l.baggy = 1.25f;
    if (l.hairT == 1 || l.hairT == 5 || l.hairT == 14) l.hairT = 4;
    return l;
  }
  Life::Npc *body(const Man &m) const {
    if (m.npc < 0) return nullptr;
    Life::Npc &n = life.npc[m.npc];
    return n.on && n.id == m.id ? &n : nullptr;
  }
  Item *held(const Man &m, int which) { return m.set < 0 || which < 0 ? nullptr : &set[m.set].it[which]; }
  void letGo(Man &m, vec3 p) {  // whatever he had stands or lies there
    for (int q : {m.a, m.b})
      if (Item *i = held(m, q)) {
        i->his = false;
        if (i->st == HELD) i->st = i->was, i->p = p + vec3{r.r(-.4f, .4f), 0, r.r(-.4f, .4f)}, i->p.y = floorAt(i->p);
      }
    m.set = m.a = m.b = -1;
  }
  // He is of the crew no longer: from now on somebody on the pavement, who minds himself. angry: his truck has just been taken.
  void part(Man &m, const Pose &c, int w, bool scared, bool angry) {
    if (m.npc < 0) {  // was on the step
      const vec3 p = c.at({-4.6f, .2f, w ? .9f : -.9f});
      m.npc = life.hire(m.look, {p.x, floorAt(p), p.z}, c.yaw());
      if (m.npc >= 0) m.id = life.npc[m.npc].id;
    }
    if (Life::Npc *n = body(m)) {
      letGo(m, n->p);
      n->phone = 0;
      if (n->rag >= 0) n->puppet = false;
      else if (n->puppet) life.release(m.npc);
      if (scared) n->dread = .1f, n->from = c.p, n->fuss = r.r(7, 12);
      if (angry) life.speak(*n, L_CREW, true);
    }
    letGo(m, c.p);
    m = Man();
  }
  // All back on the truck at once, whatever they were at: when nobody can see it, or the clock has jumped.
  void recall(Duty &d, bool go = true) {  // go: and off it drives
    for (auto &m : d.man) {
      if (Life::Npc *n = body(m)) {
        letGo(m, n->p);
        life.drop(m.npc);
      } else
        letGo(m, hero.p);
      m.npc = -1, m.st = Man::RIDE, m.t = 0, m.take = 0;
    }
    if (!go) return;
    if (d.gen && traffic.ag[d.ag].on && traffic.ag[d.ag].gen == d.gen)
      if (auto &a = traffic.ag[d.ag]; a.halt == Traffic::H_ROUND) a.halt = Traffic::H_NONE, a.haltLane = -1, a.latT = 0;
    d.stop = false;
  }
  static bool walk(Life::Npc &n, vec3 to, float dt, float sp) {
    const vec3 e = flat(to - n.p);
    const float L = len(e);
    if (L < .07f) return n.v = {0, 0, 0}, true;
    const vec3 d = e / L;
    n.v = d * sp;
    n.p += d * std::min(L, sp * dt);
    n.p.y = damp(n.p.y, floorAt(n.p), 14, dt);
    if (L > .25f) n.yaw += wrapPi(Life::toYaw(d) - n.yaw) * (1 - expf(-9 * dt));
    return false;
  }
  // Round the corner of the truck, not through it.
  static vec3 round(const Pose &c, vec3 p, vec3 to) {
    const vec3 a = c.local(p), b = c.local(to);
    const bool out = b.x > -4.35f && b.z > 1.2f && a.z < 1.2f, in = b.z < 1.2f && a.x > -4.4f && a.z > 1.2f;  // done with either once he is past the corner, so he never turns back
    return out || in ? c.at({-4.85f, 0, 2.0f}) : to;
  }
  bool choose(Duty &d, int k, Man &m, const Pose &c) {
    float bd = 1e9f;
    for (size_t i = 0; i < set.size(); i++) {
      Set &o = set[i];
      if (o.lane != d.lane || o.s < d.s0 || o.s > d.s1 || !o.shown || !open(o, k)) continue;
      if (!o.laid) lie(o);
      for (int e = 0; e < o.n; e++)
        if (Item &t = o.it[e]; waits(t, o, k))
          if (const vec3 q = c.local(t.p); q.x < -4.35f || q.z > 1.6f)  // not under the truck, nor on the far side of it
            if (const float L = len(t.p - c.at({-4.2f, 0, 0})); L < bd) bd = L, m.set = (int)i, m.a = e, m.b = -1;
    }
    if (bd > 40) {
      m.set = m.a = m.b = -1;
      return false;
    }
    Set &o = set[m.set];
    o.it[m.a].his = true;
    if (o.it[m.a].kind == RF_BAG)  // two at once
      for (int e = 0; e < o.n; e++)
        if (e != m.a && o.it[e].kind == RF_BAG && o.it[e].st == OUT && !o.it[e].his && len(o.it[e].p - o.it[m.a].p) < 1.6f) {
          m.b = e, o.it[e].his = true;
          break;
        }
    return true;
  }
  static int grip(const Item &i, bool two) {
    return i.kind == RF_BAG ? (two ? HD_BAGS : HD_BAG) : HD_CAN + (i.kind - RF_CAN);
  }
  void act(Duty &d, int k, int w, const Pose &c, bool halted, float dt) {
    Man &m = d.man[w];
    if (!m.on) return;
    if (m.st == Man::RIDE) {
      if (!halted || !working() || !choose(d, k, m, c)) return;
      m.npc = life.hire(m.look, stepAt(c, w), c.yaw());
      if (m.npc < 0) return letGo(m, c.p);
      m.id = life.npc[m.npc].id, m.st = Man::OFF, m.t = 0;
      life.npc[m.npc].hold = HD_RIDE, life.npc[m.npc].phone = 1, life.npc[m.npc].b = w ? 1.f : -1.f;
    }
    Life::Npc *n = body(m);
    if (!n) return letGo(m, c.p), m.npc = -1, m.st = Man::RIDE, void();  // taken out of the world by somebody else, so nobody saw it
    if (!n->puppet || n->rag >= 0) return part(m, c, w, false, false);  // run over, knocked down, or he had to jump for it
    m.t += dt;
    const float yaw = c.yaw();
    const auto go = [&](int st) { m.st = st, m.t = 0; };
    const auto turn = [&](float to) { n->yaw += wrapPi(to - n->yaw) * (1 - expf(-10 * dt)); };
    Item *i = held(m, m.a), *j = held(m, m.b);
    const vec3 mouth = c.at({-4.28f, 0, k ? (w ? .45f : -.45f) : i && i->kind == RF_GREEN ? .78f : -.25f});  // each into its own side
    switch (m.st) {
      case Man::OFF: {
        const vec3 to = c.at({-4.65f, 0, w ? .9f : -.7f});
        n->phone = damp(n->phone, 0, 12, dt);
        n->p = lerp(stepAt(c, w), vec3{to.x, floorAt(to), to.z}, smooth(0, 1, m.t / .45f));
        if (m.t > .45f) n->hold = HD_NONE, n->phone = n->b = 0, go(Man::GO);
        break;
      }
      case Man::GO: {
        if (!halted || !i || i->st != OUT) {
          letGo(m, n->p), go(Man::HOME);
          break;
        }
        const vec3 e = norm(flat(n->p - i->p) + vec3{.001f, 0, 0}), to = i->p + e * .42f, by = round(c, n->p, to);
        if (walk(*n, by, dt, 1.9f) && len(flat(by - to)) < .01f) go(Man::LIFT);
        break;
      }
      case Man::LIFT:
        if (!i || (i->st != OUT && i->st != HELD)) {
          letGo(m, n->p), n->hold = HD_NONE, n->phone = n->a = 0, go(Man::HOME);
          break;
        }
        n->v = {0, 0, 0};
        if (i->st == OUT) turn(Life::toYaw(i->p - n->p));
        if (n->hold == HD_NONE) n->hold = HD_REACH, n->phone = 0;
        n->phone = std::min(1.f, n->phone + dt * 4);
        n->a = smooth(0, .35f, m.t) * smooth(.9f, .5f, m.t), n->b = 0;
        if (m.t > .42f && i->st == OUT) {
          n->hold = grip(*i, j && j->st == OUT);
          i->st = HELD, i->was = OUT;
          if (j) j->st == OUT ? (void)(j->st = HELD, j->was = OUT) : (void)(j->his = false, m.b = -1);
        }
        if (m.t > .9f) n->a = 0, go(Man::HAUL);
        break;
      case Man::HAUL:
        if (const vec3 by = round(c, n->p, mouth); walk(*n, by, dt, 1.7f) && len(flat(by - mouth)) < .01f) go(Man::TIP);
        break;
      case Man::TIP: {
        turn(yaw);
        n->v = {0, 0, 0};
        n->b = smooth(.1f, .5f, m.t) * smooth(1.35f, .95f, m.t);
        if (!i) {
          go(Man::HOME);
          break;
        }
        const bool bag = i->kind == RF_BAG;
        if (m.t > .6f && !d.load) d.load = true;
        if (m.t > .6f && !m.take) {
          m.take = 1;
          for (Item *q : {i, j})
            if (q) fetch_(set[m.set], *q), q->st = bag ? GONE : HELD, q->was = DONE;
          if (bag) n->hold = HD_REACH;
          else n->hold = grip(*i, false);
          noiseAt(bag ? SX_THUD : SX_CLANK, c.at({-3.4f, 1.1f, 0}), bag ? .22f : .16f, bag ? r.r(1.2f, 1.5f) : r.r(.6f, .75f));
        }
        if (m.t > 1.35f) {
          m.take = 0, n->b = 0;
          if (!bag) go(Man::BACK);
          else {
            n->hold = HD_NONE, n->phone = 0;
            letGo(m, n->p);
            go(halted && working() && choose(d, k, m, c) ? Man::GO : Man::HOME);
          }
        }
        break;
      }
      case Man::BACK: {
        if (!i) {
          go(Man::HOME);
          break;
        }
        const vec3 e = norm(flat(n->p - i->home) + vec3{.001f, 0, 0}), to = i->home + e * .42f, by = round(c, n->p, to);
        if (walk(*n, by, dt, 2.0f) && len(flat(by - to)) < .01f) go(Man::SET);
        break;
      }
      case Man::SET:
        n->v = {0, 0, 0};
        n->a = smooth(0, .3f, m.t) * smooth(.75f, .45f, m.t);
        if (i && i->st == HELD && m.t > .35f) {
          i->st = DONE, i->his = false, i->tilt = 0;
          i->p = n->p + yawDir(n->yaw) * .42f, i->p.y = floorAt(i->p), i->yaw = n->yaw + r.r(-.6f, .6f);
          n->hold = HD_REACH;
          noiseAt(SX_THUD, i->p, .08f, 1.9f);
        }
        if (m.t > .75f) {
          n->hold = HD_NONE, n->phone = n->a = 0;
          m.set = m.a = m.b = -1;
          go(halted && working() && choose(d, k, m, c) ? Man::GO : Man::HOME);
        }
        break;
      case Man::HOME: {
        const vec3 to = c.at({-4.5f, 0, w ? .95f : -.9f}), by = round(c, n->p, to);
        if (walk(*n, by, dt, 2.1f) && len(flat(by - to)) < .01f) m.from = n->p, go(Man::UP);
        break;
      }
      case Man::UP:
        turn(yaw);
        n->v = {0, 0, 0};
        n->hold = HD_RIDE, n->phone = sat(m.t * 3), n->b = w ? 1.f : -1.f;
        n->p = lerp(m.from, stepAt(c, w), smooth(0, 1, m.t / .5f));
        if (m.t > .5f) life.drop(m.npc), m.npc = -1, go(Man::RIDE);
        break;
    }
  }
  // Can he see the truck, or any of the houses it stands before?
  bool watched(const Duty &d, vec3 truck) const {
    if (!hidden(truck)) return true;
    for (auto &o : set)
      if (o.lane == d.lane && o.s >= d.s0 && o.s <= d.s1 && !hidden(o.p)) return true;
    return false;
  }
  void shift(int k, float dt) {
    Duty &d = duty[k];
    if (!d.gen) return;
    Traffic::Agent *a = traffic.ag[d.ag].on && traffic.ag[d.ag].gen == d.gen ? &traffic.ag[d.ag] : nullptr;
    if (!a) {  // taken, left by its driver, or gone with everything else
      for (auto &v : cars.v)
        if (v.on && v.gen == d.gen) {
          for (int w = 0; w < 2; w++)
            if (d.man[w].on) part(d.man[w], {v.p, v.q}, w, v.fireT > 0 || v.wrecked, v.driver == DR_PLAYER);
          v.crew[0] = v.crew[1] = 0, v.run[0] = 0;
        }
      recall(d);
      d = Duty();
      return;
    }
    const Pose c = Pose::of(*a);
    const bool halted = a->st == Traffic::T_DRIVE && a->halt == Traffic::H_ROUND && a->haltLane == a->plan[0] && a->v < .05f && a->haltS - a->s < 1.2f;
    if (halted && !d.stop) d.stop = true, d.t = 0;
    if (d.stop && !halted) {  // hit, shot at, or it had to make way: who is on the ground stays behind
      for (int w = 0; w < 2; w++)
        if (d.man[w].npc >= 0) part(d.man[w], c, w, a->panic > 0, false);
      d.stop = false;
    }
    if (d.stop) {
      d.t += dt;
      if (tick % 15 == 0 || d.t <= dt) d.seen = watched(d, c.p);
      const bool late = d.t > STOP;  // whatever is still there stays there
      if (d.off() && (len(a->p - hero.p) > 160 || (d.t > STOP + 12 && !d.seen) || d.t > STOP + 35)) recall(d, false);
      if (d.seen || d.off())
        for (int w = 0; w < 2; w++) act(d, k, w, c, !late && d.seen, dt);
      else if (d.t > 14)  // nobody looks: done
        for (auto &o : set)
          if (o.lane == d.lane && o.s >= d.s0 && o.s <= d.s1)
            for (int i = 0; i < o.n; i++)
              if (waits(o.it[i], o, k)) fetch_(o, o.it[i]), d.load = true;
      if (!d.off() && d.t > .3f && (d.seen || d.t > 14)) {
        a->haltT = 0;
        if (d.load) d.pack = .0001f, d.load = false, noiseAt(SX_PACKER, c.at({-3, 1.8f, 0}), .55f, k ? 1.06f : 1), stops++;
      }
    }
    if (d.lane >= 0 && a->plan[0] != d.lane) d.lane = -1;
    d.stuck += dt;
    if (d.stop || len(a->p - d.mark) > 10) d.mark = a->p, d.stuck = 0;
    if (d.stuck > 150 && !d.off() && len(a->p - hero.p) > 40 && hidden(a->p)) return traffic.drop(*a);  // wedged in: away with it and those on its steps, and the next one comes
    if (d.pack > 0 && (d.pack += dt / 3.4f) >= 1) d.pack = 0;
    for (auto &m : d.man)
      if (m.on) gWardrobe.worn[m.lk] = gTime;
    if (a->car >= 0) {
      Vehicle &v = cars.v[a->car];
      v.run[0] = d.pack;
      for (int w = 0; w < 2; w++) v.crew[w] = d.man[w].on && d.man[w].npc < 0 ? d.man[w].lk + 1 : 0;
    }
  }

  // ---- when a car goes through it ----
  void hit(float dt) {
    for (auto &o : set) {
      if (!o.shown || fabsf(o.p.x - hero.p.x) > 70 || fabsf(o.p.z - hero.p.z) > 70) continue;
      if (!o.laid) lie(o);
      for (auto &c : cars.v) {
        if (!c.on || c.mode != VM_SIM || dot(c.v, c.v) < 1.5f || len(c.p - o.p) > 10) continue;
        const vec3 h = c.s().half;
        for (int i = 0; i < o.n; i++) {
          Item &m = o.it[i];
          if (m.st != OUT && m.st != DONE) continue;
          const vec3 e = c.local(m.p);
          if (fabsf(e.x) > h.x + .2f || fabsf(e.z) > h.z + .2f || fabsf(e.y) > 1.6f) continue;
          const float v = len(c.v);
          m.was = m.st, m.st = FLY;
          m.v = c.v * r.r(.6f, 1.0f) + c.right() * ((e.z > 0 ? 1 : -1) * r.r(.10f, .30f) * v) + vec3{0, std::min(5.f, 1 + v * .16f), 0};
          m.spin = r.r(4, 11);
          noiseAt(SX_THUD, m.p, std::min(.7f, .15f + v * .03f), r.r(1.1f, 1.5f));
        }
      }
      for (int i = 0; i < o.n; i++) {
        Item &m = o.it[i];
        if (m.st != FLY) continue;
        m.v.y -= 9.8f * dt;
        m.p += m.v * dt;
        m.tilt += m.spin * dt;
        const float y = floorAt(m.p);
        if (m.p.y > y) continue;
        m.p.y = y;
        m.v.y = m.v.y < -1.5f ? -m.v.y * .3f : 0;
        m.v.x *= .72f, m.v.z *= .72f, m.spin *= .8f;
        if (len(m.v) > .5f) continue;
        m.st = m.was, m.v = {0, 0, 0};
        m.tilt = m.kind == RF_BAG || cosf(m.tilt) > .8f ? 0 : sinf(m.tilt) > 0 ? PI / 2 : -PI / 2;
      }
    }
  }
  void step(float dt) {
    if (!gTown.on) return;
    tick++;
    if (tick % 30 == 1 || len(hero.p - at) > 60 || gEnv.live != wasLive) keep();
    else if (more && tick % 4 == 0) layMore(1);
    at = hero.p;
    if (tick % 60 == 7) send();
    for (int k = 0; k < 2; k++) shift(k, dt);
    hit(dt);
  }
  // Who stands on the steps. From the picture itself, so a replay shows them too.
  void riders(MB &b, const VehS &o, const Snap &s, const View &v, const vec3 &f) const {
    const int k = hauls(o.kind, o.col) - 1;
    if (k < 0) return;
    const Pose c{o.p, o.q};
    for (int w = 0; w < 2; w++) {
      int lk = (int)roundf(o.ex[1 + w]) - 1;
      if (lk < 0 && o.gen == duty[k].gen && &o >= traffic.extra.data() && &o < traffic.extra.data() + traffic.extra.size() && duty[k].man[w].on && duty[k].man[w].npc < 0) lk = duty[k].man[w].lk;  // without a slot
      if (lk < 0) continue;
      NpcS n;
      n.p = stepAt(c, w), n.yaw = c.yaw(), n.id = (int16_t)(lk + w), n.hold = HD_RIDE, n.phone = 1, n.b = w ? 1.f : -1.f;
      const vec3 e = n.p + vec3{0, .9f, 0} - v.eye;
      const float L = len(e) * tanf(v.fov * .5f) / tanf(.5f);
      if (L > 170 || (dot(e, f) < -2 && !gBehind)) continue;
      const Look &l = gWardrobe.out(lk);
      const Skel sk = personSkel(n, l, s);
      if (L < 60) drawPerson(b, sk, l, L < 8.5f ? 0 : L < 25 ? 1 : 2);
      else drawFar(b, sk, l);
    }
  }
  void draw(MB &b, const Snap &s, const View &v) {
    if (!gTown.on) return;
    static GpuMesh mesh[RF_N];
    if (!mesh[0].n)
      for (int i = 0; i < RF_N; i++) {
        Mesh m;
        MB b(&m);
        refuse(b, i);
        mesh[i].upload(m);
      }
    const vec3 f = norm(v.at - v.eye);
    for (auto &o : s.veh_)
      if (o.kind == VK_TRUCK) riders(b, o, s, v, f);
    for (auto &o : traffic.extra)
      if (o.kind == VK_TRUCK) riders(b, o, s, v, f);
    const auto put = [&](const BinS &m) {
      const float up = m.kind == RF_BAG ? 0 : .22f * fabsf(sinf(m.tilt));
      R.inst(&mesh[m.kind], mAt(m.p + vec3{0, up, 0}, m.yaw) * mQuat(qaxis({0, 0, 1}, m.tilt)));
    };
    const auto out = [&](vec3 p) {  // not in the picture
      const vec3 e = flat(p - v.eye);
      return dot(e, e) > 130 * 130 || (dot(e, f) < -6 && !gBehind);
    };
    uint32_t have_[HOUSE_N];
    int n = 0;
    for (auto &o : s.house) {
      if (!o.id) continue;
      have_[n++] = o.id;
      for (auto &m : o.it)
        if (m.kind >= 0 && !out(m.p)) put(m);
    }
    for (auto &o : set) {  // those further off, as they are now
      if (!o.shown || out(o.p) || std::find(have_, have_ + n, o.id) != have_ + n) continue;
      if (!o.laid) lie(o);
      for (int i = 0; i < o.n; i++)
        if (const Item &m = o.it[i]; m.st != GONE && m.st != HELD) put({m.p, m.yaw, m.tilt, m.kind});
    }
  }
  static const Lines L_CREW;
};
static const char *const L_CREW_v[] = {"Hey! That's half the street in there!", "You want it? It smells like that inside, too!", "That truck does sixty, downhill. We'll wait.", "Buddy! We still have the crescent to do!"};
const Lines Rounds::L_CREW{L_CREW_v, 4};
static Rounds rounds;
