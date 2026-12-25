// ============================================================================
//  SNOW UNDER THE WHEELS
//     What lies on the ground in winter, wheel by wheel: how it holds and how
//     it drags. Follows from the map, the day and the weather alone, so that
//     everybody in one world stands on the same snow. The banks behind the
//     kerbs are built in kit_shops.inc, the tyres are in crash.h, how traffic
//     takes it is in traffic.h.
// ============================================================================
struct Snow {
  enum Kind : uint8_t { BARE, SALTED, PACKED, TRODDEN, DEEP, GLAZED };
  struct Feel {
    float grip = 1, drag = 0;  // of what a dry road gives; share of the load on the wheel
    Kind kind = BARE;
    bool white() const { return kind >= PACKED; }
    int surf() const { return kind == DEEP ? SF_SNOW : SF_PACKED; }  // for marks and what is thrown up
  };
  static bool lies() { return gEnv.snow > .5f; }
  static float share() { return smooth(.5f, 1, gEnv.snow); }  // so that nobody loses his grip at once when it begins to lie

  // ---- the road at a place. Asked for by every wheel in every tick, so it is remembered by squares of 2 m ----
  enum { STOPS = 16, DECK = 32, HOLLOW = 64 };  // STOPS: where everybody brakes before a crossing; HOLLOW: where water gathers
  struct Level {
    int top = PACKED, low = PACKED;  // two roads where a bridge passes over another
    float deck = NONE;               // what lies lower than this is under the bridge
  };
  static constexpr float NONE = -1e4f;
  static const Level &level(float x, float z) {
    struct Cell {
      int a = 1 << 30, b = 0;
      Level k;
    };
    static Cell memo[4096];
    const int a = (int)floorf(x / 2), b = (int)floorf(z / 2);
    Cell &c = memo[((uint32_t)a * 73856093u ^ (uint32_t)b * 19349663u) & 4095];
    if (c.a != a || c.b != b) c.a = a, c.b = b, c.k = survey({a * 2 + 1.f, b * 2 + 1.f});
    return c.k;
  }
  static int road(float x, float z, float y = 1e9f) {  // y: of the wheel or foot
    if (!gTown.on) return SALTED;
    const Level &k = level(x, z);
    return y > k.deck ? k.top : k.low;
  }
  static Level survey(vec2 p) {
    if (!(p.x >= gTown.x0 && p.y >= gTown.z0 && p.x < gTown.x1 && p.y < gTown.z1)) return {};
    int rank[2] = {99, 99}, more[2] = {};
    bool under = false;
    float deck = 1e9f;
    for (int id : gTown.roadsIn[(size_t)gTown.iz(p.y) * gTown.nx + gTown.ix(p.x)]) {
      const TownRoad &r = gTown.road[id];
      if (Kit::offRoad(r, p) > r.hw + 1.5f) continue;
      if (r.tunnel()) {
        under = true;
        continue;
      }
      const int up = r.bridge();
      if (up) deck = std::min(deck, over(r, p) - 2.2f);
      for (int e = 0; e < 2; e++) {
        const Junction &j = gMap.node[e ? r.n1 : r.n0];
        const float d = len(vec2{j.p.x, j.p.z} - p);
        if ((j.signal || r.halt(e)) && d > j.rx && d < j.rx + 13) more[up] |= STOPS;
      }
      rank[up] = std::min(rank[up], r.rank);
    }
    if (rank[0] < 99 && rank[1] == 99) {
      const float d = 14, round = (gTown.land(p.x + d, p.y) + gTown.land(p.x - d, p.y) + gTown.land(p.x, p.y + d) + gTown.land(p.x, p.y - d)) / 4;
      if (round - gTown.land(p.x, p.y) > .08f) more[0] |= HOLLOW;
    }
    const auto kind = [&](int i) { return rank[i] == 99 ? under ? (int)BARE : (int)PACKED : (rank[i] > 4 ? PACKED : SALTED) | more[i]; };  // no road: a parking lot, a driveway
    Level o;
    o.low = o.top = kind(0);
    if (rank[1] < 99) o.top = kind(1) | DECK, o.deck = deck;
    return o;
  }
  static float over(const TownRoad &r, vec2 p) {  // how high the road runs beside p
    float best = 1e9f, y = 0;
    for (size_t i = 0; i + 1 < r.p.size(); i++) {
      const vec2 a{r.p[i].x, r.p[i].z}, e = vec2{r.p[i + 1].x, r.p[i + 1].z} - a, w = p - a;
      const float t = clampf(dot(w, e) / std::max(.01f, dot(e, e)), 0, 1);
      if (const float d = len(w - e * t); d < best) best = d, y = lerp(gTown.up(r.p[i], r.atop).y, gTown.up(r.p[i + 1], r.atop).y, t);
    }
    return y;
  }

