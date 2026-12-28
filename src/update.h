#pragma once
// ============================================================================
//  29. UPDATES
//      At the title the game asks a small file, updates/stable.json in the
//      project on GitHub, whether there is something newer. Nothing is loaded without the
//      player's yes, and nothing unpacked that is not signed by us for this
//      system and this version. How that is done: scripts/README.md.
//
//      Everything happens in .update beside the program:
//        new/    the new version, whole        old/   what it replaces
//        put/    copies of its single files, so that the change itself writes nothing, it only renames
//        ready   says "new" or "old": that folder is to go in      done  is in, but has not reached the title yet
//      Windows cannot replace a program that runs, so the one in new/ does it. It takes the folders first and the program last: whatever is
//      cut off halfway, the program of the game starts, sees "ready" and has it finished. A Mac changes places of two apps in one stroke.
// ============================================================================
#include <dirent.h>
#include <stddef.h>
#include <stdint.h>
#include <zlib.h>
#ifndef _WIN32
#include <sys/file.h>
#endif
#ifdef __APPLE__
#include <sys/stdio.h>
#define UPDATE_APP  // the game is an app; also set by the test, to try that way on Linux
#endif
#ifndef O_BINARY
#define O_BINARY 0
#endif
#include "sign_api.h"

struct Signed {
  static std::vector<std::string> lines(const std::string &t);







  static bool by(const std::string &key, const std::string &sig, const std::string &what);





  // Ours, and made for this name and this version.
  static bool good(const std::string &file, const std::string &sig, const std::string &key, const std::string &name, const std::string &version);

















};

// A file from the web into memory. GitHub sends us on to another of its hosts: followed here, and only to these.
struct Fetch : Wire {
  std::function<void()> job;
  std::atomic<size_t> have{0}, all{0};
  ~Fetch() { hang(); }
  static const char *trial();



  static bool allowed(const std::string &u);







  void start(std::function<void()> f);





  void run(const std::string &) override;
  bool stopped() const;
  // From the job only. False: not all of it is here.
  bool load(std::string url, size_t most, std::string &to);











 private:
  int talk(const std::string &url, size_t most, std::string &to, std::string &next);









































  static std::string field(const std::string &head, const char *name);











};

// Files, with nothing thrown: false when it did not work.
struct Shelf {
  static int kind(const std::string &p);








  static std::vector<std::string> list(const std::string &p);








  static void drop(const std::string &p);











  static bool move(const std::string &a, const std::string &b);












  static bool write(const std::string &p, const std::string &s, int mode = 0644);











  static bool read(const std::string &p, std::string &s);








  static bool copy(const std::string &a, const std::string &b);




  static bool note(const std::string &p, const std::string &s);



  static bool same(const std::string &a, const std::string &b);



  static void settle();




};

// Our packages, out of memory: zip (Windows, Mac) and tar.gz (Linux). Folders and files only, and only below the one folder the package holds.
struct Unpack {
  std::string to, top;
  std::function<bool()> stop;
  size_t sum = 0, count = 0;
  bool full = false;  // a file could not be written
  static constexpr size_t MOST = 2000u << 20, FILE_MOST = 600u << 20;

  static bool clean(const std::string &n);









  bool one(std::string name, bool folder, int mode, const std::string &s);













  static unsigned num(const std::string &z, size_t p, int n);




  bool zip(const std::string &z);


































  bool tar(const std::string &z);


































};

struct Update {
#ifdef _WIN32
  static constexpr const char *PACK = "Forest-City-Windows.zip", *EXE = "ForestCity.exe", *SYSTEM = "windows";
#elif !defined(UPDATE_APP)
  static constexpr const char *PACK = "Forest-City-Linux.tar.gz", *EXE = "forest-city", *SYSTEM = "linux";
#else
  static constexpr const char *PACK = "Forest-City-Mac.zip", *EXE = "forest-city", *SYSTEM = "mac";
#endif
  static constexpr const char *FEED = "https://raw.githubusercontent.com/MarcGodard/forestcity-519/main/updates/stable.json", *SITE = "https://forestcity519.ca";
  enum Phase { NONE, THERE, LOADING, OPENING, SET, SORRY };  // SET: all is ready, the game closes
  std::atomic<int> phase{NONE};
  bool ask = true;  // the option
  // Written by the thread before it changes the phase, read after.
  std::string version, url, sig, here, word;  // here: why it cannot be put in by itself on this computer. word: what went wrong

  static bool parse(const std::string &s, std::array<int, 4> &v);











  static bool newer(const std::string &a, const std::string &b);



  bool able() const;




  // ---- the menu ----
  void title();



















  static constexpr const char *MOVE = "Close the game and move Forest City into your Applications folder, so that it can update itself.";
  // A Mac runs what came from the web and was not moved by hand from a hidden place; straight from the disk image it cannot be replaced either.
  bool misplaced() const;



  bool looking() const;
  bool offer() const;
  std::string brief() const;



  float share() const;
  float megabytes() const;
  void take();










  void cancel();





  // ---- the first thing the program does ----
  void first();










  void turned();


  // After everything is saved and closed. Does not come back when there is something to put in.
  void leave();







#ifdef UPDATE_TEST
  static void told(const char *s) {  // a file, for Windows hands on no output
    if (FILE *f = fopen(getenv("UPDATE_LOG") ? getenv("UPDATE_LOG") : "/dev/stdout", "ab")) fprintf(f, "%s\n", s), fclose(f);
  }
#endif
  static void step(const char *who);







 private:
  std::string root, U, staged;  // root: the folder of the game, on a Mac the app itself. staged: "new" or "old" when this is the program in there
  bool looked = false, fresh = false;
#ifdef _WIN32
  void *held = nullptr;
  bool hold() { return held || (held = winHold(root.c_str())); }
  void release() {
    if (held) winRelease(held), held = nullptr;
  }
#else
  int held = 0;  // a lock on the folder itself; gone with the program
  bool hold();





  void release();


#endif
  void wipe();


  Fetch line;  // last, so that its thread ends before the rest is gone

  void begin();

































  bool locate();




















  std::string hindrance();










  void clear() const;





  size_t size(const char *n) const;




  void tick(const char *n) const;


#ifdef UPDATE_APP
  static std::string app(const std::string &in) {
    for (auto &f : Shelf::list(in))
      if (f.size() > 4 && !f.compare(f.size() - 4, 4, ".app") && Shelf::kind(in + "/" + f + "/Contents/MacOS/" + EXE) == 1) return f;
    return "";
  }
  bool old() const { return !app(U + "/old").empty(); }
  bool swap(const std::string &a) const { return !renamex_np(a.c_str(), root.c_str(), RENAME_SWAP); }
  void start() const {
    const std::string me = root + "/Contents/MacOS/" + EXE;
    execl(me.c_str(), me.c_str(), (char *)nullptr);
  }
#else
  bool old() const;
  static void start(const std::string &exe);






  void hand(const std::string &which);





  void giveUp(const std::string &which);
















  // Runs in new/ or old/. Every step may be the last one before the light goes out, and be done again.
  void install();






































#endif
#ifndef _WIN32
  bool runs(const std::string &exe) const;


#endif
  // The thread: null when all is ready, else what to tell him.
  const char *fetch();















































};
extern  Update update;
