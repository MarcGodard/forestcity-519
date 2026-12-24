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
#ifndef GAME_VERSION  // both from scripts/build-flags.sh; a build without a version or a key never looks for another
#define GAME_VERSION "dev"
#endif
#ifndef UPDATE_KEY
#define UPDATE_KEY ""
#endif
namespace sign {
#include "sign/tweetnacl.c"
#include "sign/blake2b.c"
void randombytes(u8 *, u64) { abort(); }  // only for making keys, which happens elsewhere
}  // namespace sign
#undef FOR
#undef sv
#undef ROTR64
#undef B2B_GET64
#undef B2B_G

struct Signed {
  static std::vector<std::string> lines(const std::string &t) {  // Tauri wraps minisign's text in one more layer of base64
    const std::string in = Wire::open64(t), &s = in.compare(0, 18, "untrusted comment:") ? t : in;
    std::vector<std::string> o(1);
    for (char c : s)
      if (c == '\n') o.emplace_back();
      else if (c != '\r') o.back() += c;
    return o;
  }
  static bool by(const std::string &key, const std::string &sig, const std::string &what) {
    std::vector<unsigned char> in(sig.begin(), sig.end()), out(64 + what.size());
    in.insert(in.end(), what.begin(), what.end());
    unsigned long long n = 0;
    return key.size() == 32 && sig.size() == 64 && !sign::crypto_sign_open(out.data(), &n, in.data(), in.size(), (const unsigned char *)key.data());
  }
  // Ours, and made for this name and this version.
  static bool good(const std::string &file, const std::string &sig, const std::string &key, const std::string &name, const std::string &version) {
    const auto k = lines(key), s = lines(sig);
    if (k.size() < 2 || s.size() < 4) return false;
    const std::string pub = Wire::open64(k[1]), one = Wire::open64(s[1]), all = Wire::open64(s[3]), head = "trusted comment: ";
    if (pub.size() != 42 || pub.compare(0, 2, "Ed") || one.size() != 74 || one.compare(0, 2, "ED") || pub.compare(2, 8, one, 2, 8) || s[2].compare(0, head.size(), head)) return false;
    const std::string said = s[2].substr(head.size());
    char h[64];
    sign::blake2b(h, 64, nullptr, 0, file.data(), file.size());
    if (!by(pub.substr(10), one.substr(10), std::string(h, 64)) || !by(pub.substr(10), all, one.substr(10) + said)) return false;
    int names = 0, versions = 0;
    for (size_t a = 0, b; a <= said.size(); a = b + 1) {
      b = std::min(said.find('\t', a), said.size());
      const std::string f = said.substr(a, b - a);
      if (!f.compare(0, 5, "file:")) names += f.substr(5) == name ? 1 : 9;
      if (!f.compare(0, 8, "version:")) versions += f.substr(8) == version ? 1 : 9;
    }
    return names == 1 && versions == 1;
  }
};

// A file from the web into memory. GitHub sends us on to another of its hosts: followed here, and only to these.
struct Fetch : Wire {
  std::function<void()> job;
  std::atomic<size_t> have{0}, all{0};
  ~Fetch() { hang(); }
  static const char *trial() {  // a feed on this computer, for trying things out
    const char *e = getenv("GRIDLOCK_UPDATES");
    return e && !strncmp(e, "http://127.0.0.1:", 17) ? e : nullptr;
  }
  static bool allowed(const std::string &u) {
    for (char c : u)
      if (c <= 32 || c > 126 || c == '@' || c == '\\') return false;
    if (trial() && !u.compare(0, 17, "http://127.0.0.1:")) return true;
    for (const char *h : {"https://raw.githubusercontent.com/MarcGodard/forestcity-519/", "https://github.com/", "https://release-assets.githubusercontent.com/", "https://objects.githubusercontent.com/"})
      if (!u.compare(0, strlen(h), h)) return true;
    return false;
  }
  void start(std::function<void()> f) {
    hang();
    job = std::move(f);
    have = all = 0;
    call("");
  }
  void run(const std::string &) override { job(); }
  bool stopped() const { return stop; }
  // From the job only. False: not all of it is here.
  bool load(std::string url, size_t most, std::string &to) {
    for (int hop = 0; hop < 6 && allowed(url); hop++) {
      std::string next;
      const int s = talk(url, most, to, next);
      shut();
      if (s == 200) return true;
      if (s < 301 || s > 308 || next.empty()) return false;
      url = next;
    }
    return false;
  }

