// ============================================================================
//  22. SAVED PROGRESS
//      What a player would hate to lose, in a small text file a person can
//      read, one for each game. The text is put together between two
//      pictures, which takes microseconds, and a thread of its own takes it
//      to the disk: first under another name, then moved into place, so that
//      there is always a whole one. Whatever a file says, every number is brought back into its
//      range on the way in, and what makes no sense is left out.
// ============================================================================

struct SaveData {
  Stamps::Book book;
  uint64_t jobs = 0, guns = 1, tapes = 0, jumps = 0, races = 0, spots = 0, list = 0, known = 0;
  long cash = 40, earned = 0, score = 0, combo = 0;  // sets of small numbers, a bit for each. list: what Lorraine still wants; known: lessons he needs no more
  int weapon = 0, ammo[WP_N] = {}, pick = 0, bought = 0, outfit = 0, hair = 0, prayed = 0, deeds = 0, stolen = 0, crashes = 0, wrecks = 0, cruisers = 0, armour = 0, birds = 0, army = 0, busts = 0, wipes = 0, told[Hud::L_N] = {}, coach[3] = {};
  int shiftDay = 0, shifts = 0;  // see work.h
  int moved = 0;  // how often he has moved, the first time is free
  long veil[2] = {};  // see Homes::ring()
  float gigStars = Gigs::FIRST;  // the phone's work, see gigs.h
  int busCoin = 0;          // fifty cents he has over from his last fare, see riding.h
  int sport[Sports::KEEP] = {};  // see sports.h
  int cabinet[2] = {};  // High Score, Masonville
  int gigRides = 0, gigDrops = 0;
  long gigPaid = 0;
  int trades[Trades::KINDS] = {};  // jobs done and how well, see trades.h
  float tradeCare[Trades::KINDS] = {1, 1, 1, 1, 1};
  long tradePaid = 0;
  long bank[2] = {}, bankNew[2] = {}, bankEver = 0;  // see bank.h
  int bankOwn = 0, bankReal = 0, bankLuck = 0, bankWeek[Bank::WEEK] = {}, bankDays = 0;
  float bankRest = 0;
  float oval = 0;  // best lap at the speedway, see racing.h
  int ovalDay = 0, ovalRuns = 0, ovalWins = 0, ovalTop = 0, ovalEight = 0;
  bool settled = false;  // has been asked where he wants to live
  std::string title;     // what he calls this game himself
  std::string city;      // of a game online: the server has one for each account, whatever the city
  double born = 0, played = 0, shiftLast = 0;  // when it was begun, last written, and when he last worked among others: seconds since 1970
  int kinds = VK_N;  // how many there were when it was written
  Person person;
  std::vector<std::pair<int, unsigned>> rides;
  std::vector<std::string> tales;  // see Stories::save()
  std::vector<Custom> dress;  // of each ride, see custom.h
  std::vector<std::string>
      skated, homes;  // homes: front doors of what he owns or rents, where he lives last, see homes.h. rides: kind and colour of what is his; skated: rails and ledges that have counted as new; coach: how far the first steps on the board are
  float armor = 0, karma = 0, hour = 17.1f, lap = 0, air = 0, top = 0, pin[2] = {};
  double secs = 0, way[4] = {};
  uint64_t owned = Gear::FIRST, worn = Gear::FIRST, with = Gear::OLD, cards = 0;  // see gear.h, cards.h
  uint64_t armHome = 0;
  int shotsHome[WP_N] = {};
  int sip = 0;  // see things_page.h
  std::string loot;               // what is not his and in his bag, places that lie bare, see burgle.h
  std::vector<std::string> bare;
  int nights = 0, watch = -1;
  int fairDay = -1, fairWon = 0;  // see fair.h
  bool food = false, gone = false, asked = false, pinned = false, edge = false;  // edge: has read how far the city goes; gone: the Vesper at the barricade has been taken; asked: Murray has rung about his cars
  int day = 0;
  bool begun() const { return jobs || secs >= 1; }
  // Every line of the file: written, read and compared through this one list, what matters most first.
  template <class V>
  void each(V &v) {
    v.name("title", title);
    v.name("city", city);
    v.num("played", played, 0, 1e11);
    v.num("born", born, 0, 1e11);
    v.set("jobs", jobs, DEF_N);
    v.num("cash", cash, 0, 999999999);
    v.row("bank", bank, 2, 0, Bank::MOST);
    v.row("bank_new", bankNew, 2, -2. * Bank::MOST, 2. * Bank::MOST);
    v.num("bank_ever", bankEver, -2. * Bank::MOST, 2. * Bank::MOST);
    v.num("bank_date", bankOwn, 0, 99999);
    v.num("bank_real_date", bankReal, 0, 99999);
    v.num("bank_rest", bankRest, 0, Bank::PLAY * Bank::WEEK);
    v.num("bank_luck", bankLuck, 0, 2147483647);
    v.row("bank_week", bankWeek, Bank::WEEK, Bank::LOW, Bank::HIGH);
    v.num("bank_days", bankDays, 0, 99999);
    v.num("seconds", secs, 0, 1e9);
    v.num("kinds", kinds, 0, 99);
    v.cars("rides", rides);      // the new kinds as their elders, so that an older game keeps the car
    v.shapes("shapes", rides);  // and what they really are
    v.kits("custom", dress);
    v.num("ride", pick, 0, 31);
    v.num("murray", bought, 0, STOCK_N);
    v.num("outfit", outfit, 0, 9999);
    v.num("hair", hair, 0, 9999);
    v.row("person", person.v, Person::N, 0, 99);
    v.num("karma", karma, -100, 100);
    v.num("prayed", prayed, 0, 99999);
    v.num("deeds", deeds, 0, 9999999);
    v.num("shift_day", shiftDay, 0, 99999);
    v.num("shifts", shifts, 0, 9);
    v.num("shift_last", shiftLast, 0, 1e11);
    v.num("food", food, 0, 1);
    v.set("gear", owned, Gear::MOST);
    v.set("gear_worn", worn, Gear::MOST);
    v.set("gear_with", with, Gear::MOST);
    v.set("arms_home", armHome, WP_N);
    v.row("ammo_home", shotsHome, WP_N, 0, 999);
    v.set("cards", cards, Cards::N);
    v.num("thermos", sip, 0, 99999);
    v.name("loot", loot);
    v.names("bare", bare);
    v.num("break_ins", nights, 0, 99999);
    v.num("night_watch", watch, -1, 99999);
    v.num("fair_day", fairDay, -1, 99999);
    v.num("fair_won", fairWon, 0, 7);
    v.num("gig_rating", gigStars, 1, 5);
    v.num("bus_coin", busCoin, 0, 1);
    v.row("sport", sport, Sports::KEEP, 0, 99999);
    v.row("cabinet", cabinet, 2, 0, 9999999);
    v.num("gig_rides", gigRides, 0, 9999999);
    v.num("gig_deliveries", gigDrops, 0, 9999999);
    v.num("gig_earned", gigPaid, 0, 999999999);
    v.row("trades", trades, Trades::KINDS, 0, 9999999);
    v.row("trades_care", tradeCare, Trades::KINDS, 0, 1);
    v.num("trades_earned", tradePaid, 0, 999999999);
    v.num("vesper_gone", gone, 0, 1);
    v.num("murray_rang", asked, 0, 1);
    v.set("guns", guns, WP_N);
    v.row("ammo", ammo, WP_N, 0, 999);
    v.num("weapon", weapon, 0, WP_N - 1);
    v.num("armor", armor, 0, 1);
    v.set("tapes", tapes, TAPE_N);
    v.set("jumps", jumps, JUMP_N);
    v.set("races", races, RACE_N);
    v.set("spots", spots, SPOT_MAX);
    v.num("lap", lap, 0, 3600);
    v.num("speedway_lap", oval, 0, 3600);
    v.num("speedway_day", ovalDay, 0, 99999);
    v.num("speedway_starts", ovalRuns, 0, 9999999);
    v.num("speedway_wins", ovalWins, 0, 9999999);
    v.num("speedway_top", ovalTop, 0, 99);
    v.num("speedway_eight", ovalEight, 0, 2);
    v.set("wanted", list, VK_N);
    v.num("hour", hour, 0, 23.999);
    v.num("score", score, 0, 1e12);
    v.num("combo", combo, 0, 1e12);
    v.num("earned", earned, 0, 1e12);
    v.row("meters", way, 4, 0, 1e10);
    v.num("air", air, 0, 999);
    v.num("top", top, 0, 999);
    v.num("stolen", stolen, 0, 9999999);
    v.num("crashes", crashes, 0, 9999999);
    v.num("wrecks", wrecks, 0, 9999999);
    v.num("wrecks_police", cruisers, 0, 9999999);
    v.num("wrecks_armour", armour, 0, 9999999);
    v.num("wrecks_helicopters", birds, 0, 9999999);
    v.num("armies", army, 0, 9999999);
    v.num("busted", busts, 0, 9999999);
    v.num("wiped_out", wipes, 0, 9999999);
    v.names("skated", skated);
    v.names("story", tales, 900);
    v.names("home", homes);
    v.num("moved", moved, 0, 9999);
    v.num("settled", settled, 0, 1);
    v.row("veil", veil, 2, 0, 4294967295.);
    v.set("lessons", known, Hud::L_N);
    v.row("told", told, Hud::L_N, 0, 9);
    v.row("coach", coach, 3, 0, 99);
    v.num("pinned", pinned, 0, 1);
    v.num("edge", edge, 0, 1);
    v.row("pin", pin, 2, -30000, 30000);
    v.num("day", day, 0, 99999);
    v.row("stamps", book.day, Stamps::N, -1, 99999);
    v.num("tarts_eaten", book.eaten, 0, Stamps::N);
    v.num("book", book.kept, 0, 1);
    v.num("poles", book.poles, 0, 99999999);
    v.num("fish", book.fish, 0, 99999999);
    v.num("earlier_fish", book.moreFish, 0, 1);
    v.num("awake", book.nights, 0, 9999999);
    v.num("cycled", book.cycled, 0, 1e11);
    v.num("swum", book.swum, 0, 1e11);
    v.num("bus_metres", book.bus, 0, 1e11);
    v.num("red_seconds", book.lights, 0, 1e9);
    v.num("off_foot", book.offFoot, 0, 1e10);
    v.num("highest", book.highest, 0, 1e5);
    v.num("longest", book.longest, 0, 1e5);
    v.row("driving_seconds", book.driving, VK_N, 0, 1e10);
    v.row("dial_seconds", book.dial, 96, 0, 1e10);
    v.name("streets", book.streets, 16384);
  }
  // What fits by itself but not together.
  void mend() {
    person.mend();
    dress.resize(rides.size());
    guns |= 1;
    for (int i = 0; i < WP_N; i++)
      if (!(guns >> i & 1)) ammo[i] = 0;
    if (!(guns >> weapon & 1)) weapon = WP_FISTS;
    if (pick >= (int)rides.size()) pick = 0;
  }
};
// How he likes it, whichever game he plays. Saves of version 0.1 have the same lines among their own.
struct Options {
  bool music = true, shake = true, invert = false, mute = false, arcade = false, stick = false, updates = true, turns = true;
  int sharp = 0;
  long hide = Chart::OFF0, quiet = 0;  // what the map does not show, see Chart::off
  int gain = 2, sky = 0, view[2] = {};  // mute: car radios stay off; view: the cameras
  bool wide = false, unsigned_ = false, uncued = false;  // clips: wide ones, without the name in the corner, without the hint that one is worth it
  int clip = 15;         // how many seconds of them
  int vol[3] = {10, 10, 10};  // see Mixer::vol
  bool seen = false;  // others see him near his home
  bool full = false;  // the whole screen
  template <class V>
  void each(V &v) {
    v.num("music", music, 0, 1);
    v.num("shake", shake, 0, 1);
    v.num("invert", invert, 0, 1);
    v.num("mouse", gain, 0, 4);
    v.num("weather", sky, 0, 3);
    v.num("radio_off", mute, 0, 1);
    v.num("arcade", arcade, 0, 1);
    v.num("stick", stick, 0, 1);
    v.num("sharp", sharp, 0, 2);
    v.num("full_screen", full, 0, 1);
    v.num("map_off", hide, 0, 2147483647);
    v.num("map_quiet", quiet, 0, 2147483647);
    v.num("updates", updates, 0, 1);
    v.num("turns", turns, 0, 1);
    v.num("seen_home", seen, 0, 1);
    v.num("clip_wide", wide, 0, 1);
    v.num("clip_unsigned", unsigned_, 0, 1);
    v.num("clip_uncued", uncued, 0, 1);
    v.num("clip_seconds", clip, 10, 25);
    v.row("camera", view, 2, 0, 3);
    v.row("volume", vol, 3, 0, 10);
  }
};
// Of the game online: whose it is, and the ids of every save of it that the server may have, the newest last. See Net::choose().
struct Tag {
  std::string account;
  std::vector<std::string> ids;
  template <class V>
  void each(V &v) {
    v.name("account", account);
    v.names("server", ids);
  }
};
static_assert(TAPE_N <= 64 && JUMP_N <= 64, "a set has 64 places");

