  // Three lanes, one run per coin. The gaps allow two lane changes even at full boost.
  struct Redline {
    struct Row {
      float at;
      int lane, other, paint;
    };
    std::vector<Row> road;
    Rng r{519};
    float travel = 0, speed = 0, steer = 0, lane = 0, streak = 0, notice = 0;
    int passed = 0, bonus = 0, chain = 0;
    Redline() {
      road.push_back({39, 0, -2, 0});
      road.push_back({77, -1, -2, 2});
      road.push_back({112, 1, -2, 1});
    }
    bool drive(const Input &in, int &score) {
      steer = damp(steer, in.across(), 18, DT);
      lane = clampf(lane + steer * 3.45f * DT, -1.14f, 1.14f);
      streak = damp(streak, in.down[K_ACT] ? 1.f : 0.f, 4, DT);
      speed = damp(speed, 17 + 12 * sat(travel / 850) + 9 * streak, 3, DT);
      float previous = travel;
      travel += speed * DT;
      notice -= DT;
      if (road.back().at - travel < 115) {
        int a = r.i(3) - 1;
        int b = travel > 54 && r.chance(.55f) ? (a + 2 + r.i(2)) % 3 - 1 : -2;
        road.push_back({road.back().at + 38 + r.i(6), a, b, r.i(4)});
      }
      Row q = road.front();
      float gap = q.at - travel;
      float side = fabsf(lane - q.lane);
      if (q.other >= -1) side = std::min(side, fabsf(lane - q.other));
      if (fabsf(gap) < 3.8f && side < .59f) return false;
      if (gap < -3.8f && q.at - previous >= -3.8f) {
        int cars = q.other >= -1 ? 2 : 1;
        passed += cars;
        chain = side < .9f ? std::min(5, chain + 1) : 0;
        bonus = 100 * cars + 75 * chain + (streak > .8f ? 50 : 0);
        score = std::min(9999999, score + bonus);
        notice = .85f;
        snd.play(chain ? SX_CHECKPOINT : SX_WHOOSH, .34f, q.lane < lane ? -.5f : .5f, 1 + chain * .12f);
      }
      if (gap < -8) road.erase(road.begin());
      return true;
    }
    void sunset() const {
      ink.grad(0, 0, 612, 181, C(0x24144a), C(0xff795d));
      ink.disc(370, 123, 66, C(0xff7742, .32f));
      ink.box(314, 67, 112, 112, 56, C(0xfffaac), C(0xff7540));
      for (int i = 0; i < 7; i++) ink.box(310, 107 + i * 8, 120, 1 + i * .73f, 0, C(0xd34c77));
      Rng city(284);
      for (int layer : {0, 1}) {
        for (float x = 0; x < 612;) {
          float w = std::min(612 - x, float(11 + city.i(28))), h = 8 + city.i(21) + 32 * fabsf(x - 306) / 306;
          if (x > 132 && x < 198) h += layer ? 49 : 30;
          float y = 184 - h;
          ink.box(x, y, w, h, 0, C(layer ? 0x382354 : 0x814063));
          if (layer && w > 7) {
            ink.box(x, y, 3, h, 0, C(0x613576));
            ink.box(x + 4, y - 4, w - 7, 4, 0, C(0x382354));
            for (float j = y + 5; j < 182; j += 7)
              for (float k = 5; k < w - 3; k += 6)
                if (city.chance(.44f)) ink.box(x + k, j, 3, 2, 0, C(city.chance(.4f) ? 0x82e0f6 : 0xffb15e));
          }
          x += w;
        }
      }
      // The twin towers at the river.
      for (float x : {206.f, 253.f}) {
        ink.box(x, 90, 40, 95, 0, C(0x261745), C(0x6d3970));
        ink.box(x + 5, 84, 30, 6, 0, C(0x271944));
        ink.box(x + 32, 90, 8, 93, 0, C(0x9c4574));
        for (int i = 0; i < 14; i++) ink.box(x + 2, 94 + i * 6, 28, 2, 0, C(i % 5 ? 0x825b92 : 0xffbb75));
        ink.box(x + 3, 89, 34, 2, 0, C(0x69dffc));
      }
      ink.grad(0, 181, 612, 320, C(0x6a396b), C(0x140d30));
    }
    // Same perspective for the paint, the passing lamps and the backs of cars.
    vec2 point(float x, float s) const {
      float bend = 65 * sinf(.013f * travel) * (1 - s) * (1 - s);
      return {306 + x * s + bend, 181 + 230 * s};
    }
    void track() const {
      float phase = fmodf(travel, 12.f);
      for (int j = 1; j <= 26; j++) {
        float s = j * .052f, t = (j - 1) * .052f;
        ink.poly({point(-205, t), point(205, t), point(205, s), point(-205, s)}, C(0x28203f));
      }
      for (int i = 24; i >= -1; i--) {
        auto scale = [](float d) { return 26 / (26 + std::max(-6.8f, d)); };
        float far = scale(12 * (i + 1) - phase), mid = scale(12 * i + 6 - phase), near = scale(12 * i - phase);
        if (near == far) continue;
        auto stripe = [&](float x, float w, float a, float b, unsigned col) {
          if (b > a) ink.poly({point(x - w, a), point(x + w, a), point(x + w, b), point(x - w, b)}, C(col));
        };
        for (float k : {-1.f, 1.f}) {
          stripe(k * 65, 2.4f, far, mid, 0xffdfae);
          stripe(k * 198, 8, far, mid, 0xff4466);
          stripe(k * 198, 8, mid, near, 0xffefd0);
          stripe(k * 181, 1.8f, far, near, 0xffbe57);
          if ((i + int(travel / 12)) % 2 || far > 1.23f) continue;
          vec2 p = point(k * 230, far), q = p - vec2{0, 147 * far}, b = q - vec2{k * 29 * far, 9 * far};
          ink.line(p, q, 5 * far, C(0x17162e));
          ink.line(q, b, 4 * far, C(0x17162e));
          ink.line(b, b - vec2{k * 18 * far, 0}, 6 * far, C(0x82f5ff));
        }
      }
    }
    void car(float x, float y, float k, unsigned colour, bool mine) const {
      Ink::Turn scale(ink, x, y, mine ? .085f * steer : 0, k);
      auto rect = [&](float a, float b, float w, float h, unsigned c) { ink.box(x + a, y + b, w, h, 0, C(c)); };
      rect(-41, 17, 82, 15, 0x0c0a21);
      for (float dx : {-37.f, 24.f}) rect(dx, -8, 13, 40, 0x0a0919);
      rect(-36, -13, 72, 36, colour);
      rect(-29, -23, 58, 12, colour);
      rect(-24, -32, 48, 10, colour);
      rect(-22, -30, 44, 3, 0xffedac);
      rect(-22, -23, 44, 12, 0x27214c);
      rect(-25, -17, 50, 7, 0x27214c);
      rect(-20, -21, 39, 3, 0x735289);
      rect(-34, -5, 68, 4, 0xffbe83);
      rect(-38, 4, 76, 13, 0x201431);
      rect(-8, 10, 16, 6, 0xffe1ad);
      rect(-36, 21, 72, 5, 0x331938);
      for (float a : {-1.f, 1.f}) {
        rect(a * 37 - 5, -12, 10, 5, colour);
        rect(a * 24 - 10, 5, 20, 9, 0xff304b);
        rect(a * 24 - 9, 6, 18, 3, 0xffcca1);
        rect(a * 20 - 5, 23, 10, 4, 0x17122b);
        if (mine && streak > .1f) {
          rect(a * 20 - 4, 27, 8, streak * (15 + 7 * sinf(travel * 2)), 0x17caff);
          rect(a * 20 - 2, 27, 4, streak * 12, 0xfff7bc);
        }
      }
      if (mine) {
        rect(-38, -6, 76, 5, 0x361330);
        rect(-38, -7, 76, 2, 0xff8e54);
      }
    }
    void draw() const {
      sunset();
      track();
      const unsigned paint[] = {0xf7b335, 0x36bbcf, 0x8bd68d, 0xded4fc};
      for (auto it = road.rbegin(); it != road.rend(); ++it) {
        float gap = it->at - travel;
        if (gap < -6.8f) continue;
        float scale = 26 / (26 + gap);
        for (int lane : {it->lane, it->other}) {
          if (lane == -2) continue;
          vec2 p = point(130.f * lane, scale);
          car(p.x, p.y, scale, paint[(it->paint + (lane == it->other)) % 4], false);
        }
      }
      car(306 + lane * 130, 411, 1.06f, 0xfa394f, true);
      ink.text(FN_TAPE, 18, 16, 476, C(0xfff4b6), fmt("%03d KM/H", int(speed * 3.6f)));
      if (notice > 0) {
        InkFx fx;
        fx.ol = 2;
        ink.text(FN_CAPS, 22, 306, 230 + 20 * notice, C(0xfaff92, sat(notice * 5)),
                 chain ? fmt("CLOSE x%d   +%d", chain, bonus) : fmt("+%d", bonus), 0, fx);
      }
    }
  } race;
