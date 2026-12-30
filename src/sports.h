// ============================================================================
//  11i. SPORTS
//     What can be played at the real grounds of grounds.h, in its season: the
//     hooks into the game, the people he plays with, what they stake, and the
//     ladder of better ones. Each game is a file of its own, sport_*.h.
//     While he plays his mode is PM_SPORT: the game moves him, draws his body
//     and has the keys. Alone only: others online would not see the ball.
// ============================================================================

struct SportMan {
  enum { SKATES = 1, STICK = 2, SLED = 4, RACKET = 8, ROD = 16 };
  Skel sk;
  int16_t look = -1;  // into Sports::looks, -1: himself, whom Player draws
  int16_t kit = 0;
  vec3 a, b, n;  // where the long thing in his hands begins and ends, and the way its face looks
};
struct SportFrame {
  static const int MEN = 6;
  float t = 0;
  int n = 0, ball = 0;  // which kind of ball, 0 none
  SportMan man[MEN];
  vec3 p, up{0, 1, 0};
  float turn = 0;
  vec3 spot;  // a ring on the ground that shows where to be, y below -900: none
};
// Somebody to beat. The next one waits until the one before has lost.
struct Rival {
  const char *who, *hello, *beaten, *wins;
  float skill;
  uint32_t seed;
  bool fem;
};
struct Sport {
  enum Kind { SHINNY, SLED, HOOPS, TENNIS, DISC, FISH, KINDS };
  // What is offered in this version: 0 takes a sport off the map and its people away. Skating without a match goes with shinny.
  static bool on(int k) {
    static const bool ON[KINDS] = {1, 1, 1, 1, 1, 1};  // in the order above
    return ON[std::max(0, k)];
  }
  virtual ~Sport() {}
  virtual void idle(float dt) = 0;                   // every tick while he does not play: who is about, and the question whether he will
  virtual void play(const Input &in, float dt) = 0;  // every tick while he does. Moves hero
  virtual void leave() = 0;                          // puts him back on his feet, at any moment
  virtual Skel body() const = 0;
  virtual bool view(View &v, float yaw, float pitch, int mode, const Snap &s) = 0;  // from s, which lies between two ticks
  virtual void frame(SportFrame &f) = 0;             // what is seen in this tick. f.n 0: nothing
  virtual void show() {}                             // over the picture
  virtual std::vector<KeyRow> keys() const = 0;
  // Who is to be beaten at it, below 0: nobody. And whether it can be played at this time of the year.
  virtual int sort() const { return -1; }
  virtual const std::vector<Rival> *rivals() const { return nullptr; }
  virtual const char *where() const { return ""; }
  virtual bool season() const { return true; }
};

struct Sports {
  Sport *now = nullptr;
  std::vector<Sport *> all;
  // ---- kept in the save: of each kind the rung he stands on, games won, the day of the next rematch, his best ----
  static constexpr int KEEP = Sport::KINDS * 4;
  int kept[KEEP] = {};
  int &rung(int k) { return kept[k * 4]; }
  int &won(int k) { return kept[k * 4 + 1]; }
  int &again(int k) { return kept[k * 4 + 2]; }
  int &best(int k) { return kept[k * 4 + 3]; }

  // ---- who they are ----
  static const int LOOKS = 64;
  Look looks[LOOKS];
  int nlook = 0;
  int cast(Look l) {
    looks[nlook] = l;
    const int k = nlook;
    nlook = (nlook + 1) % LOOKS;
    return k;
  }
  static Look person(uint32_t seed, int fem = -1, bool runs = false) {  // grown up, nothing in his hands, dressed for the season. runs: the caller sees to that
    Rng r(seed * 7919 + 13);
    Look l = randomLook(r);
    for (int i = 0; i < 40 && ((fem >= 0 && l.fem != (bool)fem) || l.wear & (WR_VEST | WR_APRON | WR_BADGE | WR_BRASS)); i++) l = randomLook(r);
    l.bag = l.hold = 0, l.phones = l.skirt = false;
    l.wear &= ~(WR_CAMERA | WR_POUCH);
    l.scale = clampf(l.scale, .94f, 1.06f), l.belly = std::min(l.belly, .5f);
    if (runs) return l;
    l = outside(l);
    l.skirt = false;
    return l;
  }

