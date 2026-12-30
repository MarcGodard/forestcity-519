// ---- wires that came down ------------------------------------------------------
// A pole that is knocked over lets go of its wires. They hang on from the next pole or from the house, fall across the street and lie there; the bare ones at the top
// spark while the breaker of the line tries again, three times as a real one does, and are dead after that.
// The standing ones are part of World::Tile::wood[16], out of which each that falls is wiped. How one falls depends on its beginning alone, so that a replay,
// which goes back in time, shows it whole and then falling the same way.
struct Wires {
  static constexpr float STEP = 1 / 60.f, REST = 11, NEVER = 1e9f;  // REST: seconds until it is still
  static constexpr int MOST = 220;
  struct Rope {
    Kit::Cable l;
    Tile *t;
    int at, made;            // which line of the tile, and of which making of that tile
    float loose[2] = {NEVER, NEVER};  // since when each end has been off its pole
    float now = 0, until = 0, seg = 0;
    int n = 0;               // steps
    std::vector<vec3> p, o;  // now, and a step before
    std::vector<float> g;    // the ground below
    std::vector<GVtx> was;   // its corners in the mesh of the tile
    std::vector<std::pair<int, vec3>> on;  // cars it lies on
    bool lies = false, dead = false;  // dead: there were too many, it is no longer drawn, but its place in the tile stays empty
    float start() const { return std::min(loose[0], loose[1]); }
    uint32_t dice(int k) const {
      uint32_t h = (uint32_t)at * 2654435761u ^ (uint32_t)k * 40503u ^ (uint32_t)(int)(l.from.x * 10) * 7919u;
      return h ^= h >> 15, h *= 2246822519u, h ^ h >> 13;
    }
    float die(int k) const { return (dice(k) & 0xffff) / 65535.f; }
  };
  std::vector<Rope> all;
  int seen = -1;
  GpuMesh still, moving;
  bool stir = true;  // still has to be made again

  // When the breaker has closed: from the fall on.
  static bool live(float age) { return (age >= 0 && age < .5f) || (age > 1.3f && age < 2.7f) || (age > 4.4f && age < 5.4f) || (age > 8.4f && age < 9.2f); }

  // ---- which ones are down ----
  static float gone(vec2 p) {
    for (int i : W.polesDown)
      if (const Prop &q = W.props[i]; fabsf(q.p.x - p.x) < .3f && fabsf(q.p.z - p.y) < .3f) return q.brokenAt;
    return NEVER;
  }
  static void write(const Rope &r, const std::vector<GVtx> &v) {
    if (!r.t->wood[16].m.vb || v.empty()) return;
    glBindBuffer(GL_ARRAY_BUFFER, r.t->wood[16].m.vb);
    glBufferSubData(GL_ARRAY_BUFFER, r.l.v0 * sizeof(GVtx), v.size() * sizeof(GVtx), v.data());
  }
  void sync() {
    if (seen == W.linesVer) return;
    seen = W.linesVer;
    const size_t had = all.size();
    all.erase(std::remove_if(all.begin(), all.end(), [](const Rope &r) { return r.t->state != Tile::LIVE || r.t->made != r.made; }), all.end());
    stir |= all.size() != had;
    if (all.empty() && W.polesDown.empty()) return;
    for (auto &t : W.tile) {
      if (t->state != Tile::LIVE || t->cable.empty()) continue;
      const bool some = std::any_of(all.begin(), all.end(), [&](const Rope &q) { return q.t == t.get(); });
      for (int i = 0; i < (int)t->cable.size(); i++) {
        const Kit::Cable &l = t->cable[i];
        const float a = gone(l.a), b = l.house || l.grounded ? NEVER : gone(l.b);
        if (a == NEVER && b == NEVER && !some) continue;
        const auto r = std::find_if(all.begin(), all.end(), [&](const Rope &q) { return q.t == t.get() && q.at == i; });
        if (a == NEVER && b == NEVER) {
          if (r != all.end()) write(*r, r->was), all.erase(r), stir = true;
        } else if (r == all.end()) {
          Rope q;
          q.l = l, q.t = t.get(), q.at = i, q.made = t->made, q.loose[0] = a, q.loose[1] = b;
          if (t->wood[16].m.vb && l.nv) {
            q.was.resize(l.nv);
            glBindBuffer(GL_ARRAY_BUFFER, t->wood[16].m.vb);
            glGetBufferSubData(GL_ARRAY_BUFFER, l.v0 * sizeof(GVtx), l.nv * sizeof(GVtx), q.was.data());
            write(q, std::vector<GVtx>(l.nv, GVtx{}));  // all its corners in one point: nothing of it is drawn
          }
          hang(q);
          if (gTime > q.until) lay(q);
          all.push_back(std::move(q));
        } else if (r->loose[0] != a || r->loose[1] != b)
          r->loose[0] = a, r->loose[1] = b, r->until = std::max(a < NEVER ? a : 0, b < NEVER ? b : 0) + REST, r->lies = false, stir = true;
      }
    }
    int many = 0;
    for (const Rope &r : all) many += !r.dead;
    for (Rope &r : all)  // the oldest first
      if (many > MOST && !r.dead) r.dead = true, r.p.clear(), r.o.clear(), r.g.clear(), r.on.clear(), many--, stir = true;
  }

