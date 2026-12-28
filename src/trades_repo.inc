  // ==== repossession, a rank of towing ====
  // As the trade works in Ontario (ontario.ca, rules for bailiffs): no force, no lock opened; whoever says no, or says go, is left in peace at once;
  // past two thirds of the price a judge has to say so. Nobody who owes is the joke here.
  enum { ASKS = 1, PAID, TAIL, DOG, LATE, TWISTS };
  enum { SEEK, TAKE, PUTBACK, LEAVE };  // st
  static constexpr bool REPO = true;  // is it offered at all?
  struct Paper {
    bool on = false;
    int twist = 0, wrong = 0, where = 0;
    std::string plate, what;
    struct Place {
      vec3 at, dir;
      std::string says;
      bool looked = false;
    } place[3];
    vec3 door;
    vec3 col;
    Missions::Slot other[2], tail;
    std::string fake[2];
    bool asked = false, came = false, barked = false, lit = false, warned = false, said = false, waits = false, blamed = false;
    float hull = 0, hour = 0, seen = 0, most = 0, lookT = 0, t = 0, waitT = 0, tailT = 0;
    std::string hitch;  // what the last choice was about
  } paper;
  static const char *paint(int i, vec3 *col);




  bool wanted(const Vehicle &c) const;





  std::string plateOf(const Vehicle &c) const;




  // Open asphalt near g where a car may stand with room before it.
  static bool lotBy(vec2 g, vec2 &to, float &yaw);
































  bool repoCall(Call &q);



































  Paper paperNext;
  void takeRepo();
















  void notice(float d);




  // Nobody pulls at a car somebody holds on to: the deck lets go of it by itself.
  void undo();




  void choose(const char *title, const char *a, const char *b, const char *about);






  void leaves(const std::string &word, long sum, float good);






  void chosen(int k);

















  void repoJob(float dt);
















































































































































  // Somebody stays behind him all the way. He wants something else than one fears.
  void follow_(float dt, Vehicle *truck, CastMember &b);
