  // ---- stakes ----
  static long stake(int i) {
    static const long k[] = {0, 10, 20, 50};
    return k[i & 3];
  }
  int bet = 1;
  long pot = 0;  // his own part, already out of his pocket
  bool ante(long d) {
    if (d > 0 && !places.spend(d)) return false;
    pot = d;
    return true;
  }
  // The end of a match against rung k of the ladder l.
  void settle(int kind, const std::vector<Rival> &l, int k, bool win, const std::string &score, const char *trophy) {
    const Rival &q = l[(size_t)k];
    const long d = pot;
    pot = 0;
    if (!win) {
      gDash.say("LOST " + score, d ? "$" + commas(d) + " the poorer" : "Next time", 0xf08a6a, 3.4f);
      gDash.talk(q.who, q.wins);
      return;
    }
    won(kind)++;
    if (kind == Sport::HOOPS) stamps.earn(Stamps::HOOPS);
    if (kind == Sport::TENNIS) stamps.earn(Stamps::TENNIS);
    if (kind == Sport::DISC) stamps.earn(Stamps::DISC);
    if (d) places.pay(2 * d);
    snd.play(SX_CHEER, .5f);
    const bool rematch = again(kind) > 0 && again(kind) <= gEnv.day;
    if (rematch) again(kind) = 0;
    if (k == rung(kind) && k + 1 < (int)l.size()) {
      rung(kind)++;
      gDash.say("YOU WIN " + score, std::string("Next up: ") + l[(size_t)k + 1].who, 0x7af08a, 3.6f);
    } else if (k == rung(kind)) {
      rung(kind)++, again(kind) = gEnv.day + 7;
      places.pay(200);
      gDash.say(trophy, "Yours, with $200 in it. " + std::string(q.who) + " wants it back next week", 0xf5c22a, 5);
    } else if (rematch) {
      again(kind) = gEnv.day + 7;
      places.pay(100);
      gDash.say("YOU KEEP IT", "$100 out of the hat. Same time next week", 0xf5c22a, 4);
    } else
      gDash.say("YOU WIN " + score, d ? "$" + commas(2 * d) + " out of the hat" : "Bragging rights", 0x7af08a, 3.4f);
    gDash.talk(q.who, q.beaten);
  }
  int facing(int kind, const std::vector<Rival> &l) { return std::min(rung(kind), (int)l.size() - 1); }
  bool champion(int kind, const std::vector<Rival> &l) { return rung(kind) >= (int)l.size(); }

