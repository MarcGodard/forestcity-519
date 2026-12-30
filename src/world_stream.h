// ---- the loaded city ---------------------------------------------------------
static void paintBikes();
static void paintPlaces();
static void paintBurgle();  // burgle.h
#include <future>
#include "mall_paths.h"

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
  std::vector<MallPaths> paths;
  std::vector<int> grilles;
  int minute = -1;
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
  float dist(vec3 p) const {
    float dx = std::max({x0 - p.x, 0.f, p.x - x1}), dz = std::max({z0 - p.z, 0.f, p.z - z1});
    return sqrtf(dx * dx + dz * dz);
  }
};
// Hands out runs of consecutive slots, so indices into the shared arrays stay valid while a tile is loaded.
struct Slots {
  std::vector<std::pair<int, int>> gap;
  int top = 0;
  int take(int n) {
    if (n <= 0) return 0;
    for (auto &g : gap)
      if (g.second >= n) {
        int a = g.first;
        g.first += n;
        g.second -= n;
        return a;
      }
    int a = top;
    top += n;
    return a;
  }
  void give(int a, int n) {
    if (n <= 0) return;
    gap.push_back({a, n});
    std::sort(gap.begin(), gap.end());
    std::vector<std::pair<int, int>> o;
    for (auto &g : gap) {
      if (!g.second) continue;
      if (!o.empty() && o.back().first + o.back().second == g.first)
        o.back().second += g.second;
      else
        o.push_back(g);
    }
    if (!o.empty() && o.back().first + o.back().second == top) {
      top = o.back().first;
      o.pop_back();
    }
    gap.swap(o);
  }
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
  std::vector<const MallPaths *> arcades;
  const MallPaths *mallAt(vec3 p) const {
    for (auto a : arcades)
      if (a->inside(p)) return a;
    // At the last step the upper slab still has a hole. Keep the crowd and pursuit alive.
    for (auto a : arcades)
      if (a->mall->above && fabsf(p.y - a->o.y - a->mall->roof) < 1 && a->hops[a->cell(p)] != MallPaths::outside) return a;
    return nullptr;
  }
  // The camera over a stairwell or against a wall is on neither floor. Its light stays that of the hall as long as there is one beside it.
  float hallK = 0, hallT = 0;  // how far its light has come up on people, and when that was
  vec3 hallEye;
  float hallAt = -9;  // when the one it looks at was last in a mall
  bool mallAround(vec3 p) const {
    if (arcades.empty() || mallAt(p) || gTime < hallAt || gTime - hallAt > 1.5f) return !arcades.empty() && mallAt(p);
    for (int i = 0; i < 16; i++) {
      const vec3 q = p + yawDir(i * PI / 4) * (i < 8 ? 2.5f : 6.f);
      for (float y : {0.f, -2.f, 2.f})
        if (mallAt(q + vec3{0, y, 0})) return true;
    }
    return false;
  }
  bool onMallRoof(vec3 p) const {
    for (auto a : arcades) {
      float y = a->o.y + a->mall->roof;
      if (!a->mall->above && p.y >= y - .2f && p.y < y + 6 && a->hops[a->cell(p)] != MallPaths::outside) return true;
    }
    return false;
  }
  vec3 fountain = gTown.on ? vec3{1e5f, 0, 1e5f} : vec3{-17, 0, 18.5f};
  float fountainR = 3.7f, fountainY = .42f;
  int version = 0;
  GpuMesh propMesh[PR_COUNT], propGlass[PR_COUNT], poleShape[4];
  int rollerId = -1;
  GpuMesh rollerMarker[2];  // standing and broken, ready for the frame of contact
  Kit proto[PR_COUNT];
  struct Own {  // the part of a prop that is its own: names on it
    int kind;
    uint32_t tag;
    GpuMesh m, off;
  };
  std::deque<Own> own;
  std::unordered_map<uint64_t, int> ownAt;
  static constexpr int OWN0 = 10000;  // a flying piece from here on is own[mesh - OWN0] with the prop it hangs on
  void label(Prop &q) {  // finds or makes the mesh for what is written on it
    if (q.tag) q.own = ownOf(q.kind, hasAd(q.kind) ? ads.tagOf(q.tag) : q.tag);
  }
  static bool hasAd(int kind) { return gTown.on && (kind == PR_SHELTER || kind == PR_SHELTER_B || Kit::isBoard(kind)); }  // their tag is a place, see Ads::spot
  int ownOf(int kind, uint32_t tag) {
    const auto [at, fresh] = ownAt.try_emplace((uint64_t)kind << 32 | tag, (int)own.size());
    if (fresh) own.push_back({kind, tag, {}});
    return at->second;
  }
  // Offers what an ad spot shows to the counting of views.
  static void adSeen(int kind, uint32_t spot, const mat4 &X) {
    if (!ads.online) return;
    const uint32_t tag = ads.tagOf(spot);
    const bool big = Kit::isBoard(kind), low = kind == PR_BB_FRAME;
    for (int f = 0; f < 2; f++) {
      const float s = f ? -1.f : 1.f;
      const vec3 c = big ? vec3{.3f * s, low ? Kit::BY + Kit::BH * .5f : Kit::MY + Kit::MH * .5f, 0} : vec3{(kind == PR_SHELTER ? 2 : 1.75f) + .07f * s, 1.25f, 0};
      ads.offer((uint64_t)spot << 1 | f, ads.of(tag, f), xform(X, c), norm(xdir(X, {s, 0, 0})), big ? low ? 4.3f : 5.2f : 1.3f);
    }
  }
  // Billboards of a tile that is not built yet: they are seen from much farther off than anything else at the road.
  void farBoards(const Tile &t, vec3 eye) {
    const auto i = ads.boardIn.find({t.a, t.b});
    if (i == ads.boardIn.end()) return;
    for (int k : i->second) {
      Ads::Board &b = ads.board[k];
      if (len(b.p - eye) > Ads::FAR) b.down = false;  // put up again where nobody sees it
      if (b.gone || b.down || len(b.p - eye) > Ads::FAR) continue;
      const int kind = PR_BB_FRAME + b.kind;
      const mat4 X = mTrans(b.p) * mQuat(qaxis({0, 1, 0}, -b.yaw));
      R.inst(&propMesh[kind], X, {1, 1, 1, -1});
      if (const GpuMesh *m = ownMesh(ownOf(kind, ads.tagOf(k + 1)))) R.inst(m, X);
    }
  }
  const GpuMesh *ownMesh(int i) {
    if (i < 0 || i >= (int)own.size()) return nullptr;
    if (!own[i].m.vb) own[i].m.upload(Kit::tagged(own[i].kind, own[i].tag));
    return own[i].m.n ? &own[i].m : nullptr;
  }
  // The same without current, for what lies on the ground.
  static Mesh unlit(Mesh m) {
    for (Vtx &v : m.v) {
      v.m[2] = 0;
      if (v.m[0] != M_GLOW && v.m[0] != M_SCREEN) continue;
      v.m[0] = M_PLAIN;
      for (int k = 0; k < 3; k++) v.c[k] /= 3;
    }
    return m;
  }
  GpuMesh propOff[PR_COUNT];
  const GpuMesh *offMesh(int kind) {
    if (!propOff[kind].vb) propOff[kind].upload(unlit(proto[kind].mesh));
    return &propOff[kind];
  }
  const GpuMesh *ownOff(int i) {
    if (i < 0 || i >= (int)own.size()) return nullptr;
    if (!own[i].off.vb) own[i].off.upload(unlit(Kit::tagged(own[i].kind, own[i].tag)));
    return own[i].off.n ? &own[i].off : nullptr;
  }
  int live = 0;  // version changes whenever the loaded set does

  // ---- queries. Indices into sol, rails and props stay valid while their tile is loaded ----
  // A window that wraps round: only what is near the player is ever loaded, so a map of any size shares these cells. Loops count whole cells and wrap at the end.
  static int cx(float x) { return (int)floorf((x + 2060) / GC); }
  static int cz(float z) { return (int)floorf((z + 1480) / GC); }
  static int slotOf(int a, int b) { return (b & (GZ - 1)) * GX + (a & (GX - 1)); }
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
  std::vector<int> list(vec3 p, float r) const {
    std::vector<int> o;
    near(p.x, p.z, r, [&](int i, const Solid &) {
      o.push_back(i);
      return false;
    });
    return o;
  }
  std::vector<int> railList(vec3 p, float r) const {
    std::vector<int> o;
    railsNear(p.x, p.z, r, [&](int i, const Rail &) { o.push_back(i); });
    return o;
  }
  void over(float x, float z, float yMax, Ground &g) const {  // lifts g onto whatever stands there
    bool on = false;
    for (int i : cell[slotOf(cx(x), cz(z))]) {
      const Solid &s = sol[i];
      float u, v;
      if (!s.local(x, z, u, v)) continue;
      if (s.heap) {
        if (g.id < 0 && !on) g.y += RUBBLE, g.surf = s.surf, on = true;
        continue;
      }
      float sl, y = s.top(u, &sl);
      if (y <= yMax && y > g.y && !cone(s)) {
        g.y = y;
        g.surf = s.surf;
        g.id = i;
        g.n = sl != 0 ? norm(vec3{-sl * s.cs, 1, -sl * s.sn}) : vec3{0, 1, 0};
      }
    }
  }
  Ground groundTown(float x, float z, float yMax) const {
    static const uint8_t surf[] = {SF_ASPHALT, SF_CONCRETE, SF_GRASS, SF_ASPHALT, SF_WATER, SF_GRASS, SF_DIRT, SF_DIRT, SF_GRASS, SF_GRASS, SF_ASPHALT, SF_CONCRETE, SF_CONCRETE, SF_CONCRETE, SF_DIRT, SF_GRASS, SF_CONCRETE, SF_ASPHALT, SF_ASPHALT, SF_ASPHALT};
    TownClass k;
    vec3 n;
    const float y = gTown.height(x, z, yMax, &k, &n);
    Ground g{y, n, surf[k], -1};
    if (g.surf == SF_GRASS && y < gTown.waterAt(x, z) + .32f) g.surf = SF_DIRT;  // mud at the edge of a creek
    over(x, z, yMax, g);
    return g;
  }
  // The highest surface at (x, z) that is not above yMax; the land itself when nothing stands there.
  Ground ground(float x, float z, float yMax) const {
    if (gTown.on) return groundTown(x, z, yMax);
    Ground g{terrainY(x, z), terrainN(x, z), inPark(x, z) ? Kit::parkSurf(x, z) : terrainFlat(x, z) ? SF_ASPHALT : SF_DIRT, -1};
    over(x, z, yMax, g);
    return g;
  }
  bool cone(const Solid &s) const {
    return s.prop >= 0 && (props[s.prop].kind == PR_CONE || props[s.prop].kind == PR_FLEX);
  }  // only cars feel traffic cones and the posts of bicycle lanes; whoever walks or rolls into one kicks it over
  // Push a vertical capsule out of anything taller than a step. Returns the summed push direction. r up to 1.3 m.
  bool collide(vec3 &p, float r, float step, float height, vec3 &nOut, int ignore = -1, int *who = nullptr) const {
    bool hit = false;
    nOut = {0, 0, 0};
    for (int i : cell[slotOf(cx(p.x), cz(p.z))]) {
      const Solid &s = sol[i];
      if (i == ignore || s.y0 > p.y + height || cone(s) || (s.ring && ignore >= 0 && sol[ignore].ring == s.ring)) continue;
      float u, v;
      if (!s.local(p.x, p.z, u, v, r) || s.top(clampf(u, -s.hx, s.hx)) <= p.y + step) continue;
      vec2 w;
      if (!s.push(p.x, p.z, r, w)) continue;
      vec3 q{w.x, 0, w.y};
      p += q;
      nOut += q;
      hit = true;
      if (who) *who = i;
    }
    if (hit) nOut = norm(nOut);
    return hit;
  }
  float ray(vec3 o, vec3 d, float maxT, bool all = false,
            int *who = nullptr) const {  // distance to the first solid along a ray; thin things only when all is set. The land is not included
    float best = maxT;
    stamp++;
    float hx = fabsf(d.x) > 1e-6f ? GC / fabsf(d.x) : 1e9f, hz = fabsf(d.z) > 1e-6f ? GC / fabsf(d.z) : 1e9f;
    int a = cx(o.x), b = cz(o.z);
    float gx = (o.x + 2060) / GC, gz = (o.z + 1480) / GC, tx = d.x > 0 ? (floorf(gx) + 1 - gx) * hx : (gx - floorf(gx)) * hx,
          tz = d.z > 0 ? (floorf(gz) + 1 - gz) * hz : (gz - floorf(gz)) * hz, t = 0;
    for (int guard = 0; guard < 1200; guard++) {
      for (int i : cell[slotOf(a, b)])
        if (mark[i] != stamp) {
          mark[i] = stamp;
          const Solid &s = sol[i];
          if ((s.thin && !all) || s.yb < s.y0) continue;
          float h = s.hit(o, d, best);
          if (h < best) {
            best = h;
            if (who) *who = i;
          }
        }
      t = std::min(tx, tz);
      if (t > best) break;
      if (tx < tz) {
        a += d.x > 0 ? 1 : -1;
        tx += hx;
      } else {
        b += d.z > 0 ? 1 : -1;
        tz += hz;
      }
    }
    return best;
  }
  // As ray, but the land counts too.
  float sight(vec3 o, vec3 d, float maxT, bool all = false) const {
    float t = ray(o, d, maxT, all);
    if (d.y > -.02f && terrainFlat(o.x, o.z) && terrainFlat(o.x + d.x * t, o.z + d.z * t)) return t;
    for (float s = 0; s < t; s += std::max(.5f, t / 40)) {
      vec3 p = o + d * s;
      if (p.y < terrainY(p.x, p.z, p.y)) return s;
    }
    return t;
  }
  bool clear(vec3 a, vec3 b) const {
    vec3 e = b - a;
    float L = len(e);
    return L < .01f || ray(a, e / L, L) >= L - .02f;
  }

