// ============================================================================
//  11d. CASINO
//     Slots, blackjack and roulette in the hall of kit_casino.inc, for the
//     money in his pocket. E sits down; from then on the keys are the game's
//     until he gets up. Odds are those of the real things, a little against him.
// ============================================================================

static long sportsRefund();  // sports.h: what he has put into the hat
struct Casino {
  int at = -1;                // the spot he plays at, in Kit::casinoSpots()
  int stake[4] = {1, 0, 0, 0};  // by game: which of its stakes
  int bet = 0;                // roulette: which of BETS
  int phase = 0;              // 0 waits for a stake, 1 his turn at cards, 2 it runs, 3 it is over
  float t = 0, show = 0;
  long down = 0, won = 0, night = 0;  // night: what he is up since he sat down
  int reel[3] = {0, 3, 4}, land = 0;
  std::vector<int> his, hers;  // cards: 0..51, rank by % 13, 0 an ace
  std::string line;
  bool good = false;
  Rng luck{(uint32_t)time(nullptr) * 31u};

  static const Kit::Ward *hall() {
    for (auto &w : Kit::wards())
      if (w.rooms == "casino") return &w;
    return nullptr;
  }
  long refund() {  // he goes while a stake is on the table
    const long d = (at >= 0 && (phase == 1 || phase == 2) ? down : 0) + sportsRefund();
    hero.cash += d, phase = 0;
    return d;
  }
  static long stakes(int game, int i) {
    static const long slot[] = {1, 2, 5, 10, 25, 100}, table[] = {10, 25, 50, 100, 200, 200};
    return game == Kit::CG_SLOT ? slot[i] : table[std::min(i, 4)];
  }
  int game() const { return Kit::casinoSpots()[at].game; }
  long bid() const { return stakes(game(), stake[game()]); }

