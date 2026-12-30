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
  int at = 0, top = 0;
  static const std::vector<Row> &rows() {
    static const std::vector<Row> R = {
#ifdef PORTED
        {"VR headset", &Views::vr, {"OFF", "ON"}, "", "Use an OpenGL headset with SteamVR, Meta Quest Link or Monado. Press C to centre your view."},
        {"Horizon in a car", &Views::steady, {"MOVES WITH THE CAR", "STAYS LEVEL"}, "", "A level horizon can help with motion sickness."},
        {"On foot", &Views::foot, {"ON A LARGE SCREEN", "THROUGH YOUR EYES"}, "", "You walk where you look. Films, replays and crashes always play on the large screen."},
        {"Skating and riding", &Views::ride, {"ON A LARGE SCREEN", "THROUGH YOUR EYES"}, "", "Use the large screen if you get motion sickness."},
        {"Turning", &Views::turn, {"BY 30 DEGREES", "BY 45 DEGREES", "SMOOTHLY"}, "", "With the mouse or the right stick, on foot and on two wheels."},
        {"Narrow view in motion", &Views::narrow, {"OFF", "ON"}, "", "Darkens the rim while you run or ride."},
        {"Display size", &Views::sheet, {"SMALL", "MIDDLE", "LARGE"}, "", "The size of map, dials and messages while you play."},
        {"Seat height", &Views::up, {}, "CM", "Raise or lower your view in the car."},
        {"Seat position", &Views::ahead, {}, "CM", "Move closer to the wheel or further back."},
#endif
        {"Three screens", &Views::three, {"OFF", "ON"}, "", "One window over three monitors of the same size, side by side. The writing stays on the middle one."},
        {"Screen width", &Views::wide, {}, "CM", "Only the picture, without the frame."},
        {"Viewing distance", &Views::away, {}, "CM", "Measure from your eyes to the middle screen."},
        {"Side screen angle", &Views::angle, {}, "DEGREES", "Use 0 for a straight line. Increase as you turn the side screens inward."},
        {"Frame width", &Views::edge, {}, "MM", "Measure the border on one side of a screen. Use 0 to join the pictures."},
        {"Behind the wheel", &Views::real, {"AS WIDE AS EVER", "TRUE SIZE"}, "", "True size uses your screen width and viewing distance to match the view from a real car."}};
    return R;
  }
  static void click(float p = 1.8f) { snd.play(SX_CLICK, .35f, 0, p); }
  void change(const Row &r, int d) {
    int &v = views.*r.v;
    for (auto &q : views.all())
      if (q.v == &v) v = r.say.empty() ? std::max(q.lo, std::min(q.hi, v + d)) : (v + d + q.hi + 1) % (q.hi + 1);
    views.said.clear(), views.save(), click(d > 0 ? 1.8f : 1.5f);
  }
  void draw(float x, float y, float w, float h) {
    Menu::heading(x, y, w, "HEADSET AND SCREENS");
    const auto &r = rows();
    float room = w - 36;
    const int end = Menu::window(x + 18, y + 74, room, h - 160, (int)r.size(), at, top, 43);
    for (int i = top; i < end; i++) {
      const int v = views.*r[i].v;
      Menu::row(400 + i, x + 18, y + 74 + (i - top) * 43, room, 38, at == i, r[i].name,
                r[i].say.empty() ? fmt("%d %s", v, r[i].unit) : std::string(r[i].say[v]), Menu::STEP);
    }
    Menu::text(x, y + h - 82, w, r[at].note, Menu::SOFT);
    std::string s = views.said;
    if (views.vr) s = visor.set.open() ? "Headset: " + visor.set.name + (visor.set.running() ? "" : ". Put it on.") : !visor.set.why.empty() ? visor.set.why : "Looking for the headset ...";
    if (views.three && !views.now) s = "Three screens need a window at least 1.5 times as wide as it is high.";
    if (!s.empty()) ink.fit(FN_BODY, 18, x + 24, y + h - 20, Ink::C(Menu::MINT), s, w - 48);
  }
};
static ViewsPage viewsPage;
