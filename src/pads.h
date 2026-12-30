// ============================================================================
//  CONTROLLERS
//     What the buttons and sticks of a pad do, by what the player is doing,
//     and which button stands for a key when the screen speaks of one. The
//     devices themselves are found by the platform (plat_pad.h). A pad works
//     beside the keys: whatever was touched last has the word.
// ============================================================================

struct Pads {
  // The first nine in the order of Guide in hud.h.
  enum Ctx { FOOT, BOARD, BMX, MOTO, CAR, TANK, FLY, SWIM, TAPE, MENU, CHART, CASINO, CTX_N };
  enum { VIEW = 32, LB = 64, AIR = 128, BTN = 31 };  // with a rule: only while View or LB is held, only off the ground
  struct Where {
    int ctx = MENU;
    bool phone = false, cabinet = false;
    bool air = false, loose = false, bumper = false, plane = false, person = false, gears = false;  // gears: LB and RB change them, else LB takes out the phone. person: bumpers switch tabs. loose: off the ground or on one wheel or a rail, where the stick balances. bumper: one to hold on to.
  };
  struct Rule {
    int b;
    int8_t key, also = -1;
  };
  static const std::vector<Rule> &rules(int ctx) {
    static const std::vector<Rule> TRICKS = {{PB_A, K_OLLIE}, {PB_X, K_KICK}, {PB_B, K_HEEL}, {PB_RB, K_MANUAL}, {LB | PB_X, K_SHOVE}, {LB | PB_B, K_TRE}, {LB | PB_Y, K_HARD},
                                             {LB | PB_A, K_IMP}, {AIR | PB_RT, K_INDY}, {AIR | PB_LT, K_METHOD}, {PB_RT, K_UP}, {PB_LT, K_DOWN}, {PB_Y, K_ENTER}};
    static const auto with = [](std::vector<Rule> o, bool tricks, bool game) {
      if (tricks) o.insert(o.end(), TRICKS.begin(), TRICKS.end());
      if (game)
        for (const Rule &q : {Rule{VIEW | PB_A, K_HELP}, {VIEW | PB_B, K_RESET}, {VIEW | PB_X, K_CLIP}, {VIEW | PB_Y, K_REPLAY}, {VIEW | PB_LB, K_T}, {VIEW | PB_MENU, K_WRONG}, {PB_MENU, K_PAUSE}, {PB_UP, K_CAM}, {PB_R3, K_V}}) o.push_back(q);
      return o;
    };
    static const std::vector<Rule> S[CTX_N] = {
        with({{PB_A, K_OLLIE}, {PB_B, K_X}, {PB_X, K_ACT}, {PB_Y, K_ENTER}, {PB_LB, K_MANUAL}, {PB_RB, K_HEEL}, {PB_RT, K_FIRE, K_KICK}, {PB_LT, K_Q, K_AIM}, {PB_DOWN, K_BOARD}, {PB_LEFT, K_T}, {PB_RIGHT, K_HARD}}, false, true),
        with({{PB_DOWN, K_BOARD}, {PB_LEFT, K_ACT}, {PB_RIGHT, K_T}}, true, true),
        with({{PB_L3, K_HORN}, {PB_LEFT, K_ACT}, {PB_RIGHT, K_T}, {PB_DOWN, K_BOARD}, {LB | PB_RB, K_X}}, true, true),
        with({{PB_L3, K_HORN}, {PB_LEFT, K_ACT}, {PB_RIGHT, K_T}, {PB_DOWN, K_MUSIC}}, true, true),
        with({{PB_A, K_OLLIE}, {PB_X, K_ACT}, {PB_Y, K_ENTER}, {PB_B, K_HORN}, {PB_LB, K_X}, {PB_RB, K_MANUAL}, {PB_LEFT, K_FIRE}, {PB_RIGHT, K_AIM}, {PB_DOWN, K_MUSIC}, {PB_RT, K_UP}, {PB_LT, K_DOWN}}, false, true),
        with({{PB_A, K_OLLIE}, {PB_X, K_ACT}, {PB_Y, K_ENTER}, {PB_B, K_HORN}, {PB_RB, K_FIRE}, {PB_DOWN, K_MUSIC}, {PB_RT, K_UP}, {PB_LT, K_DOWN}}, false, true),
        with({{PB_A, K_OLLIE}, {PB_B, K_MANUAL}, {PB_X, K_ACT}, {PB_Y, K_ENTER}, {PB_DOWN, K_MUSIC}}, false, true),
        with({{PB_A, K_OLLIE}, {PB_LB, K_MANUAL}, {PB_Y, K_ENTER}}, false, true),
        {{PB_Y, K_REPLAY}, {PB_X, K_CLIP}, {PB_A, K_OLLIE}, {PB_B, K_PAUSE}, {PB_MENU, K_PAUSE}, {PB_DOWN, K_MUSIC}, {VIEW | PB_A, K_HELP}},
        {{PB_A, K_OK}, {PB_B, K_PAUSE}, {PB_MENU, K_PAUSE}, {PB_VIEW, K_PAUSE}, {PB_UP, K_UP}, {PB_DOWN, K_DOWN}, {PB_LEFT, K_LEFT}, {PB_RIGHT, K_RIGHT}, {PB_LB, K_LEFT}, {PB_RB, K_RIGHT}},
        {{PB_A, K_OK}, {PB_B, K_METHOD}, {PB_MENU, K_METHOD}, {PB_VIEW, K_METHOD}, {PB_X, K_HORN}, {PB_Y, K_RESET}, {PB_LB, K_T}, {PB_RB, K_HARD}, {PB_RT, K_ACT}, {PB_LT, K_Q}, {PB_UP, K_UP}, {PB_DOWN, K_DOWN}, {PB_LEFT, K_LEFT}, {PB_RIGHT, K_RIGHT}},
        {{PB_A, K_ACT}, {PB_B, K_ENTER}, {PB_X, K_T}, {PB_Y, K_Q}, {PB_UP, K_UP}, {PB_DOWN, K_DOWN}, {PB_LEFT, K_LEFT}, {PB_RIGHT, K_RIGHT}, {PB_MENU, K_PAUSE}, {VIEW | PB_A, K_HELP}}};
    return S[ctx];
  }
  static bool arrow(int k) { return k >= K_UP && k <= K_RIGHT; }
  static bool stickKeys(int ctx) { return ctx != CAR && ctx != TANK && ctx != FLY && ctx != TAPE && ctx != CHART; }  // the left stick presses W A S D as well: there it steers and nothing else