  // ---- props ----
  // Takes a broken prop out of the world; whoever knocked it down spawns the flying piece.
  void breakProp(int i) {
    Prop &q = props[i];
    if (q.broken) return;
    q.broken = true;
    q.brokenAt = gTime;
    if (inWood(q.kind) || q.kind == PR_LEDGE) felled.push_back(i);
    if (q.kind == PR_LEDGE) return crumble(i);
    if (gTown.on && (isPole(q.kind) || isLamp(q.kind) || isSignal(q.kind))) polesDown.push_back(i), linesVer++;
    if (gTown.on && isLamp(q.kind)) lampOut(q.p, true);
    for (int k = 0; k < q.nsol; k++) {
      Solid &s = sol[q.sol0 + k];
      s.y0 = 1e6f;
      s.ya = s.yb = -1e6f;
    }
    for (int k = 0; k < q.nrail; k++)
      for (auto &p : rails[q.rail0 + k].p) p.y = -1e6f;
  }
  void tear(int i) { props[i].hurt = 1, props[i].hurtAt = gTime, felled.push_back(i); }  // its own corners go, drawLedge draws it from now on
  static constexpr float HEAP = .13f;  // how high a low wall still is when it has been run down
  void crumble(int i) {
    const Prop &q = props[i];
    for (auto &t : tile)
      if (t->state == Tile::LIVE && i >= t->prop0 && i < t->prop0 + t->nprop) {
        const Kit::Ledge &g = t->ledges[q.ledge];
        for (int k = q.sol0; k < q.sol0 + q.nsol; k++) sol[k].ya -= g.h - HEAP, sol[k].yb -= g.h - HEAP, sol[k].hz = .32f;
        for (int s = 0; s < 2; s++)
          for (int k = g.p0; k < g.p1; k++) rails[t->rail0 + g.rail + s].p[k].y = -1e6f;
        return;
      }
  }
  GpuMesh rubble[9][3], block[9], torn[9];  // of low walls and noise walls, by colour: what is left, and a whole stretch a metre long, high and wide; torn: after the first blow
  void drawLedge(const Tile &t, const Prop &q) {
    const Kit::Ledge &g = t.ledges[q.ledge];
    const bool down = q.down(), hit = q.hurt && gTime >= q.hurtAt && !down;
    GpuMesh &m = hit ? torn[g.look] : down ? rubble[g.look][abs((int)(q.p.x * 3) + (int)(q.p.z * 5)) % 3] : block[g.look];
    if (!m.n) {
      Mesh o;
      if (down) o = Kit::ledgeRubble(g.look, (int)(&m - rubble[g.look]));
      else if (hit) {
        o = Kit::ledgeTorn(g.look);
        for (auto &v : o.v) v.uv = {v.uv.x * len(g.b - g.a), v.uv.y * g.h};  // drawn stretched: bricks keep their size
      }
      else {
        MB b(&o);
        b.st = S(Kit::ledgeColour(g.look), Kit::ledgeMat(g.look), .85f, 0, .6f);
        b.bbox({-.5f, -.5f, -.5f}, {.5f, 1, .5f});
      }
      m.upload(o);
    }
    const vec3 x = down ? (g.b - g.a) / 2.4f : g.b - g.a, z = norm(cross(x, vec3{0, 1, 0})), y{0, down ? 1.f : g.h, 0}, s = z * (down ? (q.tall() ? 1.7f : 1.f) : q.tall() ? .2f : .34f);
    mat4 X;
    for (int k = 0; k < 3; k++) X.m[k] = (&x.x)[k], X.m[4 + k] = (&y.x)[k], X.m[8 + k] = (&s.x)[k], X.m[12 + k] = (&q.p.x)[k];
    R.inst(&m, X);
  }
  static bool inWood(int kind) { return (kind >= PR_YARD && kind <= PR_TALL_END) || isFence(kind) || (kind >= PR_SPRUCE && kind <= PR_CEDAR); }
  std::vector<int> felled;  // since the last picture
  std::vector<int> polesDown;  // every one that lies there now: their wires are down, see wires.h
  int linesVer = 0;
  static int woodAt(const Tile &t, vec3 p) { return std::max(0, std::min(3, (int)((p.x - t.x0) / 64))) + 4 * std::max(0, std::min(3, (int)((p.z - t.z0) / 64))); }
  // What a bough must not grow into: walls, wires, and the room buses need over a road.
  struct InWay {
    std::vector<const TownHouse *> house;
    struct Wire {
      vec2 a, d;
      float inv, y, rise, sag;
      bool drop;
      float width = 0;  // transmission corridor
      float along(vec2 p) const { return sat(dot(p - a, d) * inv); }
      float low(float f) const { return y + rise * f - sag * 4 * f * (1 - f); }
    };
    std::vector<Wire> wire;
    std::vector<const Wire *> near;
    InWay(const Tile &t, vec2 lo, vec2 hi, bool trunks = false) {
      const float M = 11;
      for (int j = std::max(0, t.b - 1); j <= std::min(gTown.nz - 1, t.b + 1); j++)
        for (int i = std::max(0, t.a - 1); i <= std::min(gTown.nx - 1, t.a + 1); i++) {
          const TownTile &o = gTown.get(i, j);
          const auto off = [&](vec2 p, vec2 q) { return p.x > hi.x + M || p.y > hi.y + M || q.x < lo.x - M || q.y < lo.y - M; };
          if (!trunks) for (auto &h : o.house) {
            vec2 p{1e9f, 1e9f}, q{-1e9f, -1e9f};
            for (vec2 v : h.p) p = {std::min(p.x, v.x), std::min(p.y, v.y)}, q = {std::max(q.x, v.x), std::max(q.y, v.y)};
            if (!off(p, q)) house.push_back(&h);
          }
          const auto add = [&](vec2 a, vec2 b, bool drop, float y) {
            if (off({std::min(a.x, b.x), std::min(a.y, b.y)}, {std::max(a.x, b.x), std::max(a.y, b.y)})) return;
            const vec2 d = b - a;
            const float l2 = dot(d, d), base = Kit::poleBase(a);
            const float start = base + (drop ? 6.6f : 6.37f) * Kit::wirePost(a).poleScale();
            const float end = drop ? std::max(y, gTown.lift(b.x, b.y) + 3.25f) : Kit::poleBase(b) + 6.37f * Kit::wirePost(b).poleScale();
            wire.push_back({a, d, 1.f / std::max(.01f, l2), start, end - start, drop ? .24f : std::min(1.02f, .00055f * l2), drop});
          };
          for (auto &l : o.transmission) {
            const auto &a = l.first, &b = l.second;
            const vec2 d = b.p - a.p;
            if (off({std::min(a.p.x, b.p.x), std::min(a.p.y, b.p.y)}, {std::max(a.p.x, b.p.x), std::max(a.p.y, b.p.y)})) continue;
            const float y = Kit::gridBase(a).y + a.lower();
            wire.push_back({a.p, d, 1.f / std::max(.01f, dot(d, d)), y, Kit::gridBase(b).y + b.lower() - y, Kit::gridSag(len(d)), false, 1.3f + std::max(a.width(), b.width())});
          }
          for (auto &p : o.station) wire.push_back({p.p, {}, 0, Kit::gridBase(p).y, 0, 0, false, 6});
          for (auto &w : o.wire) add(gTown.wireEnd({w.x, w.y}), gTown.wireEnd({w.z, w.w}), false, 0);
          for (auto &s : o.service) add(gTown.wireEnd(s.pole), {s.wall.x, s.wall.z}, true, s.wall.y);
        }
    }
    static float off(vec2 p, vec2 a, vec2 b) {
      const vec2 e = b - a, w = p - a;
      return len(w - e * clampf(dot(w, e) / std::max(.01f, dot(e, e)), 0, 1));
    }
    // Where the trunk itself would reach the cables, grow a smaller tree.
    void sizeTree(Prop &q) const {
      const vec2 p{q.p.x, q.p.z};
      const float h = Kit::treeHigh(q.kind);
      for (auto &w : wire) {
        const float f = w.along(p), y = w.low(f) - q.p.y;
        if (!w.width && y > h * q.size.y + 1) continue;
        const vec2 d = p - (w.a + w.d * f);
        const float room = w.width ? w.width : w.drop ? .9f : 1.85f;
        if (len(d) > room && len(d + q.lean * y) > room) continue;
        q.size.y = std::min(q.size.y, std::max(1.5f, w.width ? std::min(6.f, y - 2) : y - .7f) / h);
        q.size.x = std::min(q.size.x, q.size.y * 1.25f);
      }
    }
    void beside(vec3 p) {
      near.clear();
      const vec2 q{p.x, p.z};
      for (auto &w : wire)
        if (len(q - (w.a + w.d * w.along(q))) < 13) near.push_back(&w);
    }
    bool clips(vec3 p, float radius) const {
      const vec2 q{p.x, p.z};
      for (const Wire *w : near) {
        const float f = w->along(q), y = w->low(f);
        if (p.y < y - radius - .45f || p.y > y + radius + (w->drop ? .45f : 9.5f)) continue;
        if (len(q - (w->a + w->d * f)) < radius + (w->width ? w->width : w->drop ? .35f : 1.45f)) return true;
      }
      return false;
    }
    bool operator()(vec3 p, float foot, float reach) const {  // foot: of the tree
      const vec2 q{p.x, p.z};
      if (reach && p.y < foot + 4.6f && Town::low(gTown.at(p.x, p.z))) return true;
      for (const TownHouse *h : house) {
        if (p.y > h->base + h->H + (h->kind == TB_HOUSE ? 2.2f : .8f) || p.y < h->base + h->y0 - 1) continue;
        bool in = false;
        float d = 1e9f;
        for (size_t i = 0, n = h->p.size(); i < n; i++) {
          const vec2 a = h->p[i], b = h->p[(i + 1) % n];
          if ((a.y > q.y) != (b.y > q.y) && q.x < a.x + (b.x - a.x) * (q.y - a.y) / (b.y - a.y)) in = !in;
          d = std::min(d, off(q, a, b));
        }
        if (in || d < .75f) return true;
      }
      return clips(p, reach);
    }
  };
  Cooked woodMesh(const Tile &t, const Prop *q, int n, int c, std::vector<std::array<int, 3>> &at) const {
    Mesh m;
    at.clear();
    const vec2 lo{t.x0 + 64.f * (c & 3), t.z0 + 64.f * (c >> 2)};
    InWay stop(t, lo, lo + vec2{64, 64});
    std::vector<uint8_t> gone;
    std::vector<uint32_t> own;
    for (int id = 0; id < n; id++, q++) {
      if (!inWood(q->kind) || q->broken || woodAt(t, q->p) != c) continue;
      const Kit &k = proto[q->kind];
      mat4 X = Kit::stand(*q);
      const bool mirror = q->kind >= PR_WICKET && q->kind < PR_ENDPOST && q->lean.y;
      if (mirror) X.m[8] *= -1, X.m[10] *= -1;
      mat4 normal = X, post = X;
      if (isFence(q->kind)) {
        // Keep the posts upright and the light perpendicular to the sloping rails.
        post.m[0] /= q->size.x;
        post.m[2] /= q->size.x;
        post.m[1] = 0;
        normal.m[0] = post.m[0] / q->size.x;
        normal.m[2] = post.m[2] / q->size.x;
        normal.m[1] = 0;
        normal.m[4] = -X.m[1] * normal.m[0];
        normal.m[6] = -X.m[1] * normal.m[2];
      }
      const uint32_t b = (uint32_t)m.v.size();
      own.resize(b + k.mesh.v.size(), (uint32_t)id);
      const bool red = gTown.on && q->kind <= PR_TALL_END && q->kind >= PR_YARD && Kit::redTree({q->p.x, q->p.z});
      const uint8_t own_ = Kit::leafOwn({q->p.x, q->p.z});
      at.push_back({id, (int)b, (int)k.mesh.v.size()});
      const float width = k.yardPostStart ? PROPS[q->kind].r : 0;
      for (size_t i = 0; i < k.mesh.v.size(); i++) {
        Vtx v = k.mesh.v[i];
        if (v.m[0] == M_FENCE) v.uv.x *= q->size.x;
        if (k.yardPostStart && i >= k.yardPostStart) {
          v.p.x = (v.p.x + width) / q->size.x - width;
          v.p.y -= (v.p.x + width) * X.m[1];
          v.n = xdir(post, v.n);
        } else v.n = norm(xdir(normal, v.n));
        v.p = xform(X, v.p);
        if (v.m[0] == M_LEAF && v.m[3] < 190) {
          if (gTown.on) v.m[2] = own_;
          if (red) v.m[3] += 13;  // a dark red maple: the shader knows it by this
        }
        m.v.push_back(v);
      }
      uint32_t i = 0;
      const auto copy = [&](uint32_t e) {
        for (; i < e; i++) m.i.push_back(b + k.mesh.i[i]);
      };
      if (!k.bough.empty()) stop.beside(q->p);
      gone.assign(k.bough.size(), 0);
      for (size_t j = 0; j < k.bough.size(); j++) {
        const Kit::Bough &o = k.bough[j];
        gone[j] = (o.on >= 0 && gone[o.on]) || stop(xform(X, o.at), q->p.y, o.reach * std::max(q->size.x, q->size.y));
        if (!gone[j] && !o.reach && !stop.near.empty() && j + 1 < k.bone.size())
          for (vec3 v : k.bone[j + 1].p)
            if (stop.clips(xform(X, v), .35f)) { gone[j] = 1; break; }
        if (!gone[j]) continue;
        copy(o.a);
        i = o.b;
      }
      copy((uint32_t)k.mesh.i.size());
      if (mirror)
        for (size_t j = m.i.size() - k.mesh.i.size(); j < m.i.size(); j += 3) std::swap(m.i[j], m.i[j + 1]);
    }
    return cook(m, 32, true, &own);
  }
  void clearFelled() {
    for (int i : felled)
      for (auto &t : tile)
        if (t->state == Tile::LIVE && i >= t->prop0 && i < t->prop0 + t->nprop) {
          if (props[i].kind == PR_LEDGE) {
            if (const Kit::Ledge &g = t->ledges[props[i].ledge]; t->wood[17].m.vb && g.nv) {
              const std::vector<GVtx> none(g.nv, GVtx{});
              glBindBuffer(GL_ARRAY_BUFFER, t->wood[17].m.vb);
              glBufferSubData(GL_ARRAY_BUFFER, g.v0 * sizeof(GVtx), none.size() * sizeof(GVtx), none.data());
            }
            version++;
            break;
          }
          Tile::Wood &w = t->wood[woodAt(*t, props[i].p)];
          for (auto &o : w.at)
            if (o[0] == i - t->prop0 && w.m.vb && props[i].broken) {
              const std::vector<GVtx> none(o[2], GVtx{});  // all its corners in one point: nothing of it is drawn
              glBindBuffer(GL_ARRAY_BUFFER, w.m.vb);
              glBufferSubData(GL_ARRAY_BUFFER, o[1] * sizeof(GVtx), none.size() * sizeof(GVtx), none.data());
            }
          version++;
          break;
        }
    felled.clear();
  }
  static void place(const Kit &k, const Prop &q, std::vector<Solid> &so, std::vector<Rail> &ra,
                    std::vector<Emitter> *em, int id = -1) {  // a prototype's solids and edges, moved into place
    float c = cosf(q.yaw), s = sinf(q.yaw);
    for (Solid o : k.sol) {
      float x = o.cx * c - o.cz * s, z = o.cx * s + o.cz * c, cs = o.cs * c - o.sn * s, sn = o.sn * c + o.cs * s;
      o.cx = x + q.p.x;
      o.cz = z + q.p.z;
      o.cs = cs;
      o.sn = sn;
      o.y0 += q.p.y;
      o.ya += q.p.y;
      o.yb += q.p.y;
      if (stretches(q.kind)) {
        o.hx *= q.size.x;
        if (q.lean.x) {
          o.t = SOL_WEDGE;
          o.ya -= q.lean.x;
          o.yb += q.lean.x;
          o.y0 -= fabsf(q.lean.x);
        }
      }
      if (q.kind == PR_GRILLE) o.hx *= q.size.x, o.R *= std::max(1.f, q.size.x);
      so.push_back(o);
    }
    for (Rail r : k.rails) {
      for (auto &p : r.p) p = q.p + vec3{p.x * c - p.z * s, p.y, p.x * s + p.z * c};
      ra.push_back(r);
    }
    if (em)
      for (Emitter e : k.emit) {
        e.p = q.p + vec3{e.p.x * c - e.p.z * s, e.p.y, e.p.x * s + e.p.z * c};
        e.prop = id;
        em->push_back(e);
      }
  }

