// The words of fire.h and trades_fire.inc for play.inc, inside struct Take.
//   halls  every fire station of the pack, and where a pumper stands before it with its nose to the street: rows for trades_places.inc
static void halls() {
  const vec3 H = VEH[VK_PUMPER].half;
  int n = 0;
  for (auto &q : gTown.poi) {
    if (q.kind != 5) continue;
    n++;
    std::vector<const TownHouse *> near_;
    for (int b = gTown.iz(q.p.y - 60); b <= gTown.iz(q.p.y + 60); b++)
      for (int a = gTown.ix(q.p.x - 60); a <= gTown.ix(q.p.x + 60); a++)
        for (auto &h : gTown.get(a, b).house) near_.push_back(&h);
    const TownHouse *hall = nullptr;
    float D = 45;
    for (auto *h : near_) {
      float d = 1e9f;
      bool in = false;
      for (size_t i = 0, j = h->p.size() - 1; i < h->p.size(); j = i++) {
        const vec2 e = h->p[i], f = h->p[j], u = f - e;
        d = std::min(d, len(q.p - e - u * sat(dot(q.p - e, u) / std::max(.01f, dot(u, u)))));
        if ((e.y > q.p.y) != (f.y > q.p.y) && q.p.x < (f.x - e.x) * (q.p.y - e.y) / (f.y - e.y) + e.x) in = !in;
      }
      if (in) d = 0;
      if (h->kind == TB_HOUSE || h->kind == TB_SHED) d += 25;
      if (d < D) D = d, hall = h;
    }
    if (!hall) {
      printf("hall %.0f %.0f %s: no building\n", q.p.x, q.p.y, gTown.text(q.name));
      continue;
    }
    float turn = 0;
    for (size_t i = 0, j = hall->p.size() - 1; i < hall->p.size(); j = i++) turn += hall->p[j].x * hall->p[i].y - hall->p[i].x * hall->p[j].y;
    struct Best {
      float cost;
      vec2 p;
      float yaw, way;
    };
    std::vector<Best> all;
    bool soft = false;  // the pack knows no apron before some halls: then over its grass
  again:
    Yardage y;
    y.survey(q.p, soft);
    for (size_t i = 0, j = hall->p.size() - 1; i < hall->p.size(); j = i++) {
      const vec2 e = hall->p[j], u0 = hall->p[i] - e;
      const float L = len(u0);
      if (L < 4) continue;
      const vec2 u = u0 * (1 / L), v = vec2{u.y, -u.x} * (turn > 0 ? 1.f : -1.f);
      for (float s = 2; s <= L - 2; s += 1)
        for (float off : {1.6f, 3.f, 5.f}) {
          const vec2 m = e + u * s + v * (H.x + off);
          bool ok = true;
          int hard = 0, of = 0;
          for (float x = -H.x - .3f; x <= H.x + 4 && ok; x += .8f)
            for (float z = -H.z - .3f; z <= H.z + .3f; z += .55f) {
              const vec2 w = m + v * x + u * z;
              const TownClass c = gTown.at(w.x, w.y);
              ok = ok && y.at(w.x, w.y) && (c != TC_ROAD || x > H.x);
              hard += c == TC_LOT || c == TC_YARD || c == TC_PAVED || c == TC_WALK || c == TC_GRAVEL || c == TC_APRON, of++;
            }
          if (!ok || (!soft && hard < of * .6f)) continue;
          const float w = y.way(m + v * (H.x + 1), 1, [&](vec2 k) { return gTown.at(k.x, k.y) == TC_ROAD && gMap.nearest({k.x, gTown.lift(k.x, k.y), k.y}, nullptr, {0, 0, 0}, false, 5) >= 0; });
          if (w < 0) continue;
          all.push_back({w + off * 2 + fabsf(s - L * .5f) * .2f + (of - hard) * .5f, m, atan2f(v.y, v.x) * 57.29578f, w});
        }
    }
    std::sort(all.begin(), all.end(), [](const Best &a, const Best &b) { return a.cost < b.cost; });
    if (all.empty() && !soft) {
      soft = true;
      goto again;
    }
    if (all.empty()) printf("hall %.1f %.1f %s: nowhere to stand (house kind %d, %zu corners, %.0f m off)\n", q.p.x, q.p.y, gTown.text(q.name), hall->kind, hall->p.size(), D);
    else printf("    {{%.1ff, %.1ff}, %.1ff},  // %s, %.0f m to the road, of %zu%s\n", all[0].p.x, all[0].p.y, all[0].yaw, gTown.text(q.name), all[0].way, all.size(), soft ? ", GRASS" : "");
    fflush(stdout);
  }
  printf("halls: %d\n", n);
}
//   blaze=kind,ahead,right  something burns, -1 no more: 0 a car (the last thing put, if it was one), 1 a dumpster, 2 grass, 3 the wall he looks at, 4 a smashed car
//   firecall=k  as if E had been pressed in the pumper: a call of kind k, -1 any    fireto=m  the truck of the call to m metres before what burns, on its lane
//   hose=k  he has the hose of the nearest pumper in his hands, on its left (-1) or right side    fireplay=1  aims at the hottest place and holds the button (give a span)
//   firelog=s  fires, water, engine and crew, every s seconds (give a span)
static Vehicle *nearestPumper() {
  Vehicle *b = nullptr;
  for (auto &c : cars.v)
    if (Fires::pumps(c) && (!b || len(c.p - hero.p) < len(b->p - hero.p))) b = &c;
  return b;
}
static void blaze_(int kind, float ahead, float right, int put) {
  if (kind < 0) return fires.clear();
  const vec3 f = yawDir(hero.yaw), p = onLand(hero.p + f * ahead + vec3{-f.z, 0, f.x} * right + vec3{0, 1, 0});
  if (kind == Fires::CAR || kind == Fires::SMASH) {
    const int i = put >= 0 && cars.v[put].on ? put : cars.nearest(p, 30, [](const Vehicle &c) { return c.id != hero.veh && c.kind != VK_PUMPER; });
    if (i >= 0) fires.light(kind, cars.v[i].p, .8f, i);
  } else if (kind == Fires::HOUSE) {
    const vec3 o = hero.p + vec3{0, 1.7f, 0};
    const float t = ::W.ray(o, f, 60);
    if (t < 60) fires.light(kind, o + f * t, .8f, -1, f * -1.f);
  } else
    fires.light(kind, p, .8f, -1, f * -1.f);
}
static void fireTo(float m) {
  Vehicle *c = hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
  if (!c || trades.as != Trades::FIRE) return void(fprintf(stderr, "fireto: no call\n"));
  float s;
  const int l = gMap.nearest(trades.alarm.at, &s, {0, 0, 0}, false, 30);
  if (l < 0) return;
  ::W.stream(trades.alarm.at, {0, 0, 0}, true);
  vec3 d;
  const vec3 p = gMap.at(l, std::max(2.f, s - m), &d);
  place(*c, {p.x, p.z}, atan2f(d.z, d.x)), hero.p = c->p, mcam.yaw = c->yaw();
}
static void takeHose(int side) {
  if (Vehicle *c = nearestPumper()) {
    player.toFoot(onLand(c->at({-.1f, .6f, side < 0 ? -2.1f : 2.1f})), c->yaw());
    gHose = HoseHeld(), gHose.held = true, gHose.car = c->id, gHose.gen = c->gen, gHose.side = side < 0 ? -1.f : 1.f;
    fires.was_ = hero.weapon, hero.weapon = WP_FISTS, c->engine = true;
  }
}
static void firePlay(bool *want, Input &in) {
  vec3 to, from = hero.p + vec3{0, 1.4f, 0};
  float hot = 0;
  for (auto &b : fires.all)
    for (auto &q : b.s)
      if (q.heat > hot) hot = q.heat, to = fires.at(b, q);
  if (hot <= 0) return;
  const bool cab = hero.veh >= 0;
  if (cab) from = cars.v[hero.veh].at(CarBuild::pumpGun());
  const vec3 g = to - from;
  const float L = std::max(1.f, len(flat(g))), V = cab ? 36 : 25, up = atan2f(g.y, L) + .5f * asinf(clampf(9.8f * L * (1 + .02f * L) / (V * V), 0, 1));
  static float a = 0, b = 0;  // by eye: a little higher when it falls short
  static vec3 was;
  if (len(was - from) > 1) a = b = 0, was = from;
  for (auto &j : fx.jets)
    if (j.wet && len(Fx::ago(j, 0).p - from) < 3) {
      const vec3 l = j.land - from;
      a = clampf(a + .02f * (atan2f(g.y, L) - atan2f(l.y, len(flat(l))) + .5f * clampf((L - len(flat(l))) / L, -.3f, .3f)), -.3f, .4f), b = clampf(b + .02f * wrapPi(atan2f(g.z, g.x) - atan2f(l.z, l.x)), -.3f, .3f);
    }
  mcam.yaw = lerpAng(mcam.yaw, atan2f(g.z, g.x) + b, .15f), mcam.pitch = lerp(mcam.pitch, -up - a, .15f), mcam.freeT = 2;
  want[K_FIRE] = true;
  if (!cab && L > 16) want[K_UP] = true;
  (void)in;
}
//   echo=ahead,right  another player whose pumper does all that the nearest one does, that far beside it (give a span)
static void echo(float ahead, float right) {
  const Vehicle *c = nearestPumper();
  if (!c) return;
  net.phase = Net::IN, net.entered = false;
  const bool fresh = !net.guest.count(0);
  Net::Guest &g = net.guest[0];
  if (fresh) Net::dress(g, Js::read("{\"outfit\":0,\"hair\":0,\"karma\":0}"));
  const vec3 f = yawDir(c->yaw()), d = f * ahead + vec3{-f.z, 0, f.x} * right;
  Net::Pose q;
  q.t = Net::real(), q.p = onLand(hero.p + d + vec3{0, 1, 0}), q.mode = PM_FOOT, q.yaw = hero.yaw;
  q.sk = walkSkel(q.p, q.yaw, 0, 0, 0, 0, false, g.look, 0);
  q.car = true, q.veh = game.cur.veh_[c->id], q.carP = c->p + d, q.carQ = c->q, q.carV = c->v;
  g.was.assign(1, q), g.off = 0, g.heard = Net::real();
}
//   enginefor=ahead,flames  somebody else calls an engine, see Fires::call()
//   crewhit=k,hard  knocks man k of the crew down (hard 1: he does not get up by himself)
static void crewHit(int k, bool hard) {
  Fires::Engine::Man &m = fires.e.man[std::clamp(k, 0, 2)];
  if (!fires.body(m)) return void(fprintf(stderr, "crewhit: nobody\n"));
  life.hit(m.npc, life.npc[m.npc].p + vec3{0, 1, 0}, vec3{4, 1.5f, 1}, hard ? 2.f : .1f);
}
static void fireLog(float t) {
  std::string s = fmt("fire %.1f at %.0f %.0f", t, hero.p.x, hero.p.z);
  static const char *K[] = {"car", "bin", "grass", "house", "smash", "open"};
  for (auto &b : fires.all) s += fmt(" | %s heat %.2f fuel %.2f cold %.1f %.0f m%s", K[b.kind], b.heat(), b.fuel(), b.cold, len(b.p - hero.p), b.his ? " his" : "");
  if (const Vehicle *c = nearestPumper()) s += fmt(" | pumper %.0f m v %.1f used %.2f open %.2f siren %d hp %.2f up %.2f", len(c->p - hero.p), len(c->v), c->used, c->jet[0], c->siren, c->health, c->up().y);
  for (auto &j : fx.jets) s += fmt(" | jet lands %d after %.2f s, %.1f m", j.wet, j.cut, len(j.land - Fx::ago(j, 0).p));
  const auto &e = fires.e;
  static const char *S[] = {"on its way", "drives", "gets out", "works", "packs", "goes home"};
  if (e.on) {
    s += fmt(" | engine %s %.0f of %.0f s", S[e.st], e.t, e.eta);
    if (const Vehicle *c = fires.truck()) s += fmt(" at %.0f %.0f, %.0f m from it, v %.1f jams %d", c->p.x, c->p.z, len(flat(c->p - e.to)), len(c->v), e.pilot.jams);
    for (auto &m : e.man)
      if (const auto *n = fires.body(m)) s += fmt(" man %.1f %.1f stuck %.1f", n->p.x, n->p.z, m.stuck);
    s += fmt(" post %.1f %.1f", fires.post.x, fires.post.z);
  }
  if (e.on && e.st == Fires::Engine::AWAY && e.t > e.eta) {  // why it does not appear
    int n[6] = {};
    for (size_t i = 1; i < e.way.size(); i++)
      for (float k = 0, L = len(e.way[i] - e.way[i - 1]); k < L; k += 12) {
        const vec3 p = e.way[i] - (e.way[i] - e.way[i - 1]) * (k / L);
        const float d = len(p - hero.p);
        n[d > 330 ? 0 : d < 90 ? 1 : !tileReady(p) ? 2 : !unseen(p, 90) ? 3 : cars.nearest(p, 9) >= 0 ? 4 : 5]++;
      }
    s += fmt(" | way %.0f m: far %d near %d no ground %d seen %d taken %d free %d, room %d", Fires::wayLen(e.way), n[0], n[1], n[2], n[3], n[4], n[5], police.room());
  }
  for (auto &c : cars.v)
    if (c.on && c.hitV > 5 && c.hitT < 60 && len(c.p - hero.p) < 230) s += fmt(" | hit %d %.0f m/s %.0f s ago hp %.2f up %.1f driver %d", c.kind, c.hitV, c.hitT, c.health, c.up().y, c.driver);
  s += fmt(" | stars %d rest %.0f", hero.stars(), fires.restT);
  s += fmt(" | gun %d with %d", hero.weapon, hero.ammo[hero.weapon]);
  s += fmt(" | route %.1f ms, hurt %.0f s", fires.slow.load(), e.hurtT);
  s += fmt(" | sent %d done %d lost %d parts %zu", fires.sent, fires.done_, fires.lost, fx.ps.size());
  if (trades.as == Trades::FIRE) s += fmt(" | call %d.%d %s clock %.0f '%s'", trades.alarm.kind, trades.st, trades.alarm.street.c_str(), trades.clock, gDash.task.c_str());
  if (!gDash.big.empty()) s += " BIG " + gDash.big.front().a + ", " + gDash.big.front().b;
  if (gDash.tipT > 0) s += " TIP " + gDash.tip;
  fprintf(stderr, "%s\n", s.c_str());
}
