// ============================================================================
//  11i. THE WESTERN FAIR
//     In its ten days of September: a midway with a wheel to ride, three games
//     of skill, things to eat, a couple of dozen grown-ups, and lamps after
//     dark. Where everything stands and when: kit_fair.inc. The wheel goes by
//     the clock of the world; everything else is his own, so among others each
//     plays at the same stalls without seeing the others play.
// ============================================================================
struct Fair {
  static constexpr int CABS = 12, WHEEL = 9;  // WHEEL: gRail.on while he rides it, beside the ways of rails.h
  static constexpr float TURN = 48;           // seconds for one round
  static constexpr long FEE = 5;
  float base = 0;  // height of the lot
  int cab = 0;
  float rode = 0;
  bool out = false;  // he has asked to be let off

  static mat4 at(vec2 q, float yaw) { return mAt({q.x, W.ground(q.x, q.y, gTown.lift(q.x, q.y) + 1).y, q.y}, yaw); }
  static vec3 stand(int i, float d) {  // d metres before the counter of stall i
    const auto &s = Kit::fairStall(i);
    const vec2 q = Kit::fairAt(s.a, s.b);
    const vec3 f = yawDir(Kit::fairFace(i));
    return onLand({q.x + f.x * d, gTown.lift(q.x, q.y) + 1, q.y + f.z * d});
  }
  vec3 axle() const {
    const vec2 q = Kit::fairAt(Kit::WHEEL_A, 0);
    return {q.x, base + Kit::WHEEL_H, q.y};
  }
  vec3 across() const { const vec2 d = Kit::fairAt(0, 1) - Kit::fairAt(0, 0); return {d.x, 0, d.y}; }
  static float angle(int k, float t) { return t * TAU / TURN + k * TAU / CABS; }
  vec3 cabin(int k, float t) const { return axle() + across() * (cosf(angle(k, t)) * Kit::WHEEL_R) + vec3{0, sinf(angle(k, t)) * Kit::WHEEL_R, 0}; }

  // ---- the games. One at a time, his keys are for that ----
  int game = -1, shots = 0, hits = 0, best = 0;
  float gt = 0, fly = -1, aimX = 0, aimY = 0, vx = 0, vy = 0, puck = 0, puckV = 0, needle = 0, over = 0;
  vec2 to;            // where the thing in the air goes, on the wall of the stall
  uint32_t down = 0;  // bottles or ducks that are
  bool won[3] = {};   // this evening's prizes: each only once in a game day, then it is for fun
  int wonDay = -1;
  static constexpr float WALL = -1.05f;  // where bottles and ducks stand, along x of the stall

