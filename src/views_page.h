// ============================================================================
//  THE PAGE OF THE HEADSET AND THE THREE SCREENS
// ============================================================================
struct ViewsPage {
  struct Row {
    const char *name;
    int Views::*v;
    std::vector<const char *> say;  // none: a number with its unit
    const char *unit;
    const char *note;
  };
  static vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
  int at = 0;
  float half = 0;
  static const std::vector<Row> &rows() {
    static const std::vector<Row> R = {
#ifdef PORTED
        {"VR headset", &Views::vr, {"OFF", "ON"}, "", "SteamVR, Meta Quest Link, Monado and others that take OpenGL. Wheel, controller and keys work as ever. C sets the middle to where you look."},
        {"At the wheel the horizon", &Views::steady, {"MOVES WITH THE CAR", "STAYS LEVEL"}, "", "Level is easier on the stomach on hills and in hard corners."},
        {"On foot", &Views::foot, {"ON A LARGE SCREEN", "THROUGH YOUR EYES"}, "", "You walk where you look. Films, replays and crashes always play on the large screen."},
        {"Skateboard and two wheels", &Views::ride, {"ON A LARGE SCREEN", "THROUGH YOUR EYES"}, "", "Through your eyes is for people who are never sick in VR."},
        {"Turning", &Views::turn, {"BY 30 DEGREES", "BY 45 DEGREES", "SMOOTHLY"}, "", "With the mouse or the right stick, on foot and on two wheels."},
        {"Narrower view on the move", &Views::narrow, {"OFF", "ON"}, "", "Darkens the rim while you run or ride."},
        {"Writing", &Views::sheet, {"SMALL", "MIDDLE", "LARGE"}, "", "The size of map, dials and messages while you play."},
        {"Seat up, down", &Views::up, {}, "CM", "Until your eyes are where the driver's would be."},
        {"Seat ahead, back", &Views::ahead, {}, "CM", "Until the steering wheel is as far as your own."},
#endif
        {"Three screens", &Views::three, {"OFF", "ON"}, "", "One window over three monitors of the same size, side by side. The writing stays on the middle one."},
        {"Picture of one screen, width", &Views::wide, {}, "CM", "Only the picture, without the frame."},
        {"Eyes to the middle screen", &Views::away, {}, "CM", "From where you sit."},
        {"Side screens turned in by", &Views::angle, {}, "DEGREES", "0 when all three stand in one line."},
        {"Frame around a picture", &Views::edge, {}, "MM", "So much of the city is hidden behind it. 0 lets the pictures touch."},
        {"Behind the wheel", &Views::real, {"AS WIDE AS EVER", "TRUE SIZE"}, "", "True size: what you see is as large as it would be from there. Needs the distances above."}};
    return R;
  }
  static void click(float p = 1.8f) { snd.play(SX_CLICK, .35f, 0, p); }
  void change(const Row &r, int d) {
    int &v = views.*r.v;
    for (auto &q : views.all())
      if (q.v == &v) v = r.say.empty() ? std::max(q.lo, std::min(q.hi, v + d)) : (v + d + q.hi + 1) % (q.hi + 1);
    views.said.clear(), views.save(), click(d > 0 ? 1.8f : 1.5f);
  }
  bool steer(int dx, int dy, bool ok, bool esc, int hit, int over, bool less) {  // true: done with
    if (esc) return true;
    const int n = (int)rows().size();
    if (dy) at = (at + dy + n) % n, click();
    if (over >= 0 && over < n) at = over;
    if (hit >= 0 && hit < n) at = hit;
    if (dx) change(rows()[at], dx);
    else if (hit >= 0) change(rows()[at], less ? -1 : 1);
    else if (ok) change(rows()[at], 1);
    return false;
  }
  template <class Spot> void draw(float x, float y, float w, float h, Spot spot) {
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "HEADSET AND SCREENS");
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    const auto &R = rows();
    const int n = (int)R.size();
    const float rh = std::min(33.f, (h - 150) / n), y0 = y + 84, vw = 260, vx = x + w - vw - 30;
    half = vx + vw * .5f;
    for (int i = 0; i < n; i++) {
      const Row &r = R[i];
      const float yy = y0 + i * rh;
      const bool on = i == at;
      if (on) ink.box(x + 18, yy - rh * .5f + 1.5f, w - 36, rh - 3, 8, C(0x34313b));
      ink.fit(FN_BODY, 20, x + 30, yy, C(Ink::PAPER), r.name, w - vw - 80);
      ink.box(vx, yy - std::min(13.f, rh * .5f - 1), vw, std::min(26.f, rh - 2), 6, C(on ? Ink::CAB : 0x24222a));
      const int v = views.*r.v;
      ink.fit(FN_CAPS, 16, vx + vw * .5f, yy + .5f, C(on ? Ink::NIGHT : Ink::PAPER), r.say.empty() ? fmt("%d %s", v, r.unit) : std::string(r.say[v]), vw - 50, 0);
      for (float s : {-1.f, 1.f}) ink.icon(IC_CHEV, vx + vw * .5f + s * (vw * .5f - 14), yy, 11, C(on ? Ink::NIGHT : Ink::DUST), Ink::Fx(), s * PI / 2);
      spot(x + 18, yy - rh * .5f, w - 36, rh, i);
    }
    const float by = y0 + n * rh + 4;
    ink.fit(FN_BODY, 17, x + 30, by, C(Ink::PAPER, .85f), R[at].note, w - 60);
    std::string s = !views.said.empty() ? views.said : "";
    if (views.vr) s = visor.set.open() ? "Headset: " + visor.set.name + (visor.set.running() ? "" : ".  Put it on.") : !visor.set.why.empty() ? visor.set.why : "Looking for the headset ...";
    if (views.three && !views.now) s = "Three screens need a window at least one and a half times as wide as it is high.";
    if (!s.empty()) ink.fit(FN_BODY, 17, x + 30, by + 24, C(Ink::CAB), s, w - 60);
  }
};
static ViewsPage viewsPage;
