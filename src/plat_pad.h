// Game controllers as the platform layer hands them over. Impl: linux/pad.cpp,
// windows/pad.cpp, src/window_mac.h. What the buttons do in the game is in
// pads.h.
#pragma once
#include <cstdint>
enum PadBtn {
  PB_A,
  PB_B,
  PB_X,
  PB_Y,
  PB_LB,
  PB_RB,
  PB_LT,
  PB_RT,
  PB_VIEW,
  PB_MENU,
  PB_L3,
  PB_R3,
  PB_UP,
  PB_DOWN,
  PB_LEFT,
  PB_RIGHT,
  PB_N
}; // by place on the pad, under their Xbox names
enum PadMake {
  PAD_XBOX,
  PAD_SONY,
  PAD_NINTENDO
}; // what is printed on the buttons
struct PlatPad {
  int id = 0; // a new number each time one is plugged in
  int make = 0;
  char name[80] = "";
  float lx = 0, ly = 0, rx = 0,
        ry = 0; // sticks as they lie, -1..1, right and forward positive. No
                // dead zone taken off
  float lt = 0, rt = 0;       // triggers 0..1
  uint32_t down = 0, hit = 0; // 1 << PadBtn. hit: pressed since the last call,
                              // even if already let go
};
// Fills in what is plugged in now and returns how many. Once per picture: finds
// new ones and forgets lost ones by itself.
int platPads(PlatPad *out, int most);
// Steering wheels, pedals, shifters and whatever else is no pad: every axis and
// button as it is. What they mean the player tells the game (rims.h).
struct PlatRim {
  enum {
    AXES = 64,
    BUTTONS = 160,
    HAT = 128
  };          // HAT: the little cross as four buttons: up, down, left, right
  int id = 0; // from the same count as the pads
  char name[80] = "",
       key[16] = "";     // key: maker and model, the same at every start
  bool force = false;    // has a motor
  uint64_t has = 0;      // axes there are, 1 << index
  float axis[AXES] = {}; // -1..1 from one end to the other
  uint32_t down[BUTTONS / 32] = {}, hit[BUTTONS / 32] = {};
  bool on(int b) const {
    return b >= 0 && b < BUTTONS && down[b / 32] >> (b % 32) & 1;
  }
  bool pressed(int b) const {
    return b >= 0 && b < BUTTONS && hit[b / 32] >> (b % 32) & 1;
  }
};
int platRims(PlatRim *out, int most); // call after platPads
// How hard the motor of a wheel pulls, -1..1, and how much it brakes quick
// turns, 0..1. Holds for a tenth of a second and is gone unless said again: a
// game that hangs, sleeps or has crashed pulls at nobody's hands.
void platForce(int rim, float pull, float damp);
void platRumble(int pad, float low,
                float high); // the two motors of a pad, 0..1, in the same way
void platStill();            // everything off, now
// As platPadTest, for a wheel with three pedals and a shifter. seen: the force
// that has reached it, and how often one was sent
bool platRimTest(const PlatRim *p);
float platRimSeen(int *sent);
// Why a controller that is plugged in cannot be used, or "".
const char *platPadNote();
// For scripts: a controller that is not there, as real as the system lets us
// make it. From the first call on platPads knows only this one. Null pulls it
// out.
bool platPadTest(const PlatPad *p);
