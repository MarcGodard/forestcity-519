// ============================================================================
//  THE BEAM
//      Shift+T on the big map and a click on it: he dissolves in light and
//      stands there. Told to him who has every card and every tape. For all
//      others it takes Control too, and nobody tells them: not the help, the
//      keys or the README.
// ============================================================================

struct Beam {
  enum Phase { OFF, OUT, DARK, IN } ph = OFF;
  static constexpr float LEN = 2.1f;
  float t = 0;
  vec3 to;          // y: the ground there
  int camWas = 0;
  long pics = 0;
  bool parked = false;  // on a slope too he stands until he drives off
  bool on() const { return ph != OFF; }

  int told = -1;
  static bool keys(const Input &in) { return in.hit[K_T] && in.down[K_MANUAL] && (in.down[K_X] || cards.whole()); }  // K_X: Control
  void tell() {  // when the last of them is found, and not at the start of a game that has them all
    const int k = cards.whole();
    if (told == 0 && k && !gEnv.live) {
      gDash.say("EVERY CARD, EVERY TAPE", "The whole town is yours", 0xffc020, 6);
      gDash.talk("NOTE, FOLDED SMALL", "Forty cards, sixty tapes. You have stood on every corner of this town, so it lets you skip the way there.", 9);
      gDash.talk("NOTE, FOLDED SMALL", "Open the map, hold SHIFT and press T. Then click where you want to be.", 12);
    }
    told = k;
  }

  // ---- when not: a line for the map, or null ----
  static const char *why() {
    return gEnv.live || net.shared() ? "NOT AMONG OTHERS" : busy();
  }
  static const char *busy() {
    if (hero.dead || hero.busted || hero.mode == PM_ENTER) return "NOT NOW";
    if (hero.heat > 0) return "NOT WITH THE POLICE AFTER YOU";
    if (hero.mode == PM_RIDE) return gRail.on == Fair::WHEEL ? "NOT ON THE WHEEL" : gRail.on ? "NOT ON A TRAIN" : "NOT ON A BUS";
    if (hero.mode == PM_SPORT || sports.now || sports.pot || speedway.signedIn || fair.game >= 0) return "NOT DURING A GAME";
    if (missions.cur >= 0 || missions.talking()) return "NOT DURING A JOB";
    if (hero.mode == PM_SWIM) return "NOT IN THE WATER";
    if (hero.riding()) {
      const Vehicle &c = cars.v[hero.veh];
      if (waterY(c.p.x, c.p.z) > c.p.y + .3f) return "NOT IN THE WATER";
      bool down = twoWheels(c) ? gBikes[c.id].mode == BM_ROLL : false;
      for (bool q : c.contact) down |= q;
      if (!down || (flies(c.kind) && c.p.y > W.ground(c.p.x, c.p.z, c.p.y + 1).y + 1)) return "NOT IN THE AIR";
      if (flies(c.kind)) return "NOT WITH WINGS";  // no street is wide enough for them
      if (c.wrecked) return "NOT IN A WRECK";
    } else if (hero.mode == PM_BOARD ? sk8.st != SK_GROUND : hero.mode != PM_FOOT || !player.ground)
      return "NOT IN THE AIR";
    if (player.plat >= 0 || player.act == Player::A_CLIMB || casino.at >= 0 || garages.busy() || estate.idle.kind || places.busy() || places.dipT >= 0) return "NOT NOW";
    return nullptr;
  }
  static bool twoWheels(const Vehicle &c) { return c.s().cls != VC_CAR; }

