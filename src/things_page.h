// ---- the page GEAR of the menu, also by I on foot: what he can put on (gear.h), the album of cards and the stamp book ----
struct ThingsPage {
  int tab = 0, row = 0, at = 0, stamp = 0;  // tab 0 things, 1 cards, 2 stamps; at: the card, N the one that shows him
  int sip = 0;                   // in the save: the day after the last hot coffee
  std::string note;
  mutable float swapX = 0;  // right of it a click is A D
  bool self() const { return tab == 1 && at == Cards::N; }
  void open() {
    note.clear(), sure = 0;
    if (swap()) tab = 0;
    else if (Cards::here() && cards.bright) tab = 1, at = cards.last;
    else if (Cards::here() && stamps.bright) tab = 2, stamp = stamps.last;
    else if (!Cards::here() || (tab == 1 && !cards.have)) tab = 0;
    stamps.bright = false;
    cards.bright = false;
    personPage.yaw = -.35f, personPage.zoom = 0;
  }
  // What the page lists: on him, with him, at home. sec: where each of the three begins.
  struct Row {
    int k, sec;
  };
  std::vector<Row> rows() const {
    std::vector<Row> o;
    for (int s = 0; s < 3; s++)
      for (int k = 1; k < Gear::ARM + Gear::ARMS; k++) {
        if (k >= Gear::KNOWN && !Gear::arm(k)) continue;
        const bool body = Gear::wearable(k) && gear.on(k);
        if (gear.has(k) && s == (!gear.here(k) ? 2 : body ? 0 : 1)) o.push_back({k, s});
      }
    if (stamps.has(Stamps::EDGE)) o.insert(o.begin(), {0, 0});  // a keepsake sewn into the lining
    return o;
  }
  static bool atHome() { return len(flat(SAFE.p - hero.p)) < 14; }  // his house, the flat he rents, or the one he began with
  int swap() const { return gear.spare && gTime < gear.spareTill && !gear.here(gear.spare) ? gear.spare : 0; }
  // More with him than there is room for: a save of old, or what a job has handed him and is over now. What does not fit goes home, the big things first, the board last.
  void tidy() {
    if (missions.cur >= 0 || gear.load() <= gear.room()) return;
    static const int order[] = {Gear::ARM + 3, Gear::ARM + 1, Gear::ARM + 2};
    std::string gone;
    const auto send = [&](int k) {
      if (gear.load() <= gear.room() || !gear.here(k) || (Gear::wearable(k) && gear.on(k))) return;
      gear.take(k, false), gone += (gone.empty() ? "" : ", ") + up(k);
    };
    for (int k : order)
      if (hero.weapon != k - Gear::ARM) send(k);
    for (int k : order) send(k);
    for (int k = Gear::KNOWN - 1; k > 0; k--)
      if (k != Gear::DECK) send(k);
    send(Gear::DECK);
    if (gone.empty()) return;
    wears();
    gDash.hint("More than you can carry. Gone home: " + gone + ". [I] shows it", 8);
  }
  mutable float slide = 0;  // how far the list is moved up
  int sure = 0;  // asked once whether it may go home
  static std::string up(int k) { return k ? Gear::kind(k).name : "Pocket horizon"; }
  static std::string horizon() {
    const vec3 d = flat(SAFE.p - hero.p);
    if (len(d) < 14) return "A thread from the last line of town. Both ends are home.";
    static const char *dirs[] = {"east", "southeast", "south", "southwest", "west", "northwest", "north", "northeast"};
    return fmt("A thread from the last line of town. Home is %s, %s.", Gigs::dist(len(d)).c_str(), dirs[(int)lroundf(atan2f(d.z, d.x) * 8 / TAU) & 7]);
  }
  void wears() {
    if (!hero.has[hero.weapon]) hero.weapon = WP_FISTS;
    shopping.dress(shopping.outfit, shopping.hair);
    if (saves.on && saves.ours) saves.due = .5f;
  }
  // ENTER: wear it, use it.
  void use(int k) {
    note.clear();
    if (!gear.here(k)) return move(k);
    if (swap()) return move(k);
    if (Gear::arm(k)) return hero.weapon = hero.weapon == k - Gear::ARM ? WP_FISTS : k - Gear::ARM, (void)(note = hero.weapon ? "In your hand." : "Put away.");
    if (k == Gear::FLASK) {
      if (sip == gEnv.day + 1) return void(note = "Empty until tomorrow.");
      sip = gEnv.day + 1, hero.hp = std::min(1.f, hero.hp + .35f), hero.stamina = 1;
      snd.play(SX_CATCH, .5f, 0, .9f);
      return void(note = "Hot, black, and a little like tin.");
    }
    if (k == Gear::KIT) {
      if (hero.hp > .95f) return void(note = "Nothing wrong with you.");
      hero.hp = std::min(1.f, hero.hp + .6f), gear.gone(k);
      snd.play(SX_CATCH, .5f, 0, 1.2f);
      return void(note = "Patched up. A drug store has the next one.");
    }
    if (!Gear::wearable(k)) return move(k);
    if (k == Gear::PACK) {
      if (!gear.on(k)) return gear.wear(k, true), wears();
      return move(k);
    }
    if (gear.on(k) && gear.load() >= gear.room()) return void(note = "No room to put it away, so it stays on.");
    gear.wear(k, !gear.on(k));
    if (k == Gear::ROSE) weather.jump = true, recd.low = std::max(recd.low, recd.count - 1), moments.kept.clear(), moments.open = false;  // no replay or clip in two seasons
    wears();
  }
  // A D: home, or along.
  void move(int k) {
    note.clear();
    if (!gear.here(k)) {
      if (k == swap()) return void(note = "Choose what goes home for it.");
      if (!atHome()) return void(note = "That lies at home. Fetch it there.");
      if (k != Gear::PACK && !gear.fits(k)) return void(note = gear.on(Gear::PACK) ? "Not enough room in the backpack. Leave something here first." : "Not enough room in your pockets. Leave something here first.");
      return gear.take(k, true), gear.wear(k, k == Gear::PACK), wears();
    }
    if (k == Gear::PACK && gear.on(k) && gear.load() > Gear::POCKETS + (stamps.level() >= 4)) return void(note = "There is too much in it for your pockets.");
    if (const int s = swap(); s && k != Gear::PACK) {
      const bool rosy = gear.on(k) && k == Gear::ROSE;
      gear.take(k, false), gear.wear(k, false);
      if (rosy) weather.jump = true;
      if (!gear.fits(s)) return note = "Gone home: " + up(k) + ". " + up(s) + " takes two places: choose one more.", wears();
      gear.take(s, true), gear.spare = 0;
      if (Gear::arm(s)) hero.weapon = s - Gear::ARM;
      note = "Gone home: " + up(k) + ". With you: " + up(s) + ".";
      return wears();
    }
    if (!atHome() && sure != k) return sure = k, void(note = "It would go home, and you fetch it there. Once more to send it.");
    sure = 0;
    if (k == Gear::ROSE && gear.on(k)) weather.jump = true;
    gear.take(k, false), gear.wear(k, false);
    note = "At home now: " + up(k) + ".";
    wears();
  }
  std::string state(int k) const {
    return !gear.here(k) ? "" : Gear::arm(k) ? hero.weapon == k - Gear::ARM ? "PUT AWAY" : "TAKE IN HAND" : k == Gear::FLASK ? sip == gEnv.day + 1 ? "EMPTY" : "DRINK" : k == Gear::KIT ? "USE" : Gear::wearable(k) ? gear.on(k) ? "TAKE OFF" : "PUT ON" : "";
  }
  bool steer(int dx, int dy, bool flip, bool ok, bool esc, int hit, int over, float mx, float dt) {
    const auto click = [](float p) { snd.play(SX_CLICK, .3f, 0, p); };
    personPage.t += dt, personPage.yaw = wrapPi(personPage.yaw + dt * .35f);
    if (esc) return true;
    if (Cards::here() && (flip || hit == 90 || hit == 91 || hit == 94)) {
      tab = flip ? (tab + 1) % 3 : hit == 94 ? 2 : hit - 90;
      return note.clear(), click(1.6f), false;
    }
    if (tab == 2) {
      const int was = stamp;
      if (over >= 0 && over < Stamps::N) stamp = over;
      if (hit >= 0 && hit < Stamps::N) stamp = hit;
      stamp = (stamp + dx + 9 * dy + Stamps::N) % Stamps::N;
      if (stamp != was) note.clear(), click(1.6f);
      if (ok || hit == 95) {
        if (stamps.book.eaten >= stamps.count) note = "Just crumbs left.";
        else if (hero.dead || hero.busted || hero.heat > 0 || missions.talking()) note = "Save it for a quiet moment.";
        else if (hero.hp >= .999f && hero.stamina >= .999f) note = "Full already. It will keep.";
        else {
          stamps.book.eaten++;
          hero.hp = std::min(1.f, hero.hp + .1f), hero.stamina = 1;
          snd.play(SX_CATCH, .45f, 0, 1.25f);
          note = "Flaky pastry. No plate required.";
          if (saves.on && saves.ours) saves.due = .5f;
        }
      }
      return false;
    }
    if (!tab) {
      const auto L = rows();
      const int n = (int)L.size();
      row = std::max(0, std::min(row, n - 1));
      if (hit == 92 || hit == 93) return row = hit == 92 ? 0 : n - 1, note.clear(), false;
      if (dy) row = (row + dy + n) % n, note.clear(), sure = 0, click(1.6f);
      if (over >= 0 && over < n && over != row) row = over, note.clear(), sure = 0;
      if (hit >= 0 && hit < n) row = hit, ok = mx <= swapX, dx = !ok;
      if (!n || (!ok && !dx)) return false;
      click(1.8f);
      const int k = L[row].k;
      if (k) ok ? use(k) : move(k);
      const auto M = rows();
      for (size_t i = 0; i < M.size(); i++)
        if (M[i].k == k) row = (int)i;
      return false;
    }
    const int n = Cards::N, S = Cards::SET, last = cards.count() == n ? n : n - 1, was = at;
    if (over >= 0 && over <= last) at = over;
    if (hit >= 0 && hit <= last) at = hit;
    if (dx) at = std::max(0, std::min(last, at + dx));
    if (dy) at = at == n ? (dy < 0 ? n - S : 0) : at + dy * S < 0 ? last == n ? n : at + n - S : at + dy * S >= n ? last == n ? n : at + S - n : at + dy * S;
    if (at != was) click(1.6f);
    return false;
  }
  static void frame(float x, float y, float w, unsigned col, int no) {  // white rim, a band in the colour of its set
    const float h = w * .68f, e = w * .035f;
    ink.shade(x + 3, y + 4, w, h + e * 5, 4, 8, Ink::C(0, .4f));
    ink.box(x, y, w, h + e * 5, w * .02f, Ink::C(0xf1ead6));
    ink.box(x + e, y + h + e * .8f, w - 2 * e, e * 3.4f, 0, Ink::C(col));
    if (no) ink.text(FN_CAPS, e * 3, x + w - e * 2, y + h + e * 2.6f, Ink::C(0xf1ead6), fmt("%d", no), 1);
  }
  template <class F>
  void draw(float x, float y, float W_, float h, F &&spot) const {
    const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    if (self()) return portrait(x, y, spot);
    const float w = tab ? std::min(W_ - 120, 1060.f) : std::min(560.f, W_ * .56f);
    ink.plate(x, y, w, h, .88f, 12);
    for (int i = 0; i < (Cards::here() ? 3 : 1); i++) {
      const float tw = tab ? 122 : 91, a = x + 18 + i * (tw + 6);
      ink.box(a, y + 12, tw, 32, 7, C(i == tab ? Ink::CAB : 0x24222a));
      ink.text(FN_CAPS, 17, a + tw / 2, y + 28.5f, C(i == tab ? Ink::NIGHT : Ink::PAPER), i == 2 ? "STAMPS" : i ? "CARDS" : "GEAR", 0);
      spot(a, y + 12, tw, 32, i == 2 ? 94 : 90 + i);
    }
    if (tab == 2) return book(x, y, w, h, spot);
    if (tab) return album(x, y, w, h, spot);
    const auto L = rows();
    const float bottom = y + h - 74, hh = 27;
    float q = y + 52;
    const float rh = clampf((bottom - q - 3 * hh) / std::max<size_t>(L.size(), 1), 27, 34), top = q;
    {  // more than fits: the list moves so far that the chosen row is seen, its heading too when it is the first
      const auto heads = [&](int sec) {  // down to this part. WITH YOU always has one
        int n = 0;
        for (int k = 0; k <= sec; k++) n += k == 1 || std::any_of(L.begin(), L.end(), [&](const Row &r) { return r.sec == k; });
        return n * hh;
      };
      const float all = L.size() * rh + heads(2), view = bottom - top;
      if (!L.empty()) {
        const int i = std::min(row, (int)L.size() - 1);
        const float a = i * rh + heads(L[i].sec);
        slide = std::max(std::min(slide, i && L[i - 1].sec == L[i].sec ? a : a - hh), a + rh - view);
      }
      slide = clampf(slide, 0, std::max(0.f, all - view));
      if (slide > 1) ink.text(FN_CAPS, 14, x + w - 140, y + 28.5f, C(Ink::CAB), "MORE ABOVE", 1), spot(x + w - 245, y + 12, 110, 32, 92);
      if (all - slide > view + 1) ink.text(FN_CAPS, 14, x + w - 26, y + 28.5f, C(Ink::CAB), "MORE BELOW", 1), spot(x + w - 130, y + 12, 112, 32, 93);
    }
    q -= slide;
    const auto seen = [&](float a, float b) { return a >= top - 1 && b <= bottom + 1; };
    static const char *N[] = {"ON YOU", "WITH YOU", "AT HOME"};
    int sec = -1;
    swapX = x + w - 128;
    for (size_t i = 0; i <= L.size(); i++) {
      while (sec < (i < L.size() ? L[i].sec : 2)) {
        sec++;
        bool any = sec == 1;
        for (auto &r : L) any |= r.sec == sec;
        if (!any) continue;
        if (!seen(q, q + hh)) {
          q += hh;
          continue;
        }
        ink.text(FN_CAPS, 15, x + 24, q + hh * .55f, C(Ink::CAB), N[sec]);
        if (sec == 1) {
          const int n = gear.load(), m = gear.room();
          ink.text(FN_BODY, 16, x + w - 26, q + hh * .55f, C(n >= m ? 0xffb060 : Ink::PAPER), (m < 999 ? fmt("%d of %d", n, m) : fmt("%d", n)) + (gear.on(Gear::PACK) ? " in the backpack" : " in your pockets"), 1);
        } else if (sec == 2 && !atHome()) ink.text(FN_BODY, 16, x + w - 26, q + hh * .55f, C(Ink::PAPER, .7f), "fetch it there", 1);
        q += hh;
      }
      if (i == L.size()) break;
      if (!seen(q, q + rh)) {
        q += rh;
        continue;
      }
      const int k = L[i].k;
      const bool on = (int)i == row, far_ = L[i].sec == 2 && !atHome() && k != swap();
      const vec4 fg = C(on ? Ink::NIGHT : Ink::PAPER, far_ && !on ? .5f : 1);
      ink.box(x + 18, q, w - 36, rh - 3, 7, C(on ? Ink::CAB : 0x24222a, far_ && !on ? .6f : 1));
      ink.fit(FN_BODY, std::min(19.f, rh * .6f), x + 34, q + rh * .5f - 1.5f, fg, up(k) + (Gear::size(k) > 1 ? "  (two places)" : "") + (k && k == swap() ? "  (new, no room)" : ""), w - 300);
      ink.text(FN_CAPS, 14, x + w - 150, q + rh * .5f - 1.5f, fg, state(k), 1);
      ink.text(FN_CAPS, 14, x + w - 34, q + rh * .5f - 1.5f, C(on ? Ink::NIGHT : Ink::PAPER, on ? 1 : .55f), !k ? "SEWN IN" : L[i].sec == 2 ? far_ ? "" : "TAKE" : swap() ? "SWAP" : atHome() ? "LEAVE" : "SEND HOME", 1);
      spot(x + 18, q, w - 36, rh, (int)i);
      q += rh;
    }
    float l = bottom + 14;
    std::string s = note;
    if (s.empty() && swap()) s = "No room for this: " + up(swap()) + ". Choose what goes home for it.";
    if (s.empty() && row < (int)L.size()) s = L[row].k ? Gear::kind(L[row].k).does : horizon();
    if (Parts::wares && gear.room() < 999 && !gear.has(Gear::PACK)) ink.fit(FN_BODY, 16, x + 32, bottom - 14, C(Ink::PAPER, .7f), "Sports shops sell a backpack, and more for cold and dark days.", w - 60);
    for (auto &t : ink.wrap(FN_BODY, 18, s, w - 60)) ink.text(FN_BODY, 18, x + 32, l, C(Ink::PAPER), t), l += 23;
  }
  template <class F>
  void book(float x, float y, float w, float h, F &&spot) const {
    const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    const int n = stamps.count, r = stamps.level();
    const auto &rank = Stamps::ranks[r];
    const std::string next = r < 4 ? fmt("     /     %d to %s", Stamps::ranks[r + 1].need - n, Stamps::ranks[r + 1].name) : "     /     Top rank";
    ink.fit(FN_CAPS, 19, x + w - 24, y + 29, C(Ink::CAB), fmt("%s     %d / %d", rank.name, n, Stamps::N) + next, w - 438, 1);
    ink.checkRow(x + 20, y + 56, w - 40, 3, .7f);
    const float left = x + 24, grid = w * .59f, cw = grid / 9, rh = (h - 160) / 5, sw = std::min(cw - 11, (rh - 10) / .9f);
    for (int i = 0; i < Stamps::N; i++) {
      const float u = left + i % 9 * cw, v = y + 78 + i / 9 * rh;
      const float a = u + (cw - sw) / 2, b = v + (rh - sw * .9f) / 2;
      if (i == stamp) ink.box(a - 4, b - 4, sw + 8, sw * .9f + 8, 5, C(Ink::CAB));
      if (stamps.has(i)) Stamps::picture(i, a, b, sw);
      else {
        ink.box(a, b, sw, sw * .9f, 3, C(0x393944));
        ink.box(a + 2, b + 2, sw - 4, sw * .9f - 4, 2, C(0x23232c));
        if (Stamps::print(i).hint) ink.text(FN_STEN, sw * .36f, a + sw / 2, b + sw * .46f, C(Ink::PAPER, .46f), fmt("%02d", i + 1), 0);
      }
      spot(u, v, cw, rh, i);
    }
    const float foot = y + h - 50;
    ink.fit(FN_BODY, 17, left, foot - 7, C(Ink::PAPER), std::string(rank.name) + "   /   " + rank.gift, grid - 18);
    ink.fit(FN_BODY, 16, left, foot + 19, C(Ink::PAPER, .75f), note.empty() ? "A butter tart restores a little health and all your breath." : note, grid - 14);
    const float X = left + grid + 24, room = x + w - X - 24, mid = X + room * .5f;
    ink.box(X - 15, y + 78, 1, h - 106, 0, C(Ink::PAPER, .18f));
    ink.box(X, foot - 13, room, 38, 7, C(0x30313a));
    ink.fit(FN_CAPS, 16, mid, foot + 6, C(Ink::CAB), fmt("BUTTER TARTS     %d     /     EAT ONE", n - stamps.book.eaten), room - 20, 0);
    spot(X, foot - 13, room, 38, 95);
    const auto &p = Stamps::print(stamp);
    const bool got = stamps.has(stamp);
    const float pw = std::min(230.f, room * .85f), top = y + 87;
    if (got) {
      Ink::Turn turn(ink, mid, top + pw * .45f, -.04f);
      Stamps::picture(stamp, mid - pw / 2, top, pw);
    } else {
      ink.box(mid - pw / 2, top, pw, pw * .9f, 5, C(0x393944));
      ink.box(mid - pw / 2 + 3, top + 3, pw - 6, pw * .9f - 6, 4, C(0x23232c));
      if (!p.hint) return;
      ink.text(FN_STEN, pw * .36f, mid, top + pw * .46f, C(Ink::PAPER, .28f), fmt("%02d", stamp + 1), 0);
    }
    ink.fit(FN_CAPS, 23, mid, y + 322, C(got ? Ink::CAB : Ink::PAPER), Cards::upper(p.name), room, 0);
    const int day = stamps.book.day[stamp];
    std::string date = day < 0 ? "FROM BEFORE THE BOOK" : day ? Env::date(day, false) : "";
    if (*p.when) date += (date.empty() ? "" : "   /   ") + std::string(p.when);
    ink.fit(FN_CAPS, 15, mid, y + 350, C(Ink::PAPER, .68f), date, room, 0);
    float q = y + 382;
    for (const auto &line : ink.wrap(FN_BODY, 19, got ? p.line : p.hint, room - 8)) ink.text(FN_BODY, 19, mid, q, C(Ink::PAPER, got ? 1 : .65f), line, 0), q += 24;
  }
  template <class F>
  void album(float x, float y, float w, float h, F &&spot) const {
    const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    const float top = y + 54, rh = (h - 62) / Cards::SETS, cw = std::min(66.f, (rh - 7) / .855f), left = x + 18;
    const int s = at / Cards::SET;
    ink.text(FN_BODY, 17, x + 420, y + 28.5f, C(Ink::PAPER, .8f), fmt("%d of %d", cards.count(), Cards::N));
    for (int i = 0; i < Cards::N; i++) {
      const float a = left + (i % Cards::SET) * (cw + 9), b = top + (i / Cards::SET) * rh;
      if (i == at) ink.box(a - 4, b - 4, cw + 8, cw * .855f + 8, 5, C(Ink::CAB));
      if (cards.has(i)) frame(a, b, cw, Cards::set(i / Cards::SET).col, 0), Cards::picture(Cards::card(i).art, a + cw * .035f, b + cw * .035f, cw * .93f);
      else {
        ink.box(a, b, cw, cw * .855f, 3, C(0x2c2a33));
        ink.text(FN_STEN, cw * .36f, a + cw * .5f, b + cw * .43f, C(Ink::PAPER, cards.told(i) ? .75f : .22f), cards.told(i) ? "?" : fmt("%d", i + 1), 0);
      }
      spot(a - 4, b - 4, cw + 9, rh, i);
    }
    const float X = left + 5 * (cw + 9) + 22, room = x + w - 28 - X;
    const Cards::Card &c = Cards::card(at);
    float q = top + 12;
    ink.fit(FN_CAPS, 19, X, q, C(Ink::CAB), Cards::set(s).name, room), q += 24;
    ink.fit(FN_BODY, 16, X, q, C(Ink::PAPER, .7f), (cards.full(s) ? "Complete: " : "For all five: ") + std::string(Gear::kind(Cards::set(s).gear).name), room), q += 22;
    const bool wide = room > 640;  // text beside the picture, else under it
    const float pw = std::min(wide ? room * .6f : room, (h - (wide ? 130 : 236)) / .855f);
    if (cards.has(at)) {
      frame(X, q, pw, Cards::set(s).col, at + 1);
      Cards::picture(c.art, X + pw * .035f, q + pw * .035f, pw * .93f);
      ink.fit(FN_CAPS, pw * .06f, X + pw * .06f, q + pw * .77f, C(0xf1ead6), Cards::upper(c.name), pw * .76f);
    } else {
      ink.box(X, q, pw, pw * .855f, 5, C(0x2c2a33));
      ink.text(FN_STEN, pw * .3f, X + pw * .5f, q + pw * .43f, C(Ink::PAPER, .16f), "?", 0);
    }
    if (wide) q += 20;
    else q += pw * .855f + 28;
    const float tx = wide ? X + pw + 28 : X, tw = wide ? room - pw - 28 : room;
    const std::string text = cards.has(at) ? c.back : !cards.have ? at == 0 ? "They say a red tin lies in Victoria Park, by the half eggshell where bands play. Look low." : "One tin has to come first." : cards.told(at) ? c.hint : "The card before this one knows where it is.";
    for (auto &t : ink.wrap(FN_BODY, 20, text, tw)) ink.text(FN_BODY, 20, tx, q, C(Ink::PAPER), t), q += 26;
    if (!cards.has(at) && cards.told(at) && c.when) ink.text(FN_BODY, 17, tx, q + 2, C(c.when == Cards::NIGHT ? 0xb0b8f0 : 0xc8e0f0), c.when == Cards::NIGHT ? "Only after dark." : "Only when snow lies.");
  }
  template <class F>
  void portrait(float x, float y, F &&spot) const {  // number 41: the picture behind the page is he himself
    const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    ink.plate(x, y + 60, 430, 150, .88f, 12);
    ink.text(FN_CAPS, 24, x + 24, y + 92, C(Ink::CAB), "NUMBER 41");
    float q = y + 126;
    for (auto &t : ink.wrap(FN_BODY, 20, "Somebody Who Looked. Only one was ever printed. Not for trade.", 380)) ink.text(FN_BODY, 20, x + 24, q, C(Ink::PAPER), t), q += 27;
    spot(x, y + 60, 430, 150, 39);
  }
};
static ThingsPage thingsPage;
