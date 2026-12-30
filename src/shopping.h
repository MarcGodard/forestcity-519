// ============================================================================
//  11b. SHOPPING
//     Every shop a city pack knows sells something at its door: what, stands
//     in the pack (SELLS in tools/city_shops.py). Prices, hours and wares hang
//     on the shop itself, so the same door offers the same thing tomorrow.
// ============================================================================

// Clothes and hair by the number of the outfit he bought, 0 what his karma gives him. Kept in the save.
static Look dressed(const Person &me, int outfit, int hair, int step) {
  Look l = !me.made() ? karmaLook(step) : outfit ? skaterLook() : me.v[Person::OWN] || !step ? me.own() : karmaLook(step);
  if (outfit) {
    Rng r(outfit * 7919);
    const Look c = citizenLook(r);
    l.top = c.top, l.top2 = c.top2, l.pants = c.pants, l.shoe = c.shoe, l.sole = c.sole, l.trim = c.trim, l.topT = c.topT, l.longS = c.longS, l.stripes = c.stripes, l.open = c.open, l.shoeT = c.shoeT;
    l.hatT = c.hatT, l.hat = c.hat, l.hairT = l.hatT && l.hairT == 10 ? 3 : l.hairT, l.glasses = c.glasses, l.baggy = r.r(1.f, 1.5f);
  }
  if (me.made()) me.body(l);
  if (hair) {
    Rng r(hair * 104729);
    static const unsigned col[] = {0x2c1c12, 0x14100e, 0x5a3a20, 0xa8783c, 0x8a2c1c, 0x3a6ad8, 0xd84a9a, 0xd8d4cc};
    l.hatT = 0, l.hair = rgb(col[r.i(8)]), l.beard = l.fem ? 0 : r.i(4);
    static const int cut[] = {0, 1, 2, 3, 4, 6, 7, 9};  // no more of them: the number is in saves and on the wire
    l.hairT = cut[r.i(8)];
  }
  return l;
}

static bool prowls(vec3 door);  // burgle.h: by night, the hours read: the next E is for the door itself
static int storyOff(vec3 door);  // stories.h: percent he gets off there, for old times' sake
struct Shopping {
  struct Door {
    vec3 p;
    char sells;
    int name;
    uint32_t seed;
    float yaw;  // the way out
    const Week *week;  // its real hours, or none
    const Mall *mall = nullptr;
    const Mall::Counter *counter = nullptr;
    const char *title() const { return counter ? counter->name : gTown.text(name); }
  };
  std::vector<Door> door;  // within reach of the player
  int outfit = 0, hair = 0;
  Person me;
  vec3 mid{1e9f, 0, 0};
  float restT = 0, signT = 0;  // signT: he reads the hours on the door
  double visitT = 0;
  int parcels = 0;
  const Mall::Counter *order = nullptr;
  int orderSite = 0;
  float orderT = 0;
  uint32_t sign = 0;           // which one
  Rng luck{(uint32_t)time(nullptr)};
  std::string teller;  // the bank whose door he has just gone through, see Game::menu

  void dress(int o, int h) {
    player.look = heroLook = dressed(me, outfit = o, hair = h, karma.step_);
    season = gEnv.season;
    if (!me.made() && !outfit) player.look = heroLook = wintered(heroLook, hair);
    equip(player.look), heroLook = player.look;
  }
  static void equip(Look &l) {  // what of his gear is to be seen
    if (gear.on(Gear::ROSE)) l.glasses = 6;
    if (gear.on(Gear::COAT)) l.topT = 5, l.longS = true, l.open = l.stripes = false, l.pat = 0, l.top = rgb(0x24364a), l.top2 = rgb(0xd07a2c), l.wear = (l.wear & ~(WR_SHORTS | WR_HOOD | WR_SCARF)) | WR_GLOVES, l.glove = rgb(0x1c1d21);
    if (gear.on(Gear::BOOTS)) l.sculpt.footwear = 0, l.shoeT = 2, l.shoe = rgb(0x3a2a1c), l.sole = rgb(0x17171a), l.wear &= ~WR_SHORTS;
    if (gear.on(Gear::PACK)) l.bag = 1, l.bagC = rgb(0x4a5a34);
    if (gear.on(Gear::SHINE)) l.wear |= WR_VEST;
    if (gear.on(Gear::RADIO)) l.phones = true;
  }
  int shelf = 0;  // what of it he looks at
  int season = -1;
  void weather() {
    if (season != gEnv.season) dress(outfit, hair);
  }

