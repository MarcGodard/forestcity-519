#pragma once
// ============================================================================
//  11i. STORIES
//     Stories of some chapters that follow one another, each in a file of its
//     own (src/tale_*.h, listed in tales.inc). A story is a table: people,
//     cars, chapters, steps. A chapter that runs is the job Missions::STORY,
//     so there is never more than one; talking, cars, markers and money are
//     those of missions.h. How to write one: llm-wiki/stories.md
// ============================================================================
int skyOption(); // front.h: the option Weather
void weeksPass(int minutes,
               const std::string &line); // game.h: he wakes up at home, and it
                                         // is that much later
void clockOn(int minutes);

std::string plainly(std::string s);

namespace tale {
struct Story;
// What a story remembers: kept in the save by name, so that stories, chapters
// and notes may be added later.
struct Memory {
  const Story *of = nullptr;
  std::string done; // key of the last chapter he has finished
  int n = 0,
      day = 0;       // how many he has finished, and on which date the last one
  bool told = false; // the next one has rung
  std::map<std::string, int>
      note; // choices and what else a later chapter wants to know
  static std::set<std::string> *probe; // for linux/tales.inc: what is asked for
  int get(const std::string &k) const;

  void set(const std::string &k, int v);
  bool over() const;
};

// ---- a condition on that. Combine with && ||, turn round with ! ----
struct Cond {
  std::function<bool(const Memory &)> f;
  bool ok(const Memory &m) const;
};
Cond is(const char *k, int v = 1);

Cond least(const char *k, int v);

Cond after(const char *chapter); // once that chapter is finished
Cond over();

Cond liked(float k);

Cond money(long d);

Cond operator!(const Cond &a);

Cond operator&&(const Cond &a, const Cond &b);

Cond operator||(const Cond &a, const Cond &b);

// ---- a place: metres of the city, yaw in degrees: 0 east, 90 south, 180 west,
// 270 north ----
struct Spot {
  float x = 0, z = 0, yaw = 0, up = 0;
  bool kerb = false; // on the pavement nearest to it, looking at the road
  bool none() const;
  vec3 at(float *y = nullptr) const;
};
Spot at(float x, float z, float yaw = 0, float up = 0);
Spot kerb(float x, float z);

// ---- when something can be done ----
struct When {
  int days_ = 0, seasons_ = 0,
      week_ = 127; // days since the chapter before; a bit for each Env::Season,
                   // 0: any; a bit for each weekday, 1 is Sunday
  float from = 0, to = 24; // o'clock; to below from: over midnight
  enum Sky {
    ANY,
    DRY,
    RAIN,
    SNOW,
    WHITE
  } sky = ANY;                  // it falls; WHITE: snow lies
  float low = -101, high = 101; // karma
  int sun = 0;                  // from and to count from 1 sunset, -1 sunrise
  Cond only;
  const char *text = nullptr; // what he is told instead of the usual words
  When &days(int n);
  When &hours(float a, float b);
  When &sunset(float a, float b); // hours after it, below 0 before it
  When &sunrise(float a, float b);
  When &week(int bits);
  When &season(int s);
  When &rain();
  When &snow();
  When &white();
  When &dry();
  When &karma(float a, float b = 101);
  When &if_(const Cond &c);
  When &say(const char *s);

  bool hour(int day, float h) const;

  bool date(int day, int last) const;
  bool now(const Memory &m) const;

  // Minutes until it will be so, at the most `far` days on; below 0: not by
  // waiting. The sky of a game alone follows from the date, so it can be told
  // ahead.
  int minutes(const Memory &m, int far) const;

