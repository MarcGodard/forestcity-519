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
// Secure Transport under the names of OpenSSL the code below uses. Old, but on every Mac, and it knows the system's certificates.
struct Tls {
  struct Line {
    SSLContextRef c;
    int fd, last;
    size_t kept;  // taken by SSLWrite but still on its way out
  };
  void *ctx = nullptr;
  bool open() { return ctx = this, true; }
  static OSStatus in(SSLConnectionRef l, void *b, size_t *n) {
    const size_t want = *n;
    size_t k = 0;
    while (k < want) {
      const ssize_t r = ::recv(((const Line *)l)->fd, (char *)b + k, want - k, 0);
      if (r > 0) k += r;
      else return *n = k, !r ? errSSLClosedGraceful : errno == EINTR || errno == EAGAIN ? errSSLWouldBlock : errSSLClosedAbort;
    }
    return *n = k, noErr;
  }
  static OSStatus out(SSLConnectionRef l, const void *b, size_t *n) {
    const size_t want = *n;
    size_t k = 0;
    while (k < want) {
      const ssize_t r = ::send(((const Line *)l)->fd, (const char *)b + k, want - k, 0);
      if (r > 0) k += r;
      else return *n = k, errno == EINTR || errno == EAGAIN ? errSSLWouldBlock : errSSLClosedAbort;
    }
    return *n = k, noErr;
  }
  static void *sslNew(void *) {
    Line *l = new Line{SSLCreateContext(nullptr, kSSLClientSide, kSSLStreamType), -1, 0, 0};
    if (l->c && !SSLSetIOFuncs(l->c, in, out) && !SSLSetConnection(l->c, l) && !SSLSetProtocolVersionMin(l->c, kTLSProtocol12)) return l;
    return free(l), nullptr;
  }
  static void free(void *p) {
    Line *l = (Line *)p;
    if (l->c) CFRelease(l->c);
    delete l;
  }
  static void fd(void *p, int f) { ((Line *)p)->fd = f; }
  static void ctrl(void *, int, long, void *) {}
  static int host(void *p, const char *n) { return !SSLSetPeerDomainName(((Line *)p)->c, n, strlen(n)); }  // checked against the certificate, and told to the server
  // OpenSSL's answers: 2 wants to read, 3 to write, 1 the line is gone
  static int told(Line *l, OSStatus e) { return l->last = e == errSSLWouldBlock ? 2 : 1, -1; }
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
  static int write(void *p, const void *b, int n) {  // "would block" means it has taken everything and wants to be called with nothing until that is out
    Line *l = (Line *)p;
    size_t k = 0;
    const size_t had = l->kept;
    const OSStatus e = had ? SSLWrite(l->c, nullptr, 0, &k) : SSLWrite(l->c, b, n, &k);
    if (e) return l->kept = e == errSSLWouldBlock ? had ? had : n : 0, told(l, e);
    return l->kept = 0, had ? (int)had : (int)k;  // the caller comes back with the same bytes in front
  }
  static int error(const void *p, int) { return ((const Line *)p)->last; }
};
#else
struct Tls {
  void *lib = nullptr, *ctx = nullptr;
  const void *(*method)() = nullptr;
  void *(*ctxNew)(const void *) = nullptr, *(*sslNew)(void *) = nullptr;
  int (*paths)(void *) = nullptr, (*fd)(void *, int) = nullptr, (*host)(void *, const char *) = nullptr, (*connect)(void *) = nullptr, (*read)(void *, void *, int) = nullptr,
      (*write)(void *, const void *, int) = nullptr, (*error)(const void *, int) = nullptr;
  void (*verify)(void *, int, void *) = nullptr, (*free)(void *) = nullptr;
  long (*ctrl)(void *, int, long, void *) = nullptr;
  bool open() {
    if (ctx) return true;
    for (const char *n : {"libssl.so.3", "libssl.so.1.1", "libssl-3-x64.dll"})
      if ((lib = dlopen(n, RTLD_NOW | RTLD_LOCAL))) break;
    if (!lib) return false;
    bool all = true;
    auto get = [&](auto &f, const char *n) { f = (std::decay_t<decltype(f)>)dlsym(lib, n), all &= f != nullptr; };
    get(method, "TLS_client_method");
    get(ctxNew, "SSL_CTX_new");
    get(sslNew, "SSL_new");
    get(paths, "SSL_CTX_set_default_verify_paths");
    get(verify, "SSL_CTX_set_verify");
    get(fd, "SSL_set_fd");
    get(host, "SSL_set1_host");
    get(connect, "SSL_connect");
    get(read, "SSL_read");
    get(write, "SSL_write");
    get(error, "SSL_get_error");
    get(free, "SSL_free");
    get(ctrl, "SSL_ctrl");
    if (!all || !(ctx = ctxNew(method()))) return ctx = nullptr, false;
#ifdef _WIN32  // Windows fetches its own list only as it needs it: ours lies beside the program
    int (*list)(void *, const char *, const char *) = nullptr;
    get(list, "SSL_CTX_load_verify_locations");
    const std::string f = Town::folder();
    if (!list || !list(ctx, (f.substr(0, f.rfind('/')) + "/certs.pem").c_str(), nullptr)) return ctx = nullptr, false;
#else
    paths(ctx);
#endif
    verify(ctx, 1, nullptr);  // SSL_VERIFY_PEER: a server that is not who it says ends here
    return true;
  }
};
#endif

