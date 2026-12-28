// ============================================================================
//  21a. THE BANK
//      Behind the doors of the city's bank branches: savings that grow a little
//      every day, and an investment that grows faster but has bad days. What
//      lies here nobody takes from him: arrest, hospital and fines go for the
//      money in his pocket.
//      A day of the bank: a new date, in his own game or outside the window, is
//      paid once, real days away up to a week of them, and every day paid asks
//      for ten minutes of play before the next. So neither sleeping, nor other
//      worlds, nor a turned clock is worth more than playing. The date of a
//      shared world is no third one: it is that outside the window.
// ============================================================================

struct Bank {
  enum { SAFE_, FUND };
  static constexpr long MOST = 10000000, POCKET = 999999999;  // of one account; of cash, see SaveData. A long of Windows ends at 2147483647
  static constexpr int RATE = 10, LOW = -40, HIGH = 80, WEEK = 7;  // tenths of a percent a day; the fund goes from LOW to HIGH, all alike, on average 2 percent
  static constexpr float PLAY = 600;
  // ---- kept in the save ----
  long has[2] = {}, grown[2] = {}, ever = 0;  // grown: since he last stood at the counter
  int own = 0, real = 0;                      // the dates that are paid
  float rest = 0;                             // seconds of play before the next day counts
  int luck = 0;                               // of the next day: reading an old save again does not change it
  int week[WEEK] = {}, days = 0;              // how the fund did, today last

  inline static int turned = 0;  // scripts turn the clock of the computer with it, in days
  static int today() { return (int)((long long)time(nullptr) / 3600 - 5) / 24 + turned; }  // London, without its summer hour
  struct At {
    float x, z;
    const char *name;
  };
  static const std::vector<At> &all();
  void init() const {
    for (auto &q : all()) {
      vec3 pos = gTown.up({q.x, 1, q.z});
      if (auto m = Mall::nearby({q.x, q.z}))
        for (auto &c : m->counters)
          if (c.sells == 'm' && (c.hours == Mall::SHOP || c.hours == Mall::BRANCH) && !strcmp(c.name, q.name)) pos = c.p + c.out * 1.4f;
      chart.fixed.push_back({pos + vec3{0, 1, 0}, Shopping::GOLD, BI_BANK, false, q.name});
    }
  }

  int roll() {
    uint32_t h = (uint32_t)luck;
    while (!h) h = std::random_device{}();
    h += 0x9e3779b9u, h = (h ^ h >> 16) * 0x85ebca6bu, h = (h ^ h >> 13) * 0xc2b2ae35u, h ^= h >> 16;
    luck = std::max(1, (int)(h & 0x7fffffffu));
    return LOW + (int)(h % (uint32_t)(HIGH - LOW + 1));
  }
  long add(int a, int tenths) {
    const long was = has[a];
    has[a] = std::max(1L, std::min(MOST, was + (long)llround(was * (double)tenths / 1000)));
    if (a == SAFE_ && has[a] == was && was < MOST) has[a]++;  // even the smallest sum grows
    return has[a] - was;
  }
  void pay(int n) {
    long got[2] = {};
    for (int d = 0; d < n; d++) {
      const int k = roll();
      std::copy(week + 1, week + WEEK, week), week[WEEK - 1] = k, days = std::min(days + 1, 99999);
      for (int a : {SAFE_, FUND})
        if (has[a]) got[a] += add(a, a == FUND ? k : RATE);
    }
    for (int a : {SAFE_, FUND}) grown[a] = clamp_(grown[a] + got[a]);
    ever = clamp_(ever + got[0] + got[1]);
    const long sum = got[0] + got[1];
    std::string s;
    if (has[SAFE_]) s = "Savings " + sign(got[SAFE_]);
    if (has[FUND]) s += (s.empty() ? "Investment " : ", investment ") + sign(got[FUND]);
    gDash.say(n > 1 ? fmt("%d DAYS AT THE BANK", n) : sum < 0 ? std::string("A BAD DAY AT THE BANK") : "YOUR MONEY HAS GROWN", s, sum < 0 ? 0xf08a6a : 0x7af08a, 4);
  }
  static long clamp_(long v) { return std::max(-2 * MOST, std::min(2 * MOST, v)); }
  static std::string sign(long v) { return (v < 0 ? "-$" : "+$") + commas(v < 0 ? -v : v); }
  // Every tick of play. own_: the date of his own game, also while he is in a shared world.
  void step(float dt, int own_, int real_) {
    rest = std::max(0.f, rest - dt);
    if (!has[SAFE_] && !has[FUND]) return void((own = own_, real = real_));
    if (rest > 0 || !gDash.big.empty() || missions.talking() || hero.dead || hero.busted) return;
    const int n = std::max(own_ != own ? 1 : 0, std::min(WEEK, real_ - real));
    if (n <= 0) return;
    own = own_, real = real_, rest = PLAY * n;
    pay(n);
  }

