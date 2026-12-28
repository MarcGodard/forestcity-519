#pragma once
// ============================================================================
//  21c. BREAK-INS
//      Alone only. Any door can be tried. Behind nearly all of them somebody
//      lives or works, and he thinks better of it (burgle_lines.inc). Some
//      thirty places stand empty, and no map names them: fourteen of the
//      houses for sale (Kit::homeVacant), shops of invented chains after
//      hours, warehouses without a name, a row of storage units in four
//      yards, freight cars on sidings. Getting in is a small task of timing
//      that wants patience; noise is heard, alarms ring, dogs bark, the clock
//      runs. What he carries out is sold at one invented pawn shop.
//      Nobody is ever at home, and nobody gets hurt.
//      The rooms behind doors that the map does not have are in dens.h: one
//      stands at a time, inside the real walls, whose solids sink meanwhile.
// ============================================================================
#include "dens.h"

extern  vec4 tPawn, tStorage, tDepot[4];
void paintBurgle();






















struct Burgle {
  enum Kind { HOUSE, SHOP, DEPOT, UNIT, WAGON };
  enum { DAYS = 24 };  // so long a place stays bare, and up to ten more
  struct Place {
    int kind;
    vec2 hint;             // near here: the place itself is found by what stands there, so a new bake may shift things
    int home = -1;         // of Kit::homes()
    bool ready = false, gone = false;
    vec3 door, back;       // on the ground before the wall; back: outside the other way out
    float in = 0, floor = 0;  // the way in; height of the floor
    bool hasBack = false;
    vec3 row;              // the middle of the front of a row of units
    std::string name;
    uint32_t seed = 0;
  };
  std::vector<Place> all;
  struct Done {
    vec2 p;
    int day = 0, times = 0;  // when it is worth a look again; how often he was there: a better lock each time
  };
  std::vector<Done> done;
  std::vector<int> bag;  // numbers of goods()
  int nights = 0;        // break-ins, for the save
  // ---- what there is to take. Never money ----
  struct Good {
    const char *name;
    int places;
    long worth;
    int shape;      // 0 carton, 1 a flat thing, 2 round, 3 tall, 4 a picture
    unsigned col;
    int where;      // bits by Kind, 32: a shop that sells no machines
  };
  static const std::vector<Good> &goods();













  struct Item {
    vec3 p;
    float yaw;
    int good;
    bool taken = false;
  };
  std::vector<Item> item;

  // ---- where he is with it ----
  enum Phase { IDLE, CHOOSE, TASK, INSIDE, PAWN } phase = IDLE;
  enum Way { DOOR, WINDOW, LOCK, PANEL, WAYS };
  int at = -1, pick = 0, way = 0, took = 0;
  long worth = 0;
  float t = 0, prog = 0, force = 0, needle = 0, rest = 0, stick = 0, band = .6f;  // of the task
  int pins = 0, pinsAll = 4;
  float heard = 0, flash = 0, hush = 0;  // heard: 1 is a call to the police. flash: the last noise, for the eye. hush: how much a passing car covers now
  int told = 0;
  float inT = 0, alarmT = -1, beepT = 0, ringT = -1, ringing = 0, siege = 0, seenT = 0, stepT = 0, lateT = 0;
  bool alarm = false, dogIn = false, friends_ = false, torch = true, called = false, late = false;
  int open_ = -1;  // the house whose door he has opened tonight
  float openDay = 0;
  Stray dog;
  float dogT = 0;
  // the room that stands
  Den den[Den::KINDS];
  int room = -1;          // of den
  vec3 roomAt;            // its origin: on the floor, in the middle of the way in
  float roomYaw = 0;
  std::vector<std::pair<int, Solid>> sunk;
  std::vector<int> walls, leafs;
  int leafOf = -1;

  static uint32_t mix(uint32_t a, uint32_t b);



  static uint32_t seedOf(vec2 p);
  static int night();  // the same from noon to noon
  static bool dark();
  static bool alone();
  struct Signs {
    bool alarm, dog, ajar, keen;  // ajar: a window is not quite shut; keen: the neighbour sleeps badly
  };
  static Signs signs(const Place &p);



  const Done *doneAt(vec3 q) const;




  vec3 local(vec3 p) const;



  static vec3 off(vec3 o, float yaw, float x, float y, float z);



  vec3 world(vec3 l) const;
  bool holds(vec3 p) const;






  // ---- solids of his own ----
  static int raise(vec3 o, float yaw, vec3 lo, vec3 hi, int surf);










  template <class F>
  static void cells(const Solid &s, F &&fn) {
    const vec2 q = s.reach();
    for (int b = World::cz(s.cz - q.y - World::PAD); b <= World::cz(s.cz + q.y + World::PAD); b++)
      for (int a = World::cx(s.cx - q.x - World::PAD); a <= World::cx(s.cx + q.x + World::PAD); a++) fn(W.cell[(size_t)World::slotOf(a, b)]);
  }
  static void raze(std::vector<int> &v);







