// ============================================================================
//  27. CLIPS
//      Y saves the last seconds, or the replay on screen, as a video for the
//      phone. The game itself films nothing: it copies the recording, which
//      takes a millisecond or two, and starts itself a second time with the
//      copy (film.h). That one draws the pictures off screen, last in line for
//      processor and graphics, so that the street does not stutter. The page
//      CLIPS of the menu shows, cuts, sends and deletes what was saved.
// ============================================================================
#include <dirent.h>
#include <spawn.h>
#include <sys/resource.h>
#include <future>
#include "qr.h"
#include "phone.h"
extern char **environ;

// ---- other programs, always as a list of words and never through a shell ----
struct Tool {
  static bool have(const char *name) {
    const std::string path = getenv("PATH") ? getenv("PATH") : "";
    for (size_t a = 0, b; a <= path.size(); a = b + 1) {
      b = std::min(path.find(':', a), path.size());
      if (!access((path.substr(a, b - a) + "/" + name).c_str(), X_OK)) return true;
    }
    return false;
  }
  // in, out: files for it to read from and write to, -1 none. log: where its complaints go. env: added to the surroundings; "NAME" alone takes it away
  static pid_t run(const std::vector<std::string> &a, int in = -1, int out = -1, const std::string &log = "", const std::vector<std::string> &env = {}) {
    std::vector<char *> arg, sur;
    for (auto &s : a) arg.push_back((char *)s.c_str());
    arg.push_back(nullptr);
    for (char **e = environ; *e; e++) {
      const std::string n(*e, strcspn(*e, "="));
      bool ours = false;
      for (auto &s : env) ours |= s.substr(0, s.find('=')) == n;
      if (!ours) sur.push_back(*e);
    }
    for (auto &s : env)
      if (s.find('=') != std::string::npos) sur.push_back((char *)s.c_str());
    sur.push_back(nullptr);
    posix_spawn_file_actions_t f;
    posix_spawn_file_actions_init(&f);
    if (in >= 0) posix_spawn_file_actions_adddup2(&f, in, 0);
    else posix_spawn_file_actions_addopen(&f, 0, "/dev/null", O_RDONLY, 0);
    if (out >= 0) posix_spawn_file_actions_adddup2(&f, out, 1);
    else posix_spawn_file_actions_addopen(&f, 1, "/dev/null", O_WRONLY, 0);
    posix_spawn_file_actions_addopen(&f, 2, log.empty() ? "/dev/null" : log.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    pid_t p = 0;
    if (posix_spawnp(&p, arg[0], &f, nullptr, arg.data(), sur.data())) p = 0;
    posix_spawn_file_actions_destroy(&f);
    return p;
  }
  static bool wait(pid_t p, int most = 300) {  // most: seconds. What hangs is ended, or everything behind it would wait for ever
    int st = 0;
    if (p <= 0) return false;
    for (int i = 0; !waitpid(p, &st, WNOHANG); i++) {
      if (i == most * 100) kill(p, SIGKILL);
      usleep(10000);
    }
    return WIFEXITED(st) && !WEXITSTATUS(st);
  }
  static bool pair(int p[2]) {
    if (pipe(p)) return false;
    for (int i : {0, 1}) fcntl(p[i], F_SETFD, FD_CLOEXEC);
    return true;
  }
  // The graphics card's own encoder where there is one: it costs the game next to nothing.
  static std::vector<std::string> h264() {
    static const bool card = wait(run({"ffmpeg", "-v", "error", "-f", "lavfi", "-i", "color=black:s=256x256:d=0.1", "-c:v", "h264_nvenc", "-f", "null", "-"}));
    std::vector<std::string> o = card ? std::vector<std::string>{"-c:v", "h264_nvenc", "-preset", "p5", "-rc", "vbr", "-cq", "21", "-b:v", "0", "-maxrate", "12M", "-bufsize", "18M"}
                                      : std::vector<std::string>{"-c:v", "libx264", "-preset", "veryfast", "-crf", "20", "-maxrate", "12M", "-bufsize", "18M"};
    for (const char *s : {"-profile:v", "high", "-pix_fmt", "yuv420p", "-g", "60", "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709", "-color_range", "tv"}) o.push_back(s);
    return o;
  }
};

// ---- the recording as a file -------------------------------------------------
// Everything a replay looks at, for one stretch of time. Raw numbers as they lie in memory, so only the very same program can read them: stamp tells.
struct TapeOut {
  static const bool reads = false;
  std::vector<uint8_t> o;
  bool ok = true;
  void raw(void *p, size_t n) { o.insert(o.end(), (uint8_t *)p, (uint8_t *)p + n); }
  size_t count(size_t n, size_t) { return raw(&n, sizeof n), n; }
};
struct TapeIn {
  static const bool reads = true;
  const uint8_t *p, *end;
  bool ok = true;
  void raw(void *to, size_t n) {
    if (!ok || n > (size_t)(end - p)) ok = false, memset(to, 0, n);
    else memcpy(to, p, n), p += n;
  }
  size_t count(size_t, size_t each) {
    size_t n = 0;
    raw(&n, sizeof n);
    if (n > (size_t)(end - p) / std::max<size_t>(1, each)) ok = false, n = 0;
    return n;
  }
};
template <class V, class T>
static void tpod(V &v, T &x) {
  static_assert(std::is_trivially_copyable<T>::value, "only plain numbers");
  v.raw((void *)&x, sizeof x);
}
template <class V, class T>
static void tvec(V &v, std::vector<T> &x) {
  static_assert(std::is_trivially_copyable<T>::value, "only plain numbers");
  const size_t n = v.count(x.size(), sizeof(T));
  if (V::reads) x.resize(n);
  if (n) v.raw((void *)x.data(), n * sizeof(T));
}
template <class V>
static void tstr(V &v, std::string &x) {
  const size_t n = v.count(x.size(), 1);
  if (V::reads) x.resize(n);
  if (n) v.raw(&x[0], n);
}
struct Lens {
  long n = -1;
  bool inside = false;
  View v;
  long wall = 0;  // the second on the clocks: digital billboards go by it
};  // the camera of the player at tick n. inside: at the wheel, which is no picture for others
static std::vector<Lens> gLens;

struct ClipTape {
  struct Pocket;  // Squirrel's small, portable cut from the same recording
  static const int DP = DentPool::N;
  std::string stamp, city;
  Env env;
  long a = 0, b = 0, start = 0;  // ticks. start: where the clip begins, a little after a, so that its sound is under way
  bool music = true;
  std::vector<std::pair<int, uint32_t>> own;  // written parts of props in the order of World::own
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
    int slot, who;  // slot: 0 on in Missions::act, 100 on in host, 200 the old lady at the crosswalk
    Look look;
    std::vector<CastMember::Past> past;
  };
  std::vector<Actor> cast;
  static CastMember *actor(int slot) {
    return slot == 200 ? &deeds.lady : slot >= 100 && slot < 100 + DEF_N ? &missions.host[slot - 100] : slot >= 0 && slot < 8 ? &missions.act[slot] : nullptr;
  }
  // Which ads hung where when Y was pressed. The second program is never online and would put up others.
  struct Hung {
    bool online = false;
    int today = 0, key = -1;
    std::vector<std::string> ad;  // the numbers below mean these: the list may have changed before a twin is made
    struct At {
      vec3 p;
      int shown[4];
    };
    std::vector<At> at;
    std::vector<std::pair<uint32_t, Ads::Bus>> bus;
    std::vector<vec3> down;  // boards that lay on the ground before it begins
  } hung;
  static std::string adName(const Ads::Ad &a) { return a.id + "/" + a.place + "/" + a.file; }
  std::vector<Lens> lens;
  Replay cut;
  bool edited = false;
  // from here on filled by a thread, out of rings that are not written again for seconds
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
  std::vector<Custom> kits;  // what VehS::kit means
  std::vector<Rounds::Set> bins;  // those further off than a Snap goes
  std::vector<float> recT;
  std::vector<std::vector<Traffic::FarS>> rec;

