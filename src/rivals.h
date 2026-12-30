// ============================================================================
//  26d. RACES AMONG FRIENDS
//      At the speedway: up to eight friends and cars of the game round the oval,
//      and laps alone against the clock and the best lap of a friend, who need
//      not be there for it. All of it begins on the page of the contacts
//      (friends.h) or at the shed. He is taken to the track and back again to
//      where he was; it costs nothing and pays nothing. The server
//      (its src/races.js) is race control: grid, green flag, laps, result.
//      Every game drives its own car, and one of them those of the game as well.
//      The others are drawn where they are by now, not where they were: carried
//      on along their speed and turn for as long as their message took. What
//      was tried and measured: llm-wiki/speedway.md.
// ============================================================================

// A lap as it was driven: ten places a second.
struct GhostLap {
  struct At {
    vec2 p;
    float yaw = 0, steer = 0;
  };
  static constexpr vec2 MID{-13706, 5926};  // the server measures from here whether it was once round
  std::string name, ref;
  int ms = 0;
  std::vector<At> at;
  std::vector<float> s;  // how far round, for the time between him and it
  std::string pack() const {
    Packer o;
    o.u8(1), o.u8(10), o.u16((unsigned)at.size());
    for (auto &q : at) o.i16((q.p.x - MID.x) * 100), o.i16((q.p.y - MID.y) * 100), o.i16(wrapPi(q.yaw) * 10000), o.i8(q.steer * 100), o.i8(0);
    return o.s;
  }
  bool read(const std::string &b, int ms_) {
    Unpacker r(b.data(), b.size());
    at.clear(), s.clear(), ms = 0;
    if (r.u8() != 1 || r.u8() != 10) return false;
    const int n = r.u16();
    if (n < 100 || n > 1000 || b.size() != 4 + 8 * (size_t)n || abs(n * 100 - ms_) > 250) return false;
    int hint = -1;
    for (int i = 0; i < n; i++) {
      At q;
      const float x = r.i16(100);
      q.p = MID + vec2{x, r.i16(100)}, q.yaw = r.i16(10000), q.steer = r.i8() / 100.f, r.i8();
      if (!gTown.oval.in(q.p.x, q.p.y)) return at.clear(), false;
      at.push_back(q), s.push_back(gTown.oval.along(q.p, nullptr, &hint));
    }
    s[0] = s[0] > gTown.oval.round * .5f ? 0 : s[0];
    for (int i = 1; i < n; i++) s[i] = std::max(s[i], s[i - 1]);  // it never goes back, and the end is not the beginning
    return ms = ms_, true;
  }
  At when(float t, vec2 *v = nullptr) const {
    const int n = (int)at.size();
    const float u = clampf(t * 10, 0, n - 1.001f);
    const int i = (int)u;
    const float k = u - i;
    const vec2 a = at[std::max(0, i - 1)].p, b = at[i].p, c = at[i + 1].p, d = at[std::min(n - 1, i + 2)].p;
    At o;
    o.p = b + ((c - a) * k + (a * 2 - b * 5 + c * 4 - d) * (k * k) + (b * 3 - a - c * 3 + d) * (k * k * k)) * .5f;
    o.yaw = lerpAng(at[i].yaw, at[i + 1].yaw, k), o.steer = lerp(at[i].steer, at[i + 1].steer, k);
    if (v) *v = (c - b) * 10;
    return o;
  }
  float timeAt(float s_) const {  // when it was so far round
    const auto q = std::lower_bound(s.begin(), s.end(), s_);
    if (q == s.begin() || q == s.end()) return q == s.begin() ? 0 : ms * .001f;
    const float a = q[-1], b = q[0];
    return ((q - s.begin()) - 1 + (b > a ? (s_ - a) / (b - a) : 0)) * .1f;
  }
};

struct Rivals {
  using Row = Friends::Row;
  enum Stage { HOME, LAPS, GRID, RUN, SHED } st = HOME;  // HOME: in town, whether in a room or not; SHED: between two races
  bool there = false;                                    // this server knows races

  // ---- what the server says ----
  struct Member {
    int id = 0, paint = -1;
    std::string name;
  };
  struct Room {
    int id = 0, me = 0, host = 0, runs = 0, laps = 8, cars = 0;
    bool street = false;  // through the city, from where the host stands to his pin
    vec2 to;
    std::string phase;
    std::vector<Member> m;
    std::vector<int> slot;  // who drives the car at each place of the grid: 0 the game, -1 somebody who has left
    std::vector<std::vector<double>> pass;
    std::set<int> out;
    std::map<int, std::string> gone;
    uint32_t seed = 0;
    double epoch = 0, go = 0;
    struct End {
      int slot, laps, ms, best;
    };
    std::vector<End> end;
    const Member *of(int id_) const {
      for (auto &q : m)
        if (q.id == id_) return &q;
      return nullptr;
    }
  } room;
  struct Open {
    int id, n, laps;
    std::string name;
    bool street = false;
  };
  struct Best {
    std::string ref, name;
    int ms = 0;
    double at = 0;
  };
  std::vector<Open> open;
  std::vector<Best> best;
  GhostLap ghost, mine;  // the one he races; the lap he is driving
  bool ghostAsked = false;
  std::set<int> rung;  // races his phone has told him of: one that is open again after a race does not ring again
  std::string note;

  static void ask(const char *what, const std::string &more = "") { net.say(std::string("{\"t\":\"race\",\"do\":\"") + what + "\"" + (more.empty() ? "" : "," + more) + "}"); }
  bool on() const { return there && net.on() && Speedway::here(); }
  bool atTrack() const { return st != HOME; }
  bool hosts() const { return room.id && room.host == room.me; }
  bool his(int i) const { return room.slot[i] == room.me || (!room.slot[i] && room.runs == room.me); }  // this game drives it

