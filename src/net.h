// ============================================================================
//  26. OTHER PLAYERS
//      A shared world is everybody's own game with the others drawn into it:
//      where they are, how they stand, what they drive, say and have wrecked.
//      The other half is forestcity-519-server (src/protocol.js): a change of
//      the bytes needs VERSION up in both. Whatever comes in was written by
//      somebody else's program, so every number is brought into its range.
// ============================================================================

// Numbers into bytes and back, little endian. A reader past the end gives zeros and says so in bad.
struct Packer {
  std::string s;
  void raw(const void *p, size_t n) { s.append((const char *)p, n); }
  void u8(int v) { s += (char)std::max(0, std::min(255, v)); }
  void i8(float v) { s += (char)(int8_t)clampf(roundf(v), -127, 127); }
  void u16(unsigned v) { raw((const uint16_t[]){(uint16_t)v}, 2); }
  void u32(uint32_t v) { raw(&v, 4); }
  void f32(float v) { raw(&v, 4); }
  void i16(float v) { raw((const int16_t[]){(int16_t)clampf(roundf(v), -32767, 32767)}, 2); }
  void v16(vec3 v, float k) { i16(v.x * k), i16(v.y * k), i16(v.z * k); }
  void q16(quat q) { i16(q.x * 32000), i16(q.y * 32000), i16(q.z * 32000), i16(q.w * 32000); }
};
struct Unpacker {
  const char *p, *e;
  bool bad = false;
  Unpacker(const char *b, size_t n) : p(b), e(b + n) {}
  template <class T>
  T get() {
    T v = T();
    if ((size_t)(e - p) < sizeof v) return bad = true, v;
    memcpy(&v, p, sizeof v);
    p += sizeof v;
    return v;
  }
  int u8() { return get<uint8_t>(); }
  int i8() { return get<int8_t>(); }
  int u16() { return get<uint16_t>(); }
  uint32_t u32() { return get<uint32_t>(); }
  float i16(float k) { return get<int16_t>() / k; }
  float f32(float most) {
    const float v = get<float>();
    return v == v ? clampf(v, -most, most) : (bad = true, 0.f);
  }
  vec3 v16(float k) {
    const float x = i16(k), y = i16(k);
    return {x, y, i16(k)};
  }
  quat q16() {
    const float x = i16(32000), y = i16(32000), z = i16(32000), w = i16(32000);
    const float l = sqrtf(x * x + y * y + z * z + w * w);
    if (!(l > .5f)) return bad = true, quat();
    quat q;
    q.x = x / l, q.y = y / l, q.z = z / l, q.w = w / l;
    return q;
  }
};

struct Net {
  static const int VERSION = 11;
  static constexpr float LATE = .13f;  // seconds others are shown behind the time: two of their pictures and a little
  enum Phase { OFF, CALLING, SIGNIN, LOBBY, JOINING, IN, CHECKING, NAMING } phase = OFF;  // CHECKING, NAMING: signing in without the browser, see account.h
  struct World {
    int id, players, max;
    std::string name;
  };
  std::vector<World> worlds;
  std::string me, code, url, note, world, save;  // code: what the browser must show too; note: what went wrong; save: the account's progress, as a save file
  bool entered = false;                          // set once when a world opens; the menu takes it from there
  bool again = false;                            // the line broke in the middle of a game: try to come back
  bool back = false;                             // that world is the one he was in a moment ago
  bool thrown = false;                           // his account plays somewhere else now
  std::string town;                              // where that save is at home, when that is not here
  std::string who;                               // a number of the account: its name may have letters this game cannot show
  std::string sid;                               // the id of that save, see mine()
  bool has = false, broken = false, bring = false;  // there is one; it cannot be read here; he brings the game he plays alone as his first one online
  std::deque<std::pair<std::string, std::string>> sent;  // saves on their way: id and text

  std::string pass;                              // a session of the website, handed over once instead of a key
  bool knows = false, asks = false, listed = true, expired = false;  // the server knows that way; it wants a name (wrong: what is the matter with the last); the key has run out
  std::string wrong;
  std::string farewell;  // a key that is to be ended: this computer has forgotten it already
  double greetT = 0;

  // ---- one instant of another player ----
  struct Pose {
    double t = 0;
    vec3 p, v;
    int mode = 0, flags = 0, item = 0;
    float yaw = 0;
    vec3 aim;
    Skel sk;
    bool board = false, car = false, inside = false;
    vec3 boardP, carP;
    quat boardQ, carQ;
    VehS veh;
    vec3 carV;
  };
  struct Guest {
    std::string name;
    Look look;
    bool dressed = false, plain = false, shorn = false;  // plain: has never chosen anything; shorn: but his hair
    std::deque<Pose> was;
    double off = 1e9, heard = 0;
    int car = -1;
    uint32_t gen = 0;
    Pose now;  // as shown at this tick
    bool here = false;
    std::string says;
    float sayT = 99;
  };
  std::map<int, Guest> guest;

  // ---- what lies about ----
  struct Junk {
    bool house = false, mine = false, gone = false, fresh = false;
    int prop = -1;  // which kind of pole, fence or sign. It stands again when its street is built anew
    uint32_t ref = 0;
    vec3 p;
    std::string body;
    int car = -1;
    uint32_t gen = 0;
    float sink = 0, look = 0;
  };
  std::map<int, Junk> junk;
  std::deque<std::pair<int, vec3>> felled;    // poles, fences and signs knocked over since the last report: kind and foot
  float layT = 0;
  std::set<int> struck;                       // houses hit since the last report
  std::map<int, std::pair<uint32_t, float>> smashed;  // slot -> which car, and since when it has lain still
  std::set<uint32_t> told;                    // cars of his that the server knows
  std::map<uint32_t, std::pair<vec3, std::string>> left;  // what he told, for when he comes back and his own is gone

  struct Line {
    std::string who, text;
    float t = 0;
  };
  std::deque<Line> chat;
  bool typing = false, shift = false;
  std::string typed, to;  // to: the contact he writes to, on the page of friends.h; empty: said on the street

  Wire wire;
  std::string token;
  bool greeted = false;
  bool placed = false, hid = false;  // the server knows where he is in this world; and that nobody else may
  int hidX = 0, hidZ = 0;
  double hidT = 0;
  double sendT = 0, lookT = 0, statT = 0, saveT = 0, clock = 0, joinT = 0, retry = 0, skyT = 0, adT = 0, lostT = 0;
  double wall = 0, rail = 0, railT = 0;  // hours since 1970 at skyT, on the clocks of London and in the timetable of the trains; railT: the latter as shown
  float utc = 0;
  int want = 0, last = -1;
  std::string sentLook;
  uint32_t lastGen = 0;
  double statSent = 0;
  std::string dir;

  bool alone = false;  // he races, see rivals.h: of the others only those he races are there
  bool on() const { return phase == IN; }
  bool pretend = false;  // only the clock of others, for tests
  bool shared() const { return pretend || (on() || (again && clock - lostT < 60)); }  // a line that breaks for a moment does not throw the sun about
  static double real() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
  static const char *server() {
    const char *s = getenv("GRIDLOCK_SERVER");
    return s ? s : "wss://play.forestcity519.ca/play";
  }
  static const char *keep(const std::string &s) {  // a name the map may point to for as long as it likes
    static std::set<std::string> all;
    return all.insert(s).first->c_str();
  }
  static std::string plain(const std::string &s, size_t n) {  // letters the game's fonts have; Latin-1 comes as two bytes and stays
    std::string o;
    for (size_t i = 0; i < s.size() && o.size() < n; i++) {
      const unsigned char c = (unsigned char)s[i];
      if (c >= 32 && c < 127) o += (char)c;
      else if ((c == 0xc2 || c == 0xc3) && i + 1 < s.size() && o.size() + 1 < n) o += (char)c, o += s[++i];
    }
    return o;
  }

