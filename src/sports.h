#pragma once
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
  static bool on(int k);



  virtual ~Sport();
  virtual void idle(float dt) = 0;                   // every tick while he does not play: who is about, and the question whether he will
  virtual void play(const Input &in, float dt) = 0;  // every tick while he does. Moves hero
  virtual void leave() = 0;                          // puts him back on his feet, at any moment
  virtual Skel body() const = 0;
  virtual bool view(View &v, float yaw, float pitch, int mode, const Snap &s) = 0;  // from s, which lies between two ticks
  virtual void frame(SportFrame &f) = 0;             // what is seen in this tick. f.n 0: nothing
  virtual void show();                             // over the picture
  virtual std::vector<KeyRow> keys() const = 0;
  // Who is to be beaten at it, below 0: nobody. And whether it can be played at this time of the year.
  virtual int sort() const;
  virtual const std::vector<Rival> *rivals() const;
  virtual const char *where() const;
  virtual bool season() const;
};

struct Sports {
  Sport *now = nullptr;
  std::vector<Sport *> all;
  // ---- kept in the save: of each kind the rung he stands on, games won, the day of the next rematch, his best ----
  static constexpr int KEEP = Sport::KINDS * 4;
  int kept[KEEP] = {};
  int &rung(int k);
  int &won(int k);
  int &again(int k);
  int &best(int k);

  // ---- who they are ----
  static const int LOOKS = 64;
  Look looks[LOOKS];
  int nlook = 0;
  int cast(Look l);





  static Look person(uint32_t seed, int fem = -1, bool runs = false);












  // ---- stakes ----
  static long stake(int i);



  int bet = 1;
  long pot = 0;  // his own part, already out of his pocket
  bool ante(long d);




  // The end of a match against rung k of the ladder l.
  void settle(int kind, const std::vector<Rival> &l, int k, bool win, const std::string &score, const char *trophy);




























  int facing(int kind, const std::vector<Rival> &l);
  bool champion(int kind, const std::vector<Rival> &l);

  // ---- the question at the ground ----
  // True when he has just said yes. what: "play Gord, first to five".
  bool ask(const std::string &what, bool bets = true, long fee = 0);









  void settleBack();



  static  float let ;  // a job that wants him to play sets this to .5 in every tick: matches are offered although it runs
  static bool free();  // a fade to its end: a second one is not taken
  static bool alone();




  void begin(Sport *s);






  void end(vec3 p, float yaw);





  // Back to the street, in the dark. Kept until the fade is taken: one that is still running would swallow it, and he would never get away.
  std::function<void()> off;
  void away(std::function<void()> f);
  void quit();






  void reset(const int *k);







  // Whoever lost the trophy wants it back: said once a day, from that day on.
  int told = -1;
  float tellT = 0;
  void remind(float dt);











  static  void (*test)() ;      // for tests: called first in every tick
  static  void (*bot)(Input &) ;  // for tests: somebody else has the keys
  // ---- once a tick ----
  void keys(Input in);









  void step(float dt);
































  Sport *busy = nullptr;  // whose people are about although he does not play, set by idle()
  float viewT = 0;
  long lastTick = -1;  // when he last played, in ticks of the recording: clips do not know the others, the ball or the sled
  float seenT = 0;
  float since(const Snap &s);





  // ---- seen, also in a replay ----
  static const long CAP = 120 * 32;
  std::vector<SportFrame> ring;
  long n = 0;
  static vec3 grip(const Skel &k, int q);





  static void bladeUnder(MB &m, const Skel &k, int q);








  static void stick(MB &m, vec3 a, vec3 b, vec3 n);



















  void (*fishOf)(MB &, vec3, vec3, int) = nullptr, (*discOf)(MB &, vec3, vec3, int) = nullptr;
  void balls(MB &m, const SportFrame &f) const;





































  static  vec3 ballAt;  // of the frame that is being drawn, for what hangs on it
  static  int ballKind ;
  std::vector<std::function<void(MB &, const SportMan &, float)>> kits;  // of the other files
  void draw(MB &b, const Snap &s, const View &v);













































  // ---- over the picture ----
  static void board(const std::string &a, const std::string &x, const std::string &y, const std::string &b, const std::string &under = "");










  static void power(float k, float lo, float hi, const char *what);







  void show(bool over);


  int sum() const;




};
extern  Sports sports;
long sportsRefund();




void sportKeys(const Input &in);
Skel sportSkel();
bool sportView(View &v, float yaw, float pitch, int mode, const Snap &s);
std::vector<KeyRow> sportRow();
