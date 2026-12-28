#pragma once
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
  static vec4 C(unsigned h, float a = 1);
  int at = 0, top = 0, shown = 12;
  float half = 0; // left of it a click means less
  bool sure = false;
  static const std::vector<Row> &rows();

  void open();
  void close();

  static void click(float pitch = 1.8f);
  void change(const Row &r, int d);

  void go(const Row &r);

  // True when the page is done with.
  bool steer(int dx, int dy, bool ok, bool esc, int hit, int over, bool less);

  std::string value(const Row &r) const;

  template <class Spot>
  void draw(float x, float y, float w, float h, Spot spot) {
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "WHEEL AND PEDALS");
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    if (!rims.n) {
      ink.fit(FN_BODY, 21, x + 28, y + 100, C(Ink::PAPER),
              "No steering wheel found. Plug it in, with its power supply, and "
              "it shows up here.",
              w - 56);
#ifndef __linux__
      ink.fit(FN_BODY, 18, x + 28, y + 134, C(Ink::PAPER, .8f),
              "So far the game reads steering wheels on Linux only.", w - 56);
#else
      if (*platPadNote())
        ink.fit(FN_BODY, 18, x + 28, y + 134, C(Ink::PAPER, .8f), platPadNote(),
                w - 56);
#endif
      return;
    }
    std::string who;
    for (int i = 0; i < rims.n; i++)
      who += (i ? ",  " : "") + std::string(rims.dev[i].name);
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
      if (on)
        ink.box(x + 18, yy - rh * .5f + 1.5f, w - 36, rh - 3, 8, C(0x34313b));
      ink.fit(FN_BODY, 20, x + 30, yy, C(Ink::PAPER, asks ? .5f : 1), r.name,
              w - vw - 80);
      ink.box(vx, yy - 13, vw, 26, 6, C(on ? Ink::CAB : 0x24222a));
      const std::string v = value(r);
      if (r.kind == AXIS && v.empty()) {
        ink.box(vx + 12, yy - 4, vw - 24, 8, 3, C(0x45414e));
        const float m = vx + vw * .5f, l = vw * .5f - 12;
        if (r.a == Rims::RF_STEER) {
          const float s = rims.steer() * l;
          ink.box(std::min(m, m + s), yy - 4, std::max(2.f, fabsf(s)), 8, 2,
                  C(on ? Ink::NIGHT : Ink::GO));
        } else if (const float p = rims.pedal(r.a); p > .005f)
          ink.box(vx + 12, yy - 4, p * (vw - 24), 8, 2,
                  C(on ? Ink::NIGHT : Ink::GO));
      } else {
        const bool lit = r.kind == BUTTON && rims.down(r.a);
        ink.fit(FN_CAPS, 16, vx + vw * .5f, yy + .5f,
                C(on    ? Ink::NIGHT
                  : lit ? Ink::GO
                        : Ink::PAPER),
                v, vw - 50, 0);
        if (r.kind == NUMBER || r.kind == BOX)
          for (float s : {-1.f, 1.f})
            ink.icon(IC_CHEV, vx + vw * .5f + s * (vw * .5f - 14), yy, 11,
                     C(on ? Ink::NIGHT : Ink::DUST), Ink::Fx(), s * PI / 2);
      }
      if (!asks)
        spot(x + 18, yy - rh * .5f, w - 36, rh, i);
    }
    const float by = y0 + shown * rh - rh * .5f + 14;
    if (top > 0)
      ink.icon(IC_CHEV, x + w * .5f, y + 78, 13, C(Ink::DUST));
    if (top + shown < (int)R.size())
      ink.icon(IC_CHEV, x + w * .5f, by, 13, C(Ink::DUST), Ink::Fx(), PI);
    if (!rims.tryNote.empty())
      ink.fit(FN_BODY, 17, x + 30, by, C(Ink::CAB), rims.tryNote, w * .5f - 60);
    if (!asks)
      return;
    const float ph = 150, py = y + h * .5f - ph * .5f;
    ink.plate(x + 40, py, w - 80, ph, .97f, 10);
    ink.fit(FN_STEN, 30, x + w * .5f, py + 52, C(Ink::CAB), rims.ask(), w - 130,
            0);
    ink.fit(FN_BODY, 18, x + w * .5f, py + 104, C(Ink::PAPER),
            rims.listen == Rims::RF_STEER
                ? "Slowly, as far as it goes. ESC to stop"
                : "ENTER if there is none, ESC to stop",
            w - 130, 0);
  }
};
extern WheelPage wheelPage;
