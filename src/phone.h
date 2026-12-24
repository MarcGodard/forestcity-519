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
  bool open() const { return th.joinable(); }

  static bool home(uint32_t a) {  // private addresses only, in host order
    return a >> 24 == 10 || a >> 20 == 0xac1 || a >> 16 == 0xc0a8;
  }
  // The address of the network that leads out of the house: bridges of containers and the like have private addresses too, and no phone on them.
  static uint32_t address() {
    std::multimap<unsigned, std::string> way;  // the default routes, best first. The first may lead into a tunnel, where there is no phone either
#ifdef __linux__
    if (FILE *f = fopen("/proc/net/route", "r")) {
      char l[300], name[64];
      unsigned to, by, flags, metric, mask;
      int a, b;
      while (fgets(l, sizeof l, f))
        if (sscanf(l, "%63s %x %x %x %d %d %u %x", name, &to, &by, &flags, &a, &b, &metric, &mask) == 8 && !to && !mask) way.insert({metric, name});
      fclose(f);
    }
#endif
    std::vector<std::pair<std::string, uint32_t>> mine;
    ifaddrs *all = nullptr;
    if (getifaddrs(&all)) return 0;
    for (ifaddrs *q = all; q; q = q->ifa_next) {
      if (!q->ifa_addr || q->ifa_addr->sa_family != AF_INET || !(q->ifa_flags & IFF_UP) || q->ifa_flags & (IFF_LOOPBACK | IFF_POINTOPOINT)) continue;
      const uint32_t a = ntohl(((sockaddr_in *)q->ifa_addr)->sin_addr.s_addr);
      if (home(a)) mine.push_back({q->ifa_name, a});
    }
    freeifaddrs(all);
#ifndef __linux__
    return mine.empty() ? 0 : mine[0].second;
#endif
    for (auto &w : way)
      for (auto &m : mine)
        if (m.first == w.second) return m.second;
    return 0;
  }
  // file: the clip; name: what it is called on the phone; words: ready to paste under it.
  bool start(const std::string &file, const std::string &name, const std::string &words) {
    stop();
    looked = sent = 0;
    url.clear(), why.clear();
    const uint32_t a = address();
    if (!a) return why = "This computer is not on a home network, so no phone can reach it.", false;
    unsigned char dice[16];
    FILE *r = fopen("/dev/urandom", "rb");
    const bool good = r && fread(dice, 1, sizeof dice, r) == sizeof dice;
    if (r) fclose(r);
    film = good ? ::open(file.c_str(), O_RDONLY | O_CLOEXEC) : -1;
    struct stat st;
    if (film < 0 || fstat(film, &st) || !S_ISREG(st.st_mode)) return stop(), why = "The clip cannot be read.", false;
    size = st.st_size;
    key.clear();
    for (unsigned char c : dice) key += fmt("%02x", c);
    sockaddr_in s = {};
    s.sin_family = AF_INET;
    s.sin_addr.s_addr = htonl(a);
    socklen_t l = sizeof s;
#ifdef __linux__  // closed to other programs from the first moment: ffmpeg may be started by another thread just now
    door = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
    const int rung = pipe2(bell, O_CLOEXEC);
#else
    door = socket(AF_INET, SOCK_STREAM, 0);
    const int rung = pipe(bell);
#endif
    if (door < 0 || rung || bind(door, (sockaddr *)&s, sizeof s) || listen(door, GUESTS) || getsockname(door, (sockaddr *)&s, &l))
      return stop(), why = "The network of this computer does not let the game in.", false;
    for (int f : {door, bell[0], bell[1]}) fcntl(f, F_SETFD, FD_CLOEXEC), fcntl(f, F_SETFL, O_NONBLOCK);
    called.clear();
    for (char c : name) called += isalnum((unsigned char)c) || strchr(" .-()", c) ? c : '_';  // he may have renamed it, and this goes into a header
    page = paper(words);
    url = fmt("http://%u.%u.%u.%u:%d/%s", a >> 24, a >> 16 & 255, a >> 8 & 255, a & 255, ntohs(s.sin_port), key.c_str());
    th = std::thread([this] { serve(); });
    return true;
  }
  void stop() {
    if (th.joinable()) {
      (void)!write(bell[1], "", 1);
      th.join();
    }
    for (int *f : {&door, &film, &bell[0], &bell[1]})
      if (*f >= 0) ::close(*f), *f = -1;
    url.clear();
  }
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
    double wait() const { return now() + (knows ? 600 : 30); }  // a phone that asks "Download?" holds still until somebody answers
  };
  static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
  static std::string plain(const std::string &s) {
    std::string o;
    for (char c : s) o += c == '<' ? "&lt;" : c == '&' ? "&amp;" : c == '"' ? "&quot;" : std::string(1, c);
    return o;
  }
  std::string paper(const std::string &words) const {
    static const char *P = R"HTML(<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Your Forest City clip</title>
<style>body{margin:0;background:#062c23;color:#f6faf7;font:18px/1.45 system-ui,sans-serif;text-align:center}main{max-width:460px;margin:auto;padding:18px}h1{font-size:24px;margin:.2em 0 .6em}
video{width:100%;max-height:58vh;border-radius:12px;background:#000}a.b,button{display:block;box-sizing:border-box;width:100%;margin:14px 0;padding:16px;border:0;border-radius:12px;background:#fbb51c;color:#15131a;font:700 20px system-ui,sans-serif;text-decoration:none}
button.s{background:#e0ebe6}ol{text-align:left;padding-left:1.3em}li{margin:.5em 0}textarea{width:100%;box-sizing:border-box;border-radius:10px;border:0;padding:12px;font:17px system-ui,sans-serif}small{opacity:.75}</style>
<main><h1>Your Forest City clip</h1><video src="KEY/clip.mp4" controls playsinline preload="metadata"></video>
<a class="b" id="save" href="KEY/save.mp4" download="NAME">Save the clip</a><div id="how"></div>
<textarea id="t" rows="3" readonly>WORDS</textarea><button class="s" id="copy">Copy the caption</button><small>This page closes when you leave it in the game.</small></main>
<script>
var $=function(i){return document.getElementById(i)},u=navigator.userAgent,ios=/iPhone|iPad|iPod/.test(u)||(/Mac/.test(u)&&navigator.maxTouchPoints>1),and=/Android/.test(u);
$('how').innerHTML=ios?'<ol><li>Tap <b>Save the clip</b>, then <b>Download</b>.</li><li>Tap the <b>download arrow</b> next to the address, then the clip.</li><li>Tap the <b>share sign</b>: pick <b>Instagram</b>, or <b>Save Video</b> to keep it in Photos.</li></ol>'
:and?'<ol><li>Tap <b>Save the clip</b>. If the phone asks, choose <b>Keep</b>.</li><li>Open Instagram or TikTok and start a new post: the clip is the newest one there.</li></ol>'
:'<p>Save it, then post it from your phone or from instagram.com.</p>';
$('copy').onclick=function(){var t=$('t'),b=this;t.readOnly=false;t.focus();t.setSelectionRange(0,9999);var ok=false;try{ok=document.execCommand('copy')}catch(e){}t.readOnly=true;t.blur();b.textContent=ok?'Copied':'Hold the text to copy it'};
</script></html>)HTML";
    std::string o = P;
    auto swap = [&](const char *a, const std::string &b) {
      for (size_t i = 0; (i = o.find(a, i)) != std::string::npos; i += b.size()) o.replace(i, strlen(a), b);
    };
    swap("KEY", key), swap("NAME", plain(called)), swap("WORDS", plain(words));
    return o;
  }
  static std::string head(const char *what, const std::string &more, off_t n) {
    return fmt("HTTP/1.1 %s\r\nContent-Length: %lld\r\n", what, (long long)n) + more +
           "Connection: close\r\nCache-Control: no-store\r\nReferrer-Policy: no-referrer\r\nX-Content-Type-Options: nosniff\r\n"
           "Content-Security-Policy: default-src 'none'; media-src 'self'; connect-src 'self'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; frame-ancestors 'none'\r\n\r\n";
  }
  // What a finished request gets. Only GET and HEAD of the page and the clip; everything else, a wrong key too, is the same short no.
  void answer(Guest &g) {
    char how[8] = "", path[200] = "";
    const int n = sscanf(g.ask.c_str(), "%7s %199s", how, path);
    const bool peek = !strcmp(how, "HEAD"), ok = n == 2 && (peek || !strcmp(how, "GET"));
    const std::string p = path, me = "/" + key;
    g.knows = ok && !p.compare(0, me.size(), me);
    if (ok && p == me) {
      g.out = head("200 OK", "Content-Type: text/html; charset=utf-8\r\n", (off_t)page.size()) + (peek ? "" : page);
      looked++;
      return;
    }
    const bool keep = p == me + "/save.mp4";
    if (!ok || (!keep && p != me + "/clip.mp4")) {
      g.out = head(ok ? "404 Not Found" : "405 Method Not Allowed", "", 0);
      return;
    }
    // A video in Safari asks for pieces.
    long long a = 0, b = (long long)size - 1;
    bool part = false;
    std::string low = g.ask;
    for (char &c : low) c = (char)tolower((unsigned char)c);
    if (const size_t r = low.find("\r\nrange: bytes="); r != std::string::npos) {
      const char *q = low.c_str() + r + 15;
      char *e;
      if (!isdigit((unsigned char)q[*q == '-']))
        a = -1;
      else if (*q == '-')
        a = std::max(0ll, (long long)size - strtoll(q + 1, nullptr, 10));
      else {
        a = strtoll(q, &e, 10);
        if (*e == '-' && isdigit((unsigned char)e[1])) b = std::min(b, strtoll(e + 1, nullptr, 10));
      }
      if (a < 0 || a > b) {
        g.out = head("416 Range Not Satisfiable", fmt("Content-Range: bytes */%lld\r\n", (long long)size), 0);
        return;
      }
      part = true;
    }
    std::string more = "Content-Type: video/mp4\r\nAccept-Ranges: bytes\r\n";
    if (part) more += fmt("Content-Range: bytes %lld-%lld/%lld\r\n", a, b, (long long)size);
    if (keep) more += "Content-Disposition: attachment; filename=\"" + called + "\"\r\n";
    g.out = head(part ? "206 Partial Content" : "200 OK", more, (off_t)(b - a + 1));
    if (!peek) g.at = (off_t)a, g.end = (off_t)b + 1, g.all = keep && g.end == size;
  }
  void serve() {
    std::vector<Guest> in;
    std::vector<char> buf(1 << 16);
    auto leave = [&](Guest &g) { ::close(g.s), g.s = -1; };
    for (;;) {
      std::vector<pollfd> p{{bell[0], POLLIN, 0}, {door, (short)((int)in.size() < GUESTS ? POLLIN : 0), 0}};
      for (auto &g : in) p.push_back({g.s, (short)(g.out.empty() && g.at >= g.end ? POLLIN : POLLOUT), 0});
      poll(p.data(), p.size(), 1000);
      if (p[0].revents) break;
      for (size_t i = 0; i < in.size(); i++) {
        Guest &g = in[i];
        const short ev = p[i + 2].revents;
        if (now() > g.till || ev & (POLLERR | POLLNVAL)) {
          leave(g);
          continue;
        }
        if (ev & POLLIN) {
          const ssize_t n = recv(g.s, buf.data(), buf.size(), 0);
          if (n <= 0) {
            if (n == 0 || (errno != EAGAIN && errno != EINTR)) leave(g);
            continue;
          }
          g.ask.append(buf.data(), (size_t)n);
          if (g.ask.size() > ASK)
            g.out = head("431 Request Header Fields Too Large", "", 0);
          else if (g.ask.find("\r\n\r\n") != std::string::npos)
            answer(g);
          if (!g.out.empty()) g.till = g.wait();
        } else if (ev & POLLOUT) {
          if (g.out.empty()) {
            const ssize_t n = pread(film, buf.data(), (size_t)std::min<off_t>((off_t)buf.size(), g.end - g.at), g.at);
            if (n <= 0) {
              leave(g);
              continue;
            }
            g.out.assign(buf.data(), (size_t)n), g.at += n;
          }
          const ssize_t n = send(g.s, g.out.data(), g.out.size(), QUIET);
          if (n < 0 && errno != EAGAIN && errno != EINTR) {
            leave(g);
            continue;
          }
          if (n > 0) g.out.erase(0, (size_t)n), g.till = g.wait();
          if (g.out.empty() && g.at >= g.end) {
            if (g.all) sent++;
            shutdown(g.s, SHUT_WR), leave(g);
          }
        }
      }
      in.erase(std::remove_if(in.begin(), in.end(), [](const Guest &g) { return g.s < 0; }), in.end());
      if (p[1].revents & POLLIN) {
        sockaddr_in who = {};
        socklen_t l = sizeof who;
#ifdef __linux__
        const int s = accept4(door, (sockaddr *)&who, &l, SOCK_CLOEXEC);
#else
        const int s = accept(door, (sockaddr *)&who, &l);
#endif
        if (s < 0) {
          usleep(50000);  // too many files open, perhaps: he would knock on without a pause
          continue;
        }
        if (who.sin_family != AF_INET || !home(ntohl(who.sin_addr.s_addr))) {
          ::close(s);
          continue;
        }
        fcntl(s, F_SETFD, FD_CLOEXEC), fcntl(s, F_SETFL, O_NONBLOCK);
#ifndef __linux__
        const int one = 1;
        setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
#endif
        in.push_back({});
        in.back().s = s, in.back().till = now() + 10;
      }
    }
    for (auto &g : in) leave(g);
  }
};
