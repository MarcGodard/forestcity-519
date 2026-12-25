// ============================================================================
//  26c. FRIENDS
//      The contacts in his phone: people met in a shared world who have said
//      yes as well. An offer comes up on the street, E and T answer it;
//      everything else is on a page of its own, from the phone (T) or under
//      MULTIPLAYER. The server keeps it all by account (its src/friends.js)
//      and names a contact by a ref that means nothing to anybody else. Names
//      and whatever else others have written pass Net::plain() before anybody
//      draws them. An older server never says that it has a phone: then there
//      is none of this.
// ============================================================================

struct Friends {
  struct Card {
    std::string ref, name, world;
    bool on = false;
  };
  std::vector<Card> card;
  bool there = false;  // this server has contacts
  bool wants = false;  // the page is to be opened from the street
  std::string asks;    // who has offered his number just now
  float askT = 0, cardA = 0, metT = 0;
  std::string met;  // the one beside him, and how long already
  std::string note;
  bool good = false, live = false;  // about note; the page is before him
  static constexpr float LASTS = 25, REACH = 12, EAR = 100;  // seconds an offer stays up; the last two as the server has them, metres

  bool on() const { return there && (net.phase == Net::LOBBY || net.phase == Net::IN); }
  const Card *of(const std::string &name) const {
    for (auto &c : card)
      if (c.name == name) return &c;
    return nullptr;
  }
  const Card *by(const std::string &ref) const {
    for (auto &c : card)
      if (c.ref == ref) return &c;
    return nullptr;
  }
  static bool isRef(const std::string &s) { return Net::known(s); }
  static void tell(const char *t, const std::string &more) { net.say(std::string("{\"t\":\"") + t + "\"," + more + "}"); }
  static std::string named(const std::string &n) { return "\"name\":" + Js::quote(n); }

  // ---- what the server says ----
  static Card read(const Js &j) {
    Card c;
    c.ref = j["ref"].s, c.name = Net::plain(j["name"].s, 40), c.world = Net::plain(j["world"].s, 40), c.on = j["on"].n;
    return c;
  }
  void sort() {
    std::stable_sort(card.begin(), card.end(), [](const Card &a, const Card &b) { return a.on > b.on; });
  }
  bool hear(const Js &m) {  // true: nothing for anybody else
    const std::string &t = m["t"].s;
    if (t == "welcome") return there = m["friends"].n, card.clear(), asks.clear(), note.clear(), false;
    if (t == "contacts") {
      card.clear();
      for (auto &q : m["l"].kids)
        if (const Card c = read(q.second); isRef(c.ref) && card.size() < 200) card.push_back(c);
      sort();
    } else if (t == "contact") {
      const Card c = read(m["c"]);
      for (auto &q : card)
        if (q.ref == c.ref) q = c;
      if (!live) sort();  // not under his hands
    } else if (t == "number") {
      asks = Net::plain(m["name"].s, 40), askT = LASTS;
      snd.play(SX_PAGER, .6f);
    } else if (t == "offered")
      word("Offered your number to " + Net::plain(m["name"].s, 40) + ".", true);
    else if (t == "friend") {
      const std::string n = Net::plain(m["name"].s, 40);
      if (asks == n) asks.clear();
      word("You and " + n + " have each other's number.", true);
      if (!live) gDash.say("NEW CONTACT", n + " is in your phone now", 0x7af08a, 3);
      snd.play(SX_CATCH, .6f, 0, 1.3f);
    } else if (t == "error" && m["code"].s == "phone")
      word(Net::plain(m["text"].s, 120), false);
    else
      return false;
    return true;
  }
  void word(const std::string &s, bool well) {
    note = s, good = well;
    if (!live) gDash.hint(s, 4);
  }

