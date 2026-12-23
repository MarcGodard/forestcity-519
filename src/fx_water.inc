  // ---- moving water at the places of water.h: strips that scroll in the shader, and a few drops and mist. Members of Fx; nothing here costs anything unless he is near ----
  static constexpr float RISE = 17.2f, REACH = 10.5f;  // the big jet: metres a second up and out
  static void bigJet(float &a, float &b) {             // which part of its flight has water in it, in seconds from the nozzle
    const float s = fmodf(gEnv.hour * 60, 15) / std::max(.01f, gEnv.rate);
    a = std::max(0.f, s - 5 / std::max(.01f, gEnv.rate));
    b = s;
  }
  // As jet(), for a big one: it holds together longer, and only its part from ta to tb is there.
  void arc(const View &v, vec3 f, vec3 p0, vec3 v0, float ta, float tb, float w0, float w1, float a, float seed, int seg, float age, vec3 c) {
    vec3 pa, sa;
    float ua = 0;
    for (int i = 0; i <= seg; i++) {
      const float t = lerp(ta, tb, (float)i / seg), u = t * age;
      const vec3 p = p0 + v0 * t + vec3{0, -4.9f * t * t, 0}, sd = norm(cross(v0 + vec3{0, -9.8f * t, 0}, p - v.eye)) * lerp(w0, w1, t / 3.7f);
      if (i) {
        const vec3 k[4] = {pa - sa, pa + sa, p + sd, p - sd};
        const float q[4][2] = {{-1, ua}, {1, ua}, {1, u}, {-1, u}}, d = dot((pa + p) * .5f - v.eye, f);
        if (d > .2f) quad(d, k, q, c, a, JET, seed, w0);
      }
      pa = p, sa = sd, ua = u;
    }
  }
  static vec3 smallJet(int i) { return {(i - 2.5f) * 1.15f, 7.2f + 1.5f * sinf(i * 2.1f + 1), 4.4f + 1.1f * cosf(i * 1.7f)}; }
  static vec3 nozzle(vec3 e, int i) { return e + vec3{(i < 3 ? i - 3 : i - 2) * .8f, -.3f, 0}; }
  void waterStreams(const Emitter &e, const View &v, vec3 f) {
    const float L = len(e.p - v.eye), T = gTime;
    if (e.kind == Waters::E_RINK) {
      if (gEnv.season != Env::WINTER || !gEnv.lamps() || L > 160) return;
      const float k = gEnv.night();
      for (float s : {-1.f, 1.f}) R.light(e.p + vec3{s * 4.5f, .3f, s * 4.5f}, vec3{1.f, .80f, .48f} * (2.0f * k), 15);
      return;
    }
    if (e.kind == Waters::E_JET) {
      if (!Waters::jets() || L > 240) return;
      const vec3 c = lerp(vec3{.90f, .95f, 1.f}, vec3{.86f, .70f, 1.f}, gEnv.night());
      const int hi = L < 70 ? 2 : 1;
      for (int i = 0; i < 6; i++) {
        const vec3 u = smallJet(i) + vec3{.05f * sinf(T * 5 + i), .12f * sinf(T * 4.3f + i * 2.f), 0};
        const float drop = e.p.y - .3f - waterY(e.p.x, e.p.z + 6), t1 = (u.y + sqrtf(u.y * u.y + 19.6f * std::max(.2f, std::min(6.f, drop)))) / 9.8f;
        arc(v, f, nozzle(e.p, i), u, 0, t1, .07f, .60f, .66f, i * .173f, 7 * hi, .42f, c);
      }
      float a, b;
      bigJet(a, b);
      const float t1 = 3.72f;
      b = std::min(b, t1);
      if (a < b)
        for (int i = 0; i < 5; i++) {
          const float s = (i - 2) * .5f;
          arc(v, f, e.p, {s * .32f + .10f * sinf(T * 2.1f + i), RISE - fabsf(s) * .55f - .2f * sinf(T * 3 + i * 1.3f), REACH - fabsf(s) * .7f}, a, b, .11f, 1.05f, i == 2 ? .85f : .55f, i * .211f, 13 * hi, .22f, c);
        }
      if (gEnv.lamps()) {
        const vec3 violet = vec3{.69f, .36f, .95f} * gEnv.night();
        R.light(e.p + vec3{0, .5f, 1.4f}, violet * 6.f, 16);
        if (a < b) R.light(e.p + vec3{0, 9, 9}, violet * 1.2f, 18);
      }
      return;
    }
    // the dam: sheets on the chutes, and what rushes off below them
    if (L > 210) return;
    const mat4 X = Waters::dam();
    static const float at[] = {Waters::FACE, Waters::FACE - 1.3f, Waters::FACE - 2.9f, Waters::FACE - 5.1f, Waters::FACE - 7.5f, Waters::TOE, -29.f, -34.f};
    const float S_ = Waters::SPAN, foot = waterY(e.p.x - 12, e.p.z) - Waters::CREST + .16f;
    const auto y = [&](int j) { return j < 5 ? Kit::chute(at[j]) + .13f : foot; };
    const auto &z = Waters::piers();
    for (int i = 0; i < 6; i++) {
      const float s0 = i ? z[i - 1] + .8f : -32.5f, s1 = i < 5 ? z[i] - .8f : S_;
      for (int k = 0; k < 3; k++)
        for (int j = 0; j < 7; j++) {
          vec3 p[4];
          float q[4][2];
          for (int c = 0; c < 4; c++) {
            const int J = j + (c == 1 || c == 2);
            const float s = lerp(s0, s1, (k + (c > 1)) / 3.f);
            p[c] = xform(X, {at[J], y(J), s});
            q[c][0] = s * 1.3f;
            q[c][1] = J < 6 ? .08f + J * .22f : 1.2f + (J - 5) * .55f;
          }
          const float d = dot((p[0] + p[2]) * .5f - v.eye, f);
          if (d < .2f) continue;
          quad(d, p, q, {.92f, .96f, .98f}, j < 5 ? .80f : .40f, SHEET, 0, .1f);
          if (j == 6) qs.back().v[1].c[3] = qs.back().v[2].c[3] = 0;
        }
    }
    if (L < 150)
      for (int i = 0; i < 90; i++) {  // foam that drifts off and thins out
        const float u = fmodf(T * .045f + i * .618034f, 1), s = -31.5f + 66 * fmodf(i * .754878f, 1) + sinf(T * .3f + i) * 1.2f, a = 1.6f + 2.4f * u, g = i * 2.4f + T * .05f;
        const vec3 c = xform(X, {Waters::TOE + .8f - 21 * u, foot - .04f + i * .0008f, s}), A = vec3{cosf(g), 0, sinf(g)} * a, B = vec3{-sinf(g), 0, cosf(g)} * (a * .55f), k[4] = {c - A - B, c + A - B, c + A + B, c - A + B};
        const float d = dot(c - v.eye, f);
        static const float q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
        if (d > .2f) quad(d, k, q, {.86f, .90f, .90f}, .62f * (1 - u) * smooth(0, .06f, u), MARK, i * 1.7f, 0);
      }
  }
  void waterSpray(const Emitter &e, vec3 at, float dt) {
    const vec3 water{.90f, .95f, 1.f};
    const float L = len(e.p - at);
    if (e.kind == Waters::E_JET && Waters::jets() && L < 130) {
      for (int i = rate(3, 150, dt); i > 0; i--) {  // torn off on the way down, or thrown up where it lands
        const int k = r.i(6);
        const vec3 u = smallJet(k);
        const float t = r.r(.7f, 1.7f);
        add(nozzle(e.p, k) + u * t - vec3{0, 4.9f * t * t, 0}, u + vec3{r.r(-.5f, .5f), -9.8f * t, r.r(-.5f, .5f)}, .8f, r.r(.010f, .022f), .012f, water, .6f, DROP, 9.8f);
      }
      float a, b;
      bigJet(a, b);
      if (a < std::min(b, 3.7f)) {
        b = std::min(b, 3.7f);
        for (int i = rate(1, 60, dt); i > 0; i--) {  // the veil that hangs from it
          const float t = r.r(std::max(a, .9f), std::max(b, .9f));
          if (t > b) continue;
          const vec3 p = e.p + vec3{r.r(-.6f, .6f), RISE * t - 4.9f * t * t, REACH * t};
          add(p, {r.r(-.4f, .4f), (RISE - 9.8f * t) * .25f - 1.5f, REACH * .35f}, r.r(1.2f, 2.2f), .5f, 2.2f, water, .11f, VAPOUR, 1.6f, .5f);
        }
        if (b > 3.5f)
          for (int i = rate(15, 90, dt); i > 0; i--) {
            const vec3 p = e.p + vec3{r.r(-1.5f, 1.5f), 0, REACH * 3.75f + r.r(-1.8f, 1.8f)};
            add({p.x, waterY(p.x, p.z) + .05f, p.z}, {r.r(-1.2f, 1.2f), r.r(1.2f, 4.2f), r.r(-.5f, 2)}, .8f, r.r(.012f, .026f), .012f, water, .7f, DROP, 9.8f);
          }
      }
    }
    if (e.kind == Waters::E_DAM && L < 150) {
      const mat4 X = Waters::dam();
      for (int i = rate(3, 34, dt); i > 0; i--) {
        const vec3 p = xform(X, {Waters::TOE - r.r(-1, 3), 0, r.r(-Waters::SPAN, Waters::SPAN)});
        add({p.x, waterY(p.x, p.z) + .3f, p.z}, xdir(X, {-r.r(.6f, 2), r.r(.3f, 1.3f), r.r(-.3f, .3f)}), r.r(1.4f, 2.8f), .7f, r.r(1.8f, 3), water, .12f, VAPOUR, .1f, .6f);
      }
      for (int i = rate(1, 130, dt); i > 0; i--) {
        const vec3 p = xform(X, {Waters::TOE + r.r(-1.5f, .8f), 0, r.r(-Waters::SPAN, Waters::SPAN)});
        add({p.x, waterY(p.x, p.z) + .2f, p.z}, xdir(X, {-r.r(1, 4), r.r(1, 3.4f), r.r(-1, 1)}), .7f, r.r(.012f, .03f), .014f, water, .7f, DROP, 9.8f);
      }
    }
  }
