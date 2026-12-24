// ============================================================================
//  STEERING WHEELS
//     Pedals, shifters and buttons mean what the player has told the game on
//     the page STEERING WHEEL (front.h). Kept beside the saved game in a file
//     of its own, one part for each wheel, since it belongs to the desk and
//     not to the story. Also what the motor of the wheel is told to do.
// ============================================================================

struct Rims {
  enum Fn {
    RF_STEER, RF_GAS, RF_BRAKE, RF_CLUTCH, RF_HAND,                                                                      // axes; the handbrake may be a button
    RF_UP, RF_DOWN, RF_R, RF_1, RF_2, RF_3, RF_4, RF_5, RF_6, RF_7,                                                           // gears
    RF_OK, RF_BACK, RF_ENTER, RF_HORN, RF_CAM, RF_LOOK, RF_MAP, RF_PAUSE, RF_LEFT, RF_RIGHT, RF_RADIO, RF_RESET, RF_N  // buttons
  };
  static const char *word(int f) {  // in the file
    static const char *W[RF_N] = {"steer", "gas", "brake", "clutch", "hand", "up", "down", "r", "1", "2", "3", "4", "5", "6", "7", "ok", "back", "enter", "horn", "camera", "look", "map", "pause", "left", "right", "radio", "reset"};
    return W[f];
  }
  struct Bind {
    std::string dev;
    int kind = 0, at = 0;               // 1 axis, 2 button
    float from = 0, mid = 0, to = 0;    // steering: all the way left, straight, all the way right. Pedals: let go, -, pressed
    explicit operator bool() const { return kind; }
  };
  struct Setup {
    std::string dev;  // of the wheel itself
    Bind b[RF_N];
    int turns = 900, lock = 900, dead = 0, slack = 3, curve[3] = {}, force = 60, sign = 0;  // degrees from end to end, and at which the car's wheels are; percent; sign: which way the motor pulls, 0 not tried yet
    int clutch = 0, stall = 0;
    bool guess = false;  // guess: from the list below, not from the player
  };
  std::deque<Setup> all;  // cur points into it
  Setup *cur = nullptr;
  bool on = false, shake = true;  // on: driven with last. shake: pads may
  std::string said;
  float saidT = 0;
  std::string file;
  PlatRim dev[6];
  int n = 0;

  // ---- file ----
  void open(const std::string &dir) {
    file = dir.empty() ? "" : dir + "/controllers.txt";
    all.clear(), cur = nullptr;
    FILE *f = file.empty() ? nullptr : fopen(file.c_str(), "r");
    char l[256], w[40], d[40], k[16];
    while (f && fgets(l, sizeof l, f)) {
      int v = 0, at = 0;
      float a = 0, b = 0, c = 0;
      if (sscanf(l, "vibration %d", &v) == 1) shake = v;
      if (sscanf(l, "wheel %39s", d) == 1 && all.size() < 20) all.emplace_back(), all.back().dev = d;
      if (all.empty()) continue;
      Setup &s = all.back();
      if (const int got = sscanf(l, " %39s %39s %15s %d %f %f %f", w, d, k, &at, &a, &b, &c); got >= 4 && at >= 0 && at < PlatRim::BUTTONS) {
        const int kind = !strcmp(k, "axis") && at < PlatRim::AXES ? 1 : !strcmp(k, "button") ? 2 : 0;
        for (int i = 0; kind && i < RF_N; i++)
          if (!strcmp(w, word(i))) s.b[i] = {d, kind, at, clampf(a, -1, 1), clampf(b, -1, 1), clampf(c, -1, 1)};
      }
      if (sscanf(l, " %39s %d", w, &v) == 2)
        for (auto &q : numbers(s))
          if (!strcmp(w, q.w)) *q.v = std::max(q.lo, std::min(q.hi, v));
    }
    if (f) fclose(f);
  }
  void save() {
    if (file.empty()) return;
    const std::string part = file + ".part";
    FILE *f = fopen(part.c_str(), "w");
    if (!f) return;
    fprintf(f, "FOREST CITY CONTROLLERS 1\nvibration %d\n", shake);
    for (Setup &s : all) {
      if (s.guess || s.dev.empty()) continue;
      fprintf(f, "wheel %s\n", s.dev.c_str());
      for (int i = 0; i < RF_N; i++)
        if (const Bind &b = s.b[i]) fprintf(f, "  %s %s %s %d %.4f %.4f %.4f\n", word(i), b.dev.c_str(), b.kind == 1 ? "axis" : "button", b.at, b.from, b.mid, b.to);
      for (auto &q : numbers(s)) fprintf(f, "  %s %d\n", q.w, *q.v);
    }
    const bool ok = !ferror(f);
    if (!fclose(f) && ok) rename(part.c_str(), file.c_str());
  }
  struct Number {
    const char *w;
    int *v, lo, hi;
  };
  static std::vector<Number> numbers(Setup &s) {
    return {{"turns", &s.turns, 180, 2520}, {"lock", &s.lock, 90, 2520}, {"dead", &s.dead, 0, 20}, {"slack", &s.slack, 0, 30}, {"gascurve", s.curve, 0, 3}, {"brakecurve", s.curve + 1, 0, 3},
            {"clutchcurve", s.curve + 2, 0, 3}, {"force", &s.force, 0, 100}, {"sign", &s.sign, -1, 1}, {"needclutch", &s.clutch, 0, 1}, {"stall", &s.stall, 0, 1}};
  }