  // What stands in the way of the room goes down until he leaves. Tiles this close to him are never dropped, but one may be built anew: then its solids are its own business.
  void clearRoom();
















  void stand(int kind, vec3 o, float yaw);







  void strike();









  // ---- finding the places ----
  static bool insideAny(vec2 q, const TownHouse *but = nullptr);




  static bool ground(vec2 q);



  static float top(vec3 door, float yaw, float N, float L, float R);








  // A plain industrial building without a name or a shop, a wall of which has room for a door and the hall behind it.
  static bool depotIn(const TownHouse &h, Place &p);































  static constexpr float ROW = 8.6f, DEEP = 6.2f, BAY = 3.4f;  // half the length of a row of units, its depth, one unit
  static bool rowAt(vec2 c, float yaw, Place &p);



























  static bool wagonAt(vec2 from, Place &p, const std::vector<Place> &had);









































  // Where the place really is, once he is near enough for its tiles to be in memory anyway.
  void seat(Place &p);
















































  static bool invented(const TownHouse::Shop &s);





  // Picked by the word burgle=-1 of linux/burgle.inc, spread over the city.
  static const std::vector<Place> &hints();





  void init();










  // ---- doors that are somebody's ----
  enum { H = 1, F = 2, S_ = 4, W_ = 8, C = 16, G = 32, D = 1, E = 2, N = 4 };
  enum Fuss { BARK = 1, LIGHT, CURTAIN, COUGH, RADIO, STEPS };
  struct Line {
    int where, when, year, fx;
    const char *text;
  };
  static const std::vector<Line> &lines();






  struct Knock {
    vec3 p;    // on the ground at the door
    float in;  // the way in
    int where, home = -1;
  };
  std::vector<Knock> knocks;
  vec3 knockAt{1e9f, 0, 0};
  int hinted = 0;
  float sayT = 0;
  std::string saying;
  uint32_t said = 0;
  struct Stir {  // something moves behind that door
    int fx = 0;
    float t = 0;
    vec3 p;
    float in = 0;
  } stir;
  void listen(vec3 c);



























  const Knock *knocking() const;








  // The same line at the same door all night. One line of each door is as likely as the other.
  static const Line &lineFor(vec2 door, int where);






  void refuse(const Knock &k);











  void stirring(float dt);
















  // ---- noise, and who hears it ----
  vec3 spotAt() const;
  void noise(float k);



  void hearing(float dt);

























  float sawHim = 0;
  void call(const char *why);




  static void think(const std::string &s);

  // ---- his hands ----
  struct Hands {
    bool go = false, leave = false, up = false, down = false, retry = false, held = false;
    float push = 0;
  } hand;
  bool busy() const;
  bool keys(const Input &in);















  bool tilted = false;
  void quit();

  // Early in a tick: what he does with a panel up, before any door looks at E.
  void hands(float dt);


































































  float needleAt() const;
  float mark() const;
  float width() const;
  static int ways(const Place &p);
  static int wayOf(const Place &p, int k);
  void begin(int w);








  void finishTask();










  // ---- in ----
  void goIn();



























  // What lies about: by the place, and by how often he has been there.
  void fill(const Place &p);





















  // On the furniture of homeRoom() in kit_homes.inc, where it leaves room.
  static void homeSpots(const Kit::Home &h, std::vector<std::pair<vec3, float>> &o);












  const Item *facing() const;










  void alarming(float dt);











  bool insideHouse(vec3 *q = nullptr) const;






  void inside(float dt);


































































































  // They know the house, not the room: while he is in there nobody forgets him. They wait before the door, ask, and then come in.
  // By the clock alone: into a deep yard no car of theirs finds its way, and he could sit there for ever.
  void besieged(float dt, const Place &p);










  void bare(const Place &p);




  void weigh();



  // Out again. told: he walked out himself.
  void over(bool told_);











  void drop();



  vec3 outside() const;




  // ---- at a door ----
  bool shutHouse(int i) const;


  const Place *placeAt(vec3 p, float r, int *id = nullptr) const;







  bool shopShut(const Place &p) const;




  bool prowl(vec3 door) const;  // shopping.h: he has read the hours and stands close enough for knocking() too, now the door itself
  void step(float dt);
















































  static constexpr const char *TRY = "E: try the door";
  std::vector<std::pair<int, std::vector<int>>> body;  // of units and freight cars, which no tile has
  void keepBodies();














  void speak(const char *s);
  void keepDoors();














  // ---- the save ----
  void save(std::string &loot, std::vector<std::string> &bare) const;





  void restore(const std::string &loot, const std::vector<std::string> &bare);










  long sum() const;




#include "burgle_pawn.inc"
#include "burgle_guard.inc"
#include "burgle_draw.inc"
};
extern  Burgle burgle;
bool denAt(vec3 p);
bool houseShut(int i);
bool prowls(vec3 door);