  // ---- coming and going ----
  void open(const std::string &folder) {  // where the key of this account lies
    dir = folder;
    if (FILE *f = dir.empty() ? nullptr : fopen((dir + "/online.txt").c_str(), "r")) {
      char b[128] = "";
      if (fgets(b, sizeof b, f)) token = b;
      while (!token.empty() && isspace((unsigned char)token.back())) token.pop_back();
      fclose(f);
    }
  }
  void remember() {
    if (dir.empty()) return;
    if (token.empty() && access((dir + "/online.txt").c_str(), F_OK)) return;  // a key that is there has to go
    Saves::write(dir, "online.txt", token + "\n", 0600);
  }
  void call() {
    if (phase != OFF) return;
    note.clear(), code.clear();
    dial();
  }
  // With a session of the website, in place of the key he does not have yet.
  bool enter(const std::string &session) {
    if (phase != OFF) return false;
    const std::string s = server();
    note.clear(), code.clear();
    if (s.compare(0, 6, "wss://") && s.compare(0, 15, "ws://127.0.0.1:") && s.compare(0, 15, "ws://127.0.0.1/")) return note = "The line to this server is not safe enough to sign in on.", false;
    pass = session;
    token.clear();
    again = false;
    dial();
    return true;
  }
  void christen(const std::string &name, bool list) { say("{\"t\":\"name\",\"name\":" + Js::quote(name) + ",\"listed\":" + (list ? "true}" : "false}")); }
  void dial() {
    phase = CALLING;
    greeted = thrown = false;
    wire.call(server());
  }
  void leave(bool all = true) {  // out of the world; all: off the line too
    if (on()) report(true, true), seen();
    clear();
    want = 0;
    if (all) wire.hang(), phase = OFF, again = false, part();
    else if (phase == IN || phase == JOINING) say("{\"t\":\"leave\"}"), say("{\"t\":\"worlds\"}"), phase = LOBBY;
  }
  void tidy() { say("{\"t\":\"tidy\"}"); }  // what he has wrecked goes, for everybody
  void seen() {
    if (const std::string s = ads.report(); !s.empty()) say(s);  // totals only: which ad, how often
  }
  void bye() {  // the program ends: the account gets the last word, if the line takes it within a moment
    if (on()) report(true, true), seen(), say("{\"t\":\"leave\"}");
    wire.hang();
    phase = OFF, again = false;
  }
  void signOut() {
    const std::string key = token;
    token.clear();
    remember();
    if (on()) leave(false);  // his game goes first: the key is dead after this
    if (phase != OFF) return say(signout(key)), leave();
    note.clear(), again = false;  // no line: call the server for this alone
    farewell = key;
    dial();
  }
  static std::string signout(const std::string &key) { return "{\"t\":\"signout\",\"token\":" + Js::quote(key) + "}"; }
  void part() {  // the server has not said that the key is dead
    if (!farewell.empty()) farewell.clear(), expired = false, note = "You are signed out on this computer only: the server could not be told.";
  }
  void join(int id) {
    if (!town.empty()) return void(note = "Your online game is in another city: " + town + ". Go there to play it, or start over.");
    if (broken) return void(note = "Your online game cannot be read here. Is there a newer version of the game?");
    note.clear();
    want = id;
    phase = JOINING;
    say(fmt("{\"t\":\"join\",\"world\":%d}", id));
  }
  void say(const std::string &s) { wire.send(true, s); }
  std::string wear() const { return fmt("{\"outfit\":%d,\"hair\":%d,\"karma\":%d", shopping.outfit, shopping.hair, (int)karma.v) + (shopping.me.made() ? ",\"person\":" + shopping.me.text() : "") + "}"; }
  void greet() {
    const std::string head = fmt("\"v\":%d,\"friends\":1,\"race\":1,\"squirrel\":1,\"look\":", VERSION) + wear();
    if (!farewell.empty()) say(signout(farewell));
    else if (!pass.empty()) say("{\"t\":\"account\"," + head + ",\"token\":" + Js::quote(pass) + "}"), wipe(pass), phase = CHECKING, knows = false, greetT = clock;
    else if (token.empty()) say("{\"t\":\"signin\"," + head + "}");
    else say("{\"t\":\"hello\"," + head + ",\"token\":" + Js::quote(token) + "}");
  }
  // Only a page of the server the game itself has called, so nobody can send him anywhere else.
  bool browse() const {
    const std::string s = server();
    const size_t a = s.find("://") + 3, b = s.find('/', a);
    const std::string host = s.substr(a, b - a), page = (s[2] == 's' ? "https://" : "http://") + host + "/";
    std::string u = url;
    if (host.compare(0, 10, "127.0.0.1:") == 0 && !u.compare(0, 17, "http://localhost:")) u = "http://127.0.0.1:" + u.substr(17);
    if (u.compare(0, page.size(), page)) return false;
    for (char c : url)
      if (!isalnum((unsigned char)c) && !strchr(":/._-", c)) return false;
    return show(url);
  }
  static bool show(const std::string &url) {
    if (getenv("GRIDLOCK_SHOTS")) return fprintf(stderr, "would open: %s\n", url.c_str()), true;
#ifdef _WIN32
    return winShow(url.c_str());
#endif
    const pid_t p = fork();
    if (!p) {
      if (fork()) _exit(0);
#ifdef __APPLE__
      execlp("open", "open", url.c_str(), (char *)nullptr);
#else
      execlp("xdg-open", "xdg-open", url.c_str(), (char *)nullptr);
#endif
      _exit(1);
    }
    if (p > 0) waitpid(p, nullptr, 0);
    return p > 0;
  }

  void drop(Guest &g) {
    if (g.car >= 0 && cars.v[g.car].on && cars.v[g.car].gen == g.gen) cars.remove(g.car);
    g.car = -1;
  }
  void clear() {
    for (auto &q : guest) drop(q.second);
    guest.clear();
    for (auto &q : junk) {
      Junk &j = q.second;
      if (j.car >= 0 && !j.mine && cars.v[j.car].on && cars.v[j.car].gen == j.gen) cars.remove(j.car);
    }
    junk.clear();
    for (int id : gWrecks.hurt()) mend(id);  // every world has its own ruins
    gWrecks.news.clear(), struck.clear(), smashed.clear(), felled.clear(), gFell.clear();
    typing = false;
    entered = false;
  }

  // ---- once a picture, whether the game stands still or not ----
  void frame(float dt) {
    clock = real();
    if (phase == OFF) {
      if (again && clock > retry) dial();
      return;
    }
    for (auto &l : chat) l.t += dt;
    while (!chat.empty() && chat.front().t > 30) chat.pop_front();
    for (auto &q : guest) q.second.sayT += dt;
    if (phase == CALLING && wire.state == Wire::UP && !greeted) greeted = true, greet();
    Wire::Msg m;
    for (int k = 0; k < 400 && wire.next(m); k++) {
      if (m.text) {
        int bad;
        Js message = Js::read(m.s,&bad);
        if (!bad && m.s.find('\0') == std::string::npos) hear(message);
      } else if (!m.s.empty()) {
        if (m.s[0] == 2) near(m.s);
        if (m.s[0] == 4 || m.s[0] == 5) rival(m.s,m.at);
        if (m.s[0] == 6) acorn(m.s);
      }
    }
    if (phase == CHECKING && !knows && clock - greetT > 5) {  // an older server passes over what it does not know, and waits 10 s for something it does
      note = "This server cannot sign you in from here yet, so do it once in the browser.";
      phase = CALLING;
      greet();
    }
    if (wire.state == Wire::DOWN) {
      wipe(pass);
      const bool redial = !thrown && (phase == IN || (again && phase != SIGNIN));
      if (note.empty()) note = wire.why;
      wire.hang();
      part();
      if (phase == IN) lostT = clock, clear(), gDash.say(thrown ? "PLAYING ELSEWHERE" : "LOST THE LINE", thrown ? note : "Trying to get back to the others.", 0xffb02a, 5);
      phase = OFF;
      again = redial && !token.empty();
      retry = clock + 5;
      return;
    }
    if (!on()) return out.clear();
    if (!out.empty() && !saves.busy) say(out), out.clear();
    if (clock - sendT > .05) sendT = clock, tell();
    if (clock - lookT > 1 && !estate.veiled(hero.p)) {
      lookT = clock;
      if (const std::string l = wear(); l != sentLook) sentLook = l, say("{\"t\":\"look\",\"look\":" + l + "}");
    }
    if (clock - statT > 20) statT = clock, report(clock - saveT > 60);
    if (clock - adT > 60) adT = clock, seen();
  }
  void report(bool file, bool now = false);  // front.h, once the tally is known. file: with his game, on the disk first. now: he is about to be gone
  std::string out;         // that message, while the pen writes the same to the disk

