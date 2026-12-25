// ============================================================================
//  7a'. CUSTOM PARTS
//     The meshes a custom shop bolts on, made when a car first shows them and
//     then shared by all: rims by make, size and tyre; wings, scoops, racks,
//     tail pipes and light bars by body. And rows(): how the numbers of one
//     Custom become what coat() in the scene shader reads.
//     Makes and names of rims are invented.
// ============================================================================

struct KitArt {
  static constexpr int RIM_N = 11;
  static const char *rimName(int i) {
    static const char *n[RIM_N] = {"AS IT CAME", "THAMES FIVE", "CARLING MESH", "WORTLEY TEN", "DUNDAS DISH", "BYRON TORQUE", "KIPPS STEEL", "HYDE WIRE", "ARGYLE TURBINE", "FANSHAWE LOCK", "MASONVILLE SPLIT"};
    return n[i];
  }

  // Heights and places of a body that paint goes by, in its own metres.
  struct Frame {
    bool on = false;
    vec4 S, X, E;
    vec3 fit{1, 1, 1};
    float tail = 0;  // height of the rear face for words
    bool deck = false, bed = false;
  };
  static const Frame &frame(int k) {
    static Frame all[VK_N];
    Frame &f = all[k];
    if (f.on) return f;
    f.on = true;
    const CarDef d = CarBuild::defOf(k);
    const vec3 g = f.fit = gTown.on ? gFit[k] : vec3{1, 1, 1};
    const float nose = d.plan[0].x, tail = d.plan.back().x;
    f.S = {spl(d.sh, nose) * g.y, spl(d.sh, d.A[0].x) * g.y, spl(d.sh, d.C[0].x) * g.y, d.yb * g.y};
    f.X = {nose * g.x, d.A[0].x * g.x, d.C[0].x * g.x, CUT[k].half.z * .97f * g.z};
    f.E = {tail * g.x, d.C[2].x * g.x, (CUT[k].half.z + .012f) * g.z, VEH[k].door.x + .02f};
    f.bed = k == VK_PICKUP;
    f.deck = !f.bed && d.C[0].x - tail > .30f;
    f.tail = (f.bed ? 1.06f : k == VK_VAN ? 1.12f : f.deck ? .72f : .78f) * g.y;
    return f;
  }
  static bool takes(int k) { return VEH[k].cls == VC_CAR && !noCabin(k) && k != VK_BUS && k != VK_SEMI && k != VK_STOCK && k != VK_POLICE && k != VK_CAB; }

