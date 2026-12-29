// ---- bullet holes ------------------------------------------------------------
// The newest N shots that struck something hard. A solid is only the rough shape of a wall and says nothing of glass, so the triangles that are drawn are asked:
// a worker makes them once more for the tile or the kind of car that was hit, and the hole appears when they are there, usually before the smoke is gone.
// Like tyre marks they carry their time, so a replay of the past shows those of its moment.
struct BulletHole {
  vec3 p, n;            // on the drawn surface, and the way out of it; on a car in body axes, undamaged
  vec3 tri[3];          // cars: the triangle it lies in, which bends with the body
  float b1 = 0, b2 = 0;
  float t = 0, gone = 1e9f;  // struck, and no longer there: repaired, or its post knocked over
  float size = 1, turn = 0;
  float deep = 0, edge[4] = {};  // M_FACADE paints its panes behind the wall: how far, and from the hole to the frame left, right, below, above
  vec3 post;            // foot of the prop it is in
  uint32_t gen = 0;     // of the car
  int16_t kind = 0, host = -1, pane = -1;  // host: the VehPart it moves with; pane: the glass it is in
  int house = -1, tile = -1;
  uint8_t look = 0, seed = 0;
  bool car = false, prop = false, wait = false;  // wait: its house was struck, and nobody has looked yet whether this piece of wall still stands
};
struct Holes {
  enum { STONE, BRICK, METAL, WOOD, GLASS, SHEET, LOOKS };  // SHEET: painted, of a car
  static const int N = 400, VARS = 3;
  static constexpr float SEEN = 45, CRACK = .16f;  // CRACK: how far the cracks in glass reach
  std::vector<BulletHole> all;
  long made = 0;
  Rng r{77};
  GpuMesh art[LOOKS][VARS];

