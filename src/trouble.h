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
      if (q.first != was) ink.text(FN_BODY, z, x, y + step * .5f, C(Ink::CAB, .9f), q.first);
      ink.fit(FN_BODY, z, x + c, y + step * .5f, C(Ink::PAPER), q.second, room - c);
      was = q.first, y += step;
    }
    return y;
  }
  template <class F, class P>
  void draw(F &&spot, P &&pane) const {
    const float x = 40, y = 128, W = ink.W - 80, H = ink.H - y - 58, lw = W * .5f - 50, rx = x + W * .5f + 8, rw = W * .5f - 30;
    ink.plate(x, y, W, H, .92f, 12);
    float q = y + 28;
    ink.fit(FN_STEN, 21, x + 24, q, C(Ink::CAB), "THIS PICTURE GOES ALONG", lw);
    q += 20;
    const float room = H - 48 - 226, k = std::min(lw / w, room / h), pw = w * k, ph = h * k;
    ink.box(x + 22, q - 2, pw + 4, ph + 4, 2, C(Ink::CAB));
    pane(tex, x + 24, q, pw, ph);
    q += ph + 20;
    ink.fit(FN_BODY, 15, x + 24, q, C(Ink::DUST), "Names and words of other players are left out of it.", lw);
    q += 24;
    const float bw = lw;
    if (stage == WRITE) {
      ink.text(FN_BODY, 18, x + 24, q, C(Ink::PAPER), "What is wrong?");
      q += 14;
      ink.box(x + 24, q, bw, 78, 8, C(0x121016), {0, 0, 0, -1}, at == 0 ? 2 : 1, C(at == 0 ? Ink::CAB : 0x5a5548));
      spot(x + 24, q, bw, 78, 0);
      auto l = ink.fold(FN_BODY, 17, say, bw - 24);
      if (l.empty()) l.push_back("");
      const size_t from = l.size() > 3 ? l.size() - 3 : 0;
      for (size_t i = from; i < l.size(); i++) ink.text(FN_BODY, 17, x + 36, q + 17 + (i - from) * 22, C(Ink::PAPER), l[i]);
      if (at == 0 && fmod(Net::real(), 1) < .55) ink.box(x + 38 + ink.width(FN_BODY, 17, l.back() + (!say.empty() && say.back() == ' ' ? " " : "")), q + 7 + (l.size() - 1 - from) * 22, 2, 20, 0, C(Ink::CAB));
      q += 88;
    } else {
      const char *const S[] = {"", "On its way. You can go on.", "It has arrived. Thank you!", "It could not be sent now. It is kept here and goes at another start of the game, for up to 30 days.", "The server did not take it. Nothing was kept.", "It could not be written on this computer, so it was not sent."};
      for (auto &l : ink.wrap(FN_BODY, 20, S[stage], bw)) ink.text(FN_BODY, 20, x + 24, q + 12, C(stage == SENT ? 0x7af08a : stage >= REFUSED ? 0xff8a6a : Ink::PAPER), l), q += 26;
      q += 24;
    }
    const float half = (bw - 10) * .5f;
    for (int i = 1; i < (stage == WRITE ? 3 : 2); i++) {
      const bool on = at == i || stage != WRITE;
      const float X = x + 24 + (i - 1) * (half + 10);
      ink.box(X, q, half, 40, 8, C(on ? Ink::CAB : 0x24222a));
      ink.text(FN_CAPS, 18, X + half * .5f, q + 20.5f, C(on ? Ink::NIGHT : Ink::PAPER), stage != WRITE ? "BACK" : i == 1 ? "SEND" : "DO NOT SEND", 0);
      spot(X, q, half, 40, i);
    }
    ink.box(rx - 16, y + 18, 1.2f, H - 36, 0, C(Ink::DUST, .35f));
    ink.fit(FN_STEN, 21, rx, y + 28, C(Ink::CAB), "AND THESE FACTS, NOTHING ELSE", rw);
    table(rx, y + 46, rw, H - 60, facts);
  }
};
static Trouble trouble;
