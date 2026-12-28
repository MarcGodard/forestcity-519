// ============================================================================
//  21c. BREAK-INS
//      Alone only. Any door can be tried. Behind nearly all of them somebody
//      lives or works, and he thinks better of it (burgle_lines.inc). Some
//      thirty places stand empty, and no map names them: fourteen of the
//      houses for sale (Kit::homeVacant), shops of invented chains after
//      hours, warehouses without a name, a row of storage units in four
//      yards, freight cars on sidings. Getting in is a small task of timing
//      that wants patience; noise is heard, alarms ring, dogs bark, the clock
//      runs. What he carries out is sold at one invented pawn shop.
//      Nobody is ever at home, and nobody gets hurt.
//      The rooms behind doors that the map does not have are in dens.h: one
//      stands at a time, inside the real walls, whose solids sink meanwhile.
// ============================================================================
#include "dens.h"

static vec4 tPawn, tStorage, tDepot[4];
static void paintBurgle() {  // called beside paintPlaces(). All names are made up: none is in the city's list of businesses
  tPawn = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0x2a1f3a);
    p.frame(0xd8a83a, 4, 4);
    for (int i = 0; i < 3; i++) p.disc(0xe8bc48, 40 + (i % 2) * 22.f + (i == 2 ? 22 : 0), i == 1 ? 34 : 58, 13, -1, 1);
    p.text("LOST & PROFIT", F_FUTURA, 50, 292, 60, 0xf4e6c0, 380);
    p.text("PAWNBROKER  *  WE ASK NO MORE THAN WE MUST", F_HELV, 15, 292, 19, 0xd8a83a, 380);
  });
  tStorage = gAtlas.add(512, 80, [](Paint &p) {
    p.all(0xc86a28);
    p.text("LOCK & FORGET", F_IMPACT, 50, 190, 40, 0xfdf6e0, 350);
    p.text("MINI STORAGE", F_HELV, 19, 440, 40, 0x2a1a10, 130);
  });
  static const char *const n[] = {"MOTHBALL COLD STORES", "HALF MOON FREIGHT", "SNOWSHOE SUPPLY", "THE CRATE COMPANY"};
  static const unsigned c[] = {0x24465a, 0x3a3a40, 0x5a2a2c, 0x35502f};
  for (int i = 0; i < 4; i++)
    tDepot[i] = gAtlas.add(320, 64, [i](Paint &p) {
      p.all(c[i]);
      p.frame(0xe8e4d8, 3, 4);
      p.text(n[i], F_HELV, 25, 160, 32, 0xf2eee0, 290);
    });
}

struct Burgle {
  enum Kind { HOUSE, SHOP, DEPOT, UNIT, WAGON };
  enum { DAYS = 24 };  // so long a place stays bare, and up to ten more
  struct Place {
    int kind;
    vec2 hint;             // near here: the place itself is found by what stands there, so a new bake may shift things
    int home = -1;         // of Kit::homes()
    bool ready = false, gone = false;
    vec3 door, back;       // on the ground before the wall; back: outside the other way out
    float in = 0, floor = 0;  // the way in; height of the floor
    bool hasBack = false;
    vec3 row;              // the middle of the front of a row of units
    std::string name;
    uint32_t seed = 0;
  };
  std::vector<Place> all;
  struct Done {
    vec2 p;
    int day = 0, times = 0;  // when it is worth a look again; how often he was there: a better lock each time
  };
  std::vector<Done> done;
  std::vector<int> bag;  // numbers of goods()
  int nights = 0;        // break-ins, for the save
  // ---- what there is to take. Never money ----
  struct Good {
    const char *name;
    int places;
    long worth;
    int shape;      // 0 carton, 1 a flat thing, 2 round, 3 tall, 4 a picture
    unsigned col;
    int where;      // bits by Kind, 32: a shop that sells no machines
  };
  static const std::vector<Good> &goods() {  // the number is in saves: only add at the end
    static const std::vector<Good> G = {
        {"a pair of silver candlesticks", 1, 190, 3, 0xc8ccd0, 1}, {"a mantel clock", 1, 150, 1, 0x6a4a2c, 1}, {"a painting of a moose", 2, 260, 4, 0x4a6a48, 1}, {"a bread machine", 2, 70, 0, 0xe4e0d8, 1},
        {"a record player", 2, 160, 1, 0x3a2a20, 1 | 8}, {"a vase that came with the house", 1, 45, 2, 0x4a7a8a, 1}, {"a brass lamp", 1, 65, 3, 0xc8a040, 1 | 8}, {"a box of old hockey cards", 1, 130, 0, 0xa8824e, 1 | 8},
        {"a stand mixer", 3, 280, 0, 0xb02a2c, 1}, {"a cordless drill", 1, 120, 1, 0xd8a020, 1 | 4}, {"a tile cutter", 2, 140, 1, 0x3a6a9a, 1 | 4}, {"a case of maple syrup", 2, 130, 0, 0x9a5a28, 4 | 16},
        {"a box of hockey pucks", 2, 60, 0, 0x4a4a4e, 4}, {"a carton of wool hats", 1, 80, 0, 0xa8824e, 4 | 16}, {"a carton of cables nobody can name", 1, 30, 0, 0xa8824e, 4 | 2}, {"a crate of snow globes", 2, 110, 0, 0x9a7a4a, 4 | 16},
        {"a battery for a fork lift", 4, 420, 0, 0x2a2c30, 4}, {"a camera", 1, 340, 1, 0x1c1c20, 2}, {"a pair of headphones", 1, 110, 2, 0x26282c, 2}, {"a games console", 2, 290, 1, 0x222428, 2},
        {"a loudspeaker, one of two", 2, 150, 0, 0x2a2624, 2 | 8 | 32}, {"a telephone that is only a dummy", 1, 5, 1, 0x101216, 2}, {"a tablet", 1, 230, 1, 0x30343a, 2}, {"a coffee machine", 3, 360, 0, 0xa0a4a8, 2 | 32},
        {"an accordion", 2, 310, 0, 0x8a1c24, 8}, {"a stuffed pike", 1, 90, 4, 0x5a6a4a, 8}, {"a lava lamp", 1, 35, 3, 0xd84a7a, 8}, {"a typewriter", 2, 120, 1, 0x3a5a50, 8}, {"skates from 1974", 1, 40, 1, 0x2a2420, 8},
        {"a box of work gloves", 1, 50, 0, 0xa8824e, 16 | 4}, {"a car radio, still in its box", 1, 160, 0, 0x30509a, 16}, {"a microwave, still in its box", 3, 170, 0, 0xc8c4b8, 16}, {"a case of canned corn", 2, 25, 0, 0xc8a83a, 16},
        {"an auger for a snow blower", 3, 240, 3, 0xc84a20, 16}, {"a pair of boots, one left, one right", 1, 160, 0, 0x4a5a68, 32}, {"a winter coat with the tag still on", 2, 280, 0, 0x7a2a30, 32}, {"a bag of wool socks", 1, 45, 0, 0xb0a890, 32},
        {"a hat nobody should wear", 1, 60, 2, 0x8a3a8a, 32}, {"the arm of a mannequin", 1, 3, 3, 0xd8c0a8, 32}, {"a tent for two, never pitched", 2, 230, 0, 0x3a6a4a, 32}};
    return G;
  }
  struct Item {
    vec3 p;
    float yaw;
    int good;
    bool taken = false;
  };
  std::vector<Item> item;

  // ---- where he is with it ----
  enum Phase { IDLE, CHOOSE, TASK, INSIDE, PAWN } phase = IDLE;
  enum Way { DOOR, WINDOW, LOCK, PANEL, WAYS };
  int at = -1, pick = 0, way = 0, took = 0;
  long worth = 0;
  float t = 0, prog = 0, force = 0, needle = 0, rest = 0, stick = 0, band = .6f;  // of the task
  int pins = 0, pinsAll = 4;
  float heard = 0, flash = 0, hush = 0;  // heard: 1 is a call to the police. flash: the last noise, for the eye. hush: how much a passing car covers now
  int told = 0;
  float inT = 0, alarmT = -1, beepT = 0, ringT = -1, ringing = 0, siege = 0, seenT = 0, stepT = 0, lateT = 0;
  bool alarm = false, dogIn = false, friends_ = false, torch = true, called = false, late = false;
  int open_ = -1;  // the house whose door he has opened tonight
  float openDay = 0;
  Stray dog;
  float dogT = 0;
  // the room that stands
  Den den[Den::KINDS];
  int room = -1;          // of den
  vec3 roomAt;            // its origin: on the floor, in the middle of the way in
  float roomYaw = 0;
  std::vector<std::pair<int, Solid>> sunk;
  std::vector<int> walls, leafs;
  int leafOf = -1;

