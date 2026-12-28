#pragma once
// ---- to the phone ------------------------------------------------------------
// Lends one clip to a phone on the same wifi while the page with the code is open: a small web server on a thread of its own, on the address this computer has
// at home and a port the system picks, behind a path nobody can guess. It knows two things, a page and the clip, and only reads. No https: a home network has
// no certificate a phone would trust, so the phone's browser offers no share sheet to the page, and the page tells the shortest way there is without one.
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>

struct Phone {
#ifdef __linux__
  static const int QUIET = MSG_NOSIGNAL;  // a phone that hangs up must not end the game
#else
  static const int QUIET = 0;
#endif
  static const int GUESTS = 8, ASK = 4096;  // connections at once, bytes of a request
  std::string url, why;                     // what the code says; why there is none
  std::atomic<int> looked{0}, sent{0};      // pages shown, clips fetched to the end
  bool open() const;

  static bool home(uint32_t a);


  // The address of the network that leads out of the house: bridges of containers and the like have private addresses too, and no phone on them.
  static uint32_t address();




























  // file: the clip; name: what it is called on the phone; words: ready to paste under it.
  bool start(const std::string &file, const std::string &name, const std::string &words);




































  void stop();








  ~Phone() { stop(); }

 private:
  std::thread th;
  int door = -1, film = -1, bell[2] = {-1, -1};
  off_t size = 0;
  std::string key, called, page;
  struct Guest {
    int s = -1;
    std::string ask, out;  // out: head and page still to go
    off_t at = 0, end = 0;  // of the clip
    double till = 0;        // patience
    bool all = false;       // the end of the clip goes to him
    bool knows = false;     // had the key
    double wait() const;  // a phone that asks "Download?" holds still until somebody answers
  };
  static double now();
  static std::string plain(const std::string &s);




  std::string paper(const std::string &words) const;





















  static std::string head(const char *what, const std::string &more, off_t n);




  // What a finished request gets. Only GET and HEAD of the page and the clip; everything else, a wrong key too, is the same short no.
  void answer(Guest &g);











































  void serve();












































































};