  static std::string self() {  // which build this is
    struct stat s = {};
    stat("/proc/self/exe", &s);
    return fmt("clip 1 %lld %lld %zu %zu", (long long)s.st_size, (long long)s.st_mtime, sizeof(Snap), sizeof(Shot));
  }
  template <class V>
  static void curve(V &v, Curve &c) {
    tpod(v, c.t0), tvec(v, c.v);
  }
  template <class V>
  static void shot(V &v, Shot &s) {
    tpod(v, s.type), tpod(v, s.who), tpod(v, s.a), tpod(v, s.b);
    for (float *f : {&s.speed, &s.side, &s.pace, &s.a0, &s.a1, &s.w, &s.fov, &s.tall, &s.dof, &s.shake}) tpod(v, *f);
    tpod(v, s.fix), tpod(v, s.dir), curve(v, s.eye), curve(v, s.aim), tvec(v, s.ramp), tpod(v, s.flash), tpod(v, s.whip), tpod(v, s.v);
  }
  template <class V>
  static void motion(V &v, Motion &m) {
    tpod(v, m.who);
    for (Curve *c : {&m.body, &m.dir, &m.floor, &m.size, &m.calm}) curve(v, *c);
    tpod(v, m.a), tpod(v, m.b);
  }
  template <class V>
  void each(V &v) {
    tstr(v, stamp);
    if (V::reads && stamp != self()) {
      v.ok = false;
      return;
    }
    tstr(v, city), tpod(v, env), tpod(v, a), tpod(v, b), tpod(v, start), tpod(v, music);
    size_t n = v.count(own.size(), 8);
    own.resize(n);
    for (auto &q : own) tpod(v, q.first), tpod(v, q.second);
    tvec(v, broken);
    house.resize(v.count(house.size(), 13));
    for (auto &q : house) tpod(v, q.id), tpod(v, q.hurt), tpod(v, q.at), tpod(v, q.down), tvec(v, q.hole);
    // Keep the four old sets of looks in place. New measurements follow the last recording.
    constexpr size_t bytes = offsetof(Look, sculpt);
    static_assert(bytes == 248, "released size of Look");
    cast.resize(v.count(cast.size(), bytes));
    for (auto &q : cast) tpod(v, q.slot), tpod(v, q.who), v.raw(&q.look, bytes), tvec(v, q.past);
    tpod(v, hung.online), tpod(v, hung.today), tpod(v, hung.key);
    hung.ad.resize(v.count(hung.ad.size(), 8));
    for (auto &q : hung.ad) tstr(v, q);
    tvec(v, hung.at), tvec(v, hung.down);
    hung.bus.resize(v.count(hung.bus.size(), sizeof(Ads::Bus)));
    for (auto &q : hung.bus) tpod(v, q.first), tpod(v, q.second);
    tvec(v, spout), tvec(v, hole), v.raw(&me, bytes);
    for (auto &l : faces) v.raw(&l, bytes);
    tvec(v, lens), tpod(v, edited);
    if (edited) {
      cut.shots.resize(v.count(cut.shots.size(), 60));
      for (auto &q : cut.shots) shot(v, q);
      cut.cast.resize(v.count(cut.cast.size(), 60));
      for (auto &q : cut.cast) motion(v, q);
      n = v.count(cut.bump.size(), 12);
      cut.bump.resize(n);
      for (auto &q : cut.bump) tpod(v, q.first), tpod(v, q.second);
      tpod(v, cut.film), tpod(v, cut.seed);
    }
    tvec(v, data), tvec(v, tab), tvec(v, tick);
    dent.resize(v.count(dent.size(), sizeof(Dent)));
    for (auto &q : dent) tpod(v, q.first), tpod(v, q.second);
    look.resize(v.count(look.size(), bytes));
    for (auto &q : look) tpod(v, q.first), v.raw(&q.second, bytes);
    tvec(v, call), tpod(v, asked), tpod(v, marked), tpod(v, notes), tpod(v, recN), tpod(v, filling);
    mark.resize(v.count(mark.size(), sizeof(Fx::Mark)));
    for (auto &q : mark) tpod(v, q.first), tpod(v, q.second);
    tvec(v, note), tvec(v, kits), tvec(v, spot), tvec(v, bins), tvec(v, recT);
    rec.resize(v.count(rec.size(), 8));
    for (auto &q : rec) tvec(v, q);
    size_t size = sizeof(Sculpt);
    if constexpr (V::reads) {
      if (v.p == v.end) size = 0;
      else if ((size = v.count(0, 65 + cast.size() + look.size())) == 0 || size > sizeof(Sculpt)) {
        v.ok = false;
        return;
      }
    } else v.count(size, 1);
    const auto detail = [&](Look &l) {
      if (V::reads) l.sculpt = {};
      if (size) v.raw(&l.sculpt, size);
    };
    detail(me);
    for (auto &l : faces) detail(l);
    for (auto &q : cast) detail(q.look);
    for (auto &q : look) detail(q.second);
  }

