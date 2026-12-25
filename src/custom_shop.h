// ============================================================================
//  22b. THE CUSTOM SHOP
//     A bay on a lot, open from seven till midnight, for cars he has bought. He
//     drives in, and the car stands in a studio with the camera going round
//     it; every choice shows at once on the car, the bill says what each thing
//     costs, and nothing is done to the car before he has paid. ESC leaves it
//     as it was. What a car wears: custom.h, how that looks: coat() in
//     renderer.h and custom_parts.h.
// ============================================================================

struct CustomShop {
  static constexpr const char *NAME = "FORKS CUSTOM WORKS";
  static constexpr float L = 5.4f, WZ = 3.5f, H = 4.1f;  // half length, half width, height of the bay
  inline static Booth at{NAME, {0, -1000, 0}, 0};
  bool wants = false;

  // ---- the building ----
  GpuMesh bay, room;
  void init() {
    if (!gTown.on) return;
    const vec3 lot = townLotNear(startAt() + vec3{190, 0, 330}, 9);
    if (!townLot(lot, 9)) return;  // a town without such a lot has no shop
    at.p = lot;
    float best = -1;  // its door looks where the lot is open the farthest, so that one can swing in
    for (int i = 0; i < 16; i++) {
      const float a = i * TAU / 16;
      const vec3 f = yawDir(a), rt{-f.z, 0, f.x};
      float far_ = L;
      for (bool free = true; free && far_ < 40; far_ += 1)
        for (float z = -WZ; z <= WZ; z += WZ * .5f) free = free && gTown.at(at.p.x + f.x * far_ + rt.x * z, at.p.z + f.z * far_ + rt.z * z) == TC_LOT;
      if (far_ > best) best = far_, at.yaw = a;
    }
    const quat q = qaxis({0, 1, 0}, -at.yaw);
    const auto wall = [&](vec3 c, vec3 h) { places.solid(at.p + qrot(q, c), h, at.yaw); };
    wall({0, H * .5f, -WZ}, {L, H * .5f, .14f}), wall({0, H * .5f, WZ}, {L, H * .5f, .14f}), wall({-L, H * .5f, 0}, {.14f, H * .5f, WZ}), wall({0, H + .1f, 0}, {L + .2f, .12f, WZ + .2f});
    for (size_t i = 0; i < traffic.spot.size(); i++) {  // nobody parks in there or before the door. Places keep their numbers, others know their cars by them
      Traffic::Spot &o = traffic.spot[i];
      const vec3 q = in(o.p);
      if (o.kind < 0 || q.x < -L - 2.8f || q.x > L + 10 || fabsf(q.z) > WZ + 1.6f || fabsf(q.y) > 5) continue;
      o.kind = -1;
      for (auto &b : traffic.spotBin) b.erase(std::remove(b.begin(), b.end(), (int)i), b.end());
    }
    chart.fixed.push_back({at.p + vec3{0, 1, 0}, 0x6ab0ff, BI_GARAGE, false, NAME});
    make();
  }
  void make() {
    Mesh m;
    MB b(&m);
    const Finish tin = S(0x5b6168, M_CORRUGATE, .6f, 0, .3f), in = S(0xcfd2d0, M_PLAIN, .8f), steel = S(0x24282d, M_METAL, .45f, 0, .9f);
    for (float z : {-1.f, 1.f}) {
      b.st = tin;
      b.box({0, H * .5f, z * (WZ + .05f)}, {L, H * .5f, .09f});
      b.st = in;
      b.box({0, H * .5f, z * (WZ - .07f)}, {L - .02f, H * .5f, .03f});
      b.st = steel;
      b.box({L, H * .5f, z * (WZ - .30f)}, {.12f, H * .5f, .32f});
    }
    b.st = tin;
    b.box({-L, H * .5f, 0}, {.12f, H * .5f, WZ + .1f});
    b.st = in;
    b.box({-L + .15f, H * .5f, 0}, {.03f, H * .5f, WZ - .1f});
    b.st = S(0x3a3e42, M_PLAIN, .8f);
    b.box({0, H + .10f, 0}, {L + .25f, .11f, WZ + .25f});
    b.st = steel;
    b.box({L, H - .32f, 0}, {.14f, .32f, WZ - .1f});
    b.st = S(0x777a7b, M_PLAIN, .38f);  // painted concrete, lines for the car
    b.box({0, .008f, 0}, {L, .012f, WZ - .1f});
    b.st = S(0xd9b02a, M_PLAIN, .5f);
    for (float z : {-1.45f, 1.45f}) b.box({.2f, .022f, z}, {3.3f, .003f, .04f});
    b.st = S(0x101214, M_PLAIN, .5f);
    b.box({L + .10f, H + .52f, 0}, {.06f, .42f, WZ - .2f});
    b.X = mTrans({L + .17f, H + .60f, 0}) * mQuat(qaxis({0, 1, 0}, PI * .5f));
    Kit::shopName(b, NAME, 2, 0, 0, .012f, 5.8f, .42f, 0xf2efe4, .30f, false);
    Kit::shopName(b, "PAINT  STRIPES  FLAMES  WHEELS", 0, 0, -.32f, .012f, 4.6f, .16f, 0xe0662a, .25f, false);
    b.X = mat4();
    b.st = S(0xf4f8ff, M_GLOW, .5f, .9f);
    for (float x : {-3.2f, 0.f, 3.2f})
      for (float z : {-1.5f, 1.5f}) b.box({x, H - .10f, z}, {.75f, .025f, .06f});
    // along the walls: drawers, a bench with cans of paint, tyres on a rack
    b.st = S(0xa32820, M_METAL, .35f, 0, .2f);
    b.box({-3.9f, .62f, -WZ + .42f}, {.75f, .55f, .27f});
    b.st = S(0xc8ccd0, M_METAL, .25f, 0, .9f);
    for (int r = 0; r < 5; r++) b.box({-3.9f, .24f + r * .19f, -WZ + .70f}, {.68f, .008f, .012f});
    b.st = S(0x6a4c30, M_WOOD, .7f);
    b.box({-4.75f, .92f, .9f}, {.42f, .04f, 1.6f});
    b.st = steel;
    for (float z : {-.6f, 2.4f}) b.box({-4.75f, .45f, z}, {.38f, .45f, .04f});
    static const unsigned can[] = {0xb01c24, 0x1c3f8a, 0xe0a020, 0x2a6a3a, 0xd8d8d2, 0x5a2a80, 0x17181c};
    for (int i = 0; i < 7; i++) {
      b.st = S(can[i], M_METAL, .35f, 0, .3f);
      const vec3 p{-4.75f, .96f, -.4f + i * .40f};
      b.cyl(p, p + vec3{0, .21f, 0}, .085f, .085f, 14);
    }
    b.st = S(0x18181a, M_RUBBER, .9f);
    for (int r = 0; r < 2; r++)
      for (int i = 0; i < 6; i++) {
        const vec3 c{-1.6f + i * .30f, .85f + r * .85f, WZ - .48f};
        b.cyl(c - vec3{.11f, 0, 0}, c + vec3{.11f, 0, 0}, .33f, .33f, 22);
      }
    b.st = steel;
    for (float x : {-1.85f, .15f}) b.box({x, 1.1f, WZ - .48f}, {.025f, 1.1f, .30f});
    for (float y : {.50f, 1.35f}) b.box({-.85f, y, WZ - .48f}, {1.0f, .02f, .30f});
    bay.upload(m);
    m.clear();
    Pen k(&m);  // the studio: a floor that runs up into a round wall, a turntable
    k.in = true;
    k.m.st = S(0x9a9c9c, M_PLAIN, .45f);
    k.turn({0, 0, 0}, {0, 1, 0}, {{.001f, 0}, {4, 0}, {16, 0}}, 72);
    k.m.st = S(0x8d9296, M_PLAIN, .9f);
    k.turn({0, 0, 0}, {0, 1, 0}, {{16, 0}, {18.5f, .4f}, {20.2f, 1.7f}, {21, 4}, {21, 9}}, 72);
    k.m.st = S(0x5c6064, M_PLAIN, .5f);
    k.turn({0, .003f, 0}, {0, 1, 0}, {{3.62f, 0}, {3.65f, 0}}, 72);
    room.upload(m);
  }
  void drawBay(const View &v) {
    if (!bay.n || len2(at.p - v.eye) > 300 * 300) return;
    R.inst(&bay, mAt(at.p, at.yaw));
    if (len2(at.p - v.eye) < 100 * 100)
      for (float x : {-2.4f, 2.4f}) R.light(at.p + yawDir(at.yaw) * x + vec3{0, H - .5f, 0}, vec3{1.5f, 1.55f, 1.6f} * lerp(.8f, 1.2f, gEnv.night()), 9);
  }