  static uint32_t mix(uint32_t a, uint32_t b) {
    a = (a ^ b * 0x9e3779b9u) * 0x85ebca6bu, a ^= a >> 13, a *= 0xc2b2ae35u;
    return a ^ a >> 16;
  }
  static uint32_t seedOf(vec2 p) { return mix((uint32_t)(int)roundf(p.x / 4), (uint32_t)(int)roundf(p.y / 4)); }
  static int night() { return (int)floorf((float)gEnv.day + (gEnv.hour - 12) / 24.f); }  // the same from noon to noon
  static bool dark() { return gEnv.hour >= 21 || gEnv.hour < 6; }
  static bool alone() { return gTown.on && !gEnv.live; }
  struct Signs {
    bool alarm, dog, ajar, keen;  // ajar: a window is not quite shut; keen: the neighbour sleeps badly
  };
  static Signs signs(const Place &p) {
    const uint32_t h = mix(p.seed, (uint32_t)night() * 7919u);
    return {(h & 255) < (p.kind == SHOP ? 150u : p.kind == WAGON ? 0u : 95u), (h >> 8 & 255) < (p.kind == DEPOT ? 95u : p.kind == UNIT ? 60u : 0u), p.kind != WAGON && p.kind != UNIT && (h >> 16 & 255) < 100, (h >> 24) < 80};
  }
  const Done *doneAt(vec3 q) const {
    for (auto &d : done)
      if (len(d.p - vec2{q.x, q.z}) < 25) return &d;
    return nullptr;
  }
  vec3 local(vec3 p) const {
    const vec3 d = p - roomAt, f = yawDir(roomYaw);
    return {d.x * f.x + d.z * f.z, d.y, -d.x * f.z + d.z * f.x};
  }
  static vec3 off(vec3 o, float yaw, float x, float y, float z) {
    const vec3 f = yawDir(yaw);
    return {o.x + f.x * x - f.z * z, o.y + y, o.z + f.z * x + f.x * z};
  }
  vec3 world(vec3 l) const { return off(roomAt, roomYaw, l.x, l.y, l.z); }
  bool holds(vec3 p) const {
    if (room < 0) return false;
    const vec3 l = local(p);
    const Den &d = den[room];
    return l.x > -.3f && l.x < d.N + .3f && l.z > -d.L - .3f && l.z < d.R + .3f && l.y > -1 && l.y < d.H + .5f;
  }

  // ---- solids of his own ----
  static int raise(vec3 o, float yaw, vec3 lo, vec3 hi, int surf) {  // a box in the frame at o; its number in the world
    const vec3 c = off(o, yaw, (lo.x + hi.x) * .5f, 0, (lo.z + hi.z) * .5f), h = (hi - lo) * .5f;
    Kit k;
    k.solid(SOL_BOX, c, h, yaw, o.y + lo.y, o.y + hi.y, o.y + hi.y, surf);
    const int i = W.sSol.take(1);
    if (W.sSol.top > (int)W.sol.size()) W.sol.resize((size_t)W.sSol.top);
    if (W.mark.size() < W.sol.size()) W.mark.resize(W.sol.size(), 0);
    W.sol[(size_t)i] = k.sol[0];
    cells(k.sol[0], [&](std::vector<int> &q) { q.push_back(i); });
    return i;
  }
  template <class F>
  static void cells(const Solid &s, F &&fn) {
    const vec2 q = s.reach();
    for (int b = World::cz(s.cz - q.y - World::PAD); b <= World::cz(s.cz + q.y + World::PAD); b++)
      for (int a = World::cx(s.cx - q.x - World::PAD); a <= World::cx(s.cx + q.x + World::PAD); a++) fn(W.cell[(size_t)World::slotOf(a, b)]);
  }
  static void raze(std::vector<int> &v) {
    for (int i : v) {
      cells(W.sol[(size_t)i], [&](std::vector<int> &q) { q.erase(std::remove(q.begin(), q.end(), i), q.end()); });
      W.sol[(size_t)i].sink();
      W.sSol.give(i, 1);
    }
    v.clear();
  }
  // What stands in the way of the room goes down until he leaves. Tiles this close to him are never dropped, but one may be built anew: then its solids are its own business.
  void clearRoom() {
    const Den &d = den[room];
    const vec3 c = world({d.N * .5f, 0, (d.R - d.L) * .5f});
    W.near(c.x, c.z, len(vec2{d.N, d.L + d.R}) * .5f + 1, [&](int i, const Solid &s) {
      if (s.yb < roomAt.y + .02f || s.y0 > roomAt.y + d.H + .3f || s.yb < -500) return false;
      bool in = false;
      float u, v;
      for (float x = -.2f; x <= d.N + .2f && !in; x += .4f)
        for (float z = -d.L - .2f; z <= d.R + .2f && !in; z += .4f) {
          const vec3 p = world({x, 0, z});
          in = s.local(p.x, p.z, u, v, .2f);
        }
      if (in) sunk.push_back({i, s});
      return false;
    });
    for (auto &q : sunk) W.sol[(size_t)q.first].y0 -= 2048, W.sol[(size_t)q.first].ya -= 2048, W.sol[(size_t)q.first].yb -= 2048;
  }
  void stand(int kind, vec3 o, float yaw) {
    strike();
    room = kind, roomAt = o, roomYaw = yaw;
    Den &d = den[kind];
    if (d.box.empty()) d.build(kind), d.gpu.upload(d.m), d.m.clear();
    clearRoom();
    for (auto &b : d.box) walls.push_back(raise(o, yaw, b.lo, b.hi, b.surf));
  }
  void strike() {
    raze(walls);
    for (auto &q : sunk) {
      Solid &s = W.sol[(size_t)q.first];
      if (s.yb < -500 && s.cx == q.second.cx && s.cz == q.second.cz && s.hx == q.second.hx) s.y0 = q.second.y0, s.ya = q.second.ya, s.yb = q.second.yb;
    }
    sunk.clear();
    room = -1;
  }