  // ---- slots: three reels of twenty stops. Pays back about nine tenths ----
  enum { SY_SEVEN, SY_BRIDGE, SY_GOOSE, SY_LEAF, SY_SQUIRREL, SY_NONE };
  static int stop(int k) { return k < 1 ? SY_SEVEN : k < 3 ? SY_BRIDGE : k < 6 ? SY_GOOSE : k < 10 ? SY_LEAF : k < 15 ? SY_SQUIRREL : SY_NONE; }
  static int slotPays(const int *r) {
    static const int three[] = {500, 100, 30, 12, 6, 0}, two[] = {5, 3, 2, 1, 1, 0};
    if (r[0] == r[1] && r[1] == r[2]) return three[r[0]];
    for (int i = 0; i < 3; i++)
      if (r[i] == r[(i + 1) % 3]) return two[r[i]];
    return 0;
  }
  // ---- roulette, with two zeros as it is here ----
  static constexpr int BETS = 47;
  static bool red(int n) {
    static const int r[] = {1, 3, 5, 7, 9, 12, 14, 16, 18, 19, 21, 23, 25, 27, 30, 32, 34, 36};
    for (int k : r)
      if (k == n) return true;
    return false;
  }
  static std::string pocket(int n) { return n == 37 ? "00" : std::to_string(n); }
  static std::string betName(int b) {
    static const char *n[] = {"RED", "BLACK", "EVEN", "ODD", "1 TO 18", "19 TO 36", "1ST 12", "2ND 12", "3RD 12"};
    return b < 9 ? n[b] : "NUMBER " + pocket(b - 9);
  }
  static int wheelPays(int b, int n) {  // times the stake, his own money included
    const bool z = n == 0 || n == 37;
    if (b >= 9) return b - 9 == n ? 36 : 0;
    if (z) return 0;
    const bool w[] = {red(n), !red(n), n % 2 == 0, n % 2 == 1, n <= 18, n > 18, n <= 12, n > 12 && n <= 24, n > 24};
    return w[b] ? b < 6 ? 2 : 3 : 0;
  }
  // ---- blackjack: she stands on every 17, a blackjack pays three to two ----
  static int count(const std::vector<int> &c) {
    int s = 0, ace = 0;
    for (int k : c) s += std::min(10, k % 13 + 1), ace += k % 13 == 0;
    return ace && s <= 11 ? s + 10 : s;
  }
  int card() { return luck.i(52); }
  void over(long back, const std::string &what) {
    phase = 3;
    won = back;
    show = 0;
    night += back - down;
    good = back > down;
    line = what;
    if (back) places.pay(back);
    snd.play(back > down ? SX_CATCH : SX_CLICK, .6f, 0, back > down ? 1.2f : .7f);
    if (back >= down * 30 && back >= 300) gDash.say("JACKPOT", "$" + commas(back) + ". Somebody rings a bell.", 0xf5c22a, 4);
  }
  void settle() {
    const int a = count(his), b = count(hers);
    if (a > 21) return over(0, "Bust with " + std::to_string(a));
    if (a == 21 && his.size() == 2 && !(b == 21 && hers.size() == 2)) return over(down + down * 3 / 2, "Blackjack!");
    if (b == 21 && hers.size() == 2 && his.size() > 2) return over(0, "Dealer has blackjack");
    if (b > 21) return over(down * 2, "Dealer busts with " + std::to_string(b));
    over(a > b ? down * 2 : a == b ? down : 0, std::to_string(a) + " against " + std::to_string(b) + (a > b ? ", you win" : a == b ? ", nobody wins" : ", dealer wins"));
  }
  void deal() {
    if (!places.spend(down = bid())) return;
    his = {card(), card()}, hers = {card()};
    phase = count(his) == 21 ? 2 : 1;
    t = 0;
    snd.play(SX_CLICK, .5f, 0, 1.4f);
  }
  void go() {  // the big key
    if (phase == 2) return;
    if (game() == Kit::CG_CARDS && phase == 1) {
      his.push_back(card());
      snd.play(SX_CLICK, .5f, 0, 1.4f);
      if (count(his) > 21) over(0, "Bust with " + std::to_string(count(his)));
      if (phase == 1 && count(his) == 21) phase = 2, t = 0;
      return;
    }
    line.clear();
    if (game() == Kit::CG_CARDS) return deal();
    if (!places.spend(down = bid())) return;
    phase = 2, t = 0;
    if (game() == Kit::CG_SLOT)
      for (int &r : reel) r = stop(luck.i(20));
    else
      land = luck.i(38);
  }
  void stand() {
    if (game() == Kit::CG_CARDS && phase == 1) phase = 2, t = 0;
  }
  void twice() {
    if (game() != Kit::CG_CARDS || phase != 1 || his.size() != 2 || !places.spend(down)) return;
    down *= 2;
    his.push_back(card());
    count(his) > 21 ? over(0, "Bust with " + std::to_string(count(his))) : (void)(phase = 2, t = 0);
  }
  void leave() {
    if (phase == 1) night -= down;  // the cards stay on the table, and so does his stake
    if (night) gDash.say(night > 0 ? "UP $" + commas(night) : "DOWN $" + commas(-night), night > 0 ? "Quit while you are ahead" : "Know your limit, play within it", night > 0 ? 0x7af08a : 0xf08a6a, 3);
    at = -1, phase = 0, night = 0;
  }
  // While he sits the keys belong to the game. True: nothing else is to see them.
  bool keys(const Input &in) {
    if (at < 0) return false;
    if (hero.dead || hero.busted || hero.mode != PM_FOOT || hero.heat > 1) {
      at = -1, phase = 0, night = 0;
      return false;
    }
    if (phase != 2 && (in.hit[K_ENTER] || in.hit[K_BOARD])) return leave(), true;  // what runs is paid out first
    const int g = game();
    const int up = in.hit[K_UP] - in.hit[K_DOWN], side = in.hit[K_RIGHT] - in.hit[K_LEFT];
    if (phase == 0 || phase == 3) {
      if (up || (side && g != Kit::CG_WHEEL)) stake[g] = std::max(0, std::min(g == Kit::CG_SLOT ? 5 : 4, stake[g] + (up ? up : side))), snd.play(SX_CLICK, .4f, 0, 1.2f);
      if (side && g == Kit::CG_WHEEL) bet = (bet + side + BETS) % BETS, snd.play(SX_CLICK, .4f, 0, 1.2f);
    }
    if (in.hit[K_ACT] || in.hit[K_OLLIE] || in.hit[K_OK]) go();
    if (in.hit[K_T]) stand();
    if (in.hit[K_Q]) twice();
    return true;
  }
  void step(float dt) {
    if (!gTown.on) return;
    t += dt, show += dt;
    if (at >= 0) {
      const auto &q = Kit::casinoSpots()[at];
      if (len(hall()->floor(q.x, q.z) - hero.p) > 4) return leave();  // somebody dragged him off
      if (phase == 2 && game() == Kit::CG_SLOT && t > 1.5f) {
        const int k = slotPays(reel);
        over(k * down, k ? "Pays " + std::to_string(k) + " to 1" : "Nothing this time");
      } else if (phase == 2 && game() == Kit::CG_WHEEL && t > 3.2f) {
        const int k = wheelPays(bet, land);
        over(k * down, pocket(land) + (land == 0 || land == 37 ? " green" : red(land) ? " red" : " black"));
      } else if (phase == 2 && game() == Kit::CG_CARDS && t > .55f) {
        t = 0;
        if (hers.size() < 2 || (count(hers) < 17 && !(count(his) == 21 && his.size() == 2)))
          hers.push_back(card()), snd.play(SX_CLICK, .5f, 0, 1.4f);
        else
          settle();
      }
      gKeys.act = gKeys.retry = false;
      return;
    }
    if (hero.mode != PM_FOOT || hero.dead || hero.busted) return;
    static const Kit::Ward *const w = hall();
    if (!w) return;
    const vec2 d = vec2{hero.p.x, hero.p.z} - w->door;
    const float x = dot(d, w->in), z = dot(d, w->side);
    if (x < 0 || x > w->N || z < -w->L || z > w->R || fabsf(hero.p.y - w->up) > 2.5f) return;
    int near = -1;
    float best = 1.9f;
    for (size_t i = 0; i < Kit::casinoSpots().size(); i++) {
      const auto &q = Kit::casinoSpots()[i];
      const float l = len(vec2{x - q.x - cosf(q.face) * .9f, z - q.z - sinf(q.face) * .9f});
      if (l < best) best = l, near = (int)i;
    }
    if (near < 0) return;
    const int g = Kit::casinoSpots()[near].game;
    if (hero.heat > 0) return gDash.hint("Security is watching you. Come back when nobody is looking for you.", .2f);
    if (g == Kit::CG_BAR) {
      gDash.hint("E: something cold, $8", .2f);
      const vec3 mid = w->floor(15, 7.2f);
      Life::Npc *who = nullptr;
      for (auto &n : life.npc)  // the nearer of the two turns to him
        if (n.on && n.ward && n.rag < 0 && len(n.p - mid) < 2.2f && (!who || len(n.p - hero.p) < len(who->p - hero.p))) who = &n;
      if (who) who->yaw = lerpAng(who->yaw, atan2f(hero.p.z - who->p.z, hero.p.x - who->p.x), 1 - expf(-5 * DT));
      if (gKeys.act && places.spend(8)) gKeys.act = false, hero.hp = std::min(1.f, hero.hp + .2f), gDash.say("CHEERS", "The bartender has seen worse nights", 0xf5c22a, 2.5f);
      return;
    }
    gDash.hint(g == Kit::CG_SLOT ? "E: play the slots" : g == Kit::CG_CARDS ? "E: sit down for blackjack" : "E: play roulette", .2f);
    if (!gKeys.act) return;
    gKeys.act = false;
    at = near, phase = 0, night = 0, line.clear(), his.clear(), hers.clear();
  }

