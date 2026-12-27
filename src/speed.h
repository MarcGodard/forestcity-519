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
  static std::string clean(const std::string &s, size_t most = 150) {
    std::string o;
    for (char c : s) {
      if ((unsigned char)c < 32 || (unsigned char)c > 126) c = ' ';
      if (c != ' ' || (!o.empty() && o.back() != ' ')) o += c;
    }
    o.resize(std::min(o.size(), most));
    while (!o.empty() && o.back() == ' ') o.pop_back();
    return o.empty() ? "?" : o;
  }
  static std::string first(const std::string &path) {
    char b[256] = "";
    if (FILE *f = fopen(path.c_str(), "r")) {
      if (!fgets(b, sizeof b, f)) *b = 0;
      fclose(f);
    }
    b[strcspn(b, "\r\n")] = 0;
    return b;
  }
  void look() {
    double gb = 0;
#ifdef _WIN32
    char b[400] = "";
    winProcessor(b, sizeof b), processor = b;
    winChips(b, sizeof b), chips = b;
    gb = winMemory();
#elif defined(__APPLE__)
    char b[256] = "";
    size_t n = sizeof b - 1;
    sysctlbyname("machdep.cpu.brand_string", b, &n, nullptr, 0), processor = b;
    uint64_t m = 0;
    n = sizeof m;
    sysctlbyname("hw.memsize", &m, &n, nullptr, 0), gb = m / 1073741824.;
#else
    if (FILE *f = fopen("/proc/cpuinfo", "r")) {
      char l[512];
      while (processor.empty() && fgets(l, sizeof l, f))
        if (const char *c = strchr(l, ':'); c && !strncmp(l, "model name", 10)) processor = c + 1;
      fclose(f);
    }
    struct sysinfo s = {};
    if (!sysinfo(&s)) gb = (double)s.totalram * s.mem_unit / 1073741824.;
    for (int i = 0; i < 8; i++) {
      const std::string d = fmt("/sys/class/drm/card%d/device/", i), v = first(d + "vendor"), m = first(d + "device");
      if (v.empty()) continue;
      chips += (chips.empty() ? "" : ", ") + std::string(v == "0x10de" ? "NVIDIA " : v == "0x1002" ? "AMD " : v == "0x8086" ? "Intel " : v + " ") + (m.size() > 2 ? m.substr(2) : m);
    }
#endif
    processor = clean(processor), memory = fmt("%.0f GB", 2 * ceil(gb / 2));  // a part of it is always taken before the system counts
    if (!chips.empty()) chips = clean(chips);
  }
  static bool battery() {  // on it right now
#ifdef _WIN32
    return winBattery();
#elif defined(__APPLE__)
    // By name, for IOKit is not among the frameworks the game is linked with.
    static void *const lib = dlopen("/System/Library/Frameworks/IOKit.framework/IOKit", RTLD_LAZY);
    static const auto info = lib ? (CFTypeRef(*)())dlsym(lib, "IOPSCopyPowerSourcesInfo") : nullptr;
    static const auto type = lib ? (CFStringRef(*)(CFTypeRef))dlsym(lib, "IOPSGetProvidingPowerSourceType") : nullptr;
    const CFTypeRef q = info && type ? info() : nullptr;
    if (!q) return false;
    const CFStringRef s = type(q);
    const bool on = s && CFStringCompare(s, CFSTR("Battery Power"), 0) == kCFCompareEqualTo;
    CFRelease(q);
    return on;
#else
    bool on = false;
    if (DIR *d = opendir("/sys/class/power_supply")) {
      while (dirent *e = readdir(d)) {
        const std::string p = std::string("/sys/class/power_supply/") + e->d_name + "/";
        on |= first(p + "type") == "Battery" && first(p + "scope") != "Device" && first(p + "status") == "Discharging";  // a mouse has one too
      }
      closedir(d);
    }
    return on;
#endif
  }
};
static Machine machine;

struct Diary {  // the last things that happened, for a report he sends himself. Only words of the game: no names, no paths, nothing anybody has typed
  std::deque<std::string> l;
  void add(const std::string &s) {
    const int t = (int)Net::real() - (int)t0;
    l.push_back(fmt("%d:%02d ", t / 60, t % 60) + Machine::clean(s, 130));
    if (l.size() > 20) l.pop_front();
  }
  double t0 = Net::real();
};
static Diary diary;