  // ---- finding the places ----
  static bool insideAny(vec2 q, const TownHouse *but = nullptr) {
    bool in = false;
    Kit::housesNear(q, 40, [&](const TownHouse &h) { in = in || (&h != but && h.y0 < 2.4f && Kit::houseOff(h, q) <= 0); });
    return in;
  }
  static bool ground(vec2 q) {  // dry, no road, nothing built
    const TownClass c = gTown.at(q.x, q.y);
    return c != TC_ROAD && c != TC_WATER && !gTown.wet(q.x, q.y) && !insideAny(q);
  }
  static float top(vec3 door, float yaw, float N, float L, float R) {
    float y = -1e9f;
    for (float x = 0; x <= N + .1f; x += N / 6)
      for (float z = -L; z <= R + .1f; z += (L + R) / 6) {
        const vec3 p = off(door, yaw, x, 0, z);
        y = std::max(y, gTown.lift(p.x, p.z));
      }
    return y;
  }
  // A plain industrial building without a name or a shop, a wall of which has room for a door and the hall behind it.
  static bool depotIn(const TownHouse &h, Place &p) {
    if ((h.kind != TB_PLANT && h.kind != TB_STORE) || !h.shop.empty() || *gTown.text(h.name) || h.y0 > 0 || h.H < 4.6f || h.p.size() < 4 || gTown.looks[h.look].has("name")) return false;
    const size_t n = h.p.size();
    for (size_t e = 0; e < n; e++) {
      const vec2 a = h.p[(e + 1) % n], b = h.p[e];
      const float w = len(b - a);
      if (w < 7) continue;
      const vec2 r = (b - a) * (1 / w), in{r.y, -r.x};
      for (float f : {.5f, .35f, .65f, .2f, .8f}) {
        const vec2 q = a + r * (w * f);
        const float yaw = atan2f(in.y, in.x);
        bool ok = ground(q - in * 1.2f) && ground(q - in * 3.f) && ground(q - in * 1.2f + r * 1.2f) && ground(q - in * 1.2f - r * 1.2f);
        const vec3 o{q.x, 0, q.y};
        for (float x = .3f; x < 16.8f && ok; x += 2.7f)
          for (float z = -5.3f; z < 6.4f && ok; z += 2.3f) {
            const vec3 k = off(o, yaw, x, 0, z);
            ok = Kit::houseOff(h, {k.x, k.z}) <= 0;
          }
        if (!ok) continue;
        p.door = {q.x, 0, q.y}, p.in = yaw, p.hasBack = false;
        float best = 9;
        for (size_t i = 0; i < n; i++) {  // the other way out: the middle of the wall farthest from here with room before it
          const vec2 c = h.p[(i + 1) % n], d = h.p[i];
          if (i == e || len(d - c) < 3) continue;
          const vec2 k = norm(d - c), m = (c + d) * .5f - vec2{k.y, -k.x} * 1.3f;
          if (const float l = len(m - q); l > best && ground(m)) best = l, p.back = {m.x, 0, m.y}, p.hasBack = true;
        }
        return true;
      }
    }
    return false;
  }
  static constexpr float ROW = 8.6f, DEEP = 6.2f, BAY = 3.4f;  // half the length of a row of units, its depth, one unit
  static bool rowAt(vec2 c, float yaw, Place &p) {  // c: the middle of its front
    float lo = 1e9f, hi = -1e9f;
    const vec3 o{c.x, 0, c.y};
    for (float x = -5; x < DEEP + 1.5f; x += 1.6f)
      for (float z = -ROW - 1; z < ROW + 1.1f; z += 1.6f) {
        const vec3 q = off(o, yaw, x, 0, z);
        const TownClass k = gTown.at(q.x, q.z);
        if (k != TC_LOT && k != TC_PAVED && k != TC_GRAVEL && k != TC_APRON && k != TC_GRASS) return false;
        if (x > -2) lo = std::min(lo, gTown.lift(q.x, q.z)), hi = std::max(hi, gTown.lift(q.x, q.z));
      }
    if (hi - lo > .7f) return false;
    for (float x = -3; x < DEEP + 2; x += 3)
      for (float z = -ROW - 1; z < ROW + 2; z += 3) {
        const vec3 q = off(o, yaw, x, 0, z);
        if (insideAny({q.x, q.z})) return false;
        for (auto &s : gTown.stalls)
          if (len(s.p + s.u * (s.n * 1.4f) - vec2{q.x, q.z}) < s.n * 1.5f + 5) return false;
        const TownTile &t = gTown.get(gTown.ix(q.x), gTown.iz(q.z));
        for (auto &e : t.tree)
          if (len(e.p - vec2{q.x, q.z}) < 3.2f) return false;
        for (auto &e : t.fixed)
          if (len(e.p - vec2{q.x, q.z}) < 2.6f) return false;
      }
    p.row = {c.x, lo + CURB, c.y}, p.in = yaw, p.floor = hi + CURB + .04f;
    const vec3 d = off(p.row, yaw, 0, 0, ((int)(p.seed % 5) - 2) * BAY);
    p.door = {d.x, 0, d.z}, p.hasBack = false;
    return true;
  }
  static bool wagonAt(vec2 from, Place &p, const std::vector<Place> &had) {
    float best = 1e9f;
    for (auto &t : gTown.rail) {
      if (t.bridge || t.p.size() < 2) continue;
      for (size_t i = 1; i < t.p.size(); i++) {
        const vec3 e = flat(t.p[i] - t.p[i - 1]);
        const float l = len(e);
        if (l < 1) continue;
        for (float s = 0; s < l; s += 15) {
          const vec3 q = t.p[i - 1] + (t.p[i] - t.p[i - 1]) * (s / l), f = e / l;
          const float d = len(vec2{q.x, q.z} - from);
          if (d > best || d > 700) continue;
          bool ok = true, left = true, right = true;
          for (auto &o : had) ok = ok && (o.kind != WAGON || !o.ready || len(flat(o.door - q)) > 90);
          for (auto &w : trains.line)
            for (auto &k : w.p) ok = ok && len(flat(k - q)) > 14;
          for (float u = -12; u <= 12 && ok; u += 4) {
            const vec3 k = q + f * u;
            ok = gTown.at(k.x, k.z) != TC_ROAD && !insideAny({k.x, k.z}) && !gTown.wet(k.x, k.z);
            float off_ = 9;
            for (size_t j = 1; j < t.p.size(); j++) {
              const vec3 g = flat(t.p[j] - t.p[j - 1]), w = flat(k - t.p[j - 1]);
              off_ = std::min(off_, len(w - g * sat(dot(w, g) / std::max(.01f, dot(g, g)))));
            }
            ok = ok && off_ < .3f;  // straight as long as the car is
          }
          if (!ok) continue;
          const vec3 n{-f.z, 0, f.x};
          for (auto &w : gTown.rail)
            for (size_t j = 1; j < w.p.size(); j++) {
              const vec3 g = flat(w.p[j] - w.p[j - 1]), k = flat(q - w.p[j - 1]), c = k - g * sat(dot(k, g) / std::max(.01f, dot(g, g)));
              if (len(c) > 1 && len(c) < 6) (dot(c, n) > 0 ? left : right) = false;  // another track there: he stands on the other side
            }
          if (!left && !right) continue;
          const vec3 side = right ? n : n * -1.f, a = q + side * 2.9f;
          if (!ground({a.x, a.z})) continue;
          best = d, p.row = {q.x, gTown.lift(q.x, q.z) + q.y, q.z}, p.door = flat(q + side * 1.5f), p.in = atan2f(-side.z, -side.x), p.floor = p.row.y + 1.24f, p.hasBack = false;
        }
      }
    }
    return best < 1e8f;
  }
  // Where the place really is, once he is near enough for its tiles to be in memory anyway.
  void seat(Place &p) {
    p.ready = true, p.gone = true;
    p.seed = seedOf(p.hint);
    if (p.kind == HOUSE) {
      const Kit::Home &h = Kit::homes()[(size_t)p.home];
      p.door = {h.door.x, 0, h.door.y}, p.in = h.yaw(), p.floor = h.up + CURB + Kit::HF, p.gone = false;
    } else if (p.kind == DEPOT) {
      float best = 45;  // the big building nearest to the point, and only that one: once a map knows whose it is, the place drops out
      Kit::housesNear(p.hint, best, [&](const TownHouse &h) {
        Place q = p;
        q.gone = true;
        if (h.kind != TB_PLANT && h.kind != TB_STORE && h.kind != TB_OFFICE) return;
        if (const float d = Kit::houseOff(h, p.hint); d < best) q.gone = !depotIn(h, q), best = d, p = q;
      });
      if (!p.gone) {
        const vec3 o = off(p.door, p.in, -1, 0, 0);
        p.floor = top(p.door, p.in, 16.5f, 5.3f, 6.3f) + CURB + .06f;
        p.gone = fabsf(p.floor - gTown.lift(o.x, o.z)) > 1.1f;  // on a slope: the door would hang in the air
      }
    } else if (p.kind == SHOP) {
      float best = 60;
      Kit::housesNear(p.hint, best, [&](const TownHouse &h) {
        for (auto &s : h.shop) {
          Shopping::Door d;
          if (!invented(s) || !Shopping::doorOf(h, s, d)) continue;
          const float l = len(vec2{d.p.x, d.p.z} - p.hint), yaw = wrapPi(d.yaw + PI);
          if (l > best) continue;
          const vec3 o = flat(d.p) + yawDir(yaw) * .9f;
          bool ok = true;
          for (float x = .4f; x < 8.4f && ok; x += 2)
            for (float z : {-2.8f, 0.f, 2.8f}) {
              const vec3 q = off(o, yaw, x, 0, z);
              ok = ok && Kit::houseOff(h, {q.x, q.z}) <= 0;
            }
          if (ok) best = l, p.door = o, p.in = yaw, p.name = gTown.text(s.name), p.gone = false;
        }
      });
      if (!p.gone) p.floor = top(p.door, p.in, 8.4f, 3, 3) + CURB + .06f;
    } else if (p.kind == UNIT) {
      for (float r = 0; r < 150 && p.gone; r += 6)
        for (int k = 0; k < (r > 0 ? 14 : 1) && p.gone; k++)
          for (int a = 0; a < 8 && p.gone; a++) p.gone = !rowAt(p.hint + vec2{cosf(k * TAU / 14), sinf(k * TAU / 14)} * r, a * PI / 4 + (p.seed % 9) * .02f, p);
    } else
      p.gone = !wagonAt(p.hint, p, all);
    if (p.gone) return;
    if (p.kind != HOUSE) p.door.y = gTown.lift(p.door.x, p.door.z), p.back.y = gTown.lift(p.back.x, p.back.z);
    else p.door.y = Kit::homes()[(size_t)p.home].up;
    if (p.kind == DEPOT) p.name = std::to_string(p.seed % 4);
  }
  static bool invented(const TownHouse::Shop &s) {  // the branch of a chain, whose names tools/city_shops.py makes up, and no front of a real shop beside it. Nothing that anybody needs
    const std::string n = gTown.text(s.name);
    for (const char *w : {"THRIFT", "SECOND HAND", "PET "})
      if (n.find(w) != std::string::npos) return false;
    return s.trade >= 'A' && s.trade <= 'Z' && strchr("EVFCHS", s.trade) && !gTown.fronts.count(s.name) && n.find(' ') != std::string::npos;  // one word: only what it is, where the name is not known
  }
  // Picked by the word burgle=-1 of linux/burgle.inc, spread over the city.
  static const std::vector<Place> &hints() {
    static const std::vector<Place> H = {
#include "burgle_places.inc"
    };
    return H;
  }
  void init() {
    all.clear();
    if (!gTown.on) return;
    for (int i = 0; i < (int)Kit::homes().size(); i++)
      if (Kit::homeVacant(i)) {
        Place p{HOUSE, Kit::homes()[(size_t)i].door};
        p.home = i, all.push_back(p);
      }
    if (gTown.file == "london-on") all.insert(all.end(), hints().begin(), hints().end());
  }

