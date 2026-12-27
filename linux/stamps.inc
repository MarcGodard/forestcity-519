// Scripted starts beside the real thing. Only play earns a stamp.
void stampWord(const Cue &c) {
  const float *n = c.n;
  if (c.what == "first") {
    const auto stand = [](vec3 p, float yaw) {
      ::W.stream(p, {0, 0, 0}, true);
      player.toFoot(p, yaw);
      mcam.yaw = cam.yaw = yaw;
    };
    sports.bet = 0;
    switch ((int)n[0]) {
      case Stamps::PEDAL: stamps.book.cycled = 990; break;
      case Stamps::RED: {
        float best = 1e9f, yaw = 0;
        vec3 p;
        for (const Lane &l : gMap.lane) {
          if (l.link || l.len < 35 || l.n1 < 0 || !gMap.node[l.n1].signal || gMap.lamp(l, gTime) != SG_RED || gMap.lamp(l, gTime + 12) != SG_RED) continue;
          if (len(l.p.back() - hero.p) > best) continue;
          best = len(l.p.back() - hero.p);
          vec3 f;
          p = gMap.at((int)(&l - gMap.lane.data()), l.len - 5, &f);
          yaw = atan2f(f.z, f.x);
        }
        if (best < 1e8f) stand(p + vec3{0, .3f, 0}, yaw);
        break;
      }
      case Stamps::TALBOT:
        lowBridge.rest = 0;
        for (const auto &r : gTown.rail) {
          if (!r.low()) continue;
          vec3 p = r.mid(), d;
          p.y = gTown.lift(p);
          float s = 0;
          const int k = gMap.nearest(p, &s);
          if (k < 0) continue;
          p = gMap.at(k, s, &d);
          const float sign = n[1] ? -1 : 1;
          stand(p - d * (18 * sign) + vec3{0, .25f, 0}, atan2f(d.z * sign, d.x * sign));
          fprintf(stderr, "low: %s at %.1f %.1f facing %.0f, room %.2f\n", gMap.road[gMap.lane[k].road].name, p.x, p.z, hero.yaw * 57.3f, r.room);
          break;
        }
        break;
      case Stamps::GRIND: {
        if (hero.mode != PM_BOARD) break;
        for (int j : ::W.railList(hero.p, 75)) {
          const Rail &q = ::W.rails[j];
          if (q.total < 4) continue;
          vec3 d, p = q.at(1, &d);
          if (fabsf(d.y) > .25f || len(p - hero.p) > 75) continue;
          sk8.pos = p + vec3{0, .33f, 0}, sk8.vel = d * 5.f, sk8.yaw = atan2f(d.z, d.x);
          sk8.st = SK_AIR, sk8.airT = .1f;
          fprintf(stderr, "rail above %.1f %.1f, length %.1f\n", p.x, p.z, q.total);
          break;
        }
        break;
      }
      case Stamps::POLE: {
        float best = 160;
        vec3 p;
        for (auto &t : ::W.tile)
          if (t->state == Tile::LIVE)
            for (int i = t->prop0; i < t->prop0 + t->nprop; i++)
              if (const Prop &q = ::W.props[i]; !q.broken && isPole(q.kind) && len(q.p - hero.p) < best && wiredPole(q.p))
                best = len(q.p - hero.p), p = q.p;
        if (best < 160) stand(p + vec3{-6, .8f, 0}, 0);
        break;
      }
      case Stamps::BELOW:
        for (auto &a : police.a) {
          if (!a.on || a.role == AR_THUG || len(a.p - hero.p) > 50) continue;
          const int k = gMap.nearest(a.p);
          const int r = k >= 0 ? gMap.lane[k].road : -1;
          fprintf(stderr, "span: %.1f m away, %.1f above, road %d bridge %d, over swimmer %.1f\n", len(flat(a.p - hero.p)), a.p.y - hero.p.y, r,
                  (size_t)r < gTown.road.size() && gTown.road[r].bridge(), ::W.ground(hero.p.x, hero.p.z, a.p.y + 1).y - hero.p.y);
        }
        break;
      case Stamps::DISC:
        if (discGolf.match && n[1]) {
          discGolf.hole = (int)Grounds::holes().size() - 1;
          discGolf.strokes[0] = 3 * discGolf.hole, discGolf.strokes[1] = 4 * discGolf.hole;
          discGolf.tee();
        } else if (!Grounds::holes().empty()) stand(Grounds::holes()[0].tee() + vec3{0, .3f, 0}, 0);
        break;
      case Stamps::BUS: {
        auto &b = missions.bus;
        if (hero.veh < 0 || missions.cur != Missions::BUS || b.stops.empty() || !missions.busNext((int)b.stops.size() - 1)) break;
        Vehicle &v = cars.v[hero.veh];
        const vec3 d = missions.mark[1], p = missions.mark[0] - d * v.s().door.x;
        ::W.stream(p, {0, 0, 0}, true);
        v.q = qaxis({0, 1, 0}, -atan2f(d.z, d.x)), v.p = p + vec3{0, .35f, 0}, v.v = v.w = {0, 0, 0};
        fprintf(stderr, "last stop: %s on %s\n", b.stops.back().name.c_str(), b.name.c_str());
        break;
      }
      case Stamps::FARE:
        if (n[1] > 0) BusTake::ride("2", 12, n[1], 0);
        else BusTake::hop("first40", 12, "2");
        break;
      case Stamps::LAP_TIME:
        OvalTake::sign(12, false);
        OvalTake::until(100, [] { return speedway.lap > 0; });
        OvalTake::tell("open laps");
        break;
      case Stamps::PEW: {
        if (const auto *q = Deeds::nearest(12)) {
          deeds.prayed = 0;
          ::W.stream(Deeds::door(*q), {0, 0, 0}, true);
          deeds.find(q);
          const auto &a = deeds.at;
          if (a.built && a.c.open) {
            const auto &d = a.c.door[0];
            stand(a.spot(d.p - d.n * (d.in + 1.1f), Kit::Church::FL + .2f), 0);
          } else stand(Deeds::door(*q), 0);
        }
        break;
      }
      case Stamps::TRAIN:
      case Stamps::FREIGHT: {
        if (!trains.built) trains.build();
        const bool coach = (int)n[0] == Stamps::TRAIN;
        gEnv.lag = 0;
        for (int k = 0; k < 1440; k++) {
          const float h = k / 60.f;
          trains.table(h);
          for (int i = 0; i < trains.runs; i++) {
            const auto &q = trains.run[i];
            if (q.kind != (coach ? Trains::COACHES : Trains::FREIGHT) || fabsf(q.v) > .1f || (coach && Rails::entry(q).no == 83)) continue;
            const auto a = Rails::axes(q, q.locos + q.cars / 2);
            const vec3 p = a.at({0, .5f, 2.6f});
            if (len(flat(p)) > 12000 || fabsf(p.y - gTown.lift(p)) > 2) continue;
            gEnv.hour = h;
            stand(p, atan2f(a.f.z, a.f.x));
            fprintf(stderr, "by train %d at %.3f\n", q.id, h);
            return;
          }
        }
        break;
      }
      case Stamps::DAWN: stamps.night = gEnv.day, stamps.clock = gEnv.day * 24. + gEnv.hour; break;
      case Stamps::FOOD: karma.box = true; break;
      case Stamps::TAPE: {
        int i = std::min((int)n[1], TAPE_N - 1);
        if (i < 0) break;
        if (places.tape[i]) places.tapes--, places.tape[i] = false;
        stand(TAPES[i], 0);
        fprintf(stderr, "tape %d at %.1f %.1f %.1f\n", i, TAPES[i].x, TAPES[i].y, TAPES[i].z);
        break;
      }
      case Stamps::BELL: stand(xform(Waters::engine(), {0, .2f, 1.8f}), 0); break;
      case Stamps::FLIGHT:
        if (hero.veh >= 0) cars.v[hero.veh].p.y += 115;
        break;
    }
  } else if (c.what == "book") {
    if (n[0] == -7) {
      // Time the checks here, without changing his book or waiting for the renderer.
      Stamps trial = stamps;
      trial.live = true;
      constexpr int ticks = 120000;
      const double start = now();
      for (int i = 0; i < ticks; i++) trial.step(DT);
      const double elapsed = now() - start;
      fprintf(stderr, "stamp checks: mode %d, %.3f us per tick at %.0f Hz, %d streets, %d stamps\n", (int)hero.mode, elapsed * 1e6 / ticks, 1. / DT, trial.driven, trial.count);
    } else if (n[0] == -6) {
      for (int j = 0; j < Stamps::N; j++) {
        const auto &a = Stamps::print(j);
        if (ink.wrap(FN_BODY, 17, a.line, 279).size() > 2 || ink.wrap(FN_BODY, 19, a.line, 354).size() > 3 ||
            (a.hint && ink.wrap(FN_BODY, 19, a.hint, 354).size() > 3)) fprintf(stderr, "compatibility: long line on stamp %d\n", j);
      }
      // A tagged local save and the same file as a reader without the extra fields sees it.
      struct Earlier : SaveData {
        void each(SaveIn &v) { SaveData::each(v, false); }
      } before;
      Tag tag{"local", {"a123456789012345"}}, loaded;
      SaveData d = saves.take(), back;
      d.book.streets.resize(16384, 'f');
      d.book.dial[95] = 2209, d.book.eaten = 1;
      const auto s = Saves::text(d, tag);
      const bool full = Saves::parse(s, back) && Saves::lines(s, loaded) && Saves::text(back, loaded) == s;
      const auto shared = Saves::text(d, Tag(), false);
      d.book = {};
      const bool old = Saves::lines(s, before) && Saves::text(before, Tag(), false) == shared && Saves::text(d, Tag(), false) == shared;
      fprintf(stderr, "compatibility: local online %s, earlier reader and shared fields %s\n", full ? "ok" : "FAIL", old ? "ok" : "FAIL");
    } else if (n[0] == -5) {
      gDash.line.clear(), gDash.big.clear();
    } else if (n[0] == -4) {
      SaveData d;
      if (Saves::parse(Saves::text(saves.take()), d)) saves.apply(d);
      fprintf(stderr, "book again: old %d pending %zu fish %d+%d\n", stamps.old, stamps.pending.size(), stamps.book.fish, stamps.book.moreFish);
    } else if (n[0] == -3) {
      SaveData d, back;
      d.day = gEnv.day, d.hour = gEnv.hour, d.tapes = d.jumps = d.cards = 1;
      d.armour = 1, d.oval = 24, d.busCoin = 1, d.karma = 35, d.shifts = 1, d.prayed = d.day - 1;
      d.sport[Sport::FISH * 4 + 3] = 1776, d.sport[Sport::TENNIS * 4 + 1] = 1;
      d.trades[Trades::BINS] = 1;
      if (!Stories::book().empty()) d.tales.push_back(std::string(Stories::book().front()->key) + " n=99 day=20000 told=0");
      const std::string old = Saves::text(d, Tag(), false);
      if (Saves::parse(old, back)) saves.apply(back);
      fprintf(stderr, "book old: old %d pending %zu fish %d+%d shared %s\n", stamps.old, stamps.pending.size(), stamps.book.fish, stamps.book.moreFish, old.find("\nstamps ") == std::string::npos ? "ok" : "FAIL");
    } else if (n[0] == -2) {
      vec3 p{gTown.x1 + EdgeAt::END - 5, 0, 0};
      p.y = gTown.lift(p);
      ::W.stream(p, {0, 0, 0}, true);
      player.toFoot(onLand(p + vec3{0, 1, 0}), 0);
      mcam.yaw = cam.yaw = 0;
    } else if (n[0] < 0) {
      SaveData d = saves.take(), back;
      const std::string text = Saves::text(d), shared = Saves::text(d, Tag(), false);
      const bool good = Saves::parse(text, back) && Saves::text(back) == text && shared.find("\nstamps ") == std::string::npos && shared.find("\ntarts_eaten ") == std::string::npos;
      fprintf(stderr, "figures: %.3f s highest %.1f jump %.1f nights %d streets %d/%d in %zu digits, local %zu shared %zu, tarts eaten %d, replay %d\n", d.secs, d.book.highest, d.book.longest, d.book.nights, stamps.driven, stamps.named, d.book.streets.size(), text.size(), shared.size(), d.book.eaten, game.mode == Game::REPLAY);
      fprintf(stderr, "book: %d stamps, save %s, outside %.2f, queued %zu, age %.2f, mode %d, day %d:", stamps.count, good ? "ok" : "FAIL", gTown.outside(hero.p), stamps.pending.size(), stamps.age, (int)hero.mode, gEnv.day);
      for (int j = 0; j < Stamps::N; j++)
        if (stamps.has(j)) fprintf(stderr, " %d", j);
      fprintf(stderr, "\nbook detail: %.1f %.1f %.1f, cycled %.2f swum %.2f bus %.2f red %.2f poles %d fish %d air %.2f | %s | %s | %s\n", hero.p.x, hero.p.y, hero.p.z, stamps.book.cycled, stamps.book.swum, stamps.book.bus, stamps.book.lights, stamps.book.poles, stamps.book.fish, R.night.aurora, gDash.task.c_str(), gDash.line.empty() ? "" : gDash.line.front().text.c_str(), gDash.big.empty() ? "" : gDash.big.front().a.c_str());
    } else {
      Stamps::Book b;
      for (int j = 0; j < Stamps::N && j < (int)n[0]; j++) b.day[(j * 7 + 42) % Stamps::N] = Env::dayOf(2026, 6, 2) + j;
      stamps.load(b);
    }
  } else if (c.what == "figures") {
    if (n[1]) {
      auto &b = stamps.book;
      b.dial[ST_GUTTER] = 790, b.driving[VK_TRUCK] = 700;
      b.cycled = 1634, b.swum = 320, b.bus = 945, b.lights = 780, b.longest = 22.5f;
      b.nights = 2, b.poles = 7, b.fish = 12;
      front.tally.secs = 19368;
    }
    game.mode = Game::PAUSE, front.openPause(), front.go(Front::STATS), front.opt = (int)n[0];
  }
}
