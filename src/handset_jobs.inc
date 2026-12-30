// Inside Handset. A solid line follows the streets, dots lead to an estimated second drop.
  static unsigned colour() { return gigs.as == Gigs::DRIVER ? 0x60f6ed : 0xffb44b; }
  static std::string street(const Gigs::Place &p) { return p.name.substr(0, p.name.find(',')); }
  static void stroke(vec2 a, vec2 b, float w, vec4 tone) {
    const vec2 d = b - a;
    Ink::Turn angle(ink, a.x, a.y, atan2f(d.y, d.x));
    ink.box(a.x - w * .5f, a.y - w * .5f, len(d) + w, w, w * .5f, tone);
  }
  static void route(const std::vector<Gigs::Order> &orders, vec2 mid, float radius) {
    if (!orders[0].map) return;
    const auto &m = *orders[0].map;
    const bool small = radius < 60, twin = orders.size() > 1;
    const vec2 last = m.point(orders.back().to.road);
    const float size = (radius - 10) / std::max({.5f, fabsf(last.x), fabsf(last.y)});
    ink.box(mid.x - radius, mid.y - radius, radius * 2, radius * 2, 13, c(0x243858), c(0x112137), 1, c(0x485d79));
    // Clip roads just inside the glass, including roads that pass through both edges.
    const float r = (radius - 5) / size;
    for (auto &s : m.streets) {
      if (small && !s.main && m.streets.size() > 170) continue;
      const vec2 d = s.b - s.a;
      float lo = 0, hi = 1;
      const auto span = [&](float x, float dx) {
        if (fabsf(dx) < .00001f) return fabsf(x) < r;
        const float u = (-r - x) / dx, v = (r - x) / dx;
        lo = std::max(lo, std::min(u, v)), hi = std::min(hi, std::max(u, v));
        return lo < hi;
      };
      if (!span(s.a.x, d.x) || !span(s.a.y, d.y)) continue;
      stroke(mid + (s.a + d * lo) * size, mid + (s.a + d * hi) * size, s.main ? 1.8f : 1, c(s.main ? 0x4b6380 : 0x384d6a));
    }
    const auto leg = [&](const std::vector<vec2> &pts, unsigned col) {
      for (size_t i = 1; i < pts.size(); i++) stroke(mid + pts[i - 1] * size, mid + pts[i] * size, small ? 2.6f : 4, c(col));
    };
    leg(m.fetch, gigs.aboard ? 0x77879e : snow);
    leg(m.trip, orders[0].done ? 0x77879e : colour());
    const auto dot = [&](vec2 v, unsigned col) {
      const vec2 p = mid + v * size;
      ink.disc(p.x, p.y, small ? 4 : 6, c(col), 1.6f, c(night));
    };
    dot(m.trip.front(), snow);
    dot(m.trip.back(), colour());
    if (twin) {
      vec2 a = mid + m.trip.back() * size, d = (last - m.trip.back()) * size;
      for (float i = 4; i < len(d); i += 5) {
        const vec2 p = a + norm(d) * i;
        ink.disc(p.x, p.y, 1.6f, c(colour()));
      }
      dot(last, colour());
    }
    const vec2 me = m.point(hero.p);
    if (std::max(fabsf(me.x), fabsf(me.y)) <= r) {
      const vec2 p = mid + me * size;
      ink.disc(p.x, p.y, small ? 4 : 6, c(0x207aff), 1.7f, c(snow));
    }
  }
  static void rating(float x, float y) {
    ink.icon(IC_STAR, x, y, 17, c(0xffd267));
    ink.text(FN_BODY, 16, x + 11, y, c(snow), fmt("%.2f", gigs.rating));
  }
  static void offers() {
    const int n = gigs.placesOnPage();
    const auto accent = c(colour()), pale = c(0xc2d8ee);
    ink.box(10, 10, 280, 579, 30, c(gigs.as == Gigs::DRIVER ? 0x114957 : 0x602e25), c(night));
    ink.fit(FN_CAPS, 26, 25, 66, accent, Gigs::app(gigs.as), 174);
    rating(215, 66);
    ink.fit(FN_BODY, 16, 26, 96, c(snow), gigs.nextRank(), 248);
    ink.box(26, 115, 248, 4, 2, c(0x15233c));
    const float base = n == 1 ? 1.f : n == 2 ? 4.f : 4.8f;
    const float goal = n == 1 ? 4.f : n == 2 ? 4.8f : 4.9f;
    ink.box(26, 115, 248 * sat((gigs.rating - base) / (goal - base)), 4, 2, accent);
    const char *why = gigs.bar(gigs.as);
    if (!why && hero.heat > 0) why = "Lose the police";
    if (!why && missions.restT > 0) why = "Between trips";
    for (int i = 0; i < n; ++i) {
      const float y = 136 + 110 * i;
      const bool on = i == (int)gigs.at;
      ink.box(21, y, 258, 103, 14, c(on ? 0x233c54 : 0x102034), c(on ? 0x19384a : 0x0c1b30), on ? 2 : 1, on ? accent : c(snow, .18f));
      if (i >= (int)gigs.choices.size()) {
        ink.text(FN_BODY, 16, 150, y + 52, pale, why ? why : "Looking nearby...", 0);
        continue;
      }
      const auto &b = gigs.choices[i];
      const auto &o = b.front();
      route(b, {67, y + 60}, 37);
      ink.fit(FN_CAPS, 19, 31, y + 15, c(mint), "$" + commas(Gigs::total(b)), 74);
      ink.fit(FN_BODY, 16, 112, y + 12, accent, o.kind == Gigs::REGULAR ? o.who + ", big tip" : Gigs::special(o), 157);
      Riding::busName(street(o.from), 112, y + 36, 157, c(snow));
      Riding::busName("to " + street(b.back().to), 112, y + 67, 157, pale);
      ink.fit(FN_BODY, 16, 112, y + 91, c(snow), Gigs::estimate(b), 157);
    }
    if (n < 3) {
      const float y = 160 + n * 110;
      if (gigs.at < gigs.choices.size()) {
        const auto &o = gigs.choices[gigs.at].front();
        const auto detail = gigs.as == Gigs::DRIVER ? o.who : o.what;
        ink.fit(FN_BODY, 16, 150, y, accent, detail, 244, 0);
        ink.text(FN_BODY, 15, 150, y + 23, pale, Gigs::dist(o.pickup) + " to pickup", 0);
      } else ink.text(FN_BODY, 15, 150, y + 23, pale, n == 1 ? "Fewer calls below 4 stars" : "Includes the trip to pickup", 0);
      ink.text(FN_BODY, 15, 150, y + 46, pale, n == 1 ? "Five stars will lift your average" : "Tips on top for good work", 0);
    }
    for (int i = 0; i < 2; ++i) {
      const bool on = (int)gigs.at == n + i;
      ink.box(22 + 131 * i, 473, 125, 41, 14, on ? accent : c(0x1e3248));
      ink.text(FN_BODY, 16, 85 + 131 * i, 494, on ? c(night) : c(snow), gigs.row[n + i].s, 0);
    }
    const bool ready = gigs.at < gigs.choices.size();
    footer((int)gigs.at >= n ? gigs.row[gigs.at].s : why ? why : ready ? "Take $" + commas(Gigs::total(gigs.choices[gigs.at])) : "Searching...");
  }
  static void offer() {
    const auto &o = gigs.offer.front();
    const bool twin = gigs.offer.size() > 1, ride = gigs.as == Gigs::DRIVER;
    const long pay = Gigs::total(gigs.offer);
    ink.fit(FN_CAPS, 21, 26, 389, c(colour()), Gigs::app(gigs.as), 114);
    rating(154, 389);
    ink.fit(FN_CAPS, 24, 275, 388, c(mint), "$" + commas(pay), 72, 1);
    route(gigs.offer, {72, 458}, 43);
    ink.fit(FN_BODY, 14, 27, 409, c(snow), (ride ? o.who : "Pickup") + " " + Gigs::dist(o.pickup), 100);
    ink.fit(FN_BODY, 15, 135, 409, c(snow), Gigs::estimate(gigs.offer), 140);
    Riding::busName(street(o.from), 123, 432, 152, c(snow));
    Riding::busName(street(o.to), 123, 463, 152, c(colour()));
    if (twin) Riding::busName(street(gigs.offer[1].to), 123, 494, 152, c(colour()));
    else if (ride) ink.fit(FN_BODY, 15, 123, 490, c(0xbdd6ec), Gigs::special(o), 152);
    else Riding::busName(o.what, 123, 494, 152, c(0xbdd6ec));
    ink.fit(FN_BODY, 15, 28, 515, c(colour()), !ride ? Gigs::special(o) : o.surge > 1 ? fmt("%.2fx rate", o.surge) : "Trip estimate", 174);
    ink.text(FN_BODY, 16, 270, 513, c(snow), fmt("%.0f s", ceilf(gigs.offerT)), 1);
    ink.box(28, 527, 244, 4, 2, c(0x27324a));
    ink.box(28, 527, 244 * sat(gigs.offerT / Gigs::THINK), 4, 2, c(gigs.offerT < 5 ? 0xff5050 : colour()));
    ink.text(FN_BODY, 17, 42 + ink.key(35, 553, "E", 14, mint), 554, c(snow), "Accept");
    const float decline = 272 - ink.width(FN_BODY, 17, "Decline");
    ink.key(decline - 7 - ink.keyW("T", 14), 553, "T", 14);
    ink.text(FN_BODY, 17, decline, 554, c(snow), "Decline");
  }
  static void trip() {
    const bool ride = gigs.as == Gigs::DRIVER;
    const auto &o = gigs.now_();
    const long pay = o.pay + (gigs.job.size() > 1 && !gigs.job[0].done ? gigs.job[1].pay : 0);
    const auto accent = c(colour());
    ink.box(10, 10, 280, 579, 30, c(ride ? 0x114957 : 0x602e25), c(night));
    ink.fit(FN_CAPS, 27, 26, 76, accent, Gigs::app(gigs.as), 169);
    rating(215, 76);
    route(gigs.job, {108, 189}, 83);
    ink.fit(FN_CAPS, 26, 235, 131, c(mint), "$" + commas(pay), 78, 0);
    ink.text(FN_BODY, 14, 235, 154, c(snow), o.kind == Gigs::GRUMP ? "no tip" : "+ tips", 0);
    const int t = (int)fabsf(gigs.clock);
    ink.fit(FN_DIN, 23, 235, 205, c(gigs.clock < 0 ? 0xff957f : snow), fmt("%d:%02d", t / 60, t % 60), 78, 0);
    ink.text(FN_BODY, 14, 235, 229, accent, gigs.clock < 0 ? "late" : "left", 0);
    if (gigs.row[1].does == Gigs::CONFIRM) {
      ink.text(FN_CAPS, 20, 150, 317, c(snow), "Cancel this trip?", 0);
      ink.text(FN_BODY, 16, 150, 358, c(0xffb19e), gigs.aboard ? "You get one star." : "Rating drops by 0.05.", 0);
      for (size_t i = 0; i < 2; i++) {
        const float y = 430 + 54 * i;
        const bool on = gigs.at == i;
        ink.box(25, y - 23, 250, 46, 16, c(on ? i ? 0xff988c : mint : 0x101c32));
        ink.text(FN_BODY, 18, 150, y, c(on ? night : snow), gigs.row[i].s, 0);
      }
      return footer("Choose");
    }
    ink.fit(FN_BODY, 15, 26, 279, accent, Gigs::special(o), 246);
    ink.fit(FN_BODY, 18, 26, 302, c(snow), (ride ? gigs.aboard ? "Driving " : "Pick up " : gigs.aboard ? "Deliver to " : "Order for ") + o.who, 246);
    if (ride) {
      for (int i = 0; i < 5; i++) ink.icon(IC_STAR, 38 + i * 24, 333, 21, c(i < roundf(gigs.stars) ? 0xffd267 : 0x657891));
      ink.text(FN_BODY, 15, 268, 333, c(snow), gigs.aboard ? "Mood" : "Waiting", 1);
    } else {
      ink.fit(FN_BODY, 16, 27, 328, accent, o.what, 246);
      ink.fit(FN_BODY, 15, 27, 351, c(snow), fmt("Intact %.0f%%", o.shape * 100) + (o.hot ? fmt("    Heat %.0f%%", o.heat * 100) : ""), 245);
    }
    ink.line({33, 376}, {33, gigs.job.size() > 1 ? 440.f : 408.f}, 2, c(0x808c9b));
    const auto stop = [&](float y, const Gigs::Place &p, unsigned col) {
      ink.disc(33, y, 6, c(col), 1.4f, c(night));
      Riding::busName(street(p), 48, y, 228, c(col));
    };
    stop(376, o.from, gigs.aboard ? 0x9aacbf : snow);
    for (size_t i = 0; i < gigs.job.size(); i++) stop(408 + i * 32, gigs.job[i].to, gigs.job[i].done ? 0x9aacbf : colour());
    const auto &row = gigs.row[gigs.at];
    ink.box(25, 462, 250, 46, 16, c(0x101c32, .85f));
    ink.fit(FN_BODY, 17, 150, 485, row.does == Gigs::DROP ? c(0xff988c) : c(snow), row.s, 204, 0);
    for (float d : {-1.f, 1.f}) ink.poly({{150 + d * 118, 485}, {150 + d * 110, 479}, {150 + d * 110, 491}}, accent);
    footer(row.does == Gigs::DROP ? "Review" : row.s);
  }
