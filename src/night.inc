// Draws what heaven.h knows: stars and planets as points, moon, sun, Milky Way, meteors and northern lights within FS_SKY. Included by renderer.h.
// How much of it the eye makes out hangs on one number, the faintest magnitude it still sees: the light of the city, moon, twilight, haze, lamps
// close by, and how long it has been in the dark.
extern  const char *VS_STAR ;
// A point of light on whole pixels would jump from one to the next, and flicker: this one lies where it is, at any sharpness, spread over just enough of them.
extern  const char *FS_STAR ;

struct Night {
  Prog star;
  GLuint vao = 0, vb = 0, wVao = 0, wVb = 0, face = 0, milky = 0;
  int n = 0, wander = 0;
  static constexpr int MOST = 24;
  float faintest = 4;     // magnitude the eye makes out now
  float open = 4;         // and what it will once used to it
  float glow = .6f;       // light of the city overhead: 1 down town
  vec3 dome{0, 0, 0};     // towards where most of it comes from, longer the more it lies to one side
  float took = 0, lastT = 0, glowT = -9;
  int show = 0;           // for scripts: 1 a satellite, 2 a meteor, 4 northern lights
  float force = 0;        // for scripts: the faintest magnitude, whatever the light
  vec4 metA, metB;        // a meteor from here to there; w: how bright, how much of the trail is lit
  float aurora = 0;
  std::vector<vec4> lamps;  // of the city, by square kilometres: x, z, how many

  static float dice(int64_t a, int b);




  static vec3 tint(float bv);





  void init();






























  void city(const std::vector<vec4> &at);









  // Walker's law: the light over a town falls with the distance to the power of two and a half.
  void lit(vec3 eye);














  static constexpr float FULL = 3500;  // what that comes to down town

  // Which light there is for the eye. s: sun, both without air. cut: another place or time, he is used to it.
  void eyes(vec3 eye, const std::vector<Light> &lights, const Heaven::Now &o, float grey, float fog, bool cut);





















  float moonlight = 0;  // on the ground, in parts of a full moon overhead
  static float sunUp(const Heaven::Look &s);

  // Seconds that go by as in life: the same for everybody in a shared world, for these are too quick for a clock that runs twenty times too fast.
  static double seconds();

  void visitors(const Heaven::Now &o, std::vector<vec4> &out);
























































  // After eyes(), once a picture. look: how bright the sky is that they stand before.
  void step(const Heaven::Now &o);














  static void mat3(Prog &p, const char *n, const vec3 r[3]);




  vec3 moonCol, dark;  // light of the lit moon as it comes through the air; of the sky about the stars
  // For FS_SKY. pix: radians a pixel of the picture
  void inSky(Prog &p, const Heaven::Now &o, float pix);

















  float lumK = .003f;  // the least light that shows against the sky

  // vp: without the way to the eye. tall: height of the picture as it is shown, half: tangent of half its angle, sharp: share of its points that are drawn
  void draw(const mat4 &vp, vec3 cam, float w, float h, float tall, float half, float sharp, const Heaven::Now &o, bool all);




















  static void common_(Prog &p, vec3 cam, float w, float h);




};
