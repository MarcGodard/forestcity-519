// Game controllers as the platform layer hands them over. Impl: linux/pad.cpp, windows/pad.cpp, src/window_mac.h.
// What the buttons do in the game is in pads.h.
#pragma once
#include <cstdint>
enum PadBtn { PB_A, PB_B, PB_X, PB_Y, PB_LB, PB_RB, PB_LT, PB_RT, PB_VIEW, PB_MENU, PB_L3, PB_R3, PB_UP, PB_DOWN, PB_LEFT, PB_RIGHT, PB_N };  // by place on the pad, under their Xbox names
enum PadMake { PAD_XBOX, PAD_SONY, PAD_NINTENDO };  // what is printed on the buttons
struct PlatPad {
  int id = 0;  // a new number each time one is plugged in
  int make = 0;
  char name[80] = "";
  float lx = 0, ly = 0, rx = 0, ry = 0;  // sticks as they lie, -1..1, right and forward positive. No dead zone taken off
  float lt = 0, rt = 0;                  // triggers 0..1
  uint32_t down = 0, hit = 0;            // 1 << PadBtn. hit: pressed since the last call, even if already let go
};
// Fills in what is plugged in now and returns how many. Once per picture: finds new ones and forgets lost ones by itself.
int platPads(PlatPad *out, int most);
// Why a controller that is plugged in cannot be used, or "".
const char *platPadNote();
// For scripts: a controller that is not there, as real as the system lets us make it. From the first call on platPads knows only this one. Null pulls it out.
bool platPadTest(const PlatPad *p);
