#pragma once
// ---- what he owns besides clothes: on him, with him in his pockets or
// backpack, or at home ---- By number, in the save of the character. A number
// this version does not know is kept as it is. What a thing does is where it is
// done: search for its name. The page is things_page.h.
struct Gear {
  enum {
    ROSE = 1,
    DECK,
    PACK,
    BOOTS,
    COAT,
    SHINE,
    LIGHTS,
    LAMP,
    KIT,
    LENS,
    RADIO,
    WATCH,
    PASS,
    FLASK,
    WINGS,
    STICK,
    KNOWN
  };
  static constexpr int
      ARM = 40,
      ARMS = 4; // from here on weapons, by their number (Weapon in vehicles.h).
                // They live in hero.has and hero.ammo while he has them with
                // him, those at home here
  static constexpr int MOST = 64, POCKETS = 4, BIG = 10;
  static constexpr uint64_t
      FIRST = 1ull << DECK,
      OLD = 1ull << 63; // FIRST: what everybody begins with. OLD in with: a
                        // save from before things had a place, see sort()
  struct Kind {
    const char *name, *does, *from;
  };
  static const Kind &kind(int k);

  static bool arm(int k);
  static int size(int k);
  static bool *arms; // hero.has and hero.ammo, set in vehicles.h
  static int *shots;
  bool armHome[ARMS] = {};
  int shotsHome[ARMS] = {};
  uint64_t owned = FIRST, worn = FIRST,
           with = FIRST; // worn: on his body, only of what can be worn. with:
                         // not at home, whether worn or carried
  static uint64_t bit(int k);
  static bool wearable(int k);
  bool has(int k) const;
  bool here(int k) const;
  bool on(int k) const; // it does what it does
  int room() const;
  int loot = 0; // places taken by what is not his, see burgle.h
  int load() const;

  bool fits(int k) const;
  int spare = 0; // the last one that found no room and went home, and until
                 // when he may still have it for another
  float spareTill = -1;
  // Never refused. Says in one line where it is now.
  std::string give(int k);

  void take(int k, bool yes);

  void wear(int k, bool yes);
  void need(int k); // for a job, whether there is room or not
  void gone(int k);
  void set(uint64_t o, uint64_t w, uint64_t h);
};
extern Gear gear;
