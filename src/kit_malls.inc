// Part of Kit. M_INDOOR uses the light of the ceiling, out of the weather.
  static Finish insideMall(unsigned c, float glow = 0, float surface = 0) { return S(c, M_INDOOR, .4f, glow, surface); }
#include "kit_white_market.inc"
#include "kit_white_home.inc"
#include "kit_mall_goods.inc"
#include "kit_mall_service.inc"
  void mallProp(int k) {
    MB m = mb();
    const Finish metal = insideMall(0x484744), oak = insideMall(0xbb8251, 0, 1), white = insideMall(0xfaf2dc);
    if (k >= PR_RACK && k < PR_GRILLE) {
      MB shade(&glass);
      float x = PROPS[k].r + .47f, z = (k == PR_DINING || k == PR_CAFE) ? 1.41f : .93f;
      shade.st = S(0x100d0b, M_PANE, .1f, 0, 1);
      shade.quadUV({-x, .023f, z}, {x, .023f, z}, {x, .023f, -z}, {-x, .023f, -z}, {-1, -1, 1, 1});
    }
    if (k >= PR_SHOES && k < PR_CAFE) return mallShelf(m, k);
    if (k == PR_GRILLE) {
      m.st = metal;
      for (int i = 0; i <= 12; i++) m.box({0, .036f + i * .244f, 0}, {.7f, .014f, .022f}, 3);
      for (int i = -3; i <= 3; i++) m.box({.2f * i, 1.5f, 0}, {.009f, 1.5f, .015f}, 12);
      m.st = S(0x9b9da2, M_FENCE, .35f);
      m.quad({-.7f, 0, 0}, {.7f, 0, 0}, {.7f, 3, 0}, {-.7f, 3, 0});
      solidBox({-.7f, 0, -.04f}, {.7f, 3, .04f}, SF_METAL, true);
    } else if (k == PR_DISPLAY) {
      m.st = metal;
      m.box({0, .045f, 0}, {.71f, .045f, .045f});
      m.box({.7f, 1.5f, 0}, {.014f, 1.5f, .018f});
      // A safety stripe makes intact glass visible against a dark interior.
      m.st = insideMall(0xb8bfc1);
      m.box({0, 1.14f, 0}, {.19f, .018f, .004f}, 15);
      m.out = &glass;
      m.st = S(0xb2cfda, M_PANE, .1f, 0, .92f);
      m.quad({-.71f, .08f, 0}, {.71f, .08f, 0}, {.71f, 3, 0}, {-.71f, 3, 0});
      solidBox({-.71f, 0, -.04f}, {.71f, 3, .04f}, SF_METAL, true);
    } else if (k == PR_CAFE) {
      m.st = insideMall(0x656667);
      m.cyl({0, 0, 0}, {0, .046f, 0}, .28f, .21f, 12);
      m.cyl({0, .04f, 0}, {0, .73f, 0}, .052f, .052f, 8);
      m.cyl({0, .718f, 0}, {0, .766f, 0}, .461f, .461f, 20);
      m.st = insideMall(0x969b91);
      m.cyl({0, .765f, 0}, {0, .773f, 0}, .452f, .452f, 20);
      for (float s : {-1.f, 1.f}) {
        m.X = mAt({0, 0, s * .65f}, s < 0 ? PI : 0);
        m.st = insideMall(0x9a9d98);
        for (float x : {-.2f, .2f}) {
          for (float z : {-.16f, .16f}) strut(m, {x, 0, z * 1.27f}, {x, .45f, z}, .02f, .02f);
          m.box({x, .63f, .192f}, {.012f, .21f, .012f});
        }
        m.st = insideMall(0x707875);
        m.box({0, .448f, 0}, {.226f, .022f, .214f});
        m.box({0, .718f, .193f}, {.224f, .146f, .019f});
        m.st = metal;
        m.box({0, .817f, .214f}, {.061f, .012f, .002f});
      }
      solidBox({-.47f, 0, -.86f}, {.47f, .84f, .86f}, SF_METAL);
    } else if (k == PR_DINING) {
      m.st = white;
      m.box({0, .754f, 0}, {.55f, .023f, .39f});
      m.st = metal;
      m.cyl({0, .03f, 0}, {0, .74f, 0}, .056f, .058f, 7);
      m.cyl({0, 0, 0}, {0, .06f, 0}, .31f, .13f, 10);
      for (float s : {-1.f, 1.f}) {
        m.X = mAt({0, 0, s * .65f}, s < 0 ? PI : 0);
        m.st = metal;
        m.box({0, .22f, 0}, {.03f, .22f, .04f});
        m.box({0, .09f, -.29f}, {.035f, .035f, .30f});
        m.st = insideMall(0xb4663c);
        m.roundBox({0, .448f, 0}, {.23f, .026f, .212f}, .023f);
        m.roundBox({0, .656f, .207f}, {.224f, .17f, .024f}, .022f);
        m.st = insideMall(0x64301e);
        m.box({0, .737f, .23f}, {.062f, .013f, .002f});
      }
      solidBox({-.54f, 0, -.85f}, {.54f, .81f, .85f}, SF_WOOD);
    } else if (k == PR_LOUNGE) {
      m.st = metal;
      m.box({0, .11f, 0}, {.82f, .11f, .32f});
      m.st = insideMall(0x958171);
      m.box({0, .52f, -.37f}, {.91f, .35f, .12f});
      for (float s : {-1.f, 1.f}) {
        m.box({s * .84f, .39f, .09f}, {.1f, .23f, .38f});
        m.st = insideMall(0xbfac98);
        m.roundBox({s * .37f, .333f, .09f}, {.366f, .13f, .38f}, .05f);
      }
      solidBox({-.94f, 0, -.48f}, {.94f, .82f, .48f}, SF_WOOD);
    } else if (k == PR_KIOSK) {
      m.st = oak;
      m.box({0, .53f, 0}, {1.22f, .51f, .58f});
      m.st = white;
      m.box({0, 1.04f, 0}, {1.29f, .045f, .66f});
      m.st = metal;
      for (float s : {-1.f, 1.f}) m.box({1.14f * s, 1.59f, -.51f}, {.037f, .55f, .037f});
      m.box({0, 2.18f, -.47f}, {1.29f, .17f, .11f});
      shopName(m, "MOBILE & REPAIRS", 0, 0, 2.18f, -.345f, 2.32f, .24f, 0xfff9eb, .26f);
      for (int i = 0; i < 9; i++) {
        float x = (i - 4) * .21f;
        m.st = metal;
        m.box({x, 1.19f, .12f}, {.057f, .11f, .023f});
        m.st = insideMall(i % 3 ? 0x43abde : 0xe4b43e, .14f);
        m.box({x, 1.2f, .145f}, {.047f, .086f, .004f});
      }
      solidBox({-1.25f, 0, -.62f}, {1.25f, 1.36f, .62f}, SF_WOOD);
    } else if (k == PR_RACK || k == PR_DENIM) {
      m.st = metal;
      m.box({0, 1.47f, 0}, {.79f, .02f, .02f});
      for (float s : {-1.f, 1.f}) {
        m.box({s * .72f, .74f, 0}, {.018f, .73f, .018f});
        m.box({s * .72f, .06f, 0}, {.033f, .032f, .34f});
      }
      static const unsigned cloth[] = {0x872539,0xce6961,0xdca0a2,0xf7e8ce,0x485844,0x303238,0x1e283a,0x33466a,0x476793,0x809ab2,0x373333,0x9b7046};
      for (int i = 0; i < 18; i++) {
        float x = .075f * (i - 8.5f), y = .35f + .16f * sinf(i * .7f);
        m.st = oak;
        m.box({x, 1.41f, 0}, {.014f, .074f, .018f});
        m.st = insideMall(cloth[i / 3 + (k == PR_RACK ? 0 : 6)]);
        if (k == PR_DENIM) {
          for (float s : {-1.f, 1.f}) m.box({x, .69f + y * .5f, s * .105f}, {.033f, .69f - y * .5f, .093f});
          m.box({x, 1.157f, 0}, {.035f, .181f, .208f});
          m.st = insideMall(0xbe9872);
          m.box({x, 1.28f, .209f}, {.023f, .039f, .003f});
        } else {
          m.box({x, .634f + y * .5f, 0}, {.034f, .634f - y * .5f, .21f});
          for (float s : {-1.f, 1.f}) {
            strut(m, {x, 1.288f, s * .155f}, {x, .992f, s * .293f}, .05f, .074f);
            strut(m, {x, 1.345f, 0}, {x, 1.242f, s * .193f}, .06f, .117f);
          }
          m.st = insideMall(0xf4eacc);
          m.box({x, 1.335f, 0}, {.034f, .035f, .062f});
        }
      }
      solidBox({-.76f, 0, -.305f}, {.76f, 1.45f, .305f}, SF_METAL);
    } else {
      if (k == PR_STOCK) return mallCartons(m);
      m.st = oak;
      m.box({0, .32f, 0}, {.87f, .32f, .35f});
      m.st = white;
      m.box({0, .66f, 0}, {.885f, .025f, .38f});
      for (int i = -3; i <= 3; i++) {
        float x = i * .215f;
        m.st = insideMall(i % 2 ? 0x943b44 : 0x453953);
        m.box({x, .733f, 0}, {.089f, .048f, .17f}, 4);
        m.st = insideMall(0x262533);
        m.box({x, .817f, 0}, {.081f, .037f, .126f});
        m.st = insideMall(i % 2 ? 0xffd46c : 0xdfe5f1, .16f);
        for (int j = 0; j < 12; j++) {
          float a = j * TAU / 12;
          m.ball({x + .054f * cosf(a), .864f, .07f * sinf(a)}, {.011f, .012f, .015f}, 4, 3);
        }
      }
      MB top(&glass);
      top.st = S(0xc1d3dd, M_PANE, .1f, 0, .91f);
      top.quad({-.89f, .96f, .36f}, {.89f, .96f, .36f}, {.89f, .96f, -.36f}, {-.89f, .96f, -.36f});
      m.st = insideMall(0xd0ba8d, .12f);
      for (float z : {-.35f, .35f}) m.box({0, .96f, z}, {.89f, .014f, .015f});
      for (float s : {-1.f, 1.f}) m.box({s * .86f, .8f, 0}, {.02f, .16f, .36f});
      solidBox({-.88f, 0, -.38f}, {.88f, .98f, .38f}, SF_WOOD);
    }
  }
  void mallGrille(const MB &m, float x, float w, int hours) {
    int n = std::max(1, (int)roundf(w / 1.4f));
    for (int i = 0; i < n; i++) {
      Prop q;
      q.kind = PR_GRILLE;
      q.p = xform(m.X, {x + w * ((i + .5f) / n - .5f), 0, .16f});
      q.yaw = atan2f(m.X.m[2], m.X.m[0]);
      q.size.x = w / (1.4f * n);
      q.tag = hours;
      props.push_back(q);
    }
  }
  static int mallGoods(char c, int i) {
    switch (c | 32) {
      case 'c': return i % 3 == 0 ? PR_FOLDED : i % 2 ? PR_RACK : PR_DENIM;
      case 's': return i % 3 ? PR_SHOES : PR_RACK;
      case 'h': return PR_SHOES;
      case 'x': case 'n': return PR_CARE;
      case 'g': return i % 3 ? PR_BOOKS : PR_STOCK;
      case 'e': return PR_PHONES;
      case 'u': return i % 3 ? PR_LOUNGE : PR_KITCHEN;
      case 'p': return PR_KITCHEN;
      case 'j': return PR_SHOWCASE;
      case 'o': return PR_LOUNGE;
      default: return PR_STOCK;
    }
  }
  void mallWall(const Mall &p, vec2 a, vec2 b, Finish f) {
    float w = len(a - b) * p.scale;
    if (w < .01f) return;
    MB m = mb();
    m.X = p.along(a, b);
    m.st = f;
    vec3 lo{-.035f, 0, -.08f}, hi{w + .035f, p.roof, .08f};
    m.bbox(lo, hi, 12);
    hold(m, lo, hi, SF_BRICK, false);
    m.st = insideMall(0x60574d);
    m.bbox({0, 0, -.09f}, {w, .114f, .09f}, 4);
    m.out = &glass;
    m.st = S(0x100d0b, M_PANE, .1f, 0, 1);
    m.quadUV({0, .021f, .51f}, {w, .021f, .51f}, {w, .021f, -.51f}, {0, .021f, -.51f}, {0, -1, 0, 1});
  }
  void mallPlants(MB m, float x, float z, float a) {
    m.st = insideMall(0xb48c6b, 0, 1);
    m.box({x, .315f, z}, {a, .315f, .29f});
    hold(m, {x - a, 0, z - .29f}, {x + a, .68f, z + .29f}, SF_WOOD);
    m.st = insideMall(0x34291e);
    m.box({x, .628f, z}, {a - .05f, .014f, .26f});
    Rng r(int(171 + a * 50));
    for (float f = -a + .18f; f < a; f += .24f) {
      for (int i = 0; i < 26; i++) {
        vec3 u{r.r(-.19f, .19f), r.r(.13f, .46f), r.r(-.32f, .32f)};
        vec3 o{x + f, .64f, z}, side = norm(cross(u, {0, 1, 0})) * r.r(.024f, .063f);
        vec3 b = o + u * .47f + vec3{0, .065f, 0};
        m.st = insideMall(i % 3 ? i % 2 ? 0x507039 : 0x345523 : 0x819543);
        m.quad(o, b + side, o + u, b - side);
      }
    }
  }
