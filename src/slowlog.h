// ---- a log of slow pictures, for whoever works on the game ----
// GRIDLOCK_SLOWLOG=FILE: every picture that stumbles and every two seconds that run slowly get a line in FILE, with the place and what it was busy with.
// tools/slow.py reads it. Nothing is sent anywhere, and without that word nothing is measured.
struct SlowLog {
  static constexpr double SPAN = 2, FAIR = 1000 / 55.;  // slower than 55 a second over a span: a slow stretch
  FILE *f = nullptr;
  std::string busy;  // the parts of the slowest picture of this span
  int set = 0;       // the option "Picture", see Front::sharp
  double soft = 0;   // sharpness, summed over the minute
  double secs = 0, minute = 0, cpu = 0, card = 0, sharp = 0, usual = 0, worst = 0, last = -9;
  int n = 0;
  std::vector<float> all;
  SlowLog() {
    const char *p = getenv("GRIDLOCK_SLOWLOG");
    if (!p || !(f = fopen(p, "a"))) return;
    fprintf(f, "{\"kind\":\"start\",\"at\":\"%s\",\"build\":\"%s %.7s\"}\n", clock_().c_str(), GAME_VERSION, GAME_BUILD);
    fflush(f);
    Cost::on = true;
  }
  static std::string clock_() {
    char b[32];
    const time_t t = time(nullptr);
    strftime(b, sizeof b, "%Y-%m-%d %H:%M:%S", localtime(&t));
    return b;
  }
  static std::string word(std::string s) {
    for (char &c : s)
      if (c == '"' || c == '\\' || (uint8_t)c < 32) c = ' ';
    return s;
  }
  static std::string parts() {
    std::vector<std::pair<double, const char *>> v;
    for (auto &p : Cost::part)
      if (p.now > .5) v.push_back({p.now, p.name});
    std::sort(v.rbegin(), v.rend());
    std::string s;
    for (size_t i = 0; i < v.size() && i < 4; i++) s += fmt("%s[\"%s\",%.1f]", i ? "," : "", word(v[i].second).c_str(), v[i].first);
    return s;
  }
  static double load() {  // how busy the whole computer is: others may be the reason
#ifdef __linux__
    double q[1] = {0};
    if (getloadavg(q, 1) == 1) return q[0];
#endif
    return -1;
  }
  void line(const char *kind, double ms, double cpu_, double card_, const std::string &parts_, int w, int h, double hz) {
    int people = 0, driven = 0;
    for (auto &q : life.npc) people += q.on && len(q.p - hero.p) < 60;
    for (auto &q : cars.v) driven += q.on && len(q.p - hero.p) < 150;
    GLint left = 0;
    glGetIntegerv(0x9049, &left);  // GL_NVX_gpu_memory_info, KB
    while (glGetError()) {}
    fprintf(f,
            "{\"kind\":\"%s\",\"at\":\"%s\",\"ms\":%.1f,\"usual\":%.1f,\"cpu\":%.1f,\"card\":%.1f,\"x\":%.0f,\"y\":%.0f,\"z\":%.0f,\"yaw\":%.0f,\"street\":\"%s\",\"area\":\"%s\",\"how\":\"%s\",\"kmh\":%.0f,"
            "\"people\":%d,\"cars\":%d,\"hour\":%.1f,\"rain\":%.2f,\"snow\":%.2f,\"sharp\":%.2f,\"w\":%d,\"h\":%d,\"hz\":%.0f,\"freeMB\":%d,\"load\":%.1f,\"parts\":[%s]}\n",
            kind, clock_().c_str(), ms, usual, cpu_, card_, hero.p.x, hero.p.y, hero.p.z, hero.yaw * 180 / PI, word(gMap.nameAt(hero.p)).c_str(), word(districtName(districtAt(hero.p))).c_str(),
            sim.seat ? "driver's seat" : hero.mode == PM_CAR ? "vehicle" : hero.mode == PM_BOARD ? "skateboard" : "on foot", len(hero.v) * 3.6f, people, driven, gEnv.hour, gEnv.rain, gEnv.snow, R.scale, w, h, hz,
            left / 1024, load(), parts_.c_str());
    fflush(f);  // to the system's memory, not the disk: takes no time
  }
  // One was shown, d ms after the one before. on: he plays
  void picture(double t, double d, double cpu_, double card_, bool on, int w, int h, double hz) {
    if (!f) return;
    if (on) {
      usual += (d - usual) * (usual > 0 ? .02 : 1);
      if (d > 40 && d > 2 * usual && t - last > .3) last = t, line("stumble", d, cpu_, card_, parts(), w, h, hz);
      if (d > worst) worst = d, busy = parts();
      secs += d / 1000, minute += d / 1000, cpu += cpu_, card += card_, soft += R.scale, n++;
      all.push_back((float)d);
      if (secs >= SPAN) {
        if (secs * 1000 / n > FAIR) line("slow", secs * 1000 / n, cpu / n, card / n, busy, w, h, hz);
        secs = cpu = card = worst = 0, n = 0;
      }
      if (minute >= 60) {
        std::sort(all.begin(), all.end());
        fprintf(f, "{\"kind\":\"minute\",\"at\":\"%s\",\"median\":%.1f,\"slow5\":%.1f,\"n\":%zu,\"set\":%d,\"sharp\":%.2f}\n", clock_().c_str(), all[all.size() / 2], all[all.size() * 95 / 100], all.size(), set, soft / all.size());
        fflush(f);
        all.clear(), minute = soft = 0;
      }
    } else
      secs = cpu = card = worst = 0, n = 0;
    for (auto &p : Cost::part) p.now = 0;
  }
};
