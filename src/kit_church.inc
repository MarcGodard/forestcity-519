  // ---- churches one can walk into. The outside is built whole (townChurch), then the room and the ways in are cut out of it. ----
  // Coordinates are those of TownFront: x out of the front, z to the right as one leaves, y above the pavement.
  struct Church {
    static constexpr float FL = .48f, DH = 2.35f;  // height of the floor, of a door
    float floor = FL, approach = 2.6f;
    TownFront T;
    bool whole = false, open = false;  // whole: the nave is all there is
    unsigned wall = 0, trim = 0, roof = 0;
    float b = 0, eave = 0, rise = 0, aisle = 0, nx0 = 0, nx1 = 0, ts = 0, th = 0, sh = 0, apse = 0;
    std::string tw, crown;
    float x0 = 0, x1 = 0, bi = 0, out = 0;  // the room: from the altar to the front, half its width
    struct Door {
      vec2 p, n;  // middle of its foot on the outer face (x, z), and the way out
      float w, in;  // how wide, how deep the wall
      int bay;      // of the windows along a side, -1 the front
    };
    std::vector<Door> door;
    vec3 at(vec2 p, float y) const { return T.at(p.x, y, p.y); }
    vec2 local(vec3 p) const {
      const vec3 o = T.at(0, 0, 0), e = p - o, x = xdir(T.X, vec3{1, 0, 0}), z = xdir(T.X, vec3{0, 0, 1});
      return {dot(flat(e), x), dot(flat(e), z)};
    }
    bool inside(vec2 q) const { return open && q.x > x0 - .1f && q.x < x1 && fabsf(q.y) < bi; }
    static int bays(float len) { return std::max(1, (int)(len / 4.6f)); }
  };
  static bool isChurch(const TownHouse &h) {
    const TownLook &k = gTown.looks[h.look];
    return k.get("type") == "church" || (h.kind == TB_CHURCH && h.y0 <= 0 && !k.has("facade") && !otherFaith(h));
  }
  static Church churchPlan(const TownHouse &h) {
    const TownLook &k = gTown.looks[h.look];
    Rng r(h.seed * 3 + 11);
    Church c;
    c.T = townFront(h, k, true);
    if (k.has("fsa")) {
      // First-St. Andrew's. The rounded hall on the east would pull
      // the spire off the nave. Measure from the Waterloo Street wall.
      for (size_t i = 0; i < h.p.size(); ++i) {
        const vec2 a = h.p[i], side = a - h.p[(i+1)%h.p.size()];
        if (len(side) < 32 || side.y < 30 || side.x < 10) continue;
        const vec2 u = norm(side), v{u.y, -u.x};
        const float depth = len(side) + 3.93f;
        const vec2 mid = a + v * k.num("nave", 8.49f) + u * (3.93f - depth*.5f);
        c.T = {mAt({mid.x,CURB,mid.y},atan2f(u.y,u.x)), depth*.5f, 8.49f};
        break;
      }
    }
    const bool calvary = k.has("calvary");
    if (calvary) {
      // The Ridout wall is only the width of the nave. The hall extends south.
      for (size_t i = 0; i < h.p.size(); ++i) {
        const vec2 a = h.p[i], b = h.p[(i+1)%h.p.size()];
        if (len(b-a) < 16 || len(b-a) > 18) continue;
        const vec2 u = norm(vec2{b.y-a.y,a.x-b.x});
        if (u.x > -.95f) continue;
        const vec2 mid = (a+b)*.5f - u*16.54f;
        c.T = {mAt({mid.x,CURB,mid.y},atan2f(u.y,u.x)),16.54f,len(b-a)*.5f};
        break;
      }
      c.floor = 1.29f;
      c.approach = 5.67f;
    }
    if (k.has("gabriel")) {
      // Centre the room on the short Elizabeth Street wall. The annex
      // projects farther north than the portico.
      for (size_t i=0;i<h.p.size();++i) {
        const vec2 a = h.p[i], b = h.p[(i+1)%h.p.size()];
        if (len(b-a) < 12) continue;
        const vec2 u = norm(vec2{b.y-a.y,a.x-b.x});
        if (u.x > -.9f || u.y < .24f) continue;
        const vec2 front = (a+b)*.5f;
        float depth = 0;
        for (vec2 p : h.p) depth = std::max(depth,dot(front-p,u));
        const vec2 mid = front-u*(depth*.5f);
        c.T = {mAt({mid.x,CURB,mid.y},atan2f(u.y,u.x)), depth*.5f, len(b-a)*.5f};
        break;
      }
      c.floor = 1.52f;
      c.approach = 5.32f;
    }
    if (k.has("nelson")) {
      // The L-shaped addition at the rear is outside the room.
      c.floor = 1.88f;
      c.approach = 6.35f;
    }
    if (k.has("wesley") || k.has("nelson")) {
      // The short wall facing Askin sets the width, clear of the rear addition.
      const vec2 u = {c.T.X.m[0], c.T.X.m[2]};
      const vec2 v{-u.y, u.x};
      float front = -1e6f, lo = 1e6f, hi = -1e6f;
      for (vec2 p : h.p) front = std::max(front, dot(p, u));
      for (vec2 p : h.p) if (dot(p, u) > front - 1.5f) lo = std::min(lo, dot(p, v)), hi = std::max(hi, dot(p, v));
      if (hi - lo > (k.has("nelson") ? 9 : 20)) {
        const vec2 mid = u * (front - c.T.a) + v * ((lo + hi) * .5f);
        c.T.X = mAt({mid.x, CURB, mid.y}, atan2f(u.y, u.x));
        c.T.b = (hi - lo) * .5f;
      }
    }
    const TownFront &T = c.T;
    float area = 0;
    for (size_t i = 0; i < h.p.size(); i++) area += h.p[i].x * h.p[(i + 1) % h.p.size()].y - h.p[(i + 1) % h.p.size()].x * h.p[i].y;
    c.whole = fabsf(area) * .5f > T.a * T.b * 4 * .88f && fabsf(area) * .5f < T.a * T.b * 4 * 1.02f && h.p.size() < 7;
    // One pitched roof across the full width at Wellington and Grey.
    if (k.has("greyentry")) c.whole = true;
    if (k.has("nelson") || k.has("sava")) c.whole = false;
    if (k.has("sava")) c.approach = 5.4f, c.floor = .57f;
    c.wall = k.ink("wall", gTown.shade("pal_church", r.i(97), {0x9a5a42, 0xc4ae80, 0xa8a090, 0x8a7a68})), c.trim = k.ink("trim", 0xd0c4a8);
    c.roof = k.ink("roofcol", r.chance(.5f) ? 0x4a5250 : 0x54504a);
    c.b = k.num("nave", c.whole ? T.b : std::min(T.b * .62f, 9.f)), c.eave = k.num("eave", clampf(c.b * .9f, 4.2f, 10)), c.rise = k.num("rise", c.b * 1.05f);
    c.aisle = k.num("aisle", c.whole ? c.eave : c.eave * .55f);
    c.nx0 = -T.a + (c.whole ? 0 : .3f), c.nx1 = T.a + (c.whole ? 0 : .1f);
    if (k.has("gabriel")) c.nx1 = T.a;
    // End the vaulted room before the roof slopes down over the apse.
    if (k.has("apse") && !c.whole && c.eave > c.aisle + 4 && c.b > 4) {
      c.apse = std::min(c.b * .59f, T.a * .3f);
      c.nx0 += c.apse;
    }
    c.tw = k.get("tower", h.p.size() > 0 && T.a * T.b * 4 < 260 ? "steeple" : r.chance(.45f) ? "front" : r.chance(.6f) ? (r.chance(.5f) ? "right" : "left") : "none");
    c.ts = k.num("ts", clampf(c.b * .42f, 1.8f, 3.6f)), c.th = k.num("th", c.eave + c.rise + c.ts * 1.6f), c.sh = k.num("sh", c.ts * 4.2f);
    c.crown = k.get("crown", r.chance(.5f) ? "spire" : r.chance(.6f) ? "battlement" : "pyramid");
    // the room, and the front door
    Church::Door d{{c.nx1, 0}, {1, 0}, clampf(c.b * .4f, 1.7f, 2.6f), .3f, -1};
    c.x0 = c.nx0 + .3f, c.x1 = c.nx1 - .3f, c.bi = c.b - .3f;
    bool ok = h.y0 <= 0;
    auto street = [&](float x0, float x1, float z0) {  // a tower stands out from the walls, but not into the traffic
      for (float z : {-c.ts, 0.f, c.ts})
        for (float t : {0.f, .33f, .67f, 1.f}) {
          const vec3 q = T.at(c.nx1 + lerp(x0, x1, t), 0, z0 + z);
          if (Town::low(gTown.at(q.x, q.z))) return true;
        }
      return false;
    };
    if (c.tw == "right" || c.tw == "left") {
      const float z = c.tw == "right" ? T.b - c.ts : c.ts - T.b;
      if (street(.5f - 2 * c.ts, .5f, z)) c.tw = street(.5f - 2 * c.ts, .5f, -z) ? "none" : z > 0 ? "left" : "right";
    }
    if (c.tw == "front") {
      // On Queens Avenue the spire must reach the outer wall of
      // the low porch already included in the building outline.
      c.out = !k.has("fsa") && street(.6f, c.ts * .9f + 1.9f, 0) ? .1f : c.ts * .9f;
      d.p.x = c.nx1 + c.out, d.w = clampf(c.ts * .8f, 1.7f, 2.4f);
      c.x1 = d.p.x - 2 * c.ts - .3f;
    } else if (c.tw == "right" || c.tw == "left" || c.tw == "twin") {  // towers that reach into the corners of the room
      const float e = c.tw == "twin" ? k.num("tz", T.b - c.ts) - c.ts : T.b - 2 * c.ts;
      ok &= e > d.w * .5f + .2f;
      if (e < c.b) c.x1 = c.nx1 + .5f - 2 * c.ts - .3f;
    }
    if (k.has("grace")) d.p.y = 1.16f, d.w = 1.95f;
    if (k.has("gabriel")) d.p.y = 2.12f, d.w = 1.64f;
    // Through the second opening of the four-arch porch.
    if (k.has("sava")) d.p.y = 1.1f, d.w = 1.72f;
    // At St James the door is beside the four lower windows.
    if (k.has("wesley")) d.p.y = 6.36f, d.w = 1.94f;
    if (k.has("askin")) d.p.y = -6.46f, d.w = 1.94f;
    if (calvary) {
      d.p = {c.nx1+1.04f,-6.14f};
      d.w = 1.86f;
    }
    d.in = d.p.x - c.x1;
    if (k.has("greyentry")) {
      const float bay = (c.nx1 - c.nx0) / Church::bays(c.nx1 - c.nx0);
      d = {{c.nx1 - bay * .5f, -c.b}, {0, -1}, 1.98f, .3f, 0};
    }
    if (k.has("pioneer")) d = {{c.nx1 - 3.69f, -c.b}, {0, -1}, 1.79f, .3f, 0};
    c.door.push_back(d);
    if (calvary) {
      d.p.y = -d.p.y;
      c.door.push_back(d);
    }
    ok &= c.x1 - c.x0 > 6 && c.bi > 2.3f && c.eave > 3.4f;
    for (float x : {c.x0, (c.x0 + c.x1) * .5f, c.x1})  // on a slope the lawn would stand in the pews
      for (float z : {-c.bi, 0.f, c.bi}) {
        const vec3 q = T.at(x, 0, z);
        ok &= gTown.lift(q.x, q.z) < h.base + c.floor - .06f;
      }
    c.open = ok;
    if (!ok || !c.whole || k.has("grace") || k.has("pioneer") || k.has("greyentry")) return c;
    const int n = Church::bays(c.nx1 - c.nx0);  // a path on the map that ends at a side wall leads to a door
    for (float s : {1.f, -1.f}) {
      int best = -1, most = 0, paved = 0, tried = 0;
      for (int i = 0; i < n; i++) {
        const float x = s > 0 ? c.nx0 + (i + .5f) * (c.nx1 - c.nx0) / n : c.nx1 - (i + .5f) * (c.nx1 - c.nx0) / n;
        if (x < c.x0 + 5.2f || x > c.x1 - 1.4f || (k.has("tran") && fabsf(x - k.num("tran", 0)) < k.num("tw", c.b * .85f) + 1.4f)) continue;
        int on = 0;
        for (float o = -2.5f; o <= 2.5f; o += .5f) {
          bool path = false;
          for (float f : {.7f, 1.4f, 2.1f}) {
            const vec3 q = T.at(x + o, 0, s * (c.b + f));
            const TownClass w = gTown.at(q.x, q.z);
            path |= w == TC_WALK || w == TC_PATH;
          }
          on += path;
        }
        tried++, paved += on > 1;
        if (on > most) most = on, best = i;
      }
      if (most < 2 || (paved > 2 && paved * 2 > tried)) continue;  // pavement all along is no path
      const float x = s > 0 ? c.nx0 + (best + .5f) * (c.nx1 - c.nx0) / n : c.nx1 - (best + .5f) * (c.nx1 - c.nx0) / n;
      c.door.push_back({{x, s * c.b}, {0, s}, 1.7f, .3f, best});
    }
    return c;
  }
  std::vector<Church> steps;  // in and round the tile being built
  bool doorstep(vec2 p) const {  // on the way into one of them: no hedge grows here, whatever the map says
    if (Waters::keepOff(p)) return true;
    for (auto &c : steps) {
      const vec2 q = c.local({p.x, 0, p.y});
      if (c.inside(q)) return true;
      for (auto &d : c.door) {
        const vec2 e = q - d.p;
        const float o = dot(e, d.n), w = fabsf(cross2(e, d.n));
        if (o > -d.in - 1 && o < 5 && w < 2.6f) return true;
      }
    }
    return false;
  }
  // Takes what lies within a convex body out of the triangles from i0 on. Planes in the frame of X: inside where n.p < d.
  static void convexCut(Mesh &m, size_t i0, const mat4 &X, const std::vector<vec4> &plane) {
    std::vector<std::pair<vec3, float>> P;
    const vec3 o = xform(X, vec3{0, 0, 0});
    for (auto &q : plane) {
      const vec3 n = xdir(X, vec3{q.x, q.y, q.z});
      P.push_back({n, q.w + dot(n, o)});
    }
    const std::vector<uint32_t> in(m.i.begin() + i0, m.i.end());
    m.i.resize(i0);
    for (size_t t = 0; t + 2 < in.size(); t += 3) {
      std::vector<Vtx> p{m.v[in[t]], m.v[in[t + 1]], m.v[in[t + 2]]};
      bool off = false;
      for (auto &q : P) off |= dot(q.first, p[0].p) >= q.second && dot(q.first, p[1].p) >= q.second && dot(q.first, p[2].p) >= q.second;
      if (off) {
        m.i.insert(m.i.end(), {in[t], in[t + 1], in[t + 2]});
        continue;
      }
      for (auto &q : P) {
        if (p.size() < 3) break;
        std::vector<Vtx> out, rest;
        for (size_t k = 0; k < p.size(); k++) {
          const Vtx &u = p[k], &w = p[(k + 1) % p.size()];
          const float s = q.second - dot(q.first, u.p), e = q.second - dot(q.first, w.p);
          (s > 0 ? rest : out).push_back(u);
          if ((s > 0) != (e > 0)) {
            const float f = s / (s - e);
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
  static float churchCeil(const Church &c, float z) { return c.eave + c.rise * .86f * (1 - fabsf(z) / c.bi); }
  // from: where its mesh begins.
  void churchOpen(const TownHouse &h, const Church &c, const Mark &from) {
    const mat4 &X = c.T.X;
    const float FL = c.floor, DH = Church::DH, s = c.rise * .86f / c.bi;
    convexCut(mesh, from.i, X, {{1, 0, 0, c.x1}, {-1, 0, 0, -c.x0}, {0, 1, s, c.eave + c.rise * .86f}, {0, 1, -s, c.eave + c.rise * .86f}, {0, 0, 1, c.bi}, {0, 0, -1, c.bi}});
    for (auto &d : c.door) {
      const vec3 n{d.n.x, 0, d.n.y}, r{-n.z, 0, n.x};
      const float o = dot(vec3{d.p.x, 0, d.p.y}, n), e = dot(vec3{d.p.x, 0, d.p.y}, r), w = d.w * .5f;
      convexCut(mesh, from.i, X, {{n.x, 0, n.z, o + .7f}, {-n.x, 0, -n.z, -(o - d.in - .1f)}, {r.x, 0, r.z, e + w}, {-r.x, 0, -r.z, -(e - w)}, {0, 1, 0, FL + DH}, {0, -1, 0, -(FL + .004f)}});
    }
    // ---- walls one bumps into
    auto block = [&](vec3 lo, vec3 hi, int surf = SF_BRICK) {
      if (hi.x - lo.x > .02f && hi.z - lo.z > .02f) lumpSolid(X, lo, hi, surf);
    };
    const bool front = c.door[0].bay < 0;
    const float up = c.eave + c.rise * .4f, w = front ? c.door[0].w * .5f : 0, xf = c.door[0].p.x;
    // Keep both the solid wall and the inner lining clear of every
    // front door. At Calvary there is one under each tower.
    std::vector<vec2> frontGap;
    for (const auto &d : c.door)
      if (d.bay < 0) frontGap.push_back({c.bi + d.p.y - d.w*.5f, c.bi + d.p.y + d.w*.5f});
    std::sort(frontGap.begin(), frontGap.end(), [](vec2 a, vec2 b) { return a.x < b.x; });
    block({c.nx0, -1, -c.b}, {c.x0, up, c.b});
    for (float q : {1.f, -1.f}) {
      const Church::Door *d = nullptr;
      for (auto &e : c.door)
        if (e.bay >= 0 && e.n.y == q) d = &e;
      const float z0 = q > 0 ? c.bi : -c.b, z1 = q > 0 ? c.b : -c.bi;
      if (d) {
        block({c.x0, -1, z0}, {d->p.x - d->w * .5f, c.eave, z1});
        block({d->p.x + d->w * .5f, -1, z0}, {c.nx1, c.eave, z1});
        block({d->p.x - d->w * .5f, FL + DH, z0}, {d->p.x + d->w * .5f, c.eave, z1});
      } else
        block({c.x0, -1, z0}, {c.nx1, c.eave, z1});
      if (c.tw == "front") block({c.x1, -1, q > 0 ? w : -c.ts}, {xf, c.th, q > 0 ? c.ts : -w});
    }
    float start = -c.b;
    for (vec2 gap : frontGap) {
      block({c.x1,-1,start}, {c.nx1,up,gap.x-c.bi});
      block({c.x1,FL+DH,gap.x-c.bi}, {c.nx1,up,gap.y-c.bi});
      start = gap.y-c.bi;
    }
    block({c.x1,-1,start}, {c.nx1,up,c.b});
    if (c.tw == "front") block({c.x1, FL + DH, -w}, {xf, c.th, w});
    block({c.x0, up - .4f, -c.b}, {c.x1, up, c.b});  // what lands on the roof
    if (c.apse > 0) block({c.nx0 - c.apse, c.aisle, -c.b * .41f}, {c.nx0, c.eave, c.b * .41f});
    if (!c.whole)
      for (auto &q : h.part)  // the aisles, what is left of the outline on both sides of the nave
        for (float e : {1.f, -1.f, 0.f}) {  // 0: what stands behind the room
          if (e == 0 && c.apse <= 0) continue;
          Poly in, out;
          for (uint8_t i : q) in.push_back(h.p[i]);
          for (size_t k = 0; k < in.size(); k++) {
            const vec2 u = in[k], v = in[(k + 1) % in.size()];
            const vec2 lu = c.local({u.x, 0, u.y}), lv = c.local({v.x, 0, v.y});
            const float su = e == 0 ? c.nx0 - lu.x : lu.y * e - c.b, sv = e == 0 ? c.nx0 - lv.x : lv.y * e - c.b;
            if (su >= 0) out.push_back(u);
            if ((su >= 0) != (sv >= 0)) out.push_back(u + (v - u) * (su / (su - sv)));
          }
          for (size_t k = 1; k + 1 < out.size(); k += 4) {
            Poly part{out[0]};
            for (size_t j = k; j < out.size() && j < k + 5; j++) part.push_back(out[j]);
            if (part.size() > 2 && fabsf(polyArea(part)) > .5f) solidPoly(part, -1, CURB + c.aisle, SF_BRICK);
          }
        }
    // ---- floor, linings, doors
    const Finish stone = S(0x9a9084, M_PLAIN, .5f), wood = S(0x5a3820, M_WOOD, .5f), dark = S(0x2a1c14, M_WOOD, .5f), brass = S(0xc09a4a, M_METAL, .35f, 0, .6f);
    Rng r(h.seed * 5 + 3);
    static const unsigned plaster[] = {0xe6dcc6, 0xdcd8cc, 0xd8c8a8, 0xe0d4c0};
    const Finish paint = S(plaster[r.i(4)], M_PLAIN, .52f);
    auto box = [&](vec3 lo, vec3 hi, Finish f, int surf = -1) {
      lump(X, lo, hi, f, 0);
      if (surf >= 0) lumpSolid(X, lo, hi, surf);
    };
    lump(X, {c.x0, FL - .02f, -c.bi}, {c.x1, FL, c.bi}, stone, 0);
    lumpSolid(X, {c.x0 - .1f, -1.5f, -c.b}, {c.x1 + .1f, FL, c.b}, SF_CONCRETE);
    auto line = [&](vec3 o, vec3 n, float len, const std::vector<vec2> &gap, bool gable) {  // a wall seen from inside. gap: ways through it, from and to
      MB m = on(X, o, n);
      m.st = paint;
      float x = 0;
      for (vec2 g : gap) {
        flatWall(m, x, g.x, FL, c.eave);
        flatWall(m, g.x, g.y, FL + DH, c.eave);
        x = g.y;
      }
      flatWall(m, x, len, FL, c.eave);
      if (gable) m.quad({0, c.eave, 0}, {len, c.eave, 0}, {len * .5f, churchCeil(c, 0), 0}, {len * .5f, churchCeil(c, 0), 0});
      m.st = dark;
      x = 0;
      for (vec2 g : gap) m.bbox({x, FL, 0}, {g.x, FL + 1.1f, .05f}, 0), x = g.y;
      m.bbox({x, FL, 0}, {len, FL + 1.1f, .05f}, 0);
    };
    const float N = c.x1 - c.x0;
    line({c.x0, 0, c.bi}, {1, 0, 0}, 2 * c.bi, {}, true);
    line({c.x1, 0, -c.bi}, {-1, 0, 0}, 2 * c.bi, frontGap, true);
    for (float q : {1.f, -1.f}) {
      std::vector<vec2> gap;
      for (auto &d : c.door)
        if (d.bay >= 0 && d.n.y == q) {
          const float x = q > 0 ? c.x1 - d.p.x : d.p.x - c.x0;
          gap.push_back({x - d.w * .5f, x + d.w * .5f});
        }
      line(q > 0 ? vec3{c.x1, 0, c.bi} : vec3{c.x0, 0, -c.bi}, {0, 0, -q}, N, gap, false);
    }
    {
      MB m = mb();
      m.X = X;
      m.st = S(0x6a4a30, M_WOOD, .52f);
      const float y = churchCeil(c, 0);
      m.quad({c.x0, y, 0}, {c.x1, y, 0}, {c.x1, c.eave, c.bi}, {c.x0, c.eave, c.bi});
      m.quad({c.x0, c.eave, -c.bi}, {c.x1, c.eave, -c.bi}, {c.x1, y, 0}, {c.x0, y, 0});
      m.st = dark;
      const int n = std::max(2, (int)roundf(N / 4.2f));
      for (int i = 0; i <= n; i++) {
        const float x = lerp(c.x0 + .15f, c.x1 - .15f, i / (float)n);
        m.bbox({x - .12f, c.eave - .15f, -c.bi}, {x + .12f, c.eave + .1f, c.bi}, 0);
        for (float q : {1.f, -1.f}) m.cyl({x, c.eave, q * c.bi}, {x, y - .1f, 0}, .11f, .11f, 4, false);
      }
      m.bbox({c.x0, y - .2f, -.1f}, {c.x1, y, .1f}, 0);
    }
    for (auto &d : c.door) {
      const mat4 D = X * mTrans({d.p.x, 0, d.p.y}) * mYaw(atan2f(d.n.y, d.n.x));  // x: out
      const float g = d.w * .5f;
      lump(D, {-d.in - .05f, FL - .02f, -g - .02f}, {.32f, FL + .004f, g + .02f}, stone, 0);
      lumpSolid(D, {-d.in - .1f, -1.5f, -g - .1f}, {.3f, FL, g + .1f}, SF_CONCRETE);
      if (d.in > .5f) {  // through a tower
        lump(D, {-d.in, FL, -g - .06f}, {.02f, FL + DH, -g}, paint, 0);
        lump(D, {-d.in, FL, g}, {.02f, FL + DH, g + .06f}, paint, 0);
        lump(D, {-d.in, FL + DH, -g}, {.02f, FL + DH + .06f, g}, paint, 0);
        lights.push_back({xform(D, vec3{-d.in * .5f, FL + DH - .2f, 0}), vec3{1, .82f, .6f} * 1.6f, 5, {0, 0, 0}, 0});
      }
      for (float e : {-1.f, 1.f}) {  // two leaves, standing open
        const mat4 L = D * mTrans({d.in > .5f ? -.12f : -.28f, 0, e * (g - .04f)}) * mYaw(e * 1.45f);
        MB m = mb();
        m.X = L;
        const float len = g - .06f;
        m.st = wood;
        m.bbox({-.03f, FL + .02f, std::min(0.f, -e * len)}, {.03f, FL + DH - .02f, std::max(0.f, -e * len)}, 0);
        m.st = dark;
        for (float y : {.25f, 1.25f}) m.bbox({-.045f, FL + y, std::min(-e * .12f, -e * (len - .12f))}, {.045f, FL + y + .85f, std::max(-e * .12f, -e * (len - .12f))}, 0);
        m.st = brass;
        m.bbox({-.09f, FL + .95f, std::min(-e * (len - .04f), -e * (len - .1f))}, {.09f, FL + 1.35f, std::max(-e * (len - .04f), -e * (len - .1f))}, 0);
      }
      if (gTown.looks[h.look].has("pioneer")) continue;  // side landing and steps in villageSide
      if (d.bay < 0 && (gTown.looks[h.look].has("askin") || gTown.looks[h.look].has("wesley") || gTown.looks[h.look].has("mary") || gTown.looks[h.look].has("nelson") || gTown.looks[h.look].has("sava") || gTown.looks[h.look].has("grace") || gTown.looks[h.look].has("gabriel") || gTown.looks[h.look].has("calvary") || gTown.looks[h.look].has("fsa"))) continue;  // steps built with the portals
      for (int i = 0; i < 3; i++) {  // steps
        const float x = .8f + i * .4f, y = FL - i * .16f, z = (d.bay < 0 ? std::max(3.f, g + 1) : g + .7f) + i * .4f;
        lump(D, {0, -1, -z}, {x, y, z}, S(0xa8a49a, M_STONE, .85f, 0, 1), 0);
        lumpSolid(D, {0, -1.5f, -z}, {x, y, z}, SF_CONCRETE);
      }
    }
    churchRoom(h, c);
    for (float x = c.x0 + std::min(3.f, N * .5f); x < c.x1; x += 6.5f) {
      lights.push_back({xform(X, vec3{x, c.eave - .7f, 0}), vec3{1, .86f, .66f} * 3.6f, 6 + c.bi, {0, 0, 0}, 0});
      MB m = mb();
      m.X = X;
      m.st = brass;
      m.cyl({x, c.eave - .3f, 0}, {x, churchCeil(c, 0) - .2f, 0}, .015f, .015f, 4, false);
      m.cyl({x, c.eave - .42f, 0}, {x, c.eave - .34f, 0}, .5f, .5f, 14, true);
      m.st = S(0xffe8b8, M_GLOW, .5f, .6f);
      for (int i = 0; i < 6; i++) m.ball({x + .46f * cosf(TAU * i / 6), c.eave - .24f, .46f * sinf(TAU * i / 6)}, {.06f, .09f, .06f}, 6, 5);
    }
  }
  // What stands in it: benches before an altar, or where people pray on the floor, carpet.
  void churchRoom(const TownHouse &h, const Church &c) {
    const mat4 &X = c.T.X;
    const float FL = c.floor, B = c.bi;
    const std::string name = h.name > 0 ? gTown.text(h.name) : "";
    auto is = [&](std::initializer_list<const char *> w) {
      for (auto *q : w)
        if (name.find(q) != std::string::npos) return true;
      return false;
    };
    const bool carpet = is({"MOSQUE", "MUSLIM", "ISLAM", "SIKH", "GURDWARA", "BUDDH", "ZEN"}), cross = !carpet && !is({"SYNAGOGUE", "SHALOM", "BETH ", "HEBREW", "TEMPLE", "UNITARIAN"});
    Rng r(h.seed * 17 + 9);
    const Finish wood = S(r.chance(.5f) ? 0x6a4426 : 0x8a5c34, M_WOOD, .5f), pale = S(0xe4dccc, M_PLAIN, .5f), gold = S(0xc8a04a, M_METAL, .35f, 0, .6f), rug = S(carpet ? r.chance(.5f) ? 0x7a2028 : 0x1c5a4c : 0x7a1c26, M_PLAIN, .54f);
    auto box = [&](vec3 lo, vec3 hi, Finish f, int surf = -1) {
      lump(X, lo, hi, f, 0);
      if (surf >= 0) lumpSolid(X, lo, hi, surf);
    };
    // glass in the side walls, where the windows are outside
    static const unsigned pane[] = {0x2a58c8, 0xb82838, 0xe0a828, 0x2a8a50, 0x7a3a9a, 0x3aa0c8};
    const int n = Church::bays(c.nx1 - c.nx0);
    const float H = c.eave - FL - 1.9f;
    for (float q : {1.f, -1.f})
      for (int i = 0; i < n && H > 1.2f; i++) {
        const float x = q > 0 ? c.nx0 + (i + .5f) * (c.nx1 - c.nx0) / n : c.nx1 - (i + .5f) * (c.nx1 - c.nx0) / n;
        bool door = x < c.x0 + .9f || x > c.x1 - .9f;
        for (auto &d : c.door) door |= d.bay == i && d.n.y == q;
        if (door) continue;
        MB m = on(X, {x, 0, q * B}, {0, 0, -q});
        const float w = 1.25f, y = FL + 1.5f;
        arch(m, 0, y - .12f, w + .3f, H + .3f, .02f, pale);
        arch(m, 0, y, w, H, .035f, S(pane[r.i(6)], M_GLOW, .4f, .13f));
        for (float e = y + .1f; e < y + H - w; e += .55f)
          for (int k = 0; k < 3; k++) {
            m.st = S(pane[r.i(6)], M_GLOW, .4f, .08f + r.r(0, .1f));
            const float a = -w * .5f + .06f + k * (w - .12f) / 3;
            m.quad({a + .02f, e, .045f}, {a + (w - .12f) / 3 - .02f, e, .045f}, {a + (w - .12f) / 3 - .02f, e + .5f, .045f}, {a + .02f, e + .5f, .045f});
          }
      }
    const float A = c.x0 + 3.4f;  // the step before the altar
    if (carpet) {
      box({c.x0 + .4f, FL, -B + .4f}, {c.x1 - 1.6f, FL + .02f, B - .4f}, rug);
      for (float x = c.x0 + 2; x < c.x1 - 2; x += 1.25f) box({x, FL + .02f, -B + .5f}, {x + .05f, FL + .024f, B - .5f}, gold);
      MB m = on(X, {c.x0, 0, 0}, {1, 0, 0});  // the niche
      arch(m, 0, FL, 2.2f, 3.1f, .06f, gold);
      arch(m, 0, FL, 1.8f, 2.8f, .08f, S(0x1c4a6a, M_PLAIN, .5f));
      return;
    }
    box({c.x0, FL, -B}, {A, FL + .17f, B}, wood, SF_WOOD);
    box({c.x0, FL + .17f, -B}, {A - .4f, FL + .34f, B}, wood, SF_WOOD);
    box({A, FL, -.7f}, {c.x1 - .3f, FL + .012f, .7f}, rug);
    const float D = FL + .34f, z = std::min(1.3f, B * .4f);
    box({c.x0 + 1.3f, D, -z}, {c.x0 + 2.1f, D + .95f, z}, pale, SF_WOOD);
    box({c.x0 + 1.24f, D + .95f, -z - .06f}, {c.x0 + 2.16f, D + 1.0f, z + .06f}, S(0xf4f2ec, M_PLAIN, .5f));
    for (float e : {-.7f, .7f}) {
      box({c.x0 + 1.66f, D + 1, e * z - .03f}, {c.x0 + 1.72f, D + 1.25f, e * z + .03f}, gold);
      box({c.x0 + 1.67f, D + 1.25f, e * z - .02f}, {c.x0 + 1.71f, D + 1.33f, e * z + .02f}, S(0xffd890, M_GLOW, .4f, .8f));
    }
    box({A - 1, D, B * .55f - .25f}, {A - .6f, D + 1.1f, B * .55f + .25f}, wood, SF_WOOD);  // lectern
    const float top = std::min(D + 4.4f, c.eave + .3f), mid = lerp(D + 1.6f, top, .68f);
    if (cross) {
      box({c.x0 + .05f, D + 1.5f, -.09f}, {c.x0 + .16f, top, .09f}, wood);
      box({c.x0 + .05f, mid - .09f, -.75f}, {c.x0 + .16f, mid + .09f, .75f}, wood);
    } else
      box({c.x0 + .05f, D + 1.3f, -.8f}, {c.x0 + .3f, D + 3, .8f}, S(0x6a2430, M_PLAIN, .5f)), box({c.x0 + .3f, D + 1.35f, -.02f}, {c.x0 + .31f, D + 2.95f, .02f}, gold);
    // benches: a way down the middle and one along each wall
    const float z0 = .85f, z1 = B - .95f;
    if (z1 - z0 < 1) return;
    std::vector<float> keep;  // free before a side door
    for (auto &d : c.door)
      if (d.bay >= 0) keep.push_back(d.p.x);
    int k = 0;
    for (float x = A + 1.5f; x < c.x1 - 2.2f && k < 22; x += 1.15f, k++) {
      bool way = false;
      for (float q : keep) way |= fabsf(x - q) < 1.1f;
      if (way) continue;
      for (float e : {-1.f, 1.f}) {
        const float a = std::min(e * z0, e * z1), b = std::max(e * z0, e * z1);
        box({x - .22f, FL + .40f, a}, {x + .2f, FL + .45f, b}, wood);
        box({x + .2f, FL + .1f, a}, {x + .25f, FL + .95f, b}, wood);
        for (float s : {a, b - .05f}) box({x - .24f, FL, s}, {x + .27f, FL + 1, s + .05f}, wood);
        lumpSolid(X, {x - .22f, FL, a}, {x + .2f, FL + .45f, b}, SF_WOOD);
        lumpSolid(X, {x + .18f, FL, a}, {x + .27f, FL + 1, b}, SF_WOOD);
      }
    }
  }
