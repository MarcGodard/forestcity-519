  // Tests of src/beam.h, included by play.inc.
  static void beamWord(const Cue &c) {
    const float *n = c.n;
    if (c.what == "beam") {
      const char *no = Beam::why();
      fprintf(stderr, "beam: %s\n", no ? no : "goes");
      vec2 to{n[0], n[1]};
      if (n[2] > 0) {
        float d = 1e9f;
        for (auto &q : gTown.poi)
          if (const float e = len(q.p - vec2{n[0], n[1]}); q.kind == 1 && e < d) d = e, to = q.p;
        if (hero.riding()) cars.v[hero.veh].fuel = .2f;
        fprintf(stderr, "beam: to the gas station at %.0f %.0f\n", to.x, to.y);
      }
      if (!no) beam.begin(to);
    } else if (c.what == "tap")
      front.click = true, fprintf(stderr, "tap: armed %d at %.0f %.0f, says %s\n", chart.armed, chart.view().back(chart.cur).x, chart.view().back(chart.cur).y, chart.flash.c_str());
    else if (c.what == "beamno")
      beamNo();
    else if (c.what == "beamall") {  // everything found; first which keys do it before and after
      for (int all = 0; all < 2; all++) {
        if (all) cards.have = (1ull << Cards::N) - 1, places.tapes = TAPE_N;
        for (int ctrl = 0; ctrl < 2; ctrl++) {
          Input in;
          in.down[K_MANUAL] = in.down[K_T] = in.hit[K_T] = true, in.down[K_X] = ctrl;
          fprintf(stderr, "beamall: all found %d, control %d: %s\n", all, ctrl, Beam::keys(in) ? "goes" : "nothing");
        }
      }
    }
    else
      beamRun((int)n[0], (int)n[1], (int)n[2]);
  }
  static void beamNo() {
    const auto say = [](const char *what) {
      const char *q = Beam::why();
      const float x = hero.p.x;
      const Input was = game.in;
      const Game::Mode mode = game.mode;
      game.mode = Game::PAUSE, front.openMap(true);  // and by the keys: refused, so the click sets a pin as ever
      Input in;
      in.down[K_MANUAL] = in.down[K_X] = in.down[K_T] = in.hit[K_T] = true;
      front.steer(in, 1 / 60.f);
      const bool armed = chart.armed;
      const std::string told = chart.flash;
      front.click = true;
      Input none;
      front.steer(none, 1 / 60.f);
      fprintf(stderr, "beamno %-22s %-30s map: armed %d, says %s; the click: beam %d, moved %.0f, his mode %d\n", what, q ? q : "GOES", armed, told.c_str(), beam.on(), hero.p.x - x, (int)hero.mode);
      beam.quit(), gDash.pinOn = false, chart.flash.clear();
      game.mode = mode, game.in = was;
    };
    const Hero h = hero;
    say("on foot");
    hero.heat = 1, say("stars"), hero.heat = 0;
    hero.dead = true, say("dead"), hero.dead = false;
    hero.busted = true, say("arrested"), hero.busted = false;
    gEnv.live = true, say("online"), gEnv.live = false;
    const int cur = missions.cur;
    for (int m : {0, (int)Missions::GIG, (int)Missions::BUS}) missions.cur = m, say(m ? m == Missions::BUS ? "bus driver" : "phone job" : "story"), missions.cur = cur;
    for (auto [m, t] : {std::pair<PMode, const char *>{PM_RIDE, "passenger"}, {PM_SPORT, "sport"}, {PM_SWIM, "swimming"}, {PM_RAGDOLL, "thrown"}, {PM_ENTER, "getting in"}}) hero.mode = m, say(t), hero.mode = PM_FOOT;
    for (auto [r, t] : {std::pair<int, const char *>{Rails::COACH, "coach"}, {Rails::ROOF, "freight roof"}, {Rails::LADDER, "freight ladder"}, {(int)Fair::WHEEL, "fair wheel"}}) hero.mode = PM_RIDE, gRail.on = r, say(t), gRail.on = 0, hero.mode = PM_FOOT;
    fair.game = 0, say("stall at the fair"), fair.game = -1;
    speedway.signedIn = true, say("speedway"), speedway.signedIn = false;
    player.ground = false, say("falling"), player.ground = true;
    casino.at = 0, say("casino"), casino.at = -1;
    hero = h;
    for (int k : {VK_SEDAN, VK_HELI, VK_PLANE}) {
      const int i = cars.spawn(k, hero.p + vec3{0, .2f, 0}, hero.yaw);
      if (i < 0) continue;
      player.enter(i);
      for (int q = 0; q < 60; q++) game.advance(1 / 60.f, true);
      hero.heat = 0;
      say(VEH[k].name);
      if (k == VK_SEDAN) cars.v[i].wrecked = true, say("a wreck"), cars.v[i].wrecked = false;
      cars.v[i].p.y += 6;
      for (bool &q : cars.v[i].contact) q = false;
      say("the same, six metres up");
      player.toFoot(h.p, h.yaw), cars.remove(i);
    }
    hero = h;
  }
  static void beamRun(int n, int seed, int k) {
    static const int KIND[] = {VK_SEDAN, VK_SPORTBIKE, VK_TRUCK, VK_BMX, VK_SUV, VK_BUS, VK_COMPACT, VK_PICKUP, VK_SEMI, VK_TANK};
    Rng r(seed);
    int bad = 0, none = 0, count = 0;
    std::vector<float> off, ms;
    const long cash = hero.cash;
    const int day = gEnv.day;
    const auto still = [&](int t) {
      for (int i = 0; i < t; i++) memset(game.in.down, 0, sizeof game.in.down), game.advance(1 / 60.f, true);
    };
    std::map<int, int> on;
    const auto round = [&](const char *what) {  // who stands or drives close to his vehicle
      if (hero.veh < 0) return;
      const Vehicle &c = cars.v[hero.veh];
      const vec3 f = norm(flat(c.fwd()));
      fprintf(stderr, "beamrun   %s: %s at %.1f %.1f, health %.3f, %.1f m/s\n", what, c.s().name, c.p.x, c.p.z, c.health, len(c.v));
      for (auto &o : traffic.ob)
        if (const vec3 w = o.p - c.p; o.who != 1000 + c.id && len(flat(w)) < c.s().half.x + o.hx + 5) {
          const Traffic::Agent *a = o.who < 1000 ? &traffic.ag[o.who] : nullptr;
          fprintf(stderr, "beamrun     %d %s %.1f ahead, %.1f right, %.1f m/s, half %.1f %.1f, bus %d, car %d, foe %d\n", o.who, a ? VEH[a->kind].name : o.who < 2000 ? cars.v[o.who - 1000].s().name : "on foot", dot(w, f), dot(w, vec3{-f.z, 0, f.x}), len(o.v), o.hx, o.hz, a ? a->bus : -1, a ? a->car : -1, a ? a->foe : -1);
        }
    };
    for (int i = 0; i < n; i++) {
      const vec2 w = i & 1 ? vec2{r.r(gTown.x0, gTown.x1), r.r(gTown.z0, gTown.z1)} : vec2{r.r(-4500, 4500), r.r(-4500, 4500)};  // every second one in town
      if (hero.riding()) {
        const int was = hero.veh;
        if (Vehicle *t = cars.mate(cars.v[was])) cars.remove(t->id);
        player.toFoot(hero.p, 0), cars.remove(was);
      }
      if (hero.mode != PM_FOOT) W.stream(startAt(), {0, 0, 0}, true), player.toFoot(startAt(), 0);  // the walk before has ended in a river
      hero.heat = 0, hero.hp = 1, hero.dead = hero.busted = false, missions.cur = -1;
      const int kind = KIND[i % 10];
      if (k) {
        int c = cars.spawn(kind, hero.p + vec3{0, .3f, 0}, hero.yaw);
        for (auto &o : cars.v)
          if (c < 0 && !o.his) cars.remove(o.id), c = cars.spawn(kind, hero.p + vec3{0, .3f, 0}, hero.yaw);
        if (c < 0) continue;
        if (kind == VK_SEMI && i % 20 > 9) cars.hang(c);
        player.enter(c);
      }
      const float hour = gEnv.hour;
      const vec3 from = hero.p;
      double most = 0;
      beam.begin(w);
      int pics = 0;
      float sound = 1;  // how whole it is as he lands: what hit it before he left is no fault of the place
      for (; beam.on() && pics < 900; pics++) {
        const double a = now();
        const float whole = hero.veh >= 0 ? cars.v[hero.veh].health : 1;
        const bool dark = beam.ph == Beam::DARK;
        game.advance(1 / 60.f, true);
        most = std::max(most, now() - a);
        if (hero.veh >= 0 && cars.v[hero.veh].health < whole) round(fmt("hurt in phase %d", (int)beam.ph).c_str());
        if (!dark && beam.ph == Beam::DARK && k) round("lands"), sound = hero.veh >= 0 ? cars.v[hero.veh].health : 1;
      }
      count++;
      std::string why;
      const vec3 p = hero.p;
      const float d = len(flat(p - vec3{w.x, 0, w.y}));
      if (len(flat(p - from)) < 1 && d > 60) none++, why += " stayed";
      off.push_back(d), ms.push_back((float)(most * 1000));
      const TownClass at = gTown.at(p.x, p.z);
      on[at]++;
      if (!Beam::within(p.x, p.z, 0)) why += " outside";
      if (gTown.wet(p.x, p.z) || waterY(p.x, p.z) > p.y + .3f) why += " water";
      if (Beam::rails(p, 3.2f)) why += " rails";
      if (W.ray(p + vec3{0, 1, 0}, {0, 1, 0}, 40, true) < 39.9f && !k) why += " roof";
      if (fabsf(p.y - gTown.lift(p.x, p.z)) > .8f) why += fmt(" height %.1f", p.y - gTown.lift(p.x, p.z));
      if (hero.cash != cash) why += " cash";
      if (const long held = recd.count - recd.oldest(); held > 300) why += fmt(" the recording goes %ld ticks back, over the leap", held);
      if (gEnv.day != day || fabsf(gEnv.hour - hour) > .05f) why += fmt(" clock %.3f", gEnv.hour - hour);
      float best = 0;
      if (!k) {
        if (hero.mode != PM_FOOT) why += fmt(" mode %d", (int)hero.mode);
        if (at == TC_ROAD) why += " in the road";
        if (!Player::roomAt(p)) why += " no room";
        for (int a = 0; a < 4 && best < 5; a++) {  // four ways, on his own feet
          player.toFoot(p, a * PI / 2), hero.v = player.hv = {0, 0, 0};
          mcam.yaw = a * PI / 2;
          for (int t = 0; t < 270; t++) game.in.down[K_UP] = true, mcam.yaw = a * PI / 2, game.advance(1 / 60.f, true);
          best = std::max(best, len(flat(hero.p - p)));
          still(5);
        }
        if (best < 3) why += " stuck";
      } else if (hero.veh < 0)
        why += fmt(" out of it, mode %d", (int)hero.mode);
      else {
        Vehicle &c = cars.v[hero.veh];
        if (c.up().y < .9f) why += " tipped";
        if (c.health < sound - .0005f) why += fmt(" hurt on arrival, %.3f to %.3f", sound, c.health);
        still(60);
        
        if (len(flat(c.p - p)) > .6f || len(c.v) > .4f) why += fmt(" rolled %.1f m, %.1f m/s", len(flat(c.p - p)), len(c.v));
        float s;
        vec3 dir;
        const int l = gMap.nearest(p, &s, c.fwd(), false, 4);
        if (l >= 0) gMap.at(l, s, &dir), dot(dir, c.fwd()) < .94f && at == TC_ROAD ? void(why += fmt(" %.0f degrees across the lane", acosf(dot(dir, c.fwd())) * 57.3f)) : void();
        else if (at != TC_LOT) why += " no lane";
        for (int way : {K_UP, K_DOWN}) {
          const vec3 q = hero.p;
          for (int t = 0; t < 300 && hero.veh >= 0; t++) game.in.down[way] = true, game.advance(1 / 60.f, true);
          best = std::max(best, len(flat(hero.p - q)));
          still(5);
          if (best > 6) break;
        }
        if (best < 3) why += " stuck", round("stuck");
      }
      bad += !why.empty();
      fprintf(stderr, "beamrun %3d %-11s to %7.0f %7.0f lands %7.0f %7.0f, %5.0f m off, class %d, moves %4.1f m, worst picture %5.0f ms%s%s\n", i, k ? VEH[kind].name : "on foot", w.x, w.y, p.x, p.z, d, (int)at, best, most * 1000, why.empty() ? "" : "  BAD", why.c_str());
    }
    std::sort(off.begin(), off.end()), std::sort(ms.begin(), ms.end());
    std::string s;
    for (auto &q : on) s += fmt(" %d:%d", q.first, q.second);
    if (count) fprintf(stderr, "beamrun RESULT %s: %d places, %d bad, %d stayed; off median %.0f m, 90%% %.0f, most %.0f; worst picture median %.0f ms, most %.0f; classes%s\n", k ? "wheels" : "foot", count, bad, none, off[count / 2], off[count * 9 / 10], off.back(), ms[count / 2], ms.back(), s.c_str());
  }
