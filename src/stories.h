// ============================================================================
//  11i. STORIES
//     Stories of some chapters that follow one another, each in a file of its
//     own (src/tale_*.h, listed in tales.inc). A story is a table: people,
//     cars, chapters, steps. A chapter that runs is the job Missions::STORY,
//     so there is never more than one; talking, cars, markers and money are
//     those of missions.h. How to write one: llm-wiki/stories.md
// ============================================================================
static int skyOption();  // front.h: the option Weather
static void weeksPass(int minutes, const std::string &line);  // game.h: he wakes up at home, and it is that much later
static void clockOn(int minutes) {  // Env::pass() goes over one midnight at the most
  const long m = lround(gEnv.hour * 60) + minutes;
  if (m < 1440) return gEnv.pass((float)minutes);
  gEnv.pass(2);  // the phone takes note
  gEnv.day += (int)(m / 1440), gEnv.hour = m % 1440 / 60.f;
}

static std::string plainly(std::string s) {  // "THE BLUE ONE" as "The blue one"
  const auto low = [](std::string q) {
    for (char &c : q) c = (char)tolower((unsigned char)c);
    return q;
  };
  std::string o = low(s);
  for (const char *n : {"Dundas", "Chestnut Hill", "Oak Street", "Kevin"})
    if (const size_t i = o.find(low(n)); i != std::string::npos) o.replace(i, strlen(n), n);
  if (!s.empty()) o[0] = s[0];
  return o;
}

namespace tale {
struct Story;
// What a story remembers: kept in the save by name, so that stories, chapters and notes may be added later.
struct Memory {
  const Story *of = nullptr;
  std::string done;                 // key of the last chapter he has finished
  int n = 0, day = 0;               // how many he has finished, and on which date the last one
  bool told = false;                // the next one has rung
  std::map<std::string, int> note;  // choices and what else a later chapter wants to know
  static inline std::set<std::string> *probe = nullptr;  // for linux/tales.inc: what is asked for
  int get(const std::string &k) const {
    if (probe) probe->insert(k);
    const auto i = note.find(k);
    return i == note.end() ? 0 : i->second;
  }
  void set(const std::string &k, int v) { note[k] = v; }
  bool over() const;
};

// ---- a condition on that. Combine with && ||, turn round with ! ----
struct Cond {
  std::function<bool(const Memory &)> f;
  bool ok(const Memory &m) const { return !f || f(m); }
};
static Cond is(const char *k, int v = 1) {
  return {[=](const Memory &m) { return m.get(k) == v; }};
}
static Cond least(const char *k, int v) {
  return {[=](const Memory &m) { return m.get(k) >= v; }};
}
static Cond after(const char *chapter);  // once that chapter is finished
static Cond over() {
  return {[](const Memory &m) { return m.over(); }};
}
static Cond liked(float k) {  // karma of at least k, -100 to 100
  return {[=](const Memory &) { return ::karma.v >= k; }};
}
static Cond money(long d) {
  return {[=](const Memory &) { return hero.cash >= d; }};
}
static Cond operator!(const Cond &a) {
  return {[a](const Memory &m) { return !a.ok(m); }};
}
static Cond operator&&(const Cond &a, const Cond &b) {
  return {[a, b](const Memory &m) { return a.ok(m) && b.ok(m); }};
}
static Cond operator||(const Cond &a, const Cond &b) {
  return {[a, b](const Memory &m) { return a.ok(m) || b.ok(m); }};
}

// ---- a place: metres of the city, yaw in degrees: 0 east, 90 south, 180 west, 270 north ----
struct Spot {
  float x = 0, z = 0, yaw = 0, up = 0;
  bool kerb = false;  // on the pavement nearest to it, looking at the road
  bool none() const { return x == 0 && z == 0; }
  vec3 at(float *y = nullptr) const {
    if (y) *y = yaw * PI / 180;
    if (!kerb) return {x, gTown.lift(x, z) + 1 + up, z};
    static std::map<std::pair<float, float>, std::pair<vec3, float>> seen;
    auto i = seen.find({x, z});
    if (i == seen.end()) {
      float w = 0;
      const vec3 p = pavement({x, 0, z}, &w);
      i = seen.insert({{x, z}, {p + vec3{0, .8f, 0}, wrapPi(w + PI)}}).first;
    }
    if (y) *y = i->second.second;
    return i->second.first;
  }
};
static Spot at(float x, float z, float yaw = 0, float up = 0) { return {x, z, yaw, up, false}; }
static Spot kerb(float x, float z) { return {x, z, 0, 0, true}; }

// ---- when something can be done ----
struct When {
  int days_ = 0, seasons_ = 0, week_ = 127;  // days since the chapter before; a bit for each Env::Season, 0: any; a bit for each weekday, 1 is Sunday
  float from = 0, to = 24;                   // o'clock; to below from: over midnight
  enum Sky { ANY, DRY, RAIN, SNOW, WHITE } sky = ANY;  // it falls; WHITE: snow lies
  float low = -101, high = 101;                        // karma
  int sun = 0;  // from and to count from 1 sunset, -1 sunrise
  Cond only;
  const char *text = nullptr;  // what he is told instead of the usual words
  When &days(int n) { return days_ = n, *this; }
  When &hours(float a, float b) { return from = a, to = b, *this; }
  When &sunset(float a, float b) { return from = a, to = b, sun = 1, *this; }    // hours after it, below 0 before it
  When &sunrise(float a, float b) { return from = a, to = b, sun = -1, *this; }
  When &week(int bits) { return week_ = bits, *this; }
  When &season(int s) { return seasons_ |= 1 << s, *this; }
  When &rain() { return sky = RAIN, *this; }
  When &snow() { return sky = SNOW, *this; }
  When &white() { return sky = WHITE, *this; }
  When &dry() { return sky = DRY, *this; }
  When &karma(float a, float b = 101) { return low = a, high = b, *this; }
  When &if_(const Cond &c) { return only = c, *this; }
  When &say(const char *s) { return text = s, *this; }