  // ---- the page ----
  std::string name = "THE BANK";
  int row = 0, acc = SAFE_, sum = 2;
  std::string note;
  bool good = true, seen = false;
  enum { AMOUNT, IN, OUT, ALL_IN, ALL_OUT, ROWS, CARD = 10, LESS = 20, MORE };
  static constexpr int SUMS = 11;
  long amount() const {
    static const long s[SUMS] = {20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 50000, 100000};
    return s[sum];
  }
  void open(const std::string &n) {
    name = n, row = 0, seen = true, good = true;
    note = has[0] || has[1] ? "" : "Money in here is safe: police and hospital only take what is in your pocket.";
    sum = 0;
    while (sum + 1 < SUMS && amount() * 4 < std::max(hero.cash, has[0] + has[1])) sum++;
  }
  void close() {
    if (seen) grown[0] = grown[1] = 0, seen = false;
  }
  long can(int does) const {  // how much would go
    const long in = std::max(0L, std::min(hero.cash, MOST - has[acc])), out = std::max(0L, std::min(has[acc], POCKET - hero.cash));
    return does == IN ? std::min(amount(), in) : does == OUT ? std::min(amount(), out) : does == ALL_IN ? in : out;
  }
  void move(int does) {
    const bool in = does == IN || does == ALL_IN;
    const long d = can(does);
    good = d > 0;
    if (!d) {
      snd.play(SX_CLICK, .6f, 0, .7f);
      note = in ? hero.cash > 0 ? "This account is full: it holds $" + commas(MOST) + "." : std::string("There is nothing in your pocket.") : has[acc] ? std::string("Your pocket is full.") : "There is nothing in this account.";
      return;
    }
    hero.cash += in ? -d : d, has[acc] += in ? d : -d;
    snd.play(SX_CASH, .6f);
    note = "$" + commas(d) + (in ? acc == FUND ? " invested." : " put into savings." : " taken out.");
  }
  // True: leave. hit, over: what the mouse has clicked and lies on, -1 nothing.
  bool steer(int dx, int dy, bool ok, bool esc, int hit, int over) {
    const auto click = [](float p) { snd.play(SX_CLICK, .3f, 0, p); };
    if (esc) return true;
    if (dy) row = (row + dy + ROWS) % ROWS, click(1.6f);
    if (over >= 0 && over < ROWS) row = over;
    if (over == LESS || over == MORE) row = AMOUNT;
    if (hit >= 0 && hit < ROWS) row = hit, ok = hit != AMOUNT;
    if (hit == CARD || hit == CARD + 1) acc = hit - CARD, note.clear(), click(1.6f);
    if (hit == LESS || hit == MORE) row = AMOUNT, dx = hit == MORE ? 1 : -1;
    if (dx && row == AMOUNT) sum = std::max(0, std::min(SUMS - 1, sum + dx)), click(dx > 0 ? 1.8f : 1.5f);
    else if (dx) acc ^= 1, note.clear(), click(1.6f);
    if (ok && row == AMOUNT) sum = (sum + 1) % SUMS, click(1.8f);
    else if (ok) move(row);
    return false;
  }
  template <class F>
  void draw(float x, float y, float w, float h, F &&spot) const {
    const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    ink.fit(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), name, w * .5f);
    ink.text(FN_CAPS, 18, x + w - 124, y + 32.5f, C(Ink::PAPER), "IN YOUR POCKET  $" + commas(hero.cash), 1);
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    const float cw = (w - 56 - 16) / 2, ch = std::min(206.f, h - 270);
    for (int a : {SAFE_, FUND}) {
      const float X = x + 28 + a * (cw + 16), Y = y + 74;
      const bool on = a == acc;
      ink.box(X, Y, cw, ch, 9, C(on ? Ink::CAB : 0x34313b));
      ink.box(X + 2.5f, Y + 2.5f, cw - 5, ch - 5, 7, C(on ? 0x2a2730 : 0x1d1b22));
      spot(X, Y, cw, ch, CARD + a);
      ink.text(FN_CAPS, 17, X + 18, Y + 24, C(on ? Ink::CAB : Ink::DUST), a == FUND ? "INVESTMENT" : "SAVINGS");
      ink.text(FN_CAPS, 15, X + cw - 18, Y + 24, C(Ink::PAPER, .85f), a == FUND ? "ABOUT 2% A DAY" : "1% A DAY", 1);
      ink.fit(FN_CAPS, 34, X + 18, Y + 60, C(Ink::PAPER), "$" + commas(has[a]), cw - 36);
      if (grown[a]) ink.fit(FN_BODY, 17, X + 18, Y + 91, C(grown[a] < 0 ? 0xf08a6a : 0x7af08a), sign(grown[a]) + " since your last visit", cw - 36);
      else ink.text(FN_BODY, 17, X + 18, Y + 91, C(Ink::DUST), has[a] ? "Nothing new since your last visit" : "Empty");
      float q = Y + 120;
      const float room = a == FUND ? cw - 150 : cw - 36;
      for (auto &l : ink.wrap(FN_BODY, 16, a == FUND ? "A good day brings up to 8%, a bad day costs up to 4%. It can shrink, but never to nothing." : "Grows every day and never shrinks.", room))
        if (q < Y + ch - 8) ink.text(FN_BODY, 16, X + 18, q, C(0xc9c2ae), l), q += 21;
      if (a != FUND) continue;
      const float bx = X + cw - 114, mid = Y + ch - 44, k = 44.f / HIGH;  // the last days, today at the right
      ink.box(bx, mid, WEEK * 14 - 2.f, 1.5f, 0, C(Ink::DUST, .7f));
      for (int i = std::max(0, WEEK - days); i < WEEK; i++) {
        const float t = std::max(2.f, fabsf(week[i] * k));
        ink.box(bx + i * 14, week[i] < 0 ? mid + 1.5f : mid - t, 11, t, 2, C(week[i] < 0 ? 0xf08a6a : 0x7af08a));
      }
      ink.text(FN_BODY, 13, bx + WEEK * 7, Y + ch - 13, C(Ink::DUST), days ? fmt("last day %+.1f%%", week[WEEK - 1] / 10.) : std::string("last days"), 0);
    }
    float q = y + 74 + ch + 14;
    const float rh = std::min(36.f, (y + h - 40 - q) / ROWS);
    static const char *what[] = {"Amount", "PUT IN", "TAKE OUT", "PUT EVERYTHING IN", "TAKE EVERYTHING OUT"};
    for (int i = 0; i < ROWS; i++, q += rh) {
      const bool on = i == row;
      const float m = q + rh * .5f;
      ink.box(x + 28, q + 1.5f, w - 56, rh - 3, 6, C(on ? Ink::CAB : 0x24222a));
      const vec4 c = C(on ? Ink::NIGHT : Ink::PAPER);
      ink.text(FN_CAPS, 17, x + 42, m + .5f, c, i == AMOUNT ? "AMOUNT" : what[i]);
      if (i == AMOUNT) {
        const float bw = 190, bx = x + w - 28 - bw;
        ink.text(FN_CAPS, 18, bx + bw * .5f, m + .5f, c, "$" + commas(amount()), 0);
        for (int s : {0, 1}) {
          ink.icon(IC_CHEV, bx + (s ? bw - 18 : 18), m, 13, c, Ink::Fx(), (s ? 1 : -1) * PI / 2);
          spot(bx + s * bw * .5f, q, bw * .5f, rh, s ? MORE : LESS);
        }
      } else
        ink.text(FN_CAPS, 18, x + w - 44, m + .5f, can(i) ? c : C(on ? 0x6a5a20 : 0x6a665c), "$" + commas(can(i)), 1);
      spot(x + 28, q, w - 56, rh, i);
    }
    if (!note.empty()) ink.fit(FN_BODY, 17, x + 30, std::min(q + 17, y + h - 14), C(good ? 0xc9c2ae : 0xff8a6a), note, w - 60);
  }
};
static Bank bank;

