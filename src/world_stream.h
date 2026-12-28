#pragma once
// ---- the loaded city ---------------------------------------------------------
       void paintBikes();
       void paintPlaces();
       void paintBurgle();  // burgle.h
#include <future>

enum TileKind { TK_BLOCK, TK_SHORE, TK_EAST, TK_PARK, TK_EDGE_N, TK_EDGE_S, TK_BRIDGE, TK_JERSEY, TK_WATER, TK_TOWN, TK_LAND };  // TK_TOWN: tile a, b of a city pack. TK_LAND: what lies beyond the loaded ones
struct Tile {
  enum State { EMPTY, QUEUED, BUILT, LIVE };
  int id = 0;
  TileKind kind = TK_BLOCK;
  int a = 0, b = 0;
  float x0 = 0, x1 = 0, z0 = 0, z1 = 0;
  std::atomic<int> state{EMPTY}, afar{EMPTY};  // afar: the far look, which a city pack loads and drops too
  Cooked cf;
   // a, b: which block, street or cell of its kind
  GpuMesh mesh, glass, far;
  Kit *kit = nullptr;
  Cooked cm, cg, rm, rg;
  std::vector<Light> rl;  // with rm: a roof that is down gives no light
  std::atomic<int> again{EMPTY};  // rm, rg: the look of a loaded tile after damage to a building, on its way
  bool stale = false, staleFar = false;
  // The lawn trees and fences of one 64 m square in one mesh. Hundreds of them as things of their own cost milliseconds, most of it in the shadow maps; so they stand
  // here, and what is felled is wiped out of its square.
  struct Wood {
    GpuMesh m;
    Cooked c;
    std::vector<std::array<int, 3>> at;  // of each thing in it: its place among the props of the tile, first corner, how many
  } wood[18];  // the last two: wires and transformers, see wires.h, and low walls
  std::vector<Kit::Ledge> ledges;
  std::vector<Kit::Cable> cable;
  int made = 0;  // how often it has been put up
  GpuMesh bank, rink;  // ploughed snow, and ice, made when first wanted
  std::future<Cooked> shovel;
  Cooked heaps;
  size_t sentBank = 0;
  int cleared = 0;  // the banks: 1 on their way, 2 going to the card, 3 there
  int sol0 = 0, nsol = 0, rail0 = 0, nrail = 0, prop0 = 0, nprop = 0;
  struct Fallen {  // heights of its walls and ledges before a building came down, by index
    std::vector<std::pair<int, vec3>> wall;
    std::vector<std::pair<int, std::vector<float>>> rail;
  };
  std::map<int, Fallen> fallen;
  std::vector<Emitter> emit;
  std::vector<Light> lights;
  vec4 fountain{0, 0, 0, 0};
  float d = 0, swap = -9;
  int part = 0;      // which of its meshes is on the way to the card, see World::send
  size_t sentFar = 0, sent = 0;  // and how much of that one is there
  bool going = false;  // swap: when its near and far looks last changed places; going: on the way back to the far one
  float dist(vec3 p) const;



};
// Hands out runs of consecutive slots, so indices into the shared arrays stay valid while a tile is loaded.
struct Slots {
  std::vector<std::pair<int, int>> gap;
  int top = 0;
  int take(int n);












  void give(int a, int n);

















};

struct World {
  static constexpr float GC = 8, PAD = 1.3f, NEAR_R = 150, DROP_R = 230, SWAP = .7f;
  static const int GX = 512, GZ = 512;  // collision cells; NEAR_R: tiles closer than this are built in full, and dropped beyond DROP_R; SWAP: seconds in which
                                        // one look melts into the other
  std::vector<Solid> sol;
  std::vector<Rail> rails;
  std::vector<Prop> props;
  std::vector<Emitter> emit;
  Slots sSol, sRail, sProp;
  std::vector<std::vector<int>> cell, rcell;
  mutable std::vector<uint32_t> mark;
  mutable uint32_t stamp = 0;
  std::vector<std::unique_ptr<Tile>> tile;
  vec3 fountain = gTown.on ? vec3{1e5f, 0, 1e5f} : vec3{-17, 0, 18.5f};
  float fountainR = 3.7f, fountainY = .42f;
  int version = 0;
  GpuMesh propMesh[PR_COUNT], propGlass[PR_COUNT];
  Kit proto[PR_COUNT];
  struct Own {  // the part of a prop that is its own: names on it
    int kind;
    uint32_t tag;
    GpuMesh m, off;
  };
  std::deque<Own> own;
  std::unordered_map<uint64_t, int> ownAt;
  static constexpr int OWN0 = 10000;  // a flying piece from here on is own[mesh - OWN0] with the prop it hangs on
  void label(Prop &q);