 private:
  int talk(const std::string &url, size_t most, std::string &to, std::string &next) {
    const bool safe = !url.compare(0, 8, "https://");
    const size_t from = safe ? 8 : 7, e = std::min(url.find('/', from), url.size());
    const std::string at = url.substr(from, e - from), host = at.substr(0, at.find(':')), port = at.size() > host.size() ? at.substr(host.size() + 1) : safe ? "443" : "80";
    if (!reach(host, port) || (safe && !secure(host))) return 0;
    const std::string q = "GET " + (e < url.size() ? url.substr(e) : "/") + " HTTP/1.1\r\nHost: " + at + "\r\nConnection: close\r\nUser-Agent: forest-city\r\nAccept: */*\r\n\r\n";
    double t = Web::clock();
    const auto late = [&] { return stop || Web::clock() - t > 30; };  // since anything last came
    for (size_t k = 0; k < q.size();) {
      const int n = put(q.data() + k, (int)(q.size() - k));
      if (n < 0 || late()) return 0;
      k += n;
      if (!n) await(POLLOUT, 500);
    }
    std::vector<char> b(1 << 16);
    std::string head;
    size_t end = std::string::npos;
    to.clear();
    while (end == std::string::npos) {
      const int n = get(b.data(), 4096);
      if (n < 0 || late() || head.size() > 1 << 16) return 0;
      if (n) head.append(b.data(), n), end = head.find("\r\n\r\n");
      else await(POLLIN, 500);
    }
    to = head.substr(end + 4), head.resize(end + 2);
    int status = 0;
    if (sscanf(head.c_str(), "HTTP/1.%*d %d", &status) != 1) return 0;
    next = field(head, "location");
    if (status != 200) return status;
    const std::string size = field(head, "content-length");
    if (size.empty() || size.size() > 10 || size.find_first_not_of("0123456789") != std::string::npos) return 0;
    const size_t need = (size_t)strtoull(size.c_str(), nullptr, 10);
    if (!need || need > most || to.size() > need) return 0;
    to.reserve(need), all = need, have = to.size();
    for (t = Web::clock(); to.size() < need;) {
      const int n = get(b.data(), (int)std::min(b.size(), need - to.size()));
      if (n < 0 || late()) return 0;
      if (n) to.append(b.data(), n), have = to.size(), t = Web::clock();
      else await(POLLIN, 500);
    }
    return status;
  }
  static std::string field(const std::string &head, const char *name) {
    for (size_t a = head.find("\r\n"); a != std::string::npos && a + 2 < head.size(); a = head.find("\r\n", a + 2)) {
      const size_t c = head.find(':', a + 2), e = head.find("\r\n", a + 2);
      if (c == std::string::npos || c > e || c - a - 2 != strlen(name)) continue;
      bool same = true;
      for (size_t i = 0; name[i]; i++) same &= tolower((unsigned char)head[a + 2 + i]) == name[i];
      if (!same) continue;
      const size_t v = head.find_first_not_of(" \t", c + 1);
      return v >= e ? "" : head.substr(v, e - v);
    }
    return "";
  }
};