  bool hour(int day, float h) const {
    float a = from, b = to;
    if (sun) {
      const vec2 l = Env::daylight(day);
      a = fmodf((sun > 0 ? l.y : l.x) + from + 24, 24), b = fmodf((sun > 0 ? l.y : l.x) + to + 24, 24);
    }
    return a <= b ? h >= a && h < b : h >= a || h < b;
  }
  bool date(int day, int last) const { return day >= last + days_ && week_ >> Env::weekday(day) & 1 && (!seasons_ || seasons_ >> Env::seasonOf(day) & 1); }
  bool now(const Memory &m) const {
    const bool falls = gEnv.rain > .18f, white = gEnv.white > .5f;
    return hour(gEnv.day, gEnv.hour) && date(gEnv.day, m.n || m.day ? m.day : gEnv.day - days_) && only.ok(m) && ::karma.v >= low && ::karma.v <= high &&
           (sky == ANY || (sky == DRY ? !falls : sky == RAIN ? falls && !white : sky == SNOW ? falls && white : gEnv.snow > .5f));
  }
  // Minutes until it will be so, at the most `far` days on; below 0: not by waiting. The sky of a game alone follows from the date, so it can be told ahead.
  int minutes(const Memory &m, int far) const {
    if (now(m)) return 0;
    if (!only.ok(m) || ::karma.v < low || ::karma.v > high) return -1;
    if (sky != ANY && (skyOption() || gear.on(Gear::ROSE))) return -1;
    const int last = m.n || m.day ? m.day : gEnv.day - days_, m0 = (int)(gEnv.hour * 60);
    const int by = sky == ANY || far < 3 ? 15 : 60;
    for (int t = by - m0 % by; t < far * 1440; t += by) {
      const int day = gEnv.day + (m0 + t) / 1440;
      const float h = (m0 + t) % 1440 / 60.f;
      if (!date(day, last)) {
        t += 1440 - (m0 + t) % 1440 - by;
        continue;
      }
      if (!hour(day, h)) continue;
      if (sky == ANY) return t;
      if (sky == WHITE && Weather::usual(day, 15) > 9) continue;  // depth() is dear
      const Weather::Sky s = Weather::spell(day, h);
      const bool falls = s.fall > .3f, white = s.white > .5f;
      if (sky == DRY ? !falls : sky == RAIN ? falls && !white : sky == SNOW ? falls && white : Weather::depth(day, h) > 2.5f) return t;
    }
    return -1;
  }
  std::string why(const Memory &m) const { return why(m, minutes(m, 370)); }
  std::string why(const Memory &m, int t) const {
    if (sky != ANY && skyOption()) return "Needs the weather AS IT COMES, under OPTIONS";
    if (sky != ANY && gear.on(Gear::ROSE)) return "Not behind pink glasses, it is always July there";
    if (::karma.v < low) return "Do some good in town first, people talk";
    if (::karma.v > high) return "You are too well behaved for this";
    static const char *W[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    if (t < 0 && text) return text;
    if (t < 0) return seasons_ ? "Another time of the year" : "Not yet";
    const int all = ((int)(gEnv.hour * 60) + t) / 15 * 15, d = all / 1440;  // t is up to a minute old
    const std::string clock = Env::clock(all % 1440 / 60.f), what = sky == RAIN ? ", when it rains" : sky == SNOW ? ", when it snows" : sky == WHITE ? ", when there is snow" : "";
    return (d == 0 ? "Today at " + clock : d == 1 ? "Tomorrow at " + clock : d < 7 ? W[Env::weekday(gEnv.day + d)] + (" at " + clock) : "From " + Env::date(gEnv.day + d)) + (text ? std::string(". ") + text : what);
  }
};

// ---- who and what ----
enum { YOU = -1, NOBODY = -2 };
struct Line {
  int who;  // number of the person in the story, YOU
  const char *text;
  Cond only;
};
struct Greeting {
  const char *text;
  Cond only;
};
struct Person {
  const char *name;
  Look (*look)();  // null: somebody the player only hears on the phone
  Spot at;         // where he stands outside the chapters; none: nowhere
  When hours;      // and when
  std::vector<Greeting> greet;  // said to the player who comes by: the last one that fits
  int pose = 0;                 // PoseKind while he stands there
};
struct Car {  // slot 0 to 3. Stands at its place whenever `only` fits, outside the chapters too; the first that fits
  int slot, kind;
  Spot at;
  unsigned col;
  float health = 1;
  Cond only;
  int writing = 0;    // of a VK_TRUCK, 1 to 4, 2 the movers; 0: by chance
  bool goose = false;  // a dent over the left rear wheel
  bool dull = false;   // years of dust on it: nothing shines
  void letter(Vehicle &c) const {  // crash.h reads the writing off the number of the car
    while (writing && (c.gen * 2654435761u >> 12 & 3) != (unsigned)writing - 1) c.gen += 4096;
    if (dull) {
      Custom k;
      k.v[Custom::FINISH] = 5;
      c.kit = (int16_t)gKits.of(k);
    }
    if (!goose) return;
    const int n = (1 * LY + 1) * LZ;  // the second row from behind, half way up, on the left
    c.set[n] = c.d[n] = {0, -.02f, .24f};
    c.dent = gDents.put(c.d), c.dentAt = gDents.puts;
  }
};
enum Thing { NOTHING, BOX, TOOLBOX, WHEEL, BAG, LETTER, CAN, RADIO, ENGINE, PLANT };
struct Option {
  const char *text, *note;  // choosing it writes value into note
  int value;
  Cond only;
  long cost = 0;    // paid when he takes it; without the money it can be read and not taken
  float karma = 0;  // what the town thinks of it
};

struct Run;
struct Step {
  enum Kind { TALK, SAY, GO, DRIVE, TAKE, GIVE, FIND, FOLLOW, TOW, WAIT, CHOOSE, PUT, WALK, RIDE, OUT, PASS, SEAT, HOLD, STILL, DO } kind = DO;
  Spot to;
  std::vector<Spot> way;
  std::string task, word;
  float R = 3, secs = 0, hurt = 0, near_ = 0, far_ = 0, pace = 1.6f;
  int who = NOBODY, slot = -1, thing = 0;
  float full = 1;
  int noise = SX_STEP_SOFT;
  bool foot = false, gone = false, bench = false;
  const char *late = nullptr, *knock = nullptr, *careful = nullptr, *hint = nullptr;
  std::vector<Line> line, words;  // words: said while it lasts, after wordT seconds
  float wordT = 0;
  std::vector<Option> pick;
  When when;
  Cond only;
  std::function<bool(Run &, float)> each;
  std::function<void(Run &, float)> too;
  // ---- what can be hung on a step ----
  Step &if_(const Cond &c) { return only = c, *this; }        // left out if it does not fit
  Step &by(float s, const char *note = nullptr) { return secs = s, late = note, *this; }     // seconds. Too late: the chapter fails, or with a note goes on and the note is 1
  Step &whole(float share, const char *note = nullptr) { return hurt = share, knock = note, *this; }  // how much of its health the car may lose on the way, else the same
  Step &smooth(const char *name, const char *note = nullptr) { return careful = name, knock = note, *this; }  // a bar with that name goes down with knocks and hard braking
  Step &from(float k) { return full = k, *this; }           // smooth: where the bar begins, 1 is full
  Step &in(int car) { return slot = car, *this; }             // only with that car of the story
  Step &sound(int sx) { return noise = sx, *this; }          // hold: heard about once a second
  Step &onBench() { return bench = true, *this; }  // both already at their seats
  Step &onFoot() { return foot = true, *this; }
  Step &within(float r) { return R = r, *this; }
  Step &later(float s, std::vector<Line> l) { return wordT = s, words = std::move(l), *this; }  // said that many seconds into the step, which goes on
  Step &also(std::function<void(Run &, float)> f) { return too = std::move(f), *this; }  // every tick while the step lasts
  const char *art = nullptr, *back = "";
  Step &photo(const char *a, const char *note) { return art = a, back = note, *this; }  // an old picture he holds while the step lasts, drawn as those of cards.h, and what he knows of it
  Step &help(const char *s) { return hint = s, *this; }       // find: said after 45 seconds
};
static Step step(Step::Kind k, const std::string &task = "") {
  Step s;
  return s.kind = k, s.task = task, s;
}
// He goes to them and the camera cuts between the speakers. The first in the list who is not YOU has to be there.
static Step talk(std::vector<Line> l) {
  Step s = step(Step::TALK);
  for (size_t i = l.size(); i-- > 0;)
    if (l[i].who >= 0) s.who = l[i].who;
  return s.line = std::move(l), s;
}
static Step say(std::vector<Line> l) {  // words while the game goes on: from the seat beside him, over the phone
  Step s = step(Step::SAY);
  return s.line = std::move(l), s;
}
static Step go(Spot p, const std::string &task, float R = 3) {  // on foot or with whatever
  Step s = step(Step::GO, task);
  return s.to = p, s.R = R, s;
}
static Step drive(Spot p, const std::string &task, int car = -1) {  // and stop there
  Step s = step(Step::DRIVE, task);
  return s.to = p, s.R = 7, s.slot = car, s;
}
static Step take(Spot p, int thing, const std::string &what, const std::string &task) {  // "E: take <what>"
  Step s = step(Step::TAKE, task);
  return s.to = p, s.thing = thing, s.word = what, s;
}
static Step give(int who, const std::string &what, const std::string &task) {  // to a person
  Step s = step(Step::GIVE, task);
  return s.who = who, s.word = what, s;
}
static Step leave(Spot p, int thing, const std::string &what, const std::string &task) {  // puts it down at a place, where it stays until the chapter ends
  Step s = step(Step::GIVE, task);
  return s.to = p, s.thing = thing, s.word = what, s;
}
static Step hold(Spot p, float seconds, const std::string &what, const std::string &task) {  // "Hold E: <what>", a bar that fills; he may stop and go on
  Step s = step(Step::HOLD, task);
  return s.to = p, s.pace = seconds, s.word = what, s.R = 2.2f, s;
}
static Step still(Spot p, float seconds, const std::string &what, const std::string &task) {  // stands there without moving; what: name of the bar
  Step s = step(Step::STILL, task);
  return s.to = p, s.pace = seconds, s.word = what, s;
}
static Step find(Spot p, float area, int thing, const std::string &task) {  // he has to see it: near, in the middle of the picture, nothing before it. NOTHING: something that is there already
  Step s = step(Step::FIND, task);
  return s.to = p, s.far_ = area, s.thing = thing, s.R = 9, s;
}
static Step findCar(int car, Spot middle, float area, const std::string &task) {
  Step s = find(middle, area, NOTHING, task);
  return s.slot = car, s;
}
static Step follow(int who, std::vector<Spot> way, const std::string &task) {  // a person on foot; he waits for the player
  Step s = step(Step::FOLLOW, task);
  return s.who = who, s.way = std::move(way), s.far_ = 60, s;
}
static Step followCar(int car, int who, std::vector<Spot> way, const std::string &task, float near_ = 0, float far_ = 160, float speed = 13) {  // near: closer than that and he is noticed
  Step s = step(Step::FOLLOW, task);
  return s.slot = car, s.who = who, s.way = std::move(way), s.near_ = near_, s.far_ = far_, s.pace = speed, s;
}
static Step tow(int car, int who, Spot p, const std::string &task) {  // car on a strap behind whatever he drives, who steers it
  Step s = step(Step::TOW, task);
  return s.slot = car, s.who = who, s.to = p, s.R = 9, s;
}
static Step wait(When w, const std::string &task) {  // E lets the time pass
  Step s = step(Step::WAIT, task);
  return s.when = w, s;
}
static Step choose(const std::string &question, std::vector<Option> o) {
  Step s = step(Step::CHOOSE, question);
  return s.pick = std::move(o), s;
}
static Step put(int who, Spot p) {  // he stands there from now on, and is there when the player comes
  Step s = step(Step::PUT);
  return s.who = who, s.to = p, s;
}
static Step walk(int who, Spot p, bool gone = false, float pace = 1.6f) {  // goes there while the story goes on; gone: and is away then
  Step s = step(Step::WALK);
  return s.who = who, s.to = p, s.gone = gone, s.pace = pace, s;
}
static Step ride(int who, const std::string &task, int car = -1) {  // gets in beside the player
  Step s = step(Step::RIDE, task);
  return s.who = who, s.slot = car, s;
}
static Step out(int who) {  // and out again where the car stands
  Step s = step(Step::OUT);
  return s.who = who, s;
}
static Step pass(float minutes, const std::string &words = "") {  // a cut: dark, and it is later
  Step s = step(Step::PASS);
  return s.secs = minutes, s.word = words, s;
}
static Step seat(int car, Spot p) {  // in the dark: that car, whole, at another place
  Step s = step(Step::SEAT);
  return s.slot = car, s.to = p, s;
}
static Step until(std::function<bool(Run &, float)> f, const std::string &task = "") {  // whatever the others cannot: every tick, true when it is done
  Step s = step(Step::DO, task);
  return s.each = std::move(f), s;
}

static void payOnce(Run &r, long d);
static Step spend(long d) {  // out of his pocket; offer it only to who has it: an Option with a cost does both
  return until([=](Run &r, float) { return payOnce(r, d), true; });
}

struct Reward {
  long pay = 0;
  float karma = 0;
  const char *why = "";     // for the karma
  int car = -1;             // a VehKind: his from now on, it waits where he lives
  unsigned col = 0;
  int gear = 0;             // a number of Gear
  Cond only;
};
struct Chapter {
  const char *key, *title;
  int who;           // who gives it: he stands at his place, or at `at`
  const char *call;  // rung through when it can begin, null: only the marker
  When when;
  std::vector<Step> step;
  std::vector<Reward> reward;
  const char *end = nullptr;  // under the title when it is done
  Spot at = {};
};
struct Cheaper {  // the shop whose door is there asks so many percent less
  Spot door;
  int percent;
  Cond only;
};
struct Story {
  const char *key, *title, *about;  // key: in the save, never to be changed
  std::vector<Person> who;          // 7 at the most
  std::vector<Car> car;
  std::vector<Chapter> chapter;
  std::function<void(Run &)> stays = nullptr;  // every tick within 60 m of the place of the first person once all is done, while he has no job: what is left of it
  std::vector<Cheaper> price = {};
  // What it draws itself, while the player is within 150 m of anybody of the story or in a chapter (Run is null outside one)
  std::function<void(Run *, const Memory &, MB &, const Snap &, const View &)> draw = nullptr;
  bool again = false;  // never over: the last chapter can be done again, as its When allows
  int find(const std::string &k) const {
    for (size_t i = 0; i < chapter.size(); i++)
      if (k == chapter[i].key) return (int)i;
    return -1;
  }
};
inline bool Memory::over() const { return of && n >= (int)of->chapter.size(); }
static Cond after(const char *chapter) {
  return {[=](const Memory &m) { const int i = m.of ? m.of->find(chapter) : -1; return i >= 0 && m.n > i; }};
}
static std::vector<const Story *> &all() {
  static std::vector<const Story *> a;
  return a;
}
static std::vector<const Story *> &shelf() {  // written, but not in the game yet
  static std::vector<const Story *> a;
  return a;
}
enum Switch { ON, OFF };
struct Add {  // OFF: nobody meets it. What a save knows of it stays in the save
  Add(const Story &s, Switch w = ON) { (w == ON ? all() : shelf()).push_back(&s); }
};
// Somebody to start from; change what you like in it. top: Look::topT, see characters.h
static Look folk(uint32_t seed, bool fem, float age, int topT, unsigned top, unsigned pants) {
  Rng r(seed);
  Look l;
  do l = randomLook(r);
  while (l.fem != fem || l.topT == 4 || l.skirt);
  l.topT = topT, l.top = rgb(top), l.pants = rgb(pants), l.age = age;
  l.bag = l.hold = l.hatT = l.wear = 0;
  l.phones = l.stripes = l.open = false;
  l.pat = l.legT = 0;
  if (age > .6f) l.hair = rgb(seed & 1 ? 0xb8b6b2 : 0x9a968e);
  return l;
}
}  // namespace tale

namespace tale {
struct Mark {  // the beginning of a step, where T goes back to
  struct Of {
    bool has = false;
    vec3 p;
    float yaw = 0, health = 1;
    int pose = 0;
  } car[4], who[8];
  int at = -1, pass = -1, on = -1;  // step, who sits beside him, which car he drives
  vec3 p;
  float yaw = 0;
  Memory m;
  Spot spot[8];
  bool away[8] = {};
  std::vector<std::pair<int, vec3>> down;
};
}  // namespace tale
struct Stories {
  static constexpr unsigned COL = 0xc9a6ff;
  struct State {
    tale::Memory m;
    std::vector<CastMember> stand;  // the people of the story outside a chapter
    std::vector<char> met;
    Missions::Slot car[4], took[4];  // took: he drove off in it, so none stands in its place for now
    vec3 stood[4];                   // where the car was left
    float seenT = 0;
    mutable long asked = -1;  // the hour for which waits was worked out
    mutable int waits = 0;
  };
  std::vector<State> all_;
  std::vector<std::string> strange;  // lines of the save about stories this version does not know: they go back as they came
  long changes = 0;
  tale::Mark failed;
  int failedAt = -1;
  bool again_ = false;
  float callT = 20;
  tale::Run *run_ = nullptr;