  // ---- at its door ----
  static vec3 in(vec3 p) { return qrot(qaxis({0, 1, 0}, at.yaw), p - at.p); }
  void step() {
    if (!bay.n || hero.hp <= 0 || hero.dead || hero.busted) return;
    const vec3 l = in(hero.p);
    if (l.x > 13 || l.x < -L - 2 || fabsf(l.z) > 6 || fabsf(l.y) > 3) return;
    const auto say = [&](const std::string &s) {
      if (gDash.tipT <= 0 || gDash.tip.compare(0, 7, "That is")) gDash.hint("Forks Custom Works: " + s, .2f);
    };
    Vehicle *c = hero.veh >= 0 && hero.mode == PM_CAR ? &cars.v[hero.veh] : nullptr;
    if (gEnv.hour < 7) return say("closed. Open from 7 AM to midnight.");
    if (!c) {
      if (hero.veh < 0) say(missions.owns.empty() ? "bring a car that is yours. Any car lot sells used ones from $1,800, and it waits outside your place." : "drive your own car in and we get to work.");
      return;
    }
    if (hero.heat > 0) return say("not with the police behind you.");
    if (!missions.his(*c) || c->own < 0) return say(missions.owns.empty() ? "that is not your car. Any car lot sells used ones from $1,800. For a repaint without questions there is the spray shop." : "only a car you own. This one is somebody's.");
    if (!KitArt::takes(c->kind)) return say("we do cars, vans and pickups. Not that.");
    if (c->wrecked || c->fireT > 0 || c->burn > 0) return say("that one is past painting.");
    if (l.x > L - .6f || l.x < -L || fabsf(l.z) > WZ) return say("drive in.");
    if (len(c->v) > 1) return;
    gDash.own("E: customize your " + std::string(c->name()));
    if (!gKeys.act) return;
    gKeys.act = false;
    c->v = c->w = {0, 0, 0};
    wants = true;
  }

