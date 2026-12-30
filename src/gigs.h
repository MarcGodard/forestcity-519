// ============================================================================
//  11f. GIGS
//     Two apps on his phone for whoever has wheels and an hour: CANOE brings
//     people where they want to go, CHIPMUNK brings them their supper. T takes
//     the phone out, E says yes, T says no. Offers come out of the city pack:
//     real doors of shops and houses, big places by name. Only a trip he has
//     accepted is a job (Missions::GIG); waiting for the next one is not, so
//     that the rest of the town goes on meanwhile. Nothing here goes over the
//     network. City packs only.
// ============================================================================

#include "handset_route.h"
static void tradeTake(int k);  // trades.h: he takes the k-th job of the page
static bool atCabinet();
struct Gigs {
  enum { OFF, DRIVER, COURIER };
  enum { HOUSE, FOOD, BAR, CAFE, SHOP, CORNER, CAMPUS, HOSPITAL, STATION, AIRPORT, ARENA, KINDS };
  struct Place {
    int kind = HOUSE, lane = -1;
    vec3 p, road, dir, out;  // p: before the door. road, dir: the lane that passes it. out: from the door
    std::string name;
    char sells = 0;
  };
  enum { BASIC, PATIENT, HURRY, BRITTLE, GRUMP, GENEROUS, LOUD, SHADY, LONG_RUN, STACK, REGULAR };
  struct Order {
    int kind = BASIC, slot = 0;
    Place from, to;
    std::string who, what;
    uint32_t seed = 0;  // who comes to the door or to the kerb
    long pay = 0;
    float way = 0, heat = 1, shape = 1, frail = 1;  // metres; how hot and how whole the goods are; what a knock does to them
    bool hot = false, food = false, done = false;
    std::shared_ptr<const JobMap> map;
    float pickup = 0, distance = 0, seconds = 0, surge = 1;  // fixed when quoted
  };

  // ---- kept in the save ----
  static constexpr float FIRST = 4.7f;
  float rating = FIRST;
  int rides = 0, drops = 0;
  long earned = 0;

  int as = OFF;            // what he is online as
  std::vector<Order> job;  // the trip: one ride, or one or two orders out of the same shop
  std::vector<Order> offer;
  float offerT = 0, nextT = 0, near_ = 0;  // near_: metres to the first stop
  static constexpr float THINK = 16;       // seconds to accept
  bool asks = false;                       // E is for the order just now, and he is told so
  bool aboard = false, errand = false;     // aboard: a passenger, or the goods. errand: he stands at a door where E is for the job
  Missions::Slot ride, last, hpOf;         // the car the passenger sits in; what he drove last; whose health hp is
  float clock = 0, out = 0, bye = 0, waitT = 0;
  float stars = 5, soft = 0, sayT = 0, knockT = 0, rodeT = 99, fastT = 0, limitT = 0, hp = 1;
  bool chased = false;
  vec3 was, wasP;
  Rng r{(uint32_t)time(nullptr) * 17u + 5};

  void reset(float rate, int rides_, int drops_, long sum) {
    rating = roundf(rate * 100) / 100, rides = rides_, drops = drops_, earned = sum;
    as = OFF, stop();
    regular = Customer();
    last = hpOf = ride = Missions::Slot(), nextT = tipT = clock = soft = 0, stars = 5, hp = 1;
  }
  void stop(bool keepPage = false) {
    job.clear(), offer.clear(), clearChoices(), requested = false;
    if (!keepPage) row.clear();
    aboard = errand = chased = false;
    offerT = out = bye = waitT = knockT = 0;
    fareOut();
  }

  // The trip he is on, while he plays his game online: see Game::Stand. The cars get new places in the list.
  struct Held {
    int as;
    std::vector<Order> job;
    bool on, aboard, chased, down;
    Missions::Slot ride, last, hpOf;
    float clock, out, waitT, stars, soft, hp, whole, nextT;
  };
  Held hold() const { return {as, job, missions.cur == Missions::GIG && !job.empty(), aboard, chased, down, ride, last, hpOf, clock, out, waitT, stars, soft, hp, whole, nextT}; }
  template <class F>
  void resume(const Held &h, F &&moved) {
    as = h.as, nextT = h.nextT, last = moved(h.last);
    if (!h.on) return;
    missions.sideBegin(Missions::GIG);
    job = h.job;
    aboard = h.aboard, chased = h.chased, down = h.down, ride = moved(h.ride), hpOf = moved(h.hpOf);
    clock = h.clock, out = h.out, waitT = h.waitT, stars = h.stars, soft = h.soft, whole = h.whole;
    was = flat(hero.v), wasP = hero.p, hp = h.hp;
    if (aboard && as == DRIVER && ride.i >= 0) fareIn(ride.gen, castLook(C_FARE, job[0].seed), cars.v[ride.i].kind == VK_MINIVAN);
  }

  // ---- who may ----
  static bool fits(int as_, const Vehicle &c) {
    if (c.wrecked) return false;
    if (as_ == DRIVER) return c.kind == VK_SEDAN || c.kind == VK_COMPACT || c.kind == VK_SPORT || c.kind == VK_MUSCLE || c.kind == VK_SUV || c.kind == VK_LIMO || c.kind == VK_VAN || modern(c.kind);
    return fits(DRIVER, c) || c.kind == VK_TRUCK || (c.kind >= VK_SPORTBIKE && c.kind <= VK_BMX);
  }
  // What he goes with: the one he sits in, or the one he has just left standing round the corner.
  const Vehicle *wheels() const {
    if (hero.veh >= 0) return hero.riding() ? &cars.v[hero.veh] : nullptr;
    if (last.i < 0) return nullptr;
    const Vehicle &c = cars.v[last.i];
    return c.on && c.gen == last.gen && !c.wrecked && len(c.p - hero.p) < 60 ? &c : nullptr;
  }
  const char *bar(int as_) const {  // why not
    const Vehicle *c = wheels();
    if (c && (c->kind == VK_CAB || c->kind == VK_BUS || c->kind == VK_POLICE)) return c->kind == VK_CAB ? "a cab has its own meter" : c->kind == VK_BUS ? "not with the bus" : "not in that car";
    if (as_ == DRIVER) return !c ? "needs a car" : fits(DRIVER, *c) ? nullptr : "needs a car with a seat";
    return c && !fits(COURIER, *c) ? "not with that" : nullptr;
  }
  enum { LEGS, PEDALS, MOTOR };
  int means() const {
    const Vehicle *c = wheels();
    return !c ? LEGS : c->s().cls == VC_BICYCLE ? PEDALS : MOTOR;
  }