// What nobody else may read: overwritten once it has served, so that it does not lie about in memory.
static void wipe(std::string &s) {
  s.resize(s.capacity());
  for (volatile char *p = &s[0], *e = p + s.size(); p < e; p++) *p = 0;
  s.clear();
}
static size_t letters(const char *p, size_t n) {  // of UTF-8
  size_t k = 0;
  for (size_t i = 0; i < n; i++) k += (p[i] & 0xc0) != 0x80;
  return k;
}
// A password or a mailed code. It stays in one place, for a string that grows leaves copies behind.
struct Secret {
  static const size_t MOST = 512;  // 128 letters of four bytes
  char b[MOST] = {};
  size_t n = 0;
  Secret() {}
  Secret(const Secret &) = delete;
  Secret &operator=(const Secret &) = delete;
  ~Secret() { wipe(); }
  void wipe() {
    for (volatile char *p = b; p < b + MOST; p++) *p = 0;
    n = 0;
  }
  void take(Secret &o) { memcpy(b, o.b, MOST), n = o.n, o.wipe(); }
  bool add(const char *p, size_t k) { return n + k <= MOST && (memcpy(b + n, p, k), n += k, true); }
  void rub() {  // the last letter, which may be two bytes
    while (n && (b[--n] & 0xc0) == 0x80) b[n] = 0;
    b[n] = 0;
  }
  size_t letters() const { return ::letters(b, n); }
  void trim() {  // the website does the same to what is typed there
    while (n && b[n - 1] == ' ') b[--n] = 0;
    size_t k = 0;
    while (k < n && b[k] == ' ') k++;
    memmove(b, b + k, n - k), n -= k;
    for (size_t i = n; i < n + k; i++) b[i] = 0;
  }
  // As a JSON string at the end of o, which has room enough not to move.
  void quote(std::string &o) const {
    o += '"';
    for (size_t i = 0; i < n; i++) {
      if (b[i] == '"' || b[i] == '\\') o += '\\';
      o += b[i];
    }
    o += '"';
  }
};

struct Wire {
  enum State { IDLE, CALLING, UP, DOWN };
  struct Msg {
    bool text;
    std::string s;
    double at = 0;  // when it came, on the clock of Net::real(): it may lie here for a whole picture
  };
  std::atomic<int> state{IDLE};
  std::string why;  // in words for the player, once DOWN
  virtual ~Wire() { hang(); }