  // ---- his game online ----
  // Every save has an id of its own, and goes to the server with those it grew out of. The server takes it only if what it has is one of them, so nothing old ever
  // goes over something newer. Here the same: the copy on this computer counts only while the server's id is one of its own, then it is that one or later.
  static std::string id() {
    std::random_device r;
    return fmt("%08x%08x", (unsigned)r(), (unsigned)r());
  }
  static bool known(const std::string &s) { return s.size() == 16 && s.find_first_not_of("0123456789abcdef") == std::string::npos; }
  static std::string tagged(const std::string &s) { return s.empty() ? "none" : s; }  // none: the account has never had one. old: from before there were ids
  std::string bases() const {
    std::string o;
    for (auto &q : saves.tag.ids) o += (o.empty() ? "\"" : ",\"") + (q == "none" ? "" : q) + "\"";
    return "[" + o + "]";
  }
  // The copy on this computer, if it is of this account and nothing newer is on the server.
  bool mine(SaveData &d, Tag &t, std::string &text) const {
    if (saves.read(Saves::online(who), text) != Saves::READ || !Saves::parse(text, d)) return false;
    Saves::lines(text, t);
    const auto q = std::find(t.ids.begin(), t.ids.end(), tagged(sid));
    if (q == t.ids.end() || (!known(sid) && (who.empty() || t.account != who))) return false;
    t.ids.erase(t.ids.begin(), q);
    return true;
  }
  // The game on this computer that could go online. Version 0.1 had one game for both, and sent it only while he was in a world: then the furthest one here.
  SaveData along(const SaveData &alone) const {
    SaveData d = alone;
    if (sid == "old")
      for (int i = 0; i < Saves::PLACES; i++)
        if (saves.place[i].has && !saves.runs(i) && saves.place[i].d.secs > d.secs) d = saves.place[i].d;
    return d;
  }
  bool first() const {  // his account has no game online, never had one or started over, or one of version 0.1 that is behind the one here: he says which it is to be
    SaveData d, was;
    Tag t;
    std::string s;
    const SaveData a = along(saves.held);
    if (!a.begun() || mine(d, t, s)) return false;
    return save.empty() || (sid == "old" && Saves::parse(save, was) && a.secs > was.secs + 1);
  }
  // Which game he has here, before it is loaded. alone: the one he could bring along. anew: another one begins. False: what gives way could not be kept.
  bool choose(SaveData &d, const SaveData &alone, bool &anew) {
    anew = false;
    Tag t;
    std::string s;
    if (mine(d, t, s)) return saves.tag = t, saves.tag.account = who, true;
    if (!s.empty() && !saves.keep(s, "online")) return false;
    // Sent by a game from before the book: the one here is kept.
    const double born = !who.empty() && who == t.account ? d.born : 0;
    const auto local = d.book;
    t = Tag();
    t.account = who, t.ids = {tagged(sid)};
    saves.tag = t;
    d = SaveData();
    if (bring && (save.empty() || sid == "old")) return (save.empty() || saves.keep(save, "online")) && (d = along(alone), d.title.clear(), true);
    if (!save.empty() && Saves::parse(save, d)) {
      if (!d.book.kept && born > 0 && born == d.born && local.kept) d.book = local;
      if (!d.person.made()) d.person = alone.person;  // uploaded by a game from before there were any
      return true;
    }
    d = SaveData();
    d.born = (double)time(nullptr);
    return anew = true;
  }
  // He begins again. Told to the server with the id he has seen, so that a message that comes twice or late does nothing.
  void restart() { say("{\"t\":\"reset\",\"id\":\"" + id() + "\",\"base\":\"" + sid + "\"}"); }

