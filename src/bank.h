#pragma once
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
  static constexpr long MOST = 10000000,
                        POCKET =
                            999999999; // of one account; of cash, see SaveData.
                                       // A long of Windows ends at 2147483647
  static constexpr int RATE = 10, LOW = -40, HIGH = 80,
                       WEEK =
                           7; // tenths of a percent a day; the fund goes from
                              // LOW to HIGH, all alike, on average 2 percent
  static constexpr float PLAY = 600;
  // ---- kept in the save ----
  long has[2] = {}, grown[2] = {},
       ever = 0;         // grown: since he last stood at the counter
  int own = 0, real = 0; // the dates that are paid
  float rest = 0;        // seconds of play before the next day counts
  int luck = 0; // of the next day: reading an old save again does not change it
  int week[WEEK] = {}, days = 0; // how the fund did, today last

  static int turned;  // scripts turn the clock of the computer with it, in days
  static int today(); // London, without its summer hour
  struct At {
    float x, z;
    const char *name;
  };
  static const std::vector<At> &all();
  void init() const;

  int roll();

  long add(int a, int tenths);

  void pay(int n);

  static long clamp_(long v);
  static std::string sign(long v);
  // Every tick of play. own_: the date of his own game, also while he is in a
  // shared world.
  void step(float dt, int own_, int real_);

  // ---- the page ----
  std::string name = "THE BANK";
  int row = 0, acc = SAFE_, sum = 2;
  std::string note;
  bool good = true, seen = false;
  enum { AMOUNT, IN, OUT, ALL_IN, ALL_OUT, ROWS, CARD = 10, LESS = 20, MORE };
  static constexpr int SUMS = 11;
  long amount() const;

  void open(const std::string &n);

  void close();

  long can(int does) const;

  void move(int does);

  // True: leave. hit, over: what the mouse has clicked and lies on, -1 nothing.
  bool steer(int dx, int dy, bool ok, bool esc, int hit, int over);

  template <class F>
  void draw(float x, float y, float w, float h, F &&spot) const {
    const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    ink.fit(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), name, w * .5f);
    ink.text(FN_CAPS, 18, x + w - 124, y + 32.5f, C(Ink::PAPER),
             "IN YOUR POCKET  $" + commas(hero.cash), 1);
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    const float cw = (w - 56 - 16) / 2, ch = std::min(206.f, h - 270);
    for (int a : {SAFE_, FUND}) {
      const float X = x + 28 + a * (cw + 16), Y = y + 74;
      const bool on = a == acc;
      ink.box(X, Y, cw, ch, 9, C(on ? Ink::CAB : 0x34313b));
      ink.box(X + 2.5f, Y + 2.5f, cw - 5, ch - 5, 7,
              C(on ? 0x2a2730 : 0x1d1b22));
      spot(X, Y, cw, ch, CARD + a);
      ink.text(FN_CAPS, 17, X + 18, Y + 24, C(on ? Ink::CAB : Ink::DUST),
               a == FUND ? "INVESTMENT" : "SAVINGS");
      ink.text(FN_CAPS, 15, X + cw - 18, Y + 24, C(Ink::PAPER, .85f),
               a == FUND ? "ABOUT 2% A DAY" : "1% A DAY", 1);
      ink.fit(FN_CAPS, 34, X + 18, Y + 60, C(Ink::PAPER), "$" + commas(has[a]),
              cw - 36);
      if (grown[a])
        ink.fit(FN_BODY, 17, X + 18, Y + 91,
                C(grown[a] < 0 ? 0xf08a6a : 0x7af08a),
                sign(grown[a]) + " since your last visit", cw - 36);
      else
        ink.text(FN_BODY, 17, X + 18, Y + 91, C(Ink::DUST),
                 has[a] ? "Nothing new since your last visit" : "Empty");
      float q = Y + 120;
      const float room = a == FUND ? cw - 150 : cw - 36;
      for (auto &l :
           ink.wrap(FN_BODY, 16,
                    a == FUND ? "A good day brings up to 8%, a bad day costs "
                                "up to 4%. It can shrink, but never to nothing."
                              : "Grows every day and never shrinks.",
                    room))
        if (q < Y + ch - 8)
          ink.text(FN_BODY, 16, X + 18, q, C(0xc9c2ae), l), q += 21;
      if (a != FUND)
        continue;
      const float bx = X + cw - 114, mid = Y + ch - 44,
                  k = 44.f / HIGH; // the last days, today at the right
      ink.box(bx, mid, WEEK * 14 - 2.f, 1.5f, 0, C(Ink::DUST, .7f));
      for (int i = std::max(0, WEEK - days); i < WEEK; i++) {
        const float t = std::max(2.f, fabsf(week[i] * k));
        ink.box(bx + i * 14, week[i] < 0 ? mid + 1.5f : mid - t, 11, t, 2,
                C(week[i] < 0 ? 0xf08a6a : 0x7af08a));
      }
      ink.text(FN_BODY, 13, bx + WEEK * 7, Y + ch - 13, C(Ink::DUST),
               days ? fmt("last day %+.1f%%", week[WEEK - 1] / 10.)
                    : std::string("last days"),
               0);
    }
    float q = y + 74 + ch + 14;
    const float rh = std::min(36.f, (y + h - 40 - q) / ROWS);
    static const char *what[] = {"Amount", "PUT IN", "TAKE OUT",
                                 "PUT EVERYTHING IN", "TAKE EVERYTHING OUT"};
    for (int i = 0; i < ROWS; i++, q += rh) {
      const bool on = i == row;
      const float m = q + rh * .5f;
      ink.box(x + 28, q + 1.5f, w - 56, rh - 3, 6, C(on ? Ink::CAB : 0x24222a));
      const vec4 c = C(on ? Ink::NIGHT : Ink::PAPER);
      ink.text(FN_CAPS, 17, x + 42, m + .5f, c,
               i == AMOUNT ? "AMOUNT" : what[i]);
      if (i == AMOUNT) {
        const float bw = 190, bx = x + w - 28 - bw;
        ink.text(FN_CAPS, 18, bx + bw * .5f, m + .5f, c, "$" + commas(amount()),
                 0);
        for (int s : {0, 1}) {
          ink.icon(IC_CHEV, bx + (s ? bw - 18 : 18), m, 13, c, Ink::Fx(),
                   (s ? 1 : -1) * PI / 2);
          spot(bx + s * bw * .5f, q, bw * .5f, rh, s ? MORE : LESS);
        }
      } else
        ink.text(FN_CAPS, 18, x + w - 44, m + .5f,
                 can(i) ? c : C(on ? 0x6a5a20 : 0x6a665c), "$" + commas(can(i)),
                 1);
      spot(x + 28, q, w - 56, rh, i);
    }
    if (!note.empty())
      ink.fit(FN_BODY, 17, x + 30, std::min(q + 17, y + h - 14),
              C(good ? 0xc9c2ae : 0xff8a6a), note, w - 60);
  }
};
extern Bank bank;
