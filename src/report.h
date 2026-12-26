// ============================================================================
//  30. WHEN IT BREAKS
//      A crash leaves a small file in the folder of the saves, and the next
//      start sends it to the server of the worlds, which tells the website once
//      per cause. In it: version, system, graphics card, city, place, what he
//      did, seconds played, and where in the program it was, as distances from its
//      beginning (tools/crash_names.py makes names of them). Nothing about him.
//      The same way go how fast a session ran (speed.h), and what he finds wrong
//      himself (trouble.h). Nothing goes before he has chosen, but for what he
//      sends by his own hand.
//
//        crash.txt    written while the program dies, with calls that are safe then
//        report.txt   the same, waiting for the server. report.tries: a dot for each try
//        loading.txt  is there from the start to the title only. Found by the next start, that one did not get so far. It may have been closed by
//                     force or the power went, so only the third start in a row on a computer that has stayed on tells of two such
//        reports.off  the switch in the options. Here and not among them, for a game that breaks before it has read those must send as well
//        reports.yes  he has said yes. With neither of the two he is asked on the title, and until then all waits here
//        speed.txt    the session that runs, written once a minute with the number of its process, so that one that ends hard is not lost
//        speed-N.txt  waiting for the server, five at most
//        trouble-N.json  what he has sent and the server has not taken yet, ten at most and for 30 days
//      What ends after the title without a crash leaves nothing: closed by force, power gone, or no memory left look the same from here.
// ============================================================================
#ifndef GAME_BUILD  // which commit, from scripts/build-flags.sh
#define GAME_BUILD "dev"
#endif
#include <cxxabi.h>
#ifndef _WIN32
#include <sys/ucontext.h>
#include <sys/utsname.h>
#include <unwind.h>
#endif
#ifdef __APPLE__
#include <mach-o/ldsyms.h>
#include <sys/sysctl.h>
#elif defined(__linux__)
extern "C" const char __ehdr_start;
#endif

// What the dying program needs lies ready: no memory is asked for, nothing is formatted by the library.
struct Wreckage {
  static inline char path[1024], marker[1024], what[600], head[2][1200];
  static inline std::atomic<int> cur{0}, busy{0};
  static inline std::atomic<bool> armed{false};
  static inline pthread_t who;

