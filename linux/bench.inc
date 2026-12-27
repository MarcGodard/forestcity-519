#ifdef __linux__
extern "C" void (*eglGetProcAddress(const char *))();
#endif
// The word "bench" of play.inc: measures as the window runs, in real time and as fast as it goes, one finished picture ahead of the card. Sharpness stays at 1,
// or the game would hide the trouble by drawing fewer points. Results: one JSON line for each take, read by tools/tour.py.
struct Bench {
  struct Flight {
    GLsync done;
    std::vector<std::pair<const char *, GLuint>> stamps;
    int of;
  };
  struct Hitch {
    float t, ms, cpu, before;
    int of;
    std::vector<std::pair<float, const char *>> part;
  };
  std::deque<Flight> sky;
  std::vector<float> all, cpu, wait, card;
  std::vector<Hitch> hitch;
  std::thread ear;
  std::atomic<bool> deaf{false};
  double t = 0, last = 0, sound = 0, heard = 0, loud = 0;
  long calls = 0, runs = 0, sent = 0;
  double tris = 0;
  float dt = 1 / 60.f, beat = 0;  // beat: at most so many pictures a second, as on a screen. The card then runs slower to save power, and each takes longer
  vec3 from{}, to{};
  int crisp = 0;  // the option "Picture": 0 smooth, 1 sharp, 2 fast
  bool own = false;  // the sharpness follows the card and the beat what can be kept up, as in the window on a screen of so many beats
  Pacer pc;
  double sharp = 0;
  int each1 = 0, turns = 0, poor = 0;  // poor: pictures with R.lite
  float was = 1;
  void start(int w, int h) {
    static bool warm = false;
    if (!warm) game.warm(0, w, h, std::min(1.f, sqrtf(4.2e6f / ((float)w * h)))), warm = true;  // as before the first picture of the window
    R.sharpness(1), R.lite = false, R.least = 1, R.budget = 1e6f, R.calm = 0;
    if (own) pc = Pacer(), pc.screen(beat), pc.tell(crisp != 1, crisp == 2);  // the stop before must not decide how this one begins
    R.spent.clear();
    R.bodyCalls = 0;
    R.skin.meshes = R.skin.poses = R.skin.oldBytes = R.skin.bodies = R.skin.native = 0;
    for (double &q : R.tris) q = 0;
    for (auto &p : Cost::part) p.now = p.sum = p.worst = 0;
    ear = std::thread([this] {  // nobody listens, but it takes its share of the processor
      float l[441], r[441];
      const double t0 = now();
      for (long k = 0; !deaf; k++) {
        while (!deaf && now() - t0 < k * .01) usleep(500);
        const double a = now();
        snd.render(l, r, 441);
        const double d = now() - a;
        sound += d, heard += .01, loud = std::max(loud, d);
      }
    });
    last = now();
  }
  void land(size_t left) {
    while (sky.size() > left) {
      auto &f = sky.front();
      glClientWaitSync(f.done, GL_SYNC_FLUSH_COMMANDS_BIT, 2000000000);
      glDeleteSync(f.done);
      const double ms = R.spend(f.stamps);
      if (f.of >= 0) card[f.of] = (float)ms;
      sky.pop_front();
    }
  }
  void before(bool on) {  // the game's part begins
    Cost::on = R.prof = on;
    Cost::calls = Cost::runs = Cost::sent = 0, Cost::tris = 0;
    for (auto &p : Cost::part) p.now = 0;
  }
  void picture(const View &v, int w, int h) {
    const bool on = Cost::on;
    game.mix();
    game.draw(v, dt, 0, w, h, std::min(1.f, sqrtf(4.2e6f / ((float)w * h))) * R.scale);
    Flight f;
    {
      LAP("card: flush");
      f.done = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
      glFlush();
    }
    const double a = now();
    f.stamps.swap(R.stamps), f.of = on ? (int)all.size() : -1;
    if (on) card.push_back(0);
    sky.push_back(std::move(f));
    Cost::on = R.prof = false;
    land(1);
    const double met = now();  // the window waits for the card in its swap, which is no work: Pacer is told the time until then
    if (own) pc.cost((float)(a - last) * 1000, R.gpuMs), pc.tell(crisp != 1, crisp == 2);
    while (beat > 0 && now() < last + (own ? pc.each : 1) / beat) usleep(100);
    const double b = now();
    const float ms = (float)(b - last) * 1000;
    if (on) {
      if (all.empty()) from = hero.p;
      to = hero.p;
      sharp += R.scale, poor += R.lite, each1 += pc.each == 1, turns += R.scale != was, was = R.scale;
      all.push_back(ms), cpu.push_back((float)(a - last) * 1000), wait.push_back((float)(met - a) * 1000);
      calls += Cost::calls, runs += Cost::runs, sent += Cost::sent, tris += Cost::tris;
      for (auto &p : Cost::part) p.sum += p.now, p.worst = std::max(p.worst, p.now);
      if (ms > 25) {
        Hitch q{(float)t, ms, cpu.back(), all.size() > 1 ? all[all.size() - 2] : 0, (int)all.size() - 1, {}};
        for (auto &p : Cost::part)
          if (p.now > .3) q.part.push_back({(float)p.now, p.name});
        std::sort(q.part.rbegin(), q.part.rend());
        if (q.part.size() > 5) q.part.resize(5);
        hitch.push_back(q);
      }
      speed.slow.picture(b, ms, cpu.back(), card.size() > 1 ? card[card.size() - 2] : 0, all.size() > 1, w, h, beat);
    }
    last = b, dt = std::min(.05f, ms / 1000), t += dt;
  }
  static float at(std::vector<float> v, float k) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[std::min(v.size() - 1, (size_t)(v.size() * k))];
  }
  static float mean(const std::vector<float> &v) {
    double s = 0;
    for (float q : v) s += q;
    return v.empty() ? 0 : (float)(s / v.size());
  }
  void stop(const std::string &name, int w, int h) {
    land(0);
    deaf = true;
    if (ear.joinable()) ear.join();
    const double n = std::max<size_t>(1, all.size());
    int byCard = 0, over = 0;
    for (size_t i = 0; i < all.size(); i++) byCard += card[i] > cpu[i], over += all[i] > 11.1f;
    std::string o = fmt("bench {\"name\":\"%s\",\"w\":%d,\"h\":%d,\"off\":%u,\"beat\":%.0f,\"hour\":%.2f,\"n\":%zu,\"from\":[%.0f,%.0f,%.0f],\"to\":[%.0f,%.0f,%.0f],", name.c_str(), w, h, Cost::off, beat, gEnv.hour, all.size(), from.x, from.y, from.z, to.x, to.y, to.z);
    const auto four = [&](const char *k, const std::vector<float> &v) {
      o += fmt("\"%s\":[%.2f,%.2f,%.2f,%.2f,%.2f],", k, at(v, .5f), at(v, .95f), at(v, .99f), at(v, 1), mean(v));
    };
    four("all", all), four("cpu", cpu), four("card", card), four("wait", wait);
    GLint total = 0, left = 0;
    glGetIntegerv(0x9048, &total), glGetIntegerv(0x9049, &left);  // GL_NVX_gpu_memory_info
    while (glGetError()) {}
    int live = 0, seen = 0, people = 0, driven = 0;
    for (auto &q : W.tile) live += q->state == Tile::LIVE, seen += q->far.n > 0;
    for (auto &q : life.npc) people += q.on;
    for (auto &q : cars.v) driven += q.on;
    o += fmt("\"over\":%.3f,\"bycard\":%.3f,\"calls\":%.0f,\"runs\":%.0f,\"ktris\":%.0f,\"sent\":%.0f,\"meshMB\":%.0f,\"usedMB\":%d,\"near\":%d,\"far\":%d,\"people\":%d,\"cars\":%d,\"sound\":[%.2f,%.2f],", over / n, byCard / n, calls / n, runs / n, tris / n / 1e3,
             sent / n / 1024, Cost::held / 1048576., (total - left) / 1024, live, seen, people, driven, sound / std::max(.01, heard) * 100, loud * 1000);
    if (own) o += fmt("\"sharp\":%.2f,\"everybeat\":%.2f,\"resized\":%d,\"lite\":%.2f,", sharp / n, each1 / n, turns, poor / n);
    size_t resident = 0;
    for (auto &m : R.skin.resident) resident += m->bytes;
    o += fmt("\"bodyCalls\":%.2f,\"skin\":{\"draws\":%.2f,\"rocket\":%.2f,\"poseBytes\":%.0f,\"newMeshBytes\":%.0f,\"replacedBytes\":%.0f,\"residentBytes\":%zu,\"outputBytes\":%zu},\"parts\":{",
             R.bodyCalls / n, R.skin.bodies / n, R.skin.native / n, R.skin.poses / n, R.skin.meshes / n, R.skin.oldBytes / n, resident, R.skin.capacity);
    std::vector<Cost::Part> p = Cost::part;
    std::sort(p.begin(), p.end(), [](const Cost::Part &a, const Cost::Part &b) { return a.sum > b.sum; });
    bool first = true;
    for (auto &q : p)
      if (q.sum / n > .004 || q.worst > 1) o += fmt("%s\"%s\":[%.3f,%.2f]", first ? "" : ",", q.name, q.sum / n, q.worst), first = false;
    o += "},\"passes\":{", first = true;
    for (auto &q : R.spent) o += fmt("%s\"%s\":%.3f", first ? "" : ",", q.first.c_str(), q.second.first / n), first = false;
    static const char *F[FM_N] = {"solid", "ground", "walls", "rich", "leaves", "panes", "people"};
    o += "},\"main\":{", first = true;
    for (int k = 0; k < FM_N; k++) o += fmt("%s\"%s\":%.0f", first ? "" : ",", F[k], R.tris[k] / n / 1e3), first = false;
    o += "},\"hitches\":[", first = true;
    for (auto &q : hitch) {
      o += fmt("%s{\"t\":%.2f,\"ms\":%.1f,\"cpu\":%.1f,\"card\":%.1f,\"before\":%.1f,\"part\":[", first ? "" : ",", q.t, q.ms, q.cpu, card[q.of], q.before), first = false;
      for (size_t i = 0; i < q.part.size(); i++) o += fmt("%s[%.1f,\"%s\"]", i ? "," : "", q.part[i].first, q.part[i].second);
      o += "]}";
    }
    fprintf(stderr, "%s]}\n", o.c_str());
    R.spent.clear();
    for (double &q : R.tris) q = 0;
  }
  // Every texture there is, by size. The driver knows more than OpenGL 4.1 asks for; elsewhere it says nothing.
  static void textures() {
#ifdef __linux__
    const auto par = (void (*)(GLuint, GLenum, GLint *))eglGetProcAddress("glGetTextureParameteriv");
    const auto lev = (void (*)(GLuint, GLint, GLenum, GLint *))eglGetProcAddress("glGetTextureLevelParameteriv");
    if (!par || !lev) return;
    std::vector<std::pair<double, std::string>> o;
    double sum = 0;
    for (GLuint i = 1; i < 60000; i++) {
      if (!glIsTexture(i)) continue;
      double b = 0;
      GLint W0 = 0, H0 = 0, D0 = 0, bits = 0, sam = 0;
      for (int l = 0; l < 14; l++) {
        GLint q[4] = {}, k[7] = {}, s = 0;
        lev(i, l, GL_TEXTURE_WIDTH, q), lev(i, l, GL_TEXTURE_HEIGHT, q + 1), lev(i, l, GL_TEXTURE_DEPTH, q + 2), lev(i, l, 0x9106, &s);  // samples
        const GLenum e[7] = {GL_TEXTURE_RED_SIZE, GL_TEXTURE_GREEN_SIZE, GL_TEXTURE_BLUE_SIZE, GL_TEXTURE_ALPHA_SIZE, GL_TEXTURE_DEPTH_SIZE, 0x88F1, GL_TEXTURE_SHARED_SIZE};
        int n = 0;
        for (int a = 0; a < 7; a++) lev(i, l, e[a], k + a), n += k[a];
        if (q[0] <= 0) break;
        if (!l) W0 = q[0], H0 = q[1], D0 = q[2], bits = n, sam = s;
        b += (double)q[0] * std::max(1, q[1]) * std::max(1, q[2]) * n / 8 * std::max(1, s);
      }
      while (glGetError()) {}
      sum += b;
      if (b > 1e6) o.push_back({b / 1048576, fmt("%d x %d x %d, %d bits, %d samples", W0, H0, D0, bits, sam)});
    }
    std::sort(o.rbegin(), o.rend());
    fprintf(stderr, "textures %.0f MB, meshes %.0f MB\n", sum / 1048576, Cost::held / 1048576.);
    for (auto &q : o) fprintf(stderr, "  %6.1f MB  %s\n", q.first, q.second.c_str());
#endif
  }
};
