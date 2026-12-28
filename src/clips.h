#pragma once
// ============================================================================
//  27. CLIPS
//      Y saves the last seconds, or the replay on screen, as a video for the
//      phone. The game itself films nothing: it copies the recording, which
//      takes a millisecond or two, and starts itself a second time with the
//      copy (film.h). That one draws the pictures off screen, last in line for
//      processor and graphics, so that the street does not stutter. The page
//      CLIPS of the menu shows, cuts, sends and deletes what was saved.
// ============================================================================
#include "phone.h"
#include "qr.h"
#include <dirent.h>
#include <future>
#include <spawn.h>
#include <sys/resource.h>
extern char **environ;

// ---- other programs, always as a list of words and never through a shell ----
struct Tool {
  static bool have(const char *name);

  // in, out: files for it to read from and write to, -1 none. log: where its
  // complaints go. env: added to the surroundings; "NAME" alone takes it away
  static pid_t run(const std::vector<std::string> &a, int in = -1, int out = -1,
                   const std::string &log = "",
                   const std::vector<std::string> &env = {});

  static bool wait(pid_t p, int most = 300);

  static bool pair(int p[2]);

  // The graphics card's own encoder where there is one: it costs the game next
  // to nothing.
  static std::vector<std::string> h264();
};

// ---- the recording as a file
// ------------------------------------------------- Everything a replay looks
// at, for one stretch of time. Raw numbers as they lie in memory, so only the
// very same program can read them: stamp tells.
struct TapeOut {
  static const bool reads = false;
  std::vector<uint8_t> o;
  bool ok = true;
  void raw(void *p, size_t n);
  size_t count(size_t n, size_t);
};
struct TapeIn {
  static const bool reads = true;
  const uint8_t *p, *end;
  bool ok = true;
  void raw(void *to, size_t n);

  size_t count(size_t, size_t each);
};
template <class V, class T> static void tpod(V &v, T &x) {
  static_assert(std::is_trivially_copyable<T>::value, "only plain numbers");
  v.raw((void *)&x, sizeof x);
}
template <class V, class T> static void tvec(V &v, std::vector<T> &x) {
  static_assert(std::is_trivially_copyable<T>::value, "only plain numbers");
  const size_t n = v.count(x.size(), sizeof(T));
  if (V::reads)
    x.resize(n);
  if (n)
    v.raw((void *)x.data(), n * sizeof(T));
}
template <class V> static void tstr(V &v, std::string &x) {
  const size_t n = v.count(x.size(), 1);
  if (V::reads)
    x.resize(n);
  if (n)
    v.raw(&x[0], n);
}
struct Lens {
  long n = -1;
  bool inside = false;
  View v;
  long wall = 0; // the second on the clocks: digital billboards go by it
}; // the camera of the player at tick n. inside: at the wheel, which is no
   // picture for others
extern std::vector<Lens> gLens;

struct ClipTape {
  static const int DP = DentPool::N;
  std::string stamp, city;
  Env env;
  long a = 0, b = 0, start = 0; // ticks. start: where the clip begins, a little
                                // after a, so that its sound is under way
  bool music = true;
  std::vector<std::pair<int, uint32_t>>
      own; // written parts of props in the order of World::own
  struct Broken {
    int kind;
    float at;
    vec3 p;
  };
  std::vector<Broken> broken;
  struct House {
    int id;
    float hurt, at;
    bool down;
    std::vector<Hole> hole;
  };
  std::vector<House> house;
  std::vector<Fx::Spout> spout;
  std::vector<BulletHole> hole;
  Look me, faces[64];
  struct Actor {
    int slot, who; // slot: 0 on in Missions::act, 100 on in host, 200 the old
                   // lady at the crosswalk
    Look look;
    std::vector<CastMember::Past> past;
  };
  std::vector<Actor> cast;
  static CastMember *actor(int slot);