const std::vector<Bank::At> &Bank::all() {
  static const std::vector<At> none, london = {  // from the middle of the city outwards, as the script word bank=-1 finds them
      {-5.4f, -55.2f, "WESTERN COUNTIES BANK"}, {31.3f, 114.5f, "BLACKFRIARS BANK"}, {192.0f, -95.2f, "FOREST CITY SAVINGS"},
      {-143.0f, -172.6f, "BLACKFRIARS BANK"}, {-94.0f, -217.2f, "BLACKFRIARS BANK"}, {216.0f, -285.8f, "THAMES TRUST"},
      {260.3f, -249.3f, "WESTERN COUNTIES BANK"}, {332.9f, -147.8f, "THAMES TRUST"}, {314.7f, 184.5f, "BANK"},
      {366.9f, -9.2f, "RIDOUT STREET BANK"}, {395.4f, -112.0f, "FOREST CITY SAVINGS"}, {483.5f, -124.1f, "FOREST CITY SAVINGS"},
      {-75.7f, -674.7f, "FOREST CITY SAVINGS BANK"}, {-259.8f, -1352.6f, "RIDOUT STREET BANK"}, {-217.8f, 1420.0f, "BLACKFRIARS SAVINGS BANK"},
      {1701.3f, -681.4f, "WORTLEY CREDIT CO."}, {1926.2f, -421.1f, "BLACKFRIARS SAVINGS BANK"}, {-1841.9f, -720.6f, "FOREST CITY SAVINGS"},
      {-2238.6f, -580.1f, "THAMES TRUST"}, {2255.9f, -899.7f, "FOREST CITY SAVINGS BANK"}, {891.2f, -2595.2f, "WORTLEY CREDIT CO."},
      {-959.0f, 2614.1f, "THAMES TRUST"}, {1472.1f, 2402.5f, "FOREST CITY SAVINGS"}, {-878.6f, 2710.5f, "RIDOUT STREET BANK"},
      {-891.4f, -2743.4f, "FOREST CITY SAVINGS"}, {2886.2f, 372.5f, "BANK OF COVENT"}, {-1153.2f, -2769.7f, "BUFF BRICK SAVINGS BANK"},
      {690.9f, -2965.0f, "RIDOUT STREET BANK"}, {-928.2f, 2932.0f, "BLACKFRIARS BANK"}, {679.4f, -3076.9f, "RIDOUT STREET BANK"},
      {673.4f, -3152.1f, "BLACKFRIARS BANK"}, {1438.7f, 2964.7f, "THAMES TRUST"}, {-3336.6f, -67.2f, "BANK OF COVENT"},
      {-3381.5f, -50.9f, "THAMES TRUST"}, {-3407.7f, -91.1f, "BLACKFRIARS BANK"}, {-3463.4f, -98.1f, "BANK"},
      {3119.3f, -2583.3f, "RIDOUT STREET BANK"}, {4183.7f, -47.3f, "BUFF BRICK SAVINGS BANK"}, {4556.9f, 635.3f, "WESTERN COUNTIES BANK"},
      {-3327.8f, 3187.9f, "WESTERN COUNTIES BANK"}, {4021.9f, 2385.7f, "FOREST CITY SAVINGS"}, {4688.3f, 643.8f, "FOREST CITY SAVINGS"},
      {2947.0f, -3755.0f, "WESTERN COUNTIES BANK"}, {2796.6f, -3908.1f, "THAMES TRUST"}, {1894.9f, 4421.7f, "BUFF BRICK SAVINGS BANK"},
      {1730.4f, 4553.0f, "WESTERN COUNTIES BANK"}, {-4336.5f, -2206.3f, "FOREST CITY SAVINGS"}, {2752.1f, -4061.5f, "FOREST CITY SAVINGS"},
      {1933.6f, 4518.1f, "FOREST CITY SAVINGS BANK"}, {-4472.4f, -2331.3f, "BANK OF COVENT"}, {-4491.7f, -2387.5f, "BLACKFRIARS BANK"},
      {-3246.6f, 3928.2f, "WORTLEY CREDIT CO."}, {-2497.7f, -4613.7f, "WESTERN COUNTIES BANK"}, {-1965.4f, -4864.7f, "WESTERN COUNTIES BANK"},
      {-2092.0f, -4866.5f, "BANK OF COVENT"}, {-2659.0f, -4608.6f, "FOREST CITY SAVINGS"}, {4982.8f, -1975.9f, "BLACKFRIARS BANK"},
      {-2125.6f, -4924.0f, "THAMES TRUST"}, {-2241.9f, -4919.5f, "RIDOUT STREET BANK"}, {-2253.9f, -4985.1f, "BLACKFRIARS BANK"},
      {-2824.0f, -4791.0f, "SOHO CREDIT CO."}, {-2780.6f, -4821.0f, "FOREST CITY SAVINGS BANK"}, {-2528.5f, 5003.8f, "BANK OF COVENT"},
      {1119.9f, 5509.9f, "FOREST CITY SAVINGS"}, {-349.3f, -5611.7f, "BLACKFRIARS BANK"}, {5184.2f, 2271.0f, "THAMES TRUST"},
      {-2620.7f, 5020.3f, "FOREST CITY SAVINGS"}, {-2667.4f, -4996.3f, "BANK"}, {-506.3f, -5686.7f, "BLACKFRIARS SAVINGS BANK"},
      {-5739.3f, 838.2f, "WESTERN COUNTIES BANK"}, {-5733.2f, 885.5f, "WESTERN COUNTIES BANK"}, {-2567.2f, 5316.7f, "BLACKFRIARS BANK"},
      {-5832.2f, 943.2f, "THAMES TRUST"}, {-5894.5f, 589.9f, "RIDOUT STREET BANK"}, {-2548.0f, 5428.1f, "RIDOUT STREET BANK"},
      {1962.8f, 5667.5f, "RIDOUT STREET BANK"}, {5607.7f, -2227.1f, "BANK OF COVENT"}, {-2515.7f, 5620.1f, "SOHO CREDIT CO."},
      {-6086.4f, 971.3f, "FOREST CITY SAVINGS"}, {5855.2f, -2267.6f, "FOREST CITY SAVINGS BANK"}, {5890.1f, -2348.3f, "WESTERN COUNTIES BANK"},
      {6027.4f, -2399.0f, "FOREST CITY SAVINGS"}, {6094.1f, -2289.7f, "RIDOUT STREET BANK"}, {-3218.8f, -6112.5f, "FOREST CITY SAVINGS"},
      {2746.7f, 6437.7f, "FOREST CITY SAVINGS BANK"}, {-6731.5f, 2697.7f, "FOREST CITY SAVINGS"}, {-6779.6f, 2671.7f, "THAMES TRUST"},
      {3458.0f, 6482.1f, "BUFF BRICK SAVINGS BANK"}, {-5260.6f, 5234.1f, "FOREST CITY SAVINGS BANK"}, {-6609.7f, 3431.2f, "BLACKFRIARS BANK"},
      {-6756.5f, -3188.8f, "BLACKFRIARS BANK"}, {-5346.1f, 5248.4f, "WESTERN COUNTIES BANK"}, {-6850.8f, -3154.5f, "THAMES TRUST"},
      {-5459.5f, 5358.7f, "FOREST CITY SAVINGS"}, {-7153.9f, -2744.4f, "RIDOUT STREET BANK"}, {-7141.2f, -2967.1f, "WESTERN COUNTIES BANK"},
      {-4075.0f, 8231.4f, "BLACKFRIARS BANK"},
  };
  return gTown.on && gTown.file == "london-on" ? london : none;
}
