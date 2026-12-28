#pragma once
// ============================================================================
//  16d. RACING AT THE SPEEDWAY
//     Friday nights from May to September: the lamps burn, he signs in at the
//     shed in the infield, brings a late model or rents the house car, turns
//     two laps against the clock, runs a heat of 8 laps and a feature of 20,
//     and is paid by where he comes in. The others drive the same car by the
//     same physics (driveCar in crash.h) with their own eyes for a gap: they
//     lift, run high or low, lean on each other, push too hard and spin. On all
//     other days, ten to eight, the track is open for laps with a clock.
//     Who does not sign in sees the same show from the stands.
//     Everybody else's half of a race among friends: llm-wiki/speedway.md.
// ============================================================================
       int crewPaint();  // tale_oval.h: the race car his crew brings along, as a number of RACER, or -1
struct Speedway {
  enum Stage { IDLE, OPEN, WARM, QUALI, WAIT, PACE, GREEN, CAUTION, OVER };
  enum Flag { F_NONE, F_GREEN, F_YELLOW, F_WHITE, F_CHECKER };
  static constexpr int FIELD = 16, HEAT = 8, HEAT_LAPS = 8, LAPS = 20;
  static constexpr long FEE = 60, RENT = 240, BEND = 500, PRACTICE = 90;
  static constexpr float OUT_S = 104, OUT_LEFT = 6.5f;  // where the way out of the pits meets the track, north of the pit wall
  static constexpr float GONE = 99;  // to the left of the line: towed away
  static constexpr float PACE_V = 23, HOT = 1.58f;  // metres a second behind the pace car; side grip of the best driver's car, see profile()
  static constexpr vec2 SHED{-13710, 5932};  // before the long side of the technical shed
  struct Entry {
    int paint = 0, car = -1, hint = -1, laps = -1, place = 0, grid = 0;
    uint32_t gen = 0;
    bool you = false, out = false, home = false, spun = false;
    float skill = .8f, s = 0, left = 0, lapT = 0, last = 0, best = 0, quali = 0, t = 0;  // t: when he finished
    float lane = 0, want = 0, think = 0, nerve = 1, push = 0, snap = 0, stopT = 0, wrong = 0, mu = HOT, thr = 0, wave = 0, slow = 0, cap = 0;  // cap: never faster than this, 0: as fast as he can
    float prog() const;
  };
  Stage stage = IDLE;
  Flag flag = F_NONE;
  std::vector<Entry> e;
  std::vector<int> order;  // as they run
  int laps = 0, session = 0, showDay = -1;  // session: 1 heat, 2 feature
  float t = 0, flagT = 0, clean = 0, cheerT = 0, stuck = 0, outT = 0, paceLeft = 0, pitT = 0, light = 0, told = 0;
  int pace = -1, crew = -1;
  float led = 0, inT = 0;  // metres behind the pace car since it came out; seconds since it went in
  std::vector<uint32_t> ours;  // cars that were put here: none of them is his own, wherever he takes it
  uint32_t paceGen = 0;
  float paceS = 0, paceV = 0, paceLane = 0;
  bool lost = false, paceIn = false, renting = false, signedIn = false, last_ = false;
  long won = 0, paid = 0;  // paid: fee and rent, his again until there is a result for them
  int sector = -1;
  // his own, in the save
  float best = 0;             // seconds for a lap, in a late model
  int starts = 0, wins = 0, top = 0, day = 0, ahead8 = 0;  // day: the last race night he took part in; ahead8: in its feature 1 before number 8, 2 behind her, 0 no telling
  // his clock on open days
  float lapT = 0, lap = 0, lapBest = 0, prevS = 0, off = 0;
  int hint = -1;
  bool rolling = false;
  Rng r{519};

  // ---- when ----
  static bool here();
  static bool season(int d);




  static bool raceDay(int d);
  static constexpr float FROM = 17, TILL = 21.5f;  // sign in, hours
  static bool dry();
  static bool night();
  static bool openHours();
  bool racing() const;
  Vehicle *car(Entry &q) const;
  Entry *me();




  bool owns(int id, uint32_t gen) const;






  // ---- how fast one can go: along the line and beside it, for so much grip ----
  static constexpr int OFFS = 6;
  static float offAt(int k);
  struct Profile {
    float mu = 0, lap = 0;
    std::vector<float> v[OFFS];
  };
  std::map<int, Profile> prof;  // by grip in hundredths
  const Profile &profile(float mu);




































  float limit(const Profile &p, float s, float off) const;












  // Two abreast: the line hugs the wall down the straights and the grass in the turns, so whoever is outside keeps to the wall there and runs high here.
  static float abreast(float s, bool outside);





  // ---- cars on the track ----
  int put(int kind, float s, float off, vec3 col, float v);

















  void clearField(bool all = true);









  // Moves his car to a place on the track, standing or rolling.
  void seat(Vehicle &c, float s, float off, float v);











  void enter(int id);










  // ---- the evening ----
  void field(bool withHim);




















  // The grid of a session, two by two, already rolling behind the pace car on the back stretch.
  void line(int which);










































  // ---- at the wheel ----
  float gapTo(const Entry &a, float s) const;






  static float p_bend(float s);




  // Place of whoever runs next before him behind the pace car, wherever that is.
  float nextTo(const Entry &q, float &room_) const;









  struct Near {
    float ds, dl, v, brakes;  // brakes: metres a second he will have lost by the time one sees it
    bool dead;
  };
  void drive(Entry &q, float dt);





































































































































  // Somebody who laps alone, not in e: his Entry needs car, gen, mu, skill and cap. Every tick before the cars move, while nobody races.
  void solo(Entry &q, float dt);





  static float V2(const Vehicle &c);
  void drivePace(float dt);


































  // ---- race control ----
  void wave(Flag f, const char *what = nullptr, unsigned col = 0xffffff);





  static bool seated();




  static bool nearby(float r);
  void cheer(float g);





  void track(float dt);


























































  void tow(Entry &q);







  void caution();






  const Entry *leader() const;




  void lead();











  void finish();
























  void leave(bool said = true);























  long owed() const;  // what a save of this moment gives back
  void quit();




  void clear();







  // ---- signing in ----
  void desk();













































  void back();



  bool begin(bool own);




















  // ---- every tick ----
  bool robot = false;  // a test drives his car as well
  bool guest = false, booked = false;  // booked: a story has the track, said anew every tick
  float guestS = 0, guestLeft = 0, guestV = 0;
  void steer(float dt);
















  void step(float dt);




























































































































































  bool onTrack(const Entry &a) const;
  // His clock whenever the track is open, in whatever he drives.
  void clock(float dt);





























  // One line in the evening of a race, wherever he is: the radio of a car, or the phone.
  int saidDay = -1;
  void tell();







  // ---- what is to be seen beside the cars ----
  void draw(MB &b, const View &v);





























































































  // People on the benches: seated stand-ins, most of them on race nights, a handful of friends and crew on open days.
  static float full();
  void crowd(const View &v);







































  // People on the benches close by, near and middle detail: hands on their knees, arms folded, a cup in the hand, elbows on their knees, or up and shouting.
  static constexpr int SEATED = 16, SITTERS = 20;
  static const GpuMesh *sitter(int m_, bool &made);
































  // Somebody on a bench as one sees him from across the track: about 150 triangles, hips at the origin. The second half of them stand.
  static constexpr int FANS = 16;
  static const GpuMesh *fan(int n);
































  // Position, laps and times at the edge of the picture; the order of the first ten when he races.
  void show(bool help);










































};
extern  Speedway speedway;
