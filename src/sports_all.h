// ---- the games of sports.h, all together: which there are, and what of them the rest of the game calls ----
const std::vector<Fishing::Bank> &Fishing::banks() {
  static const std::vector<Bank> none, all = {{"the Forks", -577.5f, 255, PI, 1}, {"Fanshawe Lake", 5631.4f, -6700, 0, 2}};
  return Grounds::here() ? all : none;
}
static void sportsBegin() {
  sports.all = {&shinny, &freeSkate, &sled, &hoops, &tennis, &fishing, &discGolf};
  sports.kits = {Sled::draw, Tennis::draw, Fishing::draw};
  sports.fishOf = Fishing::fish, sports.discOf = DiscGolf::disc;
}
static void sportsDraw(MB &b, const Snap &s, const View &v) {
  sports.draw(b, s, v);
  if (Grounds::ice()) shinny.boots(b, v), shinny.scratches(b, v), freeSkate.scratches(b, v);
}
static void sportsMap() {  // on the map
  if (!Grounds::here()) return;
  if (Sport::on(Sport::SHINNY)) for (auto &r : Grounds::rinks()) {
    const vec3 p = xform(r.X, {r.gate(), 1, r.hw + 1.6f});
    chart.fixed.push_back({p, 0x9fd8f0, BI_SIGHT, false, r.boards ? "SHINNY, KING'S RINK" : "SKATING, VICTORIA PARK", Grounds::ice});
  }
  const auto &h = Grounds::hill();
  if (Sport::on(Sport::SLED)) chart.fixed.push_back({gTown.up({h.x, 1, h.z}), 0x9fd8f0, BI_SIGHT, false, "TOBOGGAN HILL", Sled::snowy});
  // Of the many courts only those near the middle of town, one for each park.
  std::vector<vec2> had;
  const auto court = [&](vec2 p, const char *name, bool (*open)()) {
    if (len(p) > 2600) return;
    for (vec2 q : had)
      if (len(q - p) < 120) return;
    had.push_back(p);
    chart.fixed.push_back({gTown.up({p.x, 1, p.y}), 0xe8a060, BI_SIGHT, false, name, open});
  };
  if (Sport::on(Sport::HOOPS)) for (auto &c : Grounds::courts()) court({c.x, c.z}, "BASKETBALL", [] { return gEnv.snow < .3f; });
  had.clear();
  if (Sport::on(Sport::TENNIS)) {
    for (auto &c : Tennis::courts())
      if (!c.dome) court(c.p, "TENNIS", [] { return gEnv.season != Env::WINTER; });
    for (auto &l : Grounds::locks())
      if (l.front) chart.fixed.push_back({xform(l.X, vec3{l.l + 1, 1, 0}), 0xe8a060, BI_SIGHT, false, "TENNIS, INDOORS"});
  }
  if (Sport::on(Sport::FISH)) for (auto &b : Fishing::banks()) chart.fixed.push_back({gTown.up({b.x, 1, b.z}), 0x7ab8d8, BI_SIGHT, false, "FISHING", Fishing::open});
  if (Sport::on(Sport::DISC) && !Grounds::holes().empty()) chart.fixed.push_back({Grounds::holes()[0].tee(), 0x8fd08a, BI_SIGHT, false, "DISC GOLF, RIVERS EDGE", [] { return gEnv.season != Env::WINTER; }});
}
// For tests: plays as somebody does who has played it for an evening, a stick in the left hand and one button.
static void sportsBot(Input &in) {
  static bool was = false;
  static float wait = 0, off = 0;
  static Rng r(17);
  bool a = false;
  const auto go = [&](vec2 w) { in.pad = true, in.ly = clampf(w.x, -1, 1), in.lx = clampf(w.y, -1, 1); };  // x: up the screen
  const auto human = [&](float s) { return (r.f() + r.f() + r.f() - 1.5f) * 2 * s; };
  if (sports.now == &shinny) {
    auto &m = shinny.man[0];
    const vec2 P{shinny.pk.x, shinny.pk.z}, net = shinny.goalOf(0);
    if (shinny.own == 0) {
      const float d = len(net - m.p);
      go(norm(net - m.p));
      if (m.wind > 0 ? m.wind < .6f : d < 9 && shinny.open(0, net) > .4f) a = true;
    } else {
      const vec2 to = shinny.own > 0 && shinny.own < 3 ? vec2{std::min(P.x + 4, net.x - 3), P.y > 0 ? -3.f : 3.f} : P;
      go(norm(to - m.p));
      a = shinny.own > 2 && len(P - m.blade()) < .9f && fmodf(gTime, .6f) < .1f;
    }
  } else if (sports.now == &hoops) {
    auto &m = hoops.man[0], &o = hoops.man[1];
    if (hoops.own == 0) {
      if (m.shot >= 0) a = m.shot < Hoops::UP + off;
      else if (!hoops.clear) go(vec2{-1, m.p.y > 0 ? -.3f : .3f});
      else {
        if (hoops.cover(0) < .35f || (wait -= DT) < 0) a = true, off = human(.03f), wait = 3;
        go(m.p.x > 3.4f ? vec2{1, sinf(gTime * 2)} : vec2{0, sinf(gTime * 2)});
      }
    } else {
      const vec2 to = hoops.own < 0 ? vec2{hoops.b.x, hoops.b.z} : o.p - norm(o.p) * .9f, d = to - m.p;
      if (len(d) > .2f) go(vec2{-d.x, -d.y} * 2);
      a = o.shot > .25f && o.shot < .3f;
    }
  } else if (sports.now == &tennis) {
    auto &m = tennis.man[0];
    if (tennis.st == Tennis::TOSS && tennis.server == 0) {
      a = tennis.t < 0 ? (wait -= DT) < 0 : tennis.t > Tennis::TOP - .13f + off && tennis.t < Tennis::TOP + .1f;
      if (tennis.t >= 0 && wait < 0) wait = .6f, off = human(.025f);
    } else if (tennis.st == Tennis::PLAY && tennis.by == 1) {
      vec3 p = tennis.b, v = tennis.bv;
      float s = tennis.spin;
      int n = tennis.bounces;
      for (float q = 0; q < 2.4f; q += 1 / 60.f) {
        Tennis::fly(p, v, s, 1 / 60.f);
        if (Tennis::jump(p, v, s) && ++n > 1) break;
        if (n == 1 && v.y < 0 && p.y < 1.2f) break;
      }
      const vec2 d = vec2{p.x - .42f, p.z - .7f} - m.p;
      const float k = tennis.comes(m, 1);
      if (k >= 0 && k < Tennis::SWING + off && tennis.bounces) a = true, go({.3f, tennis.man[1].p.y > 0 ? -.8f : .8f}), off = human(.03f);
      else if (len(d) > .15f) go(d * 1.5f);
    } else if (fabsf(m.p.y) > .5f) go({0, -m.p.y});
  } else if (sports.now == &fishing) {
    auto &g = fishing;
    if (g.st == Fishing::READY) a = g.t > .8f;
    else if (g.st == Fishing::BACK) a = g.power < .9f;
    else if (g.st == Fishing::WAITS) a = g.real && g.realT > .28f;
    else if (g.st == Fishing::FIGHT) a = g.tight < .72f, go({0, -g.way});
  } else if (sports.now == &discGolf) {
    auto &g = discGolf;
    if (g.turn == 0 && g.st == DiscGolf::STANDS) {
      const float d = g.toPin(0);
      a = g.t > .8f, off = clampf((d / (g.kind == 0 ? 84.f : g.kind == 1 ? 52.f : 24.f) - .22f) / .78f, .12f, .97f) + human(.03f);
    } else if (g.st == DiscGolf::DRAWS) a = g.power < off;
  } else if (sports.now == &sled) {
    a = false;
    const vec2 q = Grounds::hill().of(sled.man[0].p);
    if (sled.st == Sled::RUNS && q.x < 6) in.hit[K_UP] = fmodf(gTime, .3f) < DT;
    go({q.x > 5 ? 1.f : 0.f, clampf(wrapPi(Grounds::hill().yaw - sled.man[0].yaw) * 3, -1, 1)});
  }
  in.down[K_OLLIE] = a, in.hit[K_OLLIE] = a && !was, was = a;
}
// For tests: E in every tick on foot, F at one tick more in each round. He must always come back, and no stake may go without a game.
static struct SportHammer {
  int at = 0, step = 1, c = -1, rounds = 0, locked = 0, robbed = 0;
  long cash = 0;
  bool began = false;
  static void f(Input &in);
  static void tick();
} hammer;
void SportHammer::f(Input &in) { in.hit[K_ENTER] = hammer.c == hammer.at || hammer.c == hammer.at + 200; }
void SportHammer::tick() {
  auto &h = hammer;
  if (h.c < 0) {
    h.cash = hero.cash, gKeys.act = hero.mode == PM_FOOT, h.c = 0, h.began = false;
    return;
  }
  if (h.c == 0 && hero.cash >= h.cash) return void((h.cash = hero.cash, gKeys.act = hero.mode == PM_FOOT));  // not taken yet
  h.c++;
  h.began |= sports.now != nullptr;
  const bool home = !sports.now && hero.mode == PM_FOOT;
  if (h.c == 130 && !h.began) h.robbed++;
  if ((h.c > 130 || h.began) && home) h.c = -2;
  else if (h.c > h.at + 520) h.locked++, fprintf(stderr, "hammer: LOCKED IN with F at tick %d, dip %.2f\n", h.at, places.dipT), sports.quit(), h.c = -2;
  if (h.c == -2) {
    if (sports.pot) fprintf(stderr, "hammer: $%ld left in the hat, tick %d\n", sports.pot, h.at);
    h.c = -1, h.rounds++, h.at += h.step;
    if (h.at > 170) fprintf(stderr, "hammer: done, %d rounds, locked in %d, stake without a game %d\n", h.rounds, h.locked, h.robbed), h = SportHammer(), Sports::test = nullptr, Sports::bot = nullptr;
  }
}
static float hill_(vec3 p) { return Grounds::hill().of(p).x; }
// For the script word sport: how the others play, in figures.
static void sportsTry(int k, float s) {
  if (k == 0 && !Grounds::rinks().empty()) {
    for (size_t i = 0; i < Shinny::ladder().size(); i++) {
      Shinny g;
      g.r = Rng(5 + (uint32_t)i);
      g.gather(Grounds::rinks()[0], 6, true, 9, Shinny::ladder()[i].skill);
      int pass = 0, had = 0, had2 = 0, n = 20 * 60 * 120, was = -1;
      float fast = 0;
      for (int j = 0; j < n; j++) {
        g.run(DT);
        if (g.own >= 0) Skating::side(g.own) ? had2++ : had++;
        if (g.own >= 0 && was >= 0 && g.own != was && Skating::side(g.own) == Skating::side(was)) pass++;
        if (g.own >= 0) was = g.own;
        for (auto &m : g.man) fast = std::max(fast, m.speed());
      }
      fprintf(stderr, "shinny against %s, 20 min: darks %d, lights %d, puck %.0f%% and %.0f%% of the time, passes %d, fastest %.1f m/s\n", Shinny::ladder()[i].who, g.score[0], g.score[1], had * 100.f / n, had2 * 100.f / n, pass, fast);
    }
  } else if (k == 1 && !Grounds::courts().empty()) {
    for (size_t i = 0; i < Hoops::ladder().size(); i++) {
      Hoops g;
      g.r = Rng(9 + (uint32_t)i);
      g.take(Grounds::courts()[0], 0);
      g.man[1].look = 0, g.man[1].skill = Hoops::ladder()[i].skill, g.man[1].p = {5, 1}, g.own = 1, g.clear = true;
      int shots = 0, in[2] = {}, at[2] = {};
      float t = 0;
      bool up = false;
      while (shots < 100 && t < 3600) {
        const bool fly = g.flies;
        const int w = g.worth;
        g.alone(DT), t += DT;
        if (!up && g.flies) shots++, at[g.worth - 1]++, up = true;
        if (fly && !g.flies && up) up = false, in[w - 1] += g.fell;
        g.fell = false;
      }
      fprintf(stderr, "basketball, %s alone: near %d of %d, far %d of %d, %.0f s\n", Hoops::ladder()[i].who, in[0], at[0], in[1], at[1], t);
    }
    for (size_t i = 0; i < Hoops::ladder().size(); i++) {  // ten games against a player who is half good
      int won = 0, us = 0, them = 0;
      float t = 0;
      for (int j = 0; j < 10; j++) {
        Hoops g;
        g.r = Rng(9 + j * 7 + (uint32_t)i), g.foe = (int)i, g.match = true;
        g.take(Grounds::courts()[0], 0);
        g.man[0].p = {6.6f, 0}, g.man[1].p = {4.2f, .2f}, g.man[1].look = 0;
        g.man[0].skill = .5f, g.man[1].skill = Hoops::ladder()[i].skill;
        g.give(0), g.clear = true;
        while (g.score[0] < 11 && g.score[1] < 11 && t < 1e4f) {
          for (int q = 0; q < 2; q++) g.brain(q, DT), g.tail(g.man[q], DT);
          g.apart(), g.ball(DT), t += DT;
        }
        won += g.score[0] > g.score[1], us += g.score[0], them += g.score[1];
      }
      fprintf(stderr, "basketball, %s against one of .5: loses %d of 10, points %d to %d, %.0f s a game\n", Hoops::ladder()[i].who, won, them, us, t / 10);
    }
  } else if (k == 2 && !Tennis::courts().empty()) {
    for (size_t i = 0; i < Tennis::ladder().size(); i++) {
      Tennis g;
      g.r = Rng(3 + (uint32_t)i);
      const auto &q = Tennis::courts()[0];
      g.X = mAt({q.p.x, q.floor(), q.p.y}, q.yaw), g.court = 0;
      g.man[1].look = 0, g.man[1].skill = Tennis::ladder()[i].skill;
      int back = 0, in = 0, tried = 0, twice = 0, serves = 0, good = 0;
      Rng r(4);
      for (int j = 0; j < 200; j++) {  // drives all over the court, from behind the base line
        g.man[1].p = {Tennis::L + .5f, 0}, g.man[1].v = {0, 0}, g.man[1].swing = -1, g.man[1].wait = lerp(.55f, .10f, g.man[1].skill);
        g.st = Tennis::PLAY, g.fresh = false, g.b = {-Tennis::L, .9f, r.r(-2, 2)}, g.match = false;
        g.strike(0, {r.r(7, 10.5f), r.r(-3.4f, 3.4f)}, r.r(17, 24), .5f);
        for (float t = 0; t < 4 && g.st == Tennis::PLAY; t += DT) {
          const int by = g.by;
          g.rival(DT), g.moveSwing(1, DT), g.ball(DT);
          if (by == 0 && g.by == 1) back++;
          if (g.by == 0 && g.st == Tennis::DEAD) twice++, tried += g.man[1].swing >= 0;
          if (g.by == 1 && g.bounces == 1) {
            in += g.st == Tennis::PLAY;
            break;
          }
        }
        g.st = Tennis::DEAD, g.wait = 1;
      }
      for (int j = 0; j < 100; j++) {
        g.server = 1, g.faults = 0, g.man[1].p = g.place(1), g.b = {g.man[1].p.x - .5f, 2.6f, g.man[1].p.y};
        g.serveBall(1, 0, 0), serves++;
        for (float t = 0; t < 3 && g.fresh && g.st == Tennis::PLAY; t += DT) g.ball(DT);
        good += !g.fresh && g.st == Tennis::PLAY;
        g.st = Tennis::DEAD, g.fresh = false;
      }
      fprintf(stderr, "tennis, %s: reaches %d of 200 (swings beside %d of %d), %d of them land in, serves in %d of %d\n", Tennis::ladder()[i].who, back, tried, twice, in, good, serves);
    }
  } else if (k == 5) {  // the hill, with him near it
    for (int j = 0; j < 9; j++) {
      const bool him = j > 2;
      Sled g;
      g.r = Rng(7 + j), g.foe = him ? 0 : j;
      g.set(0, 0, j == 5 || j == 8 ? 0 : -3), g.set(1, 0, 3);
      Sled::Man &m = g.man[him ? 0 : 1];
      m.pushT = him ? 0 : lerp(.55f, .85f, Sled::ladder()[(size_t)g.foe].skill);
      float t = 0, fast = 0, air = 0;
      int push = 0;
      for (; t < 40 && hill_(m.p) < Sled::hill().line; t += DT) {
        if (him) {
          if (push < (j < 6 ? 4 : 2) && t > push * .3f) push++, m.pushT = .24f;
          m.tuck = damp(m.tuck, len(m.v) > 2.5f && j < 6 ? 1.f : 0.f, 4, DT);
          m.steer = j == 4 || j == 7 ? clampf(sinf(t * 1.6f), -1, 1) : 0;
        } else g.rival(DT);
        g.slide(m, DT, false, him ? .5f : Sled::ladder()[(size_t)g.foe].skill);
        fast = std::max(fast, len(m.v)), air += m.fly ? DT : 0;
      }
      static const char *how[] = {"straight", "weaving", "over the jump"};
      fprintf(stderr, "sled, %s%s: %.2f s, at most %.1f m/s, %.1f s in the air\n", him ? how[(j - 3) % 3] : Sled::ladder()[(size_t)j].who, him ? j < 6 ? ", lying back" : ", sitting" : "", t, fast, air);
    }
  } else if (k == 3) {
    vec3 p = hero.p;
    float yaw = 0;
    if (s < 2 && Grounds::rinks().size() > 1) {
      const auto &r = Grounds::rinks()[(size_t)s];
      p = xform(r.X, {r.gate(), 0, r.hw + 1.3f}), yaw = r.yaw - PI * .5f;
    } else if (s == 2) p = {Grounds::hill().x, 0, Grounds::hill().z}, yaw = Grounds::hill().yaw;
    else if (s >= 10 && s < 100) {
      const auto &c = Grounds::courts()[(size_t)s - 10];
      p = {c.x, 0, c.z}, yaw = c.deg * PI / 180;
    } else if (s >= 100 && s < 200) {
      const auto &q = Tennis::courts()[(size_t)s - 100];
      p = xform(mAt({q.p.x, 0, q.p.y}, q.yaw), {-9, 0, 1}), yaw = q.yaw;
    } else if (s >= 200) {
      const auto &b = Fishing::banks()[(size_t)s - 200];
      p = {b.x, 0, b.z}, yaw = b.yaw;
    }
    p.y = gTown.lift(p.x, p.z) + 1;
    W.stream(p, {0, 0, 0}, true);
    player.toFoot(onLand(p), yaw);
    mcam.yaw = cam.yaw = yaw;
  } else if (k == 6) {
    Sports::bot = s > 0 ? sportsBot : nullptr;
  } else if (k == 7) {  // the rung he stands on in every game
    for (int i = 0; i < Sport::KINDS; i++) sports.rung(i) = (int)s;
  } else if (k == 9) {  // s: ticks between two rounds
    hammer = SportHammer(), hammer.step = std::max(1, (int)s), Sports::test = SportHammer::tick, Sports::bot = SportHammer::f;
  } else if (k == 10) {  // the last one beaten, a week later again
    const auto &l = Hoops::ladder();
    const int last = (int)l.size() - 1, K = Sport::HOOPS;
    long c = hero.cash;
    sports.rung(K) = last, sports.again(K) = 0;
    sports.settle(K, l, last, true, "11 : 0", "THE HUBCAP");
    fprintf(stderr, "trophy: rung %d of %d, again in %d days, $%ld\n", sports.rung(K), last + 1, sports.again(K) - gEnv.day, hero.cash - c);
    sports.again(K) = gEnv.day, c = hero.cash;
    sports.settle(K, l, last, true, "11 : 0", "THE HUBCAP");
    fprintf(stderr, "a week later: rung %d, again in %d days, $%ld\n", sports.rung(K), sports.again(K) - gEnv.day, hero.cash - c);
    sports.again(K) = gEnv.day;
  } else if (k == 11) {  // tracks that are drawn here now, and how many it would be if they went twice as fast
    int now_ = 0, half = 0;
    for (long i = fx.oldest(); i < fx.marked; i++) {
      const Fx::Mark &m = fx.marks[i % Fx::MARKS];
      const float f = fx.filling - m.fill;
      if (m.kind > 4 && f < Fx::FILLED && len(m.a - hero.p) < 95) now_++, half += f < Fx::FILLED * .5f;
    }
    fprintf(stderr, "tracks: rate %.2f, made %ld, drawn within 95 m %d, of them new %d\n", Weather::fading(), fx.marked, now_, half);
  } else if (k == 8) {  // a week is over
    for (int i = 0; i < Sport::KINDS; i++) sports.again(i) = sports.again(i) ? gEnv.day : 0;
  } else if (k == 4) {
    static float was = -9;
    if (fabsf(gTime - was) < 1) return;
    was = gTime;
    fprintf(stderr, "sport %.0f: mode %d, he at %.1f %.1f %.1f, %.1f m/s, $%ld in the hat %ld, shinny %d:%d own %d, hoops %d:%d own %d clear %d, tennis %d:%d st %d by %d, sled %d:%d, fish %d st %d %.1f:%.1f kg, disc %d:%d st %d turn %d hole %d, rungs %d%d%d%d%d%d again %d\n", gTime, (int)hero.mode, hero.p.x, hero.p.y, hero.p.z, len(hero.v), hero.cash, sports.pot,
            shinny.score[0], shinny.score[1], shinny.own, hoops.score[0], hoops.score[1], hoops.own, hoops.clear, tennis.score[0], tennis.score[1], (int)tennis.st, tennis.by, sled.wins[0], sled.wins[1], fishing.spot, (int)fishing.st, fishing.mine, fishing.theirs, discGolf.strokes[0], discGolf.strokes[1], (int)discGolf.st, discGolf.turn, discGolf.hole, sports.rung(0), sports.rung(1), sports.rung(2), sports.rung(3), sports.rung(4), sports.rung(5), sports.again(Sport::DISC));
  }
}
