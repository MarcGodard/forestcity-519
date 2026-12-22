// Included by gridlock.cpp in place of its Cocoa window. Same rules as Window there; platform calls in screen.cpp.
static double now() { return platNow(); }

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
    front.press = false;
    grab(false);
    if (ready && game.mode == Game::PLAY) {
      game.mode = Game::PAUSE;
      front.openPause();
    }
  }
  void leave() {
    saves.quit();
    grab(false);
    platClose();
    snd.stop();
    W.shut();
  }
  static void labels() {
    for (int i = 0; i < 26; i++) {
      const char c = platLabel(i);
      ink.label[i] = c ? c : (char)('A' + i);
    }
  }
  void pump() {
    PlatEvent e;
    while (platNext(e)) event(e);
  }
  void event(const PlatEvent &e) {
    touched = now();
    if (e.type == PE_CLOSE) quit = true;
    if (e.type == PE_PLACE) fresh = true;
    if (e.type == PE_FULL) platFull();
    if (!ready) return;
    Input &in = game.in;
    if (e.type == PE_AWAY) away();
    if (e.type == PE_KEY) held.set(e.code, e.down, in);
    if (e.type == PE_BUTTON && !e.down) held.set(e.code == 1 ? SRC_LEFT : SRC_RIGHT, false, in);
    if (e.type == PE_LOOK && grabbed) {
      in.mx += e.x;
      in.my += e.y;
    }
    const bool button = e.type == PE_BUTTON, left = button && e.code == 1;
    if (game.mode == Game::TITLE || game.mode == Game::PAUSE) {
      if (e.type == PE_WHEEL) front.wheel += e.y;
      if (button || e.type == PE_MOVE) front.point(e.x / pw, e.y / ph);
      if (left && e.down) front.press = inside(e.x, e.y, 0);
      if (left && !e.down) {
        front.click = front.press;
        front.press = false;
      }
      return;
    }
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
    R.budget = (float)std::min(13.5, 1000 / pace.hz * (pace.hz > 90 ? 1.62 : .82));
  }
  void show() {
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
    const double t0 = now();
    const float dt = pace.step(t0);
    place();
    game.frame(dt, 0, pw, ph, scale * R.scale);
    pace.cost(std::max((float)(now() - t0) * 1000, R.gpuMs));
    show();
  }
  void loading(float k) {
    pump();
    place();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    front.loading(k, 0, pw, ph);
    platSwap();
    if (quit) {
      leave();
      exit(0);
    }
  }
  // GRIDLOCK_SHOTS=file: no window, no save. Each line is one picture: name w h hour x y z yaw pitch (degrees, yaw 0 looks along +x), or
  // name w h hour x y z yaw - for the camera behind the player standing there. "play name w h seconds keys" runs the game first.
  void shots(const char *list) {
    int W0 = 1600, H0 = 900;
    if (!platHidden(5120, 2160)) {
      fprintf(stderr, "no hidden OpenGL\n");
      exit(1);
    }
    const double t0 = now();
    saves.open("");
    saves.told = true;
    game.init();
    fprintf(stderr, "ready after %.1f s\n", now() - t0);
    front.leave();
    game.mode = Game::PLAY;
    FILE *f = fopen(list, "r");
    char line[400], name[200], pit[40];
    while (f && fgets(line, sizeof line, f)) {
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
      yaw *= PI / 180;
      const bool free = isdigit((unsigned char)pit[0]) || (pit[0] == '-' && pit[1]);  // else: "-" behind the player, "map" at yaw pixels a metre, "title"
      game.mode = Game::PLAY;
      front.title = false;
      player.toFoot({x, free ? 0 : y, z}, yaw);
      mcam.yaw = yaw;
      platSize(pw, ph);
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
        game.draw(v, 1 / 60.f, 0, W0, H0, 1);
        glFinish();
        const double d = now() - a;
        worst = std::max(worst, d);
        sum += d;
      }
      std::vector<uint8_t> px((size_t)W0 * H0 * 3);
      glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
      glPixelStorei(GL_PACK_ALIGNMENT, 1);
      glReadPixels(0, 0, W0, H0, GL_RGB, GL_UNSIGNED_BYTE, px.data());
      if (FILE *o = fopen(name, "wb")) {
        fprintf(o, "P6 %d %d 255\n", W0, H0);
        for (int r = H0 - 1; r >= 0; r--) fwrite(&px[(size_t)r * W0 * 3], 3, W0, o);
        fclose(o);
      }
      fprintf(stderr, "%s: load %.2f s, frame %.1f ms, worst %.1f ms\n", name, s1 - s0, sum / 60 * 1000, worst * 1000);
    }
    W.shut();
    snd.stop();
    fflush(stderr);
    _exit(0);
  }
  void run() {
    if (const char *l = getenv("GRIDLOCK_SHOTS")) shots(l);
    if (!platOpen("Gridlock '02")) exit(1);
    labels();
    saves.open(Saves::folder());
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
      const bool here = platActive(), see = platVisible();
      ears.away = !here || (hidden > 0 && now() - hidden > 1);
      if (!here) away();
      R.dozing = !see || !here || (game.mode == Game::PAUSE && now() - touched > 15);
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
  chooseCity(argc, argv);
  window.run();
  if (front.travel) goToCity(front.cities().file[front.cities().at]);
  return 0;
}