  static vec3 lin(vec3 c) {  // the same way the vertex shader takes a colour
    c = {powf(std::max(0.f, c.x), 2.2f), powf(std::max(0.f, c.y), 2.2f), powf(std::max(0.f, c.z), 2.2f)};
    return c * (.94f - .30f * powf((c.x + c.y + c.z) * .33f, 1.5f));
  }
  // col: its paint as it is drawn, dust included. burnt: 0 to 1. Returns the w for the colour, see Renderer::kitRow.
  static float rows(const Custom &c, int k, vec3 col, float burnt) {
    vec4 q[Renderer::KITROWS * 3];
    const uint8_t *v = c.v;
    const Frame &f = frame(k);
    const auto ink = [&](int i) { return lerp(lin(Custom::colour(i)), vec3{.002f, .002f, .002f}, burnt); };
    const auto put = [&](int i, vec3 a, float w) { q[i] = {a.x, a.y, a.z, w}; };
    const auto met = [&](int i) { return i >= Custom::METALS ? 16.f : 0.f; };
    put(0, lin(col), burnt > .5f ? 5.f : (float)v[Custom::FINISH]);
    put(1, ink(v[Custom::TWOC]), v[Custom::TWO]);
    q[2] = f.S, q[3] = f.X, q[4] = f.E;
    put(5, ink(v[Custom::STRIPEC]), v[Custom::STRIPE] + (v[Custom::STRIPE] ? met(v[Custom::STRIPEC]) : 0));
    static const float wide[] = {.20f, .10f, .15f, .27f, .35f};
    q[6] = {0, 0, 0, wide[v[Custom::STRIPEW] % 5]};
    put(7, ink(v[Custom::FLAMEC]), v[Custom::FLAME]);
    put(8, ink(v[Custom::FLAMEC2]), std::array<float, 3>{3.2f, 2.3f, 4.1f}[v[Custom::FLAMEL] % 3]);
    // around the flame: a painted line in the colour of the tips made light, none, or a ghost that shows only at a flat angle
    if (v[Custom::FLAMEO] == 0) put(9, lerp(ink(v[Custom::FLAMEC2]), vec3{.75f, .80f, .85f} * (1 - burnt), .55f), 0);
    else q[9] = {-1, 0, 0, v[Custom::FLAMEO] == 2 ? 1.f : 0.f};
    put(10, ink(v[Custom::SIDEC]), v[Custom::SIDE] + (v[Custom::SIDE] ? met(v[Custom::SIDEC]) : 0));
    put(11, ink(v[Custom::PINC]), v[Custom::PIN] + (v[Custom::PIN] ? met(v[Custom::PINC]) : 0));
    put(12, ink(v[Custom::NUMC]), v[Custom::NUMBER]);
    const int disc = v[Custom::DISC];
    q[13] = {0, 0, 0, std::min(.30f, (lerp(f.S.y, f.S.z, .35f) - f.S.w) * .33f)};
    put(23, disc == 2 ? lin(rgb(0x0b0c0e)) : lin(rgb(0xf1f1ee)) * (1 - burnt), disc ? disc == 3 ? 2.f : 1.f : 0.f);
    const std::string t = c.text();
    const int font = v[Custom::FONT] % 3, where = v[Custom::WHERE] % 3;
    put(14, ink(v[Custom::TEXTC]), t.empty() ? 0.f : where * 4.f + font + 1);
    float len_ = 0;
    for (int i = 0; i < 12; i++) {
      float &o = (&q[16 + i / 4].x)[i % 4];
      if (i >= (int)t.size()) {
        o = -1;
        continue;
      }
      const int g = std::max(0, (int)(strchr(Custom::signs(), t[i]) - Custom::signs()));
      const float ad = std::min(1.9f, CustomArt::wide[font][g] + (font == 2 ? .02f : .10f));
      o = g + ad * .5f, len_ += ad;
    }
    const float room = where == 0 ? k == VK_VAN || k == VK_TRUCK ? 2.2f : 1.25f : where == 1 ? 1.0f : .95f, big = where == 0 ? k == VK_VAN || k == VK_TRUCK ? .30f : .15f : where == 1 ? .19f : .12f;
    const float H = std::min(big, room / std::max(.1f, len_ * .625f)), under = lerp(f.S.y, f.S.z, .5f) - f.S.w;
    q[15] = {where == 0 ? k == VK_VAN ? -.9f : v[Custom::NUMBER] ? f.X.z * .30f + .1f : f.E.w - .25f : (f.X.x + f.X.y) * .5f + .05f, where == 0 ? f.S.w + under * (k == VK_VAN ? .62f : v[Custom::NUMBER] ? .40f : .48f) : f.tail, H, len_ * .625f * H};
    const auto part = [&](int i, int c_, bool keep) {
      const bool m = c_ >= Custom::METALS;
      if (!c_ && keep) return q[i] = {0, 0, 0, -1}, void();
      put(i, m ? lerp(lin(Custom::colour(c_)), vec3{.002f, .002f, .002f}, burnt) : ink(c_), burnt > .5f ? 5.f : m ? 6.f : c_ >= 5 && c_ <= 7 ? 4.f : 0.f);
    };
    part(20, v[Custom::MIRROR], true);
    if (!v[Custom::RIMC]) put(21, vec3{.42f, .44f, .46f} * (1 - burnt), 6);
    else part(21, v[Custom::RIMC], false);
    part(22, v[Custom::CALIPER] ? v[Custom::CALIPER] : 4, false);
    q[24] = CustomArt::art[0], q[25] = CustomArt::art[1], q[26] = CustomArt::font;
    return R.kitRow(q);
  }

