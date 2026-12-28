#pragma once
// ============================================================================
//  21. CITY PLAN
//      One drawing of the whole city as soft-edged polygons, built once from
//      gMap, turned and scaled on the GPU. The radar is a round window onto it,
//      the big map the same drawing with names, a legend and a pin.
// ============================================================================
#include <future>

extern  const char *VS_PLAN ;
extern  const char *FS_PLAN ;

struct Chart;
       void busUnder(const Chart &c);  // bus_page.h: the lines under the names, the panels over them, ENTER, whether it shows
       void busOver(const Chart &c);
       bool busPress(const Chart &c);
       bool busShown();
       bool forSale();  // homes.h: the house under the cursor has to be bought first
       bool busCan();
       void busToggle();
struct Chart {
  struct V {
    float x, z, nx, nz, w, least, out;
    uint8_t c[4];
  };  // the corner moves along n by w metres, by `least` pixels at the least, and half a pixel in or out for the soft edge
  static constexpr unsigned WATER = 0x16384a, ROAD = 0x9b958d, WALK = 0x4b4850, LAND = 0x46444b, GREEN = 0x3c6334, SAND = 0x7d6c4a, WAY = 0xfbb51c,
                            HOT = 0xd9b98a, PATH = 0x72efda;
  std::vector<V> vb;
  GLuint vao = 0, vbo = 0, rao = 0, rbo = 0;
  GLsizei n = 0, rn = 0;
  Prog prog;
  struct Part {
    vec2 c;
    float r;
    GLint first;
    GLsizei n;
  };
  std::vector<Part> part;
  struct PathName {
    const Town::Path *path;
    vec2 at;
    float rot, length;
  };
  struct PathSquare {
    int piece = -1;
    std::vector<PathName> names;
  };
  std::vector<PathSquare> squares;
  size_t firstPath = 0, pastPaths = 0;
  static constexpr float PATH_ZOOM = .14f;
  template <class F> void pathSquares(vec2 at, float hx, float hz, F visit) const {
    if (squares.empty() || hidden(PATHS)) return;
    for (int b = gTown.iz(at.y - hz) / 4; b <= gTown.iz(at.y + hz) / 4; b++)
      for (int a = gTown.ix(at.x - hx) / 4; a <= gTown.ix(at.x + hx) / 4; a++)
        visit(squares[b * ((gTown.nx + 3) / 4) + a]);
  }
  std::vector<GLint> from;
  std::vector<GLsizei> many;
  struct Mark {
    const char *name;
    vec2 p;
    int tier;
  };
  std::vector<Mark> marks;
  std::vector<Blip> fixed;  // names on the big map; places that are always on it

  // ---- drawing it ----
  void put(vec2 p, vec2 q, float w, float least, float out, vec4 c);



  void fill(const Poly &q, vec4 c);





















  void rect(float x0, float z0, float x1, float z1, vec4 c);
  void disc(float x, float z, float r, vec4 c, float ry = -1);




  void band(const std::vector<vec2> &p, float hw, float least, vec4 c);























  static std::vector<vec2> flatten(const std::vector<vec3> &p, float ext = 0);











  void buildPaths(int nx, int nz, float K);























































  // City packs: water and green from the ground itself, roads by rank, in squares of a kilometre so that only what shows is drawn.
  void buildTown();























































































  void build();



































































































































































  // Outlines of the great buildings, each in a warmer tone than the rows around it.
  void special(const Block &b);



























































  void cut(vec2 at, float r);


  // closes a piece of the drawing that can be left out when it is far away
  void init();




























































  // ---- views ----
  struct Eye {
    vec2 at{0, 0};
    float k = 1, a = 0;
    vec2 mid{0, 0};
    vec2 to(vec2 w) const;




    vec2 back(vec2 q) const;




  };                                        // world point `at` lands on `mid`, k canvas units to the metre, turned by a
  void render(const Eye &e, float round);
















































  // ---- the way to go: worked out beside the frame, since it can take milliseconds ----
  Gps::Route route;
  std::vector<vec3> &way = route.way, on2;  // on2: from the goal on to where the job goes after it, for the big map
  std::future<Gps::Route> job;
  std::future<std::vector<vec3>> job2;
  vec3 from2{1e9f, 0, 0}, to2{1e9f, 0, 0};
  float wayT = 9;
  vec3 wayTo{1e9f, 0, 0}, wayAsk{1e9f, 0, 0};
  size_t wayAt = 0;
  static vec3 facing(vec3 else_ = {0, 0, 0});
  void onward();