  static bool shut(char k, float h, int &at) {  // at: the hour it opens
    int a = 9, b = 21;
    if (k == 'b') a = 11, b = 26;
    if (k == 'c') a = 6, b = 22;
    if (k == 'f') a = 7, b = 24;
    if (k == 'g' || k == 'p') a = 8, b = 23;
    if (k == 'l') a = 0, b = 24;
    if (k == 'a' || k == 'x') a = 8, b = 20;
    at = a;
    return !(h >= a && h < b) && !(h + 24 < b);
  }
  static constexpr unsigned GOLD = 0xe6c34a;
  static bool isBank(const char *name) {  // the names of the city's file and what tools/city_shops.py makes up
    const std::string s = std::string(" ") + name + " ";
    for (const char *w : {" BANK ", " TRUST ", " SAVINGS ", " CREDIT CO. ", " CREDIT UNION "})
      if (s.find(w) != std::string::npos) return true;
    return false;
  }
  static bool bank(const TownHouse::Shop &s) { return s.trade == 'O' && isBank(gTown.text(s.name)); }  // the pack has them as offices that sell nothing. A capital: a chain, and so an invented name
  static bool doorOf(const TownHouse &h, const Town::Shop &s, Door &o) {
    if (Mall::building(h)) return false;
    const char k = s.sells == 'k' ? 0 : s.sells ? s.sells : bank(s) ? 'm' : 0;  // 'k', jewels and loans: these are real shops with their real names, only invented ones sell arms
    if ((!k && s.week < 0) || s.wall >= (int)h.p.size()) return false;
    const vec2 a = h.p[(s.wall + 1) % h.p.size()], b = h.p[s.wall], d = norm(b - a), q = a + (b - a) * s.x + d * Kit::doorOff(s, len(b - a));
    o = {{q.x - d.y * .9f, gTown.lift(q.x - d.y * .9f, q.y + d.x * .9f) + 1, q.y + d.x * .9f}, k, s.name, (uint32_t)(s.name * 2654435761u + (uint32_t)(q.x * 3)), atan2f(d.x, -d.y), s.week < 0 ? nullptr : &gTown.weeks[s.week]};
    return true;
  }
  static bool open(const Door &d) {  // among others nobody shuts a shop whose hours are not known
    int at;
    if (d.mall) return d.mall->open(d.counter->hours);
    return d.week ? d.week->till(gEnv.day, (int)(gEnv.hour * 60)) >= 0 : gEnv.live || !shut(d.sells, gEnv.hour, at);
  }
  void look_(vec3 c) {
    if (len(flat(c - mid)) < 12) return;
    mid = c;
    door.clear();
    for (auto m = Mall::nearby({c.x, c.z}); m; m = m->above)
      for (const auto &q : m->counters) {
        if (len(flat(q.p - c)) > 80) continue;
        uint32_t key = uint32_t(m->seed + (m->rise ? 65536 : 0)) * 2654435761u + uint32_t(&q - m->counters.data());
        door.push_back({q.p + vec3{0, 1, 0}, q.sells, 0, key, atan2f(q.out.z, q.out.x), nullptr, m, &q});
      }
    for (int j = -1; j <= 1; j++)
      for (int i = -1; i <= 1; i++) {
        const float x = c.x + i * Town::T, z = c.z + j * Town::T;
        if (!(x >= gTown.x0 && z >= gTown.z0 && x < gTown.x1 && z < gTown.z1)) continue;
        const TownTile &t = gTown.get(gTown.ix(x), gTown.iz(z));
        for (size_t n = 0; n < t.house.size(); n++) {
          const TownHouse &h = t.house[n];
          for (auto &s : h.shop) {
            Door e;
            if (doorOf(h, s, e) && len(flat(e.p - c)) < 150 && !gWrecks.of(Wrecks::id(t, (int)n)).down) door.push_back(e);
          }
        }
      }
  }
  const Week *weekAt(vec3 p, char sells) {  // the hours of the shop of that kind whose door is nearest, if they are known
    look_(hero.p);
    const Door *o = nullptr;
    for (auto &d : door)
      if (d.sells == sells && len(flat(d.p - p)) < (o ? len(flat(o->p - p)) : 12)) o = &d;
    return o ? o->week : nullptr;
  }
  void sold(const char *what, const std::string &line, unsigned col = 0xf5c22a) {
    gKeys.act = false;
    restT = .6f;
    snd.play(SX_CATCH, .6f, 0, 1.3f);
    if (what) gDash.say(what, line, col, 2.5f);
    else gDash.hint(line, 3);
  }
  void handed(int k) {  // a new piece of gear, from wherever
    const std::string where = gear.give(k);
    std::string n = Gear::kind(k).name;
    for (char &c : n) c = (char)toupper((unsigned char)c);
    sold(n.c_str(), where, 0x7af08a);
    dress(outfit, hair);
  }
  bool counter() {
    if (hero.mode != PM_FOOT || hero.heat > 0 || hero.busted || hero.dead || missions.cur >= 0 ||
        gDash.owned() || places.busy() || missions.ask || !player.ground || player.act != Player::A_MOVE) return false;
    vec3 p = hero.p - vec3{RowHouse::x, 0, RowHouse::z};
    if (fabsf(p.x + 2.67f) > 1.36f || p.z < -2.33f || p.z > -.9f || p.y > -1.5f || gTown.file != "london-on") return false;
    if (!Env::weekday(gEnv.day) || gEnv.hour < 10 || gEnv.hour >= 18)
      return gDash.own("Closed. Monday to Saturday, 10 AM to 6 PM."), true;
    if (restT > 0) return true;
    gDash.own("[E] Buy one cigar   $15");
    if (gKeys.act) {
      gKeys.act = false;
      if (places.spend(15)) {
        ++parcels;
        visitT = 300;
        restT = 1.5f;
        gDash.tipT = 0;
      } else restT = 2.5f;
    }
    return true;
  }
  void carry(Snap &s) const {
    if (gHose.held || missions.cur >= 0 || hero.mode != PM_FOOT || s.item || player.deckOut ||
        player.act != Player::A_MOVE || player.aiming || player.stow < .9f || hero.heat > 0) return;
    const MallPaths *a = W.mallAt(hero.p);
    if (a && a->mall->seed == orderSite) MallTray::carry(s, player.look.scale, MallTray::order(order->dish));
  }
  void step(float dt, bool seated) {
    if (order && ((orderT -= dt) <= 0 || hero.dead || hero.busted || hero.hp <= 0 || hero.heat > 0 || hero.mode != PM_FOOT))
      order = nullptr;
    if (!gTown.on || hero.hp <= 0 || denAt(hero.p)) return;  // behind its door already
    restT = std::max(0.f, restT - dt);
    if (counter()) return;
    look_(hero.p);
    Vehicle *c = hero.veh >= 0 && hero.mode == PM_CAR ? &cars.v[hero.veh] : nullptr;
    const bool foot = hero.mode == PM_FOOT;
    const Door *at = nullptr;
    float best = 3.4f;
    signT = std::max(0.f, signT - dt);
    for (auto &d : door) {
      const float l = len(flat(d.p - hero.p));
      if (d.mall) {
        if (l > 2.15f || fabsf(hero.p.y + 1 - d.p.y) > 1.6f || !foot) continue;
        const auto *floor = W.mallAt(hero.p);
        if (!floor || floor->mall != d.mall || !W.clear(hero.p + vec3{0, 1.45f, 0}, d.p + vec3{0, .45f, 0})) continue;
      }
      if (d.sells == 'm' && l < 60) beacons.add(onLand(d.p), .7f, GOLD, false);  // d.p is chest high
      if (d.sells && strchr("xaswhp", d.sells) && l < 90) gDash.blip(d.p, d.sells == 'x' ? 0xf5c22a : d.sells == 'a' ? 0x6ab0ff : d.sells == 'p' ? 0x6ae08a : 0xe8e4da, d.sells == 'x' ? BI_CAR : BI_DOT);
      const bool drive = d.sells == 'a' && missions.cur != Missions::TRADE && c && c->s().cls != VC_BICYCLE;
      if (!foot && !drive) continue;
      const float r = drive ? l - 9 : l;
      if ((r < best ? !at || !at->sells || d.sells : r < 3.4f && at && !at->sells && d.sells) && fabsf(hero.p.y - d.p.y) < 3.5f) best = r, at = &d;  // one that sells nothing only tells its hours: it stands back
    }
    if (!at || seated || restT > 0 || gDash.owned() || (c && len(c->v) > 1.5f) || hero.heat > 1) return;
    const std::string name = at->title();
    const uint32_t s = at->seed;
    const std::string now = at->week ? at->week->now(gEnv.day, gEnv.hour) : "", label = at->week && now[0] == 'O' ? name + ", o" + now.substr(1) : name;
    if (at->week && (now[0] == 'C' || !at->sells)) {
      if (!foot) return;
      if (sign == s && prowls(at->p)) return;
      if (gKeys.act) gKeys.act = false, signT = signT > 0 && sign == s ? 0 : 8, sign = s;
      return gDash.hint(signT > 0 && sign == s ? name + ": " + at->week->all() : name + ": " + now + ".   E: all hours", .2f);
    }
    if (int opens; !open(*at)) {
      if (at->mall) return gDash.hint(name + " is closed.", .2f);
      shut(at->sells, gEnv.hour, opens);
      if (foot) gDash.hint(name + " is closed. It opens at " + std::to_string(opens) + (opens < 12 ? " AM." : " PM."), .2f);
      return;
    }
    const auto offer = [&](const std::string &what, long price, bool need = true, const char *not_ = "", const std::string &more = "") {
      if (price > 0) price = std::max(1L, price * (100 - storyOff(at->p)) / 100);
      const std::string tip = need ? "E: " + what + ", $" + commas(price) + more + "  (" + label + ")" : label + ": " + not_;
      const bool read = gDash.tip == tip;  // on the screen when he pressed. Others write over it later in the tick, then E is for them
      if (gDash.tipT <= 0 || gDash.tip.compare(0, 7, "That is")) {
        if (at->counter && at->counter->dish) gDash.own(tip);  // the till before a chair beside it
        else gDash.hint(tip, .2f);
      }
      return need && read && gKeys.act && places.spend(price);
    };
    const auto back = [&](bool changed) {  // his own again, for nothing
      if (!changed || !gKeys.retry) return false;
      gKeys.retry = false;
      return true;
    };
    const auto heal = [&](float k) { hero.hp = std::min(1.f, hero.hp + k); };
    const bool hurt = hero.hp < .99f;
    if (at->counter && at->counter->dish) {
      bool snack = at->sells == 'c';
      if (hero.heat > 0 || order) return;  // one meal at a time: with a tray in hand E is for a chair
      if (offer(at->counter->dish, snack ? 8 : 12)) {
        heal(snack ? .25f : .6f);
        hero.stamina = 1;
        order = at->counter;
        orderSite = at->mall->seed;
        orderT = 120;
        player.onBack = true;
        sold(nullptr, order->hours == Mall::CINEMA ? "Take your popcorn into the film." :
                      "Your order is ready. Find an empty seat to eat here.");
      }
      return;
    }
    switch (at->sells) {
      case 'i':
        if (Parts::wares && offer("ice boots", 90, !gear.has(Gear::BOOTS), "you own a pair of ice boots")) handed(Gear::BOOTS);
        break;
      case 'm':
        gDash.hint("E: your money at the bank  (" + label + ")", .2f);
        if (gKeys.act) gKeys.act = false, restT = .6f, teller = name;
        break;
      case 'f': {
        static const char *dish[] = {"today's special", "a big plate", "lunch for one", "the house favourite"};
        if (offer(dish[s % 4], 11 + s / 7 % 12)) heal(.6f), sold("THAT HIT THE SPOT", name);
        break;
      }
      case 'c':
        if (offer("coffee and something sweet", 5 + s / 7 % 4)) heal(.25f), sold("COFFEE", name);
        break;
      case 'b':
        if (offer("something cold", 8)) heal(.2f), sold("CHEERS", name);
        break;
      case 'g':
        if (!karma.box && gKeys.retry && places.spend(Karma::BOX))
          gKeys.retry = false, karma.box = true, sold("A BOX FOR THE FOOD BANK", "Somebody will eat tonight", 0x7af08a);
        else if (const std::string more = karma.box ? "" : fmt("   T: a box for the food bank, $%ld", Karma::BOX); offer("a bag of groceries", 24, true, "", more))
          heal(.8f), sold("GROCERIES", name);
        break;
      case 'p':
        if (const bool kit = Parts::wares && !gear.has(Gear::KIT); kit && gKeys.retry) {
          gKeys.retry = false;
          if (places.spend(25)) handed(Gear::KIT);
        } else if (offer("patched up, good as new", 30, hurt, kit ? "nothing wrong with you.   T: a first aid kit to take along, $25" : "nothing wrong with you", kit ? "   T: a first aid kit to take along, $25" : ""))
          heal(1), sold("GOOD AS NEW", name, 0x6ae08a);
        break;
      case 'l':
        if (offer("scratch ticket", 5)) {
          const int k = luck.i(5000), won = !k ? 5000 : k < 50 ? 100 : k < 300 ? 20 : k < 1300 ? 5 : 0;
          if (won) places.pay(won);
          sold(won >= 100 ? "WINNER!" : won ? "A small win" : "Not a winner", won ? "$" + commas(won) + " on a scratch ticket" : "Please play again");
        }
        break;
      case 'w':
        if (back(outfit)) dress(0, hair), sold("BACK TO NORMAL", name);
        else if (offer("a new outfit", 45 + s / 7 % 10 * 15, true, "", outfit ? "   T: your own clothes back" : "")) dress(1 + luck.i(9999), hair), sold("NEW CLOTHES", name);
        break;
      case 'h':
        if (back(hair)) dress(outfit, 0), sold("BACK TO NORMAL", name);
        else if (offer("a haircut", 25 + s / 7 % 4 * 5, true, "", hair ? "   T: your own hair back" : "")) dress(outfit, 1 + luck.i(9999)), sold("LOOKING SHARP", name);
        break;
      case 's':
      {
        static const struct {
          int k;  // 0: a bat
          long price;
          const char *what;
        } W[] = {{Gear::PACK, 60, "a backpack, room for ten things"}, {0, 35, "a baseball bat"}, {Gear::BOOTS, 90, "boots with teeth for the ice"}, {Gear::COAT, 140, "a warm winter coat"}, {Gear::LAMP, 30, "a headlamp"}, {Gear::LIGHTS, 25, "bicycle lights"}};
        const int n = (int)(sizeof W / sizeof *W);
        const bool keys = name.find("LOCK") != std::string::npos;  // a locksmith has no coats
        // A weapon comes from a chain of our own making, never from a store that is really there.
        const bool ours = [&] { for (const char *n : {"MAPLE & NAIL", "THAMES BUILDING SUPPLY", "FORKS OUTDOORS"}) if (name.find(n) != std::string::npos) return true; return false; }();
        const auto left = [&](int i) { return W[i].k ? Parts::wares && (Parts::limit || W[i].k != Gear::PACK) && !gear.has(W[i].k) && (!keys || W[i].k == Gear::LIGHTS || W[i].k == Gear::LAMP) : ours && !gear.has(Gear::ARM + WP_BAT); };
        int more = 0;
        for (int i = 0; i < n; i++) more += left(i);
        for (int i = 0; i < n && !left(shelf % n); i++) shelf++;
        if (more > 1 && gKeys.retry) {
          gKeys.retry = false;
          do shelf++; while (!left(shelf % n));
          snd.play(SX_CLICK, .4f, 0, 1.5f);
        }
        const auto &q = W[shelf % n];
        if (!offer(q.what, q.price, more > 0, "you have it all", more > 1 ? "   T: something else" : "")) break;
        if (!q.k) places.take(PU_BAT), sold("BATTER UP", hero.has[WP_BAT] ? name : "It waits at home");
        else handed(q.k);
        break;
      }
      case 'a':
        if (!c) {
          gDash.hint(label + ": drive up in a car and it gets fixed", .2f);
        } else if (const float bad = 1 - c->health; c->wrecked)
          gDash.hint(label + ": that one is past saving", .2f);
        else if (offer("fix the " + std::string(c->s().name), 40 + (long)(bad * 360), bad > .02f || c->dent >= 0 || c->broken, "nothing to fix"))
          Places::mend(*c), sold("FIXED", name, 0x6ab0ff);
        break;
      case 'x': {
        static const struct {
          int kind;
          long price;
        } on[] = {{VK_SCOOTER, 900}, {VK_COMPACT, 1800}, {VK_SEDAN, 2600}, {VK_SPORTBIKE, 3000}, {VK_VAN, 3500}, {VK_CHOPPER, 4200}, {VK_SUV, 5200}, {VK_MUSCLE, 7000}, {VK_TRUCK, 9000}, {VK_SPORT, 14000}, {VK_LIMO, 22000},
                  {VK_HATCH, 4600}, {VK_MINIVAN, 5400}, {VK_SALOON, 5900}, {VK_CROSS, 8800}, {VK_PICKUP, 11500}};
        static const unsigned paint[] = {0xc8ccd0, 0x17181c, 0x8a1c1c, 0x1c3f8a, 0x2a5a3a, 0xe8e6e0, 0xd8a51c, 0x5a5e64};
        const uint32_t today = (s ^ (uint32_t)gEnv.day * 40503u) >> 5;  // another one on the lot every day
        const auto &q = on[today % 16];
        const bool room = missions.owns.size() < 32, used = q.price > on[1].price && room;  // every lot has a cheap one, or a first car would be luck
        if (used && gKeys.retry) {
          gKeys.retry = false;  // also without the money, or the phone comes out
          if (!places.spend(on[1].price)) break;
          missions.park(VK_COMPACT, paint[(s >> 3) % 8]);
          sold("SOLD", std::string("Your used ") + VEH[VK_COMPACT].name + " waits outside your place");
        } else if (offer("buy the " + std::string(VEH[q.kind].name), q.price, room, "your street is full", used ? "   T: a used " + std::string(VEH[VK_COMPACT].name) + ", $" + commas(on[1].price) : "")) {
          missions.park(q.kind, paint[today / 16 % 8]);
          sold("SOLD", std::string("Your ") + VEH[q.kind].name + " waits outside your place");
        }
        break;
      }
    }
  }
};
static Shopping shopping;
