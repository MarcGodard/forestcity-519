  // Part of Kit. Cases, tables and their stock can fall as one piece.
  void mallShelf(MB m, int k) {
    const Finish black = insideMall(0x28272b), silver = insideMall(0xa8a49c), white = insideMall(0xfffbf3), oak = insideMall(0xbf8e5e, 0, 1);
    const unsigned hue[] = {0x732131, 0xe1907c, 0xddd6ad, 0x3c4640, 0x4c6983, 0x302f34, 0xdbc768, 0x4b293e};
    if (k == PR_FOLDED || k == PR_PHONES || k == PR_KITCHEN) {
      m.st = k == PR_PHONES ? white : oak;
      for (float x : {-.76f, .76f}) m.box({x, .4f, 0}, {.06f, .4f, .36f});
      m.box({0, .79f, 0}, {.88f, .05f, .39f});
      m.box({0, .20f, 0}, {.79f, .035f, .35f});
      solidBox({-.87f, 0, -.38f}, {.87f, .97f, .38f}, SF_WOOD);
      if (k == PR_FOLDED) {
        for (int j = 0; j < 8; j++)
          for (int i = 0; i < 3 + j % 3; i++) {
            m.st = insideMall(hue[j]);
            m.box({(j % 4 - 1.5f) * .41f, .87f + i * .061f, j < 4 ? -.18f : .18f}, {.183f, .028f, .157f});
          }
      } else if (k == PR_PHONES) {
        for (int j = 0; j < 5; j++) {
          float x = (j - 2) * .32f;
          m.st = silver;
          m.box({x, .87f, 0}, {.076f, .035f, .068f});
          m.st = black;
          m.box({x, .972f, 0}, {.056f, .108f, .016f});
          m.st = insideMall(j % 2 ? 0x279cca : 0xc66dac, .26f);
          m.box({x, .97f, .017f}, {.048f, .091f, .002f});
          m.st = white;
          m.box({x, .848f, .237f}, {.071f, .008f, .049f});
          m.box({x, .923f, .02f}, {.024f, .004f, .002f});
        }
      } else {
        for (int j = -1; j <= 1; j++) {
          float x = j * .53f, y = 1.05f + .05f * j;
          m.st = insideMall(hue[j + 1]);
          m.cyl({x, .84f, 0}, {x, y, 0}, .16f, .19f, 10);
          m.st = silver;
          m.cyl({x, y, 0}, {x, y + .04f, 0}, .20f, .13f, 10);
          m.st = black;
          m.cyl({x, y + .04f, 0}, {x, y + .08f, 0}, .029f, .042f, 6);
          m.box({x, y - .048f, 0}, {.244f, .021f, .035f});
        }
      }
      return;
    }
    m.st = k == PR_BOOKS ? oak : white;
    m.box({0, .89f, 0}, {.87f, .89f, .04f});
    for (float x : {-.86f, .86f}) m.box({x, .89f, 0}, {.024f, .89f, .33f});
    solidBox({-.88f, 0, -.34f}, {.88f, 1.76f, .34f}, SF_WOOD);
    for (int j = 0; j < 5; j++) {
      float y = .13f + .335f * j;
      m.st = k == PR_BOOKS ? oak : silver;
      m.box({0, y - .024f, 0}, {.857f, .024f, .335f});
      if (k == PR_BOOKS) {
        for (int i = 0; i < 24; i++) {
          float h = .105f + ((i * i + 5 * j) % 7) * .006f;
          m.st = insideMall(hue[(i * 5 + j) % 8]);
          m.box({(i - 11.5f) * .068f, y + h, 0}, {.033f, h, .28f}, 12);
        }
        m.st = white;
        for (float z : {-.281f, .281f}) m.box({0, y + .063f, z}, {.82f, .008f, .002f});
        continue;
      }
      for (float side : {-1.f, 1.f}) {
        float z = side * .18f;
        if (k == PR_SHOES) {
          for (int i = -2; i <= 2; i++) {
            float x = i * .321f;
            m.st = j == 0 ? black : white;
            m.box({x, y + .024f, z}, {.137f, .024f, .064f});
            m.st = insideMall(hue[(j + i + 3) % 8]);
            m.box({x, y + .069f, z}, {.132f, .039f, .062f});
            m.box({x - .069f * side, y + .124f, z}, {.061f, j ? .037f : .113f, .063f});
            m.st = silver;
            m.box({x + .021f * side, y + .111f, z}, {.029f, .003f, .042f});
          }
        } else {
          for (int i = -5; i <= 5; i++) {
            float x = i * .143f, h = .143f + .028f * ((j + (i + 5) / 4) % 3);
            m.st = insideMall(hue[((i + 5) / 3 + j) % 8]);
            m.cyl({x, y, z}, {x, y + h, z}, .053f, .05f, 6);
            m.st = j % 2 ? black : white;
            m.cyl({x, y + h, z}, {x, y + h + .04f, z}, .032f, .032f, 5);
            m.st = white;
            m.box({x, y + h * .45f, z + side * .046f}, {.032f, .03f, .004f});
          }
        }
      }
    }
  }
  void mallAmenity(const Mall &p, vec2 at, float angle, int kind) {
    MB m = mb();
    m.X = mAt(p.at(at), p.yaw + angle);
    const Finish graphite = insideMall(0x343237), white = insideMall(0xf7f5ef), steel = insideMall(0x999a9e);
    if (!kind) {
      m.st = insideMall(0xad7546, 0, 1);
      m.box({0, .49f, 0}, {.62f, .49f, .33f});
      hold(m, {-.62f, 0, -.33f}, {.62f, 1.12f, .33f}, SF_WOOD);
      m.st = steel;
      m.box({0, 1, 0}, {.635f, .043f, .34f});
      for (float x : {-.31f, .31f}) {
        m.st = x < 0 ? graphite : insideMall(0x256899);
        m.cyl({x, 1.041f, 0}, {x, 1.061f, 0}, .193f, .178f, 12);
        m.box({x, .8f, .33f}, {.28f, .12f, .013f});
        shopName(m, x < 0 ? "WASTE" : "RECYCLE", 0, x, .8f, .35f, .52f, .094f, 0xffffff);
      }
    } else if (kind == 1) {
      m.st = graphite;
      m.box({0, 1.07f, 0}, {.44f, 1.07f, .31f});
      hold(m, {-.44f, 0, -.32f}, {.44f, 2.15f, .52f}, SF_METAL);
      m.st = insideMall(0x20777d, .18f);
      m.box({0, 1.94f, .323f}, {.427f, .17f, .023f});
      shopName(m, "ATM", 0, 0, 1.94f, .35f, .65f, .207f, 0xffffff, .22f);
      m.st = steel;
      m.box({0, 1.15f, .31f}, {.39f, .55f, .04f});
      m.box({0, 1.03f, .427f}, {.37f, .046f, .121f});
      m.st = graphite;
      m.box({0, .824f, .36f}, {.22f, .033f, .018f});
      m.box({-.09f, 1.39f, .36f}, {.221f, .171f, .018f});
      m.box({.26f, 1.24f, .36f}, {.085f, .014f, .018f});
      m.st = insideMall(0x88b3bd, .15f);
      m.box({-.09f, 1.39f, .381f}, {.20f, .15f, .007f});
      m.st = graphite;
      for (int i = -1; i <= 1; i++)
        for (int j = -1; j <= 1; j++) m.box({.048f * i, 1.085f, .455f + j * .036f}, {.018f, .011f, .012f});
    } else {
      m.st = graphite;
      m.box({0, 1.1f, 0}, {.72f, 1.1f, .098f});
      m.box({0, .045f, 0}, {.75f, .045f, .32f});
      hold(m, {-.72f, 0, -.18f}, {.72f, 2.2f, .18f}, SF_METAL);
      for (int j = 0; j < 2; j++) {
        if (j) m.X = mAt(p.at(at), p.yaw + angle + PI);
        m.st = white;
        m.box({0, 1.21f, .098f}, {.66f, .66f, .007f});
        shopName(m, "DIRECTORY", 0, 0, 2.015f, .105f, 1.21f, .164f, 0xfff5de, .14f);
        shopName(m, p.name, 3, 0, .34f, .105f, 1.23f, .148f, 0xf5f0e6);
        vec2 centre = p.origin;
        float unit = p.scale * .00335f;
        if (p.quiet) {
          vec2 lo = at, hi = at;
          for (auto &bay : p.bays)
            for (vec2 v : {bay.a, bay.b, bay.left, bay.right}) {
              lo = {std::min(v.x, lo.x), std::min(v.y, lo.y)};
              hi = {std::max(v.x, hi.x), std::max(v.y, hi.y)};
            }
          centre = (lo + hi) * .5f;
          unit = 1.19f / std::max({hi.x - lo.x, hi.y - lo.y, 1.f});
        }
        if (p.quiet) {
          m.st = insideMall(0x274852);
          for (float y : {.72f, 1.69f}) m.box({0, y, .108f}, {.64f, .135f, .002f});
          int n = 0;
          for (auto &bay : p.bays) {
            if (bay.store.trade == 'V' || (!p.rise && bay.store.display)) continue;
            float y = (n < 8 ? 1.784f : .814f) - .063f * ((n % 8) / 2);
            shopName(m, bay.store.name, 0, n % 2 ? .32f : -.32f, y, .114f, .56f, .049f, 0xfffbeb, .16f, false);
            if (++n == 16) break;
          }
          if (n <= 8) {
            shopName(m, "YOU ARE HERE", 0, 0, .773f, .114f, .79f, .081f, 0xffb578);
            shopName(m, p.rise ? "OFFICES" : "GROUND FLOOR", 0, 0, .664f, .114f, .92f, .064f, 0xfffbeb);
          }
        }
        auto mark = [&](vec2 q, float z) {
          return vec3{(q.x - centre.x) * unit, 1.22f - (q.y - centre.y) * unit, z};
        };
        for (auto &q : p.bays) {
          int t = q.store.trade | 32;
          m.st = insideMall(t == 'r' || t == 'y' || t == 'b' ? 0xd3813f : t == 'c' ? 0x408781 : 0x445777);
          m.quad(mark(q.a, .107f), mark(q.b, .107f), mark(q.right, .107f), mark(q.left, .107f));
        }
        m.st = insideMall(0xb52027);
        vec3 here = mark(at, .112f);
        m.cyl(here, here + vec3{0, 0, .005f}, .027f, .027f, 10);
      }
    }
  }
  // Checkouts at the parking lot end. The middle aisle leads to the mall.
  void whiteAnchors(const Mall &p) {
    MB m = mb();
    m.X = mAt(p.at({514, 158}), p.yaw + PI);
    const Finish blue = insideMall(0x284366), dark = insideMall(0x323536), pale = insideMall(0xe5dfcf);
    for (int i = 0; i < 8; i++) {
      float x = (i < 4 ? -1 : 1) * (3.2f + (i % 4) * 3.3f);
      m.st = blue;
      m.box({x, .46f, 0}, {.53f, .46f, 1.69f});
      hold(m, {x - .53f, 0, -1.69f}, {x + .53f, .95f, 1.69f}, SF_METAL);
      m.st = dark;
      m.box({x, .94f, .19f}, {.43f, .034f, 1.42f});
      m.box({x - .35f, 1.19f, .68f}, {.038f, .26f, .033f});
      m.box({x - .35f, 1.38f, .68f}, {.072f, .157f, .233f});
      m.box({x, 1.84f, 1.56f}, {.034f, .91f, .034f});
      m.st = insideMall(0x2874a4, .13f);
      m.box({x, 2.78f, 1.56f}, {.37f, .31f, .081f});
      char num[2] = {char('1' + i), 0};
      shopName(m, num, 0, x, 2.78f, 1.65f, .41f, .43f, 0xfffce5, .19f);
    }
    const char *dept[] = {"PANTRY", "HOUSEHOLD", "HEALTH", "HOME", "APPAREL"};
    m.X = mAt(p.at({352, 375}), p.yaw);
    for (int j = 0; j < 5; j++) {
      float x = 6 + j * 21.f;
      m.st = blue;
      m.box({x, 3.92f, 0}, {3.81f, .59f, .11f});
      m.st = pale;
      for (float f : {-3.f, 3.f}) m.box({x + f, 4.94f, 0}, {.034f, .44f, .034f});
      shopName(m, dept[j], 0, x, 3.92f, .126f, 6.18f, .69f, 0xfffbec, .15f);
      for (int k = 0; k < 3; k++) {
        float z = -1.72f - k * 26.6f;
        m.st = pale;
        m.box({x, 2.7f, z}, {.22f, 2.7f, .22f});
        hold(m, {x - .22f, 0, z - .22f}, {x + .22f, 5.4f, z + .22f}, SF_CONCRETE);
        m.st = blue;
        m.box({x, .62f, z}, {.25f, .62f, .25f});
      }
    }
    m.X = mAt(p.at({596, 699}), p.yaw);
    for (int i = 0; i < 4; i++) {
      float x = -14.f + 10 * i;
      m.st = insideMall(i % 2 ? 0x527272 : 0xa65a46);
      m.box({x, .009f, 0}, {3.6f, .009f, 2.16f});
      m.box({x, 1.36f, -2.1f}, {3.6f, 1.36f, .09f});
      hold(m, {x - 3.6f, 0, -2.19f}, {x + 3.6f, 2.72f, -2.01f}, SF_WOOD);
      prop(PR_LOUNGE, xform(m.X, {x, 0, -1.39f}), p.yaw);
      prop(PR_LOUNGE, xform(m.X, {x - 1.87f, 0, 0}), p.yaw - PI / 2);
      m.st = insideMall(0x90674a, 0, 1);
      m.box({x, .41f, .08f}, {1.05f, .034f, .52f});
      hold(m, {x - 1.05f, 0, -.44f}, {x + 1.05f, .45f, .6f}, SF_WOOD);
      for (float t : {-1.f, 1.f}) m.box({x + t * .91f, .21f, .08f}, {.042f, .205f, .47f});
      m.st = pale;
      m.box({x, 1.72f, -1.98f}, {1.24f, .68f, .04f});
      m.st = insideMall(i % 2 ? 0x325158 : 0x5e3431);
      m.box({x, 1.72f, -1.93f}, {1.04f, .49f, .021f});
      m.st = dark;
      m.cyl({x + 1.6f, 0, -1.53f}, {x + 1.6f, 1.45f, -1.53f}, .028f, .025f, 6);
      m.cyl({x + 1.6f, 0, -1.53f}, {x + 1.6f, .05f, -1.53f}, .186f, .15f, 8);
      m.st = insideMall(0xffe3bf, .38f);
      m.cyl({x + 1.6f, 1.37f, -1.53f}, {x + 1.6f, 1.74f, -1.53f}, .29f, .18f, 10);
    }
  }
  void mallChair(MB m, float x, float w, bool seat) {
    const Finish dark = insideMall(0x27242a), chrome = insideMall(0xadb5b6), leather = insideMall(0x573733);
    m.st = dark;
    m.box({x, 1.66f, .146f}, {w, .898f, .052f});
    m.st = insideMall(0x99b0ba, .086f);
    m.box({x, 1.66f, .201f}, {w - .074f, .83f, .011f});
    m.out = &glass;
    m.st = S(0xb2cfda, M_PANE, .1f, 0, .92f);
    m.quad({x - w, .82f, .215f}, {x + w, .82f, .215f}, {x + w, 2.51f, .215f}, {x - w, 2.51f, .215f});
    m.out = &mesh;
    m.st = insideMall(0xffecc7, .64f);
    for (float s : {-1.f, 1.f}) m.box({x + s * (w - .041f), 1.73f, .228f}, {.021f, .725f, .015f});
    m.st = insideMall(0x88593b, 0, 1);
    m.box({x, .893f, .32f}, {w, .049f, .233f});
    hold(m, {x - w, 0, .095f}, {x + w, .945f, .55f}, SF_WOOD);
    for (int j = 0; j < 4; j++) {
      float a = x + .109f * j - w + .124f, y = j % 2 ? 1.095f : 1.16f;
      m.st = j % 2 ? dark : insideMall(0xc4a880);
      m.cyl({a, .94f, .36f}, {a, y, .36f}, .042f, .04f, 6);
      m.st = chrome;
      m.box({a, y + .016f, .36f}, {.024f, .019f, .024f});
    }
    if (!seat) return;
    m.st = chrome;
    m.cyl({x, .02f, 1.25f}, {x, .072f, 1.25f}, .32f, .29f, 12);
    m.cyl({x, .07f, 1.25f}, {x, .51f, 1.25f}, .069f, .058f, 8);
    for (float s : {-.336f, .336f}) {
      m.box({x + s, .61f, 1.25f}, {.023f, .17f, .125f});
      m.st = dark;
      m.box({x + s, .78f, 1.25f}, {.053f, .041f, .255f});
      m.st = chrome;
    }
    m.st = leather;
    m.roundBox({x, .557f, 1.25f}, {.306f, .084f, .296f}, .052f);
    m.roundBox({x, .822f, 1.56f}, {.303f, .272f, .074f}, .054f);
    m.roundBox({x, 1.21f, 1.568f}, {.146f, .091f, .073f}, .037f);
    hold(m, {x - .36f, 0, .96f}, {x + .36f, 1.14f, 1.63f}, SF_METAL);
  }
  // Slat walls with lit rails, changing-room mirrors and product panels.
  void mallSides(const Mall &p, const Mall::Bay &b, const Fascia &f) {
    char k = b.store.trade | 32;
    if (k == 'r' || k == 'y' || k == 'b' || k == 'v') return;
    for (bool right : {false, true}) {
      vec2 front = right ? b.b : b.a, back = right ? b.right : b.left;
      float w = len(back - front) * p.scale;
      if (w < 4.9f) continue;
      MB m = mb();
      m.X = right ? p.along(back, front) : p.along(front, back);
      int run = int(w / 3.25f);
      float span = (w - 2.4f) / run;
      m.st = insideMall(f.trim);
      m.box({w / 2, 2.77f, .124f}, {w / 2 - .93f, .092f, .074f});
      m.st = insideMall(k == 'c' ? 0xffe4b8 : 0xf1faff, .51f);
      m.box({w / 2, 2.68f, .173f}, {w / 2 - .97f, .02f, .047f});
      for (int j = 0; j < run; j++) {
        float x = 1.2f + span * (j + .5f);
        float s = std::min(span * .44f, 1.23f);
        if (k == 'n' && Mall::salon(b.store.name)) {
          float z = right ? w - x : x;
          bool seat = z > 8 && z < w - 2.1f && (!right || len(b.b - b.a) * p.scale > 5.5f);
          if (seat || z > 8 || j % 2) {
            mallChair(m, x, s * .78f, seat);
            continue;
          }
        }
        if ((j + right + f.font) % 3 == 0 || k == 'o') {
          m.st = insideMall(f.bg);
          m.box({x, 1.53f, .107f}, {s * .82f, 1.f, .02f});
          m.st = insideMall(f.trim);
          m.box({x, 2.11f, .138f}, {s * .51f, .008f, .004f});
          shopName(m, f.name, f.font, x, 2.32f, .143f, s * 1.43f, .235f, f.fg, .11f);
          if (k == 'e') {
            for (float d : {-.25f, .25f}) {
              m.st = insideMall(0x1f222a);
              m.box({x + d * s, 1.43f, .143f}, {.227f * s, .48f, .018f});
              m.st = insideMall(d > 0 ? 0xf58956 : 0x57c8d2, .12f);
              m.box({x + d * s, 1.43f, .166f}, {.2f * s, .43f, .007f});
            }
          } else {
            m.st = insideMall(f.trim, .068f);
            m.cyl({x, 1.48f, .13f}, {x, 1.48f, .14f}, s * .44f, s * .44f, 18);
            m.st = insideMall(f.bg);
            m.cyl({x, 1.48f, .143f}, {x, 1.48f, .148f}, s * .352f, s * .352f, 18);
            const char *title = k == 'o' ? "WELCOME" : k == 'j' ? "GOLD" : k == 'n' ? "GLOW" : j % 2 ? "SALE" : "NEW";
            shopName(m, title, 4 + f.font, x, 1.48f, .156f, 1.28f * s, .38f, f.fg, .21f);
          }
          continue;
        }
        m.st = insideMall(f.font % 2 ? 0xa47a5a : 0xd5cebf, 0, 1);
        m.box({x, 1.41f, .117f}, {s, 1.19f, .026f});
        if (k == 'c') {
          const unsigned cloth[] = {0x4b536d, 0xebe5db, 0x495a4a, 0x7d323a, 0xc7a473, 0x272832};
          for (int i = -1; i <= 1; i++) {
            float a = x + i * s * .646f;
            unsigned c = cloth[(j * 2 + i + 1 + f.font) % 6];
            m.st = insideMall(c);
            m.box({a, 1.74f, .18f}, {s * .205f, .41f, .034f}, 16);
            m.box({a, 1.988f, .18f}, {s * .29f, .126f, .03f}, 16);
            m.st = insideMall(0xa8a4a0);
            m.box({a, 2.206f, .167f}, {.009f, .066f, .012f});
            m.st = insideMall(0x242323);
            m.box({a, 2.115f, .219f}, {s * .079f, .038f, .006f});
          }
        } else {
          m.st = insideMall(f.bg);
          for (int t = 0; t < 6; t++) m.box({x, .5f + .32f * t, .156f}, {s, .014f, .026f});
        }
        if (w > 7 && !(k == 'n' && Mall::salon(b.store.name)) && len(b.b - b.a) * p.scale > 6 && span > 2.2f && (j % 2 || k != 'c'))
          prop(mallGoods(k == 'u' ? 'p' : k, j * 3), xform(m.X, {x, 0, .574f}), atan2f(m.X.m[2], m.X.m[0]));
      }
    }
  }
  // Backlit artwork on blind corners and lease hoardings.
  void mallPoster(const Mall &p, vec2 a, vec2 b, int which) {
    MB m = mb();
    m.X = p.along(a, b);
    float w = len(b - a) * p.scale;
    static const unsigned bg[] = {0x203f56, 0x863944, 0x26564f, 0x3a324b};
    static const unsigned pop[] = {0xeb955f, 0xffc177, 0xf2d392, 0xf59998};
    const char *head[] = {"OUTDOORS", "GIFT CARDS", "FRESH FINDS", "THE EDIT"};
    const char *sub[] = {"Trail to town", "Guest Services", "Food Court", "Just arrived"};
    for (float x = w < 8 ? w * .5f : 3.6f; x < w - 1.6f; x += 7.3f) {
      int k = which++ % 4;
      m.st = insideMall(0x302f31);
      m.box({x, 1.94f, .128f}, {1.41f, 1.34f, .041f});
      m.st = insideMall(bg[k], .066f);
      m.box({x, 1.94f, .173f}, {1.37f, 1.3f, .008f});
      m.st = insideMall(pop[k], .128f);
      m.cyl({x + .52f, 2.5f, .182f}, {x + .52f, 2.5f, .188f}, .59f, .59f, 32);
      for (int j = 0; j < 3; j++) {
        float y = 1.49f + (2 - j) * .16f, z = .194f + j * .007f;
        m.st = insideMall(j == 0 ? 0x72a79c : j == 1 ? 0x4b7a77 : 0x284449, .068f);
        for (int i = 0; i < 16; i++) {
          auto hill = [&](int t) { return vec3{x - 1.36f + t * .17f, y + .23f * sinf(.26f * t + j + k), z}; };
          vec3 u = hill(i), v = hill(i + 1);
          m.quad({u.x, .65f, z}, {v.x, .65f, z}, v, u);
        }
      }
      shopName(m, head[k], 2, x, 2.08f, .214f, 2.37f, .432f, 0xfff9e5, .23f);
      shopName(m, sub[k], 10, x, 1.109f, .214f, 2.05f, .22f, 0xfff6cd, .19f);
      shopName(m, p.name, 3, x - .75f, 2.98f, .193f, .92f, .124f, 0xfffbec);
    }
  }
