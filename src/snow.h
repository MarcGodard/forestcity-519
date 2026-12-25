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
  enum { STOPS = 16, DECK = 32 };  // STOPS: where everybody brakes before a crossing
  static int road(float x, float z) {
    if (!gTown.on) return SALTED;
    struct Cell {
      int a = 1 << 30, b = 0, k = 0;
    };
    static Cell memo[4096];
    const int a = (int)floorf(x / 2), b = (int)floorf(z / 2);
    Cell &c = memo[((uint32_t)a * 73856093u ^ (uint32_t)b * 19349663u) & 4095];
    if (c.a != a || c.b != b) c.a = a, c.b = b, c.k = survey({a * 2 + 1.f, b * 2 + 1.f});
    return c.k;
  }
  static int survey(vec2 p) {
    if (!(p.x >= gTown.x0 && p.y >= gTown.z0 && p.x < gTown.x1 && p.y < gTown.z1)) return PACKED;
    int rank = 99, more = 0;
    bool under = false;
    for (int id : gTown.roadsIn[(size_t)gTown.iz(p.y) * gTown.nx + gTown.ix(p.x)]) {
      const TownRoad &r = gTown.road[id];
      if (Kit::offRoad(r, p) > r.hw + 1.5f) continue;
      if (r.tunnel()) {
        under = true;
        continue;
      }
      if (r.bridge()) more |= DECK;
      for (int e = 0; e < 2; e++) {
        const Junction &j = gMap.node[e ? r.n1 : r.n0];
        const float d = len(vec2{j.p.x, j.p.z} - p);
        if ((j.signal || r.halt(e)) && d > j.rx && d < j.rx + 13) more |= STOPS;
      }
      rank = std::min(rank, r.rank);
    }
    return rank == 99 ? under ? BARE : PACKED : (rank > 4 ? PACKED : SALTED) | more;  // no road: a parking lot, a driveway
  }
  static bool glaze(float x, float z) { return sinf(x * .83f + sinf(z * .47f) * 2) + sinf(z * 1.07f + sinf(x * .39f) * 2) > .55f; }  // patches of some metres, a third of the ground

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
      const int r = road(x, z), k = r & 15;
      if (k == SALTED)
        f = {lerp(.66f, .44f, now), .012f * now, SALTED};
      else if (k == PACKED)
        f = {lerp(.35f, .31f, now), .010f + .015f * now, PACKED};
      if (r & DECK && k != BARE && glaze(x, z)) f = {lerp(.26f, .17f, now), 0, GLAZED};  // cold from below as well
      if (r & STOPS && (k == PACKED || now > .5f) && glaze(x, z)) f = {k == PACKED ? .18f : .24f, 0, GLAZED};  // polished by wheels
    } else if (surf == SF_CONCRETE && !on)
      f = {lerp(.45f, .36f, now), .010f + .02f * now, TRODDEN};
    if (kg > 25000) f.grip = lerp(f.grip, 1, .5f), f.drag *= .1f;  // tracks bite through to the ground
    else if (kg > 4000) f.drag *= .45f;
    if (!sim.on) f.grip = lerp(dry, f.grip, .45f), f.drag *= .5f;
    if (surf != SF_ICE) f.grip = lerp(dry * (1 - .26f * now), f.grip, share()), f.drag *= share();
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
      const float h = Kit::bankHigh(e.a + d * (s / L), e.top), wide = .5f + h * 1.8f;
      up = std::max(up, h * std::min(o / (wide * .35f), (wide - o) / (wide * .65f)));
    }
    return up;
  }

  // ---- a footprint. right: which foot; scale: of the walker ----
  static bool foot(vec3 p, float yaw, bool right, float scale) {
    const Ground g = W.ground(p.x, p.z, p.y + .1f);
    if (waterY(p.x, p.z) > g.y) return false;
    const Feel f = at(p.x, p.z, g.surf, 1, g.id >= 0, 80);
    if (!f.white() || f.kind == GLAZED) return false;
    const vec3 d = yawDir(yaw), q = vec3{p.x, g.y + .012f, p.z} + vec3{-d.z, 0, d.x} * ((right ? .10f : -.10f) * scale);
    const float k = f.kind == DEEP ? 1.f : .6f;
    const auto press = [&](float from, float to, float w) {
      vec3 a = q + d * (from * scale), b = q + d * (to * scale);
      for (vec3 *e : {&a, &b}) e->y = W.ground(e->x, e->z, p.y + .1f).y + .012f;  // it lies along the slope
      fx.skid(a, b, w * scale, k, f.surf());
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
        if (L > 0 && L < 4 && g.surf == SF_ASPHALT) fx.skid(c.mark[0], p, 2.75f, .62f, SF_PACKED);
        c.mark[0] = p, c.marking |= 1;
      }
      if (fx.r.chance(.03f * v)) fx.tyre(c.at({4.1f, .15f, 1.45f}), c.v * .45f + c.right() * (.8f + .18f * v), .5f + .05f * v, SF_SNOW);
    }
    const bool two = s.cls != VC_CAR;
    for (int w = 2; w < (two ? 3 : 4); w++) {
      vec3 p = c.at({s.axR, .1f, two ? 0 : w & 1 ? s.track : -s.track});
      const float L = c.marking >> w & 1 ? len(p - c.mark[w]) : 0;
      if (c.marking >> w & 1 && L < 1.3f) continue;
      const Ground g = W.ground(p.x, p.z, p.y + .3f);
      const Feel f = at(p.x, p.z, g.surf, 1, g.id >= 0, s.mass);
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