  bool hear(const Js &m) {
    const std::string &t = m["t"].s, &d = m["do"].s;
    if (t == "welcome" && st != HOME) back();  // the line broke while the game stood still
    if (t == "welcome") return there = m["race"].n, forget(), tries.clear(), open.clear(), best.clear(), false;
    if (t != "race") return false;
    if (d == "open") {
      open.clear();
      for (auto &q : m["l"].kids) {
        const Js &o = q.second;
        if (open.size() >= 20) continue;
        open.push_back({o["id"].i(1, 0x7fffffff), o["n"].i(1, 8), o["laps"].i(1, 50), Net::plain(o["name"].s, 40), o["kind"].s == "street"});
        if (rung.insert(open.back().id).second && !room.id && !friends.live) friends.newsOf = open.back().name, friends.news = open.back().street ? "Racing through town. Are you in?" : fmt("Racing at the speedway, %d laps. Are you in?", open.back().laps), friends.newsT = 14, snd.play(SX_BUZZ, .55f);
      }
    } else if (d == "laps") {
      best.clear();
      for (auto &q : m["l"].kids)
        if (const Js &o = q.second; best.size() < 120) best.push_back({o["ref"].s, Net::plain(o["name"].s, 40), o["ms"].i(1, 99999), Net::real() - o["ago"].i(0, 0x7fffffff)});
    } else if (d == "ghost") {
      if (!ghostAsked) return true;
      ghostAsked = false;
      GhostLap g;
      if (!g.read(Wire::open64(m["ghost"].s), m["ms"].i(1, 99999))) return note = "That lap cannot be read.", true;
      g.ref = m["ref"].s, g.name = g.ref.empty() ? "YOUR BEST" : Net::plain(m["name"].s, 40);
      ghost = g;
      if (st != LAPS) {
        if (st == HOME && (room.id || Beam::busy())) note = "Not now.";  // it took its time, and he has begun something else
        else alone();
      }
    } else if (d == "room")
      about(m);
    else if (d == "pass") {
      const int i = m["slot"].i(0, 99), n = m["n"].i(0, 99);
      if (i < (int)room.pass.size() && n == (int)room.pass[i].size()) room.pass[i].push_back(m["at"].n), passed(i);
    } else if (d == "left") {
      const bool here = st >= GRID;
      forget();
      if (here) back();
    } else if (d == "no") {
      note = Net::plain(m["text"].s, 120), ghostAsked = false;
      if (!friends.live) gDash.hint(note, 4);
    }
    return true;
  }
  void about(const Js &m) {
    const std::string was = room.phase;
    const int id = room.id;
    Room r;
    r.id = m["id"].i(1, 0x7fffffff), r.me = m["me"].i(1, 8), r.host = m["host"].i(1, 8), r.runs = m["runs"].i(0, 8), r.laps = m["laps"].i(1, 50), r.cars = m["cars"].i(0, Speedway::FIELD), r.phase = m["phase"].s;
    r.street = m["kind"].s == "street";
    if (const auto &k = m["to"].kids; k.size() == 2) r.to = {clampf((float)k[0].second.n, -4e4f, 4e4f), clampf((float)k[1].second.n, -4e4f, 4e4f)};
    for (auto &q : m["m"].kids)
      if (const auto &k = q.second.kids; k.size() >= 3 && r.m.size() < 8) r.m.push_back({k[0].second.i(1, 8), k[2].second.i(-1, 63), Net::plain(k[1].second.s, 40)});
    for (auto &q : m["slots"].kids)
      if (r.slot.size() < Speedway::FIELD) r.slot.push_back(q.second.i(-1, 8));
    for (auto &q : m["out"].kids) r.out.insert(q.second.i(0, 99));
    for (auto &q : m["gone"].kids)
      if (const auto &k = q.second.kids; k.size() >= 2) r.gone[k[0].second.i(0, 99)] = Net::plain(k[1].second.s, 40);
    r.seed = (uint32_t)m["seed"].i(0, 0x7fffffff), r.epoch = m["epoch"].n, r.go = m["go"].n;
    for (auto &q : m["end"].kids)
      if (const auto &k = q.second.kids; k.size() >= 4 && k[0].second.i(0, 99) < (int)r.slot.size()) r.end.push_back({k[0].second.i(0, 99), k[1].second.i(0, 99), k[2].second.i(0, 0x7fffffff), k[3].second.i(0, 0x7fffffff)});
    r.pass = id == r.id && r.epoch == room.epoch ? room.pass : std::vector<std::vector<double>>();
    r.pass.resize(r.slot.size());
    const bool host = room.host == room.me;
    if (id == r.id && r.host == r.me && !host) gDash.say("", "You hold the race now", 0xf2f0ea, 3);
    room = std::move(r);
    if (room.phase == was && id == room.id) return;
    if (room.phase == "grid") wait = 0, arrived = false;
    if (room.street && st >= GRID) back();  // the next one begins in town
    if (room.phase == "done" && room.street) return finish();
    else if (room.phase == "done" && st == RUN) finish();
    else if (room.phase == "open" && (st == RUN || st == GRID)) shed();
  }
  void forget() { room = Room(), ghostAsked = false, note.clear(); }

  // ---- one clock for all ----
  // Every step of the game is a hundred-and-twentieth of a second, but they come in bursts, a picture at a time. This clock goes by the steps and is drawn gently to the real one, or a
  // car at forty metres a second would jump by a foot from picture to picture on the screens of the others.
  double steps = 0, ahead = 0, askT = 0;  // ahead: the clock of the server before that of this computer, ms
  struct Try {
    double trip, ahead;
  };
  std::deque<Try> tries;
  bool timed() const { return tries.size() > 3; }
  double now() const { return timed() ? steps + ahead - room.epoch : -1e9; }  // ms on the clock of this race; long before it, until that clock is known
  void beat() {
    const double t = Net::real() * 1000, off = t - steps - DT * 1000;
    steps = fabs(off) > 100 ? t : steps + DT * 1000 + off * DT * 1.5;
    if (!room.id || t < askT) return;
    askT = t + (tries.size() < 8 ? 120 : 1000);
    Packer o;
    const double c = Net::real() * 1000;
    o.u8(5), o.raw(&c, 8);
    net.wire.send(false, std::move(o.s));
  }
  void told(const std::string &b, double at) {
    if (b.size() != 17) return;
    double c, s;
    memcpy(&c, &b[1], 8), memcpy(&s, &b[9], 8);
    const double trip = at * 1000 - c;
    if (!(trip >= 0 && trip < 5000) || !(s == s)) return;
    tries.push_back({trip, s + trip * .5 - at * 1000});
    if (tries.size() > 24) tries.pop_front();
    const Try *q = &tries[0];
    for (auto &k : tries)
      if (k.trip < q->trip) q = &k;  // the quickest has waited nowhere: both ways took it the same time
    const double off = q->ahead - ahead;
    ahead += st == RUN && timed() && fabs(off) < 100 ? std::clamp(off, -2., 2.) : off;  // nobody jumps for it in the middle of a race
  }

  // ---- the others ----
  struct Far {
    bool has = false, thin = false, drawn = false;  // thin: his own game says that nobody can touch him now
    double t = 0;                                   // when it was so, on the clock of the race
    vec3 p, v, w;
    quat q;
    float gain = 0, steer = 0, thr = 0, rpm = 900, lag = 0, clear = 0, spin = 0;  // gain: m/s2 along his way; lag: how old his messages are when they come, s
    int lights = 0;
    vec3 off, push, set;  // off: from where he should be to where he is drawn, wears off; push: speed a touch here has given him, until he says so himself
    float turn = 0;       // as off, of his yaw
  };
  Far far_[Speedway::FIELD];
  bool own[Speedway::FIELD] = {};
  static constexpr float THIN = .42f, SOFT = .10f, LOST = 2.5f;  // s: older than that nobody touches him; in which an error wears off; older than that he is not on the track

