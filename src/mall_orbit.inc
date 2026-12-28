  // Two flight paths. Holding the button takes the ship into the higher orbit.
  struct Orbit {
    Rng rng{1981};
    float angle = 0, radius = 118, speed = 0, direction = 1, time = 0, fuel = 10, flash = 0;
    float inner = 2.65f, outer = 5.3f, target = 1.3f;
    int cells = 0, bonus = 0;
    static vec2 at(float a, float r) { return {306 + sinf(a) * r, 273 - cosf(a) * r}; }
    vec2 cell() const { return at(target, cells % 2 ? 187 : 118); }
    bool fly(const Input &in, int &score) {
      time += DT, fuel -= DT, flash -= DT;
      if (fuel <= 0) return false;
      speed = damp(speed, in.across() * 1.8f, 15, DT);
      if (fabsf(speed) > .1f) direction = speed < 0 ? -1 : 1;
      angle = wrapPi(angle + speed * DT);
      radius = clampf(radius + (in.down[K_ACT] ? 310 : -310) * DT, 118, 187);
      float drift = .32f + std::min(.68f, cells * .043f);
      inner = wrapPi(inner - drift * DT);
      outer = wrapPi(outer - drift * .81f * DT);
      vec2 p = at(angle, radius);
      if (len(p - at(inner, 118)) < 25 || len(p - at(outer, 187)) < 25) return false;
      if (len(p - cell()) < 27) {
        bonus = 100 + 10 * int(fuel);
        score = std::min(9999999, score + bonus);
        fuel = std::min(10.f, fuel + 3.5f);
        flash = .8f;
        ++cells;
        target = wrapPi(target + (cells < 3 ? 1.95f : rng.r(1.2f, 5)));
        snd.play(SX_CHECKPOINT, .44f, (p.x - 306) / 320, 1 + .12f * (cells % 4));
      }
      return true;
    }
    void planet() const {
      ink.grad(0, 0, 612, 500, C(0x0d0b2d), C(0x301450));
      Rng stars(761);
      for (int i = 0; i < 145; i++) {
        float x = stars.r(7, 605), y = stars.r(52, 493);
        float a = .63f + .35f * sinf(time * 2.7f + x);
        ink.disc(x, y, 1.5f, C(0xd7eeff, a));
        if (i % 12 == 0) {
          ink.box(x - 5, y - 1, 10, 2, 0, C(0xb3e7ff, a));
          ink.box(x - 1, y - 5, 2, 10, 0, C(0xb3e7ff, a));
        }
      }
      for (float r : {118.f, 187.f}) {
        ink.ring(306, 273, r, 7, C(0x7044bd, .26f));
        ink.ring(306, 273, r, 2, C(0x8a78ec));
        for (int i = 0; i < 32; i++) {
          vec2 p = at(i * TAU / 32, r);
          ink.disc(p.x, p.y, 2, C(0xcfe3ff));
        }
      }
      ink.shade(223, 190, 166, 166, 83, 28, C(0x3988ff, .58f));
      ink.box(226, 193, 160, 160, 80, C(0x5ee9f5), C(0x31206c), 3, C(0x85ffff));
      {
        Ink::Turn tilt(ink, 306, 273, -.37f);
        for (int j = -5; j <= 5; j++) {
          float y = j * 13.f, w = sqrtf(74 * 74 - y * y) - 4;
          ink.box(306 - w, 271 + y, 2 * w, 7, 3, C(j % 2 ? 0x5b2ba3 : 0x41f2ee, .38f));
          float x = (w - 11) * sinf(j * 1.7f + .53f * time);
          ink.box(295 + x, 269 + y, 22, 5, 2, C(0xe2ffff, .77f));
        }
      }
      ink.disc(306, 273, 64, C(0x17114c, .58f));
      ink.text(FN_TAPE, 18, 306, 243, C(0xd4ffff), "FUEL", 0);
      for (int i = 0; i < 10; i++)
        ink.box(262 + i * 9, 262, 7, 17, 1, C(i >= fuel ? 0x2b1a52 : fuel <= 3 ? 0xff605e : 0xaaff65));
      ink.text(FN_CAPS, 23, 306, 303, C(0xffffb5), flash > 0 ? fmt("+%d", bonus) : fmt(cells == 1 ? "%02d CELL" : "%02d CELLS", cells), 0);
    }
    void rock(vec2 p) const {
      float x = p.x, y = p.y;
      ink.ring(x, y, 22, 2, C(0xff5543, .58f));
      Ink::Turn turn(ink, x, y, time * 2);
      ink.poly({{x - 17, y}, {x - 7, y - 15}, {x + 10, y - 13}, {x + 16, y + 7}, {x + 3, y + 17}, {x - 13, y + 13}}, C(0xff643f));
      ink.poly({{x - 17, y}, {x - 7, y - 15}, {x + 10, y - 13}, {x, y - 7}}, C(0xffcb72));
      ink.disc(x + 5, y + 5, 6, C(0x9b2644));
      ink.disc(x - 6, y, 3, C(0xad3242));
    }
    void draw() const {
      planet();
      vec2 q = cell();
      ink.ring(q.x, q.y, 21 + 3 * sinf(time * 8), 2, C(0xcaff68, .78f));
      ink.box(q.x - 4, q.y - 17, 8, 5, 1, C(0xceff8b));
      ink.box(q.x - 11, q.y - 13, 22, 28, 4, C(0xa7ff58), C(0x40ec91), 2, C(0xebff98));
      ink.poly({{q.x - 6, q.y + 2}, {q.x + 4, q.y - 10}, {q.x + 1, q.y + 2}}, C(0x174964));
      ink.poly({{q.x + 6, q.y}, {q.x - 4, q.y + 11}, {q.x - 1, q.y}}, C(0x174964));
      rock(at(inner, 118));
      rock(at(outer, 187));
      vec2 p = at(angle, radius);
      float x = p.x, y = p.y;
      Ink::Turn turn(ink, x, y, angle + (direction < 0 ? PI : 0));
      float jet = 8 + 8 * fabsf(speed) + 4 * sinf(time * 46);
      ink.poly({{x - 9, y - 6}, {x - 12 - jet, y}, {x - 9, y + 6}}, C(0x43e8ff));
      ink.poly({{x - 15, y - 15}, {x + 10, y}, {x - 15, y + 15}}, C(0xfa4a8c));
      ink.poly({{x - 11, y - 8}, {x + 6, y - 6}, {x + 20, y}, {x + 6, y + 6}, {x - 11, y + 8}}, C(0xfff8cf));
      ink.disc(x + 4, y, 5, C(0x2760a1), 1, C(0x59ebff));
      ink.box(x - 13, y - 5, 5, 10, 1, C(0xfc9761));
    }
  } orbit;
