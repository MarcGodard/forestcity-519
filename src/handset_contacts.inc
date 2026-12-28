// Inside Handset. The list and its actions belong to Friends, as in Multiplayer.
  int bookFrom = 0, bookCount = 0, scroll = 0;
  float bookTop = 0;
  static bool request() { return !friends.asks.empty() && friends.free(); }
  bool message() const { return mail.cover > 0 || request() || (friends.newsT > 0 && friends.on()); }
  static void portrait(float x, float y, const std::string &name, unsigned dot) {
    const unsigned palette[] = {0xffbc83, 0x8de3ff, 0x9bedcb, 0xfca3bf, 0xbfafff};
    const unsigned i = name.empty() ? 0 : (unsigned char)name[0];
    ink.disc(x, y, 18, c(palette[i % 5]));
    ink.text(FN_CAPS, 20, x, y, c(night), name.substr(0, i >= 192 ? 2 : 1), 0);
    if (dot) ink.disc(x + 13, y + 11, 5, c(dot), 1.4f, c(night));
  }
  void preview() const {
    const bool ask = request();
    const bool local = mail.cover > 0 && !ask;
    const auto &name = local ? mail.texts.front().from : ask ? friends.asks : friends.newsOf;
    portrait(45, 400, name, 0);
    ink.fit(FN_CAPS, 21, 74, 401, c(mint), name, 198);
    const auto lines = ink.fold(FN_BODY, 17, local ? mail.texts.front().words : ask ? "Wants to trade numbers with you." : friends.news, 223);
    const int n = std::min(3, (int)lines.size());
    ink.box(25, 429, 250, n * 22 + 17, 16, c(0x1e4154));
    for (int i = 0; i < n; i++)
      ink.fit(FN_BODY, 17, 38, 448 + i * 22, c(snow), lines[i] + (i == 2 && lines.size() > 3 ? "..." : ""), 225);
    const auto key = [](float x, const char *k, const char *s) {
      const float u = x + 7 + ink.key(x, 550, k, 14, mint);
      ink.text(FN_BODY, 17, u, 550, c(snow), s);
    };
    if (!ask) {
      if (missions.cur < 0 || missions.cur == Missions::GIG || missions.cur == Missions::STORY) key(35, "T", local ? "Read in Contacts" : "Phone");
    } else {
      if (friends.mine() && Friends::still(hero.v)) key(35, "E", "Yes"), key(136, "T", "No");
      else ink.fit(FN_BODY, 16, 35, 550, c(mint), Friends::still(hero.v) ? "Answer in Contacts" : "Stop to answer", 190);
      ink.text(FN_BODY, 15, 270, 550, c(snow), fmt("%.0f s", ceilf(std::max(0.f, Friends::LASTS - friends.asked()))), 1);
    }
  }
  void bookKeys(Input &in, float dt) {
    const bool move = !pads.on && (in.mx || in.my), touch = in.hit[K_TOUCH];
    int hover = -1;
    bool back = in.hit[K_BACK] || in.hit[K_PAUSE], ok = in.hit[K_ACT];
    if (move || touch) {
      point.x = clampf(point.x + in.mx, 16, 284);
      point.y = clampf(point.y + in.my, 16, 584);
      in.mx = in.my = 0, pointerT = 2;
      if (point.y >= bookTop && point.y < bookTop + bookCount * 53)
        hover = bookFrom + (int)((point.y - bookTop) / 53);
      if (touch && point.y < 110 && point.x < 65) back = true;
      if (touch && point.y >= 524) {
        if (point.x < 196) ok = true;
        else if (friends.writing()) back = true;
        else in.hit[K_T] = true;
      }
    }
    int dx = in.hit[K_NAVR] - in.hit[K_NAVL], dy = in.hit[K_NAVD] - in.hit[K_NAVU];
    const int held = in.down[K_NAVD] - in.down[K_NAVU];
    if (dy || !held) repeat = .35f;
    else if ((repeat -= dt) <= 0) dy = held, repeat = .115f;
    const int wheel = (in.wheel < 0) - (in.wheel > 0);
    const bool thread = friends.by(friends.ref) && !friends.more && friends.sure < 0;
    if (thread) scroll -= 2 * wheel;
    else dy += wheel;
    if (thread && friends.at == 0) scroll -= 3 * dx;
    if (!thread) scroll = 0;
    if (dx || dy) pointerT = 0;
    in.wheel = 0;
    in.hit[K_ACT] = in.hit[K_PAUSE] = false;
    for (int i = K_NAVU; i <= K_BACK; i++) in.hit[i] = false;
    if (tabs() && (dx || (touch && point.y >= 92 && point.y < 124))) {
      mail.town = dx ? !mail.town : point.x >= 150;
      bookCount = 0;
      return snd.play(SX_TAP, .4f);
    }
    if (mail.town) {
      const int n = (int)mail.texts.size(), old = mail.at;
      if (dy) mail.at = (mail.at + n + std::clamp(dy, -1, 1)) % n;
      if (hover >= 0 && hover < n) mail.at = hover;
      if (old != mail.at) snd.play(SX_TAP, .36f);
      if (back) in.hit[K_T] = true;
      else if (ok || (touch && hover >= 0 && old == hover)) in.hit[K_ACT] = true;
      return;
    }
    if ((!friends.on() && ok) || friends.steer(dx, std::clamp(dy, -1, 1), ok, back, touch ? hover : -1, hover)) in.hit[K_T] = true;
  }
  // Scroll by lines so even an unbroken message fits.
  void bubbles(float bottom) {
    if (friends.said.empty()) {
      ink.text(FN_BODY, 17, 150, 202, c(snow), "No texts yet", 0);
      ink.text(FN_BODY, 15, 150, 231, c(0xadd1e1), "Texts stay for 30 days", 0);
      return;
    }
    scroll = std::max(0, scroll);
    float y = bottom;
    int left = scroll;
    for (auto t = friends.said.rbegin(); t != friends.said.rend() && y > 145; ++t) {
      const auto lines = ink.fold(FN_BODY, 16, t->text, 192);
      const int n = (int)lines.size();
      if (left >= n && t + 1 != friends.said.rend()) {
        left -= n;
        continue;
      }
      if (left >= n) scroll -= left - std::max(0, n - 1), left = std::max(0, n - 1);
      const int end = n - left, from = std::max(0, end - (int)((y - 121) / 20));
      left = 0;
      if (from >= end) break;
      float w = 26;
      for (int i = from; i < end; i++) w = std::max(w, ink.width(FN_BODY, 16, lines[i]));
      const float h = 20 * (end - from) + 12, x = t->mine ? 252 - w : 24, tail = t->mine ? 273 : 27;
      const auto fill = c(t->mine ? mint : 0x28506a);
      ink.disc(tail, y - 5, 5, fill);
      ink.box(x, y - h, w + 24, h, 15, fill);
      for (int i = from; i < end; i++)
        ink.text(FN_BODY, 16, x + 12, y - h + 16 + (i - from) * 20, c(t->mine ? night : snow), lines[i]);
      ink.fit(FN_BODY, 12, t->mine ? x - 6 : x + w + 30, y - 11, c(0xb1cde2), Friends::since(t->at), 38, t->mine ? 1 : -1);
      y -= h + 9;
    }
  }
  void contacts() {
    using F = Friends;
    auto &f = friends;
    ink.box(10, 10, 280, 579, 30, c(0x134760), c(night));
    if (!ink.blank.empty()) return;
    const bool main = f.who.empty(), thread = f.on() && f.by(f.ref) && f.sure < 0 && !f.more;
    const auto pale = c(0xadd6ee);
    if (main) {
      ink.text(FN_CAPS, 26, 28, 74, c(snow), "Contacts");
      ink.fit(FN_BODY, 14, 273, 76, pale, mail.town ? fmt("%d of %zu", mail.at + 1, mail.texts.size()) : f.on() ? f.brief() : "Offline", 109, 1);
      if (tabs()) directory();
      if (mail.town) return localTexts();
    } else {
      ink.icon(IC_CHEV, 37, 78, 16, c(mint), Ink::Fx(), -PI * .5f);
      portrait(76, 78, f.who, 0);
      ink.fit(FN_CAPS, 20, 106, 68, c(snow), f.who, 164);
      ink.fit(FN_BODY, 14, 106, 91, pale, f.racing ? "Delaware Speedway" : f.by(f.ref) ? F::where(*f.by(f.ref)) : f.shut(f.who) ? "Blocked" : "Contacts", 165);
    }
    auto &r = f.drawn;
    r = f.rows();
    const int n = (int)r.size();
    std::string text;
    if (!f.on()) text = "Londoners can text after a job or a story. In Multiplayer, stand together to trade numbers.";
    else if (f.sure >= 0) text = f.question();
    else if (main && f.card.empty()) text = "Stand near another player to trade numbers in the game.";
    else if (F::in(f.gone, f.ref)) text = "Removed. You can still block or report this person for a week.";
    else if (!main && !f.racing && f.ref.empty() && !f.shut(f.who))
      for (auto &h : f.heard) if (h.name == f.who) text = h.text;
    float y = tabs() ? 134 : 115;
    const auto paragraph = [&](const std::string &s, vec4 col, int maxLines) {
      if (s.empty()) return;
      float size = 16;
      auto lines = ink.fold(FN_BODY, size, s, 243);
      while ((int)lines.size() > maxLines && size > 12) lines = ink.fold(FN_BODY, --size, s, 243);
      for (int i = 0; i < std::min(maxLines, (int)lines.size()); i++) {
        ink.fit(FN_BODY, size, 29, y + 10, col, lines[i] + (i == maxLines - 1 && (int)lines.size() > maxLines ? "..." : ""), 243);
        y += 19;
      }
      y += 8;
    };
    paragraph(text, c(snow), f.sure >= 0 ? 14 : 7);
    if (!text.empty() && f.sure >= 0) y = std::min(y, 405.f);
    else if (!thread) paragraph(f.note, c(f.good ? mint : 0xffb49a), 4);
    bookCount = std::min(n, (int)((516 - y) / 53));
    bookFrom = std::max(0, std::min(f.at, n - 1) + 1 - bookCount);
    bookTop = main ? y : 516 - 53 * bookCount;
    if (thread) {
      if (!f.note.empty()) {
        y = bookTop - 66;
        paragraph(f.note, c(f.good ? mint : 0xffb49a), 3);
      }
      bubbles(bookTop - (f.note.empty() ? 8 : 72));
    }
    for (int i = bookFrom; i < bookFrom + bookCount; i++) {
      const auto &a = r[i];
      const bool on = i == f.at, face = a.does == F::ONE || a.does == F::ANSWER;
      const float v = bookTop + 26 + (i - bookFrom) * 53, x = face ? 74 : 35;
      if (a.does == F::WRITE && f.writing()) {
        F::field(23, v - 18, 254);
        continue;
      }
      ink.box(22, v - 24, 256, 48, 13, c(on ? 0xd5faff : 0x12334b));
      if (face) portrait(48, v, a.a, a.dot);
      const bool quick = a.does == F::SEND, hide = a.does == F::UNSEEN;
      const bool dial = f.racing && F::trackTurns(a.does);
      const auto sub = quick || dial ? "<   " + a.b + "   >" : hide ? (f.unseen ? "On. Location hidden" : "Off. Sharing with contacts") : a.b.empty() && f.shut(a.a) ? "Blocked" : a.b;
      ink.fit(FN_BODY, 17, x, v - (sub.empty() ? 0 : 10), c(on ? night : a.dim ? 0x8fa7b7 : snow), quick ? "Quick reply" : hide ? "Hide me on the map" : a.a, 268 - x);
      F::clip(FN_BODY, 14, 267, v + 11, on ? c(0x185270) : pale, sub, 267 - x);
    }
    if (!n) return footer("Close");
    if (f.writing() && !pads.on) {
      ink.text(FN_BODY, 16, 150, 548, c(mint), "Enter to send    Esc to stop", 0);
      return;
    }
    const int does = r[std::min(n - 1, f.at)].does;
    footer(f.writing() || does == F::SEND ? "Send" : does == F::WRITE ? "Write" : does == F::ONE ? "Open" : "Choose", !main && pads.on ? "Back" : "Close");
  }