// Files, with nothing thrown: false when it did not work.
struct Shelf {
  static int kind(const std::string &p) {  // 0 nothing there, 1 a file, 2 a folder, 3 something else
    struct stat s;
#ifdef _WIN32
    if (stat(p.c_str(), &s)) return 0;
#else
    if (lstat(p.c_str(), &s)) return 0;
#endif
    return S_ISREG(s.st_mode) ? 1 : S_ISDIR(s.st_mode) ? 2 : 3;
  }
  static std::vector<std::string> list(const std::string &p) {
    std::vector<std::string> o;
    if (DIR *d = opendir(p.c_str())) {
      while (dirent *e = readdir(d))
        if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) o.push_back(e->d_name);
      closedir(d);
    }
    return std::sort(o.begin(), o.end()), o;
  }
  static void drop(const std::string &p) {  // a link goes, not what it leads to
    const int k = kind(p);
    if (k == 2) {
      for (auto &f : list(p)) drop(p + "/" + f);
      rmdir(p.c_str());
    } else if (k) {
#ifdef _WIN32
      chmod(p.c_str(), 0666);  // else a file marked read only stays
#endif
      unlink(p.c_str());
    }
  }
  static bool move(const std::string &a, const std::string &b) {
    for (int i = 0; i < 100; i++) {
#ifdef _WIN32
      if (kind(b) == 1) chmod(b.c_str(), 0666);
#endif
      if (!rename(a.c_str(), b.c_str())) return true;
#ifndef _WIN32
      break;
#endif
      usleep(100000);  // a virus scanner holds what is new for a while
    }
    return false;
  }
  static bool write(const std::string &p, const std::string &s, int mode = 0644) {
    const int f = ::open(p.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_BINARY, mode);
    if (f < 0) return false;
    size_t n = 0;
    while (n < s.size()) {
      const ssize_t k = ::write(f, s.data() + n, (unsigned)std::min<size_t>(s.size() - n, 1 << 20));
      if (k <= 0) break;
      n += k;
    }
    const bool ok = n == s.size() && !fsync(f);
    return !::close(f) && ok;
  }
  static bool read(const std::string &p, std::string &s) {
    s.clear();
    FILE *f = fopen(p.c_str(), "rb");
    if (!f) return false;
    std::vector<char> b(1 << 16);
    for (size_t k; (k = fread(b.data(), 1, b.size(), f));) s.append(b.data(), k);
    const bool ok = !ferror(f);
    return fclose(f), ok;
  }
  static bool copy(const std::string &a, const std::string &b) {
    struct stat s;
    std::string t;
    return !stat(a.c_str(), &s) && read(a, t) && write(b, t, s.st_mode & 0111 ? 0755 : 0644);
  }
  static bool note(const std::string &p, const std::string &s) {  // whole or not at all
    drop(p + ".tmp");
    return write(p + ".tmp", s) && move(p + ".tmp", p);
  }
  static bool same(const std::string &a, const std::string &b) {
    std::string x, y;
    return read(a, x) && read(b, y) && x == y;
  }
  static void settle() {
#ifndef _WIN32
    ::sync();  // names, too
#endif
  }
};

// Our packages, out of memory: zip (Windows, Mac) and tar.gz (Linux). Folders and files only, and only below the one folder the package holds.
struct Unpack {
  std::string to, top;
  std::function<bool()> stop;
  size_t sum = 0, count = 0;
  bool full = false;  // a file could not be written
  static constexpr size_t MOST = 2000u << 20, FILE_MOST = 600u << 20;

