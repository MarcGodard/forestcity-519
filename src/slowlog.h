#pragma once
// ---- a log of slow pictures, for whoever works on the game ----
// GRIDLOCK_SLOWLOG=FILE: every picture that stumbles and every two seconds that
// run slowly get a line in FILE, with the place and what it was busy with.
// tools/slow.py reads it. Nothing is sent anywhere, and without that word
// nothing is measured.
struct SlowLog {
  static constexpr double
      SPAN = 2,
      FAIR = 1000 / 55.; // slower than 55 a second over a span: a slow stretch
  FILE *f = nullptr;
  std::string busy; // the parts of the slowest picture of this span
  int set = 0;      // the option "Picture", see Front::sharp
  double soft = 0;  // sharpness, summed over the minute
  double secs = 0, minute = 0, cpu = 0, card = 0, sharp = 0, usual = 0,
         worst = 0, last = -9;
  int n = 0;
  std::vector<float> all;
  SlowLog() {
    const char *p = getenv("GRIDLOCK_SLOWLOG");
    if (!p || !(f = fopen(p, "a")))
      return;
    fprintf(f, "{\"kind\":\"start\",\"at\":\"%s\",\"build\":\"%s %.7s\"}\n",
            clock_().c_str(), GAME_VERSION, GAME_BUILD);
    fflush(f);
    Cost::on = true;
  }
  static std::string clock_();

  static std::string word(std::string s);

  static std::string parts();

  static double load();

  void line(const char *kind, double ms, double cpu_, double card_,
            const std::string &parts_, int w, int h, double hz);

  // One was shown, d ms after the one before. on: he plays
  void picture(double t, double d, double cpu_, double card_, bool on, int w,
               int h, double hz);
};
