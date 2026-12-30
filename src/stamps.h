// ---- first times in London. The order is in the save. Add new ones at the end. ----
struct Stamps {
  enum Id {
    MARKET, FARE, PEDAL, RED, TALBOT,
    TRICK, GRIND, TOW, LEAP, POLE,
    FISH, SWIM, BELOW, DAM, JETS,
    RINK, SLED, HOOPS, TENNIS, DISC,
    BUS, HAUL, BINS, FIRE, VOLUNTEER,
    FOOD, LADY, PEW, NEIGHBOUR, STORY,
    TAPE, CARD, BELL, TRAIN, FREIGHT,
    TANK, FLIGHT, LAP_TIME, ARMY, EDGE,
    SNOW, LIGHTS, DAWN, SHIFT, ROSE, N
  };
  struct Book {
    int day[N] = {};  // -1: the old game remembers what, but not when
    int eaten = 0, poles = 0, fish = 0, nights = 0;
    bool kept = false, moreFish = false;
    double cycled = 0, swum = 0, bus = 0, lights = 0;
    double driving[64] = {}, dial[96] = {}, offFoot = 0;
    float highest = 0, longest = 0;
    std::string streets;  // four street names per hex digit, by the pack's permanent name numbers
  } book;
  int named = 0, driven = 0;
  void streets();
  void street(int name);
  struct Rank {
    int need;
    const char *name, *gift;
  };
  static constexpr Rank ranks[] = {{0, "Visitor", "A butter tart for each stamp"}, {5, "Regular", "Run 5% longer"}, {12, "Neighbour", "Swim 5% longer"},
                                   {22, "Local", "Catch your breath 5% faster on foot"}, {34, "Londoner", "An extra pocket"}};
  static int rank(int n) {
    int r = 0;
    while (r < 4 && n >= ranks[r + 1].need) r++;
    return r;
  }
  int count = 0, last = 0, old = 0;
  bool live = false, bright = false;
  std::vector<int> pending;
  float age = 0;
  int level() const { return rank(count); }
  bool has(int i) const { return book.day[i] != 0; }
  void earn(int i) {
    if (!live || has(i)) return;
    book.day[i] = std::max(1, gEnv.day);
    count++, last = i, bright = true;
    pending.push_back(i);
  }
  void load(const Book &b) {
    *this = Stamps();
    book = b;
    for (int i = 0; i < N; i++) count += has(i);
    book.eaten = std::min(count, book.eaten);
    if (gTown.on) streets();
  }
  int signal = -1, night = -1;
  float stopped = 0, sample = 0;
  double clock = -1;
  void remember(const struct SaveData &d);
  void step(float dt);
  void road(const struct Vehicle &c, float dt);
  struct Print {
    const char *name, *line, *hint, *art;
    const char *when = "";
  };
  static const Print &print(int i);
  static void picture(int i, float x, float y, float w);
  void show(float dt);
};
static Stamps stamps;