  // ---- what is plugged in ----
  const PlatRim *find(const std::string &k) const {
    for (int i = 0; i < n; i++)
      if (k == dev[i].key) return dev + i;
    return nullptr;
  }
  void tell(const std::string &s) { said = s, saidT = 6; }
  // Pedals of wheels whose axes are known, so that they drive before anything is set up. Numbers are evdev's: 0 X, 1 Y, 2 Z, 5 RZ, 6 THROTTLE.
  static bool guess(const PlatRim &d, Setup &s) {
    static const struct {
      const char *key;
      int gas, brake, clutch;
    } K[] = {{"046d:c24f", 2, 5, 1}, {"046d:c266", 2, 5, 1}, {"046d:c299", 2, 5, 1}, {"046d:c29b", 2, 5, 1}, {"046d:c262", 1, 2, 5}, {"046d:c26e", 1, 2, 5}, {"046d:c29a", 1, 2, 5}, {"046d:c298", 1, 2, 5},
             {"044f:b677", 5, 1, 6}, {"044f:b67f", 5, 1, 6}, {"044f:b696", 5, 1, 6}};
    s.dev = d.key, s.guess = true;
    for (auto &q : K) {
      if (strcmp(q.key, d.key)) continue;
      s.b[RF_STEER] = {d.key, 1, 0, -1, 0, 1};
      s.b[RF_GAS] = {d.key, 1, q.gas, 1, 0, -1}, s.b[RF_BRAKE] = {d.key, 1, q.brake, 1, 0, -1};
      if (d.has >> q.clutch & 1) s.b[RF_CLUTCH] = {d.key, 1, q.clutch, 1, 0, -1};
      return true;
    }
    return false;
  }
  Setup &setup() {  // the one the page works on
    if (cur) return *cur;
    all.emplace_back();
    all.back().dev = n ? dev[0].key : "";
    return *(cur = &all.back());
  }
  float raw(const Bind &b, float none) const {
    const PlatRim *d = b.kind ? find(b.dev) : nullptr;
    if (!d) return none;
    if (b.kind == 2) return d->on(b.at) ? 1.f : 0;
    return d->axis[b.at];
  }
  // A pedal says nothing true until it has moved once: some wheels report the middle until then.
  bool awake(const Bind &b) const {
    for (int i = 0; i < n; i++)
      if (b.dev == dev[i].key) return moved[i] >> b.at & 1;
    return false;
  }
  float pedal(int f) const {
    if (!cur || !cur->b[f]) return 0;
    const Bind &b = cur->b[f];
    if (b.kind == 2) return raw(b, 0);
    if (!awake(b) || fabsf(b.to - b.from) < .05f) return 0;
    const float z = cur->slack * .01f, x = sat(((raw(b, b.from) - b.from) / (b.to - b.from) - z) / (.98f - z));
    static const float P[] = {1, 1.5f, 2.2f, .65f};
    return f <= RF_CLUTCH ? powf(x, P[cur->curve[f - RF_GAS]]) : x;
  }
  float turn() const {  // -1..1 between the ends of the wheel's own way
    if (!cur || !cur->b[RF_STEER]) return 0;
    const Bind &b = cur->b[RF_STEER];
    const float v = raw(b, b.mid) - b.mid, l = b.from - b.mid, r = b.to - b.mid;
    return clampf(fabsf(l) < .02f || fabsf(r) < .02f ? 0 : v * r > 0 ? v / r : -(v / l), -1, 1);
  }
  float steer() const {
    if (!cur) return 0;
    const float x = turn(), z = cur->dead * .01f, y = sgn(x) * std::max(0.f, fabsf(x) - z) / (1 - z);
    return clampf(y * cur->turns / std::max(1, cur->lock), -1, 1);
  }
  bool down(int f) const { return cur && cur->b[f].kind == 2 && raw(cur->b[f], 0) > .5f; }
  bool hit(int f) const {
    if (!cur || cur->b[f].kind != 2) return false;
    const PlatRim *d = find(cur->b[f].dev);
    return d && d->pressed(cur->b[f].at);
  }
  void startOver() {
    if (!cur) return;
    const std::string d = cur->dev;
    const PlatRim *q = find(d);
    *cur = Setup(), cur->dev = d;
    if (Setup s; q && guess(*q, s)) *cur = s;
    save();
  }
  // As the mouse or the keys of the page set it
  void changed() {
    if (cur) cur->guess = false;
    save();
  }
  bool lever() const {
    for (int f = RF_R; cur && f <= RF_7; f++)
      if (cur->b[f] && find(cur->b[f].dev)) return true;
    return false;
  }