  static bool here() { return gTown.on && gTown.file == "london-on"; }
  static bool on() { return here() && !gEnv.live; }  // among others nobody else would see these people and cars
  static const std::vector<const tale::Story *> &book() { return tale::all(); }
  void init() {
    if (all_.size() == book().size()) return;
    all_.resize(book().size());
    for (size_t i = 0; i < all_.size(); i++) {
      all_[i].m.of = book()[i];
      all_[i].stand.resize(book()[i]->who.size()), all_[i].met.resize(book()[i]->who.size());
    }
  }
  static int id(int story, int person) { return person < 0 ? (int)C_DEX : C_STORY + story * 16 + person; }
  const tale::Chapter *next(int i) const { return all_[i].m.over() ? nullptr : &book()[i]->chapter[all_[i].m.n]; }

  // ---- the save: one line for each story, words with a space between. "garage done=find n=2 day=20812 told=1 paint=2" ----
  std::vector<std::string> save() const {
    std::vector<std::string> o;
    for (size_t i = 0; i < all_.size(); i++) {
      const tale::Memory &m = all_[i].m;
      if (!m.n && !m.told && m.note.empty()) continue;
      std::string s = std::string(book()[i]->key) + fmt(" n=%d day=%d told=%d", m.n, m.day, m.told) + (m.done.empty() ? "" : " done=" + m.done);
      for (auto &q : m.note) s += " " + q.first + "=" + std::to_string(q.second);
      o.push_back(s);
    }
    o.insert(o.end(), strange.begin(), strange.end());
    return o;
  }
  void load(const std::vector<std::string> &l) {
    init(), stop();
    strange.clear();
    callT = 20, failedAt = -1;
    for (size_t i = 0; i < all_.size(); i++) {
      drop((int)i);
      all_[i].m = tale::Memory(), all_[i].m.of = book()[i];
    }
    for (auto &s : l) {
      std::vector<std::string> w;
      for (size_t a = 0; a < s.size();) {
        const size_t b = std::min(s.size(), s.find(' ', a));
        if (b > a) w.push_back(s.substr(a, b - a));
        a = b + 1;
      }
      size_t i = 0;
      while (i < book().size() && (w.empty() || w[0] != book()[i]->key)) i++;
      if (i == book().size()) {
        if (!w.empty()) strange.push_back(s);
        continue;
      }
      tale::Memory &m = all_[i].m;
      for (size_t k = 1; k < w.size(); k++) {
        const size_t e = w[k].find('=');
        if (e == std::string::npos) continue;
        const std::string a = w[k].substr(0, e), b = w[k].substr(e + 1);
        const int v = atoi(b.c_str());
        a == "n" ? void(m.n = v) : a == "day" ? void(m.day = v) : a == "told" ? void(m.told = v) : a == "done" ? void(m.done = b) : m.set(a, v);
      }
      const int k = book()[i]->find(m.done);  // chapters may have been put in before it since
      m.n = k >= 0 ? k + 1 : std::max(0, std::min(m.n, (int)book()[i]->chapter.size()));
    }
  }
  void drop(int i) {
    for (auto &c : all_[i].car) {
      if (c.i >= 0 && cars.v[c.i].on && cars.v[c.i].gen == c.gen && c.i != hero.veh) cars.remove(c.i);
      c = Missions::Slot();
    }
    for (auto &c : all_[i].took) c = Missions::Slot();
    for (auto &a : all_[i].stand) a.on = false;
    std::fill(all_[i].met.begin(), all_[i].met.end(), 0);
  }
  bool holds(int car, uint32_t gen) const {
    for (auto &q : all_)
      for (auto &c : q.car)
        if (c.i == car && c.gen == gen) return true;
    return false;
  }
  int off(vec3 door) const {  // percent a shop takes off for him
    if (!on()) return 0;
    for (size_t i = 0; i < all_.size(); i++)
      for (auto &q : book()[i]->price)
        if (q.only.ok(all_[i].m) && len(flat(q.door.at() - door)) < 5) return q.percent;
    return 0;
  }

  static const tale::Car *carOf(const tale::Story &s, int slot, const tale::Memory &m) {
    for (auto &q : s.car)
      if (q.slot == slot && q.only.ok(m)) return &q;
    return nullptr;
  }
  // ---- what a story shows in town while none of its chapters runs ----
  void town(int i, float dt) {
    State &q = all_[i];
    const tale::Story &s = *book()[i];
    const tale::Chapter *c = next(i);
    for (size_t k = 0; k < s.who.size(); k++) {
      const tale::Person &p = s.who[k];
      CastMember &a = q.stand[k];
      const bool gives = c && c->who == (int)k && c->when.now(q.m);
      const tale::Spot &at = gives && !c->at.none() ? c->at : p.at;
      if (!p.look || at.none()) continue;
      float yaw;
      const vec3 w = at.at(&yaw);
      const float d = len(flat((a.on ? a.p : w) - hero.p));
      if (a.on && (d > 130 || (d > 45 && !(gives || p.hours.now(q.m))) || (d > 70 && len(flat(a.home - w)) > 3))) a.on = false;
      if (!a.on && (gives || p.hours.now(q.m)) && len(flat(w - hero.p)) < 110 && Driver::loaded(w)) {
        const vec3 e = flat(w - hero.p);
        if (len(e) < 40 && dot(norm(e), hero.look) > .3f && (q.seenT += dt) < 2) continue;  // not before his eyes, unless he never looks away
        q.seenT = 0;
        a.put(id(i, (int)k), w, yaw);
        a.pose = p.pose;
        q.met[k] = 0;
      }
      if (!a.on) continue;
      a.step(dt);
      if (d > 30) q.met[k] = 0;
      if (d < 7 && !p.pose) a.face = atan2f(hero.p.z - a.p.z, hero.p.x - a.p.x);
      if (d > 4.5f || q.met[k] || hero.mode == PM_CAR || missions.cur >= 0 || !gDash.line.empty()) continue;
      q.met[k] = 1;
      const char *say = nullptr;
      for (auto &g : p.greet)
        if (g.only.ok(q.m)) say = g.text;
      if (say && !gives) gDash.talk(p.name, say);
    }
    for (int k = 0; k < 4; k++) {
      Missions::Slot &h = q.car[k];
      const auto live = [](const Missions::Slot &o) { return o.i >= 0 && cars.v[o.i].on && cars.v[o.i].gen == o.gen ? &cars.v[o.i] : nullptr; };
      Vehicle *v = live(h);
      const tale::Car *w = carOf(s, k, q.m);
      if (v && v->id == hero.veh) {  // a chapter may end at its wheel: he has taken it once he drives off
        if (len(flat(v->p - q.stood[k])) > 40) v->mission = false, q.took[k] = h, h = Missions::Slot(), karma.add(-3, "Took a car from people who trust you");
        continue;
      }
      if (v) v->locked = true;
      if (h.i >= 0 && !v) h.i = -1;
      if (v && (len(flat(v->p - hero.p)) > 170 || (!w && len(flat(v->p - hero.p)) > 60))) cars.remove(v->id), h = Missions::Slot(), v = nullptr;
      if (v || !w) continue;
      const vec3 p = w->at.at();
      if (len(flat(p - hero.p)) > 130 || len(flat(p - hero.p)) < 20 || !Driver::loaded(p)) continue;
      if (const Vehicle *t = live(q.took[k]); t && (t->id == hero.veh || len(flat(t->p - hero.p)) < 170)) continue;
      if (std::any_of(std::begin(cars.v), std::end(cars.v), [&](const Vehicle &c) { return c.on && len(c.p - p) < (c.id == hero.veh || c.his ? 6 : c.mission ? 2.2f : 0); })) continue;
      h = spawn(*w), q.took[k] = Missions::Slot(), q.stood[k] = p;
    }
  }
  static Missions::Slot spawn(const tale::Car &w) {
    float yaw;
    const vec3 p = onLand(w.at.at(&yaw));
    for (auto &c : cars.v)
      if (c.on && c.id != hero.veh && !c.mission && !c.his && len(c.p - p) < VEH[w.kind].half.x + c.s().half.x + .4f) cars.remove(c.id);
    const int i = cars.spawn(w.kind, p, yaw, VM_PARKED, rgb(w.col));
    if (i < 0) return {};
    w.letter(cars.v[i]);
    cars.v[i].mission = true, cars.v[i].health = w.health, cars.v[i].locked = true;
    Missions::Slot s;
    s.i = i, s.gen = cars.v[i].gen;
    return s;
  }
  tale::Spot giver(int i) const {
    const tale::Chapter *c = next(i);
    return !c ? tale::Spot() : !c->at.none() ? c->at : c->who >= 0 ? book()[i]->who[c->who].at : tale::Spot();
  }
  bool ready(int i) const {
    const tale::Chapter *c = next(i);
    return c && c->when.now(all_[i].m);
  }
  int left(int i) const {  // minutes until it goes on, below 0: not by waiting
    const State &q = all_[i];
    const tale::Chapter *c = next(i);
    if (!c) return -1;
    if (ready(i)) return 0;
    const long k = ((gEnv.day * 24L + (int)gEnv.hour) * 64 + q.m.n) * 16 + skyOption() * 4 + gear.on(Gear::ROSE) * 2 + (karma.v >= c->when.low && karma.v <= c->when.high);
    if (k != q.asked) q.asked = k, q.waits = c->when.minutes(q.m, 370) + (int)(fmodf(gEnv.hour, 1) * 60);
    return q.waits - (int)(fmodf(gEnv.hour, 1) * 60);
  }
  std::string why(int i) const { return next(i)->when.why(all_[i].m, left(i)); }
  // Until the next chapter of story i in one go, offered on the page: he shall not have to look for a bed first.
  bool far_(int i) const { return !running(i) && !ready(i) && left(i) > 120; }
  static bool gone(const Vehicle &v) { return v.wrecked || v.health <= 0 || v.wetT > 1.5f; }
  static const char *bar() {  // why not now
    if (missions.cur >= 0) return "Finish the job first";
    if (hero.heat > 0) return "Not with the police behind you";
    if (speedway.signedIn) return "Not before the race is over";
    return hero.dead || hero.busted || hero.mode == PM_RIDE || hero.mode == PM_SWIM || hero.mode == PM_SPORT ? "Not just now" : nullptr;
  }
  bool sure = false;
  static std::string span(int min) {
    const int d = std::max(1, (min + 720) / 1440);
    return min < 20 * 60 ? "Some hours go by" : d == 1 ? "A day goes by" : d < 14 ? fmt("%d days go by", d) : d < 60 ? fmt("%d weeks go by", (d + 3) / 7) : fmt("%d months go by", (d + 15) / 30);
  }
  // Every tick, before the shops: at the side of somebody of a story E is for him.
  void step(float dt);
  void offer(int i);
  void begin(int i, bool again = false);
  void retry();
  void leave();
  void finish();
  void stop();  // whatever has ended it: nothing stays behind
  void play(float dt);
  void idle(float dt);
  void draw(MB &b, const Snap &s, const View &v);
  void card(bool help);