  // ---- ice. In patches of some metres, up to a third of the ground: on bridges, where cars stop, in hollows. The shader draws it by the same formula, see iceAt() in renderer.h ----
  static float glaze(float x, float z) { return sinf(x * .83f + sinf(z * .47f) * 2) + sinf(z * 1.07f + sinf(x * .39f) * 2); }
  // How far it has formed on bridges, on roads, on salted roads. Under snow that lies wheels polish it, where salt does not get at it.
  static vec3 frozen() {
    return lerp(gEnv.ice, vec3{1, 1, smooth(.35f, .65f, gEnv.water)} * smooth(2.6f, .6f, gEnv.temp), share());
  }
  static bool icy() { return gEnv.ice.x > .02f || rink; }  // ice without snow
  static vec3 kept(int road) {  // which of the three a square of road() has
    const int k = road & 15;
    if (k == BARE) return {};
    return {road & DECK ? 1.f : 0.f, k == PACKED && road & (STOPS | HOLLOW) ? 1.f : 0.f, k == SALTED && road & (STOPS | HOLLOW) ? 1.f : 0.f};
  }
  static bool sheltered(float x, float z, float y) {  // dry below the lid of an underpass, on top of it as anywhere
    if (!gTown.on) return false;
    float a;
    if (const Underpass *c = gTown.bore(x, z, &a); c && c->lidded(a) && y < gTown.land(x, z) - 1) return true;
    return gTown.lidded(x, z);
  }
  static inline bool rink = false;  // for scripts: ice all over
  static float ice(float x, float z, float y = 1e9f) {  // 0 .. 1 at a place on asphalt
    if (rink) return 1;
    const vec3 f = frozen();
    const float n = glaze(x, z);
    if (!gTown.on || f.x + f.y + f.z < .02f || n < .55f || sheltered(x, z, y)) return 0;
    const float u = x / 2 - .5f, v = z / 2 - .5f, a = floorf(u), b = floorf(v);
    vec3 w;
    for (int i = 0; i < 4; i++)
      if (const Level &q = level((a + (i & 1)) * 2 + 1, (b + (i >> 1)) * 2 + 1); y > q.deck) w += kept(q.top) * ((i & 1 ? u - a : 1 - (u - a)) * (i >> 1 ? v - b : 1 - (v - b)));
    const float from = lerp(1.9f, .55f, sat(dot(w, f)));
    return smooth(from, from + .25f, n);
  }
  static float slip(float kg) {  // the grip on it, of what a dry road gives, on winter tyres: least where it is about to melt
    float g = lerp(.10f, .19f, smooth(-.5f, -10, gEnv.temp));
    if (kg > 25000) g = lerp(g, 1, .5f);
    return sim.on ? g : lerp(1, g, .45f);
  }
  // What ice leaves of the grip of a road without snow.
  static float black(float x, float z, int surf, float kg, float y = 1e9f) {
    if (!icy() || surf != SF_ASPHALT) return 1;
    const float k = ice(x, z, y);
    return k > 0 ? lerp(1, slip(kg) / (1 - .26f * sat(gEnv.wet)), k) : 1;
  }
  // How a driver takes a road: nobody sees the ice, but all know where it forms first.
  static float care(const TownRoad &r) {
    const vec3 f = frozen();
    return 1 - std::max({r.bridge() ? .40f * f.x : 0.f, r.rank > 4 ? .28f * f.y : .25f * f.z, .10f * f.x});
  }
  // The squares around the camera for the shader, a few in every picture, the nearest first. Nothing to do where nothing freezes.
  static void chart(vec3 eye) {
    const vec3 f = gTown.on ? frozen() : vec3{};
    const bool ice = f.x + f.y + f.z > .02f;
    R.ice = {f.x, f.y, f.z, ice ? swept.any() ? 2.f : 1.f : swept.any() ? .25f : 0.f};
    static float was = 0;
    const float dt = clampf(gTime - was, 0, .1f);
    was = gTime;
    if (R.ice.w <= 0) return;
    enum { N = Renderer::ICE };
    static std::vector<int> order;
    static std::vector<int> has(N * N, 1 << 30);
    static int at[2] = {1 << 30, 0}, next = 0;
    if (order.empty()) {
      for (int i = 0; i < N * N; i++) order.push_back(i);
      const auto d = [](int i) { return len(vec2{i % N - N / 2 + .5f, i / N - N / 2 + .5f}); };
      std::sort(order.begin(), order.end(), [&](int a, int b) { return d(a) < d(b); });
    }
    const int a = (int)floorf(eye.x / 2), b = (int)floorf(eye.z / 2);
    if (R.iceAgain) std::fill(has.begin(), has.end(), 1 << 30), next = 0, R.iceAgain = false;
    if (a != at[0] || b != at[1]) at[0] = swept.mid[0] = a, at[1] = swept.mid[1] = b, next = 0;
    bool fresh = false;
    for (int todo = std::max(40, (int)(9600 * dt)); next < N * N && todo > 0; next++) {
      const int p = a + order[next] % N - N / 2, q = b + order[next] / N - N / 2, i = (q & (N - 1)) * N + (p & (N - 1)), tag = p * 65536 + q;
      if (has[i] == tag) continue;
      has[i] = tag, todo--, fresh = true;
      const float x = p * 2 + 1.f, z = q * 2 + 1.f;
      const Level q_ = survey({x, z});
      const vec3 w = sheltered(x, z, 1e9f) ? vec3{} : kept(q_.top);
      R.iceMap[i] = {w.x, w.y + swept.bits(p, q), w.z, q_.deck};
    }
    R.iceNew |= fresh;
  }

