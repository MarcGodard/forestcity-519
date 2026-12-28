// The guard can follow someone down a hall and radio a position. Once out
// of sight, the officers only have that last report and their own eyes.
void Police::mallWatch() {
  const MallPaths *floor = W.mallAt(hero.p);
  bool damaged = false, danger = false;
  for (auto &e : gEvents.last) {
    if (e.by != DR_PLAYER) continue;
    if (e.type == EV_PROP && e.who >= 0 && e.who < (int)W.props.size()) {
      const Prop &q = W.props[e.who];
      if (q.kind < PR_DISPLAY || q.kind >= PR_GRILLE) continue;
      if (!damaged) {
        bool glass = q.kind == PR_DISPLAY;
        life.alarm(q.p, glass ? 32 : 21, L_CRASH, 9);
        if (gTime >= mallDamage) {
          mallDamage = gTime + .85f;
          // Perimeter glass has a contact alarm even when the building is empty.
          bool contact = false;
          if (glass)
            for (auto p : W.arcades)
              for (auto &d : p->gates)
                if (len(d.p - q.p) < 7 && !p->mall->open(d.hours)) contact = true;
          crime(glass ? .48f : .28f, 1, q.p, contact);
        }
      }
      damaged = true;
    }
    if (e.type == EV_SHOT || e.type == EV_EXPLODE || e.type == EV_PED_HIT) danger = true;
  }
  if (!floor || hero.busted || hero.dead) {
    guardTime = 0;
    return;
  }
  if (damaged || danger) mallTrouble = gTime + 3;
  bool warned = guardTime > 0;
  if (!damaged && !danger && guardCheck > gTime) return;
  guardCheck = gTime + .2f;
  static int told = -1;
  if (told != gEnv.day && gEnv.hour > 12 && !floor->mall->open() && floor->mall->open(Mall::HALL)) told = gEnv.day, gDash.hint("The shops are closed. The doors stay open a little longer.", 6);
  bool intruder = !life.staffPass && !floor->mall->open(Mall::HALL);
  if (intruder && floor->mall->cinemaRoom(hero.p) && floor->mall->open(Mall::CINEMA_DOOR)) intruder = false;
  if (intruder && floor->mall->gamesRoom(hero.p) && floor->mall->open(Mall::GAMES_DOOR)) intruder = false;
  if (intruder && len(hero.p - floor->mall->world(floor->mall->staff.dock)) < 5) intruder = false;
  if (intruder && floor->mall->seed == 62131 && floor->mall->open(Mall::NORTH)) {
    vec3 v = hero.p - floor->mall->world({331, 394});
    if (dot(v, xdir(floor->mall->X, {1, 0, 0})) > 0 && dot(v, xdir(floor->mall->X, {0, 0, 1})) < 0) intruder = false;
  }
  if (wanted() || intruder || gTime < mallTrouble) {
    for (auto &n : life.folk()) {
      if (n.mall != Life::GUARD || !Life::up(n) || Life::upset(n)) continue;
      if (len(n.p - hero.p) > 26 || !W.clear(n.p + vec3{0, 1.6f, 0}, hero.p + vec3{0, 1, 0})) continue;
      life.look(n, hero.p, 1.2f);
      life.guardUntil = gTime + .85f;
      if (danger || damaged || (wanted() && armed > 0)) {
        n.say = "Control, send police! Get everybody out!";
        n.sayT = 2.8f;
        n.aloud = false;
        if (!wanted() || guardTime < gTime - 4) crime(.38f, armed > 0 ? 2 : 1, hero.p, true);
        if (danger || hero.riding() || armed > 0) life.flee(int(&n - life.npc), hero.p, 14);
        else n.dread = 0;
        guardTime = gTime;
      } else if (wanted()) {
        if (unseen > .65f) spotted();
      } else if (!warned) {
        guardTime = gTime;
        n.say = "We're closed. Head for the service doors, please.";
        n.sayT = 3.2f;
        n.aloud = false;
        gDash.hint("Security has spotted you. Get out of sight.", 3);
      } else if (gTime - guardTime > 5) {
        crime(.35f, 1, hero.p, true);
        guardTime = gTime;
        n.say = "Control, I need an officer here.";
        n.sayT = 2.7f;
        n.aloud = false;
      }
      return;
    }
  }
  guardTime = 0;
}