struct SaveOut {
  std::string s;
  void put(const char *k, const std::string &v) {
    s += k;
    s += v;
    s += '\n';
  }
  static std::string say(double v) { return fmt(v == floor(v) && fabs(v) < 1e15 ? "%.0f" : "%.7g", v); }
  static std::string say(float v) { return fmt("%.6g", v); }
  static std::string say(long v) { return std::to_string(v); }
  static std::string say(int v) { return std::to_string(v); }
  static std::string say(bool v) { return v ? "1" : "0"; }
  void set(const char *k, uint64_t &v, int n) {
    std::string o;
    for (int i = 0; i < n; i++)
      if (v >> i & 1) o += " " + std::to_string(i);
    put(k, o);
  }
  template <class T>
  void num(const char *k, T &v, double, double) {
    put(k, " " + say(v));
  }
  template <class T>
  void row(const char *k, T *v, int n, double, double) {
    std::string o;
    for (int i = 0; i < n; i++) o += " " + say(v[i]);
    put(k, o);
  }
  void cars(const char *k, std::vector<std::pair<int, unsigned>> &v) {
    std::string o;
    for (auto &q : v) o += fmt(" %d 0x%06x", elder(q.first), q.second);
    put(k, o);
  }
  void shapes(const char *k, std::vector<std::pair<int, unsigned>> &v) {
    std::string o;
    bool any = false;
    for (auto &q : v) o += fmt(" %u", youthOf(q.first)), any |= newer(q.first);
    if (any) put(k, o);
  }
  void kits(const char *k, std::vector<Custom> &v) {  // a line for each: its place among the rides, then the numbers
    for (size_t i = 0; i < v.size(); i++)
      if (v[i].any()) put(k, fmt(" %d ", (int)i) + v[i].hex());
  }
  void names(const char *k, std::vector<std::string> &v, size_t = 0) {
    for (auto &q : v) put(k, " " + q);
  }
  void name(const char *k, std::string &v, size_t = 80) {
    if (!v.empty()) put(k, " " + v);
  }
};
// One line of the file. Only the field with its name looks at it.
struct SaveIn {
  std::string key;
  const char *p;
  bool hit = false;
  bool mine(const char *k) { return key == k && (hit = true); }
  bool next(double &v) {
    char *e;
    v = strtod(p, &e);
    if (e == p || (*e && !isspace((unsigned char)*e)) || !(fabs(v) < 1e300)) return false;
    p = e;
    return true;
  }
  void set(const char *k, uint64_t &v, int n) {
    if (!mine(k)) return;
    v = 0;
    for (double q; next(q);)
      if (q >= 0 && q < n && q == floor(q)) v |= 1ull << (int)q;
  }
  template <class T>
  void num(const char *k, T &v, double lo, double hi) {
    double q;
    if (mine(k) && next(q)) v = (T)std::max(lo, std::min(hi, q));
  }
  template <class T>
  void row(const char *k, T *v, int n, double lo, double hi) {
    if (!mine(k)) return;
    double q;
    for (int i = 0; i < n && next(q); i++) v[i] = (T)std::max(lo, std::min(hi, q));
  }
  void cars(const char *k, std::vector<std::pair<int, unsigned>> &v) {
    if (!mine(k)) return;
    v.clear();
    for (double a, b; v.size() < 32 && next(a) && next(b);)
      if (a >= 0 && a < VK_N && b >= 0 && b <= 0xffffff) v.push_back({(int)a, (unsigned)b});
  }
  void shapes(const char *k, std::vector<std::pair<int, unsigned>> &v) {
    if (!mine(k)) return;
    double a;
    for (auto &q : v)
      if (next(a)) q.first = younger(q.first, a > 0 && a < 99 ? (uint32_t)a : 0);
  }
  void kits(const char *k, std::vector<Custom> &v) {
    if (!mine(k)) return;
    int i = -1, n = 0;
    if (sscanf(p, " %d %n", &i, &n) != 1 || i < 0 || i >= 32) return;
    if (v.size() <= (size_t)i) v.resize((size_t)i + 1);
    v[(size_t)i] = Custom::unhex(p + n);
  }
  void names(const char *k, std::vector<std::string> &v, size_t long_ = 48) {
    if (!mine(k)) return;
    std::string o;
    while (*p && (*p <= 32 || *p == 127)) p++;
    for (; *p && o.size() < long_; p++)
      if (*p >= 32 && *p < 127) o += *p;
    if (!o.empty() && v.size() < 200 && std::find(v.begin(), v.end(), o) == v.end()) v.push_back(o);
  }
  void name(const char *k, std::string &v, size_t limit = 80) {  // letters above 127 as well
    if (!mine(k)) return;
    v = p;
    v.erase(0, std::min(v.size(), v.find_first_not_of(" \t")));
    v.erase(std::remove_if(v.begin(), v.end(), [](char c) { return (unsigned char)c < 32 || c == 127; }), v.end());
    if (v.size() > limit) v.resize(limit);
  }
};