  static bool hasAd(int kind);  // their tag is a place, see Ads::spot
  int ownOf(int kind, uint32_t tag);




  // Offers what an ad spot shows to the counting of views.
  static void adSeen(int kind, uint32_t spot, const mat4 &X);









  // Billboards of a tile that is not built yet: they are seen from much farther off than anything else at the road.
  void farBoards(const Tile &t, vec3 eye);












  const GpuMesh *ownMesh(int i);




  // The same without current, for what lies on the ground.
  static Mesh unlit(Mesh m);








  GpuMesh propOff[PR_COUNT];
  const GpuMesh *offMesh(int kind);



  const GpuMesh *ownOff(int i);




  int live = 0;  // version changes whenever the loaded set does

  // ---- queries. Indices into sol, rails and props stay valid while their tile is loaded ----
  // A window that wraps round: only what is near the player is ever loaded, so a map of any size shares these cells. Loops count whole cells and wrap at the end.
  static int cx(float x);
  static int cz(float z);
  static int slotOf(int a, int b);
  // Calls fn(index, solid) for every solid whose footprint may come within r of (x, z); fn returns true to stop.
  template <class F>
  void near(float x, float z, float r, F &&fn) const {
    if (r <= PAD) {
      for (int i : cell[slotOf(cx(x), cz(z))])
        if (fn(i, sol[i])) return;
      return;
    }
    stamp++;
    int a0 = cx(x - r), a1 = cx(x + r), b0 = cz(z - r), b1 = cz(z + r);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++)
        for (int i : cell[slotOf(a, b)])
          if (mark[i] != stamp) {
            mark[i] = stamp;
            if (fn(i, sol[i])) return;
          }
  }
  template <class F>
  void railsNear(float x, float z, float r, F &&fn) const {  // fn(index, rail)
    std::vector<int> seen;
    int a0 = cx(x - r), a1 = cx(x + r), b0 = cz(z - r), b1 = cz(z + r);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++)
        for (int i : rcell[slotOf(a, b)])
          if (std::find(seen.begin(), seen.end(), i) == seen.end()) {
            seen.push_back(i);
            fn(i, rails[i]);
          }
  }
  std::vector<int> list(vec3 p, float r) const;







  std::vector<int> railList(vec3 p, float r) const;




  void over(float x, float z, float yMax, Ground &g) const;


















  Ground groundTown(float x, float z, float yMax) const;









  // The highest surface at (x, z) that is not above yMax; the land itself when nothing stands there.
  Ground ground(float x, float z, float yMax) const;





  bool cone(const Solid &s) const;

  // only cars feel traffic cones and the posts of bicycle lanes; whoever walks or rolls into one kicks it over
  // Push a vertical capsule out of anything taller than a step. Returns the summed push direction. r up to 1.3 m.
  bool collide(vec3 &p, float r, float step, float height, vec3 &nOut, int ignore = -1, int *who = nullptr) const;


















  float ray(vec3 o, vec3 d, float maxT, bool all = false,
            int *who = nullptr) const;































  // As ray, but the land counts too.
  float sight(vec3 o, vec3 d, float maxT, bool all = false) const;








  bool clear(vec3 a, vec3 b) const;





  // ---- props ----
  // Takes a broken prop out of the world; whoever knocked it down spawns the flying piece.
  void breakProp(int i);
















  static constexpr float HEAP = .13f;  // how high a low wall still is when it has been run down
  void crumble(int i);










  GpuMesh rubble[5][3], block[5];  // of low walls, by colour: what is left, and a whole stretch a metre long, high and wide
  void drawLedge(const Tile &t, const Prop &q);


















  static bool inWood(int kind);
  std::vector<int> felled;  // since the last picture
  std::vector<int> polesDown;  // every one that lies there now: their wires are down, see wires.h
  int linesVer = 0;
  static int woodAt(const Tile &t, vec3 p);
  // What a bough must not grow into: walls, wires, and the room buses need over a road.
  struct InWay {
    std::vector<const TownHouse *> house;
    struct Wire {
      vec2 a, b;
      float top;
    };
    std::vector<Wire> wire;
    InWay(const Tile &t, vec2 lo, vec2 hi) {
      const float M = 11;
      for (int j = std::max(0, t.b - 1); j <= std::min(gTown.nz - 1, t.b + 1); j++)
        for (int i = std::max(0, t.a - 1); i <= std::min(gTown.nx - 1, t.a + 1); i++) {
          const TownTile &o = gTown.get(i, j);
          const auto off = [&](vec2 p, vec2 q) { return p.x > hi.x + M || p.y > hi.y + M || q.x < lo.x - M || q.y < lo.y - M; };
          for (auto &h : o.house) {
            vec2 p{1e9f, 1e9f}, q{-1e9f, -1e9f};
            for (vec2 v : h.p) p = {std::min(p.x, v.x), std::min(p.y, v.y)}, q = {std::max(q.x, v.x), std::max(q.y, v.y)};
            if (!off(p, q)) house.push_back(&h);
          }
          for (auto &w : o.wire) {
            const vec2 a = gTown.wireEnd({w.x, w.y}), b = gTown.wireEnd({w.z, w.w});
            if (!off({std::min(a.x, b.x), std::min(a.y, b.y)}, {std::max(a.x, b.x), std::max(a.y, b.y)})) wire.push_back({a, b, Kit::mainPole(a) ? 13.f : 11.3f});
          }
        }
    }
    static float off(vec2 p, vec2 a, vec2 b);



    bool operator()(vec3 p, float foot, bool leaves) const;

















  };
  Cooked woodMesh(const Tile &t, const Prop *q, int n, int c, std::vector<std::array<int, 3>> &at) const;







































  void clearFelled();
























  static void place(const Kit &k, const Prop &q, std::vector<Solid> &so, std::vector<Rail> &ra,
                    std::vector<Emitter> *em, int id = -1);

























  // ---- tiles ----
  void addTile(TileKind k, int a, int b, float x0, float x1, float z0, float z1);











  static constexpr float FAR_R = 1500, FAR_DROP = 1750;  // city packs only
  void listTiles();




























  static void buildNear(const Tile &t, Kit &k);
































  static void buildFar(const Tile &t, Kit &k);


































  void seat(Kit &k) const;
















  // A finished tile with the solids and edges of its props.
  Kit *assemble(const Tile &t) const;





  // Everything a worker can do for a tile without touching the World.
  void prepare(Tile &t) const;






















  struct Waste {
    Kit *kit;
    Cooked mesh, glass;
    std::vector<Cooked> wood;
  };
  std::deque<Waste> waste;
  // Its meshes to the card, at most room bytes of them. True once all are there.
  static bool send(Tile &t, size_t &room);








  void commit(Tile &t);






































































  template <class F>
  static void eachCellOf(const Rail &r, std::vector<std::vector<int>> &g, F &&f) {
    int last = -1;
    for (float s = 0;; s += GC * .45f) {
      vec3 p = r.at(std::min(s, r.total));
      int c = slotOf(cx(p.x), cz(p.z));
      if (c != last) f(g[c]);
      last = c;
      if (s >= r.total) break;
    }
  }
  template <class F>
  void eachCell(const Rail &r, F &&f) {
    eachCellOf(r, rcell, f);
  }
  void drop(Tile &t);









































  // Whatever was knocked over near here stands again: those tiles are put up anew at the next stream().
  void restore();










  void relist();






  // ---- workers ----
  bool hold = false;
  std::vector<std::thread> pool;
  std::mutex mx;
  std::condition_variable cv;
  enum Job { NEAR, FAR_, AGAIN, WASTE };
  std::deque<std::pair<Tile *, int>> jobs;
  std::deque<std::function<void()>> errands, idle;  // for whoever needs a worker for something else; tiles go first, and idle things last
  void errand(std::function<void()> f);






  // Where the street lamps of the whole city stand, for Renderer::farLamps(): the workers read through the pack while they have nothing better to do, which takes
  // some seconds after the start.
  std::vector<vec4> lampAt;
  std::atomic<int> lampJobs{0};
  size_t lampSent = 0;
  float lampT = 0;
  bool lampNew = false;
  // One that lies on the ground is no light from afar either, until its street is built anew.
  void lampOut(vec3 foot, bool out);




  static float sq2(float a, float b);
  static bool isLamp(int k);
  void findLamps(vec3 from);




























  void sendLamps();







  std::vector<int> redone;  // tiles whose near look has just been made anew after damage, for holes.h
  bool stop = false;
  int workers = 1;
  void run();










































  void shut();








  ~World() { shut(); }  // whichever way the program ends
  template <class F>
  static void parallel(int n, F &&f) {
    int k = std::max(1, (int)std::thread::hardware_concurrency());
    std::atomic<int> at{0};
    std::vector<std::thread> v;
    for (int i = 0; i < k; i++)
      v.emplace_back([&] {
        for (int j; (j = at++) < n;) f(j);
      });
    for (auto &t : v) t.join();
  }

  // Gardens as seen from the air, N metres of them that repeat: r roofs, g crowns, b light and shade (half: as it is), a the crowns of a wood.
  // It fades to its average by its smaller copies, as houses do in the distance.
  static std::vector<uint8_t> strewn(int N);













































  // What lies beyond FAR_R: the overview of the pack, 8 m to a point.
  void farPicture();


































  void init(const std::function<void(float)> &show);







































































  // City packs: the far look of every tile within FAR_R, nearest first, a few at a time.
  vec3 ahead{1e6f, 0, 1e6f};  // where he is about to find himself: that place is built as well, so that nothing has to wait for it. 1e6: nowhere
  void farStream(vec3 p, bool block);











































  // Can a fallen building stand again right now? Yes where its walls are kept, or where nothing is built near; else later, or the whole tile would blink.
  bool ready(int id) const;





  // A building of this number has changed: its tile is made anew, seen from near and from afar. What falls stops standing in the way at once.
  // up: it had fallen and stands again.
  void changed(int id, bool down, bool up = false);












































  int homeTime = -1;  // what hangs on the houses goes with the date, see Kit::homeTime
  void mend();






























  // The rink melts in spring: its solids sink a kilometre, and come back with the winter.
  void ice(vec3 p);













  // The same with what stands at the fair in its days of September.
  void fair(vec3 p);








  // Keeps the right tiles loaded around p; v lets it look ahead. Call once per frame. With block set it finishes everything in range before returning.
  void stream(vec3 p, vec3 v, bool block = false);


























































  std::vector<vec3> noSignal;  // feet of the signal posts that lie on the ground in this picture
  bool signalDown(vec3 post) const;




  void drawProps(const Tile &t, vec3 eye, vec3 fwd);




























  // Whether the streets within r of p stand, and the look from afar of everything within far. For films, which can wait.
  bool whole(vec3 p, float r, float far) const;








  // Hands this frame's static geometry and props to the renderer.
  float horWant[32] = {}, horT = -1, horNow = 0;  // horT: when it was last looked at, from horAt
  vec3 horP{1e9f, 0, 0}, horAt{1e9f, 0, 0};
  // For the shaders' envAt: in 32 directions, the sine of the angle up to the highest roof within 200 m of the eye.
  void horizon(vec3 eye);





































  void draw(vec3 eye, vec3 fwd);
















































































};
extern  World W;
// ---- what just happened ------------------------------------------------------
// Systems tell each other things through this list. Events raised during one tick can be read by everyone until the end of the next.
enum EvType {
  EV_CRASH,
  EV_PED_HIT,
  EV_PED_SCARED,
  EV_SHOT,
  EV_PUNCH,
  EV_JACK,
  EV_ENTER,
  EV_EXIT,
  EV_HORN,
  EV_PROP,
  EV_WRECKED,
  EV_EXPLODE,
  EV_TRICK,
  EV_BAIL,
  EV_WASTED,
  EV_BUSTED,
  EV_SPLASH,
  EV_NEARMISS,
  EV_AIR,
  EV_CASH,
  EV_COP_HIT
};
struct Event {
  int type;
  vec3 p;
  float mag;
  int who, by;
};  // who: vehicle, pedestrian or prop index; by: 0 the player, -1 nobody in particular, else a DriverKind. mag: closing speed, points, seconds or dollars as
    // fits the type
struct EventBus {
  std::vector<Event> now, last;
  void push(int t, vec3 p, float mag = 0, int who = -1, int by = -1);


  void flip();



};  // read `last`
extern  EventBus gEvents;

// After dark: pools of warm light under the lantern posts nearest the camera. The posts are baked into the tiles; each leaves an emitter of kind 5 at its bell.
void lanternLights(vec3 eye);