// Follow the route out from the reported position in reverse. A second
// officer covers the door. No new positions are learned from this route.
void Police::mallDispatch() {
  auto floor = W.mallAt(last);
  if (!floor || floor->gates.empty()) return;
  if (responding != floor->mall) {
    responding = floor->mall;
    arrival = gTime + 2.6f;
    approaches = 0;
  }
  if (gTime < arrival || approaches >= std::min(3, hero.stars())) return;
  bool closed = !floor->mall->open(Mall::HALL);
  auto &field = floor->routes(closed);
  int k = floor->aisle(last, field);
  std::vector<vec3> way;
  vec3 near = last;
  for (int j = 0; k && j < 2000; j++) {
    near = floor->point(k);
    if (!field[k]) break;
    if (j % 4 == 0) way.push_back(near);
    k = MallPaths::next(k, field);
  }
  // The arcade stair is also the approach from its own parking lot.
  bool games = floor->mall->gamesRoom(last);
  if (games && floor->mall->rise && len(near - floor->mall->world(floor->mall->gamesStair.b)) < 3) {
    auto &m = *floor->mall;
    vec3 high = m.world(m.gamesStair.b), low = m.world(m.gamesStair.a) - vec3{0, m.rise, 0};
    way.push_back(high);
    way.push_back(low);
    near = low;
    for (auto a : W.arcades)
      if (a->mall->above == &m) floor = a;
  }
  const Kit::Arcade::Gate *gate = nullptr;
  float best = 230;
  for (auto &d : floor->gates) {
    if (closed && !d.freight && !(games && d.hours == Mall::GAMES_DOOR) &&
        !(d.hours == Mall::CINEMA_DOOR && floor->mall->cinemaRoom(last))) continue;
    float score = len(d.p - near);
    if (approaches && score < 5) continue;
    for (auto &n : a)
      if (n.on && n.mall && len(n.home - d.p) < 7) score += 250;
    if (score < best) gate = &d, best = score;
  }
  if (!gate) return;
  if (best > (games ? 10 : 4)) way.clear();
  int count = 0;
  for (int i : {-1, 1}) {
    vec3 p = gate->p + gate->out * (4.f + i) + Life::side(gate->out) * (.71f * i);
    if (!::unseen(p, 14)) {
      p += gate->out * 7 + Life::side(gate->out) * (14.f * i);
      if (!::unseen(p, 14)) {
        p += gate->out * 24;
        if (!::unseen(p, 14)) continue;
      }
    }
    vec3 nn;
    if (!tileReady(p) || W.collide(p, .34f, .4f, 1.6f, nn) || cars.nearest(p, 2) >= 0) continue;
    int id = person(AR_COP, p, Life::toYaw(-gate->out), WP_PISTOL);
    if (id < 0) break;
    Actor &n = a[id];
    n.mall = true;
    n.home = gate->p;
    n.post = gate->p - gate->out * 1.15f;
    auto &route = mallRoute[id];
    route.clear();
    if (!count && !way.empty()) route = way;
    route.push_back(n.post);
    route.push_back(gate->p + gate->out * .82f);
    count++;
  }
  if (count) {
    if (!approaches) gDash.talk("DISPATCH", std::string(responding->name) + " security, officers are at the doors.");
    approaches++;
  }
  arrival = gTime + 3;
}

void Police::mallSearch(int id, float dt) {
  Actor &n = a[id];
  auto &route = mallRoute[id];
  while (!route.empty() && len(flat(n.p - route.back())) < .83f) route.pop_back();
  n.aim = damp(n.aim, 0, 8, dt);
  n.hold = 0;
  if (!route.empty()) go(n, route.back(), 5.1f, dt);
  else {
    go(n, n.p, 0, dt);
    n.yaw = lerpAng(n.yaw, Life::toYaw(last - n.p) + sinf(n.t * 2) * .8f, 5 * dt);
  }
}
