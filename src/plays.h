// ============================================================================
//  11j. SMALL GAMES
//     What hands do at a counter, a stove or a bench, played on a panel while
//     he stands still: a step of a story (play()), used by tale_locals.h.
//     A D W S, E and T, or stick and buttons; F walks away from any of them.
// ============================================================================
namespace tale {
static vec4 mix(vec4 a, vec4 b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t}; }
struct Play {
  float t = 0;
  Input in;
  Rng r{1};
  int bad = 0, most = 3;  // so many mistakes, and it is over
  bool done = false, gone = false;
  std::string note;       // a word on the last thing he did, for a moment
  float noteT = 0;
  bool fine = true;
  virtual ~Play() {}
  virtual const char *name() const = 0;
  virtual const char *why() const { return "Not this time"; }
  virtual void begin() {}
  virtual void step(float dt) = 0;
  virtual void draw(float x, float y, float w, float h) = 0;  // the middle of the panel
  virtual void screen() {}                                    // or all of it, without a name
  virtual bool whole() const { return false; }
  virtual std::vector<std::pair<const char *, const char *>> keys() const = 0;
  virtual std::string state() const { return ""; }
  virtual bool can(Input &) { return false; }  // plays itself for linux/tales.inc; false: it cannot

  bool e() const { return in.hit[K_ACT] || in.hit[K_OLLIE] || in.hit[K_OK]; }
  int side() const { return in.hit[K_RIGHT] - in.hit[K_LEFT]; }
  int up() const { return in.hit[K_UP] - in.hit[K_DOWN]; }
  void good(const std::string &s) { note = s, noteT = 1.3f, fine = true, snd.play(SX_CATCH, .5f, 0, 1.3f); }
  void wrong(const std::string &s) { note = s, noteT = 1.6f, fine = false, bad++, snd.play(SX_CLANK, .4f, 0, .6f); }
  static vec4 C(unsigned c, float a = 1) { return Ink::C(c, a); }
  static inline const unsigned PAPER = Ink::PAPER, GOLD = Ink::CAB;
  static constexpr unsigned SOFT = 0x9aa4c0, GREEN = 0x7af08a, RED = 0xe0483c, DARK = 0x24222a;
};

struct Plays {
  Play *now = nullptr;
  float seen = -9;
  Input *bot = nullptr;  // what linux/tales.inc presses
  bool on() const { return now && gTime - seen < .1f && gTime >= seen; }
  // Before anybody else sees the keys, see Missions::keys. True: they are the game's.
  bool keys(const Input &in) {
    if (!on()) return false;
    const auto was = now->in;
    now->in = in;
    for (int k = 0; k < K_COUNT; k++) now->in.hit[k] |= was.hit[k];  // until it has looked at them
    if (in.hit[K_ENTER]) now->gone = true;
    return true;
  }
  bool run(Play &p, Run &r, float dt) {
    now = &p, seen = gTime;
    if (p.t == 0) p.begin();
    p.t += dt, p.noteT = std::max(0.f, p.noteT - dt);
    hero.v = {0, hero.v.y, 0};
    if (bot)
      for (int k = 0; k < K_COUNT; k++) p.in.down[k] |= bot->down[k], p.in.hit[k] |= bot->hit[k];
    bot = nullptr;
    p.step(dt);
    std::fill(p.in.hit, p.in.hit + K_COUNT, false);
    if (p.gone) return now = nullptr, stories.leave(), false;
    if (p.bad >= p.most) return now = nullptr, r.fail(p.why()), false;
    if (p.done) now = nullptr;
    return p.done;
  }
  void draw(bool help) {
    if (!on() || help) return;
    Play &p = *now;
    if (p.whole()) return p.screen();
    const float w = std::min(620.f, ink.W - 40), h = 330, x = (ink.W - w) * .5f, y = ink.H - h - 60;
    ink.plate(x, y, w, h, .93f, 12);
    ink.text(FN_CAPS, 19, x + 22, y + 24, Play::C(Stories::COL), p.name());
    for (int i = 0; i < p.most && p.most < 9; i++) ink.disc(x + w - 26 - i * 20, y + 24, 6, Play::C(i < p.bad ? Play::RED : 0x4a4854));
    ink.box(x + 16, y + 42, w - 32, 1.2f, 0, Play::C(Play::SOFT, .35f));
    p.draw(x + 22, y + 52, w - 44, h - 116);
    if (p.noteT > 0) ink.fit(FN_CAPS, 17, x + 22, y + h - 48, Play::C(p.fine ? Play::GREEN : Play::RED, std::min(1.f, p.noteT * 3)), p.note, w * .62f);
    if (const std::string s = p.state(); !s.empty()) ink.text(FN_CAPS, 16, x + w - 22, y + h - 48, Play::C(Play::PAPER), s, 1);
    float kx = x + 22;
    const auto key = [&](const char *k, const char *what) { kx += ink.keys(kx, y + h - 20, k, 12) + 6, kx += ink.text(FN_BODY, 14, kx, y + h - 20, Play::C(Play::SOFT), what) + 16; };
    for (auto &k : p.keys()) key(k.first, k.second);
    key("F", "Walk away");
    hud.take(x, y, w, h);
  }
};
static Plays plays;
template <class P>
static Step play(P q) {
  auto p = std::make_shared<P>(q);
  return until([p, q](Run &r, float dt) {
    if (r.t <= dt * 1.5f) *p = q, p->r = Rng((uint32_t)(gTime * 977) * 31u + 7u);
    return plays.run(*p, r, dt);
  }, p->name());
}

// ---- the courses of one table, called once ----
struct Courses : Play {
  static const char *dish(int i) {
    static const char *D[] = {"BEET", "TROUT", "DUCK", "PLUM", "RYE", "LEEK"};
    return D[i];
  }
  std::vector<int> row;
  int table = 0, at = 0, cur = 0;
  float u = -1;  // while he is told, else below 0
  Courses() { most = 2; }
  const char *name() const override { return "SAY IT BACK"; }
  const char *why() const override { return "Table four got its dessert first"; }
  void begin() override { call(); }
  void call() {
    row.clear();
    for (int i = 0; i < 4 + table; i++) {
      int d;
      do d = r.i(6);
      while (!row.empty() && d == row.back());
      row.push_back(d);
    }
    at = 0, u = 0;
  }
  void step(float dt) override {
    if (u >= 0) {
      const int was = (int)(u / .85f);
      u += dt;
      if ((int)(u / .85f) != was) snd.play(SX_CLICK, .4f, 0, 1.4f);
      if (u > row.size() * .85f + .7f) u = -1;
      return;
    }
    if (side()) cur = (cur + side() + 6) % 6, snd.play(SX_CLICK, .3f, 0, 1.6f);
    if (!e()) return;
    if (cur != row[at]) return wrong(std::string("No, ") + dish(row[at]) + ". Again, from the pass"), call();
    snd.play(SX_CATCH, .4f, 0, 1.f + at * .08f);
    if (++at < (int)row.size()) return;
    good("Yes, chef");
    if (++table == 3) done = true;
    else call();
  }
  void draw(float x, float y, float w, float h) override {
    if (u >= 0) {
      const int k = (int)((u - .5f) / .85f);
      if (u < .5f) return void(ink.text(FN_CAPS, 24, x + w / 2, y + h / 2, C(PAPER), fmt("TABLE %d, %d COURSES", table + 1, (int)row.size()), 0));
      if (k < (int)row.size() && fmodf(u - .5f, .85f) < .65f) ink.text(FN_CAPS, 54, x + w / 2, y + h / 2, C(GOLD), dish(row[k]), 0);
      return;
    }
    for (int i = 0; i < (int)row.size(); i++) {
      const float cw = w / row.size();
      ink.ring(x + cw * (i + .5f), y + 52, 32, 2, C(i < at ? GREEN : i == at ? GOLD : 0x55525f));
      if (i < at) ink.fit(FN_CAPS, 14, x + cw * (i + .5f), y + 52, C(PAPER), dish(row[i]), 58, 0);
    }
    for (int i = 0; i < 6; i++) {
      const float cw = w / 6;
      ink.box(x + cw * i + 4, y + 130, cw - 8, 48, 8, C(i == cur ? GOLD : DARK));
      ink.fit(FN_CAPS, 18, x + cw * (i + .5f), y + 154, C(i == cur ? Ink::NIGHT : PAPER), dish(i), cw - 16, 0);
    }
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"A D", "Dish"}, {"E", "Send it"}}; }
  std::string state() const override { return fmt("Table %d of 3", table + 1); }
  bool can(Input &i) override {
    if (u >= 0) return true;
    return (cur == row[at] ? i.hit[K_ACT] : i.hit[K_RIGHT]) = true;
  }
};