  // ---- what he sees of it ----
  static void suit(float x, float y, float s, int k, vec4 c) {  // 0 spade 1 heart 2 diamond 3 club
    if (k == 2) return ink.poly({{x, y - s}, {x + s * .75f, y}, {x, y + s}, {x - s * .75f, y}}, c);
    if (k == 3) {
      ink.disc(x, y - s * .45f, s * .45f, c), ink.disc(x - s * .48f, y + s * .2f, s * .45f, c), ink.disc(x + s * .48f, y + s * .2f, s * .45f, c);
    } else {
      const float f = k == 1 ? 1.f : -1.f;
      ink.disc(x - s * .42f, y - f * s * .3f, s * .48f, c), ink.disc(x + s * .42f, y - f * s * .3f, s * .48f, c);
      f > 0 ? ink.poly({{x - s * .88f, y - s * .12f}, {x + s * .88f, y - s * .12f}, {x, y + s}}, c) : ink.poly({{x, y - s}, {x + s * .88f, y + s * .12f}, {x - s * .88f, y + s * .12f}}, c);
    }
    if (k != 1) ink.poly({{x - s * .08f, y}, {x + s * .08f, y}, {x + s * .3f, y + s}, {x - s * .3f, y + s}}, c);
  }
  static void cardAt(float x, float y, int k) {  // -1: its back
    ink.shade(x - 1, y + 1, 58, 82, 6, 6, Ink::C(0, .4f));
    ink.box(x, y, 56, 80, 6, Ink::C(k < 0 ? 0x8a1c22 : 0xfaf7ee));
    if (k < 0) return ink.box(x + 5, y + 5, 46, 70, 4, Ink::C(0xb03a40));
    static const char *r[] = {"A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"};
    const int s = k / 13;
    const vec4 c = Ink::C(s == 1 || s == 2 ? 0xc02028 : 0x17181c);
    ink.text(FN_CAPS, 22, x + 8, y + 17, c, r[k % 13]);
    suit(x + 32, y + 50, 15, s, c);
  }
  void sit(float x, float y, float w, float h) {
    static const char *head[] = {"SLOTS", "BLACKJACK", "ROULETTE"};
    ink.shade(x - 6, y - 2, w + 12, h + 12, 14, 14, Ink::C(0, .5f));
    ink.box(x, y, w, h, 10, Ink::C(0x141a30, .97f));
    ink.box(x, y, w, 36, 10, Ink::C(0xc8502a)), ink.box(x, y + 20, w, 16, 0, Ink::C(0xc8502a));
    ink.text(FN_CAPS, 18, x + 18, y + 18.5f, Ink::C(Ink::PAPER), head[game()]);
    ink.text(FN_CAPS, 15, x + w - 18, y + 18.5f, Ink::C(Ink::PAPER), "$" + commas(hero.cash), 1);
  }
  void draw(bool over_) {
    if (at < 0 || over_) return;
    const int g = game();
    const float w = 560, h = 292, x = ink.W * .5f - w * .5f, y = ink.H - h - 74, mid = x + w * .5f;
    sit(x, y, w, h);
    const vec4 paper = Ink::C(Ink::PAPER), soft = Ink::C(0x9aa4c0), gold = Ink::C(Ink::CAB);
    if (g == Kit::CG_SLOT) {
      static const char *name[] = {"7", "BRIDGE", "GOOSE", "LEAF", "SQUIRREL", ""};
      static const unsigned col[] = {0xd02028, 0xc88a10, 0x2a6ab0, 0xb8481c, 0x2a2a30, 0x808080};
      for (int i = 0; i < 3; i++) {
        const float cx = mid + (i - 1) * 166.f;
        ink.box(cx - 78, y + 52, 156, 96, 8, Ink::C(0xf6f1e4), Ink::C(0xd8d0bc), 2, Ink::C(0xd0a030));
        const bool runs = phase == 2 && t < .6f + i * .4f;
        const int s = runs ? (int)(t * 22 + i * 2) % 6 : reel[i];
        if (s == SY_NONE)
          ink.box(cx - 22, y + 97, 44, 6, 3, Ink::C(0xb0a890));
        else
          ink.fit(FN_CAPS, s ? 27 : 58, cx, y + 100, Ink::C(col[s], runs ? .5f : 1), name[s], 140, 0);
      }
      ink.text(FN_BODY, 14, mid, y + 168, soft, "Three alike pay: 7 500, bridge 100, goose 30, leaf 12, squirrel 6. Two pay a little.", 0);
    } else if (g == Kit::CG_CARDS) {
      const auto row = [&](const std::vector<int> &c, float cy, const char *who, bool hide) {
        const float step = std::min(62.f, 330.f / std::max<size_t>(1, c.size()));
        for (size_t i = 0; i < c.size(); i++) cardAt(x + 150 + i * step, cy, c[i]);
        if (hide) cardAt(x + 150 + step, cy, -1);
        ink.text(FN_CAPS, 13, x + 20, cy + 22, soft, who);
        if (!c.empty()) ink.text(FN_CAPS, 30, x + 20, cy + 50, paper, std::to_string(count(c)));
      };
      if (hers.empty())
        ink.text(FN_BODY, 17, mid, y + 118, soft, "Closer to 21 than the dealer. Blackjack pays 3 to 2.", 0);
      else
        row(hers, y + 42, "DEALER", hers.size() == 1), row(his, y + 126, "YOU", false);
    } else {
      static const int order[] = {0, 28, 9, 26, 30, 11, 7, 20, 32, 17, 5, 22, 34, 15, 3, 24, 36, 13, 1, 37, 27, 10, 25, 29, 12, 8, 19, 31, 18, 6, 21, 33, 16, 4, 23, 35, 14, 2};
      int k = 0;
      while (order[k] != land) k++;
      const float left = phase == 2 ? sq_(std::max(0.f, 1 - t / 2.9f)) * 90 : 0, f = k + left;  // runs out on the number
      const int c = (int)floorf(f);
      for (int i = -5; i <= 6; i++) {
        const int n = order[((c + i) % 38 + 38) % 38];
        const float cx = mid + (c + i - f) * 48;
        if (cx < x + 34 || cx > x + w - 34) continue;
        ink.box(cx - 22, y + 58, 44, 58, 5, Ink::C(n == 0 || n == 37 ? 0x1f8a48 : red(n) ? 0xb02028 : 0x18181c));
        ink.text(FN_CAPS, 20, cx, y + 87, paper, pocket(n), 0);
      }
      ink.poly({{mid - 10, y + 44}, {mid + 10, y + 44}, {mid, y + 58}}, gold);
      ink.text(FN_CAPS, 13, x + 20, y + 142, soft, "YOUR BET");
      ink.text(FN_CAPS, 26, x + 20, y + 166, paper, betName(bet));
      ink.text(FN_BODY, 16, x + w - 20, y + 164, soft, bet >= 9 ? "pays 35 to 1" : bet >= 6 ? "pays 2 to 1" : "pays 1 to 1", 1);
    }
    const float by = y + h - 62;
    ink.box(x + 14, by - 14, w - 28, 1.5f, 0, Ink::C(0x3a4468));
    ink.text(FN_CAPS, 20, x + 20, by + 6, gold, "$" + commas(phase == 1 || phase == 2 ? down : bid()));
    if (phase == 3) {
      ink.text(FN_CAPS, 17, mid + 40, by + 6, Ink::C(good ? 0x7af08a : 0xc8d0e8), line + (won ? "   +$" + commas(won) : ""), 0);
    }
    float kx = x + 18;
    const float ky = y + h - 22;
    const auto key = [&](const char *k, const std::string &what) {
      kx += ink.keys(kx, ky, k, 12) + 6;
      kx += ink.text(FN_BODY, 14, kx, ky, soft, what) + 14;
    };
    if (g == Kit::CG_CARDS && phase == 1) {
      key("E", "Hit"), key("T", "Stand");
      if (his.size() == 2) key("Q", "Double");
    } else if (phase != 2) {
      key("E", g == Kit::CG_CARDS ? "Deal" : "Spin"), key("W S", "Stake");
      if (g == Kit::CG_WHEEL) key("A D", "Bet");
    }
    if (phase != 2) key("F", "Get up");
    hud.take(x, y, w, h);
  }
  static float sq_(float a) { return a * a; }
  // What the machines and tables pay back in the long run, for the log.
  void odds() {
    double a = 0;
    for (int i = 0; i < 8000; i++) {
      const int r[] = {stop(i % 20), stop(i / 20 % 20), stop(i / 400)};
      a += slotPays(r);
    }
    fprintf(stderr, "casino: slots pay back %.3f;", a / 8000);
    for (int b : {0, 3, 7, 9, 46}) {
      int s = 0;
      for (int n = 0; n < 38; n++) s += wheelPays(b, n);
      fprintf(stderr, " %s %.3f", betName(b).c_str(), s / 38.);
    }
    fprintf(stderr, "\n");
  }
};
static Casino casino;