  // ws://host:port/path or wss://...
  void call(const std::string &url) {
    hang();
    in.clear(), out.clear(), queued = 0;
    why.clear();
    stop = false;
    if (pipe(wake)) return why = "This computer has no room for another connection right now.", state = DOWN, void();
    for (int f : wake) fcntl(f, F_SETFL, O_NONBLOCK), fcntl(f, F_SETFD, FD_CLOEXEC);
    state = CALLING;
    th = std::thread([this, url] {
      sigset_t pipes;  // OpenSSL writes without MSG_NOSIGNAL
      sigemptyset(&pipes), sigaddset(&pipes, SIGPIPE), pthread_sigmask(SIG_BLOCK, &pipes, nullptr);
      run(url);
      shut();
      state = DOWN;
    });
  }
  void hang() {
    stop = true;
    if (th.joinable()) {
      nudge();
      th.join();
    }
    for (int &f : wake)
      if (f >= 0) ::close(f), f = -1;
    state = IDLE;
  }
  // False when the line is so far behind that a position is better left out than sent late.
  bool send(bool text, std::string s) {
    if (state != UP) return false;
    {
      std::lock_guard<std::mutex> l(m);
      if (!text && out.size() > 8) return false;
      out.push_back({text, std::move(s)});
    }
    nudge();
    return true;
  }
  bool next(Msg &g) {
    std::lock_guard<std::mutex> l(m);
    if (in.empty()) return false;
    queued -= in.front().s.size();
    g = std::move(in.front());
    in.pop_front();
    return true;
  }

 protected:
  static const size_t MOST = 1 << 20;
  std::thread th;
  std::atomic<bool> stop{false};
  std::mutex m;
  std::deque<Msg> in, out;
  size_t queued = 0;
  int sock = -1, wake[2] = {-1, -1};
  void *ssl = nullptr;
  Tls tls;
  std::string got, sending, part;
  bool partText = false;

  void shut() {
    if (ssl) tls.free(ssl), ssl = nullptr;
    if (sock >= 0) ::close(sock), sock = -1;
  }
  void nudge() {
    if (wake[1] >= 0 && ::write(wake[1], "", 1)) {}
  }
  void fail(const char *s) {
    if (why.empty()) why = s;
  }
  static bool noise(void *p, size_t n) { return !getentropy(p, n); }
  // Waits for the socket or a nudge. False: time is up or the game wants to stop.
  bool await(short what, int ms) {
    pollfd p[2] = {{sock, what, 0}, {wake[0], POLLIN, 0}};
    const int n = ::poll(p, 2, ms);
    if (p[1].revents) {
      char b[64];
      while (::read(wake[0], b, sizeof b) > 0) {}
    }
    return n > 0 && !stop;
  }
  // > 0 bytes, 0 nothing now, < 0 the line is gone
  int get(char *b, int n) {
    if (!ssl) {
      const ssize_t k = ::recv(sock, b, n, 0);
      return k > 0 ? (int)k : k < 0 && (errno == EAGAIN || errno == EINTR) ? 0 : -1;
    }
    const int k = tls.read(ssl, b, n);
    if (k > 0) return k;
    const int e = tls.error(ssl, k);
    return e == 2 || e == 3 ? 0 : -1;  // SSL_ERROR_WANT_READ, _WRITE
  }
  int put(const char *b, int n) {
    if (!ssl) {
#ifdef MSG_NOSIGNAL
      const ssize_t k = ::send(sock, b, n, MSG_NOSIGNAL);
#else
      const ssize_t k = ::send(sock, b, n, 0);
#endif
      return k > 0 ? (int)k : k < 0 && (errno == EAGAIN || errno == EINTR) ? 0 : -1;
    }
    const int k = tls.write(ssl, b, n);
    if (k > 0) return k;
    const int e = tls.error(ssl, k);
    return e == 2 || e == 3 ? 0 : -1;
  }
  bool reach(const std::string &host, const std::string &port) {
    // Looking up a name cannot be interrupted and may take many seconds offline: a thread nobody waits for does it.
    struct Look {
      std::atomic<int> done{0};  // 1 found, 2 not
      addrinfo *all = nullptr;
      ~Look() {
        if (all) freeaddrinfo(all);
      }
    };
    const auto l = std::make_shared<Look>();
    std::thread([l, host, port] {
      addrinfo want = {};
      want.ai_socktype = SOCK_STREAM;
      const bool bad = getaddrinfo(host.c_str(), port.c_str(), &want, &l->all);
      if (bad) l->all = nullptr;
      l->done = bad ? 2 : 1;
    }).detach();
    while (!l->done && !stop) usleep(10000);
    addrinfo *all = l->done ? l->all : nullptr;
    if (!all) return fail("The server cannot be found. Is this computer online?"), false;
    for (addrinfo *a = all; a && !stop; a = a->ai_next) {
      sock = ::socket(a->ai_family, a->ai_socktype, a->ai_protocol);
      if (sock < 0) continue;
      fcntl(sock, F_SETFL, O_NONBLOCK);
      fcntl(sock, F_SETFD, FD_CLOEXEC);
      int yes = 1, bad = 0;
      setsockopt(sock, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof yes);
#ifdef SO_NOSIGPIPE
      setsockopt(sock, SOL_SOCKET, SO_NOSIGPIPE, &yes, sizeof yes);
#endif
      socklen_t len = sizeof bad;
      if (!::connect(sock, a->ai_addr, a->ai_addrlen) || (errno == EINPROGRESS && await(POLLOUT, 6000) && !getsockopt(sock, SOL_SOCKET, SO_ERROR, &bad, &len) && !bad))
        return true;
      ::close(sock);
      sock = -1;
    }
    return fail("The server does not answer."), false;
  }
  bool secure(const std::string &host) {
    if (!tls.open()) return fail("OpenSSL is missing on this computer."), false;
    ssl = tls.sslNew(tls.ctx);
    if (!ssl) return false;
#ifdef _WIN32
    tls.fd(ssl, winSocket(sock));
#else
    tls.fd(ssl, sock);
#endif
    tls.ctrl(ssl, 55, 0, (void *)host.c_str());  // SSL_CTRL_SET_TLSEXT_HOSTNAME
    tls.ctrl(ssl, 33, 3, nullptr);                // SSL_CTRL_MODE: a write may be part done, and be tried again from another place
    if (!tls.host(ssl, host.c_str())) return false;
    for (int i = 0; i < 200 && !stop; i++) {
      const int k = tls.connect(ssl);
      if (k == 1) return true;
      const int e = tls.error(ssl, k);
      if (e != 2 && e != 3) break;
      if (!await(e == 2 ? POLLIN : POLLOUT, 6000)) break;
    }
    return fail("The server could not prove who it is."), false;
  }
 public:
  static std::string base64(const unsigned char *p, size_t n) {
    static const char *A = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string o;
    for (size_t i = 0; i < n; i += 3) {
      const unsigned v = p[i] << 16 | (i + 1 < n ? p[i + 1] << 8 : 0) | (i + 2 < n ? p[i + 2] : 0);
      for (int k = 0; k < 4; k++) o += (size_t)k <= std::min<size_t>(3, n - i) ? A[v >> (18 - 6 * k) & 63] : '=';
    }
    return o;
  }
 protected:

 public:
  static std::string pack64(const std::string &s) { return base64((const unsigned char *)s.data(), s.size()); }
  static std::string open64(const std::string &s) {
    std::string o;
    unsigned v = 0;
    int n = 0;
    for (char c : s) {
      const int k = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
      if (k < 0) break;
      v = v << 6 | (unsigned)k;
      if ((n += 6) >= 8) o += (char)(v >> (n -= 8) & 255);
    }
    return o;
  }

 private:
  void frame(int op, const std::string &s) {
    unsigned char k[4];
    if (!noise(k, 4)) k[0] = k[1] = k[2] = k[3] = 0x5a;
    sending += (char)(0x80 | op);
    if (s.size() < 126)
      sending += (char)(0x80 | s.size());
    else if (s.size() < 65536) {
      sending += (char)(0x80 | 126);
      sending += (char)(s.size() >> 8), sending += (char)s.size();
    } else {
      sending += (char)(0x80 | 127);
      for (int i = 7; i >= 0; i--) sending += (char)((uint64_t)s.size() >> (8 * i));
    }
    sending.append((const char *)k, 4);
    for (size_t i = 0; i < s.size(); i++) sending += (char)(s[i] ^ k[i & 3]);
  }
  // Takes whole frames off what has arrived. False: the other side has closed, or talks nonsense.
  bool frames() {
    for (;;) {
      const unsigned char *b = (const unsigned char *)got.data();
      if (got.size() < 2) return true;
      size_t head = 2, n = b[1] & 127;
      if (b[1] & 128) return fail("The server speaks another language."), false;
      if (n == 126) {
        if (got.size() < 4) return true;
        n = b[2] << 8 | b[3], head = 4;
      } else if (n == 127) {
        if (got.size() < 10) return true;
        uint64_t v = 0;
        for (int i = 2; i < 10; i++) v = v << 8 | b[i];
        if (v > MOST) return fail("The server sent too much at once."), false;
        n = (size_t)v, head = 10;
      }
      if (got.size() < head + n) return true;
      const int op = b[0] & 15;
      const bool fin = b[0] & 128;
      std::string s = got.substr(head, n);
      got.erase(0, head + n);
      if (op == 8) return fail("The server has closed the line."), false;
      if (op == 9) frame(10, s);
      if (op > 2) continue;
      if (op) part.clear(), partText = op == 1;
      part += s;
      if (part.size() > MOST) return fail("The server sent too much at once."), false;
      if (!fin) continue;
      std::lock_guard<std::mutex> l(m);
      // A recording is bigger than a pose. Bound the whole queue as well.
      if (queued + part.size() > 8 * MOST) return fail("The line is too far behind."), false;
      if (in.size() < 4000) queued += part.size(), in.push_back({partText, std::move(part), std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count()});
      part.clear();
    }
  }
  virtual void run(const std::string &url) {
    got.clear(), sending.clear(), part.clear();
    const bool safe = !url.compare(0, 6, "wss://");
    if (!safe && url.compare(0, 5, "ws://")) return fail("That is no address of a server.");
    const std::string rest = url.substr(safe ? 6 : 5), at = rest.substr(0, rest.find('/')), path = rest.size() > at.size() ? rest.substr(at.size()) : "/";
    const size_t c = at.rfind(':');
    const std::string host = at.substr(0, c), port = c == std::string::npos ? (safe ? "443" : "80") : at.substr(c + 1);
    if (!reach(host, port) || (safe && !secure(host))) return;
    unsigned char k[16];
    if (!noise(k, 16)) return;
    sending = "GET " + path + " HTTP/1.1\r\nHost: " + at + "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Version: 13\r\nUser-Agent: forest-city\r\nSec-WebSocket-Key: " + base64(k, 16) + "\r\n\r\n";
    char b[16384];
    bool up = false;
    double heard = 0;
    auto clock = [] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    heard = clock();
    while (!stop) {
      if (up) {
        std::lock_guard<std::mutex> l(m);
        while (!out.empty() && sending.size() < 65536) frame(out.front().text ? 1 : 2, out.front().s), out.pop_front();
      }
      while (!sending.empty()) {
        const int n = put(sending.data(), (int)std::min<size_t>(sending.size(), 16384));
        if (n < 0) return fail("The line to the server broke.");
        if (!n) break;
        sending.erase(0, n);
      }
      bool some = false;
      for (int n; (n = get(b, sizeof b));) {
        if (n < 0) return fail(up ? "The line to the server broke." : "The server does not answer.");
        got.append(b, n);
        some = true;
        if (got.size() > 2 * MOST) return fail("The server sent too much at once.");
      }
      if (some) heard = clock();
      if (!up) {
        const size_t e = got.find("\r\n\r\n");
        if (e != std::string::npos) {
          if (got.compare(0, 12, "HTTP/1.1 101")) return fail("There is no game server at that address right now.");
          got.erase(0, e + 4);
          up = true;
          state = UP;
        }
      }
      if (up && !frames()) return;
      if (clock() - heard > (up ? 40 : 10)) return fail("The server has gone quiet.");
      await(sending.empty() ? POLLIN : POLLIN | POLLOUT, 500);
    }
    if (!up) return;  // what was said last still goes out, and a word of goodbye, if the line takes it within half a second
    for (auto &g : out) frame(g.text ? 1 : 2, g.s);
    frame(8, std::string("\x03\xe8", 2));
    for (const double t = clock(); !sending.empty() && clock() - t < .5;) {
      const int n = put(sending.data(), (int)std::min<size_t>(sending.size(), 16384));
      if (n < 0) return;
      sending.erase(0, n);
      if (!n) usleep(5000);
    }
  }
};