  // ---- wheels ----
  static constexpr float ZRIM = 1 / 15.f, ZCAL = 2 / 15.f;  // which part a painted face is, for coat()
  static void rim(Mesh &o, float R_, float W, int st, float rr, int wall, bool cal, int lod) {
    const float h = W * .5f;
    Pen k(&o);
    k.hy = 0;
    MB &m = k.m;
    const int seg = lod == 1 ? 18 : 56;
    const auto turn = [&](Tab p, int s) { k.turn({0, 0, 0}, {0, 0, 1}, p, s); };
    // tyre: tread in blocks, shoulders, a wall that bulges a little over the rim
    m.st = S(0x18181a, M_RUBBER, .9f);
    const float t = R_ - rr;
    turn({{rr, -h * .84f}, {rr + t * .45f, -h * 1.02f}, {R_ - t * .16f, -h * .97f}, {R_ - .006f, -h * .80f}, {R_, -h * .60f}, {R_, h * .60f}, {R_ - .006f, h * .80f}, {R_ - t * .16f, h * .97f}, {rr + t * .45f, h * 1.02f}, {rr, h * .84f}}, seg);
    if (!lod)
      for (int i = 0; i < 64; i++) {
        const float a = TAU * i / 64;
        const mat4 X = m.X;
        m.X = X * mQuat(qaxis({0, 0, 1}, a));
        for (float s : {-1.f, 1.f}) m.quad({R_ + .0008f, -.0035f, s * h * .62f - .02f * W / .22f}, {R_ + .0008f, .0035f, s * h * .62f - .02f * W / .22f}, {R_ - .003f, .0035f, s * h * .80f}, {R_ - .003f, -.0035f, s * h * .80f});
        m.X = X;
      }
    if (wall) {
      const float a = wall == 1 ? .30f : wall == 2 ? .52f : .44f, b = wall == 1 ? .74f : wall == 2 ? .57f : .62f, z = h * 1.028f;  // broad white, thin red, letters
      const auto at = [&](float q) { return vec2{rr + t * q, q < .45f ? lerp(h * .84f, h * 1.02f, q / .45f) + .0025f : lerp(h * 1.02f, h * .97f, (q - .45f) / .39f) + .0025f}; };
      if (wall < 3) {
        m.st = S(wall == 1 ? 0xe9e7df : 0xb3201c, M_PLAIN, .8f);
        k.in = false;
        turn({at(b), at((a + b) * .5f), at(a)}, seg);
      } else if (!lod) {
        m.st = S(wall == 3 ? 0xe4e2da : 0xd8b53a, M_PLAIN, .8f);
        const char *say[] = {"FOREST CITY", "ALL WEATHER"};
        for (int e = 0; e < 2; e++) {
          const std::string s = say[e];
          for (int i = 0; i < (int)s.size(); i++) {
            const int g = (int)(strchr(Custom::signs(), s[i]) - Custom::signs());
            if (!g) continue;
            const float an = PI * .5f + e * PI - (i - (s.size() - 1) * .5f) * (t * .62f) / (rr + t * .5f), H = t * .52f;
            const mat4 X = m.X;
            m.X = X * mQuat(qaxis({0, 0, 1}, an - PI * .5f)) * mTrans({0, rr + t * .5f, z + .001f});
            glyph(m, g, H);
            m.X = X;
          }
        }
      }
    }
    // barrel and lip
    const Finish face = S(0xffffff, M_CARPAINT, .3f, ZRIM), lip = S(0xd6dade, M_METAL, .10f, 0, .97f), dk = S(0x0b0c0d, M_PLAIN, .95f), steel = S(0x8a8c8e, M_METAL, .35f, 0, .8f);
    const bool deep = st == 4 || st == 5 || st == 7;
    m.st = deep || st == 2 || st == 10 ? lip : face;
    turn({{rr + .002f, h * .84f}, {rr + .006f, h * .92f}, {rr - .003f, h * .94f}, {rr - .013f, h * .86f}, {rr - .018f, h * (deep ? .20f : .40f)}, {rr - .024f, -h * .4f}}, lod == 1 ? 14 : 40);
    m.st = dk;
    turn({{rr - .02f, -h * .30f}, {.001f, -h * .30f}}, 16);
    if (lod == 1) {
      m.st = face;
      const int c = st == 6 || st == 9 ? 0 : st == 1 || st == 4 || st == 5 ? 5 : 10;
      if (!c) turn({{rr - .012f, h * .6f}, {rr * .5f, h * .5f}, {.001f, h * .6f}}, 14);
      for (int i = 0; i < c; i++) {
        const float a = TAU * i / c, w = rr * (c == 5 ? .15f : .07f);
        const vec3 e{cosf(a), sinf(a), 0}, f{-sinf(a), cosf(a), 0};
        m.quad(f * -w + vec3{0, 0, h * .6f}, e * (rr - .012f) + f * -w + vec3{0, 0, h * .66f}, e * (rr - .012f) + f * w + vec3{0, 0, h * .66f}, f * w + vec3{0, 0, h * .6f});
      }
      return;
    }
    // brake: disc with a hat, and the caliper that does not turn with it, drawn apart by calipers()
    m.st = steel;
    turn({{rr * .82f, -h * .02f}, {rr * .82f, h * .07f}, {rr * .40f, h * .07f}, {rr * .38f, h * .16f}, {.001f, h * .16f}}, 32);
    const auto spoke = [&](float a, float r0, float r1, float w0, float w1, float z0, float z1, float th, float bend = 0, float hollow = 0) {
      k.grid({0, .2f, .4f, .6f, .8f, 1}, {-1, -.72f, -.35f, 0, .35f, .72f, 1}, [&](float t_, float c) {
        const float r = lerp(r0, r1, t_), w = lerp(w0, w1, t_) * c, z = lerp(z0, z1, t_ * t_) - (fabsf(c) > .73f ? th * (fabsf(c) - .72f) / .28f : 0) - hollow * (1 - fabsf(c)), b = a + bend * t_;
        const vec3 e{cosf(b), sinf(b), 0}, f{-sinf(b), cosf(b), 0};
        return e * r + f * w + vec3{0, 0, z};
      });
    };
    const auto lugs = [&](int c, float r, float z) {
      m.st = lip;
      for (int i = 0; i < c; i++) {
        const float a = TAU * (i + .5f) / c;
        const vec3 p{cosf(a) * r, sinf(a) * r, z};
        m.cyl(p, p + vec3{0, 0, .014f}, .0105f, .0085f, 6);
      }
    };
    const auto cap = [&](float r, float z, Finish f) {
      m.st = f;
      turn({{r, z - .06f}, {r, z - .004f}, {r * .92f, z}, {r * .5f, z + .004f}, {.0005f, z + .005f}}, 20);
    };
    if (lod == 2) {  // too fast for the eye
      m.st = S(0x9a9ea2, M_CARPAINT, .5f, ZRIM);
      turn({{rr - .016f, h * .60f}, {rr * .80f, h * .55f}, {rr * .34f, h * .57f}}, 28);
      cap(rr * .30f, h * .66f, face);
      return;
    }
    m.st = face;
    switch (st) {
      case 1:  // five broad spokes, each with a groove
        for (int i = 0; i < 5; i++) spoke(TAU * i / 5, rr * .16f, rr - .013f, rr * .16f, rr * .21f, h * .74f, h * .82f, .045f, 0, .010f);
        lugs(5, rr * .27f, h * .70f), cap(rr * .15f, h * .80f, S(0x26282b, M_METAL, .3f, 0, .5f));
        break;
      case 2:  // crossed laces
        for (int i = 0; i < 16; i++)
          for (float s : {-1.f, 1.f}) spoke(TAU * i / 16, rr * .26f, rr - .030f, rr * .032f, rr * .028f, h * (.70f + .012f * s), h * (.70f + .012f * s), .016f, s * .30f);
        m.st = lip;
        for (int i = 0; i < 32; i++) {
          const float a = TAU * (i + .5f) / 32;
          const vec3 p{cosf(a) * (rr - .024f), sinf(a) * (rr - .024f), h * .70f};
          m.cyl(p, p + vec3{0, 0, .006f}, .0045f, .004f, 6);
        }
        lugs(5, rr * .20f, h * .68f), cap(rr * .13f, h * .80f, face);
        break;
      case 3:  // ten thin ones
        for (int i = 0; i < 10; i++) spoke(TAU * i / 10, rr * .16f, rr - .013f, rr * .052f, rr * .048f, h * .66f, h * .84f, .035f);
        lugs(5, rr * .22f, h * .64f), cap(rr * .13f, h * .74f, S(0x26282b, M_METAL, .3f, 0, .5f));
        break;
      case 4:  // five spokes at the bottom of a polished dish
        for (int i = 0; i < 5; i++) spoke(TAU * i / 5, rr * .15f, rr * .90f, rr * .13f, rr * .17f, h * .36f, h * .22f, .030f, 0, .006f);
        m.st = lip;
        turn({{rr - .016f, h * .60f}, {rr * .90f, h * .20f}, {rr * .885f, h * .20f}}, 40);
        for (int i = 0; i < 30; i++) {
          const float a = TAU * i / 30;
          const vec3 p{cosf(a) * rr * .905f, sinf(a) * rr * .905f, h * .23f};
          m.cyl(p, p + vec3{0, 0, .006f}, .005f, .0045f, 6);
        }
        lugs(5, rr * .25f, h * .34f), cap(rr * .14f, h * .50f, lip);
        break;
      case 5:  // the hot rod's: five legs that thicken towards the hub, dark, in a bright rim
        for (int i = 0; i < 5; i++) spoke(TAU * i / 5, rr * .14f, rr * .88f, rr * .20f, rr * .105f, h * .58f, h * .26f, .040f, 0, -.012f);
        m.st = lip;
        turn({{rr - .016f, h * .60f}, {rr * .875f, h * .22f}, {rr * .86f, h * .22f}}, 40);
        lugs(5, rr * .24f, h * .56f), cap(rr * .13f, h * .74f, lip);
        break;
      case 6: {  // pressed steel with holes, a small bright cap
        turn({{rr - .015f, h * .62f}, {rr * .86f, h * .38f}, {rr * .70f, h * .52f}, {rr * .46f, h * .56f}, {rr * .30f, h * .46f}, {.001f, h * .46f}}, 40);
        m.st = dk;
        for (int i = 0; i < 12; i++) {
          const float a = TAU * i / 12;
          const vec3 p{cosf(a) * rr * .775f, sinf(a) * rr * .775f, h * .455f};
          const vec3 e{cosf(a), sinf(a), 0}, f{-sinf(a), cosf(a), 0};
          k.turnFlat(p + vec3{0, 0, .004f}, e * (rr * .052f), f * (rr * .085f), 14);
        }
        lugs(5, rr * .37f, h * .50f), cap(rr * .22f, h * .72f, lip);
        break;
      }
      case 7:  // wire: three rows of thin spokes between hub and rim, a spinner with two ears
        m.st = S(0xffffff, M_CARPAINT, .2f, ZRIM);
        for (int row = 0; row < 3; row++)
          for (int i = 0; i < 24; i++) {
            const float a = TAU * (i + row / 3.f) / 24, b = a + (i & 1 ? .30f : -.30f);
            m.cyl({cosf(a) * rr * .17f, sinf(a) * rr * .17f, h * (.62f - row * .22f)}, {cosf(b) * (rr - .020f), sinf(b) * (rr - .020f), h * (.24f - row * .10f)}, .0024f, .0024f, 5, false);
          }
        cap(rr * .19f, h * .66f, lip), cap(rr * .11f, h * .92f, lip);
        for (float s : {0.f, PI}) {
          const mat4 X = m.X;
          m.X = X * mQuat(qaxis({0, 0, 1}, s)) * mTrans({rr * .20f, 0, h * .84f});
          m.roundBox({0, 0, 0}, {rr * .13f, rr * .045f, .008f}, .006f);
          m.X = X;
        }
        break;
      case 8:  // fins all one way
        for (int i = 0; i < 18; i++) spoke(TAU * i / 18, rr * .30f, rr - .013f, rr * .040f, rr * .078f, h * .74f, h * .80f, .040f, .42f, -.006f);
        turn({{rr * .34f, h * .60f}, {rr * .33f, h * .77f}, {rr * .22f, h * .82f}, {.001f, h * .84f}}, 30);
        break;
      case 9:  // for the bush: a bolted ring outside, eight holes
        turn({{rr - .013f, h * .62f}, {rr * .84f, h * .44f}, {rr * .52f, h * .34f}, {rr * .30f, h * .50f}, {.001f, h * .50f}}, 40);
        m.st = dk;
        for (int i = 0; i < 8; i++) {
          const float a = TAU * i / 8;
          const vec3 e{cosf(a), sinf(a), 0}, f{-sinf(a), cosf(a), 0};
          k.turnFlat(e * (rr * .66f) + vec3{0, 0, h * .385f + .006f}, e * (rr * .115f), f * (rr * .135f), 16);
        }
        m.st = lip;
        turn({{rr + .004f, h * .93f}, {rr + .002f, h * 1.02f}, {rr - .028f, h * 1.02f}, {rr - .032f, h * .84f}}, 48);
        for (int i = 0; i < 20; i++) {
          const float a = TAU * i / 20;
          const vec3 p{cosf(a) * (rr - .013f), sinf(a) * (rr - .013f), h * 1.02f};
          m.cyl(p, p + vec3{0, 0, .007f}, .0058f, .0055f, 6);
        }
        lugs(6, rr * .26f, h * .50f), cap(rr * .16f, h * .78f, face);
        break;
      default:  // spokes that part in two, polished lip with bolts
        for (int i = 0; i < 7; i++) {
          const float a = TAU * i / 7;
          spoke(a, rr * .15f, rr * .56f, rr * .10f, rr * .085f, h * .70f, h * .73f, .035f);
          for (float s : {-1.f, 1.f}) spoke(a + s * .045f, rr * .50f, rr - .022f, rr * .045f, rr * .040f, h * .725f, h * .76f, .030f, s * .17f);
        }
        m.st = lip;
        for (int i = 0; i < 28; i++) {
          const float a = TAU * (i + .5f) / 28;
          const vec3 p{cosf(a) * (rr - .021f), sinf(a) * (rr - .021f), h * .74f};
          m.cyl(p, p + vec3{0, 0, .006f}, .0045f, .004f, 6);
        }
        lugs(5, rr * .22f, h * .68f), cap(rr * .13f, h * .80f, S(0x26282b, M_METAL, .3f, 0, .5f));
    }
  }
  // A letter as a printed card; the pictures carry the way to the edge, which M_SIGN cannot read, so this one is made of bars on a small grid.
  static void glyph(MB &m, int g, float H) {
    static const char *f[41] = {"", "0E11111F111111", "1E11111E11111E", "0E11101010110E", "1E11111111111E", "1F10101E10101F", "1F10101E101010", "0E11101711110F", "1111111F111111", "0E04040404040E", "0702020202120C", "11121418141211", "1010101010101F", "111B1515111111", "11191513111111", "0E11111111110E", "1E11111E101010", "0E11111115120D", "1E11111E141211", "0F10100E01011E", "1F040404040404", "1111111111110E", "11111111110A04", "1111111515150A", "11110A040A1111", "11110A04040404", "1F01020408101F"};
    if (g > 26) return;
    const char *s = f[g];
    const float u = H / 7;
    for (int r = 0; r < 7; r++) {
      const auto d = [](char c) { return c <= '9' ? c - '0' : c - 'A' + 10; };
      const int b = d(s[r * 2]) << 4 | d(s[r * 2 + 1]);
      for (int c = 0; c < 5; c++)
        if (b >> (4 - c) & 1) {
          int e = c;
          while (e < 4 && b >> (3 - e) & 1) e++;
          const float x0 = (c - 2.5f) * u, x1 = (e - 1.5f) * u, y = (3 - r) * u;
          m.quad({x0, y - u * .5f, 0}, {x1, y - u * .5f, 0}, {x1, y + u * .5f, 0}, {x0, y + u * .5f, 0});
          c = e;
        }
    }
  }
  static void caliper(Mesh &o, float rr, float W) {
    MB m(&o);
    m.st = S(0xffffff, M_CARPAINT, .35f, ZCAL);
    const float h = W * .5f, r = rr * .70f;
    for (int i = -3; i <= 3; i++) {
      const float a = i * .115f;
      const mat4 X = m.X;
      m.X = X * mQuat(qaxis({0, 0, 1}, a + .35f)) * mTrans({r, 0, h * .06f});
      m.roundBox({0, 0, 0}, {rr * .155f, r * .062f, h * .20f}, .008f);
      m.X = X;
    }
  }
  struct Wheel {
    GpuMesh lod[3], cal;
  };
  static float share(int kind, int size) {  // of the rim in the wheel; the tyre outside stays as large as it is
    const float a = VEH[kind].wheelR < .30f ? .60f : .66f;
    return std::min(.84f, a + (size + 1) * .040f);
  }
  static int inches(int kind, int size) { return (int)roundf(share(kind, size) * VEH[kind].wheelR * 2 / .0254f); }
  static const Wheel &wheel(int kind, const Custom &c) {
    static std::map<int, Wheel> all;
    const VehSpec &s = VEH[kind];
    const int st = c.v[Custom::RIM], size = c.v[Custom::RIMS], wall = c.v[Custom::WALL];
    const auto q = all.try_emplace((((kind * 16 + st) * 8 + size) * 8 + wall));
    Wheel &w = q.first->second;
    if (!q.second) return w;
    const float rr = s.wheelR * share(kind, size), W = s.wheelW * 1.06f;
    for (int l = 0; l < 3; l++) {
      Mesh m;
      rim(m, s.wheelR, W, st, rr, wall, true, l);
      w.lod[l].upload(m);
    }
    Mesh m;
    caliper(m, rr, W);
    w.cal.upload(m);
    return w;
  }

