#pragma once
// ============================================================================
//  11j. SMALL GAMES
//     What hands do at a counter, a stove or a bench, played on a panel while
//     he stands still: a step of a story (play()), used by tale_locals.h.
//     A D W S, E and T, or stick and buttons; F walks away from any of them.
// ============================================================================
namespace tale {
vec4 mix(vec4 a, vec4 b, float t);
struct Play {
  float t = 0;
  Input in;
  Rng r{1};
  int bad = 0, most = 3;  // so many mistakes, and it is over
  bool done = false, gone = false;
  std::string note;       // a word on the last thing he did, for a moment
  float noteT = 0;
  bool fine = true;
  virtual ~Play();
  virtual const char *name() const = 0;
  virtual const char *why() const;
  virtual void begin();
  virtual void step(float dt) = 0;
  virtual void draw(float x, float y, float w, float h) = 0;  // the middle of the panel
  virtual void screen();                                    // or all of it, without a name
  virtual bool whole() const;
  virtual std::vector<std::pair<const char *, const char *>> keys() const = 0;
  virtual std::string state() const;
  virtual bool can(Input &);  // plays itself for linux/tales.inc; false: it cannot

  bool e() const;
  int side() const;
  int up() const;
  void good(const std::string &s);
  void wrong(const std::string &s);
  static vec4 C(unsigned c, float a = 1);
  static inline const unsigned PAPER = Ink::PAPER, GOLD = Ink::CAB;
  static constexpr unsigned SOFT = 0x9aa4c0, GREEN = 0x7af08a, RED = 0xe0483c, DARK = 0x24222a;
};

struct Plays {
  Play *now = nullptr;
  float seen = -9;
  Input *bot = nullptr;  // what linux/tales.inc presses, for so long
  float botT = -9;
  bool on() const;
  // Before anybody else sees the keys, see Missions::keys. True: they are the game's.
  bool keys(const Input &in);







  bool run(Play &p, Run &r, float dt);













  bool whole() const;
  void draw(bool help);

















};
extern  Plays plays;
template <class P>
static Step play(P q) {
  auto p = std::make_shared<P>(q);
  return until([p, q](Run &r, float dt) {
    if (r.t <= dt * 1.5f) *p = q, p->r = Rng((uint32_t)(gTime * 977) * 31u + 7u);
    return plays.run(*p, r, dt);
  }, p->name());
}

// ---- the courses of one table, called once ----
struct Courses : Play {
  static const char *dish(int i);



  std::vector<int> row;
  int table = 0, at = 0, cur = 0;
  float u = -1;  // while he is told, else below 0
  Courses() { most = 2; }
  const char *name() const override;
  const char *why() const override;
  void begin() override;
  void call();









  void step(float dt) override;
















  void draw(float x, float y, float w, float h) override;

















  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;
  bool can(Input &i) override;



};

// ---- two coins on a counter: the silver one rings longer and a little higher ----
struct Ring : Play {
  int n = 0, right = 0;
  float u = 0, base = 1;
  const char *name() const override;
  const char *why() const override;
  void begin() override;
  void next();
  float up_() const;
  void step(float dt) override;














  void draw(float x, float y, float w, float h) override;










  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;
  bool can(Input &i) override;
};

// ---- a stove with three places: pasta that is done when it is done, or eggs the way somebody wants them ----
struct Stove : Play {
  bool eggs;
  struct Pan {
    float u = 0, need = 6, turned = -1;  // turned: when the egg was
    int want = 0, dish = 0;              // eggs: 0 sunny side up, 1 over easy, 2 over hard
    float rest = 0;
  } pan[3];
  int cur = 0, out = 0, all;
  static constexpr float SET = 4;
  explicit Stove(bool e);
  const char *name() const override;
  const char *why() const override;
  void begin() override;


  void fill(Pan &p);
  // how far the thing is: -1 raw, 0 right, 1 too late
  int ripe(const Pan &p) const;