  static void put(int f, const char *s, size_t n) {
    while (n) {
      const ssize_t k = ::write(f, s, (unsigned)n);
      if (k <= 0) return;
      s += k, n -= k;
    }
  }
  static void put(int f, const char *s) { put(f, s, strlen(s)); }
  static void hex(int f, uint64_t v) {
    char b[16];
    int n = 16;
    do b[--n] = "0123456789abcdef"[v & 15];
    while (v >>= 4);
    put(f, b + n, 16 - n);
  }
  static int open() {
    int flags = O_WRONLY | O_CREAT | O_TRUNC;
#ifdef _WIN32
    flags |= O_BINARY;
#endif
    const int f = ::open(path, flags, 0600);
    if (f >= 0) put(f, head[cur]);
    return f;
  }
  static void base(int f, const char *name) {  // of a file, without its folder: that may hold his name
    for (const char *c = name; *c; c++)
      if (*c == '/' || *c == '\\') name = c + 1;
    put(f, name);
  }
  static void what_(const char *s) {
    size_t n = 0;
    for (; s[n] && n < sizeof what - 1; n++) what[n] = (unsigned char)s[n] < 32 ? ' ' : s[n];
    what[n] = 0;
  }
  // False: another thread is writing already, or this one broke while it did.
  static bool mine() {
    if (!armed) return false;
    if (!busy.exchange(1)) return who = pthread_self(), true;
    if (!pthread_equal(who, pthread_self()))
      for (int i = 0; i < 300 && busy < 2; i++) usleep(10000);  // or that one would die in the middle of a line
    return false;
  }
  static void write(const char *kind, uint64_t code, const uint64_t *pc, int n, bool (*place)(int f, uint64_t pc)) {
    const int f = open();
    if (f < 0) return void(busy = 2);
    put(f, "kind="), put(f, kind), put(f, " "), hex(f, code), put(f, "\n");
    if (*what) put(f, "what="), put(f, what), put(f, "\n");
    for (int i = 0; i < n; i++) {
      put(f, "at=");
      if (!place(f, pc[i])) put(f, "?+"), hex(f, pc[i] & 0xfff);
      put(f, "\n");
    }
    fsync(f), ::close(f);
    ::unlink(marker);
    busy = 2;
  }

#ifdef _WIN32
  static bool where(int f, uint64_t pc) {
    char name[260];
    uint64_t off;
    const int k = winWhere(pc, name, sizeof name, &off);
    if (k) k == 2 ? put(f, "app") : base(f, name), put(f, "+"), hex(f, off);
    return k;
  }
  static void broke(unsigned code, const uint64_t *pc, int n) {
    if (mine()) write(code ? "exception" : "abort", code, pc, n, where);
  }
  static void arm() { winCrashes(broke); }
#else
  static const char *app() {
#ifdef __APPLE__
    return (const char *)&_mh_execute_header;
#else
    return &__ehdr_start;
#endif
  }
  static bool where(int f, uint64_t pc) {
    Dl_info i;
    if (!dladdr((void *)pc, &i) || !i.dli_fbase) return false;
    i.dli_fbase == app() ? put(f, "app") : base(f, i.dli_fname);
    return put(f, "+"), hex(f, pc - (uint64_t)i.dli_fbase), true;
  }
  struct Stack {
    uint64_t pc[64];
    int n;
  };
  static _Unwind_Reason_Code frame(_Unwind_Context *c, void *p) {
    Stack &s = *(Stack *)p;
    int before = 0;
    const uint64_t ip = _Unwind_GetIPInfo(c, &before);
    if (!ip || s.n == 64) return _URC_END_OF_STACK;
    s.pc[s.n++] = ip - !before;  // else the call after the one it is in
    return _URC_NO_REASON;
  }
  static uint64_t at(void *c) {
#if defined(__APPLE__) && defined(__aarch64__)
    return __darwin_arm_thread_state64_get_pc(((ucontext_t *)c)->uc_mcontext->__ss);
#elif defined(__APPLE__)
    return ((ucontext_t *)c)->uc_mcontext->__ss.__rip;
#elif defined(__x86_64__)
    return ((ucontext_t *)c)->uc_mcontext.gregs[REG_RIP];
#else
    return 0;
#endif
  }
  static uint64_t caller(void *c) {
#if defined(__APPLE__) && defined(__aarch64__)
    return __darwin_arm_thread_state64_get_lr(((ucontext_t *)c)->uc_mcontext->__ss);
#elif defined(__APPLE__)
    return *(uint64_t *)((ucontext_t *)c)->uc_mcontext->__ss.__rsp;
#elif defined(__x86_64__)
    return *(uint64_t *)((ucontext_t *)c)->uc_mcontext.gregs[REG_RSP];
#else
    return 0;
#endif
  }
  static const int *kinds() {
    static const int k[] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP, 0};
    return k;
  }
  static void broke(int sig, siginfo_t *info, void *c) {
    const int old = errno;
    if (mine()) {
      signal(SIGALRM, SIG_DFL), alarm(5);  // the unwinder may wait for a lock that nobody gives back
      Stack s;
      s.n = 0;
      _Unwind_Backtrace(frame, &s);
      const uint64_t pc = at(c);
      int from = 0;
      while (from < s.n && s.pc[from] != pc) from++;
      Dl_info i;
      if (!dladdr((void *)pc, &i)) from = 0, s.pc[0] = pc, s.pc[1] = caller(c) - 1, s.n = 2;  // a jump into nowhere: from there no way leads back but the last call
      else if (from == s.n) from = 0, s.pc[0] = pc, s.n = 1;
      write(sig == SIGABRT ? "abort" : "signal", sig, s.pc + from, std::min(40, s.n - from), where);
      alarm(0);
    }
    struct sigaction d = {};
    d.sa_handler = SIG_DFL;
    sigaction(sig, &d, nullptr);
    errno = old;
    if (info->si_code <= 0 || sig == SIGABRT || sig == SIGTRAP) raise(sig);  // it would not come again by itself
  }  // back to the instruction that broke, which now ends the program as if nothing had been here
  static void asked(int sig) {  // told to end while loading: nothing is wrong with it
    ::unlink(marker);
    signal(sig, SIG_DFL), raise(sig);
  }
  static void arm() {
    static char deep[1 << 16];  // for when the stack itself has run out
    stack_t s = {};
    s.ss_sp = deep, s.ss_size = sizeof deep;
    sigaltstack(&s, nullptr);
    struct sigaction a = {};
    a.sa_sigaction = broke, a.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&a.sa_mask);
    for (const int *k = kinds(); *k; k++) sigaction(*k, &a, nullptr);
    for (int k : {SIGTERM, SIGINT, SIGHUP})
      if (signal(k, asked) == SIG_IGN) signal(k, SIG_IGN);
  }
