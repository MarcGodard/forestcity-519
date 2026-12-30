  // ---- one tile of a city pack (city_pack.h). fine: seen from the street; else its look from afar ----
  static Finish townGround(TownClass k) {
    switch (k) {
      case TC_ROAD: return S(0x3c3c40, M_ASPHALT, .9f);
      case TC_DECK: return S(0x46464a, M_ASPHALT, .9f);
      case TC_LOT: return S(0x4c4c4e, M_ASPHALT, .92f);
      case TC_WALK: return S(0x99958a, M_SIDEWALK, .85f);
      case TC_APRON: return S(0x928e83, M_SIDEWALK, .85f);
      case TC_PATH: return S(0x9a948a, M_STONE, .9f, 0, .5f);
      case TC_PAVED: return S(0x74726c, M_STONE, .9f, 0, .5f);
      case TC_WATER: return S(0x4c4b38, M_RIVER, .05f, 0, .3f);
      case TC_WOOD: return S(0x4c5a30, M_GRASS, .95f);
      case TC_FARM: return S(0x9a8c50, M_GRASS, .95f);
      case TC_HARD: return townAsphalt(.82f);
      case TC_GRAVEL: return S(0x5a5852, M_ROCK, .95f, 0, .5f);
      case TC_SETT: return S(0x6e6e70, M_STONE, .8f);
      case TC_SAND: return S(0xb8a47c, M_PLAIN, .95f);
      case TC_PITCH: return S(0x5c8a3c, M_GRASS, .95f);
      case TC_YARD: return S(0x6a8240, M_GRASS, .95f);
      default: return S(0x6c7e40, M_GRASS, .95f);
    }
  }
  // How worn a street is, 0 new .. 1 grey with age: repaving goes by the street, and main roads get it sooner. The shader reads it from the blue, see FS_SCENE;
  // red and green stay dark, as that is what tells a road from a parking lot where snow lies.
  static float townWorn(const TownRoad &r) {
    const unsigned h = (unsigned)(r.name > 0 ? r.name : r.n0 * 31 + r.n1) * 2654435761u >> 12;
    const float u = (h & 1023) / 1023.f;
    return r.rank == 0 ? .02f + .12f * u : r.rank <= 3 ? .10f + .70f * u : .25f + .75f * u;
  }
  static Finish townAsphalt(float worn) {
    Finish f = S(0x343434, M_ASPHALT, .9f);
    f.col.z = powf(.0474f + .168f * worn, 1 / 2.2f);
    return f;
  }
  static float townWorn(const std::vector<int> &ids, vec2 p) {  // that of the road nearest to p
    float best = 1e9f, w = .4f;
    for (int id : ids)
      if (const float d = offRoad(gTown.road[id], p) - gTown.road[id].hw; d < best) best = d, w = townWorn(gTown.road[id]);
    return w;
  }
  static float townY(TownClass k) { return k == TC_WATER ? 0 : k == TC_SOFFIT ? -1.1f : Town::low(k) ? 0 : CURB; }
  // ---- putting it on the hills. Builders work as if the land were flat; what they added since a mark is moved afterwards ----
  struct Mark {
    size_t v, i, g, s, r, l, e, gi, p;
  };
  Mark mark() const { return {mesh.v.size(), mesh.i.size(), glass.v.size(), sol.size(), rails.size(), lights.size(), emit.size(), glass.i.size(), props.size()}; }
  void raise(const Mark &m, float y) {  // as one piece. Props find their own height, see townTile()
    for (size_t k = m.v; k < mesh.v.size(); k++) mesh.v[k].p.y += y;
    for (size_t k = m.g; k < glass.v.size(); k++) glass.v[k].p.y += y;
    for (size_t k = m.l; k < lights.size(); k++) lights[k].p.y += y;
    for (size_t k = m.e; k < emit.size(); k++) emit[k].p.y += y;
    for (size_t k = m.r; k < rails.size(); k++)
      for (auto &q : rails[k].p) q.y += y;
    for (size_t k = m.s; k < sol.size(); k++) {
      Solid &q = sol[k];
      if (q.y0 < CURB + .05f) q.y0 -= 3;  // the ground may lie lower on one side
      q.y0 += y, q.ya += y, q.yb += y;
    }
  }
  // Every point by the height of the ground under it, triangles cut where the ground bends. water: by the surface of the water instead.
  // atop: over the lids of cuts; else what lies in one goes down with it, cut along its walls (underpass.h).
  // ground: of the land itself, which knows how far its banks go down; all else is put on them.
  void drape(const Mark &m, bool water = false, bool atop = false, bool ground = false) {
    constexpr float G = Town::G;
    const std::vector<uint32_t> in(mesh.i.begin() + m.i, mesh.i.end());
    mesh.i.resize(m.i);
    const float X0 = gTown.x0, Z0 = gTown.z0;
    struct Cut {
      int n = 0;
      Vtx v[14];
    };
    auto put = [&](const Vtx &q) {
      mesh.v.push_back(q);
      return (uint32_t)mesh.v.size() - 1;
    };
    // the part of p on either side of f = 0
    auto split = [](const Cut &p, auto &&f, Cut &lo, Cut &hi) {
      lo.n = hi.n = 0;
      for (int i = 0; i < p.n; i++) {
        const Vtx &a = p.v[i], &b = p.v[(i + 1) % p.n];
        const float s = f(a.p), t = f(b.p);
        if (s <= 0) lo.v[lo.n++] = a;
        if (s >= 0) hi.v[hi.n++] = a;
        if ((s < 0 && t > 0) || (s > 0 && t < 0)) {
          const bool turn = b.p.x < a.p.x || (b.p.x == a.p.x && b.p.z < a.p.z);  // the same point from both triangles at an edge
          const Vtx &c = turn ? b : a, &d = turn ? a : b;
          const float k = turn ? t / (t - s) : s / (s - t);
          Vtx q = c;
          q.p = lerp(c.p, d.p, k);
          q.n = lerp(c.n, d.n, k);
          q.uv = c.uv + (d.uv - c.uv) * k;
          lo.v[lo.n++] = q;
          hi.v[hi.n++] = q;
        }
      }
    };
    std::vector<float> sunk;  // of the points added here, metres below the land
    const size_t own = mesh.v.size();
    auto emitCut = [&](const Cut &p, const Underpass *c = nullptr, Underpass::Zone zone = Underpass::OUT, size_t at = 0) {
      const bool dry = zone != Underpass::OUT && !c->rail && c->lidded((c->s[at] + c->s[at + 1]) * .5f);  // neither snow nor rain falls there: the shader knows it by the last number
      if (p.n < 3) return;
      uint32_t first = 0;
      for (int i = 0; i < p.n; i++) {
        const uint32_t k = put(p.v[i]);
        if (!i) first = k;
        if (uint8_t *m = mesh.v[k].m; dry && (m[0] == M_ASPHALT || m[0] == M_SIDEWALK || m[0] == M_PAINT)) m[3] = m[0] == M_PAINT ? 51 : 255;
        float y = 0;
        if (c) {
          const vec2 q{p.v[i].p.x, p.v[i].p.z};
          const float a = c->past(at, q), b = c->past(at + 1, q);
          if (const float k = sat(a / std::max(1e-4f, a - b)), s = lerp(c->s[at], c->s[at + 1], k); c->rail)
            y = zone != Underpass::ROAD || c->lidded((c->s[at] + c->s[at + 1]) * .5f) ? 0 : (gTown.land(q.x, q.y) - lerp(c->d[at], c->d[at + 1], k)) * c->share(s);
          else
            y = lerp(c->d[at], c->d[at + 1], sat(a / std::max(1e-4f, a - b))) * Underpass::share(zone);
        }
        sunk.push_back(y);
      }
      for (uint32_t i = 1; i + 1 < (uint32_t)p.n; i++) mesh.i.insert(mesh.i.end(), {first, first + i, first + i + 1});
    };
    auto carve = [&](const Cut &p, const Underpass &c) {
      size_t i0 = 0, i1 = c.p.size() - 1;  // the stations before and behind it
      const auto beside = [&](size_t i, float sign) {
        for (int k = 0; k < p.n; k++)
          if (c.past(i, {p.v[k].p.x, p.v[k].p.z}) * sign < 0) return false;
        return true;
      };
      while (i0 + 1 < i1 && beside(i0 + 1, 1)) i0++;
      while (i1 > i0 + 1 && beside(i1 - 1, -1)) i1--;
      Cut rest = p, lo, hi;
      for (size_t i = i0; i <= i1 && rest.n > 2; i++) {
        split(rest, [&](vec3 q) { return c.past(i, {q.x, q.z}); }, lo, hi);
        rest = hi;
        if (i == i0) {
          emitCut(lo);
          continue;
        }
        for (float o : {-c.W, -c.R, c.R, c.W}) {
          const vec2 a = c.p[i - 1] + c.n[i - 1] * o, e = c.p[i] + c.n[i] * o - a;
          Cut in, out;
          split(lo, [&](vec3 q) { return e.x * (q.z - a.y) - e.y * (q.x - a.x); }, in, out);
          emitCut(in, &c, o < -c.R ? Underpass::OUT : o == c.R ? Underpass::ROAD : Underpass::PATH, i - 1);
          lo = out;
        }
        emitCut(lo);
      }
      emitCut(rest);
    };
    auto pit = [&](const Cut &p) -> const Underpass * {  // of the square it lies in
      if (water || atop || gTown.cuts.empty()) return nullptr;
      vec3 m{0, 0, 0};
      for (int i = 0; i < p.n; i++) m += p.v[i].p / (float)p.n;
      return gTown.cutAt(m.x, m.z);
    };
    // Cuts p along the lines of a grid of squares of G from X0, Z0, each halved by a diagonal, and hands on the pieces. False: it lies in one of them as it is.
    auto chop = [&](const Cut &c, float X0, float Z0, float G, auto &&piece) {
      float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
      for (int j = 0; j < c.n; j++) {
        const float x = (c.v[j].p.x - X0) / G, z = (c.v[j].p.z - Z0) / G, q[3] = {x, z, x - z};
        for (int k = 0; k < 3; k++) lo[k] = std::min(lo[k], q[k]), hi[k] = std::max(hi[k], q[k]);
      }
      constexpr float E = 1e-3f;
      bool whole = true;
      for (int k = 0; k < 3; k++) whole &= floorf(lo[k] + E) >= ceilf(hi[k] - E) - 1;
      if (whole) return false;
      Cut a, b, d, e, rest = c;
      for (int x = (int)floorf(lo[0]) + 1; rest.n > 2; x++) {
        const bool last = x >= hi[0];
        if (last)
          a = rest, rest.n = 0;
        else
          split(rest, [&](vec3 p) { return p.x - (X0 + x * G); }, a, b), rest = b;
        Cut left = a;
        for (int z = (int)floorf(lo[1]) + 1; left.n > 2; z++) {
          if (z >= hi[1])
            d = left, left.n = 0;
          else
            split(left, [&](vec3 p) { return p.z - (Z0 + z * G); }, d, e), left = e;
          if (d.n < 3) continue;
          const float w = (x - z) * G + X0 - Z0;  // of this square
          split(d, [&](vec3 p) { return p.x - p.z - w; }, b, e);
          if (b.n > 2) piece(b);
          if (e.n > 2) piece(e);
        }
        if (last) break;
      }
      return true;
    };
    auto fineLand = [&](const Cut &p) -> const FineLand * {
      if (water || !(gTown.oval.on || gTown.terrace.on)) return nullptr;
      vec3 m{0, 0, 0};
      for (int i = 0; i < p.n; i++) m += p.v[i].p / (float)p.n;
      return gTown.detail(m.x, m.z);
    };
    auto lay = [&](const Cut &q) {
      if (const Underpass *u = pit(q)) return carve(q, *u);
      if (const FineLand *f = fineLand(q)) {
        float step = f->step * (farView ? (f == &gTown.oval ? 4 : 2) : 1);
        if (chop(q, f->x0, f->z0, step, [&](const Cut &p) { emitCut(p); })) return;
      }
      emitCut(q);
    };
    for (size_t t = 0; t + 2 < in.size(); t += 3) {
      Cut c;
      c.n = 3;
      for (int j = 0; j < 3; j++) c.v[j] = mesh.v[in[t + j]];
      if (chop(c, X0, Z0, G, lay)) continue;
      if (pit(c) || fineLand(c))
        lay(c);
      else
        mesh.i.insert(mesh.i.end(), {in[t], in[t + 1], in[t + 2]});
    }
    for (size_t k = m.v; k < mesh.v.size(); k++) {
      Vtx &q = mesh.v[k];
      if (water) {
        q.p.y += gTown.waterAt(q.p.x, q.p.z);
        continue;
      }
      q.p.y += gTown.land(q.p.x, q.p.z) - (k >= own ? sunk[k - own] : 0) - (ground || atop ? 0 : gTown.dip(q.p.x, q.p.z));
      if (fabsf(q.n.y) < .01f) continue;
      const vec3 s = gTown.shine(q.p.x, q.p.z);
      q.n = norm(vec3{q.n.x + s.x / s.y * q.n.y, q.n.y, q.n.z + s.z / s.y * q.n.y});
    }
  }
  // Calls fn for the pieces of a line between the places where the ground may bend.
  template <class F>
  static void townPieces(vec2 a, vec2 b, F &&fn) {
    std::vector<float> at{0, 1};
    const vec2 p{(a.x - gTown.x0) / Town::G, (a.y - gTown.z0) / Town::G}, q{(b.x - gTown.x0) / Town::G, (b.y - gTown.z0) / Town::G};
    const float s[3] = {p.x, p.y, p.x - p.y}, e[3] = {q.x, q.y, q.x - q.y};
    for (int k = 0; k < 3; k++)
      for (float g = floorf(std::min(s[k], e[k])) + 1; g < std::max(s[k], e[k]); g++) at.push_back((g - s[k]) / (e[k] - s[k]));
    std::sort(at.begin(), at.end());
    for (size_t i = 1; i < at.size(); i++)
      if (at[i] - at[i - 1] > 1e-4f) fn(a + (b - a) * at[i - 1], a + (b - a) * at[i]);
  }
  // The banks of creeks, ponds and rivers: grass down to a rim of gravel and mud, bare earth or thrown stone where they are steep. Heights as in the tile, drape() adds the land.
  void bankLand(const TownLayer &l) {
    MB m = mb();
    std::unordered_map<uint64_t, vec3> lie;  // normals, shared by all triangles that meet in a point: the ground is round, not folded
    const auto key = [](vec2 p) { return (uint64_t)(uint32_t)lrintf(p.x * 64) << 32 | (uint32_t)lrintf(p.y * 64); };
    const auto at = [&](uint32_t k) { return vec3{l.v[k].x, CURB - l.dip[k] * .01f, l.v[k].y}; };
    for (size_t i = 0; i + 2 < l.i.size(); i += 3) {
      vec3 n = cross(at(l.i[i + 1]) - at(l.i[i]), at(l.i[i + 2]) - at(l.i[i]));
      if (n.y < 0) n = -n;
      for (int c = 0; c < 3; c++) lie[key(l.v[l.i[i + c]])] += n;
    }
    // Grass over dark wet earth, wide and flat where a river lays down shingle, inside a bend, and thin where it is too steep for grass. In a wood more of it. The shader has the stones.
    const bool wood = l.k == TC_WOOD;
    m.st = townGround(l.k);
    const vec3 dryCol = m.st.col;
    for (uint32_t k : l.i) {
      const vec2 q = l.v[k];
      const vec3 n = norm(lie[key(q)]);
      const float dry = gTown.grid(gTown.deep, q.x, q.y) + CURB - l.dip[k] * .01f;  // above the water
      if (m.st.mat == M_GRASS && m.st.param == 0) {
        const float edge = (.30f + .35f * (.5f + .5f * sinf(q.x * .9f + 1.7f * sinf(q.y * .7f)))) * (wood || (dry < 1 && shingleAt(q)) ? 2.2f : 1.f);  // how far up it is wet and trodden, never the same for long
        m.st.rough = std::min(lerp(.15f, .95f, sat(dry / edge)), lerp(.45f, .95f, sat((n.y - .62f) / .16f)));
      } else m.st.col = dry < .1f ? dryCol * .62f : dryCol;
      mesh.i.push_back(m.vert(at(k), n, q));
    }
  }
  // Does the river lay down stones here? Inside a bend: water to both sides of a place on the shore, a little further out.
  bool shingleAt(vec2 p) const {
    const float n = sinf(p.x * .031f + 1.3f * sinf(p.y * .023f)) + sinf(p.y * .037f + 1.1f * sinf(p.x * .019f)) + .5f * sinf((p.x - p.y) * .4f);
    if (n < -.2f) return false;
    int out = 0;
    for (int i = 0; i < 12; i++) out += gTown.wet(p.x + cosf(i * PI / 6) * 11, p.y + sinf(i * PI / 6) * 11);
    return out >= 6;  // on a straight shore no more than half of what lies around is water
  }
  // What stands along the water: weeds that hang over it, reeds in patches that thin out, stones where the shore is steep, by a pipe or on shingle.
  void bankSide(const TownTile &t) {
    MB m = mb();
    const auto near = [&](vec2 p, float r) {
      for (int k : {2, 4})
        for (vec4 e : t.edge[k])
          if (len(vec2{e.x, e.y} - p) < r || len(vec2{e.z, e.w} - p) < r) return true;
      return false;
    };
    const auto card = [&](vec2 o, float turn, float hw, float y, float h, bool flip) {
      const vec2 d{cosf(turn) * hw, sinf(turn) * hw};
      const float u = flip ? .99f : .01f;
      const uint32_t k = m.vert({o.x - d.x, y, o.y - d.y}, {0, .8f, 0}, {u, 0});
      m.vert({o.x + d.x, y, o.y + d.y}, {0, .8f, 0}, {1 - u, 0}), m.vert({o.x + d.x, y + h, o.y + d.y}, {0, .8f, 0}, {1 - u, 1}), m.vert({o.x - d.x, y + h, o.y - d.y}, {0, .8f, 0}, {u, 1});
      for (int c : {0, 1, 2, 0, 2, 3}) mesh.i.push_back(k + c);
    };
    for (auto &l : t.layer) {
      if (l.dip.empty() || l.k == TC_WATER || l.k == TC_PATH) continue;
      const bool wood = l.k == TC_WOOD;
      for (size_t i = 0; i + 2 < l.i.size(); i += 3)
        for (int c = 0; c < 3; c++) {
          const uint32_t A = l.i[i + c], B = l.i[i + (c + 1) % 3], C = l.i[i + (c + 2) % 3];
          const auto dry = [&](uint32_t k) { return gTown.grid(gTown.deep, l.v[k].x, l.v[k].y) + CURB - l.dip[k] * .01f; };
          if (dry(A) > .02f || dry(B) > .02f || dry(C) < .05f) continue;  // the side at the water
          const vec2 a = l.v[A], b = l.v[B], e = b - a;
          const float L = len(e);
          if (L < .2f) continue;
          vec2 n{-e.y / L, e.x / L};
          const float deep_ = fabsf(dot(l.v[C] - a, n)), rise = dry(C) / std::max(.2f, deep_);
          if (dot(l.v[C] - a, n) < 0) n = n * -1.f;
          Rng r((uint32_t)(lrintf(a.x * 8) * 73856093 ^ lrintf(a.y * 8) * 19349663));
          const bool heap = rise > .75f || near(a, 5), bar = !wood && shingleAt((a + b) * .5f);
          const float along = atan2f(e.y, e.x);
          for (float s = r.r(0, .6f); s < L; s += r.r(.35f, .95f)) {
            const vec2 p = a + e * (s / L);
            const float w = gTown.waterAt(p.x, p.y), thick = sinf(p.x * .047f + 1.3f * sinf(p.y * .031f)) + sinf(p.y * .059f + 1.7f * sinf(p.x * .023f)) + .35f * sinf(p.x * .31f + p.y * .27f) - (wood ? 1.1f : .55f);
            m.lod = 1;
            if (thick > .22f && r.f() < thick * .9f && !heap) {  // reeds, lower towards the end of a patch, a few stems together and never one alone
              m.st = S(lerp(vec3{.40f, .42f, .20f}, vec3{.52f, .48f, .27f}, r.f()), M_LEAF, .9f, 0, .78f);
              const float h = (.55f + 1.0f * sat(thick)) * r.r(.65f, 1.2f);
              m.lod = 0;
              const vec2 o = p + n * r.r(-.9f * sat(thick), .35f);
              for (int i = 0; i < 3; i++) card(o + vec2{r.r(-.45f, .45f), r.r(-.45f, .45f)}, along + r.r(-1.3f, 1.3f), r.r(.25f, .6f), w - .08f, h * r.r(.6f, 1.05f), r.f() > .5f);
            } else if ((heap && r.chance(.55f)) || (bar && r.chance(.25f)) || r.chance(.02f)) {
              const float R_ = r.r(.07f, .22f) * (heap ? 1.7f : 1), o_ = r.r(-.3f, heap ? 1.6f : .9f);
              const vec2 o = p + n * o_;
              m.st = S(lerp(vec3{.27f, .26f, .23f}, vec3{.44f, .42f, .37f}, r.f()), M_ROCK, .9f);
              m.X = mAt({o.x, w + std::max(0.f, o_) * rise + R_ * .1f, o.y}, r.r(0, TAU));
              m.ball({0, 0, 0}, {R_ * r.r(.9f, 1.5f), R_ * .6f, R_}, 6, 3);
              m.X = mat4();
            } else if (!bar && r.chance(wood ? .3f : .8f)) {  // weeds and long grass, some of it leaning out over the water
              const float o_ = r.r(-.12f, .55f), h = r.r(.30f, .80f);
              m.st = S(wood ? lerp(vec3{.24f, .25f, .13f}, vec3{.36f, .31f, .18f}, r.f()) : lerp(vec3{.30f, .36f, .16f}, vec3{.50f, .46f, .26f}, r.f()), M_LEAF, .9f, 0, .78f);
              card(p + n * o_, along + r.r(-.8f, .8f), r.r(.35f, .8f), w + std::max(0.f, o_) * rise - .05f, h, r.f() > .5f);
            }
            m.lod = 0;
          }
        }
    }
  }
  // Coping stones on a river wall, and half a metre behind the edge a rail of two pipes: whoever climbs out of the water has room to stand.
  void quayTop(vec2 a, vec2 b, bool rail) {
    const vec2 e = b - a;
    const float L = len(e);
    if (L < .3f) return;
    vec2 n{-e.y / L, e.x / L};  // inland
    const vec2 c = (a + b) * .5f;
    if (gTown.wet(c.x + n.x * .3f, c.y + n.y * .3f)) n = n * -1.f;
    const float ya = gTown.plain(a.x, a.y) + CURB, yb = gTown.plain(b.x, b.y) + CURB;
    MB m = mb();
    m.st = S(0xb3afa3, M_STONE, .85f, 0, .5f);
    const auto at = [&](vec2 p, float o, float y) { return vec3{p.x + n.x * o, y, p.y + n.y * o}; };
    const auto both = [&](vec3 p, vec3 q, vec3 r, vec3 s) { m.quad(p, q, r, s), m.quad(q, p, s, r); };
    both(at(a, -.06f, ya + .08f), at(b, -.06f, yb + .08f), at(b, .36f, yb + .08f), at(a, .36f, ya + .08f));
    both(at(a, -.06f, ya - .10f), at(b, -.06f, yb - .10f), at(b, -.06f, yb + .08f), at(a, -.06f, ya + .08f));
    both(at(a, .36f, ya - .04f), at(b, .36f, yb - .04f), at(b, .36f, yb + .08f), at(a, .36f, ya + .08f));
    if (!rail) return;
    const vec2 g = c + n * .55f;
    if (const TownClass k = gTown.at(g.x, g.y); Town::low(k) || k == TC_WATER) return;
    m.st = S(0x5c6064, M_METAL, .5f, 0, .5f);
    for (float h : {.55f, 1.02f}) m.cyl(at(a, .55f, ya + h), at(b, .55f, yb + h), .024f, .024f, 6, false);
    for (int i = 0, k = std::max(1, (int)roundf(L / 2.2f)); i < k; i++) {
      const float f = (i + .5f) / k;
      const vec2 p = a + e * f;
      m.cyl(at(p, .55f, lerp(ya, yb, f) - .1f), at(p, .55f, lerp(ya, yb, f) + 1.02f), .026f, .026f, 6, false);
    }
    solid(SOL_BOX, {g.x, 0, g.y}, {L * .5f, 0, .04f}, atan2f(e.y, e.x), std::min(ya, yb) - .1f, (ya + yb) * .5f + 1.04f, (ya + yb) * .5f + 1.04f, SF_METAL, true);
  }
  // Concrete steps down a bank to the water, from p to "to", w wide, with a rail on the right as one goes down. They lie on the slope, which is what feet stand on.
  void riverSteps(vec2 p, const TownLook &k, bool fine) {
    const std::vector<float> e = k.nums("to");
    if (e.size() < 2) return;
    const vec2 d = vec2{e[0], e[1]} - p, u = norm(d);
    const float L = len(d), hw = k.num("w", 2) * .5f, yaw = atan2f(u.y, u.x);
    const int n = std::max(2, (int)(L / (fine ? .34f : 1.4f)));
    const auto up = [&](float s) { return gTown.lift(p.x + u.x * s, p.y + u.y * s) + CURB; };
    MB m = mb();
    m.st = S(0xa8a498, M_STONE, .88f, 0, .5f);
    for (int i = 0; i < n; i++) {
      const float s0 = L * i / n, s1 = L * (i + 1) / n, y = std::max(up(s0), up(s1)) + .02f;
      m.X = mAt({p.x + u.x * (s0 + s1) * .5f, y, p.y + u.y * (s0 + s1) * .5f}, yaw);
      m.bbox({-(s1 - s0) * .5f - .01f, -.45f, -hw}, {(s1 - s0) * .5f + .01f, 0, hw}, 4);
    }
    m.X = mat4();
    const int q = std::max(1, (int)(L / 2.4f));
    for (int i = 0; i < q; i++) {
      const auto at = [&](int i) { const float s = L * i / q; return vec3{p.x + u.x * s - u.y * (hw - .08f), up(s), p.y + u.y * s + u.x * (hw - .08f)}; };
      handrail(mat4(), at(i), at(i + 1), .95f, S(0x5c6064, M_METAL, .5f, 0, .5f));
    }
  }
  void culvert(vec2 a, vec2 b, bool fine) {
    const vec2 d = norm(b - a), c = (a + b) * .5f;
    const float L = len(b - a), w = gTown.waterAt(c.x, c.y), top = std::max(gTown.plain(a.x, a.y), gTown.plain(b.x, b.y)) + CURB + .10f, foot = w - 1, yaw = atan2f(d.y, d.x), r = std::min({L * .3f, .8f, (top - w) * .42f + .1f});
    MB m = mb();
    m.X = mAt({c.x, 0, c.y}, yaw);  // x along the wall, the pipe towards -z
    m.st = S(0xa8a499, M_STONE, .9f, 0, .5f);
    m.bbox({-L * .5f - .1f, foot, -.14f}, {L * .5f + .1f, top, .14f});
    if (fine) solid(SOL_BOX, {c.x, 0, c.y}, {L * .5f + .1f, 0, .14f}, yaw, foot, top - .1f, top - .1f, SF_CONCRETE);
    if (r < .15f) return;
    if (L > 3.4f) {  // boxes side by side
      for (int i = 0, n = std::max(1, (int)(L / 3.2f)); i < n; i++) {
        const float x = L * ((i + .5f) / n - .5f), h = L / n * .5f - .22f, high = std::max(w + .2f, std::min(top - .5f, w + std::min(2.2f, h * 1.3f)));  // wider than high, however deep it lies
        m.st = S(0x0c0c0d, M_PLAIN, .95f);
        m.quad({x + h, w - .4f, -.146f}, {x - h, w - .4f, -.146f}, {x - h, high, -.146f}, {x + h, high, -.146f});
      }
      return;
    }
    const float y = w + r * .45f;
    const int n = fine ? 16 : 8;
    for (int ring = 0; ring < 2; ring++) {
      m.st = ring ? S(0x0c0c0d, M_PLAIN, .95f) : S(0x7c7a72, M_STONE, .9f, 0, .5f);
      const float R_ = ring ? r : r + .09f, z = -.145f - ring * .006f;
      for (int i = 0; i < n; i++) {
        const float g = TAU * i / n, h = TAU * (i + 1) / n;
        m.quad({cosf(h) * R_, y + sinf(h) * R_, z}, {cosf(g) * R_, y + sinf(g) * R_, z}, {0, y, z}, {0, y, z});
      }
    }
  }
  // The ledge on the river side returns into the abutment under the walk.
  void bowSteps(const TownFlight &s, bool fine) {
    const float foot = gTown.waterAt(s.head.x, s.head.y) - 1.8f, R = s.half;
    MB m = mb();
    m.X = mAt({s.head.x, 0, s.head.y}, atan2f(s.along.y, s.along.x));
    const auto height = [&](float z) {
      const vec2 p = s.head + s.down * z;
      return gTown.plain(p.x, p.y) + CURB - s.fall * sat(z / s.run);
    };
    const auto stone = [&](float lo, float hi, float a, float b, float y, bool wall) {
      m.st = S(wall ? 0x6c665c : 0x797267, M_STONE, .9f, 0, .55f);
      m.bbox({lo, foot, a}, {hi, y - .06f, b}, 4);
      m.st = S(wall ? 0x948c7e : 0x867e71, M_STONE, .88f, 0, .48f);
      m.bbox({lo - .018f, y - .064f, a}, {hi + .018f, y, b + .016f}, 0);
      if (wall && fine) solidIn(m.X, {lo, foot, a}, {hi, y, b}, SF_CONCRETE);
    };
    stone(-R - 4.8f, R + .88f, -1.88f, .015f, height(0) - .135f, false);
    const int n = 3 * (int)ceilf(s.fall / .6f);
    for (int j = 0; j < n; j++) {
      const float a = s.run * j / n, y = height(a) + .045f;
      stone(-R, R, a, s.run * (j + 1) / n, y, false);
      if (j % 3) continue;
      const float b = s.run * (j + 3) / n;
      stone(-R - 1.25f, -R, a, b, y + .26f, true);
      stone(R, R + 1.18f, a, b, y + .26f, true);
    }
    if (fine) for (float x : {-R, R}) handrail(m.X, {x, height(0), 0}, {x, height(s.run), s.run}, 1.12f, S(0x284e40, M_METAL, .65f));
  }
  void townLand(const TownTile &t, bool fine) {
    Mark from = mark();
    MB m = mb();
    const auto &ids = gTown.roadsIn[(size_t)gTown.iz(t.z0 + 1) * gTown.nx + gTown.ix(t.x0 + 1)];
    bool wet[32 * 32] = {};  // water, or a bank that goes down to it
    const auto pits = playPits(t);
    const auto bows = bowsAt(t);
    const auto iron = [&](vec2 p) {
      return std::any_of(bows.begin(), bows.end(), [&](const Bow &w) { return w.spans(p); });
    };
    auto lay = [&](const TownLayer &l) {
      m.st = townGround(l.stone ? TC_GRAVEL : l.k);
      const float y = townY(l.k);
      if (l.k == TC_SOFFIT && !bows.empty()) {
        // Keep the paved surface and its heights. The iron bridge carries it on
        // shallow floor beams. Other crossings in the same tile keep their slab.
        for (size_t i = 0; i + 2 < l.i.size(); i += 3) {
          const vec2 centre = (l.v[l.i[i]] + l.v[l.i[i + 1]] + l.v[l.i[i + 2]]) * (1.f / 3);
          const bool thin = iron(centre);
          m.st = thin ? S(0x354039, M_METAL, .74f) : townGround(l.k);
          for (int j = 0; j < 3; j++) {
            const vec2 a = l.v[l.i[i + j]];
            mesh.i.push_back(m.vert({a.x, thin ? -.13f : y, a.y}, {0, -1, 0}, a));
          }
        }
        return;
      }
      if (l.k == TC_PAVED && l.dip.empty()) {  // triangle by triangle: a yard or a plaza
        const Finish usual = m.st;
        std::vector<vec2> circle;
        for (int id : ids) {
          const auto &r = gTown.road[id];
          if (r.ring() && r.rank <= 2)
            for (auto &q : r.p) circle.push_back({q.x, q.z});
        }
        for (size_t i = 0; i + 2 < l.i.size(); i += 3) {
          const vec2 a = l.v[l.i[i]], b = l.v[l.i[i + 1]], c = l.v[l.i[i + 2]];
          Finish f = usual;
          const vec2 p = (a + b + c) * (1 / 3.f);
          if (std::any_of(circle.begin(), circle.end(), [&](vec2 q) { return len(q - p) < 19; }))
            f = S(0xad8878, M_STONE, .89f, 0, .5f);  // coloured concrete on the truck apron and splitter islands
          else yardAt(p, f);
          m.st = f;
          for (int e = 0; e < 3; e++) {
            const uint32_t k = l.i[i + e];
            mesh.i.push_back(m.vert({l.v[k].x, l.up.empty() ? y : l.up[k] * CURB / 255, l.v[k].y}, {0, 1, 0}, l.v[k]));
          }
        }
        return;
      }
      if (!l.dip.empty() && l.k != TC_WATER) return bankLand(l);
      if (l.k == TC_PATH && !t.edge[2].empty() && !Waters::bog(t)) {
        for (size_t i = 0; i + 2 < l.i.size(); i += 3) {
          const vec2 c = (l.v[l.i[i]] + l.v[l.i[i + 1]] + l.v[l.i[i + 2]]) * (1 / 3.f);
          bool over = false;
          t.hit(c.x, c.y, nullptr, nullptr, &over);
          m.st = over ? S(0x8a7a64, M_WOOD, .85f) : townGround(TC_PATH);
          for (int e = 0; e < 3; e++) mesh.i.push_back(m.vert({l.v[l.i[i + e]].x, y, l.v[l.i[i + e]].y}, {0, 1, 0}, l.v[l.i[i + e]]));
        }
        return;
      }
      const uint32_t i0 = (uint32_t)mesh.v.size();
      const bool peat = l.k == TC_PATH && Waters::bog(t);  // no gravel under a boardwalk
      const auto soft = [&](vec2 v) {  // chips or sand of a playground
        for (auto &q : pits)
          if (!q.wood && inSoft(q, v)) return q.f;
        return townGround(TC_SAND);
      };
      const auto floor = [&](vec2 v) {  // of a wood somebody has looked at
        for (auto &q : pits)
          if (q.wood && inSoft(q, v)) return q.f;
        return townGround(TC_WOOD);
      };
      if (fine && (l.k == TC_WALK || l.k == TC_APRON)) {  // each triangle for itself: it knows which way its street runs, for the joints between the flags
        for (size_t i = 0; i + 2 < l.i.size(); i += 3) {
          const vec2 c = (l.v[l.i[i]] + l.v[l.i[i + 1]] + l.v[l.i[i + 2]]) * (1 / 3.f);
          float best = 20, turn = 0;
          for (int id : ids) {
            const TownRoad &r = gTown.road[id];
            if (r.tunnel()) continue;
            for (size_t k = 0; k + 1 < r.p.size(); k++) {
              const vec2 a{r.p[k].x, r.p[k].z}, e = vec2{r.p[k + 1].x, r.p[k + 1].z} - a, w = c - a;
              if (const float d = len(w - e * clampf(dot(w, e) / std::max(.01f, dot(e, e)), 0, 1)) - r.hw; d < best) best = d, turn = atan2f(e.y, e.x);
            }
          }
          turn = fmodf(turn + TAU, PI / 2) / (PI / 2);
          m.st.emis = clampf(turn, 1 / 255.f, 1);
          vec3 p[3];
          for (int k = 0; k < 3; k++) {
            const uint32_t q = l.i[i + k];
            p[k] = {l.v[q].x, l.up.empty() ? y : l.up[q] * CURB / 255, l.v[q].y};
          }
          const vec3 normal = norm(cross(p[1] - p[0], p[2] - p[0]));
          for (int k = 0; k < 3; k++) mesh.i.push_back(m.vert(p[k], normal, l.v[l.i[i + k]]));
        }
        return;
      }
      for (size_t i = 0; i < l.v.size(); i++) m.st = l.k == TC_ROAD ? townAsphalt(townWorn(ids, l.v[i])) : l.k == TC_SAND ? soft(l.v[i]) : l.k == TC_WOOD && !pits.empty() ? floor(l.v[i]) : peat ? townGround(Waters::offWalk(l.v[i]) < 4 ? TC_WOOD : l.k) : m.st, m.vert({l.v[i].x, l.up.empty() ? y : l.up[i] * CURB / 255, l.v[i].y}, {0, l.k == TC_SOFFIT ? -1.f : 1.f, 0}, l.v[i] * (l.k == TC_SETT ? 2.6f : 1.f));
      for (uint32_t i : l.i) mesh.i.push_back(i0 + i);
    };
    for (auto &l : t.layer)
      if (l.k == TC_WATER) {
        const size_t v = mesh.v.size();
        lay(l);
        for (size_t i = 0; i < l.dip.size(); i++) mesh.v[v + i].m[1] = MB::b8(clampf(l.dip[i] * .01f, 0, 2) * .5f);  // how deep, in place of roughness, which is blended between corners: the shader shows the bed in the shallows, and ice there first
      }
    drape(from, true);
    from = mark();
    for (auto &l : t.layer)
      if (l.k != TC_WATER) lay(l);
    for (int c = 0; c < 32 * 32; c++)
      for (uint32_t q : t.bin[c]) wet[c] |= t.layer[q >> 24].k == TC_WATER || !t.layer[q >> 24].dip.empty();
    m.st = S(0x46443e, M_PLAIN, .95f);  // under it all: hides hairlines where two outlines were rounded differently
    for (int b = 0; b < 32; b++)
      for (int a = 0, e; a < 32; a = e + 1) {
        for (e = a; e < 32 && !wet[b * 32 + e]; e++) {
        }
        if (e > a) m.quad({t.x0 + a * 8, -.05f, t.z0 + b * 8 + 8}, {t.x0 + e * 8, -.05f, t.z0 + b * 8 + 8}, {t.x0 + e * 8, -.05f, t.z0 + b * 8}, {t.x0 + a * 8, -.05f, t.z0 + b * 8});
      }
    auto wall = [&](vec4 e, float y0, float y1, float out) {  // both faces, so the way it was drawn does not matter
      const vec2 d = norm(vec2{e.z - e.x, e.w - e.y});
      const vec3 o{d.y * out, 0, -d.x * out};
      m.quad(vec3{e.x, y0, e.y} + o, vec3{e.z, y0, e.w} + o, {e.z, y1, e.w}, {e.x, y1, e.y});
      m.quad(vec3{e.z, y0, e.w} + o, vec3{e.x, y0, e.y} + o, {e.x, y1, e.y}, {e.z, y1, e.w});
    };
    if (fine) {
      townKerbs(t);
      townCrossings(t);
    }
    std::vector<uint8_t> ditch(t.edge[2].size());  // a pipe under the road for a ditch: no walls. Two blocks a metre long at the edge of the asphalt only wreck cars
    for (size_t i = 0, k; i < ditch.size(); i = k) {
      const auto rim = [&](float x, float z) { return std::min({x - t.x0, t.x0 + Town::T - x, z - t.z0, t.z0 + Town::T - z}) < .3f; };  // goes on in the next tile
      const auto &E = t.edge[2];
      float run = len(vec2{E[i].z - E[i].x, E[i].w - E[i].y});
      for (k = i + 1; k < E.size() && E[k].x == E[k - 1].z && E[k].y == E[k - 1].w; k++) run += len(vec2{E[k].z - E[k].x, E[k].w - E[k].y});
      if (run < 3 && !rim(E[i].x, E[i].y) && !rim(E[k - 1].z, E[k - 1].w)) std::fill(ditch.begin() + i, ditch.begin() + k, 1);
    }
    std::vector<vec4> plank;
    for (size_t at_ = 0; at_ < ditch.size(); at_++) {
      const vec4 e = t.edge[2][at_];
      const vec2 a{e.x, e.y}, b{e.z, e.w}, u = norm(b - a), in = (a + b) * .5f + vec2{-u.y, u.x} * .25f;
      if (iron((a + b) * .5f)) {
        m.st = S(0x334e41, M_METAL, .66f);
        wall(e, -.13f, CURB, 0);
        continue;  // the truss carries its own railing and footway
      }
      if (t.hit(in.x, in.y) == TC_PATH) {  // a path over a creek: planks on two beams, and a rail
        plank.push_back(e), ditch[at_] = 2;
        continue;
      }
      if (ditch[at_]) continue;
      if (const vec2 c = (a + b) * .5f; len(b - a) > 1 && gTown.plain(c.x, c.y) - gTown.waterAt(c.x, c.y) < 1.5f) ditch[at_] = 3;  // too low to pass under: a box
      m.st = S(0xa09c92, M_STONE, .85f, 0, .5f);
      wall(e, -1.1f, CURB, 0);
      const float L = len(b - a);
      if (L < .5f || Waters::onDam((a + b) * .5f)) continue;
      if (L < 3 && std::min({a.x - gTown.x0, gTown.x1 - a.x, a.y - gTown.z0, gTown.z1 - a.y}) < 60) continue;  // a ditch under the last stretch of a road: two blocks at the kerb look like the end of a bridge
      bool open = false;  // where people walk onto an iron bridge
      for (auto &w : bows)
        for (float f = 0; f <= L && !open; f += .4f) open = w.walk(a + u * f);
      const int parts = open ? (int)ceilf(L / .5f) : 1;
      for (int o = 0; o < parts; o++) {  // parapet
        const vec2 a0 = a + (b - a) * ((float)o / parts), b0 = a + (b - a) * ((o + 1.f) / parts), mid = (a0 + b0) * .5f;
        bool gap = false;
        for (auto &w : bows) gap |= w.walk(mid);
        if (gap) continue;
        const float yaw = atan2f(b.y - a.y, b.x - a.x), l = L / parts;
        MB q = mb();
        q.X = mAt({mid.x, .55f + CURB, mid.y}, yaw);
        q.st = S(0xb4b0a6, M_STONE, .8f, 0, .5f);
        q.box({0, 0, 0}, {l * .5f + .1f, .55f, .16f});
        for (int k = 0, n = fine ? (int)ceilf(l / 5) : 0; k < n; k++) {
          const vec2 q = a0 + (b0 - a0) * ((k + .5f) / n);
          const float y = gTown.lift(q.x, q.y);
          solid(SOL_BOX, {q.x, 0, q.y}, {l * .5f / n + .1f, 0, .16f}, yaw, y - 1.1f, y + 1.1f + CURB, y + 1.1f + CURB, SF_CONCRETE);
        }
      }
    }
    drape(from, false, false, true);
    for (size_t i = 0; i < ditch.size(); i++)
      if (const vec4 e = t.edge[2][i]; ditch[i] == 1 || ditch[i] == 3) culvert({e.x, e.y}, {e.z, e.w}, fine);
    for (vec4 e : plank) {
      const vec2 a{e.x, e.y}, b{e.z, e.w}, u = norm(b - a), n{-u.y, u.x};
      const float ya = gTown.plain(a.x, a.y) + CURB, yb = gTown.plain(b.x, b.y) + CURB, L = len(b - a);
      const auto P = [&](vec2 p, float o, float y) { return vec3{p.x + n.x * o, y, p.y + n.y * o}; };
      m.st = S(0x5e5040, M_WOOD, .9f);
      for (float o : {0.f, .12f}) m.quad(P(a, o, ya - .34f), P(b, o, yb - .34f), P(b, o, yb + .02f), P(a, o, ya + .02f)), m.quad(P(b, o, yb - .34f), P(a, o, ya - .34f), P(a, o, ya + .02f), P(b, o, yb + .02f));
      if (L < 1.2f) continue;
      if (const vec2 c = (a + b) * .5f; gTown.wet(c.x, c.y) && fmodf(fabsf(floorf(c.x * .4f) + floorf(c.y * .4f)), 4) < 1) {  // a post under a long one here and there
        const float y = gTown.plain(c.x, c.y);
        if (y - gTown.waterAt(c.x, c.y) > .9f) m.st = S(0x8c887c, M_STONE, .9f, 0, .5f), m.cyl(P(c, .25f, gTown.waterAt(c.x, c.y) - 3), P(c, .25f, y - .3f), .2f, .2f, 8, false);
      }
      const bool keep = farView;
      farView = !fine;
      handrail(mat4(), P(a, .08f, ya), P(b, .08f, yb), 1.05f, S(0x7a6a54, M_WOOD, .85f));
      farView = keep;
    }
    for (vec4 e : t.edge[4]) culvert({e.x, e.y}, {e.z, e.w}, fine);
    if (fine) bankSide(t);
    ovalRubber(from.v);
    for (const auto &s : gTown.flights)
      if (s.head.x >= t.x0 && s.head.x < t.x0 + Town::T && s.head.y >= t.z0 && s.head.y < t.z0 + Town::T) bowSteps(s, fine);
    for (int k : {1, 3}) {  // from the bed up to the land, or to the deck that rests there
      for (size_t j = 0; j < t.edge[k].size(); j++) {
        const vec4 e = t.edge[k][j];
        const vec2 A{e.x, e.y}, d = vec2{e.z, e.w} - A, brim = k == 1 && j < t.brim.size() ? t.brim[j] : vec2{0, 0};
        const bool built = brim.x < 0;
        const vec2 mid = A + d * .5f;
        const bool wing = k == 1 && std::any_of(t.edge[4].begin(), t.edge[4].end(), [&](vec4 q) { return len(vec2{q.x + q.z, q.y + q.w} * .5f - mid) < 7; });  // beside the mouth of a pipe
        m.st = k == 3 || wing ? S(0xa8a49a, M_STONE, .85f, 0, .5f) : built ? S(0x9d998c, M_STONE, .88f, 0, .5f) : S(0x5e5c44, M_ROCK, .95f);
        if (built && fine) quayTop(A, A + d, brim.x < -.015f);
        townPieces(A, {e.z, e.w}, [&](vec2 a, vec2 b) {
          const auto top = [&](vec2 q) { return gTown.plain(q.x, q.y) + (k == 1 ? CURB : iron(q) ? -.06f : -.1f) - lerp(brim.x, brim.y, len(q - A) / std::max(.01f, len(d))); };
          const float a0 = gTown.waterAt(a.x, a.y) - 2, b0 = gTown.waterAt(b.x, b.y) - 2, a1 = top(a), b1 = top(b);
          m.quad({a.x, a0, a.y}, {b.x, b0, b.y}, {b.x, b1, b.y}, {a.x, a1, a.y});
          m.quad({b.x, b0, b.y}, {a.x, a0, a.y}, {a.x, a1, a.y}, {b.x, b1, b.y});
        });
      }
    }
  }
  // Kerbs. Along a street a concrete gutter lies before them, their edge is rounded and their top shows; none of it is more than looks, feet and wheels meet the
  // same step as ever. Beside a parking lot, a drive or a country road there is the bare face only.
  void townKerbs(const TownTile &t) {
    MB m = mb();
    struct Kerb {
      vec2 a, b, n;  // n: towards the street, 0 where there is none
      float up[2];
      TownClass land;
    };
    std::vector<Kerb> k;
    std::unordered_map<uint64_t, std::vector<int>> at;
    auto key = [&](vec2 p) { return (uint64_t)(uint32_t)lrintf((p.x - t.x0) * 64) << 32 | (uint32_t)lrintf((p.y - t.z0) * 64); };
    for (vec4 e : t.edge[0]) {
      const vec2 a{e.x, e.y}, b{e.z, e.w}, d = norm(b - a), n{-d.y, d.x}, c = (a + b) * .5f;
      Kerb q{a, b, {0, 0}, {CURB, CURB}, TC_ROAD};
      bool bank = false;
      for (int i = 0; i < 2; i++)
        for (float s : {-.08f, .08f}) {
          const vec2 p = (i ? b - d * .1f : a + d * .1f) + n * s;
          float y = CURB;
          if (t.hit(p.x, p.y, &y) == TC_BANK) q.up[i] = y, bank = true;  // beside the slope along a country road it grows with the slope
        }
      if (len(b - a) > .05f)
        for (float s : {-1.f, 1.f}) {
          const TownClass road = (TownClass)t.hit(c.x + n.x * s * .16f, c.y + n.y * s * .16f), land = (TownClass)t.hit(c.x - n.x * s * .16f, c.y - n.y * s * .16f);
          if (!bank && road == TC_ROAD && !Town::low(land) && land != TC_WATER && land != TC_HARD && land != TC_N) q.land = land, q.n = n * s;
        }
      if (q.n.x || q.n.y) at[key(a)].push_back((int)k.size()), at[key(b)].push_back((int)k.size());
      k.push_back(q);
    }
    // Sides of triangles that no other one shares: the outer edge of a gravel shoulder, and islands near one, whose kerbs the pack leaves out
    bool gravel = false;
    for (auto &l : t.layer) gravel |= l.k == TC_GRAVEL;
    const size_t given = k.size();
    for (auto &l : t.layer) {
      const bool apron = l.k == TC_APRON && !l.up.empty();
      if (!apron && l.k != TC_GRAVEL && (l.k != TC_ROAD || !gravel)) continue;
      std::unordered_map<uint64_t, int> side;
      auto two = [](uint32_t a, uint32_t b) { return (uint64_t)std::min(a, b) << 32 | std::max(a, b); };
      for (size_t i = 0; i + 2 < l.i.size(); i += 3)
        for (int c = 0; c < 3; c++) side[two(l.i[i + c], l.i[i + (c + 1) % 3])]++;
      for (size_t i = 0; i + 2 < l.i.size(); i += 3)
        for (int c = 0; c < 3; c++) {
          const uint32_t u = l.i[i + c], v = l.i[i + (c + 1) % 3];
          if (side[two(u, v)] > 1) continue;
          const vec2 a = l.v[u], b = l.v[v], w = l.v[l.i[i + (c + 2) % 3]], h = (a + b) * .5f;
          if (len(b - a) < .05f) continue;
          vec2 n = norm(vec2{-(b - a).y, (b - a).x});
          if (dot(w - a, n) < 0) n = n * -1.f;
          const TownClass out = (TownClass)t.hit(h.x - n.x * .1f, h.y - n.y * .1f);
          if (apron) {
            // The stones taper down on each side of a curb cut.
            if ((out == TC_ROAD || out == TC_SETT) && (l.up[u] || l.up[v]))
              k.push_back({a, b, {}, {l.up[u] * CURB / 255, l.up[v] * CURB / 255}, TC_ROAD});
            continue;
          }
          const bool stone = l.k == TC_ROAD;
          if (out != TC_GRASS && out != TC_YARD && out != (stone ? TC_PAVED : TC_BANK)) continue;
          if (stone) {
            bool had = false;
            for (size_t j = 0; j < given && !had; j++) {
              const vec2 d = k[j].b - k[j].a, w = h - k[j].a;
              had = len(w - d * clampf(dot(w, d) / std::max(1e-4f, dot(d, d)), 0, 1)) < .12f;
            }
            if (had) continue;
          }
          at[key(a)].push_back((int)k.size()), at[key(b)].push_back((int)k.size());
          k.push_back({a, b, n, {CURB, CURB}, stone ? out : TC_BANK});
        }
    }
    const Finish face = S(0x99958b, M_STONE, .85f, 0, .9f);
    for (size_t i = 0; i < k.size(); i++) {
      const Kerb &q = k[i];
      m.st = face;
      if (q.land == TC_ROAD && len(q.b - q.a) > .05f) {  // a garden comes down to the drive beside it, without a kerb
        const vec2 d = norm(q.b - q.a), n{-d.y, d.x}, c = (q.a + q.b) * .5f;
        for (float s : {1.f, -1.f}) {
          const vec2 lo = c + n * (s * .16f), hi = c - n * (s * .16f);
          if (t.hit(lo.x, lo.y) != TC_LOT || t.hit(hi.x, hi.y) != TC_YARD) continue;
          const vec2 a = q.a - d * .04f, b = q.b + d * .04f;
          m.st = townGround(TC_YARD);
          const float off[] = {-.08f, .015f, .07f, .21f}, y[] = {CURB + .004f, CURB + .002f, CURB * .78f, .016f};  // over the top of the kerb first: its face must not show
          for (int j = 0; j < 3; j++) groundQuad(m, a + n * (s * off[j]), b + n * (s * off[j]), b + n * (s * off[j + 1]), a + n * (s * off[j + 1]), y[j], y[j + 1], true);
          m.st = face;
        }
      }
      for (float s : {0.f, 1.f}) {
        const vec3 A{s ? q.b.x : q.a.x, -.02f, s ? q.b.y : q.a.y}, B{s ? q.a.x : q.b.x, -.02f, s ? q.a.y : q.b.y};
        if (q.land == TC_ROAD) m.quad(A, B, {B.x, q.up[s ? 0 : 1], B.z}, {A.x, q.up[s ? 1 : 0], A.z});
      }
      if (q.land == TC_ROAD) continue;
      vec2 out[2];  // mitred with the next one round a corner
      for (int e = 0; e < 2; e++) {
        out[e] = q.n;
        for (int o : at[key(e ? q.b : q.a)])
          if (o != (int)i && (k[o].land == TC_BANK) == (q.land == TC_BANK))
            if (const vec2 h = q.n + k[o].n; dot(h, h) > .5f) out[e] = h * (1 / std::max(.5f, dot(h, q.n)));
      }
      const float L = len(q.b - q.a), s0 = dot(q.a, norm(q.b - q.a));
      auto strip = [&](float o0, float y0, float o1, float y1, float v0, float v1) {  // from o0 to o1 metres into the street
        const auto P = [&](int e, float o, float y) { const vec2 c = (e ? q.b : q.a) + out[e] * o; return vec3{c.x, y, c.y}; };
        const vec3 p[4] = {P(0, o0, y0), P(1, o0, y0), P(1, o1, y1), P(0, o1, y1)};
        const vec2 uv[4] = {{s0, v0}, {s0 + L, v0}, {s0 + L, v1}, {s0, v1}};
        vec3 u = norm(cross(p[1] - p[0], p[3] - p[0]));
        const bool turn = u.y > 0;
        if (!turn) u = u * -1.f;
        const uint32_t i0 = m.vert(p[0], u, uv[0]);
        for (int c = 1; c < 4; c++) m.vert(p[c], u, uv[c]);
        for (int c : turn ? std::initializer_list<int>{0, 1, 2, 0, 2, 3} : std::initializer_list<int>{0, 2, 1, 0, 3, 2}) mesh.i.push_back(i0 + c);
      };
      if (q.land == TC_BANK) {  // grass creeps over the outer edge of the stones
        m.st = townGround(TC_GRAVEL), m.st.param = .8f;
        strip(0, .004f, .75f, .004f, 0, 1);
        continue;
      }
      const vec3 a0{q.a.x + out[0].x * .04f, 0, q.a.y + out[0].y * .04f}, b0{q.b.x + out[1].x * .04f, 0, q.b.y + out[1].y * .04f}, lo{0, -.02f, 0}, hi{0, CURB - .035f, 0};
      m.quad(a0 + lo, b0 + lo, b0 + hi, a0 + hi), m.quad(b0 + lo, a0 + lo, a0 + hi, b0 + hi);
      strip(.04f, CURB - .035f, 0, CURB + .006f, 0, .05f);  // the round of it, four centimetres into the street: the grass lies as high as the kerb and would show through
      strip(0, CURB + .006f, -.15f, CURB + .006f, .05f, .20f);
      m.st = S(0x8f8b80, M_STONE, .85f, 0, .95f);
      strip(.30f, .006f, 0, .006f, 0, .30f);
      if (L > 1.2f && (((int)floorf(q.a.x * 3) * 31 + (int)floorf(q.a.y * 3) * 17) % 97 + 97) % 97 < std::min(60.f, L * 2.2f)) {  // where the rain runs off
        const vec2 u = (q.b - q.a) * (1 / L), c = (q.a + q.b) * .5f;
        const float yaw = atan2f(u.y, u.x);
        MB g = mb();
        g.X = mAt({c.x + q.n.x * .16f, .006f, c.y + q.n.y * .16f}, yaw);
        g.st = S(0x17171a, M_PLAIN, .9f);
        g.quad({-.31f, .003f, .145f}, {.31f, .003f, .145f}, {.31f, .003f, -.145f}, {-.31f, .003f, -.145f});
        g.st = S(0x4e4a45, M_PLAIN, .6f);
        for (int b = 0; b <= 7; b++) {
          const float x = -.30f + b * .6f / 7;
          g.quad({x - .017f, .006f, .15f}, {x + .017f, .006f, .15f}, {x + .017f, .006f, -.15f}, {x - .017f, .006f, -.15f});
        }
        for (float z : {-.14f, .14f}) g.quad({-.32f, .006f, z + .018f}, {.32f, .006f, z + .018f}, {.32f, .006f, z - .018f}, {-.32f, .006f, z - .018f});
      }
      if (q.land == TC_GRASS || q.land == TC_YARD) {
        m.st = townGround(q.land), m.st.param = .3f;
        strip(-.15f, CURB + .003f, -.60f, CURB + .003f, 0, 1);
      }
    }
  }
  static int townClip(vec3 *p, const vec2 *face, bool &whole) {
    vec3 out[12];
    int n = 4;
    for (int k = 0; k < 3 && n >= 3; k++) {
      const vec2 u = face[k], v = face[(k + 1) % 3] - u;
      const auto side = [&](vec3 w) { return v.x * (w.z - u.y) - v.y * (w.x - u.x); };
      int count = 0;
      for (int h = 0; h < n; h++) {
        const vec3 A = p[h], B = p[(h + 1) % n];
        const float s = side(A), e = side(B);
        if (s <= 0) out[count++] = A;
        else whole = false;
        if ((s < 0 && e > 0) || (s > 0 && e < 0)) out[count++] = lerp(A, B, s / (s - e));
      }
      n = count;
      std::copy(out, out + n, p);
    }
    return n;
  }
  // Clip a mark to the actual asphalt, including the gaps in a median.
  static bool townPaint(MB &m, vec3 a, vec3 b, vec3 c, vec3 d, bool lot = false) {
    const float x0 = std::min({a.x, b.x, c.x, d.x}), x1 = std::max({a.x, b.x, c.x, d.x});
    const float z0 = std::min({a.z, b.z, c.z, d.z}), z1 = std::max({a.z, b.z, c.z, d.z});
    const float area = cross(c - a, d - b).y;
    const size_t firstV = m.out->v.size(), firstI = m.out->i.size();
    bool level = a.y == b.y && b.y == c.y && c.y == d.y;
    float painted = 0;
    for (int j = gTown.iz(z0); j <= gTown.iz(z1); j++)
      for (int i = gTown.ix(x0); i <= gTown.ix(x1); i++) {
        const TownTile &t = gTown.get(i, j);
        const auto cell = [](float x) { return std::max(0, std::min(31, (int)(x / 8))); };
        const int left = cell(x0 - t.x0), right = cell(x1 - t.x0), top = cell(z0 - t.z0), bottom = cell(z1 - t.z0);
        const bool single = left == right && top == bottom;
        std::vector<uint32_t> parts;
        if (!single) {
          for (int z = top; z <= bottom; z++)
            for (int x = left; x <= right; x++) {
              const auto &v = t.bin[z * 32 + x];
              parts.insert(parts.end(), v.begin(), v.end());
            }
          std::sort(parts.begin(), parts.end());
          parts.erase(std::unique(parts.begin(), parts.end()), parts.end());
        }
        for (uint32_t q : single ? t.bin[top * 32 + left] : parts) {
          const TownLayer &l = t.layer[q >> 24];
          if (lot ? l.k != TC_LOT : l.k != TC_ROAD && l.k != TC_SETT && l.k != TC_DECK) continue;
          const uint32_t *ix = &l.i[(q & 0xffffff) * 3];
          vec3 p[12] = {a, b, c, d};
          const vec2 face[] = {l.v[ix[0]], l.v[ix[1]], l.v[ix[2]]};
          bool whole = true;
          const int n = townClip(p, face, whole);
          if (whole && l.up.empty()) return m.quad(a, b, c, d), true;
          if (n < 3) continue;
          if (!l.up.empty()) {  // The lot can slope up from the road.
            level = false;
            const auto at = [&](int i) { return vec3{face[i].x, l.up[ix[i]] * CURB / 255, face[i].y}; };
            const vec3 o = at(0), normal = cross(at(1) - o, at(2) - o);
            if (normal.y < .0001f) continue;
            for (int k = 0; k < n; k++) p[k].y += o.y - dot(flat(p[k] - o), normal) / normal.y;
          }
          const uint32_t first = (uint32_t)m.out->v.size();
          for (int k = 0; k < n; k++) m.vert(p[k], {0, 1, 0}, {p[k].x, p[k].z});
          for (int k = 2; k < n; k++) {
            painted += cross(p[k - 1] - p[0], p[k] - p[0]).y;
            m.tri(first, first + k - 1, first + k);
          }
        }
      }
    // Keep a short, flat stripe in one piece when the asphalt covers it all.
    if (level && area > .001f && x1 - x0 < 4.2f && z1 - z0 < 4.2f && m.out->v.size() > firstV + 4 &&
        fabsf(painted - area) < std::min(.001f, area * .001f)) {
      m.out->v.resize(firstV);
      m.out->i.resize(firstI);
      m.quad(a, b, c, d);
    }
    return fabsf(painted) >= fabsf(area) * .99f;
  }
  static bool mappedCrossing(vec2 p, vec2 across) {
    for (auto &q : gTown.rampsAt(p.x, p.y)) {
      const vec2 v = q.b - q.a;
      if (fabsf(dot(norm(v), across)) < .8f) continue;
      if (len(p - q.a - v * clampf(dot(p - q.a, v) / dot(v, v), 0, 1)) < 8) return true;
    }
    return false;
  }
  // The rails follow the walk. The rungs follow the traffic crossing it.
  static float townRungs(vec2 mid, vec2 along, vec2 side, float half) {
    float best = 1e9f, slope = 0;
    for (int id : gTown.roadsIn[(size_t)gTown.iz(mid.y) * gTown.nx + gTown.ix(mid.x)]) {
      const TownRoad &r = gTown.road[id];
      if (r.tunnel() || r.atop) continue;
      for (size_t k = 1; k < r.p.size(); k++) {
        const vec2 p{r.p[k - 1].x, r.p[k - 1].z}, v = vec2{r.p[k].x, r.p[k].z} - p;
        const float across = dot(v, side);
        if (fabsf(across) < .01f || fabsf(across) < .55f * len(v)) continue;
        const float t = dot(mid - p, side) / across;
        if (t < 0 || t > 1 || lerp(r.p[k - 1].y, r.p[k].y, t) > .6f) continue;
        const float d = fabsf(dot(p + v * t - mid, along));
        if (d > half || d >= best) continue;
        best = d;
        slope = dot(v, along) / across;
      }
    }
    return slope;
  }
  using RoadFaces = std::vector<std::array<vec3, 3>>;
  // Follow the line out to the two kerbs. A paved refuge is not the far sidewalk.
  static void townCrosswalk(MB &m, vec2 mid, vec2 along, float reach, int flags, bool lines, bool guessed = false, const RoadFaces *deck = nullptr) {
    const vec2 side{-along.y, along.x};
    const auto at = [](vec2 p) { return gTown.at(p.x, p.y); };
    const auto kerb = [&](vec2 p, vec2 n, float limit, bool mapped) {
      float d = 0;
      for (float s = 0; s < limit; s += .1f) {
        const TownClass k = at(p + n * s);
        if (d > 0 && (k == TC_WALK || (mapped && (k == TC_PAVED || k == TC_APRON) && s >= limit - 6))) break;
        if (k == TC_ROAD || k == TC_SETT || k == TC_DECK) d = s + .05f;
        if (s > d + 5) break;
      }
      return d;
    };
    float end[2] = {};
    for (int e = 0; e < 2; e++) {
      const vec2 n = along * (e ? 1.f : -1.f);
      // A raised approach can cover a verge or a pair of walks at ground level.
      end[e] = deck ? reach - 4 : kerb(mid, n, reach, !guessed);
      if (deck || !(flags & 2) || !end[e]) continue;
      const vec2 edge = mid + n * end[e];
      for (float off = .04f; off < .85f; off += .05f) {
        const vec2 p = edge + n * (off + .30f);
        // Bed the tactile plate in the actual slope, including curved corners.
        bool ok = true;
        float y[5][3];
        for (int i = 0; i <= 4 && ok; i++)
          for (int j = 0; j <= 2; j++) {
            const vec2 q = p + side * (.4f * i - .8f) - along * (.3f * j - .3f);
            float up = 0;
            const TownClass k = gTown.get(gTown.ix(q.x), gTown.iz(q.y)).at(q.x, q.y, &up);
            ok &= k == TC_WALK || k == TC_PAVED || k == TC_APRON;
            y[i][j] = (k == TC_APRON ? up : CURB) + .009f;
          }
        if (!ok) continue;
        m.X = mAt({p.x, 0, p.y}, atan2f(side.y, side.x));
        for (int i = 0; i < 4; i++)
          for (int j = 0; j < 2; j++) {
            const auto plate = [&](float u, float v, float h = 0.f) {
              const float a = lerp(y[i][j], y[i + 1][j], u), b = lerp(y[i][j + 1], y[i + 1][j + 1], u);
              return vec3{.4f * (i + u) - .8f, lerp(a, b, v) + h, .3f * (j + v) - .3f};
            };
            m.st = S(0x854f3f, M_PLAIN, .85f);
            m.quad(plate(0, 1), plate(1, 1), plate(1, 0), plate(0, 0));
            m.st = S(0x965d4a, M_PLAIN, .7f);
            for (int a = 0; a < 4; a++)
              for (int b = 0; b < 3; b++) {
                const float x = (a + .5f) / 4, z = (b + .5f) / 3;
                m.quad(plate(x - .045f, z + .06f, .006f), plate(x + .045f, z + .06f, .006f),
                       plate(x + .045f, z - .06f, .006f), plate(x - .045f, z - .06f, .006f));
              }
          }
        m.X = mat4();
        break;
      }
    }
    // Campus lanes and parking aisles have no road kerbs. Stay between the mapped ends.
    bool lot = false;
    if (!deck && !guessed && (flags & 1) && !end[0] && !end[1]) {
      const float half = reach - 4;
      int length = 0;
      for (float x = -half + .25f; x < half; x += .5f) {
        length = at(mid + along * x) == TC_LOT ? length + 1 : 0;
        if (length >= 5) {
          lot = true;
          end[0] = end[1] = half;
          break;
        }
      }
    }
    const float span = end[0] + end[1];
    if (!(flags & 1) || span < 2) return;
    if (guessed) {  // Do not invent a crossing from a sidewalk into a field.
      for (float x : {-end[0] - .5f, end[1] + .5f}) {
        bool foot = false;
        for (float z : {-1.f, 0.f, 1.f}) {
          const TownClass k = at(mid + along * x + side * z);
          foot |= k == TC_WALK || k == TC_PATH || k == TC_PAVED || k == TC_APRON;
        }
        if (!foot) return;
      }
    }
    m.st = S(0xd8d8d2, M_PAINT, .7f);
    const auto stripe = [&](vec3 a, vec3 b, vec3 c, vec3 d) {
      if (!deck) {
        townPaint(m, a, b, c, d, lot);
        return;
      }
      for (auto &f : *deck) {
        const vec2 face[] = {{f[0].x, f[0].z}, {f[1].x, f[1].z}, {f[2].x, f[2].z}};
        vec3 p[12] = {a, b, c, d};
        bool whole = true;
        const int n = townClip(p, face, whole);
        if (n < 3) continue;
        const vec3 normal = cross(f[1] - f[0], f[2] - f[0]);
        if (normal.y < .0001f) continue;
        const uint32_t first = (uint32_t)m.out->v.size();
        for (int k = 0; k < n; k++) {
          p[k].y += f[0].y - dot(flat(p[k] - f[0]), normal) / normal.y;
          m.vert(p[k], norm(normal), {p[k].x, p[k].z});
        }
        for (int k = 2; k < n; k++) m.tri(first, first + k - 1, first + k);
      }
    };
    const auto paint = [&](float offset, float w) {
      float back = end[0], ahead = end[1];
      // The shorter crossing keeps its band. Compare uncut lengths and break ties by position.
      for (const auto &q : gTown.rampsAt(mid.x, mid.y)) {
        if (!(q.flags & 1)) continue;
        const vec2 p = (q.a + q.b) * .5f, x = norm(q.b - q.a), y{-x.y, x.x};
        const float limit = len(q.b - q.a) * .5f + 4;
        if (fabsf(dot(along, x)) > .8f || len(p - mid) > reach + limit + 3) continue;
        const float a = kerb(p, x * -1, limit, true), b = kerb(p, x, limit, true);
        if (a + b < 2 || std::array{a + b, p.x, p.y} >= std::array{span, mid.x, mid.y}) continue;
        // Project both bands onto their four axes to find the first touch of a whole stripe.
        const vec2 d = p + x * ((b - a) * .5f) - mid - side * offset;
        const float half = (a + b) * .5f + .1f, width = q.flags & 4 ? 1.45f : 1.32f;
        float lo = -back - .1f, hi = ahead + .1f;
        for (vec2 u : {along, side, x, y}) {
          const float r = w * fabsf(dot(side, u)) + half * fabsf(dot(x, u)) + width * fabsf(dot(y, u));
          const float t = dot(d, u), s = dot(along, u);
          if (fabsf(s) < .0001f) {
            if (fabsf(t) > r) lo = hi;
          } else {
            lo = std::max(lo, t / s - r / fabsf(s));
            hi = std::min(hi, t / s + r / fabsf(s));
          }
        }
        if (lo >= hi) continue;
        if (lo > 0) ahead = lo - .1f;
        if (hi < 0) back = -hi - .1f;
      }
      const float L = back + ahead;
      const auto P = [&](float x, float z) { const vec2 p = mid + along * (x - back) + side * z; return vec3{p.x, .01f, p.y}; };
      const auto rail = [&](float a, float b) { stripe(P(-.1f, b), P(L + .1f, b), P(L + .1f, a), P(-.1f, a)); };
      if (lines || L < 1) return rail(offset - w, offset + w);
      if (flags & 8) {
        const vec3 down{0, .004f, 0};
        m.st = S(0x579999, M_PAINT, .7f);
        stripe(P(0, 1.17f) - down, P(L, 1.17f) - down, P(L, -1.17f) - down, P(0, -1.17f) - down);
        m.st = S(0xd8d8d2, M_PAINT, .7f);
      }
      rail(-1.32f, -1.17f);
      rail(1.17f, 1.32f);
      const float slope = lot ? 0 : townRungs(mid, along, side, reach - 4);
      const float spacing = sqrtf(1 + slope * slope), shift = 1.17f * slope, width = .48f * spacing;
      const float room = L - width - 2 * fabsf(shift);
      if (room < 0) return;
      const int n = (int)roundf(room / (1.08f * spacing));
      for (int i = 0; i <= n; i++) {
        const float a = fabsf(shift) + (n ? room * i / n : room * .5f), b = a + width;
        stripe(P(a + shift, 1.17f), P(b + shift, 1.17f), P(b - shift, -1.17f), P(a - shift, -1.17f));
      }
    };
    if (lines) {
      for (float s : {-1.35f, 1.35f}) paint(s, .1f);
    } else paint(0, 1.32f);
  }
  // Green between rows of white squares. A path follows the inside of
  // a ladder. A lane through a double junction runs from ladder to ladder.
  static void townRide(MB &m, vec2 mid, vec2 u, float half, float width, bool through) {
    const vec2 n{-u.y, u.x};
    float ends[2][2];
    for (int e : {0, 1}) {
      const vec2 d = u * (e ? 1.f : -1.f);
      const float limit = through ? half + 23 : half + 1;
      float best = limit;
      ends[e][0] = ends[e][1] = limit;
      for (const auto &q : gTown.rampsAt(mid.x, mid.y)) {
        if (!(q.flags & 1)) continue;
        const vec2 x = norm(q.b - q.a), y{-x.y, x.x};
        const float step = dot(d, y);
        if (fabsf(step) < .55f) continue;
        const float s = dot(q.a - mid, y) / step;
        const float at = dot(mid + d * s - q.a, x);
        if (s < 2 || at < -3 || at > len(q.b - q.a) + 3) continue;
        const float back = s - (q.flags & 4 ? 1.55f : 1.42f) / fabsf(step);
        if (back >= best) continue;
        best = back;
        const float skew = width * dot(n, y) / step;
        ends[e][0] = back + skew;
        ends[e][1] = back - skew;
      }
      if ((through && best == limit) || std::min(ends[e][0], ends[e][1]) < 1) return;
    }
    const auto p = [&](float s, float off) {
      const vec2 v = mid + u * s + n * off;
      return vec3{v.x, .009f, v.y};
    };
    m.st = S(0x64ad73, M_PAINT, .7f);
    townPaint(m, p(-ends[0][1], width), p(ends[1][1], width), p(ends[1][0], -width), p(-ends[0][0], -width));
    m.st = S(0xd8d8d2, M_PAINT, .7f);
    for (int k : {0, 1}) {
      const float o = k ? width : -width, L = ends[0][k] + ends[1][k];
      const int count = (int)floorf(L / .62f);
      for (int i = 0; i < count; i++) {
        const float s = L * (i + .5f) / count - ends[0][k];
        const vec3 a = p(s, o) + vec3{0, .004f, 0}, h{u.x * .14f, 0, u.y * .14f}, v{n.x * .14f, 0, n.y * .14f};
        townPaint(m, a - h + v, a + h + v, a + h - v, a - h - v);
      }
    }
  }
  // At rebuilt four-way lights a painted bicycle lane often continues
  // through in green. Look for four ladders with tactile plates and
  // the same cycle route on both approaches. Keep clear of the ladders.
  static void townBikeThrough(MB &m, const TownRoad &r, int e) {
    const int next = r.line->next[!e];
    if (next < 0 || !r.back || !r.line->stop[e].walk) return;
    const auto &w = gTown.road[next >> 1];
    const int f = next & 1;
    if (!w.line || !w.back || w.name != r.name || !w.line->stop[f].walk) return;
    const auto painted = [](const TownRoad &a) { return std::max(a.bike[0].kind, a.bike[1].kind) == 1; };
    if (!painted(r) || !painted(w) || !(r.bike[!e].kind || w.bike[f].kind)) return;
    const auto edge = [](const TownRoad &a, int end, int side) {
      const TownLine &l = *a.line;
      const float back = l.stop[end].back, s = end ? l.len() - back : back;
      const float sg = side ? -1.f : 1.f;
      const vec3 p = l.point(s, l.ride[side].empty() ? sg * (a.hw - .7f) : l.at(l.rim[side], s) + sg * .5f * l.at(l.ride[side], s));
      return vec2{p.x, p.z};
    };
    const vec2 a = edge(r, e, !e), b = edge(w, f, f);
    const float L = len(b - a);
    if (L < 12 || L > 46) return;
    const vec2 u = norm(b - a);
    const vec3 p = gTown.node[e ? r.n1 : r.n0].p;
    int arms = 0;
    for (const auto &q : gTown.rampsAt(p.x, p.z)) {
      if (len((q.a + q.b) * .5f - vec2{p.x, p.z}) > 24) continue;
      if (q.flags == 3) arms++;
      else if (!q.ride) continue;
      const vec2 d = norm(q.b - q.a), n{-d.y, d.x};
      if (fabsf(dot(d, u)) <= .8f) continue;
      const float s = dot(a - q.a, n), t = dot(b - q.a, n);
      if (q.ride || s * t <= 0 || std::min(fabsf(s), fabsf(t)) < 2.2f) return;
    }
    if (arms == 4) townRide(m, (a + b) * .5f, u, L * .5f, .7f, true);
  }
  void townCrossings(const TownTile &t) {
    MB m = mb();
    for (auto &q : gTown.rampsAt(t.x0 + 1, t.z0 + 1)) {
      const vec2 p = (q.a + q.b) * .5f;
      if (!q.flags || p.x < t.x0 || p.y < t.z0 || p.x >= t.x0 + Town::T || p.y >= t.z0 + Town::T) continue;
      townCrosswalk(m, p, norm(q.b - q.a), len(q.b - q.a) * .5f + 4, q.flags, q.flags & 4);
      if (q.ride) {
        const vec2 u = norm(q.b - q.a), n{-u.y, u.x};
        townRide(m, p + n * (q.ride * .01f), u, len(q.b - q.a) * .5f, .95f, false);
      }
    }
  }
  // At the foot of a bridge the deck and wheel tracks can cover paint
  // on the ground. Carry it over the triangles of both, up to the bank.
  void townDeckCrossings(const TownTile &t, size_t start) {
    const size_t end = mesh.i.size();
    if (start == end) return;
    MB m = mb();
    RoadFaces faces;
    for (auto &q : gTown.rampsAt(t.x0 + 1, t.z0 + 1)) {
      if (!(q.flags & 1)) continue;
      const vec2 p = (q.a + q.b) * .5f, u = norm(q.b - q.a), v{-u.y, u.x};
      const float reach = len(q.b - q.a) * .5f + 4;
      faces.clear();
      for (size_t i = start; i < end; i += 3) {
        if (mesh.v[mesh.i[i]].m[0] != M_ASPHALT) continue;
        const vec3 a = mesh.v[mesh.i[i]].p, b = mesh.v[mesh.i[i + 1]].p, c = mesh.v[mesh.i[i + 2]].p;
        const auto misses = [&](vec2 n, float r) {
          const float x = dot(vec2{a.x, a.z} - p, n), y = dot(vec2{b.x, b.z} - p, n), z = dot(vec2{c.x, c.z} - p, n);
          return std::min({x, y, z}) > r || std::max({x, y, z}) < -r;
        };
        if (misses(u, reach + .2f) || misses(v, 1.5f)) continue;
        const vec3 at = (a + b + c) * (1.f / 3);
        if (fabsf(at.y - gTown.lift(at)) < 1.25f) faces.push_back({a, b, c});
      }
      if (!faces.empty()) townCrosswalk(m, p, u, reach, q.flags, q.flags & 4, false, &faces);
    }
  }
  // The lanes, a hand's breadth of nothing above their road: the shader learns from them where wheels run, see M_ASPHALT there.
  void townWear(const TownTile &t, const TownRoad &r0, int id) {
    if (r0.tunnel() || r0.p.size() < 2) return;
    MB m = mb();
    TownRoad r = r0;
    const bool high = r.high();
    if (high)
      for (auto &q : r.p) q = gTown.up(q, r.atop);
    const float a = gMap.node[r.n0].rx < 1 ? 0 : gMap.node[r.n0].rx, b = gMap.node[r.n1].rx < 1 ? 0 : gMap.node[r.n1].rx, Y = high ? .020f : .002f + .0006f * (id % 5), end = r.hw - .31f;
    m.st = townAsphalt(townWorn(r));
    m.st.rough = 1;
    if (!r.town()) m.st.param = .6f;  // no sewer, no covers. 1 is the road under a lid, where it never rains: that is how country roads and ramps stayed dry
    if (!r.line) return;
    const TownLine &l = *r.line;
    const size_t n = l.s.size();
    const float L = l.len();
    std::vector<vec3> C(l.c);
    if (high) {
      size_t i = 1;
      float at = 0;
      for (size_t k = 0; k < n; k++) {
        while (i + 1 < r.p.size() && at + len(flat(r.p[i] - r.p[i - 1])) < l.s[k] - 1e-3f) at += len(flat(r.p[i] - r.p[i - 1])), i++;
        C[k].y = lerp(r.p[i - 1].y, r.p[i].y, sat((l.s[k] - at) / std::max(1e-3f, len(flat(r.p[i] - r.p[i - 1])))));
      }
    }
    // in and out: its edges at station i, mid: where he drives
    auto lane = [&](int k, auto &&in, auto &&out, auto &&mid) {
      const float seed = (id % 13 * 11 + k) * 40.f;
      for (size_t i = 1; i < n; i++) {
        const float at = l.s[i - 1], d = l.s[i] - at, s0 = std::max(a, at), s1 = std::min(l.s[i], L - b);
        if (s1 - s0 < .05f || std::max(out(i) - in(i), out(i - 1) - in(i - 1)) < .2f) continue;
        constexpr float FADE = 7;  // towards a junction the tracks part: there the wear runs out, told by the roughness from .977 to 1
        for (float x0 = s0, x1; x0 < s1 - .01f; x0 = x1) {
          x1 = std::min(s1, x0 + 16);
          for (float e : {a + FADE, L - b - FADE})
            if (e > x0 + .05f && e < x1 - .05f) x1 = e;
          const float t0 = (x0 - at) / d, t1 = (x1 - at) / d;
          const auto worn = [&](float x) { m.st.rough = lerp(.977f, 1.f, sat(std::min(x - a, L - b - x) / FADE)); };
          const vec3 up{0, Y, 0}, A = lerp(C[i - 1], C[i], t0) + up, B = lerp(C[i - 1], C[i], t1) + up, q = (A + B) * .5f, u = lerp(l.n[i - 1], l.n[i], t0), v = lerp(l.n[i - 1], l.n[i], t1);
          if (q.x < t.x0 || q.z < t.z0 || q.x >= t.x0 + Town::T || q.z >= t.z0 + Town::T) continue;
          const float i0_ = lerp(in(i - 1), in(i), t0), i1_ = lerp(in(i - 1), in(i), t1), o0 = lerp(out(i - 1), out(i), t0), o1 = lerp(out(i - 1), out(i), t1), m0 = lerp(mid(i - 1), mid(i), t0), m1 = lerp(mid(i - 1), mid(i), t1);
          worn(x0);
          const uint32_t i0 = m.vert(A + u * o0, {0, 1, 0}, {seed + at + t0 * d, o0 - m0});
          worn(x1);
          m.vert(B + v * o1, {0, 1, 0}, {seed + at + t1 * d, o1 - m1});
          m.vert(B + v * i1_, {0, 1, 0}, {seed + at + t1 * d, i1_ - m1});
          worn(x0);
          m.vert(A + u * i0_, {0, 1, 0}, {seed + at + t0 * d, i0_ - m0});
          for (int e : {0, 1, 2, 0, 2, 3}) mesh.i.push_back(i0 + e);
        }
      }
    };
    int k = 0;
    if (r.back && r.fwd && r.mid >= 0) {
      const auto &a = !l.nose.empty() && r.bay[0] ? l.nose : l.cut[1][0];
      const auto &b = !l.nose.empty() && r.bay[1] ? l.nose : l.cut[0][0];
      lane(k++, [&](size_t i) { return a[i]; }, [&](size_t i) { return b[i]; }, [&](size_t i) { return (a[i] + b[i]) * .5f; });
    }
    for (int d : {0, 1})
      for (size_t j = 0; j + 1 < l.cut[d].size(); j++) {
        const auto &I = l.cut[d][j], &O = l.cut[d][j + 1], &M = l.way[d][j];
        const bool first = !r.back && !j, last = j + 2 == l.cut[d].size();  // the outer ones reach to the kerb
        const auto in = [&](size_t i) { return first ? std::min(I[i], -end) : I[i]; };
        const auto out = [&](size_t i) { return !last ? O[i] : d ? std::min(O[i], -end) : std::max(O[i], end); };
        if (d)
          lane(k++, out, in, [&](size_t i) { return M[i]; });
        else
          lane(k++, in, out, [&](size_t i) { return M[i]; });
      }
  }
  // Pillars in the water under a long bridge.
  void townPiers(const TownTile &t, const TownRoad &r, bool fine) {
    if (!r.bridge()) return;
    for (const auto &bow : bowsAt(t))
      if (bow.road == &r) return;  // the iron trusses span the river from bank to bank
    const bool up = r.high();  // clear of what passes below
    townAlong(t, r.p, 9, 9, 24, [&](const TownRun &q, float, int) {
      const vec3 n{-q.d.z, 0, q.d.x};
      const float hw = r.hw * .8f, yaw = atan2f(n.z, n.x), g = up ? gTown.lift(q.p) : gTown.waterAt(q.p.x, q.p.z) - 7, y0 = up && t.at(q.p.x, q.p.z) == TC_WATER ? gTown.waterAt(q.p.x, q.p.z) - 7 : g - .5f, y1 = gTown.up(q.p, r.atop).y - 1.05f;
      for (float s : {-1.f, 0.f, 1.f})
        if (const TownClass k = t.at(q.p.x + n.x * s * hw, q.p.z + n.z * s * hw); up ? Town::low(k) : k != TC_DECK) return;
      if (y1 - y0 < (up ? 3 : 8.4f)) return;  // hardly above the water
      for (float o = -hw; o <= hw; o += .5f)
        for (float w : {-1.2f, 0.f, 1.2f})
          if (float at, off; up && gTies.at({q.p.x + n.x * o + q.d.x * w, g, q.p.z + n.z * o + q.d.z * w}, at, off)) return;  // the span reaches over the tracks
      MB m = mb();
      m.X = mAt({q.p.x, 0, q.p.z}, yaw);
      m.st = S(0xa8a49a, M_STONE, .85f, 0, .5f);
      m.bbox({-hw, y0, -.55f}, {hw, y1, .55f}, 12);
      if (fine) solid(SOL_BOX, {q.p.x, 0, q.p.z}, {hw, 0, .55f}, yaw, y0, y1, y1, SF_CONCRETE);
    });
  }
  // ---- roads: paint, raised decks, lamps ----
  struct TownRun {
    vec3 p, d;
    float s;
  };
  // Calls fn at every step metres along a road where that point lies in this tile, a and b metres off its ends.
  template <class F>
  static void townAlong(const TownTile &t, const std::vector<vec3> &p, float a, float b, float step, F &&fn) {
    float L = 0;
    for (size_t i = 1; i < p.size(); i++) L += len(p[i] - p[i - 1]);
    const float room = L - a - b;
    if (room < step * .5f) return;
    const int n = std::max(1, (int)roundf(room / step));
    const float st = room / n;
    float at = 0;
    size_t i = 1;
    for (int k = 0; k < n; k++) {
      const float s = a + (k + .5f) * st;
      while (i + 1 < p.size() && at + len(p[i] - p[i - 1]) < s) at += len(p[i] - p[i - 1]), i++;
      const vec3 e = p[i] - p[i - 1];
      const float l = std::max(.01f, len(e));
      const vec3 q = p[i - 1] + e * ((s - at) / l);
      if (q.x < t.x0 || q.z < t.z0 || q.x >= t.x0 + Town::T || q.z >= t.z0 + Town::T) continue;
      fn(TownRun{q, e / l, s}, st, k);
    }
  }
  void townRoads(const TownTile &t, const std::vector<int> &ids, bool fine) {
    const Mark from = mark();
    size_t raised = 0;
    for (int pass = 0; pass < 2; pass++) {  // on the ground, and then what is raised above it, which follows its own line
      for (int id : ids)
        if (gTown.road[id].high() == (pass == 1) && !(gTown.road[id].atop && !pass)) townRoad(t, gTown.road[id], fine);
      if (!pass) drape(from);
      const Mark top = mark();
      for (int id : ids)
        if (!pass && gTown.road[id].atop && !gTown.road[id].high()) townRoad(t, gTown.road[id], fine);
      if (!pass) drape(top, false, true), raised = mesh.i.size();
    }
    if (fine)
      for (int id : ids)
        if (gTown.road[id].high()) townWear(t, gTown.road[id], id);
    if (fine) townDeckCrossings(t, raised);
    for (int id : ids) townPiers(t, gTown.road[id], fine);
  }
  void townRoad(const TownTile &t, const TownRoad &r, bool fine) {
    townRoad(t, r, fine, [](auto...) {});
  }
  template<class Report>
  void townRoad(const TownTile &t, TownRoad r, bool fine, Report report) {
    MB m = mb();
    {
      const Junction &A = gMap.node[r.n0], &B = gMap.node[r.n1];
      const auto bare = [](int nd, const Junction &j) { return gMap.crossed(nd) >= 0 ? 2.5f : j.rx < 1 ? 0 : j.rx + 4.2f; };
      const float a = bare(r.n0, A), b = bare(r.n1, B);
      const bool high = r.high();
      if (high) {
        townDeck(t, r, fine);
        for (auto &q : r.p) q = gTown.up(q, r.atop);
      }
      const bool cycled = r.bike[0].kind || r.bike[1].kind, minor = r.rank > 4;
      if (!fine || !r.line) return;
      const TownLine &l = *r.line;
      // The other approach can be a quieter stretch of the same street.
      // Put its yield row before the side street unless a car can wait
      // between the corner and the row without blocking the turn.
      float give[2] = {};
      if (r.back && !high && !r.atop) for (int e : {0, 1}) {
        const float radius = (e ? B : A).rx;
        if (l.crossover[e]) give[e] = l.crossover[e] + 6.5f;
        else if (const int next = l.next[!e]; next >= 0) {
          const auto &other = gTown.road[next >> 1].line;
          const float back = other ? other->crossover[next & 1] : 0;
          if (back && back <= radius + 11) give[e] = radius + 4;
        }
      }
      if (minor && !cycled && !A.signal && !B.signal && !r.halt(0) && !r.halt(1) && !r.ring() && !give[0] && !give[1]) return;
      float Y = high ? .03f : .008f;
      const auto markRoad = [&](vec3 a, vec3 b, vec3 c, vec3 d) {
        if (!high && !r.atop) return townPaint(m, a, b, c, d);
        m.quad(a, b, c, d);
        return true;
      };
      auto bar = [&](const TownRun &q, float off, float w, float L, unsigned c) {
        const vec3 n{-q.d.z, 0, q.d.x}, o = q.p + n * off + vec3{0, Y, 0}, h = q.d * (L * .5f), v = n * (w * .5f);
        m.st = S(c, M_PAINT, .7f);
        markRoad(o - h + v, o + h + v, o + h - v, o - h - v);
      };
      const unsigned W_ = 0xd8d8d2, Y_ = 0xc49c48;
      const float L = l.len();
      const size_t N = l.s.size();
      const bool priority = cycled || r.arrows[0].find('B') != std::string::npos || r.arrows[1].find('B') != std::string::npos;
      std::vector<vec3> mid(l.c);  // on what is raised: straight between the points of the road, as its deck is
      if (high) {
        size_t i = 1;
        float at = 0;
        for (size_t k = 0; k < N; k++) {
          while (i + 1 < r.p.size() && at + len(flat(r.p[i] - r.p[i - 1])) < l.s[k] - 1e-3f) at += len(flat(r.p[i] - r.p[i - 1])), i++;
          mid[k].y = lerp(r.p[i - 1].y, r.p[i].y, sat((l.s[k] - at) / std::max(1e-3f, len(flat(r.p[i] - r.p[i - 1])))));
        }
      }
      const auto here_ = [&](vec3 q) { return q.x >= t.x0 && q.z >= t.z0 && q.x < t.x0 + Town::T && q.z < t.z0 + Town::T; };
      // A piece of a line from x0 to x1 metres along the road, off(k) metres right of its middle at station k.
      const auto strip = [&](float x0, float x1, float w, unsigned c, auto &&off, const std::vector<float> *width = nullptr) {
        if (x1 - x0 < .05f) return;
        const bool red = c == 0xac4d3e;
        m.st = S(c, M_PAINT, .7f, 0, red ? .35f : 0);
        for (size_t k = l.seg(x0); k < N && l.s[k - 1] < x1; k++) {
          const float s0 = std::max(x0, l.s[k - 1]), s1 = std::min(x1, l.s[k]), d = l.s[k] - l.s[k - 1];
          if (s1 - s0 < .01f) continue;
          const float o0 = off(k - 1), o1 = off(k);
          const int n = std::max(1, (int)ceilf((s1 - s0) / (priority ? 16 : 9)));
          for (int j = 0; j < n; j++) {
            const float t0 = (lerp(s0, s1, (float)j / n) - l.s[k - 1]) / d, t1 = (lerp(s0, s1, (j + 1.f) / n) - l.s[k - 1]) / d;
            const vec3 up{0, Y, 0}, A = lerp(mid[k - 1], mid[k], t0) + up, B = lerp(mid[k - 1], mid[k], t1) + up, u = lerp(l.n[k - 1], l.n[k], t0), v = lerp(l.n[k - 1], l.n[k], t1);
            const float a = lerp(o0, o1, t0), b = lerp(o0, o1, t1);
            if (!here_(lerp(A + u * a, B + v * b, .5f))) continue;
            const auto half = [&](float t) { return .5f * (width ? lerp((*width)[k - 1], (*width)[k], t) : w); };
            const vec3 P = A + u * a, Q = B + v * b, U = u * half(t0), V = v * half(t1);
            const auto paint = [&](float f, float g) {
              if (g <= f) return;
              const size_t first = mesh.v.size();
              const size_t from = mesh.i.size();
              markRoad(lerp(P + U, Q + V, f), lerp(P + U, Q + V, g), lerp(P - U, Q - V, g), lerp(P - U, Q - V, f));
              if (!width && (c == W_ || c == Y_)) report(c == W_ ? 'W' : 'Y', lerp(P, Q, f), lerp(P, Q, g), w, 0, 0, from);
              if (!red) return;
              // Metres from the bus centre and the nearer joint, after clipping.
              const vec3 run = flat(Q - P), right = norm(vec3{-run.z, 0, run.x});
              const float inv = 1 / std::max(1e-5f, dot(run, run));
              for (size_t i = first; i < mesh.v.size(); i++) {
                const vec3 q = mesh.v[i].p - P;
                const float x = l.s[k - 1] + d * lerp(t0, t1, sat(dot(q, run) * inv));
                mesh.v[i].uv = {dot(q, right), std::min(x, L - x)};
              }
            };
            // End the lane lines before the zebra, even on a skew crossing.
            float from = 0, to = 1;
            for (int e : {0, 1}) {
              const auto &stop = l.stop[e];
              if (!stop.back || (e ? L - s1 : s0) > stop.back + 2 * r.hw + 3) continue;
              const float a = stop.distance(P) - fabsf(dot(stop.n, U)), b = stop.distance(Q) - fabsf(dot(stop.n, V));
              if (a < 0 && b < 0) to = 0;
              else if (a < 0) from = std::max(from, a / (a - b));
              else if (b < 0) to = std::min(to, a / (a - b));
            }
            if (!r.atop && (!high || std::max(l.c[k - 1].y, l.c[k].y) < .6f)) for (auto &ramp : gTown.rampsAt(P.x, P.z)) {
              if (!(ramp.flags & 1)) continue;
              const vec2 x = norm(ramp.b - ramp.a), y{-x.y, x.x}, p = vec2{P.x, P.z} - ramp.a, d{Q.x - P.x, Q.z - P.z};
              const float step = dot(d, y);
              if (fabsf(step) < .01f || (priority && fabsf(step) < .45f * len(d))) continue;
              const float t = -dot(p, y) / step, at = dot(p + d * t, x), half = 1.5f / fabsf(step);
              if (t + half <= from || t - half >= to || at < -2 || at > len(ramp.b - ramp.a) + 2) continue;
              if (t - half > from && t + half < to) paint(from, t - half);
              if (t + half < to) from = t + half;
              else to = t - half;
            }
            paint(from, to);
          }
        }
      };
      const auto spot = [&](float x, float o) {
        TownRun q;
        const size_t k = l.seg(x);
        const float f = sat((x - l.s[k - 1]) / std::max(1e-3f, l.s[k] - l.s[k - 1]));
        q.p = lerp(mid[k - 1], mid[k], f) + lerp(l.n[k - 1], l.n[k], f) * o, q.d = norm(mid[k] - mid[k - 1]), q.s = x;
        return q;
      };
      const auto bareEnd = [&](int e, float usual) {
        const auto &bar = l.stop[e];
        if (!bar.back) return l.on[e] ? l.bare[e] : usual;
        const float skew = fabsf(dot(bar.n, e ? l.n.back() : l.n.front()));
        return std::max(0.f, bar.back - r.hw * skew / std::max(.5f, sqrtf(std::max(0.f, 1 - skew * skew))));
      };
      const float x0 = bareEnd(0, a), x1 = L - bareEnd(1, b);
      const auto broken = [&](float from, float to, float step, float w, unsigned c, auto &&off, auto &&ok) {
        const int n = std::max(1, (int)roundf((to - from) / step));
        const float st = (to - from) / n;
        for (int k = 0; k < n && st > 3.5f; k++)
          if (const float x = from + (k + .5f) * st; ok(x)) strip(x - 1.5f, x + 1.5f, w, c, off);
      };
      const auto always = [](float) { return true; };
      if (r.ring()) {
        // The dividing line continues through every entry. The pieces
        // between successive arms can be shorter than the usual gap.
        for (size_t i = 1; i + 1 < l.cut[0].size(); i++) {
          const int n = std::max(1, (int)roundf(L / 5));
          for (int j = 0; j < n; j++)
            strip(L * (j + .31f) / n, L * (j + .69f) / n, .15f, W_, [&](size_t k) { return l.cut[0][i][k]; });
        }
        return;
      }
      // The teeth point towards the approaching driver.
      const auto teeth = [&](int d, float x) {
        const auto &C = l.cut[d];
        if (C.empty() || x < .6f || x > L - .6f) return;
        const float start = r.back && r.mid > 2.5f && r.bay[d] ? l.at(l.nose.empty() ? l.cut[!d].front() : l.nose, x) : l.at(C.front(), x);
        const float end = l.at(C.back(), x);
        const int n = (int)(fabsf(end - start) / .8f);
        m.st = S(W_, M_PAINT, .7f);
        for (int i = 0; i < n; i++) {
          const auto q = spot(x, lerp(start, end, (i + .5f) / n));
          if (!here_(q.p)) continue;
          const vec3 f = d ? -q.d : q.d, h = vec3{-f.z, 0, f.x} * .24f, p = q.p + vec3{0, Y, 0};
          const vec3 tip = p - f * .42f;
          markRoad(p + f * .42f + h, p + f * .42f - h, tip, tip);
        }
      };
      if (!high && !r.atop) for (int e : {0, 1}) {
        const Junction &j = e ? B : A;
        if (give[e]) teeth(!e, e ? L - give[e] : give[e]);
        const float walk = l.crossover[e];
        if (walk > j.rx + 11) teeth(e, e ? L - walk + 6.5f : walk - 6.5f);
        // At a marked roundabout both entering and leaving traffic yield.
        if (std::none_of(j.in.begin(), j.in.end(), [&](int i) {
              const int id = gMap.lane[i].road;
              return id >= 0 && id < (int)gTown.road.size() && gTown.road[id].ring();
            })) continue;
        float back = 35;
        for (const auto &q : gTown.rampsAt(j.p.x, j.p.z)) {
          if (!(q.flags & 1)) continue;
          const vec3 a{q.a.x, 0, q.a.y}, b{q.b.x, 0, q.b.y}, u = norm(b - a), n{-u.z, 0, u.x};
          for (size_t k = 1; k < N; k++) {
            const vec3 v = mid[k] - mid[k - 1];
            if (fabsf(dot(v, n)) < .65f * (l.s[k] - l.s[k - 1])) continue;
            const float f = dot(a - mid[k - 1], n) / dot(v, n);
            if (f < 0 || f > 1) continue;
            const vec3 p = mid[k - 1] + v * f;
            if (dot(p - a, u) < 0 || dot(p - b, u) > 0) continue;
            const float x = lerp(l.s[k - 1], l.s[k], f);
            back = std::min(back, e ? L - x : x);
          }
        }
        if (back >= 35) continue;
        for (int d : {0, 1}) {
          const auto &C = l.cut[d];
          if (C.empty()) continue;
          const float x = (e ? L - back : back) + (d ? 5.8f : -5.8f);
          if (x < .6f || x > L - .6f || (e ? L - x : x) < j.rx) continue;
          teeth(d, x);
          // A broken line at the entry gives way to the circulating lanes.
          if (e != d && back > j.rx + 5) {
            const float s = e ? L - j.rx - 1 : j.rx + 1;
            const auto q = spot(s, 0);
            if (!here_(q.p)) continue;
            const float a = l.at(C.front(), s), b = l.at(C.back(), s);
            const int count = std::max(2, (int)roundf(fabsf(b - a) / 1.55f));
            for (int i = 0; i < count; i++) bar(q, lerp(a, b, (i + .5f) / count), .82f, .29f, W_);
          }
        }
      }
      const auto leaf = [&](vec3 a, vec3 b, vec3 c, vec3 d) { cross(b - a, c - a).y > 0 ? markRoad(a, b, c, d) : markRoad(d, c, b, a); };
      const auto cycleMark = [&](vec3 c, vec3 f, vec3 n, bool diamond) {
        const auto P = [&](vec2 v) { return c + n * v.x + f * (v.y * 1.8f); };
        const auto line = [&](vec2 a, vec2 b, float w) {
          const vec2 d = norm(b - a) * (w * .5f), s{-d.y, d.x};
          leaf(P(a - d + s), P(b + d + s), P(b + d - s), P(a - d - s));
        };
        m.st = S(W_, M_PAINT, .7f);
        const vec2 back{-.29f, 0}, fore{.29f, 0}, crank{-.05f, 0}, seat{-.14f, .33f}, head{.20f, .36f};
        for (vec2 w : {back, fore})
          for (int i = 0; i < 10; i++) {
            const float t0 = i * PI / 5, t1 = t0 + PI / 5;
            const vec2 u{cosf(t0), sinf(t0)}, v{cosf(t1), sinf(t1)};
            leaf(P(w + u * .22f), P(w + v * .22f), P(w + v * .165f), P(w + u * .165f));
          }
        line(back, crank, .055f), line(back, seat, .055f), line(crank, seat, .055f), line(crank, head, .055f), line({-.115f, .28f}, {.18f, .28f}, .055f), line(fore, head, .055f);
        line({-.23f, .36f}, {-.06f, .36f}, .06f), line(head, {.31f, .42f}, .055f);
        if (!diamond) return;
        const float h = .55f, y = 1.35f;
        for (int i = 0; i < 4; i++) {
          const vec2 e[] = {{0, h}, {.33f, 0}, {0, -h}, {-.33f, 0}}, a = e[i], b = e[(i + 1) % 4], u{0, y};
          leaf(P(u + a), P(u + b), P(u + b * .72f), P(u + a * .72f));
        }
      };
      if (cycled) {
        // ---- bicycle lanes ----
        if (!high && !r.atop) for (int e : {0, 1}) {
          const Junction &j = e ? B : A;
          if (j.signal && !j.calm && here_(j.p)) townBikeThrough(m, r, e);
        }
        const float Y0 = Y;
        const auto point = [&](float x, float o) { return spot(x, o).p + vec3{0, Y, 0}; };
        for (int sd : {0, 1}) {
          const TownRoad::Bike &k = r.bike[sd];
          if (k.green && !high && !r.atop && A.signal && B.signal && gTown.uncrossed(r, L)) {
            const vec3 p = (mid.front() + mid.back()) * .5f, d = norm(flat(mid.back() - mid.front()));
            const vec2 u{d.x, d.z}, n{-d.z, d.x};
            const float off = (sd ? -1 : 1) * (r.hw - k.w * .5f);
            if (here_(p)) townRide(m, vec2{p.x, p.z} + n * off, u, L * .5f, k.w * .5f, true);
            continue;
          }
          const auto &rim = l.rim[sd];
          if (!k.kind || rim.empty()) continue;
          const float sg = sd ? -1.f : 1.f;
          const int bit = 1 << sd;
          const bool on = !r.back || !sd;  // those who ride there go along p
          const auto line = [&](int j) { return [&, j](size_t i) { return rim[i] + sg * j * l.separation(sd, i); }; };
          const auto gap = [&](float x) { return l.buffer[sd].empty() ? 0.f : l.at(l.buffer[sd], x); };
          const auto off = [&](float x, float o) { return l.at(rim, x) + sg * o; };
          const Junction &J = on ? B : A;  // before a crossing cars may come over to turn right: the lines are broken there
          const float start = l.cycle[0] & bit ? 0 : x0, end = l.cycle[1] & bit ? L : x1;
          const auto brokenAt = [&](int e) {
            if (l.cycle[e] & bit) {
              if (!(l.access[e] & bit)) return 0.f;
              // Leave half the space between dashes on either side of the joint.
              return std::min(2 * ceilf(std::max(6.f, l.bare[e]) * .5f) + .5f, L * .45f);
            }
            return e != on || J.rx < 1 || J.in.size() < 3 ? 0.f : std::min(18.f, (end - start) * .4f);
          };
          const float u0 = start + brokenAt(0), u1 = end - brokenAt(1);
          const auto &width = l.ride[sd];
          const auto centre = [&](size_t i) { return rim[i] + sg * (l.separation(sd, i) + width[i] * .5f); };
          if (k.green) {
            auto green = width;
            for (auto &w : green) w -= .1f;
            strip(start, end, 0, 0x3f8a55, centre, &green), Y += .003f;
          }
          const bool turn = (r.right[sd] || r.outside(sd)) && k.kind != 3;
          for (int i = 0; i < (k.gap > 0 ? 2 : 1); i++) {
            if (turn) {
              for (float x = start + .5f; x < end; x += 2) strip(x, std::min(end, x + 1), .11f, W_, line(i));
              continue;
            }
            strip(u0, u1, .11f, W_, line(i));
            for (float x = u0 - 1; x > start; x -= 2) strip(std::max(start, x - 1), x, .11f, W_, line(i));
            for (float x = u1 + 1; x < end; x += 2) strip(x, std::min(end, x + 1), .11f, W_, line(i));
          }
          if (r.outside(sd)) {
            const auto farEdge = [&](size_t i) { return rim[i] + sg * (l.separation(sd, i) + width[i]); };
            for (float x = start + .5f; x < end; x += 2) strip(x, std::min(end, x + 1), .11f, W_, farEdge);
          }
          if (k.kind == 2 && !turn) {
            m.st = S(W_, M_PAINT, .7f);
            for (float x = std::max(u0, x0) + 1; x + 1 < std::min(u1, x1); x += 3) {
              const float w = gap(x), p = on ? 0 : w, q = w - p;
              if (w >= .28f && here_(spot(x, off(x, 0)).p)) leaf(point(x, off(x, p)), point(x + .16f, off(x + .16f, p)), point(x + w + .16f, off(x + w, q)), point(x + w, off(x + w, q)));
            }
          }
          if (k.kind == 3)
            for (float x = std::max(u0, x0) + 2; x < std::min(u1, x1) - 1; x += 5) {
              if (gap(x) < .38f) continue;
              bool way = false;  // room for a driveway
              for (float e : {-3.f, 0.f, 3.f}) {
                const float s = clampf(x + e, 0, L);
                const vec3 g = spot(s, off(s, gap(s) + l.at(width, s) + 1.4f)).p;
                way |= Town::low(gTown.at(g.x, g.z)) && gTown.at(g.x, g.z) != TC_DECK;
              }
              TownRun q = spot(x, off(x, gap(x) * .5f));
              if (!high && !r.atop && gTown.at(q.p.x, q.p.z) != TC_ROAD) continue;
              for (auto &s : townStops()) way |= len(flat(s.p - q.p)) < r.hw + 9 && fabsf(dot(s.p - q.p, q.d)) < 9 && dot(s.p - q.p, l.n[l.seg(x)]) * sg > 0;
              if (way || !here_(q.p)) continue;
              q.p.y = (high ? q.p.y : gTown.up(q.p, r.atop).y) - gTown.lift(q.p);  // townTile() puts all that stands about on the land
              prop(PR_FLEX, q.p, 0);
            }
          for (float x = 9; x < x1 - x0 - 6; x += 80) {
            const float y = on ? x0 + x : x1 - x;
            const auto q = spot(y, off(y, gap(y) + l.at(width, y) * .5f));
            if (!here_(q.p)) continue;
            const vec3 f = on ? q.d : -q.d;
            cycleMark(q.p + vec3{0, Y, 0}, f, {-f.z, 0, f.x}, true);
          }
          Y = Y0;
        }
      }
      for (int e = 0; e < 2; e++) {  // stop line and crossing
        const Junction &j = e ? B : A;
        const auto &line = l.stop[e];
        if (!j.signal && !line.back) continue;
        const int nd = e ? r.n1 : r.n0, own = gMap.crossed(nd);
        if ((!line.walk && L < j.rx + 10) || (!line.back && j.rx < 1 && own < 0)) continue;
        if (own < 0 && gTown.uncrossed(r, L)) continue;
        const float mid_ = own < 0 ? j.rx + 2.6f : 0;
        const TownRun z = spot(e ? L - mid_ : mid_, 0);
        if (!here_(z.p)) continue;
        const vec2 p{z.p.x, z.p.z}, across{-z.d.z, z.d.x};
        // Only infer missing walks at lights. Downtown a stop on the side
        // street is no reason to paint a ladder across the main street.
        bool draw = j.signal && (own < 0 || (gTown.road[own].n0 == r.n0 && gTown.road[own].n1 == r.n1));
        // The ground under a deck tells us nothing about sidewalks up
        // on it. Only use mapped walks there, through townDeckCrossings.
        if (draw && !high && !r.atop) {
          draw &= !l.stop[e].back && !mappedCrossing(p, across);
          if (!r.back && !e) draw &= !r.twin && !mappedCrossing({j.p.x, j.p.z}, across);
          // At a T the two walks can already connect all three corners.
          // The other side of the through street may even be a level crossing.
          if (draw && own < 0 && r.back) {
            int arms = 0, walks = 0;
            bool through = false;
            for (int id : gTown.roadsIn[(size_t)gTown.iz(j.p.z) * gTown.nx + gTown.ix(j.p.x)]) {
              const auto &w = gTown.road[id];
              if (w.n0 != nd && w.n1 != nd) continue;
              arms++;
              if (w.line && w.line->stop[w.n1 == nd].walk) {
                walks++;
                through |= w.name == r.name;
              }
            }
            if (arms == 3 && walks == 2 && through) draw = false;
          }
          // At a pedestrian light only the one mapped arm may have paint.
          if (j.calm && own < 0)
            for (const auto &q : gTown.rampsAt(j.p.x, j.p.z))
              if ((q.flags & 1) && len((q.a + q.b) * .5f - vec2{j.p.x, j.p.z}) < 20) draw = false;
          if (draw) townCrosswalk(m, p, across, r.twin ? 3 * r.hw + 8 : 2 * r.hw + 6, 1, gTown.node[nd].lines, true);
        }
        const int d = !e, n = d ? r.back : r.fwd;
        if (!n) continue;
        const float stop = line.back ? line.back : own < 0 ? j.rx + 4.5f : 2.4f, x = e ? L - stop : stop, sg = d ? -1.f : 1.f;
        const auto &C = l.cut[d];
        float in = l.at(C[0], x) * sg, out = l.at(C.back(), x) * sg;  // only for those who arrive
        if (r.back && r.mid > 2.5f && !r.bay[!d]) in = l.at(l.nose.empty() ? l.cut[!d][0] : l.nose, x) * sg + .1f;
        if (!r.back) in = l.at(l.rim[1], x) + .1f;
        if (r.hw - out < 2.4f) out = r.hw - .3f;
        const TownRun q = spot(x, 0);
        const size_t start = mesh.i.size();
        if (line.back && fabsf(dot(q.d, line.n)) > .4f) {
          const vec3 side{-q.d.z, 0, q.d.x}, h = line.n * -.2f;
          const auto edge = [&](float o) {
            const vec3 p = q.p + side * (sg * o);
            return p - q.d * (line.distance(p) / dot(q.d, line.n)) + vec3{0, Y, 0};
          };
          const vec3 a = edge(out), b = edge(in);
          m.st = S(W_, M_PAINT, .7f);
          markRoad(a - h, a + h, b + h, b - h);
          if (line.box) {
            const vec3 f = -line.n, v = f * line.box, n{-f.z, 0, f.x};
            const vec3 p = edge(r.hw - .25f), u = f * .14f;
            m.st = S(0x64ad73, M_PAINT, .7f);
            leaf(p + h, p + v, b + v, b + h);
            m.st = S(W_, M_PAINT, .7f);
            leaf(p + v, p + v + u, b + v + u, b + v);
            cycleMark((p + b + v) * .5f + vec3{0, .005f, 0}, f, n, false);
          }
        } else bar(q, sg * (in + out) * .5f, out - in, .4f, W_);
        report('B', q.p, q.p, stop, d, 0, start);
      }
      if (minor) return;
      const auto *hatch = l.hatch;
      const auto diagonal = [&](float x, float y, float u, float v, float w) {
        const auto at = [&](float a, float o) { return spot(a, o).p + vec3{0, Y, 0}; };
        leaf(at(x, u), at(x + w, u), at(y + w, v), at(y, v));
      };
      // ---- between the two directions: yellow ----
      if (r.back && r.fwd) {
        const auto &R = l.cut[0][0], &Q = l.cut[1][0];  // where the lanes begin to the right and to the left of it
        const bool lane = r.mid > 2.5f, solid_ = r.rank <= 2 || r.core(), country = !r.town() && r.fwd + r.back < 3 && r.rank > 1;
        const bool two = !(r.name % 4 || r.core());  // most have one broad line; the same all along a street
        const auto room = [&](float x) { return l.at(R, x) - l.at(Q, x); };
        const float g = fabsf(r.mid);
        const bool line = g > 1 || (solid_ && !country), dashed = !line && ((r.rank == 3 && !r.core() && !r.plain()) || (country && r.rank == 2));
        // in pieces with room between the lanes and pieces without
        for (float x = x0; x < x1 - .1f;) {
          const bool open = room(x + .05f) > .5f;
          float e = std::min(x1, x + 1);
          while (e < x1 && (room(e) > .5f) == open) e = std::min(x1, e + 1);
          if (open) {
            // On the driver's side of an exclusive left turn bay both
            // lanes go the same way. Only the far edge divides traffic.
            const bool bay = lane && r.bay[0] != r.bay[1];
            if (hatch && hatch->width < 0) {
              const float a = clampf(hatch->start, x, e), b = clampf(hatch->end, x, e);
              strip(x, a, .11f, W_, [&](size_t k) { return Q[k]; });
              strip(a, e, .11f, Y_, [&](size_t k) { return Q[k]; });
              strip(x, b, .11f, Y_, [&](size_t k) { return R[k]; });
              strip(b, e, .11f, W_, [&](size_t k) { return R[k]; });
            } else {
              strip(x, e, .11f, bay && r.bay[0] ? W_ : Y_, [&](size_t k) { return R[k]; });
              strip(x, e, .11f, bay && r.bay[1] ? W_ : Y_, [&](size_t k) { return Q[k]; });
            }
            if (!l.nose.empty()) {
              const int d = r.bay[1];
              for (size_t k = l.seg(x); k < N && l.s[k - 1] < e; k++) {
                const auto apart = [&](size_t j) { return fabsf(l.nose[j] - l.cut[!d][0][j]); };
                if (apart(k) + apart(k - 1) > .65f && fabsf(l.nose[k] - l.cut[d][0][k]) > .22f && fabsf(l.nose[k - 1] - l.cut[d][0][k - 1]) > .22f)
                  strip(std::max(x, l.s[k - 1]), std::min(e, l.s[k]), .11f, Y_, [&](size_t i) { return l.nose[i]; });
              }
            }
          } else if (line || (dashed && std::max(room(x), room(e)) > .3f && e - x < 14)) {
            if (!two && R == Q) strip(x, e, .20f, Y_, [&](size_t k) { return R[k]; });
            else {
              const auto half = [&](size_t k) { return std::max(two ? .14f : .045f, (R[k] - Q[k]) * .5f); };
              for (float s : {-1.f, 1.f}) strip(x, e, .11f, Y_, [&](size_t k) { return (R[k] + Q[k]) * .5f + s * half(k); });
            }
          } else if (dashed)
            broken(x, e, 9, .12f, Y_, [&](size_t k) { return (R[k] + Q[k]) * .5f; }, always);
          x = e;
        }
        if (hatch && !hatch->width) {
          m.st = S(Y_, M_PAINT, .7f);
          for (float x = hatch->start; x + 1 < std::min(x1, (float)hatch->end); x += 5)
            if (x >= x0 && room(x) > .45f && here_(spot(x, 0).p))
              diagonal(x, x + .8f, l.at(Q, x), l.at(R, x + .8f), .21f);
        }
        if (lane) {  // of a lane to turn from the outer line is unbroken, the inner one broken, unless only one direction may use it
          const auto wide = [&](float x) { return room(x) > r.mid - .5f && !l.island(x); };
          if (!hatch && !r.bay[0] && !r.bay[1])
            for (float s : {-1.f, 1.f}) broken(x0, x1, 9, .11f, Y_, [&](size_t k) { return s > 0 ? R[k] - .26f : Q[k] + .26f; }, wide);
        }
      }
      if (r.leftBranch >= 0) {
        const auto &branch = gTown.road[r.leftBranch];
        strip(x0, x1, .13f, W_, [&](size_t k) { return l.rim[1][k]; });
        if (branch.line) {
          const auto &b = *branch.line;
          const auto &edge = b.rim[0];
          m.st = S(W_, M_PAINT, .7f);
          for (float x = x0 + 2; x + 2 < x1; x += 5) {
            const vec3 p = l.point(x, l.at(l.rim[1], x));
            if (!here_(p)) continue;
            float best = 4.5f;
            vec3 q = p;
            for (size_t k = 1; k < b.s.size(); k++) {
              const vec3 a = b.point(b.s[k - 1], edge[k - 1]), v = flat(b.point(b.s[k], edge[k]) - a);
              const float t = sat(dot(flat(p - a), v) / std::max(.01f, dot(v, v)));
              const vec3 z = a + v * t;
              if (len(flat(z - p)) < best) q = z, best = len(flat(z - p));
            }
            if (best < .6f || dot(q - p, l.n[l.seg(x)]) > -.5f) continue;
            const vec3 f = spot(x, 0).d, tip = (p + q) * .5f - f * std::min(1.6f, best * .6f);
            const vec3 up{0, Y, 0}, w = f * .35f;
            for (vec3 a : {p, q}) leaf(a + up, a + up + w, tip + up + w, tip + up);
          }
        }
      } else if (r.yellow && !r.bike[1].kind && !l.rim[1].empty()) strip(r.channel ? std::max(18.f, x0) : x0, x1, r.rank ? .12f : .16f, r.rank ? Y_ : 0xd79a22u, [&](size_t k) { return l.rim[1][k]; });  // against the traffic coming the other way
      if (r.rank < 2 || (!r.town() && (r.rank <= 3 || r.spd > 16))) {
        if (!l.rim[0].empty() && !r.bike[0].kind) strip(r.channel ? std::max(45.f, x0) : x0, x1, r.rank ? .12f : .16f, r.rank ? W_ : 0xe8e8e2u, [&](size_t k) { return l.rim[0][k]; });
        if (r.leftBranch < 0 && !r.yellow && !r.bike[1].kind && !l.rim[1].empty()) strip(x0, x1, .12f, r.back ? W_ : Y_, [&](size_t k) { return l.rim[1][k]; });
      }
      // ---- between lanes of one direction: white, unbroken for the last metres before a light ----
      for (int d = 0; d < 2; d++) {
        const auto &C = l.cut[d];
        const auto bus = [&](size_t i) { return busLane(r, d, i); };
        const auto turn = [&]() {
          if (!((d ? A : B).signal || r.halt(!d))) return false;
          for (int k : (d ? A : B).in) {
            const auto &v = gMap.lane[k];
            if (!v.red || v.counter || v.n0 != (d ? r.n1 : r.n0)) continue;
            for (int q : v.next) if (gMap.lane[q].turn == 1) return true;
          }
          return false;
        };
        const auto &row = londonBus[r.transit[d]];
        const auto reserve = [&](bool inner, bool fill, auto paint) {
          const int bit = 1 << (d || inner);
          const auto dash = [&](int e) { return !inner && (l.bus[e] & l.access[e] & bit); };
          const float a = l.bus[0] & bit ? 0 : x0, b = l.bus[1] & bit ? L : x1;
          const bool share = !inner && turn();
          const float reach = std::min(6.f, (b - a) * .4f), approach = std::min(22.f, (b - a) * .45f);
          const int next = l.next[d];
          const bool enter = !inner && r.turnAcrossBus(d);
          const bool leave = !inner && next >= 0 && (l.bus[!d] & bit) && gTown.road[next >> 1].turnAcrossBus(next & 1);
          const float start = enter ? std::min(13.f, (b - a) * .5f) : dash(d) ? reach : 0;
          const float end = leave ? std::min(34.f, (b - a) * .5f) : share ? approach : dash(!d) ? reach : 0;
          const float lo = a + (d ? end : start), hi = b - (d ? start : end);
          const auto &runs = inner ? row.median : row.curb;
          if (fill && runs[0].end) {
            for (auto run : runs) {
              if (!run.end || run.start < 0) break;
              const float stop = run.end < 0 ? L : run.end;
              for (float u = run.start; u < stop; u += run.period) {
                const float v = run.period ? std::min(stop, u + .5f * run.period) : stop;
                paint(std::max(a, d ? L - v : u), std::min(b, d ? L - u : v));
                if (!run.period) break;
              }
            }
            return std::make_pair(a, b);
          }
          paint(lo, hi);
          for (float x = lo - 1; x > a; x -= 2) paint(std::max(a, x - 1), x);
          for (float x = hi + 1; x < b; x += 2) paint(x, std::min(b, x + 1));
          return std::make_pair(lo, hi);
        };
        for (size_t i = 0; i + 1 < C.size(); i++) if (bus(i)) {
          std::vector<float> width(N);
          for (size_t k = 0; k < N; k++) width[k] = clampf(fabsf(C[i + 1][k] - C[i][k]) - .18f, 0, 3.6f);
          const auto centre = [&](size_t k) { return (C[i][k] + C[i + 1][k]) * .5f; };
          Y -= .002f;
          const bool right = i + 2 == C.size() || (i && r.turnAcrossBus(d));
          const auto [lo, hi] = reserve(!right, true, [&](float x, float y) { strip(x, y, 0, 0xac4d3e, centre, &width); });
          Y += .002f;
          m.st = S(W_, M_PAINT, .7f);
          const auto &runs = right ? row.curb : row.median;
          std::vector<float> diamonds;
          if (runs[0].end) {
            for (auto run : runs) {
              if (!run.end || run.start < 0) break;
              if (run.period) continue;
              const float a = std::max<float>(run.start, d ? L - hi : lo), b = std::min<float>(run.end < 0 ? L : run.end, d ? L - lo : hi);
              for (float x = b - std::min(9.f, (b - a) * .5f); x >= a + 2.2f; x -= 55) diamonds.push_back(d ? L - x : x);
            }
          } else {
            for (float at = 9; at < x1 - x0 - 4; at += 55) diamonds.push_back(d ? x0 + at : x1 - at);
          }
          for (float s : diamonds) {
            if (l.at(width, s) < 2.1f || s < lo + 2 || s > hi - 2) continue;
            const auto q = spot(s, (l.at(C[i], s) + l.at(C[i + 1], s)) * .5f);
            if (!here_(q.p) || (l.stop[0].back && l.stop[0].distance(q.p) < 3) || (l.stop[1].back && l.stop[1].distance(q.p) < 3)) continue;
            const vec3 p = q.p + vec3{0, Y, 0}, u = q.d * 1.75f, v = vec3{-q.d.z, 0, q.d.x} * .54f;
            const vec3 tip[] = {u, v, -u, -v, u};
            for (int j = 0; j < 4; j++)
              markRoad(p + tip[j], p + tip[j] * .74f, p + tip[j + 1] * .74f, p + tip[j + 1]);
          }
        }
        const bool held = (d ? A : B).signal || r.halt(!d);
        // Measure back from the stop bar, including a short last piece.
        float reach = held ? 30.f : 0;
        if (!held && l.on[!d] && l.next[d] >= 0) {
          const int h = l.next[d], end = !(h & 1);
          const auto &next = gTown.road[h >> 1];
          if (next.line && next.name == r.name && (next.halt(end) || gMap.node[end ? next.n1 : next.n0].signal))
            reach = 30 - std::max(0.f, next.line->len() - next.line->stop[end].back);
        }
        const float hold = clampf(reach, 0, std::max(0.f, x1 - x0)), u0 = d ? x0 + hold : x0, u1 = d ? x1 : x1 - hold;
        for (size_t j = 1; j + 1 < C.size(); j++) {
          if (j + 2 == C.size() && r.outside(d)) continue;
          const auto off = [&](size_t k) { return C[j][k]; };
          const auto wide = [&](float x) { return std::min(fabsf(l.at(C[j + 1], x) - l.at(C[j], x)), fabsf(l.at(C[j], x) - l.at(C[j - 1], x))) > 1.7f; };  // both lanes are there
          if (bus(j - 1) || bus(j)) {
            const bool inner = !r.back && j == 1 && bus(0);
            const bool counter = inner && !r.medianBus;
            reserve(inner, false, [&](float x, float y) { strip(x, y, .15f, counter ? Y_ : W_, off); });
            continue;
          }
          if (hatch && hatch->width > 0 && j == 1) {
            for (float sign : {-1.f, 1.f})
              strip(x0, x1, .14f, W_, [&](size_t k) { return off(k) + sign * .5f * hatch->gap(l.s[k]); });
            m.st = S(W_, M_PAINT, .7f);
            for (float x = hatch->start; x + 1.7f < x1; x += 3) {
              if (x < x0 || hatch->gap(x) < .45f || !here_(spot(x, l.at(C[j], x)).p)) continue;
              const float y = x + std::min(1.2f, .7f * hatch->gap(x));
              for (float sign : {-1.f, 1.f})
                diagonal(x, y, l.at(C[j], x), l.at(C[j], y) + sign * .5f * hatch->gap(y), .45f);
            }
            continue;
          }
          broken(u0, u1, 9, .11f, W_, off, wide);
          if (hold > 0) d ? strip(x0, u0, .11f, W_, off) : strip(u1, x1, .11f, W_, off);
        }
      }
      // The guide between two turn lanes follows both cars across the junction.
      for (int d : {0, 1}) {
        const auto &j = d ? A : B;
        if (!j.signal || high || L < 26 || (r.left[d] < 2 && r.right[d] < 2)) continue;
        for (int id : j.in) {
          const auto &v = gMap.lane[id];
          if (v.bay || v.red || v.right < 0 || v.against != d || (size_t)v.road >= gTown.road.size() || gTown.road[v.road].line != r.line) continue;
          const int turn = !v.idx && r.left[d] == 2 ? -1 : v.idx + 2 == (d ? r.back : r.fwd) && r.right[d] == 2 ? 1 : 0;
          if (!turn) continue;
          const auto path = [&](int start) {
            std::vector<int> way;
            for (int k : gMap.lane[start].next)
              if (gMap.lane[k].turn == turn) return std::vector<int>{k};
            for (int k : gMap.lane[start].next) {
              const int m = gMap.lane[k].next[0];
              if (gMap.lane[k].turn || !inBox(gMap.lane[m])) continue;
              for (int q : gMap.lane[m].next)
                if (gMap.lane[q].turn == turn) return std::vector<int>{k, m, q};
            }
            return way;
          };
          const auto left = path(id), right = path(v.right);
          if (left.empty() || right.size() != left.size() ||
              gMap.lane[gMap.lane[left.back()].next[0]].right != gMap.lane[right.back()].next[0]) continue;
          const auto length = [](const auto &way) {
            float s = 0;
            for (int i : way) s += gMap.lane[i].len;
            return s;
          };
          const float a = length(left), b = length(right), total = (a + b) * .5f;
          const auto centre = [&](float s) {
            const auto at = [&](const auto &way, float len) {
              float x = len * s / total;
              for (int i : way) {
                if (x <= gMap.lane[i].len) return flat(gMap.at(i, x));
                x -= gMap.lane[i].len;
              }
              return flat(gMap.lane[way.back()].p.back());
            };
            return (at(left, a) + at(right, b)) * .5f + vec3{0, Y, 0};
          };
          m.st = S(W_, M_PAINT, .7f);
          for (float s = 6; s < total - 5; s += 3) {
            const vec3 p = centre(s), q = centre(s + 1), e = q - p;
            if (!here_((p + q) * .5f) || len(e) < .4f) continue;
            const vec3 w = norm(vec3{-e.z, 0, e.x}) * .065f;
            markRoad(p + w, q + w, q - w, p - w);
          }
        }
      }
      // ---- arrows: along f, k -1 left, 1 right ----
      const auto arrow = [&](vec3 at, vec3 f, float k) {
        const float s = k < 0 ? -1.f : 1.f;
        const vec3 q{f.z * -s, 0, f.x * s}, c = at + vec3{0, Y, 0};
        const auto P = [&](float a, float b) { return c + f * (a * 1.2f) + q * (b * 1.2f); };
        const Mark start = mark();
        bool fits = true;
        const auto quad = [&](vec3 a, vec3 b, vec3 c, vec3 d) { fits &= k < 0 ? markRoad(a, b, c, d) : markRoad(d, c, b, a); };
        m.st = S(W_, M_PAINT, .7f);
        if (k == 0) {
          quad(P(-1.9f, -.11f), P(.7f, -.11f), P(.7f, .11f), P(-1.9f, .11f));
          quad(P(.7f, -.46f), P(1.9f, 0), P(1.9f, 0), P(.7f, .46f));
        } else {
          quad(P(-1.9f, -.47f), P(.75f, -.47f), P(.75f, -.25f), P(-1.9f, -.25f));
          quad(P(.75f, -.47f), P(1.25f, -.1f), P(1.03f, -.02f), P(.75f, -.25f));  // round the bend
          quad(P(1.25f, -.1f), P(1.25f, .3f), P(1.03f, .3f), P(1.03f, -.02f));
          quad(P(.6f, .3f), P(1.68f, .3f), P(1.14f, 1.1f), P(1.14f, 1.1f));
        }
        if (!fits) mesh.v.resize(start.v), mesh.i.resize(start.i);  // a piece of an arrow would point the wrong way
      };
      const auto put = [&](float x, float o, int d, float k, int lane = -2) {  // d: for those who drive that way
        if (lane < 0 && (l.island(x) || (hatch && hatch->width < 0 && x >= hatch->start && x <= hatch->end))) return;
        const TownRun q = spot(x, o);
        if (!here_(q.p)) return;
        for (int e : {0, 1}) {
          const auto &line = l.stop[e];
          const float back = e ? L - x : x;
          if (line.back && back < line.back + 2 * r.hw + 4 && line.distance(q.p) < 3) return;
          if ((give[e] && d != e && fabsf(back - give[e]) < 3) ||
              (l.crossover[e] && fabsf(back - l.crossover[e]) < 4)) return;
        }
        const size_t start = mesh.i.size();
        arrow(q.p, d ? -q.d : q.d, k);
        report(k < 0 ? 'L' : k > 0 ? 'R' : 'T', q.p, q.p, x, d, lane, start);
      };
      const auto pocket = [&](int d, float x) { return l.at(!l.nose.empty() && !r.bay[d] ? l.nose : l.cut[d][0], x); };
      const auto middle = [&](float x) { return (pocket(0, x) + pocket(1, x)) * .5f; };
      for (auto &q : r.marks)
        if (q.inner) {
          const float in = l.at(l.cut[q.d][0], q.s), out = l.at(l.cut[q.d][1], q.s);
          if (fabsf(out - in) > 2.4f) put(q.s, (in + out) * .5f, q.d, -1);
        } else if (r.mid > 2.5f && pocket(0, q.s) - pocket(1, q.s) > 2.4f) {
          if (q.d < 2)
            put(q.s, middle(q.s), q.d, -1);
          else if (!r.bay[0] && !r.bay[1])
            put(q.s - 3.2f, middle(q.s - 3.2f), 0, -1), put(q.s + 3.2f, middle(q.s + 3.2f), 1, -1);
        }
      if (!hatch && r.marks.empty() && r.back && r.fwd && r.mid > 2.5f && !r.bay[0] && !r.bay[1])  // one lane for both directions to turn from
        for (float x = a + 69; x < L - b - 34; x += 70) put(x - 3.2f, middle(x - 3.2f), 0, -1), put(x + 3.2f, middle(x + 3.2f), 1, -1);
      const auto free_ = [&](float x) { return std::none_of(r.marks.begin(), r.marks.end(), [&](const TownRoad::Mark &q) { return !q.inner && fabsf(q.s - x) < (q.d < 2 ? 5 : 8); }); };
      for (int e = 0; e < 2; e++) {  // before a junction, for those who arrive there: at the end e, driving in direction d
        const Junction &j = e ? B : A;
        const int d = !e, n = d ? r.back : r.fwd;
        const float back = l.stop[e].back ? l.stop[e].back : give[e] ? give[e] : j.rx < 1 ? 1e9f : j.rx + 4.5f;
        if (!n || back > L) continue;
        const std::string &told = r.arrows[d];
        // An exit lane peels away from the motorway without a right turn.
        if (!r.rank && !r.back && !j.signal && !r.halt(e) && told.empty()) continue;
        const bool buses = told.find('B') != std::string::npos && (told.find_first_not_of("BT") == std::string::npos || r.turnAcrossBus(d));
        const bool own = r.back && r.mid > 2.5f && r.bay[d], fits = (int)told.size() == n + own;
        // A widened centre strip can run past several junctions without a turn.
        const auto exits = [&](auto &&self, int id, int depth) -> int {
          int turns = 0;
          for (int link : gMap.lane[id].next) {
            const auto &q = gMap.lane[link];
            if (q.turn == 2 || q.next.empty()) continue;
            const int to = q.next.front();
            if (!q.turn && depth < 4 && inBox(gMap.lane[to])) turns |= self(self, to, depth + 1);
            else turns |= 1 << (q.turn + 1);
          }
          return turns;
        };
        int moves[8] = {};
        for (int id : j.in) {
          const auto &v = gMap.lane[id];
          if (!v.red && v.against == d && (unsigned)v.idx < 7 && (size_t)v.road < gTown.road.size() && gTown.road[v.road].line == r.line)
            moves[v.bay ? 0 : v.idx + 1] = exits(exits, id, 0);
        }
        const bool left = own && (buses || told.empty() || told[0] == 'L') && (moves[0] & 1);
        // A lane count change can put the start of the road just a few
        // metres before the lights. Fit the first row in the space left.
        const float other = l.stop[d].back ? l.stop[d].back : e ? a : b;
        for (float w : {9.f, 25.f, 41.f}) {
          const bool short_ = back + w + 6 > L * .7f;
          if (short_) {
            if (w > 9 || (!j.signal && !r.halt(e))) continue;
            w = std::min(w, L - other - back - 3);
            if (w < 4.5f) continue;
          }
          if (told.empty() && w > 30) continue;
          const float x = e ? L - back - w : back + w;
          const bool shared = !r.bay[d] && !r.bay[!d] && j.signal && !short_;
          if (r.back && r.mid > 2.5f && (left || shared) && pocket(0, x) - pocket(1, x) > 2.4f && free_(x)) put(x, middle(x), d, -1, -1);
          for (int i = 0; i < n; i++) {
            if (fits && told[i + own] == 'B') continue;
            char k = fits && !buses ? told[i + own] : i < r.left[d] ? 'L' : i >= n - r.right[d] ? 'R' : 0;
            if (!k || i >= 7) continue;
            const int out = moves[i + 1];
            // At a T junction the remaining lane beside the left bay
            // turns right. A surveyed T there is not a through arrow.
            if (k == 'T' && !(out & 2)) {
              if (out == 4 || (out == 5 && left)) k = 'R';
              else if (out == 1) k = 'L';
              else continue;
            }
            if (k != 'T' && !(out & (k == 'L' ? 1 : 4))) {
              const int next = l.next[d];
              if (next < 0 || j.signal) continue;
              const auto &q = gTown.road[next >> 1];
              if (!(k == 'L' ? q.left[next & 1] : q.right[next & 1])) continue;
            }
            const float a = l.at(l.cut[d][i], x), b = l.at(l.cut[d][i + 1], x);
            if (fabsf(b - a) > 2.4f) put(x, (hatch && hatch->width > 0) || (i == n - 1 && r.outside(d)) ? l.at(l.way[d][i], x) : (a + b) * .5f, d, k == 'L' ? -1.f : k == 'R' ? 1.f : 0.f, i);
          }
        }
      }
    }
  }
  static bool townOnRoad(const TownTile &t, const TownRoad &r, vec3 c) {  // on some other road than r, at its height
    for (int id : gTown.roadsIn[(size_t)gTown.iz(t.z0 + 1) * gTown.nx + gTown.ix(t.x0 + 1)]) {
      const TownRoad &o = gTown.road[id];
      if (o.n0 == r.n0 && o.n1 == r.n1 && o.p.size() == r.p.size()) continue;
      for (size_t i = 1; i < o.p.size(); i++) {
        const vec3 e = flat(o.p[i] - o.p[i - 1]), w = flat(c - o.p[i - 1]);
        const float k = clampf(dot(w, e) / std::max(.01f, dot(e, e)), 0, 1);
        if (len(w - e * k) < o.hw - .1f && fabsf(gTown.up(lerp(o.p[i - 1], o.p[i], k), o.atop).y - c.y) < 1.5f) return true;
      }
    }
    return false;
  }
  // Is q the road r itself (which may be a copy), or what it runs on into? One that splits off is neither.
  static bool onwards(const TownRoad &r, const TownRoad &q) {
    if (q.n0 == r.n0 && q.n1 == r.n1 && q.p.size() == r.p.size()) return true;
    for (int e = 0; e < 2; e++)
      for (int f = 0; f < 2; f++) {
        if ((e ? r.n1 : r.n0) != (f ? q.n1 : q.n0)) continue;
        const size_t n = r.p.size(), m = q.p.size();
        const vec3 a = e ? r.p[n - 2] - r.p[n - 1] : r.p[1] - r.p[0], b = f ? q.p[m - 2] - q.p[m - 1] : q.p[1] - q.p[0];
        if (dot(flat(a), flat(b)) < 0) return true;
      }
    return false;
  }
  // How far the bank of r may run out from e before it would lie on a road below it.
  static float bankRoom(const TownRoad &r, vec3 e, vec3 out, float full) {
    const vec3 foot = e + out * full;
    const float y1 = gTown.lift(foot);
    for (float o = 0; o < full + .4f; o += .4f) {
      const vec3 p = e + out * std::min(o, full);
      const float y = lerp(e.y, y1, std::min(1.f, o / std::max(.01f, full)));
      if (p.x < gTown.x0 || p.z < gTown.z0 || p.x >= gTown.x1 || p.z >= gTown.z1) return full;
      if (const TownClass k = gTown.at(p.x, p.z); k == TC_WALK || k == TC_PATH) return std::max(0.f, o - .4f);
      for (int id : gTown.roadsIn[(size_t)gTown.iz(p.z) * gTown.nx + gTown.ix(p.x)]) {
        const TownRoad &q = gTown.road[id];
        if (onwards(r, q)) continue;
        for (size_t i = 1; i < q.p.size(); i++) {
          const vec3 d = flat(q.p[i] - q.p[i - 1]), w = flat(p - q.p[i - 1]);
          const float k = clampf(dot(w, d) / std::max(.01f, dot(d, d)), 0, 1);
          if (len(w - d * k) < q.hw + .9f && gTown.up(lerp(q.p[i - 1], q.p[i], k), q.atop).y < y + 2.5f) return std::max(0.f, o - .4f);
        }
      }
    }
    return full;
  }
  void townDeck(const TownTile &t, const TownRoad &r, bool fine, bool tracks = false, float margin = 0) {  // tracks: the bank of a railway, see kit_rail.inc
    MB m = mb();
    auto inTile = [&](vec3 q) { return q.x >= t.x0 - margin && q.z >= t.z0 - margin && q.x < t.x0 + Town::T + margin && q.z < t.z0 + Town::T + margin; };
    const size_t n = r.p.size();
    auto nrm = [&](size_t i) {
      if (r.line && (!i || i + 1 == n)) return i ? r.line->n.back() : r.line->n[0];  // as the road it runs on into has it, else one deck juts out beside the other
      const vec3 d = norm(flat(r.p[std::min(i + 1, n - 1)] - r.p[i ? i - 1 : 0]));
      return vec3{-d.z, 0, d.x};
    };
    // the 401 and 402 keep their hard shoulders on banks and bridges, where nothing runs beside them
    const char *name = gTown.text(r.name);
    std::vector<float> aside(n);
    if (!tracks && !r.back && (!strcmp(name, "HIGHWAY 401") || !strcmp(name, "HIGHWAY 402")))
      for (size_t i = 0; i < n; i++) {
        const vec3 c = gTown.up(r.p[i], r.atop), u = nrm(i);
        aside[i] = 3;
        for (float o : {-r.hw - 3.4f, -r.hw - 1.7f, r.hw + 1.7f, r.hw + 3.4f}) {
          const vec3 q = c + u * o;
          for (int id : gTown.roadsIn[(size_t)gTown.iz(q.z) * gTown.nx + gTown.ix(q.x)]) {
            const TownRoad &w = gTown.road[id];
            for (size_t k = 1; k < w.p.size() && aside[i] > 0; k++) {
              const vec3 a = w.p[k - 1], e = flat(w.p[k] - a), d = flat(q - a);
              const float f = clampf(dot(d, e) / std::max(.01f, dot(e, e)), 0, 1);
              if (len(d - e * f) < w.hw + .2f && fabsf(gTown.up(lerp(a, w.p[k], f), w.atop).y - c.y) < 2.5f) aside[i] = 0;
            }
          }
        }
      }
    auto lanes = [&](size_t i) { return r.line && (!i || i + 1 == n) ? r.line->half[i > 0] : r.hw; };
    auto half = [&](size_t i) { return lanes(i) + aside[i]; };
    // Follow a walk beside the approach. A path crossing below it stays below.
    std::vector<float> walks[2] = {std::vector<float>(n), std::vector<float>(n)};
    const bool bank = r.bridge() || std::any_of(r.p.begin(), r.p.end(), [](vec3 p) { return p.y >= .3f; });
    const int sides = tracks || !bank || !r.town() || r.rank < 2 ? 0 : r.twin ? 1 : 2;
    for (int side = 0; side < sides; side++) {
      auto &width = walks[side];
      const auto paved = [](vec3 p) {
        const TownClass k = gTown.at(p.x, p.z);
        return k == TC_WALK || k == TC_PATH;
      };
      size_t last = n;
      float at = 0, prev = 0;
      for (size_t i = 0; i < n; i++) {
        if (i) at += len(flat(r.p[i] - r.p[i - 1]));
        if (aside[i]) continue;
        if (i && r.p[i].y < .02f && r.p[i - 1].y < .02f && !r.atop) last = n;
        const vec3 out = norm(nrm(i)) * (side ? -1.f : 1.f), along{-out.z, 0, out.x};
        if (!r.walks[side].empty()) {
          // A deck widened to meet its approaches carries the walk out with it.
          const float walk = r.walk(side, at), off = walk - half(i);
          if (walk > 0 && off <= 5) width[i] = std::max(1.8f, off + .9f);
        }
        for (float o = -1.5f; o <= 5; o += .25f) {
          const vec3 p = r.p[i] + out * (half(i) + o);
          if (paved(p) && (paved(p + along * 2.5f) || paved(p - along * 2.5f))) width[i] = std::max({width[i], 1.8f, o + .35f});
        }
        if (!width[i]) continue;
        // A street under the span can hide the middle of the walk.
        if (last < n && (r.bridge() || at - prev <= 20 || (r.p[last].y > .3f && r.p[i].y > .3f)))
          for (size_t j = last + 1; j < i; j++) width[j] = lerp(width[last], width[i], (float)(j - last) / (i - last));
        last = i;
        prev = at;
      }
      // The junction at the foot of a bank can cover the last slab.
      if (n > 1 && !width.front() && len(flat(r.p[1] - r.p[0])) < 5) width.front() = width[1];
      if (n > 1 && !width.back() && len(flat(r.p[n - 1] - r.p[n - 2])) < 5) width.back() = width[n - 2];
    }
    for (size_t i = 0; i + 1 < n; i++) {
      const vec3 a = gTown.up(r.p[i], r.atop), b = gTown.up(r.p[i + 1], r.atop);
      const float ha = r.p[i].y, hb = r.p[i + 1].y;  // above the ground
      if ((ha < .02f && hb < .02f && !(r.atop && r.bridge())) || !inTile((a + b) * .5f)) continue;
      const vec3 na = nrm(i) * half(i), nb = nrm(i + 1) * half(i + 1), u{0, .012f, 0};
      m.st = tracks ? S(0x6c7e40, M_GRASS, .95f) : townAsphalt(townWorn(r));
      if (aside[i] + aside[i + 1] > 0) {
        const vec3 ma = nrm(i) * lanes(i), mb_ = nrm(i + 1) * lanes(i + 1);
        m.quad(a + ma + u, b + mb_ + u, b - mb_ + u, a - ma + u);
        m.st = townGround(TC_HARD);
        m.quad(a + na + u, b + nb + u, b + mb_ + u, a + ma + u);
        m.quad(a - ma + u, b - mb_ + u, b - nb + u, a - na + u);
      } else
        m.quad(a + na + u, b + nb + u, b - nb + u, a - na + u);
      const bool span = r.bridge() && (r.atop || std::min(ha, hb) > 1.4f);  // atop: it begins on top of a wall, see underpass.h
      const vec3 d = b - a;
      const float L = len(flat(d)), yaw = atan2f(d.z, d.x), lo = std::min(a.y, b.y), hi = std::max(a.y, b.y);
      const float sl = span ? 0 : 1.6f;
      vec3 edge[2][2];
      for (float s : {-1.f, 1.f}) {
        const auto quad = [&](vec3 a, vec3 b, vec3 c, vec3 d) { s > 0 ? m.quad(a, b, c, d) : m.quad(b, a, d, c); };
        const float wa = walks[s < 0][i], wb = walks[s < 0][i + 1];
        const vec3 A = a + na * s, B = b + nb * s;
        const vec3 h{0, CURB, 0};
        const vec3 x = A + norm(na) * (s * wa), z = B + norm(nb) * (s * wb);
        edge[s > 0][0] = x;
        edge[s > 0][1] = z;
        if (wa + wb > 0) {
          m.st = townGround(TC_WALK);
          quad(x + h, z + h, B + h, A + h);
          quad(A + h, B + h, B, A);
          quad(x, z, z + h, x + h);
          if (fine) {
            const int count = 1 + (int)ceilf(fabsf(wa - wb) * 4);
            for (int j = 0; j < count; j++) {
              const float f = (j + .5f) / count;
              const vec3 c = lerp(A + x, B + z, f) * .5f;
              const float y0 = lerp(a.y, b.y, (float)j / count), y1 = lerp(a.y, b.y, (j + 1.f) / count);
              solid(SOL_WEDGE, c, {L * .5f / count + .05f, 0, lerp(wa, wb, f) * .5f + .04f}, yaw + (y1 < y0 ? PI : 0),
                    lo - (span ? 1.2f : std::max(ha, hb) + 1), std::min(y0, y1) + CURB, std::max(y0, y1) + CURB, SF_CONCRETE);
            }
          }
        }
        if (span) {
          m.st = S(0xa8a49a, M_STONE, .85f, 0, .5f);
          const vec3 down{0, -1.2f, 0};
          quad(x + down, z + down, z, x);
          continue;
        }
        // in short pieces that end in a wall where a road runs below, and bear whoever walks up them
        struct Rib {
          vec3 e, top, foot;
        };
        const auto rib = [&](float f) {
          const vec3 w = lerp(na, nb, f), out = norm(flat(w)) * s, e = lerp(x, z, f);
          const float full = sl * lerp(ha, hb, f), o = full > .5f ? bankRoom(r, e, out, full) : full;
          Rib k{e, e + out * o, e + out * o};
          k.foot.y = gTown.lift(k.foot) - .1f;
          k.top.y = o < full ? std::max(k.foot.y, lerp(e.y, gTown.lift(e + out * full) - .1f, o / full)) : k.foot.y;
          return k;
        };
        const int k = std::max(1, (int)ceilf(len(flat(b - a)) / 4));
        Rib p = rib(0);
        for (int j = 0; j < k; j++) {
          const Rib n = rib((j + 1.f) / k);
          m.st = S(0x6c7e40, M_GRASS, .95f);
          const float o = std::min(len(flat(p.e - p.top)), len(flat(n.e - n.top)));
          if (len(flat(p.e - p.top)) + len(flat(n.e - n.top)) > .1f) quad(p.top, n.top, n.e, p.e);
          if (p.top.y - p.foot.y > .05f || n.top.y - n.foot.y > .05f) {
            m.st = S(0xa8a49a, M_STONE, .85f, 0, .5f);
            quad(p.foot, n.foot, n.top, p.top);
          }
          const vec3 e = (p.e + n.e) * .5f, in = flat(e - (p.top + n.top) * .5f);
          if (const float h = lerp(ha, hb, (j + .5f) / k); fine && h > .35f && o > .1f) {
            const vec3 d = norm(in), c = e - d * o;
            const float y = std::max(p.top.y, n.top.y);
            solid(SOL_WEDGE, e - d * (o * .5f), {o * .5f, 0, len(flat(b - a)) * .5f / k + .1f}, atan2f(d.z, d.x), gTown.lift(c) - 3, std::min(y, e.y), e.y, SF_GRASS);
          }
          p = n;
        }
      }
      for (int e = 0; e < 2 && !span; e++) {  // where the bank meets a bridge it ends in a wall
        const float h = e ? hb : ha;
        if ((e ? i + 2 != n : i != 0) || h < 1) continue;
        const vec3 c = e ? b : a, left = edge[0][e], right = edge[1][e], o = norm(flat(right - left));
        const float full = sl * h, L = bankRoom(r, left, o * -1.f, full), K = bankRoom(r, right, o, full);
        vec3 l = left - o * L, k = right + o * K, lt = l, kt = k;
        l.y = gTown.lift(l) - .1f, k.y = gTown.lift(k) - .1f;
        lt.y = L < full ? std::max(l.y, lerp(c.y, gTown.lift(left - o * full) - .1f, L / full)) : l.y;
        kt.y = K < full ? std::max(k.y, lerp(c.y, gTown.lift(right + o * full) - .1f, K / full)) : k.y;
        vec3 l1 = left, k1 = right;
        l1.y = std::min(l1.y, gTown.lift(l1)) - .5f, k1.y = std::min(k1.y, gTown.lift(k1)) - .5f;
        m.st = S(0xa8a49a, M_STONE, .85f, 0, .5f);
        const vec3 t0 = left, t1 = right;
        m.quad(l1, k1, t1, t0), m.quad(k1, l1, t0, t1);
        if (L > .1f) m.quad(l, l1, t0, lt), m.quad(l1, l, lt, t0);
        if (K > .1f) m.quad(k1, k, kt, t1), m.quad(k, k1, t1, kt);
      }
      if (span) {
        const vec3 down{0, -1.2f, 0};
        m.quad(edge[0][0] + down, edge[0][1] + down, edge[1][1] + down, edge[1][0] + down);
      }
      if (fine) solid(SOL_WEDGE, (a + b) * .5f, {L * .5f + .12f, 0, (half(i) + half(i + 1)) * .5f}, yaw + (b.y < a.y ? PI : 0), lo - (span ? 1.2f : std::max(ha, hb) + 1), lo, hi + .001f, tracks ? SF_CONCRETE : SF_ASPHALT);
      if ((std::max(ha, hb) > 1.4f || (span && r.atop)) && !tracks)
        for (float s : {-1.f, 1.f}) {  // guard rail
          const vec3 p = edge[s > 0][0], q = edge[s > 0][1], c = (p + q) * .5f;
          if (townOnRoad(t, r, c)) continue;  // where two carriageways join
          m.st = span ? S(0xb4b0a6, M_STONE, .8f, 0, .5f) : S(0xa8acae, M_METAL, .5f, 0, .5f);
          const vec3 w = norm(na) * .12f, h{0, span ? .95f : .75f, 0}, g{0, span ? 0 : .42f, 0};
          m.quad(p + g + w, q + g + w, q + h + w, p + h + w);
          m.quad(q + g - w, p + g - w, p + h - w, q + h - w);
          m.quad(p + h + w, q + h + w, q + h - w, p + h - w);
          if (fine) solid(SOL_BOX, c, {len(flat(q - p)) * .5f, 0, .14f}, atan2f(q.z - p.z, q.x - p.x), lo - .3f, hi + h.y, hi + h.y, SF_METAL);
        }
    }
  }
  // ---- buildings ----
  void townRoof(const TownHouse &h, float y, Finish f) {
    MB m = mb();
    // Under a wing over the street the ceiling hides the backs of the far wall and its window bands.
    auto face = [&](const auto &q, float height, bool below) {
      uint32_t i0 = 0;
      for (size_t i = 0; i < q.size(); i++) {
        const vec2 v = h.p[q[below ? i : q.size() - 1 - i]];
        const uint32_t k = m.vert({v.x, height, v.y}, {0, below ? -1.f : 1.f, 0}, v);
        if (!i) i0 = k;
      }
      for (uint32_t i = 1; i + 1 < q.size(); i++) m.tri(i0, i0 + i, i0 + i + 1);
    };
    m.st = f;
    for (auto &q : h.part) face(q, y, false);
    if (h.y0 > 0) {
      m.st = S(0x928f86, M_STONE, .9f);
      for (auto &q : h.part) face(q, CURB + h.y0, true);
    }
  }
  void townSolid(const TownHouse &h, float y0, float y1) {
    for (auto &q : h.part) {
      Poly p;
      for (uint8_t i : q) p.push_back(h.p[i]);
      solidPoly(p, y0, y1, SF_BRICK);
    }
  }
  // Rectangle around a footprint, along its longest wall: c middle, u long way, half sizes.
  struct TownBox {
    vec2 c, u;
    float a, b;
  };
  static TownBox townBox(const std::vector<vec2> &p, int along) {
    TownBox best{{0, 0}, {1, 0}, 1e9f, 1e9f};
    float side = 0;
    for (size_t e = 0; e < p.size(); e++) side = std::max(side, len(p[(e + 1) % p.size()] - p[e]));
    side = std::min(1.5f, side * .99f);  // a chimney has none so long; its box was at 0, 0 and its roof a beam all the way there
    for (size_t e = 0; e < p.size(); e++) {
      if (len(p[(e + 1) % p.size()] - p[e]) < side) continue;
      const vec2 d = norm(p[(e + 1) % p.size()] - p[e]), n{-d.y, d.x};
      float u0 = 1e9f, u1 = -1e9f, v0 = 1e9f, v1 = -1e9f;
      for (vec2 q : p) {
        u0 = std::min(u0, dot(q, d));
        u1 = std::max(u1, dot(q, d));
        v0 = std::min(v0, dot(q, n));
        v1 = std::max(v1, dot(q, n));
      }
      if ((u1 - u0) * (v1 - v0) < best.a * best.b * 4 * .97f) best = {d * ((u0 + u1) * .5f) + n * ((v0 + v1) * .5f), d, (u1 - u0) * .5f, (v1 - v0) * .5f};
    }
    if (best.b > best.a) best = {best.c, {-best.u.y, best.u.x}, best.b, best.a};
    (void)along;
    return best;
  }
  // The box around an outline; or, where the spare part of it would stand on asphalt, the largest box inside.
  static TownBox townRoom(const std::vector<vec2> &p) {
    const TownBox o = townBox(p, 0);
    float area = 0;
    for (size_t i = 0; i < p.size(); i++) area += cross2(p[i], p[(i + 1) % p.size()]);
    if (fabsf(area) * .5f > o.a * o.b * 4 * .97f) return o;
    const vec2 u = o.u, v{-u.y, u.x};
    const int n = std::max(1, (int)(2 * o.a)), m = std::max(1, (int)(2 * o.b));  // cells of a metre
    const float du = 2 * o.a / n, dv = 2 * o.b / m;
    std::vector<int> up(m, 0);
    bool road = false;
    int best = 0, i1 = 0, h1 = 0, j0 = 0, j1 = 0;
    for (int i = 0; i < n; i++) {
      for (int j = 0; j < m; j++) {
        const vec2 q = o.c + u * ((i + .5f) * du - o.a) + v * ((j + .5f) * dv - o.b);
        bool in = false;
        for (size_t a = 0, b = p.size() - 1; a < p.size(); b = a++)
          if ((p[a].y > q.y) != (p[b].y > q.y) && q.x < (p[b].x - p[a].x) * (q.y - p[a].y) / (p[b].y - p[a].y) + p[a].x) in = !in;
        up[j] = in ? up[j] + 1 : 0;
        road |= !in && Town::low(gTown.at(q.x, q.y));
      }
      for (int j = 0; j < m; j++)
        for (int k = j, h = up[j]; k < m && (h = std::min(h, up[k])) > 0; k++)
          if (h * (k - j + 1) > best) best = h * (k - j + 1), i1 = i + 1, h1 = h, j0 = j, j1 = k + 1;
    }
    if (!road || !best) return o;
    TownBox r{o.c + u * ((i1 - h1 * .5f) * du - o.a) + v * ((j0 + j1) * .5f * dv - o.b), u, h1 * du * .5f, (j1 - j0) * dv * .5f};
    if (r.b > r.a) r = {r.c, {-u.y, u.x}, r.b, r.a};
    return r;
  }
  // A flat roof for what the gable over that box leaves open.
  void townSpare(const TownHouse &h, const TownBox &b, float y, Finish f) {
    const TownBox all = townBox(h.p, 0);
    if (b.a * b.b < all.a * all.b * .98f) townRoof(h, y, f);
  }
  // ---- what goes by the age of a house. 0 suburb, 1 old, 2 new, 3 postwar: the pack tells only the old ones so far, put the others in here ----
  static int houseAge(const TownHouse &h) { return h.era; }
  // Shares of roofs counted on the city's aerial pictures; so coloured that half of them come out under .45 of the light of the road, as there. u: 0..1, the house's own.
  static Finish houseRoof(const TownHouse &h, float u) {
    static const unsigned col[] = {0x313130, 0x3d3d3b, 0x3a342d, 0x4c4c4e, 0x3e2f28, 0x6d7075};  // charcoal, grey, brown, light grey, dark red, white metal
    static const float share[4][6] = {{.29f, .33f, .31f, .05f, .02f, 0}, {.26f, .35f, .29f, .07f, .02f, .01f}, {.44f, .30f, .25f, .01f, 0, 0}, {.33f, .21f, .34f, .06f, .03f, .03f}};
    const float *s = share[houseAge(h)];
    int k = 0;
    while (k < 5 && (u -= s[k]) >= 0) k++;
    if (k == 5 && s[5] <= 0) k = 0;
    return S(col[k], M_ROOF, .95f, 0, .5f);
  }
  static float houseHips(const TownHouse &h) {  // how many of its age have a hipped roof
    static const float hip[] = {.5f, .45f, .7f, .45f};
    return hip[houseAge(h)];
  }
  static vec2 housePitch(const TownHouse &h) {  // rise over half the depth, from and to
    static const vec2 p[] = {{.33f, .5f}, {.42f, .72f}, {.55f, .75f}, {.33f, .45f}};
    return p[houseAge(h)];
  }
  static Finish tarred(Finish f) { return f.param = 0, f; }  // the same roof where it is flat
  // A slope with its courses along a to b: quad() lays the picture of a gentle one by the compass.
  static void slope(MB &m, vec3 a, vec3 b, vec3 c, vec3 d) {
    const vec3 n = norm(cross(b - a, c - a)), t = norm(b - a), w = cross(n, t);
    const float o = fmodf(fabsf(a.x + a.z * 1.7f), 97);
    const auto put = [&](vec3 p) { return m.vert(p, n, {o + dot(p - a, t), dot(p - a, w)}); };
    const uint32_t i = put(a);
    put(b), put(c), put(d);
    m.tri(i, i + 1, i + 2), m.tri(i, i + 2, i + 3);
  }
  void townGable(const TownBox &b, float y, float rise, float ov, Finish roof, Finish end, bool hip) {
    const vec3 c{b.c.x, 0, b.c.y}, u{b.u.x, 0, b.u.y}, v{-b.u.y, 0, b.u.x}, Y{0, 1, 0};
    const float A = b.a + (hip ? ov : ov * .6f), B = b.b + ov, r = hip ? std::max(0.f, b.a - b.b * .9f) : A, e = y - ov * rise / b.b;
    MB m = mb();
    m.st = roof;
    const vec3 t0 = c - u * r + Y * (y + rise), t1 = c + u * r + Y * (y + rise);
    slope(m, c - u * A + v * B + Y * e, c + u * A + v * B + Y * e, t1, t0);
    slope(m, c + u * A - v * B + Y * e, c - u * A - v * B + Y * e, t0, t1);
    if (hip) {
      for (float s : {1.f, -1.f}) {
        const vec3 p = c + u * (A * s) + v * (B * s) + Y * e, q = c + u * (A * s) - v * (B * s) + Y * e, t = s > 0 ? t1 : t0;
        slope(m, p, q, t, t);
      }
    } else {
      m.st = end;
      for (float s : {1.f, -1.f}) {
        const vec3 p = c + u * (b.a * s) + v * (b.b * s) + Y * y, q = c + u * (b.a * s) - v * (b.b * s) + Y * y, t = c + u * (b.a * s) + Y * (y + rise);
        m.quad(p, q, t, t);
      }
    }
    m.st = S(0xd8d6ce, M_PLAIN, .9f);  // underside of the eaves
    m.quad(c - u * A - v * B + Y * (e - .02f), c + u * A - v * B + Y * (e - .02f), c + u * A + v * B + Y * (e - .02f), c - u * A + v * B + Y * (e - .02f));
  }
  template <class F>
  void townWalls(const TownHouse &h, F &&fn) {  // fn(wall, width, index): x along it, z out
    const size_t n = h.p.size();
    for (size_t i = 0; i < n; i++) {
      // outlines run with the inside on their left on the page, so a wall seen from outside goes from its end to its start
      const vec2 a = h.p[(i + 1) % n], b = h.p[i];
      const float w = len(b - a);
      if (w < .06f) continue;
      const vec3 r{(b.x - a.x) / w, 0, (b.y - a.y) / w};
      MB m = facade({a.x, CURB, a.y}, r, cross(r, vec3{0, 1, 0}));
      fn(m, w, (int)i, vec3{a.x, CURB, a.y}, r);
    }
  }
  // The front of a house of the suburbs, w wide: x how wide its garage door is, 0 for none, from .7 m off the left end; y the middle of its door. The first as garage() in tools/city_bake.py, which lays the drives.
  static vec2 houseFront(const TownHouse &h, float w) {
    if (gTown.looks[h.look].has("home")) return {w > 9 ? 4.9f : 0, w * (w > 9 ? .62f : .5f)};
    static const float share[] = {.6f, 0, .95f, .1f};
    if (h.kind != TB_HOUSE || w < (h.era == TA_NEW ? 6 : 7) || (h.seed * 40503u & 0xffff) >= 65536 * share[h.era]) return {0, w * .5f};
    const float g = w > (h.era == TA_NEW ? 7.5f : 11) && h.era != TA_POSTWAR ? 4.9f : 2.6f;
    return {g, std::max(w * .62f, g + 1.45f)};
  }
  // The way into a block of flats: glass under a slab. z: how far before the wall the glass is; well before it, a frame hides what is behind.
  // The transom can grow taller downhill while the handles stay at hand height.
  void flatsDoor(MB &m, float x, unsigned trim, int seed, float z, bool canopy = true, float sill = 0) {
    if (z > .1f) m.st = S(rgb(trim) * .8f, M_STONE, .7f, 0, 1), m.bbox({x - 1.55f, sill, 0}, {x + 1.55f, 2.7f, z - .03f}, 16);
    m.st = S(seed & 1 ? 0x2c3a42 : 0x34403c, M_PLAIN, .12f);
    m.quad({x - 1.4f, sill, z}, {x + 1.4f, sill, z}, {x + 1.4f, 2.6f, z}, {x - 1.4f, 2.6f, z});
    m.st = S(0xb4b8ba, M_METAL, .4f);  // two leaves, a pane on either side, a light above
    for (float a : {-1.4f, -.86f, -.04f, .78f, 1.32f}) m.bbox({x + a, sill, z}, {x + a + .08f, 2.6f, z + .06f}, 16);
    m.bbox({x - 1.4f, sill + 2.12f, z}, {x + 1.4f, sill + 2.2f, z + .05f}, 16);
    for (float a : {-.16f, .16f}) m.bbox({x + a - .02f, sill + .85f, z + .02f}, {x + a + .02f, sill + 1.35f, z + .1f}, 16);
    if (canopy) {
      m.st = S(trim, M_STONE, .7f, 0, 1);
      m.bbox({x - 2, 2.7f, 0}, {x + 2, 2.95f, 1.8f}, 16);
    }
  }
  static Finish siding(unsigned c) { return S(c, M_CORRUGATE, .8f, 0, 1); }
  // What is before the door, by age: a small roof on two posts, a porch beside the garage, a skirt of roof between the storeys.
  void townEntrance(MB &m, const TownHouse &h, float w, float F, vec2 g, unsigned trim, Finish roof) {
    Rng r(h.seed * 11 + 9);
    const float dx = g.y;
    if (h.era == TA_NEW) {
      const float a = std::max(g.x > 0 ? g.x + .95f : 0.f, dx - 1.6f), b = std::min(w, dx + 1.6f), y = std::min(F, 2.8f);
      if (b - a < 1.5f || !stepRoom(m.X, a, b, 1.6f)) return;
      m.st = S(0xa8a49a, M_STONE, .85f, 0, .5f);
      m.bbox({a, -1.2f, 0}, {b, .4f, 1.6f}, 16);
      hold(m, {a, 0, 0}, {b, .4f, 1.6f}, SF_CONCRETE, false);
      m.st = S(trim, M_PLAIN, .6f);
      for (float x : {a + .13f, b - .13f}) m.bbox({x - .11f, .4f, 1.3f}, {x + .11f, y, 1.52f}, 12);
      m.bbox({a, y, 0}, {b, y + .2f, 1.6f}, 16);
      m.st = roof;
      slope(m, {a - .1f, y + .2f, 1.75f}, {b + .1f, y + .2f, 1.75f}, {b + .1f, y + .72f, .02f}, {a - .1f, y + .72f, .02f});
      return;
    }
    if (h.era == TA_SUBURB && h.floors > 1 && r.chance(.4f)) {
      const float lo = F - .12f, hi = F + .38f, D = .85f;
      m.st = roof;
      slope(m, {0, lo, D}, {w, lo, D}, {w, hi, 0}, {0, hi, 0});
      m.st = S(trim, M_PLAIN, .7f);
      m.quad({0, lo - .02f, 0}, {w, lo - .02f, 0}, {w, lo - .02f, D}, {0, lo - .02f, D});
      m.quad({0, lo, 0}, {0, lo, D}, {0, hi, 0}, {0, hi, 0});
      m.quad({w, lo, D}, {w, lo, 0}, {w, hi, 0}, {w, hi, 0});
    } else if (r.chance(h.era == TA_SUBURB ? .4f : .5f)) {
      m.st = S(h.era == TA_SUBURB ? 0x24262a : trim, M_PLAIN, .5f);
      for (float x : {dx - .74f, dx + .74f}) m.bbox({x - .04f, .4f, 1.0f}, {x + .04f, 2.72f, 1.08f}, 12);
      m.bbox({dx - .82f, 2.7f, 0}, {dx + .82f, 2.84f, 1.12f}, 16 | 8);
      m.st = roof;
      slope(m, {dx - .9f, 2.84f, 1.2f}, {dx + .9f, 2.84f, 1.2f}, {dx + .9f, 3.02f, .02f}, {dx - .9f, 3.02f, .02f});
    }
  }
  void townHouse(const TownHouse &h, bool fine) {
    Rng r(h.seed * 7 + 5);
    static const unsigned red[] = {0x7a4636, 0x84503c, 0x6e4032}, brown[] = {0x6a5240, 0xa08a6a}, stone[] = {0x6e6258, 0x5c5a58, 0x8a6a58, 0xa8a094}, pale[] = {0xe8e6de, 0xdcd4bc, 0xb8c4b0}, vinyl[] = {0xe4e2da, 0xd8ccb0, 0xb0a48c, 0x8a7a64}, late[] = {0xc8c2b4, 0xa8a49a, 0x8c8a84, 0x6a6c6e};
    const bool late_ = h.era == TA_NEW, br = h.kind == TB_HOUSE && !late_ && r.chance(h.era == TA_POSTWAR ? .7f : .75f);  // new ones have brick or stone in front only
    const unsigned bare = late_ ? late[r.i(4)] : h.era == TA_POSTWAR ? pale[r.i(3)] : vinyl[r.i(4)], fired = late_ ? stone[r.i(4)] : h.era == TA_POSTWAR ? r.chance(.75f) ? red[r.i(3)] : 0xb4a07c : r.chance(.5f) ? red[r.i(3)] : brown[r.i(2)],
                   wall = br ? fired : bare, up = br && h.era != TA_POSTWAR && r.chance(.7f) ? bare : wall, trim = r.chance(.75f) ? 0xf4f2ea : 0x4a3a30;
    const bool faced = late_ && h.kind == TB_HOUSE;
    const float H = std::max(2.6f, h.H - .4f), F = H / std::max(1, h.floors), b0 = .45f;
    const TownBox bx = townRoom(h.p);
    const Finish roof = houseRoof(h, r.r(0, 1));
    const bool hip = r.chance(houseHips(h));
    const vec2 pitch = housePitch(h);
    const Mark from = mark();
    townWalls(h, [&](MB &m, float w, int e, vec3, vec3) {
      const bool front = e == h.main;
      m.st = S(0x8e8a82, M_STONE, .9f, 0, .5f);
      if (fine) flatWall(m, 0, w, 0, b0, .03f);
      for (int f = 0; f < h.floors; f++) {
        const unsigned c = f ? up : wall;
        m.st = faced && front ? S(fired, M_BRICK, .85f, 0, .6f) : br && c == wall ? S(c, M_BRICK, .85f, 0, .6f) : siding(c);
        flatWall(m, 0, w, f ? b0 + f * F - b0 : 0, (f + 1) * F);
      }
      if (w < 2.4f) return;
      const vec2 way = houseFront(h, w);
      const float dw = 1.05f, dx = way.y, gw = way.x;
      if (front) {
        if (gw > 0) {  // garage
          const int q = h.seed % 20;
          const unsigned gc = !late_ || q < 8 ? 0xe8e6de : q < 15 ? 0x2c3032 : 0x8a7c6a;
          m.st = S(gc, M_PLAIN, .6f);
          m.bbox({.7f, .02f, 0}, {.7f + gw, 2.25f, .16f}, 20);
          m.st = S(rgb(gc) * .74f, M_PLAIN, .6f);
          if (fine)
            for (int k = 1; k < 4; k++) m.bbox({.7f, k * .56f, .16f}, {.7f + gw, k * .56f + .03f, .18f}, 16);
        }
        static const unsigned dc[] = {0x7a2420, 0x24405a, 0x2a4a34, 0x3a2a22, 0xe8e4d8}, dl[] = {0x24282b, 0x4a3426, 0xe8e4d8};
        m.st = S(trim, M_PLAIN, .6f);
        m.bbox({dx - .66f, .4f, 0}, {dx + .66f, 2.66f, .16f}, 20);  // stands out further than the coarse meshes round off (LOD_SIZE), else it sinks into the wall
        m.st = S(late_ ? dl[r.i(3)] : dc[r.i(5)], M_PLAIN, .45f);
        m.bbox({dx - dw * .5f, .4f, .16f}, {dx + dw * .5f, 2.5f, fine ? .21f : .33f}, 20);
        if (fine && stepRoom(m.X, dx - .9f, dx + .9f, 1.55f)) {
          m.st = S(0xa09c92, M_STONE, .85f, 0, .5f);
          m.bbox({dx - .9f, -1.2f, 0}, {dx + .9f, .4f, 1.2f}, 16);  // stands deeper than it need: the ground may fall
          m.bbox({dx - .9f, -1.2f, 1.2f}, {dx + .9f, .2f, 1.55f}, 16);
          hold(m, {dx - .9f, 0, 0}, {dx + .9f, .4f, 1.2f}, SF_CONCRETE, false);
          hold(m, {dx - .9f, 0, 1.2f}, {dx + .9f, .2f, 1.55f}, SF_CONCRETE, false);
          if (h.kind == TB_HOUSE && !gTown.looks[h.look].has("home")) {
            townEntrance(m, h, w, F, way, trim, roof);
            const vec2 a = h.p[(e + 1) % h.p.size()], b = h.p[e], d = (b - a) * (1 / w);
            const float s = late_ ? 1.75f : 1.15f;
            bed.push_back({&h, a, b, {-d.y, d.x}, .1f, w - .1f, {{dx - s, dx + s}}});
            if (gw > 0) bed.back().gap.push_back({-1, gw + 1.0f});
          }
        }
      }
      houseWindows(w, front, way, h.floors, F, [&](int f, int k, float x, float y, float ww, float wh) {
          if (fine) {
            m.st = S(trim, M_PLAIN, .6f);
            const float a = x - ww * .5f, b = x + ww * .5f, t = .1f;  // four boards, not a plate: from afar glass and plate would share one plane
            m.bbox({a - t, y - t, 0}, {b + t, y, .1f}, 16);
            m.bbox({a - t, y + wh, 0}, {b + t, y + wh + t, .1f}, 16);
            m.bbox({a - t, y, 0}, {a, y + wh, .1f}, 28);
            m.bbox({b, y, 0}, {b + t, y + wh, .1f}, 28);
            m.bbox({a, y + wh * .5f - .03f, 0}, {b, y + wh * .5f + .03f, .086f}, 19);
          }
          m.st = S(0xffffff, M_WINDOW, .1f);
          const float u = k * 3.1f + (3.1f - ww) * .5f + (h.seed % 97 * 7 + e) * 31.f, v = y - f * F + f * 3;
          m.quadUV({x - ww * .5f, y, .045f}, {x + ww * .5f, y, .045f}, {x + ww * .5f, y + wh, .045f}, {x - ww * .5f, y + wh, .045f}, {u, v, u + ww, v + wh});
      });
    });
    const int home = fine ? homeOf(h) : -1;
    if (home >= 0) townHome(h, home, from);
    townSpare(h, bx, CURB + H, tarred(roof));
    townGable(bx, CURB + H, bx.b * r.r(pitch.x, pitch.y), .45f, roof, up == wall && br ? S(up, M_BRICK, .85f, 0, .6f) : siding(up), hip);
    if (fine) {
      if (home < 0) townSolid(h, 0, CURB + H + bx.b * .3f);
      const float roofs = h.kind == TB_HOUSE ? h.era == TA_POSTWAR ? .7f : late_ ? 1 : .4f : 0;
      if (r.chance(roofs)) {  // chimney: of the older ones up the side wall, of the new ones a pipe
        MB m = mb();
        const float W = 2 * bx.b, out = bx.b * (late_ ? .52f : .45f) + (late_ ? .5f : .8f);
        const int n = std::max(1, (int)(W / 4.2f));  // windows there, see houseWindows()
        const bool side = h.era == TA_POSTWAR && home < 0;
        const vec2 face = (h.p[h.main % h.p.size()] + h.p[(h.main + 1) % h.p.size()]) * .5f - bx.c;
        const float end = dot(face, bx.u) > 0 ? -1 : 1;  // not the one on the street
        m.X = mAt({bx.c.x, CURB + H, bx.c.y}, atan2f(bx.u.y, bx.u.x)) * mTrans({(side ? bx.a : bx.a * .7f) * end, 0, !side ? late_ ? bx.b * .3f : 0 : n == 1 ? W * .25f : n & 1 ? W / (2 * n) : 0});
        m.st = late_ ? S(0x8a8e90, M_METAL, .5f, 0, .3f) : S(br && h.era == TA_POSTWAR ? wall : 0x8a4a3a, M_BRICK, .9f, 0, .6f);
        if (late_)
          m.cyl({0, 0, 0}, {0, out, 0}, .075f, .075f, 6);
        else
          m.bbox({side && end > 0 ? -.3f : -.4f, side ? -H - .8f : 0, -.4f}, {side && end < 0 ? .3f : .4f, out, .4f}, 4);
      }
    }
  }
  void townBlock(const TownHouse &h, bool fine) {  // everything with a flat roof
    Rng r(h.seed * 5 + 1);
    auto pick = [&](std::initializer_list<unsigned> l) { return *(l.begin() + r.i((int)l.size())); };
    Lot l;
    l.p = h.p;
    std::reverse(l.p.begin(), l.p.end());
    const int n = (int)l.p.size();
    l.seed = h.seed % 60;
    l.floors = std::max(0, h.floors - 1);
    l.mat = M_FACADE;
    l.style = 7;
    l.trim = 0xc4b8a0;
    l.G = 4.1f;
    l.corner = false;
    l.main = true;
    bool shops = false, plain = false;
    float total = h.H;
    switch (h.kind) {
      case TB_ROW:
        l.use = US_TENEMENT;
        l.style = r.chance(.3f) ? 7 : 0;
        l.wall = gTown.shade("pal_row", r.i(97), {0xb8a884, 0xc4b894, 0x8a5040, 0x7c4638, 0xaca080, 0x6e4036, 0x98705c, 0xc8c0a8});  // the buff brick of the place, and red
        l.trim = pick({0xd8ccb4, 0x4a3a34, 0x2f5a4a, 0xa89c88, 0x6a2a24});
        shops = true;
        break;
      case TB_OFFICE:
        l.use = US_OFFICE;
        l.style = pick({1, 3, 4, 5, 7});
        l.wall = l.style == 7 ? pick({0x8a4e3a, 0xb09058, 0x6e4438, 0xa07c50}) : pick({0x9c9080, 0x86888a, 0xb4ae9e, 0xa48a62, 0x7a6e60, 0x5c5e62, 0x8a5e48});
        shops = h.floors < 7 || r.chance(.4f);
        break;
      case TB_GLASS:
        l.use = US_SLAB;
        l.mat = M_CURTAIN;
        l.style = pick({3, 5, 2});
        l.wall = 0x6a7478;
        l.G = 6;
        break;
      case TB_FLATS:
        l.use = US_POSTWAR;
        l.style = 2;
        l.wall = pick({0xac9060, 0x8e908c, 0x9c8260, 0x8a5a46, 0xb8b2a2, 0x7a4c3c, 0x6e5c4e});
        l.G = 3.2f;
        break;
      case TB_CIVIC:
        l.use = US_POSTWAR;
        l.style = 5;
        l.wall = pick({0xac9460, 0x9a8a70, 0x84503c, 0xb0a890, 0x7c7872});
        l.G = 3.8f;
        break;
      case TB_PARKADE:
        l.use = US_GARAGE;
        l.style = 4;
        l.wall = 0xa8a49a;
        break;
      case TB_STORE:
        l.use = US_RETAIL;
        l.style = 7;  // bricks: the buff of the place, brown, red, grey
        l.wall = pick({0xa4865c, 0x8a6a50, 0xb09868, 0x7c4a3a, 0x9c8a70, 0x8a5a46, 0x74706a, 0x64503f});
        shops = true;
        break;
      case TB_STATION:
        l.use = US_FIRE;
        l.wall = 0x8a3a2c;
        break;
      default:
        l.use = US_SHED;
        l.style = 5;
        l.wall = pick({0xb0b4b8, 0x9c988c, 0x8c969c, 0xbab4a2, 0x707a80, 0x8a6a58, 0x5e6c74});
        plain = true;
    }
    const TownLook &look = gTown.looks[h.look];
    // "shop_rows": one set of upper windows and a cornice across several
    // shops. Below, use the same ground floor keys as a common shop look.
    const bool row = h.kind == TB_ROW && look.has("rows");
    const auto sloping = [](const TownLook &q) { return q.is("corn", "mansard") || q.has("mansard") || q.has("ridge") || q.has("crossroof"); };
    bool pitched = row && sloping(look);
    if (row) {
      l.G = look.num("G", l.G);
      l.wall = look.ink("wall", l.wall);
      l.style = look.is("mat", "") || look.is("mat", "brick") ? 7 : 5;
    }
    const bool lone = look.has("own");  // one house of a row, cut out of it by the bake: it is all that front's
    const std::vector<float> blind = look.nums("blind");  // walls against the house next door, by the corner they start from
    const TownLook *wrap = nullptr, *gable = nullptr;
    if (lone)
      for (auto &s : h.shop)
        if (const TownLook *q = gTown.front(s.name)) {
          if (q->has("all")) wrap = q;
          if (q->has("ridge")) gable = q;
          if (sloping(*q) || q->has("mandala") || q->has("sagi")) pitched = true;
          l.G = q->num("G", l.G);
          l.wall = q->ink("wall", l.wall);
          l.trim = q->ink("base", l.trim);
          l.style = q->is("mat", "") || q->is("mat", "brick") ? 7 : 5;
        }
    if (h.floors < 1 || total < l.G + 1.5f) l.G = std::min(l.G, total - .4f), l.floors = total > l.G + 2.4f ? 1 : 0;
    l.F = l.floors ? (total - l.G) / l.floors : 3.4f;
    l.H = total;
    for (int i = 0; i < n; i++) {
      const int e = (2 * n - 2 - i) % n;  // the same wall before the outline was turned round
      const bool f = e < 32 && (h.front >> e & 1);
      // Taverna's patio faces the parking lot to the left of the entrance.
      const bool patio = wrap && wrap->has("taverna") && e == (h.main + 1) % n;
      l.face.push_back(patio ? FC_STREET : f ? e == h.main ? FC_AVENUE : FC_STREET : FC_REAR);
    }
    const bool wasFar = farView;
    farView = !fine;
    float area = 0;
    for (int i = 0; i < n; i++) area += cross2(l.p[i], l.p[(i + 1) % n]) * .5f;
    area = fabsf(area);
    const auto lot = [&](vec2 a, vec2 b) {  // cars stand in front of that wall
      const vec2 d = norm(b - a), o{-d.y, d.x}, c = (a + b) * .5f;
      int k = 0;
      for (float q : {7.f, 11.f, 15.f})
        if (const TownClass t = gTown.at(c.x + o.x * q, c.y + o.y * q); t == TC_LOT) k++;
      return k > 1;
    };
    const auto place = [&](vec2 a, vec2 b) {
      if (h.kind == TB_OFFICE || h.kind == TB_GLASS || h.kind == TB_FLATS) return "office";
      if (h.shop.size() == 1 && (h.kind == TB_STORE || lot(a, b))) return area > 1200 ? "big" : "box";
      return h.kind == TB_STORE || lot(a, b) ? "plaza" : "row";
    };
    const auto shut = [&](int i) {
      for (float q : blind)
        if ((int)q == (2 * n - 2 - i) % n) return true;
      return false;
    };
    const auto round = [&](int i) -> const TownLook * {  // a known front that comes round the corner onto this wall, if the wall is short and nobody else's
      const vec2 a = l.p[i], b = l.p[(i + 1) % n], d = b - a;
      const float w = len(d);
      if (l.face[i] < FC_STREET || w < 2.6f || h.kind == TB_CIVIC || h.kind == TB_STATION || !shopsOn(h, (2 * n - 2 - i) % n).empty()) return nullptr;
      if (wrap) {
        if (wrap->has("taverna") && (2 * n - 2 - i) % n != (h.main + 1) % n) return nullptr;
        return wrap;
      }
      for (auto &s : h.shop)
        if (const TownLook *q = gTown.front(s.name); q && q->has("all")) {
          const vec2 A = h.p[(s.wall + 1) % n], B = h.p[s.wall % n], c = A + (B - A) * s.x;
          if (w < 1.7f * q->num("w", 8) && len(c - (a + d * sat(dot(c - a, d) / (w * w)))) < 14) return q;
        }
      return nullptr;
    };
    const auto rowed = [&](int i) {  // a wall made of fronts of their own
      if (row) return len(l.p[(i + 1) % n] - l.p[i]) > 2.6f;
      if ((!l.floors && !lone) || h.kind == TB_CIVIC || h.kind == TB_STATION) return false;
      const auto s = shopsOn(h, (2 * n - 2 - i) % n);
      if (s.size() == 1 && !h.shop[s[0]].bays) return false;
      for (int q : s)
        if (gTown.front(h.shop[q].name)) return true;
      if (round(i)) return true;
      return h.kind == TB_ROW && len(l.p[(i + 1) % n] - l.p[i]) > 9;
    };
    std::vector<char> edged(n);  // walls that put up a roof edge of their own
    for (int i = 0; i < n; i++) {
      const vec2 a = l.p[i], b = l.p[(i + 1) % n];
      const float w = len(b - a);
      if (w < .06f) continue;
      const vec3 rr{(b.x - a.x) / w, 0, (b.y - a.y) / w};
      MB m = facade({a.x, CURB, a.y}, rr, cross(rr, vec3{0, 1, 0}));
      const std::vector<int> own = h.kind == TB_CIVIC || h.kind == TB_STATION ? std::vector<int>() : shopsOn(h, (2 * n - 2 - i) % n);
      if (wrap && wrap->has("pawncorner")) {
        edged[i] = true;
        pawnWall(m, w, l.G, total, *wrap, !own.empty(), fine);
        if (own.empty()) continue;
      }
      if (wrap && wrap->has("sagi")) {
        edged[i] = true;
        const bool entry = own.size() == 1 && gTown.front(h.shop[own.front()].name) == wrap;
        if (entry) sagiPorch(m, *wrap, w, total, h.base, fine);
        else {
          // The rear tenant keeps its own door and shop window.
          m.st = townMat(*wrap, l.wall, "brick");
          flatWall(m, 0, w, own.empty() ? 0 : l.G, total);
          if (own.empty()) continue;
        }
      }
      if (wrap && wrap->has("mandala")) {
        // Only the recessed wall has a shop bay. The other walls have house windows.
        edged[i] = true;
        const bool entry = !own.empty();
        mandalaWall(m, *wrap, w, total, h.base, entry, fine);
        if (!entry) continue;
      }
      if (row && look.is("entrance", "mill") && w > 18 && rr.x < -.85f && rr.z > .2f) {
        millEntrance(m, w, total, fine);
        continue;
      }
      const bool front = l.face[i] >= FC_STREET, low = h.kind == TB_STORE || plain;
      const auto whole = [&](int i) { return !rowed(i) && (low || !l.floors); };  // one floor: shop and wall are one
      const TownLook *const alone = low && own.size() == 1 && w > 17 ? gTown.style(place(a, b), (a + b) * .5f, h.shop[own[0]].name * 7919u + h.seed) : nullptr;
      if (low && own.size() == 1 && w > 17 && !(alone && alone->is("kind", "box"))) {
        worn = {nullptr, alone, h.shop[own[0]].name * 7919u + h.seed, h.seed * 31u + 7};
        bigShop(m, h.shop[own[0]], l, w, total, h, a, b);
        continue;
      }
      if (((front && shops) || !own.empty()) && w > 2.6f) {
        const TownLook *const corner = l.floors || lone ? round(i) : nullptr;
        const TownLook *const house = row ? &look : wrap;
        const TownLook *const side = house && house->has("sidewall") && (2 * n - 2 - i) % n != h.main ? gTown.style(house->get("sidewall")) : nullptr;
        std::vector<Module> mods;
        if (h.kind == TB_ROW && own.empty()) {  // shop beside shop, whatever New York would do in a side street
          Rng q(h.seed * 17 + i);
          const char *tr = tradesAt((a + b) * .5f, true);
          int hand = q.i(89);
          const int k = corner && corner->has("sidesign") ? 1 : std::max(1, (int)roundf(w / 7.2f));
          std::vector<float> at{0};
          for (int j = 1; j < k; j++) at.push_back((j + q.r(-.14f, .14f)) * w / k);
          at.push_back(w);
          for (int j = 0; j < k; j++) mods.push_back({MD_SHOP, at[j], at[j + 1] - at[j], dealShop(tr, hand, (h.seed & 31) + j * 3)});
        }
        if (!own.empty()) {
          Rng q(h.seed * 17 + i);
          const char *tr = tradesAt((a + b) * .5f, true);
          int hand = q.i(89);
          mods = shopBays(h, own, w, [&](int j) { return dealShop(tr, hand, (h.seed & 31) + j * 3); });
        } else if (h.kind != TB_ROW)
          mods = modules(l, i, h.seed & 31);
        for (size_t k = 0; k < mods.size(); k++) {
          bayOpen = false;
          shopNow = mods[k].art < 0 && !own.empty() ? &h.shop[-1 - mods[k].art] : nullptr;
          const float x0 = mods[k].x, x1 = x0 + mods[k].w, dy = shopDrop(h, a, b, x0 / w, x1 / w);
          MB low_ = m;
          low_.X = mTrans({0, dy, 0}) * m.X;
          Lot lo = l;
          if (const TownLook *q = shopNow && gTown.front(shopNow->name) ? gTown.front(shopNow->name) : corner) lo.trim = q->ink("base", q->ink("wall", l.trim));
          const TownLook *const own_ = shopNow ? gTown.front(shopNow->name) : corner;
          const uint32_t no = shopNow ? (uint32_t)shopNow->name * 7919u + h.seed : h.seed * 31u + i * 13u + (uint32_t)k;
          worn = {own_, own_ ? own_->has("look") ? gTown.style(own_->get("look")) : nullptr : side ? side : row ? &look : gTown.style(place(a, b), (a + b) * .5f, no), no, h.seed * 31u + 7};
          wornWall = l.wall;
          wornBrick = wallOf(l).mat == M_BRICK;
          if (whole(i) && worn.set) lo.G = total;
          if (shopNow && own_ && own_->has("deck")) {
            const float rise = own_->num("deck", 0);
            low_.st = S(0x55504a, M_STONE, .85f);
            flatWall(low_, x0, x1, 0, rise);
            low_.X = low_.X * mTrans({0, rise, 0});
            lo.G -= rise;
          }
          wornSide = corner != nullptr;
          wornOf = nullptr;
          for (auto &q : h.shop)
            if (corner && !wornOf && gTown.front(q.name) == corner) wornOf = &q;
          if (wornOf) shopNow = wornOf;  // the same shop round the corner, not a vacant unit
          if (farView && (mods[k].kind != MD_SHOP || (!worn.own && !worn.set))) m.st = wallOf(l), flatWall(m, x0, x1, dy, l.G + dy);
          signTop = (whole(i) && worn.set) || worn.get("gcor") == "none" ? 1e9f : l.G - .08f - dy;
          module(low_, lo, mods[k], h.seed + (int)(i * 13 + k), 3.4f);
          if (k && row && !l.floors && look.has("lamppiers")) {  // piers between shops rise clear of the parapet
            const float r = std::min(.2f * (x1 - x0), look.num("pier", .4f)), y = total + look.num("up", .5f) + .55f;
            m.st = S(look.ink("lamppiers", l.wall), M_BRICK, .85f, 0, .5f);
            m.bbox({x0 - r, dy, -.33f}, {x0 + r, y, .27f}, 4);
            m.st = S(look.ink("cor", l.trim), M_STONE, .8f);
            m.bbox({x0 - r - .06f, y, -.39f}, {x0 + r + .06f, y + .14f, .33f}, 4);
            if (fine) {
              m.st = S(0xffebbd, M_PLAIN, .46f, .52f);
              m.ball({x0, y + .34f, 0}, {.22f, .22f, .22f}, 7, 4);
            }
          }
          signTop = 1e9f;
          shopNow = wornOf = nullptr;
          if (fine && !(whole(i) && worn.set))
            if (const std::string c = worn.get("gcor"); c != "none") {
              m.st = S(!c.empty() ? (unsigned)strtoul(c.c_str(), nullptr, 16) : own_ ? own_->ink("cor", l.trim) : l.trim, M_STONE, .7f, 0, 1);
              m.bbox({x0, l.G - .08f, 0}, {x1, l.G + .16f, .2f}, 16);
            }
          if (dy < 0) m.st = wallOf(l), flatWall(m, x0, x1, lo.G + dy, lo.G);
          if (whole(i) && lo.G < total) m.st = wallOf(l), flatWall(m, x0, x1, lo.G, total);
        }
        if (wrap && (wrap->has("mandala") || wrap->has("sagi") || wrap->has("pawncorner"))) continue;
        std::vector<const TownLook *> known(mods.size());
        for (size_t k = 0; k < mods.size(); k++)
          if (mods[k].art < 0 && !own.empty()) known[k] = gTown.front(h.shop[-1 - mods[k].art].name);
        vec2 joint{};
        if (house && w > 5 && house->is("corn", "mansard") && !house->has("sidewall")) {
          // The cut across a hip is the bisector of the two walls.
          const auto hip = [&](int j) {
            const vec2 d = l.p[(j + 1) % n] - l.p[j];
            if (len(d) <= 5 || (l.face[j] < FC_STREET && shopsOn(h, (2 * n - 2 - j) % n).empty())) return 0.f;
            const vec2 u = (b - a) * (1 / w), v = norm(d);
            const float turn = j == (i + 1) % n ? cross2(u, v) : cross2(v, u);
            return turn < -.65f && dot(u, v) > -.2f ? -turn / (1 + dot(u, v)) : 0.f;
          };
          joint = {hip((i + n - 1) % n), hip((i + 1) % n)};
        }
        if (side)
          knownFront(m, *side, w, l.G, total, h.seed + i, fine);
        else if (row)
          knownFront(m, look, w, l.G, total, h.seed + i, fine, joint);
        else if (corner)
          knownFront(m, *corner, w, l.G, total, h.seed + i, fine, joint);
        else if (const auto f = std::find_if(known.begin(), known.end(), [](const TownLook *q) { return q; }); lone && f != known.end())
          knownFront(m, **f, w, l.G, total, h.seed + i, fine, joint);  // also over its guests
        else if (wrap && !own.empty())
          knownFront(m, *wrap, w, l.G, total, h.seed + i, fine, joint);  // a different tenant round the corner, under the same roof
        else if (rowed(i))
          townRow(m, l, mods, known, w, total, h.seed + i, fine);
        else if (l.floors && !low)
          townWindows(m, l, w, l.G, total);
        continue;
      }
      if (plain || h.kind == TB_STORE) {
        boxWall(m, h, l, w, total, front, w > 9 && lot(a, b));
        continue;
      }
      if (h.kind == TB_FLATS && front && fine && w > 5) {  // way in
        flatsDoor(m, w * .5f, l.trim, h.seed, .05f);
      }
      if (gable) {  // the pitched roof meets the side wall without a parapet
        edged[i] = true;
        const float up = gable->num("up", .9f);
        if (gable->is("mat", "wood")) {
          m.st = siding(l.wall);
          flatWall(m, 0, w, 0, total + up);
          continue;
        }
        m.st = wallOf(l);
        if (up > 0) flatWall(m, 0, w, total, total + up);
      }
      if (shut(i)) {
        m.st = S(rgb(l.wall) * .85f, M_BRICK, .9f, 0, .5f);
        if (fine) agedWall(m, 0, w, 0, total, 0, .7f);
        else flatWall(m, 0, w, 0, total);
        continue;
      }
      if (l.face[i] == FC_REAR && l.floors && l.floors < 4 && w > 2 && (h.kind == TB_ROW || h.kind == TB_OFFICE) && freeWall(a, b)) {
        const vec2 d = (b - a) * (1 / w), c = (a + b) * .5f + vec2{-d.y, d.x} * 2.2f;
        if (const TownClass t = gTown.at(c.x, c.y); h.kind == TB_ROW && (t == TC_WALK || t == TC_PAVED)) edged[i] = total > std::min(l.G, total) + 2, sideWall(m, l, w, total, h.seed * 17 + i, fine);  // round the corner people walk by: no back door there
        else rearWall(m, l, w, total, h.seed * 17u + i, fine);
        continue;
      }
      m.st = wallOf(l);
      flatWall(m, 0, w, 0, l.floors ? .5f : total);
      if (l.floors) townWindows(m, l, w, .5f, total);
    }
    static const unsigned tar[] = {0x3c3a38, 0x5e5850, 0x8a8a86, 0x6a6a68, 0xa8a8a4};
    townRoof(h, CURB + total, S(tar[h.seed % 5], M_ROOF, .9f));
    const float ph = h.kind == TB_PLANT ? .3f : .7f;
    for (int i = 0; i < n; i++) {  // parapet
      const vec2 a = l.p[i], b = l.p[(i + 1) % n];
      const float w = len(b - a);
      if (w < .3f || edged[i] || (rowed(i) && (l.face[i] >= FC_STREET || !shopsOn(h, (2 * n - 2 - i) % n).empty()))) continue;  // townRow has put up its own
      const vec3 rr{(b.x - a.x) / w, 0, (b.y - a.y) / w};
      MB m = facade({a.x, CURB + total, a.y}, rr, cross(rr, vec3{0, 1, 0}));
      m.st = plain || h.kind == TB_STORE ? S(boxEdge(h), M_METAL, .6f, 0, .2f) : h.kind == TB_ROW ? wallOf(l, .9f) : S(rgb(l.trim) * .95f, M_STONE, .9f, 0, .5f);
      flatWall(m, 0, w, 0, ph);
      m.quad({w, 0, -.25f}, {0, 0, -.25f}, {0, ph, -.25f}, {w, ph, -.25f});
      if (fine) {
        static const unsigned cap[] = {0x55585a, 0x8a8c8a, 0x9a9484, 0x3a3c3e, 0xa8a498};  // sheet metal or tiles on it
        if (h.kind == TB_ROW) m.st = S(cap[h.seed % 5], M_METAL, .6f);
        m.bbox({0, ph, -.3f}, {w, ph + .08f, .06f}, 3);
      }
    }
    if (fine) {
      // Chimney pots and vents set at flat roof height can poke through a slope.
      if (!pitched) roofGear(h, CURB + total, h.seed);
      townSolid(h, 0, CURB + total);
      const TownBox b = townBox(h.p, 0);
      if (!pitched && b.a * b.b > 60)
        for (int k = 0, c = std::min(5, 1 + (int)(b.a * b.b / 220)); k < c; k++) {  // air handlers
          const vec2 q = b.c + b.u * (b.a * r.r(-.55f, .55f)) + vec2{-b.u.y, b.u.x} * (b.b * r.r(-.45f, .45f));
          bool on = false;
          for (auto &pt : h.part) {
            Poly p;
            for (uint8_t i : pt) p.push_back(h.p[i]);
            on |= inside(p, q);
          }
          if (!on) continue;
          MB m = mb();
          m.X = mAt({q.x, CURB + total, q.y}, atan2f(b.u.y, b.u.x));
          m.st = S(0xa8acae, M_METAL, .6f, 0, .4f);
          m.roundBox({0, .8f, 0}, {1.3f, .8f, .9f}, .06f);
        }
    }
    farView = wasFar;
  }
  // The wall shader knows floors of one height only: heights are stretched so that this building's fit.
  static void townWindows(MB &m, const Lot &l, float W, float y0, float y1, float pitch = 3.2f) {
    const bool cur = l.mat == M_CURTAIN;
    const float bay = cur ? 1.6f : pitch, k = std::max(1.f, roundf(W / bay)) * (cur ? 1.6f : 3.2f) / W, u = l.seed * 64.f, f = cur ? 3.9f : 3.4f;
    auto v = [&](float y) { return 2 * f + (y - l.G) / l.F * f; };
    m.st = S(l.wall, l.mat, .9f, 0, l.style / 8.f);
    m.quadUV({0, y0, 0}, {W, y0, 0}, {W, y1, 0}, {0, y1, 0}, {u, v(y0), u + W * k, v(y1)});
  }
  // One mapped block along a shopping street is many narrow houses: each over one or two shops, with its own brick, windows, height and cornice.
  void townRow(MB &m, const Lot &l, const std::vector<Module> &mods, const std::vector<const TownLook *> &known, float W, float total, int seed, bool fine) {
    Rng r(seed * 11 + 5);
    for (size_t i = 0; i < mods.size();) {
      const float x0 = mods[i].x;
      size_t j = i + 1;
      if (known[i]) {  // as it is, over as many of the plain bays beside it as it needs
        while (j < mods.size() && !known[j] && mods[j].x - x0 < known[i]->num("w", 0) - 2) j++;
        const float x1 = j < mods.size() ? mods[j].x : W;
        MB p = m;
        p.X = m.X * mTrans({x0, 0, 0});
        knownFront(p, *known[i], x1 - x0, l.G, total, seed + (int)i, fine);
        i = j;
        continue;
      }
      while (j < mods.size() && !known[j] && (mods[j].x + mods[j].w - x0 < 7.5f || (r.chance(.35f) && mods[j].x + mods[j].w - x0 < 12))) j++;
      if (j < mods.size() && !known[j] && W - mods[j].x < 3) j = mods.size();
      const float x1 = j < mods.size() ? mods[j].x : W, w = x1 - x0;
      MB p = m;
      p.X = m.X * mTrans({x0, 0, 0});
      knownFront(p, plainFront(seed * 5 + (int)i * 7, w, l.floors, l.F), w, l.G, total, seed + (int)i, fine);
      i = j;
    }
  }
  static float e_(int seed, int i) { return ((seed * 31 + i * 17) & 63) / 64.f; }
  // A police station one can walk into. The outline is the real one; what is inside is made up: a counter, desks, cells along the back wall.
  struct Precinct {
    TownBox b;
    vec2 door, in;                       // the way in and which way that is
    std::vector<vec2> desk, post, cell;  // post: where officers stand
  };
  static bool townIn(const TownHouse &h, vec2 q, float r) {  // that far from every wall
    bool in = false;
    for (size_t i = 0, n = h.p.size(); i < n; i++) {
      const vec2 a = h.p[i], b = h.p[(i + 1) % n], e = b - a;
      if ((a.y > q.y) != (b.y > q.y) && q.x < a.x + (q.y - a.y) * e.x / e.y) in = !in;
      if (len(q - a - e * clampf(dot(q - a, e) / std::max(.01f, dot(e, e)), 0, 1)) < r) return false;
    }
    return in;
  }
  static Precinct precinct(const TownHouse &h) {
    Precinct o;
    o.b = townBox(h.p, 0);
    const vec2 a = h.p[h.main % h.p.size()], c = h.p[(h.main + 1) % h.p.size()], d = norm(c - a);
    o.door = (a + c) * .5f;
    o.in = {-d.y, d.x};
    if (!townIn(h, o.door + o.in * 1.5f, .1f)) o.in = o.in * -1.f;
    const vec2 s{-o.in.y, o.in.x};
    Rng r(h.seed);
    for (int k = 2; k < 14; k++)
      for (int i = -6; i <= 6; i++) {
        const vec2 q = o.door + o.in * (k * 3.4f + 3.f) + s * (i * 4.2f);
        if (!townIn(h, q, 1.9f) || i == 0) continue;
        if (!townIn(h, q + o.in * 5.2f, .4f) && o.cell.size() < 7)
          o.cell.push_back(q);
        else if (o.desk.size() < 26 && r.chance(.8f))
          o.desk.push_back(q);
      }
    o.post.push_back(o.door + o.in * 6.4f);
    for (size_t i = 0; i < o.desk.size() && o.post.size() < 8; i += 3) o.post.push_back(o.desk[i] - o.in * 1.35f);
    return o;
  }
  void townPolice(const TownHouse &h, bool fine) {
    const float F = 3.6f, top = CURB + h.H, W_ = 2.6f;
    const unsigned wall = 0xb8a890, trim = 0xe4e0d4;
    const Precinct pl = precinct(h);
    const vec4 sign_ = CarSigns::lawSign[gTown.secondForce(pl.b.c, 200, false)];
    townWalls(h, [&](MB &m, float w, int e, vec3 o, vec3 r) {
      const bool door = e == h.main && w > W_ + 1.5f;
      auto piece = [&](float x0, float x1, float y0, float y1) {
        if (x1 - x0 < .02f) return;
        m.st = S(wall, M_BRICK, .9f, 0, .6f);
        m.bbox({x0, y0, -.3f}, {x1, y1, 0}, 16);
        m.st = S(trim, M_PLAIN, .8f);
        m.quad({x1, y0, -.31f}, {x0, y0, -.31f}, {x0, y1, -.31f}, {x1, y1, -.31f});
        if (fine && y0 < 2) hold(m, {x0, y0, -.3f}, {x1, y1, 0}, SF_BRICK, false);
      };
      const float a = (w - W_) * .5f, b = (w + W_) * .5f;
      if (door) {
        piece(0, a, 0, F);
        piece(b, w, 0, F);
        piece(a, b, 2.7f, F);
        m.st = S(0x16305e, M_METAL, .5f);
        m.bbox({a - .9f, 2.75f, 0}, {b + .9f, 3.45f, .35f}, 16);
        decal(m, {a - .5f, 2.8f, .37f}, {W_ + 1, 0, 0}, {0, .6f, 0}, sign_, .3f, {1, 1, 1});
        if (fine) {  // blue lamps, one each side
          for (float x : {a - .55f, b + .55f}) {
            m.st = S(0x2850ff, M_GLOW, .4f, .6f);
            m.ball({x, 2.35f, .22f}, {.14f, .18f, .14f}, 10, 7);
            const vec3 q = o + r * x + vec3{0, 2.35f, 0} + cross(r, vec3{0, 1, 0}) * .5f;
            lights.push_back({q, rgb(0x3a64ff) * 3.f, 9, {0, 0, 0}, 0});
          }
        }
      } else
        piece(0, w, 0, F);
      Lot l;
      l.seed = h.seed % 60;
      l.mat = M_FACADE;
      l.style = 5;
      l.wall = wall;
      l.G = F;
      l.F = std::max(2.8f, (h.H - F) / std::max(1, h.floors - 1));
      townWindows(m, l, w, F, h.H);
      if (!door && w > 5 && fine) {
        const int n = (int)(w / 5);
        for (int k = 0; k < n; k++) {
          const float x = (k + .5f) * w / n;
          m.st = S(0xffffff, M_WINDOW, .1f);
          m.quadUV({x - .8f, 1.3f, .03f}, {x + .8f, 1.3f, .03f}, {x + .8f, 2.6f, .03f}, {x - .8f, 2.6f, .03f}, {k * 3.1f + .75f, .9f, k * 3.1f + 2.35f, 2.2f});
        }
      }
    });
    townRoof(h, top, S(0x5e5850, M_ROOF, .9f));
    if (!fine) return;
    townRoof(h, CURB + .02f, S(0x9a9c98, M_STONE, .5f, 0, .2f));
    {
      MB m = mb();
      m.st = S(0xd8d8d0, M_PLAIN, .9f, .04f);  // ceiling, seen from below
      for (auto &q : h.part)
        for (size_t i = 1; i + 1 < q.size(); i++) {
          const vec2 a = h.p[q[0]], b = h.p[q[i]], c = h.p[q[i + 1]];
          const float y = CURB + F - .1f;
          m.quad({a.x, y, a.y}, {b.x, y, b.y}, {c.x, y, c.y}, {c.x, y, c.y});
        }
    }
    townSolid(h, CURB + F - .12f, top);
    const vec2 s{-pl.in.y, pl.in.x};
    const float yaw = atan2f(pl.in.y, pl.in.x);
    auto at = [&](vec2 q) {
      MB m = mb();
      m.X = mAt({q.x, CURB + .02f, q.y}, yaw);  // x: further in, z: to the side
      return m;
    };
    auto block = [&](vec2 q, vec3 lo, vec3 hi, int surf) {
      const vec2 c = q + pl.in * ((lo.x + hi.x) * .5f) + s * ((lo.z + hi.z) * .5f);
      solid(SOL_BOX, {c.x, 0, c.y}, {(hi.x - lo.x) * .5f, 0, (hi.z - lo.z) * .5f}, yaw, CURB + lo.y, CURB + hi.y, CURB + hi.y, surf);
    };
    {  // the counter
      const vec2 q = pl.door + pl.in * 5.2f;
      MB m = at(q);
      m.st = S(0x5a3a24, M_WOOD, .5f);
      m.bbox({-.35f, 0, -2.6f}, {.35f, 1.1f, 2.6f});
      m.st = S(0x26282c, M_PLAIN, .3f);
      m.bbox({-.42f, 1.1f, -2.7f}, {.42f, 1.16f, 2.7f});
      block(q, {-.42f, 0, -2.7f}, {.42f, 1.16f, 2.7f}, SF_WOOD);
      MB k = facade({q.x - pl.in.x * .37f - s.x * 1.6f, CURB + .35f, q.y - pl.in.y * .37f - s.y * 1.6f}, {s.x, 0, s.y}, {-pl.in.x, 0, -pl.in.y});
      decal(k, {0, 0, .01f}, {3.2f, 0, 0}, {0, .52f, 0}, sign_, .1f, {1, 1, 1});
    }
    for (vec2 q : pl.desk) {
      MB m = at(q);
      m.st = S(0x8a8478, M_PLAIN, .6f);
      m.bbox({-.4f, .72f, -.8f}, {.4f, .77f, .8f});
      m.st = S(0x5c6064, M_METAL, .5f);
      m.bbox({-.38f, 0, .35f}, {.38f, .72f, .78f});
      m.bbox({-.38f, 0, -.78f}, {.38f, .72f, -.74f});
      m.st = S(0xc8c4b4, M_PLAIN, .6f);  // it is 2002: a big beige screen
      m.roundBox({.05f, 1.0f, -.25f}, {.21f, .2f, .22f}, .03f);
      m.st = S(0x5a8ab0, M_GLOW, .4f, .12f);
      m.bbox({-.172f, .86f, -.41f}, {-.165f, 1.15f, -.09f});
      m.st = S(0xf0eee4, M_PLAIN, .9f);
      m.bbox({-.3f, .77f, .15f}, {.0f, .80f, .4f});
      m.st = S(0x24262a, M_CLOTH, .9f);
      m.bbox({-1.15f, .42f, -.25f}, {-.7f, .5f, .25f});
      m.bbox({-1.2f, .5f, -.25f}, {-1.12f, 1.0f, .25f});
      m.cyl({-.92f, 0, 0}, {-.92f, .42f, 0}, .04f, .04f, 6, false);
      block(q, {-.4f, 0, -.8f}, {.4f, .77f, .8f}, SF_METAL);
    }
    for (vec2 q : pl.cell) {
      MB m = at(q);
      m.st = S(0x4a4e52, M_METAL, .4f, 0, .3f);
      for (float z = -2; z <= 2.01f; z += .16f) m.cyl({0, 0, z}, {0, 3.4f, z}, .022f, .022f, 5, false);
      for (float y : {.1f, 1.2f, 2.4f}) m.bbox({-.03f, y, -2.05f}, {.03f, y + .06f, 2.05f});
      m.st = S(trim, M_PLAIN, .8f);
      m.bbox({0, 0, -2.12f}, {2.8f, 3.45f, -2.02f});
      m.st = S(0x6a6e70, M_METAL, .5f);
      m.bbox({1.7f, .4f, -1.9f}, {2.5f, .5f, 1.4f});
      block(q, {-.05f, 0, -2.05f}, {.05f, 3.4f, 2.05f}, SF_METAL);
      block(q, {0, 0, -2.12f}, {2.8f, 3.4f, -2.02f}, SF_CONCRETE);
    }
    for (int k = 0; k < 9; k++)
      for (int i = -4; i <= 4; i++) {  // tubes in the ceiling
        const vec2 q = pl.door + pl.in * (k * 5.f + 2.5f) + s * (i * 5.f);
        if (!townIn(h, q, 1)) continue;
        MB m = at(q);
        m.st = S(0xf4f8ff, M_GLOW, .5f, .35f);
        m.bbox({-.15f, F - .18f, -.7f}, {.15f, F - .13f, .7f});
        if ((k + i) % 2 == 0) lights.push_back({{q.x, CURB + F - .5f, q.y}, vec3{.9f, .95f, 1} * 3.2f, 9, {0, 0, 0}, 0});
      }
  }
  static bool townFuel(const TownHouse &h) {  // the roof of a petrol station, not just any roof on posts
    if (h.p.empty()) return false;
    for (auto &q : gTown.poi)
      if (q.kind == 1 && len(q.p - h.p[0]) < 62) return true;
    return false;
  }
  void townPumps(const TownHouse &h, const TownBox &b, float y, bool fine) {
    const float yaw = atan2f(b.u.y, b.u.x);
    const int na = std::max(1, std::min(4, (int)(2 * b.a / 6.2f))), nb = b.b > 5.6f ? 2 : 1;
    MB m = mb();
    m.X = mAt({b.c.x, 0, b.c.y}, yaw);
    for (int i = 0; i < na; i++)
      for (int j = 0; j < nb; j++) {
        float x = (i + .5f) / na * 2 * b.a - b.a;
        const float z = nb > 1 ? (j ? .5f : -.5f) * b.b : 0;
        if (nb > 1 && fabsf(fabsf(x) - .6f * b.a) < 1) x += x > 0 ? -1.3f : 1.3f;  // beside the post
        m.st = S(0xc0bcb0, M_STONE, .85f, 0, .5f);
        m.bbox({x - 1.5f, -.6f, z - .55f}, {x + 1.5f, .15f, z + .55f});
        if (!fine) continue;
        const vec3 q = xform(m.X, {x, .14f, z});
        solid(SOL_BOX, {q.x, 0, q.z}, {1.5f, 0, .55f}, yaw, 0, .15f, .15f, SF_CONCRETE);
        Prop pr;
        pr.kind = PR_PUMP, pr.p = q, pr.yaw = yaw;
        props.push_back(pr);
      }
    if (fine)
      for (float x : {-.6f, 0.f, .6f}) lights.push_back({xform(m.X, {x * b.a, y - .4f, 0}), vec3{1, .97f, .9f} * 4.f, 11, {0, -1, 0}, 0});
    townPrice(h, b, fine);
  }
  void townPrice(const TownHouse &h, const TownBox &b, bool fine) {  // what a litre costs, on a pole at the edge of the forecourt nearest to a street
    const float yaw = atan2f(b.u.y, b.u.x);
    float best = 1e9f, far_ = 0;
    vec2 at, dir;
    for (int k = 0; k < 8; k++) {
      const float a = yaw + k * PI / 4;
      const vec2 d{cosf(a), sinf(a)};
      for (float s = std::max(b.a, b.b) * .8f + 3; s < 45; s += 1) {
        const TownClass c = gTown.at(b.c.x + d.x * s, b.c.y + d.y * s);
        if (c != TC_WALK && c != TC_ROAD) continue;
        if (s < best) best = s, dir = d, at = b.c + d * (s - 1.6f), far_ = s;
        break;
      }
    }
    if (far_ <= 0) return;
    if (fine) {
      const TownTile &t = gTown.get(gTown.ix(b.c.x), gTown.iz(b.c.y));
      for (size_t i = 0; i < t.house.size(); i++)
        if (&t.house[i] == &h) return prop(PR_PRICE, {at.x, 0, at.y}, atan2f(dir.y, dir.x), (uint32_t)Wrecks::id(t, (int)i) + 1);
    }
    priceSign(h, {at.x, gTown.lift(at.x, at.y) - h.base, at.y}, dir, fine);
  }
  void priceSign(const TownHouse &h, vec3 at, vec2 dir, bool fine) {
    const Fascia f = h.shop.empty() ? Fascia() : shopLook(h.shop[0]);
    MB s = mb();
    s.X = mAt(at, atan2f(dir.y, dir.x));
    s.st = S(0x8c9094, M_METAL, .5f, 0, .4f);
    for (float x : {-.8f, .8f}) s.bbox({x - .07f, -.5f, -.07f}, {x + .07f, 6.2f, .07f});
    s.st = S(h.shop.empty() ? 0xb8281e : f.bg, M_PLAIN, .45f);
    s.bbox({-1.05f, 4.9f, -.14f}, {1.05f, 6.3f, .14f});
    s.st = S(0x17181c, M_PLAIN, .4f);
    s.bbox({-1.0f, 3.3f, -.13f}, {1.0f, 4.85f, .13f});
    if (!fine) return;
    const vec3 r{dir.x, 0, dir.y}, n{-dir.y, 0, dir.x};
    for (float k : {1.f, -1.f}) {
      MB w = facade(at - r * k, r * k, n * k);
      shopName(w, h.shop.empty() ? "GAS" : gTown.text(h.shop[0].name), h.shop.empty() ? 0 : f.font, 1, 5.6f, .15f, 1.8f, .55f, h.shop.empty() ? 0xffffff : f.fg, .3f);
      shopName(w, "142.9", 0, 1, 4.35f, .14f, 1.7f, .55f, 0xffb030, 1.2f);
      shopName(w, "REGULAR", 0, 1, 3.7f, .14f, 1.5f, .30f, 0xf0f0ea, .3f);
    }
  }
  void townBoards(const TownTile &t) {  // what is there to shop, on posts at the road: by the places the city has on its map
    const uint32_t tile = (uint32_t)(gTown.iz(t.z0 + 1) * gTown.nx + gTown.ix(t.x0 + 1));
    for (size_t i = 0; i < t.fixed.size() && i < 4096; i++)
      if (const auto &q = t.fixed[i]; (q.kind == TownTile::FX_BOARD || q.kind == TownTile::FX_BOARD2) &&
          !(gTown.file == "london-on" && len(q.p - Plaza::highbury) < 4)) {
        // A marker beside the cenotaph isn't a business sign for the nearest
        // address across the road. Keep the memorial grounds clear.
        if (std::any_of(gTown.thing.begin(), gTown.thing.end(), [&](const TownThing &s) {
              const float d = len(q.p - s.p);
              if (d >= 12) return false;
              const TownLook &k = gTown.looks[s.look];
              // Leave the steps below the barber's own board clear too.
              return k.is("type", "cenotaph") || (d < 5 && k.has("clippers"));
            })) continue;
        vec3 foot{q.p.x, gTown.lift(q.p.x, q.p.y) + CURB, q.p.y};
        if (gTown.file == "london-on" && len(q.p - Plaza::southBoard) < 2) {
          for (const auto &p : gTown.plazas) if (p.site == Plaza::SOUTHDALE) southdaleBoard(p, foot, q.yaw);
        } else prop(q.kind == TownTile::FX_BOARD ? PR_BOARD : PR_BOARD_S, foot, q.yaw, (tile << 12 | (uint32_t)i) + 1);
      }
  }
  void townBoard1(const TownTile::Fixed &q) {  // one of them, where it stands at the origin
    {
      const bool big = q.kind == TownTile::FX_BOARD;
      const TownHouse *who = nullptr;
      float best = 60;
      for (int j = gTown.iz(q.p.y - 60); j <= gTown.iz(q.p.y + 60); j++)
        for (int i = gTown.ix(q.p.x - 60); i <= gTown.ix(q.p.x + 60); i++)
          for (auto &h : gTown.get(i, j).house) {
            if (h.y0 > 0 || h.kind == TB_HOUSE || h.kind == TB_SHED || h.kind == TB_CANOPY || (h.shop.empty() && !*gTown.text(h.name))) continue;
            const float worse = h.shop.empty() ? 25 : 0;  // only a name
            for (size_t k = 0; k < h.p.size(); k++) {
              const vec2 a = h.p[k], e = h.p[(k + 1) % h.p.size()] - a;
              if (const float d = len(q.p - a - e * clampf(dot(q.p - a, e) / std::max(.01f, dot(e, e)), 0, 1)) + worse; d < best) best = d, who = &h;
            }
          }
      if (!who) return;
      // The restaurant is identified on the roadside pylon. The arch is blank.
      if (!big && gTown.looks[who->look].has("craftfarmacy")) {
        MB m = mb();
        const Finish rim = S(0x242427,M_METAL,.62f), ink = S(0xf0eee6,M_PLAIN,.82f,.051f);
        m.st = rim;
        m.cyl({0,-.44f,0},{0,2.21f,0},.092f,.092f,10);
        m.box({0,2.35f,0},{1.046f,.445f,.154f});
        m.box({0,3.97f,0},{1.047f,1.14f,.171f});
        for (float s : {-1.f,1.f}) {
          MB panel = facade({0,0,0},{s,0,0},{0,0,s});
          panel.st = ink;
          flatWall(panel,-.97f,.97f,1.972f,2.724f,.16f);
          panel.st = rim;
          for (float y : {2.16f,2.36f,2.56f}) flatWall(panel,-.97f,.97f,y,y+.008f,.164f);
          shopName(panel,"craft",10,-.268f,4.34f,.211f,1.15f,.455f,0xf5efe7,.09f,false);
          shopName(panel,"farmacy",10,0,3.85f,.199f,1.84f,.47f,0xf5efe7,.09f,false);
          shopName(panel,"DISPENSING DELICIOUSNESS",0,0,3.46f,.204f,1.62f,.094f,0xf5efe7,.05f,false);
          // Fluted oyster shell above the y.
          panel.st = ink;
          for (int i=0;i<=5;i++) {
            vec3 a{.78f,4.034f,.192f};
            for (int j=1;j<=12;j++) {
              const float t = j/12.f, u = i*.2f;
              const vec3 b{.78f-.395f*t+(.46f*u-.23f)*sinf(2.64f*t),
                           4.034f+.768f*t+(.186f*u-.093f)*sinf(2.92f*t)+.023f*sinf(22*t),.192f};
              strip(panel,a,b,{0,0,1},i==0 || i==5 ? .018f : .01f);
              a=b;
            }
          }
        }
        return;
      }
      std::vector<std::pair<float, const Town::Shop *>> near_;
      for (auto &s : who->shop) {
        const vec2 a = who->p[(s.wall + 1) % who->p.size()], b = who->p[s.wall % who->p.size()];
        near_.push_back({len(a + (b - a) * s.x - q.p), &s});
      }
      std::sort(near_.begin(), near_.end());
      if (near_.size() > (big ? 6 : 1)) near_.resize(big ? 6 : 1);
      std::vector<Fascia> row;
      for (bool chain : {true, false})  // the big ones on top
        for (auto &s : near_)
          if ((s.second->trade < 'a') == chain) row.push_back(shopLook(*s.second));
      if (row.empty()) row.push_back({'i', gTown.text(who->name), "", 0xe8e6e0, 0x24303a, 0, 0, 5});
      const float dice = fabsf(sinf(q.p.x * 1.7f + q.p.y)), hw = big ? 1.35f + .3f * dice : .85f, top = 1.4f, lo = big ? 2.6f : 1.25f, hi = lo + top + .1f + .55f * (row.size() - 1);
      MB m = mb();
      if (big || dice < .5f) {
        m.st = S(0x4a4c4e, M_METAL, .5f, 0, .2f);
        for (float x : {-1.f, 1.f}) {
          const float u = x * (hw - .25f);
          m.bbox({u - .08f, -.6f, -.08f}, {u + .08f, lo, .08f}, 12);
        }
      } else {
        m.st = S(0x7a4636, M_BRICK, .9f, 0, .5f);
        m.bbox({-hw + .1f, -.6f, -.25f}, {hw - .1f, lo, .25f}, 4);
      }
      m.st = S(0xb0b0ac, M_PLAIN, .6f);
      m.bbox({-hw, lo, -.2f}, {hw, hi, .2f});
      float at = hi - .06f;
      for (size_t i = 0; i < row.size(); i++) {
        const Fascia &f = row[i];
        const float h = i ? .51f : top - .02f;
        m.st = S(f.bg, M_PLAIN, .5f);
        m.bbox({-hw + .07f, at - h, -.25f}, {hw - .07f, at, .25f}, 0);
        for (float k : {1.f, -1.f}) {
          const vec3 r{k, 0, 0};
          MB w = facade(r * -hw, r, vec3{0, 0, k});
          shopName(w, f.name, f.font, hw, at - h * .5f, .28f, 2 * hw - .35f, i ? .34f : .8f, f.fg, .3f);
        }
        at -= h + .04f;
      }
    }
  }