  static vec2 bottle(int k) { return k < 3 ? vec2{(k - 1) * .26f, 1.32f} : k < 5 ? vec2{(k - 3.5f) * .26f, 1.62f} : vec2{0, 1.92f}; }  // z, height
  vec2 duck(int k) const {
    const bool up = k & 1;
    const float u = fmodf(gt * (up ? .62f : .46f) + k * .55f, 3.4f);
    return {(up ? 1.7f - u : u - 1.7f), up ? 1.95f : 1.45f};
  }
  void play(int i) {
    game = i, shots = i == Kit::FS_DUCKS ? 5 : 3, hits = 0, best = 0, gt = 0, fly = -1, aimX = .3f, aimY = 1.6f, vx = vy = 0, puck = puckV = 0, over = 0, down = 0;
    player.toFoot(stand(i, i == Kit::FS_STRIKER ? 1.1f : 2.1f), wrapPi(Kit::fairFace(i) + PI));
    mcam.yaw = hero.yaw;
    gDash.hint(i == Kit::FS_STRIKER ? "E when the needle is at the top. Three swings." : i == Kit::FS_BOTTLES ? "Aim, then E to throw. The low ones carry the others. Three balls." : "Aim ahead of the ducks, then E. Five corks.", 6);
  }
  void stop() { game = -1, over = 0; }
  bool keys(const Input &in) {  // true: they are not for his feet
    if (game < 0) return false;
    if (hero.dead || hero.busted || hero.mode != PM_FOOT) return stop(), false;
    if (in.hit[K_ENTER] || in.hit[K_BOARD]) return stop(), true;
    if (over > 0) return true;
    const float dt = DT, k = game == Kit::FS_DUCKS ? 1.5f : 1.1f;
    vx = damp(vx, in.across() * k + clampf(in.mx, -30, 30) * .06f, 9, dt), vy = damp(vy, in.along() * k - clampf(in.my, -30, 30) * .06f, 9, dt);
    aimX = clampf(aimX + vx * dt, -1.8f, 1.8f), aimY = clampf(aimY + vy * dt, .9f, 2.4f);
    if ((in.hit[K_ACT] || in.hit[K_OLLIE] || in.hit[K_FIRE] || in.hit[K_KICK]) && fly < 0 && puckV == 0 && puck == 0 && shots > 0 && gt > .4f) shoot();
    return true;
  }
  vec2 sway() const {  // nobody's hand is quite still
    const float w = game == Kit::FS_DUCKS ? .06f : .15f;
    return {aimX + w * sinf(gt * 1.9f) + w * .5f * sinf(gt * 3.7f + 1), aimY + w * .8f * sinf(gt * 2.3f + 2) + w * .4f * sinf(gt * 4.9f)};
  }
  float power() const { return .5f - .5f * cosf(gt * (4.2f + 1.3f * (3 - shots))); }  // faster with every swing
  void shoot() {
    const float p = power();  // before the count: the needle runs faster with every swing gone
    shots--;
    if (game == Kit::FS_STRIKER) {
      needle = p;
      puckV = 3.2f + 7.4f * p * p, puck = .001f;
      noiseAt(SX_THUD, stand(game, 1), .9f, .8f);
      return;
    }
    to = sway(), fly = 0;
    snd.play(game == Kit::FS_DUCKS ? SX_CLICK : SX_PUSH, .5f, 0, game == Kit::FS_DUCKS ? .7f : 1.4f);
  }
  void land() {
    fly = -1;
    const vec3 p = xform(at(Kit::fairAt(Kit::fairStall(game).a, Kit::fairStall(game).b), Kit::fairFace(game)), {WALL, to.y, to.x});
    if (game == Kit::FS_BOTTLES) {
      static const int on[6][2] = {{-1, -1}, {-1, -1}, {-1, -1}, {0, 1}, {1, 2}, {3, 4}};  // who stands on whom
      uint32_t was = down;
      for (int k = 0; k < 6; k++)
        if (!(down >> k & 1))
          if (const vec2 b = bottle(k); fabsf(b.x - to.x) < .14f && fabsf(b.y + .12f - to.y) < .20f) down |= 1u << k;
      for (int n = 0; n < 2; n++)
        for (int k = 3; k < 6; k++)
          if (down >> on[k][0] & 1 || down >> on[k][1] & 1) down |= 1u << k;
      hits = __builtin_popcount(down);
      if (down != was) noiseAt(SX_CATCH, p, .9f, .6f), noiseAt(SX_CLICK, p, .7f, .8f);
      else noiseAt(SX_THUD, p, .5f, 1.3f);
    } else {
      bool any = false;
      for (int k = 0; k < 12 && !any; k++)
        if (!(down >> k & 1))
          if (const vec2 d = duck(k); fabsf(d.x) < 1.66f && fabsf(d.x - to.x) < .13f && fabsf(d.y + .09f - to.y) < .13f) down |= 1u << k, hits++, any = true;
      noiseAt(any ? SX_BELL : SX_THUD, p, any ? .5f : .4f, any ? 1.6f : 1.5f);
    }
    if (game == Kit::FS_BOTTLES && down == 63) shots = 0;
  }
  void done() {
    const int g = game;
    const bool win = g == Kit::FS_STRIKER ? best >= 2 : g == Kit::FS_BOTTLES ? hits == 6 : hits >= 4;
    if (wonDay != gEnv.day) wonDay = gEnv.day, won[0] = won[1] = won[2] = false;
    if (!win) {
      static const char *no[] = {"So close. They all say that, and I say it to all of them.", "One more and you have it. That is what I tell my landlord.", "The wind. It is always the wind."};
      gDash.talk("STALL KEEPER", g == Kit::FS_STRIKER && best == 1 ? "One bell! Two, and you go home with something." : no[(int)(gTime * 7) % 3]);
      gDash.say(g == Kit::FS_STRIKER ? fmt("%d OF 3", best) : g == Kit::FS_BOTTLES ? fmt("%d OF 6", hits) : fmt("%d OF 5", hits), "Not this time", 0xf5c22a, 2.5f);
    } else if (won[g])
      gDash.say("AGAIN!", "You have had your prize today. This one was for the crowd.", 0x7af08a, 3);
    else {
      won[g] = true;
      snd.play(SX_CASH, .6f);
      if (won[0] && won[1] && won[2]) {
        places.pay(150);
        karma.add(4, "Gave away the big goose");
        gDash.say("ALL THREE!", "+$150, and a stuffed goose as big as you", 0x7af08a, 5);
        gDash.talk("STALL KEEPER", "Nobody takes the goose home. Nobody has a door for it.");
        gDash.talk("YOU", "Somebody in line behind me looks as if they needed a goose.");
      } else
        places.pay(g == Kit::FS_STRIKER ? 30 : 40), gDash.say("WINNER!", g == Kit::FS_STRIKER ? "+$30. The bell needed that" : "+$40. The keeper counts them again", 0x7af08a, 3.5f);
    }
    over = 1.6f;
  }
  void games(float dt) {
    if (game < 0) return;
    gt += dt;
    if (over > 0) {
      if ((over -= dt) <= 0) stop();
      return;
    }
    if (len(flat(hero.p - stand(game, 1.5f))) > 6) return stop();
    if (puck > 0) {
      puckV -= 9.8f * dt, puck += puckV * dt;
      if (puckV > 0 && puck >= 4.6f) puckV = 0, puck = 4.6f, best++, noiseAt(SX_BELL, stand(game, 0) + vec3{0, 5, 0}, 1, 1.1f);
      if (puck <= 0) puck = puckV = 0;
    }
    if (fly >= 0 && (fly += dt) > (game == Kit::FS_DUCKS ? .16f : .42f)) land();
    if (shots <= 0 && fly < 0 && puck == 0) return done();
    gDash.hint(fmt(game == Kit::FS_STRIKER ? "[E] Swing, %d left   [F] Leave" : game == Kit::FS_BOTTLES ? "[E] Throw, %d left   [F] Leave" : "[E] Shoot, %d left   [F] Leave", shots), .2f);
  }