  void step(float dt) override;

























  void draw(float x, float y, float w, float h) override;























  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;
  bool can(Input &i) override;








};

// ---- six groups at the door and a room ----
struct Seats : Play {
  struct Table {
    int seats;
    const char *what;
    int who = -1;
  };
  struct Group {
    int n;
    const char *wish;
  };
  std::vector<Table> tab{{2, "window"}, {2, "quiet"}, {4, "window"}, {4, "patio"}, {6, "quiet"}, {8, "patio"}};
  std::vector<Group> grp;
  int at = 0, cur = 0;
  Seats() { most = 2; }
  const char *name() const override;
  const char *why() const override;
  void begin() override;
  void fill();




  bool fits(const Group &g, const Table &q) const;
  bool solves(int a) const;









  void step(float) override;

















  void draw(float x, float y, float w, float h) override;














  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;
  bool can(Input &i) override;








};

// ---- a sole and a machine with a beat ----
struct Stitch : Play {
  static constexpr int ALL = 44;
  int n = 0, sewn = 0;
  float u = -1.6f;
  bool hit = false;
  std::vector<char> seam;
  Stitch() { most = 5; }
  const char *name() const override;
  const char *why() const override;
  float gap() const;
  void step(float dt) override;














  void draw(float x, float y, float w, float h) override;














  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;
  bool can(Input &i) override;
};

// ---- a question and four answers ----
struct Quiz : Play {
  struct Q {
    std::string ask;
    std::vector<std::string> say;  // the first is right
    std::string sorry;
  };
  const char *title, *lost;
  std::vector<Q> q;
  float secs;  // for each, 0: as long as he likes
  int n = 0, cur = 0;
  float left = 0;
  std::vector<int> order;
  Quiz(const char *title_, const char *lost_, std::vector<Q> q_, int most_, float secs_ = 0) : title(title_), lost(lost_), q(std::move(q_)), secs(secs_) { most = most_; }
  const char *name() const override;
  const char *why() const override;
  void begin() override;



  void next();



  void step(float dt) override;








  void draw(float x, float y, float w, float h) override;









  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;
  bool can(Input &i) override;
};
std::string money2(int cents);
struct Change : Quiz {  // quick change at a stall
  Change() : Quiz("THE TILL", "The till is out, and not by a little", {}, 3, 13) {}
  void begin() override;








};
// Four slips, one line in each is wrong.
struct Slips : Play {
  struct Row {
    std::string what;
    int n, each, sum;
  };
  std::vector<Row> row;
  int no = 0, cur = 0, off = 0;
  Slips() { most = 2; }
  const char *name() const override;
  const char *why() const override;
  void begin() override;
  void next();












  void step(float) override;






  void draw(float x, float y, float w, float h) override;










  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;
  bool can(Input &i) override;
};

// ---- a stone over its setting ----
struct Claws : Play {
  vec2 p{0, 0}, v{0, 0}, push{0, 0};
  float k = 0, pushT = 0;
  int claw = 0;
  const char *name() const override;
  const char *why() const override;
  void step(float dt) override;













  void draw(float x, float y, float w, float h) override;













  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;
  bool can(Input &i) override;




};

// ---- a cabinet that wants to be neither dry nor wet ----
struct Humid : Play {
  float v = 58, d = 0, held = 0, drift = -1, driftT = 0;
  Humid() { most = 2; }
  const char *name() const override;
  const char *why() const override;
  static constexpr float LOW = 66, HIGH = 73, LONG = 30;
  void step(float dt) override;









  void draw(float x, float y, float w, float h) override;








  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;
  bool can(Input &i) override;



};

// ---- the chair: he does what the one with the scissors says, and nothing else ----
struct Chair : Play {
  struct Ask {
    const char *text;
    int key;  // held while it is asked, -1: nothing at all
  };
  static const std::vector<Ask> &all();





