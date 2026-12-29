// ============================================================================
//  17b. KARMA
//     What the town thinks of him, -100..100, in a city pack only: New York's
//     story is about criminals. Bad deeds come in as events, good ones from
//     deeds.h and from honest work. Five steps, and he dresses the part.
// ============================================================================

// What he wears when he has bought nothing, by step: -2 punk, -1 rough, 0 as he came, 1 neat, 2 a man of business.
static Look karmaLook(int step) {
  Look l = skaterLook();
  if (!step) return l;
  l.hatT = 0;
  l.sole = rgb(0x17171a);
  if (step < 0) {
    const bool punk = step < -1;
    l.topT = punk ? 2 : 1;
    l.top = rgb(punk ? 0x141416 : 0x2a2b30);
    l.top2 = rgb(punk ? 0x8a1c1c : 0x3a3b40);
    l.open = punk;
    l.trim = rgb(0xb8bcc2);
    l.pants = rgb(punk ? 0x5a1a1c : 0x23262e);
    l.baggy = punk ? 1.0f : 1.4f;
    l.shoeT = punk ? 2 : 0;
    l.shoe = rgb(0x141416);
    if (punk) l.beard = 0;  // stubble takes the colour of the hair
    l.hairT = punk ? 10 : 6;
    l.hair = rgb(punk ? 0x3fae3a : 0x1a1412);
    return l;
  }
  l.beard = 0;
  l.shoeT = 1;
  l.topT = step > 1 ? 4 : 2;
  l.top = rgb(step > 1 ? 0x1e2638 : 0x5a6a58);
  l.top2 = rgb(0xd8d8d4);
  l.open = step == 1;
  l.trim = rgb(0x8c1f26);
  l.pants = step > 1 ? l.top : rgb(0x8a7a5c);
  l.shoe = rgb(step > 1 ? 0x17120f : 0x4a2e1c);
  l.baggy = step > 1 ? 1.08f : 1.15f;
  if (step > 1) l.wear = WR_TIE;
  return l;
}