  // ---- doors that are somebody's ----
  enum { H = 1, F = 2, S_ = 4, W_ = 8, C = 16, G = 32, D = 1, E = 2, N = 4 };
  enum Fuss { BARK = 1, LIGHT, CURTAIN, COUGH, RADIO, STEPS, PEEP };
  struct Line {
    int where, when, year, fx;
    const char *text;
  };
  static const std::vector<Line> &lines() {
    enum { S = S_, W = W_ };
    static const std::vector<Line> L = {
#include "burgle_lines.inc"
    };
    return L;
  }
  struct Knock {
    vec3 p;    // on the ground at the door
    float in;  // the way in
    int where, home = -1;
  };
  std::vector<Knock> knocks;
  vec3 knockAt{1e9f, 0, 0};
  int hinted = 0;
  float sayT = 0;
  std::string saying;
  uint32_t said = 0;
  struct Stir {  // something moves behind that door
    int fx = 0;
    float t = 0;
    vec3 p;
    float in = 0;
    bool seen = false;  // door is known: what moves is drawn on that very door
    Kit::FrontDoor door;
  } stir;
  void listen(vec3 c) {
    if (len(flat(c - knockAt)) < 3) return;
    knockAt = c, knocks.clear();
    const vec2 q{c.x, c.z};
    Kit::housesNear(q, 12, [&](const TownHouse &h) {
      if (Kit::houseOff(h, q) > 9 || h.y0 > 0) return;
      if (const int i = Kit::homeOf(h); i >= 0) {
        const Kit::Home &k = Kit::homes()[(size_t)i];
        if (!estate.owns(i)) knocks.push_back({{k.door.x, k.up, k.door.y}, k.yaw(), H, i});
        return;
      }
      for (auto &s : h.shop) {
        Shopping::Door d;
        if (Shopping::doorOf(h, s, d)) knocks.push_back({flat(d.p) + yawDir(d.yaw) * -.9f + vec3{0, d.p.y - 1, 0}, wrapPi(d.yaw + PI), S_});
      }
      Kit::Home k;
      if (Kit::dwelling(h)) {
        if (Kit::homeAt(h, k) && len(k.door - vec2{SAFE.p.x, SAFE.p.z}) > 3)  // not where he lives
          knocks.push_back({{k.door.x, k.up, k.door.y}, k.yaw(), h.kind == TB_HOUSE ? H : F});
        return;
      }
      if (!h.shop.empty() || h.kind == TB_SHED || h.kind == TB_CANOPY || h.kind == TB_PARKADE) return;
      const size_t n = h.p.size();
      const vec2 a = h.p[(size_t)(h.main + 1) % n], b = h.p[(size_t)h.main % n], m = (a + b) * .5f, r = norm(b - a);
      const int w = h.kind == TB_CHURCH ? G : h.kind == TB_CIVIC || h.kind == TB_STATION || h.kind == TB_POLICE ? C : W_;
      knocks.push_back({{m.x, gTown.lift(m.x, m.y), m.y}, atan2f(-r.x, r.y), w});
    });
  }
  const Knock *knocking() const {
    const Knock *o = nullptr;
    float best = 1.9f;
    for (auto &k : knocks) {
      const float d = len(flat(hero.p - k.p));
      if (d < best && fabsf(hero.p.y - k.p.y) < 2.2f && dot(yawDir(k.in), flat(k.p - hero.p)) > -.4f) best = d, o = &k;
    }
    return o;
  }
  // The same line at the same door all night. One line of each door is as likely as the other.
  static const Line &lineFor(vec2 door, int where) {
    std::vector<const Line *> q;
    const int when = gEnv.hour >= 7 && gEnv.hour < 18 ? D : gEnv.hour >= 18 && gEnv.hour < 23 ? E : N;
    for (auto &l : lines())
      if ((l.where & where) && (l.when & when) && l.year >> gEnv.season & 1) q.push_back(&l);
    return q.empty() ? lines()[0] : *q[mix(seedOf(door), (uint32_t)night() * 31u) % q.size()];
  }
  void refuse(const Knock &k) {
    const Line &l = lineFor({k.p.x, k.p.z}, k.where);
    const uint32_t id = seedOf({k.p.x, k.p.z});
    const bool again = said == id && sayT > 0;
    said = id, sayT = 5, saying = l.text;
    if (again) return;
    snd.play(SX_CLICK, .35f, 0, .55f);  // the handle
    stir = {l.fx, 0, k.p, k.in};
    stir.seen = Kit::frontDoor(k.p, stir.door);
    if (l.fx == CURTAIN) {  // next door, if there is one with a curtain
      Kit::FrontDoor d;
      float best = 1e9f;
      for (auto &o : knocks)
        if (const float far = len(flat(o.p - k.p)); far > 5 && far < best && (o.where & (H | F)) && Kit::frontDoor(o.p, d) && d.curtain()) best = far, stir.p = o.p, stir.in = o.in, stir.door = d, stir.seen = true;
      if (best > 1e8f) {  // none: then it is this door
        stir.fx = PEEP;
        for (auto &q : lines())
          if (q.fx == PEEP) saying = q.text;
      }
    }
  }
  void stirring(float dt) {
    if (!stir.fx) return;
    const float was = stir.t;
    stir.t += dt;
    const vec3 p = off(stir.p, stir.in, 1.5f, 1.2f, .5f);
    const auto now = [&](float x) { return was < x && stir.t >= x; };
    if (stir.fx == BARK)
      for (float x : {.35f, .8f, 1.15f, 2.4f, 2.8f, 4.6f})
        if (now(x)) noiseAt(SX_BARK, p, .8f, .8f + (said % 7) * .07f);
    if (stir.fx == COUGH && (now(.5f) || now(.8f))) noiseAt(SX_OOH, p + vec3{0, 2.4f, 0}, .35f, now(.5f) ? .52f : .47f);
    if (stir.fx == STEPS)
      for (int i = 0; i < 6; i++)
        if (now(.4f + i * .42f)) noiseAt(SX_STEP_WOOD, off(stir.p, stir.in, 4 - i * .5f, .5f, 0), .8f, .9f + (i & 1) * .1f);
    if (stir.fx == LIGHT && now(.7f)) noiseAt(SX_CLICK, p, .35f, .8f);
    if (stir.t > 9) stir.fx = 0;
  }