// ---- two coins on a counter: the silver one rings longer and a little higher ----
struct Ring : Play {
  int n = 0, right = 0;
  float u = 0, base = 1;
  const char *name() const override { return "WHICH ONE IS SILVER?"; }
  const char *why() const override { return "Those were quarters from last week"; }
  void begin() override { next(); }
  void next() { right = r.i(2), base = r.r(1.5f, 1.8f), u = 0; }
  float up_() const { return 1.30f - n * .025f; }
  void step(float dt) override {
    const float was = u;
    u += dt;
    for (int k = 0; k < 2; k++) {
      const float at = .4f + k * 1.5f, p = base * (k == right ? up_() : 1);
      for (int j = 0; j < (k == right ? 6 : 3); j++)  // the tail
        if (const float s = at + j * .15f; was < s && u >= s) snd.play(SX_BELL, (k == right ? .34f : .30f) * powf(k == right ? .72f : .45f, (float)j), k ? .5f : -.5f, p);
      if (was < at && u >= at) snd.play(SX_CLICK, .5f, k ? .5f : -.5f, 1.5f);
    }
    if (e()) u = 0;
    if (!side() || u < 1.9f) return;
    (side() > 0) == (right == 1) ? good("Silver. Real money") : wrong("Nickel. Nice, but nickel");
    if (++n == 8) return void(done = true);
    next();
  }
  void draw(float x, float y, float w, float h) override {
    for (int k = 0; k < 2; k++) {
      const float cx = x + w * (.28f + .44f * k), cy = y + h * .5f, v = u - (.4f + k * 1.5f);
      ink.disc(cx, cy, 46, C(0xb8bcc2), 3, C(0x8a8e96));
      ink.text(FN_CAPS, 30, cx, cy, C(0x5a5e66), k ? "D" : "A", 0);
      const float len_ = k == right ? 1.15f : .7f;  // to be seen as well as heard: the rings live as long as the sound
      if (v > 0 && v < len_)
        for (int j = 0; j < 3; j++)
          if (const float q = v - j * .12f; q > 0) ink.ring(cx, cy, 48 + q * 44, 2, C(PAPER, (1 - v / len_) * .8f));
    }
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"A", "The left one"}, {"D", "The right one"}, {"E", "Hear them again"}}; }
  std::string state() const override { return fmt("%d of 8", std::min(8, n + 1)); }
  bool can(Input &i) override { return u < 2 ? true : (i.hit[right ? K_RIGHT : K_LEFT] = true); }
};

// ---- a stove with three places: pasta that is done when it is done, or eggs the way somebody wants them ----
struct Stove : Play {
  bool eggs;
  struct Pan {
    float u = 0, need = 6, turned = -1;  // turned: when the egg was
    int want = 0, dish = 0;              // eggs: 0 sunny side up, 1 over easy, 2 over hard
    float rest = 0;
  } pan[3];
  int cur = 0, out = 0, all;
  static constexpr float SET = 4;
  explicit Stove(bool e) : eggs(e), all(e ? 9 : 12) {}
  const char *name() const override { return eggs ? "BREAKFAST" : "FRIDAY RUSH"; }
  const char *why() const override { return eggs ? "Three tables sent their eggs back" : "Three plates came back"; }
  void begin() override {
    for (int i = 0; i < 3; i++) fill(pan[i]), pan[i].rest = i * 1.7f;
  }
  void fill(Pan &p) { p = Pan(), p.need = r.r(5.f, 9.5f), p.want = r.i(3), p.dish = r.i(4), p.rest = .8f; }
  // how far the thing is: -1 raw, 0 right, 1 too late
  int ripe(const Pan &p) const {
    if (!eggs) return p.u < p.need ? -1 : p.u < p.need + 1.5f ? 0 : 1;
    if (p.turned < 0) return p.u < SET ? -1 : p.want ? -1 : p.u < SET + 4 ? 0 : 1;
    const float s = p.u - p.turned;
    if (!p.want) return 1;
    return p.want == 1 ? s < .7f ? -1 : s < 2.6f ? 0 : 1 : s < 3.6f ? -1 : s < 7 ? 0 : 1;
  }
  void step(float dt) override {
    if (side()) cur = (cur + side() + 3) % 3, snd.play(SX_CLICK, .3f, 0, 1.6f);
    for (int i = 0; i < 3; i++) {
      Pan &p = pan[i];
      if (p.rest > 0) {
        p.rest -= dt;
        continue;
      }
      p.u += dt;
      if (p.u > (eggs ? 15 : p.need + 3)) wrong("That one is charcoal"), snd.play(SX_HISS, .5f), fill(p);
    }
    Pan &p = pan[cur];
    if (p.rest > 0) return;
    if (eggs && (in.hit[K_T] || in.hit[K_UP]) && p.turned < 0) {
      if (p.u < SET) return wrong("Too soon, it tore"), fill(p);
      p.turned = p.u, snd.play(SX_HISS, .4f, 0, 1.3f);
      return;
    }
    if (!e()) return;
    static const char *T[] = {"sunny side up", "over easy", "over hard"};
    const int k = ripe(p);
    if (k == 0) good(eggs ? "Up!" : "Out it goes"), out++;
    else wrong(eggs ? std::string("They wanted ") + T[p.want] : k < 0 ? "Still hard in the middle" : "Mush. Next one");
    fill(p);
    if (out == all) done = true;
  }
  void draw(float x, float y, float w, float h) override {
    static const char *P[] = {"SPAGHETTI", "PENNE", "GNOCCHI", "RAVIOLI"}, *T[] = {"SUNNY SIDE UP", "OVER EASY", "OVER HARD"};
    for (int i = 0; i < 3; i++) {
      const Pan &p = pan[i];
      const float cx = x + w * (i + .5f) / 3, cy = y + 84;
      if (i == cur) ink.box(cx - w / 6 + 6, y - 2, w / 3 - 12, h + 4, 10, C(0x3a3844));
      ink.fit(FN_CAPS, 16, cx, y + 14, C(PAPER), p.rest > 0 ? "" : eggs ? T[p.want] : P[p.dish], w / 3 - 20, 0);
      ink.disc(cx, cy, 50, C(0x1a1a1e), 3, C(0x5a5a62));
      if (p.rest > 0) continue;
      if (eggs) {
        const float k = sat(p.u / SET);
        const bool over = p.turned >= 0;
        ink.disc(cx, cy, 36, mix(C(0xd8d4c8, .45f), C(0xf8f6ee), k));
        ink.disc(cx + 4, cy - 3, 14, over ? mix(C(0xf0dc98), C(0xc89a48), sat((p.u - p.turned) / 7)) : C(0xf4b020));
        ink.fit(FN_BODY, 14, cx, y + 152, C(SOFT), !over ? p.u < SET ? "still running" : p.u < SET + 4 ? "set" : "brown at the edge" : p.u - p.turned < .7f ? "just turned" : p.u - p.turned < 2.6f ? "soft inside" : p.u - p.turned < 3.6f ? "getting firm" : "firm", w / 3 - 16, 0);
      } else {
        const float k = p.u / p.need;
        for (int j = 0; j < 7; j++) ink.disc(cx + 26 * cosf(j * 2.4f + t), cy + 26 * sinf(j * 2.4f + t), 5, C(0xe8cc84));
        ink.box(cx - 56, y + 148, 112, 10, 5, C(DARK));
        ink.box(cx - 56, y + 148, 112 * sat(k * .8f), 10, 5, C(k < 1 ? 0x6a8ac8 : ripe(p) ? RED : GREEN));
        ink.box(cx - 56 + 112 * .8f, y + 144, 2, 18, 0, C(PAPER));
      }
    }
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return eggs ? std::vector<std::pair<const char *, const char *>>{{"A D", "Pan"}, {"T", "Turn"}, {"E", "Serve"}} : std::vector<std::pair<const char *, const char *>>{{"A D", "Pan"}, {"E", "Drain it"}}; }
  std::string state() const override { return fmt("%d of %d", out, all); }
  bool can(Input &i) override {
    for (int k = 0; k < 3; k++) {
      const Pan &p = pan[k];
      const bool turn = eggs && p.want && p.turned < 0 && p.u > SET + .1f;
      if (p.rest > 0 || !(turn || ripe(p) == 0)) continue;
      return (k != cur ? i.hit[K_RIGHT] : turn ? i.hit[K_T] : i.hit[K_ACT]) = true;
    }
    return true;
  }
};

