  // ==== the garbage round: he drives, two at the back walk. What stands there, and when, is collection.h ====
  struct Hand {
    uint32_t set = 0;  // id of the house, 0: on his step
    int item = -1;
    bool has = false, back = false, off = false;  // has: it is in his hands, back: and empty. off: down from the truck
    float t = 0;
    Look look;
    int lk = 0;
  } hand[2];
  int houses = 0, aim = 0, things = 0;
  float packT = 0, lostT = 0;
  vec2 area{0, 0};
  std::set<uint32_t> been;
  static Vehicle *packer();
  static int binsOf(const Vehicle &c);  // 0 garbage and green bins, 1 blue boxes
  static Rounds::Set *house(uint32_t id);




  // The nearest side street where it is the day. False: not today.
  static bool dueNear(vec2 &at);













  int dueDay = -1;  // asked for that day and place: is there a round to start?
  vec2 dueAt{0, 0};
  bool isDue = false;
  void binman();




















  void crewIn(Vehicle *c);











  void round_(float dt);



































































  Missions::Slot lorry;
  static bool reach_(vec3 mouth, vec3 p);
  void work(Vehicle &c, int k, int kind, float v, vec3 mouth, float dt);
























































