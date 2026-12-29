// Script word malls. Check routes on the loaded floor, including fixtures.
static void mallFloor(const Mall *m) {
  for (auto path : ::W.arcades) {
    int routes = 0, free = 0;
    for (int h : path->hops) routes += h >= 0, free += h >= -1;
    fprintf(stderr, "mall %s %zu gates. %.1f of %.1f square metres have a way out. Floor %.3f\n", path->mall->name, path->gates.size(), routes * .16, free * .16, path->o.y);
  }
  constexpr float step = .375f;
  constexpr int N = 1201, middle = N * (N / 2) + N / 2;
  const vec3 o = m->world(m->origin);
  std::vector<int> path(N * N, -1);
  std::vector<int> todo;
  auto cell = [&](vec3 p) { return middle + int(roundf((p.z - o.z) / step)) * N + int(roundf((p.x - o.x) / step)); };
  auto check = [&](int i, int steps) {
    if (i < N || i >= N * (N - 1) || !int(i % N) || (i + 1) % N == 0 || path[i] != -1) return;
    float x = o.x + step * (i % N - N / 2), z = o.z + step * (i / N - N / 2);
    bool floor = false, stop = false;
    ::W.near(x, z, .31f, [&](int, const Solid &s) {
      float u, v;
      if (s.t == SOL_POLY && fabsf(s.yb - o.y) < .008f && s.local(x, z, u, v)) floor = true;
      if (s.y0 < o.y + 1.79f && s.yb > o.y + .19f && s.local(x, z, u, v, .31f)) stop = true;
      return stop;
    });
    if (stop || !floor) path[i] = -2;
    else path[i] = steps, todo.push_back(i);
  };
  int start = cell(m->world(m->court));
  for (int j = -2; j <= 2; j++)
    for (int i = -2; i <= 2; i++) check(start + i + j * N, 0);
  for (size_t k = 0; k < todo.size(); k++) {
    int i = todo[k];
    for (int d : {-N, -1, 1, N}) check(i + d, path[i] + 1);
  }
  auto walk = [&](vec3 p, float reach) {
    int n = int(ceilf(reach / step)), first = N * N;
    for (int j = -n; j <= n; j++)
      for (int i = -n; i <= n; i++) {
        int k = cell(p) + i + j * N;
        if (k >= 0 && k < N * N && (i * i + j * j) * step * step <= reach * reach && path[k] >= 0)
          first = std::min(first, path[k]);
      }
    return first == N * N ? -1.f : first * step;
  };
  fprintf(stderr, "mall %s hour %.2f trading %d doors %d reached %.0f square metres from dining room\n", m->name, gEnv.hour, m->open(), m->open(Mall::HALL), todo.size() * step * step);
  for (auto &d : m->doors)
    fprintf(stderr, "mall %s %.1f %.1f route %.1f m\n", d.sign, d.at.x, d.at.y, walk(m->world(d.at), 1.2f));
  int screen = 0;
  for (auto &s : m->screens) {
    vec3 aisle = xform(s.frame(m->cinemaFrame()), {1 - (s.right - s.left) / 2, m->base, s.south ? -12.f : -16.f});
    fprintf(stderr, "mall screen %d front aisle route %.1f m\n", ++screen, walk(aisle, .59f));
  }
  int shops = 0, missed = 0;
  for (auto &b : m->bays) {
    char t = b.store.trade | 32;
    if (t == 'v' || b.store.display) continue;
    vec3 a = m->world(b.a), f = m->world(b.b) - a, n = cross(norm(f), {0, 1, 0});
    vec3 c = a + f * .5f;
    float approach = walk(c + n, .79f);
    bool food = t == 'r' || t == 'y';
    float enter = walk(food ? a + norm(f) * .72f - n * .65f : c - n, .65f);
    if (approach < 0 || enter < 0) {
      fprintf(stderr, "mall check %s %.1f %.1f hall %.1f in %.1f\n", b.store.name, b.a.x, b.a.y, approach, enter);
      missed++;
    }
    shops++;
  }
  fprintf(stderr, "mall %d of %d shops reached\n", shops - missed, shops);
  missed = 0;
  for (auto &c : m->counters)
    if (walk(c.p, 2) < 0) fprintf(stderr, "mall missed till %s at %.1f %.1f\n", c.name, c.p.x, c.p.z), missed++;
  fprintf(stderr, "mall %d of %d tills reached\n", int(m->counters.size()) - missed, int(m->counters.size()));
  if (m->staff.dock.x || m->staff.dock.y) for (int k = 0; k <= MallWork::CLOSING; k++) {
    vec3 p = MallWork::start(*m, k);
    fprintf(stderr, "mall job %d at %.1f %.1f route %.1f m\n", k, p.x, p.z, walk(p, .65f));
  }
}