  // ---- the page ----
  int row = 0;
  std::vector<int> rows() const {  // what he is in first, then what waits, then what is over
    std::vector<int> o;
    for (int k = 0; k < 4; k++)
      for (int i = 0; i < (int)all_.size(); i++) {
        const tale::Memory &m = all_[i].m;
        const int r = running(i) ? 0 : m.over() ? 3 : m.n ? 1 : 2;
        if (r == k) o.push_back(i);
      }
    return o;
  }
  bool running(int i) const;
  int open_() const {
    int n = 0;
    for (int i = 0; i < (int)all_.size(); i++) n += !all_[i].m.over();
    return n;
  }
  bool steer(int dy, bool ok, bool esc, int hit, int over);  // true: back to the street
  template <class F>
  void page(float x, float y, float w, float h, F &&spot) const;
};
static Stories stories;

namespace tale {
// The chapter that runs. Missions::st is the step it is at; everything here goes when it ends.
struct Run {
  int s, c;  // story, chapter
  const Story &story;
  const Chapter &ch;
  Memory m;  // a copy: only a chapter that is finished is remembered
  int at = -1;
  float t = 0, clock = -1, hp0 = 1, calm = 1, awayT = 0, still = 0, seekT = 0, heldT = 0;
  int lone = -1;       // who sat beside him before a second try, and has no car to sit in now
  int pass = -1;       // who sits beside him, and in which car
  Missions::Slot in;
  bool asks = false, yes = false;  // E is for the story just now; and he has pressed it
  Spot spot[8];        // where put() wants them, none: their own place
  bool away[8] = {};   // gone, or at the wheel of a car
  float seenT = 0, waitT = 0;
  int waits = 0;
  size_t k = 0;        // of the way of who is followed
  int opt = 0;
  bool rode[4] = {};    // has been in that car
  Missions::Slot was[4];  // the cars of the chapter: missions.h has forgotten them when it fails
  bool well = false;      // it is finished
  bool hook = false;   // the strap holds
  float strap = 1, pull = 0;
  int snaps = 0;
  std::vector<std::pair<int, vec3>> down;  // things that lie about
  Mark mark;
  Run(int s_, const Memory &m_) : s(s_), c(m_.n), story(*all()[s_]), ch(all()[s_]->chapter[m_.n]), m(m_) {}
  // ---- for the functions of until() and stays ----
  int id(int who) const { return Stories::id(s, who); }
  const char *name(int who) const { return who < 0 ? "YOU" : story.who[who].name; }
  CastMember *person(int who) { return who >= 0 && missions.act[who].on ? &missions.act[who] : nullptr; }
  Vehicle *car(int slot) { return slot >= 0 ? missions.veh(slot) : nullptr; }
  bool ask(const std::string &what) {  // shows "E: what"; true when he does it
    asks = true;
    gDash.own("E: " + what);
    return yes ? yes = false, true : false;
  }
  // What is paid or thanked for once in a chapter, also when he leaves it and begins again. finish() forgets it.
  std::string onceKey(const std::string &what) const { return std::string("paid-") + ch.key + "-" + what; }
  bool paid(const std::string &what) const { return stories.all_[s].m.get(onceKey(what).c_str()); }
  void pays(const std::string &what) { stories.all_[s].m.set(onceKey(what), 1), stories.changes++; }
  std::string choice(int i) const { return std::to_string(at) + "-" + std::to_string(i); }
  bool dear(const Step &q, int i) const { return q.pick[i].cost > hero.cash && !paid(choice(i)); }
  void say(int who, const std::string &text) {
    gDash.talk(name(who), text, 0, who >= 0 && !story.who[who].look ? id(who) : -1);
  }
  void fail(const std::string &why) { missions.fail(why); }
  Vehicle *his() const { return missions.mine(); }

  bool miss(const char *note, const std::string &why) {  // true: it goes on
    if (note) return m.set(note, 1), true;
    return fail(why), false;
  }
  Spot home(int who) const { return !spot[who].none() ? spot[who] : who == ch.who && !ch.at.none() ? ch.at : story.who[who].at; }
  void place(int who, const Spot &p) {
    float yaw;
    const vec3 w = p.at(&yaw);
    CastMember &a = missions.act[who];
    spot[who] = p, away[who] = false;
    if (a.on && len(flat(a.p - hero.p)) < 60 && len(flat(a.p - w)) < 60) return a.walk(land(p));
    a.on = false;  // people() has him there when the player comes
  }
  bool stand(int who) {
    const Spot p = home(who);
    if (p.none() || !story.who[who].look || len(flat(p.at() - hero.p)) > 110 || !Driver::loaded(p.at())) return false;
    float yaw;
    const vec3 w = p.at(&yaw);
    missions.act[who].put(id(who), w, yaw);
    return true;
  }
  bool there(int who) {  // brings him when he should be there and is not
    return missions.act[who].on || who == pass || (away[who] = false, stand(who));
  }
  // Whoever has a part in a step to come stands at his place before the player is there.
  void people(float dt) {
    for (int w = 0; w < (int)story.who.size() && w < 8; w++) {
      if (missions.act[w].on || w == pass || away[w] || home(w).none()) continue;
      bool part = !spot[w].none();
      for (size_t i = std::max(0, at); i < ch.step.size() && !part; i++) part = ch.step[i].who == w && ch.step[i].only.ok(m);
      const vec3 e = flat(home(w).at() - hero.p);
      if (!part || len(e) > 110 || (len(e) < 40 && dot(norm(e), hero.look) > .3f && (seenT += dt) < 2)) continue;
      if (stand(w)) seenT = 0;
    }
  }
  void getIn(int who, Vehicle &c) {
    CastMember &a = missions.act[who];
    pass = who, in.i = c.id, in.gen = c.gen, awayT = 0;
    fareIn(c.gen, a.look, c.kind == VK_MINIVAN);
    a.on = false;
    snd.play(SX_DOOR);
  }
  void getOut() {
    if (pass < 0) return;
    CastMember &a = missions.act[pass];
    if (in.i >= 0 && cars.v[in.i].on && cars.v[in.i].gen == in.gen) {
      const Vehicle &c = cars.v[in.i];
      a.step_out(c.at({-.2f, 0, c.s().half.z + .7f}) + vec3{0, .4f, 0}, c.yaw());
      snd.play(SX_DOOR);
    }
    fareOut();
    pass = -1;
  }
  void cars_() {  // those of the chapter that are not there yet
    for (int k = 0; k < 4; k++) {
      const Car *q = Stories::carOf(story, k, m);
      if (!q || missions.car[k].i >= 0 || len(flat(q->at.at() - hero.p)) > 130 || !Driver::loaded(q->at.at())) continue;
      missions.car[k] = Stories::spawn(*q);
      if (Vehicle *v = missions.veh(k)) v->locked = false;
    }
  }
  void keep() {
    mark = Mark();
    mark.at = at, mark.pass = pass >= 0 ? pass : lone, mark.p = hero.p, mark.yaw = hero.yaw, mark.m = m, mark.down = down;
    std::copy(spot, spot + 8, mark.spot), std::copy(away, away + 8, mark.away);
    for (int k = 0; k < 4; k++)
      if (const Vehicle *v = missions.veh(k)) {
        mark.car[k] = {true, v->p, v->yaw(), v->health};
        if (hero.riding() && hero.veh == v->id) mark.on = k;
      }
    for (int k = 0; k < 8; k++) mark.who[k] = {missions.act[k].on, missions.act[k].p, missions.act[k].yaw, 1, missions.act[k].pose};
  }
  void back() {  // to the mark, in the dark
    m = mark.m, down = mark.down;
    std::copy(mark.spot, mark.spot + 8, spot), std::copy(mark.away, mark.away + 8, away);
    W.stream(mark.p, {0, 0, 0}, true);
    player.toFoot(Player::freeNear(onLand(mark.p + vec3{0, .3f, 0}), mark.p.y + 1), mark.yaw);
    for (int k = 0; k < 4; k++) {
      if (!mark.car[k].has) continue;
      const Car *q = Stories::carOf(story, k, m);
      if (!q) continue;
      const vec3 p = mark.car[k].p;
      for (auto &c : ::cars.v)
        if (c.on && c.id != hero.veh && len(flat(c.p - p)) < VEH[q->kind].half.x + c.s().half.x) ::cars.remove(c.id);
      const int i = ::cars.spawn(q->kind, p + vec3{0, .1f, 0}, mark.car[k].yaw, VM_PARKED, rgb(q->col));
      if (i < 0) continue;
      q->letter(::cars.v[i]);
      ::cars.v[i].mission = true, ::cars.v[i].health = std::max(std::min(q->health, .8f), mark.car[k].health);
      missions.car[k].i = i, missions.car[k].gen = ::cars.v[i].gen;
    }
    for (int k = 0; k < (int)story.who.size(); k++)
      if (mark.who[k].has) missions.act[k].put(id(k), mark.who[k].p + vec3{0, .3f, 0}, mark.who[k].yaw), missions.act[k].pose = mark.who[k].pose;
    if (mark.on >= 0 && car(mark.on)) player.enter(missions.car[mark.on].i);
    if (mark.pass >= 0) {
      Vehicle *v = mark.on >= 0 ? car(mark.on) : nullptr;
      if (!v) lone = mark.pass;
      if (!v) return missions.act[mark.pass].put(id(mark.pass), Player::freeNear(hero.p + yawDir(hero.yaw) * 1.5f, hero.p.y + 1), hero.yaw + PI);  // the car was his own: play() has him picked up again first
      missions.act[mark.pass].put(id(mark.pass), v->p, 0);
      getIn(mark.pass, *v);
    }
    hero.heat = 0;
    mcam.yaw = cam.yaw = hero.yaw;
  }

