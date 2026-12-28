#pragma once
// ============================================================================
//  THE BEAM
//      Shift+T on the big map and a click on it: he dissolves in light and
//      stands there. Told to him who has every card and every tape. For all
//      others it takes Control too, and nobody tells them: not the help, the
//      keys or the README.
// ============================================================================

struct Beam {
  enum Phase { OFF, OUT, DARK, IN } ph = OFF;
  static constexpr float LEN = 2.1f;
  float t = 0;
  vec3 to;          // y: the ground there
  int camWas = 0;
  long pics = 0;
  bool parked = false;  // on a slope too he stands until he drives off
  bool on() const;

  int told = -1;
  static bool keys(const Input &in);  // K_X: Control
  void tell();









  // ---- when not: a line for the map, or null ----
  static const char *why();




















  static bool twoWheels(const Vehicle &c);

  // ---- a place to stand ----
  static bool near_(const std::vector<vec3> &p, vec3 q, float r);






  static bool rails(vec3 q, float r);




  static bool within(float x, float z, float m);


  // What the city pack alone can tell, so that nothing has to be loaded for it.
  static bool dry(vec3 &p);












  // With the houses built: room, sky above, and a way out of whatever yard it is.
  static bool stands(vec3 &p);
























  static void load(vec3 p, vec3 &at);


  // Rings about the place he pointed at, wider and wider: the first dry spot, and with the houses there the first he can stand on.
  template <class F>
  static bool rings(vec2 w, F ok) {
    for (float R = 0; R < 9000; R += R < 14 ? .7f : R * .05f) {
      const int n = R > 0 ? std::min(64, std::max(8, (int)(TAU * R / 1.6f))) : 1;
      for (int k = 0; k < n; k++) {
        const float a = TAU * (k + .37f * fmodf(R, 1)) / n;
        vec3 p{w.x + cosf(a) * R, 0, w.y + sinf(a) * R};
        if (dry(p) && ok(p)) return true;
      }
    }
    return false;
  }
  bool foot(vec3 &o) const;









  // ---- a place for what he drives ----
  struct Pose {
    vec3 p, d;
    float far_ = 0;
    int lane = -1;
  };
  // front, back: how far it reaches from its middle, with a trailer. Lanes first, and rows of a parking lot for what fits into one.
  static std::vector<Pose> kerbs(vec2 w, float front, float back, bool lots);







































  static bool fits(const Pose &q, const VehSpec &s, float front, float back, int own, int tow);



















  static void set(Vehicle &c, vec3 p, float yaw);








  // He pointed at a gas station: beside a pump, as near as Player::fuel() wants it.
  bool pumps(Vehicle &c) const;




















  bool wheels() const;



















  // In the dark. False: no such place, and he stays where he is.
  bool land() const;








  // ---- the course of it ----
  void begin(vec2 w);








  void quit();






  // Every tick, before anything moves: what he drives is held where it is.
  void hold(float dt, const Input &in);








  // Every picture. True: now, in the dark, he is to be put there.
  bool step(float dt);













  static int clampi(int a, int lo, int hi);
  float solid() const;
  float light() const;
  float dark() const;

  // ---- the light: put among the particles for one picture, Beacons::clear() takes it out ----
  static void part(vec3 p, vec3 v, float w, float h, vec3 c, float a, int kind);
  void draw(const Snap &s, const View &v) const;













































};
extern  Beam beam;