  // ---- what is drawn, for rays ----
  struct Skin {
    struct Piece {
      Cooked c;
      int host = -1, pane = -1;
    };
    std::vector<Piece> piece;
    std::atomic<bool> ready{false};
    long used = 0;
  };
  typedef std::shared_ptr<Skin> SkinP;
  std::map<int, SkinP> tiles, bodies, props;
  long clock = 0;
  static void keep(std::map<int, SkinP> &m, size_t most) {  // the one that was longest of no use goes
    while (m.size() > most) {
      auto old = m.end();
      for (auto i = m.begin(); i != m.end(); ++i)
        if (i->second->ready && (old == m.end() || i->second->used < old->second->used)) old = i;
      if (old == m.end()) return;
      m.erase(old);
    }
  }
  SkinP tileSkin(int id) {
    SkinP &s = tiles[id];
    if (!s) {
      s = std::make_shared<Skin>();
      const Tile *t = W.tile[id].get();
      W.errand([s = s, t] {
        Kit k;
        World::buildNear(*t, k);
        s->piece.resize(3);
        s->piece[0].c = cook(k.mesh, 16, false), s->piece[1].c = cook(k.glass, 16, false), s->piece[2].c = cook(k.walls, 16, false);
        s->ready = true;
      });
    }
    s->used = ++clock;
    const SkinP o = s;
    keep(tiles, 4);
    return o;
  }
  SkinP bodySkin(int kind) {
    SkinP &s = bodies[kind];
    if (!s) {
      s = std::make_shared<Skin>();
      W.errand([s = s, kind] {
        CarModel m;
        CarBuild b(kind, 0, CarBuild::defOf(kind), m);
        b.spare = true;
        b.build();
        if (gTown.on) m.fit(gFit[kind]);
        if (kind == VK_WORK) m.move(WORK_FWD);
        const bool lift = cutOf(kind) == VK_COMPACT || cutOf(kind) == VK_SUV || (modern(cutOf(kind)) && cutOf(kind) != VK_SALOON && kind != VK_PICKUP);  // its rear window is in the lid
        const auto put = [&](const Mesh &a, int host, int pane) {
          if (a.i.empty()) return;
          s->piece.emplace_back();
          s->piece.back().c = cook(a, 0, false), s->piece.back().host = host, s->piece.back().pane = pane;
        };
        put(m.body, -1, -1);
        for (int i = 0; i < VP_N; i++)
          if (i < VP_WHEEL_FL || i > VP_WHEEL_RR) put(m.part[i], i, -1);
        for (int i = 0; i < 4; i++) {
          put(m.pane[VP_GLASS_F + i], i == 1 && (lift || kind == VK_VAN) ? VP_TRUNK : -1, VP_GLASS_F + i);
          put(m.dpane[i], VP_DOOR_FL + i, i & 1 ? VP_GLASS_RT : VP_GLASS_L);
        }
        s->ready = true;
      });
    }
    s->used = ++clock;
    const SkinP o = s;
    keep(bodies, 6);
    return o;
  }
  SkinP propSkin(int kind) {
    SkinP &s = props[kind];
    if (!s) {
      s = std::make_shared<Skin>();
      s->piece.resize(2);
      s->piece[0].c = cook(W.proto[kind].mesh, 4, false), s->piece[1].c = cook(W.proto[kind].glass, 4, false);
      s->ready = true;
    }
    s->used = ++clock;
    const SkinP o = s;
    keep(props, 12);
    return o;
  }
  struct Touch {
    float t = 1e9f, b1 = 0, b2 = 0;
    vec3 n;
    const Skin::Piece *piece = nullptr;
    uint32_t i = 0;  // its first corner in piece->c.i
    const GVtx &at(int k) const { return piece->c.v[piece->c.i[i + k]]; }
    int mat() const { return at(0).m[0]; }
    vec2 uv() const { return at(0).uv * (1 - b1 - b2) + at(1).uv * b1 + at(2).uv * b2; }
  };
  static vec3 normal(const GVtx &g) {
    const auto s = [&](int k) { return (float)((int)(g.n >> k << 22) >> 22) / 511.f; };
    return {s(0), s(10), s(20)};
  }
  // The nearest triangle between a and b metres along the ray that shows its face. out: parts and panes a car has lost.
  static Touch cast(const Skin &s, vec3 o, vec3 d, float a, float b, uint32_t out = 0) {
    Touch w;
    w.t = b;
    const float O[] = {o.x, o.y, o.z}, D[] = {d.x, d.y, d.z};
    for (auto &q : s.piece) {
      if ((q.host >= 0 && out >> q.host & 1) || (q.pane >= 0 && out >> q.pane & 1)) continue;
      for (auto &c : q.c.ch) {
        const float C[] = {c.c.x, c.c.y, c.c.z}, H[] = {c.h.x, c.h.y, c.h.z};
        float t0 = a, t1 = w.t;
        for (int k = 0; k < 3 && t0 <= t1; k++) {
          if (fabsf(D[k]) < 1e-6f) {
            if (fabsf(O[k] - C[k]) > H[k] + .001f) t1 = -1e9f;
            continue;
          }
          const float x = (C[k] - O[k]) / D[k], y = (H[k] + .001f) / fabsf(D[k]);
          t0 = std::max(t0, x - y), t1 = std::min(t1, x + y);
        }
        if (t0 > t1) continue;
        for (uint32_t i = c.first[0], e = i + c.n[0]; i < e; i += 3) {
          const GVtx &A = q.c.v[q.c.i[i]];
          const vec3 e1 = q.c.v[q.c.i[i + 1]].p - A.p, e2 = q.c.v[q.c.i[i + 2]].p - A.p, h = cross(d, e2);
          const float det = dot(e1, h);
          if (fabsf(det) < 1e-12f) continue;
          const vec3 k = o - A.p;
          const float u = dot(k, h) / det;
          if (u < 0 || u > 1) continue;
          const vec3 g = cross(k, e1);
          const float v = dot(d, g) / det, t = dot(e2, g) / det;
          if (v < 0 || u + v > 1 || t < a || t >= w.t) continue;
          if (A.m[0] == M_LEAF || (A.m[0] != M_PANE && dot(normal(A), d) > 0)) continue;
          w.t = t, w.b1 = u, w.b2 = v, w.piece = &q, w.i = i;
          w.n = norm(cross(e1, e2));
          if (dot(w.n, d) > 0) w.n = w.n * -1.f;
        }
      }
    }
    return w;
  }

