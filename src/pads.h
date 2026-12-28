#pragma once
// ============================================================================
//  CONTROLLERS
//     What the buttons and sticks of a pad do, by what the player is doing,
//     and which button stands for a key when the screen speaks of one. The
//     devices themselves are found by the platform (plat_pad.h). A pad works
//     beside the keys: whatever was touched last has the word.
// ============================================================================

struct Pads {
  // The first nine in the order of Guide in hud.h.
  enum Ctx {
    FOOT,
    BOARD,
    BMX,
    MOTO,
    CAR,
    TANK,
    FLY,
    SWIM,
    TAPE,
    MENU,
    CHART,
    CASINO,
    CTX_N
  };
  enum {
    VIEW = 32,
    LB = 64,
    AIR = 128,
    BTN = 31
  }; // with a rule: only while View or LB is held, only off the ground
  struct Where {
    int ctx = MENU;
    bool air = false, loose = false, bumper = false, plane = false,
         person = false,
         gears = false; // gears: LB and RB change them, else LB takes out the
                        // phone. person: the page CHARACTER. loose: off the
                        // ground or on one wheel or a rail, where the stick
                        // balances. bumper: one to hold on to.
  };
  struct Rule {
    int b;
    int8_t key, also = -1;
  };
  static const std::vector<Rule> &rules(int ctx);

  static bool arrow(int k);
  static bool stickKeys(int ctx); // the left stick presses W A S D as well:
                                  // there it steers and nothing else

  bool on = false; // a pad was touched last: the screen shows its buttons
  int make = PAD_XBOX;
  Where at;         // what he is doing
  std::string said; // plugged in, pulled out, for the screen
  float saidT = 0;
  PlatPad p; // the one in use

  // One picture's worth. want: the game's keys the pad holds down. here: the
  // window is in front. Returns true when the player has touched it.
  bool step(Input &in, bool *want, float dt, const Where &w, bool here,
            bool *lost);

  void keys();         // a key was pressed
  void mouse(float d); // moved on purpose, not by a knock at the table
  void letGo();

  // ---- which button stands for a key ----
  struct Cap {
    int b = -1, dirs = 0; // a PadBtn, or STICK_L, STICK_R. dirs: 1 up, 2 down,
                          // 4 left, 8 right
  };
  enum { STICK_L = PB_N, STICK_R };
  int as =
      -1; // the list on the screen is about this, not about what he is doing
  bool asAir = false, asPlane = false;
  static int keyOf(const std::string &s);

  // The buttons for a row of keys like "W A S D" or "SHIFT"; none when a pad
  // has nothing for it.
  std::vector<Cap> caps(const std::string &row) const;

private:
  struct Latch {
    int key = -1, also = -1;
  } latch[PB_N];
  uint32_t stale = 0;
  int newest = 0;
  bool alone = false, run = false,
       leans[4] = {}; // alone: View went down and nothing with it yet. run:
                      // pressed the stick to sprint
  float heldT = 0, mouseD = 0;
  void tell(const std::string &s);
  static vec2 zone(float x, float y);

  static int weapon(); // the next one he has. In player.h
};
extern Pads pads;