  void acorn(const Js &m);  // squirrel_net.inc
  void acorn(const std::string &data);
  bool phone(const Js &m);  // friends.h. True: it was for the contacts alone
  bool track(const Js &m);  // rivals.h, the same for races
  void rival(const std::string &b, double at);
  void hear(const Js &m) {
    const std::string &t = m["t"].s;
    if (t == "squirrel") return acorn(m);
    if (t == "welcome") acorn(m);
    if (phone(m) || track(m)) return;
    if (t == "signin") {
      phase = SIGNIN;
      url = m["url"].s, code = plain(m["code"].s, 8);
      if (!browse()) note = "The browser could not be opened.";
    } else if (t == "out" && !farewell.empty())
      farewell.clear(), wire.hang(), phase = OFF;
    else if (t == "wait")
      knows = true;
    else if (t == "name" && (phase == CHECKING || phase == NAMING || phase == CALLING)) {
      phase = NAMING;
      knows = asks = true;
      listed = m["listed"].n;
      wrong = plain(m["wrong"].s, 120);
    } else if (t == "session") {
      token = m["token"].s;
      for (char c : token)
        if (!isalnum((unsigned char)c) && c != '-' && c != '_') return token.clear();
      remember();
    } else if (t == "welcome") {
      me = plain(m["name"].s, 40);
      who = known(m["who"].s) ? m["who"].s : "";
      save = m["save"].s;
      sid = m["id"].s;
      if (sid != "old" && !known(sid)) sid.clear();
      SaveData d;
      has = !save.empty(), broken = has && !Saves::parse(save, d);
      town = has && !d.city.empty() && d.city != Saves::city() ? d.city : "";
      list(m["worlds"]);
      phase = LOBBY;
      note.clear();
      if (saves.away) {  // back after a break: is it still the same game?
        auto &t = saves.tag.ids;
        const auto q = std::find(t.begin(), t.end(), tagged(sid));
        if (q == t.end()) return elsewhere();
        t.erase(t.begin(), q);
      }
      if (want) join(want);
    } else if (t == "saved") {
      auto &l = saves.tag.ids;
      const auto q = std::find(l.begin(), l.end(), m["id"].s);
      if (q == l.end() || !known(*q)) return;
      l.erase(l.begin(), q);
      sid = l.front(), has = true, broken = false, town.clear();
      while (!sent.empty() && sent.front().first != sid) sent.pop_front();  // what the server has now, in case he goes in again from the list of worlds
      if (!sent.empty()) save = sent.front().second;
    } else if (t == "stale") {
      if (saves.away) elsewhere();
    } else if (t == "reset") {
      if (!known(m["id"].s)) return;
      sid = m["id"].s, save.clear(), has = broken = false, town.clear();
      note = "Done. Your next game online starts from the beginning.";
    } else if (t == "worlds")
      list(m["worlds"]);
    else if (t == "joined") {
      clear();
      phase = IN;
      placed = hid = false;
      back = again, again = thrown = false;
      statT = saveT = clock;  // the first report waits until the right game is loaded
      joinT = clock;
      sentLook.clear();
      want = m["world"]["id"].i(0, 9999);
      world = plain(m["world"]["name"].s, 40);
      sky(m["clock"]);
      for (auto &q : m["players"].kids) meet(q.second);
      entered = true;
      gDash.big.clear();
      const int n = (int)guest.size();
      gDash.say(world.c_str(), n == 0 ? std::string("Nobody else is here yet.") : n == 1 ? guest.begin()->second.name + " is here too." : fmt("%d others are here.", n), 0x7af08a, 5);
    } else if (t == "error") {
      const std::string &c = m["code"].s;
      if (c == "slow") return line("", plain(m["text"].s, 120));  // about what he has just written: nothing for the menu
      note = plain(m["text"].s, 120);
      if (c == "signin") token.clear(), remember(), expired = true;
      if (c == "elsewhere") {  // the server waits a moment for the last word
        if (on()) report(true, true), say("{\"t\":\"leave\"}");
        thrown = true, want = 0, bring = false;  // whoever signs in here next is asked himself
      }
      if (c == "version" && again) again = false, gDash.say("NEW VERSION", note, 0xffb02a, 8);  // it came out while he played: calling again changes nothing
      if (c == "full" && phase == JOINING) phase = LOBBY, say("{\"t\":\"worlds\"}");
    }
    if (!on()) return;
    if (t == "in") {
      meet(m["p"]);
      line("", plain(m["p"]["name"].s, 40) + " has come into town.");
    } else if (t == "out") {
      const auto q = guest.find(m["id"].i(0, 65535));
      if (q == guest.end()) return;
      line("", q->second.name + " has left.");
      drop(q->second);
      guest.erase(q);
    } else if (t == "gone") {  // still in this world, but where is his own affair
      const auto q = guest.find(m["id"].i(0, 65535));
      if (q != guest.end()) drop(q->second), q->second.was.clear(), q->second.off = 1e9, q->second.here = false;
    } else if (t == "look") {
      const auto q = guest.find(m["id"].i(0, 65535));
      if (q != guest.end()) dress(q->second, m["look"]);
    } else if (t == "said") {
      const int id = m["id"].i(0, 65535);
      const auto q = guest.find(id);
      const std::string s = plain(m["text"].s, 200);
      line(q == guest.end() ? me : q->second.name, s);
      if (q != guest.end()) q->second.says = s, q->second.sayT = 0, snd.play(SX_CLICK, .4f, 0, 1.4f);
    } else if (t == "clock")
      sky(m["clock"]);
    else if (t == "wreck")
      lie(m["w"], m["now"].n > 0);
    else if (t == "wrecked") {  // one of his own, under the server's number
      Junk &j = junk[m["id"].i(0, 1 << 30)];
      j.mine = true;
      j.house = m["kind"].s == "house";
      j.ref = (uint32_t)std::max(0., std::min(4294967295., m["ref"].n));
      if (const auto l = left.find(j.ref); !j.house && l != left.end()) j.p = l->second.first, j.body = l->second.second, left.erase(l);
    } else if (t == "cleared")
      for (auto &q : m["ids"].kids)
        if (const auto j = junk.find(q.second.i(0, 1 << 30)); j != junk.end()) j->second.gone = true;
  }
  void elsewhere() {  // the server has something that did not grow out of what is played here. The next time he goes in that one is loaded, and this one is kept
    leave();
    note = "Your online game has gone on somewhere else. Go in again to load it. What you just did is in the folder \"kept\" beside your saved games.";
  }
  void line(const std::string &who, const std::string &s) {
    if (s.empty()) return;
    chat.push_back({who, s, 0});
    if (chat.size() > 40) chat.pop_front();
  }
  void list(const Js &w) {
    worlds.clear();
    for (auto &q : w.kids)
      if (worlds.size() < 12) worlds.push_back({q.second["id"].i(0, 9999), q.second["players"].i(0, 9999), q.second["max"].i(0, 9999), plain(q.second["name"].s, 32)});
  }
  // The clocks of this world, now. Everybody has to agree on that of the trains to a fraction of a second.
  double wallNow() const { return wall + (real() - skyT) / 3600; }
  double railNow() const { return rail + (real() - skyT) * Env::FAST / 60; }
  static void split(double t, int &day, float &hour) { day = (int)floor(t / 24), hour = std::min(23.9999f, (float)(t - 24. * day)); }
  // Signals run on the clock of the trains, in real seconds. now: nobody has seen them for a while. Else it is drawn there gently, so no green goes out under somebody.
  void lamps(float dt, bool now = false) {
    const double off = (now ? railNow() : railT) * 60 / Env::FAST - gTime - gSignals;
    if (now) gSignalJump = gTime;
    gSignals += now ? off : std::clamp(off, -.25 * dt, .25 * dt);
  }
  double tockT = 0;  // real(), at the last tick
  void home() { gEnv.live = false, gEnv.utc = 0; }  // whoever calls this puts the hour of his own game back
  void sky() {  // the hour and weather of this world, at once
    gEnv.live = true;
    railT = railNow();
    tock(0);
    weather.jump = true;
  }
  // Every tick, in place of the game's own clock. That of the trains is drawn gently to the server's: ticks come in bursts, and a train must not jerk.
  void tock(float dt) {
    split(wallNow(), gEnv.day, gEnv.hour), gEnv.utc = utc;
    railT += Env::FAST * dt / 60;
    const double off = railNow() - railT;
    railT = fabs(off) > .02 ? railNow() : railT + off * std::min(1.f, dt * 1.5f);
    split(railT, gEnv.railDay, gEnv.rail);
    const double was = tockT;
    tockT = real();
    lamps(dt, tockT - was > .5);  // he comes back from a menu, the map or a replay, or in for the first time: his own clock has stood still
  }
  void sky(const Js &c) {
    const auto hour = [&](const char *k) { return std::max(0., std::min(23.999999, c[k].n)); };
    wall = c["day"].i(0, 99999) * 24. + hour("hour");
    rail = c["run"].i(0, 9999999) * 24. + hour("rail");
    const Js &w = c["sky"];
    const auto of = [&](const char *k, float lo, float hi) { return clampf((float)w[k].n, lo, hi); };
    weather.real = {of("fall", 0, 1), of("white", 0, 1), of("fog", 0, 1), of("cloud", 0, 1), of("lies", 0, 1), of("temp", -45, 45), w["wind"].kind == Js::NUM ? of("wind", 0, 150) : 14, w["wet"].kind == Js::NUM ? of("wet", 0, 1) : -1};
    utc = clampf((float)c["utc"].n, -12, 14);
    skyT = real();
  }
  void meet(const Js &p) {
    Guest &g = guest[p["id"].i(0, 65535)];
    drop(g);
    g = Guest();
    g.name = plain(p["name"].s, 40);
    dress(g, p["look"]);
  }
  static void dress(Guest &g, const Js &l) {
    const int k = l["karma"].i(-100, 100);
    Karma q;
    q.set((float)k);
    g.look = dressed(Person::read(l["person"]), l["outfit"].i(0, 9999), l["hair"].i(0, 9999), q.step_);
    g.plain = !Person::read(l["person"]).made() && !l["outfit"].i(0, 9999), g.shorn = l["hair"].i(0, 9999);
    g.look.hero = false;
  }

