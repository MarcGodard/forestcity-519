// ============================================================================
//  7a'. CUSTOM PARTS
//     The rims a custom shop bolts on, made when a car first shows them and
//     then shared by all, by make, size and tyre. And rows(): how the numbers
//     of one Custom become what coat() in the scene shader reads.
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
  };
  static const Frame &frame(int k) {
    static Frame all[VK_N];
    Frame &f = all[k];
    if (f.on) return f;
    f.on = true;
    const CarDef d = CarBuild::defOf(k);
    const vec3 g = gTown.on ? gFit[k] : vec3{1, 1, 1};
    const float nose = d.plan[0].x, tail = d.plan.back().x;
    f.S = {spl(d.sh, nose) * g.y, spl(d.sh, d.A[0].x) * g.y, spl(d.sh, d.C[0].x) * g.y, d.yb * g.y};
    f.X = {nose * g.x, d.A[0].x * g.x, d.C[0].x * g.x, CUT[k].half.z * .97f * g.z};
    f.E = {tail * g.x, d.C[2].x * g.x, (CUT[k].half.z + .012f) * g.z, VEH[k].door.x + .02f};
    return f;
  }
  static bool takes(int k) {
    switch (k) {
      case VK_SEDAN: case VK_COMPACT: case VK_SPORT: case VK_MUSCLE: case VK_SUV: case VK_LIMO: case VK_VAN: case VK_CROSS: case VK_PICKUP: case VK_SALOON: case VK_HATCH: case VK_MINIVAN: return true;
    }
    return false;
  }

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
    const auto part = [&](int i, int c_) {
      const bool m = c_ >= Custom::METALS;
      put(i, m ? lerp(lin(Custom::colour(c_)), vec3{.002f, .002f, .002f}, burnt) : ink(c_), burnt > .5f ? 5.f : m ? 6.f : c_ >= 5 && c_ <= 7 ? 4.f : 0.f);
    };
    if (!v[Custom::RIMC]) put(10, vec3{.42f, .44f, .46f} * (1 - burnt), 6);
    else part(10, v[Custom::RIMC]);
    part(11, v[Custom::CALIPER] ? v[Custom::CALIPER] : 4);
    q[12] = CustomArt::art[0], q[13] = CustomArt::art[1];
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
      const float a = wall == 1 ? .30f : wall == 2 ? .52f : .44f, b = wall == 1 ? .74f : wall == 2 ? .57f : .62f, z = h * 1.028f;  // broad white, thin red
      const auto at = [&](float q) { return vec2{rr + t * q, q < .45f ? lerp(h * .84f, h * 1.02f, q / .45f) + .0025f : lerp(h * 1.02f, h * .97f, (q - .45f) / .39f) + .0025f}; };
      {
        m.st = S(wall == 1 ? 0xe9e7df : 0xb3201c, M_PLAIN, .8f);
        k.in = false;
        turn({at(b), at((a + b) * .5f), at(a)}, seg);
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

};