// The folder of a city:
//   game1.txt .. game5.txt   the games he plays alone, one a place
//   online.*.txt             the game online, one for each account that has been here. The server has it as well: this is the copy that may be ahead of it.
//   options.txt              the same for all of them
//   kept/                    what has been deleted, replaced, or gave way to something newer
//   save.txt                 the one save of version 0.1. It has become game1.txt, and stays as it was
struct Saves {
  static const int VERSION = 1, PLACES = 5;
  struct Place {
    bool has = false, bad = false;  // bad: there is a file that cannot be read or moved away. Nothing is written over it
    SaveData d;
  } place[PLACES];
  int slot = 0;       // where the game alone belongs that runs or ran last
  bool away = false;  // the game online is loaded in place of it
  Tag tag;            // of that one
  bool off = true, on = false, ours = false, lost = false, told = false, loud = false;
  std::string dir, last, lastIdle, lastOpt;
  SaveData held;
  float hour = -1, t = 0, due = -1, markT = 9;
  std::array<long, 16> seen{};  // off: nothing is read or written, as in every test that does not ask for it. on: a game is running. held: that one as it was last written.
                                // ours: its place holds nothing else. lost: the last try to write has failed
  std::thread pen;
  std::atomic<bool> busy{false};
  std::atomic<int> result{0};
  int writes = 0;
  ~Saves() {
    if (pen.joinable()) pen.join();
  }  // result: 1 written, 2 not

#ifdef _WIN32
  static constexpr const char *SAVE_DIR = "/AppData/Local/Forest City";
#elif defined(__linux__)
  static constexpr const char *SAVE_DIR = "/.local/share/gridlock-02";
#else
  static constexpr const char *SAVE_DIR = "/Library/Application Support/GRIDLOCK 02";
#endif
  static constexpr const char *OPTIONS = "options.txt", *MOVED = "games.txt";
  static std::string name(int i) { return fmt("game%d.txt", i + 1); }
  static std::string online(const std::string &account) { return "online." + (account.empty() ? "game" : account) + ".txt"; }  // a file for each, so that what one could not send yet waits for him
  static std::string city() { return gTown.on ? gTown.file : "new-york"; }
  std::string file() const { return away ? online(tag.account) : name(slot); }
  static std::string folder() {
    const char *h = getenv("HOME");
#ifdef _WIN32
    return h ? std::string(h) + SAVE_DIR + (gTown.on ? "/" + gTown.file : "") : "";
#endif
    if (!h || *h != '/') {
      const passwd *w = getpwuid(getuid());
      h = w ? w->pw_dir : nullptr;
    }
    return h && *h == '/' ? std::string(h) + SAVE_DIR + (gTown.on ? "/" + gTown.file : "") : "";
  }
  static std::string text(SaveData d, Tag t = Tag()) {
    SaveOut o;
    o.s = fmt("GRIDLOCK 02 SAVE %d\n# Written by the game while it runs. Lines it does not know are skipped; without this file it starts from the beginning.\n",
              VERSION);
    t.each(o);
    d.each(o);
    return o.s + "end\n";
  }
  static std::string text(Options q) {
    SaveOut o;
    o.s = "# How you like it, for all your games. Written by the game.\n";
    q.each(o);
    return o.s + "end\n";
  }
  // How many lines said something to d.
  template <class T>
  static int lines(const std::string &s, T &d) {
    int known = 0;
    bool end = false;
    for (size_t i = s.compare(0, 3, "\xef\xbb\xbf") ? 0 : 3; i < s.size() && !end;) {
      const size_t e = s.find_first_of("\r\n", i);
      const bool cut = e == std::string::npos;
      const std::string l = s.substr(i, cut ? e : e - i);
      i = cut ? s.size() : e + 1;
      const size_t a = l.find_first_not_of(" \t");
      if (a == std::string::npos || l[a] == '#') continue;
      const size_t b = std::min(l.size(), l.find_first_of(" \t", a));
      SaveIn in{l.substr(a, b - a), l.c_str() + b};
      if (in.key == "end")
        end = true;
      else if (!cut) {
        d.each(in);
        known += in.hit;
      }
    }  // a last line without an end may be half a number
    return known;
  }
  // False when this is no save at all.
  static bool parse(const std::string &s, SaveData &d) {
    d.kinds = 0;
    const int known = lines(s, d);
    if (d.kinds < VK_LAV + 1) {  // from before there was a tank, or before anything flew: the four on two wheels have moved up
      const int was = (d.kinds ? d.kinds : 15) - 4, by = VK_SPORTBIKE - was;
      for (auto &q : d.rides) q.first += q.first >= was ? by : 0;
      const uint64_t low = (1ull << was) - 1;
      d.list = (d.list & low) | (d.list & ~low) << by;
    }
    d.kinds = VK_N;
    d.mend();
    return known >= 3;
  }
  static bool write(const std::string &dir, const std::string &name, const std::string &s, int mode = 0644) {
    if (dir.empty()) return false;
    for (size_t i = 1; i <= dir.size(); i++)
      if (i == dir.size() || dir[i] == '/') mkdir(dir.substr(0, i).c_str(), 0755);
    const std::string to = dir + "/" + name, tmp = to + "." + std::to_string(getpid());
    const int f = ::open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC, mode);
    if (f < 0) return false;
    size_t n = 0;
    while (n < s.size()) {
      const ssize_t k = ::write(f, s.data() + n, s.size() - n);
      if (k > 0)
        n += (size_t)k;
      else if (k == 0 || errno != EINTR)
        break;
    }
    bool ok = n == s.size() && !fsync(f);
    ok = !close(f) && ok && !rename(tmp.c_str(), to.c_str());
    if (!ok) unlink(tmp.c_str());
    return ok;
  }
  enum { NONE, READ, SEALED };  // SEALED: there is one, and it does not open
  int read(const std::string &name, std::string &s, double *when = nullptr) const {
    s.clear();
    struct stat st;
    const std::string f = dir + "/" + name;
    if (dir.empty() || stat(f.c_str(), &st)) return dir.empty() || errno == ENOENT || errno == ENOTDIR ? NONE : SEALED;
    if (when) *when = (double)st.st_mtime;
    FILE *q = S_ISREG(st.st_mode) && st.st_size < 1 << 18 ? fopen(f.c_str(), "rb") : nullptr;
    if (!q) return SEALED;
    s.resize((size_t)st.st_size);
    s.resize(fread(&s[0], 1, s.size(), q));
    const bool ok = !ferror(q);
    fclose(q);
    return ok ? READ : SEALED;
  }
  // For putting times in order: one that is still to come was written under a wrong clock, and goes before all others.
  static double past(double at) { return at > (double)time(nullptr) + 60 ? at - 1e11 : at; }
  // A copy of something that is about to give way. Of each kind the last twenty stay.
  bool keep(const std::string &s, const std::string &kind) const {
    if (dir.empty()) return true;
    const std::string in = dir + "/kept";
    std::string to;
    for (int k = 0; k < 100; k++)
      if (to = fmt("%s-%lld-%02d.txt", kind.c_str(), (long long)time(nullptr), k); access((in + "/" + to).c_str(), F_OK)) break;
    if (!write(in, to, s)) return false;
    std::vector<std::string> all;
    if (DIR *q = opendir(in.c_str())) {
      while (dirent *e = readdir(q))
        if (const std::string n = e->d_name; !n.compare(0, kind.size() + 1, kind + "-") && n.size() > 4 && !n.compare(n.size() - 4, 4, ".txt")) all.push_back(n);
      closedir(q);
    }
    all.erase(std::remove(all.begin(), all.end(), to), all.end());
    const auto age = [&](const std::string &n) { return past((double)atoll(n.c_str() + kind.size() + 1)); };
    std::sort(all.begin(), all.end(), [&](const std::string &a, const std::string &b) { return age(a) != age(b) ? age(a) < age(b) : a < b; });
    for (size_t i = 0; i + 19 < all.size(); i++) unlink((in + "/" + all[i]).c_str());
    return true;
  }
  // At the start: looks for the games to go on with, and takes over the options.
  void open(const std::string &d) {
    off = false;
    dir = d;
    away = false;
    std::string s, old;
    double when = 0, moved = 0;
    const int was = read("save.txt", old, &when), noted = read(MOVED, s, &moved);
    news.clear();
    waits = noted == NONE && was == SEALED;
    again();
    SaveData q;
    if (was == READ && noted != SEALED && parse(old, q)) {
      // Any play moves the seconds; that version also writes the file anew when he only looks at the title. Notes without a number are from before there was one.
      const std::string mark = "seconds " + SaveOut::say(q.secs) + "\n";
      const size_t at = s.find("seconds ");
      const bool back = noted == READ && (at == std::string::npos ? when > moved : s.compare(at, mark.size(), mark));
      bool ok = true;
      q.played = when;
      if (noted == NONE && !place[0].has) ok = !place[0].bad && write(dir, name(0), text(q)), waits = !ok;
      else if (back) {  // he has played with version 0.1 again
        const int i = vacant();
        ok = i < 0 ? keep(old, "older-version") : write(dir, name(i), text(q));
        news = !ok ? "The game you played with the older version could not be taken over yet." : i < 0 ? "The game you played with the older version is in the folder \"kept\": no place was free." : fmt("The game you played with the older version is in place %d.", i + 1);
      }
      if (ok && (noted == NONE || back || at == std::string::npos)) write(dir, MOVED, "The game that was in save.txt has moved to a place of its own. Only version 0.1 still writes save.txt. If it does, that game is taken over as well.\n" + mark);
      again();
    } else if (was != SEALED && noted == NONE && !dir.empty())
      write(dir, MOVED, "seconds 0\n");
    Options o;
    if (read(OPTIONS, s) == READ) lines(s, o), lastOpt = s;
    else lines(old, o), lastOpt.clear();
    options(o);
    lost = told = false;
    rest();
  }
  std::string news;    // what has come in from save.txt
  bool waits = false;  // still in save.txt, and to go to the first place as soon as that works
  std::string disk[PLACES], next;  // what this program last read or wrote there; what the pen has
  int nextAt = -1;
  // What the places hold now: another copy of the game may have written since.
  void again() {
    if (pen.joinable()) pen.join();
    settle();
    for (int i = 0; i < PLACES; i++)
      if (!runs(i)) look(i);
    if (waits && !place[0].has) place[0].bad = true;
  }
  void look(int i) {
    Place &p = place[i];
    p = Place();
    disk[i].clear();
    std::string s;
    double when = 0;
    const int r = read(name(i), s, &when);
    if (r == NONE) return;
    p.bad = true;
    if (r == SEALED) return;
    disk[i] = s;
    if (!parse(s, p.d)) return void(p.bad = !keep(s, "unreadable") || unlink((dir + "/" + name(i)).c_str()));
    if (text(p.d) != s) write(dir + "/kept", fmt("as-found-%d.txt", i + 1), s);  // damaged, edited, or from another version: some of it may not come back
    if (p.d.played <= 0) p.d.played = when;
    p.has = true, p.bad = false;
  }
  int newest() const {
    int o = -1;
    for (int i = 0; i < PLACES; i++)
      if (place[i].has && (o < 0 || past(place[i].d.played) > past(place[o].d.played))) o = i;
    return o;
  }
  int vacant() const {
    for (int i = 0; i < PLACES; i++)
      if (!runs(i) && !place[i].has && !place[i].bad) return i;
    return -1;
  }
  void rest() {  // no game runs
    on = away = false;
    slot = std::max(0, newest());
    held = place[slot].d;
    front_(held);
  }
  static void front_(const SaveData &d);  // the title takes over its hour and date
  SaveData take() const;
  static Options wishes();
  static void options(const Options &o);
  void apply(const SaveData &d);
  std::array<long, 16> marks() const;  // front.h, once the menus are known
  // d is loaded: from here on it is what is written. ours_: false for a new game in a place where another one lies until this one is worth it.
  void begin(const SaveData &d, int slot_, bool ours_) {
    held = d;
    slot = slot_;
    last.clear(), lastIdle.clear();
    start(ours_);
  }
  void start(bool o) {
    on = true;
    ours = o;
    seen = marks();
    hour = -1;
    due = -1;
    t = 0;
  }

  // What there is to write, by file name; empty when nothing has changed. Time that passes is no change.
  typedef std::vector<std::pair<std::string, std::string>> Work_;
  bool gather(bool must, bool loud_, Work_ &o, bool game = true) {
    nextAt = -1;
    const std::string q = text(wishes());
    if (q != lastOpt) o.push_back({OPTIONS, q});
    if (!on || !game) return true;
    SaveData d = take();
    SaveData i = d;
    i.secs = 0;
    i.hour = 0;
    i.day = 0;
    i.bankRest = 0;
    const std::string s = text(d, away ? tag : Tag()), idle = text(i);
    if (!must && (s == last || (!loud_ && idle == lastIdle))) return true;
    if (!away) {
      std::string was, none;
      const int r = read(name(slot), was);
      if (r == SEALED) return false;
      if (r == READ && was != disk[slot]) {  // another copy of the game plays here too: this one goes on in a place of its own
        const int from = slot;
        for (int i = 0; i < PLACES && slot == from; i++)
          if (!place[i].has && !place[i].bad && read(name(i), none) == NONE) slot = i;
        if (slot == from && !keep(was, "other-copy")) return false;
        if (slot != from) look(from), disk[slot].clear();
        gDash.say("PLAYED TWICE AT ONCE", slot != from ? fmt("This game goes on in place %d.", slot + 1) : "The other one is in the folder \"kept\".", 0xffb02a, 6);
      } else if (r == READ && !ours && !keep(was, "replaced")) return false;
    }
    last = s, lastIdle = idle;
    d.played = (double)time(nullptr);
    ours = true;
    held = d;
    if (!away) place[slot].has = true, place[slot].bad = false, place[slot].d = d;
    o.push_back({file(), text(d, away ? tag : Tag())});
    next = o.back().second, nextAt = away ? -1 : slot;
    return true;
  }
  void missed() {
    lost = true;
    last.clear(), lastIdle.clear(), lastOpt.clear();
    if (!told) gDash.say("NOT SAVED", "Your progress is not being kept.", 0xff5a4a, 6);
    told = true;
  }
  void settle() {  // what has become of what the pen had
    const int r = result.exchange(0);
    if (r == 2) missed();
    if (r != 1) return;
    lost = false;
    if (nextAt >= 0) disk[nextAt] = next;
    if (loud) markT = 0;
  }
  // Hands it to the pen; false while the pen is still busy.
  bool put(bool loud_, bool must = false) {
    if (busy) return false;
    settle();
    Work_ o;
    if (!gather(must, loud_, o)) return missed(), true;
    if (o.empty()) return true;
    if (pen.joinable()) pen.join();
    loud = loud_;
    busy = true;
    writes++;
    for (auto &q : o)
      if (q.first == OPTIONS) lastOpt = q.second;
    pen = std::thread([this, o, to = dir] {
      bool ok = true;
      for (auto &q : o)
        if (!write(to, q.first, q.second) && q.first != OPTIONS) ok = false;  // options alone do not make a game count as unsaved
      result = ok ? 1 : 2;
      busy = false;
    });
    return true;
  }
  // The same at once, before anything takes the place of this game. A new game that has hardly begun leaves the old one alone.
  bool flush(bool must = false) {
    if (dir.empty()) return true;
    if (pen.joinable()) pen.join();
    settle();
    Work_ o;
    bool ok = gather(must, true, o, must || away || !on || (ours ? place[slot].has || take().begun() : take().secs > 60));
    for (auto &q : o) {
      const bool well = write(dir, q.first, q.second);
      if (q.first == OPTIONS) lastOpt = well ? q.second : "";
      else ok &= well;
    }
    if (!ok) missed();
    else {
      lost = false;
      for (auto &q : o)
        if (nextAt >= 0 && q.first == name(nextAt)) disk[nextAt] = q.second;
    }
    return ok;
  }
  // Once a picture while he plays: anything worth telling is written half a second later, the rest once a minute.
  void step(float dt) {
    if (off) return;
    if (!on) slot = std::max(0, vacant()), start(!place[slot].has);  // a script has gone straight into the streets
    markT += dt;
    settle();
    const float h = hour < 0 ? 0 : fabsf(gEnv.hour - hour);
    hour = gEnv.hour;
    if (const auto m = marks(); m != seen || (h > .5f && h < 23.5f)) {
      seen = m;
      due = .5f;
    }
    if (due > 0) {
      if ((due -= dt) <= 0) due = put(true) ? -1 : .05f;
    } else if ((t += dt) > 60)
      t = put(false) ? 0 : 59;
  }
  // The last word, on every way out.
  void quit() {
    if (off) return;
    if (highScore.on) highScore.finish(true);
    casino.refund();
    flush();
    off = true;
  }

  // ---- the page of the saved games ----
  bool runs(int i) const { return on && !away && i == slot; }
  bool pending(int i) const { return runs(i) && (!ours || !place[i].has); }
  bool drop(int i) {
    std::string s;
    if (runs(i)) return false;
    if (pen.joinable()) pen.join();
    const int r = read(name(i), s);
    if (r == SEALED || (r == READ && (!keep(s, "deleted") || unlink((dir + "/" + name(i)).c_str())))) return false;
    place[i] = Place(), disk[i].clear();
    if (!on) rest();
    return true;
  }
  bool copy(int i, const std::string &title) {
    const int to = vacant();
    if (to < 0 || (runs(i) ? !flush() : !place[i].has)) return false;
    SaveData d = pending(i) ? take() : place[i].d;
    if (pending(i)) d.played = time(nullptr);
    d.title = title, d.played = std::max(1., d.played - 1);  // CONTINUE stays with the one it was made from
    if (!write(dir, name(to), text(d))) return false;
    disk[to] = text(d);
    place[to].has = true, place[to].d = d;
    return true;
  }
  bool rename_(int i, const std::string &title) {
    if (runs(i)) return held.title = title, flush(true);
    SaveData d = place[i].d;
    d.title = title;
    if (!place[i].has || !write(dir, name(i), text(d))) return false;
    disk[i] = text(d);
    place[i].d = d;
    return true;
  }
  static std::string time_(double secs) {
    const int s = (int)secs;
    return s < 3600 ? fmt("%d min", std::max(1, s / 60)) : fmt("%d h %d min", s / 3600, s / 60 % 60);
  }
  static std::string date(double at) {
    const time_t w = (time_t)at;
    char b[32] = "";
    if (const tm *q = at > 0 ? localtime(&w) : nullptr) strftime(b, sizeof b, "%b %d", q);
    return b;
  }
  // Where he lives in it, without loading it.
  static std::string where(const SaveData &d) {
    Kit::Home h;
    if (d.homes.empty() || d.homes.back() == "flat") return "The first flat";
    if (Homes::rental(d.homes.back())) return Homes::near(d.homes.back(), h) ? h.street : "The first flat";
    const int i = Homes::find(d.homes.back());
    return i < 0 ? "The first flat" : Homes::all()[i].street;
  }
  static std::string called(const SaveData &d) { return !d.title.empty() ? d.title : where(d) + (d.born > 0 ? ", since " + date(d.born) : ""); }

  // ---- what the player sees of it ----
  static std::string line(const SaveData &d) {
    int m = 0;
    while (m < DEF_N && d.jobs >> m & 1) m++;
    const int n = __builtin_popcountll(d.jobs);
    return (gTown.on ? std::string("Free roam") : m == DEF_N ? std::string("All jobs done") : fmt("Job %d of %d: ", n + 1, DEF_N) + DEF[m].name) + ",  $" + commas(d.cash) + ",  " + time_(d.secs);
  }
  void mark() const {  // a small tape under the bars at the upper right
    if (markT > 1.9f || missions.talking()) return;
    Ink::Dim d(ink, .85f * sat(markT * 6) * sat((1.9f - markT) * 2.5f));
    const float x = ink.W - 28 - hud.phoneRoom, y = hud.cornerY + 14, w = ink.width(FN_CAPS, 12.5f, "SAVED", .06f);
    Ink::Fx f = Hud::ol(1.8f);
    f.track = .06f;
    ink.text(FN_CAPS, 12.5f, x, y, Ink::C(Ink::PAPER), "SAVED", 1, f);
    ink.icon(IC_TAPE, x - w - 14, y, 16, Ink::C(Ink::PAPER), Hud::ol(1.6f));
    hud.take(x - w - 24, y - 9, w + 24, 18);
  }
};
static Saves saves;