  // ---- positions ----
  void tell() {
    if (game_ == nullptr || entered) return;  // entered: which game goes on here, and so where he lives, is not settled yet
    const Snap &s = *game_;
    // Near home nobody hears of him. The server alone learns about where he looks from, so that he sees the others; again now and then, since it may let a message fall.
    if (estate.veiled(s.pos, hid ? 8 : 0)) {
      last = -1;  // the car at the kerb is forgotten for good: the ring of a house he has left goes while that car still stands there
      const int x = (int)roundf(s.pos.x / 200) * 200, z = (int)roundf(s.pos.z / 200) * 200;
      if (hid && x == hidX && z == hidZ && clock - hidT < 2) return;
      placed = hid = true, hidX = x, hidZ = z, hidT = clock;
      return say(fmt("{\"t\":\"hide\",\"x\":%d,\"z\":%d}", x, z));
    }
    if (hero.dead) return;
    placed = true, hid = false;
    Packer o;
    // A bus origin is farther from its driver's hands than the joint limit.
    const int boarding = s.mode == PM_ENTER && player.stage != Player::S_WALK ? player.target : -1;
    const vec3 p = boarding >= 0 && Player::highCab(cars.v[boarding].kind) ? s.sk.j[J_PELVIS] : s.pos;
    o.u8(1), o.f32(p.x), o.f32(p.y), o.f32(p.z), o.u8(s.mode == PM_RIDE || s.mode == PM_SPORT ? PM_FOOT : s.mode);
    o.u32((uint32_t)(uint64_t)(clock * 1000));
    o.i16(wrapPi(s.heading) * 10000);
    o.u16((unsigned)s.flags & 0xffff);
    o.u8(s.item);
    o.i8(s.aim.x * 100), o.i8(s.aim.y * 100), o.i8(s.aim.z * 100);
    o.v16(s.vel, 100);
    const bool in = (s.mode == PM_CAR || s.mode == PM_BIKE) && s.veh >= 0;
    if (in) last = s.veh, lastGen = cars.v[last].gen;
    if (last >= 0 && (!cars.v[last].on || cars.v[last].gen != lastGen || cars.v[last].wrecked || cars.v[last].guest || len(cars.v[last].p - p) > 120)) last = -1;
    int c = in ? s.veh : last >= 0 && estate.veiled(cars.v[last].p) ? -1 : last;  // nor the car he has left at the house
    if (boarding >= 0) {
      const Vehicle &v = cars.v[boarding];
      if ((armoured(v.kind) || Player::highCab(v.kind)) && !estate.veiled(v.p)) c = boarding;
    }
    int line_ = -1;  // he rides: the bus as his car, and in its paint, which is always the same, by which trip others know it. An older game draws one more bus with him in it
    if (const Buses::Run *q = s.mode == PM_RIDE && riding.on ? riding.bus() : nullptr)
      if (const Vehicle *v = Riding::car(*q); v && q->to()) c = v->id, line_ = q->to()->trip & 4095;
    const bool board = s.flags & SNF_BOARD, car = c >= 0 && s.veh_[c].kind >= 0;
    float ex = 0;
    if (car)
      for (float q : s.veh_[c].ex) ex += fabsf(q);
    o.u8(board | car << 1 | in << 2 | (ex > 0) << 3);
    for (auto &j : s.sk.j) o.v16(j - p, 1000);
    if (board) o.v16(s.boardP - p, 1000), o.q16(s.boardQ);
    if (car) {
      const VehS &v = s.veh_[c];
      o.u8(elder(v.kind)), o.f32(v.p.x), o.f32(v.p.y), o.f32(v.p.z), o.q16(v.q), o.v16(cars.v[c].v, 100);
      if (line_ >= 0) o.u8(0xe0 | line_ >> 8), o.u8(0xe0 | (line_ >> 4 & 15)), o.u8(0xe0 | (line_ & 15));
      else o.u8((int)(v.col.x * 255)), o.u8((int)(v.col.y * 255)), o.u8((int)(v.col.z * 255));
      o.i8(v.steer * 100), o.i16(v.lean * 5000);
      for (float q : v.susp) o.u8((int)(q * 255));
      o.u16((unsigned)(fmodf(fmodf(v.spinF, TAU) + TAU, TAU) / TAU * 65535)), o.u16((unsigned)(fmodf(fmodf(v.spinR, TAU) + TAU, TAU) / TAU * 65535));
      o.u16((unsigned)clampf(v.rpm, 0, 65535)), o.u8((int)(v.burn * 255)), o.u8((int)(v.slide * 255)), o.i8(v.door * 100), o.i8(v.thr * 100), o.i8(v.gear), o.u8(v.engine);
      o.u32(v.broken | youthOf(v.kind) << 24), o.u32(v.loose), o.u16((unsigned)v.lights);
      if (ex > 0)
        for (float q : v.ex) o.f32(q);
    }
    wire.send(false, std::move(o.s));
  }
  static bool read(Unpacker &r, Pose &o) {
    o.p.x = r.f32(4e4f), o.p.y = r.f32(5e3f), o.p.z = r.f32(4e4f);
    o.mode = std::min(r.u8(), (int)PM_ENTER);
    o.t = r.u32() / 1000.;
    o.yaw = r.i16(10000);
    o.flags = r.u16(), o.item = r.u8();
    if ((o.item & 15) >= WP_N) o.item = 0;
    const float ax = r.i8() / 100.f, ay = r.i8() / 100.f;
    o.aim = {ax, ay, r.i8() / 100.f};
    o.v = r.v16(100);
    const int bits = r.u8();
    o.board = bits & 1, o.car = bits & 2, o.inside = o.car && bits & 4;
    for (auto &j : o.sk.j) {
      vec3 d = r.v16(1000);
      if (const float l = len(d); l > 3.5f && !o.inside) d *= 3.5f / l;  // nobody has arms that long
      j = o.p + d;
    }
    if (o.board) o.boardP = o.p + r.v16(1000), o.boardQ = r.q16();
    if (o.car) {
      VehS &v = o.veh;
      const int k = r.u8();
      if (k >= VK_N) return false;
      o.carP.x = r.f32(4e4f), o.carP.y = r.f32(5e3f), o.carP.z = r.f32(4e4f);
      if (len(o.carP - o.p) > 200) return false;
      o.carQ = r.q16();
      o.carV = r.v16(100);
      const float cr = r.u8() / 255.f, cg = r.u8() / 255.f;
      v.col = {cr, cg, r.u8() / 255.f};
      v.steer = r.i8() / 100.f, v.lean = r.i16(5000);
      for (float &q : v.susp) q = r.u8() / 255.f;
      v.spinF = r.u16() / 65535.f * TAU, v.spinR = r.u16() / 65535.f * TAU;
      v.rpm = std::min(12000.f, (float)r.u16()), v.burn = r.u8() / 255.f, v.slide = r.u8() / 255.f, v.door = r.i8() / 100.f, v.thr = r.i8() / 100.f;
      v.gear = (int8_t)std::max(-1, std::min(12, r.i8())), v.engine = r.u8();
      const uint32_t all = (1u << VP_N) - 1;
      const uint32_t broken = r.u32();
      v.kind = (int16_t)younger(k, broken >> 24);  // an older game leaves this byte alone and sees the elder shape
      v.broken = broken & all, v.loose = r.u32() & all;
      v.lights = r.u16() & 1023;
      if (bits & 8)
        for (float &q : v.ex) q = r.f32(1e6f);
    }
    return !r.bad;
  }
  void near(const std::string &s) {
    if (!on()) return;
    Unpacker r(s.data() + 1, s.size() - 1);
    r.u32();
    while (!r.bad && r.p < r.e) {
      const int id = r.u16(), n = r.u16();
      if (r.bad || n > r.e - r.p) return;
      Unpacker one(r.p, n);
      r.p += n;
      const auto g = guest.find(id);
      Pose q;
      if (g == guest.end() || !read(one, q)) continue;
      Guest &o = g->second;
      if (!o.was.empty() && q.t < o.was.back().t - 5) o.was.clear(), o.off = 1e9;  // his clock has gone round, or his game is another one
      if (!o.was.empty() && q.t <= o.was.back().t) continue;
      const double off = clock - q.t;
      o.off = off < o.off || off > o.off + 3 ? off : o.off + (off - o.off) * .01;  // the quickest message tells how far apart the clocks are
      o.heard = clock;
      o.was.push_back(q);
      if (o.was.size() > 40) o.was.pop_front();
    }
  }
  // How he stands at this moment, between two pictures of his, or a little ahead of the last one.
  static bool at(const std::deque<Pose> &w, double t, Pose &o) {
    if (w.empty()) return false;
    size_t i = 0;
    while (i + 1 < w.size() && w[i + 1].t <= t) i++;
    o = w[i];
    if (t < o.t) return true;
    if (i + 1 == w.size()) {
      const float d = (float)std::min(.25, t - o.t);
      const vec3 m = o.inside ? o.carV * d : o.v * d;
      o.p += m, o.boardP += m;
      if (o.inside) o.carP += m;
      else if (lineOf(o) >= 0) o.carP += o.carV * d;  // on a bus
      for (auto &j : o.sk.j) j += m;
      return true;
    }
    const Pose &b = w[i + 1];
    const float k = (float)clampf((float)((t - o.t) / std::max(1e-3, b.t - o.t)), 0, 1);
    if (len(b.p - o.p) > 12) return true;  // carried off somewhere: no flight across town
    o.p = lerp(o.p, b.p, k), o.v = lerp(o.v, b.v, k), o.yaw = lerpAng(o.yaw, b.yaw, k), o.aim = lerp(o.aim, b.aim, k);
    for (int j = 0; j < J_N; j++) o.sk.j[j] = lerp(o.sk.j[j], b.sk.j[j], k);
    if (o.board && b.board) o.boardP = lerp(o.boardP, b.boardP, k), o.boardQ = qlerp(o.boardQ, b.boardQ, k);
    if (o.car && b.car && o.veh.kind == b.veh.kind && len(o.carP - b.carP) < 12) {
      o.carP = lerp(o.carP, b.carP, k), o.carV = lerp(o.carV, b.carV, k), o.carQ = qlerp(o.carQ, b.carQ, k);
      VehS &x = o.veh;
      const VehS &y = b.veh;
      x.steer = lerp(x.steer, y.steer, k), x.lean = lerp(x.lean, y.lean, k), x.rpm = lerp(x.rpm, y.rpm, k);
      x.spinF = lerpAng(x.spinF, y.spinF, k), x.spinR = lerpAng(x.spinR, y.spinR, k);
      for (int j = 0; j < 4; j++) x.susp[j] = lerp(x.susp[j], y.susp[j], k);
      const float aim = lerpAng(x.ex[0], y.ex[0], k), hose = lerpAng(x.ex[6], y.ex[6], k);
      for (int j = 0; j < 10; j++) x.ex[j] = lerp(x.ex[j], y.ex[j], k);
      if (armoured(x.kind) || x.kind == VK_PUMPER) x.ex[0] = aim;
      if (armoured(x.kind) || Player::highCab(x.kind)) x.door = lerp(x.door, y.door, k);
      if (x.kind == VK_PUMPER) x.ex[6] = hose, x.ex[8] = y.ex[8];
    }
    return true;
  }