  std::string why(const Memory &m) const;
  std::string why(const Memory &m, int t) const;
};

// ---- who and what ----
enum { YOU = -1, NOBODY = -2 };
struct Line {
  int who; // number of the person in the story, YOU
  const char *text;
  Cond only;
};
struct Greeting {
  const char *text;
  Cond only;
};
struct Person {
  const char *name;
  Look (*look)(); // null: somebody the player only hears on the phone
  Spot at;        // where he stands outside the chapters; none: nowhere
  When hours;     // and when
  std::vector<Greeting>
      greet;    // said to the player who comes by: the last one that fits
  int pose = 0; // PoseKind while he stands there
};
struct Car { // slot 0 to 3. Stands at its place whenever `only` fits, outside
             // the chapters too; the first that fits
  int slot, kind;
  Spot at;
  unsigned col;
  float health = 1;
  Cond only;
  int writing = 0;    // of a VK_TRUCK, 1 to 4, 2 the movers; 0: by chance
  bool goose = false; // a dent over the left rear wheel
  bool dull = false;  // years of dust on it: nothing shines
  void letter(Vehicle &c) const;
};
enum Thing {
  NOTHING,
  BOX,
  TOOLBOX,
  WHEEL,
  BAG,
  LETTER,
  CAN,
  RADIO,
  ENGINE,
  PLANT
};
struct Option {
  const char *text, *note; // choosing it writes value into note
  int value;
  Cond only;
  long cost = 0; // paid when he takes it; without the money it can be read and
                 // not taken
  float karma = 0; // what the town thinks of it
};

struct Run;
struct Step {
  enum Kind {
    TALK,
    SAY,
    GO,
    DRIVE,
    TAKE,
    GIVE,
    FIND,
    FOLLOW,
    TOW,
    WAIT,
    CHOOSE,
    PUT,
    WALK,
    RIDE,
    OUT,
    PASS,
    SEAT,
    HOLD,
    STILL,
    DO
  } kind = DO;
  Spot to;
  std::vector<Spot> way;
  std::string task, word;
  float R = 3, secs = 0, hurt = 0, near_ = 0, far_ = 0, pace = 1.6f;
  int who = NOBODY, slot = -1, thing = 0;
  float full = 1;
  int noise = SX_STEP_SOFT;
  bool foot = false, gone = false;
  const char *late = nullptr, *knock = nullptr, *careful = nullptr,
             *hint = nullptr;
  std::vector<Line> line,
      words; // words: said while it lasts, after wordT seconds
  float wordT = 0;
  std::vector<Option> pick;
  When when;
  Cond only;
  std::function<bool(Run &, float)> each;
  std::function<void(Run &, float)> too;
  // ---- what can be hung on a step ----
  Step &if_(const Cond &c); // left out if it does not fit
  Step &
  by(float s,
     const char *note = nullptr); // seconds. Too late: the chapter fails, or
                                  // with a note goes on and the note is 1
  Step &whole(float share,
              const char *note = nullptr); // how much of its health the car may
                                           // lose on the way, else the same
  Step &smooth(const char *name,
               const char *note = nullptr); // a bar with that name goes down
                                            // with knocks and hard braking
  Step &from(float k); // smooth: where the bar begins, 1 is full
  Step &in(int car);   // only with that car of the story
  Step &sound(int sx); // hold: heard about once a second
  Step &onFoot();
  Step &within(float r);
  Step &later(float s,
              std::vector<Line>
                  l); // said that many seconds into the step, which goes on
  Step &
  also(std::function<void(Run &, float)> f); // every tick while the step lasts
  const char *art = nullptr, *back = "";
  Step &
  photo(const char *a,
        const char *note); // an old picture he holds while the step lasts,
                           // drawn as those of cards.h, and what he knows of it
  Step &help(const char *s); // find: said after 45 seconds
};
Step step(Step::Kind k, const std::string &task = "");

// He goes to them and the camera cuts between the speakers. The first in the
// list who is not YOU has to be there.
Step talk(std::vector<Line> l);

Step say(std::vector<Line> l);

Step go(Spot p, const std::string &task, float R = 3);

Step drive(Spot p, const std::string &task, int car = -1);

Step take(Spot p, int thing, const std::string &what, const std::string &task);

Step give(int who, const std::string &what, const std::string &task);

Step leave(Spot p, int thing, const std::string &what, const std::string &task);

Step hold(Spot p, float seconds, const std::string &what,
          const std::string &task);

Step still(Spot p, float seconds, const std::string &what,
           const std::string &task);

Step find(Spot p, float area, int thing, const std::string &task);

Step findCar(int car, Spot middle, float area, const std::string &task);

Step follow(int who, std::vector<Spot> way, const std::string &task);

Step followCar(int car, int who, std::vector<Spot> way, const std::string &task,
               float near_ = 0, float far_ = 160, float speed = 13);

Step tow(int car, int who, Spot p, const std::string &task);

Step wait(When w, const std::string &task);

Step choose(const std::string &question, std::vector<Option> o);

Step put(int who, Spot p);

Step walk(int who, Spot p, bool gone = false, float pace = 1.6f);

Step ride(int who, const std::string &task, int car = -1);

Step out(int who);

Step pass(float minutes, const std::string &words = "");

Step seat(int car, Spot p);

Step until(std::function<bool(Run &, float)> f, const std::string &task = "");

void payOnce(Run &r, long d);
Step spend(long d);

struct Reward {
  long pay = 0;
  float karma = 0;
  const char *why = ""; // for the karma
  int car = -1;         // a VehKind: his from now on, it waits where he lives
  unsigned col = 0;
  int gear = 0; // a number of Gear
  Cond only;
};
struct Chapter {
  const char *key, *title;
  int who;          // who gives it: he stands at his place, or at `at`
  const char *call; // rung through when it can begin, null: only the marker
  When when;
  std::vector<Step> step;
  std::vector<Reward> reward;
  const char *end = nullptr; // under the title when it is done
  Spot at = {};
};
struct Cheaper { // the shop whose door is there asks so many percent less
  Spot door;
  int percent;
  Cond only;
};
struct Story {
  const char *key, *title, *about; // key: in the save, never to be changed
  std::vector<Person> who;         // 7 at the most
  std::vector<Car> car;
  std::vector<Chapter> chapter;
  std::function<void(Run &)> stays =
      nullptr; // every tick within 60 m of the place of the first person once
               // all is done, while he has no job: what is left of it
  std::vector<Cheaper> price = {};
  // What it draws itself, while the player is within 150 m of anybody of the
  // story or in a chapter (Run is null outside one)
  std::function<void(Run *, const Memory &, MB &, const Snap &, const View &)>
      draw = nullptr;
  bool again = false; // never over: the last chapter can be done again, as its
                      // When allows
  int find(const std::string &k) const;
};

Cond after(const char *chapter);

std::vector<const Story *> &all();

std::vector<const Story *> &shelf();

enum Switch { ON, OFF };
struct Add { // OFF: nobody meets it. What a save knows of it stays in the save
  Add(const Story &s, Switch w = ON) {
    (w == ON ? all() : shelf()).push_back(&s);
  }
};
// Somebody to start from; change what you like in it. top: Look::topT, see
// characters.h
Look folk(uint32_t seed, bool fem, float age, int topT, unsigned top,
          unsigned pants);

} // namespace tale