// ---- six groups at the door and a room ----
struct Seats : Play {
  struct Table {
    int seats;
    const char *what;
    int who = -1;
  };
  struct Group {
    int n;
    const char *wish;
  };
  std::vector<Table> tab{{2, "window"}, {2, "quiet"}, {4, "window"}, {4, "patio"}, {6, "quiet"}, {8, "patio"}};
  std::vector<Group> grp;
  int at = 0, cur = 0;
  Seats() { most = 2; }
  const char *name() const override { return "THE BOOK AT THE DOOR"; }
  const char *why() const override { return "People stood in the door with their coats on"; }
  void begin() override { fill(); }
  void fill() {
    grp.clear(), at = 0;
    for (auto &q : tab) q.who = -1, grp.push_back({std::max(1, q.seats - r.i(q.seats > 2 ? 3 : 2)), r.chance(.6f) ? q.what : ""});
    for (int i = 5; i > 0; i--) std::swap(grp[i], grp[r.i(i + 1)]);  // so there is a way to seat them all
  }
  bool fits(const Group &g, const Table &q) const { return q.who < 0 && g.n <= q.seats && (!*g.wish || !strcmp(g.wish, q.what)); }
  bool solves(int a) const {  // can the others still sit
    if (a == (int)grp.size()) return true;
    for (auto &q : tab)
      if (fits(grp[a], q)) {
        Seats s = *this;
        s.tab[&q - tab.data()].who = a;
        if (s.solves(a + 1)) return true;
      }
    return false;
  }
  void step(float) override {
    if (side()) cur = (cur + side() + 6) % 6, snd.play(SX_CLICK, .3f, 0, 1.6f);
    if (up()) cur = (cur + 3) % 6, snd.play(SX_CLICK, .3f, 0, 1.6f);
    if (in.hit[K_T] && at) {
      at--;
      for (auto &q : tab)
        if (q.who == at) q.who = -1;
      snd.play(SX_CLICK, .4f, 0, .8f);
      return;
    }
    if (!e()) return;
    if (!fits(grp[at], tab[cur])) return wrong(tab[cur].who >= 0 ? "Somebody sits there" : grp[at].n > tab[cur].seats ? "Not enough chairs" : std::string("They asked for ") + (strcmp(grp[at].wish, "quiet") ? "the " : "") + grp[at].wish);
    tab[cur].who = at, snd.play(SX_CATCH, .5f, 0, 1.2f);
    if (++at == (int)grp.size()) return void(done = true);
    bool any = false;
    for (auto &q : tab) any |= fits(grp[at], q);
    if (!any) note = "No table left for them. T moves the last ones", noteT = 4, fine = false;
  }
  void draw(float x, float y, float w, float h) override {
    for (int i = 0; i < 6; i++) {
      const float cw = w * .66f / 3, cx = x + cw * (i % 3), cy = y + 4 + (i / 3) * 104;
      const Table &q = tab[i];
      ink.box(cx + 4, cy, cw - 10, 94, 10, C(q.who >= 0 ? 0x2c4434 : 0x4a3626), {0, 0, 0, -1}, i == cur ? 3 : 0, C(GOLD));
      ink.text(FN_CAPS, 28, cx + cw / 2, cy + 34, C(PAPER), std::to_string(q.seats), 0);
      ink.text(FN_BODY, 14, cx + cw / 2, cy + 68, C(SOFT), q.who >= 0 ? fmt("%d sit here", grp[q.who].n) : std::string(q.what), 0);
    }
    const float gx = x + w * .7f;
    ink.text(FN_CAPS, 14, gx, y + 8, C(SOFT), "WAITING");
    for (int i = at; i < (int)grp.size(); i++) {
      const float gy = y + 36 + (i - at) * 29;
      ink.fit(FN_CAPS, i == at ? 19 : 15, gx, gy, C(i == at ? GOLD : PAPER), fmt("%d", grp[i].n) + (*grp[i].wish ? std::string(", ") + grp[i].wish : std::string()), w * .3f);
    }
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"A D W S", "Table"}, {"E", "Seat them"}, {"T", "Move the last ones"}}; }
  std::string state() const override { return fmt("%d of 6 seated", at); }
  bool can(Input &i) override {
    for (int k = 0; k < 6; k++) {
      if (!fits(grp[at], tab[k])) continue;
      Seats s = *this;
      s.tab[k].who = at;
      if (s.solves(at + 1)) return (k == cur ? i.hit[K_ACT] : i.hit[K_RIGHT]) = true;
    }
    return true;
  }
};

// ---- a sole and a machine with a beat ----
struct Stitch : Play {
  static constexpr int ALL = 44;
  int n = 0, sewn = 0;
  float u = -1.6f;
  bool hit = false;
  std::vector<char> seam;
  Stitch() { most = 5; }
  const char *name() const override { return "ON THE BEAT"; }
  const char *why() const override { return "That seam holds until the first puddle"; }
  float gap() const { return .80f - .34f * n / ALL; }
  void step(float dt) override {
    const float was = u;
    u += dt;
    if (was < 0 && u >= 0) snd.play(SX_HAMMER, .35f, 0, 1.6f);
    const float win = .15f;
    if (e() && !hit) {
      if (fabsf(u) < win) hit = true, sewn++, snd.play(SX_CLICK, .7f, 0, 1.1f);
      else if (u > -gap() * .6f) hit = true, seam.push_back(0), wrong("Beside the welt"), seam.pop_back();
    }
    if (u < win) return;
    if (!hit && n >= 0) wrong("Missed one"), seam.push_back(0);
    else seam.push_back(fine || noteT <= 0);
    hit = false, n++, u -= gap();
    if (n >= ALL) done = true;
  }
  void draw(float x, float y, float w, float h) override {
    const vec2 c{x + w * .5f, y + 92};
    const auto at = [&](float k) { const float a = k * TAU; return c + vec2{cosf(a) * (190 + 24 * cosf(a)), sinf(a) * (58 + 16 * cosf(a))}; };
    std::vector<vec2> p;
    for (int i = 0; i < 40; i++) p.push_back(at(i / 40.f));
    ink.poly(p, C(0x7a4e2c));
    for (int i = 0; i < ALL; i++) {
      const vec2 a = c + (at(i / (float)ALL) - c) * .9f, b = c + (at((i + .55f) / ALL) - c) * .9f;
      ink.line(a, b, 3, i < (int)seam.size() ? C(seam[i] ? 0xf0e4c4 : RED) : C(0x50321c));
    }
    const float k = sat(1 - fabsf(u) / gap()), nx = x + w * .5f;
    ink.box(nx - 100, y + h - 24, 200, 14, 7, C(DARK));
    ink.box(nx - 13, y + h - 28, 26, 22, 6, C(GREEN, .55f));
    ink.disc(nx + clampf(u / gap(), -1, 1) * 100, y + h - 17, 8 + 3 * k, C(GOLD));
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"E", "Stitch, when the light is in the middle"}}; }
  std::string state() const override { return fmt("%d of %d", n, ALL); }
  bool can(Input &i) override { return hit || fabsf(u) > .03f ? true : (i.hit[K_ACT] = true); }
};