  // ---- noise, and who hears it ----
  vec3 spotAt() const { return at >= 0 ? all[(size_t)at].door : hero.p; }
  void noise(float k) {
    k *= 1 - .75f * hush;
    heard += k, flash = std::min(1.f, flash + k * 3);
  }
  void hearing(float dt) {
    const Place &p = all[(size_t)at];
    const Signs s = signs(p);
    flash = std::max(0.f, flash - dt * 1.3f);
    heard = std::max(0.f, heard - dt * .012f);
    float h = .35f * sat(gEnv.rain);
    for (auto &c : cars.v)
      if (c.on && c.id != hero.veh && c.engine && len(c.v) > 4) h = std::max(h, smooth(42, 16, len(c.p - p.door)));
    hush = damp(hush, h, 3, dt);
    if ((seenT -= dt) < 0) {
      seenT = .25f;
      const vec3 e = hero.p;
      if (phase != INSIDE && way != PANEL) {
        const int w = police.witness(e) == 2 ? 2 : life.witness(e, dark() ? 15.f : 30.f) > 0;
        if (w == 2) police.crime(1, 1, e, true);
        else if (w) heard += force > .05f || prog > .9f || way >= LOCK ? .028f : .006f, flash = std::max(flash, .5f), sawHim = 2;  // whoever stands still at a door only looks forgetful
      }
    }
    sawHim = std::max(0.f, sawHim - dt);
    const float k = heard * (s.keen ? 1.25f : 1.f);
    const vec3 next = off(p.door, p.in, 2, 1.2f, 14);
    if (k > .35f && !(told & 1)) told |= 1, noiseAt(SX_BARK, next, .7f, .9f), think("A dog, somewhere down the street. Quiet now.");
    if (k > .65f && !(told & 2)) told |= 2, stir = {LIGHT, 0, off(p.door, p.in, 0, 0, 14), p.in}, think(p.kind == WAGON ? "A lamp moves, far down the yard." : "A light goes on next door. Hold still a while.");
    if (heard >= 1 && !called) call("Somebody is on the telephone about you");
    if (called) heard = std::min(heard, 1.f);
  }
  float sawHim = 0;
  void call(const char *why) {
    called = true;
    police.calls.push_back({6, .9f, 1, spotAt()});
    gDash.hint(why, 4);
  }
  static void think(const std::string &s) { gDash.hint(s, 3.5f); }

  // ---- his hands ----
  struct Hands {
    bool go = false, leave = false, up = false, down = false, retry = false, held = false;
    float push = 0;
  } hand;
  bool busy() const { return phase == CHOOSE || phase == TASK || phase == PAWN; }
  bool keys(const Input &in) {  // true: they are not for his feet
    if (!busy()) return false;
    hand.go |= in.hit[K_ACT] || in.hit[K_OLLIE] || in.hit[K_FIRE] || in.hit[K_OK];
    hand.leave |= in.hit[K_ENTER] || in.hit[K_BOARD] || in.hit[K_AIM];
    hand.up |= in.hit[K_UP] || in.wheel > 0, hand.down |= in.hit[K_DOWN] || in.wheel < 0;
    if (in.pad && fabsf(in.ly) > .6f) {
      if (!tilted) (in.ly > 0 ? hand.up : hand.down) = true;
      tilted = true;
    } else
      tilted = false;
    hand.retry |= in.hit[K_T];
    hand.held = in.down[K_ACT] || in.down[K_OLLIE] || in.down[K_FIRE];
    hand.push = std::max(fabsf(in.across()), sat(fabsf(in.mx) * .05f));
    if (hand.held) hand.push = std::max(hand.push, 1.f);
    return true;
  }
  bool tilted = false;
  void quit() { phase = room >= 0 || (at >= 0 && phase == TASK && way == PANEL) ? INSIDE : IDLE, at = phase == IDLE ? -1 : at; }

  // Early in a tick: what he does with a panel up, before any door looks at E.
  void hands(float dt) {
    if (!busy()) return void(hand = Hands());
    const Hands k = hand;
    hand = Hands();
    gKeys.act = gKeys.retry = false, Keys::claim();
    if (hero.dead || hero.busted || hero.mode != PM_FOOT) return quit();
    if (k.leave) return snd.play(SX_CLICK, .3f, 0, .7f), quit();
    if (phase == PAWN) return counter(k);
    if (hero.heat > 0 && way != PANEL) return gDash.hint("Not with the police behind you.", 3), quit();
    t += dt;
    if (phase == CHOOSE) {
      const int was = pick;
      const Place &p = all[(size_t)at];
      const int n = ways(p);
      if (k.up) pick = (pick + n - 1) % n;
      if (k.down) pick = (pick + 1) % n;
      if (pick != was) snd.play(SX_CLICK, .3f, 0, 1.4f);
      if (k.go && t > .25f) begin(wayOf(p, pick));
      return;
    }
    hearing(dt);
    const float was = prog;
    if (way == DOOR) {  // he leans on it: just below where it cries out, it gives
      force = clampf(force + (k.held ? .62f : -1.5f) * dt, 0, 1);
      band = .62f + .13f * sinf(t * .7f + at) + .05f * sinf(t * 1.9f);
      if (force > band) {
        noise(dt * 1.1f);
        if ((stick -= dt) < 0) stick = .35f, noiseAt(SX_STEP_WOOD, spotAt() + vec3{0, 1, 0}, 1, .5f);
      } else if (force > band - .17f)
        prog += dt * .13f;
      if ((int)(prog * 3) != (int)(was * 3)) noise(.13f), noiseAt(SX_HAMMER, spotAt() + vec3{0, 1, 0}, .5f, .5f);
    } else if (way == WINDOW) {  // slowly, or the pane sings; twice it sticks, and he has to let it be
      force = clampf(force + (k.push * .9f - force * 1.0f) * dt, 0, 1);
      const float at_ = prog < .36f ? .36f : prog < .71f ? .71f : 2;
      if (rest > 0) {
        rest -= dt * (k.push > .1f ? -.2f : 1);
        if (rest > 2.5f) rest = 2.5f;
        if (k.push > .1f) noise(dt * .22f), force = 0;
      } else {
        prog += force * dt * (signs(all[(size_t)at]).ajar ? .20f : .14f);
        if (force > .62f) {
          noise(dt * .55f);
          if ((stick -= dt) < 0) stick = .3f, noiseAt(SX_SQUEAK, spotAt() + vec3{0, 1.4f, 0}, .5f, .6f);
        }
        if (was < at_ && prog >= at_) rest = 1.5f, force = 0, noiseAt(SX_CLICK, spotAt(), .5f, .5f);
      }
    } else {  // LOCK, PANEL: when the needle is on the mark. It goes at its own pace, and after each one it takes a breath
      if (rest > 0) rest -= dt;
      else needle += dt * (way == PANEL ? 2.0f : 1.25f + .12f * pins);
      if (k.go && t > .3f && rest <= 0) {
        if (fabsf(needleAt() - mark()) < width()) {
          pins++, rest = .8f, needle = -PI * .5f;
          snd.play(SX_CLICK, .5f, 0, 1.5f + pins * .08f);
        } else {
          pins = std::max(0, pins - 1), rest = 1.1f, needle = -PI * .5f;
          noise(.12f), snd.play(SX_CLANK, .35f, 0, 1.6f);
          if (way == PANEL && alarmT > 0) alarmT = std::max(1.f, alarmT - 3);
        }
      }
      prog = (float)pins / pinsAll;
      if (way == PANEL) {
        alarming(dt);
        if (alarmT < 0) return void(phase = INSIDE);
      }
    }
    if (prog >= 1) finishTask();
  }
  float needleAt() const { return .5f + .5f * sinf(needle); }
  float mark() const { return .18f + .64f * ((mix((uint32_t)at * 77u + (uint32_t)way, (uint32_t)pins + 3u * (uint32_t)night()) & 255) / 255.f); }
  float width() const { return way == PANEL ? .085f : .075f; }
  static int ways(const Place &p) { return p.kind == UNIT || p.kind == WAGON ? 2 : 3; }
  static int wayOf(const Place &p, int k) { return ways(p) == 2 ? k ? LOCK : DOOR : k; }
  void begin(int w) {
    const Place &p = all[(size_t)at];
    const Done *d = doneAt(p.door);
    if (police.witness(hero.p) > 0 && !dark()) return think("Not while somebody is looking.");
    way = w, phase = TASK, t = prog = force = needle = rest = stick = 0, pins = 0;
    needle = -PI * .5f;
    pinsAll = w == PANEL ? 3 : std::min(8, 4 + (d ? d->times : 0));
    snd.play(SX_CLICK, .4f, 0, .9f);
  }
  void finishTask() {
    if (way == PANEL) {
      alarm = false, alarmT = -1, phase = INSIDE;
      snd.play(SX_CHIME, .3f, 0, 1.5f);
      return think("The box thinks it over, and goes to sleep.");
    }
    if (way == DOOR) noise(.3f), noiseAt(SX_DOOR, spotAt() + vec3{0, 1, 0}, 1, .7f);
    else snd.play(way == WINDOW ? SX_STEP_WOOD : SX_DOOR, .4f, 0, 1.2f);
    goIn();
  }

