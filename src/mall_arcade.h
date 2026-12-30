// High Score. The cabinet takes the keys, the city keeps running.
struct HighScore {
  bool on = false, over = false, record = false;
  enum Game { REDLINE, ORBIT } game = REDLINE;
  int best[2]{}, score = 0;
  const char *title() const { return game == REDLINE ? "REDLINE" : "ORBIT"; }
  vec3 screen, face, stood;
  float ready = 0, end = 0;
  static vec4 C(unsigned colour, float alpha = 1) { return Ink::C(colour, alpha); }

#include "mall_redline.inc"
#include "mall_orbit.inc"

  void coin() {
    if (hero.cash < 1) return;
    hero.cash--;
    on = true, over = record = false;
    score = 0, ready = 1.8f, end = 0;
    if (game == REDLINE) race = Redline();
    else orbit = Orbit();
    hud.help = false;
    snd.play(SX_CASH, .55f);
  }
  // Mark the save once per run, even when he steps away early.
  void finish(bool leave) {
    if (!over && score > best[game]) best[game] = score, record = true;
    over = true;
    if (leave) on = false;
    else snd.play(game == REDLINE ? SX_CRASH : SX_POP, .37f, 0, 1.4f);
  }
  bool keys(const Input &in) {
    if (!on) return false;
    if (in.hit[K_ENTER]) {
      finish(true);
      return true;
    }
    if (hud.help) return true;
    if (over) {
      end += DT;
      if (in.hit[K_ACT] && end > .45f) coin();
    } else if (ready > 0) {
      ready -= DT;
      if (ready <= 0) snd.play(SX_SHIFT, .5f);
    } else if (!(game == REDLINE ? race.drive(in, score) : orbit.fly(in, score)))
      finish(false);
    return true;
  }
  void step() {
    if (hero.mode != PM_FOOT || hero.dead || hero.busted || missions.cur >= 0 || missions.talking() || missions.ask || places.busy() || gigs.phone()) {
      if (on) finish(true);
      return;
    }
    if (on) {
      if (hero.heat > 0 || len(stood - hero.p) > .85f || !Mall::masonUpper().open(Mall::GAMES) || R.power(screen) < .5f) finish(true);
      return;
    }
    if (gDash.owned() || !player.ground || player.act != Player::A_MOVE) return;
    const auto *floor = W.mallAt(hero.p);
    if (!floor || !floor->mall->rise || !floor->mall->gamesRoom(hero.p)) return;
    const Mall &m = *floor->mall;
    mat4 f = m.gamesFrame();
    vec3 d = hero.p - m.world({411, 776});
    float x = dot(d, xdir(f, {1, 0, 0})), z = dot(d, xdir(f, {0, 0, 1}));
    if (x < -17 || x > 22 || z < 10 || z > 38 || fabsf(d.y) > .55f) return;
    float near = 1.07f;
    bool found = false;
    Mall::cabinets([&](float ax, float az, float turn, int, bool seat) {
      float dx = x - ax, dz = z - az;
      float side = cosf(turn) * dx + sinf(turn) * dz, out = cosf(turn) * dz - sinf(turn) * dx;
      if (fabsf(side) > .77f || out < .71f) return;
      float dist = len(vec2{side, out - (seat ? 1.94f : 1.27f)});
      if (dist >= near) return;
      near = dist, found = true;
      game = seat ? REDLINE : ORBIT;
      mat4 cab = f * mAt({ax, m.base, az}, turn);
      face = xdir(cab, {0, 0, 1});
      screen = xform(cab, {0, 1.405f, .38f});
    });
    if (!found) return;
    if (!m.open(Mall::GAMES)) return gDash.own(fmt("%s   Closed", title()));
    if (R.power(screen) < .5f) return gDash.own("No power.");
    if (hero.heat > 0) return gDash.own("Lose the heat first.");
    if (game == ORBIT && life.crowded(screen + face * .68f - vec3{0, 1.405f, 0}, .63f)) return gDash.own("This machine is taken.");
    if (hero.cash < 1) return gDash.own(fmt("%s   You need $1 to play.", title()));
    gDash.own(fmt("[E] Play %s   $1    Best %d", title(), best[game]));
    if (!gKeys.act) return;
    gKeys.act = false;
    gDash.tipT = 0;
    player.hv = {};
    stood = hero.p;
    coin();
  }
  // The ordinary joints go into clips and other players' games.
  void write(Snap &s) const {
    const bool car = game == REDLINE;
    const vec3 up{0, 1, 0}, right = cross(-face, up);
    vec3 base = screen - up * 1.405f;
    vec3 at = base + face * (car ? .91f : .68f);
    float yaw = atan2f(-face.z, -face.x);
    float scale = player.look.scale;
    Skel k = walkSkel(at + up * (car ? .49f : 0), yaw, 0, 0, 0, 0, car, player.look, 2);
    vec3 *j = k.j;
    j[J_LOOK] = j[J_HEAD] + norm(screen - j[J_HEAD]) * len(j[J_LOOK] - j[J_HEAD]);
    k.hid = 0;
    for (int q : {0, 1}) {
      float side = q ? 1.f : -1.f;
      int arm = q ? J_SHR : J_SHL;
      vec3 hand;
      if (car) {
        float angle = race.steer * .58f;
        hand = base + face * .40f + up * (.982f - side * .149f * sinf(angle)) + right * (side * .149f * cosf(angle));
        // Both shoes on the raised footboard.
        int hip = q ? J_HIPR : J_HIPL;
        vec3 ankle = at - face * .416f + right * (side * .132f) + up * (.239f + ANKLE);
        j[hip + 1] = ik2(j[hip], ankle, THIGH * scale, SHIN * scale, up - face * .37f);
        vec3 shift = ankle - j[hip + 2];
        j[hip + 2] = ankle;
        j[q ? J_TOER : J_TOEL] += shift;
        j[q ? J_SOR : J_SOL] += shift;
      } else {
        hand = base + face * .225f + up * (q ? .97f + .023f * sinf(s.t * 13) : 1.07f)
               + right * (q ? .18f : -.24f + .017f * orbit.speed);
      }
      j[arm + 1] = ik2(j[arm], hand, UARM * scale, FARM * scale, right * (.64f * side) - up);
      j[arm + 2] = hand;
      j[q ? J_PMR : J_PML] = hand - (q && !car ? up * .072f : right * (.105f * side));
    }
    s.sk = k;
    s.heading = yaw;
    s.flags &= ~SNF_BOARD, s.item = 0;
  }
  void film(View &v) const {
    // The glass measures 1.02 by .91 m. Frame it at 600 canvas units per metre.
    v = View();
    v.at = screen;
    v.eye = screen + face * .94f;
    v.fov = 2 * atanf(.6f / .94f);
  }
  void draw() const {
    Ink::Turn origin(ink, 0, 0, 0);
    ink.tf.x = ink.W * .5f - 306;
    ink.tf.y = 87;
    bool car = game == REDLINE;
    if (car) race.draw();
    else orbit.draw();
    ink.box(0, 0, 612, 48, 0, C(0x120d2b));
    ink.box(0, 47, 612, 2, 0, C(0xfd4973));
    ink.text(FN_TAPE, 19, 18, 24, C(0xffe290), fmt("%07d", score));
    ink.text(FN_CAPS, 20, 306, 24, C(0xfff3d4), title(), 0);
    ink.text(FN_TAPE, 17, 594, 24, C(0x8defed), fmt("HI %07d", best[game]), 1);
    if (ready > 0 || over) {
      ink.box(84, 190, 444, 119, 6, C(0x120c2c, .94f), C(0x2a163b), 2, C(0xfa5873));
      InkFx fx;
      fx.slant = .17f, fx.low = C(0xff7549);
      const char *loss = car ? "WRECKED" : orbit.fuel <= 0 ? "OUT OF FUEL" : "IMPACT";
      const char *hint = car ? "Dodge traffic. Close passes score more." : "Collect green fuel cells. Avoid the rocks.";
      std::string result = fmt(car ? "%d passed     %d points" : orbit.cells == 1 ? "%d cell     %d points" : "%d cells     %d points", car ? race.passed : orbit.cells, score);
      ink.text(FN_CAPS, 40, 306, 232, C(0xfff6c4), over ? record ? "NEW RECORD" : loss : "GET READY", 0, fx);
      ink.text(FN_BODY, 20, 306, 278, C(0xfff7de), over ? result : hint, 0);
    }
    ink.box(0, 498, 612, 48, 0, C(0x100b25));
    ink.box(0, 497, 612, 2, 0, C(0x7ce8ed));
    auto key = [&](float x, const char *k, const char *label) {
      x += ink.keys(x, 521, k, 15) + 10;
      ink.text(FN_BODY, 18, x, 521, C(0xfffbe3), label);
    };
    if (over) {
      if (hero.cash > 0) key(26, "E", "Play again   $1");
      else ink.text(FN_BODY, 18, 26, 521, C(0xffae77), "Out of coins");
    } else {
      key(26, "A D", "Steer");
      key(204, "E", car ? "Hold to boost" : "Hold for outer orbit");
    }
    key(474, "F", "Leave");
    for (int y = 2; y < 546; y += 3) ink.box(0, y, 612, 1, 0, C(0x090721, .11f));
  }
};
static HighScore highScore;
static bool atCabinet() { return highScore.on; }