  // ---- every tick, before the cars move: each guest's car stands where he has it, solid for everything that runs into it ----
  static int lineOf(const Pose &o) {  // which trip the bus of a passenger is on, -1: no such bus
    if (!o.car || o.inside || o.veh.kind != VK_BUS) return -1;
    const int r = (int)roundf(o.veh.col.x * 255), g = (int)roundf(o.veh.col.y * 255), b = (int)roundf(o.veh.col.z * 255);
    return (r & g & b & 0xf0) == 0xe0 && ((r | g | b) & 0xf0) == 0xe0 ? (r & 15) << 8 | (g & 15) << 4 | (b & 15) : -1;
  }
  // The same bus runs here too, a few metres on or behind: he sits in that one.
  static bool seated(Pose &o, int line) {
    for (auto &q : buses.run) {
      const Vehicle *c = q.on && q.to() && (q.to()->trip & 4095) == line ? Riding::car(q) : nullptr;
      if (!c || len(c->p - o.carP) > 150) continue;
      const quat t = qmul(c->q, qconj(o.carQ));
      for (auto &j : o.sk.j) j = c->p + qrot(t, j - o.carP);
      o.p = c->p + qrot(t, o.p - o.carP);
      return true;
    }
    return false;
  }
  void place() {
    if (!on()) return;
    clock = real();
    for (auto &q : guest) {
      Guest &g = q.second;
      while (g.was.size() > 2 && g.was[1].t < clock - g.off - LATE - .5) g.was.pop_front();
      g.here = !alone && clock - g.heard < 4 && at(g.was, clock - g.off - LATE, g.now) && len(g.now.p - hero.p) < 600;
      const Pose &o = g.now;
      const int line = g.here ? lineOf(o) : -1;
      bool car = g.here && o.car && len(o.carP - hero.p) < 450 && !(line >= 0 && seated(g.now, line));
      if (g.car >= 0 && (!cars.v[g.car].on || cars.v[g.car].gen != g.gen)) g.car = -1;
      if (g.car >= 0 && (!car || cars.v[g.car].kind != o.veh.kind)) drop(g);
      if (!car) continue;
      if (g.car < 0) {
        g.car = cars.spawn(o.veh.kind, o.carP, 0, VM_RAIL, o.veh.col);
        if (g.car < 0) continue;
        g.gen = cars.v[g.car].gen;
        if (line >= 0)
          for (auto &t : buses.active)
            if ((t.first & 4095) == line) gBusLook[g.gen].no = transit.way[transit.trip[t.first].way].no, gBusLook[g.gen].to = transit.way[transit.trip[t.first].way].to;
      }
      if (line >= 0) gBusLook[g.gen].seen = gTime;
      Vehicle &c = cars.v[g.car];
      c.mode = VM_RAIL, c.lane = -1, c.driver = DR_NONE;
      c.guest = c.mission = c.locked = true;
      c.p = o.carP, c.q = o.carQ, c.v = o.carV, c.w = {0, 0, 0};
      c.col = line >= 0 ? rgb(0xeef0f2) : o.veh.col, c.health = 1, c.fireT = 0, c.wrecked = false, c.boil = 0;
      c.engine = o.veh.engine, c.lights = o.veh.lights & ~VL_SIREN, c.siren = o.veh.lights & VL_SIREN;
      c.broken = o.veh.broken, c.loose = o.veh.loose;
      c.idle = 0;
    }
    rubbish();
  }
  // Into the picture of this tick: the cars as their drivers' games drew them.
  void write(Snap &s) {
    game_ = &s;
    if (!on()) return;
    for (auto &q : guest) {
      Guest &g = q.second;
      if (g.car < 0 || s.veh_[g.car].kind < 0) continue;
      VehS o = g.now.veh;
      const VehS &w = s.veh_[g.car];
      o.p = g.now.carP, o.q = g.now.carQ, o.gen = w.gen, o.dent = w.dent, o.driver = -1;
      if (lineOf(g.now) >= 0) o.col = w.col, o.driver = DR_CIVIL;
      s.veh_[g.car] = o;
    }
  }
  const Snap *game_ = nullptr;

  void step(float dt) {
    if (!on()) return;
    watch(dt);
  }