  // ---- in ----
  void goIn() {
    Place &p = all[(size_t)at];
    const Signs s = signs(p);
    phase = INSIDE, inT = 0, took = 0, worth = 0, siege = 0, late = false, ringT = -1, ringing = 0, stepT = 0, torch = true;
    alarm = s.alarm && way != WINDOW, alarmT = alarm ? 28 : -1, beepT = 0;
    friends_ = false, dogIn = s.dog, dog.on = false;
    karma.add(-5, "Broke in"), nights++;
    const bool through = p.kind != HOUSE || way == WINDOW;
    if (p.kind == HOUSE) open_ = p.home, raze(leafs), leafOf = -1;
    fill(p);
    if (!through) return think("The house smells of paint and nobody. X walks without a sound.");
    places.dip([this] {
      if (phase != INSIDE || at < 0) return;
      const Place &q = all[(size_t)at];
      if (q.kind == HOUSE) {
        const Kit::Home &h = Kit::homes()[(size_t)q.home];
        const vec3 a = h.at(h.N - .9f, Kit::HF + .05f, (h.h1 + (h.floors > 1 ? h.h0 + Kit::Home::SW : h.h0)) * .5f);
        player.toFoot(a, wrapPi(q.in + PI));
      } else {
        stand(q.kind - SHOP == 0 ? Den::SHOP : q.kind == DEPOT ? Den::DEPOT : q.kind == UNIT ? Den::UNIT : Den::WAGON, {q.door.x, q.floor, q.door.z}, q.in);
        for (auto &i : item) i.p = world(i.p), i.yaw += roomYaw;
        player.toFoot(world({.9f, .02f, 0}), q.in);
        if (dogIn) dog.put(world(den[room].basket + vec3{0, .3f, 0}), wrapPi(q.in + PI)), dog.stay(true), dog.sit = 1, dogT = 0;
      }
      mcam.yaw = cam.yaw = hero.yaw, mcam.pitch = .06f;
      think(dogIn ? "There is somebody in here after all. He has four legs and is asleep." : "In. X walks without a sound, T is the flashlight.");
    });
  }
  // What lies about: by the place, and by how often he has been there.
  void fill(const Place &p) {
    item.clear();
    const Done *d = doneAt(p.door);
    Rng r(mix(p.seed, 51u + (d ? (uint32_t)d->times : 0u)));
    std::vector<int> of;
    const auto has = [&](const char *w) { return p.name.find(w) != std::string::npos; };
    const int bit = p.kind == SHOP && !(has("PHONE") || has("ELECTRONICS") || has("COMPUTERS") || has("GAMES")) ? 32 : 1 << p.kind;
    for (size_t i = 0; i < goods().size(); i++)
      if (goods()[i].where & bit) of.push_back((int)i);
    std::vector<std::pair<vec3, float>> spot;
    if (p.kind == HOUSE)
      homeSpots(Kit::homes()[(size_t)p.home], spot);
    else {
      Den &k = den[p.kind == SHOP ? Den::SHOP : p.kind == DEPOT ? Den::DEPOT : p.kind == UNIT ? Den::UNIT : Den::WAGON];
      if (k.box.empty()) k.build(p.kind == SHOP ? Den::SHOP : p.kind == DEPOT ? Den::DEPOT : p.kind == UNIT ? Den::UNIT : Den::WAGON), k.gpu.upload(k.m), k.m.clear();
      for (auto &s : k.spot) spot.push_back({s.p, s.yaw});
    }
    for (size_t i = spot.size(); i > 1; i--) std::swap(spot[i - 1], spot[(size_t)r.i((int)i)]);
    for (size_t i = of.size(); i > 1; i--) std::swap(of[i - 1], of[(size_t)r.i((int)i)]);
    const size_t n = std::min(std::min(spot.size(), of.size()), (size_t)(5 + r.i(3)));
    for (size_t i = 0; i < n; i++) item.push_back({spot[i].first, spot[i].second, of[i]});
  }
  // On the furniture of homeRoom() in kit_homes.inc, where it leaves room.
  static void homeSpots(const Kit::Home &h, std::vector<std::pair<vec3, float>> &o) {
    const int id = (int)(&h - Kit::homes().data());
    for (auto &r : h.room) {
      const float w = r.x1 - r.x0, d = r.z1 - r.z0 - .05f, y = Kit::Home::fy(r.fl);
      const auto put = [&](float u, float up, float v) { o.push_back({h.at(r.x0 + u, y + up, r.right() ? r.z0 + .05f + v : r.z1 - .05f - v), h.yaw() + (r.right() ? -PI / 2 : PI / 2)}); };
      const bool up = Kit::homeVacant(id) == 2 && (r.kind == Kit::HR_LIVING || r.kind == Kit::HR_DINING);
      if (up) put(1.3f, .79f, d - .75f);
      else if (r.kind == Kit::HR_LIVING) put(.58f, .5f, .22f), d > 2.9f ? put(.35f + std::min(2.1f, w - 1.2f) * .5f, .4f, d * .5f) : void();
      else if (r.kind == Kit::HR_KITCHEN) put(.36f, .92f, d - .32f);
      else if (r.kind == Kit::HR_STUDY) put(w * .5f + .42f, .74f, d - .3f);
      else if (r.kind == Kit::HR_BED && w > 3) put(w * .5f, .02f, .85f);
    }
  }
  const Item *facing() const {
    const vec3 e = hero.p + vec3{0, 1.5f, 0};
    const Item *o = nullptr;
    float best = .72f;
    for (auto &i : item) {
      if (i.taken || len(flat(i.p - hero.p)) > 1.9f || fabsf(i.p.y - hero.p.y) > 2.2f) continue;
      const float k = dot(norm(i.p + vec3{0, .12f, 0} - e), hero.look);
      if (k > best && W.clear(e, i.p + vec3{0, .25f, 0})) best = k, o = &i;
    }
    return o;
  }
  void alarming(float dt) {
    if (alarmT > 0 && (alarmT -= dt) <= 0) {
      alarmT = -1, ringing = 45, ringT = 0;
      if (!called) called = true, police.calls.push_back({9, 1.7f, 1, spotAt()});
      gDash.say("THE ALARM", "Everybody between here and the river is awake.", 0xff5a4a, 3);
    }
    if (alarmT > 0 && (beepT -= dt) < 0) beepT = alarmT > 10 ? 1 : .45f, snd.play(SX_PAGER, .16f, 0, 1.5f);
    if (ringing > 0) {
      ringing -= dt;
      if ((ringT -= dt) < 0) ringT = .28f, noiseAt(SX_BELL, spotAt() + vec3{0, 2.8f, 0}, .9f, 1.25f);
    }
  }
  bool insideHouse(vec3 *q = nullptr) const {
    if (at < 0 || all[(size_t)at].kind != HOUSE) return false;
    vec3 l;
    const bool in = Kit::homes()[(size_t)all[(size_t)at].home].inside(hero.p, l);
    if (q) *q = l;
    return in && l.x > .1f;
  }
  void inside(float dt) {
    Place &p = all[(size_t)at];
    if (places.dipT >= 0 && inT < .1f && room < 0 && (p.kind != HOUSE || way == WINDOW)) return;  // it is still going dark
    if (hero.dead || hero.busted) {
      item.clear();
      if (len(flat(hero.p - p.door)) > 40) over(false);
      return;
    }
    inT += dt;
    vec3 l;
    const bool house = p.kind == HOUSE, in = house ? insideHouse(&l) : holds(hero.p);
    if (!in) {
      if (house ? len(flat(hero.p - p.door)) > 9 || inT > 60 : true) return over(true);
      return alarming(dt);  // on the step still, or again
    }
    hearing(dt), alarming(dt);
    // his feet
    const float sp = len(flat(hero.v));
    if (sp > 1.8f) {
      heard += dt * .012f * (sp - 1.4f) * (1 - .75f * hush);
      if (dogIn && dog.on && !friends_) dogT += dt * (sp > 4.5f ? .5f : .16f);
    }
    if (house && torch) heard += dt * .003f;  // a light that walks about in an empty house
    if (dog.on) {
      dog.eyes = dogT > 1, dog.look = hero.p + vec3{0, 1.5f, 0};
      const float d = len(flat(dog.p - hero.p));
      if (friends_) d > 1.6f ? dog.go(hero.p, 2.4f) : dog.stay(true), dog.happyTo = 1;
      else if (dogT > 1) {
        d > 2.2f ? dog.go(hero.p, 2) : dog.stay(false);
        if ((stepT -= dt) < 0) stepT = 1.7f, dog.bark(.9f), noise(.075f);
      }
      dog.step(dt);
    }
    if (const float till = signs(p).keen ? 110.f : 165.f; inT > till && !late) {
      late = true, lateT = 22;
      noiseAt(SX_DOOR, off(p.door, p.in, -12, 1, 3), 1, .8f);
      gDash.hint(p.kind == WAGON ? "Boots on gravel. Somebody walks along the train. Time to go." : "A car stops outside. A door. Time to go.", 5);
    }
    if (late && lateT > 0 && (lateT -= dt) <= 0 && !called) call("\"Hello? Who is in there?\" And then a telephone");
    besieged(dt, p);
    if (hero.busted || places.dipT >= 0) return;
    // what E does here
    if (gKeys.retry) gKeys.retry = false, torch = !torch, snd.play(SX_CLICK, .4f, 0, 1.2f);
    if (const Item *i = facing()) {
      const Good &g = goods()[(size_t)i->good];
      const int have = gear.room() - gear.load();
      const std::string size = g.places == 1 ? "one place" : fmt("%d places", g.places);
      if (g.places > have) {
        if (gKeys.act) gKeys.act = false, snd.play(SX_CLICK, .4f, 0, .6f);
        return gDash.own(fmt("Your %s for %s: it takes %s", gear.on(Gear::PACK) ? "backpack has no room" : "pockets have no room", g.name, size.c_str()));
      }
      gDash.own(fmt("E: take %s, %s of %d, new about $%ld", g.name, size.c_str(), have, g.worth));
      if (gKeys.act) {
        gKeys.act = false;
        if (!took) bare(p);
        item[(size_t)(i - item.data())].taken = true, bag.push_back(i->good), took++, worth += g.worth;
        weigh(), snd.play(SX_CATCH, .3f, 0, .8f);
      }
      return;
    }
    if (dog.on && len(flat(dog.p - hero.p)) < 1.5f && !friends_) {
      gDash.own(dogT > 1 ? "E: hold out a hand" : "E: scratch him behind the ear");
      if (gKeys.act) gKeys.act = false, friends_ = true, snd.play(SX_CATCH, .3f), think("He only wanted company. He comes along now.");
      return;
    }
    if (house) {
      if (l.x > Kit::homes()[(size_t)p.home].N - 1.0f && !(Kit::homes()[(size_t)p.home].floors > 1 && l.y > 2.4f)) {
        gDash.own("E: out by the back window");
        if (gKeys.act) {
          gKeys.act = false;
          const Kit::Home &h = Kit::homes()[(size_t)p.home];
          const vec3 o = h.at(h.N + Kit::HW + 1.4f, 1, clampf(l.z, -h.L + .5f, h.R - .5f));
          places.dip([this, o] { player.toFoot(Player::freeNear(o, o.y + .6f), hero.yaw), over(true); });
        }
      }
      return;
    }
    const Den &d = den[room];
    const vec3 q = local(hero.p);
    if (alarmT > 0 && len(vec2{q.x - d.panel.x, q.z - d.panel.z}) < 1.25f && fabsf(wrapPi(atan2f(hero.look.z, hero.look.x) - wrapPi(roomYaw + PI))) < 1.0f && fabsf(q.z - d.panel.z) < fabsf(q.z) + .2f) {
      gDash.own(fmt("E: talk the alarm out of it, %d seconds", (int)alarmT));
      if (gKeys.act) gKeys.act = false, begin(PANEL);
      return;
    }
    const bool front = q.x < 1.5f && fabsf(q.z) < .9f, rear = d.hasBack && p.hasBack && len(vec2{q.x - d.back.x, q.z - d.back.z}) < 1.2f;
    if (!front && !rear) return;
    gDash.own(rear ? "E: out by the back door" : "E: out again");
    if (!gKeys.act) return;
    gKeys.act = false;
    snd.play(SX_DOOR, .3f, 0, 1.2f);
    const vec3 o = rear ? p.back : off(p.door, p.in, -1.3f, 0, 0);
    const float yaw = wrapPi(p.in + (rear ? 0 : PI));
    places.dip([this, o, yaw] {
      strike();
      player.toFoot(Player::freeNear({o.x, gTown.lift(o.x, o.z) + .4f, o.z}, gTown.lift(o.x, o.z) + 1.4f), yaw);
      mcam.yaw = cam.yaw = yaw;
      over(true);
    });
  }
  // They know the house, not the room: while he is in there nobody forgets him. They wait before the door, ask, and then come in.
  // By the clock alone: into a deep yard no car of theirs finds its way, and he could sit there for ever.
  void besieged(float dt, const Place &p) {
    if (hero.heat <= 0) return void(siege = 0);
    police.last = p.door, police.evade = 0, police.unseen = std::max(police.unseen, 1.3f);
    const float was = siege;
    siege += dt;
    const auto now = [&](float x) { return was < x && siege >= x; };
    if (now(18)) gDash.talk("OFFICER", "Forest City Police. We know you are in there. Come out, please.");
    if (now(29)) gDash.talk("OFFICER", "We have all night, and a thermos. You have neither.");
    if (now(39)) gDash.talk("OFFICER", "All right. We are coming in.");
    if (now(45)) police.bust();
  }
  void bare(const Place &p) {  // with the first thing he takes, not when he leaves: a save made inside must know
    Done *d = const_cast<Done *>(doneAt(p.door));
    if (!d) done.push_back({{p.door.x, p.door.z}}), d = &done.back();
    d->day = gEnv.day + DAYS + (int)(p.seed % 10), d->times = std::min(9, d->times + 1);
  }
  void weigh() {
    gear.loot = 0;
    for (int g : bag) gear.loot += goods()[(size_t)g].places;
  }
  // Out again. told: he walked out himself.
  void over(bool told_) {
    if (at < 0) return void(phase = IDLE);
    const Place p = all[(size_t)at];
    if (took) {
      karma.add(-(float)std::min(7, 2 + took), "Took what is not yours");
      if (told_ && !bag.empty()) gDash.say(hero.heat > 0 || called ? "OUT, AND NOT ALONE" : "OUT AGAIN", fmt("%s, about $%s in a shop. A pawnbroker will see it differently.", took == 1 ? "One thing" : fmt("%d things", took).c_str(), commas(worth).c_str()), 0xd8a83a, 5);
    } else if (told_)
      gDash.say("EMPTY-HANDED", "You were in, you had a look, you left it all there. Strange, but tidy.", 0xe8e4da, 4);
    if (hero.heat > 0) police.last = hero.p;
    strike();
    phase = IDLE, at = -1, item.clear(), dog.on = false, alarmT = -1, ringing = 0;
  }
  void drop() {  // another game, another world: nothing stays behind
    strike(), raze(leafs), leafOf = -1;
    phase = IDLE, at = -1, open_ = -1, item.clear(), dog = Stray(), alarmT = -1, ringing = 0, heard = flash = 0, called = false, told = 0, stir.fx = 0, sayT = 0, hand = Hands(), guard.on = guard.in = false;
  }
  vec3 outside() const {  // where he stands for everybody else, also for a save or a world with others
    if (room >= 0 && guard.in) return off(watch[(size_t)guard.place].door, watch[(size_t)guard.place].in, -1.3f, .3f, 0);
    return room >= 0 && at >= 0 ? off(all[(size_t)at].door, all[(size_t)at].in, -1.3f, .3f, 0) : hero.p;
  }

