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
  static vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
  int at = 0, top = 0, shown = 12;
  float half = 0;  // left of it a click means less
  bool sure = false;
  static const std::vector<Row> &rows() {
    enum { TURNS, LOCK, DEAD, SLACK, GASC, BRAKEC, CLUTCHC, FORCE, SIGN, NEED, STALL };  // as in Rims::numbers
    static const std::vector<Row> R = {
        {"Set up step by step", ALL, 0}, {"Steering", AXIS, Rims::RF_STEER}, {"Gas", AXIS, Rims::RF_GAS}, {"Brake", AXIS, Rims::RF_BRAKE}, {"Clutch", AXIS, Rims::RF_CLUTCH}, {"Handbrake", AXIS, Rims::RF_HAND},
        {"Gear up", BUTTON, Rims::RF_UP}, {"Gear down", BUTTON, Rims::RF_DOWN}, {"Gear lever", GEARS, 0},
        {"The wheel turns, end to end", NUMBER, TURNS}, {"Full lock of the car at", NUMBER, LOCK}, {"Play around the middle", NUMBER, DEAD}, {"Pedals begin at", NUMBER, SLACK},
        {"Gas pedal", NUMBER, GASC}, {"Brake pedal", NUMBER, BRAKEC}, {"Clutch pedal", NUMBER, CLUTCHC},
        {"Force", NUMBER, FORCE}, {"Try the force", TRY, 0},
        {"Gearbox", BOX, 0}, {"Lever needs the clutch", NUMBER, NEED}, {"Engine can stall", NUMBER, STALL},
        {"Select", BUTTON, Rims::RF_OK}, {"Go back", BUTTON, Rims::RF_BACK}, {"Get in and out", BUTTON, Rims::RF_ENTER}, {"Horn", BUTTON, Rims::RF_HORN}, {"Camera", BUTTON, Rims::RF_CAM}, {"Look back", BUTTON, Rims::RF_LOOK},
        {"Map", BUTTON, Rims::RF_MAP}, {"Pause", BUTTON, Rims::RF_PAUSE}, {"Signal left", BUTTON, Rims::RF_LEFT}, {"Signal right", BUTTON, Rims::RF_RIGHT}, {"Radio", BUTTON, Rims::RF_RADIO}, {"Back on its wheels", BUTTON, Rims::RF_RESET},
        {"Start over", OVER, 0}};
    return R;
  }
  void open() { at = top = 0, sure = false, rims.tryNote.clear(); }
  void close() {
    if (rims.listen >= 0) rims.tryLast = false, rims.stopHearing();
    rims.tryT = -1;
  }
  static void click(float pitch = 1.8f) { snd.play(SX_CLICK, .35f, 0, pitch); }
  void change(const Row &r, int d) {
    if (r.kind == BOX) return sim.manual = !sim.manual, click();
    if (r.kind != NUMBER || !rims.cur) return;
    const auto q = Rims::numbers(*rims.cur)[r.a];
    const int step = q.hi > 1000 ? 30 : q.hi == 100 ? 5 : 1, was = *q.v;
    *q.v = q.hi <= 3 ? (*q.v + d + q.hi + 1) % (q.hi + 1) : std::max(q.lo, std::min(q.hi, *q.v + d * step));
    if (*q.v != was) rims.changed(), click(d > 0 ? 1.8f : 1.5f);
  }
  void go(const Row &r) {
    if (r.kind == NUMBER || r.kind == BOX) return change(r, 1);
    if (r.kind == ALL) rims.tryLast = true, rims.hearFor({Rims::RF_STEER, Rims::RF_GAS, Rims::RF_BRAKE, Rims::RF_CLUTCH, Rims::RF_HAND, Rims::RF_UP, Rims::RF_DOWN});
    if (r.kind == AXIS || r.kind == BUTTON) rims.hearFor({r.a});
    if (r.kind == GEARS) rims.hearFor({Rims::RF_R, Rims::RF_1, Rims::RF_2, Rims::RF_3, Rims::RF_4, Rims::RF_5, Rims::RF_6, Rims::RF_7});
    if (r.kind == TRY) rims.tryForce();
    if (r.kind == OVER) {
      if (sure) rims.startOver();
      sure = !sure;
    }
    click();
  }
  // True when the page is done with.
  bool steer(int dx, int dy, bool ok, bool esc, int hit, int over, bool less) {
    if (rims.listen >= 0) {
      if (!rims.n || esc) rims.tryLast = false, rims.stopHearing(), click(1.3f);
      else if (ok) rims.skip(), click();
      return false;
    }
    if (esc) return true;
    if (!rims.n) return false;
    const auto &R = rows();
    const int N = (int)R.size(), was = at;
    if (dy) at = (at + dy + N) % N, click();
    if (over >= 0 && over < N) at = over;
    if (hit >= 0 && hit < N) at = hit;
    if (at != was) sure = false;
    if (dx) change(R[at], dx);
    else if (hit >= 0 && (R[at].kind == NUMBER || R[at].kind == BOX)) change(R[at], less ? -1 : 1);
    else if (ok || hit >= 0) go(R[at]);
    if (dy || dx) top = std::max(at - shown + 1, std::min(top, at));
    return false;
  }
  std::string value(const Row &r) const {
    static const char *CURVE[] = {"EVEN", "SOFT AT FIRST", "SOFTER", "QUICK AT FIRST"};
    if (r.kind == BOX) return sim.on ? sim.manual ? "MANUAL" : "AUTOMATIC" : "ARCADE: AUTOMATIC";
    if (r.kind == ALL) return "ENTER";
    if (r.kind == OVER) return sure ? "SURE?" : "ENTER";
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
  template <class Spot> void draw(float x, float y, float w, float h, Spot spot) {
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "WHEEL AND PEDALS");
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    if (!rims.n) {
      ink.fit(FN_BODY, 21, x + 28, y + 100, C(Ink::PAPER), "No steering wheel found. Plug it in, with its power supply, and it shows up here.", w - 56);
#ifndef __linux__
      ink.fit(FN_BODY, 18, x + 28, y + 134, C(Ink::PAPER, .8f), "So far the game reads steering wheels on Linux only.", w - 56);
#else
      if (*platPadNote()) ink.fit(FN_BODY, 18, x + 28, y + 134, C(Ink::PAPER, .8f), platPadNote(), w - 56);
#endif
      return;
    }
    std::string who;
    for (int i = 0; i < rims.n; i++) who += (i ? ",  " : "") + std::string(rims.dev[i].name);
    ink.fit(FN_BODY, 16, x + 28, y + 76, C(Ink::PAPER, .8f), who, w - 56);
    const auto &R = rows();
    const float rh = 33, y0 = y + 108, vw = 260, vx = x + w - vw - 30;
    half = vx + vw * .5f;
    shown = std::max(4, std::min((int)R.size(), (int)((h - 146) / rh)));
    top = std::max(0, std::min(top, (int)R.size() - shown));
    const bool asks = rims.listen >= 0;
    for (int i = top; i < top + shown; i++) {
      const Row &r = R[i];
      const float yy = y0 + (i - top) * rh;
      const bool on = i == at && !asks;
      if (on) ink.box(x + 18, yy - rh * .5f + 1.5f, w - 36, rh - 3, 8, C(0x34313b));
      ink.fit(FN_BODY, 20, x + 30, yy, C(Ink::PAPER, asks ? .5f : 1), r.name, w - vw - 80);
      ink.box(vx, yy - 13, vw, 26, 6, C(on ? Ink::CAB : 0x24222a));
      const std::string v = value(r);
      if (r.kind == AXIS && v.empty()) {
        ink.box(vx + 12, yy - 4, vw - 24, 8, 3, C(0x45414e));
        const float m = vx + vw * .5f, l = vw * .5f - 12;
        if (r.a == Rims::RF_STEER) {
          const float s = rims.steer() * l;
          ink.box(std::min(m, m + s), yy - 4, std::max(2.f, fabsf(s)), 8, 2, C(on ? Ink::NIGHT : Ink::GO));
        } else if (const float p = rims.pedal(r.a); p > .005f)
          ink.box(vx + 12, yy - 4, p * (vw - 24), 8, 2, C(on ? Ink::NIGHT : Ink::GO));
      } else {
        const bool lit = r.kind == BUTTON && rims.down(r.a);
        ink.fit(FN_CAPS, 16, vx + vw * .5f, yy + .5f, C(on ? Ink::NIGHT : lit ? Ink::GO : Ink::PAPER), v, vw - 50, 0);
        if (r.kind == NUMBER || r.kind == BOX)
          for (float s : {-1.f, 1.f}) ink.icon(IC_CHEV, vx + vw * .5f + s * (vw * .5f - 14), yy, 11, C(on ? Ink::NIGHT : Ink::DUST), Ink::Fx(), s * PI / 2);
      }
      if (!asks) spot(x + 18, yy - rh * .5f, w - 36, rh, i);
    }
    const float by = y0 + shown * rh - rh * .5f + 14;
    if (top > 0) ink.icon(IC_CHEV, x + w * .5f, y + 78, 13, C(Ink::DUST));
    if (top + shown < (int)R.size()) ink.icon(IC_CHEV, x + w * .5f, by, 13, C(Ink::DUST), Ink::Fx(), PI);
    if (!rims.tryNote.empty()) ink.fit(FN_BODY, 17, x + 30, by, C(Ink::CAB), rims.tryNote, w * .5f - 60);
    if (!asks) return;
    const float ph = 150, py = y + h * .5f - ph * .5f;
    ink.plate(x + 40, py, w - 80, ph, .97f, 10);
    ink.fit(FN_STEN, 30, x + w * .5f, py + 52, C(Ink::CAB), rims.ask(), w - 130, 0);
    ink.fit(FN_BODY, 18, x + w * .5f, py + 104, C(Ink::PAPER), rims.listen == Rims::RF_STEER ? "Slowly, as far as it goes. ESC to stop" : "ENTER if there is none, ESC to stop", w - 130, 0);
  }
};
static WheelPage wheelPage;