  // One picture's worth, after the pads. Returns true when something was touched.
  bool step(Input &in, bool *want, float dt, const Pads::Where &w, bool here, bool *lost, int veh) {
    saidT = std::max(0.f, saidT - dt);
    const std::string was = cur ? cur->dev : "";
    n = platRims(dev, 6);
    bool still = false, news = false;
    for (int i = 0; i < n; i++) {
      if (dev[i].id != ids[i]) ids[i] = dev[i].id, moved[i] = 0, memcpy(first[i], dev[i].axis, sizeof first[i]), news = true;
      for (int a = 0; a < PlatRim::AXES; a++)
        if (dev[i].has >> a & 1 && fabsf(dev[i].axis[a] - first[i][a]) > .02f) moved[i] |= 1ull << a;
      still |= was == dev[i].key;
    }
    for (int i = n; i < 6; i++) ids[i] = 0;
    if (news || (cur && !still && n) || (cur && !n && on)) {
      if (cur && !still && on) tell("The steering wheel is gone"), *lost = true;
      on = on && still;
      cur = nullptr;
      for (int i = 0; i < n && !cur; i++)
        for (Setup &s : all)
          if (s.dev == dev[i].key) cur = &s;
      for (int i = 0; i < n && !cur; i++)
        if (Setup s; guess(dev[i], s)) all.push_back(s), cur = &all.back();
      if (cur && news) {
        const PlatRim *d = find(cur->dev);
        tell(std::string(d ? d->name : "The steering wheel") + (cur->guess ? " is ready. Options, Steering wheel sets up the rest" : " is ready"));
      } else if (!cur && news)
        tell(std::string(dev[0].name) + " can be set up under Options, Steering wheel");
      markTurn = turn();
    }
    if (listen >= 0 && !cur) tryLast = false, stopHearing();  // the wheel went while it was asked about
    if (listen >= 0 && news) {  // another place in the list for each: what was measured belongs to somebody else
      std::vector<int> rest{listen};
      rest.insert(rest.end(), then.begin(), then.end());
      hearFor(rest);
    }
    if (listen >= 0) return hear(dt), true;
    if (!cur) return false;
    bool touched = pedal(RF_GAS) > .15f || pedal(RF_BRAKE) > .15f || pedal(RF_CLUTCH) > .3f;
    for (int f = RF_UP; f < RF_N; f++) touched |= hit(f);
    for (int i = 0; i < n; i++)
      for (uint32_t q : dev[i].hit) touched |= q != 0;
    if (fabsf(turn() - markTurn) > .015f) touched = true, markTurn = turn();
    if (!here) return on = false;
    if (touched) on = true, pads.on = false;
    if (!on) return false;
    const int c = w.ctx;
    const bool rides = c >= Pads::BMX && c <= Pads::FLY, car = c == Pads::CAR || c == Pads::TANK;
    if (veh != inVeh) inVeh = veh, seq = 1;
    in.still();
    if (rides) {
      in.rim = true;
      in.steer = car ? steer() : clampf(steer() * 2.5f, -1, 1);  // handlebars do not go round and round
      in.gas = pedal(RF_GAS), in.brake = pedal(RF_BRAKE), in.clutch = pedal(RF_CLUTCH), in.hand = pedal(RF_HAND);
    }
    const bool manual = car && sim.on && sim.manual, both = cur->b[RF_UP] && cur->b[RF_DOWN], has = lever();
    for (int f = RF_R; f <= RF_7; f++)
      if (hit(f)) byLever = true;
    if (both && (hit(RF_UP) || hit(RF_DOWN))) byLever = false;
    const bool stick = manual && has && (byLever || !both), step_ = manual && both && !stick;
    if (sim.refused) seq = sim.engaged;
    if (step_ && (hit(RF_UP) || hit(RF_DOWN))) {
      const int d = (hit(RF_UP) ? 1 : 0) - (hit(RF_DOWN) ? 1 : 0);
      seq += d;
      if (!seq) seq = d;  // past neutral
      seq = std::max(-1, std::min(sim.gears, seq));
    }
    in.gear = stick ? 0 : step_ ? seq : Input::NO_LEVER;
    sim.paddles = step_;
    if (!step_) seq = std::max(1, stick ? sim.engaged : 1);
    for (int f = RF_R; stick && f <= RF_7; f++)
      if (down(f)) in.gear = f == RF_R ? -1 : f - RF_1 + 1;
    sim.needClutch = cur->clutch && stick && find(cur->b[RF_CLUTCH].dev);
    sim.canStall = cur->stall && stick && find(cur->b[RF_CLUTCH].dev);
    // In a menu a button counts when it goes down, not while it is held: it may just have been given its meaning. And what is held on leaving a menu is not meant for the street.
    const bool menu = c >= Pads::MENU;
    auto put = [&](int f, int k) {
      if (hit(f) || (down(f) && !menu && !stale[f])) want[k] = true;
    };
    for (int f = 0; f < RF_N; f++) stale[f] = down(f) && (menu || stale[f]);
    if (c >= Pads::MENU) {
      put(RF_OK, K_OK), put(RF_BACK, K_PAUSE), put(RF_PAUSE, K_PAUSE);
      for (int i = 0; i < n; i++)
        for (int k = 0; k < 4; k++)
          if (dev[i].pressed(PlatRim::HAT + k)) want[K_UP + k] = true;
      if (c == Pads::CHART) put(RF_MAP, K_METHOD);
      return touched;
    }
    put(RF_OK, rides ? K_ACT : K_OK), put(RF_ENTER, K_ENTER), put(RF_HORN, K_HORN), put(RF_CAM, K_CAM), put(RF_LOOK, K_V), put(RF_PAUSE, K_PAUSE), put(RF_RADIO, K_MUSIC), put(RF_RESET, K_RESET);
    if (hit(RF_MAP)) want[K_METHOD] = true;
    if (car) put(RF_LEFT, K_FIRE), put(RF_RIGHT, K_AIM);
    return touched;
  }
  void keys(int k) {  // a key was pressed: the ones that drive take over, a horn on the keyboard does not
    if (k == K_UP || k == K_DOWN || k == K_LEFT || k == K_RIGHT || k == K_OLLIE) on = false;
  }

