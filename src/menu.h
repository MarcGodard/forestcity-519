// Shared by the title and pause pages. The mouse sees only what the last picture showed.
namespace Menu {
struct Spot {
  float x, y, w, h;
  int id;
};
static std::vector<Spot> spots;
static void spot(float x, float y, float w, float h, int id) {
  if (id >= 0) spots.push_back({x, y, w, h, id});
}
static int hit(vec2 p) {
  for (auto &s : spots)
    if (p.x >= s.x && p.x < s.x + s.w && p.y >= s.y && p.y < s.y + s.h) return s.id;
  return -1;
}
static void item(float x, float y, float w, float h, int id) { spot(x, y, w, h, 400 + id); }

constexpr unsigned MINT = 0xa8debf, DARK = 0x062c23, WHITE = 0xf6faf7, SOFT = 0xc4d9d1, CORAL = 0xff9787, AMBER = 0xffb81c;
enum Style { ACTION, STEP, DANGER, UPDATE };

static float valueWidth(float w) { return std::min(250.f, w * .55f); }
static float valueLeft(float x, float w) { return x + w - valueWidth(w) - 6; }

static int direction(int id, float x) {
  for (auto &s : spots)
    if (s.id == id && x < valueLeft(s.x, s.w) + valueWidth(s.w) * .5f) return -1;
  return 1;
}

static void row(int id, float x, float y, float w, float h, bool on, const std::string &name,
                const std::string &value = "", Style style = ACTION, float size = 20, bool parent = false) {
  const bool fresh = style == UPDATE;
  const vec4 fg = Ink::C(on || fresh ? DARK : style == DANGER ? CORAL : WHITE);
  const vec4 sub = on || fresh ? fg : Ink::C(SOFT);
  const float mid = y + h * .5f;
  spot(x, y, w, h, id);
  if (fresh && (on || parent)) ink.box(x - 3, y - 3, w + 6, h + 6, 9, Ink::C(WHITE, on ? 1 : .65f));
  ink.box(x, y, w, h, 6, fresh ? Ink::C(AMBER) : on ? Ink::C(MINT) : Ink::C(0x10382e, .94f),
          {0, 0, 0, -1}, parent && !fresh ? 2 : 0, Ink::C(MINT));
  if (style == DANGER) ink.box(x + 5, y + 7, 4, h - 14, 2, Ink::C(on ? 0x992f25 : CORAL));
  float room = w - 32;
  if (style == STEP) {
    const float l = valueLeft(x, w), sw = valueWidth(w);
    room = l - x - 24;
    ink.box(l, y + 4, sw, h - 8, 4, Ink::C(on ? DARK : WHITE, .09f));
    ink.fit(FN_BODY, 18, l + sw * .5f, mid, fg, value, sw - 56, 0);
    for (float d : {-1.f, 1.f})
      ink.icon(IC_CHEV, l + sw * .5f + d * (sw * .5f - 16), mid, 14, sub, Ink::Fx(), d * PI / 2);
  } else if (!value.empty()) {
    room = std::min(ink.width(FN_CAPS, size, name), (w - 48) * .55f);
    ink.fit(FN_BODY, 18, x + w - 16, mid, sub, value, w - room - 48, 1);
  }
  ink.fit(FN_CAPS, size, x + 16, mid, fg, name, room);
}

// Leave the rest of the row for individual swatches or slider steps.
static vec4 rail(int id, float x, float y, float w, float h, bool on, const char *name, float start) {
  row(-1, x, y, w, h, on, "");
  spot(x, y, start - x, h, id);
  const auto fg = Ink::C(on ? DARK : WHITE);
  ink.fit(FN_CAPS, 20, x + 16, y + h * .5f, fg, name, start - x - 24);
  return fg;
}

static void heading(float x, float y, float w, const std::string &name, float reserve = 0) {
  ink.fit(FN_CAPS, 26, x + 24, y + 32, Ink::C(MINT), name, w - 164 - reserve);
  ink.box(x + 18, y + 59, w - 36, 1, 0, Ink::C(MINT, .4f));
}

static void tab(int id, float x, float y, float w, float h, bool on, const char *name, bool parent = false) {
  row(id, x, y, w, h, on, "", "", ACTION, 18, parent);
  ink.fit(FN_CAPS, 18, x + w * .5f, y + h * .5f, Ink::C(on ? DARK : WHITE), name, w - 10, 0);
}

static void tabs(float x, float y, float w, bool second, const char *a, const char *b) {
  const float step = std::min(143.f, (w - 366) * .5f);
  for (int i = 0; i < 2; i++)
    tab(101 + i, x + w - 116 - (2 - i) * step, y + 13, step - 5, 38, i == second, i ? b : a);
}

static void back(float x, float y, float w, const char *label = "Back") {
  const float ex = x + w - 106;
  ink.box(ex, y + 13, 88, 38, 6, Ink::C(MINT, .13f));
  ink.key(ex + 9, y + 32, "ESC", 12);
  ink.text(FN_BODY, 16, ex + 48, y + 32, Ink::C(WHITE), label);
  spot(ex, y + 13, 88, 38, 99);
}

static float lines(float x, float y, const std::vector<std::string> &body, unsigned colour, float size) {
  const float step = size + 6;
  for (auto &l : body) ink.text(FN_BODY, size, x + 24, y + step * .5f, Ink::C(colour), l), y += step;
  return y;
}

static float text(float x, float y, float w, const std::string &s, unsigned colour = WHITE) {
  return lines(x, y, ink.fold(FN_BODY, 18, s, w - 48), colour, 18);
}

// Keep the choice in view as both the list and the available room can change.
static int scroll[2];
static int window(float x, float y, float &w, float h, int count, int at, int &top, float step) {
  const int shown = std::min(count, std::max(1, (int)((h + 5) / step)));
  if (!shown) return top = 0;
  const int focus = at;
  at = std::clamp(at, 0, count - 1);
  top = std::clamp(top, std::max(0, at + 1 - shown), std::min(at, count - shown));
  if (shown < count) {
    scroll[0] = top - 1 - focus;
    scroll[1] = top + shown - focus;
    w -= 40;
    const float cx = x + w + 24, end = y + shown * step - 5;
    const float button = std::min(34.f, (end - y) * .5f);
    for (int i : {0, 1}) {
      const float cy = i ? end - button * .5f : y + button * .5f;
      const bool more = i ? top + shown < count : top > 0;
      ink.icon(IC_CHEV, cx, cy, 18, Ink::C(MINT, more ? 1 : .25f), Ink::Fx(), i ? PI : 0);
      if (more) spot(cx - 16, cy - button * .5f, 32, button, 97 + i);
    }
    const float unit = (end - y - 68) / count;
    if (unit > 0) {
      ink.box(cx - 2, y + 34, 4, count * unit, 2, Ink::C(MINT, .18f));
      ink.box(cx - 2, y + 34 + top * unit, 4, shown * unit, 2, Ink::C(MINT));
    }
  }
  return top + shown;
}
}
