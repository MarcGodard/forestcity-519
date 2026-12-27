// ---- the page CLIPS of the menu ----------------------------------------------
// A D goes through the clips, W S through what can be done. The pictures in it are read by ffmpeg, small, on threads, and drawn over the page once its
// lettering is on the screen.
struct ClipPage {
  static const int PW = 180, PH = 320, RATE = 10;  // of the moving picture: size, pictures a second
  enum Mode { LIST, CUT, ASK, SEND } mode = LIST;
  std::vector<std::string> file;
  int at = 0, row = 0, first = 0;
  bool on = false;
  std::string note;
  // one clip, all of it, small
  struct Reel {
    std::thread th;
    std::vector<std::vector<uint8_t>> pic;
    std::atomic<int> have{0};
    std::atomic<bool> done{false}, stop{false};
    std::string of;
    static const size_t BYTES = (size_t)PW * PH * 3;
    static std::vector<std::string> words(const std::string &f, bool one) {
      const std::string fit = fmt("scale=%d:%d:force_original_aspect_ratio=decrease,pad=%d:%d:(ow-iw)/2:(oh-ih)/2", PW, PH, PW, PH);
      std::vector<std::string> a{"nice", "ffmpeg", "-nostdin", "-v", "error"};
      if (one) a.push_back("-ss"), a.push_back("1");
      for (auto &s : {std::string("-i"), f, std::string("-an"), std::string("-vf"), (one ? "" : fmt("fps=%d,", RATE)) + fit}) a.push_back(s);
      if (one) a.push_back("-frames:v"), a.push_back("1");
      for (const char *s : {"-f", "rawvideo", "-pix_fmt", "rgb24", "pipe:1"}) a.push_back(s);
      return a;
    }
    // Calls got for every picture until it says no.
    static void read(const std::vector<std::string> &a, const std::atomic<bool> &stop, const std::function<bool(std::vector<uint8_t> &&)> &got) {
      int p[2];
      if (!Tool::pair(p)) return;
      const pid_t k = Tool::run(a, -1, p[1]);
      ::close(p[1]);
      for (bool go = k > 0; go && !stop;) {
        std::vector<uint8_t> b(BYTES);
        size_t n = 0;
        for (ssize_t q; n < BYTES && (q = ::read(p[0], &b[n], BYTES - n)) > 0;) n += (size_t)q;
        go = n == BYTES && got(std::move(b));
      }
      ::close(p[0]);
      if (k > 0) kill(k, SIGTERM), Tool::wait(k);
    }
    void open(const std::string &f) {
      close();
      of = f, have = 0, done = stop = false;
      pic.assign(41 * RATE, {});
      th = std::thread([this, f] {
        read(words(f, false), stop, [&](std::vector<uint8_t> &&b) { return pic[have] = std::move(b), ++have < (int)pic.size(); });
        done = true;
      });
    }
    void close() {
      stop = true;
      if (th.joinable()) th.join();
      pic.clear(), have = 0, of.clear();
    }
    float length() const { return have / (float)RATE; }
  } reel;
  std::thread clerk;  // first pictures of all of them
  std::atomic<bool> halt{false};
  std::mutex mx;
  std::map<std::string, std::vector<uint8_t>> small;
  std::map<std::string, GLuint> stamp;
  GLuint screen = 0, vao = 0;
  int onScreen = -1;
  float playT = 0, stayT = 0, from = 0, to = 0, moveT = 0;
  bool shape = false;
  float waitT = 0;  // seconds without a phone
  struct Pane {
    GLuint tex;
    float x, y, w, h;
  };
  std::vector<Pane> panes;

  static const char *words() { return "London, Ontario is a video game now. Play it: forestcity519.ca #forestcity519 #ldnont"; }

