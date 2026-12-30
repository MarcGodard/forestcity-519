// ---- the page GEAR of the menu, also by I on foot: what he can put on (gear.h), the album of cards and the stamp book ----
struct ThingsPage {
  int tab = 0, row = 0, at = 0, stamp = 0;  // tab 0 things, 1 cards, 2 stamps; at: the card, N the one that shows him
  int sip = 0;                   // in the save: the day after the last hot coffee
  std::string note;
  int top = 0;
  bool self() const { return tab == 1 && at == Cards::N; }
  void open() {
    note.clear(), sure = 0;
    if (swap()) tab = 0;
    else if (Cards::here() && cards.bright) tab = 1, at = cards.last;
    else if (Cards::here() && stamps.bright) tab = 2, stamp = stamps.last;
    else if (!Cards::here() || (tab == 1 && !cards.have)) tab = 0;
    if (at == Cards::N && cards.count() != Cards::N) at = 0;
    row = std::clamp(row, 0, std::max(0, (int)rows().size() - 1));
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
    if (swap()) {
      if (Gear::wearable(k) && gear.on(k)) return void(note = "Worn gear takes no space. Choose something you carry.");
      return move(k);
    }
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
    if (const int s = swap(); s && k != Gear::PACK && !(Gear::wearable(k) && gear.on(k))) {
      gear.take(k, false), gear.wear(k, false);
      if (!gear.fits(s)) return note = "Gone home: " + up(k) + ". " + up(s) + " takes two places: choose one more.", wears();
      gear.take(s, true), gear.spare = 0;
      if (Gear::arm(s)) hero.weapon = s - Gear::ARM;
      note = "Gone home: " + up(k) + ". With you: " + up(s) + ".";
      return wears();
    }
    if (!atHome() && sure != k) return void(sure = k);
    sure = 0;
    if (k == Gear::ROSE && gear.on(k)) weather.jump = true;
    gear.take(k, false), gear.wear(k, false);
    note = "At home now: " + up(k) + ".";
    wears();
  }
  void act(int k, bool send) {
    if (!k) return;
    send ? move(k) : use(k);
    const auto list = rows();  // follow the item even if it changed sections
    row = std::min(row, std::max(0, (int)list.size() - 1));
    for (int i = 0; i < (int)list.size(); i++)
      if (list[i].k == k) row = i;
  }
  bool steer(int dx, int dy, int flip, bool ok, bool esc, int hit, int over, float dt) {
    const auto click = [](float p) { snd.play(SX_CLICK, .3f, 0, p); };
    personPage.t += dt, personPage.yaw = wrapPi(personPage.yaw + dt * .35f);
    if (esc) return true;
    if (Cards::here() && (flip || (hit >= 90 && hit <= 92))) {
      tab = flip ? (tab + flip + 3) % 3 : hit - 90;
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
      if (!n) return false;
      row = std::clamp(row, 0, n - 1);
      if (dy) row = (row + dy % n + n) % n, note.clear(), click(1.6f);
      if (over >= 50 && over < 90) over -= 50;
      if (!dy && over >= 0 && over < n && over != row) row = over, note.clear();
      const bool send = hit >= 50;
      if (send) hit -= 50;
      if (hit >= 0 && hit < n) row = hit, ok = !send, dx = send;
      if (ok || dx) click(1.8f), act(L[row].k, !ok);
      return false;
    }
    const int n = Cards::N, S = Cards::SET, last = cards.count() == n ? n : n - 1, was = at;
    at = std::clamp(at, 0, last);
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
  static vec4 C(unsigned c) { return Ink::C(c); }
  template <class F>
  void draw(float x, float y, float w, float h, std::vector<KeyRow> &keys, F picture) {
    ink.plate(x, y, w, h, .94f, 10);
    const bool tabs = Cards::here();
    if (tabs) {
      keys.push_back({"Q T", "Section"});
      const float step = std::min(110.f, (w - 130) / 3);
      for (int i = 0; i < 3; i++)
        Menu::tab(490 + i, x + 18 + step * i, y + 13, step - 5, 38, false, i == 2 ? "STAMPS" : i ? "CARDS" : "GEAR", i == tab);
    }
    Menu::heading(x, y, w, tabs ? "" : "GEAR");
    if (tab) {
      keys.push_back({"W A S D", "Choose"});
      if (tab == 1) return album(x, y, w, h, picture);
      keys.push_back({"ENTER", "Eat one"});
      return book(x, y, w, h);
    }
    const float right = std::min(w * .42f, w - 398);
    w -= right;
    picture(x + w, y + 76, right - 18, h - 94);
    const int n = gear.load(), m = gear.room();
    const auto L = rows();
    const int count = (int)L.size();
    row = std::clamp(row, 0, std::max(0, count - 1));
    const std::string where = gear.on(Gear::PACK) ? "BACKPACK" : "POCKETS";
    ink.text(FN_CAPS, 20, x + 24, y + 84, C(Menu::MINT), where);
    ink.fit(FN_BODY, 18, x + w - 24, y + 84, C(Menu::WHITE), m < 999 ? fmt("%d of %d spaces used", n, m) : fmt("%d carried", n), w - 160, 1);
    const bool tip = Parts::wares && m < 999 && !gear.has(Gear::PACK);
    float room = w - 36;
    const int end = Menu::window(x + 18, y + 107, room, h - (tip ? 215 : 191), count, row, top, 45);
    if (count) keys.push_back({"W S", "Choose"});
    for (int i = top; i < end; i++) {
      const float q = y + 107 + (i - top) * 45;
      const int k = L[i].k;
      const bool home = L[i].sec == 2, trade = swap() && L[i].sec == 1 && k != Gear::PACK;
      const char *place = !k ? "Sewn in" : k == swap() ? "No room" : home ? "At home" : L[i].sec ? "Carried" : "Worn";
      const char *send = !k ? nullptr : home ? (atHome() && k != swap() ? "TAKE" : nullptr) :
                         trade ? "SWAP" : atHome() ? "LEAVE" : "SEND HOME";
      const float part = send ? std::min(125.f, room * .32f) : 0;
      Menu::row(400 + i, x + 18, q, room - part, 40, i == row, up(k) + (Gear::size(k) == 2 ? " (2)" : ""), place);
      if (send) Menu::tab(450 + i, x + 23 + room - part, q, part - 5, 40, false, send);
      if (i != row || !k) continue;
      const char *action = home || swap() ? nullptr : Gear::arm(k) ? hero.weapon == k - Gear::ARM ? "Put away" : "Take in hand" :
          k == Gear::KIT ? "Use" : k == Gear::FLASK ? sip == gEnv.day + 1 ? "Empty" : "Drink" :
          Gear::wearable(k) ? gear.on(k) ? "Take off" : "Put on" : nullptr;
      if (send && (action || (swap() && !L[i].sec))) keys.push_back({"A D", atHome() ? "Leave" : "Send home"});
      if (action) keys.push_back({"ENTER", action});
      else if (send && !(swap() && !L[i].sec)) keys.push_back({"ENTER", home ? "Take" : trade ? "Swap" : atHome() ? "Leave" : "Send home"});
    }
    std::string s = note;
    if (s.empty() && swap()) s = "No room for " + up(swap()) + ". Choose what goes home for it.";
    if (s.empty() && !count) s = "You have no gear.";
    if (s.empty()) s = L[row].k ? Gear::kind(L[row].k).does : horizon();
    const float q = Menu::text(x, y + 113 + (end - top) * 45, w, s);
    if (tip) ink.fit(FN_BODY, 16, x + 24, q + 13, C(Menu::SOFT), "Sports shops sell backpacks and gear for cold or dark days.", w - 48);
  }
  void countLabel(float x, float y, float w, int n, int all) const {
    ink.fit(FN_BODY, 18, x + w - 124, y + 32, C(Menu::WHITE), fmt("%d of %d", n, all), w - 490, 1);
  }
  void book(float x, float y, float w, float h) const {
    const int n = stamps.count, r = stamps.level();
    countLabel(x, y, w, n, Stamps::N);
    const auto &rank = Stamps::ranks[r];
    const std::string next = r < 4 ? fmt("%d to %s", Stamps::ranks[r + 1].need - n, Stamps::ranks[r + 1].name) : "Top rank";
    const float left = x + 18, grid = (w - 60) * .60f, cw = grid / 9, rh = (h - 182) / 5, sw = std::min(cw - 10, (rh - 10) / .9f);
    for (int i = 0; i < Stamps::N; i++) {
      const float u = left + i % 9 * cw, v = y + 78 + i / 9 * rh;
      const float a = u + (cw - sw) / 2, b = v + (rh - sw * .9f) / 2;
      if (i == stamp) ink.box(a - 4, b - 4, sw + 8, sw * .9f + 8, 5, C(Menu::MINT));
      if (stamps.has(i)) Stamps::picture(i, a, b, sw);
      else {
        ink.box(a, b, sw, sw * .9f, 3, C(0x346054));
        ink.box(a + 2, b + 2, sw - 4, sw * .9f - 4, 2, C(0x10382e));
        if (Stamps::print(i).hint) ink.text(FN_CAPS, sw * .36f, a + sw / 2, b + sw * .46f, C(Menu::SOFT), fmt("%02d", i + 1), 0);
      }
      Menu::item(u, v, cw, rh, i);
    }
    const float foot = y + h - 76;
    ink.text(FN_CAPS, 20, left + 6, foot, C(Menu::MINT), Cards::upper(rank.name));
    ink.fit(FN_BODY, 18, left + grid - 6, foot, C(Menu::SOFT), next, grid - 126, 1);
    ink.fit(FN_BODY, 18, left + 6, foot + 25, C(Menu::WHITE), rank.gift, grid - 12);
    ink.fit(FN_BODY, 17, left + 6, foot + 50, C(Menu::SOFT), note.empty() ? "Butter tarts restore a little health and all your breath." : note, grid - 12);
    const float X = left + grid + 24, room = x + w - X - 18, mid = X + room * .5f;
    const int leftOver = n - stamps.book.eaten;
    Menu::row(495, X, y + h - 58, room, 40, false, "EAT ONE", leftOver == 1 ? "1 butter tart" : fmt("%d butter tarts", leftOver));
    const auto &p = Stamps::print(stamp);
    const bool got = stamps.has(stamp);
    const float pw = std::min(222.f, room * .81f), top = y + 86;
    if (got) {
      Ink::Turn turn(ink, mid, top + pw * .45f, -.04f);
      Stamps::picture(stamp, mid - pw / 2, top, pw);
    } else {
      ink.box(mid - pw / 2, top, pw, pw * .9f, 5, C(0x346054));
      ink.box(mid - pw / 2 + 3, top + 3, pw - 6, pw * .9f - 6, 4, C(0x10382e));
      if (!p.hint) return;
      ink.text(FN_CAPS, pw * .36f, mid, top + pw * .46f, C(Menu::SOFT), fmt("%02d", stamp + 1), 0);
    }
    const float label = top + pw * .9f + 32;
    ink.fit(FN_CAPS, 23, mid, label, C(got ? Menu::MINT : Menu::WHITE), Cards::upper(p.name), room, 0);
    const int day = stamps.book.day[stamp];
    std::string date = day < 0 ? "FROM BEFORE THE BOOK" : day ? Env::date(day, false) : "";
    if (*p.when) date += (date.empty() ? "" : "   /   ") + std::string(p.when);
    ink.fit(FN_CAPS, 16, mid, label + 25, C(Menu::SOFT), date, room, 0);
    float q = label + (date.empty() ? 32 : 56);
    for (const auto &line : ink.fold(FN_BODY, 18, got ? p.line : p.hint, room - 8)) ink.text(FN_BODY, 18, mid, q, C(Menu::WHITE), line, 0), q += 24;
  }
  template <class F>
  void album(float x, float y, float w, float h, F picture) const {
    const bool full = cards.count() == Cards::N;
    countLabel(x, y, w, cards.count(), Cards::N);
    const float top = y + 78, left = x + 22, rh = (h - (full ? 138 : 93)) / Cards::SETS;
    const float cw = std::min((rh - 9) / .855f, (w - 300) / Cards::SET - 9);
    const int s = at / Cards::SET;
    for (int i = 0; i < Cards::N; i++) {
      const float a = left + (i % Cards::SET) * (cw + 9), b = top + (i / Cards::SET) * rh;
      if (i == at) ink.box(a - 4, b - 4, cw + 8, cw * .855f + 8, 5, C(Menu::MINT));
      if (cards.has(i)) frame(a, b, cw, Cards::set(i / Cards::SET).col, 0), Cards::picture(Cards::card(i).art, a + cw * .035f, b + cw * .035f, cw * .93f);
      else {
        ink.box(a, b, cw, cw * .855f, 3, C(0x10382e));
        ink.text(FN_CAPS, cw * .36f, a + cw * .5f, b + cw * .43f, C(cards.told(i) ? Menu::WHITE : Menu::SOFT), cards.told(i) ? "?" : fmt("%d", i + 1), 0);
      }
      Menu::item(a - 4, b - 4, cw + 9, rh, i);
    }
    if (full) Menu::row(400 + Cards::N, left - 4, y + h - 58, Cards::SET * (cw + 9), 40, self(), "YOUR CARD", "41");
    const float X = left + Cards::SET * (cw + 9) + 18, room = x + w - 24 - X;
    if (self()) {
      ink.fit(FN_CAPS, 22, X, top + 14, C(Menu::MINT), "SOMEBODY WHO LOOKED", room);
      const float start = Menu::text(X - 24, top + 34, room + 48, "Only one was ever printed. Not for trade.") + 10;
      picture(X, start, room, y + h - start - 18);
      return;
    }
    const Cards::Card &c = Cards::card(at);
    float q = top + 12;
    ink.fit(FN_CAPS, 22, X, q, C(Menu::MINT), Cards::set(s).name, room), q += 26;
    ink.fit(FN_BODY, 18, X, q, C(Menu::SOFT), (cards.full(s) ? "Complete: " : "For all five: ") + std::string(Gear::kind(Cards::set(s).gear).name), room), q += 26;
    const bool wide = room > 630;
    const float pw = std::min(wide ? room * .55f : room, (h - (wide ? 170 : 295)) / .855f);
    if (cards.has(at)) {
      frame(X, q, pw, Cards::set(s).col, at + 1);
      Cards::picture(c.art, X + pw * .035f, q + pw * .035f, pw * .93f);
      ink.fit(FN_CAPS, pw * .06f, X + pw * .06f, q + pw * .77f, C(0xf1ead6), Cards::upper(c.name), pw * .76f);
    } else {
      ink.box(X, q, pw, pw * .855f, 5, C(0x10382e));
      ink.text(FN_CAPS, pw * .3f, X + pw * .5f, q + pw * .43f, C(Menu::SOFT), "?", 0);
    }
    if (wide) q += 20;
    else q += pw * .855f + 28;
    const float tx = wide ? X + pw + 28 : X, tw = wide ? room - pw - 28 : room;
    const std::string text = cards.has(at) ? c.back : !cards.have ? at == 0 ? "They say a red tin lies in Victoria Park, by the half eggshell where bands play. Look low." : "One tin has to come first." : cards.told(at) ? c.hint : "The card before this one knows where it is.";
    const float end = Menu::text(tx - 24, q - 10, tw + 48, text);
    if (!cards.has(at) && cards.told(at) && c.when)
      ink.text(FN_BODY, 17, tx, end + 14, C(Menu::MINT), c.when == Cards::NIGHT ? "Only after dark." : "Only when snow lies.");
  }
};
static ThingsPage thingsPage;