  bool on = false;     // a pad was touched last: the screen shows its buttons
  int make = PAD_XBOX;
  Where at;            // what he is doing
  std::string said;    // plugged in, pulled out, for the screen
  float saidT = 0;
  PlatPad p;           // the one in use

  // One picture's worth. want: the game's keys the pad holds down. here: the window is in front. Returns true when the player has touched it.
  bool step(Input &in, bool *want, float dt, const Where &w, bool here, bool *lost, const PlatPad *script = nullptr) {
    PlatPad all[4];
    if (script) return all[0] = *script, readPads(in, want, dt, w, here, lost, all, 1);
    return readPads(in, want, dt, w, here, lost, all, platPads(all, 4));
  }
  bool readPads(Input &in, bool *want, float dt, const Where &w, bool here, bool *lost, PlatPad *all, int n) {
    saidT = std::max(0.f, saidT - dt), mouseD = std::max(0.f, mouseD - 60 * dt);
    in.still();
    at = w;
    const auto label = [](const PlatPad &q) { return std::string(*q.name ? q.name : "Controller"); };
    bool mine = false;
    for (int i = 0; i < n; i++) mine |= all[i].id == p.id;
    if (p.id && !mine) {
      tell(label(p) + " is gone");
      *lost = on;
      p = PlatPad(), on = false, letGo();
    }
    for (int i = 0; i < n; i++)
      if (all[i].id > newest) newest = all[i].id, tell(label(all[i]) + " is ready");
    bool touched = false;
    std::stable_sort(all, all + n, [&](const PlatPad &a, const PlatPad &b) { return a.id == p.id && b.id != p.id; });  // the one in use first: a tool may show the same pad twice
    for (int i = 0; i < n; i++) {
      const PlatPad &q = all[i];
      const bool busy = q.hit || len(vec2{q.lx, q.ly}) > .4f || len(vec2{q.rx, q.ry}) > .4f || q.lt > .3f || q.rt > .3f;
      if (q.id != p.id && !(busy && here)) continue;
      if (q.id != p.id) letGo();
      p = q, make = q.make, touched = busy;
      if (busy) break;
    }
    if (!here) {
      letGo();
      stale = ~0u;
      return false;
    }
    stale &= p.down, p.down &= ~stale, p.hit &= ~stale;  // held since before he came back: does not count
    if (touched) on = true;
    if (!on) return false;
    const uint32_t now = p.down | p.hit;
    const vec2 l = zone(p.lx, p.ly), r = zone(p.rx, p.ry);
    const int c = w.ctx;
    const bool play = c <= SWIM, tricks = c == BOARD || c == BMX || c == MOTO;
    in.pad = true;
    in.lx = l.x, in.ly = l.y;
    if ((c >= BMX && c <= FLY) || w.person) {
      in.steer = sgn(l.x) * powf(fabsf(l.x), 1.4f);  // finer about the middle
      in.gas = sat((p.rt - .04f) / .94f), in.brake = sat((p.lt - .04f) / .94f);
    }
    if (play || w.person) in.mx += r.x * fabsf(r.x) * 850 * dt, in.my -= r.y * fabsf(r.y) * 560 * dt;

    // Buttons. What one means is settled when it goes down and stays so until it comes up, whatever happens to him in between.
    const bool view = p.down >> PB_VIEW & 1, mod = tricks && p.down >> PB_LB & 1;
    if (p.hit) alone = play && p.hit == 1u << PB_VIEW;
    for (int b = 0; b < PB_N; b++) {
      Latch &q = latch[b];
      if (p.hit >> b & 1) {
        q = Latch();
        if (c == FOOT && b == PB_RIGHT && !view) q.key = weapon();
        if ((c == FOOT || c == SWIM) && b == PB_L3) run = !run;
        if (c == BOARD && w.bumper && b == PB_X) q.key = K_ACT;
        if (c == CAR && b == PB_LB && !view && !w.gears) q.key = K_T;
        if (w.person && (b == PB_LB || b == PB_RB)) q.key = b == PB_LB ? K_Q : K_T;
        if (w.phone && !view) {
          if (b == PB_UP || b == PB_DOWN || b == PB_LEFT || b == PB_RIGHT) q.key = b == PB_UP ? K_NAVU : b == PB_DOWN ? K_NAVD : b == PB_LEFT ? K_NAVL : K_NAVR;
          if (b == PB_A || b == PB_X) q.key = K_ACT;
          if (b == PB_B) q.key = K_BACK;
        }
        const int layer = view && (c <= TAPE || c == CASINO) && b != PB_VIEW ? VIEW : mod && b != PB_LB ? LB : 0;
        for (int pass = layer == LB ? 0 : 1; pass < 2 && q.key < 0; pass++)  // a button without a second meaning keeps its first
          for (const Rule &u : rules(c))
            if ((u.b & BTN) == b && (u.b & (VIEW | LB)) == (pass ? layer & VIEW : LB) && (!(u.b & AIR) || w.air) && !(arrow(u.key) && (b == PB_LT || b == PB_RT))) {
              q.key = u.key, q.also = u.also;
              break;
            }
      }
      if (now >> b & 1) {
        if (q.key >= 0) want[q.key] = true;
        if (q.also >= 0) want[q.also] = true;
      } else
        q = Latch();
    }
    if (alone && !view) {
      want[K_METHOD] = play;  // on letting go, since View with another button is something else
      alone = false;
    }
    if (len(l) < .3f || (c != FOOT && c != SWIM)) run = false;
    if (run) want[K_MANUAL] = true;
    if (!w.loose && !view)  // pedals work by how far they are down, not by when they were pressed. Off balance W and S belong to the stick alone
      for (const Rule &u : rules(c))
        if (arrow(u.key) && !(u.b & ~BTN) && ((u.b == PB_RT && p.rt > .3f) || (u.b == PB_LT && p.lt > .3f))) want[u.key] = true;
    if (stickKeys(c)) {
      const bool ways = (c != BMX && c != MOTO) || w.loose;
      const float v[4] = {ways ? l.y : 0, ways ? -l.y : 0, -l.x, l.x};
      for (int k = 0; k < 4; k++) {
        leans[k] = v[k] > (leans[k] ? .35f : .5f);
        if (leans[k]) want[K_UP + k] = true;
      }
    }
    if (w.cabinet) heldT = 0;  // A held direction steers continuously.
    else if (c == MENU || c == CASINO) {  // held: one step after the other
      if (fabsf(l.x) > fabsf(l.y)) want[K_UP] = want[K_UP] && p.down >> PB_UP & 1, want[K_DOWN] = want[K_DOWN] && p.down >> PB_DOWN & 1;
      else if (len(l) > 0) want[K_LEFT] = want[K_LEFT] && p.down >> PB_LEFT & 1, want[K_RIGHT] = want[K_RIGHT] && p.down >> PB_RIGHT & 1;
      const bool any = want[K_UP] || want[K_DOWN] || want[K_LEFT] || want[K_RIGHT];
      heldT = any ? heldT + dt : 0;
      if (heldT > .42f) heldT -= .11f, want[K_UP] = want[K_DOWN] = want[K_LEFT] = want[K_RIGHT] = false;
    }
    return touched;
  }
  void keys() { on = false; }        // a key was pressed
  void mouse(float d) { if ((mouseD += d) > 24) on = false; }  // moved on purpose, not by a knock at the table
  void letGo() {
    for (Latch &q : latch) q = Latch();
    alone = run = false, heldT = 0;
    for (bool &q : leans) q = false;
  }