  // Where he is by now. A car goes on with its turn, and after a tenth of a second rather with that of the track: whoever drives into the turn will steer.
  static void carry(const Far &f, double T, vec3 &p, vec3 &v, quat &q) {
    const Oval &O = gTown.oval;
    float d = clampf((float)((T - f.t) * .001), -.05f, .45f);
    p = f.p, v = f.v, q = f.q;
    const float y0 = gTown.lift(p.x, p.z);
    float turned = 0, gone = 0;
    int hint = -1;
    while (fabsf(d) > 1e-4f) {
      const float h = clampf(d, -.025f, .025f), sp = len(flat(v));
      float r = f.w.y;
      if (sp > 12) {
        float left, bend;
        const float s = O.along({p.x, p.z}, &left, &hint);
        vec2 way;
        O.place(s, left, &way, &bend);
        if (dot(vec2{v.x, v.z}, way) > sp * .8f && left < O.wide(s).y + 1) r = lerp(r, sp * bend / std::max(.3f, 1 - bend * left), smooth(.02f, .20f, gone) * .8f);
      }
      const quat t = qaxis({0, 1, 0}, r * h);
      v = qrot(t, v), turned += r * h;
      if (sp > 1) v += v * (f.gain * h / sp * sat(1 - gone * 2));
      p += v * h, d -= h, gone += fabsf(h);
    }
    q = qnorm(qmul(qaxis({0, 1, 0}, turned), q));
    p.y += gTown.lift(p.x, p.z) - y0;
  }
  void frames(const std::string &b, double at) {  // of the race and of the clock, see Net::frame()
    if (b[0] == 5) return told(b, at);
    if (st < GRID || st > RUN || !timed()) return;
    Unpacker r(b.data() + 1, b.size() - 1);
    const int who = r.u8();
    const double t = r.u32() * .1, T = now();
    if (who == room.me || t > T + 500 || t < T - 5000) return;
    while (!r.bad && r.p < r.e) {
      const int i = r.u8(), bits = r.u8();
      Far f;
      f.p.x = r.f32(4e4f), f.p.y = r.f32(5e3f), f.p.z = r.f32(4e4f);
      f.q = r.q16(), f.v = r.v16(100), f.w = r.v16(1000);
      f.gain = r.i8() * .1f, f.steer = r.i8() * .01f, f.thr = r.u8() / 255.f, f.rpm = std::min(12000.f, (float)r.u16());
      if (r.bad || i >= (int)room.slot.size() || his(i) || (room.slot[i] ? room.slot[i] != who : room.runs != who)) continue;
      if (!gTown.oval.in(f.p.x, f.p.z) || fabsf(f.p.y - gTown.lift(f.p.x, f.p.z)) > 12 || len(f.v) > 70) continue;
      Far &o = far_[i];
      if (o.has && t <= o.t) continue;
      f.has = true, f.thin = bits & 4, f.t = t, f.lights = bits & 1 ? VL_BRAKE : 0;
      f.lag = lerp(o.has ? o.lag : (float)((T - t) * .001), (float)((T - t) * .001), .08f);
      f.push = o.push, f.set = o.set, f.clear = o.clear, f.spin = o.spin, f.drawn = o.drawn;
      if (o.drawn) {  // he stays where he is seen, and slides over from there
        vec3 a, b_, v;
        quat q, k;
        carry(o, T, a, v, q), carry(f, T, b_, v, k);
        f.off = a + o.off - b_, f.turn = wrapPi(yawOf(q) + o.turn - yawOf(k));
        if (len(f.off) > 7) f.off = {}, f.turn = 0;
      }
      o = f;
    }
  }
  static float yawOf(const quat &q) {
    const vec3 f = qrot(q, {1, 0, 0});
    return atan2f(f.z, f.x);
  }
  void send() {
    if (!timed()) return;
    Packer o;
    o.u8(4), o.u32((uint32_t)std::max(0., now() * 10));
    for (size_t i = 0; i < speedway.e.size(); i++) {
      const Vehicle *c = his((int)i) ? speedway.car(speedway.e[i]) : nullptr;
      if (!c) continue;
      o.u8((int)i), o.u8((c->in.brk > .1f) | c->airy << 2);
      o.f32(c->p.x), o.f32(c->p.y), o.f32(c->p.z), o.q16(c->q), o.v16(c->v, 100), o.v16(c->w, 1000);
      o.i8(gain[i] * 10), o.i8(c->steer * 100), o.u8((int)(c->thr * 255)), o.u16((unsigned)clampf(c->rpm, 0, 65535));
    }
    if (o.s.size() > 5) net.wire.send(false, std::move(o.s));
  }
  float gain[Speedway::FIELD] = {}, wasV[Speedway::FIELD] = {};

  // Every step before the cars move: the others where they are by now, solid for whoever drives into them.
  void place() {
    if (onStreet()) return beat();
    if (st != GRID && st != RUN) return;
    beat();
    const double T = now();
    for (int i = 0; i < (int)speedway.e.size() && i < (int)room.slot.size(); i++) {
      Speedway::Entry &e = speedway.e[i];
      Far &f = far_[i];
      if (his(i)) {
        if (!own[i]) take(i);
        continue;
      }
      if (own[i]) {  // somebody else drives it on: it goes its way until he is heard
        own[i] = false;
        if (const Vehicle *c = speedway.car(e)) f = Far(), f.has = f.drawn = true, f.t = T, f.p = c->p, f.v = c->v, f.w = c->w, f.q = c->q, f.rpm = c->rpm, f.steer = c->steer;
      }
      Vehicle *c = speedway.car(e);
      const float age = (float)((T - f.t) * .001);
      if (room.slot[i] < 0 || e.out || (f.has && age > LOST)) {
        if (c) cars.remove(c->id), e.car = -1;
        f.drawn = false;
        continue;
      }
      if (!f.has) {  // on the grid, nothing said yet
        if (c) c->v = c->w = {}, c->mode = VM_RAIL, c->guest = true;
        continue;
      }
      if (!c) {
        if ((e.car = speedway.put(VK_STOCK, e.s, 0, stockPaint(e.paint), 0)) < 0) continue;
        c = &cars.v[e.car], e.gen = c->gen, c->airy = true, f.clear = 0, f.off = {}, f.turn = 0;
      }
      f.off += f.push * DT, f.push *= expf(-DT / (.06f + 2 * clampf(f.lag, 0, .2f)));
      f.off *= expf(-DT / SOFT), f.turn *= expf(-DT / SOFT);
      vec3 p, v;
      quat q;
      carry(f, T, p, v, q);
      c->p = p + f.off, c->q = qnorm(qmul(qaxis({0, 1, 0}, -f.turn), q)), c->v = f.set = v + f.push, c->w = {0, f.w.y, 0};
      f.drawn = true;
      c->mode = VM_RAIL, c->lane = -1, c->driver = DR_RACER, c->guest = c->mission = c->locked = true, c->engine = true;
      c->health = 1, c->fireT = 0, c->wrecked = false, c->boil = c->idle = 0;
      c->steer = f.steer, c->thr = f.thr, c->rpm = damp(c->rpm, f.rpm, 20, DT), c->lights = f.lights, c->in = VehCtl(), c->in.brk = f.lights ? 1 : 0;
      f.spin = fmodf(f.spin + len(v) / c->s().wheelR * DT, TAU);
      for (int w = 0; w < 4; w++) c->spin[w] = f.spin, c->wv[w] = len(v) / c->s().wheelR, c->susp[w] = SUSP_REST;
      // Too old to be true: he can be driven through. Solid again once that has been over for a moment and nobody is inside of him.
      const bool bad = f.thin || age > THIN || f.lag > .32f;
      f.clear = bad ? 0 : f.clear + DT;
      if (bad) c->airy = true;
      else if (c->airy && f.clear > .35f && alone(*c)) c->airy = false;
      if (f.lag > .32f && lagT <= 0) lagT = 40, gDash.hint("The line to " + e.name + " is slow. Until it is better you drive through each other", 5);
    }
    lagT = std::max(0.f, lagT - DT);
  }
  float lagT = 0;
  bool alone(const Vehicle &c) const {  // nobody near enough to be inside of him
    for (auto &q : speedway.e)
      if (const Vehicle *o = speedway.car(const_cast<Speedway::Entry &>(q)); o && o != &c && len(o->p - c.p) < 5.6f) return false;
    return true;
  }
  void take(int i) {  // from here on this game drives it
    own[i] = true;
    Speedway::Entry &e = speedway.e[i];
    e.far_ = room.pass[i].empty() || now() - room.pass[i].back() > 7000;
    Vehicle *c = speedway.car(e);
    if (!c && !room.out.count(i)) {  // nobody has been heard for so long that it was taken off the track
      if ((e.car = speedway.put(VK_STOCK, e.s, 2.2f, stockPaint(e.paint), 9)) < 0) return void(own[i] = false);
      cars.v[e.car].airy = true, e.gen = cars.v[e.car].gen, e.lane = e.want = 2.2f, airT[i] = 0;
      return;
    }
    if (!c || !c->guest) return;
    c->guest = false, c->mode = VM_SIM, c->idle = 0, c->airy = !alone(*c), airT[i] = 0;
    const float v = len(flat(c->v));
    c->gear = v > 28 ? 4 : v > 20 ? 3 : v > 10 ? 2 : 1;
    e.lane = e.want = e.left, e.stopT = e.wrong = 0, e.nerve = 1, e.push = 3;
  }

