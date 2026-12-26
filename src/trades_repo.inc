  // ==== repossession, a rank of towing ====
  // As the trade works in Ontario (ontario.ca, rules for bailiffs): no force, no lock opened; whoever says no, or says go, is left in peace at once;
  // past two thirds of the price a judge has to say so. Nobody who owes is the joke here.
  enum { ASKS = 1, PAID, TAIL, DOG, LATE, TWISTS };
  enum { SEEK, TAKE, PUTBACK, LEAVE };  // st
  static constexpr bool REPO = true;  // is it offered at all?
  struct Paper {
    bool on = false;
    int twist = 0, wrong = 0, where = 0;
    std::string plate, what;
    struct Place {
      vec3 at, dir;
      std::string says;
      bool looked = false;
    } place[3];
    vec3 door;
    vec3 col;
    Missions::Slot other[2], tail;
    std::string fake[2];
    bool asked = false, came = false, barked = false, lit = false, warned = false, said = false, waits = false, blamed = false;
    float hull = 0, hour = 0, seen = 0, most = 0, lookT = 0, t = 0, waitT = 0, tailT = 0;
    std::string hitch;  // what the last choice was about
  } paper;
  static const char *paint(int i, vec3 *col) {
    static const struct { const char *n; unsigned c; } P[] = {{"black", 0x1a1b1d}, {"white", 0xe6e6e2}, {"silver", 0xa9adb2}, {"dark blue", 0x1c2f5c}, {"red", 0x8e1f22}, {"green", 0x27452f}};
    *col = rgb(P[i % 6].c);
    return P[i % 6].n;
  }
  bool wanted(const Vehicle &c) const {
    if (!paper.on) return false;
    for (auto &q : {called, paper.other[0], paper.other[1]})
      if (q.i == c.id && q.gen == c.gen) return true;
    return false;
  }
  std::string plateOf(const Vehicle &c) const {
    for (int k = 0; k < 2; k++)
      if (paper.other[k].i == c.id && paper.other[k].gen == c.gen) return paper.fake[k];
    return paper.plate;
  }
  // Open asphalt near g where a car may stand with room before it.
  static bool lotBy(vec2 g, vec2 &to, float &yaw) {
    static std::map<std::pair<int, int>, vec3> known;
    const std::pair<int, int> id{(int)g.x, (int)g.y};
    if (!known.count(id)) {
      vec3 b{0, 0, 9};
      float best = 1e9f;
      for (float x = -56; x <= 56; x += 4)
        for (float z = -56; z <= 56; z += 4) {
          const vec2 p = g + vec2{x, z};
          const float d = len(p - g);
          if (d < 12 || d >= best) continue;
          for (int q = 0; q < 8; q++) {
            const vec2 f{cosf(q * PI / 4), sinf(q * PI / 4)}, s{-f.y, f.x};
            bool ok = true;
            for (float a = -4; ok && a <= 20; a += 3)
              for (float c = -3; ok && c <= 3; c += 3) {
                const vec2 e = p + f * a + s * c;
                const TownClass k = gTown.at(e.x, e.y);
                ok = k == TC_PAVED || k == TC_APRON || (a > 8 && k == TC_ROAD);
                if (ok) Kit::housesNear(e, 20, [&](const TownHouse &h) { ok &= Kit::houseOff(h, e) > 1.5f; });
              }
            if (ok) {
              best = d, b = {p.x, p.y, q * PI / 4};
              break;
            }
          }
        }
      known[id] = b;
    }
    const vec3 b = known[id];
    to = {b.x, b.y}, yaw = b.z;
    return b.z < 8;
  }
  bool repoCall(Call &q) {  // from a car at the kerb of a side street: that is home. Where he works and where he shops are near
    const float w = rank(TOW) >= 3 ? 1.6f : 1;
    q.kind = rank(TOW) >= 3 && r.chance(.6f) ? (int)VK_MUSCLE : std::array<int, 5>{VK_SALOON, VK_HATCH, VK_CROSS, VK_PICKUP, VK_COMPACT}[r.i(5)];
    float bd[2] = {4500, 4500};
    vec2 at[2];
    float yaw[2] = {0, 0};
    std::string name[2];
    for (auto &j : Work::jobs()) {
      const int k = !strcmp(j.what, "warehouse") || !strcmp(j.what, "factory") || !strcmp(j.what, "office") ? 0 : !strcmp(j.what, "supermarket") || !strcmp(j.what, "coffee shop") ? 1 : -1;
      const float d = k < 0 ? 1e9f : len(j.at - vec2{q.at.x, q.at.z});
      vec2 to;
      float y;
      if (k >= 0 && d < bd[k] && lotBy(j.at, to, y)) bd[k] = d, at[k] = to, yaw[k] = y, name[k] = j.what;
    }
    if (bd[0] > 4400 || bd[1] > 4400) return false;
    paperNext = Paper();
    Paper &p = paperNext;
    p.place[0] = {q.at, q.dir, "at home on " + q.street, false};
    p.place[1] = {ground(at[0]), yawDir(yaw[0]), "at work: the " + name[0], false};
    p.place[2] = {ground(at[1]), yawDir(yaw[1]), "behind the " + name[1], false};
    const float h = p.hour = gEnv.hour;
    p.where = h >= 21.5f || h < 7 ? 0 : h >= 8 && h < 17 ? (r.chance(.8f) ? 1 : 2) : r.chance(.55f) ? 2 : 0;
    p.what = paint(r.i(6), &p.col), p.what += std::string(" ") + VEH[q.kind].name;
    const char *L = "BCDFGHJKLMNPRSTVWXYZ";
    for (int k = 0; k < 4; k++) p.plate += L[r.i(20)];
    p.plate[0] = 'C', p.plate += fmt(" %d%d%d", 1 + r.i(4), 5 + r.i(4), r.i(4));
    p.fake[0] = p.fake[1] = p.plate;
    std::swap(p.fake[0][5], p.fake[0][6]), p.fake[1][3] = p.plate[3] == 'K' ? 'X' : 'K';
    do p.twist = r.i(TWISTS);
    while (p.twist == TAIL);  // not given out yet: nobody has seen it through to its end
    p.on = true;
    q.repo = true, q.shop = -1;
    q.way = 1.35f * len(at[0] - goes(q));
    q.pay = lroundf(((q.near_ * 1.35f + q.way) / 9 + 260) / 60 * 46 * 1.35f * w * (1 + .08f * rank(TOW)) / 5) * 5;
    return true;
  }
  Paper paperNext;
  void takeRepo() {
    paper = paperNext;
    const auto &P = paper.place[paper.where];
    call.at = P.at, call.dir = P.dir;
    float way = 0;
    for (auto &q : paper.place) way = std::max(way, len(flat(q.at - hero.p)));
    clock = whole = 480 + way * 1.35f / 6 * 1.6f;  // he may have to look in more than one of them
    paper.door = P.at + vec3{-P.dir.z, 0, P.dir.x} * 9.f;
    float bd = 45;
    Kit::housesNear({P.at.x, P.at.z}, 45, [&](const TownHouse &h) {
      for (size_t i = 0; i < h.p.size(); i++) {
        const vec2 a = h.p[i], b = h.p[(i + 1) % h.p.size()], m = (a + b) * .5f;
        if (const float d = len(m - vec2{P.at.x, P.at.z}); d < bd && len(b - a) > 3) bd = d, paper.door = ground(m + norm(vec2{P.at.x, P.at.z} - m) * 1.2f);
      }
    });
    gDash.talk("TOW DESK", "A " + paper.what + ", plate " + paper.plate + ". Nights " + paper.place[0].says + ", days " + paper.place[1].says + ", else " + paper.place[2].says + ". Be quiet, be quick, be polite. If they say no, you go.");
  }
  void notice(float d) {
    if (paper.came) return;
    const float h = gEnv.hour, eyes = paper.where ? .75f : h > 22 || h < 6 ? .8f : h > 17 ? 1.2f : 1;
    paper.seen = clampf(paper.seen + (d > 0 ? d * eyes : d), 0, 1), paper.most = std::max(paper.most, paper.seen);
  }
  // Nobody pulls at a car somebody holds on to: the deck lets go of it by itself.
  void undo() {
    if (stage == BED_WINCH) stage = BED_OFF, bedT = 0;
    else if (stage == BED_BACK) stage = BED_TIP, bedT = 0;
    else if (stage == BED_DOWN || stage == BED_HOOK) stage = BED_HOME, cargo = Missions::Slot();
  }
  void choose(const char *title, const char *a, const char *b, const char *about) {
    paper.hitch = about;
    gigs.row.clear();
    gigs.row.push_back({Gigs::TRADE + 30, a, nullptr}), gigs.row.push_back({Gigs::TRADE + 31, b, nullptr});
    gigs.title = title, gigs.at = 0, gigs.pageT = -6;
    snd.play(SX_CLICK, .5f, 0, 1.4f);
  }
  void leaves(const std::string &word, long sum, float good) {
    drop();
    missions.quit("");
    missions.restT = .5f;
    if (good > 0) karma.add(good, "Decent about it");
    if (sum) places.pay(sum, word.c_str());
  }
  void chosen(int k) {
    if (as != TOW || !paper.on) return;
    CastMember &a = missions.act[0];
    if (paper.hitch == "day") {
      if (k) return gDash.talk("OWNER", "Then I will not stop you. I had to ask."), void(paper.came = true);
      if (a.on) a.walk(paper.door, 1.5f, true);
      gDash.talk("TOW DESK", "Fine by me. The ones who ask are the ones who come. You get the trip and half the fee.");
      leaves("the owner brings it in", std::max(60L, call.pay / 2 / 5 * 5), 4);
    } else if (paper.hitch == "tools") {
      if (k) return void(a.on ? a.walk(paper.door, 1.4f, true) : (void)0);
      paper.waits = true, paper.waitT = 0;
      if (const Vehicle *t = of(bed)) a.walk(t->at({-3, 0, 2.6f}), 1.8f);
    } else if (paper.hitch == "guitar") {
      if (!k) karma.add(3, "Gave the guitar back"), gDash.talk("DRIVER", "Thank you. It is not worth anything. It was my father's.");
      else gDash.talk("DRIVER", "Nine o'clock. All right. I will sleep in the car. This one, I mean.");
      paper.said = true;
    }
  }
  void repoJob(float dt) {
    Vehicle *truck = of(bed), *c = of(called), *mine = wrecker();
    CastMember &a = missions.act[0], &b = missions.act[1];
    clock -= dt, sayT = std::max(0.f, sayT - dt), knockT = std::max(0.f, knockT - dt), paper.t += dt;
    if (giveUp("SHEET HANDED BACK", "Somebody else gets it", st ? .3f : .7f, dt)) return;
    if (!gigs.row.empty()) {
      gigs.page(dt);
      if (as != TOW || !paper.on) return;
    }
    if (!c && called.i >= 0) return failed("CAR LOST", "It is gone, and it was your sheet", 0);
    if (c && c->wrecked) return failed("CAR LOST", "Now nobody has a car", 0);
    if (clock < 0 && st == SEEK && stage == BED_UP) return failed("TOO LATE", "The sheet goes to the next one", .4f);
    if (hero.veh != (truck ? truck->id : -2) && !(stage >= BED_DOWN && stage <= BED_BACK) && !(hero.mode == PM_FOOT && truck && len(truck->p - hero.p) < 45)) {
      if (!truckLost(wrecker(), dt, [](const Vehicle &q) { return tows(q.kind, q.col); })) return;
    } else
      away = 0;
    const auto &P = paper.place[paper.where];
    const vec3 side{-P.dir.z, 0, P.dir.x};
    if (!c)
      if (const int i = put(call.kind, call.at, atan2f(call.dir.z, call.dir.x), paper.col); i >= 0) c = &cars.v[i], called = {i, c->gen}, c->locked = true, hp0 = c->health;
    for (int k = 0; k < 2; k++)  // the same car twice in a street: it happens
      if (c && paper.other[k].i < 0) {
        const vec3 q = paper.where ? P.at + side * (k ? -3.1f : 6.2f) : P.at + P.dir * (k ? 30.f : -24.f);
        const TownClass g = gTown.at(q.x, q.z);
        if (paper.where ? g != TC_PAVED && g != TC_APRON : g != TC_ROAD) {
          paper.other[k] = {0, 0};  // no room for one
          continue;
        }
        if (const int i = put(call.kind, ground({q.x, q.z}), atan2f(P.dir.z, P.dir.x), paper.col); i >= 0) paper.other[k] = {i, cars.v[i].gen}, cars.v[i].locked = true;
      }
    const vec3 me = truck ? truck->p : hero.p;
    const float near_ = c && cargo.i != called.i ? len(flat(c->p - me)) : len(flat(P.at - me));
    // ---- who hears it ----
    if (st == SEEK || st == TAKE) {
      const bool works = stage == BED_DOWN || stage == BED_WINCH || stage == BED_BACK || stage == BED_TIP || stage == BED_OFF;
      if (near_ < 45) {
        if (works) notice(.034f * dt);
        else if (stage != BED_FULL) notice(.0025f * dt);
        if (truck && len(truck->v) > 9) notice(.03f * dt);
        if (mine && mine->lights & VL_HORN) notice(.35f * dt);
        if (truck && truck->hitT < dt * 1.5f && truck->hitV > .8f && knockT <= 0) notice(.07f), knockT = 1;
      } else
        notice(-.02f * dt);
      if (paper.twist == DOG && near_ < 45 && paper.seen > .22f && !paper.barked) {
        paper.barked = true, notice(.16f), noiseAt(SX_BARK, paper.door, .8f, 1);
        gDash.talk("A DOG", "Woof. Woof woof. Somebody asks it to be quiet. It is not.");
      }
      if (paper.barked && !paper.came && near_ < 60 && fmodf(paper.t, 3.7f) < dt) noiseAt(SX_BARK, paper.door, .6f, .95f);
      if (paper.seen > .6f && !paper.lit) paper.lit = true, gDash.talk("ACROSS THE STREET", gEnv.hour > 21 || gEnv.hour < 7 ? "A light goes on. Somebody stands at the window with a cup." : "Is that your car? No? Whose truck is that, then?");
      if (paper.seen >= 1 && !paper.came) {
        paper.came = true;
        a.put(C_FARE, paper.door + vec3{0, .4f, 0}, 0, call.seed), a.walk(c ? c->p + side * 1.9f : P.at, 2.3f);
        if (stage >= BED_FULL && cargo.i == called.i) gDash.talk("OWNER", "I knew it would come. I kept hoping it would be next week. Can I get my things out of it?"), paper.hitch = "late";
        else gDash.talk("OWNER", "No. Not today. Leave it where it is, please, and go."), st = LEAVE, undo();
      }
gDash.meter = 1 - paper.seen, gDash.meterName = paper.seen < .35f ? "QUIET" : paper.seen < .7f ? "SOMEBODY LOOKS" : "HALF THE STREET LOOKS";
    }
    if (a.on && len(flat(a.p - hero.p)) < 25 && a.there()) a.face = atan2f(hero.p.z - a.p.z, hero.p.x - a.p.x);
    if (st == LEAVE) {
      undo();
      if (stage == BED_FULL && of(cargo)) return missions.noGoal("They said no. Let it down: handbrake, then E");
      if (len(flat(me - P.at)) > 45 && stage == BED_UP) {
        gDash.talk("TOW DESK", "Then we go. Told to leave is told to leave. You get the trip.");
        return leaves("for the trip", 35, 1);
      }
      return missions.noGoal(stage == BED_UP ? "They said no, so you go. Drive away" : "They said no. Wait for the deck, then go");
    }
    // ---- the wrong one ----
    if (Vehicle *w = of(cargo); w && w != c && stage >= BED_BACK && wanted(*w)) {
      if (!paper.blamed) paper.blamed = true, paper.wrong++, notice(.25f), gDash.talk("SOMEBODY", "Hey, that is mine, and it is paid for! Read the plate!");
      if (len(flat(w->p - P.at)) > 70) return karma.add(-4, "Towed the wrong car"), failed("WRONG CAR", plateOf(*w) + " was not on the sheet", 0);
      return missions.noGoal("Wrong plate. Put it down again: handbrake, then E");
    }
    if (stage == BED_UP) paper.blamed = false;
    if (st == SEEK) {
      gDash.timer = std::max(0.f, clock);
      if (stage == BED_FULL && c && cargo.i == called.i && cargo.gen == called.gen) {
        st = TAKE, paper.t = 0;
        gigs.feelStart();
        return;
      }
      if (paper.twist == ASKS && !paper.asked && c && near_ < 26 && stage == BED_UP && truck && len(truck->v) < 3 && gEnv.hour > 6 && !paper.came) {
        paper.asked = true;
        a.put(C_FARE, paper.door + vec3{0, .4f, 0}, 0, call.seed), a.walk(hero.p + flat(truck->right()) * 2.2f, 1.7f);
        gDash.talk("OWNER", "You are here for the car. I start a new job on Monday and I need it to get there. Give me the week. I bring it in myself.");
      }
      if (paper.asked && !paper.came && paper.hitch.empty() && a.on && (a.there() || len(flat(a.p - hero.p)) < 5) && !missions.talking() && gigs.row.empty()) choose("ONE MORE WEEK?", "Give the week: the trip and half the fee", "No. Do the job", "day");
      // which place
      for (int k = 0; k < 3; k++) {
        auto &q = paper.place[k];
        if (q.looked) continue;
        if (len(flat(q.at - hero.p)) < 24) {
          if (k == paper.where) continue;
          if ((paper.lookT += dt) > 2) q.looked = true, paper.lookT = 0, gDash.hint("Not here", 3);
        }
      }
      const float h = paper.hour;
      const int first[3] = {h >= 21.5f || h < 7 ? 0 : h >= 8 && h < 17 ? 1 : 2, h >= 8 && h < 17 ? 2 : h >= 21.5f || h < 7 ? 2 : 0, h >= 8 && h < 17 ? 0 : 1};
      int to = paper.where;
      for (int k = 2; k >= 0; k--)
        if (!paper.place[first[k]].looked) to = first[k];
      for (int k = 0; k < 3; k++)
        if (k != to && !paper.place[k].looked) gDash.blip(paper.place[k].at + vec3{0, 1, 0}, 0xffd040, BI_DOT, true);
      if (stage != BED_UP) return missions.noGoal(stage == BED_HOOK ? "Hook the cable to it" : "Wait for the winch");
      const std::string sheet = paper.what + ", " + paper.plate;
      for (auto &q : {called, paper.other[0], paper.other[1]})
        if (const Vehicle *o = of(q); o && len(flat(o->p - hero.p)) < 22) return missions.noGoal("Read the plate. It has to be " + paper.plate);
      if (len(flat(paper.place[to].at - hero.p)) < 45) return missions.noGoal("Find it: " + sheet);
      const vec3 q = paper.place[to].at;
      return missions.goal(q + vec3{sinf(call.seed * .7f), 0, cosf(call.seed * .7f)} * 14.f, sheet + ": " + paper.place[to].says, 6, false);
    }
    // ---- loaded ----
    if (paper.hitch == "late" && !missions.talking() && gigs.row.empty() && truck && len(truck->v) < 1) choose("THEIR THINGS ARE IN IT", "Wait while they clear it out", "Drive on", "tools");
    if (paper.waits) {
      if (truck && len(truck->v) > 1.5f) paper.waits = false;
      else if ((paper.waitT += dt) > 9) {
        paper.waits = false, a.walk(paper.door, 1.4f, true), karma.add(3, "Let them clear it out");
        gDash.talk("OWNER", "Tools, boots, and a hockey bag. Thank you. Most would have driven off.");
      }
      return missions.noGoal("Wait while they clear it out");
    }
    if (truck) {  // hitV is as high at a kerb as at a wall: only what leaves a mark counts
      if (paper.hull - truck->health > .004f) shape = std::max(0.f, shape - std::max(.04f, (paper.hull - truck->health) * 2));
      paper.hull = truck->health;
    }
    if (c && hp0 - c->health > .01f) shape = std::max(0.f, shape - (hp0 - c->health) * 2);
    if (c) hp0 = c->health;
    if (st == TAKE && paper.twist == PAID && !paper.came && paper.t > 7) {
      st = PUTBACK, drop_ = P.at;
      gDash.talk("TOW DESK", "Stop, stop. The bank rang: more than two thirds of it is paid. Then a judge decides, not a tow truck. Put it back, and nicely. The trip is paid.");
    }
    if (st == TAKE && paper.twist == TAIL && !paper.said) follow_(dt, truck, b);
    if (!c) return;
    const bool has = stage >= BED_BACK && stage <= BED_OFF && cargo.i == called.i && cargo.gen == called.gen;
    if (has) return missions.goal(drop_, st == PUTBACK ? "Put it back where it stood" : "Take it to " + whither(), 4);
    if (len(flat(c->p - drop_)) > 26) return missions.goal(c->p, "It has to go to " + (st == PUTBACK ? std::string("where it stood") : whither()), 2.2f);
    c->mission = false, called = Missions::Slot();
    const int n = rank(TOW);
    const bool still_ = paper.most < .62f;
    const long base = st == PUTBACK ? call.pay * 6 / 10 : call.pay, sum = std::max(20L, lroundf(base * (.4f + .6f * shape) * (still_ ? 1.15f : 1) / 5) * 5 - 60L * paper.wrong);
    if (st == PUTBACK) karma.add(3, "Put back what was paid for");
    const std::string word = std::string(st == PUTBACK ? "back where it stood" : still_ ? "nobody woke up" : "half the street knows") + (paper.wrong ? fmt(", less $%d for the wrong one", 60 * paper.wrong) : "") + (shape > .92f ? ", not a new scratch" : ", with a few new marks");
    finish(TOW, sum, word);
    gDash.talk("TOW DESK", std::string("They have ten days to come for it, and I hope they do.") + promoted(TOW, n));
  }
  // Somebody stays behind him all the way. He wants something else than one fears.
  void follow_(float dt, Vehicle *truck, CastMember &b) {
    if (!truck) return;
    paper.tailT += dt;
    Vehicle *q = of(paper.tail);
    if (!q) {
      if (paper.tail.i >= 0) return void(paper.said = true);
      if (paper.tailT < 12 || len(truck->v) < 5) return;
      float s;
      vec3 d;
      const vec3 f = flat(truck->fwd());
      const int l = gMap.nearest(truck->p - f * 48.f, &s, f, false, 9);
      if (l < 0) return;
      const vec3 p = gMap.at(l, s, &d);
      if (dot(d, f) < .5f || len(flat(p - truck->p)) < 30) return;
      const int i = put(VK_HATCH, p, atan2f(d.z, d.x), rgb(0x6a5a48));
      if (i < 0) return;
      q = &cars.v[i], paper.tail = {i, q->gen}, q->driver = DR_CIVIL, q->lights |= VL_HEAD, q->locked = true, q->mode = VM_SIM, q->v = truck->v;
      missions.drv[0] = Driver();
      return;
    }
    const float d = len(flat(q->p - truck->p)), left = len(flat(truck->p - drop_));
    if (left > 45) {
      missions.drv[0].drive(*q, truck->at({-17, 0, 0}), truck->v, d > 40 ? 20.f : std::max(4.f, len(truck->v) + 1), false, dt);
      if (paper.tailT > 24 && !paper.warned) paper.warned = true, gDash.talk("TOW DESK", "A little hatchback behind you? How many turns now? Do not stop on the way. Come in, there is light here.");
      if (d > 330) paper.said = true, q->mission = false, paper.tail = Missions::Slot(), gDash.hint("The headlights behind you turn off", 4);
      return;
    }
    if (d > 16 && q->health > .2f && paper.tailT < 900) missions.drv[0].drive(*q, truck->at({-15, 0, 3}), {0, 0, 0}, 5, false, dt);
    else q->in = VehCtl(), q->in.brk = 1;
    if (len(truck->v) > .5f || d > 40) return;
    if (!b.on) return b.put(C_FARE, q->at({.4f, .3f, -2.1f}), q->yaw(), call.seed + 7), b.walk(truck->at({-1, 0, -2.6f}), 1.7f), q->driver = DR_NONE, gDash.talk("DRIVER", "Sorry. Sorry! I am not here to make trouble. That is my car on your truck, and my guitar is in the trunk.");
    if (paper.hitch.empty() && !missions.talking() && gigs.row.empty() && len(flat(b.p - hero.p)) < 9) choose("THE GUITAR IS IN IT", "Open the trunk", "The office opens at nine", "guitar");
  }
