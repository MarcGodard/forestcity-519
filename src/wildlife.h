// ---- geese, squirrels and the park in December -----------------------------------
// The geese of the river parks and the black squirrels: small pools near the player that live in the bird slots of a Snap behind the pigeons, so a replay shows them. Whatever
// comes at them, they get away. The lights in Victoria Park hang on the trees that stand there.
#define WILD_SAYS(name, ...)                           \
  static const char *const name##_v[] = {__VA_ARGS__}; \
  static Lines name{name##_v, (int)(sizeof name##_v / sizeof *name##_v)};
WILD_SAYS(L_GOOSE, "They have the right of way. They have always had it.", "That goose has been on that lawn since April. I think he pays rent.", "Don't look him in the eye.",
    "Sorry, goose!", "You go around him. Everybody goes around him.")
WILD_SAYS(L_SQUIRREL, "The squirrels are black here. You get used to being watched.", "Ohio got its black squirrels from us. We never got a thank you card.")
WILD_SAYS(L_RAIL, "There it is.", "I'm not late. I'm on Richmond, and there's a train.", "Every time. Every single time.", "Count the cars. It helps.")
WILD_SAYS(L_FEAST, "First time I ever hoped for a train.", "Oh, look at the lights on it!", "Worth the cold.")
WILD_SAYS(L_LIGHTS, "They hung the lights in the park. I may have teared up a bit.", "Every year I say I will only stay five minutes.")
#undef WILD_SAYS

struct Wildlife {
  static constexpr int GEESE = 24, SQ = 14;
  static_assert(PIGEONS + GEESE + SQ == BIRD_N, "the birds of a Snap: pigeons, geese, squirrels");
  enum { GONE = -1, GROUND, AIR, CHARGE };  // of a goose; a squirrel: GROUND, or TRUNK
  enum { RUN = 1, TRUNK };
  struct Goose {
    vec3 p{0, -50, 0}, v, tgt;
    float yaw = 0, flap = 0, fly = 0, neck = 0, want = 0, t = 0, up = 0, low = 0;
    int st = GONE;
    bool nipped = false;
  } g[GEESE];  // neck: 1 down in the grass, 0 up, -1 stretched out and hissing. up: seconds until it takes off
  struct Squirrel {
    vec3 p{0, -50, 0}, tree, tgt;
    float rad = .2f, yaw = 0, run = 0, climb = 0, sit = 0, ang = 0, h = 0, t = 0, calm = 0;
    int st = GONE, prop = -1;
  } q[SQ];
  Rng r{9176};
  vec3 me, home, next, sqAt{1e6f, 0, 1e6f};
  float spd = 0, air = 0, turn = 0, stroll = 30, hissT = 0, honkT = 5, talkT = 20, honk = 0;
  int flock = 0, spot = -1;
  long tick = 0;

  // ---- geese ----
  struct Spot {
    float x, z;
    int from, to, n;
  };  // months, how many
  static const Spot *spots(int &n) {
    static const Spot s[] = {{-5000, 2760, 1, 12, 24}, {-4790, 2690, 1, 12, 16}, {-5290, 2800, 1, 12, 18}, {-586, -290, 1, 12, 20}, {-600, -420, 1, 12, 14}, {-660, 215, 1, 12, 16},
                             {-720, -1270, 1, 12, 22}, {-800, -1400, 1, 12, 16}, {6200, -1990, 4, 5, 2}};  // the last: the pair that guards a planter at a mall
    n = (int)(sizeof s / sizeof *s);
    return s;
  }
  static bool lawn(vec3 &p) {
    const TownClass k = gTown.at(p.x, p.z);
    if (k != TC_GRASS && k != TC_PATH && k != TC_WALK && k != TC_PAVED && k != TC_LOT && k != TC_SAND && k != TC_BANK) return false;
    if (gTown.wet(p.x, p.z)) return false;
    const Ground a = W.ground(p.x, p.z, gTown.lift(p.x, p.z) + 1);
    p.y = a.y;
    return a.n.y > .93f && Life::openGround(p);
  }
  // Somewhere near c with room for a flock, on a path if there is one: that is where they are in the way.
  vec3 meadow(vec3 c, float far) {
    vec3 o = c;
    int best = 0;
    for (int k = 0; k < 40 && best < 2; k++) {
      vec3 p = c + yawDir(r.r(0, TAU)) * r.r(0, far);
      if (!lawn(p)) continue;
      const TownClass t = gTown.at(p.x, p.z);
      const int w = t == TC_PATH || t == TC_WALK ? 2 : 1;
      if (w > best) best = w, o = p;
    }
    return best ? o : vec3{0, -50, 0};
  }
  vec3 stand(vec3 c, float far) {
    for (int k = 0; k < 12; k++) {
      vec3 p = c + yawDir(r.r(0, TAU)) * (far * sqrtf(r.f()));
      if (lawn(p) && fabsf(p.y - c.y) < 2) return p;
    }
    return c;
  }
  void settle() {  // which flock is the one near him
    if (flock && len(flat(me - home)) < 190) return;
    for (auto &a : g) a.st = GONE;
    flock = 0;
    int n, y, m, d;
    const Spot *s = spots(n);
    Env::dateOf(gEnv.day, y, m, d);
    float bd = 165;
    int id = -1;
    for (int i = 0; i < n; i++)
      if (const float l = len(vec3{s[i].x - me.x, 0, s[i].z - me.z}); l < bd && m >= s[i].from && m <= s[i].to) bd = l, id = i;
    if (id < 0) return;
    const vec3 c = meadow({s[id].x, 0, s[id].z}, 40);
    if (c.y < -40) return;
    spot = id, home = c, flock = std::min(GEESE, s[id].n), air = 0;
    for (int i = 0; i < flock; i++) {
      Goose a;
      a.p = a.tgt = stand(home, 4 + flock * .22f);
      a.low = a.p.y;
      a.yaw = r.r(0, TAU), a.t = r.r(0, 4), a.st = GROUND;
      g[i] = a;
    }
  }
  void rise(vec3 from) {  // one goes, all go
    if (air > 0 || !flock) return;
    air = r.r(17, 24);
    turn = atan2f(g[0].p.z - home.z, g[0].p.x - home.x);
    int n;
    const Spot *s = spots(n);
    next = meadow({s[spot].x, 0, s[spot].z}, 55);
    for (int k = 0; k < 6 && (next.y < -40 || len(flat(next - me)) < 25); k++) next = meadow({s[spot].x, 0, s[spot].z}, 70);
    if (next.y < -40) next = home;
    for (int i = 0; i < flock; i++) g[i].up = .02f + r.r(0, .10f) + len(g[i].p - from) * .035f;
    noiseAt(SX_FLUTTER, from, .9f, .62f);
    noiseAt(SX_GOOSE, from, .9f, r.r(.95f, 1.05f));
    honk = 0;
  }
  // Something fast close by? The nearest vehicle that will be here within a moment.
  static bool chased(vec3 p, float add) {
    for (auto &c : cars.v) {
      if (!c.on || fabsf(c.p.x - p.x) > 45 || fabsf(c.p.z - p.z) > 45) continue;
      const float v = len(c.v), l = len(c.p - p);
      if (v > 1.2f && l < add + c.s().half.x + v * .8f && (l < add + c.s().half.x + 1 || dot(p - c.p, c.v) > 0)) return true;
    }
    return false;
  }
  void geese(float dt) {
    if (tick % 120 == 0) settle();
    if (!flock) return;
    const bool afoot = hero.mode == PM_FOOT, night = gEnv.night() > .7f;
    if (air > 0 && (air -= dt) <= 0) {  // down again, at another place
      home = next;
      for (int i = 0; i < flock; i++) g[i].tgt = stand(home, 4 + flock * .22f);
    }
    vec3 lead = g[0].p;
    if (air > 0) {  // the first flies a ring over the park, the others hang behind it in a V
      turn += dt * .30f;
      honk -= dt;
      if (honk < 0) honk = r.r(.35f, 1.3f), noiseAt(SX_GOOSE, g[r.i(flock)].p, .55f, r.r(.88f, 1.12f));
    }
    // now and then the whole flock walks elsewhere, in single file and in no hurry
    if (air <= 0 && (stroll -= dt) <= 0) {
      stroll = r.r(35, 70);
      if (const vec3 to = meadow(home, 28); !night && to.y > -40 && len(to - home) > 10) {
        home = to;
        for (int i = 0; i < flock; i++) g[i].tgt = stand(home, 4 + flock * .22f), g[i].t = -1 - i * .9f, g[i].want = 0;
      }
    }
    for (const Event &e : gEvents.last) {
      if ((e.type == EV_SHOT || e.type == EV_EXPLODE || (e.type == EV_CRASH && e.mag > 3)) && len(e.p - home) < 60) rise(e.p);
      if (e.type == EV_HORN && len(e.p - home) < 35)  // they turn and look, and that is all
        for (int i = 0; i < flock; i++)
          if (g[i].st == GROUND) g[i].want = 0, g[i].t = r.r(2, 3), g[i].v = {0, 0, 0}, g[i].tgt = g[i].p, g[i].yaw = Life::toYaw(e.p - g[i].p) + r.r(-.3f, .3f);
    }
    hissT -= dt;
    int angry = 0;
    for (int i = 0; i < flock; i++) angry += g[i].st == CHARGE;
    for (int i = 0; i < flock; i++) {
      Goose &a = g[i];
      const vec3 to = flat(me - a.p);
      const float ds = len(to), dy = fabsf(me.y - a.p.y);
      if (a.st == AIR) {
        if (air > 0) {
          const float R = 40, h = 12;
          vec3 at;
          if (!i)
            at = home + vec3{cosf(turn) * R, h, sinf(turn) * R};
          else {
            const vec3 f = yawDir(g[0].yaw), n{-f.z, 0, f.x};
            const int k = (i + 1) / 2;
            at = lead - f * (1.7f * k) + n * ((i & 1 ? 1.25f : -1.25f) * k) + vec3{0, .12f * k, 0};
          }
          const vec3 e = at - a.p;
          a.v = damp(a.v, norm(e + vec3{0, .01f, 0}) * std::min(13.f, 4 + len(e) * .9f), a.t > 0 ? .5f : 1.6f, dt);
        } else {
          const vec3 e = flat(a.tgt - a.p);
          const float L = len(e);
          const vec3 at = a.tgt + vec3{0, std::max(0.f, L * .34f - .3f), 0} - a.p;
          a.v = damp(a.v, norm(at + vec3{0, -.01f, 0}) * std::min(11.f, len(at) * 1.3f + .5f), 2.6f, dt);
          if (len(a.p - a.tgt) < .3f) a.st = GROUND, a.p = a.tgt, a.low = a.p.y, a.v = {0, 0, 0}, a.t = r.r(1, 3), a.want = 0, a.up = 0;
        }
        a.t -= dt;
        a.p += a.v * dt;
        if ((tick + i) % 5 == 0) a.low = W.ground(a.p.x, a.p.z, a.p.y + .3f).y;
        a.p.y = std::max(a.p.y, a.low);
        if (len(flat(a.v)) > .4f) a.yaw += wrapPi(Life::toYaw(a.v) - a.yaw) * (1 - expf(-5 * dt));
        a.fly = damp(a.fly, 1, 9, dt);
        a.flap += dt * (air > 0 ? 23 + i % 3 : 12);
        a.neck = damp(a.neck, 0, 5, dt);
        continue;
      }
      // on the ground
      if (a.up > 0 && (a.up -= dt) <= 0) {
        const vec3 aw = norm(flat(a.p - me) + flat(r.dir()) * .8f + vec3{.01f, 0, 0});
        a.st = AIR, a.t = 1.1f;
        a.v = aw * 4.5f + vec3{0, 4.2f, 0};
        continue;
      }
      if ((tick + i) % 6 == 0) {
        if (chased(a.p, 3.2f)) rise(a.p);
        if (air > 0 && a.up <= 0) a.up = .05f;
        for (auto &n : life.folk())
          if (n.on && n.sp > .3f && fabsf(n.p.x - a.p.x) < 1.2f && fabsf(n.p.z - a.p.z) < 1.2f && a.st == GROUND) {  // gives way, just
            const vec3 e = norm(flat(a.p - n.p) + vec3{.01f, 0, 0});
            if (Life::openGround(a.p + e * .5f)) a.v = e * .9f, a.t = .5f, a.want = -.6f;
          }
      }
      if (dy < 2.5f && spd > 4.7f && ds < 4 + spd * .8f) rise(a.p);
      if (a.st == CHARGE) {
        a.t -= dt;
        a.want = -1;
        const float s = ds > .95f ? 3.4f : 0;
        a.v = damp(a.v, norm(to + vec3{.001f, 0, 0}) * s, 7, dt);
        if (ds < 1.1f && !a.nipped) {
          a.nipped = true;
          noiseAt(SX_GOOSE, a.p, .8f, 1.12f);
          noiseAt(SX_THUD, a.p, .15f, 1.7f);
          if (hero.mode == PM_BOARD && sk8.st != SK_BAIL) sk8.bump(flat(a.p - sk8.pos));
          for (auto &n : life.folk())
            if (n.on && len(n.p - me) < 14) {
              life.speak(n, L_GOOSE, true);
              break;
            }
        }
        if (a.t < 0 || ds > 7) a.st = GROUND, a.t = r.r(1, 2), a.tgt = stand(home, 5), a.v = {0, 0, 0};
      } else {
        a.t -= dt;
        const bool wary = ds < 6.5f && dy < 2 && !hero.dead;
        if (wary && a.t < 1.2f) {  // heads up, one eye on him; nearer than that they mean it
          const bool mean = ds < 3.2f;
          a.t = 1.2f;
          a.want = mean ? -1 : 0;
          a.v = mean && i % 3 && ds < 2.2f ? norm(flat(a.p - me) + vec3{.01f, 0, 0}) * .7f : vec3{0, 0, 0};
          if (len(a.v) > 0 && !Life::openGround(a.p + norm(a.v) * .5f)) a.v = {0, 0, 0};
          a.tgt = a.p;
          if (len(a.v) < .1f) a.yaw += wrapPi(Life::toYaw(to) + (mean ? 0 : (i & 1 ? .7f : -.7f)) - a.yaw) * (1 - expf(-7 * dt));
          if (mean && hissT < 0) {
            hissT = r.r(1.3f, 2.2f);
            noiseAt(SX_HISS, a.p, .6f, r.r(.9f, 1.1f));
            if (i % 3 == 0 && angry < 2 && (afoot || hero.mode == PM_BOARD)) a.st = CHARGE, a.t = 2.2f, a.nipped = false, angry++;
          }
        } else if (wary) {
          if (len(a.v) < .1f) a.yaw += wrapPi(Life::toYaw(to) + (ds < 3.2f ? 0 : (i & 1 ? .7f : -.7f)) - a.yaw) * (1 - expf(-7 * dt));
        } else if (const vec3 e = flat(a.tgt - a.p); a.t > -1 && len(e) > .5f && a.t < 0) {  // on the way
          a.v = norm(e) * .75f;
          a.want = 0;
          if ((tick + i) % 12 == 0 && !Life::openGround(a.p + norm(e) * .5f)) a.tgt = a.p;
          a.t = -.01f;
        } else if (a.t < -1)
          a.t += 2 * dt;  // waits its turn in the file
        else if (a.t < 0) {
          const float c = r.f();
          a.v = {0, 0, 0};
          a.t = r.r(1.5f, 6);
          a.want = night ? 0 : c < .72f ? 1 : 0;
          if (!night && c > .82f) {
            vec3 p = a.p + yawDir(a.yaw + r.r(-1.2f, 1.2f)) * r.r(.8f, 3);
            if (len(p - home) < 9 && lawn(p) && fabsf(p.y - a.p.y) < .4f) a.tgt = p, a.t = -.01f;
          }
        }
      }
      if (const float v = len(a.v); v > .05f) {
        a.yaw += wrapPi(Life::toYaw(a.v) - a.yaw) * (1 - expf(-6 * dt));
        a.p += a.v * dt;
        a.flap += v * 11 * dt;
      }
      for (int k = 0; k < i; k++)  // not through each other
        if (g[k].st == GROUND) {
          const vec3 e = flat(a.p - g[k].p);
          if (const float l = len(e); l < .5f && l > .01f) a.p += e * ((.5f - l) / l * .1f);
        }
      if (afoot && ds < .5f && dy < 1 && ds > .01f) {  // he does not walk through one: both give a little
        const vec3 e = to * ((.5f - ds) / ds);
        if (Life::openGround(hero.p + e)) hero.p += e * .6f;
        a.p -= e * .4f;
      }
      if ((tick + i) % 4 == 0) a.low = W.ground(a.p.x, a.p.z, a.p.y + .4f).y;
      a.p.y = damp(a.p.y, a.low, 14, dt);
      a.fly = damp(a.fly, a.st == CHARGE ? .55f : 0, 7, dt);
      if (a.st == CHARGE) a.flap += 14 * dt;
      a.neck = damp(a.neck, a.want, 6, dt);
    }
    if ((honkT -= dt) < 0) {
      honkT = r.r(6, 16);
      if (!night && air <= 0 && len(me - home) < 70) noiseAt(SX_GOOSE, g[r.i(flock)].p, .3f, r.r(.9f, 1.1f));
    }
  }
  // Drawn at p on its feet, 0.9 m with the head up.
  static void goose(MB &b, const BirdS &s, int i, bool fine) {
    const float fl = s.fly, up = std::max(0.f, 1 - fabsf(s.peck)) * (1 - fl), dn = std::max(0.f, s.peck) * (1 - fl), hs = std::max(0.f, -s.peck) * (1 - fl), k = .94f + .02f * (i % 6);
    const vec3 brown = rgb(0x8c7a64) * (.92f + .03f * (i % 5)), dark = rgb(0x4e4438), black = rgb(0x161616), white = rgb(0xf2f2ee), pale = rgb(0xb8a890);
    const float in = fl > .7f ? 1.f : 0;  // legs in
    const mat4 X = mAt(s.p, s.yaw) * mQuat(qaxis({1, 0, 0}, sinf(s.flap) * .07f * (1 - fl))) * mTrans({0, in ? -.25f : 0, 0});
    b.X = X;
    for (int c = 0; c < 3; c++) b.X.m[c] *= k, b.X.m[4 + c] *= k, b.X.m[8 + c] *= k;
    const int seg = fine ? 11 : 6;
    auto G = [&](float x, float y, float h, float w, vec3 c) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, c, M_CLOTH, .85f}; };
    const Ring body[] = {G(-.44f, .45f, .008f, .05f, black), G(-.35f, .44f, .035f, .06f, black), G(-.33f, .43f, .06f, .075f, white), G(-.24f, .42f, .10f, .105f, white),
                         G(-.18f, .415f, .125f, .125f, brown), G(-.02f, .41f, .15f, .15f, brown), G(.13f, .425f, .14f, .135f, brown), G(.23f, .46f, .10f, .095f, pale), G(.29f, .50f, .05f, .05f, pale)};
    b.loft(body, 9, seg);
    // the neck runs through three points, by what it is doing
    const vec3 A{.24f, .50f, 0}, M = vec3{.34f, .70f, 0} * up + vec3{.45f, .36f, 0} * dn + vec3{.46f, .49f, 0} * hs + vec3{.44f, .50f, 0} * fl,
               H = vec3{.36f, .87f, 0} * up + vec3{.54f, .07f + .02f * sinf(s.flap * 3 + i), 0} * dn + vec3{.70f, .44f, 0} * hs + vec3{.66f, .52f, 0} * fl;
    Ring neck[5];
    for (int j = 0; j < 5; j++) {
      const float t = j / 4.f;
      const vec3 p = A * ((1 - t) * (1 - t)) + M * (2 * t * (1 - t)) + H * (t * t), d = norm((M - A) * (1 - t) + (H - M) * t + vec3{1e-4f, 0, 0}), n{-d.y, d.x, 0};
      const float w = lerp(.055f, .032f, t);
      neck[j] = {p, n * w, {0, 0, w}, j ? black : brown, M_CLOTH, .7f};
    }
    b.loft(neck, 5, fine ? 8 : 5);
    b.st = S(black, M_CLOTH, .6f);
    b.ball(H + vec3{.015f, .01f, 0}, {.062f, .045f, .04f}, fine ? 10 : 6, fine ? 6 : 4);
    b.cyl(H + vec3{.06f, .005f, 0}, H + vec3{.125f, -.012f, 0}, .022f, .009f, fine ? 6 : 4);
    b.st = S(white, M_CLOTH, .7f);
    b.ball(H + vec3{-.005f, -.012f, 0}, {.034f, .034f, .0435f}, fine ? 8 : 5, fine ? 5 : 3);
    for (float z : {-1.f, 1.f}) {
      if (fl > .06f) {  // spread: two lengths with a bend between them
        const float a = sinf(s.flap) * lerp(.35f, .62f, fl), c = a * .7f - .25f * cosf(s.flap);
        const vec3 r0{.08f, .50f, z * .10f}, e{.10f, .50f + sinf(a) * .42f * fl, z * (.10f + .42f * fl * cosf(a))}, t = e + vec3{-.12f, sinf(c) * .46f, z * cosf(c) * .46f} * fl;
        const Ring w[] = {{r0, {.17f, 0, 0}, {0, .025f, 0}, brown}, {e, {.15f, 0, 0}, {0, .018f, 0}, dark}, {lerp(e, t, .6f), {.11f, 0, 0}, {0, .012f, 0}, dark}, {t, {.03f, 0, 0}, {0, .006f, 0}, black}};
        b.loft(w, 4, fine ? 8 : 6);
      } else {
        const Ring w[] = {{{.17f, .46f, z * .115f}, {0, .05f, 0}, {0, 0, .02f}, brown * .9f}, {{.02f, .46f, z * .14f}, {0, .085f, 0}, {0, 0, .025f}, dark}, {{-.20f, .47f, z * .105f}, {0, .055f, 0}, {0, 0, .02f}, dark},
                          {{-.40f, .485f, z * .03f}, {0, .015f, 0}, {0, 0, .012f}, black}};
        b.loft(w, 4, fine ? 7 : 5);
      }
      if (!in) {
        b.st = S(0x24221f, M_PLAIN, .6f);
        const float st = sinf(s.flap + (z > 0 ? PI : 0)) * .08f * (1 - fl), lift = std::max(0.f, cosf(s.flap + (z > 0 ? PI : 0))) * .03f * (fl < .1f ? 1 : 0);
        b.cyl({-.02f, .32f, z * .07f}, {.0f + st, .02f + lift, z * .075f}, .014f, .011f, 5, false);
        b.box({.04f + st, .010f + lift, z * .075f}, {.05f, .008f, .035f});
      }
    }
    b.X = mat4();
  }

  // ---- squirrels ----
  static float rootOf(int kind) { return kind >= PR_YARD && kind <= PR_TALL_END ? PROPS[kind].r : kind >= PR_TREE_A && kind <= PR_TREE_C ? .13f : 0; }
  static bool park(vec3 p, float in = 0) {  // Victoria Park, between its four streets
    static const vec2 c[] = {{67, -370}, {-75, -750}, {110, -819}, {253, -440}};
    for (int i = 0; i < 4; i++) {
      const vec2 a = c[i], e = c[(i + 1) % 4] - a;
      if ((e.x * (p.z - a.y) - e.y * (p.x - a.x)) / len(e) < in) return false;
    }
    return true;
  }
  void trees() {  // every one gets a tree near him, most of them in the park
    sqAt = me;
    int cand[96], n = 0, seen = 0;
    for (auto &t : W.tile) {
      if (t->state != Tile::LIVE || t->dist(me) > 50) continue;
      for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
        const Prop &o = W.props[i];
        if (o.broken || rootOf(o.kind) <= 0 || fabsf(o.p.x - me.x) > 48 || fabsf(o.p.z - me.z) > 48) continue;
        seen++;
        if (n < 96) cand[n++] = i;
        else if (const int k = r.i(seen); k < 96) cand[k] = i;
      }
    }
    const int most = gEnv.night() > .6f || gEnv.rain > .6f ? 0 : park(me, -40) ? SQ : 4;
    for (int i = 0; i < SQ; i++) {
      Squirrel &s = q[i];
      if (s.st >= 0 && (len(flat(s.p - me)) > 62 || (i >= most && len(s.p - me) > 25))) s.st = GONE;
      if (s.st >= 0 || i >= most || !n) continue;
      for (int k = 0; k < 8; k++) {
        const int id = cand[r.i(n)];
        const Prop &o = W.props[id];
        const float d = len(flat(o.p - me));
        bool ok = d > 14;
        for (auto &x : q) ok &= x.st < 0 || x.prop != id;
        if (!ok) continue;
        s = Squirrel();
        s.prop = id, s.tree = o.p, s.rad = rootOf(o.kind) + .05f, s.st = GROUND, s.t = r.r(0, 2);
        s.p = s.tgt = around(s, r.r(1.2f, 5));
        s.yaw = r.r(0, TAU);
        break;
      }
    }
  }
  vec3 around(const Squirrel &s, float d) {
    for (int k = 0; k < 6; k++) {
      vec3 p = s.tree + yawDir(r.r(0, TAU)) * d;
      if (!Town::low(gTown.at(p.x, p.z)) && lawn(p)) return p;
    }
    vec3 p = s.tree + yawDir(s.ang) * (s.rad + .25f);
    p.y = W.ground(p.x, p.z, s.tree.y + .8f).y;
    return p;
  }
  void squirrels(float dt) {
    if ((tick + 40) % 240 == 0 || len(flat(me - sqAt)) > 24) trees();
    for (int i = 0; i < SQ; i++) {
      Squirrel &s = q[i];
      if (s.st < 0) continue;
      const vec3 to = flat(me - s.p);
      const float ds = len(to);
      if ((tick + i) % 30 == 0 && (s.prop >= (int)W.props.size() || W.props[s.prop].broken || len(W.props[s.prop].p - s.tree) > .1f)) {  // its tree is gone: away to the next
        float bd = 40;
        int id = -1;
        for (auto &t : W.tile)
          if (t->state == Tile::LIVE && t->dist(s.p) < 40)
            for (int k = t->prop0; k < t->prop0 + t->nprop; k++)
              if (const Prop &o = W.props[k]; !o.broken && rootOf(o.kind) > 0)
                if (const float l = len(o.p - s.tree); l > .5f && l < bd) bd = l, id = k;
        if (id < 0) {
          s.st = GONE;
          continue;
        }
        s.prop = id, s.tree = W.props[id].p, s.rad = rootOf(W.props[id].kind) + .05f, s.st = RUN, s.h = 0;
        if (s.p.y > s.tree.y + 1) s.p.y = W.ground(s.p.x, s.p.z, s.p.y).y;
      }
      s.ang = wrapPi(s.ang);
      if (s.st != TRUNK && ((ds < 3.6f + (spd > 4.7f ? 4.5f : 0) && fabsf(to.y) < 3) || ((tick + i) % 5 == 0 && chased(s.p, 3.5f)))) s.st = RUN, s.sit = 0;
      if (s.st == RUN) {
        const vec3 e = flat(s.tree - s.p);
        const float L = len(e);
        if (L < s.rad + .12f) {
          s.st = TRUNK, s.ang = Life::toYaw(s.p - s.tree), s.h = std::max(0.f, s.p.y - s.tree.y), s.calm = 0;
          noiseAt(SX_STEP_WOOD, s.p, .12f, 2.4f);
        } else {
          vec3 v = e / L;
          if (ds < 1.6f && dot(v, to) > 0) v = norm(v - to * (1.3f / std::max(.2f, ds)));  // round him, not between his feet
          s.p += v * (6.2f * dt);
          s.yaw += wrapPi(Life::toYaw(v) - s.yaw) * (1 - expf(-14 * dt));
          s.run += 26 * dt;
          if (chased(s.p, .9f)) s.p += norm(flat(s.tree - s.p)) * (5 * dt);
        }
      } else if (s.st == TRUNK) {  // always on the side he cannot see
        const float away = wrapPi(Life::toYaw(s.tree - me) - s.ang), k = clampf(away, -4.5f * dt, 4.5f * dt);
        const float up = ds < 12 ? 2.1f + .25f * (i % 5) : 1.2f;
        s.calm = ds > 9 ? s.calm + dt : 0;
        const float want = s.calm > 5 ? 0 : up, dh = clampf(want - s.h, -1.6f * dt, 2.8f * dt);
        s.ang += k, s.h += dh;
        s.run += (fabsf(k) * s.rad * 6 + fabsf(dh)) * 16;
        s.p = s.tree + yawDir(s.ang) * s.rad + vec3{0, s.h, 0};
        s.yaw = s.ang;
        if (want <= 0 && s.h < .05f) s.st = GROUND, s.tgt = around(s, 1.5f), s.t = 0;
      } else {
        s.t -= dt;
        const vec3 e = flat(s.tgt - s.p);
        const float L = len(e);
        if (ds < 9) {  // freezes upright, looks at him
          s.sit = damp(s.sit, 1, 14, dt), s.tgt = s.p, s.t = std::max(s.t, .8f);
          s.yaw += wrapPi(Life::toYaw(to) + .5f - s.yaw) * (1 - expf(-9 * dt));
        } else if (L > .12f) {  // a few hops, a stop, a few more
          const bool go = fmodf(gTime * .9f + i * .37f, 1.f) < .7f;
          s.sit = damp(s.sit, 0, 14, dt);
          if (go) s.p += e * (2.4f * dt / L), s.run += 15 * dt, s.yaw += wrapPi(Life::toYaw(e) - s.yaw) * (1 - expf(-12 * dt));
        } else {
          s.sit = damp(s.sit, i + (int)(gTime * .3f) & 1 ? 1.f : -.35f, 8, dt);
          if (s.t < 0) s.t = r.r(1.5f, 5), s.tgt = around(s, r.r(1, 6));
        }
      }
      if (s.st != TRUNK && (tick + i) % 4 == 0) s.p.y = W.ground(s.p.x, s.p.z, s.p.y + .4f).y;
      s.climb = damp(s.climb, s.st == TRUNK ? 1 : 0, 16, dt);
    }
  }
  static void squirrel(MB &b, const BirdS &s, int i, bool fine) {
    const vec3 c = rgb(i % 7 == 6 ? 0x3a2a1c : 0x17140f), t = c * 1.5f;
    const bool trunk = s.fly > .5f;
    const vec3 f = yawDir(s.yaw);
    const float sit = trunk ? 0 : std::max(0.f, s.peck), hop = fabsf(sinf(s.flap)) * (1 - sit) * (trunk ? .01f : .05f);
    b.X = trunk ? mTrans(s.p + f * .06f) * mQuat(qbasis({0, 1, 0}, f)) : mAt(s.p + vec3{0, .06f + hop, 0}, s.yaw);
    const mat4 X = b.X;
    b.X = X * mQuat(qaxis({0, 0, 1}, sit * 1.05f - std::max(0.f, -s.peck) * .5f + (trunk ? 0 : cosf(s.flap) * .16f * (1 - sit))));
    const int seg = fine ? 9 : 5;
    auto G = [&](float x, float y, float h, float w) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, c, M_CLOTH, .95f}; };
    const Ring body[] = {G(-.11f, .02f, .02f, .02f), G(-.07f, .025f, .05f, .05f), G(0, .03f, .055f, .05f), G(.07f, .035f, .042f, .038f), G(.11f, .045f, .026f, .026f)};
    b.loft(body, 5, seg);
    b.st = S(c, M_CLOTH, .95f);
    const vec3 h{.145f, .062f, 0};
    b.ball(h, {.040f, .030f, .027f}, seg, fine ? 6 : 4);
    if (fine)
      for (float z : {-1.f, 1.f}) {
        b.cyl(h + vec3{-.012f, .022f, z * .015f}, h + vec3{-.018f, .05f, z * .02f}, .010f, .003f, 5);
        b.cyl({.06f, .01f, z * .03f}, {.085f + (sit > .4f ? .03f : cosf(s.flap) * .03f), sit > .4f ? .0f : -.05f, z * .025f}, .012f, .008f, 5);
        b.cyl({-.06f, .0f, z * .04f}, {-.04f - cosf(s.flap) * .03f * (1 - sit), -.045f, z * .045f}, .018f, .010f, 5);
      }
    // the tail: over the back when it sits, streaming when it runs
    b.X = X;
    const float cu = trunk ? .12f : lerp(.35f + .1f * sinf(s.flap), 1, sit);
    const vec3 a{lerp(-.10f, -.06f, sit), .03f, 0}, m = a + lerp(vec3{-.14f, .03f, 0}, vec3{-.12f, .10f, 0}, cu), e = m + lerp(vec3{-.14f, .02f, 0}, vec3{.02f, .16f, 0}, cu), z = e + lerp(vec3{-.05f, .02f, 0}, vec3{-.05f, .04f, 0}, cu);
    auto T = [&](vec3 p, vec3 d, float w) {
      d = norm(d);
      return Ring{p, vec3{-d.y, d.x, 0} * w, {0, 0, w}, t, M_CLOTH, 1};
    };
    const Ring tail[] = {T(a, m - a, .016f), T(lerp(a, m, .6f), m - a, .036f), T(m, e - a, .044f), T(e, e - m, .042f), T(z, z - e, .008f)};
    b.loft(tail, 5, seg);
    b.X = mat4();
  }

  // ---- the lights in Victoria Park: December and the first days of January, from dusk to 23:00 ----
  static bool festive() {
    int y, m, d;
    Env::dateOf(gEnv.day, y, m, d);
    return (m == 12 || (m == 1 && d < 7)) && gEnv.hour > 12 && gEnv.hour < 23 && gEnv.lamps();
  }
  static const int KINDS = PR_TALL_END - PR_YARD + 4, HUES = 4;  // see kindOf()
  GpuMesh lamps[KINDS][HUES];
  bool hung[KINDS][HUES] = {};
  struct Lit {
    vec3 p;
    float yaw;
    int kind;
    mat4 X;
    float fell;
  };
  std::vector<Lit> lit;
  int litVer = -1;
  static int kindOf(int k) { return k >= PR_YARD && k <= PR_TALL_END ? k - PR_YARD : k >= PR_TREE_A && k <= PR_TREE_C ? PR_TALL_END - PR_YARD + 1 + k - PR_TREE_A : -1; }
  static unsigned hue(int h) {
    static const unsigned c[] = {0xffe0a0, 0x4060ff, 0xe03040, 0x30c060};
    return c[h];
  }
  template <class F>
  static void along(int kind, float step, F &&f) {  // f(place, on the trunk): round it, then out along its nine thickest limbs, for a tree of this kind
    const auto &bone = W.proto[kind <= PR_TALL_END - PR_YARD ? PR_YARD + kind : PR_TREE_A + kind - (PR_TALL_END - PR_YARD + 1)].bone;
    const float pitch = .30f;
    for (size_t b = 0, out = 0; b < bone.size() && out < 9; b++) {
      const auto &o = bone[b];
      float s = 0, next = b ? .2f : .55f;  // the trunk starts below the ground
      for (size_t i = 0; i + 1 < o.p.size(); i++) {
        const vec3 d = o.p[i + 1] - o.p[i], e = norm(d), u = norm(cross(e, vec3{0, .02f, 1})), w = cross(u, e);
        const float L = len(d);
        for (; next < s + L; ) {
          const float k = (next - s) / L, R = lerp(o.r[i], o.r[i + 1], k) + .035f, a = next / pitch * TAU;
          f(o.p[i] + d * k + (u * cosf(a) + w * sinf(a)) * R, !b);
          next += b ? step * 1.25f : step * pitch / sqrtf(TAU * R * TAU * R + pitch * pitch);
        }
        s += L;
      }
      out += b > 0;
    }
  }
  static unsigned second(int h, int kind) { return hue(h ? 0 : 3 - kind % 3); }  // of the branches
  const GpuMesh *strings(int kind, int h) {
    GpuMesh &g = lamps[kind][h];
    if (hung[kind][h]) return &g;
    hung[kind][h] = true;
    Mesh d;
    MB m(&d);
    along(kind, .24f, [&](vec3 p, bool trunk) {
      m.st = S(trunk ? hue(h) : second(h, kind), M_GLOW, .5f, .75f);
      m.ball(p, {.045f, .045f, .045f}, 4, 2);
    });
    g.upload(d);
    return &g;
  }
  void lights(MB &b, vec3 eye) {
    if (!gTown.on || len(vec3{90 - eye.x, 0, -600 - eye.z}) > 700 || !festive()) return;
    if (litVer != W.version) {
      litVer = W.version;
      lit.clear();
      for (auto &t : W.tile)
        if (t->state == Tile::LIVE)
          for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
            const Prop &o = W.props[i];
            if (kindOf(o.kind) >= 0 && park(o.p, 2) && ((int)floorf(o.p.x * 5) + (int)floorf(o.p.z * 7)) % 3 == 0) lit.push_back({o.p, o.yaw, kindOf(o.kind), Kit::stand(o), o.broken ? o.brokenAt : 1e9f});
          }
    }
    float bd[6];
    int bi[6], n = 0;
    for (size_t i = 0; i < lit.size(); i++) {
      const Lit &l = lit[i];
      const float d = len(l.p - eye);
      if (d > 500 || gTime >= l.fell) continue;
      const mat4 &X = l.X;
      const int h = hueOf(l);
      if (d < 20)
        R.inst(strings(l.kind, h), X);
      else  // the picture leaves out what is small in a mesh far away: here fewer, none under a pixel
        along(l.kind, d < 60 ? .55f : d < 160 ? 1.1f : 2.2f, [&](vec3 p, bool trunk) { Harbor::bulb(b, xform(X, p), eye, rgb(trunk ? hue(h) : second(h, l.kind)), .05f, .8f); });
      if (d > 40) continue;
      int k = n < 6 ? n++ : 6;
      if (k == 6 && d >= bd[--k]) continue;
      for (; k > 0 && bd[k - 1] > d; k--) bd[k] = bd[k - 1], bi[k] = bi[k - 1];
      bd[k] = d, bi[k] = (int)i;
    }
    for (int k = 0; k < n; k++) R.light(lit[bi[k]].p + vec3{0, 2.6f, 0}, rgb(hue(hueOf(lit[bi[k]]))) * (1.3f * smooth(40, 28, bd[k])), 9);
  }
  static int hueOf(const Lit &l) { return ((int)floorf(l.p.x * 3) * 7 + (int)floorf(l.p.z * 3)) & 3; }

  // ---- him, the rails and a train ----
  vec3 boardAt{1e6f, 0, 0};
  float told = 0;
  void board(float dt) {  // small hard wheels: every rail of a bad crossing takes a tenth of the speed. Nothing trips him
    told -= dt;
    if (hero.mode == PM_BOARD && sk8.st == SK_GROUND)
      if (const float k = gCross.passed(boardAt, sk8.pos, true); k > 0) {
        const float v = len(sk8.vel);
        sk8.vel *= 1 - .11f * k;
        noiseAt(SX_CURB, sk8.pos, (.12f + .5f * k) * sat(v / 5), 1.35f);
        sk8.shake = std::max(sk8.shake, .16f * k * sat(v / 6));
        if (k > .9f && told < 0) told = 90, gDash.hint("Bad crossing: ollie over the rails or carry the board", 3);
      }
    boardAt = sk8.pos;
  }
  void rails() {
    if (hero.mode == PM_FOOT || hero.mode == PM_BOARD) {
      vec3 out, v;
      bool front;
      if (trains.touch(hero.p, .38f, out, front, v)) {
        if (front && len(v) > 2) {
          hero.hurt(std::min(.7f, len(v) * .05f));
          player.thrown(v * .8f + norm(out + vec3{.01f, 0, 0}) * 4.f + vec3{0, 3, 0});
          noiseAt(SX_THUD, hero.p, .9f, .7f);
        } else if (hero.mode == PM_BOARD) {
          sk8.pos += out;
          const vec3 n = norm(out + vec3{1e-4f, 0, 0});
          if (const float w = dot(sk8.vel, n); w < 0) {
            sk8.vel -= n * w;
            if (w < -4 && sk8.st != SK_BAIL) sk8.bail("Slammed!");
          }
        } else
          hero.p += out;
      }
    }
    if (trains.said >= 0) {
      const vec3 c = trains.cross[trains.said].p;
      trains.said = -1;
      Life::Npc *n = nullptr;
      for (auto &m : life.folk())
        if (m.on && len(m.p - me) < 18 && (!n || len(m.p - me) < len(n->p - me))) n = &m;
      if (n) life.look(*n, c + vec3{0, 3, 0}, 3), life.speak(*n, L_RAIL, true);
    }
    if (tick % 30 == 0 && spd < 2.5f) {
      for (auto &c : trains.cross)
        if (float left; c.shut > .5f && fabsf(c.p.x - me.x) < 40 && fabsf(c.p.z - me.z) < 40)
          if (const Trains::Train *t = trains.blocks(c, left))
            gDash.hint(t->kind == Trains::HOLIDAY ? "The holiday train! Lights, a band, and for once nobody minds" : left < 0 ? fmt("A freight train, %d cars. It has stopped", t->cars) : t->kind == Trains::COACHES ? std::string("A passenger train. Not long") : fmt("A freight train, %d cars. %d more seconds", t->cars, (int)left), .4f);
      if (hero.mode == PM_FOOT && len(vec3{242 - me.x, 0, 290 - me.z}) < 45)
        if (const auto *e = Trains::nextOut(gEnv.railHour())) {
          const int m = (int)lroundf(e->off * 60), in = (int)ceilf(fmodf(e->off - gEnv.railHour() + 24, 24.f) / Env::FAST);  // the hour in the table is not the one on his watch
          gDash.hint(gEnv.live ? fmt("London station. Next train: in %d minute%s, number %d to %s", in, in == 1 ? "" : "s", e->no, e->to)
                               : fmt("London station. Next train: %d:%02d, number %d to %s", m / 60, m % 60, e->no, e->to), .4f);
        }
    }
    if (tick % 60 == 0)  // people cheer while the holiday train plays
      for (int i = 0; i < trains.runs; i++)
        if (trains.run[i].kind == Trains::HOLIDAY && trains.close[i] && trains.run[i].v < 3)
          for (auto &m : life.folk())
            if (m.on && len(m.p - me) < 45) {
              m.cheer = std::max(m.cheer, .9f);
              if (r.chance(.03f)) life.speak(m, L_FEAST);
            }
  }
  vec3 somebody(bool goose) const {  // the nearest one, for scripted takes
    vec3 o{0, -50, 0};
    float bd = 1e9f;
    auto see = [&](int st, vec3 p) {
      if (const float d = len(p - hero.p); st >= 0 && d < bd) bd = d, o = p;
    };
    if (goose)
      for (auto &a : g) see(a.st, a.p);
    else
      for (auto &a : q) see(a.st, a.p);
    return o;
  }
  void step(float dt) {
    if (!gTown.on) return;
    me = hero.p;
    spd = len(flat(hero.v));
    board(dt);
    rails();
    geese(dt);
    squirrels(dt);
    if ((talkT -= dt) < 0) {  // now and then somebody has seen them too
      talkT = r.r(25, 60);
      const Lines *l = park(me) ? festive() ? &L_LIGHTS : &L_SQUIRREL : flock && len(me - home) < 40 ? &L_GOOSE : nullptr;
      if (l)
        for (auto &n : life.folk())
          if (n.on && len(n.p - me) < 10) {
            life.speak(n, *l);
            break;
          }
    }
    tick++;
  }
  void write(Snap &s) const {
    for (int i = 0; i < GEESE; i++) {
      const Goose &a = g[i];
      s.bird[PIGEONS + i] = {a.st < 0 ? vec3{0, -50, 0} : a.p, a.yaw, a.flap, a.fly, a.neck};
    }
    for (int i = 0; i < SQ; i++) {
      const Squirrel &a = q[i];
      s.bird[PIGEONS + GEESE + i] = {a.st < 0 ? vec3{0, -50, 0} : a.p, a.yaw, a.run, a.climb, a.sit};
    }
  }
  void draw(MB &b, const Snap &s, const View &v) {
    if (!gTown.on) return;
    const vec3 f = norm(v.at - v.eye);
    for (int i = 0; i < GEESE + SQ; i++) {
      const BirdS &o = s.bird[PIGEONS + i];
      const vec3 d = o.p - v.eye;
      const float L = len(d) * tanf(v.fov * .5f) / tanf(.5f);
      if (o.p.y < -45 || dot(d, f) < -1 || L > (i < GEESE ? 190 : 75)) continue;
      i < GEESE ? goose(b, o, i, L < 22) : squirrel(b, o, i - GEESE, L < 14);
    }
    lights(b, v.eye);
  }
};
static Wildlife wild;
