// ---- watching over the shoulder of whoever tries the game, for whoever works on it ----
// GRIDLOCK_WATCH=DIR: one line a second in DIR/log.jsonl with the place, the camera and what is around, a small picture of it as DIR/pNNN.jpg (the last ten
// minutes, they go round), and when the colour of the whole picture jumps, the pictures just before and after as DIR/fNN_KK.jpg.
// Nothing is sent anywhere, and without that word nothing is done. tools/watch.py reads it.
struct DevWatch {
  static constexpr int W = 960, KEEP = 600, FLASHES = 60, AROUND = 6, BUFS = 4, BACK = 24;
  std::string dir;
  FILE *f = nullptr;
  GLuint fbo = 0, tex = 0, pbo[BUFS] = {};
  int h = 0, n = 0, shot = 0, flash = 0, after = 0;
  double said = -9, jumped = -9;
  struct Small {
    std::vector<uint8_t> px;  // four bytes a point, from below
    vec3 mean;
    double t = 0;
  };
  Small back[BACK];  // the last pictures, going round
  std::thread worker;
  std::mutex lock;
  std::condition_variable wake;
  std::deque<std::pair<std::string, std::vector<uint8_t>>> todo;
  bool over = false;

  DevWatch() {
    const char *p = getenv("GRIDLOCK_WATCH");
    if (!p || !*p) return;
    dir = p;
    f = fopen((dir + "/log.jsonl").c_str(), "a");
    if (!f) return;
    fprintf(f, "{\"kind\":\"start\",\"at\":\"%s\",\"build\":\"%s %.7s\"}\n", SlowLog::clock_().c_str(), GAME_VERSION, GAME_BUILD);
    worker = std::thread([this] {
      std::unique_lock<std::mutex> l(lock);
      while (true) {
        wake.wait(l, [&] { return over || !todo.empty(); });
        if (todo.empty()) return;
        auto job = std::move(todo.front());
        todo.pop_front();
        const int high = (int)(job.second.size() / 4 / W);
        l.unlock();
        std::vector<uint8_t> rgb((size_t)W * high * 3);
        for (int y = 0; y < high; y++)
          for (int x = 0; x < W; x++)
            for (int c = 0; c < 3; c++) rgb[((size_t)y * W + x) * 3 + c] = job.second[((size_t)(high - 1 - y) * W + x) * 4 + c];
        const std::string jpg = Jpeg::make(rgb.data(), W, high, 82);
        if (FILE *o = fopen((job.first + "~").c_str(), "wb")) {
          const bool ok = fwrite(jpg.data(), 1, jpg.size(), o) == jpg.size();
          if (fclose(o) == 0 && ok) rename((job.first + "~").c_str(), job.first.c_str());
        }
        l.lock();
      }
    });
  }
  ~DevWatch() {
    if (worker.joinable()) {
      { std::lock_guard<std::mutex> l(lock); over = true; }
      wake.notify_all();
      worker.join();
    }
    if (f) fclose(f);
  }
  void keep(const std::string &name, const Small &s) {
    if (s.px.empty()) return;
    std::lock_guard<std::mutex> l(lock);
    if (todo.size() < 40) todo.push_back({dir + "/" + name, s.px});
    wake.notify_all();
  }
  void line(const char *kind, const std::string &pic, const Small &s, const View &v) {
    std::string who, birds, glow, col;
    int k = 0;
    for (int i = 0; i < NPC_ALL && k < 12; i++) {
      auto &q = life.npc[i];
      if (!q.on || len(q.p - hero.p) > 14) continue;
      who += fmt("%s[%d,%.1f,%.1f,%.1f,%.0f,%d,%.1f,%.1f,%.1f,%.1f]", k++ ? "," : "", i, q.p.x, q.p.y, q.p.z, q.yaw * 180 / PI, (int)q.mode, q.sp, q.stuck, len(q.v), q.react);
    }
    k = 0;
    for (auto &q : life.bird)
      if (q.st > 0 && len(q.p - hero.p) < 40) birds += fmt("%s[%.1f,%.1f,%.1f,%.1f,%.1f]", k++ ? "," : "", q.p.x, q.p.y, q.p.z, len(q.v), q.t);
    k = 0;
    for (auto &q : R.lights)
      if (len(q.p - v.eye) < q.r + 2 && k < 10) glow += fmt("%s[%.1f,%.1f,%.1f,%.2f,%.2f,%.2f,%.1f]", k++ ? "," : "", q.p.x, q.p.y, q.p.z, q.c.x, q.c.y, q.c.z, q.r);
    k = 0;
    for (auto &q : beacons.list)
      if (len(q.p - v.eye) < 12) col += fmt("%s[%.1f,%.1f,%.1f,%.2f,%.2f,%.2f,%.1f]", k++ ? "," : "", q.p.x, q.p.y, q.p.z, q.col.x, q.col.y, q.col.z, q.r);
    fprintf(f,
            "{\"kind\":\"%s\",\"at\":\"%s\",\"t\":%.2f,\"pic\":\"%s\",\"mean\":[%.1f,%.1f,%.1f],\"mode\":%d,\"x\":%.2f,\"y\":%.2f,\"z\":%.2f,\"yaw\":%.0f,\"kmh\":%.0f,\"how\":%d,\"street\":\"%s\","
            "\"eye\":[%.2f,%.2f,%.2f],\"look\":[%.2f,%.2f,%.2f],\"day\":%d,\"hour\":%.2f,\"rain\":%.2f,\"snow\":%.2f,\"people\":[%s],\"birds\":[%s],\"lights\":[%s],\"beacons\":[%s]}\n",
            kind, SlowLog::clock_().c_str(), s.t, pic.c_str(), s.mean.x, s.mean.y, s.mean.z, (int)game.mode, hero.p.x, hero.p.y, hero.p.z, hero.yaw * 180 / PI, len(hero.v) * 3.6f, (int)hero.mode,
            SlowLog::word(gMap.nameAt(hero.p)).c_str(), v.eye.x, v.eye.y, v.eye.z, v.at.x, v.at.y, v.at.z, gEnv.day, gEnv.hour, gEnv.rain, gEnv.snow, who.c_str(), birds.c_str(), glow.c_str(), col.c_str());
    fflush(f);
  }
  static vec3 share(vec3 c) { return c / std::max(1.f, c.x + c.y + c.z); }  // the colour without its brightness
  // The picture is done and not yet shown.
  void picture(int pw, int ph) {
    if (!f || pw < 16 || ph < 16) return;
    const int high = std::max(8, std::min(1280, W * ph / pw));
    if (!fbo || high != h) {
      if (!fbo) glGenFramebuffers(1, &fbo), glGenTextures(1, &tex), glGenBuffers(BUFS, pbo);
      h = high, n = 0;
      glActiveTexture(GL_TEXTURE0), glBindTexture(GL_TEXTURE_2D, tex);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
      glBindFramebuffer(GL_FRAMEBUFFER, fbo);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
      for (GLuint b : pbo) glBindBuffer(GL_PIXEL_PACK_BUFFER, b), glBufferData(GL_PIXEL_PACK_BUFFER, W * h * 4, nullptr, GL_STREAM_READ);
      for (auto &s : back) s = Small();
    }
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo);
    glDisable(GL_SCISSOR_TEST);
    glBlitFramebuffer(0, 0, pw, ph, 0, 0, W, h, GL_COLOR_BUFFER_BIT, GL_LINEAR);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo[n % BUFS]);
    glReadPixels(0, 0, W, h, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    n++;
    if (n >= BUFS) {  // the one of three pictures ago is there by now, so nobody waits
      Small &s = back[n % BACK];
      s.px.resize((size_t)W * h * 4);
      glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo[n % BUFS]);
      if (const void *m = glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, s.px.size(), GL_MAP_READ_BIT)) {
        memcpy(s.px.data(), m, s.px.size());
        glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
        look(s);
      } else s = Small();
    }
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
  }
  void look(Small &s) {
    long sum[3] = {};
    for (size_t i = 0; i < s.px.size(); i += 4 * 7)
      for (int c = 0; c < 3; c++) sum[c] += s.px[i + c];
    const float k = 7.f * 4 / s.px.size();
    s.mean = {sum[0] * k, sum[1] * k, sum[2] * k}, s.t = Net::real();
    const View &v = game.seen;
    const Small &was = back[(n + BACK - 8) % BACK];
    const vec3 d = share(s.mean) - share(was.mean);
    if (after > 0 && --after % 2 == 0) keep(fmt("f%02d_%02d.jpg", flash, 2 * AROUND - after / 2), s);
    if (game.mode == Game::PLAY && !was.px.empty() && s.t - was.t < .4 && len(d) > .035f && s.t - jumped > 2) {
      jumped = s.t, flash = (flash + 1) % FLASHES, after = 2 * AROUND;
      for (int i = 0; i < AROUND; i++) keep(fmt("f%02d_%02d.jpg", flash, i), back[(n + BACK - (AROUND - 1 - i) * 2) % BACK]);
      line("jump", fmt("f%02d", flash), s, v);
    }
    if (s.t - said >= 1) {
      said = s.t, shot = (shot + 1) % KEEP;
      const std::string name = fmt("p%03d.jpg", shot);
      keep(name, s), line("second", name, s, v);
    }
  }
};
static DevWatch devWatch;