// ---- a question and four answers ----
struct Quiz : Play {
  struct Q {
    std::string ask;
    std::vector<std::string> say;  // the first is right
    std::string sorry;
  };
  const char *title, *lost;
  std::vector<Q> q;
  float secs;  // for each, 0: as long as he likes
  int n = 0, cur = 0;
  float left = 0;
  std::vector<int> order;
  Quiz(const char *title_, const char *lost_, std::vector<Q> q_, int most_, float secs_ = 0) : title(title_), lost(lost_), q(std::move(q_)), secs(secs_) { most = most_; }
  const char *name() const override { return title; }
  const char *why() const override { return lost; }
  void begin() override {
    for (int i = (int)q.size() - 1; i > 0; i--) std::swap(q[i], q[r.i(i + 1)]);
    next();
  }
  void next() {
    order.clear(), cur = 0, left = secs;
    for (int i = 0; i < (int)q[n].say.size(); i++) order.insert(order.begin() + r.i(i + 1), i);
  }
  void step(float dt) override {
    if (up()) cur = (cur - up() + (int)order.size()) % (int)order.size(), snd.play(SX_CLICK, .3f, 0, 1.6f);
    const bool late = secs > 0 && (left -= dt) <= 0;
    if (!late && !e()) return;
    if (late) wrong("Too slow. " + q[n].sorry);
    else order[cur] == 0 ? good("That's it") : wrong(q[n].sorry);
    if (++n == (int)q.size()) return void((n--, done = bad < most));
    next();
  }
  void draw(float x, float y, float w, float h) override {
    float yy = y + 10;
    for (auto &l : ink.wrap(FN_BODY, 19, q[n].ask, w)) ink.text(FN_BODY, 19, x, yy, C(PAPER), l), yy += 24;
    yy = y + h - order.size() * 36 + 14;
    for (int i = 0; i < (int)order.size(); i++, yy += 36) {
      ink.box(x, yy - 15, w, 31, 7, C(i == cur ? GOLD : DARK));
      ink.fit(FN_BODY, 18, x + 14, yy, C(i == cur ? Ink::NIGHT : PAPER), q[n].say[order[i]], w - 28);
    }
    if (secs > 0) ink.box(x, y - 5, w * sat(left / secs), 4, 2, C(left < 3 ? RED : GOLD));
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"W S", "Choose"}, {"E", "That one"}}; }
  std::string state() const override { return fmt("%d of %d", n + 1, (int)q.size()); }
  bool can(Input &i) override { return (order[cur] == 0 ? i.hit[K_ACT] : i.hit[K_DOWN]) = true; }
};
static std::string money2(int cents) { return fmt("$%d.%02d", cents / 100, cents % 100); }
struct Change : Quiz {  // quick change at a stall
  Change() : Quiz("THE TILL", "The till is out, and not by a little", {}, 3, 13) {}
  void begin() override {
    for (int i = 0; i < 8; i++) {
      const int cost = (int)r.r(12, 92) * 25 + 300, pay = cost < 1900 && r.chance(.6f) ? 2000 : 5000, c = pay - cost;
      int o[3] = {c + 100, c - 100, c + (r.chance(.5f) ? 500 : 50)};
      if (o[1] <= 0) o[1] = c + 200;
      q.push_back({"That is " + money2(cost) + ". They hand you a " + (pay == 2000 ? "twenty" : "fifty") + ". Back they get", {money2(c), money2(o[0]), money2(o[1]), money2(o[2])}, "It was " + money2(c)});
    }
    Quiz::begin();
  }
};
// Four slips, one line in each is wrong.
struct Slips : Play {
  struct Row {
    std::string what;
    int n, each, sum;
  };
  std::vector<Row> row;
  int no = 0, cur = 0, off = 0;
  Slips() { most = 2; }
  const char *name() const override { return "ONE LINE IS WRONG"; }
  const char *why() const override { return "The shoebox won"; }
  void begin() override { next(); }
  void next() {
    static const char *W[] = {"Coffee", "Printer paper", "Parking", "Stamps", "Light bulbs", "Lunch", "Pens", "Snow tires", "Road salt", "Batteries"};
    row.clear(), cur = 0;
    const int a = r.i(10);
    for (int i = 0; i < 6; i++) {
      const int n = 2 + r.i(5), e_ = (3 + r.i(22)) * 50;
      row.push_back({W[(a + i * 3) % 10], n, e_, n * e_});
    }
    off = r.i(6);
    int &s = row[off].sum;
    s += (r.chance(.5f) ? 1 : -1) * (no < 2 ? 500 : 100);
    if (s <= 0) s = row[off].n * row[off].each + 500;
  }
  void step(float) override {
    if (up()) cur = (cur - up() + 6) % 6, snd.play(SX_CLICK, .3f, 0, 1.6f);
    if (!e()) return;
    cur == off ? good("Found it") : wrong("That one was right: " + money2(row[cur].sum));
    if (cur == off && ++no == 4) return void((no--, done = true));
    if (cur == off) next();
  }
  void draw(float x, float y, float w, float h) override {
    ink.box(x + 40, y - 4, w - 80, h + 2, 3, C(0xf0ead8));
    for (int i = 0; i < 6; i++) {
      const Row &q = row[i];
      const float yy = y + 20 + i * 34;
      if (i == cur) ink.box(x + 48, yy - 16, w - 96, 32, 5, C(GOLD, .75f));
      ink.text(FN_BODY, 18, x + 62, yy, C(0x24222a), q.what);
      ink.text(FN_BODY, 18, x + w * .62f, yy, C(0x4a4854), fmt("%d x ", q.n) + money2(q.each), 1);
      ink.text(FN_BODY, 18, x + w - 62, yy, C(0x24222a), money2(q.sum), 1);
    }
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"W S", "Line"}, {"E", "This one is wrong"}}; }
  std::string state() const override { return fmt("Slip %d of 4", no + 1); }
  bool can(Input &i) override { return (cur == off ? i.hit[K_ACT] : i.hit[K_DOWN]) = true; }
};

// ---- a stone over its setting ----
struct Claws : Play {
  vec2 p{0, 0}, v{0, 0}, push{0, 0};
  float k = 0, pushT = 0;
  int claw = 0;
  const char *name() const override { return "HOLD IT THERE"; }
  const char *why() const override { return "Everybody is on the floor, looking for it"; }
  void step(float dt) override {
    if ((pushT -= dt) <= 0) pushT = r.r(.35f, .9f), push = vec2{r.r(-1, 1), r.r(-1, 1)} * (1.1f + claw * .32f);
    v = v + (push + vec2{in.across(), -in.along()} * 3.1f) * dt;
    v = v * std::max(0.f, 1 - 1.5f * dt);
    p = p + v * dt;
    const float d = len(p);
    if (d < .30f) {
      const float was = k;
      if ((k += dt / 4.2f) >= 1) k = 0, claw++, good("Click"), snd.play(SX_CLICK, .7f, 0, 1.5f);
      else if ((int)(k * 5) != (int)(was * 5)) snd.play(SX_CLICK, .2f, 0, 2);
      if (claw == 4) done = true;
    }
    if (d > 1) wrong("Down it goes. Again"), p = v = {0, 0}, k = 0, pushT = .8f, push = {0, 0};
  }
  void draw(float x, float y, float w, float h) override {
    const vec2 c{x + w * .5f, y + h * .5f};
    const float R_ = h * .5f;
    ink.disc(c.x, c.y, R_, C(0x1a1a20));
    ink.ring(c.x, c.y, R_ * .30f, 3, C(len(p) < .3f ? GREEN : 0x6a6874));
    for (int i = 0; i < 4; i++) {
      const float a = PI / 4 + i * PI / 2, in_ = i < claw ? .22f : i == claw ? lerp(.42f, .22f, k) : .42f;
      ink.line(c + vec2{cosf(a), sinf(a)} * R_ * .55f, c + vec2{cosf(a), sinf(a)} * R_ * in_, 7, C(i < claw ? 0xe8c86a : 0xb89a4a));
    }
    const vec2 s = c + p * R_;
    std::vector<vec2> q;
    for (int i = 0; i < 8; i++) q.push_back(s + vec2{cosf(i * TAU / 8 + .39f), sinf(i * TAU / 8 + .39f)} * 19);
    ink.poly(q, C(0xa8d8f0)), ink.disc(s.x - 4, s.y - 4, 7, C(0xf4fcff));
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"A D W S", "Hold against the shaking"}}; }
  std::string state() const override { return fmt("Claw %d of 4", std::min(4, claw + 1)); }
  bool can(Input &i) override {
    const vec2 g = p + v * .5f;
    i.down[K_LEFT] = g.x > .04f, i.down[K_RIGHT] = g.x < -.04f, i.down[K_UP] = g.y > .04f, i.down[K_DOWN] = g.y < -.04f;
    return true;
  }
};

// ---- a cabinet that wants to be neither dry nor wet ----
struct Humid : Play {
  float v = 58, d = 0, held = 0, drift = -1, driftT = 0;
  Humid() { most = 2; }
  const char *name() const override { return "SEVENTY PERCENT"; }
  const char *why() const override { return "The cabinet is a sauna. Or a desert"; }
  static constexpr float LOW = 66, HIGH = 73, LONG = 30;
  void step(float dt) override {
    if ((driftT -= dt) <= 0) driftT = r.r(2.5f, 5.f), drift = r.r(1.f, 2.4f + held * .03f) * (r.chance(.5f) ? 1 : -1);
    const float hand = in.across();
    d += (drift + hand * 5.5f - d * .55f) * dt;
    v += d * dt;
    if (hand != 0 && fmodf(t, .45f) < dt) snd.play(hand > 0 ? SX_SPRAY : SX_WHOOSH, .15f, 0, 1.5f);
    if (v > LOW && v < HIGH) held += dt;
    if (v < 50 || v > 88) wrong(v < 60 ? "Dry as a cracker. From the top" : "It drips. From the top"), v = 62, d = 0;
    if (held > LONG) done = true;
  }
  void draw(float x, float y, float w, float h) override {
    const auto at = [&](float q) { return x + w * sat((q - 50) / 38); };
    ink.box(x, y + 86, w, 26, 8, C(DARK));
    ink.box(at(LOW), y + 82, at(HIGH) - at(LOW), 34, 6, C(GREEN, .45f));
    ink.poly({{at(v) - 9, y + 72}, {at(v) + 9, y + 72}, {at(v), y + 90}}, C(GOLD));
    ink.text(FN_CAPS, 44, x + w * .5f, y + 34, C(v > LOW && v < HIGH ? GREEN : PAPER), fmt("%.0f%%", v), 0);
    ink.text(FN_BODY, 15, x, y + 132, C(SOFT), "dry"), ink.text(FN_BODY, 15, x + w, y + 132, C(SOFT), "wet", 1);
    ink.box(x, y + h - 26, w, 10, 5, C(DARK)), ink.box(x, y + h - 26, w * sat(held / LONG), 10, 5, C(GREEN));
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"A", "Let air in"}, {"D", "A little water"}}; }
  std::string state() const override { return fmt("%d seconds to go", (int)ceilf(std::max(0.f, LONG - held))); }
  bool can(Input &i) override {
    const float g = v + d * 1.2f;
    return i.down[K_RIGHT] = g < 69, i.down[K_LEFT] = g > 70, true;
  }
};