#include "kit_mall_menu.inc"
  void mallKitchen(MB m, const Fascia &f, float w, float a, const Mall::Menu &menu) {
    const Finish steel = insideMall(0x969896), ivory = insideMall(0xfff2d3), dark = insideMall(0x222325);
    float x = a + (w - a) * .5f;
    m.st = insideMall(f.bg);
    m.box({x - .1f, .45f, .009f}, {(w - a) * .5f - .17f, .32f, .02f});
    if (menu.kind == Mall::WOK || menu.kind == Mall::CAFE) {
      m.st = insideMall(menu.kind == Mall::CAFE ? 0x573d2f : 0x46362c, 0, 1);
      for (float u = a + .12f; u < w - .30f; u += .154f)
        m.box({u, .45f, .034f}, {.059f, .34f, .011f}, 28);
    } else if (menu.kind == Mall::CHICKEN || menu.kind == Mall::BURGERS || menu.kind == Mall::SUBS) {
      m.st = insideMall(menu.colour);
      for (int j = 0; j < 4; j++)
        m.box({x - .1f, .235f + j * .145f, .031f}, {(w - a) * .5f - .21f, .065f, .003f}, 31);
    }
    m.st = insideMall(f.trim, .15f);
    m.box({x - .1f, .88f, .03f}, {(w - a) * .5f - .16f, .024f, .027f});
    m.st = steel;
    m.box({w * .5f, .5f, -2.79f}, {w * .41f, .5f, .35f});
    hold(m, {w * .09f, 0, -3.1f}, {w * .91f, 1, -2.46f}, SF_METAL);
    m.box({w * .5f, 2.88f, -2.82f}, {w * .48f, .14f, .23f});
    for (float u : {.17f, .83f}) m.box({w * u, 3.516f, -2.82f}, {.029f, .501f, .029f}, 12);
    m.st = insideMall(menu.kind == Mall::CAFE ? 0x72442e : 0x777976);
    m.box({w * .58f, 1.34f, -3.028f}, {w * .235f, .344f, .025f}, 12);
    for (float u : {.361f, .799f}) m.box({w * u, 1.34f, -2.686f}, {.017f, .344f, .025f}, 12);
    m.st = insideMall(0xfff8eb, .67f);
    m.box({w * .5f, 2.74f, -2.58f}, {w * .425f, .031f, .04f});
    for (float z : {-2.41f, -.24f}) {
      m.st = dark;
      float t = z < -1 ? .68f : a + .24f;
      m.box({t, 1.29f, z}, {.25f, .28f, .08f});
      if (z < -1) {
        for (int i = 0; i < 4; i++) {
          m.st = insideMall(i % 2 ? 0x4397aa : 0xcd5246, .11f);
          m.box({t - .177f + .118f * i, 1.46f, z + .092f}, {.047f, .067f, .016f});
        }
      } else {
        m.st = insideMall(0x26414e, .07f);
        m.box({t, 1.31f, z + .081f}, {.209f, .129f, .006f});
        m.st = insideMall(0xafdfe4, .22f);
        for (int i = 0; i < 3; i++) {
          m.box({t - .071f, 1.386f - i * .041f, z + .091f}, {.102f - i * .014f, .007f, .003f}, 31);
          m.box({t + .116f, 1.386f - i * .041f, z + .091f}, {.038f, .007f, .003f}, 31);
        }
        m.st = insideMall(0x72c8aa, .17f);
        m.box({t, 1.232f, z + .092f}, {.185f, .02f, .004f}, 31);
      }
    }
    bool drinks = menu.kind == Mall::CAFE;
    if (drinks || menu.kind == Mall::CANDY || menu.kind == Mall::SCOOPS || menu.kind == Mall::WOK) {
      float u = w - .63f;
      m.st = dark;
      m.box({u, 1.135f, -.29f}, {.155f, .084f, .125f});
      m.st = ivory;
      m.box({u, 1.233f, -.29f}, {.086f, .024f, .103f});
      for (int j = 0; j < 7; j++) {
        float x0 = u - .22f + j * .013f;
        m.cyl({x0, 1.16f, -.26f}, {x0 - .031f + j * .009f, 1.39f - .021f * (j % 3), -.26f}, .005f, .005f, 4);
      }
      m.st = insideMall(menu.colour);
      m.cyl({u - .18f, 1.05f, -.26f}, {u - .18f, 1.23f, -.26f}, .057f, .063f, 7);
    } else for (int i = 0; i < 3; i++) {
      m.st = i == 0 ? ivory : insideMall(i == 1 ? 0x9b3027 : 0xce9541);
      float u = w - .47f - i * .135f;
      m.cyl({u, 1.054f, -.2f}, {u, 1.228f, -.2f}, .052f, .048f, 7);
      m.cyl({u, 1.228f, -.2f}, {u, 1.285f, -.2f}, .046f, .012f, 7);
    }
    if (w < 3.9f) return;
    m.st = dark;
    m.box({w * .58f, 1.11f, -2.73f}, {w * .22f, .11f, .233f});
    m.st = steel;
    m.box({w * .58f, 1.61f, -2.73f}, {w * .236f, .076f, .29f});
    for (int j = -2; j <= 2; j++) {
      float x0 = w * (.58f + j * .08f);
      m.st = dark;
      m.box({x0, .55f, -2.42f}, {.033f, .19f, .041f});
      m.st = insideMall(j ? 0xffdeb4 : 0xe54222, .31f);
      m.box({x0, 1.094f, -2.492f}, {.037f, .025f, .009f});
    }
    m.st = insideMall(0xffdf93, .51f);
    m.box({w * .58f, 1.53f, -2.57f}, {w * .197f, .016f, .05f});
    for (int j = 0; j < 7; j++) {
      m.st = ivory;
      m.cyl({1.26f, 1.02f + j * .06f, -2.59f}, {1.26f, 1.11f + j * .06f, -2.59f}, .053f, .074f, 8);
    }
    if (drinks) {
      float u = w * .58f;
      m.st = dark;
      m.box({u, 1.343f, -2.8f}, {.62f, .194f, .21f});
      for (float s : {-.38f, 0.f, .38f}) {
        m.st = steel;
        m.cyl({u + s, 1.44f, -2.467f}, {u + s, 1.58f, -2.467f}, .054f, .06f, 6);
        m.st = dark;
        m.box({u + s + .077f, 1.469f, -2.433f}, {.087f, .018f, .018f});
        m.st = ivory;
        m.cyl({u + s, 1.22f, -2.55f}, {u + s, 1.33f, -2.55f}, .049f, .066f, 7);
      }
      for (float s : {-.26f, .24f}) {
        m.st = insideMall(s < 0 ? 0x583f35 : 0x392920);
        m.cyl({u + s, 1.67f, -2.78f}, {u + s, 1.817f, -2.78f}, .066f, .13f, 8);
        m.st = dark;
        m.box({u + s, 1.822f, -2.78f}, {.14f, .016f, .14f});
      }
    } else {
      // Orders clipped along the pass.
      for (int i = 0; i < 4; i++) {
        float u = w * .427f + i * .117f;
        m.st = ivory;
        m.box({u, 1.516f, -2.428f}, {.046f, .083f + .014f * (i % 3), .004f});
        m.st = dark;
        m.box({u, 1.61f, -2.415f}, {.014f, .025f, .008f});
      }
    }
    if (menu.kind == Mall::DOGS) {
      m.st = steel;
      m.box({x, 1.108f, -.38f}, {.52f, .056f, .25f});
      for (int j = -4; j <= 4; j++) {
        float u = x + j * .105f;
        m.st = dark;
        m.cyl({u, 1.159f, -.617f}, {u, 1.159f, -.147f}, .046f, .046f, 6);
        if (j % 3 == 0) continue;
        m.st = insideMall(0xba5d32);
        m.cyl({u - .05f, 1.209f, -.51f}, {u - .05f, 1.209f, -.253f}, .029f, .029f, 7);
      }
      return;
    }
    if (menu.kind == Mall::BURGERS || menu.kind == Mall::CHICKEN || menu.kind == Mall::GRILL) {
      m.st = dark;
      m.box({x, 1.068f, -.38f}, {.73f, .015f, .268f});
      for (int j = -1; j <= 1; j++) {
        float u = x + .413f * j;
        m.st = insideMall(menu.colour);
        m.box({u, 1.126f, -.317f}, {.147f, .048f, .122f});
        m.st = ivory;
        m.box({u, 1.194f, -.317f}, {.153f, .024f, .124f});
        m.cyl({u + .09f, 1.08f, -.536f}, {u + .09f, 1.28f, -.536f}, .047f, .065f, 8);
        m.st = insideMall(menu.colour);
        m.cyl({u + .09f, 1.15f, -.536f}, {u + .09f, 1.22f, -.536f}, .054f, .06f, 8);
      }
      return;
    }
    if (menu.kind == Mall::PITA) {
      m.st = steel;
      m.box({w - .68f, 1.51f, -2.53f}, {.29f, .5f, .07f});
      m.st = insideMall(0xff7031, .65f);
      for (float d : {-.2f, .2f}) m.box({w - .68f + d, 1.51f, -2.45f}, {.045f, .35f, .02f});
      m.st = insideMall(0x84432b);
      m.cyl({w - .68f, 1.11f, -2.24f}, {w - .68f, 1.87f, -2.24f}, .128f, .208f, 10);
      m.st = steel;
      m.cyl({w - .68f, 1.f, -2.24f}, {w - .68f, 2.f, -2.24f}, .015f, .015f, 6);
    }
    m.st = steel;
    m.box({x, 1.15f, -.46f}, {.69f, .10f, .29f});
    m.st = dark;
    for (float s : {-.68f, .68f}) m.box({x + s, 1.35f, -.37f}, {.018f, .30f, .024f});
    m.box({x, 1.65f, -.36f}, {.7f, .02f, .29f});
    m.st = insideMall(0xffdc89, .61f);
    m.box({x, 1.61f, -.24f}, {.66f, .023f, .034f});
    const unsigned gelato[] = {0x996356, 0xf8dd98, 0xffadb3, 0xa4be7b, 0xf6efe5, 0xe5ad92};
    const unsigned salad[] = {0x9ac04e, 0xd35338, 0xf2cf69, 0x7c9f53, 0xe8dbba, 0x943932};
    for (int i = 0; i < 12; i++) {
      float u = x - .56f + i % 6 * .223f, z = -.58f + .23f * (i / 6);
      if (menu.kind == Mall::SCOOPS) {
        m.st = insideMall(gelato[i % 6]);
        m.ball({u, 1.277f, z}, {.105f, .051f, .102f}, 7, 4);
      } else if (menu.kind == Mall::CANDY || menu.kind == Mall::CAFE) {
        m.st = insideMall(i % 3 == 0 ? 0xf8d2b0 : i % 2 ? 0xa46035 : 0x512a1d);
        float h = menu.kind == Mall::CANDY ? .045f : .082f;
        m.cyl({u, 1.25f, z}, {u, 1.25f + h, z}, h * .88f, h, 7);
        m.ball({u, 1.25f + h, z}, {h, h * .46f, h}, 7, 4);
      } else {
        m.st = dark;
        m.box({u, 1.27f, z}, {.105f, .024f, .103f});
        m.st = insideMall(menu.kind == Mall::WOK ? (i % 2 ? 0xe5b96b : 0x894124) : salad[i % 6]);
        m.box({u, 1.295f, z}, {.094f, .018f, .091f});
        if (i % 3) {
          m.st = steel;
          m.cyl({u, 1.31f, z}, {u + .08f, 1.439f, z - .13f}, .009f, .009f, 5);
        }
      }
    }
    m.st = S(0xccdddd, M_PANE, .12f, 0, .91f);
    m.out = &glass;
    m.quad({x - .68f, 1.09f, -.1f}, {x + .68f, 1.09f, -.1f}, {x + .68f, 1.64f, -.1f}, {x - .68f, 1.64f, -.1f});
  }
  void mallWindow(MB m, const Fascia &f, char trade, float w, int panels) {
    float x = .88f;
    if (!panels) return;
    bool fashion = trade == 'c' || trade == 'h', bright = f.font % 2;
    bool sale = bright && f.font == 3;
    float z = -.46f;
    m.st = insideMall(bright ? 0xd63b35 : f.bg);
    m.box({w - x, 1.66f, z}, {.482f, .72f, .03f});
    shopName(m, sale ? "SALE" : fashion ? "NEW" : trade == 'e' ? "UPGRADE" : "IN STORE", 3, w - x, 2.05f, z + .035f, .85f, .23f, bright ? 0xfff3cc : f.fg, .12f);
    shopName(m, sale ? "HALF PRICE" : fashion ? "SEASON" : "TODAY", 0, w - x, 1.69f, z + .038f, .85f, .22f, bright ? 0xffffff : f.fg, .16f);
    m.st = insideMall(bright ? 0xffedd3 : f.fg);
    m.box({w - x, 1.47f, z + .034f}, {.39f, .009f, .002f});
    shopName(m, f.name, f.font, w - x, 1.28f, z + .035f, .81f, .105f, bright ? 0xffffff : f.fg);
    m.st = insideMall(0xeeeeea);
    m.box({w - x, .51f, z}, {.023f, .51f, .028f});
    m.box({w - x, .08f, z}, {.36f, .08f, .225f});
    hold(m, {w - x - .48f, 0, z - .1f}, {w - x + .48f, 2.38f, z + .09f}, SF_METAL);
    MB reverse = on(m.X, {w - x, 0, z - .04f}, {0, 0, -1});
    shopName(reverse, f.name, f.font, 0, 1.66f, 0, .79f, .3f, bright ? 0xffedd3 : f.fg);
    if (!fashion) return;
    m.box({x, .18f, z}, {.559f, .18f, .31f});
    hold(m, {x - .56f, 0, z - .31f}, {x + .56f, 1.98f, z + .31f}, SF_WOOD);
    for (float s : {-1.f, 1.f}) {
      m.st = insideMall(bright ? 0x424960 : 0x393437);
      m.cyl({x + .118f * s, .4f, z}, {x + .091f * s, 1.28f, z}, .058f, .102f, 7);
      m.st = insideMall(f.trim);
      m.cyl({x + .227f * s, 1.28f, z}, {x + .183f * s, 1.78f, z}, .047f, .079f, 7);
      m.st = insideMall(0xdfd5c3);
      m.box({x + .118f * s, .414f, z + .05f}, {.063f, .054f, .128f});
      m.cyl({x + .231f * s, 1.15f, z}, {x + .227f * s, 1.28f, z}, .034f, .044f, 6);
    }
    m.st = insideMall(f.trim);
    m.cyl({x, 1.195f, z}, {x, 1.805f, z}, .16f, .203f, 8);
    m.st = insideMall(0xdfd5c3);
    m.cyl({x, 1.8f, z}, {x, 1.955f, z}, .064f, .062f, 7);
    m.ball({x, 1.993f, z}, {.1f, .145f, .11f}, 9, 6);
  }
  void mallCounter(MB m, const Fascia &f, float c, float z) {
    MB shadow = m;
    shadow.out = &glass;
    shadow.st = S(0x100d0b, M_PANE, .1f, 0, 1);
    shadow.quadUV({c - 2, .023f, z + .88f}, {c + 2, .023f, z + .88f}, {c + 2, .023f, z - .88f}, {c - 2, .023f, z - .88f}, {-1, -1, 1, 1});
    m.st = insideMall(f.bg);
    m.box({c, .46f, z}, {1.15f, .46f, .42f});
    hold(m, {c - 1.15f, 0, z - .42f}, {c + 1.15f, .96f, z + .42f}, SF_WOOD);
    m.st = insideMall(0xead5ba);
    m.box({c, .94f, z}, {1.23f, .047f, .46f});
    m.st = insideMall(0x202327);
    m.box({c, 1.09f, z}, {.043f, .149f, .04f});
    m.box({c, 1.29f, z}, {.286f, .175f, .037f});
    m.box({c + .57f, 1.066f, z + .29f}, {.09f, .075f, .081f});
    m.st = insideMall(0x6cbace, .16f);
    m.box({c + .57f, 1.076f, z + .375f}, {.065f, .043f, .004f});
    shopName(m, f.name, f.font, c, .59f, z + .43f, 1.89f, .22f, f.fg, .083f);
  }
