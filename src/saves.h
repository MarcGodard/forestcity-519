#pragma once
// ============================================================================
//  22. SAVED PROGRESS
//      What a player would hate to lose, in a small text file a person can
//      read, one for each game. The text is put together between two
//      pictures, which takes microseconds, and a thread of its own takes it
//      to the disk: first under another name, then moved into place, so that
//      there is always a whole one. Whatever a file says, every number is
//      brought back into its range on the way in, and what makes no sense is
//      left out.
// ============================================================================

struct SaveData {
  uint64_t jobs = 0, guns = 1, tapes = 0, jumps = 0, races = 0, spots = 0,
           list = 0, known = 0;
  long cash = 40, earned = 0, score = 0,
       combo = 0; // sets of small numbers, a bit for each. list: what Lorraine
                  // still wants; known: lessons he needs no more
  int weapon = 0, ammo[WP_N] = {}, pick = 0, bought = 0, outfit = 0, hair = 0,
      prayed = 0, deeds = 0, stolen = 0, crashes = 0, wrecks = 0, cruisers = 0,
      armour = 0, birds = 0, army = 0, busts = 0, wipes = 0,
      told[Hud::L_N] = {}, coach[3] = {};
  int shiftDay = 0, shifts = 0; // see work.h
  int moved = 0;     // how often he has moved, the first time is free
  long veil[2] = {}; // see Homes::ring()
  float gigStars = Gigs::FIRST; // the phone's work, see gigs.h
  int busCoin = 0; // fifty cents he has over from his last fare, see riding.h
  int sport[Sports::KEEP] = {}; // see sports.h
  int gigRides = 0, gigDrops = 0;
  long gigPaid = 0;
  int trades[Trades::KINDS] = {}; // jobs done and how well, see trades.h
  float tradeCare[Trades::KINDS] = {1, 1, 1, 1, 1};
  long tradePaid = 0;
  long bank[2] = {}, bankNew[2] = {}, bankEver = 0; // see bank.h
  int bankOwn = 0, bankReal = 0, bankLuck = 0, bankWeek[Bank::WEEK] = {},
      bankDays = 0;
  float bankRest = 0;
  float oval = 0; // best lap at the speedway, see racing.h
  int ovalDay = 0, ovalRuns = 0, ovalWins = 0, ovalTop = 0, ovalEight = 0;
  bool settled = false; // has been asked where he wants to live
  std::string title;    // what he calls this game himself
  std::string city; // of a game online: the server has one for each account,
                    // whatever the city
  double born = 0, played = 0,
         shiftLast = 0; // when it was begun, last written, and when he last
                        // worked among others: seconds since 1970
  int kinds = VK_N;     // how many there were when it was written
  Person person;
  std::vector<std::pair<int, unsigned>> rides;
  std::vector<std::string> tales; // see Stories::save()
  std::vector<Custom> dress;      // of each ride, see custom.h
  std::vector<std::string> skated,
      homes; // homes: front doors of what he owns or rents, where he lives
             // last, see homes.h. rides: kind and colour of what is his;
             // skated: rails and ledges that have counted as new; coach: how
             // far the first steps on the board are
  float armor = 0, karma = 0, hour = 17.1f, lap = 0, air = 0, top = 0,
        pin[2] = {};
  double secs = 0, way[4] = {};
  uint64_t owned = Gear::FIRST, worn = Gear::FIRST, with = Gear::OLD,
           cards = 0; // see gear.h, cards.h
  uint64_t armHome = 0;
  int shotsHome[WP_N] = {};
  int sip = 0;      // see things_page.h
  std::string loot; // what is not his and in his bag, places that lie bare, see
                    // burgle.h
  std::vector<std::string> bare;
  int nights = 0, watch = -1;
  int fairDay = -1, fairWon = 0; // see fair.h
  bool food = false, gone = false, asked = false, pinned = false,
       edge = false; // edge: has read how far the city goes; gone: the Vesper
                     // at the barricade has been taken; asked: Murray has rung
                     // about his cars
  int day = 0;
  bool begun() const;
  // Every line of the file: written, read and compared through this one list,
  // what matters most first.
  template <class V> void each(V &v) {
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
    v.cars("rides", rides); // the new kinds as their elders, so that an older
                            // game keeps the car
    v.shapes("shapes", rides); // and what they really are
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
  }
  // What fits by itself but not together.
  void mend();
};
// How he likes it, whichever game he plays. Saves of version 0.1 have the same
// lines among their own.
struct Options {
  bool music = true, shake = true, invert = false, mute = false, arcade = false,
       stick = false, updates = true, turns = true;
  int sharp = 0;
  long hide = Chart::OFF0,
       quiet = 0; // what the map does not show, see Chart::off
  int gain = 2, sky = 0,
      view[2] = {}; // mute: car radios stay off; view: the cameras
  bool wide = false, unsigned_ = false,
       uncued = false; // clips: wide ones, without the name in the corner,
                       // without the hint that one is worth it
  int clip = 15;       // how many seconds of them
  int vol[3] = {10, 10, 10}; // see Mixer::vol
  bool seen = false;         // others see him near his home
  template <class V> void each(V &v) {
    v.num("music", music, 0, 1);
    v.num("shake", shake, 0, 1);
    v.num("invert", invert, 0, 1);
    v.num("mouse", gain, 0, 4);
    v.num("weather", sky, 0, 3);
    v.num("radio_off", mute, 0, 1);
    v.num("arcade", arcade, 0, 1);
    v.num("stick", stick, 0, 1);
    v.num("sharp", sharp, 0, 2);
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
// Of the game online: whose it is, and the ids of every save of it that the
// server may have, the newest last. See Net::choose().
struct Tag {
  std::string account;
  std::vector<std::string> ids;
  template <class V> void each(V &v) {
    v.name("account", account);
    v.names("server", ids);
  }
};
static_assert(TAPE_N <= 64 && JUMP_N <= 64, "a set has 64 places");

struct SaveOut {
  std::string s;
  void put(const char *k, const std::string &v);

  static std::string say(double v);
  static std::string say(float v);
  static std::string say(long v);
  static std::string say(int v);
  static std::string say(bool v);
  void set(const char *k, uint64_t &v, int n);

  template <class T> void num(const char *k, T &v, double, double) {
    put(k, " " + say(v));
  }
  template <class T> void row(const char *k, T *v, int n, double, double) {
    std::string o;
    for (int i = 0; i < n; i++)
      o += " " + say(v[i]);
    put(k, o);
  }
  void cars(const char *k, std::vector<std::pair<int, unsigned>> &v);

  void shapes(const char *k, std::vector<std::pair<int, unsigned>> &v);

  void kits(const char *k, std::vector<Custom> &v);

  void names(const char *k, std::vector<std::string> &v, size_t = 0);

  void name(const char *k, std::string &v);
};
// One line of the file. Only the field with its name looks at it.
struct SaveIn {
  std::string key;
  const char *p;
  bool hit = false;
  bool mine(const char *k);
  bool next(double &v);

  void set(const char *k, uint64_t &v, int n);

  template <class T> void num(const char *k, T &v, double lo, double hi) {
    double q;
    if (mine(k) && next(q))
      v = (T)std::max(lo, std::min(hi, q));
  }
  template <class T>
  void row(const char *k, T *v, int n, double lo, double hi) {
    if (!mine(k))
      return;
    double q;
    for (int i = 0; i < n && next(q); i++)
      v[i] = (T)std::max(lo, std::min(hi, q));
  }
  void cars(const char *k, std::vector<std::pair<int, unsigned>> &v);

  void shapes(const char *k, std::vector<std::pair<int, unsigned>> &v);

  void kits(const char *k, std::vector<Custom> &v);

  void names(const char *k, std::vector<std::string> &v, size_t long_ = 48);

  void name(const char *k, std::string &v);
};

// The folder of a city:
//   game1.txt .. game5.txt   the games he plays alone, one a place
//   online.*.txt             the game online, one for each account that has
//   been here. The server has it as well: this is the copy that may be ahead of
//   it. options.txt              the same for all of them kept/ what has been
//   deleted, replaced, or gave way to something newer save.txt the one save of
//   version 0.1. It has become game1.txt, and stays as it was
struct Saves {
  static const int VERSION = 1, PLACES = 5;
  struct Place {
    bool has = false, bad = false; // bad: there is a file that cannot be read
                                   // or moved away. Nothing is written over it
    SaveData d;
  } place[PLACES];
  int slot = 0;      // where the game alone belongs that runs or ran last
  bool away = false; // the game online is loaded in place of it
  Tag tag;           // of that one
  bool off = true, on = false, ours = false, lost = false, told = false,
       loud = false;
  std::string dir, last, lastIdle, lastOpt;
  SaveData held;
  float hour = -1, t = 0, due = -1, markT = 9;
  std::array<long, 16>
      seen{}; // off: nothing is read or written, as in every test that does not
              // ask for it. on: a game is running. held: that one as it was
              // last written. ours: its place holds nothing else. lost: the
              // last try to write has failed
  std::thread pen;
  std::atomic<bool> busy{false};
  std::atomic<int> result{0};
  int writes = 0;
  ~Saves() {
    if (pen.joinable())
      pen.join();
  } // result: 1 written, 2 not

#ifdef _WIN32
  static constexpr const char *SAVE_DIR = "/AppData/Local/Forest City";
#elif defined(__linux__)
  static constexpr const char *SAVE_DIR = "/.local/share/gridlock-02";
#else
  static constexpr const char *SAVE_DIR =
      "/Library/Application Support/GRIDLOCK 02";
#endif
  static constexpr const char *OPTIONS = "options.txt", *MOVED = "games.txt";
  static std::string name(int i);
  static std::string
  online(const std::string &account); // a file for each, so that what one could
                                      // not send yet waits for him
  static std::string city();
  std::string file() const;
  static std::string folder();

  static std::string text(SaveData d, Tag t = Tag());

  static std::string text(Options q);

  // How many lines said something to d.
  template <class T> static int lines(const std::string &s, T &d) {
    int known = 0;
    bool end = false;
    for (size_t i = s.compare(0, 3, "\xef\xbb\xbf") ? 0 : 3;
         i < s.size() && !end;) {
      const size_t e = s.find_first_of("\r\n", i);
      const bool cut = e == std::string::npos;
      const std::string l = s.substr(i, cut ? e : e - i);
      i = cut ? s.size() : e + 1;
      const size_t a = l.find_first_not_of(" \t");
      if (a == std::string::npos || l[a] == '#')
        continue;
      const size_t b = std::min(l.size(), l.find_first_of(" \t", a));
      SaveIn in{l.substr(a, b - a), l.c_str() + b};
      if (in.key == "end")
        end = true;
      else if (!cut) {
        d.each(in);
        known += in.hit;
      }
    } // a last line without an end may be half a number
    return known;
  }
  // False when this is no save at all.
  static bool parse(const std::string &s, SaveData &d);

  static bool write(const std::string &dir, const std::string &name,
                    const std::string &s, int mode = 0644);

  enum { NONE, READ, SEALED }; // SEALED: there is one, and it does not open
  int read(const std::string &name, std::string &s,
           double *when = nullptr) const;

  // For putting times in order: one that is still to come was written under a
  // wrong clock, and goes before all others.
  static double past(double at);
  // A copy of something that is about to give way. Of each kind the last twenty
  // stay.
  bool keep(const std::string &s, const std::string &kind) const;

  // At the start: looks for the games to go on with, and takes over the
  // options.
  void open(const std::string &d);

  std::string news;   // what has come in from save.txt
  bool waits = false; // still in save.txt, and to go to the first place as soon
                      // as that works
  std::string disk[PLACES],
      next; // what this program last read or wrote there; what the pen has
  int nextAt = -1;
  // What the places hold now: another copy of the game may have written since.
  void again();

  void look(int i);

  int newest() const;

  int vacant() const;

  void rest();

  static void
  front_(const SaveData &d); // the title takes over its hour and date
  SaveData take() const;
  static Options wishes();
  static void options(const Options &o);
  void apply(const SaveData &d);
  std::array<long, 16> marks() const; // front.h, once the menus are known
  // d is loaded: from here on it is what is written. ours_: false for a new
  // game in a place where another one lies until this one is worth it.
  void begin(const SaveData &d, int slot_, bool ours_);

  void start(bool o);

  // What there is to write, by file name; empty when nothing has changed. Time
  // that passes is no change.
  typedef std::vector<std::pair<std::string, std::string>> Work_;
  bool gather(bool must, bool loud_, Work_ &o, bool game = true);

  void missed();

  void settle();

  // Hands it to the pen; false while the pen is still busy.
  bool put(bool loud_, bool must = false);

  // The same at once, before anything takes the place of this game. A new game
  // that has hardly begun leaves the old one alone.
  bool flush(bool must = false);

  // Once a picture while he plays: anything worth telling is written half a
  // second later, the rest once a minute.
  void step(float dt);

  // The last word, on every way out.
  void quit();

  // ---- the page of the saved games ----
  bool runs(int i) const;
  bool drop(int i);

  bool copy(int i, const std::string &title);

  bool rename_(int i, const std::string &title);

  static std::string time_(double secs);

  static std::string date(double at);

  // Where he lives in it, without loading it.
  static std::string where(const SaveData &d);

  static std::string called(const SaveData &d);

  // ---- what the player sees of it ----
  static std::string line(const SaveData &d);

  void mark() const;
};
extern Saves saves;