  // ---- the hour ----
  static int part() {  // 0 before dawn, 1 morning, 2 noon, 3 afternoon, 4 evening, 5 night
    const float h = gEnv.hour;
    return h < 3 ? 5 : h < 6 ? 0 : h < 10.5f ? 1 : h < 14 ? 2 : h < 16.5f ? 3 : h < 21.5f ? 4 : 5;
  }
  struct Rush {
    float x;
    const char *why;
  };
  static Rush rush(int as_) {
    const float h = gEnv.hour;
    Rush o{1, ""};
    if (as_ == DRIVER) {
      if (h >= 3 && h < 6.5f) o = {1.3f, "Early flights"};
      else if (h >= 7 && h < 9) o = {1.25f, "Morning rush"};
      else if (h >= 16 && h < 18.5f) o = {1.2f, "Everybody goes home"};
      else if (h >= 23 || h < 3) o = {1.6f, "Bars are closing"};
    } else {
      if (h >= 7 && h < 10) o = {1.2f, "Breakfast coffee"};
      else if (h >= 11.5f && h < 13.5f) o = {1.3f, "Lunch"};
      else if (h >= 17 && h < 20) o = {1.5f, "Supper rush"};
      else if (h >= 22 || h < 2) o = {1.25f, "Midnight snacks"};
    }
    const bool falls = gEnv.rain > .15f, white = falls && gEnv.white > .5f;
    if (white) o = {o.x * 1.4f, "It snows"};
    else if (falls) o = {o.x * 1.2f, "It rains"};
    else if (gEnv.snow > .5f) o.x *= 1.1f;
    return o;
  }

