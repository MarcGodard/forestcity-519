#pragma once
// ---- the games of sports.h, all together: which there are, and what of them
// the rest of the game calls ----

void sportsBegin();

void sportsDraw(MB &b, const Snap &s, const View &v);

void sportsMap();

// For tests: plays as somebody does who has played it for an evening, a stick
// in the left hand and one button.
void sportsBot(Input &in);

// For tests: E in every tick on foot, F at one tick more in each round. He must
// always come back, and no stake may go without a game.
extern struct SportHammer {
  int at = 0, step = 1, c = -1, rounds = 0, locked = 0, robbed = 0;
  long cash = 0;
  bool began = false;
  static void f(Input &in);
  static void tick();
} hammer;

float hill_(vec3 p);
// For the script word sport: how the others play, in figures.
void sportsTry(int k, float s);
