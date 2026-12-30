// ============================================================================
//  21b. HOUSES FOR SALE
//      Some hundred and fifty houses all over a city pack stand open to be
//      looked at, furnished. How they are laid out is in kit_homes.inc; here is
//      what they cost, the card at the door, and what it means to own one: he
//      sleeps there, wakes there when he comes back to the game, and what he
//      drives waits outside. Every offer is made up.
//      Any other dwelling of the city can be rented from the map (H): the same
//      without the rooms. Where he lives is nobody else's business: it is in
//      his save and in nothing that goes to other players.
// ============================================================================

static void estate_wake();
static bool houseShut(int i);  // burgle.h: locked for the night, and nobody shows it now
static bool storyHouse(vec2 door);  // tale_oak.h: somebody else has bought it
struct Homes {
  std::vector<std::string> deeds;  // "x z paid": front door and down payment, not an index: a new bake deals them anew. Where he lives comes last, and that may also be "x z rent" or "flat"
  int home = -1;           // the house of his own he lives in
  bool renting = false;    // or he rents this one; neither: the flat he began with
  Kit::Home rent;
  int moved = 0;           // the first time is free
  bool asked = false, astray = false;  // astray: a new map has nothing where he lived
  static constexpr long VAN = 100;
  // Within a circle round each home of his others do not see him, unless he wants them to. Its middle lies off the door, by a secret of his save: where he vanishes tells the blocks,
  // not the house. Who watches long enough can still guess.
  static constexpr float VEIL = 200;
  long veil[2] = {};  // the secret, 31 bits each, 32 in saves of old
  bool seen = false;
  std::vector<vec3> rings, old;  // middles: round the houses he owns or rents, and round those he has given up while he stood there, until he has left
  bool veiled(vec3 p, float more = 0) const {
    if (seen) return false;
    for (auto *l : {&rings, &old})
      for (vec3 m : *l)
        if (len(flat(p - m)) < VEIL + more) return true;
    return false;
  }
  vec3 ring(vec2 door) {
    while (!veil[0] || !veil[1])
      for (long &v : veil) v = (long)(std::random_device{}() & 0x7fffffffu);  // a long of Windows holds no more, and the save takes no negative one
    uint64_t h = (uint64_t)(uint32_t)veil[0] << 32 | (uint32_t)veil[1];
    for (int k : {(int)roundf(door.x), (int)roundf(door.y), 0}) {  // splitmix64
      h += 0x9e3779b97f4a7c15ull + (uint64_t)(uint32_t)k;
      h = (h ^ h >> 30) * 0xbf58476d1ce4e5b9ull, h = (h ^ h >> 27) * 0x94d049bb133111ebull, h ^= h >> 31;
    }
    const float a = (float)(h >> 32) / 4294967296.f * TAU, d = 60 + (float)(h & 0xffffffffu) / 4294967296.f * 80;
    return {door.x + cosf(a) * d, 0, door.y + sinf(a) * d};
  }
  int card = -1, first = -1;       // whose card is up; where theirs begin in chart.fixed
  float cardA = 0, signT = 0;
  long back = 0;  // down payments on houses a newer map no longer has
  Booth flat0{};  // what New York or the pack gave him to begin with
  vec3 ride0;
  float rideYaw0 = 0;
  static constexpr unsigned SALE = 0xf0785a, MINE = Chart::OWN;

  static const std::vector<Kit::Home> &all() { return Kit::homes(); }
  static std::string key(const Kit::Home &h) { return fmt("%d %d %ld", (int)roundf(h.door.x), (int)roundf(h.door.y), h.down()); }
  static bool rental(const std::string &k) { return k.size() > 5 && !k.compare(k.size() - 5, 5, " rent"); }
  static int find(const std::string &k) {
    float x, z, best = 4;
    int o = -1;
    if (sscanf(k.c_str(), "%f %f", &x, &z) == 2 && !rental(k))
      for (size_t i = 0; i < all().size(); i++)
        if (const float d = len(all()[i].door - vec2{x, z}); d < best) best = d, o = (int)i;
    return o;
  }
  bool owns(int i) const {
    for (auto &k : deeds)
      if (find(k) == i) return true;
    return false;
  }
  static vec3 porch(const Kit::Home &h) { return h.at(-.75f, .45f, 0); }