  // Between two pictures: what is small and changes. a, b: ticks.
  void grab(long a_, long b_, const Replay *r) {
    a = std::max(a_ - 200, recd.oldest() + (recd.oldest() ? 120 : 0)), b = std::min(b_, recd.count - 1), start = std::max(a, a_);  // a second of room: the ring is being written while the thread reads it
    stamp = self();
    city = gTown.file;
    env = gEnv;
    music = snd.music;
    for (auto &q : W.own) own.push_back({q.kind, q.tag});
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE)
        for (int i = t->prop0; i < t->prop0 + t->nprop; i++)
          if (const Prop &q = W.props[i]; q.broken) broken.push_back({q.kind, q.brokenAt, q.p});
    for (int id : gWrecks.hurt()) {
      const Wreck w = gWrecks.of(id);
      house.push_back({id, w.hurt, w.at, w.down, w.hole});
    }
    hung.online = ads.online, hung.today = ads.today, hung.key = ads.key;
    for (auto &q : ads.all) hung.ad.push_back(adName(q));
    for (auto &q : ads.spot) {
      hung.at.push_back({q.p, {}});
      std::copy(q.shown, q.shown + 4, hung.at.back().shown);
    }
    hung.bus.assign(ads.bus.begin(), ads.bus.end());
    for (auto &q : ads.board)
      if (q.down) hung.down.push_back(q.p), broken.push_back({PR_BB_FRAME + q.kind, -1e9f, q.p});
    spout = fx.spout;
    hole = holes.all;
    bins = rounds.set;
    kits = gKits.all;
    me = player.look;
    std::copy(police.faces, police.faces + 64, faces);
    asked = fx.asked, marked = fx.marked, notes = snd.notes, recN = traffic.recN, filling = fx.filling;
    if ((edited = r != nullptr)) cut.shots = r->shots, cut.cast = r->cast, cut.bump = r->bump, cut.film = r->film, cut.seed = r->seed;
    for (int i = 0; i <= 200; i++)
      if (const CastMember *q = actor(i); q && !q->past.empty() && q->past.back().t > recd.head(a).t) cast.push_back({i, q->who, q->look, q->past});
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};  // parked cars along his way. Here and not on the thread: the list grows and moves in memory as he drives
    for (long i = a; i <= b; i += 30) {
      const vec3 p = recd.head(i).pos;
      lo = {std::min(lo.x, p.x), std::min(lo.y, p.z)}, hi = {std::max(hi.x, p.x), std::max(hi.y, p.z)};
    }
    for (auto &q : traffic.spot)
      if (q.p.x > lo.x - 330 && q.p.x < hi.x + 330 && q.p.z > lo.y - 330 && q.p.z < hi.y + 330 && q.kind >= 0) spot.push_back(q);
    for (long i = a; i <= b && !gLens.empty(); i++)
      if (const Lens &l = gLens[i % Recorder::CAP]; l.n == i) lens.push_back(l);
  }
  // On a thread, at once: the rest. The oldest of it is written over a second from now.
  void gather() {
    std::vector<uint32_t> was(Recorder::SLOTS, ~0u), at(Recorder::SLOTS);
    std::set<int> bent, worn;
    const size_t H = Recorder::HEAD, L = sizeof(Snap) - Recorder::TAIL;
    for (long i = a; i <= b; i++) {
      Recorder::Tick t = recd.tick_[i % Recorder::CAP];
      const uint8_t *h = &recd.ring[t.head];
      t.head = (uint32_t)data.size(), t.from = 0, t.dents = 0;
      data.insert(data.end(), h, h + H + L);
      tick.push_back(t);
      const uint32_t *row = &recd.tab[i % Recorder::CAP * Recorder::SLOTS];
      Recorder::slots([&](int k, size_t, size_t size, int) {
        const uint32_t o = row[k] & ~1u;
        if (o != was[k]) {
          was[k] = o, at[k] = (uint32_t)data.size();
          const uint8_t *q = &recd.ring[o];
          data.insert(data.end(), q, q + size);
          if (k < NPC_ALL) worn.insert(((const NpcS *)q)->look);
          else if (k >= NPC_ALL + BIRD_N && k < NPC_ALL + BIRD_N + VEH_MAX) bent.insert(((const VehS *)q)->dent);
          else if (k >= Recorder::SLOTS - FAR_N / Recorder::CLUMP)
            for (int j = 0; j < Recorder::CLUMP; j++)
              if (const FarS &f = ((const FarS *)q)[j]; f.link >= 0) worn.insert(f.look);
        }
        tab.push_back(at[k] | (row[k] & 1));
      });
    }
    for (int i : bent)
      if (i >= 0 && i < DP) dent.push_back({i, gDents.d[i]});
    for (int i : worn)
      if (i >= 0) look.push_back({i, gWardrobe[i]});
    const float t0 = ((const Snap *)&data[tick[0].head])->t - 4;
    for (long i = std::max(0L, asked - Fx::LOG); i < asked; i++)
      if (const auto &q = fx.log[i % Fx::LOG]; q.t > t0) call.push_back(q);
    for (long i = std::max(0L, marked - (env.snow > .5f ? Fx::MARKS : 5000)); i < marked; i++) mark.push_back({(int)(i % Fx::MARKS), fx.marks[i % Fx::MARKS]});
    for (long i = std::max(0L, notes - Audio::NOTES); i < notes; i++)
      if (const auto &q = snd.note[i % Audio::NOTES]; q.t > t0) note.push_back(q);
    for (long i = std::max(0L, recN - Traffic::FAR_N + 30); i < recN; i++)
      if (traffic.recT[i % Traffic::FAR_N] > t0) recT.push_back(traffic.recT[i % Traffic::FAR_N]), rec.push_back(traffic.rec[i % Traffic::FAR_N]);
  }
  bool write(const std::string &file) {
    TapeOut o;
    o.o.reserve(data.size() + tab.size() * 4 + (8u << 20));
    each(o);
    const std::string part = file + ".part";
    FILE *f = fopen(part.c_str(), "wb");
    if (!f) return false;
    const bool ok = fwrite(o.o.data(), 1, o.o.size(), f) == o.o.size();
    return !fclose(f) && ok && !rename(part.c_str(), file.c_str());
  }
  bool read(const std::string &file) {
    std::vector<uint8_t> s;
    FILE *f = fopen(file.c_str(), "rb");
    struct stat st;
    if (!f) return false;
    if (!fstat(fileno(f), &st)) s.resize((size_t)st.st_size), s.resize(fread(s.data(), 1, s.size(), f));
    fclose(f);
    TapeIn in{s.data(), s.data() + s.size()};
    each(in);
    return in.ok && b >= a && tick.size() == (size_t)(b - a + 1) && tab.size() == tick.size() * Recorder::SLOTS && data.size() < Recorder::BYTES;
  }
  static bool fits(const std::string &file) {  // made by this very program?
    char s[200] = "";
    size_t n = 0;
    FILE *f = fopen(file.c_str(), "rb");
    if (!f) return false;
    const std::string me = self();
    const bool ok = fread(&n, sizeof n, 1, f) == 1 && n == me.size() && n < sizeof s && fread(s, 1, n, f) == n && me == std::string(s, n);
    fclose(f);
    return ok;
  }
  // In the second program, before the world is made: what the building of it asks for.
  void before() const {
    gEnv = env;
    for (auto &q : own) {
      W.ownAt[(uint64_t)q.first << 32 | q.second] = (int)W.own.size();
      W.own.push_back({q.first, q.second, {}});
    }
    for (auto &q : house) gWrecks.all[q.id] = {q.hurt, q.at, q.down, q.hole};
  }
  void hang() const {  // the ads, as he saw them
    ads.film = true;
    ads.online = hung.online, ads.today = hung.today, ads.key = hung.key;
    std::vector<int> is;  // number then, number now
    for (auto &n : hung.ad) {
      is.push_back(-1);
      for (size_t i = 0; i < ads.all.size() && is.back() < 0; i++)
        if (adName(ads.all[i]) == n) is.back() = (int)i;
    }
    const auto now = [&](int i) { return i >= 0 && i < (int)is.size() ? is[i] : -1; };
    ads.spots();
    for (size_t i = 0; i < ads.spot.size() && i < hung.at.size(); i++)
      if (len(ads.spot[i].p - hung.at[i].p) < 1)
        for (int k = 0; k < 4; k++) ads.spot[i].shown[k] = now(hung.at[i].shown[k]);
    for (auto &q : hung.bus) {
      Ads::Bus b = q.second;
      for (int &i : b.ad) i = now(i);
      b.key = ads.key, b.seen = 0;
      ads.bus[q.first] = b;
    }
    for (auto &q : ads.board)
      for (auto &p : hung.down) q.down |= len(q.p - p) < .1f;
  }
  // And after it: the recording takes the place of what has just begun.
  void after() const {
    recd.ring.assign(Recorder::BYTES, 0);
    recd.tab.assign((size_t)Recorder::CAP * Recorder::SLOTS, 0);
    recd.tick_.assign(Recorder::CAP, {});
    std::copy(data.begin(), data.end(), recd.ring.begin());
    for (long i = a; i <= b; i++) {
      recd.tick_[i % Recorder::CAP] = tick[i - a];
      std::copy_n(&tab[(i - a) * Recorder::SLOTS], Recorder::SLOTS, &recd.tab[i % Recorder::CAP * Recorder::SLOTS]);
    }
    recd.pos = data.size(), recd.count = b + 1, recd.low = a;
    recd.load(recd.now, b, b, &recd.tab[b % Recorder::CAP * Recorder::SLOTS]);
    for (auto &q : dent) gDents.d[q.first] = q.second;
    for (auto &q : look) gWardrobe.set(q.first, q.second);
    for (auto &q : cast)
      if (CastMember *m = actor(q.slot)) m->who = q.who, m->look = q.look, m->past = q.past;
    player.look = me;
    std::copy(faces, faces + 64, police.faces);
    fx.log.assign(Fx::LOG, {});
    std::copy(call.begin(), call.end(), fx.log.begin());
    fx.asked = (long)call.size();
    fx.marks.assign(Fx::MARKS, {});
    for (auto &q : mark) fx.marks[q.first] = q.second;
    fx.marked = marked, fx.filling = filling, fx.spout = spout;
    holes.all = hole;
    fx.live = recd.now.t + 100;  // all of it is past
    snd.note.assign(Audio::NOTES, {});
    std::copy(note.begin(), note.end(), snd.note.begin());
    snd.notes = snd.told = (long)note.size();
    snd.music = music, snd.station = ST_OFF;  // the game's own tape at most, never a real station
    traffic.spot = spot;
    if (kits.size() > 1) gKits.all = kits;
    rounds.set = bins;
    hang();
    traffic.rec.assign(Traffic::FAR_N, {}), traffic.recT.assign(Traffic::FAR_N, -1e9f);
    traffic.recN = (long)rec.size();
    std::copy(rec.begin(), rec.end(), traffic.rec.begin()), std::copy(recT.begin(), recT.end(), traffic.recT.begin());
  }
  static std::string standing(vec3 c) {  // for tests: how many cars are parked round here, how many of them at houses, their numbers added up, and the ads
    int n = 0, home = 0;
    uint32_t sum = 0;
    for (auto &k : traffic.spot)
      if (k.kind >= 0 && k.in && gTime - k.gone > 900 && len(flat(k.p - c)) < 200) n++, home += k.home, sum += k.id * 2654435761u;
    std::string hung;  // and which ads hang round here
    for (size_t i = 0; i < ads.spot.size(); i++)
      if (len(flat(ads.spot[i].p - c)) < 300)
        for (int k = 0; k < ads.spot[i].n; k++) hung += " " + (ads.spot[i].shown[k] < 0 ? "-" : ads.all[ads.spot[i].shown[k]].id);
    return fmt("%d parked, %d at houses, sum %08x, ads%s:", n, home, sum, ads.online ? " online" : "") + hung;
  }
  // Props that lay on the ground, as their tiles come in.
  void fell() const {
    static int seen = -1;
    if (broken.empty() || seen == W.version) return;
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE)
        for (int i = t->prop0; i < t->prop0 + t->nprop; i++)
          if (!W.props[i].broken)
            for (auto &q : broken)
              if (q.kind == W.props[i].kind && fabsf(q.p.x - W.props[i].p.x) < .02f && fabsf(q.p.z - W.props[i].p.z) < .02f) {
                W.breakProp(i);
                W.props[i].brokenAt = q.at;
              }
    seen = W.version;
  }
};

