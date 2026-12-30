// ============================================================================
//  30c. SOMETHING IS WRONG HERE
//      The key 0, View and Menu on a pad, or the pause page: the game stops
//      (alone; among others the city goes on), and one page shows the picture
//      as he saw it, takes his words, lists every fact that would go along, and
//      sends all of it or nothing. Report (report.h) carries it to the server
//      and keeps it when there is no line.
//      The picture is drawn once more without the names and words of other
//      players, see Front::unnamed and Ink::blank: nothing is painted over.
// ============================================================================
static bool troubleSend(const std::string &body);  // report.h. False: it could not even be written here
struct Trouble {
  enum Stage { WRITE, SENDING, SENT, WAITS, REFUSED, LOST } stage = WRITE;
  std::atomic<int> answer{-1};  // from the thread that sends: 8 * no + a Stage. An earlier one may still be on its way
  int no = 0;
  bool want = false, street = false, live = false;  // want: the next picture is it; street: without the page that is open; live: the page is on the screen
  bool play = false;                                // he came from the street and goes back there
  int page = 0;                                     // else the page he came from
  int at = 0;                                       // 0 the words, 1 SEND, 2 DO NOT SEND
  std::string say, facts, jpg;
  std::vector<uint8_t> rgb;
  int w = 0, h = 0;
  GLuint tex = 0;
  static const size_t MOST = 300 * 1024, WORDS = 500;

  bool typing() const { return live && stage == WRITE && at == 0; }
  bool key(int k, bool again, const char *text) {
    if (k == 53) return false;  // the page is left as every other one
    if (again && k == 29 && say.empty()) return true;  // the key that opened the page is still down
    if (k == 36 || k == 76 || k == 48 || k == 125) at = 1;
    else if (k == 126) at = 2;
    else if (k == 51) {
      while (say.size() > 1 && (say.back() & 0xc0) == 0x80) say.pop_back();
      if (!say.empty()) say.pop_back();
    } else if (text) put(text);
    return true;
  }
  void put(const std::string &s) { say = Net::plain(say + s, WORDS); }

