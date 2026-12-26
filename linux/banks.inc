// Words for the shores of creeks and rivers, for play.inc, inside struct Take.
//   shorescan  every shore of the pack: steps of the ground from the land into the water, holes, and how much of it stands upright
//   shorewalk=n,seed,car  n shores by lot: he walks down to the water and out again on the keys alone, turns aside and jumps where a person would; tells where he does not get out. car 1: he
//     rolls in at the wheel, gets out of the car and then out of the water; 2: only shores of rivers (give a span of 25 s for each)
//   shorekeep  what of the hidden and told places now lies on a slope or in water: by kind and number only, never where
static void shoreKeep() {
  const auto look = [](const char *kind, int i, vec2 p) {
    if (!gTown.on || gTown.past(p.x, p.y)) return;
    float d = 0;
    for (int k = 0; k < 9; k++) d = std::max(d, gTown.dip(p.x + (k ? cosf(k * PI / 4) : 0), p.y + (k ? sinf(k * PI / 4) : 0)));
    if (gTown.wet(p.x, p.y) || d > .05f) fprintf(stderr, "shorekeep: %s %d: %s, ground %.2f m lower than it was, %.2f at most a step from it\n", kind, i, gTown.wet(p.x, p.y) ? "IN WATER" : "on a bank", gTown.dip(p.x, p.y), d);
  };
  for (int i = 0; i < Cards::N; i++) look("card", i, Cards::place(Cards::card(i)));
  int n = 0;
  for (auto &b : Fishing::banks()) look("fishing", n++, {b.x, b.z});
  n = 0;
  for (auto &b : Bank::all()) look("bank", n++, {b.x, b.z});
  n = 0;
  for (auto &q : gTown.thing) look("thing", n++, q.p);
  n = 0;
  for (auto &q : gTown.poi) look("place", n++, q.p);
  n = 0;
  for (auto &r : gTown.road)
    for (auto &q : r.p)
      if (q.y < .3f && gTown.dip(q.x, q.z) > .05f) n++;
  fprintf(stderr, "shorekeep: %d points of roads on a bank\n", n);
}
struct Brink {
  vec2 p, n;  // a place at the water, and the way inland
  float drop;
};
static std::vector<Brink> brinks(const TownTile &t) {
  std::vector<Brink> o;
  for (auto &l : t.layer) {
    if (l.dip.empty() || l.k == TC_WATER) continue;
    const auto dry = [&](uint32_t k) { return gTown.grid(gTown.deep, l.v[k].x, l.v[k].y) + CURB - l.dip[k] * .01f; };
    for (size_t i = 0; i + 2 < l.i.size(); i += 3)
      for (int c = 0; c < 3; c++) {
        const uint32_t A = l.i[i + c], B = l.i[i + (c + 1) % 3], C = l.i[i + (c + 2) % 3];
        const vec2 a = l.v[A], e = l.v[B] - a;
        const float L = len(e);
        if (dry(A) > .02f || dry(B) > .02f || dry(C) < .05f || L < .5f) continue;
        vec2 n{-e.y / L, e.x / L};
        if (dot(l.v[C] - a, n) < 0) n = n * -1.f;
        const vec2 m = a + e * .5f;
        o.push_back({m, n, gTown.grid(gTown.deep, m.x, m.y)});
      }
  }
  return o;
}
static std::vector<Brink> &shoresBy(int n, int seed, bool rivers) {
  static std::vector<Brink> o;
  o.clear();
  Rng r((uint32_t)seed + 5);
  for (int k = 0; k < 400000 && (int)o.size() < n; k++) {
    const int a = r.i(gTown.nx), b = r.i(gTown.nz);
    bool any = false;
    for (int i = 0; i < 1024 && !any; i += 1) any = gTown.shelf[(size_t)(b * 32 + i / 32) * gTown.nx * 32 + a * 32 + i % 32];
    if (!any) continue;
    const auto q = brinks(gTown.get(a, b));
    if (q.empty()) continue;
    const Brink s = q[(size_t)r.i((int)q.size())];
    if (rivers && !gTown.wet(s.p.x - s.n.x * 14, s.p.y - s.n.y * 14)) continue;
    o.push_back(s);
  }
  return o;
}
static void shoreScan() {
  // Beside a wall or something firm a step is what there should be: counted apart
  long shore = 0, firm = 0, walls = 0, bad = 0, steep = 0;
  float up = 0, down = 0;
  double wallsM = 0;
  std::map<int, int> grade;
  for (int b = 0; b < gTown.nz; b++)
    for (int a = 0; a < gTown.nx; a++) {
      const TownTile &t = gTown.get(a, b);
      for (auto &e : t.edge[1]) walls++, wallsM += len(vec2{e.z - e.x, e.w - e.y});
      for (auto &q : brinks(t)) {
        shore++;
        float y0 = gTown.height(q.p.x - q.n.x * 1.5f, q.p.y - q.n.y * 1.5f), most = 0;
        const float w = gTown.waterAt(q.p.x, q.p.y);
        bool told = false;
        for (float d = -1.25f; d < 12; d += .25f) {
          const vec2 p = q.p + q.n * d;
          TownClass k;
          const float y = gTown.height(p.x, p.y, 1e9f, &k);
          const float s = y - y0;
          y0 = y;
          if (Town::low(k) || k == TC_WALK || k == TC_WATER) {
            if (d > 0) break;
            continue;
          }
          most = std::max(most, s / .25f);
          up = std::max(up, s), down = std::min(down, s);
          bool near = false;
          for (auto &e : t.edge[1]) near |= fabsf(s) > .45f && std::min(len(vec2{e.x, e.y} - p), len(vec2{e.z, e.w} - p)) < 5;
          if (near) firm += !told, told = true;
          if ((fabsf(s) > .45f || y < w - 4.5f) && !told && bad++ < 60) told = true, fprintf(stderr, "shorescan: a step of %+.2f m, %.2f m from the water at %.1f %.1f, class %d\n", s, d, p.x, p.y, (int)k);
          if (told && bad < 5)
            for (float e = d - 1; e < d + .6f; e += .25f) {
              const vec2 g = q.p + q.n * e;
              TownTile::Shore sh;
              const int k = (int)t.at(g.x, g.y, nullptr, nullptr, nullptr, &sh);
              fprintf(stderr, "  %.2f: %.2f %.2f class %d land %.3f dip %.3f bed %.3f y %.3f water %.2f same tile %d\n", e, g.x, g.y, k, gTown.plain(g.x, g.y), sh.dip, sh.bed, gTown.height(g.x, g.y), gTown.waterAt(g.x, g.y), gTown.ix(g.x) == a && gTown.iz(g.y) == b);
            }
          if (!gTown.dip(p.x, p.y) && d > 0) break;
        }
        steep += most > 1.05f, grade[std::min(20, (int)(most * 10))]++;
      }
    }
  fprintf(stderr, "shorescan: %ld places, %ld pieces of wall %.0f m, %ld with a step over 0.45 m beside a wall, %ld elsewhere, %ld steeper than 1:1; greatest step up %.2f down %.2f\n", shore, walls, wallsM, firm, bad, steep, up, down);
  for (auto &g : grade) fprintf(stderr, "  steepest %.1f: %d\n", g.first * .1f, g.second);
}
struct ShoreWalk {
  size_t at = 0;
  int st = 0;
  float t = 0, held = 0, best = 0;
  int ok = 0, aside = 0, stuck = 0, dry = 0, hurt = 0, waded = 0, swam = 0;
  vec3 last;
};
static void shoreWalk(const Cue &c, bool *want, int i) {
  static ShoreWalk w;
  static std::vector<Brink> *S = nullptr;
  const int car = (int)c.n[2];
  if (!c.done) S = &shoresBy((int)c.n[0], (int)c.n[1], car == 2), w = ShoreWalk();
  const float dt = 1 / 60.f;
  if (w.at >= S->size()) {
    if (w.st >= 0) fprintf(stderr, "shorewalk: %zu shores: straight out %d, a few steps aside %d, STUCK %d; never reached the water %d; waded %d, swam %d, hurt %d\n", S->size(), w.ok, w.aside, w.stuck, w.dry, w.waded, w.swam, w.hurt);
    w.st = -1;
    return;
  }
  const Brink &q = (*S)[w.at];
  const auto next = [&] { w.at++, w.st = 0, w.t = 0; };
  const auto head = [&](vec2 d) { mcam.yaw = cam.yaw = atan2f(d.y, d.x); };
  const bool wet = waterY(hero.p.x, hero.p.z) > hero.p.y + .05f;
  w.t += dt;
  w.held = len(flat(hero.p - w.last)) < .4f * dt ? w.held + dt : 0;
  w.last = hero.p;
  if (w.st == 0) {
    vec2 p = q.p + q.n * 3;
    for (float d = 1; d < 22; d += .5f) {  // from where the bank begins, or from the top of a strip of land with water behind it
      const vec2 o = q.p + q.n * d;
      if (gTown.wet(o.x, o.y)) break;
      if (p = o; !gTown.dip(p.x, p.y)) break;
    }
    ::W.stream({p.x, 0, p.y}, {0, 0, 0}, true);
    hero.hp = 1, hero.heat = 0, hero.stamina = 1;
    if (hero.veh >= 0) player.toFoot(hero.p, 0);
    player.toFoot(onLand({p.x, gTown.lift(p.x, p.y) + 1, p.y}), atan2f(-q.n.y, -q.n.x));
    if (car == 1) {
      const int v = cars.spawn(VK_SEDAN, hero.p, hero.yaw);
      if (v >= 0) player.enter(v), nudge(v, 5);
    }
    head(q.n * -1.f), w.st = 1, w.t = w.held = 0, w.last = hero.p;
  } else if (w.st == 1) {
    want[K_UP] = true, want[K_OLLIE] = car != 1 && w.held > .5f && fmodf(w.t, .6f) < .1f;
    if (car == 1 ? w.t > 5 : wet || w.t > 14) {
      if (car != 1 && !wet) {
        fprintf(stderr, "shorewalk: never reached the water: stands at %.1f %.2f %.1f mode %d, land %.2f, class %d, %.1f m from the shore at %.1f %.1f, drop %.2f\n", hero.p.x, hero.p.y, hero.p.z, hero.mode, gTown.plain(hero.p.x, hero.p.z), (int)gTown.at(hero.p.x, hero.p.z), len(vec2{hero.p.x, hero.p.z} - q.p), q.p.x, q.p.y, q.drop);
        for (int i : ::W.list(hero.p, 1.2f)) {
          const Solid &o = ::W.sol[i];
          fprintf(stderr, "  beside him: a solid of %.2f x %.2f, %.2f high over his feet, surface %d, prop %s\n", o.hx, o.hz, o.top(0) - hero.p.y, (int)o.surf, o.prop >= 0 ? PROPS[::W.props[o.prop].kind].name : "none");
        }
        return w.dry++, next();
      }
      hero.mode == PM_SWIM ? w.swam++ : w.waded++;
      w.st = car == 1 ? 2 : 3, w.t = w.held = 0;
    }
  } else if (w.st == 2) {  // out of the car
    head(q.n);
    want[K_ENTER] = fmodf(w.t, 1.5f) < .1f && hero.veh >= 0;
    if (hero.mode == PM_FOOT || hero.mode == PM_SWIM) w.st = 3, w.t = w.held = 0;
    if (w.t > 12) fprintf(stderr, "shorewalk: cannot leave the car at %.1f %.1f\n", hero.p.x, hero.p.z), w.stuck++, next();
  } else {
    // straight up; after six seconds along the bank one way, then the other, always trying the slope again
    const bool along = w.t > 6 && fmodf(w.t, 6) < 3.5f;
    const float s = w.t < 18 ? 1.f : -1.f;
    head(along ? vec2{q.n.y * s + q.n.x * .3f, -q.n.x * s + q.n.y * .3f} : q.n);
    want[K_UP] = true, want[K_OLLIE] = w.held > .5f && fmodf(w.t, .6f) < .1f;
    if (hero.hp <= 0 || hero.dead) w.hurt++, next();
    if (hero.mode == PM_FOOT && !wet && player.ground && hero.p.y > gTown.plain(hero.p.x, hero.p.z) - .25f) {
      if (w.t <= 7) w.ok++;
      else w.aside++, fprintf(stderr, "shorewalk: out after %.0f s, %.0f m from where he went in, %.1f %.1f\n", w.t, len(vec2{hero.p.x, hero.p.z} - q.p), q.p.x, q.p.y);
      next();
    } else if (w.t > 34) {
      fprintf(stderr, "shorewalk: STUCK at %.1f %.2f %.1f mode %d, water %.2f, land %.2f, went in at %.1f %.1f, drop %.2f\n", hero.p.x, hero.p.y, hero.p.z, hero.mode, waterY(hero.p.x, hero.p.z), gTown.plain(hero.p.x, hero.p.z), q.p.x, q.p.y, q.drop);
      w.stuck++, next();
    }
  }
}