#endif
  static inline std::terminate_handler before;
  static void ended() {  // an error nobody caught. Its kind only: the words may hold the name of a file
    if (const std::type_info *t = abi::__cxa_current_exception_type(); t && !*what) what_(t->name());
    before ? before() : abort();
  }
};

struct Report {
  bool tell = true, said = false;  // the option; whether he has ever chosen
  static const char *trial() {  // a server on this computer, and reports from a build without a version
    const char *e = getenv("GRIDLOCK_REPORTS");
    return e && !strncmp(e, "http://127.0.0.1:", 17) ? e : nullptr;
  }

  // The first thing after the updater.
  void first() {
    if (getenv("GRIDLOCK_CLIP") || (!isdigit((unsigned char)*GAME_VERSION) && !trial())) return;
    const char *keep = getenv("GRIDLOCK_SAVES");
    const std::string n = cityNote();
    dir = getenv("GRIDLOCK_SHOTS") ? keep ? keep : "" : n.substr(0, n.rfind('/'));
    if (dir.empty() || dir.size() > 900) return dir.clear();
    for (size_t i = 1; i <= dir.size(); i++)
      if (i == dir.size() || dir[i] == '/') mkdir(dir.substr(0, i).c_str(), 0755);
    snprintf(Wreckage::path, sizeof Wreckage::path, "%s/crash.txt", dir.c_str());
    snprintf(Wreckage::marker, sizeof Wreckage::marker, "%s/loading.txt", dir.c_str());
    system();
    tell = !Shelf::kind(dir + "/reports.off");
    said = !tell || Shelf::kind(dir + "/reports.yes");  // whoever had it off stays off, and is not asked
    std::string was;
    int short_ = 0;
    const bool left = Shelf::read(Wreckage::marker, was), crashed = !access(Wreckage::path, R_OK);
    if (crashed) wait();
    else if (left && field(was, "version") == GAME_VERSION && field(was, "build") == GAME_BUILD && same(field(was, "boot")) && !runs(atoi(field(was, "pid").c_str()))) {
      short_ = atoi(field(was, "short").c_str()) + 1;
      if (short_ == 2) {
        card = field(was, "card"), city = field(was, "city"), compose();
        note("loading", "ended twice before the title, the last time after: " + field(was, "stage"));
        wait(), short_ = 0, card = city = "?";
      }
    }
    shortBefore = short_;
    compose();
    stage("start");
    Wreckage::before = std::set_terminate(Wreckage::ended);
    Wreckage::armed = true;
    Wreckage::arm();
    allow(), left_(), send(true);
  }
  bool able() const { return !dir.empty(); }
  // The window stands: the graphics card has a name.
  void window() {
    if (dir.empty()) return;
    const char *a = (const char *)glGetString(GL_RENDERER), *b = (const char *)glGetString(GL_VERSION);
    card = std::string(a ? a : "?") + ", " + (b ? b : "?");
    machine.look(), speed.power();
    city = gTown.on ? gTown.file : "new-york";
    compose();
    stage("window");
  }
  void leave(bool cut = true) {  // on every way out: no thread may outlive what it uses. cut: bye() does not come after it
    if (cut) line.hang();
    arrived();
  }
  // What the window has left to do when it is gone. send: false when the game starts again at once, which then does it.
  void bye(bool send_) {
    if (dir.empty()) return;
    if (mine) keep(true), mine = false, left_();
    if (!send_) return line.hang();
    send();
    for (int i = 0; i < 60 && (line.busy() || again); i++) {
      if (!line.busy()) again = false, send();
      usleep(50000);
    }
    line.hang();
  }
  bool asks() const { return able() && !said; }
  bool telling() const { return tell && said; }
  void choose(bool yes) {
    if (dir.empty()) return;
    said = true, tell = yes;
    if (yes) Shelf::note(dir + "/reports.yes", "");
    else Shelf::drop(dir + "/reports.yes");
    allow(), send();
  }
  // What goes along with his own words. Also shape of the server, src/inbox.js.
  std::string facts(bool title, const std::string &page) const {
    static const char *const M[] = {"on foot", "on the skateboard", "", "", "falling", "swimming", "getting in", "riding along", "playing a game"};
    std::string s = head_() + speed.common(), on = title ? "at the title" : (unsigned)hero.mode < 9 ? M[hero.mode] : "?";
    if (!title && hero.riding() && hero.veh >= 0) on = std::string("in or on: ") + cars.v[hero.veh].name();
    if (!page.empty()) on += ", page " + page;
    std::string street = title ? "" : Hud::address(gMap.nameAt(hero.p), hero.p), part;
    if (gTown.on && !gTown.district.empty() && !title) part = gTown.text(gTown.district[gTown.districtOf(hero.p.x, hero.p.z)].name);
    if (!part.empty()) street += (street.empty() ? "" : ", ") + part;
    street = Net::plain(street, 150);
    s += "place=" + (street.empty() ? std::string(title ? "the title" : "no street near") : street) + fmt("\nat=%.0f %.0f, height %.0f\n", hero.p.x + 0., hero.p.z + 0., hero.p.y + 0.);
    s += "on=" + Machine::clean(on) + "\ntime=" + Env::clock(gEnv.hour) + ", " + Env::date(gEnv.day, false) + "\nweather=" + sky() + fmt(", %.0f C", gEnv.temp + 0.) + "\ncompany=" + (net.on() ? "online" : "alone") + "\nspeed=" + speed.recent() + "\n";
    for (auto &l : diary.l) s += "log=" + l + "\n";
    return s;
  }
  std::string speedNow() const { return head_() + speed.lines(true); }
  std::string crashNow() const { return Wreckage::head[Wreckage::cur]; }
  bool post(const std::string &body) {  // his own words: he has seen it and said so, whatever the option says
    if (dir.empty()) return false;
    int i = 1;
    while (i <= 10 && Shelf::kind(dir + fmt("/trouble-%d.json", i))) i++;
    if (i > 10) return false;
    const std::string f = dir + fmt("/trouble-%d.json", i);
    if (!Shelf::note(f, body)) return Shelf::drop(f + ".tmp"), false;
    newest = f, send();
    return true;
  }
  void allow() {  // the switch
    if (dir.empty()) return;
    Wreckage::armed = tell;
    if (tell) return Shelf::drop(dir + "/reports.off");
    Shelf::note(dir + "/reports.off", "");
    for (const char *n : {"/crash.txt", "/report.txt", "/report.tries", "/loading.txt"}) Shelf::drop(dir + n);
    if (mine) Shelf::drop(dir + "/speed.txt");
    for (int i = 1; i <= 5; i++) Shelf::drop(dir + fmt("/speed-%d.txt", i));
  }
  void arrived() {
    if (!loading) return;
    loading = false;
    speed.load = Net::real() - began;
    if (!dir.empty()) ::unlink(Wreckage::marker);
  }
  void step(float dt, bool title) {  // once a picture
    if (dir.empty()) return;
    if (title) arrived();
    secs = Net::real() - began;
    if ((t += dt) < 1) return;
    t = 0, scene = title ? "title" : "play";
    compose();
    diaries(title);
    if (again && !line.busy()) again = false, send();
    if (Net::real() - keptAt > 60) keptAt = Net::real(), speed.power(), keep(false);
    rehearse();
  }
  // It ends by itself because something it needs is missing or refused.
  void fail(const char *kind, const std::string &why) {
    if (dir.empty() || !Wreckage::armed) return;
    note(kind, why);
    leave();
  }