  // The picture that has just been drawn, before it is shown.
  void take(int pw, int ph, const std::string &facts_) {
    std::vector<uint8_t> px((size_t)pw * ph * 3);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, pw, ph, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    const float k = std::max(1.f, std::max(pw, ph) / 1280.f);
    w = std::min(1280, std::max(16, (int)lroundf(pw / k))), h = std::min(1280, std::max(16, (int)lroundf(ph / k)));
    rgb.assign((size_t)w * h * 3, 0);
    for (int y = 0; y < h; y++) {
      const int y0 = y * ph / h, y1 = std::max(y0 + 1, (y + 1) * ph / h);
      for (int x = 0; x < w; x++) {
        const int x0 = x * pw / w, x1 = std::max(x0 + 1, (x + 1) * pw / w);
        int sum[3] = {};
        for (int b = y0; b < y1; b++)
          for (int a = x0; a < x1; a++)
            for (int c = 0; c < 3; c++) sum[c] += px[((size_t)(ph - 1 - b) * pw + a) * 3 + c];  // the card counts from below
        for (int c = 0; c < 3; c++) rgb[((size_t)y * w + x) * 3 + c] = (uint8_t)(sum[c] / ((y1 - y0) * (x1 - x0)));
      }
    }
    for (int q = 86; q > 10; q -= 9)
      if (jpg = Jpeg::make(rgb.data(), w, h, q); jpg.size() < MOST - 4096) break;
    if (!tex) glGenTextures(1, &tex);
    Renderer::tex(TU_A, GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    for (GLenum q : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, q, GL_LINEAR);
    for (GLenum q : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, q, GL_CLAMP_TO_EDGE);
    facts = facts_, say.clear(), at = 0, stage = WRITE, want = street = false;
  }
  void send() {
    while (!say.empty() && say.back() == ' ') say.pop_back();
    stage = SENDING, no++;
    if (!troubleSend("{\"trouble\":" + Js::quote(facts) + ",\"say\":" + Js::quote(say) + ",\"picture\":\"" + Wire::base64((const unsigned char *)jpg.data(), jpg.size()) + "\"}")) stage = LOST;
  }
  void step() {
    if (const int a = answer; stage == SENDING && a >> 3 == no) stage = (Stage)(a & 7);
  }
  // True: he is done with the page.
  bool steer(int dx, int dy, bool ok, bool esc, int hit, int over) {
    const auto click = [](float p) { snd.play(SX_CLICK, .3f, 0, p); };
    step();
    if (esc) return click(1.3f), true;
    if (stage != WRITE) return (ok || hit >= 1) && (click(1.3f), true);
    if (dy) at = (at + dy + 3) % 3, click(1.6f);
    if (dx && at) at = 3 - at, click(1.6f);
    if (at && over >= 1 && over < 3) at = over;  // a nudge of the mouse does not take the pen out of his hand
    if (hit >= 0 && hit < 3) at = hit, ok = hit > 0;
    if (!ok) return false;
    click(1.8f);
    if (at == 1) send();
    if (at == 0) at = 1;
    return at == 2;
  }

  // ---- how it looks ----
  static vec4 C(unsigned c, float a = 1) { return Ink::C(c, a); }
  // name=value in two columns, closer together the more there are.
  static float table(float x, float y, float room, float high, const std::string &s, float widest = 13.5f) {
    std::vector<std::pair<std::string, std::string>> l;
    for (size_t a = 0, b; a < s.size(); a = b + 1) {
      b = std::min(s.find('\n', a), s.size());
      const std::string q = s.substr(a, b - a);
      const size_t e = q.find('=');
      if (e != std::string::npos) l.push_back({q.substr(0, e), q.substr(e + 1)});
    }
    const float step = std::min(widest * 1.42f, high / std::max<size_t>(1, l.size())), z = std::min(widest, step / 1.18f), c = z * 5.6f;
    std::string was;
    for (auto &q : l) {
      if (q.first != was) ink.fit(FN_BODY, z, x, y + step * .5f, C(Menu::MINT), q.first, c - 8);
      ink.fit(FN_BODY, z, x + c, y + step * .5f, C(Menu::WHITE), q.second, room - c);
      was = q.first, y += step;
    }
    return y;
  }
  template <class P>
  void draw(float x, float y, float width, float height, P &&pane) const {
    ink.plate(x, y, width, height, .94f, 10);
    Menu::heading(x, y, width, "REPORT A PROBLEM");
    Menu::back(x, y, width);
    const float room = (width - 90) * .5f, left = x + 24, right = x + width - 24 - room;
    const float top = y + 84;
    ink.box(right - 21, y + 76, 1, height - 96, 0, C(Menu::MINT, .4f));
    ink.text(FN_CAPS, 20, right, top, C(Menu::MINT), "DETAILS INCLUDED");
    table(right, top + 18, room, height - 122, facts, 17);

    ink.text(FN_CAPS, 20, left, top, C(Menu::MINT), "PICTURE INCLUDED");
    const float k = std::min(room / w, (height - 312) / h), pw = w * k, ph = h * k;
    pane(tex, left, top + 20, pw, ph);
    float q = top + 20 + ph + 15;
    ink.fit(FN_BODY, 16, left, q, C(Menu::SOFT), "Other players' names and messages are hidden.", room);
    q += 28;
    if (stage != WRITE) {
      const char *const status[] = {"", "Sending. You can keep playing.", "Report sent. Thank you!",
        "Could not send now. The game will try again when you start it for up to 30 days.",
        "The server refused the report. Nothing was kept.", "Could not save the report on this computer. Nothing was sent."};
      q = Menu::text(x, q, room + 48, status[stage], stage == SENT ? Menu::MINT : stage >= REFUSED ? Menu::CORAL : Menu::WHITE);
      Menu::row(401, left, q + 12, room, 40, true, "BACK");
      return;
    }
    ink.text(FN_BODY, 18, left, q, C(Menu::WHITE), "What happened?");
    ink.fit(FN_BODY, 16, left + room, q, C(Menu::SOFT), fmt("%d / %d", (int)say.size(), (int)WORDS), room * .4f, 1);
    q += 16;
    ink.box(left, q, room, 78, 6, C(Menu::DARK), {0, 0, 0, -1}, at == 0 ? 2 : 1, C(at == 0 ? Menu::MINT : 0x55776b));
    Menu::spot(left, q, room, 78, 400);
    auto lines = ink.fold(FN_BODY, 18, say, room - 32);
    if (lines.empty()) lines.push_back("");
    const size_t from = lines.size() > 3 ? lines.size() - 3 : 0;
    for (size_t i = from; i < lines.size(); i++)
      ink.text(FN_BODY, 18, left + 12, q + 17 + (i - from) * 22, C(Menu::WHITE), lines[i]);
    if (at == 0 && fmod(Net::real(), 1) < .55) {
      const float caret = ink.width(FN_BODY, 18, lines.back() + (!say.empty() && say.back() == ' ' ? " " : ""));
      ink.box(left + 14 + caret, q + 7 + (lines.size() - 1 - from) * 22, 2, 20, 0, C(Menu::MINT));
    }
    const float half = (room - 8) * .5f;
    Menu::row(401, left, q + 90, half, 40, at == 1, "SEND");
    Menu::row(402, left + half + 8, q + 90, half, 40, at == 2, "DO NOT SEND");
  }
};
static Trouble trouble;
