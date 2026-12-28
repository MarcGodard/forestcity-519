#pragma once
// ============================================================================
//  25. THE WIRE
//      One WebSocket to the server of shared worlds, on a thread of its own,
//      and plain questions to the website, on another.
//      TLS comes from OpenSSL, looked up while the game runs, so it needs
//      nothing to be built; without it only ws:// addresses work. A Mac has
//      its own.
// ============================================================================
#include <dlfcn.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <signal.h>
#include <sys/random.h>
#include <sys/socket.h>

#ifdef __APPLE__
// Secure Transport under the names of OpenSSL the code below uses. Old, but on
// every Mac, and it knows the system's certificates.
struct Tls {
  struct Line {
    SSLContextRef c;
    int fd, last;
    size_t kept; // taken by SSLWrite but still on its way out
  };
  void *ctx = nullptr;
  bool open() { return ctx = this, true; }
  static OSStatus in(SSLConnectionRef l, void *b, size_t *n) {
    const size_t want = *n;
    size_t k = 0;
    while (k < want) {
      const ssize_t r =
          ::recv(((const Line *)l)->fd, (char *)b + k, want - k, 0);
      if (r > 0)
        k += r;
      else
        return *n = k, !r ? errSSLClosedGraceful
                       : errno == EINTR || errno == EAGAIN ? errSSLWouldBlock
                                                           : errSSLClosedAbort;
    }
    return *n = k, noErr;
  }
  static OSStatus out(SSLConnectionRef l, const void *b, size_t *n) {
    const size_t want = *n;
    size_t k = 0;
    while (k < want) {
      const ssize_t r =
          ::send(((const Line *)l)->fd, (const char *)b + k, want - k, 0);
      if (r > 0)
        k += r;
      else
        return *n = k, errno == EINTR || errno == EAGAIN ? errSSLWouldBlock
                                                         : errSSLClosedAbort;
    }
    return *n = k, noErr;
  }
  static void *sslNew(void *) {
    Line *l = new Line{
        SSLCreateContext(nullptr, kSSLClientSide, kSSLStreamType), -1, 0, 0};
    if (l->c && !SSLSetIOFuncs(l->c, in, out) && !SSLSetConnection(l->c, l) &&
        !SSLSetProtocolVersionMin(l->c, kTLSProtocol12))
      return l;
    return free(l), nullptr;
  }
  static void free(void *p) {
    Line *l = (Line *)p;
    if (l->c)
      CFRelease(l->c);
    delete l;
  }
  static void fd(void *p, int f) { ((Line *)p)->fd = f; }
  static void ctrl(void *, int, long, void *) {}
  static int host(void *p, const char *n) {
    return !SSLSetPeerDomainName(((Line *)p)->c, n, strlen(n));
  } // checked against the certificate, and told to the server
  // OpenSSL's answers: 2 wants to read, 3 to write, 1 the line is gone
  static int told(Line *l, OSStatus e) {
    return l->last = e == errSSLWouldBlock ? 2 : 1, -1;
  }
  static int connect(void *p) {
    Line *l = (Line *)p;
    const OSStatus e = SSLHandshake(l->c);
    return e ? told(l, e) : 1;
  }
  static int read(void *p, void *b, int n) {
    Line *l = (Line *)p;
    size_t k = 0;
    const OSStatus e = SSLRead(l->c, b, n, &k);
    return k ? (int)k : told(l, e);
  }
  static int write(void *p, const void *b,
                   int n) { // "would block" means it has taken everything and
                            // wants to be called with nothing until that is out
    Line *l = (Line *)p;
    size_t k = 0;
    const size_t had = l->kept;
    const OSStatus e =
        had ? SSLWrite(l->c, nullptr, 0, &k) : SSLWrite(l->c, b, n, &k);
    if (e)
      return l->kept = e == errSSLWouldBlock ? had ? had : n : 0, told(l, e);
    return l->kept = 0,
           had ? (int)had
               : (int)k; // the caller comes back with the same bytes in front
  }
  static int error(const void *p, int) { return ((const Line *)p)->last; }
};
#else
struct Tls {
  void *lib = nullptr, *ctx = nullptr;
  const void *(*method)() = nullptr;
  void *(*ctxNew)(const void *) = nullptr, *(*sslNew)(void *) = nullptr;
  int (*paths)(void *) = nullptr, (*fd)(void *, int) = nullptr,
                    (*host)(void *, const char *) = nullptr,
                    (*connect)(void *) = nullptr,
                    (*read)(void *, void *, int) = nullptr,
                    (*write)(void *, const void *, int) = nullptr,
                    (*error)(const void *, int) = nullptr;
  void (*verify)(void *, int, void *) = nullptr, (*free)(void *) = nullptr;
  long (*ctrl)(void *, int, long, void *) = nullptr;
  bool open();
};
#endif