struct Karma {
  static constexpr long BOX = 40;  // price of a box for the food bank
  bool box = false;                // he carries one
  float v = 0, lastD = 0, showT = 99;  // lastD, why, showT: the last deed, for the HUD
  const char *why = "";
  int step_ = 0, deeds = 0;  // deeds: good ones so far
  float restT[4] = {};
  int car = -1;  // the last one he sat in: getting back in is no theft, and losing it no crime
  uint32_t gen = 0;
  vec3 was[2];  // his speed one and two ticks ago: what an event tells of has already slowed him
  bool on() const { return gTown.on; }
  static const char *title(int s) {
    static const char *n[] = {"MENACE", "TROUBLE", "NOBODY SPECIAL", "GOOD NEIGHBOUR", "PILLAR OF THE COMMUNITY"};
    return n[s + 2];
  }
  // Up at 25 and 65, and back only a little below, so that one deed does not dress and undress him.
  int step() const {
    const float a = fabsf(v), s = sgn(v);
    const int was = s * step_ > 0 ? abs(step_) : 0, k = a >= (was > 1 ? 58 : 65) ? 2 : a >= (was > 0 ? 18 : 25) ? 1 : 0;
    return s < 0 ? -k : k;
  }
  void add(float d, const char *w) {
    if (!on()) return;
    v = clampf(v + d, -100, 100);
    if (d > 0 && v >= 25) stamps.earn(Stamps::NEIGHBOUR);
    lastD = showT < 1.5f && why == w ? lastD + d : d;
    why = w;
    showT = 0;
  }
  void set(float k) { v = k, step_ = k < 0 ? -2 : 2, step_ = step(), showT = 99, car = -1; }
  bool once(int k, float t) {
    if (restT[k] > 0) return false;
    restT[k] = t;
    return true;
  }
  void hear(float dt) {
    const vec3 before = was[1];
    was[1] = was[0], was[0] = hero.v;
    showT += dt;
    for (float &t : restT) t = std::max(0.f, t - dt);
    if (!on()) return;
    for (auto &e : gEvents.last) {
      if (e.by != 0) continue;
      const Vehicle *c = e.who >= 0 && e.who < VEH_MAX ? &cars.v[e.who] : nullptr;
      const bool his = c && e.who == car && c->gen == gen;
      if (e.type == EV_ENTER && c) car = e.who, gen = c->gen;
      if (c && c->kind == VK_STOCK && gTown.on && gTown.oval.shut && (e.type == EV_CRASH || e.type == EV_WRECKED)) continue;  // rubbing is racing
      if (e.type == EV_PED_HIT && e.who >= NPC_N && e.who < NPC_ALL) {
        if (police.a[e.who - NPC_N].role != AR_THUG && once(0, .6f)) add(-5, "Hurt an officer");
      } else if (e.type == EV_PED_HIT && e.who >= 0 && e.who < NPC_N) {
        if ((!hero.riding() || e.mag > 2.5f) && once(0, .6f)) add(hero.riding() && e.mag > 8 ? -7.f : -4.f, hero.riding() ? "Ran somebody down" : "Hurt somebody");
      } else if (e.type == EV_JACK)
        add(-4, "Threw a driver out");
      else if (e.type == EV_ENTER && e.mag == 2 && !his)
        add(-2, "Took what is not yours");
      else if (e.type == EV_WRECKED && !his && once(1, 2))
        add(-3, "Wrecked a car");
      else if (e.type == EV_EXPLODE && !his && once(1, 2))
        add(-4, "Blew something up");
      else if (e.type == EV_SHOT && once(2, 3))
        add(-1, "Shots in the street");
      else if (e.type == EV_CRASH && c && !his && c->driver > 0 && e.mag > 7 && dot(before, norm(flat(c->p - hero.p) + vec3{1e-3f, 0, 0})) > e.mag * .5f && once(3, 3))  // by says who was in the other car, not whose fault it was
        add(-1, "Hit another car");
    }
  }
};
static Karma karma;

// The railway bridge that eats trucks has a name in town and speaks for itself: of every one it catches with the player at the wheel.
struct LowBridge {
  float v = 0, rest = 0;
  vec3 last{0, 0, 0};
  int caught = 0;
  void hear(float dt) {
    rest -= dt;
    const float was = v;
    const vec3 was_ = flat(last);
    last = hero.v;
    v = len(flat(hero.v));
    if (!gTown.on || !hero.riding() || hero.veh < 0 || rest > 0 || was < 3 || was - v < 2) return;
    const VehSpec &s = cars.v[hero.veh].s();
    for (auto &r : gTown.rail) {
      if (!r.low() || (s.cls != VC_CAR) || (cars.v[hero.veh].kind != VK_TRUCK && cars.v[hero.veh].kind != VK_BUS && !longNose(cars.v[hero.veh].kind))) continue;
      const vec3 c = cars.v[hero.veh].p, nose = c + norm(was_) * s.half.x;
      if (std::min(len(flat(c - r.mid())), len(flat(nose - r.mid()))) > 6.5f) continue;
      static const char *const L[] = {"Another one. The sign says 3.3 metres. I have not moved since 1931.", "Truck: 0. Me: still here.", "I am not getting shorter. You are too tall.", "There were pipes, stripes and a sign. And yet.",
                                      "Sorry about your roof, eh.", "Days since the last truck: 0."};
      gDash.talk("THE TALBOT STREET BRIDGE", caught % 3 == 2 ? fmt("That makes %d of you today.", caught + 1) : std::string(L[(caught * 5) % 6]));
      if (cars.v[hero.veh].kind != VK_BUS) stamps.earn(Stamps::TALBOT);
      caught++;
      rest = 12;
    }
  }
};
static LowBridge lowBridge;
