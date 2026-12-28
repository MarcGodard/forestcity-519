#pragma once
// OAK STREET: neighbours in one street through a year, seven chapters. The plan with all its lines is llm-wiki/tales/oak-street.md.
// What it needs beside the table of stories.h: snow that is shovelled lane by lane, a street without current (Renderer::outage), a dog (stray.h), a bench in the
// middle of a closed street, somebody who follows him through a house. All that lives in `now` and goes when the chapter ends.
namespace tale {
namespace oak {
enum { HALINA, TERRENCE, SAM, JOY, MARCEL, BETH, BABCIA };  // the last: Halina again, where she has moved to
       const Story &story();
Run *run();

// ---- her house: one of those for sale, open and furnished. Its coordinates: x inwards from the front door, z to the right, y from the ground ----
int houseNo();








const Kit::Home *house();
vec3 in(float x, float z);



float faces(vec3 from, vec3 to);
const Kit::Home::Room *room(int kind);






vec3 inRoom(int kind, float v, float along = 0);



void stand(Run &r, int who, vec3 p, float yaw, int pose = 0, float up = 0);





void him(vec3 p, float yaw);



void lookAt(int who, vec3 p);



// In the dark: f, and so many minutes later.
Step cut(std::function<void(Run &)> f, int minutes = 0);














// ---- snow on a drive, pushed off with a shovel: he holds E and walks ----
struct Drive {
  vec3 o;      // the middle of its edge to the street
  float yaw, L, W, deep;
  int nu = 0, nv = 0;
  std::vector<float> h, y;  // of cells of CELL m; the ground at their corners
  float all = 0;
  bool done = true;
  static constexpr float CELL = .3f;
  vec3 f() const;
  vec3 s() const;
  vec3 mid() const;
  vec3 at(float u, float v) const;
  void fill();











  static float rag(int i, int j);
  static float W_(vec3 p);
  float left() const;




  float push(vec3 b, vec3 d, float dt);















  void draw(MB &b) const;







































};
extern  Drive drives[4] ;  // hers, Sam's, that of the young ones, and what the plough leaves before hers
extern  const char *const DRIVE[4] ;

// ---- somebody or something that comes behind him: along the way he went, so it finds every door he found ----
struct Trail {
  std::vector<vec3> p;
  size_t k = 0;
  void lay(vec3 q);


  bool next(vec3 me, float keep, vec3 &to);






  void clear();
};

extern  Stray kevin;
extern  struct Now {
  bool shovel = false, push = false;
  float load = 0, t = 0, scrape = 0, dark = 0;
  int said = 0, sam = 0;       // sam: 0 not yet, 1 on his way, 2 there, 3 out of the car
  int candles = 0;             // how many burn in town
  bool gen = false, supper = false, party = false;
  Trail trail;
  int seat[4] = {-1, -1, -1, -1};
  int dog = 0, spooks = 0;     // dog: 0 none, 1 waits in the park, 2 flees, 3 eats, 4 comes along, 5 sits in the car, 6 is home, 7 went home by himself
  float fear = 0, barkT = 0, dogT = 0;
  int away = -1;
  bool lift = false;
  bool pot = false;  // the plant is out, at p
  vec3 potAt{0, 0, 0};
} now;
extern  std::vector<int> closed;  // lanes, while the street has its party
extern  int dug , job ;     // which drives he has to do; job: he does them after the end of the story

// ---- chapter 1: three drives before the street wakes up ----
int nearest();







void snowOn(int which);




void clearCars();








bool dig(float dt, const std::string &task);




























void samComes(Run &r, float dt);













































bool shovelling(Run &r, float dt);












// ---- chapter 3: Kevin ----
vec3 kevinHome();
bool lawn(vec3 &p);





void follow(Run *r, float dt);









































bool coax(Run &r, float dt);























































bool bringHome(Run &r, float dt);











// ---- chapter 4: the bench stands in the middle of the closed street, its left end to the barrier in the north, its right end to the food ----
extern  const vec3 BENCH;
static const float BENCH_YAW = (72 + 90) * PI / 180;  // the way they look, to the west: at their left hand is the south
vec3 seatAt(int k);
void shut(bool on);













bool onStreet(vec3 p);
void quiet();



bool seats(Run &r, float);















Step place(int k, const char *question);



Step sit(int k);













// ---- chapter 5: from room to room with BETH behind him ----
void behind(Run &r, float);











Step show(int kind, const char *task);










Step asked(const char *who, const char *question, const char *a, const char *b, int nth);



Cond frank();


Cond hisOwn();



// ---- things ----
void candle(MB &b, vec3 p, float k = 1);







void generator(MB &b, vec3 p, float yaw);















void barrier(MB &b, vec3 p, float yaw);










void bench(MB &b);
























void shovel(MB &b, const Skel &k, vec3 f, float yard);


















void parade();


// The drives once the story is over. Every tick before the stories, while E is still to be had: stays() ends 60 m from her gate, the last drive is further off.
void work(float dt);













// Every tick, from game.h, whatever happens: what is his and the street's while a chapter lasts, and what goes with it.
void tick(Snap &s);


































































































void draw(Run *r, const Memory &m, MB &b, const Snap &s, const View &v);





























































Look halina();



Look terrence();



Look sam();



Look joy();



Look marcel();



Look beth();



Cond moved(bool yes);






// What is left of it: the drives on a snowy morning, once a day, and soup on Sundays.
void stays(Run &r);
















Story make();










































































































































































































































const Story &story();



extern  Add add;
}  // namespace oak
}  // namespace tale
bool storyHouse(vec2 door);