  // ---- the page ----
  typedef Custom U;
  enum { PAINTS, GRAPHICS, WHEELS, BILL, SHEETS, SHADE = 100, SHEET = 300, PAY, UNDO, LEAVE, LIGHT };
  int sheet = 0, row = 0, car = -1;
  uint32_t gen = 0;
  bool dusk = false, turning = false, bad = false;
  Custom was, now;
  vec3 wasCol, col;
  std::string note;
  float yaw = 0, high = .3f, dist = 1, near_ = 1, still = 0, t = 0, valueX = 0, stage = 1e9f;
  vec2 mouse0{-1, -1};

  void enter() {
    car = hero.veh, gen = cars.v[car].gen;
    const Vehicle &c = cars.v[car];
    was = now = gKits.at(c.kit), wasCol = col = c.col;
    sheet = row = 0, note.clear(), yaw = .75f, high = .24f, dist = near_ = 1, still = 0, t = 0, dusk = turning = false, mouse0 = {-1, -1};
    show();
  }
  void show() { gKits.all[Kits::BENCH] = now; }
  Vehicle *mine() const { return car >= 0 && cars.v[car].on && cars.v[car].gen == gen ? &cars.v[car] : nullptr; }

  static bool hued(int i) { return i < U::N && !U::most(i); }
  std::vector<int> rows() const {
    std::vector<int> o{SHEET};
    const uint8_t *v = now.v;
    const auto ink = [&](int f) {
      o.push_back(f);
      if (v[f] >= 8 && v[f] < U::METALS) o.push_back(f + SHADE);
    };
    if (sheet == PAINTS) {
      ink(U::PAINT), o.push_back(U::FINISH), o.push_back(U::TWO);
      if (v[U::TWO]) ink(U::TWOC);
    } else if (sheet == GRAPHICS) {
      o.push_back(U::STRIPE);
      if (v[U::STRIPE]) ink(U::STRIPEC), o.push_back(U::STRIPEW);
      o.push_back(U::FLAME);
      if (v[U::FLAME]) {
        ink(U::FLAMEC), ink(U::FLAMEC2), o.push_back(U::FLAMEL);
        if (v[U::FLAME] < 7) o.push_back(U::FLAMEO);
      }
    } else if (sheet == WHEELS) {
      o.push_back(U::RIM);
      if (v[U::RIM]) o.push_back(U::RIMS), ink(U::RIMC), ink(U::CALIPER), o.push_back(U::WALL);
    } else
      o.insert(o.end(), {(int)PAY, (int)UNDO, (int)LEAVE});
    if (sheet != BILL) o.push_back(LIGHT);
    return o;
  }
  static const char *name(int i) {
    static const char *n[U::N] = {"Finish", "Paint", "Two tone", "   Colour", "Stripes", "   Colour", "   Width", "Flames", "   Root", "   Tips", "   Reach", "   Edge", "Rims", "   Size", "   Colour", "   Calipers", "   Tyre wall"};
    return i < U::N ? n[i] : i == UNDO ? "START OVER" : i == LEAVE ? "LEAVE IT AS IT WAS" : i == LIGHT ? "Light in here" : "   Shade";
  }
  std::string value(int i) const {
    static const std::vector<const char *> n[U::N] = {{"SOLID", "METALLIC", "PEARL", "CANDY", "SATIN", "MATTE"}, {}, {"NO", "ROOF", "LOWER HALF", "HOOD", "HOOD, ROOF, TRUNK"}, {}, {"NONE", "TWO", "ONE, WITH LINES", "ONE, OFFSET", "TWO, HOOD ONLY", "HOOD SIDES"}, {}, {"20 CM", "10 CM", "15 CM", "27 CM", "35 CM"}, {"NONE", "HOT ROD", "OLD SCHOOL", "RIBBONS", "TRIBAL", "SCALLOPS", "BLADES", "TRUE FIRE"}, {}, {}, {"TO THE DOORS", "SHORT", "WHOLE CAR"}, {"PAINTED LINE", "NONE", "GHOST"}, {}, {}, {}, {}, {"BLACK", "WHITE WALL", "RED LINE"}};
    if (i == LIGHT) return dusk ? "EVENING" : "DAY";
    if (i == U::RIM) return KitArt::rimName(now.v[i]);
    if (i == U::RIMS) return mine() ? fmt("%d INCH", KitArt::inches(mine()->kind, now.v[i])) : "";
    return i < U::N && !n[i].empty() ? n[i][now.v[i]] : "";
  }

