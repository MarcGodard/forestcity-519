  // ---- trees ----
  // What grows in a city pack. A trunk that forks into limbs, and round the end of each a puff of tilted, folded boughs; the puffs lie on an egg or a dome. Each kind of
  // prop has one shape, turned and stretched from tree to tree (Prop::size). The pictures on the boughs are 7 to 10 of Renderer::makeLeaves.
  struct Bough {  // indices a to b of the mesh: a limb that ends at `at`, or a leafy bough round it. Left out where a wall, a wire or a bus is in the way, see World::woodMesh()
    uint32_t a, b;
    vec3 at;
    int on;  // the limb it hangs on goes first, -1: the trunk
    float reach = 0;  // from the centre of a leaf card to its corners
  };
  std::vector<Bough> bough;
  struct Bone {
    std::vector<vec3> p;
    std::vector<float> r;
  };
  std::vector<Bone> bone;  // the trunk, then the limbs
  static constexpr float LEAF_BOUGH = .65f, LEAF_FIR = .85f, LEAF_FIRS = .92f;  // see LEAF_GLSL
  struct TreeForm {
    float r, y0, fork, peak, pt;  // half its width, foot of the crown, where the trunk forks, how far up the crown it is widest, .5 a round top to 1.1 a point
    int puffs, each, limbs;
    unsigned leaf;  // in October
  };
  static const TreeForm &treeForm(int kind) {
    static const TreeForm f[] = {
        {1.45f, 1.9f, 2.0f, .38f, .90f, 8, 5, 3, 0xb8862a},  {1.8f, 1.9f, 2.0f, .42f, .60f, 9, 5, 3, 0x6a7a30},   // 6.5 m, just planted
        {2.1f, 2.0f, 2.2f, .30f, 1.1f, 10, 6, 3, 0xa84a22},  {2.7f, 2.1f, 2.2f, .42f, .50f, 11, 6, 4, 0x5a7034},   // 8 m: a linden, a maple
        {2.6f, 2.2f, 2.4f, .28f, 1.1f, 12, 6, 3, 0x8a5a24},  {3.5f, 2.3f, 2.4f, .42f, .50f, 12, 7, 4, 0xb8862a},   // 9.5 m
        {6.0f, 3.1f, 3.0f, .40f, .45f, 18, 8, 5, 0xb8862a},  {5.3f, 3.2f, 3.2f, .45f, .50f, 17, 8, 4, 0x8a5a24},   // 12.5 m: broad maples, the third a linden
        {4.4f, 2.8f, 3.2f, .30f, 1.1f, 17, 8, 4, 0x6a7a30},  {5.0f, 3.0f, 3.3f, .48f, .55f, 17, 8, 4, 0xa84a22},  {6.1f, 3.2f, 2.8f, .40f, .45f, 18, 8, 5, 0x5a7034},
        {7.3f, 4.5f, 4.4f, .42f, .46f, 27, 8, 5, 0xb8862a},  {6.3f, 4.7f, 4.8f, .48f, .52f, 26, 8, 5, 0x8a5a24},   // 17 m
        {8.7f, 5.2f, 5.0f, .45f, .46f, 33, 8, 6, 0x5a7034},  {7.5f, 5.6f, 5.6f, .50f, .56f, 32, 8, 5, 0xb7a52a},   // 21 m: a silver maple, a cottonwood
        {1.9f, 2.5f, 2.4f, .40f, .80f, 9, 6, 3, 0xb7a52a},  {1.8f, 2.4f, 2.3f, .32f, 1.0f, 9, 6, 3, 0xd99a1e},  {2.2f, 2.7f, 2.5f, .42f, .60f, 10, 6, 4, 0xc8761c}};  // in a pit down town
    return f[kind >= PR_YARD ? kind - PR_YARD : PR_TALL_END - PR_YARD + 1 + kind - PR_TREE_A];
  }
  static int leafy(const TownTile::Tree &q) {  // which of the leafy kinds a tree of the map is. From size 233 on it is one of the tall ones, from 246 on of the highest: an older game takes both for grown ones
    const int v = q.kind + ((int)q.p.x & 0xffff);
    if (q.size == 150) return PR_TREE_A + q.kind % 3;
    if (q.size >= 233) return PR_TALL + (q.size >= 246 ? 2 : 0) + (v & 1);
    return q.size < 132 ? PR_YARD + (q.size < 95 ? 0 : q.size < 114 ? 2 : 4) + ((q.kind + (int)q.p.x) & 1) : PR_BIG + v % 5;
  }
  static float treeHigh(int kind) { return kind == PR_TREE_A ? 7.5f : kind == PR_TREE_C ? 8.2f : PROPS[kind].h; }
  static vec2 treeSize(int kind, vec2 p, int size) {  // across and up, of the size its kind has: by its place, and for the grown ones by what the map says
    const float a = (abs((int)(p.x * 7) * 31 + (int)(p.y * 7) * 17) % 101) / 100.f, b = (abs((int)(p.x * 5) * 13 + (int)(p.y * 9) * 41) % 101) / 100.f;
    if (kind >= PR_BIG && kind <= PR_BIG_END) {
      const float k = sat((size - 132) / 100.f);
      return {.88f + .12f * k + .05f * a, .87f + .20f * k + .12f * b};
    }
    if (kind >= PR_TALL && kind <= PR_TALL_END) return {.92f + .14f * a, .90f + .16f * b};
    return {.90f + .16f * a, .90f + .17f * b};
  }
  static mat4 stand(const Prop &q) {
    mat4 X = mAt(q.p, q.yaw);
    if (stretches(q.kind)) {
      X.m[0] *= q.size.x;
      X.m[2] *= q.size.x;
      X.m[1] = q.lean.x / PROPS[q.kind].r;
      return X;
    }
    for (int i = 0; i < 3; i++) X.m[i] *= q.size.x, X.m[4 + i] *= q.size.y, X.m[8 + i] *= q.size.x;
    X.m[4] += q.lean.x * q.size.y, X.m[6] += q.lean.y * q.size.y;
    return X;
  }
  // A limb through p, thinner by r from point to point; each point is one ring.
  void limb(MB &m, const Bone &b, int seg) {
    const uint32_t v = (uint32_t)m.out->v.size();
    float s = 0;
    for (size_t i = 0; i < b.p.size(); i++) {
      const vec3 d = norm(b.p[std::min(i + 1, b.p.size() - 1)] - b.p[i ? i - 1 : 0]), u = norm(cross(d, fabsf(d.x) < .8f ? vec3{1, 0, 0} : vec3{0, 0, 1})), w = cross(d, u);
      if (i) s += len(b.p[i] - b.p[i - 1]);
      for (int k = 0; k <= seg; k++) {
        const float t = TAU * k / seg;
        const vec3 n = u * cosf(t) + w * sinf(t);
        m.vert(b.p[i] + n * b.r[i], n, {t * b.r[0], s});
      }
    }
    for (uint32_t i = 0; i + 1 < b.p.size(); i++)
      for (int k = 0; k < seg; k++) {
        const uint32_t a = v + i * (seg + 1) + k;
        m.tri(a, a + 1, a + seg + 2);
        m.tri(a, a + seg + 2, a + seg + 1);
      }
  }
  // A folded card: from its foot o along g, half as wide as w, its spine lifted along n. dark: 0 deep in the crown .. 1 at its rim, for each corner; keep: which go first from afar.
  template <class N, class D>
  static void leafCard(MB &m, vec3 o, vec3 g, vec3 w, vec3 lift, N &&normal, D &&light, float keep) {
    m.st.rough = keep;  // the shader has its own; cook() reads this
    const uint32_t v = (uint32_t)m.out->v.size();
    for (int j = 0; j < 2; j++)
      for (int i = 0; i < 3; i++) {
        const vec3 p = o + g * (float)j + w * (float)(i - 1) + (i == 1 ? lift : vec3{0, 0, 0});
        m.vert(p, normal(p), {i * .5f, (float)j});
        m.out->v.back().c[3] = MB::b8(light(p));
      }
    for (uint32_t i = 0; i < 2; i++) m.tri(v + i, v + i + 1, v + i + 4), m.tri(v + i, v + i + 4, v + i + 3);
  }
  void grownTree(int kind) {
    const TreeForm &f = treeForm(kind);
    const float h = treeHigh(kind), t = kind >= PR_YARD ? PROPS[kind].r : .13f, H = h - f.y0;
    Rng r(kind * 131 + 17);
    MB m = mb();
    const auto wide = [&](float u) {
      const float d = u < f.peak ? (f.peak - u) / (f.peak + .28f) : (u - f.peak) / (1.02f - f.peak);
      return f.r * powf(std::max(0.f, 1 - d * d), f.pt);
    };
    const float pr = (kind >= PR_TALL && kind <= PR_TALL_END ? .24f : .30f) * f.r + .35f;  // of a puff
    struct Puff {
      vec3 c;
      float r;
    };
    std::vector<Puff> puff;
    for (int i = 0; i < f.puffs; i++) {
      const float q = pr * r.r(.82f, 1.18f);
      if (i >= f.puffs - 2) {
        const bool top = i == f.puffs - 1;
        puff.push_back({{r.r(-.1f, .1f) * f.r, top ? h - q * .95f : f.y0 + H * .52f, r.r(-.1f, .1f) * f.r}, q});
        continue;
      }
      const float u = (i + .5f) / (f.puffs - 2), a = i * 2.39996f + r.r(-.3f, .3f), R = std::max(0.f, wide(u) - q * .8f) * r.r(.86f, 1.1f);
      puff.push_back({{cosf(a) * R, f.y0 + q * .55f + u * (H - q * 1.6f), sinf(a) * R}, q});
    }
    // the wood: first a leader, then the thickest limbs, then what reaches the other puffs from wherever is nearest
    const Finish bark = S(0x56524a, M_WOOD, .95f, 0, 1);
    const float lead = f.y0 + H * .66f;
    const vec3 bend{r.r(-.04f, .04f) * h, 0, r.r(-.04f, .04f) * h};
    bone.clear();
    bone.push_back({{{0, -.3f, 0}, {0, .28f, 0}, {0, f.fork * .55f, 0}, {0, f.fork, 0}, vec3{0, lerp(f.fork, lead, .5f), 0} + bend * .5f, vec3{0, lead, 0} + bend}, {t * 1.45f, t * 1.08f, t * .96f, t * .86f, t * .42f, t * .12f}});
    m.st = bark;
    limb(m, bone[0], t > .2f ? 9 : 7);
    std::vector<int> order;
    for (int i = 0; i < f.puffs - 1; i++) order.push_back(i);
    std::sort(order.begin(), order.end(), [&](int a, int b) { return len(flat(puff[a].c)) * (puff[a].c.y < f.y0 + H * .7f) > len(flat(puff[b].c)) * (puff[b].c.y < f.y0 + H * .7f); });
    std::vector<int> has{-1};
    int main = 0;
    for (int pass = 0; pass < 2; pass++)
      for (int i : order) {
        const vec3 c = puff[i].c;
        bool taken = false, close = false;
        for (size_t k = 1; k < bone.size(); k++) taken |= has[k] == i, close |= !pass && fabsf(wrapPi(atan2f(c.z, c.x) - atan2f(bone[k].p.back().z, bone[k].p.back().x))) < 4.2f / f.limbs;
        if (taken || (!pass && (close || main >= f.limbs))) continue;
        Bone b;
        vec3 a;
        float ra = 0, best = 1e9f;
        int on = 0;
        if (!pass) {  // out of the fork
          const float y = lerp(f.fork * .94f, lerp(f.fork, lead, .35f), (float)main / f.limbs);
          a = {0, y, 0}, ra = t * lerp(.66f, .46f, (float)main / f.limbs);
          main++;
        } else
          for (size_t k = 0; k < bone.size(); k++)
            for (size_t s = 0; s + 1 < bone[k].p.size(); s++)
              for (float e : {.35f, .7f, 1.f}) {
                const vec3 q = lerp(bone[k].p[s], bone[k].p[s + 1], e), d = c - q;
                if (q.y < f.fork * .97f) continue;
                const float cost = len(d) + 1.5f * std::max(0.f, len(flat(d)) * .55f - d.y);
                if (cost < best) best = cost, a = q, on = (int)k, ra = std::min(.55f * lerp(bone[k].r[s], bone[k].r[s + 1], e), t * .30f);
              }
        ra = std::max(ra, .016f);
        const vec3 d = c - a, e = vec3{-d.z, 0, d.x} * r.r(-.10f, .10f);
        if (pass)
          b = {{a, a + d * .52f + e + vec3{0, -.05f * len(d), 0}, c}, {ra, ra * .62f, .012f}};
        else  // up at first, then out
          b = {{a, a + d * .30f + e * .6f + vec3{0, .05f * len(flat(d)), 0}, a + d * .64f + e + vec3{0, .07f * len(flat(d)), 0}, c}, {ra, ra * .72f, ra * .44f, .014f}};
        m.st = bark;
        m.st.col = bark.col * .86f;
        if (pass) m.st.rough = TWIG / 255.f;
        const uint32_t i0 = (uint32_t)mesh.i.size();
        limb(m, b, pass ? 3 : 5);
        bough.push_back({i0, (uint32_t)mesh.i.size(), c, on - 1});  // limb k is bough k - 1: nothing else is in the list yet
        bone.push_back(b);
        has.push_back(i);
      }
    const vec3 mid{0, f.y0 + H * .42f, 0};
    const vec3 lc = rgb(f.leaf);
    for (int i = 0; i < f.puffs; i++) {
      const vec3 c = puff[i].c, away = norm(c - vec3{0, f.y0 + H * .25f, 0});
      for (int j = 0; j < f.each; j++) {
        const float y = 1 - 2 * (j + .5f) / f.each, a = j * 2.39996f + i;
        const vec3 d = norm(vec3{cosf(a) * sqrtf(1 - y * y), y + .15f, sinf(a) * sqrtf(1 - y * y)} + away * .45f);
        const vec3 q = norm(d * (j & 1 ? .7f : 1.3f) + r.dir());  // no two lie alike, few stand edge on to the street
        vec3 g = d * .7f + vec3{0, .25f, 0} + r.dir() * .5f;
        g = norm(g - q * dot(g, q));
        const float s = puff[i].r * r.r(.60f, .78f), k = r.r(.84f, 1.16f);
        const vec3 p = c + d * (puff[i].r * .52f), e = p - mid;
        const float rim = sat(sqrtf(e.x * e.x / (f.r * f.r) + e.y * e.y / (H * H * .30f) + e.z * e.z / (f.r * f.r)));
        m.st = S(vec3{lc.x * k, lc.y * (2 - k), lc.z}, M_LEAF, .9f, 0, LEAF_BOUGH);
        const uint32_t i0 = (uint32_t)mesh.i.size();
        leafCard(m, p - g * s, g * (2 * s), cross(g, q) * s, q * (s * .30f), [&](vec3 v) { return norm(norm(v - c) * .9f + norm(v - mid) * .75f + vec3{0, .15f, 0}); },
                 [&](vec3 v) {
                   const vec3 e = v - mid;
                   const float o = sqrtf(e.x * e.x / (f.r * f.r) + e.y * e.y / (H * H * .30f) + e.z * e.z / (f.r * f.r));
                   return lerp(.42f, 1.f, smooth(.25f, .95f, o)) * lerp(.72f, 1.f, smooth(-.9f, .5f, (v.y - c.y) / puff[i].r));
                 },
                 std::min(.98f, .12f + .62f * rim + .26f * r.f()));
        bough.push_back({i0, (uint32_t)mesh.i.size(), p, -1, s * 1.42f});
      }
    }
  }
  void grownFir(int kind) {
    const float h = PROPS[kind].h, t = PROPS[kind].r;
    Rng r(kind * 57 + 5);
    MB m = mb();
    const Finish bark = S(0x5a5248, M_WOOD, .95f, 0, 1);
    bone.clear();
    bone.push_back({{{0, -.3f, 0}, {0, .25f, 0}, {0, h * .5f, 0}, {0, h * .97f, 0}}, {t * 1.35f, t, t * .6f, .012f}});
    m.st = bark;
    limb(m, bone[0], 6);
    const vec3 col = rgb(kind == PR_CEDAR ? 0x3a4a2a : kind == PR_SPRUCE ? 0x2c4230 : 0x4a5f5c);
    const auto needles = [&](vec3 o, vec3 g, vec3 w, vec3 lift, float in, float k) {
      m.st = S(col * k, M_LEAF, .9f, 0, LEAF_FIR);
      const uint32_t i0 = (uint32_t)mesh.i.size();
      const float L = len(g);
      leafCard(m, o, g, w, lift, [&](vec3 v) { return norm(norm(flat(v) + vec3{.001f, 0, 0}) + vec3{0, .35f, 0} + norm(v - o + vec3{0, .01f, 0}) * .3f); }, [&](vec3 v) { return lerp(in, 1.f, sat(len(v - o) / L)); }, 1);
      bough.push_back({i0, (uint32_t)mesh.i.size(), o + g * .7f, -1, .7f * L + len(w)});
    };
    const auto core = [&](float y0, float r0, float y1, float r1) {  // dark behind the boughs, so that no sky shows down its middle
      m.st = S(col * .8f, M_LEAF, .9f, 0, 1);
      const size_t v = m.out->v.size();
      m.cyl({0, y0 * h, 0}, {0, y1 * h, 0}, r0 * h, r1 * h, 6, false);
      for (size_t i = v; i < m.out->v.size(); i++) m.out->v[i].c[3] = 95;
    };
    if (kind == PR_CEDAR) {
      core(.05f, .12f, .86f, .03f);
      for (int i = 0; i < 5; i++)
        for (int j = 0, n = i == 4 ? 3 : 6; j < n; j++) {
          const float a = TAU * j / n + i * .7f + r.r(-.2f, .2f), R = h * lerp(.115f, .015f, i / 4.f), y = h * (.03f + .155f * i), L = h * r.r(.30f, .38f);
          const vec3 d{cosf(a), 0, sinf(a)};
          needles(d * R + vec3{0, y, 0}, d * (L * .14f) + vec3{0, L, 0}, vec3{-d.z, 0, d.x} * (L * .42f), d * (L * .10f), .5f, r.r(.85f, 1.15f));
        }
      return;
    }
    const bool big = kind == PR_SPRUCE;
    core(.10f, .085f, .82f, .012f);
    const int tiers = big ? 13 : 9;
    for (int i = 0; i < tiers; i++) {
      const float f = (float)i / tiers, y = h * (.085f + .80f * powf(f, .92f)), R = h * (big ? .205f : .235f) * powf(1 - f, .82f) + .22f;
      const int n = 8 - (int)(f * 4.5f);
      for (int j = 0; j < n; j++) {
        const float a = TAU * j / n + i * 1.1f + r.r(-.22f, .22f), L = R * r.r(.80f, 1.18f), dip = lerp(-.42f, .28f, f) + r.r(-.13f, .13f), w = L * r.r(.40f, .50f) + .08f;
        const vec3 d{cosf(a), 0, sinf(a)};
        const vec3 g = d * (L * cosf(dip)) + vec3{0, L * sinf(dip), 0};
        needles(vec3{0, y + r.r(-.03f, .03f) * h * .5f, 0}, g, vec3{-d.z, 0, d.x} * w, vec3{0, w * .62f, 0}, .30f, r.r(.82f, 1.18f));  // roof shaped: the twigs hang from the stem
      }
    }
    for (int j = 0; j < 2; j++) needles({0, h * .84f, 0}, {0, h * .17f, 0}, vec3{cosf(j * PI / 2), 0, sinf(j * PI / 2)} * (h * .035f), {0, 0, 0}, .7f, 1);
  }
  // Tiles far away: two or three pictures of the whole tree, as high and as wide as the near one.
  void farCards(vec3 c, float rx, float ry, int n, float lean, float turn, Finish st) {
    MB m = mb();
    m.st = st;
    for (int k = 0; k < n; k++) {
      const float a = turn + k * PI / n, s = (k & 1 ? -1.f : 1.f) * lean;
      const vec3 u = vec3{cosf(a), 0, sinf(a)} * rx, w = vec3{-sinf(a) * sinf(s) * ry, cosf(s) * ry, cosf(a) * sinf(s) * ry};
      const uint32_t v = (uint32_t)m.out->v.size();
      for (int i = 0; i < 4; i++) {
        const float x = i == 1 || i == 2 ? 1.f : -1.f, y = i > 1 ? 1.f : -1.f;
        m.vert(c + u * x + w * y, u * (x / rx) + vec3{0, y * .8f + .3f, 0}, {k + (x + 1) * .5f, (y + 1) * .5f});
        m.out->v.back().c[3] = y > 0 ? 235 : 165;
      }
      m.tri(v, v + 1, v + 2);
      m.tri(v, v + 2, v + 3);
    }
  }
  void farSpruce(vec3 p, int kind, vec2 s) {
    const float h = PROPS[kind].h * s.y, r = h * (kind == PR_CEDAR ? .17f : .24f) * s.x / s.y;
    farCards(p + vec3{0, h * .52f, 0}, r, h * .50f, 2, 0, p.x, S(kind == PR_CEDAR ? 0x3a4a2a : kind == PR_SPRUCE ? 0x2c4230 : 0x4a5f5c, M_LEAF, 1, 0, LEAF_FIRS));
  }
  void farGrown(vec3 p, int kind, vec2 s) {
    const TreeForm &f = treeForm(kind);
    const float h = treeHigh(kind) * s.y, y0 = f.y0 * s.y - .3f, t = PROPS[kind].r;
    MB m = mb();
    m.st = S(0x56524a, M_WOOD, .95f, 0, 1);
    m.cyl(p, p + vec3{0, y0 + (h - y0) * .3f, 0}, t, t * .7f, 3, false);
    farCards(p + vec3{0, (h + y0) * .5f, 0}, f.r * s.x * 1.08f, (h - y0) * .54f, kind >= PR_BIG ? 3 : 2, kind >= PR_BIG ? .24f : .16f, p.x + p.z, S(f.leaf, M_LEAF, 1, 0, .5f));
  }