// ---- a job for the second program ----
struct ClipJob {
  std::string tape, out, ctl, cut;  // out: without the ending. cut: a video to shorten; without it the tape is filmed
  bool wide = false, mark = true;
  float from = 0, to = 1e6f;  // seconds of the finished clip
  int fps = 30;
  bool write(const std::string &file) const {
    FILE *f = fopen(file.c_str(), "w");
    if (!f) return false;
    fprintf(f, "%s\n%s\n%s\n%s\n%d %d %g %g %d\n", tape.c_str(), out.c_str(), ctl.c_str(), cut.c_str(), wide, mark, from, to, fps);
    return !fclose(f);
  }
  bool read(const std::string &file) {
    FILE *f = fopen(file.c_str(), "r");
    if (!f) return false;
    char l[4096];
    int n = 0, w = 0, m = 0;
    for (std::string *s : {&tape, &out, &ctl, &cut})
      if (fgets(l, sizeof l, f)) *s = std::string(l, strcspn(l, "\n")), n++;
    const bool ok = n == 4 && fscanf(f, "%d %d %f %f %d", &w, &m, &from, &to, &fps) == 5 && fps >= 10 && fps <= 60;
    fclose(f);
    wide = w, mark = m;
    return ok;
  }
  // The finished video gets its name now. Nothing that is there already is ever written over.
  static std::string settle(const std::string &part, const std::string &out) {
    for (int i = 1; i < 1000; i++) {
      const std::string to = out + (i > 1 ? fmt(" (%d)", i) : "") + ".mp4";
      if (!link(part.c_str(), to.c_str())) return unlink(part.c_str()), to;
      if (errno == EEXIST) continue;
      if (access(to.c_str(), F_OK) && !rename(part.c_str(), to.c_str())) return to;  // a disk without links
      if (access(to.c_str(), F_OK)) break;
    }
    return "";
  }
};
// Shared with the second program while it works.
struct ClipCtl {
  std::atomic<int> play, state;  // play: somebody plays, so go easy. state: 0 loading, 1 filming, 2 done, 3 failed
  std::atomic<float> done;
  char text[1000];  // the file, or what went wrong
  float took[4];    // seconds: loading, filming, sound and packing; ms of work for a picture
  static ClipCtl *open(const std::string &file, bool make) {
    const int f = ::open(file.c_str(), O_RDWR | (make ? O_CREAT | O_TRUNC : 0) | O_CLOEXEC, 0600);
    if (f < 0) return nullptr;
    void *p = MAP_FAILED;
    if (!ftruncate(f, sizeof(ClipCtl))) p = mmap(nullptr, sizeof(ClipCtl), PROT_READ | PROT_WRITE, MAP_SHARED, f, 0);
    ::close(f);
    return p == MAP_FAILED ? nullptr : (ClipCtl *)p;
  }
};

