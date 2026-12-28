#pragma once
// ============================================================================
//  STEERING WHEELS
//     Pedals, shifters and buttons mean what the player has told the game on
//     the page STEERING WHEEL (front.h). Kept beside the saved game in a file
//     of its own, one part for each wheel, since it belongs to the desk and
//     not to the story. Also what the motor of the wheel is told to do.
// ============================================================================

struct Rims {
  enum Fn {
    RF_STEER, RF_GAS, RF_BRAKE, RF_CLUTCH, RF_HAND,                                                                      // axes; the handbrake may be a button
    RF_UP, RF_DOWN, RF_R, RF_1, RF_2, RF_3, RF_4, RF_5, RF_6, RF_7,                                                           // gears
    RF_OK, RF_BACK, RF_ENTER, RF_HORN, RF_CAM, RF_LOOK, RF_MAP, RF_PAUSE, RF_LEFT, RF_RIGHT, RF_RADIO, RF_RESET, RF_N  // buttons
  };
  static const char *word(int f);



  struct Bind {
    std::string dev;
    int kind = 0, at = 0;               // 1 axis, 2 button
    float from = 0, mid = 0, to = 0;    // steering: all the way left, straight, all the way right. Pedals: let go, -, pressed
    explicit operator bool() const;
  };
  struct Setup {
    std::string dev;  // of the wheel itself
    Bind b[RF_N];
    int turns = 900, lock = 900, dead = 0, slack = 3, curve[3] = {}, force = 60, sign = 0;  // degrees from end to end, and at which the car's wheels are; percent; sign: which way the motor pulls, 0 not tried yet
    int clutch = 0, stall = 0;
    bool guess = false;  // guess: from the list below, not from the player
  };
  std::deque<Setup> all;  // cur points into it
  Setup *cur = nullptr;
  bool on = false, shake = true;  // on: driven with last. shake: pads may
  std::string said;
  float saidT = 0;
  std::string file;
  PlatRim dev[6];
  int n = 0;

  // ---- file ----
  void open(const std::string &dir);






















  void save();















  struct Number {
    const char *w;
    int *v, lo, hi;
  };
  static std::vector<Number> numbers(Setup &s);




  // ---- what is plugged in ----
  const PlatRim *find(const std::string &k) const;




  void tell(const std::string &s);
  // Pedals of wheels whose axes are known, so that they drive before anything is set up. Numbers are evdev's: 0 X, 1 Y, 2 Z, 5 RZ, 6 THROTTLE.
  static bool guess(const PlatRim &d, Setup &s);















  Setup &setup();





  float raw(const Bind &b, float none) const;





  // A pedal says nothing true until it has moved once: some wheels report the middle until then.
  bool awake(const Bind &b) const;




  float pedal(int f) const;








  float turn() const;





  float steer() const;




  bool down(int f) const;
  bool hit(int f) const;




  void startOver();







  // As the mouse or the keys of the page set it
  void changed();



  bool lever() const;





  // One picture's worth, after the pads. Returns true when something was touched.
  bool step(Input &in, bool *want, float dt, const Pads::Where &w, bool here, bool *lost, int veh);


























































































  void keys(int k);



  // ---- finding out which is which ----
  int listen = -1;          // what the player is asked for
  std::vector<int> then;    // and after it
  bool tryLast = false;     // and then the motor
  std::string ask() const;









  void hearFor(std::vector<int> what);











  void stopHearing();



  void skip();




  void got(const Bind &b);




















  void hear(float dt);




































  // ---- force ----
  // Trying the motor: a gentle pull to one side, and which way the wheel went. Until that is known nothing else pulls, since a spring the wrong way round tears
  // the wheel to its end instead of holding it.
  float tryT = -1, tryAll = 0, tryFrom = 0;
  std::string tryNote;
  const PlatRim *motor() const;



  void tryForce();



  bool trying(float dt);

























  // pull: what the front wheels do to the hands, about -1..1, positive to the right. live: he is driving. Comes in over a second and a half and goes at once.
  void force(float pull, float damp, bool live, float dt);
















  float out = 0, gain = 0, spin = 0, spinAt = 0;  // spin: ways from the middle to the end a second

 private:
  int ids[6] = {}, inVeh = -1, seq = 1, phase = 0, pickD = -1, pickA = -1;
  uint64_t moved[6] = {};
  float first[6][PlatRim::AXES] = {}, lo[6][PlatRim::AXES] = {}, hi[6][PlatRim::AXES] = {}, base[6][PlatRim::AXES] = {}, last[6][PlatRim::AXES] = {};
  float markTurn = 0, heardT = 0, quietT = 0, quietV = 0;
  bool leftIsLow = true, byLever = true, stale[RF_N] = {};
};
extern  Rims rims;