  // ---- every tick ----
  float tune = 0;
  int note = 0;
  void step(float dt) {
    if (gRail.on == WHEEL && hero.mode != PM_RIDE) gRail.on = 0;
    if (!Kit::fairTown()) return;
    const float far_ = len(vec2{hero.p.x - Kit::FAIR_X, hero.p.z - Kit::FAIR_Z});
    if (!Kit::fairDay()) {
      if (gRail.on == WHEEL) off();
      return stop();
    }
    if (far_ < 900) gDash.blip({Kit::FAIR_X, gTown.lift(Kit::FAIR_X, Kit::FAIR_Z), Kit::FAIR_Z}, 0xe8b0ff, BI_SIGHT, false, "WESTERN FAIR");
    if (far_ > 220 || !Driver::loaded({Kit::FAIR_X, 0, Kit::FAIR_Z})) return;
    const vec2 w = Kit::fairAt(Kit::WHEEL_A, 0);
    base = W.ground(w.x, w.y, gTown.lift(w.x, w.y) + .1f).y;
    if (gRail.on == WHEEL) return ride(dt);
    games(dt);
    if (!Kit::fairOpen()) {
      if (far_ < 60 && hero.mode == PM_FOOT && !gDash.owned() && gDash.tipT <= 0) gDash.hint("The fair opens at eleven in the morning", .2f);
      return;
    }
    organ(dt);
    if (game >= 0 || hero.mode != PM_FOOT || hero.dead || hero.busted || missions.cur >= 0 || places.busy() || gigs.phone() || gDash.owned()) return;
    if (hero.heat > 0) return;
    for (int i = 0; i < Kit::FS_N; i++) {
      if (len(flat(hero.p - stand(i, 2.2f))) > 1.9f) continue;
      return stall(i);
    }
    const vec2 g = Kit::fairAt(Kit::WHEEL_A - 3.2f, 0);
    if (len(vec2{hero.p.x, hero.p.z} - g) > 2.4f) return;
    gDash.own("E: ride the wheel, three times round, $7");
    if (!gKeys.act) return;
    gKeys.act = false;
    if (!places.spend(7)) return;
    cab = 0;
    for (int k = 1; k < CABS; k++)
      if (cabin(k, gTime).y < cabin(cab, gTime).y) cab = k;
    gRail = {WHEEL, 0, 0, 0}, rode = 0, out = false;
    player.aiming = false;
    hero.mode = PM_RIDE, hero.veh = -1, player.sinceMode = 0;
    mcam.mode = 0, mcam.yaw = Kit::fairYaw() + PI, mcam.pitch = .05f;
    gDash.talk("WHEEL MAN", "Hands inside. If it stops at the top, that is no fault, that is a gift.");
  }
  void stall(int i) {
    const auto &s = Kit::fairStall(i);
    if (s.game) {
      gDash.own(fmt("E: play, $%ld  (%s)", FEE, s.name));
      if (gKeys.act && (gKeys.act = false, places.spend(FEE))) play(i);
      return;
    }
    static const char *what[] = {"a corn dog", "a butter tart, deep fried", "a lemonade"};
    static const float good[] = {.4f, .5f, .2f};
    static const int cost[] = {8, 9, 6};
    const int k = i - Kit::FS_CORN;
    if (hero.hp > .99f) return gDash.hint(std::string(s.name) + ": you could not eat another thing", .2f);
    gDash.own(fmt("E: %s, $%d", what[k], cost[k]));
    if (!gKeys.act) return;
    gKeys.act = false;
    if (!places.spend(cost[k])) return;
    hero.hp = std::min(1.f, hero.hp + good[k]);
    snd.play(SX_CATCH, .6f, 0, 1.2f);
    gDash.say(k == 0 ? "ON A STICK" : k == 1 ? "RUNNY MIDDLE" : "SOUR ENOUGH", k == 1 ? "Your doctor need not know" : "It tastes like September", 0xf5c22a, 2.5f);
  }
  void ride(float dt) {
    rode += dt;
    if (hero.dead || hero.busted) return off();
    if (!Kit::fairOpen()) return gDash.talk("WHEEL MAN", "Eleven. That is all of it for tonight. Mind the step."), off();
    const vec3 p = cabin(cab, gTime);
    hero.p = p + yawDir(Kit::fairYaw()) * -.05f - vec3{0, 1.55f, 0}, hero.v = (cabin(cab, gTime + .05f) - p) * 20.f, hero.yaw = Kit::fairYaw() + PI;
    if (!gigs.phone()) {
      if (gKeys.act) out = true;
      gKeys.act = gKeys.retry = false;
    }
    const float up = (p.y - axle().y) / Kit::WHEEL_R;
    if (up < -.97f && rode > 6 && (out || rode > TURN * 2.7f)) return off();
    if (rode < 10 || out) gDash.hint(out ? "He lets you out when you are down" : "E: tell him you want out", .2f);
    else if (up > .97f && rode > TURN * .9f && rode < TURN * 1.6f) gDash.hint("All of London, and a goose at eye level", 3);
  }
  void off() {
    gRail.on = 0;
    const vec2 g = Kit::fairAt(Kit::WHEEL_A - 6.8f, 0);  // so far that the camera behind him is not in a gondola
    player.toFoot(Player::freeNear(onLand({g.x, gTown.lift(g.x, g.y) + 1, g.y}), gTown.lift(g.x, g.y) + 1.5f), Kit::fairYaw() + PI);
    mcam.yaw = hero.yaw;
    if (!hero.dead) hero.stamina = 1;
  }
  void organ(float dt) {  // a waltz on bells, from the wheel. Our own
    if ((tune -= dt) > 0) return;
    tune = .30f;
    static const int8_t N[] = {0, 7, 7, 4, 7, 7, 5, 9, 9, 2, 5, 5, 4, 7, 7, 0, 4, 4, 2, 5, 7, 0, -9, -9, 7, 12, 12, 5, 9, 9, 4, 7, 7, 2, 5, 5, 0, 4, 7, 2, 7, 5, 0, 0, -9, 0, -9, -9};
    const int k = N[note++ % (int)sizeof N];
    if (k > -9) noiseAt(SX_BELL, axle() - vec3{0, 9, 0}, .16f, 1.25f * powf(2, k / 12.f));
  }

