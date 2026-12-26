  // Words for the stories, see llm-wiki/stories.md
  static void checkTales() {
    int bad = 0;
    const auto tell = [&](const tale::Story &s, const std::string &what) { bad++, fprintf(stderr, "tales: %s: %s\n", s.key, what.c_str()); };
    std::set<std::string> keys;
    for (size_t i = 0; i < tale::all().size(); i++) {
      const tale::Story &s = *tale::all()[i];
      const auto text = [&](const std::string &q, size_t most) {
        if (q.size() > most) tell(s, fmt("%zu letters, more than %zu: ", q.size(), most) + q);
        for (unsigned char c : q)
          if (c > 126 || c < 32) return tell(s, "a letter the game cannot write, or a long dash: " + q);
      };
      const auto spot = [&](const tale::Spot &p, const std::string &who, bool person) {
        if (p.none()) return;
        const vec3 w = p.at();
        if (w.x < gTown.x0 + 40 || w.z < gTown.z0 + 40 || w.x > gTown.x1 - 40 || w.z > gTown.z1 - 40) return tell(s, who + " is outside the city");
        ::W.stream(w, {0, 0, 0}, true);
        const vec3 g = onLand(w), f = Player::freeNear(g, g.y + .5f);
        const std::string at = who + fmt(" at %.1f %.1f", w.x, w.z);
        fprintf(stderr, "tales:   %s, %s\n", at.c_str(), gMap.nameAt(w));
        if (gTown.wet(w.x, w.z)) return tell(s, at + " stands in water");
        if (len(flat(f - g)) > .8f) tell(s, at + fmt(": no room, the nearest is %.1f m away at %.1f %.1f", len(flat(f - g)), f.x, f.z));
        float at_;
        const int l = gMap.nearest(g, &at_, {0, 0, 0}, false, 300);
        if (l < 0) return tell(s, at + ": no street within 300 m");
        if (!walk(f, gMap.at(l, at_), 1.3f)) tell(s, at + ": no way there on foot from the street");
        if (!person) return;
        shopping.mid = {1e9f, 0, 0}, shopping.look_(g);
        for (auto &d : shopping.door)
          if (d.sells && len(flat(d.p - g)) < 4) tell(s, at + ": before the door of " + gTown.text(d.name));
      };
      if (!keys.insert(s.key).second || strchr(s.key, ' ') || strchr(s.key, '=')) tell(s, "its key is taken, or has a space in it");
      if (s.who.size() > 7) tell(s, "more than 7 people");
      std::set<std::string> asked, wrote, names;
      tale::Memory m;
      m.of = &s;
      tale::Memory::probe = &asked;
      const auto ask = [&](const tale::Cond &c) {
        for (int k = 0; k < 3; k++) m.n = k ? k == 1 ? (int)s.chapter.size() : 1 : 0, c.ok(m);
        for (auto &q : std::set<std::string>(asked)) m.set(q, 1);
        c.ok(m), m.note.clear();
      };
      text(s.about, 160);
      for (auto &p : s.who) {
        spot(p.at, p.name, true), ask(p.hours.only);
        for (auto &g : p.greet) text(g.text, 130), ask(g.only);
      }
      for (auto &c : s.car) {
        spot(c.at, VEH[c.kind].name, false), ask(c.only);
        if (c.slot < 0 || c.slot > 3) tell(s, "a car has a slot that does not exist");
      }
      for (auto &q : s.price) ask(q.only);
      for (auto &c : s.chapter) {
        if (!names.insert(c.key).second || strchr(c.key, ' ')) tell(s, std::string("a chapter key is there twice or has a space: ") + c.key);
        if (c.call) text(c.call, 150);
        ask(c.when.only), spot(c.at, c.title, true);
        if (c.who >= 0 && c.at.none() && s.who[c.who].at.none()) tell(s, std::string(c.title) + ": who gives it has no place");
        for (auto &r : c.reward) ask(r.only);
        for (auto &q : c.step) {
          text(q.task, 110), ask(q.only), ask(q.when.only);
          spot(q.to, q.task.empty() ? c.title : q.task, q.kind == tale::Step::PUT || q.kind == tale::Step::TAKE || q.kind == tale::Step::GIVE);
          for (auto &w : q.way) spot(w, "way in " + std::string(c.title), false);
          for (auto &l : q.line) text(l.text, 130), ask(l.only);
          for (const char *n : {q.late, q.knock})
            if (n) wrote.insert(n);
          for (auto &o : q.pick) {
            text(o.text, 60), ask(o.only);
            if (o.note) wrote.insert(o.note);
          }
          if (q.slot > 3 || q.who >= (int)s.who.size()) tell(s, "a step asks for a car or a person that does not exist: " + q.task);
        }
      }
      tale::Memory::probe = nullptr;
      wrote.insert("snaps");
      for (auto &q : wrote)
        if (q == "n" || q == "day" || q == "told" || q == "done" || q.compare(0, 5, "paid-") == 0) tell(s, "a note cannot be called \"" + q + "\": the save has that word");
      for (auto &q : asked)
        if (!wrote.count(q)) tell(s, "asks for the note \"" + q + "\", which no step writes (fine if a function does)");
      for (auto &q : wrote)
        if (q != "snaps" && !asked.count(q)) tell(s, "writes the note \"" + q + "\", which nobody asks for");
      fprintf(stderr, "tales: %s, %zu people, %zu chapters\n", s.key, s.who.size(), s.chapter.size());
    }
    fprintf(stderr, "tales RESULT %zu stories, %d things to look at\n", tale::all().size(), bad);
  }
  // With gigrun=v,1,1 beside taleplay he really drives where the story wants him in a car, and jumps only on foot.
  static inline bool taleRoad = false;
  static bool taleDrives(bool ask = false) {
    const tale::Run *r = stories.run_;
    if ((!ask && !taleRoad) || !r || r->at < 0 || r->at >= (int)r->ch.step.size() || missions.talking() || places.busy()) return taleRoad = false;
    const tale::Step &q = r->ch.step[r->at];
    if (hero.veh < 0 || !gDash.goalOn || (q.kind == tale::Step::TOW ? !r->hook : q.kind != tale::Step::DRIVE)) return taleRoad = false;
    static float stands = 0;  // cannot get there: the last metres are a jump
    stands = len(hero.v) > .5f || len(flat(gDash.goal - hero.p)) > 90 ? 0 : stands + (ask ? 1 / 60.f : 0);
    if (stands > 25 && q.kind != tale::Step::TOW) return taleRoad = false;
    return q.kind == tale::Step::TOW || q.slot < 0 || (missions.veh(q.slot) && missions.car[q.slot].i == hero.veh);
  }
  static int taleOf(const std::string &s) {
    const std::string k = s.substr(0, s.find(','));
    for (size_t i = 0; i < tale::all().size(); i++)
      if (k == tale::all()[i]->key) return (int)i;
    for (auto *q : tale::shelf())
      if (k == q->key) return tale::all().push_back(q), stories.init(), (int)tale::all().size() - 1;
    return fprintf(stderr, "tale: there is no %s\n", k.c_str()), -1;
  }
  static bool tales(const Cue &c, bool *wish = nullptr) {  // true: it was one of them
    const auto arg = [&](int k) {
      size_t a = 0;
      while (k-- && a != std::string::npos) a = c.text.find(',', a + (a > 0));
      return a == std::string::npos ? std::string() : c.text.substr(a + (a > 0));
    };
    if (c.what == "tales") {
      for (auto *s : tale::shelf()) taleOf(s->key);
      return checkTales(), true;
    }
    if (c.what == "talebook") {  // as a player has them
      for (auto *s : tale::all()) fprintf(stderr, "book: %s is on\n", s->key);
      for (auto *s : tale::shelf()) fprintf(stderr, "book: %s is off\n", s->key);
      return true;
    }
    if (c.what == "talewait") {  // the days until the next chapter of that story go by, and he stands before who gives it
      const int i = taleOf(c.text);
      if (i < 0 || stories.run_ || !stories.next(i) || missions.cur >= 0) return true;
      const auto &m = stories.all_[i].m;
      if (const int t = stories.next(i)->when.minutes(m, 370); t > 0) weeksPass(t + 1, "You did what one does");
      const tale::Spot g = stories.giver(i);
      if (g.none()) return true;
      ::W.stream(g.at(), {0, 0, 0}, true);
      player.toFoot(Player::freeNear(onLand(g.at()) + vec3{4, 0, 0}, g.at().y + 1), PI);
      fprintf(stderr, "talewait: %s, %s: %s\n", Env::date(gEnv.day).c_str(), Env::clock(gEnv.hour).c_str(), stories.ready(i) ? "it can begin" : stories.why(i).c_str());
      return true;
    }
    if (c.what == "taletest") {  // a story nobody plays: the steps that no other uses yet
      using namespace tale;
      static const auto lane = [](vec3 p, float on) {  // in the lane nearest to there, on metres further
        float s = 0;
        vec3 d;
        const int l = gMap.nearest(p, &s, norm(vec3{1, 0, -.35f}), false, 60);
        const vec3 q = gMap.at(l, std::min(s + on, gMap.lane[l].len - 1), &d);
        return tale::at(q.x, q.z, atan2f(d.z, d.x) * 180 / PI);
      };
      static const Story S = {"test", "A TEST", "Every step once.",
        {{"ANN", []() -> Look { return tale::folk(7, true, .4f, 2, 0x5a6a58, 0x3b4d6e); }, tale::kerb(2140, -1500), When()}},
        {{1, VK_SEDAN, tale::at(2362, -1656, -22), 0x8a1c1c}, {2, VK_SEDAN, lane({3300, 0, -1290}, 0), 0x1c3f8a}},
        {{"walk", "WALKING", 0, nullptr, When(),
          {tale::follow(0, {tale::kerb(2160, -1470), tale::kerb(2190, -1465)}, "Walk with Ann"), tale::hold(tale::kerb(2180, -1470), 4, "shovel the walk", "Shovel").sound(SX_SCRAPE), tale::still(tale::kerb(2170, -1470), 5, "QUIET", "Stand still"),
           tale::choose("Pay?", {{"All of it", "paid", 2, {}, 100000}, {"Some", "paid", 1, {}, 15, 2}, {"Not for you", "paid", 3, liked(90)}}), tale::put(0, tale::kerb(2370, -1690)), tale::go(tale::at(2368, -1662), "Over there", 8), tale::talk({{0, "There you are."}})},
          {{10, 1, "A test"}}, "Walked"},
         {"cars", "DRIVING", 0, nullptr, When(),
          {tale::followCar(1, 0, {tale::at(2616, -1024), tale::at(3068, 369)}, "Stay behind Ann").later(3, {{0, "This way."}}), tale::out(0)}, {}, "Drove"},
         {"shadow", "WATCHING", 0, nullptr, When(), {tale::followCar(1, 0, {tale::at(2616, -1024), tale::at(3068, 369)}, "Do not be seen", 35, 200, 11)}, {}, "Watched"},
         {"tow", "PULLING", 0, nullptr, When(), {tale::tow(2, 0, tale::kerb(4100, -1590), "Tow it")}, {}, "Pulled", lane({3300, 0, -1290}, 0)}}};
      if (std::find(tale::all().begin(), tale::all().end(), &S) == tale::all().end()) tale::all().push_back(&S);
      stories.init();
      return true;
    }
    if (c.what == "taleshops") {  // every door that sells c, with who has made its name up: a trade in capitals is an invented one
      for (int k = 0; k < gTown.nz; k++)
        for (int i = 0; i < gTown.nx; i++)
          for (auto &h : gTown.get(i, k).house)
            for (auto &q : h.shop)
              if (Shopping::Door d; q.sells == c.text[0] && Shopping::doorOf(h, q, d)) fprintf(stderr, "shop %c %.1f %.1f trade %c %s, %s\n", q.sells, d.p.x, d.p.z, q.trade ? q.trade : '-', gTown.text(q.name), gMap.nameAt(d.p));
      return true;
    }
    if (c.what == "talefind") {
      std::string want = c.text;
      std::replace(want.begin(), want.end(), '_', ' ');  // where the shops with these letters in their names are, whatever they sell
      for (int k = 0; k < gTown.nz; k++)
        for (int i = 0; i < gTown.nx; i++)
          for (auto &h : gTown.get(i, k).house)
            for (auto &q : h.shop)
              if (const std::string n = gTown.text(q.name); n.find(want) != std::string::npos && q.wall < (int)h.p.size()) {
                const vec2 a = h.p[(q.wall + 1) % h.p.size()], b = h.p[q.wall], d = norm(b - a), p = a + (b - a) * q.x + d * Kit::doorOff(q, len(b - a));
                fprintf(stderr, "find %s %.1f %.1f out %.0f sells %c, %s\n", n.c_str(), p.x - d.y * .9f, p.y + d.x * .9f, atan2f(d.x, -d.y) * 180 / PI, q.sells ? q.sells : '-', gMap.nameAt({p.x - d.y * 4, 1, p.y + d.x * 4}));
              }
      return true;
    }
    if (c.what == "talelot") {  // open tarmac r m round nearest to x, z, and its street
      const vec3 p = townLotNear({c.n[0], 0, c.n[1]}, std::max(2.f, c.n[2]));
      fprintf(stderr, "lot %.1f %.1f, %.0f m away, %s\n", p.x, p.z, len(flat(p - vec3{c.n[0], 0, c.n[1]})), gMap.nameAt(p));
      return true;
    }
    if (c.what == "tale") {
      const int i = taleOf(c.text);
      if (i < 0) return true;
      if (missions.cur >= 0) missions.quit(""), stories.stop();
      const tale::Story &s = *tale::all()[i];
      tale::Memory &m = stories.all_[i].m;
      m.n = std::max(0, std::min((int)s.chapter.size(), atoi(arg(1).c_str()) - 1)), m.done = m.n ? s.chapter[m.n - 1].key : "", m.told = true, m.day = gEnv.day - 30;
      stories.drop(i);
      const tale::Spot g = stories.giver(i).none() ? s.who[0].at : stories.giver(i);
      float yaw;
      const vec3 p = g.at(&yaw);
      ::W.stream(p, {0, 0, 0}, true);
      const vec3 q = Player::freeNear(onLand(p + yawDir(yaw) * 5.f), p.y + 1), d = flat(p - q);
      player.toFoot(q, atan2f(d.z, d.x));
      mcam.yaw = cam.yaw = hero.yaw;
      fprintf(stderr, "tale: %s, chapter %d; %s\n", s.key, m.n + 1, m.over() ? "it is over" : stories.ready(i) ? "it can begin" : stories.why(i).c_str());
      return true;
    }
    if (c.what == "talenote") {
      if (const int i = taleOf(c.text); i >= 0) stories.all_[i].m.set(arg(1).substr(0, arg(1).find(',')), atoi(arg(2).c_str()));
      return true;
    }
    if (c.what == "talelog") {
      const tale::Run *r = stories.run_;
      std::string s = r ? fmt("%s %d step %d/%zu kind %d t %.1f", r->story.key, r->c + 1, r->at, r->ch.step.size(), r->at >= 0 && r->at < (int)r->ch.step.size() ? (int)r->ch.step[r->at].kind : -1, r->t) : "none";
      if (r)
        for (auto &q : r->m.note) s += " " + q.first + "=" + std::to_string(q.second);
      if (gDash.goalOn) s += fmt(" goal %.0f %.0f", gDash.goal.x, gDash.goal.z);
      if (r)
        for (int k = 0; k < 4; k++)
          if (const Vehicle *v = missions.veh(k)) {  // each car of the story, and the level crossing it is near
            s += fmt(" [car %d %.0f %.0f %.1f m/s health %.2f%s", k, v->p.x, v->p.z, len(v->v), v->health, missions.drv[k].ghost ? " ghost" : "");
            for (auto &e : trains.cross)
              if (const vec3 q = flat(e.p - v->p); len(q) < 70) s += fmt(", rails %.0f m ahead, shut %.2f", dot(q, v->fwd()), e.shut);
            s += "]";
          }
      if (r && r->hook && hero.veh >= 0 && r->at >= 0)
        if (const Vehicle *v = missions.veh(r->ch.step[r->at].slot)) s += fmt(" [strap %.2f, %.2f m, pull %.2f, his %.1f its %.1f m/s, askew %.0f, health %.2f]", r->strap, len(r->hooks[1] - r->hooks[0]), r->pull, len(cars.v[hero.veh].v), len(v->v), fabsf(wrapPi(v->yaw() - cars.v[hero.veh].yaw())) * 57.3f, v->health);
      fprintf(stderr, "tale %s | job %d at %.0f %.0f mode %d veh %d hp %.2f $%ld heat %.1f | %s | %s | %s: %s | %s\n", s.c_str(), missions.cur, hero.p.x, hero.p.z, (int)hero.mode, hero.veh, hero.hp, hero.cash, hero.heat, gDash.task.c_str(), gDash.tipT > 0 ? gDash.tip.c_str() : "",
              gDash.line.empty() ? "" : gDash.line[0].who.c_str(), gDash.line.empty() ? "" : gDash.line[0].text.c_str(), gDash.big.empty() ? "" : (gDash.big[0].a + ", " + gDash.big[0].b).c_str());
      return true;
    }
    if (c.what == "taleplay") {  // every tick. Presses what the screen asks for and jumps to every goal: n[0] the option he takes, n[1] 1: does not jump but only presses, n[2] stops at that step
      static float quiet = 0;
      static size_t asked = 0;  // more than one digit: a digit for each question in turn, counted among what is offered
      static int last = -1;
      const std::string picks = c.text.substr(0, c.text.find(','));
      if (!stories.run_) asked = 0, last = -1;
      quiet += 1 / 60.f, gDash.tipT -= 1 / 60.f;  // nobody draws, so nobody else counts
      if (!gDash.line.empty())
        if (static float said = 0; (said += 1 / 60.f) > gDash.line.front().dur) said = 0, gDash.line.pop_front();
      if (!gDash.big.empty()) fprintf(stderr, "big: %s, %s\n", gDash.big.front().a.c_str(), gDash.big.front().b.c_str()), gDash.big.pop_front();
      if (tale::plays.on() && !places.busy()) {
        static Input i;
        i = Input();
        if (tale::plays.now->can(i)) tale::plays.bot = &i, tale::plays.botT = gTime;
        return quiet = 0, true;
      }
      if (missions.talking()) return quiet = 0, wish[K_OK] = fmodf(gTime, .5f) < .1f, true;
      if (places.busy() || quiet < 1) return true;
      const tale::Run *r = stories.run_;
      const tale::Step *q = r && r->at >= 0 && r->at < (int)r->ch.step.size() ? &r->ch.step[r->at] : nullptr;
      if (c.n[2] > 0 && r && r->at >= (int)c.n[2]) return true;
      if (q && q->kind == tale::Step::CHOOSE) {
        if (last != r->at) asked += last >= 0, last = r->at;
        int n = 0;
        for (int k = 0; k <= r->opt; k++) n += q->pick[k].only.ok(r->m);
        int all = 0;
        for (auto &o : q->pick) all += o.only.ok(r->m);
        const int pick = std::max(1, std::min(all, picks.size() > 1 ? asked < picks.size() ? picks[asked] - '0' : 1 : (int)c.n[0]));  // more than there are: the last
        if (n == pick) wish[K_ACT] = true;
        else wish[K_T] = true;
        return quiet = .5f, true;
      }
      if (gDash.tipT > 0 && gDash.tip.compare(0, 3, "E: ") == 0 && (missions.cur == Missions::STORY || gDash.tip.find("talk to") != std::string::npos || gDash.tip.find("E: begin") == 0)) return quiet = 0, wish[K_ACT] = true;
      if (!stories.run_ && missions.cur < 0 && c.n[1] <= 0)
        for (int i = 0; i < (int)stories.all_.size(); i++)
          if (stories.ready(i) && !stories.giver(i).none())
            if (const vec3 g = stories.giver(i).at(); len(flat(g - hero.p)) < 12 && len(flat(g - hero.p)) > 1.8f) return player.toFoot(Player::freeNear(onLand(g) + vec3{1.2f, 0, 0}, g.y + 1), PI), quiet = 0, true;
      if (q && q->kind == tale::Step::TOW && !r->hook && hero.veh >= 0 && missions.veh(q->slot) && hero.veh != missions.car[q->slot].i) {  // backed up to it
        const Vehicle &v = *missions.veh(q->slot);
        Vehicle &a = cars.v[hero.veh];
        a.p = onLand(v.at({v.s().half.x + 3.4f + a.s().half.x, .5f, 0})) + vec3{0, .1f, 0}, a.q = v.q, a.v = a.w = {0, 0, 0};
        return quiet = 0, true;
      }
      if (q && q->kind == tale::Step::FOLLOW && q->slot >= 0 && hero.veh >= 0 && missions.veh(q->slot)) {  // 60 m behind, again and again
        const Vehicle &v = *missions.veh(q->slot);
        static std::vector<vec3> was;
        if (was.empty() || len(was.back() - v.p) > 5) was.push_back(v.p);
        size_t k = was.size() - 1;
        while (k && len(was[k] - v.p) < (c.n[2] > 0 ? c.n[2] : 55)) k--;
        if (!k) return true;
        Vehicle &a = cars.v[hero.veh];
        a.p = was[k] + vec3{0, 3, 0}, a.v = {0, 0, 0}, hero.p = a.p;
        return true;
      }
      if (q && q->kind == tale::Step::HOLD && near2(gDash.goal, hero.p, 2, 3)) return wish[K_ACT] = true;
      if (q && q->kind == tale::Step::STILL && near2(gDash.goal, hero.p, 2, 3)) return true;
      if (q && c.n[1] <= 0 && !gDash.goalOn && q->kind == tale::Step::FIND && hero.veh < 0) {
        Vehicle *v = q->slot >= 0 ? missions.veh(q->slot) : nullptr;
        const vec3 e = Missions::game_head(), w = (v ? v->p + vec3{0, .8f, 0} : onLand(q->to.at()) + vec3{0, .4f, 0}) - e;
        if (len(flat(w)) > 6) player.toFoot(Player::freeNear(e + flat(w) * (1 - 4.5f / len(flat(w))), e.y + 1), 0);
        mcam.yaw = atan2f(w.z, w.x), mcam.pitch = .2f;
        return quiet = 0, true;
      }
      if (!q || c.n[1] > 0) return true;
      if (q->kind == tale::Step::DO && missions.veh(0)) {  // a task at the wheel: the keys of the list drive
        if (hero.veh < 0 && hero.mode == PM_FOOT) player.enter(missions.veh(0)->id);
        return true;
      }
      if (hero.veh < 0 && (q->kind == tale::Step::TOW || (q->slot < 0 && (q->kind == tale::Step::DRIVE || q->kind == tale::Step::RIDE)))) {
        const int i = cars.spawn(VK_PICKUP, onLand(hero.p + yawDir(hero.yaw) * 4.f + vec3{0, .5f, 0}), hero.yaw);
        if (i >= 0) player.enter(i);
        return quiet = 0, true;
      }
      if (!gDash.goalOn) return true;
      quiet = 0;
      Vehicle *v = q->slot >= 0 ? missions.veh(q->slot) : nullptr;
      const bool car = q->kind == tale::Step::DRIVE || q->kind == tale::Step::RIDE;
      if (car && v && hero.veh != v->id) return player.enter(v->id), true;
      if (!car && hero.veh >= 0 && q->kind != tale::Step::GO && q->kind != tale::Step::TOW) player.toFoot(Player::freeNear(cars.v[hero.veh].at({0, .3f, -cars.v[hero.veh].s().half.z - 1}), hero.p.y + 1), hero.yaw);
      Cue g = c;
      g.what = "talego";
      if (q->kind != tale::Step::TOW) tales(g);
      return true;
    }
    if (c.what == "talecars") {  // those of his kind within 60 m: is one there twice?
      std::string o;
      for (auto &q : cars.v)
        if (q.on && q.kind == (int)c.n[0] && len(q.p - hero.p) < 60) o += fmt(" [%d at %.0f %.0f%s%s%s%s hp %.2f]", q.id, q.p.x, q.p.z, q.mission ? " story" : "", q.his ? " his" : "", q.id == hero.veh ? " sits in it" : "", q.locked ? " locked" : "", q.health);
      fprintf(stderr, "cars of kind %d:%s\n", (int)c.n[0], o.c_str());
      return true;
    }
    if (c.what == "taledent") {  // takes n[0] off the health of the car he sits in, or of the nearest within 12 m
      Vehicle *v = hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
      if (!v)
        for (auto &q : cars.v)
          if (q.on && len(q.p - hero.p) < (v ? len(v->p - hero.p) : 12)) v = &q;
      if (v) v->health = std::max(c.n[0] >= 1 ? 0.f : .05f, v->health - c.n[0]);  // 1: it is done for
      return true;
    }
    if (c.what == "talemat") {  // every tick: up and down the clay court with the mat, n[0] m/s
      auto &q = *tale::locals::court;
      static float s = 0, was = -9;
      was = gTime - was > 1 ? s = 0, gTime : gTime, s += c.n[0] / 60;
      const float L = q.NX + 2.f, along = fmodf(s, L);
      const int lane = (int)(s / L);
      player.toFoot(q.world((lane & 1 ? L - along : along) - L / 2, std::min(q.NZ / 2 - .5f, .5f - q.NZ / 2 + lane * 1.5f)), 0);
      return true;
    }
    if (c.what == "talecar") {  // the car he sits in stands at x, z, facing that yaw
      if (hero.veh < 0) return true;
      Vehicle &v = cars.v[hero.veh];
      v.p = onLand(gTown.up({c.n[0], .5f, c.n[1]})) + vec3{0, .2f, 0}, v.q = qaxis({0, 1, 0}, -c.n[2] * PI / 180), v.v = v.w = {0, 0, 0}, hero.p = v.p;
      return true;
    }
    if (c.what == "talego") {
      if (!gDash.goalOn) return true;
      const vec3 g = gDash.goal;
      ::W.stream(g, {0, 0, 0}, true);
      if (hero.veh >= 0) {
        Vehicle &v = cars.v[hero.veh];
        v.p = onLand(g + vec3{0, 1, 0}) + vec3{0, .2f, 0}, v.v = v.w = {0, 0, 0}, hero.p = v.p;
      } else
        player.toFoot(Player::freeNear(onLand(g + vec3{0, .5f, 0}) + vec3{1.4f, 0, 0}, g.y + 1), hero.yaw);
      return true;
    }
    return false;
  }
