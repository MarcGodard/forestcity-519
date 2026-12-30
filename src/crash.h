// ============================================================================
//  9. DRIVING AND CRASHING
//     Rigid bodies on four sprung wheels, wrapped in a lattice of nodes that
//     bends. A contact is a point with a depth: while the metal can still give
//     it only resists with the force the sheet yields at and the lattice takes
//     the depth; once it has folded up the contact turns hard. That is what
//     makes a crash take time and stop a car over half a metre of crumple.
// ============================================================================

static const float CAR_G = 11.5f;  // a little more than real, so that cars feel planted and fall quickly

// How each car drives, on top of its VehSpec.
struct Feel {
  float front, rear, lean, turn, hand, spin;
  int gears;
  float red, pull;
};  // tyre grip front and rear, share of cornering force that rolls the body, steering quickness, handbrake turn, wheelspin the engine may cause, gears, red
    // line, extra pull for the heavy ones
static const Feel FEEL[VK_N] = {{1.02f, 1.06f, .95f, 1.0f, 1.00f, .96f, 4, 5400, 1},      {1.02f, 1.08f, .92f, 1.0f, 1.00f, .94f, 4, 5600, 1},
                                        {1.04f, 1.08f, .85f, 1.25f, 1.05f, .95f, 5, 6400, 1.15f}, {1.06f, 1.10f, .45f, 1.45f, 1.05f, .96f, 6, 8000, 1},
                                        {1.05f, 1.00f, .80f, 1.15f, 1.20f, 1.35f, 4, 6200, 1},    {.98f, 1.08f, 1.0f, .85f, .85f, .93f, 5, 5400, 1},
                                        {.96f, 1.08f, .95f, .75f, .70f, .93f, 5, 5600, 1},        {1.05f, 1.07f, .70f, 1.2f, 1.10f, 1.02f, 5, 6000, 1},
                                        {.97f, 1.10f, 1.0f, .85f, .75f, .93f, 5, 4800, 1.3f},     {.95f, 1.12f, .95f, .7f, .50f, .92f, 5, 3400, 1.7f},
                                        {.95f, 1.14f, .95f, .62f, .40f, .92f, 5, 2700, 2.0f},
                                        {1.0f, 1.0f, .90f, .8f, .40f, .92f, 5, 2400, 2.6f},
                                        {1.0f, 1.0f, .90f, 1, .40f, .92f, 2, 400, 1},             {1.0f, 1.05f, .90f, 1, .40f, .92f, 2, 2700, 1}, {}, {}, {}, {},
                                        {1.0f, 1.05f, .95f, .55f, .25f, .92f, 6, 2300, 1.38f},
                                        {1.0f, 1.08f, .95f, 1.0f, .90f, .93f, 8, 6000, 1},        {.97f, 1.08f, 1.0f, .85f, .85f, .95f, 10, 5600, 1},
                                        {1.02f, 1.08f, .88f, 1.05f, 1.00f, .94f, 6, 6200, 1},     {1.04f, 1.08f, .85f, 1.20f, 1.05f, .95f, 6, 6400, 1.1f},
                                        {.98f, 1.09f, 1.0f, .90f, .80f, .93f, 9, 6200, 1},
                                        {.95f, 1.14f, .95f, .60f, .10f, .92f, 12, 2100, 1.5f},    {1, 1, .95f, 1, 0, .92f, 1, 2100, 1},
                                        {1.0f, 1.03f, .55f, 1.25f, 1.10f, 1.25f, 3, 6600, 1},
                                        {.96f, 1.12f, .95f, .62f, .15f, .92f, 8, 2200, 1.6f},
                                        {.98f, 1.12f, .90f, .72f, .20f, .92f, 6, 2300, 1.75f},
                                        {1.0f, 1.06f, 1.0f, 1.0f, .30f, .92f, 1, 4000, 1}};

// What a kind of vehicle is like from outside: where its skin is, how far each node may move and what it takes to bend it.
struct Hull {
  vec3 rest[LN], shape[LN], lo[LN], hi[LN], invI;
  float give[LN], top[LX], tuck, yield, R, low;
  int skin[LN],
      n = 0;  // rest: lattice nodes, shape: the same nodes pulled in to the real outline (bonnet, roof, sloping glass). lo, hi: limits of displacement
  void make(int kind) {
    static const float T[VK_N][LX] = {{.60f, .66f, .97f, 1, .76f, .64f, .54f},
                                      {.60f, .66f, .97f, 1, .76f, .64f, .54f},
                                      {.80f, .98f, 1, 1, .84f, .62f, .52f},
                                      {.74f, .82f, .96f, 1, .82f, .62f, .46f},
                                      {.62f, .68f, .95f, 1, .80f, .66f, .56f},
                                      {.94f, 1, 1, 1, .86f, .66f, .60f},
                                      {.60f, .95f, 1, 1, 1, .68f, .54f},
                                      {.60f, .66f, .97f, 1, .76f, .64f, .54f},
                                      {.98f, 1, 1, 1, 1, .82f, .54f},
                                      {1, 1, 1, 1, 1, .84f, .78f},
                                      {1, 1, 1, 1, 1, 1, .98f},
                                      {.54f, .60f, .66f, 1, 1, .62f, .40f},
                                      {.8f, 1, 1, 1, 1, .8f, .5f},
                                      {.8f, 1, 1, 1, 1, .8f, .7f},
                                      {.8f, .9f, .75f, .8f, .9f, 1, .8f},
                                      {.6f, .7f, .6f, .7f, .8f, 1, .8f},
                                      {.7f, .9f, .8f, .6f, .8f, 1, .8f},
                                      {.6f, .8f, .8f, .7f, .8f, 1, .8f},
                                      {.72f, .72f, 1, 1, .72f, .62f, .40f},
                                      {.86f, 1, 1, 1, .84f, .60f, .50f},
                                      {.64f, .64f, 1, 1, .92f, .62f, .52f},
                                      {.66f, .74f, .97f, 1, .82f, .62f, .48f},
                                      {.80f, .98f, 1, 1, .84f, .60f, .48f},
                                      {.88f, 1, 1, 1, .93f, .62f, .44f},
                                      {.21f, .21f, 1, 1, .80f, .40f, .28f},
                                      {1, 1, 1, 1, 1, 1, 1},
                                      {.74f, .80f, .97f, 1, .80f, .60f, .42f},
                                      {.80f, .80f, .80f, 1, 1, .60f, .40f},
                                      {1, 1, 1, 1, 1, .92f, .90f},
                                      {.50f, .56f, 1, 1, 1, .52f, .40f}};
    const VehSpec &s = VEH[kind];
    vec3 h = s.half;
    float sx = 2 * h.x / (LX - 1), sy = 2 * h.y / (LY - 1), sz = 2 * h.z / (LZ - 1);
    bool tall = kind == VK_BUS || kind == VK_TRUCK || kind == VK_VAN || kind == VK_PUMPER || longNose(kind) || kind == VK_TRAILER, car = s.cls == VC_CAR;
    tuck = !car ? .5f : tall ? .97f : .84f;
    low = s.cy - h.y + (car ? .05f : 0);
    for (int i = 0; i < LX; i++) top[i] = T[cutOf(kind)][i];
    for (int i = 0; i < LX; i++)
      for (int j = 0; j < LY; j++)
        for (int k = 0; k < LZ; k++) {
          int n0 = (i * LY + j) * LZ + k;
          vec3 p = rest[n0] = latticeRest(s, i, j, k);
          int e = std::min(i, LX - 1 - i);
          float ty = s.cy - h.y + 2 * h.y * top[i];
          p.y = j == 0 ? low + (e == 0 && car ? .06f : 0) : lerp(low, ty, j * .5f);
          if (j == 2) p.z *= tuck;
          shape[n0] = p;
          if (e == 0 || j != 1 || k == 0 || k == LZ - 1) skin[n++] = n0;
          float cx = std::min(sx * (e == 0   ? .90f
                                    : e == 1 ? .68f
                                             : .20f),
                              e == 0 ? .95f : .62f),
                cz = k == 0 || k == LZ - 1 ? std::min(sz * .72f, .46f) : .22f, cy = j == 2 ? std::min(sy * .60f, .55f) : .16f;
          lo[n0] = {i < 3 ? -.12f : -cx, -cy, k < 2 ? -.14f : -cz};
          hi[n0] = {i > 3 ? .12f : cx, j == 0 ? .22f : j == 2 && e == 1 && !tall ? .44f : .26f, k < 2 ? cz : .14f};
          if (kind == VK_TRUCK && j == 2 && (i == 3 || i == 4)) lo[n0].x = -sx * (i == 4 ? .82f : .35f), lo[n0].y = -std::min(sy * .7f, i == 4 ? .85f : .45f);  // upper front edge of the box: thin sheet, a low bridge rolls it back over the load
          give[n0] = e == 0 ? 1 : e == 1 ? .7f : j == 2 ? .5f : .34f;
        }
    vec3 b = h * h;
    float m = s.mass;
    invI = vec3{1 / (m * (b.y + b.z) * .42f), 1 / (m * (b.x + b.z) * .30f), 1 / (m * (b.x + b.y) * .34f)};
    yield = m * 11.5f;
    R = len(h) + .15f;
  }
};
// Share of a blow that reaches the health. A bus or a fire engine shrugs off what stops a car.
static bool hefty(int kind) { return kind == VK_BUS || kind == VK_TRUCK || kind == VK_PUMPER || longNose(kind) || kind == VK_TRAILER; }
static float frail(int kind) {
  if (armoured(kind)) return .05f;
  if (hefty(kind)) return .25f;
  if (kind == VK_STOCK) return .45f;  // a frame of tubes under plastic
  return VEH[kind].cls == VC_CAR && kind != VK_HELI && kind != VK_PLANE && VEH[kind].mass > 2200 ? .7f : 1;
}
struct Hulls {
  Hull h[VK_N];
  Hulls() {
    for (int k = 0; k < VK_N; k++) h[k].make(k);
  }
  const Hull &operator[](int k) const { return h[k]; }
};
static Hulls gHull;  // made before the city is known: Game::init makes them again

// The links of the lattice: along each axis and across every face of its cells.
struct Links {
  struct L {
    uint8_t a, b;
    float k;
  };
  std::vector<L> l;
  Links() {
    auto id = [](int i, int j, int k) { return (uint8_t)((i * LY + j) * LZ + k); };
    auto in = [](int i, int j, int k) { return i >= 0 && j >= 0 && k >= 0 && i < LX && j < LY && k < LZ; };
    static const int D[9][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 1, 0}, {1, -1, 0}, {1, 0, 1}, {1, 0, -1}, {0, 1, 1}, {0, 1, -1}};
    for (auto &d : D)
      for (int i = 0; i < LX; i++)
        for (int j = 0; j < LY; j++)
          for (int k = 0; k < LZ; k++)
            if (in(i + d[0], j + d[1], k + d[2]))
              l.push_back({id(i, j, k), id(i + d[0], j + d[1], k + d[2]), std::abs(d[0]) + std::abs(d[1]) + std::abs(d[2]) == 1 ? .30f : .16f});
  }
};
static const Links gLinks;

// A vehicle as the collision code sees it during one tick: axes, mass and its skin in the world, bent as it is now.
struct Shell {
  Vehicle *c = nullptr;
  const Hull *h = nullptr;
  vec3 X, Y, Z, O, G, lo, hi, P[LN], i0, i1, i2, v0;
  float im = 0, work = 0, bang = 0, slide = 0;
  vec3 at, away, l0, l1, slideP, slideV, move;
  int foe = -1;
  bool deep = false;  // work: energy lost to metal per kilogram; bang: hardest closing speed this tick, at: where, away: which way is out of the other body
                      // there, l0, l1: corners of the touching part, body frame, foe: against which vehicle
  void pose(Vehicle &v) {
    c = &v;
    h = &gHull[v.kind];
    X = v.fwd();
    Y = v.up();
    Z = v.right();
    O = v.p;
    G = O + Y * v.s().cgY;
    im = 1 / v.s().mass;
    vec3 d = h->invI;
    i0 = X * (d.x * X.x) + Y * (d.y * Y.x) + Z * (d.z * Z.x);
    i1 = X * (d.x * X.y) + Y * (d.y * Y.y) + Z * (d.z * Z.y);
    i2 = X * (d.x * X.z) + Y * (d.y * Y.z) + Z * (d.z * Z.z);
  }
  void fix() {
    im = 0;
    i0 = i1 = i2 = {0, 0, 0};
  }  // stands like a rock
  void set(Vehicle &v) {
    pose(v);
    work = bang = slide = 0;
    foe = -1;
    deep = false;
    v0 = v.v;
    move = {0, 0, 0};
    l0 = {1e9f, 1e9f, 1e9f};
    l1 = l0 * -1.f;
    lo = {1e9f, 1e9f, 1e9f};
    hi = lo * -1.f;
    bool bent = v.dent >= 0 || v.soft;
    for (int k = 0; k < h->n; k++) {
      int n = h->skin[k];
      vec3 p = world(bent ? h->shape[n] + v.d[n] : h->shape[n]);
      P[n] = p;
      lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
      hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
    }
  }
  vec3 world(vec3 l) const { return O + X * l.x + Y * l.y + Z * l.z; }
  vec3 turnIn(vec3 a) const { return {dot(a, X), dot(a, Y), dot(a, Z)}; }
  vec3 local(vec3 p) const { return turnIn(p - O); }
  float roof(float x) const {
    const VehSpec &s = c->s();
    const float u = clampf((x / s.half.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f);
    const int i = (int)u;
    return s.cy + s.half.y * (2 * lerp(h->top[i], h->top[i + 1], u - i) - 1);
  }  // height of the undented body x metres ahead of its middle
  vec3 vel(vec3 p) const { return c->v + cross(c->w, p - G); }
  vec3 spin(vec3 t) const { return {dot(i0, t), dot(i1, t), dot(i2, t)}; }
  void push(vec3 p, vec3 J) {
    c->v += J * im;
    c->w += spin(cross(p - G, J));
  }  // an impulse at a point
  float easy(vec3 p, vec3 n) const {
    vec3 r = cross(p - G, n);
    return im + dot(r, spin(r));
  }  // how easily that point moves along n, 1/kg
  // Is a point (body frame, moving at vl) inside the bent body, grown by rad? Gives the way out through the side it came in by. over, under: how far the body
  // the point belongs to reaches below and above it. Out over the top or underneath the whole of that body has to go, not the point alone, or bonnets would act
  // as wedges and lift the car in front (a truck at speed does climb over a car).
  bool inside(vec3 l, vec3 vl, float rad, vec3 &n, float &depth, bool sides = false, float over = 0, float under = 0) const {
    const VehSpec &s = c->s();
    if (!(fabsf(l.x) <= s.half.x + rad + .15f) || fabsf(l.z) > s.half.z + rad + .15f || l.y < h->low - rad - .1f || l.y > s.cy + s.half.y + rad + .2f)
      return false;
    float u = clampf((l.x / s.half.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f);
    int i = (int)u;
    float ty = s.cy - s.half.y + 2 * s.half.y * lerp(h->top[i], h->top[i + 1], u - i), by = h->low,
          hz = s.half.z * lerp(1.f, h->tuck, sat((l.y - s.cy + s.half.y * .3f) / s.half.y)), xf = s.half.x, xr = -s.half.x, zl = -hz, zr = hz;
    if (c->dent >= 0 || c->soft) {
      xf += latticeAt(s, c->d, {s.half.x, l.y, l.z}).x;
      xr += latticeAt(s, c->d, {-s.half.x, l.y, l.z}).x;
      zr += latticeAt(s, c->d, {l.x, l.y, s.half.z}).z;
      zl += latticeAt(s, c->d, {l.x, l.y, -s.half.z}).z;
      ty += latticeAt(s, c->d, {l.x, s.cy + s.half.y, l.z}).y;
    }
    const float D[6] = {xf - l.x + rad, l.x - xr + rad, zr - l.z + rad, l.z - zl + rad, ty - l.y + rad, l.y - by + rad},
                in[6] = {-vl.x, vl.x, -vl.z, vl.z, -vl.y, vl.y};
    static const vec3 N[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}, {0, 1, 0}, {0, -1, 0}};
    float best = 1e9f;
    int b = -1;
    for (int k = 0; k < 6; k++) {
      if (D[k] <= 0) return false;
      if (sides && k > 3) continue;
      float way = k == 4 ? D[k] + over : k == 5 ? D[k] + under : D[k], q = way / (std::max(in[k], 0.f) + .5f);
      if (way > D[k] && way > .16f + .03f * std::max(in[k], 0.f)) q *= 5;
      if (q < best) {
        best = q;
        b = k;
      }
    }
    if (b < 0) return false;
    n = N[b];
    depth = D[b];
    return true;
  }
};

// One contact. n points towards a. b is null when a touches the world.
struct Hit {
  Shell *a, *b;
  vec3 p, n;
  float depth;
  int na = -1, nb = -1, sol = -1;
  float grip = .25f, wide = 1;
  bool soft = false;
  float cap = 1e18f, e = 0, mn = 0, mt = 0, jn = 0, jt = 0, v0 = 0, vt = 0, left = 0, part = 1, mid = 0;
  bool level = false;
  vec3 t, an, bn, at, bt, ian, ibn, iat, ibt;
};  // na, nb: the lattice node that touches, -1 when the point lies between nodes; wide: how many nodes' worth of metal resists; left: depth the metal could
    // not take; part: a's share of the crumple; level: two upright cars push each other, mid: half way up the height they share

// ---- finding contacts --------------------------------------------------------
// A garden wall or ledge low enough for a tank, up to the knee, or for eight wheels.
static float climbs(int kind) { return kind == VK_TANK ? .72f : kind == VK_LAV ? .60f : 0; }
static bool lowWall(const Solid &q, float y, float most = .72f) {
  if (!q.thin || q.prop >= 0 || q.house != -1 || (q.t != SOL_BOX && q.t != SOL_WEDGE) || std::min(q.hx, q.hz) > .4f) return false;
  float up = 0;
  for (float u : {-q.hx, 0.f, q.hx}) up = std::max(up, q.top(u) - terrainY(q.cx + u * q.cs, q.cz + u * q.sn, y));
  return up > .1f && up < most;
}
static bool batter(int house, vec3 p, vec3 n, float w, float h, float power, int by);
struct Contacts {
  std::vector<Hit> hit;
  std::vector<int> near;
  static bool holds(const Solid &s, vec3 p) {
    float u, v;
    return p.y > s.y0 && s.local(p.x, p.z, u, v) && p.y < s.top(u);
  }
  // The way out of a solid for a point inside it that moves at v: through the face it entered by, never one that is buried in a neighbouring solid. from: the
  // middle of the body, which must end up outside.
  bool wayOut(int id, vec3 p, vec3 v, vec3 from, vec3 &n, float &depth) const {
    const Solid &s = W.sol[id];
    float u, w;
    if (p.y <= s.y0 || !s.local(p.x, p.z, u, w)) return false;
    float sl, ty = s.top(u, &sl);
    if (p.y >= ty) return false;
    float best = 1e9f;
    bool first = true;
    auto face = [&](vec3 m, float d, bool side) {
      if (d < 0) return;
      float q = d / (std::max(-dot(v, m), 0.f) + .5f);
      if (dot(from - p, m) + .25f < d) q += 20;
      if (side && (d > .02f || !first))
        for (int o : near)
          if (o != id && holds(W.sol[o], p + m * (d + .04f))) {
            q += 10;
            break;
          }
      first = false;
      if (q < best) {
        best = q;
        n = m;
        depth = d;
      }
    };
    vec3 up = sl != 0 ? norm(vec3{-sl * s.cs, 1, -sl * s.sn}) : vec3{0, 1, 0};
    float dt = (ty - p.y) * up.y;
    if (dt < .07f && from.y > ty - .1f) {
      n = up;
      depth = dt;
      return true;
    }
    face(up, dt, false);
    if (s.y0 > .5f) face({0, -1, 0}, p.y - s.y0, false);
    if (s.t == SOL_CYL) {
      float r = sqrtf(u * u + w * w);
      face(r > .01f ? vec3{(u * s.cs - w * s.sn) / r, 0, (u * s.sn + w * s.cs) / r} : norm(flat(from - p)), s.hx - r, true);
    } else if (s.t == SOL_POLY) {
      for (int i = 0; i < s.np; i++) {
        vec2 a = s.pt[i], e = norm(s.pt[(i + 1) % s.np] - a), o{e.y, -e.x};
        face({o.x, 0, o.y}, -((u - a.x) * o.x + (w - a.y) * o.y), true);
      }
    } else {
      face({s.cs, 0, s.sn}, s.hx - u, true);
      if (s.t == SOL_BOX) face({-s.cs, 0, -s.sn}, s.hx + u, true);
      face({-s.sn, 0, s.cs}, s.hz - w, true);
      face({s.sn, 0, -s.cs}, s.hz + w, true);
    }
    return best < 1e9f;
  }
  void add(Shell &a, Shell *b, vec3 p, vec3 n, float depth, int na, int nb, float grip, int sol = -1, float wide = 1) {
    Hit h;
    h.a = &a;
    h.b = b;
    h.p = p;
    h.n = n;
    h.depth = depth;
    h.na = na;
    h.nb = nb;
    h.grip = grip;
    h.sol = sol;
    h.wide = wide;
    hit.push_back(h);
  }
  // The hull lattice ends above the lower run of the tracks and extends past
  // the sprockets. Follow the actual shoe path around both ends, even on a slope.
  static void crushMarker(const Shell &s, const Solid &q) {
    for (const vec3 &a : TankArt::path().p)
      for (int i = -6; i <= 6; i++) {
        const float z = i * (TANK_Z + .2f) / 6;
        const bool belly = fabsf(z) < TANK_Z - .22f;  // the stone end-on fits between the tracks
        const vec3 p = s.world({a.x, belly ? std::max(a.y, .44f) : a.y, z});
        float u, v;
        const float shoe = .04f;
        if (p.y + shoe < q.y0 || p.y - shoe > q.yb || !q.local(p.x, p.z, u, v, shoe)) continue;
        batter(q.house, p, {0, 1, 0}, 0, 0, 1000, cars.culprit(*s.c));
        return;
      }
  }
  // Contacts of a body with the land and everything standing on it.
  void world(Shell &s) {
    const Hull &h = *s.h;
    float ground = terrainY(s.G.x, s.G.z, s.G.y);
    if (s.lo.y < ground + .02f || !terrainFlat(s.G.x, s.G.z) || !terrainFlat(s.lo.x, s.lo.z) || !terrainFlat(s.hi.x, s.hi.z))
      for (int k = 0; k < h.n; k++) {
        vec3 p = s.P[h.skin[k]];
        float y = terrainY(p.x, p.z, s.G.y);
        if (p.y >= y) continue;
        vec3 n = terrainN(p.x, p.z);
        float d = (y - p.y) * n.y;
        if (d > .9f && ground < y - .8f) {
          n = norm(flat(s.G - p));
          d = .3f;
        }
        add(s, nullptr, p, n, d, h.skin[k], -1, .42f);
      }
    near.clear();
    int rim[3] = {-1, -1, -1};
    const bool within = gTown.on && gTown.oval.in(s.G.x, s.G.z) && walled(s);
    float R = h.R;
    vec3 c = (s.lo + s.hi) * .5f;
    W.near(c.x, c.z, R, [&](int i, const Solid &q) {
      if (s.c->kind == VK_TANK && q.house >= 0 && q.house == W.rollerId) {
        if (q.y0 <= s.hi.y && q.yb >= s.lo.y - .6f) near.push_back(i);
        return false;
      }
      if (q.y0 > s.hi.y || std::max(q.ya, q.yb) < s.lo.y) return false;
      vec2 r = q.reach();
      if (q.cx + r.x < s.lo.x || q.cx - r.x > s.hi.x || q.cz + r.y < s.lo.z || q.cz - r.y > s.hi.z) return false;
      near.push_back(i);
      return false;
    });
    if (within && gTown.oval.shut && Kit::ovalGate({s.G.x, std::min(s.G.z, 5774.f)}) && s.G.z < 5785)  // the shut gate is no solid: the wall beside it stands in
      W.near(c.x, c.z, 16, [&](int i, const Solid &q) { return q.rim == 1 ? rim[1] = i, true : false; });
    for (int id : near) {
      const Solid &q = W.sol[id];
      if (s.c->kind == VK_TANK && q.house >= 0 && q.house == W.rollerId) {
        crushMarker(s, q);
        continue;
      }
      if (q.rim == 2 || (q.rim && within)) {
        rim[q.rim] = id;
        continue;
      }
      vec2 r = q.reach();
      int from = (int)hit.size();
      if (armoured(s.c->kind) && s.Y.y > .5f && lowWall(q, s.G.y, climbs(s.c->kind))) continue;  // driveCar takes tracks and wheels over it
      const bool stands = q.prop < 0 || W.props[q.prop].kind == PR_LEDGE;  // built, not put there
      if (stands && (q.thin || q.yb > s.hi.y) && (q.t == SOL_BOX || q.t == SOL_WEDGE) && std::min(q.hx, q.hz) < .2f &&
          std::max(q.hx, q.hz) > .5f) {  // a fence or a thin wall: at speed the nodes would step over it, so whatever is on the far side of it from the middle
                                         // of the body has hit it
        float gu, gv, sg;
        q.local(s.G.x, s.G.z, gu, gv);
        const bool ax = q.hx < q.hz;
        const float hT = ax ? q.hx : q.hz, hL = ax ? q.hz : q.hx, gT = ax ? gu : gv, gL = ax ? gv : gu;
        sg = gT < 0 ? -1.f : 1.f;
        if (fabsf(gT) > hT) {
          const vec3 n = (ax ? vec3{q.cs, 0, q.sn} : vec3{-q.sn, 0, q.cs}) * sg;
          for (int k = 0; k < h.n; k++) {
            vec3 p = s.P[h.skin[k]];
            float u, v;
            q.local(p.x, p.z, u, v);
            float pT = (ax ? u : v) * sg, pL = ax ? v : u, d = hT - pT;
            if (d < 0 || d > 1.1f) continue;
            float f = d / (gT * sg - pT), y = lerp(p.y, s.G.y, f), l = lerp(pL, gL, f);
            if (fabsf(l) < hL && fabsf(pL) < hL + .3f && y > q.y0 && y < q.top(ax ? 0 : l)) add(s, nullptr, p, n, d, h.skin[k], -1, .20f, id);
          }
          if ((int)hit.size() > from) {
            if (q.prop >= 0 && knock(s, id, from)) hit.resize(from);
            continue;
          }
        }
      }
      for (int k = 0; k < h.n; k++) {
        int nd = h.skin[k];
        vec3 p = s.P[nd];
        if (fabsf(p.x - q.cx) > r.x || fabsf(p.z - q.cz) > r.y) continue;
        vec3 n;
        float d;
        if (!wayOut(id, p, s.vel(p), s.G, n, d)) continue;
        if (n.y < .3f && stands && q.t != SOL_CYL) {
          float lift = q.top(clampf((p.x - q.cx) * q.cs + (p.z - q.cz) * q.sn, -q.hx, q.hx)) - p.y;
          if (lift < .27f && s.G.y + .1f > p.y + lift && dot(n, s.X) * (dot(s.vel(p), s.X) + s.c->in.thr) < 0) {
            n = norm(n * .45f + vec3{0, 1, 0});
            d = lift * n.y;
          }
        }  // the nose rides up over a stair instead of digging in
        add(s, nullptr, p, n, d, nd, -1, n.y > .7f ? .42f : .20f, id);
      }
      // posts and corners slip between the nodes: test the solid's upright edges against the body instead
      float rad = q.t == SOL_CYL ? q.hx : 0;
      if (rad > .6f) continue;
      int ne = q.t == SOL_CYL ? 1 : q.t == SOL_POLY ? q.np : 4;
      for (int e = 0; e < ne; e++) {
        float u = 0, v = 0;
        if (q.t == SOL_POLY) {
          u = q.pt[e].x;
          v = q.pt[e].y;
        } else if (ne == 4) {
          u = e & 1 ? q.hx : -q.hx;
          v = e & 2 ? q.hz : -q.hz;
        }
        float x = q.cx + (q.t == SOL_POLY ? u : u * q.cs - v * q.sn), z = q.cz + (q.t == SOL_POLY ? v : u * q.sn + v * q.cs);
        if (x < s.lo.x - rad || x > s.hi.x + rad || z < s.lo.z - rad || z > s.hi.z + rad) continue;
        float y0 = std::max(q.y0, s.lo.y), y1 = std::min(q.top(clampf(u, -q.hx, q.hx)), s.hi.y);
        if (y1 < y0 + (rad > 0 || !stands ? .03f : .24f)) continue;
        vec3 bn;  // the end of a low median is a kerb, not a post
        float bd = 1e9f, by = 0;
        for (int k = 0; k < 4; k++) {
          vec3 p{x, lerp(y0, y1, .1f + .8f * k / 3), z}, l = s.local(p), n;
          float d;
          if (s.inside(l, s.turnIn(s.vel(p) * -1.f), rad, n, d, s.Y.y > .6f) && d < bd) {
            bd = d;
            bn = n;
            by = p.y;
          }
        }
        if (bd < 1e8f) {
          vec3 n = (s.X * bn.x + s.Y * bn.y + s.Z * bn.z) * -1.f;
          add(s, nullptr, {x, by, z}, n, bd, -1, -1, .22f, id, rad > 0 ? 3.2f : 2.2f);
        }
      }
      if ((int)hit.size() > from && (q.prop >= 0 ? knock(s, id, from) : q.house >= 0 && breach(s, id, from))) hit.resize(from);
    }
    if (rim[1] >= 0 || rim[2] >= 0) rims(s, rim);
  }
  // Inside the wall, or squeezed into it by another car a step ago and still belonging inside.
  bool walled(const Shell &s) {
    struct Held { uint32_t gen = 0; bool in = false; };
    static Held held[VEH_MAX];
    Held &h = held[s.c->id];
    bool in = Oval::inside(gTown.oval.wall, s.G.x, s.G.z);
    float d;
    vec2 n;
    if (!in && h.in && h.gen == s.c->gen && (gTown.oval.shut || !Kit::ovalGate({s.G.x, std::min(s.G.z, 5774.f)}) || s.G.z > 5785) && Oval::beside(gTown.oval.wall, true, {s.G.x, s.G.z}, d, n) && fabsf(d) < 2) in = true;
    h = {(uint32_t)s.c->gen, in};
    return in;
  }
  // The walls of the speedway as one line without joints: a car that slides along them at forty metres a second would hang on the end of a piece sooner or later.
  void rims(Shell &s, const int *rim) {
    const Oval &O = gTown.oval;
    for (int w = 1; w < 3; w++) {
      if (rim[w] < 0) continue;
      const std::vector<vec2> &p = w == 1 ? O.wall : O.pitwall;
      const float half = w == 1 ? 0 : Kit::OVAL_PIT * .5f, top = w == 1 ? Kit::OVAL_FENCE : .8f;
      float d, g;
      vec2 n;
      if (!Oval::beside(p, w == 1, {s.G.x, s.G.z}, g, n)) continue;
      const float sg = (w == 1 ? Oval::inside(p, s.G.x, s.G.z) == (g > 0) : g > half) ? 1.f : -1.f, most = w == 1 ? 2.4f : 1.2f;  // the side he is on; at the outer wall always the inner one
      for (int k = 0; k < s.h->n; k++) {
        const vec3 q = s.P[s.h->skin[k]];
        if ((w == 1 && !O.shut && Kit::ovalGate({q.x, q.z})) || !Oval::beside(p, w == 1, {q.x, q.z}, d, n)) continue;
        d = half - (d - half) * sg;
        if (d < 0 || d > most || q.y > gTown.land(q.x, q.z) + top) continue;
        add(s, nullptr, q, vec3{n.x, 0, n.y} * sg, d, s.h->skin[k], -1, .20f, rim[w]);
      }
    }
  }
  // Contacts between two bodies: the nodes of each inside the other.
  void pair(Shell &a, Shell &b) {
    if (a.lo.x > b.hi.x || b.lo.x > a.hi.x || a.lo.z > b.hi.z || b.lo.z > a.hi.z || a.lo.y > b.hi.y || b.lo.y > a.hi.y) return;
    const bool level = dot(a.Y, b.Y) > .75f && a.c->s().cls == VC_CAR && b.c->s().cls == VC_CAR;
    // A bike in front of an upright car is swept along the road. With contacts from below it would act as a wedge, lift the driven wheels and stop the car.
    const bool ca = a.c->s().cls == VC_CAR, cb = b.c->s().cls == VC_CAR;
    const Shell &car = ca ? a : b, &bike = ca ? b : a;
    const bool sweep = ca != cb && car.Y.y > .6f && car.local(bike.G).y < car.c->s().cy;
    for (int side = 0; side < 2; side++) {
      Shell &p = side ? b : a, &q = side ? a : b;
      for (int k = 0; k < p.h->n; k++) {
        int nd = p.h->skin[k];
        vec3 w = p.P[nd];
        if (w.x < q.lo.x || w.x > q.hi.x || w.y < q.lo.y || w.y > q.hi.y || w.z < q.lo.z || w.z > q.hi.z) continue;
        vec3 n;
        float d, over = 0, under = 0;
        const vec3 lp = level ? p.local(w) : vec3{0, 0, 0}, lq = q.local(w);
        if (level && !(p.c->s().mass > 2.2f * q.c->s().mass && len(p.c->v - q.c->v) > 15)) {
          over = std::max(0.f, lp.y - p.h->low);
          under = std::max(0.f, p.roof(lp.x) - lp.y);
        }
        if (!q.inside(lq, q.turnIn(p.vel(w) - q.vel(w)), 0, n, d, sweep && &q == &car, over, under)) continue;
        n = q.X * n.x + q.Y * n.y + q.Z * n.z;
        if (sweep) {
          if (len(flat(n)) < .4f) n = (car.G - bike.G) * (&q == &car ? -1.f : 1.f);
          n = norm(flat(n));
        }
        const bool push = level && fabsf(n.y) < .65f;
        if (push) n = norm(vec3{n.x, 0, n.z});
        if (side)
          add(a, &b, w, -n, d, -1, nd, .25f);
        else
          add(a, &b, w, n, d, nd, -1, .25f);
        if (push)
          hit.back().level = true, hit.back().mid = (std::max(w.y - over, w.y - lq.y + q.h->low) + std::min(w.y + under, w.y - lq.y + q.roof(lq.x))) * .5f;
      }
    }
  }
  bool knock(Shell &s, int id, int from);  // street furniture: true when it gave way
  bool breach(Shell &s, int id, int from);  // a wall under something heavy: true when the house came down
};

// ---- bending -----------------------------------------------------------------
static float nodeNoise(uint32_t gen, int n, int ch) {
  uint32_t h = gen * 73856093u ^ (uint32_t)n * 19349663u ^ (uint32_t)ch * 83492791u;
  h ^= h >> 13;
  h *= 0x5bd1e995u;
  h ^= h >> 15;
  return (h & 0xffff) / 32768.f - 1;
}  // -1..1, the same for one car every time
static vec3 clampNode(const Hull &h, int n, vec3 d) {
  return {clampf(d.x, h.lo[n].x, h.hi[n].x), clampf(d.y, h.lo[n].y, h.hi[n].y), clampf(d.z, h.lo[n].z, h.hi[n].z)};
}
// Pushes the skin in by up to depth along m (body frame), at one node or spread around a point. Returns how much the metal took; full is how much of its travel
// is used up.
static float dent(Vehicle &c, int node, vec3 at, vec3 m, float depth, float &full) {
  if (armoured(c.kind)) return 0;
  const Hull &h = gHull[c.kind];
  if (depth <= 0) return 0;
  auto used = [&](int n) {
    vec3 d = c.d[n];
    float cap =
        fabsf(m.x) * (m.x > 0 ? h.hi[n].x : -h.lo[n].x) + fabsf(m.y) * (m.y > 0 ? h.hi[n].y : -h.lo[n].y) + fabsf(m.z) * (m.z > 0 ? h.hi[n].z : -h.lo[n].z);
    return dot(d, m) / std::max(.05f, cap);
  };
  auto fold = [&](int n, float a) {  // a panel pushed from its end folds: the next row of nodes rises and swells out
    int i = n / (LY * LZ), j = n / LZ % LY, k = n % LZ;
    if (fabsf(m.x) > .6f) {
      int q = i + (m.x > 0 ? 1 : -1);
      if (q < 0 || q >= LX) return;
      int b = (q * LY + j) * LZ + k;
      float r = .70f + .30f * nodeNoise(c.gen, b, 1);
      if (j == 2) c.d[b].y += a * .66f * r * (k == 0 || k == LZ - 1 ? .55f : 1);
      if (k == 0 || k == LZ - 1) c.d[b].z += (k ? 1 : -1) * a * .20f * r;
      c.d[b] = clampNode(h, b, c.d[b]);
    } else if (m.y < -.6f && j == 2)
      for (int e : {0, LZ - 1}) {
        int b = (i * LY + 1) * LZ + e;
        c.d[b].z += (e ? 1 : -1) * a * .16f;
        c.d[b] = clampNode(h, b, c.d[b]);
      }
    vec3 t{0, nodeNoise(c.gen, n, 2), nodeNoise(c.gen, n, 3)};
    c.d[n] = clampNode(h, n, c.d[n] + projPlane(t, m) * (a * .20f));
  };
  c.soft = true;
  c.crushT = 0;
  if (node >= 0) {
    vec3 o = c.d[node];
    c.d[node] = clampNode(h, node, o + m * depth);
    c.pin[node] = 1;
    float got = dot(c.d[node] - o, m);
    fold(node, got);
    full = std::max(full, used(node));
    return got;
  }
  float ww = 0, w[LN];
  vec3 q0 = latticeAt(c.s(), c.d, at);
  for (int k = 0; k < h.n; k++) {
    int n = h.skin[k];
    vec3 e = h.shape[n] - at;
    e.y *= .45f;
    w[n] = expf(-dot(e, e) / .30f);
    if (dot(e, m) > .5f) w[n] = 0;
  }  // a deep narrow dent: only the near side moves
  for (int it = 0; it < 2; it++) {
    vec3 D[LN];
    for (int n = 0; n < LN; n++) D[n] = {0, 0, 0};
    for (int k = 0; k < h.n; k++) D[h.skin[k]] = m * w[h.skin[k]];
    ww = std::max(.12f, dot(latticeAt(c.s(), D, at), m));
    float left = depth - dot(latticeAt(c.s(), c.d, at) - q0, m);
    if (left < .002f) break;
    for (int k = 0; k < h.n; k++) {
      int n = h.skin[k];
      if (w[n] < .02f) continue;
      float a = std::min(left * w[n] / ww, depth * 1.6f);
      c.d[n] = clampNode(h, n, c.d[n] + m * a);
      if (w[n] > .5f) c.pin[n] = 1;
      if (w[n] > .35f && !it) {
        fold(n, a * .7f);
        full = std::max(full, used(n) * w[n]);
      }
    }
  }
  return std::max(0.f, dot(latticeAt(c.s(), c.d, at) - q0, m));
}
// One tick of the lattice: springs to its bent shape, links that carry the blow through the body, yield. kick: the body's own change of speed (body frame),
// which the loose metal resists.
static void bendStep(Vehicle &c, vec3 kick, float dt) {
  const Hull &h = gHull[c.kind];
  vec3 was[LN];
  memcpy(was, c.d, sizeof was);
  c.crushT += dt;
  float big = 0;
  for (int n = 0; n < LN; n++) {
    if (c.pin[n]) {
      c.dv[n] = {0, 0, 0};
      continue;
    }
    float g = h.give[n], w = lerp(54.f, 27.f, g);
    c.dv[n] += (c.set[n] - c.d[n]) * (w * w * dt) - kick * (.20f * g);
    c.dv[n] *= 1 / (1 + 2 * .30f * w * dt);
    float l = len(c.dv[n]);
    if (l > 22) c.dv[n] *= 22 / l;
    c.d[n] += c.dv[n] * dt;
  }
  for (int it = 0; it < 2; it++)
    for (auto &e : gLinks.l) {
      vec3 r = h.rest[e.a] - h.rest[e.b], a = r + c.d[e.a] - c.d[e.b], b = r + c.set[e.a] - c.set[e.b];
      float la = len(a), lb = len(b), l0 = len(r);
      if (la < 1e-4f) continue;
      float k = e.k, x = la - lb;
      if (la > l0 * 1.08f) {
        k = .45f;
        x = std::max(x, la - l0 * 1.08f);
      }
      if (la < l0 * .24f) {
        k = .5f;
        x = la - l0 * .24f;
      }
      float ga = c.pin[e.a] ? .02f : h.give[e.a], gb = c.pin[e.b] ? .02f : h.give[e.b];
      vec3 q = a * (x * k / (la * (ga + gb)));
      c.d[e.a] -= q * ga;
      c.d[e.b] += q * gb;
    }
  for (int i = 0; i + 1 < LX; i++)
    for (int j = 0; j < LY * LZ; j++) {
      int a = i * LY * LZ + j, b = a + LY * LZ;
      float r = h.rest[b].x - h.rest[a].x, g = r + c.d[b].x - c.d[a].x;
      if (g < r * .16f) {
        float q = (r * .16f - g), t = c.pin[a] == c.pin[b] ? h.give[a] / (h.give[a] + h.give[b]) : c.pin[b];
        c.d[a].x -= q * t;
        c.d[b].x += q * (1 - t);
      }
    }  // rows never pass through each other
  for (int n = 0; n < LN; n++) {
    c.d[n] = clampNode(h, n, c.d[n]);
    vec3 e = c.d[n] - c.set[n];
    float l = len(e), y = lerp(.034f, .046f, h.give[n]);
    if (l > y) c.set[n] += e * (1 - y / l);
    vec3 nv = (c.d[n] - was[n]) / dt;
    c.dv[n] = lerp(c.dv[n], nv, .5f);
    float lv = len(c.dv[n]);
    if (lv > 22) c.dv[n] *= 22 / lv;
    big = std::max(big, std::max(l * 6, lv));
    c.pin[n] = 0;
  }
  if (c.crushT > .35f && big < .06f) {
    memcpy(c.d, c.set, sizeof c.d);
    for (vec3 &v : c.dv) v = {0, 0, 0};
    c.soft = false;
  }
  float move = 0;
  if (c.dent >= 0) {
    const Dent &k = gDents.d[c.dent];
    for (int n = 0; n < LN; n++) {
      vec3 e = c.d[n] - k.d[n];
      move = std::max(move, dot(e, e));
    }
  } else
    for (vec3 &d : c.d) move = std::max(move, dot(d, d) * .5f);
  if (move > .004f * .004f || (!c.soft && move > 1e-8f)) {
    c.dent = gDents.put(c.d);
    c.dentAt = gDents.puts;
    for (int w = 0; w < 4; w++) {
      float cam;
      wheelBend(c.kind, w, c.d, c.toe[w], cam);
    }
  }
}

// ---- noises, wreckage and broken parts ---------------------------------------
static void noiseAt(int sfx, vec3 p, float vol, float pitch = 1) { snd.at(sfx, p, std::min(vol, 1.2f), pitch); }

// Where a part of a car is, body frame: middle and half size. Used when it comes off.
static void partBox(int kind, int part, vec3 &c, vec3 &h) {
  const VehSpec &s = VEH[kind];
  vec3 b = s.half;
  float lo = s.cy - b.y;
  const Hull &hl = gHull[kind];
  auto top = [&](float x) {
    float u = clampf((x / b.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f);
    int i = (int)u;
    return lo + 2 * b.y * lerp(hl.top[i], hl.top[i + 1], u - i);
  };
  switch (part) {
    case VP_BUMP_F:
      c = {b.x - .08f, lo + .30f, 0};
      h = {.10f, .13f, b.z * .97f};
      break;
    case VP_BUMP_R:
      c = {-b.x + .08f, lo + .32f, 0};
      h = {.10f, .13f, b.z * .97f};
      break;
    case VP_HOOD:
      c = {b.x * .70f, top(b.x * .7f), 0};
      h = {b.x * .24f, .035f, b.z * .84f};
      break;
    case VP_TRUNK:
      c = {-b.x * .82f, top(-b.x * .82f), 0};
      h = {b.x * .15f, .035f, b.z * .82f};
      break;
    case VP_DOOR_FL:
    case VP_DOOR_FR:
    case VP_DOOR_RL:
    case VP_DOOR_RR: {
      bool r = part == VP_DOOR_FR || part == VP_DOOR_RR, back = part >= VP_DOOR_RL;
      c = {s.door.x + (back ? -1.05f : .12f), lerp(lo, top(s.door.x), .55f), r ? b.z - .03f : -b.z + .03f};
      h = {.52f, b.y * .82f, .05f};
      break;
    }
    case VP_WHEEL_FL:
    case VP_WHEEL_FR:
    case VP_WHEEL_RL:
    case VP_WHEEL_RR:
      c = wheelHub(kind, part - VP_WHEEL_FL, SUSP_REST, nullptr);
      h = {s.wheelR, s.wheelR, s.wheelW * .5f};
      break;
    case VP_LAMP_L:
    case VP_LAMP_R:
      c = {b.x - .05f, lerp(lo, top(b.x), .72f), part == VP_LAMP_R ? b.z * .74f : -b.z * .74f};
      h = {.06f, .08f, .16f};
      break;
    case VP_GLASS_F:
      c = {s.seat.x + .75f, top(0) - .28f, 0};
      h = {.25f, .22f, b.z * .7f};
      break;
    case VP_GLASS_R:
      c = {s.seat.x - 1.6f, top(0) - .28f, 0};
      h = {.25f, .2f, b.z * .7f};
      break;
    default:
      c = {s.seat.x - .2f, top(0) - .25f, part == VP_GLASS_RT ? b.z * .86f : -b.z * .86f};
      h = {.8f, .2f, .04f};
      break;
  }
}
static bool hasPart(int kind, int part) {
  if (noCabin(kind)) return false;
  if (kind == VK_CART) return part == VP_GLASS_F || part >= VP_WHEEL_FL;
  if (part == VP_DOOR_RL || part == VP_DOOR_RR)
    return kind != VK_COMPACT && kind != VK_SPORT && kind != VK_MUSCLE && kind != VK_BUS && kind != VK_TRUCK && kind != VK_VAN && !longNose(kind);
  if (kind == VK_BUS) return part != VP_HOOD && part != VP_TRUNK && part != VP_DOOR_FL && part != VP_DOOR_FR;
  if (part == VP_TRUNK || part == VP_HOOD) return kind != VK_TRUCK && kind != VK_PUMPER && !((kind == VK_VAN || longNose(kind)) && part == VP_TRUNK);
  return true;
}

// Loose pieces on the road: torn-off car parts and knocked-down street furniture.
struct Debris {
  struct Bit {
    bool on = false, still = false;
    int mesh = -1, dent = -1;
    long dentAt = 0;
    vec3 col, c, v, w, h, off;
    quat q;
    int16_t kit = 0;
    float m = 10, t = 0, rest = 0;
    bool fresh = true;
    float crushT = -1, tall = 1;  // a hedge run flat: seconds since, height before
  };
  Bit b[DEB_N];
  Rng r{606};  // c: middle, h: half size, off: from the mesh's origin to its middle
  void add(int mesh, vec3 origin, quat q, vec3 off, vec3 h, float m, vec3 v, vec3 w, vec3 col, int dent, int16_t kit = 0) {
    int k = -1;
    float worst = -1;
    for (int i = 0; i < DEB_N; i++) {
      if (!b[i].on) {
        k = i;
        break;
      }
      float q0 = b[i].t + len(b[i].c - hero.p) * .5f;
      if (q0 > worst) {
        worst = q0;
        k = i;
      }
    }
    Bit n;
    n.on = true;
    n.mesh = mesh;
    n.dent = dent;
    n.dentAt = gDents.puts;
    n.col = col;
    n.kit = kit;
    n.q = q;
    n.off = off;
    n.h = h;
    n.c = origin + qrot(q, off);
    n.v = v;
    n.w = w;
    n.m = m;
    b[k] = n;
  }
  void hedge(int id) {  // stays rooted, squashed where it stood
    const Prop q = W.props[id];
    const PropDef &d = PROPS[q.kind];
    for (Bit &o : b) o.fresh = false;
    add(DebS::fixture(q.kind), q.p, qmul(qaxis({0, 1, 0}, -q.yaw), qaxis({0, 0, 1}, atan2f(q.lean.x, d.r * q.size.x))), {0, d.h * .15f, 0}, {d.r * q.size.x, d.h * .15f, .4f}, d.mass, {0, 0, 0}, {0, 0, 0}, {q.size.x, q.size.y, 1}, -1);
    for (Bit &o : b)
      if (o.fresh) o.crushT = 0, o.tall = q.size.y;
  }
  void prop(int id, vec3 v, vec3 hitAt) {  // a fixture leaves the ground at speed v, struck at hitAt
    const Prop q = W.props[id];
    const PropDef &d = PROPS[q.kind];
    vec3 h{d.r, d.h * .5f, d.r}, off{0, d.h * .5f, 0};
    if (q.kind == PR_BENCH || q.kind == PR_SAWHORSE || q.kind == PR_HOTDOG || q.kind == PR_BIKERACK || q.kind == PR_RACK1 || q.kind == PR_RACK0 || q.kind == PR_SHELTER || q.kind == PR_SHELTER_B) h.z = d.r * .45f;
    if (q.kind == PR_LAWNSIGN || q.kind == PR_FORSALE || stretches(q.kind) || q.kind == PR_NET || q.kind == PR_BARRIER || q.kind == PR_BARRIER_OLD) h.z = .06f;
    if (q.kind >= PR_RACK && q.kind < PR_GRILLE && q.kind != PR_DINING && q.kind != PR_CAFE) h.z = d.r * .46f;
    if (stretches(q.kind)) {
      h.x *= q.size.x;
      if (q.kind == PR_FENCE_END) h.z = .3f;
    }
    if (q.kind == PR_SHUT) h.x = .06f;
    if (Kit::isBoard(q.kind)) h = {.3f, d.h * .5f, q.kind == PR_BB_FRAME ? Kit::BW * .5f : Kit::MW * .5f};
    if (q.kind == PR_SHED) {
      h = {1.9f, 1.75f, 1.5f};
      off.x = 1.95f;
    }
    if (q.kind == PR_TOLLARM) {
      h = {.1f, .5f, 1.6f};
      off.z = -1.6f;
    }
    const quat face = qaxis({0, 1, 0}, -q.yaw);
    vec3 c = q.p + qrot(face, off), arm = hitAt - c;
    vec3 ax = cross(arm, v);
    // A rack catches on its feet. The kick turns it about the base.
    if (q.kind >= PR_RACK && q.kind < PR_GRILLE && d.h > 1.3f)
      ax = cross(flat(arm) + vec3{0, d.h, 0}, v);
    float k = d.h > 2.5f ? .55f : 1.f;
    add(q.own >= 0 ? World::OWN0 + q.own : DebS::fixture(q.kind), q.p, face, off, h, d.mass, v * k, ax * (1.4f / (h.y * h.y + .15f)) * (d.h > 2.5f ? .8f : .35f) + r.dir() * (d.h > 2.5f ? .2f : 2.f), {q.size.x, q.size.y, stretches(q.kind) ? 1.f : q.size.x},
        -1, q.kind == PR_STOCK ? (int16_t)q.tag : 0);
  }
  void step(float dt) {
    for (Bit &o : b) {
      if (!o.on) continue;
      o.t += dt;
      if (o.t > 240 || len(o.c - hero.p) > 190) {
        o.on = false;
        continue;
      }
      if (o.dent >= 0 && gDents.puts - o.dentAt > DentPool::N * 2 / 5) {
        const Dent k = gDents.d[o.dent];
        o.dent = gDents.put(k.d);
        o.dentAt = gDents.puts;
      }
      if (o.crushT >= 0) {  // down under the wheels, then part of the way up again
        o.crushT += dt;
        if (o.crushT < .12f)
          o.col.y = o.tall * lerp(1.f, .3f, o.crushT / .12f);
        else
          o.mesh = DebS::fixture(PR_CRUSHED), o.c = o.c - qrot(o.q, o.off), o.off = {0, 0, 0}, o.col.y = o.tall * lerp(.55f, 1.f, 1 - expf((.12f - o.crushT) * 1.5f));
        continue;
      }
      if (o.still) continue;
      o.v.y -= CAR_G * dt;
      o.v *= 1 - .12f * dt;
      o.w *= 1 - .5f * dt;
      if (o.mesh >= 100 && o.mesh < DebS::EXTRA && o.t < 3 && o.h.z > 3 * o.h.y && o.h.z > 1.5f * o.h.x) {
        const vec3 L = qrot(o.q, {0, 0, 1}), T = cross(L, vec3{0, 1, 0});
        o.w -= T * ((L.y * 34 + dot(o.w, T) * 7) * dt / std::max(.05f, dot(T, T)));
      }
      float lw = len(o.w);
      if (lw > 24) o.w *= 24 / lw;  // a bumper tumbles about its length and turns flat, it does not go end over end
      o.c += o.v * dt;
      lw = len(o.w);
      if (lw > 1e-4f) o.q = qnorm(qmul(qaxis(o.w / lw, lw * dt), o.q));
      float I = (o.h.x * o.h.x + o.h.y * o.h.y + o.h.z * o.h.z) * .36f, lift = 0;
      int down = 0;
      vec3 n;
      vec3 c0 = o.c;
      c0.y -= std::min(o.h.x, std::min(o.h.y, o.h.z));
      if (W.collide(c0, .12f, .25f, .3f, n)) {
        o.c += vec3{c0.x - o.c.x, 0, c0.z - o.c.z};
        float vn = dot(o.v, n);
        if (vn < 0) {
          o.v -= n * (vn * 1.35f);
          if (vn < -4) noiseAt(SX_THUD, o.c, .3f, 1.3f);
        }
      }
      float gy = W.ground(o.c.x, o.c.z, o.c.y + .4f).y;
      float R = len(o.h);
      if (o.c.y - R > gy + .3f) continue;
      for (int k = 0; k < 8; k++) {
        vec3 a = qrot(o.q, {k & 1 ? o.h.x : -o.h.x, k & 2 ? o.h.y : -o.h.y, k & 4 ? o.h.z : -o.h.z}), p = o.c + a;
        float g = R > .9f ? W.ground(p.x, p.z, p.y + .5f).y : gy;
        if (p.y >= g) continue;
        down++;
        lift = std::max(lift, g - p.y);
        vec3 v = o.v + cross(o.w, a);
        if (v.y >= 0) continue;
        vec3 ra = cross(a, vec3{0, 1, 0});
        float kn = 1 / (1 + dot(ra, ra) / I), j = -v.y * (v.y < -1.2f ? 1.32f : 1) * kn;
        o.v.y += j;
        o.w += ra * (j / I);
        if (v.y < -2.2f && o.m > 6) noiseAt(o.mesh >= 100 && o.mesh < DebS::EXTRA ? SX_CLANK : SX_THUD, p, sat(-v.y / 14) * .5f, o.mesh >= 100 && o.mesh < DebS::EXTRA ? .8f : 1.2f);
        vec3 t = flat(o.v + cross(o.w, a));
        float tl = len(t);
        if (tl > .02f) {
          t = t / tl;
          vec3 rt = cross(a, t);
          float kt = 1 / (1 + dot(rt, rt) / I), f = std::min(tl * kt, .5f * j + .25f * CAR_G * dt);
          o.v -= t * f;
          o.w -= rt * (f / I);
          if (tl > 5 && o.mesh >= 100 && o.mesh < DebS::EXTRA && r.chance(.12f)) fx.sparks(p, t * tl, 2);
        }
      }
      o.c.y += lift * .6f;
      if (down && len(o.v) < .35f && len(o.w) < .6f) {
        o.rest += dt;
        o.v *= .9f;
        o.w *= .85f;
        if (o.rest > .5f) o.still = true;
      } else
        o.rest = 0;
    }
  }
  // A moving car kicks what lies in its way.
  void kick(const Shell &s) {
    float sp = len(s.c->v);
    if (sp < 1) return;
    for (Bit &o : b) {
      if (!o.on || o.crushT >= 0 || o.t < .25f || o.m > 90 || o.c.x < s.lo.x - .3f || o.c.x > s.hi.x + .3f || o.c.z < s.lo.z - .3f || o.c.z > s.hi.z + .3f ||
          o.c.y > s.hi.y + .3f || o.c.y < s.lo.y - .4f)
        continue;
      vec3 n;
      float d;
      if (!s.inside(s.local(o.c), s.turnIn(o.v - s.vel(o.c)), std::min(.3f, std::min(o.h.x, o.h.z)), n, d, true)) continue;
      n = s.X * n.x + s.Z * n.z;
      vec3 rv = o.v - s.vel(o.c);
      float vn = dot(rv, n);
      if (vn < 0) {
        o.v += n * (-vn * 1.25f) + vec3{0, std::min(3.f, -vn * .22f), 0};
        o.w += r.dir() * std::min(9.f, -vn);
        if (vn < -3) noiseAt(SX_THUD, o.c, sat(-vn / 16) * .6f, 1.25f);
      }
      o.c += n * std::min(d, .3f);
      o.still = false;
      o.rest = 0;
    }
  }
  void write(Snap &s) const {
    for (int i = 0; i < DEB_N; i++) {
      const Bit &o = b[i];
      DebS &d = s.deb[i];
      d.mesh = o.on ? (int16_t)o.mesh : (int16_t)-1;
      if (!o.on) continue;
      d.q = o.q;
      d.p = o.c - qrot(o.q, o.off);
      d.dent = (int16_t)o.dent;
      d.col = o.col;
      d.kit = o.kit;
    }
  }
};
static Debris debris;

static const char PART_KG[VP_N] = {9, 9, 16, 14, 22, 22, 20, 20, 0, 0, 0, 0, 24, 24, 24, 24, 0, 0};
// Takes a part off a vehicle: metal flies away as debris, glass and lamps burst. kick: extra speed, world frame.
static void tearOff(Vehicle &c, int part, vec3 kick) {
  if (c.broken >> part & 1 || !hasPart(c.kind, part)) return;
  c.broken |= 1u << part;
  c.loose &= ~(1u << part);
  vec3 m, h;
  partBox(c.kind, part, m, h);
  vec3 at = c.at(m + latticeAt(c.s(), c.d, m)), v = c.v + cross(c.w, at - c.cg());
  if (part >= VP_GLASS_F && part <= VP_GLASS_RT) {
    for (int i = 0; i < 3; i++) fx.shards(c.at(m + latticeAt(c.s(), c.d, m) + vec3{0, 0, h.z * (i - 1) * .6f}), v + kick * .5f, 16);
    if (c.sndT[2] <= 0) {
      noiseAt(SX_GLASS, at, .8f, debris.r.r(.92f, 1.1f));
      c.sndT[2] = .12f;
    }
    return;
  }
  if (part == VP_LAMP_L || part == VP_LAMP_R) {
    fx.shards(at, v + kick * .4f, 14);
    if (c.sndT[2] <= 0) {
      noiseAt(SX_GLASS, at, .35f, 1.35f);
      c.sndT[2] = .12f;
    }
    return;
  }
  if (const vec3 z = carArt.size[c.kind][part]; z.x > 0)
    m = carArt.mid[c.kind][part],
    h = {std::max(z.x, .03f), std::max(z.y, .03f), std::max(z.z, .03f)};  // the real shape: a bumper wraps round the corners and lies flat
  debris.add(100 + c.kind * VP_N + part, c.p, c.q, m, h, PART_KG[part], v + kick, c.w + debris.r.dir() * (2 + len(kick)), c.col, c.dent, c.kit);
}

// ---- impulses ----------------------------------------------------------------
// Solves all contacts of a tick together. Soft ones are held to the force the metal yields at, and bend it by their depth.
static void resolve(std::vector<Hit> &hits, float dt) {
  for (Hit &h : hits) {
    Shell &a = *h.a, *b = h.b;
    vec3 ra = h.p - a.G, rb = b ? h.p - b->G : vec3{0, 0, 0};
    if (h.level) {
      const float even = lerp(.75f, .30f, smooth(16, 30, dot(b->c->v - a.c->v, h.n)));
      ra.y = lerp(h.mid - a.G.y, -.08f * a.c->s().cgY, even);
      rb.y = lerp(h.mid - b->G.y, -.08f * b->c->s().cgY, even);
      if (const float dive = .16f * smooth(5, 22, dot(b->c->v - a.c->v, h.n)); dive > 0)
        ra.y -= dive * fabsf(dot(h.n, a.X)), rb.y -= dive * fabsf(dot(h.n, b->X));
    }  // bumpers, sills and crossmembers take a push over their whole height, so it goes in near the middle of mass and not at the lowest node, or the struck
       // car would be tipped over the nose of the other. At real speed it still may be, and whatever is hit on the nose lifts its tail
    const bool lid = !b && h.sol >= 0 && a.c->s().cls == VC_CAR && a.Y.y > .5f && W.sol[h.sol].y0 > a.G.y + .7f && fabsf(h.n.y) < .5f;  // the edge of a bridge catches only the top of him: sheet that tears
    if (lid) ra = ra - a.Z * (dot(ra, a.Z) * smooth(.93f, .985f, fabsf(dot(h.n, a.X))));  // straight on it catches the whole edge at once: he rears up and drops back, and is only thrown round when he comes at an angle
    vec3 rel = a.c->v + cross(a.c->w, ra) - (b ? b->c->v + cross(b->c->w, rb) : vec3{0, 0, 0});
    h.v0 = -dot(rel, h.n);
    vec3 tv = rel + h.n * h.v0;
    h.vt = len(tv);
    h.t = h.vt > .01f ? tv / h.vt : norm(cross(h.n, vec3{.31f, .2f, .93f}));
    h.an = cross(ra, h.n);
    h.at = cross(ra, h.t);
    h.ian = a.spin(h.an);
    h.iat = a.spin(h.at);
    float kn = a.im + dot(h.an, h.ian), kt = a.im + dot(h.at, h.iat);
    if (b) {
      h.bn = cross(rb, h.n);
      h.bt = cross(rb, h.t);
      h.ibn = b->spin(h.bn);
      h.ibt = b->spin(h.bt);
      kn += b->im + dot(h.bn, h.ibn);
      kt += b->im + dot(h.bt, h.ibt);
    }
    h.mn = kn > 0 ? 1 / kn : 0;
    h.mt = kt > 0 ? 1 / kt : 0;
    h.left = h.depth - .012f;
    bool ca = a.c->s().cls == VC_CAR, cb = b && b->c->s().cls == VC_CAR;
    if (h.v0 < 1.1f || !(ca || cb)) {
      h.e = h.v0 > 1 ? .12f : 0;
      h.part = b ? .5f : 1;
      continue;
    }
    float ya = ca ? a.h->yield : 1e9f, yb = cb ? b->h->yield : 1e9f;
    if (ca && cb) {
      const float A = ya, B = yb;
      if (fabsf(dot(h.n, a.Z)) > .7f) ya = std::min(A, B * 3.5f);
      if (fabsf(dot(h.n, b->Z)) > .7f) yb = std::min(B, A * 3.5f);
    }  // the flank of a bus is sheet metal too
    h.soft = true;
    h.part = b ? yb / (ya + yb) : 1;
    float full = 0, took = 0;
    const vec3 la = a.local(h.p), ma = a.turnIn(h.n), lb = b ? b->local(h.p) : la, mb = b ? b->turnIn(-h.n) : ma;
    if (ca) took += dent(*a.c, h.na, la, ma, h.depth * h.part, full);
    if (cb) took += dent(*b->c, h.nb, lb, mb, h.depth * (1 - h.part), full);
    if (ca && cb && h.depth - took > .02f) {
      took += dent(*a.c, h.na, la, ma, h.depth - took, full);
      if (h.depth - took > .02f) took += dent(*b->c, h.nb, lb, mb, h.depth - took, full);
    }  // what one of them cannot take any more the other one has to
    h.left = h.depth - took;
    if (h.left < .03f)
      h.cap = std::min(ya, yb) * (lid ? .35f : 1.f) * dt * h.wide * (b ? ca && cb ? .62f : .24f : 1) * (1 + 2.6f * full * full);
    else
      h.e = .08f;
  }
  int n = (int)hits.size();
  for (int it = 0; it < 10; it++)
    for (int q = 0; q < n; q++) {
      Hit &h = hits[it & 1 ? n - 1 - q : q];
      Vehicle &a = *h.a->c, *b = h.b ? h.b->c : nullptr;
      float vn = dot(a.v, h.n) + dot(a.w, h.an), ima = h.a->im, imb = b ? h.b->im : 0;
      if (b) vn -= dot(b->v, h.n) + dot(b->w, h.bn);
      float j = clampf(h.jn + (h.e * h.v0 - vn) * h.mn * .8f, 0, h.cap), d = j - h.jn;
      h.jn = j;
      a.v += h.n * (d * ima);
      a.w += h.ian * d;
      if (b) {
        b->v -= h.n * (d * imb);
        b->w -= h.ibn * d;
      }
      float vt = dot(a.v, h.t) + dot(a.w, h.at);
      if (b) vt -= dot(b->v, h.t) + dot(b->w, h.bt);
      float mx = h.grip * h.jn;
      j = clampf(h.jt - vt * h.mt * .8f, -mx, mx);
      d = j - h.jt;
      h.jt = j;
      a.v += h.t * (d * ima);
      a.w += h.iat * d;
      if (b) {
        b->v -= h.t * (d * imb);
        b->w -= h.ibt * d;
      }
    }
  for (Hit &h : hits)
    if (h.jn > 0) {
      Shell &a = *h.a, *b = h.b;
      float v1 = -(dot(a.c->v, h.n) + dot(a.c->w, h.an) - (b ? dot(b->c->v, h.n) + dot(b->c->w, h.bn) : 0)),
            e = h.v0 > 1.6f ? h.jn * std::max(0.f, h.v0 + v1) * .5f : 0;
      a.work += e * h.part * a.im;
      if (b) b->work += e * (1 - h.part) * b->im;
      for (Shell *s : {h.a, h.b})
        if (s) {
          const vec3 l = s->local(h.p);
          s->l0 = {std::min(s->l0.x, l.x), std::min(s->l0.y, l.y), std::min(s->l0.z, l.z)};
          s->l1 = {std::max(s->l1.x, l.x), std::max(s->l1.y, l.y), std::max(s->l1.z, l.z)};
          if (h.v0 > s->bang) {
            s->bang = h.v0;
            s->at = h.p;
            s->away = s == h.a ? h.n : -h.n;
            s->foe = s == h.a ? (b ? b->c->id : -1) : a.c->id;
          }
          if (h.vt > 2.2f && h.vt > s->slide) {
            s->slide = h.vt;
            s->slideP = h.p;
            s->slideV = h.t * (s == h.a ? h.vt : -h.vt);
          }
        }
    }
  for (Hit &h : hits)
    if (h.b && h.left > .45f) h.a->deep = h.b->deep = true;  // one inside the other: only a car put down on top of another gets there
  for (int it = 0; it < 3; it++)
    for (Hit &h : hits) {
      float im = h.a->im + (h.b ? h.b->im : 0), d = h.left - dot(h.a->move - (h.b ? h.b->move : vec3{0, 0, 0}), h.n);
      if (d <= 0 || im <= 0) continue;
      d = std::min(d * .45f, .22f) / im;
      h.a->move += h.n * (d * h.a->im);
      if (h.b) h.b->move -= h.n * (d * h.b->im);
    }
}

// Speed at which each kind of street furniture gives way to a 1700 kg car; a lighter thing needs more.
static bool gives(int kind, float v, float m, float *lim = nullptr) {
  static const float need[] = {5,  6,    4,    3,   1.4f, .7f, 3, 1.6f, 0,    .8f,  2.5f, 7,  7,  7,    7.5f, 5.5f,
                               99, 2.6f, 2.2f, .4f, .2f,  2,   6, 4.5f, 1.4f, 1.4f, 1.4f, 6,  99, 2.4f, 3,  .3f, 1.6f,
                               4.5f, 4.5f, 6,  6,    8,    8,   28, 28,   28,   28,  28,  99, 99, 99, 99, 1.6f, 1.4f, 2.4f, 2.4f, 2.8f, 2.6f, 1, 3.2f, 4, 12, 12, 1.6f, 1.6f, 2.6f, 2.6f, 1, 2.8f, .4f, 6, 5,
                               7.5f, 12, 12, 13, 13, 28, 5, 4, 7, .4f, 1.6f, 1.6f, 1.6f, 1.6f, 1.4f, .5f, .5f, 1.6f, 11, 12, 9, 26, 99, 99, .2f, .2f, .2f, .2f, .3f, 3, 18, .4f, .7f, .7f, 1.7f, 1.2f, 1, .6f, 2, 1, 2.3f, 1.4f, 1, .9f, 1, .6f, 99, 99, 99,
                               2, 3, 1.4f, 2.4f,
                               2, 2, 2.2f, 1.7f, 2.5f, 1.7f, 2.4f, 1, 2,
                               2.4f, 2.4f, 2.8f, 2, 2.8f, 2, 3, 1.4f, 2.4f,
                               2.4f, 2.4f, 2.8f, 2, 2.8f, 2, 3, 1.4f, 2.4f, 99, 99};
  static_assert(sizeof need / sizeof *need == PR_COUNT, "one per kind of prop");
  float l = need[kind] * sqrtf(1700 / m);
  if (m > 20000) l = std::min(l, .02f);  // a tank leans on it until it goes
  if (kind == PR_LEDGE && m < 5000) l = 1e6f;  // stone set in the ground: a bus or a truck, never a car
  if (lim) *lim = l;
  return PROPS[kind].mass > 0 && v >= l;
}
// A fixture is hit at `at` with closing speed v by something moving at vc, n pointing back at it: it flies off, with its noise, water and glass.
struct Leak {
  vec3 p;
  float t;
  int by;
};
static std::vector<Leak> gLeaks;  // broken petrol pumps: a jet of fire, then the big one, then it burns for a while
static std::vector<int> gFell;  // props this player has knocked over since net.h looked last
// Match cable ends as Wires::gone does, only on the fall that could earn the stamp.
static bool wiredPole(vec3 p) {
  const auto foot = [p](vec2 a) { return fabsf(p.x - a.x) < .3f && fabsf(p.z - a.y) < .3f; };
  for (const auto &t : W.tile)
    if (t->state == Tile::LIVE)
      for (const Kit::Cable &l : t->cable)
        if (!l.can && (foot(l.a) || (!l.house && foot(l.b)))) return true;
  return false;
}
static void topple(int pi, vec3 at, vec3 n, float v, vec3 vc, int by) {
  const Prop q = W.props[pi];
  const PropDef &d = PROPS[q.kind];
  const bool heavy = d.mass > 50;
  if (by == DR_PLAYER && !q.broken && gFell.size() < 400) gFell.push_back(pi);
  if (stamps.live && by == DR_PLAYER && !q.broken && (isPole(q.kind) || World::isLamp(q.kind) || isSignal(q.kind))) {
    stamps.book.poles++;
    if (!stamps.has(Stamps::POLE) && wiredPole(q.p)) stamps.earn(Stamps::POLE);
  }
  W.breakProp(pi);
  holes.fell(q.p);
  if (gTown.outside(q.p) > EdgeAt::GO0 + 150) return;  // only its lines were left, see edge.h
  if (q.kind == PR_DISPLAY) {
    fx.shards(q.p + vec3{0, 1.6f, 0}, vc * .4f, 42);
    noiseAt(SX_GLASS, at, .85f, debris.r.r(.92f, 1.1f));
    gEvents.push(EV_PROP, at, v, pi, by);
    return;
  }
  if (q.kind == PR_LEDGE) {
    Rng &r = debris.r;
    const bool tall = q.tall();
    const vec3 along = yawDir(q.yaw), go = flat(vc) * .35f + flat(n) * (-v * .15f);
    for (int i = 0; i < (tall ? 22 : 6); i++) {
      const vec3 p = q.p + along * (tall ? r.r(-1.8f, 1.8f) : r.r(-1.1f, 1.1f)) + vec3{0, r.r(.25f, tall ? 2.1f : .5f), 0};
      debris.add(PR_BRICKS, p, quat(), {0, .15f, 0}, {.24f, .14f, .11f}, 40, go * r.r(.5f, 1.4f) + vec3{r.r(-1, 1), r.r(.6f, 2.4f), r.r(-1, 1)}, r.dir() * 5.f, {1, 1, 1}, -1);
      fx.dust(p, go * .5f + vec3{0, .5f, 0}, 1.2f);
    }
    holes.crumbled(q);
    gEvents.push(EV_PROP, at, v, pi, by);
    noiseAt(SX_CRASH, q.p, .55f + .35f * sat(v / 12), .72f);
    return;
  }
  if (q.kind == PR_FENCE_END) {
    debris.hedge(pi);
    Rng &r = debris.r;
    for (int i = 0; i < 4; i++)
      fx.burst(at + yawDir(q.yaw) * r.r(-.8f, .8f) + vec3{0, r.r(-.1f, .5f), 0}, vc * .35f + vec3{0, 1.6f, 0}, 7 + (int)std::min(12.f, v), 2.2f + v * .12f, vec3{.036f, .067f, .023f} * r.r(.8f, 1.6f), 1, .06f, Fx::LEAF, 2.2f, 2.4f);
    noiseAt(SX_STEP_LEAVES, at, std::min(1.f, .5f + v * .04f), .7f);
    noiseAt(SX_STEP_LEAVES, at, std::min(1.f, .4f + v * .04f), .5f);
    gEvents.push(EV_PROP, at, v, pi, by);
    return;
  }
  debris.prop(pi, vc * .85f + n * (-v * .35f) + vec3{0, clampf(v * .16f, .5f, 3.2f), 0}, at);
  gEvents.push(EV_PROP, at, v, pi, by);
  noiseAt(heavy ? SX_CRASH : SX_THUD, at, sat(v / 16) * (heavy ? .8f : .6f), heavy ? 1.25f : 1.15f);
  if (v > 5 && d.mass > 25) fx.sparks(at, vc * .5f, 10);
  if (q.kind == PR_HYDRANT) fx.geyser(q.p);
  if (q.kind == PR_PUMP) gLeaks.push_back({q.p, debris.r.r(-.5f, .2f), by});
  if (q.kind == PR_PHONE || q.kind == PR_NEWSBOX || (q.kind >= PR_NEWS2 && q.kind <= PR_NEWS4) || q.kind == PR_CART) fx.shards(at, vc * .4f, 14);
  if (q.kind == PR_LAMP || q.kind == PR_LAMP2 || q.kind == PR_LAMPG || q.kind == PR_LOTLIGHT || q.kind == PR_POSTTOP || isPole(q.kind) || q.kind == PR_BB_DIGITAL || q.kind == PR_SIGNAL || q.kind == PR_SIGNAL_B || q.kind == PR_SIGPOLE) fx.sparks(q.p + vec3{0, d.h * .7f, 0}, vc * .2f, 16);
}
// A panel of a noise wall takes one heavy blow, a shell or a tank, and falls at the second. True when it fell.
static bool bash(int pi, vec3 at, vec3 n, float v, vec3 vc, int by) {
  static float when = -9;
  static vec3 gap;
  Prop &q = W.props[pi];
  if (q.broken) return false;
  const bool wide = gTime >= when && gTime - when < 1.5f && len(flat(at - gap)) < 5;  // a tank is wider than a panel: what it touches beside the gap goes with it
  if (!q.hurt && !wide) {
    W.tear(pi);
    Rng &r = debris.r;
    for (int i = 0; i < 9; i++) {
      const vec3 p = at + yawDir(q.yaw) * r.r(-.8f, .8f) + n * .3f + vec3{0, r.r(-.2f, .8f), 0};
      debris.add(PR_BRICKS, p, quat(), {0, .15f, 0}, {.24f, .14f, .11f}, 40, n * r.r(.5f, 3.5f) + vec3{r.r(-1, 1), r.r(.6f, 3), r.r(-1, 1)}, r.dir() * 5.f, {1, 1, 1}, -1);
      if (i < 5) fx.dust(p, n * 1.2f + vec3{0, .5f, 0}, 1.4f);
    }
    noiseAt(SX_CRASH, at, .7f, .7f);
    return false;
  }
  if (!wide && gTime - q.hurtAt < .5f) return false;  // still the same blow
  topple(pi, at, n, v, vc, by);
  when = gTime, gap = q.p;
  return true;
}
// Feet, boards and bicycle wheels kick traffic cones over.
static void kickCones(vec3 p, vec3 v, int by) {
  if (dot(v, v) < 1) return;
  int hit = -1;
  W.near(p.x, p.z, .3f, [&](int, const Solid &s) {
    if (!W.cone(s) || fabsf(s.y0 - p.y) > .5f) return false;
    vec3 d = vec3{s.cx, p.y, s.cz} - p;
    if (dot(d, d) > .16f || dot(d, v) < 0) return false;
    hit = s.prop;
    return true;
  });
  if (hit >= 0) topple(hit, W.props[hit].p + vec3{0, .35f, 0}, norm(v) * -1.f, std::min(6.f, len(v)), v, by);
}
// Street furniture gives way when it is hit hard enough, and costs speed by its weight.
bool Contacts::knock(Shell &s, int id, int from) {
  int pi = W.sol[id].prop;
  const Prop &q = W.props[pi];
  const PropDef &d = PROPS[q.kind];
  if (q.broken) return false;
  float v = 0, lim;
  int b = from;
  for (int i = from; i < (int)hit.size(); i++) {
    float x = -dot(s.vel(hit[i].p), hit[i].n);
    if (x > v) {
      v = x;
      b = i;
    }
  }
  const float m = s.c->s().mass;
  if (q.tall()) {
    if (m < 5000 || v < (m > 20000 ? 1.2f : 7.f)) return false;  // a truck at speed can, a car never
    const Hit h = hit[b];
    if (!bash(pi, h.p, h.n, v, s.vel(h.p), cars.culprit(*s.c))) return false;
    s.push(h.p, h.n * (m * v * .15f));
    return true;
  }
  if (!gives(q.kind, v, m, &lim)) return false;
  Hit h = hit[b];
  vec3 vc = s.vel(h.p);
  s.push(h.p, h.n * (v * d.mass * m / (d.mass + m) * .9f + m * lim * .22f));
  float full = 0;
  const bool soft = q.kind == PR_FENCE_END;  // twigs: they brake, they do not dent
  if (!soft && v > 4 && s.c->s().cls == VC_CAR && d.mass > 12) dent(*s.c, h.na, s.local(h.p), s.turnIn(h.n), clampf(v * d.mass / m * .30f, .02f, .22f), full);
  if (!soft) s.work += v * v * .5f * d.mass / m;
  if (!soft && d.mass > 12 && v > s.bang) {
    s.bang = std::min(v, 3 + v * d.mass / 200);
    s.at = h.p;
    s.away = h.n;
  }
  topple(pi, h.p, h.n, v, vc, cars.culprit(*s.c));
  return true;
}
// What stands on playgrounds falls when something goes off as near as R.
static void raked(vec3 at, float R, int by) {
  std::set<int> hit;
  W.near(at.x, at.z, R, [&](int, const Solid &q) {
    if (q.house >= 0 && q.y0 < at.y + 4 && q.yb > at.y - 4 && Wrecks::piece(q.house)) hit.insert(q.house);
    return false;
  });
  for (int id : hit) batter(id, at, norm(flat(Wrecks::piece(id)->p - at) + vec3{.01f, .3f, 0}), 0, 0, 1000, by);
}
// A blow to a building at p on its wall, n out of it. True when that brought it down.
static bool batter(int house, vec3 p, vec3 n, float w, float h, float power, int by) {
  bool down = false;
  const bool new_ = gWrecks.strike(house, p, w, h, power, down);
  if (!new_ && w > 0 && !Wrecks::piece(house) && Wrecks::shell(Wrecks::house(house)) && !gWrecks.of(house).down) {  // chips tell that it does something
    for (int i = 0; i < 5; i++) debris.add(PR_BRICKS, p + n * .3f + vec3{0, debris.r.r(.3f, 1) * h, 0}, quat(), {0, .15f, 0}, {.24f, .14f, .11f}, 40, n * debris.r.r(1, 6) + vec3{0, debris.r.r(1, 4), 0}, debris.r.dir() * 5.f, {1, 1, 1}, -1);
    fx.dust(p + vec3{0, h * .5f, 0}, n * 2.f, 1.6f), noiseAt(SX_CRASH, p, .9f, .6f);
  }
  if (!new_) return false;
  gWrecks.news.insert(house);
  W.changed(house, down);
  holes.struck(house);
  Rng &r = debris.r;
  if (const auto *k = Wrecks::piece(house)) {
    if (k->stone) {
      const vec3 at = k->p + vec3{0, .68f, 0};
      fx.burst(at, {0, 1, 0}, 36, 3.2f, {.43f, .42f, .39f}, 1, .056f, Fx::DROP, 9.8f, .9f);
      fx.burst(at, {0, .6f, 0}, 12, 2.6f, {.52f, .34f, .15f}, 1, .032f, Fx::DROP, 9.8f, .75f);
      fx.dust(at, {0, .6f, 0}, 1.5f);
      noiseAt(SX_CRASH, at, 1, .75f);
      return true;
    }
    for (int i = 0; i < 9; i++) {
      const vec3 d = r.dir(), at = k->p + vec3{d.x * k->r * .7f, r.r(.4f, 1.8f), d.z * k->r * .7f};
      static const vec3 hue[] = {{.25f, .55f, .62f}, {.85f, .72f, .45f}, {.30f, .38f, .50f}, {.55f, .35f, .25f}};
      debris.add(PR_BRICKS, at, qaxis(norm(d), r.r(0, 6)), {0, .15f, 0}, {.24f, .14f, .11f}, 8, n * r.r(1, 5) + vec3{d.x * 4, r.r(2, 7), d.z * 4}, r.dir() * 9.f, hue[i & 3], -1);
      if (i < 5) fx.dust(at, d * 1.5f + n * 1.5f, 1.3f), fx.sparks(at, vec3{d.x, 1.5f, d.z} * 3.f, 4);
    }
    noiseAt(SX_CRASH, k->p + vec3{0, 1, 0}, 1, .75f);
    return true;
  }
  const TownHouse &q = Wrecks::house(house);
  if (down) {
    vec2 c{0, 0};
    for (vec2 v : q.p) c = c + v * (1.f / q.p.size());
    for (size_t i = 0; i < q.p.size(); i++)
      for (float k : {.25f, .75f}) {
        const vec2 e = q.p[i] + (q.p[(i + 1) % q.p.size()] - q.p[i]) * k, o = e - c;
        const float l = std::max(1.f, len(o));
        const vec3 out{o.x / l, 0, o.y / l};
        for (float y : {.6f, .5f * q.H}) fx.dust({e.x, q.base + y, e.y}, out * r.r(2, 5) + vec3{0, r.r(.2f, 1.2f), 0}, 2.2f);
        fx.smoke({e.x, q.base + q.H * .5f, e.y}, out * 1.5f + vec3{0, .8f, 0}, 3.2f, .25f, 4);
      }
    fx.smoke({c.x, q.base + q.H * .6f, c.y}, {0, 1, 0}, 4.5f, .25f, 5);
    noiseAt(SX_BOOM, p, 1, .62f);
    gEvents.push(EV_EXPLODE, p, 1, -1, by);
    if (q.kind == TB_CANOPY) {  // onto the pumps
      std::vector<int> under;
      W.near(c.x, c.y, 17, [&](int, const Solid &s) {
        if (s.prop >= 0 && !W.props[s.prop].broken && W.props[s.prop].kind == PR_PUMP) under.push_back(s.prop);
        return false;
      });
      for (int i : under)
        if (!W.props[i].broken) topple(i, W.props[i].p + vec3{0, 1.7f, 0}, {.1f, 0, 0}, 3, {0, 0, 0}, by);
    }
  } else
    noiseAt(SX_CRASH, p, .9f, .6f);
  for (int i = 0; i < (down ? 9 : 5); i++)
    debris.add(PR_BRICKS, p + vec3{r.r(-1, 1) * w * .4f, r.r(.3f, 1) * h, r.r(-1, 1) * w * .4f} + n * .3f, quat(), {0, .15f, 0}, {.24f, .14f, .11f}, 40,
               n * r.r(1, 6) + vec3{r.r(-2, 2), r.r(1, 4), r.r(-2, 2)}, r.dir() * 5.f, {1, 1, 1}, -1);
  for (int i = 0; i < 4; i++) fx.dust(p + vec3{0, h * i * .25f, 0}, n * r.r(1, 4), 1.4f);
  return down;
}
bool Contacts::breach(Shell &s, int id, int from) {
  Vehicle &c = *s.c;
  const float m = c.s().mass;
  const int house = W.sol[id].house;
  const auto *piece = Wrecks::piece(house);
  if (piece && piece->stone) return false;  // only tracks can crush it
  if (m < 5000 && !(piece && piece->light && m > 600)) return false;
  float v = 0;
  int b = -1;
  for (int i = from; i < (int)hit.size(); i++)
    if (const float x = -dot(s.vel(hit[i].p), hit[i].n); fabsf(hit[i].n.y) < .5f && (b < 0 || x > v)) v = x, b = i;
  if (b < 0) return false;
  const Hit h = hit[b];
  const bool tank = c.kind == VK_TANK;
  float power, w, tall;
  if (piece) power = tank ? 1000 : (v - 5) * 2.2f, w = tall = 0;
  else if (tank && v < 2) {  // leaning on it
    if (fabsf(c.in.thr) < .3f) return false;
    power = .12f, w = tall = 0;
  } else if (gTime - gWrecks.of(house).at < .25f)
    return false;
  else if (tank)
    power = v * 8, w = 3.2f, tall = 2.9f;
  else if (v > 6)
    power = (v - 5) * 2.2f, w = std::min(2.6f, 1.2f + v * .09f), tall = std::min(2.4f, 1.1f + v * .08f);
  else
    return false;
  const vec3 n = norm(flat(h.n));
  if (!batter(house, {h.p.x, s.O.y, h.p.z}, n, w, tall, power, cars.culprit(c))) return false;
  c.v *= piece ? tank ? .95f : .7f : tank ? .8f : .4f;
  return true;
}

// ---- driving -----------------------------------------------------------------
static float surfaceGrip(int sf) {
  switch (sf) {
    case SF_GRASS:
      return .62f;
    case SF_DIRT:
      return .66f;
    case SF_WOOD:
      return .85f;
    case SF_METAL:
      return .82f;
    case SF_BRICK:
      return .95f;
    case SF_WATER:  // stones and mud on the bed of a creek
      return .42f;
    case SF_ICE:
      return .13f;
    default:
      return 1;
  }
}
// What the ground takes from a rolling wheel, as a share of the load on it, over what a road takes: lawns and gravel give way under it. Used by every wheel but the skateboard's.
// Under snow only Snow::Feel::drag counts. kg: tracks and many wheels spread the weight.
static float surfaceDrag(int sf, float kg) {
  if (Snow::lies()) return 0;
  const float wet = sat(gEnv.wet), k = (kg > 25000 ? .15f : kg < 150 ? .9f : 1.f) * (sim.on ? 1 : .5f);
  return k * (sf == SF_GRASS ? lerp(.07f, .08f, wet) : sf == SF_DIRT ? lerp(.035f, .05f, wet) : sf == SF_WATER ? .13f : sf == SF_BRICK || sf == SF_WOOD ? .004f : 0);
}
// Height of the ground under a wheel: the tyre is round, so it meets a kerb a little early and climbs it.
static Ground underWheel(vec3 p, vec3 dir, float r, float yMax, float *mid = nullptr) {
  Ground g = W.ground(p.x, p.z, yMax);
  if (mid) *mid = g.y;
  g.y += gCross.up(p.x, p.z) + gTies.up({p.x, g.y, p.z});
  for (float q : {.66f, -.66f}) {
    Ground a = W.ground(p.x + dir.x * r * q, p.z + dir.z * r * q, yMax);
    a.y -= r * .249f;
    if (a.y > g.y) g.y = a.y;
  }
  return g;
}
// A wall under a track of the tank: what the wheel at p, d ahead along the track, is lifted to. The end of the track meets it first, then the whole length of it lies on
// the wall until the middle is over; there he tips.
static float overWall(vec3 p, vec3 dir, vec3 in, bool front, float y) {  // in: from there to the middle of the hull, whose belly is .44 m up
  const float half = VEH[VK_TANK].axF, END = 1.3f, FULL = .35f;
  const vec3 f = norm(flat(dir)), mid = p - f * (front ? half : -half);
  W.near(mid.x, mid.z, half + END + .5f, [&](int, const Solid &q) {
    if (!lowWall(q, p.y)) return false;
    for (float d = -half - END; d <= half + END; d += .12f) {
      const float out = front ? d : -d, k = out > 0 ? (END - out) / (END - FULL) : (half + END - FULL + out) / (END - FULL);
      if (k <= 0) continue;
      for (float under : {0.f, .44f}) {
        const vec3 a = p + f * d + (under > 0 ? in : vec3{0, 0, 0});
        float u, v;
        if (!q.local(a.x, a.z, u, v)) continue;
        const float up = q.top(clampf(u, -q.hx, q.hx)) - terrainY(a.x, a.z, p.y) - under;
        if (up > 0) y = std::max(y, terrainY(p.x, p.z, p.y) + up * std::min(1.f, k));
      }
    }
    return false;
  });
  return y;
}
// Ground as a round tyre finds it: how far up the lowest point of the wheel at `hub` is pushed. onWall: by a wall low enough to be driven over.
static float underTyre(vec3 hub, vec3 dir, float R, float yMax, bool *onWall = nullptr) {
  float y = -1e9f;
  for (int i = -6; i <= 6; i++) {
    const float d = R * .98f * i / 6;
    const vec3 p = hub + dir * d;
    const Ground g = W.ground(p.x, p.z, yMax);
    if (const float h = g.y + gCross.up(p.x, p.z) - (R - sqrtf(R * R - d * d)); h > y) {
      y = h;
      if (onWall) *onWall = g.id >= 0 && lowWall(W.sol[g.id], p.y, climbs(VK_LAV));
    }
  }
  return y;
}
// Four sprung wheels in a row share the load of one side: the line on which they balance, given at the outer two, whose contact points carry the body for all.
static void fourInLine(const float *y, float T, float &front, float &back) {
  const float droop = SUSP_REST * T;
  float A = 0, B = 0, M = 0;
  for (int i = 0; i < 4; i++) A += y[i] * .25f, M += LAV_AX[i];
  for (int n = 0; n < 10; n++) {
    float F = -4, Q = -M, k0 = 1e-3f, k1 = 0, k2 = 1e-3f;
    for (int i = 0; i < 4; i++) {
      const float x = LAV_AX[i], d = y[i] - (A + B * x);  // up from where it stands at rest
      float f = 0, k = 0;
      if (d > -droop) f = 1 + d / droop, k = 1 / droop;
      if (d > LAV_BUMP) f += (d - LAV_BUMP) * 8 / droop, k += 8 / droop;
      F += f, Q += f * x, k0 += k, k1 += k * x, k2 += k * x * x;
    }
    const float det = k0 * k2 - k1 * k1;
    if (fabsf(F) + fabsf(Q) < .01f || det < 1e-6f) break;
    A += clampf((F * k2 - Q * k1) / det, -.3f, .3f), B += clampf((Q * k0 - F * k1) / det, -.2f, .2f);
  }
  front = A + B * LAV_AX[0], back = A + B * LAV_AX[3];
}
static float gearTop(const VehSpec &s, const Feel &f, int g) {
  if (f.gears < 2) return s.vmax * 1.05f;
  return s.vmax * 1.05f * powf(.27f, (float)(f.gears - g) / (f.gears - 1));
}  // speed at the red line in gear g
static std::vector<int> gBoom;  // aircraft that hit something for good: they go up in the next tick
// What the air does to a plane or helicopter, and the pilot's hands. in.lean: 1 pulls up or climbs, -1 the other way.
// aim: throttle of the plane. tilt: how fast rotor or propeller turns, 0 .. 1. run[0]: its angle.
static void aero(Shell &b, float G_, bool dead, float dt) {
  Vehicle &c = *b.c;
  const bool heli = c.kind == VK_HELI, alive = !dead && c.driver >= 0 && c.fuel > 0, ground = c.contact[0] || c.contact[1] || c.contact[2] || c.contact[3];
  const vec3 up{0, 1, 0};
  float &rot = c.tilt;
  rot = clampf(rot + ((alive ? 1.f : 0.f) - rot > 0 ? dt * (heli ? .22f : .9f) : -dt * (heli ? .10f : .5f)), 0, 1);
  c.run[0] = fmodf(c.run[0] + (heli ? 33 : 71) * rot * dt, 1000 * TAU);
  const float V = len(c.v), pitch = asinf(clampf(b.X.y, -1, 1)), bank = asinf(clampf(-b.Z.y, -1, 1)), lean = alive ? c.in.lean : 0;
  float steer = alive ? c.in.steer : 0;
  bool away = c.p.x < MAP_X0 + 350 || c.p.x > MAP_X1 - 350 || c.p.z < MAP_Z0 + 350 || c.p.z > MAP_Z1 - 350;  // there is no land beyond: round and back
  if (gTown.on) {  // a city pack ends in a sight of its own: he comes to see it first, and still gets round before the last line however fast he is
    const float d = gTown.outside(c.p);
    const vec3 n = d > 0 ? vec3{c.p.x - clampf(c.p.x, gTown.x0, gTown.x1), 0, c.p.z - clampf(c.p.z, gTown.z0, gTown.z1)} / d
                         : std::min(c.p.x - gTown.x0, gTown.x1 - c.p.x) < std::min(c.p.z - gTown.z0, gTown.z1 - c.p.z) ? vec3{c.p.x * 2 > gTown.x0 + gTown.x1 ? 1.f : -1.f, 0, 0} : vec3{0, 0, c.p.z * 2 > gTown.z0 + gTown.z1 ? 1.f : -1.f};
    const float to = d > 0 ? EdgeAt::END - 30 - d : EdgeAt::END - 30 + std::min({c.p.x - gTown.x0, gTown.x1 - c.p.x, c.p.z - gTown.z0, gTown.z1 - c.p.z}), h = len(flat(c.v)), o = dot(c.v, n);
    away = heli ? to < 230 : o > 0 && to < h * h / (G_ * tanf(h < PLANE_STALL * .9f ? .3f : .85f)) * (1 - sqrtf(std::max(0.f, 1 - o * o / std::max(1.f, h * h)))) + o * 1.8f;
  }
  if (alive && !ground && away) {
    const float home = wrapPi(atan2f((MAP_Z0 + MAP_Z1) * .5f - c.p.z, (MAP_X0 + MAP_X1) * .5f - c.p.x) - atan2f(b.X.z, b.X.x));
    if (fabsf(home) > .5f) {
      steer = sgn(home);
      if (c.driver == DR_PLAYER) gDash.hint("The city ends here. Turning back.", .3f);
    }
  }
  const auto hands = [&](float tp, float tb, float turn, float quick, float hold) {  // nose and bank he wants, how fast he turns to the right
    const vec3 want = b.Z * clampf((tp - pitch) * quick, -1.2f, 1.2f) + b.X * clampf((tb - bank) * quick, -1.6f, 1.6f) - up * turn;
    c.w += (want - c.w) * std::min(1.f, hold * dt);
  };
  if (heli) {
    const float pw = smooth(.55f, 1, rot), go = alive ? c.in.thr - c.in.brk * (dot(c.v, b.X) > 0 ? 1.f : -1.f) : 0, fw = dot(c.v, norm(flat(b.X) + vec3{1e-4f, 0, 0}));
    c.rpm = 380 * rot;
    c.in.hand = true;  // skids do not roll
    if (ground && lean <= 0) return;
    const float high = c.p.y - terrainY(c.p.x, c.p.z), vy = lean > 0 ? 8.f * smooth(700, 500, high) : lean < 0 ? -6.f * (high < 6 ? .4f : 1.f) : 0;
    const float lift = pw * clampf((G_ + clampf((vy - c.v.y) * 1.8f, -6, 7)) / std::max(.6f, b.Y.y), 0, 1.9f * G_);
    c.v += b.Y * (lift * dt);
    c.v -= flat(c.v) * (.062f * dt) + b.Z * (dot(c.v, b.Z) * .6f * pw * dt);
    if (pw > .05f) hands(go ? -go * .38f : clampf(fw * .03f, -.22f, .25f), steer * .34f * sat(V / 14), steer * lerp(1.3f, .75f, sat(V / 30)), 3, 5 * pw);
  } else {
    float &thr = c.aim;
    const bool slow = c.in.brk > 0 || c.in.thr < 0;
    thr = !alive ? 0 : clampf(thr + (c.in.thr > 0 ? .6f : slow ? -.8f : 0) * dt, 0, 1);
    c.thr = thr;
    c.rpm = rot * (700 + 1900 * thr);
    const float vx = std::max(0.f, dot(c.v, b.X)), q = vx * vx / (PLANE_STALL * PLANE_STALL), aoa = atan2f(-dot(c.v, b.Y), std::max(vx, 1.f)),
                cl = aoa < .28f ? clampf(.40f + 4.3f * aoa, -.8f, 1.6f) : lerp(1.6f, .5f, sat((aoa - .28f) / .2f));
    if (V > .5f) c.v += cross(b.Z, c.v / V) * (clampf(G_ * q * cl / 1.6f, -2 * G_, 3.5f * G_) * dt);
    c.v += b.X * (3.5f * rot * thr * (1 - vx / 88) * dt);
    c.v -= c.v * (std::min(.5f, V * 2.3e-4f + .02f * G_ * cl * cl * q / std::max(V, 8.f)) * dt);
    c.v -= b.Z * (dot(c.v, b.Z) * std::min(1.f, .5f * q * dt));
    const float au = sat(q * .9f);
    if (ground) {
      if (lean > 0 && vx > PLANE_STALL * .8f && pitch < .2f) c.w += b.Z * (3.2f * au * dt);
    } else {
      const bool stall = aoa > .29f || q < .75f;
      const float need = (1.6f / std::max(.5f, q * cosf(bank)) - .40f) / 4.3f;  // what keeps it level at this speed
      const float tp = stall ? -.30f : clampf(need, -.08f, .24f) + (lean ? lean * .26f : clampf(-c.v.y * .035f, -.16f, .16f)), tb = steer * (stall ? .3f : .85f);
      hands(tp, tb, G_ * tanf(clampf(bank, -1.1f, 1.1f)) / std::max(vx, 22.f), 2.2f, 4 * au);
    }
  }
  if ((V > 4 || (heli && rot > .5f)) && !c.wrecked) {  // wing tips and blades reach far out
    static const vec3 W_[] = {{0, WING_Y, WING_TIP - .3f}, {0, WING_Y, -WING_TIP + .3f}}, H_[] = {{ROTOR_R, 3, 0}, {0, 3, ROTOR_R}, {0, 3, -ROTOR_R}};
    for (const vec3 *w = heli ? H_ : W_, *e = w + (heli ? 3 : 2); w < e; w++) {
      vec3 p = b.world(*w), n;
      const vec3 was = p;
      if (p.y < terrainY(p.x, p.z, p.y) || W.collide(p, .15f, .1f, .2f, n)) {
        if (V > 9 || (heli && rot > .5f && !ground)) return gBoom.push_back(c.id);
        c.v *= 1 - 6 * dt;
        c.health = std::max(0.f, c.health - .15f * dt * V);
        (void)was;
      }
    }
  }
}
// Suspension, tyres, engine and steering of a car for one tick: changes its velocity and spin.
static void driveCar(Shell &b, float dt) {
  Vehicle &c = *b.c;
  const VehSpec &s = c.s();
  Feel f = FEEL[c.kind];
  const bool his = sim.drives(c.driver), race = c.kind == VK_STOCK, real = his || race;  // everybody on the speedway has the same car to drive
  const float G_ = real ? 9.81f : CAR_G;  // everybody else keeps the planted feel the traffic is tuned for
  const float m = s.mass, sp = dot(c.v, b.X), side = dot(c.v, b.Z), a = fabsf(sp), T = suspTravel(c.kind);
  bool dead = c.wrecked || c.health <= 0 || c.wetT > 1.5f;
  vec3 up{0, 1, 0};
  const bool wing = flies(c.kind), towed = c.kind == VK_TRAILER && cars.mate(c), legs = c.kind == VK_TRAILER && !towed;
  float thr = dead || wing || c.pushed ? 0 : c.in.thr, brk = c.in.brk;
  const bool stick = !wing && sim.sticks(c.driver);
  if (stick) f.gears = std::min(f.gears, 7);  // as many as there are places for a lever
  float hold_ = 1;  // of the clutch
  if (stick) {
    const int g = sim.engage(sp, f.gears, c.shiftT, dt, [&](int k) { return gearTop(s, f, k); });
    thr = fabsf(thr) * (g < 0 ? -1 : 1), hold_ = g ? sim.grip() : 0;
  } else if (thr < 0 && sp > 1.2f) {
    brk = std::max(brk, -thr);
    thr = 0;
  } else if (thr > 0 && sp < -1.2f) {
    brk = std::max(brk, thr);
    thr = 0;
  }
  c.thr = damp(c.thr, fabsf(thr), 12, dt);
  c.v.y -= G_ * dt;
  if (c.pushed) {  // 900 N are what a man has for a while: walking pace on the flat, slower with weight, a few percent uphill and no more
    const float to = c.in.thr * 1.35f * std::min(1.1f, sqrtf(1400 / m)) * (c.in.thr < 0 ? .6f : 1.f);
    if (c.in.thr != 0) c.v += b.X * (clampf((to - sp) * 1500 * sgn(c.in.thr), 0, 900) * sgn(c.in.thr) / m * G_ / 9.81f * dt);
    if (c.in.thr * sp < -.01f) brk = 1;  // it rolls back on him: his foot is on the brake
    brk = std::max(brk, .06f * std::max(0.f, a - 2));  // no faster than he can run
  }
  c.shiftT = std::max(0.f, c.shiftT - dt);
  // steering: as much lock as the tyres can use at this speed, quicker back to the middle, and into a slide by itself
  // Keys and thumbs steer tighter than life, and the tyres hold better sideways, up to where a tall body would tip: the owner wants it more fun than true. A real
  // steering wheel, a race car and everybody else keep the measured circles, see the word circle in play.inc.
  // Wheels turned further than the tyres can follow only scrub: a car on full lock and full gas then crawls. So most of it is grip, little is angle.
  const bool nimble = his && !race && !c.in.direct && c.kind != VK_TANK && !wing;
  const float most_ = s.steer * (nimble ? 1.08f : 1.f), sides = s.hold * (nimble ? clampf(.85f * s.track / s.cgY / (s.grip * s.hold), 1.f, std::max(1.f, std::min(1.2f, 1.07f / s.hold))) : 1.f);
  float wb = s.axF - s.axR, V = sqrtf(sp * sp + side * side), beta = V > 3 && c.gear > 0 ? atan2f(side, sp) * sat((V - 3) / 5) : 0,
        lock = std::min(most_, atanf(wb * G_ * s.grip * s.hold * c.slick * 1.12f / std::max(a * a, 1.f)) + .055f), want = c.in.steer * lock;
  if (sp > 3) want = clampf(want + clampf(beta * (real ? .30f : .62f), -.42f, .42f), -most_, most_);
  float quick = (fabsf(want) < fabsf(c.steer) || want * c.steer < 0 ? 11 : 6.5f) * f.turn;
  c.steer = c.in.direct ? clampf(c.in.steer, -1, 1) * s.steer : damp(c.steer, want, quick, dt);
  // engine and automatic gearbox
  float fwd = 0;
  {
    float n = 0;
    for (int w = 0; w < 4; w++) {
      float k = w < 2 ? s.drive : 1 - s.drive;
      fwd += c.wv[w] * s.wheelR * k;
      n += k;
    }
    fwd /= n;
  }
  bool rev = stick ? sim.engaged < 0 : thr < 0 || (thr == 0 && sp < -.6f && c.gear == 0);
  if (rev)
    c.gear = 0;
  else if (c.gear < 1)
    c.gear = 1;
  float vg = rev ? armoured(c.kind) || c.kind == VK_CART ? 4.2f : 9.5f : gearTop(s, f, c.gear),  // thirty tons hardly move in the reverse gear of a car
        x = fabsf(fwd) / vg;
  if (stick) {
    c.gear = std::max(0, rev ? 0 : std::max(1, sim.engaged));
    sim.shift = 0;
  } else if (his && sim.manual) {
    const int g = clampf(c.gear + sim.shift, 1, f.gears);
    if (!rev && sim.shift && g != c.gear && a < gearTop(s, f, g) * 1.08f) c.gear = g, c.shiftT = .22f;  // no gear that would tear the engine apart
    if (c.driver == DR_PLAYER) sim.shift = 0;
  } else if (!rev && c.shiftT <= 0) {
    if (x > .95f && c.gear < f.gears && a > vg * .7f) {
      c.gear++;
      c.shiftT = .17f;
    } else if (c.gear > 1 && a < gearTop(s, f, c.gear - 1) * (thr > .8f ? .72f : .5f))
      c.gear--;
  }
  float fine = lerp(.5f, 1.f, sat((c.health - .08f) / .45f));
  if (c.health < .25f && fmodf(gTime * 1.7f + c.id, 1.f) < .22f) fine *= .3f;  // a hurt engine loses power, then stutters
  float push = 0;
  if (thr != 0 && c.shiftT <= 0 && x < 1.03f) {
    float q = std::max(x, .3f);
    push = s.power * f.pull * 1000 * (.72f + .9f * q - .75f * q * q) / (.87f * vg) * thr * fine * (rev ? .55f : 1);
    if (hauls(c.kind, c.col)) push *= .72f;  // the packer and what is in it
    if (real && !race) push *= .88f;  // what gearbox and accessories eat
    if (his && sim.manual && !rev) push *= .35f + .65f * sat(x / .3f);  // labours in too high a gear
  }
  if (stick && hold_ < 1) push *= hold_;
  if (const Vehicle *t = c.kind == VK_SEMI && !towed ? cars.mate(c) : nullptr) push /= 1 + t->run[1], brk /= std::max(1.f, 1 + t->run[1]);  // what is loaded
  float idle = c.kind == VK_BUS || c.kind == VK_PUMPER || c.kind == VK_TRUCK || longNose(c.kind) ? 620 : 850,
        rpm = dead || c.fuel <= 0 ? 0 : idle + (f.red - idle) * std::max(std::min(x, 1.08f), c.thr * .34f * (x < .35f));
  if (stick && hold_ < 1) rpm = lerp(idle + (f.red - idle) * c.thr, rpm, hold_);  // runs free
  if (stick) {  // too slow for the gear and no gas: it dies. Clutch down or gear out brings it back
    const bool dying = sim.canStall && !sim.stalled && hold_ > .7f && x * f.red < 420 && c.thr < .22f && !dead;
    sim.stallT = dying ? sim.stallT + dt : 0;
    if (sim.stallT > .4f) sim.stalled = true, sim.stallT = 0, sim.startT = 0, noiseAt(SX_THUD, b.G, .3f, .8f);
    if (sim.stalled) {
      sim.startT = hold_ < .1f ? sim.startT + dt : 0;
      if (sim.startT > .5f) sim.stalled = false, snd.play(SX_START, .5f);
      push = rpm = 0;
    }
  } else
    sim.stalled = c.driver == DR_PLAYER ? false : sim.stalled;
  c.rpm = damp(c.rpm, rpm, c.shiftT > 0 ? 9 : 16, dt);
  c.engine = !dead && c.driver != DR_NONE && c.fuel > 0 ? true : c.fuel <= 0 ? false : dead || wing ? false : c.engine;
  if (stick && sim.stalled) c.engine = false;
  if (wing) aero(b, G_, dead, dt);
  // wheels
  vec3 hub[4];
  float comp[4], N0[4], N[4];
  Ground g[4];
  float mid[4];
  const bool snow = Snow::lies(), icy = !snow && Snow::icy();
  float black[4] = {1, 1, 1, 1};  // what ice without snow leaves of the grip
  Snow::Feel lie[4];
  float heap[4] = {}, slick = 0;  // snow of the plough each wheel stands in
  float pull = 0, rough = 0;  // for the hands at the wheel
  int down = 0, wall = 0;  // wall: tracks on one, a bit for each wheel
  bool bent = c.dent >= 0;
  float eight[4] = {};  // under the outer wheels of eight
  int onWall = 0;
  if (c.kind == VK_LAV && b.Y.y >= .3f)
    for (int s_ = 0; s_ < 2; s_++) {
      float y[4];
      for (int i = 0; i < 4; i++) {
        const vec3 h = b.world({LAV_AX[i], LAV_R - SUSP_REST * T, s_ ? LAV_TRACK : -LAV_TRACK});
        bool low = false;
        y[i] = underTyre(h, norm(flat(b.X)), LAV_R, h.y + T * b.Y.y + .08f, &low) - b.X.y * LAV_AX[i];  // above a line along the body
        onWall |= low << (s_ + (i > 1 ? 2 : 0));
      }
      fourInLine(y, T, eight[s_], eight[s_ + 2]);
      eight[s_] += b.X.y * LAV_AX[0], eight[s_ + 2] += b.X.y * LAV_AX[3];
    }
  for (int w = 0; w < 4; w++) {
    N0[w] = m * G_ * (w < 2 ? -s.axR : s.axF) / wb * .5f;
    comp[w] = -1;
    c.contact[w] = false;
    if (c.broken >> (VP_WHEEL_FL + w) & 1 || b.Y.y < .3f) continue;
    hub[w] = b.world(wheelHub(c.kind, w, 0, bent ? c.d : nullptr));
    if (armoured(c.kind))  // fences, benches and signs do not carry thirty tons
      for (float q : {.66f, 0.f, -.66f}) {
        const vec3 p = hub[w] + b.X * (s.wheelR * q);
        const Ground on = W.ground(p.x, p.z, hub[w].y + T * b.Y.y + .08f);
        const int i = on.id < 0 ? -1 : W.sol[on.id].prop;
        if (i >= 0 && !W.props[i].broken && PROPS[W.props[i].kind].mass > 0) topple(i, {p.x, on.y, p.z}, {0, 1, 0}, 2, c.v, c.driver);
      }
    g[w] = underWheel(hub[w], b.X, s.wheelR, hub[w].y + T * b.Y.y + .08f, &mid[w]);
    if (g[w].y < terrainY(hub[w].x, hub[w].z, hub[w].y) - .5f) continue;
    if (c.kind == VK_TANK) {
      const float y = overWall(hub[w], b.X, b.Z * (w & 1 ? -s.track : s.track), w < 2, g[w].y);
      wall |= (y > g[w].y + .05f) << w, g[w].y = y;
    }
    if (snow) {  // the bank gives way: it lifts him a little and slowly, the rest of it is drag
      heap[w] = g[w].surf == SF_ASPHALT || g[w].id >= 0 ? 0 : Snow::bank(hub[w].x, hub[w].z);
      c.heap[w] += clampf((c.kind == VK_TANK ? .15f : .35f) * heap[w] - c.heap[w], -1.5f * dt, .9f * dt);
      g[w].y += c.heap[w];
    }
    if (c.kind == VK_LAV) g[w].y = eight[w] + (snow ? c.heap[w] : 0), wall |= onWall & 1 << w;
    comp[w] = (g[w].y + s.wheelR - hub[w].y) / std::max(.35f, b.Y.y);
  }
  if (const float slow = c.kind == VK_LAV ? 2.f : 2.8f; wall && a > slow) c.v -= b.X * ((sp - sgn(sp) * slow) * std::min(1.f, 9 * dt));  // it takes his speed before he is up
  const float tc = c.in.hand ? 1.6f : real ? c.slick < .5f && s.drive < .3f && s.mass < 4000 ? 1.25f : std::min(f.spin, .95f) : f.spin;  // traction control
  float wet = 1 - .26f * gEnv.wet, slide = 0, slam = 6;
  vec3 slamP;
  vec3 X = b.X, Z = b.Z;
  float hold4 = 0;  // friction under all wheels together
  const int first = lround(gTime * 120.) & 1;
  for (int i = 0; i < 4; i++) {  // left and right take turns to go first, or the car would pull to one side
    const int w = i ^ first;
    const float step = mid[w] - c.kerb[w];
    const bool edge = comp[w] > 0 && c.rolled >> w & 1 && step > .07f && step < .3f && g[w].n.y > .97f && b.Y.y > .97f && a > 1;
    c.kerb[w] = mid[w];
    c.rolled = comp[w] > 0 ? c.rolled | 1 << w : c.rolled & ~(1 << w);
    if (edge) {  // up a kerb: the tyre is stopped short and thrown up. Fast enough it bends the wheel
      const float hit = step / .14f * std::min(1.f, .33f / s.wheelR), v = std::min(a, 22.f);
      if (c.kind != VK_LAV) b.push({hub[w].x, g[w].y, hub[w].z}, (b.X * (-sgn(sp) * (.10f + .022f * v)) + b.Y * (.05f + .020f * v)) * (hit * m));
      noiseAt(a > 7 ? SX_THUD : SX_CURB, hub[w], clampf(.15f + a * .045f, 0, .9f), s.mass > 4000 ? .7f : .85f);
      if (a > 11 && !armoured(c.kind)) {
        c.health = std::max(0.f, c.health - (v - 11) * .0011f * hit * frail(c.kind));
        if (a > 15 && w < 2) c.loose |= 1u << VP_BUMP_F;
      }
      if (c.driver == DR_PLAYER && w < 2) sim.kick += (w ? 1.f : -1.f) * std::min(.7f, .12f + a * .035f) * hit;  // the wheel that hits is held back and turns the others with it
      if (c.driver == DR_PLAYER) c.jolt = std::max(c.jolt, clampf(a * .018f * hit, .04f, .3f));
    }
    if (comp[w] <= 0) {
      c.susp[w] = damp(c.susp[w], 0, 12, dt);
      c.slip[w] = 0;
      c.marking &= ~(1 << w);
      c.wv[w] = damp(c.wv[w], w < 2 && s.drive < .4f ? c.wv[w] : c.thr > .1f ? vg * 1.05f * sgn(thr) / s.wheelR : 0, brk > .1f ? 9 : 1.6f, dt);
      c.spin[w] += c.wv[w] * dt;
      continue;
    }
    c.contact[w] = true;
    down++;
    float k = N0[w] / (SUSP_REST * T), z = comp[w];
    vec3 gp{hub[w].x, g[w].y, hub[w].z}, n = g[w].n, vc = b.vel(gp);
    float vd = -dot(vc, n) / std::max(.4f, dot(b.Y, n)), cd = 2 * sqrtf(k * N0[w] / G_) * (vd > 0 ? .30f : .46f), o = std::max(0.f, comp[w ^ 1]),
          load = k * z + cd * vd + k * .16f * (z - o);
    if (z > T * .9f) load += k * 7 * (z - T * .9f);
    N[w] = clampf(load, 0, N0[w] * 6);
    if (wall >> w & 1 && vd < -.9f) N[w] = std::min(N[w], N0[w] * .3f);  // heaved up, not thrown
    if (z > T * .85f && c.susp[w] < .8f && vd > slam) slam = vd, slamP = hub[w] - b.O;
    c.susp[w] = clampf(z / T, 0, 1.45f);  // past its stop the wheel goes up into the arch, not into the road
    bool front = w < 2;
    float st = (front ? c.steer : 0) + c.toe[w], cs = cosf(st), sn = sinf(st);
    vec3 u = norm(projPlane(X * cs + Z * sn, n)), r = cross(u, n);
    if (snow) lie[w] = Snow::at(gp.x, gp.z, g[w].surf, surfaceGrip(g[w].surf), g[w].id >= 0, m, gp.y), slick += lie[w].grip;
    if (icy) black[w] = Snow::black(gp.x, gp.z, g[w].surf, m, gp.y), slick += black[w];
    float vx = dot(vc, u), vy = dot(vc, r), hold = N0[w] / G_ / dt, over = N[w] / N0[w],
          mu = black[w] * s.grip * (front ? f.front : f.rear) * (snow ? lie[w].grip * (real ? .96f : 1.f) : surfaceGrip(g[w].surf) * (g[w].surf == SF_GRASS ? lerp(1, wet, .3f) : wet) * (real ? g[w].surf == SF_GRASS || g[w].surf == SF_DIRT ? .70f : .96f : 1.f)) * (1.04f - .06f * std::min(over, 3.f)) * (1 - 1.1f * fabsf(c.toe[w])),
          F = towed && w < 2 ? 0 : mu * N[w];
    hold4 += mu * sides;
    float drive = push * (front ? s.drive : 1 - s.drive) * .5f, stop = (towed && w < 2 ? 0 : 1) * (brk * s.brake * N[w] + (real && !wing && c.gear > 0 && c.shiftT <= 0 && hold_ > .5f ? (front ? s.drive : 1 - s.drive) * (1 - sat(c.thr * 4)) * .10f * sat(x) * N[w] : 0) + (c.thr < .05f && !towed && !c.pushed ? .045f : .012f) * N[w]), fx_, fy;
    bool lock4 = c.in.hand && (!front || legs);
    float sl;
    if (lock4) {
      float v = sqrtf(vx * vx + vy * vy) + 1e-4f, q = std::min(F * (a > 4 ? .66f : 1.f), v * hold * .5f) / v;
      fx_ = -vx * q;
      fy = -vy * q * .82f;
      c.wv[w] = damp(c.wv[w], 0, 26, dt);
      sl = v;
    } else {
      float at = vy / (fabsf(vx) + .9f), curve = sinf(1.45f * atanf(13.5f * at));
      fy = -curve * F * sides;
      float slow = fabsf(vy) * hold * .42f;
      fy = clampf(fy, -slow, slow);
      float brakeF = std::min(std::min(stop, F * .95f), fabsf(vx) * hold * .8f);
      float go = drive;
      if (tc < 1) {
        float q = fabsf(fy) / (F + 1), mx = F * tc * sqrtf(std::max(.12f, 1 - .72f * q * q));
        go = clampf(go, -mx, mx);
      }
      bool spinning = fabsf(go) > F * .97f;
      fx_ = clampf(go, -F * .96f, F * .96f) - sgn(vx) * brakeF;
      if (spinning) fx_ = clampf(fx_, -F * .88f, F * .88f);
      float used = std::min(1.f, fabsf(fx_) / (F + 1)), room = F * sqrtf(1 - .80f * used * used) * (spinning ? .72f : 1);
      fy = clampf(fy, -room, room);
      float roll = vx / s.wheelR, extra = spinning ? std::min(fabsf(go) / (F + 1) - .96f, tc - .9f) * 26 : 0;
      if (brakeF > F * .93f && a > 6) roll *= .8f;
      c.wv[w] = damp(c.wv[w], roll + sgn(go) * std::max(0.f, extra), spinning ? 7 : 30, dt);
      sl = sqrtf(vy * vy + (c.wv[w] * s.wheelR - vx) * (c.wv[w] * s.wheelR - vx));
    }
    c.spin[w] += c.wv[w] * dt;
    if (snow) {  // ploughing through it, deeper the faster
      const float v = sqrtf(vx * vx + vy * vy) + 1e-4f, bite = m > 25000 ? .1f : m > 4000 ? .5f : 1.f;
      const float q = std::min((lie[w].drag * (1 + .20f * std::min(v, 12.f)) + bite * std::min(.9f, 2.f * heap[w]) * (.12f + .88f * sat(v / 5))) * N[w], v * hold * .5f) / v;
      fx_ -= vx * q, fy -= vy * q;
    } else if (const float soft = surfaceDrag(g[w].surf, m); soft > 0 && !wing)  // a plane has to get off a field
      fx_ -= sgn(vx) * std::min(std::max(0.f, soft * (.65f + .35f * sat(fabsf(vx) / 4)) - .5f * std::max(0.f, u.y * sgn(vx))) * N[w],  /* easier at a crawl and uphill, or he would never leave a wet slope */ fabsf(vx) * hold * .5f);
    if (front && c.driver == DR_PLAYER) {  // the force sits behind the middle of the tyre and turns the wheel back; as the tyre lets go it moves forward and the wheel gets light
      const float at = fabsf(vy) / (fabsf(vx) + .9f);
      pull -= fy / (N0[0] + N0[1]) * (.28f + .72f * std::max(0.f, 1 - at / .16f));
      rough = std::max(rough, snow && lie[w].white() ? .05f : g[w].surf == SF_GRASS || g[w].surf == SF_DIRT ? .16f : g[w].surf == SF_BRICK || g[w].surf == SF_WOOD ? .09f : .0f);
    }
    vec3 J = (u * fx_ + r * fy) * dt;
    b.push(gp + b.Y * (s.cgY * .9f * (1 - f.lean)), J);
    b.push(gp, n * (N[w] * dt));
    float mk = sat((sl - 2.4f) / 6) * sat(over * 1.2f);
    c.slip[w] = mk;
    const bool white = lie[w].white();
    if (black[w] < .6f) mk = 0;  // no rubber stays on ice
    if (!white) slide = std::max(slide, mk);  // snow does not squeal
    int sf = white ? lie[w].surf() : g[w].surf;
    bool soft = sf == SF_GRASS || sf == SF_DIRT || sf == SF_SNOW;
    const bool under = white && front && mk < .12f && fabsf(c.steer) < .06f;  // the rear wheel follows in the same track
    if (mk > .12f || (soft && a > (white ? .4f : 3.f)) || (white && a > .4f && !under && lie[w].kind != Snow::GLAZED)) {
      vec3 q = gp + n * .012f;
      if (c.marking >> w & 1) {
        float L = len(q - c.mark[w]);
        if (L > (white && mk < .2f && fabsf(c.steer) < .1f ? .9f : .24f)) {
          if (L < 2.5f) fx.skid(c.mark[w], q, s.wheelW * .92f, white ? (soft ? .85f : lie[w].kind == Snow::GLAZED ? .2f : .45f) + mk * .1f : soft ? .35f + mk * .4f : mk, sf);
          c.mark[w] = q;
        }
      } else {
        c.marking |= 1 << w;
        c.mark[w] = q;
      }
      if (debris.r.chance(white ? (soft ? .16f : .04f) * sat(a / 9) + mk * .2f + heap[w] * .8f * sat(a / 4) : soft ? .06f * sat(a / 12) + mk * .2f : mk * mk * .34f) && len(gp - hero.p) < 90)
        fx.tyre(gp, c.v * .25f + u * (vx - c.wv[w] * s.wheelR) * .12f, white ? sat((soft ? .2f : 0) + a / 22 + mk * .4f + heap[w]) : soft ? sat(a / 14) : mk, sf);
    } else
      c.marking &= ~(1 << w);
  }
  if (c.driver == DR_PLAYER) {
    const float lean_ = c.susp[1] - c.susp[0], bump = lean_ - sim.sag;  // one side over a hole or a cover
    sim.sag = lean_;
    if (fabsf(bump) > .03f && a > 1) sim.kick += clampf(bump * 1.4f, -.25f, .25f);
    sim.pull = pull, sim.rough = down ? rough * sat(a / 6) : 0;
    sim.kick = clampf(sim.kick * (1 - 11 * dt), -1, 1);
    if (c.hitT < dt * 1.5f && c.hitV > 1.5f) sim.kick = (lround(gTime * 60) & 1 ? 1.f : -1.f) * std::min(.9f, .15f + c.hitV * .05f);
  }
  c.slick = !snow && !icy ? 1.f : down ? slick / down : c.slick;
  if (slam > 6.3f && c.hitT > .15f) {  // down hard from a height: the springs go solid, the floor buckles, things shake loose
    float full = 0;
    const vec3 l = b.turnIn(slamP);
    dent(c, -1, l + vec3{0, .1f, 0}, {0, 1, 0}, clampf((slam - 6) * .022f, 0, .20f), full);
    c.health = std::max(0.f, c.health - (slam - 6) * (slam - 6) * .0022f * frail(c.kind));
    fx.sparks(b.O + slamP, c.v * .5f, 10);
    fx.dust(b.O + slamP, c.v * .2f, .3f);
    noiseAt(SX_CRASH, b.G, clampf(slam * .035f, .2f, .55f), .8f);
    if (slam > 7.5f)
      for (int p : {VP_BUMP_F, VP_BUMP_R})
        if (!(c.broken >> p & 1) && debris.r.chance((slam - 7) * .14f)) c.loose |= 1u << p;
    c.hitT = 0;
    c.hitV = slam * .6f;
  }
  if (c.kind == VK_TANK)
    for (int k = 0; k < 2; k++) c.run[k] = fmodf(c.run[k] + dot(b.vel(b.world({0, .4f, k ? TANK_Z : -TANK_Z})), b.X) * dt, 1000 * TankArt::path().len);
  auto yaw = [&](float r) { c.w -= b.Y * r; };
  float turn = -dot(c.w, b.Y);
  if (down >= 2 && c.kind != VK_TRAILER) {  // the arcade part: the handbrake throws the tail round, and slides catch themselves unless the player keeps asking for them
    if (!real && c.in.hand && V > 4 && turn * c.in.steer < 1.7f) yaw(c.in.steer * 4.2f * f.hand * sat(V / 9) * dt);
    if (!c.in.hand && V > 4 && !real) {
      const bool past = fabsf(beta) > 1.62f;
      const float al = past ? beta - sgn(beta) * PI : beta;  // past broadside he swings on round, tail first, instead of back
      yaw(clampf(al, -.8f, .8f) * 4.2f * sat(V / 12) * dt);
      if (!past && turn * beta < 0) yaw(-turn * std::min(1.f, sat((fabsf(beta) - .38f) * 3) * 11 * dt));
    }
    float mx = G_ * s.grip * c.slick * 1.3f / std::max(a, 5.f) + (c.in.hand ? 1.3f : .15f);
    if (c.kind == VK_TANK) {  // one track faster than the other: turns on the spot too
      const float ask = c.in.steer * lerp(.85f, .55f, sat(a / 10)) * (sp < -.5f || (c.in.thr < 0 && sp < .5f) ? -1.f : 1.f);  // by the pedal too: it backs up slower than that while it turns
      yaw(clampf(ask - turn, -1, 1) * 24 * dt);
    } else if (real && !c.in.hand && V > 3 && (c.contact[0] || c.contact[1])) {  // stability control: brakes single wheels until the car turns as fast as the wheel asks and the road allows. The handbrake switches it off
      const float most = .92f * G_ * hold4 / down / std::max(a, 4.f), ask = clampf(sp * tanf(c.steer) / wb, -most, most);
      const float aid = !race ? 1 : c.in.direct ? 0 : .30f;  // a race car has none; keys and thumbs get some of it
      yaw(clampf(ask - turn, -1.2f, 1.2f) * 6.5f * aid * sat(V / 7) * dt);
      if (fabsf(beta) < 1.6f) yaw(clampf(beta, -.5f, .5f) * 3.2f * aid * sat(V / 10) * dt);
    }
    if (!real && fabsf(turn) > mx) yaw(-sgn(turn) * std::min(fabsf(turn) - mx, 1.f) * 7 * dt);
    if (c.kind != VK_TANK && !c.in.direct && fabsf(c.in.steer) < .05f) yaw(-turn * (real ? .35f : std::min(1.f, .9f + a * .03f)) * dt);
  } else if (!down && c.kind != VK_TANK && !wing) {
    c.w += cross(b.Y, up) * (2.2f * std::max(0.f, b.Y.y) * dt);
    c.w *= 1 - .9f * dt;
    yaw(c.in.steer * 1.3f * dt);
    c.w += b.Z * (c.in.lean * -1.6f * dt);
  }
  // on its side or roof: whoever wants to drive on rocks it back over, sooner when he asks for it; everybody else gets out. Nobody rocks a tank, or a car in water
  if (b.Y.y < .4f && !armoured(c.kind) && !wing && b.G.y >= waterY(b.G.x, b.G.z) - .12f && len(c.v) < 3 && c.driver >= 0 && c.driver != DR_CIVIL && !dead) {
    c.flipT += dt;
    if (c.flipT > (c.in.thr != 0 || c.in.steer != 0 ? .5f : 1.4f)) {
      float d = fabsf(b.Z.y) < .35f && fabsf(c.in.steer) > .1f ? c.in.steer : b.Z.y >= 0 ? 1.f : -1.f;
      c.w += b.X * ((2.4f * d - dot(c.w, b.X)) * 9 * dt);
      c.v.y += G_ * .35f * dt;
    }
  } else
    c.flipT = std::max(0.f, c.flipT - dt * 2);
  float cdA = race ? .5f * 1.2f * .92f * c.lee / m : s.power * 1000 * .84f / (s.vmax * s.vmax * s.vmax * m);  // its top gear ends long before the air holds it. lee: less behind another, see racing.h
  if (!wing) c.v -= c.v * (std::min(len(c.v) * cdA, .5f) * dt);
  if (down) c.v -= b.Y * (a * a * (race ? .0022f * c.lee : c.kind == VK_SPORT ? .0016f : .0007f) * G_ * .5f * dt);
  c.w *= 1 - .25f * dt;
  float wy = waterY(b.G.x, b.G.z);
  if (b.G.y < wy + .3f && b.G.y > wy - .12f && !armoured(c.kind) && (c.wetT == 0 || (c.wetT <= 1.5f && (c.contact[0] || c.contact[1] || c.contact[2] || c.contact[3])))) {  // a creek, no deeper than its axles, or out of its deep middle again: water holds the wheels back and flies, but he drives on
    c.wetT = std::max(0.f, c.wetT - dt);
    const float v = len(flat(c.v));
    c.v *= 1 - (.25f + .05f * v) * dt;
    if (v > 1.5f && debris.r.chance(.3f)) fx.splash({b.G.x, wy, b.G.z}, clampf(v * .05f, .2f, .9f), flat(c.v) * .5f);
  } else if (b.G.y < wy + .3f) {  // in the water: a car floats for a moment, then goes down by the nose. A tank goes straight to the bed
    const bool tank = armoured(c.kind);
    const vec3 top{b.G.x, wy, b.G.z};
    if (c.wetT == 0) {
      fx.splash(top, clampf(len(c.v) * .10f + fabsf(c.v.y) * .16f, .6f, 3), flat(c.v));
      gEvents.push(EV_SPLASH, top, -c.v.y, c.id, c.driver);
      noiseAt(SX_SPLASH, b.G, 1, .8f);
    }
    c.wetT = tank && b.G.y > wy - .3f ? std::max(c.wetT, .001f) : c.wetT + dt;  // it wades until the water is over the engine deck
    float deep = sat((wy + .35f - b.G.y) / (s.half.y * 1.6f)), full = sat((c.wetT - 2.5f) / 6);
    c.v.y += (tank ? G_ * .4f * deep - c.v.y * (.8f * deep) : CAR_G * deep * lerp(1.75f, .74f, full) - c.v.y * (2.6f * deep)) * dt;
    c.v *= 1 - (.9f * deep) * dt;
    c.w *= 1 - 1.8f * deep * dt;
    if (!tank) c.w += cross(b.Y, up) * (1.8f * deep * (1 - .6f * full) * dt) - b.Z * (.42f * full * dt);
    if (b.G.y > wy - .8f) {
      if (len(flat(c.v)) > 1.5f && debris.r.chance(.3f))
        fx.wake(top, flat(c.v), s.half.z);
      else if (debris.r.chance(.05f))
        fx.foam(top + b.X * debris.r.r(-2, 2) + b.Z, .4f, .3f);
    } else if (c.wetT < 22 && debris.r.chance(.07f))
      fx.foam(top + vec3{debris.r.r(-1, 1), 0, debris.r.r(-1, 1)}, debris.r.r(.12f, .4f), .5f);
  } else if (c.wetT <= 1.5f)
    c.wetT = std::max(0.f, c.wetT - dt);  // it dries
  if (c.sndT[0] <= 0 && slide > .30f) {
    noiseAt(SX_SKID, b.G, .20f + .35f * slide, debris.r.r(.92f, 1.08f) * (m > 4000 ? .75f : 1));
    c.sndT[0] = .24f;
  }
  if (a > 1 || c.thr > .1f) c.exh += dt * (c.thr > .5f ? 14 : 7);
  if (c.engine && !dead && c.exh > 1 && c.kind != VK_CART && len(b.G - hero.p) < 45 && a < 12) {
    c.exh = 0;
    fx.exhaust(b.world({-s.half.x - .05f, s.cy - s.half.y + .16f, s.half.z * .55f}), c.v * .4f - b.X * .9f, .3f + .5f * c.thr);
  }
  if (const Vehicle *t = towed ? cars.mate(c) : nullptr) {
    c.lights = t->lights & (VL_BRAKE | VL_HEAD | VL_REVERSE | VL_LEFT | VL_RIGHT);
    return;
  }
  c.lights = (c.lights & ~(VL_BRAKE | VL_HEAD | VL_REVERSE | VL_HORN | VL_FIRE | (c.driver == DR_NONE ? VL_LEFT | VL_RIGHT : 0))) | (brk > .1f || c.in.hand ? VL_BRAKE : 0) |
             (gEnv.dim() && !dead && c.driver != DR_NONE && c.kind != VK_STOCK ? VL_HEAD : 0) | (rev && sp < 0 ? VL_REVERSE : 0) | (c.in.horn || c.stuck > 0 ? VL_HORN : 0);
}

// ---- damage ------------------------------------------------------------------
static int doorNode(const VehSpec &s, float x) { return std::max(1, std::min(LX - 2, (int)lroundf((x / s.half.x * .5f + .5f) * (LX - 1)))); }
// Looks at how far the metal has moved and lets go of whatever could not have stayed on.
static void shed(Vehicle &c, float bang, vec3 out) {
  if (c.s().cls != VC_CAR) return;
  auto D = [&](int i, int j, int k) -> const vec3 & { return c.d[(i * LY + j) * LZ + k]; };
  auto test = [&](int part, float amt, float loose, float off) {
    if (c.broken >> part & 1) return;
    if (amt > off)
      tearOff(c, part, out);
    else if (amt > loose && hasPart(c.kind, part))
      c.loose |= 1u << part;
  };
  float f = 0, b = 0, hood = 0, boot = 0;
  for (int k = 0; k < LZ; k++) {
    for (int j = 0; j < 2; j++) {
      f = std::max(f, -D(LX - 1, j, k).x);
      b = std::max(b, D(0, j, k).x);
    }
    hood = std::max(hood, std::max(-D(LX - 1, 2, k).x * .8f, D(LX - 2, 2, k).y * 2));
    boot = std::max(boot, std::max(D(0, 2, k).x * .8f, D(1, 2, k).y * 2));
  }
  test(VP_BUMP_F, f, .10f, bang > 9 ? .33f : 9);
  test(VP_BUMP_R, b, .10f, bang > 9 ? .33f : 9);
  test(VP_HOOD, hood, .20f, bang > 17 ? .52f : 9);
  test(VP_TRUNK, boot, .20f, bang > 15 ? .50f : 9);
  test(VP_LAMP_L, len(D(LX - 1, 1, 0)), 9, .07f);
  test(VP_LAMP_R, len(D(LX - 1, 1, LZ - 1)), 9, .07f);
  for (int part : {VP_DOOR_FL, VP_DOOR_FR, VP_DOOR_RL, VP_DOOR_RR}) {
    bool rt = part & 1 ? part == VP_DOOR_FR || part == VP_DOOR_RR : false;
    rt = part == VP_DOOR_FR || part == VP_DOOR_RR;
    int i = doorNode(c.s(), c.s().door.x + (part >= VP_DOOR_RL ? -1.05f : .1f));
    float z = D(i, 1, rt ? LZ - 1 : 0).z * (rt ? -1 : 1);
    test(part, z, .13f, bang > 11 ? .30f : 9);
  }
  auto shake = [&](int i, int j, int k) {
    int n = (i * LY + j) * LZ + k;
    return len(c.d[n]) + len(c.dv[n]) * .012f;
  };
  float gf = 0, gr = 0, gl = 0, gt = 0;
  for (int k = 0; k < LZ; k++) {
    gf = std::max(gf, shake(4, 2, k));
    gr = std::max(gr, shake(1, 2, k));
  }
  for (int i = 2; i < 5; i++) {
    gl = std::max(gl, shake(i, 2, 0));
    gt = std::max(gt, shake(i, 2, LZ - 1));
  }
  test(VP_GLASS_F, gf, 9, .115f);
  test(VP_GLASS_R, gr, 9, .17f);
  test(VP_GLASS_L, gl, 9, .11f);
  test(VP_GLASS_RT, gt, 9, .11f);
  if (bang > 15)
    for (int w = 0; w < 4; w++) {
      vec3 h = wheelHub(c.kind, w, SUSP_REST, nullptr);
      if (len(latticeAt(c.s(), c.d, h)) > (c.kind == VK_STOCK || hefty(c.kind) ? .52f : .34f) + .16f * nodeNoise(c.gen, w, 7)) tearOff(c, VP_WHEEL_FL + w, out + c.right() * (w & 1 ? 2.f : -2.f));
    }
}
// What a hard hit leaves behind: flakes of paint and trim, crumbs on the road, a radiator that bursts and a horn that will not stop.
static void scatter(Vehicle &c, vec3 at, vec3 v, float bang) {
  const float k = sat(bang / 20);
  fx.burst(at, v + vec3{0, 1.4f, 0}, 5 + (int)(26 * k), 2.2f + 3.5f * k, c.col * .8f, 1, .013f, Fx::DROP, 9.8f, 1.3f);
  fx.burst(at, v + vec3{0, 1.2f, 0}, 5 + (int)(24 * k), 2 + 3 * k, {.05f, .05f, .055f}, 1, .017f, Fx::DROP, 9.8f, 1.3f);
  if (bang > 9)
    fx.burst(at, v + vec3{0, 2.2f + 2 * k, 0}, 2 + (int)(9 * k), 2 + 3 * k, k > .7f ? c.col * .6f : vec3{.06f, .06f, .065f}, 1, .034f, Fx::DROP, 9.8f, 1.5f);
  if (const float g = W.ground(at.x, at.z, at.y + .3f).y; at.y - g < 1.6f && !inRiver(at.x, at.z))
    fx.litter({at.x + c.v.x * .06f, g, at.z + c.v.z * .06f}, .6f + 1.1f * k, .30f + .60f * k, c.col);
}
// A moment after a hard hit it shows what else has gone: the radiator, the horn.
static void aftermath(Vehicle &c) {
  Rng &r = debris.r;
  const float bang = c.hitV;
  const vec3 at = c.at({c.s().half.x * .8f, c.s().cy, 0});
  float in = 0;
  for (int q = 0; q < LZ; q++) in = std::max(in, -c.d[((LX - 1) * LY + 1) * LZ + q].x);
  if (in > (hefty(c.kind) ? .36f : .22f) && c.boil == 0 && c.kind != VK_BUS && c.kind != VK_SPORT) c.boil = r.r(16, 30), noiseAt(SX_SPRAY, at, .5f, .7f);
  if (in > .28f && bang > 11 && c.stuck == 0 && r.chance(c.driver == DR_PLAYER ? .22f : .4f)) c.stuck = r.r(4, 12);
}
// After the contacts of a tick: health, parts, sound, sparks and the news.
static void suffer(Shell &s, int by) {
  Vehicle &c = *s.c;
  const float hard = frail(c.kind);
  if (s.work > .02f && !c.wrecked) {
    c.health = std::max(0.f, c.health - s.work / 760 * hard);
    c.blame = by;
  }
  if (s.bang > 1.6f) {
    if (s.bang > 2.4f && c.hitT > .3f) {
      gEvents.push(EV_CRASH, s.at, s.bang, c.id, by);
      bool big = s.bang > 5;
      if (c.sndT[1] <= 0) {
        noiseAt(big ? SX_CRASH : SX_THUD, s.at, big ? .35f + .85f * sat(s.bang / 24) : .15f + s.bang * .09f,
                debris.r.r(.9f, 1.1f) * (c.s().mass > 4000 ? .78f : 1));
        c.sndT[1] = .16f;
      }
      const vec3 v = s.v0 + s.away * (s.bang * .8f);
      const bool flank = fabsf(dot(s.away, s.Z)) > .7f;  // two bodies hide what happens between them, so it comes out at both ends of the touching part
      for (int e = 0; e < 2; e++) {
        vec3 l = s.local(s.at), q = flank ? s.X : s.Z;
        float &w = flank ? l.x : l.z;
        w = e ? (flank ? s.l1.x : s.l1.z) + .10f : (flank ? s.l0.x : s.l0.z) - .10f;
        l.y = lerp(s.l0.y, s.l1.y, .6f);
        q = q * ((e ? 1.f : -1.f) * (1 + s.bang * .13f));
        const vec3 at = s.world(l) + s.away * .1f;
        if (s.bang > 4) {
          fx.sparks(at, v * .6f + q * 1.6f + s.away * (s.bang * .2f), (int)(3 + s.bang));
          fx.dust(at, v * .25f + q * .5f + s.away * .5f, sat(s.bang / 18));
        }
        if (s.bang > 5.5f && c.s().cls == VC_CAR) scatter(c, at, v * .5f + q, s.bang * .8f);
      }
      if (c.kind == VK_BUS && s.bang > 13 && flank) tearOff(c, dot(s.away, s.Z) > 0 ? VP_GLASS_L : VP_GLASS_RT, s.away * -1.f);
    }
    if (s.bang > 2.4f || c.hitT > .3f) c.hitV = c.hitT > .3f ? s.bang : std::max(c.hitV, s.bang);
    c.hitT = 0;
    c.idle = 0;
  }
  if (s.slide > 2.6f && c.sndT[2] <= 0) {
    float k = sat(s.slide / 18);
    fx.sparks(s.slideP, s.slideV * .75f, 3 + (int)(k * 14));
    if (debris.r.chance(.35f)) noiseAt(SX_SCRAPE_CAR, s.slideP, .22f + .5f * k, debris.r.r(.9f, 1.1f));
    c.sndT[2] = .035f;
  }
  if (c.soft && (s.work > .05f || c.crushT < .3f))
    shed(c, std::max(s.bang, c.hitT < .2f ? c.hitV : 0), norm(c.p + vec3{0, .8f, 0} - s.at) * -2.f + vec3{0, 1.5f, 0});
}
// Smoke, fire and loose parts, at any time and in any mode.
static void upkeep(Vehicle &c, float dt) {
  c.hitT += dt;
  for (float &t : c.sndT) t = std::max(0.f, t - dt);
  Rng &r = debris.r;
  if (gDents.puts - c.dentAt > DentPool::N * 2 / 5 && c.dent >= 0) {
    c.dent = gDents.put(c.d);
    c.dentAt = gDents.puts;
  }
  float sp = len(c.v);
  if (c.slid > 0) c.slid = std::max(0.f, c.slid - .75f * dt);
  if (c.loose && sp > 9 && c.mode == VM_SIM)
    for (int p : {VP_HOOD, VP_BUMP_F, VP_BUMP_R, VP_TRUNK, VP_DOOR_FL, VP_DOOR_FR, VP_DOOR_RL, VP_DOOR_RR})
      if (c.loose >> p & 1) {
        if (p == VP_BUMP_F || p == VP_BUMP_R) {
          if (r.chance(.12f) && c.contact[0]) {
            vec3 m, h;
            partBox(c.kind, p, m, h);
            fx.sparks(c.at({m.x, .03f, r.r(-.6f, .6f)}), c.v * .8f, 2);
          }
        }
        if (r.chance((p == VP_HOOD ? sat((sp - 20) / 25) * 1.2f : .10f * sat(sp / 30)) * dt)) tearOff(c, p, p == VP_HOOD ? vec3{0, 6, 0} : vec3{0, 1, 0});
      }
  if (c.hitT >= .35f && c.hitT - dt < .35f && c.hitV > 6.5f && !c.wrecked && c.s().cls == VC_CAR) aftermath(c);
  if (c.stuck > 0) {
    c.stuck -= dt;
    if (c.wrecked) c.stuck = 0;
    c.lights = (c.lights & ~VL_HORN) | (c.stuck > 0 ? VL_HORN : 0);
  }
  if (c.health > .4f && !c.wrecked && c.fireT <= 0 && c.boil <= 0) return;
  bool nearby = len(c.p - hero.p) < 170;
  const VehSpec &s = c.s();
  bool rear = c.kind == VK_BUS;
  vec3 e = {s.half.x * (rear ? -.85f : .68f), s.cy + s.half.y * (rear ? .2f : s.cls == VC_CAR ? .2f : 0), 0};
  if (c.dent >= 0) e += latticeAt(s, c.d, e) * .7f;
  float wide = s.half.z * .5f;
  vec3 p = c.at(e), v = c.v * .35f;
  auto puff = [&](float rate, float size, float dark, float rise, float life) {
    if (nearby && r.chance(rate * dt))
      fx.smoke(p + c.right() * r.r(-wide, wide), v + vec3{r.r(-.3f, .5f), rise * r.r(.8f, 1.2f), r.r(-.3f, .3f)}, size * r.r(.8f, 1.25f), dark,
               life * r.r(.8f, 1.2f));
  };
  auto burnUp = [&](float rate, float size) {
    float up = clampf(size, .45f, 1);
    if (nearby && r.chance(rate * dt)) {
      vec3 q = p + c.right() * r.r(-wide, wide) * 1.3f + c.fwd() * r.r(-.5f, .5f);
      fx.fire(q, v + vec3{r.r(-.2f, .3f), r.r(1.3f, 2.5f) * up, r.r(-.2f, .2f)}, size * r.r(.8f, 1.3f), r.r(.42f, .8f) * up);
    }
  };
  if (c.boil > 0 && !c.wrecked) {
    c.boil = c.boil > dt ? c.boil - dt : -1;
    const float k = sat(c.boil / 9);
    const vec3 q = c.at({e.x + s.half.x * .16f, e.y + .06f, r.r(-wide, wide) * .7f});
    if (nearby && r.chance((4 + 14 * k) * dt))
      fx.smoke(q, v + vec3{r.r(-.3f, .4f), r.r(1.1f, 2.4f) * (.5f + .5f * k), r.r(-.3f, .3f)}, r.r(.45f, .95f), .05f, r.r(.9f, 1.7f));
    if (c.health > .4f && c.fireT <= 0) return;
  }  // a burst radiator
  c.lights &= ~VL_FIRE;
  if (c.wrecked) {
    c.fireT += dt;
    if (c.fireT < 16) {
      float k = 1 - c.fireT / 16;
      c.lights |= VL_FIRE;
      e.x = r.r(-.6f, .6f) * s.half.x;
      e.y = s.cy + s.half.y * .3f;
      p = c.at(e);
      burnUp(46 * k + 12, lerp(.5f, .9f, k));
      puff(12, 1.8f, .95f, 2.4f, 3.6f);
    } else if (c.fireT < 60)
      puff(4 * (1 - c.fireT / 60), 1.4f, .6f, 1.2f, 3);
    return;
  }
  if (c.health <= 0 && c.kind == VK_STOCK) return puff(14, 1.2f, .8f, 1.6f, 2.6f);  // fuel cell: dead and smoking, no fire
  if (c.health <= 0) {
    c.fireT += dt;
    c.burn = sat(c.fireT / 7.6f);
    c.lights |= VL_FIRE;
    burnUp(lerp(45, 65, c.burn), lerp(.42f, .95f, c.burn));
    puff(lerp(8, 20, c.burn), 1.3f, .95f, 2.2f, 2.8f);
    if (c.fireT > 7.2f) cars.explode(c.id, c.blame);
    return;
  }
  if (c.engine) {
    float k = 1 - c.health / .4f;
    puff(lerp(3, 17, k), lerp(.5f, 1.1f, k), lerp(.12f, .9f, sat(k * 1.3f - .2f)), 1.3f, 1.8f);
  }
}
inline void Garage::hurt(int i, vec3 p, vec3 dir, float amount, int by, bool shot) {  // a bullet, a bat or a blast at p, going along dir
  if (i < 0 || !v[i].on || v[i].wrecked) return;
  Vehicle &c = v[i];
  float full = 0;
  c.health = std::max(0.f, c.health - amount * (!armoured(c.kind) ? frail(c.kind) : shot ? 0 : .03f));  // else a tank among police for six minutes blows up before the army is there
  if (c.s().cls == VC_CAR && !armoured(c.kind)) {
    vec3 l = c.local(p), m = qrot(qconj(c.q), dir);
    dent(c, -1, l, m, clampf(amount * .5f, .01f, .2f), full);
    if (l.y > c.s().cy) {
      int g = fabsf(l.z) > c.s().half.z * .7f ? (l.z > 0 ? VP_GLASS_RT : VP_GLASS_L) : l.x > c.s().seat.x ? VP_GLASS_F : VP_GLASS_R;
      if (r.chance(!shot ? .6f : g == VP_GLASS_F ? .08f : .25f)) tearOff(c, g, dir * 2.f);  // a bullet mostly leaves a hole with cracks, see holes.h
    }
  }
  fx.sparks(p, dir * -3.f, 5);
  if (c.mode == VM_RAIL) c.mode = VM_SIM;
  c.blame = by;
}
// A shell goes off: cars near it blow up or are thrown, street furniture falls. People, police and birds hear of it as of any explosion.
inline void Garage::blast(vec3 at, int by, int from) {
  gEvents.push(EV_EXPLODE, at, 1, -1, by);
  fx.explode(at, 1.1f);
  noiseAt(SX_BOOM, at, 1.2f, debris.r.r(.95f, 1.1f));
  for (auto &o : v)
    if (o.on && o.id != from) {
      const vec3 l = o.local(at), h = o.s().half, c{0, o.s().cy, 0},
                 q = l - vec3{clampf(l.x, -h.x, h.x), clampf(l.y, c.y - h.y, c.y + h.y), clampf(l.z, -h.z, h.z)};
      const float d = len(q);
      if (d < 1.6f && !armoured(o.kind))
        explode(o.id, by);
      else if (d < 7) {
        const float k = (1 - d / 7) * std::min(1.f, 1700 / o.s().mass);
        if (o.mode != VM_SIM) o.mode = VM_SIM, o.lane = -1;
        o.idle = 0;
        const vec3 n = norm(o.at(c) - at + vec3{0, 1, 0});
        o.v += n * (7 * k);
        hurt(o.id, at, n, .5f * k, by);
      }
    }
  int house = -1;
  W.near(at.x, at.z, 1, [&](int, const Solid &q) {
    float u, v;
    if (q.house >= 0 && q.y0 < at.y && q.ya > at.y - .5f && q.local(at.x, at.z, u, v, .8f) && !Wrecks::piece(q.house)) house = q.house;
    return house >= 0;
  });
  if (house >= 0) {
    const TownHouse &h = Wrecks::house(house);
    vec2 c{0, 0};
    for (vec2 q : h.p) c = c + q * (1.f / h.p.size());
    batter(house, at - vec3{0, 1.2f, 0}, norm(vec3{at.x - c.x, .01f, at.z - c.y}), 2.6f, 2.5f, 40, by);
  }
  raked(at, 3.5f, by);
  std::vector<int> fell, wall;
  W.near(at.x, at.z, 4.5f, [&](int, const Solid &q) {
    float u, v;
    if (q.prop >= 0 && W.props[q.prop].tall()) {
      if (!W.props[q.prop].broken && q.yb > at.y - 1 && q.y0 < at.y && q.local(at.x, at.z, u, v, 1.4f)) wall.push_back(q.prop);
    } else if (q.prop >= 0 && !W.props[q.prop].broken && PROPS[W.props[q.prop].kind].mass > 0) fell.push_back(q.prop);
    return false;
  });
  for (int p : wall) {
    const Prop &q = W.props[p];
    const vec3 z{-sinf(q.yaw), 0, cosf(q.yaw)};
    bash(p, at, dot(at - q.p, z) < 0 ? -z : z, 9, flat(q.p - at) * 2.f, by);
  }
  for (int p : fell)
    if (!W.props[p].broken) {
      const vec3 b = W.props[p].p + vec3{0, .5f, 0}, n = norm(flat(b - at) + vec3{.01f, 0, 0});
      topple(p, b, n * -1.f, 8, n * 5.f, by);
    }
}
// Petrol: from a broken pump to a burnt forecourt. One takes the next with it, and whatever stands there.
inline void Garage::leaks(float dt) {
  Rng &q = debris.r;
  for (size_t k = 0; k < gLeaks.size(); k++) {
    Leak &l = gLeaks[k];
    const float was = l.t;
    l.t += dt;
    const vec3 p = l.p;
    const int by = l.by;
    if (l.t < 1.2f) {
      if (q.chance(.35f)) fx.fire(p + vec3{0, .3f, 0}, vec3{q.r(-1.2f, 1.2f), q.r(3, 8), q.r(-1.2f, 1.2f)}, .9f, .5f);
      continue;
    }
    if (was < 1.2f) {
      blast(p + vec3{0, .6f, 0}, by);
      fx.explode(p + vec3{0, 2.2f, 0}, 1.9f);
      noiseAt(SX_BOOM, p, 1.3f, .7f);
      for (int i = 0; i < 7; i++) fx.smoke(p + vec3{q.r(-3, 3), q.r(1, 5), q.r(-3, 3)}, {q.r(-1, 1), q.r(2, 5), q.r(-1, 1)}, 3.4f, 1, 6);
      for (auto &o : v)
        if (o.on && !o.wrecked && !armoured(o.kind) && len(o.p - p) < 8 + o.s().half.x * .5f) explode(o.id, by);
      std::vector<int> next;
      int roof = -1;
      W.near(p.x, p.z, 17, [&](int, const Solid &s) {
        if (s.prop >= 0 && !W.props[s.prop].broken && W.props[s.prop].kind == PR_PUMP) next.push_back(s.prop);
        if (s.house >= 0 && s.t == SOL_CYL && !Wrecks::piece(s.house) && Wrecks::house(s.house).kind == TB_CANOPY) roof = s.house;
        return false;
      });
      for (int i : next)
        if (!W.props[i].broken) topple(i, W.props[i].p + vec3{0, 1, 0}, norm(flat(W.props[i].p - p) + vec3{.01f, 0, 0}) * -1.f, 6, vec3{0, 3, 0}, by);
      if (roof >= 0) batter(roof, p + vec3{0, 3, 0}, {1, 0, 0}, 0, 0, 1000, by);
      return;  // the list may have moved
    }
    if (len(p - hero.p) < 200 && q.chance(.30f)) fx.fire(p + vec3{q.r(-2, 2), .1f, q.r(-2, 2)}, {0, q.r(1.5f, 3.5f), 0}, q.r(.7f, 1.5f), .7f);
    if (q.chance(.05f)) fx.smoke(p + vec3{0, 2.5f, 0}, {.6f, 3.2f, .3f}, 2.6f, 1, 5);
    if (hero.veh < 0 && len(hero.p - p) < 2.4f) hero.hurt(.35f * dt);
    if (l.t > 45) gLeaks.erase(gLeaks.begin() + k--);
  }
}
inline void Garage::explode(int i, int by) {
  Vehicle &c = v[i];
  if (c.wrecked) return;
  c.wrecked = true;
  c.health = 0;
  c.burn = 1;
  c.fireT = 0;
  c.engine = false;
  c.siren = false;
  c.idle = 0;
  vec3 at = c.at({0, c.s().cy, 0});
  gEvents.push(EV_WRECKED, at, 0, i, by);
  gEvents.push(EV_EXPLODE, at, 1, i, by);
  fx.explode(at, c.s().mass > 4000 ? 1.6f : 1);
  raked(at, 3, by);
  std::vector<int> pumps;
  W.near(at.x, at.z, 5, [&](int, const Solid &s) {
    if (s.prop >= 0 && !W.props[s.prop].broken && W.props[s.prop].kind == PR_PUMP) pumps.push_back(s.prop);
    return false;
  });
  for (int p : pumps)
    if (!W.props[p].broken) topple(p, W.props[p].p + vec3{0, 1, 0}, norm(flat(at - W.props[p].p) + vec3{.01f, 0, 0}), 6, {0, 2, 0}, by);
  noiseAt(SX_BOOM, at, 1.2f, debris.r.r(.9f, 1.05f));
  Rng &q = debris.r;
  if (c.s().cls == VC_CAR) {
    for (int p = 0; p < VP_N; p++)
      if ((p < VP_WHEEL_FL || p > VP_WHEEL_RR) && (p >= VP_GLASS_F || q.chance(.75f))) {
        vec3 m, h;
        partBox(c.kind, p, m, h);
        tearOff(c, p, c.dir(norm(m - vec3{0, .5f, 0}) * q.r(4, 9)) + vec3{0, q.r(3, 8), 0});
      }
    for (int w = 0; w < 4; w++)
      if (q.chance(.3f)) tearOff(c, VP_WHEEL_FL + w, c.right() * ((w & 1 ? 1 : -1) * q.r(4, 9)) + vec3{0, q.r(3, 7), 0});
    for (int n = 0; n < LN; n++) {
      vec3 o = norm(gHull[c.kind].rest[n] - vec3{0, c.s().cy * .6f, 0});
      c.dv[n] += (o * q.r(3, 11) + q.dir() * 4.f);
      c.d[n] = clampNode(gHull[c.kind], n, c.d[n] + (o * .10f + q.dir() * .09f));
    }
    c.soft = true;
    c.crushT = 0;
  }
  for (auto &o : v)
    if (o.on) {
      vec3 d = o.at({0, o.s().cy, 0}) - at;
      float l = len(d);
      if (o.id != i && l > 11) continue;
      if (o.mode != VM_SIM) {
        o.mode = VM_SIM;
        o.lane = -1;
      }
      o.idle = 0;
      if (o.id == i) {
        o.v += vec3{q.r(-1, 1), 6.5f, q.r(-1, 1)};
        o.w += q.dir() * 2.2f;
        continue;
      }
      float k = 1 - l / 11;
      k *= std::min(1.f, 1700 / o.s().mass);
      vec3 n = norm(d + vec3{0, l * .3f, 0});
      o.v += n * (11 * k);
      o.w += cross(vec3{0, 1, 0}, n) * (2.5f * k) + q.dir() * k;
      float full = 0;
      if (o.s().cls == VC_CAR) {
        vec3 m = qrot(qconj(o.q), flat(d) * (1 / std::max(.1f, len(flat(d))))), lp = o.local(at);
        lp = {clampf(lp.x, -o.s().half.x, o.s().half.x), o.s().cy, clampf(lp.z, -o.s().half.z, o.s().half.z)};
        dent(o, -1, lp, m, .30f * k, full);
        shed(o, 12 * k, n * 3.f);
      }
      if (!o.wrecked) {
        o.blame = by;
        o.health = std::max(0.f, o.health - .75f * k);
        if (o.health <= 0) o.fireT = std::max(o.fireT, q.r(4.6f, 6.6f));
      }
    }
}

// ---- one tick of every vehicle -----------------------------------------------
static void bikeWrite(const Vehicle &c, VehS &o);
static void bikeStep(Vehicle &c, float dt);  // motorcycles and bicycles, in the bikes module
struct Crash {
  std::vector<Shell> sh;
  std::vector<int> act;
  Contacts con;
};
static Crash crash;
inline void Garage::step(float dt) {
  std::vector<Shell> &sh = crash.sh;
  sh.resize(VEH_MAX);
  crash.act.clear();
  crash.con.hit.clear();
  bool on_[VEH_MAX] = {};
  debris.step(dt);  // on_: in motion this tick
  for (Vehicle &c : v) {
    if (!c.on) continue;
    upkeep(c, dt);
    Vehicle *const hitched = c.kind == VK_SEMI || c.kind == VK_TRAILER ? mate(c) : nullptr;
    if (hitched && c.mode == VM_SIM && hitched->mode != VM_SIM && (hitched->mode == VM_RAIL || c.idle <= 0)) {  // one half does not move alone
      if (hitched->mode == VM_RAIL) hitched->lane = -1, hitched->in = VehCtl(), hitched->in.brk = 1;
      hitched->mode = VM_SIM, hitched->idle = 0;
    }
    const bool towed = hitched && c.kind == VK_TRAILER;
    if (towed) {
      const Vehicle &t = *hitched;
      c.in = VehCtl();
      c.in.brk = std::max(t.in.brk, t.in.thr < 0 && t.speed() > 1.2f ? -t.in.thr : t.in.thr > 0 && t.speed() < -1.2f ? t.in.thr : 0.f);
      if (t.driver == DR_NONE) c.in.brk = 1;
    }
    if (c.mode != VM_SIM) {
      if (c.mode == VM_RAIL && Snow::lies()) Snow::trail(c);
      if (c.soft && c.s().cls == VC_CAR) bendStep(c, {0, 0, 0}, dt);
      continue;
    }
    bool asked = fabsf(c.in.thr) > .02f || (c.driver == DR_PLAYER && fabsf(c.in.steer) > .02f) || c.soft || c.in.jump;
    asked |= flies(c.kind) && c.driver == DR_PLAYER;
    asked |= hitched && hitched->mode == VM_SIM && (len(hitched->v) > .09f || fabsf(hitched->in.thr) > .02f);
    asked |= sim.sticks(c.driver) && (sim.lever != sim.engaged || sim.clutch > .05f || sim.stalled);  // his hand and foot work while the car stands
    if (gTown.on && c.driver == DR_PLAYER && tankOf(c.kind) > 0) {  // New York has no petrol stations  // a tank lasts 25 km or 20 minutes in the air: the clock runs twenty times as fast as well
      const float pull = fabsf(c.in.thr);
      c.fuel = std::max(0.f, c.fuel - dt * (flies(c.kind) ? (.4f + .6f * (c.kind == VK_PLANE ? c.aim : 1)) / 1200 : 1 / 3600.f + len(c.v) * (.65f + .7f * pull) / 25000));
      if (c.fuel <= 0 && c.s().cls == VC_CAR) c.in.thr = 0;  // a motorcycle he walks, see BikeSim::dry
    }
    if (c.driver == DR_NONE && !towed) {
      if (!c.pushed) c.in = VehCtl(), c.in.hand = true;
      asked = c.soft || (c.pushed && c.in.thr != 0);
    }
    if (len(c.v) < .09f && len(c.w) < .09f && !asked && (c.idle > 0 || c.contact[0] || c.contact[2] || c.up().y < .5f || c.s().cls != VC_CAR))
      c.idle += dt;
    else
      c.idle = 0;
    if (c.idle > .8f && c.s().cls == VC_CAR && !(flies(c.kind) && c.tilt > 0)) {  // a rotor runs down first
      c.v = c.w = {0, 0, 0};
      for (float &q : c.wv) q = 0;
      if (c.driver == DR_NONE) c.mode = VM_PARKED;
      c.rpm = damp(c.rpm, c.engine ? 850.f : 0.f, 8, dt);
      c.thr = 0;
      c.lights = (c.lights & ~(VL_BRAKE | VL_HORN | VL_HEAD | (c.driver == DR_NONE ? VL_LEFT | VL_RIGHT : 0))) | (c.in.brk > .1f ? VL_BRAKE : 0) | (c.in.horn || c.stuck > 0 ? VL_HORN : 0) |
                 (gEnv.dim() && c.engine ? VL_HEAD : 0);
      if (c.mode == VM_PARKED) continue;  // one with a driver rests on its wheels but stays solid: traffic is no body in motion and would drive on through him
      sh[c.id].pose(c);
    } else if (c.s().cls == VC_CAR) {
      sh[c.id].pose(c);
      driveCar(sh[c.id], dt);
      c.pushed = false;
    } else
      bikeStep(c, dt);
    if (!c.on) continue;
    sh[c.id].set(c);
    crash.act.push_back(c.id);
    on_[c.id] = true;
  }
  // contacts. A sleeping or lane-bound vehicle that is touched hard enough joins in; touched gently it stands like a wall
  auto &hits = crash.con.hit;
  bool done[VEH_MAX] = {};
  for (size_t k = 0; k < crash.act.size(); k++) {
    int i = crash.act[k];
    Shell &a = sh[i];
    done[i] = true;
    for (Vehicle &o : v) {
      if (!o.on || done[o.id] || riding(o) || o.airy || a.c->airy) continue;
      float R = a.h->R + gHull[o.kind].R;
      vec3 d = o.p - a.O;
      if (dot(d, d) > R * R) continue;
      if (a.c->tow == o.id && mate(*a.c)) continue;
      if (gTown.on && under(*a.c, o)) continue;
      Shell &b = sh[o.id];
      if (!on_[o.id]) {
        b.set(o);
        b.fix();
      }
      size_t from = hits.size();
      crash.con.pair(a, b);
      if (on_[o.id]) continue;
      float hard = 0;
      for (size_t q = from; q < hits.size(); q++) hard = std::max(hard, -dot(a.vel(hits[q].p) - o.v, hits[q].n));
      if (hard > .22f) {
        if (o.mode == VM_RAIL) {
          o.lane = -1;
          o.in = VehCtl();
          o.in.brk = 1;
        }
        o.mode = VM_SIM;
        o.idle = 0;
        b.pose(o);
        crash.act.push_back(o.id);
        on_[o.id] = true;
      }
    }
    if (a.c->s().cls == VC_CAR) crash.con.world(a);
  }
  solve(dt);
  people(dt);
}
// Tractor and trailer. The joint works along the road only: what would rest on the coupling is weight of the tractor already, and the trailer's nose runs on
// wheels without friction, see driveCar(). So neither the springs nor the solver ever see 16 t hanging on a point.
inline void Garage::joint(float dt) {
  for (int i : crash.act) {
    Vehicle &a = v[i];
    if (a.kind != VK_SEMI) continue;
    Vehicle *const o = mate(a);
    if (!o)
      for (Vehicle &b : v)  // backed too far without the pin in the jaws: the nose comes up against the cab
        if (b.on && b.kind == VK_TRAILER && !mate(b) && len(b.p - a.p) < 14 && under(a, b)) {
          const float in = a.local(b.at(KINGPIN)).x + 1.95f, shut = -dot(a.v - b.v, a.fwd());
          if (in > 0 && shut > 2) {  // at speed: cab and trailer both feel it
            for (Vehicle *q : {&a, &b}) q->health = std::max(0.f, q->health - (shut - 1.5f) * .02f), q->hitV = shut, q->hitT = 0;
            noiseAt(SX_CRASH, a.at({-1, 1.6f, 0}), clampf(shut * .12f, .3f, 1), .7f);
            a.jolt = std::max(a.jolt, .3f);
          }
          if (in > 0 && shut > -.3f) a.v += a.fwd() * (shut + .3f), b.v -= flat(a.fwd()) * std::max(0.f, shut * .4f), b.mode = VM_SIM, b.idle = 0;
        }
    if (!o || o->mode != VM_SIM) continue;
    Shell &s = crash.sh[i], &t = crash.sh[o->id];
    if (t.c != o || std::find(crash.act.begin(), crash.act.end(), o->id) == crash.act.end()) continue;
    const vec3 p = s.world(HITCH), q = t.world(KINGPIN), gap = flat(q - p);
    if (len(gap) > 1.2f || fabsf(q.y - p.y) > 1.3f || s.Y.y < .6f || t.Y.y < .6f) {  // torn off
      a.tow = o->tow = -1;
      noiseAt(SX_CRASH, p, .8f, .7f);
      continue;
    }
    // drawn together for good over a few ticks, by weight
    const float k = std::min(1.f, 12 * dt), w = s.im / (s.im + t.im);
    s.move += gap * (k * w), t.move -= gap * (k * (1 - w));
    const vec3 A[2] = {{1, 0, 0}, {0, 0, 1}};
    for (int it = 0; it < 10; it++)
      for (const vec3 &n : A) {
        const float J = -dot(t.vel(q) - s.vel(p), n) / (s.easy(p, n) + t.easy(q, n));
        s.push(p, n * -J), t.push(q, n * J);
      }
    // the nose of the trailer comes up against the cab
    const float bend = wrapPi(t.c->yaw() - a.yaw()), most = 1.45f;
    if (fabsf(bend) > most) {
      const float sg = sgn(bend), open = -(t.c->w.y - a.w.y) * sg;  // yaw grows against w.y
      const float want = std::min((fabsf(bend) - most) * 4, 1.f);
      if (open > -want) {
        const float d = (open + want) * sg, ia = s.i1.y, ib = t.i1.y;
        t.c->w.y += d * ib / (ia + ib), a.w.y -= d * ia / (ia + ib);
      }
    }
  }
}
inline void Garage::solve(float dt) {
  for (int i : gBoom)
    if (v[i].on && !v[i].wrecked) explode(i, v[i].driver);
  gBoom.clear();
  leaks(dt);
  resolve(crash.con.hit, dt);
  joint(dt);
  for (int i : crash.act) {
    Shell &s = crash.sh[i];
    Vehicle &c = *s.c;
    bool car = c.s().cls == VC_CAR;
    if (!(dot(c.v, c.v) < 2e4f) || !(dot(c.w, c.w) < 1e4f)) {
      c.v = c.w = {0, 0, 0};
      c.q = qaxis({0, 1, 0}, atan2f(-s.X.z, s.X.x));
      if (!(dot(c.v + s.move, s.move) < 1e4f)) s.move = {0, 0, 0};
    }
    if (float l = len(s.move); l > .14f && !s.deep) s.move *= .14f / l;  // eased apart over a few ticks: half a metre in one looked like a jump
    if (car) {
      float l = len(c.w);
      if (l > 9) {
        c.w *= 9 / l;
        l = 9;
      }
      if (l > 1e-5f) c.q = qnorm(qmul(qaxis(c.w / l, l * dt), c.q));
      c.p = s.G + c.v * dt + s.move - c.up() * c.s().cgY;
      float g = terrainY(c.p.x, c.p.z, c.p.y);
      if (c.p.y < g - 2.5f) {
        c.p.y = g + .3f;
        c.v = {0, 0, 0};
      }
    } else
      c.p += s.move;
    if (flies(c.kind) && s.bang > 12) gBoom.push_back(c.id);
    if (car && c.soft) bendStep(c, s.turnIn(c.v - s.v0), dt);
    suffer(s, culprit(s.foe >= 0 ? v[s.foe] : c));
    debris.kick(s);
  }
}
inline void Garage::write(Snap &s) const {
  for (int i = 0; i < VEH_MAX; i++) {
    const Vehicle &c = v[i];
    VehS &o = s.veh_[i];
    if (!c.on) {
      o.kind = -1;
      continue;
    }
    o.p = c.p;
    o.q = c.q;
    o.col = c.col;
    o.door = c.door;
    o.steer = c.steer;
    o.spinF = c.spin[0];
    o.spinR = c.spin[2];
    for (int k = 0; k < 4; k++) {
      o.susp[k] = c.susp[k];
      o.slide = k ? std::max(o.slide, c.slip[k]) : c.slip[k];
    }
    if (flies(c.kind)) o.ex[3] = c.run[0], o.ex[4] = c.tilt;
    if (c.kind == VK_MINIVAN) o.ex[6] = std::min(1.f, c.slid);
    if (c.kind == VK_TRAILER) o.ex[0] = c.tow >= 0 ? c.run[0] : 1;  // legs
    if (ploughs(c.kind, c.col)) o.ex[1] = c.run[1], o.ex[2] = c.recoil;  // blade, wing
    if (tows(c.kind, c.col)) o.ex[0] = c.run[0], o.ex[1] = c.run[1], o.ex[2] = c.tow + 1.f, o.ex[3] = c.recoil;  // whom the cable holds, and how slack it is
    if (hauls(c.kind, c.col)) o.ex[0] = c.run[0], o.ex[1] = (float)c.crew[0], o.ex[2] = (float)c.crew[1];
    if (c.kind == VK_PUMPER && !c.guest) {
      o.ex[0] = c.aim, o.ex[1] = c.tilt, o.ex[9] = c.used;
      if (c.jet[0] > 0 || c.jet[6] != 0) std::copy(c.jet, c.jet + 7, o.ex + 2);
      if (c.siren && c.loadT > 2) o.lights |= VL_STILL;
    }
    if (armoured(c.kind)) o.ex[0] = c.aim, o.ex[1] = std::max(c.tilt, TANK_LOW), o.ex[2] = c.recoil, o.ex[3] = c.run[0], o.ex[4] = c.run[1];
    o.lean = c.lean;
    o.rpm = c.rpm;
    o.burn = c.burn;
    o.kind = (int16_t)c.kind;
    o.dent = (int16_t)c.dent;
    o.kit = c.kit;
    o.gen = c.gen;
    o.broken = c.broken;
    o.loose = c.loose;
    o.lights = (o.lights & VL_STILL) | c.lights | (c.siren ? VL_SIREN : 0);
    o.driver = (int8_t)c.driver;
    if (c.s().cls != VC_CAR) bikeWrite(c, o);
  }
  debris.write(s);
  for (const Vehicle &c : v)
    if (c.on) {
      VehS &o = s.veh_[c.id];
      o.thr = c.in.thr != 0 ? c.in.thr : c.thr;
      o.gear = (int8_t)(c.mode == VM_SIM ? c.gear : -1);
      o.engine = c.engine;
    }
}
// ---- two wheels --------------------------------------------------------------
// Motorcycles and the BMX. On the ground a bike is a sprung body on two rolling wheels that steers by leaning; in the air it is heading, pitch and lean about
// its centre of mass; quarter pipes, rails and walls have their own ways of moving; once it has thrown its rider it is a rigid body like any other.

// Scoring lives with the other tricks in the stunts module, which comes later in the file.
static void bikeTrick(const std::string &name, float pts, bool fresh = true);  // adds a trick to the running combo; one that is not fresh adds no multiplier
static bool bikeAgain(int rail);
static void bikeDown();
static void bikeHold(float ptsPerSec, float dt);  // keeps the combo alive and growing: wheelies, grinds, burnouts
static void bikeCue(int ev);                      // marks the replay: 0 take-off, 1 trick, 2 grind or wheelie, 3 landing, 5 end of a grind. See TrickRec
static void bikeLand(bool clean);
static void bikeBail(const char *why);
static void bikeNote(const char *s);  // a small message that scores nothing

static const float BG = 11.2f;  // gravity, the same as the skateboard's
enum BikeMode { BM_ROLL, BM_QUARTER, BM_AIR, BM_GRIND, BM_WALL, BM_TUMBLE };
enum BikePose { BZ_NONE, BZ_SUPERMAN, BZ_CANCAN, BZ_NOHAND, BZ_NOFOOT, BZ_XUP, BZ_HEEL, BZ_NACNAC, BZ_CLIFF, BZ_LAZY, BZ_TABLE, BZ_BARSPIN, BZ_WHIP, BZ_WALK };  // WALK: he pushes it, standing on its left
struct BikeTune {
  float lean, leanK, steer, accel, turn, balance, spin, flip, wall, drop;
};  // steepest lean, how fast it leans, steering lock, best acceleration, cornering bonus, wheelie angle, air spin and flip speed, wall and landing speeds that
    // throw the rider
static const BikeTune BTUNE[4] = {{.98f, 7.5f, .50f, 8.8f, 1.45f, .74f, 2.4f, 5.4f, 9.0f, 14.5f},
                                  {.72f, 5.5f, .46f, 5.6f, 1.30f, .60f, 1.4f, 4.0f, 9.0f, 12.0f},
                                  {.78f, 8.0f, .62f, 3.8f, 1.35f, .66f, 1.9f, 4.8f, 8.0f, 11.5f},
                                  {.60f, 10.0f, .72f, 3.6f, 1.25f, .62f, 7.4f, 8.4f, 6.8f, 13.0f}};

struct Bike {
  uint32_t gen = 0;
  int mode = BM_ROLL, man = 0;
  float yaw = 0, th = 0, ln = 0, yawV = 0, thV = 0, lnV = 0, bank = 0, s = 0, vl = 0, vy = 0, comp[2] = {}, off = 0,
        crouch = 0;  // man: 1 wheelie or manual, -1 stoppie or nose manual. th nose up, ln right side down; s forward and vl rightward speed over the ground
  float mBal = 0, mBalV = 0, mT = 0, dist = 0, airT = 0, tl = .5f, slope = 0, th0 = 0, turn = 0, rev = 0, slip = 0, skidT = 0, burn = 0, scrape = 0, rest = 0,
        restill = 0, landT = 9, slideD = 0;
  bool wOld = false, sOld = false, manKey = false, popped = false,
       slid = false;  // tl: seconds until touchdown; slope: pitch of the ground there; rev: rest of a half turn out of a backward landing
  bool railNear = false, vert = false;
  int vq = -1;
  vec3 vp;
  float psi = 0, psiV = 0, chi = 0, vu = 0;
  quat q0;
  float blend = 1;  // over a quarter pipe: path point, turn about the ramp's normal, flip. q0, blend: eases out of the last pose
  int rail = -1, gType = 0, lastRail = -1;
  float gs = 0, gv = 0, gT = 0, bal = 0, balV = 0, gSide = 1, noGrind = 0;
  vec3 snap;  // on a rail
  vec3 wn;
  float wallT = 0;
  float barGo = 0, whipGo = 0, barAsk = 0, whipAsk = 0, still = 0;
  int barN = 0, whipN = 0, hold = 0;
  float holdT = 0;
  bool named = false;
  float ex[BX_N] = {}, crank = 0;
  int pose = 0;
  vec3 lastP, lastV, lastW, fling;
  int over = -1;
  quat lastQ;  // fling: how fast the rider leaves the bike when he is thrown; he keeps most of his speed when it stops dead. over: the car he goes over, or -1
  float railYaw = 0, railLean = 0, sleep = 0, cam = 0;
  // the player's bicycle, see cycling.h
  Legs legs;
  bool walk = false;                      // he is off it and pushes
  float grade = 0, lever = 0, trust = 1;  // rise over run under the wheels; how far the brakes are pulled; grip he has felt lately and rides by
  float wash = 0, nose = 0, noseV = 0;    // how far the front wheel has gone from under him, 1 is a fall; how far he has gone up over it, radians
  float ask = 0, heldT = 0, tip = 0;      // the lean his hands ask for, how long the key is down, how hard he tips over or stands up, rad/s2
  bool free = false;                      // leaned too far to pedal
  float rock = 0, weave = 0, stuckT = 0;
};
static Bike gBikes[VEH_MAX];
static struct {
  Input in;
  int id = -1;
} gBikeIn;  // the player's keys, for tricks

// Turns the player's keys into controls. Call once per tick for the bike being ridden.
static VehCtl bikeCtl(const Input &in, const Vehicle &c) {
  VehCtl k;
  float w = in.felt() ? in.gas : in.down[K_UP], s = in.felt() ? in.brake : in.down[K_DOWN];
  float sp = c.speed();
  if (in.pad && gBikes[c.id].walk) w = std::max(w, in.ly > .25f ? in.ly : 0), s = std::max(s, in.ly < -.25f ? -in.ly : 0);  // on foot beside it the stick walks
  k.thr = w;
  if (s > 0) {
    if (sp > .8f || w > 0)
      k.brk = c.s().cls == VC_BICYCLE && gBikes[c.id].man > 0 ? 0 : s;
    else
      k.thr = -.6f * s;
  }
  k.steer = in.felt() ? in.steer : in.across();
  k.horn = in.down[K_HORN];
  const bool legs = c.s().cls == VC_BICYCLE && sim.on;
  k.lean = (in.down[K_MANUAL] && !legs) || in.down[K_X] ? 1.f : 0;
  if (c.s().cls == VC_BICYCLE)
    k.jump = in.down[K_OLLIE], k.hand = legs && in.down[K_MANUAL];  // all he has: at the pedals, or at the brakes
  else
    k.hand = in.down[K_OLLIE];
  gBikeIn.in = in;
  gBikeIn.id = c.id;
  return k;
}

struct WheelHit {
  float lift;
  vec3 n;
  int id, surf;
};                                                       // lift: how far the wheel has to rise to clear the ground, negative in the air
static WheelHit wheelProbe(vec3 hub, vec3 f, float R) {  // a wheel is round, so kerbs and stairs lift it before the axle gets there
  static const float A[] = {0, .45f, -.45f, .9f, -.9f, 1.25f, -1.25f};
  WheelHit o{-1e9f, {0, 1, 0}, -1, 0};
  for (float a : A) {
    vec3 p = hub + f * (R * sinf(a));
    Ground g = W.ground(p.x, p.z, hub.y + .04f);
    float l = g.y - (hub.y - R * cosf(a));
    if (l > o.lift) o = {l, g.n, g.id, g.surf};
  }
  return o;
}
static float bikeGrip(int surf, vec3 p, bool on) {
  float k = surf == SF_GRASS ? .62f : surf == SF_DIRT ? .72f : surf == SF_METAL ? .85f : surf == SF_ICE ? .2f : 1.f;
  if (Snow::lies()) return std::max(.2f, Snow::at(p.x, p.z, surf, k, on, 300, p.y).grip);
  k *= 1 - .28f * gEnv.wet * (surf == SF_WOOD ? 1.3f : 1);
  return std::max(std::min(k, .2f), k * Snow::black(p.x, p.z, surf, 300, p.y));  // no less than on ice under snow
}
static bool bikeNear(const Vehicle &c) { return len(c.p - hero.p) < 70; }  // close enough to hear and to see smoke
static void bikeSfx(const Vehicle &c, int s, float vol, float pitch = 1) { snd.at(s, c.p, vol, pitch); }
static float trackYaw(const Bike &b, vec3 v) { return len(flat(v)) > .6f ? atan2f(v.z, v.x) : b.yaw; }

// True when a change of speed this large takes the rider off. Whoever hits a bike only has to change its v; the next tick throws the rider and raises EV_BAIL.
static bool bikeThrows(const Vehicle &c, vec3 dv) { return len(dv) > (c.s().cls == VC_BICYCLE ? 3.2f : 4.5f); }
struct RailAt {
  int i;
  float s;
  vec3 p, d;
};                // a place on a rail: which one, how far along, where, and which way it runs
struct BikeSim {  // one tick of one bike
  Vehicle &c;
  Bike &b;
  const VehSpec &s;
  const BikeGeo &g;
  const BikeTune &t;
  const int k;
  const bool bmx, me, real, dry;  // real: ridden as cycling.h has it. dry: his motorcycle is out of gas, he gets off and walks it
  const float dt;
  float lost = 0;
  int over = -1;
  vec3 pushed;  // lost: speed that knocking things over cost this tick; over: the vehicle it hit hardest, pushed: what that did to its own speed
  BikeSim(Vehicle &v, Bike &bb, float d)
      : c(v), b(bb), s(v.s()), g(BIKE[bikeIdx(v.kind)]), t(BTUNE[bikeIdx(v.kind)]), k(bikeIdx(v.kind)), bmx(k == 3), me(v.driver == DR_PLAYER), real(bmx && sim.drives(v.driver)), dry(!bmx && v.driver == DR_PLAYER && v.fuel <= 0), dt(d) {}
  bool hit(int key) const { return me && gBikeIn.id == c.id && gBikeIn.in.hit[key]; }
  bool down(int key) const { return me && gBikeIn.id == c.id && gBikeIn.in.down[key]; }
  vec3 F() const { return yawDir(b.yaw); }
  vec3 Rt() const { return {-sinf(b.yaw), 0, cosf(b.yaw)}; }
  float L() const { return s.axF - s.axR; }
  quat rot(float roll) const { return qmul(qmul(qaxis({0, 1, 0}, -b.yaw), qaxis({0, 0, 1}, b.th)), qaxis({1, 0, 0}, roll)); }
  void pose() {
    quat q = rot(b.ln + b.bank + b.rock);
    b.blend = std::min(1.f, b.blend + dt * 4.5f);
    c.q = b.blend < 1 ? qlerp(b.q0, q, smooth(0, 1, b.blend)) : q;
  }
  void ease() {
    b.q0 = c.q;
    b.blend = 0;
  }

  // ---- the rider comes off ----
  void thrown(float mag, const char *why, vec3 kick, vec3 spin) {
    if (c.driver >= 0) {
      gEvents.push(EV_BAIL, c.p + vec3{0, .8f, 0}, mag, c.id, c.driver);
      if (me) bikeBail(why);
      if (dot(b.fling, b.fling) == 0) b.fling = c.v;
    }
    c.driver = DR_NONE;
    c.in = VehCtl();
    b.mode = BM_TUMBLE;
    b.sleep = 0;
    b.man = 0;
    b.vert = false;
    b.rail = -1;
    c.v += kick;
    c.w = spin;
    for (float &e : b.ex) e = 0;
    b.pose = 0;
    b.crank = 0;
    c.health = std::max(.05f, c.health - mag * .012f);
    bikeSfx(c, mag > 7 ? SX_CRASH : SX_BAIL, sat(mag / 14) * .7f + .25f);
    if (mag > 9 && k == 0) c.broken |= 1u << VP_LAMP_L;
  }
  void fall(float mag, const char *why) {
    vec3 f = F(), r = Rt();
    float sd = b.ln != 0 ? sgn(b.ln) : 1;
    thrown(mag, why, {0, .8f, 0}, f * (sd * 3.2f) + r * (sgn(b.thV) * std::min(3.f, fabsf(b.thV))) + vec3{0, -b.yawV * .4f, 0});
  }

  // Pushes the bike out of walls and other vehicles. Returns the speed it met them with, and the way out in n.
  float walls(vec3 &n, bool &jam) {
    float worst = 0;
    int met = 0;
    over = -1;
    pushed = {0, 0, 0};
    vec3 way, at, f = F() * cosf(b.th);
    const float rad = bmx ? .22f : .28f, step = b.mode == BM_AIR ? .40f : bmx ? .24f : .37f;
    n = {0, 0, 0};
    vec3 vel = c.v;
    if (b.mode == BM_AIR && (fabsf(cosf(b.th)) < .5f || b.vert)) f = f * .3f;
    for (float x : {s.axF + s.wheelR - rad, 0.f, s.axR - s.wheelR + rad}) {
      vec3 q = c.p + f * x, q0 = q, w;
      q.y = c.p.y + x * sinf(b.th);
      if (b.mode == BM_AIR)
        q.y = std::max(q.y, c.p.y - .3f);
      else if (x != 0)
        for (float y = c.p.y, u = .16f;; u += .16f) {
          u = std::min(u, fabsf(x));
          Ground gr = W.ground(c.p.x + f.x * sgn(x) * u, c.p.z + f.z * sgn(x) * u, y + step);
          y = std::max(y - .16f, gr.y);
          if (u >= fabsf(x)) {
            q.y = std::max(q.y, y);
            break;
          }
        }  // stairs are climbed one at a time
      vec3 q1 = q;
      int who = -1;
      if (b.mode != BM_QUARTER && W.collide(q, rad, step, 1.35f, w, -1, &who)) {
        float vn = -dot(vel, w);
        int pi = W.sol[who].prop;
        if (pi >= 0 && gives(W.props[pi].kind, vn, s.mass)) {
          topple(pi, q + w * -rad + vec3{0, .5f, 0}, w, vn, vel, c.driver);
          float m = PROPS[W.props[pi].kind].mass;
          lost += vn * m / (m + s.mass);
        } else {
          vec3 d = flat(q - q1);
          c.p += d;
          if (vn > worst) {
            worst = vn;
            over = -1;
          }
          n += w;
          met++;
        }
      }
      for (auto &o : cars.v) {
        if (!o.on || o.id == c.id || fabsf(o.p.x - q0.x) > 7 || fabsf(o.p.z - q0.z) > 7) continue;
        const VehSpec &e = o.s();
        vec3 l = o.local(c.p + f * x + vec3{0, .4f, 0});
        if (l.y > e.cy + e.half.y * (o.s().cls == VC_CAR ? .85f : 1.f) || l.y < -1) continue;
        float dx = e.half.x + rad - fabsf(l.x), dz = e.half.z + rad - fabsf(l.z);
        if (dx <= 0 || dz <= 0) continue;
        vec3 w2 = dx < dz ? o.dir({sgn(l.x), 0, 0}) : o.dir({0, 0, sgn(l.z)});
        c.p += flat(w2) * std::min(dx, dz);
        float vn = -dot(vel - o.v, w2);
        if (vn > worst) {
          worst = vn;
          over = o.id;
          way = w2;
          at = q0 + vec3{0, .6f, 0} - w2 * rad;
        }
        n += w2;
      }
    }
    jam = met > 1 && len(n) < .7f;
    if (len(n) > .01f) n = norm(flat(n));
    if (over >= 0) shove(cars.v[over], way, at, worst);
    return worst;  // jam: pushed from both ends at once
  }
  // One blow between the bike and a vehicle, shared out by their masses: a car sweeps a bike away and hardly slows, a bike that rides into a car stops.
  void shove(Vehicle &o, vec3 w, vec3 at, float vn) {
    const VehSpec &e = o.s();
    const bool car = e.cls == VC_CAR;
    if (vn > (car ? 4.f : 1.f)) {
      if (o.mode == VM_RAIL) {
        o.lane = -1;
        o.in = VehCtl();
        o.in.brk = 1;
      }
      o.mode = VM_SIM;
      o.idle = 0;
    }
    const bool moves = o.mode == VM_SIM;
    const float j = vn * 1.12f / (1 / s.mass + (moves ? 1 / e.mass : 0.f));
    pushed = w * (j / s.mass);
    if (vn > 3 && c.driver >= 0) gEvents.push(EV_CRASH, at, o.id == hero.veh ? j / e.mass : vn, o.id, c.driver);  // the player: what he feels of it in there; law and witnesses go by how hard it was rammed
    if (vn > 4 && car) {
      cars.hurt(o.id, at, -w, std::min(s.mass / 1500, vn * .009f * std::min(1.f, .35f + s.mass / 260)), c.driver);
      o.w.y += dot(cross(at - o.p, w * -j), vec3{0, 1, 0}) / (e.mass * e.half.x * e.half.x * .6f);
    }
    if (moves) o.v -= w * (j / e.mass);
  }
  // A glancing blow is steered along, and he holds on through a harder one of those; a square one stops the bike or throws the rider.
  bool bump(vec3 &vel) {
    kickCones(c.p, c.v, c.driver);
    vec3 n;
    bool jam = false;
    lost = 0;
    float hit = walls(n, jam);
    if (lost > 0) {
      float v = len(vel);
      vel *= std::max(0.f, 1 - lost * 1.2f / std::max(v, 1.f));
      c.health = std::max(.05f, c.health - lost * .006f);
      if (lost > t.wall * .6f && c.driver >= 0) {
        c.v = vel;
        thrown(lost, "Slammed!", {0, 2.4f, 0}, Rt() * -3.f);
        return true;
      }
    }
    vel += pushed;
    const bool swept = over >= 0 && c.driver < 0 && std::max(len(pushed), len(flat(vel))) > .3f;  // nobody holds it up: a shove is enough
    if (jam && !swept) vel *= expf(-14 * dt);
    if (len(n) < .5f) return false;
    float vn = dot(vel, n);
    if (vn < 0) vel -= n * (vn * 1.12f);
    if (hit <= 1.2f && !swept) return false;
    bikeSfx(c, hit > 4 ? SX_CRASH : SX_THUD, sat(hit / 12) * .8f + .1f);
    if (hit > 2.5f) {
      fx.sparks(c.p + n * -.4f + vec3{0, .5f, 0}, vel, (int)hit);
      if (c.driver >= 0) gEvents.push(EV_CRASH, c.p, hit, c.id, c.driver);
      c.health = std::max(.05f, c.health - hit * .006f);
    }
    if (swept || (hit > t.wall * (1 + .55f * sat(1 - hit / (len(b.lastV) * .6f + .1f))) && c.driver >= 0)) {
      c.v = vel;
      b.fling = b.lastV * .72f + n * (.6f + (over >= 0 ? .7f * std::max(0.f, dot(vel, n)) : 0));  // whoever is run into goes with the car
      b.over = over;
      vec3 up{0, 2.2f + hit * .10f, 0};
      thrown(hit, "Slammed!", up, cross(vec3{0, 1, 0}, n) * -(hit * .35f) + vec3{0, sgn(cross(n, vel).y) * 2, 0});
      return true;
    }
    float a = atan2f(vel.z, vel.x), d = wrapPi(a - b.yaw);
    if (len(flat(vel)) > 1.5f && fabsf(d) < 1.2f) b.yaw += d * .5f;
    return false;
  }

  // ---- taking off ----
  void toAir(bool pop) {
    b.mode = BM_AIR;
    b.airT = 0;
    b.vert = false;
    b.popped = pop;
    b.th0 = b.th;
    b.turn = 0;
    b.wOld = down(K_UP);
    b.sOld = down(K_DOWN);
    b.man = 0;
    b.barN = b.whipN = 0;
    b.yawV *= pop ? .3f : .15f;
    b.off = 0;
    b.rev = 0;
    b.ex[BX_BACK] *= .5f;
    if (me && (pop || c.v.y > 1.6f)) bikeCue(0);
    predict();
  }
  void hop(float ch) {
    float up = real ? lerp(2.1f, 5.0f, ch) : 2.9f + 2.4f * ch;
    if (real) hero.stamina = std::max(0.f, hero.stamina - .02f * ch);
    c.v = F() * b.s + Rt() * b.vl + vec3{0, std::max(b.vy, 0.f) * .55f + up, 0};
    b.thV = 1.7f;
    toAir(true);
    b.crouch = 0;
    bikeSfx(c, SX_POP, .4f + .3f * ch, .8f);
  }
  void predict() {  // where and when the wheels come down
    vec3 p = c.p, v = c.v;
    const float h = .05f;
    b.tl = 3;
    b.slope = 0;
    b.railNear = false;
    RailAt ra;
    for (int i = 0; i < 60; i++) {
      vec3 q = p + v * h;
      if (me && bmx && v.y < 1 && i < 16 && !b.railNear) b.railNear = findRail(p, .9f, -.3f, .35f, ra);
      v.y -= BG * h;
      Ground gr = W.ground(q.x, q.z, std::max(p.y, q.y) + .3f);
      if (q.y <= gr.y && v.y < 0) {
        b.tl = i * h;
        vec3 f = F();
        b.slope = clampf(atan2f(-dot(gr.n, f), gr.n.y), -.8f, .8f);
        return;
      }
      p = q;
    }
  }

  // Too much front brake: the road holds the wheel, he goes on. g: braking, m/s2. True: he has gone over.
  bool over_(float g, bool held) {
    if (b.s < .4f) held = false;  // levers pulled on a bike that stands: nothing carries him on
    if (!held && b.nose <= 0) return false;
    if (b.nose <= 0 && g * Legs::HIGH <= Legs::G * Legs::BEHIND) return false;
    if (!held) g = 0;
    b.noseV += ((g * Legs::HIGH - Legs::G * Legs::BEHIND) + (g * Legs::BEHIND + Legs::G * Legs::HIGH) * sinf(b.nose)) / 1.2f * dt;
    if (!held && fabsf(b.s) < 1.2f && b.noseV > -1) b.noseV = -1;
    b.nose = std::max(0.f, b.nose + b.noseV * dt);
    if (b.nose <= 0) b.noseV = 0;
    if (b.nose < .75f) return false;
    c.v = F() * b.s;
    b.nose = b.noseV = 0;
    thrown(2 + fabsf(b.s) * .7f, "Over the bars!", {0, 1.2f, 0}, Rt() * -3.5f);
    return true;
  }

  // ---- both wheels (or one) on the road ----
  void roll() {
    const float ax[2] = {s.axF, s.axR}, tr[2] = {g.susF, g.susR}, R = s.wheelR, k2 = -s.axF * s.axR * (bmx ? 1.15f : 1.f), h = s.cgY;
    float ct = cosf(b.th), st = sinf(b.th), sumN = 0, tq = 0, push = 0;
    vec3 f = F(), r = Rt();
    WheelHit w[2];
    bool on[2];
    float mu = 0;
    for (int i = 0; i < 2; i++) {
      float hy = R - BIKE_SAG * tr[i], X = ax[i] * ct - hy * st;
      vec3 hub = c.p + f * X;
      hub.y = c.p.y + ax[i] * st + hy * ct;
      w[i] = wheelProbe(hub, f, R);
      float comp = std::max(0.f, w[i].lift), share = (i ? s.axF : -s.axR) / L(), sag = BIKE_SAG * tr[i], cv = clampf((comp - b.comp[i]) / dt, -5, 5);
      on[i] = comp > 0;
      float N = on[i] ? std::max(0.f, share * (BG / sag * comp + (cv < 0 ? 2.0f : 1.0f) * sqrtf(BG / sag) * cv) +
                                          std::max(0.f, comp - tr[i]) * (cv < 0 ? 300 : 1500) * share)
                      : 0;
      b.comp[i] = comp;
      // the rider shifts his weight, so a bump alone never tips the bike over
      float arm = X + h * st;
      if (!b.man && c.driver >= 0) arm = i ? std::min(arm, -.10f) : std::max(arm, .10f);
      float rn = 1 + arm * arm / k2;
      if (comp > tr[i] + .03f) {
        float e = comp - tr[i] - .03f;
        c.p.y += e / rn;
        b.th += e * arm / k2 / rn;
        float vn = b.vy + b.thV * arm;
        if (vn < 0) {
          float dv = -vn / rn;
          b.vy += dv;
          b.thV += dv * arm / k2;
        }
        b.comp[i] = tr[i] + .03f;
      }
      sumN += N;
      tq += N * arm / k2;
      float nf = dot(w[i].n, f) * w[i].n.y, lo = std::min(N, BG * share * 1.2f);
      push += (lo + (N - lo) * .4f) * nf;
      mu = std::max(mu, bikeGrip(w[i].surf, hub, w[i].id >= 0));
      c.contact[i ? 2 : 0] = on[i];
    }
    bool gr = on[0] || on[1];
    if (gr && Snow::lies()) c.slick = mu; else if (gr) c.slick = std::max(.2f, Snow::black(c.p.x, c.p.z, w[1].surf, 300, c.p.y));
    if (!gr) mu = 0;
    b.vy = std::min(b.vy + (sumN - BG) * dt, .5f * fabsf(b.s) + 1.2f);
    if ((b.landT += dt) < .22f && w[0].n.y > .97f && w[1].n.y > .97f && gr) b.vy = std::min(b.vy, .7f);  // the rider soaks up a landing
    // engine, brakes and drag
    const VehCtl &in = c.in;
    float sp = b.s, asp = fabsf(sp), a = 0, dec = 0, hold = 0;  // hold: m/s2 of the brakes
    bool drive = on[1] && c.driver >= 0;
    const bool hand = in.hand && !bmx;
    if (dry) {
      if (asp < 1.6f && gr) b.walk = true;
      c.engine = drive = false;
    }
    if (real) {
      if (hit(K_BOARD) && (b.walk || asp < 3) && b.crouch <= 0) b.walk = !b.walk, b.man = 0, b.stuckT = 0;
      if (gr) b.grade = damp(b.grade, clampf(-dot(w[0].n + w[1].n, f) / std::max(.3f, w[0].n.y + w[1].n.y), -.6f, .6f), 7, dt);
      b.lever = in.brk > b.lever ? std::min(in.brk, b.lever + 5 * dt) : std::max(in.brk, b.lever - 9 * dt);
      push *= Legs::G / BG;
      const Snow::Feel sn = Snow::lies() ? Snow::at(c.p.x, c.p.z, w[1].surf, 1, w[1].id >= 0, s.mass, c.p.y) : Snow::Feel();
      const float soft = Snow::lies() ? sn.drag : surfaceDrag(w[1].surf, s.mass);
      if (b.walk) {  // beside it at a walk, trotting with SHIFT; he carries what the wheels do not climb
        push = 0;
        const float to = !gr ? sp : in.thr > 0 ? (in.hand ? 2.5f : 1.4f) * in.thr * (1 - .45f * sat(fabsf(b.grade) * 2.5f)) : in.thr < 0 || in.brk > 0 ? sp > .1f && in.brk > 0 ? 0 : -.7f : 0;
        a = clampf((to - sp) * 8, -5, 5);
        b.legs.rpm = b.legs.watts = 0;
        hero.stamina = std::min(1.f, hero.stamina + dt / 80);
      } else {
        b.free = fabsf(b.ln) > (b.free ? .26f : .33f);  // the inner pedal has to clear the road: he holds it up and rolls
        const float ask = drive && in.thr > 0 && b.crouch <= 0 && !b.man && !b.free ? in.hand ? 2 : 1 : 0;
        float N_ = b.legs.push(sp, b.grade, ask, hero.stamina, dt, in.thr);
        if (ask > 0 && sp < 1.2f) N_ = std::max(N_, 250 * in.thr * (1 - std::max(sp, 0.f) / 1.2f));  // a foot on the ground helps
        a = std::min(N_ / s.mass, mu * Legs::G * .6f);
        if (drive && in.thr < 0 && sp < .3f && sp > -.9f) a = -1.6f;
        const float head = -dot(breeze(gEnv.hour, gEnv.day, gTime), f) * (gTown.on ? 1.f : 0.f);
        dec = Legs::drag(s.mass, asp, head * (sp < 0 ? -1 : 1), soft, in.hand && in.thr > 0) / s.mass + 1.1f * b.ln * b.ln * sat(asp / 3);  // tyres that go round a bend scrub
        const bool hard = in.hand && b.lever > .5f && on[0];
        hold = std::min(b.lever * (hard ? .60f : .46f) * (1 - .22f * sat(gEnv.wet)), (hard ? 1.f : .85f) * mu) * Legs::G;  // both levers, as much as keeps the rear wheel down; with SHIFT all he can
        if (!hard) hold = std::min(hold, Legs::G * sqrtf(std::max(.004f, .81f * mu * mu - tanf(b.ln) * tanf(b.ln))));  // in a bend he pulls only what the tyres have left
        if (in.thr < 0 && sp > 0) hold = std::max(hold, .3f * mu * Legs::G);  // S held at a stop on a slope
        if (b.man) hold *= .4f;
        dec += hold;
        b.stuckT = ask > 0 && sp < 1 && b.grade > .06f ? b.stuckT + dt : 0;
        if (b.stuckT > 1.2f) gDash.hint(gBikeIn.in.felt() ? "Too steep? Down on the cross: get off and push" : "Too steep? Press G to get off and push", .2f);
      }
    } else if (b.walk) {
      a = gr ? clampf(((in.thr > 0 ? 1.15f * in.thr : in.thr < 0 ? -.6f : 0) - sp) * 8, -600 / s.mass, 600 / s.mass) : 0;
      if (in.thr == 0) dec += 3;  // his hand is on the brake
    } else if (drive && in.thr > 0) {
      a = std::min(s.power * 1000 / s.mass / std::max(asp, bmx ? 3.f : 5.f), t.accel) * in.thr * std::min(1.f, mu * 1.1f);
      if (sp > s.vmax) a = 0;
      if (b.man > 0) a *= .45f;
    } else if (drive && in.thr < 0 && sp > -1.6f)
      a = sp > .3f ? 0 : -2.5f;
    bool burn = !bmx && c.driver >= 0 && in.thr > .5f && (in.brk > .3f || hand) && asp < 2.2f && on[1];
    if (burn) {
      a = 0;
      sp = damp(sp, .4f, 6, dt);
    }
    if (!real && !b.walk) dec += (bmx ? .18f : in.thr > 0 ? .1f : .9f) + (s.power * 1000 / s.mass / (s.vmax * s.vmax * s.vmax)) * asp * asp;
    if (!burn && !real)
      dec += (in.thr < 0 && sp > .3f ? .5f * s.brake * BG : 0) +
             in.brk * s.brake * BG * mu *
                 (b.man < 0   ? .55f
                  : b.man > 0 ? .30f
                              : .92f) +
             (hand ? .42f * BG * mu : 0);
    if (!real) dec += surfaceDrag(w[1].surf, s.mass) * BG;
    if (c.driver < 0) dec += 2.5f;
    if (!gr) dec = 0;
    sp += (a + push) * dt;
    float cut = std::min(fabsf(sp), dec * dt);
    if (!(burn && fabsf(sp) < .5f)) sp -= sgn(sp) * cut;
    if (gr) b.slope = 0;
    bool still = fabsf(sp) < .30f && in.thr == 0 && fabsf(push) < 5;
    if (still) sp = 0, b.vl *= .8f;
    // lean first, then the turn follows
    float dir = sgn(sp), lock = tanf(real ? .60f : t.steer), gl = real ? Legs::G : BG * t.turn, most = t.lean * std::min(1.f, .45f + .55f * mu);
    if (real) {  // he leans as far as he trusts the road: a patch he has not felt yet can still take the wheel away
      if (gr) b.trust = damp(b.trust, mu, mu < b.trust ? 2.4f : 3.5f, dt);
      most = std::min(.47f, atanf(b.trust * (Snow::lies() ? .50f : .55f)));
      // A key asks for a lean, not for a turn. It grows while the key is down: 17 degrees after two thirds of a second, more only when held on or with SHIFT.
      const bool on_ = in.steer != 0 && c.driver >= 0 && !b.walk;
      b.heldT = on_ && in.steer * b.ask >= 0 ? b.heldT + dt : 0;
      const float ring = atanf(sp * sp / (Legs::G * 1.6f));
      if (gBikeIn.in.felt()) {  // a stick says how far, and his body follows
        const float to = on_ ? in.steer * std::min(most, ring) : 0, go = (in.hand ? 1.2f : .9f) * dt;
        b.ask += clampf(to - b.ask, -go, go), b.heldT = 0;
      } else {
        const float top = std::min(b.heldT > .9f || in.hand ? most : std::min(.30f, most * .8f), ring);  // and never a circle under 1.6 m
        if (on_ && in.steer * b.ask >= 0) {
          const float now = fabsf(b.ask), up = (now < .28f ? .60f : .22f) * (in.hand ? 1.3f : 1);
          b.ask = in.steer * (now > top ? std::max(top, now - .9f * dt) : std::min(top, now + up * dt));
        } else b.ask -= sgn(b.ask) * std::min(fabsf(b.ask), .8f * dt);
      }
    }
    float lim = std::min(most, atanf(sp * sp * lock / (L() * gl)));
    float want = real ? b.ask : in.steer * lim;  // towards the middle of the circle, also backwards: the turn below takes dir, twice would cancel out
    if (hand && asp > 4) want *= .8f;
    if (c.driver < 0) want = 0;
    if (b.man) want *= .55f;
    want -= b.slip * .25f;
    if (real && c.driver >= 0 && !b.walk) {  // too slow to stay up by itself: he saws at the bars
      const float k_ = sat((2.7f - asp) / 1.9f) * sat(asp * 1.5f);
      b.weave += dt * (4.1f + sinf(gTime * .9f));
      want += k_ * (.030f + (in.thr > 0 ? .012f : 0)) * sinf(b.weave);
    }
    if (real) {
      const float K = 6.5f, tip = K * K * (want - b.ln) - 2 * K * b.lnV;
      b.lnV += tip * dt;
      b.tip = damp(b.tip, clampf(tip, -4, 4), 9, dt);  // arms and hips give: key by key the bars would twitch
    } else
      b.lnV += (t.leanK * t.leanK * (want - b.ln) - 1.7f * t.leanK * b.lnV) * dt;
    b.ln += b.lnV * dt;
    float om = gl * tanf(b.ln) / std::max(asp, .6f) * dir, cap = asp * lock / L() * 1.1f;
    // The road under the tyres is what tips him: to fall to the right they first go a touch to the left, and to stand up they turn in under him. What is left over bends the path.
    if (real) om = (gl * tanf(b.ln) - .45f * b.tip * sat((asp - 1.2f) / 2) * sat(b.landT * 4 - .5f)) / std::max(asp, .6f) * dir, cap = asp / 1.5f;
    om = clampf(om, -cap, cap) * (real ? 1 : 1 + .22f * in.brk * sat(asp / 8 - .3f));
    if (b.walk) om = in.steer * (real ? 1.7f : 1.1f * sat(.2f + asp)) * (sp < -.1f ? -1 : 1), b.ln = damp(b.ln, 0, 8, dt), b.lnV = 0;
    else if (real && gr && c.driver >= 0) {
      const float need = fabsf(asp * om), has = sqrtf(std::max(.02f, mu * mu * Legs::G * Legs::G - hold * hold));
      if (need > has) om *= has / need, b.wash += (1.5f + 2.5f * (need / has - 1)) * dt;
      else b.wash = std::max(0.f, b.wash - 1.6f * dt);
      if (b.wash > 1) {
        b.wash = 0;
        if (asp > 2.4f) {
          c.v = f * sp;
          fall(asp * .55f, "The front wheel slid away!");
          return;
        }
      }
    }
    if (!on[0] && !b.man) om *= .3f;
    if (!gr) om = b.yawV;
    // tyres: enough grip for any lean, unless the rear is locked or spinning; a slide settles at an angle that can be held
    bool lock2 = gr && asp > 3 && hand && !b.man;
    b.slid = lock2;
    if (lock2) {
      float k3 = in.steer * b.slip < 0 ? 1 - sat((fabsf(b.slip) - .45f) / .45f) : 1.f;
      om = om * k3 + (in.steer * 1.5f * sat(asp / 9) + b.ln * .4f) * k3;
    }
    if (burn) {
      om += in.steer * 2.3f;
      b.burn += dt;
    } else
      b.burn = 0;
    if (b.rev != 0) {
      float d = sgn(b.rev) * std::min(fabsf(b.rev), 8.5f * dt);
      b.rev -= d;
      om = d / dt;
    }
    b.yaw += om * dt;
    b.yawV = om;
    f = F();
    r = Rt();
    {
      float ca = cosf(om * dt), sa = sinf(om * dt), s2 = sp * ca + b.vl * sa, l2 = b.vl * ca - sp * sa;
      sp = s2;
      b.vl = l2;
    }
    b.slip = asp > 1.5f ? atan2f(b.vl, std::max(fabsf(sp), .1f)) : 0;
    if (gr) {
      float grip = b.rev != 0 ? .06f : lock2 ? .62f : fabsf(b.slip) > .25f ? .95f : 3.2f;
      float d = std::min(fabsf(b.vl), grip * s.grip * mu * BG * dt);
      b.vl -= sgn(b.vl) * d;
      if (!lock2 && b.rev == 0 && fabsf(b.slip) > .06f) {
        float al = b.slip * 3.4f * dt;
        b.yaw += al;
      }
    }
    if (gr && b.rev == 0 && c.driver >= 0 && fabsf(b.slip) > (bmx ? 1.0f : .72f) && len(vec2{sp, b.vl}) > (bmx ? 5.f : 9.f)) {
      c.v = f * sp + r * b.vl + vec3{0, b.vy, 0};
      float sl = b.slip;
      if (!lock2 && fabsf(sl) < 1.15f && !bmx && fabsf(sl) > .86f && len(c.v) > 14) {
        thrown(len(c.v), "High side!", {0, 3.4f, 0}, f * (sgn(sl) * -6.5f) + vec3{0, -sgn(sl) * 2, 0});
        return;
      }
      if (fabsf(sl) > 1.1f) {
        thrown(len(c.v) * .7f, "Low side!", {0, .3f, 0}, f * (sgn(sl) * 4.f));
        return;
      }
    }
    // wheelies and stoppies are a balancing act, like manuals on the board
    balance(sp, on);
    if (b.mode != BM_ROLL) return;
    if (!b.man) {
      float ac = (a - (gr && !still ? dec : 0) * dir);
      b.thV += (tq + ac * h / k2 * (bmx ? .10f : .16f)) * dt;
      if (on[1] && !on[0] && b.th > b.slope + .10f) b.thV -= (bmx ? 13.f : 8.f) * dt;
      if (on[0] && !on[1] && b.th < -.10f) b.thV += (bmx ? 13.f : 8.f) * dt;
    }
    if (!b.man && b.th > .8f) {
      b.thV -= (b.th - .8f) * 90 * dt;
      b.thV *= expf(-9 * dt);
    }
    b.thV *= expf(-(gr ? 1.6f : .1f) * dt);
    if (real && !b.man) {
      b.s = sp;
      if (over_(hold, on[0] && b.lever > .3f)) return;
      if (b.nose > .02f) b.thV += (320 * (atanf(b.grade) - b.nose - b.th) - 34 * b.thV) * dt;
    }
    // the body moves about its centre of mass
    float cy = c.p.y + h * cosf(b.th) + b.vy * dt, st0 = sinf(b.th);
    b.th += clampf(b.thV, -12, 12) * dt;
    c.p.y = cy - h * cosf(b.th);
    c.p += f * (h * (sinf(b.th) - st0));
    b.th = clampf(b.th, -1.5f, 1.6f);
    b.s = sp;
    c.v = f * sp + r * b.vl + vec3{0, b.vy, 0};
    c.p += flat(c.v) * dt;
    b.bank = damp(b.bank, clampf(-dot((w[0].n + w[1].n) * .5f, r), -.6f, .6f) * -.55f * (gr ? 1.f : 0.f), 8, dt);
    if (bump(c.v)) return;
    b.s = dot(c.v, F());
    b.vl = dot(c.v, Rt());
    if (c.driver >= 0 && fabsf(b.th) > 1.45f) {
      fall(5, b.th > 0 ? "Looped it!" : "Over the bars!");
      return;
    }
    if (gr) {
      b.off = 0;
      Ground deep = W.ground(c.p.x, c.p.z, c.p.y + .5f);
      if (deep.y > c.p.y + .20f && !b.man) c.p.y = deep.y - .02f;
    } else if ((b.off += dt) > (b.vy > 1 ? .02f : .05f)) {
      toAir(false);
      return;
    }
    rollExtras(burn, lock2, w[1].surf, on);
    if (b.mode == BM_ROLL) quarterEntry(w);
  }
  void balance(float &sp, const bool *on) {
    bool key = c.in.lean > .5f && c.driver >= 0 && !b.walk;
    if (!key) b.manKey = false;
    float asp = fabsf(sp);
    if (key && !b.manKey && !b.man && on[1] && sp > (bmx ? 1.5f : 2.5f) && b.rev == 0) {
      b.manKey = true;
      b.man = c.in.brk > .5f ? -1 : 1;
      b.mT = b.dist = 0;
      b.mBal = 0;
      b.mBalV = 0;
      b.wOld = down(K_UP);
      b.sOld = down(K_DOWN);
      if (me) {
        bikeCue(2);
        bikeTrick(bmx ? (b.man > 0 ? "Manual" : "Nose Manual") : b.man > 0 ? "Wheelie" : "Stoppie", bmx ? 80 : 100);
      }
    }
    if (!b.man) return;
    b.mT += dt;
    b.dist += asp * dt;
    b.wOld = b.wOld && down(K_UP);
    b.sOld = b.sOld && down(K_DOWN);
    float in_ = me ? (down(K_UP) && !b.wOld ? 1.f : 0) - (down(K_DOWN) && !b.sOld ? 1.f : 0) : -b.mBal * 2;
    if (bmx && me) in_ = -in_;
    if (b.man < 0)
      in_ = down(K_UP)                ? -1.f
            : down(K_DOWN) && !b.sOld ? 1.f
                                      : 0;  // gas lifts a motorcycle's front wheel and the brake drops it; on the BMX the rider leans back and forward
    float hard = .9f + b.mT * .16f, drift = sinf(b.mT * 2.1f + c.gen) * .5f + sinf(b.mT * 3.7f + 1) * .35f;
    b.mBalV = damp(b.mBalV, (b.mBal * 1.5f + drift * .55f) * hard, 6, dt);
    b.mBal += (b.mBalV + in_ * 2.2f) * dt;
    if (b.mT < .35f) b.mBal *= .97f;
    float target = b.man > 0 ? t.balance + b.mBal * .36f : -(bmx ? .48f : .56f) - b.mBal * .34f;
    b.thV += (62 * (target - b.th) - 14.5f * b.thV) * dt;
    if (b.man < 0 && !bmx) sp -= std::min(sp, 2.6f * dt);
    if (me) bikeHold(bmx ? 110 : 60 + asp * 7, dt);
    bool lost = b.mBal < -1, over = b.mBal > 1;
    if (over) {
      b.thV = b.man > 0 ? 3.5f : -3.5f;
      c.v = F() * sp + vec3{0, 1, 0};
      b.s = sp;
      thrown(3 + asp * .5f, b.man > 0 ? "Looped it!" : "Over the bars!", F() * (b.man > 0 ? -.5f : 1.f), Rt() * b.thV * 1.2f);
      return;
    }
    if (!key || lost || asp < (b.man < 0 ? .8f : bmx ? .8f : 1.8f) || (b.man > 0 ? !on[1] : !on[0])) {
      if (b.man > 0 && !on[1] && b.mT < .3f) return;
      if (me && !bmx && b.dist > 12) bikeTrick(std::string(b.man > 0 ? "Wheelie " : "Stoppie ") + farText(b.dist), b.dist * 4);
      if (me && lost) bikeNote("Lost it");
      b.man = 0;
    }
  }
  void rollExtras(bool burn, bool lock2, int surf, const bool *on) {
    float asp = fabsf(b.s);
    if (bmx) {
      bool h = c.in.jump && c.driver >= 0 && !b.walk;
      if (h)
        b.crouch = std::min(1.f, b.crouch + dt / .32f);
      else if (b.crouch > 0) {
        if (on[0] || on[1]) {
          hop(b.crouch);
          return;
        }
        b.crouch = 0;
      }
    }
    b.skidT += dt;
    vec3 rear = c.p + F() * s.axR + vec3{0, .06f, 0};
    bool skid = (lock2 && asp > 3) || (fabsf(b.slip) > .22f && asp > 3) || (c.in.brk > .9f && asp > 9 && !b.man);
    if (skid && b.skidT > .34f) {
      b.skidT = 0;
      bikeSfx(c, SX_SKID, bmx ? .12f : .30f, bmx ? 1.5f : 1.1f);
    }
    if (!bmx && bikeNear(c) && c.slick > .5f && (burn || (skid && surf != SF_GRASS)))
      for (int n = fx.rate(6, burn ? 55 : 34, dt); n > 0; n--)
        fx.smoke(rear, F() * (burn ? -1.6f : b.s * .2f) + vec3{0, .7f, 0}, burn ? 1.1f : .7f, .12f, burn ? 1.8f : 1.1f);
    if (Snow::lies()) {
      if (on[1]) Snow::trail(c);
    } else if (surf == SF_GRASS || surf == SF_DIRT) {
      if (asp > 4 && bikeNear(c))
        for (int n = fx.rate(7, asp * 1.2f, dt); n > 0; n--) fx.burst(rear, F() * -1.f + vec3{0, 1.2f, 0}, 1, .8f, {.30f, .22f, .14f}, .7f, .035f, 2, 9, .7f);
    }
    if (burn) {
      if (b.skidT > .3f) {
        b.skidT = 0;
        bikeSfx(c, SX_SKID, .28f, 1.25f);
      }
      if (me && b.burn > .5f) {
        if (b.burn - dt <= .5f) {
          bikeCue(2);
          bikeTrick("Burnout", 100);
        }
        bikeHold(90, dt);
      }
    }
    if (lock2 && fabsf(b.slip) > .18f) {
      b.slideD += len(vec2{b.s, b.vl}) * dt;
      if (me && b.slideD > 6) {
        if (!b.named) {
          b.named = true;
          bikeCue(2);
          bikeTrick("Powerslide", 80);
        }
        bikeHold(70, dt);
      }
    } else {
      if (me && b.named && b.slideD > 14) bikeTrick("Powerslide " + farText(b.slideD), b.slideD * 5);
      b.slideD = 0;
      b.named = false;
    }
    if (!bmx && asp > 7 && fabsf(b.ln) > t.lean * .93f && bikeNear(c)) {
      for (int n = fx.rate(8, 40, dt); n > 0; n--) fx.sparks(c.at({-.25f, .1f, sgn(b.ln) * .3f}), c.v, 1);
      if ((b.scrape += dt) > .25f) {
        b.scrape = 0;
        bikeSfx(c, SX_SCRAPE, .10f, 1.3f);
      }
    }  // pegs touch down
  }

  // ---- quarter pipes: the wheels follow the curve ----
  void quarterEntry(const WheelHit *w) {
    int qi = -1;
    for (int i = 0; i < 2; i++)
      if (w[i].id >= 0 && W.sol[w[i].id].t == SOL_QUARTER) qi = w[i].id;
    if (qi < 0) {
      b.vq = -1;
      return;
    }
    const Solid &q = W.sol[qi];
    float u, v;
    q.local(c.p.x, c.p.z, u, v);
    if (fabsf(v) > q.hz || u > q.hx || u < -q.hx - s.axF - .15f) return;
    if (c.p.y > q.yb - .15f) return;
    b.mode = BM_QUARTER;
    b.vq = qi;
    b.man = 0;
    b.vp = c.p;
    b.vp.y = quarterTop(q, c.p);
    b.s = b.s / std::max(.4f, cosf(b.th));
    b.vl = 0;
    b.rev = 0;
    ease();
    b.blend = .45f;
  }
  static float quarterTop(const Solid &q, vec3 p) {
    float u, v;
    q.local(p.x, p.z, u, v);
    return u < -q.hx ? q.ya : q.top(u);
  }
  // Walks along the surface from p; past the coping it carries on straight. d is updated to the final direction.
  vec3 along(const Solid &q, vec3 p, vec3 &d, float dist) const {
    const int N = 6;
    float h = dist / N;
    for (int i = 0; i < N; i++) {
      float u, v, sl = 0;
      q.local(p.x, p.z, u, v);
      if (u > q.hx) {
        p += d * h;
        continue;
      }
      if (u > -q.hx) q.top(u, &sl);
      vec3 n = norm(vec3{-sl * q.cs, 1, -sl * q.sn});
      vec3 e = projPlane(d, n);
      if (len(e) > .01f) d = norm(e);
      p += d * h;
      q.local(p.x, p.z, u, v);
      if (u <= q.hx) p.y = u < -q.hx ? q.ya : q.top(u);
    }
    return p;
  }
  void quarter() {
    const Solid &q = W.sol[b.vq];
    float u, v, sl = 0;
    q.local(b.vp.x, b.vp.z, u, v);
    if (u > -q.hx) q.top(std::min(u, q.hx), &sl);
    vec3 o{q.cs, 0, q.sn}, n = norm(vec3{-sl * q.cs, 1, -sl * q.sn}), d = F();
    const VehCtl &in = c.in;
    d = norm(d + vec3{0, -dot(d, n) / std::max(n.y, .05f), 0});
    float asp = fabsf(b.s), steer = in.steer * lerp(1.f, .75f, sat(asp / 9));
    b.ln = damp(b.ln, steer * .45f * sat(asp / 3), 7, dt);
    float om = steer * std::min(3.4f, asp * tanf(t.steer) / L());
    vec3 rt = cross(d, n);
    om += dot(vec3{0, -1, 0}, rt) * 2.1f * sat(asp / 2) * sgn(b.s);
    d = norm(d + rt * (om * dt));
    b.yaw = atan2f(d.z, d.x);
    b.yawV = om;  // gravity swings the nose downhill
    float a = -BG * d.y + (in.thr > 0 && b.s < s.vmax ? std::min(s.power * 1000 / s.mass / std::max(asp, 3.f), t.accel) * in.thr * .9f : 0);
    b.s += a * dt;
    b.s -= sgn(b.s) * std::min(fabsf(b.s), (.15f + in.brk * s.brake * BG * .8f) * dt);
    vec3 e = d * sgn(b.s);
    vec3 p1 = along(q, b.vp, e, fabsf(b.s) * dt);
    vec3 vel = (p1 - b.vp) / dt;
    b.vp = p1;
    q.local(b.vp.x, b.vp.z, u, v);
    c.v = vel;
    if (fabsf(v) > q.hz) {
      c.p = b.vp;
      b.vy = vel.y;
      b.s = dot(vel, F());
      toAir(false);
      return;
    }
    if (u < -q.hx - s.axF - .2f) {
      b.mode = BM_ROLL;
      c.p = b.vp;
      b.th = 0;
      b.thV = 0;
      b.vy = 0;
      b.comp[0] = BIKE_SAG * g.susF;
      b.comp[1] = BIKE_SAG * g.susR;
      b.vq = -1;
      if (b.s < -.5f) b.rev = PI * (in.steer < 0 ? -1.f : 1.f);
      return;
    }
    if (bmx) {
      if (in.jump)
        b.crouch = std::min(1.f, b.crouch + dt / .32f);
      else if (b.crouch > 0 && dot(vel, o) > .5f && u > -q.hx * .2f) {
        float rise = 2 * BG * std::max(0.f, q.yb - b.vp.y), e2 = len(vel) * len(vel) - rise;
        if (e2 > 0) {
          float s2 = sqrtf(e2) + 1.9f * b.crouch;
          b.s = sqrtf(s2 * s2 + rise) * sgn(b.s);
        }
        b.crouch = 0;
        bikeSfx(c, SX_POP, .4f, .8f);
      } else if (!in.jump)
        b.crouch = 0;
    }
    if (u >= q.hx - .015f || b.vp.y > q.yb - .01f) {
      lip(q, vel, o);
      return;
    }
    vec3 df = d, dr = -d;
    vec3 pf = along(q, b.vp, df, s.axF), pr = along(q, b.vp, dr, -s.axR), ch = norm(pf - pr);
    c.p = pr + ch * -s.axR;
    b.th = asinf(clampf(ch.y, -1, 1));
    b.yaw = len(flat(ch)) > .05f ? atan2f(ch.z, ch.x) : b.yaw;
    float side = dot(norm(projPlane(n, ch)), Rt());
    b.bank = damp(b.bank, asinf(clampf(side, -1, 1)) * .9f, 10, dt);
    for (int i = 0; i < 2; i++) b.comp[i] = damp(b.comp[i], (i ? g.susR : g.susF) * std::min(.95f, BIKE_SAG + asp * asp / q.R * .012f), 14, dt);
    c.contact[0] = c.contact[2] = true;
    if (bump(c.v)) return;
  }
  void lip(const Solid &q, vec3 vel, vec3 o) {
    c.p = b.vp;
    c.v = vel;
    if (vel.y < 1.7f || down(K_DOWN)) {
      c.v = o * std::max(1.5f, dot(vel, o)) + vec3{0, std::max(vel.y * .9f, 2.4f), 0};
      b.th = std::min(b.th, 1.0f);
      toAir(true);
      ease();
      return;
    }
    float al = dot(vel, vec3{-q.sn, 0, q.cs});
    float side = c.in.steer != 0 ? sgn(c.in.steer) : fabsf(al) > .5f ? sgn(al) : 1.f;
    toAir(false);
    b.vert = true;
    b.airT = 0;
    b.vu = q.hx - .30f;
    b.psi = 0;
    b.psiV = side * .5f;
    b.chi = 0;
    b.slope = side;
    ease();
    if (me) bikeCue(0);
    bikeSfx(c, SX_CLANK, .3f);
  }
  void vertAir() {
    const Solid &q = W.sol[b.vq];
    vec3 o{q.cs, 0, q.sn}, sd{-q.sn, 0, q.cs};
    float u, v;
    b.airT += dt;
    c.v.y -= BG * dt;
    q.local(b.vp.x, b.vp.z, u, v);
    if (fabsf(v) > q.hz + .3f) {
      b.vert = false;
      b.yaw = trackYaw(b, c.v);
      b.th = -.3f;
      ease();
      return;
    }
    float dy = b.vp.y - q.top(b.vu), kk = c.v.y * c.v.y + 2 * BG * dy;
    b.tl = kk > 0 ? (c.v.y + sqrtf(kk)) / BG : 0;
    float now = dot(c.v, o);
    c.v += o * (damp(now, clampf((b.vu - u) / std::max(b.tl, .10f), -2.2f, 2.2f), 14, dt) - now);
    b.vp += c.v * dt;
    float st = c.in.steer;
    if (st != 0)
      b.psiV = damp(b.psiV, st * 7.6f, 6, dt);
    else {
      float a = b.psi + b.psiV * .22f, goal = PI * (2 * roundf((a - PI * b.slope) / TAU) + b.slope);
      b.psiV = damp(b.psiV, clampf((goal - b.psi) / std::max(.10f, b.tl * .85f), -8, 8), 9, dt);
    }
    b.psi += b.psiV * dt;
    flips(b.chi, 0);
    b.chi += b.thV * dt;
    b.turn = b.psi;
    vec3 U = norm(o * -1.f + vec3{0, .18f, 0}), E = norm(projPlane({0, 1, 0}, U)), S = norm(projPlane(sd, U)), f = E * cosf(b.psi) + S * sinf(b.psi);
    quat qv = qbasis(f, U);
    vec3 cg = b.vp + qrot(qv, {0, s.cgY, 0});
    qv = qmul(qv, qaxis({0, 0, 1}, b.chi));
    b.blend = std::min(1.f, b.blend + dt * 4);
    c.q = b.blend < 1 ? qlerp(b.q0, qv, smooth(0, 1, b.blend)) : qv;
    c.p = cg - qrot(c.q, {0, s.cgY, 0});
    airTricks();
    if (b.vp.y <= quarterTop(q, b.vp) + .01f && c.v.y < 0) {
      float imp = -c.v.y, e1 = fabsf(wrapPi(b.psi - PI)), e0 = fabsf(wrapPi(b.psi)), e2 = fabsf(wrapPi(b.chi));
      b.vert = false;
      b.vp.y = quarterTop(q, b.vp);
      if (std::min(e1, e0) > .95f || e2 > .95f || b.ex[BX_POSE] > .6f || trickOpen()) {
        b.yaw = atan2f(-o.z, -o.x);
        b.th = -1;
        thrown(imp, e2 > .95f ? "Under-rotated!" : "Hung up!", {0, 1, 0}, Rt() * (b.thV * .6f));
        return;
      }
      float clean = std::min(e1, e0) + e2;
      vec3 dn = o * -1.f;
      bool fakie = e0 < e1;
      b.yaw = atan2f(dn.z, dn.x) + (fakie ? PI : 0) + wrapPi(b.psi - (fakie ? 0 : PI)) * .6f;
      b.s = std::max(2.f, len(c.v)) * (clean > .5f ? .8f : .97f) * (fakie ? -1.f : 1.f);
      b.mode = BM_QUARTER;
      ease();
      b.blend = .3f;
      float n = roundf(fabsf(b.psi) / PI);
      landed(clean < .5f, imp * .4f, (int)n, (int)roundf(fabsf(b.chi) / TAU), b.chi > 0, true);
      b.th = -.9f;
      b.thV = 0;
      b.ln = 0;
    }
  }

  // ---- in the air ----
  void flips(float ang, float level) {  // W and S turn the bike over; let go and it settles at the nearest level it can reach
    if (!down(K_UP)) b.wOld = false;
    if (!down(K_DOWN)) b.sOld = false;
    int want = down(K_DOWN) && !b.sOld ? 1 : down(K_UP) && !b.wOld ? -1 : 0;
    if (b.walk || (b.railNear && b.airT < 1.2f && fabsf(b.thV) < 3)) want = 0;
    if (want && b.airT > .06f)
      b.thV = damp(b.thV, want * t.flip, 9, dt);
    else {
      float goal = level + TAU * roundf((ang + b.thV * .20f - level) / TAU);
      b.thV = damp(b.thV, clampf((goal - ang) / std::max(.12f, std::min(b.tl, .9f) * .7f), -t.flip, t.flip), 8, dt);
    }
  }
  bool trickOpen() const { return fabsf(b.barGo - b.ex[BX_BARS]) > .7f || fabsf(b.whipGo - b.ex[BX_WHIP]) > .7f; }
  void airTricks() {
    if (b.walk) return;
    if (!me || b.airT < .04f) return;
    auto pace = [&](float left, float full) { return TAU / full * clampf(left / TAU * full / std::max(.05f, b.tl - .04f), 1, 1.4f); };
    if (bmx) {  // spins hurry a little to be done before the wheels touch, and do not start when they cannot be
      if (b.barAsk > 0 && b.barGo - b.ex[BX_BARS] < 3 && b.ex[BX_POSE] < .5f && b.tl > .29f) {
        b.barAsk = 0;
        b.barGo += TAU;
        bikeCue(1);
        bikeSfx(c, SX_WHOOSH, .45f, 1.2f);
      }
      if (b.whipAsk > 0 && b.whipGo - b.ex[BX_WHIP] < 3 && b.ex[BX_POSE] < .5f && b.tl > .40f) {
        b.whipAsk = 0;
        b.whipGo += TAU;
        bikeCue(1);
        bikeSfx(c, SX_WHOOSH, .5f, .85f);
      }
      spinUp(b.ex[BX_BARS], b.barGo, pace(b.barGo - b.ex[BX_BARS], .36f), b.barN, "Barspin", 200);
      spinUp(b.ex[BX_WHIP], b.whipGo, pace(b.whipGo - b.ex[BX_WHIP], .50f), b.whipN, "Tailwhip", 300);
    }
    static const struct {
      int key, pose;
      const char *name;
      float pts;
      bool bmx, moto;
    } T[] = {{K_SHOVE, BZ_TABLE, "Tabletop", 200, true, false},   {K_SHOVE, BZ_TABLE, "Whip", 200, false, true},
             {K_TRE, BZ_SUPERMAN, "Superman", 350, true, true},   {K_HARD, BZ_CANCAN, "Can-Can", 220, true, true},
             {K_IMP, BZ_NOHAND, "No-Hander", 260, true, true},    {K_INDY, BZ_XUP, "X-Up", 200, true, false},
             {K_INDY, BZ_CLIFF, "Cliffhanger", 420, false, true}, {K_METHOD, BZ_NOFOOT, "No-Footer", 200, true, false},
             {K_METHOD, BZ_LAZY, "Lazyboy", 450, false, true},    {K_KICK, BZ_HEEL, "Heel Clicker", 300, false, true},
             {K_HEEL, BZ_NACNAC, "Nac-Nac", 250, false, true}};
    int now = 0;
    bool free = b.barGo - b.ex[BX_BARS] < .1f && b.whipGo - b.ex[BX_WHIP] < .1f && (b.tl > .13f || b.airT + b.tl > 1.1f);
    if (free)
      for (auto &q : T)
        if ((bmx ? q.bmx : q.moto) && down(q.key) && (!b.hold || b.hold == q.pose)) {
          now = q.pose;
          if (b.hold != now) {
            b.hold = now;
            b.holdT = 0;
            b.named = false;
            bikeCue(1);
            bikeSfx(c, SX_WHOOSH, .35f);
          }
          b.pose = now;
          b.holdT += dt;
          if (!b.named && b.holdT > .16f) {
            b.named = true;
            bikeTrick(q.name, q.pts);
          }
          if (b.named) bikeHold(220, dt);
          break;
        }
    if (!now) b.hold = 0;
    b.ex[BX_POSE] = clampf(b.ex[BX_POSE] + (now ? dt / .20f : -dt / .17f), 0, 1);
  }
  void spinUp(float &a, float goal, float rate, int &n, const char *name, float pts) {
    if (goal - a < .001f) return;
    float a0 = a;
    a = std::min(goal, a + rate * dt);
    if (floorf(a / TAU + .001f) > floorf(a0 / TAU + .001f)) {
      n++;
      static const char *M[] = {"", "Double ", "Triple ", "Quad "};
      bikeTrick(std::string(M[std::min(n - 1, 3)]) + name, pts * n);
      bikeSfx(c, SX_CATCH, .45f);
    }
  }
  void air() {
    for (float &q : b.comp) q *= expf(-12 * dt);
    if (b.vert) {
      vertAir();
      return;
    }
    b.airT += dt;
    b.noGrind = std::max(0.f, b.noGrind - dt);
    if (me ? fmodf(b.airT, .04f) < dt : fmodf(b.airT, .2f) < dt)
      predict();
    else
      b.tl = std::max(0.f, b.tl - dt);
    vec3 cgL{0, s.cgY, 0}, cg = c.p + qrot(rot(b.ln + b.bank), cgL);
    c.v.y -= BG * dt;
    cg += c.v * dt;
    float st = c.driver >= 0 && !b.walk ? c.in.steer : 0, ty = trackYaw(b, c.v), per = bmx ? PI : TAU, back = bmx ? 1 : 1.7f;
    if (b.railNear && c.v.y < 1.5f && fabsf(b.yawV) < 2 && b.airT < 1.2f) st = 0;  // steering towards a rail picks the grind instead of a spin
    if (st != 0 && b.airT > .05f)
      b.yawV = damp(b.yawV, st * t.spin, bmx ? 7 : 4, dt);
    else {
      float a = b.yaw + b.yawV * .20f, goal = ty + per * roundf((a - ty) / per);
      b.yawV = damp(b.yawV, clampf((goal - b.yaw) / std::max(.12f, std::min(b.tl, 1.f) * .8f), -t.spin * back, t.spin * back), 8, dt);
    }
    b.yaw += b.yawV * dt;
    b.turn += b.yawV * dt;
    flips(b.th, (fabsf(wrapPi(b.yaw - ty)) > PI / 2 ? -b.slope : b.slope) + (b.popped && bmx ? .42f * smooth(.38f, .05f, b.airT) : 0));
    b.th += b.thV * dt;
    float lt = st * (bmx ? .28f : .42f) * sat(b.tl * 2 - .3f);
    b.lnV += (40 * (lt - b.ln) - 9 * b.lnV) * dt;
    b.ln += b.lnV * dt;
    b.bank = damp(b.bank, 0, 5, dt);
    c.p = cg - qrot(rot(b.ln + b.bank), cgL);
    airTricks();
    if (bmx && b.airT > .05f && !b.noGrind && c.v.y < 2 && seekRail()) return;
    vec3 v0 = c.v, ah = c.p + norm(flat(c.v) + F() * .01f) * .45f;
    if (len(flat(c.v)) > 1.5f) {
      Ground up = W.ground(ah.x, ah.z, c.p.y + .48f);
      if (up.y > c.p.y + .02f && up.y > W.ground(c.p.x, c.p.z, c.p.y + .2f).y + .08f) {
        c.p.y += (up.y + .02f - c.p.y) * std::min(1.f, 24 * dt);
        c.v.y = std::max(c.v.y, .9f);
      }
    }  // the wheels just make it over an edge
    if (bump(c.v)) return;
    if (bmx && len(c.v - v0) > .3f && wallRide(v0)) return;
    if (c.p.y < W.ground(c.p.x, c.p.z, c.p.y + 1).y - .25f && b.airT > .1f) {
      Ground gg = W.ground(c.p.x, c.p.z, c.p.y + 1);
      c.p.y = gg.y;
    }
    // touchdown
    vec3 f = F();
    float lift = 0;
    WheelHit best{};
    bool touch = false;
    for (int i = 0; i < 2; i++) {
      float hy = s.wheelR - BIKE_SAG * (i ? g.susR : g.susF);
      vec3 hub = c.p + qrot(rot(b.ln + b.bank), {i ? s.axR : s.axF, hy, 0});
      WheelHit w = wheelProbe(hub, f, s.wheelR);
      if (w.lift > 0 && dot(c.v, w.n) < .5f) {
        if (!touch || w.lift > lift) {
          lift = w.lift;
          best = w;
        }
        touch = true;
      }
    }
    vec3 head = c.p + qrot(rot(b.ln + b.bank), {-.05f, 1.30f, 0});
    bool dome = c.driver >= 0 && head.y < W.ground(head.x, head.z, std::max(head.y, c.p.y) + .3f).y + .10f;
    if (dome) {
      thrown(std::max(4.f, -c.v.y), "On your head!", {0, 1, 0}, Rt() * b.thV * .5f);
      return;
    }
    if (touch && b.airT > .03f) touchdown(best, lift);
  }
  void touchdown(const WheelHit &w, float lift) {
    vec3 f = F();
    float sl = atan2f(-dot(w.n, f), w.n.y), e = wrapPi(b.th - sl), e2 = fabsf(b.ln), d = wrapPi(b.yaw - trackYaw(b, c.v)), sp = len(flat(c.v)),
          imp = std::max(0.f, -dot(c.v, w.n));
    bool fakie = fabsf(d) > PI / 2;
    float ds = sp < 1.5f ? 0 : fakie ? PI - fabsf(d) : fabsf(d);
    const char *why = nullptr;
    if (c.driver >= 0 && b.airT < .28f && !b.popped) {
      if (fabsf(e) > .9f) b.th = sl + sgn(e) * .9f, b.thV *= .2f;
    } else if (c.driver >= 0) {
      if (e < -.95f)
        why = "Over the bars!";
      else if (e > 1.15f)
        why = "Looped it!";
      else if (e2 > .95f)
        why = "Low side!";
      else if (ds > .95f && sp > 3)
        why = "Sideways!";
      else if (fakie && !bmx && sp > 3)
        why = "Backwards!";
      else if (b.ex[BX_POSE] > .62f && !b.walk && b.hold != BZ_XUP)
        why = "Hands on the bars!";
      else if (trickOpen())
        why = "Didn't catch it!";
      else if (imp > t.drop)
        why = "Too high!";
    }
    if (why) {
      b.vy = c.v.y;
      thrown(std::max(4.f, std::max(imp, sp * .5f)), why, {0, 1.2f, 0}, Rt() * (e < 0 ? -4.f : b.thV * .7f) + f * (sgn(b.ln) * e2 * 3));
      return;
    }
    c.p.y += std::min(lift, .25f) * .5f;
    b.mode = BM_ROLL;
    b.landT = 0;
    int flip = (int)roundf(fabsf(b.th - b.th0) / TAU);
    bool back = b.th > b.th0;
    b.th = wrapPi(b.th);
    b.s = dot(c.v, f);
    b.vl = dot(c.v, Rt());
    b.vy = c.v.y;
    b.comp[0] = b.comp[1] = 0;
    b.off = 0;
    b.thV *= .3f;
    b.lnV = 0;
    b.man = 0;
    if (fakie && sp > 1) {
      b.rev = b.turn >= 0 ? fmodf(TAU - d, TAU) : -fmodf(TAU + d, TAU);
    }
    bool clean = fabsf(e) < .5f && ds < .5f && imp < t.drop * .7f;
    landed(clean, imp, (int)roundf(fabsf(b.turn) / PI), flip, back, false);
    if (me && c.in.lean > .5f) b.manKey = false;
  }
  void landed(bool clean, float imp, int halves, int flip, bool back, bool vert) {
    bikeSfx(c, SX_LAND, .25f + .5f * sat(imp / 9), bmx ? 1.f : .8f);
    if (imp > 3) fx.burst(c.p, c.v * .15f, (int)std::min(14.f, imp), .8f, {.7f, .66f, .6f}, .14f, .07f, 1, -.1f, .7f);
    if (imp > 6) bikeSfx(c, SX_THUD, .3f);
    if (b.airT > .9f) gEvents.push(EV_AIR, c.p, b.airT, c.id, c.driver);
    b.ex[BX_BARS] = b.ex[BX_WHIP] = b.barGo = b.whipGo = 0;
    b.hold = 0;
    if (!me) return;
    int deg = halves * 180;
    const char *fl = flip ? back ? "Backflip" : "Frontflip" : "";
    bool real = b.popped || b.airT > .45f;
    if (flip && vert)
      bikeTrick(std::string(flip > 1 ? "Double " : "") + (back ? "Flair" : "Front Flair"), 1100 * flip);
    else if (flip && halves >= 2)
      bikeTrick(fmt("%sCork %d", flip > 1 ? "Double " : "", deg), 900 * flip + 250 * halves);
    else if (flip)
      bikeTrick(std::string(flip > 2 ? "Triple " : flip > 1 ? "Double " : "") + fl, (bmx ? 700 : 900) * flip * flip);
    else if (b.barN && halves >= 2)
      bikeTrick("Truckdriver", 500);
    else if (b.whipN && halves >= 2)
      bikeTrick(fmt("%d Whip", deg), 250 * halves);
    else if (halves >= (vert ? 2 : 1) && real)
      bikeTrick(fmt("%d", deg), vert ? 180 * (halves - 1) : 100 * halves * (bmx ? 1.f : 2.5f));
    else if (vert && b.airT > .7f)
      bikeTrick("Air", 120);
    if (b.airT > 1.15f && !vert) bikeTrick(fmt("%.1f s Air", b.airT), b.airT * 160);
    if (vert || real || b.airT > .5f)
      bikeLand(clean);
    else
      bikeDown();
  }

  // ---- pegs on metal and stone ----
  bool findRail(vec3 at, float rad, float lo, float hi, RailAt &o) const {  // the nearest edge under the pegs
    float best = 1e9f;
    vec3 f = norm(flat(c.v));
    for (int i : W.railList(at, 2.f)) {
      const Rail &q = W.rails[i];
      if (i == b.lastRail && b.noGrind > 0) continue;
      for (size_t j = 1; j < q.p.size(); j++) {
        vec3 a = q.p[j - 1], e = q.p[j] - a;
        float Le = len(e);
        if (Le < .05f || q.gap(j)) continue;
        vec3 d = e / Le;
        float x = clampf(dot(at - a, d), 0, Le);
        vec3 p = a + d * x;
        float dy = at.y + s.wheelR - p.y, dx = len(flat(at - p));
        if (dy < lo || dy > hi || dx > rad || len(flat(d)) < .5f) continue;
        if (fabsf(dot(norm(flat(d)), f)) < .35f) continue;
        if (dx + fabsf(dy) < best) {
          best = dx + fabsf(dy);
          o = {i, q.d[j - 1] + x, p, d};
        }
      }
    }
    return best < 1e8f;
  }
  bool seekRail() {
    RailAt q;
    if (findRail(c.p, .46f, -.26f, .10f, q) && c.v.y < .6f) {
      grindOn(q);
      return true;
    }
    if (c.v.y < 1 && findRail(c.p, .95f, -.05f, 1.1f, q)) {
      vec3 off = flat(q.p - c.p);
      off = projPlane(off, norm(flat(q.d)));
      c.v += off * (9.f * dt);
      c.v.y -= 11 * dt;
    }
    return false;  // a little help lining up
  }
  void grindOn(const RailAt &q) {
    float along = dot(c.v, q.d);
    vec3 dd = q.d * sgn(along), rr{-dd.z, 0, dd.x};
    float a = wrapPi(b.yaw - atan2f(dd.z, dd.x));
    if (fabsf(a) > PI / 2) a = wrapPi(a + PI);
    const Rail &rl = W.rails[q.i];
    float off = dot(c.p - q.p, rr);
    b.gSide = rl.side ? (rl.side * sgn(along) > 0 ? -1.f : 1.f) : off >= 0 ? 1.f : -1.f;  // which side the bike hangs on
    b.mode = BM_GRIND;
    b.rail = q.i;
    b.gs = q.s;
    b.gv = std::max(2.8f, fabsf(along));
    b.gT = 0;
    b.bal = 0;
    b.balV = 0;
    b.snap = c.p;
    ease();
    const int st = c.in.steer > .5f ? 1 : c.in.steer < -.5f ? -1 : 0;
    bool fw = down(K_UP) && !b.wOld, bk = down(K_DOWN);
    b.gType = fabsf(a) > .8f ? 5 : bk ? 1 : fw ? 2 : st && st * b.gSide < 0 ? 3 : st ? 4 : 0;
    static const char *N[] = {"Double Peg", "Icepick", "Toothpick", "Feeble", "Smith", "Sprocket Slide"};
    static const float P[] = {120, 220, 260, 200, 220, 240};
    if (me) {
      bikeCue(2);
      landedTurns();
      const bool again = bikeAgain(q.i);
      bikeTrick(N[b.gType], P[b.gType] * (again ? .5f : 1), !again);
    }
    bikeSfx(c, SX_CLANK, .6f, .9f);
    fx.sparks(q.p, c.v, 8);
    b.ex[BX_BARS] = b.ex[BX_WHIP] = b.barGo = b.whipGo = 0;
    b.hold = 0;
  }
  void landedTurns() {
    int h = (int)roundf(fabsf(b.turn) / PI);
    if (h >= 1 && b.airT > .2f) bikeTrick(fmt("%d In", h * 180), 90 * h);
    b.turn = 0;
  }
  void grind() {
    const Rail &q = W.rails[b.rail];
    vec3 d, p;
    if (q.p.size() > 1) p = q.at(b.gs, &d);
    if (q.p.size() < 2 || len(p - c.p) > 4) {
      offRail(0, {0, 0, 0}, false);
      return;
    }  // its street was unloaded, or something knocked the thing over
    float dir = 1;
    if (dot(d, yawDir(b.railYaw)) < 0 && b.gT > 0) dir = -1;
    if (b.gT <= 0) dir = sgn(dot(c.v, d));
    d = d * dir;
    b.railYaw = atan2f(d.z, d.x);
    b.gT += dt;
    b.gv += (-BG * d.y * .8f - .55f) * dt;
    b.gs += dir * b.gv * dt;
    if (q.lost(b.gs)) {
      b.gs -= dir * b.gv * dt;
      offRail(0, {0, 0, 0}, false);
      return;
    }
    vec3 rr = norm(cross(flat(d), vec3{0, 1, 0}));
    float hard = .8f + b.gT * .30f, drift = sinf(b.gT * 2.7f + c.gen + b.rail) * .5f + sinf(b.gT * 4.3f) * .3f;
    b.balV = damp(b.balV, (b.bal * 1.6f + drift * .5f) * hard, 6, dt);
    b.bal += (b.balV + (b.gT > .15f ? c.in.steer * 2.3f : 0)) * dt;
    if (me) bikeHold(140, dt);
    b.scrape += dt;
    bool metal = q.surf == SF_METAL;
    if (metal && bikeNear(c))
      for (int n = fx.rate(9, 46, dt); n > 0; n--) fx.sparks(p + rr * (b.gSide * .04f), d * (-b.gv * .3f), 1);
    static const float Y[] = {0, .06f, -.05f, -.22f, .20f, 1.35f}, T[] = {0, .52f, -.46f, .10f, -.10f, 0}, H[] = {-.225f, -.225f, -.225f, -.18f, -.18f, .02f};
    int g_ = b.gType;
    float out = b.gType == 5 ? 0 : .115f;
    b.yaw = atan2f(d.z, d.x) + Y[g_] * b.gSide;
    b.th = damp(b.th, asinf(clampf(d.y, -1, 1)) + T[g_], 12, dt);
    b.ln = b.bal * .38f + (g_ == 5 ? 0 : -b.gSide * .06f);
    b.bank = 0;
    b.lnV = b.thV = b.yawV = 0;
    b.s = b.gv;
    b.vl = 0;
    float px = g_ == 1 || g_ == 3 ? s.axR : g_ == 2 || g_ == 4 ? s.axF : 0;
    vec3 want = p + rr * (b.gSide * out);
    pose();
    vec3 peg = qrot(rot(b.ln), {px, s.wheelR + H[g_] + .225f, 0});
    want = want - peg + vec3{0, .02f, 0};
    if (g_ != 0 && g_ != 5) want += d * (px * cosf(b.th));
    float e = sat(b.gT / .10f);
    c.p = lerp(b.snap + d * (b.gv * b.gT), want, e);
    c.v = d * b.gv;
    c.contact[0] = c.contact[2] = false;
    if (c.in.jump)
      b.crouch = std::min(1.f, b.crouch + dt / .30f);
    else if (b.crouch > 0) {
      float ch = b.crouch;
      b.crouch = 0;
      offRail(2.6f + 2.4f * ch, rr * (c.in.steer * 1.6f + b.gSide * .5f), true);
      return;
    }
    if (fabsf(b.bal) > 1) {
      offRail(1.0f, rr * (sgn(b.bal) * 1.6f), false);
      if (b.gv > 7) {
        fall(b.gv * .6f, "Lost the grind!");
      }
      return;
    }
    if ((!q.closed && (b.gs <= 0 || b.gs >= q.total)) || b.gv < .9f) {
      offRail(1.3f, rr * (b.gSide * .4f), false);
      return;
    }
    vec3 v0 = c.v, n;
    bool jam;
    float hit = walls(n, jam);
    if (hit > 3 && dot(n, d) < -.5f) {
      if (hit > t.wall) {
        thrown(hit, "Slammed!", {0, 2, 0}, rr * -4.f);
        return;
      }
      c.v = v0 * .2f;
      offRail(1, rr * b.gSide, false);
    }
  }
  void offRail(float up, vec3 side, bool pop) {
    if (me) bikeCue(5);
    b.lastRail = b.rail;
    b.noGrind = pop ? .25f : .5f;
    b.rail = -1;
    c.v = c.v + side + vec3{0, up, 0};
    b.th = clampf(b.th, -.4f, .5f);
    b.s = dot(c.v, F());
    toAir(pop);
    ease();
    if (pop) bikeSfx(c, SX_POP, .5f, .85f);
  }

  // ---- riding along a wall ----
  bool wallRide(vec3 v0) {
    vec3 n = norm(c.v - v0);
    n = flat(n);
    if (len(n) < .7f || !down(K_OLLIE) || b.vert || b.airT < .08f) return false;
    n = norm(n);
    vec3 al = projPlane(v0, n);
    al = flat(al);
    float sp = len(al);
    if (sp < 3.2f || c.p.y < W.ground(c.p.x, c.p.z, c.p.y).y + .35f) return false;
    vec3 p = c.p + vec3{0, .6f, 0};
    if (W.ray(p, -n, 1.6f, true) > 1.5f) return false;
    b.mode = BM_WALL;
    b.wn = n;
    b.wallT = 0;
    b.yaw = atan2f(al.z, al.x);
    c.v = norm(al) * sp + vec3{0, std::max(v0.y, 1.4f), 0};
    ease();
    bikeCue(2);
    bikeTrick("Wall Ride", 300);
    bikeSfx(c, SX_CURB, .6f);
    return true;
  }
  void wall() {
    b.wallT += dt;
    c.v.y -= BG * .42f * dt;
    vec3 n = b.wn, p = c.p + n * .4f + vec3{0, .25f, 0};
    float d = W.ray(p, -n, 1.4f, true);
    c.p += c.v * dt;
    bikeHold(260, dt);
    quat q = qbasis(norm(c.v + vec3{0, .4f, 0}), norm(n + vec3{0, .35f, 0}));
    b.blend = std::min(1.f, b.blend + dt * 7);
    c.q = qlerp(b.q0, q, smooth(0, 1, b.blend));
    Ground gr = W.ground(c.p.x, c.p.z, c.p.y + .1f);
    if (d < 1.3f) c.p += -n * (std::min(d - .42f, .06f));
    bool go = !down(K_OLLIE);
    if (go || d > 1.3f || b.wallT > 1.1f || c.p.y < gr.y + .1f) {
      vec3 out = n * (go ? 3.0f : 1.6f) + vec3{0, go ? 3.2f : .6f, 0};
      c.v += out;
      b.yaw = atan2f(c.v.z, c.v.x);
      b.th = 0;
      b.ln = 0;
      b.thV = b.lnV = 0;
      b.noGrind = 0;
      toAir(go);
      ease();
      if (go) bikeSfx(c, SX_POP, .5f, .85f);
    }
  }

  // ---- on its own: a rigid body on a dozen contact points ----
  void tumble() {
    if (b.sleep > .6f) {
      c.v = c.w = {0, 0, 0};
      return;
    }
    const vec3 I{.10f, .42f, .40f};
    const float R = s.wheelR;
    const vec3 P[] = {{s.axF, 0, 0},
                      {s.axF + R, R, 0},
                      {s.axF, 2 * R, 0},
                      {s.axR, 0, 0},
                      {s.axR - R, R, 0},
                      {s.axR, 2 * R, 0},
                      {g.grip.x, g.grip.y, g.grip.z + .05f},
                      {g.grip.x, g.grip.y, -g.grip.z - .05f},
                      {-.15f, bmx ? .28f : g.foot.y, bmx ? .20f : s.half.z * .75f},
                      {-.15f, bmx ? .28f : g.foot.y, bmx ? -.20f : -s.half.z * .75f},
                      {s.seat.x - .2f, s.seat.y, 0},
                      {.1f, s.seat.y + .05f, 0},
                      {0, .12f, 0}};
    c.v.y -= BG * dt;
    c.v *= expf(-.05f * dt);
    c.w *= expf(-.35f * dt);
    float cy = s.cgY * .9f;
    vec3 cg = c.at({0, cy, 0}) + c.v * dt;
    float wl = len(c.w);
    if (wl > 14) c.w *= 14 / wl;
    c.q = qnorm(qmul(qaxis(norm(c.w + vec3{0, 1e-6f, 0}), len(c.w) * dt), c.q));
    int touch = 0;
    float worst = 0;
    auto invI = [&](vec3 x) {
      vec3 l = qrot(qconj(c.q), x);
      return qrot(c.q, vec3{l.x / I.x, l.y / I.y, l.z / I.z});
    };
    for (int it = 0; it < 2; it++)
      for (const vec3 &q : P) {
        vec3 r = qrot(c.q, q - vec3{0, cy, 0}), p = cg + r;
        Ground gr = W.ground(p.x, p.z, std::max(p.y, cg.y) + .25f);
        float pen = gr.y - p.y;
        if (pen <= 0) continue;
        touch++;
        cg.y += pen * (it ? .3f : .5f);
        vec3 n = gr.n, vr = c.v + cross(c.w, r);
        float vn = dot(vr, n);
        if (vn < 0) {
          worst = std::max(worst, -vn);
          float rn = 1 + dot(cross(invI(cross(r, n)), r), n), j = -vn * (vn < -2 ? 1.22f : 1.f) / rn;
          vec3 J = n * j, vt = vr - n * vn;
          float tl = len(vt);
          if (tl > .01f) {
            vec3 td = vt / tl;
            float rt = 1 + dot(cross(invI(cross(r, td)), r), td);
            J -= td * std::min(tl / rt, j * .42f + BG * dt * .03f)  /* several points touch, twice a tick: about half a g in all */;
          }
          c.v += J;
          c.w += invI(cross(r, J));
        }
      }
    for (float x : {0.f, s.axF, s.axR}) {
      vec3 p = cg + qrot(c.q, {x, x != 0 ? R - cy : 0, 0}) - vec3{0, .3f, 0}, p0 = p, n;
      if (!W.collide(p, x != 0 ? R * .9f : .34f, .25f, .7f, n)) continue;
      cg.x += p.x - p0.x;
      cg.z += p.z - p0.z;
      float vn = dot(c.v, n);
      if (vn < 0) {
        c.v -= n * (vn * 1.3f);
        c.w = c.w * .8f + cross(vec3{0, 1, 0}, n) * (vn * -.4f);
        worst = std::max(worst, -vn);
      }
    }
    vec3 ba = cg - qrot(c.q, {0, cy, 0});
    float top = std::max(W.ground(cg.x, cg.z, cg.y + .8f).y, W.ground(ba.x, ba.z, ba.y + .8f).y);
    bool stuck = top > cg.y - .05f;
    if (stuck) {
      cg.y += std::min(top - cg.y + .05f, 4 * dt);
      c.v.y = std::max(c.v.y, 0.f);
    }  // never left inside something
    c.p = cg - qrot(c.q, {0, cy, 0});
    b.scrape += dt;
    float sp = len(c.v);
    if (worst > 2.2f && b.scrape > .12f) {
      b.scrape = 0;
      bikeSfx(c, worst > 5 ? SX_CRASH : SX_CLANK, sat(worst / 10) * .6f + .1f, bmx ? 1.4f : 1);
    }
    if (touch && sp > 3 && !bmx && bikeNear(c))
      for (int i = fx.rate(10, sp * 5, dt); i > 0; i--) fx.sparks(cg - vec3{0, .3f, 0}, c.v, 1);
    b.still = sp < .5f ? b.still + dt : 0;
    if (touch && sp < 1.5f && b.still < 3 && c.dir({0, 1, 0}).y < -.45f) {
      c.w += c.dir({1, 0, 0}) * ((c.dir({0, 0, 1}).y < 0 ? -1.f : 1.f) * (bmx ? 60 : 26) * dt);
      b.sleep = 0;
      return;
    }  // bars and saddle are no place to come to rest, unless it is wedged there
    if (b.still > 3 || (touch && !stuck && sp < .5f && len(c.w) < .8f)) {
      b.sleep += dt;
      c.v *= .92f;
      c.w *= .90f;
    } else
      b.sleep = 0;
    if (c.p.y < W.ground(c.p.x, c.p.z, cg.y + .3f).y - 1.2f) {
      c.p.y = W.ground(c.p.x, c.p.z, 200).y + .3f;
      c.v = c.w = {0, 0, 0};
    }
  }

  // ---- everything the drawing needs that is not physics ----
  void dress() {
    float asp = fabsf(b.s), still = c.driver >= 0 && !b.walk && asp < (real ? c.in.thr > 0 ? .35f : .8f : .9f) && b.mode == BM_ROLL ? 1.f : 0;
    bool air_ = b.mode == BM_AIR;
    auto &e = b.ex;
    e[BX_KICK] = damp(e[BX_KICK], b.mode == BM_TUMBLE ? 0 : c.driver < 0 ? 1.f : still * -1.f, 9, dt);
    e[BX_CROUCH] = damp(e[BX_CROUCH], air_ ? .12f + .5f * sat(1 - b.tl * 3) : std::max(b.crouch, sat((b.comp[1] / g.susR - .45f) * 1.3f) * .6f), 14, dt);
    e[BX_BACK] = damp(e[BX_BACK], b.man > 0 ? 1.f : b.man < 0 ? -.8f : real ? sat(b.lever * (c.in.hand ? .55f : .28f) * sat(asp / 3) - std::min(0.f, b.grade) * 1.5f) : c.in.brk > .5f && asp > 3 ? .25f : 0, 8, dt);
    bool pedal = bmx && b.mode == BM_ROLL && c.in.thr > 0 && c.driver >= 0 && !b.man && b.crouch <= 0 && (!real || (b.legs.rpm > 0 && !b.walk));
    const bool stand = pedal && real && ((c.in.hand && hero.stamina > .04f) || (b.grade > .045f && asp < 5.5f));  // out of the saddle: his weight on the pedals, the bike swings under him
    b.rock = damp(b.rock, stand && asp > 1 ? -.075f * sinf(b.crank) : 0, 14, dt);
    e[BX_RISE] = damp(e[BX_RISE],
                      real && b.mode == BM_ROLL                ? (stand ? 1.f : pedal || asp < 1.2f ? 0 : asp > 4 ? .22f : .08f)
                      : bmx                                    ? (pedal && asp > 8.5f           ? .85f
                                                                  : b.mode != BM_ROLL || !pedal ? (asp > 1.2f || b.mode != BM_ROLL ? 1.f : 0)
                                                                  : asp < 4                     ? 1.f
                                                                                                : .45f)
                      : air_                                   ? .8f
                      : b.mode == BM_ROLL && fabsf(b.vy) > .7f ? .5f
                                                               : 0,
                      7, dt);
    e[BX_TUCK] = damp(e[BX_TUCK], real && !b.man ? stand && asp > 6 ? .45f : pedal ? 0 : sat((asp - 8) / 6) * .6f * (1 - b.lever) : bmx || b.man ? 0 : sat((asp - 16) / 18) * (c.in.brk > 0 ? 0 : 1.f), 3, dt);
    if (bmx) {
      float level = PI * roundf(b.crank / PI);
      if (real && fabsf(b.ln) > .22f) level = (b.ln > 0 ? -.5f : .5f) * PI + TAU * roundf((b.crank - (b.ln > 0 ? -.5f : .5f) * PI) / TAU);  // inner pedal up
      if (real && b.walk)
        b.crank += b.s / .25f * dt;  // his steps
      else if (pedal && real)
        b.crank += b.legs.turn;
      else if (pedal)
        b.crank += std::max(3.5f, asp / s.wheelR / 2.5f) * dt;
      else
        b.crank = damp(b.crank, level, 9, dt);
      e[BX_CRANK] = b.crank;
    } else if (b.walk)
      e[BX_CRANK] = b.crank += b.s / .25f * dt;
    if (b.pose == BZ_TABLE)
      e[BX_TABLE] = smooth(0, 1, e[BX_POSE]) * (b.yawV < -.5f || c.in.steer < 0 ? -1.f : 1.f);
    else
      e[BX_TABLE] = damp(e[BX_TABLE], 0, 12, dt);
    if (b.pose == BZ_XUP) e[BX_BARS] = smooth(0, 1, e[BX_POSE]) * 2.5f;
    if (b.walk) {
      b.pose = BZ_WALK;
      e[BX_POSE] = std::min(1.f, e[BX_POSE] + dt / .4f);
    } else if (!air_) {
      e[BX_POSE] = std::max(0.f, e[BX_POSE] - dt / (b.pose == BZ_WALK ? .4f : .15f));
      if (b.pose == BZ_XUP && e[BX_POSE] <= 0) e[BX_BARS] = 0;
    }
    if (e[BX_POSE] <= 0) b.pose = b.barGo - e[BX_BARS] > .1f ? BZ_BARSPIN : b.whipGo - e[BX_WHIP] > .1f ? BZ_WHIP : 0;
    float vis = c.driver < 0 ? .28f
                : real && asp > .5f && !b.walk ? atanf(b.yawV * L() / asp * sgn(b.s))  // the wheel points along the circle: some degrees at speed, a lot at a crawl
                : asp > .8f  ? atanf(b.yawV * L() / std::max(asp, 1.2f) * sgn(b.s)) - b.lnV * .05f * sat(asp / 6) - b.slip * .5f
                             : c.in.steer * .45f;
    if (air_ || b.mode == BM_GRIND) vis = c.in.steer * .15f;
    c.steer = damp(c.steer, clampf(vis, -t.steer, t.steer), 14, dt);
    c.lean = b.ln + b.bank;
    b.cam = lerpAng(b.cam,
                    len(flat(c.v)) > 2 && b.mode != BM_TUMBLE ? atan2f(c.v.z, c.v.x) + (b.mode == BM_ROLL && b.s < 0 && !b.rev ? PI : 0)
                    : b.mode == BM_ROLL                       ? b.yaw
                                                              : b.cam,
                    1 - expf(-(b.vert ? 1.f : 7.f) * dt));
    bool burn = b.burn > 0;
    c.spin[0] += b.s / s.wheelR * dt;
    c.spin[2] += (burn ? 45.f : b.slid ? 0 : b.s / s.wheelR + (air_ && !bmx ? c.in.thr * 20 : 0)) * dt;
    c.spin[1] = c.spin[0];
    c.spin[3] = c.spin[2];
    c.susp[0] = c.susp[1] = sat(b.comp[0] / g.susF);
    c.susp[2] = c.susp[3] = sat(b.comp[1] / g.susR);
    c.slip[2] = burn ? 1 : fabsf(b.slip);
    c.thr = std::max(0.f, c.in.thr);
    if (!bmx) {
      static const float GR[] = {.24f, .40f, .56f, .72f, .87f, 1.02f};
      int n = k == 2 ? 1 : k == 1 ? 5 : 6;
      float f = k == 2 ? sat(asp / s.vmax) : asp / s.vmax;
      int gear = 0;
      while (gear + 1 < n && f > GR[gear + 6 - n] * .92f) gear++;
      if (gear + 1 != c.gear) {
        if (gear + 1 > c.gear && me) bikeSfx(c, SX_SHIFT, .16f, 1.2f);
        c.gear = gear + 1;
      }
      float hi = k == 0   ? 11500.f
                 : k == 1 ? 5600.f
                          : 8200.f,
            lo = k == 1 ? 850.f : 1300.f,
            want = burn   ? hi * .85f
                   : air_ ? lo + (hi - lo) * (.35f + .6f * c.thr)
                          : lo + (hi - lo) * std::min(1.f, k == 2 ? .35f * c.thr + f * .6f : f / GR[gear + 6 - n]);
      c.rpm = damp(c.rpm, c.engine ? want : 0, 9, dt);
    }
    c.lights = (c.in.brk > .1f || (c.in.hand && !bmx) ? VL_BRAKE : 0) | ((gEnv.lamps() || (c.engine && !bmx)) && c.driver >= 0 && !bmx ? VL_HEAD : 0) |
               (c.in.horn ? VL_HORN : 0);
  }

  void run() {
    if (b.gen != c.gen) {
      b = Bike();
      b.gen = c.gen;
      b.yaw = b.cam = c.yaw();
      b.lastV = c.driver < 0 ? vec3{0, 0, 0} : c.v;  // a parked one that moves has just been hit, see below
      b.s = dot(b.lastV, F());
      b.lastP = c.p;
      b.lastQ = c.q;
      b.comp[0] = BIKE_SAG * g.susF;
      b.comp[1] = BIKE_SAG * g.susR;
      b.crank = PI;
    }
    if (len(c.p - b.lastP) > 2 || fabsf(c.q.x * b.lastQ.x + c.q.y * b.lastQ.y + c.q.z * b.lastQ.z + c.q.w * b.lastQ.w) < .9995f) {
      b.yaw = c.yaw();
      if (b.mode != BM_TUMBLE) {
        b.mode = BM_ROLL;
        b.th = 0;
        b.ln = 0;
        b.thV = b.lnV = 0;
        b.man = 0;
        b.vert = false;
        b.rail = -1;
        b.off = 0;
      }
    }  // somebody moved it
    vec3 dv = c.v - b.lastV;
    if (len(dv) > .01f || len(c.w - b.lastW) > 2) {
      if (b.mode == BM_TUMBLE)
        b.sleep = 0;
      else {
        b.s += dot(dv, F());
        b.vl += dot(dv, Rt());
        b.vy += dv.y;
        if (bikeThrows(c, dv) || len(c.w - b.lastW) > 4) thrown(len(dv), "Knocked off!", {0, 1, 0}, len(c.w) > .5f ? c.w : F() * (sgn(dot(dv, Rt())) * 4));
      }
    }  // somebody hit it
    if (b.mode == BM_TUMBLE && c.driver >= 0) {
      b.fling = {0, 0, 0};
      b.over = -1;
      if (b.sleep > .1f || len(c.v) < 2) {
        b.yaw = c.yaw();
        b.mode = BM_ROLL;
        b.th = b.ln = b.thV = b.lnV = b.bank = b.s = b.vl = b.vy = 0;
        const float lie = W.ground(c.p.x, c.p.z, c.p.y + 1).y;
        c.p.y = clampf(c.p.y, lie, lie + .18f);
        c.v = c.w = {0, 0, 0};
        b.comp[0] = BIKE_SAG * g.susF;
        b.comp[1] = BIKE_SAG * g.susR;
        ease();
      }
    }  // picked up again
    if ((!real && !dry) || (b.mode != BM_ROLL && b.mode != BM_AIR)) b.walk = false;  // down a kerb it is off the ground for a moment
    if (!real || b.mode != BM_ROLL) b.nose = b.noseV = b.wash = b.rock = 0;
    if (c.driver < 0 && b.mode != BM_TUMBLE) {
      b.rest += dt;
      if (b.rest > .30f && (len(c.v) > 2.2f || b.mode != BM_ROLL)) {
        c.w = F() * 1.5f;
        b.mode = BM_TUMBLE;
        b.sleep = 0;
      }
    } else
      b.rest = 0;
    bool asleep = c.driver < 0 && b.mode == BM_ROLL && fabsf(b.s) < .05f && fabsf(b.vy) < .05f && b.off <= 0 && b.restill > .6f;
    if (c.driver < 0 && b.mode == BM_ROLL && fabsf(b.s) < .05f)
      b.restill += dt;
    else
      b.restill = 0;
    b.barAsk = hit(K_KICK) ? .22f : b.barAsk - dt;
    b.whipAsk = hit(K_HEEL) ? .22f : b.whipAsk - dt;  // a tap just before take-off still counts
    if (!asleep) switch (b.mode) {
        case BM_ROLL:
          roll();
          break;
        case BM_QUARTER:
          quarter();
          break;
        case BM_AIR:
          air();
          break;
        case BM_GRIND:
          grind();
          break;
        case BM_WALL:
          wall();
          break;
        default:
          tumble();
      }
    if (b.mode != BM_TUMBLE) {
      if (!(b.mode == BM_AIR && b.vert) && b.mode != BM_WALL) pose();
      c.w = {0, -b.yawV, 0};
    }
    dress();
    water();
    if (!(fabsf(c.p.x) < 1e5f && fabsf(c.p.y) < 1e5f && fabsf(c.p.z) < 1e5f && fabsf(c.q.w) <= 1.01f && fabsf(b.s) < 1e4f)) {
      const vec3 at = b.lastP;
      b = Bike();
      b.gen = c.gen;
      c.p = at;
      c.v = c.w = {0, 0, 0};
      c.q = quat();
    }
    b.lastP = c.p;
    b.lastV = c.v;
    b.lastW = c.w;
    b.lastQ = c.q;
  }
  void water() {
    float wy = waterY(c.p.x, c.p.z);
    if (c.p.y > wy - .15f) return;
    if (c.driver >= 0) {
      fx.splash({c.p.x, wy, c.p.z}, 3);
      bikeSfx(c, SX_SPLASH, .8f);
      gEvents.push(EV_SPLASH, c.p, len(c.v), c.id, c.driver);
      thrown(len(c.v), "Splash!", {0, 0, 0}, {.5f, 0, .5f});
    }
    c.engine = false;
    c.v *= expf(-2.5f * dt);
    c.w *= expf(-2 * dt);
    if (c.p.y < wy - 6) c.v = {0, 0, 0};
  }
};
static void bikeStep(Vehicle &c, float dt) {
  BikeSim(c, gBikes[c.id], dt).run();
  if (gBikeIn.id == c.id) memset(gBikeIn.in.hit, 0, sizeof gBikeIn.in.hit);
}
static int bikeFlags(const Vehicle &c) {  // Snap::flags for whoever rides it
  const Bike &b = gBikes[c.id];
  if (b.gen != c.gen) return SNF_GROUND;
  int f = b.mode == BM_ROLL || b.mode == BM_QUARTER ? SNF_GROUND : 0;
  if (b.mode == BM_GRIND) f |= SNF_GRIND | (b.rail >= 0 && W.rails[b.rail].surf == SF_METAL ? SNF_METAL : 0);
  if (b.mode == BM_WALL) f |= SNF_GRIND;
  if (b.man) f |= SNF_MANUAL;
  if (b.mode == BM_TUMBLE) f |= SNF_BAIL;
  if (c.in.brk > .1f) f |= SNF_BRAKE;
  return f;
}
static void bikeWrite(const Vehicle &c, VehS &o) {
  Bike &b = gBikes[c.id];
  if (c.mode == VM_SIM && b.gen == c.gen) {
    for (int i = 0; i < BX_N; i++) o.ex[i] = b.ex[i];
    o.pose = (int16_t)b.pose;
    return;
  }
  const VehSpec &s = c.s();
  o.susp[0] = o.susp[1] = o.susp[2] = o.susp[3] = BIKE_SAG;
  if (c.mode == VM_PARKED) {
    o.ex[BX_KICK] = 1;
    o.steer = .30f;
    return;
  }
  float yaw = c.yaw(), sp = len(c.v);
  if (b.gen != c.gen) {
    b = Bike();
    b.gen = c.gen;
    b.railYaw = yaw;
  }
  float om = clampf(wrapPi(yaw - b.railYaw) * 120, -3, 3);
  b.railYaw = yaw;
  b.railLean = damp(b.railLean, atanf(sp * om / BG) * .9f, 5, 1 / 120.f);
  b.yaw = yaw;
  b.s = sp;
  b.lastP = c.p;
  b.lastQ = c.q;
  b.lastV = c.v;
  o.lean = b.railLean;  // on rails: the lean follows from how fast the lane turns
  o.q = qmul(c.q, qaxis({1, 0, 0}, b.railLean));
  o.steer = atanf(om * (s.axF - s.axR) / std::max(sp, 2.f));
  if (s.cls == VC_BICYCLE) {
    o.ex[BX_CRANK] = c.spin[2] / 2.5f;
    o.ex[BX_RISE] = sp > 6 ? .4f : 0;
  } else
    o.ex[BX_TUCK] = sat((sp - 18) / 18);
  o.ex[BX_KICK] = -sat(1.2f - sp);
}
// The whole snapshot entry of a bike, for whoever needs its rider before the garage writes its own.
static VehS bikeSnap(const Vehicle &c) {
  VehS o;
  o.p = c.p;
  o.q = c.q;
  o.col = c.col;
  o.steer = c.steer;
  o.spinF = c.spin[0];
  o.spinR = c.spin[2];
  for (int k = 0; k < 4; k++) o.susp[k] = c.susp[k];
  o.lean = c.lean;
  o.rpm = c.rpm;
  o.kind = (int16_t)c.kind;
  o.gen = c.gen;
  o.broken = c.broken;
  o.lights = c.lights;
  o.driver = (int8_t)c.driver;
  bikeWrite(c, o);
  return o;
}
static vec3 bikePos(const Vehicle &c) {
  const Bike &b = gBikes[c.id];
  return b.gen == c.gen && b.mode == BM_AIR ? c.cg() - vec3{0, c.s().cgY, 0} : c.p;
}  // and where: the wheels swing round the middle in a flip
static float bikeHeading(const Vehicle &c) {
  return gBikes[c.id].gen == c.gen ? gBikes[c.id].cam : c.yaw();
}  // where a camera should look: steady through spins and flips
// ---- people in and on vehicles -----------------------------------------------
// Everything here works from the snapshot alone, so the player, traffic and replays all sit the same way.

// The body posture of one kind of bike in the rider's frame: hips, how far the back leans forward (radians from upright), and which way the knees go.
struct Posture {
  vec3 hip;
  float back;
  vec3 knee;
  float look;
};
static Posture mixPose(const Posture &a, const Posture &b, float t) {
  return {lerp(a.hip, b.hip, t), lerp(a.back, b.back, t), lerp(a.knee, b.knee, t), lerp(a.look, b.look, t)};
}

// Joints of someone riding o. effort 0..1 leans the rider into it: pedalling hard, tucking down.
static Skel bikeSkel(const VehS &o, const Look &L, float effort) {
  const int k = bikeIdx(o.kind);
  const bool bmx = k == 3;
  const BikeRig g(o);
  const float *e = o.ex, w = smooth(0, 1, e[BX_POSE]), crouch = e[BX_CROUCH], back = e[BX_BACK];
  const int z = o.pose;
  BodyIn b;
  BikeFrame R0{o.p, o.q};
  static const Posture SIT[] = {{{-.245f, .905f, 0}, .80f, {.95f, .30f, .42f}, -.05f},
                                {{-.345f, .770f, 0}, .10f, {.35f, .90f, .42f}, 0},
                                {{-.270f, .865f, 0}, .16f, {.80f, .60f, .20f}, 0},
                                {{-.225f, .765f, 0}, .50f, {.95f, .35f, .30f}, 0}},
                       UP[] = {{{-.200f, 1.060f, 0}, .82f, {.95f, .20f, .50f}, 0},
                               {{-.260f, .930f, 0}, .28f, {.6f, .70f, .50f}, 0},
                               {{-.180f, 1.020f, 0}, .40f, {.9f, .40f, .30f}, 0},
                               {{-.170f, .985f, 0}, .66f, {.95f, .25f, .42f}, 0}},
                       TUCK[] = {{{-.300f, .895f, 0}, 1.20f, {.95f, .20f, .30f}, .10f},
                                 {{-.340f, .770f, 0}, .34f, {.4f, .9f, .3f}, 0},
                                 {{-.300f, .865f, 0}, .52f, {.8f, .6f, .1f}, 0},
                                 {{-.200f, .960f, 0}, .95f, {.95f, .25f, .30f}, 0}};
  Posture P = mixPose(SIT[k], UP[k], sat(e[BX_RISE]));
  P = mixPose(P, TUCK[k], std::max(e[BX_TUCK], bmx ? effort * .3f : effort * .6f));
  P.hip.y -= crouch * (bmx ? .17f : .06f);
  P.hip.x -= crouch * .05f;
  P.back += crouch * (bmx ? .30f : .10f);
  if (back > 0)
    P = mixPose(P, bmx ? Posture{{-.50f, .86f, 0}, .62f, {.9f, .3f, .4f}, .05f} : Posture{P.hip + vec3{-.10f, .06f, 0}, P.back * .55f + .12f, P.knee, .1f},
                back);
  else {
    P.hip.x += -back * .10f;
    P.hip.y += -back * .10f;
    P.back += -back * .12f;
  }
  float lean = o.lean, side = sgn(lean) * std::min(fabsf(lean) / .9f, 1.f), hang = bmx ? .03f : k == 0 ? .13f : .05f;
  const bool city = bmx && sim.on && o.pose != BZ_WALK;  // ridden with a weight and a lean, see cycling.h: the bike goes over more than he does
  P.hip.z += city ? -lean * .07f : side * hang;
  float roll = city ? -lean * .42f : bmx ? -side * .18f : side * (k == 0 ? .28f : .08f);  // sports riders hang off the inside; on a BMX the bike leans under the body
  vec3 grip[2] = {g.grip(0), g.grip(1)}, foot[2] = {g.foot(0), g.foot(1)};
  bool onBar[2] = {true, true}, onPeg[2] = {true, true};
  float toeUp = 0;
  vec3 look{1, -.10f + P.look - .10f * P.back, -o.steer * .5f + side * .35f};
  look.z = city ? o.steer * .5f + lean * 1.15f : o.steer * .55f + side * .30f;
  const float ped = bmx ? sinf(e[BX_CRANK]) * (1 - sat(e[BX_RISE])) * .015f : 0;
  P.hip.z += ped;
  auto at = [&](vec3 a) { return R0.at(a); };
  vec3 kneeL{P.knee.x, P.knee.y, -P.knee.z - (city ? std::max(0.f, -lean) * 1.1f : 0)}, kneeR = P.knee + vec3{0, 0, city ? std::max(0.f, lean) * 1.1f : 0}, elbow{-.35f, -.55f, .75f};
  if (k == 1) elbow = {-.2f, -.75f, .5f};
  if (k == 2) elbow = {-.35f, -.8f, .45f};
  auto put = [&](int q, vec3 a) {
    foot[q] = lerp(foot[q], at(a), w);
    if (w > .3f) onPeg[q] = false;
  };
  auto hand = [&](int q, vec3 a, float t) {
    grip[q] = lerp(grip[q], at(a), t);
    if (t > .3f) onBar[q] = false;
  };
  float arch = sinf(std::min(1.f, w) * PI * .5f);
  switch (w > 0 ? z : z == BZ_BARSPIN || z == BZ_WHIP ? z : 0) {
    case BZ_SUPERMAN:
      P = mixPose(P, {{-.62f, 1.22f, 0}, 1.42f, {-.1f, -1, .1f}, .25f}, w);
      put(0, {-1.42f, 1.30f, -.12f});
      put(1, {-1.38f, 1.22f, .14f});
      toeUp = -1.2f * w;
      kneeL = lerp(kneeL, {0, -1, -.1f}, w);
      kneeR = lerp(kneeR, {0, -1, .1f}, w);
      break;
    case BZ_CANCAN:
      P = mixPose(P, {{-.22f, bmx ? 1.02f : 1.06f, .05f}, .42f, {.8f, .5f, .3f}, .1f}, w);
      put(0, {.18f, bmx ? .98f : 1.08f, .58f * arch + .05f});
      kneeL = lerp(kneeL, {.3f, 1, .2f}, w);
      toeUp = .4f * w;
      break;
    case BZ_NACNAC:
      P = mixPose(P, {{-.20f, 1.12f, -.06f}, .52f, {.8f, .5f, .3f}, .15f}, w);
      put(1, {-.86f, .98f, -.44f * arch});
      kneeR = lerp(kneeR, {-.4f, -.6f, .5f}, w);
      toeUp = -.6f * w;
      break;
    case BZ_NOHAND:
      P = mixPose(P, {{bmx ? -.26f : -.30f, bmx ? .96f : 1.0f, 0}, -.06f, {.9f, .3f, .15f}, .3f}, w);
      for (int q = 0; q < 2; q++) hand(q, {-.12f, 1.62f, q ? .74f : -.74f}, w);
      break;
    case BZ_NOFOOT:
      P = mixPose(P, {{-.20f, 1.04f, 0}, .50f, {.4f, .6f, .9f}, 0}, w);
      put(0, {-.05f, .62f, -.66f});
      put(1, {-.05f, .62f, .66f});
      kneeL = lerp(kneeL, {.5f, 1, -.4f}, w);
      kneeR = lerp(kneeR, {.5f, 1, .4f}, w);
      break;
    case BZ_HEEL:
      P = mixPose(P, {{-.30f, 1.16f, 0}, .25f, {.2f, .5f, 1}, .1f}, w);
      put(0, {.42f, 1.24f, -.10f});
      put(1, {.42f, 1.24f, .10f});
      kneeL = lerp(kneeL, {.2f, .6f, -1.2f}, w);
      kneeR = lerp(kneeR, {.2f, .6f, 1.2f}, w);
      toeUp = .7f * w;
      break;
    case BZ_CLIFF:
      P = mixPose(P, {{-.02f, 1.62f, 0}, -.10f, {1, .2f, .3f}, .5f}, w);
      put(0, {g.g->grip.x - .02f, g.g->grip.y - .05f, -.20f});
      put(1, {g.g->grip.x - .02f, g.g->grip.y - .05f, .20f});
      kneeL = lerp(kneeL, {1, .3f, -.3f}, w);
      kneeR = lerp(kneeR, {1, .3f, .3f}, w);
      for (int q = 0; q < 2; q++) hand(q, {-.10f, 2.62f, q ? .34f : -.34f}, w);
      break;
    case BZ_LAZY:
      P = mixPose(P, {{-.36f, .93f, 0}, -1.10f, {.4f, 1, .4f}, 1.1f}, w);
      put(0, {g.g->grip.x - .10f, g.g->grip.y - .02f, -.20f});
      put(1, {g.g->grip.x - .10f, g.g->grip.y - .02f, .20f});
      kneeL = lerp(kneeL, {0, 1, -.4f}, w);
      kneeR = lerp(kneeR, {0, 1, .4f}, w);
      for (int q = 0; q < 2; q++) hand(q, {-.86f, 1.30f, q ? .10f : -.10f}, w);
      break;
    case BZ_BARSPIN: {
      float t = e[BX_BARS] / TAU, u = t - floorf(t), a = smooth(0, .16f, u) * smooth(1, .86f, u);
      P.back -= .25f * a;
      for (int q = 0; q < 2; q++) hand(q, {.08f, 1.16f, q ? .36f : -.36f}, a);
      break;
    }
    case BZ_WHIP: {
      float t = e[BX_WHIP] / TAU, u = t - floorf(t), a = smooth(0, .14f, u) * smooth(1, .84f, u);
      P = mixPose(P, {{-.22f, 1.18f, 0}, .85f, {.9f, .7f, .4f}, 0}, a);
      vec3 l = at({-.16f, .86f, -.17f}), r = at({-.10f, .84f, .17f});
      foot[0] = lerp(R0.at(bmx ? qrot(qaxis({0, 0, 1}, -e[BX_CRANK]), {-g.g->crankR, 0, 0}) + g.g->bb + vec3{0, 0, -.135f} : vec3{}), l, a);
      foot[1] = lerp(R0.at(qrot(qaxis({0, 0, 1}, -e[BX_CRANK]), {g.g->crankR, 0, 0}) + g.g->bb + vec3{0, 0, .135f}), r, a);
      break;
    }
    case BZ_WALK: {  // beside it: left hand on the bar, right hand on the stem, steps by the crank
      const float off = bmx ? -.47f : -.60f;
      P = mixPose(P, {{-.10f, .93f, off}, .10f, {1, .1f, 0}, .05f}, w);
      for (int q = 0; q < 2; q++) {
        const float a = e[BX_CRANK] + (q ? 0 : PI);
        put(q, {-.06f + .25f * cosf(a), .075f + .11f * std::max(0.f, -sinf(a)), off + (q ? .085f : -.085f)});
      }
      kneeL = lerp(kneeL, {1, .1f, -.08f}, w);
      kneeR = lerp(kneeR, {1, .1f, .08f}, w);
      grip[1] = lerp(grip[1], g.bars.at({g.g->grip.x - .02f, g.g->grip.y, -.06f}), w);
      break;
    }
    default:
      break;
  }
  if (float t = sat(-e[BX_KICK]); t > 0) {
    vec3 f = o.p + qrot(o.q, {bmx ? .02f : -.06f, 0, bmx ? -.24f : -.36f});
    f.y = o.p.y + .01f;
    foot[0] = lerp(foot[0], f, t);
    if (t > .5f) onPeg[0] = false;
    P.hip.z -= .035f * t;
    P.back *= 1 - .35f * t;
    kneeL = lerp(kneeL, {.9f, .2f, -.35f}, t);
    if (k == 0) P.hip.x += .02f * t;
    if (bmx) {
      P.hip = lerp(P.hip, {-.12f, .82f, -.05f}, t);
      P.back = lerp(P.back, .30f, t);
    }
  }
  vec3 up = R0.dir({0, 1, 0}), fw = R0.dir({1, 0, 0}), rt = R0.dir({0, 0, 1});
  auto dv = [&](vec3 a) { return fw * a.x + up * a.y + rt * a.z; };
  vec3 sp = norm(vec3{sinf(P.back), cosf(P.back), sinf(roll)});
  b.pelvis = at(P.hip);
  b.spine = dv(sp);
  b.up = norm(dv({sinf(P.back * .55f), cosf(P.back * .55f), roll * .5f}));
  b.hipR = b.shR = rt;
  if (city) {  // the head stays level, shoulders and hips turn a little into the bend
    b.up = norm(lerp(b.up, vec3{0, 1, 0}, .85f));
    b.hipR = norm(rt - fw * (lean * .22f));
  }
  b.shR = norm(rt + fw * (-o.steer * .30f - (city ? lean * .40f : 0) - (z == BZ_XUP ? w * .35f : 0)));
  b.look = norm(dv(look));
  if (city) b.look = norm(flat(b.look) + vec3{0, -.12f, 0});
  if (L.fem) b.shW = .165f;
  b.kneeL = dv(kneeL);
  b.kneeR = dv(kneeR);
  b.elbL = dv({elbow.x, elbow.y, -elbow.z});
  b.elbR = dv(elbow);
  for (int q = 0; q < 2; q++) {
    float s = q ? 1.f : -1.f;
    const BikeFrame &ff = onPeg[q] ? g.body : R0;
    vec3 fu = ff.dir({0, 1, 0}), fx_ = ff.dir({1, 0, 0}), fz = ff.dir({0, 0, 1});
    float ta = onPeg[q] ? (k == 0 ? -.40f : k == 1 ? .55f : bmx ? -.10f - .20f * sinf(e[BX_CRANK] + (q ? 0 : PI)) * (1 - sat(e[BX_RISE])) : 0) : toeUp;
    if (!q && e[BX_KICK] < -.5f) ta = 0;
    vec3 d = fx_ * cosf(ta) + fu * sinf(ta), u = fu * cosf(ta) - fx_ * sinf(ta);
    d = norm(d + fz * (s * .14f));
    vec3 an = foot[q] - d * (k == 1 && onPeg[q] ? .02f : .075f) + u * (ANKLE + .012f);
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + d * .15f;
    (q ? b.upR : b.upL) = u;
    const BikeFrame &hf = onBar[q] ? g.bars : R0;
    vec3 pal = onBar[q] ? norm(hf.dir({k == 1 ? .35f : .30f, -.95f, 0})) : norm(hf.dir({.1f, .2f, s}));
    (q ? b.pmR : b.pmL) = onBar[q] ? pal * .125f : pal * .08f;
    (q ? b.haR : b.haL) = onBar[q] ? grip[q] - pal * .036f - norm(projPlane(hf.dir({1, 0, 0}), pal)) * .080f : grip[q];  // from the wrist to the hollow of a fist, see handMesh
  }
  return solveBody(b);
}

// Where people sit in a car. seat 0 drives; 1 is beside the driver, 2 and 3 behind, and buses go on row by row.
static vec3 carSeat(const VehSpec &s, int seat) {
  vec3 a = s.seat;
  if (seat == 1)
    a.z = -a.z;
  else if (seat > 1) {
    a.x -= s.half.x > 5 ? .95f * (seat / 2) + .5f : s.half.x > 3.9f ? 2.6f : .88f * gFit[(int)(&s - VEH)].x;
    a.z = seat & 1 ? -a.z : a.z;
    a.y += .02f;
  }
  return a;
}
static bool closedCab(int kind) { return kind == VK_TRUCK || kind == VK_PUMPER || longNose(kind) || kind == VK_BUS || kind == VK_VAN; }  // upright seats and flat, bus-like wheels
struct WheelPose {
  vec3 c, n;
  float r;
};  // steering wheel: middle, axis towards the driver, radius, in the body frame
static WheelPose steeringWheel(int kind) {
  const VehSpec &s = VEH[kind];
  bool up = closedCab(kind);
  return {s.seat + vec3{up ? .40f : .46f, up ? .30f : .34f, 0}, norm(up ? vec3{-.62f, .78f, 0} : vec3{-.92f, .39f, 0}),
          kind == VK_BUS || kind == VK_TRUCK || kind == VK_PUMPER ? .235f : .185f};
}
static Skel carSkel(const VehS &o, const Look &L, float effort, int seat) {
  const VehSpec &s = VEH[o.kind];
  BikeFrame R{o.p, o.q};
  BodyIn b;
  const bool cab = closedCab(o.kind), low = s.seat.y < .50f;
  vec3 h = carSeat(s, seat);
  float back = cab ? .02f : low ? -.38f : -.24f;
  if (seat > 1) back = -.18f;
  back += effort * .10f;
  vec3 fw = R.dir({1, 0, 0}), up = R.dir({0, 1, 0}), rt = R.dir({0, 0, 1});
  auto dv = [&](vec3 a) { return fw * a.x + up * a.y + rt * a.z; };
  b.pelvis = R.at(h + vec3{0, .09f, 0});
  b.spine = norm(dv({sinf(back), cosf(back), clampf(o.steer, -.5f, .5f) * .12f}));
  b.up = up;
  b.hipR = b.shR = rt;
  b.look = norm(dv({1, -.06f, seat ? .15f * sinf(gTime * .3f + (float)o.gen) : o.steer * .8f}));
  if (L.fem) b.shW = .165f;
  if (low || (!cab && L.scale > 1)) b.spine = norm(b.spine - fw * .05f);
  float gas = seat ? 0 : sat(o.rpm / 6000), reach = cab ? .42f : seat > 1 ? .44f : .60f, floor_ = h.y - (cab ? .36f : low ? .16f : .25f);
  for (int q = 0; q < 2; q++) {
    float z = q ? 1.f : -1.f;
    vec3 a = h + vec3{reach + (q ? .02f * gas : -.05f), 0, z * .12f};
    a.y = floor_ + ANKLE;
    (q ? b.anR : b.anL) = R.at(a);
    float t = seat > 1 || cab ? .1f : .5f - (q ? gas * .2f : 0);
    (q ? b.toeR : b.toeL) = R.at(a) + dv({cosf(t) * .15f, sinf(t) * .15f, z * .02f});
    (q ? b.upR : b.upL) = dv({-sinf(t), cosf(t), 0});
    (q ? b.kneeR : b.kneeL) = dv({.35f, 1, z * .18f});
    (q ? b.elbR : b.elbL) = dv({-.3f, -.8f, z * .6f});
  }
  if (seat == 0) {
    WheelPose w = steeringWheel(o.kind);
    vec3 u = norm(projPlane({0, 1, 0}, w.n)), r{0, 0, 1};
    float turn = clampf(o.steer * 2.4f, -1.35f, 1.35f);
    for (int q = 0; q < 2; q++) {
      float a = (q ? .95f : -.95f) + turn * .75f;
      vec3 d = u * cosf(a) + r * sinf(a), p = w.c + d * w.r;
      (q ? b.haR : b.haL) = R.at(p + d * .045f + w.n * .015f);
      (q ? b.pmR : b.pmL) = R.dir(norm(d * -1.f - w.n * .35f)) * .122f;
    }
  } else
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      (q ? b.haR : b.haL) = R.at(h + vec3{.30f, .20f, z * .11f});
      (q ? b.pmR : b.pmL) = dv({.02f, -1, z * -.1f}) * .07f;
    }
  return solveBody(b);
}
// Joints of whoever drives or rides o; passengerSkel for anyone else on board.
static Skel riderSkel(const VehS &o, const Look &L, float effort) { return VEH[o.kind].cls == VC_CAR ? driverSkel(o) : bikeSkel(o, L, effort); }
[[maybe_unused]] static Skel passengerSkel(const VehS &o, const Look &L, int seat) {
  if (VEH[o.kind].cls == VC_CAR) return carSkel(o, L, 0, seat);
  BikeFrame R{o.p, o.q};
  BodyIn b;
  int k = bikeIdx(o.kind);
  static const vec3 HIP[] = {{-.62f, 1.03f, 0}, {-.66f, .83f, 0}, {-.60f, .87f, 0}, {-.62f, .70f, 0}},
                    PEG[] = {{-.52f, .56f, .20f}, {-.36f, .36f, .24f}, {-.16f, .28f, .20f}, {-.46f, .28f, .17f}};
  vec3 h = HIP[k], fw = R.dir({1, 0, 0}), up = R.dir({0, 1, 0}), rt = R.dir({0, 0, 1});
  b.pelvis = R.at(h);
  b.spine = norm(up + fw * (k == 0 ? .45f : .18f));
  b.up = up;
  b.hipR = b.shR = rt;
  b.look = norm(fw + rt * .25f - up * .05f);
  if (L.fem) b.shW = .165f;
  for (int q = 0; q < 2; q++) {
    float z = q ? 1.f : -1.f;
    vec3 a = PEG[k];
    a.z *= z;
    vec3 an = R.at(a) + up * ANKLE - fw * .05f;
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + fw * .15f;
    (q ? b.upR : b.upL) = up;
    (q ? b.kneeR : b.kneeL) = fw * .8f + up * .5f + rt * (z * .5f);
    (q ? b.elbR : b.elbL) = rt * z - up * .6f;
    (q ? b.haR : b.haL) = R.at({h.x + .42f, h.y + .20f, z * .13f});
    (q ? b.pmR : b.pmL) = rt * (z * -.07f) + fw * .04f;
  }
  return solveBody(b);  // arms round the rider's waist
}

// ---- helmets, and the riders of traffic --------------------------------------
struct HelmetArt {
  GpuMesh shell[2];
  void init() {
    for (int q = 0; q < 2; q++) {
      Mesh o;
      BikeKit k(&o, q ? 1 : 2);
      k.paint();
      k.m.st.rough = .15f;
      auto dome = [&](float u, float v) {
        float a = (u - .5f) * TAU * .998f, y = lerp(-.115f, .150f, v), fl = sqrtf(std::max(0.f, 1 - powf((y - .015f) / .137f, 2))),
              r = std::max(.004f, .130f * powf(fl, .8f));
        if (y < -.02f) r = std::max(r, lerp(.094f, .128f, sat((y + .115f) / .095f)));
        float c = cosf(a), chin = smooth(.55f, 1, c) * smooth(.02f, -.05f, y) * .026f;
        return vec3{(r * 1.10f + chin) * c + .004f, y + .015f, -r * .97f * sinf(a)};
      };
      k.skin(34, 20, dome, true);
      k.m.st = S(0x1a2026, M_PLAIN, .05f);
      k.skin(
          16, 8,
          [&](float u, float v) {
            vec3 p = dome(.5f + (u - .5f) * .52f, lerp(.36f, .72f, v));
            vec3 n = norm(vec3{p.x, 0, p.z});
            return p + n * .0045f;
          },
          false);
      if (!q) {
        k.dark();
        for (float z : {-1.f, 1.f}) k.m.cyl({.012f, .055f, z * .124f}, {.012f, .055f, z * .134f}, .017f, .015f, 12);
      }
      shell[q].upload(o);
    }
  }
};
static HelmetArt helmetArt;
static void drawHelmet(const Skel &s, vec3 col, bool far) {
  vec3 up = norm(s.j[J_HEAD] - s.j[J_NECK]), f = norm(s.j[J_LOOK] - s.j[J_HEAD]);
  R.inst(&helmetArt.shell[far], mTrans(s.j[J_HEAD] + up * .010f) * mQuat(qbasis(norm(projPlane(f, up) + up * .02f), up)), {col.x, col.y, col.z, 1});
}
// Who is at the controls of a vehicle: the same person for as long as it exists.
static Look driverLook(const VehS &o) {
  Rng r((int)(o.gen * 7919u % 1000003u));
  Look l = outsideAll(randomLook(r));
  if (o.driver == DR_COP) {
    l.wear &= WR_GLOVES;
    l.topT = 2;
    l.top = rgb(0x16203a);
    l.top2 = rgb(0x24365c);
    l.pants = rgb(0x141a2c);
    l.shoeT = 2;
    l.shoe = rgb(0x141416);
    l.hatT = 2;
    l.hat = rgb(0x121a30);
    l.bag = 0;
  }
  if (l.topT == 3 && VEH[o.kind].cls != VC_CAR) l.topT = 2;
  l.hold = 0;
  l.skirt = false;
  if (l.bag == 2 || l.bag == 3) l.bag = 0;
  if (o.kind == VK_BMX) {
    l.bag = 4;
    l.bagC = rgb(r.chance(.5f) ? 0xd8a01c : 0xc8361e);
    if (l.topT > 2) l.topT = 1;
    l.hatT = r.chance(.6f) ? 2 : 1;
  }
  if (o.kind == VK_SPORTBIKE || o.kind == VK_CHOPPER) {
    l.topT = 2;
    l.open = false;
    l.top = o.kind == VK_CHOPPER ? rgb(0x1c1a1a) : o.col * .55f + vec3{.05f, .05f, .05f};
    l.top2 = rgb(0x26262a);
    l.bag = 0;
    l.shoeT = 2;
    l.shoe = rgb(0x17171a);
    l.phones = false;
  }
  return l;
}
// Draws everybody on two wheels except the player. b is the frame's dynamic mesh.
static void drawRiders(MB &b, const Snap &s, const View &v) {
  vec3 f = norm(v.at - v.eye);
  for (int i = 0; i < VEH_MAX; i++) {
    const VehS &o = s.veh_[i];
    if (o.kind < 0 || o.driver < 0 || i == s.veh || VEH[o.kind].cls == VC_CAR) continue;
    vec3 d = o.p - v.eye;
    float L = len(d);
    if (L > 110 * std::min(2.f, 1.05f / v.fov) || (L > 5 && dot(d, f) < -2 && !(gBehind && L < 70))) continue;
    bool lid = o.kind != VK_BMX;
    Look l = driverLook(o);
    Skel k = riderSkel(o, l, lid ? 0 : .5f);
    if (lid) {
      l.hatT = 0;
      l.hairT = 3;
    }
    drawPerson(b, k, l, lodFor(L));
    if (lid && !(o.gen % 5 == 0 && o.kind == VK_CHOPPER))
      drawHelmet(k, o.kind == VK_SCOOTER ? rgb(o.gen & 1 ? 0xeeeae0 : 0xc8362a) : o.kind == VK_CHOPPER ? rgb(0x18181a) : o.col, L > 14);
  }
}
// ---- drawing vehicles from a snapshot ----------------------------------------
// Intact cars are one body mesh, one glass mesh and four wheels. Once something is loose or gone the car is drawn part by part.

// Hanging parts swing from how the car moves between two drawn snapshots, so replays need nothing extra. One per slot of the pool.
struct Hang {
  uint32_t gen = 0;
  float t = 0;
  vec3 p, v;
  float a[VP_LAMP_L] = {}, w[VP_LAMP_L] = {};  // a, w: angle and speed of every hinge
  static bool hatch(int k) { return k = cutOf(k), k == VK_COMPACT || k == VK_SUV || k == VK_CROSS || k == VK_HATCH || k == VK_MINIVAN; }
  static float rest(int k, int i) {
    return i == VP_HOOD                         ? .07f
           : i == VP_TRUNK                      ? (hatch(k)        ? .10f
                                                   : k == VK_TRUCK ? .05f
                                                   : k == VK_VAN   ? .45f
                                                   : k == VK_PICKUP ? 1.5f
                                                                   : .62f)
           : i >= VP_DOOR_FL && i <= VP_DOOR_RR ? .34f
                                                : 0;
  }
  void step(const VehS &o, float now) {
    float dt = now - t;
    if (o.gen != gen || dt < 0 || dt > .3f || len(o.p - p) > 8) {
      gen = o.gen;
      t = now;
      p = o.p;
      v = {};
      for (int i = 0; i < VP_LAMP_L; i++) {
        a[i] = rest(o.kind, i);
        w[i] = 0;
      }
      return;
    }
    if (dt < 1e-4f) return;
    vec3 vn = lerp(v, (o.p - p) / dt, 1 - expf(-18 * dt)), ac = (vn - v) / dt;
    v = vn;
    p = o.p;
    t = now;
    if (!o.loose) return;
    float al = len(ac);
    if (al > 45) ac = ac * (45 / al);
    quat iq = qconj(o.q);
    ac = qrot(iq, ac);
    float s = qrot(iq, v).x, ss = s * fabsf(s);
    for (int n = 0; n < 3; n++)
      for (int i = VP_HOOD; i <= VP_DOOR_RR; i++) {  // pendulum with wind, springs and stops
        if (!(o.loose >> i & 1)) continue;
        float &x = a[i], &u = w[i], q = 0, lo = .03f, hi = 1.15f, c = cosf(x), z = sinf(x), h = dt / 3;
        if (i == VP_HOOD) {
          q = -11 * c - ac.y * c + .030f * ss * (.3f + z) + sinf(now * 37) * .10f * std::min(20.f, fabsf(s));
          lo = .06f;
          hi = 1.05f;
        } else if (i == VP_TRUNK && (hatch(o.kind) || o.kind == VK_TRUCK)) {
          q = -11 * z + 1.3f * ac.x * c - .006f * ss * z;
          if (o.kind == VK_TRUCK) hi = .22f;
        } else if (i == VP_TRUNK && o.kind == VK_PICKUP) {  // the tailgate falls open and lies there
          q = 11 * z + 2 * c - ac.x * c;
          hi = 1.52f;
        } else if (i == VP_TRUNK && o.kind == VK_VAN)
          q = (rest(o.kind, i) - x) * 2 + 1.2f * ac.x * c;
        else if (i == VP_TRUNK) {
          q = (.66f - x) * 16 - ac.y * c - .016f * ss * z;
          hi = 1.0f;
        } else if (o.kind == VK_MINIVAN && i >= VP_DOOR_RL) {  // runs along its rail as the car brakes and speeds up
          q = -1.1f * ac.x - 1.5f * u;
          hi = 1;
        } else {
          float sg = i & 1 ? 1.f : -1.f;
          q = (rest(o.kind, i) - x) * 2.5f - 1.4f * (ac.x * z + ac.z * sg * c) - .011f * ss * z;
        }
        u += (q - 1.7f * u) * h;
        x += u * h;
        if (x < lo) {
          x = lo;
          u *= -.35f;
        }
        if (x > hi) {
          x = hi;
          u *= -.35f;
        }
      }
    for (int i : {VP_BUMP_F, VP_BUMP_R}) a[i] = .02f * sinf(now * 31 + i) * sat(fabsf(s) / 9) * (o.loose >> i & 1);
  }
  static mat4 slide(float t, float side) { return mTrans({-.98f * t, 0, side * .085f * smooth(0, .12f, t)}); }  // the rear door of a minivan: out of its hole, then back along the rail
  // Where a hanging part sits, relative to the body.
  mat4 pose(const VehS &o, int i) const {
    const int k = o.kind;
    vec3 h = carArt.pivot[k][i];
    quat r;
    if (i <= VP_BUMP_R) {
      vec3 m = carArt.mid[k][i], z = carArt.size[k][i];
      float sg = o.gen >> i & 1 ? 1.f : -1.f, dr = asinf(clampf((m.y - z.y - .03f) / (2 * z.z), 0, .4f));
      h = {m.x, m.y + z.y * .6f, -sg * z.z * .9f};
      r = qmul(qaxis({1, 0, 0}, sg * (dr + a[i])), qaxis({0, 1, 0}, (i ? .05f : -.05f) * sg));
    }  // one end down on the road
    else if (i == VP_HOOD)
      r = qaxis({0, 0, 1}, a[i]);
    else if (i == VP_TRUNK)
      r = k == VK_VAN ? qaxis({0, 1, 0}, -a[i]) : qaxis({0, 0, 1}, k == VK_PICKUP ? a[i] : -a[i]);
    else if (k == VK_MINIVAN && (i == VP_DOOR_RL || i == VP_DOOR_RR))
      return slide(a[i], i & 1 ? 1.f : -1.f);
    else if (i <= VP_DOOR_RR)
      r = qaxis({0, 1, 0}, i & 1 ? a[i] : -a[i]);
    else
      r = qaxis({1, .3f, .2f}, .22f);
    return mTrans(h) * mQuat(r) * mTrans(-h);
  }
};

static bool dealerCar(uint32_t gen);
static const std::vector<VehS> &farTraffic(const Snap &s,
                                           const View &v);  // vehicles that are not in the pool: distant traffic and parked cars, from the traffic module
// How much a box hides what the live camera follows, 0..1: the lens is about to go inside it, or it stands across the line of sight. top: its height at x
template <class F>
static float inTheWay(vec3 p, quat q, vec3 mid, vec3 half, const View &v, bool line, F top) {
  const quat u = qconj(q);
  const vec3 e = qrot(u, v.eye - p) - mid;
  auto out = [&](vec3 a) {
    return std::max(std::max(fabsf(a.x) - half.x, fabsf(a.z) - half.z), a.y > 0 ? a.y - (top(clampf(a.x, -half.x, half.x)) - mid.y) : -a.y - half.y);
  };
  float w = smooth(.40f, .10f, out(e)), deep = 1;
  if (line)
    for (float h : {0.f, v.low}) {
      const vec3 k = qrot(u, v.keep - vec3{0, h, 0} - p) - mid;
      for (int i = 1; i < 24; i++) deep = std::min(deep, out(lerp(e, k, i / 26.f)));
      if (v.low <= 0) break;
    }
  return std::max(w, smooth(-.04f, .14f, -deep));
}
static void drawTank(const VehS &o, const mat4 &X, vec4 coat, bool scope) {  // what moves on it: turret, gun, wheels and every shoe of the tracks
  const CarArt &A = carArt;
  const mat4 T = X * mTrans(TANK_RING) * mQuat(qaxis({0, 1, 0}, -o.ex[0]));
  const int was = R.thin;
  if (scope) R.thin = 4;  // none of the four samples: only its shadow is left
  R.inst(&A.tank[0], T, coat);
  R.inst(&A.tank[1], T * mTrans(TANK_GUN - vec3{o.ex[2] * .35f, 0, 0}) * mQuat(qaxis({0, 0, 1}, o.ex[1])), coat);
  R.thin = was;
  const TankArt::Path &w = TankArt::path();
  const int n = (int)(w.len / TANK_LINK);
  for (int k = 0; k < 2; k++) {
    const float z = k ? TANK_Z : -TANK_Z, run = o.ex[3 + k];
    const float off = fmodf(run, w.len / n);
    for (int i = 0; i < n; i++) {
      vec2 d{1, 0};
      const vec2 p = w.at(i * w.len / n + off, d);
      R.inst(&A.tank[2], X * mTrans({p.x, p.y, z}) * mQuat(qaxis({0, 0, 1}, atan2f(d.y, d.x) + PI)), coat);
    }
    for (float b : {-1.45f, 0.f, 1.45f})
      for (float e : {-.36f, .36f}) R.inst(&A.tank[3], X * mTrans({b + e, .31f, z}) * mQuat(qaxis({0, 0, 1}, -fmodf(run / .255f, TAU))), coat);
    R.inst(&A.tank[4], X * mTrans({2.32f, .76f, z}) * mQuat(qaxis({0, 0, 1}, -fmodf(run / .32f, TAU))), coat);
    R.inst(&A.tank[3], X * mTrans({-2.36f, .66f, z}) * mQuat(qaxis({0, 0, 1}, -fmodf(run / .255f, TAU))), coat);
  }
}
// Turret, gun and eight wheels. Each wheel stands on the ground below it: with four numbers for the springs the middle ones would float over a dip and sink into a kerb.
static void drawLav(const VehS &o, const mat4 &X, int at, float Z, bool burnt, vec4 coat, bool scope = false) {
  const GpuMesh *A = carArt.lav[burnt];
  const int far_ = Z > 35;
  const mat4 T = X * mTrans(LAV_RING) * mQuat(qaxis({0, 1, 0}, -o.ex[0]));
  const int was = R.thin;
  if (scope) R.thin = 4;
  R.inst(&A[far_], T, coat);
  R.inst(&A[2], T * mTrans(LAV_GUN - vec3{o.ex[2] * .10f, 0, 0}) * mQuat(qaxis({0, 0, 1}, o.ex[1])), coat);
  R.thin = was;
  if (Z > 60 && !burnt) return;  // the wheels are part of the shape from there on, but not of a wreck's
  static struct Feet {
    uint32_t gen = 0, solids = 0;
    vec3 p;
    quat q;
    float up[8];
  } feet[VEH_MAX + 1];
  Feet &f = feet[std::min(at, VEH_MAX)];
  const float T_ = suspTravel(VK_LAV), low = -SUSP_REST * T_;
  const uint32_t now = (uint32_t)W.version + 1;
  if (at >= VEH_MAX || f.gen != o.gen || f.solids != now || len(f.p - o.p) > .002f || fabsf(f.q.x - o.q.x) + fabsf(f.q.y - o.q.y) + fabsf(f.q.z - o.q.z) + fabsf(f.q.w - o.q.w) > .0004f) {
    f.gen = o.gen, f.solids = now, f.p = o.p, f.q = o.q;
    const vec3 up = qrot(o.q, {0, 1, 0}), dir = norm(flat(qrot(o.q, {1, 0, 0})) + vec3{1e-5f, 0, 0});
    for (int i = 0; i < 8; i++) {
      const vec3 h = o.p + qrot(o.q, {LAV_AX[i >> 1], LAV_R, i & 1 ? LAV_TRACK : -LAV_TRACK});
      f.up[i] = up.y < .3f ? low : clampf((underTyre(h, dir, LAV_R, h.y + LAV_BUMP) + LAV_R - h.y) / up.y, low, LAV_BUMP + .06f);
    }
  }
  static const float wb = LAV_AX[0] - LAV_AX[3], mid = (LAV_AX[2] + LAV_AX[3]) * .5f;
  for (int i = 0; i < 8; i++) {
    const int ax = i >> 1;
    const float turn = ax < 2 ? atanf(tanf(o.steer) * (LAV_AX[ax] - mid) / wb) : 0;  // all axles go round one point between the rear two
    R.inst(&A[Z > 22 ? 4 : 3], X * mTrans({LAV_AX[ax], LAV_R + f.up[i], i & 1 ? LAV_TRACK : -LAV_TRACK}) * mQuat(qmul(qaxis({0, 1, 0}, -turn), qaxis({0, 0, 1}, -(ax < 2 ? o.spinF : o.spinR)))), coat);
  }
}
inline void Garage::draw(const Snap &s, const View &vw, bool portable) {
  static Hang hang[VEH_MAX + 1];
  // Which force a police car belongs to is settled when it is first seen and stays with it.
  static struct {
    uint32_t gen = 0;
    bool two = false;
  } force[VEH_MAX + 1];
  const vec3 look = norm(vw.at - vw.eye);
  const float zoom = tanf(vw.fov * .5f) / .55f, night = gEnv.night();
  static const mat4 I;
  // The viewer's parked cars can stand right in the path of a recorded run.
  static const std::vector<VehS> none;
  const std::vector<VehS> &more = portable ? none : farTraffic(s, vw);
  static std::vector<std::pair<float, int>> near;
  near.resize(VEH_MAX + more.size());
  int n = 0;
  for (int i = 0; i < VEH_MAX; i++)
    if (s.veh_[i].kind >= 0) {
      float d = len(s.veh_[i].p - vw.eye);
      if (d < 420) near[n++] = {d, i};
    }
  for (size_t i = 0; i < more.size(); i++) near[n++] = {len(more[i].p - vw.eye), VEH_MAX + (int)i};
  std::sort(near.begin(), near.begin() + n);
  int beams = 0, crews = 0, flashes = 0;
  static Mesh crew;
  crew.clear();
  MB cm(&crew, true);
  for (int e = 0; e < n; e++) {
    const int at = near[e].second;
    const VehS &o = at < VEH_MAX ? s.veh_[at] : more[at - VEH_MAX];
    const bool kitted = o.kit > 0 && KitArt::takes(o.kind);
    const Custom &kit = gKits.at(kitted ? o.kit : 0);
    const float D = near[e].first, Z = D * zoom;
    const bool display = dealerCar(o.gen) && at != s.veh && o.driver < 0 && !o.engine && !o.lights && !o.broken && o.dent < 0 && o.burn <= 0 && !o.door && !kitted;
    if (display && Z > 28) {
      R.thin = 0;
      if (D < 90) fx.under(o, D);
      const auto &a = carArt.lot[o.kind];
      R.inst(Z > 110 && a.n ? &a : Z > 60 ? &carArt.far[o.kind] : &carArt.mids[o.kind], mTrans(o.p) * mQuat(o.q), {o.col.x, o.col.y, o.col.z, 1});
      continue;
    }
    const int k = o.kind;
    const VehSpec &sp = VEH[k];
    if (!portable && at == s.veh && gBeamThin > 3) continue;
    bool two = false;
    if (gTown.on && k == VK_POLICE) {
      auto &f = force[std::min(at, VEH_MAX)];
      if (at >= VEH_MAX || f.gen != o.gen + 1) {
        const int ln = gMap.nearest(o.p, nullptr, {0, 0, 0}, false, 40);
        const bool old = at >= VEH_MAX;
        bool q = ln >= 0 ? gMap.road[gMap.lane[ln].road].kind == RK_BRIDGE || !gTown.road[gMap.lane[ln].road].town() : false;
        q = gTown.secondForce({o.p.x, o.p.z}, 110, q);  // cars at a station are that station's
        if (!old) f.gen = o.gen + 1, f.two = q;
        two = q;
      } else
        two = f.two;
    }
    const CarArt &A = two ? carArt2 : carArt;
    fx.under(o, D);
    const bool rides = s.mode == PM_RIDE && o.gen == gRideGen;  // he looks out of it
    const BusLook *bl = nullptr;
    if (!portable && k == VK_BUS)
      if (const auto b = gBusLook.find(o.gen); b != gBusLook.end()) bl = &b->second;
    // The pivot can still be inside the trailer for a moment after the hitch opens.
    const bool following = vw.trailerGen && o.gen == vw.trailerGen;
    R.thin = vw.live && D < 16 && at != s.veh && !rides ? (int)(3 * inTheWay(
                                                              o.p, o.q, {0, sp.cy, 0}, sp.half, vw, s.mode != PM_ENTER && !following,
                                                              [&](float x) { return sp.cls == VC_CAR ? bodyTop(k, x) : sp.cy + sp.half.y; }) +
                                                      .5f)
                                              : 0;
    if (!portable && at == s.veh && gBeamThin) R.thin = gBeamThin;
    if (!portable && at < VEH_MAX && at != s.veh && v[at].airy && v[at].on && v[at].gen == o.gen) R.thin = 2;
    if (sp.cls != VC_CAR) {
      drawBike(o, vw, D);
      continue;
    }
    Hang &hg = hang[std::min(at, VEH_MAX)];
    if (!portable) hg.step(o, s.t);  // the short tape has no loose panels
    const mat4 X = mTrans(o.p) * mQuat(o.q);
    const uint32_t id = (o.gen * 2654435761u) >> 8;
    const vec3 fwd = qrot(o.q, {1, 0, 0}), up = qrot(o.q, {0, 1, 0}), rt = qrot(o.q, {0, 0, 1});
    const bool ahead = dot(o.p - vw.eye, look) > -sp.half.x - 1;
    // colour: sun-faded, dusty or freshly washed, and black once it has burned
    float dirt = display ? 0 : (id & 255) / 255.f;
    dirt *= dirt * (k == VK_LIMO || k == VK_SPORT || k == VK_POLICE ? .06f : .20f);
    float char_ = sat(o.burn * 1.4f);
    vec3 c = lerp(lerp(o.col, vec3{.36f, .33f, .28f}, dirt), vec3{.030f, .026f, .024f}, char_ * .94f);
    vec4 tint{c.x, c.y, c.z, sprayed(k, o.col) ? .75f : 1.f};  // .75: over the olive of armour, see the vertex shader
    if (kitted && Z < 260) tint.w = KitArt::rows(kit, k, c, char_);
    const bool dressed = tint.w > 1.5f;
    // lamps burn at any distance
    const bool on = fmodf(s.t * 1.45f + (id & 15) / 16.f, 1.f) < .5f;
    const int L = char_ > .85f ? o.lights & VL_FIRE : o.lights;
    const uint32_t gone = o.broken;
    auto lit = [&](int m, int def = -1) {
      if (at != vw.tailCam && A.lit[k][m].n) R.inst(&A.lit[k][m], X, {1, 1, 1, 0}, def);
    };
    const vec3 *dn = o.dent >= 0 ? gDents.d[o.dent].d : nullptr;
    const int l = Z < 30 ? 0 : 1, row = dn && Z < 140 ? R.defRow(sp.half, sp.cy, dn) : -1;
    const bool lampL = !(gone >> VP_LAMP_L & 1), lampR = !(gone >> VP_LAMP_R & 1), lid = !((gone | o.loose) >> VP_TRUNK & 1) || k == VK_TRUCK || k == VK_PUMPER || longNose(k) || k == VK_TRAILER || (k == VK_VAN && gTown.on) || modern(cutOf(k));  // lamps in the body, not in the lid
    if (L & VL_HEAD) {
      if (lampL) lit(LT_HEAD_L, row);
      if (lampR) lit(LT_HEAD_R, row);
      if (lid) lit(LT_TAIL, row);
      if (k == VK_BUS) lit(LT_ROOF, row);
    }
    if ((o.driver >= 0 || o.engine) && char_ <= .85f && Z < 160) {  // by law in Canada, on every car made since 1990; only those of today show it as a line
      if (lampL) lit(LT_DAY_L, row);
      if (lampR) lit(LT_DAY_R, row);
    }
    if (L & VL_BRAKE && lid) lit(LT_BRAKE, row);
    if (L & VL_BRAKE && !((gone | o.loose) >> VP_TRUNK & 1)) lit(LT_HIGH, row);
    if (L & VL_REVERSE && lid) lit(LT_REV, row);
    if (L & VL_LEFT && on && lampL) lit(LT_IND_L, row);
    if (L & VL_RIGHT && on && lampR) lit(LT_IND_R, row);
    if (L & VL_TAXI) lit(LT_ROOF, row);
    const float fl = fmodf(s.t * 2.1f + (id & 7) / 8.f, 1.f);
    const bool strobe = fmodf(fl * 6, 1.f) < .55f;
    if (L & VL_SIREN && strobe) lit(fl < .5f ? LT_RED : LT_BLUE, row);
    if (L & VL_SIREN && (k == VK_POLICE || k == VK_PUMPER || medic(k, o.col)) && flashes < 5) {
      flashes++;
      if (strobe)
        R.light(o.p + up * (sp.cy * 2 + .35f) + rt * (fl < .5f ? -.35f : .35f), (fl < .5f || k != VK_POLICE ? vec3{1, .08f, .06f} : vec3{.10f, .22f, 1}) * lerp(1.2f, 5.f, night),
                17);
    }
    if (night > .15f && D < 130 && beams < 12 && L & VL_HEAD && (lampL || lampR)) {
      const auto &f = A.info[k];
      vec3 dir = norm(fwd - up * .075f), col = (modern(cutOf(k)) ? vec3{.92f, .94f, .96f} : vec3{1, .87f, .63f}) * (night * 5.4f);
      if (k == VK_TRAILER) {}
      else if (beams < 3 && lampL && lampR)
        for (float q : {-1.f, 1.f}) R.light(o.p + qrot(o.q, vec3{f.head.x + .06f, f.head.y, f.head.z * q}), col * .62f, 34, norm(dir + rt * (q * .06f)), .90f);
      else
        R.light(o.p + qrot(o.q, vec3{f.head.x + .06f, f.head.y,
                                     lampL && lampR ? 0
                                     : lampL        ? -f.head.z
                                                    : f.head.z}),
                col * (lampL && lampR ? 1 : .6f), 34, dir, .88f);
      if (beams < 7)
        R.light(o.p + qrot(o.q, vec3{f.tail.x - .25f, f.tail.y, 0}), vec3{1, .05f, .03f} * (night * (L & VL_BRAKE ? 1.7f : .5f)), L & VL_BRAKE ? 5.f : 3.2f);
      beams += k != VK_TRAILER;
    }
    if (L & VL_FIRE && D < 160)
      R.light(o.p + up * (sp.cy + .5f) + fwd * (sp.half.x * .4f), vec3{1, .42f, .10f} * (2.6f + .7f * sinf(s.t * 23 + id) + .5f * sinf(s.t * 37)), 13);
    if (k == VK_BUS && L & VL_HEAD && night > .15f && D < 60)
      for (float x : {-3.2f, 1.6f}) R.light(o.p + qrot(o.q, vec3{x, 2.35f, 0}), vec3{.86f, 1, .88f} * (night * 1.3f), 4.2f);
    if (at == vw.tailCam) continue;  // the camera looks out of it: its lamps still shine
    if (char_ > .85f && Z < 90) {  // a wreck that has burned out
      for (int i = -1; i < VP_N; i++) {
        const GpuMesh &h = i < 0 ? A.husk[k].body : A.husk[k].part[i];
        if (h.n && (i < 0 || !(gone >> i & 1))) R.inst(&h, i >= 0 && o.loose >> i & 1 ? X * hg.pose(o, i) : X, {1, 1, 1, 0}, row);
      }
      if (k == VK_LAV) {
        drawLav(o, X, at, Z, true, {1, 1, 1, 0});
        continue;
      }
      if (A.husk[k].guts.n && gone & (1u << VP_HOOD | 1u << VP_TRUNK)) R.inst(&A.husk[k].guts, X, {1, 1, 1, 0}, row);
      for (int i = 0; i < 4; i++)
        if (!(gone >> (VP_WHEEL_FL + i) & 1))
          R.inst(&A.husk[k].wheel, X * mTrans(CarArt::hub(k, i, o.susp[i]) - vec3{0, sp.wheelR * .12f, 0}) *
                                       mQuat(qmul(qaxis({1, 0, 0}, i & 1 ? .08f : -.08f), i & 1 ? quat() : qaxis({0, 1, 0}, PI))));
      continue;
    }
    const vec4 coat = tint.w < 1 ? tint : vec4{1, 1, 1, 0};  // turret, gun and wheels of armour
    const int lv = id >> 4 & 3;
    const bool ambu = medic(k, o.col);
    if (ploughs(k, o.col) && Z < 300) {
      const bool snow = gEnv.snow > .5f;
      R.inst(&A.plough[CarArt::PG_LAMPS], X, tint, row);
      if (snow) {
        R.inst(&A.plough[CarArt::PG_BODY], X, tint, row);
        R.inst(&A.plough[CarArt::PG_BLADE], X * mTrans({0, CarArt::BLADE_UP * o.ex[1], 0}), tint, row);
        R.inst(&A.plough[CarArt::PG_WING], X * CarArt::wingAt(o.ex[2]), tint, row);
      } else
        R.inst(&A.plough[CarArt::PG_WATER], X, tint, row);
      if (const float beat = fmodf(s.t * 1.25f + (id & 7) / 8.f, 1.f); L & VL_HEAD && beat < .30f && fmodf(beat, .17f) < .10f) {
        R.inst(&A.plough[CarArt::PG_LIT], X, {1, 1, 1, 0}, row);
        if (D < 120) R.light(o.p + up * 3.6f + fwd * .8f, vec3{.18f, .36f, 1} * lerp(1.f, 5.5f, night), 18);
      }
    }
    if (k == VK_TRAILER && Z < 160) R.inst(&A.legs, X * mTrans({0, -CarArt::LEGS * o.ex[0], 0}), {1, 1, 1, 0}, row);
    const bool towing = tows(k, o.col);
    if (towing && Z < 300) {
      R.inst(&A.deck[1], X, tint, row);
      R.inst(&A.deck[0], X * mTrans({TowDeck::PX, TowDeck::PY, 0}) * mQuat(qaxis({0, 0, 1}, TowDeck::tip(o.ex[0]))) * mTrans({-TowDeck::PX - TowDeck::slide(o.ex[0]), -TowDeck::PY, 0}), {1, 1, 1, 0}, row);
      if (const float beat = fmodf(s.t * 1.2f + (id & 7) / 8.f, 1.f); o.ex[1] > .5f && beat < .35f) {
        R.inst(&A.deck[2], X, {1, 1, 1, 0}, row);
        if (D < 120) R.light(o.p + up * 3.3f + fwd * .6f, vec3{1, .55f, .08f} * lerp(1.f, 4.5f, night), 14);
      }
    }
    if (k == VK_PUMPER && Z < 120) {
      R.inst(&A.monitor[0], X, {1, 1, 1, 0}, row);
      R.inst(&A.monitor[1], X * mTrans(CarBuild::pumpGun()) * mQuat(qmul(qaxis({0, 1, 0}, -o.ex[0]), qaxis({0, 0, 1}, o.ex[1]))), {1, 1, 1, 0}, row);
    }
    if (k == VK_CART && Z < 170) {
      const int what = cartOf(o.col);
      if (what < 2) R.inst(&A.cart[0][l], X, {1, 1, 1, 0}, row);
      if (what) R.inst(&A.cart[what][l], X, {1 - char_, 1 - char_, 1 - char_, 0}, row);
    }
    const int hauler = hauls(k, o.col);
    if (hauler && Z < 300) {
      const GpuMesh *H = A.haul[hauler - 1];
      R.inst(&H[0], X, tint, row);
      if (Z < 60) R.inst(&H[1], X * mTrans(HAUL_AXIS) * mQuat(qaxis({0, 0, 1}, -1.0f * sinf(PI * o.ex[0]) + .30f)), {1, 1, 1, 0}, row);  // out over what was tipped in, down and back with it
      if (const float beat = fmodf(s.t * 1.1f + (id & 7) / 8.f, 1.f); L & VL_HEAD && beat < .32f) {
        R.inst(&H[2], X, {1, 1, 1, 0}, row);
        if (D < 120) R.light(o.p + up * 3.5f + fwd * .72f, vec3{1, .55f, .08f} * lerp(1.f, 4.5f, night), 16);
      }
    }
    const GpuMesh *sign = hauler || ploughs(k, o.col) || k == VK_VAN && (ambu || (id >> 9 & 3) == 0) ? nullptr : A.livery[k][lv].n ? &A.livery[k][lv] : nullptr;
    if (k == VK_MUSCLE && (gone | o.loose) >> VP_HOOD & 1) sign = nullptr;
    if (kit.painted() && (k == VK_MUSCLE || k == VK_VAN)) sign = nullptr;  // painted over
    if (ambu) {
      R.inst(&A.medic[0], X, tint, row);
      if (L & VL_SIREN && strobe) R.inst(&A.medic[fl < .5f ? 1 : 2], X, {1, 1, 1, 0}, row);
    }
    const bool pupil = learns(k, o.col);
    if (k == VK_STOCK && Z < 300)
      if (const GpuMesh &m = A.stock[stockOf(o.col)]; m.n) R.inst(&m, X, {1 - char_, 1 - char_, 1 - char_, 1}, row);
    if (pupil && Z < 200) R.inst(&A.learner, X, tint, row);
    if (sign && Z < 260) {
      vec3 sc = k == VK_MUSCLE ? lerp(lv ? vec3{.05f, .05f, .055f} : vec3{.85f, .85f, .83f}, {.03f, .026f, .024f}, char_) : c;
      if (k == VK_MUSCLE && lv == (o.col.x + o.col.y + o.col.z < 1.2f)) sc = vec3{.9f, .9f, .9f} - sc;
      R.inst(sign, X, {sc.x, sc.y, sc.z, 1}, row);
      if (!portable && k == VK_BUS && gTown.on) {
        static const vec3 at[3] = {BusAds::middle(0), BusAds::middle(1), BusAds::middle(2)};
        const int *ad = ads.onBus(o.gen, o.p);
        for (int q = 0; q < 3; q++)
          if (const GpuMesh *m = BusAds::of(q, ad[q])) {
            R.inst(m, X, {1, 1, 1, 1}, row);
            ads.offer(1ull << 40 | (uint64_t)o.gen << 2 | q, &ads.all[ad[q]], xform(X, at[q]), norm(xdir(X, q == 2 ? vec3{-1, 0, 0} : vec3{0, 0, q ? -1.f : 1.f})), q == 2 ? .8f : 1.05f);
          }
      }
      if (!portable && k == VK_BUS && (!gTown.line.empty() || transit.on) && Z < 140) R.inst(&BusSigns::of(o.gen), X, {1, 1, 1, 1}, row);
    }
    if (k == VK_LAV) drawLav(o, X, at, Z, false, coat, sim.scope && at == s.veh);
    if (Z > 170) {
      R.inst(hauler ? &A.bareFar : &A.far[k], X, tint);
      continue;
    }

    // body: whole, or piece by piece
    const uint32_t PARTS = 0xff | 1u << VP_LAMP_L | 1u << VP_LAMP_R, PANES = 15u << VP_GLASS_F;
    const CarArt::Lod &g = hauler ? A.bareLod[l] : A.lod[k][l];
    const int odd = l == 0 && !display && !kitted && k <= VK_SUV && k != VK_CAB && (id >> 12 & 31) == 0 ? VP_DOOR_FL + (id >> 17 & 3) : -1;
    const bool apart = (gone | o.loose) & PARTS || odd >= 0 || fabsf(o.door) > .01f || (bl && (bl->door[0] > .01f || bl->door[1] > .01f)) || (k == VK_MINIVAN && o.ex[6] > 0);  // odd: one door from the scrapyard in another colour
    if (l && Z > 60 && !apart && !(gone >> VP_WHEEL_FL & 15) && !(dressed && kit.v[Custom::RIM])) {
      R.inst(hauler ? &A.bareMid : &A.mids[k], X, tint, row);
      continue;
    }
    const bool rearInLid = Hang::hatch(k) || k == VK_VAN;
    const int swung = k == VK_BUS ? (o.door < -.01f ? VP_DOOR_FL : -1) : fabsf(o.door) > .01f ? (o.door > 0 ? VP_DOOR_FL : VP_DOOR_FR) : -1;
    auto place = [&](int i) {
      if (k == VK_MINIVAN && i == VP_DOOR_RR && o.ex[6] > 0) return X * Hang::slide(o.ex[6], 1);
      if (i == swung) {
        if (k == VK_BUS) return X * mTrans(driverWindow(-o.door));
        if (flies(k)) return X * mTrans(AirArt::slide(k == VK_HELI, -sgn(o.door), fabsf(o.door)));
        if (armoured(k)) return X * HullAccess(k, -sgn(o.door)).open(fabsf(o.door));
        vec3 h = A.pivot[k][i];
        return X * mTrans(h) * mQuat(qaxis({0, 1, 0}, -1.12f * o.door)) * mTrans(-h);
      }
      return o.loose >> i & 1 ? X * hg.pose(o, i) : X;
    };
    if (sim.glass && at == s.veh && s.mode == PM_CAR) {
      const vec3 *glass = A.info[k].glass;
      // A blow can push the housing back over the old eye. Follow the glass as the metal bends.
      auto centre = [&](int i) { return dn ? glass[i] + latticeAt(sp, dn, glass[i]) : glass[i]; };
      auto &rear = R.rear;
      rear = {};
      rear.on = true, rear.seat = sim.seat, rear.over = sim.over;
      rear.up = up;
      rear.sides = glass[0].y && !glass[2].y;
      if (!rear.sides) {
        // Look through the actual back window. With no window, or for the hood display, see past the body
        // but keep enough distance to recognise a car right up against the bumper.
        const bool window = sim.seat && k != VK_VAN && k != VK_SPORT;
        const vec3 p = sim.seat ? centre(2) : vec3{0, sp.cy + sp.half.y * .7f, 0};
        const vec3 e = xform(X, p);
        const float down = window ? .022f : .055f + .09f * std::max(0.f, p.y - 1.3f);
        rear.glass[2] = {e, e + xdir(X, {-1, -down, 0}), true, window ? 0 : p.x + sp.half.x + .12f};
        rear.snow = shields.cap * .75f;
      }
      if (rear.sides || sim.seat) {
        for (int j = 0; j < 2; j++) {
          const int door = j ? VP_DOOR_FR : VP_DOOR_FL;
          // The hood display can still use the original mounting point after the door is gone.
          const bool fixed = (k == VK_BUS && gTown.on) || (!sim.seat && (gone >> door & 1));
          if (!glass[j].y || (!fixed && (gone >> door & 1))) continue;
          const mat4 M = fixed ? X : place(door);
          const vec3 eye = xform(M, centre(j));
          vec3 aim{-10, rear.sides ? -1.3f : -.65f, j ? 2.5f : -2.5f};
          // A swinging door turns the reflected view through twice the angle of the glass.
          if (!fixed && (door == swung || (o.loose >> door & 1))) aim = qrot(qconj(o.q), xdir(M, aim));
          rear.glass[j] = {eye, eye + xdir(M, aim), true};
        }
      }
    }
    // The doors of a bus fold in to either side: the pair of leaves is drawn once for each, half as wide.
    const auto leaf = [&](int i) {
      if (k != VK_BUS) return 0.f;
      if (i == VP_DOOR_FR) return std::max(o.door, bl ? bl->door[0] : 0.f);
      return i == VP_DOOR_RR && bl ? bl->door[1] : 0.f;
    };
    const auto fold = [&](int i, int e, float w) {
      const vec2 ends = busOpening(i == VP_DOOR_FR);
      const float x = e ? ends.y : ends.x;
      mat4 half;
      half.m[0] = .5f;
      return X * mTrans({x, 0, 1.27f}) * mQuat(qaxis({0, 1, 0}, (e ? -1.45f : 1.45f) * w)) * half * mTrans({-x, 0, -1.27f});
    };
    if (!apart)
      R.inst(&g.whole, X, tint, row);
    else {
      R.inst(&g.body, X, tint, row);
      for (int i = 0; i < VP_N; i++)
        if (g.part[i].n && !(gone >> i & 1)) {
          if (const float w = leaf(i); w > .01f)
            for (int e : {0, 1}) R.inst(&g.part[i], fold(i, e, w), tint, row);
          else
            R.inst(&g.part[i], place(i), i == odd ? vec4{.23f, .22f, .21f, 1} : tint, row);
        }
      if (l == 0 && A.guts[k].n && ((gone | o.loose) >> VP_HOOD & 1 || (gone | o.loose) >> VP_TRUNK & 1 || !lampL || !lampR)) R.inst(&A.guts[k], X, tint, row);
    }
    // glass: whole, cracked or knocked out; a door takes its window along
    const bool mine = rides || (sim.seat && at == s.veh);  // looking out through it: dust and stipple that suit a pane seen from the street would sit right before the eyes
    const int motor = at == s.veh ? (int)Windshields::OWN : (int)(id >> 3 & 7);
    const bool rained = l == 0 && Z < 14 && char_ <= .85f && shelled(k) && shields.any();
    if (!apart && !((gone | o.loose) & PANES && l == 0)) {
      if (g.glass.n && !mine) R.inst(&g.glass, X, {1, 1, 1, 0}, row);
      if (g.glass.n && rained) shields.list.push_back({&g.glass, X, row, motor, mine, &A.shield[k]});
    } else {
      for (int i : {VP_LAMP_L, VP_LAMP_R})
        if (g.pane[i].n && !(gone >> i & 1)) R.inst(&g.pane[i], place(i), {1, 1, 1, 0}, row);
      for (int i = 0; i < 8; i++) {
        const GpuMesh &pn = i < 4 ? g.pane[VP_GLASS_F + i] : g.dpane[i - 4];
        int bit = i < 4 ? VP_GLASS_F + i : i & 1 ? VP_GLASS_RT : VP_GLASS_L, host = i >= 4 ? VP_DOOR_FL + i - 4 : i == 1 && rearInLid ? (int)VP_TRUNK : -1;
        if (!pn.n || (host >= 0 && gone >> host & 1)) continue;
        mat4 Y = host >= 0 ? place(host) : X;
        bool out = gone >> bit & 1;
        if (const float w = host >= 0 ? leaf(host) : 0; w > .01f) {
          if (!out && !mine)
            for (int e : {0, 1}) R.inst(&pn, fold(host, e, w), {1, 1, 1, 0}, row);
          continue;
        }
        if ((l || !out) && !mine) R.inst(&pn, Y, {1, 1, 1, 0}, row);
        if (!out && rained) shields.list.push_back({&pn, Y, row, motor, mine, &A.shield[k]});
        if (l == 0 && (out || o.loose >> bit & 1)) R.inst(out ? &A.shard[k][i] : &A.crack[k][i], Y, {1, 1, 1, 0}, row);
      }
    }
    if (!portable && Z < 60 && !hauler) holes.car(o, dn, vw.eye, [&](int i) { return i >= 0 ? place(i) : X; });
    if (l == 0 && char_ <= .85f && shelled(k)) {
      const Shield &sc = A.shield[k];
      if (sc.blades && !(gone >> VP_GLASS_F & 1)) {
        if (Z < 26 && o.driver >= 0 && shields.moves(motor)) {
          MB m(&shields.arms);
          const vec3 far_ = o.p - shields.from;
          sc.wipers(m, shields.motor[motor].up(), [&](vec3 p) { return far_ + qrot(o.q, dn ? p + latticeAt(sp, dn, p) : p); });
        } else
          R.inst(&A.wipe[k], X, {1, 1, 1, 0}, row);
      }
    }
    if (k == VK_HELI && char_ <= .85f) {
      R.inst(&A.air[0], X * mTrans(HELI_MAST) * mQuat(qaxis({0, 1, 0}, o.ex[3])));
      R.inst(&A.air[1], X * mTrans({-6.3f, 2.75f, .2f}) * mQuat(qaxis({0, 0, 1}, o.ex[3] * 2.3f)));
    }
    if (k == VK_PLANE && char_ <= .85f) R.inst(&A.air[2], X * mTrans(PLANE_PROP + vec3{.12f, 0, 0}) * mQuat(qaxis({1, 0, 0}, o.ex[3])));
    if (k == VK_TANK) {
      R.inst(&A.tank[nameless(k, o.col) ? 5 : 6], X, coat);
      if (Z < 60) drawTank(o, X, coat, sim.scope && at == s.veh);
      else R.inst(&A.tank[0], X * mTrans(TANK_RING) * mQuat(qaxis({0, 1, 0}, -o.ex[0])), coat);
    }
    // wheels: suspension, steering, spin, and pushed askew by a bent body
    const int ws = id % A.wheels[k];
    const float spd = portable ? (at == s.veh ? len(s.vel) : 0) : len(hg.v);
    for (int i = k == VK_TRAILER ? 2 : 0; i < (noCabin(k) && k != VK_TRAILER ? 0 : 4); i++) {
      if (gone >> (VP_WHEEL_FL + i) & 1) continue;
      vec3 h = CarArt::hub(k, i, o.susp[i]);
      float camber = 0, toe = i < 2 ? -o.steer : 0;
      if (dn) {
        vec3 m = latticeAt(sp, dn, h), t = latticeAt(sp, dn, h + vec3{0, .25f, 0}), b = latticeAt(sp, dn, h - vec3{0, .25f, 0}),
             q = latticeAt(sp, dn, h + vec3{.3f, 0, 0});
        h.x += clampf(m.x * .8f, -.45f, .45f);
        h.z += clampf(m.z, -.24f, .24f) * .7f;
        camber = clampf((t.z - b.z) * 1.2f, -.35f, .35f);
        toe += clampf((m.z - q.z) * 1.5f, -.3f, .3f);
      }
      if (i > 1 && CarArt::axles(k)) {
        for (float x : {-CarArt::TANDEM, CarArt::TANDEM})
          for (int in_ = 0; in_ < (Z < 60 ? 2 : 1); in_++)
            R.inst(&A.wheel[k][ws][in_ || Z > 20 ? 1 : spd > 13 ? 2 : 0], X * mTrans(h + vec3{x, 0, in_ * (i & 1 ? -1.f : 1.f) * (sp.wheelW + .03f)}) * mQuat(qmul(qaxis({0, 0, 1}, -o.spinR), i & 1 ? quat() : qaxis({0, 1, 0}, PI))));
        continue;
      }
      if (i > 1 && (k == VK_TRUCK || k == VK_BUS || k == VK_PUMPER) && Z < 60)
        R.inst(&A.wheel[k][ws][1], X * mTrans(h + vec3{0, 0, (i & 1 ? -1.f : 1.f) * (sp.wheelW + .03f)}) * mQuat(qaxis({0, 0, 1}, -o.spinR)));  // twin tyres
      if (o.loose >> (VP_WHEEL_FL + i) & 1) camber += .10f * sinf(i < 2 ? o.spinF : o.spinR) + (i & 1 ? .14f : -.14f);
      const int wl = Z > 20 ? 1 : spd > 13 ? 2 : 0;
      const KitArt::Wheel *own = dressed && kit.v[Custom::RIM] ? &KitArt::wheel(k, kit) : nullptr;
      if (own && Z < 20) R.inst(&own->cal, X * mTrans(h) * mQuat(qmul(qaxis({0, 1, 0}, toe), qmul(qaxis({1, 0, 0}, camber), i & 1 ? quat() : qaxis({0, 1, 0}, PI)))), tint);
      R.inst(own ? &own->lod[wl] : &A.wheel[k][ws][wl],
             X * mTrans(h) *
                 mQuat(qmul(qmul(qaxis({0, 1, 0}, toe), qaxis({1, 0, 0}, camber)),
                            qmul(qaxis({0, 0, 1}, -(i < 2 ? o.spinF : o.spinR)), i & 1 ? quat() : qaxis({0, 1, 0}, PI)))), own ? tint : vec4{1, 1, 1, 0});
    }
    if (l || !ahead || noCabin(k)) continue;
    const auto &f = A.info[k];
    auto in = [&](vec3 p) { return X * mTrans(dn ? p + latticeAt(sp, dn, p) : p); };  // things inside move with the shell around them
    if (Z < 32) {
      mat4 sc;
      sc.m[0] = sc.m[5] = sc.m[10] = f.helmR;
      R.inst(modern(cutOf(k)) ? &A.helmNow : &A.helm, X * mTrans(dn ? f.helm + helmPush(sp, dn, f.helm) : f.helm) * mQuat(qmul(qaxis({0, 0, 1}, -f.helmTilt), qaxis({1, 0, 0}, o.steer * 3))) * sc);
    }
    if (mine && f.dialS.x > 0) {  // speed, revs, fuel, water, volts, oil: middle and radius as CarSigns::dials prints them
      const float run = o.engine ? 1.f : 0, kmh = fabsf(dot(s.vel, qrot(o.q, {1, 0, 0}))) * 3.6f;
      const float n[6][4] = {{98, 54, 48, gTown.on ? kmh / 240 : kmh / 1.609f / 140}, {214, 54, 48, o.rpm / 8000}, {292, 80, 24, .7f * run}, {292, 28, 24, .48f * run}, {24, 28, 22, .55f * run}, {24, 80, 22, run * .5f}};
      for (auto &q : n) {
        mat4 sc;
        sc.m[0] = sc.m[5] = sc.m[10] = q[2] / 320 * f.dialS.x;
        const vec3 m = xform(f.dial, {(q[0] / 320 - .5f) * f.dialS.x, (q[1] / 110 - .5f) * f.dialS.y, .003f});
        mat4 F = f.dial;
        F.m[12] = m.x, F.m[13] = m.y, F.m[14] = m.z;
        R.inst(&A.gauge, X * (dn ? mTrans(latticeAt(sp, dn, m)) : mat4()) * F * mQuat(qaxis({0, 0, 1}, lerp(3.9f, -.76f, clampf(q[3], 0, 1.02f)))) * sc);
      }
    }
    if (Z < 36)
      for (int q = 0; q < 2; q++) {
        int on_ = f.plateOn[q];
        if ((on_ >= 0 && gone >> on_ & 1) || k == VK_CART) continue;
        if (!q && k != VK_BUS && (id >> 20 & 15) == 0) continue;
        mat4 P = f.plate[q];
        if (dn) P = mTrans(latticeAt(sp, dn, {P.m[12], P.m[13], P.m[14]})) * P;
        R.inst(&A.plate[k == VK_CAB ? 14 + (id & 1) : id % 14], (on_ >= 0 && o.loose >> on_ & 1 ? X * hg.pose(o, on_) : X) * P);
      }
    // people: posed and steering close by, frozen stand-ins farther off, fares and passengers in the back
    if (Z > 40 || (R.thin > 1 && at != s.veh)) continue;  // posed people never thin out: in a car that is nearly gone he would sit in mid air
    if (!portable) for (auto &q : gFares)
      if (q.gen == o.gen && s.t >= q.t0 && s.t < q.t1) drawPerson(cm, fareSkel(o, q.back), q.look, Z < 7 ? 0 : 1);
    if (o.driver >= 0) {
      bool me = o.driver == DR_PLAYER;
      vec3 hd = o.p + qrot(o.q, sp.seat + vec3{0, .7f, 0});
      if (me && !(s.flags & SNF_HIDE)) {
      } else if (len(hd - vw.eye) < .5f) {
      } else if (me || (Z < (k == VK_CART ? 26 : 13) && crews < 3)) {
        crews++;
        drawPerson(cm, driverSkel(o), CarArt::crewLook(o.gen, o.driver), me || Z < 7 ? 0 : 1);
      } else
        R.inst(&A.sitter[0][o.driver == DR_COP ? CarArt::CREW - 1 : id % (CarArt::CREW - 1)], in({sp.seat.x, std::min(sp.seat.y, f.roofY - .71f), sp.seat.z}));
      if (k == VK_POLICE && id >> 5 & 1) R.inst(&A.sitter[1][CarArt::CREW - 1], in({sp.seat.x, sp.seat.y, -sp.seat.z}));
      if (!portable && k == VK_CART && !me && cartOf(o.col) == 1 && id >> 6 & 1) R.inst(&A.sitter[1][(id >> 3) % (CarArt::CREW - 1)], in({sp.seat.x, sp.seat.y, -sp.seat.z}));
      if (!portable && pupil && !me) R.inst(&A.sitter[1][(id >> 3) % (CarArt::CREW - 1)], in({sp.seat.x, std::min(sp.seat.y, f.roofY - .71f), -sp.seat.z}));  // the instructor
      if (!portable && k == VK_CAB && !me && !(L & VL_TAXI)) R.inst(&A.sitter[1][(id >> 3) % (CarArt::CREW - 1)], in(vec3{-.84f, .60f, id >> 6 & 1 ? .40f : -.40f} * gFit[k]));
      if (bl)
        for (int q = 0; q < 30; q++) {
          if (!(bl->seats >> q & 1)) continue;
          const vec3 p = riderAt(q);
          if (const float d = len(o.p + qrot(o.q, p + vec3{0, .5f, 0}) - vw.eye); d > .45f) R.inst(&carArt.rider[d < 3.5f ? 0 : d < 10 ? 1 : 2][(id + q * 5) % CarArt::RIDERS], in(p));
        }
      if (bl) {
        const float mx = gRideGen == o.gen ? qrot(qconj(o.q), s.sk.j[J_CHEST] - o.p).x : 1e9f;
        vec3 p;
        quat t;
        for (int q = 0; CarArt::standsAt(id, bl->seats, q, mx, p, t); q++)
          if (const vec3 h = o.p + qrot(o.q, p + vec3{0, 1.2f, 0}) - vw.eye; len(flat(h)) > .22f)
            R.inst(&carArt.stander[len(h) < 3.5f ? 0 : len(h) < 10 ? 1 : 2][(id + q * 3) % CarArt::STANDERS], in(p) * mQuat(t));
      } else if (k == VK_BUS)
        for (int q = 0; q < 14; q++)
          if (id >> q & 1) {
            bool back = q > 9;
            R.inst(&A.sitter[1][(id + q * 5) % (CarArt::CREW - 1)],
                   in({back ? -3.95f - (gTown.on ? BUS_MORE : 0) - .75f * (q & 1) : 3.0f - .80f * (q / 2), back ? 1.38f : 1.0f, (q & 1 ? .74f : -.74f) + (q % 3 - 1) * .2f}));
          }
    }
  }
  R.thin = 0;
  if (!shields.arms.i.empty()) shields.armsG.upload(shields.arms, true), R.inst(&shields.armsG, mTrans(shields.from));
  if (!crew.i.empty()) {
    carArt.crew.upload(crew, true);
    R.inst(&carArt.crew, I);
  }
  for (auto &d : s.deb) {  // pieces that have come off
    if (d.mesh < 0 || len(d.p - vw.eye) > 130) continue;
    const CarArt &A = carArt;
    mat4 X = mTrans(d.p) * mQuat(d.q);
    const int fixture = d.prop();
    if (R.thin = 0; vw.live && len(d.p - vw.eye) < 16) {
      const GpuMesh *m = fixture >= 0 && fixture < PR_COUNT ? &W.propMesh[fixture]
                         : d.mesh >= 100 && d.mesh < 100 + VK_N * VP_N && shelled((d.mesh - 100) / VP_N) ? &A.lod[(d.mesh - 100) / VP_N][0].part[(d.mesh - 100) % VP_N]
                                                                                 : nullptr;
      if (m && m->n && len(m->h) > .35f) R.thin = (int)(3 * inTheWay(d.p, d.q, m->c, m->h, vw, true, [&](float) { return m->c.y + m->h.y; }) + .5f);
    }
    if (d.mesh >= World::OWN0) {
      if (const GpuMesh *m = W.ownOff(d.mesh - World::OWN0)) R.inst(m, X), R.inst(W.offMesh(W.own[d.mesh - World::OWN0].kind), X);
      continue;
    }
    if (fixture >= 0) {
      for (int i = 0; i < 12; i++) X.m[i] *= i < 4 ? d.col.x : i < 8 ? d.col.y : d.col.z;  // trees are not all of one size
      if (fixture == PR_STOCK) R.inst(W.offMesh(fixture), X, {1.f + d.kit, 1, 1, 0});
      else if (fixture < PR_COUNT) R.inst(W.offMesh(fixture), X);
      continue;
    }
    int k = (d.mesh - 100) / VP_N, i = (d.mesh - 100) % VP_N;
    if (k >= VK_N || !shelled(k)) continue;
    vec4 t{d.col.x, d.col.y, d.col.z, 1};
    if (d.kit > 0 && KitArt::takes(k)) t.w = KitArt::rows(gKits.at(d.kit), k, d.col, 0);
    const int row = d.dent >= 0 && len(d.p - vw.eye) < 45 ? R.defRow(VEH[k].half, VEH[k].cy, gDents.d[d.dent].d) : -1;
    if (i >= VP_WHEEL_FL && i <= VP_WHEEL_RR) {
      const bool own = t.w > 1.5f && gKits.at(d.kit).v[Custom::RIM];
      R.inst(own ? &KitArt::wheel(k, gKits.at(d.kit)).lod[0] : &A.wheel[k][0][0], X * mTrans(CarArt::hub(k, i - VP_WHEEL_FL, SUSP_REST)) * mQuat(i & 1 ? quat() : qaxis({0, 1, 0}, PI)), own ? t : vec4{1, 1, 1, 0});
      continue;
    }
    if (A.lod[k][0].part[i].n) R.inst(&A.lod[k][0].part[i], X, t, row);
  }
  R.thin = 0;
}