  void routing(float dt, vec3 from, vec3 head, bool whole = false);














































































  // ---- blips ----
  static int iconOf(int b);





  static bool pale(unsigned c);



  void blip(float x, float y, const Blip &b, float t, float sz, float dy = 0, float a = 1);

























  float zoom = 150, lead = 0;
  // ---- switches of the legend ----
  // One bit for each BlipIcon. off: what the player has switched off, kept in the save. need: what he looks for just now, see mapNeeds(): shown all the same,
  // but not what he has switched off by hand (quiet, in the save too).
  static constexpr int PATHS = 30, LINES = 99;  // paths use the last bit of map_off, buses have their own switch
  static_assert(BI_N <= PATHS, "leave a bit for paths");
  static constexpr long CAN = 1L << PATHS | 1L << BI_SPRAY | 1L << BI_GUN | 1L << BI_HOSPITAL | 1L << BI_PRECINCT | 1L << BI_JOB | 1L << BI_SKATE | 1L << BI_HOME | 1L << BI_PLANE | 1L << BI_HELI | 1L << BI_TANK | 1L << BI_SIGHT | 1L << BI_GAS | 1L << BI_WORK | 1L << BI_GARAGE | 1L << BI_BANK | 1L << BI_STORY | 1L << BI_TRUCK | 1L << BI_FIRE,
                        OFF0 = 1L << BI_HOME;
  static constexpr unsigned OWN = 0x5fe07a;  // his own houses, never hidden
  long off = OFF0, need = 0, quiet = 0;
  bool hidden(int ic) const;
  static bool can(int ic);
  bool shown(const Blip &b) const;
  struct Row {
    int icon;
    float y;
  };
  std::vector<Row> rows;  // of the legend as drawn last
  float rowX = 1e9f;
  int pick = 0;  // the switch a pad has gone to, 0: its cursor is over the land
  void next(int d);








  vec2 picked() const;




  int row0 = 0;       // the row on which the button went down
  bool held = false;
  int rowAt(vec2 c) const;





  // Names of the streets in the round window of a town. One stays at its place on the road for as long as that is in sight, or they would jump about.
  struct Said {
    int road, seg;
    vec2 at;
    std::string s;
    float a;
  };
  std::vector<Said> said_;
  std::vector<int> near_;
  double nearT = -9;
  static std::string brief(std::string s);






  static vec2 mid2(vec2 a, vec2 b, float t);
  void streets(const Eye &e, vec3 p, float r, float dt);









































































  double clock = 0;
  static void quarter(int i, vec2 p, float r);




  // The round window at the lower left: up is where the camera looks.
  void radar(const Snap &s, const View &v, float dt, float cx, float cy, float r, float a);







































































  // ---- the big map ----
  vec2 look{0, 0}, cur{640, 360};
  float mag = .3f, magTo = .3f, openT = 0;
  bool drag = false, moved = false;
  vec2 grabAt{0, 0}, grabLook{0, 0};
  Eye eye;
  bool leaps = false;  // he has earned beam.h, so the keys may stand below the map
  bool armed = false, beamed = false;  // the next click is for beam.h; it has come, at beamTo
  vec2 beamTo{0, 0};
  std::string flash;
  float flashT = 9;
  struct Box {
    float x, y, w, h;
  };
  std::vector<Box> used;
  bool room(float x, float y, float w, float h, bool keep = true);





  bool flies = false;
  vec2 flyTo{0, 0};
  void fit(vec2 lo, vec2 hi, float x0, float y0, float x1, float y1);




  float least() const;
  void open(vec3 p);















  // One frame of handling it. mv: held direction keys; zm: +1 in, -1 out; mouse in canvas units; press is held, click a finished press that did not drag.
  // Returns true when a sound should tick.
  int steer(float dt, vec2 mv, float zm, float wheel, vec2 mouse, bool mouseMoved, bool press, bool click, bool ok);






































































  Eye view() const;







  void name(Face f, float sz, vec2 at, vec4 c, const std::string &s, float rot, float track, float pad = 3, bool must = false, float ol = 2);


























  // Buildings, from where they can be told apart; lighter those one can live in. A tile nobody has asked for yet takes a moment to unpack: two a picture.
  static constexpr float CLOSE = 1.3f;
  const char *leave = "Back";  // what M does
  void houses();
















  void big(const Snap &s, float dt);
























































































































































































































































































































};
extern  Chart chart;