  // Which ads hung where when Y was pressed. The second program is never online
  // and would put up others.
  struct Hung {
    bool online = false;
    int today = 0, key = -1;
    std::vector<std::string> ad; // the numbers below mean these: the list may
                                 // have changed before a twin is made
    struct At {
      vec3 p;
      int shown[4];
    };
    std::vector<At> at;
    std::vector<std::pair<uint32_t, Ads::Bus>> bus;
    std::vector<vec3> down; // boards that lay on the ground before it begins
  } hung;
  static std::string adName(const Ads::Ad &a);
  std::vector<Lens> lens;
  Replay cut;
  bool edited = false;
  // from here on filled by a thread, out of rings that are not written again
  // for seconds
  std::vector<uint8_t> data;
  std::vector<uint32_t> tab;
  std::vector<Recorder::Tick> tick;
  std::vector<std::pair<int, Dent>> dent;
  std::vector<std::pair<int, Look>> look;
  std::vector<Fx::Call> call;
  long asked = 0, marked = 0, notes = 0, recN = 0;
  float filling = 0;
  std::vector<std::pair<int, Fx::Mark>> mark;
  std::vector<Audio::Note> note;
  std::vector<Traffic::Spot> spot;
  std::vector<Custom> kits;      // what VehS::kit means
  std::vector<Rounds::Set> bins; // those further off than a Snap goes
  std::vector<float> recT;
  std::vector<std::vector<Traffic::FarS>> rec;

  static std::string self();

  template <class V> static void curve(V &v, Curve &c) {
    tpod(v, c.t0), tvec(v, c.v);
  }
  template <class V> static void shot(V &v, Shot &s) {
    tpod(v, s.type), tpod(v, s.who), tpod(v, s.a), tpod(v, s.b);
    for (float *f : {&s.speed, &s.side, &s.pace, &s.a0, &s.a1, &s.w, &s.fov,
                     &s.tall, &s.dof, &s.shake})
      tpod(v, *f);
    tpod(v, s.fix), tpod(v, s.dir), curve(v, s.eye), curve(v, s.aim),
        tvec(v, s.ramp), tpod(v, s.flash), tpod(v, s.whip), tpod(v, s.v);
  }
  template <class V> static void motion(V &v, Motion &m) {
    tpod(v, m.who);
    for (Curve *c : {&m.body, &m.dir, &m.floor, &m.size, &m.calm})
      curve(v, *c);
    tpod(v, m.a), tpod(v, m.b);
  }
  template <class V> void each(V &v) {
    tstr(v, stamp);
    if (V::reads && stamp != self()) {
      v.ok = false;
      return;
    }
    tstr(v, city), tpod(v, env), tpod(v, a), tpod(v, b), tpod(v, start),
        tpod(v, music);
    size_t n = v.count(own.size(), 8);
    own.resize(n);
    for (auto &q : own)
      tpod(v, q.first), tpod(v, q.second);
    tvec(v, broken);
    house.resize(v.count(house.size(), 13));
    for (auto &q : house)
      tpod(v, q.id), tpod(v, q.hurt), tpod(v, q.at), tpod(v, q.down),
          tvec(v, q.hole);
    cast.resize(v.count(cast.size(), sizeof(Look)));
    for (auto &q : cast)
      tpod(v, q.slot), tpod(v, q.who), tpod(v, q.look), tvec(v, q.past);
    tpod(v, hung.online), tpod(v, hung.today), tpod(v, hung.key);
    hung.ad.resize(v.count(hung.ad.size(), 8));
    for (auto &q : hung.ad)
      tstr(v, q);
    tvec(v, hung.at), tvec(v, hung.down);
    hung.bus.resize(v.count(hung.bus.size(), sizeof(Ads::Bus)));
    for (auto &q : hung.bus)
      tpod(v, q.first), tpod(v, q.second);
    tvec(v, spout), tvec(v, hole), tpod(v, me), tpod(v, faces), tvec(v, lens),
        tpod(v, edited);
    if (edited) {
      cut.shots.resize(v.count(cut.shots.size(), 60));
      for (auto &q : cut.shots)
        shot(v, q);
      cut.cast.resize(v.count(cut.cast.size(), 60));
      for (auto &q : cut.cast)
        motion(v, q);
      n = v.count(cut.bump.size(), 12);
      cut.bump.resize(n);
      for (auto &q : cut.bump)
        tpod(v, q.first), tpod(v, q.second);
      tpod(v, cut.film), tpod(v, cut.seed);
    }
    tvec(v, data), tvec(v, tab), tvec(v, tick);
    dent.resize(v.count(dent.size(), sizeof(Dent)));
    for (auto &q : dent)
      tpod(v, q.first), tpod(v, q.second);
    look.resize(v.count(look.size(), sizeof(Look)));
    for (auto &q : look)
      tpod(v, q.first), tpod(v, q.second);
    tvec(v, call), tpod(v, asked), tpod(v, marked), tpod(v, notes),
        tpod(v, recN), tpod(v, filling);
    mark.resize(v.count(mark.size(), sizeof(Fx::Mark)));
    for (auto &q : mark)
      tpod(v, q.first), tpod(v, q.second);
    tvec(v, note), tvec(v, kits), tvec(v, spot), tvec(v, bins), tvec(v, recT);
    rec.resize(v.count(rec.size(), 8));
    for (auto &q : rec)
      tvec(v, q);
  }