  // ---- things screwed to the body ----
  enum Bolt { WING, SCOOP, RACK, BARS, BARLIT, PIPES, BOLT_N };
  static const GpuMesh &bolt(int kind, Bolt what, int st) {
    static std::map<int, GpuMesh> all;
    const auto q = all.try_emplace((kind * BOLT_N + what) * 8 + st);
    if (!q.second) return q.first->second;
    Mesh o;
    const CarDef d = CarBuild::defOf(kind);
    const BodySkin sh(d);
    const Frame &f = frame(kind);
    Pen k(&o);
    k.hy = 0;
    MB &m = k.m;
    const Finish paint = S(0xffffff, M_CARPAINT, .32f, 3 / 15.f), black = S(0x0b0c0d, M_PLAIN, .22f), satin = S(0x17191b, M_PLAIN, .55f), bright = S(0xced2d6, M_METAL, .14f, 0, .95f);
    const auto top = [&](float x, float z) { return sh.top(x, z); };
    if (what == WING) {
      const float x0 = f.deck || f.bed ? d.plan.back().x + (f.bed ? .03f : .13f) : 0, w = std::min(sh.rimZ(f.deck ? x0 : 0) * .93f, CUT[kind].half.z * .90f);
      const auto foot = [&](float z) { return f.deck || f.bed ? top(x0, z) : sh.roof(.975f, z / d.roofW); };
      if (st == 1 || (st > 1 && !f.deck)) {  // a lip that follows the edge
        const float W = f.deck ? w : f.bed ? .80f : d.roofW * .95f, up = f.deck ? .050f : f.bed ? .035f : .012f, back = f.deck ? .045f : f.bed ? .03f : st > 1 ? .24f : .15f;
        m.st = paint;
        const auto P = [&](float a, float z) {
          const float e = 1 - powf(fabsf(z / W), 4) * .9f;
          const vec3 b = foot(z);
          return b + vec3{lerp(.10f, -back, a), (a * a * up) * e + .004f + .004f * a, 0};
        };
        k.grid(lin(0, 1, 6), lin(-W, W, 24), P);
        m.st = black;
        k.grid(lin(0, 1, 2), lin(-W, W, 24), [&](float a, float z) { return P(1, z) + vec3{.016f * a, -(.014f + up * .72f) * a, 0}; });
      } else {
        const float H = st == 2 ? .15f : .30f, C = st == 2 ? .15f : .24f, W = st == 2 ? w : w * 1.02f, y = top(x0, 0).y + H;
        const auto P = [&](float a, float z, bool low) {  // a wing upside down: flat above, bellied below
          const float t = 4 * a * (1 - a), sag = st == 2 ? .03f * (z / W) * (z / W) : 0;
          return vec3{x0 + C * .55f - C * a, y - sag + C * (.02f + .16f * a * a) - (low ? .020f * t + .008f : 0), z};
        };
        m.st = st == 2 ? paint : S(0x111315, M_PLAIN, .20f);
        k.grid(lin(0, 1, 8), lin(-W, W, 16), [&](float a, float z) { return P(a, z, false); });
        k.grid(lin(0, 1, 8), lin(-W, W, 16), [&](float a, float z) { return P(a, z, true); });
        for (float s : {-1.f, 1.f}) {
          m.st = st == 2 ? paint : black;
          if (st == 3) m.roundBox({x0 + C * .02f, y - .01f, s * (W + .006f)}, {C * .60f, .070f, .005f}, .004f);
          else m.roundBox({x0 + C * .03f, y - .02f, s * W}, {C * .54f, .022f, .010f}, .008f);
          const vec3 b = foot(s * W * .62f), t = P(.45f, s * W * .62f, true);
          m.st = st == 2 ? paint : bright;
          m.roundBox((b + t) * .5f, {st == 2 ? .050f : .040f, (t.y - b.y) * .5f + .006f, st == 2 ? .014f : .006f}, .005f);
        }
      }
    }
    if (what == SCOOP) {
      const float x = lerp(d.A[0].x, d.plan[0].x, .40f), L = st == 1 ? .30f : .36f, W = st == 1 ? .27f : .22f, H = st == 1 ? .050f : .105f;
      const auto P = [&](float a, float b) {
        const float px = x + L * (1 - 2 * a), z = b * W * (1 - .28f * a), rise = powf(std::max(0.f, 1 - powf(fabsf(b), 5)), .6f) * (1 - powf(a, 2.2f));
        return top(px, z) + vec3{0, H * rise + .003f, 0};
      };
      m.st = paint;
      k.grid(lin(0, 1, 12), lin(-1, 1, 18), P);
      m.st = S(0x050506, M_PLAIN, .95f);
      k.grid({0, 1}, lin(-1, 1, 18), [&](float a, float b) { return lerp(P(0, b), top(x + L, b * W) + vec3{0, .003f, 0}, a) - vec3{.004f, 0, 0}; });
      m.st = st == 1 ? satin : bright;
      for (float b : {-.33f, .33f}) m.box((P(0, b) + top(x + L, b * W)) * .5f - vec3{.02f, 0, 0}, {.018f, H * .48f, .003f});
    }
    if (what == RACK) {
      const float a = .16f, b = .86f, z = .86f;
      const auto P = [&](float s, float q) { return sh.roof(s, q); };
      m.st = satin;
      for (float s : {a, b}) {
        const vec3 l = P(s, -z), r = P(s, z), c = P(s, 0);
        const float y = std::max(c.y + .045f, l.y + .075f);
        for (vec3 e : {l, r}) m.roundBox({e.x, (e.y + y) * .5f, e.z}, {.045f, (y - e.y) * .5f + .012f, .020f}, .010f);
        m.st = S(0x8f9498, M_METAL, .30f, 0, .85f);
        m.roundBox({l.x, y, 0}, {.032f, .012f, r.z + .05f}, .010f);
        m.st = satin;
      }
      if (st == 2) {  // a basket on them
        const float y = std::max(P(a, 0).y, P(b, 0).y) + .062f, x0 = P(b, 0).x - .08f, x1 = P(a, 0).x + .08f, w = P(a, z).z * .94f;
        for (float h : {.0f, .11f}) {
          std::vector<vec3> r;
          for (int i = 0; i <= 28; i++) {
            const float t = TAU * i / 28, c = cosf(t), s = sinf(t);
            r.push_back({lerp(x0, x1, .5f + .5f * sgn(c) * powf(fabsf(c), .22f)), y + h, w * sgn(s) * powf(fabsf(s), .22f)});
          }
          m.tube(r, .011f, 6);
          if (h > 0)
            for (int i = 0; i < 28; i += 2) m.cyl(r[i], r[i] - vec3{0, .11f, 0}, .006f, .006f, 5, false);
        }
        for (int i = 0; i < 9; i++) m.box({lerp(x0 + .08f, x1 - .08f, i / 8.f), y, 0}, {.010f, .005f, w * .98f});
      }
    }
    if (what == BARS || what == BARLIT) {
      const vec3 p = sh.roof(.02f, 0), e = sh.roof(.02f, .80f);
      const float y = p.y + .055f, W = e.z;
      if (what == BARS) {
        m.st = satin;
        m.roundBox({p.x, y, 0}, {.030f, .034f, W}, .008f);
        for (float s : {-1.f, 1.f}) m.box({p.x, (e.y + y) * .5f, s * W * .96f}, {.014f, (y - e.y) * .5f + .01f, .010f});
        m.st = S(0xcfd6da, M_METAL, .12f, 0, .7f);
        m.quad({p.x + .0312f, y - .024f, W * .98f}, {p.x + .0312f, y - .024f, -W * .98f}, {p.x + .0312f, y + .024f, -W * .98f}, {p.x + .0312f, y + .024f, W * .98f});
      }
      m.st = what == BARS ? S(0x9aa6ae, M_METAL, .05f, 0, .6f) : S(0xf6f8ff, M_GLOW, .5f, .9f);
      const int n = 18;
      for (int i = 0; i < n; i++)
        for (float r : {-.011f, .011f}) k.turnFlat({p.x + .034f, y + r, lerp(-W * .95f, W * .95f, i / (n - 1.f))}, {0, 0, -.0085f}, {0, .0085f, 0}, 8);
    }
    if (what == PIPES) {
      const float x = d.plan.back().x, y = d.y0 + .045f, r = st == 1 ? .034f : st == 2 ? .055f : .036f, z = CUT[kind].half.z * .60f;
      const auto tip = [&](vec3 p, vec3 ax) {
        m.st = bright;
        k.turn(p, ax, {{r * .8f, .26f}, {r * .84f, .03f}, {r * .84f, 0}, {r, -.004f}, {r, .30f}}, 20);
        m.st = S(0x060606, M_PLAIN, .95f);
        m.cyl(p + ax * .05f, p + ax * .06f, r * .83f, r * .83f, 12);
      };
      if (st < 3)
        for (float s : {-1.f, 1.f})
          for (float g : {-1.f, 1.f}) {
            if (st == 2 && g < 0) continue;
            tip({x - .035f, y, s * (z + (st == 1 ? g * .042f : 0))}, {1, 0, 0});
          }
      else
        for (float s : {-1.f, 1.f}) {  // out of the sills before the rear wheels
          const float sx = d.axR + d.ra + .16f, sz = sh.side(sx, d.yb).z;
          m.st = bright;
          m.cyl({d.axF - d.ra - .1f, d.y0 - .010f, s * (sz - .035f)}, {sx, d.y0 - .010f, s * (sz - .030f)}, r, r, 18);
          tip({sx - .10f, d.y0 - .012f, s * (sz + .012f)}, norm(vec3{1, 0, -s * .38f}));
        }
    }
    CarModel::fit(o, f.fit);
    q.first->second.upload(o);
    return q.first->second;
  }

