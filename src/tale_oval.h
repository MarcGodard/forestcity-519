#pragma once
// LEFTS ONLY: a dead stock car, a man with a big lawn, and number 8, who is always in front. Plan: llm-wiki/tales/lefts-only.md
// Two laps of its own at the speedway (learning her line, six laps against her) and a pit stop stand here; whoever drives there is Speedway::solo().
       int crewPaint();  // below; racing.h asks for it
namespace tale {
namespace oval {
enum { EARL, DENISE, CORA, RUDY, MAUDE, HERS };  // HERS: Denise once she has moved in
enum { RUST = 0x6f4a33, PRIMER = 0x8b8e90, GREEN = 0x2f7a3a, YELLOW = 0xf0c419, CREAM = 0xd8c8a4, EIGHT = 0x1d4fa3 };  // the first five are those of car number 1 in stock.h
extern  const Spot LAWN , BESIDE , FIELD , SPOT0 , HEAP ,
                  INFIELD , PITS , OWN , EIGHTS , ROAD , VAN , SOD , COFFEE ;

Look own(Look l);



Look earl();



Look denise();



Look cora();



Look rudy();



Look maude();



Cond at_(int from, int to);


Cond placed(int from, int to);


extern  const Cond raced, winter;
bool on_(int chapter);
extern  const Cond dark;
extern  const Cond racing;  // both cars are at the track, or on it
extern  const Cond coffee;  // that night Rudy cooks for three

// ---- 1. what he hears behind him ----
struct Heard {
  float x, z, R;
  int who, noise, thing;
  const char *text;
};
extern  const Heard NOISE[5] ;
Step towHome();





















// ---- where the two turns are: turn in, the inside, and out at the wall again ----
struct Turn {
  float in, mid, out;
};
const Turn *turns();





















float ahead(float a, float b);




// ---- somebody's laps: what the clock says, and how he took the last turn ----
struct Laps {
  int hint = -1, laps = -1;  // -1: has not been over the line
  float s = 0, left = 0, t = 0, off = 0, last = 0, best = 0, v = 0;
  float half[2] = {}, slow = 99, in = 0, mid = 0, out = 0, fast = 0, close_ = 0, all = 0;
  bool clean = false, seen = false;
  int turn = -1;  // the one he has just come out of, for one tick
  // true: a lap is over, `last` 0 if it does not count
  bool step(const Vehicle &c, float dt);
























};
extern  Laps his, hers;
extern  Speedway::Entry eight;
extern struct Trace {  // how she went, every four metres
  float left = 0, v = 0;
  bool on = false;
} way[256];

// Number 8 laps, no faster than cap. He is in her eyes, see Speedway::guest.
Vehicle *lap8(Run &r, float cap, float dt);



























void still8(Run &r);



void park(Run &r, int slot, const Spot &p);

// What she would say about the turn he has just come out of. good: he was on her line
const char *about(const Laps &q, bool &good);











bool done_for(const Vehicle &c);
// Nobody has to begin again for a dent: in the dark Earl beats it out, and the car rolls on the back stretch. True while that lasts.
bool rolling(Run &r, const char *words, int &state, bool both = false);













// ---- 3. three laps behind her, and more if he makes it up as he goes ----
bool behind(Run &r, float dt);














































// ---- 3. alone, against the clock ----
static constexpr float WALL = 24, MORE = 21.5f;
bool alone(Run &r, float dt, float wall);
















































// ---- 4. four wheels against her watch: old one off, to the pile, new one back, tight ----
static constexpr float WATCH = 60;
bool wheels(Run &r, float dt);
























































































// ---- 5. she sees only what he lights ----
// T after a night in a cell or a hospital bed: it is day by then. This happens at night, so the next one comes.
void night(Run &, float);



bool lights(Run &r, float dt);

























































// ---- 8. six laps, two cars ----
static constexpr int DUEL = 6;
bool duel(Run &r, float dt);









































































// ---- Earl's rake: upright before him while he stands by a heap, over the leaves while he works ----
extern  struct Rake {
  vec3 top, head;
  float phase = 0, down = 0, seen = -9;  // seen: gTime when he last had it
} tool;
void raking(vec3 heap, float dt);














void drawRake(MB &b);








// ---- cones at her turn in, at the inside and at the way out; what lies on the lawn in the fall ----
extern  const Spot LEAVES[5] ;
void draw(Run *r, const Memory &m, MB &b, const Snap &, const View &v);






























































Step rake(int i, const char *task);


Step raked(int n);



Step coat(int minutes);
















// ---- once all is over: two cars on a lawn, and somebody who looks at his ----
void lawn(Run &r);















extern  const Story S ;
extern  Add add;
}  // namespace oval
}  // namespace tale
// The paint of his own race car once Earl brings it to the shed on race nights, -1: he has none.
int crewPaint();








