#pragma once
// ============================================================================
//  REAL RADIO
//     The stations of a city as they are on the air right now. Beside a pack
//     may lie a list of them, cities/<name>.radio. A small ffmpeg that comes
//     with the game (scripts/build-radio.sh), else the one of the computer,
//     fetches and decodes one as a child process; the radio's own thread reads
//     what comes out.
// ============================================================================
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/wait.h>
#ifdef __linux__
#include <sys/prctl.h>
#endif

struct LiveStation {
  std::string name, style, url;
};
const std::string &radioProgram();




















const std::vector<LiveStation> &liveStations();























// One station being received. Everything but title() belongs to the radio's thread.
struct Receiver {
  int pid = 0, out = -1, log = -1;  // on Windows only pid, a number of windows/posix.cpp
  double next = 0;  // no new try before this
  int fails = 0;
  std::atomic<bool> reach{true}, lost{false};  // lost: this station does not answer. reach: false when two of them in a row did not. No network, most likely
  int silent = 0;
  std::string mute;
  float level = .1f;
  std::string text;
  mutable std::mutex m;
  std::string song;
  static  std::atomic<int> opened;  // for tests
  static double now();
  std::string title() const;



  void call(const std::string &s);



  void close_();










  void open(const std::string &url);








































  // What the sound (0) or the log (1) has, waiting ms for it. 0: it is over, below 0: nothing yet.
  int get(int log_, void *b, int n, int ms);







  // Song titles travel with the sound and ffmpeg writes them down. They are somebody else's words: plain letters only, and nothing that looks like code.
  void listen();






















  void failed(const std::string &url);




  // Up to n stereo frames; 0: nothing yet.
  int read(const std::string &url, float *o, int n);



































  ~Receiver() { close_(); }
};