  // ---- the bill ----
  struct Item {
    std::string s;
    long d;
  };
  static std::string low(std::string s) {
    for (char &c : s) c = (char)tolower((unsigned char)c);
    return s;
  }
  std::vector<Item> bill() const {
    std::vector<Item> o;
    const uint8_t *b = now.v;
    const auto differ = [&](std::initializer_list<int> f) {
      for (int i : f)
        if (was.v[i] != now.v[i]) return true;
      return false;
    };
    static const long paint[] = {700, 950, 1300, 1700, 1100, 1000}, flames[] = {60, 780, 720, 860, 760, 560, 620, 1150}, rims[] = {80, 640, 980, 760, 890, 820, 320, 1250, 900, 840, 1180};
    if (differ({U::PAINT, U::FINISH})) o.push_back({"Full respray, " + low(value(U::FINISH)), paint[b[U::FINISH]]});
    if (differ({U::TWO, U::TWOC})) o.push_back({b[U::TWO] ? "Second colour, " + low(value(U::TWO)) : "Back to one colour", b[U::TWO] == 2 || b[U::TWO] == 4 ? 520 : 340});
    if (differ({U::STRIPE, U::STRIPEC, U::STRIPEW})) o.push_back({b[U::STRIPE] ? "Stripes" : "Stripes taken off", b[U::STRIPE] ? b[U::STRIPE] > 3 ? 190 : 290 : 60});
    if (differ({U::FLAME, U::FLAMEC, U::FLAMEC2, U::FLAMEL, U::FLAMEO})) o.push_back({b[U::FLAME] ? "Airbrush, " + low(value(U::FLAME)) : "Airbrush taken off", flames[b[U::FLAME]]});
    if (differ({U::RIM, U::RIMS, U::RIMC})) o.push_back({b[U::RIM] ? "Four rims, " + low(KitArt::rimName(b[U::RIM])) : "The rims it came with", rims[b[U::RIM]] + (b[U::RIM] ? 110 * b[U::RIMS] + (b[U::RIMC] ? 120 : 0) : 0)});
    if (b[U::RIM] && differ({U::CALIPER})) o.push_back({"Calipers painted", 130});
    if (b[U::RIM] && differ({U::WALL})) o.push_back({"Tyre walls", b[U::WALL] ? 110 : 20});
    return o;
  }
  static long tax(const std::vector<Item> &b) {
    long d = 0;
    for (auto &q : b) d += q.d;
    return (long)roundf(d * .13f);
  }
  long total() const {
    const auto b = bill();
    long d = tax(b);
    for (auto &q : b) d += q.d;
    return d;
  }