  // ---- on the street ----
  static float away(const Net::Guest &g) { return g.here ? len(g.now.p - hero.p) : 1e9f; }
  static bool still(vec3 v) { return len(v) < 1.6f; }
  bool free() const { return on() && net.on() && !hero.dead && !hero.busted && !places.busy() && !missions.talking() && !Gigs::sitting(); }
  void answer(bool yes) {
    if (asks.empty()) return;
    tell("number", named(asks) + (yes ? "" : ",\"no\":true"));
    if (!yes) snd.play(SX_CLICK, .5f, 0, .8f);
    asks.clear();
  }
  void listen(float dt) {  // after the other apps: what they need of E and T is theirs
    if (!asks.empty() && ((askT -= dt) <= 0 || !net.on())) asks.clear();
    if (asks.empty() || !free() || gigs.phone()) return;
    missions.ask = true;
    if (askT > LASTS - .8f) return;  // it has only just come up
    if (gKeys.act) gKeys.act = false, answer(true);
    else if (gKeys.retry) gKeys.retry = false, answer(false);
  }
  void step(float dt) {  // after the doors: E beside another player, when it is for nothing else
    if (!free() || !asks.empty() || hero.mode != PM_FOOT || !still(hero.v)) return;
    const Net::Guest *g = nullptr;
    for (auto &q : net.guest)
      if (!q.second.now.inside && still(q.second.now.v) && away(q.second) < (g ? away(*g) : 3.5f)) g = &q.second;
    if (!g || of(g->name)) return;
    if (met != g->name) met = g->name, metT = 0;
    const std::string s = "E: trade numbers with " + g->name;
    if (metT > 12 || gigs.phone() || (gDash.tipNow && gDash.tipT > 0 && gDash.tip != s)) return;  // said for a while, not for as long as they stand there
    metT += dt;
    gDash.hint(s, .2f);
    if (!gKeys.act) return;
    gKeys.act = false, metT = 99;
    tell("number", named(g->name));
  }
  void draw(bool help) {  // the offer of somebody else, like one of the other apps
    const bool up = !asks.empty() && free() && !gigs.phone() && !help;
    cardA = damp(cardA, up ? 1.f : 0.f, 11, 1 / 60.f);
    if (!up) return;
    Ink::Dim dim(ink, cardA);
    const vec4 dark = Ink::C(0x24282c);
    const float w = 312, H = 142, x = ink.W - 28 - w, y = ink.H * .5f - 130 + 30 * (1 - cardA);
    shell(x, y, w, H, 0x2f7a48, "NEW CONTACT?");
    ink.fit(FN_CAPS, 22, x + 22, y + 66, dark, asks, w - 44);
    ink.text(FN_BODY, 16, x + 22, y + 89, dark, "wants to trade numbers");
    float k = x + 22, q = y + 116;
    k += ink.key(k, q, "E", 15, Ink::CAB) + 7;
    ink.text(FN_BODY, 18, k, q, dark, "Yes");
    k += ink.width(FN_BODY, 18, "Yes") + 24;
    k += ink.key(k, q, "T", 15) + 7;
    ink.text(FN_BODY, 18, k, q, dark, "No");
    ink.text(FN_CAPS, 17, x + w - 22, q, Ink::C(0x6a665c), fmt("%d", (int)ceilf(askT)), 1);
    hud.take(x, y, w, H);
  }
  static void shell(float x, float y, float w, float h, unsigned col, const std::string &title) {  // the phone of gigs.h
    ink.shade(x - 6, y - 2, w + 12, h + 14, 20, 16, Ink::C(0, .5f));
    ink.box(x, y, w, h, 20, Ink::C(0x121417));
    ink.box(x + 7, y + 7, w - 14, h - 14, 14, Ink::C(0xf6f1e4));
    ink.box(x + 7, y + 7, w - 14, 36, 14, Ink::C(col)), ink.box(x + 7, y + 26, w - 14, 17, 0, Ink::C(col));
    ink.icon(IC_PHONE, x + 28, y + 25, 19, Ink::C(Ink::PAPER));
    ink.fit(FN_CAPS, 18, x + 46, y + 25.5f, Ink::C(Ink::PAPER), title, w - 70);
  }