  // surf: what the map says lies there, dry: how that holds in summer, on: it was built there (Ground::id), kg: weight of the vehicle.
  // Friction on winter tyres: wet and salted .6, packed .33, loose .3, ice .13, against .95 dry.
  static Feel at(float x, float z, int surf, float dry, bool on, float kg, float y = 1e9f) {  // y: of the wheel or foot
    Feel f;
    const float now = sat(gEnv.wet);  // it is snowing, or has just stopped: the salt has not worked yet
    const bool soft = surf == SF_GRASS || surf == SF_DIRT;
    f.grip = dry;
    if (float a; const Underpass *c = gTown.on ? gTown.bore(x, z, &a) : nullptr)
      if (c->lidded(a) && y < gTown.land(x, z) - 1) return f;
    if (gTown.on && gTown.lidded(x, z)) {  // under a lid it is dry, on top of it as anywhere
      if (!on) return f;
      on = false;
    }
    if (surf == SF_ICE)
      f = {.14f, 0, GLAZED};
    else if (soft)
      f = {.32f, .045f + .015f * now, DEEP};
    else if (surf == SF_ASPHALT) {
      const int r = road(x, z, y), k = r & 15, was = swept.white ? swept.at(x, z) : 0;
      if (was & Swept::RIDGE)
        f = {.30f, .05f, DEEP};
      else if (was & Swept::BARE)  // the plough has been here: scraped, not salted yet
        f = {lerp(.58f, .42f, now), .004f, SALTED};
      else if (k == SALTED)
        f = {lerp(.66f, .44f, now), .012f * now, SALTED};
      else if (k == PACKED)
        f = {lerp(.35f, .31f, now), .010f + .015f * now, PACKED};
    } else if (surf == SF_CONCRETE && !on)
      f = {lerp(.45f, .36f, now), .010f + .02f * now, TRODDEN};
    if (kg > 25000) f.grip = lerp(f.grip, 1, .5f), f.drag *= .1f;  // tracks bite through to the ground
    else if (kg > 4000) f.drag *= .45f;
    if (!sim.on) f.grip = lerp(dry, f.grip, .45f), f.drag *= .5f;
    if (surf != SF_ICE) f.grip = lerp(dry * (1 - .26f * now), f.grip, share()), f.drag *= share();
    if (const float k = surf == SF_ASPHALT ? ice(x, z, y) : 0; k > 0) {
      f.grip = lerp(f.grip, slip(kg), k), f.drag *= 1 - k;
      if (k > .5f) f.kind = GLAZED;
    }
    return f;
  }

  // ---- what the plough has pushed over the kerb ----
  static float bank(float x, float z) {  // how high it lies here
    if (!gTown.on || !(x >= gTown.x0 && z >= gTown.z0 && x < gTown.x1 && z < gTown.z1)) return 0;
    struct Row {
      std::vector<Kit::Bank> b;
      std::vector<uint16_t> in[32 * 32];
    };
    static std::unordered_map<int, std::unique_ptr<Row>> rows;
    const int key = gTown.iz(z) * gTown.nx + gTown.ix(x);
    const TownTile &t = gTown.get(gTown.ix(x), gTown.iz(z));
    if (rows.size() > 24 && !rows.count(key)) rows.clear();
    auto &r = rows[key];
    if (!r) {
      r.reset(new Row);
      r->b = Kit::banksOf(t);
      const auto c = [](float v) { return std::max(0, std::min(31, (int)floorf(v / 8))); };
      for (size_t i = 0; i < r->b.size(); i++) {
        const Kit::Bank &e = r->b[i];
        for (int q = c(std::min(e.a.y, e.b.y) - 1.8f - t.z0); q <= c(std::max(e.a.y, e.b.y) + 1.8f - t.z0); q++)
          for (int p = c(std::min(e.a.x, e.b.x) - 1.8f - t.x0); p <= c(std::max(e.a.x, e.b.x) + 1.8f - t.x0); p++) r->in[q * 32 + p].push_back((uint16_t)i);
      }
    }
    float up = 0;
    const int a = std::min(31, (int)((x - t.x0) / 8)), b = std::min(31, (int)((z - t.z0) / 8));
    for (int i : r->in[b * 32 + a]) {
      const Kit::Bank &e = r->b[i];
      const vec2 d = e.b - e.a, w = vec2{x, z} - e.a;
      const float o = dot(w, e.n) - .03f, L = std::max(.01f, len(d)), s = dot(w, d) / L;
      if (o < 0 || o > 1.7f || s < 0 || s > L) continue;
      const float h = lerp(e.ha, e.hb, s / L), wide = std::max(.05f, lerp(e.wa, e.wb, s / L));
      up = std::max(up, h * std::min(1.f, std::min(o / (wide * .25f), (wide - o) / (wide * .5f))));
    }
    return up;
  }

