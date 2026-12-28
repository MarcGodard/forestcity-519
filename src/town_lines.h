#pragma once
// ============================================================================
//  4c. LINES ON THE ROADS OF A CITY PACK
//     The pack has every road in pieces, each with a width and lanes of its own.
//     Here the pieces are told what they run on into, and the edges of their
//     lanes are led from one to the next: straight on where nothing changes,
//     apart and together over some thirty metres where a lane begins or ends,
//     round the nose where the two directions part. Paint, wheel tracks and
//     traffic all go by the same edges.
// ============================================================================
struct TownLine {
  // The stations: metres along the road, its middle there, and to the right of it. Distances from the middle count along n.
  std::vector<float> s;
  std::vector<vec3> c, n;
  // For each direction, all to the right of p: the edges between its lanes from the inner one outwards, one more than lanes, and the way each lane is driven.
  std::vector<std::vector<float>> cut[2], way[2];
  std::vector<float> rim[2];  // the lines along the kerbs: right of p, left of p
  bool on[2] = {false, false};  // at its ends the paint runs on into the next road
  float half[2] = {0, 0};       // of its width there: decks meet without a step
  float bare[2] = {0, 0};       // where it does so over a side street: metres without paint
  // A stop line parallel to the crossing, or square to the road where
  // there is no crossing. n points back up the approach.
  struct Stop {
    vec3 p, n;
    float back = 0;  // from this end along the middle of the road
    const Town::Ramp *walk = nullptr;
    float box = 0;   // space between the car stop and the bicycle stop
    float distance(vec3 q) const;
  } stop[2];
  float crossover[2] = {};  // metres from the junction to a ladder on the through road
  float len() const;
  // What it runs on into at the end of a direction: road * 2 + direction, or -1; lane i goes on as lane i + shift.
  int next[2] = {-1, -1}, shift[2] = {0, 0};
  float at(const std::vector<float> &v, float x) const;



  size_t seg(float x) const;
  vec3 point(float x, float off, vec3 *side = nullptr) const;






};

struct TownLines {
  Town &T;
  static constexpr float OPEN = 34;  // metres in which a lane begins or ends
  struct Half {                      // one direction of a road, seen by those who drive it
    int n = 0;                       // lanes
    float L = 0;
    int next = -1, prev = -1, k = 0;  // what follows, what comes before; lane i goes on as lane i + k
    bool plain = false;               // to what follows: nothing else meets there
    bool say = true;                  // long enough, or bent, so that the lanes go by its own middle: see say()
    std::vector<std::vector<vec3>> to[2];  // for its start and its end, by edge: the curve that leads there from the road before, or on
    std::vector<vec3> rim[2];
    bool known(int e, int j) const;
  };
  std::vector<Half> half;
  std::vector<std::vector<std::pair<int, int>>> ends;  // by node: road and which end of it
  std::vector<std::array<vec3, 2>> across;             // by road and end: to the right of the road where it meets the next, the same for both
  std::set<std::array<float, 4>> ladders;              // endpoints of through crossings to stripe

  const TownRoad &road(int h) const;
  float gap(int h) const;
  float base(int h, int j) const;




  static float length(const TownRoad &r);




  static vec3 spot(const TownRoad &r, float s);







  // On the way of h, s metres from where it starts; d: how it runs there, without the small bends.
  vec3 along(int h, float s, vec3 *d = nullptr, float reach = 6) const;





  vec3 heading(int h, int e, float reach = 18) const;



  int node(int h, int e) const;

  void match();











































  // A lane to turn left from is counted with its direction where nobody has measured the road: it lies in the middle.
  void middle();









  // A few metres of road with lanes of their own between two that agree are a flaw of the map.
  void mend();












  // What nobody would paint: a lane that begins and ends again within a hundred metres, and a middle that closes between two lanes to turn from just to open again.
  void calm();





































  // Which lane of the wider one goes on as the first of the other: as the map says, else those that lie most nearly ahead.
  int pick(int a, int b) const;






















  static std::vector<vec3> curve(vec3 a, vec3 u, vec3 b, vec3 v);









  // How far from where a runs into b its own edges hold: they are led on from there.
  float hold(int h, int a, int b) const;



















  // Too short to have a say in where its lanes run, unless the street swings aside there: a curve from one neighbour with a say to the other would lead over the kerb.
  bool shortOne(int h) const;
  void say();
























  void lead();











































  // By road and end: the metres in which it gets as wide, or as narrow, as what it runs on into. As grows() in tools/city_roads.py lays the asphalt.
  std::vector<std::array<float, 2>> grow;
  void grows();
















  // Rims: the lines along the kerbs go by the kerbs, whatever the lanes do.
  void rims();
















  // Where that curve crosses the line through c along n, nearest to `usual`.
  static bool meet(const std::vector<vec3> &q, vec3 c, vec3 n, float usual, float &off);











  float verge(int h) const;



  float room(int h, int side) const;




  // On a through road a lone marked walk is often a pedestrian
  // crossover. The pack also uses two lines for unspecified markings.
  // On quiet streets look for studs or a crossing set well back from
  // the junction. Narrow streets usually keep two lines closer in.
  bool loneWalk(const Town::Ramp &q, const TownRoad &r, int nd, float back) const;











  void crossings(size_t id, TownLine &l);














































































































































  void draw(size_t id);




























































































































































































  // The arrows of the city's file, "arrows=x z to lanes;": to the road they were read off. Which lane each of them goes into is settled where they are drawn.
  void arrows();







































































  void crossrides();










































































  explicit TownLines(Town &t);






































































};

// Metres free between the outer lane and the kerb, s metres along r. side 0: to the right of p.
float kerbRoom(const TownRoad &r, int side, float s);






bool kerbParks(const TownRoad &r, int side, float s);





