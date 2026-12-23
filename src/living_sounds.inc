  // ---- geese and trains, inside struct Foley: see trains.h and wildlife.h ----
  void goose(Wave &w, float at, float f, float amp) {  // "a-honk": breaks upwards in the middle, all nose
    Svf a, b;
    a.set(1050, 2.2f), b.set(2300, 2.5f);
    float ph = 0;
    const float d = .34f;
    for (size_t i = 0, i0 = (size_t)(at * SR); i < (size_t)(d * SR) && i0 + i < w.size(); i++) {
      const float t = i / SR, up = smooth(.09f, .12f, t);
      ph += f * (lerp(.68f, 1.f, up) - .10f * smooth(.2f, d, t)) / SR;
      const float x = tanhf(3 * osc(ph) + 1.4f * osc(ph * 2 + .2f) + .25f * nz());
      w[i0 + i] += (a.bp(x) + .7f * b.bp(x) + .15f * x) * smooth(0, .02f, t) * smooth(d, d - .09f, t) * lerp(.6f, 1.f, up) * amp;
    }
  }
  std::vector<Wave> living(int kind) {
    std::vector<Wave> out;
    if (kind == SX_GOOSE)
      for (int v = 0; v < 5; v++) {
        Wave w = len(v < 3 ? .6f : 1.5f);
        goose(w, .01f, 455 + v * 23, 1);
        if (v > 2) goose(w, .42f, 520 - v * 9, .7f), goose(w, .80f + v * .03f, 470 + v * 12, .85f);
        room(w, .10f);
        level(w, .55f);
        out.push_back(std::move(w));
      }
    if (kind == SX_HISS)
      for (int v = 0; v < 2; v++) {
        Wave w = len(1.0f);
        Svf s;
        for (size_t i = 0; i < w.size(); i++) {
          const float t = i / SR;
          if (i % 64 == 0) s.set(2600 + 1500 * smooth(0, .4f, t) + v * 300, .8f);
          w[i] = s.bp(nz()) * smooth(0, .12f, t) * smooth(.95f, .5f, t);
        }
        level(w, .4f);
        out.push_back(std::move(w));
      }
    if (kind == SX_LOCO) {  // long, long, short, long: five horns in a chord
      static const float f[] = {311, 370, 415, 494, 622}, on[][2] = {{0, 1.5f}, {1.9f, 3.4f}, {3.8f, 4.2f}, {4.6f, 6.9f}};
      Wave w = len(7.6f);
      float ph[5] = {};
      Svf s;
      s.set(2100, .7f);
      for (size_t i = 0; i < w.size(); i++) {
        const float t = i / SR;
        float e = 0, x = 0;
        for (auto &q : on) e += smooth(q[0], q[0] + .08f, t) * smooth(q[1] + .15f, q[1], t);
        for (int k = 0; k < 5; k++) ph[k] += f[k] * (.965f + .035f * e) / SR, x += tanhf(2.8f * osc(ph[k]) + .1f * nz());
        w[i] = s.lp(x) * e;
      }
      for (int k = 0; k < 2; k++) room(w, .24f);
      level(w, .85f);
      out.push_back(std::move(w));
    }
    if (kind == SX_WHEELS)
      for (int v = 0; v < 3; v++) {  // a car going by: rumble, and two bogies over a joint
        Wave w = len(1.7f);
        Svf lo, hi;
        lo.set(105 + v * 12, .8f), hi.set(1500, .7f);
        for (size_t i = 0; i < w.size(); i++) {
          const float t = i / SR, e = smooth(0, .3f, t) * smooth(1.7f, 1.3f, t), x = nz();
          w[i] = (lo.lp(x) * 2.2f + hi.bp(x) * .10f) * e;
        }
        for (float at : {.45f, .62f, 1.02f, 1.19f}) mode(w, at + v * .02f, 190, 30, .30f), burst(w, at + v * .02f, 1250, .9f, 60, .22f, .001f);
        level(w, .7f);
        out.push_back(std::move(w));
      }
    return out;
  }