  // ---- choosing ----
  // A strip of colours: seven greys, thirty hues, four metals where they make sense; before them one for "as it was" where that makes sense
  static bool metals(int f) { return f == U::RIMC || f == U::CALIPER || f == U::STRIPEC; }
  static bool may(int f) { return f == U::PAINT || f == U::RIMC || f == U::CALIPER; }
  static int strip(int f) { return 37 + 4 * metals(f) + may(f); }
  static int hueOf(int f, int c) { return !c ? 0 : may(f) + (c < 8 ? c - 1 : c >= U::METALS ? 37 + c - U::METALS : 7 + (c - 8) / 8); }
  static int toneOf(int c) { return c >= 8 && c < U::METALS ? (c - 8) & 7 : 4; }
  static int colourAt(int f, int h, int tone) {
    if ((h -= may(f)) < 0) return 0;
    return h < 7 ? h + 1 : h >= 37 ? U::METALS + h - 37 : 8 + (h - 7) * 8 + tone;
  }
  void set(int f, int to) {
    const auto first = [&](int c, int with) {  // a colour to begin with, or nobody would see what he chose
      if (to && !now.v[c]) now.v[c] = (uint8_t)with;
    };
    now.v[f] = (uint8_t)to;
    if (f == U::PAINT) col = to ? U::colour(to) : was.v[U::PAINT] ? U::colour(was.v[U::PAINT]) : wasCol;
    if (f == U::PAINT && !to) now.v[f] = was.v[U::PAINT], col = wasCol;
    if (f == U::TWO) first(U::TWOC, 1);
    if (f == U::STRIPE) first(U::STRIPEC, 1);
    if (f == U::FLAME) first(U::FLAMEC, 8 + 8 * 4 + 4), first(U::FLAMEC2, 8 + 4);
    if (!to && !was.v[f])  // none before, none now: what he looked at on the way is not on the bill
      for (int c : f == U::TWO ? std::vector<int>{U::TWOC} : f == U::STRIPE ? std::vector<int>{U::STRIPEC, U::STRIPEW} : f == U::FLAME ? std::vector<int>{U::FLAMEC, U::FLAMEC2, U::FLAMEL, U::FLAMEO} : f == U::RIM ? std::vector<int>{U::RIMS, U::RIMC, U::CALIPER, U::WALL} : std::vector<int>{}) now.v[c] = was.v[c];
    note.clear(), show();
  }
  void change(int id, int d) {
    if (id == LIGHT) dusk = !dusk;
    else if (id >= SHADE && id < SHEET) set(id - SHADE, 8 + ((now.v[id - SHADE] - 8) & ~7) + ((now.v[id - SHADE] + d) & 7));
    else if (hued(id)) set(id, colourAt(id, (hueOf(id, now.v[id]) + d + strip(id)) % strip(id), toneOf(now.v[id])));
    else if (id < U::N) set(id, (now.v[id] + d + U::most(id)) % U::most(id));
  }

