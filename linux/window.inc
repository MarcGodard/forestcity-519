#include <array>
#include <map>
// Included by gridlock.cpp in place of its Cocoa window. Same rules as Window there; platform calls in screen.cpp.
static double now() { return platNow(); }

#include "play.inc"

struct Window {
  Held held;
  Pacer pace;
  bool quit = false, ready = false, fresh = true, grabbed = false, menus = true;
  int pw = 1, ph = 1;
  float scale = 1;
  double hidden = 0, touched = 0;
  void grab(bool on) {
    if (on == grabbed) return;
    grabbed = on;
    platGrab(on);
  }
  bool inside(float x, float y, float edge) const { return x >= edge && y >= 0 && x < pw - edge && y < ph - edge; }
  void away() {
    held.none(game.in);
    account.let();
    front.press = false;
    grab(false);
    if (ready && game.mode == Game::PLAY) {
      game.mode = Game::PAUSE;
      front.openPause();
    }
  }
  void leave() {
    report.leave(false);
    platStill();
    visor.leave();
    saves.quit();  // first: the line may be slow
    clips.leave();
    account.quit();
    net.bye();
    grab(false);
    platClose();
    snd.stop();
    W.shut();
    report.bye(!front.renew && !front.travel);  // last: nobody waits for it at the screen
  }
  static void labels() {
    for (int i = 0; i < 26; i++) {
      const char c = platLabel(i);
      ink.label[i] = c ? c : (char)('A' + i);
    }
  }
  void pump() {
    PlatEvent e;
    while (platType(account.wants()), platNext(e)) event(e);
  }
  void event(const PlatEvent &e) {
    touched = now();
    if (e.type == PE_CLOSE) quit = true;
    if (e.type == PE_PLACE) fresh = true;
    if (e.type == PE_FULL) platFull();
    if (!ready) return;
    Input &in = game.in;
    if (e.type == PE_AWAY) away();
    if (e.type == PE_PASTE) account.paste(platPasted), wipe(platPasted);
    if (e.type == PE_KEY && e.down && e.text[0] == 0x16 && account.wants()) return platPaste();
    if (e.type == PE_KEY && account.key(e.code, e.down, e.text)) return;
    if (e.type == PE_KEY && net.key(e.code, e.down, platLabel)) return;
    if (e.type == PE_KEY) held.set(e.code, e.down, in);
    if (e.type == PE_BUTTON && !e.down) held.set(e.code == 1 ? SRC_LEFT : SRC_RIGHT, false, in);
    if (e.type == PE_LOOK && grabbed) {
      in.mx += e.x;
      in.my += e.y;
      pads.mouse(fabsf(e.x) + fabsf(e.y));
    }
    const bool button = e.type == PE_BUTTON, left = button && e.code == 1;
    if (game.mode == Game::TITLE || game.mode == Game::PAUSE) {
      if (e.type == PE_WHEEL) front.wheel += e.y;
      if (button || e.type == PE_MOVE) front.point(e.x / pw, e.y / ph);
      if (left && e.down) front.press = inside(e.x, e.y, 0);
      if (button && !left && e.down) front.right = inside(e.x, e.y, 0);
      if (left && !e.down) {
        front.click = front.press;
        front.press = false;
      }
      return;
    }
    if (e.type == PE_WHEEL && grabbed) in.wheel += e.y;
    if (!button || !e.down) return;
    if (!grabbed) {
      if (left && game.mode == Game::PLAY && inside(e.x, e.y, 0)) grab(true);
    } else
      held.set(left ? SRC_LEFT : SRC_RIGHT, true, in);
  }
  void place() {
    int w, h;
    platSize(w, h);
    if (!fresh && w == pw && h == ph) return;
    fresh = false;
    pw = std::max(1, w);
    ph = std::max(1, h);
    scale = std::min(1.f, sqrtf(4.2e6f / ((float)pw * ph)));  // by area: wide screens keep their sharpness. R.scale follows graphics chip from there
    pace.screen(platHz());
    front.whole = speed.full = platWhole();
  }
  bool beat = true, span = false;  // the picture is handed over on the beat of the screen; the whole screen means all of them
  void show() {
    if (const bool own = !visor.set.running() || visor.set.fake; own != beat) platBeat(beat = own);
    if (!beat) return platSwap();  // the headset has the beat
    double t = now();
    const double due = t + pace.wait(t);
    if (due > t) {
      glFlush();
      if (t = now(); t < due) usleep((useconds_t)((due - t) * 1e6));
      t = now();
    }
    platSwap();
    pace.shown(t, now());
  }
  void picture() {
    const bool vr = visor.begin(now());  // waits for the beat of a headset, if there is one
    const double t0 = now();
    const float dt = pace.step(t0);
    if (views.three != span) platSpan(span = views.three);
    if (front.turn) front.turn = false, platFull();
    place();
    if (held.pad(dt, platActive())) touched = t0;
    game.frame(dt, 0, pw, ph, scale * R.scale);
    if (vr) R.least = .55f, R.budget = visor.set.period * 830;  // the rest is for the program of the headset
    else if (visor.set.running()) visor.set.show(false, false, {}, quat(), {}, false);
    if (vr) return visor.set.show(false, false, {}, quat(), {}, false), show();  // ends the picture if the window had it after all
    if (!R.dozing) pace.cost((float)(now() - t0) * 1000, R.gpuMs), pace.tell(front.sharp != 1, front.sharp == 2);
    speed.picture(t0, (now() - t0) * 1000, R.gpuMs, game.mode == Game::PLAY && !R.dozing, pw, ph, pace.hz);
    devWatch.picture(pw, ph);
    show();
  }
  void loading(float k) {
    pump();
    place();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    front.loading(k, 0, pw, ph);
    platSwap();
    if (quit) {
      update.turned();
      leave();
      exit(0);
    }
  }
  static void shot(const char *name, int w, int h) {
    std::vector<uint8_t> px((size_t)w * h * 3);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    if (FILE *o = fopen(name, "wb")) {
      fprintf(o, "P6 %d %d 255\n", w, h);
      for (int r = h - 1; r >= 0; r--) fwrite(&px[(size_t)r * w * 3], 3, w, o);
      fclose(o);
    }
  }
  // GRIDLOCK_SHOTS=file: no window, no save. Each line is one picture: name w h hour x y z yaw pitch (degrees, yaw 0 looks along +x), or
  // "season k", "day 2027 1 20", "clean k" (see Take::clean), or name w h hour x metres z 0 top straight down, or name w h hour x y z yaw - for the camera behind the player standing there. "play ..." plays a script: see play.inc.
  void shots(const char *list) {
    int W0 = 1600, H0 = 900;
    const bool vr = getenv("GRIDLOCK_VR");  // in a window after all, for the program of a real headset or of Monado
    if (vr ? !platOpen("Forest City") : !platHidden(5120, 3840)) {
      fprintf(stderr, "no hidden OpenGL\n");
      exit(1);
    }
    const double t0 = now();
    const char *keep = getenv("GRIDLOCK_SAVES");  // a folder to try saving in; none: nothing is kept
    saves.open(keep ? keep : "");
    net.open(keep ? keep : "");
    rims.open(keep ? keep : "");
    views.open(keep ? keep : "");
    views.vr = vr;
    saves.told = true;  // no banner about it in the pictures
    weather.still = 1;
    if (report.able()) report.window();
    FILE *f = fopen(list, "r");
    Take::filmSigns(f);
    game.init();
    if (report.able()) report.arrived();
    fprintf(stderr, "ready after %.1f s\n", now() - t0);
    for (int i = 0; vr && i < 400 && !visor.begin(now()); i++) visor.set.show(false, false, {}, quat(), {}, false), platSwap(), usleep(30000);
    visor.set.show(false, false, {}, quat(), {}, false);
    front.leave();
    game.mode = Game::PLAY;
    Take::full();
    char line[4400], name[200], pit[40];
    while (f && fgets(line, sizeof line, f)) {
      if (Take::line(line)) continue;
      if (int k; sscanf(line, "season %d", &k) == 1) {  // from here on: 0 spring, 1 summer, 2 autumn, 3 winter
        gEnv.day = front.dayIn(k & 3), gEnv.season = Env::seasonOf(gEnv.day);
        continue;
      }
      if (int k; sscanf(line, "clean %d", &k) == 1) {
        Take::clean = k;
        continue;
      }
      if (int a, b, c; sscanf(line, "day %d %d %d", &a, &b, &c) == 3) {
        gEnv.day = Env::dayOf(a, b, c);
        continue;
      }
      float hr, x, y, z, yaw;
      if (sscanf(line, "%199s %d %d %f %f %f %f %f %39s", name, &W0, &H0, &hr, &x, &y, &z, &yaw, pit) != 9) continue;
      gEnv.hour = hr;
      if (!strcmp(pit, "cop")) {  // x: which of the parked police cars; y, z: how far off
        int n = (int)x;
        for (auto &q : traffic.spot)
          if (q.kind == VK_POLICE && n-- == 0) {
            const float d = z;
            x = q.p.x + cosf(q.yaw + 2.2f) * d, z = q.p.z + sinf(q.yaw + 2.2f) * d;
            yaw = atan2f(q.p.z - z, q.p.x - x) * 180 / PI;
            strcpy(pit, "-8");
            break;
          }
      }
      if (!strcmp(pit, "desk")) {  // x: which police station; y, z: up, and how far in through the door
        int n = (int)x;
        for (auto &q : gTown.poi)
          if (q.kind == 3 && n-- == 0)
            for (int b = gTown.iz(q.p.y - 70); b <= gTown.iz(q.p.y + 70); b++)
              for (int a = gTown.ix(q.p.x - 70); a <= gTown.ix(q.p.x + 70); a++)
                for (auto &h : gTown.get(a, b).house)
                  if (h.kind == TB_POLICE) {
                    const auto pl = Kit::precinct(h);
                    x = pl.door.x + pl.in.x * z, z = pl.door.y + pl.in.y * z;
                    yaw = atan2f(pl.in.y, pl.in.x) * 180 / PI;
                    strcpy(pit, "-4");
                    b = a = 1 << 20;
                    break;
                  }
      }
      const float high = y;
      if (gTown.on) y += gTown.lift(x, z);  // so far above the ground
      yaw *= PI / 180;
      const bool free = isdigit((unsigned char)pit[0]) || (pit[0] == '-' && pit[1]);  // else: "-" behind the player, "map" at yaw pixels a metre, "title"
      game.mode = Game::PLAY;
      front.title = false;
      player.toFoot({x, free ? gTown.on ? gTown.lift(x, z) : 0 : y, z}, yaw);
      mcam.yaw = yaw;
      platSize(pw, ph);
      if (!strcmp(pit, "seams")) {  // rides 100 m from pavements within 500 m: how often the ground drops or rises by a kerb, 5 cm a step
        ::W.stream(hero.p, {0, 0, 0}, true);
        Rng q(7);
        std::vector<std::array<float, 4>> bad;
        int rides = 0, steps = 0;
        for (int i = 0; i < 40000 && rides < 1500; i++) {
          const float a = x + q.r(-500, 500), b = z + q.r(-500, 500), h = q.r(0, 6.283f);
          if (gTown.at(a, b) != TC_WALK) continue;
          int n = 0;
          float was = CURB;
          for (int k = 0; k < 2000; k++) {
            const float g = Town::low(gTown.at(a + cosf(h) * k * .05f, b + sinf(h) * k * .05f)) ? 0 : CURB;
            n += g != was;
            was = g;
          }
          rides++;
          steps += n;
          bad.push_back({(float)n, a, b, h});
        }
        std::sort(bad.rbegin(), bad.rend());
        fprintf(stderr, "%d rides, %.1f kerbs each; worst:", rides, steps / std::max(1.f, (float)rides));
        for (size_t i = 0; i < 4 && i < bad.size(); i++) fprintf(stderr, "  %.0f at %.1f %.1f yaw %.1f", bad[i][0], bad[i][1], bad[i][2], bad[i][3] * 57.29578f);
        fprintf(stderr, "\n");
        continue;
      }
      if (!strcmp(pit, "radio")) {  // 9 s of the real station number x as a WAV file, in real time
        const int i = (int)x;
        if (i >= (int)liveStations().size()) continue;
        if (!snd.radio->live) snd.radio->start(0);
        snd.tune(ST_LIVE + i);
        std::vector<int16_t> out;
        float l[441], r[441];
        double sum = 0, first = -1;
        const double t0 = now();
        for (int k = 0; k < 900; k++) {
          snd.radio->read(l, r, 441, 1);
          if (first < 0 && !snd.radio->dry) first = now() - t0;
          for (int q = 0; q < 441; q++)
            for (float v : {l[q], r[q]}) sum += k > 450 ? v * v : 0, out.push_back((int16_t)(clampf(v, -1, 1) * 32767));
          while (now() - t0 < (k + 1) * .01) usleep(1000);
        }
        if (FILE *o = fopen(name, "wb")) fwrite(out.data(), 2, out.size(), o), fclose(o);
        fprintf(stderr, "radio %s: on the air after %.1f s, level %.1f dB, \"%s\"\n", snd.stationName().c_str(), first, 10 * log10(sum / (450 * 882) + 1e-9), snd.stationStyle().c_str());
        continue;
      }
      if (const bool roll = !strcmp(pit, "roll"); roll || !strcmp(pit, "hear")) {  // 20 s of sound from here as a WAV file, and what the ear was told
        ::W.stream(hero.p, {0, 0, 0}, true);
        std::vector<int16_t> out;
        std::vector<float> l((size_t)44100 / 60 + 1), r(l.size());
        double sum = 0, top = 0;
        long told = snd.notes;
        std::map<int, int> count;
        const int n = (int)(44100 / 60);
        for (int i = 0; i < 20 * 60; i++) {
          game.in = Input();
          if (roll && hero.mode == PM_FOOT) player.toBoard();
          if (roll && hero.mode == PM_BOARD) game.in.down[K_UP] = true, game.in.hit[K_UP] = i % 60 == 0;
          if (roll && i < 60 && hero.mode == PM_BOARD) sk8.vel = yawDir(yaw) * 5.f, sk8.yaw = yaw;  // "roll": off along yaw, then the push key held down
          game.advance(1 / 60.f, true);
          for (; told < snd.notes; told++) count[snd.note[told % Audio::NOTES].sfx]++;
          gEnv.hour = hr;
          game.mix();
          std::fill(l.begin(), l.end(), 0.f);
          std::fill(r.begin(), r.end(), 0.f);
          snd.render(l.data(), r.data(), n);
          for (int k = 0; k < n; k++)
            for (float x : {l[k], r[k]}) {
              sum += x * x;
              top = std::max(top, (double)fabsf(x));
              out.push_back((int16_t)(clampf(x, -1, 1) * 32767));
            }
        }
        if (FILE *o = fopen(name, "wb")) {
          const uint32_t by = (uint32_t)out.size() * 2, h[11] = {0x46464952, by + 36, 0x45564157, 0x20746d66, 16, 0x20001, (uint32_t)44100, (uint32_t)44100 * 4, 0x100004, 0x61746164, by};
          fwrite(h, 4, 11, o);
          fwrite(out.data(), 2, out.size(), o);
          fclose(o);
        }
        const Scene &q = ears.last;
        fprintf(stderr, "%s: rms %.4f peak %.2f | core %.3g hum %.3g crowd %.3g birds %.2f gulls %.2f pigeons %.2f water %.2f | cars %d\n", name, sqrt(sum / out.size()), top,
                q.core, q.hum, q.crowd, q.birds, q.gulls, q.pigeons, q.water, [&] { int n = 0; for (auto &c : cars.v) n += c.on && c.driver > 0; return n; }());
        fprintf(stderr, "    %s, %.0f m from the start, sounds:", hero.mode == PM_BOARD ? "on the board" : "on foot", len(flat(hero.p - vec3{x, 0, z})));
        for (auto &c : count) fprintf(stderr, " %d x%d", c.first, c.second);
        fprintf(stderr, " (kerb is %d)\n", (int)SX_CURB);
        continue;
      }
      if (!strcmp(pit, "top")) {  // from above, y metres from its upper to its lower edge; tools/city_aerial.py lays the photograph beside it
        ::W.stream(hero.p, {0, 0, 0}, true);
        for (int i = 0; i < 6; i++) game.chartOf({x, gTown.on ? gTown.lift(x, z) : 0, z}, high, W0, H0);  // the exposure settles
        shot(name, W0, H0);
        continue;
      }
      const bool over = !strcmp(pit, "map") || !strcmp(pit, "title");
      View v;
      double worst = 0, sum = 0;
      const double s0 = now();
      ::W.stream(hero.p, {0, 0, 0}, true);
      const double s1 = now();
      for (int i = 0; i < 60; i++) {
        const double a = now();
        game.in = Input();
        v = game.advance(1 / 60.f, true);
        gEnv.hour = hr;
        if (free) {
          const float p = (float)atof(pit) * PI / 180;
          v = View();
          v.eye = {x, y, z};
          v.at = v.eye + vec3{cosf(yaw) * cosf(p), sinf(p), sinf(yaw) * cosf(p)} * 10.f;
        }
        if (!strcmp(pit, "map") && !i) game.mode = Game::PAUSE, front.openMap(true), chart.magTo = chart.mag = yaw * 180 / PI;
        if (!strcmp(pit, "title") && !i) game.mode = Game::TITLE, front.title = true;
        gShown.empty() ? Take::picture(v, 1 / 60.f, W0, H0, 1, over, i > 57) : game.scene(v, 1 / 60.f, 0, W0, H0, 1);  // a line-up without the display over it
        glFinish();
        const double d = now() - a;
        worst = std::max(worst, d);
        sum += d;
      }
      Take::save(name, W0, H0, over);
      fprintf(stderr, "%s: load %.2f s, frame %.1f ms, worst %.1f ms\n", name, s1 - s0, sum / 60 * 1000, worst * 1000);
    }
    if (report.able()) report.leave(false);
    W.shut();
    snd.stop();
    report.bye(true);
    fflush(stderr);
    platRimTest(nullptr), platPadTest(nullptr);  // the system waits for them otherwise
    usleep(50000);
    _exit(0);
  }
  void run() {
#ifdef __linux__
    if (const char *l = getenv("GRIDLOCK_CLIP")) Film::run(l);
#endif
    if (const char *l = getenv("GRIDLOCK_SHOTS")) shots(l);
    if (!platOpen("Forest City")) gaveUp("window", "OpenGL 4.1", "not to be had"), exit(1);
    report.window();
    labels();
    saves.open(Saves::folder());
    net.open(Saves::folder());
    rims.open(Saves::folder());
    views.open(Saves::folder());
    game.init([this](float k) { loading(k); });
    game.warm(0, pw, ph, scale, [this](float k) { loading(.95f + .05f * k); });
    game.in = Input();
    held.none(game.in);
    ready = true;
    picture();
    snd.start();
    while (!quit && !front.quit && !front.travel) {
      pump();
      const bool m0 = menus;
      menus = game.mode == Game::TITLE || game.mode == Game::PAUSE;
      if (menus)
        grab(false);
      else if (m0) {
        front.press = false;
        float x, y;
        platPointer(x, y);
        if (platActive() && inside(x, y, 0)) grab(true);
      }
      if (menus != m0) labels();
      const bool worn = visor.set.running(), here = platActive(), see = platVisible() || worn;
      ears.away = !here || (hidden > 0 && now() - hidden > 1);
      if (!here) away();
      R.dozing = !worn && (!see || !here || (game.mode == Game::PAUSE && now() - touched > 15));
      if (see) {
        hidden = 0;
        if (R.dozing) usleep(40000);
        picture();
      } else {
        const double t = now();
        if (hidden == 0) hidden = t;
        if (t - hidden > 1) away();
        usleep(50000);
        static int n = 0;
        if (++n % 10 == 0) picture();
      }
    }
    leave();
  }
};
static Window window;

int main(int argc, char **argv) {
#ifdef __linux__
  if (argc >= 2 && (!strcmp(argv[1],"--acorn") || !strcmp(argv[1],"--review-stunt"))) {
    if (argc != 4) return fprintf(stderr,"Usage: forest-city %s FILE.sq NEW.mp4\n",argv[1]), 1;
    Film::runStunt(argv[2],argv[3],!strcmp(argv[1],"--acorn"));
  }
#endif
  update.first();
  report.first();
  chooseCity(argc, argv);
  window.run();
  if (front.renew) update.leave();
  if (front.travel) goToCity(front.cities().file[front.cities().at]);
  return 0;
}
