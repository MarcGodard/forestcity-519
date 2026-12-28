#pragma once
// ============================================================================
//  22b. THE CUSTOM SHOP
//     A bay on a lot, open from seven till midnight, for cars he has bought. He
//     drives in, and the car stands in a studio with the camera going round
//     it; every choice shows at once on the car, the bill says what each thing
//     costs, and nothing is done to the car before he has paid. ESC leaves it
//     as it was. What a car wears: custom.h, how that looks: coat() in
//     renderer.h and custom_parts.h.
// ============================================================================

struct CustomShop {
  static constexpr const char *NAME = "FORKS CUSTOM WORKS";
  static constexpr float L = 5.4f, WZ = 3.5f, H = 4.1f;  // half length, half width, height of the bay
   static Booth at;
  bool wants = false;

  // ---- the building ----
  GpuMesh bay, room;
  void init();


























  void make();




































































  void drawBay(const View &v);






  // ---- at its door ----
  static vec3 in(vec3 p);
  void step();

























  // ---- the page ----
  typedef Custom U;
  enum { PAINTS, GRAPHICS, WHEELS, BILL, SHEETS, SHADE = 100, SHEET = 300, PAY, UNDO, LEAVE, LIGHT };
  int sheet = 0, row = 0, car = -1;
  uint32_t gen = 0;
  bool dusk = false, turning = false, bad = false;
  Custom was, now;
  vec3 wasCol, col;
  std::string note;
  float yaw = 0, high = .3f, dist = 1, near_ = 1, still = 0, t = 0, valueX = 0, stage = 1e9f;
  vec2 mouse0{-1, -1};

  void enter();






  void show();
  Vehicle *mine() const;

  static bool hued(int i);
  std::vector<int> rows() const;

























  static const char *name(int i);



  std::string value(int i) const;







  // ---- the bill ----
  struct Item {
    std::string s;
    long d;
  };
  static std::string low(std::string s);



  std::vector<Item> bill() const;

















  static long tax(const std::vector<Item> &b);




  long total() const;






  // ---- choosing ----
  // A strip of colours: seven greys, thirty hues, four metals where they make sense; before them one for "as it was" where that makes sense
  static bool metals(int f);
  static bool may(int f);
  static int strip(int f);
  static int hueOf(int f, int c);
  static int toneOf(int c);
  static int colourAt(int f, int h, int tone);



  void set(int f, int to);













  void change(int id, int d);






  // True when he goes. at_: 200 + sheet, 300 + row, 1000 + 64 * row + colour, or 99
  bool steer(Input &in_, int dx, int dy, bool ok, bool esc, bool ck, bool mv, bool held, vec2 mouse, int at_, float wh, float dt);






































  bool pay();













  // ---- drawn ----
  void draw(float x, float y, float w, float h, const std::function<void(float, float, float, float, int)> &spot);




























































  // The car on its turntable high over the town, on a clear morning or at dusk, whatever goes on below.
  void scene(vec3 town, GLuint fb, int pw, int ph, float scale);


































};
extern  CustomShop customShop;
