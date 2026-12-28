  // ---- water out of a hose or the monitor of a pumper, members of Fx. All of it comes from the picture (VehS::ex of the truck), so replays and other players show the same.
  // A drop keeps the way it left the nozzle with: swing it, and the stream bends. ex: 0, 1 the monitor's turn and rise; 2 how far it is open; 3 4 5 the nozzle from the truck's
  // middle, 6 7 its yaw and pitch, 8 the side a hose is laid out on, 0 none; 9 the share of the tank that is used.
  struct Jet {
    uint32_t gen = 0;
    struct Was {
      vec3 p, v;
      float open;
    };
    static const int N = 100;  // of 1 / 30 s
    Was was[N];
    int at = 0, n = 0;
    float t = 0, cut = 0, seen = 0;  // cut: seconds of flight until something is in the way
    vec3 land, dir;
    bool wet = false, big = false;   // wet: water arrives there
    int car = -1;
  };
  std::vector<Jet> jets;
  static constexpr float DRAG = .55f;
  static vec3 flight(const Jet::Was &w, float t);



  static vec3 flying(const Jet::Was &w, float t);
  static vec3 nozzle(const VehS &o);
  void hoses(const Snap &s, float dt);























  static bool empty(const Jet &q);




  static const Jet::Was &ago(const Jet &q, int k);
  void reach(Jet &q, int own);





















  static const Vehicle *carPool;
  struct Cars {
    const Vehicle *begin() const;
    const Vehicle *end() const;
  };
  static Cars pool();
  static float carHit(const Vehicle &c, vec3 o, vec3 d, float best);  // carRay(), which comes later
  void splash(const Jet &q);





















  void drawHoses(const View &v, vec3 f);




