  // ---- finding work: one small piece a tick, tiles far off have to be unpacked and ways found ----
  struct Named {
    int kind;
    float x, z;
    const char *name;
  };
  static const std::vector<Named> &named() {
    static const std::vector<Named> none, london = {
        {CAMPUS, -2167, -2745, "Western, the community centre"}, {CAMPUS, -1918, -2745, "University College"}, {CAMPUS, -1679, -2820, "Middlesex College"}, {CAMPUS, 3950, -3130, "Fanshawe College"},
        {HOSPITAL, -2012, -3208, "University Hospital"}, {HOSPITAL, 2000, 2605, "Victoria Hospital"}, {HOSPITAL, -394, -1836, "St. Joseph's Hospital"},
        {STATION, 238, 240, "London station"}, {AIRPORT, 8205, -4965, "London Airport, departures"},
        {ARENA, -222, 147, "the arena"}, {ARENA, -115, -266, "the Grand Theatre"}, {ARENA, 2601, -745, "the Western Fair"}, {ARENA, -740, -10, "Labatt Park"},
        {SHOP, -57, 115, "Covent Garden Market"}, {SHOP, 2003, 5804, "White Oaks Mall"}, {SHOP, -2351, -4724, "the mall in Masonville"}, {SHOP, -3496, 3923, "the mall in Westmount"}, {SHOP, 6361, -2149, "the mall in Argyle"}};
    return gTown.file == "london-on" ? london : none;
  }
  static bool kerbside(Place &q, float reach) {
    float s;
    const int l = gMap.nearest(q.p, &s, {0, 0, 0}, false, reach);
    if (l < 0) return false;
    const Lane &a = gMap.lane[l];
    if (a.len < 26 || a.spd > 24) return false;  // nobody waits beside a highway
    q.lane = l;
    q.road = gMap.at(l, clampf(s, 12, a.len - 12), &q.dir);
    return fabsf(q.road.y - gTown.lift(q.road.x, q.road.z)) < 2 && !gTown.wet(q.road.x, q.road.z);
  }
  // Its back to the street and a fence between: he could climb it, but nobody has his supper brought that way.
  static bool fenced(const Place &q) {
    const vec2 a{q.p.x, q.p.z}, b{q.road.x, q.road.z}, d = b - a;
    const auto over = [](vec2 u, vec2 v) { return u.x * v.y - u.y * v.x; };
    for (int k = gTown.iz(std::min(a.y, b.y) - 20); k <= gTown.iz(std::max(a.y, b.y) + 20); k++)
      for (int i = gTown.ix(std::min(a.x, b.x) - 20); i <= gTown.ix(std::max(a.x, b.x) + 20); i++)
        for (auto &f : gTown.get(i, k).fence) {
          if (f.kind & TownTile::Fence::OPEN) continue;
          const vec2 e = f.b - f.a;
          const float w = over(d, e);
          if (fabsf(w) < 1e-6f) continue;
          const float t = over(f.a - a, e) / w, u = over(f.a - a, d) / w;
          if (t > 0 && t < 1 && u > 0 && u < 1) return true;
        }
    return false;
  }
  static const char *wares(int kind) { return kind == FOOD ? "f" : kind == BAR ? "b" : kind == CAFE ? "c" : kind == CORNER ? "l" : "gpwsh"; }
  bool pick(int kind, vec3 c, float r0, float r1, Place &o, bool goods = false) {
    o = Place(), o.kind = kind;
    const auto far_ = [&](float x, float z) { return len(vec2{x - c.x, z - c.z}); };
    int n = 0;
    if (kind >= CAMPUS || (kind == SHOP && !goods && r.chance(.3f))) {
      for (auto &q : named())
        if (const float d = far_(q.x, q.z); q.kind == kind && d >= r0 && d <= r1 && r.i(++n) == 0) o.p = {q.x, gTown.lift(q.x, q.z) + 1, q.z}, o.name = q.name;
      return n && kerbside(o, 95);
    }
    const float a = r.r(0, TAU), d = sqrtf(lerp(r0 * r0, r1 * r1, r.next() % 4096 / 4096.f));
    const vec2 q{c.x + cosf(a) * d, c.z + sinf(a) * d};
    if (q.x < gTown.x0 || q.y < gTown.z0 || q.x >= gTown.x1 || q.y >= gTown.z1) return false;
    if (kind == HOUSE) {
      const TownHouse *t = nullptr;
      Kit::housesNear(q, 45, [&](const TownHouse &h) {
        if (Kit::dwelling(h) && Kit::houseOff(h, q) < 45 && r.i(++n) == 0) t = &h;
      });
      Kit::Home h;
      if (!t || !Kit::homeAt(*t, h)) return false;
      o.p = Homes::doorstep(h);
      o.out = {-h.in.x, 0, -h.in.y};
      o.name = h.street + (h.area.empty() ? "" : ", " + h.area);
      return kerbside(o, 60) && !fenced(o);
    }
    const TownTile &t = gTown.get(gTown.ix(q.x), gTown.iz(q.y));
    for (size_t i = 0; i < t.house.size(); i++) {
      if (t.house[i].shop.empty() || gWrecks.of(Wrecks::id(t, (int)i)).down) continue;
      for (auto &s : t.house[i].shop) {
        Shopping::Door e;
        if (!s.sells || !strchr(wares(kind), s.sells) || (goods && s.sells == 'h') || !*gTown.text(s.name) || !Shopping::doorOf(t.house[i], s, e)) continue;
        const float w = far_(e.p.x, e.p.z);
        if (w < r0 || w > r1 || !Shopping::open(e) || r.i(++n)) continue;
        o.p = e.p, o.out = yawDir(e.yaw), o.sells = s.sells, o.name = gTown.text(s.name);
      }
    }
    return n && kerbside(o, 80);
  }
  int deal(const float (&w)[KINDS]) {
    float sum = 0;
    for (float q : w) sum += q;
    float x = sum * (r.next() % 65536 / 65536.f);
    for (int k = 0; k < KINDS; k++)
      if ((x -= w[k]) < 0) return k;
    return HOUSE;
  }
  struct Find {
    int step = 0, tries = 0, kind = -1;
    Order o;
    float near_ = 0;
  } find;
  std::future<std::shared_ptr<JobMap>> job_;  // the ways of what is being looked for
  static float length(const std::vector<vec3> &w) {
    float l = 0;
    for (size_t i = 1; i < w.size(); i++) l += len(w[i] - w[i - 1]);
    return l;
  }
  float eta(float way) const { return way / (means() == MOTOR ? 8.5f : means() == PEDALS ? 5.6f : 5.2f); }
  bool seek(int slot = 0) {  // true: an offer is there
    //                                HOUSE FOOD BAR CAFE SHOP CORNER CAMPUS HOSPITAL STATION AIRPORT ARENA
    static const float FROM[6][KINDS] = {{8, 0, 0, 0, 0, .3f, 0, 1, .5f, 1, 0},   {8, 0, 0, 1, .3f, 0, .5f, 1, 1, .5f, 0}, {4, 2, 0, 1, 2, 0, 2, 1, 1, 1, .3f},
                                         {3, 1, 0, 1, 3, 0, 3, 1, 1, 1, .3f},     {4, 3, 1, 0, 1, 0, 2, 1, 1, 1, 1},     {2, 1, 7, 0, 0, .3f, .5f, .5f, .5f, .5f, 2}},
                       TO[6][KINDS] = {{2, 0, 0, 0, 0, 0, 0, 2, 2, 4, 0},         {2, 0, 0, 2, 1, 0, 4, 2, 2, 1, 0},     {4, 3, 0, 1, 3, 0, 2, 1, 1, 1, .5f},
                                       {5, 0, 0, 1, 3, 0, 1, 1, 1, 1, .5f},       {5, 3, 1.5f, 0, 1, 0, .5f, 1, 1, 1, 3}, {9, 0, 1, 0, 0, 0, .3f, .3f, .3f, .3f, 0}},
                       BRING[6][KINDS] = {{0, .5f, 0, 2, 0, 4}, {0, .7f, 0, 7, 2, .3f}, {0, 8, 0, 2, 2, .5f}, {0, 2, 0, 3, 6, .5f}, {0, 9, 0, .7f, 2, .5f}, {0, 6, 0, 0, 0, 3}};
    static const float REACH[2][3] = {{150, 350, 420}, {350, 1000, 1300}};  // how far to fetch, how far to bring, by what he goes with
    Order &o = find.o;
    const int m = means(), h = part();
    if (find.step == 0 && job_.valid()) {  // of an offer nobody wants any more
      if (job_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return false;
      job_.get();
    }
    find.tries++;
    if (find.step == 0) {
      const float far_ = REACH[0][m] * (1 + std::min(find.tries, 3000) * .0025f);  // out in the fields the next kitchen is a long way off
      if (find.kind < 0 || find.tries % 12 == 0) find.kind = deal(as == DRIVER ? FROM[h] : BRING[h]);
      if (pick(find.kind, hero.p, 25, far_, o.from, as == COURIER)) find.step = 1, find.kind = -1;
    } else if (find.step == 1) {
      if (find.kind < 0 || find.tries % 6 == 0) find.kind = as == DRIVER ? deal(TO[h]) : (int)HOUSE;
      const bool trip = find.kind >= CAMPUS;
      const bool far = slot == 2 && rating >= 4.9f;
      const float reach = as == DRIVER ? 1500 : REACH[1][m];
      const float lo = far ? reach : as == DRIVER ? 500.f : m == LEGS ? 90.f : 250.f;
      const float hi = far ? reach * (m == MOTOR ? 2.7f : 1.7f) : trip ? 2200.f : reach;
      if (pick(find.kind, o.from.p, lo, hi, o.to) && o.to.name != o.from.name) find.step = 2;
      if (find.tries % 800 == 0) find.step = 0, find.kind = -1;
    } else if (find.step == 2) {
      const Vehicle *c = missions.mine();
      const vec3 head = c ? c->fwd() : vec3{0, 0, 0};
      job_ = std::async(std::launch::async, [me = hero.p, a = o.from.road, b = o.to.road, head] {  // takes up to 20 ms over the whole city
        return std::make_shared<JobMap>(me, a, b, head);
      });
      find.step = 3;
    } else {
      if (!job_.valid()) return find = Find(), false;
      if (job_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return false;
      o.map = job_.get();
      find.near_ = o.map->near_, o.way = o.map->way;
      if (find.near_ <= 0 || find.near_ > 6000) return find = Find(), false;
      if (o.way < 80 || o.way > 6 * len(flat(o.to.p - o.from.p)) + 600) return find = Find(), false;
      price(o, find.near_);
      near_ = find.near_, offer = {o};
      if (as == COURIER && rating >= 4.5f && m != LEGS && slot == 1 && o.frail < 1.3f) second();
      variety(slot);
      find = Find();
      return true;
    }
    return false;
  }
  void second() {  // out of the same kitchen, to somebody not far from the first
    Order o;
    o.from = offer[0].from;
    for (int k = 0; k < 6; k++)
      if (pick(HOUSE, offer[0].to.p, 60, 600, o.to) && len(flat(offer[0].to.road - o.to.road)) > 30) {
        o.way = 1.35f * len(flat(o.to.road - offer[0].to.road));  // streets are longer than the crow's way
        price(o, 0, true);
        offer.push_back(o);
        return;
      }
  }
  // Both apps pay for the same real minutes, including pickup. Waiting and detours cannot raise a quote.
  static constexpr float MINUTE = 46;
  void price(Order &o, float fetch, bool secondDrop = false) {
    const int m = means();
    const bool foot = m == LEGS;
    // A runner can cross the street instead of circling the block in a one-way system.
    const auto walk = [](vec3 a, vec3 b, float road) {
      const float d = len(flat(b - a));
      return clampf(road, d, 1.45f * d + 30);
    };
    o.pickup = foot && !secondDrop ? walk(hero.p, o.from.p, fetch) : fetch;
    o.distance = o.pickup + (foot && !secondDrop ? walk(o.from.p, o.to.p, o.way) : o.way);
    const float stops = secondDrop || as == DRIVER ? 30 : foot ? 25 : m == PEDALS ? 45 : 65;
    o.seconds = o.distance / (m == MOTOR ? 10.f : m == PEDALS ? 5.6f : 4.4f) + stops;
    // A busy hour mostly brings more calls. Save the bigger premiums for difficult trips.
    o.surge = 1 + std::min(.12f, (rush(as).x - 1) * .15f);
    const float x = o.surge * (rating >= 4.9f ? 1.15f : rating >= 4.8f ? 1.10f : rating < 4 ? .9f : 1.f);
    o.pay = lroundf(o.seconds / 60 * MINUTE * x);
    static const char *F[] = {"Priya", "Fatima", "Olivia", "Hannah", "Chloe", "Sophie", "Mei", "Aisha", "Doreen", "Emma", "Brenda", "Nadia"}, *M[] = {"Liam", "Noah", "Mateo", "Omar", "Dev", "Tyler", "Gord", "Lucas", "Kwame", "Yusuf", "Diego", "Wayne"};
    o.seed = r.next();
    o.who = (castLook(C_FARE, o.seed).fem ? F : M)[r.i(12)];
    if (as == COURIER) goods(o);
  }
  void goods(Order &o) {
    const std::string &n = o.from.name;
    const auto has = [&](std::initializer_list<const char *> w) {
      for (auto q : w)
        if (n.find(q) != std::string::npos) return true;
      return false;
    };
    const auto one = [&](std::initializer_list<const char *> w) { return std::string(*(w.begin() + r.i((int)w.size()))); };
    o.hot = o.food = true, o.frail = .6f;
    switch (o.from.sells) {
      case 'f':
        o.what = has({"PIZZ"}) ? one({"a large pizza", "two pizzas and dip"}) : has({"BURGER"}) ? one({"burgers and fries", "a poutine"}) : has({"TACO", "MEX", "BURRITO"}) ? one({"a bag of tacos", "burritos"})
                 : has({"CHICKEN", "WING"}) ? one({"fried chicken", "a pound of wings"}) : has({"SUSHI"}) ? "a tray of sushi" : has({"PHO", "THAI", "NOODLE", "RAMEN", "VIET", "CHIN"}) ? one({"noodle soup", "supper for two"})
                 : has({"SHAWARMA", "GRILL", "KEBAB"}) ? one({"shawarma plates", "a mixed grill"}) : one({"a poutine", "today's special", "supper for two", "soup and a sandwich"});
        if (has({"SUSHI"})) o.hot = false;
        if (o.what.find("soup") != std::string::npos) o.frail = 1.1f;
        break;
      case 'c':
        if (has({"ICE", "GELATO", "FROZEN"})) o.what = "a tub of ice cream", o.hot = false, o.frail = .5f;
        else if (has({"BAK", "CAKE", "SWEET", "PASTR"}) || r.chance(.25f)) o.what = one({"a birthday cake", "a box of butter tarts"}), o.hot = false, o.frail = 1.4f;
        else o.what = one({"four coffees in a tray", "a double-double and a muffin", "tea for the whole office"}), o.frail = 1.1f;
        break;
      case 'l': o.what = one({"chips and milk", "ketchup chips", "bagged milk and bread"}), o.hot = false; break;
      case 'g': o.what = one({"a bag of groceries", "eggs and maple syrup", "a week of groceries"}), o.hot = false, o.frail = .8f; break;
      case 'p': o.what = has({"DENT"}) ? "a new night guard" : has({"PHARM", "DRUG", "REMEDY"}) ? "a prescription" : one({"cough syrup and tissues", "a big box of bandages"}), o.hot = o.food = false, o.frail = .3f; break;
      default: o.what = one({"a parcel", "a pair of winter boots", "a parcel marked FRAGILE"}), o.hot = o.food = false, o.frail = o.what.back() == 'E' ? 1.2f : .3f;
    }
  }

  // ---- the phone ----
  struct Row {
    int does;
    std::string s;
    const char *no;
    int item = -1;
  };
  enum { GO_DRIVE, GO_BRING, GO_OFF, AWAY, DROP, CONFIRM, BOOK, BUSES, BUSMAP, BUSEND, TALES, TALEEND, CHAPTER, PLAN, WALLET, ALBUM, FILMS, HOME, BIDS, TAKE, NUTS, TRADE = 100 };  // TRADE and on: a page of trades.h, from + 30 in the middle of a job
  std::vector<Row> row;  // the page that is open, empty: none
  std::string title;     // of a page that is not his own
  size_t at = 0;
  float pageT = 0, tipT = 0;
  bool yes = false, no = false;
  static const char *app(int as_) { return as_ == COURIER ? "CHIPMUNK" : "CANOE"; }
  bool inBook() const { return row.size() == 1 && row[0].does == BOOK; }
#include "gig_offers.inc"
  bool phone() const { return !row.empty() || !offer.empty(); }
  static bool sitting() { return atCabinet() || casino.at >= 0 || estate.idle.kind || hero.mode == PM_SPORT; }  // at a table, in bed or at a game the keys mean something else
  // Before the shops, beds and churches: while the phone asks, or at the door of an order, the keys are for that.
  void listen() {
    yes = no = false;
    if (gEnv.slept > 0) {
      clearChoices(), offer.clear();  // he slept with the supper beside him
      for (auto &o : job) o.heat = std::max(0.f, o.heat - gEnv.slept / 40);
      clock -= gEnv.slept * 60, gEnv.slept = 0;
    }
    if (missions.cur >= 0 && missions.cur != Missions::GIG && missions.cur != Missions::STORY && (row.empty() || row[0].does < TRADE + 30)) offer.clear(), row.clear();  // he works for somebody else now
    if (by >= 0 && (missions.cur >= 0 || hero.dead || hero.busted)) clearChoices();
    missions.ask = false;
    if (!gTown.on || hero.dead || hero.busted || places.busy()) return;
    if (sitting()) return offer.clear(), row.clear();
    missions.ask = phone() || errand;
    if (phone() && gKeys.retry) no = true, gKeys.retry = false;
    if (!offer.empty() && row.empty() && offerT > THINK - .8f) return;  // it has only just come up: that E was meant for something else
    if ((phone() || errand) && gKeys.act) yes = true, gKeys.act = false;
  }
  void open(bool trip);  // handset.h
  void page(float dt);

  // Every tick while no job is running.
  void idle(float dt, bool choosingStop) {
    if (!gTown.on) return;
    track(dt);
    if (bye > 0 && (bye -= dt) <= 0) missions.act[0].on = false;
    if (hero.dead || hero.busted) return offer.clear(), row.clear();
    if (!as && rides + drops == 0 && hero.riding() && !missions.restT) {
      const float t0 = tipT;
      tipT += dt;
      if (t0 < 45 && tipT >= 45 && gDash.tipT <= 0 && wheels() && fits(COURIER, *wheels())) gDash.hint("Press T for your phone: drive people or bring them supper, for money", 7);
    }
    const bool ready = as && !sitting() && hero.heat <= 0 && !bar(as);
    if (ready && offer.empty() && !choosingStop && (row.empty() || browsing() || title.empty())) fill(dt);
    if (!row.empty()) return quiet(), page(dt);
    if (offer.empty()) {
      if (choosingStop) return;  // an order must not take E from the bus list
      if (gKeys.retry.hit && missions.failT <= 0 && !sitting() && !missions.talking()) {
        gKeys.retry = false;
        open(false);
        if (as && row[at].does == BIDS) {
          row.clear(), showBids();
          at = row.size() - 1;  // T then E still signs off.
        }
        return;
      }
      if (!ready || missions.restT > 0 || (nextT -= dt) > 0 || choices.empty()) return;
      selectBid(0), offerT = THINK, snd.play(SX_BUZZ, .6f);
      return;
    }
    quiet();
    gDash.blip(offer[0].from.road, colour(as), BI_JOB, true);
    if (no || (offerT -= dt) <= 0 || bar(as) || hero.heat > 0) {
      if (no) snd.play(SX_CLICK, .5f, 0, .8f);
      offer.clear();
      return rest();
    }
    if (yes) accept();
  }
  static void quiet() {
    if (gDash.tipNow && !gDash.owned()) gDash.tipT = 0;  // E and T are for the phone just now, whatever the shop beside him says
    shopping.restT = std::max(shopping.restT, .05f);
  }
  void rest() { nextT = r.r(5, 13) / rush(as).x * (rating < 4 ? 1.7f : 1.f); }
  void accept() {
    std::vector<Order> o;
    o.swap(offer);
    const float n = near_;
    missions.sideBegin(Missions::GIG);
    stop();
    job = o;
    if (job.front().kind == REGULAR) regular.taken = true;
    clock = (eta(n) + 50) * allowance(job[0]);
    stars = 5, soft = sayT = 0;
    feelStart();
    snd.play(SX_CATCH, .6f, 0, 1.3f);
  }
  void track(float dt) {
    rodeT += dt;
    if (hero.riding() && hero.veh >= 0) last = {hero.veh, cars.v[hero.veh].gen}, rodeT = 0;
  }

  // ---- how he drives ----
  void feelStart() { was = flat(hero.v), wasP = hero.p, hp = hero.riding() && hero.veh >= 0 ? cars.v[hero.veh].health : 1; }
  // Bit 1: a knock, and in `hard` how bad. Bit 2: hard on the brakes or round a bend. Bit 4: too fast for the sign.
  int feel(float dt, float &hard, float most = 7.6f) {  // most: what counts as hard, m/s2
    const vec3 v = flat(hero.v);
    const bool jump = len(hero.p - wasP) > 4;
    const float a = jump ? 0 : len(v - was) / std::max(dt, 1e-3f), s0 = soft;
    was = v, wasP = hero.p;
    soft = damp(soft, std::min(a, 60.f), 10, dt);
    sayT = std::max(0.f, sayT - dt);
    int o = 0;
    hard = 0;
    const Vehicle *c = missions.mine();
    if (c && (hpOf.i != c->id || hpOf.gen != c->gen)) hpOf = {c->id, c->gen}, hp = c->health;  // old dents are no news
    if (c) {
      if (hp - c->health > .015f) o |= 1, hard = std::max(.12f, hp - c->health);
      if (c->health != hp && (o || c->health > hp)) hp = c->health;
    }
    if (hero.mode != PM_FOOT) {
      if (soft > 15 && s0 <= 15) o |= 1, hard = std::max(hard, .2f);
      if (soft > most && s0 <= most) o |= 2;
    }
    if (hero.mode == PM_RAGDOLL && !down) o |= 1, hard = std::max(hard, .35f);
    down = hero.mode == PM_RAGDOLL;
    if (c && c->s().cls != VC_BICYCLE && (limitT -= dt) <= 0) {
      limitT = .25f;
      const int l = gMap.nearest(c->p, nullptr, c->fwd(), false, 9);
      const bool over = l >= 0 && len(v) * 3.6f > roundf(gMap.lane[l].spd / .97f * 3.6f / 10) * 10 + 25;  // as the police see it
      fastT = over ? fastT + .25f : 0;
      if (fastT > 1) o |= 4;
    }
    return o;
  }
  bool down = false;

  // ---- on a trip ----
  void trip(float dt) {
    track(dt);
    if (bye > 0 && (bye -= dt) <= 0) missions.act[0].on = false;
    errand = asks = false;
    if (job.empty()) return missions.quit("");
    if (!row.empty()) {
      quiet(), page(dt), yes = false;  // that E was for the phone, not for the door as well
      if (missions.cur != Missions::GIG) return;
    } else if (gKeys.retry.hit && !missions.talking())
      gKeys.retry = false, open(true);
    if (as == DRIVER) drive(dt);
    else bring(dt);
  }
  void end() {
    stop(inBook());  // A drop-off can come halfway through writing a text.
    missions.quit("");
    rest();
    if (as == OFF) return;
    nextT += 3;
  }
  void rate(float s) {
    s = clampf(s, 1, 5);
    // A good evening counts even after hundreds of trips.
    const float d = s - rating;
    rating = roundf(clampf(rating + (d > 0 ? std::max(d * .2f, std::min(d, .02f)) : std::max(-.35f, d * .2f)), 1, 5) * 100) / 100;  // a whole step at least, or rounding holds him just under 4
  }
  const Order &now_() const { return job[job.size() > 1 && job[0].done]; }  // the one he is busy with
  void giveUp() {
    const bool had = aboard;
    const Order o = now_();
    if (!had) rating = std::max(1.f, rating - .05f), gDash.say("CANCELLED", as == DRIVER ? o.who + " will find somebody else" : "The kitchen sighs", 0xe8e4da, 2.5f);
    else if (as == DRIVER) step_out(o), rate(1), gDash.say("ONE STAR", o.who + " walks the rest", 0xff5a4a, 3);
    else {
      rate(1);
      if (o.food) hero.hp = std::min(1.f, hero.hp + .2f), karma.add(-2, "Ate somebody's order");
      gDash.say("ONE STAR", o.food ? "You had " + o.what + ". It was good" : "Returned to the sender", 0xff5a4a, 3);
    }
    finish();
  }
  // Out of a job without losing whoever is just walking off.
  void finish() {
    const float b = bye;
    end();
    bye = b;
  }
  // Knocked out or arrested: Missions::step() asks for this in place of its own words.
  void over(bool dead) {
    if (missions.cur != Missions::GIG || job.empty()) return;
    const Order o = now_();
    if (aboard && !dead) rate(1);
    gDash.say("TRIP OVER", dead ? as == DRIVER ? aboard ? o.who + " is shaken but fine, and sends flowers" : o.who + " has called another car" : "Someone else brings " + o.who + " something to eat"
                           : as == DRIVER && aboard ? o.who + " told the officer you seemed nice" : aboard ? "The police kept " + o.what : o.who + " has seen it on the news", 0xff5a4a, 4);
    end();
  }
  long tipFor(const Order &o, int k, Rng &rng) const {
    if (o.kind == GRUMP) return 0;
    if (k == 5 && (o.kind == GENEROUS || o.kind == REGULAR)) return lroundf(o.pay * .45f);
    static const float T[] = {0, 0, 0, .04f, .13f, .22f};
    const float chance = (k > 4 ? .85f : k > 3 ? .55f : k > 2 ? .25f : 0.f) * (rating < 4 ? .5f : rating >= 4.8f ? 1.15f : 1.f);
    if (!rng.chance(chance)) return 0;
    return std::max(1L, lroundf(o.pay * T[k] * rng.r(.7f, rating >= 4.9f ? 1.8f : 1.45f)));
  }
  void paid(const Order &o, float s, const std::string &word) {
    const int k = (int)clampf(roundf(s), 1, 5);
    if (!regular.app && k == 5 && o.kind != SHADY && o.kind != GRUMP)
      regular = {as, o.seed, o.who};
    const long tip = tipFor(o, k, r);
    const float before = rating;
    rate((float)k);
    (as == DRIVER ? rides : drops)++;
    earned += o.pay + tip;
    const std::string news = before < 4 && rating >= 4 ? "Full pay again" : before < 4.8f && rating >= 4.8f ? "Three offers, +10% pay" :
                             before < 4.9f && rating >= 4.9f ? "Long runs, +15% pay" : word;
    places.pay(o.pay + tip, (fmt("%d stars, ", k) + (tip ? fmt("$%ld tip. ", tip) : std::string("no tip. ")) + news).c_str());
    if (o.kind == SHADY) karma.add(-3, "Off the books");
    else if (k > 3) karma.add(k > 4 ? 1.f : .5f, as == DRIVER ? "A good ride" : "Right to the door");
  }
  static vec3 stand(const Place &q) {  // where somebody waits: up on the pavement beside the lane
    if (q.lane >= 0) {
      const Lane &l = gMap.lane[q.lane];
      vec3 p;
      if (walkBeside(gTown.road[l.road], q.road, l.against, p) && Player::roomAt(p)) return p;
    }
    const vec3 sd{-q.dir.z, 0, q.dir.x};
    for (float a : {0.f, 3.f, -3.f, 6.f, -6.f, 9.f, -9.f})
      for (float o = 1.5f; o < 11; o += .5f) {
        vec3 p = q.road + q.dir * a + sd * o;
        const float g = W.ground(p.x, p.z, q.road.y + 1).y;
        if (const float up = g - gTown.lift(q.road.x, q.road.z); up < .06f || up > .5f) continue;
        p += sd * .7f;
        p.y = W.ground(p.x, p.z, g + .5f).y;
        if (Player::roomAt(p) && !gTown.wet(p.x, p.z)) return p;
        break;
      }
    const vec3 p = q.road + sd * 4.5f;  // a road without a kerb
    return Player::freeNear(onLand(p + vec3{0, .5f, 0}), p.y + 1);
  }
  static float speed() { return len(flat(hero.v)); }
  void step_out(const Order &o) {
    CastMember &a = missions.act[0];
    Vehicle *c = ride.i >= 0 && cars.v[ride.i].on && cars.v[ride.i].gen == ride.gen ? &cars.v[ride.i] : nullptr;
    if (!c) return;
    if (c->kind == VK_MINIVAN) c->slid = 1.6f;
    fareOut();
    a.step_out(c->at({-.2f, 0, c->s().half.z + .7f}) + vec3{0, .4f, 0}, c->yaw());
    const bool home = o.to.kind == HOUSE && len(flat(o.to.p - a.p)) < 45;
    a.walk(home ? o.to.p : a.p + c->right() * 14, 1.6f, true);
    bye = 25;
    snd.play(SX_DOOR);
  }
  void say(const Order &o, const std::string &s) { gDash.talk(o.who, s); }

  void drive(float dt) {
    static const char *hi[] = {"Hi! Front seat all right? I get car sick in the back.", "Oh good, you have heat. My last ride did not.", "Sorry, were you waiting long? Sorry.", "Nice car. Is it always this clean? Don't answer.",
                               "Hey there. No rush, I left early for once.", "Thanks for stopping, eh. It's a long walk."},
                      *chat[] = {"If a train comes at Richmond, we just talk. I have lots of stories.", "My cousin's in the other London. She says ours has better parking.", "Is it construction again? Ah well. Somebody has to fix it.",
                                 "I grew up near here. That used to be a field. And that. And that.", "How about those Knights, eh?", "Take whatever way you like. The phone thinks it knows.", "I saw a goose stop six cars today. Nobody honked. The goose did.",
                                 "Do you do this full time, or are you also a musician?"},
                      *air[] = {"First flight in ten years. Did I turn the stove off?", "My flight is at a normal hour next time. I promise myself."}, *late[] = {"Ha. That was a good night. Is this my street? No. Is THIS my street?", "I sang. In front of people. Drive.", "You are my best friend. What is your name?"},
                      *knock[] = {"Oh! Sorry. Was that us?", "Careful there, bud. No harm done. Some harm done.", "We should leave a note, eh?"}, *hard[] = {"Whoa. Easy on the brakes.", "My coffee! No, it's fine. It's on the floor now.", "Sorry, could you go a bit easier?"},
                      *quick[] = {"There is a sign back there. With a number on it.", "I'm not in that much of a hurry. Really.", "Is it always this fast, or am I getting old?"};
    Order &o = job[0];
    Vehicle *c = missions.mine();
    CastMember &a = missions.act[0];
    clock -= dt;
    if (!aboard) {
      gDash.timer = std::max(0.f, clock);
      if (clock < -90) return gDash.say("TOO LATE", o.who + " took the bus", 0xff5a4a, 3), rate(2), a.on = false, finish();
      if (len(flat(o.from.road - hero.p)) < 130 && !a.on && Driver::loaded(o.from.road)) {
        const vec3 p = stand(o.from);
        a.put(C_FARE, p + vec3{0, .3f, 0}, atan2f(o.from.road.z - p.z, o.from.road.x - p.x), o.seed);
        waitT = 0;
      }
      if (!c || !fits(DRIVER, *c)) {
        if ((out += dt) > 60) return gDash.say("CANCELLED", "No car, no ride", 0xff5a4a, 3), rate(3), a.on = false, finish();
        return missions.noGoal("Get back in a car. " + o.who + " is waiting");
      }
      out = 0;
      gDash.thenOn = true, gDash.then = o.to.road;
      missions.goal(a.on ? a.home : o.from.road, "Pick up " + o.who + ": " + o.from.name, 2);
      if (!a.on) return;
      const float d = len(flat(a.p - hero.p));
      if (d < 25 && a.there()) a.face = atan2f(hero.p.z - a.p.z, hero.p.x - a.p.x);
      if (d > 14 || len(c->v) > 1.2f) {
        if (len(flat(a.to - a.home)) > .5f && len(c->v) > 3) a.walk(a.home);
        return;
      }
      const vec3 l = c->local(a.p);
      a.walk(c->at({-.3f, 0, (l.z > 0 ? 1.f : -1.f) * (c->s().half.z + .6f)}), 2.4f);
      if ((waitT += dt) < 9 && fabsf(l.z) > c->s().half.z + 1.3f) return;
      if (waitT < 9 && fabsf(l.x) > c->s().half.x + .3f) return;
      a.on = false, aboard = true;
      ride = {c->id, c->gen};
      fareIn(c->gen, a.look, c->kind == VK_MINIVAN);
      if (c->kind == VK_MINIVAN) cars.v[c->id].slid = 1.5f;
      snd.play(SX_DOOR);
      const bool slow = clock < 0;
      stars -= clampf(-clock / 45, 0, 1.2f);
      if (c->health < .6f) stars -= .7f;
      if (hero.heat > 0) stars -= .5f;
      clock = (eta(o.way) * 1.15f + 45) * allowance(o);
      feelStart(), waitT = 0;
      gDash.line.clear(), gDash.lineT = 0;
      say(o, o.kind == SHADY ? "If anyone asks, you never saw me. Especially my boss." :
             o.kind == LOUD ? "GO KNIGHTS GO! Sorry. Still got my arena voice on." :
             o.kind == GRUMP ? "My last driver missed the light. Twice." :
             o.kind == HURRY ? "I told them five minutes. That was five minutes ago." :
             o.kind == REGULAR ? "There you are! I saved your number under Good Driver." :
             o.kind == GENEROUS ? "Keep the coffee in the cup and I'll make it worth your while." :
             c->health < .6f ? "Hi. Is the car supposed to look like that? It has character." : slow ? "There you are! I was about to walk." : hi[r.i(6)]);
      return;
    }
    // ---- with somebody beside him ----
    Vehicle *k = cars.v[ride.i].on && cars.v[ride.i].gen == ride.gen ? &cars.v[ride.i] : nullptr;
    if (!k || k->wrecked) {
      rate(1);
      if (k) step_out(o);
      gDash.say("TRIP OVER", k ? o.who + " got out in time. The car did not" : "Your car is gone, and so is " + o.who, 0xff5a4a, 4);
      return finish();
    }
    if (c != k) {
      if ((out += dt) > 25 || len(k->p - hero.p) > 90) {
        step_out(o);
        return gDash.say("ONE STAR", o.who + " got tired of waiting in your car", 0xff5a4a, 3), rate(1), finish();
      }
      gDash.timer = 25 - out;
      gDash.task = o.who + " is still in your car. Go back";
      gDash.goalOn = true, gDash.goal = k->p;
      gDash.blip(k->p, 0x4aa8ff, BI_CAR, true);
      return;
    }
    out = 0, waitT += dt;
    float bad;
    const int f = feel(dt, bad);
    knockT = std::max(0.f, knockT - dt);
    if (f & 1 && knockT <= 0) {  // one crash is one crash, however often it rattles
      stars -= .35f + std::min(1.f, bad * 2), knockT = 1;
      if (sayT <= 0) say(o, knock[r.i(3)]), sayT = 4;
    } else if (f & 2 && knockT <= 0) {  // does not hold back a knock: every crash begins like hard braking
      stars -= .12f;
      if (sayT <= 0) say(o, hard[r.i(3)]), sayT = 7;
    } else if (f & 4) {
      stars -= .03f;
      if (sayT <= 0) say(o, quick[r.i(3)]), sayT = 14;
    }
    if (hero.heat >= 1 && !chased) chased = true, stars -= 1, say(o, "Those lights are not for us, are they? Oh. They are for us."), sayT = 8;
    if (waitT > 9 && waitT - dt <= 9 && sayT <= 0 && gDash.line.empty()) say(o, o.kind == LOUD ? "I SAID, YOU CAN TURN THE RADIO DOWN!" : o.to.kind == AIRPORT ? air[r.i(2)] : o.from.kind == BAR ? late[r.i(3)] : chat[r.i(8)]);
    stars = std::max(stars, 1.f);
    gDash.timer = std::max(0.f, clock);
    gDash.meter = sat((stars - 1) / 4), gDash.meterName = "MOOD";
    missions.goal(o.to.road, "Take " + o.who + " to " + o.to.name, 3);
    const float d = len(flat(o.to.road - hero.p));
    if (d > 15 || fabsf(o.to.road.y - hero.p.y) > 7) return;
    if (speed() > 1.2f) return gDash.hint("Stop here to let " + o.who + " out", .2f);
    const float s = stars - clampf(-clock / 60, 0, 1.5f);
    static const char *W5[] = {"Best driver in the 519", "Smooth as fresh ice", "Did not mention the weather once"}, *W3[] = {"We arrived. Mostly", "Fine. It was fine", "I held on"}, *W1[] = {"My mother prays for you", "I kissed the sidewalk", "Never again. Sorry"};
    step_out(o);
    paid(o, s, s > 3.9f ? W5[r.i(3)] : s > 2.4f ? W3[r.i(3)] : W1[r.i(3)]);
    finish();
  }

  static float worst(const Order &o) { return std::min(o.shape, o.hot ? o.heat : 1.f); }
  bool atDoor(vec3 p) const { return (hero.mode == PM_FOOT || (hero.mode == PM_BOARD && sk8.st == SK_GROUND)) && near2(p, hero.p, 3.2f, 2.5f); }
  // Leads to the street before a door first, and from close by to the door itself.
  void lead(const Place &q, const std::string &what) {
    const bool close = len(flat(q.p - hero.p)) < 55 && Driver::loaded(q.p);
    missions.goal(close ? onLand(q.p) : q.road, what, close ? 1.f : 3.f);
    if (close && hero.riding() && speed() < 3) gDash.hint("Park it and walk to the door", .2f);
  }
  void bring(float dt) {
    clock -= dt;
    if (len(flat(job[0].from.p - hero.p)) < 6) errand = true, quiet();  // on this job the shop sells him nothing, or a second tap of E would buy a bat
    const Vehicle *l = last.i >= 0 ? &cars.v[last.i] : nullptr;
    if (l && l->on && l->gen == last.gen && l->wrecked && aboard && rodeT < 3) {  // with him and the bag in it, or just thrown out
      rate(2);
      gDash.say("TRIP OVER", "Nothing left of " + now_().what + " but the receipt", 0xff5a4a, 4);
      return finish();
    }
    if (!aboard) {
      Order &o = job[0];
      gDash.timer = std::max(0.f, clock);
      gDash.thenOn = true, gDash.then = o.to.road;
      if (clock < -120) return gDash.say("TOO LATE", "Somebody else has picked it up", 0xff5a4a, 3), rate(3), finish();
      lead(o.from, "Fetch " + o.what + (job.size() > 1 ? " and one more order" : "") + ": " + o.from.name);
      if (!atDoor(onLand(o.from.p))) return;
      asks = true;
      gDash.hint("E: pick up " + std::string(job.size() > 1 ? "both orders" : o.what), .2f);
      if (!yes) return;
      aboard = true, rodeT = 99;
      snd.play(SX_CATCH, .7f);
      static const char *hand[] = {"There you go. Mind the bumps, eh?", "Careful, that one leans.", "Tell them sorry about the wait. And you, sorry about the wait.", "Two napkins or nine? Nine. Good choice."};
      gDash.talk(o.from.name, o.hot ? r.chance(.5f) ? "Hot out of the kitchen. Go, go. Drive safe, but go." : hand[r.i(4)] : hand[r.i(4)]);
      float w = 0;
      for (auto &q : job) w += q.way;
      clock = whole = (eta(w) * 1.15f + 45 + 25 * job.size()) * allowance(o);
      feelStart();
      return;
    }
    if (hero.mode == PM_SWIM) {
      if ((out += dt) > 1.5f) return rate(1), gDash.say("TRIP OVER", "The geese are having " + now_().what, 0xff5a4a, 4), finish();
    } else
      out = 0;
    float bad;
    const int f = feel(dt, bad);
    Order *to = nullptr;
    for (auto &o : job) {
      if (o.done) continue;
      o.heat = std::max(0.f, o.heat - dt * .5f / whole * (gEnv.air() < 3 ? 1.25f : 1.f));  // half cold by the time the app has promised
      if (f & 1 && knockT <= 0) o.shape -= o.frail * clampf(bad * 1.1f, .1f, .55f);
      if (f & 2) o.shape -= o.frail * .03f;
      o.shape = std::max(0.f, o.shape);
      if (!to) to = &o;
    }
    knockT = f & 1 && knockT <= 0 ? .7f : std::max(0.f, knockT - dt);
    if (!to) return finish();
    Order &o = *to;
    if ((f & 1) && sayT <= 0) {
      sayT = 5;
      gDash.hint(o.shape < .3f ? "That is no longer " + o.what + ". That is soup." : "Something slid over in the bag", 2.5f);
    }
    gDash.timer = std::max(0.f, clock);
    const bool cold = o.hot && o.heat <= o.shape;
    gDash.meter = worst(o), gDash.meterName = cold ? o.heat > .7f ? "STILL HOT" : o.heat > .4f ? "LUKEWARM" : "COLD" : o.shape > .85f ? "IN ONE PIECE" : o.shape > .45f ? "A BIT SHAKEN" : "A MESS";
    if (job.size() > 1) gDash.countName = "ORDER", gDash.count = 1 + job[0].done, gDash.countMax = 2;
    if (clock < -300) return rate(1), gDash.say("TOO LATE", o.who + " made toast instead", 0xff5a4a, 3), finish();
    lead(o.to, "Bring " + o.who + " " + o.what + ": " + o.to.name);
    if (!atDoor(onLand(o.to.p))) return;
    errand = true;
    asks = true;
    gDash.hint("E: ring the bell", .2f);
    if (!yes) return;
    errand = false, o.done = true;
    const vec3 p = onLand(o.to.p);
    const vec3 side{-o.to.out.z, 0, o.to.out.x};
    const vec3 in = onLand(p - o.to.out * .65f + vec3{0, .3f, 0});  // in the doorway, or beside him on the step if he stands there himself
    vec3 at_ = in;
    if (len(flat(in - hero.p)) < .8f) {
      const vec3 l = onLand(in + side * .8f + vec3{0, .3f, 0}), k = onLand(in - side * .8f + vec3{0, .3f, 0});
      at_ = fabsf(l.y - k.y) > .1f ? l.y > k.y ? l : k : len(flat(l - hero.p)) > len(flat(k - hero.p)) ? l : k;
    }
    CastMember &a = missions.act[0];
    a.put(C_FARE, at_ + vec3{0, .3f, 0}, atan2f(o.to.out.z, o.to.out.x), o.seed);
    a.face = atan2f(hero.p.z - a.p.z, hero.p.x - a.p.x);
    bye = 5;
    snd.play(SX_BELL, .5f), snd.play(SX_DOOR, .5f);
    const float s = 5 - (1 - o.shape) * 3.2f - (o.hot ? std::max(0.f, .55f - o.heat) * 4 : 0) - clampf(-clock / 50, 0, 1.5f);
    static const char *W5[] = {"You are an angel. Mind the step, it's icy in winter.", "Still warm! You beauty.", "Oh, that was quick. I'm still in my slippers.", "Thanks, bud. Go Knights go."},
                      *W3[] = {"Oh. Well. It all goes to the same place.", "Did it... roll? Never mind. Thank you.", "Sorry, was it far? It feels like it was far."},
                      *W1[] = {"Is it supposed to be flat?", "I'll... put it in the freezer. Thanks. I guess.", "Sorry, I think this one's finished. As a food."};
    static const char *C1[] = {"Delivered, more or less", "It was worth a try", "The raccoons are happy"};
    say(o, o.kind == REGULAR && s > 4.49f ? "You again! I knew I picked the right person." :
           o.kind == GRUMP ? "Took you long enough. I was watching the clock." : s > 3.9f ? W5[o.hot ? r.i(4) : r.i(2) * 2] : s > 2.4f ? W3[r.i(3)] : W1[r.i(3)]);
    paid(o, s, s > 3.9f ? "Right to the door" : C1[r.i(3)]);
    for (auto &q : job)
      if (!q.done) return;
    finish();
  }
  float whole = 60;

  // ---- on the screen ----
  static unsigned colour(int as_) { return as_ == COURIER ? 0xd07a2e : 0x3f9ab0; }
  static std::string dist(float m) { return m < 950 ? fmt("%d m", (int)roundf(m / 10) * 10) : fmt("%.1f km", m / 1000); }
};
static Gigs gigs;
void Missions::gig(float dt) { gigs.trip(dt); }
void Missions::gigOver(bool dead) { gigs.over(dead); }