  // ---- to the track and back ----
  struct Left {
    bool on = false, board = false, mission = false;
    vec3 p;
    float yaw = 0;
    int veh = -1;
    Vehicle car;
    Bike bike;
  } was;
  void go() {  // in the dark: remembers where he was
    if (!was.on) {
      was.on = true, was.p = hero.p, was.yaw = hero.yaw, was.board = hero.mode == PM_BOARD, was.veh = -1;
      if (hero.riding()) {
        Vehicle &c = cars.v[hero.veh];
        was.veh = c.id, was.mission = c.mission, was.car = c, was.bike = gBikes[c.id];
        c.driver = DR_NONE, c.in = VehCtl(), c.v = c.w = {}, c.mission = true;
      }
      const vec2 q = Speedway::SHED;
      player.toFoot({q.x, gTown.lift(q.x, q.y) + CURB, q.y}, 0);
      hero.hp = std::max(hero.hp, .6f);
      net.alone = weather.swept = true;
    }
    W.stream({GhostLap::MID.x, 0, GhostLap::MID.y}, {0, 0, 0}, true);
    speedway.clear();
    speedway.among = speedway.signedIn = true;
    int k = 0;
    for (auto &c : cars.v)  // whoever has left a car on the line finds it in the infield
      if (float l; c.on && !c.guest && c.id != hero.veh && gTown.oval.in(c.p.x, c.p.z) && Oval::inside(gTown.oval.wall, c.p.x, c.p.z) && (gTown.oval.along({c.p.x, c.p.z}, &l), l < 9)) {
        if (!c.his && !c.mission) cars.remove(c.id);
        else c.p = {-13690.f, 0, 5880.f + 7 * k++}, c.p.y = gTown.lift(c.p.x, c.p.z) + .1f, c.q = quat(), c.v = c.w = {};
      }
    for (auto &f : far_) f = Far();
    memset(own, 0, sizeof own);
    unghost();
  }
  std::function<void()> next;  // what is to be done in the dark, when it is still dark for something else
  void dark(std::function<void()> f) {
    if (places.dipT < 0) places.dip(std::move(f));
    else next = std::move(f);
  }
  void back() {  // to where he was
    if (!was.on) return void(st = HOME);
    st = HOME;
    dark([this] { home(); });
  }
  void home() {
    if (!was.on) return;
    const Left o = was;
    was = Left(), st = HOME;
    unghost();
    if (hero.veh >= 0) cars.v[hero.veh].driver = DR_NONE, player.toFoot(hero.p, 0);
    const bool down = hero.dead || hero.busted;
    speedway.clear();
    for (auto &c : cars.v)
      if (c.on && c.kind == VK_STOCK && std::find(speedway.ours.begin(), speedway.ours.end(), c.gen) != speedway.ours.end()) cars.remove(c.id);
    net.alone = weather.swept = false;
    int in = -1;
    if (o.veh >= 0) {
      if (Vehicle &c = cars.v[o.veh]; c.on && c.gen == o.car.gen) in = o.veh;
      else if ((in = cars.spawn(o.car.kind, o.car.p, 0)) >= 0) {
        Vehicle &n = cars.v[in];
        const uint32_t gen = n.gen;
        n = o.car, n.id = in, n.gen = gen, n.tow = -1;
        if (n.dent >= 0) n.dent = gDents.put(n.d), n.dentAt = gDents.puts;
        gBikes[in] = o.bike, gBikes[in].gen = gen;
        if (missions.gift.gen == o.car.gen) missions.gift = {in, gen};
        if (std::find(missions.bought_.begin(), missions.bought_.end(), o.car.gen) != missions.bought_.end()) missions.bought_.push_back(gen);
      }
      if (in >= 0) cars.v[in].mission = o.mission;
    }
    if (down) return;
    W.stream(o.p, {0, 0, 0}, true);
    if (in >= 0) {
      const Vehicle was_ = cars.v[in];
      hero.p = was_.p;
      cars.v[in].stolen = true, front_(in, was_.gen);  // neither a theft nor one more ride
      player.target = in, player.takeWheel(), player.wire = 0;
      Vehicle &c = cars.v[in];
      c.stolen = was_.stolen, c.engine = was_.engine, c.mode = VM_SIM, hero.v = c.v = {};
    } else {
      player.toFoot(o.p, o.yaw), hero.p = o.p;
      if (o.board) player.toBoard(), sk8.vel = {};
      else player.board = true;
    }
    mcam.yaw = cam.yaw = o.yaw;
  }
  static void front_(int veh, uint32_t gen);  // front.h comes later

  // ---- the grid ----
  float wait = 0, outT = 0, sentT = 0, cleanT = 0, airT[Speedway::FIELD] = {}, grassT[Speedway::FIELD] = {}, grassS[Speedway::FIELD] = {};
  int counted = 9;
  bool owes = false;  // the word that he is there: he is, once he also knows the time
  static int crew() {
    const int c = crewPaint();
    return c >= Speedway::FIELD ? c : -1;
  }
  static std::string paint() { return fmt("\"paint\":%d", crew()); }
  void lay() {  // two by two before the line, everybody at the same place in every game
    go();
    st = GRID;
    speedway.stage = Speedway::GREEN, speedway.session = 2, speedway.laps = room.laps, speedway.t = 0, speedway.flag = Speedway::F_NONE;
    std::vector<int> col;
    for (int i = 0; i < STOCK_RENT; i++) col.push_back(i);
    Rng q{room.seed | 1};
    for (int i = STOCK_RENT - 1; i > 0; i--) std::swap(col[i], col[q.i(i + 1)]);
    const float R = gTown.oval.round;
    for (int i = 0; i < (int)room.slot.size(); i++) {
      Speedway::Entry a;
      const Member *m = room.of(room.slot[i]);
      a.paint = m && m->paint > STOCK_RENT && m->paint < STOCKS ? m->paint : col[i % col.size()];
      a.name = m ? m->name : "", a.you = m && m->id == room.me;
      a.skill = RACER[a.paint].skill > 0 ? RACER[a.paint].skill : .85f, a.mu = Speedway::HOT * (.90f + .10f * a.skill);
      a.s = R - 12 - (i / 2) * 9.f - (i & 1) * 1.2f, a.grid = i, a.left = a.lane = a.want = Speedway::abreast(a.s, i & 1), a.think = .1f * i, a.push = 6;
      a.out = room.out.count(i) || room.slot[i] < 0;
      if (!a.out && (a.car = speedway.put(VK_STOCK, a.s, a.left, stockPaint(a.paint), 0)) >= 0) {
        Vehicle &c = cars.v[a.car];
        a.gen = c.gen, c.driver = DR_RACER;
        speedway.seat(c, a.s, a.left, 0);
      }
      speedway.e.push_back(a), speedway.order.push_back(i);
      gain[i] = wasV[i] = airT[i] = grassT[i] = 0, own[i] = his(i);
    }
    if (Speedway::Entry *e = speedway.me(); e && e->car >= 0) speedway.enter(e->car);
    counted = 9, outT = cleanT = 0, owes = true;
    gDash.say("THE GRID", fmt("%d laps. Lefts only", room.laps), 0xffd23a, 2.4f);
  }
  void shed() {  // the race is over: beside the track, until the next one
    st = SHED;
    dark([this] {
      if (st != SHED) return;
      if (hero.veh >= 0) cars.v[hero.veh].driver = DR_NONE;
      const vec2 q = Speedway::SHED;
      player.toFoot({q.x, gTown.lift(q.x, q.y) + CURB, q.y}, -PI / 2), player.board = true;
      speedway.clearField();
      for (auto &c : cars.v)
        if (c.on && std::find(speedway.ours.begin(), speedway.ours.end(), c.gen) != speedway.ours.end()) cars.remove(c.id);
      speedway.stage = Speedway::IDLE, speedway.flag = Speedway::F_NONE;
    });
  }
  void alone() {  // laps against the clock
    if (st == LAPS) return;
    note.clear();
    shutPhone = true;
    dark([this] {
      go();
      st = LAPS;
      Speedway::Entry a;
      a.you = true, a.paint = crew() >= 0 ? crew() : STOCK_RENT;
      a.car = speedway.put(VK_STOCK, Speedway::OUT_S, Speedway::OUT_LEFT, stockPaint(a.paint), 0);
      if (a.car < 0) return home();
      a.gen = cars.v[a.car].gen;
      speedway.e.push_back(a), speedway.stage = Speedway::OPEN;
      speedway.enter(a.car);
      outT = 0;
      gDash.say(ghost.ms ? "AGAINST " + Front_upper(ghost.name) : "AGAINST THE CLOCK", ghost.ms ? fmt("%.3f seconds to beat. It starts with you at the line", ghost.ms * .001f) : "Get out of the car when you are done", 0x7af08a, 4);
    });
  }
  static std::string Front_upper(std::string s) {
    for (char &c : s) c = (char)toupper((unsigned char)c);
    return s;
  }
  bool shutPhone = false;  // handset.h puts it away