namespace tale {
struct Mark { // the beginning of a step, where T goes back to
  struct Of {
    bool has = false;
    vec3 p;
    float yaw = 0, health = 1;
    int pose = 0;
  } car[4], who[8];
  int at = -1, pass = -1,
      on = -1; // step, who sits beside him, which car he drives
  vec3 p;
  float yaw = 0;
  Memory m;
  Spot spot[8];
  bool away[8] = {};
  std::vector<std::pair<int, vec3>> down;
};
} // namespace tale
struct Stories {
  static constexpr unsigned COL = 0xc9a6ff;
  struct State {
    tale::Memory m;
    std::vector<CastMember> stand; // the people of the story outside a chapter
    std::vector<char> met;
    Missions::Slot car[4], took[4]; // took: he drove off in it, so none stands
                                    // in its place for now
    vec3 stood[4];                  // where the car was left
    float seenT = 0;
    mutable long asked = -1; // the hour for which waits was worked out
    mutable int waits = 0;
  };
  std::vector<State> all_;
  std::vector<std::string>
      strange; // lines of the save about stories this version does not know:
               // they go back as they came
  long changes = 0;
  tale::Mark failed;
  int failedAt = -1;
  bool again_ = false;
  float callT = 20;
  bool wants = false; // the page is to open, see Game::menu
  tale::Run *run_ = nullptr;

  static bool here();
  static bool on(); // among others nobody else would see these people and cars
  static const std::vector<const tale::Story *> &book();
  void init();

  static int id(int story, int person);
  const tale::Chapter *next(int i) const;

  // ---- the save: one line for each story, words with a space between. "garage
  // done=find n=2 day=20812 told=1 paint=2" ----
  std::vector<std::string> save() const;

  void load(const std::vector<std::string> &l);

  void drop(int i);

  bool holds(int car, uint32_t gen) const;

  int off(vec3 door) const;

  static const tale::Car *carOf(const tale::Story &s, int slot,
                                const tale::Memory &m);

  // ---- what a story shows in town while none of its chapters runs ----
  void town(int i, float dt);

  static Missions::Slot spawn(const tale::Car &w);

  tale::Spot giver(int i) const;

  bool ready(int i) const;

  int left(int i) const;

