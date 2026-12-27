// ---- Engine 86 beside Dundas Street: whoever touches it hears the bell, and a shell wakes it up ----
struct Old86 {
  bool rung = false;
  double woke = -1e9;  // when something last blew up on it
  float puff = 0, toll = 0;
  void step(float dt) {
    if (!Waters::here() || fabsf(hero.p.x - 2338) > 320 || fabsf(hero.p.z + 903.3f) > 320) return;
    const mat4 X = Waters::engine();
    const auto off = [&](vec3 p) {  // metres from its sides
      const vec3 d = p - vec3{X.m[12], X.m[13], X.m[14]};
      return std::max(fabsf(dot(d, xdir(X, {1, 0, 0}))) - 8.6f, fabsf(dot(d, xdir(X, {0, 0, 1}))) - 1.45f);
    };
    for (auto &e : gEvents.last)
      if (e.type == EV_EXPLODE && off(e.p) < 2.5f && fabsf(e.p.y - X.m[13]) < 7) {
        if (gTime - woke > 12) gDash.hint("Engine 86, 1910. A hundred tons of iron. It felt that, and it is not amused.", 4);
        woke = gTime, puff = toll = 0;
        fx.sparks(e.p, vec3{0, 4, 0}, 30);
      }
    if (const float t = (float)(gTime - woke); t < 9) {  // rust and old soot out of the stack, steam nobody knew was still in there, and the bell swings itself out
      if ((puff -= dt) < 0) {
        puff = .09f + .04f * t;
        fx.smoke(xform(X, {6.6f, 4.5f, 0}), {0, 4.5f - .3f * t, 0}, 1.1f, .85f, 3);
        for (float s : {-1.f, 1.f}) fx.smoke(xform(X, {5.5f, .8f, s * 1.5f}), xdir(X, {.3f, .1f, s}) * (4 - .4f * t), .7f, 0, 1.3f);
        if (fmodf(t, .8f) < puff) snd.at(SX_HISS, xform(X, {5.5f, 1, 0}), .9f * (1 - t / 9), .7f);
      }
      if ((toll -= dt) < 0) {
        toll = .75f + .05f * t;
        for (float p : {.5f, .502f}) snd.at(SX_BELL, xform(X, {3.4f, 3.6f, 0}), 1.f * (1 - t / 10), p);
      }
    }
    const float by = off(hero.p);
    if (by > 2.5f) rung = false;
    if (by > .45f || rung) return;
    stamps.earn(Stamps::BELL);
    rung = true;
    for (float p : {.5f, .502f}) snd.at(SX_BELL, xform(X, {3.4f, 3.6f, 0}), .9f, p);
    gDash.hint("Engine 86, 1910. It once took four days to go one mile. Still beat the bus.", 4);
  }
};
static Old86 old86;
