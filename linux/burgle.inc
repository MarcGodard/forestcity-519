// Script words of break-ins (src/burgle.h), included by play.inc.
//   burgle=-1  lists what could be a place, all over the city, and what every place in the table has become    burgle=k  puts him before the door of place k    burgle=k,1  its yaw is told as well
//   burgle=-2,n  n doors at random: what each says at noon, in the evening and at night    burgle=-3  before the pawnbroker    burgle=-4,k  before the k-th night watch
//   burgle=-8,fx,n  before a house where that happens when he tries the door: 1 bark, 2 light, 3 curtain, 4 cough, 5 radio, 6 steps
//   burgle=-5,k,day  signs of place k for ten nights from there on    burgle=-6,good,good..  into his bag
//   burglar=way,most  breaks in at the door before him by keys alone: 0 door, 1 window, 2 lock; takes at most so many things and walks out again (give a span)    burglog=s  where he is with it, every s seconds (give a span)
//   watchman  works the night watch he stands at by keys (give a span)
void burgleScan() {
  int n = 0;
  for (int b = 0; b < gTown.nz; b++)
    for (int a = 0; a < gTown.nx; a++)
      for (auto &h : gTown.get(a, b).house) {
        Burgle::Place p{Burgle::DEPOT, h.p[0]};
        if (Burgle::depotIn(h, p)) fprintf(stderr, "depot %.1f %.1f in %.2f back %d H %.1f kind %d %s\n", p.door.x, p.door.z, p.in, p.hasBack, h.H, h.kind, districtName(districtAt({p.door.x, 0, p.door.z})));
        for (auto &s : h.shop)
          if (Shopping::Door d; Burgle::invented(s) && Shopping::doorOf(h, s, d)) {
            Burgle::Place q{Burgle::SHOP, {d.p.x, d.p.z}};
            burgle.seat(q);
            if (!q.gone && len(flat(q.door - d.p)) < 1.5f) fprintf(stderr, "shop %.1f %.1f trade %c week %d %s, %s\n", d.p.x, d.p.z, s.trade, s.week, gTown.text(s.name), districtName(districtAt(d.p)));
          }
        if (Burgle::Place q{Burgle::SHOP, h.p[0]}; Burgle::wallFor(h, q)) fprintf(stderr, "wall %.1f %.1f in %.2f kind %d floors %d shops %d %s\n", q.door.x, q.door.z, q.in, h.kind, h.floors, (int)h.shop.size(), std::string(gMap.nameAt(q.door)).c_str());
        n++;
      }
  fprintf(stderr, "scan: %d buildings\n", n);
}
void burgleWord(const float *n) {
  const int k = (int)n[0];
  const auto to = [&](vec3 door, float in, float d) {
    ::W.stream(door, {0, 0, 0}, true);
    vec3 p = Burgle::off(door, in, -d, 0, 0);
    p.y = gTown.lift(p.x, p.z) + 1.2f;
    player.toFoot(onLand(p), in);
    player.board = false, mcam.yaw = cam.yaw = in, mcam.pitch = .05f;
  };
  if (k == -1) {
    if (n[1] == 0) burgleScan();
    for (size_t i = 0; i < burgle.all.size(); i++) {
      auto &p = burgle.all[i];
      if (!p.ready) burgle.seat(p);
      fprintf(stderr, "place %zu kind %d hint %.0f %.0f: %s door %.1f %.1f %.1f in %.2f floor %.2f back %d %s\n", i, p.kind, p.hint.x, p.hint.y, p.gone ? "NOTHING" : "ok", p.door.x, p.door.y, p.door.z, p.in, p.floor, p.hasBack, p.name.c_str());
    }
    burgle.seatPawn();
    fprintf(stderr, "pawn %s %.1f %.1f in %.2f\n", burgle.pawn.gone ? "NOTHING" : "ok", burgle.pawn.door.x, burgle.pawn.door.z, burgle.pawn.in);
    for (auto &p : burgle.watch) burgle.seat(p), fprintf(stderr, "watch %.0f %.0f: %s %.1f %.1f\n", p.hint.x, p.hint.y, p.gone ? "NOTHING" : "ok", p.door.x, p.door.z);
  } else if (k == -2) {
    const float was = gEnv.hour;
    Rng r(4);
    for (int i = 0; i < (int)n[1];) {
      const TownTile &t = gTown.get(r.i(gTown.nx), r.i(gTown.nz));
      if (t.house.empty()) continue;
      const TownHouse &h = t.house[(size_t)r.i((int)t.house.size())];
      Kit::Home o;
      if (!Kit::dwelling(h) || !Kit::homeAt(h, o)) continue;
      i++;
      for (float hour : {12.f, 20.f, 2.f}) gEnv.hour = hour, fprintf(stderr, "line %d %02.0f: %s\n", i, hour, Burgle::lineFor(o.door, h.kind == TB_HOUSE ? Burgle::H : Burgle::F).text);
    }
    gEnv.hour = was;
  } else if (k == -3) {
    if (!burgle.pawn.ready) burgle.seatPawn();
    if (!burgle.pawn.gone) to(Burgle::off(burgle.pawn.door, burgle.pawn.in, 0, 0, .9f), burgle.pawn.in, n[1] > 0 ? n[1] : 1.2f);
  } else if (k == -8) {
    Rng r((uint32_t)n[2] + 9);
    for (int i = 0; i < 200000; i++) {
      const TownTile &t = gTown.get(r.i(gTown.nx), r.i(gTown.nz));
      if (t.house.empty()) continue;
      const TownHouse &h = t.house[(size_t)r.i((int)t.house.size())];
      Kit::Home o;
      if (!Kit::dwelling(h) || h.kind != TB_HOUSE || !Kit::homeAt(h, o)) continue;
      const auto &l = Burgle::lineFor(o.door, Burgle::H);
      if (l.fx != (int)n[1]) continue;
      to({o.door.x, o.up, o.door.y}, o.yaw(), 1.3f);
      fprintf(stderr, "door with fx %d: %s\n", l.fx, l.text);
      break;
    }
  } else if (k == -7) {
    burgle.pawn = Burgle::Place{Burgle::SHOP, {n[1], n[2]}}, burgle.seatPawn();
    float s;
    vec3 d;
    const int l = gMap.nearest(burgle.pawn.door, &s, {0, 0, 0}, false, 90);
    fprintf(stderr, "pawn at %.1f %.1f: %s, %.1f m to a lane\n", burgle.pawn.door.x, burgle.pawn.door.z, burgle.pawn.gone ? "NOTHING" : gMap.nameAt(burgle.pawn.door), l < 0 ? -1.f : len(flat(gMap.at(l, s, &d) - burgle.pawn.door)));
    if (!burgle.pawn.gone) to(burgle.pawn.door, burgle.pawn.in, 9);
  } else if (k == -4) {
    auto &p = burgle.watch[(size_t)n[1]];
    if (!p.ready) burgle.seat(p);
    if (!p.gone) to(p.door, p.in, 1.4f);
  } else if (k == -5) {
    auto &p = burgle.all[(size_t)n[1]];
    if (!p.ready) burgle.seat(p);
    const int was = gEnv.day;
    for (int i = 0; i < 10; i++) {
      gEnv.day = was + i;
      const auto s = Burgle::signs(p);
      fprintf(stderr, "signs place %d day +%d: alarm %d dog %d ajar %d keen %d\n", (int)n[1], i, s.alarm, s.dog, s.ajar, s.keen);
    }
    gEnv.day = was;
  } else if (k == -6) {
    for (int i = 1; i < 7; i++)
      if (n[i] > 0) burgle.bag.push_back((int)n[i]);
    burgle.weigh();
  } else if (k >= 0 && k < (int)burgle.all.size()) {
    auto &p = burgle.all[(size_t)k];
    if (!p.ready) burgle.seat(p);
    if (p.gone) return void(fprintf(stderr, "burgle %d: nothing there\n", k));
    to(p.door, p.in, n[1] > 0 ? n[1] : 1.1f);
    burgle.keepDoors();
    fprintf(stderr, "burgle %d kind %d at %.1f %.1f yaw %.1f\n", k, p.kind, p.door.x, p.door.z, p.in * 180 / PI);
  }
}
void burgleLog(float t) {
  const Vehicle *c = nullptr;
  for (auto &u : police.u)
    if (u.on && u.law && (!c || len(cars.v[u.car].p - hero.p) < len(c->p - hero.p))) c = &cars.v[u.car];
  fprintf(stderr, "burgle t %.1f phase %d at %d way %d prog %.2f force %.2f/%.2f pins %d heard %.2f hush %.2f alarm %.1f ring %.1f in %.0f took %d bag %zu load %d/%d room %d sunk %zu walls %zu heat %.2f siege %.1f car %.0f busted %d cash %ld karma %.0f he %.1f %.1f %.1f hour %.2f tip %s big %s\n", t, burgle.phase, burgle.at,
          burgle.way, burgle.prog, burgle.force, burgle.band, burgle.pins, burgle.heard, burgle.hush, burgle.alarmT, burgle.ringing, burgle.inT, burgle.took, burgle.bag.size(), gear.load(), gear.room(), burgle.room, burgle.sunk.size(), burgle.walls.size(), hero.heat, burgle.siege,
          c ? len(c->p - hero.p) : -1.f, hero.busted, (long)hero.cash, karma.v, hero.p.x, hero.p.y, hero.p.z, gEnv.hour, gDash.tipT > 0 ? gDash.tip.c_str() : "", gDash.big.empty() ? "" : (gDash.big.front().a + ", " + gDash.big.front().b).c_str());
}
struct Thief {  // hands that know the game, on the keys of a player
  bool began = false;
  int gaveUp = 0, carried = 0;
  float stuck = 0, since = 0;
  const void *goal = nullptr;
  bool walk(vec3 to, bool *want, float near_, float dt) {
    const vec3 d = flat(to - hero.p);
    mcam.yaw = atan2f(d.z, d.x);
    if (len(d) < near_) return true;
    want[K_UP] = true, want[K_X] = true;  // on his toes
    stuck = len(flat(hero.v)) < .3f ? stuck + dt : 0;
    if (stuck > .8f) want[fmodf(stuck, 3.f) < 1.6f ? K_LEFT : K_RIGHT] = true;
    return false;
  }
  // To where a man can stand and see the thing: from there it has to be taken by keys.
  void carry(const Burgle::Item &q, int k) {
    carried |= 1 << k;
    int out = 0, tight = 0, blind = 0;
    for (float d : {.8f, 1.1f, 1.4f})
      for (int j = 0; j < 24; j++) {
        const vec3 o = flat(q.p) + yawDir(j * PI / 12) * d;
        for (float up : {0.f, .4f, .5f, .74f, .79f, .92f}) {
          const vec3 at{o.x, q.p.y - up, o.z};
          vec3 l;
          if (!Kit::homes()[(size_t)burgle.all[(size_t)burgle.at].home].inside(at, l) || l.x < .5f) { out++; continue; }
          const vec3 f = Player::freeNear(at, at.y + .5f);
          if (len(flat(f - at)) > .1f || fabsf(f.y - at.y) > .15f) { tight++; continue; }
          if (!W.clear(f + vec3{0, 1.5f, 0}, q.p + vec3{0, .25f, 0})) { blind++; continue; }
          player.toFoot(f, atan2f(q.p.z - f.z, q.p.x - f.x)), mcam.yaw = cam.yaw = hero.yaw;
          return void(fprintf(stderr, "burglar: carried to thing %d, %.1f m from it\n", k, d));
        }
      }
    fprintf(stderr, "burglar: nowhere to stand for thing %d, %s, at %.2f %.2f %.2f: %d outside, %d no room, %d out of sight\n", k, Burgle::goods()[(size_t)q.good].name, q.p.x, q.p.y, q.p.z, out, tight, blind);
  }
  void step(const float *n, bool *want, int i, float dt) {
    const bool tap = i % 20 == 0;
    if (burgle.phase == Burgle::IDLE) return void(want[K_ACT] = tap && !began);
    began = true;
    if (burgle.phase == Burgle::CHOOSE) {
      if (Burgle::wayOf(burgle.all[(size_t)burgle.at], burgle.pick) != (int)n[0]) want[K_DOWN] = tap;
      else want[K_ACT] = i % 40 == 0;
      return;
    }
    if (burgle.phase == Burgle::TASK) {
      if (burgle.way >= Burgle::LOCK) want[K_ACT] = burgle.rest <= 0 && burgle.t > .4f && fabsf(burgle.needleAt() - burgle.mark()) < burgle.width() * .5f && i % 2;
      else if (burgle.way == Burgle::DOOR) want[K_ACT] = burgle.force < burgle.band - .07f;
      else want[K_RIGHT] = burgle.rest <= 0 && burgle.force < .5f;
      return;
    }
    if (burgle.phase != Burgle::INSIDE || places.dipT >= 0) return;
    if (const auto *f = burgle.facing(); f && burgle.took < (int)n[1] && Burgle::goods()[(size_t)f->good].places <= gear.room() - gear.load()) return void(want[K_ACT] = tap);
    const Burgle::Item *best = nullptr;
    if (burgle.took < (int)n[1])
      for (auto &q : burgle.item)
        if (!q.taken && !(gaveUp >> (&q - burgle.item.data()) & 1) && fabsf(q.p.y - hero.p.y) < 2.2f && Burgle::goods()[(size_t)q.good].places <= gear.room() - gear.load() && (!best || len(flat(q.p - hero.p)) < len(flat(best->p - hero.p)))) best = &q;
    if (best != goal) goal = best, since = 0;
    since += dt;
    if (best) {
      if (since > 9 && burgle.room < 0 && !(carried >> (best - burgle.item.data()) & 1)) return carry(*best, (int)(best - burgle.item.data()));  // he knows no way round the walls of a house
      if (since > 14) gaveUp |= 1 << (best - burgle.item.data());
      if (walk(best->p, want, 1.1f, dt)) {}
      mcam.pitch = clampf(atan2f(hero.p.y + 1.5f - best->p.y - .12f, std::max(.3f, len(flat(best->p - hero.p)))), -.5f, 1.2f);
      return;
    }
    mcam.pitch = .1f;
    const auto &p = burgle.all[(size_t)burgle.at];
    if (burgle.room >= 0) {
      if (walk(burgle.world({.7f, 0, 0}), want, .6f, dt)) want[K_ACT] = tap;
    } else {
      const Kit::Home &h = Kit::homes()[(size_t)p.home];
      vec3 q, to;
      h.inside(hero.p, q);
      if (!Kit::homeOut(hero.p, to)) to = h.at(-14, 0, 0);
      walk(to, want, .15f, dt);
    }
  }
} thief;
void watchman(bool *want, int i, float dt) {
  const bool tap = i % 20 == 0;
  auto &g = burgle.guard;
  if (!g.on) return void(want[K_ACT] = tap && g.day < 0);
  if (places.dipT >= 0) return;
  if (gDash.owned()) return void(want[K_ACT] = tap);
  if (!g.in) {
    const auto &p = burgle.watch[(size_t)g.place];
    const vec3 to = g.k < (int)g.post.size() ? g.post[(size_t)g.k] : Burgle::off(p.door, p.in, -1.1f, 0, 0);
    thief.since += dt;
    if (thief.walk(to, want, 1.f, dt)) thief.since = 0;
    want[K_X] = false;
    if (thief.since > 30) thief.since = 0, player.toFoot(onLand(to + vec3{0, 1, 0}), 0), fprintf(stderr, "watchman: carried to door %d\n", g.k);
    return;
  }
  static const vec3 way_[] = {{14.9f, 0, .1f}, {1.6f, 0, 3.0f}, {.9f, 0, 0}};
  const CastMember &a = missions.act[7];
  const vec3 q = burgle.local(hero.p);
  if (g.thief && !g.met) {
    if (q.x < 14.6f) thief.walk(burgle.world({15.2f, 0, 0}), want, .4f, dt);
    else thief.walk(a.p, want, 1.5f, dt);
  } else if (g.thief) thief.walk(a.p, want, 1.f, dt);
  else thief.walk(burgle.world(g.k == 1 && q.x > 3 ? vec3{1.6f, 0, 0} : way_[std::min(g.k, 2)]), want, .5f, dt);
  want[K_X] = false;
}