// ---- the chair: he does what the one with the scissors says, and nothing else ----
struct Chair : Play {
  struct Ask {
    const char *text;
    int key;  // held while it is asked, -1: nothing at all
  };
  static const std::vector<Ask> &all() {
    static const std::vector<Ask> A = {{"Chin down, please", K_DOWN}, {"A fly sits down on your nose", -1}, {"Head to the left. My left. No, yours", K_LEFT}, {"E: scratch your ear", -1}, {"Look at the ceiling", K_UP},
                                       {"Somebody at the door waves at you", -1}, {"And to the right", K_RIGHT}, {"\"Did you see the game?\"", -1}, {"Chin down once more", K_DOWN}, {"There is hair in your collar", -1}, {"Up. There", K_UP},
                                       {"E: see how it looks", -1}};
    return A;
  }
  int n = 0;
  float u = 0, held = 0;
  bool told = false;
  const char *name() const override { return "SIT STILL"; }
  const char *why() const override { return "One side is shorter now. Both are shorter now"; }
  static constexpr int WAY[] = {K_LEFT, K_RIGHT, K_UP, K_DOWN, K_ACT};
  void step(float dt) override {
    const Ask &a = all()[n];
    u += dt;
    const float x = in.pad && in.lx != 0 ? in.lx : 0, y = in.pad && in.ly != 0 ? in.ly : 0;
    const auto is = [&](int k) { return in.down[k] || (k == K_LEFT && x < -.5f) || (k == K_RIGHT && x > .5f) || (k == K_UP && y > .5f) || (k == K_DOWN && y < -.5f); };
    bool other = false;
    for (int k : WAY) other |= k != a.key && is(k);
    if (a.key >= 0 && is(a.key)) held += dt;
    if (u > .9f && other && !told) told = true, wrong(a.key < 0 ? "You moved!" : "The other way!");
    if (fmodf(t, .7f) < dt) snd.play(SX_CLICK, .25f, r.r(-.4f, .4f), 1.9f);
    if (u < 3.6f) return;
    if (a.key >= 0 && held < 1.4f && !told) wrong("You did not hear a word");
    u = held = 0, told = false;
    if (++n == (int)all().size()) n--, done = true;
  }
  void draw(float x, float y, float w, float h) override {
    const Ask &a = all()[n];
    const float cx = x + w * .5f, cy = y + 74, lean = a.key == K_LEFT ? -1 : a.key == K_RIGHT ? 1 : 0;
    const float k = sat(held * 3);
    ink.disc(cx + lean * k * 14, cy + (a.key == K_DOWN ? 8 : a.key == K_UP ? -8 : 0) * k, 40, C(0xd8a884));
    ink.box(cx - 42 + lean * k * 14, cy - 44, 84, 30, 14, C(0x4a3020));
    ink.box(cx - 74, cy + 38, 148, 40, 18, C(0xe8e8ec));
    ink.line({cx + 60, cy - 30 + 6 * sinf(t * 9)}, {cx + 30, cy - 34}, 4, C(0xc8ccd4)), ink.line({cx + 60, cy - 38 - 6 * sinf(t * 9)}, {cx + 30, cy - 34}, 4, C(0xc8ccd4));
    ink.fit(FN_BODY, 24, cx, y + h - 34, C(a.key < 0 && a.text[0] != 'E' ? SOFT : GOLD), a.text, w - 20, 0);
    ink.box(x + w * .2f, y + h - 8, w * .6f * sat(1 - u / 3.6f), 4, 2, C(SOFT, .6f));
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"A D W S", "Hold, only when you are asked to"}}; }
  std::string state() const override { return fmt("%d of %d", n + 1, (int)all().size()); }
  bool can(Input &i) override {
    if (all()[n].key >= 0 && u > .3f && u < 3.4f) i.down[all()[n].key] = true;
    return true;
  }
};

// ---- a light and somebody who does not stand still ----
struct Follow : Play {
  vec2 p{0, 0}, v{0, 0}, go{0, 0}, l{0, 0}, lv{0, 0};
  float turnT = 0, held = 0, dark = 0;
  Follow() { most = 1; }
  const char *name() const override { return "FOLLOW SPOT"; }
  const char *why() const override { return "Somebody sang a whole verse in the dark"; }
  static constexpr float LONG = 35;
  void step(float dt) override {
    if ((turnT -= dt) <= 0) turnT = r.r(.7f, 2.2f), go = r.chance(.22f) ? vec2{0, 0} : vec2{r.r(-.92f, .92f), r.r(-.7f, .7f)} - p;
    const float s = .55f + held * .012f;
    v = v + (norm(go + vec2{1e-4f, 0}) * (len(go) > .06f ? s : 0) - v) * std::min(1.f, 5 * dt);
    p = p + v * dt;
    lv = lv + (vec2{in.across(), -in.along()} * 1.5f - lv) * std::min(1.f, 6 * dt);  // the lamp has weight
    l = l + lv * dt, l = {clampf(l.x, -1, 1), clampf(l.y, -1, 1)};
    const bool lit = len(vec2{(p.x - l.x) * 2.4f, p.y - l.y}) < .42f;
    held += lit ? dt : 0, dark = clampf(dark + (lit ? -dt * .4f : dt), 0, 6);
    if (dark >= 6) wrong("In the dark");
    if (held > LONG) done = true;
  }
  void draw(float x, float y, float w, float h) override {
    ink.box(x, y, w, h - 20, 8, C(0x16121c));
    const auto at = [&](vec2 q) { return vec2{x + w * (.5f + q.x * .46f), y + (h - 20) * (.5f + q.y * .42f)}; };
    const vec2 a = at(l), b = at(p);
    const float R_ = .42f * (h - 20) * .42f;
    ink.shade(a.x - R_, a.y - R_, 2 * R_, 2 * R_, R_, 18, C(0xfff2c0, .35f)), ink.disc(a.x, a.y, R_, C(0xfff2c0, .75f));
    const bool lit = len(vec2{(p.x - l.x) * 2.4f, p.y - l.y}) < .42f;
    ink.disc(b.x, b.y - 13, 6, C(lit ? 0x8a5a3c : 0x3a3040)), ink.box(b.x - 6, b.y - 7, 12, 20, 5, C(lit ? 0xb02058 : 0x342a3c));
    ink.box(x, y + h - 10, w, 8, 4, C(DARK)), ink.box(x, y + h - 10, w * sat(held / LONG), 8, 4, C(GREEN)), ink.box(x, y + h - 10, w * sat(dark / 6), 3, 1, C(RED));
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"A D W S", "Turn the lamp"}}; }
  std::string state() const override { return fmt("%d seconds to go", (int)ceilf(std::max(0.f, LONG - held))); }
  bool can(Input &i) override {
    const vec2 g = p + v * .3f - l - lv * .12f;
    i.down[K_LEFT] = g.x < -.03f, i.down[K_RIGHT] = g.x > .03f, i.down[K_UP] = g.y < -.03f, i.down[K_DOWN] = g.y > .03f;
    return true;
  }
};