  // ---- at a door ----
  bool shutHouse(int i) const {  // locked for the night
    return alone() && Kit::homeVacant(i) && dark() && open_ != i && !estate.owns(i) && missions.cur < 0;
  }
  const Place *placeAt(vec3 p, float r, int *id = nullptr) const {
    for (size_t i = 0; i < all.size(); i++)
      if (all[i].ready && !all[i].gone && len(flat(all[i].door - p)) < r && fabsf(p.y - all[i].door.y) < 2.6f) {
        if (id) *id = (int)i;
        return &all[i];
      }
    return nullptr;
  }
  bool shopShut(const Place &p) const {  // by its own hours, or those of its kind
    for (auto &d : shopping.door)
      if (len(flat(d.p - p.door)) < 1.4f) return d.week ? d.week->till(gEnv.day, (int)(gEnv.hour * 60)) < 0 : dark();
    return dark();
  }
  bool prowl(vec3 door) const { return alone() && dark() && shopping.signT > 0 && missions.cur < 0 && len(flat(hero.p - door)) < 1; }  // shopping.h: he has read the hours and stands close enough for knocking() too, now the door itself
  void step(float dt) {
    sayT = std::max(0.f, sayT - dt);
    if (!gTown.on) return;
    if (hero.busted && !bag.empty()) bag.clear(), gear.loot = 0, gDash.hint("They kept what was in your bag. It goes back to its shelves.", 5);
    stirring(dt);
    static int n = 0;
    if (++n % 30 == 0)
      for (auto &p : all)
        if (!p.ready && len(p.hint - vec2{hero.p.x, hero.p.z}) < 420) {
          seat(p);
          break;
        }
    if (n % 30 == 0) keepDoors(), keepBodies();
    if (phase == INSIDE) return inside(dt);
    if (ringing > 0) alarming(dt);
    if (open_ >= 0 && len(Kit::homes()[(size_t)open_].door - vec2{hero.p.x, hero.p.z}) > 60) open_ = -1;
    guarding(dt);
    if (phase != IDLE || hero.mode != PM_FOOT || hero.dead || hero.busted || places.busy() || guard.on) return;
    heard = std::max(0.f, heard - dt * .02f);
    if (heard < .1f) called = false, told = 0;
    if (gTown.on && pawnStep()) return;
    if (missions.cur >= 0 || len(hero.v) > 5 || Keys::spoken(Keys::RANKS) || gDash.owned()) return;
    listen(hero.p);
    int id = -1;
    const Place *p = placeAt(hero.p, 2.0f, &id);
    const Knock *k = knocking();
    if (p && p->kind == HOUSE && leafOf != p->home) p = nullptr;
    if (k && k->home >= 0 && !(p && p->kind == HOUSE)) k = nullptr;  // a house for sale, open to anybody
    if (k && k->where == S_ && !p) {
      bool open = false;
      for (auto &d : shopping.door)
        if (len(flat(d.p - k->p)) < 1.4f) open = d.week ? d.week->till(gEnv.day, (int)(gEnv.hour * 60)) >= 0 : !dark();
      if (open) k = nullptr;
    }
    if (p && p->kind == SHOP && !shopShut(*p)) return;
    if (!p && !k) return;
    if (sayT > 0) gDash.hint(saying, .2f);
    else if (gDash.tipT <= 0 || gDash.tip == TRY) gDash.hint(TRY, .2f);
    if (!gKeys.act.hit) return;
    gKeys.act = false;
    if (!p) return refuse(*k);
    if (gEnv.live) return speak("Not with others about. This is a thing one does alone.");
    if (hero.heat > 0) return speak("Not with the police behind you.");
    if (const Done *d = doneAt(p->door); d && gEnv.day < d->day) return speak(d->times > 1 ? "Bare, and the lock is better than the last one. They learn." : "They have a new lock, and nothing left worth one.");
    if (!dark() && police.witness(hero.p) > 0) return speak("Not while somebody is looking.");
    if (!dark() && p->kind != WAGON) return speak(p->kind == UNIT ? "By day people come and go here. At night nobody does." : "Nobody home, I think. But everybody can see me think it.");
    at = id, phase = CHOOSE, pick = 0, t = 0, heard = std::min(heard, .2f), called = false, told = 0;
    snd.play(SX_CLICK, .35f, 0, .55f);
  }
  static constexpr const char *TRY = "E: try the door";
  std::vector<std::pair<int, std::vector<int>>> body;  // of units and freight cars, which no tile has
  void keepBodies() {
    if (room >= 0) return;
    for (size_t i = 0; i < all.size(); i++) {
      const Place &p = all[i];
      if (!p.ready || p.gone || (p.kind != UNIT && p.kind != WAGON)) continue;
      const float d = len(flat(p.door - hero.p));
      const auto q = std::find_if(body.begin(), body.end(), [&](const auto &b) { return b.first == (int)i; });
      if (d > 260 && q != body.end()) raze(q->second), body.erase(q);
      if (d > 200 || q != body.end()) continue;
      std::vector<int> v;
      if (p.kind == UNIT) v.push_back(raise(p.row, p.in, {.06f, -1, -ROW}, {DEEP, 2.86f, ROW}, SF_METAL));
      else v.push_back(raise({p.door.x, p.floor, p.door.z}, p.in, {0, -1.6f, -8.5f}, {2.96f, 3.06f, 8.5f}, SF_METAL));
      body.push_back({(int)i, v});
    }
  }
  void speak(const char *s) { saying = s, sayT = 4, snd.play(SX_CLICK, .35f, 0, .55f); }
  void keepDoors() {  // the leaf in the front door of the house near him
    int want = -1;
    for (auto &p : all)
      if (p.kind == HOUSE && p.ready && len(flat(p.door - hero.p)) < 70 && shutHouse(p.home)) want = p.home;
    if (want == leafOf) return;
    if (want >= 0 && leafOf < 0) {
      vec3 q;
      if (Kit::homes()[(size_t)want].inside(hero.p, q)) return;  // he is having a look round: it is not locked behind him
    }
    raze(leafs), leafOf = want;
    if (want < 0) return;
    const Kit::Home &h = Kit::homes()[(size_t)want];
    leafs.push_back(raise({h.door.x, h.up + CURB, h.door.y}, h.yaw(), {0, 0, -.55f}, {.3f, 2.55f, .55f}, SF_WOOD));
  }

