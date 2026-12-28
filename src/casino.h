#pragma once
// ============================================================================
//  11d. CASINO
//     Slots, blackjack and roulette in the hall of kit_casino.inc, for the
//     money in his pocket. E sits down; from then on the keys are the game's
//     until he gets up. Odds are those of the real things, a little against him.
// ============================================================================

       long sportsRefund();  // sports.h: what he has put into the hat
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

  static const Kit::Ward *hall();




  long refund();




  static long stakes(int game, int i);



  int game() const;
  long bid() const;

  // ---- slots: three reels of twenty stops. Pays back about nine tenths ----
  enum { SY_SEVEN, SY_BRIDGE, SY_GOOSE, SY_LEAF, SY_SQUIRREL, SY_NONE };
  static int stop(int k);
  static int slotPays(const int *r);






  // ---- roulette, with two zeros as it is here ----
  static constexpr int BETS = 47;
  static bool red(int n);





  static std::string pocket(int n);
  static std::string betName(int b);



  static int wheelPays(int b, int n);






  // ---- blackjack: she stands on every 17, a blackjack pays three to two ----
  static int count(const std::vector<int> &c);




  int card();
  void over(long back, const std::string &what);










  void settle();







  void deal();






  void go();

















  void stand();


  void twice();





  void leave();




  // While he sits the keys belong to the game. True: nothing else is to see them.
  bool keys(const Input &in);

















  void step(float dt);





















































  // ---- what he sees of it ----
  static void suit(float x, float y, float s, int k, vec4 c);










  static void cardAt(float x, float y, int k);









  void sit(float x, float y, float w, float h);







  void draw(bool over_);







































































  static float sq_(float a);
  // What the machines and tables pay back in the long run, for the log.
  void odds();













};
extern  Casino casino;