  static bool clean(const std::string &n) {
    if (n.empty() || n.size() > 300) return false;
    for (unsigned char c : n)
      if (c < 32 || c == 127 || strchr("\\:*?\"<>|", c)) return false;
    for (size_t a = 0, b; a <= n.size(); a = b + 1) {
      b = std::min(n.find('/', a), n.size());
      if (b == a || n[b - 1] == '.' || n[b - 1] == ' ') return false;  // "", "." and "..", and what Windows shortens
    }
    return true;
  }
  bool one(std::string name, bool folder, int mode, const std::string &s) {
    if (folder && !name.empty() && name.back() == '/') name.pop_back();
    if (!clean(name) || ++count > 20000 || (sum += s.size()) > MOST || stop()) return false;
    const size_t c = name.find('/');
    const std::string first = name.substr(0, c);
    if (top.empty()) top = first;
    if (first != top || (c == std::string::npos && !folder)) return false;
    if (c == std::string::npos) return true;
    const std::string p = to + name.substr(c);
    for (size_t i = to.size() + 1; (i = p.find('/', i)) != std::string::npos; i++) mkdir(p.substr(0, i).c_str(), 0755);
    if (folder) return mkdir(p.c_str(), 0755), Shelf::kind(p) == 2;
    full = !Shelf::write(p, s, mode & 0111 ? 0755 : 0644);  // never over anything
    return !full;
  }
  static unsigned num(const std::string &z, size_t p, int n) {
    unsigned v = 0;
    while (n--) v = v << 8 | (unsigned char)z[p + n];
    return v;
  }
  bool zip(const std::string &z) {
    if (z.size() < 22) return false;
    size_t e = z.size() - 22;
    while (e && z.size() - e < 65557 && z.compare(e, 4, "PK\5\6")) e--;
    if (z.compare(e, 4, "PK\5\6")) return false;
    size_t p = num(z, e + 16, 4);
    for (int n = (int)num(z, e + 10, 2); n; n--) {
      if (p + 46 > e || z.compare(p, 4, "PK\1\2")) return false;
      const unsigned how = num(z, p + 10, 2), sum = num(z, p + 16, 4), mode = z[p + 5] == 3 || z[p + 5] == 19 ? num(z, p + 40, 2) : 0;
      const size_t in = num(z, p + 20, 4), out = num(z, p + 24, 4), nl = num(z, p + 28, 2), at = num(z, p + 42, 4);
      if (p + 46 + nl > e || num(z, p + 8, 2) & 1 || (how && how != 8) || out > FILE_MOST) return false;
      const std::string name = z.substr(p + 46, nl);
      p += 46 + nl + num(z, p + 30, 2) + num(z, p + 32, 2);
      if (!name.compare(0, 9, "__MACOSX/") || !name.compare(name.rfind('/') + 1, 2, "._")) continue;  // a Mac's notes about files
      const bool folder = !name.empty() && name.back() == '/';
      if (const unsigned t = mode & 0170000; t && t != (folder ? 0040000u : 0100000u)) return false;  // a link, or worse
      if (at + 30 > e || z.compare(at, 4, "PK\3\4")) return false;
      const size_t from = at + 30 + num(z, at + 26, 2) + num(z, at + 28, 2);
      if (from > e || in > e - from) return false;
      std::string s;
      if (how) {
        s.resize(out + 1);  // one more, to notice what is longer than it says
        z_stream q{};
        if (inflateInit2(&q, -15) != Z_OK) return false;
        q.next_in = (Bytef *)z.data() + from, q.avail_in = (uInt)in, q.next_out = (Bytef *)&s[0], q.avail_out = (uInt)s.size();
        const bool ok = inflate(&q, Z_FINISH) == Z_STREAM_END && q.total_out == out;
        inflateEnd(&q);
        if (!ok) return false;
        s.resize(out);
      } else if (in != out) return false;
      else s = z.substr(from, in);
      if (crc32(0, (const Bytef *)s.data(), (uInt)s.size()) != sum || !one(name, folder, mode, s)) return false;
    }
    return count > 0;
  }
  bool tar(const std::string &z) {
    z_stream q{};
    if (inflateInit2(&q, 15 + 16) != Z_OK) return false;
    q.next_in = (Bytef *)z.data(), q.avail_in = (uInt)z.size();
    bool end = false;
    const auto take = [&](std::string &s, size_t n) {
      s.resize(n);
      q.next_out = (Bytef *)&s[0], q.avail_out = (uInt)n;
      while (q.avail_out && !end) {
        const int r = inflate(&q, Z_NO_FLUSH);
        end = r == Z_STREAM_END;
        if (r != Z_OK && !end) return false;
      }
      return !q.avail_out;
    };
    std::string h, s;
    bool ok = false;
    while (take(h, 512)) {
      if (!h[0]) {  // empty blocks close it; the checksum of the whole comes last
        ok = count > 0;
        while (ok && !end) ok = take(h, 512) || end;
        break;
      }
      const auto text = [&](int at, int n) { return std::string(h, at, n).c_str() + std::string(); };
      const std::string name = !h.compare(257, 6, std::string("ustar\0", 6)) && h[345] ? text(345, 155) + "/" + text(0, 100) : text(0, 100);
      const size_t n = (size_t)strtoull(text(124, 12).c_str(), nullptr, 8);
      const char t = h[156];
      if ((t && t != '0' && t != '5') || h[124] & 0x80 || n > FILE_MOST || (t == '5' && n)) break;
      if (!take(s, (n + 511) / 512 * 512)) break;
      s.resize(n);
      if (!one(name, t == '5', (int)strtol(text(100, 8).c_str(), nullptr, 8), s)) break;
    }
    inflateEnd(&q);
    return ok;
  }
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

