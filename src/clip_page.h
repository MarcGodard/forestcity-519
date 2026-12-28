#pragma once
// ---- the page CLIPS of the menu
// ---------------------------------------------- A D goes through the clips, W
// S through what can be done. The pictures in it are read by ffmpeg, small, on
// threads, and drawn over the page once its lettering is on the screen.
struct ClipPage {
  static const int PW = 180, PH = 320,
                   RATE = 10; // of the moving picture: size, pictures a second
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
    static std::vector<std::string> words(const std::string &f, bool one);

    // Calls got for every picture until it says no.
    static void read(const std::vector<std::string> &a,
                     const std::atomic<bool> &stop,
                     const std::function<bool(std::vector<uint8_t> &&)> &got);

    void open(const std::string &f);

    void close();

    float length() const;
  } reel;
  std::thread clerk; // first pictures of all of them
  std::atomic<bool> halt{false};
  std::mutex mx;
  std::map<std::string, std::vector<uint8_t>> small;
  std::map<std::string, GLuint> stamp;
  GLuint screen = 0, vao = 0;
  int onScreen = -1;
  float playT = 0, stayT = 0, from = 0, to = 0, moveT = 0;
  bool shape = false;
  float waitT = 0; // seconds without a phone
  struct Pane {
    GLuint tex;
    float x, y, w, h;
  };
  std::vector<Pane> panes;

  static const char *words();

  void list();

  void show();

  void open();

  void close();

  enum {
    A_SEND,
    A_PLAY,
    A_CUT,
    A_FOLDER,
    A_DELETE,
    O_SHAPE,
    O_SECS,
    O_MARK,
    O_CUE
  };
  std::vector<std::array<std::string, 2>> rows(std::vector<int> &id) const;

  // True: leave the page.
  bool steer(int dx, int dy, float held, bool ok, bool esc, int hit, int over,
             float dt);

  void away(const std::string &what);

  // ---- how it looks ----
  static vec4 C(unsigned h, float a = 1);
  template <class F> void draw(float x, float y, float w, float h, F &&spot) {
    panes.clear();
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB),
             mode == CUT    ? "CUT IT"
             : mode == SEND ? "SEND TO PHONE"
             : mode == ASK  ? "DELETE THIS CLIP?"
                            : "YOUR CLIPS");
    if (clips.left > 0)
      ink.text(FN_BODY, 17, x + w - 120, y + 32, C(Ink::PAPER),
               fmt("Saving, %d%%", (int)(clips.share() * 100)), 1);
    else if (mode == LIST && net.on())
      ink.text(FN_BODY, 16, x + w - 120, y + 32, C(Ink::DUST),
               "Friends you play with online are not in clips yet.", 1);
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    const float ph = std::min(388.f, h - 92), pw = ph * PW / PH, px = x + 28,
                py = y + 76, rx = px + pw + 26, rw = x + w - 28 - rx;
    ink.box(px, py, pw, ph, 0, C(0x15131a));
    if (const int k = reel.have; k > 0) {
      const float a = mode == CUT ? from : 0,
                  L = std::max(.1f, (mode == CUT ? std::min(to, reel.length())
                                                 : reel.length()) -
                                        a);
      const int i =
          std::min(k - 1, std::max(0, (int)((a + fmodf(playT, L)) * RATE)));
      if (i != onScreen) {
        if (!screen)
          glGenTextures(1, &screen);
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
          for (e = a; e < q.n && q.at(e, b);)
            e++;
          if (e > a)
            ink.box(rx + (a + 4) * z, yy + (b + 4) * z, (e - a) * z + .05f,
                    z + .05f, 0, C(0));
        }
      const float tx = rx + room + 22;
      float ty = yy + 14;
      for (const char *s :
           {"1. Put the phone on the same wifi as this computer.",
            "2. Point its camera at the code and tap the address.",
            "3. Tap Save the clip. The page tells the rest."})
        for (auto &l : ink.wrap(FN_BODY, 19, s, x + w - 24 - tx))
          ink.text(FN_BODY, 19, tx, ty, C(Ink::PAPER), l), ty += 26;
      ink.text(FN_STEN, 22, rx, yy + room + 30,
               C(clips.phone.sent ? Ink::GO : Ink::CAB),
               clips.phone.sent     ? "THE CLIP IS ON THE PHONE"
               : clips.phone.looked ? "THE PHONE IS HERE"
                                    : "WAITING FOR THE PHONE");
      float ny = yy + room + 58;
      for (auto &l :
           ink.wrap(FN_BODY, 16,
                    waitT > 20 ? "Nothing arrives? A firewall on this computer "
                                 "may be in the way."
                               : "The address works only in your own network "
                                 "and only while this page is open.",
                    rw))
        ink.text(FN_BODY, 16, rx, ny, C(Ink::DUST), l), ny += 21;
      return;
    }
    if (mode == LIST && file.empty()) {
      for (auto &l : ink.wrap(FN_BODY, 20,
                              fmt("No clips yet. Press Y while you play and "
                                  "the last %d seconds become a video for your "
                                  "phone. In a replay, Y saves the replay.",
                                  clips.secs),
                              rw))
        ink.text(FN_BODY, 20, rx, yy + 12, C(Ink::PAPER), l), yy += 27;
      yy += 24;
    } else if (mode == LIST) {
      const float tw = 56, th = 100;
      const int fit = std::max(1, (int)((rw + 8) / (tw + 8)));
      first = std::max(std::min(first, at), at - fit + 1);
      for (int i = first; i < std::min(first + fit, (int)file.size()); i++) {
        const float X = rx + (i - first) * (tw + 8);
        ink.box(X - 3, yy - 3, tw + 6, th + 6, 3,
                C(i == at ? Ink::CAB : 0x34313b));
        if (const GLuint t = picture(file[i]))
          panes.push_back({t, X, yy, tw, th});
        spot(X, yy, tw, th, 50 + i);
      }
      yy += th + 20;
      std::string s = Clips::base(file[at]).substr(12);
      if (reel.done)
        s += fmt(",  %.0f s", reel.length());
      ink.fit(FN_BODY, 18, rx, yy, C(Ink::PAPER), s, rw - 70);
      ink.text(FN_BODY, 16, rx + rw, yy, C(Ink::DUST),
               fmt("%d of %d", at + 1, (int)file.size()), 1);
      yy += 18;
    } else if (mode == CUT) {
      const float L = std::max(
          .1f, reel.done ? reel.length()
                         : std::max(reel.length(), std::min(to, 40.f)));
      const auto X = [&](float s) { return rx + rw * sat(s / L); };
      ink.box(rx, yy + 14, rw, 30, 5, C(0x34313b));
      ink.box(X(from), yy + 14, std::max(4.f, X(to) - X(from)), 30, 5,
              C(Ink::CAB, .75f));
      for (int e = 0; e < 2; e++)
        ink.box(X(e ? to : from) - 4, yy + 8, 8, 42, 3,
                C(row == e ? 0xffffff : Ink::CAB));
      const float len = std::max(.1f, std::min(to, L) - from);
      ink.box(X(from + fmodf(playT, len)) - 1, yy + 14, 2, 30, 0,
              C(Ink::NIGHT));
      yy += 66;
      ink.text(FN_BODY, 17, rx, yy, C(Ink::PAPER),
               fmt("%.1f seconds stay. Saved as a new clip.", len));
      yy += 26;
    } else {
      for (auto &l :
           ink.wrap(FN_BODY, 20, "It is gone from this computer for good.", rw))
        ink.text(FN_BODY, 20, rx, yy + 12, C(Ink::PAPER), l), yy += 27;
      yy += 24;
    }
    std::vector<int> id;
    const auto r = rows(id);
    const float step =
        std::min(mode == LIST ? 28.f : 40.f,
                 (y + h - 14 - yy) / std::max<size_t>(1, r.size()));
    for (size_t i = 0; i < r.size(); i++, yy += step) {
      const bool here = (int)i == row;
      const float m = yy + step * .5f;
      ink.box(rx - 8, yy + 1, rw + 16, step - 2, 6,
              C(here ? Ink::CAB : 0x24222a));
      ink.text(FN_CAPS, 16, rx + 4, m + .5f, C(here ? Ink::NIGHT : Ink::PAPER),
               upper(r[i][0]));
      ink.text(FN_BODY, 16, rx + rw - 4, m, C(here ? Ink::NIGHT : 0xc9c2ae),
               r[i][1], 1);
      spot(rx - 8, yy, rw + 16, step, (int)i);
    }
    if (!note.empty())
      ink.fit(FN_BODY, 17, rx, std::min(yy + 14, y + h - 10), C(0xff8a6a), note,
              rw);
  }
  static std::string upper(std::string s);

  static void load(GLuint t, const std::vector<uint8_t> &p);

  GLuint picture(const std::string &f);

  void paint(GLuint fb, int pw, int ph);

  // ---- over the picture while he plays: saving, saved, and that something is
  // worth it ----
  void corner(float dt, bool tape);
};
extern ClipPage &clipPage;
