#pragma once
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
  static  char path[1024], marker[1024], what[600], head[2][1200];
  static  std::atomic<int> cur, busy;
  static  std::atomic<bool> armed;
  static  pthread_t who;

  static void put(int f, const char *s, size_t n);






  static void put(int f, const char *s);
  static void hex(int f, uint64_t v);






  static int open();








  static void base(int f, const char *name);




  static void what_(const char *s);




  // False: another thread is writing already, or this one broke while it did.
  static bool mine();






  static void write(const char *kind, uint64_t code, const uint64_t *pc, int n, bool (*place)(int f, uint64_t pc));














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
  static const char *app();






  static bool where(int f, uint64_t pc);





  struct Stack {
    uint64_t pc[64];
    int n;
  };
  static _Unwind_Reason_Code frame(_Unwind_Context *c, void *p);







  static uint64_t at(void *c);










  static uint64_t caller(void *c);










  static const int *kinds();



  static void broke(int sig, siginfo_t *info, void *c);




















  // back to the instruction that broke, which now ends the program as if nothing had been here
  static void asked(int sig);



  static void arm();











#endif
  static  std::terminate_handler before;
  static void ended();



};

struct Report {
  bool tell = true, said = false;  // the option; whether he has ever chosen
  static const char *trial();




  // The first thing after the updater.
  void first();
































  bool able() const;
  // The window stands: the graphics card has a name.
  void window();








  void leave(bool cut = true);



  // What the window has left to do when it is gone. send: false when the game starts again at once, which then does it.
  void bye(bool send_);










  bool asks() const;
  bool telling() const;
  void choose(bool yes);






  // What goes along with his own words. Also shape of the server, src/inbox.js.
  std::string facts(bool title, const std::string &page) const;













  std::string speedNow() const;
  std::string crashNow() const;
  bool post(const std::string &body);









  void allow();








  void arrived();





  void step(float dt, bool title);











  // It ends by itself because something it needs is missing or refused.
  void fail(const char *kind, const std::string &why);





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

  std::string head_() const;
  static std::string sky();
  void keep(bool well) const;







  void left_();














  void diaries(bool title);
















  static bool runs(int pid);






  // Asks nothing of the start: a thread does it, and only when there is something. But where the game broke before its title it may do so again at once: then the
  // start waits for the answer, a few seconds at most.
  struct Letter {
    const char *path, *key;  // key: what the text is in the JSON, none: it is JSON already
    std::string file;
  };
  void send(bool start = false);














































  static std::string field(const std::string &s, const char *k);






  bool same(const std::string &b) const;


  void wait() const;



  void stage(const char *s);





  void note(const char *kind, const std::string &why);





  void compose();














  void system();

























  // Breaks on purpose, for tests: GRIDLOCK_CRASH=segv (or null, abort, throw, deep, thread, hang), and only with GRIDLOCK_REPORTS
  static __attribute__((noinline)) int deeper(volatile char *p);




  static __attribute__((noinline)) void breakNow(const std::string &e);










  void rehearse() const;



};
extern  Report report;
bool troubleSend(const std::string &body);
void gaveUp(const char *kind, const char *name, const char *log);
