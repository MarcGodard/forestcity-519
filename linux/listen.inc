// The word "listen" of play.inc: 3-63:listen=name,parts writes what is heard in that span as $GRIDLOCK_SAVES/name.wav. What the ear was told is kept picture by
// picture and played again after the take, so with parts > 0 the same minute comes once more for each part of the sound alone (Mixer::Part: name.1.wav, name.2.wav ...).
// tools/sound_check.py reads them: level in dBA, spectrum, clipping, clicks, repeats.
struct Listen {
  struct Frame {
    Scene s;
    std::vector<Audio::Ev> ev;
    int n, moving;
    bool again;  // a replay is on
  };
  std::vector<Frame> tape;
  std::string name;
  int parts = 0;
  double told = 0;  // seconds the ear needed on the main thread
  // Real lines in real time, without a picture: the other car's set for 14 s, then he turns to that station, then nobody is near.
  static void lines(int st) {
    snd.radio.r[0].start(0), snd.radio.r[1].start(0);
    const auto hear = [&](Radio &q, float secs, const char *what) {
      float l[441], r[441];
      double sum = 0, first = -1;
      int gaps = 0, k = 0;
      const double t0 = now();
      for (; k < secs * 100; k++) {
        const bool was = q.dry;
        q.read(l, r, 441, 1);
        if (first < 0 && !q.dry) first = now() - t0;
        gaps += !was && q.dry;
        for (int i = 0; i < 441; i++) sum += l[i] * l[i];
        while (now() - t0 < (k + 1) * .01) usleep(500);
      }
      fprintf(stderr, "lines: %s: plays after %.2f s, %d gaps, %.1f dB, ffmpeg %d and %d, song \"%s\"\n", what, first, gaps, 10 * log10(sum / (k * 441) + 1e-9), snd.radio.r[0].air.pid, snd.radio.r[1].air.pid, q.air.title().c_str());
    };
    snd.station = ST_OFF;
    snd.theirsTo(st);
    hear(snd.radio.theirs(), 14, "the other car");
    snd.heardSt = st, snd.heardT = gTime, snd.heardSong = snd.radio.theirs().air.title();
    snd.tune(st);
    hear(*snd.radio.operator->(), 6, "he turns to it");
    fprintf(stderr, "lines: %s, hint \"%s\"\n", snd.stationName().c_str(), snd.heardSt < 0 ? "that was it" : "none");
    snd.theirsTo(st);
    usleep(300000);
    fprintf(stderr, "lines: a car with the same station: ffmpeg %d and %d\n", snd.radio.r[0].air.pid, snd.radio.r[1].air.pid);
    snd.tune(ST_OFF), snd.theirsTo(0);
    usleep(500000);
    fprintf(stderr, "lines: all off: ffmpeg %d and %d\n", snd.radio.r[0].air.pid, snd.radio.r[1].air.pid);
    for (Radio &q : snd.radio.r) q.stop(), q.quit = false, q.live = false;
  }
  static void voice(int k, float x) {
    if (k == 7) lines(ST_LIVE + (int)x);
    if (k == 8) snd.radio.r[0].start(0), snd.radio.r[1].start(0);
    if (k == 9) snd.music = x > 0;
    if (k == 10) snd.station = (int)x;  // 7: the game's own tape
    if (k == 0) ears.mowG = x, ears.mowT = 1e3f, ears.mowS = .3f;
    if (k == 1) ears.ring((int)x);
    if (k == 2) gCurrent = x;
    if (k == 3) Ears::loudShare = x;
    if (k == 4) {  // he turns to what he heard go by
      const int st = snd.heardSt, was = snd.radio.at;
      if (st > 0) snd.tune(st);
      fprintf(stderr, "voice: heard %d, now on %s, %s\n", st, snd.stationName().c_str(), snd.radio.at != was ? "on the line of that car" : "on a line of his own");
    }
    if (k >= 100 && k < 100 + RUN_N) snd.run(k - 100, hero.p + yawDir(hero.yaw) * 8.f + vec3{0, 1, 0}, x);
    if (k >= 200 && k < 200 + SX_N) snd.at(k - 200, hero.p + yawDir(hero.yaw) * 8.f + vec3{0, 1, 0}, x);
  }
  static void aside(float m, int kind) {
    if (kind == 3) {
      for (float r = 0; r < 900; r += 2)
        for (float a = 0; a < TAU; a += std::min(.7f, 3 / std::max(1.f, r))) {
          const vec2 q{hero.p.x + cosf(a) * r, hero.p.z + sinf(a) * r};
          float wet = 1e9f, yaw = 0;
          for (float d = 0; d < m + 2; d += 1)
            for (int i = 0; i < 16; i++)
              if (d < wet && gTown.at(q.x + cosf(i * TAU / 16) * d, q.y + sinf(i * TAU / 16) * d) == TC_WATER) wet = d, yaw = i * TAU / 16;
          if (fabsf(wet - m) > 1 || ::W.ray({q.x, gTown.lift(q.x, q.y) + 1.2f, q.y}, {0, 1, 0}, 30) < 29) continue;
          player.toFoot(onLand({q.x, gTown.lift(q.x, q.y) + 1, q.y}), yaw), mcam.yaw = cam.yaw = yaw;
          return void(fprintf(stderr, "aside: %.0f m from water at %.1f %.1f\n", wet, q.x, q.y));
        }
      return void(fprintf(stderr, "aside: no water\n"));
    }
    for (float r = 0; r < 400; r += 1.5f)
      for (float a = 0; a < TAU; a += std::min(.7f, 2 / std::max(1.f, r))) {
        const vec2 q{hero.p.x + cosf(a) * r, hero.p.z + sinf(a) * r};
        float best = 1e9f, yaw = 0;
        bool fits = true;
        for (int j = -1; j <= 1; j++)
          for (int i = -1; i <= 1; i++)
            for (int id : gTown.roadsIn[(size_t)gTown.iz(q.y + j * 60) * gTown.nx + gTown.ix(q.x + i * 60)]) {
              const TownRoad &w = gTown.road[id];
              const float d = Kit::offRoad(w, q) - w.hw;
              if (d < std::min(m, 2.f) - .3f || (kind && d < m - 1)) fits = false;
              if ((!kind || (kind == 1 ? w.rank == 0 : w.rank == 2)) && d < best) {
                best = d;
                const vec3 mid = w.p[w.p.size() / 2];
                yaw = atan2f(mid.z - q.y, mid.x - q.x);
              }
            }
        if (!fits || fabsf(best - m) > .8f) continue;
        const float y = gTown.lift(q.x, q.y);
        if (::W.ray({q.x, y + 1.2f, q.y}, {0, 1, 0}, 30) < 29) continue;
        player.toFoot(onLand({q.x, y + 1, q.y}), yaw);
        mcam.yaw = cam.yaw = yaw;
        return void(fprintf(stderr, "aside: %.1f m off the road at %.1f %.1f\n", best, q.x, q.y));
      }
    fprintf(stderr, "aside: no such place\n");
  }
  static void tell(const char *when) {  // how loud each wave is by itself, once
    static bool done = false;
    if (done) return;
    done = true;
    fprintf(stderr, "loud (%s):", when);
    for (int k = 0; k < SX_N; k++) fprintf(stderr, " %d %.3f", k, snd.loud[k]);
    fprintf(stderr, "\nmotors idle, half, full:");
    for (int k = 0; k < VK_N; k++) fprintf(stderr, " %d %.3f %.3f %.3f", k, snd.motorLoud[k][0][0], snd.motorLoud[k][1][1], snd.motorLoud[k][3][2]);
    fprintf(stderr, "\n");
  }
  double tell_ = 0;
  void hear(float dt) {
    if (snd.radio.r[1].live) {  // real lines, with the word real: somebody has to listen, or they are closed
      float l[2048], r[2048];
      snd.radio.theirs().read(l, r, std::min(2048, (int)(Audio::SR * dt + .5f)), 1);
      if (now() - tell_ > 5) {
        tell_ = now();
        const Radio &q = snd.radio.theirs();
        fprintf(stderr, "listen: %.0f s, that car has station %d, %s, ffmpeg %d, started %d times, lost %d, reach %d\n", gTime, q.want & 255, q.dry ? "silent" : "plays", q.air.pid, (int)Receiver::opened, (int)q.air.lost, (int)q.air.reach);
      }
    }
    const double a = now();
    game.mix();
    told += now() - a;
    Frame f;
    f.moving = 0, f.again = game.mode == Game::REPLAY && replay.on;
    for (auto &t : ears.tr) f.moving += t.seen && t.sp > 1 && t.d < 140;
    f.s = ears.last, f.n = (int)(Audio::SR * dt + .5f);
    uint32_t t = snd.tail.load(), h = snd.head.load();
    for (; t != h; t++) f.ev.push_back(snd.ring[t % Audio::QN]);
    snd.tail.store(t);
    tape.push_back(std::move(f));
  }
  void play(int only, const std::string &to, bool say) {
    std::vector<float> l(4096), r(4096);
    tell(to.c_str());
    std::vector<int16_t> out;
    double took = 0, worst = 0;
    long k = 0;
    float top = 0;
    long odd = 0;  // samples that are no number
    snd.only = only;
    const auto go = [&](const Frame &f, bool keep) {
      for (auto &e : f.ev) snd.push(e);
      if ((snd.radio.theirs().want & 255) != f.s.loudCar.st) snd.theirsTo(f.s.loudCar.st);
      snd.post.put() = f.s, snd.post.send();
      const double a = now();
      snd.render(l.data(), r.data(), f.n);
      const double d = now() - a;
      if (!keep) return;
      took += d, worst = std::max(worst, d / f.n * Audio::SR), k += f.n;
      for (int i = 0; i < f.n; i++)
        for (float x : {l[i], r[i]}) odd += !std::isfinite(x), top = std::max(top, fabsf(x)), out.push_back((int16_t)(clampf(x, -1, 1) * 32767));
    };
    Frame hush = tape[0];
    hush.ev.clear();
    for (int i = 0; i < 300; i++) go(hush, false);  // what sounded before dies away, what goes on is there
    for (auto &f : tape) go(f, true);
    snd.only = ~0;
    if (FILE *o = fopen(to.c_str(), "wb")) {
      const uint32_t by = (uint32_t)out.size() * 2, h[11] = {0x46464952, by + 36, 0x45564157, 0x20746d66, 16, 0x20001, (uint32_t)44100, (uint32_t)44100 * 4, 0x100004, 0x61746164, by};
      fwrite(h, 4, 11, o), fwrite(out.data(), 2, out.size(), o), fclose(o);
    }
    if (odd) fprintf(stderr, "listen %s: %ld samples are NO NUMBER\n", name.c_str(), odd);
    if (say)
      fprintf(stderr, "listen %s: %.1f s, peak %.2f, mixer %.2f%% of a core (worst picture %.1f%%), ear %.3f ms a picture\n", name.c_str(), k / Audio::SR, top, took / (k / Audio::SR) * 100, worst * 100, told / tape.size() * 1000);
  }
  void done() {
    if (tape.empty()) return;
    for (Radio &q : snd.radio.r)
      if (q.live) q.stop(), q.quit = false, q.live = false;
    play(~0, saves.dir + "/" + name + ".wav", true);
    for (int k = 0; k < parts; k++) play(1 << k, saves.dir + "/" + name + fmt(".%d.wav", k + 1), false);
    float cars = 0, folk = 0, hum = 0, seen = 0, room = 0, shut = 0, snow = 0, loud = 0, top = 0, near_ = 0, open = 0;
    std::map<int, int> on;
    std::map<int, int> count;
    int again = 0, wrong = 0;
    for (auto &f : tape) {
      for (int i = 1; i < Audio::RIDES; i++) cars += f.s.ride[i].gain > .002f && f.s.ride[i].speed > 1;
      folk += f.s.crowd, hum += f.s.hum, seen += f.moving, room += f.s.room, shut += f.s.inside, snow += f.s.snow, loud += f.s.loudCar.gain > .001f, top = std::max(top, f.s.loudCar.gain), near_ += f.s.loudCar.gain > .3f, open += f.s.loudCar.open, on[f.s.loudCar.st]++;
      for (auto &e : f.ev) count[e.sfx]++;
      again += f.again, wrong += f.again && (f.s.loudCar.st || f.s.loudCar.gain > 0);
    }
    fprintf(stderr, "listen %s: %.1f cars heard one by one, %.1f move within 140 m, bed %.1f dBA, crowd %.3f, room %.2f, inside %.2f, snow %.2f, sounds:", name.c_str(), cars / tape.size(), seen / tape.size(), hum / tape.size(), folk / tape.size(), room / tape.size(), shut / tape.size(), snow / tape.size());
    for (auto &c : count) fprintf(stderr, " %d x%d", c.first, c.second);
    fprintf(stderr, "\n");
    if (again) fprintf(stderr, "listen %s: replay for %.1f s, somebody's radio in it for %.1f s\n", name.c_str(), again / 60.f, wrong / 60.f);
    if (loud > 0) {
      fprintf(stderr, "listen %s: somebody's radio %.0f%% of the time, gain at most %.2f, over .3 %.1f s, window %.2f, stations", name.c_str(), loud * 100 / tape.size(), top, near_ / 60, open / tape.size());
      for (auto &q : on) fprintf(stderr, " %d: %.1f s", q.first, q.second / 60.f);
      fprintf(stderr, "\n");
    }
    *this = Listen();
  }
};
