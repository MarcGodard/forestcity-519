// ============================================================================
//  26c. FRIENDS
//      The contacts in his phone: people met in a shared world who have said
//      yes as well, texts between them, whether he hides from them on the map,
//      and whom he has blocked. No digits: a "number" is only a place in the other phone. An offer comes up on the street, E and T
//      answer it; everything else is on a page of its own, from the phone (T)
//      or under MULTIPLAYER. The server keeps it all by account (its src/friends.js)
//      and names a contact by a ref that means nothing to anybody else. Names
//      and whatever else others have written pass Net::plain() before anybody
//      draws them. An older server never says that it has a phone: then there
//      is none of this.
// ============================================================================

struct Friends {
  struct Card {
    std::string ref, name, world;
    bool on = false;
    int fresh = 0;
  };
  struct Said {
    bool mine;
    double at;
    std::string text;
  };
  struct Heard {
    std::string name, text;
    double at;
  };
  struct Spot {
    std::string ref;
    vec3 p;
  };
  std::vector<Card> card, blocked, gone;  // gone: no contacts any more since less than a week, to be blocked or reported
  std::vector<Said> said;    // texts with the one whose page is open
  std::deque<Heard> heard;   // who has said something on the street, the last line of each
  std::vector<Spot> spot_;   // contacts on the map
  double spotT = 0;
  std::string news, newsOf;  // a text that has just come
  float newsT = 0;
  bool there = false;  // this server has contacts
  bool unseen = false;  // he is on nobody's map
  bool wants = false;  // the page is to be opened from the street
  std::string asks;    // who has offered his number just now
  double askAt = 0;    // the real time: the page can be open meanwhile, and then the game stands still
  float cardA = 0, metT = 0;
  std::string met;  // the one beside him, and how long already
  std::string note;
  bool good = false, live = false;  // about note; the page is before him
  static constexpr float LASTS = 25, SOON = .8f, REACH = 12, EAR = 100;  // seconds an offer stays up, and those before it takes an answer: that key was meant for something else; the last two as the server has them, metres

  bool on() const { return there && (net.phase == Net::LOBBY || net.phase == Net::IN); }
  const Card *of(const std::string &name) const {
    for (auto &c : card)
      if (c.name == name) return &c;
    return nullptr;
  }
  bool shut(const std::string &name) const {
    for (auto &c : blocked)
      if (c.name == name) return true;
    return false;
  }
  static const Card *in(const std::vector<Card> &l, const std::string &ref) {
    for (auto &c : l)
      if (c.ref == ref) return &c;
    return nullptr;
  }
  float asked() const { return (float)(Net::real() - askAt); }
  int fresh() const {
    int n = 0;
    for (auto &c : card) n += c.fresh;
    return n;
  }
  const Card *by(const std::string &ref) const { return in(card, ref); }
  static bool isRef(const std::string &s) { return Net::known(s); }
  static void tell(const char *t, const std::string &more) { net.say(std::string("{\"t\":\"") + t + "\"," + more + "}"); }
  static std::string named(const std::string &n) { return "\"name\":" + Js::quote(n); }

