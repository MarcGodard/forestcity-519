  // A printed illustration on the light box above the pass.
  static void mallDish(MB m, const Mall::Menu &meal, float x, float y, float scale) {
    float z = -2.661f;
    auto point = [&](float u, float v) { return vec3{x + u * scale, y + v * scale, z}; };
    auto band = [&](unsigned colour, float u, float v, float bottom, float top, float height) {
      m.st = insideMall(colour, .16f);
      z += .0018f;
      m.quad(point(u - bottom, v), point(u + bottom, v), point(u + top, v + height), point(u - top, v + height));
    };
    auto oval = [&](unsigned colour, float u, float v, float rx, float ry) {
      m.st = insideMall(colour, .16f);
      z += .0018f;
      for (int i = 0; i < 6; i++) {
        float a = PI * i / 6, b = PI * (i + 1) / 6;
        float l = u - rx * cosf(a), r = u - rx * cosf(b), h = ry * sinf(a), k = ry * sinf(b);
        m.quad(point(l, v - h), point(r, v - k), point(r, v + k), point(l, v + h));
      }
    };
    const unsigned bun = 0xf2a745, leaf = 0x94b543, red = 0xde4b2a, crust = 0xb85022, cheese = 0xffce51;
    const unsigned ink = 0x2d201f, roast = 0x65321e, paper = 0xfff6dc;
    int k = meal.kind;
    oval(0x241c1a, 0, -.61f, .82f, .085f);
    if (k == Mall::BURGERS) {
      oval(bun, 0, -.39f, .75f, .21f);
      oval(roast, 0, -.25f, .82f, .185f);
      band(cheese, 0, -.2f, .68f, .82f, .12f);
      oval(red, .02f, -.06f, .71f, .099f);
      for (int i = -2; i <= 2; i++) oval(leaf, .31f * i, .05f, .23f, .10f);
      oval(bun, 0, .26f, .79f, .34f);
      band(bun, 0, .11f, .75f, .79f, .15f);
      for (int i = -2; i <= 2; i++) oval(paper, .236f * i, .47f - .032f * i * i, .044f, .022f);
    } else if (strstr(meal.dish, "slice")) {
      band(cheese, 0, -.64f, .01f, .74f, 1.04f);
      oval(bun, 0, .43f, .8f, .13f);
      for (int i : {-1, 0, 1}) oval(red, i * .279f, i ? .182f : -.141f, .126f, .126f);
    } else if (strstr(meal.dish, "sushi")) {
      for (int i : {0, -1, 1}) {
        float a = i * .47f, b = i ? -.12f : .21f;
        band(ink, a, b - .37f, .346f, .36f, .44f);
        oval(ink, a, b - .37f, .346f, .143f);
        oval(paper, a, b + .064f, .33f, .17f);
        oval(i ? red : leaf, a, b + .064f, .164f, .092f);
      }
    } else if (k == Mall::CAFE) {
      band(paper, 0, -.6f, .31f, .447f, 1.05f);
      band(meal.colour, 0, -.37f, .35f, .4f, .48f);
      band(ink, 0, .43f, .51f, .46f, .13f);
      oval(cheese, 0, -.128f, .114f, .137f);
    } else if (k == Mall::SCOOPS) {
      band(bun, 0, -.68f, .013f, .366f, .84f);
      oval(0xe8828b, .09f, .17f, .366f, .34f);
      oval(paper, -.14f, .403f, .326f, .32f);
    } else if (k == Mall::WOK || k == Mall::CANDY || strstr(meal.dish, "salad")) {
      oval(ink, 0, .08f, .842f, .211f);
      for (int i = -3; i <= 3; i++) {
        unsigned c = k == Mall::CANDY ? (i % 2 ? paper : cheese) : i % 2 ? leaf : i ? red : cheese;
        oval(c, .207f * i, .248f - .019f * i * i, .2f, .17f);
      }
      band(paper, 0, -.55f, .39f, .847f, .62f);
      band(meal.colour, 0, -.148f, .687f, .757f, .096f);
      oval(paper, 0, -.55f, .41f, .05f);
    } else if (strstr(meal.dish, "tacos")) {
      oval(bun, .08f, .01f, .78f, .53f);
      for (int i = -3; i <= 3; i++) oval(i % 2 ? leaf : red, i * .206f, .17f - .025f * i * i, .14f, .135f);
      oval(cheese, -.05f, -.27f, .81f, .32f);
    } else if (k == Mall::PITA || k == Mall::SUBS || k == Mall::DOGS) {
      oval(bun, 0, .151f, .87f, .32f);
      for (int i = -2; i <= 2; i++) oval(leaf, .32f * i, .04f, .22f, .144f);
      oval(k == Mall::DOGS ? crust : roast, 0, -.028f, .91f, .123f);
      oval(cheese, 0, -.311f, .87f, .25f);
    } else {
      oval(paper, 0, -.26f, .913f, .309f);
      for (int i = -2; i <= 2; i++) band(i % 2 ? cheese : bun, i * .139f - .37f, -.22f, .05f, .055f, .713f - i * .065f);
      oval(leaf, .42f, .01f, .36f, .246f);
      oval(k == Mall::CHICKEN ? bun : crust, .176f, -.189f, .49f, .211f);
      for (int i = 0; i < 4; i++) band(roast, i * .17f - .095f, -.28f, .02f, .02f, .19f);
    }
  }

  void mallMenu(MB m, const Mall &p, const Mall::Bay &q, float w, const Mall::Menu &meal) {
    const bool snack = (q.store.trade | 32) == 'y';
    const int k = meal.kind;
    const bool cafe = k == Mall::CAFE;
    const bool light = cafe || k == Mall::SCOOPS || k == Mall::SUBS || k == Mall::BURGERS || k == Mall::PITA;
    const unsigned paper = 0xfff3d7, ink = 0x242323, text = light ? ink : paper;
    const float flip = k % 2 ? -1.f : 1.f;
    float c = w * .5f, h = w * .204f, x = c - flip * w * .222f;
    m.st = insideMall(ink);
    m.box({c, 2.285f, -2.793f}, {w * .455f, .44f, .075f});
    m.st = insideMall(meal.colour, .046f);
    m.box({x, 2.285f, -2.705f}, {h, .419f, .014f});
    float r = std::min(.324f, h * .438f);
    mallDish(m, meal, x - h + r + .036f, 2.28f, r);
    float label = x + r, width = 2 * (h - r) - .115f;
    shopName(m, meal.dish, cafe ? 5 : 0, label, 2.45f, -2.67f, width, .228f, paper, .27f);
    shopName(m, snack ? "$8" : "$12", 0, label, 2.115f, -2.67f, width, .321f, 0xffdf81, .26f);
    for (int i = 0; i < 2; i++) {
      float u = c + flip * (.116f + i * .222f) * w, a = .107f * w;
      m.st = insideMall(light ? paper : ink, light ? .115f : .02f);
      m.box({u, 2.285f, -2.705f}, {a, .419f, .017f});
      m.st = insideMall(meal.colour, .085f);
      m.box({u, 2.633f, -2.681f}, {a, .058f, .009f});
      const char *heading = i ? (cafe ? "Hot drinks" : "Drinks") : snack ? "Treats" : "Menu";
      shopName(m, heading, cafe ? 4 : 0, u, 2.447f, -2.667f, 1.8f * a, .19f, light ? meal.colour : 0xffda8a, .18f);
      shopName(m, i ? "TEA   2" : meal.main, 0, u, 2.216f, -2.67f, 1.78f * a, .138f, text, .13f, false);
      shopName(m, i ? (cafe ? "COCOA   5" : "POP   3") : meal.side, 0, u, 2.032f, -2.67f, 1.78f * a, .138f, text, .13f, false);
    }
    // Face the two party walls independently so the trim follows a tapered bay.
    for (bool right : {false, true}) {
      vec2 front = right ? q.b : q.a, back = right ? q.right : q.left;
      float depth = len(back - front) * p.scale;
      if (depth < 3) continue;
      float end = std::min(3.42f, depth - .24f);
      m.X = right ? p.along(back, front) : p.along(front, back);
      float centre = (end + .18f) / 2, span = (end - .18f) / 2;
      if (right) centre = depth - centre;
      unsigned tile = light ? 0xc9c4b8 : k == Mall::CHICKEN ? 0x874d36 : k == Mall::WOK ? 0x35393a : 0x4a4542;
      m.st = cafe ? insideMall(0x714b37, 0, 1) : insideMall(tile);
      m.box({centre, 1.572f, .094f}, {span, 1.446f, .012f});
      m.st = insideMall(meal.colour);
      m.box({centre, 1.027f, .111f}, {span, .097f, .009f});
      if (!cafe) {
        m.st = insideMall(light ? 0x9d9586 : k == Mall::CHICKEN ? 0xb37d64 : 0x635f59);
        for (int j = 0; j < 10; j++) m.box({centre, 1.256f + j * .158f, .109f}, {span, .004f, .002f}, 31);
      }
      m.st = insideMall(0xffdf9e, .52f);
      m.box({centre, 2.834f, .118f}, {span, .024f, .017f});
    }
  }