 private:
  std::string dir, card = "?", city = "?", os, boot, now = "start";
  const char *scene = "loading";
  int shortBefore = 0;
  bool loading = true;
  double secs = 0, began = Net::real();
  float t = 0;
  bool mine = true, again = false;  // mine: speed.txt is of this process; again: something came while the thread was busy
  double keptAt = Net::real();
  std::string newest;  // the file of the words he has just sent
  Web line;

  std::string head_() const { return std::string("version=") + GAME_VERSION + "\nbuild=" + GAME_BUILD + "\nsystem=" + Machine::clean(os) + "\ncard=" + Machine::clean(card) + "\n"; }
  static std::string sky() { return gEnv.rain > .05f ? gEnv.white > .5f ? "snow" : "rain" : gEnv.fog > .25f ? "fog" : gEnv.cloud > .6f ? "clouds" : "clear"; }
  void keep(bool well) const {  // without waiting for the disk: that would be a slow picture of our own making
    if (!telling() || !mine || !speed.enough()) return;
    const std::string f = dir + "/speed.txt", s = fmt("pid=%d\nboot=", (int)getpid()) + boot + "\n" + head_() + speed.lines(well);
    FILE *o = fopen((f + ".tmp").c_str(), "wb");
    if (!o) return;
    const bool ok = fwrite(s.data(), 1, s.size(), o) == s.size();
    if (!fclose(o) && ok) rename((f + ".tmp").c_str(), f.c_str());
  }
  void left_() {  // a session that is over goes among those that wait, without the two lines that say whose it was
    const std::string f = dir + "/speed.txt";
    std::string s;
    if (!Shelf::read(f, s)) return;
    if (same(field(s, "boot")) && runs(atoi(field(s, "pid").c_str()))) return void(mine = false);  // the game is open twice: the first one measures
    const size_t a = s.find("version=");
    int i = 1;
    while (i <= 5 && Shelf::kind(dir + fmt("/speed-%d.txt", i))) i++;
    if (i > 5) {  // no line for a long time: the oldest goes
      for (i = 1; i < 5; i++) Shelf::move(dir + fmt("/speed-%d.txt", i + 1), dir + fmt("/speed-%d.txt", i));
      Shelf::drop(dir + "/speed-5.txt");
    }
    if (a != std::string::npos && telling()) Shelf::note(dir + fmt("/speed-%d.txt", i), s.substr(a));
    Shelf::drop(f);
  }
  void diaries(bool title) {  // once a second: what has changed
    static const char *const M[] = {"on foot", "on the skateboard", "", "", "falls", "swims", "", "rides along", "plays a game"};
    static int mode = -1, veh = -1, page = 0, job = -1;
    static bool on = false, there = false;
    static std::string w;
    if (title != there) there = title, diary.add(title ? "at the title" : "on the street");
    if (const std::string now_ = sky(); w != now_) w = now_, diary.add("weather: " + w);
    if (on != net.on()) on = net.on(), diary.add(on ? "online" : "alone");
    if (title) return;
    if (job != missions.cur) job = missions.cur, diary.add(job < 0 ? "no job" : fmt("job %d", job));
    const int v = hero.riding() ? hero.veh : -1;
    if (mode == hero.mode && veh == v) return;
    mode = hero.mode, veh = v;
    if (v >= 0) diary.add(std::string("gets into: ") + cars.v[v].name());
    else if ((unsigned)mode < 9 && *M[mode]) diary.add(M[mode]);
  }