  // ---- a footprint. right: which foot; scale: of the walker ----
  static bool foot(vec3 p, float yaw, bool right, float scale) {
    const Ground g = W.ground(p.x, p.z, p.y + .1f);
    if (waterY(p.x, p.z) > g.y) return false;
    const Feel f = at(p.x, p.z, g.surf, 1, g.id >= 0, 80, p.y);
    if (!f.white() || f.kind == GLAZED) return false;
    const vec3 d = yawDir(yaw), q = vec3{p.x, g.y + .012f, p.z} + vec3{-d.z, 0, d.x} * ((right ? .10f : -.10f) * scale);
    const float k = f.kind == DEEP ? 1.f : .6f;
    const auto press = [&](float from, float to, float w) {
      vec3 a = q + d * (from * scale), b = q + d * (to * scale);
      for (vec3 *e : {&a, &b}) e->y = W.ground(e->x, e->z, p.y + .1f).y + .012f;  // it lies along the slope
      fx.skid(a, b, w * scale, k, f.surf(), 2, 3);
    };
    press(-.16f, -.07f, .095f), press(-.04f, .17f, .13f);  // heel and sole
    return true;
  }

  // ---- those who are only moved along: traffic, other players. Two tracks behind the rear wheels, and what the wheels throw up ----
  static void trail(Vehicle &c) {
    if (len(c.p - hero.p) > 55 || flies(c.kind)) {
      c.marking = 0;
      return;
    }
    const VehSpec &s = c.s();
    if (const float v = len(c.v); ploughs(c.kind, c.col) && v > 1) {  // what the blade leaves behind it, and what rolls off its right end
      vec3 p = c.at({-1.2f, .1f, 0});  // under him, where one does not see it begin
      const float L = c.marking & 1 ? len(p - c.mark[0]) : 0;
      if (!(c.marking & 1) || L > 1.6f) {
        const Ground g = W.ground(p.x, p.z, p.y + .4f);
        p.y = g.y + .008f;
        if (L > 0 && L < 4 && g.surf == SF_ASPHALT) fx.skid(c.mark[0], p, 3.1f, .62f, SF_PACKED);
        c.mark[0] = p, c.marking |= 1;
      }
      if (fx.r.chance(.03f * v)) fx.tyre(c.at({5.0f, .15f, 1.6f}), c.v * .45f + c.right() * (.8f + .18f * v), .5f + .05f * v, SF_SNOW);
    }
    const bool two = s.cls != VC_CAR;
    for (int w = 2; w < (two ? 3 : 4); w++) {
      vec3 p = c.at({s.axR, .1f, two ? 0 : w & 1 ? s.track : -s.track});
      const float L = c.marking >> w & 1 ? len(p - c.mark[w]) : 0;
      if (c.marking >> w & 1 && L < 1.3f) continue;
      const Ground g = W.ground(p.x, p.z, p.y + .3f);
      const Feel f = at(p.x, p.z, g.surf, 1, g.id >= 0, s.mass, g.y);
      p.y = g.y + .012f;
      if (f.white() && f.kind != GLAZED) {
        if (L > 0 && L < 3.5f) {
          fx.skid(c.mark[w], p, std::max(.07f, s.wheelW * .92f), f.kind == DEEP ? 1.f : two ? .6f : .45f, f.surf());
          if (const float v = len(c.v); v > 5 && fx.r.chance(.10f + .02f * v)) fx.tyre(p, c.v * .3f, .5f * sat(v / 14), f.surf());
        }
        c.mark[w] = p, c.marking |= 1 << w;
      } else
        c.marking &= ~(1 << w);
    }
  }
};
