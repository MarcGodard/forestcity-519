// The word backing of play.inc, inside struct Take: his car out of parking places and into what stands and drives there. Tells of every body he is in without having touched it.
//   backing=n,way,fps,seed,only  n places by lot over the whole city, way -1 backwards, 1 forwards, at so many pictures a second; only 1 lots, 2 driveways, 3 kerbs, 4 traffic
//   unreal  tells of every car within 13 m of him that is drawn and not in `cars` (give a span)
//   backing=0  every place of the city: how many cars stand in each other, by their boxes
static bool boxes(vec3 p, vec3 f, vec3 h, vec3 q, vec3 g, vec3 w, float &in) {  // how deep two boxes seen from above are in each other
  const vec3 r{-f.z, 0, f.x}, s{-g.z, 0, g.x}, d = flat(q - p);
  in = 1e9f;
  for (vec3 a : {f, r, g, s}) in = std::min(in, h.x * fabsf(dot(f, a)) + h.z * fabsf(dot(r, a)) + w.x * fabsf(dot(g, a)) + w.z * fabsf(dot(s, a)) - fabsf(dot(d, a)));
  return in > 0;
}
struct Backed {
  int runs = 0, stops = 0, touched = 0, contacts = 0, bad[4] = {}, wild = 0, ticks = 0;
  float fastest = 0, highest = 0, worst = 0;
  double spent = 0;
  std::set<uint32_t> seen, hit;
  std::map<uint32_t, std::pair<float, int>> deep;  // how far in, for how many pictures
};
static vec3 facing(quat q) { return norm(flat(qrot(q, {1, 0, 0})) + vec3{1e-5f, 0, 0}); }
static void backedLook(Backed &b, const char *what, float v, float t) {
  if (hero.veh < 0) return;
  const Vehicle &me = cars.v[hero.veh];
  if (me.up().y < .8f) return;
  View all;
  all.eye = hero.p, all.at = hero.p + vec3{1, 0, 0};  // whatever is within 14 m of the eye is gathered
  traffic.gather(game.cur, all);
  const auto look = [&](const VehS &o, const Vehicle *c) {
    float in;
    if (o.kind < 0 || flies(o.kind) || VEH[o.kind].cls != VC_CAR || fabsf(o.p.y - me.p.y) > 1 || len(o.p - me.p) > 14 || !boxes(me.p, facing(me.q), me.s().half, o.p, facing(o.q), VEH[o.kind].half, in)) return;
    bool touch = false;
    if (c)
      for (auto &h : crash.con.hit) touch |= h.b && ((h.a->c == &me && h.b->c == c) || (h.b->c == &me && h.a->c == c));
    if (touch) {
      if (b.hit.insert(o.gen).second) b.contacts++;
      return;
    }
    if (b.hit.count(o.gen)) return;  // he was in touch with it, now the metal has given way
    if (in < ((me.dent >= 0 || (c && c->dent >= 0)) ? 1.f : .3f)) return;  // bent metal is no longer the box
    b.worst = std::max(b.worst, in);
    auto &D = b.deep[o.gen];
    D.first = std::max(D.first, in), D.second++;
    if (!b.seen.insert(o.gen).second) return;
    const int kind = c ? (c->mode == VM_RAIL ? 2 : 3) : o.gen >= Traffic::PARKED ? 0 : 1;
    b.bad[kind]++;
    static const char *const N[] = {"parked, drawn only", "traffic, drawn only", "traffic on its lane", "real"};
    fprintf(stderr, "backing: THROUGH a %s (%s) %.2f m deep at %.1f %.1f, %s at %.1f m/s, t %.2f, gen %x mode %d idle %.1f", VEH[o.kind].name, N[kind], in, o.p.x, o.p.z, what, v, t, o.gen, c ? (int)c->mode : -1, me.idle);
    if (!c)
      for (auto &q : cars.v)
        if (q.on) {
          const vec3 l = q.local(o.p), h = q.s().half;
          const float R = VEH[o.kind].half.x;
          float d;
          if (fabsf(q.p.y - o.p.y) < 3 && fabsf(l.x) < h.x + R * .9f && fabsf(l.z) < h.z + VEH[o.kind].half.z * .8f)
            fprintf(stderr, "; kept from being real by %s%s, boxes %s", q.id == hero.veh ? "his own " : "", q.s().name, boxes(q.p, facing(q.q), h, o.p, facing(o.q), VEH[o.kind].half, d) ? "in each other" : "apart");
        }
    fprintf(stderr, "\n");
  };
  for (auto &c : cars.v)
    if (c.on && c.id != hero.veh) {
      look(game.cur.veh_[c.id], &c);
      if (len(c.p - me.p) < 14) b.fastest = std::max(b.fastest, len(c.v) - (c.driver == DR_NONE ? 0 : 30)), b.highest = std::max(b.highest, c.p.y - W.ground(c.p.x, c.p.z, c.p.y + 1).y);
    }
  for (auto &o : traffic.extra) look(o, nullptr);
}
// One picture's worth of the world.
static void backedStep(Backed &b, int fps, float steer, float gas) {
  Input &in = game.in;
  in.still();
  bool want[K_COUNT] = {};
  want[K_UP] = gas > 0, want[K_DOWN] = gas < 0, want[K_LEFT] = steer < 0, want[K_RIGHT] = steer > 0;
  for (int k = 0; k < K_COUNT; k++) in.hit[k] = want[k] && !in.down[k], in.down[k] = want[k];
  hero.heat = 0, hero.hp = hero.stamina = 1;
  const double t0 = now();
  game.advance(1.f / fps, true);
  b.spent += now() - t0, b.ticks += 120 / fps;
}
// While he drives about: is anything he could touch only a picture?
static void unreal(Backed &b, float t) {
  View all;
  all.eye = hero.p, all.at = hero.p + vec3{1, 0, 0};
  traffic.gather(game.cur, all);
  b.ticks++;
  int on = 0, own = 0, park = 0, move_ = 0;
  for (auto &c : cars.v) on += c.on, own += c.on && !traffic.slot[c.id], park += c.on && traffic.slot[c.id] >= Traffic::PARKED, move_ += c.on && traffic.slot[c.id] && traffic.slot[c.id] < Traffic::PARKED;
  b.touched = std::max(b.touched, on), b.contacts = std::max(b.contacts, own);
  for (auto &c : cars.v)  // and does traffic drive through what stands about?
    if (c.on && c.mode == VM_RAIL && len(c.v) > .5f && VEH[c.kind].cls == VC_CAR)
      for (auto &o : cars.v)
        if (float in; o.on && o.mode != VM_RAIL && o.id != hero.veh && o.s().cls == VC_CAR && len(o.p - c.p) < 14 && fabsf(o.p.y - c.p.y) < 1 && boxes(c.p, facing(c.q), c.s().half, o.p, facing(o.q), o.s().half, in) && in > (o.dent >= 0 ? 1.f : .3f) &&
            std::none_of(crash.con.hit.begin(), crash.con.hit.end(), [&](const Hit &h) { return h.b && ((h.a->c == &c && h.b->c == &o) || (h.a->c == &o && h.b->c == &c)); }) && b.hit.insert(c.gen).second)
          b.bad[2]++, fprintf(stderr, "unreal t %.2f: %s in traffic %.2f m in a %s, mode %d, %.0f m from him\n", t, c.s().name, in, o.s().name, (int)o.mode, len(c.p - hero.p));
  for (auto &o : traffic.extra) {
    const float d = len(flat(o.p - hero.p));
    if (d > 13 || fabsf(o.p.y - hero.p.y) > 2 || (o.gen >> 20) == 0x7a0) continue;
    b.wild++;
    if (!b.seen.insert(o.gen).second) continue;
    b.bad[o.gen < Traffic::PARKED]++;
    fprintf(stderr, "unreal t %.2f: %s %s %.1f m from him, gen %x; pool %d: %d parked, %d in traffic, %d others, %zu strays\n", t, o.gen < Traffic::PARKED ? "traffic" : "parked", VEH[o.kind].name, d, o.gen, on, park, move_, own, traffic.stray.size());
  }
}
static void backing(int n, int way, int fps, int seed, int only) {
  using Spot = Traffic::Spot;
  if (n <= 0) {
    std::vector<Spot> all;
    for (auto &k : traffic.spot)
      if (!k.home && k.kind >= 0 && !flies(k.kind)) all.push_back(k);
    const size_t lots = all.size();
    std::vector<Spot> o;
    for (int z = 0; z < gTown.nz; z++)
      for (int x = 0; x < gTown.nx; x++) {
        o.clear();
        traffic.homeCars(x, z, o);
        all.insert(all.end(), o.begin(), o.end());
      }
    all.erase(std::remove_if(all.begin(), all.end(), [](Spot &k) { return k.kerb && kerbHeld(k.p, k.yaw, VEH[k.kind].half); }), all.end());  // where never one will stand
    std::map<std::pair<int, int>, std::vector<int>> at;
    for (int i = 0; i < (int)all.size(); i++) at[{(int)floorf(all[i].p.x / 16), (int)floorf(all[i].p.z / 16)}].push_back(i);
    int tight = 0, deep = 0;
    for (int i = 0; i < (int)all.size(); i++) {
      const Spot &a = all[i];
      bool t = false, d3 = false;
      for (int x = -1; x <= 1; x++)
        for (int z = -1; z <= 1; z++)
          if (const auto e = at.find({(int)floorf(a.p.x / 16) + x, (int)floorf(a.p.z / 16) + z}); e != at.end())
            for (int j : e->second) {
              const Spot &b = all[j];
              if (j == i || fabsf(a.p.y - b.p.y) > 3) continue;
              const vec3 g = yawDir(b.yaw), h = VEH[b.kind].half, w = VEH[a.kind].half;
              float in;
              if (boxes(a.p, yawDir(a.yaw), w, b.p, g, h, in)) t = true, d3 |= in > .3f;
            }
      tight += t, deep += d3;
    }
    fprintf(stderr, "backing: %zu places with cars, %zu of them at houses; %d stand in another by their boxes, %d over 30 cm\n", all.size(), all.size() - lots, tight, deep);
    int yard = 0;
    for (auto &k : all)
      if ((k.kind == VK_TRAILER || k.kind == VK_SEMI) && yard++ % 40 == 0) fprintf(stderr, "backing: a %s at %.0f %.0f yaw %.0f\n", VEH[k.kind].name, k.p.x, k.p.z, k.yaw * 57.3f);
    fprintf(stderr, "backing: %d trailers and tractors on yards\n", yard);
    return;
  }
  Rng r((uint32_t)seed);
  Backed b;
  std::vector<int> lot, kerb;
  for (int i = 0; i < (int)traffic.spot.size(); i++)
    if (const Spot &k = traffic.spot[i]; !k.home && k.kind >= 0 && !flies(k.kind) && VEH[k.kind].cls == VC_CAR && !k.kept && k.kind != VK_TANK && k.kind != VK_LAV) (k.lot ? lot : kerb).push_back(i);
  static const float SPEED[] = {1.5f, 3, 5, 8, 12};
  static const char *const PLACE[] = {"lot", "driveway", "kerb", "traffic"};
  int mine = -1;
  const auto rid = [&] {
    player.toFoot(hero.p, hero.yaw);
    if (mine >= 0) cars.remove(mine);
    mine = -1;
  };
  const float hour = gEnv.hour;
  for (int k = 0; k < n; k++) {
    gEnv.hour = hour;  // hours go by, and at night nobody comes
    const int sort = only ? only - 1 : k % 4;
    vec3 at;
    float yaw = 0;
    if (sort == 1) {
      std::vector<Spot> o;
      for (int tries = 0; tries < 400 && o.empty(); tries++) traffic.homeCars(r.i(gTown.nx), r.i(gTown.nz), o);
      if (o.empty()) continue;
      const Spot &s = o[r.i((int)o.size())];
      at = s.p, yaw = s.yaw;
    } else if (sort == 3) {
      int l;
      do l = r.i((int)gMap.lane.size());
      while (gMap.lane[l].link || gMap.lane[l].len < 60 || traffic.density(l) < .012f);
      at = gMap.at(l, r.f() * gMap.lane[l].len);
    } else {
      const auto &v = sort ? kerb : lot;
      const Spot &s = traffic.spot[v[r.i((int)v.size())]];
      at = s.p, yaw = s.yaw;
    }
    at.y = gTown.lift(at.x, at.z);
    fprintf(stderr, "backing: place %d, %s at %.0f %.0f; %d runs, %d ticks, %.0f s so far\n", k, PLACE[sort], at.x, at.z, b.runs, b.ticks, b.spent);
    ::W.stream(at, {0, 0, 0}, true);
    const vec3 f = yawDir(yaw);
    player.toFoot(onLand(at + vec3{-f.z, 1, f.x} * vec3{1.6f, 1, 1.6f}), yaw + PI);
    mcam.yaw = cam.yaw = hero.yaw;
    for (int i = 0; i < fps * (sort == 3 ? 3 : 1); i++) backedStep(b, fps, 0, 0);
    if (sort != 3) {  // the car that stands there, out of its place
      int own = -1;
      for (auto &c : cars.v)
        if (c.on && c.mode == VM_PARKED && c.s().cls == VC_CAR && len(flat(c.p - at)) < 1) own = c.id;
      if (own >= 0) {
        const float v = SPEED[r.i(5)], turn = r.i(3) - 1.f, from = r.r(.3f, 1.5f);
        player.enter(own), mine = own;
        b.runs++, b.seen.clear(), b.hit.clear();
        for (int i = 0; i < 6 * fps && hero.veh == own; i++) {
          const Vehicle &c = cars.v[own];
          backedStep(b, fps, i > from * fps && i < (from + 1.6f) * fps ? turn : 0, c.speed() * way < v ? way : 0);
          backedLook(b, PLACE[sort], v, i / (float)fps);
        }
        b.touched += !b.hit.empty();
        rid();
      }
    }
    for (int go = 0; sort == 3 && go < (only ? 20 : 8); go++) {  // out of a drive or a parking place across the way of somebody who comes, on over it or to a stop there
      std::vector<int> come;
      for (int i = 0; i < Traffic::AG; i++)
        if (const auto &a = traffic.ag[i]; a.on && a.st == Traffic::T_DRIVE && a.v > 4 && len(a.p - at) < 130 && VEH[a.kind].cls == VC_CAR && !gMap.lane[a.plan[0]].link && gMap.lane[a.plan[0]].len - a.s > 25) come.push_back(i);
      if (come.empty()) {
        for (int i = 0; i < 2 * fps; i++) backedStep(b, fps, 0, 0);
        continue;
      }
      const auto &a = traffic.ag[come[r.i((int)come.size())]];
      const float D = r.r(15, std::min(60.f, gMap.lane[a.plan[0]].len - a.s)), v = SPEED[r.i(5)], T = D / a.v, side = r.i(2) ? 1.f : -1.f, off = r.r(6, 10);
      vec3 dir;
      const vec3 x = gMap.at(a.plan[0], std::min(gMap.lane[a.plan[0]].len, a.s + D), &dir), out = vec3{-dir.z, 0, dir.x} * side, p = x + out * off;
      bool ok = fabsf(gTown.lift(p.x, p.z) - gTown.lift(x.x, x.z)) < .8f;
      for (float e : {.4f, .9f})
        for (float s : {-1.f, 1.f}) ok = ok && ::W.clear(p + out * 3.f + dir * s + vec3{0, e, 0}, x + dir * s + vec3{0, e, 0});
      for (auto &c : cars.v) ok = ok && !(c.on && len(c.p - p) < 6);
      for (auto &o : traffic.ag) ok = ok && !(o.on && len(o.p - p) < 6);
      for (int i : traffic.near_) ok = ok && len(traffic.spot[i].p - p) > 6;
      if (!ok) continue;
      const int kind = r.i(2) ? VK_SEDAN : VK_SUV;
      mine = cars.spawn(kind, onLand(p + vec3{0, .8f, 0}), atan2f(-out.z * way, -out.x * way), VM_SIM);
      if (mine < 0) break;
      player.enter(mine);
      mcam.yaw = cam.yaw = cars.v[mine].yaw();
      b.runs++, b.seen.clear(), b.hit.clear();
      const bool stay = r.i(3);
      b.stops += stay;
      const float from = T - off / v + r.r(-.6f, .8f);
      for (int i = 0; i < (T + (stay ? 9 : 2)) * fps && hero.veh == mine; i++) {
        Vehicle &c = cars.v[mine];
        const float t = i / (float)fps, gone = dot(flat(p - c.p), out);
        const bool go_ = t > from && !(stay && gone > off - .5f) && gone < off + 14;
        if (go_ && b.hit.empty()) {
          const vec3 w = c.fwd() * (v * way);
          c.v.x = w.x, c.v.z = w.z;
        } else if (stay && gone > off - .5f && b.hit.empty())
          c.v.x *= .9f, c.v.z *= .9f;
        backedStep(b, fps, 0, go_ ? (float)way : 0);
        backedLook(b, stay ? "out into the road and stopped" : "across the road", v, t);
      }
      b.touched += !b.hit.empty();
      rid();
    }
    for (int go = 0; go < 5; go++) {  // straight at one of those about
      View all;
      all.eye = at, all.at = at + vec3{1, 0, 0}, all.fov = 2.4f;
      traffic.gather(game.cur, all);
      std::vector<VehS> o;
      for (auto &q : game.cur.veh_)
        if (q.kind >= 0) o.push_back(q);
      o.insert(o.end(), traffic.extra.begin(), traffic.extra.end());
      std::vector<const VehS *> aim;
      for (auto &q : o)
        if (!flies(q.kind) && VEH[q.kind].cls == VC_CAR && (sort == 3) == (q.gen < Traffic::PARKED) && len(q.p - at) < (sort == 3 ? 90 : 35) && fabsf(q.p.y - gTown.lift(q.p.x, q.p.z)) < 1.2f) aim.push_back(&q);
      if (aim.empty()) break;
      const VehS &t = *aim[r.i((int)aim.size())];
      const int kind = r.i(2) ? VK_SEDAN : VK_SUV;
      const vec3 half = VEH[kind].half;
      const float v = SPEED[r.i(5)];
      vec3 p, d;
      bool ok = false;
      for (int tries = 0; tries < 60 && !ok; tries++) {
        d = yawDir(r.r(0, TAU));
        p = t.p + d * r.r(6.5f, 14);
        ok = fabsf(gTown.lift(p.x, p.z) - t.p.y) < .8f;
        for (float side : {-1.f, 0.f, 1.f})
          for (float e : {.35f, .9f}) ok = ok && ::W.clear(p + d * 3.f + vec3{-d.z, 0, d.x} * side + vec3{0, e, 0}, t.p + vec3{0, e, 0});
        for (int i : traffic.near_) ok = ok && (traffic.spot[i].id == t.gen || len(traffic.spot[i].p - p) > 6);  // farther off than gather() was asked for
        float in;
        for (auto &q : o) ok = ok && !(q.gen != t.gen && fabsf(q.p.y - p.y) < 3 && boxes(p, d, half + vec3{.4f, 0, .4f}, q.p, facing(q.q), VEH[q.kind].half, in));
      }
      if (!ok) continue;
      mine = cars.spawn(kind, onLand(p + vec3{0, .8f, 0}), atan2f(-d.z * way, -d.x * way), VM_SIM);
      if (mine < 0) break;
      player.enter(mine);
      mcam.yaw = cam.yaw = cars.v[mine].yaw();
      b.runs++, b.seen.clear(), b.hit.clear();
      const uint32_t gen = t.gen;
      const float secs = len(p - t.p) / v + 1;
      for (int i = 0; i < secs * fps && hero.veh == mine; i++) {
        if (b.hit.empty()) {
          Vehicle &c = cars.v[mine];
          for (auto &a : traffic.ag)
            if (a.on && a.gen == gen && len(flat(a.p - c.p)) > 5) {  // it drives on: keep after it
              const vec3 w = norm(flat(a.p + a.dir * (a.v * len(a.p - c.p) / v * .6f) - c.p)) * (float)way;
              c.q = qnorm(qlerp(c.q, qaxis({0, 1, 0}, -atan2f(w.z, w.x)), .15f));
            }
          const vec3 w = c.fwd() * (v * way);
          c.v.x = w.x, c.v.z = w.z;
        }
        backedStep(b, fps, 0, (float)way);
        backedLook(b, PLACE[sort], v, i / (float)fps);
      }
      b.touched += !b.hit.empty();
      rid();
    }
  }
  for (auto &d : b.deep) fprintf(stderr, "backing: car %x was up to %.2f m deep, over 30 cm for %.2f s\n", d.first, d.second.first, d.second.second / (float)fps);
  fprintf(stderr, "backing: %d times he stopped in the road\n", b.stops);
  static_assert(sizeof SPEED / sizeof *SPEED == 5, "r.i(5)");
  fprintf(stderr, "backing: way %d, %d fps, seed %d: %d places, %d runs, %d with a contact, %d cars touched; through %d parked drawn only, %d traffic drawn only, %d traffic on its lane, %d real; deepest %.2f m; fastest empty car %.1f m/s, highest %.2f m; %.3f ms a tick\n",
          way, fps, seed, n, b.runs, b.touched, b.contacts, b.bad[0], b.bad[1], b.bad[2], b.bad[3], b.worst, b.fastest, b.highest, b.spent * 1000 / std::max(1, b.ticks));
}
