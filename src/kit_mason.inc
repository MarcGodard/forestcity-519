#include "kit_mason_store.inc"
#include "kit_mason_games.inc"
#include "kit_mason_cinema.inc"
#include "kit_mason_service.inc"
  // EllisDon describes white stone, timber, marbled tile and new fixtures
  // in 2024. The tables and pendants are estimates within the counter lines.
  void masonDining(const Mall &p) {
    MB m = mb();
    float yaw = p.yaw + p.staff.turnAngle;
    m.X = mAt(p.at(p.court), yaw);
    Finish quartz = insideMall(0xedeae5, .035f, .195f), bronze = insideMall(0x937352);
    Finish light = insideMall(0xffe8bc, .86f), oak = insideMall(0xc7956d, 0, 1), trim = insideMall(0x413c38);
    m.st = insideMall(0xaaa6a1, 0, .2f);
    m.box({0, .003f, 0}, {11.38f, .004f, 6.7f}, 55);
    m.st = quartz;
    m.box({0, .006f, 0}, {11, .005f, 6.31f}, 55);
    for (float side : {-1.f, 1.f}) {
      float z = side * 3.1f;
      for (float end : {-1.f, 1.f}) {
        float x = end * 5.7f;
        for (float off : {-3.6f, -1.2f, 1.2f, 3.6f})
          for (float dz : {-1.25f, 1.25f}) prop(PR_DINING, xform(m.X, {x + off, 0, z + dz}), yaw);
        m.st = oak;
        m.box({x, .51f, z}, {4.3f, .51f, .141f});
        hold(m, {x - 4.3f, 0, z - .14f}, {x + 4.3f, 1.09f, z + .14f}, SF_WOOD);
        m.st = insideMall(0x456362);
        m.box({x, .828f, z}, {4.31f, .22f, .185f});
        m.st = quartz;
        m.box({x, 1.07f, z}, {4.33f, .028f, .197f});
        m.st = trim;
        m.box({x, 4.88f, z}, {4.8f, .125f, 2.35f});
        m.st = oak;
        for (int i = -11; i <= 11; i++) m.box({x, 4.728f, z + i * .202f}, {4.79f, .045f, .084f});
        m.st = light;
        for (float t : {-2.295f, 2.295f}) m.box({x, 4.685f, z + t}, {4.79f, .019f, .028f});
        for (int j : {-1, 0, 1}) {
          float u = x + j * 3.1f, h = j == 0 ? 3.3f : 3.72f, r = j == 0 ? .97f : .68f;
          auto rim = [&](int k) { return vec3{u + r * cosf(k * PI / 9), h, z + r * sinf(k * PI / 9)}; };
          for (int i = 0; i < 18; i++) {
            vec3 a = rim(i), b = rim(i + 1), down{0, .066f, 0};
            m.st = bronze;
            strut(m, a, b, .085f, .09f);
            if (i % 6 == 0) strut(m, a, {a.x, 4.8f, a.z}, .014f, .014f);
            m.st = light;
            strut(m, a - down, b - down, .081f, .06f);
          }
        }
      }
      for (float end : {-1.f, 1.f}) {
        m.st = quartz;
        float x = end * 10.81f, v = side * 6.14f;
        m.box({x, 2.5f, v}, {.334f, 2.5f, .334f}, 12);
        hold(m, {x - .34f, 0, v - .34f}, {x + .34f, 5, v + .34f}, SF_BRICK);
        m.st = trim;
        m.box({x, .09f, v}, {.35f, .09f, .35f});
        m.st = bronze;
        m.box({x, 4.68f, v}, {.39f, .08f, .39f});
        mallPlants(m, x - end * 2.2f, v, 1.61f);
      }
      m.st = quartz;
      m.box({0, 4.83f, side * 6.14f}, {11.2f, .19f, .48f});
      m.st = light;
      m.box({0, 4.627f, side * 6.14f}, {10.9f, .018f, .03f});
    }
    // Keep the cross aisle between the escalators and the end tables clear.
    for (vec2 pt : {vec2{760, 407}, {787, 380}, {789, 434}, {816, 407}})
      mallAmenity(p, pt, pt.x + pt.y < 1195 ? -PI / 4 : PI * .75f, 0);
    // Tray return at the closed end of the room.
    m.X = p.along({819, 325}, {844, 350});
    m.st = quartz;
    m.box({5.47f, 2.35f, .122f}, {5.42f, 2.35f, .086f});
    m.st = oak;
    m.box({5.47f, 1.59f, .39f}, {2.62f, 1.59f, .27f});
    hold(m, {2.85f, 0, .12f}, {8.09f, 3.19f, .91f}, SF_WOOD);
    m.st = trim;
    m.box({5.47f, 1.4f, .67f}, {2.38f, .48f, .02f});
    for (int j = -2; j <= 2; j++) {
      m.st = quartz;
      m.box({5.47f, 1.39f + j * .244f, .77f}, {2.4f, .015f, .17f});
      m.st = insideMall(0x853535);
      for (int i = -3; i <= 3; i++)
        if (j != 2 && (i * i + j + 4) % 3) m.box({5.47f + .64f * i, 1.44f + j * .244f, .762f}, {.221f, .018f, .168f});
    }
    shopName(m, "TRAY RETURN", 0, 5.47f, 2.49f, .68f, 3.86f, .312f, 0xfff8ed, .31f);
  }

  void masonGuide(const Mall &p, vec2 at, float turn, const char *front, const char *back) {
    MB m = mb();
    for (int i = 0; i < 2; i++) {
      m.X = mAt(p.at(at), p.yaw + turn + i * PI);
      if (!i) {
        m.st = insideMall(0x2d2c32);
        for (float x : {-1.42f, 1.42f}) m.box({x, 4.39f, 0}, {.012f, .99f, .012f});
        m.box({0, 3.41f, 0}, {1.83f, .235f, .051f});
        m.st = insideMall(0xbf9c69, .15f);
        m.box({0, 3.17f, 0}, {1.83f, .018f, .052f});
      }
      shopName(m, i ? back : front, 0, 0, 3.41f, .059f, 3.33f, .243f, 0xfffaf1, .207f);
    }
  }

  // Dark split stone and vertical timber beside the escalator at the old Sears.
  void masonLanding(const Mall &p, vec2 a, vec2 b, const char *name) {
    MB m = mb();
    m.X = p.along(a, b);
    float w = len(b - a) * p.scale;
    m.st = insideMall(0x332e2a);
    m.box({w * .5f, 2.36f, .104f}, {w * .5f, 2.36f, .019f});
    Rng rng(1481);
    for (int j = 0; j < 25; j++) {
      float x = 1.1f;
      while (x < w - 1.11f) {
        float end = std::min(x + rng.r(.36f, 1.27f), w - 1.1f);
        m.st = insideMall(rng.chance(.44f) ? 0x474444 : rng.chance(.5f) ? 0x39383b : 0x514e4a);
        m.bbox({x, .183f * j, .117f}, {end - .006f, .183f * j + .174f, rng.r(.142f, .176f)}, 16);
        x = end;
      }
    }
    for (float side : {-1.f, 1.f}) {
      float x = w * .5f + side * (w * .5f - .55f);
      m.st = insideMall(0x956340, 0, 1);
      m.box({x, 2.36f, .15f}, {.55f, 2.36f, .059f});
      for (float t : {-.47f, .47f}) m.box({x + t, 2.36f, .26f}, {.066f, 2.36f, .081f});
    }
    m.st = insideMall(0xffe5af, .65f);
    m.box({w * .5f, 4.52f, .183f}, {w * .5f - 1.14f, .024f, .022f});
    m.st = insideMall(0x74bdad, .38f);
    for (float side : {-1.f, 1.f}) strut(m, {w * .5f, 3.42f, .21f}, {w * .5f + side * .69f, 2.81f, .21f}, .084f, .124f);
    shopName(m, name, 5, w * .5f, 2.19f, .22f, w - 3.04f, .54f, 0xf4f7ff, .51f);
  }

  // From pictures of the 2016 reopening. Pale stone, silver bases, dark
  // strips by the shop glass and islands of seating on the crossovers.
  void masonHall(const Mall &p) {
    MB m = mb();
    masonGames(p);
    if (!p.rise) masonCinema(p);
    const bool upper = p.rise > 0;
    const float ceiling = upper ? 5.36f : 4.99f;
    Finish white = insideMall(0xf5f2f0, .078f), steel = insideMall(0x928d8f), dark = insideMall(0x29282b);
    Finish lamp = insideMall(0xfff1dc, 1.12f);
    auto column = [&](vec2 q) {
      m.X = mAt(p.at(q), p.yaw);
      m.st = steel;
      m.box({0, .16f, 0}, {.43f, .16f, .43f});
      m.st = insideMall(0xe4dcd4, .054f);
      m.box({0, (ceiling + .32f) * .5f, 0}, {.424f, (ceiling - .32f) * .5f, .424f}, 12);
      m.st = white;
      m.box({0, ceiling - .14f, 0}, {.51f, .16f, .51f});
      hold(m, {-.43f, 0, -.43f}, {.43f, ceiling, .43f}, SF_BRICK);
    };
    auto fern = [&](float x, float z) {
      m.st = dark;
      m.cyl({x, 0, z}, {x, .91f, z}, .24f, .347f, 8);
      hold(m, {x - .28f, 0, z - .28f}, {x + .28f, .93f, z + .28f}, SF_WOOD);
      m.st = insideMall(0x54483f);
      m.cyl({x, .894f, z}, {x, .92f, z}, .32f, .32f, 8);
      Rng rng(100 + int(10 * x));
      for (int i = 0; i < 42; i++) {
        float yaw = 2.4f * i, reach = rng.r(.14f, .55f);
        vec3 dir = yawDir(yaw), side = yawDir(yaw + PI / 2) * rng.r(.036f, .069f);
        vec3 a = vec3{x, .91f, z} + dir * .11f, b = a + dir * (reach * .53f) + vec3{0, .89f - reach, 0};
        vec3 c = a + dir * reach + vec3{0, 1.1f - 1.74f * reach, 0};
        m.st = insideMall(i % 3 == 0 ? 0x799041 : i % 3 == 1 ? 0x315322 : 0x436435);
        m.quad(a, b + side, c, b - side);
      }
    };
    auto rest = [&](vec2 pt, float yaw) {
      m.X = mAt(p.at(pt), p.yaw + yaw);
      for (float x : {-1.41f, 1.41f}) fern(x, 0);
      for (float dir : {-1.f, 1.f})
        prop(PR_LOUNGE, xform(m.X, {0, 0, dir * .52f}), p.yaw + yaw + (dir < 0 ? PI : 0));
    };
    // Edge of the concourse at the shop windows.
    for (auto &b : p.bays) {
      m.X = p.along(b.a, b.b);
      float w = len(b.b - b.a) * p.scale;
      m.st = insideMall(0x71696c, 0, .25f);
      m.bbox({0, .002f, 0}, {w, .008f, 1.12f}, 55);
      m.st = insideMall(0xbc9869, .074f);
      m.bbox({0, 0, 1.12f}, {w, .009f, 1.153f}, 55);
      m.st = white;
      m.bbox({0, 4.18f, 0}, {w, ceiling - .05f, 1.38f});
      m.st = dark;
      m.box({w / 2, 4.169f, 1.12f}, {w / 2 - .09f, .014f, .046f}, 8);
      m.st = lamp;
      m.box({w / 2, ceiling - .105f, 1.393f}, {w / 2 - .02f, .032f, .017f});
      for (float x = .65f; x < w - .35f; x += 1.65f) m.box({x, 4.17f, .82f}, {.044f, .016f, .044f});
    }
    for (float x : {329.f, 390.f, 456.f, 516.f, 565.f, 644.f, 703.f}) {
      if (x != 703) column({x, 473});
      if (x != 516 && x != 565) column({x, 503});
    }
    for (float side : {-1.f, 1.f}) {
      m.X = mAt(p.at({509, 488}), p.yaw);
      float z = side * (upper ? 6.69f : 4.92f);
      m.st = white;
      m.box({0, ceiling - .12f, z}, {57, .132f, .51f});
      m.st = lamp;
      m.box({0, ceiling - .067f, z - side * .52f}, {57, .033f, .013f});
      m.st = dark;
      m.box({0, ceiling - .253f, z + side * .27f}, {57, .009f, .037f});
      m.st = insideMall(0xc6bda8, 0, .2f);
      m.box({0, .003f, side * 4.62f}, {57, .002f, .24f}, 55);
    }
    for (float z : {555.f, 609.f, 666.f}) {
      column({520, z});
      column({556, z});
    }
    for (float x : {608.f, 696.f}) {
      column({x, 684});
      column({x, 721});
    }
    for (float side : {-1.f, 1.f}) {
      m.X = mAt(p.at({538, 609}), p.yaw);
      m.st = white;
      m.box({side * 5.72f, ceiling - .119f, 0}, {.39f, .122f, 22});
      m.st = lamp;
      m.box({side * 5.32f, ceiling - .106f, 0}, {.016f, .043f, 21.96f});
      m.st = insideMall(0xc6bda8, 0, .2f);
      m.box({side * 5.58f, .003f, 0}, {.24f, .002f, 22}, 55);
    }
    // A return at each side of centre court exposes the back of a shop.
    for (float side : {-1.f, 1.f}) {
      float x = side < 0 ? (upper ? 502 : 512) : (upper ? 575 : 565);
      vec2 a{x, upper ? 518.f : 511.f}, b{x, upper ? 563.f : 557.f};
      if (side < 0) std::swap(a, b);
      mallPoster(p, a, b, side < 0 ? 1 : 3);
      m.X = p.along(a, b);
      float w = len(b - a) * p.scale;
      m.st = insideMall(0x714a34, 0, 1);
      m.box({w / 2, 2.09f, .091f}, {w / 2, 2.06f, .015f});
      m.st = dark;
      m.box({w / 2, 4.23f, .37f}, {w / 2, .09f, .44f});
      m.box({w / 2, .11f, .124f}, {w / 2, .11f, .042f});
      m.st = lamp;
      m.box({w / 2, 4.12f, .75f}, {w / 2, .022f, .036f});
      fern(w / 2, .57f);
    }
    if (upper) {
      for (float x : {390.f, 455.f, 643.f}) rest({x, 488}, PI / 2);
      rest({538, 639}, 0);
      rest({751, 654}, 0);
      rest({715, 704}, PI / 2);
      rest({475, 748}, -PI / 4);
      mallAmenity(p, {609, 703}, PI / 2, 2);
      mallPoster(p, {791, 691}, {794, 733}, 2);
      masonGuide(p, {461, 774}, PI / 4, "CENTRE COURT", "HIGH SCORE");
      for (vec2 q : {vec2{735, 550}, {735, 616}, {774, 550}, {774, 616}}) column(q);
      for (vec2 q : {vec2{327, 488}, {580, 488}, {752, 520}}) mallAmenity(p, q, PI / 2, 2);
      for (vec2 q : {vec2{513, 488}, {709, 500}, {537, 550}}) mallAmenity(p, q, 0, 0);
      masonLanding(p, {131, 408}, {131, 365}, "MASONVILLE PLACE");
      mallPoster(p, {337, 391}, {374, 365}, 1);
      rest({800, 348}, PI / 4);
      rest({149, 365}, 0);
      masonGuide(p, {354, 395}, -PI / 4, "EXIT   1", "CENTRE COURT");
      masonGuide(p, {820, 327}, PI / 4, "EXIT   2", "FOOD COURT");
      mallPoster(p, {814, 338}, {796, 320}, 0);
      for (auto &sky : p.lights) {
        m.X = mAt(p.at(sky.at), p.yaw + sky.turn);
        for (float s : {-1.f, 1.f}) {
          m.st = white;
          m.box({0, ceiling - .193f, s * (sky.b + .15f)}, {sky.a + .39f, .2f, .23f});
          m.box({s * (sky.a + .15f), ceiling - .193f, 0}, {.23f, .2f, sky.b - .075f});
          m.st = lamp;
          m.box({0, ceiling - .07f, s * (sky.b + .39f)}, {sky.a + .36f, .048f, .017f});
          m.box({s * (sky.a + .39f), ceiling - .07f, 0}, {.017f, .048f, sky.b + .36f});
        }
      }
    } else {
      for (float x : {354.f, 421.f, 596.f, 671.f}) rest({x, 488}, 0);
      rest({538, 608}, PI / 2);
      rest({654, 703}, 0);
      // The broad back of the staircase faces the passage to the south wing.
      m.X = mAt(p.at({544, 536}), p.yaw);
      m.st = insideMall(0x3d302a);
      m.box({0, 2.49f, .05f}, {2.65f, 2.49f, .055f});
      m.st = insideMall(0xb87e4c, 0, 1);
      for (int j = -20; j <= 20; j++) m.box({j * .129f, 2.51f, .123f}, {.045f, 2.46f, .026f});
      m.st = dark;
      m.box({0, 3.36f, .159f}, {2.36f, .58f, .039f});
      m.st = lamp;
      m.box({0, 4.87f, .168f}, {2.55f, .023f, .026f});
      shopName(m, "MASONVILLE PLACE", 3, 0, 3.53f, .204f, 4.08f, .401f, 0xfff4df, .24f);
      shopName(m, "Centre Court", 10, 0, 3.08f, .204f, 2.35f, .263f, 0xffd998, .17f);
      fern(-1.85f, .58f);
      fern(1.85f, .58f);
      mallAmenity(p, {544, 538}, 0, 2);
      masonDining(p);
      masonService(p);
      masonStore(p);
      rest({464, 758}, -PI / 4);
      mallAmenity(p, {521, 708}, PI / 4, 2);
      mallAmenity(p, {497, 829}, -PI / 4, 0);
      masonGuide(p, {504, 838}, -PI / 4, "CENTRE COURT", "EXIT   5");
      mallPoster(p, {559, 835}, {535, 814}, 1);
      masonLanding(p, {124, 391}, {124, 352}, "THE FORKS OUTDOORS");
      mallPoster(p, {180, 406}, {139, 406}, 0);
      masonGuide(p, {157, 320}, PI, "CENTRE COURT", "EXIT   6");
      rest({136, 366}, PI / 2);
      mallAmenity(p, {190, 367}, PI / 4, 2);
      mallAmenity(p, {151, 352}, 0, 0);
      for (vec2 pt : {vec2{178, 369}, {213, 406}, {271, 464}}) column(pt);
      rest({919, 594}, 0);
      rest({789, 641}, -PI / 4);
      masonGuide(p, {757, 483}, -PI / 4, "FOOD COURT", "CINEMAS     EXIT   3");
      masonGuide(p, {951, 595}, -PI / 2, "FOOD COURT", "CINEMAS     EXIT   3");
      masonGuide(p, {806, 762}, -PI / 4, "EXIT   5", "EXIT   4");
      mallAmenity(p, {857, 599}, PI / 2, 2);
      mallPoster(p, {820, 815}, {734, 729}, 1);
      for (vec2 pt : {vec2{797, 494}, {846, 550}, {899, 585}, {944, 606}, {796, 672}, {778, 733}}) column(pt);
      for (vec2 pt : {vec2{777, 481}, {818, 522}, {817, 616}, {755, 687}}) prop(PR_KIOSK, p.at(pt), p.yaw + (pt.y < 575 ? PI / 4 : -PI / 4));
      for (vec2 q : {vec2{324, 488}, {476, 488}, {637, 488}, {590, 703}, {714, 703}})
        prop(PR_KIOSK, p.at(q), p.yaw);
      for (vec2 q : {vec2{288, 476}, {568, 488}, {539, 675}}) mallAmenity(p, q, PI / 2, 2);
      for (vec2 q : {vec2{375, 488}, {502, 488}, {687, 488}, {551, 582}}) mallAmenity(p, q, 0, 0);
    }
    for (auto &atm : p.machines) mallAmenity(p, atm.at, atm.angle, 1);
  }