// ---- laser tag: seven pillars, a dark hall, and other grown people who take it seriously ----
struct Tag : Play {
  static constexpr int N = 7;
  struct Foe {
    int at = 0;
    float u = 0, wait = 1, shot = 1.1f;  // u: since he looked round his corner
    bool out = false;
  } foe[3];
  int me = 3, hits = 0;
  float beam = 0, theirs = 0, cool = 0;
  int col = 0, beamAt = 0;
  const char *name() const override { return "LASER TAG"; }
  const char *why() const override { return "Your vest plays a sad little tune"; }
  void begin() override {
    for (int i = 0; i < 3; i++) foe[i].wait = .6f + i * .9f;
  }
  void step(float dt) override {
    if (side()) me = std::max(0, std::min(N - 1, me + side())), snd.play(SX_STEP_SOFT, .3f);
    beam -= dt, theirs -= dt, cool -= dt;
    const float quick = std::max(.62f, 1.15f - hits * .04f);
    for (auto &f : foe) {
      if (!f.out) {
        if ((f.wait -= dt) > 0) continue;
        bool taken;
        do {
          f.at = r.chance(.45f) ? me : r.i(N), taken = false;
          for (auto &g : foe) taken |= &g != &f && g.out && g.at == f.at;
          if (taken) f.at = (f.at + 1 + r.i(3)) % N;
          taken = false;
          for (auto &g : foe) taken |= &g != &f && g.out && g.at == f.at;
        } while (taken);
        f.out = true, f.u = 0, f.shot = quick;
        continue;
      }
      if ((f.u += dt) < f.shot) continue;
      theirs = .2f, beamAt = f.at, snd.play(SX_BELL, .25f, (f.at - 3) * .2f, .7f);
      if (f.at == me) wrong("Your vest is off for a second");
      f.out = false, f.wait = r.r(.5f, 1.5f);
    }
    if (!e() || cool > 0) return;
    cool = .4f, beam = .16f, col = me, snd.play(SX_BELL, .3f, (me - 3) * .2f, 2.2f);
    for (auto &f : foe)
      if (f.out && f.at == me) {
        f.out = false, f.wait = r.r(.5f, 1.4f), hits++;
        good("Tagged");
        if (hits == 12) done = true;
        return;
      }
  }
  void draw(float x, float y, float w, float h) override {
    const float cw = w / N;
    ink.box(x, y, w, h, 8, C(0x0c0a18));
    for (int i = 0; i < N; i++) {
      const float cx = x + cw * (i + .5f);
      ink.box(cx - cw * .42f, y + 34, cw * .30f, 60, 3, C(0x2a2450), {0, 0, 0, -1}, 1.5f, C(0x5a48b0));
      ink.box(cx - 1, y + 100, 2, h - 150, 0, C(0x2a2450));
    }
    for (auto &f : foe) {
      if (!f.out) continue;
      const float cx = x + cw * (f.at + .5f) + 6, k = f.u / f.shot;
      ink.disc(cx, y + 44, 9, C(0x3a3a48)), ink.box(cx - 10, y + 54, 20, 34, 6, C(0x3a3a48)), ink.box(cx - 5, y + 62, 10, 7, 2, C(RED));
      ink.box(cx - 1, y + 90, 2, (h - 130) * k, 0, C(RED, .25f + .5f * k));  // seen before it is fired
    }
    const float mx = x + cw * (me + .5f);
    if (beam > 0) ink.box(x + cw * (col + .5f) - 2, y + 30, 5, h - 66, 1, C(0x40f0c0));
    if (theirs > 0) ink.box(x + cw * (beamAt + .5f) - 2, y + 90, 5, h - 110, 1, C(RED));
    ink.disc(mx, y + h - 38, 10, C(0x5a5a68)), ink.box(mx - 12, y + h - 28, 24, 26, 7, C(0x5a5a68)), ink.box(mx - 5, y + h - 20, 10, 7, 2, C(0x40f0c0));
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"A D", "Behind the next pillar"}, {"E", "Fire"}}; }
  std::string state() const override { return fmt("%d of 12", hits); }
  bool can(Input &i) override {
    if (fmodf(t, .1f) > .02f) return true;
    int to = -1;
    for (auto &f : foe)
      if (f.out && f.shot - f.u > .1f * abs(f.at - me) + .1f && (to < 0 || abs(f.at - me) < abs(to - me))) to = f.at;
    for (auto &f : foe)
      if (f.out && f.at == me && f.shot - f.u < .14f && cool > .05f) return i.hit[me > 0 ? K_LEFT : K_RIGHT] = true;
    if (to == me) return cool <= 0 ? (i.hit[K_ACT] = true) : true;
    if (to >= 0) i.hit[to < me ? K_LEFT : K_RIGHT] = true;
    return true;
  }
};

// ---- a machine that throws, under a dome where it never rains ----
struct Volley : Play {
  static constexpr int ALL = 24;
  int n = 0, back = 0;
  float u = -1.2f, x = 0, from = 0, to = 0, swing = 0, hitX = 0, hitT = 0;
  bool struck = false;
  Volley() { most = 8; }
  const char *name() const override { return "THE BALL MACHINE"; }
  const char *why() const override { return "It would have gone on until spring"; }
  float fly() const { return 1.35f - .55f * n / ALL; }
  void step(float dt) override {
    const float was = u;
    u += dt / fly(), swing -= dt, hitT -= dt;
    x = clampf(x + in.across() * 1.9f * dt, -1, 1);
    if (was < 0 && u >= 0) from = r.r(-.2f, .2f), to = r.r(-.9f, .9f), snd.play(SX_POP, .4f, to * .4f, 1.2f);
    if (e() && swing <= 0) {
      swing = .3f, snd.play(SX_SWING, .3f);
      if (!struck && u > .80f && u < 1.08f && fabsf(to - x) < .24f) struck = true, back++, hitX = x, hitT = .5f, snd.play(SX_POP, .7f, x * .4f, .8f), fabsf(u - .95f) < .05f ? good("In the middle of the strings") : void();
    }
    if (u < 1.12f) return;
    if (!struck) wrong(fabsf(to - x) < .24f ? u > 1 ? "Swing sooner, or later. Not then" : "" : "Run!");
    struck = false, u = -.35f;
    if (++n == ALL) n--, done = true;
  }
  void draw(float x0, float y, float w, float h) override {
    const auto at = [&](float q, float d) { return vec2{x0 + w * .5f + q * w * lerp(.18f, .42f, d), y + 14 + (h - 34) * d}; };  // d: 0 the far end, 1 his own
    ink.poly({at(-1, 0), at(1, 0), at(1, 1.08f), at(-1, 1.08f)}, C(0x2c5a86));
    for (float q : {-1.f, 0.f, 1.f}) ink.line(at(q, q ? 0 : .28f), at(q, q ? 1.08f : .78f), 2, C(PAPER, .8f));
    for (float d : {.28f, .78f}) ink.line(at(-1, d), at(1, d), 2, C(PAPER, .8f));
    ink.line(at(-1.1f, .5f), at(1.1f, .5f), 5, C(0xe8e8e8));
    ink.box(x0 + w * .5f - 12, y + 2, 24, 20, 4, C(0x2a2a30));
    if (u >= 0 && !struck) {
      const vec2 b = at(lerp(from, to, u), u);
      ink.disc(b.x, b.y, 3 + 3 * u, C(0x10203a, .5f)), ink.disc(b.x, b.y - (14 + 40 * fabsf(sinf(u * 5.2f))) * lerp(.5f, 1, u), 4 + 5 * u, C(0xd8ee3a));
    }
    if (hitT > 0) {
      const float d = hitT * 2;
      const vec2 b = at(hitX * .5f, d);
      ink.disc(b.x, b.y - 30 * sinf(d * PI), 4 + 4 * d, C(0xd8ee3a));
    }
    const vec2 m = at(x, 1);
    ink.disc(m.x, m.y - 34, 8, C(0xc89878)), ink.box(m.x - 9, m.y - 27, 18, 26, 6, C(0xf0f0ec));
    const float a = swing > 0 ? 1.2f - swing * 8 : 1.2f;
    ink.line({m.x + 8, m.y - 16}, {m.x + 8 + 20 * cosf(a), m.y - 16 - 20 * sinf(a)}, 3, C(0x2a2a30)), ink.ring(m.x + 8 + 29 * cosf(a), m.y - 16 - 29 * sinf(a), 10, 2.5f, C(GOLD));
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"A D", "Run"}, {"E", "Swing"}}; }
  std::string state() const override { return fmt("%d back, ball %d of %d", back, n + 1, ALL); }
  bool can(Input &i) override {
    if (u < 0) return true;
    i.down[K_LEFT] = to < x - .05f, i.down[K_RIGHT] = to > x + .05f, i.hit[K_ACT] = u > .93f && !struck;
    return true;
  }
};

