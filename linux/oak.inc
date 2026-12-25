  // Words for src/tale_oak.h and src/stray.h
  static bool oak(const Cue &c) {  // true: it was one of them
    const float *n = c.n;
    if (c.what == "lay") {  // what lies on the ground round x, z: a letter for every half metre, north up. # is a wall
      static const char K[] = "rwgLWofsyPdpaAvbS_";
      ::W.stream({n[0], 0, n[1]}, {0, 0, 0}, true);
      for (float z = n[1] - n[3] / 2; z <= n[1] + n[3] / 2; z += .5f) {
        std::string s = fmt("lay %7.1f ", z);
        for (float x = n[0] - n[2] / 2; x <= n[0] + n[2] / 2; x += .5f) {
          vec3 p{x, gTown.lift(x, z) + 1, z}, q;
          p = onLand(p);
          s += Life::blocked(p, .2f) ? '#' : K[std::min<int>(gTown.at(x, z), TC_N)];
        }
        fprintf(stderr, "%s\n", s.c_str());
      }
      fprintf(stderr, "lay from x %.1f\n", n[0] - n[2] / 2);
      return true;
    }
    if (c.what == "outage") return R.outage = {n[0], n[1], n[2], n[3]}, true;  // x, z, radius, 1: no current there
    if (c.what == "kevin") {  // the dog: ahead, right, 0 stands 1 sits 2 sniffs 3 wags, speed it goes to the right at
      Stray &k = tale::oak::kevin;
      const vec3 f = yawDir(hero.yaw), s{-f.z, 0, f.x}, p = hero.p + f * n[0] + s * n[1];
      k.put(p + vec3{0, .5f, 0}, atan2f(s.z, s.x) + n[4]);
      if (n[3] > 0) k.go(p + yawDir(k.yaw) * 60, n[3]);
      k.wantSit = n[2] == 1, k.wantSniff = n[2] == 2, k.happyTo = n[2] == 3;
      return true;
    }
    if (c.what == "oakstate") {  // what of the story is about just now, on time
      const auto &w = tale::oak::now;
      fprintf(stderr, "oak state: lanes closed %zu, current off %.0f, drives %d, shovel %d, party %d, supper %d, generator %d, dog %d on %d, seats %d %d %d %d, n %d, people", tale::oak::closed.size(), R.outage.w, tale::oak::dug, w.shovel, w.party, w.supper, w.gen, w.dog, tale::oak::kevin.on, w.seat[0], w.seat[1], w.seat[2], w.seat[3], [] {
        for (size_t i = 0; i < stories.all_.size(); i++)
          if (stories.book()[i] == &tale::oak::story()) return stories.all_[i].m.n;
        return -1;
      }());
      for (size_t i = 0; i < stories.all_.size(); i++)
        if (stories.book()[i] == &tale::oak::story())
          for (auto &a : stories.all_[i].stand)
            if (a.on) fprintf(stderr, " %d at %.0f %.0f", a.who % 16, a.p.x, a.p.z);
      fprintf(stderr, "; he at %.0f %.0f, $%ld, hour %.1f %s\n", hero.p.x, hero.p.z, hero.cash, gEnv.hour, Env::date(gEnv.day).c_str());
      return true;
    }
    if (c.what == "oakrooms") {
      const Kit::Home *h = tale::oak::house();
      if (!h) return true;
      fprintf(stderr, "home %d door %.2f %.2f yaw %.1f N %.2f L %.2f R %.2f floors %d garage %d\n", tale::oak::houseNo(), h->door.x, h->door.y, h->yaw() * 180 / PI, h->N, h->L, h->R, h->floors, h->garage);
      for (auto &r : h->room) fprintf(stderr, "room %d x %.2f %.2f z %.2f %.2f way %.2f wide %.2f\n", r.kind, r.x0, r.x1, r.z0, r.z1, r.d, r.w);
      return true;
    }
    return false;
  }
  // oakplay=digits,far: goes through a chapter by the keys alone, as a person would: walks, digs lane by lane, is careful with the dog, says E when asked. digits: which option he takes at each
  // question in turn; far 1: what is more than 60 m off he does not walk to but is set down 25 m before it. Driving: gigrun=v,1 beside it. Give a span
  void oakPlay(const Cue &c, bool *want) {
    static float stuck = 0, turn = 0, side = 1, quiet = 0;
    static int asked = -1, step = -1, lane = 0, drive = -1;
    static bool back = false;
    const tale::Run *r = stories.run_;
    gDash.tipT -= 1 / 60.f;
    if (!gDash.line.empty())
      if (static float said = 0; (said += 1 / 60.f) > gDash.line.front().dur) said = 0, gDash.line.pop_front();
    if (!gDash.big.empty()) fprintf(stderr, "big: %s, %s\n", gDash.big.front().a.c_str(), gDash.big.front().b.c_str()), gDash.big.pop_front();
    static std::string last;
    if (!gDash.line.empty() && gDash.line.front().text != last) last = gDash.line.front().text, fprintf(stderr, "  %s: %s\n", gDash.line.front().who.c_str(), last.c_str());
    quiet += 1 / 60.f;
    if (missions.talking()) return void(want[K_OK] = fmodf(gTime, 2.2f) < .05f);
    if (places.busy()) return;
    if (!r) asked = -1, step = -1;
    const tale::Step *q = r && r->at >= 0 && r->at < (int)r->ch.step.size() ? &r->ch.step[r->at] : nullptr;
    if (q && r->at != step) step = r->at, asked += q->kind == tale::Step::CHOOSE, quiet = 0, stuck = turn = 0;
    if (q && q->kind == tale::Step::CHOOSE) {
      const int o = asked < (int)c.text.find_first_of(",") || c.text.find(',') == std::string::npos ? (asked < (int)c.text.size() && isdigit(c.text[asked]) ? c.text[asked] - '1' : 0) : 0;
      if (quiet < .9f || q->pick.empty()) return;
      quiet = .6f;
      return void(want[r->opt == o % (int)q->pick.size() || !q->pick[o % q->pick.size()].only.ok(r->m) ? K_ACT : K_T] = true);
    }
    if (gDash.tipT > 0 && gDash.tip.compare(0, 3, "E: ") == 0 && quiet > .5f) return void((want[K_ACT] = true, quiet = 0));
    if (const CastMember &a = missions.act[tale::oak::BETH]; r && a.on && !strcmp(r->ch.key, "house") && fmodf(gTime, 6) < 1 / 60.f && tale::oak::house()) {
      vec3 u, v, t;
      tale::oak::house()->inside(hero.p, u), tale::oak::house()->inside(a.p, v), tale::oak::house()->inside(a.to, t);
      fprintf(stderr, "in the house: he %.1f %.1f, she %.1f %.1f, she wants to %.1f %.1f, crumb %zu of %zu, stuck %.1f\n", u.x, u.z, v.x, v.z, t.x, t.z, tale::oak::now.trail.k, tale::oak::now.trail.p.size(), a.stuck);
    }
    if (gDash.tipT > 0 && gDash.tip.compare(0, 8, "Beth is ") == 0) return;
    if (hero.veh >= 0 && q && (q->kind == tale::Step::TAKE || q->kind == tale::Step::GIVE || tale::oak::now.pot)) return void(want[K_ENTER] = fmodf(gTime, 2) < .05f);
    if (hero.veh >= 0 && tale::oak::now.dog == 5 && len(flat(tale::kerb(3130, 26).at() - hero.p)) < 13 && len(cars.v[hero.veh].v) < .8f) return void(want[K_ENTER] = fmodf(gTime, 2) < .05f);
    if (hero.veh >= 0) return;
    if (hero.mode != PM_FOOT) return;
    if (q && (q->kind == tale::Step::RIDE || q->kind == tale::Step::DRIVE) && q->slot >= 0)
      if (Vehicle *v = missions.veh(q->slot)) {
        if (len(flat(v->p - hero.p)) < 5 && fmodf(gTime, 1) < .05f) want[K_ENTER] = true;
        gDash.goalOn = true, gDash.goal = v->at({0, 0, -v->s().half.z - .8f});
      }
    vec3 to = gDash.goal;
    bool go = gDash.goalOn, slow = false, dig = false;
    if (static float idle = 0; !r && missions.cur < 0 && c.n[1] > 0)  // as on the page: the weeks until the next chapter go by
      for (int i = 0; i < (int)stories.all_.size(); i++)
        if (stories.book()[i] == &tale::oak::story() && !stories.all_[i].m.over() && !stories.ready(i) && (idle += 1 / 60.f) > 8) {
          idle = 0;
          if (const int t = stories.left(i); t > 0) weeksPass(t + 1, "You did what one does"), fprintf(stderr, "weeks: %d minutes, now %s %.1f\n", t, Env::date(gEnv.day).c_str(), gEnv.hour);
        }
    if (!r && missions.cur < 0)
      for (int i = 0; i < (int)stories.all_.size(); i++)
        if (stories.book()[i] == &tale::oak::story() && stories.ready(i)) to = stories.giver(i).at(), go = true;
        else if (stories.book()[i] == &tale::oak::story() && stories.all_[i].m.over() && !tale::oak::job) to = tale::kerb(3104, -59).at(), go = true;
    int k = tale::oak::nearest();
    if (k >= 0 && c.n[2] > 0)  // rash: Sam's drive last
      for (int i : {1, 0, 2})
        if (tale::oak::dug >> i & 1 && !tale::oak::drives[i].done) k = i;
    if (k >= 0 && (tale::oak::job || (r && !strcmp(r->ch.key, "snow") && q->kind == tale::Step::DO))) {
      const auto &d = tale::oak::drives[k];
      if (drive != k) drive = k, lane = 0, back = false;
      const int n = (int)ceilf(d.W / .62f);
      const vec3 a = d.at(-1.3f, (lane % n + .5f) * d.W / n - d.W * .5f), b = d.at(d.L + .1f, (lane % n + .5f) * d.W / n - d.W * .5f);
      to = back ? b : a, dig = back, go = true;
      static float at_ = 0;
      at_ += 1 / 60.f;
      if (len(flat(to - hero.p)) < .5f || at_ > 7) {
        at_ = 0;
        if (back) lane++;
        back = !back;
      }
    }
    if (q && q->kind == tale::Step::FIND) to = onLand(q->to.at()) + vec3{0, 0, 1.5f}, go = len(flat(to - hero.p)) > 3, mcam.yaw = go ? mcam.yaw : atan2f(q->to.z - hero.p.z, q->to.x - hero.p.x), mcam.pitch = .15f;
    const Stray &dog = tale::oak::kevin;
    if (tale::oak::now.dog == 1 || tale::oak::now.dog == 3)
      if (const float d = len(flat(dog.p - hero.p)); d < 60) to = dog.p, go = d > 2.2f && tale::oak::now.dog == 1, slow = d < 30 && c.n[2] <= 0;
    if (!go) return;
    float near_ = .55f;
    if (const Kit::Home *h = tale::oak::house(); h && k < 0) {  // through her doors: hall first, then across from the way in
      vec3 a, b;
      const bool me = h->inside(hero.p, a), it = h->inside(to, b);
      const auto roomAt = [&](vec3 q) {
        for (auto &m : h->room)
          if (q.x > m.x0 && q.x < m.x1 && q.z > m.z0 && q.z < m.z1) return &m;
        return (const Kit::Home::Room *)nullptr;
      };
      const auto *m = me ? roomAt(a) : nullptr, *n = it ? roomAt(b) : nullptr;
      if ((me || it) && !(me && it && m == n)) {
        const float x = m ? m->d : n && me ? n->d : 0;
        vec3 way = to;
        if (m) way = fabsf(a.x - m->d) > .3f ? h->at(m->d, a.y, m->right() ? m->z0 + .5f : m->z1 - .5f) : h->at(m->d, a.y, 0);
        else if (me && n) way = fabsf(a.x - x) > .25f ? h->at(x, a.y, 0) : to;
        else if (me) way = h->at(-2.2f, 0, 0);
        else way = fabsf(a.z) > .35f || a.x < -3 ? (a.x > -1.2f || fabsf(a.z) > .35f ? h->at(-2.2f, 0, 0) : h->at(1, 0, 0)) : h->at(1, 0, 0);
        near_ = len(way - to) > .01f ? .15f : .55f, to = way;
      }
    }
    if (tale::oak::now.pot)
      if (const Vehicle *v = missions.veh(0)) {  // round the front of the truck
        const vec3 f = flat(v->fwd()), n{-f.z, 0, f.x}, me = hero.p - v->p, it = to - v->p;
        const float X = v->s().half.x + 1.4f, Z = v->s().half.z + 1;
        if (dot(me, n) * dot(it, n) < 0 && fabsf(dot(me, f)) < X + 2) to = v->p + f * X + n * (dot(me, f) > X - .5f ? (dot(it, n) > 0 ? Z : -Z) : (dot(me, n) > 0 ? Z : -Z)), near_ = .2f;
      }
    const vec3 w = flat(to - hero.p);
    const float d = len(w);
    if (d > 60 && c.n[1] > 0) {
      const vec3 p = to - w / d * 25.f;
      ::W.stream(p, {0, 0, 0}, true);
      return player.toFoot(Player::freeNear(onLand(gTown.up(p + vec3{0, 1, 0})), 1e3f), atan2f(w.z, w.x));
    }
    if (d < (dig || k >= 0 ? .3f : near_)) return;
    stuck = len(player.hv) < .35f ? stuck + 1 / 60.f : std::max(0.f, stuck - .05f);
    if (stuck > .8f) stuck = 0, turn = 1.1f, side = -side;
    turn -= 1 / 60.f;
    const float yaw = atan2f(w.z, w.x) + (turn > 0 ? side * 1.15f : 0);
    mcam.yaw = lerpAng(mcam.yaw, yaw, .2f);
    want[K_UP] = fabsf(wrapPi(mcam.yaw - yaw)) < .5f, want[K_X] = slow, want[K_ACT] = dig;
    if (turn > .9f && turn < .95f) want[K_OLLIE] = true;
  }