// ---- saving ------------------------------------------------------------------
struct Clips {
  bool mark = true, cue = true, wide = false;  // options: the name in the corner, the hint after something big, the shape of new clips
  int secs = 15;
  enum Say { QUIET, SAVED, SORRY };
  Say say = QUIET;
  float sayT = 0;
  bool offers() const { return say == SAVED && sayT < 9 && left == 0; }  // the corner says a clip is saved, and Y sends it
  std::string news, last;  // news: what went wrong; last: the newest clip
  std::atomic<int> left{0};  // jobs not done yet
  float held = 0;            // how long the key is down
  bool wants = false;        // the page should open
  bool send = false;         // and with the newest clip on its way to the phone
  float grabMs = 0;

  // Where they go: the folder for videos of this computer. In tests GRIDLOCK_CLIPS names another one, and without it nothing is kept.
  static std::string folder() {
    static const std::string at = []() -> std::string {
      if (const char *e = getenv("GRIDLOCK_CLIPS")) return e;
      if (getenv("GRIDLOCK_SHOTS")) return "";
      const std::string h = getenv("HOME") ? getenv("HOME") : "";
      if (h.empty()) return "";
#ifdef __linux__
      const std::string conf = getenv("XDG_CONFIG_HOME") ? getenv("XDG_CONFIG_HOME") : h + "/.config";
      std::string v = h + "/Videos";
      if (FILE *f = fopen((conf + "/user-dirs.dirs").c_str(), "r")) {  // what xdg-user-dir reads
        char l[2000], p[2000];
        while (fgets(l, sizeof l, f))
          if (sscanf(l, " XDG_VIDEOS_DIR=\"%1999[^\"]\"", p) == 1) v = !strncmp(p, "$HOME", 5) ? h + (p + 5) : p;
        fclose(f);
      }
      if (v == h || v == h + "/") v = h + "/Videos";
#else
      const std::string v = h + "/Movies";
#endif
      return v + "/Forest City";
    }();
    return at;
  }
  static std::string cache() {
    if (getenv("GRIDLOCK_CLIPS")) return folder() + "/.work";
    const char *c = getenv("XDG_CACHE_HOME"), *h = getenv("HOME");
    return (c && *c == '/' ? std::string(c) : std::string(h ? h : "") + "/.cache") + "/forest-city-clips";
  }
  static bool make(const std::string &d) {
    for (size_t i = 1; i <= d.size(); i++)
      if (i == d.size() || d[i] == '/') mkdir(d.substr(0, i).c_str(), 0755);
    return !access(d.c_str(), W_OK);
  }
  static std::string base(const std::string &f) {  // the name without folder and ending
    const std::string n = f.substr(f.rfind('/') + 1);
    return n.size() > 4 && n.substr(n.size() - 4) == ".mp4" ? n.substr(0, n.size() - 4) : n;
  }
  static bool isWide(const std::string &f) { return base(f).find(" wide") != std::string::npos; }
  static std::string tapeOf(const std::string &f) {  // its recording, if it is still kept
    std::string n = base(f);
    if (n.find(" cut") != std::string::npos) return "";
    if (const size_t k = n.find(" wide"); k != std::string::npos) n = n.substr(0, k);
    return cache() + "/" + n + ".tape";
  }
  void tell(Say s, const std::string &what = "") { say = s, sayT = 0, news = what; }
  // Whether there is anything to make one with. Says so when not.
  bool able() {
#ifndef __linux__
    return tell(SORRY, "Saving clips works only on Linux for now."), false;
#endif
    static double at = -9;
    static bool have = false;
    if (const double t = clock(); !have && t - at > 2) at = t, have = Tool::have("ffmpeg");
    if (!have) return tell(SORRY, "Clips need ffmpeg. Install it with: sudo apt install ffmpeg"), false;
    if (folder().empty() || !make(folder()) || !make(cache())) return tell(SORRY, "The clip cannot be saved in " + folder() + "."), false;
    return true;
  }
  static double clock() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
  struct Task {
    ClipJob job;
    std::shared_future<bool> tape;  // its recording, on its way to the disk since Y was pressed. Only the filming waits its turn
  };
  void save(bool replaying) {
    if (!able()) return;
    if (left >= 5) return tell(SORRY, "Five clips are being made. Try again in a moment.");
    const double t0 = clock();
    Task t;
    const auto tape = std::make_shared<ClipTape>();
    if (replaying) {
      double a = 1e18, b = 0;
      for (auto &s : replay.shots) a = std::min(a, s.a), b = std::max(b, s.b);
      tape->grab((long)a - 60, (long)b + 60, &replay);
    } else {
      long a = recd.count - 1 - secs * 120;
      if (cueT > 0 && cueA > 0) a = std::min(a, cueA);
      tape->grab(a, recd.count - 1, nullptr);
    }
    if (sports.lastTick >= tape->start && sports.lastTick <= recd.count) return tell(SORRY, "A game of sports cannot be saved as a clip yet. [Z] shows it again.");
    if (tape->b - tape->start < 240) return tell(SORRY, "Nothing on tape yet. Play for a few seconds first.");
    char when[80];
    const time_t now = time(nullptr);
    strftime(when, sizeof when, "Forest City %Y-%m-%d %H.%M.%S", localtime(&now));
    static std::string used, name;  // twice in a second makes two clips
    name = when == used ? name + "+" : when, used = when;
    t.job.tape = cache() + "/" + name + ".tape";
    t.job.out = folder() + "/" + name + (wide ? " wide" : "");
    t.job.wide = wide, t.job.mark = mark;
    t.tape = std::async(std::launch::async, [tape, to = t.job.tape] { return tape->gather(), tape->write(to); }).share();
    push(t);
    cueT = 0;
    snd.play(SX_TAPE, .5f, 0, 1.4f);
    grabMs = (float)(clock() - t0) * 1000;
  }
  // A shorter one, or the same in the other shape. The first stays as it is.
  void recut(const std::string &file, float from, float to, bool shape, bool whole) {
    if (!able()) return;
    Task t;
    t.job.wide = shape, t.job.mark = mark, t.job.from = from, t.job.to = to;
    std::string n = base(file);
    if (shape == isWide(file)) {
      t.job.cut = file, t.job.out = folder() + "/" + n + (n.find(" cut") == std::string::npos ? " cut" : "");
    } else {
      t.job.tape = tapeOf(file);
      if (const size_t k = n.find(" wide"); k != std::string::npos) n = n.substr(0, k);
      t.job.out = folder() + "/" + n + (shape ? " wide" : "") + (whole ? "" : " cut");
    }
    push(t);
  }
  void push(const Task &t) {
    {
      std::lock_guard<std::mutex> l(mx);
      todo.push_back(t);
      left++;
    }
    cv.notify_one();
    if (!hand.joinable()) hand = std::thread([this] { work(); });
    if (say != SORRY || sayT > 1) say = QUIET;
  }
  float share() const {
    const ClipCtl *c = ctl;
    return c ? c->done.load() : 0;
  }

