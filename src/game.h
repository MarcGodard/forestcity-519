#pragma once
// ============================================================================
//  24. GAME LOOP + WINDOW
// ============================================================================

// He is let out the next morning at nine, and the city has had the night to clean up: walls stand again, wrecks, stolen cars and litter are gone. With others
// about, the clock is everybody's and stays; what he wrecked himself is cleared for all of them.
void cityRests();

















void nightInCells(long fee);






// Between two chapters of a story days or months go by. Shops, shifts, work of the phone, seasons and weather follow from the date; the bank pays for one day, as for every night.
void weeksPass(int minutes, const std::string &line);














// They keep him six to ten hours, until it is day if that will do.
void afterHospital(long fee);









// Alone, a broken house is put up again an hour after the last blow, as the server does it for two.
void mendInTime();









// What is worth a trip, on the map for good: what stands about to be flown or driven off with, and the odd things of the city. One sign for a whole row of planes.
void showToys();





















struct Game {
  enum Mode { TITLE, PLAY, REPLAY, PAUSE } mode = TITLE;
  Input in;
  double acc = 0;
  Snap prev, cur, shown;
  float liveTime = 0;
  int variant = 0;
  Moment clip;
  float hour0 = 0, rain0 = 0, wet0 = 0, fog0 = 0;
  double signals0 = 0;
  bool again = false;  // the weather to come back to; again: the same moment is shown once more
  const vec3 *begin = nullptr;  // for a film: the streets to load first. Not gTown.spawn, the spray shops and ramps stand around that
  // show is called between the stages with the share of the work that is done, so that the window can say something meanwhile.
  void init(const std::function<void(float)> &show = [](float) {});
































































  // One small thing of every kind in daylight, at night and in the rain, drawn behind the loading picture: the graphics driver finishes a shader when something
  // is first drawn with it, and nobody should meet that pause in the street.
  void warm(GLuint fb, int pw, int ph, float scale, const std::function<void(float)> &show = [](float) {});
























































  // A number that is none spreads to everything it touches. A car or a passer-by who has caught one is gone; the player is put back where he was well a moment
  // ago.
  static bool fine(vec3 p);  // false for NaN as well
  void sane();

















  // Cars that were the traffic's, a job's, a lot's or a police unit's and are nobody's now. The traffic takes them away once they are out of sight; else every
  // one would stand about for ever in the place of another, and after hours of play the streets are empty.
  void nobodys();




































  // One 120 Hz step of the whole world.
  void tick(bool control);





















































































































  // Hands the audio thread everything that can be heard from the camera at this moment (45h_ears).
  void mix();










  float wantRep = 0;
  void startReplay();



























  void endReplay();















  // ---- one game out, another in ----
  // Everything of the game before goes: what is his in the street and what he has broken, whoever is after him, what is under way. Then d. What a save does not
  // hold and a module still remembers has to be put back here, or in Saves::apply(), or one game inherits it from the other.
  void load(const SaveData &d, bool anew);























































  // He stands somewhere else now: the streets there, and cameras that do not fly across town.
  void settled();

















  void beamed();












  void refund();


  // A game alone, from the title or in place of the one he is in.
  void start(int i, bool anew);




















  // What a save does not say about the game he leaves for the one online. He comes back to the same spot, and nobody there has noticed.
  struct Stand {
    bool on = false, ours = true;
    SaveData d;
    std::set<uint32_t> bought;  // which of the cars are honestly his
    bool lies = false, board = false;  // lies: he was down or under arrest, so he comes back at home
    vec3 p;
    float yaw = 0, look = 0, hp = 1, stamina = 1, heat = 0, hour = 0;
    int day = 0, veh = -1;
    std::vector<std::pair<Vehicle, Bike>> car;  // what is his in the street
    Missions::Slot gift;
    bool foot = true;
    Gigs::Held gig;
  } stand;
  bool park();
























  void unpark();



























































