// ============================================================================
//  21b. HOUSES FOR SALE
//      Some hundred and fifty houses all over a city pack stand open to be
//      looked at, furnished. How they are laid out is in kit_homes.inc; here is
//      what they cost, the card at the door, and what it means to own one: he
//      sleeps there, wakes there when he comes back to the game, and what he
//      drives waits outside. Every offer is made up.
// ============================================================================

static void estate_wake();
static bool together();  // net.h: others are in this world
struct Homes {
  std::vector<std::string> deeds;  // "x z paid": front door and down payment, the one he lives in last. Not an index: a new bake deals them anew
  int card = -1, first = -1;       // whose card is up; where theirs begin in chart.fixed
  float cardA = 0, signT = 0;
  long back = 0;  // down payments on houses a newer map no longer has
  Booth flat0{};  // what New York or the pack gave him to begin with
  vec3 ride0;
  float rideYaw0 = 0;
  static constexpr unsigned SALE = 0xf0785a, MINE = 0x5fe07a;

  static const std::vector<Kit::Home> &all() { return Kit::homes(); }
  static std::string key(const Kit::Home &h) { return fmt("%d %d %ld", (int)roundf(h.door.x), (int)roundf(h.door.y), h.down()); }
  static int find(const std::string &k) {
    float x, z, best = 4;
    int o = -1;
    if (sscanf(k.c_str(), "%f %f", &x, &z) == 2)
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
      if (paved) return yaw = h.yaw(), p;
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
  void live(int i) {  // i: where from now on, -1: where he began
    vec3 at = ride0;
    float yaw = rideYaw0;
    places.rented = i < 0;
    if (i < 0)
      SAFE = flat0;
    else {
      const Kit::Home &h = all()[i];
      SAFE.name = h.street.c_str();
      SAFE.p = porch(h);
      SAFE.yaw = h.yaw() + PI;
      at = kerb(h, yaw);
      const std::string k = key(h);
      for (size_t q = 0; q < deeds.size(); q++)
        if (find(deeds[q]) == i) deeds.erase(deeds.begin() + q--);
      deeds.push_back(k);
    }
    if (len(at - AT_RIDE) > 1) {  // his car comes along
      auto &g = missions.gift;
      if (!missions.giftGone && g.i >= 0 && cars.v[g.i].on && cars.v[g.i].gen == g.gen && g.i != hero.veh) cars.remove(g.i);
      g = {};
    }
    AT_RIDE = at, YAW_RIDE = yaw;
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
    for (auto &k : d)
      if (find(k) >= 0)
        deeds.push_back(k);
      else if (long paid = 0; sscanf(k.c_str(), "%*f %*f %ld", &paid) == 1)
        back += paid;
    paint();
    live(deeds.empty() ? -1 : find(deeds.back()));
  }
  // ---- lying down and sitting down: he is seen from a corner of the room, any key gets him up ----
  struct Pause {
    int kind = 0;  // 1 a nap, 2 the night, 3 the toilet
    float t = 0;
    vec3 p, way, cam;
  } idle;
  bool keys(const Input &in) {
    if (!idle.kind) return false;
    if (idle.t > .6f && (in.hit[K_UP] || in.hit[K_DOWN] || in.hit[K_LEFT] || in.hit[K_RIGHT] || in.hit[K_ACT] || in.hit[K_OLLIE])) idle.kind = 0;
    return true;
  }
  void lounge(float dt) {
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
          if (!together()) gEnv.pass(night ? 360 : 60);  // with others about the clock is everybody's
          hero.hp = night ? 1 : std::min(1.f, hero.hp + .4f), hero.stamina = 1;
          estate_wake();
          gDash.say(night ? "GOOD MORNING" : "A GOOD NAP", together() ? "The others did not wait." : fmt("It is %d:%02d.", (int)gEnv.hour % 12 ? (int)gEnv.hour % 12 : 12, (int)(fmodf(gEnv.hour, 1) * 60)), MINE, 3);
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
  void write(Snap &s) const {
    if (!idle.kind) return;
    NpcS n;
    n.id = 0;
    n.pose = idle.kind == 3 ? PK_SIT : PK_NONE;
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
    s.sk = k;
    s.flags &= ~SNF_BOARD, s.item = 0;
  }
  void film(View &v) const {
    if (!idle.kind) return;
    v.eye = idle.cam, v.at = (idle.kind < 3 ? idle.p - idle.way * .8f : idle.p + vec3{0, .7f, 0}), v.fov = 1.25f, v.roll = 0;
  }
  void step(float dt) {
    lounge(dt);
    if (back > 0) places.pay(back, "Your old house is off the map. Your down payment came back."), back = 0;
    int at = -1;
    if (hero.mode == PM_FOOT && !hero.dead && !hero.busted)
      for (size_t i = 0; i < all().size() && at < 0; i++) {
        const Kit::Home &h = all()[i];
        if (len(h.door - vec2{hero.p.x, hero.p.z}) > 4) continue;
        vec3 q;
        h.inside(hero.p, q);
        if (q.x > -3.2f && q.x < 2.4f && fabsf(q.z) < 1.6f && fabsf(q.y) < 1.5f) at = (int)i;
      }
    if (at >= 0) card = at;
    cardA = damp(cardA, at >= 0 ? 1.f : 0.f, 10, dt);
    if (!deeds.empty()) rest();
    if ((signT -= dt) < 0) {
      signT = 1;
      for (auto &k : deeds) board(find(k));
    }
    if (at < 0) return;
    if (at >= 0 && owns(at)) {  // the next time he sleeps, it is here
      if (find(deeds.back()) != at) live(at);
      return;
    }
    const Kit::Home &h = all()[at];
    if (!gKeys.act) return;
    gKeys.act = false;
    if (hero.heat > 0)
      gDash.hint("Nobody sells a house to a man with a siren behind him.", 2.5f);
    else if (places.spend(h.down())) {
      deeds.push_back(key(h));
      live(at);
      paint();
      snd.play(SX_CATCH, .6f, 0, 1.2f);
      gDash.say("WELCOME HOME", h.street + " is yours. The bank owns the other 98 percent.", MINE, 5);
    }
  }
  // The light that marks a bed for the night: at the door, and once he is in, before the best bed of the house.
  void rest() {
    const int i = find(deeds.back());
    if (i < 0) return;
    const Kit::Home &h = all()[i];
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
    if (mine)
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
static void estate_wake() { estate.idle.kind = 0; }
