// Inside Gigs. Keep each stack together, even when it goes to the cover.
  struct Customer {
    int app = OFF;
    uint32_t seed = 0;
    std::string name;
    bool taken = false;
  } regular;
  bool requested = false;
  using Bid = std::vector<Order>;
  std::vector<Bid> choices;
  float age = 0;
  vec3 origin;
  int by = -1, firstSlot = 0;
  int placesOnPage() const { return rating < 4 ? 1 : rating < 4.8f ? 2 : 3; }
  bool browsing() const { return !row.empty() && row[0].does == TAKE; }
  const char *nextRank() const {
    if (rating < 4) return "At 4.00   Two offers and full pay";
    if (rating < 4.8f) return "At 4.80   Three offers, +10% pay";
    if (rating < 4.9f) return "At 4.90   Long runs, +15% pay";
    return "Top rated   +15% and big tips";
  }
  static const char *special(const Order &o) {
    switch (o.kind) {
      case HURRY: return "Rush, tight clock";
      case PATIENT: return "No rush";
      case SHADY: return "Off books, -3 karma";
      case GENEROUS: return "Big tip for 5 stars";
      case LOUD: return "Loud night owl";
      case BRITTLE: return o.what == "a birthday cake" ? "Fragile cake" : "Mind the bumps";
      case GRUMP: return "Grumpy, no tip";
      case LONG_RUN: return "Long haul";
      case REGULAR: return "Regular, big tip";
      case STACK: return "Two drops";
      default: return "Local";
    }
  }
  static long total(const Bid &b) { return b.front().pay + (b.size() > 1 ? b.back().pay : 0); }
  static float metres(const Bid &b) { return b.front().distance + (b.size() > 1 ? b.back().distance : 0); }
  static float seconds(const Bid &b) { return b.front().seconds + (b.size() > 1 ? b.back().seconds : 0); }
  static std::string estimate(const Bid &b) {
    return dist(metres(b)) + fmt("   %d min", std::max(1, (int)roundf(seconds(b) / 60)));
  }
  static float allowance(const Order &o) { return o.kind == HURRY ? .8f : o.kind == PATIENT ? 1.35f : 1.f; }
  void variety(int slot) {
    Order &o = offer[0];
    o.slot = slot;
    const bool night = part() == 5 || part() == 0;
    if (rating < 4) o.kind = GRUMP;
    else if (!slot && requested && !regular.taken && regular.app == as) {
      o.kind = REGULAR, o.who = regular.name, o.seed = regular.seed;
    } else if (offer.size() > 1) o.kind = STACK;
    else if (slot == 2) o.kind = rating >= 4.9f ? LONG_RUN : GENEROUS;
    else if (slot == 1) {
      if (as == COURIER && o.frail > 1 && (choices.empty() || choices[0][0].kind != BRITTLE)) o.kind = BRITTLE;
      else if (as == DRIVER && r.chance(.28f)) o.kind = SHADY;
      else o.kind = HURRY;
    } else if (as == DRIVER && night && r.chance(.65f)) o.kind = LOUD;
    else if (as == COURIER && o.frail > 1.3f) o.kind = BRITTLE;
    else if (rating >= 4.9f && r.chance(.5f)) o.kind = GENEROUS;
    else o.kind = PATIENT;
    const float extra = o.kind == SHADY ? 1.28f : o.kind == HURRY || o.kind == BRITTLE ? 1.16f :
                        o.kind == LOUD || o.kind == LONG_RUN ? 1.08f : o.kind == GENEROUS ? .88f : 1.f;
    o.pay = lroundf(o.pay * extra);
  }
  float filled = 0;  // when the last one came on
  bool readable(size_t i) const { return i < choices.size() && (i + 1 < choices.size() || gTime - filled > .8f); }  // E meant for the empty place does not take it
  void clearChoices() { choices.clear(), find = Find(), age = 0, by = -1; }
  void fill(float dt) {
    const int m = means();
    if (by != m || (!browsing() && (age > 55 || len(flat(hero.p - origin)) > (m == MOTOR ? 350 : 110)))) {  // never under his eyes while he drives on
      clearChoices();
      origin = hero.p, by = m;
      firstSlot = browsing() ? 0 : r.i(placesOnPage());
    }
    age += dt;
    if ((int)choices.size() >= placesOnPage()) return;
    bool used[3] = {};
    for (const auto &b : choices) used[b.front().slot] = true;
    int slot = firstSlot;
    while (used[slot]) slot = (slot + 1) % placesOnPage();
    if (!seek(slot)) return;
    for (const auto &b : choices)
      if (b.front().from.name == offer.front().from.name && b.front().to.name == offer.front().to.name) return offer.clear();
    choices.emplace_back();
    choices.back().swap(offer);
    filled = gTime;
  }
  void selectBid(size_t i) {
    find = Find();
    offer.swap(choices[i]);
    near_ = offer.front().map->near_;
    choices.erase(choices.begin() + i);
  }
  void showBids() {
    title = app(as), at = 0;
    for (int i = 0; i < placesOnPage(); ++i) row.push_back({TAKE, "Take trip", nullptr});
    row.push_back({HOME, "Home", nullptr});
    row.push_back({GO_OFF, "Go offline", nullptr});
  }