  // ---- finding out which is which ----
  int listen = -1;          // what the player is asked for
  std::vector<int> then;    // and after it
  bool tryLast = false;     // and then the motor
  std::string ask() const {
    static const char *G[] = {"reverse", "first", "second", "third", "fourth", "fifth", "sixth", "seventh"};
    if (listen == RF_STEER) return phase == 0 ? "Turn the wheel all the way to the left" : phase == 1 ? "Now all the way to the right" : "And straight again";
    if (listen <= RF_HAND) return std::string(listen == RF_GAS ? "Press the gas" : listen == RF_BRAKE ? "Press the brake" : listen == RF_CLUTCH ? "Press the clutch" : "Pull the handbrake, or press a button for it") + (listen == RF_HAND ? "" : " all the way") + " and let go";
    if (listen == RF_UP) return "Press the paddle or button for a gear up";
    if (listen == RF_DOWN) return "Press the paddle or button for a gear down";
    if (listen <= RF_7) return std::string("Put the lever into ") + G[listen - RF_R] + " and leave it there";
    static const char *B[] = {"to select", "to go back", "to get in and out", "for the horn", "for the camera", "to look back", "for the map", "for pause", "to signal left", "to signal right", "for the radio", "to put the car back on its wheels"};
    return std::string("Press the button ") + B[listen - RF_OK];
  }
  void hearFor(std::vector<int> what) {
    if (what.empty()) {
      stopHearing();
      if (tryLast && motor()) tryForce();
      tryLast = false;
      return;
    }
    setup();
    listen = what[0], what.erase(what.begin()), then = what;
    phase = 0, heardT = 0, quietT = 0, pickD = pickA = -1;
    for (int i = 0; i < n; i++) memcpy(lo[i], dev[i].axis, sizeof lo[i]), memcpy(hi[i], dev[i].axis, sizeof hi[i]), memcpy(base[i], dev[i].axis, sizeof base[i]), memcpy(last[i], dev[i].axis, sizeof last[i]);
  }
  void stopHearing() {
    listen = -1, pickD = pickA = -1, then.clear(), markTurn = turn();
    save();
  }
  void skip() {  // there is none
    if (listen < 0) return;
    if (listen != RF_STEER) cur->b[listen] = Bind();
    hearFor(std::vector<int>(then));
  }
  void got(const Bind &b) {
    if (listen == RF_STEER && b.dev != cur->dev) {  // another wheel, with settings of its own. What was set for pedals alone goes over to it
      const bool alone = !cur->b[RF_STEER];
      Setup *was = cur, next = alone ? *cur : Setup();
      cur = nullptr;
      for (Setup &o : all)
        if (o.dev == b.dev) cur = &o;
      if (!cur) next.dev = b.dev, all.push_back(next), cur = &all.back();
      if (alone) was->dev.clear();
    }
    Setup &s = *cur;
    if (listen == RF_STEER) s.sign = 0;
    if (b.kind == 2)  // one button, one meaning; but a lever that stands in a gear may not be taken for a new press
      for (Bind &q : s.b)
        if (q.kind == 2 && q.at == b.at && q.dev == b.dev) q = Bind();
    s.b[listen] = b;
    if (listen >= RF_R && listen <= RF_7) sim.manual = true;
    s.guess = false;
    snd.play(SX_CLICK, .5f, 0, 1.6f);
    hearFor(std::vector<int>(then));
  }
  void hear(float dt) {
    heardT += dt;
    if (heardT < .25f) return;  // the button that chose this row is on its way up
    if (listen >= RF_HAND)
      for (int i = 0; i < n; i++)
        for (int b = 0; b < PlatRim::BUTTONS; b++)
          if (dev[i].pressed(b)) return got({dev[i].key, 2, b, 0, 0, 1});
    if (listen > RF_HAND) return;
    int d = -1, a = -1;
    float most = listen == RF_STEER ? .12f : .35f;
    for (int i = 0; i < n; i++)
      for (int k = 0; k < PlatRim::AXES; k++) {
        if (!(dev[i].has >> k & 1)) continue;
        const Bind &st = cur->b[RF_STEER];
        if (listen != RF_STEER && st.kind == 1 && st.at == k && st.dev == dev[i].key) continue;
        const float v = dev[i].axis[k];
        if (fabsf(v - last[i][k]) > .5f && fabsf(last[i][k]) < .02f && last[i][k] == first[i][k] && lo[i][k] == hi[i][k]) lo[i][k] = hi[i][k] = base[i][k] = v;  // woke up with a jump, see awake()
        if (i == pickD && k == pickA && fabsf(v - quietV) > .01f) quietV = v, quietT = 0;  // by the way gone, not by the picture: he may turn slowly
        last[i][k] = v, lo[i][k] = std::min(lo[i][k], v), hi[i][k] = std::max(hi[i][k], v);
        if (hi[i][k] - lo[i][k] > most) most = hi[i][k] - lo[i][k], d = i, a = k;
      }
    if (d != pickD || a != pickA) pickD = d, pickA = a, quietT = 0, quietV = d < 0 ? 0 : dev[d].axis[a];
    if (d < 0) return;
    quietT += dt;
    const float v = dev[d].axis[a], m = base[d][a];
    if (listen == RF_STEER) {
      const bool down_ = m - lo[d][a] > .05f, up_ = hi[d][a] - m > .05f;
      if (phase == 0 && (down_ || up_)) leftIsLow = m - lo[d][a] > hi[d][a] - m, phase = 1;
      if (phase == 1 && (leftIsLow ? hi[d][a] - m : m - lo[d][a]) > .6f * (leftIsLow ? m - lo[d][a] : hi[d][a] - m)) phase = 2;
      if (phase == 2 && quietT > .9f && fabsf(v - (lo[d][a] + hi[d][a]) * .5f) < .08f * (hi[d][a] - lo[d][a])) got({dev[d].key, 1, a, leftIsLow ? lo[d][a] : hi[d][a], v, leftIsLow ? hi[d][a] : lo[d][a]});
      return;
    }
    const float span = hi[d][a] - lo[d][a];
    const bool low = v - lo[d][a] < .1f * span, high = hi[d][a] - v < .1f * span, home = fabsf(v - m) < .15f * span;
    if (quietT > .4f && home && (low || high)) got({dev[d].key, 1, a, v, 0, low ? hi[d][a] : lo[d][a]});
  }

