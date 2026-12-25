// ============================================================================
//  A DOG OFF THE LEASH
//     For stories. Unlike the dogs of people out for a walk (street_life.h) it
//     goes where it wants: it walks along its nose and turns in a bow, trots
//     and gallops, sits, sniffs, looks at him and barks. Its feet stay where
//     they are put. Nothing ever hits it: it gets out of the way.
// ============================================================================
struct Stray {
  bool on = false;
  vec3 p, to;
  float yaw = 0, v = 0, pace = 0;  // pace: how fast it wants to go to `to`, 0: stays
  float ph = 0, gait = 0;          // of a cycle, 0..1; 0 walks, 1 trots, 2 gallops
  float brake = 2.2f;
  float sit = 0, sniff = 0, happy = 0, jaw = 0, tilt = 0;
  bool wantSit = false, wantSniff = false;
  float happyTo = 0;
  float headYaw = 0, headUp = 0, wagT = 0, lost = 0, stuck = 0;
  vec3 look;       // what it looks at
  bool eyes = false;
  int tick = 0;
  static constexpr float SIZE = .92f;  // about 50 cm at the shoulder

  void put(vec3 at, float y) {
    *this = Stray();
    on = true, p = to = onLand(at), yaw = y;
  }
  void go(vec3 q, float v_, bool on_ = false) { to = q, pace = v_, wantSit = wantSniff = false, brake = on_ ? 30 : 2.2f; }  // on_: only a point on its way, it does not slow down for it
  void stay(bool sits) { to = p, pace = 0, wantSit = sits; }
  bool there(float r = .8f) const { return len(flat(to - p)) < r; }
  void bark(float vol = 1) { jaw = 1, noiseAt(SX_BARK, p + vec3{0, .5f, 0}, vol, 1.12f); }
  static float stride(float g) { return g < 1 ? lerp(.74f, 1.0f, g) : lerp(1.0f, 1.9f, g - 1); }  // metres a cycle

  void step(float dt) {
    if (!on) return;
    tick++;
    vec3 w = flat(to - p);
    float d = len(w), want = pace > 0 && d > .35f ? std::min(pace, d * brake + .3f) : 0;
    for (auto &c : cars.v)
      if (c.on && c.mode == VM_SIM && len2(c.p - p) < 144) {  // out of the way of cars
        const vec3 l = c.local(p + vec3{0, .5f, 0});
        const float s = c.speed();
        if (fabsf(l.z) < c.s().half.z + 1.f && l.x * sgn(s) > 0 && fabsf(l.x) < c.s().half.x + 1 + fabsf(s) * .9f && fabsf(s) > 1.5f) w = c.right() * (l.z >= 0 ? 1.f : -1.f), want = 6, d = 9;
      }
    if (want > 0 && sit > .15f) want = 0;  // gets up first
    sit = damp(sit, wantSit && v < .15f ? 1.f : 0.f, 5, dt);
    sniff = damp(sniff, wantSniff && sit < .2f ? 1.f : 0.f, 4, dt);
    happy = damp(happy, happyTo, 3, dt), jaw = std::max(0.f, jaw - dt * 4.5f);
    const float off = d > .35f ? wrapPi(atan2f(w.z, w.x) - yaw) : 0;
    float spin = 0;
    if (want > 0) {
      spin = clampf(off * 4, -1, 1) * lerp(2.6f, 3.4f, sat(v / 3));
      want *= std::max(.22f, cosf(clampf(off, -1.5f, 1.5f)));  // slows down to come round
    }
    yaw = wrapPi(yaw + spin * dt);
    v = damp(v, want, want > v ? 3.5f : 6, dt);
    if (v < .03f && want <= 0) v = 0;
    if (v > 0) {
      const vec3 was = p;
      vec3 n;
      p += yawDir(yaw) * (v * dt);
      W.collide(p, .2f, .25f, .6f, n);
      const float y = W.ground(p.x, p.z, p.y + .4f).y;
      p.y = damp(p.y, y, 16, dt);
      if (want > .3f && len(flat(p - was)) < v * dt * .35f) {
        if ((stuck += dt) > .5f) p += vec3{-yawDir(yaw).z, 0, yawDir(yaw).x} * ((tick / 240 & 1 ? 1.f : -1.f) * dt * 1.4f);
      } else
        stuck = std::max(0.f, stuck - dt * .5f);
      lost = stuck > 4 ? lost + dt : 0;
    }
    gait = damp(gait, v < 1.1f ? 0.f : v < 3.6f ? 1.f : 2.f, 5, dt);
    const float move = std::max(v, fabsf(spin) * .22f);  // on the spot it steps round
    ph = fmodf(ph + move * dt / (stride(gait) * SIZE), 1.f);
    float hy = 0, hu = 0;
    if (eyes && sniff < .5f) {
      const vec3 e = look - (p + yawDir(yaw) * .4f + vec3{0, .6f, 0});
      const float a = wrapPi(atan2f(e.z, e.x) - yaw);
      if (fabsf(a) < 2.2f) hy = clampf(a, -1.25f, 1.25f), hu = clampf(atan2f(e.y, len(flat(e))), -.5f, .7f);
    }
    headYaw = damp(headYaw, hy, 6, dt), headUp = damp(headUp, hu, 6, dt);
    wagT += dt * lerp(5.f, 17.f, happy);
  }