  std::string why(int i) const;
  // Until the next chapter of story i in one go, offered on the page: he shall
  // not have to look for a bed first.
  bool far_(int i) const;
  static bool gone(const Vehicle &v);
  static const char *bar();

  bool sure = false;
  static std::string span(int min);

  // Every tick, before the shops: at the side of somebody of a story E is for
  // him.
  void step(float dt);
  void offer(int i);
  void begin(int i, bool again = false);
  void retry();
  void leave();
  void finish();
  void stop(); // whatever has ended it: nothing stays behind
  void play(float dt);
  void idle(float dt);
  void draw(MB &b, const Snap &s, const View &v);
  void card(bool help);

  // ---- the page ----
  int row = 0;
  std::vector<int> rows() const;

  bool running(int i) const;
  int open_() const;

  bool steer(int dy, bool ok, bool esc, int hit,
             int over); // true: back to the street
  template <class F>
  void page(float x, float y, float w, float h, F &&spot) const;
};
extern Stories stories;

namespace tale {
// The chapter that runs. Missions::st is the step it is at; everything here
// goes when it ends.
struct Run {
  int s, c; // story, chapter
  const Story &story;
  const Chapter &ch;
  Memory m; // a copy: only a chapter that is finished is remembered
  int at = -1;
  float t = 0, clock = -1, hp0 = 1, calm = 1, awayT = 0, still = 0, seekT = 0,
        heldT = 0;
  int lone = -1; // who sat beside him before a second try, and has no car to
                 // sit in now
  int pass = -1; // who sits beside him, and in which car
  Missions::Slot in;
  bool asks = false,
       yes = false;  // E is for the story just now; and he has pressed it
  Spot spot[8];      // where put() wants them, none: their own place
  bool away[8] = {}; // gone, or at the wheel of a car
  float seenT = 0, waitT = 0;
  int waits = 0;
  size_t k = 0; // of the way of who is followed
  int opt = 0;
  bool rode[4] = {};     // has been in that car
  Missions::Slot was[4]; // the cars of the chapter: missions.h has forgotten
                         // them when it fails
  bool well = false;     // it is finished
  bool hook = false;     // the strap holds
  float strap = 1, pull = 0;
  int snaps = 0;
  std::vector<std::pair<int, vec3>> down; // things that lie about
  Mark mark;
  Run(int s_, const Memory &m_)
      : s(s_), c(m_.n), story(*all()[s_]), ch(all()[s_]->chapter[m_.n]), m(m_) {
  }
  // ---- for the functions of until() and stays ----
  int id(int who) const;
  const char *name(int who) const;
  CastMember *person(int who);
  Vehicle *car(int slot);
  bool ask(const std::string &what);

  // What is paid or thanked for once in a chapter, also when he leaves it and
  // begins again. finish() forgets it.
  std::string onceKey(const std::string &what) const;
  bool paid(const std::string &what) const;
  void pays(const std::string &what);
  std::string choice(int i) const;
  bool dear(const Step &q, int i) const;
  void say(int who, const std::string &text);
  void fail(const std::string &why);
  Vehicle *his() const;

  bool miss(const char *note, const std::string &why);

  Spot home(int who) const;
  void place(int who, const Spot &p);

  bool stand(int who);

  bool there(int who);

  // Whoever has a part in a step to come stands at his place before the player
  // is there.
  void people(float dt);

  void getIn(int who, Vehicle &c);

  void getOut();

  void cars_();

  void keep();

  void back();

  // ---- the steps ----
  void start(const Step &q);

  // What is watched on the way. False: it is over.
  bool watch(const Step &q, float dt);

  bool afoot() const;
  bool wheelOf(int slot);

  bool stands(vec3 p, float R) const;
  vec3 land(const Spot &p) const;
  bool tick(const Step &q, float dt);

  void reseat(const Step &q);

  bool along(const Step &q, float dt);

  bool chase(const Step &q, float dt);

  vec3 carAt(int slot) const;

  void wheel(int slot, int who);

  // The strap: it only pulls, and a hard jerk opens it. Who steers the other
  // car keeps its nose behind the hook and brakes when the strap goes slack.
  static constexpr float STRAP = 4.5f;
  vec3 hooks[2];
  bool towing(const Step &q, float dt);
};
extern const char *THING[10];
void drawThing(MB &b, int k, vec3 p);

} // namespace tale

Look storyLook(int who);

const char *storyName(int who);

int storyOff(vec3 door);

namespace tale {
void payOnce(Run &r, long d);

} // namespace tale

