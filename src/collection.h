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
    State st = OUT, was = OUT;  // was: before it flew
    bool his = false;           // somebody of the crew has his eye on it
    vec3 p, v, home;
    float yaw = 0, tilt = 0, spin = 0;
  };
  struct Set {  // what one house puts out
    vec3 p, along;
    int lane = -1, n = 0;
    float s = 0;
    uint32_t id = 0;
    bool shown = false, laid = false;
    Item it[6];
  };
  struct Man {
    enum { RIDE, OFF, GO, LIFT, HAUL, TIP, BACK, SET, HOME, UP };
    int npc = -1, id = 0, st = RIDE, set = -1, a = -1, b = -1, take = 0;  // a, b: what he carries, items of that set
    float t = 0;
    vec3 from;
  };
  struct Duty {  // one truck: 0 garbage and green bins, 1 blue boxes
    uint32_t gen = 0;
    int ag = -1, lane = -1;
    float s0 = 0, s1 = 0, t = 0, pack = 0, quit = 0;  // the houses it has stopped for; pack: how far the blade is, 0 at rest; quit: no more stops for so many seconds
    bool load = false;
    Man man[2];
  } duty[2];
  std::vector<Set> set;
  std::map<int, int> have;           // tiles, and the day for which they were laid out
  std::map<uint32_t, int> fetched;   // house * 2 + truck: the day
  Rng r{8642};
  long tick = 0;
  float hourAt = -1;
  vec3 at{1e6f, 0, 0};
  int stops = 0, taken = 0;  // for tests, and off: no trucks
  bool off = false;

  // ---- the calendar ----
  // The day whose collection concerns this hour: from six in the evening on it is tomorrow's.
  static int dayFor() { return gEnv.day + (gEnv.hour >= 18); }
  static bool due(vec3 p, int day) {
    const int w = Env::weekday(day), a = (int)floorf(p.x / 900), b = (int)floorf(p.z / 900);
    int y, m, d;
    Env::dateOf(day, y, m, d);
    if ((m == 12 && d == 25) || (m == 1 && d == 1)) return false;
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
  void lay(int a, int b) {
    const TownTile &t = gTown.get(a, b);
    const int day = dayFor();
    for (const TownHouse &h : t.house) {
      if (h.kind != TB_HOUSE || h.y0 > 0 || h.p.size() < 3 || h.main >= (int)h.p.size()) continue;
      const vec2 u = h.p[(h.main + 1) % h.p.size()], w = h.p[h.main], e = w - u;
      const float L = len(e);
      if (L < 3) continue;
      const vec2 out{-e.y / L, e.x / L}, mid = (u + w) * .5f;
      if (!due({mid.x, 0, mid.y}, day)) continue;
      Rng q((uint32_t)h.seed * 7919u + (uint32_t)((int)floorf(mid.x * 3) * 31 + (int)floorf(mid.y * 3)));
      const uint32_t id = q.next() >> 1;
      q = Rng(id + (uint32_t)day * 40503u);
      if (q.chance(.12f)) continue;  // away, or forgot
      Kit::Drive d;
      const vec2 b0 = Kit::houseDrive(h, d) ? d.at(d.to, d.half + .7f) : mid + out * 7.f;
      Set o;
      o.id = id;
      float s = 0;
      o.lane = gMap.nearest({b0.x, 0, b0.y}, &s, {0, 0, 0}, false, 26);
      if (o.lane < 0 || !sideStreet(o.lane)) continue;
      const Lane &l = gMap.lane[o.lane];
      const float hw = gMap.road[l.road].hw;
      bool ok = false;
      for (float by : {0.f, 1.6f, -1.6f, 3.2f, -3.2f, 5.f}) {
        const float x = s + by;
        if (x < 7 || x > l.len - 7) continue;
        vec3 dir;
        const vec3 c = gMap.at(o.lane, x, &dir), rt{-dir.z, 0, dir.x};
        o.p = c + rt * (hw - gMap.aside(o.lane, x) + .72f), o.along = dir, o.s = x;
        if (dot(vec3{b0.x, 0, b0.y} - flat(c), rt) < 0) break;  // on the left of a street one way: not from this side
        ok = true;
        for (float y : {-.9f, 0.f, .9f}) {
          const vec3 g = o.p + dir * y;
          const TownClass k = gTown.at(g.x, g.z);
          ok = ok && k != TC_ROAD && k != TC_SETT && k != TC_LOT;
        }
        for (auto &f : t.fixed) ok = ok && len(f.p - vec2{o.p.x, o.p.z}) > 1.5f;
        for (auto &f : t.tree) ok = ok && len(f.p - vec2{o.p.x, o.p.z}) > 1.1f;
        for (auto &z : set) ok = ok && (z.lane != o.lane || fabsf(z.s - x) > 2.6f);
        if (ok) break;
      }
      if (!ok) continue;
      const auto put = [&](int kind) {
        if (o.n < 6) o.it[o.n++].kind = (uint8_t)kind;
      };
      if (garbageWeek(o.p, day)) {
        if (q.chance(.3f)) put(RF_CAN);
        for (int k = q.i(3) + (o.n == 0); k > 0; k--) put(RF_BAG);
      }
      if (q.chance(.72f)) put(RF_GREEN);
      if (q.chance(.86f)) put(RF_TINS);
      if (q.chance(.62f)) put(RF_PAPER);
      if (!o.n) continue;
      for (int i = 0; i < o.n; i++) {
        Item &m = o.it[i];
        const vec3 rt{-o.along.z, 0, o.along.x};
        m.home = o.p + o.along * ((i - (o.n - 1) * .5f) * .68f + q.r(-.05f, .05f)) + rt * q.r(-.10f, .16f);
        m.yaw = atan2f(-rt.z, -rt.x) + q.r(-.35f, .35f);
        if (const auto f = fetched.find(id * 2 + truckOf(m.kind)); f != fetched.end() && f->second == day) empty(m);
      }
      set.push_back(o);
    }
  }
  static void empty(Item &m) {
    m.st = m.kind == RF_BAG ? GONE : DONE;
    if (m.kind == RF_CAN) m.kind = RF_CAN0;
    if (m.kind == RF_TINS || m.kind == RF_PAPER) m.kind = RF_BLUE0;
  }
  void fetch_(Set &o, Item &m) {
    if (m.st == GONE || m.st == DONE) return;
    fetched[o.id * 2 + truckOf(m.kind)] = dayFor();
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
  void keep() {  // which tiles are laid out, and what has come or gone while nobody looked
    const int day = dayFor();
    const bool leap = fabsf(wrapPi((gEnv.hour - hourAt) * PI / 12)) > .1f;
    hourAt = gEnv.hour;
    bool idle = true;
    for (auto &d : duty)
      for (auto &m : d.man) idle &= m.set < 0;
    if (idle && (have.size() > 60 || std::any_of(have.begin(), have.end(), [&](const std::pair<const int, int> &h) { return h.second != day; }))) {
      bool ok = true;
      if (!leap)
        for (auto &o : set) ok &= !o.shown || hidden(o.p);
      if (ok) have.clear(), set.clear();
      if (ok && fetched.size() > 4000) fetched.clear();
    }
    for (int b = gTown.iz(hero.p.z - 260); b <= gTown.iz(hero.p.z + 260); b++)
      for (int a = gTown.ix(hero.p.x - 260); a <= gTown.ix(hero.p.x + 260); a++) {
        const int k = b * gTown.nx + a;
        if (have.count(k)) continue;
        have[k] = day;
        lay(a, b);
        if (!leap) goto one;  // the rest later: a tile is some work
      }
  one:
    const float h = gEnv.hour;
    for (auto &o : set) {
      const bool today = h >= 18 || h < 17;
      bool want = today;
      if (h > 7 && h < 18)
        for (int k = 0; k < 2; k++)
          if (h > when(o.lane, k) || h > 15.2f) {
            bool open = false;
            for (int i = 0; i < o.n; i++) open |= truckOf(o.it[i].kind) == k && o.it[i].st == OUT;
            if (!open || busy(o) || (o.shown && !leap && !hidden(o.p))) continue;
            for (int i = 0; i < o.n; i++)
              if (truckOf(o.it[i].kind) == k && o.it[i].st == OUT && !o.it[i].his) empty(o.it[i]);
          }
      if (want != o.shown && !busy(o) && (leap || hidden(o.p))) o.shown = want;
    }
  }
  bool open(const Set &o, int truck) const {
    if (!o.shown) return false;
    for (int i = 0; i < o.n; i++)
      if (truckOf(o.it[i].kind) == truck && o.it[i].st == OUT && !o.it[i].his) return true;
    return false;
  }
  int left(int lane, int truck) const {  // houses still waiting along a lane
    int n = 0;
    for (auto &o : set) n += o.lane == lane && open(o, truck);
    return n;
  }

  // ---- the trucks ----
  // One of each about, begun where nobody sees it on a street that still waits for it.
  void send() {
    if (off || !working() || gTown.road.empty()) return;
    for (int k = 0; k < 2; k++) {
      bool out = false;
      for (auto &a : traffic.ag) out |= a.on && hauls(a.kind, a.col) == k + 1;
      for (auto &c : cars.v) out |= c.on && hauls(c.kind, c.col) == k + 1 && len(c.p - hero.p) < 300;
      if (out || set.empty()) continue;
      for (int i = 0; i < 6; i++) {
        const Set &o = set[r.i((int)set.size())];
        const float d = len(flat(o.p - hero.p));
        if (d < 45 || d > 270 || !open(o, k) || left(o.lane, k) < 3) continue;
        if (traffic.put(o.lane, r.r(8, std::max(9.f, gMap.lane[o.lane].len * .5f)), false, k + 1)) {
          traffic.sort();
          break;
        }
      }
    }
  }
  bool slow(const Traffic::Agent &a) const {  // he looks for the next house
    const int k = hauls(a.kind, a.col) - 1;
    return working() && duty[k].quit <= 0 && sideStreet(a.plan[0]) && left(a.plan[0], k) > 0;
  }
  // Asked now and then while it drives: where to stop next. It pulls up just past the last of two or three houses, their things behind it.
  void next(Traffic::Agent &a) {
    const int k = hauls(a.kind, a.col) - 1;
    Duty &d = duty[k];
    if (!working() || d.gen != a.gen || d.quit > 0 || !sideStreet(a.plan[0]) || d.man[0].st != Man::RIDE || d.man[1].st != Man::RIDE) return;
    const Lane &l = gMap.lane[a.plan[0]];
    const float tail = VEH[VK_TRUCK].half.x + VEH[VK_TRUCK].axF + .35f, brake = a.s + a.v * a.v / 2.6f + 1.5f, most = l.len - traffic.noseOf(a) - 1.6f;
    float s0 = 1e9f, s1 = 0;
    for (auto &o : set)
      if (o.lane == a.plan[0] && o.s > brake - tail - 3 && open(o, k)) s0 = std::min(s0, o.s);
    if (s0 > a.s + 45) return;
    for (auto &o : set)
      if (o.lane == a.plan[0] && o.s >= s0 && o.s < s0 + 13 && open(o, k)) s1 = std::max(s1, o.s);
    float s = std::min(most, std::max(brake, s1 + tail + .6f));
    for (auto &c : cars.v) {  // with room to pull out again before whatever stands at the kerb
      if (!c.on || c.mode == VM_RAIL || len(c.p - a.p) > 80) continue;
      float x = 0;
      if (gMap.nearest(c.p, &x, a.dir, false, 7) != a.plan[0] || x < a.s) continue;
      const vec3 e = c.p - gMap.at(a.plan[0], x);
      if (dot(vec3{-a.dir.z, 0, a.dir.x}, e) > -2.4f && x - c.s().half.x < s + traffic.noseOf(a) + 13) s = std::min(s, x - c.s().half.x - traffic.noseOf(a) - 13);
    }
    if (s < brake || s + 14 < s1) return;
    d.lane = a.plan[0], d.s0 = s0 - .1f, d.s1 = s1 + .1f, d.t = 0, d.load = false;
    a.halt = Traffic::H_ROUND, a.haltLane = a.plan[0], a.haltS = s, a.haltT = 1e9f;
    a.haltLat = traffic.kerbRoom(a, a.plan[0], s, std::max(0.f, gMap.road[l.road].hw - gMap.aside(a.plan[0], s) - VEH[VK_TRUCK].half.z - .30f));
  }

  // ---- the crew ----
  static vec3 stepAt(const Vehicle &c, int k) { return c.at({-3.98f, .45f, k ? .90f : -.90f}); }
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
        if (i->st == HELD) i->st = OUT, i->p = p + vec3{r.r(-.4f, .4f), 0, r.r(-.4f, .4f)}, i->p.y = floorAt(i->p);
      }
    m.set = m.a = m.b = -1;
  }
  void dismiss(Man &m, bool away) {  // away: out of the world; else he is somebody on the pavement from now on
    if (Life::Npc *n = body(m)) {
      letGo(m, n->p);
      n->hold = HD_NONE, n->phone = n->a = n->b = 0;
      if (away) life.drop(m.npc);
      else if (n->rag >= 0) n->puppet = false, n->hold = HD_NONE;
      else n->p.y = floorAt(n->p), life.release(m.npc);
    } else
      letGo(m, hero.p);
    m = Man();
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
  static vec3 round(const Vehicle &c, vec3 p, vec3 to) {
    const vec3 a = c.local(p), b = c.local(to);
    const bool out = b.x > -4.35f && b.z > 1.1f && a.z < 1.5f, in = b.z < 1.1f && a.x > -4.4f && a.z > 1.15f;
    return out || in ? c.at({-4.85f, 0, 2.0f}) : to;
  }
  bool choose(Duty &d, int k, Man &m, const Vehicle &c) {
    float bd = 1e9f;
    for (size_t i = 0; i < set.size(); i++) {
      Set &o = set[i];
      if (o.lane != d.lane || o.s < d.s0 || o.s > d.s1 || !open(o, k)) continue;
      if (!o.laid) lie(o);
      for (int e = 0; e < o.n; e++)
        if (Item &t = o.it[e]; t.st == OUT && !t.his && truckOf(t.kind) == k && len(t.p - o.p) < 9)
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
  void act(Duty &d, int k, int w, const Vehicle &c, bool halted, float dt) {
    Man &m = d.man[w];
    Life::Npc *n = body(m);
    if (!n) return;
    if (n->rag >= 0) {  // run over
      dismiss(m, false);
      d.quit = 40;
      return;
    }
    m.t += dt;
    const float yaw = c.yaw();
    const auto go = [&](int st) { m.st = st, m.t = 0; };
    const auto turn = [&](float to) { n->yaw += wrapPi(to - n->yaw) * (1 - expf(-10 * dt)); };
    Item *i = held(m, m.a), *j = held(m, m.b);
    const vec3 mouth = c.at({-4.28f, 0, k ? (w ? .45f : -.45f) : i && i->kind == RF_GREEN ? .78f : -.25f});  // each into its own side
    switch (m.st) {
      case Man::RIDE:
        n->p = stepAt(c, w), n->yaw = yaw, n->v = {0, 0, 0};
        n->hold = HD_RIDE, n->phone = 1, n->a = 0, n->b = w ? 1.f : -1.f;
        if (halted && working() && choose(d, k, m, c)) go(Man::OFF);
        break;
      case Man::OFF: {
        const vec3 to = c.at({-4.65f, 0, w ? .9f : -.7f});
        n->phone = damp(n->phone, 0, 12, dt);
        n->p = lerp(stepAt(c, w), vec3{to.x, floorAt(to), to.z}, smooth(0, 1, m.t / .45f));
        if (m.t > .45f) n->hold = HD_NONE, n->phone = n->b = 0, go(Man::GO);
        break;
      }
      case Man::GO: {
        if (!i || i->st != OUT) {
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
          i->st = HELD;
          if (j) j->st == OUT ? (void)(j->st = HELD) : (void)(j->his = false, m.b = -1);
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
            if (q) fetch_(set[m.set], *q), q->st = bag ? GONE : HELD;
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
            go(working() && choose(d, k, m, c) ? Man::GO : Man::HOME);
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
          go(working() && choose(d, k, m, c) ? Man::GO : Man::HOME);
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
        if (m.t > .5f) go(Man::RIDE);
        break;
    }
  }
  void shift(int k, float dt) {
    Duty &d = duty[k];
    d.quit -= dt;
    Traffic::Agent *a = d.ag >= 0 && traffic.ag[d.ag].on && traffic.ag[d.ag].gen == d.gen ? &traffic.ag[d.ag] : nullptr;
    if (!a) {
      const bool his = d.gen && hero.veh >= 0 && cars.v[hero.veh].gen == d.gen;
      if (d.man[0].npc >= 0 || d.man[1].npc >= 0)
        for (auto &m : d.man) {
          Life::Npc *n = body(m);
          const int i = m.npc;
          dismiss(m, false);
          if (n && his && life.npc[i].rag < 0) life.speak(life.npc[i], L_CREW, true);
        }
      d = Duty();
      for (int i = 0; i < Traffic::AG; i++)
        if (auto &o = traffic.ag[i]; o.on && hauls(o.kind, o.col) == k + 1) d.ag = i, d.gen = o.gen;
      return;
    }
    const float far_ = len(a->p - hero.p);
    const bool real = a->car >= 0 && a->st == Traffic::T_DRIVE;
    const bool halted = a->halt == Traffic::H_ROUND && a->haltLane == a->plan[0] && a->v < .05f && a->haltS - a->s < 1.2f;
    bool manned = d.man[0].npc >= 0 || d.man[1].npc >= 0;
    if (manned && (far_ > 125 || (!real && far_ > 90))) {
      for (auto &m : d.man) dismiss(m, true);
      manned = false;
    }
    if (real && !manned && far_ < 105 && d.quit <= 0 && a->halt != Traffic::H_ROUND)
      for (int w = 0; w < 2; w++) {
        const vec3 p = stepAt(cars.v[a->car], w);
        if (const int i = life.hire(clothes(), p, cars.v[a->car].yaw()); i >= 0) d.man[w].npc = i, d.man[w].id = life.npc[i].id, manned = true;
      }
    if (manned && a->car >= 0) {
      const Vehicle &c = cars.v[a->car];
      bool aboard = true;
      for (int w = 0; w < 2; w++) {
        act(d, k, w, c, halted, dt);
        aboard &= d.man[w].npc < 0 || d.man[w].st == Man::RIDE;
        if (Life::Npc *n = body(d.man[w]); n && len(n->p - c.p) > 32) dismiss(d.man[w], false);  // it has gone without him
      }
      if (halted) {
        d.t += dt;
        if (aboard && d.t > .3f) {
          if (d.load) d.pack = .0001f, d.load = false, noiseAt(SX_PACKER, c.at({-3, 1.8f, 0}), .55f, k ? 1.06f : 1), stops++;
          a->haltT = 0;
        }
      }
    } else if (halted && (d.t += dt) > 14 && a->haltT > 0) {  // too far off to see who does it
      for (auto &o : set)
        if (o.lane == d.lane && o.s >= d.s0 && o.s <= d.s1)
          for (int i = 0; i < o.n; i++)
            if (truckOf(o.it[i].kind) == k && o.it[i].st == OUT && !o.it[i].his) fetch_(o, o.it[i]);
      a->haltT = 0, stops++;
    }
    if (d.pack > 0 && (d.pack += dt / 3.4f) >= 1) d.pack = 0;
    if (a->car >= 0) cars.v[a->car].run[0] = d.pack;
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
    if (tick % 30 == 1 || len(hero.p - at) > 60) keep();
    at = hero.p;
    if (tick % 60 == 7) send();
    for (int k = 0; k < 2; k++) shift(k, dt);
    hit(dt);
  }
  void draw(const View &v) {
    static GpuMesh mesh[RF_N];
    if (!mesh[0].n)
      for (int i = 0; i < RF_N; i++) {
        Mesh m;
        MB b(&m);
        refuse(b, i);
        mesh[i].upload(m);
      }
    const vec3 f = norm(v.at - v.eye);
    for (auto &o : set) {
      if (!o.shown) continue;
      const vec3 e = o.p - v.eye;
      if (e.x * e.x + e.z * e.z > 130 * 130 || (dot(flat(e), f) < -6 && !gBehind)) continue;
      if (!o.laid) lie(o);
      for (int i = 0; i < o.n; i++) {
        const Item &m = o.it[i];
        if (m.st == GONE || m.st == HELD) continue;
        const float up = m.kind == RF_BAG ? 0 : .22f * fabsf(sinf(m.tilt));
        R.inst(&mesh[m.kind], mAt(m.p + vec3{0, up, 0}, m.yaw) * mQuat(qaxis({0, 0, 1}, m.tilt)));
      }
    }
  }
  static const Lines L_CREW;
};
static const char *const L_CREW_v[] = {"Hey! That's half the street in there!", "You want it? It smells like that inside, too!", "That truck does sixty, downhill. We'll wait.", "Buddy! We still have the crescent to do!"};
const Lines Rounds::L_CREW{L_CREW_v, 4};
static Rounds rounds;