// Net::fell and ClipTape::fell identify a fixture without its floor.
static void mallFixtures() {
  std::set<uint32_t> keys;
  int count = 0, bad = 0;
  for (auto &t : ::W.tile) if (t->state == Tile::LIVE)
    for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
      const Prop &q = ::W.props[i];
      if (q.kind < PR_DISPLAY || q.kind >= PR_GRILLE) continue;
      count++;
      const vec3 p = q.p;
      uint32_t key = uint32_t(lrintf(p.x * 10)) * 73856093u ^ uint32_t(lrintf(p.z * 10)) * 19349663u ^ uint32_t(q.kind) * 83492791u;
      bool found = false, clash = !keys.insert(key).second;
      ::W.near(p.x, p.z, .5f, [&](int, const Solid &s) {
        if (s.prop == i) found = true;
        if (s.prop < 0 || s.prop == i) return false;
        const Prop &r = ::W.props[s.prop];
        // Allow half a centimetre for rounding on the wire.
        if (r.kind == q.kind && fabsf(r.p.x - p.x) < .035f && fabsf(r.p.z - p.z) < .035f) clash = true;
        return false;
      });
      if (!found || clash) {
        fprintf(stderr, "mall %s %s at %.2f %.2f %.2f\n", found ? "ambiguous" : "missing", PROPS[q.kind].name, p.x, p.y, p.z);
        bad++;
      }
    }
  fprintf(stderr, "mall %d of %d fixtures uniquely located\n", count - bad, count);
}

static void mallWalk(vec3 eye) {
  mallFixtures();
  for (auto m = Mall::nearby({eye.x, eye.z}); m; m = m->above) mallFloor(m);
}

