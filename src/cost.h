#pragma once
// ---- what a picture costs the main thread, for "bench" in linux/play.inc ----
// LAP("name") measures from here to the end of its block, without the laps
// inside it. One test of a bool while nobody measures. Main thread only: tiles
// are built by workers, so no lap inside what they call.
#include <chrono>
struct Cost {
  static inline bool on = false;
  static inline unsigned off =
      0; // parts left out to see what they cost, see Off
  enum Off {
    SHADOWS = 1,
    PEOPLE = 2,
    CARS = 4,
    LEAVES = 8,
    FIRST = 16,
    SCREEN = 32,
    SHADE = 64,
    PROPS = 128,
    AFAR = 256,
    OVER = 512,
    GLASS = 1024,
    FARSHADE = 2048,
    STARS = 4096
  };
  static bool without(Off k) { return off & k; }
  struct Part {
    const char *name;
    double now = 0, sum = 0, worst = 0; // ms: this picture, all, in one picture
  };
  static inline std::vector<Part> part;
  static inline std::vector<std::pair<int, double>>
      open; // which are running, and since when they are on their own
  static inline long calls = 0, runs = 0,
                     sent = 0; // draw calls, meshes among them that are one of
                               // many, bytes to the card
  static inline long long held = 0; // bytes of meshes on the card
  static double ms() {
    return std::chrono::duration<double, std::milli>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
  }
  static int find(const char *n) {
    for (size_t i = 0; i < part.size(); i++)
      if (!strcmp(part[i].name, n))
        return (int)i;
    part.push_back({n});
    return (int)part.size() - 1;
  }
  static inline double tris = 0;
  static void begin(int k) {
    const double t = ms();
    if (!open.empty())
      part[open.back().first].now += t - open.back().second;
    open.push_back({k, t});
  }
  static void end() {
    const double t = ms();
    part[open.back().first].now += t - open.back().second;
    open.pop_back();
    if (!open.empty())
      open.back().second = t;
  }
  struct Lap {
    const bool is = on;
    explicit Lap(int k) {
      if (is)
        begin(k);
    }
    ~Lap() {
      if (is)
        end();
    }
  };
  struct Laps { // one after the other in one long function
    const bool is = on;
    bool run = false;
    void to(const char *n) {
      if (!is)
        return;
      if (run)
        end();
      begin(find(n)), run = true;
    }
    ~Laps() {
      if (run)
        end();
    }
  };
};
#define LAP_2(n, l)                                                            \
  static const int lapId##l = Cost::find(n);                                   \
  const Cost::Lap lap##l(lapId##l)
#define LAP_1(n, l) LAP_2(n, l)
#define LAP(n) LAP_1(n, __LINE__)
