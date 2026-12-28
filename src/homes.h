#pragma once
// ============================================================================
//  21b. HOUSES FOR SALE
//      Some hundred and fifty houses all over a city pack stand open to be
//      looked at, furnished. How they are laid out is in kit_homes.inc; here is
//      what they cost, the card at the door, and what it means to own one: he
//      sleeps there, wakes there when he comes back to the game, and what he
//      drives waits outside. Every offer is made up.
//      Any other dwelling of the city can be rented from the map (H): the same
//      without the rooms. Where he lives is nobody else's business: it is in
//      his save and in nothing that goes to other players.
// ============================================================================

       void estate_wake();
       bool houseShut(int i);  // burgle.h: locked for the night, and nobody shows it now
       bool storyHouse(vec2 door);  // tale_oak.h: somebody else has bought it
struct Homes {
  std::vector<std::string> deeds;  // "x z paid": front door and down payment, not an index: a new bake deals them anew. Where he lives comes last, and that may also be "x z rent" or "flat"
  int home = -1;           // the house of his own he lives in
  bool renting = false;    // or he rents this one; neither: the flat he began with
  Kit::Home rent;
  int moved = 0;           // the first time is free
  bool asked = false, astray = false;  // astray: a new map has nothing where he lived
  static constexpr long VAN = 100;
  // Within a circle round each home of his others do not see him, unless he wants them to. Its middle lies off the door, by a secret of his save: where he vanishes tells the blocks,
  // not the house. Who watches long enough can still guess.
  static constexpr float VEIL = 200;
  long veil[2] = {};  // the secret, 31 bits each, 32 in saves of old
  bool seen = false;
  std::vector<vec3> rings, old;  // middles: round the houses he owns or rents, and round those he has given up while he stood there, until he has left
  bool veiled(vec3 p, float more = 0) const;






  vec3 ring(vec2 door);










  int card = -1, first = -1;       // whose card is up; where theirs begin in chart.fixed
  float cardA = 0, signT = 0;
  long back = 0;  // down payments on houses a newer map no longer has
  Booth flat0{};  // what New York or the pack gave him to begin with
  vec3 ride0;
  float rideYaw0 = 0;
  static constexpr unsigned SALE = 0xf0785a, MINE = Chart::OWN;

  static const std::vector<Kit::Home> &all();
  static std::string key(const Kit::Home &h);
  static bool rental(const std::string &k);
  static int find(const std::string &k);







  bool owns(int i) const;




  static vec3 porch(const Kit::Home &h);

  void init();




  // The street before the house, or its driveway if there is one.
  static vec3 kerb(const Kit::Home &h, float &yaw);





















  // The sign on the lawn, if it is loaded. A tile that a worker laid out before the sale comes with the old one, so this is looked at again and again.
  static void board(int i);







  // From where on: a house of his own (all()[own]), one he rents (h alone), or with neither the flat he began with.
  void live(const Kit::Home *h, int own = -1);





























  static vec3 doorstep(const Kit::Home &h);



  // Stands him outside home, his eyes on his own front door if he has one: some steps before it, or fewer where that would be on the road.
  void wake() const;























  // ---- moving, from the big map ----
  struct Aim {
    enum Kind { NONE, FAR_OFF, NO_WAY, FLAT, OPEN, RENT } kind = NONE;
    int i = -1;
    const char *what = "";
    Kit::Home h;
  } aim;
  void point(vec2 w, float k);



























  bool here(const Aim &a) const;
  long fee() const;
  const char *bar() const;





  bool move(std::string &say);













  void mapCard(vec2 at, bool first) const;





























  void paint();






  void restore(const std::vector<std::string> &d);
















  static bool near(const std::string &k, Kit::Home &h);











  // ---- lying down and sitting down: he is seen from a corner of the room, any key gets him up ----
  struct Pause {
    int kind = 0;  // 1 a nap, 2 the night, 3 the toilet
    float t = 0;
    vec3 p, way, cam;
  } idle;
  bool keys(const Input &in);




  void lounge(float dt);
















































  void write(Snap &s) const;

















  void film(View &v) const;



  void step(float dt);













































  // The light that marks a bed for the night: at the door, and once he is in, before the best bed of the house.
  void rest();









  static std::string about(const Kit::Home &h);





  void draw(bool over);







































};
extern  Homes estate;
bool forSale();
// What the player is after at this moment comes onto the map by itself, whatever the switches say.
void mapNeeds(bool settle);












void estate_wake();