  static bool runs(int pid) {  // a second copy, started while the first is still loading
#ifdef _WIN32
    return pid && pid != getpid() && winRuns(pid);
#else
    return pid > 0 && pid != getpid() && !kill(pid, 0);
#endif
  }
  // Asks nothing of the start: a thread does it, and only when there is something. But where the game broke before its title it may do so again at once: then the
  // start waits for the answer, a few seconds at most.
  struct Letter {
    const char *path, *key;  // key: what the text is in the JSON, none: it is JSON already
    std::string file;
  };
  void send(bool start = false) {
    if (line.busy()) return void(again = true);
    std::vector<Letter> l;
    const std::string f = dir + "/report.txt", tries = dir + "/report.tries", own = newest;
    std::string s, t;
    if (telling() && Shelf::read(f, s)) {
      Shelf::read(tries, t);
      if (start && t.size() >= 5) Shelf::drop(f), Shelf::drop(tries);
      else {
        if (FILE *q = start ? fopen(tries.c_str(), "ab") : nullptr) fputc('.', q), fclose(q);
        l.push_back({"/report", "report", f});
      }
    }
    for (int i = 1; i <= 5 && telling(); i++)
      if (const std::string q = dir + fmt("/speed-%d.txt", i); Shelf::kind(q) == 1) l.push_back({"/speed", "speed", q});
    for (int i = 1; i <= 10; i++) {
      const std::string q = dir + fmt("/trouble-%d.json", i);
      struct stat st;
      if (stat(q.c_str(), &st)) continue;
      if (time(nullptr) - st.st_mtime > 30 * 86400) Shelf::drop(q);
      else l.push_back({"/trouble", nullptr, q});
    }
    if (l.empty()) return;
    std::string to = Net::server();
    to = trial() ? trial() : (to.compare(0, 6, "wss://") ? "http://" : "https://") + to.substr(to.find("://") + 3);
    line.base = to.substr(0, to.find('/', 8));
    line.start([this, l, tries, own, no = trouble.no] {
      const char *full = "";  // this server wants no more of these today, or does not know them yet
      int k = 1;
      for (auto &q : l) {
        const bool his = q.file == own;
        std::string body, none;
        if (k && strcmp(q.path, full) && Shelf::read(q.file, body)) {
          if (q.key) body = std::string("{\"") + q.key + "\":" + Js::quote(body.substr(0, 6000)) + "}";
          k = line.ask("POST", q.path, "", body, none);
          const bool taken = k >= 200 && k < 500 && k != 404 && k != 429;
          if (taken) Shelf::drop(q.file);
          if (taken && !strcmp(q.path, "/report")) Shelf::drop(tries);
          if (k && !taken) full = q.path;
          if (his) trouble.answer = no * 8 + (!taken ? Trouble::WAITS : k < 300 ? Trouble::SENT : Trouble::REFUSED);
        } else if (his)
          trouble.answer = no * 8 + Trouble::WAITS;
      }
    });
    if (start && field(s, "scene") == "loading")
      for (int i = 0; i < 80 && line.busy(); i++) usleep(50000);
  }
  static std::string field(const std::string &s, const char *k) {
    const std::string key = std::string(k) + "=";
    size_t a = s.compare(0, key.size(), key) ? s.find("\n" + key) : 0;
    if (a == std::string::npos) return "";
    a = s.find('=', a) + 1;
    return s.substr(a, s.find('\n', a) - a);
  }
  bool same(const std::string &b) const {  // the computer has not been started anew since. On Windows a time, which the clock may correct a little
    return !b.empty() && (b == boot || (strspn(b.c_str(), "0123456789") == b.size() && strspn(boot.c_str(), "0123456789") == boot.size() && llabs(atoll(b.c_str()) - atoll(boot.c_str())) < 120));
  }
  void wait() const {
    Shelf::drop(dir + "/report.tries");
    Shelf::move(dir + "/crash.txt", dir + "/report.txt");
  }
  void stage(const char *s) {
    now = s;
    if (!loading) return;
    Shelf::drop(Wreckage::marker);
    Shelf::write(Wreckage::marker, std::string(Wreckage::head[Wreckage::cur]) + "boot=" + boot + "\nstage=" + s + fmt("\nshort=%d\npid=%d\n", shortBefore, (int)getpid()), 0600);
  }
  void note(const char *kind, const std::string &why) {
    Wreckage::what_(why.c_str());
    if (!*Wreckage::head[Wreckage::cur]) compose();
    Wreckage::write(kind, 0, nullptr, 0, nullptr);
    *Wreckage::what = 0, Wreckage::busy = 0;
  }
  void compose() {
    static const char *const M[] = {"foot", "board", "car", "bike", "ragdoll", "swim", "enter"};
    const bool play = !strcmp(scene, "play");
    std::string s = fmt("version=%s\nbuild=%s\nsystem=%s\ncard=%s\ncity=%s\nscene=%s\nseconds=%d\n", GAME_VERSION, GAME_BUILD, os.c_str(), card.c_str(), city.c_str(), scene, (int)secs);
    if (play) {
      s += fmt("place=%.0f %.0f", roundf(hero.p.x / 10) * 10, roundf(hero.p.z / 10) * 10);
      if (gTown.on && !gTown.district.empty()) s += std::string(", ") + gTown.text(gTown.district[gTown.districtOf(hero.p.x, hero.p.z)].name);
      s += std::string("\nmode=") + ((unsigned)hero.mode < 7 ? M[hero.mode] : "?");
      if (hero.riding() && hero.veh >= 0) s += fmt("\nvehicle=%d", (int)cars.v[hero.veh].kind);
      s += net.on() ? "\nonline=1\n" : "\nonline=0\n";
    }
    char *to = Wreckage::head[!Wreckage::cur];
    snprintf(to, sizeof Wreckage::head[0], "%s", s.c_str());
    Wreckage::cur = !Wreckage::cur;
  }
  void system() {
    char b[256] = "";
#ifdef _WIN32
    winSystem(b, sizeof b), os = b;
    boot = std::to_string(winBoot());
#else
    utsname u = {};
    uname(&u);
#ifdef __APPLE__
    size_t n = sizeof b - 1;
    sysctlbyname("kern.osproductversion", b, &n, nullptr, 0);
    os = std::string("macOS ") + b + ", " + u.machine;
    n = sizeof b - 1, memset(b, 0, sizeof b);
    sysctlbyname("kern.bootsessionuuid", b, &n, nullptr, 0);
    boot = b;
#else
    std::string s;
    Shelf::read("/etc/os-release", s);
    os = field(s, "PRETTY_NAME");
    os.erase(std::remove(os.begin(), os.end(), '"'), os.end());
    os = "Linux " + os.substr(0, 80) + ", " + u.release + ", " + u.machine;
    Shelf::read("/proc/sys/kernel/random/boot_id", boot);
    boot = boot.substr(0, boot.find('\n'));
#endif
#endif
  }
  // Breaks on purpose, for tests: GRIDLOCK_CRASH=segv (or null, abort, throw, deep, thread, hang), and only with GRIDLOCK_REPORTS
  static __attribute__((noinline)) int deeper(volatile char *p) {
    volatile char b[4096];
    b[0] = p[0];
    return deeper(b) + b[1];
  }
  static __attribute__((noinline)) void breakNow(const std::string &e) {
    if (e == "segv") *(volatile int *)8 = 1;
    if (e == "null") ((void (*volatile)())nullptr)();
    if (e == "abort") abort();
    if (e == "throw") throw std::runtime_error("/home/somebody/secret");
    if (e == "deep") {
      volatile char c = 0;
      deeper(&c);
    }
    if (e == "thread") std::thread([] { *(volatile int *)8 = 1; }).join();
  }
  void rehearse() const {
    static const char *const e = trial() ? getenv("GRIDLOCK_CRASH") : nullptr;
    if (e && secs > 3) breakNow(e);
  }
};
static Report report;
static bool troubleSend(const std::string &body) { return report.post(body); }
static void gaveUp(const char *kind, const char *name, const char *log) { report.fail(kind, std::string(name) + ": " + log); }