  // A world has opened: from the menu straight into its streets, or, after a broken line, unnoticed.
  void come();
































  // Out of the world again, by himself, thrown out, or because the line has been gone for a minute: back to the game alone, which waits with the menu open.
  void home();





















  // ---- a pad ----
  Pads::Where doing() const;










  // What the hands feel: the motor of a wheel, those of a pad.
  void hands(float dt, bool here);





















  // Before every picture: reads the pad into in, and the keys it holds into want. True when it was touched.
  bool feed(bool *want, float dt, bool here);











  // Keys that act on the game itself. Returns false when nothing below should see this frame's presses.
  void menu(float dt);




























































































































  // Advances the replay or the world by dt and returns the camera for this frame. The test harness calls this too.
  View advance(float dt, bool fixed = false);























































































  void frame(float dt, GLuint fb, int pw, int ph, float scale);





  // Straight down like an aerial photograph, so many metres high, north up: ground, roads and paint alone. What stands over 5.5 m is in front of the near plane.
  void chartOf(vec3 at, float metres, int pw, int ph);
















  void draw(const View &v, float dt, GLuint fb, int pw, int ph, float scale);











  void show(const View &v, float dt, GLuint fb, int pw, int ph, float scale);












  // Whoever looks out of a vehicle, at the wheel or as a passenger, sits dry; on two wheels nobody does.
  void cabin(vec3 eye);











  void scene(const View &v, float dt, GLuint fb, int pw, int ph, float scale);





















































































};
extern  Game game;


// ---- what the window needs besides Cocoa, kept apart so that it can be tried without one ----
// Everything that can be held down: key codes 0-127, then shift, control and the two mouse buttons.
enum { SRC_SHIFT = 128, SRC_CTRL, SRC_LEFT, SRC_RIGHT, SRC_PAD, SRC_N = SRC_PAD + K_COUNT };  // PAD: one for each key, pressed by a controller
int mapKey(int code);












struct Held {
  bool on[SRC_N] = {};
  // An action stays down as long as one of its sources is: letting go of W does not stop who holds the up arrow too.
  void set(int src, bool d, Input &in);












  bool pad(float dt, bool here);





  void none(Input &in);








};
// The time between two pictures as the game should see it, and how often to show one. The clock is read at odd moments, but pictures appear on the beat of the
// screen, so a step close to a whole number of beats becomes one; what was cut off is paid back little by little, so the game never runs fast or slow. A screen
// with more than 90 beats a second gets a picture on every beat only while the work fits with room to spare: an even 60 looks better than a 120 that stumbles.
struct Pacer {
  double hz = 60, last = 0, owe = 0, flip = 0, off = 0, due = 0;
  int each = 1, good = 0, bad = 0, rest = 0, slip = 0;
  int tried = 0;
  bool trying = false;  // the picture is made softer to see whether every beat can be had
  bool loose = false, smooth = true;  // smooth: every beat of a fast screen, at the price of a softer picture
  int pause = 600;  // pictures until the next try, longer after each that failed
  float cpu = 0;
  int held = 0;
  void screen(double h);







  float step(double t);


















  // What processor and graphics needed for the picture, in ms: the slower one counts.
  void cost(float cpu_, float gpu);





















  bool softer = false;
  // Tells the renderer how long it may take. A place too heavy for every beat even at the lowest sharpness gets the sharp picture back, for ten seconds at first.
  void tell(bool smooth_, bool soft = false);












  // Seconds to hold a finished picture back so that it goes out on the right beat. Whether handing it over waits for the screen differs from system to system:
  // if it does, flip tells where the beat is, and if not, an even distance to the last one has to do; the hair less lets a delay that crept in wear off.
  double wait(double t);





  // The picture was handed over from a to b. For a window that nobody sees, and on some systems always, the program is not held up then: it would draw hundreds
  // a second and empty the battery. Half a second of that and the clock keeps the beat, until the screen does again.
  void shown(double a, double b);















};