  static bool parse(const std::string &s, std::array<int, 4> &v) {
    v = {};
    size_t p = 0;
    for (int i = 0; i < 4; i++) {
      const size_t from = p;
      while (p < s.size() && isdigit((unsigned char)s[p])) v[i] = p - from < 6 ? v[i] * 10 + s[p] - '0' : v[i], p++;
      if (p == from || p - from > 6) return false;
      if (p == s.size()) return i > 0;
      if (s[p++] != '.') return false;
    }
    return false;
  }
  static bool newer(const std::string &a, const std::string &b) {
    std::array<int, 4> x, y;
    return parse(a, x) && parse(b, y) && x > y;
  }
  bool able() const {
    std::array<int, 4> v;
    return *UPDATE_KEY && parse(GAME_VERSION, v) && !root.empty();
  }

  // ---- the menu ----
  void title() {  // every picture of the title
    if (fresh) fresh = false, wipe();
#ifdef _WIN32
    if (static bool once = true; once && !root.empty()) once = false, winListed(root.c_str(), GAME_VERSION);
#endif
    if (looked || !ask || !able() || (getenv("GRIDLOCK_SHOTS") && !Fetch::trial())) return;
    looked = true;
    line.start([this] {
      std::string t;
      if (!line.load(Fetch::trial() ? Fetch::trial() : FEED, 1 << 16, t)) return;  // not online: not a word
      const Js j = Js::read(t);
      const Js &k = j["platforms"].kids.empty() ? j : j["platforms"][SYSTEM];  // one file for all systems, or an answer for this one, as updates.sitetra.com gives it
      version = j["version"].s, url = k["url"].s, sig = k["signature"].s;
      std::string bad;
      Shelf::read(U + "/bad", bad);
      if (!newer(version, GAME_VERSION) || version == bad || !Fetch::allowed(url) || url.substr(url.rfind('/') + 1) != PACK) return;
      here = hindrance();
      phase = THERE;
    });
  }
  static constexpr const char *MOVE = "Close the game and move Forest City into your Applications folder, so that it can update itself.";
  // A Mac runs what came from the web and was not moved by hand from a hidden place; straight from the disk image it cannot be replaced either.
  bool misplaced() const {
    static const bool so = root.find("/AppTranslocation/") != std::string::npos || (!root.compare(0, 9, "/Volumes/") && access(root.substr(0, root.rfind('/')).c_str(), W_OK));
    return so;
  }
  bool looking() const { return line.state == Wire::CALLING; }
  bool offer() const { return phase != NONE; }
  std::string brief() const {
    const int p = phase;
    return p == THERE || p == SORRY ? "New version " + version + " is ready. Update now?" : p == LOADING ? fmt("Loading, %d %%", (int)(share() * 100)) : p == NONE ? "" : "One moment ...";
  }
  float share() const { return line.all ? (float)line.have / line.all : 0; }
  float megabytes() const { return line.all / 1e6f; }
  void take() {
    if ((phase != THERE && phase != SORRY) || !here.empty()) return;
    line.hang();
    phase = LOADING;
    line.start([this] {
      const char *s = hold() ? fetch() : "Another copy of the game is doing this already.";
      if (s && held) clear();
      if (s) release(), word = s;
      phase = s ? line.stopped() ? THERE : SORRY : SET;
    });
  }
  void cancel() {
    if (phase != LOADING) return;
    line.hang();
    if (phase != SET) phase = THERE;
  }