  // ---- how one falls ----
  static void hang(Rope &r) {
    const Kit::Cable &l = r.l;
    const float L = len(l.to - l.from);
    const int n = l.can ? 0 : std::max(4, std::min(40, (int)(L / 1.1f)));
    r.p.clear(), r.on.clear();
    for (int i = 0; i <= n; i++) {
      const float f = n ? (float)i / n : 0;
      r.p.push_back(lerp(l.from, l.to, f) - vec3{0, l.sag * 4 * f * (1 - f), 0});
    }
    r.seg = n ? L / n * 1.004f : 0;
    r.o = r.p, r.g.assign(n + 1, -1e9f);
    r.n = 0, r.now = r.start(), r.lies = false;
    r.until = std::max(r.loose[0] < NEVER ? r.loose[0] : 0, r.loose[1] < NEVER ? r.loose[1] : 0) + REST;
  }
  // As it lies when it came down long ago, without all the steps to there: from the end that still hangs straight down, and on along the ground.
  static void lay(Rope &r) {
    const int n = (int)r.p.size() - 1;
    const bool pin[2] = {r.loose[0] == NEVER, n ? r.loose[1] == NEVER : false};
    const vec3 to = r.p[n] - r.p[0], d = norm(flat(to));
    for (int i = 0; i <= n; i++) {
      const bool back = pin[1];
      const vec3 top = back ? r.l.to : r.l.from;
      const float s = r.seg * (back ? n - i : i);
      if (pin[0] || back) {
        const float h = top.y - terrainY(top.x, top.z, top.y);
        r.p[i] = top + (s < h ? vec3{0, -s, 0} : d * ((back ? -1.f : 1.f) * (s - h)));
      }
      r.g[i] = terrainY(r.p[i].x, r.p[i].z, r.p[i].y + .5f) + r.l.r + .012f;
      if ((!pin[0] && !back) || s >= top.y - r.g[i]) r.p[i].y = r.g[i];
    }
    r.o = r.p, r.now = r.until, r.lies = true;
  }
  static void step(Rope &r) {
    const int n = (int)r.p.size() - 1;
    const float was = r.now, G = 9.8f * STEP * STEP;
    r.now += STEP, r.n++;
    bool pin[2] = {r.now < r.loose[0], r.now < r.loose[1]};
    if (!n) pin[1] = pin[0];
    for (int e = 0; e < 2 && n; e++)
      if (was <= r.loose[e] && r.now > r.loose[e] && !pin[e]) {  // the pull that was in it throws the end back
        const vec3 d = norm(flat(r.p[e ? 0 : n] - r.p[e ? n : 0])), s{-d.z, 0, d.x};
        const vec3 v = d * (1.5f + 3 * r.die(e)) + s * (3 * (r.die(e + 2) - .5f)) + vec3{0, 1.2f * r.die(e + 4), 0};
        for (int i = 0; i <= n / 2; i++) r.o[e ? n - i : i] -= v * (STEP * (1 - 2.f * i / n));
      }
    for (int e = 0; e < 2 && n; e++)
      if (r.l.hot && !pin[e] && live(r.now - r.loose[e]) && r.n % 5 == 0) {  // it dances while it burns
        const int k = e ? n : 0;
        if (r.p[k].y < r.g[k] + .1f) r.o[k] -= vec3{r.die(r.n) - .5f, .9f * r.die(r.n + 1), r.die(r.n + 2) - .5f} * (2.6f * STEP);
      }
    for (int i = 0; i <= n; i++) {
      if ((!i && pin[0]) || (i == n && pin[1])) continue;
      const vec3 v = (r.p[i] - r.o[i]) * .988f;
      r.o[i] = r.p[i], r.p[i] += v - vec3{0, G, 0};
    }
    for (int k = 0; k < 10 && n; k++)
      for (int j = 0; j < n; j++) {
        const int i = k & 1 ? n - 1 - j : j;
        const vec3 e = r.p[i + 1] - r.p[i];
        const float d = len(e), x = (d - r.seg) / std::max(d, 1e-4f);
        if (x < 0) continue;  // it bends, it does not push
        const float a = !i && pin[0] ? 0 : i + 1 == n && pin[1] ? 1 : .5f;
        r.p[i] += e * (x * a), r.p[i + 1] -= e * (x * (1 - a));
      }
    for (int e = 0; e < 2 && n; e++)
      if (pin[e])
        for (int i = 1; i <= n; i++) {  // never longer than it is, however few the rounds above
          const vec3 at = r.p[e ? n : 0], d = r.p[e ? n - i : i] - at;
          if (const float L = len(d), m = r.seg * i; L > m) r.p[e ? n - i : i] = at + d * (m / L);
        }
    for (int i = 0; i <= n; i++) {
      if (r.n % 6 == i % 6 || r.g[i] < -1e8f) r.g[i] = terrainY(r.p[i].x, r.p[i].z, r.p[i].y + .5f) + r.l.r + .012f;
      if (r.p[i].y > r.g[i] || (!i && pin[0]) || (i == n && pin[1])) continue;
      r.p[i].y = r.g[i];
      r.o[i] = {lerp(r.o[i].x, r.p[i].x, .45f), lerp(r.o[i].y, r.p[i].y, .8f), lerp(r.o[i].z, r.p[i].z, .45f)};
    }
  }
  // Over the roofs of the cars that stand under it, instead of through them.
  static void cover(Rope &r) {
    if (r.l.can) return;
    vec3 lo = r.p[0], hi = lo;
    for (vec3 q : r.p) lo = {std::min(lo.x, q.x), std::min(lo.y, q.y), std::min(lo.z, q.z)}, hi = {std::max(hi.x, q.x), hi.y, std::max(hi.z, q.z)};
    r.on.clear();
    for (const Vehicle &c : cars.v) {
      if (!c.on || c.p.x < lo.x - 9 || c.p.z < lo.z - 9 || c.p.x > hi.x + 9 || c.p.z > hi.z + 9 || c.p.y + 5 < lo.y) continue;
      const VehSpec &s = c.s();
      const Hull &h = gHull[c.kind];
      bool any = false;
      for (size_t i = 0; i < r.p.size(); i++) {
        vec3 l = qrot(qconj(c.q), r.p[i] - c.p);
        if (fabsf(l.x) > s.half.x || fabsf(l.z) > s.half.z || l.y < s.cy) continue;
        const float u = clampf((l.x / s.half.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f);
        const float top = s.cy + s.half.y * (2 * lerp(h.top[(int)u], h.top[(int)u + 1], u - (int)u) - 1) + r.l.r + .01f;
        if (l.y > top) continue;
        l.y = top, r.p[i] = c.at(l), r.o[i] = lerp(r.o[i], r.p[i], .5f), any = true;
      }
      if (any) r.on.push_back({c.id, c.p});
    }
  }
  static void run(Rope &r, float t) {  // to the moment t
    if (r.dead) return;
    if (t < r.now - .1f) hang(r);
    if (!r.lies && t >= r.until && r.now + STEP > r.until) r.lies = true;
    if (r.lies || t < r.start()) return;
    const float end = std::min(t, r.until);
    const bool here = !fx.past && end - r.now < .5f;  // else it is told of cars that stand elsewhere by now
    const float first = r.start(), second = std::max(r.loose[0], r.loose[1]);
    while (r.now + STEP <= end) {
      if (second < NEVER && r.now + STEP > first + REST && r.now + STEP < second) r.now = second - STEP * .5f, r.o = r.p;  // it lay still until its other pole fell
      step(r);
      if (here) cover(r);
    }
  }
  void advance() {
    sync();
    for (Rope &r : all) {
      const bool lay = r.lies;
      if (lay && !fx.past)
        for (auto &q : r.on)
          if (const Vehicle &c = cars.v[q.first]; !c.on || len(c.p - q.second) > .3f) {  // it drives away from under it
            r.lies = false, r.now = gTime, r.until = gTime + 4, r.o = r.p;
            break;
          }
      run(r, gTime);
      stir |= lay != r.lies;
    }
  }

  // ---- fire and noise, once a tick ----
  void spark(float dt) {
    if (fx.past) return;
    for (Rope &r : all)
      for (int e = 0; e < 2; e++) {
        const float age = gTime - r.loose[e];
        if (r.loose[e] == NEVER || age > REST || r.p.empty()) continue;
        const bool first = live(age) && !live(age - dt);
        if (r.l.can) {
          if (first && age < .4f) fx.arc(r.p[0], 2.2f), fx.smoke(r.p[0], {0, 1.5f, 0}, 1.6f, .8f, 3), noiseAt(SX_ARC, r.p[0], .96f, .7f);
          break;
        }
        if (!r.l.hot || !live(age)) continue;
        const vec3 p = e ? r.p.back() : r.p[0];
        const bool low = p.y < (e ? r.g.back() : r.g[0]) + .35f;
        if (first) fx.arc(p, 1.4f);
        if (first && r.l.lead) noiseAt(SX_ARC, p, .8f, .92f + .16f * r.die(r.n));
        for (int k = fx.rate(low ? 11 : 12, low ? 9 : 4, dt); k > 0; k--) fx.arc(p, low ? .8f : .5f);
      }
  }

  // ---- the picture ----
  static void put(MB &m, const Rope &r) {
    if (r.l.can) {  // the transformer: over on its side as it comes down
      const float a = sat((r.now - r.loose[0]) / 1.2f) * 1.52f, y = r.now > r.loose[0] ? .24f * sinf(a) : 0;
      const float w = r.die(1) * TAU;
      const vec3 up{sinf(a) * cosf(w), cosf(a), sinf(a) * sinf(w)}, c = r.p[0] + vec3{0, y, 0};
      m.st = S(0x8e9492, M_PLAIN, .5f);
      m.cyl(c, c + up * .92f, .24f, .24f, 10), m.cyl(c + up * .92f, c + up, .25f, .12f, 10);
      return;
    }
    m.st = S(0x1c1e20, M_PLAIN, r.l.r * 10, 0, 1);  // as in Kit::townWires
    for (size_t i = 0; i + 1 < r.p.size(); i++) m.cyl(r.p[i], r.p[i + 1], r.l.r, r.l.r, 3, false);
  }
  void draw() {
    advance();
    if (all.empty() && !still.n) return;
    Mesh a, b;
    MB ma(&a), mb(&b);
    for (const Rope &r : all)
      if (r.dead) continue;
      else if (!r.lies) put(mb, r);
      else if (stir) put(ma, r);
    if (stir) still.free(), still = GpuMesh();
    if (stir && !a.i.empty()) still.upload(a);
    stir = false;
    if (still.n) R.inst(&still, mat4());
    if (!b.i.empty()) moving.upload(b, true), R.inst(&moving, mat4());
  }
};
static Wires wires;