  // True when he goes. at_: 200 + sheet, 300 + row, 1000 + 64 * row + colour, or 99
  bool steer(Input &in_, int dx, int dy, bool ok, bool esc, bool ck, bool mv, bool held, vec2 mouse, int at_, float wh, float dt) {
    const auto tick = [](float p = 1.6f) { snd.play(SX_CLICK, .30f, 0, p); };
    t += dt;
    if (!mine()) return true;
    if (in_.hit[K_Q] || in_.hit[K_T]) sheet = (sheet + (in_.hit[K_T] ? 1 : SHEETS - 1)) % SHEETS, row = 0, dx = dy = 0, tick(1.8f);
    const auto r = rows();
    const int n = (int)r.size();
    row = std::min(row, n - 1);
    if (dy) row = (row + dy + n) % n, tick();
    const int over = at_ >= 1000 ? (at_ - 1000) / 64 : at_ >= 300 && at_ < 300 + n ? at_ - 300 : -1;
    if ((mv || ck) && over >= 0 && over < n && !(held && turning)) row = over;
    const int id = r[row], f = id >= SHADE && id < SHEET ? id - SHADE : id;
    bool go = ok;
    if (ck && at_ >= 200 && at_ < 200 + SHEETS) return sheet = at_ - 200, row = 0, tick(1.8f), false;
    if (ck && over == row) {
      if (const int k = (at_ - 1000) % 64; at_ >= 1000) set(f, f != id ? 8 + ((now.v[f] - 8) & ~7) + k : colourAt(f, k, toneOf(now.v[f]))), tick(1.8f);
      else if (id < U::N || id == LIGHT) dx = mouse.x < valueX ? -1 : 1;
      else go = true;
    }
    if (id == SHEET && (dx || go)) sheet = (sheet + (dx ? dx : 1) + SHEETS) % SHEETS, tick(1.8f);
    else if (go && id == PAY) return pay();
    else if (go && id == LEAVE) return true;
    else if (go && id == UNDO) now = was, col = wasCol, show(), note = "As it was when you came in.", bad = false, tick(1.4f);
    else if (dx || go) change(id, dx ? dx : 1), tick(dx < 0 ? 1.5f : 1.8f);
    // the camera: by the mouse beside the page, by the right stick, else by itself
    if (in_.pad && (in_.mx != 0 || in_.my != 0)) yaw += in_.mx * .0035f, high = clampf(high + in_.my * .0015f, .02f, 1), still = 4;
    if (!held) turning = false;
    else if (mouse0.x >= 0 && (turning || mouse.x > stage)) turning = true, yaw += (mouse.x - mouse0.x) * .009f, high = clampf(high + (mouse.y - mouse0.y) * .004f, .02f, 1), still = 4;
    mouse0 = mouse;
    if (wh != 0) near_ = clampf(near_ - wh * .0015f, .6f, 1.35f);
    if ((still -= dt) < 0) {
      const bool top = sheet == GRAPHICS;
      if (sheet == WHEELS) yaw += wrapPi(1.05f - yaw) * (1 - expf(-2.6f * dt));
      else yaw += dt * .22f;
      yaw = wrapPi(yaw), high = damp(high, sheet == WHEELS ? .06f : top ? .38f : .22f, 2, dt);
    }
    dist = damp(dist, sheet == WHEELS ? .50f : 1.f, 3, dt);
    return esc || (ck && at_ == 99);
  }
  bool pay() {
    Vehicle *c = mine();
    const long d = total();
    if (now == was) return true;
    if (hero.cash < d) return note = fmt("That is $%s. You have $%s.", commas(d).c_str(), commas(hero.cash).c_str()), bad = true, snd.play(SX_CLICK, .6f, 0, .7f), false;
    if (!places.spend(d)) return false;
    c->kit = (int16_t)gKits.of(now), c->col = col;
    missions.wear(c->own, now, col);
    snd.play(SX_BELL, .5f);
    gDash.say("LOOKS GOOD", std::string("Your ") + c->name() + " is ready. Mind the first scratch.", 0x6ab0ff, 4);
    if (saves.on && saves.ours) saves.due = .5f;
    return true;
  }