  void draw(MB &b, const View &view) const {
    if (!on || len(p - view.eye) > 160) return;
    const bool fine = len(p - view.eye) < 25;
    const int seg = fine ? 18 : 7;
    const vec3 F = yawDir(yaw);
    const float ya = W.ground(p.x + F.x * .25f, p.z + F.z * .25f, p.y + .35f).y, yb = W.ground(p.x - F.x * .25f, p.z - F.z * .25f, p.y + .35f).y,
                pitch = fabsf(ya - yb) < .35f ? atan2f(ya - yb, .5f) : 0;
    const mat4 X = mAt(p, yaw) * mQuat(qaxis({0, 0, 1}, pitch));
    b.X = X;
    for (int k = 0; k < 12; k++) b.X.m[k] *= SIZE;
    const mat4 X0 = b.X;
    const vec3 brown = rgb(0x5a3a24), dark = rgb(0x2e1e16), white = rgb(0xd9d2c4), nose = rgb(0x141210);
    const auto col = [&](vec3 c) { return S(c, M_CLOTH, .92f); };
    const float s = smooth(0, 1, sit), tw = ph * TAU, g1 = sat(gait), g2 = sat(gait - 1), mv = sat(v / .5f);
    const float bob = mv * (lerp(.006f, .012f, g1) * sinf(tw * 2) * (1 - g2) + g2 * .035f * sinf(tw)), rock = mv * g2 * .10f * cosf(tw), low = sniff * .03f;
    // the spine: from the hips to the withers
    const vec3 hip{lerp(-.25f, -.15f, s), lerp(.47f, .165f, s) + bob - rock * .22f, 0}, top{lerp(.21f, .165f, s), lerp(.475f, .475f, s) + bob + rock * .22f - low, 0};
    const vec3 along = norm(top - hip), up{-along.y, along.x, 0};
    const auto at = [&](float t, float h) { return hip + (top - hip) * t + up * h; };
    const auto ring = [&](float t, float h, float r, float w, vec3 c) { return Ring{at(t, h), up * r, vec3{0, 0, w}, c, M_CLOTH, .92f}; };
    const Ring body[] = {ring(-.24f, .035f, .025f, .03f, brown), ring(-.17f, .02f, .080f, .070f, brown), ring(0, .005f, .108f, .092f, brown), ring(.22f, .010f, .100f, .090f, brown), ring(.42f, .004f, .104f, .092f, brown),
                         ring(.60f, -.012f, .121f, .100f, brown), ring(.70f, -.016f, .127f, .102f, lerp(brown, white, .45f)), ring(.80f, -.018f, .130f, .102f, white), ring(.98f, -.012f, .122f, .094f, white), ring(1.12f, .010f, .090f, .070f, white), ring(1.2f, .02f, .03f, .03f, white)};
    b.loft(body, 11, seg);
    b.st = col(white);  // the belly
    b.ball(at(.40f, -.036f), along * 0.f + vec3{.20f, .078f, .078f}, seg, 6);
    // neck and head
    const vec3 root = at(1.0f, .055f);
    const float down = smooth(0, 1, sniff), hy = headYaw * .75f, nk = lerp(.86f, -.62f, down) + rock * 1.2f - .10f * g1 * (1 - down);  // how steep the neck stands
    const vec3 nd = norm(vec3{cosf(nk) * cosf(headYaw * .3f), sinf(nk), cosf(nk) * sinf(headYaw * .3f)});
    const vec3 skull = root + nd * lerp(.205f, .27f, down) + vec3{0, .012f * sinf(tw * 2) * mv, 0};
    const vec3 side_ = norm(cross(nd, vec3{0, 1, 0}) + vec3{0, 0, .001f}), nu = norm(cross(side_, nd));
    const auto collar = [&](float t, float r, vec3 c) { return Ring{lerp(root, skull, t), nu * r, side_ * (r * .88f), c, M_CLOTH, .92f}; };
    const Ring neck[] = {collar(-.30f, .085f, white), collar(0, .092f, white), collar(.45f, .074f, white), collar(.8f, .068f, brown), collar(1.05f, .05f, brown)};
    b.loft(neck, 5, seg);
    b.st = S(0x2456a0, M_CLOTH, .6f);
    b.cyl(lerp(root, skull, .50f), lerp(root, skull, .62f), .079f, .077f, seg, false);
    if (fine) b.st = S(0xd8b860, M_METAL, .3f, 0, .8f), b.ball(lerp(root, skull, .52f) - nu * .088f, {.014f, .016f, .005f}, 8, 5);
    b.X = X0 * mTrans(skull) * mQuat(qaxis({0, 1, 0}, -hy)) * mQuat(qaxis({0, 0, 1}, headUp * .7f - down * .95f - pitch * .5f)) * mQuat(qaxis({1, 0, 0}, tilt));
    const auto R_ = [&](float x, float y, float h, float w, vec3 c) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, c, M_CLOTH, .9f}; };
    const Ring head[] = {R_(-.085f, .005f, .02f, .02f, brown), R_(-.065f, .01f, .055f, .052f, brown), R_(-.01f, .02f, .073f, .068f, brown), R_(.045f, .016f, .064f, .060f, brown), R_(.080f, .000f, .046f, .043f, white),
                         R_(.125f, -.010f, .034f, .034f, white), R_(.165f, -.013f, .028f, .029f, white), R_(.182f, -.012f, .012f, .014f, white)};
    b.loft(head, 8, seg);
    const float open = std::max(jaw > .5f ? 1.f : jaw * 2, .30f * sat(happy * 1.6f - .5f) * (1 - down));
    {  // the lower jaw
      const mat4 Y = b.X;
      b.X = Y * mTrans({.055f, -.034f, 0}) * mQuat(qaxis({0, 0, 1}, -.08f - open * .42f));
      const Ring j[] = {R_(-.02f, .004f, .012f, .030f, white), R_(.04f, .002f, .013f, .027f, white), R_(.095f, .004f, .010f, .021f, white), R_(.108f, .006f, .004f, .010f, white)};
      b.loft(j, 4, seg);
      if (fine && open > .1f) b.st = S(0xb8505a, M_PLAIN, .4f), b.ball({.066f, .014f, 0}, {.046f, .006f, .017f}, 8, 5);
      b.X = Y;
    }
    b.st = S(nose, M_PLAIN, .28f);
    b.ball({.180f, .002f, 0}, {.013f, .013f, .017f}, fine ? 9 : 5, 6);
    if (fine) {
      b.st = col(white), b.ball({.020f, .083f, 0}, {.040f, .008f, .013f}, 8, 5);  // the blaze
      for (float z : {-1.f, 1.f}) {
        b.st = S(0x20140c, M_PLAIN, .12f), b.ball({.066f, .034f, z * .043f}, {.011f, .012f, .009f}, 8, 6);
      }
    }
    for (float z : {-1.f, 1.f}) {  // ears that hang, and fly a little when it runs
      const float fly = g2 * .35f + mv * .08f * sinf(tw * 2) + jaw * .15f;
      const vec3 r{-.018f, .066f, z * .050f}, m = r + vec3{.012f, -.022f + fly * .03f, z * (.034f + fly * .03f)}, e = m + vec3{.018f - fly * .05f, -.078f + fly * .06f, z * (.008f + fly * .05f)};
      const Ring ear[] = {{r, {.026f, 0, 0}, {0, .010f, z * .004f}, dark, M_CLOTH, .92f}, {m, {.036f, 0, 0}, {0, .003f, z * .009f}, dark, M_CLOTH, .92f}, {lerp(m, e, .6f), {.034f, 0, 0}, {0, .002f, z * .007f}, dark, M_CLOTH, .92f}, {e, {.014f, 0, 0}, {0, .001f, z * .004f}, dark, M_CLOTH, .92f}};
      b.loft(ear, 4, fine ? 8 : 5);
    }
    b.X = X0;
    // legs. Where each is in its round: a walk puts them down one after the other, a trot in pairs across, a gallop fore and hind
    static const float WALK[] = {.25f, .75f, 0, .5f}, TROT[] = {.5f, 1, 0, .5f}, RUN[] = {.55f, .68f, 0, .12f};  // left fore, right fore, left hind, right hind
    const float duty = gait < 1 ? lerp(.64f, .50f, g1) : lerp(.50f, .34f, g2), L = stride(gait);
    for (int q = 0; q < 4; q++) {
      const bool fore = q < 2;
      const float z = q & 1 ? 1.f : -1.f;
      const float off = gait < 1 ? lerp(WALK[q], TROT[q], g1) : lerp(TROT[q], RUN[q], g2);
      const float u = fmodf(ph + off + 1, 1.f), reach = duty * L * .5f;
      float fx, fy = 0, fold = 0;
      if (u < duty)
        fx = lerp(reach, -reach, u / duty);  // on the ground, as fast to the back as the body goes on
      else {
        const float k = (u - duty) / (1 - duty);
        fx = lerp(-reach, reach, smooth(0, 1, k)), fy = sinf(k * PI) * lerp(.055f, .11f, sat(gait * .5f)), fold = sinf(k * PI);
      }
      const float m = std::max(mv, 0.f);
      fx *= m, fy *= m, fold *= m;
      if (fore) {
        const vec3 a = at(.93f, -.045f) + vec3{0, 0, z * .062f};
        const vec3 paw{top.x + .012f + fx, .022f + fy, z * .058f}, wrist = paw + vec3{-.012f - fold * .045f, .085f - fold * .01f, 0};
        vec3 w = wrist;
        const vec3 el = ik2(a, w, .165f, .165f, {-1, .1f, 0});
        const vec3 pw = paw + (w - wrist);
        const Ring leg[] = {{a + vec3{0, .05f, z * -.012f}, {.058f, 0, 0}, {0, 0, .038f}, white, M_CLOTH, .92f}, {lerp(a, el, .55f), {.046f, 0, 0}, {0, 0, .034f}, white, M_CLOTH, .92f}, {el, {.030f, 0, 0}, {0, 0, .026f}, white, M_CLOTH, .92f},
                            {lerp(el, w, .5f), {.023f, 0, 0}, {0, 0, .021f}, white, M_CLOTH, .92f}, {w, {.019f, 0, 0}, {0, 0, .019f}, white, M_CLOTH, .92f}, {pw + vec3{-.004f, .012f, 0}, {.018f, 0, 0}, {0, 0, .019f}, white, M_CLOTH, .92f}};
        b.loft(leg, 6, fine ? 9 : 5);
        b.st = col(white), b.ball(pw + vec3{.012f, -.004f, 0}, {.034f, .018f, .024f}, fine ? 9 : 5, 5);
      } else {
        const vec3 a = hip + vec3{.0f, .0f, z * lerp(.058f, .075f, s)};
        const vec3 stand{-.285f + fx, .022f + fy, z * .062f}, sat_{.035f, .020f, z * .125f}, paw = lerp(stand, sat_, s);
        const vec3 hock = lerp(paw + vec3{-.055f - fold * .04f, .125f + fold * .02f, 0}, vec3{-.115f, .035f, z * .115f}, s);
        vec3 h = hock;
        const vec3 knee = lerp(ik2(a, h, .185f, .185f, {1, .15f, 0}), vec3{.045f, .185f, z * .125f}, s);
        const vec3 pw = lerp(paw + (h - hock), paw, s), hk = lerp(h, hock, s);
        const float fat = lerp(1.f, 1.12f, s);
        const vec3 td = norm(knee - a), tn = norm(vec3{-td.y, td.x, 0} + vec3{1e-4f, 0, 0});
        const Ring thigh[] = {{a - td * .05f, tn * (.070f * fat), {0, 0, .034f}, brown, M_CLOTH, .92f}, {a + td * .03f, tn * (.088f * fat), {0, 0, .046f}, brown, M_CLOTH, .92f}, {lerp(a, knee, .6f), tn * (.066f * fat), {0, 0, .042f}, brown, M_CLOTH, .92f}, {knee + td * .012f, tn * .034f, {0, 0, .028f}, brown, M_CLOTH, .92f}};
        b.loft(thigh, 4, fine ? 10 : 6);
        b.st = col(brown);
        b.cyl(knee, hk, .036f, .020f, fine ? 9 : 5, false), b.ball(knee, {.037f, .037f, .030f}, fine ? 9 : 5, 5);
        b.st = col(white);
        b.ball(hk, {.021f, .021f, .019f}, fine ? 8 : 5, 5), b.cyl(hk, pw + vec3{-.004f, .006f, 0}, .019f, .017f, fine ? 8 : 5, false);
        b.ball(pw + vec3{.012f, -.004f, 0}, {.034f, .018f, .024f}, fine ? 9 : 5, 5);
      }
    }
    // the tail: up when it is glad, in the air behind it when it runs
    const float lift = lerp(-.55f, .95f, happy) * (1 - s) + s * lerp(-.25f, .35f, happy), wag = (.05f + .45f * happy) * sinf(wagT);
    vec3 q0 = at(-.17f, .06f);
    float r0 = .026f;
    for (int k = 0; k < 4; k++) {
      const float a = lift + k * .20f * (happy > .4f ? 1.f : -.05f), y = wag * (k + 1) * .45f;
      const vec3 d{-cosf(a) * cosf(y), sinf(a), sinf(y) * cosf(a)};
      const vec3 q1 = q0 + d * .072f;
      vec3 e = q1;
      e.y = std::max(e.y, .03f);
      const float r1 = k == 3 ? .008f : .026f - k * .003f;
      b.st = col(k < 2 ? brown : white);
      b.cyl(q0, e, r0, r1, fine ? 8 : 5, k == 3);
      if (fine && k < 3) b.ball(e, {r1, r1, r1}, 8, 5);
      q0 = e, r0 = r1;
    }
    b.X = mat4();
  }
};