  // ---- wreckage ----
  static int houses(int id, bool &ok) {  // is there such a house in this city?
    ok = false;
    if (!gTown.on || id < 0) return 0;
    const int t = id / Wrecks::PER;
    if (t >= gTown.nx * gTown.nz) return 0;
    const size_t n = gTown.get(t % gTown.nx, t / gTown.nx).house.size();
    ok = (size_t)(id % Wrecks::PER) < n || Wrecks::piece(id);
    return id;
  }
  static void mend(int id) {
    bool ok;
    houses(id, ok);
    const bool down = ok && gWrecks.of(id).down;
    if (ok && gWrecks.mend(id)) W.changed(id, false, down);
  }
  void send(bool house, uint32_t ref, vec3 p, const std::string &body) {
    say(fmt("{\"t\":\"wreck\",\"kind\":\"%s\",\"key\":%u,\"x\":%.2f,\"z\":%.2f,\"body\":\"", house ? "house" : "car", ref, p.x, p.z) + Wire::pack64(body) + "\"}");
  }
  // Looks for what he has broken. A car counts once it has come to rest; a building at once.
  void watch(float dt) {
    static float t = 0;
    if ((t += dt) < .5f) return;
    const float gone = t;
    t = 0;
    for (int id : gWrecks.news) {
      const vec2 p = Wrecks::at(id);
      if (!estate.veiled({p.x, 0, p.y})) struck.insert(id);  // what he breaks near home stays between him and his neighbours, for good
    }
    gWrecks.news.clear();
    for (int i : gFell)
      if (const Prop &q = W.props[i]; q.broken && !estate.veiled(q.p) && felled.size() < 400) felled.push_back({q.kind, q.p});
    gFell.clear();
    if (!placed) return;  // the server takes it only from somebody it knows to be there: later
    if (!felled.empty()) {
      std::string all;
      for (int k = 0; k < 16 && !felled.empty(); k++, felled.pop_front()) {
        const auto &[kind, p] = felled.front();
        Packer o;
        o.u8(kind);
        const uint32_t key = ((uint32_t)(int)lrintf(p.x * 10) * 73856093u) ^ ((uint32_t)(int)lrintf(p.z * 10) * 19349663u) ^ (uint32_t)kind * 83492791u;
        all += fmt("%s[%u,%.2f,%.2f,\"", k ? "," : "", key, p.x, p.z) + Wire::pack64(o.s) + "\"]";
      }
      say("{\"t\":\"fell\",\"all\":[" + all + "]}");
    }
    int n = 0;
    while (!struck.empty() && n++ < 1) {  // the server takes 40 in ten seconds
      const int id = *struck.begin();
      struck.erase(struck.begin());
      const Wreck w = gWrecks.of(id);
      Packer o;
      o.u8(w.down), o.u8((int)std::min<size_t>(12, w.hole.size()));
      for (size_t i = 0; i < w.hole.size() && i < 12; i++) {
        const Hole &h = w.hole[i];
        o.u16((unsigned)h.wall), o.u32((uint32_t)h.seed), o.i16(h.x * 100), o.i16(h.y * 100), o.i16(h.w * 100), o.i16(h.h * 100);
      }
      const vec2 p = Wrecks::at(id);
      send(true, (uint32_t)id, {p.x, 0, p.y}, o.s);
    }
    for (auto &c : cars.v) {
      const bool ruin = c.on && !c.guest && c.id != hero.veh && c.driver == DR_NONE && c.s().cls == VC_CAR && c.wrecked;  // one that still drives may yet drive off
      auto &q = smashed[c.id];
      if (!ruin || q.first != c.gen || len(c.v) > .3f) {
        q = {c.gen, 0};
        continue;
      }
      if ((q.second += gone) < 1.5f || told.count(c.gen)) continue;
      told.insert(c.gen);
      if (c.id == last) last = -1;
      if (estate.veiled(c.p)) continue;
      Packer o;
      o.u8(elder(c.kind)), o.u8(c.wrecked), o.f32(c.p.y), o.q16(c.q);
      o.u8((int)(c.col.x * 255)), o.u8((int)(c.col.y * 255)), o.u8((int)(c.col.z * 255));
      o.u32(c.broken | youthOf(c.kind) << 24), o.u8((int)(c.health * 255)), o.u8((int)(c.burn * 255)), o.u8(c.dent >= 0);
      if (c.dent >= 0)
        for (auto &d : c.d) o.i8(d.x * 125), o.i8(d.y * 125), o.i8(d.z * 125);
      send(false, c.gen, c.p, o.s);
      left[c.gen] = {c.p, o.s};
    }
  }
  // A pole, fence or sign that another player knocked over, if its street is there by now.
  static void fell(Junk &j) {
    int hit = -1;
    W.near(j.p.x, j.p.z, .5f, [&](int, const Solid &s) {
      if (s.prop < 0) return false;
      const Prop &q = W.props[s.prop];
      return q.kind == j.prop && !q.broken && fabsf(q.p.x - j.p.x) < .03f && fabsf(q.p.z - j.p.z) < .03f && (hit = s.prop) >= 0;
    });
    if (hit < 0) return;
    const Prop &q = W.props[hit];
    if (j.fresh && len(q.p - hero.p) < 250) {
      const float a = (j.ref & 255) * TAU / 256;
      topple(hit, q.p + vec3{0, .5f, 0}, vec3{-cosf(a), 0, -sinf(a)}, 7, vec3{cosf(a), 0, sinf(a)} * 5.f, DR_NONE);
    } else
      W.breakProp(hit), W.props[hit].brokenAt = gTime - 60;  // long ago: its wires lie still
    j.fresh = false;
  }
  // Somebody else's: noted here, and put into the street once the player is near.
  void lie(const Js &w, bool now) {
    Junk &j = junk[w["id"].i(0, 1 << 30)];
    j.house = w["kind"].s == "house";
    const bool prop = w["kind"].s == "prop";
    j.ref = (uint32_t)std::max(0., std::min(4294967295., w["ref"].n));
    j.p = {clampf((float)w["x"].n, -4e4f, 4e4f), 0, clampf((float)w["z"].n, -4e4f, 4e4f)};
    j.body = Wire::open64(w["body"].s);
    j.fresh = clock - joinT > 5;
    j.gone = j.mine = false;
    if (prop) {
      Unpacker r(j.body.data(), j.body.size());
      j.prop = r.u8();
      if (r.bad || j.prop >= PR_COUNT || PROPS[j.prop].mass <= 0) return void(junk.erase(w["id"].i(0, 1 << 30)));
      j.fresh = now;
      fell(j);
      j.fresh = false;  // when its street comes in later, it lies there already
      return;
    }
    if (!j.house) return;
    bool ok;
    const int id = houses((int)std::min(j.ref, 0x7fffffffu), ok);
    Unpacker r(j.body.data(), j.body.size());
    Wreck k;
    k.down = r.u8();
    for (int i = 0, n = std::min(12, r.u8()); i < n && ok; i++) {
      Hole h;
      h.wall = r.u16(), h.seed = (int)r.u32(), h.x = r.i16(100), h.y = r.i16(100), h.w = r.i16(100), h.h = r.i16(100);
      if (!r.bad) k.hole.push_back(h);
    }
    if (!ok || r.bad) return;
    for (auto i = junk.begin(); i != junk.end();)  // an older ruin of it that still waits to be mended would mend this one
      i = &i->second != &j && i->second.house && i->second.gone && i->second.ref == j.ref ? junk.erase(i) : std::next(i);
    if (len(Wrecks::at(id) - vec2{j.p.x, j.p.z}) > 2 || !gWrecks.take(id, k)) return;  // the server has looked at the place, not at the number
    W.changed(id, k.down);
    if (const auto *q = Wrecks::piece(id)) {
      if (j.fresh && len(q->p - hero.p) < 250) fx.dust(q->p + vec3{0, 1, 0}, {0, .8f, 0}, 1.4f), noiseAt(SX_CRASH, q->p, .8f, .8f);
      return void(j.fresh = false);
    }
    const TownHouse &h = Wrecks::house(id);
    if (const vec3 p{h.p[0].x, h.base + 1, h.p[0].y}; j.fresh && len(p - hero.p) < 250) {
      for (auto &q : h.p) fx.dust({q.x, h.base + 1, q.y}, {0, .8f, 0}, k.down ? 2.4f : 1.2f);
      noiseAt(k.down ? SX_BOOM : SX_CRASH, p, .9f, .62f);
    }
    j.fresh = false;
  }
  static bool seen(vec3 p) {
    const vec3 d = p - hero.p;
    return dot(flat(d), yawDir(hero.mode == PM_BOARD ? cam.yaw : mcam.yaw)) > -4;
  }
  void rubbish() {
    int out = 0;
    for (auto &q : junk) out += q.second.car >= 0;
    const bool lay = (layT += DT) > 1;  // now and then: a street may have come in
    if (lay) layT = 0;
    for (auto i = junk.begin(); i != junk.end();) {
      Junk &j = i->second;
      if (j.prop >= 0) {
        if (lay && !j.gone && len(flat(j.p - hero.p)) < 700) fell(j);
        i = j.gone ? junk.erase(i) : std::next(i);
        continue;
      }
      if (j.house) {
        if (j.gone) {  // put up again once nobody is about to be inside it
          bool ok;
          const int id = houses((int)std::min(j.ref, 0x7fffffffu), ok);
          const vec2 p = ok ? Wrecks::at(id) : vec2{1e9f, 0};
          if (const float d = len(p - vec2{hero.p.x, hero.p.z}); ok && (d < 45 || (d < 160 && seen({p.x, 0, p.y})) || (gWrecks.of(id).down && !W.ready(id)))) {
            ++i;
            continue;
          }
          mend(id);
          i = junk.erase(i);
          continue;
        }
        ++i;
        continue;
      }
      if (j.car < 0 && j.mine && !j.gone)  // his own still lies where it fell
        for (auto &c : cars.v)
          if (c.on && !c.guest && c.gen == j.ref) j.car = c.id, j.gen = c.gen, c.mission = true;
      if (j.car >= 0 && (!cars.v[j.car].on || cars.v[j.car].gen != j.gen)) j.car = -1, out--;
      const vec3 p = j.car >= 0 ? cars.v[j.car].p : j.p;
      const float d = len(flat(p - hero.p));
      if (j.car >= 0 && !j.gone && d > (out > 60 ? 90 : 260)) cars.remove(j.car), j.car = -1, out--;
      if (j.gone) {
        if (j.car >= 0 && j.car != hero.veh && d < 90 && seen(p) && j.sink < 1.6f) {  // before his eyes: it settles into the ground
          j.sink += DT * .4f;
          Vehicle &c = cars.v[j.car];
          c.mode = VM_PARKED, c.v = c.w = {0, 0, 0}, c.p.y -= DT * .4f;
          ++i;
          continue;
        }
        if (j.car == hero.veh && j.car >= 0) {
          ++i;
          continue;
        }
        if (j.car >= 0) cars.remove(j.car);
        i = junk.erase(i);
        continue;
      }
      if (j.car < 0 && !j.body.empty() && d < 200 && out < 14) out += raise(j);
      ++i;
    }
  }
  bool raise(Junk &j) {
    Unpacker r(j.body.data(), j.body.size());
    int kind = r.u8();
    const int burnt = r.u8();
    const float y = r.f32(5e3f);
    const quat q = r.q16();
    const float cr = r.u8() / 255.f, cg = r.u8() / 255.f;
    const vec3 col{cr, cg, r.u8() / 255.f};
    const uint32_t raw = r.u32(), broken = raw & ((1u << VP_N) - 1);
    kind = younger(kind, raw >> 24);
    const float health = r.u8() / 255.f, burn = r.u8() / 255.f;
    const bool bent = r.u8();
    vec3 d[LN];
    if (bent)
      for (auto &v : d) {
        const float a = r.i8() / 125.f, b = r.i8() / 125.f;
        v = {a, b, r.i8() / 125.f};
      }
    if (r.bad || kind >= VK_N || VEH[kind].cls != VC_CAR) return j.body.clear(), false;
    const vec3 p{j.p.x, y, j.p.z};
    if (len(p - hero.p) < VEH[kind].half.x + 1.5f || cars.nearest(p + vec3{0, .7f, 0}, .5f) >= 0) return false;  // somebody stands there: later
    const int i = cars.spawn(kind, p, 0, VM_PARKED, col);
    if (i < 0) return false;
    Vehicle &c = cars.v[i];
    c.q = q, c.broken = broken, c.health = burnt ? 0 : std::max(.05f, health), c.burn = burn, c.wrecked = burnt;
    c.guest = c.mission = c.locked = true;
    if (bent) {
      for (int k = 0; k < LN; k++) c.d[k] = c.set[k] = d[k];
      c.dent = gDents.put(c.d), c.dentAt = gDents.puts;
    }
    j.car = i, j.gen = c.gen;
    static double bang = 0;
    if (j.fresh && burnt && len(p - hero.p) < 260 && clock - bang > 1.5) bang = clock, fx.explode(p + vec3{0, 1, 0}, 1), noiseAt(SX_BOOM, p, 1.1f, 1);
    j.fresh = false;
    return true;
  }