  std::string brief() const {  // beside CONTACTS in a menu
    int n = 0;
    for (auto &c : card) n += c.on;
    return card.empty() ? "nobody yet" : n ? fmt("%d of %zu online", n, card.size()) : fmt("%zu, all away", card.size());
  }

  // ---- the page ----
  enum Does { ANSWER, ONE, TRADE, REMOVE, BACK, SURE };
  struct Row {
    int does;
    std::string a, b, id;  // id: a ref, or the name of somebody who is no contact
    std::string head;      // over the first of its kind
    bool dim = false;
    unsigned dot = 0;
  };
  std::string who, ref;  // the one whose page it is, empty: the list. ref is empty for who is no contact
  int at = 0, sure = -1;  // sure: what he is asked about once more
  void open() {
    who.clear(), ref.clear(), note.clear();
    at = 0, sure = -1, live = true;
    sort();
    if (on()) tell("contacts", "\"v\":1");
  }
  void close() { live = false; }
  static std::string metres(float d) { return fmt("%d m away", (int)roundf(d)); }
  static std::string where(const Card &c) { return !c.on ? "away" : c.world.empty() ? "in the menu" : c.world == net.world && net.on() ? "here in " + c.world : "in " + c.world; }
  const Net::Guest *guest(const std::string &name) const {
    for (auto &q : net.guest)
      if (q.second.name == name) return &q.second;
    return nullptr;
  }
  std::vector<Row> rows() const {
    std::vector<Row> o;
    if (!on()) return o;
    if (sure >= 0) return {{BACK, "NO, LEAVE IT"}, {SURE, std::string("YES, ") + verb(sure)}};
    if (!who.empty()) {
      if (ref.empty()) {
        const Net::Guest *g = guest(who);
        const bool near = g && away(*g) < REACH;
        o.push_back({TRADE, "TRADE NUMBERS", near ? "he has to say yes too" : "stand next to each other for that", "", "", !near});
      } else
        o.push_back({REMOVE, "REMOVE", "you are gone from each other's phone"});
      o.push_back({BACK, "BACK"});
      return o;
    }
    if (!asks.empty()) o.push_back({ANSWER, asks, "wants to trade numbers: yes", asks});
    std::vector<std::pair<float, std::string>> l;
    for (auto &q : net.guest)
      if (const float d = away(q.second); d < EAR && !of(q.second.name) && q.second.name != asks) l.push_back({d, q.second.name});
    std::sort(l.begin(), l.end());
    for (auto &q : l) o.push_back({ONE, q.second, metres(q.first), q.second, &q == &l[0] ? "NEAR YOU" : ""});
    for (auto &c : card) o.push_back({ONE, c.name, where(c), c.ref, &c == &card[0] ? "CONTACTS" : "", false, c.on ? 0x4ac070u : 0x6a665cu});
    return o;
  }
  static const char *verb(int does) { return "REMOVE"; }
  std::string question() const { return "Remove " + who + " from your contacts? You are gone from the other phone as well."; }
  void act(const Row &r) {
    note.clear();
    const int was = at;
    at = 0;
    switch (r.does) {
      case ANSWER: return answer(true);
      case ONE:
        ref = isRef(r.id) && by(r.id) ? r.id : "";
        who = ref.empty() ? r.id : r.a;
        return;
      case TRADE:
        if (!r.dim) tell("number", named(who));
        return;
      case REMOVE: return void(sure = r.does);
      case BACK: return back();
      case SURE:
        if (sure == REMOVE) tell("remove", "\"ref\":\"" + ref + "\""), who.clear(), ref.clear();
        sure = -1;
        return;
      default: at = was;
    }
  }
  void back() {
    if (sure >= 0) sure = -1;
    else who.clear(), ref.clear();
    at = 0;
  }
  // True: leave. hit, over: what the mouse has clicked and lies on, -1 nothing.
  bool steer(int dx, int dy, bool ok, bool esc, int hit, int over) {
    const auto click = [](float p) { snd.play(SX_CLICK, .3f, 0, p); };
    if (!ref.empty() && !by(ref)) who.clear(), ref.clear(), sure = -1, at = 0;  // taken off by the other one
    if (esc) {
      if (who.empty()) return true;
      return back(), click(1.3f), false;
    }
    const auto r = rows();
    const int n = (int)r.size();
    if (dy && n) at = (at + dy + n) % n, click(1.6f);
    if (over >= 0 && over < n) at = over;
    if (hit >= 0 && hit < n) at = hit, ok = true;
    at = std::max(0, std::min(at, n - 1));
    if (ok && n) click(1.8f), act(r[at]);
    return false;
  }
  template <class F>
  void draw(float x, float y, float w, float h, F &&spot) const {
    const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    ink.fit(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), who.empty() ? "CONTACTS" : who, w - 160);
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    float q = y + 86;
    const auto say = [&](const std::string &s, unsigned c) {
      for (auto &l : ink.wrap(FN_BODY, 18, s, w - 60)) ink.text(FN_BODY, 18, x + 28, q, C(c), l), q += 25;
    };
    const auto r = rows();
    if (!on()) say(net.phase == Net::LOBBY || net.phase == Net::IN ? "This server has no phone book yet." : "There is no line to the others just now.", Ink::PAPER);
    else if (sure >= 0) say(question(), Ink::PAPER);
    else if (who.empty() && card.empty()) say("Nobody yet. Stand next to another player and press E, or choose him here while he is near: if he says yes as well, you have each other's number.", Ink::PAPER);
    else if (!ref.empty()) say(by(ref) ? where(*by(ref)) : "", Ink::PAPER);
    if (!note.empty()) say(note, good ? 0x7af08a : 0xff8a6a);
    q += 4;
    // As many rows as there is room for, with the one he is on among them.
    const float end = y + h - 14, step = 42;
    const int n = (int)r.size();
    int from = std::max(0, std::min(at, n - 1));
    for (float room = end - q - step; from > 0 && (room -= step + (r[from - 1].head.empty() ? 0 : 26)) >= 0;) from--;
    for (int i = from; i < n; i++) {
      if (!r[i].head.empty()) {
        if (q + 26 + step > end) break;
        ink.text(FN_CAPS, 14, x + 30, q + 12, C(Ink::DUST), r[i].head, -1), q += 26;
      }
      if (q + step > end) break;
      row(r[i], i == at, x + 18, q, w - 36, spot, i);
      q += step;
    }
  }
  template <class F>
  static void row(const Row &r, bool on, float x, float q, float w, F &&spot, int i) {
    const vec4 fg = Ink::C(on ? Ink::NIGHT : r.dim ? Ink::DUST : Ink::PAPER);
    const float m = q + 18.5f, a = x + (r.dot ? 38 : 16);
    ink.box(x, q, w, 37, 8, Ink::C(on ? Ink::CAB : 0x24222a));
    if (r.dot) ink.disc(x + 21, m, 6, Ink::C(r.dot));
    ink.fit(FN_CAPS, 18, a, m + .5f, fg, r.a, w * .5f - 20);
    ink.fit(FN_BODY, 16.5f, x + w - 16, m, Ink::C(on ? Ink::NIGHT : Ink::DUST), r.b, w * .5f - 30, 1);
    spot(x, q, w, 37, i);
  }
};
static Friends friends;
bool Net::phone(const Js &m) { return friends.hear(m); }
bool Gigs::book(std::string &s) {
  if (!friends.on()) return false;
  s = "Contacts";
  return true;
}
void Gigs::bookOpen() { friends.wants = true; }
