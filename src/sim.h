// ============================================================================
//  DRIVING LIKE THE REAL THING
//     What the driver of the player's car has set: how true the car drives,
//     who changes gear, which way it signals. The tyres and springs are in
//     crash.h, the seat behind the wheel is a camera in replay.h.
// ============================================================================
struct Sim {
  bool on = true, manual = false;  // options
  bool glass = false;              // seat or bonnet: there is a mirror to look into
  bool over = false;               // that mirror is laid over the picture
  bool seat = false;               // this picture is taken from behind the wheel
  bool scope = false;              // or through the sight of his armour: own turret and gun only throw their shadow
  bool vr = false;                 // this picture is taken by the head of the player himself, see vr.h
  int shift = 0;                   // gears asked for since the last tick
  int blink = 0;                   // VL_LEFT or VL_RIGHT
  bool turned = false;             // the wheel has gone the way of the signal: coming back it cancels it
  bool back = false;               // the gas is for going backwards
  float gas = 0, brake = 0, wheel = 0, clickT = 0;
  float limit = 0, limitT = 0;     // posted here, km/h; 0 unknown
  int veh = -1;
  // A steering wheel with a lever and a clutch
  int lever = Input::NO_LEVER, engaged = 0, gears = 1;  // engaged: the gear that is really in, 0 none
  bool paddles = false, refused = false;               // one gear after the other: the box says no and keeps what it has
  float clutch = 0;                          // pressed
  bool needClutch = false, canStall = false, stalled = false;
  float grindT = 0, stallT = 0, startT = 0;
  // What the front wheels tell the hands, see Rims::force. pull: turns the wheel back, positive to the right; kick: a blow that dies away; rough: ground that rattles
  float pull = 0, kick = 0, rough = 0, sag = 0;
  // How much of pull reaches the motor. Racing tyres pressed down by the air pull twice as hard as those of the street: with the same share the motor is at its end through the whole of a turn,
  // and he cannot feel the front begin to slide. Measured with the word wheelfeel of linux/rivals.inc.
  static float share(bool race) { return race ? .36f : .85f; }
  bool sticks(int driver) const { return drives(driver) && manual && lever != Input::NO_LEVER; }
  // Puts the lever's gear in if engine, road and clutch allow it. top: speed at the red line in a gear.
  template <class Top> int engage(float sp, int n, float &shiftT, float dt, Top top) {
    gears = n;
    refused = false;
    const int g = std::min(lever, gears);
    grindT = std::max(0.f, grindT - dt);
    if (g == engaged) return g;
    if (!g) return engaged = 0;
    const bool fits = g < 0 ? sp < 2 : sp > -2 && sp < top(g) * 1.08f;
    if ((!needClutch || clutch > .5f) && fits)
      engaged = g, shiftT = needClutch ? .05f : .22f;
    else if (paddles && engaged)
      refused = true;
    else {
      engaged = 0;
      if (grindT <= 0) grindT = .5f, snd.play(SX_SCRAPE, .25f, 0, 1.6f);
    }
    return engaged;
  }
  float grip() const { return 1 - smooth(.25f, .8f, clutch); }  // of the clutch
  bool drives(int driver) const { return on && driver == 0; }  // DR_PLAYER
  // A key is all or nothing, a foot and a pair of hands are not. Pedals and sticks bring their own feet: only a stick, which is thrown over in no time, still
  // gets hands, quicker ones. A steering wheel gets nothing: the wheels of the car are where it says.
  void feet(VehCtl &k, float v, float dt, const Input &in, bool heavy) {
    lever = in.gear, clutch = in.clutch;
    if (in.felt()) {
      if (k.thr != 0) back = k.thr < 0;
      gas = fabsf(k.thr), brake = k.brk;
      const float home = k.steer * wheel < 0 || fabsf(k.steer) < fabsf(wheel) ? 1.9f : 1, hands = lerp(6.f, 3.f, sat(fabsf(v) / 28)) * home * dt;
      wheel = in.rim ? k.steer : wheel + clampf(k.steer - wheel, -hands, hands);
      k.steer = wheel;
      return;
    }
    auto to = [&](float &x, float w, float up, float down) { x = w > x ? std::min(w, x + up * dt) : std::max(w, x - down * dt); };
    if (k.thr != 0) back = k.thr < 0;
    to(gas, fabsf(k.thr), back && v < 1 && !heavy ? .22f : 2.6f, 6);  // backing up starts at a crawl: out of a parking spot. What is heavy does so by itself, with this on top it seemed to have no reverse
    to(brake, k.brk, 3.4f, 8);
    const float hands = lerp(3.4f, 1.7f, sat(fabsf(v) / 28));  // full lock takes longer at speed
    wheel += clampf(k.steer - wheel, -hands * dt * (k.steer * wheel < 0 || fabsf(k.steer) < .05f ? 1.9f : 1), hands * dt * (k.steer * wheel < 0 || fabsf(k.steer) < .05f ? 1.9f : 1));
    k.thr = back ? -gas : gas;  // a foot coming off the pedal is still on the same pedal
    k.brk = brake;
    k.steer = wheel;
  }
  void signal(int side) {
    blink = blink == side ? 0 : side;
    turned = false;
    clickT = 0;
    snd.play(SX_CLICK, .2f, 0, 1.3f);
  }
  void tick(int car, float steer, float dt) {
    if (car != veh) veh = car, blink = 0, gas = brake = wheel = 0, limitT = 0, shift = 0, engaged = 0, stalled = false, stallT = startT = 0, pull = kick = rough = 0;
    if (!blink) return;
    const float to = steer * (blink == VL_RIGHT ? 1 : -1);
    if (to > .30f) turned = true;
    if (turned && to < .06f) blink = 0;
    if ((clickT += dt) > .345f) clickT = 0, snd.play(SX_CLICK, .10f, 0, turned ? 1.15f : 1.05f);
  }
};
static Sim sim;
