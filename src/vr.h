// ============================================================================
//  THROUGH A HEADSET
//     Where the head of the player hangs in the city, and what he sees there.
//     Two ways: through his own eyes (at the wheel, on foot, if he likes on
//     two wheels), or a large screen before him with the game as it is
//     without a headset. The second is for every camera that is not his head:
//     films, replays, crashes, the title. Nothing ever turns or tilts the view
//     but his head, the car he sits in and turns in steps.
//     Places called local count from where he looked when he last set the
//     middle: x ahead, y up, z to the right, in metres.
// ============================================================================
#ifndef PORTED
struct Headset {  // on a Mac no program of a headset speaks OpenXR
  struct Eye {
    vec3 p;
    quat q;
    float l = -1, r = 1, d = -1, u = 1;
  } eye[2];
  int w = 1, h = 1, fullW = 1, fullH = 1, maskN[2] = {};
  GLuint mask[2] = {};
  static const int SW = 1920, SH = 1080;
  float period = 1 / 90.f;
  bool moved = false, fake = false, linear = false;
  std::string why, name;
  bool open() const { return false; }
  bool running() const { return false; }
  bool start(double) { return false; }
  void close() {}
  void rest() {}
  bool wait() { return false; }
  GLuint take(int) { return 0; }
  GLuint picture(int) const { return 0; }
  GLuint at(int) const { return 0; }
  void show(bool, bool, vec3, quat, vec2, bool) {}
};
#endif
struct Visor {
  enum Kind { SCREEN, SEAT, FOOT, RIDE } kind = SCREEN;
  Headset set;
  Pane pane;
  bool live = false;  // this picture goes to the headset
  bool eyes = false;  // and through his own eyes
  // the middle, as the headset counts
  vec3 zeroP;
  float zeroYaw = 0;
  // the head, local
  vec3 headP;
  quat headQ;
  float headYaw = 0, headUp = 0;
  float turn = 0;  // which way local ahead points in the city, on foot and on two wheels
  float push = 0, cool = 0, tall = 1.64f, footY = 0, carYaw = 0, dark = 0, narrow = 0;
  bool again = false;  // the middle is to be set with the next picture
  // the sheet, local
  vec3 sheetP;
  quat sheetQ;
  vec2 sheetS;
  float sheetYaw = 0;
  bool menu = false;
  int shown_ = 0;
  bool tried = false, eyes_ = false;  // eyes_: as it was in the picture before

  static quat about(float yaw) { return qaxis({0, 1, 0}, -yaw); }  // x ahead becomes yawDir(yaw)

  // Before every picture of the window. True while a headset wants pictures.
  bool begin(double now) {
    const bool eyes_was = eyes;
    live = eyes = false, eyes_ = eyes_was;
    if (!views.vr) return set.rest(), kind = SCREEN, tried = false;
    if (!set.open()) {
      share = 1;
      const bool guard = !tried;
      tried = true, shown_ = 0;
      if (guard) views.busy = 1, views.save();
      if (!set.start(now)) {
        if (guard) views.busy = 0, views.save();
        return kind = SCREEN, false;
      }
    }
    live = set.wait();
    if (++shown_ == 300 && views.busy) views.busy = 0, views.save();
    if (live) where(), soften();
    else kind = SCREEN;  // the window has its own camera
    return live;
  }
  // The renderer follows the card down to a bit over half the points each way. A card that is still late then draws a smaller corner of the picture, down to a quarter of all points before that.
  float share = 1, late = 0, ease = 0;
  void soften() {
    if (set.fake) return;
    late = eyes_ && !R.dozing && R.scale < R.least + .02f && R.gpuMs > set.period * 900 ? late + set.period : std::max(0.f, late - .3f * set.period);
    if (late > 1.5f && share > .51f) share = std::max(.5f, share * .87f), late = 0;
    ease = eyes_ && share < 1 && R.scale > .92f ? ease + set.period : 0;
    if (ease > 8) share = std::min(1.f, share / .87f), ease = 0;
    set.w = (int)(set.fullW * share) & ~1, set.h = (int)(set.fullH * share) & ~1;
  }
  void leave() {
    if (views.busy) views.busy = 0, views.save();
    set.close();
  }
  void recentre() { again = true; }
  void where() {
    const vec3 p = (set.eye[0].p + set.eye[1].p) * .5f;
    const quat q = qlerp(set.eye[0].q, set.eye[1].q, .5f);
    if (again || set.moved) {
      const vec3 f = qrot(q, {1, 0, 0});
      zeroP = p, zeroYaw = atan2f(f.z, f.x), again = set.moved = false, sheetYaw = 0;
    }
    headP = local(p), headQ = qmul(about(-zeroYaw), q);
    const vec3 f = qrot(headQ, {1, 0, 0});
    if (fabsf(f.y) < .98f) headYaw = atan2f(f.z, f.x);
    headUp = asinf(clampf(f.y, -1, 1));
  }
  vec3 local(vec3 p) const { return qrot(about(-zeroYaw), p - zeroP); }

