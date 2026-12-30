// Inside Handset. The same route colours as the map.
  static void lineBadge(const Transit::Way *w, float y) {
    const unsigned col = w ? BusPage::ink_(w->route) : 0x94a7c0;
    const auto v = rgb(col);
    ink.box(27, y - 20, 45, 40, 9, c(col));
    ink.fit(FN_CAPS, 18, 49.5f, y, c(v.x * .30f + v.y * .60f + v.z * .10f < .48f ? snow : night), w ? w->no : "-", 39, 0);
  }
  static std::string until(double t) {
    const int n = (int)ceil((t - Transit::now()) / 60);
    return n < 1 ? "Due" : n <= 90 ? fmt("%d min", n) : Transit::clock(t);
  }
  static void buses() {
    ink.box(10, 10, 280, 579, 30, c(0x1b4183), c(night));
    ink.text(FN_CAPS, 28, 28, 73, c(snow), "Buses");
    ink.text(FN_BODY, 15, 270, 76, c(0x99daff), "Nearby", 1);
    const int count = (int)gigs.row.size();
    for (int i = first(); i < std::min(first() + 7, count); i++) {
      const auto &row = gigs.row[i];
      const float y = 132 + (i - first()) * 59;
      const bool on = i == (int)gigs.at;
      const auto text = c(on ? night : snow), detail = c(on ? 0x174489 : 0x99daff);
      ink.box(21, y - 27, 258, 54, 11, c(on ? 0xd9f6ff : 0x081f40));
      if (row.does == Gigs::BUSMAP && row.item >= 0) {
        const auto &q = busPage.nearby[row.item];
        lineBadge(q.way < 0 ? nullptr : &transit.way[q.way], y);
        Riding::busName(row.s, 79, y - 8, 193, text);
        ink.fit(FN_BODY, 14, 79, y + 16, detail, fmt("%.0f m walk", q.metres), 100);
        ink.fit(FN_BODY, 15, 270, y + 16, text, q.way < 0 ? "No service" : until(q.when), 89, 1);
      } else {
        const auto sub = row.does == Gigs::BUSEND ? busPage.now_() : std::string();
        ink.fit(FN_BODY, 18, 34, y - (sub.empty() ? 0 : 10), text, row.s, 230);
        if (!sub.empty()) ink.fit(FN_BODY, 15, 34, y + 16, detail, sub, 230);
      }
    }
    const auto &r = gigs.row[gigs.at];
    footer(r.does == Gigs::BUSMAP ? r.item >= 0 ? fmt("Find #%d", transit.stop[busPage.nearby[r.item].stop].code) : "Plan trip" : r.s);
  }
  static bool ridingList() { return riding.open && !gigs.phone(); }
  static int fromStop() { return std::max(0, (int)riding.at - 5); }
  static int stopCount() {
    if (!riding.on) return (int)riding.come.size();
    const auto *q = riding.bus();
    return q ? (int)riding.ahead(*q).size() + 1 : 0;
  }
  static void stops() {
    ink.box(10, 10, 280, 579, 30, c(0x1b4183), c(night));
    if (!riding.on) {
      if (riding.stop < 0) return;
      const auto &s = transit.stop[riding.stop];
      ink.text(FN_CAPS, 22, 28, 73, c(snow), fmt("Stop #%d", s.code));
      Riding::busName(s.name, 28, 111, 245, c(0xa5dfff), 17);
      for (int i = 0; i < (int)riding.come.size(); i++) {
        const auto &a = riding.come[i];
        const auto &w = transit.way[transit.trip[a.trip].way];
        const float y = 171 + i * 62;
        const bool on = (int)riding.at == i;
        ink.box(21, y - 28, 258, 56, 11, c(on ? 0xd9f6ff : 0x081f40));
        lineBadge(&w, y);
        Riding::busName(w.to, 79, y - 8, 193, c(on ? night : snow));
        ink.text(FN_BODY, 14, 79, y + 16, c(on ? 0x174489 : 0x99daff), Transit::clock(a.t));
        ink.fit(FN_BODY, 15, 270, y + 16, c(on ? night : snow), until(a.t), 90, 1);
      }
      return footer(gEnv.live ? "Wait" : "Skip the wait");
    }
    const auto *q = riding.bus();
    if (!q || !q->to()) return;
    const auto &w = Riding::wayOf(*q->to());
    lineBadge(&w, 78);
    Riding::busName(w.to, 82, 78, 188, c(snow), 16);
    const auto o = riding.ahead(*q);
    const int n = (int)o.size(), start = fromStop();
    ink.text(FN_CAPS, 15, 28, 122, c(0xa5dfff), "Ride on to");
    ink.text(FN_BODY, 14, 270, 122, c(snow), fmt("%zu / %d", riding.at + 1, n + 1), 1);
    for (int i = start; i <= std::min(start + 5, n); i++) {
      const bool on = (int)riding.at == i;
      const float y = 171 + (i - start) * 62;
      if (on) ink.box(21, y - 28, 258, 56, 11, c(0xd9f6ff));
      if (i == n) {
        ink.icon(IC_PHONE, 40, y, 21, c(on ? night : mint));
        ink.text(FN_BODY, 18, 59, y, c(on ? night : snow), "Other apps");
        continue;
      }
      const auto &s = transit.stop[o[i]->stop];
      const bool mine = o[i]->stop == ::buses.mine.to;
      if (i > start) ink.line({39, y - 62}, {39, y}, 4, c(0x74acec));
      ink.disc(39, y, 7, c(mine ? 0xffb44b : snow), 3, c(0x3682dc));
      Riding::busName(s.name, 57, y - 8, 212, c(on ? night : snow));
      ink.text(FN_BODY, 14, 57, y + 16, c(on ? 0x174489 : mine ? 0xffb44b : 0x99daff), mine ? "Get off" : fmt("#%d", s.code));
      ink.text(FN_BODY, 14, 268, y + 16, c(on ? night : snow), Transit::clock(o[i]->arr + (q->late > 45 ? q->late : 0)), 1);
    }
    footer((int)riding.at == n ? "Other apps" : "Go there");
  }
  static void nextStop() {
    const auto *q = riding.bus();
    if (!q || !q->to()) return;
    const auto &h = *q->to();
    const auto &s = transit.stop[h.stop];
    const auto &w = Riding::wayOf(h);
    const bool mine = h.stop == ::buses.mine.to;
    lineBadge(&w, 397);
    Riding::busName(w.to, 82, 397, 191, c(snow), 16);
    ink.text(FN_BODY, 16, 28, 440, c(mine ? 0xffb44b : 0x99daff), gRideOut ? "Doors open" : mine ? "Your stop" : "Next stop");
    ink.text(FN_BODY, 15, 272, 440, c(snow), fmt("#%d", s.code), 1);
    Riding::busName(s.name, 28, 489, 245, c(snow), 20);
    const bool ready = riding.does != Riding::WALK && riding.door < 0;
    ink.box(25, 528, 250, 42, 14, c(0x193660));
    if (ready && (gRideOut || !q->bell))
      ink.text(FN_BODY, 15, 42 + ink.key(35, 549, "E", 13, mint), 549, c(snow), gRideOut ? "Get off" : "Bell");
    else ink.fit(FN_BODY, 15, 36, 549, c(mint), ready ? "Bell rung" : "On board", 114);
    if (ready) ink.text(FN_BODY, 15, 174 + ink.key(167, 549, "T", 13), 549, c(snow), "Stops");
  }
