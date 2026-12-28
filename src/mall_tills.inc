  // Use the same spot for the till, the clerk and the offer on E.
  float till(const Bay &q) const {
    vec2 u = norm(q.b - q.a), v{u.y, -u.x};
    vec2 l = (q.left - q.a) * scale, r = (q.right - q.b) * scale;
    float d = std::min(dot(l, v), dot(r, v)), c = len(q.b - q.a) * scale / 2;
    float z = std::min(6.f, d - 1.78f);
    if (z > 2 && c + z * dot(r, u) / d > 1.5f && c - z * dot(l, u) / d > 1.5f) return z;
    return 0;
  }
  static bool salon(const char *s) {
    return strstr(s, "HAIR") || strstr(s, "Barber") || strstr(s, "Fades") || strstr(s, "Salon");
  }
  enum Food { GRILL, BURGERS, PITA, SUBS, CHICKEN, WOK, CAFE, SCOOPS, CANDY };
  struct Menu {
    int kind;
    const char *dish, *main, *side;
    unsigned colour;
  };
  static Menu menu(const Tenant &s) {
    auto has = [&](const char *word) { return strstr(s.name, word) != nullptr; };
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
  };
  std::vector<Counter> counters;
  struct ATM { vec2 at; float angle; const char *bank; };
  std::vector<ATM> machines;
  void checkouts() {
    for (auto &atm : machines)
      counters.push_back({world(atm.at), yawDir(yaw + atm.angle + PI / 2), atm.bank, 'm', HALL, nullptr});
    for (auto &b : bays) {
      auto name = b.store.name;
      auto has = [&](const char *word) { return strstr(name, word) != nullptr; };
      char k = b.store.trade | 32, sells = 0;
      const char *dish = nullptr;
      switch (k) {
        case 'r': case 'y':
          sells = k == 'r' ? 'f' : 'c';
          dish = menu(b.store).dish;
          break;
        case 'c': sells = has("OUTDOORS") ? 's' : 'w'; break;
        case 'h': sells = 'i'; break;
        case 'n': if (salon(name)) sells = 'h'; break;
        case 'g': if (has("VARIETY")) sells = 'l'; break;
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
      vec3 pos = world((b.a + b.b) * .5f) - out * (dish ? 0 : depth > 0 ? depth : 1.6f);
      counters.push_back({pos, out, name, sells, SHOP, dish});
    }
  }