#include "slowlog.h"
struct Speed {
  SlowLog slow;
  enum { ALL, DAY, NIGHT, WET, HIGHWAY, INSIDE, CROWD, ROWS };
  static const int FINE = 400, BINS = FINE + 500;  // a quarter of a millisecond each up to 100, then 10
  static constexpr double SLEPT = 5;               // longer than that the computer was away, not slow
  struct Row {
    double secs = 0, cpu = 0, card = 0;
    uint32_t n = 0, over50 = 0, over200 = 0, bin[BINS] = {};
    float at(double share) const {  // so many ms or less took this share of the pictures
      double k = 0;
      for (int i = 0; i < BINS && n; i++)
        if ((k += bin[i]) >= share * n) return i < FINE ? (i + .5f) * .25f : 105.f + (i - FINE) * 10;
      return 0;
    }
    std::string line() const {
      return fmt("%.1f min, median %.1f ms, slowest 5 %% %.1f ms, over 50 ms %u, over 200 ms %u, processor %.1f ms, card %.1f ms", secs / 60, at(.5), at(.95), over50, over200, cpu / std::max(1u, n), card / std::max(1u, n));
    }
  } row[ROWS];
  bool sharp = false, full = false, mains = false, battery = false;  // sharp: the option "Picture"
  int pw = 0, ph = 0;
  double hz = 60, scale = 0, load = 0;

  // One was shown. t: when, in seconds; ms: what the processor needed for it; count: he plays and sees it
  void picture(double t, double ms, float gpu, bool count, int w, int h, double hz_) {
    const double dt = t - last;
    last = t, pw = w, ph = h, hz = hz_;
    const bool on = count && was;
    was = count;
    slow.picture(t, dt * 1000, ms, gpu, on && dt > 0 && dt < SLEPT, w, h, hz_);
    if (!on || dt <= 0 || dt > SLEPT) return;
    near(t);
    now[at++ % NOW] = (float)(dt * 1000);
    scale += R.scale;
    const float d = (float)(dt * 1000);
    const int i = d < 100 ? (int)(d * 4) : std::min(BINS - 1, FINE + (int)((d - 100) / 10));
    const bool in[ROWS] = {true, !dark, dark, gEnv.rain > .05f, highway, sim.seat, crowd};
    for (int k = 0; k < ROWS; k++)
      if (in[k]) {
        Row &r = row[k];
        r.n++, r.bin[i]++, r.secs += dt, r.over50 += d > 50, r.over200 += d > 200, r.cpu += ms, r.card += gpu;
      }
    if (d > 200) diary.add(fmt("a picture took %.0f ms", d));
  }
  bool enough() const { return row[ALL].secs >= 20; }  // less than that says nothing
  std::string lines(bool well) const {
    static const char *const K[ROWS] = {"all", "day", "night", "wet", "highway", "inside", "crowd"};
    std::string s = common() + fmt("screen=%.0f Hz\nscale=%.0f %%\nplayed=%.0f minutes\nloading=%.1f seconds\nended=%s\n", hz, 100 * scale / std::max(1u, row[ALL].n), row[ALL].secs / 60, load, well ? "as usual" : "hard");
    for (int k = 0; k < ROWS; k++)
      if (row[k].n || !k) s += std::string(K[k]) + "=" + row[k].line() + "\n";
    return s;
  }
  std::string common() const {
    return "power=" + std::string(battery ? mains ? "both" : "battery" : "mains") + "\nprocessor=" + machine.processor + "\nmemory=" + machine.memory + (machine.chips.empty() ? "" : "\nchips=" + machine.chips) +
           fmt("\npicture=%d x %d\nwindow=%s\nsetting=%s\n", pw, ph, full ? "full screen" : "window", sharp ? "sharp" : "smooth");
  }
  std::string recent() const {  // the last few hundred pictures
    std::vector<float> v(now, now + std::min(at, NOW));
    if (v.empty()) return "not measured yet";
    std::sort(v.begin(), v.end());
    return fmt("median %.1f ms, slowest %.0f ms", v[v.size() / 2], v.back());
  }
  void power() { (Machine::battery() ? battery : mains) = true; }

 private:
  static constexpr size_t NOW = 600;
  float now[NOW] = {};
  size_t at = 0;
  double last = 0, looked = 0;
  bool was = false, dark = false, highway = false, crowd = false;
  void near(double t) {  // once a second: what is about him
    if (t - looked < 1) return;
    looked = t;
    dark = gEnv.night() > .5f;
    const int l = gMap.nearest(hero.p, nullptr, {0, 0, 0}, false, 14);
    highway = gTown.on && l >= 0 && gMap.road[gMap.lane[l].road].spd > 22.5f;  // over 80 km/h
    int n = 0;
    for (auto &q : life.npc) n += q.on && len(flat(q.p - hero.p)) < 50;
    crowd = n >= 45;  // of 72 there can be
  }
};
static Speed speed;
