// macOS GameController controller layer (was src/pad_mac.h, included by
// window_mac.h).
#include "game_headers.h"
// Minimal Objective-C runtime helpers (internal linkage, shared shape with
// window_mac.cpp).
template <class Ret, class... A> static Ret msg(id o, const char *s, A... a) {
  return ((Ret (*)(id, SEL, A...))objc_msgSend)(o, sel_registerName(s), a...);
}
static id cls(const char *n) { return (id)objc_getClass(n); }
static bool can(id o, const char *s) {
  return o && msg<signed char>(o, "respondsToSelector:", sel_registerName(s));
}

// Game controllers on the Mac: the GameController framework, spoken to through
// the Objective-C runtime like the window, and loaded when the game runs, so
// that nothing is added to the compiler's command line. It knows Xbox,
// PlayStation and Switch pads by cable and Bluetooth. Included by window_mac.h,
// which has msg().
static bool padTesting = false, padPlugged = false;
static PlatPad padFake;
static int padCount = 0;
static void padPress(PlatPad &p, uint32_t down) {
  p.hit |= down & ~p.down, p.down = down;
}
int platPads(PlatPad *out, int most) {
  if (padTesting) {
    if (padPlugged && most)
      out[0] = padFake, padFake.hit = 0;
    return padPlugged && most;
  }
  static const id GC =
      dlopen(
          "/System/Library/Frameworks/GameController.framework/GameController",
          RTLD_LAZY)
          ? cls("GCController")
          : nullptr;
  static std::map<id, PlatPad> known;
  if (!GC)
    return 0;
  std::map<id, PlatPad> now;
  const id all = msg<id>(GC, "controllers");
  const unsigned long count = all ? msg<unsigned long>(all, "count") : 0;
  int n = 0;
  for (unsigned long i = 0; i < count; i++) {
    const id c = msg<id>(all, "objectAtIndex:", i),
             g = msg<id>(c, "extendedGamepad");
    if (!g)
      continue; // a remote control
    const auto old = known.find(c);
    const bool fresh = old == known.end();
    PlatPad p = fresh ? PlatPad() : old->second;
    auto part = [&](id o, const char *what) {
      return can(o, what) ? msg<id>(o, what) : nullptr;
    }; // some came with later systems, some pads lack some
    if (fresh) {
      p.id = ++padCount;
      const id name = msg<id>(c, "vendorName"),
               kind = part(c, "productCategory");
      const char *a = name ? msg<const char *>(name, "UTF8String") : nullptr,
                 *b = kind ? msg<const char *>(kind, "UTF8String") : nullptr;
      snprintf(p.name, sizeof p.name, "%s",
               a && *a   ? a
               : b && *b ? b
                         : "Controller");
      const std::string s = std::string(a ? a : "") + " " + (b ? b : "");
      auto in = [&](const char *w) { return s.find(w) != std::string::npos; };
      p.make = in("DualS") || in("DUALSHOCK") || in("PlayStation") ? PAD_SONY
               : in("Switch") || in("Nintendo") || in("Joy-Con") ? PAD_NINTENDO
                                                                 : PAD_XBOX;
      for (const char *w :
           {"buttonMenu", "buttonOptions"}) // or the system takes pictures of
                                            // the screen when it is held
        if (const id q = part(g, w);
            q && can(q, "setPreferredSystemGestureState:"))
          msg<void>(q, "setPreferredSystemGestureState:", (long)2);
      fprintf(stderr, "controller: %s\n", p.name);
    }
    uint32_t down = 0;
    auto button = [&](id q, int b) {
      if (q && msg<signed char>(q, "isPressed"))
        down |= 1u << b;
    };
    auto pull = [&](const char *w, int b) {
      const id q = msg<id>(g, w);
      const float v = q ? msg<float>(q, "value") : 0;
      if (v > (p.down >> b & 1 ? .15f : .3f))
        down |= 1u << b;
      return v;
    };
    auto axis = [&](id stick, const char *w) {
      const id q = stick ? msg<id>(stick, w) : nullptr;
      return q ? msg<float>(q, "value") : 0.f;
    };
    const id l = msg<id>(g, "leftThumbstick"),
             r = msg<id>(g, "rightThumbstick"), cross = msg<id>(g, "dpad");
    p.lx = axis(l, "xAxis"), p.ly = axis(l, "yAxis"), p.rx = axis(r, "xAxis"),
    p.ry = axis(r, "yAxis");
    p.lt = pull("leftTrigger", PB_LT), p.rt = pull("rightTrigger", PB_RT);
    static const std::pair<const char *, int> B[] = {
        {"buttonA", PB_A},
        {"buttonB", PB_B},
        {"buttonX", PB_X},
        {"buttonY", PB_Y},
        {"leftShoulder", PB_LB},
        {"rightShoulder", PB_RB},
        {"buttonOptions", PB_VIEW},
        {"buttonMenu", PB_MENU},
        {"leftThumbstickButton", PB_L3},
        {"rightThumbstickButton", PB_R3}};
    for (auto &q : B)
      button(part(g, q.first), q.second);
    static const std::pair<const char *, int> D[] = {{"up", PB_UP},
                                                     {"down", PB_DOWN},
                                                     {"left", PB_LEFT},
                                                     {"right", PB_RIGHT}};
    for (auto &q : D)
      button(part(cross, q.first), q.second);
    if (p.make == PAD_NINTENDO) { // the framework goes by the letters here, we
                                  // by the place
      const uint32_t a = down >> PB_A & 1, b = down >> PB_B & 1,
                     x = down >> PB_X & 1, y = down >> PB_Y & 1;
      down = (down & ~(1u << PB_A | 1u << PB_B | 1u << PB_X | 1u << PB_Y)) |
             b << PB_A | a << PB_B | y << PB_X | x << PB_Y;
    }
    padPress(p, down);
    if (fresh)
      p.hit = 0;
    if (n < most)
      out[n++] = p, p.hit = 0;
    now[c] = p;
  }
  for (auto &q : known)
    if (!now.count(q.first))
      fprintf(stderr, "controller gone: %s\n", q.second.name);
  known.swap(now);
  return n;
}
const char *platPadNote() { return ""; }
bool platPadTest(const PlatPad *p) { // in memory only
  padTesting = true, padPlugged = p;
  if (p) {
    const PlatPad was = padFake;
    padFake = *p, padFake.id = was.id ? was.id : ++padCount,
    padFake.down = was.down, padFake.hit = was.hit;
    snprintf(padFake.name, sizeof padFake.name, "Forest City test pad");
    padPress(padFake, p->down | (p->lt > .3f ? 1u << PB_LT : 0) |
                          (p->rt > .3f ? 1u << PB_RT : 0));
  }
  return true;
}
int platRims(PlatRim *, int) { return 0; } // wheels: not read here yet
void platForce(int, float, float) {}
bool platRimTest(const PlatRim *) { return false; }
float platRimSeen(int *sent) {
  if (sent)
    *sent = 0;
  return 0;
}
void platRumble(int, float, float) {}
void platStill() {}