  void list() {
    const std::string was = at < (int)file.size() ? file[at] : "", dir = Clips::folder();
    std::vector<std::pair<time_t, std::string>> all;
    if (DIR *d = dir.empty() ? nullptr : opendir(dir.c_str())) {
      while (dirent *e = readdir(d)) {
        const std::string n = e->d_name;
        struct stat s;
        if (n.compare(0, 12, "Forest City ") || n.size() < 5 || n.substr(n.size() - 4) != ".mp4" || stat((dir + "/" + n).c_str(), &s) || !S_ISREG(s.st_mode)) continue;
        all.push_back({s.st_mtime, dir + "/" + n});
      }
      closedir(d);
    }
    std::sort(all.rbegin(), all.rend());
    file.clear();
    for (auto &q : all) file.push_back(q.second);
    at = 0;
    if (!clips.fresh)
      for (size_t i = 0; i < file.size(); i++)
        if (file[i] == was) at = (int)i;
    clips.fresh = false;
    halt = true;
    if (clerk.joinable()) clerk.join();
    halt = false;
    std::vector<std::string> todo;
    for (size_t i = 0; i < file.size() && i < 60; i++)
      if (!stamp.count(file[i]) && !small.count(file[i])) todo.push_back(file[i]);
    if (Tool::have("ffmpeg"))
      clerk = std::thread([this, todo] {
        for (auto &f : todo) {
          if (halt) return;
          Reel::read(Reel::words(f, true), halt, [&](std::vector<uint8_t> &&b) {
            std::lock_guard<std::mutex> l(mx);
            return small[f] = std::move(b), false;
          });
        }
      });
    show();
  }
  void show() {  // the chosen one starts to play
    playT = stayT = 0, onScreen = -1;
    if (file.empty()) reel.close();
    else if (reel.of != file[at] && Tool::have("ffmpeg")) reel.open(file[at]);
  }
  void open() {
    on = true, mode = LIST, row = 0, note.clear();
    clips.fresh = true;  // the newest first
    list();
    if (clips.send && !file.empty()) send();
    clips.send = false;
  }
  void send() {
    if (clips.phone.start(file[at], Clips::base(file[at]) + ".mp4", words())) mode = SEND, waitT = 0;
    else note = clips.phone.why;
  }
  void close() {
    if (!on) return;
    on = false;
    clips.phone.stop();
    halt = true;
    if (clerk.joinable()) clerk.join();
    reel.close();
    for (auto &q : stamp) glDeleteTextures(1, &q.second);
    stamp.clear(), small.clear(), panes.clear();
  }
  enum { A_SEND, A_PLAY, A_CUT, A_FOLDER, A_DELETE, O_SHAPE, O_SECS, O_MARK, O_CUE };
  std::vector<std::array<std::string, 2>> rows(std::vector<int> &id) const {
    std::vector<std::array<std::string, 2>> o;
    auto put = [&](int i, const std::string &a, const std::string &b = "") { id.push_back(i), o.push_back({a, b}); };
    if (mode == CUT) {
      put(0, "START", fmt("%.1f s", from)), put(1, "END", fmt("%.1f s", to));
      if (ClipTape::fits(Clips::tapeOf(file[at]))) put(2, "SHAPE", shape ? "WIDE" : "TALL, FOR PHONES");
      put(3, "SAVE");
      return o;
    }
    if (mode == ASK) return put(0, "KEEP IT"), put(1, "DELETE IT"), o;
    if (mode == SEND) return o;
    if (!file.empty()) put(A_SEND, "SEND TO PHONE"), put(A_PLAY, "WATCH WITH SOUND"), put(A_CUT, "CUT, CHANGE SHAPE"), put(A_FOLDER, "OPEN THE FOLDER"), put(A_DELETE, "DELETE");
    put(O_SHAPE, "New clips", clips.wide ? "WIDE" : "TALL, FOR PHONES"), put(O_SECS, "Length", fmt("LAST %d SECONDS", clips.secs));
    put(O_MARK, "Name in the corner", clips.mark ? "ON" : "OFF"), put(O_CUE, "Tell me when to save", clips.cue ? "ON" : "OFF");
    return o;
  }
  // True: leave the page.
  bool steer(int dx, int dy, float held, bool ok, bool esc, int hit, int over, float dt) {
    if (clips.fresh && mode == LIST) list();
    std::vector<int> id;
    const int n = (int)rows(id).size();
    auto click = [](float p) { snd.play(SX_CLICK, .30f, 0, p); };
    if (dy && n) row = (row + dy + n) % n, click(1.6f);
    if (over >= 0 && over < n) row = over;
    if (hit >= 0 && hit < n) row = hit, ok = true;
    if (hit >= 50 && mode == LIST && hit - 50 < (int)file.size()) at = hit - 50, show(), click(1.6f);
    row = std::max(0, std::min(row, n - 1));
    if (stayT > 0) stayT -= dt;
    else playT += dt;
    if (esc) {
      if (mode == LIST) return true;
      clips.phone.stop();
      row = mode == CUT ? 2 : mode == ASK ? 4 : 0, mode = LIST;
      click(1.3f);
      return false;
    }
    if (mode == CUT) {
      const float L = std::max(1.f, reel.length());
      if (reel.done && to > L) to = L;
      moveT = held ? moveT + dt : 0;
      const float by = dx ? dx * .5f : held && moveT > .4f ? held * dt * 5 : 0;
      if (by != 0 && row == 0) from = clampf(from + by, 0, to - 1), playT = 0, stayT = .8f;
      if (by != 0 && row == 1) to = clampf(to + by, from + 1, L), playT = std::max(0.f, to - from - .1f), stayT = .8f;
      if (id[row] == 2 && (dx || ok)) return shape = !shape, click(1.6f), false;
      if (ok) {
        const bool whole = from < .05f && to > L - .15f;
        if (whole && shape == Clips::isWide(file[at])) return note = "Nothing is cut off yet.", false;
        clips.recut(file[at], from, to, shape, whole);
        mode = LIST, row = 0;
        click(1.8f);
      }
      return false;
    }
    if (mode == ASK) {
      if (ok && row == 1) {
        bool twin = false;  // the same moments in the other shape are made from the same recording
        for (auto &f : file) twin |= f != file[at] && Clips::tapeOf(f) == Clips::tapeOf(file[at]);
        if (!twin) unlink(Clips::tapeOf(file[at]).c_str());
        if (unlink(file[at].c_str())) note = "It could not be deleted.";
        reel.close();
        clips.fresh = false;
        file.erase(file.begin() + at);
        at = std::max(0, std::min(at, (int)file.size() - 1));
        show();
      }
      if (ok) mode = LIST, row = 0, click(1.3f);
      return false;
    }
    if (mode == SEND) return waitT = clips.phone.looked ? 0 : waitT + dt, false;
    if (dx && !file.empty()) at = (at + dx + (int)file.size()) % (int)file.size(), show(), note.clear(), click(1.6f);
    if (!ok || id.empty()) return false;
    note.clear(), click(1.8f);
    switch (id[row]) {
      case A_SEND:
        send();
        break;
      case A_PLAY:
      case A_FOLDER:
        away(id[row] == A_PLAY ? file[at] : Clips::folder());
        break;
      case A_CUT:
        mode = CUT, row = 0, from = 0, to = reel.done ? reel.length() : 1e3f, shape = Clips::isWide(file[at]), playT = 0;
        break;
      case A_DELETE: mode = ASK, row = 0; break;
      case O_SHAPE: clips.wide = !clips.wide; break;
      case O_SECS: clips.secs = clips.secs == 10 ? 15 : clips.secs == 15 ? 25 : 10; break;
      case O_MARK: clips.mark = !clips.mark; break;
      case O_CUE: clips.cue = !clips.cue; break;
    }
    return false;
  }
  void away(const std::string &what) {  // with the program this computer has for it
    if (getenv("GRIDLOCK_SHOTS")) return (void)fprintf(stderr, "would open: %s\n", what.c_str());  // somebody else may be sitting at the screen
#ifdef __linux__
    const char *with = "xdg-open";
#else
    const char *with = "open";
#endif
    std::thread([p = Tool::run({with, what})] { Tool::wait(p); }).detach();
  }

