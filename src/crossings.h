// ---- where streets meet rails: how level, and how rough -------------------------
// The pack lifts tracks up to a metre over a few streets that dip under them in life; its streets do not dip, and what was left was a wall of earth across the road, one for
// every track. Those lie flat now. And each crossing has its own state, always the same one: newly laid, worn, or as bad as Richmond Street.
struct Crossings {
  struct Strip {
    vec3 p, d;  // the middle of a track where the road crosses it, and its direction
    float half, rough;
  };
  std::vector<Strip> strip;
  std::vector<std::vector<int>> in;  // by tile
  static float hash(int k) { return Rng((uint32_t)k).f(); }
  static void flatten() {
    auto &rail = gTown.rail;
    struct Run {
      int t, a, b;
      bool keep;
    };
    std::vector<Run> run;
    for (size_t i = 0; i < rail.size(); i++) {
      const auto &p = rail[i].p;
      for (int a = 0, n = (int)p.size(); a < n; a++) {
        if (p[a].y < .02f) continue;
        int b = a;
        float top = 0;
        for (; b < n && p[b].y >= .02f; b++) top = std::max(top, p[b].y);
        run.push_back({(int)i, a, b, rail[i].bridge || top > 1.4f});
        a = b;
      }
    }
    for (bool more = true; more;) {  // what leads on to a bridge stays
      more = false;
      for (auto &r : run)
        for (auto &o : run) {
          if (r.keep || !o.keep) continue;
          const auto &p = rail[r.t].p, &q = rail[o.t].p;
          for (vec3 u : {p[r.a], p[r.b - 1]})
            for (vec3 v : {q[o.a], q[o.b - 1]}) r.keep |= len(flat(u - v)) < 1.5f;
          more |= r.keep;
        }
    }
    for (auto &r : run)
      if (!r.keep)
        for (int k = r.a; k < r.b; k++) rail[r.t].p[k].y = 0;
  }
  void build() {
    if (!gTown.on) return;
    flatten();
    in.assign((size_t)gTown.nx * gTown.nz, {});
    for (auto &t : gTown.rail) {
      if (t.bridge) continue;
      for (size_t i = 1; i < t.p.size(); i++) {
        const vec3 a = t.p[i - 1], e = t.p[i] - a;
        if (a.y > .3f || a.y < -.3f || a.x < gTown.x0 || a.z < gTown.z0 || a.x >= gTown.x1 || a.z >= gTown.z1) continue;
        for (int id : gTown.roadsIn[(size_t)gTown.iz(a.z) * gTown.nx + gTown.ix(a.x)]) {
          const TownRoad &r = gTown.road[id];
          for (size_t k = 1; k < r.p.size(); k++) {
            const vec3 b = r.p[k - 1], f = r.p[k] - b;
            const float q = e.x * f.z - e.z * f.x;
            if (fabsf(q) < 1e-4f || b.y > .3f) continue;
            const float s = ((b.x - a.x) * f.z - (b.z - a.z) * f.x) / q, u = ((b.x - a.x) * e.z - (b.z - a.z) * e.x) / q;
            if (s < 0 || s > 1 || u < 0 || u > 1) continue;
            Strip o;
            o.p = flat(a + e * s), o.d = norm(flat(e));
            if (gTown.lidded(o.p.x, o.p.z)) continue;  // up() does not ask how high the wheel is
            const float sine = fabsf(q) / std::max(.01f, len(flat(e)) * len(flat(f)));
            o.half = (r.hw + 1) / std::max(.35f, sine);
            const float h = hash(r.name * 31 + (int)floorf(o.p.x / 200) * 7 + (int)floorf(o.p.z / 200));
            o.rough = !strncmp(gTown.text(r.name), "RICHMOND", 8) || h > .68f ? 1.f : h > .3f ? .5f : .12f;
            const int at = (int)strip.size();
            strip.push_back(o);
            for (int x = gTown.ix(o.p.x - 12); x <= gTown.ix(o.p.x + 12); x++)
              for (int z = gTown.iz(o.p.z - 12); z <= gTown.iz(o.p.z + 12); z++) in[(size_t)z * gTown.nx + x].push_back(at);
          }
        }
      }
    }
  }
  const std::vector<int> *near(float x, float z) const {
    if (in.empty() || !(x >= gTown.x0 && z >= gTown.z0 && x < gTown.x1 && z < gTown.z1)) return nullptr;
    const auto &v = in[(size_t)gTown.iz(z) * gTown.nx + gTown.ix(x)];
    return v.empty() ? nullptr : &v;
  }
  // How much higher than the road, in metres: rails and the outer planks stand up by up to 3 cm, rounded, and not the same under both wheels.
  float up(float x, float z) const {
    const auto *v = near(x, z);
    if (!v) return 0;
    float h = 0;
    auto bell = [](float q) { return fabsf(q) < 1 ? (1 - q * q) * (1 - q * q) : 0; };
    for (int i : *v) {
      const Strip &s = strip[i];
      const float a = (x - s.p.x) * s.d.x + (z - s.p.z) * s.d.z, w = fabsf((x - s.p.x) * -s.d.z + (z - s.p.z) * s.d.x);
      if (fabsf(a) > s.half || w > 1.8f) continue;
      h = std::max(h, s.rough * (.022f * bell((w - .72f) / .14f) + .028f * bell((w - 1.55f) / .24f)) * (.75f + .25f * sinf(a * 1.9f + i)));
    }
    return h;
  }
  // How far from the middle p of a crossing the gate stands for those who come from the side s (1: from where f points), so that a train passes it and the first car clear, on tracks that
  // run askew as well. half: of the tracks along the road; hw: of the road.
  float gate(vec3 p, vec3 f, float half, float hw, float s) const {
    float o = half + 4.6f;
    const auto *v = near(p.x, p.z);
    if (!v) return o;
    const vec3 n{-f.z, 0, f.x};
    for (int i : *v) {
      const Strip &t = strip[i];
      const vec3 q = flat(t.p - p);
      const float u = dot(q, f), w = dot(q, n), du = dot(t.d, f), dw = dot(t.d, n);
      if (fabsf(u) > half + 8 || fabsf(w) > hw + 4 || fabsf(dw) < .3f) continue;
      for (float at : {-s * (hw + .9f), 0.f}) o = std::max(o, s * (u + (at - w) * du / dw) + 2.8f / fabsf(dw));
    }
    return std::min(o, half + 17);
  }
  // And how far to the right of the middle: behind the kerb, which may lie further out than the pack says. 0: nowhere, another road runs there.
  static float post(vec3 p, vec3 f, float hw, float s, float off) {
    for (float o = hw + .9f; o < hw + 7; o += .5f) {
      const vec3 q = p + f * (s * off) + vec3{-f.z, 0, f.x} * (-s * o);
      if (!Town::low(gTown.at(q.x, q.z))) return o;
    }
    return 0;
  }
  // Is somebody at p who goes along dir about to step on the rails?
  bool brink(vec3 p, vec3 dir) const {
    const auto *v = near(p.x, p.z);
    if (v)
      for (int i : *v) {
        const Strip &t = strip[i];
        const vec3 n{-t.d.z, 0, t.d.x}, q = flat(p - t.p);
        if (const float w = dot(q, n); fabsf(dot(q, t.d)) < t.half + 8 && fabsf(w) > 2.4f && fabsf(w) < 5 && w * dot(dir, n) < 0) return true;
      }
    return false;
  }
  // Did something that went from a to b pass over a track in between? The state of it, or 0. rails: over either rail of it.
  float passed(vec3 a, vec3 b, bool rails = false) const {
    const auto *v = near(b.x, b.z);
    if (!v) return 0;
    for (int i : *v) {
      const Strip &s = strip[i];
      const vec3 n{-s.d.z, 0, s.d.x};
      if (fabsf(dot(flat(b) - s.p, s.d)) > s.half) continue;
      const float p = dot(flat(a) - s.p, n), q = dot(flat(b) - s.p, n);
      if (fabsf(p - q) > 2) continue;
      for (float o : {-.72f, 0.f, .72f})
        if ((o != 0) == rails && (p < o) != (q < o)) return s.rough;
    }
    return 0;
  }
};
static Crossings gCross;
// The ties of open track, .6 m apart as kit_rail.inc draws them, for whoever drives along it or over it where no road crosses.
struct Ties {
  static constexpr float STEP = .6f;
  struct Bit {
    vec3 a, d;  // y: above the land, as in the pack
    float len, from, rise;
  };
  std::vector<Bit> bit;
  std::vector<std::vector<int>> in;  // by tile
  void build() {
    if (!gTown.on) return;
    in.assign((size_t)gTown.nx * gTown.nz, {});
    for (auto &t : gTown.rail) {
      float from = 0;
      for (size_t i = 1; i < t.p.size(); i++) {
        const vec3 a = t.p[i - 1], e = t.p[i] - a;
        const float l = len(flat(e));
        if (l < .01f) continue;
        const int at = (int)bit.size();
        bit.push_back({a, flat(e) / l, l, from, e.y / l});
        from += l;
        std::set<int> to;
        for (vec3 q : {a, t.p[i]})
          for (float u : {-2.f, 2.f})
            for (float w : {-2.f, 2.f})
              if (q.x + u >= gTown.x0 && q.z + w >= gTown.z0 && q.x + u < gTown.x1 && q.z + w < gTown.z1) to.insert(gTown.iz(q.z + w) * gTown.nx + gTown.ix(q.x + u));
        for (int k : to) in[k].push_back(at);
      }
    }
  }
  // Is there open track under p, no further than 1.5 m above it? along: metres on it, off: to its side.
  bool at(vec3 p, float &along, float &off) const {
    if (in.empty() || !(p.x >= gTown.x0 && p.z >= gTown.z0 && p.x < gTown.x1 && p.z < gTown.z1)) return false;
    for (int i : in[(size_t)gTown.iz(p.z) * gTown.nx + gTown.ix(p.x)]) {
      const Bit &b = bit[i];
      const vec3 q = flat(p - b.a);
      const float s = dot(q, b.d), w = q.z * b.d.x - q.x * b.d.z;
      if (s < 0 || s > b.len || fabsf(w) > 1.5f) continue;
      const vec3 on{p.x, b.a.y + b.rise * s, p.z};
      if (fabsf(gTown.onLand(on).y - p.y) > 1.5f || (on.y < .3f && Town::low(gTown.at(p.x, p.z)))) continue;  // on a street it lies flush, see up() above
      along = b.from + s, off = w;
      return true;
    }
    return false;
  }
  float up(vec3 p) const {
    float s, w;
    if (!at(p, s, w)) return 0;
    const auto bell = [](float q) { return fabsf(q) < 1 ? (1 - q * q) * (1 - q * q) : 0; };
    return std::max(.035f * bell((fmodf(s, STEP) - STEP / 2) / .17f), .055f * bell((fabsf(w) - .72f) / .12f));
  }
};
static Ties gTies;