// What nobody else may read: overwritten once it has served, so that it does
// not lie about in memory.
void wipe(std::string &s);

size_t letters(const char *p, size_t n);

// A password or a mailed code. It stays in one place, for a string that grows
// leaves copies behind.
struct Secret {
  static const size_t MOST = 512; // 128 letters of four bytes
  char b[MOST] = {};
  size_t n = 0;
  Secret() {}
  Secret(const Secret &) = delete;
  Secret &operator=(const Secret &) = delete;
  ~Secret() { wipe(); }
  void wipe();

  void take(Secret &o);
  bool add(const char *p, size_t k);
  void rub();

  size_t letters() const;
  void trim();

  // As a JSON string at the end of o, which has room enough not to move.
  void quote(std::string &o) const;
};

struct Wire {
  enum State { IDLE, CALLING, UP, DOWN };
  struct Msg {
    bool text;
    std::string s;
  };
  std::atomic<int> state{IDLE};
  std::string why; // in words for the player, once DOWN
  virtual ~Wire();

  // ws://host:port/path or wss://...
  void call(const std::string &url);

  void hang();

  // False when the line is so far behind that a position is better left out
  // than sent late.
  bool send(bool text, std::string s);

  bool next(Msg &g);

protected:
  static const size_t MOST = 1 << 20;
  std::thread th;
  std::atomic<bool> stop{false};
  std::mutex m;
  std::deque<Msg> in, out;
  int sock = -1, wake[2] = {-1, -1};
  void *ssl = nullptr;
  Tls tls;
  std::string got, sending, part;
  bool partText = false;

  void shut();

  void nudge();

  void fail(const char *s);

  static bool noise(void *p, size_t n);
  // Waits for the socket or a nudge. False: time is up or the game wants to
  // stop.
  bool await(short what, int ms);

  // > 0 bytes, 0 nothing now, < 0 the line is gone
  int get(char *b, int n);

  int put(const char *b, int n);

  bool reach(const std::string &host, const std::string &port);

  bool secure(const std::string &host);

public:
  static std::string base64(const unsigned char *p, size_t n);

protected:
public:
  static std::string pack64(const std::string &s);
  static std::string open64(const std::string &s);

private:
  void frame(int op, const std::string &s);

  // Takes whole frames off what has arrived. False: the other side has closed,
  // or talks nonsense.
  bool frames();

  virtual void run(const std::string &url);
};

// Questions to the website that owns the accounts, straight from this computer:
// the server of the worlds never sees a password. One job at a time; its thread
// may ask several things one after the other, on a fresh line each. Certificate
// and name are checked as for the game server, and a redirection is not
// followed.
struct Web : Wire {
  std::function<void()> job;
  std::string base; // another place than the website
  ~Web() { hang(); }
  static const std::string &site();

  static double clock();
  void start(std::function<void()> f);

  bool busy() const;
  void run(const std::string &) override;
  // From the job only. The status, 0 when there was no answer (why says it).
  // The body is wiped.
  int ask(const char *method, const std::string &path,
          const std::string &bearer, std::string &body, std::string &to);

private:
  int talk(const char *method, const std::string &path,
           const std::string &bearer, const std::string &body, std::string &to);

  bool unpack(size_t p, std::string &to) const;
};
