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
  static constexpr float G = 9.81f, STEADY = 160, KEEPS = 180, SPRINT = 560, STORE = 11000;  // W: what he settles at, what he can hold for an hour, what he has for half a minute. STORE: joules he can spend over KEEPS
  static constexpr float DEV = 4.4f;                      // metres a turn of the crank moves him
  static constexpr float HIGH = 1.02f, BEHIND = .60f;     // his weight with the bike's: metres above the road, and behind the front axle while braking
  float rpm = 0, watts = 0, turn = 0;                     // turn: of the crank, this tick, radians

  // Newtons at the rear wheel. v forward m/s, grade rise over run, ask 0 rests, 1 rides, 2 all he has. foot: how much of it a trigger or a pedal asks for. fresh: share of STORE left.
  float push(float v, float grade, float ask, float &fresh, float dt, float foot = 1) {
    const float cad = std::max(v, 0.f) * 60 / DEV;
    float w = 0;
    if (ask > 0) {
      const float hill = 95 * sat(grade / .08f), off = 270 * sat(1 - (v - 3.f) / 5.f);  // he works harder uphill and to get going
      w = std::max(STEADY + hill, off) * smooth(122, 92, cad);
      if (ask > 1) w = std::max(w, lerp(KEEPS + 25, SPRINT, smooth(0, .4f, fresh)) * smooth(196, 118, cad));
      else w = lerp(std::min(w, KEEPS), w, smooth(0, .15f, fresh));
    }
    // legs give a torque, not a power: slowly turned cranks take no more than his weight
    const float most = TAU * (ask > 1 ? 104 : 80) / DEV, f = std::min(w * .96f / std::max(v, .8f), most) * foot;
    watts = damp(watts, f * std::max(v, 0.f) / .96f, 5, dt);
    rpm = ask > 0 ? std::max(cad, 22.f) : 0;
    turn = rpm / 60 * TAU * dt;
    if (watts > KEEPS) fresh = std::max(0.f, fresh - (watts - KEEPS) / STORE * dt);
    else fresh = std::min(1.f, fresh + (1 - .65f * watts / KEEPS) / 70 * dt);
    return f;
  }
  // What holds him back on the level, newtons. wind: m/s against him. soft: rolling resistance of the ground on top of the tyre's own, low: bent over the bars.
  static float drag(float kg, float v, float wind, float soft, bool low) {
    const float a = v + wind;
    return (.010f + soft) * kg * G + .5f * 1.21f * (low ? .48f : .56f) * a * fabsf(a) + .35f * v;
  }
};
// The air over the streets: west-southwest as on most days in London, turning and swelling a little, the same for everybody at the same hour. At head height among houses.
static vec3 breeze(float hour, int day, float now) {
  const float q = day * 2.399f, turn = .35f + .5f * sinf(q) + .25f * sinf(hour * .7f + q), v = (1.0f + .6f * sinf(q * 1.7f + hour * .26f)) * (.85f + .25f * sinf(now * .21f) + .15f * sinf(now * .53f + 1));
  return vec3{cosf(turn), 0, -sinf(turn)} * v;  // x east, z south
}