// ---- four ropes and a tent ----
struct Ropes : Play {
  float v[4] = {.2f, .85f, .3f, .75f}, calm = 0, gustT = 0;
  int cur = 0, gusts = 0;
  Ropes() { most = 3; }
  const char *name() const override { return "FOUR ROPES"; }
  const char *why() const override { return "It lies down, very slowly, like a cow"; }
  static constexpr float LOW = .42f, HIGH = .62f;
  void step(float dt) override {
    if (side()) cur = (cur + side() + 4) % 4, snd.play(SX_CLICK, .3f, 0, 1.6f);
    const float pull = (in.down[K_ACT] || in.along() > .5f ? 1.f : 0) - (in.along() < -.5f ? 1.f : 0);
    if (pull != 0) {
      v[cur] += pull * .30f * dt;
      for (int k : {(cur + 1) % 4, (cur + 3) % 4}) v[k] -= pull * .09f * dt;  // its neighbours feel it
      if (fmodf(t, .4f) < dt) snd.play(SX_TAPE, .2f, 0, .8f);
    }
    bool all = true;
    for (int i = 0; i < 4; i++) {
      if (gustT > 0) v[i] += sinf(t * 7 + i * 1.9f) * .10f * dt;
      if (v[i] > 1 || v[i] < 0) wrong(v[i] > 1 ? "A peg came out" : "That one hangs on the grass"), v[i] = v[i] > 1 ? .3f : .25f;
      all &= v[i] > LOW && v[i] < HIGH;
    }
    gustT -= dt;
    calm = all ? calm + dt : 0;
    if (calm < 2.5f) return;
    if (++gusts == 3) return void(done = true);
    note = "Here comes the wind", noteT = 2, fine = true, calm = 0, gustT = 2.2f, snd.play(SX_WHOOSH, .6f, 0, .6f);
    const int k = r.i(4);
    v[k] += .30f, v[(k + 1) % 4] -= .22f, v[(k + 2) % 4] += .08f, v[(k + 3) % 4] -= .10f;
  }
  void draw(float x, float y, float w, float h) override {
    const float cx = x + w * .5f, lean = (v[1] + v[2] - v[0] - v[3]) * 30, top = y + 26;
    ink.poly({{cx - 74 + lean * .3f, y + 92}, {cx + lean, top}, {cx + 74 + lean * .3f, y + 92}}, C(0xf0f0ec));
    ink.box(cx - 70, y + 92, 140, 40, 2, C(0xdcdcd4)), ink.box(cx - 14, y + 98, 28, 34, 2, C(0x6a6a64));
    for (int i = 0; i < 4; i++) {
      const float gx = x + w * (i + .5f) / 4 - 66, gy = y + h - 34;
      ink.line({cx + (i < 2 ? -70.f : 70.f), y + 92 + (i & 1) * 12.f}, {gx + 66, gy - 12}, 2, C(i == cur ? GOLD : 0xa89870));
      ink.box(gx, gy, 132, 16, 6, C(DARK), {0, 0, 0, -1}, i == cur ? 2 : 0, C(GOLD));
      ink.box(gx + 132 * LOW, gy, 132 * (HIGH - LOW), 16, 3, C(GREEN, .45f));
      ink.box(gx + 132 * sat(v[i]) - 2, gy - 4, 5, 24, 2, C(v[i] > LOW && v[i] < HIGH ? GREEN : PAPER));
    }
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"A D", "Rope"}, {"W", "Tighten"}, {"S", "Let out"}}; }
  std::string state() const override { return gusts ? fmt("%d of 2 gusts", gusts) : ""; }
  bool can(Input &i) override {
    for (int k = 0; k < 4; k++)
      if (fabsf(v[k] - .52f) > (k == cur ? .02f : .07f)) {
        if (k != cur) return fmodf(t, .2f) < .02f ? (i.hit[K_RIGHT] = true) : true;
        return i.down[v[k] < .52f ? K_UP : K_DOWN] = true;
      }
    return true;
  }
};

// ---- a cut to a weight ----
struct Cut : Play {
  std::vector<float> thick;
  float at = 0, want = .45f, got = 0, showT = 0;
  int n = 0;
  float dir = 1;
  const char *name() const override { return "BY EYE"; }
  const char *why() const override { return "Three people carry home more than they can eat"; }
  void begin() override { next(); }
  void next() {
    thick.clear();
    const float a = r.r(0, 6), b = r.r(.12f, .34f);
    for (int i = 0; i < 60; i++) thick.push_back(.62f + b * sinf(a + i * .09f) + .05f * sinf(i * .37f + a));
    want = (3 + r.i(8)) * .1f, at = 0, dir = 1;
  }
  float upTo(float x) const {
    float s = 0;
    for (int i = 0; i < 60; i++) s += thick[i] * sat(x * 60 - i) / 60;
    return s * 2.4f;  // kilograms
  }
  void step(float dt) override {
    if (showT > 0) {
      if ((showT -= dt) > 0) return;
      if (++n == 5) return void((n--, done = true));
      return next();
    }
    at += dir * dt * (.20f + n * .03f);
    if (at > .95f) dir = -1;
    if (at < .02f) dir = 1;
    if (!e()) return;
    got = upTo(at), showT = 1.8f, snd.play(SX_CHATTER, .3f, 0, 1.4f);
    const float off = (got - want) / want;
    const std::string s = fmt("%.0f grams", got * 1000);
    fabsf(off) < .12f ? good(s + (fabsf(off) < .03f ? ". Look at that" : ". Close enough")) : wrong(s + (off > 0 ? ". They have a small freezer" : ". They have three children"));
    noteT = 1.8f;
  }
  void draw(float x, float y, float w, float h) override {
    ink.text(FN_CAPS, 26, x + w * .5f, y + 14, C(GOLD), fmt("%.0f GRAMS, PLEASE", want * 1000), 0);
    const float mid = y + 116;
    for (int i = 0; i < 60; i++) {
      const float t_ = thick[i] * 104, x0 = x + w * i / 60;
      ink.box(x0, mid - t_ * .5f, w / 60 + 1, t_, 0, C(showT > 0 && i < at * 60 ? 0xc85048 : 0xa83c38));
      ink.box(x0, mid - t_ * .5f, w / 60 + 1, 7, 0, C(0xf0e0d0));
    }
    ink.box(x, mid + 66, w, 5, 0, C(0x8a5a2c));
    const float kg = w / 12;  // marks for the eye, not a scale
    for (int i = 1; i < 12; i++) ink.box(x + kg * i, mid + 66, 1.5f, i % 3 ? 5 : 10, 0, C(PAPER, .5f));
    ink.box(x + w * at - 2, mid - 68, 4, 136, 1, C(0xe4e8ee)), ink.box(x + w * at - 6, mid - 86, 12, 22, 4, C(0x2a2a2e));
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"E", "Cut here"}}; }
  std::string state() const override { return fmt("%d of 5", n + 1); }
  bool can(Input &i) override { return showT > 0 || fabsf(upTo(at) - want) > want * .04f ? true : (i.hit[K_ACT] = true); }
};

