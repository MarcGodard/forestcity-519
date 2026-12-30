// ---- work by the shift: a door where he puts in four hours for honest money, see Env::live for what becomes of the time ----
struct Work {
  static constexpr float HOURS = 4;
  static constexpr long EASY = 3;  // times the real wage: money is to be fun to earn
  static constexpr int A_DAY = 2, REST = 20 * 60;  // shifts a day when he plays alone; seconds of real time between two among others
  struct Job {
    const char *map, *what;
    vec2 at;
    int from, to;  // hours it is open
    long wage;     // an hour, before EASY. Ontario, end of 2026: nobody gets less than 17.95
  };
  // A new shift here can invite him back after his first pay.
  static const std::vector<Job> &jobs() {
    static const std::vector<Job> L = {
        {"SUPERMARKET JOB", "supermarket", {781.5f, -2655.0f}, 7, 22, 18},
        {"SUPERMARKET JOB", "supermarket", {-3435.5f, -446.5f}, 7, 22, 18},
        {"SUPERMARKET JOB", "supermarket", {1496.9f, 3005.1f}, 7, 22, 18},
        {"SUPERMARKET JOB", "supermarket", {6475.5f, -813.0f}, 7, 22, 18},
        {"COFFEE SHOP JOB", "coffee shop", {47.0f, -35.4f}, 6, 22, 18},
        {"COFFEE SHOP JOB", "coffee shop", {2853.8f, -1064.2f}, 6, 22, 18},
        {"COFFEE SHOP JOB", "coffee shop", {-1566.9f, -2977.5f}, 6, 22, 18},
        {"COFFEE SHOP JOB", "coffee shop", {-2586.3f, 1628.2f}, 6, 22, 18},
        {"KITCHEN JOB", "restaurant kitchen", {1949.8f, -2187.9f}, 10, 23, 19},
        {"KITCHEN JOB", "restaurant kitchen", {896.3f, -2576.5f}, 10, 23, 19},
        {"GARAGE JOB", "garage", {-555.3f, 578.2f}, 8, 18, 26},
        {"GARAGE JOB", "garage", {1403.5f, -864.7f}, 8, 18, 26},
        {"GARAGE JOB", "garage", {6105.8f, -505.8f}, 8, 18, 26},
        {"GARAGE JOB", "garage", {-47.8f, 5810.7f}, 8, 18, 26},
        {"WAREHOUSE JOB", "warehouse", {6289.7f, -3746.7f}, 6, 22, 22},
        {"WAREHOUSE JOB", "warehouse", {9028.1f, -76.5f}, 6, 22, 22},
        {"WAREHOUSE JOB", "warehouse", {7128.1f, 5506.9f}, 6, 22, 22},
        {"WAREHOUSE JOB", "warehouse", {3461.3f, 5718.8f}, 6, 22, 22},
        {"FACTORY JOB", "factory", {6598.8f, 176.0f}, 6, 22, 27},
        {"FACTORY JOB", "factory", {99.2f, 559.7f}, 6, 22, 27},
        {"FACTORY JOB", "factory", {6828.9f, 6232.2f}, 6, 22, 27},
        {"HOSPITAL JOB", "hospital porter", {1994.8f, 2604.1f}, 0, 24, 28},
        {"HOSPITAL JOB", "hospital porter", {-2126.6f, -3256.9f}, 0, 24, 28},
        {"HOSPITAL JOB", "hospital porter", {-397.7f, -1845.8f}, 0, 24, 28},
        {"OFFICE JOB", "office", {256.0f, -249.4f}, 8, 18, 34},
        {"OFFICE JOB", "office", {454.7f, -52.8f}, 8, 18, 34},
        {"OFFICE JOB", "office", {-298.7f, -177.8f}, 8, 18, 34}};
    static const std::vector<Job> none;
    return gTown.on && gTown.file == "london-on" ? L : none;
  }
  int day = 0, shifts = 0;  // of his own game, in the save
  long long last = 0;       // when he last worked among others, seconds since 1970. In the save: a new start of the game must not pay again
  static vec3 at(const Job &j) { return onLand({j.at.x, gTown.lift(j.at.x, j.at.y) + 1, j.at.y}); }
  void init() const {
    for (auto &j : jobs()) chart.fixed.push_back({at(j) + vec3{0, 1, 0}, 0x7af08a, BI_WORK, false, j.map});
  }
  void step() {
    if (hero.dead || hero.busted || missions.cur >= 0) return;
    for (auto &j : jobs()) {
      if (len(vec2{hero.p.x, hero.p.z} - j.at) > 60) continue;
      const vec3 p = at(j);
      beacons.add(p, .7f, 0x7af08a, false);
      if (hero.mode != PM_FOOT || places.dipT >= 0 || !near2(p, hero.p, 1.5f, 3)) continue;
      shopping.restT = std::max(shopping.restT, .05f);
      return offer(j);
    }
  }
  struct Shift {
    const Job *job = nullptr;
    const Week *week = nullptr;
    int until() const {
      if (week) return week->till(gEnv.day, (int)(gEnv.hour * 60));
      if (job->to - job->from == 24) return 2880;
      return gEnv.hour < job->from ? -1 : job->to * 60;
    }
    long pay() const { return job->wage * (long)HOURS * EASY; }
  } worked;
  int rest() const {
    if (!gEnv.live) return day == gEnv.day && shifts >= A_DAY ? 1 : 0;
    const long long left = last + REST - (long long)time(nullptr);
    return left > 0 && left <= REST ? (int)(left + 59) / 60 : 0;
  }
  std::string unavailable() const {
    if (hero.heat > 0) return "Nobody hires a man with the police behind him.";
    if (const int left = rest()) return gEnv.live ? fmt("You have just worked. The next shift is in %d min", left) : "Two shifts are enough for one day. Come back tomorrow.";
    return "";
  }
  void clockOut() {
    if (gEnv.live) last = (long long)time(nullptr);
    else shifts = day == gEnv.day ? shifts + 1 : 1, day = gEnv.day;
  }
  void offer(const Job &j) {
    Shift shift{&j};
    const long pay = shift.pay();
    if (auto why = unavailable(); !why.empty()) return gDash.hint(why, .2f);
    if (!gEnv.live) {
      const char sells = !strcmp(j.what, "supermarket") ? 'g' : !strcmp(j.what, "coffee shop") ? 'c' : !strcmp(j.what, "restaurant kitchen") ? 'f' : !strcmp(j.what, "garage") ? 'a' : 0;
      shift.week = sells ? shopping.weekAt(at(j), sells) : nullptr;
      const int t = shift.until();
      if (t < (shift.week ? floorf(gEnv.hour * 60) : gEnv.hour * 60) + HOURS * 60) {
        if (shift.week) return gDash.hint((t < 0 ? "" : "Too late for a shift. ") + shift.week->now(gEnv.day, gEnv.hour) + "  (" + j.what + ")", .2f);
        return gDash.hint(fmt("Shifts begin here from %s to ", Env::clock((float)j.from).c_str()) + Env::clock(j.to - HOURS) + "  (" + j.what + ")", .2f);
      }
    }
    gDash.hint(fmt("E: work a shift, %d hours, $%s  (%s)", (int)HOURS, commas(pay).c_str(), j.what), .2f);
    if (!gKeys.act) return;
    gKeys.act = false;
    clockOut();
    if (gEnv.live) {
      worked = shift;
      return paid(pay, fmt("$%s. The next one is in %d minutes.", commas(pay).c_str(), REST / 60));
    }
    places.dip([this, pay, shift] {
      worked = shift;
      if (!gEnv.live) gEnv.pass(HOURS * 60);
      paid(pay, "$" + commas(pay) + ". It is " + Env::clock(gEnv.hour) + ".");
    });
  }
  static void paid(long pay, const std::string &line) {
    places.pay(pay);
    stamps.earn(Stamps::SHIFT);
    karma.add(2, "Honest work");
    gDash.say("SHIFT DONE", line, 0x7af08a, 3);
  }
};
static Work work;