  // ---- what the server says ----
  static Card read(const Js &j) {
    Card c;
    c.ref = j["ref"].s, c.name = Net::plain(j["name"].s, 40), c.world = Net::plain(j["world"].s, 40), c.on = j["on"].n;
    c.fresh = j["fresh"].i(0, 99);
    return c;
  }
  void sort() {
    std::stable_sort(card.begin(), card.end(), [](const Card &a, const Card &b) { return std::make_pair(a.fresh > 0, a.on) > std::make_pair(b.fresh > 0, b.on); });
  }
  bool hear(const Js &m) {  // true: nothing for anybody else
    const std::string &t = m["t"].s;
    if (t == "welcome") return there = m["friends"].n, card.clear(), blocked.clear(), gone.clear(), spot_.clear(), asks.clear(), note.clear(), false;
    if (t == "said") return hears(m), false;
    if (t == "contacts") {
      card.clear(), blocked.clear(), gone.clear(), unseen = m["unseen"].n;
      for (auto *l : {&blocked, &gone})
        for (auto &q : m[l == &gone ? "gone" : "blocked"].kids)
          if (const Card c = read(q.second); isRef(c.ref) && l->size() < 500) l->push_back(c);
      for (auto &q : m["l"].kids)
        if (const Card c = read(q.second); isRef(c.ref) && card.size() < 200) card.push_back(c);
      sort();
    } else if (t == "contact") {
      const Card c = read(m["c"]);
      for (auto &q : card)
        if (q.ref == c.ref) q = c;
      if (!live) sort();  // not under his hands
    } else if (t == "texts") {
      if (m["ref"].s != ref) return true;
      said.clear();
      for (auto &q : m["l"].kids) add(q.second["mine"].n, q.second["text"].s, q.second["ago"].i(0, 90 * 86400));
    } else if (t == "text") {
      const Card *c = by(m["ref"].s);
      const bool mine = m["mine"].n;
      if (!c) return true;
      if (live && c->ref == ref) {
        add(mine, m["text"].s, 0);
        if (!mine) tell("read", key(ref));
      } else if (!mine)
        newsOf = c->name, news = Net::plain(m["text"].s, 320), newsT = 9;
      if (!mine) snd.play(SX_PAGER, .5f, 0, 1.2f);
      else snd.play(SX_CLICK, .5f, 0, 1.6f);
    } else if (t == "places") {
      spot_.clear(), spotT = Net::real();
      for (auto &q : m["l"].kids) {
        const auto &k = q.second.kids;
        if (k.size() < 3 || !isRef(k[0].second.s) || spot_.size() >= 100) continue;
        const float x = clampf((float)k[1].second.n, -4e4f, 4e4f), z = clampf((float)k[2].second.n, -4e4f, 4e4f);
        spot_.push_back({k[0].second.s, {x, gTown.on ? gTown.lift(x, z) : 0, z}});
      }
    } else if (t == "reported")
      word("Thank you. It has been passed on.", true);
    else if (t == "number") {
      asks = Net::plain(m["name"].s, 40), askAt = Net::real();
      snd.play(SX_PAGER, .6f);
    } else if (t == "offered")
      word("Offered your number to " + Net::plain(m["name"].s, 40) + ".", true);
    else if (t == "friend") {
      const std::string n = Net::plain(m["name"].s, 40);
      if (asks == n) asks.clear();
      if (live) word("You and " + n + " have each other's number.", true);
      else gDash.say("NEW CONTACT", n + " is in your phone now", 0x7af08a, 3);
      snd.play(SX_CATCH, .6f, 0, 1.3f);
    } else if (t == "error" && m["code"].s == "phone")
      word(Net::plain(m["text"].s, 120), false);
    else
      return false;
    return true;
  }
  void add(bool mine, const std::string &s, int ago) {
    said.push_back({mine, Net::real() - ago, Net::plain(s, 320)});
    if (said.size() > 60) said.erase(said.begin());
  }
  void hears(const Js &m) {
    const auto g = net.guest.find(m["id"].i(0, 65535));
    if (g == net.guest.end()) return;
    const std::string n = g->second.name;
    heard.erase(std::remove_if(heard.begin(), heard.end(), [&](const Heard &h) { return h.name == n || Net::real() - h.at > 1700; }), heard.end());  // the server remembers it for half an hour
    heard.push_front({n, Net::plain(m["text"].s, 320), Net::real()});
    if (heard.size() > 8) heard.pop_back();
  }
  static std::string key(const std::string &ref) { return "\"ref\":\"" + ref + "\""; }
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
  void frame() {  // every tick
    const float dt = DT;
    newsT = std::max(0.f, newsT - dt);
    onMap();
    if (!asks.empty() && (asked() > LASTS || !net.on())) asks.clear();  // to the server that is a no
  }
  static bool mine() { return !Keys::spoken(Keys::NUMBER, 1.5f) && !gigs.phone(); }  // E and T are for whatever else he stands at, and a moment longer
  void onMap() {  // friends who do not hide, nobody else; also of another world: it is the same city
    if (!net.on() || Net::real() - spotT > 7) spot_.clear();
    for (auto &s : spot_) {
      const Card *c = by(s.ref);
      if (!c) continue;
      vec3 p = s.p;
      const bool here = c->world == net.world;
      for (auto &q : net.guest)
        if (here && q.second.here && q.second.name == c->name) p = q.second.now.p;
      gDash.blip(p, 0x7af08a, BI_KNOWN, true, Net::keep(here ? c->name : c->name + " (" + c->world + ")"));
    }
  }
  void step(float dt) {  // after the doors, shops, beds and jobs: E and T, when they are for nothing else
    frame();
    if (!asks.empty() && free() && mine() && asked() > SOON && still(hero.v)) {
      Keys::claim(Keys::NUMBER);
      if (gKeys.act.hit) gKeys.act = false, answer(true);
      else if (gKeys.retry.hit) gKeys.retry = false, answer(false);
    }
    if (!free() || !asks.empty() || !(hero.mode == PM_FOOT || (hero.mode == PM_BOARD && sk8.st == SK_GROUND)) || !still(hero.v)) return;
    const Net::Guest *g = nullptr;
    for (auto &q : net.guest)
      if (!q.second.now.inside && still(q.second.now.v) && away(q.second) < (g ? away(*g) : 3.5f)) g = &q.second;
    if (!g || of(g->name) || shut(g->name)) return;
    if (met != g->name) met = g->name, metT = 0;
    const std::string s = "E: trade numbers with " + g->name;
    if (metT > 12 || !mine()) return;  // said for a while, not for as long as they stand there
    metT += dt;
    Keys::claim(Keys::NUMBER);
    gDash.hint(s, .2f);
    if (!gKeys.act.hit) return;
    gKeys.act = false, metT = 99;
    tell("number", named(g->name));
  }
  void draw(bool help) {  // the offer of somebody else, like one of the other apps
    const bool up = !asks.empty() && free() && !gigs.phone() && !help;
    cardA = damp(cardA, up ? 1.f : 0.f, 11, 1 / 60.f);
    if (!up) return newsT > 0 && !help && !missions.talking() && !gigs.phone() ? notice() : void();
    Ink::Dim dim(ink, cardA);
    const vec4 dark = Ink::C(0x24282c);
    const float w = 312, H = 142, x0 = ink.W - 28 - w, y0 = ink.H * .5f - 130 + 30 * (1 - cardA);
    const auto [x, y] = room(x0, y0, w, H);
    shell(x, y, w, H, 0x2f7a48, "NEW CONTACT?");
    ink.fit(FN_CAPS, 22, x + 22, y + 66, dark, asks, w - 44);
    ink.text(FN_BODY, 16, x + 22, y + 89, dark, "wants to trade numbers");
    float k = x + 22, q = y + 116;
    if (mine() && still(hero.v)) {
      k += ink.key(k, q, "E", 15, Ink::CAB) + 7;
      ink.text(FN_BODY, 18, k, q, dark, "Yes");
      k += ink.width(FN_BODY, 18, "Yes") + 24;
      k += ink.key(k, q, "T", 15) + 7;
      ink.text(FN_BODY, 18, k, q, dark, "No");
    } else  // E is for the door he stands at
      ink.text(FN_BODY, 16, k, q, Ink::C(0x6a665c), still(hero.v) ? "Step aside, or answer in Contacts" : "Stop to answer");
    ink.text(FN_CAPS, 17, x + w - 22, q, Ink::C(0x6a665c), fmt("%d", (int)ceilf(std::max(0.f, LASTS - asked()))), 1);
    hud.take(x, y, w, H);
  }
  // Where nothing else of the picture has its place yet: there, under what is there, or at the left, where he does not hide himself. The card of a house for sale stands where this one would.
  static std::pair<float, float> room(float x, float y, float w, float h) {
    for (const float x1 = x; x == x1 || x == 28; x = x == x1 ? 28 : -1) {
      float q = y;
      for (int k = 0; k < 8; k++) {
        const auto b = std::find_if(hud.busy.begin(), hud.busy.end(), [&](const auto &r) { return r.x < x + w + 6 && r.x + r.w > x - 6 && r.y < q + h + 6 && r.y + r.h > q - 6; });
        if (b == hud.busy.end()) return {x, q};
        q = b->y + b->h + 18;
        if (q + h > ink.H - 16) break;
      }
    }
    return {28, y};
  }
  void notice() const {
    const auto l = ink.fold(FN_BODY, 16, news, 268);
    const size_t n = std::min<size_t>(3, l.size());
    const float w = 312, H = 40 + 20 * n, y0 = hud.cornerY + 62;
    const auto [x, y] = room(ink.W - 28 - w, y0, w, H);
    Ink::Dim dim(ink, sat(newsT * 2) * sat((9 - newsT) * 5));
    ink.plate(x, y, w, H, .82f, 9);
    ink.icon(IC_PHONE, x + 20, y + 18, 16, Ink::C(0x7af08a));
    ink.fit(FN_CAPS, 16, x + 36, y + 18.5f, Ink::C(Ink::PAPER), newsOf, w - 110);
    if (gTown.on && (missions.cur < 0 || missions.cur == Missions::GIG)) {  // T is for something else on other jobs
      const float k = ink.width(FN_BODY, 14, "Phone");
      ink.text(FN_BODY, 14, x + w - 14, y + 18, Ink::C(Ink::DUST), "Phone", 1);
      ink.key(x + w - 14 - k - 7 - ink.keysW("T", 11), y + 18, "T", 11);
    }
    for (size_t i = 0; i < n; i++) ink.text(FN_BODY, 16, x + 20, y + 42 + 20 * i, Ink::C(Ink::PAPER), l[i] + (i + 1 == n && l.size() > n ? " ..." : ""));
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
    if (const int k = fresh()) return fmt("%d new text%s", k, k > 1 ? "s" : "");
    return card.empty() ? "nobody yet" : n ? fmt("%d of %zu online", n, card.size()) : fmt("%zu, all away", card.size());
  }