// ---- twelve sausages, hot in the middle ----
struct Grill : Play {
  float done_[12] = {};
  int cur = 5, held = -1;
  int black = 0;
  Grill() { most = 4; }
  const char *name() const override { return "TWELVE ON THE GRILL"; }
  const char *why() const override { return "Four of them could draw with"; }
  static float heat(int i) {
    const float x = (i % 4 - 1.5f) / 1.5f, y = i / 4 - 1.f;
    return .062f * expf(-(x * x * 1.3f + y * y * 1.1f)) + .008f;
  }
  void step(float dt) override {
    if (side()) cur = cur / 4 * 4 + (cur % 4 + side() + 4) % 4, snd.play(SX_CLICK, .25f, 0, 1.6f);
    if (up()) cur = (cur - up() * 4 + 12) % 12, snd.play(SX_CLICK, .25f, 0, 1.6f);
    if (fmodf(t, 1.3f) < dt) snd.play(SX_HISS, .12f, 0, 1.4f);
    int ok = 0;
    for (int i = 0; i < 12; i++) {
      float &d = done_[i];
      const float was = d;
      d += heat(i) * dt;
      if (was < 1.45f && d >= 1.45f) wrong("One is black");
      ok += d > .85f;
    }
    if (e()) {
      if (held < 0) held = cur;
      else std::swap(done_[held], done_[cur]), held = -1;
      snd.play(SX_CATCH, .35f, 0, 1.1f);
    }
    if (ok == 12) done = true;
  }
  void draw(float x, float y, float w, float h) override {
    ink.box(x + 30, y - 2, w - 60, h - 4, 14, C(0x18181a));
    for (int i = 0; i < 12; i++) {
      const float cw = (w - 80) / 4, ch = (h - 20) / 3, cx = x + 40 + cw * (i % 4 + .5f), cy = y + 6 + ch * (i / 4 + .5f), d = done_[i];
      ink.shade(cx - cw * .4f, cy - ch * .36f, cw * .8f, ch * .72f, 12, 10, C(0xff5a1c, heat(i) * 6));
      if (i == cur || i == held) ink.box(cx - cw * .47f, cy - ch * .44f, cw * .94f, ch * .88f, 10, C(0, 0), {0, 0, 0, -1}, 2.5f, C(i == held ? GREEN : GOLD));
      const vec4 c = d < .85f ? mix(C(0xd89a8a), C(0x9a4a24), d / .85f) : d < 1.2f ? C(0x8a3c18) : mix(C(0x6a2c14), C(0x141010), sat((d - 1.2f) / .25f));
      ink.box(cx - cw * .34f, cy - 11, cw * .68f, 22, 11, c);
      ink.box(cx - cw * .28f, cy - 7, cw * .5f, 3, 1.5f, C(0xffffff, .25f));
      ink.box(cx - cw * .3f, cy + 17, cw * .6f * sat(d / 1.45f), 4, 2, C(d < .85f ? 0x6a8ac8 : d < 1.2f ? GREEN : RED));
    }
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"A D W S", "Which one"}, {"E", "Pick up, then swap"}}; }
  std::string state() const override {
    int n = 0;
    for (float d : done_) n += d > .85f;
    return fmt("%d of 12 done", n);
  }
  bool can(Input &i) override {  // the most done in a hot place against the least done in a cool one
    int a = 0, b = 0;
    float best = 0;
    for (int p = 0; p < 12; p++)
      for (int q = 0; q < 12; q++)
        if (const float g = (heat(p) - heat(q)) * (done_[p] - done_[q]); done_[p] > .75f && g > best) best = g, a = p, b = q;
    if (held < 0 && best < .004f) return true;
    const int to = held < 0 ? a : held == a ? b : held;
    if (cur == to) return i.hit[K_ACT] = true;
    return (cur / 4 != to / 4 ? i.hit[K_DOWN] : i.hit[K_RIGHT]) = true;
  }
};

// ---- water that comes slowly and stops late ----
struct Trays : Play {
  float v[6] = {}, line[6], flow = 0;
  int n = 0;
  bool ran = false;
  const char *name() const override { return "TO THE LINE"; }
  const char *why() const override { return "Now it is a pond with salad"; }
  void begin() override {
    for (float &l : line) l = r.r(.45f, .85f);
  }
  void step(float dt) override {
    const bool on = in.down[K_ACT] || in.down[K_OLLIE] || in.gas > .3f;
    flow = clampf(flow + (on ? .32f : -.42f) * dt, 0, .5f + n * .04f);
    v[n] += flow * dt, ran |= flow > .02f;
    if (flow > .05f && fmodf(t, .5f) < dt) snd.play(SX_SPRAY, .12f + flow * .3f, 0, .9f + flow);
    if (v[n] > line[n] + .06f) return wrong("Over the edge"), next();
    if (ran && flow <= 0 && !on && v[n] > line[n] - .07f) return good("To the line"), next();
  }
  void next() {
    ran = false, flow = 0;
    if (++n == 6) n = 5, done = bad < most;
  }
  void draw(float x, float y, float w, float h) override {
    for (int i = 0; i < 6; i++) {
      const float cw = w / 6, x0 = x + cw * i + 10, H = h - 44, top = y + 24;
      ink.box(x0, top, cw - 20, H, 6, C(0x1e2620), {0, 0, 0, -1}, i == n ? 2.5f : 1, C(i == n ? GOLD : 0x4a5a50));
      ink.box(x0 + 3, top + H * (1 - std::min(1.f, v[i])), cw - 26, H * std::min(1.f, v[i]) - 3, 3, C(0x4a90c8, .85f));
      for (int k = 0; k < 5; k++) ink.box(x0 + 8 + k * (cw - 38) / 4, top - 12, 3, 14, 1, C(0x6ac050));
      ink.box(x0 - 5, top + H * (1 - line[i]) - 1.5f, cw - 10, 3, 0, C(i < n && fabsf(v[i] - line[i]) < .08f ? GREEN : PAPER));
    }
    ink.box(x, y + h - 10, w, 7, 3, C(DARK)), ink.box(x, y + h - 10, w * flow / .8f, 7, 3, C(0x4a90c8));
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"E", "Hold for water, let go before the line"}}; }
  std::string state() const override { return fmt("Tray %d of 6", n + 1); }
  bool can(Input &i) override { return i.down[K_ACT] = v[n] + flow * flow / .84f < line[n] - .012f && (flow > 0 || v[n] < line[n] - .06f), true; }
};

// ---- two prints of one plan ----
struct Prints : Play {
  struct Bit {
    float x, y;
    int kind;  // 0 door, 1 window, 2 wall across, 3 wall down, 4 stairs, 5 bath
  };
  static constexpr int NX = 6, NY = 4;
  int a[NX * NY], b[NX * NY], cur = 0, found = 0;
  bool seen[NX * NY] = {};
  Prints() { most = 5; }
  const char *name() const override { return "FIVE THINGS ARE NOT THE SAME"; }
  const char *why() const override { return "The kitchen door now opens into the bath"; }
  void begin() override {
    for (int i = 0; i < NX * NY; i++) a[i] = b[i] = r.i(7);
    for (int k = 0; k < 5;) {
      const int i = r.i(NX * NY);
      if (a[i] != b[i]) continue;
      do b[i] = r.i(7);
      while (b[i] == a[i]);
      k++;
    }
  }
  void step(float) override {
    if (side()) cur = cur / NX * NX + (cur % NX + side() + NX) % NX, snd.play(SX_CLICK, .25f, 0, 1.6f);
    if (up()) cur = (cur - up() * NX + NX * NY) % (NX * NY), snd.play(SX_CLICK, .25f, 0, 1.6f);
    if (!e() || seen[cur]) return;
    if (a[cur] == b[cur]) return wrong("That is as it was drawn");
    seen[cur] = true, good("There"), done = ++found == 5;
  }
  static void bit(int k, float x, float y, float s, vec4 c) {
    switch (k) {
      case 0: ink.line({x + s * .2f, y + s * .8f}, {x + s * .2f, y + s * .25f}, 2, c), ink.arc(x + s * .2f, y + s * .8f, s * .55f, 1.5f, -PI / 2, 0, c); break;
      case 1: ink.line({x + s * .1f, y + s * .42f}, {x + s * .9f, y + s * .42f}, 1.5f, c), ink.line({x + s * .1f, y + s * .56f}, {x + s * .9f, y + s * .56f}, 1.5f, c); break;
      case 2: ink.line({x, y + s * .5f}, {x + s, y + s * .5f}, 4, c); break;
      case 3: ink.line({x + s * .5f, y}, {x + s * .5f, y + s}, 4, c); break;
      case 4: for (int i = 1; i < 5; i++) ink.line({x + s * .2f * i, y + s * .2f}, {x + s * .2f * i, y + s * .8f}, 1.5f, c); break;
      case 5: ink.ring(x + s * .5f, y + s * .5f, s * .27f, 2, c); break;
    }
  }
  void draw(float x, float y, float w, float h) override {
    const float s = std::min((w - 24) / 2 / NX, (h - 6) / NY);
    for (int side_ = 0; side_ < 2; side_++) {
      const float x0 = x + w * .5f + (side_ ? 10 : -10 - s * NX);
      ink.box(x0 - 4, y - 4, s * NX + 8, s * NY + 8, 2, C(0xf0ead8)), ink.box(x0, y, s * NX, s * NY, 0, C(0xf0ead8), {0, 0, 0, -1}, 3, C(0x24304a));
      for (int i = 0; i < NX * NY; i++) {
        const float px = x0 + s * (i % NX), py = y + s * (i / NX);
        if (seen[i]) ink.box(px + 2, py + 2, s - 4, s - 4, 4, C(GREEN, .5f));
        if (i == cur) ink.box(px + 1, py + 1, s - 2, s - 2, 4, C(GOLD, .3f), {0, 0, 0, -1}, 2, C(0xb07810));
        bit((side_ ? b : a)[i], px, py, s, C(0x24304a));
      }
    }
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {{"A D W S", "Look"}, {"E", "Here"}}; }
  std::string state() const override { return fmt("%d of 5", found); }
  bool can(Input &i) override {
    for (int k = 0; k < NX * NY; k++)
      if (a[k] != b[k] && !seen[k]) return (k == cur ? i.hit[K_ACT] : k / NX != cur / NX ? i.hit[K_DOWN] : i.hit[K_RIGHT]) = true;
    return true;
  }
};
}  // namespace tale
static bool playKeys(const Input &in) { return tale::plays.keys(in); }