#include "kit_mall_special.inc"
#include "kit_white_sport.inc"
  void mallBay(const Mall &p, const Mall::Bay &q) {
    MB m = mb();
    m.X = p.along(q.a, q.b);
    const float yaw = atan2f(m.X.m[2], m.X.m[0]), w = len(q.b - q.a) * p.scale, c = w * .5f;
    const char k = q.store.trade | 32;
    const bool food = k == 'r' || k == 'y', let = k == 'v';
    Fascia f = shopLook(q.store.name, q.store.trade);
    bool library = q.store.hours == Mall::LIBRARY;
    if (q.store.hours == Mall::SNACK || !strcmp(f.name, "FOREST CITY FURNITURE"))
      f.bg = 0x214b5a, f.fg = 0xffefca, f.trim = 0xe99d43, f.font = 0;
    if (library) f.bg = 0xf5f4ec, f.fg = 0x285477, f.font = 0;
    if (p.seed == 37261 && k == 'g' && q.store.hours == Mall::SHOP) f.bg = 0x284c36, f.fg = 0xffd33e, f.font = 0;
    if (strstr(q.store.name, "The Real Thrift")) f.bg = 0x15151b, f.fg = 0xffdd6d, f.font = 0;
    if (strstr(q.store.name, "Hubbard")) f.bg = 0xf5cc75, f.fg = 0x39261a, f.font = 3, f.trim = 0x453323;
    Finish cream = insideMall(0xf4f1ed), oak = insideMall(0xb27a4a, 0, 1), dark = insideMall(0x313337);
    vec2 u = norm(q.b - q.a), v{u.y, -u.x}, l = q.left - q.a, r = q.right - q.b;
    float d = p.scale * std::min(dot(l, v), dot(r, v));
    if (d > .1f) {
      if (q.ends) mallWall(p, q.a, q.left, cream);
      mallWall(p, q.b, q.right, cream);
      mallWall(p, q.left, q.right, f.font == 2 ? oak : insideMall(0xdddad2));
    }
    if (let) {
      mallWall(p, q.a, q.b, cream);
      if (p.seed == 37261) return citiVacant(m, w);
      m.st = dark;
      m.box({c, 1.8f, .096f}, {std::min(4.f, c * .74f), .58f, .02f});
      shopName(m, f.name, 0, c, 1.8f, .13f, std::min(7.f, w * .65f), .54f, 0xf6f3ec);
      return;
    }
    m.st = cream;
    m.bbox({0, 3.83f, -.18f}, {w, p.roof, .05f}, 8);
    hold(m, {0, 3, -.18f}, {w, p.roof, .05f}, SF_BRICK);
    m.st = insideMall(0xecebe7, .035f, .4f);
    m.bbox({0, 4.01f, -1.8f}, {w, 4.27f, .62f}, 8);
    if (k == 's' && !d && p.seed == 62131) {
      if (q.store.display) return whiteSportGlass(m, f, w, yaw, fabsf(q.a.y - 239) < .1f);
      return whiteSport(p, m, q, f, c);
    }
    if (d > 1.8f) {
      float a = dot(l, u) * p.scale, b = w + dot(r, u) * p.scale;
      int look = k == 'a' ? 2 : k == 'b' ? 0 : k == 's' ? 1 : food ? 3 : k == 'e' || k == 'x' ? 2 : k == 'j' ? 1 : f.font;
      m.st = insideMall(look == 0 ? 0xffe9cc : look == 1 ? 0xffe2b1 : look == 2 ? 0xf6faff : 0xdbdad7, .027f, .44f + look * .03f);
      if (!library) m.quad({0, 4.014f, 0}, {a, 4.014f, -dot(l, v) * p.scale}, {b, 4.014f, -dot(r, v) * p.scale}, {w, 4.014f, 0});
      m.st = look == 0 ? insideMall(0xac7953, 0, .94f) : look == 1 ? insideMall(0x5a4b48, 0, .16f)
           : look == 2 ? insideMall(0xd5dadb, 0, .12f) : insideMall(0x969393, 0, .25f);
      m.quad({0, .012f, 0}, {w, .012f, 0}, {b, .012f, -dot(r, v) * p.scale}, {a, .012f, -dot(l, v) * p.scale});
      if (!food) {
        m.st = insideMall(0x433e40);
        m.box({c, .016f, -.64f}, {std::min(1.57f, w * .28f), .003f, .61f});
        m.st = insideMall(f.trim);
        for (float z : {-.095f, -1.18f}) m.box({c, .02f, z}, {std::min(1.48f, w * .265f), .001f, .021f});
      }
      // The backs of deep units read as walls of stock, lit under a pelmet.
      if (!library && !food && d > 2.5f && len(q.right - q.left) * p.scale > 3.5f) {
        MB back = mb();
        back.X = p.along(q.left, q.right);
        float span = len(q.right - q.left) * p.scale;
        back.st = insideMall(f.bg);
        back.box({span / 2, 2.87f, .125f}, {span * .45f, .36f, .07f});
        shopName(back, f.name, f.font, span / 2, 2.87f, .206f, std::min(6.8f, span * .77f), .4f, f.fg, .095f);
        back.st = insideMall(look == 2 ? 0xdef4ff : 0xffe2b3, .58f);
        back.box({span / 2, 2.52f, .22f}, {span * .45f, .022f, .065f});
        if ((d > 10 && k != 'a' && k != 'b') || (d < 4.2f && k == 'g'))
          for (float x = 1.42f; x < span - 1.13f; x += 2.05f)
            prop(strstr(f.name, "MOVIES") ? PR_BOOKS : mallGoods(k == 'u' ? 'p' : k, (int)x), xform(back.X, {x, 0, .62f}), atan2f(back.X.m[2], back.X.m[0]));
      }
    }
    if (!library && d > 4 && k != 'a') mallSides(p, q, f);
    m.st = dark;
    m.box({c, 3.9f, .06f}, {c, .036f, .04f});
    bool coffee = q.store.hours == Mall::COFFEE;
    bool panel = food || f.font % 2 == 0;
    float breadth = panel ? c : std::min(c, 3.85f);
    m.st = coffee ? oak : panel ? insideMall(f.bg) : cream;
    m.bbox({0, 3, -.16f}, {w, 3.85f, .1f});
    if (!panel) {
      m.st = insideMall(f.bg);
      m.box({c, 3.425f, .145f}, {breadth, .414f, .059f});
    }
    int type = food ? (f.font == 0 ? 13 : f.font == 1 ? 5 : f.font) :
               k == 'e' ? 8 : k == 'j' ? 10 : k == 'n' ? (f.font % 2 ? 4 : 9) : f.font;
    if (library) {
      for (float x : {4.37f, 19.63f}) shopName(m, f.name, 5, x, 3.42f, .15f, 6.61f, .48f, f.fg, .075f, false);
      shopName(m, "Cherryhill Branch", 5, c, 3.42f, .15f, 5.26f, .45f, f.fg, .075f, false);
    } else if (coffee) {
      m.st = insideMall(0x875535);
      for (float x = .56f; x < w; x += .56f) m.box({x, 3.42f, .107f}, {.009f, .425f, .01f});
      shopName(m, "Forest City Coffee", 4, c, 3.43f, .19f, w * .67f, .49f, 0xffe7ab, .29f);
    } else shopName(m, f.name, type, c, 3.43f, .227f, std::min(11.f, breadth * 1.81f), type > 3 ? .5f : .67f, f.fg, .195f);
    if (food || f.font == 2) {
      m.st = insideMall(f.trim, .114f);
      m.box({c, 3.028f, .12f}, {c - .03f, .022f, .027f});
    }
    for (float x : {.09f, w - .09f}) {
      m.st = f.font == 1 ? oak : insideMall(f.bg);
      m.box({x, 1.5f, 0}, {.09f, 1.5f, .123f}, 12);
      hold(m, {x - .09f, 0, -.12f}, {x + .09f, 3, .12f}, SF_METAL);
    }
    if (q.store.display) {
      // Glaze the entire frontage, with a pair of handles on the centre lights.
      int lights = std::max(2, int((w - .36f) / 1.42f));
      float jamb = (w - 1.42f * lights) / 2;
      for (float x : {0.f, w - jamb}) {
        m.st = insideMall(f.bg);
        m.bbox({x, 0, -.1f}, {x + jamb, 3, .1f});
        hold(m, {x, 0, -.1f}, {x + jamb, 3, .1f}, SF_METAL);
      }
      for (int i = 0; i < lights; i++) prop(PR_DISPLAY, xform(m.X, {jamb + .71f + 1.42f * i, 0, 0}), yaw);
      m.st = insideMall(0x636565);
      float seam = jamb + 1.42f * (lights / 2);
      for (float x : {seam - .12f, seam + .12f}) m.box({x, 1.16f, .052f}, {.022f, .34f, .036f});
      if (k == 'o') {
        m.st = insideMall(0x67848a);
        m.box({c, 1.29f, -.08f}, {c - .05f, .213f, .012f});
        shopName(m, f.name, 0, c, 1.3f, -.06f, std::min(4.5f, w * .75f), .21f, 0xf5ffff);
        for (float x = 1.51f; x < w - 1.2f; x += 3.75f) {
          if (x < 2 || x > w - 5) {
            prop(PR_LOUNGE, xform(m.X, {x, 0, -1.56f}), yaw);
            continue;
          }
          m.st = insideMall(0xddd9c9);
          for (float y = 2.08f; y < 3; y += .128f) m.box({x, y, -.15f}, {1.86f, .044f, .043f});
          m.st = insideMall(0xa7845e, 0, 1);
          m.box({x, .76f, -1.18f}, {1.31f, .045f, .43f});
          m.box({x, .37f, -.84f}, {1.26f, .37f, .035f});
          m.st = dark;
          m.box({x, 1.03f, -1.2f}, {.054f, .23f, .03f});
          m.box({x, 1.22f, -1.2f}, {.36f, .205f, .036f});
          hold(m, {x - 1.31f, 0, -1.61f}, {x + 1.31f, .81f, -.75f}, SF_WOOD);
        }
      } else {
        mallWindow(m, f, k, w, lights);
        for (float x = 1.4f; x < w - 1.2f; x += 2.21f) prop(mallGoods(k, int(x)), xform(m.X, {x, 0, -1.59f}), yaw);
      }
      return;
    }
    if (food) {
      mallGrille(m, c, w - .28f, q.store.hours);
      float a = w > 4.6f ? 1.35f : p.seed == 15344 ? 1.27f : 1.08f;
      m.st = oak;
      m.bbox({a, 0, -.8f}, {w - .2f, .98f, 0});
      hold(m, {a, 0, -.8f}, {w - .2f, 1, 0}, SF_WOOD);
      m.st = insideMall(0xf8efdb, .09f);
      m.bbox({a - .06f, .98f, -.84f}, {w - .13f, 1.05f, .07f});
      auto meal = Mall::menu(q.store);
      mallKitchen(m, f, w, a, meal);
      if (coffee) {
        m.st = oak;
        m.box({w - .64f, 1.5f, -.02f}, {.64f, 1.5f, .122f});
        hold(m, {w - 1.28f, 0, -.13f}, {w, 3, .1f}, SF_WOOD);
      }
      if (len(p.at(p.staff.grill) - xform(m.X, {.7f, 0, -1.6f})) < .6f)
        mallHiring(m, {a + .55f, .54f, .068f}, "GRILL COOK", "ASK INSIDE");
      if (d > 5) {
        m.st = insideMall(0x858681);
        m.box({c, 1.22f, -4.21f}, {w * .31f, 1.22f, .45f});
        hold(m, {w * .19f, 0, -4.66f}, {w * .81f, 2.44f, -3.76f}, SF_METAL);
        for (float s : {-1.f, 1.f}) {
          m.st = insideMall(0x313336);
          m.box({c + s * w * .152f, 1.26f, -3.742f}, {w * .14f, .91f, .032f});
          m.st = insideMall(0xb7b6b2);
          m.box({c + s * .17f, 1.27f, -3.68f}, {.027f, .34f, .059f});
        }
      }
      mallMenu(m, p, q, w, meal);
      return;
    }
    // Full panes either side of a clear opening. Each is one breakable fixture.
    int panels = Mall::panes(w);
    for (int j = 0; j < panels; j++)
      for (float x : {.89f + j * 1.42f, w - .89f - j * 1.42f}) prop(PR_DISPLAY, xform(m.X, {x, 0, 0}), yaw);
    float opening = c - .18f - panels * 1.42f;
    mallGrille(m, c, Mall::opening(w) * 2, q.store.hours);
    if (opening > 4.7f) {
      float edge = opening - 4.7f;
      for (float x : {c - opening, c + 4.7f}) {
        m.st = oak;
        m.bbox({x, 0, -.08f}, {x + edge, 3, .08f});
        hold(m, {x, 0, -.08f}, {x + edge, 3, .08f}, SF_WOOD);
      }
    }
    if (d < 1.8f) return;
    if (library) return cherryLibrary(m, yaw);
    if (k == 'a') {
      mallCounter(m, f, c, -p.till(q));
      return mallShowroom(m, w);
    }
    if (d > 3.2f) mallWindow(m, f, k, w, panels);
    if (float depth = p.till(q)) mallCounter(m, f, c, -depth);
    if (k == 'b') return mallRestaurant(m, q, f, w, p.till(q), dot(l, u) / dot(l, v), dot(r, u) / dot(r, v));
    if (k == 's') mallSports(m, w);
    if (k == 'e' && w > 15 && strstr(f.name, "COMPUTERS")) return mallComputers(m, w, d);
    if (k == 'n' && Mall::salon(q.store.name)) return;
    int no = f.font;
    for (float z = 1.65f; z < d - (d > 10 ? 2.37f : 1.04f); z += (d > 22 ? 4.5f : 3.2f)) {
      float a = 1.05f + z * dot(l, u) / dot(l, v), b = w - 1.05f + z * dot(r, u) / dot(r, v);
      for (float x = a; x <= b; x += d > 22 ? 3.8f : 2.95f) {
        if ((k == 's' && z < 5) || (z < 2 && (x < 2.f || x > w - 2.f)) || fabsf(x - c) < 2.14f || (k == 'o' && z > 3)) continue;
        no++;
        int goods = q.store.hours == Mall::BOOKS ? PR_BOOKS : mallGoods(k == 'u' ? 'p' : k, no);
        prop(goods, xform(m.X, {x, 0, -z}), yaw + (z > 2 && no % 3 ? PI * .5f : 0));
      }
    }
  }
