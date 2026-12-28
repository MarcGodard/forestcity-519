#pragma once
// ============================================================================
//  11k. THE OBSERVATORY
//     The Hume Cronyn Memorial Observatory on the campus: a stone house of 1940
//     with a dome of dark grey metal that turns, a slit that opens, and a long
//     refractor. Shape after photographs on Wikimedia Commons (CC BY-SA 4.0),
//     telescope after the university's own page: 254 mm, 4386 mm long. What he
//     sees in it stands where heavens() says it stands. On clear nights only.
// ============================================================================
namespace tale {
struct Dome {
  static constexpr float R_ = 3.45f, SLIT = .62f;
  vec2 c{-2082.4f, -2445.6f};
  float turn = 200 * PI / 180, open = 0;  // where the slit looks (yaw), and how far it is open
  float aim = 0, tilt = .7f;              // the telescope
  float base = -1e9f;
  float foot();








  vec3 dir() const;
  vec3 pivot();
  // Strips side by side along the slit, each an arch over the top. from, to: degrees over the top, 0 the way the slit looks.
  static void strip(MB &b, float z0, float z1, float R, float from, float to, bool in);















  void draw(MB &b, const View &v, bool within);












































};
extern  Dome dome;

// ---- one evening at the telescope: three things that are up, one after the other ----
struct Night : Play {
  struct Aim {
    std::string name, says;
    float fov;         // through the eyepiece, radians
    int body = -1;     // of Heaven, else a star or cluster
    double ra = 0, dec = 0;
    int dust = 0;      // members too faint for the catalogue: scattered by hand
    float wide = 0;    // and how wide, radians
  };
  std::vector<Aim> aim;
  int at = 0, stage = 0;  // 0 the dome, 1 the finder, 2 the eyepiece
  float shutter = 0, blur = 0, ok = 0, readT = 0;
  float px = 0, py = 0;   // how far the telescope is off, radians
  bool shut = false;
  Night() { most = 1; }
  const char *name() const override;
  const char *why() const override;
  static float up(vec3 d);
  static vec3 to(const Aim &a);
  static bool clear();
  static bool dark();
  static std::vector<Aim> evening();




















  void begin() override;
  void next();




  void step(float dt) override;































  bool look(View &v) const;















  // What a bare point in the sky is too small for: discs, bands, rings, moons, and the faint ones of a cluster.
  void eyepiece() const;









































































  void draw(float x, float y, float w, float h) override;
  bool whole() const override;
  void screen() override;

































  std::vector<std::pair<const char *, const char *>> keys() const override;
  bool can(Input &i) override;














};
Night *watching();
void domeDraw(MB &b, const View &v);






bool domeView(View &v);




namespace observatory {
Look margit();



extern  const Story S ;
extern  Add add;
}  // namespace observatory
}  // namespace tale