  // ---- flags, laps, order ----
  double flagAt() const {
    double t = 1e18;
    for (auto &p : room.pass)
      if ((int)p.size() > (room.street ? 1 : room.laps)) t = std::min(t, p[room.street ? 1 : room.laps]);
    return t;
  }
  // As the server counts it: the first time over the line after the flag has fallen. 0: still out there.
  double homeAt(int i, double flag) const {
    for (size_t n = 1; n < room.pass[i].size(); n++)
      if (room.pass[i][n] >= flag) return room.pass[i][n];
    return 0;
  }
  void passed(int i) {
    if (i >= (int)speedway.e.size()) return;
    Speedway::Entry &e = speedway.e[i];
    const auto &p = room.pass[i];
    e.laps = (int)p.size() - 1;
    if (e.laps > 0) e.last = (float)((p.back() - p[p.size() - 2]) * .001), e.best = e.best > 0 ? std::min(e.best, e.last) : e.last;
    e.far_ = false;
    if (e.you && e.laps > 0 && e.last > 12) stamps.earn(Stamps::LAP_TIME);
  }
  void line(int i, float was, double T) {  // one of ours over the line, and when exactly
    Speedway::Entry &e = speedway.e[i];
    const float R = gTown.oval.round;
    if (e.s > R * .4f && e.s < R * .6f) e.far_ = true;
    const bool over = (was > R * .8f && e.s < R * .2f) || (e.s < R * .1f && was < R * .1f && T - missT[i] > 2000 && e.far_ && !room.pass[i].empty() && T - room.pass[i].back() > 14000);  // the second: it was while nobody drove it
    if (!over || T < room.go || !(e.far_ || room.pass[i].empty())) return;
    const Vehicle &c = *speedway.car(e);
    missT[i] = T;
    e.far_ = false;
    ask("pass", fmt("\"slot\":%d,\"n\":%d,\"at\":%.1f", i, (int)room.pass[i].size(), std::max(room.go, T - e.s / std::max(3.f, Speedway::V2(c)) * 1000)));
  }
  double missT[Speedway::FIELD] = {};
  float prog(int i, double T) const {
    const Speedway::Entry &e = speedway.e[i];
    const float u = e.s / gTown.oval.round;
    const double since = room.pass[i].empty() ? 1e9 : T - room.pass[i].back();
    int n = (int)room.pass[i].size() - 1;
    if (n < 0 && u < .3f && T > room.go) n = 0;  // over the line, the word of it still on its way
    else if (n >= 0 && u < .2f && since > 9000) n++;
    else if (n >= 0 && u > .8f && since < 5000) n--;
    return n + u;
  }

  // ---- every step ----
  void steer(float dt) {  // after the keys, before the cars move
    if (onStreet() && room.phase != "done" && hero.veh >= 0 && !(room.go > 0 && now() >= room.go)) {  // nobody goes before the green
      Vehicle &c = cars.v[hero.veh];
      c.in = VehCtl(), c.in.brk = 1, c.in.hand = true;
    }
    if (Speedway::Entry *e = st == LAPS && robot ? speedway.me() : nullptr) e->cap = 60, speedway.solo(*e, dt);
    if (st != RUN && st != GRID) return;
    const bool go_ = room.phase == "run" && now() >= room.go;
    for (int i = 0; i < (int)speedway.e.size(); i++) {
      Speedway::Entry &e = speedway.e[i];
      Vehicle *c = own[i] ? speedway.car(e) : nullptr;
      if (!c) continue;
      if (!go_ && room.phase != "done") {
        const float thr = c->in.thr;
        c->in = VehCtl(), c->in.brk = 1, c->in.hand = true, c->v.x = c->v.z = 0, c->w = {};
        c->rpm = damp(c->rpm, 900 + 5200 * sat(thr), 8, dt);  // he may rev it
        continue;
      }
      if (!e.you || robot) speedway.drive(e, dt);
      if (e.you && robot) c->in.steer = clampf(c->in.steer + lean, -1, 1);
      c->lee = 1;
      for (auto &o : speedway.e)
        if (&o != &e && speedway.car(o))
          if (const float d = speedway.gapTo(e, o.s); d > 3 && d < 25 && fabsf(o.left - e.left) < 1.6f) c->lee = std::min(c->lee, lerp(.72f, 1.f, (d - 3) / 22));
    }
  }
  bool robot = false;  // a test drives his car as well
  float lean = 0;      // and leans on whoever is beside it