  // ---- which button stands for a key ----
  struct Cap {
    int b = -1, dirs = 0;  // a PadBtn, or STICK_L, STICK_R. dirs: 1 up, 2 down, 4 left, 8 right
  };
  enum { STICK_L = PB_N, STICK_R };
  int as = -1;           // the list on the screen is about this, not about what he is doing
  bool asAir = false, asPlane = false;
  static int keyOf(const std::string &s) {
    static const std::pair<const char *, int> k[] = {
        {"W", K_UP}, {"S", K_DOWN}, {"A", K_LEFT}, {"D", K_RIGHT}, {"SPACE", K_OLLIE}, {"J", K_KICK}, {"K", K_HEEL}, {"L", K_SHOVE}, {"U", K_TRE}, {"I", K_HARD}, {"O", K_IMP},
        {"N", K_INDY}, {"M", K_METHOD}, {"SHIFT", K_MANUAL}, {"Z", K_REPLAY}, {"C", K_CAM}, {"R", K_RESET}, {"B", K_MUSIC}, {"P", K_PAUSE}, {"ESC", K_PAUSE}, {"TAB", K_HELP}, {"F", K_ENTER},
        {"G", K_BOARD}, {"H", K_HORN}, {"E", K_ACT}, {"Q", K_Q}, {"X", K_X}, {"I", K_HARD}, {"V", K_V}, {"T", K_T}, {"Y", K_CLIP}, {"ENTER", K_OK}, {"0", K_WRONG}, {"1", K_1}};
    for (auto &q : k)
      if (s == q.first) return q.second;
    return -1;
  }
  // The buttons for a row of keys like "W A S D" or "SHIFT"; none when a pad has nothing for it.
  std::vector<Cap> caps(const std::string &row) const {
    std::vector<Cap> o;
    const int c = as >= 0 ? as : at.ctx;
    const bool air = (as >= 0 ? asAir : at.air) || row == "N M", loose = as >= 0 ? asAir : at.loose, plane = as >= 0 ? asPlane : at.plane;
    std::string w;
    if (row == "ARROWS") return {{PB_UP}, {PB_DOWN}, {PB_LEFT}, {PB_RIGHT}};
    if (row == "ZOOM") return {{PB_LT}, {PB_RT}};
    if (row == "ROUTES") return {{PB_LEFT}};
    if (row == "ROWS") return {{PB_UP}, {PB_DOWN}};  // the switches beside the map
    if (row == "WHEEL") return {{PB_RIGHT}};
    if (row == "B N" || row == "1 2 3 4") return o;  // stations and weapons one way only, which the rows for B and the wheel say already
    auto stick = [&](int s, int d) {
      for (Cap &q : o)
        if (q.b == s) return void(q.dirs |= d);
      o.push_back({s, d});
    };
    auto one = [&](const std::string &s) {
      if (s == "WASD") return stick(STICK_L, 15);
      if (s == "MOUSE") return stick(STICK_R, 15);
      if (s == "CLICK") {
        if (c == TANK) o.push_back({PB_RB});
        if (c == CAR) o.push_back({PB_LEFT}), o.push_back({PB_RIGHT});
        return;
      }
      const int k = keyOf(s);
      if (k < 0) return;
      if (as < 0 && at.phone && k == K_ACT) return o.push_back({PB_A});
      if (as < 0 && at.phone && k == K_T) return o.push_back({PB_B});
      if (k == K_METHOD && c <= SWIM && !air) return o.push_back({PB_VIEW});
      if (k == K_T && c == CAR && !at.gears) return o.push_back({PB_LB});
      if (k == K_ACT && c == BOARD && (at.bumper || as >= 0)) return o.push_back({PB_X});
      if (c == FLY) {
        if (k == K_OLLIE || k == K_MANUAL) return plane ? stick(STICK_L, k == K_OLLIE ? 2 : 1) : o.push_back({k == K_OLLIE ? PB_RT : PB_LT});
        if (plane && (k == K_UP || k == K_DOWN)) return o.push_back({k == K_UP ? PB_RT : PB_LT});
      }
      if (arrow(k) && c != TAPE && (k >= K_LEFT || c == FOOT || c == BOARD || c >= SWIM || c == FLY || loose)) return stick(STICK_L, 1 << k);
      for (const Rule &u : rules(c))
        if ((u.key == k || (u.also == k && c == FOOT)) && (!(u.b & AIR) || air)) {
          if (!o.empty() && o.back().b == (u.b & BTN)) return;  // P and ESC are one button
          if (u.b & VIEW) o.push_back({PB_VIEW});
          if (u.b & LB && std::none_of(o.begin(), o.end(), [](const Cap &q) { return q.b == PB_LB; })) o.push_back({PB_LB});  // held once for the whole row
          return o.push_back({u.b & BTN});
        }
      if (c == MENU && at.person && (k == K_Q || k == K_T)) return o.push_back({k == K_Q ? PB_LB : PB_RB});
      if (k == K_HELP && c == MENU) return stick(STICK_L, 2);  // TAB: the next field
      if (k == K_OLLIE && c >= MENU) return o.push_back({PB_A});
    };
    for (char q : row + " ")
      if (q == ' ') one(w), w.clear();
      else w += q;
    return o;
  }

 private:
  struct Latch {
    int key = -1, also = -1;
  } latch[PB_N];
  uint32_t stale = 0;
  int newest = 0;
  bool alone = false, run = false, leans[4] = {};  // alone: View went down and nothing with it yet. run: pressed the stick to sprint
  float heldT = 0, mouseD = 0;
  void tell(const std::string &s) { said = s, saidT = 5; }
  static vec2 zone(float x, float y) {  // round, so that slanted pushes are not drawn to the straight ones
    const float l = sqrtf(x * x + y * y), z = .16f, top = .96f;
    if (l < z) return {0, 0};
    const float k = std::min(1.f, (l - z) / (top - z)) / l;
    return {x * k, y * k};
  }
  static int weapon();  // the next one he has. In player.h
};
static Pads pads;
