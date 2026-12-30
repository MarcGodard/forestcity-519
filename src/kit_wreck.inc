  // ---- broken buildings (wreck.h) ----
  static std::vector<vec2> holeRim(const Hole &o) {  // convex, against the clock seen from the street, flat where it meets the floor
    std::vector<vec2> p;
    for (int k = 0; k < 14; k++) {
      const float a = (k + .5f) * TAU / 14, c = cosf(a), s = sinf(a), q = powf(powf(fabsf(c), 3.f) + powf(fabsf(s), 3.f), -1 / 3.f);
      const vec2 v{o.x + c * q * o.w * .5f, std::max(o.y, o.y + o.h * .42f + s * q * o.h * .58f)};
      if (p.empty() || len(v - p.back()) > .02f) p.push_back(v);
    }
    return p;
  }
  // Takes the inside of rim out of the triangles from i0 on that lie in the wall at a: r along it, n out. col: of what was there.
  static void holeCut(Mesh &m, size_t i0, vec3 a, vec3 r, vec3 n, const std::vector<vec2> &rim, vec3 *col) {
    const std::vector<uint32_t> in(m.i.begin() + i0, m.i.end());
    m.i.resize(i0);
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
    for (vec2 q : rim) lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)}, hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
    float big = 0;
    const auto uv = [&](vec3 p) { return vec2{dot(p - a, r), p.y - a.y}; };
    for (size_t t = 0; t + 2 < in.size(); t += 3) {
      std::vector<Vtx> p{m.v[in[t]], m.v[in[t + 1]], m.v[in[t + 2]]};
      vec2 l{1e9f, 1e9f}, h{-1e9f, -1e9f};
      bool flat_ = true;
      for (auto &q : p) {
        const vec2 v = uv(q.p);
        const float d = dot(q.p - a, n);
        flat_ &= d > -.45f && d < .8f;
        l = {std::min(l.x, v.x), std::min(l.y, v.y)}, h = {std::max(h.x, v.x), std::max(h.y, v.y)};
      }
      if (!flat_ || l.x >= hi.x || l.y >= hi.y || h.x <= lo.x || h.y <= lo.y) {
        m.i.insert(m.i.end(), {in[t], in[t + 1], in[t + 2]});
        continue;
      }
      if (const float A = len(cross(p[1].p - p[0].p, p[2].p - p[0].p)); col && A > big && p[0].m[0] != M_WINDOW && p[0].m[0] != M_SHOPWIN) big = A, *col = vec3{p[0].c[0] / 255.f, p[0].c[1] / 255.f, p[0].c[2] / 255.f};
      for (size_t e = 0; e < rim.size() && p.size() > 2; e++) {
        const vec2 b = rim[e], d = rim[(e + 1) % rim.size()] - b;
        const auto side = [&](const Vtx &q) { return cross2(d, uv(q.p) - b); };  // above 0 inside
        std::vector<Vtx> out, rest;
        for (size_t k = 0; k < p.size(); k++) {
          const Vtx &u = p[k], &w = p[(k + 1) % p.size()];
          const float s = side(u), q = side(w);
          (s >= 0 ? rest : out).push_back(u);
          if ((s >= 0) != (q >= 0)) {
            const float f = s / (s - q);
            Vtx c = u;
            c.p = lerp(u.p, w.p, f), c.n = lerp(u.n, w.n, f), c.uv = u.uv + (w.uv - u.uv) * f;
            out.push_back(c), rest.push_back(c);
          }
        }
        if (out.size() > 2) {
          const uint32_t v0 = (uint32_t)m.v.size();
          m.v.insert(m.v.end(), out.begin(), out.end());
          for (uint32_t k = 1; k + 1 < out.size(); k++) m.i.insert(m.i.end(), {v0, v0 + k, v0 + k + 1});
        }
        p = rest;
      }
    }
  }
  void townHole(const TownHouse &h, const Hole &o, const Mark &from, bool fine) {
    const size_t n = h.p.size();
    if (o.wall >= (int)n) return;
    const vec2 a = h.p[(o.wall + 1) % n], b = h.p[o.wall];
    const float L = len(b - a);
    const vec3 A{a.x, CURB, a.y}, r{(b.x - a.x) / L, 0, (b.y - a.y) / L}, out = cross(r, vec3{0, 1, 0});
    const std::vector<vec2> rim = holeRim(o);
    vec3 col{.55f, .5f, .45f};
    holeCut(mesh, from.i, A, r, out, rim, &col);
    holeCut(glass, from.gi, A, r, out, rim, nullptr);
    for (auto &q : wards()) {  // a hall behind it: one looks into that
      float x;
      if (fine && h.y0 <= 0 && gTown.looks[h.look].has("open") && wardOn(h, q, o.wall, &x) && o.y < q.H && o.x > x - q.L && o.x < x + q.R) return;
    }
    if (fine && (homeOf(h) >= 0 || (isChurch(h) && churchPlan(h).open))) return;  // into its rooms
    float D = 3.4f;  // how deep one sees: not out through the wall across
    const vec2 c = a + (b - a) * (o.x / L), in{-out.x, -out.z};
    for (size_t i = 0; i < n; i++) {
      if ((int)i == o.wall) continue;
      const vec2 p = h.p[i], e = h.p[(i + 1) % n] - p;
      const float k = cross2(in, e);
      if (fabsf(k) < 1e-4f) continue;
      const float t = cross2(p - c, e) / k, u = cross2(p - c, in) / k;
      if (t > .1f && u >= 0 && u <= 1) D = std::min(D, t * .7f);
    }
    MB m = facade(A, r, out);
    Rng q(o.seed);
    const float x0 = std::max(.05f, o.x - o.w * .5f - .5f), x1 = std::min(L - .05f, o.x + o.w * .5f + .5f), y0 = o.y, y1 = std::min(o.y + o.h + .5f, h.top(o.wall) + .3f);
    static const unsigned paint[] = {0x5c574c, 0x524f46, 0x48504e, 0x5e5144};
    m.st = S(paint[q.i(4)], M_PLAIN, .95f);
    m.quad({x0, y0, -D}, {x1, y0, -D}, {x1, y1, -D}, {x0, y1, -D});
    m.quad({x0, y0, -.02f}, {x0, y0, -D}, {x0, y1, -D}, {x0, y1, -.02f});
    m.quad({x1, y0, -D}, {x1, y0, -.02f}, {x1, y1, -.02f}, {x1, y1, -D});
    m.quad({x0, y1, -D}, {x1, y1, -D}, {x1, y1, -.02f}, {x0, y1, -.02f});
    m.st = S(0x3a2d20, M_PLAIN, .9f);
    m.quad({x0, y0 + .01f, .02f}, {x1, y0 + .01f, .02f}, {x1, y0 + .01f, -D}, {x0, y0 + .01f, -D});
    const Finish broken = S(col * .72f, M_ROCK, .95f);
    m.st = broken;
    for (size_t i = 0; i < rim.size(); i++) {  // the thickness of the wall, and teeth of brick standing into the opening
      const vec2 p = rim[i], e = rim[(i + 1) % rim.size()] - p;
      const float l = len(e);
      if (l < .02f) continue;
      m.quad({p.x, p.y, 0}, {p.x + e.x, p.y + e.y, 0}, {p.x + e.x, p.y + e.y, -.24f}, {p.x, p.y, -.24f});
      if (!fine || (p.y <= o.y + .01f && p.y + e.y <= o.y + .01f)) continue;
      const int k = std::max(1, (int)(l / .24f));
      const vec2 inw = vec2{-e.y, e.x} * (1 / l);
      for (int j = 0; j < k; j++) {
        const vec2 s = p + e * ((float)j / k), t = p + e * ((j + 1.f) / k), u = (s + t) * .5f + inw * q.r(.04f, .26f);
        m.st = S(col, M_BRICK, .9f, 0, .6f);
        const uint32_t v = m.vert({s.x, s.y, 0}, {0, 0, 1}, s);
        m.vert({t.x, t.y, 0}, {0, 0, 1}, t), m.vert({u.x, u.y, 0}, {0, 0, 1}, u);
        m.tri(v, v + 1, v + 2);
        m.st = broken;
      }
    }
    if (!fine) return;
    const int bits = (int)(o.w * 9);
    for (int i = 0; i < bits; i++) {  // what fell out, most of it at the foot of the wall
      const float s = q.r(.07f, .24f), x = o.x + (q.f() + q.f() - 1) * (o.w * .5f + .8f), z = i % 4 ? q.r(.1f, 1) * q.r(.2f, 2.4f) : -q.r(.2f, D * .8f);
      const vec3 w = A + r * x + out * z;
      const float y = z < 0 ? o.y : gTown.lift(w) - h.base;
      MB k = mb();
      k.X = mAt({w.x, CURB + y + s * .3f, w.z}, q.r(0, TAU)) * mQuat(qaxis({0, 0, 1}, q.r(-.5f, .5f)));
      k.st = S(col * q.r(.6f, 1.f), i % 5 ? M_BRICK : M_ROCK, .95f, 0, .6f);
      k.bbox({-s, -s * .5f, -s * .6f}, {s, s * .5f, s * .6f});
    }
  }
  // Where a house stood: a heap of what it was made of, low enough to drive over.
  void townRubble(const TownHouse &h, vec3 col, bool fine) {
    Rng q(h.seed * 31 + 7);
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
    for (vec2 p : h.p) lo = {std::min(lo.x, p.x), std::min(lo.y, p.y)}, hi = {std::max(hi.x, p.x), std::max(hi.y, p.y)};
    const auto gap = [&](float x, float z) {  // to the outline, below 0 inside
      float d = 1e9f;
      bool in = false;
      for (size_t i = 0, n = h.p.size(); i < n; i++) {
        const vec2 a = h.p[i], b = h.p[(i + 1) % n], e = b - a, w = vec2{x, z} - a;
        d = std::min(d, len(w - e * clampf(dot(w, e) / std::max(1e-6f, dot(e, e)), 0, 1)));
        if ((a.y > z) != (b.y > z) && x < a.x + e.x * (z - a.y) / e.y) in = !in;
      }
      return in ? -d : d;
    };
    const float G = fine ? .8f : 2.5f;
    const int nx = (int)ceilf((hi.x - lo.x + 4) / G), nz = (int)ceilf((hi.y - lo.y + 4) / G);
    std::vector<uint32_t> at((size_t)(nx + 1) * (nz + 1));
    std::vector<float> d(at.size());
    MB m = mb();
    const auto top = [&](float x, float z, float g) {  // it follows the ground: level with the floor it would end in a wall down hill
      const float bump = .5f + .25f * sinf(x * 1.9f + sinf(z * 1.3f) * 2) + .25f * sinf(z * 2.3f + sinf(x * 1.1f) * 2);
      return gTown.lift(x, z) - h.base + lerp(-.35f, .16f + .34f * bump, smooth(1.2f, -1.6f, g));
    };
    for (int j = 0; j <= nz; j++)
      for (int i = 0; i <= nx; i++) {
        const float x = lo.x - 2 + i * G, z = lo.y - 2 + j * G, g = d[(size_t)j * (nx + 1) + i] = gap(x, z);
        const float dx = top(x + .3f, z, gap(x + .3f, z)) - top(x - .3f, z, gap(x - .3f, z)), dz = top(x, z + .3f, gap(x, z + .3f)) - top(x, z - .3f, gap(x, z - .3f));
        m.st = S(lerp(col, vec3{.42f, .40f, .37f}, q.r(.1f, .8f)) * q.r(.6f, .95f), M_ROCK, .95f);
        at[(size_t)j * (nx + 1) + i] = m.vert({x, CURB + top(x, z, g), z}, norm(vec3{-dx, .6f, -dz}), {x, z});
      }
    for (int j = 0; j < nz; j++)
      for (int i = 0; i < nx; i++) {
        const size_t k = (size_t)j * (nx + 1) + i;
        if (std::min(std::min(d[k], d[k + 1]), std::min(d[k + nx + 1], d[k + nx + 2])) > 1.2f) continue;
        m.tri(at[k], at[k + nx + 1], at[k + nx + 2]);
        m.tri(at[k], at[k + nx + 2], at[k + 1]);
      }
    const int bits = std::min(fine ? 150 : 24, (int)((hi.x - lo.x) * (hi.y - lo.y) * .7f));
    for (int i = 0; i < bits; i++) {
      const float x = q.r(lo.x - 1, hi.x + 1), z = q.r(lo.y - 1, hi.y + 1), g = gap(x, z);
      if (g > .8f) continue;
      const int kind = q.i(8);
      MB k = mb();
      k.X = mAt({x, CURB + std::max(gTown.lift(x, z) - h.base, top(x, z, g)) + .05f, z}, q.r(0, TAU)) * mQuat(qaxis({0, 0, 1}, q.r(-.35f, .35f)));
      if (kind < 5) {
        const float s = q.r(.12f, .42f);
        k.st = S(col * q.r(.65f, 1.f), M_BRICK, .95f, 0, .6f);
        k.bbox({-s, -s * .4f, -s * .7f}, {s, s * .5f, s * .7f});
      } else if (kind < 7) {  // rafters and joists
        k.st = S(0x8a6a44, M_PLAIN, .9f);
        k.bbox({-q.r(.8f, 2), -.05f, -.05f}, {q.r(.8f, 2), .08f, .05f});
      } else {  // a piece of the roof
        const float s = q.r(.6f, 1.4f);
        k.st = S(0x46423e, M_ROOF, .95f);
        k.bbox({-s, 0, -s * .7f}, {s, .09f, s * .7f});
      }
    }
  }
  void townAshes(const TownHouse &h) {  // the roof over the pumps, down and burnt
    const TownBox b = townBox(h.p, 0);
    Rng q(h.seed + 3);
    for (int i = 0; i < 4; i++) {
      MB m = mb();
      const float x = ((i + .5f) / 2 - 1) * b.a;
      const vec2 c = b.c + b.u * x + vec2{-b.u.y, b.u.x} * q.r(-.6f, .6f);
      m.X = mAt({c.x, .10f, c.y}, atan2f(b.u.y, b.u.x) + q.r(-.12f, .12f)) * mQuat(qaxis({1, 0, 0}, q.r(-.03f, .03f)));
      m.st = S(vec3{.10f, .095f, .09f} * q.r(.6f, 1.5f), M_ROCK, .95f);
      m.bbox({-b.a * .24f, -.2f, -b.b * .9f}, {b.a * .24f, .09f, b.b * .9f});
    }
    MB m = mb();
    for (int i = 0; i < 26; i++) {
      const vec2 c = b.c + b.u * (q.r(-1.2f, 1.2f) * b.a) + vec2{-b.u.y, b.u.x} * (q.r(-1.3f, 1.3f) * b.b);
      const float s = q.r(.06f, .3f);
      m.X = mAt({c.x, .06f, c.y}, q.r(0, TAU));
      m.st = S(i % 3 ? 0x1c1a18 : 0x5a4a40, M_ROCK, .95f);
      m.bbox({-s, -.1f, -s * .5f}, {s, s * .4f, s * .5f});
    }
  }
  void townStands(const TownTile &t, int i, bool fine) {  // a building as it is now
    const TownHouse &h = t.house[i];
    const int id = Wrecks::id(t, i);
    const Wreck w = gWrecks.of(id);
    const Mark m = mark();
    const size_t beds = bed.size(), ways = homeWay.size();
    bool mainSlab = false;
    const Mall *mall = Mall::building(h, &mainSlab);
    if (mall) {
      if (!mainSlab) return;  // the anchor roofs are part of this building
      size_t floors = malls.size();
      for (auto level = mall; level; level = level->above) {
        if (fine) malls.push_back({level, id, {}});
        townMall(h, *level, fine);
      }
      if (fine && w.down) malls.resize(floors), props.resize(m.p);
      // townTile adds the height of the lot. Keep racks on their own slab.
      for (size_t j = m.p; j < props.size(); j++) props[j].p.y += mall->base - gTown.lift(props[j].p);
    } else {
      townBuilding(h, fine);
      if (w.down)
        while (props.size() > m.p && (props.back().kind == PR_ENTRY || props.back().kind == PR_SHEER || props.back().kind == PR_SHOPDOOR)) props.pop_back();
    }
    if (w.down) {
      bed.resize(beds), homeWay.erase(homeWay.begin() + ways, homeWay.end());  // nothing is planted along rubble, and no path leads to it
      vec3 col{.55f, .45f, .40f};
      float big = 0;
      for (size_t k = m.i; k + 2 < mesh.i.size(); k += 3) {  // what its walls were made of
        const Vtx &a = mesh.v[mesh.i[k]], &b = mesh.v[mesh.i[k + 1]], &c = mesh.v[mesh.i[k + 2]];
        const vec3 x = cross(b.p - a.p, c.p - a.p);
        if (const float A = len(x); A > big && fabsf(x.y) < .3f * A && a.m[0] != M_WINDOW && a.m[0] != M_SHOPWIN) big = A, col = {a.c[0] / 255.f, a.c[1] / 255.f, a.c[2] / 255.f};
      }
      mesh.v.resize(m.v), mesh.i.resize(m.i), glass.v.resize(m.g), glass.i.resize(m.gi), sol.resize(m.s), rails.resize(m.r), lights.resize(m.l), emit.resize(m.e);
      if (h.kind == TB_CANOPY) {
        townAshes(h), props.resize(m.p);
        if (townFuel(h)) townPrice(h, townBox(h.p, 0), fine);
      } else
        dropped.clear(), townRubble(h, col, fine);  // its shop fronts are gone too
      if (fine && h.kind != TB_CANOPY) {
        townSolid(h, 0, CURB);
        for (size_t k = m.s; k < sol.size(); k++) sol[k].sink();
      }
    } else
      for (auto &o : w.hole)
        if (!airDome(h)) townHole(h, o, m, fine);
    raise(m, mall && !w.down ? mall->base : h.base);
    if (w.down)
      dropped.clear();
    else if (!airDome(h))
      townFoot(h);
    if (h.kind != TB_POLICE)
      for (size_t k = m.s; k < sol.size(); k++)
        if (sol[k].house == -1) sol[k].house = id;
  }