#include "kit_plazas.inc"
#include "kit_baracoa.inc"
  void townBuilding(const TownHouse &h, bool fine) {
    if (h.p.size() == 4 && fabsf(h.p[0].x + 1018) < .6f && fabsf(h.p[0].y - 1343.7f) < .6f &&
        gTown.file == "london-on" && !h.shop.empty() && !strncmp(gTown.text(h.shop[0].name), "BARACOA", 7)) return townBaracoa(h, fine);
    if (townArgyle(h, fine) || townPlaza(h, fine)) return;
    if (h.kind == TB_HOUSE || h.kind == TB_SHED) shopLawn(h);
    if (h.plan.style || h.kind == TB_SHED) {
      mesh.house.push_back(h.p[h.main % h.p.size()]), mesh.now = (uint16_t)mesh.house.size();
      if (h.plan.style) townStyled(h, fine);
      else if (!townKnown(h, fine)) homeShed(h, fine);
      else shopBoards(h, 3.25f);
      mesh.now = 0;
      return;
    }
    if (h.kind != TB_POLICE && townKnown(h, fine)) {
      if (h.kind != TB_HOUSE) shopBoards(h, 3.25f);
      if (h.kind == TB_ROW) citiSouth(h, fine);
      return;
    }
    if (h.kind == TB_POLICE) return townPolice(h, fine);
    if (h.kind == TB_HOUSE) return townHouse(h, fine);
    if (h.kind != TB_CANOPY) {
      townBlock(h, fine);
      if (h.kind == TB_CIVIC || h.kind == TB_STATION) shopBoards(h, 3.6f);  // a library or fire hall has its name on the wall and no shop windows
      return;
    }
    const float y = 5.1f;
    MB m = mb();
    const TownBox b = townBox(h.p, 0);
    m.X = mAt({b.c.x, 0, b.c.y}, atan2f(b.u.y, b.u.x));
    m.st = S(0xe8e8e4, M_PLAIN, .5f);
    m.bbox({-b.a, y, -b.b}, {b.a, y + .9f, b.b});
    m.st = S(0xc4c8ca, M_METAL, .5f, 0, .4f);
    // At pumps they stand on the islands. Drives go right through any other roof: its posts are at the corners.
    const bool fuel = townFuel(h);
    const float px = fuel ? .6f : 1 - std::min(.5f, .4f / b.a), pz = fuel ? .5f : 1 - std::min(.5f, .4f / b.b);
    for (float x : {-px, px})
      for (float z : {-pz, pz}) {
        m.cyl({x * b.a, -1.5f, z * b.b}, {x * b.a, y, z * b.b}, .16f, .16f, 8, false);
        if (fine) {
          const vec3 q = xform(m.X, {x * b.a, 0, z * b.b});
          solid(SOL_CYL, q, {.18f, 0, .18f}, 0, 0, y, y, SF_METAL, true);
        }
      }
    shopCanopy(h, b, y);
    if (fuel) townPumps(h, b, y, fine);
  }
  // ---- what stands along the streets ----
  // The pole at the kerb, concrete to step out onto, and at the busier ones a shelter open to the road.
  void townStop(const TownTile &t, const TownStop &q) {
    if (q.road < 0) return prop(PR_BUSPOLE, q.p + q.d * 2.9f, atan2f(q.d.z, q.d.x), (uint32_t)(q.id + 1)), void();
    const TownRoad &r = gTown.road[q.road];
    const bool core = r.core(), walk = r.town();
    const vec3 in = q.n * -1.f;
    const float low = walk ? 0 : -CURB;  // a country stop: the shoulder is level with the road
    auto pad = [&](float u, float a, float b, float y) {  // u: half its length along the kerb
      MB m = mb();
      m.st = S(0x99958a, M_SIDEWALK, .85f);
      const vec3 A = q.p + q.d * u + in * a, B = q.p - q.d * u + in * a, C = q.p - q.d * u + in * b, D = q.p + q.d * u + in * b;
      vec3 v[4] = {A, B, C, D};
      const uint32_t i0 = (uint32_t)mesh.v.size();
      for (vec3 k : v) m.vert({k.x, y + .012f, k.z}, {0, 1, 0}, {k.x, k.z});
      const bool up = cross(B - A, C - A).y > 0;
      static const int F[2][6] = {{0, 2, 1, 0, 3, 2}, {0, 1, 2, 0, 2, 3}};
      for (int k : F[up]) mesh.i.push_back(i0 + k);
    };
    if (!core) pad(4.2f, .02f, walk ? 1.75f : 1.28f, CURB + low);
    const auto post = [&](vec3 p, float radius) {
      for (auto &f : t.fixed)
        if ((f.kind == TownTile::FX_POLE || f.kind == TownTile::FX_POLELAMP || f.kind == TownTile::FX_LAMP) &&
            len(f.p - vec2{p.x, p.z}) < radius) return true;
      return false;
    };
    const vec3 sign = q.p + in * .55f + q.d * 2.9f;
    prop(PR_BUSPOLE, post(sign, .6f) ? sign - q.d * 1.25f : sign, atan2f(q.d.z, q.d.x), (uint32_t)(q.id + 1));
    const bool measured = !r.walks[0].empty();
    const float back = measured ? q.wait + 2.05f : core ? 1.4f : walk ? 4.6f : 5.2f;
    const vec3 c = q.p + in * back;
    auto clear = [&](vec3 p) {
      const TownClass k = gTown.at(p.x, p.z);
      return !Town::low(k) && k != TC_WATER;
    };
    if (!clear(c + q.d * 2.2f) || !clear(c - q.d * 2.2f) || !clear(c + in * .8f)) return;
    for (auto &h : t.house)
      for (size_t i = 0; i < h.p.size(); i++) {
        const vec2 a = h.p[i], b = h.p[(i + 1) % h.p.size()], e = b - a, w{c.x - a.x, c.z - a.y};
        if (len(w - e * clampf(dot(w, e) / std::max(.01f, dot(e, e)), 0, 1)) < 2.6f) return;
      }
    if (post(c, 2.35f)) return;
    if (!q.shelter) {
      if (!core && r.rank < 5) {
        if (measured) pad(1.4f, q.wait + .8f, back + .3f, CURB);
        prop(PR_BENCH, c - in * .3f, atan2f(q.n.x, -q.n.z));
      }
      return;
    }
    if (!core) pad(2.6f, measured ? q.wait + .8f : walk ? 3.4f : 4, back + .95f, CURB);
    prop(core ? PR_SHELTER_B : PR_SHELTER, c, atan2f(q.n.x, -q.n.z), r.rank <= 3 ? (uint32_t)(ads.board.size() + q.id + 1) : 0);  // its open side is -z
  }
  static bool furnitureFits(int kind, vec3 p, vec3 d, vec3 out) {
    const float half = kind == PR_BENCH || kind == PR_BIKERACK ? 1.05f : .5f;
    const float depth = kind == PR_BIKERACK ? .95f : .45f;
    // The whole stand and a clear strip behind it must fit on the same walk.
    for (int i = -3; i <= 3; i++) {
      const vec3 a = p + d * (i * half / 3);
      for (int j = 0; j <= 12; j++) {
        const vec3 q = a + out * lerp(-depth, depth + 1.5f, j / 12.f);
        if (gTown.at(q.x, q.z) != TC_WALK) return false;
      }
      const vec3 q = a + out * (depth + .75f);
      if (!clearOfHouses({q.x, q.z}, .8f)) return false;
    }
    // A gap between two carriageways can be paved on both sides.
    for (float s = depth + 1.5f; s <= 9; s += .5f) {
      const vec3 q = p + out * s;
      const TownClass k = gTown.at(q.x, q.z);
      if (k == TC_ROAD || k == TC_SETT || k == TC_DECK) return false;
    }
    return true;
  }
  void townFurniture(const TownTile &t, const std::vector<int> &ids) {
    std::vector<TownStop> mine;
    for (auto &q : townStops())
      if (q.p.x >= t.x0 && q.p.z >= t.z0 && q.p.x < t.x0 + Town::T && q.p.z < t.z0 + Town::T) {
        TownStop s = q;
        s.p.y = CURB;
        const auto road = [&](float u) {
          const vec3 c = s.p + s.d * u - s.n * .1f;
          const TownClass k = gTown.at(c.x, c.z);
          return k == TC_ROAD || k == TC_DECK || k == TC_SETT;
        };
        for (int i = 0; i < 36 && (road(0) || road(2.9f) || road(-2.9f)); i++) s.p += s.n * -.25f;  // out to the kerb: a bay or a turning lane is wider than the road
        s.wait = std::max(1.f, s.wait - len(flat(s.p - q.p)));
        mine.push_back(s);
      }
    auto free = [&](vec3 p) {
      const TownClass k = t.at(p.x, p.z);
      if (Town::low(k) || k == TC_WATER || gTown.sunk(p.x, p.z) > .05f) return false;  // the pavement of an underpass is narrow
      if (gTown.onCrossing({p.x, p.z}, 2, true)) return false;
      for (auto &q : mine)
        if (len(flat(p - q.p)) < 5) return false;
      return true;
    };
    for (auto &q : mine) townStop(t, q);
    for (int id : ids) {
      const TownRoad &r = gTown.road[id];
      if (r.high() || r.tunnel()) continue;
      const Junction &A = gMap.node[r.n0], &B = gMap.node[r.n1];
      const bool city = r.core();
      if (r.town() && !t.known)
        townAlong(t, r.p, A.rx + 7, B.rx + 7, r.rank < 4 ? 34.f : 48.f, [&](const TownRun &q, float, int k) {
          const float s = r.rank < 4 && (k & 1) ? -1.f : 1.f;
          const vec3 n{-q.d.z * s, 0, q.d.x * s}, p = q.p + n * (r.hw + .55f) + vec3{0, CURB, 0};
          if (free(p)) prop(PR_LAMP, p, atan2f(-n.z, -n.x));
        });
      if (!city) {
        if (r.town() && !t.known)
          townAlong(t, r.p, A.rx + 12, B.rx + 12, 130, [&](const TownRun &q, float, int k) {
            const vec3 n{-q.d.z, 0, q.d.x}, p = q.p - n * (r.hw + .7f) + vec3{0, CURB, 0};
            if (free(p)) prop(k % 3 ? PR_HYDRANT : PR_MAILBOX, p, atan2f(-n.z, -n.x));
          });
        continue;
      }
      Rng rg(id * 31 + 7);
      static const int kinds[] = {PR_TREE_A, PR_TRASH, PR_METER, PR_TREE_B, PR_BENCH, PR_METER, PR_BIKERACK, PR_TREE_C, PR_MAILBOX, PR_NEWSBOX, PR_METER, PR_PLANTER, PR_HYDRANT, PR_PHONE};
      for (float s : {-1.f, 1.f})
        townAlong(t, r.p, A.rx + 9, B.rx + 9, 8.5f, [&](const TownRun &q, float, int k) {
          const int kind = kinds[(k * 5 + rg.i(3) + (s > 0 ? 4 : 0)) % 14];
          if (!(k % 4) || (r.twin && s < 0)) return;
          const vec3 n{-q.d.z * s, 0, q.d.x * s}, p = q.p + n * (r.hw + (kind == PR_BIKERACK ? 1.15f : .8f)) + vec3{0, CURB, 0};
          const bool in = kind == PR_MAILBOX || kind == PR_NEWSBOX || kind == PR_PHONE;  // used from the pavement
          if (t.known && (kind == PR_HYDRANT || kind == PR_MAILBOX || (kind >= PR_TREE_A && kind <= PR_TREE_C))) return;
          if (free(p) && furnitureFits(kind, p, q.d, n)) prop(kind, p, kind == PR_BIKERACK ? atan2f(q.d.z, q.d.x) : kind == PR_BENCH ? atan2f(-n.x, n.z) : in ? atan2f(n.z, n.x) : atan2f(-n.z, -n.x));
        });
    }
    static const int fk[TownTile::FX_N] = {PR_LAMP, PR_POSTTOP, PR_HYDRANT, PR_POLE, PR_POLELAMP, PR_STOP, PR_YIELD, PR_MAILBOX, PR_BIKERACK, PR_BENCH, PR_TRASH, PR_PHONE, PR_LAMP2, -1, -1, PR_LOTLIGHT};  // the boards: townBoards()
    std::vector<vec3> mast;  // they carry the light of their corner
    std::vector<int> checked;
    for (int id : ids)
      for (int n : {gTown.road[id].n0, gTown.road[id].n1})
        if (gMap.node[n].signal && std::find(checked.begin(), checked.end(), n) == checked.end()) {
          checked.push_back(n);
          for (auto &c : townPosts(n))
            if (c.mast) mast.push_back(flat(c.p));
        }
    // A run of banners down both sides of a street. Only on lamps facing across it.
    const auto banner = [](vec2 p, float yaw) -> uint32_t {
      for (auto &q : gTown.banners) {
        const TownLook &k = gTown.looks[q.look];
        const vec2 u{cosf(q.yaw), sinf(q.yaw)}, d = p - q.p;
        if (fabsf(dot(d, u)) < k.num("d", 50) * .5f && fabsf(dot(d, vec2{-u.y, u.x})) < k.num("w", 24) * .5f && fabsf(cosf(q.yaw - yaw)) < .42f)
          return 2;
      }
      return 0;
    };
    for (auto &q : t.fixed) {
      const vec3 at{q.p.x, 0, q.p.y};
      const int own = abs((int)(q.p.x * 7) * 31 + (int)(q.p.y * 7) * 17);  // what is its own goes by its place
      if (q.kind == TownTile::FX_LAMP && std::any_of(mast.begin(), mast.end(), [&](vec3 m) { return len(m - at) < 6; })) continue;
      if (q.kind == TownTile::FX_BOX && free({at.x, CURB, at.z})) powerBox(q.p, q.yaw, true);
      if (!t.hydro && q.kind == TownTile::FX_POSTTOP && own % 3 == 0) powerBox(q.p, q.yaw, false);
      if (q.kind == TownTile::FX_POLE || q.kind == TownTile::FX_POLELAMP) {
        const int arms = crossarms(q);
        const int k = arms == 2 ? PR_POLE_MAIN : arms ? PR_POLE_NEW : PR_POLE;
        const bool lit = q.kind == TownTile::FX_POLELAMP;
        prop(k + lit, {q.p.x, CURB, q.p.y}, q.yaw, (!t.wired && own / 3 % 4 == 0) | (lit ? banner(q.p, q.yaw) : 0));
        props.back().size.y = q.poleScale();
        continue;
      }
      bool stop = false;
      for (auto &s : mine) stop |= len(flat(s.p) - vec3{q.p.x, 0, q.p.y}) < 1.2f;
      if (q.kind < TownTile::FX_N && fk[q.kind] >= 0 && (!stop || q.kind == TownTile::FX_LAMP)) {
        const bool lamp = q.kind == TownTile::FX_LAMP;
        const uint32_t tag = lamp ? banner(q.p, q.yaw) : 0;
        prop(lamp && !tag && len(q.p) > 850 ? PR_LAMPG : fk[q.kind], {q.p.x, CURB, q.p.y}, q.yaw, tag);
      }
    }
    static const int tk[] = {PR_TREE_A, PR_TREE_B, PR_TREE_C};
    for (auto &q : t.tree)
      if (q.size == 150 && !oddClear(q.p)) plant(tk[q.kind % 3], q);
    townCollection(t, free);
  }
  // On one working day of the week, each neighbourhood on another, what people throw away stands in front of their houses. Last of all props, as they differ from day to day.
  template <class F>
  void townCollection(const TownTile &t, F &&free) {
    const int day = Env::weekday(gEnv.day);
    if (day < 1 || day > 5) return;
    std::vector<vec4> kerb;  // where a lawn or a pavement begins, and away from the road
    for (vec4 e : t.edge[0]) {
      const vec2 a{e.x, e.y}, b{e.z, e.w}, mid = (a + b) * .5f;
      if (len(b - a) < .6f) continue;
      const auto &ids = gTown.roadsIn[(size_t)gTown.iz(mid.y) * gTown.nx + gTown.ix(mid.x)];
      if (std::none_of(ids.begin(), ids.end(), [&](int id) { return offRoad(gTown.road[id], mid) < gTown.road[id].hw + 1.2f; })) continue;  // side of a driveway
      const vec2 d = norm(b - a);
      vec2 n{-d.y, d.x};
      const auto land = [&](float o) {
        const TownClass k = (TownClass)t.hit(mid.x + n.x * o, mid.y + n.y * o);
        return k == TC_WALK || k == TC_GRASS || k == TC_YARD;
      };
      if (!land(.3f)) n = n * -1.f;
      if (land(.3f) && land(1)) kerb.push_back(e);
    }
    for (auto &h : t.house) {
      if (h.kind != TB_HOUSE || !h.shop.empty() || h.p.empty()) continue;
      vec2 c{0, 0};
      for (vec2 p : h.p) c = c + p * (1.f / h.p.size());
      if ((((int)floorf(c.x / 700) * 7 + (int)floorf(c.y / 700) * 3) % 5 + 5) % 5 + 1 != day) continue;
      Rng r(h.seed * 31 + gEnv.day / 7);
      if (r.chance(.22f)) continue;
      float best = 26;
      vec2 at{0, 0}, d{1, 0}, n{0, 1};
      for (vec4 e : kerb) {
        const vec2 a{e.x, e.y}, u = vec2{e.z, e.w} - a, w = c - a, q = a + u * clampf(dot(w, u) / std::max(.01f, dot(u, u)), 0, 1);
        if (const float l = len(c - q); l < best) best = l, at = q, d = norm(u), n = norm(c - q);
      }
      if (best >= 26) continue;
      n = vec2{-d.y, d.x} * (dot(vec2{-d.y, d.x}, n) < 0 ? -1.f : 1.f);
      const float x0 = r.r(-3.5f, 3.5f);
      const auto put = [&](int kind, float x, float o, float turn) {
        const vec2 q = at + d * (x0 + x) + n * o;
        const TownClass k = (TownClass)t.hit(q.x, q.y);
        if ((k == TC_GRASS || k == TC_YARD || k == TC_WALK) && free(vec3{q.x, CURB, q.y})) prop(kind, {q.x, CURB, q.y}, atan2f(-n.x, n.y) + turn);
      };
      float x = 0;
      const float o = gEnv.snow > .5f ? 1.6f : .75f;  // behind the bank
      if (r.chance(.75f)) put(PR_BAGS, x, o, r.r(0, 6)), x += .95f;
      if (r.chance(.35f)) put(PR_CAN, x, o + r.r(-.1f, .15f), r.r(-.4f, .4f)), x += .65f;
      for (int k = r.chance(.8f) + r.chance(.45f); k--;) put(PR_BLUEBOX, x, o + r.r(-.12f, .12f), r.r(-.35f, .35f)), x += .72f;
      if (r.chance(.55f)) put(PR_GREENBIN, x, o + r.r(-.1f, .1f), r.r(-.5f, .5f));
    }
  }
  static constexpr float ARM_HI = 12.4f, ARM_LO = 11.12f;  // crossarms of a pole on a main road
  static int crossarms(const TownTile::Fixed &q) {
    return q.arms >= 0 ? (q.arms & 3) : mainPole(q.p) ? 2 : 0;
  }
  static bool mainPole(vec2 p) {
    for (int id : gTown.roadsIn[(size_t)gTown.iz(p.y) * gTown.nx + gTown.ix(p.x)])
      if (const TownRoad &r = gTown.road[id]; r.rank <= 3 && !r.tunnel() && offRoad(r, p) < 14) return true;
    return false;
  }
  static float offRoad(const TownRoad &r, vec2 p) {  // metres from its middle line
    float best = 1e9f;
    for (size_t i = 0; i + 1 < r.p.size(); i++) {
      const vec2 a{r.p[i].x, r.p[i].z}, e = vec2{r.p[i + 1].x, r.p[i + 1].z} - a, w = p - a;
      best = std::min(best, len(w - e * clampf(dot(w, e) / std::max(.01f, dot(e, e)), 0, 1)));
    }
    return best;
  }
  void powerBox(vec2 p, float yaw, bool mapped) {
    for (int i = 0; i < (mapped ? 1 : 4); i++) {
      const vec2 c = mapped ? p : p + vec2{cosf(yaw + i * PI / 2), sinf(yaw + i * PI / 2)} * 1.3f;
      bool ok = true;
      for (float x : {-.45f, .45f})
        for (float z : {-.45f, .45f}) {
          const TownClass k = gTown.at(c.x + x, c.y + z);
          ok &= k == TC_GRASS || k == TC_YARD;
        }
      if (!ok) continue;
      const mat4 X = mAt({c.x, CURB, c.y}, yaw);
      lump(X, {-.3f, -.1f, -.35f}, {.3f, .8f, .35f}, S(0x9cb4a0, M_PLAIN, .6f));
      solid(SOL_BOX, {c.x, 0, c.y}, {.3f, 0, .35f}, yaw, 0, CURB + .8f, CURB + .8f, SF_METAL);
      return;
    }
  }
  static bool redTree(vec2 p) {  // a dark red maple: one in fifteen, by its place alone. People plant them: none in a wood
    const float k = floorf(p.x) * 7 + floorf(p.y) * 3;
    return k - 15 * floorf(k / 15) < .5f && gTown.at(p.x, p.y) != TC_WOOD;
  }
  static uint8_t leafOwn(vec2 p) { return (uint8_t)((((int)floorf(p.x) * 73) ^ ((int)floorf(p.y) * 151)) & 255) | 1; }  // which tree it is: when it turns and to what colour. The shader has the same for those that stand by themselves
  void plant(int kind, const TownTile::Tree &q) {
    const size_t n = props.size();
    prop(kind, {q.p.x, CURB, q.p.y}, (abs((int)(q.p.x * 3) * 7 + (int)(q.p.y * 3) * 5) % 63) * .1f);
    if (props.size() <= n) return;
    props.back().size = treeSize(kind, q.p, q.size);
    if (vec2 s; gTown.dip(q.p.x, q.p.y, &s) > .15f && len(s) > .05f && !q.green()) props.back().lean = norm(s) * (.05f + .13f * frac_(q.p.x * .37f + q.p.y * .61f));
  }
  void townTrees(const TownTile &t, bool fine) {
    for (auto &q : t.tree) {
      if ((fine && q.size == 150) || doorstep(q.p) || oddClear(q.p) || Mall::approach(q.p)) continue;
      if (!fine && q.size < 95) continue;
      const size_t v0 = mesh.v.size();
      if (q.green()) {
        const int k = q.kind == 5 ? PR_SPRUCE : q.kind == 6 ? PR_SPRUCE_S : PR_CEDAR;
        fine ? plant(k, q) : farSpruce(gTown.up({q.p.x, CURB, q.p.y}), k, treeSize(k, q.p, q.size));
        continue;
      }
      const int k = leafy(q);
      if (fine)  // a thing of its own, to be driven down: the grown ones only by something heavy
        plant(k, q);
      else
        farGrown(gTown.up({q.p.x, CURB, q.p.y}), k, treeSize(k, q.p, q.size));
      if (!fine)
        for (size_t k = v0; k < mesh.v.size(); k++)
          if (mesh.v[k].m[0] == M_LEAF) mesh.v[k].m[2] = leafOwn(q.p), mesh.v[k].m[3] += redTree(q.p) ? 13 : 0;  // as in World::woodMesh
    }
  }
  // A long building has one floor, the ground outside it does not: how far a shop front has to come down between f0 and f1 along the wall from a to b.
  std::vector<vec4> dropped;  // those walls, for townFoot
  float shopDrop(const TownHouse &h, vec2 a, vec2 b, float f0, float f1) {
    if (h.y0 > 0) return 0;
    const vec2 d = b - a, out = vec2{-d.y, d.x} * (1 / std::max(.1f, len(d)));
    float y = 0;
    for (float f : {f0, (f0 + f1) * .5f, f1}) {
      const vec2 q = a + d * f + out * 1.2f;
      y = std::min(y, gTown.lift(q.x, q.y) - h.base);
    }
    if (y > -.12f) return 0;
    const vec2 p = a + d * f0, q = a + d * f1;
    dropped.push_back({p.x, p.y, q.x, q.y});
    return y;
  }
  // Masonry from the foot of a building down to ground that falls away from it.
  void townFoot(const TownHouse &h) {
    const std::vector<vec4> shops = std::move(dropped);
    dropped.clear();
    if (h.y0 > 0 || h.kind == TB_CANOPY) return;
    MB m = mb();
    m.st = S(h.kind == TB_HOUSE || h.kind == TB_SHED ? 0x8e8a82 : 0x9a968c, M_STONE, .9f, 0, .5f);
    const float y = h.base + CURB + .01f;
    for (size_t i = 0; i < h.p.size(); i++) {
      const vec2 a = h.p[(i + 1) % h.p.size()], b = h.p[i], e = b - a;
      const int n = std::max(1, (int)ceilf(len(e) / 8));
      if (len(e) < .06f) continue;
      for (int k = 0; k < n; k++) {
        const vec2 p = a + e * ((float)k / n), q = a + e * ((k + 1.f) / n);
        // A hollow can pass under the middle of a wall even when both ends are buried.
        const vec2 mid = (p + q) * .5f;
        const float low = std::min({gTown.lift(p.x, p.y), gTown.lift(mid.x, mid.y), gTown.lift(q.x, q.y)}) + CURB;
        if (low > y + .02f) continue;
        const float bottom = std::min(y, low) - .4f;
        const float w = len(e);
        std::vector<vec2> gap;  // a shop front comes down here
        for (auto &s : shops) {
          const vec2 c{s.x, s.y}, g{s.z, s.w};
          if (fabsf(cross2(e, c - a)) > .05f * w || fabsf(cross2(e, g - a)) > .05f * w) continue;
          float f0 = (dot(c - p, e) / (w * w)) * n, f1 = (dot(g - p, e) / (w * w)) * n;
          if (f0 > f1) std::swap(f0, f1);
          if (f1 > .001f && f0 < .999f) gap.push_back({std::max(0.f, f0), std::min(1.f, f1)});
        }
        if (!gap.empty()) {
          std::sort(gap.begin(), gap.end(), [](vec2 a, vec2 b) { return a.x < b.x; });
          gap.push_back({1, 1});
          float at = 0;
          for (vec2 g : gap) {
            if (g.x > at + .001f) {
              const vec2 P = p + (q - p) * at, Q = p + (q - p) * g.x;
              m.quad({P.x, bottom, P.y}, {Q.x, bottom, Q.y}, {Q.x, y, Q.y}, {P.x, y, P.y});
            }
            at = std::max(at, g.y);
          }
          continue;
        }
        m.quad({p.x, bottom, p.y}, {q.x, bottom, q.y}, {q.x, y, q.y}, {p.x, y, p.y});
      }
    }
  }
  void townStalls(const TownTile &t) {  // lines on the parking lots
    const auto here = [&](vec2 p) { return p.x >= t.x0 && p.y >= t.z0 && p.x < t.x0 + Town::T && p.y < t.z0 + Town::T; };
    MB m = mb();
    const auto bar = [&](vec2 c, vec2 l, vec2 w) {  // l, w: half its length and width, w to the right of l
      const float y = gTown.lotRise(c);
      const auto at = [&](vec2 q) { return vec3{q.x, y + .008f, q.y}; };
      m.quad(at(c - l + w), at(c + l + w), at(c + l - w), at(c - l - w));
    };
    for (auto &r : gTown.stalls) {
      if (r.p.x < t.x0 - 70 || r.p.y < t.z0 - 70 || r.p.x > t.x0 + Town::T + 70 || r.p.y > t.z0 + Town::T + 70) continue;
      const vec2 w{-r.v.y, r.v.x};
      if (r.worn && here(r.p)) {
        // Two saw cuts filled in with darker asphalt, and splits along the end of the stalls.
        const auto point = [&](float x, float d) { return r.p + r.u * x - r.v * d; };
        m.st = S(0x343339, M_PAINT, .93f);
        bar(point(5.55f, 1.45f), r.v * .83f, w * .51f);
        bar(point(9.44f, 1.83f), r.v * .36f, w * .79f);
        Rng wear(173);
        m.st = S(0x19181a, M_PAINT, .94f);
        const auto split = [&](vec2 a, vec2 b, int n) {
          const vec2 d = (b - a) * (1.f / n), side = norm(vec2{-d.y, d.x});
          vec2 last = a;
          for (int i = 1; i <= n; i++) {
            const vec2 p = a + d * i + side * wear.r(-.052f, .052f);
            const vec2 u = norm(p - last);
            bar((p + last) * .5f, (p - last) * .5f + u * .006f, vec2{-u.y, u.x} * wear.r(.008f, .022f));
            last = p;
          }
        };
        split(point(.24f, .26f), point(5.32f, .18f), 31);
        split(point(2.78f, .22f), point(3.65f, 1.57f), 12);
        split(point(5.67f, 2.31f), point(6.22f, 4.85f), 20);
        split(point(8.48f, 2.17f), point(11.f, 2.52f), 18);
      }
      for (int i = 0; i <= r.n; i++) {
        const vec2 e = r.p + r.u * (i * TownStalls::W), c = e + r.v * (TownStalls::D * .5f);
        const bool blue = r.blue && i < 2;
        if (here(c)) {
          m.st = S(r.yellow ? 0xc8922c : 0xd4d4cc, M_PAINT, .7f);
          bar(c, r.v * (TownStalls::D * .5f), w * .05f);
        }
        const vec2 q = e + r.u * (TownStalls::W * .5f) + r.v * 1.6f;
        if (!blue || !here(q)) continue;
        const float rise = gTown.lotRise(q);
        m.st = S(0x2458a8, M_PAINT, .7f);
        bar(q, r.v * .75f, w * .75f);
        m.st = S(0xe4e4e0, M_PAINT, .7f);  // the wheelchair, as far as one sees it from a car
        const auto up = [&](float x, float y) { return q + w * x - r.v * y; };
        const auto stroke = [&](vec2 a, vec2 b) {
          const vec2 l = (b - a) * .5f;
          const float k = .05f / std::max(.01f, len(l));
          for (vec2 c : {(a + b) * .5f}) {
            const auto P = [&](vec2 z) { return vec3{z.x, rise + .016f, z.y}; };
            const vec2 s{-l.y * k, l.x * k};
            m.quad(P(c - l + s), P(c + l + s), P(c + l - s), P(c - l - s));
          }
        };
        for (int j = 0; j < 7; j++) {
          const float a0 = 2.3f + j * .6f, a1 = a0 + .6f;
          stroke(up(-.06f + cosf(a0) * .32f, -.2f + sinf(a0) * .32f), up(-.06f + cosf(a1) * .32f, -.2f + sinf(a1) * .32f));
        }
        stroke(up(-.1f, .45f), up(-.05f, -.02f)), stroke(up(-.05f, -.02f), up(.22f, -.02f)), stroke(up(.22f, -.02f), up(.36f, -.42f)), stroke(up(-.08f, .2f), up(.18f, .2f));
      }
    }
  }
  // The general terrain is underneath bridge approaches. Measure their
  // actual wedges once so the span in the next tile uses the same foot.
  static float poleBase(vec2 p) {
    const int i = gTown.ix(p.x), j = gTown.iz(p.y);
    const TownTile &t = gTown.get(i, j);
    std::call_once(t.measuredBanks, [&] {
      Kit k;
      for (int id : gTown.roadsIn[j * gTown.nx + i]) {
        const auto &r = gTown.road[id];
        if (r.high()) k.townDeck(t, r, true, false, 24);
      }
      for (auto &r : gTown.rail) {
        if (r.bridge || r.hi.x < t.x0 - 24 || r.hi.y < t.z0 - 24 || r.lo.x >= t.x0 + Town::T + 24 || r.lo.y >= t.z0 + Town::T + 24) continue;
        TownRoad bank{};
        bank.hw = 2.7f;
        bank.p = r.p;
        if (bank.high()) k.townDeck(t, bank, true, true, 24);
      }
      if (k.sol.empty()) return;
      for (auto &q : t.fixed) {
        if (q.kind != TownTile::FX_POLE && q.kind != TownTile::FX_POLELAMP && q.kind != TownTile::FX_LAMP && q.kind != TownTile::FX_GUY) continue;
        const vec3 v = yawDir(q.yaw);
        const vec2 at = q.kind == TownTile::FX_GUY ? q.p + vec2{v.x, v.z} * 4.2f : q.p;
        const float land = gTown.lift(at.x, at.y) + CURB;
        float y = land;
        for (auto &s : k.sol) {
          float u, w;
          if (s.t == SOL_WEDGE && s.local(at.x, at.y, u, w)) y = std::max(y, s.top(u));
        }
        if (y > land) t.raisedPoles.push_back({at.x, y, at.y});
      }
    });
    for (auto &v : t.raisedPoles)
      if (fabsf(v.x - p.x) < .02f && fabsf(v.z - p.y) < .02f) return v.y;
    return gTown.lift(p.x, p.y) + CURB;
  }
  static TownTile::Fixed wirePost(vec2 p) {
    p = gTown.wireEnd(p);
    for (auto &f : gTown.get(gTown.ix(p.x), gTown.iz(p.y)).fixed)
      if ((f.kind == TownTile::FX_LAMP || f.kind == TownTile::FX_POLE || f.kind == TownTile::FX_POLELAMP) && len(f.p - p) < .02f) return f;
    return TownTile::Fixed{p, 0, TownTile::FX_POLE};
  }
  std::map<int, std::vector<vec2>> mastsAt;  // by junction: laying one out takes a while, and every lamp near it asks
  vec2 wireFoot(const TownTile::Fixed &f) {  // on a signal corner, follow the lamp to the mast
    const vec2 p = f.p;
    if (f.kind != TownTile::FX_LAMP) return p;
    for (int id : gTown.roadsIn[(size_t)gTown.iz(p.y) * gTown.nx + gTown.ix(p.x)])
      for (int n : {gTown.road[id].n0, gTown.road[id].n1})
        if (gMap.node[n].signal && len(flat(gMap.node[n].p) - vec3{p.x, 0, p.y}) < 60) {
          const auto [at, fresh] = mastsAt.try_emplace(n);
          if (fresh)
            for (auto &c : townPosts(n))
              if (c.mast) at->second.push_back({c.p.x, c.p.z});
          for (vec2 c : at->second)
            if (len(c - p) < 6) return c;
        }
    return p;
  }
  // The span and its two supports can all have different levels of detail.
  static void farPole(MB m, int arms) {
    const float h = arms < 0 ? 8.f : arms ? (arms == 2 ? ARM_HI : ARM_LO) + .35f : PROPS[PR_POLE].h + .18f;
    m.st = S(arms < 0 ? 0x787f84 : 0x706459, M_PLAIN, .8f);
    m.cyl({0, 0, 0}, {0, h, 0}, .21f, .16f, 3, false);
    for (int i = 0; i < arms; i++) {
      const float y = (i ? ARM_HI : ARM_LO) + .15f;
      m.cyl({-1.16f, y, .15f}, {1.16f, y, .15f}, .12f, .12f, 3, false);
    }
  }
  void farWires(const TownTile &t) {
    MB m = mb();
    for (auto &q : t.fixed) {
      if (q.kind != TownTile::FX_POLE && q.kind != TownTile::FX_POLELAMP && q.kind != TownTile::FX_LAMP) continue;
      const vec2 p = wireFoot(q);
      m.X = mAt({p.x, poleBase(p), p.y}, q.yaw);
      m.X.m[5] *= q.poleScale();
      farPole(m, q.kind == TownTile::FX_LAMP ? -1 : crossarms(q));
    }
    m.X = mat4();
    m.st = S(0x35393e, M_PLAIN, .58f);
    for (auto &q : t.wire) {
      const auto pa = wirePost({q.x, q.y}), pb = wirePost({q.z, q.w});
      const vec2 a = wireFoot(pa), b = wireFoot(pb);
      const float d = len(a - b);
      if (d < .5f) continue;
      const bool lamp = pa.kind == TownTile::FX_LAMP || pb.kind == TownTile::FX_LAMP;
      const auto pin = [&](vec2 p, const TownTile::Fixed &f) {
        const float h = lamp ? 7.f : crossarms(f) ? ARM_LO + .23f : PROPS[PR_POLE].h + .18f;
        return vec3{p.x, poleBase(p) + h * (lamp ? 1.f : f.poleScale()), p.y};
      };
      const vec3 u = pin(a, pa), v = pin(b, pb);
      const vec3 mid = (u + v) * .5f - vec3{0, std::min(1.02f, d * d * .00025f), 0};
      m.cyl(u, mid, .078f, .078f, 3, false);
      m.cyl(mid, v, .078f, .078f, 3, false);
    }
  }
  void townWires(const TownTile &t, int ta, int tb) {
    MB m(&overhead);
    const auto hang = [&](vec2 pa, vec2 pb, bool house, bool hot, bool lead, vec3 a, vec3 b, float sag, float r, int n) {
      overheads.push_back({pa, pb, a, b, sag, r, house, false, hot, lead, (uint32_t)overhead.v.size(), 0});
      m.st = S(0x1c1e20, M_PLAIN, r * 10, 0, 1);  // 1: a wire to the shader, which keeps it from falling between the pixels
      vec3 p = a;
      for (int i = 1; i <= n; i++) {
        const float f = (float)i / n;
        const vec3 q = lerp(a, b, f) - vec3{0, sag * 4 * f * (1 - f), 0};
        m.cyl(p, q, r, r, 3, false);
        p = q;
      }
      overheads.back().nv = (uint32_t)overhead.v.size() - overheads.back().v0;
    };
    const auto tap = [](vec3 base, const TownTile::Fixed &f, float x, float y) {
      return xform(mAt(base, f.yaw), {x, (y + .23f) * f.poleScale(), .15f});
    };
    const auto peak = [](vec3 base, const TownTile::Fixed &f) {
      return base + vec3{0, (PROPS[PR_POLE].h + .18f) * f.poleScale(), 0};
    };
    const auto transformer = [&](vec2 p, vec2 n) {
      const auto f = wirePost(p);
      const vec3 base{p.x, poleBase(p), p.y};
      const vec3 c = base + vec3{n.x * .46f, 9.1f, n.y * .46f};
      overheads.push_back({p, p, c, c, 0, .24f, false, true, true, true, (uint32_t)overhead.v.size(), 0});
      m.st = S(0x8e9492, M_PLAIN, .5f);
      m.cyl(c, c + vec3{0, .92f, 0}, .24f, .24f, 8), m.cyl(c + vec3{0, .92f, 0}, c + vec3{0, 1.0f, 0}, .26f, .25f, 8, false);
      m.st = S(0x5a3a2c, M_PLAIN, .4f);
      const vec3 lug = c + vec3{0, 1.18f, 0};
      m.cyl(c + vec3{0, .92f, 0}, lug, .06f, .045f, 5, false);
      const vec3 pin = crossarms(f) ? tap(base, f, .35f, ARM_LO) : peak(base, f);
      m.st = S(0x1c1e20, M_PLAIN, .18f, 0, 1);
      m.cyl(lug, pin, .018f, .018f, 3, false);
      m.cyl(c, base + vec3{0, 6.6f * f.poleScale(), 0}, .018f, .018f, 3, false);
      m.st = S(0x55585a, M_PLAIN, .6f);
      for (float y : {.2f, .7f}) m.cyl(vec3{p.x, c.y + y, p.y}, c + vec3{0, y, 0}, .035f, .035f, 4, false);
      overheads.back().nv = (uint32_t)overhead.v.size() - overheads.back().v0;
    };
    for (auto &q : t.fixed) {
      if (q.kind == TownTile::FX_TRANSFORMER) transformer(gTown.wireEnd(q.p), {cosf(q.yaw), sinf(q.yaw)});
      if (q.kind != TownTile::FX_RISER && q.kind != TownTile::FX_GUY) continue;
      const auto pole = wirePost(q.p);
      const vec2 p = pole.p;
      const vec3 u = yawDir(q.yaw), base{p.x, poleBase(p), p.y};
      const int arms = crossarms(pole);
      const bool guy = q.kind == TownTile::FX_GUY;
      const vec3 top = base + vec3{0, guy ? 9.7f : 8.5f, 0} + u * (guy ? .1f : .215f);
      vec3 end = base + u * (guy ? 4.2f : .215f);
      end.y = (guy ? poleBase({end.x, end.z}) : base.y) - .24f;
      // The entire fitting belongs to a single cable. Its foot stays put.
      overheads.push_back({p, {end.x, end.z}, top, end, 0, guy ? .012f : .04f, false, false, false, false, (uint32_t)overhead.v.size(), 0, true});
      if (guy) {
        m.st = S(0x414341, M_PLAIN, .12f, 0, 1);
        m.cyl(top, end, .012f, .012f, 3, false);
        m.st = S(0xfbbd1e, M_PLAIN, .5f);
        m.cyl(lerp(end, top, .025f), lerp(end, top, .25f), .036f, .036f, 5, false);
      } else {
        m.st = S(0x939895, M_METAL, .6f);
        m.cyl(end, top, .067f, .067f, 6, false);
        m.st = S(0x414549, M_METAL, .6f);
        for (float f : {.1f, .52f, .95f}) {
          const vec3 c = lerp(end, top, f);
          m.cyl(c - u * .23f, c + u * .06f, .052f, .052f, 4, false);
        }
        m.cyl(top, top + vec3{0, .19f, 0}, .08f, .13f, 6);
        m.st = S(0x1c1e20, M_PLAIN, .22f, 0, 1);
        for (float x : {-1.05f, .35f, 1.05f}) {
          if (!arms && x != .35f) continue;
          const vec3 pin = arms ? tap(base, pole, x, ARM_LO) : peak(base, pole);
          const vec3 elbow = top + u * .25f + vec3{0, .62f, 0} + yawDir(pole.yaw) * (arms ? x * .4f : 0);
          m.cyl(top, elbow, .023f, .023f, 3, false);
          m.cyl(elbow, pin, .02f, .02f, 3, false);
        }
      }
      overheads.back().nv = (uint32_t)overhead.v.size() - overheads.back().v0;
    }
    for (auto &s : t.service) {
      const vec2 p = gTown.wireEnd(s.pole);
      vec3 end = s.wall;
      const float mast = gTown.lift(end) + 3.25f;
      if (mast > end.y) {
        end.y = mast;
        MB post = mb();
        post.st = S(0x6f7374, M_METAL, .5f);
        post.cyl(s.wall - vec3{0, .4f, 0}, end + vec3{0, .08f, 0}, .043f, .043f, 4, false);
      }
      hang(p, {end.x, end.z}, true, false, false, {p.x, poleBase(p) + 6.6f * wirePost(p).poleScale(), p.y}, end, .24f, .014f, 3);
    }
    // Packs without individual services use the nearest eave on each side.
    struct Eave {
      const TownHouse *h;
      float y;
    };
    std::vector<Eave> eave;
    if (!t.wired && !t.wire.empty())
      for (int j = std::max(0, tb - 1); j <= std::min(gTown.nz - 1, tb + 1); j++)
        for (int i = std::max(0, ta - 1); i <= std::min(gTown.nx - 1, ta + 1); i++)
          for (auto &h : gTown.get(i, j).house)
            if (h.kind == TB_HOUSE && h.y0 <= 0 && (houseAge(h) == TA_OLD || houseAge(h) == TA_POSTWAR) && !gTown.looks[h.look].has("facade")) eave.push_back({&h, 0});
    // A nearby house can be on the far side of a court (Cove Road).
    // Don't run a service wire over the playing area. A drop spans at
    // most 25 m, with another 14 m to the centre of a court.
    std::vector<const TownThing *> courts;
    if (!eave.empty())
      for (const auto &q : gTown.thing)
        if (q.p.x > t.x0 - 40 && q.p.x < t.x0 + Town::T + 40 && q.p.y > t.z0 - 40 && q.p.y < t.z0 + Town::T + 40 &&
            gTown.looks[q.look].is("type", "court")) courts.push_back(&q);
    const auto overCourt = [&](vec2 a, vec2 b) {
      for (const auto *q : courts) {
        const vec2 u{cosf(q->yaw), sinf(q->yaw)}, d = b - a, c = q->p - a;
        const bool small = gTown.looks[q->look].is("sport", "pickleball");
        const float L = small ? 6.705f : 11.885f, W = small ? 3.05f : 5.485f;
        // Separating axes of the two sidelines and the wire.
        const vec2 r = c * 2 - d;
        if (fabsf(dot(r, u)) <= 2 * L + fabsf(dot(d, u)) && fabsf(cross2(r, u)) <= 2 * W + fabsf(cross2(d, u)) &&
            fabsf(cross2(c, d)) <= L * fabsf(cross2(d, u)) + W * fabsf(dot(d, u))) return true;
      }
      return false;
    };
    std::vector<vec2> done;
    const auto drops = [&](vec2 p, vec2 n) {
      if (p.x < t.x0 || p.y < t.z0 || p.x >= t.x0 + Town::T || p.y >= t.z0 + Town::T) return;
      for (vec2 q : done)
        if (len(q - p) < 1) return;
      done.push_back(p);
      if (!t.hydro && ((int)floorf(p.x) * 13 ^ (int)floorf(p.y) * 7) % 5 == 0) {
        transformer(p, n);
      }
      for (float s : {-1.f, 1.f}) {
        Eave *best = nullptr;
        vec2 at;
        float bd = 25;
        for (auto &e : eave) {
          const auto &o = e.h->p;
          if (len(o[0] - p) > 60) continue;
          for (size_t i = 0; i < o.size(); i++) {
            const vec2 a = o[i], d = o[(i + 1) % o.size()] - a, w = p - a, c = a + d * clampf(dot(w, d) / std::max(.01f, dot(d, d)), 0, 1);
            if (const float l = len(c - p); l < bd && dot(c - p, n) * s > l * .5f) bd = l, best = &e, at = c;
          }
        }
        if (!best || overCourt(p, at)) continue;
        if (!best->y) {
          const TownHouse &h = *best->h;
          float H = std::max(2.6f, h.H - .4f);
          if (h.old() && !h.plan.style) {  // as townOldHouse(); of the small ones half are lower than the map says
            const TownFront f = townFront(h, TownLook(), true);
            H = .55f + 3.05f * (f.a * f.b * 4 < 85 || oldCottage(h, f) ? 1 : std::max(1, std::min(3, h.floors)));
          }
          best->y = h.base + CURB + H - .2f;
        }
        hang(p, p, true, false, false, {p.x, poleBase(p) + 6.75f, p.y}, {at.x, best->y, at.y}, .3f, .014f, 3);
      }
    };
    for (auto &q : t.wire) {
      const auto pa = wirePost({q.x, q.y}), pb = wirePost({q.z, q.w});
      const vec2 A = wireFoot(pa), B = wireFoot(pb);
      const float L = len(B - A);
      if (L < .5f) continue;
      const vec3 a{A.x, poleBase(A), A.y}, b{B.x, poleBase(B), B.y}, d = norm(flat(b - a)), n{-d.z, 0, d.x};
      const auto wire = [&](vec3 x, vec3 y, float r, float slack, bool hot = false, bool lead = false) {
        const float sag = std::min(1.02f, L * L * slack);
        hang(A, B, false, hot, lead, x, y, sag, r, sag < .12f ? 2 : sag < .42f ? 3 : sag < .78f ? 4 : 5);
      };
      if (pa.kind == TownTile::FX_LAMP || pb.kind == TownTile::FX_LAMP) {
        wire(a + vec3{0, 7.f, 0}, b + vec3{0, 7.f, 0}, .015f, .0003f, true, true);
        continue;
      }
      // Use the pins on the actual arm even when the street turns.
      const auto pin = [&](vec3 p, const TownTile::Fixed &f, float side, float y) {
        const float x = side == 0 ? .35f : side * (dot(yawDir(f.yaw), n) < 0 ? -1.05f : 1.05f);
        return tap(p, f, x, y);
      };
      const int ma = crossarms(pa), mb_ = crossarms(pb);
      if (ma && mb_) {
        for (float y : {ARM_LO, ARM_HI}) {
          if (y == ARM_HI && std::min(ma, mb_) < 2) break;
          for (float side : {-1.f, 0.f, 1.f})
            wire(pin(a, pa, side, y), pin(b, pb, side, y), .014f, .00025f, true, y == ARM_LO && side > 0);
        }
      } else {
        wire(ma ? pin(a, pa, 0, ARM_LO) : peak(a, pa), mb_ ? pin(b, pb, 0, ARM_LO) : peak(b, pb), .014f, .00025f, true, true);
      }
      for (float h : {6.6f, 6.37f}) {
        if ((pa.byRail() && pb.byRail()) || (h < 6.5f && std::min(ma, mb_) < 2)) break;
        const vec3 offset{0, h, 0};
        wire(a + offset * pa.poleScale(), b + offset * pb.poleScale(), h > 6.5f ? .029f : .019f, h > 6.5f ? .0004f : .00055f);
      }
      if (!t.wired) drops(A, {n.x, n.z}), drops(B, {n.x, n.z});
    }
  }
  struct Bow;  // kit_landmarks.inc
  static std::vector<Bow> bowsAt(const TownTile &t) {
    std::vector<Bow> o;
    for (auto &q : gTown.thing)
      if (q.p.x > t.x0 - 60 && q.p.y > t.z0 - 60 && q.p.x < t.x0 + Town::T + 60 && q.p.y < t.z0 + Town::T + 60 && gTown.looks[q.look].is("type", "bowstring")) o.emplace_back(q, gTown.looks[q.look]);
    return o;
  }
  // The walls of a tile, open where people walk onto an iron bridge: the city measured them as they stood before the walk was hung there.
  template <class W_>
  static std::vector<W_> openWalls(const std::vector<W_> &in, const std::vector<Bow> &bows) {
    if (bows.empty()) return in;
    std::vector<W_> out;
    for (auto &w : in) {
      W_ run = w;
      run.p.clear();
      const auto end = [&] {
        if (run.p.size() > 1) out.push_back(run);
        run.p.clear();
      };
      bool cut = false;
      for (size_t i = 0; i + 1 < w.p.size(); i++) {
        const vec2 a = w.p[i], d = w.p[i + 1] - a;
        const int n = std::max(1, (int)ceilf(len(d) / .3f));
        for (int k = i ? 1 : 0; k <= n; k++) {
          const vec2 q = a + d * ((float)k / n);
          if (std::any_of(bows.begin(), bows.end(), [&](const Bow &b) { return b.walk(q); })) cut = true, end();
          else run.p.push_back(q);
        }
      }
      if (cut) end();
      else out.push_back(w);
    }
    return out;
  }
  static unsigned ledgeColour(int look) {
    static const unsigned col[] = {0x9d978e, 0x8a8680, 0xa9a296, 0x7d7468, 0x8e6a58, 0x74493a, 0xaa9c84, 0x7e837a, 0x58443a};  // from 5 on the noise walls, see townNoise
    return col[look];
  }
  static Mat ledgeMat(int look) { return look == 4 || look == 5 || look == 8 ? M_BRICK : M_STONE; }
  // Low walls and ledges, as the city has mapped them. Their tops follow the ground and can be ground. They stand in stretches of some 2.5 m, each a PR_LEDGE.
  void townLedges(const TownTile &t) {
    static const char *name[] = {"Granite Ledge", "Garden Wall", "Limestone Ledge", "Old Stone Wall", "Brick Wall"};
    if (t.wall.empty()) return;
    // The museum forecourt is level here. The short retaining wall
    // mapped along the stairs would run diagonally across both doors.
    std::vector<vec2> entries;
    for (const auto &h : t.house)
      if (h.p.size() == 4 && gTown.looks[h.look].is("archaeology", "doors"))
        entries.push_back((h.p[0] + h.p[2]) * .5f);
    // At Storybook Gardens two short returns of the planting beds
    // span the gate. Leave the walk open between their long sides.
    std::vector<vec2> gates;
    for (const auto &h : t.house)
      if (gTown.looks[h.look].has("castle"))
        for (size_t i = 0; i < h.p.size(); ++i) {
          const vec2 a = h.p[(i + 1) % h.p.size()], d = h.p[i] - a;
          if (len(d) > 11 && len(d) < 13 && facesBearing(norm(vec3{d.x, 0, d.y}), 277))
            gates.push_back(a + norm(d) * 6.8f);
        }
    for (auto &w : openWalls(t.wall, bowsAt(t))) {
      if (w.p.size() < 2) continue;
      if (w.kind == 4 && w.p.size() == 2 && std::any_of(gates.begin(), gates.end(), [&](vec2 c) {
            return len(w.p[0] - c) < 4.1f && len(w.p[1] - c) < 4.1f;
          })) continue;
      if (w.kind == 3 && w.p.size() == 2 && std::any_of(entries.begin(), entries.end(), [&](vec2 c) {
            return len(w.p[0] - c) < 7 && len(w.p[1] - c) < 7;
          })) continue;
      const vec2 e = w.p[0];
      // The terraces replace the surveyed garden walls, up to the restaurant.
      if (gTown.terrace.on && MasonBank::garden(e) && MasonBank::garden(w.p.back())) continue;
      // The planters at the south steps replace both surveyed ledges.
      if (auto p = Mall::nearby(e); p && p->seed == 62131) {
        vec3 a = p->at(p->doors[5].at);
        if (len(e - vec2{a.x, a.z}) < 13 && len(w.p.back() - vec2{a.x, a.z}) < 13) continue;
      }
      Rng r((int)(e.x * 7) * 31 + (int)(e.y * 7));
      const bool core = len(e) < 900;
      const int c = core ? (r.chance(.6f) ? 0 : 2) : r.i(5);
      const float h = w.kind == 1 ? r.r(.7f, .95f) : core ? r.r(.42f, .58f) : r.r(.4f, .7f), hw = .17f;
      struct At {
        vec2 p, o;  // o: from the middle to its left face
        float y;
        bool cut;  // one stretch ends here and the next begins
      };
      std::vector<At> at;
      const auto nrm = [&](size_t i) { return norm(w.p[std::min(i + 1, w.p.size() - 1)] - w.p[i ? i - 1 : 0]); };
      float run = 0;
      for (size_t i = 0; i < w.p.size(); i++) {
        const vec2 d = nrm(i), o{-d.y * hw, d.x * hw};
        const At q{w.p[i], o, gTown.lift(w.p[i].x, w.p[i].y) + CURB + h, false};
        if (i) {
          const At was = at.back();
          const float L = len(q.p - was.p);
          if (L < .05f && i + 1 < w.p.size()) continue;
          const int n = std::max(1, (int)lrintf(L / 2.5f));
          for (int k = 1; k <= n; k++) {
            const float f = (float)k / n;
            run += L / n;
            const bool cut = run > 1.9f;
            if (cut) run = 0;
            at.push_back({lerp(was.p, q.p, f), lerp(was.o, q.o, f), lerp(was.y, q.y, f), cut});
          }
        } else
          at.push_back(q);
      }
      const size_t N = at.size();
      if (N < 2) continue;
      at[0].cut = at[N - 1].cut = true;
      MB m(&walls);
      const Mat mat = c == 4 ? M_BRICK : M_STONE;
      std::vector<vec3> side[2];
      const int rail0 = (int)rails.size();
      const auto L_ = [&](size_t i, float s) { return vec3{at[i].p.x + at[i].o.x * s, at[i].y, at[i].p.y + at[i].o.y * s}; };
      for (size_t i = 0; i + 1 < N;) {
        Ledge g{};
        g.h = h, g.look = c, g.sol = (int)sol.size(), g.rail = rail0, g.p0 = (int)side[0].size(), g.v0 = (uint32_t)walls.v.size();
        g.a = {at[i].p.x, at[i].y - h, at[i].p.y};
        const size_t from = i;
        do {
          const vec3 a = L_(i, -1), b = L_(i + 1, -1), c_ = L_(i + 1, 1), d = L_(i, 1), y{0, h + .5f, 0};
          const float L = len(at[i + 1].p - at[i].p);
          for (int k = 0; k < 2; k++) {  // where two stretches meet, each has a point of its own: one can go and the other stay
            const float s = k ? -1.f : 1.f;
            const vec3 u = (L_(i + 1, s) - L_(i, s)) * std::min(.4f, .006f / std::max(L, .01f));
            if (i == from) side[k].push_back(L_(i, s) + (i ? u : vec3{0, 0, 0}));
            side[k].push_back(L_(i + 1, s) - (at[i + 1].cut && i + 2 < N ? u : vec3{0, 0, 0}));
          }
          m.st = S(ledgeColour(c), mat, .85f, 0, .6f);
          m.quad(a - y, b - y, b, a), m.quad(b - y, a - y, a, b);
          m.quad(c_ - y, d - y, d, c_), m.quad(d - y, c_ - y, c_, d);
          if (i == from) m.quad(d - y, a - y, a, d), m.quad(a - y, d - y, d, a);
          if (at[i + 1].cut) m.quad(b - y, c_ - y, c_, b), m.quad(c_ - y, b - y, b, c_);
          m.st = S(rgb(ledgeColour(c == 4 ? 0 : c)) * 1.12f, M_STONE, .6f, 0, .4f);
          const uint32_t v = (uint32_t)walls.v.size();
          for (vec3 q : {a, b, c_, d}) m.vert(q, {0, 1, 0}, {q.x, q.z});
          const bool up = cross(b - a, c_ - a).y < 0;
          for (int k : up ? std::initializer_list<int>{0, 2, 1, 0, 3, 2} : std::initializer_list<int>{0, 1, 2, 0, 2, 3}) walls.i.push_back(v + k);
          const vec2 k = (at[i].p + at[i + 1].p) * .5f, u = at[i + 1].p - at[i].p;
          const bool back = b.y < a.y;
          solid(SOL_WEDGE, {k.x, 0, k.y}, {L * .5f, 0, hw}, atan2f(u.y, u.x) + (back ? PI : 0), std::min(a.y, b.y) - h - .6f, std::min(a.y, b.y), std::max(a.y, b.y) + .001f, c == 4 ? SF_BRICK : SF_CONCRETE, true);
          i++;
        } while (!at[i].cut);
        g.b = {at[i].p.x, at[i].y - h, at[i].p.y};
        g.p1 = (int)side[0].size(), g.nsol = (int)sol.size() - g.sol, g.nv = (uint32_t)walls.v.size() - g.v0;
        const vec3 mid = (g.a + g.b) * .5f, u = g.b - g.a;
        const size_t had = props.size();
        prop(PR_LEDGE, mid, atan2f(u.z, u.x));
        if (props.size() > had) props.back().ledge = (int)ledges.size();
        ledges.push_back(g);
      }
      for (auto &s : side) rail(s, SF_CONCRETE, name[c]);
    }
  }
  // What is left of a stretch 2.4 m long: along x, its foot at 0. No higher than a car rides up.
  static Mesh ledgeRubble(int look, int seed) {
    Mesh o;
    MB m(&o);
    Rng r(seed * 97 + look * 13 + 5);
    const Mat mat = ledgeMat(look);
    const vec3 col = rgb(ledgeColour(look));
    vec3 p[9][5];
    for (int i = 0; i < 9; i++)
      for (int j = 0; j < 5; j++) {
        const float u = i / 8.f, v = j / 4.f * 2 - 1, k = (1 - v * v) * std::min(1.f, 5 * std::min(u, 1 - u) + .25f);
        p[i][j] = {(u - .5f) * 2.5f + r.r(-.05f, .05f), k * r.r(.05f, .12f) - .03f, v * (.42f + r.r(-.08f, .10f))};
      }
    m.st = S(col * .86f, M_STONE, .95f, 0, .3f);
    for (int i = 0; i < 8; i++)
      for (int j = 0; j < 4; j++) m.quad(p[i][j], p[i][j + 1], p[i + 1][j + 1], p[i + 1][j]), m.quad(p[i + 1][j], p[i + 1][j + 1], p[i][j + 1], p[i][j]);
    for (int i = 0; i < 26; i++) {
      const bool big = i < 7;
      const vec3 h = mat == M_BRICK && !big ? vec3{.105f, .035f, .05f} : big ? vec3{r.r(.12f, .24f), r.r(.05f, .08f), r.r(.09f, .15f)} : vec3{r.r(.03f, .09f), r.r(.02f, .05f), r.r(.03f, .07f)};
      const float z = r.r(-1, 1);
      m.st = S(col * r.r(.82f, 1.1f), mat, .9f, 0, .5f);
      m.X = mTrans({r.r(-1.2f, 1.2f), .02f + .07f * (1 - fabsf(z)), z * fabsf(z) * (big ? .4f : .75f)}) * mQuat(qmul(qaxis({0, 1, 0}, r.r(0, 6.28f)), qaxis(norm(vec3{r.r(-1, 1), .1f, r.r(-1, 1)}), r.r(-.45f, .45f))));
      m.box({0, 0, 0}, h);
    }
    return o;
  }
  // A panel of a noise wall that has had one blow: a bite out of its top and the core laid bare, one long, high and wide as World::block.
  static Mesh ledgeTorn(int look) {
    Mesh o;
    MB m(&o);
    static const float h[] = {1, 1, .93f, .80f, .84f, .62f, .47f, .52f, .41f, .58f, .55f, .74f, .71f, .90f, .97f, 1};
    const vec3 col = rgb(ledgeColour(look));
    const int n = sizeof h / sizeof *h;
    for (int i = 0; i < n; i++) {
      const float a = (float)i / n - .5f, b = (i + 1.f) / n - .5f;
      m.st = S(col, ledgeMat(look), .9f, 0, .6f);
      m.bbox({a, -.15f, -.5f}, {b, h[i], .5f}, 1 | 2 | 4 | 8);
      m.st = S(col * .55f, M_STONE, .95f, 0, .3f);  // broken faces
      m.quad({a, h[i], .5f}, {b, h[i], .5f}, {b, h[i], -.5f}, {a, h[i], -.5f});
      if (i && h[i] != h[i - 1]) {
        const float lo = std::min(h[i], h[i - 1]), hi = std::max(h[i], h[i - 1]);
        m.quad({a, lo, .5f}, {a, lo, -.5f}, {a, hi, -.5f}, {a, hi, .5f}), m.quad({a, lo, -.5f}, {a, lo, .5f}, {a, hi, .5f}, {a, hi, -.5f});
      }
    }
    return o;
  }
  void townTile(int a, int b, bool fine) {
    const TownTile &t = gTown.get(a, b);
    const auto &ids = gTown.roadsIn[(size_t)b * gTown.nx + a];
    farView = !fine;
    steps.clear();
    for (int j = std::max(0, b - 1); j <= std::min(gTown.nz - 1, b + 1); j++)
      for (int i = std::max(0, a - 1); i <= std::min(gTown.nx - 1, a + 1); i++)
        for (auto &h : gTown.get(i, j).house)
          if (isChurch(h))
            if (Church c = churchPlan(h); c.open) steps.push_back(std::move(c));
    if (fine) {  // first, so that the road under them need not be drawn twice
      const Mark from = mark();
      for (int id : ids)
        if (!gTown.road[id].high() && !gTown.road[id].atop) townWear(t, gTown.road[id], id);
      drape(from);
      const Mark top = mark();
      for (int id : ids)
        if (!gTown.road[id].high() && gTown.road[id].atop) townWear(t, gTown.road[id], id);
      drape(top, false, true);
    }
    townLand(t, fine);
    townRoads(t, ids, fine);
    townRails(t, fine);
    townHighway(t, fine);
    townUnder(t, fine);
    for (size_t i = 0; i < t.house.size(); i++) townStands(t, (int)i, fine);
    townThings(t, fine);
    townRoadside(t, fine);
    townOdds(t, fine);
    townPast(t, fine);
    townOval(t, fine);
    masonBank(t, fine);
    townTrees(t, fine);
    townGrid(t, fine);
    if (!fine) farWires(t);
    if (fine) {
      const Mark m = mark();
      townFurniture(t, ids);
      townStalls(t);
      homeGrounds(t);
      townYards(t);
      townDocks(t);
      townAprons(t);
      drape(m);
      townWorks(t, ids);
      townFences(t);
      townCorners(t);
      deadEndsIn(t.x0, t.z0);
      townSignposts(t, ids);
      for (auto &q : props) {
        if (isPole(q.kind) || q.kind == PR_LAMP || q.kind == PR_LAMPG) q.p.y = poleBase({q.p.x, q.p.z});
        else q.p.y += gTown.lift(q.p);
      }
      townSignals(t);  // knows its heights, as do the others
      townWires(t, a, b);
      townBoards(t);
      adBoards(t);
      townLedges(t);
    }
    waterPlaces(t);
    sportPlaces(t);
    if (!farView && fairTown() && fairAt(0, 0).x >= t.x0 && fairAt(0, 0).y >= t.z0 && fairAt(0, 0).x < t.x0 + Town::T && fairAt(0, 0).y < t.z0 + Town::T) fairSolids();
    farView = false;
  }
  // Seen beyond the tiles that are loaded: land by colour, and whatever is tall.
  void townHorizon() {
    MB m = mb();
    const float C = 128;
    const int k = (int)C / 8;
    const int W_ = (int)((gTown.x1 - gTown.x0) / C) + 1, H_ = (int)((gTown.z1 - gTown.z0) / C) + 1;
    std::vector<float> low((size_t)W_ * H_);  // below all that is built there
    for (int b = 0; b < H_; b++)
      for (int a = 0; a < W_; a++) {
        float y = 1e9f;
        const float x = gTown.x0 + a * C, z = gTown.z0 + b * C;
        for (float j = -C; j <= C; j += 32)
          for (float i = -C; i <= C; i += 32) y = std::min(y, std::min(gTown.lift(x + i, z + j), gTown.waterAt(x + i, z + j) + 2.2f));  // lift(), not land(): it must stay under the bottom of a cut
        low[(size_t)b * W_ + a] = y - 3.4f;
      }
    auto Y = [&](float x, float z) { return low[(size_t)clampf(roundf((z - gTown.z0) / C), 0, H_ - 1.f) * W_ + (size_t)clampf(roundf((x - gTown.x0) / C), 0, W_ - 1.f)]; };
    auto sheet = [&](float X0, float Z0, float X1, float Z1) { m.quad({X0, Y(X0, Z1), Z1}, {X1, Y(X1, Z1), Z1}, {X1, Y(X1, Z0), Z0}, {X0, Y(X0, Z0), Z0}); };
    for (float z = gTown.z0; z < gTown.z1; z += C)
      for (float x = gTown.x0; x < gTown.x1; x += C) {
        vec3 c{0, 0, 0};
        for (int j = 2; j < k; j += 5)
          for (int i = 2; i < k; i += 5) {
            const Finish f = townGround(gTown.rough(x + i * 8, z + j * 8));
            c += f.mat == M_GRASS ? f.col * vec3{.60f, .60f, .52f} : f.col;  // as dark as the shader makes a lawn near by
          }
        m.st = S(c * (1 / 9.f), M_PLAIN, .95f, 0, .33f);  // .33: painted by World::farPicture
        sheet(x, z, x + C, z + C);
      }
    m.st = S(0x464b26, M_PLAIN, .95f);
    const size_t out = mesh.v.size();
    const float E = 5000;
    for (float x = gTown.x0; x < gTown.x1; x += C) sheet(x, gTown.z0 - E, x + C, gTown.z0), sheet(x, gTown.z1, x + C, gTown.z1 + E);
    for (float z = gTown.z0; z < gTown.z1; z += C) sheet(gTown.x0 - E, z, gTown.x0, z + C), sheet(gTown.x1, z, gTown.x1 + E, z + C);
    for (float x : {gTown.x0 - E, gTown.x1})
      for (float z : {gTown.z0 - E, gTown.z1}) sheet(x, z, x + E, z + E);
    for (size_t i = out; i < mesh.v.size(); i++) mesh.v[i].p.y -= 10, mesh.v[i].c[3] = 0;  // under the hills of edge.h, and it goes out with them
  }
  void townTowers(const TownTile *) {
    MB m = mb();
    for (auto &t : gTown.tower) {
      const vec2 u = t.p[1] - t.p[0], v = t.p[2] - t.p[1], c = (t.p[0] + t.p[2]) * .5f;
      m.X = mAt({c.x, 0, c.y}, atan2f(u.y, u.x));
      static const unsigned w[] = {0x9a8e76, 0x86888a, 0xa88c5c, 0x76868e};
      const TownLook &k = gTown.looks[t.look];
      if (k.is("facade", "curtain"))
        m.st = S(0x6a7478, M_CURTAIN, .9f, 0, k.num("glass", 2) / 8.f);
      else
        m.st = S(k.ink("wall", w[t.seed % 4]), M_FACADE, .9f, 0, 2 / 8.f);
      m.bbox({-len(u) * .46f, t.y0, -len(v) * .46f}, {len(u) * .46f, t.h - .5f, len(v) * .46f}, 4);
    }
  }
  // ---- traffic lights: a mast on the far right of every way into a junction, a short post on the near right ----
  struct TownPost {
    vec3 p;
    float yaw;
    bool mast;
    int phase, name;  // name: of the street he comes along
    bool core;
  };
  static std::vector<TownPost> townPosts(int node) {
    std::vector<TownPost> o;
    if (!gMap.node[node].signal) return o;
    // Where divided roads meet, lay out all corners in the same order.
    // Cars between the two halves have passed the lights already.
    std::vector<int> group{node};
    for (size_t i = 0; i < group.size(); i++) {
      const Junction &j = gMap.node[group[i]];
      for (auto lanes : {&j.in, &j.out})
        for (int id : *lanes) {
          const Lane &l = gMap.lane[id];
          if (l.right >= 0 || !inBox(l)) continue;
          const int other = l.n0 == group[i] ? l.n1 : l.n0;
          if (std::find(group.begin(), group.end(), other) == group.end()) group.push_back(other);
        }
    }
    std::sort(group.begin(), group.end());
    std::vector<int> ways;
    for (int n : group)
      for (int l : gMap.node[n].in) {
        const Lane &q = gMap.lane[l];
        if (q.right < 0 && !inBox(q)) ways.push_back(l);
      }
    std::vector<vec3> taken;
    // Give the overhead signals first choice of the corners. On a wide
    // cross street the far kerb can be several metres beyond the junction.
    for (bool mast : {true, false}) for (int l : ways) {
      const Lane &q = gMap.lane[l];
      const Junction &j = gMap.node[q.n1];
      vec3 d;
      const vec3 stop = gMap.at(l, q.len, &d);
      d = norm(flat(d));
      const vec3 r{-d.z, 0, d.x};
      const Road &rd = gMap.road[q.road];
      const auto clear = [&](vec3 p) {
        const TownClass k = gTown.at(p.x, p.z);
        return !Town::low(k) && k != TC_WATER && k != TC_HARD;
      };
      const auto fits = [&](vec3 p) {
        if (!clear(p) || !clear(p - r * .28f) || !clear(p + d * (mast ? -.28f : .28f))) return false;
        for (vec3 x : taken) if (len(flat(x - p)) < 1.6f) return false;
        const vec2 at{p.x, p.z};
        // Keep the ramp and the first few paces beyond it open.
        if (gTown.onCrossing(at, 3, false)) return false;
        const auto &tile = gTown.get(gTown.ix(p.x), gTown.iz(p.z));
        for (auto &f : tile.fixed)
          if ((!mast || f.kind != TownTile::FX_LAMP) && len(f.p - at) < 1) return false;
        return tile.clearOfHouses(at, .6f);
      };
      float farSide = j.rx;
      for (int n : group) {
        const Junction &next = gMap.node[n];
        const vec3 gap = flat(next.p - j.p);
        if (fabsf(dot(gap, r)) < rd.hw + 3) farSide = std::max(farSide, dot(gap, d) + next.rx);
      }
      const vec3 base = j.p + d * (mast ? farSide + 1.2f : -j.rx - 2.6f) + r * (rd.hw + .9f);
      bool found = false;
      int first = -1;
      vec3 best{};
      // The far side can narrow or bend back across the approach.
      // Look inward too, keeping the mast to the right of the last lane.
      for (int step = 0; step <= (mast ? 23 : 14) && !found && (first < 0 || step <= first + 3); step++)
        for (int side = mast ? -std::min(step, 5) : 0; side <= std::min(step, 14); side++) {
          const vec3 p = base + r * (.9f * side) + d * ((mast ? 1.25f : -.9f) * (step - abs(side)));
          if (side < 0 && dot(p - stop, r) < .5f) continue;
          if (!fits(p)) continue;
          // Even with the pole clear, the short arm can reach the eaves
          // (Lilley's Corners). Prefer a nearby site with room for the head.
          // Keep the first usable site if the entire pavement is narrow.
          if (first < 0) first = step, best = p;
          if (mast) {
            if (len(p - best) > 3.2f) continue;
            const vec3 head = p + r * 1.6f - d * .2f;
            const auto &tile = gTown.get(gTown.ix(head.x), gTown.iz(head.z));
            if (!tile.clearOfHouses({head.x, head.z}, 1.25f)) continue;
          }
          best = p;
          found = true;
          break;
        }
      if (first < 0) continue;
      taken.push_back(best);
      if (q.n1 != node) continue;  // the approach owns its lights and their timing
      const TownRoad *road = q.road < (int)gTown.road.size() ? &gTown.road[q.road] : nullptr;
      o.push_back({gTown.up({best.x, CURB, best.z}), mast ? atan2f(-r.z, -r.x) : atan2f(-d.z, -d.x), mast, q.phase, road ? road->name : 0, road && road->core()});
    }
    return o;
  }
  static void townHeads(int node, std::vector<SignalHead> &out) {
    out.clear();
    for (auto &c : townPosts(node)) {
      const mat4 X = mAt(c.p, c.yaw);
      auto add = [&](vec3 at, float face, int ph, bool walk) { out.push_back({xform(X, at), norm(flat(xdir(X, yawDir(face)))), ph, walk, c.p}); };
      if (c.mast) {
        // The arm reaches left from the driver's far right. Local -z
        // looks back towards the waiting cars, as on townMast().
        add({6.1f, 5.55f, -.2f}, -PI / 2, c.phase, false);
        add({-1.6f, 7, -.2f}, -PI / 2, c.phase, false);
        if (const Junction &j = gMap.node[node]; j.arrow[c.phase & 1] > 0 && dot(flat(xdir(X, yawDir(-PI / 2))), j.heads[c.phase & 1]) < -.5f)
          add({7.f, 5.55f, -.2f}, -PI / 2, c.phase + 2, false);
        add({.24f, 3.55f, 0}, 0, 1 - c.phase, false);
        add({0, 2.55f, -.2f}, -PI / 2, c.phase, true);
      } else {
        add({.2f, 3.0f, 0}, 0, c.phase, false);
        add({-.2f, 2.2f, 0}, PI, c.phase, true);
      }
    }
  }
  void townSignals(const TownTile &t) {
    for (int id : gTown.roadsIn[(size_t)gTown.iz(t.z0 + 1) * gTown.nx + gTown.ix(t.x0 + 1)])
      for (int n : {gTown.road[id].n0, gTown.road[id].n1}) {
        const vec3 q = gMap.node[n].p;
        if (!gMap.node[n].signal || q.x < t.x0 || q.z < t.z0 || q.x >= t.x0 + Town::T || q.z >= t.z0 + Town::T) continue;
        if (std::find(townDone.begin(), townDone.end(), n) != townDone.end()) continue;
        townDone.push_back(n);
        for (auto &c : townPosts(n)) {
          prop(!c.mast ? PR_SIGPOLE : c.core ? PR_SIGNAL_B : PR_SIGNAL, c.p, c.yaw, c.mast ? crossing(n, c.name) : 0);
        }
      }
  }
  std::vector<int> townDone;
