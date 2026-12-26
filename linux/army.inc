// Words for guns and what they hit, for play.inc, inside struct Take.
//   range=w,cam,off  shoots at police at 10, 30, 60 and 120 m as somebody does who puts the middle of the picture on them, and tells how many rounds each took.
//                w 0 pistol, 1 submachine gun, 2 the LAV, 3 the tank; cam: which camera, as with C; off: aims so many metres beside the middle of him, still on him (give a span of 330 s)
//   trackside=m,k,l,s,from  to an open place m metres beside line k (Trains::Way), facing it, with the first car of the next train l metres past in s seconds    trainlog=s,all  the train nearest to him every s seconds: where, how fast, how far behind the table (give a span)
void trackside(const float *n) {
  if (!trains.built) trains.build();
  const auto &L = trains.line[(int)n[1]];
  for (float s = std::max(400.f, n[4]); s < L.len() - 400; s += 40)
    for (float side : {-1.f, 1.f}) {
      const vec3 p = trains.on(L, s), f = norm(flat(trains.on(L, s + 4) - p)), d = vec3{-f.z, 0, f.x} * side;
      bool ok = fabsf(p.y - gTown.lift(p.x, p.z)) < 2;
      for (float u = 6; u < n[0] + 12 && ok; u += 3)
        for (float w : {-5.f, 0.f, 5.f}) {
          const vec3 q = p + d * u + f * w;
          ok &= fabsf(gTown.lift(q.x, q.z) - gTown.lift(p.x, p.z)) < 1.5f;
        }
      if (!ok) continue;
      const vec3 q = p + d * n[0];
      ::W.stream(q, {0, 0, 0}, true);
      for (float w : {-6.f, 0.f, 6.f})
        for (float h : {2.f, 3.f}) ok &= ::W.clear({q.x + f.x * w, gTown.lift(q.x, q.z) + h, q.z + f.z * w}, {p.x + f.x * w, p.y + h, p.z + f.z * w});
      if (!ok) continue;
      player.toFoot(onLand({q.x, gTown.lift(q.x, q.z) + 1, q.z}), atan2f(-d.z, -d.x));
      mcam.yaw = cam.yaw = hero.yaw;
      Cue c = {};
      c.what = "train", c.n[0] = p.x, c.n[1] = p.z, c.n[2] = n[2], c.n[3] = n[3];
      fprintf(stderr, "trackside: at %.0f %.0f, line %d, %.0f m along\n", q.x, q.z, (int)n[1], s);
      act(c);
      return;
    }
  fprintf(stderr, "trackside: nowhere\n");
}
void trainLog(float t, bool all) {
  for (int i = 0; all && i < trains.runs; i++)
    if (const auto &q = trains.run[i]; fabsf(q.head - trains.nearS[q.line]) < 4000 && trains.nearD[q.line] < 500) fprintf(stderr, "  train t %.0f id %d no %d line %d: head %.0f m past him, tail %.0f, %.1f m/s\n", t, q.id, q.entry, q.line, q.head - trains.nearS[q.line], q.tail() - trains.nearS[q.line], q.v);
  const Trains::Train *b = nullptr;
  float bd = 1e9f;
  for (int i = 0; i < trains.runs; i++) {
    const auto &q = trains.run[i];
    const int j = std::max(0, std::min(q.n() - 1, Trains::nearest(q, trains.nearS[q.line])));
    if (const float d = len(trains.pose(q, j).c - hero.p); d < bd) bd = d, b = &q;
  }
  if (!b) return;
  const Trains::Hurt *h = trains.woundOf(b->id);
  fprintf(stderr, "trainlog t %.0f train %d line %d head %.0f m, %.1f m/s, %.0f m off, hour %.3f", t, b->id, b->line, b->head, b->v, bd, gEnv.railHour());
  if (h && !h->mark.empty()) {
    const auto q = trains.pose(*b, h->mark.back().car);
    const vec3 p = q.c + qrot(qbasis(q.f, {0, 1, 0}), h->mark.back().p), a = qrot(qbasis(q.f, {0, 1, 0}), h->mark.back().n);
    fprintf(stderr, ", last hole %.1f %.1f %.1f looks %.0f", p.x, p.y - gTown.lift(p.x, p.z), p.z, atan2f(a.z, a.x) * 57.3f);
  }
  if (h) fprintf(stderr, ", %zu marks, %zu cars burn, %zu stops", h->mark.size(), h->burn.size(), h->stop.size());
  int up = 0;
  for (auto &q : police.a) up += q.on && !q.out;
  fprintf(stderr, ", stars %d, police on foot %d\n", hero.stars(), up);
}
//   army=s  five stars, and the army is s seconds away (more than 600: not called yet)    armylog=s  what everybody of it does, every s seconds (give a span)
//   duel=k  he fights as well as he can: k 0 turns his gun on the nearest of them and fires, 1 sits there and takes it, 2 drives off along the lanes at 11 m/s, 3 gets out, 4 fights as 0 and drives as 2 (give a span)
struct Range {
  enum { STAND, WALK, DOOR, SWAT, BESIDE, CAR, CASES };
  static constexpr const char *N[CASES] = {"standing", "walking", "behind a car door", "SWAT standing", "1.2 m beside him", "police car"};
  static constexpr float D[4] = {10, 30, 60, 120};
  int w = 0, k = -1, me = -1, who = -1, car = -1, unit = -1, shots = 0, fell = 0;
  bool ok = false;
  float t0 = 0, done = 0;
  vec3 o, f, rt, base;
  uint32_t gen = 0;
  bool line() {  // open level ground with nothing in the way
    for (float r = 0; r < 700; r += 15)
      for (float a = 0; a < 6.2f; a += 15 / std::max(15.f, r))
        for (float y = 0; y < TAU; y += .4f) {
          const vec3 p = hero.p + yawDir(a) * r, d = yawDir(y), s{-d.z, 0, d.x};
          const float g = gTown.lift(p.x, p.z);
          bool good = true;
          for (float u = -8; u < 130 && good; u += 4) {
            const vec3 q = p + d * u;
            good = fabsf(gTown.lift(q.x, q.z) - g) < .7f && waterY(q.x, q.z) < gTown.lift(q.x, q.z);
          }
          for (float h : {.6f, 1.6f, 3.f})
            for (float z : {-3.f, 0.f, 3.f}) good = good && ::W.clear(vec3{p.x, g + h, p.z} + s * z - d * 8.f, vec3{p.x, g + h, p.z} + s * z + d * 130.f);
          if (good) return o = {p.x, g, p.z}, f = d, rt = s, true;
        }
    return false;
  }
  vec3 ground(vec3 p) const { return {p.x, ::W.ground(p.x, p.z, gTown.lift(p.x, p.z) + .8f).y, p.z}; }
  void setup(float t) {
    if (unit >= 0) police.u[unit].on = false;
    for (int i = 0; i < LAW_N; i++) police.drop(i);
    if (car >= 0) cars.remove(car);
    who = car = unit = -1, shots = fell = 0, done = 0, t0 = t;
    const int c = k % CASES;
    base = ground(o + f * D[k / CASES]);
    if (c == DOOR || c == CAR) {
      const float y = atan2f(-f.z, -f.x);
      if (c == CAR) {
        unit = police.unit(VK_POLICE, base + vec3{0, .1f, 0}, y + .5f, 2, Squad::BLOCK), car = unit >= 0 ? police.u[unit].car : -1;
      } else {
        car = cars.spawn(VK_POLICE, base + rt * 1.2f + vec3{0, .1f, 0}, y, VM_PARKED);
        if (car >= 0) {
          Vehicle &v = cars.v[car];
          v.door = .8f, v.mission = true;
          base = ground(v.at({v.s().door.x - .5f, 0, v.s().half.z * (dot(v.right(), rt) < 0 ? 1.f : -1.f) + .4f * (dot(v.right(), rt) < 0 ? 1.f : -1.f)}));
        }
      }
      if (car >= 0) gen = cars.v[car].gen;
    }
    if (c != CAR) who = police.person(c == SWAT ? AR_SWAT : AR_COP, base, atan2f(-f.z, -f.x), WP_PISTOL);
  }
  void step(const Cue &c, float t, bool *want) {
    if (!c.done) {
      *this = Range(), w = (int)c.n[0];
      if (!(ok = line())) { fprintf(stderr, "range: no open ground here\n"); return; }
      fprintf(stderr, "range: from %.0f %.0f towards %.0f degrees, weapon %d\n", o.x, o.z, atan2f(f.z, f.x) * 57.3f, w);
      ::W.stream(o, {0, 0, 0}, true);
      player.toFoot(ground(o), atan2f(f.z, f.x));
      if (w > 1 && (me = cars.spawn(w == 2 ? VK_LAV : VK_TANK, ground(o) + vec3{0, .3f, 0}, atan2f(f.z, f.x))) >= 0) player.enter(me);
      mcam.mode = (int)c.n[1], mcam.yaw = atan2f(f.z, f.x);
    }
    if (!ok || k >= CASES * 4) return;
    if (w < 2) hero.has[WP_PISTOL + w] = true, hero.weapon = WP_PISTOL + w, hero.ammo[WP_PISTOL + w] = 90;
    hero.hp = 1, hero.heat = 0, police.calls.clear(), police.crookT = police.answerT = police.beatT = 99;
    for (auto &v : cars.v)
      if (v.on && v.id != me && v.id != car) cars.remove(v.id);
    if (w > 1 && me >= 0) cars.v[me].health = 1;
    for (auto &e : gEvents.last) shots += e.type == EV_SHOT && e.by == 0;
    const float in = t - t0;
    if (k < 0 || (done && t > done) || in > 13) {
      if (k >= 0) {
        std::string s = fmt("range %d %3.0f m %-18s ", w, D[k / CASES], N[k % CASES]);
        if (car >= 0 && k % CASES == CAR) s += fmt("health %.2f ", cars.v[car].health);
        s += done ? fmt("%s after %d", k % CASES == CAR ? "given up" : "out", shots) : fmt("NOT %s after %d", k % CASES == CAR ? "given up" : "out", shots);
        if (fell) s += fmt(", fell at %d", fell);
        fprintf(stderr, "%s\n", s.c_str());
      }
      if (++k < CASES * 4) setup(t);
      return;
    }
    const int cs = k % CASES;
    vec3 at = base + vec3{0, 1.2f, 0};
    if (cs == CAR) {
      if (car < 0) return;
      const Vehicle &v = cars.v[car];
      at = v.at({0, v.s().cy, 0});
      if (!done && (!v.on || v.gen != gen || v.wrecked || police.u[unit].crew <= 0 || !police.u[unit].on)) done = t + .1f;
    } else if (who >= 0) {
      Actor &n = police.a[who];
      if (n.on && !n.out && n.rag < 0) {  // keeps to his place
        vec3 p = base;
        if (cs == WALK) {
          const float u = fmodf(in, 5.6f), z = u < 2.8f ? -1.96f + 1.4f * u : 1.96f - 1.4f * (u - 2.8f);
          p += rt * z, n.v = rt * (u < 2.8f ? 1.4f : -1.4f), n.sp = 1.4f;
        }
        n.p = life.npc[NPC_N + who].p = ground(p), n.stun = 0, n.t = 0;
        at = n.p + vec3{0, 1.2f, 0};
        if (cs == BESIDE) at = ground(n.p + rt * 1.2f) + vec3{0, .05f, 0};
      } else {
        if (!fell) fell = shots;
        at = player.chestOf(NPC_N + who);  // down, but he will get up again
      }
      if (!done && (!n.on || n.out)) done = t + .1f;
      if (!done && fell && cs == BESIDE) done = t + .1f;
    }
    if (cs < BESIDE) at += norm(cross(at - player.camEye, vec3{0, 1, 0})) * c.n[2];
    const vec3 d = at - player.camEye;
    const vec3 now_ = w > 1 ? player.camLook : hero.look;  // turned by what the middle of the picture is off
    mcam.yaw = wrapPi(mcam.yaw + wrapPi(atan2f(d.z, d.x) - atan2f(now_.z, now_.x)) * .3f), mcam.freeT = 2;
    mcam.pitch = clampf(mcam.pitch - .3f * (d.y / std::max(1.f, len(flat(d))) - now_.y / len(flat(now_))), -.75f, 1.25f);
    if (w < 2) want[K_AIM] = true;
    if (in > 2.8f && !done) want[K_FIRE] = w == 1 || w == 2 || (int)(in * 60) % 18 < 3;
  }
};
Range range;
void armyLog(float t) {
  static const char *S[] = {"whole", "smokes", "track off", "turret stuck", "burns"};
  const Vehicle *h = hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
  fprintf(stderr, "army t %.0f clock %.0f told %d here %d waves %d stars %d unseen %.1f shots %d hits %d | he mode %d hp %.2f %s %.2f health %.2f at %.0f %.0f\n", t, army.clock, army.told, army.here, army.waves, hero.stars(), police.unseen, army.shots, army.hits, (int)hero.mode, hero.hp, h ? S[Army::step_(h->beaten)] : "on foot", h ? h->beaten : 0, h ? h->health : 0, hero.p.x, hero.p.z);
  for (auto &q : army.u)
    if (q.on) {
      const Vehicle &c = cars.v[q.car];
      fprintf(stderr, "  %s %.0f m off, %.1f m/s, %s %.2f, sees %d, out %d, wrecked %d, at %.0f %.0f\n", c.name(), len(c.p - hero.p), len(c.v), S[Army::step_(c.beaten)], c.beaten, q.sees, q.out, c.wrecked, c.p.x, c.p.z);
    }
}
void duel(const Cue &c, float t, bool *want) {
  const int k = (int)c.n[0];
  if (hero.veh < 0 || !armoured(cars.v[hero.veh].kind)) return;
  if (k == 3) return void(want[K_ENTER] = fmodf(t, 1.f) < .1f);
  if (k == 1) return;
  const Vehicle &me = cars.v[hero.veh];
  if (k == 2 || k == 4) {
    want[K_UP] = me.speed() < 11;
    float s;
    if (const int l = gMap.nearest(me.p, &s, me.fwd()); l >= 0) {
      vec3 d;
      const vec3 to = me.local(gMap.at(l, std::min(s + 16, gMap.lane[l].len), &d));
      want[to.z > 0 ? K_RIGHT : K_LEFT] = fabsf(atan2f(to.z, to.x)) > .06f;
    }
    if (k == 2) return;
  }
  const Vehicle *b = nullptr;
  for (auto &q : army.u)
    if (q.on && !q.out)
      if (const Vehicle &o = cars.v[q.car]; W.clear(me.at({0, 3, 0}), o.at({0, 1.6f, 0})) && (!b || len(o.p - hero.p) < len(b->p - hero.p))) b = &o;
  if (!b) return;
  const vec3 d = b->at({0, 1.5f, 0}) - player.camEye, at = b->at({0, 1.5f, 0}) - me.at({0, 2.2f, 0});
  mcam.mode = 2, mcam.freeT = 2;
  mcam.yaw = wrapPi(mcam.yaw + wrapPi(atan2f(d.z, d.x) - atan2f(player.camLook.z, player.camLook.x)) * .2f);
  mcam.pitch = clampf(mcam.pitch - .2f * (d.y / std::max(1.f, len(flat(d))) - player.camLook.y / len(flat(player.camLook))), -.75f, 1.25f);
  if (fabsf(wrapPi(me.yaw() + me.aim - atan2f(at.z, at.x))) < .03f) want[K_FIRE] = me.kind == VK_LAV || (int)(t * 60) % 18 < 3;
}