  // ---- the save ----
  void save(std::string &loot, std::vector<std::string> &bare) const {
    loot.clear(), bare.clear();
    for (int g : bag) loot += (loot.empty() ? "" : " ") + std::to_string(g);
    for (auto &d : done)
      if (d.day > gEnv.day - 200 || d.times > 1) bare.push_back(fmt("%.0f %.0f %d %d", d.p.x, d.p.y, d.day, d.times));
  }
  void restore(const std::string &loot, const std::vector<std::string> &bare) {
    bag.clear(), done.clear();
    int g = 0, n = 0;
    for (const char *q = loot.c_str(); sscanf(q, "%d%n", &g, &n) == 1 && bag.size() < 10; q += n)
      if (g >= 0 && g < (int)goods().size()) bag.push_back(g);
    for (auto &s : bare) {
      Done d;
      if (sscanf(s.c_str(), "%f %f %d %d", &d.p.x, &d.p.y, &d.day, &d.times) == 4 && done.size() < 60) d.times = std::max(1, std::min(9, d.times)), done.push_back(d);
    }
    weigh();
  }
  long sum() const {
    long o = nights * 31L + guard.day;
    for (int g : bag) o = o * 37 + g + 1;
    return o + (long)done.size() * 7;
  }
#include "burgle_pawn.inc"
#include "burgle_guard.inc"
#include "burgle_draw.inc"
};
static Burgle burgle;
static bool denAt(vec3 p) { return burgle.holds(p); }
static bool houseShut(int i) { return burgle.leafOf == i || burgle.open_ == i; }
static bool prowls(vec3 door) { return burgle.prowl(door); }