  // ---- tiles ----
  // gTime has gone back after a replay. What came in meanwhile is not from the future.
  void rewound() {
    for (auto &t : tile) if (t) t->swap = std::min(t->swap, gTime);
  }
  void addTile(TileKind k, int a, int b, float x0, float x1, float z0, float z1) {
    auto t = std::make_unique<Tile>();
    t->id = (int)tile.size();
    t->kind = k;
    t->a = a;
    t->b = b;
    t->x0 = x0;
    t->x1 = x1;
    t->z0 = z0;
    t->z1 = z1;
    tile.push_back(std::move(t));
  }
  static constexpr float FAR_R = 1500, FAR_DROP = 1750;  // city packs only
  void listTiles() {
    if (gTown.on) {
      for (int b = 0; b < gTown.nz; b++)
        for (int a = 0; a < gTown.nx; a++) addTile(TK_TOWN, a, b, gTown.x0 + a * Town::T, gTown.x0 + (a + 1) * Town::T, gTown.z0 + b * Town::T, gTown.z0 + (b + 1) * Town::T);
      addTile(TK_LAND, 0, 0, gTown.x0, gTown.x1, gTown.z0, gTown.z1);
      addTile(TK_LAND, 1, 0, gTown.x0, gTown.x1, gTown.z0, gTown.z1);
      return;
    }
    for (auto &b : gMap.block)
      if (b.special != BK_PARK) addTile(TK_BLOCK, b.id, 0, avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
    for (int n = ST_LO; n < ST_HI; n++) {
      addTile(TK_SHORE, n, 0, SHORE_W - (n == 46 || n == 51 || n == 36 ? 240 : 90), avX(A12), stZ(n + 1), stZ(n));
      addTile(TK_EAST, n, 0, avX(A1), SHORE_E, stZ(n + 1), stZ(n));
    }
    for (int j = 0; j < 4; j++)
      for (int i = 0; i < 4; i++) addTile(TK_PARK, i, j, avX(A8) + 132 * i, avX(A8) + 132 * (i + 1), -912 - 127.f * (4 - j), -912 - 127.f * (3 - j));
    for (int i = -1; i < AV_N; i++) {
      float x0 = i < 0 ? SHORE_W : avX(i), x1 = i + 1 < AV_N ? avX(i + 1) : SHORE_E;
      if (i < A8 || i >= A5) addTile(TK_EDGE_N, i, 0, x0, x1, stZ(ST_HI) - 110, stZ(ST_HI));
      addTile(TK_EDGE_S, i, 0, x0, x1, stZ(ST_LO), stZ(ST_LO) + 110);
    }
    for (int i = 0; i < 13; i++) {
      float x1 = BR_X0 - i * 100.f;
      addTile(TK_BRIDGE, i, 0, std::max(x1 - 100, BR_X2), x1, BR_Z - 40, BR_Z + 40);
    }
    for (int j = 0; j < 20; j++)
      for (int i = 0; i < 4; i++) addTile(TK_JERSEY, i, j, -1960 + 175.f * i, -1960 + 175.f * (i + 1), -1500 + 135.f * j, -1500 + 135.f * (j + 1));
    addTile(TK_WATER, 0, 0, MAP_X0 - 1500, MAP_X1 + 1500, MAP_Z0 - 1500, MAP_Z1 + 1500);
  }
  static void buildNear(const Tile &t, Kit &k) {
    switch (t.kind) {
      case TK_BLOCK:
        k.blockNear(gMap.block[t.a]);
        break;
      case TK_SHORE:
        k.shoreNear(t.a);
        break;
      case TK_EAST:
        k.eastNear(t.a);
        break;
      case TK_PARK:
        k.parkNear(t.x0, t.x1, t.z0, t.z1);
        break;
      case TK_EDGE_N:
      case TK_EDGE_S:
        k.edgeNear(t.kind == TK_EDGE_N, t.a, t.x0, t.x1, t.z0, t.z1);
        break;
      case TK_BRIDGE:
        k.bridgeNear(t.x0, t.x1);
        break;
      case TK_JERSEY:
        k.jerseyNear(t.x0, t.x1, t.z0, t.z1);
        break;
      case TK_TOWN:
        k.townTile(t.a, t.b, true);
        break;
      default:
        break;
    }
    k.edges();
    k.settle();
    if (t.kind == TK_TOWN) {
      const InWay stop(t, {t.x0, t.z0}, {t.x1, t.z1}, true);
      for (Prop &q : k.props)
        if ((q.kind >= PR_TREE_A && q.kind <= PR_TREE_C) || (q.kind >= PR_YARD && q.kind <= PR_TALL_END) || (q.kind >= PR_SPRUCE && q.kind <= PR_CEDAR)) stop.sizeTree(q);
    }
  }
  static void buildFar(const Tile &t, Kit &k) {
    switch (t.kind) {
      case TK_BLOCK:
        k.blockFar(gMap.block[t.a]);
        break;
      case TK_SHORE:
        k.shoreFar(t.a);
        break;
      case TK_EAST:
        k.eastFar(t.a);
        break;
      case TK_PARK:
        k.parkFar(t.x0, t.x1, t.z0, t.z1);
        break;
      case TK_EDGE_N:
      case TK_EDGE_S:
        k.edgeFar(t.kind == TK_EDGE_N, t.a, t.x0, t.x1, t.z0, t.z1);
        break;
      case TK_BRIDGE:
        k.bridgeFar(t.x0, t.x1);
        break;
      case TK_JERSEY:
        k.jerseyFar(t.x0, t.x1, t.z0, t.z1);
        break;
      case TK_WATER:
        k.waterFar();
        break;
      case TK_TOWN:
        k.townTile(t.a, t.b, false);
        break;
      case TK_LAND:
        k.townHorizon();
        break;
    }
  }
  void seat(Kit &k) const {  // gives the fixtures of a finished tile their solids and edges
    for (auto &q : k.props) {
      if (q.kind == PR_LEDGE) {  // it brings its own
        q.sol0 = k.ledges[q.ledge].sol, q.nsol = k.ledges[q.ledge].nsol, q.rail0 = 0, q.nrail = 0;
        for (int i = 0; i < q.nsol; i++) k.sol[q.sol0 + i].prop = (int)(&q - k.props.data());
        continue;
      }
      q.sol0 = (int)k.sol.size();
      q.rail0 = (int)k.rails.size();
      place(proto[q.kind], q, k.sol, k.rails, &k.emit, (int)(&q - k.props.data()));
      q.nsol = (int)k.sol.size() - q.sol0;
      q.nrail = (int)k.rails.size() - q.rail0;
      for (int i = 0; i < q.nrail; i++) k.rails[q.rail0 + i].finish();
      int id = (int)(&q - k.props.data());
      for (int i = 0; i < q.nsol; i++) k.sol[q.sol0 + i].prop = id;
    }
  }
  // A finished tile with the solids and edges of its props.
  Kit *assemble(const Tile &t) const {
    Kit *k = new Kit;
    buildNear(t, *k);
    seat(*k);
    return k;
  }
  // Everything a worker can do for a tile without touching the World.
  void prepare(Tile &t) const {
    Kit *k = assemble(t);
    t.paths.clear();
    for (auto &m : k->malls) t.paths.emplace_back(*k, m);
    t.cm = cook(k->mesh, 16);
    t.cg = cook(k->glass, 32);
    k->mesh = Mesh();
    k->glass = Mesh();
    if (t.kind == TK_TOWN)
      for (int c = 0; c < 16; c++) t.wood[c].c = woodMesh(t, k->props.data(), (int)k->props.size(), c, t.wood[c].at);
    if (!k->overheads.empty()) {
      std::vector<uint32_t> own(k->overhead.v.size());
      for (size_t i = 0; i < k->overheads.size(); i++) std::fill_n(own.begin() + k->overheads[i].v0, k->overheads[i].nv, (uint32_t)i);
      t.wood[16].c = cook(k->overhead, 32, true, &own);
      k->overhead = Mesh();
    }
    if (!k->ledges.empty()) {
      std::vector<uint32_t> own(k->walls.v.size());
      for (size_t i = 0; i < k->ledges.size(); i++) std::fill_n(own.begin() + k->ledges[i].v0, k->ledges[i].nv, (uint32_t)i);
      t.wood[17].c = cook(k->walls, 32, true, &own);
      k->walls = Mesh();
    }
    t.kit = k;
    t.state = Tile::BUILT;
  }
  struct Waste {
    Kit *kit;
    Cooked mesh, glass;
    std::vector<Cooked> wood;
  };
  std::deque<Waste> waste;
  // Its meshes to the card, at most room bytes of them. True once all are there.
  static bool send(Tile &t, size_t &room) {
    for (; t.part < 20; t.part++, t.sent = 0) {
      const Cooked &c = t.part == 0 ? t.cm : t.part == 1 ? t.cg : t.wood[t.part - 2].c;
      GpuMesh &m = t.part == 0 ? t.mesh : t.part == 1 ? t.glass : t.wood[t.part - 2].m;
      if (t.part > 1 && c.i.empty()) continue;
      if (!m.send(c, t.sent, room)) return false;
    }
    return true;
  }
  // A grille can be pushed open from inside even if the tile loaded at night.
  std::vector<std::pair<int, float>> heldGrilles;
  void setGrille(int i, bool lift) {
    Solid &s = sol[props[i].sol0];
    if (lift == (s.yb < -500)) return;
    float by = lift ? -1024.f : 1024.f;
    s.y0 += by, s.ya += by, s.yb += by;
  }
  void passGrille(vec3 who, bool key = false) {
    near(who.x, who.z, 3, [&](int, const Solid &s) {
      if (s.prop < 0) return false;
      const Prop &q = props[s.prop];
      if (q.kind != PR_GRILLE) return false;
      vec3 d = who - q.p;
      if (fabsf(d.y) > 2 || dot(d, d) > 9) return false;
      vec3 u = yawDir(q.yaw);
      if (fabsf(dot(d, u)) > s.hx + .4f) return false;
      float side = dot(d, vec3{-u.z, 0, u.x});
      if (!key && (q.tag == Mall::CINEMA_LINK || q.tag == Mall::GAMES_LINK)) return false;
      if (!key && (side > (s.yb < -500 ? .82f : 0.f) || fabsf(dot(d, u)) > s.hx + .4f)) return false;
      for (auto &hold : heldGrilles)
        if (hold.first == s.prop) {
          hold.second = gTime + .65f;
          return false;
        }
      if (s.yb > -500) {
        heldGrilles.emplace_back(s.prop, gTime + .65f);
        setGrille(s.prop, true);
      }
      return false;
    });
  }
  void releaseGrilles(vec3 who) {
    for (size_t j = 0; j < heldGrilles.size();) {
      auto [i, until] = heldGrilles[j];
      if ((until > gTime && until < gTime + 1) || len(who - props[i].p) < 1.6f) {
        j++;
        continue;
      }
      const Prop &q = props[i];
      if (len(q.p - who) < 1.6f && until < gTime + 1) {  // not onto him
        heldGrilles[j++].second = gTime + .2f;
        continue;
      }
      auto m = Mall::nearby({q.p.x, q.p.z});
      if (m) setGrille(i, m->open(q.tag));
      heldGrilles[j] = heldGrilles.back();
      heldGrilles.pop_back();
    }
  }
  void shutters(Tile &t, vec3 who) {
    const int now = gEnv.day * 1440 + int(gEnv.hour * 60);
    if (t.minute == now) return;
    t.minute = now;
    const Mall *last = nullptr;
    bool lifted[Mall::HOURS]{};
    for (int i : t.grilles) {
      Prop &q = props[i];
      const Mall *p = Mall::nearby({q.p.x, q.p.z});
      if (!p) continue;
      if (last != p) {
        last = p;
        for (int k = 0; k < Mall::HOURS; k++) lifted[k] = p->open(k);
      }
      if (!lifted[q.tag]) {
        if (sol[q.sol0].yb > -500) continue;
        if (len(q.p - who) < 1.2f) continue;
        const Mall *floor = p->above && q.p.y > p->base + p->roof - 1 ? p->above : p;
        if (q.tag == Mall::SHOP && floor->clearing(q.p, q.yaw, who)) continue;
        if (std::any_of(heldGrilles.begin(), heldGrilles.end(), [&](auto h) { return h.first == i; })) continue;
      }
      setGrille(i, lifted[q.tag]);
    }
  }
  void commit(Tile &t) {
    LAP("World::commit (solids, rails, props)");
    Kit &k = *t.kit;
    t.nsol = (int)k.sol.size();
    t.sol0 = sSol.take(t.nsol);
    if (sSol.top > (int)sol.size()) sol.resize(sSol.top);
    mark.resize(sol.size(), 0);
    t.nrail = (int)k.rails.size();
    t.rail0 = sRail.take(t.nrail);
    if (sRail.top > (int)rails.size()) rails.resize(sRail.top);
    t.nprop = (int)k.props.size();
    t.prop0 = sProp.take(t.nprop);
    if (sProp.top > (int)props.size()) props.resize(sProp.top);
    for (int i = 0; i < t.nsol; i++) {
      Solid &s = sol[t.sol0 + i] = k.sol[i];
      if (s.prop >= 0) s.prop += t.prop0;
      vec2 r = s.reach();
      int a0 = cx(s.cx - r.x - PAD), a1 = cx(s.cx + r.x + PAD), b0 = cz(s.cz - r.y - PAD), b1 = cz(s.cz + r.y + PAD);
      for (int b = b0; b <= b1; b++)
        for (int a = a0; a <= a1; a++) cell[slotOf(a, b)].push_back(t.sol0 + i);
    }
    for (int i = 0; i < t.nrail; i++) {
      Rail &r = rails[t.rail0 + i] = k.rails[i];
      eachCell(r, [&](std::vector<int> &c) {
        if (c.empty() || c.back() != t.rail0 + i) c.push_back(t.rail0 + i);
      });
    }
    for (auto &a : t.paths) arcades.push_back(&a);
    t.grilles.clear(), t.minute = -1;
    for (int i = 0; i < t.nprop; i++) {
      Prop &q = props[t.prop0 + i] = k.props[i];
      q.sol0 += t.sol0;
      q.rail0 += t.rail0;
      if (q.kind == PR_GRILLE) t.grilles.push_back(t.prop0 + i);
      else if (q.kind != PR_STOCK) label(q);
    }
    if (!t.grilles.empty()) shutters(t, {1e6f, 0, 0});
    if (const auto b = ads.boardIn.find({t.a, t.b}); t.kind == TK_TOWN && b != ads.boardIn.end())
      for (int i : b->second) {  // one that found no room is not to be seen from afar either
        ads.board[i].gone = true;
        for (auto &q : k.props) ads.board[i].gone &= !(Kit::isBoard(q.kind) && (int)q.tag == i + 1);
        for (int n = t.prop0; ads.board[i].down && n < t.prop0 + t.nprop; n++)
          if (Kit::isBoard(props[n].kind) && (int)props[n].tag == i + 1) breakProp(n);
      }
    t.ledges = std::move(k.ledges);
    t.cable = std::move(k.overheads), t.made++, linesVer++;
    t.emit = k.emit;
    for (auto &e : t.emit)
      if (e.prop >= 0) e.prop += t.prop0;
    t.lights = k.lights;
    if (len(vec3{k.fountain.x, 0, k.fountain.z}) > 0) {
    }
    Cost::Laps laps;
    laps.to("World::commit (glBufferData)");
    size_t all = ~(size_t)0;
    send(t, all);
    t.part = 0, t.sent = 0;
    laps.to("World::commit (freeing the built tile)");
    {  // giving back so much memory takes a while, which a worker has
      std::lock_guard<std::mutex> l(mx);
      waste.push_back({t.kit, std::move(t.cm), std::move(t.cg), {}});
      for (auto &w : t.wood) waste.back().wood.push_back(std::move(w.c)), w.c = Cooked();
      jobs.push_back({nullptr, WASTE});
    }
    cv.notify_one();
    t.cm = Cooked();
    t.cg = Cooked();
    t.kit = nullptr;
    t.state = Tile::LIVE;
    t.going = false;
    t.swap = -9;
    live++;
    relist();
    version++;
  }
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
  void drop(Tile &t) {
    LAP("World::drop");
    for (auto &a : t.paths) arcades.erase(std::remove(arcades.begin(), arcades.end(), &a), arcades.end());
    t.paths.clear();
    if (!t.grilles.empty())
      heldGrilles.erase(std::remove_if(heldGrilles.begin(), heldGrilles.end(), [&](auto h) {
        return h.first >= t.prop0 && h.first < t.prop0 + t.nprop;
      }), heldGrilles.end());
    for (int i = t.prop0; i < t.prop0 + t.nprop; i++)
      if (const Prop &q = props[i]; q.broken && q.tag && gTown.on && Kit::isBoard(q.kind)) ads.board[q.tag - 1].down = true;
    for (int i = t.sol0; i < t.sol0 + t.nsol; i++) {
      Solid &s = sol[i];
      vec2 r = s.reach();
      int a0 = cx(s.cx - r.x - PAD), a1 = cx(s.cx + r.x + PAD), b0 = cz(s.cz - r.y - PAD), b1 = cz(s.cz + r.y + PAD);
      for (int b = b0; b <= b1; b++)
        for (int a = a0; a <= a1; a++) {
          auto &c = cell[slotOf(a, b)];
          c.erase(std::remove_if(c.begin(), c.end(), [&](int q) { return q >= t.sol0 && q < t.sol0 + t.nsol; }), c.end());
        }
    }
    for (int i = t.rail0; i < t.rail0 + t.nrail; i++) {
      eachCell(rails[i], [&](std::vector<int> &c) { c.erase(std::remove(c.begin(), c.end(), i), c.end()); });
      rails[i] = Rail();
    }
    for (int i = t.prop0; i < t.prop0 + t.nprop; i++) {
      if (gTown.on && props[i].broken && isLamp(props[i].kind)) lampOut(props[i].p, false);
      props[i].broken = false;  // nobody shall find what lay here once
    }
    sSol.give(t.sol0, t.nsol);
    sRail.give(t.rail0, t.nrail);
    polesDown.erase(std::remove_if(polesDown.begin(), polesDown.end(), [&](int i) { return i >= t.prop0 && i < t.prop0 + t.nprop; }), polesDown.end());
    t.cable.clear(), linesVer++;
    sProp.give(t.prop0, t.nprop);
    t.nsol = t.nrail = t.nprop = 0;
    t.fallen.clear();
    t.mesh.free();
    t.glass.free();
    for (auto &w : t.wood) w.m.free();
    t.bank.free(), t.rink.free();
    t.sentBank = 0;
    if (t.cleared == 3) t.cleared = 0;
    t.emit.clear();
    t.lights.clear();
    t.state = Tile::EMPTY;
    live--;
    relist();
    version++;
  }
  // Whatever was knocked over near here stands again: those tiles are put up anew at the next stream().
  void restore() {
    for (auto &t : tile) {
      if (t->state != Tile::LIVE) continue;
      bool any = false;
      for (int i = t->prop0; i < t->prop0 + t->nprop && !any; i++) {
        if (props[i].kind == PR_ENTRY || props[i].kind == PR_SHOPDOOR) setGrille(i, false);
        any = props[i].broken;
      }
      if (!any) continue;
      drop(*t);
      if (const auto b = ads.boardIn.find({t->a, t->b}); b != ads.boardIn.end())
        for (int k : b->second) ads.board[k].down = false;
    }
  }
  void relist() {
    LAP("World::relist");
    emit.clear();
    for (auto &t : tile)
      if (t->state == Tile::LIVE) emit.insert(emit.end(), t->emit.begin(), t->emit.end());
  }

  // ---- workers ----
  bool hold = false;
  std::vector<std::thread> pool;
  std::mutex mx;
  std::condition_variable cv;
  enum Job { NEAR, FAR_, AGAIN, WASTE };
  std::deque<std::pair<Tile *, int>> jobs;
  std::deque<std::function<void()>> errands, idle;  // for whoever needs a worker for something else; tiles go first, and idle things last
  void errand(std::function<void()> f) {
    {
      std::lock_guard<std::mutex> l(mx);
      errands.push_back(std::move(f));
    }
    cv.notify_one();
  }
  // Where the street lamps of the whole city stand, for Renderer::farLamps(): the workers read through the pack while they have nothing better to do, which takes
  // some seconds after the start.
  std::vector<vec4> lampAt;
  std::atomic<int> lampJobs{0};
  size_t lampSent = 0;
  float lampT = 0;
  bool lampNew = false;
  // One that lies on the ground is no light from afar either, until its street is built anew.
  void lampOut(vec3 foot, bool out) {
    std::lock_guard<std::mutex> l(mx);
    for (vec4 &q : lampAt)
      if (sq2(q.x - foot.x, q.z - foot.z) < 9 && (q.y < -1e5f) != out) q.y += out ? -1e6f : 1e6f, lampNew = true;
  }
  static float sq2(float a, float b) { return a * a + b * b; }
  static bool isLamp(int k) { return k == PR_LAMP || k == PR_LAMPG || k == PR_LAMP2 || k == PR_LOTLIGHT || k == PR_POSTTOP || isPoleLamp(k); }
  void findLamps(vec3 from) {
    struct Q {
      float d;
      int a, b;
    };
    std::vector<Q> q;
    for (int b = 0; b < gTown.nz; b++)
      for (int a = 0; a < gTown.nx; a++) q.push_back({len(vec2{gTown.x0 + (a + .5f) * Town::T - from.x, gTown.z0 + (b + .5f) * Town::T - from.z}), a, b});
    std::sort(q.begin(), q.end(), [](const Q &a, const Q &b) { return a.d < b.d; });
    std::lock_guard<std::mutex> l(mx);
    for (size_t i = 0; i < q.size(); i += 16) {
      lampJobs++;
      idle.push_back([this, some = std::vector<Q>(q.begin() + i, q.begin() + std::min(q.size(), i + 16))] {
        std::vector<vec4> o;
        for (auto &e : some) {
          const std::unique_ptr<TownTile> t(gTown.parse(e.a, e.b));
          for (auto &f : t->fixed)
            if (f.kind == TownTile::FX_LAMP || f.kind == TownTile::FX_LAMP2 || f.kind == TownTile::FX_POLELAMP || f.kind == TownTile::FX_POSTTOP || f.kind == TownTile::FX_LOTLIGHT) {
              const float arm = f.kind == TownTile::FX_POSTTOP || f.kind == TownTile::FX_LOTLIGHT ? 0 : 2.32f;
              const vec3 b = xform(mAt({f.p.x, gTown.lift(f.p.x, f.p.y), f.p.y}, f.yaw), {arm, f.kind == TownTile::FX_POSTTOP ? 5.8f : 8.3f, 0});
              o.push_back({b.x, b.y, b.z, R.amber(f.p.x, f.p.y) ? 1.f : 0.f});
            }
        }
        std::lock_guard<std::mutex> l(mx);
        lampAt.insert(lampAt.end(), o.begin(), o.end());
        lampJobs--;
      });
    }
  }
  void sendLamps() {
    if (lampJobs && gTime - lampT < .5f && gTime >= lampT) return;
    std::lock_guard<std::mutex> l(mx);
    if (lampAt.size() == lampSent && !lampNew) return;
    lampNew = false;
    lampT = gTime, lampSent = lampAt.size();
    R.farLamps(lampAt);
  }
  std::vector<int> redone;  // tiles whose near look has just been made anew after damage, for holes.h
  bool stop = false;
  int workers = 1;
  void run() {
    for (;;) {
      std::pair<Tile *, int> t;
      {
        std::unique_lock<std::mutex> l(mx);
        cv.wait(l, [&] { return stop || !jobs.empty() || !errands.empty() || !idle.empty(); });
        if (stop) return;
        if (jobs.empty()) {
          auto &from = errands.empty() ? idle : errands;
          const auto f = std::move(from.front());
          from.pop_front();
          l.unlock();
          f();
          continue;
        }
        t = jobs.front();
        jobs.pop_front();
      }
      if (t.second == WASTE) {
        Waste w;
        {
          std::lock_guard<std::mutex> l(mx);
          if (waste.empty()) continue;
          w = std::move(waste.front());
          waste.pop_front();
        }
        delete w.kit;
      } else if (t.second == AGAIN) {
        Kit k;
        buildNear(*t.first, k);
        t.first->rm = cook(k.mesh, 16);
        t.first->rg = cook(k.glass, 32);
        t.first->rl = k.lights;
        t.first->again = Tile::BUILT;
      } else if (t.second == FAR_) {
        Kit k;
        buildFar(*t.first, k);
        t.first->cf = cook(k.mesh, 128);
        t.first->afar = Tile::BUILT;
      } else
        prepare(*t.first);
    }
  }
  void shut() {
    {
      std::lock_guard<std::mutex> l(mx);
      stop = true;
    }
    cv.notify_all();
    for (auto &t : pool) t.join();
    pool.clear();
  }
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
  static std::vector<uint8_t> strewn(int N) {
    std::vector<float> f((size_t)N * N * 4);
    for (size_t i = 0; i < f.size(); i += 4) f[i + 2] = .5f, f[i + 3] = .22f;
    auto at = [&](int x, int z) { return &f[((size_t)(z & (N - 1)) * N + (x & (N - 1))) * 4]; };
    Rng r(77);
    const int A = N / 16, B = N / 32;  // a house every 16 m along a row, the rows 32 m apart
    for (int pass = 0; pass < 2; pass++) {  // shade on the ground first
      Rng h(5);
      for (int b = 0; b < B; b++)
        for (int a = 0; a < A; a++) {
          const float w = 4.5f + 1.7f * h.f(), d = 6 + 2.5f * h.f(), t = h.f(), cx = (a + .5f) * 16 + 3 * h.f() - 1.5f, cz = (b + .5f) * 32 + 7 * h.f() - 3.5f;
          const bool none = h.f() < .07f, turned = h.f() < .5f;
          if (none) continue;
          for (int z = (int)(cz - d) - 4; z <= cz + d + 2; z++)
            for (int x = (int)(cx - w); x <= cx + w + 2; x++) {
              const float u = (x - cx) / w, v = (z - cz) / d;
              if (!pass) {
                if (fabsf(u) < 1.2f && v < 0) at(x, z)[2] = .16f;
                if (fabsf(u) < 1 && v > 0) at(x, z)[1] = .7f;  // a wall under the eaves, as dark as a crown
              } else if (fabsf(u) < 1 && fabsf(v) < 1) {
                float *o = at(x, z);
                o[0] = 1, o[1] = 0, o[2] = (.16f + .56f * t) * ((turned ? u : v) > 0 ? 1.18f : .78f);
              }
            }
        }
    }
    for (int wood = 1; wood >= 0; wood--)
      for (int i = 0, m = N / (wood ? 6 : 9); i < m * m; i++) {  // spread evenly, or they run together into blots
        const float x0 = (i % m + r.f()) * N / m, z0 = (i / m + r.f()) * N / m, R = wood ? 2.6f + 2.2f * r.f() : 1.8f + 3.2f * r.f(), t = .8f + .4f * r.f();
        if (!wood && at((int)x0, (int)z0)[0] > 0 && r.f() < .75f) continue;  // not in the middle of a roof
        for (int z = (int)(z0 - R); z <= z0 + R; z++)
          for (int x = (int)(x0 - R); x <= x0 + R; x++) {
            const float u = (x - x0) / R, v = (z - z0) / R, q = u * u + v * v;
            if (q > 1) continue;
            float *o = at(x, z);
            const float lit = t * (.48f + .42f * v + .16f * (1 - q));  // from the south
            if (wood)
              o[3] = lit;
            else
              o[0] = 0, o[1] = 1, o[2] = lit;
          }
      }
    std::vector<uint8_t> px(f.size());
    for (size_t i = 0; i < f.size(); i++) px[i] = (uint8_t)(sat(f[i]) * 255 + .5f);
    return px;
  }
  // What lies beyond FAR_R: the overview of the pack, 8 m to a point.
  void farPicture() {
    const int w = gTown.nx * 32, h = gTown.nz * 32;
    std::vector<vec3> pal;
    for (int k = 0; k < TC_N; k++) {
      const Finish f = Kit::townGround((TownClass)k);
      const vec3 c = f.mat == M_GRASS ? f.col * vec3{.60f, .60f, .52f} : f.col * .85f;  // as dark as the shader makes them near by
      pal.push_back((k == TC_WOOD ? vec3{.022f, .038f, .012f} : k == TC_ROAD || k == TC_LOT ? vec3{.070f, .068f, .063f} : vec3{powf(c.x, 2.2f), powf(c.y, 2.2f), powf(c.z, 2.2f)}) * .84f);
    }
    std::vector<int> sum((size_t)(w + 1) * (h + 1));  // of gardens, lots and pavements up to here
    for (int b = 0; b < h; b++)
      for (int a = 0, row = 0; a < w; a++) {
        const int k = gTown.over[(size_t)b * w + a];
        row += k == TC_YARD || k == TC_LOT || k == TC_WALK || k == TC_APRON;
        sum[(size_t)(b + 1) * (w + 1) + a + 1] = sum[(size_t)b * (w + 1) + a + 1] + row;
      }
    std::vector<uint8_t> px((size_t)w * h * 4), cover((size_t)w * h * 2);
    parallel(h, [&](int b) {
      const int z0 = std::max(0, b - 4), z1 = std::min(h, b + 6);
      for (int a = 0; a < w; a++) {
        const int k = std::min<int>(gTown.over[(size_t)b * w + a], TC_N - 1), x0 = std::max(0, a - 4), x1 = std::min(w, a + 6);
        const int homes = sum[(size_t)z1 * (w + 1) + x1] - sum[(size_t)z0 * (w + 1) + x1] - sum[(size_t)z1 * (w + 1) + x0] + sum[(size_t)z0 * (w + 1) + x0];
        const bool road = k == TC_ROAD || k == TC_DECK, yard = k == TC_YARD || (homes > 30 && !road && k != TC_LOT && k != TC_WATER && k != TC_WOOD);
        const float lit = road ? sat(homes / 25.f) : 0;
        vec3 c = k == TC_WALK || k == TC_PATH ? lerp(pal[TC_GRASS], pal[k], .3f) : pal[k];  // two metres of the eight
        float lies = k == TC_WATER ? 0 : k == TC_WOOD ? .17f : road ? .60f - .55f * std::min(lit * 1.5f, 1.f) : k == TC_WALK ? .30f : k == TC_LOT || k == TC_APRON || k == TC_PAVED ? .55f : .80f;
        const uint32_t s = (uint32_t)((a / 4) * 73856093 ^ (b / 3) * 19349663) * 2654435761u;
        if (k == TC_LOT && (s >> 8 & 0xffff) < 19660) c = vec3{.20f, .20f, .197f} * (.6f + .5f * (s >> 24) / 255.f), lies = .88f;  // the broad roof of a shop or a plant
        uint8_t *o = &px[((size_t)b * w + a) * 4], *q = &cover[((size_t)b * w + a) * 2];
        o[0] = MB::b8(powf(c.x, 1 / 2.2f)), o[1] = MB::b8(powf(c.y, 1 / 2.2f)), o[2] = MB::b8(powf(c.z, 1 / 2.2f)), o[3] = yard ? 255 : 0;
        q[0] = (uint8_t)(255 * lies + .5f), q[1] = (uint8_t)(255 * lit);
      }
    });
    R.farPicture(w, h, px, cover, 1024, strewn(1024), {gTown.x0, gTown.z0, 1 / (gTown.x1 - gTown.x0), 1 / (gTown.z1 - gTown.z0)});
  }

  void init(const std::function<void(float)> &show) {  // show: told now and then how far it has come
    gCross.build(), gTies.build();  // before anything is made of the rails
    gMap.build();
    loadWords();
    gAtlas.begin();
    {
      Kit k;
      k.paintProps();
      k.paintShops();
      k.paintCity();
      k.paintWest();
      k.paintEast();
      k.paintJersey();
    }
    CarSigns::paint();
    if (gTown.on) paintStock(gAtlas);
    R.pack = gTown.on;
    if (gTown.on) R.bal = {.995f, 1, 1.01f};
    LawSigns::paint();
    Kit::townSigns();
    Kit::paintPast();
    Kit::paintFair();
    Kit::paintOval();
    ads.paint();
    if (gTown.on) Kit::paintSigns();
    paintBikes();
    paintPlaces();
    paintBurgle();
    CustomArt::init();
    gAtlas.finish();
    show(.56f);
    cell.resize(GX * GZ);
    rcell.resize(GX * GZ);
    for (int i = 0; i < PR_COUNT; i++) {
      proto[i].protoProp(i);
      proto[i].edges();
      if (!proto[i].mesh.i.empty()) propMesh[i].upload(proto[i].mesh);
      if (!proto[i].glass.i.empty()) propGlass[i].upload(proto[i].glass);
    }
    listTiles();
    if (gTown.on) {
      for (int arms = -1; arms <= 2; arms++) {
        Mesh shape;
        Kit::farPole(MB(&shape), arms);
        poleShape[arms + 1].upload(shape);
      }
      for (const auto &p : Wrecks::pieces())
        if (p.stone) {
          rollerId = p.id;
          for (int down = 0; down < 2; down++) {
            Mesh mesh;
            MB m(&mesh);
            m.X = mAt(p.p, gTown.thing[p.thing].yaw + PI);
            Kit::rollerMarker(m, down);
            rollerMarker[down].upload(mesh);
          }
        }
      for (auto &t : tile)
        if (t->kind == TK_LAND && !t->a) {
          Kit k;
          buildFar(*t, k);
          t->far.commit(cook(k.mesh, 512));
        }
      farPicture();
      Kit k;
      k.townTowers(nullptr);
      if (!k.mesh.i.empty()) tile.back()->far.commit(cook(k.mesh, 512));
      show(.72f);
      workers = std::max(2, std::min(8, (int)std::thread::hardware_concurrency() - 3));
      for (int i = 0; i < workers; i++) pool.emplace_back([this] { run(); });
      findLamps(gTown.spawn);
      return;
    }
    const int n = (int)tile.size(), PART = 90;  // a part at a time, so that the next one finds the memory of the last
    for (int a = 0; a < n; a += PART) {
      std::vector<Cooked> far(std::min(PART, n - a));
      parallel((int)far.size(), [&](int i) {
        Kit k;
        buildFar(*tile[a + i], k);
        far[i] = cook(k.mesh, 128);
      });
      for (size_t i = 0; i < far.size(); i++)
        if (!far[i].i.empty()) tile[a + i]->far.commit(far[i]);
      show(.56f + .16f * std::min(n, a + PART) / n);
    }
    workers = std::max(2, std::min(6, (int)std::thread::hardware_concurrency() - 3));
    for (int i = 0; i < workers; i++) pool.emplace_back([this] { run(); });
  }
  // City packs: the far look of every tile within FAR_R, nearest first, a few at a time.
  vec3 ahead{1e6f, 0, 1e6f};  // where he is about to find himself: that place is built as well, so that nothing has to wait for it. 1e6: nowhere
  void farStream(vec3 p, bool block) {
    LAP("World::farStream");
    for (;;) {
      std::vector<Tile *> want;
      int busy = 0, done = 0;
      size_t room = 3 << 20;  // in flight 1 would do, but after a jump 200 MB wait
      for (auto &t : tile) {
        if (t->kind != TK_TOWN) continue;
        const float d = std::min(t->dist(p), std::max(0.f, t->dist(ahead) + (FAR_R - 700)));  // there as far as a jump would wait for
        const int s = t->afar;
        if (s == Tile::QUEUED) busy++;
        if (s == Tile::BUILT && (block || room)) {
          LAP("World::farStream (far mesh to the card)");
          if (!t->cf.i.empty() && t->far.n) t->far.commit(t->cf);  // another look in place of one that is seen
          else if (size_t all = ~(size_t)0; !t->cf.i.empty() && !t->far.send(t->cf, t->sentFar, block ? all : room)) continue;
          t->sentFar = 0;
          t->cf = Cooked();
          t->afar = Tile::LIVE;
          done++;
          version++;
        } else if (s == Tile::LIVE && d > FAR_DROP) {
          t->far.free();
          t->far = GpuMesh();
          t->afar = Tile::EMPTY;
        } else if (s == Tile::EMPTY && d < (block ? 700 : FAR_R)) {
          t->d = d;
          want.push_back(t.get());
        }
      }
      std::sort(want.begin(), want.end(), [](Tile *a, Tile *b) { return a->d < b->d; });
      {
        std::lock_guard<std::mutex> l(mx);
        for (Tile *t : want) {
          if (!block && busy >= workers * 2) break;
          t->afar = Tile::QUEUED;
          jobs.push_back({t, FAR_});
          busy++;
        }
      }
      cv.notify_all();
      if (!block || (want.empty() && !busy)) return;
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
  }
  // Can a fallen building stand again right now? Yes where its walls are kept, or where nothing is built near; else later, or the whole tile would blink.
  bool ready(int id) const {
    const TownTile &q = gTown.get(id / Wrecks::PER % gTown.nx, id / Wrecks::PER / gTown.nx);
    for (auto &t : tile)
      if (t->kind == TK_TOWN && t->x0 == q.x0 && t->z0 == q.z0) return t->state == Tile::EMPTY || (t->state == Tile::LIVE && t->fallen.count(id));
    return true;
  }
  // A building of this number has changed: its tile is made anew, seen from near and from afar. What falls stops standing in the way at once.
  // up: it had fallen and stands again.
  void changed(int id, bool down, bool up = false) {
    const TownTile &q = gTown.get(id / Wrecks::PER % gTown.nx, id / Wrecks::PER / gTown.nx);
    for (auto &t : tile)
      if (t->kind == TK_TOWN && t->x0 == q.x0 && t->z0 == q.z0) {
        if (id != rollerId) t->stale = t->staleFar = true;
        if (t->state != Tile::LIVE) return;
        const auto was = t->fallen.find(id);
        if (up) {
          if (was == t->fallen.end()) return drop(*t);  // it lay in ruins when this was built: there are no walls to put back
          for (auto &w : was->second.wall) sol[w.first].heap = false, sol[w.first].y0 = w.second.x, sol[w.first].ya = w.second.y, sol[w.first].yb = w.second.z;
          for (auto &r : was->second.rail)
            for (size_t k = 0; k < r.second.size(); k++) rails[r.first].p[k].y = r.second[k];
          t->fallen.erase(was);
          version++;
          return;
        }
        if (!down || was != t->fallen.end()) return;
        Tile::Fallen &old = t->fallen[id];
        const auto *piece = Wrecks::piece(id);
        static const TownHouse none{};
        const TownHouse &h = piece ? none : Wrecks::house(id);
        for (int i = t->sol0; i < t->sol0 + t->nsol; i++) {
          Solid &s = sol[i];
          if (s.house != id) continue;
          old.wall.push_back({i, {s.y0, s.ya, s.yb}});
          if (s.t == SOL_POLY)
            s.sink();
          else
            s.y0 = 1e6f, s.ya = s.yb = 1e6f + 1;
        }
        for (int i = t->rail0; i < t->rail0 + t->nrail; i++) {  // its ledges
          const vec3 a = rails[i].p.empty() ? vec3{1e9f, 0, 0} : rails[i].p[0];
          bool in = piece && len(flat(a - piece->p)) < piece->r + .5f;
          for (size_t k = 0, n = h.p.size(); k < n; k++) {
            const vec2 u = h.p[k], e = h.p[(k + 1) % n] - u, w = vec2{a.x, a.z} - u;
            in |= len(w - e * clampf(dot(w, e) / std::max(1e-6f, dot(e, e)), 0, 1)) < .6f;
          }
          if (!in || (!piece && a.y <= h.base + .2f)) continue;
          old.rail.push_back({i, {}});
          for (auto &p : rails[i].p) old.rail.back().second.push_back(p.y), p.y = -1e6f;
        }
        version++;
        return;
      }
  }
  int homeTime = -1;  // what hangs on the houses goes with the date, see Kit::homeTime
  void mend() {
    LAP("World::mend");
    if (const int k = Kit::homeTime(gEnv.day); k != homeTime) {
      for (auto &t : tile)
        if (t->kind == TK_TOWN && homeTime >= 0 && t->state != Tile::EMPTY) t->stale = true;
      homeTime = k;
    }
    for (auto &t : tile) {
      if (t->kind != TK_TOWN) continue;
      if (t->again == Tile::BUILT) {
        if (t->state == Tile::LIVE) {
          t->mesh.commit(t->rm);
          t->glass.commit(t->rg);
          t->lights.swap(t->rl);
          redone.push_back(t->id);
          version++;
        }
        t->rm = t->rg = Cooked();
        t->again = Tile::EMPTY;
      }
      const bool a = t->stale && t->again == Tile::EMPTY && t->state == Tile::LIVE, f = t->staleFar && (!t->stale || t->state != Tile::LIVE) && t->again == Tile::EMPTY && t->afar == Tile::LIVE;
      if (!a && !f) continue;
      if (a) t->stale = false, t->again = Tile::QUEUED;
      if (f) t->staleFar = false, t->afar = Tile::QUEUED;
      {
        std::lock_guard<std::mutex> l(mx);
        jobs.push_front({t.get(), a ? AGAIN : FAR_});
      }
      cv.notify_one();
    }
  }
  // The rink melts in spring: its solids sink a kilometre, and come back with the winter.
  void ice(vec3 p) {
    if (!Waters::here()) return;
    const float to = gEnv.season == Env::WINTER ? 1024.f : -1024.f;
    const auto at = [&](float x, float z, float r) {
      if (fabsf(p.x - x) > 300 || fabsf(p.z - z) > 300) return;
      near(x, z, r, [&](int i, const Solid &) {
        Solid &s = sol[i];
        if (s.house == Waters::ICE && (s.yb > -500) != (to > 0)) s.y0 += to, s.ya += to, s.yb += to;
        return false;
      });
    };
    at(-112, 148, 20);
    for (auto &r : Grounds::rinks()) at(r.x, r.z, r.hl + 3);
  }
  // The same with what stands at the fair in its days of September.
  void fair(vec3 p) {
    if (!Kit::fairTown() || fabsf(p.x - Kit::FAIR_X) > 300 || fabsf(p.z - Kit::FAIR_Z) > 300) return;
    const float to = Kit::fairDay() ? 1024.f : -1024.f;
    near(Kit::FAIR_X, Kit::FAIR_Z, 60, [&](int i, const Solid &) {
      Solid &s = sol[i];
      if (s.house == Kit::FAIR && (s.yb > -500) != (to > 0)) s.y0 += to, s.ya += to, s.yb += to;
      return false;
    });
  }
  // Keeps the right tiles loaded around p; v lets it look ahead. Call once per frame. With block set it finishes everything in range before returning.
  void stream(vec3 p, vec3 v, bool block = false, bool preparing = false) {
    LAP("World::stream (lists)");
    if (block) ahead = {1e6f, 0, 1e6f};
    if (gTown.on) farStream(p, block), mend(), ice(p), fair(p), sendLamps();
    for (;;) {
      std::vector<Tile *> want;
      int busy = 0;
      vec3 q = p + v * 1.6f;
      for (auto &t : tile) {
        if (t->kind == TK_WATER || t->kind == TK_LAND) continue;
        t->d = std::min({t->dist(p), t->dist(q), std::max(13.f, t->dist(ahead))});
        int s = t->state;
        if (s == Tile::QUEUED) busy++;
        if (s == Tile::LIVE) {
          if (!t->grilles.empty()) shutters(*t, p);
          const bool out = t->d > DROP_R && !hold;
          if (out != t->going) {
            t->going = out;
            t->swap = gTime - std::max(0.f, SWAP - (gTime - t->swap));
          }
          if (out && (block || gTime - t->swap >= SWAP)) drop(*t);
        }
        if (s == Tile::EMPTY && t->d < NEAR_R) want.push_back(t.get());
        if (s == Tile::BUILT || (s == Tile::QUEUED && t->d < 1)) {
        }
      }
      std::sort(want.begin(), want.end(), [](Tile *a, Tile *b) { return a->d < b->d; });
      {
        std::lock_guard<std::mutex> l(mx);
        for (Tile *t : want) {
          if (!block && busy >= workers + 1) break;
          t->state = Tile::QUEUED;
          jobs.push_front({t, NEAR});
          busy++;
        }
      }
      cv.notify_all();
      int done = 0;
      size_t room = 5 << 20;
      bool gap = false;
      std::vector<Tile *> ready;
      for (auto &t : tile)
        if (t->state == Tile::BUILT) ready.push_back(t.get());
      std::sort(ready.begin(), ready.end(), [](Tile *a, Tile *b) { return a->d < b->d; });
      for (Tile *t : ready) {
        if (!block && t->d > 12) {  // he is not there yet: in pieces, 5 MB a picture, the nearest first
          LAP("World::stream (a tile to the card, in pieces)");
          if (done || !send(*t, room)) break;
        }
        commit(*t);
        if (!block && !preparing) t->swap = gTime;
        done++;
      }
      for (auto &t : tile)
        if (t->state != Tile::LIVE && t->kind != TK_WATER && t->kind != TK_LAND) gap |= block ? t->d < NEAR_R : t->d < 1;
      if (preparing) return;  // the replay is still behind its cover, nobody needs ground yet
      if (!gap) {
        if (!arcades.empty() && Mall::nearby({p.x, p.z})) passGrille(p);
        if (!heldGrilles.empty()) releaseGrilles(p);
        return;
      }
      LAP("World::stream (WAITING for the tile under him)");
      std::this_thread::sleep_for(std::chrono::milliseconds(1));  // the ground under the player must exist before the next step
    }
  }
  std::vector<vec3> noSignal;  // feet of the signal posts that lie on the ground in this picture
  bool signalDown(vec3 post) const {
    for (const vec3 &p : noSignal)
      if (fabsf(p.x - post.x) < .05f && fabsf(p.z - post.z) < .05f) return true;
    return false;
  }
  void drawProps(const Tile &t, vec3 eye, vec3 fwd) {
    if (Cost::without(Cost::PROPS)) return;
    LAP("World::drawProps");
    for (int i = t.prop0; i < t.prop0 + t.nprop; i++) {
      Prop &q = props[i];
      if (q.kind == PR_LEDGE) {
        if ((q.broken || q.hurt) && len(q.p - eye) < (q.tall() ? 500 : 160)) drawLedge(t, q);
        continue;
      }
      if (q.down() && isSignal(q.kind)) noSignal.push_back(q.p);
      if (q.broken ? q.down() : inWood(q.kind)) continue;  // a felled tree stands again while the replay shows the time before
      vec3 d = q.p - eye;
      float L = len(d);
      if (q.kind == PR_GRILLE && sol[q.sol0].yb < -500) continue;
      if (q.kind == PR_SHEER && d.x > 0) continue;
      if (q.kind >= PR_DISPLAY && q.kind <= PR_GRILLE && (L > (q.kind == PR_DISPLAY ? 80 : 48) || (!gBehind && dot(d, fwd) < -5))) continue;
      // A wire in this tile still reaches a pole past the prop cutoff.
      if (t.kind == TK_TOWN && ((isPole(q.kind) && L > 145) || (L > 210 && (q.kind == PR_LAMP || q.kind == PR_LAMPG || isSignal(q.kind))))) {
        const int shape = !isPole(q.kind) ? 0 : q.kind >= PR_POLE_MAIN ? 3 : q.kind >= PR_POLE_NEW ? 2 : 1;
        if (dot(d, fwd) > -30 || gBehind) {
          const mat4 X = Kit::stand(q);
          R.inst(&poleShape[shape], X);
          if (L <= 210 && gEnv.lamps() && isPoleLamp(q.kind)) R.lamp(xform(X, {2.32f, 7.7f, 0}), q.p);  // its light still fades there
        }
        continue;
      }
      if (L > (Kit::isBoard(q.kind) ? Ads::FAR : 210) || (PROPS[q.kind].h < 1.6f && L > 110) || (dot(d, fwd) < -30 && !gBehind)) continue;
      mat4 X = Kit::stand(q);
      if (q.kind == PR_ENTRY && sol[q.sol0].yb < -500)
        X = X * mTrans({-.617f,0,0}) * mYaw(-PI/2) * mTrans({.617f,0,0});
      if (q.kind == PR_SHOPDOOR && sol[q.sol0].yb < -500)  // open against the jamb
        X = X * mTrans({.65f,0,0}) * mYaw(-PI/2) * mTrans({-.65f,0,0});
      if (propMesh[q.kind].n) R.inst(&propMesh[q.kind], X, {q.kind == PR_STOCK ? 1.f + q.tag : 1.f, 1, 1, -1});
      if (propGlass[q.kind].n) R.inst(&propGlass[q.kind], X);
      if (q.tag && hasAd(q.kind)) label(q), adSeen(q.kind, q.tag, X);
      if (q.own >= 0 && (L < 130 || q.kind >= PR_PRICE))
        if (const GpuMesh *m = ownMesh(q.own)) R.inst(m, X);
      if (gEnv.lamps()) {
        if (q.kind == PR_LAMP || isPoleLamp(q.kind)) R.lamp(xform(X, {2.32f, 7.7f, 0}), q.p);
        if (q.kind == PR_LAMPG || q.kind == PR_LAMP2 || (gTown.on && (q.kind == PR_SIGNAL || q.kind == PR_SIGNAL_B))) R.lamp(xform(X, {2.32f, 8.7f, 0}), q.p);
        if (q.kind == PR_LOTLIGHT) R.lamp(xform(X, {0, 8.8f, 0}), q.p);
        if (q.kind == PR_LAMP2) R.lamp(xform(X, {-2.32f, 8.7f, 0}), q.p);
        if (q.kind == PR_POSTTOP) R.lamp(xform(X, {0, 5.7f, 0}), q.p);
      }
    }
  }
  // Whether the streets within r of p stand, and the look from afar of everything within far. For films, which can wait.
  bool whole(vec3 p, float r, float far, bool lamps = true) const {
    if (lamps && lampJobs) return false;
    for (auto &t : tile) {
      if (t->kind == TK_WATER || t->kind == TK_LAND) continue;
      const float d = t->dist(p);
      if ((d < r && t->state != Tile::LIVE) || (t->kind == TK_TOWN && d < far && t->afar != Tile::LIVE)) return false;
    }
    return true;
  }
  // Hands this frame's static geometry and props to the renderer.
  float horWant[32] = {}, horT = -1, horNow = 0;  // horT: when it was last looked at, from horAt
  vec3 horP{1e9f, 0, 0}, horAt{1e9f, 0, 0};
  // For the shaders' envAt: in 32 directions, the sine of the angle up to the highest roof within 200 m of the eye.
  void horizon(vec3 eye) {
    LAP("World::horizon");
    if (!gTown.on) return;
    const bool jump = len(eye - horP) > 40;
    if (jump || fabsf(gTime - horT) > .2f || len(eye - horAt) > 8) {
      std::fill(horWant, horWant + 32, 0.f);
      near(eye.x, eye.z, 200, [&](int, const Solid &s) {
        const float up = std::max(s.ya, s.yb) - eye.y;
        if (s.house < 0 || Wrecks::piece(s.house) || up < .5f || s.y0 > eye.y + 1) return false;  // buildings only: a mast or a sign over the highway would fill its whole direction
        vec2 c[6];
        const int n = s.t == SOL_POLY ? s.np : 4;
        for (int i = 0; i < n; i++) {
          if (s.t == SOL_POLY) {
            c[i] = vec2{s.cx, s.cz} + s.pt[i];
            continue;
          }
          const float u = i == 0 || i == 3 ? -s.hx : s.hx, v = i < 2 ? -s.hz : s.hz;
          c[i] = {s.cx + u * s.cs - v * s.sn, s.cz + u * s.sn + v * s.cs};
        }
        for (int i = 0; i < n; i++) {
          const vec2 a = c[i] - vec2{eye.x, eye.z}, e = c[(i + 1) % n] - c[i];
          const float L = len(e);
          for (float t = 0; t <= L;) {  // along the wall, in steps that skip no direction
            const vec2 q = a + e * (t / std::max(L, .01f));
            const float d = std::max(len(q), 1.f);
            float &h = horWant[(int)floorf(atan2f(q.y, q.x) * (16 / PI) + 32) & 31];
            h = std::max(h, up / sqrtf(d * d + up * up));
            t += std::max(d * .15f, .3f);
          }
        }
        return false;
      });
      horT = gTime, horAt = eye;
    }
    const float k = 1 - expf(-4 * clampf(fabsf(gTime - horNow), 0, .1f));
    for (int i = 0; i < 32; i++) R.hor[i] = jump ? horWant[i] : R.hor[i] + (horWant[i] - R.hor[i]) * k;  // roofs come up, they do not jump
    horP = eye, horNow = gTime;
  }
  void draw(vec3 eye, vec3 fwd) {
    const Kit::Ward *const hall = Kit::wardAt(eye);
    LAP("World::draw (lists)");
    horizon(eye);
    const Mall *mall = gTown.on ? Mall::nearby({eye.x, eye.z}) : nullptr;
    if (mall) {
      vec3 a = mall->at(mall->square), b = mall->at(mall->desk);
      R.courts = {a.x, a.z, b.x, b.z};
    }
    {  // not from one step to the next at the door: it is up by the time he gets there, for who looks in sees people in the light
      float in = mallAround(eye) && !onMallRoof(eye) ? 1.f : 0.f, near_ = 0;
      R.gate = {};
      const float w = mallAt(eye) ? 2.f : 1.f;
      for (auto a : arcades)  // who stands before the door has none of it
        for (auto &g : a->gates)
          if (const float k = 1 - smooth(5, 16, len(flat(eye - g.p))); !g.freight && fabsf(eye.y - g.p.y) < 5 && k > near_) near_ = k, R.gate = {g.p.x, g.p.z, g.out.x * w, g.out.z * w};
      in = std::max(in, near_);
      const float k = clampf(gTime - hallT, 0, .1f);
      hallK = len(eye - hallEye) > 12 ? in : clampf(in, hallK - k, hallK + k);
      hallT = gTime, hallEye = eye;
    }
    R.concourse = {hallK, mall && mall->above ? -mall->roof : mall && mall->seed == 62131 && mall->open(Mall::NORTH) ? 1.f : 0.f,
                   mall ? mall->X.m[0] : 0.f, mall ? mall->X.m[2] : 0.f};
    R.games = R.cinema = {};
    if (mall && mall->seed == 15344) {
      vec3 c = mall->at({995, 549});
      R.cinema = {c.x, c.z, mall->open(Mall::CINEMA) ? .83f : mall->open(Mall::CINEMA_DOOR) ? .36f : .015f, 1};
      vec3 g = mall->at({411, 776});
      R.games = {g.x, g.z, mall->open(Mall::GAMES) ? .86f : mall->open(Mall::GAMES_DOOR) ? .35f : .015f, 1};
    }
    R.arcade = mall ? mall->lighting() : vec4{0, 0, 0, 1};
    if (mall)
      for (auto a : arcades)
        if (a->mall == mall && !gWrecks.of(a->house).down)
          R.roofShade = [a](vec3 c, float r, vec3 sun) { return a->shaded(c, r, sun); };
    clearFelled();
    noSignal.clear();
    size_t room = 1 << 20;  // of snow banks to the card in one picture
    int start = 2;          // threads for them
    R.statics.clear();
    R.glassy.clear();
    R.fades.clear();
    if (rollerId >= 0) {
      const Tile &park = *tile[rollerId / Wrecks::PER];
      if (park.state == Tile::LIVE || park.far.n) R.statics.push_back(&rollerMarker[gWrecks.of(rollerId).down]);
    }
    for (auto &t : tile) {
      if (t->state == Tile::LIVE) {
        R.statics.push_back(&t->mesh);
        for (auto &w : t->wood)
          if (w.m.n) R.statics.push_back(&w.m);
        if (gEnv.snow > .5f && t->kind == TK_TOWN) {
          if (!t->cleared && start) {
            start--, t->cleared = 1;
            t->shovel = std::async(std::launch::async, [q = &gTown.get(t->a, t->b)] {
              Kit k;
              k.townBanks(*q);
              return cook(k.mesh, 32);
            });
          }
          if (t->cleared == 1 && t->shovel.wait_for(std::chrono::seconds(0)) == std::future_status::ready) t->heaps = t->shovel.get(), t->cleared = 2;
          if (t->cleared == 2 && room && (t->heaps.i.empty() || t->bank.send(t->heaps, t->sentBank, room))) t->heaps = Cooked(), t->cleared = 3;
          if (t->bank.n && gTime - t->swap > SWAP) R.statics.push_back(&t->bank);
        }
        if (gEnv.season == Env::WINTER && t->kind == TK_TOWN && Waters::here() && t->dist({-112, 0, 148}) <= 0) {  // made by a machine: also in a green winter
          if (!t->rink.vb) {
            Kit k;
            k.rinkMesh();
            t->rink.commit(cook(k.mesh, 32));
          }
          if (t->rink.n && gTime - t->swap > SWAP) R.statics.push_back(&t->rink);
        }
        if (Grounds::ice() && gEnv.snow > .4f && t->kind == TK_TOWN && t->dist({Grounds::hill().x, 0, Grounds::hill().z}) <= 0) {
          if (!t->rink.vb) {
            Kit k;
            k.hillMesh();
            t->rink.commit(cook(k.mesh, 32));
          }
          if (t->rink.n && gTime - t->swap > SWAP) R.statics.push_back(&t->rink);
        }
        for (auto &r : Grounds::rinks()) {
          if (!Grounds::ice() || t->kind != TK_TOWN || t->dist({r.x, 0, r.z}) > 0) continue;
          if (!t->rink.vb) {
            Kit k;
            k.rinkMesh(r);
            t->rink.commit(cook(k.mesh, 32));
          }
          if (t->rink.n && gTime - t->swap > SWAP) R.statics.push_back(&t->rink);
        }
        if (float k = (gTime - t->swap) / SWAP; k < 1 && t->far.n) {
          k = t->going ? 1 - sat(k) : sat(k);
          R.fades.push_back({{&t->mesh}, k, false});
          for (auto &w : t->wood)
            if (w.m.n) R.fades.back().m.push_back(&w.m);
          R.fades.push_back({{&t->far}, k, true});
        }
        if (t->glass.n) R.glassy.push_back(&t->glass);
      } else if (t->far.n && !Cost::without(Cost::AFAR))
        R.statics.push_back(&t->far);
      if (t->state != Tile::LIVE) {
        if (t->kind == TK_TOWN) farBoards(*t, eye);
        continue;
      }
      if (gEnv.lamps())
        for (auto &l : t->lights)
          if (len(l.p - eye) < l.r + 160 && R.power(l.p) > .5f) R.light(l.p, l.c * (gEnv.night() * .5f), l.r, l.d, l.cone);
      if (hall && !gEnv.lamps())  // under a roof they burn by day as well
        for (auto &l : t->lights)
          if (len(l.p - eye) < 45 && Kit::wardAt(l.p) == hall && R.power(l.p) > .5f) R.light(l.p, l.c * .5f, l.r, l.d, l.cone);
      if (fabsf(eye.x - RowHouse::x) < 36 && fabsf(eye.z - RowHouse::z) < 36) {
        float day = gEnv.lamps() ? 1 - gEnv.night() : 1;
        for (auto &l : t->lights)
          if (day > .01f && RowHouse::inside(l.p) && R.power(l.p) > .5f) R.light(l.p, l.c * (.5f * day), l.r, l.d, l.cone);
      }
      drawProps(*t, eye, fwd);
    }
    if (gEnv.lamps())
      for (auto &e : emit)
        if (e.kind == 6) R.lamp(e.p, e.p);
    R.statVer = gTown.on ? version * 368 + (int)gEnv.leafDay() : version * 4 + gEnv.season;  // bare trees throw other shadows
  }
};
static World W;
// A room: a lid overhead, and to all sides but one either a wall at hand or more of the lid. Under an awning the sky is a step away, under a bridge the view is open.
static bool indoorsAt(vec3 p) {
  if (!gTown.on) return false;
  if (Grounds::domeAt(p) || W.mallAround(p)) return true;  // too wide for that, and over an escalator on neither floor
  if (const TownClass on = gTown.at(p.x, p.z); on == TC_ROAD || on == TC_WALK || on == TC_DECK) return false;  // King Street under the mall has walls and a lid too
  if (W.ray(p, {0, 1, 0}, 30) > 29.9f) return false;  // the nave of a cathedral
  int gaps = 0;  // one: the door
  for (int i = 0; i < 8 && gaps < 2; i++) {
    const vec3 d = yawDir(i * PI / 4);
    const float far = W.ray(p, d, 60);
    gaps += far > 59.9f || (far > 2.4f && W.ray(p + d * 2.3f, {0, 1, 0}, 30) > 29.9f);
  }
  return gaps < 2;
}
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
  void push(int t, vec3 p, float mag = 0, int who = -1, int by = -1) {
    if (now.size() < 256) now.push_back({t, p, mag, who, by});
  }
  void flip() {
    last.swap(now);
    now.clear();
  }
};  // read `last`
static EventBus gEvents;

// After dark: pools of warm light under the lantern posts nearest the camera. The posts are baked into the tiles; each leaves an emitter of kind 5 at its bell.
static void lanternLights(vec3 eye) {
  if (!gEnv.lamps()) return;
  std::vector<std::pair<float, vec3>> v;
  for (auto &e : W.emit)
    if (e.kind == Kit::E_BONFIRE && Kit::pitParty()) R.light(e.p + vec3{0, .8f, 0}, vec3{1.f, .52f, .2f} * (3.4f + .5f * sinf(gTime * 9.1f) + .4f * sinf(gTime * 14.7f + 1)), 17);
  for (auto &e : W.emit)
    if (e.kind == 5 && R.power(e.p) > .5f) {
      float d = len(e.p - eye);
      if (d < 75) v.push_back({d, e.p});
    }
  size_t n = std::min<size_t>(v.size(), 12);
  std::partial_sort(v.begin(), v.begin() + n, v.end(), [](auto &a, auto &b) { return a.first < b.first; });
  for (size_t i = 0; i < n; i++) R.light(v[i].second, vec3{1.f, .80f, .52f} * (2.2f * smooth(75, 55, v[i].first)), 13);
}