  // ---- once a picture ----
  float cueT = 0, restT = 0, starsT = 0;  // cueT: seconds the hint still stands; restT: until the next one may come
  long cueA = 0;
  int cueSeen = -1, stars = 0;
  long trickSeen = -1;
  void see(const View &v, bool inside) {  // the player's own camera, kept as long as the recording
    static long at = -1;
    const long n = recd.count - 1, wall = (long)time(nullptr);
    if (n < 0) return;
    if (gLens.empty()) gLens.resize(Recorder::CAP);
    const Lens was = at >= 0 ? gLens[at % Recorder::CAP] : Lens();
    if (n - at > 8 || n < at) at = n - 1;
    for (long i = std::max(at + 1, 0L); i < n; i++) {
      const float k = (float)(i - at) / (n - at);
      Lens l{i, inside, v, wall};
      if (was.n == at && len(was.v.eye - v.eye) < 4) l.v.eye = lerp(was.v.eye, v.eye, k), l.v.at = lerp(was.v.at, v.at, k), l.v.fov = lerp(was.v.fov, v.fov, k), l.v.keep = lerp(was.v.keep, v.keep, k);
      gLens[i % Recorder::CAP] = l;
    }
    gLens[n % Recorder::CAP] = {n, inside, v, wall};
    at = n;
  }
  // Something others would want to see: what the replay scores highly, and getting away from three stars or more.
  void watch(float dt) {
    restT = std::max(0.f, restT - dt), cueT = std::max(0.f, cueT - dt);
    long a = 0;
    const auto big = [](const Moment &m) {  // a jump of thirty metres, a line of some 1200 points, a crash at 70 km/h
      bool leap = false;
      for (auto &q : m.beat) leap |= q.kind == BT_LEAP;
      return m.worth >= (m.trick ? .6f : leap ? .48f : .75f);
    };
    if (const Moment *m = moments.best(); m && m->id != cueSeen && big(*m) && recd.count - m->t1 > 100 && recd.count - m->t1 < 900) {
      cueSeen = m->id;
      a = (m->trick ? m->rec.t0 : m->beat.empty() ? recd.count : m->beat[0].a) - 300;
    }
    if (hero.heat > 0) stars = std::max(stars, hero.stars());
    else {
      if (stars >= 3 && !hero.dead && !hero.busted) a = recd.count - 15 * 120;
      stars = 0;
    }
    if (hero.dead || hero.busted) stars = 0;
    if (a && cue && restT <= 0 && !folder().empty()) cueT = 8, restT = 200, cueA = a;
  }
  // down: the key; tape: the replay is on. Short: save. Long: the page.
  void step(float dt, bool down, bool playing, bool tape) {
    sayT += dt;
    if (playing) watch(dt);
    if (!playing && !tape) down = false, held = 0;
    if (down) {
      held += dt;
      if (held > .45f && held < 90) wants = true, held = 99;
    } else {
      if (held > 0 && held < 90) {
        if (offers()) wants = send = true;
        else save(tape);
      }
      held = 0;
    }
    if (ClipCtl *c = ctl) c->play = playing || tape;
    std::lock_guard<std::mutex> l(mx);
    if (!result.empty()) {
      const bool ok = made;
      if (ok) last = result, fresh = true;
      tell(ok ? SAVED : SORRY, ok ? "" : result);
      result.clear();
    }
  }
  bool fresh = false;  // the list on the page is out of date

