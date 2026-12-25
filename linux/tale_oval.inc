  // Hands for LEFTS ONLY (src/tale_oval.h), included by play.inc. They only press keys.
  //   taledrive=v,k  drives to the goal of the job by the streets, at most v m/s, and stops there; k 1: brakes hard now and then (give a span)
  //   ovalplay=grip,share  laps with the grip a person believes in, 1.05 careful to 1.4 bold; on foot puts the wheels on (give a span)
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
    if (c.n[1] > 0 && n % 900 < 40) vt = 0;
    const vec3 l = v.local(way[k]);
    const float off = atan2f(l.z, l.x), now = .02f + (n % 6) * .025f;
    static float stuck = 0;
    stuck = fabsf(s) < .4f && vt > 2 ? stuck + 1 : 0;
    if (stuck > 150) back = 110, stuck = 0;
    if (back > 0) return back--, want[K_DOWN] = true, want[off > 0 ? K_LEFT : K_RIGHT] = true, void();
    want[K_RIGHT] = off > now, want[K_LEFT] = off < -now;
    want[K_UP] = s < vt - .3f, want[K_DOWN] = s > vt + 1 || (vt < .8f && s > .3f);
  }
  //   ovalran=place  he has run a feature and came in there
  static void ovalHands(const Cue &c, bool *want) {
    static int n = 0;
    n++;
    if (hero.veh >= 0 && cars.v[hero.veh].kind == VK_STOCK) {
      const Vehicle &v = cars.v[hero.veh];
      const Oval &O = gTown.oval;
      float left;
      const float s = O.along({v.p.x, v.p.z}, &left), sp = dot(v.v, v.fwd());
      float vt = speedway.limit(speedway.profile(c.n[0]), s + sp * .6f, 0) * (c.n[1] > 0 ? c.n[1] : 1), lane = 0;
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
      if (const bool on = gDash.task.compare(0, 13, "To the corner") == 0; on || gDash.task.compare(0, 3, "Old") == 0 || gDash.task.compare(0, 8, "The next") == 0)
        for (int i = 3; i >= 0; i--)
          if ((v->broken >> (VP_WHEEL_FL + i) & 1) == on) {
            const vec3 p = v->at({i < 2 ? v->s().axF : v->s().axR, 0, (i & 1 ? 1.f : -1.f) * (v->s().half.z + .9f)});
            const float d = len(flat(p - hero.p));
            if (d < best) best = d, g = p;
          }
    } else if (!gDash.goalOn)
      return;
    const vec3 d = flat(g - hero.p);
    if (const Vehicle *v = missions.veh(0); v && gDash.task.find("your car") != std::string::npos && len(flat(v->p - hero.p)) < 3.2f) return want[K_ENTER] = n % 90 == 0, void();
    if (len(d) < 1.1f) return;
    mcam.yaw = atan2f(d.z, d.x), want[K_UP] = true, want[K_MANUAL] = len(d) > 5;
  }
