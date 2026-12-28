#pragma once
// ---- the page CHARACTER of the menu ------------------------------------------
// The choices of person.h in two sheets, and the person himself beside them, turning in a painter's studio high over the town.
struct PersonPage {
  enum { SHEET = 100, MINE, SURPRISE, DONE };  // rows that are no number of a Person
  int sheet = 0, row = 0;
  bool first = false;  // before a new game
  float yaw = 0, zoom = 0, t = 0, still = 0;
  vec2 was{-1, -1};
  Rng luck{(uint32_t)time(nullptr) * 31u + 7};

  static Person &me();
  void open(bool first_ = false);




  static void wear();
  static bool own();
  std::vector<int> rows() const;















  static const char *second();



  static const char *name(int id);



  static std::string value(int id);






  void change(int id, int to);













  bool face(int id) const;

  // True when he is done. at: 300 + row, 1000 + 32 * row + colour, or 99.
  bool steer(int dx, int dy, bool ok, bool esc, bool ck, bool mv, bool held, vec2 mouse, int at, float dt);
































  float valueX = 0, sheetX = 0, stage = 1e9f;
  bool turning = false;

  void draw(float x, float y, float w, float h, const std::function<void(float, float, float, float, int)> &spot);
















































  std::string note() const;



  // In place of the street: always a clear morning, whatever goes on below. who: somebody else than he is now.
  void scene(vec3 town, GLuint fb, int pw, int ph, float scale, bool else_ = false, const Look *who = nullptr);


































};
extern  PersonPage personPage;