  int n = 0;
  float u = 0, held = 0;
  bool told = false;
  const char *name() const override;
  const char *why() const override;
  static constexpr int WAY[] = {K_LEFT, K_RIGHT, K_UP, K_DOWN, K_ACT};
  void step(float dt) override;














  void draw(float x, float y, float w, float h) override;










  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;
  bool can(Input &i) override;



};

// ---- a light and somebody who does not stand still ----
struct Follow : Play {
  vec2 p{0, 0}, v{0, 0}, go{0, 0}, l{0, 0}, lv{0, 0};
  float turnT = 0, held = 0, dark = 0;
  Follow() { most = 1; }
  const char *name() const override;
  const char *why() const override;
  static constexpr float LONG = 35;
  void step(float dt) override;











  void draw(float x, float y, float w, float h) override;









  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;
  bool can(Input &i) override;




};

// ---- laser tag: seven pillars, a dark hall, and other grown people who take it seriously ----
struct Tag : Play {
  static constexpr int N = 7;
  struct Foe {
    int at = 0;
    float u = 0, wait = 1, shot = 1.1f;  // u: since he looked round his corner
    bool out = false;
  } foe[3];
  int me = 3, hits = 0;
  float beam = 0, theirs = 0, cool = 0;
  int col = 0, beamAt = 0;
  const char *name() const override;
  const char *why() const override;
  void begin() override;


  void step(float dt) override;
































  void draw(float x, float y, float w, float h) override;


















  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;
  bool can(Input &i) override;










};

// ---- four ropes and a tent ----
struct Ropes : Play {
  float v[4] = {.2f, .85f, .3f, .75f}, calm = 0, gustT = 0;
  int cur = 0, gusts = 0;
  Ropes() { most = 3; }
  const char *name() const override;
  const char *why() const override;
  static constexpr float LOW = .42f, HIGH = .62f;
  void step(float dt) override;





















  void draw(float x, float y, float w, float h) override;











  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;
  bool can(Input &i) override;







};

// ---- a cut to a weight ----
struct Cut : Play {
  std::vector<float> thick;
  float at = 0, want = .45f, got = 0, showT = 0;
  int n = 0;
  float dir = 1;
  const char *name() const override;
  const char *why() const override;
  void begin() override;
  void next();





  float upTo(float x) const;




  void step(float dt) override;















  void draw(float x, float y, float w, float h) override;












  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;
  bool can(Input &i) override;
};

// ---- twelve sausages, hot in the middle ----
struct Grill : Play {
  float done_[12] = {};
  int cur = 5, held = -1;
  int black = 0;
  Grill() { most = 4; }
  const char *name() const override;
  const char *why() const override;
  static float heat(int i);



  void step(float dt) override;


















  void draw(float x, float y, float w, float h) override;











  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;




  bool can(Input &i) override;










};

// ---- water that comes slowly and stops late ----
struct Trays : Play {
  float v[6] = {}, line[6], flow = 0;
  int n = 0;
  bool ran = false;
  const char *name() const override;
  const char *why() const override;
  void begin() override;


  void step(float dt) override;







  void next();



  void draw(float x, float y, float w, float h) override;









  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;
  bool can(Input &i) override;
};

// ---- two prints of one plan ----
struct Prints : Play {
  struct Bit {
    float x, y;
    int kind;  // 0 door, 1 window, 2 wall across, 3 wall down, 4 stairs, 5 bath
  };
  static constexpr int NX = 6, NY = 4;
  int a[NX * NY], b[NX * NY], cur = 0, found = 0;
  bool seen[NX * NY] = {};
  Prints() { most = 5; }
  const char *name() const override;
  const char *why() const override;
  void begin() override;









  void step(float) override;






  static void bit(int k, float x, float y, float s, vec4 c);









  void draw(float x, float y, float w, float h) override;












  std::vector<std::pair<const char *, const char *>> keys() const override;
  std::string state() const override;
  bool can(Input &i) override;




};
}  // namespace tale
bool playKeys(const Input &in);