  // ---- the first thing the program does ----
  void first() {
    if (const char *h = getenv("GRIDLOCK_HELLO")) _exit(strcmp(h, GAME_VERSION) != 0);  // whether this version can run here at all, see fetch()
    std::array<int, 4> v;
    if (!parse(GAME_VERSION, v) || getenv("GRIDLOCK_CLIP") || !locate()) return;
    for (int i = 0; !hold(); i++) {  // another copy is at it. Putting in takes seconds, and until then this folder is no game; loading takes longer and does no harm
      if (i > 600 || (!Shelf::kind(U + "/ready") && !Shelf::kind(U + "/done"))) return staged.empty() ? void() : exit(1);
      usleep(100000);
    }
    begin();
    release();
  }
  void turned() {  // he closed the window while it was loading, which says nothing against this version
    if (fresh) Shelf::drop(U + "/begun");
  }
  // After everything is saved and closed. Does not come back when there is something to put in.
  void leave() {
    if (phase != SET) return;
#ifdef UPDATE_APP
    start();
#else
    hand("new");
#endif
  }
#ifdef UPDATE_TEST
  static void told(const char *s) {  // a file, for Windows hands on no output
    if (FILE *f = fopen(getenv("UPDATE_LOG") ? getenv("UPDATE_LOG") : "/dev/stdout", "ab")) fprintf(f, "%s\n", s), fclose(f);
  }
#endif
  static void step(const char *who) {  // the tests kill it at each of these
#ifdef UPDATE_TEST
    static std::map<std::string, int> n;
    const char *e = getenv("UPDATE_DIE");
    if (e && e == std::string(who) + ":" + std::to_string(++n[who])) told((std::string("killed at ") + e).c_str()), _exit(9);
#endif
  }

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
  bool hold() {
    if (held) return true;
    const int f = ::open(root.c_str(), O_RDONLY | O_CLOEXEC);
    if (f <= 0 || flock(f, LOCK_EX | LOCK_NB)) return f > 0 && ::close(f), false;
    return held = f, true;
  }
  void release() {
    if (held) ::close(held), held = 0;
  }
#endif
  void wipe() {  // clear(), but not under the hands of another copy
    if (hold()) clear(), release();
  }
  Fetch line;  // last, so that its thread ends before the rest is gone

