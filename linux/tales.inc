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
        if (gTown.wet(w.x, w.z)) return tell(s, at + " stands in water");
        if (len(flat(f - g)) > .8f) tell(s, at + fmt(": no room, the nearest is %.1f m away at %.1f %.1f", len(flat(f - g)), f.x, f.z));
        float at_;
        const int l = gMap.nearest(g, &at_, {0, 0, 0}, false, 120);
        if (l < 0) return tell(s, at + ": no street within 120 m");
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
      for (auto &q : asked)
        if (!wrote.count(q)) tell(s, "asks for the note \"" + q + "\", which no step writes (fine if a function does)");
      for (auto &q : wrote)
        if (q != "snaps" && !asked.count(q)) tell(s, "writes the note \"" + q + "\", which nobody asks for");
      fprintf(stderr, "tales: %s, %zu people, %zu chapters\n", s.key, s.who.size(), s.chapter.size());
    }
    fprintf(stderr, "tales RESULT %zu stories, %d things to look at\n", tale::all().size(), bad);
  }
  static int taleOf(const std::string &s) {
    const std::string k = s.substr(0, s.find(','));
    for (size_t i = 0; i < tale::all().size(); i++)
      if (k == tale::all()[i]->key) return (int)i;
    return fprintf(stderr, "tale: there is no %s\n", k.c_str()), -1;
  }
  static bool tales(const Cue &c) {  // true: it was one of them
    const auto arg = [&](int k) {
      size_t a = 0;
      while (k-- && a != std::string::npos) a = c.text.find(',', a + (a > 0));
      return a == std::string::npos ? std::string() : c.text.substr(a + (a > 0));
    };
    if (c.what == "tales") return checkTales(), true;
    if (c.what == "tale") {
      const int i = taleOf(c.text);
      if (i < 0) return true;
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
      fprintf(stderr, "tale: %s, chapter %d; %s\n", s.key, m.n + 1, m.over() ? "it is over" : stories.ready(i) ? "it can begin" : stories.next(i)->when.why(m).c_str());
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
      fprintf(stderr, "tale %s | job %d at %.0f %.0f veh %d hp %.2f $%ld heat %.1f | %s | %s | %s: %s | %s\n", s.c_str(), missions.cur, hero.p.x, hero.p.z, hero.veh, hero.hp, hero.cash, hero.heat, gDash.task.c_str(), gDash.tipT > 0 ? gDash.tip.c_str() : "",
              gDash.line.empty() ? "" : gDash.line[0].who.c_str(), gDash.line.empty() ? "" : gDash.line[0].text.c_str(), gDash.big.empty() ? "" : (gDash.big[0].a + ", " + gDash.big[0].b).c_str());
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
