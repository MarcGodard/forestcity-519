// Playing step by step, included by window.inc: a line "steps folder" or "steps folder title" in the list of GRIDLOCK_SHOTS. Whatever stands above it in the list has set the scene.
// The game waits, its time stands still, until folder/ask is there: one line of words, played one after the other. Then it writes folder/pics/0001.jpg and on, and folder/said: what one
// would read off the screen. Write the question under another name and rename it. A word is WHAT, a tap, or WHAT:SECONDS, held. WHAT, joined by +:
//   keys as in play.inc (w+shift:3, f, m, esc, ok, fire, aim)    wait    look=right,up  degrees, spread over the word    click=x,y  in points of the picture    wheel=n
//   way=v  steers his vehicle by the keys along the way to his goal, else along the lane, at v km/h; lights and others are his business    quit  the last word
struct Steps {
  static constexpr int W0 = 960, H0 = 540;
  std::vector<std::string> told;  // what was written over the picture meanwhile
  void hear(const std::string &s) {
    if (!s.empty() && std::find(told.begin(), told.end(), s) == told.end() && told.size() < 14) told.push_back(s);
  }
  static void save(const std::string &name) {
    std::vector<uint8_t> px((size_t)W0 * H0 * 3);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, W0, H0, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    FILE *o = popen(fmt("ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s %dx%d -i - -vf vflip -q:v 3 '%s'", W0, H0, name.c_str()).c_str(), "w");
    if (o) fwrite(px.data(), 1, px.size(), o), pclose(o);
  }
  static void along(float kmh, bool *want, int i) {
    if (hero.veh < 0) return;
    const Vehicle &q = cars.v[hero.veh];
    const vec3 f = norm(flat(q.fwd()));
    const float v = dot(q.v, f), far_ = 7 + std::max(0.f, v) * .7f;
    vec3 to = q.p + f * 10.f;
    float s, left = 99;
    if (chart.way.size() > 1 && chart.wayAt + 1 < chart.way.size()) {
      float more = far_;
      vec3 at = q.p;
      for (size_t k = chart.wayAt + 1; k < chart.way.size(); k++) {
        const vec3 e = flat(chart.way[k] - at);
        to = chart.way[k];
        if (len(e) >= more) {
          to = at + norm(e) * more;
          break;
        }
        more -= len(e), at = chart.way[k];
      }
      left = len(flat(chart.way.back() - q.p));
    } else if (const int l = gMap.nearest(q.p, &s, q.fwd()); l >= 0) {
      vec3 d;
      to = gMap.at(l, s + far_, &d);
      to = to + d * std::max(0.f, s + far_ - gMap.lane[l].len);
    }
    to = norm(flat(to - q.p));
    const float off = f.x * to.z - f.z * to.x, now = .02f + (i % 6) * .03f, ahead = dot(f, to);
    float most = std::min(kmh / 3.6f, 4 + 26 * sat(1.12f - 2.2f * fabsf(off)) * (ahead > 0 ? 1 : 0));  // slower into a bend
    if (left < 25) most = std::min(most, left * .35f);
    want[K_RIGHT] = off > now || (ahead < 0 && off >= 0), want[K_LEFT] = off < -now || (ahead < 0 && off < 0);
    want[K_UP] = v < most, want[K_DOWN] = v > most + 1.5f;
  }
  // One word. Pictures are drawn only as often as what is written on them, menus and the light need it.
  void word(const std::string &w, bool last) {
    const size_t c = w.find(':');
    const float secs = c == std::string::npos ? 0 : clampf((float)atof(w.c_str() + c + 1), 0, 60);
    const std::string what = w.substr(0, c);
    std::vector<int> keys;
    float lx = 0, ly = 0, way = 0, wheel = 0;
    bool click = false;
    for (size_t i = 0, j; i <= what.size(); i = j + 1) {
      j = std::min(what.find('+', i), what.size());
      std::string p = what.substr(i, j - i);
      if (p == "there") {
        const vec3 g = pavement(gDash.goalOn ? gDash.goal : gDash.pinOn ? gDash.pin : hero.p);
        p = fmt("at=%.1f,%.1f,0", g.x, g.z);
      }
      float a = 0, b = 0;
      if (sscanf(p.c_str(), "look=%f,%f", &a, &b) >= 1) lx = a * PI / 180 / .0032f, ly = -b * PI / 180 / .0028f;
      else if (sscanf(p.c_str(), "click=%f,%f", &a, &b) == 2) click = true, front.point(a / W0, b / H0);
      else if (sscanf(p.c_str(), "wheel=%f", &a) == 1) wheel = a;
      else if (sscanf(p.c_str(), "way=%f", &a) == 1) way = a;
      else if (std::string o = p.substr(0, p.find('=')); o != p && (o == "at" || o == "ride" || o == "hour" || o == "sky" || o == "cash" || o == "heat")) {
        Take t;
        std::string say = "0:" + p;
        t.parse(&say[0]);
        for (auto &q : t.cue) t.act(q);
      } else if (const int k = Take::key(p); k >= 0) keys.push_back(k);
      else if (p != "wait") hear("(the test rig does not know the word " + p + ")");
    }
    const int held = std::max(secs > 0 ? 1 : 6, (int)(secs * 60)), n = held + (last ? 20 : 6);
    for (int i = 0; i < n; i++) {
      Input &in = game.in;
      bool want[K_COUNT] = {};
      in.still();
      const bool menu = game.mode == Game::TITLE || game.mode == Game::PAUSE;
      if (i < held) {
        for (int k : keys) want[k] = true;
        if (way > 0) along(way, want, i);
        in.mx += lx / held, in.my += ly / held;
      }
      if (click && menu) front.press = i > 1 && i < 4, front.click = i == 4;
      if (i == 2 && wheel != 0) menu ? front.wheel += wheel : in.wheel += wheel;
      for (int k = 0; k < K_COUNT; k++) in.hit[k] = want[k] && !in.down[k], in.down[k] = want[k];
      const View v = game.advance(1 / 60.f, true);
      if (!gDash.big.empty()) hear(gDash.big.front().a + (gDash.big.front().b.empty() ? "" : ": " + gDash.big.front().b));
      if (!gDash.line.empty()) hear(gDash.line.front().who + ": " + gDash.line.front().text);
      if (gDash.tipT > 0) hear(gDash.tip);
      const int left = n - 1 - i;
      if (menu ? i < 9 || left < 3 || i % 10 == 0 : last && left <= 60 && left % 10 == 0) Take::picture(v, menu && i < 9 ? 1 / 60.f : 1 / 6.f, W0, H0, 1);
      else if (!menu && !(last && left < 60) && i % 6 == 0) front.paint(game.mode == Game::PLAY, game.mode == Game::REPLAY, game.shown, v, .1f, 0, W0, H0);
    }
  }
  std::string facts(int n, float secs) const {
    static const char *const M[] = {"on foot", "on the skateboard", "in", "on", "thrown about", "swimming", "getting in or out", "a passenger"};
    static const char *const G[] = {"title", "playing", "a menu or the map is open, the game stands still", "watching a replay"};
    int y, m, d;
    Env::dateOf(gEnv.day, y, m, d);
    const int mode = std::min(7, std::max(0, (int)hero.mode)), g = game.mode == Game::TITLE ? 0 : game.mode == Game::PAUSE ? 2 : game.mode == Game::REPLAY ? 3 : 1;
    const vec3 p = hero.p;
    const auto deg = [](float a) { return (int)(a * 180 / PI + 450) % 360; };  // 0 north, 90 east
    std::string o = fmt("picture %04d after %.1f s | %s | %s, %s, x %.0f z %.0f, %.0f m up", n, secs, G[g], *gMap.nameAt(p) ? gMap.nameAt(p) : "no street", districtName(districtAt(p)), p.x, p.z, p.y - (gTown.on ? gTown.lift(p.x, p.z) : 0));
    o += fmt(" | %s%s%s, %.0f km/h, looks to %d degrees", M[mode], hero.veh >= 0 ? " " : "", hero.veh >= 0 ? cars.v[hero.veh].name() : "", len(hero.v) * 3.6f, deg(wrapPi(mcam.yaw)));
    if (hero.veh >= 0) o += fmt(", vehicle points to %d, sound to %.0f%%, fuel %.0f%%", deg(cars.v[hero.veh].yaw()), cars.v[hero.veh].health * 100, cars.v[hero.veh].fuel * 100);
    o += fmt(" | health %.0f%%%s, $%ld, %d stars | %04d-%02d-%02d %02d:%02d", hero.hp * 100, hero.dead ? " (down)" : hero.busted ? " (arrested)" : "", (long)hero.cash, hero.stars(), y, m, d, (int)gEnv.hour % 24, (int)(gEnv.hour * 60) % 60);
    if (!gDash.task.empty()) o += " | job: " + gDash.task;
    if (gDash.timer >= 0) o += fmt(", %.0f s left", gDash.timer);
    if (gDash.goalOn || gDash.pinOn) {
      const vec3 q = flat((gDash.goalOn ? gDash.goal : gDash.pin) - p);
      o += fmt(" | goal %.0f m off, to %d degrees", len(q), deg(atan2f(q.z, q.x)));
    }
    for (auto &s : told) o += "\n  on the screen: " + s;
    return o + "\n";
  }
  static bool line(const char *l) {
    char dir[300], how[20] = "";
    if (sscanf(l, "steps %299s %19s", dir, how) < 1) return false;
    if (!strcmp(how, "title")) game.mode = Game::TITLE, front.title = true;
    mkdir(fmt("%s/pics", dir).c_str(), 0777);
    const std::string ask = std::string(dir) + "/ask", said = std::string(dir) + "/said";
    std::string words = "wait:1";
    float secs = 0;
    for (int n = 0;; n++) {
      Steps s;
      std::vector<std::string> w;
      for (size_t i = 0, j; i < words.size(); i = j + 1) {
        j = std::min(words.find_first_of(" \t\r\n;", i), words.size());
        if (j > i) w.push_back(words.substr(i, j - i));
      }
      if (w.empty()) w.push_back("wait");
      if (w[0] == "quit") return true;
      const float t0 = gTime;
      for (size_t i = 0; i < w.size(); i++) s.word(w[i], i + 1 == w.size());
      secs += std::max(0.f, gTime - t0);
      save(fmt("%s/pics/%04d.jpg", dir, n));
      const std::string o = s.facts(n, secs);
      fprintf(stderr, "steps: %s\n%s", words.c_str(), o.c_str());
      if (FILE *f = fopen((said + ".part").c_str(), "w")) fputs(o.c_str(), f), fclose(f), rename((said + ".part").c_str(), said.c_str());
      FILE *f;
      while (!(f = fopen(ask.c_str(), "r"))) usleep(20000);
      char buf[2000] = "";
      if (!fgets(buf, sizeof buf, f)) *buf = 0;
      fclose(f), unlink(ask.c_str());
      words = buf;
    }
  }
};