  // ---- how it looks ----
  void draw(MB &b, const Snap &s, const View &v) {
    if (!on()) return;
    const vec3 f = norm(v.at - v.eye);
    for (auto &q : guest) {
      const Guest &g = q.second;
      if (!g.here) continue;
      const Pose &o = g.now;
      const vec3 d = o.p - v.eye;
      const float L = len(d);
      if (L > 260 || (L > 6 && dot(d, f) < -3 && !(gBehind && L < 90)) || o.flags & SNF_HIDE) continue;
      if (o.board) R.inst(&life.boardMesh, mTrans(o.boardP) * mQuat(o.boardQ));
      if (o.inside && hiddenDriver(o.veh)) continue;
      const FaceNow before = gFace;
      const int fold = !o.item && L < 25 ? HandsetWorld::held(o.sk,o.mode == PM_CAR) : -1;
      Player::itemGrip(o.item,fold >= 0 ? 1.f : 0.f,o.mode == PM_CAR);
      if (o.board && o.mode != PM_BOARD && L < 25) Player::boardGrip(b,o.sk,o.boardP,o.boardQ,g.look.bag == 1);
      if (o.flags & SNF_TRAY) MallTray::hands(o.sk, o.yaw);
      drawPerson(b, L < 25 ? Player::support(o.sk,o.item,o.aim) : o.sk, g.plain ? wintered(g.look, g.shorn) : g.look, lodFor(L));
      gFace = before;
      if (!o.inside && L < 90) player.drawItem(o.sk, o.item, o.aim);
      if (L < 25 && (o.flags & SNF_TRAY)) MallTray::draw(b, o.sk, o.yaw, o.flags);
      else if (L < 25 && (o.flags & SNF_EMBER)) Fx::Tip(o.sk).draw(b);
      else if (fold >= 0) HandsetWorld::draw(b,o.sk,1,(float)fold);
      if (o.inside && VEH[o.veh.kind].cls != VC_CAR && o.veh.kind != VK_BMX) drawHelmet(o.sk, o.veh.col, L > 14);
    }
  }
  void tags(const View &v) const {  // names over heads, and what they just said
    if (!on()) return;
    const vec3 f = norm(v.at - v.eye), rt = norm(cross(f, vec3{0, 1, 0})), up = cross(rt, f);
    const float k = ink.H * .5f / tanf(v.fov * .5f);
    for (auto &q : guest) {
      const Guest &g = q.second;
      if (!g.here) continue;
      const vec3 top = g.now.inside ? g.now.carP + vec3{0, VEH[g.now.veh.kind].half.y + VEH[g.now.veh.kind].cy + .5f, 0} : g.now.sk.j[J_HEAD] + vec3{0, .42f, 0}, d = top - v.eye;
      const float z = dot(d, f), a = smooth(140, 90, z);
      if (z < .8f || a <= 0) continue;
      float x = ink.W * .5f + dot(d, rt) / z * k, y = ink.H * .5f - dot(d, up) / z * k, size = clampf(260 / z, 13, 21);
      if (gSheet.on && !gSheet.at(top, ink.W, ink.H, x, y)) continue;
      if (x < -200 || x > ink.W + 200 || y < 0 || y > ink.H) continue;
      ink.text(FN_BODY, size, x, y, Ink::C(0xbfeaff, a), g.name, 0, Hud::ol(2));
      if (g.sayT > 7 || z > 60) continue;
      const auto l = ink.fold(FN_BODY, 17, g.says, 320);
      for (size_t i = 0; i < l.size(); i++) ink.text(FN_BODY, 17, x, y - 22 - 20 * (float)(l.size() - 1 - i), Ink::C(Ink::PAPER, a), l[i], 0, Hud::ol(2));
    }
  }
  void talk() const {  // the last lines, over the map in the corner
    if (!on()) return;
    float y = ink.H - 250 - hud.gps;
    if (typing && to.empty()) {
      const std::string s = "Say: " + typed + (fmod(clock, 1) < .5 ? "_" : "");
      const float w = std::max(320.f, ink.width(FN_BODY, 18, s) + 28);
      ink.plate(20, y - 16, w, 32, .8f, 6);
      ink.text(FN_BODY, 18, 34, y, Ink::C(Ink::CAB), s);
      y -= 34;
    }
    int n = 0;
    for (auto l = chat.rbegin(); l != chat.rend() && n < 6; ++l) {
      const float a = typing ? 1 : smooth(12, 10, l->t);
      if (a <= 0) break;
      const std::string s = l->who.empty() ? l->text : l->who + ": " + l->text;
      const auto w = ink.fold(FN_BODY, 17, s, 430);
      for (size_t i = w.size(); i-- > 0 && n < 6; n++, y -= 22) ink.text(FN_BODY, 17, 28, y, Ink::C(l->who.empty() ? Ink::DUST : Ink::PAPER, a), w[i], -1, Hud::ol(2));
    }
  }

  // ---- typing. Keys come as places on the keyboard; the letters are those printed there, the rest as on an American one ----
  bool key(int k, bool down, char (*label)(int)) {  // true: the game does not get this key
    if (k == 128) shift = down;
    if (!typing) return false;
    if (!down) return false;  // what was held before goes up as ever
    if (k == 53) typing = false;
    else if (k == 36 || k == 76) {
      while (!typed.empty() && typed.back() == ' ') typed.pop_back();
      const bool more = !to.empty() && !typed.empty();  // one text after the other, until there is none
      if (!typed.empty()) say((to.empty() ? "{\"t\":\"say\"" : "{\"t\":\"text\",\"ref\":\"" + to + "\"") + ",\"text\":" + Js::quote(typed) + "}");
      typing = more, typed.clear();
    } else if (k == 51) {
      if (!typed.empty()) typed.pop_back();
    } else if (typed.size() < 160) {
      static const short at[26] = {0, 11, 8, 2, 14, 3, 5, 4, 34, 38, 40, 37, 46, 45, 31, 35, 12, 15, 1, 17, 32, 9, 13, 7, 16, 6};
      static const char other[][3] = {{18, '1', '!'}, {19, '2', '@'}, {20, '3', '#'}, {21, '4', '$'}, {23, '5', '%'}, {22, '6', '^'}, {26, '7', '&'}, {28, '8', '*'}, {25, '9', '('}, {29, '0', ')'}, {27, '-', '_'},
                                      {24, '=', '+'}, {33, '[', '{'}, {30, ']', '}'}, {41, ';', ':'}, {39, '\'', '"'}, {42, '\\', '|'}, {43, ',', '<'}, {47, '.', '>'}, {44, '/', '?'}, {50, '`', '~'}, {49, ' ', ' '}};
      char c = 0;
      for (int i = 0; i < 26; i++)
        if (at[i] == k) c = label && label(i) ? label(i) : (char)('A' + i), c = shift ? (char)toupper((unsigned char)c) : (char)tolower((unsigned char)c);
      for (auto &o : other)
        if (o[0] == k) c = o[shift ? 2 : 1];
      if (c && !(c == ' ' && typed.empty())) typed += c;
    }
    return true;
  }
  void type(const std::string &ref = "") { typing = true, typed.clear(), to = ref; }
};
static Net net;

static bool guestSeated(vec3 seat) {
  if (!net.on()) return false;
  for (auto &q : net.guest) {
    const auto &g = q.second;
    if (g.here && g.now.mode == PM_FOOT && len(g.now.sk.j[J_PELVIS] - seat) < .36f) return true;
  }
  return false;
}
