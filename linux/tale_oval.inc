  // Hands for LEFTS ONLY (src/tale_oval.h), included by play.inc. They only press keys.
  //   taledrive=v,k  drives to the goal of the job by the streets, at most v m/s, and stops there; k 1: brakes hard now and then (give a span)
  //   ovalplay=grip,share  laps with the grip a person believes in, 1.05 careful to 1.4 bold; on foot puts the wheels on (give a span)
  //   taleman=v,grip  all of it: drives, gets out, walks, looks, gets back in, laps; beside taleplay=k,1, which presses E and answers, and gigrun=v,1,1, which drives among others (give a span)
  static void walkTo(vec3 g, bool *want, float stop = 1.1f) {
    static int stuck = 0;  // something in the way: round it
    const vec3 d = flat(g - hero.p);
    if (len(d) < stop) return;
    stuck = stuck > 0 ? stuck - 1 : len(flat(hero.v)) < .4f ? stuck - 1 : 0;
    static int side = 0;  // now this way round, now that, and farther each time
    if (stuck < -40) stuck = 60 + 40 * (++side % 5);
    if (len(flat(hero.v)) > 2 && stuck == 0 && rand() % 600 == 0) side = 0;
    mcam.yaw = atan2f(d.z, d.x), want[K_UP] = stuck <= 0, want[side & 1 ? K_RIGHT : K_LEFT] = stuck > 0, want[K_MANUAL] = len(d) > 6;
  }
  static void taleMan(const Cue &c, bool *want) {
    static int n = 0, mine = -1;
    n++;
    const tale::Run *r = stories.run_;
    if (!r || r->at < 0 || r->at >= (int)r->ch.step.size() || missions.talking() || places.busy()) return;
    const tale::Step &q = r->ch.step[r->at];
    using T = tale::Step;
    if (q.kind == T::DO && (r->c == 2 || r->c == 3 || r->c == 7)) {
      Cue o = c;
      o.n[0] = c.n[1], o.n[1] = 1;
      return ovalHands(o, want);
    }
    if (hero.veh >= 0) mine = hero.veh;
    if (gDash.tipT > 0 && gDash.tip.compare(0, 3, "E: ") == 0 && hero.veh < 0) return;  // taleplay presses it
    const bool goal = gDash.goalOn || q.kind == T::FIND;
    const vec3 g = q.kind == T::FIND ? q.to.at() : gDash.goalOn ? gDash.goal : hero.p;
    const float d = len(flat(g - hero.p));
    const bool feet = q.kind == T::FIND || q.kind == T::TAKE || q.kind == T::GIVE || q.kind == T::HOLD || q.kind == T::TALK;
    if (hero.veh < 0) {
      const bool seat = q.kind == T::RIDE || q.kind == T::DRIVE || q.kind == T::TOW || (q.kind == T::DO && r->c == 4) || (goal && d > 90);
      int v = q.slot >= 0 && q.kind == T::DRIVE ? missions.car[q.slot].i : mine >= 0 && cars.v[mine].on && !cars.v[mine].wrecked && len(flat(cars.v[mine].p - hero.p)) < 120 ? mine : missions.car[2].i;
      if (seat && v < 0) {  // his own, he came in it
        v = cars.spawn(VK_SEDAN, onLand(hero.p + yawDir(hero.yaw) * 7.f + vec3{0, .5f, 0}), hero.yaw);
        fprintf(stderr, "taleman: a car for him\n");
      }
      if (seat && v >= 0) {
        mine = v;
        const Vehicle &b = cars.v[v];
        const vec3 door = b.at({.1f, 0, -b.s().half.z - .7f});
        if (len(flat(b.p - hero.p)) < 3.4f) return want[K_ENTER] = n % 90 == 0, void();
        return walkTo(door, want, .5f);
      }
      if (goal && hero.mode == PM_FOOT) walkTo(g, want);
      if (q.kind == T::FIND && d < 6) mcam.yaw = atan2f(g.z - hero.p.z, g.x - hero.p.x), mcam.pitch = -.35f;
      return;
    }
    if (taleRoad) return;  // gigrun=v,1,1 has the wheel
    if (feet && d < 34) return len(hero.v) > .6f ? want[K_DOWN] = true : want[K_ENTER] = n % 90 == 0, void();
    Cue o = c;
    o.n[1] = 0;
    const bool was = gDash.goalOn;
    const vec3 to = gDash.goal;
    gDash.goalOn = goal, gDash.goal = g;
    taleHands(o, want);
    gDash.goalOn = was, gDash.goal = to;
  }
  static void taleHands(const Cue &c, bool *want) {
    static std::vector<vec3> way;
    static vec3 to{0, 0, 0};
    static size_t k = 0;
    static int n = 0, back = 0;
    n++;
    if (hero.veh < 0 || !gDash.goalOn) return;
    if (tale::Run *r = stories.run_; r && r->at >= 0 && r->ch.step[r->at].kind == tale::Step::TOW && !r->hook)  // backing up to the hook is the one thing they do not do by keys
      if (Vehicle *o = r->car(r->ch.step[r->at].slot)) {
        Vehicle &h = cars.v[hero.veh];
        h.p = onLand(o->at({o->s().half.x + 3.6f + h.s().half.x, .5f, 0})) + vec3{0, .1f, 0}, h.q = o->q, h.v = h.w = {0, 0, 0}, way.clear();
        return;
      }
    const Vehicle &v = cars.v[hero.veh];
    const bool fresh = way.empty() || len(flat(gDash.goal - to)) > 5;
    if (way.empty() || len(flat(gDash.goal - to)) > 5 || (n % 600 == 0 && len(flat(v.p - way[std::min(k, way.size() - 1)])) > 40)) to = gDash.goal, way = gMap.route(v.p, to, norm(flat(to - v.p))), way.push_back(to), k = 0;
    static const vec3 LAWN{-10575, 0, 2880};
    if (way.size() > 1 && fresh && len(flat(v.p - LAWN)) < 40 && len(flat(to - LAWN)) > 80) way = gMap.route({-10596, v.p.y, 2966}, to, norm(flat(to - v.p))), way.insert(way.begin(), {vec3{-10574, v.p.y, 2912}, vec3{-10594, v.p.y, 2958}}), way.push_back(to), k = 0;
    const float s = dot(v.v, v.fwd());
    if (len(flat(to - v.p)) < 55) k = way.size() - 1;
    while (k + 1 < way.size() && len(flat(way[k] - v.p)) < 5 + fabsf(s) * .45f) k++;
    float vt = c.n[0], left = len(flat(way[k] - v.p));
    for (size_t i = k; i + 1 < way.size() && left < 70; i++) {  // slower before a bend
      const vec3 a = norm(flat(way[i] - (i ? way[i - 1] : v.p))), b = norm(flat(way[i + 1] - way[i]));
      const float turn = 1 - dot(a, b);
      if (turn > .04f) vt = std::min(vt, std::max(turn > .5f ? 4.f : 8.f, sqrtf(std::max(0.f, left - 6) * 4)) + 1);
      left += len(flat(way[i + 1] - way[i]));
    }
    vt = std::min(vt, sqrtf(std::max(0.f, len(flat(to - v.p)) - 3) * 3.2f));
    if (const tale::Run *r = stories.run_; r && r->hook) vt = std::min(vt, 9.f);
    static int held = 0;  // waits behind what is in the lane, but not for ever
    float lane = 99;
    for (const Vehicle &o : cars.v)
      if (o.on && o.id != v.id && fabsf(o.p.y - v.p.y) < 3)
        if (const vec3 q = v.local(o.p); q.x > 0 && q.x < 50 && fabsf(q.z) < 1.2f + o.s().half.z && dot(o.v, v.fwd()) > -2)
          lane = std::min(lane, sqrtf(std::max(0.f, q.x - v.s().half.x - o.s().half.x - 3) * 5) + std::max(0.f, dot(o.v, v.fwd())));
    held = lane < 2 && fabsf(s) < 1 ? held + 1 : held > 900 ? held + 1 : 0;
    if (held == 600 || held == 900) back = 150;
    if (held > 1200) held = 0;
    if (held < 900) vt = std::min(vt, lane);
    if (c.n[1] > 0 && n % 900 < 40) vt = 0;
    vec3 aim = way[k];
    if (k + 1 < way.size() && len(flat(aim - v.p)) > 4) {  // the way runs along the middle of the road: keep right
      const vec3 d = norm(flat(k ? way[k] - way[k - 1] : way[k] - v.p));
      aim = aim + vec3{-d.z, 0, d.x} * 1.8f;
    }
    const vec3 l = v.local(aim);
    const float off = atan2f(l.z, l.x), now = .02f + (n % 6) * .025f;
    static float stuck = 0;
    stuck = fabsf(s) < .4f && vt > 2 ? stuck + 1 : 0;
    if (stuck > 150) back = 110, stuck = 0;
    if (back > 0) return back--, want[K_DOWN] = true, want[off > 0 ? K_LEFT : K_RIGHT] = true, void();
    want[K_RIGHT] = off > now, want[K_LEFT] = off < -now;
    want[K_UP] = s < vt - .3f, want[K_DOWN] = s > vt + 1 || (vt < .8f && s > .3f);
  }
  //   hurt8=k  number 8 loses a wheel (1) or stands with her nose to the wall (2)
  static void hurt8(int k) {
    Vehicle *v = missions.veh(1);
    if (!v) return void(fprintf(stderr, "hurt8: she is not there\n"));
    if (k == 1) v->health = 0, v->broken |= 1u << VP_WHEEL_FL;
    else v->p = v->p + v->right() * 6.f, v->q = qaxis({0, 1, 0}, -v->yaw() - PI / 2), v->v = v->w = {0, 0, 0};
    fprintf(stderr, "hurt8: %d at %.0f %.0f\n", k, v->p.x, v->p.z);
  }
  //   racenight=grip  a race night by keys: to the shed, signs in, time trial, heat, feature (give a span)
  static void raceNight(const Cue &c, bool *want) {
    static int n = 0, stage = -1;
    n++;
    Speedway &S = speedway;
    const Speedway::Entry *q = S.me();
    if (S.stage != stage || n % 1200 == 0) {
      stage = S.stage;
      fprintf(stderr, "night: stage %d session %d signed %d laps %d best %.3f out %d place %d day %d starts %d top %d ahead8 %d hour %.2f at %.0f %.0f veh %d hp %.2f | %s | %s\n", stage, S.session, S.signedIn, q ? q->laps : -9, q ? q->best : 0, q ? q->out : -1, q ? q->place : 0, S.day, S.starts, S.top, S.ahead8, gEnv.hour, hero.p.x, hero.p.z, hero.veh, hero.veh >= 0 ? cars.v[hero.veh].health : 0, gDash.task.c_str(), gDash.tipT > 0 ? gDash.tip.c_str() : "");
    }
    if (places.dipT >= 0) return;
    if (gDash.tipT > 0 && (gDash.tip.compare(0, 10, "E: sign in") == 0 || gDash.tip.compare(0, 9, "E: to the") == 0)) return n % 30 == 0 ? want[K_ACT] = true, void() : void();
    if (!S.signedIn) {
      if (hero.veh < 0 && S.day != gEnv.day) walkTo({Speedway::SHED.x, hero.p.y, Speedway::SHED.y}, want);
      return;
    }
    if (hero.veh < 0) return want[K_ENTER] = n % 90 == 0, void();
    if (!q || q->out || q->home || S.stage == Speedway::WAIT || S.stage == Speedway::OVER) return want[K_DOWN] = dot(cars.v[hero.veh].v, cars.v[hero.veh].fwd()) > .5f, void();
    const Vehicle &v = cars.v[hero.veh];
    const Oval &O = gTown.oval;
    float left;
    const float s = O.along({v.p.x, v.p.z}, &left), sp = dot(v.v, v.fwd()), R = O.round;
    float vt = S.limit(S.profile(c.n[0]), s + sp * .6f, 0), lane = -1.2f;
    if (S.stage == Speedway::PACE || S.stage == Speedway::CAUTION) {
      float room;
      const float gap = fmodf(S.nextTo(*q, room) - s + 2 * R, R);
      vt = std::min(vt, clampf(Speedway::PACE_V + ((gap > R * .7f ? gap - R : gap) - room) * .7f, 0, 34));
    } else
      for (auto &o : S.e) {  // round whoever is slower, behind him while there is no room
        const Vehicle *u = &o == q ? nullptr : S.car(o);
        if (!u || (o.out && len(flat(u->p - v.p)) > 40)) continue;
        float ol;
        const float os = O.along({u->p.x, u->p.z}, &ol), d = fmodf(os - s + R, R), w = len(u->v);
        if (d > 32 || d < 1 || w > sp + 1) continue;
        if (fabsf(ol - left) < 2.8f) {
          const float out = ol - 3.4f;
          lane = -out < O.wide(s).x - 1.4f ? out : lane;
          if (d < 9 + (sp - w) * 1.2f) vt = std::min(vt, w + .5f);
        } else if (ol > left && d < 12)
          lane = std::min(lane, ol - 3.2f);
      }
    lane = clampf(lane, 1.6f - O.wide(s).x, O.wide(s).y - 1.5f);
    if (left > O.wide(s).y + 2) vt = std::min(vt, 9.f);
    const vec2 to = O.place(s + 9 + std::max(0.f, sp) * .5f, lane);
    const vec3 l = v.local({to.x, v.p.y, to.y});
    const float off = atan2f(l.z, std::max(1.f, l.x)), now = .012f + (n % 6) * .022f;
    static int stuck = 0;
    stuck = stuck < 0 ? stuck + 1 : fabsf(sp) < 1 && vt > 3 ? stuck + 1 : 0;
    if (stuck > 150) stuck = -100;
    if (stuck < 0) return want[K_DOWN] = true, want[off > 0 ? K_LEFT : K_RIGHT] = true, void();
    want[K_RIGHT] = off > now, want[K_LEFT] = off < -now, want[K_UP] = sp < vt, want[K_DOWN] = sp > vt + 2.f;
  }
  //   ovalran=place  he has run a feature and came in there
  static void ovalHands(const Cue &c, bool *want) {
    static int n = 0;
    if (!n++)
      for (int k = 0; k < 2; k++)
        for (float s : {tale::oval::turns()[k].in, tale::oval::turns()[k].mid, tale::oval::turns()[k].out}) {
          const vec2 w = gTown.oval.wide(s), p = gTown.oval.place(s);
          fprintf(stderr, "cones: turn %d at %.0f m of %.0f, line %.1f %.1f, room %.1f to the wall, %.1f to the grass\n", k, s, gTown.oval.round, p.x, p.y, w.x, w.y);
        }
    if (hero.veh >= 0 && cars.v[hero.veh].kind == VK_STOCK) {
      const Vehicle &v = cars.v[hero.veh];
      const Oval &O = gTown.oval;
      float left;
      const float s = O.along({v.p.x, v.p.z}, &left), sp = dot(v.v, v.fwd());
      float vt = speedway.limit(speedway.profile(c.n[0]), s + sp * .6f, 0) * (c.n[1] > 0 ? c.n[1] : 1), lane = O.wide(s).y < 3 ? -1.2f : 0;
      const Vehicle *e = missions.veh(1);
      if (e) {
        float el;
        const float es = O.along({e->p.x, e->p.z}, &el), d = tale::oval::ahead(s, es), w = len(e->v);
        if (d < 45 && stories.run_ && stories.run_->c == 2 && w > 1) vt = std::min(vt, std::max(0.f, w + (d - 14) * .6f));
        else if (d < 22 && fabsf(el - left) < 2.6f && w < sp) lane = 3.2f;
      }
      if (left > O.wide(s).y + 2) vt = std::min(vt, 9.f), lane = O.wide(s).y - 2;
      const vec2 to = O.place(s + 9 + std::max(0.f, sp) * .5f, lane);
      const vec3 l = v.local({to.x, v.p.y, to.y});
      const float off = atan2f(l.z, std::max(1.f, l.x)), now = .012f + (n % 6) * .022f;
      static int stuck = 0;
      stuck = stuck < 0 ? stuck + 1 : fabsf(sp) < 1 && vt > 3 ? stuck + 1 : 0;
      if (stuck > 150) stuck = -100;
      if (stuck < 0) return want[K_DOWN] = true, want[off > 0 ? K_LEFT : K_RIGHT] = true, void();
      want[K_RIGHT] = off > now, want[K_LEFT] = off < -now, want[K_UP] = sp < vt, want[K_DOWN] = sp > vt + 2.5f;
      return;
    }
    if (hero.veh >= 0) return;
    // On foot: to the goal, E for what the screen asks, held until it says let go
    if (gDash.tipT > 0 && gDash.tip.compare(0, 5, "Hold ") == 0) return want[K_ACT] = true, void();
    if (gDash.tipT > 0 && gDash.tip.compare(0, 3, "E: ") == 0 && n % 20 == 0) return want[K_ACT] = true, void();
    vec3 g = gDash.goal;
    if (const Vehicle *v = missions.veh(1); v && stories.run_ && stories.run_->c == 3) {
      float best = 1e9f;
      for (auto &q : beacons.list)  // the corners that are still to be done
        if (const float d = len(flat(q.p - hero.p)); d < best && len(flat(q.p - v->p)) < 4) best = d, g = q.p;
    } else if (!gDash.goalOn)
      return;
    const vec3 d = flat(g - hero.p);
    if (const Vehicle *v = missions.veh(0); v && gDash.task.find("your car") != std::string::npos && len(flat(v->p - hero.p)) < 3.2f) return want[K_ENTER] = n % 90 == 0, void();
    if (len(d) < 1.1f) return;
    walkTo(g, want);
  }