  // ---- the steps ----
  void start(const Step &q) {
    t = 0, still = seekT = heldT = 0, k = 0, opt = 0;
    clock = q.secs > 0 && q.kind != Step::PASS ? q.secs : -1;
    calm = q.full, waitT = 0;
    if (q.kind == Step::GO || q.kind == Step::DRIVE || q.kind == Step::TAKE || q.kind == Step::GIVE || q.kind == Step::FIND || q.kind == Step::FOLLOW || q.kind == Step::TOW || q.kind == Step::RIDE || q.kind == Step::HOLD || q.kind == Step::STILL) keep();
    const Vehicle *v = q.slot >= 0 ? car(q.slot) : his();
    hp0 = v ? v->health : 1;
    if (q.careful) gigs.feelStart();
    if (q.kind == Step::TOW) hook = false, strap = 1, pull = 0;
    if (q.kind == Step::CHOOSE)
      for (bool rich : {true, false}) {  // the first he can take
        for (opt = 0; opt < (int)q.pick.size() && (!q.pick[opt].only.ok(m) || (rich && dear(q, opt))); opt++) {}
        if (opt < (int)q.pick.size()) break;
      }
  }
  // What is watched on the way. False: it is over.
  bool watch(const Step &q, float dt) {
    if (!q.words.empty() && t >= q.wordT && t - dt < q.wordT)
      for (auto &l : q.words)
        if (l.only.ok(m)) say(l.who, l.text);
    if (clock >= 0) {
      clock -= dt, gDash.timer = std::max(0.f, clock);
      if (clock < 0) {
        clock = -1;
        if (!miss(q.late, "Too late")) return false;
      }
    }
    if (q.hurt > 0) {
      const Vehicle *v = q.slot >= 0 ? car(q.slot) : his();
      if (v) {
        if (v->health > hp0) hp0 = v->health;
        const float left = 1 - (hp0 - v->health) / q.hurt;
        gDash.meter = sat(left), gDash.meterName = "THE CAR";
        if (left <= 0 && !(q.knock && m.get(q.knock)) && !miss(q.knock, "Too many dents")) return false;
      }
    }
    if (q.careful) {
      float bad;
      const int f = gigs.feel(dt, bad);
      if (f & 1 && gigs.knockT <= 0) calm -= .2f + std::min(.6f, bad), gigs.knockT = 1;
      else if (f & 2 && gigs.knockT <= 0) calm -= .08f;
      gigs.knockT = std::max(0.f, gigs.knockT - dt);
      gDash.meter = sat(calm), gDash.meterName = q.careful;
      if (calm <= 0 && !(q.knock && m.get(q.knock)) && !miss(q.knock, "Not like that")) return false;
    }
    return true;
  }
  bool afoot() const { return hero.mode == PM_FOOT || (hero.mode == PM_BOARD && sk8.st == SK_GROUND); }
  bool wheelOf(int slot) {
    if (!missions.atWheel(slot, rode[slot] || !car(slot) ? "Get back in the car" : ("Get in the " + std::string(car(slot)->s().name)).c_str())) return false;
    return rode[slot] = true;
  }
  bool stands(vec3 p, float R) const { return near2(p, hero.p, R, 4) && len(flat(hero.v)) < 1.2f; }
  vec3 land(const Spot &p) const { return Driver::loaded(p.at()) ? onLand(p.at()) : p.at(); }
  bool tick(const Step &q, float dt) {  // true: on to the next
    if (!watch(q, dt)) return false;
    switch (q.kind) {
      case Step::TALK: {
        if (q.who == NOBODY) return true;
        const bool beside = pass == q.who;
        if (!there(q.who)) {
          missions.goal(home(q.who).at(), q.task.empty() ? std::string("Go and see ") + name(q.who) : q.task);
          return false;
        }
        CastMember &a = missions.act[q.who];
        if (!beside) {
          if (still > 0) return still == 2;
          const float d = len(flat(a.p - hero.p));
          if (d < 9 && !q.bench) a.face = atan2f(hero.p.z - a.p.z, hero.p.x - a.p.x);
          if (!near2(a.p, hero.p, hero.riding() ? 6.f : 2.6f, 3) || len(flat(hero.v)) > (hero.riding() ? 1.f : 5.f) || !(afoot() || hero.riding())) {
            missions.goal(a.p, q.task.empty() ? std::string("Talk to ") + name(q.who) : q.task, .9f);
            return false;
          }
        }
        std::vector<Missions::Beat> b;
        for (auto &l : q.line)
          if (l.only.ok(m)) b.push_back({id(l.who), l.text, q.bench});
        if (beside || b.empty()) {
          for (auto &l : b) gDash.talk(castName(l.who), l.text);
          return true;
        }
        still = 1;
        missions.talk(q.who, std::move(b), [] { if (stories.run_) stories.run_->still = 2; });
        return false;
      }
      case Step::SAY:
        for (auto &l : q.line)
          if (l.only.ok(m)) say(l.who, l.text);
        return true;
      case Step::GO:
        missions.goal(land(q.to), q.task, std::min(q.R, 3.f));
        return near2(land(q.to), hero.p, q.R, 5) && (!q.foot || afoot());
      case Step::DRIVE:
        if (q.slot >= 0 && !wheelOf(q.slot)) return false;
        if (q.slot < 0 && !his()) return gDash.task = "Get back in a car", gDash.goalOn = true, gDash.goal = q.to.at(), false;
        missions.goal(land(q.to), q.task, 3);
        if (!near2(land(q.to), hero.p, q.R, 5)) return false;
        if (len(hero.v) > 1.2f) return gDash.hint("Stop here", .2f), false;
        return true;
      case Step::TAKE: {
        const vec3 p = land(q.to);
        missions.goal(p, q.task, .8f);
        if (!near2(p, hero.p, 2.2f, 3)) return false;
        if (!afoot()) return gDash.hint("Get out for that", .2f), false;
        if (!ask("take " + q.word)) return false;
        snd.play(SX_CATCH, .7f);
        return true;
      }
      case Step::GIVE: {
        if (q.who >= 0 && !there(q.who)) return missions.goal(home(q.who).at(), q.task), false;
        const vec3 p = q.who >= 0 ? missions.act[q.who].p : land(q.to);
        missions.goal(p, q.task, .8f);
        if (q.who >= 0 && near2(p, hero.p, 8)) missions.act[q.who].face = atan2f(hero.p.z - p.z, hero.p.x - p.x);
        if (!near2(p, hero.p, 2.4f, 3)) return false;
        if (!afoot()) return gDash.hint("Get out for that", .2f), false;
        if (!ask(q.who >= 0 ? "hand over " + q.word : "put down " + q.word)) return false;
        if (q.who < 0 && q.thing) down.push_back({q.thing, p});
        snd.play(SX_CATCH, .6f, 0, .9f);
        return true;
      }
      case Step::FIND: {
        vec3 p = q.to.at(), mid = p;
        if (q.slot >= 0) {
          const Vehicle *v = car(q.slot);
          p = v ? v->p + vec3{0, .8f, 0} : vec3{0, -1e5f, 0};
        } else
          p = land(q.to) + vec3{0, .4f, 0};
        const bool in_ = len(flat(mid - hero.p)) < q.far_, tell = seekT > 150;
        if (q.slot < 0 && !in_) mid = p + norm(flat(hero.p - p)) * (q.far_ * .8f);  // where the circle begins: the middle would give it away
        in_ && !tell ? missions.noGoal(q.task) : missions.goal(tell && q.slot < 0 ? p : mid, q.task, tell ? 1.f : 6.f, tell);
        if (in_) seekT += dt;
        if (q.hint && seekT - dt < 45 && seekT >= 45) gDash.hint(q.hint, 7);
        const vec3 e = Missions::game_head(), w = p - e;
        const float d = len(w);
        const bool sees = d < q.R + (q.slot >= 0 ? 5 : 0) && (d < 2.5f || (dot(w / std::max(d, .01f), norm(hero.look)) > .80f && W.ray(e, w / d, d, true) > d - (q.slot >= 0 ? 2.6f : 1.f)));
        still = sees ? still + dt : 0;
        if (still < .5f) return false;
        snd.play(SX_CHECKPOINT, .5f);
        return true;
      }
      case Step::FOLLOW: return q.slot >= 0 ? chase(q, dt) : along(q, dt);
      case Step::TOW: return towing(q, dt);
      case Step::WAIT: {
        if (q.when.now(m)) return true;
        if ((waitT -= dt) <= 0) waitT = 1, waits = q.when.minutes(m, 2);
        const int min = waits;
        missions.noGoal(q.task + (min > 0 ? "" : ". " + q.when.why(m)));
        if (min <= 0 || !afoot() || hero.heat > 0 || !ask("wait until " + Env::clock(gEnv.hour + min / 60.f))) return false;
        places.dip([min] { clockOn(min + 1); });
        return false;
      }
      case Step::CHOOSE:
        if (opt >= (int)q.pick.size()) return true;
        if (gigs.inBook()) return false;  // Let him finish his text before asking.
        gigs.row.clear();
        missions.own = true, asks = true;
        gDash.task = q.task;
        if (Vehicle *v = his()) v->v *= .97f;
        for (int d = gKeys.dy ? gKeys.dy : gKeys.retry.hit ? 1 : 0; d;) {
          gKeys.retry = false;
          opt = (opt + d + (int)q.pick.size()) % (int)q.pick.size();
          if (q.pick[opt].only.ok(m)) d = 0, snd.play(SX_CLICK, .4f, 0, 1.6f);
        }
        if (!yes || t < .6f) return yes = false, false;  // E alone: SPACE goes on with the talk before it and would choose unread
        yes = false;
        if (const tale::Option &o = q.pick[opt]; (o.cost > 0 || o.karma) && !paid(choice(opt))) {
          if (o.cost > 0 && !places.spend(o.cost)) return false;  // it says what he has
          pays(choice(opt));
          if (o.karma) ::karma.add(o.karma, "What you decided");
        }
        missions.own = false;
        if (q.pick[opt].note) m.set(q.pick[opt].note, q.pick[opt].value);
        snd.play(SX_CLICK, .6f, 0, 1.2f);
        return true;
      case Step::HOLD: {
        const vec3 p = land(q.to);
        missions.goal(p, q.task, .8f);
        if (!near2(p, hero.p, q.R, 3)) return false;
        if (!afoot()) return gDash.hint("Get out for that", .2f), false;
        asks = true, yes = false;
        gDash.own("Hold E: " + q.word);
        gDash.meter = sat(still / q.pace), gDash.meterName = plainly(q.word);
        if (!gKeys.held || len(flat(hero.v)) > .8f) return false;
        if (fmodf(still, .9f) < dt) snd.play(q.noise, .5f);
        return (still += dt) >= q.pace;
      }
      case Step::STILL: {
        const vec3 p = land(q.to);
        missions.goal(p, q.task, 1);
        const bool here = near2(p, hero.p, q.R, 4), quiet = here && len(flat(hero.v)) < .25f;
        still = quiet ? still + dt : std::max(0.f, still - dt * 2);
        if (here) gDash.meter = sat(still / q.pace), gDash.meterName = q.word;
        return still >= q.pace;
      }
      case Step::PUT: place(q.who, q.to); return true;
      case Step::WALK:
        if (there(q.who)) missions.act[q.who].walk(land(q.to), q.pace, q.gone);
        spot[q.who] = q.to, away[q.who] = q.gone;
        return true;
      case Step::RIDE: {
        if (pass == q.who) return true;
        if (!there(q.who)) return missions.goal(home(q.who).at(), q.task), false;
        CastMember &a = missions.act[q.who];
        Vehicle *v = his();
        if (q.slot >= 0 && !wheelOf(q.slot)) return false;
        if (!v || v->s().cls != VC_CAR || v->s().seats < 2) return missions.noGoal(std::string("Get a car with a seat for ") + name(q.who)), false;
        missions.goal(a.p, q.task.empty() ? std::string("Pick up ") + name(q.who) : q.task, 1);
        if (len(flat(a.p - v->p)) > 14 || len(v->v) > 1.2f) return still = 0, false;
        const vec3 l = v->local(a.p);
        a.walk(v->at({-.3f, 0, (l.z > 0 ? 1.f : -1.f) * (v->s().half.z + .6f)}), 2.2f);
        if ((still += dt) < 9 && (fabsf(l.z) > v->s().half.z + 1.3f || fabsf(l.x) > v->s().half.x + .3f)) return false;
        return getIn(q.who, *v), true;
      }
      case Step::OUT: getOut(); return true;
      case Step::PASS:
        if (still == 0) still = 1, places.dip([min = q.secs] { clockOn((int)min); if (stories.run_) stories.run_->still = 2; });
        if (still < 2) return places.dipT < 0 && t > 2;  // somebody else had the dark just then
        if (!q.word.empty()) gDash.say(Env::clock(gEnv.hour), q.word, Stories::COL, 3);
        return true;
      case Step::SEAT:
        if (still == 0) still = 1, places.dip([this_ = this, &q] { if (stories.run_ == this_) this_->reseat(q); });
        return still == 2;
      case Step::DO: 
        if (!q.task.empty()) missions.noGoal(q.task);
        return !q.each || q.each(*this, dt);
    }
    return true;
  }
  void reseat(const Step &q) {
    still = 2;
    Vehicle *v = car(q.slot);
    if (!v) return;
    if (hero.veh == v->id) player.toFoot(Player::freeNear(v->at({0, .3f, -v->s().half.z - 1}), v->p.y + 1), hero.yaw);
    float yaw;
    v->p = onLand(q.to.at(&yaw)) + vec3{0, .05f, 0}, v->q = qaxis({0, 1, 0}, -yaw), v->v = v->w = {0, 0, 0};
    v->mode = VM_PARKED, v->driver = DR_NONE;
  }
  bool along(const Step &q, float dt) {  // behind somebody on foot
    if (!there(q.who)) return missions.goal(home(q.who).at(), q.task), false;
    CastMember &a = missions.act[q.who];
    const float d = len(flat(a.p - hero.p));
    gDash.task = q.task, gDash.goalOn = true, gDash.goal = a.p, gDash.blip(a.p, 0xffd040, BI_GOAL, true);
    still = d > q.far_ ? still + dt : 0;
    if (still > 15) return fail(std::string("You lost ") + name(q.who)), false;
    if (k >= q.way.size()) return d < 6;
    const vec3 w = land(q.way[k]);
    if (len(flat(w - a.p)) < 1.2f) return k++, false;
    if (d > 11) a.walk(a.p), a.face = atan2f(hero.p.z - a.p.z, hero.p.x - a.p.x);
    else if (d < 8 || !a.there()) a.walk(w, q.pace);
    return false;
  }
  bool chase(const Step &q, float dt) {
    Vehicle *v = car(q.slot);
    if (!v) return missions.lost(q.slot) ? fail("The car is gone"), false : (missions.goal(carAt(q.slot), q.task), false);
    if (v->wrecked) return fail("That car goes nowhere now"), false;
    if (k >= q.way.size()) return true;
    if (v->driver == DR_NONE) v->driver = DR_RACER, v->engine = true, wheel(q.slot, q.who);
    const float d = len(flat(v->p - hero.p));
    vec3 w = q.way[k].at(), n = k + 1 < q.way.size() ? flat(q.way[k + 1].at() - w) : vec3{0, 0, 0};
    const float ease = q.near_ > 0 ? 1 : clampf(1.3f - d / 130, .35f, 1);  // one who leads the way waits, one who is shadowed does not
    missions.drv[q.slot].drive(*v, w, len(n) > 1 ? norm(n) * 5 : n, q.pace * ease, false, dt);
    if (fabsf(v->speed()) < .8f && !missions.drv[q.slot].ghost) {  // Driver frees one that is far off; this one stands beside the player
      const float was = heldT;
      heldT += dt;
      if (was < 14 && heldT >= 14) snd.play(SX_HORN, .4f, 0, 1.1f);
      if (heldT > 36) {  // longer than any red light
        heldT = 0;
        const auto r = gMap.route(v->p, w, v->fwd());
        float go_ = 14;
        for (size_t i = 1; i < r.size(); i++)
          if ((go_ -= len(r[i] - r[i - 1])) < 0) {
            bool room = true;
            for (auto &o : ::cars.v) room &= !o.on || o.id == v->id || len(o.p - r[i]) > 5.5f;
            if (!room) continue;
            const vec3 e = norm(flat(r[i] - r[i - 1]));
            v->p = r[i] + vec3{0, .1f, 0}, v->q = qaxis({0, 1, 0}, -atan2f(e.z, e.x)), v->v = e * 3.f, v->w = {0, 0, 0};
            missions.drv[q.slot] = Driver();
            break;
          }
      }
    } else
      heldT = 0;
    if (near2(w, v->p, 12, 8) && ++k == q.way.size()) return v->in = VehCtl(), v->in.brk = 1, v->driver = DR_NONE, true;
    gDash.task = q.task, gDash.goalOn = true, gDash.goal = v->p, gDash.blip(v->p, 0xffd040, BI_GOAL, true);
    awayT = d > q.far_ ? awayT + dt : 0;
    if (awayT > 8) return fail("You lost sight of the car"), false;
    if (q.near_ > 0) {
      const bool seen = d < q.near_ && len(v->v) > 1 && t > 12;  // he lets him get away first
      still = clampf(still + (seen ? dt / 7 : -dt / 14), 0, 1);
      gDash.meter = still, gDash.meterName = "NOTICED";
      if (still >= 1 && !(q.knock && m.get(q.knock)) && !miss(q.knock, "You were noticed")) return false;
    }
    return false;
  }
  vec3 carAt(int slot) const {
    const Car *q = Stories::carOf(story, slot, m);
    return q ? q->at.at() : hero.p;
  }
  void wheel(int slot, int who) {  // who is seen driving it
    if (who < 0 || !car(slot) || !story.who[who].look) return;
    gHelm.push_back({car(slot)->gen, castLook(id(who))});
    if (gHelm.size() > 8) gHelm.erase(gHelm.begin());
    missions.act[who].on = false, away[who] = true;
  }
  // The strap: it only pulls, and a hard jerk opens it. Who steers the other car keeps its nose behind the hook and brakes when the strap goes slack.
  static constexpr float STRAP = 4.5f;
  vec3 hooks[2];
  bool towing(const Step &q, float dt) {
    Vehicle *v = car(q.slot);
    if (!v) return missions.lost(q.slot) ? fail("The car is gone"), false : (missions.goal(carAt(q.slot), q.task), false);
    if (v->wrecked) return fail("There is nothing left to tow"), false;
    if (v->id == hero.veh) return missions.noGoal("Not that one. It does not run. Take another car"), false;
    Vehicle *a = his();
    if (a && a->s().cls != VC_CAR) a = nullptr;
    const vec3 nose = v->at({v->s().half.x, .45f, 0});
    if (!hook) {
      gDash.goalOn = true, gDash.goal = nose, gDash.task = a ? "Back up to the nose of the car, tail first" : "Get something with an engine and a hook";
      gDash.blip(nose, 0xffd040, BI_GOAL, true);
      beacons.add(onLand(v->at({v->s().half.x + 2.5f, .5f, 0})), 1, 0xffc030);
      if (!a) return false;
      const vec3 tail = a->at({-a->s().half.x, .45f, 0});
      if (len(tail - nose) > STRAP - .2f) return false;
      if (v->local(tail).x < v->s().half.x - .2f || dot(a->fwd(), v->fwd()) < .3f) return gDash.hint("Tail to nose, both facing the same way", .2f), false;
      if (len(a->v) > .8f) return gDash.hint("Stop there", .2f), false;
      if (!ask("hook up the strap")) return false;
      hook = true, pull = 0;
      snd.play(SX_CLANK, .6f);
      v->mode = VM_SIM, v->driver = DR_RACER, v->idle = 0;
      wheel(q.slot, q.who);
      return false;
    }
    if (!a) {
      v->in = VehCtl(), v->in.brk = 1;
      if (v->speed() < .3f) v->in.brk = 0, v->in.hand = true;
      hooks[0] = hooks[1] = nose;
      missions.noGoal("Get back in, the other car hangs on your strap");
      if (hero.veh < 0 && len(flat(hero.p - v->p)) > 120) return fail("The car stood in the road until somebody took it away"), false;
      return false;
    }
    const vec3 tail = a->at({-a->s().half.x, .45f, 0}), g = nose - tail;
    const float d = len(g), ext = d - STRAP;
    const vec3 n = g / std::max(d, .01f);
    const vec3 arm = flat(nose - v->p);  // the strap pulls at the nose: it turns the car as well
    const float bend = cross(arm, n).y, k2 = (v->s().half.x * v->s().half.x + v->s().half.z * v->s().half.z) / 3;
    const float open = dot(v->v + cross(vec3{0, v->w.y, 0}, arm) - a->v, n), ma = a->s().mass, mb = v->s().mass;
    hooks[0] = tail, hooks[1] = nose;
    v->in = VehCtl(), v->mode = VM_SIM;
    const vec3 l = v->local(tail);
    v->in.steer = clampf(atan2f(l.z, std::max(l.x, .5f)) * 1.8f, -1, 1);
    if (v->speed() > .3f && a->speed() > -.5f) {  // he sees the brake lights, and what is left between them
      if (a->in.brk > .1f && ext < .1f) v->in.brk = a->in.brk;
      if (ext < -.3f && open < -.1f) v->in.brk = std::max(v->in.brk, clampf(open * open / std::max(.25f, d - 1.2f) / 7 + .08f, 0, 1));
    }
    if (len(a->v) < .3f && v->speed() < .3f) v->in.hand = true;
    float now_ = 0;
    if (ext > 0) {
      const float dv = std::max(0.f, open + std::min(ext * 5, 1.5f)) * std::min(1.f, 14 * dt);
      const float J = dv / (1 / ma + (1 + bend * bend / k2) / mb);
      v->v -= n * (J / mb), a->v += n * (J / ma), v->w.y -= bend * J / mb / k2;
      v->idle = 0;
      now_ = std::max(open, 0.f);
      strap = now_ > 1.8f ? strap - (now_ - 1.4f) * dt * 4 : std::min(1.f, strap + .008f * dt);  // a jerk; who pulls steadily for two minutes has made up for it
    }
    pull = damp(pull, now_, 8, dt);
    gDash.meter = sat(strap), gDash.meterName = "THE STRAP";
    if (strap <= 0 || d > STRAP + 3) {
      hook = false, strap = 1, snaps++;
      m.set("snaps", snaps);
      snd.play(SX_CLANK, .9f, 0, .7f);
      v->driver = DR_NONE;
      say(q.who, snaps > 1 ? "There it goes again. Gently, like a full cup of tea." : "Strap's off! Start slower. Back up and we hook it again.");
      return false;
    }
    missions.goal(land(q.to), q.task, 3);
    if (!near2(land(q.to), hero.p, q.R, 5)) return false;
    if (len(a->v) > 1 || v->speed() > 1) return gDash.hint("Stop here, slowly", .2f), false;
    hook = false;
    v->in = VehCtl(), v->driver = DR_NONE;
    if (q.who >= 0) missions.act[q.who].put(id(q.who), v->at({0, .4f, -v->s().half.z - .7f}), v->yaw()), away[q.who] = false;
    return true;
  }
};
static const char *THING[] = {"", "BOX", "TOOLBOX", "WHEEL", "BAG", "LETTER", "CAN", "RADIO", "ENGINE", "PLANT"};
static void drawThing(MB &b, int k, vec3 p) {
  b.X = mTrans(p);
  switch (k) {
    case BOX:
      b.st = S(0xb08a5a, M_PLAIN, .9f), b.box({0, .17f, 0}, {.24f, .17f, .19f});
      b.st = S(0xd8c8a0, M_PLAIN, .5f), b.box({0, .342f, 0}, {.24f, .003f, .03f});
      break;
    case TOOLBOX:
      b.st = S(0xa82820, M_METAL, .4f), b.box({0, .12f, 0}, {.25f, .12f, .11f});
      b.st = S(0x2a2a2e, M_PLAIN, .5f), b.box({0, .28f, 0}, {.09f, .012f, .015f}), b.box({-.09f, .26f, 0}, {.012f, .03f, .012f}), b.box({.09f, .26f, 0}, {.012f, .03f, .012f});
      break;
    case WHEEL:
      b.st = S(0x1a1a1c, M_RUBBER, .9f), b.cyl({0, 0, 0}, {0, .19f, 0}, .32f, .32f, 24);
      b.st = S(0xb8bcc2, M_METAL, .3f), b.cyl({0, .17f, 0}, {0, .20f, 0}, .19f, .19f, 18);
      break;
    case BAG: b.st = S(0x3a4a34, M_CLOTH, .9f), b.box({0, .13f, 0}, {.26f, .13f, .13f}), b.box({0, .29f, 0}, {.12f, .02f, .015f}); break;
    case LETTER: b.st = S(0xf0ead8, M_PLAIN, .8f), b.box({0, .01f, 0}, {.12f, .008f, .08f}); break;
    case CAN: b.st = S(0xb02018, M_PLAIN, .5f), b.box({0, .19f, 0}, {.17f, .19f, .08f}), b.box({.02f, .41f, 0}, {.08f, .015f, .015f}); break;
    case RADIO:
      b.st = S(0x5a3a22, M_WOOD, .5f), b.box({0, .12f, 0}, {.2f, .12f, .09f});
      b.st = S(0xd8c8a0, M_PLAIN, .7f), b.box({-.05f, .12f, .092f}, {.11f, .08f, .003f});
      break;
    case ENGINE:
      b.st = S(0x4a4e52, M_METAL, .6f), b.box({0, .26f, 0}, {.30f, .20f, .2f}), b.box({0, .50f, 0}, {.27f, .05f, .12f});
      b.st = S(0x8a5a2c, M_WOOD, .9f), b.box({0, .03f, 0}, {.42f, .03f, .32f});
      break;
    case PLANT:
      b.st = S(0xa8603a, M_PLAIN, .8f), b.cyl({0, 0, 0}, {0, .2f, 0}, .10f, .14f, 14);
      b.st = S(0x3c7034, M_PLAIN, .9f), b.box({0, .34f, 0}, {.14f, .15f, .12f});
      break;
  }
  b.X = mat4();
}
}  // namespace tale

static Look storyLook(int who) {
  const int s = (who - C_STORY) / 16, k = (who - C_STORY) % 16;
  const auto &a = tale::all();
  return s < (int)a.size() && k < (int)a[s]->who.size() && a[s]->who[k].look ? outside(a[s]->who[k].look()) : skaterLook();
}
static const char *storyName(int who) {
  const int s = (who - C_STORY) / 16, k = (who - C_STORY) % 16;
  const auto &a = tale::all();
  return s < (int)a.size() && k < (int)a[s]->who.size() ? a[s]->who[k].name : "";
}
static int storyOff(vec3 door) { return stories.off(door); }

namespace tale {
static void payOnce(Run &r, long d) {
  if (const std::string k = r.choice(0); !r.paid(k) && places.spend(d)) r.pays(k);
}
}  // namespace tale
inline bool Stories::running(int i) const { return run_ && run_->s == i; }
inline void Stories::step(float dt) {
  if (run_ && missions.cur != Missions::STORY) stop();  // the police, the hospital, another game: missions.h knows, and this follows
  if (!on()) {
    for (size_t i = 0; i < all_.size(); i++) drop((int)i);
    return;
  }
  init();
  callT = std::max(0.f, callT - dt);
  for (size_t i = 0; i < all_.size(); i++)
    if (!running((int)i)) town((int)i, dt);
  if (run_) {
    missions.ask |= run_->asks;
    if (run_->asks && gKeys.act.hit && !gigs.phone()) run_->yes = true, gKeys.act = false;
    if (run_->asks || (gDash.goalOn && len(flat(gDash.goal - hero.p)) < 14)) shopping.restT = std::max(shopping.restT, .05f);  // the shop beside it sells him nothing just now
    run_->asks = false;
    return;
  }
  if (missions.cur < 0 && !hero.dead && !hero.busted && !places.busy() && !gigs.phone()) idle(dt);
}
inline void Stories::idle(float dt) {
  int near_ = -1;
  float best = 2.6f;
  for (int i = 0; i < (int)all_.size(); i++) {
    State &q = all_[i];
    const tale::Chapter *c = next(i);
    if (!c) {
      const tale::Story &s = *book()[i];
      if (s.stays && !s.who.empty() && len(flat(s.who[0].at.at() - hero.p)) < 60) {
        tale::Memory m = q.m;
        m.n = (int)s.chapter.size() - 1;  // a Run needs a chapter to hold on to
        tale::Run r(i, m);
        r.m = q.m;
        if (gKeys.act.hit) r.yes = true;
        s.stays(r);
        if (r.asks) {
          shopping.restT = std::max(shopping.restT, .05f);
          if (!r.yes) gKeys.act = false;
        }
        if (r.m.note != q.m.note) q.m.note = r.m.note, changes++;
      }
      continue;
    }
    const bool now = ready(i);
    if (now && !q.m.told && c->call && callT <= 0 && missions.callT <= 0 && missions.restT <= 0 && gDash.line.empty() && missions.awake > 60) {
      q.m.told = true, changes++, callT = 90;
      missions.phone(id(i, std::max(0, c->who)), c->call);
    }
    const tale::Spot g = giver(i);
    if (g.none() || (!now && !q.m.n && (left(i) < 0 || left(i) > 24 * 60))) continue;  // one he has not begun shows grey for the night, not for half a year
    const vec3 p = g.at();
    gDash.blip(p, now ? COL : 0x7d7488, BI_STORY, false, book()[i]->title);
    const CastMember *a = c->who >= 0 && q.stand[c->who].on ? &q.stand[c->who] : nullptr;
    const vec3 w = a ? a->p : onLand(p);
    const float d = len(flat(w - hero.p));
    if (d > 70 || !Driver::loaded(p)) continue;
    if (now && chart.shown({p, COL, BI_STORY, false, nullptr})) beacons.add(w, .8f, COL, false);
    if ((a || c->who < 0 || !book()[i]->who[c->who].look) && d < best && fabsf(w.y - hero.p.y) < 3) best = d, near_ = i;
  }
  if (near_ < 0 || (hero.mode != PM_FOOT && (hero.mode != PM_BOARD || sk8.st != SK_GROUND)) || missions.restT > 0) return;
  offer(near_);
}
inline void Stories::offer(int i) {
  const tale::Chapter &c = *next(i);
  const std::string who = c.who >= 0 ? book()[i]->who[c.who].name : "";
  shopping.restT = std::max(shopping.restT, .05f);
  if (hero.heat > 0) return gDash.own("Not with the police behind you");
  if (!ready(i)) return gDash.own(why(i) + "  (" + book()[i]->title + ")" + (far_(i) ? ".  On the page STORIES the time can go by" : ""));
  gDash.own((who.empty() ? "E: begin  (" : "E: talk to " + who + "  (") + book()[i]->title + ")");
  if (!gKeys.act) return;
  gKeys.act = false;
  begin(i);
}
inline void Stories::begin(int i, bool again) {
  State &q = all_[i];
  if (!next(i)) return;
  gigs.offer.clear(), gigs.row.clear();
  missions.sideBegin(Missions::STORY);
  missions.story = true;
  missions.rerun = false;
  missions.failT = 0;  // whatever went wrong before, T is no longer about that
  for (int k = 0; k < 4; k++) {  // cars and people are already there
    missions.car[k] = Missions::Slot();
    if (again) continue;
    missions.car[k] = q.car[k], q.car[k] = Missions::Slot();
    if (Vehicle *v = missions.veh(k)) {
      v->locked = false;
      if (gone(*v)) cars.remove(v->id), missions.car[k] = Missions::Slot();  // cars_() brings a sound one
    }
  }
  for (size_t k = 0; k < q.stand.size() && k < 8; k++) {
    if (!again && q.stand[k].on) missions.act[k] = q.stand[k], missions.act[k].pose = 0;
    q.stand[k].on = false;
  }
  delete run_;
  run_ = new tale::Run(i, q.m);
}
inline void Stories::stop() {
  if (!run_) return;
  if (!gigs.inBook()) gigs.row.clear();
  State &q = all_[run_->s];
  run_->getOut();
  for (int k = 0; k < 4; k++)  // left or gone wrong: they are still the cars of the story
    if (const auto h = run_->was[k]; !run_->well && h.i >= 0 && cars.v[h.i].on && cars.v[h.i].gen == h.gen) q.car[k] = h, q.stood[k] = cars.v[h.i].p, cars.v[h.i].mission = true;
  for (size_t k = 0; k < q.stand.size() && k < 8; k++)
    if (missions.act[k].on && missions.cur < 0) q.stand[k] = missions.act[k], q.met[k] = 1, missions.act[k].on = false;
  for (auto &c : cars.v)  // of the strap and the one that led the way
    if (c.on && c.driver == DR_RACER && holds(c.id, c.gen)) c.driver = DR_NONE;
  failed = run_->mark, failedAt = run_->s;
  delete run_;
  run_ = nullptr;
  changes++;
}
// T after a chapter that went wrong: back to the beginning of the step.
inline void Stories::retry() {
  if (failedAt < 0 || !next(failedAt)) return;
  places.dip([this] {
    const auto k = failed;
    if (!on()) return;
    if (hero.mode == PM_ENTER) player.stopEnter();
    if (hero.veh >= 0) cars.v[hero.veh].driver = DR_NONE, cars.v[hero.veh].in = VehCtl();
    player.toFoot(hero.p, hero.yaw);
    drop(failedAt);
    begin(failedAt, true);
    if (k.at < 0) return;
    run_->mark = k, run_->at = k.at - 1;
    missions.st = k.at;
    run_->back();
    again_ = true;
  });
}
inline void Stories::leave() {
  if (!run_) return;
  gDash.say(book()[run_->s]->title, "Another day, then", COL, 2.5f);
  missions.quit("");
  stop();
  failedAt = -1;
}
// Every tick of a chapter, as the job of missions.h
inline void Stories::play(float dt) {
  if (!run_) return missions.quit("");
  tale::Run &r = *run_;
  std::copy(missions.car, missions.car + 4, r.was);
  if (!gigs.row.empty()) {
    gigs.quiet(), gigs.page(dt), gigs.yes = false;
    if (missions.cur != Missions::STORY || !run_) return;
  } else if (gKeys.retry.hit && !missions.talking() && !missions.own)
    gKeys.retry = false, gigs.open(true);
  if (missions.talking() || (places.busy() && r.still != 1)) return;
  const auto &st = r.ch.step;
  if (r.pass >= 0) {
    const bool there = cars.v[r.in.i].on && cars.v[r.in.i].gen == r.in.gen && !cars.v[r.in.i].wrecked;
    if (!there) return missions.fail(std::string(r.name(r.pass)) + " got out in time. The car did not");
    r.awayT = hero.veh == r.in.i ? 0 : r.awayT + dt;
    if (r.awayT > 40 || (r.awayT > 0 && len(flat(cars.v[r.in.i].p - hero.p)) > 90)) return missions.fail(std::string(r.name(r.pass)) + " got tired of waiting in the car");
  }
  while (missions.st < (int)st.size() && !st[missions.st].only.ok(r.m)) missions.st++;
  if (missions.st >= (int)st.size()) return finish();
  if (r.at != missions.st) {
    r.at = missions.st;
    r.start(st[r.at]);
    if (again_) again_ = false;
  }
  r.cars_();
  r.people(dt);
  r.t += dt;
  if (const int k = st[r.at].slot; k >= 0) {
    const Vehicle *v = missions.veh(k);
    if (missions.lost(k) || (v && gone(*v))) return missions.fail("That car goes nowhere now");
  }
  if (r.lone >= 0) {
    tale::Step up = tale::ride(r.lone, "");
    if (st[r.at].kind == tale::Step::DRIVE) up.slot = st[r.at].slot;
    if (r.tick(up, dt)) r.lone = -1, r.start(st[r.at]);
    r.yes = false;
    return;
  }
  if (st[r.at].too) st[r.at].too(r, dt);
  if (!run_ || missions.cur != Missions::STORY) return;  // it may have let the chapter fail
  const bool done = r.tick(st[r.at], dt);
  if (!run_ || missions.cur != Missions::STORY) return;
  r.yes = false;
  if (done) missions.st++;
}
inline void Stories::finish() {
  tale::Run &r = *run_;
  const int i = r.s;
  State &q = all_[i];
  tale::Memory m = r.m;
  for (auto n = m.note.begin(); n != m.note.end();) n = n->first.compare(0, 5, "paid-") ? std::next(n) : m.note.erase(n);
  m.done = r.ch.key, m.n = r.c + 1, m.day = gEnv.day, m.told = false;
  if (m.over()) stamps.earn(Stamps::STORY);
  if (r.story.again && m.over()) m.n--, m.done = m.n ? r.story.chapter[m.n - 1].key : "", m.note.clear(), m.told = true;
  long pay = 0;
  for (auto &w : r.ch.reward) {
    if (!w.only.ok(m)) continue;
    pay += w.pay;
    if (w.karma) karma.add(w.karma, w.why);
    if (w.car >= 0) {
      missions.park(w.car, w.col);
      for (auto &s : missions.car)  // the one he sits in is that car already
        if (s.i >= 0 && s.i == hero.veh && cars.v[s.i].gen == s.gen && cars.v[s.i].kind == w.car) missions.gift = s, missions.bought_.push_back(s.gen), s = Missions::Slot();
    }
    if (w.gear) gear.give(w.gear);
  }
  if (pay) places.pay(pay);
  gDash.say(r.ch.title, (pay ? "$" + commas(pay) + (r.ch.end ? ". " : "") : std::string()) + (r.ch.end ? r.ch.end : ""), COL, 4.5f);
  snd.play(SX_PASSED, .7f);
  Missions::Slot had[4];
  for (int k = 0; k < 4; k++) had[k] = missions.car[k];
  missions.clean();
  missions.cur = -1, missions.story = false, missions.restT = 3;
  q.m = m;
  callT = std::max(callT, 25.f);
  for (int k = 0; k < 4; k++)  // what stands there now stays until he has gone
    if (had[k].i >= 0 && cars.v[had[k].i].on && cars.v[had[k].i].gen == had[k].gen) q.car[k] = had[k], q.stood[k] = cars.v[had[k].i].p, cars.v[had[k].i].mission = true;
  run_->well = true;
  stop();
  failedAt = -1;
  if (!q.m.over()) {
    if (const tale::Chapter *c = next(i); c && c->who >= 0) {
      const std::string who = plainly(book()[i]->who[c->who].name);
      gDash.hint("That is all for now. " + (ready(i) ? c->call ? who + " will call you" : "It goes on with " + who : who + ": " + why(i) + (far_(i) ? ". On the page STORIES the time can go by" : "")), 10);
    }
    return;
  }
  gDash.say(book()[i]->title, "The end of this story", COL, 5);
  float good = 0;  // nobody thanks him for a night of break-ins
  for (auto &c : book()[i]->chapter)
    for (auto &w : c.reward) good += w.karma;
  if (book()[i]->chapter.size() > 1 && good > 0) karma.add(6, "Saw a story through to its end");
}
void Missions::tale_(float dt) { stories.play(dt); }
void Missions::taleAgain() { stories.retry(); }
inline void Stories::draw(MB &b, const Snap &s, const View &v) {
  if (!here()) return;
  const std::string *w = gDash.line.empty() ? nullptr : &gDash.line.front().who;
  for (auto &q : all_)
    for (auto &a : q.stand)
      if (a.on) a.draw(b, s, v, w && *w == castName(a.who));
  for (size_t i = 0; i < all_.size(); i++)
    if (const auto &t = *book()[i]; t.draw && on() && (running((int)i) || std::any_of(t.who.begin(), t.who.end(), [&](const tale::Person &p) { return !p.at.none() && len(flat(p.at.at() - v.eye)) < 150; }))) t.draw(running((int)i) ? run_ : nullptr, running((int)i) ? run_->m : all_[i].m, b, s, v), b.X = mat4();
  if (!run_ || replay.on) return;
  for (auto &q : run_->down) tale::drawThing(b, q.first, q.second);
  if (run_->at < 0 || run_->at >= (int)run_->ch.step.size()) return;
  const tale::Step &q = run_->ch.step[run_->at];
  if ((q.kind == tale::Step::TAKE || q.kind == tale::Step::FIND) && q.thing && len(q.to.at() - v.eye) < 120) tale::drawThing(b, q.thing, run_->land(q.to));
  if (q.kind == tale::Step::TOW && run_->hook) {
    const vec3 a = run_->hooks[0], c = run_->hooks[1], d = c - a;
    if (const float L = len(d); L > .1f && L < 9) {
      const float sag = clampf(tale::Run::STRAP - L, 0, 1) * .3f;
      b.st = S(0xe8a01c, M_CLOTH, .8f);
      for (int k = 0; k < 6; k++) {
        const auto at = [&](float u) { return a + d * u - vec3{0, sag * 4 * u * (1 - u), 0}; };
        b.cyl(at(k / 6.f), at((k + 1) / 6.f), .022f, .022f, 6);
      }
    }
  }
}
// The question of a step CHOOSE.
inline void Stories::card(bool help) {
  if (!run_ || help || missions.talking() || run_->at < 0 || run_->at >= (int)run_->ch.step.size()) return;
  const tale::Step &q = run_->ch.step[run_->at];
  if (q.art) {
    const float w = std::min(330.f, ink.W * .27f), h = w * .68f, x = ink.W - w - 34, y = 196;
    const auto words = ink.wrap(FN_BODY, 17, q.back, w - 8);
    const float all = h + 30 + words.size() * 22;
    ink.box(x - 12, y - 12, w + 24, all, 4, Ink::C(0xf1e8d2));
    Cards::picture(q.art, x, y, w);
    float yy = y + h + 18;
    for (auto &t : words) ink.text(FN_BODY, 17, x + 4, yy, Ink::C(0x4a3a24), t), yy += 22;
    hud.take(x - 12, y - 12, w + 24, all);
  }
  if (q.kind != tale::Step::CHOOSE || !missions.own) return;
  std::vector<int> o;
  for (int i = 0; i < (int)q.pick.size(); i++)
    if (q.pick[i].only.ok(run_->m)) o.push_back(i);
  const float w = std::min(600.f, ink.W - 60), H = 74 + o.size() * 40 + 34, x = std::min((ink.W - w) * .5f, q.art ? ink.W - std::min(330.f, ink.W * .27f) - 60 - w : ink.W), y = ink.H - H - 110;  // beside the picture, not over it
  ink.plate(x, y, w, H, .9f, 12);
  ink.fit(FN_CAPS, 20, x + 26, y + 32, Ink::C(COL), q.task, w - 52);
  float yy = y + 74;
  for (int i : o) {
    const bool on = i == run_->opt;
    ink.box(x + 18, yy - 18, w - 36, 36, 7, Ink::C(on ? Ink::CAB : 0x24222a));
    ink.fit(FN_BODY, 19, x + 32, yy, Ink::C(run_->dear(q, (int)i) ? 0x8d8676 : on ? Ink::NIGHT : Ink::PAPER), (q.pick[i].cost > 0 ? std::string(q.pick[i].text) + (run_->paid(run_->choice((int)i)) ? ", paid" : ", $" + commas(q.pick[i].cost)) : std::string(q.pick[i].text)), w - 64);
    yy += 40;
  }
  float k = x + 26;
  k += ink.key(k, yy, "E", 14, Ink::CAB) + 7;
  ink.text(FN_BODY, 16, k, yy, Ink::C(Ink::PAPER), "Choose");
  k += ink.width(FN_BODY, 16, "Choose") + 22;
  k += ink.key(k, yy, "T", 14) + 7;
  ink.text(FN_BODY, 16, k, yy, Ink::C(Ink::PAPER), "Next");
  hud.take(x, y, w, H);
}

// ENTER: of the one he is in, to leave it; of another, the pin on the map goes to where it goes on.
inline bool Stories::steer(int dy, bool ok, bool esc, int hit, int over) {
  if (esc) return true;
  const auto r = rows();
  const int n = (int)r.size();
  if (!n) return false;
  const int was = row;
  if (dy) row = (row + dy + n) % n, snd.play(SX_CLICK, .3f, 0, 1.6f);
  if (over >= 0 && over < n) row = over;
  if (hit >= 0 && hit < n) row = hit, ok = true;
  row = std::max(0, std::min(row, n - 1));
  if (row != was) sure = false;
  if (!ok || !on()) return false;
  const int i = r[row];
  snd.play(SX_CLICK, .3f, 0, 1.8f);
  if (running(i)) return leave(), true;
  if (far_(i)) {
    if (bar() || !(sure ^= 1)) {
      if (bar()) return false;
      const int m = left(i) - 90;  // time to get there: that is four and a half minutes at the wheel
      places.dip([m] { weeksPass(m, "You did what one does"); });
      return true;
    }
    return false;
  }
  const tale::Spot g = giver(i);
  if (g.none()) return false;
  gDash.pin = g.at(), gDash.pinOn = true;
  return true;
}
template <class F>
void Stories::page(float x, float y, float w, float h, F &&spot) const {
  const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
  ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "STORIES");
  ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
  float q = y + 84;
  const auto r = rows();
  if (!here() || r.empty()) return void(ink.text(FN_BODY, 18, x + 28, q + 6, C(Ink::PAPER), "There are none in this city."));
  if (!on())
    for (auto &l : ink.wrap(FN_BODY, 18, "Your stories wait in the game you play alone. Others would not see the people and cars in them.", w - 60)) ink.text(FN_BODY, 18, x + 28, q, C(Ink::PAPER), l), q += 25;
  const int n = (int)r.size(), at = std::max(0, std::min(row, n - 1));
  const float low = 168, rh = 40;  // the lower part tells of the one that is chosen
  const int fit = std::max(1, (int)((y + h - low - q) / rh)), from = std::max(0, std::min(at - fit / 2, n - fit));
  for (int k = from; k < std::min(n, from + fit); k++, q += rh) {
    const int i = r[k];
    const tale::Memory &m = all_[i].m;
    const bool on_ = k == at;
    ink.box(x + 18, q - 2, w - 36, rh - 4, 8, C(on_ ? Ink::CAB : 0x24222a));
    ink.fit(FN_CAPS, 18, x + 34, q + 16.5f, C(on_ ? Ink::NIGHT : m.over() ? Ink::DUST : Ink::PAPER), book()[i]->title, w * .5f);
    const std::string s = running(i) ? "you are in it" : m.over() ? "finished" : !on() ? "" : ready(i) ? m.n ? "goes on now" : m.day ? "again, if you like" : "new" : why(i);
    ink.fit(FN_BODY, 16, x + w - 34, q + 16, C(on_ ? Ink::NIGHT : Ink::DUST), s + fmt("   %d of %d", m.n, (int)book()[i]->chapter.size()), w * .42f, 1);
    spot(x + 18, q - 2, w - 36, rh - 4, k);
  }
  if (n > fit) ink.text(FN_BODY, 14, x + w - 34, q + 6, C(Ink::DUST), fmt("%d of %d", at + 1, n), 1);
  const int i = r[at];
  const tale::Memory &m = all_[i].m;
  const tale::Story &s = *book()[i];
  q = y + h - low + 18;
  ink.box(x + 28, q - 12, w - 56, 1.2f, 0, C(Ink::DUST, .4f));
  for (auto &l : ink.wrap(FN_BODY, 18, s.about, w - 60)) ink.text(FN_BODY, 18, x + 28, q + 4, C(Ink::PAPER), l), q += 23;
  std::string past;
  for (int k = 0; k < m.n && k < (int)s.chapter.size(); k++) past += (k ? ", " : "Done: ") + plainly(s.chapter[k].title);
  if (!past.empty()) ink.fit(FN_BODY, 15, x + 28, q + 6, C(Ink::DUST), past, w - 60), q += 23;
  std::string todo = m.over() ? "" : running(i) ? gDash.task : on() ? ready(i) ? "Next: " + (next(i)->who >= 0 ? std::string("see ") + s.who[next(i)->who].name + ". " : std::string()) + plainly(next(i)->title) : "Next: " + why(i) : "";
  if (!todo.empty()) ink.fit(FN_CAPS, 16, x + 28, q + 8, C(COL), todo, w - 60), q += 26;
  if (on() && !m.over()) ink.fit(FN_BODY, 15, x + 28, y + h - 18, C(Ink::DUST), running(i) ? "ENTER: leave it for another day" : far_(i) ? bar() ? std::string(bar()) : sure ? "ENTER again: " + span(left(i)) + ", and you have 90 minutes for the trip" : std::string("ENTER: let the time go by. You wake up 90 minutes early, for the trip") : "ENTER: put the pin of the map there", w - 60);
}

#include "tales.inc"
