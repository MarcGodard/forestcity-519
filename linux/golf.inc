  // Words for golf carts, part of Take. cart=k  the one he sits in or was just put: 0 empty, 1 with bags, 2 the park's    golfscan=1  whether the rows and paths of golf.h are free
  // standing=r  trees, posts and fences of the map within r m of him    cartlog=1  speed, lean and place of his cart and of those with golfers, twice a second (give a span)
  // golfeye=ahead,right,up  the picture is taken from there beside the first cart that is on its way (give a span)
  bool golfWord(const Cue &c) {
    if (c.what == "cart") {
      if (const int i = hero.veh >= 0 ? hero.veh : put; i >= 0) cars.v[i].col = c.n[0] == 2 ? GROUNDS : c.n[0] == 1 ? BAGGED : CART_PAINT;
      return true;
    }
    if (c.what == "standing") {  // what of the map stands within n m, and the ground there
      const TownTile &t = gTown.get(gTown.ix(hero.p.x), gTown.iz(hero.p.z));
      const vec2 h{hero.p.x, hero.p.z};
      for (auto &q : t.tree) if (len(q.p - h) < c.n[0]) fprintf(stderr, "standing tree %.1f %.1f kind %d size %d\n", q.p.x, q.p.y, q.kind, q.size);
      for (auto &q : t.fixed) if (len(q.p - h) < c.n[0]) fprintf(stderr, "standing fixed %.1f %.1f kind %d\n", q.p.x, q.p.y, q.kind);
      for (auto &q : t.fence) if (len(q.a - h) < c.n[0] || len(q.b - h) < c.n[0]) fprintf(stderr, "standing fence %.1f %.1f to %.1f %.1f kind %d\n", q.a.x, q.a.y, q.b.x, q.b.y, q.kind);
      if (const auto *s = Kit::shed())
        for (float x : {-4.5f, 0.f, 3.f}) for (float z : {-1.5f, 1.5f}) { const vec3 p = s->at({x, 0, z}); fprintf(stderr, "standing shed %.1f %.1f floor %.3f lift %.3f\n", p.x, p.z, s->p.y, gTown.lift(p.x, p.z)); }
      return true;
    }
    if (c.what != "golfscan") return false;
    const Town::Glance few;
    for (auto &w : Golf::rows()) {
      int free_ = 0;
      for (int i = 0; i < w.n; i++) free_ += Golf::fits(w.at + w.step * (float)i, w.yaw * PI / 180);
      fprintf(stderr, "golfscan row at %.0f %.0f: %d of %d carts fit, class %d\n", w.at.x, w.at.y, free_, w.n, (int)gTown.at(w.at.x, w.at.y));
    }
    int all = 0, wet = 0, steep = 0, held = 0;
    for (auto &w : Golf::ways())
      for (int back = 0; back < 2; back++) {
        std::vector<vec2> p;
        GolfCarts::append(p, (int)(&w - Golf::ways().data()) | back << 16, 0);
        for (size_t i = 0; i + 1 < p.size(); i++) {
          const vec2 d = p[i + 1] - p[i];
          if (len(d) < .1f) continue;
          all++;
          const TownClass k = gTown.at(p[i].x, p[i].y);
          const float up = (gTown.height(p[i + 1].x, p[i + 1].y) - gTown.height(p[i].x, p[i].y)) / len(d);
          const bool bad = k == TC_WATER || k == TC_ROAD || k == TC_DECK, no = !bad && !Golf::fits(p[i], atan2f(d.y, d.x));
          wet += bad, held += no, steep += fabsf(up) > .28f;
          if (bad || no || fabsf(up) > .28f) fprintf(stderr, "golfscan %.1f %.1f class %d%s grade %.2f\n", p[i].x, p[i].y, (int)k, no ? " held" : "", up);
        }
      }
    int shut = 0;
    for (int i = 0; i < (int)Golf::ways().size(); i++) shut += !golfCarts.good(i);
    fprintf(stderr, "golfscan: %d of %d paths left out\n", shut, (int)Golf::ways().size());
    fprintf(stderr, "golfscan: %d points, %d on water, road or deck, %d held by a tree, post or wall, %d steep\n", all, wet, held, steep);
    return true;
  }
  static void cartLog(int i) {
    if (i % 30) return;
    const auto say = [&](const char *who, const Vehicle &v) {
      fprintf(stderr, "cartlog %.1f %s p %.1f %.2f %.1f v %.1f km/h up %.2f lean %.1f fuel %.3f health %.2f drv %d\n", i / 60.f, who, v.p.x, v.p.y, v.p.z, v.speed() * 3.6f, v.up().y, asinf(clampf(v.right().y, -1, 1)) * 180 / PI, v.fuel, v.health, v.driver);
    };
    if (hero.veh >= 0) say("his", cars.v[hero.veh]);
    for (auto &q : golfCarts.run) say(q.rest > 0 ? "rests" : q.stuck > 3 ? "stuck" : q.wait > 0 ? "waits" : "golfer", cars.v[q.car]);
    int row = 0, real = 0;
    for (int k : traffic.near_)
      if (const auto &s = traffic.spot[k]; s.golf) row += s.in, real += s.car >= 0;
    fprintf(stderr, "cartlog %.1f row %d, real %d, open %d, hero %.1f %.1f %.1f mode %d\n", i / 60.f, row, real, Golf::open(), hero.p.x, hero.p.y, hero.p.z, (int)hero.mode);
    for (auto &v : cars.v)
      if (v.on && v.kind == VK_CART && v.mission) say("park", v);
  }
  static void golfEye(View &v, const float *n) {
    static uint32_t who = 0;
    const Vehicle *c = nullptr;
    for (auto &q : golfCarts.run)
      if (q.rest <= 0 && (!c || cars.v[q.car].gen == who)) c = &cars.v[q.car];
    if (!c) return;
    who = c->gen;
    v.at = c->p + vec3{0, .9f, 0}, v.eye = c->at({n[0], 0, n[1]}) + vec3{0, n[2], 0};
  }