  // ---- what a surface does when it is struck: a look, or -1 for nothing that stays ----
  static int lookOf(const Touch &w, int surf) {
    const GVtx &g = w.at(0);
    const bool red = g.c[0] > g.c[1] * 1.35f && g.c[0] > g.c[2] * 1.35f;  // grey and yellow brick is no red one inside
    switch (g.m[0]) {
      case M_BRICK:
        return red ? BRICK : STONE;
      case M_FACADE:
        switch ((int)(g.m[3] / 255.f * 8 + .5f)) {
          case 0: case 2: case 6: case 7: return red ? BRICK : STONE;
          default: return STONE;
        }
      case M_STONE: case M_ASPHALT: case M_SIDEWALK: case M_PAVER: case M_ROCK:
        return STONE;
      case M_WINDOW: case M_SHOPWIN: case M_CURTAIN: case M_PANE:
        return GLASS;
      case M_METAL: case M_CORRUGATE:
        return METAL;
      case M_WOOD: case M_PLY:
        return WOOD;
      case M_PLAIN:
        return surf == SF_METAL ? METAL : surf == SF_WOOD ? WOOD : surf == SF_BRICK || surf == SF_CONCRETE ? STONE : g.m[1] < 150 ? METAL : STONE;
      default:
        return -1;
    }
  }
  // The opening of a window that the shader paints into a wall: M_FACADE of renderer.h, the same numbers. True when the bullet went in there; edge as in BulletHole.
  static bool window(const Touch &w, vec3 d, float &deep, float *edge, vec3 &shift) {
    static const float WR[8][4] = {{.62f, .90f, 2.75f, .15f}, {.74f, .85f, 2.85f, .24f}, {1.34f, .95f, 2.45f, .07f}, {.72f, .72f, 2.92f, .34f}, {1.34f, .62f, 3.04f, .50f}, {1.46f, .98f, 3.18f, .06f}, {1.30f, .72f, 3.02f, .20f}, {.70f, .90f, 2.80f, .20f}};
    const float *k = WR[std::min(7, (int)(w.at(0).m[3] / 255.f * 8 + .5f))];
    const vec2 uv = w.uv();
    const float x = uv.x - floorf(uv.x / 3.2f) * 3.2f - 1.6f, y = uv.y - floorf(uv.y / 3.4f) * 3.4f;
    if (fabsf(x) > k[0] || y < k[1] || y > k[2]) return false;
    const vec3 R3 = norm(cross(vec3{0, 1, 0}, w.n));
    const float in = std::max(.05f, -dot(d, w.n)) / k[3], gx = x + dot(d, R3) / in, gy = y + d.y / in;
    deep = k[3];
    shift = R3 * (gx - x) + vec3{0, gy - y, 0};
    edge[0] = gx + k[0], edge[1] = k[0] - gx, edge[2] = gy - k[1], edge[3] = k[2] - gy;
    return true;
  }
  // How large it may be here, as a share of reach: all round it there has to be the same surface, or it would stick out over an edge.
  static float room(const Skin &s, vec3 p, vec3 n, int look, int surf, float reach, float slack, uint32_t out) {
    const vec3 a = norm(cross(n, fabsf(n.y) < .9f ? vec3{0, 1, 0} : vec3{1, 0, 0})), b = cross(n, a);
    for (float k : {1.f, .6f, .35f}) {
      bool ok = true;
      for (int i = 0; i < 8 && ok; i++) {
        const float w = TAU * i / 8;
        const Touch q = cast(s, p + (a * cosf(w) + b * sinf(w)) * (reach * k) + n * .06f, n * -1.f, 0, .12f, out);
        if (!(ok = q.piece && fabsf(q.t - .06f) < slack)) break;
        const int l = lookOf(q, surf);
        ok = (l == GLASS) == (look == GLASS) && (l >= 0 || q.mat() == M_CARPAINT || q.mat() == M_SIGN);
      }
      if (ok) return k;
    }
    return 0;
  }