  void init() {  // once the lists of places and the map are there
    flat0 = SAFE, ride0 = AT_RIDE, rideYaw0 = YAW_RIDE;
    first = (int)chart.fixed.size();
    for (auto &h : all()) chart.fixed.push_back({porch(h), SALE, BI_HOME, false, nullptr});
  }
  // The street before the house, or its driveway if there is one.
  static vec3 kerb(const Kit::Home &h, float &yaw) {
    if (h.garage) {
      const vec3 p = h.at(-4.2f, 1, -(h.L + Kit::HW - 3.15f));
      bool paved = true;
      for (float x : {-1.8f, -4.2f, -6.6f}) {
        const vec3 q = h.at(x, 0, -(h.L + Kit::HW - 3.15f));
        const TownClass t = gTown.at(q.x, q.z);
        paved &= t == TC_LOT || t == TC_PAVED;
      }
      if (paved) return yaw = h.yaw(), vec3{p.x, std::max(p.y, gTown.lift(p.x, p.z) + 1), p.z};
    }
    float s = 0;
    const vec3 door = h.at(0, 0, 0);
    const int l = gMap.nearest(door, &s, {0, 0, 0}, false, 90);
    if (l < 0) return yaw = h.yaw(), h.at(-7, 1, 0);
    vec3 d, c = gMap.at(l, s, &d), n{-d.z, 0, d.x};
    if (dot(n, door - c) < 0) n = n * -1.f;
    float o = 0;
    while (o < 12 && gTown.at(c.x + n.x * o, c.z + n.z * o) == TC_ROAD) o += .25f;
    yaw = atan2f(d.z, d.x);
    return gTown.up(flat(c) + n * std::max(0.f, o - 1.2f) + vec3{0, 1, 0});
  }
  // The sign on the lawn, if it is loaded. A tile that a worker laid out before the sale comes with the old one, so this is looked at again and again.
  static void board(int i) {
    const Kit::Home &h = all()[i];
    const uint32_t tag = Kit::homeSold[i] ? 2 : 1;
    for (auto &t : W.tile)
      if (t->kind == TK_TOWN && t->state == Tile::LIVE)
        for (int k = t->prop0; k < t->prop0 + t->nprop; k++)
          if (Prop &q = W.props[k]; q.kind == PR_FORSALE && q.tag != tag && len(vec2{q.p.x, q.p.z} - h.door) < 14) q.tag = tag, W.label(q);
  }
  // From where on: a house of his own (all()[own]), one he rents (h alone), or with neither the flat he began with.
  void live(const Kit::Home *h, int own = -1) {
    vec3 at = ride0;
    float yaw = rideYaw0;
    if (h && own < 0) rent = Kit::Home(*h);
    home = own, renting = h && own < 0;
    places.rented = !h ? 1 : renting ? 2 : 0;
    std::string k = "flat";
    if (!h)
      SAFE = flat0;
    else {
      SAFE.p = renting ? doorstep(*h) : porch(*h);
      SAFE.yaw = h->yaw() + PI;
      at = kerb(*h, yaw);
      k = renting ? fmt("%.1f %.1f rent", h->door.x, h->door.y) : key(*h);
    }
    for (size_t q = 0; q < deeds.size(); q++)
      if (const int f = find(deeds[q]); f < 0 || f == own) deeds.erase(deeds.begin() + q--);
    if (h || !deeds.empty()) deeds.push_back(k);
    old.insert(old.end(), rings.begin(), rings.end());
    rings.clear();
    for (auto &q : deeds)
      if (const int i = find(q); i >= 0) rings.push_back(ring(all()[i].door));
    if (renting) rings.push_back(ring(h->door));
    if (len(at - AT_RIDE) > 1) {  // his car comes along
      auto &g = missions.gift;
      if (!missions.giftGone && g.i >= 0 && cars.v[g.i].on && cars.v[g.i].gen == g.gen && g.i != hero.veh) cars.remove(g.i);
      g = {};
    }
    AT_RIDE = at, YAW_RIDE = yaw;
  }
  static vec3 doorstep(const Kit::Home &h) {
    const vec3 p = h.at(-1.1f, 1, 0);
    return {p.x, std::max(p.y, gTown.lift(p.x, p.z) + 1), p.z};
  }
  // Stands him outside home, his eyes on his own front door if he has one: some steps before it, or fewer where that would be on the road.
  void wake() const {
    const bool own = renting || home >= 0;
    const vec3 out = yawDir(SAFE.yaw);
    W.stream(SAFE.p + out * 2.6f, {0, 0, 0}, true);
    vec3 at;
    for (float d : {renting ? 3.4f : 2.6f, 2.f, 1.3f, .6f}) {
      const vec3 p = SAFE.p + out * d;
      at = Player::freeNear(onLand(p), p.y + .5f);
      if (!own || (!Town::low(gTown.at(at.x, at.z)) && len(flat(at - p)) < 2.5f)) break;
    }
    player.fadeT = 0;
    float yaw = wrapPi(SAFE.yaw + PI);
    if (!own)  // no door of his own to look at: along the street, or whatever way has no tree or post between him and the camera
      for (float turn : {.5f, -.5f, .25f, -.25f, .75f, -.75f, 0.f, 1.f}) {
        yaw = wrapPi(SAFE.yaw + turn * PI);
        bool clear = true;
        for (float d = .9f; d < 5 && clear; d += .4f) clear = !Life::blocked(at - yawDir(yaw) * d, .45f);
        if (clear) break;
      }
    player.toFoot(at, yaw);
    player.board = true;
    mcam.yaw = cam.yaw = hero.yaw;
  }

