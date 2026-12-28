  // ==== the pumper: a call, there on the clock, out with it ====
  struct Alarm {
    int kind = 0, lane = -1;
    vec3 at, p, out;  // the lane before it; what burns; away from the wall
    std::string street;
    float near_ = 0;
    long pay = 0;
  } alarm;
  Missions::Slot engine_, burning;  // the truck of the job; the car that burns
  uint32_t blaze = 0;
  float took = 0, saved = 0;
  bool dressed_ = false;
  static bool hallAt(vec3 p, float r_);




  static bool hallNear(vec3 p, float from, vec3 &o);





  static Vehicle *pumper();
  static std::string hallName();






  static const char *burns(int k);



  static bool seenFrom(vec2 a, vec2 b);









  // Somewhere for it, in the map alone: nothing there is loaded yet.
  bool place_(Alarm &q);













































  bool ring_(int want = -1);





















  void fireman(float dt);










  void alarmed(Vehicle &c);













  void fireOut();






  // Now that the ground there is loaded: the real wall, the real car.
  bool ignite();

























  void fireJob(float dt);














