  // ---- how it looks ----
  static vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
  template <class F>
  void draw(float x, float y, float w, float h, F &&spot) {
    panes.clear();
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), mode == CUT ? "CUT IT" : mode == SEND ? "SEND TO PHONE" : mode == ASK ? "DELETE THIS CLIP?" : "YOUR CLIPS");
    if (clips.left > 0) ink.text(FN_BODY, 17, x + w - 120, y + 32, C(Ink::PAPER), fmt("Saving, %d%%", (int)(clips.share() * 100)), 1);
    else if (mode == LIST && net.on()) ink.text(FN_BODY, 16, x + w - 120, y + 32, C(Ink::DUST), "Friends you play with online are not in clips yet.", 1);
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    const float ph = std::min(388.f, h - 92), pw = ph * PW / PH, px = x + 28, py = y + 76, rx = px + pw + 26, rw = x + w - 28 - rx;
    ink.box(px, py, pw, ph, 0, C(0x15131a));
    if (const int k = reel.have; k > 0) {
      const float a = mode == CUT ? from : 0, L = std::max(.1f, (mode == CUT ? std::min(to, reel.length()) : reel.length()) - a);
      const int i = std::min(k - 1, std::max(0, (int)((a + fmodf(playT, L)) * RATE)));
      if (i != onScreen) {
        if (!screen) glGenTextures(1, &screen);
        load(screen, reel.pic[i]);
        onScreen = i;
      }
      panes.push_back({screen, px, py, pw, ph});
    }
    float yy = py;
    if (mode == SEND) {
      const QrCode q(clips.phone.url);
      const float room = std::min(270.f, rw), z = room / (q.n + 8);
      ink.box(rx, yy, room, room, 6, C(0xffffff));
      for (int b = 0; b < q.n; b++)
        for (int a = 0, e; a < q.n; a = e + 1) {
          for (e = a; e < q.n && q.at(e, b);) e++;
          if (e > a) ink.box(rx + (a + 4) * z, yy + (b + 4) * z, (e - a) * z + .05f, z + .05f, 0, C(0));
        }
      const float tx = rx + room + 22;
      float ty = yy + 14;
      for (const char *s : {"1. Put the phone on the same wifi as this computer.", "2. Point its camera at the code and tap the address.", "3. Tap Save the clip. The page tells the rest."})
        for (auto &l : ink.wrap(FN_BODY, 19, s, x + w - 24 - tx)) ink.text(FN_BODY, 19, tx, ty, C(Ink::PAPER), l), ty += 26;
      ink.text(FN_STEN, 22, rx, yy + room + 30, C(clips.phone.sent ? Ink::GO : Ink::CAB), clips.phone.sent ? "THE CLIP IS ON THE PHONE" : clips.phone.looked ? "THE PHONE IS HERE" : "WAITING FOR THE PHONE");
      float ny = yy + room + 58;
      for (auto &l : ink.wrap(FN_BODY, 16, waitT > 20 ? "Nothing arrives? A firewall on this computer may be in the way." : "The address works only in your own network and only while this page is open.", rw)) ink.text(FN_BODY, 16, rx, ny, C(Ink::DUST), l), ny += 21;
      return;
    }
    if (mode == LIST && file.empty()) {
      for (auto &l : ink.wrap(FN_BODY, 20, fmt("No clips yet. Press Y while you play and the last %d seconds become a video for your phone. In a replay, Y saves the replay.", clips.secs), rw))
        ink.text(FN_BODY, 20, rx, yy + 12, C(Ink::PAPER), l), yy += 27;
      yy += 24;
    } else if (mode == LIST) {
      const float tw = 56, th = 100;
      const int fit = std::max(1, (int)((rw + 8) / (tw + 8)));
      first = std::max(std::min(first, at), at - fit + 1);
      for (int i = first; i < std::min(first + fit, (int)file.size()); i++) {
        const float X = rx + (i - first) * (tw + 8);
        ink.box(X - 3, yy - 3, tw + 6, th + 6, 3, C(i == at ? Ink::CAB : 0x34313b));
        if (const GLuint t = picture(file[i])) panes.push_back({t, X, yy, tw, th});
        spot(X, yy, tw, th, 50 + i);
      }
      yy += th + 20;
      std::string s = Clips::base(file[at]).substr(12);
      if (reel.done) s += fmt(",  %.0f s", reel.length());
      ink.fit(FN_BODY, 18, rx, yy, C(Ink::PAPER), s, rw - 70);
      ink.text(FN_BODY, 16, rx + rw, yy, C(Ink::DUST), fmt("%d of %d", at + 1, (int)file.size()), 1);
      yy += 18;
    } else if (mode == CUT) {
      const float L = std::max(.1f, reel.done ? reel.length() : std::max(reel.length(), std::min(to, 40.f)));
      const auto X = [&](float s) { return rx + rw * sat(s / L); };
      ink.box(rx, yy + 14, rw, 30, 5, C(0x34313b));
      ink.box(X(from), yy + 14, std::max(4.f, X(to) - X(from)), 30, 5, C(Ink::CAB, .75f));
      for (int e = 0; e < 2; e++) ink.box(X(e ? to : from) - 4, yy + 8, 8, 42, 3, C(row == e ? 0xffffff : Ink::CAB));
      const float len = std::max(.1f, std::min(to, L) - from);
      ink.box(X(from + fmodf(playT, len)) - 1, yy + 14, 2, 30, 0, C(Ink::NIGHT));
      yy += 66;
      ink.text(FN_BODY, 17, rx, yy, C(Ink::PAPER), fmt("%.1f seconds stay. Saved as a new clip.", len));
      yy += 26;
    } else {
      for (auto &l : ink.wrap(FN_BODY, 20, "It is gone from this computer for good.", rw)) ink.text(FN_BODY, 20, rx, yy + 12, C(Ink::PAPER), l), yy += 27;
      yy += 24;
    }
    std::vector<int> id;
    const auto r = rows(id);
    const float step = std::min(mode == LIST ? 28.f : 40.f, (y + h - 14 - yy) / std::max<size_t>(1, r.size()));
    for (size_t i = 0; i < r.size(); i++, yy += step) {
      const bool here = (int)i == row;
      const float m = yy + step * .5f;
      ink.box(rx - 8, yy + 1, rw + 16, step - 2, 6, C(here ? Ink::CAB : 0x24222a));
      ink.text(FN_CAPS, 16, rx + 4, m + .5f, C(here ? Ink::NIGHT : Ink::PAPER), upper(r[i][0]));
      ink.text(FN_BODY, 16, rx + rw - 4, m, C(here ? Ink::NIGHT : 0xc9c2ae), r[i][1], 1);
      spot(rx - 8, yy, rw + 16, step, (int)i);
    }
    if (!note.empty()) ink.fit(FN_BODY, 17, rx, std::min(yy + 14, y + h - 10), C(0xff8a6a), note, rw);
  }
  static std::string upper(std::string s) {
    for (char &c : s) c = (char)toupper((unsigned char)c);
    return s;
  }
  static void load(GLuint t, const std::vector<uint8_t> &p) {
    Renderer::tex(TU_A, GL_TEXTURE_2D, t);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, PW, PH, 0, GL_RGB, GL_UNSIGNED_BYTE, p.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    for (GLenum k : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, k, GL_LINEAR);
    for (GLenum k : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, k, GL_CLAMP_TO_EDGE);
  }
  GLuint picture(const std::string &f) {
    if (const auto i = stamp.find(f); i != stamp.end()) return i->second;
    std::lock_guard<std::mutex> l(mx);
    const auto i = small.find(f);
    if (i == small.end()) return 0;
    GLuint t;
    glGenTextures(1, &t);
    load(t, i->second);
    small.erase(i);
    return stamp[f] = t;
  }
  void paint(GLuint fb, int pw, int ph) {  // after the lettering
    if (panes.empty()) return;
    static Prog prog = makeProg("pane", "uniform vec4 uAt; out vec2 vU; void main(){ vec2 p=vec2(gl_VertexID&1,gl_VertexID>>1); vU=p; vec2 q=uAt.xy+uAt.zw*p; gl_Position=vec4(q.x*2.-1.,1.-q.y*2.,0.,1.); }",
                                "in vec2 vU; out vec4 o; uniform sampler2D uPic; void main(){ o=vec4(texture(uPic,vU).rgb,1.); }", "", false, false);
    if (!vao) glGenVertexArrays(1, &vao);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glViewport(0, 0, pw, ph);
    glDisable(GL_DEPTH_TEST);
    prog.use();
    prog.i("uPic", TU_A);
    glBindVertexArray(vao);
    for (auto &q : panes) {
      Renderer::tex(TU_A, GL_TEXTURE_2D, q.tex);
      glUniform4f(prog.u("uAt"), q.x / ink.W, q.y / ink.H, q.w / ink.W, q.h / ink.H);
      glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
    panes.clear();
  }

  // ---- over the picture while he plays: saving, saved, and that something is worth it ----
  void corner(float dt, bool tape) {
    static float a = 0;
    std::string big, small_;
    float share = -1;
    const bool sorry = clips.say == Clips::SORRY && clips.sayT < 8, saved = clips.say == Clips::SAVED && clips.sayT < Clips::SHOWN, busy = clips.left > 0;
    if (sorry) big = "NO CLIP", small_ = clips.news;
    else if (busy) big = clips.left > 1 ? fmt("SAVING %d CLIPS", (int)clips.left) : std::string("SAVING THE CLIP"), share = clips.share();
    else if (saved) big = "CLIP SAVED", small_ = "[Y] sends it to your phone";
    else if (clips.cueT > 0 && !tape && !missions.talking()) small_ = "[Y] saves that as a clip";
    const bool there = !big.empty() || !small_.empty();
    static std::string b_, s_;
    static float sh = -1;
    if (there) b_ = big, s_ = small_, sh = share;
    a = damp(a, there ? 1.f : 0.f, 9, dt);
    if (a < .02f) return;
    Ink::Dim d(ink, a);
    const auto set = hud.set(17, s_, 330);
    float w = b_.empty() ? 0 : ink.width(FN_STEN, 20, b_);
    for (auto &l : set) w = std::max(w, hud.lineW(l, 17));
    w += 28;
    const float h = (b_.empty() ? 8 : 34) + (s_.empty() ? 0 : set.size() * 23.f) + (sh >= 0 ? 10 : 0), x = ink.W - 28 - w, y = tape ? ink.H * .085f + 52 : hud.cornerY + 64;  // under the line of the phone, see Gigs
    ink.plate(x, y, w, h, .82f, 8);
    float yy = y + 18;
    if (!b_.empty()) ink.text(FN_STEN, 20, x + 14, yy, C(b_[0] == 'N' ? 0xff8a6a : Ink::CAB), b_), yy += 23;
    if (sh >= 0) ink.box(x + 14, yy - 8, w - 28, 5, 2, C(0x34313b)), ink.box(x + 14, yy - 8, std::max(5.f, (w - 28) * sh), 5, 2, C(Ink::GO));
    if (!s_.empty())
      for (auto &l : set) hud.lay(l, x + 14, yy, 17, C(Ink::PAPER)), yy += 23;
    if (!tape) hud.take(x, y, w, h);
  }
};
static ClipPage &clipPage = *new ClipPage;