  // ---- the question at the ground ----
  // True when he has just said yes. what: "play Gord, first to five".
  bool ask(const std::string &what, bool bets = true, long fee = 0) {
    if (gDash.owned()) return false;
    if (bets && gKeys.retry) gKeys.retry = false, bet = (bet + 1) % 4, snd.play(SX_CLICK, .4f, 0, 1.4f);
    gDash.hint("E: " + what + (fee ? ", $" + commas(fee) : "") + (!bets ? "" : stake(bet) ? ".  [T] Bet: $" + commas(stake(bet)) : ".  [T] No bet"), .2f);
    if (!gKeys.act) return false;
    gKeys.act = false;
    if (fee + (bets ? stake(bet) : 0) > hero.cash) return gDash.hint("You do not have that much on you", 2.5f), false;
    if (fee && !places.spend(fee)) return false;
    return ante(bets ? stake(bet) : 0);
  }
  void settleBack() {  // he was called away before it began
    if (pot) places.pay(pot);
    pot = 0;
  }
  static inline float let = 0;  // a job that wants him to play sets this to .5 in every tick: matches are offered although it runs
  static bool free() { return hero.mode == PM_FOOT && !hero.dead && !hero.busted && hero.heat <= 0 && (missions.cur < 0 || let > 0) && !places.busy() && places.dipT < 0 && !missions.talking(); }  // a fade to its end: a second one is not taken
  static bool alone() {  // says so where he would ask
    if (!gEnv.live) return true;
    gDash.hint("Only in your own game: the others here could not see it", .2f);
    return false;
  }
  void begin(Sport *s) {
    now = s;
    hero.v = player.hv = {0, 0, 0};
    player.mode(PM_SPORT);
    player.aiming = false, player.aimW = 0;
    viewT = 0;
  }
  void end(vec3 p, float yaw) {  // on his feet
    now = nullptr;
    if (hero.mode != PM_SPORT) return;
    player.toFoot(p, yaw);
    mcam.yaw = cam.yaw = yaw;
  }
  // Back to the street, in the dark. Kept until the fade is taken: one that is still running would swallow it, and he would never get away.
  std::function<void()> off;
  void away(std::function<void()> f) { off = std::move(f); }
  void quit() {  // he is needed elsewhere: another game is loaded, the police, a car
    if (!now) return;
    Sport *s = now;
    s->leave();
    now = nullptr, pot = 0;
    if (hero.mode == PM_SPORT) player.toFoot(hero.p, hero.yaw);
  }
  void reset(const int *k) {
    quit();
    if (pot && places.dipT >= 0) places.dipT = -1, places.dipDo = nullptr;  // he had said yes in the other game
    pot = 0;
    std::copy(k, k + KEEP, kept);
    n = 0, lastTick = -1;
  }

  // Whoever lost the trophy wants it back: said once a day, from that day on.
  int told = -1;
  float tellT = 0;
  void remind(float dt) {
    if ((tellT += dt) < 20) return;
    tellT = 0;
    if (told == gEnv.day || !free() || !gDash.line.empty()) return;
    for (Sport *s : all) {
      const int k = s->sort();
      if (k < 0 || !Sport::on(k) || !again(k) || again(k) > gEnv.day || !s->season()) continue;
      told = gEnv.day;
      gDash.talk(s->rivals()->back().who, std::string("It's been a week. I want it back. ") + s->where());
      return;
    }
  }
  static inline void (*test)() = nullptr;      // for tests: called first in every tick
  static inline void (*bot)(Input &) = nullptr;  // for tests: somebody else has the keys
  // ---- once a tick ----
  void keys(Input in) {
    if (!now) return void(player.toFoot(hero.p, hero.yaw));
    if (places.dipT >= 0) in.hit[K_ENTER] = false;
    if (bot) {
      Input k;
      bot(k);
      return now->play(k, DT);
    }
    now->play(in, DT);
  }
  void step(float dt) {
    if (!gTown.on || hero.p.x != hero.p.x) return;
    let = std::max(0.f, let - dt);
    if (test) test();
    if (now) lastTick = recd.count;
    if (!now) off = nullptr;
    else if (off && places.dipT < 0) places.dip(std::move(off)), off = nullptr;
    if (gEnv.live && (now || pot)) settleBack(), quit();  // he has gone online: the others would not see it
    if (now && (hero.mode != PM_SPORT || hero.dead || hero.busted || hero.heat > 0)) {  // knocked over, arrested
      Sport *s = now;
      now = nullptr;
      const PMode m = (PMode)hero.mode;
      if (m == PM_SPORT) s->leave(), player.toFoot(hero.p, hero.yaw);
      else s->leave();
      pot = 0;
    }
    if (now) gKeys.act = gKeys.retry = false, Keys::claim();
    else
    {
      for (Sport *s : all)
        if (Sport::on(s->sort())) s->idle(dt);
      if (!gEnv.live) remind(dt);
    }
    if (ring.empty() && !now && !busy) return;
    if (ring.empty()) ring.resize(CAP);
    SportFrame &f = ring[(size_t)(n % CAP)];
    f.n = 0, f.ball = 0, f.t = gTime, f.spot = {0, -1e3f, 0};
    if (now) now->frame(f);
    else if (busy) busy->frame(f);
    n++;
    busy = nullptr;
    if (now) viewT += dt;
  }
  Sport *busy = nullptr;  // whose people are about although he does not play, set by idle()
  float viewT = 0;
  long lastTick = -1;  // when he last played, in ticks of the recording: clips do not know the others, the ball or the sled
  float seenT = 0;
  float since(const Snap &s) {  // the picture before
    const float d = s.t - seenT;
    seenT = s.t;
    return clampf(d, 0, .05f);
  }

