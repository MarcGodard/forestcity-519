  // ==== the truck of the city: snow in winter, dust in the other seasons ====
  struct Street {
    std::string name;
    std::vector<int> road;
    float len = 0, near_ = 0;
    long pay = 0;
    vec3 at;
    std::vector<std::pair<int, int>> cell;  // squares of a metre that are to be clear
    std::vector<uint8_t> was;                // and which of them have been: they count, whatever falls on them later
  };
  std::vector<Street> streets;
  Street street;
  vec3 last;
  bool lastOn = false;
  float share = 0, lookT = 0, leverT = 0;
  static constexpr float ENOUGH = .88f;
  static Vehicle *plough();

  void findStreets();










































  void cells(Street &s) const;





















  // The work itself, on a job or not.
  void sweep(float dt);































  vec3 wingLast;
  bool wingOn = false;
  // Out only where it runs over asphalt, and past nothing that stands there.
  static bool wingFree(const Vehicle &c);












  // The blade stands a metre and a half before the hull that crash.h knows: what is between feels it, and so does he.
  void bladeHits(Vehicle &c, float dt);






























  const char *lever(const Vehicle &c) const;
  void pull(Vehicle &c);




  void plougher(float dt);























  static std::string nice(const std::string &s);





  void takeStreet(int k);














  void ploughing(float dt);












































  vec2 spot_{0, 0};
