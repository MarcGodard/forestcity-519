#pragma once
// ============================================================================
//  DRIVING LIKE THE REAL THING
//     What the driver of the player's car has set: how true the car drives,
//     who changes gear, which way it signals. The tyres and springs are in
//     crash.h, the seat behind the wheel is a camera in replay.h.
// ============================================================================
struct Sim {
  bool on = true, manual = false; // options
  bool glass = false;  // seat or bonnet: there is a mirror to look into
  bool over = false;   // that mirror is laid over the picture
  bool seat = false;   // this picture is taken from behind the wheel
  bool scope = false;  // or through the sight of his armour: own turret and gun
                       // only throw their shadow
  int shift = 0;       // gears asked for since the last tick
  int blink = 0;       // VL_LEFT or VL_RIGHT
  bool turned = false; // the wheel has gone the way of the signal: coming back
                       // it cancels it
  bool back = false;   // the gas is for going backwards
  float gas = 0, brake = 0, wheel = 0, clickT = 0;
  float limit = 0, limitT = 0; // posted here, km/h; 0 unknown
  int veh = -1;
  // A steering wheel with a lever and a clutch
  int lever = Input::NO_LEVER, engaged = 0,
      gears = 1; // engaged: the gear that is really in, 0 none
  bool paddles = false, refused = false; // one gear after the other: the box
                                         // says no and keeps what it has
  float clutch = 0;                      // pressed
  bool needClutch = false, canStall = false, stalled = false;
  float grindT = 0, stallT = 0, startT = 0;
  // What the front wheels tell the hands, see Rims::force. pull: turns the
  // wheel back, positive to the right; kick: a blow that dies away; rough:
  // ground that rattles
  float pull = 0, kick = 0, rough = 0, sag = 0;
  bool sticks(int driver) const;
  // Puts the lever's gear in if engine, road and clutch allow it. top: speed at
  // the red line in a gear.
  template <class Top>
  int engage(float sp, int n, float &shiftT, float dt, Top top) {
    gears = n;
    refused = false;
    const int g = std::min(lever, gears);
    grindT = std::max(0.f, grindT - dt);
    if (g == engaged)
      return g;
    if (!g)
      return engaged = 0;
    const bool fits = g < 0 ? sp < 2 : sp > -2 && sp < top(g) * 1.08f;
    if ((!needClutch || clutch > .5f) && fits)
      engaged = g, shiftT = needClutch ? .05f : .22f;
    else if (paddles && engaged)
      refused = true;
    else {
      engaged = 0;
      if (grindT <= 0)
        grindT = .5f, snd.play(SX_SCRAPE, .25f, 0, 1.6f);
    }
    return engaged;
  }
  float grip() const;            // of the clutch
  bool drives(int driver) const; // DR_PLAYER
  // A key is all or nothing, a foot and a pair of hands are not. Pedals and
  // sticks bring their own feet: only a stick, which is thrown over in no time,
  // still gets hands, quicker ones. A steering wheel gets nothing: the wheels
  // of the car are where it says.
  void feet(VehCtl &k, float v, float dt, const Input &in, bool heavy);

  void signal(int side);

  void tick(int car, float steer, float dt);
};
extern Sim sim;