  // ---- drawn ----
  void draw(float x, float y, float w, float h, const std::function<void(float, float, float, float, int)> &spot) {
    const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    ink.plate(x, y, w, h, .88f, 12);
    stage = x + w;
    const auto r = rows();
    const float hw = (w - 24) / SHEETS;
    for (int k = 0; k < SHEETS; k++) {
      static const char *n[] = {"PAINT", "GRAPHICS", "WHEELS", "BILL"};
      const float a = x + 12 + k * hw;
      const bool on = k == sheet;
      ink.box(a + 1.5f, y + 12, hw - 3, 30, 6, C(on ? Ink::CAB : 0x24222a, on && row ? .72f : 1));
      ink.text(FN_CAPS, 17, a + hw * .5f, y + 27.5f, C(on ? Ink::NIGHT : Ink::PAPER), n[k], 0);
      spot(a, y + 10, hw, 34, 200 + k);
    }
    const float y1 = y + 56, fy = y + h - 74, rh = std::min(40.f, (fy - y1 - 4) / std::max<size_t>(1, r.size() - 1)), vw = w * .60f, vx = x + w - vw - 22;
    valueX = vx + vw * .5f;
    float yy = y1 + rh * .5f;
    if (sheet == BILL) {
      const auto b = bill();
      float q = y1 + 14;
      const auto line = [&](const std::string &s, long d, unsigned c) { ink.fit(FN_BODY, 18, x + 28, q, C(c), s, w - 150), ink.text(FN_BODY, 18, x + w - 28, q, C(c), "$" + commas(d), 1), q += 25; };
      if (b.empty()) ink.text(FN_BODY, 18, x + 28, q, C(Ink::DUST), "Nothing chosen yet.");
      for (auto &e : b) line(e.s, e.d, Ink::PAPER);
      if (!b.empty()) line("HST, 13 percent", tax(b), Ink::DUST);
      yy = fy - 2.6f * rh;
    }
    for (int i = 1; i < (int)r.size(); i++, yy += rh) {
      const int id = r[i], f = id >= SHADE && id < SHEET ? id - SHADE : id;
      const bool on = i == row;
      const float bh = rh - 6;
      if (id > SHEET && id != LIGHT) {
        spot(x + 12, yy - rh * .5f, w - 24, rh, 300 + i);
        ink.box(x + 14, yy - bh * .5f, w - 28, bh, 7, C(on ? Ink::CAB : 0x3e3a46));
        ink.text(FN_CAPS, 18, x + w * .5f, yy + .5f, C(on ? Ink::NIGHT : Ink::PAPER), id != PAY ? name(id) : now == was ? "DRIVE OUT" : "PAY $" + commas(total()) + " AND DRIVE OUT", 0);
        continue;
      }
      const int cells = f != id ? 8 : hued(id) ? strip(id) : 0;
      for (int k = 0; k < cells; k++) spot(vx + k * vw / cells, yy - rh * .5f, vw / cells, rh, 1000 + i * 64 + k);  // before the row they lie on: the first that is hit counts
      spot(x + 12, yy - rh * .5f, w - 24, rh, 300 + i);
      if (on) ink.box(x + 14, yy - rh * .5f + 1.5f, w - 28, rh - 3, 7, C(0x34313b));
      ink.fit(FN_BODY, 18, x + 26, yy, C(Ink::PAPER), name(id), vx - x - 32);
      const float s = cells ? vw / cells : 0;
      for (int k = 0; k < cells; k++) {
        const int v = now.v[f], c = f != id ? 8 + ((v - 8) & ~7) + k : colourAt(f, k, toneOf(v));
        const bool his = c == v;
        if (his) ink.box(vx + k * s - 1, yy - bh * .5f - 1, s + 2, bh + 2, 3, C(on ? Ink::CAB : Ink::PAPER));
        const vec3 q = c ? U::colour(c) : f == U::PAINT ? wasCol : vec3{.16f, .15f, .18f};
        ink.box(vx + k * s + (his ? 1.5f : .5f), yy - bh * .5f + (his ? 2 : 4), s - (his ? 3 : 1), bh - (his ? 4 : 8), 2, {q.x, q.y, q.z, 1});
      }
      if (cells) continue;
      ink.box(vx, yy - bh * .5f, vw, bh, 6, C(on ? Ink::CAB : 0x24222a));
      ink.fit(FN_CAPS, 16, vx + vw * .5f, yy + .5f, C(on ? Ink::NIGHT : Ink::PAPER), value(id), vw - 56, 0);
      for (float e : {-1.f, 1.f}) ink.icon(IC_CHEV, vx + vw * .5f + e * (vw * .5f - 14), yy, 11, C(on ? Ink::NIGHT : Ink::DUST), Ink::Fx(), e * PI / 2);
    }
    ink.checkRow(x + 20, fy + 2, w - 40, 3.2f, .7f);
    if (!note.empty()) ink.fit(FN_BODY, 16, x + 24, fy + 38, C(bad ? 0xff8a6a : 0x7af08a), note, w - 220);
    const long d = total();
    ink.text(FN_CAPS, 22, x + w - 24, fy + 28, C(d > hero.cash ? 0xff8a6a : Ink::CAB), "$" + commas(d), 1);
    ink.text(FN_BODY, 14, x + w - 24, fy + 52, C(Ink::DUST), "you have $" + commas(hero.cash), 1);
  }