  // ---- a place to stand ----
  static bool near_(const std::vector<vec3> &p, vec3 q, float r) {
    for (size_t i = 1; i < p.size(); i++) {
      const vec3 e = flat(p[i] - p[i - 1]), d = flat(q - p[i - 1]);
      if (len(d - e * sat(dot(d, e) / std::max(1e-4f, dot(e, e)))) < r) return true;
    }
    return false;
  }
  static bool rails(vec3 q, float r) {
    for (auto &k : gTown.rail)
      if (q.x > k.lo.x - r && q.x < k.hi.x + r && q.z > k.lo.y - r && q.z < k.hi.y + r && near_(k.p, q, r)) return true;
    return false;
  }
  static bool within(float x, float z, float m) {
    return x > std::max(gTown.x0, MAP_X0) + m && x < std::min(gTown.x1, MAP_X1) - m && z > std::max(gTown.z0, MAP_Z0) + m && z < std::min(gTown.z1, MAP_Z1) - m;
  }
  // What the city pack alone can tell, so that nothing has to be loaded for it.
  static bool dry(vec3 &p) {
    if (!within(p.x, p.z, 25) || gTown.wet(p.x, p.z)) return false;
    const TownClass k = gTown.at(p.x, p.z);
    if (k == TC_ROAD || k == TC_WATER || k == TC_DECK || k == TC_APRON || k == TC_GRAVEL || k == TC_BANK || k == TC_SOFFIT) return false;
    vec2 s;
    p.y = gTown.lift(p.x, p.z, &s);
    if (len(s) > .5f || gTown.cutAt(p.x, p.z) || rails(p, 4.5f)) return false;
    if (gMap.nearest(p, nullptr, {0, 0, 0}, true, 2.6f) >= 0) return false;
    if (k == TC_LOT)
      for (int i : traffic.spotBin[((int)floorf(p.x / 40) & 63) * 64 + ((int)floorf(p.z / 40) & 63)])
        if (len(flat(traffic.spot[i].p - p)) < 3.4f) return false;
    return true;
  }
  // With the houses built: room, sky above, and a way out of whatever yard it is.
  static bool stands(vec3 &p) {
    const float y = gTown.lift(p.x, p.z);
    p.y = W.ground(p.x, p.z, y + .8f).y;
    vec3 q = p, n;
    if (fabsf(p.y - y) > .5f || !Player::roomAt(p) || (W.collide(q, .5f, .42f, 1.7f, n) && len(q - p) > .02f)) return false;
    if (W.ray(p + vec3{0, .9f, 0}, {0, 1, 0}, 60, true) < 59.9f) return false;
    static constexpr int N = 14;
    std::vector<float> h((2 * N + 1) * (2 * N + 1), 1e9f);
    std::vector<std::pair<int, int>> go{{0, 0}};
    h[N * (2 * N + 1) + N] = p.y;
    for (size_t i = 0; i < go.size(); i++) {
      const auto [a, b] = go[i];
      if (a * a + b * b >= (N - 1) * (N - 1)) return true;  // ten metres away on his own feet
      const float was = h[(a + N) * (2 * N + 1) + b + N];
      for (auto [x, z] : {std::pair<int, int>{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
        float &o = h[(a + x + N) * (2 * N + 1) + b + z + N];
        if (o < 1e8f) continue;
        vec3 c{p.x + (a + x) * .8f, 0, p.z + (b + z) * .8f};
        c.y = W.ground(c.x, c.z, was + .5f).y;
        o = c.y;
        if (c.y > was - 1.2f && Player::roomAt(c)) go.push_back({a + x, b + z});
      }
    }
    return false;
  }
  static void load(vec3 p, vec3 &at) {
    if (len(flat(p - at)) > 40) W.stream(p, {0, 0, 0}, true), at = p;
  }
  // Rings about the place he pointed at, wider and wider: the first dry spot, and with the houses there the first he can stand on.
  template <class F>
  static bool rings(vec2 w, F ok) {
    for (float R = 0; R < 9000; R += R < 14 ? .7f : R * .05f) {
      const int n = R > 0 ? std::min(64, std::max(8, (int)(TAU * R / 1.6f))) : 1;
      for (int k = 0; k < n; k++) {
        const float a = TAU * (k + .37f * fmodf(R, 1)) / n;
        vec3 p{w.x + cosf(a) * R, 0, w.y + sinf(a) * R};
        if (dry(p) && ok(p)) return true;
      }
    }
    return false;
  }
  bool foot(vec3 &o) const {
    vec3 at{1e6f, 0, 0};
    int tries = 0;
    return rings({to.x, to.z}, [&](vec3 p) {
      if (++tries > 6000) return true;
      load(p, at);
      return stands(p) ? o = p, true : false;
    }) && tries <= 6000;
  }

  // ---- a place for what he drives ----
  struct Pose {
    vec3 p, d;
    float far_ = 0;
    int lane = -1;
  };
  // front, back: how far it reaches from its middle, with a trailer. Lanes first, and rows of a parking lot for what fits into one.
  static std::vector<Pose> kerbs(vec2 w, float front, float back, bool lots) {
    std::vector<Pose> o;
    const vec3 c{w.x, 0, w.y};
    for (int i = 0; i < (int)gMap.lane.size(); i++) {
      const Lane &l = gMap.lane[i];
      const TownRoad &r = gTown.road[l.road];
      const float a = back + 5, b = l.len - front - 9;
      if (l.link || l.bay || b < a || r.tunnel() || r.dips || r.low || r.atop || r.bridge()) continue;
      Pose q;
      q.far_ = 1e9f, q.lane = i;
      float at = 0;
      for (size_t k = 1; k < l.p.size(); k++) {
        const vec3 e = flat(l.p[k] - l.p[k - 1]), d = flat(c - l.p[k - 1]);
        const float u = sat(dot(d, e) / std::max(1e-4f, dot(e, e))), m = len(d - e * u);
        if (m < q.far_) q.far_ = m, at = lerp(l.d[k - 1], l.d[k], u);
      }
      at = clampf(at, a, b);
      const float pen = (l.right >= 0 ? 3.f : 0) + (l.spd > 21 ? 250.f : 0);  // at the kerb, and not in the middle of a highway while another street is near
      for (float s : {at, at + 9, at - 9, at + 25, at - 25, at + 60, at - 60}) {
        if (s < a || s > b) continue;
        vec3 e, g;
        gMap.at(i, s - 4, &e), gMap.at(i, s + 4, &g);
        if (dot(e, g) < .97f) continue;  // in a bend he would stand across it
        q.p = gMap.at(i, s, &q.d);
        q.far_ = len(flat(q.p - c)) + pen;
        o.push_back(q);
      }
    }
    if (lots)
      for (auto &k : traffic.spot) {
        if (!k.lot || k.home || k.pit || k.kept || flies(k.kind) || armoured(k.kind) || VEH[k.kind].half.x > 3.2f || traffic.wanted(k)) continue;
        Pose q;
        q.p = k.p, q.d = yawDir(k.yaw), q.far_ = len(flat(k.p - c));
        o.push_back(q);
      }
    const size_t n = std::min<size_t>(o.size(), 600);
    std::partial_sort(o.begin(), o.begin() + n, o.end(), [](const Pose &a, const Pose &b) { return a.far_ < b.far_; });
    o.resize(n);
    return o;
  }
  static bool fits(const Pose &q, const VehSpec &s, float front, float back, int own, int tow) {
    const float r = s.half.z + .12f, y = W.ground(q.p.x, q.p.z, gTown.lift(q.p.x, q.p.z) + .5f).y, high = s.cy + s.half.y + .5f;
    float was = y;
    if (!within(q.p.x, q.p.z, 40)) return false;
    for (int e : {1, -1}) {
      was = y;
      for (float x = 0; x <= (e > 0 ? front : back) + .4f; x += .7f) {
        vec3 p = q.p + flat(q.d) * (e * x), n;
        p.y = W.ground(p.x, p.z, was + .4f).y;
        if (fabsf(p.y - was) > .22f || fabsf(p.y - gTown.lift(p.x, p.z)) > .45f || gTown.wet(p.x, p.z) || rails(p, r + 2.5f)) return false;
        was = p.y;
        vec3 c = p;
        if (W.collide(c, r, .25f, high, n) && len(c - p) > .03f) return false;
        if (W.ray(p + vec3{0, .5f, 0}, {0, 1, 0}, high + 1) < high + .9f) return false;
        for (auto &o : cars.v)  // of the traffic nothing stays, see Game::beamed()
          if (o.on && o.id != own && o.id != tow && (o.his || o.mission || o.guest) && len(flat(o.p - p)) < r + o.s().half.x + .5f) return false;
      }
    }
    return true;
  }
  static void set(Vehicle &c, vec3 p, float yaw) {
    vec2 s;
    p.y = W.ground(p.x, p.z, gTown.lift(p.x, p.z, &s) + .5f).y;
    const vec3 n = Town::normal(s);
    c.p = p + vec3{0, .03f, 0}, c.q = qbasis(norm(projPlane(yawDir(yaw), n)), n);
    c.v = c.w = {0, 0, 0}, c.mode = VM_SIM, c.idle = 0, c.steer = 0, c.lean = 0, c.gear = 1, c.lane = -1, c.marking = 0, c.hitV = 0, c.in = VehCtl();
    for (int w = 0; w < 4; w++) c.wv[w] = 0, c.susp[w] = SUSP_REST;
    gBikes[c.id] = Bike();  // begins afresh from where the vehicle stands
  }
  // He pointed at a gas station: beside a pump, as near as Player::fuel() wants it.
  bool pumps(Vehicle &c) const {
    const vec3 h = c.s().half;
    std::vector<std::pair<float, vec3>> all;
    W.stream(to, {0, 0, 0}, true);
    for (auto &q : W.props)
      if (q.kind == PR_PUMP && !q.broken && len(flat(q.p - to)) < 45) all.push_back({len(flat(q.p - to)), q.p});
    std::sort(all.begin(), all.end(), [](auto &a, auto &b) { return a.first < b.first; });
    for (auto &[d, p] : all)
      for (int k = 0; k < 16; k++) {
        const float yaw = TAU * k / 16;
        const vec3 f = yawDir(yaw);
        Pose q;
        q.p = p + vec3{-f.z, 0, f.x} * (h.z + 1.1f), q.d = f;
        if (!fits(q, c.s(), h.x, h.x, c.id, -1)) continue;
        set(c, q.p, yaw);
        hero.p = c.p, hero.yaw = yaw, hero.v = {0, 0, 0};
        player.knock = Player::Knock();
        return true;
      }
    return false;
  }
  bool wheels() const {
    Vehicle &c = cars.v[hero.veh], *t = cars.mate(c);
    const float front = c.s().half.x, back = t ? -HITCH.x + KINGPIN.x + t->s().half.x : front;
    if (!t && pumps(c)) return true;
    vec3 at{1e6f, 0, 0};
    for (const Pose &q : kerbs({to.x, to.z}, front, back, front < 2.7f && !t)) {
      load(q.p, at);
      if (!fits(q, t && t->s().half.z > c.s().half.z ? t->s() : c.s(), front, back, c.id, t ? t->id : -1)) continue;
      const float yaw = atan2f(q.d.z, q.d.x);
      set(c, q.p, yaw);
      if (t) {
        const vec3 h = c.at(HITCH), d = yawDir(yaw);
        set(*t, {h.x - d.x * KINGPIN.x, 0, h.z - d.z * KINGPIN.x}, yaw);
      }
      hero.p = c.p, hero.yaw = yaw, hero.v = {0, 0, 0};
      player.knock = Player::Knock();
      return true;
    }
    return W.stream(hero.p, {0, 0, 0}, true), false;  // the tries have let go of the streets round him
  }
  // In the dark. False: no such place, and he stays where he is.
  bool land() const {
    if (hero.riding()) return wheels();
    vec3 p;
    if (!foot(p)) return W.stream(hero.p, {0, 0, 0}, true), false;
    player.toFoot(p, hero.yaw);
    hero.v = player.hv = {0, 0, 0};
    return true;
  }

  // ---- the course of it ----
  void begin(vec2 w) {
    to = {w.x, gTown.lift(w.x, w.y), w.y};
    if (hero.mode == PM_BOARD) sk8.vel = {0, 0, 0}, player.leaveBoard();
    W.ahead = to;  // built while he glitters
    ph = OUT, t = 0, parked = false;
    gBeamThin = 0;
    camWas = mcam.mode, mcam.mode = 0;
    snd.play(SX_BEAM, .75f);
  }
  void quit() {
    if (!on()) return;
    parked = ph == IN;
    if (ph == OUT) W.ahead = {1e6f, 0, 1e6f};
    ph = OFF, gBeamThin = 0;
    mcam.mode = camWas;
  }
  // Every tick, before anything moves: what he drives is held where it is.
  void hold(float dt, const Input &in) {
    if (!on() && !parked) return;
    if (!hero.riding()) return void(parked = false);
    Vehicle &c = cars.v[hero.veh];
    if (!on() && (fabsf(in.along()) > .03f || in.down[K_OLLIE] || in.down[K_KICK] || (in.felt() && in.gas + in.brake > .03f) || len(c.v) > .8f)) return void(parked = false);
    const float k = expf(-6 * dt);
    c.v = {c.v.x * k, c.v.y, c.v.z * k}, c.w = c.w * k;
    if (Bike &b = gBikes[c.id]; twoWheels(c) && b.gen == c.gen) b.s *= k, b.lastV = c.v;  // else it is taken for a blow
  }
  // Every picture. True: now, in the dark, he is to be put there.
  bool step(float dt) {
    if (!on()) return false;
    t += dt, pics++;
    const bool whole = !hero.dead && !hero.busted && (hero.mode == PM_FOOT || hero.riding());
    if (ph == OUT && (!whole || hero.heat > 0)) return quit(), false;  // run over, arrested: nothing comes of it
    if (ph == IN && !whole) return quit(), false;
    if (ph == OUT && t > LEN) return ph = DARK, t = 0, true;
    if (ph == DARK && t > .22f) ph = IN, t = 0, snd.play(SX_BEAM, .75f, 0, .94f);
    if (ph == IN && t > LEN) quit();
    const float x = 4 * (1 - solid());
    static const float J[] = {.12f, .62f, .37f, .87f};
    gBeamThin = on() ? clampi((int)(x + J[pics & 3]), 0, 4) : 0;
    return false;
  }
  static int clampi(int a, int lo, int hi) { return std::max(lo, std::min(a, hi)); }
  float solid() const { return ph == OUT ? 1 - smooth(.55f, 1.5f, t) : ph == DARK ? 0 : ph == IN ? smooth(.55f, 1.5f, t) : 1; }
  float light() const { return ph == OUT ? smooth(0, .7f, t) * smooth(LEN - .05f, 1.45f, t) : ph == IN ? smooth(.0f, .6f, t) * smooth(LEN, 1.35f, t) : 0; }
  float dark() const { return ph == OUT ? smooth(LEN - .28f, LEN - .02f, t) : ph == DARK ? 1 : ph == IN ? 1 - smooth(0, .35f, t) : 0; }

  // ---- the light: put among the particles for one picture, Beacons::clear() takes it out ----
  static void part(vec3 p, vec3 v, float w, float h, vec3 c, float a, int kind) { fx.ps.push_back({p, v, 1, 1, w, h, c, a, kind, 0, 0, Beacons::TAG}); }
  void draw(const Snap &s, const View &v) const {
    const float k = light();
    if (k < .01f) return;
    const vec3 gold{1.f, .60f, .16f}, blue{.30f, .62f, 1.f};
    const VehS *c = s.veh >= 0 && (s.mode == PM_CAR || s.mode == PM_BIKE) ? &s.veh_[s.veh] : nullptr;
    const VehSpec *q = c ? &VEH[c->kind] : nullptr;
    const vec3 h = c ? vec3{q->half.x + .15f, (q->cy + q->half.y + (s.mode == PM_BIKE ? .75f : .15f)) * .5f, q->half.z + (s.mode == PM_BIKE ? .25f : .12f)} : vec3{.34f, .98f, .34f};
    const auto at = [&](vec3 l) { return c ? c->p + qrot(c->q, l) : s.pos + l; };
    // beams side by side, each breathing on its own
    const int n = c ? std::max(3, (int)(h.x * 2 / .8f)) : 3;
    for (int i = 0; i < n; i++) {
      const float x = c ? lerp(-h.x, h.x, (i + .5f) / n) : (i - 1) * .13f, b = .75f + .25f * sinf(s.t * (5 + i % 3) + i * 2.1f), H = h.y * 2 + .9f;
      vec3 p = at({x, H * .5f, 0});
      const vec3 e = flat(v.eye - p);
      const float d = len(e);
      if (d < (c ? h.z : .4f) + .1f) continue;
      p += e / d * (c ? h.z : .4f);  // before him, or he would cut it in two
      part(p, {0, 0, 0}, c ? h.z * 1.05f + .15f : .34f, H * .5f, i % 3 == 1 ? blue : gold, (c ? 1.1f / n : .23f) * k * b * smooth(.7f, 2.6f, d), Fx::COLUMN);
    }
    // glitter: every grain lives a third of a second at a place of its own and floats up a little
    const int N = c ? std::min(1300, 260 + (int)(h.x * h.y * 210)) : 420;
    for (int i = 0; i < N; i++) {
      const float u = s.t * 2.9f + i * .61803f;
      Rng r((uint32_t)i * 7919u + (uint32_t)(long)floorf(u) * 104729u + 11u);
      r.f();
      const float a = u - floorf(u), g = sinf(PI * a), top = r.f();
      vec3 l;
      if (c) {
        l = {r.r(-1, 1), r.f(), r.r(-1, 1)};
        const int f = r.i(5);  // most of it on the skin
        if (f < 2) l.x = f ? 1 : -1;
        else if (f < 4) l.z = f & 1 ? 1 : -1;
        l = {l.x * h.x, l.y * h.y * 2, l.z * h.z};
      } else {
        const float w = TAU * r.f(), R = h.x * sqrtf(r.f()) * (top > .85f ? .6f : 1);
        l = {cosf(w) * R, top * h.y * 2, sinf(w) * R};
      }
      l.y += a * .16f;
      const vec3 col = r.chance(.6f) ? gold : r.chance(.75f) ? blue : vec3{1, .97f, .88f};
      const float big = r.f(), z = (.008f + .016f * big * big) * (c ? 1.5f : 1.25f), al = k * g * (.45f + .55f * big);
      part(at(l), {0, 0, 0}, z, z, col, al, Fx::SPARK);
      if (big > .93f && len(at(l) - v.eye) > 1.2f)  // a glint with four rays
        for (vec3 d : {vec3{0, 6.f, 0}, norm(cross(v.at - v.eye, {0, 1, 0})) * 5.f}) part(at(l), d, z * .5f, z * .5f, col, al * .9f, Fx::SPARK);
    }
    R.light(at({0, h.y * 1.1f, 0}), (gold * .65f + blue * .35f) * (2.1f * k), c ? 9 + h.x : 7);
  }
};
static Beam beam;