  void step(float dt) {
    if (!Speedway::here()) return;
    speedway.desks = !on();
    if (next && places.dipT < 0) places.dip(std::move(next)), next = nullptr;
    if ((st != HOME || was.on) && !speedway.among) next = nullptr, was = Left(), st = HOME, net.alone = weather.swept = false, forget();  // another game has been loaded
    if (st != HOME && places.dipT < 0 && (!net.on() || hero.dead || hero.busted)) {
      if (room.id && net.on()) ask("leave");
      return back();
    }
    if (st == HOME && room.id && !net.on()) forget();
    if (st == HOME) {
      desk();
      if (room.id && room.street) return town();
      if (room.phase == "grid" && room.id) {
        const char *q = Beam::busy();
        if (!q && places.dipT < 0) shutPhone = true, dark([this] { room.phase == "grid" || room.phase == "run" ? lay() : void(); });
        else if ((wait += dt) > 12) ask("leave"), gDash.say("THEY RACE WITHOUT YOU", q ? "You were busy when it began" : "", 0xff8a5a, 4), room.phase.clear();
      } else if (room.phase == "run" && places.dipT < 0)
        ask("leave"), room.phase.clear();
      return;
    }
    if (st == LAPS) return laps(dt);
    if (st == SHED) {
      if (room.phase == "grid" && places.dipT < 0) return shutPhone = true, dark([this] { room.phase == "grid" || room.phase == "run" ? lay() : void(); });
      const Member *h = room.of(room.host);
      if (places.dipT < 0) gDash.hint(hosts() ? "E: once more. T: the page of the race, also to go home" : "Waiting for " + (h ? h->name : "the others") + " to start the next one. T: the page of the race, also to go home", .2f);
      if (hosts() && gKeys.act.hit && places.dipT < 0) gKeys.act = false, ask("start");
      return;
    }
    race(dt);
  }
  // ---- through the city ----
  bool arrived = false;
  bool onStreet() const { return st == HOME && room.id && room.street && (room.phase == "grid" || room.phase == "run"); }
  // Everybody in his own world, in whatever he has, traffic and police as ever: only the green and the pin are shared.
  void town() {
    if (!onStreet()) return;
    if (room.phase == "grid" && !wait && timed()) {
      wait = 1, counted = 9;
      gDash.pin = {room.to.x, 0, room.to.y}, gDash.pinOn = true;
      ask("ready"), gDash.say("ON THE STREET", "First to the pin. Your brakes are on until the green", 0xffd23a, 2.8f);
    }
    if (!(room.go > 0)) return;
    const double T = now();
    int me_ = -1;
    for (int i = 0; i < (int)room.slot.size(); i++)
      if (room.slot[i] == room.me) me_ = i;
    if (me_ < 0) return;
    if (T < room.go) {
      if (const int n = (int)ceil((room.go - T) * .001); n != counted && n <= 3) counted = n, snd.play(SX_CLICK, .7f, 0, .8f);
      return;
    }
    if (counted) counted = 0, ask("pass", fmt("\"slot\":%d,\"n\":0,\"at\":%.1f", me_, room.go)), snd.play(SX_CATCH, .7f);
    if (!arrived && len(vec2{hero.p.x, hero.p.z} - room.to) < 22 && !hero.dead && !hero.busted) {
      arrived = true, ask("pass", fmt("\"slot\":%d,\"n\":1,\"at\":%.1f", me_, T));
      gDash.say("THERE", "Waiting for the others", 0x7af08a, 4);
    }
  }
  float toGo(const Member &m) const {  // metres to the pin, below 0: not known
    if (m.id == room.me) return len(vec2{hero.p.x, hero.p.z} - room.to);
    for (auto &g : net.guest)
      if (g.second.name == m.name && g.second.here) return len(vec2{g.second.now.p.x, g.second.now.p.z} - room.to);
    if (const Friends::Card *c = friends.of(m.name))
      for (auto &s : friends.spot_)
        if (s.ref == c->ref) return len(vec2{s.p.x, s.p.z} - room.to);
    return -1;
  }
  void desk() {  // at the shed
    const vec3 p{Speedway::SHED.x, gTown.lift(Speedway::SHED.x, Speedway::SHED.y) + CURB, Speedway::SHED.y};
    if (!on() || missions.cur >= 0 || hero.dead || hero.busted || places.dipT >= 0 || !near2(p, hero.p, hero.veh >= 0 ? 9 : 5, 3) || gigs.phone()) return;
    gDash.hint("E: race your friends, or laps against the clock and their best", .2f);
    if (gKeys.act.hit) gKeys.act = false, wantPage = true;
  }
  bool wantPage = false;  // handset.h opens it
  void race(float dt) {
    if (speedway.e.size() > room.slot.size()) return;
    const Oval &O = gTown.oval;
    const double T = now();
    if (owes && timed()) owes = false, ask("ready");
    if (room.go > 0 && st == GRID) st = RUN;
    if (st == RUN && T < room.go) {
      const int n = (int)ceil((room.go - T) * .001);
      speedway.t = 0;
      if (n != counted && n <= 3) counted = n, snd.play(SX_CLICK, .7f, 0, .8f);
    } else if (st == RUN && speedway.flag == Speedway::F_NONE)
      speedway.wave(Speedway::F_GREEN, "GREEN FLAG", 0x5fe07a), speedway.t = 0;
    const bool racing = st == RUN && T >= room.go && room.phase == "run";
    const double flag = flagAt();
    bool yellow = false;
    int most = -1;
    for (int i = 0; i < (int)speedway.e.size(); i++) {
      Speedway::Entry &e = speedway.e[i];
      Vehicle *c = speedway.car(e);
      e.out = room.out.count(i) || room.slot[i] < 0;
      most = std::max(most, e.laps);
      if (!c) continue;
      const float was_ = e.s, v = Speedway::V2(*c);
      e.s = O.along({c->p.x, c->p.z}, &e.left, &e.hint);
      e.lapT = room.pass[i].empty() ? 0 : (float)((T - room.pass[i].back()) * .001);
      if (Far &f = far_[i]; !own[i] && c->mode == VM_SIM) {  // touched: what it did to him goes on until he says so himself
        const vec3 d = flat(c->v - f.set);
        f.push += d * std::min(1.f, 3 / std::max(.01f, len(d)));
      }
      const double home = homeAt(i, flag);
      e.t = (float)home, e.home = home > 0 || room.phase == "done";
      const bool on_ = speedway.onTrack(e);
      e.stopT = racing && v < 5 ? e.stopT + dt : std::max(0.f, e.stopT - dt * 2);
      if (!own[i]) yellow |= racing && T - room.go > 9000 && on_ && v < 9 && !e.home;
      if (!own[i]) continue;
      gain[i] = damp(gain[i], clampf((v - wasV[i]) / dt, -12, 12), 14, dt), wasV[i] = v;
      if (!racing) continue;
      line(i, was_, T);
      vec2 way;
      O.place(e.s, e.left, &way);
      const float face = dot(vec2{c->fwd().x, c->fwd().z}, way);
      e.spun = false;
      if (T - room.go > 9000 && on_ && !e.home && (v < 9 || face < .2f)) yellow = true;
      rescue(i, *c, e, on_, v, dt);
    }
    if (racing) {
      if (flag < 1e17 && speedway.flag != Speedway::F_CHECKER) speedway.wave(Speedway::F_CHECKER, "CHEQUERED FLAG", 0xffffff);
      else if (flag > 1e17 && most == room.laps - 1 && most > 0 && speedway.flag != Speedway::F_WHITE) speedway.wave(Speedway::F_WHITE, "WHITE FLAG", 0xffffff);
      else if (flag > 1e17 && most < room.laps - 1 && T - room.go > 9000) {  // only a warning: nobody slows down for a pace car in a race this short
        cleanT = yellow ? 0 : cleanT + dt;
        if (yellow && speedway.flag == Speedway::F_GREEN) speedway.wave(Speedway::F_YELLOW, "WATCH OUT, A CAR IN THE WAY", 0xffd23a);
        else if (speedway.flag == Speedway::F_YELLOW && cleanT > 1.5f) speedway.flag = Speedway::F_GREEN, speedway.flagT = 0;
      }
      const auto before = [&](int a, int b) {
        const auto &x = speedway.e[a], &y = speedway.e[b];
        if (x.home != y.home) return x.home;
        if (x.out != y.out) return !x.out;
        if (x.home) return x.laps != y.laps ? x.laps > y.laps : x.t < y.t;
        return prog(a, T) > prog(b, T);
      };
      std::stable_sort(speedway.order.begin(), speedway.order.end(), before);
      for (size_t i = 0; i < speedway.order.size(); i++) speedway.e[speedway.order[i]].place = (int)i + 1;
    }
    if (st == RUN || st == GRID)
      if ((sentT += dt) >= 1 / 30.f - 1e-4f) sentT = 0, send();
    Speedway::Entry *e = speedway.me();
    if (!e || room.phase == "done" || e->home || places.dipT >= 0) return;
    if (const Vehicle *c = speedway.car(*e); c && hero.veh != c->id && hero.mode != PM_ENTER) {
      gDash.hint("Back in the car, or the race goes on without you", .3f);
      if ((outT += dt) > 9) ask("leave"), outT = -99;
    } else if (c)
      outT = 0;
    hero.hp = std::max(hero.hp, .5f);  // six belts, a helmet and a cage
  }
  // Nobody is out for good: a car that is broken, on its roof, stuck, in the infield or over the wall is put back where it left the track, at walking pace, and nobody can touch it
  // until it is clear of the others. That costs more time than it could ever win.
  void rescue(int i, Vehicle &c, Speedway::Entry &e, bool on_, float v, float dt) {
    const bool broken = c.wrecked || c.health < .08f || c.broken >> VP_WHEEL_FL & 15 || c.up().y < .3f;
    if (on_) grassS[i] = e.s;
    grassT[i] = !on_ || broken || v < 3 ? grassT[i] + dt : std::max(0.f, grassT[i] - dt * 2);
    if (const float lim = broken || !on_ ? 2.6f : e.you ? 7.f : 5.f; grassT[i] > lim) {
      grassT[i] = 0;
      Places::mend(c), speedway.seat(c, grassS[i], 2.2f, 9), c.airy = true, airT[i] = 0;
      e.hint = -1, e.lane = e.want = 2.2f, e.stopT = 0;
      if (e.you) gDash.hint("The crew has put you back on the track", 3);
    }
    if (c.airy && (airT[i] += dt) > 2.5f && alone(c)) c.airy = false;
  }
  void finish() {
    if (!room.street && speedway.flag != Speedway::F_CHECKER) speedway.wave(Speedway::F_CHECKER, "CHEQUERED FLAG", 0xffffff);
    int place = 0, n = 0;
    for (auto &q : room.end) {
      n++;
      if (room.slot[q.slot] == room.me) place = n;
    }
    if (!room.street) {
      speedway.stage = Speedway::OVER;
      speedway.order.clear();
      for (auto &q : room.end) speedway.order.push_back(q.slot);
    }
    if (!place) return;
    if (place <= 3 && !room.street) speedway.cheer(.9f);
    const char *th = place == 1 ? "ST" : place == 2 ? "ND" : place == 3 ? "RD" : "TH";
    gDash.say(place == 1 ? std::string("YOU WON THE RACE") : fmt("%d%s OF %d", place, th, n), "", place == 1 ? 0xffd23a : 0xf2f0ea, 5);
  }

