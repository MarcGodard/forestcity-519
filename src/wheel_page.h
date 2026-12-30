// ============================================================================
//  THE PAGE OF THE STEERING WHEEL
//     Asks for one thing after the other (rims.h listens), shows how far each
//     pedal is down, and sets what a hand would set on a real one.
// ============================================================================
struct WheelPage {
  enum Kind { ALL, AXIS, BUTTON, GEARS, NUMBER, BOX, TRY, OVER };
  struct Row {
    const char *name;
    int kind, a;
  };
  int at = 0, top = 0;
  bool sure = false;
  static const std::vector<Row> &rows() {
    enum { TURNS, LOCK, DEAD, SLACK, GASC, BRAKEC, CLUTCHC, FORCE, SIGN, NEED, STALL };  // as in Rims::numbers
    static const std::vector<Row> R = {
        {"Set up step by step", ALL, 0}, {"Steering", AXIS, Rims::RF_STEER}, {"Gas", AXIS, Rims::RF_GAS}, {"Brake", AXIS, Rims::RF_BRAKE}, {"Clutch", AXIS, Rims::RF_CLUTCH}, {"Handbrake", AXIS, Rims::RF_HAND},
        {"Gear up", BUTTON, Rims::RF_UP}, {"Gear down", BUTTON, Rims::RF_DOWN}, {"Gear lever", GEARS, 0},
        {"Wheel rotation", NUMBER, TURNS}, {"Full lock at", NUMBER, LOCK}, {"Steering dead zone", NUMBER, DEAD}, {"Pedal dead zone", NUMBER, SLACK},
        {"Gas pedal", NUMBER, GASC}, {"Brake pedal", NUMBER, BRAKEC}, {"Clutch pedal", NUMBER, CLUTCHC},
        {"Force", NUMBER, FORCE}, {"Test force", TRY, 0},
        {"Gearbox", BOX, 0}, {"Lever needs the clutch", NUMBER, NEED}, {"Engine can stall", NUMBER, STALL},
        {"Select", BUTTON, Rims::RF_OK}, {"Go back", BUTTON, Rims::RF_BACK}, {"Get in and out", BUTTON, Rims::RF_ENTER}, {"Horn", BUTTON, Rims::RF_HORN}, {"Camera", BUTTON, Rims::RF_CAM}, {"Look back", BUTTON, Rims::RF_LOOK},
        {"Map", BUTTON, Rims::RF_MAP}, {"Pause", BUTTON, Rims::RF_PAUSE}, {"Signal left", BUTTON, Rims::RF_LEFT}, {"Signal right", BUTTON, Rims::RF_RIGHT}, {"Radio", BUTTON, Rims::RF_RADIO}, {"Back on its wheels", BUTTON, Rims::RF_RESET},
        {"Reset wheel", OVER, 0}};
    return R;
  }
  void open() { at = top = 0, sure = false, rims.tryNote.clear(); }
  void close() {
    if (rims.listen >= 0) rims.tryLast = false, rims.stopHearing();
    rims.tryT = -1;
  }
  static void click(float pitch = 1.8f) { snd.play(SX_CLICK, .35f, 0, pitch); }
  static bool adjustable(const Row &r) {
    return (r.kind == NUMBER && rims.cur) || r.kind == BOX;
  }
  void change(const Row &r, int d) {
    if (!adjustable(r)) return;
    if (r.kind == BOX) return sim.manual = !sim.manual, click();
    const auto q = Rims::numbers(*rims.cur)[r.a];
    const int step = q.hi > 1000 ? 30 : q.hi == 100 ? 5 : 1, was = *q.v;
    *q.v = q.hi <= 3 ? (*q.v + d + q.hi + 1) % (q.hi + 1) : std::max(q.lo, std::min(q.hi, *q.v + d * step));
    if (*q.v != was) rims.changed(), click(d > 0 ? 1.8f : 1.5f);
  }
  void go(const Row &r) {
    if (r.kind == ALL) rims.tryLast = true, rims.hearFor({Rims::RF_STEER, Rims::RF_GAS, Rims::RF_BRAKE, Rims::RF_CLUTCH, Rims::RF_HAND, Rims::RF_UP, Rims::RF_DOWN});
    if (r.kind == AXIS || r.kind == BUTTON) rims.hearFor({r.a});
    if (r.kind == GEARS) rims.hearFor({Rims::RF_R, Rims::RF_1, Rims::RF_2, Rims::RF_3, Rims::RF_4, Rims::RF_5, Rims::RF_6, Rims::RF_7});
    if (r.kind == TRY) rims.tryForce();
    if (r.kind == OVER) sure = true;
    click();
  }
  std::string value(const Row &r) const {
    static const char *CURVE[] = {"EVEN", "SOFT AT FIRST", "SOFTER", "QUICK AT FIRST"};
    if (r.kind == BOX) return sim.manual ? "MANUAL" : "AUTOMATIC";
    if (r.kind == ALL || r.kind == OVER) return "";
    if (r.kind == TRY) return rims.tryT >= 0 ? "..." : !rims.motor() ? "NO MOTOR" : rims.cur->sign ? "WORKS" : "NOT TRIED YET";
    if (!rims.cur) return "NOT SET";
    const Rims::Setup &s = *rims.cur;
    if (r.kind == GEARS) {
      std::string o;
      for (int f = Rims::RF_R; f <= Rims::RF_7; f++)
        if (s.b[f]) o += f == Rims::RF_R ? "R " : fmt("%d ", f - Rims::RF_1 + 1);
      return o.empty() ? "NOT SET" : o.substr(0, o.size() - 1);
    }
    if (r.kind == AXIS || r.kind == BUTTON) return !s.b[r.a] ? "NOT SET" : !rims.find(s.b[r.a].dev) ? "NOT PLUGGED IN" : s.b[r.a].kind == 2 ? fmt("BUTTON %d", s.b[r.a].at + 1) : "";
    const auto q = Rims::numbers(*rims.cur)[r.a];
    if (q.hi > 1000) return fmt("%d DEGREES", *q.v);
    if (q.hi == 3) return CURVE[*q.v];
    if (q.hi == 1) return *q.v ? "YES" : "NO";
    return q.hi == 100 && !*q.v ? "OFF" : fmt("%d %%", *q.v);
  }
  static std::string missing() {
#ifdef __linux__
    std::string s = "No steering wheel found. Connect the wheel and its power supply.";
#else
    std::string s = "Steering wheels work on Linux only.";
#endif
    if (*platPadNote()) s += std::string(" ") + platPadNote();
    return s;
  }
  void draw(float x, float y, float w, float h) {
    Menu::heading(x, y, w, "STEERING WHEEL");
    std::string who;
    for (int i = 0; i < rims.n; i++) who += (i ? ",  " : "") + std::string(rims.dev[i].name);
    ink.fit(FN_BODY, 18, x + 24, y + 84, Ink::C(Menu::SOFT), who, w - 48);
    const auto &list = rows();
    float room = w - 36;
    const int end = Menu::window(x + 18, y + 108, room, h - 154, (int)list.size(), at, top, 45);
    for (int i = top; i < end; i++) {
      const Row &r = list[i];
      const float yy = y + 108 + (i - top) * 45;
      const std::string v = value(r);
      Menu::row(400 + i, x + 18, yy, room, 40, i == at, r.kind == BOX && !sim.on ? "Realistic gearbox" : r.name, v,
                adjustable(r) ? Menu::STEP : r.kind == OVER ? Menu::DANGER : Menu::ACTION);
      const vec4 lit = Ink::C(i == at ? Menu::DARK : Menu::MINT);
      if (r.kind == BUTTON && rims.down(r.a)) ink.disc(x + 27, yy + 20, 4, lit);
      if (r.kind != AXIS || !v.empty()) continue;
      const float width = Menu::valueWidth(room) - 20, left = x + 2 + room - width;
      ink.box(left, yy + 16, width, 8, 3, {lit.x, lit.y, lit.z, .25f});
      if (r.a == Rims::RF_STEER) {
        const float s = rims.steer() * width * .5f;
        ink.box(left + width * .5f + std::min(0.f, s), yy + 16, std::max(2.f, fabsf(s)), 8, 2, lit);
      } else if (const float p = rims.pedal(r.a); p > .005f)
        ink.box(left, yy + 16, p * width, 8, 2, lit);
    }
    const std::string note = !rims.tryNote.empty() ? rims.tryNote : list[at].kind == BOX && !sim.on ? "Arcade driving always uses automatic gears." :
                             !rims.cur ? "Set up the wheel to adjust its settings." : "";
    if (!note.empty()) ink.fit(FN_BODY, 18, x + 24, y + h - 22, Ink::C(Menu::SOFT), note, w - 48);
  }
};
static WheelPage wheelPage;
