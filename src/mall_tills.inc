  // Use the same spot for the till, the clerk and the offer on E.
  float till(const Bay &q) const {
    vec2 u = norm(q.b - q.a), v{u.y, -u.x};
    vec2 l = (q.left - q.a) * scale, r = (q.right - q.b) * scale;
    float d = std::min(dot(l, v), dot(r, v)), c = len(q.b - q.a) * scale / 2;
    if (!d && q.store.trade == 'S') return 6;
    float z = std::min(6.f, d - ((q.store.trade | 32) == 'b' ? 3.41f : 1.78f));
    if (z > 2 && c + z * dot(r, u) / d > 1.5f && c - z * dot(l, u) / d > 1.5f) return z;
    return 0;
  }
  static bool salon(const char *s) {
    return strstr(s, "Diamond Cuts") || strstr(s, "HAIR") || strstr(s, "Hair") || strstr(s, "Barber") || strstr(s, "Fades") || strstr(s, "Salon");
  }
  enum Food { GRILL, BURGERS, PITA, SUBS, CHICKEN, WOK, CAFE, SCOOPS, CANDY, DOGS };
  struct Menu {
    int kind;
    const char *dish, *main, *side;
    unsigned colour;
  };
  static Menu menu(const Tenant &s) {
    auto has = [&](const char *word) { return strstr(s.name, word) != nullptr; };
    if (s.hours == SNACK) return {DOGS, "two hot dogs, bun and pop", "HOT DOG   1", "BUN   3", 0x214b5a};
    if (has("Hubbard")) return {GRILL, "fish and chips", "FISH   10", "FRIES   3", 0x583c28};
    if (has("Little Panda")) return {WOK, "noodle bowl", "NOODLES   9", "RICE   7", 0xc83b3c};
    if (has("Mexican Taco")) return {PITA, "tacos and a pop", "TACOS   9", "NACHOS   6", 0x3d7853};
    if (has("PIZZERIA")) return {GRILL, "slice and a pop", "SLICE   6", "WINGS   7", 0xb83925};
    if (has("ROTISSERIE")) return {CHICKEN, "chicken and potatoes", "CHICKEN   9", "SIDES   3", 0xcf4b32};
    if (has("Donut Cafe")) return {CAFE, "coffee and donut", "DONUT   3", "COFFEE   4", 0x6f3720};
    if (has("Burger")) return {BURGERS, "burger and fries", "BURGER   9", "FRIES   4", 0x974532};
    if (has("Thaifoon")) return {WOK, "pad thai", "NOODLES   9", "RICE   4", 0x9a612a};
    if (has("PASTRY HOUSE")) return {CAFE, "baklava and coffee", "BAKLAVA   6", "COFFEE   4", 0x26625a};
    if (has("GRILL HOUSE") || has("PIN GRILL")) return {GRILL, "steak and fries", "STEAK   9", "SALAD   3", 0x623433};
    if (has("Poke")) return {WOK, "poke bowl", "POKE   9", "RICE   4", 0x237072};
    if (has("SUSHI")) return {WOK, "sushi rolls", "MAKI   9", "MISO   3", 0x253d47};
    if (has("GREEN WINDOW") || has("Green Window")) return {SUBS, "garden salad", "SALAD   9", "BOWL   8", 0x417345};
    if (has("SANDWICH")) return {SUBS, "beef sandwich", "BEEF   9", "FRIES   4", 0xa7352b};
    if (has("BUBBLE TEA")) return {CAFE, "taro bubble tea", "TARO   5", "MANGO   5", 0x713e82};
    if (has("JUICE")) return {CAFE, "orange smoothie", "ORANGE   5", "BERRY   5", 0xa04b1b};
    if (has("POPCORN")) return {CANDY, "caramel popcorn", "CARAMEL   5", "SALTED   4", 0x2c5384};
    if (has("WORTLEY ROLLS")) return {CAFE, "cinnamon roll", "ROLL   5", "COFFEE   4", 0x7a4332};
    if (has("PRETZELS")) return {CAFE, "warm pretzel", "TWIST   5", "DIP   2", 0x874328};
    if (has("BURGER")) return {BURGERS, "burger and fries", "BURGER   9", "FRIES   4", 0xa83325};
    if (has("GYRO")) return {PITA, "gyro and rice", "GYRO   9", "PITA   6", 0x265885};
    if (has("SUBS")) return {SUBS, "sub and a pop", "SUB   9", "SOUP   5", 0x337547};
    if (has("RIO TALBOT")) return {SUBS, "tacos and a pop", "TACOS   9", "NACHOS   6", 0x6c3866};
    if (has("CHICKEN")) return {CHICKEN, "chicken and fries", "CHICKEN   9", "WINGS   7", 0x962b26};
    if (has("WOK") || has("RICE")) return {WOK, "noodle bowl", "NOODLES   9", "RICE   7", 0x993328};
    if (has("ICE CREAM")) return {SCOOPS, "two scoops", "CONE   5", "CUP   4", 0x8d4d73};
    if (has("SWEETS")) return {CANDY, "a bag of sweets", "FUDGE   5", "TRUFFLE   3", 0x543028};
    if ((s.trade | 32) == 'y') return {CAFE, "latte and muffin", "LATTE   5", "MUFFIN   3", 0x365252};
    return {GRILL, "lunch combo", "MELT   9", "WRAP   8", 0x543535};
  }
  struct Counter {
    vec3 p, out;
    const char *name;
    char sells;
    int hours;
    const char *dish;
    bool registerLane = false;
  };
  std::vector<Counter> counters;
  struct ATM { vec2 at; float angle; const char *bank; };
  std::vector<ATM> machines;
  void checkouts() {
    for (auto &atm : machines)
      counters.push_back({world(atm.at), yawDir(yaw + atm.angle + PI / 2), atm.bank, 'm', HALL, nullptr});
    for (auto &b : bays) {
      if (b.store.display) continue;
      auto name = b.store.name;
      auto has = [&](const char *word) { return strstr(name, word) != nullptr; };
      char k = b.store.trade | 32, sells = 0;
      const char *dish = nullptr;
      switch (k) {
        case 'r': case 'y': case 'b':
          sells = k == 'y' ? 'c' : 'f';
          dish = menu(b.store).dish;
          break;
        case 's': sells = 's'; break;
        case 'c': sells = has("OUTDOORS") ? 's' : 'w'; break;
        case 'h': sells = 'i'; break;
        case 'n': if (salon(name)) sells = 'h'; break;
        case 'g': if (has("VARIETY")) sells = 'l'; else if (has("LOONIE LANE")) sells = 'g'; break;
        case 'x': sells = 'p'; break;
        case 'o':
          if (has("BANK") || has("TRUST") || has("SAVINGS")) sells = 'm';
          if (has("Therapy Clinic") || has("Dental Clinic")) sells = 'p';
          break;
        default: break;
      }
      if (!sells) continue;
      vec3 out = xdir(along(b.a, b.b), {0, 0, 1});
      float depth = till(b);
      vec3 pos = world((b.a + b.b) * .5f) - out * (dish && k != 'b' ? 0 : depth > 0 ? depth : 1.6f);
      counters.push_back({pos, out, name, sells, b.store.hours, dish});
    }
  }