  // ---- force ----
  // Trying the motor: a gentle pull to one side, and which way the wheel went. Until that is known nothing else pulls, since a spring the wrong way round tears
  // the wheel to its end instead of holding it.
  float tryT = -1, tryAll = 0, tryFrom = 0;
  std::string tryNote;
  const PlatRim *motor() const {
    const PlatRim *d = cur ? find(cur->dev) : nullptr;
    return d && d->force ? d : nullptr;
  }
  void tryForce() {
    if (!motor()) return void(tryNote = "This wheel has no motor the game can reach");
    tryT = tryAll = 0, tryFrom = turn(), tryNote = "Take your hands off the wheel";
  }
  bool trying(float dt) {
    if (tryT < 0) return false;
    const PlatRim *d = motor();
    if (!d) return tryT = -1, false;
    tryT += dt, tryAll += dt;
    const float x = turn() - tryFrom;
    if (tryT < 1.2f) {  // the wheel has to lie still by itself first. The breath of a force switches the wheel's own spring off
      if (fabsf(x) > .003f) tryFrom = turn(), tryT = std::min(tryT, .4f);
      if (tryAll > 9) tryT = -1, tryNote = "The wheel does not lie still. Let go of it and try again";
      platForce(d->id, tryT < 0 ? 0 : .003f, 0);
      return true;
    }
    if (fabsf(x) > .02f) {
      cur->sign = x > 0 ? 1 : -1, cur->guess = false, tryT = -1, tryNote = "The wheel pulls. Set how strong under Force";
      platForce(d->id, 0, 0);
      save();
      return true;
    }
    if (tryT > 2.8f) {
      tryT = -1, tryNote = "The wheel did not move. Is its power supply plugged in?";
      platForce(d->id, 0, 0);
      return true;
    }
    platForce(d->id, .28f * sat((tryT - 1.2f) / 1.2f), 0);  // slowly more, no further than needed
    return true;
  }
  // pull: what the front wheels do to the hands, about -1..1, positive to the right. live: he is driving. Comes in over a second and a half and goes at once.
  void force(float pull, float damp, bool live, float dt) {
    if (trying(dt)) return;
    const float at = turn();
    spin = lerp(spin, (at - spinAt) / std::max(dt, .004f), .7f), spinAt = at;
    pull -= clampf(spin * damp * 2, -.8f, .8f);  // few wheels can brake by themselves, and a spring that nothing brakes swings
    const PlatRim *d = motor();
    live = live && on && d && cur->sign && cur->force > 0;
    gain = live ? std::min(1.f, gain + dt / 1.5f) : std::max(0.f, gain - dt / .12f);
    if (!d || !cur->sign || gain <= 0) {
      if (d && out != 0) platForce(d->id, 0, 0);
      out = 0;
      return;
    }
    const float to = live ? clampf(pull, -1, 1) * cur->force * .01f : 0;
    out += clampf(to - out, -40 * dt, 40 * dt);
    platForce(d->id, out * gain * cur->sign, damp * cur->force * .01f * gain);
  }
  float out = 0, gain = 0, spin = 0, spinAt = 0;  // spin: ways from the middle to the end a second

 private:
  int ids[6] = {}, inVeh = -1, seq = 1, phase = 0, pickD = -1, pickA = -1;
  uint64_t moved[6] = {};
  float first[6][PlatRim::AXES] = {}, lo[6][PlatRim::AXES] = {}, hi[6][PlatRim::AXES] = {}, base[6][PlatRim::AXES] = {}, last[6][PlatRim::AXES] = {};
  float markTurn = 0, heardT = 0, quietT = 0, quietV = 0;
  bool leftIsLow = true, byLever = true, stale[RF_N] = {};
};
static Rims rims;