  // ---- shots ----
  struct Shot {
    vec3 o, d;  // on a car in its body axes
    float t, when, age = 0;
    int tile = -1, surf = 0, house = -1, kind = -1;
    uint32_t gen = 0;
    bool prop = false;
    Prop q;
  };
  std::vector<Shot> todo;
  void add(const Shot &s) {
    if (todo.size() >= 64) todo.erase(todo.begin());
    todo.push_back(s);
  }
  static int tileOf(int sol, vec3 at) {
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE && (sol >= 0 ? sol >= t->sol0 && sol < t->sol0 + t->nsol : t->dist(at) <= 0)) return t->id;
    return -1;
  }
  void wall(vec3 o, vec3 d, float t, int sol) {  // t: where the solid sol, or the land for -1, stopped it
    if (fx.past) return;
    Shot s;
    s.o = o, s.d = d, s.t = t, s.when = gTime;
    if (sol >= 0) {
      const Solid &q = W.sol[sol];
      s.surf = q.surf, s.house = q.house;
      if (q.prop >= 0) {
        s.q = W.props[q.prop], s.prop = s.q.kind != PR_LEDGE;
        if (s.q.broken) return;
      }
    }
    if (!s.prop && (s.tile = tileOf(sol, o + d * t)) < 0) return;
    add(s);
  }
  void body(const Vehicle &c, vec3 o, vec3 d, float t) {
    if (fx.past || !holds(c)) return;
    Shot s;
    s.o = c.local(o), s.d = qrot(qconj(c.q), d), s.t = t, s.when = gTime, s.kind = c.kind, s.gen = c.gen;
    add(s);
  }
  static bool holds(const Vehicle &c) { return c.s().cls == VC_CAR && shelled(c.kind) && !armoured(c.kind) && !noCabin(c.kind) && !hauls(c.kind, c.col) && !medic(c.kind, c.col) && !c.wrecked; }
  void put(BulletHole h) {
    if (all.empty()) all.resize(N);
    h.seed = (uint8_t)(made & 255);
    all[made++ % N] = h;
  }
  void landed(const Shot &s, const Skin &k) {
    BulletHole h;
    h.t = s.when, h.turn = r.r(0, TAU);
    vec3 o = s.o, d = s.d;
    float slack = .012f;
    const Vehicle *c = nullptr;
    uint32_t out = 0;
    if (s.kind >= 0) {
      for (auto &q : cars.v)
        if (q.on && q.gen == s.gen && q.kind == s.kind) c = &q;
      if (!c) return;
      out = c->broken;
      const vec3 way = latticeAt(c->s(), c->d, o + d * s.t);
      Touch w = cast(k, o - way, d, std::max(0.f, s.t - .8f), s.t + 1.3f, out);
      if (!w.piece) return;
      o = o - latticeAt(c->s(), c->d, o - way + d * w.t);  // once more with the bend of the place it came to
    } else if (s.prop) {
      const mat4 X = Kit::stand(s.q);
      const vec3 f = xdir(X, {1, 0, 0}), u = xdir(X, {0, 1, 0}), z = xdir(X, {0, 0, 1}), e = o - s.q.p;
      const auto in = [&](vec3 a) { return vec3{dot(a, f) / dot(f, f), dot(a, u) / dot(u, u), dot(a, z) / dot(z, z)}; };
      o = in(e), d = in(d);  // of a stretched tree not of length 1: metres along it stay those of the world
      slack = .02f;
    }
    const float near_ = s.kind >= 0 ? .8f : .7f + s.t * .03f;
    Touch w = cast(k, o, d, std::max(0.f, s.t - near_), s.t + (s.kind >= 0 ? 1.3f : near_), out);
    if (!w.piece || -dot(w.n, norm(d)) < .12f) return;
    if (w.mat() == M_SIGN) {  // printed on the wall, or a board of its own whose shape only the picture knows
      const Touch back = cast(k, o, d, w.t + .0005f, w.t + .05f, out);
      if (back.piece && lookOf(back, s.surf) >= 0) h.look = lookOf(back, s.surf);
      else if (s.prop) h.look = METAL;
      else return;
    } else if (const int l = lookOf(w, s.surf); l >= 0)
      h.look = l;
    else if (s.kind < 0 || w.mat() != M_CARPAINT)
      return;
    if (s.kind >= 0 && h.look != GLASS) h.look = SHEET;
    h.p = o + d * w.t, h.n = w.n;
    float most = h.look == GLASS ? CRACK : h.look == SHEET || h.look == METAL ? .02f : .035f;
    vec3 shift;
    if (w.mat() == M_FACADE && fabsf(w.n.y) < .3f && window(w, d, h.deep, h.edge, shift)) {
      h.look = GLASS, h.p = h.p + shift;
      const float e = std::min(std::min(h.edge[0], h.edge[1]), std::min(h.edge[2], h.edge[3])) - .05f;  // .05: the frame
      if (e < .03f) return;
      h.size = std::min(1.f, e / CRACK);
    } else {
      h.size = room(k, h.p, h.n, h.look, s.surf, most, slack, out);
      if (h.size <= 0) {
        if (h.look != GLASS || (h.size = room(k, h.p, h.n, h.look, s.surf, .03f, slack, out) * .03f / CRACK) <= 0) return;
      }
    }
    h.size *= r.r(.8f, 1.f);
    if (s.kind >= 0) {
      h.car = true, h.gen = s.gen, h.kind = (int16_t)s.kind, h.host = (int16_t)w.piece->host, h.pane = (int16_t)w.piece->pane;
      for (int i = 0; i < 3; i++) h.tri[i] = w.at(i).p;
      h.b1 = w.b1, h.b2 = w.b2;
    } else if (s.prop) {
      const mat4 X = Kit::stand(s.q);
      h.p = xform(X, h.p), h.n = norm(xdir(X, h.n));
      h.prop = true, h.post = s.q.p;
      for (auto &e : W.props)  // it may have been run over while the worker was busy
        if (e.broken && e.kind == s.q.kind && len(e.p - s.q.p) < .01f) return;
    } else
      h.house = s.house, h.tile = s.tile;
    put(h);
  }

  // ---- what takes them away ----
  void healed(uint32_t gen, float before = 1e9f) {
    for (auto &h : all)
      if (h.car && h.gen == gen && h.t < before) h.gone = std::min(h.gone, gTime);
  }
  void fell(vec3 post) {
    for (auto &h : all)
      if (h.prop && len(h.post - post) < .01f) h.gone = std::min(h.gone, gTime);
  }
  void crumbled(const Prop &q) {  // a stretch of a low wall or a panel of a noise wall
    const vec3 u = yawDir(q.yaw);
    const float high = q.tall() ? 3.2f : 1.2f, wide = q.tall() ? 2.f : 1.4f;
    for (auto &h : all)
      if (const vec3 d = h.p - q.p; !h.car && !h.prop && h.house < 0 && fabsf(d.y) < high && fabsf(dot(d, u)) < wide && len(flat(d - u * dot(d, u))) < .35f) h.gone = std::min(h.gone, gTime);
  }
  void struck(int house) {
    for (auto &h : all)
      if (h.house == house && house >= 0) h.wait = true;
  }
  void tidied(uint32_t but) {  // but: the car he keeps
    for (auto &h : all)
      if (!h.car || h.gen != but) h.gone = std::min(h.gone, gTime);
  }
  void clear() { all.clear(), todo.clear(), again.clear(), made = 0; }
  std::vector<int> again;  // tiles whose walls have changed
  void recheck() {
    for (int id : W.redone) {
      tiles.erase(id);
      if (std::find(again.begin(), again.end(), id) == again.end()) again.push_back(id);
    }
    W.redone.clear();
    for (size_t i = 0; i < again.size();) {
      const int id = again[i];
      bool any = false;
      for (auto &h : all) any |= h.t > 0 && h.tile == id && h.gone > 0;
      if (any) {
        const SkinP k = tileSkin(id);
        if (!k->ready) {
          i++;
          continue;
        }
        for (auto &h : all)
          if (h.t > 0 && h.tile == id) {
            const Touch q = cast(*k, h.p + h.n * .06f, h.n * -1.f, 0, .12f);
            h.wait = false;
            if (!q.piece || fabsf(q.t - .06f) > .012f) h.gone = -1;
          }
      }
      again.erase(again.begin() + i);
    }
  }

  // ---- the picture ----
  void shape() {
    for (int l = 0; l < LOOKS; l++)
      for (int v = 0; v < VARS; v++) {
        Mesh m;
        MB b(&m);
        Rng q(l * 31 + v * 7 + 5);
        // A ring round the middle, ragged outside; lean: how much its sides face the middle, as those of a crater do
        const auto ring = [&](float r0, float r1, float rag, float lean, float z, int n) {
          uint32_t first = 0;
          for (int i = 0; i <= n; i++) {
            const float a = TAU * i / n, c = cosf(a), s = sinf(a), e = i == n ? 0 : r1 * (1 - rag * q.f());
            const vec3 w{-c * lean, -s * lean, 1};
            if (i == n) {
              const vec3 k = m.v[first + 1].p;
              b.vert({c * r0, s * r0, z}, w, {0, 0}), b.vert(k, w, {0, 0});
            } else {
              const uint32_t j = b.vert({c * r0, s * r0, z}, w, {0, 0});
              if (!i) first = j;
              b.vert({c * e, s * e, z}, w, {0, 0});
            }
          }
          for (int i = 0; i < n; i++) {
            const uint32_t k = first + i * 2;
            b.tri(k, k + 1, k + 3), b.tri(k, k + 3, k + 2);
          }
        };
        const auto sliver = [&](vec2 a, vec2 c, float wa, float wc, float z) {
          const vec2 e = c - a, s = vec2{-e.y, e.x} * (1 / std::max(1e-6f, len(e)));
          b.quad({a.x - s.x * wa, a.y - s.y * wa, z}, {c.x - s.x * wc, c.y - s.y * wc, z}, {c.x + s.x * wc, c.y + s.y * wc, z}, {a.x + s.x * wa, a.y + s.y * wa, z});
        };
        const Finish black = S(0x070707, M_PLAIN, 1);
        if (l == STONE || l == BRICK) {
          b.st = l == STONE ? S(0xb4aea4, M_PLAIN, .95f) : S(0x9e6852, M_PLAIN, .95f);
          ring(.016f, .036f, .45f, .55f, 0, 13);
          b.st = l == STONE ? S(0x6e6a64, M_PLAIN, 1) : S(0x5e3c30, M_PLAIN, 1);
          ring(.007f, .018f, .25f, 1.2f, .0004f, 11);
          b.st = black;
          ring(0, .009f, .2f, 0, .0008f, 9);
        } else if (l == METAL || l == SHEET) {
          b.st = l == METAL ? S(0x55585a, M_PLAIN, .8f) : S(0x3a3c3e, M_PLAIN, .8f);  // where the paint has sprung off
          ring(.009f, .019f, .4f, .3f, 0, 12);
          b.st = S(0x989da1, M_PLAIN, .4f);  // as M_METAL it would mirror the street and be black
          ring(.005f, .0145f, .25f, .9f, .0004f, 12);
          b.st = black;
          ring(0, .0062f, .15f, 0, .0008f, 9);
        } else if (l == WOOD) {
          b.st = S(0xc8a676, M_PLAIN, .95f);
          for (int i = 0; i < 9; i++) {
            const float x = q.r(-.010f, .010f), up = i & 1 ? 1.f : -1.f, L = q.r(.012f, .036f);
            sliver({x, up * .002f}, {x * 1.2f + q.r(-.003f, .003f), up * L}, .0035f, .0006f, i * .00004f);
          }
          b.st = S(0x5c4228, M_PLAIN, 1);
          ring(.004f, .0095f, .35f, 1, .0004f, 9);
          b.st = black;
          ring(0, .0058f, .2f, 0, .0008f, 8);
        } else {
          b.st = S(0xc6d2d2, M_PLAIN, .25f);
          for (int i = 0, n = 9 + v * 2; i < n; i++) {
            float a = TAU * i / n + q.r(-.2f, .2f), w = .0013f, L = CRACK * q.r(.35f, 1) * .34f;
            vec2 p{cosf(a) * .008f, sinf(a) * .008f};
            for (int k = 0; k < 3; k++) {
              const vec2 e = p + vec2{cosf(a), sinf(a)} * L;
              sliver(p, len(e) > CRACK ? e * (CRACK / len(e)) : e, w, w * .62f, 0);
              p = e, w *= .62f, a += q.r(-.22f, .22f);
            }
          }
          for (float R : {.024f, .047f})
            for (int i = 0; i < 12; i++)
              if (q.chance(.5f)) {
                const float a = TAU * i / 12, c = TAU * (i + 1) / 12;
                sliver({cosf(a) * R, sinf(a) * R}, {cosf(c) * R, sinf(c) * R}, .0008f, .0008f, 0);
              }
          b.st = S(0xdde6e6, M_PLAIN, .5f);
          ring(.005f, .0145f, .45f, .4f, .0004f, 11);
          b.st = black;
          ring(0, .0065f, .2f, 0, .0008f, 9);
          const size_t nv = m.v.size(), ni = m.i.size();  // and seen from behind the pane
          for (size_t i = 0; i < nv; i++) {
            Vtx a = m.v[i];
            a.n = a.n * -1.f, a.p.z = -a.p.z;
            m.v.push_back(a);
          }
          for (size_t i = 0; i < ni; i += 3)
            for (int k : {0, 2, 1}) m.i.push_back((uint32_t)nv + m.i[i + k]);
        }
        art[l][v].upload(m);
      }
  }
  void one(const BulletHole &h, vec3 p, vec3 n, float L, float size) {
    const vec3 up = fabsf(n.y) < .9f ? vec3{0, 1, 0} : vec3{1, 0, 0};
    vec3 a = norm(cross(up, n)), b = cross(n, a);
    if (h.look != WOOD) {
      const float c = cosf(h.turn), s = sinf(h.turn);
      const vec3 k = a * c + b * s;
      b = b * c - a * s, a = k;
    }
    const float k = size * smooth(SEEN, SEEN * .8f, L);
    p = p + n * (.0012f + (h.seed & 7) * .0003f + L * .0006f);  // those that overlap do not lie at one height
    mat4 X;
    X.m[0] = a.x * k, X.m[1] = a.y * k, X.m[2] = a.z * k;
    X.m[4] = b.x * k, X.m[5] = b.y * k, X.m[6] = b.z * k;
    X.m[8] = n.x, X.m[9] = n.y, X.m[10] = n.z;
    X.m[12] = p.x, X.m[13] = p.y, X.m[14] = p.z;
    R.inst(&art[h.look][h.seed % VARS], X);
  }
  std::vector<const BulletHole *> onCars;  // of this picture
  void draw(const View &v) {
    if (!art[0][0].n) shape();
    recheck();
    if (!fx.past && hero.aim > .3f && hero.weapon >= WP_PISTOL && todo.empty())
      if (const int id = tileOf(-1, hero.p); id >= 0) tileSkin(id);  // so that his first shot need not wait
    std::vector<Shot> later;
    for (Shot &s : todo) {
      const SkinP k = s.kind >= 0 ? bodySkin(s.kind) : s.prop ? propSkin(s.q.kind) : tileSkin(s.tile);
      if (k->ready) landed(s, *k);
      else if (++s.age < 600) later.push_back(s);
    }
    todo.swap(later);
    onCars.clear();
    const vec3 f = norm(v.at - v.eye);
    for (auto &h : all) {
      if (h.size <= 0 || h.t <= 0 || gTime < h.t || gTime >= h.gone || h.wait) continue;
      if (h.car) {
        onCars.push_back(&h);
        continue;
      }
      vec3 p = h.p;
      const vec3 e = v.eye - p;
      const float L = len(e), out = dot(e, h.n);
      if (L > SEEN || (dot(e, f) > 1 && !gBehind) || (out < 0 && h.look != GLASS)) continue;
      if (h.n.y > .6f && gEnv.snow > .3f) continue;  // under the snow
      float size = h.size;
      if (h.deep > 0) {
        if (out < .02f) continue;
        const vec3 g = p - h.n * h.deep, w = v.eye - g, o = g + w * (h.deep / dot(w, h.n)) - p;  // where the wall is seen in line with the pane
        const float x = dot(o, norm(cross(vec3{0, 1, 0}, h.n))), free_ = std::min(std::min(h.edge[0] + x, h.edge[1] - x), std::min(h.edge[2] + o.y, h.edge[3] - o.y));
        if (free_ < .02f) continue;
        size = std::min(size, free_ / CRACK);
        p = p + o;
      }
      one(h, p, h.n, L, size);
    }
  }
  // As bend() in the vertex shader: where a point of the undamaged body has gone, folds of the metal and all.
  static vec3 bent(const VehSpec &s, const vec3 *d, vec3 p) {
    const vec3 h = s.half;
    const auto fr = [](float x) { return x - floorf(x); };
    const auto fold = [&](float x) { return x = fabsf(fr(x) - .5f) * 2, x * x * 1.7f + x * .3f - 1; };
    const float gx = clampf((p.x / h.x * .5f + .5f) * 6, 0, 5.999f), gy = clampf(((p.y - s.cy) / h.y * .5f + .5f) * 2, 0, 1.999f), gz = clampf((p.z / h.z * .5f + .5f) * 3, 0, 2.999f);
    const int i = (int)gx, j = (int)gy, k = (int)gz;
    const float x = gx - i, y = gy - j, z = gz - k;
    vec3 o, dx, dy, dz;
    for (int c = 0; c < 8; c++) {
      const int a = c & 1, b = c >> 1 & 1, e = c >> 2;
      const vec3 &q = d[((i + a) * LY + j + b) * LZ + k + e];
      const float wx = a ? x : 1 - x, wy = b ? y : 1 - y, wz = e ? z : 1 - z;
      o += q * (wx * wy * wz), dx += q * ((a ? 1 : -1) * wy * wz), dy += q * ((b ? 1 : -1) * wx * wz), dz += q * ((e ? 1 : -1) * wx * wy);
    }
    const vec3 X = vec3{1, 0, 0} + dx * (3 / h.x), Y = vec3{0, 1, 0} + dy * (1 / h.y), Z = vec3{0, 0, 1} + dz * (1.5f / h.z);
    const float qx = clampf(1 - X.x, 0, .8f), qy = clampf(1 - Z.z, 0, .8f), qz = clampf(.5f * (fabsf(X.y) + fabsf(X.z) + fabsf(Z.x) + fabsf(Z.y)), 0, .5f);
    const float t = p.z * .9f + p.y * 1.15f, w = sinf(t * 1.7f + p.x * 2.9f) * .30f + sinf(p.x * 4.7f - t * 3.1f + 1) * .17f, u = .5f + .5f * sinf(p.x * 2.3f - t * 3.7f + w * 3), v = 1 - .75f * u;
    const float f0 = fold(p.x * 1.7f + t * .95f + w) * (.35f + .65f * u), f1 = fold(p.x * 2.1f - t * 1.4f - w * .8f + .3f) * v, f2 = fold(p.x * 4.3f + t * 2.7f + w * 2 + .1f) * (1 - fabsf(u * 2 - 1) * .6f),
                f3 = fold(t * 2.3f + p.x * .5f + w) * (.4f + .6f * v);
    const float cr = qx * (.085f * f0 + .075f * f1 + .022f * f2) + qy * (.085f * f3 + .04f * f1) + qz * (.03f * f0 + .03f * f1);
    return p + o + norm(vec3{0, .35f + std::max(p.y - s.cy, -.2f * h.y), p.z}) * (cr * .55f);
  }
  // Those of one car, called while it is drawn. place: where a part of it is, hanging or swung open.
  template <class F>
  void car(const VehS &o, const vec3 *dent, vec3 eye, F &&place) {
    for (const BulletHole *q : onCars) {
      const BulletHole &h = *q;
      if (h.gen != o.gen || h.kind != o.kind || (h.host >= 0 && o.broken >> h.host & 1) || (h.pane >= 0 && o.broken >> h.pane & 1)) continue;
      vec3 p = h.p, n = h.n;
      if (dent) {
        const VehSpec &s = VEH[o.kind];
        const vec3 a = bent(s, dent, h.tri[0]), b = bent(s, dent, h.tri[1]), c = bent(s, dent, h.tri[2]);
        p = a * (1 - h.b1 - h.b2) + b * h.b1 + c * h.b2;
        const vec3 m = cross(b - a, c - a), was = cross(h.tri[1] - h.tri[0], h.tri[2] - h.tri[0]);
        if (len(m) > 1e-9f) n = norm(m) * (dot(was, h.n) < 0 ? -1.f : 1.f);
      }
      const mat4 X = place(h.host);
      p = xform(X, p), n = norm(xdir(X, n));
      if (const float L = len(p - eye); L < SEEN && (h.look == GLASS || dot(eye - p, n) > 0)) one(h, p, n, L, h.size);
    }
  }
  void tell() const {
    static const char *name[] = {"stone", "brick", "metal", "wood", "glass", "sheet"};
    int n[LOOKS] = {}, shown = 0;
    for (auto &h : all)
      if (h.t > 0) {
        n[h.look]++, shown += gTime >= h.t && gTime < h.gone && !h.wait;
        if (made < 40) fprintf(stderr, "hole %s%s%s at %.2f %.2f %.2f out %.2f %.2f %.2f size %.2f deep %.2f host %d pane %d t %.2f gone %.2f\n", name[h.look], h.car ? " car" : "", h.prop ? " prop" : "", h.p.x, h.p.y, h.p.z, h.n.x, h.n.y, h.n.z, h.size, h.deep, h.host, h.pane, h.t, h.gone);
      }
    fprintf(stderr, "holes at %.2f: %ld made, %d to be seen, %zu waiting:", gTime, made, shown, todo.size());
    for (int i = 0; i < LOOKS; i++) fprintf(stderr, " %s %d", name[i], n[i]);
    fprintf(stderr, "\n");
  }
};
static Holes holes;