// Check the moving crowd independently of the slow flood from the court.
static void mallPeople() {
  static bool first = true;
  if (first) fprintf(stderr, "mall renderer %s\n", (const char *)glGetString(GL_RENDERER)), first = false;
  const MallPaths *path = ::W.mallAt(hero.p);
  int customers = 0, coats = 0, wool = 0, seatedBags = 0;
  int who[6]{}, sit = 0, go = 0, moving = 0, bags = 0, reach = 0;
  float left = 0;
  for (auto &n : life.folk()) {
    if (!n.on || !n.mall) continue;
    who[n.mall]++;
    if (n.lk >= 0 && (n.mall == Life::CUSTOMER || n.mall == Life::DINER)) {
      const Look &l = gWardrobe.out(n.lk);
      customers++;
      seatedBags += n.mode == Life::M_SIT && l.bag != 0;
      coats += l.topT == 3 || l.topT == 5;
      wool += l.hatT == 1 || (l.wear & (WR_SCARF | WR_GLOVES));
    }
    bags += n.look.bag == 2;
    sit += n.mode == Life::M_SIT;
    if (n.mode != Life::M_FLEE) continue;
    go++;
    moving += n.sp > .7f;
    auto floor = ::W.mallAt(n.p);
    if (!floor) continue;
    auto &field = floor->routes(!floor->mall->open(Mall::HALL));
    if (field[floor->cell(n.p)] >= 0) {
      reach++;
      left += field[floor->cell(n.p)] * MallPaths::step;
    }
  }
  if (highScore.on && highScore.game == HighScore::ORBIT)
    fprintf(stderr, "mall orbit ready %.2f over %d score %d best %d angle %.2f radius %.0f cells %d fuel %.1f\n", highScore.ready, highScore.over,
            highScore.score, highScore.best[1], highScore.orbit.angle, highScore.orbit.radius, highScore.orbit.cells, highScore.orbit.fuel);
  else if (highScore.on)
    fprintf(stderr, "mall cabinet ready %.2f over %d score %d best %d distance %.1f lane %.2f passed %d\n", highScore.ready, highScore.over,
            highScore.score, highScore.best[0], highScore.race.travel, highScore.race.lane, highScore.race.passed);
  fprintf(stderr, "mall play %.2f cash %ld hp %.2f outfit %d hair %d job %d pass %d stage %d mask %d panel %s shifts %d task %s tip %s\n", gTime,
          long(hero.cash), hero.hp, shopping.outfit, shopping.hair, missions.cur == Missions::MALL ? mallWork.job : -1, life.staffPass, mallWork.stage,
          mallWork.left, mallWork.panel ? mallWork.panel->state().c_str() : "-", work.shifts, gDash.task.c_str(), gDash.tip.c_str());
  const bool seatedHere = estate.dining() || estate.watching();
  if (shopping.order || seatedHere || (game.shown.flags & SNF_TRAY))
    fprintf(stderr, "mall seat %.2f order %d tray %d sitting %d time %.1f shown %d replay %d\n",
            gTime, !!shopping.order, (game.cur.flags & SNF_TRAY) >> 12, seatedHere, seatedHere ? estate.idle.t : 0,
            (game.shown.flags & SNF_TRAY) >> 12, game.mode == Game::REPLAY);
  int broken = 0, panes = 0, doors = 0, law = 0;
  float closest = 999, watch = 999, held = 0;
  for (const auto &q : ::W.props)
    if (q.kind >= PR_DISPLAY && q.kind < PR_GRILLE && q.broken) broken++, panes += q.kind == PR_DISPLAY;
  for (auto &n : life.folk())
    if (n.on && n.mall == Life::GUARD) watch = len(hero.p - n.p);
  for (auto &n : police.a)
    if (n.on && n.mall) {
      law++;
      const auto &route = police.mallRoute[&n - police.a];
      vec3 next = route.empty() ? n.p : route.back();
      fprintf(stderr, "mall officer %.2f from %.1f %.1f at %.1f %.1f %.1f speed %.1f steps %zu toward %.1f %.1f %.1f sees %d waves %d\n",
              gTime, n.home.x, n.home.z, n.p.x, n.p.y, n.p.z, n.sp, route.size(), next.x, next.y, next.z, n.sees, police.approaches);
      doors += len(n.p - n.home) < 6;
      closest = std::min(closest, len(hero.p - n.p));
      held = std::max(held, n.hold);
    }
  if (path) {
    const auto &field = path->routes(!path->mall->open(Mall::HALL));
    int k = path->aisle(hero.p, field);
    while (k && field[k] > 0) k = MallPaths::next(k, field);
    if (k) {
      vec3 to = path->point(k);
      fprintf(stderr, "mall exit %.2f at %.1f %.1f %.1f, hall %d, %zu grille panels held\n", gTime, to.x, to.y, to.z,
              path->mall->open(Mall::HALL), ::W.heldGrilles.size());
    }
  }
  int dist = path ? path->routes(!path->mall->open(Mall::HALL))[path->cell(hero.p)] : -1;
  fprintf(stderr, "mall law %.2f heat %.2f unseen %.2f, guard %.1f m, %d officers %d at doors nearest %.1f m, %d broken %d panes, way out %.1f m, grip %.2f busted %d\n",
          gTime, hero.heat, police.unseen, watch, law, doors, closest, broken, panes, dist * MallPaths::step, held, hero.busted);
  fprintf(stderr, "mall clothes: season %d, %d customers, %d coats, %d in toques, scarves or gloves, %d bags on seats\n", (int)gEnv.season, customers, coats, wool, seatedBags);
  fprintf(stderr, "mall crowd %.2f at %.1f %.1f %.1f in %s hour %.2f light %.2f, %d shopping %d bags %d seated %d servers %d clerks %d security, %d running %d moving %d routes mean %.1f m\n",
          gTime, hero.p.x, hero.p.y, hero.p.z, path ? path->mall->name : "outside", gEnv.hour, path ? path->mall->lighting().w : 0,
          who[Life::CUSTOMER], bags, sit, who[Life::SERVER], who[Life::CLERK], who[Life::GUARD], go, moving, reach, left / std::max(1, reach));
}

// Follow survey points using the camera and the normal keys, including collisions.
static void mallRun(Cue &c, bool *want) {
  const Mall *m = Mall::nearby({hero.p.x, hero.p.z});
  const bool street = c.what == "footrun";
  if (!m && !street) return;
  if (!c.done) c.text.erase(0, c.text.find(',') + 1);
  float x, z;
  int end = 0;
  while (sscanf(c.text.c_str(), "%f,%f%n", &x, &z, &end) == 2) {
    vec3 d = flat((street ? vec3{x, 0, z} : m->world({x, z})) - hero.p);
    float dist = len(d);
    bool last = end == int(c.text.size());
    if (dist > (street ? .27f : last ? .35f : .68f)) {
      mcam.yaw = atan2f(d.z, d.x);
      mcam.freeT = .4f;
      want[K_UP] = true;
      if (dist > 1.8f && c.n[0] > 0) want[K_MANUAL] = true;
      break;
    }
    fprintf(stderr, "mall reached %.1f %.1f at %.2f\n", x, z, gTime);
    c.text.erase(0, end + 1);
  }
}
