// ---- what he owns besides clothes: on him, with him in his pockets or backpack, or at home ----
// By number, in the save of the character. A number this version does not know is kept as it is. What a thing does is where it is done: search for its name. The page is things_page.h.
struct Gear {
  enum { ROSE = 1, DECK, PACK, BOOTS, COAT, SHINE, LIGHTS, LAMP, KIT, LENS, RADIO, WATCH, PASS, FLASK, WINGS, STICK, WALKIE, KNOWN };
  static constexpr int ARM = 40, ARMS = 4;  // from here on weapons, by their number (Weapon in vehicles.h). They live in hero.has and hero.ammo while he has them with him, those at home here
  static constexpr int MOST = 64, POCKETS = 4, BIG = 10;
  static constexpr uint64_t FIRST = 1ull << DECK, OLD = 1ull << 63;  // FIRST: what everybody begins with. OLD in with: a save from before things had a place, see sort()
  struct Kind {
    const char *name, *does, *from;
  };
  static const Kind &kind(int k) {
    static const Kind K[KNOWN] = {{},
                                  {"Rose-coloured glasses", "It is always July in here.", ""},
                                  {"Skateboard", "G puts you on it.", ""},
                                  {"Backpack", "Room for ten things. The skateboard goes on the back of it.", "sports shops"},
                                  {"Ice boots", "Little steel teeth in the soles. Ice is only a floor with them on.", "sports shops"},
                                  {"Winter coat", "Below zero you get your breath back as fast as in spring.", "sports shops"},
                                  {"Reflective vest", "After dark drivers see you sooner and leave you more room.", "the cards AFTER DARK"},
                                  {"Bicycle lights", "White in front, red behind, on any bicycle you ride after dark.", "sports shops"},
                                  {"Headlamp", "Lights your way on foot when it is dark.", "sports shops"},
                                  {"First aid kit", "Patches you up once, wherever you are.", "drug stores"},
                                  {"Binoculars", "On foot with empty hands: aim, and far is near.", "the cards HIGH UP"},
                                  {"Pocket radio", "The stations of the car, on foot. The same key changes them.", "the cards LOUD"},
                                  {"Railway watch", "Beside any track it says when the next train is due.", "the cards GUM AND IRON"},
                                  {"Bus pass", "Any bus, any day. Just nod to the driver.", "the cards DOWNTOWN"},
                                  {"Thermos", "One hot coffee a day.", "the cards SNOW DAYS"},
                                  {"Water wings", "Nobody will laugh. Swimming takes half the breath.", "the cards WHERE THE RIVERS MEET"},
                                  {"Walking stick", "Soft ground no longer slows you, and steep ground half as much.", "the cards MADE OF TREES"},
                                  {"Two-way radio", "One channel for you and your crew, online, for some kilometres.", "sports shops"}};
    static const Kind A[ARMS] = {{}, {"Baseball bat", "Takes two places.", ""}, {"Pistol", "Its ammunition takes no place of its own.", ""}, {"Submachine gun", "Takes two places. Its ammunition takes none.", ""}};
    return arm(k) ? A[k - ARM] : K[k];
  }
  static bool arm(int k) { return k > ARM && k < ARM + ARMS; }
  static int size(int k) { return k == ARM + 1 || k == ARM + 3 ? 2 : 1; }
  inline static bool *arms = nullptr;  // hero.has and hero.ammo, set in vehicles.h
  inline static int *shots = nullptr;
  bool armHome[ARMS] = {};
  int shotsHome[ARMS] = {};
  uint64_t owned = FIRST, worn = FIRST, with = FIRST;  // worn: on his body, only of what can be worn. with: not at home, whether worn or carried
  static uint64_t bit(int k) { return 1ull << k; }
  static bool wearable(int k) { return k == ROSE || k == PACK || k == BOOTS || k == COAT || k == SHINE; }
  bool has(int k) const { return arm(k) ? arms[k - ARM] || armHome[k - ARM] : owned & bit(k); }
  bool here(int k) const { return arm(k) ? arms[k - ARM] : owned & with & bit(k); }
  bool on(int k) const { return here(k) && (!wearable(k) || worn & bit(k)); }  // it does what it does
  int room() const { return !Parts::limit || !gTown.on ? 999 : on(PACK) ? BIG : POCKETS; }
  int load() const {  // what he wears is no load
    int n = 0;
    for (int k = 1; k < KNOWN; k++) n += here(k) && !(wearable(k) && worn & bit(k));
    for (int k = ARM + 1; k < ARM + ARMS; k++) n += here(k) * size(k);
    return n;
  }
  bool fits(int k) const { return load() + size(k) <= room(); }
  int spare = 0;         // the last one that found no room and went home, and until when he may still have it for another
  float spareTill = -1;
  // Never refused. Says in one line where it is now.
  std::string give(int k) {
    if (!arm(k)) owned |= bit(k);
    else if (!has(k)) armHome[k - ARM] = true;
    if (wearable(k) && k != ROSE) return worn |= bit(k), with |= bit(k), "You have it on.";  // the glasses change the weather: he puts them on himself
    if (here(k)) return "";
    if (fits(k)) return take(k, true), on(PACK) ? "It is in your backpack." : "It is in your pocket.";
    spare = k, spareTill = gTime + 90;
    return fmt("Your %s full: it goes home. [I] now, to swap it for something.", on(PACK) ? "backpack is" : "pockets are");
  }
  void take(int k, bool yes) {
    if (!arm(k)) return void(with = yes ? with | bit(k) : with & ~bit(k));
    const int w = k - ARM;  // the ammunition goes where its weapon goes
    if (arms[w] == yes) return;
    arms[w] = yes, armHome[w] = !yes;
    int &from = yes ? shotsHome[w] : shots[w], &to = yes ? shots[w] : shotsHome[w];
    to = to + from > 400 ? 400 : to + from, from = 0;
  }
  void wear(int k, bool yes) { worn = yes ? worn | bit(k) : worn & ~bit(k); }
  void need(int k) { owned |= bit(k), with |= bit(k); }  // for a job, whether there is room or not
  void gone(int k) { owned &= ~bit(k), with &= ~bit(k), worn &= ~bit(k); }
  void set(uint64_t o, uint64_t w, uint64_t h) {
    owned = o, worn = w, with = h, spare = 0;
    if (!has(DECK)) owned |= FIRST, worn |= FIRST;
    if (with & OLD) with = owned & ~(worn & FIRST ? 0 : FIRST);  // then the skateboard was worn or put away, and the glasses always at hand
  }
};
static Gear gear;
