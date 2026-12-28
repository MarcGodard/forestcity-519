#pragma once
// ============================================================================
//  LEGS
//     What moves the player's bicycle: a rider of ordinary fitness on one
//     gear, rolling resistance, air and hills. crash.h (BikeSim) has the
//     wheels, the lean and the falls; here is only what goes along the road.
//     In use while the driving options ask for real handling; the arcade
//     option keeps the simple push.
//     Rider 80 kg; 160 W is an easy steady pace, 560 W a sprint of ten to
//     thirty seconds. Figures and their sources: the commit that added this.
// ============================================================================
struct Legs {
  static constexpr float
      G = 9.81f,
      STEADY = 160, KEEPS = 180, SPRINT = 560,
      STORE =
          11000; // W: what he settles at, what he can hold for an hour, what he
                 // has for half a minute. STORE: joules he can spend over KEEPS
  static constexpr float DEV = 4.4f; // metres a turn of the crank moves him
  static constexpr float
      HIGH = 1.02f,
      BEHIND = .60f; // his weight with the bike's: metres above the road, and
                     // behind the front axle while braking
  float rpm = 0, watts = 0, turn = 0; // turn: of the crank, this tick, radians

  // Newtons at the rear wheel. v forward m/s, grade rise over run, ask 0 rests,
  // 1 rides, 2 all he has. foot: how much of it a trigger or a pedal asks for.
  // fresh: share of STORE left.
  float push(float v, float grade, float ask, float &fresh, float dt,
             float foot = 1);

  // What holds him back on the level, newtons. wind: m/s against him. soft:
  // rolling resistance of the ground on top of the tyre's own, low: bent over
  // the bars.
  static float drag(float kg, float v, float wind, float soft, bool low);
};
// The air over the streets: west-southwest as on most days in London, turning
// and swelling a little, the same for everybody at the same hour. At head
// height among houses.
vec3 breeze(float hour, int day, float now);