  // ---- the page ----
  enum Does { ANSWER, ONE, TRADE, WRITE, SEND, UNSEEN, MORE, REMOVE, BLOCK, REPORT, UNBLOCK, BACK, SURE, CALLS, LET_IN, MATE, QUIT };  // the last four: voice.h
  struct Row {
    int does;
    std::string a, b, id;  // id: a ref, or the name of somebody who is no contact
    std::string head;      // over the first of its kind
    bool dim = false;
    unsigned dot = 0;
  };
  static void spoken(std::vector<Row> &o, const Card *c);  // voice.h: calls and the crew. c: the contact whose page it is, null for the list
  static bool spoke(const Row &r, const std::string &ref);
  std::string who, ref;  // the one whose page it is, empty: the list. ref is empty for who is no contact
  bool more = false;      // of a contact: what is seldom needed
  int quick = 0, was = 0;  // was: the row of the list he came from
  mutable std::vector<Row> drawn;  // what the mouse points at
  Row on_{-1};                     // the row the cursor is on: others may come and go around it
  int at = 0, sure = -1;  // sure: what he is asked about once more
  void open() {
    leave(), note.clear();
    at = was = 0, live = true, newsT = 0, page_ = "new";
    sort();
    if (on()) tell("contacts", "\"v\":1");
  }
  void close() { live = false, hush(); }
  void leave() { who.clear(), ref.clear(), said.clear(), more = false, sure = -1, hush(); }
  void hush() {
    if (!net.to.empty()) net.typing = false, net.to.clear();
  }
  bool writing() const { return net.typing && !net.to.empty(); }
  static const std::vector<const char *> &quicks() {  // for a controller, which has no letters
    static const std::vector<const char *> q = {"On my way.", "Where are you?", "Meet me here.", "Yes.", "No.", "Wait for me.", "Need a ride?", "Follow me.", "Thanks!", "Sorry!", "See you later."};
    return q;
  }
  static std::string since(double at) {
    const int s = (int)std::max(0., Net::real() - at);
    return s < 60 ? "now" : s < 3600 ? fmt("%d min", s / 60) : s < 86400 ? fmt("%d h", s / 3600) : fmt("%d d", s / 86400);
  }
  static std::string metres(float d) { return fmt("%d m away", (int)roundf(d)); }
  static std::string where(const Card &c) { return !c.on ? "away" : c.world.empty() ? "online" : c.world == net.world && net.on() ? "here in " + c.world : "in " + c.world; }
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
      if (shut(who)) return {{UNBLOCK, "UNBLOCK", "you hear each other again"}, {REPORT, "REPORT", "to the operator of the game"}, {BACK, "BACK"}};
      if (in(gone, ref)) return {{BLOCK, "BLOCK", "silence between you, he is not told"}, {REPORT, "REPORT", "to the operator of the game"}, {BACK, "BACK"}};
      if (!ref.empty() && !more) {
        o = {{WRITE, "WRITE", "with the keyboard"}, {SEND, "SEND", quicks()[quick]}};
        spoken(o, by(ref));
        o.push_back({MORE, "REMOVE, BLOCK, REPORT"});
        return o;
      }
      if (ref.empty()) {
        const Net::Guest *g = guest(who);
        const bool near = g && away(*g) < REACH;
        o.push_back({TRADE, "TRADE NUMBERS", near ? "he has to say yes too" : "stand next to each other for that", "", "", !near});
      } else
        o.push_back({REMOVE, "REMOVE", "you are gone from each other's phone"});
      o.push_back({BLOCK, "BLOCK", "silence between you, he is not told"});
      o.push_back({REPORT, "REPORT", "to the operator of the game"});
      o.push_back({BACK, "BACK"});
      return o;
    }
    spoken(o, nullptr);
    if (!asks.empty()) o.push_back({ANSWER, asks, "wants to trade numbers: yes", asks});
    std::vector<std::pair<float, std::string>> l;
    for (auto &q : net.guest)
      if (const float d = away(q.second); d < EAR && !of(q.second.name) && !shut(q.second.name) && q.second.name != asks) l.push_back({d, q.second.name});
    std::sort(l.begin(), l.end());
    for (auto &q : l) {
      std::string s = metres(q.first);
      for (auto &h : heard)
        if (h.name == q.second) s = "\"" + h.text + "\"";
      o.push_back({ONE, q.second, s, q.second, &q == &l[0] ? "NEAR YOU" : ""});
    }
    bool first = true;
    for (auto &h : heard) {
      const bool near = std::any_of(l.begin(), l.end(), [&](const std::pair<float, std::string> &q) { return q.second == h.name; });
      if (near || of(h.name) || shut(h.name) || Net::real() - h.at > 1700) continue;
      o.push_back({ONE, h.name, "\"" + h.text + "\"", h.name, first ? "SAID SOMETHING" : ""});
      first = false;
    }
    for (auto &c : card) o.push_back({ONE, c.name, (c.fresh ? fmt("%d new, ", c.fresh) : "") + where(c), c.ref, &c == &card[0] ? "CONTACTS" : "", false, c.fresh ? 0xffc531u : c.on ? 0x4ac070u : 0x6a665cu});
    for (auto &c : gone) o.push_back({ONE, c.name, "no contact any more", c.ref, &c == &gone[0] ? "REMOVED" : ""});
    for (auto &c : blocked) o.push_back({ONE, c.name, "", c.ref, &c == &blocked[0] ? "BLOCKED" : ""});
    o.push_back({UNSEEN, "HIDE ME ON THE MAP", unseen ? "ON: your contacts only see that you are online" : "OFF: your contacts see where you are", "", "THE MAP"});
    return o;
  }
  static const char *verb(int does) { return does == BLOCK ? "BLOCK" : does == REPORT ? "REPORT" : "REMOVE"; }
  std::string question() const {
    if (sure == BLOCK) return "Block " + who + "? You no longer hear or read each other, here and in every other world, and there are no offers. " + who + " is not told, but may notice that you are gone from the map. You still see each other on the street.";
    if (sure == REPORT) return "Report " + who + " to the operator of the game? What " + who + " has said near you in the last half hour and the last texts to you go along. " + who + " is not told, and is blocked as well.";
    return "Remove " + who + " from your contacts? You are gone from the other phone as well, and nobody can read your texts any more.";
  }
  void act(const Row &r) {
    note.clear();
    if (spoke(r, ref)) return;
    switch (r.does) {
      case ANSWER: return asked() > SOON ? answer(true) : void();
      case ONE:
        was = at, at = 0;
        who = r.a, ref = isRef(r.id) && (by(r.id) || in(gone, r.id) || shut(who)) ? r.id : "";
        if (by(ref)) tell("texts", key(ref));
        return;
      case TRADE:
        if (!r.dim) tell("number", named(who));
        return;
      case WRITE: return net.type(ref);
      case SEND: return tell("text", key(ref) + ",\"text\":" + Js::quote(quicks()[quick]));
      case UNSEEN: return tell("unseen", unseen ? "\"on\":0" : "\"on\":1");
      case MORE: more = true, at = 0; return;
      case REMOVE:
      case BLOCK:
      case REPORT: sure = r.does, at = 0; return;
      case UNBLOCK: tell("unblock", key(ref)); return top();
      case BACK: return back();
      case SURE:
        const std::string it = ref.empty() ? named(who) : key(ref);
        if (sure == REMOVE) tell("remove", it);
        if (sure == REPORT) tell("report", it);
        if (sure != REMOVE && !shut(who)) tell("block", it);
        top();
    }
  }
  void top() { leave(), at = was; }
  void back() {
    if (sure >= 0) sure = -1, at = 0;
    else if (more) more = false, at = 0;
    else top();
  }
  std::string page_;
  std::string key_() const { return who + "/" + ref + fmt("/%d/%d", more, sure); }
  // True: leave. hit, over: what the mouse has clicked and lies on, -1 nothing.
  bool steer(int dx, int dy, bool ok, bool esc, int hit, int over) {
    const auto click = [](float p) { snd.play(SX_CLICK, .3f, 0, p); };
    if (!ref.empty() && !by(ref) && !in(gone, ref) && !shut(who)) top();  // taken off by the other one
    if (writing() && !by(ref)) hush();
    if (writing()) {  // the letters go to net.key(); what comes here is a pad or the mouse
      if (hit < 0 && !dy && !esc && !ok) return false;
      net.key(ok ? 36 : 53, true, nullptr);
      return false;
    }
    if (esc) {
      if (who.empty()) return true;
      return back(), click(1.3f), false;
    }
    const auto r = rows();
    const int n = (int)r.size();
    const auto find = [&](const Row &q) {
      for (int i = 0; i < n; i++)
        if (r[i].does == q.does && r[i].id == q.id && r[i].a == q.a) return i;
      return -1;
    };
    const auto keep = [&] { on_ = n ? r[std::max(0, std::min(at, n - 1))] : Row{-1}; };
    // An offer never slips under the cursor: it goes with its row when another comes in above, and he has to go to an offer himself.
    if (const int i = page_ == key_() ? find(on_) : -1; i >= 0) at = i;
    else if (n > 1 && at <= 0 && r[0].does == ANSWER) at = 1;
    page_ = key_();
    over = over >= 0 && over < (int)drawn.size() ? find(drawn[over]) : -1, hit = hit >= 0 && hit < (int)drawn.size() ? find(drawn[hit]) : -1;
    if (dy && n) at = (at + dy + n) % n, click(1.6f);
    if (over >= 0 && over < n) at = over;
    if (hit >= 0 && hit < n) at = hit, ok = true;
    at = std::max(0, std::min(at, n - 1));
    if (dx && n && r[at].does == SEND) quick = (quick + dx + (int)quicks().size()) % (int)quicks().size(), click(1.6f);
    keep();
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
      for (auto &l : ink.fold(FN_BODY, 18, s, w - 60)) ink.text(FN_BODY, 18, x + 28, q, C(c), l), q += 25;
    };
    const auto r = rows();
    drawn = r;
    if (!on()) say(net.phase == Net::LOBBY || net.phase == Net::IN ? "This server has no phone book yet." : "There is no line to the others just now.", Ink::PAPER);
    else if (sure >= 0) say(question(), Ink::PAPER);
    else if (who.empty() && card.empty()) say("Nobody yet. Stand next to another player and press E, or choose him here while he is near: if he says yes as well, you are in each other's phone. It is the phone of the game: no real phone number is asked for.", Ink::PAPER);
    else if (by(ref)) ink.text(FN_BODY, 17, x + w - 124, y + 24, C(Ink::DUST), where(*by(ref)), 1);
    else if (in(gone, ref)) say("No contact any more. For a week you can still block and report " + who + ", and what " + who + " has written to you goes along.", Ink::PAPER);
    else if (!who.empty() && !shut(who))
      for (auto &h : heard)
        if (h.name == who) say("\"" + h.text + "\"", Ink::PAPER);
    const bool thread = on() && by(ref) && sure < 0 && !more;
    if (thread) {  // the rows stay at the bottom, the texts above them
      const float low = y + h - 18 - 42 * r.size();
      if (!note.empty()) ink.fit(FN_BODY, 17, x + 28, low - 12, C(good ? 0x7af08a : 0xff8a6a), note, w - 60);
      talk(x + 28, y + 70, w - 56, low - (note.empty() ? 6 : 28));
      q = low;
    }
    if (!note.empty() && !thread) say(note, good ? 0x7af08a : 0xff8a6a);
    if (!thread) q += 4;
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
      if (r[i].does == WRITE && writing()) field(x + 18, q, w - 36);
      else row(r[i], i == at, x + 18, q, w - 36, spot, i);
      if (r[i].does == SEND && i == at)
        for (int k : {0, 1}) ink.icon(IC_CHEV, x + w - (k ? 34 : 72 + ink.width(FN_BODY, 16.5f, r[i].b)), q + 18.5f, 12, C(Ink::NIGHT), Ink::Fx(), (k ? 1 : -1) * PI / 2);
      q += step;
    }
  }
  // The texts, the last one at the bottom, as many as fit.
  void talk(float x, float top, float w, float low) const {
    if (said.empty()) return void(ink.text(FN_BODY, 17, x, top + 16, Ink::C(Ink::DUST), "No texts yet. They are kept for 30 days."));
    float y = low;
    for (auto t = said.rbegin(); t != said.rend(); ++t) {
      const auto l = ink.fold(FN_BODY, 17, t->text, w * .62f);
      float b = 0;
      for (auto &s : l) b = std::max(b, ink.width(FN_BODY, 17, s));
      const float h = 21.f * l.size() + 11, W = b + 24, X = t->mine ? x + w - W : x;
      if (y - h < top) break;
      ink.box(X, y - h, W, h, 10, Ink::C(t->mine ? 0x2f5a40 : 0x34313b));
      for (size_t i = 0; i < l.size(); i++) ink.text(FN_BODY, 17, X + 12, y - h + 16 + 21.f * i, Ink::C(Ink::PAPER), l[i]);
      ink.text(FN_BODY, 13, t->mine ? X - 8 : X + W + 8, y - 12, Ink::C(Ink::DUST), since(t->at), t->mine ? 1 : -1);
      y -= h + 5;
    }
  }
  static void field(float x, float q, float w) {  // the end of what he types, when it is too long
    ink.box(x, q, w, 37, 8, Ink::C(0x121016), {0, 0, 0, -1}, 2, Ink::C(Ink::CAB));
    std::string s = net.typed;
    const std::string left = fmt("%d", 160 - (int)s.size());
    while (ink.width(FN_BODY, 18, s) > w - 90) s.erase(0, 1);
    ink.text(FN_BODY, 18, x + 16, q + 18.5f, Ink::C(Ink::PAPER), s);
    if (fmod(Net::real(), 1) < .55) ink.box(x + 18 + ink.width(FN_BODY, 18, s + (s.empty() || s.back() != ' ' ? "" : ".")), q + 8, 2, 21, 0, Ink::C(Ink::CAB));
    ink.text(FN_BODY, 14, x + w - 14, q + 18.5f, Ink::C(Ink::DUST), left, 1);
  }
  static void clip(Face f, float sz, float x, float y, vec4 c, std::string s, float room) {  // up to x; too long, it ends in dots
    if (ink.width(f, sz, s) > room) {
      do {
        while (!s.empty() && (s.back() & 0xc0) == 0x80) s.pop_back();
        if (!s.empty()) s.pop_back();
      } while (!s.empty() && ink.width(f, sz, s + "...") > room);
      s += "...";
    }
    ink.text(f, sz, x, y, c, s, 1);
  }
  template <class F>
  static void row(const Row &r, bool on, float x, float q, float w, F &&spot, int i) {
    const vec4 fg = Ink::C(on ? Ink::NIGHT : r.dim ? Ink::DUST : Ink::PAPER);
    const float m = q + 18.5f, a = x + (r.dot ? 38 : 16);
    ink.box(x, q, w, 37, 8, Ink::C(on ? Ink::CAB : 0x24222a));
    if (r.dot) ink.disc(x + 21, m, 6, Ink::C(r.dot));
    ink.fit(FN_CAPS, 18, a, m + .5f, fg, r.a, w * .5f - 20);
    clip(FN_BODY, 16.5f, x + w - (r.does == SEND && on ? 40 : 16), m, Ink::C(on ? Ink::NIGHT : Ink::DUST), r.b, w * .5f - 30);
    spot(x, q, w, 37, i);
  }
};
static Friends friends;
bool Gigs::book(std::string &s) {
  if (!friends.on()) return false;
  const int n = friends.fresh();
  s = n ? fmt("Contacts: %d new", n) : "Contacts";
  return n > 0;
}
void Gigs::bookOpen() { friends.wants = true; }