  void begin() {
    std::string s;
#ifdef UPDATE_APP
    if (Shelf::read(U + "/ready", s)) {  // the new one changed places with the old, or it did not come to that
      if (s != GAME_VERSION) return clear();
      if (!Shelf::move(U + "/new", U + "/old") || !Shelf::move(U + "/ready", U + "/done")) return clear();
    }
#else
    if (!staged.empty()) {
      if (Shelf::read(U + "/ready", s) && s == staged) install();
      return root.clear();  // somebody opened that folder and plays from there
    }
    if (Shelf::read(U + "/ready", s)) {
      if (s == "new" || s == "old") hand(s);  // comes back only when that one does not start
      return giveUp(s);
    }
#endif
    if (!Shelf::read(U + "/done", s) || s != GAME_VERSION) return clear();  // what a cut load left, or the player has put another one there
    if (size("begun") < 2 || !old()) return tick("begun"), fresh = true, void();
    // twice it has not come as far as the title: the old one again
    Shelf::note(U + "/bad", GAME_VERSION);
#ifdef UPDATE_APP
    if (swap(U + "/old/" + app(U + "/old"))) start();
    clear();
#else
    Shelf::drop(U + "/new"), Shelf::drop(U + "/put");
    if (mkdir((U + "/put").c_str(), 0755)) return;
    for (auto &f : Shelf::list(U + "/old"))
      if (Shelf::kind(U + "/old/" + f) == 1 && !Shelf::copy(U + "/old/" + f, U + "/put/" + f)) return;
    if (!Shelf::note(U + "/ready", "old")) return;
    Shelf::drop(U + "/done");
    hand("old");
#endif
  }
  bool locate() {
#ifdef UPDATE_APP
    char b[4096], r[PATH_MAX];
    uint32_t n = sizeof b;
    if (_NSGetExecutablePath(b, &n) || !realpath(b, r)) return false;
    const std::string me = r, tail = std::string("/Contents/MacOS/") + EXE;
    if (me.size() < tail.size() + 5 || me.compare(me.size() - tail.size() - 4, std::string::npos, ".app" + tail)) return false;
    root = me.substr(0, me.size() - tail.size());
    U = root.substr(0, root.rfind('/')) + "/.forest-city-update";
#else
    char b[4096];
    const ssize_t n = readlink("/proc/self/exe", b, sizeof b - 1);
    if (n <= 0) return false;
    std::string me(b, n), dir = me.substr(0, me.rfind('/'));
    for (const char *s : {"new", "old"})
      if (const std::string t = std::string("/.update/") + s; dir.size() > t.size() && !dir.compare(dir.size() - t.size(), std::string::npos, t)) staged = s, dir.resize(dir.size() - t.size());
    if (me.substr(me.rfind('/') + 1) != EXE) return false;
    root = dir, U = dir + "/.update";
#endif
    return true;
  }
  std::string hindrance() {
    if (misplaced()) return MOVE;
    const std::string by = "The game may not change the folder it is in. The new version is on the website.";
    if (!root.compare(0, 5, "/usr/") || !root.compare(0, 9, "/Volumes/")) return by;
    if (!hold()) return "";
    mkdir(U.c_str(), 0755);
    Shelf::drop(U + "/try");
    const bool ok = Shelf::write(U + "/try", "");
    clear(), release();
    return ok ? "" : by;
  }
  void clear() const {  // all but the note about a version that did not start. "ready" and "done" first: half a folder must not look like a whole one
    for (const char *s : {"ready", "done"}) Shelf::drop(U + "/" + s);
    for (auto &f : Shelf::list(U))
      if (f != "bad") Shelf::drop(U + "/" + f);
    rmdir(U.c_str());
  }
  size_t size(const char *n) const {
    std::string s;
    Shelf::read(U + "/" + n, s);
    return s.size();
  }
  void tick(const char *n) const {
    if (FILE *f = fopen((U + "/" + n).c_str(), "ab")) fputc('.', f), fclose(f);
  }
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
  bool old() const { return Shelf::kind(U + "/old/" + EXE) == 1; }
  static void start(const std::string &exe) {
#ifdef _WIN32
    winStart(exe.c_str());
#else
    execl(exe.c_str(), exe.c_str(), (char *)nullptr);
#endif
  }
  void hand(const std::string &which) {  // to the program in that folder. A count, for one that cannot even be started
    if (size("tries") > 2) return;
    tick("tries");
    release();
    start(U + "/" + which + "/" + EXE);
  }
  void giveUp(const std::string &which) {
    std::string v;
    Shelf::read(U + "/version", v);
    const bool in = (which == "new") == (v == GAME_VERSION);  // the program goes last: this one is already what was to come
    if (in && which == "new") {
      Shelf::note(U + "/done", GAME_VERSION), Shelf::drop(U + "/ready"), tick("begun"), fresh = true;
      return;
    }
    const std::string aside = U + (which == "new" ? "/old" : "/bin");
    for (auto &f : Shelf::list(aside)) {
      if (in || Shelf::kind(aside + "/" + f) != 2) continue;
      if (Shelf::kind(root + "/" + f)) Shelf::move(root + "/" + f, U + "/" + which + "/" + f);
      if (!Shelf::move(aside + "/" + f, root + "/" + f)) return;  // it is the only one there is: kept, for the next start
    }
    if (which == "new" && !v.empty() && !Shelf::kind(U + "/ran")) Shelf::note(U + "/bad", v);  // when it ran, a file was only held by something else
    clear();
  }
  // Runs in new/ or old/. Every step may be the last one before the light goes out, and be done again.
  void install() {
    const std::string from = U + "/" + staged, aside = U + (staged == "new" ? "/old" : "/bin");
    bool ok = true;
#ifdef _WIN32
    ok = false;
    for (int i = 0; i < 300 && !ok; i++) {  // while the game that started this still runs, its program cannot be written to
      const int f = ::open((root + "/" + EXE).c_str(), O_WRONLY | O_BINARY);
      if (f >= 0) ::close(f), ok = true;
      else usleep(100000);
    }
#endif
    if (!ok) Shelf::drop(U + "/ready"), release(), start(root + "/" + EXE), exit(1);  // a second one runs. Nothing has been touched yet
    mkdir(aside.c_str(), 0755);
    if (!Shelf::kind(U + "/ran")) tick("ran");
    for (auto &f : Shelf::list(from))  // what is missing in put/ is in already, or a virus scanner has taken it
      if (Shelf::kind(from + "/" + f) == 1 && !Shelf::kind(U + "/put/" + f) && !Shelf::same(from + "/" + f, root + "/" + f)) ok &= Shelf::copy(from + "/" + f, U + "/put/" + f);
    step("install");
    for (auto &f : Shelf::list(from)) {
      if (Shelf::kind(from + "/" + f) != 2) continue;
      if (Shelf::kind(root + "/" + f)) ok &= Shelf::move(root + "/" + f, aside + "/" + f), step("install");
      ok = ok && Shelf::move(from + "/" + f, root + "/" + f), step("install");
      if (!ok) break;
    }
    auto files = Shelf::list(U + "/put");
    std::stable_partition(files.begin(), files.end(), [](const std::string &f) { return f != EXE; });
    for (auto &f : files) ok = ok && Shelf::move(U + "/put/" + f, root + "/" + f), step("install");
    for (auto &f : Shelf::list(from))
      if (Shelf::kind(from + "/" + f) == 1) ok = ok && Shelf::same(from + "/" + f, root + "/" + f);
    if (!ok) release(), start(root + "/" + EXE), exit(1);  // it sends me here again, three times at most
    Shelf::settle();
    step("install");
    Shelf::drop(U + "/tries");
    if (staged == "new") Shelf::note(U + "/done", GAME_VERSION), step("install");
    Shelf::drop(U + "/ready");
    step("install");
    release();
    start(root + "/" + EXE);
    exit(1);
  }
#endif
#ifndef _WIN32
  bool runs(const std::string &exe) const {  // Windows finds out by starting it to put itself in, see hand()
    return Tool::wait(Tool::run({exe}, -1, -1, "", {"GRIDLOCK_HELLO=" + version}), 60);
  }
#endif
  // The thread: null when all is ready, else what to tell him.
  const char *fetch() {
    static const char *const FULL = "There is not enough room on this computer for the new version, or its folder cannot be written to. Nothing has changed.";
    static const char *const CANNOT = "The new version does not run on this computer. Nothing has changed.";
    std::string z;
    if (!line.load(url, 400u << 20, z)) return "The new version could not be loaded. Nothing has changed.";
    phase = OPENING;
    if (!Signed::good(z, sig, UPDATE_KEY, PACK, version) || !newer(version, GAME_VERSION)) return "What came is not signed by us, so it was thrown away. Nothing has changed.";
    clear();
    mkdir(U.c_str(), 0755);
    if (mkdir((U + "/new").c_str(), 0755)) return FULL;
    step("fetch");
    Unpack u;
    u.to = U + "/new";
    u.stop = [this] { return line.stopped(); };
    const bool ok = strstr(PACK, ".zip") ? u.zip(z) : u.tar(z);
    if (!ok) return u.full ? FULL : "The new version could not be unpacked. Nothing has changed.";
    std::string().swap(z);
    step("fetch");
#ifdef UPDATE_APP
    const std::string a = app(U + "/new");
    if (a.empty()) return "The new version could not be unpacked. Nothing has changed.";
    if (!runs(U + "/new/" + a + "/Contents/MacOS/" + EXE)) return CANNOT;
    if (!Shelf::note(U + "/ready", version)) return FULL;
    Shelf::settle();
    step("fetch");
    if (!swap(U + "/new/" + a)) return "The Mac does not let the game replace itself. The new version is on the website.";
    step("fetch");
#else
    if (Shelf::kind(U + "/new/" + EXE) != 1 || Shelf::kind(U + "/new/cities") != 2) return "The new version could not be unpacked. Nothing has changed.";
#ifndef _WIN32
    if (!runs(U + "/new/" + EXE)) return CANNOT;
#endif
    if (mkdir((U + "/put").c_str(), 0755) || mkdir((U + "/old").c_str(), 0755)) return FULL;
    for (auto &f : Shelf::list(U + "/new"))
      if (Shelf::kind(U + "/new/" + f) == 1 && !Shelf::copy(U + "/new/" + f, U + "/put/" + f)) return FULL;
    for (auto &f : Shelf::list(root)) {
      const bool dll = f.size() > 4 && !f.compare(f.size() - 4, 4, ".dll");
      if ((dll || Shelf::kind(U + "/new/" + f)) && Shelf::kind(root + "/" + f) == 1 && !Shelf::copy(root + "/" + f, U + "/old/" + f)) return FULL;
    }
    step("fetch");
    if (!Shelf::note(U + "/version", version)) return FULL;
    Shelf::settle();
    if (!Shelf::note(U + "/ready", "new")) return FULL;
    Shelf::settle();
    step("fetch");
#endif
    return nullptr;
  }
};
static Update update;