  // ---- laps against the clock ----
  int shade = -1;  // the car that shows the other lap
  uint32_t shadeGen = 0;
  float gapT = 0, lapWas = 0;
  void unghost() {
    if (shade >= 0 && cars.v[shade].on && cars.v[shade].gen == shadeGen) cars.remove(shade);
    shade = -1, speedway.ghostOn = false;
  }
  void laps(float dt) {
    Speedway::Entry *e = speedway.me();
    const Vehicle *c = e ? speedway.car(*e) : nullptr;
    if (!c) return back();
    hero.hp = std::max(hero.hp, .5f);
    if (hero.veh != c->id && hero.mode != PM_ENTER) {
      gDash.hint("Done for today? Back in the car for more laps", .3f);
      if ((outT += dt) > 3.5f) back();
      return;
    }
    outT = 0;
    if (Vehicle &q = cars.v[c->id]; q.wrecked || q.health < .08f || q.broken >> VP_WHEEL_FL & 15 || q.up().y < .3f) {
      if ((cleanT += dt) > 2.5f) cleanT = 0, Places::mend(q), speedway.seat(q, O_s(q), 2.2f, 9), speedway.rolling = false, gDash.hint("The crew has put it together again", 3);
    } else
      cleanT = 0;
  }
  static float O_s(const Vehicle &c) { return gTown.oval.along({c.p.x, c.p.z}); }
  // After speedway.clock(), wherever and whenever a clock runs for him: writes his lap down, shows the other one, and hands in what is better.
  void record() {
    const bool runs = speedway.rolling && hero.veh >= 0;
    const Vehicle *c = runs ? &cars.v[hero.veh] : nullptr;
    const float t = speedway.lapT;
    if (runs && t < lapWas - 1) handIn(speedway.lap);
    if (!runs || t < lapWas) mine.at.clear();
    lapWas = runs ? t : 0;
    if (runs) {
      const float next = mine.at.size() * .1f;
      if (t >= next && mine.at.size() < 900) {
        const vec2 v{c->v.x, c->v.z};
        mine.at.push_back({vec2{c->p.x, c->p.z} + v * (next - t), c->yaw(), c->steer});
      }
    }
    if (st != LAPS || !ghost.ms) return;
    if (!runs || t > ghost.ms * .001f + 1.5f) return unghost();
    if (shade < 0 || !cars.v[shade].on || cars.v[shade].gen != shadeGen) {
      if ((shade = cars.spawn(VK_STOCK, c->p + vec3{0, 30, 0}, 0, VM_RAIL, stockPaint(8))) < 0) return;
      shadeGen = cars.v[shade].gen;
    }
    Vehicle &g = cars.v[shade];
    vec2 v, sl;
    const GhostLap::At a = ghost.when(t, &v);
    gTown.oval.grid(a.p.x, a.p.y, &sl);
    const vec3 n = Town::normal(sl);
    g.p = {a.p.x, gTown.lift(a.p.x, a.p.y) + .03f, a.p.y}, g.q = qbasis(norm(projPlane(yawDir(a.yaw), n)), n), g.v = {v.x, 0, v.y}, g.w = {};
    g.mode = VM_RAIL, g.lane = -1, g.airy = g.guest = g.mission = g.locked = true, g.engine = false, g.driver = DR_RACER, g.steer = a.steer;
    for (int w = 0; w < 4; w++) g.spin[w] = fmodf(g.spin[w] + len(v) / g.s().wheelR * DT, TAU), g.susp[w] = SUSP_REST;
    float left;
    const float s = gTown.oval.along({c->p.x, c->p.z}, &left);
    speedway.ghostOn = true;
    if (t > .5f || s < gTown.oval.round * .5f) speedway.ghostGap = t - ghost.timeAt(s);
  }
  void handIn(float secs) {
    const Vehicle &c = cars.v[hero.veh];
    const int ms = (int)lroundf(secs * 1000);
    if (c.kind != VK_STOCK || ms < 15000 || ms > 90000 || (int)mine.at.size() != ms / 100 + 1) return;
    int known_ = 0;
    for (auto &q : best)
      if (q.ref.empty()) known_ = q.ms;
    if (st == LAPS && ghost.ms) gDash.say(ms < ghost.ms ? "FASTER" : fmt("%.3f", secs), fmt("%+.3f against %s", (ms - ghost.ms) * .001f, ghost.name.c_str()), ms < ghost.ms ? 0x7af08a : 0xf2f0ea, 3);
    if (!on() || (known_ && ms >= known_)) return;
    mine.ms = ms;
    ask("lap", fmt("\"ms\":%d,\"ghost\":\"", ms) + Wire::pack64(mine.pack()) + "\"");
    if (st == LAPS && ghost.ms && ghost.ref.empty()) ghost.read(mine.pack(), ms), ghost.name = "YOUR BEST";
  }

  // ---- the page, among the contacts ----
  enum Does { PAGE = 60, JOIN, NEW, CLOCK, LAP, START, WHERE, LAPS_, CARS, GO, INFO, UP };
  static bool turns(int does) { return does == LAPS_ || does == CARS || does == WHERE; }
  std::string brief() const { return st == LAPS ? "you are at the track" : room.id ? fmt("%zu in your race", room.m.size()) : !open.empty() ? open[0].name + " puts a race together" : "best laps, and races of up to 8"; }
  std::vector<Row> rows() const {
    std::vector<Row> o;
    const auto secs = [](int ms) { return fmt("%.3f s", ms * .001f); };
    if (st == LAPS) o.push_back({GO, "GO HOME", "back to where you were"});
    if (room.id) {
      const Member *h = room.of(room.host);
      if (room.phase == "open") {
        if (hosts()) o.push_back({START, "START", room.street ? room.m.size() > 1 ? "stand beside each other for it" : "a friend has to come in first" : room.m.size() > 1 ? fmt("%zu of you", room.m.size()) + (room.cars > (int)room.m.size() ? fmt(" and %d of the game", room.cars - (int)room.m.size()) : "") : room.cars > 1 ? "against drivers of the game" : "alone, until a friend comes in"});
        else o.push_back({INFO, "WAIT FOR " + (h ? h->name : ""), room.street ? "through town, from where the host stands" : fmt("%d laps", room.laps) + (room.cars ? fmt(", at least %d cars", room.cars) : ""), "", "", true});
        if (hosts()) o.push_back({WHERE, "WHERE", room.street ? "from here to your pin" : "at the speedway"});
        if (hosts() && !room.street) o.push_back({LAPS_, "LAPS", fmt("%d", room.laps)}), o.push_back({CARS, "FILL THE FIELD", room.cars ? fmt("up to %d cars", room.cars) : "friends only"});
      } else
        o.push_back({INFO, "THE RACE IS ON", "", "", "", true});
      o.push_back({GO, "LEAVE THE RACE", atTrack() ? "back to where you were" : ""});
      for (auto &q : room.m) o.push_back({INFO, q.name, q.id == room.host ? "holds the race" : "is in", "", &q == &room.m[0] ? "IN THIS RACE" : "", true});
      return o;
    }
    if (st != LAPS)
      for (auto &q : open) o.push_back({JOIN, "JOIN " + q.name, q.street ? fmt("through town, %d in it", q.n) : fmt("%d laps, %d in it", q.laps, q.n), fmt("%d", q.id)});
    if (st != LAPS) o.push_back({NEW, "PUT A RACE TOGETHER", "your contacts hear of it"});
    if (st != LAPS) o.push_back({CLOCK, "LAPS AGAINST THE CLOCK", "alone on the track"});
    for (size_t i = 0; i < best.size(); i++) o.push_back({LAP, fmt("%zu  ", i + 1) + (best[i].ref.empty() ? "YOU" : best[i].name), "race it: " + secs(best[i].ms) + ", " + Friends::since(best[i].at), best[i].ref, i ? "" : "BEST LAPS: CHOOSE ONE TO RACE IT"});
    o.push_back({UP, "BACK"});
    return o;
  }
  void turn(const Row &r, int dx) {
    static const int L[] = {3, 5, 8, 10, 15, 20, 30, 50}, C[] = {0, 4, 6, 8, 10, 12, 16};
    const auto next = [&](const int *l, int n, int v) {
      int i = 0;
      while (i + 1 < n && l[i] < v) i++;
      return l[(i + dx + n) % n];
    };
    if (!hosts()) return;
    if (r.does == WHERE) {
      if (st != HOME) return void(note = "Go home for that: it begins where you stand.");
      if (!room.street && !gDash.pinOn) return void(note = "Put your pin on the city map first.");
      return ask("set", room.street ? "\"kind\":\"oval\"" : fmt("\"kind\":\"street\",\"to\":[%.0f,%.0f]", gDash.pin.x, gDash.pin.z));
    }
    if (r.does == LAPS_) room.laps = next(L, 8, room.laps);
    if (r.does == CARS) room.cars = next(C, 7, room.cars);
    ask("set", fmt("\"laps\":%d,\"cars\":%d", room.laps, room.cars));
  }
  bool act(const Row &r) {  // true: up to the contacts again
    note.clear();
    const char *q = st == HOME ? Beam::busy() : nullptr;
    if ((r.does == CLOCK || r.does == LAP) && !gigs.inBook()) return note = "Take the phone out for that, on the street: T, then Contacts.", false;  // from the menu nobody can be carried anywhere
    const auto no = [&] { note = std::string("Not now: ") + why(q) + "."; };
    switch (r.does) {
      case JOIN: return ask("join", "\"id\":" + r.id + "," + paint()), false;
      case NEW: return ask("open", fmt("\"laps\":%d,\"cars\":%d,", 8, 8) + paint()), false;
      case CLOCK: return q ? no() : (void)(ghost = GhostLap(), alone()), false;
      case LAP: return q ? no() : (void)(ghostAsked = true, ask("ghost", "\"ref\":\"" + r.id + "\"")), false;
      case START: return ask("start"), false;
      case WHERE:
      case LAPS_:
      case CARS: return turn(r, 1), false;
      case GO:
        if (room.id) ask("leave");
        else shutPhone = true, back();
        return false;
      case UP: return true;
    }
    return false;
  }
  static std::string why(const char *q) {  // in the words of the phone
    std::string s = q ? q : "";
    for (char &c : s) c = (char)tolower((unsigned char)c);
    return s;
  }

