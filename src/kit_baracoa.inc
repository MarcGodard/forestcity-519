  // 173 Wharncliffe S. From the shop's outside and store photos (December 2024),
  // the heritage survey (2016) and the 2026 aerial.
  static void baracoaBoard(MB m, float w, float h, bool parking = false) {
    m.st = S(0xe6e5dc, M_METAL, .35f);
    m.box({}, {w * .5f, h * .5f, .052f});
    m.st = S(0x131215, M_PLAIN, .35f);
    m.box({0, 0, .048f}, {w * .5f - .028f, h * .5f - .028f, .009f});
    float y = parking ? h * .125f : 0;
    shopName(m, "BARACOA", 0, 0, y + .05f * w, .064f, .88f * w, .17f * w, 0xffe376, .13f);
    shopName(m, "TOBACCONIST", 0, 0, y - .066f * w, .064f, .64f * w, .078f * w, 0xed3828, .11f);
    if (parking) shopName(m, "PARKING AT REAR", 0, 0, -.34f * h, .064f, .76f * w, .07f * w, 0xffffff);
  }

  void baracoaRoof(MB m, bool fine) {
    const Finish trim = S(0xeee4cd, M_PLAIN, .6f), tile = S(0x726d66, M_ROOF, .8f);
    auto hip = [&](float a, float b, float c, float d, float y, float top) {
      m.st = trim;
      m.bbox({a, y - .2f, c}, {b, y, d});
      m.st = tile;
      const vec3 A{a,y,c}, B{a,y,d}, C{b,y,d}, D{b,y,c};
      float r = std::min(b - a, d - c) * .5f;
      const vec3 L{a + r,top,c + r}, R{b - r,top,d - r};
      m.quad(A, B, L, L);
      m.quad(B, C, R, L);
      m.quad(C, D, R, R);
      m.quad(D, A, L, R);
      if (fine) {
        m.st = S(0x978f81, M_METAL, .55f);
        for (vec3 p : {A,B,C,D}) m.cyl(p, p.x < (a+b)*.5f ? L : R, .041f, .041f, 6);
      }
    };
    hip(-9.91f, .18f, -4.88f, 4.32f, 7.44f, 10.85f);
    m.st = S(0xb06647, M_BRICK, .94f, 0, .94f);
    m.bbox({-8.54f, 8, -1.97f}, {-7.91f, 10.64f, -1.35f});
    m.st = trim;
    m.bbox({-8.59f, 10.52f, -2.02f}, {-7.86f, 10.7f, -1.3f});
    for (float end : {-.99f, -8.73f}) {
      const float s = end > -5 ? 1.f : -1.f;
      m.st = S(0xb3ac94, M_WOOD, .72f);
      m.box({end - s * 1.68f, 8.5f, -.28f}, {1.68f, .91f, 1.46f});
      m.st = S(0x302d28, M_PLAIN, .4f);
      for (float z : {-1.11f, -.28f, .55f}) m.box({end, 8.64f, z}, {.042f, .52f, .363f});
      hip(end - s * 1.68f - 1.92f, end - s * 1.68f + 1.92f, -1.93f, 1.37f, 9.59f, 10.56f);
    }
    if (!fine) return;
    m.st = trim;
    for (float z : {-4.43f,3.88f})
      for (int i = 0; i < 19; ++i) m.box({-9.32f + i * .49f, 7.12f, z}, {.055f,.13f,.34f});
    for (int i = 0; i < 16; ++i) m.box({-.26f, 7.12f, -4.11f + i * .51f}, {.32f,.13f,.055f});
    m.st = S(0xe7dfce, M_METAL, .42f);
    for (float x : {-9.06f, -.7f}) {
      m.cyl({x,.15f,3.82f}, {x,6.93f,3.82f}, .059f,.059f,8);
      m.cyl({x,6.9f,3.82f}, {x,7.27f,4.25f}, .059f,.059f,8);
    }
  }

  // The porch and its two steps fit inside the survey outline.
  void baracoaPorch(MB m, bool fine, Finish brick, Finish stone) {
    const Finish black = S(0x242426,M_PLAIN,.46f), rim = S(0x696762,M_METAL,.39f);
    const Finish ivory = S(0xebdcc2,M_PLAIN,.54f,.044f);
    auto piece = [&](vec3 a, vec3 b, Finish f, int surf) {
      m.st = f;
      m.bbox(a,b);
      if (fine) hold(m,a,b,surf,false);
    };
    piece({-.51f,-.44f,-3.89f},{1.19f,.36f,3.24f},stone,SF_BRICK);
    piece({1.19f,-.35f,-.18f},{1.57f,.18f,1.52f},stone,SF_BRICK);
    piece({-.52f,3.11f,-4},{1.46f,3.64f,3.34f},black,SF_WOOD);
    m.st = rim;
    m.bbox({-.53f,3.61f,-4.06f},{1.54f,3.68f,3.4f});
    m.st = ivory;
    m.bbox({-.5f,3.063f,-3.93f},{1.36f,3.13f,3.25f});
    MB g(&glass);
    g.X = m.X;
    g.st = S(0x485155,M_PANE,.1f,0,.17f);
    for (int i : {0,1}) {
      float z = i ? 3.18f : -3.84f;
      piece({-.49f,-.36f,z-.116f},{1.44f,1.17f,z+.116f},brick,SF_BRICK);
      m.st = black;
      m.box({.47f,1.235f,z},{.996f,.079f,.14f});
      for (float x : {-.432f,.45f,1.34f}) m.box({x,2.18f,z},{.049f,.899f,.077f});
      float a = i ? -.46f : 1.34f, b = i ? 1.34f : -.46f;
      g.quad({a,1.29f,z},{b,1.29f,z},{b,3.1f,z},{a,3.1f,z});
      if (fine) hold(m,{-.48f,1.17f,z-.06f},{1.43f,3.14f,z+.06f},SF_METAL,false);
      float l = i ? 1.42f : -3.94f, r = i ? 3.29f : -.07f;
      piece({1.15f,-.38f,l},{1.45f,1.156f,r},brick,SF_BRICK);
      m.st = black;
      m.bbox({1.112f,1.147f,l},{1.487f,1.31f,r});
      m.bbox({1.23f,2.703f,l},{1.41f,2.766f,r});
      for (int k = 0; k <= (i ? 2 : 4); k++)
        m.box({1.327f,2.19f,lerp(l+.05f,r-.05f,k/(i ? 2.f : 4.f))},{.077f,.898f,.049f});
      g.quad({1.33f,1.28f,r},{1.33f,1.28f,l},{1.33f,3.13f,l},{1.33f,3.13f,r});
      if (fine) hold(m,{1.25f,1.15f,l},{1.418f,3.15f,r},SF_METAL,false);
    }
    // The house wall and the old front sash are still there behind the storm windows.
    piece({-.78f,-.44f,-4.04f},{-.49f,3.54f,-3.54f},brick,SF_BRICK);
    piece({-.78f,-.44f,-3.54f},{-.49f,1.06f,-.42f},brick,SF_BRICK);
    piece({-.78f,2.69f,-3.54f},{-.49f,3.54f,1.42f},brick,SF_BRICK);
    piece({-.78f,-.44f,-.42f},{-.49f,2.69f,-.12f},brick,SF_BRICK);
    piece({-.78f,-.44f,1.42f},{-.49f,3.54f,3.53f},brick,SF_BRICK);
    if (fine) hold(m,{-.72f,1,-3.55f},{-.53f,2.7f,-.42f},SF_METAL,false);
    m.st = ivory;
    for (float z : {-3.5f,-2.49f,-1.48f,-.47f}) m.box({-.54f,1.89f,z},{.087f,.85f,.044f});
    for (float y : {1.067f,2.337f,2.66f}) m.box({-.54f,y,-1.98f},{.111f,.041f,1.62f});
    g.st = S(0x7696a0,M_PANE,.1f,0,.025f);
    g.quad({-.575f,1,-.42f},{-.575f,1,-3.54f},{-.575f,2.69f,-3.54f},{-.575f,2.69f,-.42f});
    for (int i : {0,1}) {
      float x = i ? 1.29f : -.58f, z = 1.386f;
      m.st = i ? black : S(0x65341f,M_WOOD,.54f,.048f);
      m.box({x,2.768f,.65f},{.106f,.111f,.864f});
      for (float w : {-.076f,z}) m.box({x,1.52f,w},{.102f,1.15f,.054f});
      if (i) continue;  // the street door is PR_SHOPDOOR, see Homes::shopDoor
      // Open against the jamb, clear of the next door.
      m.box({x-.625f,.68f,z},{.654f,.312f,.054f});
      m.box({x-.625f,2.56f,z},{.654f,.083f,.054f});
      for (float u : {x-1.253f,x-.04f}) m.box({u,1.728f,z},{.058f,.78f,.054f});
      g.quad({x,.981f,z},{x-1.26f,.981f,z},{x-1.26f,2.5f,z},{x,2.5f,z});
      if (fine) hold(m,{x-1.28f,.36f,z-.05f},{x+.04f,2.67f,z+.05f},SF_WOOD,false);
      m.st = rim;
      m.cyl({x-1.196f,1.284f,z-.138f},{x-1.196f,1.284f,z+.138f},.037f,.037f,8);
    }
    m.st = black;
    m.box({1.45f,3.21f,-.69f},{.056f,.548f,1.991f});
    if (fine) {
      m.st = S(0x52483c,M_CLOTH,.86f);
      m.box({.358f,.37f,.656f},{.682f,.009f,.592f});
      m.st = S(0xffd690,M_GLOW,.4f,.37f);
      m.box({.409f,3.018f,.67f},{.139f,.049f,.139f});
      lights.push_back({xform(m.X,{.41f,2.92f,.65f}),{1.05f,.78f,.5f},2.8f,{0,-1,0},0});
      m.X = m.X * mAt({-.455f,1.92f,2.318f},-PI/2);
      m.st = black;
      m.box({},{.439f,.41f,.052f});
      shopName(m,"HOURS",0,0,.261f,.059f,.56f,.123f,0xffdf98);
      shopName(m,"MON TO SAT",0,0,.079f,.059f,.71f,.079f,0xfff4dc);
      shopName(m,"10 AM TO 6 PM",0,0,-.053f,.059f,.713f,.085f,0xfff4dc);
      shopName(m,"SUN CLOSED",0,0,-.259f,.059f,.664f,.084f,0xfff4dc);
    }
    m.X = g.X * mAt({1.515f,3.21f,-.69f}, -PI/2);
    baracoaBoard(m,3.964f,1.087f);
  }

  void baracoaStore(MB m) {
    const Finish black = S(0x221f1c,M_PLAIN,.46f), cream = S(0xe3d5b9,M_PLAIN,.53f,.071f);
    const Finish walnut = S(0x4b3429,M_WOOD,.41f,.036f), trim = S(0x896e52,M_WOOD,.39f,.046f);
    auto fit = [&](vec3 a, vec3 b, Finish f) {
      m.st = f;
      m.bbox(a,b);
      hold(m,a,b,SF_WOOD,false);
    };
    fit({-8.1f,-.44f,-4.04f},{-.49f,.36f,1.87f},S(0x886d50,M_WOOD,.51f,.048f));
    fit({-8.11f,3.31f,-4.04f},{-.71f,3.51f,1.87f},cream);
    m.st = cream;
    m.bbox({-8.09f,.35f,-4.07f},{-.77f,3.37f,-4.014f});
    m.bbox({-8.09f,.35f,1.832f},{-.77f,3.37f,1.892f});
    m.bbox({-.796f,.35f,1.43f},{-.77f,3.37f,1.87f});
    hold(m, {-2.15f,0,1.86f}, {-.77f,3.49f,2}, SF_WOOD, false);
    // Oak stock boxes behind the glass doors.
    Rng r(173);
    auto casework = [&](float x, float z, float yaw, int n) {
      MB b = m;
      b.X = m.X * mAt({x,0,z},yaw);
      hold(b,{-.502f,.36f,0},{n-.498f,2.747f,.57f},SF_WOOD,false);
      for (int i = 0; i < n; ++i) {
        float u = (float)i;
        b.st = walnut;
        b.box({u,1.54f,.211f},{.499f,1.18f,.211f});
        b.st = S(0x31251f,M_WOOD,.51f,.039f);
        b.box({u,1.576f,.431f},{.464f,1.061f,.013f});
        for (int j = 0; j < 6; j++) {
          float y = .566f + j*.344f;
          b.st = trim;
          b.box({u,y,.463f},{.47f,.018f,.091f});
          const unsigned wood[] = {0x674331,0x896c54,0x9c7658,0x472e29,0x372726,0xbd9f76,0xc3ad89,0x713a2e,0x503324};
          int count = 2 + r.i(3);
          float left = u-.438f;
          for (int k = 0; k < count; ++k) {
            float w = (u+.438f-left)/(count-k);
            if (k+1 < count) w *= r.r(.72f,1.17f);
            float h = r.r(.078f,.207f), a = left+w*.5f;
            Finish oak = S(wood[r.i(9)],M_WOOD,.48f,.045f);
            int boxes = h < .132f && r.chance(.71f) ? 2 : 1;
            for (int q = 0; q < boxes; ++q) {
              float mid = y+.02f+h*(q+.5f);
              b.st = oak;
              b.box({a,mid,.491f},{w*.467f,h*.48f,.066f});
              b.st = walnut;
              b.box({a,mid+h*.258f,.558f},{w*.467f,.003f,.002f});
              b.st = r.chance(.62f) ? S(0xc7b997,M_PLAIN,.78f,.032f) : black;
              if (k%2) b.box({a,mid,.561f},{w*.153f,.016f,.004f});
              else b.box({a-w*.275f,mid,.561f},{.012f,h*.485f,.004f});
            }
            left += w;
          }
        }
      }
    };
    casework(-8.03f,.978f,-PI/2,5);
    casework(-6.675f,1.813f,PI,1);
    casework(-6.675f,-3.982f,0,1);
    // The walk-in cabinet is closed off from the shop floor.
    fit({-5.92f,.36f,-4.02f},{-5.58f,3.34f,-2.43f},S(0x847564,M_STONE,.76f));
    fit({-5.92f,.36f,-.31f},{-5.58f,3.34f,1.85f},S(0x847564,M_STONE,.76f));
    fit({-5.92f,2.68f,-2.43f},{-5.58f,3.34f,-.31f},trim);
    hold(m,{-5.87f,.36f,-2.43f},{-5.72f,2.68f,-.31f},SF_METAL,false);
    m.st = cream;
    for (float z : {-2.439f,-1.37f,-.301f}) m.box({-5.729f,1.52f,z},{.067f,1.167f,.032f});
    for (float y : {.425f,2.63f}) m.box({-5.729f,y,-1.37f},{.074f,.055f,1.079f});
    MB g(&glass);
    g.X = m.X;
    g.st = S(0x678284,M_PANE,.1f,0,.114f);
    g.quad({-5.71f,.44f,-.31f},{-5.71f,.44f,-2.43f},{-5.71f,2.61f,-2.43f},{-5.71f,2.61f,-.31f});
    for (float z : {-1.481f,-1.259f}) m.box({-5.621f,1.43f,z},{.021f,.212f,.018f});
    casework(-5.52f,-3.448f,-PI/2,1);
    casework(-2.84f,1.82f,PI,3);
    for (float z : {-3.51f,.78f}) {
      m.st = walnut;
      m.box({-5.53f,2.32f,z},{.067f,.364f,.259f});
      m.st = cream;
      m.box({-5.458f,2.32f,z},{.008f,.329f,.224f});
      m.st = S(0x744339,M_PLAIN,.48f,.029f);
      m.box({-5.445f,2.32f,z},{.007f,.259f,.188f});
      m.st = trim;
      for (int k = -2; k <= 2; ++k) m.box({-5.43f,2.315f,z+k*.057f},{.009f,.156f-.04f*abs(k),.021f});
    }
    // Framed print of the Thames above the till.
    m.st = walnut;
    m.box({-2.661f,2.59f,-3.963f},{.984f,.469f,.042f});
    m.st = cream;
    m.box({-2.661f,2.59f,-3.919f},{.932f,.42f,.007f});
    m.st = S(0x859396,M_PLAIN,.85f,.034f);
    m.box({-2.661f,2.59f,-3.908f},{.844f,.343f,.006f});
    m.st = S(0x515948,M_PLAIN,.85f,.033f);
    for (int i = 0; i < 35; i++) {
      float h = r.r(.045f,.106f);
      m.box({-3.477f+i*.048f,2.505f+h,-3.898f},{.024f,h,.006f});
    }
    m.st = S(0x463d35,M_PLAIN,.86f,.038f);
    m.box({-2.661f,2.564f,-3.882f},{.846f,.018f,.008f});
    for (int i = 0; i < 4; ++i) {
      float a = -3.50f+i*.42f;
      m.box({a,2.497f,-3.882f},{.018f,.07f,.008f});
      for (int k = 0; k < 6; ++k)
        strut(m,{a+k*.07f,2.586f+sinf(k*PI/6)*.141f,-3.882f},
              {a+(k+1)*.07f,2.586f+sinf((k+1)*PI/6)*.141f,-3.882f},.016f,.012f,true);
    }
    m.st = S(0x524139,M_WOOD,.39f);
    for (float u : {-.108f,.108f})
      for (float w : {-.108f,.108f})
        m.cyl({-4.21f+u*1.24f,.36f,-3.44f+w*1.24f},{-4.21f+u,1.04f,-3.44f+w},.021f,.025f,8);
    m.st = S(0x4f3025,M_PLAIN,.4f);
    m.cyl({-4.21f,1.025f,-3.44f},{-4.21f,1.104f,-3.44f},.216f,.206f,18);
    hold(m,{-4.409f,.36f,-3.64f},{-4.011f,1.104f,-3.24f},SF_WOOD,false);
    fit({-3.864f,.36f,-3.024f},{-1.45f,1.402f,-2.374f},walnut);
    fit({-3.924f,1.402f,-3.086f},{-1.392f,1.471f,-2.319f},trim);
    m.st = black;
    m.box({-1.84f,1.525f,-2.778f},{.216f,.043f,.159f});
    m.box({-1.84f,1.68f,-2.778f},{.16f,.119f,.02f});
    m.st = cream;
    m.box({-1.84f,1.68f,-2.754f},{.14f,.10f,.009f});
    m.st = trim;
    m.box({-3.462f,1.584f,-2.832f},{.21f,.111f,.148f});
    m.st = black;
    m.box({-3.462f,1.604f,-2.681f},{.04f,.028f,.01f});
    m.st = cream;
    for (int i = 0; i < 3; i++) m.box({-3.027f,1.486f+i*.023f,-2.588f},{.135f,.01f,.084f});
    m.st = S(0xa18864,M_PLAIN,.63f,.047f);
    for (int i = 1; i <= 11; i++) m.box({-.625f-.61f*i,3.306f,-1.09f},{.009f,.008f,2.94f});
    for (int i = 1; i <= 9; i++) m.box({-4.41f,3.306f,-4.04f+i*.61f},{3.61f,.008f,.009f});
    for (float x : {-3.316f,-2.089f}) {
      m.st = black;
      m.cyl({x,3.312f,-2.385f},{x,2.915f,-2.385f},.008f,.008f,6);
      m.st = S(0x866846,M_METAL,.36f);
      m.cyl({x,2.974f,-2.385f},{x,2.834f,-2.385f},.054f,.142f,14);
      m.st = S(0xffedcc,M_GLOW,.35f,.68f);
      m.cyl({x,2.84f,-2.385f},{x,2.812f,-2.385f},.123f,.111f,14);
      lights.push_back({xform(m.X,{x,2.672f,-2.405f}),{2.63f,2.243f,1.925f},2.74f,{0,-1,0},0});
    }
    for (float x : {-6.42f,-4.58f,-2.14f}) {
      m.st = S(0xffe2ab,M_GLOW,.39f,.435f);
      for (float z : {-2.51f,-.064f}) m.box({x,3.291f,z},{.148f,.019f,.148f});
      lights.push_back({xform(m.X,{x,3.17f,-1.19f}),{1.65f,1.48f,1.27f},3.66f,{0,-1,0},0});
    }
  }

  void baracoaErie(MB m) {
    // A pediment over the long sash. Meter and conduit run down to the basement.
    m.st = S(0x816551,M_PLAIN,.56f);
    m.box({-6.13f,5.282f,3.886f},{.563f,.061f,.135f});
    m.quad({-6.685f,5.342f,4},{-5.575f,5.342f,4},{-6.13f,5.773f,4},{-6.13f,5.773f,4});
    m.st = S(0x403e3a,M_METAL,.48f);
    for (float x : {-6.744f,-5.516f})
      strut(m,{-6.13f,5.783f,3.928f},{x,5.317f,3.928f},.112f,.087f,true);
    m.st = S(0xb5b3a7,M_METAL,.57f);
    m.cyl({-8.32f,.26f,3.858f},{-8.32f,5.39f,3.858f},.031f,.031f,7);
    m.cyl({-8.32f,4.26f,3.858f},{-7.49f,4.26f,3.858f},.026f,.026f,7);
    m.cyl({-7.49f,4.26f,3.858f},{-7.49f,3.52f,3.858f},.026f,.026f,7);
    m.box({-7.49f,3.41f,3.857f},{.16f,.169f,.095f});
    m.box({-8.32f,1.254f,3.858f},{.21f,.155f,.095f});
    m.cyl({-8.32f,1.254f,3.946f},{-8.32f,1.254f,4.076f},.11f,.094f,12);
    m.st = S(0x39352d,M_PLAIN,.6f);
    m.box({-7.935f,.49f,3.941f},{.037f,.574f,.09f});
    Rng r(1348);
    for (float x : {-8.88f,-6.09f,-5.41f,-4.68f,-1.62f,-.85f}) {
      float h = x < -6 ? .55f : .313f;
      vec3 p{x,h*.72f,4.245f};
      m.st = S(r.chance(.4f) ? 0x586c32 : 0x405633,M_LEAF,.9f,0,1);
      m.ball(p,{.36f,h,.33f},8,5);
      foliage(m,p,{.354f,h,.321f},45,r,.193f,.138f);
    }
    m.st = S(0x573c26,M_PLAIN,.95f);
    m.bbox({-.47f,-.16f,3.32f},{1.45f,.04f,3.92f});
    for (int i = 0; i < 6; ++i) {
      vec3 p{-.274f+i*.295f,.204f,3.625f};
      m.st = S(i%2 ? 0x586e35 : 0x758440,M_LEAF,.86f,0,1);
      foliage(m,p,{.212f,.313f,.21f},36,r,.209f,.103f);
    }
  }

  void townBaracoa(const TownHouse &h, bool fine) {
    MB m = mb();
    m.X = mTrans({RowHouse::x,CURB,RowHouse::z});
    const mat4 house = m.X;
    const Finish brick = S(0xa25f46, M_BRICK, .93f, 0, .86f), stone = S(0xb7aba0, M_STONE, .86f, 0, .45f);
    const Finish black = S(0x242322, M_PLAIN, .46f), trim = S(0xefe8d8, M_PLAIN, .51f);
    const Finish wood = S(0x76513e, M_WOOD, .47f, .038f), white = S(0xf1e8d7, M_PLAIN, .55f, .067f);
    auto block = [&](vec3 a, vec3 b, Finish f, int mat = SF_BRICK) {
      m.st = f;
      m.bbox(a,b);
      if (fine) hold(m,a,b,mat,false);
    };
    block({-9.42f,-.6f,-4.3f}, {-.49f,7.23f,-4.04f}, brick);
    block({-9.42f,-.6f,-4.04f}, {-9.14f,7.23f,3.53f}, brick);
    block({-9.42f,-.6f,3.53f}, {-7.95f,7.23f,3.78f}, brick);
    block({-6.64f,-.6f,3.53f}, {-.49f,7.23f,3.78f}, brick);
    block({-7.95f,2.54f,3.53f}, {-6.64f,7.23f,3.78f}, brick);
    block({-8.27f,-.42f,-4.04f}, {-8.08f,7.21f,1.89f}, white, SF_WOOD);
    block({-9.16f,6.96f,-4.05f}, {-.49f,7.32f,3.54f}, white, SF_WOOD);
    block({-9.16f,3.5f,-4.05f}, {-.49f,3.75f,1.97f}, wood, SF_WOOD);
    block({-1.72f,3.5f,1.95f}, {-.49f,3.75f,3.54f}, wood, SF_WOOD);
    // The bay on the second floor faces the road.
    block({-.77f,3.5f,-4.05f}, {-.49f,7.23f,-2.48f}, brick);
    block({-.77f,3.5f,1.18f}, {-.49f,7.23f,3.54f}, brick);
    block({-.77f,3.5f,-2.48f}, {-.06f,4.36f,1.18f}, black);
    block({-.77f,6.45f,-2.48f}, {-.06f,7.23f,1.18f}, black);
    block({-.77f,4.36f,-2.48f}, {-.06f,6.45f,-2.32f}, black);
    block({-.77f,4.36f,1.02f}, {-.06f,6.45f,1.18f}, black);
    m.st = trim;
    for (int i = 0; i < 4; ++i) m.box({-.138f,5.4f,-2.35f+i*1.133f},{.1f,1.07f,.053f});
    for (float y : {4.37f,5.94f,6.42f}) m.box({-.14f,y,-.65f},{.108f,.047f,1.8f});
    m.box({-.4f,4.34f,-.65f},{.48f,.06f,1.91f});
    MB g(&glass);
    g.X = house;
    g.st = S(0x8ea2ad, M_PANE, .1f, 0, .04f);
    g.quad({-.14f,4.36f,1.05f},{-.14f,4.36f,-2.35f},{-.14f,6.45f,-2.35f},{-.14f,6.45f,1.05f});
    if (fine) hold(m, {-.2f,4.36f,-2.4f},{-.08f,6.45f,1.11f},SF_METAL,false);
    baracoaPorch(m, fine, brick, stone);
    if (fine) baracoaStore(m);
    baracoaRoof(m, fine);
    // Erie Avenue. Two different levels of sash and the stair door.
    m.st = stone;
    m.bbox({-9.42f,-.47f,3.52f}, {-7.95f,.79f,3.81f});
    m.bbox({-6.64f,-.47f,3.52f}, {-.48f,.79f,3.81f});
    auto sash = [&](float x, float y, float w, float h) {
      m.st = black;
      m.box({x,y,3.81f},{w*.5f,h*.5f,.052f});
      m.st = S(0x2c3239,M_METAL,.17f);
      m.box({x,y,3.87f},{w*.5f-.055f,h*.5f-.062f,.015f});
      m.st = trim;
      for (float s : {-1.f,1.f}) m.box({x,y+s*(h*.5f+.05f),3.85f},{w*.5f+.088f,.063f,.134f});
    };
    sash(-8.888f,2.42f,.709f,2.12f);
    sash(-8.49f,5.99f,.88f,1.91f);
    sash(-6.13f,4.25f,.91f,1.97f);
    sash(-2.52f,3.14f,1.04f,.99f);
    sash(-2.55f,.48f,.99f,.53f);
    m.st = trim;
    m.box({-7.295f,2.64f,3.89f},{.88f,.12f,.26f});
    for (float x : {-7.96f,-6.63f}) m.box({x,1.29f,3.77f},{.048f,1.25f,.091f});
    if (fine) {
      for (int k : {PR_ENTRY, PR_SHEER}) {
        vec3 p = xform(house, k == PR_ENTRY ? vec3{-7.295f,.14f,3.705f} : vec3{-.29f,4.36f,-.65f});
        p.y += h.base - gTown.lift(p);
        prop(k, p);
      }
      vec3 p = xform(house, {1.29f,.36f,.655f});
      p.y += h.base - gTown.lift(p);
      prop(PR_SHOPDOOR, p, PI/2);
    } else {
      m.st = S(0x28312c,M_PLAIN,.52f);
      m.box({-7.295f,1.33f,3.705f},{.63f,1.2f,.04f});
      m.st = S(0xa19580,M_CLOTH,.73f,.075f);
      m.box({-.29f,5.4f,-.65f},{.04f,1.04f,1.68f});
    }
    m.X = house * mTrans({-1.86f,5.99f,3.89f});
    baracoaBoard(m, 2.06f,1.23f,true);
    m.X = house;
    if (fine) {
      sideFlight(m);
      upperFloor(m);
      baracoaErie(m);
    }
    // The roadside blade reads both ways along Wharncliffe.
    m.X = house * mTrans({1.58f,0,0});
    block({.27f,-.6f,3.87f},{.45f,3.86f,4.05f},black,SF_METAL);
    m.st = black;
    m.box({1.22f,3.73f,3.96f},{.9f,.132f,.088f});
    for (int i : {0,1}) {
      m.X = house * mAt({2.88f,2.96f,3.96f}, i*PI);
      baracoaBoard(m,1.66f,1.21f);
      shopName(m, "173 WHARNCLIFFE", 0,0,.767f,.098f,1.46f,.15f,0xffffff,.1f);
    }
  }