  // His own letters on a plate of the province.
  static const GpuMesh &plate(const std::string &s) {
    static std::map<std::string, GpuMesh> all;
    const auto q = all.try_emplace(s);
    if (!q.second) return q.first->second;
    Mesh o;
    MB b(&o);
    b.st = S(0x8a8e92, M_METAL, .4f, 0, .7f);
    b.box({0, 0, -.002f}, {.156f, .079f, .002f});
    b.st = S(0xf4f4f0, M_PLAIN, .45f, .01f);
    b.quad({-.1525f, -.076f, .0015f}, {.1525f, -.076f, .0015f}, {.1525f, .076f, .0015f}, {-.1525f, .076f, .0015f});
    const unsigned K = gTown.on ? gTown.ink("plate_ink", 0x1c3f8f) : 0x1c3f8f;
    Kit::shopName(b, gTown.on ? here("NEW YORK") : "NEW YORK", 0, 0, .058f, .0022f, .17f, .022f, K, .01f, false);
    if (gTown.on) Kit::shopName(b, gTown.say("plate_line", "").c_str(), 0, 0, -.062f, .0022f, .19f, .015f, K, .01f, false);
    Kit::shopName(b, s.c_str(), 0, 0, -.002f, .0022f, std::min(.285f, .04f * s.size() + .02f), .078f, K, .01f, false);
    b.st = S(0x3a3a3a, M_METAL, .4f, 0, .6f);
    for (float x : {-.111f, .111f}) b.cyl({x, .060f, .0015f}, {x, .060f, .0035f}, .0055f, .005f, 8);
    q.first->second.upload(o);
    return q.first->second;
  }
  static float lift(int kind, const Custom &c) {  // metres the body stands higher
    static const float h[] = {0, -.025f, -.050f, .05f, .09f};
    const float x = h[c.v[Custom::HEIGHT] % 5];
    return x > 0 && VEH[kind].wheelR < .35f ? x * .5f : x;
  }
  static float film(const Custom &c, int pane) {  // how dark a window is, pane as in Garage::draw: 0 windshield, 1 to 3 rear and fixed sides, 4 and 5 front doors, 6 and 7 rear doors
    static const float t[5][3] = {{0, 0, 0}, {0, 0, .62f}, {0, .52f, .76f}, {0, .82f, .90f}, {.70f, .90f, .94f}};
    return t[c.v[Custom::TINT] % 5][pane == 0 ? 0 : pane == 4 || pane == 5 ? 1 : 2];
  }
};