  // ---- seen, also in a replay ----
  static const long CAP = 120 * 32;
  std::vector<SportFrame> ring;
  long n = 0;
  static vec3 grip(const Skel &k, int q) {  // the middle of a closed fist
    const vec3 h = k.j[q ? J_HAR : J_HAL], fd = norm(h - k.j[q ? J_ELR : J_ELL]), pm = k.j[q ? J_PMR : J_PML] - h;
    if (len(pm) < .03f) return h + fd * .07f;
    const vec3 x = projPlane(fd, norm(pm));
    return h + (len(x) > .1f ? norm(x) : fd) * .075f + norm(pm) * .028f;
  }
  static void bladeUnder(MB &m, const Skel &k, int q) {
    const vec3 an = k.j[q ? J_ANR : J_ANL], so = k.j[q ? J_SOR : J_SOL], up = norm(an - so), x = norm(projPlane(k.j[q ? J_TOER : J_TOEL] - an, up)), z = cross(x, up);
    m.X = frame(x, up, z, so);
    m.st = S(0x1d1f23, M_PLAIN, .4f);
    m.bbox({-.075f, -.030f, -.020f}, {.195f, .004f, .020f});
    m.st = S(0xc8ccd0, M_METAL, .22f, 0, .8f);
    m.bbox({-.085f, -.062f, -.0025f}, {.205f, -.028f, .0025f});
    m.X = mat4();
  }
  static void stick(MB &m, vec3 a, vec3 b, vec3 n) {  // a: butt, b: heel on the ice, n: the way the blade points
    const vec3 u = norm(b - a), w = norm(cross(u, n));
    m.st = S(0xe8e6e0, M_CLOTH, .9f);
    m.cyl(a, a + u * .03f, .019f, .019f, 7);
    m.st = S(0x23262c, M_PLAIN, .45f);
    m.cyl(a + u * .02f, b - u * .06f, .0135f, .0125f, 6, false);
    m.st = S(0xd9d4c8, M_PLAIN, .6f);
    m.cyl(a + u * .03f, a + u * .16f, .0155f, .0155f, 7, false);
    const vec3 up = norm(vec3{0, 1, 0} - n * n.y);
    m.st = S(0x17181b, M_CLOTH, .85f);
    vec3 p = b - u * .07f;
    for (int i = 0; i < 4; i++) {  // the blade, a little curved
      const vec3 q = b + n * (.075f * (i + 1)) + w * (.0045f * (i + 1) * (i + 1) * .5f) + up * .034f;
      m.X = frame(norm(q - p), up, cross(norm(q - p), up), (p + q) * .5f);
      const float L = len(q - p) * .5f + .004f;
      m.bbox({-L, i ? -.034f : -.028f, -.005f}, {L, i ? .034f : .028f, .005f});
      m.X = mat4();
      p = q;
    }
  }
  void (*fishOf)(MB &, vec3, vec3, int) = nullptr, (*discOf)(MB &, vec3, vec3, int) = nullptr;
  void balls(MB &m, const SportFrame &f) const {
    if (f.ball == 1) {
      m.st = S(0x101114, M_RUBBER, .6f);
      m.cyl(f.p - vec3{0, .0127f, 0}, f.p + vec3{0, .0127f, 0}, .038f, .038f, 14);
    } else if (f.ball == 3) {
      m.st = S(0xc8d83c, M_CLOTH, .95f);
      m.ball(f.p, {.033f, .033f, .033f}, 10, 7);
    } else if (f.ball == 4) {  // a float, red and white
      m.st = S(0xe8e6e0, M_PLAIN, .3f);
      m.ball(f.p, {.036f, .042f, .036f}, 10, 7);
      m.st = S(0xc8281c, M_PLAIN, .3f);
      m.ball(f.p + vec3{0, .016f, 0}, {.037f, .032f, .037f}, 10, 7);
      m.cyl(f.p, f.p + vec3{0, .13f, 0}, .008f, .006f, 5);
    } else if (f.ball == 5) {
      if (fishOf) fishOf(m, f.p, f.up, (int)f.turn);
    } else if (f.ball == 6) {
      if (discOf) discOf(m, f.p, f.up, (int)f.turn);
    } else if (f.ball == 2) {
      const vec3 z = f.up, x = norm(cross(z, vec3{.3f, 1, .1f})), y = cross(z, x), a = x * cosf(f.turn) + y * sinf(f.turn), b = cross(z, a);
      m.X = ::frame(a, b, z, f.p);
      m.st = S(0xb8602c, M_PLAIN, .75f);
      m.ball({0, 0, 0}, {.12f, .12f, .12f}, 18, 12);
      m.st = S(0x241812, M_PLAIN, .8f);
      const auto seam = [&](vec3 u, vec3 v, float off, float R) {
        const vec3 w = cross(u, v) * off;
        vec3 was = w + u * R;
        for (int i = 1; i <= 16; i++) {
          const float t = TAU * i / 16;
          const vec3 p = w + u * (R * cosf(t)) + v * (R * sinf(t));
          m.cyl(was, p, .0022f, .0022f, 3, false);
          was = p;
        }
      };
      seam({1, 0, 0}, {0, 1, 0}, 0, .1202f), seam({0, 1, 0}, {0, 0, 1}, 0, .1202f);
      seam({1, 0, 0}, {0, 0, 1}, .072f, .0963f), seam({1, 0, 0}, {0, 0, 1}, -.072f, .0963f);
      m.X = mat4();
    }
  }
  static inline vec3 ballAt;  // of the frame that is being drawn, for what hangs on it
  static inline int ballKind = 0;
  std::vector<std::function<void(MB &, const SportMan &, float)>> kits;  // of the other files
  void draw(MB &b, const Snap &s, const View &v) {
    if (ring.empty() || !n) return;
    const long lo = std::max(0L, n - CAP + 1);
    long i = n - 1;
    if (ring[(size_t)(i % CAP)].t > s.t + .1f) {  // in a replay
      long a = lo, z = n - 1;
      while (a < z) {
        const long k = (a + z + 1) / 2;
        ring[(size_t)(k % CAP)].t <= s.t ? a = k : z = k - 1;
      }
      i = a;
    } else
      while (i > lo && ring[(size_t)(i % CAP)].t > s.t) i--;
    const SportFrame &f = ring[(size_t)(i % CAP)], &g = i + 1 < n ? ring[(size_t)((i + 1) % CAP)] : f;
    if (fabsf(f.t - s.t) > .1f) return;
    const float k = g.t > f.t ? sat((s.t - f.t) / (g.t - f.t)) : 0;
    SportFrame h = f;
    if (g.ball == f.ball && len(g.p - f.p) < 1) h.p = lerp(f.p, g.p, k), h.turn = f.ball > 4 ? f.turn : lerpAng(f.turn, g.turn, k), h.up = f.ball == 5 ? g.up : norm(lerp(f.up, g.up, k));
    ballAt = h.p, ballKind = h.ball;
    for (int q = 0; q < f.n; q++) {
      SportMan m = f.man[q];
      if (q < g.n && g.man[q].look == m.look && len(g.man[q].sk.j[0] - m.sk.j[0]) < .5f) {
        const SportMan &o = g.man[q];
        for (int j = 0; j < J_N; j++) m.sk.j[j] = lerp(m.sk.j[j], o.sk.j[j], k);
        m.a = lerp(m.a, o.a, k), m.b = lerp(m.b, o.b, k), m.n = norm(lerp(m.n, o.n, k));
      }
      const float d = len(m.sk.j[J_CHEST] - v.eye);
      if (d > 220) continue;
      if (m.look >= 0) drawPerson(b, m.sk, looks[m.look], lodFor(d)), fx.feet(m.sk, d);
      if (d > 60) continue;
      if (m.kit & SportMan::SKATES) bladeUnder(b, m.sk, 0), bladeUnder(b, m.sk, 1);
      if (m.kit & SportMan::STICK) stick(b, m.a, m.b, m.n);
      for (auto &fn : kits) fn(b, m, d);
    }
    balls(b, h);
    if (f.spot.y > -900) {
      b.X = mTrans(f.spot + vec3{0, .02f, 0});
      b.st = S(0xc8d83c, M_GLOW, .5f, .5f);
      for (int i = 0; i < 24; i++) {
        const float p = TAU * i / 24, q = TAU * (i + 1) / 24;
        b.quad({cosf(q) * .30f, 0, sinf(q) * .30f}, {cosf(q) * .35f, 0, sinf(q) * .35f}, {cosf(p) * .35f, 0, sinf(p) * .35f}, {cosf(p) * .30f, 0, sinf(p) * .30f});
      }
    }
    b.X = mat4();
  }