#include "kit_white_outside.inc"
#include "kit_mason_outside.inc"
#include "kit_mason_bank.inc"
#include "kit_west.inc"
#include "kit_cherry.inc"
#include "kit_citi.inc"

  void mallDoor(MB m, float w, const Mall::Door &d, bool fine, bool low, int porch) {
    float a = w * .5f, top = d.freight ? 5.26f : low ? 6.53f : 8.85f, h = d.freight ? 3.7f : 2.76f;
    const Finish steel = S(0x33363c, M_METAL, .35f, 0, .83f), cap = S(0xdededa, M_METAL, .44f);
    if (porch == -10 || porch == -11) whiteWest(m, a, porch == -11, fine);
    else if (porch == -8 || porch == -9) whiteHomeDoor(m, a, porch == -9, fine);
    else if (porch == -6) whiteMarketDoor(m, a, d.sign, fine);
    else if (porch == -5 || porch == -7) whiteTower(m, a, fine, porch == -7);
    else if (porch == -4) whiteEast(m, a, fine);
    else if (porch == -3) citiPorch(m, a, fine, !strcmp(d.sign, "CLARENCE"));
    else if (porch == -2) cherryPorch(m, a, fine);
    else if (porch < 0) westPorch(m, a, fine);
    else if (porch) masonPorch(m, a, porch, fine);
    else if (d.hours == Mall::HALL || d.hours == Mall::NORTH) {
      m.st = steel;
      for (float s : {-1.f, 1.f}) m.box({s * (a + .26f), top * .5f, .18f}, {.29f, top * .5f, .51f});
      m.box({0, top - .78f, .18f}, {a + .55f, .78f, .51f});
      m.st = cap;
      m.box({0, top, .24f}, {a + .63f, .054f, .56f});
      m.box({0, h + .12f, .63f}, {a + .16f, .125f, 1.33f});
      shopName(m, d.sign, 3, 0, top - .73f, .71f, w * .85f, d.freight ? .39f : .82f, 0xf7f9fb, .12f);
      if (fine) {
        // The planters and posts leave the full centre opening clear.
        m.st = S(0xd4d0c7, M_SIDEWALK, .86f);
        m.box({0, .007f, 2.74f}, {a + 1.04f, .007f, 2.76f}, 55);
        m.st = steel;
        for (float s : {-1.f, 1.f}) {
          float x = (a + .28f) * s;
          m.cyl({x, 0, 2.66f}, {x, .9f, 2.66f}, .098f, .085f, 10);
          hold(m, {x - .095f, 0, 2.566f}, {x + .095f, .9f, 2.755f}, SF_METAL);
        }
        if (!d.freight) {
          m.st = S(0x444448, M_METAL, .42f, 0, .79f);
          for (float s : {-1.f, 1.f}) {
            float x = s * (a + .261f);
            m.box({x, 1.73f, .704f}, {.24f, .41f, .035f});
            shopName(m, "MALL", 0, x, 1.91f, .748f, .37f, .101f, 0xffffec, .09f);
            shopName(m, "ENTRY", 0, x, 1.69f, .748f, .37f, .091f, 0xffe8ba, .09f);
            m.st = steel;
          }
        }
      }
    }
    if (d.freight) return;
    if (!fine) {
      glassWall(m, -a, a, 0, top - 1.56f, .08f, porch <= -4 ? 3 : 0, 0, 2.8f, 7);
      return;
    }
    m.st = cap;
    float lintel = top - 1.53f;
    for (float x : {-a, a}) {
      m.box({x, lintel / 2, .06f}, {.082f, lintel / 2, .09f});
      hold(m, {x - .1f, 0, -.2f}, {x + .1f, lintel, .6f}, SF_METAL);
    }
    int panes = std::max(0, (int)((a - 1.58f) / 1.42f));
    for (int j = 0; j < panes; j++)
      for (float s : {-1.f, 1.f}) prop(PR_DISPLAY, xform(m.X, {s * (a - .71f - j * 1.42f), .055f, 0}), atan2f(m.X.m[2], m.X.m[0]));
    float half = a - 1.42f * panes;
    mallGrille(m, 0, 2 * half, d.hours);
    for (float s : {-1.f, 1.f}) {
      m.box({s * half, 1.4f, .05f}, {.055f, 1.4f, .08f});
      m.box({s * (half + .09f), 1.18f, .16f}, {.024f, .39f, .03f});
    }
    for (int i = -2; i <= 2; i++) m.box({a * i / 3, (lintel + 2.95f) / 2, .035f}, {.041f, (lintel - 2.95f) / 2, .08f});
    m.box({0, lintel - 1.99f, .07f}, {a, .05f, .09f});
    m.st = steel;
    m.bbox({-a, h, -.24f}, {a, h + .36f, -.06f});
    MB rev = on(m.X, {0, 0, -.26f}, {0, 0, -1});
    shopName(rev, "EXIT", 0, 0, h + .18f, 0, 1.12f, .26f, 0x70ffa6, .45f);
    m.st = insideMall(0x363a3b);
    m.box({0, .063f, -1.67f}, {a, .008f, 1.64f});
    m.out = &glass;
    m.st = S(0x638795, M_PANE, .12f, 0, .08f);
    m.quad({-a, h, 0}, {a, h, 0}, {a, lintel, 0}, {-a, lintel, 0});
  }