  // ---- the hand that does the slow things ----
  void work() {
    for (;;) {
      Task t;
      {
        std::unique_lock<std::mutex> l(mx);
        cv.wait(l, [&] { return !todo.empty() || over; });
        if (todo.empty()) return;
        t = todo.front(), todo.pop_front();
        busy = true;
      }
      const std::string r = film(t);
      std::lock_guard<std::mutex> l(mx);
      made = !access(r.c_str(), F_OK);  // a file or the reason why not: told apart by the file, not by how its name begins
      if (!made) fprintf(stderr, "clip: %s\n", r.c_str());
      result = r, busy = false;
      left--;
    }
  }
  void tidy() const {  // the newest eight recordings stay, so that a clip can be made again in another shape
    std::vector<std::pair<time_t, std::string>> all;
    const auto each = [](const std::string &in, const std::function<void(const std::string &, const std::string &, time_t)> &f) {
      DIR *d = opendir(in.c_str());
      while (dirent *e = d ? readdir(d) : nullptr) {
        const std::string n = e->d_name, end = n.substr(std::min(n.size(), n.rfind('.')));
        if (struct stat s; !stat((in + "/" + n).c_str(), &s) && S_ISREG(s.st_mode)) f(in + "/" + n, end, s.st_mtime);
      }
      if (d) closedir(d);
    };
    const time_t old = time(nullptr) - 86400;  // what a computer that was switched off in the middle left behind
    each(cache(), [&](const std::string &f, const std::string &end, time_t at) {
      if (end == ".tape") all.push_back({at, f});
      else if (at < old && (end == ".ctl" || end == ".job" || end == ".log" || end == ".film" || end == ".sound" || end == ".part")) unlink(f.c_str());
    });
    each(folder(), [&](const std::string &f, const std::string &end, time_t at) {
      if (at < old && end == ".part" && base(f).compare(0, 12, "Forest City ") == 0) unlink(f.c_str());
    });
    std::sort(all.rbegin(), all.rend());
    for (size_t i = 8 + left; i < all.size(); i++) unlink(all[i].second.c_str());
  }
  static pid_t second(const std::string &jobs, const std::string &log) {  // this program once more, filming
#ifdef __linux__
    return Tool::run({"/proc/self/exe", gTown.on ? gTown.file : "new-york"}, -1, -1, log, {"GRIDLOCK_CLIP=" + jobs, "GRIDLOCK_SHOTS", "GRIDLOCK_SAVES", "GRIDLOCK_SERVER", "GRIDLOCK_TOKEN"});
#else
    return 0;
#endif
  }
  // Puts what the second program has to know on the disk. The name of the file, or nothing.
  std::string order(Task &t, ClipCtl *&c) {
    const std::string id = cache() + fmt("/%d-%d", (int)getpid(), ++serial);
    t.job.ctl = id + ".ctl";
    c = ClipCtl::open(t.job.ctl, true);
    return c && t.job.write(id + ".job") ? id : "";
  }
  std::string film(Task &t) {
    if (t.tape.valid() && !t.tape.get()) return "The disk is full: the clip could not be saved.";
    tidy();
    ClipCtl *c = nullptr;
    const std::string id = order(t, c), bad = "The clip could not be made. " + id + ".log may say why.";
    if (id.empty()) return "The disk is full: the clip could not be saved.";
    c->play = 1;
    ctl = c;
    pid = second(id + ".job", id + ".log");
    const bool ok = Tool::wait(pid, 900) && c->state == 2;
    pid = 0;
    const std::string r = ok || (c->state == 3 && c->text[0]) ? std::string(c->text) : bad;
    std::copy(c->took, c->took + 4, took);
    ctl = nullptr;  // the page of memory stays: a thread may be looking at it
    unlink(t.job.ctl.c_str()), unlink((id + ".job").c_str());
    if (ok && !getenv("GRIDLOCK_SHOTS")) unlink((id + ".log").c_str());
    return r;
  }
  float took[4] = {};
  // The game closes. Whoever films goes on by himself, and gets what is still waiting.
  void leave() {
    phone.stop();
    if (!hand.joinable()) return;
    std::deque<Task> rest;
    for (int i = 0; i < 300; i++) {  // the recording may be on its way to the disk
      {
        std::lock_guard<std::mutex> l(mx);
        over = true;
        if (rest.empty()) rest.swap(todo);
        if (!busy || pid) break;
      }
      usleep(10000);
    }
    cv.notify_all();
    if (ClipCtl *c = ctl) c->play = 0;
    std::string jobs;
    for (auto &t : rest) {
      ClipCtl *c = nullptr;
      if (t.tape.valid() && !t.tape.get()) continue;
      if (const std::string id = order(t, c); !id.empty()) jobs += (jobs.empty() ? "" : "\n") + id + ".job";
    }
    if (!jobs.empty()) second(jobs, cache() + "/film.log");
    hand.detach();
  }

  Phone phone;

 private:
  std::thread hand;
  std::mutex mx;
  std::condition_variable cv;
  std::deque<Task> todo;
  std::string result;
  bool made = false;  // result is a file, else the reason why there is none
  std::atomic<ClipCtl *> ctl{nullptr};
  std::atomic<pid_t> pid{0};
  bool over = false, busy = false;
  std::atomic<int> serial{0};
};
static Clips &clips = *new Clips;  // never taken apart: its thread may outlive the last line of main