  // ---- moving, from the big map ----
  struct Aim {
    enum Kind { NONE, FAR_OFF, NO_WAY, FLAT, OPEN, RENT } kind = NONE;
    int i = -1;
    const char *what = "";
    Kit::Home h;
  } aim;
  void point(vec2 w, float k) {  // what the cursor is on: w the place, k pixels a metre
    aim = Aim();
    if (!gTown.on) return;
    if (len(vec2{flat0.p.x, flat0.p.z} - w) * k < 13) {
      aim.kind = Aim::FLAT;
      aim.h.street = gMap.nameAt(flat0.p), aim.h.area = districtName(districtAt(flat0.p));
      return;
    }
    const bool sales = !chart.hidden(BI_HOME);  // switched off on the map: then only the house itself tells, from close by
    float best = 13 / k;
    for (size_t i = 0; i < all().size(); i++)
      if (const float d = len(all()[i].door - w); d < best && (sales || owns((int)i))) best = d, aim.i = (int)i;
    const TownHouse *t = nullptr;
    if (aim.i < 0 && k <= Chart::CLOSE) return void(aim.kind = Aim::FAR_OFF);
    if (aim.i < 0) {
      best = 7 / k;
      Kit::housesNear(w, best, [&](const TownHouse &h) {
        if (!Kit::dwelling(h) && !gTown.looks[h.look].has("home")) return;
        if (const float d = Kit::houseOff(h, w); d < best) best = d, t = &h;
      });
      if (!t) return;
      aim.i = Kit::homeOf(*t);
    }
    if (aim.i >= 0 && !owns(aim.i) && storyHouse(all()[aim.i].door)) return void((aim.kind = Aim::NO_WAY, aim.i = -1));  // somebody lives there now
    if (aim.i >= 0) return void((aim.kind = Aim::OPEN, aim.h = all()[aim.i]));
    aim.kind = Kit::homeAt(*t, aim.h) ? Aim::RENT : Aim::NO_WAY;
    aim.what = t->kind == TB_HOUSE ? "HOUSE TO RENT" : t->kind == TB_ROW ? "FLAT OVER THE SHOPS" : "FLAT TO RENT";
  }
  bool here(const Aim &a) const { return a.kind == Aim::FLAT ? !renting && home < 0 : a.kind == Aim::OPEN ? home == a.i : a.kind == Aim::RENT && renting && len(rent.door - a.h.door) < .5f; }
  long fee() const { return moved ? VAN : 0; }
  const char *bar() const {  // why he cannot move just now
    if (hero.heat > 0) return "Not with the police behind you.";
    if (hero.dead || hero.busted) return "Not now.";
    if (missions.cur >= 0) return "Finish the job first.";
    return hero.cash < fee() ? "The moving van is $100." : nullptr;
  }
  bool move(std::string &say) {  // to what the cursor is on
    static const char *const no[] = {"NO HOUSE HERE", "ZOOM IN TO SEE THE HOUSES", "NOBODY CAN LIVE THERE"};
    const char *q = aim.kind <= Aim::NO_WAY ? no[aim.kind] : here(aim) ? "YOU LIVE HERE" : aim.kind == Aim::OPEN && !owns(aim.i) ? "BUY IT AT ITS DOOR" : bar();
    if (q) return say = q, false;
    if (fee()) places.spend(fee());
    moved++, asked = true;
    const vec3 was = SAFE.p;
    live(aim.kind == Aim::FLAT ? nullptr : &aim.h, aim.kind == Aim::OPEN ? aim.i : -1);
    for (auto &b : gDash.blips)  // the map stands still
      if (b.icon == BI_FRIEND && len(b.p - was) < .1f) b.p = SAFE.p;
    snd.play(SX_CATCH, .6f, 0, 1.2f);
    say = "THIS IS HOME NOW";
    return true;
  }
  void mapCard(vec2 at, bool first) const {
    if (first) {
      const float w = std::min(510.f, ink.W - 302), x = 18;
      chart.panel(x, 78, w, 146);
      ink.text(FN_CAPS, 24, x + 18, 102, Ink::C(Menu::MINT), "WHERE DO YOU WANT TO LIVE?");
      ink.text(FN_BODY, 17, x + 18, 130, Ink::C(Menu::WHITE), "Zoom in and point at a house. You can move later.");
      ink.text(FN_BODY, 17, x + 18, 155, Ink::C(Menu::WHITE), pads.on ? "Press X to move or B to keep your flat." : "Press H or right click to move. M keeps your flat.");
      ink.text(FN_BODY, 16, x + 18, 182, Ink::C(Menu::SOFT), seen ? "Others can see you near home." : "Others cannot see you within a few blocks of home.");
      ink.text(FN_BODY, 16, x + 18, 203, Ink::C(Menu::SOFT), "Change Seen near home in Multiplayer.");
    }
    if (aim.kind < Aim::FLAT || chart.covered()) return;
    const bool home_ = here(aim), sale = aim.kind == Aim::OPEN && !owns(aim.i);
    const char *no = home_ || sale ? nullptr : bar();
    const float w = 310, h = 127, x = clampf(at.x + 22, 18, ink.W - w - 256);
    const float y = at.y + h + 18 > ink.H - 76 ? at.y - h - 18 : std::max(first ? 234.f : 78.f, at.y + 18);
    ink.plate(x, y, w, h, .96f, 8);
    ink.icon(IC_HOME, x + 24, y + 22, 18, Ink::C(Menu::MINT));
    ink.text(FN_CAPS, 18, x + 42, y + 22, Ink::C(Menu::MINT), home_ ? "YOUR HOME" : sale ? "FOR SALE" : aim.kind == Aim::OPEN ? "YOUR HOUSE" : aim.kind == Aim::FLAT ? "THE FIRST FLAT" : aim.what);
    ink.fit(FN_CAPS, 20, x + 16, y + 52, Ink::C(Menu::WHITE), aim.h.street, w - 32);
    ink.fit(FN_BODY, 16, x + 16, y + 74, Ink::C(Menu::SOFT), aim.h.area, w - 32);
    if (home_ || sale || no)
      ink.fit(FN_BODY, 17, x + 16, y + 104, Ink::C(no ? Menu::CORAL : Menu::WHITE), home_ ? "You start, sleep and park here." : sale ? "Buy at the door, $" + commas(aim.h.down()) + " down." : std::string(no), w - 32);
    else {
      const float u = x + 24 + ink.key(x + 16, y + 104, "H", 13);
      ink.text(FN_BODY, 16, u, y + 104, Ink::C(Menu::WHITE), "Live here");
      ink.fit(FN_BODY, 16, x + w - 16, y + 104, Ink::C(Menu::SOFT), fee() ? "$" + commas(fee()) + " for the van" : std::string("First move free"), 145, 1);
    }
  }
  void paint() {
    for (size_t i = 0; i < all().size(); i++) {
      const bool mine = owns((int)i), was = Kit::homeSold[i].exchange(mine);
      if (first >= 0) chart.fixed[first + i].col = mine ? MINE : SALE;
      if (was != mine) board((int)i);
    }
  }
  void restore(const std::vector<std::string> &d) {  // from the save
    deeds.clear();
    astray = false;
    for (auto &k : d)
      if (find(k) >= 0)
        deeds.push_back(k);
      else if (long paid = 0; sscanf(k.c_str(), "%*f %*f %ld", &paid) == 1)
        back += paid;
    paint();
    Kit::Home h;
    if (!d.empty() && rental(d.back())) {
      if (near(d.back(), h)) return live(&h);
      astray = true;
    }
    const int i = d.empty() || deeds.empty() || rental(d.back()) || d.back() == "flat" ? -1 : find(deeds.back());
    live(i < 0 ? nullptr : &all()[i], i);
  }
  static bool near(const std::string &k, Kit::Home &h) {  // the house he rented, or on another map the one nearest to where it was
    vec2 p;
    if (!gTown.on || sscanf(k.c_str(), "%f %f", &p.x, &p.y) != 2 || !(p.x > gTown.x0 && p.x < gTown.x1 && p.y > gTown.z0 && p.y < gTown.z1)) return false;
    float best = 80;
    Kit::housesNear(p, best, [&](const TownHouse &t) {
      Kit::Home q;
      const float off = Kit::houseOff(t, p);
      if (!Kit::dwelling(t) || off > best || !Kit::homeAt(t, q)) return;
      if (const float d = off + len(q.door - p) * .1f; d < best) best = d, h = q;  // the walls first: its door may have moved since, and the neighbour's be nearer
    });
    return best < 80;
  }
  // ---- lying down and sitting down: he is seen from a corner of the room, any key gets him up ----
  struct Pause {
    int kind = 0;  // 1 a nap, 2 the night, 3 the toilet
    float t = 0;
    vec3 p, way, cam;
    float use = 0;
  } idle;
#include "mall_seats.inc"
  bool keys(const Input &in) {
    if (!idle.kind) return false;
    if (idle.kind == 4 && idle.t > .4f && in.hit[K_ACT] && !idle.use && shopping.parcels > 0) {
      --shopping.parcels;
      idle.use = .01f;
      gKeys.act = false;
      snd.play(SX_CLICK, .43f, 0, .81f);
      return true;
    }
    if (idle.t > .6f && (in.hit[K_UP] || in.hit[K_DOWN] || in.hit[K_LEFT] || in.hit[K_RIGHT] || in.hit[K_ACT] || in.hit[K_OLLIE])) {
      idle.kind = 0;
      gKeys.act = false;
    }
    return true;
  }
  void homeRest(float dt) {
    if (idle.kind) {
      idle.t += dt;
      if (hero.dead || hero.busted || hero.mode != PM_FOOT || hero.heat > 0) idle.kind = 0;
      if (idle.kind == 3 && idle.t > 4.5f) {
        static const char *say[] = {"Much better.", "That was overdue.", "Seat down, please.", "Out of paper. Naturally."};
        snd.play(SX_SPLASH, .7f, 0, .8f);
        gDash.hint(say[(int)gTime % 4], 2.5f);
        hero.stamina = 1, idle.kind = 0;
      } else if (idle.kind && idle.kind < 3 && idle.t > 3 && idle.t - dt <= 3)
        places.dip([this, night = idle.kind == 2] {
          if (!idle.kind) return;  // got up, or was got at, before it was dark
          if (!gEnv.live) gEnv.pass(night ? 360 : 60);  // with others about the clock is everybody's
          hero.hp = night ? 1 : std::min(1.f, hero.hp + .4f), hero.stamina = 1;
          estate_wake();
          gDash.say(night ? "GOOD MORNING" : "A GOOD NAP", gEnv.live ? "The others did not wait." : "It is " + Env::clock(gEnv.hour) + ".", MINE, 3);
        });
      return;
    }
    if (hero.mode != PM_FOOT || hero.dead || hero.busted) return;
    for (size_t i = 0; i < all().size(); i++) {
      const Kit::Home &h = all()[i];
      vec3 q, p, way;
      if (len(h.door - vec2{hero.p.x, hero.p.z}) > 25) continue;
      const int fl = h.inside(hero.p, q) - 1;
      if (fl < 0) continue;
      for (auto &r : h.room) {
        if (r.fl != fl || !h.spot(r, p, way)) continue;
        const bool bed = r.kind == Kit::HR_BED;
        const vec3 mid = bed ? p - way * .9f : p;
        if (len(flat(mid - hero.p)) > (bed ? 1.45f : 1.1f) || q.x < r.x0 || q.x > r.x1 || r.right() != (q.z > 0)) continue;
        const bool night = bed && owns((int)i);
        if (hero.heat > 0) return gDash.hint("Not with the police behind you.", .2f);
        gDash.hint(night ? "E: sleep six hours in your own bed" : bed ? "E: try the bed, one hour" : "E: use the toilet", .2f);
        if (!gKeys.act) return;
        gKeys.act = false;
        const vec3 head = mid + vec3{0, .9f, 0};
        idle = {bed ? night ? 2 : 1 : 3, 0, p, way, head};
        float best = 0;  // the corner that sees most
        for (float x : {r.x0 + .3f, r.x1 - .3f})
          for (float z : {r.z0 + .3f, r.z1 - .3f}) {
            const vec3 d = h.at(x, Kit::Home::fy(fl) + 2.2f, z) - head;
            const float l = len(d), k = std::min(l, W.ray(head, d / l, l + .2f) - .2f);
            if (k > best) best = k, idle.cam = head + d / l * k;
          }
        return;
      }
    }
  }
  void sideEntry() {
    const float x = RowHouse::x - 7.295f, z = RowHouse::z + 3.705f;
    if (fabsf(hero.p.x - x) > 4 || fabsf(hero.p.z - z) > 4 || gTown.file != "london-on") return;
    W.near(x, z, 1, [&](int, const Solid &s) {
      if (s.prop < 0 || W.props[s.prop].kind != PR_ENTRY) return false;
      vec3 d = hero.p - W.props[s.prop].p;
      bool was = s.yb < -500;
      bool lined = fabsf(d.x) < .78f && fabsf(d.y) < 1.9f;
      bool open = lined && d.z < 0 && d.z > -1.68f;
      if (lined && d.z >= 0 && d.z < 1.75f && shopping.visitT > 0 && hero.mode == PM_FOOT) {
        if (was) open = true;
        else if (!gDash.owned() && !missions.ask && !missions.talking() && !places.busy()) {
          gDash.own("[E] Go up");
          if (gKeys.act) gKeys.act = false, open = true, gDash.tipT = 0;
        }
      }
      if (was && lined && fabsf(d.z) < .42f) open = true;
      if (open != was) {
        W.setGrille(s.prop, open);
        snd.play(SX_CLICK, .42f, 0, open ? .81f : .61f);
      }
      return true;
    });
  }
  // Shut out of hours. From inside it always opens: nobody is locked in at six.
  void shopDoor() {
    const float x = RowHouse::x + 1.29f, z = RowHouse::z + .655f;
    if (fabsf(hero.p.x - x) > 40 || fabsf(hero.p.z - z) > 40 || gTown.file != "london-on") return;
    W.near(x, z, 1, [&](int, const Solid &s) {
      if (s.prop < 0 || W.props[s.prop].kind != PR_SHOPDOOR) return false;
      const vec3 d = hero.p - W.props[s.prop].p;
      const bool hours = Env::weekday(gEnv.day) && gEnv.hour >= 10 && gEnv.hour < 18, was = s.yb < -500;
      const bool lined = fabsf(d.z) < .78f && fabsf(d.y) < 1.5f;
      const bool open = hours || (lined && d.x > -1.5f && d.x < .1f) || (was && lined && fabsf(d.x) < .6f);
      if (open != was) {
        W.setGrille(s.prop, open);
        if (len(flat(d)) < 4) snd.play(SX_CLICK, .42f, 0, open ? .81f : .61f);
      }
      if (!open && lined && d.x > 0 && d.x < 1.6f && hero.mode == PM_FOOT && !gDash.owned()) gDash.hint("Closed. Monday to Saturday, 10 AM to 6 PM.", .2f);
      return true;
    });
  }
  bool restHere(float dt) {
    if (idle.kind == 4) {
      idle.t += dt;
      if (hero.dead || hero.busted || hero.mode != PM_FOOT || hero.heat > 0 || len(hero.p - idle.p) > 1.75f) {
        idle.kind = 0;
        return true;
      }
      if (idle.use > 0 && (idle.use += dt) >= 75) idle.use = 0;
      gDash.own(!idle.use && shopping.parcels ? "[E] Light it" : "[E] Stand up");
      return true;
    }
    if (idle.kind || !RowHouse::inside(hero.p) || hero.mode != PM_FOOT || hero.dead || hero.busted || hero.heat > 0 ||
        missions.cur >= 0 || missions.ask || gDash.owned() || places.busy() || !player.ground || player.act != Player::A_MOVE) return false;
    for (int i : {0,1}) {
      vec3 p = RowHouse::chair(i) + vec3{RowHouse::x,hero.p.y,RowHouse::z};
      vec3 f = yawDir(RowHouse::facing(i)), d = hero.p - p;
      if (hero.p.y < .9f || hero.p.y > 1.42f || dot(d,f) < .36f || len(d) > 1.36f) continue;
      gDash.own("[E] Sit down");
      if (gKeys.act) {
        gKeys.act = false;
        player.hv = {};
        idle = {4,0,p + f*.045f + vec3{0,.482f,0},f,p + vec3{2.29f,1.43f,i ? .994f : -.994f}};
      }
      return true;
    }
    return false;
  }
  void write(Snap &s) const {
    if (!idle.kind) return;
    NpcS n;
    n.id = 0;
    n.pose = idle.kind >= 3 ? PK_SIT : PK_NONE;
    n.p = idle.p, n.yaw = atan2f(idle.way.z, idle.way.x);
    Skel k = npcSkel(n, player.look, s);
    if (idle.kind < 3) {  // the standing man laid on his back
      const vec3 f = idle.way, o{-f.z, 0, f.x};
      const float tall = k.j[J_HEAD].y - n.p.y;
      for (vec3 &j : k.j) {
        const vec3 d = j - n.p;
        j = idle.p + f * (d.y - tall) + vec3{0, .13f + dot(d, f), 0} + o * dot(d, o);
      }
    }
    if (idle.kind == 4) {
      vec3 *j = k.j;
      vec3 up{0,1,0}, f = idle.way, side = cross(f,up);
      k.hid = 0;
      float t = fmodf(idle.use,9.6f), a = smooth(.23f,1.36f,t) * (1-smooth(2.64f,3.77f,t));
      vec3 gaze = norm(lerp(norm(j[J_LOOK]-j[J_HEAD]),f-up*.081f,a));
      j[J_LOOK] = j[J_HEAD] + gaze * len(j[J_LOOK]-j[J_HEAD]);
      for (int q : {0,1}) {
        int arm = q ? J_SHR : J_SHL;
        float z = q ? 1.f : -1.f;
        vec3 hand = idle.p + f*.287f + side*(z*.389f) + up*(q && idle.use ? .468f : .307f);
        if (q) hand = lerp(hand,j[J_HEAD]+f*.207f+side*.109f-up*.126f,a);
        float sc = player.look.scale;
        j[arm+1] = ik2(j[arm],hand,UARM*sc,FARM*sc,side*(z*.74f)-up-f*.45f);
        j[arm+2] = hand;
        j[q ? J_PMR : J_PML] = hand - side*(.097f*z);
      }
      s.heading = n.yaw;
      s.aim = {};
      if (idle.use) {
        s.flags |= SNF_EMBER;
        if (t > 3.34f && t < 4.51f) s.flags |= SNF_BREATH;
      }
    }
    if (watching()) {
      k.hid = 0;
      k.j[J_LOOK] = k.j[J_HEAD] + norm(idle.cam - k.j[J_HEAD]) * len(k.j[J_LOOK] - k.j[J_HEAD]);
    }
    if (dining() || watching()) {
      s.heading = n.yaw;
      s.aim = {};
      if (course && idle.t < 19.2f) {
        MallTray::pose(k, idle.p, idle.way, idle.t, player.look.scale, course, watching());
        s.flags |= course << 12;
      }
    }
    s.sk = k;
    s.flags &= ~SNF_BOARD, s.item = 0;
  }
  void film(View &v) const {
    if (!idle.kind) return;
    if (dining()) return tableView(v);
    if (watching()) return screenView(v);
    if (idle.kind == 4) {
      v.eye = idle.cam;
      v.at = idle.p + vec3{0,.42f,0};
      v.fov = .856f, v.roll = 0;
      return;
    }
    v.eye = idle.cam, v.at = (idle.kind < 3 ? idle.p - idle.way * .8f : idle.p + vec3{0, .7f, 0}), v.fov = 1.25f, v.roll = 0;
  }
  void step(float dt) {
    sideEntry(), shopDoor();
    if (!cinemaSeat(dt) && !tableSeat(dt) && !restHere(dt)) homeRest(dt);
    old.erase(std::remove_if(old.begin(), old.end(), [](vec3 m) { return len(flat(hero.p - m)) > VEIL + 10; }), old.end());
    if (back > 0) places.pay(back, "Your old house is off the map. Your down payment came back."), back = 0;
    if (astray) gDash.say("YOUR HOUSE IS GONE", "It is not on the new map. You are back in the first flat.", SALE, 6), astray = false;
    int at = -1;
    if (hero.mode == PM_FOOT && !hero.dead && !hero.busted)
      for (size_t i = 0; i < all().size() && at < 0; i++) {
        const Kit::Home &h = all()[i];
        if (len(h.door - vec2{hero.p.x, hero.p.z}) > 4) continue;
        vec3 q;
        h.inside(hero.p, q);
        if (q.x > -3.2f && q.x < 2.4f && fabsf(q.z) < 1.6f && fabsf(q.y) < 1.5f) at = (int)i;
      }
    if (at >= 0 && !owns(at) && (storyHouse(all()[at].door) || houseShut(at))) at = -1;
    if (at >= 0) card = at;
    cardA = damp(cardA, at >= 0 ? 1.f : 0.f, 10, dt);
    if (home >= 0) rest();
    if ((signT -= dt) < 0) {
      signT = 1;
      for (auto &k : deeds)
        if (const int i = find(k); i >= 0) board(i);
    }
    if (at < 0) return;
    if (owns(at)) {
      if (home == at || !gKeys.act) return;
      gKeys.act = false;
      if (const char *no = bar()) return gDash.hint(no, 2.5f);
      if (fee()) places.spend(fee());
      moved++, asked = true;
      live(&all()[at], at);
      return gDash.say("HOME AGAIN", "You sleep here now, and your ride waits outside.", MINE, 4);
    }
    const Kit::Home &h = all()[at];
    if (!gKeys.act) return;
    gKeys.act = false;
    if (hero.heat > 0)
      gDash.hint("Nobody sells a house to a man with a siren behind him.", 2.5f);
    else if (places.spend(h.down())) {
      deeds.push_back(key(h));
      live(&h, at);
      paint();
      snd.play(SX_CATCH, .6f, 0, 1.2f);
      gDash.say("WELCOME HOME", h.street + " is yours. The bank owns the other 98 percent.", MINE, 5);
    }
  }
  // The light that marks a bed for the night: at the door, and once he is in, before the best bed of the house.
  void rest() {
    const Kit::Home &h = all()[home];
    vec3 q;
    SAFE.p = porch(h);
    if (len(h.door - vec2{hero.p.x, hero.p.z}) > 25 || !h.inside(hero.p, q) || q.x < 1.8f) return;
    const Kit::Home::Room *b = nullptr;
    for (auto &r : h.room)
      if (r.kind == Kit::HR_BED && (!b || (r.x1 - r.x0) * (r.z1 - r.z0) > (b->x1 - b->x0) * (b->z1 - b->z0))) b = &r;
    if (b) SAFE.p = h.at(b->d, Kit::Home::fy(b->fl) + .05f, b->right() ? b->z0 + .75f : b->z1 - .75f);
  }
  static std::string about(const Kit::Home &h) {
    static const char *a[] = {"Bright and well kept", "Solid old bones", "Move-in ready", "Lovingly looked after", "Much larger than it looks", "A quiet find"}, *b[] = {"close to everything", "steps from the bus", "on a friendly street", "with a proper back yard", "where the neighbours wave"},
                      *c[] = {"All furniture stays, even the lamp.", "The seller has left in a hurry and asks no questions.", "The raccoon in the attic is not included.", "Snow shovel included. You will need it.", "The kitchen is newer than the roof.", "Offers any time. The owner is very patient by now."};
    std::string t = std::string(a[h.seed % 6]) + (h.floors > 1 ? " two storey " : " bungalow ") + b[h.seed / 6 % 5] + (h.garage ? ", garage for one" : "") + ". " + c[h.seed / 30 % 6];
    return t;
  }
  void draw(bool over) {
    if (!gDash.big.empty()) cardA = std::min(cardA, .0f);
    if (cardA < .02f || card < 0 || over) return;
    const Kit::Home &h = all()[card];
    const bool mine = owns(card);
    Ink::Dim dim(ink, cardA);
    const float w = 372, x = ink.W - 28 - w + 40 * (1 - cardA), y = ink.H * .5f - 150;
    const auto lines = ink.wrap(FN_BODY, 17, about(h), w - 40);
    const float H = 208 + lines.size() * 22 + 46;
    ink.shade(x - 6, y - 2, w + 12, H + 12, 14, 14, Ink::C(0, .5f));
    ink.box(x, y, w, H, 10, Ink::C(0xf6f1e4));
    ink.box(x, y, w, 40, 10, Ink::C(mine ? 0x2f7a48 : 0x9a2430)), ink.box(x, y + 22, w, 18, 0, Ink::C(mine ? 0x2f7a48 : 0x9a2430));
    ink.icon(IC_HOME, x + 24, y + 20, 22, Ink::C(Ink::PAPER));
    ink.text(FN_CAPS, 19, x + 44, y + 20.5f, Ink::C(Ink::PAPER), mine ? "YOUR HOUSE" : "FOR SALE");
    ink.text(FN_CAPS, 12, x + w - 18, y + 20.5f, Ink::C(Ink::PAPER, .8f), "THAMES & ELM REALTY", 1);
    const vec4 dark = Ink::C(0x24282c), soft = Ink::C(0x6a665c);
    ink.fit(FN_CAPS, 23, x + 20, y + 64, dark, h.street, w - 40);
    ink.text(FN_BODY, 16, x + 20, y + 87, soft, h.area + ", London");
    ink.text(FN_CAPS, 32, x + 20, y + 120, Ink::C(0x9a2430), "$" + commas(h.price));
    const std::pair<std::string, const char *> n[] = {{std::to_string(h.beds), h.beds == 1 ? "BED" : "BEDS"}, {std::to_string(h.baths), h.baths == 1 ? "BATH" : "BATHS"}, {commas(h.sqft), "SQ FT"}};
    for (int i = 0; i < 3; i++) {
      const float c = x + 20 + (w - 40) * (i + .5f) / 3;
      ink.box(x + 20 + (w - 40) * i / 3 + 3, y + 143, (w - 40) / 3 - 6, 48, 6, Ink::C(0xe6dfcc));
      ink.text(FN_CAPS, 20, c, y + 160, dark, n[i].first, 0), ink.text(FN_CAPS, 11, c, y + 179, soft, n[i].second, 0);
    }
    float q = y + 212;
    for (auto &l : lines) ink.text(FN_BODY, 17, x + 20, q, dark, l), q += 22;
    if (mine && home != card) {
      ink.key(x + 20, q + 12, "E", 15, Ink::CAB);
      ink.text(FN_BODY, 18, x + 54, q + 12, dark, "Live here again");
      if (fee()) ink.text(FN_BODY, 14, x + w - 18, q + 12, soft, "$" + commas(fee()) + " for the van", 1);
    } else if (mine)
      ink.text(FN_BODY, 17, x + 20, q + 12, Ink::C(0x2f7a48), "Sleep here, and your ride waits outside.");
    else {
      ink.key(x + 20, q + 12, "E", 15, Ink::CAB);
      ink.text(FN_BODY, 18, x + 54, q + 12, dark, "Buy it, $" + commas(h.down()) + " down");
      ink.text(FN_BODY, 14, x + w - 18, q + 12, soft, "2 percent", 1);
    }
    hud.take(x, y, w, H);
  }
};
static Homes estate;
static bool forSale() { return estate.aim.kind == Homes::Aim::OPEN && !estate.owns(estate.aim.i); }
// What the player is after at this moment comes onto the map by itself, whatever the switches say.
static void mapNeeds(bool settle) {
  static long least = 0;
  if (!least)
    for (auto &h : Homes::all()) least = least ? std::min(least, (long)h.down()) : (long)h.down();
  long n = 0;
  if (settle || (least && hero.cash >= least && estate.deeds.empty())) n |= 1L << BI_HOME;  // he looks for a place, or could buy his first one now
  if (hero.veh >= 0 && cars.v[hero.veh].fuel < .15f) n |= 1L << BI_GAS;
  if (hero.heat > 0) n |= 1L << BI_SPRAY;
  if (hero.hp < .35f) n |= 1L << BI_HOSPITAL;
  if (hero.cash >= 2000 && !bank.has[0] && !bank.has[1]) n |= 1L << BI_BANK;  // much in his pocket and nowhere to put it
  chart.need = n;
}
static void estate_wake() { estate.idle.kind = 0; }