// T after a chapter that went wrong: back to the beginning of the step.

// Every tick of a chapter, as the job of missions.h

bool storyPhone(int what);

// The question of a step CHOOSE.

// ENTER: of the one he is in, to leave it; of another, the pin on the map goes
// to where it goes on.

template <class F>
void Stories::page(float x, float y, float w, float h, F &&spot) const {
  const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
  ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "STORIES");
  ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
  float q = y + 84;
  const auto r = rows();
  if (!here() || r.empty())
    return void(ink.text(FN_BODY, 18, x + 28, q + 6, C(Ink::PAPER),
                         "There are none in this city."));
  if (!on())
    for (auto &l : ink.wrap(FN_BODY, 18,
                            "Your stories wait in the game you play alone. "
                            "Others would not see the people and cars in them.",
                            w - 60))
      ink.text(FN_BODY, 18, x + 28, q, C(Ink::PAPER), l), q += 25;
  const int n = (int)r.size(), at = std::max(0, std::min(row, n - 1));
  const float low = 168,
              rh = 40; // the lower part tells of the one that is chosen
  const int fit = std::max(1, (int)((y + h - low - q) / rh)),
            from = std::max(0, std::min(at - fit / 2, n - fit));
  for (int k = from; k < std::min(n, from + fit); k++, q += rh) {
    const int i = r[k];
    const tale::Memory &m = all_[i].m;
    const bool on_ = k == at;
    ink.box(x + 18, q - 2, w - 36, rh - 4, 8, C(on_ ? Ink::CAB : 0x24222a));
    ink.fit(FN_CAPS, 18, x + 34, q + 16.5f,
            C(on_        ? Ink::NIGHT
              : m.over() ? Ink::DUST
                         : Ink::PAPER),
            book()[i]->title, w * .5f);
    const std::string s = running(i) ? "you are in it"
                          : m.over() ? "finished"
                          : !on()    ? ""
                          : ready(i) ? m.n     ? "goes on now"
                                       : m.day ? "again, if you like"
                                               : "new"
                                     : why(i);
    ink.fit(FN_BODY, 16, x + w - 34, q + 16, C(on_ ? Ink::NIGHT : Ink::DUST),
            s + fmt("   %d of %d", m.n, (int)book()[i]->chapter.size()),
            w * .42f, 1);
    spot(x + 18, q - 2, w - 36, rh - 4, k);
  }
  if (n > fit)
    ink.text(FN_BODY, 14, x + w - 34, q + 6, C(Ink::DUST),
             fmt("%d of %d", at + 1, n), 1);
  const int i = r[at];
  const tale::Memory &m = all_[i].m;
  const tale::Story &s = *book()[i];
  q = y + h - low + 18;
  ink.box(x + 28, q - 12, w - 56, 1.2f, 0, C(Ink::DUST, .4f));
  for (auto &l : ink.wrap(FN_BODY, 18, s.about, w - 60))
    ink.text(FN_BODY, 18, x + 28, q + 4, C(Ink::PAPER), l), q += 23;
  std::string past;
  for (int k = 0; k < m.n && k < (int)s.chapter.size(); k++)
    past += (k ? ", " : "Done: ") + plainly(s.chapter[k].title);
  if (!past.empty())
    ink.fit(FN_BODY, 15, x + 28, q + 6, C(Ink::DUST), past, w - 60), q += 23;
  std::string todo =
      m.over()     ? ""
      : running(i) ? gDash.task
      : on()       ? ready(i) ? "Next: " +
                                    (next(i)->who >= 0
                                         ? std::string("see ") +
                                               s.who[next(i)->who].name + ". "
                                         : std::string()) +
                                    plainly(next(i)->title)
                              : "Next: " + why(i)
                   : "";
  if (!todo.empty())
    ink.fit(FN_CAPS, 16, x + 28, q + 8, C(COL), todo, w - 60), q += 26;
  if (on() && !m.over())
    ink.fit(FN_BODY, 15, x + 28, y + h - 18, C(Ink::DUST),
            running(i) ? "ENTER: leave it for another day"
            : far_(i) ? bar() ? std::string(bar())
                        : sure
                            ? "ENTER again: " + span(left(i)) +
                                  ", and you have 90 minutes for the trip"
                            : std::string("ENTER: let the time go by. You wake "
                                          "up 90 minutes early, for the trip")
                      : "ENTER: put the pin of the map there",
            w - 60);
}

#include "tales.inc"
