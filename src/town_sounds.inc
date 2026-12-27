  // ---- birds of southern Ontario, bells, bus doors and feet on snow, stones and leaves; inside struct Noises ----
  std::vector<Wave> town(int kind) {
    std::vector<Wave> out;
    const auto add = [&](Wave w, float pk) { level(w, pk), out.push_back(std::move(w)); };
    const auto rough = [&](Wave &w, float at, float d, float f0, float f1, float rate, float amp) {  // a harsh note: many overtones that flutter
      Svf a, b;
      a.set(f1 * 2.6f, 1.6f), b.set(f1 * 4.4f, 1.8f);
      float ph = 0, q = 0;
      for (size_t i = 0, i0 = (size_t)(at * SR); i < (size_t)(d * SR) && i0 + i < w.size(); i++) {
        const float t = i / SR, u = t / d;
        ph += lerp(f0, f1, u) * (1 + .02f * nz()) / SR, ph -= floorf(ph);
        q += rate / SR;
        const float x = (tanhf(5 * osc(ph)) + .35f * nz()) * (.55f + .45f * osc(q));
        w[i0 + i] += (a.bp(x) + .8f * b.bp(x) + .12f * x) * smooth(0, .015f, t) * smooth(1, .7f, u) * amp;
      }
    };
    switch (kind) {
      case SX_ROBIN:  // "cheerily, cheer up": phrases of two or three slurred whistles, a breath between them
        for (int v = 0; v < 6; v++) {
          Wave w = len(3.4f);
          float t = .02f;
          for (int p = 0, m = 4 + r.i(3); p < m && t < 2.9f; p++) {
            for (int k = 0, n = 2 + r.i(2); k < n; k++) {
              const float a = r.r(2050, 2950), d = r.r(.08f, .15f);
              sweep(w, t, d, a, a * (r.chance(.5f) ? r.r(1.12f, 1.35f) : r.r(.72f, .9f)), .9f, r.r(.55f, 1), .02f);
              t += d + r.r(.01f, .04f);
            }
            t += r.r(.22f, .42f);
          }
          room(w, .10f), add(w, .5f);
        }
        break;
      case SX_CARDINAL:  // loud clear slurs, the same one over and over, then a faster one
        for (int v = 0; v < 5; v++) {
          Wave w = len(3.2f);
          const float a = r.r(3700, 4600), b = r.r(1900, 2400);
          float t = .02f;
          for (int k = 0, n = 2 + r.i(3); k < n; k++, t += .43f) v & 1 ? sweep(w, t, .34f, b, a, 1.6f, .9f, .01f) : sweep(w, t, .34f, a, b, .6f, .9f, .01f);
          for (int k = 0, n = 4 + r.i(5); k < n && t < 3; k++, t += .155f) sweep(w, t, .11f, a * .82f, b * 1.02f, .8f, .7f, .01f);
          room(w, .10f), add(w, .5f);
        }
        break;
      case SX_CHICKADEE:  // 0 and 1 the "fee-bee" of early spring, then its name
        for (int v = 0; v < 5; v++) {
          Wave w = len(1.7f);
          if (v < 2) {
            const float f = r.r(3750, 4050);
            sweep(w, .02f, .40f, f, f * .985f, 1, .8f, .01f), sweep(w, .50f, .46f, f * .85f, f * .84f, 1, .8f, .01f);
          } else {
            sweep(w, .02f, .06f, 6200, 7600, 1, .5f), sweep(w, .11f, .06f, 6800, 4600, 1, .6f);
            float t = .22f;
            for (int k = 0, n = 2 + r.i(4); k < n; k++, t += .19f) {
              for (int h = 0; h < 5; h++) sweep(w, t, .15f, (3050 + h * 420) * 1.0f, (2950 + h * 420) * 1.0f, 1, .22f, .05f);
            }
          }
          room(w, .08f), add(w, .5f);
        }
        break;
      case SX_JAY:
        for (int v = 0; v < 3; v++) {
          Wave w = len(1.5f);
          for (int k = 0; k < 2 + v % 2; k++) rough(w, .02f + k * .42f, .28f, 1080 - v * 60, 820 - v * 40, 70, 1);
          room(w, .12f), add(w, .5f);
        }
        break;
      case SX_CROW:
        for (int v = 0; v < 4; v++) {
          Wave w = len(2.2f);
          for (int k = 0; k < 2 + v % 3; k++) rough(w, .02f + k * (.46f + .05f * v), .25f, 560 - v * 20, 470 - v * 20, 48 + 5 * v, r.r(.7f, 1));
          room(w, .16f), add(w, .5f);
        }
        break;
      case SX_CHURCH:  // cast bronze: hum, prime, minor third, fifth, octave, and the clapper
        for (int v = 0; v < 3; v++) {
          Wave w = len(7.5f);
          const float f = v == 0 ? 262 : v == 1 ? 311 : 392;
          static const float of[] = {.5f, 1, 1.196f, 1.505f, 2, 2.51f, 3.01f, 4.16f, 5.43f}, a[] = {.55f, .6f, .7f, .28f, .9f, .32f, .3f, .22f, .12f}, d[] = {.42f, .75f, .95f, 1.7f, 1.6f, 3, 3.6f, 6, 9};
          for (int k = 0; k < 9; k++) mode(w, .002f, f * of[k], d[k], a[k]), mode(w, .002f, f * of[k] * 1.0018f, d[k], a[k] * .45f);  // no bell is quite round: every tone beats
          burst(w, 0, 2600, .7f, 90, .25f);
          for (size_t i = w.size() - 30000; i < w.size(); i++) w[i] *= (w.size() - i) / 30000.f;
          add(w, .6f);
        }
        break;
      case SX_BUSDOOR:
        for (int v = 0; v < 2; v++) {  // air lets go, the leaves swing and knock against their rubber
          Wave w = len(1.35f);
          Svf a, b;
          for (size_t i = 0; i < w.size(); i++) {
            const float t = i / SR;
            if (i % 32 == 0) a.set(2600 + 1900 * smooth(.35f, 0, t), .8f), b.set(6100, .7f);
            const float x = nz();
            w[i] = (a.bp(x) + .5f * b.bp(x)) * (smooth(0, .01f, t) * expf(-t * 4.5f) + .30f * smooth(.1f, .25f, t) * smooth(.95f, .7f, t)) * .8f;
          }
          const float at = .82f + .08f * v;
          mode(w, at, 96, 26, .8f), mode(w, at, 214, 40, .4f), burst(w, at, 620, .7f, 55, .7f, .001f), burst(w, at + .05f, 1500, .8f, 120, .2f);
          add(w, .6f);
        }
        break;
      case SX_STEP_SNOW:  // cold snow creaks: grains break one after the other under the heel, then under the ball
        for (int v = 0; v < 9; v++) {
          Wave w = len(.34f);
          for (int part = 0; part < 2; part++) {
            const float a = part * .13f, d = part ? .12f : .10f;
            for (int k = 0; k < 46; k++) {
              const float u = r.f();
              burst(w, a + u * d, r.r(1300, 3600) * (1 + .12f * v / 5), 2.2f, 420, r.r(.10f, .42f) * sinf(PI * u), .0004f);
            }
            burst(w, a, 330, .7f, 32, .35f, .02f);
          }
          add(w, .5f);
        }
        break;
      case SX_STEP_GRAVEL:
        for (int v = 0; v < 9; v++) {
          Wave w = len(.32f);
          for (int part = 0; part < 2; part++)
            for (int k = 0; k < 20; k++) {
              const float u = r.f() * r.f(), f = r.r(1700, 6200);
              burst(w, part * .12f + u * .13f, f, 3, 380, r.r(.2f, .9f) * (1 - .5f * u), .0002f);
            }
          burst(w, 0, 520, .7f, 70, .5f, .001f);
          add(w, .6f);
        }
        break;
      case SX_STEP_LEAVES:
        for (int v = 0; v < 9; v++) {
          Wave w = len(.42f);
          for (int k = 0; k < 60; k++) {
            const float u = r.f();
            burst(w, u * .3f, r.r(2600, 8200), 1.6f, r.r(160, 700), r.r(.1f, .6f) * sinf(PI * std::min(1.f, u * 1.3f)), .0006f);
          }
          burst(w, .01f, 420, .6f, 50, .3f, .006f);
          add(w, .5f);
        }
        break;
      case SX_STRIDE:  // the edge bites, then a short tearing hiss
        for (int v = 0; v < 6; v++) {
          Wave w = len(.42f);
          Svf a, b;
          for (size_t i = 0; i < w.size(); i++) {
            const float t = i / SR, x = nz();
            if (i % 32 == 0) a.set(2600 + 1500 * smooth(0, .3f, t) + 90 * v, 1.1f), b.set(6200, .8f);
            w[i] = (a.bp(x) + .7f * b.bp(x)) * smooth(0, .05f, t) * smooth(.4f, .12f, t) * (.75f + .25f * nz());
          }
          burst(w, .01f, 900, .8f, 90, .25f, .002f);
          add(w, .5f);
        }
        break;
      case SX_ICESTOP:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.8f);
          Svf a, b;
          for (size_t i = 0; i < w.size(); i++) {
            const float t = i / SR, x = nz();
            if (i % 32 == 0) a.set(1900 - 500 * smooth(0, .7f, t) + 130 * v, .8f), b.set(5400, .7f);
            w[i] = (a.bp(x) + b.bp(x)) * smooth(0, .03f, t) * smooth(.75f, .3f, t) * (.6f + .4f * fabsf(osc(t * (62 + 9 * v))));
          }
          add(w, .55f);
        }
        break;
      case SX_PUCK:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.16f);
          burst(w, 0, 1500 + 160 * v, .9f, 190, .9f, .0002f), mode(w, 0, 410 + 22 * v, 70, .7f), mode(w, 0, 980 + 40 * v, 110, .4f);
          add(w, .6f);
        }
        break;
      case SX_BOARDS:
        for (int v = 0; v < 4; v++) {  // a hollow wall of plastic on a frame, and the glass above it
          Wave w = len(.7f);
          burst(w, 0, 700, .7f, 90, 1, .0004f), mode(w, 0, 92 + 7 * v, 13, 1), mode(w, 0, 171 + 9 * v, 20, .7f), mode(w, 0, 318, 34, .4f), burst(w, .03f, 2300, 1.2f, 40, .15f, .004f);
          room(w, .2f), add(w, .8f);
        }
        break;
      case SX_POST:
        for (int v = 0; v < 2; v++) {
          Wave w = len(1.1f);
          static const float f[] = {873, 1720, 2510, 4030}, a[] = {.8f, .7f, .5f, .3f};
          burst(w, 0, 2600, .8f, 260, .5f, .0002f);
          for (int k = 0; k < 4; k++) mode(w, 0, f[k] * (1 + .04f * v), 6 + 3 * k, a[k]);
          room(w, .15f), add(w, .7f);
        }
        break;
      case SX_BOUNCE:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.3f);
          mode(w, 0, 98 + 5 * v, 26, 1), mode(w, .001f, 196 + 8 * v, 40, .4f), mode(w, .001f, 905 + 30 * v, 48, .16f), burst(w, 0, 1100, .7f, 220, .5f, .0005f);
          add(w, .7f);
        }
        break;
      case SX_RIM:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.7f);
          static const float f[] = {368, 611, 1043, 1690};
          for (int k = 0; k < 4; k++) mode(w, 0, f[k] * (1 + .03f * v), 11 + 5 * k, .7f / (1 + .4f * k));
          burst(w, 0, 900, .8f, 120, .5f), mode(w, .002f, 120, 30, .6f), burst(w, .09f, 1900, 2, 60, .15f, .002f);
          add(w, .6f);
        }
        break;
      case SX_NET:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.36f);
          Svf a;
          for (size_t i = 0; i < w.size(); i++) {
            const float t = i / SR;
            if (i % 32 == 0) a.set(3400 + 1200 * t / .3f + 200 * v, .9f);
            w[i] = a.bp(nz()) * smooth(0, .06f, t) * smooth(.34f, .12f, t);
          }
          for (int k = 0; k < 4; k++) burst(w, .03f + k * .045f, 2300, 1.5f, 220, .25f, .001f);
          add(w, .5f);
        }
        break;
      case SX_CHAIN:
        for (int v = 0; v < 4; v++) {
          Wave w = len(1.1f);
          for (int k = 0; k < 17; k++) {
            const float t = r.f() * .8f, f = r.r(2300, 6100), a = r.r(.15f, .6f) * (1 - t);
            mode(w, t, f, r.r(35, 90), a), mode(w, t, f * 1.47f, 80, a * .5f), burst(w, t, f, 2, 300, a * .5f, .0002f);
          }
          add(w, .55f);
        }
        break;
      case SX_RACKET:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.22f);
          mode(w, 0, 455 + 25 * v, 42, .9f), mode(w, .0005f, 162, 60, .5f), burst(w, 0, 1500, .9f, 260, .6f, .0003f), mode(w, .002f, 1240 + 50 * v, 70, .2f);
          add(w, .65f);
        }
        break;
      case SX_SQUEAK:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.24f);
          sweep(w, 0, .09f + .02f * v, 2300 + 180 * v, 3100 + 150 * v, .6f, .6f, .5f), sweep(w, 0, .09f + .02f * v, 4650 + 300 * v, 6200 + 200 * v, .6f, .2f, .4f);
          add(w, .4f);
        }
        break;
      case SX_ARC:
        for (int v = 0; v < 3; v++) {  // a crack, then the hum of the line torn into a crackle: twice as many bursts a second as it has cycles
          const float d = .75f + .25f * v;
          Wave w = len(d + .15f);
          Svf a, b;
          a.set(3400 + 500 * v, .7f), b.set(900, .8f);
          float on = 1;
          for (size_t i = 0; i < (size_t)(d * SR); i++) {
            const float t = i / SR, s = fabsf(osc(t * 60)), e = smooth(0, .002f, t) * smooth(d, d * .6f, t);
            if (i % 260 == 0) on = r.chance(.72f) ? r.r(.4f, 1) : .06f;
            const float x = nz() * powf(s, 5) * on;
            w[i] = (a.bp(x) * 1.5f + b.bp(x) * 1.1f + (s > .8f ? .10f : -.03f) * on) * e;
          }
          burst(w, 0, 2600, .5f, 120, 1.2f, .0002f), mode(w, 0, 120, 14, .35f);
          room(w, .12f);
          add(w, .7f);
        }
        break;
      case SX_CHIME: {
        Wave w = len(1.9f);
        const float f[] = {659.3f, 523.3f};
        for (int k = 0; k < 2; k++) mode(w, .02f + .45f * k, f[k], 3.2f, .7f), mode(w, .02f + .45f * k, f[k] * 2, 5, .2f), mode(w, .02f + .45f * k, f[k] * 3.01f, 7, .1f);
        room(w, .25f), add(w, .5f);
      } break;
    }
    return out;
  }