  // The car on its turntable high over the town, on a clear morning or at dusk, whatever goes on below.
  void scene(vec3 town, GLuint fb, int pw, int ph, float scale) {
    const Vehicle *c = mine();
    if (!c) return;
    const Env env = gEnv;
    const float clock = gTime;
    gEnv.hour = dusk ? 20.9f : 10.6f, gEnv.utc = 0, gEnv.rain = gEnv.wet = gEnv.fog = gEnv.snow = gEnv.white = gEnv.cloud = 0, gEnv.rose = false, gEnv.season = Env::SUMMER, gEnv.real = false;
    gTime = t;
    R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
    R.insts.clear(), R.lights.clear();
    const vec3 p{floorf(town.x), 420, floorf(town.z)};
    R.inst(&room, mTrans(p));
    static Snap s;
    s = Snap();
    for (auto &v : s.veh_) v.kind = -1;
    VehS &o = s.veh_[0];
    o.kind = (int16_t)c->kind, o.p = p, o.q = quat(), o.col = col, o.gen = c->gen, o.dent = (int16_t)c->dent, o.broken = c->broken, o.kit = Kits::BENCH;
    for (float &q : o.susp) q = SUSP_REST;
    o.engine = true, o.steer = sheet == WHEELS ? -.30f : 0, o.lights = dusk ? VL_HEAD : 0;
    s.t = t, s.veh = -1, s.pos = p;
    const VehSpec &sp = c->s();
    View v;
    v.fov = .62f;
    const float far_ = std::max(7.4f, sp.half.x * 3.5f) * dist * near_, side = far_ * tanf(v.fov * .5f) * (float)pw / std::max(1, ph) * .46f;  // it stands in the free part of the picture
    const vec3 f{cosf(yaw), 0, sinf(yaw)}, rt = cross(f, vec3{0, 1, 0});
    v.at = p + (sheet == WHEELS ? vec3{sp.axF * .8f, sp.cy * .55f, sp.half.z * .8f} : vec3{0, sp.cy * .8f, 0}) + rt * side;
    v.eye = v.at + (f * cosf(high) + vec3{0, sinf(high), 0}) * far_;
    v.eye.y = std::max(v.eye.y, p.y + .30f);
    for (float q : {-2.6f, 2.6f}) R.light(p + vec3{q, 4.6f, 0}, vec3{1.5f, 1.5f, 1.45f} * .4f, 9);
    cars.draw(s, v);
    static Mesh none;
    none.clear();
    R.dyn.upload(none, true);
    R.render(v, p + vec3{0, .8f, 0}, fb, pw, ph);
    gEnv = env, gTime = clock;
  }
};
static CustomShop customShop;