  // Which way he sees this moment. filmed: some other camera has the picture.
  Kind fits(const Snap &s, bool filmed) const {
    if (filmed || hero.dead || hero.busted) return SCREEN;
    if (s.mode == PM_CAR && s.veh >= 0 && s.veh_[s.veh].kind >= 0) {
      const VehS &c = s.veh_[s.veh];
      if (VEH[c.kind].cls != VC_CAR || noCabin(c.kind) || armoured(c.kind) || flies(c.kind)) return SCREEN;
      return qrot(c.q, {0, 1, 0}).y > (kind == SEAT ? .30f : .60f) ? SEAT : SCREEN;  // a car that rolls over is watched from outside
    }
    if (s.mode == PM_FOOT) return views.foot && !player.peers() ? FOOT : SCREEN;
    if (s.mode == PM_ENTER) return kind == FOOT ? FOOT : SCREEN;
    if (s.mode == PM_BOARD || (s.mode == PM_BIKE && s.veh >= 0)) return views.ride ? RIDE : SCREEN;
    return SCREEN;
  }
  // Mouse and right stick: they turn him, and never tilt anything. Before the ticks, so that he walks and shoots where he looks.
  void steer(const Input &in, float gain, float dt) {
    if (kind != FOOT && kind != RIDE) return;
    push += in.mx * gain * .0032f, cool -= dt;
    if (views.turn == 2) turn = wrapPi(turn + push), push = 0;
    else {
      if (fabsf(push) > .20f && cool <= 0) turn = wrapPi(turn + sgn(push) * (views.turn ? PI / 4 : PI / 6)), push = 0, cool = .28f;
      push *= expf(-4 * dt);
    }
    if (kind == FOOT) mcam.yaw = wrapPi(turn + headYaw), mcam.pitch = clampf(-headUp, -1.4f, 1.25f), mcam.freeT = 1;
  }
  // Fills v and R.lenses. False: the large screen.
  bool place(const Snap &s, View &v, bool filmed, bool menu_, float dt) {
    const Kind was = kind;
    kind = fits(s, filmed);
    const VehS *c = (kind == SEAT || (kind == RIDE && s.mode == PM_BIKE)) ? &s.veh_[s.veh] : nullptr;
    if (kind == SEAT && mcam.headIn != c->kind) kind = SCREEN;
    if (kind != was) {
      dark = 1, push = 0;
      if (kind == FOOT || kind == RIDE) turn = wrapPi((kind == FOOT ? mcam.yaw : s.heading) - headYaw), footY = s.pos.y;
    }
    dark = std::max(0.f, dark - dt / .35f);
    const float sp = len(flat(s.vel));
    narrow = damp(narrow, views.narrow && (kind == FOOT || kind == RIDE) ? .88f * smooth(2.5f, 7, sp) : 0.f, 4, dt);
    vec3 base;
    quat B;
    if (kind == SEAT) {
      base = c->p + qrot(c->q, mcam.headAt + seatPush(*c));
      const vec3 f = qrot(c->q, {1, 0, 0});
      if (fabsf(f.y) < .95f) carYaw = atan2f(f.z, f.x);
      B = views.steady ? about(carYaw) : c->q;
      if (player.lookBack) B = qmul(B, about(PI));
    } else if (kind == FOOT) {
      const bool low = s.mode == PM_FOOT && s.sk.j[J_HEAD].y - s.pos.y < 1.30f;
      tall = damp(tall, low ? 1.05f : 1.64f, 6, dt);  // not the joint of his head itself: that nods with every step
      footY = fabsf(s.pos.y - footY) > 1.2f ? s.pos.y : damp(footY, s.pos.y, 12, dt);
      base = vec3{s.pos.x, footY + tall, s.pos.z}, B = about(turn);
    } else if (kind == RIDE) {
      const float to = (sp > 1.5f ? atan2f(s.vel.z, s.vel.x) : s.heading) + (s.mode == PM_BOARD && sk8.back ? PI : 0), off = wrapPi(to - turn), step = views.turn ? PI / 4 : PI / 6;
      if (views.turn == 2) turn = lerpAng(turn, to, 1 - expf(-2.5f * dt));
      else if (fabsf(off) > step * .75f && cool <= 0) turn = wrapPi(turn + sgn(off) * step), cool = .35f;
      cool -= dt;
      B = about(turn);
      base = c ? c->p + qrot(about(s.heading), {VEH[c->kind].seat.x + .12f, 0, 0}) + vec3{0, VEH[c->kind].seat.y + .76f, 0} : s.pos + vec3{0, 1.52f, 0};
    }
    sheet(menu_, dt);
    if (kind == SCREEN) return eyes = false;
    const vec3 off{views.ahead * .01f, views.up * .01f, 0};
    R.lenses.assign(2, Facet());
    float reach = 0;
    vec3 mid;
    const vec3 ahead = qrot(B, qrot(headQ, {1, 0, 0}));
    for (int i = 0; i < 2; i++) {
      const Headset::Eye &e = set.eye[i];
      Facet &q = R.lenses[i];
      const quat o = qmul(B, qmul(about(-zeroYaw), e.q));
      q.eye = base + qrot(B, off + local(e.p)), q.fwd = qrot(o, {1, 0, 0}), q.up = qrot(o, {0, 1, 0}), q.right = qrot(o, {0, 0, 1});
      q.l = e.l, q.r = e.r, q.d = e.d, q.u = e.u, q.w = set.w, q.h = set.h, q.mask = set.mask[i], q.maskN = set.maskN[i];
      mid += q.eye * .5f;
      for (int k = 0; k < 4; k++) reach = std::max(reach, acosf(clampf(dot(norm(q.fwd + q.right * (k & 1 ? q.r : q.l) + q.up * (k & 2 ? q.u : q.d)), ahead), -1, 1)));
    }
    gWide = tanf(std::min(reach + .03f, 1.5f));
    float fade = 1 - smooth(0, 1, dark);
    if (s.mode == PM_ENTER) fade *= .25f;
    if (kind == FOOT && len(mid - base) > .12f && !W.clear(base, mid)) fade *= .08f;  // his real head has gone through a wall
    v = View();
    v.eye = mid, v.at = mid + ahead * 6.f, v.up = qrot(B, qrot(headQ, {0, 1, 0})), v.fov = 1.05f, v.fade = fade, v.keep = s.pos;
    player.camEye = mid;
    if (!player.lookBack) player.camLook = ahead;
    if (kind == SEAT) sim.seat = sim.glass = true, sim.scope = false;
    else sim.seat = sim.glass = sim.scope = false;
    // the sheet as a window through which the head sees the city
    const quat o = qmul(B, sheetQ);
    const vec3 at = base + qrot(B, off + sheetP) - mid;
    Facet q;
    q.eye = mid, q.fwd = qrot(o, {1, 0, 0}), q.up = qrot(o, {0, 1, 0}), q.right = qrot(o, {0, 0, 1});
    const float d = std::max(.1f, dot(at, q.fwd)), x = dot(at, q.right), y = dot(at, q.up);
    q.l = (x - sheetS.x / 2) / d, q.r = (x + sheetS.x / 2) / d, q.d = (y - sheetS.y / 2) / d, q.u = (y + sheetS.y / 2) / d;
    gSheet.VP = q.P(R.nearZ, R.farZ) * q.V();
    return eyes = true;
  }
  // Where the writing hangs. At the wheel it stays with the car, on foot it comes along when he has turned away from it, and while he aims it stays before his eyes.
  void sheet(bool menu_, float dt) {
    static const float HALF[] = {.42f, .54f, .66f};
    if (menu_ && !menu) sheetYaw = kind == SCREEN ? 0 : headYaw;
    menu = menu_;
    float dist = kind == SCREEN ? 3.2f : menu ? 2.f : 1.6f, up = kind == SCREEN || menu ? 0 : -.04f, half = kind == SCREEN ? .62f : menu ? .58f : HALF[views.sheet];
    if (kind == SCREEN || (kind == SEAT && !menu)) sheetYaw = 0;
    else if (!menu) {
      const float off = wrapPi(headYaw - sheetYaw);
      if (fabsf(off) > .45f) sheetYaw = lerpAng(sheetYaw, headYaw - sgn(off) * .30f, 1 - expf(-5 * dt));
    }
    const bool aims = kind == FOOT && !menu && player.aimW > .3f;
    sheetQ = aims ? qmul(about(headYaw), qaxis({0, 0, 1}, headUp)) : about(sheetYaw);
    sheetP = (aims ? headP : vec3{0, 0, 0}) + qrot(sheetQ, {dist, aims ? 0 : up, 0});
    sheetS.x = 2 * dist * tanf(half), sheetS.y = sheetS.x * Headset::SH / Headset::SW;
  }
  // To the headset, and a copy into the window.
  void finish(int pw, int ph) {
    if (eyes) {
      const float a = .84f, b = std::min(1.f, a * set.w * ph / (std::max(1, pw) * (float)set.h)), sx = (float)set.w / set.fullW, sy = (float)set.h / set.fullH;
      pane.lay(set.picture(0), 0, 0, 0, pw, ph, false, {a * sx, b * sy}, {.5f * sx, .5f * sy}, set.linear);
    }
    pane.lay(set.picture(2), 0, 0, 0, pw, ph, eyes, {1, 1}, {.5f, .5f}, set.linear);
    set.show(eyes, true, zeroP + qrot(about(zeroYaw), sheetP), qmul(about(zeroYaw), sheetQ), sheetS, eyes);
  }
};
static Visor visor;
