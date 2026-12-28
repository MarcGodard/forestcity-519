#pragma once
// ============================================================================
//  20. HUD
//      Everything over the picture while the game runs. Crate stencil for
//      figures and titles, marker pen for tricks, road-sign letters for
//      places, taxi yellow for what matters. Each corner lays itself out from
//      top to bottom or bottom to top, so nothing lands on anything else.
// ============================================================================

// ---- what every key does, by what the player is doing ----
enum Guide { GU_FOOT, GU_BOARD, GU_BMX, GU_MOTO, GU_CAR, GU_TANK, GU_FLY, GU_SWIM, GU_TAPE, GU_N };
struct KeyRow {
  const char *k, *d;
};
       std::vector<KeyRow> sportRow();  // sports.h: the keys of what he plays
struct KeyGroup {
  const char *name;
  std::vector<KeyRow> row;
};
struct KeySheet {
  const char *name;
  int icon;
  std::vector<KeyRow> brief;
  std::vector<KeyGroup> all;
};  // brief: the strip at the foot of the screen, most important first
#ifdef PORTED
extern  const char *const FULL_KEY ;
#else
static const char *const FULL_KEY = "CMD F";
#endif
const KeySheet &keySheet(int g);

































































































































































// The same list for whoever holds a pad: without what a pad has no button for.
void deckless(std::vector<KeyRow> &r);


KeySheet keySheetNow(int g);

























struct Hud {
  typedef Ink::Fx Fx;
  bool help = false;
  float helpA = 0, t = 0;
  mat4 VP;
  struct Box {
    float x, y, w, h;
  };
  std::vector<Box> busy, was;  // busy: what the HUD has covered this frame, so that speech keeps clear of it
  static vec4 C(unsigned h, float a = 1);
  static Fx ol(float w, unsigned c = Ink::NIGHT, float drop = 0);






  void take(float x, float y, float w, float h);
  bool project(vec3 p, float &x, float &y) const;








  static bool gun();
  static int guide(int mode, int veh);







  // ---- figures that roll like a meter's ----
  static float digitW(Face f, float z);




  static float roll(Face f, float z, float xr, float y, double v, vec4 c, const Fx &fx, const char *sign = "");

































  static double chase(double v, double to, float dt, double least = 24);



  static void segments(float x, float y, float w, float h, float v, int n, vec4 on, vec4 off);










  // a bar of slanted pieces

  // ---- text with keycaps in it: "Press F to get in", or [SPACE] anywhere ----
  struct Tok {
    std::string s;
    bool key;
    float w;
  };
  static bool isKey(const std::string &w, const std::string &before);












  static std::vector<std::vector<Tok>> set(float z, const std::string &s, float room);













































  static float lineW(const std::vector<Tok> &l, float z);




  static void lay(const std::vector<Tok> &l, float x, float y, float z, vec4 c, const Fx &fx = Fx());









  // ---- the strip of keys, and the whole list ----
  float strip(float cx, float y, float room, const std::vector<KeyRow> &row, float z = 12.5f);























  // Fills a box with a mode's keys in columns; returns the height used.
  static float list(int g, float x, float y, float w, float h, float z = 16, bool draw = true);








































  void sheet(int g, float a);















  // ---- the corner that says how you are doing ----
  double cash = 40, cashFrom = 40;
  float cashT = 9, hpA = 1, heatA = 0, starK = 0, coolT = 0, hurtT = 9, heatWas = 0, wantT = 9, clearT = 9, weapT = 9;
  int starsWas = 0, weapWas = 0;
  void corner(float dt);
















































































































  long gain = 0;
  float cornerY = 0, karmaA = 0;

  // ---- the instrument on the right when riding ----
  float dialA = 0, needle = 0, nameT = 9;
  int dialVeh = -1;
  uint32_t dialGen = 0;
  std::string dialName;
  // Each kind of vehicle has the instrument it would have. The place and the way round stay the same.
  struct DialFace {
    unsigned face, rim, ink, needle;
  };
  static DialFace faceOf(int kind);



















  // Figures of seven bars. x: right end, y: middle. Returns the left end.
  float lcd(float x, float y, float h, const std::string &str, vec4 c);



























  // The little computer people clip to the bars: speed, the clock, how far and how fast the legs turn.
  int tripVeh = -1;
  uint32_t tripGen = 0;
  float trip = 0, readT = 0, readV = 0, readC = 0;
  void computer(const Vehicle &c, int veh, float unit, float dt);



























  void dial(const Snap &s, float dt);





























































































  // The thermometer of the car. The snowflake lights where the tyres hold badly, and stays a while.
  float iceT = 0;
  void outside(const Vehicle &c, float x, float y, float dt);

















  // The meter on the dash of a cab: red figures behind dark glass.
  void fare(float x, float y);