#include "kit_mall_gallery.inc"
#include "kit_mason.inc"
#include "kit_mall_roof.inc"
  // The square over the north junction, from the mall and Tourism London galleries.
  void whiteWave(const Mall &p) {
    MB m = mb();
    m.X = mAt(p.at(p.square), p.yaw);
    const Finish pale = insideMall(0xefeeea, .06f), zinc = insideMall(0xb8b6b9, .046f),
                 shell = insideMall(0x302e31), oak = insideMall(0xad8b72, 0, 1);
    m.st = insideMall(0xbead9b, 0, .23f);
    m.box({0, .009f, 0}, {5.31f, .001f, 5.32f}, 55);
    m.st = pale;
    m.cyl({0, 0, 0}, {0, 7.21f, 0}, .284f, .284f, 18);
    solid(SOL_CYL, p.at(p.square), {.67f, 0, .67f}, 0, m.X.m[13], 7, 7, SF_CONCRETE);
    m.box({0, 7.21f, 0}, {2.58f, .14f, 2.55f});
    m.cyl({0, 7.32f, 0}, {0, 9.96f, 0}, .25f, .25f);
    m.st = shell;
    m.cyl({0, .01f, 0}, {0, 1, 0}, .54f, .54f, 28);
    m.st = oak;
    for (int i = 0; i < 38; i++) {
      float a = TAU * i / 38;
      m.cyl({.55f * cosf(a), .016f, .55f * sinf(a)}, {.55f * cosf(a), 1, .55f * sinf(a)}, .03f, .03f, 5, false);
    }
    m.cyl({0, 1, 0}, {0, 1.055f, 0}, .813f, .813f, 28);
    for (int k = 0; k < 2; k++) {
      m.X = mAt(p.at(p.square), p.yaw + k * PI / 2);
      m.st = insideMall(0xfffaf3, .67f);
      for (float x : {-1.93f, 1.93f}) m.box({x, 7.063f, 0}, {.04f, .013f, 1.48f});
      // Both sets of ribbons follow the same surface at the crossings.
      m.st = zinc;
      for (int i = -5; i <= 5; i++) {
        float z = i * .775f;
        m.box({0, 6.872f - .077f * k, z}, {4.18f, .036f, .031f});
        auto wave = [&](float x) { return vec3{x, 5.34f - .51f * (cosf(x * .808f) + cosf(z * .808f)), z}; };
        for (int j = -5; j < 5; j++) strut(m, wave(j * .775f), wave((j + 1) * .775f), .028f, .338f);
        for (float x : {-3.875f, 3.875f}) strut(m, wave(x), {x, 6.89f, z}, .014f, .014f);
      }
    }
    for (int i = 0; i < 4; i++) {
      m.X = mAt(p.at(p.square), p.yaw + i * PI * .5f);
      for (int j = -1; j <= 1; j++) {
        float x = .59f * j, y = 3.22f + .076f * j;
        m.st = shell;
        m.cyl({x, y, 3.88f}, {x, 6.87f, 3.88f}, .008f, .008f, 4, false);
        m.cyl({x, y, 3.88f}, {x, y + .473f, 3.88f}, .166f, .166f, 10);
        m.st = insideMall(0xffb467, .69f);
        m.cyl({x, y - .014f, 3.88f}, {x, y, 3.88f}, .143f, .143f, 10);
      }
      m.st = shell;
      for (float x : {-1.55f, 1.55f}) m.box({x, .11f, 3.93f}, {.078f, .11f, .241f});
      m.st = oak;
      m.box({0, .32f, 3.93f}, {1.95f, .16f, .35f});
      hold(m, {-1.95f, 0, 3.58f}, {1.95f, .48f, 4.28f}, SF_WOOD);
      if (i % 2) {
        mallPlants(m, 0, 4.63f, 1.89f);
      } else {
        for (float x : {-1.92f, 0.f, 1.92f}) m.box({x, .471f, 4.28f}, {.03f, .441f, .04f});
        for (int j = 0; j < 5; j++) m.box({0, .542f + j * .085f, 4.28f}, {1.95f, .029f, .03f});
        hold(m, {-1.95f, 0, 4.23f}, {1.95f, .92f, 4.32f}, SF_WOOD);
      }
    }
  }

  void mallHall(const Mall &p) {
    MB m = mb();
    Finish white = insideMall(0xf5f2eb, .04f), wood = insideMall(0xbc8656, 0, 1), lamp = insideMall(0xfff3ca, .72f);
    for (auto &line : p.halls) {
      m.X = p.along(line.a, line.b);
      float w = len(line.b - line.a) * p.scale;
      // The three gallery soffits end at the open square.
      if (len(line.a - p.square) < 2) {
        m.X = m.X * mTrans({7.14f, 0, 0});
        w -= 7.14f;
      }
      if (len(line.b - p.square) < 2) w -= 6.62f;
      for (float s : {-1.f, 1.f}) {
        m.st = insideMall(0xa69b8e, 0, .2f);
        m.box({w * .5f, .004f, s * 2.27f}, {w * .5f, .003f, .245f}, 55);
        m.st = white;
        m.box({w * .5f, 4.77f, s * 3.35f}, {w * .5f, .40f, .905f}, 8);
        m.st = lamp;
        m.box({w * .5f, 5.105f, s * 2.445f}, {w * .5f, .024f, .024f});
        for (float x = 2; x < w - 1; x += 4.25f) m.box({x, 4.36f, s * 2.99f}, {.72f, .017f, .049f}, 8);
      }
    }
    m.X = mAt(p.at(p.court), p.yaw);
    // Oval inlay below the vaulted roof at White Oaks.
    for (int j = 0; j < 64; j++) {
      auto edge = [](int i, float r) {
        return vec3{14.1f * r * cosf(i * PI / 32), .011f, 6.53f * r * sinf(i * PI / 32)};
      };
      vec3 a = edge(j, 1), b = edge(j + 1, 1), c = edge(j + 1, .988f), d = edge(j, .988f);
      m.st = insideMall(0xb7aa90, 0, .2f);
      m.quad(d, c, b, a);
      m.st = insideMall(0x9b9b8f, 0, .2f);
      m.quad({0, .011f, 0}, c, d, d);
    }
    // Stone walk on either side, below the two runs of air returns.
    for (float s : {-1.f, 1.f}) {
      m.st = insideMall(0x918275, 0, .2f);
      m.box({0, .009f, 8.14f * s}, {12.3f, .001f, 1.14f}, 55);
      m.st = insideMall(0x52493f);
      for (float z : {9.41f, 9.49f, 9.57f})
        for (int j = -2; j <= 2; j++) m.box({j * 5.3f, 5.35f, z * s}, {2.54f, .01f, .023f}, 59);
    }
    // Keep both ends and the middle aisle clear.
    for (float x : {-9.3f, -6.9f, -4.5f, -2.1f, 2.1f, 4.5f, 6.9f, 9.3f})
      for (float z : {-4.35f, -1.85f, 1.85f, 4.35f}) prop(PR_DINING, xform(m.X, {x, 0, z}), p.yaw);
    for (float z : {-5.76f, 5.76f}) {
      for (float x : {-10.6f, -5.3f, 0.f, 5.3f, 10.6f}) {
        m.st = wood;
        m.box({x, 2.68f, z}, {.27f, 2.68f, .27f});
        m.st = insideMall(0xe7dcc8);
        m.box({x, .605f, z}, {.288f, .605f, .288f});
        m.st = insideMall(0x524237);
        m.box({x, .081f, z}, {.303f, .081f, .303f});
        hold(m, {x - .27f, 0, z - .27f}, {x + .27f, 5.4f, z + .27f}, SF_WOOD);
        m.st = insideMall(0x574538);
        for (float y : {1.2f, 2.8f, 4.4f}) m.box({x, y, z}, {.28f, .027f, .28f});
        m.st = lamp;
        m.box({x, 2.22f, z - copysignf(.29f, z)}, {.073f, .41f, .02f});
      }
      for (float x : {-7.95f, -2.65f, 2.65f, 7.95f}) {
        float t = z + copysignf(1.86f, z);
        m.st = insideMall(0xffda90, .39f);
        m.box({x, 5.28f, t}, {2.22f, .085f, 1.44f}, 8);
        m.st = insideMall(0x956844, 0, 1);
        m.box({x, 5.12f, t}, {2.15f, .09f, 1.37f});
        m.st = insideMall(0x52392b);
        for (int j = -4; j <= 4; j++) m.box({x + j * .454f, 5.025f, t}, {.006f, .005f, 1.37f}, 8);
        m.cyl({x, 4.64f, t}, {x, 5.15f, t}, .033f, .033f, 6);
        m.cyl({x, 4.57f, t}, {x, 4.73f, t}, .51f, .51f);
        m.st = lamp;
        m.cyl({x, 4.55f, t}, {x, 4.58f, t}, .46f, .46f);
      }
    }
    for (float s : {-1.f, 1.f}) {
      m.st = wood;
      m.box({6.3f * s, .63f, 3.1f}, {3.85f, .63f, .12f});
      m.st = insideMall(0x493728);
      m.box({6.3f * s, .069f, 3.1f}, {3.856f, .066f, .131f});
      for (int j = -1; j <= 1; j++) {
        float x = 6.3f * s + j * 2.54f;
        m.st = insideMall(0x526072);
        m.roundBox({x, .88f, 3.1f}, {1.26f, .24f, .207f}, .046f);
        m.st = insideMall(0x523b29);
        m.box({x, 1.258f, 3.1f}, {1.271f, .022f, .146f});
      }
      hold(m, {6.3f * s - 3.85f, 0, 2.9f}, {6.3f * s + 3.85f, 1.29f, 3.3f}, SF_WOOD);
    }
    m.X = mAt(p.at(p.desk), p.yaw + PI * .25f);
    m.st = white;
    for (float x : {-2.18f, 2.18f}) {
      m.cyl({x, 0, 0}, {x, 7.63f, 0}, .24f, .24f);
      solid(SOL_CYL, xform(m.X, {x, 0, 0}), {.26f, 0, .26f}, 0, m.X.m[13], 7, 7, SF_CONCRETE);
    }
    m.box({0, .51f, 1.04f}, {2.4f, .51f, .42f});
    hold(m, {-2.4f, 0, .62f}, {2.4f, 1, 1.46f}, SF_WOOD);
    m.st = wood;
    m.box({0, 1.03f, 1.04f}, {2.46f, .042f, .44f});
    mallPlants(m, -2.89f, 0, .34f);
    mallPlants(m, 2.89f, 0, .34f);
    m.st = wood;
    for (int j = -7; j <= 7; j++) m.box({j * .39f, 3.21f, 0}, {.058f, .09f, 1.84f});
    for (float s : {-1.f, 1.f}) m.box({0, 3.21f, s * 1.84f}, {2.81f, .13f, .07f});
    shopName(m, "GUEST SERVICES", 3, 0, .65f, 1.475f, 2.94f, .34f, 0x312e29);
    mallHiring(m, {-1.55f, 1.414f, 1.11f}, "SECURITY", "APPLY HERE");
    m.st = insideMall(0x25232a);
    m.box({.63f, 1.33f, .94f}, {.32f, .22f, .036f});
    whiteWave(p);
    if (p.seed == 62131) {
      m.X = mAt(p.at({517, 589}), p.yaw);
      mallPlants(m, 0, 2.44f, 3.35f);
      for (float x : {-2.12f, 2.12f}) {
        prop(PR_LOUNGE, xform(m.X, {x, 0, 1.43f}), p.yaw + PI);
        m.st = white;
        m.cyl({x, .62f, .35f}, {x, .68f, .35f}, .49f, .49f, 16);
        m.cyl({x, 0, .35f}, {x, .62f, .35f}, .19f, .087f, 9);
        hold(m, {x - .4f, 0, -.06f}, {x + .4f, .68f, .76f}, SF_WOOD);
      }
      m.st = wood;
      for (int i = -6; i <= 6; i++) m.box({.55f * i, 4.83f, 0}, {.051f, .093f, 1.6f});
      for (float z : {-1.6f, 1.6f}) m.box({0, 4.83f, z}, {3.4f, .1f, .06f});
    }
    if (p.seed != 62131) return;
    for (vec2 q : {vec2{351, 555}, vec2{413, 555}, vec2{111, 452}, vec2{301, 499}, vec2{264, 809}, vec2{661, 499}})
      mallAmenity(p, q, 0, 0);
    for (vec2 q : {vec2{215, 499}, vec2{291, 809}, vec2{688, 499}}) mallAmenity(p, q, PI / 2, 2);
    mallAmenity(p, {111, 406}, 0, 2);
    for (auto &atm : p.machines) mallAmenity(p, atm.at, atm.angle, 1);
    for (vec2 q : {vec2{138, 499}, vec2{242, 499}, vec2{317, 809}, vec2{633, 499}, vec2{154, 809}}) {
      m.X = mAt(p.at(q), p.yaw);
      mallPlants(m, 0, 0, 1.46f);
      for (float s : {-1.f, 1.f}) prop(PR_LOUNGE, xform(m.X, {0, 0, .81f * s}), p.yaw + (s > 0 ? 0 : PI));
    }
    auto guide = [&](vec2 pt, float angle, const char *go, const char *back) {
      for (float t : {0.f, PI}) {
        m.X = mAt(p.at(pt), p.yaw + angle + t);
        if (!t) {
          m.st = insideMall(0x363940);
          for (float x : {-1.45f, 1.45f}) m.box({x, 4.51f, 0}, {.015f, .95f, .015f});
          m.box({0, 3.53f, 0}, {1.98f, .28f, .062f});
          m.st = insideMall(0xbba778, .13f);
          m.box({0, 3.32f, 0}, {1.98f, .017f, .067f});
        }
        shopName(m, t ? back : go, 0, 0, 3.58f, .074f, 3.66f, .256f, 0xfff8dc, .127f);
      }
    };
    guide({181, 210}, PI, "GUEST SERVICES", "BRADLEY EXIT");
    guide({111, 403}, PI, "FOOD COURT", "WEST EXIT");
    guide({54, 382}, PI / 2, "FOOD COURT", "WEST EXIT");
    guide({109, 824}, PI / 4, "GUEST SERVICES", "SOUTHWEST EXIT");
    guide({706, 667}, -PI / 2, "FURNITURE", "WELLINGTON EXIT");
    guide({239, 499}, PI / 2, "FOOD COURT", "GUEST SERVICES");
    guide({354, 783}, -PI / 4, "GUEST SERVICES", "SOUTH EXIT");
    guide({650, 499}, -PI / 2, "FOOD COURT", "WELLINGTON EXIT");
    guide({270, 634}, PI / 4, "FOOD COURT", "GUEST SERVICES");
    for (vec2 q : {vec2{185, 499}, vec2{270, 499}, vec2{390, 500}, vec2{298, 809}, vec2{302, 744}}) prop(PR_KIOSK, p.at(q), p.yaw + (q.y == 744 ? PI / 4 : 0));
  }

  void townMall(const TownHouse &h, const Mall &p, bool fine) {
    mallRoof(h, p, fine);
    if (!p.above) mallAir(p, fine);
    // Project the doors onto the mapped walls. Minor changes to the outline
    // should not put a concrete wall through an entrance.
    std::vector<std::vector<int>> doors(h.p.size());
    for (size_t j = 0; j < p.doors.size(); j++) {
      vec3 c = p.at(p.doors[j].at);
      int best = -1;
      float cost = 12;
      for (size_t i = 0; i < h.p.size(); i++) {
        vec2 a = h.p[i], d = h.p[(i + 1) % h.p.size()] - a, q = vec2{c.x, c.z} - a;
        if (len(d) < p.doors[j].width * .68f) continue;
        float gap = len(q - d * sat(dot(q, d) / dot(d, d)));
        if (gap < cost) cost = gap, best = (int)i;
      }
      if (best >= 0) doors[best].push_back((int)j);
    }
    townWalls(h, [&](MB &m, float w, int i, vec3 o, vec3 u) {
      m.X.m[13] += p.rise;
      float top = p.roof + (p.above ? 0 : .32f);
      bool low = p.above || p.seed == 50885 || p.seed == 37261;
      auto wall = [&](float a, float b, float foot) {
        if (b - a < .01f) return;
        m.st = p.seed == 50885 ? S(0xe9d7b7, M_PLAIN, .84f) : p.seed == 15344 ? masonBrick(i) : p.seed == 37655 ? westBrick(i, p.rise > 0) : S(0xafa99c, M_STONE, .85f, 0, .53f);
        if (p.seed == 37261) {
          m.st = S(i == 1 || i == 2 ? 0x914f37 : 0xd2a071, M_BRICK, .99f, 0, .86f);
          if (!foot) foot = -1.13f;
        }
        if (p.seed == 62131 && !foot && i >= 38 && i <= 40) foot = -.9f;  // the ground falls to the south steps, see Mall::level, and showed a gap under the service court's walls
        m.bbox({a, foot, -.28f}, {b, top, 0}, 20);
        if (p.seed == 62131 && foot < .1f) whiteOutside(m, i, a, b, fine);
        if (!fine) return;
        hold(m, {a, foot, -.28f}, {b, top, 0}, SF_BRICK, false);
        m.st = insideMall(0xdedbd5);
        m.quad({b, foot, -.28f}, {a, foot, -.28f}, {a, p.roof, -.28f}, {b, p.roof, -.28f});
        m.st = S(0x807b72, M_STONE, .86f);
        if (foot < .1f && (!p.rise || (i >= 3 && i <= 12) || i >= 93)) m.bbox({a, foot, -.05f}, {b, .87f, .058f}, 20);  // down to the end of the wall: townFoot() lies in the same plane as that
      };
      if (p.seed == 37261) citiOutside(m, i, w, fine);
      if (p.seed == 50885) cherryOutside(m, i, w, fine);
      if (p.seed == 37655 && p.above) westOutside(m, i, w, fine);
      if (p.seed == 15344 && p.above) masonOutside(m, i, w, fine);
      auto centre = [&](int j) { return dot(p.at(p.doors[j].at) - o, u); };
      std::sort(doors[i].begin(), doors[i].end(), [&](int j, int k) { return centre(j) < centre(k); });
      float left = 0;
      if (p.above && i == 66 && fine) wall(0, 8, 5.39f), left = 8;
      for (int j : doors[i]) {
        auto &d = p.doors[j];
        float half = std::min(w * .5f, d.width * .5f);
        float x = clampf(centre(j), half, w - half);
        wall(left, x - half, 0);
        left = x + half;
        float gap = d.freight ? 3.7f : low ? 4.96f : 7.26f;
        wall(x - half, x + half, gap);
        MB frame = m;
        frame.X = m.X * mTrans({x, 0, 0});
        if (fine) malls.back().gates.push_back({xform(frame.X, {0, p.base + CURB + .055f, 0}), xdir(frame.X, {0, 0, 1}), d.freight, d.hours});
        if (p.rise && fine) hold(frame, {-half - 1, -.95f, -.16f}, {half + 1, .01f, 5.5f}, SF_CONCRETE, false);
        int porch = p.seed == 37261 ? -3 : p.seed == 50885 ? -2 : p.seed == 37655 ? -1 : 0;
        if (p.seed == 62131 && !d.freight) {
          constexpr int entries[] = {-5, -6, -4, -8, -9, -7, -10, -11};
          if (j < int(sizeof entries / sizeof *entries)) porch = entries[j];
        }
        if (p.seed == 15344 && !d.freight && d.hours == Mall::HALL) porch = p.above ? j + 3 : j + 1;
        mallDoor(frame, 2 * half, d, fine, low, porch);
      }
      wall(left, w, 0);
      m.st = S(0x504e49, M_METAL, .4f);
      if (!p.above) m.box({w * .5f, p.roof + .31f, -.13f}, {w * .5f, .083f, .21f});
    });
    if (!fine) return;
    for (auto &q : p.walls) mallWall(p, q.a, q.b, insideMall(0xeae7dc));
    size_t signs = mesh.v.size();
    for (auto &q : p.bays) mallBay(p, q);
    if (p.seed == 15344) masonHall(p);
    if (p.seed == 37655) westHall(p);
    if (p.seed == 50885) cherryHall(p);
    if (p.seed == 37261) citiHall(p);
    if (p.seed == 62131) {
      mallHall(p);
      whiteMarket(p);
      whiteFurniture(p);
      mallPoster(p, {46, 370}, {86, 370}, 1);
      mallPoster(p, {690, 682}, {665, 651}, 2);
      mallPoster(p, {727, 682}, {690, 682}, 1);
      mallAmenity(p, {64, 389}, PI / 2, 2);
      mallAmenity(p, {52, 373}, 0, 0);
      mallAmenity(p, {701, 677}, PI, 2);
      mallPoster(p, {98, 358}, {129, 327}, 0);
      mallPoster(p, {551, 436}, {478, 436}, 3);
      mallPoster(p, {466, 605}, {416, 605}, 2);
      mallPoster(p, {520, 605}, {475, 605}, 1);
      mallPoster(p, {357, 433}, {357, 489}, 2);
    }
    for (size_t i = signs; i < mesh.v.size(); i++)
      if (mesh.v[i].m[0] == M_SIGN) mesh.v[i].m[3] = 61;  // shop letters go dark when the grille closes
    if (p.seed == 62131) whiteService(p);
    for (auto &q : p.racks) prop(mallGoods(q.trade, (int)(q.at.x + q.at.y)), p.at(q.at), p.yaw + q.angle * PI / 180, q.print);
  }