  // Between two pictures: what is small and changes. a, b: ticks.
  void grab(long a_, long b_, const Replay *r);

  // On a thread, at once: the rest. The oldest of it is written over a second
  // from now.
  void gather();

  bool write(const std::string &file);

  bool read(const std::string &file);

  static bool fits(const std::string &file);

  // In the second program, before the world is made: what the building of it
  // asks for.
  void before() const;

  void hang() const;

  // And after it: the recording takes the place of what has just begun.
  void after() const;

  static std::string standing(vec3 c);

  // Props that lay on the ground, as their tiles come in.
  void fell() const;
};

// ---- a job for the second program ----
struct ClipJob {
  std::string tape, out, ctl, cut; // out: without the ending. cut: a video to
                                   // shorten; without it the tape is filmed
  bool wide = false, mark = true;
  float from = 0, to = 1e6f; // seconds of the finished clip
  int fps = 30;
  bool write(const std::string &file) const;

  bool read(const std::string &file);

  // The finished video gets its name now. Nothing that is there already is ever
  // written over.
  static std::string settle(const std::string &part, const std::string &out);
};
// Shared with the second program while it works.
struct ClipCtl {
  std::atomic<int> play, state; // play: somebody plays, so go easy. state: 0
                                // loading, 1 filming, 2 done, 3 failed
  std::atomic<float> done;
  char text[1000]; // the file, or what went wrong
  float took[4]; // seconds: loading, filming, sound and packing; ms of work for
                 // a picture
  static ClipCtl *open(const std::string &file, bool make);
};

// ---- saving
// ------------------------------------------------------------------
struct Clips {
  bool mark = true, cue = true,
       wide = false; // options: the name in the corner, the hint after
                     // something big, the shape of new clips
  int secs = 15;
  enum Say { QUIET, SAVED, SORRY };
  Say say = QUIET;
  float sayT = 0;
  std::string news, last;   // news: what went wrong; last: the newest clip
  std::atomic<int> left{0}; // jobs not done yet
  float held = 0;           // how long the key is down
  bool wants = false;       // the page should open
  float grabMs = 0;

  // Where they go: the folder for videos of this computer. In tests
  // GRIDLOCK_CLIPS names another one, and without it nothing is kept.
  static std::string folder();

  static std::string cache();

  static bool make(const std::string &d);

  static std::string base(const std::string &f);

  static bool isWide(const std::string &f);
  static std::string tapeOf(const std::string &f);

  void tell(Say s, const std::string &what = "");
  // Whether there is anything to make one with. Says so when not.
  bool able();

  static double clock();
  struct Task {
    ClipJob job;
    std::shared_future<bool>
        tape; // its recording, on its way to the disk since Y was pressed. Only
              // the filming waits its turn
  };
  void save(bool replaying);

  // A shorter one, or the same in the other shape. The first stays as it is.
  void recut(const std::string &file, float from, float to, bool shape,
             bool whole);

  void push(const Task &t);

  float share() const;

  // ---- once a picture ----
  float cueT = 0, restT = 0, starsT = 0; // cueT: seconds the hint still stands;
                                         // restT: until the next one may come
  long cueA = 0;
  int cueSeen = -1, stars = 0;
  long trickSeen = -1;
  void see(const View &v, bool inside);

  // Something others would want to see: what the replay scores highly, and
  // getting away from three stars or more.
  void watch(float dt);

  // down: the key; tape: the replay is on. Short: save. Long: the page.
  void step(float dt, bool down, bool playing, bool tape);

  bool fresh = false; // the list on the page is out of date

  // ---- the hand that does the slow things ----
  void work();

  void tidy() const;

  static pid_t second(const std::string &jobs, const std::string &log);

  // Puts what the second program has to know on the disk. The name of the file,
  // or nothing.
  std::string order(Task &t, ClipCtl *&c);

  std::string film(Task &t);

  float took[4] = {};
  // The game closes. Whoever films goes on by himself, and gets what is still
  // waiting.
  void leave();

  Phone phone;

private:
  std::thread hand;
  std::mutex mx;
  std::condition_variable cv;
  std::deque<Task> todo;
  std::string result;
  bool made = false; // result is a file, else the reason why there is none
  std::atomic<ClipCtl *> ctl{nullptr};
  std::atomic<pid_t> pid{0};
  bool over = false, busy = false;
  std::atomic<int> serial{0};
};
extern Clips
    &clips; // never taken apart: its thread may outlive the last line of main