  // ---- the result ----
  void show(bool help) const {
    if (help) return;
    const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    if ((st == RUN || onStreet()) && room.go > 0 && room.phase == "run")  // where everybody looks
      if (const double t = room.go - now(); t < 3000 && t > -1200) ink.text(FN_STEN, 92, ink.W * .5f, ink.H * .22f, C(t > 0 ? 0xffd23a : 0x5fe07a), t > 0 ? fmt("%d", (int)ceil(t * .001)) : "GREEN", 0, Hud::ol(4));
    if (onStreet() && room.go > 0) {  // who is how far from the pin
      std::vector<std::pair<float, const Member *>> l;
      for (auto &q : room.m) l.push_back({toGo(q), &q});
      std::sort(l.begin(), l.end(), [](const auto &a, const auto &b) { return (a.first < 0 ? 1e9f : a.first) < (b.first < 0 ? 1e9f : b.first); });
      hud.aside = 238;
      ink.box(26, 28, 230, 40 + 20.f * l.size(), 8, C(0x101418, .72f));
      ink.text(FN_CAPS, 15, 38, 46, C(0xffd23a), "TO THE PIN");
      if (now() > room.go) ink.text(FN_CAPS, 15, 244, 46, C(0xf4f3ee), fmt("%.0f s", (now() - room.go) * .001), 1);
      for (size_t i = 0; i < l.size(); i++) {
        const unsigned c = l[i].second->id == room.me ? 0xffd23a : 0xe8eaec;
        ink.fit(FN_BODY, 16, 38, 68 + 20.f * i, C(c), l[i].second->name, 140);
        ink.text(FN_BODY, 16, 244, 68 + 20.f * i, C(c), l[i].first < 0 ? "" : l[i].first < 22 ? "there" : fmt("%.1f km", l[i].first * .001f), 1);
      }
      return;
    }
    if ((st != RUN && !room.street) || room.phase != "done" || room.end.empty()) return;
    const int n = (int)room.end.size();
    const float w = 520, h = 64 + 24.f * n + 14, x = ink.W * .5f - w * .5f, y = std::max(60.f, ink.H * .46f - h * .5f);
    ink.box(x, y, w, h, 10, C(0x101418, .84f));
    ink.checkRow(x + 16, y + 44, w - 32, 3.6f, .85f);
    ink.text(FN_STEN, 24, x + 20, y + 24, C(Ink::CAB), "RESULT");
    ink.text(FN_CAPS, 13, x + w - 20, y + 26, C(0xb8bcc0), room.street ? "" : "BEST LAP", 1);
    for (int i = 0; i < n; i++) {
      const auto &q = room.end[i];
      static const Speedway::Entry none;
      const bool car = !room.street && q.slot < (int)speedway.e.size();
      const auto &e = car ? speedway.e[q.slot] : none;
      const Member *mate = room.of(room.slot[q.slot]);
      const float m = y + 70 + 24 * i;
      const bool you = room.slot[q.slot] == room.me;
      const unsigned col = you ? 0xffd23a : 0xf0f0ec;
      const auto g = room.gone.find(q.slot);
      const std::string who = you ? net.me : g != room.gone.end() ? g->second : mate ? mate->name : !e.name.empty() ? e.name : std::string(RACER[e.paint].who);
      const vec3 p = stockPaint(e.paint);
      ink.text(FN_CAPS, 16, x + 44, m, C(col), fmt("%d", i + 1), 1);
      if (car) ink.box(x + 54, m - 8, 28, 16, 2, {p.x, p.y, p.z, 1});
      if (car) ink.text(FN_CAPS, 13, x + 68, m, C(RACER[e.paint].ink), fmt("%d", RACER[e.paint].no), 0);
      ink.fit(FN_BODY, 18, x + 94, m, C(col), who, 200);
      const auto &l = room.end[0];
      const std::string t = !q.ms ? (g != room.gone.end() ? "left, " : "out, ") + (room.street ? "not there" : fmt("%d laps", q.laps)) : !i ? fmt("%d:%06.3f", q.ms / 60000, (q.ms % 60000) * .001) : q.laps < l.laps ? fmt("%d lap%s down", l.laps - q.laps, l.laps - q.laps > 1 ? "s" : "") : fmt("+%.3f", (q.ms - l.ms) * .001);
      ink.text(FN_BODY, 17, x + 404, m, C(col), t, 1);
      ink.text(FN_BODY, 17, x + w - 20, m, C(0x7af08a), q.best && !room.street ? fmt("%.3f", q.best * .001) : "", 1);
    }
  }
};
static Rivals rivals;
bool Net::track(const Js &m) { return rivals.hear(m); }
void Net::rival(const std::string &b, double at) { rivals.frames(b, at); }
std::vector<Friends::Row> Friends::track() const { return rivals.rows(); }
bool Friends::trackAct(const Row &r) { return rivals.act(r); }
void Friends::trackTurn(const Row &r, int dx) { rivals.turn(r, dx); }
bool Friends::trackTurns(int does) { return Rivals::turns(does); }
void Friends::trackRow(std::vector<Row> &o) const {
  if (rivals.on()) o.push_back({Rivals::PAGE, "RACES AT THE SPEEDWAY", rivals.brief(), "", "DELAWARE SPEEDWAY", false, rivals.open.empty() && !rivals.room.id ? 0u : 0xffc531u});
}
const std::string &Friends::trackNote() const { return rivals.note; }
