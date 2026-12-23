// ---- Engine 86 beside Dundas Street: whoever touches it hears the bell ----
struct Old86 {
  bool rung = false;
  void step() {
    if (!Waters::here() || fabsf(hero.p.x - 2338) > 40 || fabsf(hero.p.z + 903.3f) > 40) return;
    const mat4 X = Waters::engine();
    const vec3 d = hero.p - vec3{X.m[12], X.m[13], X.m[14]};
    const float a = fabsf(dot(d, xdir(X, {1, 0, 0}))) - 8.6f, b = fabsf(dot(d, xdir(X, {0, 0, 1}))) - 1.45f, off = std::max(a, b);
    if (off > 2.5f) rung = false;
    if (off > .45f || rung) return;
    rung = true;
    for (float p : {.5f, .502f}) snd.at(SX_BELL, xform(X, {3.4f, 3.6f, 0}), .9f, p);
    gDash.hint("Engine 86, 1910. It once took four days to go one mile. Still beat the bus.", 4);
  }
};
static Old86 old86;