  // ---- over the picture ----
  static void board(const std::string &a, const std::string &x, const std::string &y, const std::string &b, const std::string &under = "") {  // us 3 : 2 them
    const float W_ = 380, X = ink.W * .5f, y0 = 20;
    ink.plate(X - W_ * .5f, y0, W_, under.empty() ? 40.f : 62.f, .82f, 8);
    ink.text(FN_STEN, 30, X - 16, y0 + 21, Ink::C(0xffffff), x, 1);
    ink.text(FN_STEN, 30, X + 16, y0 + 21, Ink::C(0xffffff), y);
    ink.text(FN_STEN, 24, X, y0 + 20, Ink::C(Ink::CAB), ":", 0);
    ink.fit(FN_CAPS, 15, X - 64, y0 + 21, Ink::C(Ink::CAB), a, 112, 1);
    ink.fit(FN_CAPS, 15, X + 64, y0 + 21, Ink::C(Ink::PAPER), b, 112);
    if (!under.empty()) ink.text(FN_BODY, 14, X, y0 + 49, Ink::C(Ink::PAPER, .85f), under, 0);
    hud.take(X - W_ * .5f, y0, W_, under.empty() ? 40.f : 62.f);
  }
  static void power(float k, float lo, float hi, const char *what) {  // a bar that fills, good between lo and hi
    const float w = 260, x = ink.W * .5f - w * .5f, y = ink.H - 118;
    ink.plate(x - 10, y - 24, w + 20, 46, .8f, 8);
    ink.text(FN_CAPS, 12, x, y - 12, Ink::C(Ink::PAPER), what);
    ink.box(x, y, w, 12, 3, Ink::C(0x3a3741));
    ink.box(x + w * lo, y, w * (hi - lo), 12, 0, Ink::C(Ink::GO, .45f));
    ink.box(x, y + 2, w * sat(k), 8, 2, Ink::C(k > hi ? 0xff5a4a : k > lo ? 0x7af08a : 0xf5c22a));
  }
  void show(bool over) {
    if (now && !over && hero.mode == PM_SPORT) now->show();
  }
  int sum() const {
    int s = 0;
    for (int i = 0; i < KEEP; i++) s = s * 31 + kept[i];
    return s;
  }
};
static Sports sports;
static long sportsRefund() {
  const long d = sports.pot;
  sports.pot = 0;
  return d;
}
static void sportKeys(const Input &in) { sports.keys(in); }
static Skel sportSkel() { return sports.now ? sports.now->body() : player.sk; }
static bool sportView(View &v, float yaw, float pitch, int mode, const Snap &s) { return sports.now && sports.now->view(v, yaw, pitch, mode, s); }
static std::vector<KeyRow> sportRow() { return sports.now ? sports.now->keys() : std::vector<KeyRow>(); }
