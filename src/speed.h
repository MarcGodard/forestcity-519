#pragma once
// ============================================================================
//  30b. HOW FAST IT RUNS
//      Every picture shown while he plays, counted by how long it took, in all
//      and apart by what makes the game slow: dark, rain, highway, inside a
//      car, a crowd. One picture counts in every row that fits. Menus, replays,
//      a window nobody sees and the first picture after them do not count.
//      Report (report.h) keeps it, sends it and shows it. Also the machine it
//      runs on, and a short diary of what happened, in the game's own words.
// ============================================================================
#ifdef __linux__
#include <sys/sysinfo.h>
#elif defined(__APPLE__)
#include <sys/sysctl.h>
#endif

// The shape of these lines is checked by the server, src/inbox.js in forestcity-519-server: change both.
struct Machine {
  std::string processor, memory, chips;
  // One line in the letters a report may hold.
  static std::string clean(const std::string &s, size_t most = 150);









  static std::string first(const std::string &path);








  void look();































  static bool battery();

























};
extern  Machine machine;

struct Diary {  // the last things that happened, for a report he sends himself. Only words of the game: no names, no paths, nothing anybody has typed
  std::deque<std::string> l;
  void add(const std::string &s);




  double t0 = Net::real();
};
extern  Diary diary;

#include "slowlog.h"
struct Speed {
  SlowLog slow;
  enum { ALL, DAY, NIGHT, WET, HIGHWAY, INSIDE, CROWD, ROWS };
  static const int FINE = 400, BINS = FINE + 500;  // a quarter of a millisecond each up to 100, then 10
  static constexpr double SLEPT = 5;               // longer than that the computer was away, not slow
  struct Row {
    double secs = 0, cpu = 0, card = 0;
    uint32_t n = 0, over50 = 0, over200 = 0, bin[BINS] = {};
    float at(double share) const;





    std::string line() const;


  } row[ROWS];
  bool sharp = false, full = false, mains = false, battery = false;  // sharp: the option "Picture"
  int pw = 0, ph = 0;
  double hz = 60, scale = 0, load = 0;

  // One was shown. t: when, in seconds; ms: what the processor needed for it; count: he plays and sees it
  void picture(double t, double ms, float gpu, bool count, int w, int h, double hz_);



















  bool enough() const;  // less than that says nothing
  std::string lines(bool well) const;






  std::string common() const;



  std::string recent() const;





  void power();

 private:
  static constexpr size_t NOW = 600;
  float now[NOW] = {};
  size_t at = 0;
  double last = 0, looked = 0;
  bool was = false, dark = false, highway = false, crowd = false;
  void near(double t);









};
extern  Speed speed;