  // What the sign at this road says, the way Ontario puts it. Red figures: well over it.
  void posted(const Vehicle &c, float x, float y, float now, float dt);













  // The car from above: each part takes the colour of its state.
  void shape(const Vehicle &c, float cx, float cy);




































  // ---- where you are, and what you got into ----
  int dist = -1, distNew = -1;
  std::string street, streetNew;
  float distT = 9, streetT = 9, newT = 0, askT = 0, lift = 0;
  static std::string address(const char *n, vec3 p);




  float gps = 0;  // room the next turn takes over the round map, see gps.h
  void place(const Snap &s, float dt);


























































  // ---- meters around the rider ----
  void balance(float cx, float cy, float r, float b, bool side, const char *lo, const char *hi);






















  void around(const Skater &k, const Snap &s);
















  // ---- tricks: score at the upper left, the running combo at the foot, shouts in between ----
  double shown = 0;
  float scoreA = 0, scoreT = 99, multKick = 0;
  int mult = 0;
  float score(const Skater &k, const Snap &s, float dt, float y);































  // The combo from yb upwards; returns the height it took.
  float combo(const Skater &k, float yb, float dt);






























































  // At the wheel all of it stands small in the left column: the middle is where he looks.
  static bool wheel(const Snap &s);
  float style(const Skater &k, float y);


















  float notes(const Skater &k, float y, bool all);














  void banner(const Skater &k, float y);







































  // ---- the job: task and hints at the left, figures at the top, titles and talk in the middle ----
  std::string taskSeen, tipSeen;
  float taskT = 9, taskA = 0, tipA = 0, tipIn = 0;
  std::vector<std::vector<Tok>> tipSet, hereSet;
  float task(float y, float dt);




















  // A line of advice with the keys drawn in it. done: ticks it off.
  float tip(float y, float dt, const std::string &s, float left, bool done);
























  std::string toast;
  float toastT = 9;
  int toastIcon = IC_TAPE;
  int camSeen[2] = {0, 0};
  bool musicSeen = true, seeded = false;
  std::string station, song;
  float tuneT = 9;
  void say(const std::string &s, int icon);




  float topCentre(const Snap &s, float dt);





















































































































  float bigHi = 0;      // how far to the right it may reach
  bool bigLow = false;  // the front one came up while he drove: it stays in the left column even if he stops
  const Dash::Big *big(float dt, float &q, float &a);












  float titleLow(float y, float dt);














  void title(float dt);


































  float talk(float yb, float dt);






























  // ---- first steps on the board, one at a time; each line goes away as soon as it has been done ----
  float hintT = 0, hintDone = 0;
  int hint = 0;
  unsigned did = 0;
  std::string coach(const Skater &k, const Snap &s, float dt, bool &done);





























  // ---- and a few things worth knowing, each told twice at most and never again once it has been done ----
  enum { L_SWIM, L_HURT, L_SPRAY, L_GUN, L_WALL, L_CAR, L_RADIO, L_BIKE, L_MANUAL, L_MAP, L_N };
  struct Lesson {
    const char *s;
    bool done;
    int told;
    float at;
  };
  Lesson book[L_N] = {{"Swim to a bank or a wall, press SPACE to climb out", false, 0, -999},
                      {"Hurt? Eat a hot dog from a cart", false, 0, -999},
                      {"A spray shop takes the stars off. Look for the blue can on the map", false, 0, -999},
                      {"Hold Q to aim, press J to fire. [1] to [4] change weapons", false, 0, -999},
                      {"Press SPACE at a wall or a fence to climb it", false, 0, -999},
                      {"Press F next to any car to take it", false, 0, -999},
                      {"Press B for the next radio station", false, 0, -999},
                      {"In the air: [S] [W] flip the bike, [J] [K] [L] are tricks", false, 0, -999},
                      {"Hold SHIFT when you land: a manual keeps the combo going", false, 0, -999},
                      {"Press M for the city map: jobs, shops, your own pin", false, 0, -999}};
  int lesson = -1;
  float lessonT = 0, quiet = 0, wallT = 0;
  std::string heard;
  std::string teach(const Skater &k, const Snap &s, float dt, bool &done);

















































  // ---- people talking ----
  void bubbles(const Snap &s, const View &v);














































  // ---- one frame ----
  float playT = 0, modeT = 0, sceneA = 0, stripA = 1, promptT = 0, prompts = 0, rideA = 0, stillT = 0;
  int guideWas = -1;
  long promptOf = -1, hushed = -1;
  std::string rideName, hereSeen;  // hereSet: what one can do right here
  float hereA = 0;
  bool stealing = false;
  void live(const Skater &k, const Snap &s, const View &v, float dt);






































































































































































  // Knocked out or arrested: over everything, the black included.
  void ending();






























  void tape(const Replay &r, float dt);










































};
extern  Hud hud;
