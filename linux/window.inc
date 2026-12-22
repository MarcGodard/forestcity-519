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
    scale = std::min(1.f, 1700.f / pw);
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
  void run() {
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
    while (!quit && !front.quit) {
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

int main() {
  window.run();
  return 0;
}
