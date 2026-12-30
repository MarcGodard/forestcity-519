  // The sedan uses Traffic::Spot so damage, keys and driving work as on the street.
  void mallShowroom(MB m, float w) {
    Finish paint = insideMall(0xe9edf3, .072f), black = insideMall(0x202328), light = insideMall(0xf3fbff, .89f);
    float c = w * .5f;
    for (float x : {c - 3, c + 3}) {
      m.st = black;
      for (float s : {-2.51f, 2.51f}) m.box({x + s, 3.96f, -4.7f}, {.132f, .049f, 3.68f});
      for (float z : {-1.15f, -8.25f}) m.box({x, 3.96f, z}, {2.48f, .049f, .132f});
      m.st = light;
      for (float s : {-2.51f, 2.51f}) m.box({x + s, 3.9f, -4.7f}, {.079f, .018f, 3.63f});
      for (float z : {-1.15f, -8.25f}) m.box({x, 3.9f, z}, {2.48f, .018f, .079f});
    }
    // Paint chips, upholstery samples and a wall charger.
    m.st = black;
    m.box({c, 1.42f, -13.31f}, {5.6f, 1.05f, .096f});
    m.box({c + 2.68f, .55f, -2.84f}, {.21f, .54f, .14f});
    m.box({c + 2.68f, 1.12f, -2.84f}, {.41f, .245f, .12f});
    hold(m, {c + 2.29f, 0, -3}, {c + 3.06f, 1.31f, -2.68f}, SF_METAL);
    m.st = paint;
    m.box({c + 2.68f, 1.12f, -2.715f}, {.37f, .21f, .01f});
    shopName(m, "RANGE", 0, c + 2.68f, 1.208f, -2.694f, .44f, .095f, 0x191c21);
    shopName(m, "511 KM", 0, c + 2.68f, 1.04f, -2.694f, .56f, .132f, 0xab343a);
    const unsigned colours[] = {0xc12b2b, 0xc1cbcb, 0x274783, 0xeae9e2, 0x635957, 0x933d26, 0x444648, 0xf0deca};
    for (int j = 0; j < 8; j++) {
      float x = c - 4.86f + j * 1.16f;
      m.st = insideMall(colours[j]);
      m.box({x, 1.53f, -13.16f}, {.464f, .56f, .061f});
      m.st = paint;
      m.box({x, .84f, -13.1f}, {.17f, .033f, .015f});
    }
    m.box({c + 4.7f, 1.5f, -13.09f}, {.205f, .39f, .17f});
    m.st = insideMall(0x3bffcb, .68f);
    m.box({c + 4.7f, 1.7f, -12.91f}, {.124f, .019f, .018f});
    m.st = black;
    for (int i = 0; i < 14; i++) {
      auto pt = [&](int k) { return vec3{c + 4.7f + .343f * cosf(k * PI / 7), 1.1f + .61f * sinf(k * PI / 7), -12.97f}; };
      strut(m, pt(i), pt(i + 1), .034f, .034f);
    }
    float yaw = atan2f(m.X.m[2], m.X.m[0]);
    for (float s : {-1.f, 1.f}) prop(PR_LOUNGE, xform(m.X, {c + s * 4.15f, 0, -9.8f}), yaw);
    mallPlants(m, c + 5.21f, -4.1f, 1.17f);
  }

  void mallRestaurant(MB m, const Mall::Bay &q, const Fascia &f, float w, float till, float left, float right) {
    float c = w * .5f, yaw = atan2f(m.X.m[2], m.X.m[0]);
    Finish oak = insideMall(0x85502f, 0, 1), bronze = insideMall(0xae8457), lamp = insideMall(0xffce8b, .64f);
    for (float z = 2.22f; z < till + .5f; z += 3.16f) {
      for (float x = c - 2.8f; x > z * left + 1.31f; x -= 2.55f)
        prop(PR_DINING, xform(m.X, {x, 0, -z}), yaw);
      for (float x = c + 2.8f; x < w + z * right - 1.31f; x += 2.55f)
        prop(PR_DINING, xform(m.X, {x, 0, -z}), yaw);
      for (float x : {c - 2.8f, c + 2.8f}) {
        m.st = bronze;
        m.cyl({x, 2.45f, -z}, {x, 4.05f, -z}, .014f, .014f, 6);
        m.st = oak;
        m.cyl({x, 2.38f, -z}, {x, 2.75f, -z}, .42f, .077f, 12);
        m.st = lamp;
        m.cyl({x, 2.36f, -z}, {x, 2.4f, -z}, .37f, .37f, 12);
      }
    }
    m.st = oak;
    for (int j = -6; j <= 6; j++) m.box({c + j * .39f, 3.56f, -till}, {.077f, .14f, .81f});
    MB grill = m;
    grill.X = m.X * mTrans({c - 2.32f, 0, -till + .26f});
    mallKitchen(grill, f, 4.64f, 1.26f, Mall::menu(q.store));
  }

  void mallSports(MB m, float w, bool signs = true) {
    float c = w * .5f;
    Finish dark = insideMall(0x30343b), steel = insideMall(0x8c8b84);
    const unsigned team[] = {0xf5bc36, 0xb4292a, 0x137e89, 0xf1eada};
    for (int i : {-1, 1}) {
      float x = c + i * 4.3f;
      m.st = dark;
      m.box({x, .112f, -3.07f}, {1.62f, .11f, .48f});
      hold(m, {x - 1.62f, 0, -3.55f}, {x + 1.62f, 2, -2.59f}, SF_METAL);
      m.st = steel;
      for (float t : {-1.48f, 1.48f}) m.box({x + t, .73f, -3.13f}, {.044f, .66f, .044f});
      m.box({x, 1.28f, -3.13f}, {1.49f, .034f, .04f});
      for (int j = 0; j < 8; j++) {
        float u = x + (j - 3.5f) * .354f;
        vec3 foot{u - .105f, .23f, -3}, tip{u + .105f, 1.91f + (j % 3) * .08f, -3};
        m.st = insideMall(team[j / 2]);
        if (i < 0) {
          strut(m, foot, tip, .043f, .04f);
          m.st = dark;
          strut(m, foot, foot + vec3{-.24f, .027f, .02f}, .08f, .044f);
          strut(m, tip, tip - vec3{.032f, .251f, 0}, .052f, .048f);
        } else {
          strut(m, foot, tip, .04f, .203f, true);
          m.ball(tip, {.1f, .11f, .026f}, 6, 4);
          m.st = dark;
          for (float y : {.69f, 1.16f}) m.box({u, y, -2.97f}, {.095f, .053f, .074f});
        }
      }
      if (!signs) continue;
      for (int j = 0; j < 3; j++) {
        float a = c + i * 6.2f, z = -3.1f - 11.f * j;
        m.st = dark;
        for (float t : {-1.46f, 1.46f}) m.box({a + t, 3.67f, z}, {.012f, .38f, .012f});
        m.box({a, 3.12f, z}, {1.72f, .286f, .075f});
        const char *name = j == 0 ? (i < 0 ? "HOCKEY" : "SNOW") : j == 1 ? "TRAINING" : "FOOTWEAR";
        shopName(m, name, 5, a, 3.12f, z + .086f, 2.92f, .34f, 0xffefcc, .22f);
      }
    }
  }

  // Maple demonstration tables in the computer shop, two devices to each side.
  void mallComputers(MB m, float w, float d) {
    Finish maple = insideMall(0xd8aa77, 0, 1), metal = insideMall(0xb9bdc4), dark = insideMall(0x242129);
    const unsigned ink[] = {0x2e9bcb, 0xc26596, 0x7c65cf, 0x439d7f};
    for (int j = 0; j < 6; j++) {
      float z = -3.1f - j * 3.84f;
      if (-z > d - 2.7f) break;
      for (int i : {-1, 1}) {
        float x = w / 2 + i * 4.19f;
        m.st = maple;
        m.box({x, .866f, z}, {1.88f, .064f, .67f});
        for (float s : {-1.73f, 1.73f}) m.box({x + s, .412f, z}, {.08f, .414f, .666f});
        hold(m, {x - 1.87f, 0, z - .67f}, {x + 1.87f, .93f, z + .67f}, SF_WOOD);
        m.st = insideMall(0xf8fbff, .48f);
        m.box({x, 3.996f, z}, {2.06f, .024f, 1.25f});
        for (float s : {-1.f, 1.f})
          for (float a : {-1.f, 1.f}) {
            float u = x + a * .89f, v = z + s * .23f;
            bool laptop = (j + i + 1) % 3 != 0;
            float y = laptop ? 1.087f : 1.29f, h = laptop ? .126f : .201f, r = h * 1.66f;
            m.st = metal;
            m.box({u, .943f, v + s * .159f}, {.214f, .013f, .137f});
            if (!laptop) m.box({u, 1.023f, v - s * .04f}, {.062f, .098f, .033f});
            m.st = dark;
            m.box({u, .958f, v + s * .142f}, {.198f, .004f, .074f});
            m.box({u, y, v}, {r, h, .016f});
            m.st = insideMall(ink[(j + (a > 0) + (i > 0)) % 4], .31f);
            m.box({u, y, v + s * .017f}, {r - .009f, h - .009f, .003f});
            m.st = insideMall(0xe4effa, .32f);
            m.box({u, y - h * .72f, v + s * .022f}, {r * .65f, .008f, .002f});
            m.box({u + .48f, .936f, v + s * .13f}, {.082f, .006f, .119f});
          }
      }
    }
  }