// Questions to the website that owns the accounts, straight from this computer: the server of the worlds never sees a password. One job at a time; its thread
// may ask several things one after the other, on a fresh line each. Certificate and name are checked as for the game server, and a redirection is not followed.
struct Web : Wire {
  std::function<void()> job;
  std::string base;  // another place than the website
  ~Web() { hang(); }
  static const std::string &site() {
    static const std::string s = [] {
      const char *e = getenv("GRIDLOCK_SITE");
      std::string u = e ? e : "https://forestcity519.ca";
      while (!u.empty() && u.back() == '/') u.pop_back();
      return u;
    }();
    return s;
  }
  static double clock() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
  void start(std::function<void()> f) {
    hang();
    job = std::move(f);
    call(site());
  }
  bool busy() const { return state == CALLING; }
  void run(const std::string &) override { job(); }
  // From the job only. The status, 0 when there was no answer (why says it). The body is wiped.
  int ask(const char *method, const std::string &path, const std::string &bearer, std::string &body, std::string &to) {
    const int status = talk(method, path, bearer, body, to);
    wipe(body), wipe(sending), wipe(got);
    shut();
    return status;  // also when he has just turned away: a session that came must be known, to be ended
  }

 private:
  int talk(const char *method, const std::string &path, const std::string &bearer, const std::string &body, std::string &to) {
    why.clear(), to.clear();
    const std::string &url = base.empty() ? site() : base;
    const bool safe = !url.compare(0, 8, "https://");
    const std::string at = url.substr(std::min(url.size(), (size_t)(safe ? 8 : 7)));
    const size_t c = at.rfind(':');
    const std::string host = at.substr(0, c), port = c == std::string::npos ? (safe ? "443" : "80") : at.substr(c + 1);
    if (!safe && (url.compare(0, 7, "http://") || host != "127.0.0.1")) return fail("That is no safe address of a website."), 0;  // only for trying things out on this computer
    if (!reach(host, port) || (safe && !secure(host))) return 0;
    sending = std::string(method) + " " + path + " HTTP/1.1\r\nHost: " + at + "\r\nConnection: close\r\nUser-Agent: forest-city\r\nAccept: application/json\r\nAccept-Language: en-CA\r\n";
    sending.reserve(sending.size() + body.size() + bearer.size() + 200);  // it must not move with a password inside
    if (!bearer.empty()) sending += "Authorization: Bearer ", sending += bearer, sending += "\r\n";
    if (!body.empty()) sending += "Content-Type: application/json\r\n";
    sending += fmt("Content-Length: %zu\r\n\r\n", body.size());
    sending += body;
    const double t0 = clock();
    auto late = [&] { return stop || clock() - t0 > 40; };  // it may look up a mail server first
    for (size_t k = 0; k < sending.size();) {
      const int n = put(sending.data() + k, (int)std::min<size_t>(sending.size() - k, 16384));
      if (n < 0 || late()) return fail("The website does not answer."), 0;
      k += n;
      if (!n) await(POLLOUT, 500);
    }
    char b[16384];
    size_t head = 0, need = 0;
    bool sized = false, parts = false, end = false;
    got.clear();
    while (!end) {
      const int n = get(b, sizeof b);
      if (n > 0) got.append(b, n);
      if (n < 0) end = true;
      if (late() || got.size() > 4 * MOST) return fail("The website does not answer."), 0;
      if (!head && (head = got.find("\r\n\r\n") + 4) == 3) head = 0;
      else if (head && !sized && !parts) {
        std::string h = got.substr(0, head);
        for (char &q : h) q = (char)tolower((unsigned char)q);
        parts = h.find("\r\ntransfer-encoding: chunked") != std::string::npos;
        const size_t l = h.find("\r\ncontent-length:");
        if (!parts && l != std::string::npos) sized = true, need = (size_t)strtoul(h.c_str() + l + 17, nullptr, 10);
      }
      if (head && sized && got.size() - head >= need) break;
      if (head && parts && unpack(head, to)) break;
      if (end && (!head || sized || parts)) return fail("The website does not answer."), 0;
      if (!n) await(POLLIN, 500);
    }
    if (!parts) to = got.substr(head, sized ? need : std::string::npos);
    int status = 0;
    return sscanf(got.c_str(), "HTTP/1.%*d %d", &status) == 1 ? status : (fail("The website does not answer."), 0);
  }
  bool unpack(size_t p, std::string &to) const {  // a body that came in numbered parts; false: not all here yet
    to.clear();
    for (;;) {
      const size_t e = got.find("\r\n", p);
      if (e == std::string::npos) return false;
      const size_t n = (size_t)strtoul(got.c_str() + p, nullptr, 16);
      if (!n) return true;
      if (n > got.size() || got.size() < e + 2 + n + 2) return false;
      to.append(got, e + 2, n);
      p = e + 2 + n + 2;
    }
  }
};
