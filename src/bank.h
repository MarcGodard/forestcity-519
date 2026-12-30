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
  enum { AMOUNT, IN, OUT, ALL_IN, ALL_OUT, ROWS, CARD = 10 };
  static constexpr int SUMS = 11;
  long amount() const {
    static const long s[SUMS] = {20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 50000, 100000};
    return s[sum];
  }
  void open(const std::string &n) {
    name = n, row = 0, seen = true, good = true;
    note = has[0] || has[1] ? "" : "Police and hospitals can only take cash from your pocket.";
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
      note = in ? hero.cash > 0 ? "This account is full at $" + commas(MOST) + "." : std::string("There is nothing in your pocket.") : has[acc] ? std::string("Your pocket is full.") : "There is nothing in this account.";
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
    if (hit >= 0 && hit < ROWS) row = hit, ok = hit != AMOUNT;
    if (hit == CARD || hit == CARD + 1) acc = hit - CARD, note.clear(), click(1.6f);
    if (dx && row == AMOUNT) sum = std::max(0, std::min(SUMS - 1, sum + dx)), click(dx > 0 ? 1.8f : 1.5f);
    else if (dx) acc ^= 1, note.clear(), click(1.6f);
    if (ok && row == AMOUNT) sum = (sum + 1) % SUMS, click(1.8f);
    else if (ok) move(row);
    return false;
  }
  void draw(float x, float y, float w) const {
    const std::string cash = "In your pocket   $" + commas(hero.cash);
    const float space = std::min(w * .4f, ink.width(FN_BODY, 18, cash));
    Menu::heading(x, y, w, name, space);
    ink.fit(FN_BODY, 18, x + w - 124, y + 32, Ink::C(Menu::WHITE), cash, space, 1);
    const float cw = (w - 48) * .5f, top = y + 74;
    for (int a : {SAFE_, FUND}) {
      const float l = x + 18 + a * (cw + 12), room = cw - 32;
      const bool fund = a == FUND, on = a == acc;
      ink.box(l, top, cw, 173, 8, Ink::C(on ? 0x10382e : Menu::DARK), {0, 0, 0, -1}, on ? 2 : 0, Ink::C(Menu::MINT));
      Menu::item(l, top, cw, 173, CARD + a);
      const auto white = Ink::C(Menu::WHITE), soft = Ink::C(Menu::SOFT);
      ink.fit(FN_CAPS, 20, l + 16, top + 24, Ink::C(on ? Menu::MINT : Menu::WHITE), fund ? "INVESTMENT" : "SAVINGS", room * .48f);
      ink.fit(FN_BODY, 18, l + cw - 16, top + 24, soft, fund ? "About 2% a day" : "1% a day", room * .48f, 1);
      ink.fit(FN_CAPS, 30, l + 16, top + 59, white, "$" + commas(has[a]), room);
      const std::string change = grown[a] ? sign(grown[a]) + " since your last visit" : has[a] ? "No change since your last visit" : "Empty";
      ink.fit(FN_BODY, 18, l + 16, top + 88, grown[a] ? Ink::C(grown[a] < 0 ? Menu::CORAL : Menu::MINT) : soft, change, room);
      if (!fund) {
        ink.fit(FN_BODY, 18, l + 16, top + 120, white, "Grows every day.", room);
        ink.fit(FN_BODY, 18, l + 16, top + 144, white, "Never loses money.", room);
        continue;
      }
      const float text = room - (days ? 112 : 0);
      ink.fit(FN_BODY, 18, l + 16, top + 120, white, "-4% to +8% daily.", text);
      ink.fit(FN_BODY, 18, l + 16, top + 144, white, "Never drops to zero.", text);
      if (!days) continue;
      const float bx = l + cw - 112, mid = top + 130;
      ink.box(bx, mid, 96, 1, 0, soft);
      for (int i = std::max(0, WEEK - days); i < WEEK; i++) {
        const float t = std::max(2.f, fabsf(week[i] * .33f));
        ink.box(bx + i * 14, week[i] < 0 ? mid + 1 : mid - t, 11, t, 2, Ink::C(week[i] < 0 ? Menu::CORAL : Menu::MINT));
      }
      ink.fit(FN_BODY, 16, bx + 48, top + 155, soft, fmt("Last day %+.1f%%", week[WEEK - 1] / 10.), 100, 0);
    }
    static const char *what[] = {"AMOUNT", "DEPOSIT", "WITHDRAW", "DEPOSIT ALL", "WITHDRAW ALL"};
    for (int i = 0; i < ROWS; i++)
      Menu::row(400 + i, x + 18, y + 261 + i * 45, w - 36, 40, row == i, what[i],
                "$" + commas(i == AMOUNT ? amount() : can(i)), i == AMOUNT ? Menu::STEP : Menu::ACTION);
    ink.fit(FN_BODY, 18, x + 24, y + 506, Ink::C(good ? Menu::SOFT : Menu::CORAL), note, w - 48);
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
      {4183.7f, -47.3f, "BUFF BRICK SAVINGS BANK"}, {4556.9f, 635.3f, "WESTERN COUNTIES BANK"},
      {-3327.8f, 3187.9f, "WESTERN COUNTIES BANK"}, {4021.9f, 2385.7f, "FOREST CITY SAVINGS"}, {4688.3f, 643.8f, "FOREST CITY SAVINGS"},
      {2947.0f, -3755.0f, "WESTERN COUNTIES BANK"}, {2796.6f, -3908.1f, "THAMES TRUST"}, {1894.9f, 4421.7f, "BUFF BRICK SAVINGS BANK"},
      {1730.4f, 4553.0f, "WESTERN COUNTIES BANK"}, {-4336.5f, -2206.3f, "FOREST CITY SAVINGS"}, {2752.1f, -4061.5f, "FOREST CITY SAVINGS"},
      {1933.6f, 4518.1f, "FOREST CITY SAVINGS BANK"},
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
