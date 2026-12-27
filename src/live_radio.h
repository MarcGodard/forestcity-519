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
static const std::string &radioProgram() {  // empty: there is none, and the stations of the game itself play on
  static const std::string p = [] {
#ifdef _WIN32
    const std::string own = Town::folder() + "/../radio.exe";
#elif defined(__APPLE__)
    const std::string own = Town::folder() + "/../../MacOS/radio";
#else
    const std::string own = Town::folder() + "/../radio";
#endif
    if (!access(own.c_str(), R_OK)) return own;
#ifndef _WIN32
    const std::string path = getenv("PATH") ? getenv("PATH") : "";
    for (size_t a = 0, b; a <= path.size(); a = b + 1) {
      b = std::min(path.find(':', a), path.size());
      if (!access((path.substr(a, b - a) + "/ffmpeg").c_str(), X_OK)) return std::string("ffmpeg");
    }
#endif
    return std::string();
  }();
  return p;
}
static const std::vector<LiveStation> &liveStations() {
  static const std::vector<LiveStation> all = [] {
    std::vector<LiveStation> o;
    if (!gTown.on) return o;
    FILE *f = !radioProgram().empty() ? fopen((Town::folder() + "/" + gTown.file + ".radio").c_str(), "r") : nullptr;
    if (!f) return o;
    char line[1024];
    auto trim = [](std::string s) {
      const size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
      return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
    };
    while (fgets(line, sizeof line, f) && o.size() < 60) {
      const std::string s = trim(line);
      const size_t a = s.find('|'), b = a == std::string::npos ? a : s.find('|', a + 1);
      if (s.empty() || s[0] == '#' || b == std::string::npos) continue;
      LiveStation q{trim(s.substr(0, a)), trim(s.substr(a + 1, b - a - 1)), trim(s.substr(b + 1))};
      if (!q.url.compare(0, 8, "https://") || !q.url.compare(0, 7, "http://")) o.push_back(q);
    }
    fclose(f);
    return o;
  }();
  return all;
}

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
  static inline std::atomic<int> opened{0};  // for tests
  static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
  std::string title() const {
    std::lock_guard<std::mutex> l(m);
    return song;
  }
  void call(const std::string &s) {
    std::lock_guard<std::mutex> l(m);
    song = s;
  }
  void close_() {
#ifdef _WIN32
    if (pid > 0) winRadioClose(pid);
#else
    if (pid > 0) kill(pid, SIGKILL), waitpid(pid, nullptr, 0);
#endif
    for (int *f : {&out, &log})
      if (*f >= 0) ::close(*f), *f = -1;
    pid = 0;
    text.clear();
  }
  void open(const std::string &url) {
    close_();
    // The certificate is not asked for: it is a public broadcast, and Radio Western sends half of its own.
    const char *arg[] = {radioProgram().c_str(), "-nostdin", "-hide_banner", "-nostats", "-v", "verbose", "-protocol_whitelist", "http,https,tcp,tls,crypto", "-tls_verify", "0", "-user_agent", "gridlock/1.0", "-rw_timeout", "10000000", "-analyzeduration", "1000000", "-probesize", "120000", "-i", url.c_str(), "-vn", "-ac", "2", "-ar", "44100", "-f", "f32le", "pipe:1", nullptr};
#ifdef _WIN32
    opened++;
    pid = winRadioOpen(arg);
#else
    static std::mutex one;  // two sets, two threads: between pipe and fork the ffmpeg of the other would inherit this end, and never hear that it is closed
    std::lock_guard<std::mutex> lock(one);
    opened++;
    int a[2], b[2];
    if (pipe(a)) return;
    if (pipe(b)) {
      ::close(a[0]);
      ::close(a[1]);
      return;
    }
    for (int f : {a[0], a[1], b[0], b[1]}) fcntl(f, F_SETFD, FD_CLOEXEC);
#ifdef __linux__
    pid = vfork();  // fork copies the tables of five gigabytes and every page the game then writes: the picture stood still at each change of station. Until execvp the child may only make plain calls
#else
    pid = fork();
#endif
    if (!pid) {
#ifdef __linux__
      prctl(PR_SET_PDEATHSIG, SIGKILL);
#endif
      dup2(a[1], 1);
      dup2(b[1], 2);
      execvp(arg[0], (char *const *)arg);
      _exit(127);
    }
    ::close(a[1]);
    ::close(b[1]);
    out = a[0];
    log = b[0];
    fcntl(out, F_SETFL, O_NONBLOCK);
    fcntl(log, F_SETFL, O_NONBLOCK);
    if (pid < 0) pid = 0, close_();
#endif
  }
  // What the sound (0) or the log (1) has, waiting ms for it. 0: it is over, below 0: nothing yet.
  int get(int log_, void *b, int n, int ms) {
#ifdef _WIN32
    return winRadioRead(pid, log_, b, n, ms);
#else
    pollfd p{log_ ? log : out, POLLIN, 0};
    return poll(&p, 1, ms) > 0 ? (int)::read(p.fd, b, n) : -1;
#endif
  }
  // Song titles travel with the sound and ffmpeg writes them down. They are somebody else's words: plain letters only, and nothing that looks like code.
  void listen() {
    char b[2048];
    for (int n; (n = get(1, b, sizeof b, 0)) > 0;) text.append(b, n);
    for (size_t e; (e = text.find('\n')) != std::string::npos; text.erase(0, e + 1)) {
      const std::string l = text.substr(0, e);
      size_t a = l.find("StreamTitle");
      if (a == std::string::npos || (a = l.find(':', a)) == std::string::npos) continue;
      std::string s;
      for (char c : l.substr(a + 1)) s += c >= 32 && c < 127 ? c : ' ';
      if (const size_t q = s.find("text=\""); q != std::string::npos) {
        const size_t z = s.find('"', q + 6);
        const std::string who = s.substr(0, q);
        s = (who.find('=') == std::string::npos ? who : "") + s.substr(q + 6, z == std::string::npos ? z : z - q - 6);
      }
      auto junk = [](char c) { return c == ' ' || c == '.' || c == '-' || c == '~' || c == '\r'; };
      while (!s.empty() && junk(s[0])) s.erase(0, 1);
      while (!s.empty() && junk(s.back())) s.pop_back();
      if (s.find('=') != std::string::npos || s.find("://") != std::string::npos) s.clear();
      if (s.size() > 58) s = s.substr(0, 56) + "..";
      call(s);
    }
    if (text.size() > 1 << 16) text.clear();
  }
  // Up to n stereo frames; 0: nothing yet.
  int read(const std::string &url, float *o, int n) {
    if (!pid) {
      if (now() < next) return 0;
      open(url);
      next = now() + std::min(30, 3 << std::min(fails, 4));
      if (!pid) return 0;
    }
    listen();
    int have = 0;
    const int want = n * 8;
    while (have < want) {  // a frame is never torn: what has begun is waited for
      const int k = get(0, (char *)o + have, want - have, !have ? 20 : have % 8 ? 50 : 0);
      if (k > 0) {
        have += k;
        continue;
      }
      if (k == 0) {  // gone off the air, or never on it
        if (++fails > 1) {
          lost = true;
          if (url != mute && (mute = url, ++silent > 1)) reach = false;
        }
        close_();
        return 0;
      }
      if (have % 8 == 0) break;
    }
    n = have / 8;
    if (n) fails = silent = 0, reach = true, lost = false, mute.clear();
    for (int i = 0; i < n; i++) {  // stations differ in loudness by half: all are brought to about that of the game's own
      float &l = o[i * 2], &r = o[i * 2 + 1];
      if (!(fabsf(l) < 4 && fabsf(r) < 4)) l = r = 0;
      const float e = (l * l + r * r) * .5f;
      if (e > 1e-6f) level += (e - level) * (e > level ? 2e-5f : 6e-6f);
      const float g = clampf(.19f / sqrtf(level + 1e-6f), .35f, 3);
      l = clampf(l * g, -1, 1);
      r = clampf(r * g, -1, 1);
    }
    return n;
  }
  ~Receiver() { close_(); }
};
