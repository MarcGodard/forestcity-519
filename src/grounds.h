#pragma once
// ---- where sports are played: places and sizes from OpenStreetMap. Built by kit_sports.inc, played on by sports.h and the sport_*.h files ----
struct Grounds {
  static bool here();
  struct Rink {
    const char *name;
    float x, z, yaw, hl, hw, r;  // middle, way of the long side, half sizes, radius of the corners
    bool boards;
    mat4 X;
    float edge(vec2 p, vec2 *n = nullptr) const;








    std::vector<vec2> outline(int k = 7) const;









    float gate() const;  // x of the way in, on the side +y
  };
  static constexpr float GATE = 1.3f;  // half its width
  static const std::vector<Rink> &rinks();


















  // Basketball: middle, way of the long side in degrees, length, width, how many baskets. OpenStreetMap tells the number of some; where it does not, short courts have one.
  struct Court {
    float x, z, deg, l, w;
    int hoops;
    const char *park;
    static constexpr float IN = 1.5f, RIM = 3.05f;  // rim inside the end line, height
    mat4 end(int k) const;




  };
  static const std::vector<Court> &courts();





























  // Disc golf in Rivers Edge: the course is there, where its holes run is laid by eye through the trees of the map.
  struct Hole {
    float x0, z0, x1, z1;  // where one throws from, and the basket
    static vec3 up(float x, float z);
    vec3 tee() const;
    vec3 basket() const;
  };
  static const std::vector<Hole> &holes();





  // The hill on the municipal golf course where the land falls the most at once and runs out flat: 8.5 m down in 45. x down the hill, y and z in the world's own heights.
  struct Hill {
    float x, z, yaw, line;  // the top; line: metres to the two flags
    vec2 at(float s, float w) const;
    vec2 of(vec3 p) const;



    // Somebody has built a jump across the middle: how high the snow lies there.
    static constexpr float J0 = 27, J1 = 30.4f, JH = .62f, JW = 1.7f;
    float heap(float s, float w) const;
  };
  static const Hill &hill();



  // The white halls of the University Tennis Centre, held up by air, three courts in each: measured on the city's aerial photo.
  struct Dome {
    vec2 c;           // middle
    float yaw, A, B;  // way of the long side, half sizes. The courts lie across it
    mat4 X;           // its floor
    static constexpr float H = 10.5f, P = 2.6f;
    float rho(vec2 q) const;  // 0 in the middle, 1 where the skin meets the ground
    static float up(float r);
    static float at(float y);  // and back
    float high(vec2 q) const;
  };
  // Ways in: from the parking lot into the north dome, and from there into the south one. X: out along x from the middle of the way, on the floor.
  struct Lock {
    mat4 X;
    float l;  // half its length
    bool front;
    static constexpr float W = 1.15f, H = 3;  // half its width; so high that the camera behind him does not take the lid for ground
  };
  static float domeFloor();
  static const std::vector<Dome> &domes();









  static const std::vector<Lock> &locks();









  static const Dome *domeAt(vec3 p, float more = 0);




  static bool ice();
  static vec2 into(const mat4 &X, vec3 p);



  static const Rink *rinkAt(vec3 p, float more = 0);




  static bool keepOff(vec2 p);















};
// Water lies level, so the land was made level for it before the first winter. Tennis courts too.
void levelRinks(Town &t);


















