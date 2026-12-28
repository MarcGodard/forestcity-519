  // ==== towing: a deck that slides back and tips, a winch, a car on it ====
  enum { BED_UP, BED_DOWN, BED_HOOK, BED_WINCH, BED_BACK, BED_FULL, BED_TIP, BED_OFF, BED_HOME };  // full: a car on it. tip, off: down with it again
  Missions::Slot bed, cargo;
  int stage = BED_UP;
  float along = 0, from_ = 0, side_ = 0, askew = 0, rest_ = 0, bedT = 0;  // along: where the middle of the car is, on the deck as if it lay flat
  bool nose = true;                                                    // it faces the cab
  static Vehicle *wrecker();
  static bool light(const Vehicle &c);
  // A point of the middle line of the deck, `x` as on the flat deck; past its end it is on the ground behind it.
  static vec3 onDeck(const Vehicle &t, float x);







  void lay(const Vehicle &t, Vehicle &c) const;










  void letGo(bool still_);








  // Before the cars are copied or thrown out: the car on the deck stands on the ground behind the truck, and the deck is up.
  void setDown();












  static bool reachable(const Vehicle &t, const Vehicle &c, float *x = nullptr, float *side = nullptr, float *bend = nullptr);







  bool mayTow(const Vehicle &c) const;



  Missions::Slot called;

  // Nobody is in the way of what moves: the deck, and the car on the cable. Who is steps aside, and until then it waits.
  static bool clear_(const Vehicle &t, const Vehicle *c, float dt);

























  // The levers are on both sides of the truck, ahead of the wheels and a step out from all that moves. He walks there by himself; a key of his own
  // stops him, and then it all stands still until he is back, or sits in the cab. Once he is gone for good the rest runs without him.
  struct Levers {
    bool on = false;  // the work waits for him
    int side = 0, tried = 0;
    bool go = false, there = false, round = false;  // round: he is past the corner of the deck
    float t = 0, near_ = 1e9f;
  } levers;
  static vec3 leverSpot(const Vehicle &t, int side);
  static bool wayTo(const Vehicle &t, int side, float from);








  void toLevers(const Vehicle &t);





  bool atLevers(const Vehicle &t, const Vehicle *c, bool runs, float dt);




































  void towing(float dt);








































































































































  // Its nose before the winch, as long as its hind wheels are well on the deck: a long one reaches over the drum with its bumper.
  static float restOf(int kind, bool nose_);



  // The cable from the drum to the car, and the straps over its wheels: all from the snapshot, so that films and replays have them too.
  static void cables(MB &b, const Snap &s, const View &v);



  static void cableOf(MB &b, const Snap &s, const VehS &t);




































































































  static bool roomBehind(const Vehicle &t, const Vehicle &c);









  // ---- the calls ----
  struct Trouble {
    const char *what, *says;
    float hurt, pays;
    int rank, season;  // season: only in this one, -1 always
  };
  static const std::vector<Trouble> &troubles();







  struct Call {
    int what = 0, lane = -1, kind = VK_SALOON;
    vec3 at, dir;
    std::string street;
    float near_ = 0, way = 0;
    long pay = 0;
    uint32_t seed = 0;
    bool repo = false;
    int dock = 0, shop = -1;  // which compound, or the garage when it can be mended
  } call;
  std::vector<Call> calls;
  vec3 drop_;
  struct Shop {
    std::string name;
    vec2 p;  // where a car is let down: the kerb before it, which every truck can reach
  };
  static const std::vector<Shop> &shops();


























  static bool mends(const Trouble &t);
  vec2 goes(const Call &q) const;
  std::string whither() const;
  void findCalls();







































  void tower(float dt);














  void takeCall(int k);











  float hp0 = 1;
  void towJob(float dt);



































































  bool told_ = false;
  float late_ = 0;