  // ---- how it looks ----
  enum { M_RIM, M_BULBS, M_FEET, M_CAB, M_TENT, M_GATE, M_POLE, M_TOWER, M_N };
  GpuMesh mesh[M_N];
  GpuMesh tent[Kit::FS_N];
  bool made = false;
  static void bulbs(MB &m, vec3 a, vec3 b, int n, const unsigned *c, int nc, float r = .06f) {
    for (int i = 0; i < n; i++) m.st = S(c[i % nc], M_GLOW, .4f, .9f), m.ball(lerp(a, b, (i + .5f) / n), {r, r, r}, 5, 3);
  }
  void make() {
    made = true;
    static const unsigned C[] = {0xffd860, 0xff5040, 0x50c0ff, 0x60e080}, G[] = {0xffe0a0};
    const float R_ = Kit::WHEEL_R;
    for (int i = 0; i < M_N; i++) {
      Mesh d;
      MB m(&d);
      if (i == M_RIM) {  // in the plane of y and z, about the axle
        m.st = S(0xe8e4da, M_METAL, .5f, 0, .2f);
        for (float x : {-.75f, .75f})
          for (int k = 0; k < 24; k++) {
            const float a = TAU * k / 24, b = TAU * (k + 1) / 24;
            const auto p = [&](float r, float g) { return vec3{x, sinf(g) * r, cosf(g) * r}; };
            m.cyl(p(R_, a), p(R_, b), .07f, .07f, 6), m.cyl(p(R_ * .72f, a), p(R_ * .72f, b), .045f, .045f, 5);
            if (k % 2 == 0) m.cyl({x, 0, 0}, p(R_, a), .05f, .05f, 6);
            else m.cyl(p(R_ * .72f, a), p(R_, b), .03f, .03f, 5);
          }
        for (int k = 0; k < CABS; k++) {
          const float a = TAU * k / CABS;
          m.cyl({-.8f, sinf(a) * R_, cosf(a) * R_}, {.8f, sinf(a) * R_, cosf(a) * R_}, .05f, .05f, 6);
        }
        m.st = S(0xc02a2a, M_METAL, .5f), m.cyl({-1.3f, 0, 0}, {1.3f, 0, 0}, .34f, .34f, 14);
      }
      if (i == M_BULBS)
        for (float x : {-.86f, .86f}) {
          for (int k = 0; k < CABS; k++) {
            const float a = TAU * k / CABS;
            const vec3 o{x, sinf(a), cosf(a)};
            bulbs(m, {x, o.y * 1.2f, o.z * 1.2f}, {x, o.y * R_, o.z * R_}, 9, C + k % 4, 1, .075f);
          }
          for (int k = 0; k < 60; k++) {
            const float a = TAU * k / 60;
            m.st = S(C[k % 4], M_GLOW, .4f, .9f), m.ball({x, sinf(a) * (R_ + .1f), cosf(a) * (R_ + .1f)}, {.075f, .075f, .075f}, 5, 3);
          }
        }
      if (i == M_FEET) {  // y from the ground
        m.st = S(0x2f5f9a, M_METAL, .5f);
        for (float x : {-1.f, 1.f})
          for (float z : {-1.f, 1.f}) m.cyl({x * 2.4f, 0, z * 6.2f}, {x * 1.15f, Kit::WHEEL_H, 0}, .20f, .15f, 8);
        for (float x : {-1.85f, 1.85f}) m.cyl({x, 5.4f, -3.7f}, {x, 5.4f, 3.7f}, .09f, .09f, 6);
        m.st = S(0x8a8478, M_WOOD, .8f), m.bbox({-1.6f, 0, -9.5f}, {1.6f, .42f, 9.5f}), m.bbox({-2.4f, 0, -1.6f}, {-1.6f, .21f, 1.6f});
        m.st = S(0xe8e4da, M_METAL, .5f);
        for (float z : {-9.4f, -5.f, 5.f, 9.4f}) m.cyl({-1.5f, .42f, z}, {-1.5f, 1.45f, z}, .04f, .04f, 6);
        for (float s : {-1.f, 1.f}) m.cyl({-1.5f, 1.42f, s * 5}, {-1.5f, 1.42f, s * 9.4f}, .035f, .035f, 6);
      }
      if (i == M_CAB) {  // hangs from its pin at the origin
        m.st = S(0xb8b8b8, M_METAL, .5f, 0, .3f);
        for (float x : {-.62f, .62f}) m.cyl({x, 0, 0}, {x, -1.3f, -.55f}, .03f, .03f, 5), m.cyl({x, 0, 0}, {x, -1.3f, .55f}, .03f, .03f, 5);
        m.st = S(0xd8d4c8, M_CARPAINT, .5f);
        m.bbox({-.68f, -2.02f, -.62f}, {.68f, -1.94f, .62f});
        for (float z : {-.62f, .58f}) m.bbox({-.68f, -1.94f, z}, {.68f, -1.25f, z + .04f});
        m.bbox({.62f, -1.94f, -.62f}, {.68f, -1.05f, .62f}), m.bbox({-.68f, -1.94f, -.62f}, {-.64f, -1.5f, .62f});
        m.bbox({.12f, -1.62f, -.56f}, {.60f, -1.54f, .56f});
        m.cyl({0, -.12f, 0}, {0, .32f, 0}, .98f, .03f, 12);
      }
      if (i == M_GATE) {
        m.st = S(0x7a1c24, M_WOOD, .6f);
        for (float z : {-5.4f, 5.4f}) m.bbox({-.28f, 0, z - .28f}, {.28f, 5.2f, z + .28f});
        m.bbox({-.16f, 4.0f, -5.4f}, {.16f, 5.0f, 5.4f});
        Kit::decal(m, {-.17f, 4.06f, -3.3f}, {0, 0, 6.6f}, {0, .86f, 0}, Kit::tFair[Kit::FS_N], .12f);
        Kit::decal(m, {.17f, 4.06f, 3.3f}, {0, 0, -6.6f}, {0, .86f, 0}, Kit::tFair[Kit::FS_N], .12f);
      }
      if (i == M_POLE) m.st = S(0x4a4a50, M_METAL, .6f), m.cyl({0, 0, 0}, {0, 5.2f, 0}, .06f, .045f, 7);
      if (i == M_TOWER) {
        m.st = S(0xc02a2a, M_WOOD, .6f), m.bbox({-1.0f, 0, -.42f}, {-.75f, 5.2f, .42f});
        m.st = S(0xf4e8c8, M_WOOD, .6f), m.bbox({-.75f, .2f, -.30f}, {-.72f, 5.0f, .30f});
        m.st = S(0x2a2a2e, M_METAL, .5f), m.bbox({-.72f, .3f, -.03f}, {-.69f, 4.95f, .03f});
        for (int k = 0; k < 9; k++) m.st = S(k < 4 ? 0x3aa050 : k < 7 ? 0xe8b020 : 0xd03020, M_PLAIN, .6f), m.bbox({-.72f, .55f + k * .5f, .08f}, {-.70f, .85f + k * .5f, .26f});
        m.st = S(0xe0b040, M_METAL, .25f, 0, .8f), m.ball({-.62f, 5.15f, 0}, {.2f, .16f, .2f}, 12, 7);
        m.st = S(0x3a3a3e, M_METAL, .6f), m.cyl({.15f, 0, 0}, {.15f, .22f, 0}, .24f, .20f, 12);
        Kit::decal(m, {-.74f, 5.42f, 1.15f}, {0, 0, -2.3f}, {0, .40f, 0}, Kit::tFair[Kit::FS_STRIKER], .1f);
        m.st = S(0x7a1c24, M_WOOD, .6f), m.bbox({-.86f, 5.36f, -1.2f}, {-.76f, 5.88f, 1.2f});
      }
      mesh[i].upload(d);
    }
    for (int i = 1; i < Kit::FS_N; i++) {
      Mesh d;
      MB m(&d);
      const vec3 col = rgb(Kit::fairStall(i).col), pale = rgb(0xf2ead8);
      m.st = S(col, M_WOOD, .6f), m.bbox({1.05f, 0, -2.2f}, {1.3f, 1.05f, 2.2f});
      m.st = S(0xd8c8a0, M_WOOD, .5f), m.bbox({.85f, 1.05f, -2.3f}, {1.38f, 1.11f, 2.3f});
      m.st = S(0x8a7050, M_WOOD, .8f), m.bbox({-1.5f, 0, -2.3f}, {-1.4f, 2.9f, 2.3f});
      for (float z : {-2.3f, 2.24f}) m.bbox({-1.5f, 0, z}, {1.0f, 2.6f, z + .06f});
      m.st = S(0xe8e4da, M_WOOD, .6f);
      for (float z : {-2.24f, 2.24f}) m.cyl({1.25f, 0, z}, {1.25f, 2.9f, z}, .045f, .045f, 6);
      for (int k = 0; k < 9; k++) {  // the striped roof, and its scallops
        const float z0 = -2.5f + k * 5.f / 9, z1 = z0 + 5.f / 9;
        m.st = S(k & 1 ? pale : col, M_CLOTH, .9f);
        for (int s = 0; s < 2; s++) {
          const vec3 a{-1.6f, 2.95f, z0}, b{-1.6f, 2.95f, z1}, c{0, 3.7f, z1}, e{0, 3.7f, z0}, f{1.75f, 2.75f, z1}, g{1.75f, 2.75f, z0}, h{1.75f, 2.45f, z1}, l{1.75f, 2.45f, z0};
          s ? m.quad(a, b, c, e) : m.quad(e, c, b, a);
          s ? m.quad(e, c, f, g) : m.quad(g, f, c, e);
          s ? m.quad(g, f, h, l) : m.quad(l, h, f, g);
        }
      }
      Kit::decal(m, {1.78f, 2.46f, 1.9f}, {0, 0, -3.8f}, {0, .62f, 0}, Kit::tFair[i], .10f);
      if (Kit::fairStall(i).game) {
        m.st = S(0x24324a, M_CLOTH, .95f), m.bbox({-1.38f, .8f, -2.2f}, {-1.34f, 2.8f, 2.2f});
        m.st = S(0xd8c8a0, M_WOOD, .6f);
        if (i == Kit::FS_BOTTLES) m.bbox({-1.35f, 1.20f, -.7f}, {-.85f, 1.30f, .7f}), m.bbox({-1.2f, 0, -.1f}, {-1.f, 1.2f, .1f});
        else
          for (float y : {1.38f, 1.88f}) m.bbox({-1.2f, y - .12f, -2.2f}, {-.98f, y + .06f, 2.2f});
        static const unsigned toy[] = {0xe0b040, 0xd05070, 0x50a0d0, 0x70b050, 0x9060b0};
        for (int k = 0; k < 9; k++) {  // prizes hang under the roof: round things with ears
          const float z = -2 + k * .5f;
          m.st = S(toy[(k + i) % 5], M_CLOTH, .95f), m.ball({-.9f, 2.62f, z}, {.12f, .14f, .12f}, 9, 6), m.ball({-.88f, 2.80f, z}, {.09f, .09f, .09f}, 8, 5);
          for (float e : {-.07f, .07f}) m.ball({-.88f, 2.88f, z + e}, {.035f, .035f, .035f}, 6, 4);
        }
      } else {
        m.st = S(0xb8bcc0, M_METAL, .35f, 0, .6f), m.bbox({-1.35f, 0, -1.6f}, {-.75f, .95f, 1.6f}), m.bbox({-1.3f, .95f, -1.2f}, {-.9f, 1.45f, -.4f});
        m.st = S(col, M_PLAIN, .5f), m.cyl({1.1f, 1.11f, -1.6f}, {1.1f, 1.5f, -1.6f}, .16f, .14f, 12), m.cyl({1.1f, 1.11f, 1.5f}, {1.1f, 1.36f, 1.5f}, .10f, .12f, 10);
        for (int k = 0; k < 5; k++) m.st = S(0xb87830, M_PLAIN, .7f), m.cyl({1.1f, 1.24f, -.8f + k * .22f}, {1.1f, 1.44f, -.8f + k * .22f}, .035f, .035f, 7);
      }
      tent[i].upload(d);
    }
    (void)G;
  }
  // Everybody there is grown up. They walk up and down, stop and look; the same every evening, from the clock alone.
  void folk(MB &b, const Snap &s, const View &v) const {
    static std::vector<Look> look;
    static int season = -1;
    if (season != gEnv.season || look.empty()) {
      season = gEnv.season, look.clear();
      for (int i = 0; i < 30; i++) {
        Rng r(4001 + i * 7);
        look.push_back(outside(citizenLook(r)));
        if (i >= 24) look.back().wear |= WR_APRON, look.back().hatT = 2, look.back().bag = 0;
      }
    }
    const float h = gEnv.hour;
    const int n = h < 13 ? 9 : h < 17 ? 16 : 24;
    for (int i = 0; i < 30; i++) {
      if (i >= n && i < 24) continue;
      NpcS o;
      o.id = (int16_t)(200 + i);
      float a, c, yaw;
      if (i >= 24) {  // behind the counters
        const auto &st = Kit::fairStall(i - 24);
        const vec2 q = Kit::fairAt(st.a, st.b);
        const vec3 f = yawDir(Kit::fairFace(i - 24)), side{-f.z, 0, f.x};
        const float back = i == 24 ? -.2f : .35f, z = i == 24 ? 1.5f : 1.1f;
        o.p = {q.x + f.x * back + side.x * z, base, q.y + f.z * back + side.z * z}, o.yaw = Kit::fairFace(i - 24), o.phase = i;
      } else {
        const float speed = .8f + .05f * (i % 7), L = 58, u = fmodf(s.t * speed + i * 17.3f, 2 * L + 40);  // out, a while there, back, a while here
        const bool back = u > L + 20;
        const float go = back ? u - L - 20 : u, x = std::min(go, L);
        const bool walks = go < L;
        a = -40 + (back ? L - x : x), c = (i % 6 - 2.5f) * 1.5f + (back ? -.4f : .4f);
        yaw = Kit::fairYaw() + (back ? PI : 0) + (walks ? 0 : (i & 1 ? 1.4f : -1.4f));
        const vec2 q = Kit::fairAt(a, c);
        o.p = {q.x, 0, q.y}, o.yaw = yaw, o.speed = walks ? speed : 0, o.phase = walks ? s.t * speed * TAU / 1.4f + i : i;
        if (i % 5 == 1) o.hold = HD_EAT, o.phone = 1;
        if (i % 5 == 3 && !walks) o.hold = HD_CAMERA, o.phone = 1;
      }
      const float d = len(flat(o.p - v.eye));
      if (d > 130 || d < .5f) continue;
      o.p.y = d < 90 ? W.ground(o.p.x, o.p.z, base + 1).y : base;
      if (len(flat(o.p - hero.p)) < .7f && hero.mode == PM_FOOT) continue;  // nobody stands in him
      drawPerson(b, personSkel(o, look[i], s), look[i], d < 9 ? 1 : 2);
    }
  }
  void draw(MB &b, const Snap &s, const View &v) {
    if (!Kit::fairDay()) return;
    const float d = len(vec2{v.eye.x - Kit::FAIR_X, v.eye.z - Kit::FAIR_Z});
    if (d > 900) return;
    if (!made) make();
    if (base == 0) base = gTown.lift(Kit::FAIR_X, Kit::FAIR_Z) + CURB;
    const bool open = Kit::fairOpen(), dark = open && gEnv.lamps();
    const float yaw = Kit::fairYaw(), t = open ? s.t : 0;
    const mat4 A = mAt(axle(), yaw), rim = A * mQuat(qaxis({1, 0, 0}, -angle(0, t)));  // the plane of y and z turns
    R.inst(&mesh[M_RIM], rim);
    if (dark) R.inst(&mesh[M_BULBS], rim);
    R.inst(&mesh[M_FEET], mAt(axle() - vec3{0, Kit::WHEEL_H, 0}, yaw));
    static const unsigned cabs[] = {0xc8342c, 0x2f6fb0, 0xe0b030, 0x3a9a58};
    for (int k = 0; k < CABS; k++) {
      const vec3 c = rgb(cabs[k % 4]);
      R.inst(&mesh[M_CAB], mAt(cabin(k, t), yaw), {c.x, c.y, c.z, 1});
    }
    if (d > 420) return;
    for (int i = 1; i < Kit::FS_N; i++) R.inst(&tent[i], at(Kit::fairAt(Kit::fairStall(i).a, Kit::fairStall(i).b), Kit::fairFace(i)));
    const mat4 tower = at(Kit::fairAt(Kit::fairStall(0).a, Kit::fairStall(0).b), Kit::fairFace(0));
    R.inst(&mesh[M_TOWER], tower);
    R.inst(&mesh[M_GATE], at(Kit::fairAt(-43, 0), yaw));
    static const unsigned C[] = {0xffe0a0, 0xffd070, 0xff8060, 0xffe0a0, 0x80c8ff};
    for (int k = 0; k < 7; k++)
      for (float side : {-6.6f, 6.6f}) {
        const mat4 P = at(Kit::fairAt(-43 + k * 11.f, side), yaw);
        R.inst(&mesh[M_POLE], P);
        if (k == 6 || d > 200) continue;
        const vec3 a = xform(P, {0, 5.1f, 0}), e = xform(at(Kit::fairAt(-43 + (k + 1) * 11.f, side), yaw), {0, 5.1f, 0});
        vec3 was = a;
        for (int q = 1; q <= 10; q++) {  // a sagging line of lamps
          const float u = q / 10.f;
          const vec3 p = lerp(a, e, u) - vec3{0, 3.2f * u * (1 - u), 0};
          b.st = S(0x26262a, M_PLAIN, .8f), b.cyl(was, p, .012f, .012f, 3);
          b.st = dark ? S(C[(q + k) % 5], M_GLOW, .4f, 1) : S(0xd8d4c4, M_PLAIN, .4f);
          if (q < 10) b.ball(p - vec3{0, .08f, 0}, {.06f, .08f, .06f}, 5, 3);
          was = p;
        }
        if (dark && d < 160 && k % 2 == 0) R.light(lerp(a, e, .5f) - vec3{0, .9f, 0}, {2.4f, 1.9f, 1.2f}, 15);
      }
    if (dark && d < 220)
      for (int i = 0; i < Kit::FS_N; i++) R.light(stand(i, i ? .6f : 1.4f) + vec3{0, i ? 2.4f : 3.6f, 0}, {2.6f, 2.2f, 1.6f}, 8);
    if (dark) R.light(axle() - yawDir(yaw) * 4.f, vec3{1.6f, 1.1f, .8f} + rgb(cabs[(int)(t * .5f) % 4]) * 1.4f, 24);
    if (d < 140 && open) folk(b, s, v);
    if (d < 90) toys(b, s);
  }
  // What moves in the stalls: bottles, ducks, the weight of the striker, balls in the air.
  void toys(MB &b, const Snap &s) const {
    const mat4 was = b.X;
    if (Kit::fairOpen()) {
      b.X = at(Kit::fairAt(Kit::fairStall(Kit::FS_BOTTLES).a, Kit::fairStall(Kit::FS_BOTTLES).b), Kit::fairFace(Kit::FS_BOTTLES));
      const bool mine = game == Kit::FS_BOTTLES;
      for (int k = 0; k < 6; k++) {
        if (mine && down >> k & 1) continue;
        const vec2 q = bottle(k);
        b.st = S(0xe8e4dc, M_METAL, .3f, 0, .3f), b.cyl({WALL, q.y, q.x}, {WALL, q.y + .19f, q.x}, .065f, .06f, 10), b.cyl({WALL, q.y + .19f, q.x}, {WALL, q.y + .28f, q.x}, .055f, .028f, 9);
      }
      if (mine && fly >= 0) {
        const float u = fly / .42f;
        b.st = S(0xf0ece0, M_PLAIN, .7f), b.ball({lerp(1.7f, WALL, u), lerp(1.5f, to.y, u) + .5f * u * (1 - u), lerp(.25f, to.x, u)}, {.055f, .055f, .055f}, 9, 6);
      }
      b.X = at(Kit::fairAt(Kit::fairStall(Kit::FS_DUCKS).a, Kit::fairStall(Kit::FS_DUCKS).b), Kit::fairFace(Kit::FS_DUCKS));
      const bool ducks = game == Kit::FS_DUCKS;
      for (int k = 0; k < 12; k++) {
        if (ducks && down >> k & 1) continue;
        Fair o;
        o.gt = ducks ? gt : s.t;
        const vec2 q = o.duck(k);
        if (fabsf(q.x) > 1.66f) continue;
        const float f = k & 1 ? -1.f : 1.f;
        b.st = S(0xf0c020, M_PLAIN, .5f), b.ball({WALL, q.y + .06f, q.x}, {.05f, .07f, .11f}, 9, 6), b.ball({WALL, q.y + .16f, q.x + f * .07f}, {.045f, .05f, .05f}, 8, 5);
        b.st = S(0xe06020, M_PLAIN, .5f), b.ball({WALL, q.y + .155f, q.x + f * .125f}, {.02f, .014f, .03f}, 6, 4);
      }
      if (ducks && fly >= 0) {
        const float u = fly / .16f;
        b.st = S(0xa87848, M_PLAIN, .8f), b.ball({lerp(1.6f, WALL, u), lerp(1.45f, to.y, u), lerp(.2f, to.x, u)}, {.02f, .02f, .02f}, 6, 4);
      }
      b.X = at(Kit::fairAt(Kit::fairStall(0).a, Kit::fairStall(0).b), Kit::fairFace(0));
      b.st = S(0xd03020, M_METAL, .4f), b.bbox({-.70f, .35f + puck, -.11f}, {-.62f, .55f + puck, .11f});
    }
    if (game == Kit::FS_BOTTLES || game == Kit::FS_DUCKS) {
      if (over <= 0 && fly < 0) {
        b.X = at(Kit::fairAt(Kit::fairStall(game).a, Kit::fairStall(game).b), Kit::fairFace(game));
        const vec2 q = sway();
        b.st = S(0xffffff, M_GLOW, .4f, .9f);
        for (int k = 0; k < 16; k++) {
          const float a = TAU * k / 16;
          b.ball({WALL + .22f, q.y + sinf(a) * .09f, q.x + cosf(a) * .09f}, {.008f, .008f, .008f}, 4, 3);
        }
        b.ball({WALL + .22f, q.y, q.x}, {.012f, .012f, .012f}, 5, 3);
      }
    }
    b.X = was;
  }
  void show() const {  // the needle of the striker
    if (game != Kit::FS_STRIKER || over > 0) return;
    const float h = 260, x = ink.W * .5f + 210, y = ink.H * .5f - h * .5f, p = puck > 0 ? needle : power();
    ink.plate(x - 14, y - 16, 62, h + 32, .84f, 8);
    ink.box(x, y, 20, h, 4, Ink::C(0x3aa050));
    ink.box(x, y, 20, h * .42f, 4, Ink::C(0xe8b020));
    ink.box(x, y, 20, h * .08f, 4, Ink::C(0xd03020));
    ink.box(x - 6, y + h * (1 - p) - 2.5f, 44, 5, 2, Ink::C(Ink::PAPER));
  }
  void film(View &v) const {
    if (game < 0) return;
    const mat4 X = at(Kit::fairAt(Kit::fairStall(game).a, Kit::fairStall(game).b), Kit::fairFace(game));
    if (game == Kit::FS_STRIKER) v.eye = xform(X, {5.2f, 2.0f, 2.2f}), v.at = xform(X, {-.8f, 2.4f, 0}), v.fov = 1.0f;
    else v.eye = xform(X, {2.35f, 1.72f, 0}), v.at = xform(X, {WALL, 1.62f, 0}), v.fov = .92f;
    v.live = false;
  }
  Skel skel() const {
    NpcS n;
    n.id = 7, n.p = hero.p + yawDir(Kit::fairYaw()) * .34f, n.yaw = hero.yaw, n.pose = PK_SIT, n.a = 0;
    static const Snap s{};
    return npcSkel(n, player.look, s);
  }
  bool view(View &v, float yaw_, float pitch, int mode, const Snap &s) const {
    const vec3 d = yawDir(yaw_) * cosf(pitch) - vec3{0, sinf(pitch), 0};
    if (mode == 0) v.eye = s.sk.j[J_HEAD] + vec3{0, .05f, 0} + flat(d) * .12f, v.at = v.eye + d * 6.f, v.fov = 1.12f;
    else v.at = s.pos + vec3{0, 1.2f, 0}, v.eye = v.at - d * (mode == 1 ? 7.f : 16.f), v.eye.y = std::max(v.eye.y, base + 1), v.fov = 1.f;
    v.live = false, v.keep = s.pos;
    return true;
  }
};
static Fair fair;
static Skel rideSkel() { return gRail.on == Fair::WHEEL ? fair.skel() : gRail.on ? rails.skel() : riding.skel(); }
static bool rideView(View &v, float yaw, float pitch, int mode, const Snap &s) {
  return gRail.on == Fair::WHEEL ? fair.view(v, yaw, pitch, mode, s) : gRail.on ? rails.view(v, yaw, pitch, mode, s) : riding.view(v, yaw, pitch, mode, s);
}
static void rideKeys(const Input &in) {
  if (gRail.on != Fair::WHEEL) gRail.on ? rails.keys(in) : riding.keys(in);
}
