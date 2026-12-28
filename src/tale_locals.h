#pragma once
// SMALL TASKS AT LOCAL BUSINESSES, one each: llm-wiki/locals.md. Everybody in
// them is made up. The first word of a line is its switch. NOT_YET: nobody
// stands there, nothing is offered, nothing is on the page. AGREED only when
// that business has said yes.
namespace tale {
namespace locals {
constexpr Switch NOT_YET = OFF,
                 AGREED = ON; // not YES: Cocoa has a macro of that name
enum { A, B, C_, D };         // people of a task, in the order of its list
template <unsigned SEED, int FEM, int AGE, unsigned TOP,
          unsigned LEGS = 0x2a2b30>
static Look one() {
  return folk(SEED, FEM, AGE / 100.f, 1 + SEED % 3, TOP, LEGS);
}
bool forced();

static const int ANY = 127, TUE_SAT = 0x7c, MON_FRI = 0x3e, SAT = 0x40;
When open(float from, float to, int days = ANY);
struct Task {
  Task(Switch yes, const char *key, const char *title, const char *about,
       std::vector<Person> who, When when, std::vector<Step> step, long pay,
       float good, const char *why, const char *end, std::vector<Car> car = {},
       std::function<void(Run *, const Memory &, MB &, const Snap &,
                          const View &)>
           draw = nullptr) {
    static std::deque<Story> keep; // they are kept by their address
    Story s{key,
            title,
            about,
            std::move(who),
            std::move(car),
            {{"do",
              title,
              A,
              nullptr,
              when,
              std::move(step),
              {{pay, good, why}},
              end}}};
    s.draw = std::move(draw), s.again = true;
    keep.push_back(std::move(s)), Add(keep.back(), forced() ? ON : yes);
  }
};
vec3 land2(vec2 p);

// ---- cones along a street: up to 40, and stop with the nose at each ----
struct Cones {
  vec2 a, u; // the start, and which way it goes
  std::vector<float> at;
  float side = 3.9f;
  int i = 0, miss = 0;
  bool fast = false;
  vec2 cone(size_t k) const;
  void draw(MB &b) const;

  bool step(Run &r, float);
};
bool court_open();

// ---- a clay court and the mat that is drawn over it ----
struct Court {
  static constexpr int NX = 36, NZ = 18;
  vec2 c{-1405.2f, 1480.25f}, u{.4154f, .9096f};
  char done[NX * NZ] = {};
  int n = 0;
  vec2 trail{0, 0};
  vec2 local(vec3 p) const;
  vec3 world(float x, float z) const;
  bool step(Run &, float);

  void draw(MB &b) const;
};
template <class T>
static Step with(std::shared_ptr<T> now, T fresh, const std::string &task) {
  return until(
      [=](Run &r, float dt) {
        if (r.t <= dt * 1.5f)
          *now = fresh;
        return now->step(r, dt);
      },
      task);
}
// ---- a wall and no tape ----
struct Paces {
  Spot from;
  int i = 0, miss = 0;
  bool here = false;
  bool step(Run &r, float);
};
// ---- a car into a gap, by the hand's breadth ----
struct Gap {
  vec2 at;
  float yaw;
  bool step(Run &r, float);
};

extern std::shared_ptr<tale::locals::Cones> cones;
extern const Cones ROW;
extern std::shared_ptr<tale::locals::Court> court;
extern std::shared_ptr<tale::locals::Paces> paces;
extern std::shared_ptr<tale::locals::Gap> gap;
extern float frame;    // how well the picture car has been in the picture
extern const vec2 LOT; // the paving beside the shop
static const float LOTYAW = 62 * PI / 180;
Spot lot(float along, float out,
         float yaw); // metres to the left as one comes out, and out
// ---- the road of the film is closed while it runs: nobody new drives in, and
// who is there goes while it is dark or out of sight ----
struct Road {
  vec2 a{-6690, -7728},
      u{-.9285f, .3714f}; // from the picture car, the way it goes
  std::vector<int> lane;
  bool on_(vec3 p, float wide) const;
  void step(bool shut);
};
extern Road road;
extern const vec2 PIPE;

extern const Task ALL[27];
void roads();
} // namespace locals
} // namespace tale
