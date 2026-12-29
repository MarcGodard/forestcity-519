// ============================================================================
//  6b. FIGURES
//     From a Look to somebody made of the parts in bodies.h: who he is (face,
//     build, age), what he wears, and what his face and hands do just now.
// ============================================================================
static vec3 gFolkEye;          // where the picture is taken from, for the level of detail
static bool gFolkEyeOn = false;
struct Figures {
  std::unordered_map<uint64_t, Figure> all;
  long now = 0;  // people drawn so far
  static uint64_t keyOf(const Look &l) {
    uint64_t h = 1469598103934665603ull;
    const auto in = [&](uint32_t v) { h = (h ^ v) * 1099511628211ull, h ^= h >> 29; };
    for (const vec3 &c : {l.skin, l.top, l.pants, l.shoe, l.hair, l.hat, l.top2, l.sole, l.trim, l.glove, l.hood, l.bagC})
      for (float v : {c.x, c.y, c.z}) in((uint32_t)(int)lroundf(v * 4096));
    for (float v : {l.baggy, l.scale, l.bulk, l.belly, l.age}) in((uint32_t)(int)lroundf(v * 4096));
    for (int v : {l.bag, l.hatT, l.topT, l.hairT, l.shoeT, l.beard, l.wear, l.face, l.eyes, l.makeup, l.seed, l.town, l.pat, l.legT, (int)l.shirt | l.freckles << 1 | l.longS << 2 | l.fem << 3 | l.skirt << 4 | l.stripes << 5 | l.open << 6 | l.capBack << 7 | l.hero << 8}) in((uint32_t)v);
    return h;
  }
  static vec3 cloth(vec3 c) { return c * std::min(1.f, .62f / std::max(.01f, std::max(c.x, std::max(c.y, c.z)))); }  // white is kept below burning out in the sun
  // A face: the number picks its features, the town number shifts all of them a little, so that no two are the same.
  static void features(const Look &L, float *w) {
    typedef BodyKit K;
    Rng a((uint32_t)(L.face * 7919 + (L.fem ? 104729 : 31))), b((uint32_t)(L.town * 2654435761u ^ (uint32_t)L.seed * 40503u));
    const auto bell = [](Rng &r) { return (r.f() + r.f() + r.f() - 1.5f) / 1.5f; };
    const bool full = L.face == 6 || L.face == 7 || L.face >= 32, dark = std::max(L.hair.x, L.hair.y) < .13f || L.age > .69f;
    const float east = !full && dark && L.skin.y > .45f && L.skin.y < .72f && L.skin.x - L.skin.z < .34f ? ((L.seed * 13 + L.town) % 10 < 4 ? 1.f : 0) : 0;
    if (full) w[K::S_AFRICAN] = .62f + .38f * a.f();
    if (east) w[K::S_ASIAN] = .70f + .30f * a.f(), w[K::S_EYEFOLD] = .15f * a.f();
    if (!full && !east && L.skin.y < .50f) w[K::S_AFRICAN] = .22f, w[K::S_NOSEHUMP] = .25f;
    static const struct { int id; float r; } F[] = {{K::S_FAT, .50f}, {K::S_WIDE, .32f}, {K::S_TALL, .30f}, {K::S_BROW, .35f}, {K::S_TEMPLE, .45f}, {K::S_BROWANG, .45f}, {K::S_BROWUP, .45f}, {K::S_EYESIZE, .38f}, {K::S_EYEGAP, .32f}, {K::S_EYETILT, .50f}, {K::S_EYEDEEP, .35f}, {K::S_NOSEWIDE, .50f},
      {K::S_NOSELONG, .50f}, {K::S_NOSEOUT, .45f}, {K::S_NOSEHUMP, .60f}, {K::S_NOSETIP, .60f}, {K::S_NOSTRIL, .45f}, {K::S_MOUTHWIDE, .45f}, {K::S_LIPUP, .50f}, {K::S_LIPLOW, .50f}, {K::S_MOUTHUP, .35f}, {K::S_CHEEKBONE, .60f}, {K::S_CHEEK, .55f}, {K::S_CHINWIDE, .50f}, {K::S_CHINTALL, .45f}, {K::S_CHINOUT, .50f}, {K::S_JAW, .45f},
      {K::S_EARSIZE, .60f}, {K::S_EAROUT, .60f}, {K::S_NECKWIDE, .30f}};
    for (const auto &f : F) w[f.id] += f.r * (bell(a) * 1.25f + (L.town ? bell(b) * .55f : 0)) * (L.fem ? .85f : 1.f);
    const int form = K::S_OVAL + (int)(a.f() * 3.99f);  // oval, round, square, pointed
    w[form] = .15f + .45f * a.f();
    if (L.fem) w[K::S_JAW] -= .15f, w[K::S_BROW] -= .10f, w[K::S_LIPUP] += .12f, w[K::S_LIPLOW] += .12f;
    // at rest most people look calm, some of them pleased
    w[K::S_BROWSOFT] = .44f + .28f * a.f(), w[K::S_BROWUP] += .18f, w[K::S_BROWANG] = w[K::S_BROWANG] * .5f - .12f;
    w[K::S_MOUTHANG] = .45f + .35f * bell(b), w[K::S_SMILES] = b.f() < .45f ? .10f + .22f * b.f() : .04f;
    w[K::S_FAT] += .55f * (L.belly) + 1.2f * std::max(0.f, L.bulk - 1.08f), w[K::S_DBLCHIN] = clampf(L.belly * .8f - .2f, 0, 1);
    w[K::S_OLD] = clampf((L.age - .12f) * 1.02f, 0, .88f), w[K::S_EYEBAG] = clampf(L.age - .3f, 0, .6f), w[K::S_LAUGH] = -clampf(L.age - .25f, 0, .7f);
  }
  static uint8_t hairByte(vec3 h, int hi2) {  // as faceFinish()
    const vec3 c = h * std::min(1.f, .60f / (std::max(h.x, std::max(h.y, h.z)) + 1e-4f));
    const float v = std::max(c.x, std::max(c.y, c.z)) + 1e-4f, g = c.y / v, b = c.z / v;
    return (uint8_t)((int)(sqrtf(sat(v / .60f)) * 15 + .5f) | (b > .80f ? 0 : g < .60f ? 2 : g > .72f ? 3 : 1) << 4 | hi2 << 6);
  }
  static void dress(const Look &L, Figure &f) {
    typedef BodyKit K;
    static const int HEAD = bodyKit.find("head"), EYES = bodyKit.find("eyes"), TEETH = bodyKit.find("teeth"), LASH = bodyKit.find("lashes"), ARMS = bodyKit.find("arms"), LEGS = bodyKit.find("legs");
    float *w = f.mix;
    f.fem = L.fem, f.grown = L.scale, f.under = L.hatT && L.hatT != 5;
    features(L, w);
    w[K::S_FEM] = L.fem;
    w[K::S_HEAVY] = clampf(L.belly * .62f + (L.bulk - 1) * 1.6f, 0, 1.15f), w[K::S_THIN] = clampf((1 - L.bulk) * 3.2f, 0, .55f), w[K::S_MUSC] = L.hero ? .25f : clampf((L.bulk - 1.02f) * 2 - L.belly, 0, .4f);
    const uint32_t id = (uint32_t)(L.seed + 1) * 2654435761u;
    const int town = L.town;
    const auto lay = [](int part) { return (uint8_t)(8 + bodyKit.part[part].tex - 2); };
    const auto add = [&](const char *n, vec3 c, uint8_t a, uint8_t b, float puff = 0) {
      int p = bodyKit.find((std::string(L.fem ? "f_" : "m_") + n).c_str());
      if (p < 0) p = bodyKit.find((std::string(L.fem ? "m_" : "f_") + n).c_str());  // a man in a skirt: there is one cut only
      if (p >= 0) f.wear.push_back({p, cloth(c), a, b, lay(p), 0, 255, puff});
    };
    const bool shorts = L.wear & WR_SHORTS && !L.skirt, tie = L.wear & WR_TIE, shirt = L.topT == 0 && (L.shirt || tie), longS = L.topT || L.longS || shirt;
    // the skin that shows
    const int ages = (int)(sat(L.age) * 3 + .5f), beard = L.beard == 3 ? 1 : L.beard == 1 ? 2 : L.beard == 2 ? 3 : 0;
    const bool open = (shirt || (L.topT == 2 && L.pat != 4) || L.topT == 4) && !(L.hatT == 9 || L.wear & WR_SCARF);  // a collar that shows some chest
    f.wear.push_back({HEAD, L.skin, (uint8_t)(((town ? town : L.face) % 3 == 1 ? L.fem ? 2 : 1 : (town ? town : L.face) % 3) | beard << 2 | ages << 4 | L.freckles << 6 | L.fem << 7), hairByte(L.hair, L.makeup & 3), 0, 0, L.hatT == 9 ? 0 : 1});
    f.wear.back().shade = L.hairT == 3 ? 150 : L.hairT == 8 ? 0 : 255, f.wear.back().in = !open;
    f.wear.push_back({EYES, vec3{1, 1, 1}, (uint8_t)L.eyes, 0, 2});
    f.wear.push_back({TEETH, vec3{1, 1, 1}, 0, 0, 3});
    if (LASH >= 0) f.wear.push_back({LASH, L.fem ? vec3{.012f, .010f, .010f} : vec3{.05f, .035f, .025f}, 0, 0, (uint8_t)(128 + bodyKit.part[LASH].tex - 2)});
    if (L.wear & WR_GLOVES) f.wear.push_back({ARMS, cloth(L.glove), 5, 8, 8, 0, 0, .0025f});
    else f.wear.push_back({ARMS, L.skin, (uint8_t)(ages << 4), 0, 1, 0, longS ? 0 : 2});
    // below
    const bool jeans = L.legT == 1 || (!L.legT && L.pants.z > L.pants.x * 1.25f && L.topT != 4 && L.topT != 6 && !(L.wear & WR_BELT));
    const uint8_t old = (uint8_t)(id >> 7 & 15);
    if (L.skirt) add("skirt", L.pants, 6, old);
    else if (jeans || L.fem) add("jeans", L.pants, jeans ? 1 : L.legT == 3 ? 0 : 6, old);
    else add("trousers", L.pants, L.legT == 2 || L.topT == 4 ? 2 : L.legT == 3 || L.stripes ? 0 : 6, old);
    f.wear.back().tuck = L.topT != 3 ? .88f : L.skirt || shorts ? .60f : .70f;  // from just above the hem of a coat
    if (L.wear & WR_BUNKER) f.wear.back().bands = 2, f.wear.back().puff = .010f;
    if (shorts) f.wear.back().cut = .555f, f.wear.back().puff = L.fem ? .015f : .009f;
    if (L.skirt || shorts) {
      const bool bare = !L.skirt || (L.trim.x == L.skin.x && L.trim.y == L.skin.y);
      if (bare) f.wear.push_back({LEGS, L.skin, 0, 0, 1, 0, 0});
      else f.wear.push_back({LEGS, cloth(L.trim), 0, 0, 1, 0, 0, .001f});
      f.wear.back().lo = .095f;
      if (L.skirt) f.wear.back().hi = .47f;  // its hem hangs at .41
    }
    // above
    if (L.topT == 0) {
      if (shirt && !tie && !L.fem && L.town && L.age < .6f && (id >> 13 & 3) == 0) {  // open, over a tee
        static const vec3 T[] = {{.50f, .49f, .47f}, {.05f, .052f, .06f}, {.22f, .225f, .23f}, {.42f, .41f, .38f}};
        add("tee", T[id >> 17 & 3], 0, old | 128, -.009f);
        f.wear.back().bib = true;
        add("open", L.top, (uint8_t)(6 | (L.pat <= 5 ? L.pat : 0) << 4), old);
      } else if (shirt) add("shirt", L.top, (uint8_t)(6 | (L.pat <= 5 ? L.pat : 0) << 4), old);
      else if (L.longS) add("sweater", L.pat == 8 ? L.top : L.top, L.pat == 8 ? 4 : 0, (uint8_t)(old | 16));
      else add("tee", L.top, (uint8_t)(L.pat == 4 ? 4 << 4 : 0), old | 128);
    } else if (L.wear & WR_BUNKER) add("parka", L.top, 6, old), f.wear.back().bands = 1;
    else if (L.topT == 3) add("coat", L.top, 2, old);
    else if (L.topT == 4) add("suit", L.top, 2, old), f.wear.back().under = true, f.wear.back().col2 = vec3{.60f, .60f, .585f}, f.wear.back().col3 = L.trim.x == L.skin.x ? vec3{.10f, .12f, .20f} : L.trim;
    else if (L.topT == 2 && L.pat != 4) add("jacket", L.top, L.pat == 2 ? 5 : L.pat == 1 ? 1 : 6, old), f.wear.back().under = true, f.wear.back().col2 = f.wear.back().col3 = cloth(L.wear & (WR_PATCH | WR_APRON) ? L.top : L.top2);  // a uniform goes on under it
    else if (L.topT == 5 && L.wear & WR_BELT) add("parka", L.top, 6, old);  // soldiers: a field jacket, no down
    else if (L.topT == 5) add("puffer", L.top, 3, (uint8_t)(old | 32));
    else if (L.topT == 2) add("parka", L.top, 3, old);
    else {
      add("sweater", L.top, L.topT == 6 ? 3 : 0, (uint8_t)(old | 16));
      if (const int p = bodyKit.layer(L.fem ? "f_hoodie" : "m_hoodie"); L.topT == 1 && p > 0) f.wear.back().k = (uint8_t)p;
    }
    for (auto &w : f.wear)
      if (const std::string &n = bodyKit.part[w.part].name; n.size() > 2 && (n[1] == '_') && n.find("jeans") == n.npos && n.find("trousers") == n.npos) w.hangs = L.skirt && n == "f_skirt" ? .030f : L.topT ? .026f : .020f;
    // shoes
    static const int SHOE[] = {bodyKit.find("runner"), bodyKit.find("shoe"), bodyKit.find("boot")};
    f.wear.push_back({SHOE[std::max(0, std::min(2, L.shoeT))], cloth(L.shoe), (uint8_t)(L.shoeT == 1 ? 1 : 0), (uint8_t)(L.shoeT == 1 ? 14 : id >> 11 & 1 ? 190 : 24), 4});
    // on the head and round the neck
    const auto on = [&](const char *n, vec3 c, uint8_t a, uint8_t b) {
      const int p = bodyKit.find(n);
      if (p >= 0) f.wear.push_back({p, cloth(c), a, b, lay(p)});
    };
    static const char *const HAT[] = {"", "toque", "cap", "bucket", "fedora", "hoodup", "service", "hardhat", "cook", "hijab", "turban"};
    static const uint8_t MADE[] = {0, 4, 6, 6, 2, 0, 2, 3, 6, 0, 6};
    if (L.hatT > 0 && L.hatT < 11) {
      on(HAT[L.hatT], L.hat, MADE[L.hatT], L.hatT == 1 ? 16 : 0);
      if (L.hatT == 9 && !f.wear.empty()) f.wear.back().puff = L.topT == 5 ? .032f : L.topT == 2 || L.topT == 3 ? .021f : .011f;
      if (L.hatT == 6 && !f.wear.empty()) f.wear.back().under = true, f.wear.back().col2 = {.016f, .016f, .019f}, f.wear.back().col3 = rgb(0xc9a24a);
      if (L.hatT == 2) f.back = L.capBack ? (int)f.wear.size() - 1 : -1;
    }
    if (L.topT == 3 && L.hatT != 9) on("turn", L.top * .92f, 2, 0);
    if (L.hatT != 9 && (L.topT == 5 || (L.topT == 2 && L.pat == 4) || L.wear & WR_BUNKER)) on("stand", L.top, 3, 0);
    if (L.wear & WR_SCARF) on("scarf", L.top2, id >> 5 & 1 ? 4 : 2, 0), f.wear.back().puff = L.topT == 5 ? .012f : 0;
    if ((L.topT == 1 || L.wear & WR_HOOD) && L.hatT != 5) on("hood", L.wear & WR_HOOD ? L.hood : L.top, 0, 0);
    if (L.topT == 1 && L.hatT != 5) on("strings", vec3{.50f, .49f, .46f}, 0, 0);
    // what goes over it
    const float out = L.topT == 5 && !(L.wear & WR_BELT) ? .036f : L.topT == 2 && L.pat != 4 ? .030f : L.topT == 3 || L.topT == 2 || L.topT == 5 ? .024f : L.topT ? .010f : 0;
    const auto more = [&](const char *n, vec3 c, uint8_t a, vec3 second = {0, 0, 0}) {
      const int p = bodyKit.find(n);
      if (p < 0) return;
      f.wear.push_back({p, cloth(c), a, 0, lay(p), 0, 255, out});
      f.wear.back().over = true, f.wear.back().under = second.x > 0, f.wear.back().col2 = second;
    };
    const vec3 metal{.45f, .46f, .48f};
    if (L.wear & WR_VEST) more("vest", {.80f, .27f, .03f}, 7);
    if (L.wear & WR_APRON) more("apron", L.trim, 6);
    if (L.wear & WR_BELT) more("duty", {.030f, .029f, .032f}, 5, metal);
    else if (L.wear & WR_POUCH) more("belt", L.bagC, 5, metal);
    if (tie && L.topT == 0) {
      int on_ = -1;
      for (size_t i = 0; i < f.wear.size(); i++)
        if (bodyKit.part[f.wear[i].part].name == (L.fem ? "f_shirt" : "m_shirt")) on_ = (int)i;
      more("tie", L.trim, 6), f.wear.back().puff = 0, f.wear.back().onto = on_;
    }
    if (L.wear & WR_BADGE) more("badge", rgb(0xd2aa48), 5);
    if (L.wear & WR_PATCH) more("patches", rgb(0x24427e), 4), f.wear.back().puff = std::min(out, .010f);  // sleeves stand off the arm less than a jacket off the chest
    if (L.bag == 1) more("backpack", L.bagC, 3);
    if (L.bag == 4) more("satchel", L.bagC, 5);
    // hair
    static const char *const M[] = {"short01", "long01", "afro01", "", "ponytail01", "long01", "short01", "short04", "", "ponytail01", "short01", "short02", "short01", "short02", "long01"};
    const char *h = M[std::max(0, std::min(14, L.hairT))];
    if (L.fem && (L.hairT == 0 || L.hairT == 11 || L.hairT == 12)) h = "short04";
    if (*h && !(L.hatT == 5 || L.hatT >= 9)) {
      const int p = bodyKit.find(h);
      const vec3 c = L.hair * std::min(1.f, .60f / (std::max(L.hair.x, std::max(L.hair.y, L.hair.z)) + 1e-4f));
      if (p >= 0) f.wear.push_back({p, c, (uint8_t)(L.hairT == 1 || L.hairT == 5 || L.hairT == 14 || (L.fem && L.hairT != 13 && L.hairT != 2)), 0, (uint8_t)(128 + bodyKit.part[p].tex - 2)});
      if (p >= 0 && !f.under) f.wear.back().puff = std::string(h) == "short04" ? .002f : .004f;
      if (p >= 0 && (L.hairT == 5 || L.hairT == 14)) f.wear.back().cut = L.hairT == 5 ? 1.475f : 1.41f;  // the long hair, cut at the chin
    }
  }
  Figure &of(const Look &L) {
    const uint64_t k = keyOf(L);
    Figure &f = all[k];
    if (!f.key) {
      f.key = k ? k : 1;
      dress(L, f);
    }
    return f;
  }
  // Finished meshes may take 96 MB together. Above that whatever nobody has seen for the longest time goes, an old level before a new one.
  size_t held = 0;
  float madeAt = -1;
  void thin() {
    std::vector<std::pair<long, Figure::Level *>> old;
    for (auto &q : all)
      for (auto &l : q.second.l)
        if (l.ready) old.push_back({l.used, &l});
    std::sort(old.begin(), old.end());
    for (size_t i = 0; i < old.size() && held > 64u << 20; i++) held -= old[i].second->bytes(), *old[i].second = Figure::Level();
    for (auto i = all.begin(); i != all.end();) {
      bool any = false;
      for (auto &l : i->second.l) any |= l.ready;
      i = any ? std::next(i) : all.erase(i);
    }
  }
  static int levelOf(const Skel &s, const Look &L, int lod) {
    if (L.hero) return 0;
    if (!gFolkEyeOn) return std::min(3, lod);
    const float d = len(s.j[J_CHEST] - gFolkEye);
    return std::max(lod > 1 ? 1 : 0, d < 4.5f ? 0 : d < 13 ? 1 : d < 34 ? 2 : 3);
  }
  // Things in his hands. Bags are lofts of (height, half width, half depth, forward) that hang straight down.
  struct Row { float y, w, d, z; };
  static void sack(MB &m, const mat4 &X, std::initializer_list<Row> rows, vec3 col, uint8_t made, float square, int nc) {
    static const int plain = bodyKit.find("toque");
    const uint32_t b = (uint32_t)m.out->v.size();
    const int w = nc + 1, n = (int)rows.size();
    const float p = 2 + square * 6;
    m.X = X;
    m.st = S(cloth(col), M_BODY, made / 255.f, 0, (8 + bodyKit.part[plain].tex - 2) / 255.f);
    for (const Row &r : rows)
      for (int i = 0; i <= nc; i++) {
        const float a = TAU * i / nc, c = cosf(a), s = sinf(a), k = powf(powf(fabsf(c), p) + powf(fabsf(s), p), -1 / p);
        const uint32_t v = m.vert({r.w * c * k, r.y, r.z + r.d * s * k}, norm(vec3{c / r.w, 0, s / r.d}), {.02f + .9f * i / nc, .5f + r.y});
        m.out->v[v].c[3] = 63;
      }
    for (int j = 0; j + 1 < n; j++)
      for (int i = 0; i < nc; i++) m.tri(b + j * w + i, b + (j + 1) * w + i, b + (j + 1) * w + i + 1), m.tri(b + j * w + i, b + (j + 1) * w + i + 1, b + j * w + i + 1);
    for (int i = 1; i + 1 < nc; i++) m.tri(b + (n - 1) * w, b + (n - 1) * w + i, b + (n - 1) * w + i + 1);
    m.X = mat4();
  }
  static void carried(MB &m, const Skel &s, const Look &L, bool fine) {
    const vec3 *j = s.j, hf = norm(cross(j[J_CHEST] - j[J_PELVIS], j[J_HIPR] - j[J_HIPL]));
    const auto hand = [&](int q, vec3 &hx, vec3 &pm) {
      const vec3 fd = norm(j[q ? J_HAR : J_HAL] - j[q ? J_ELR : J_ELL]);
      pm = norm(projPlane(j[q ? J_PMR : J_PML] - j[q ? J_HAR : J_HAL], fd)), hx = fd;
    };
    vec3 hx, pm;
    if (L.hold && !(s.hid & 1)) {
      hand(0, hx, pm);
      if (L.hold == 1) {
        m.X = BodyKit::fr(hx, -pm, cross(hx, -pm), j[J_HAL]);
        m.st = S(0x17181c, M_PLAIN, .4f), m.roundBox({.098f, -.030f, .004f}, PHONE, .0035f);
        m.st = S(0x101218, M_PLAIN, .12f, .05f), m.box({.098f, -.0342f, .004f}, {PHONE.x - .004f, .0005f, PHONE.z - .003f});
        m.X = mat4();
      } else {
        const vec3 c = j[J_HAL] + hx * .082f + pm * .042f, U{0, 1, 0};
        m.st = S(0x6a4a34, M_PLAIN, .7f), m.cyl(c - U * .05f, c + U * .055f, .027f, .036f, fine ? 20 : 10);
        m.st = S(0xe8e4da, M_PLAIN, .4f), m.cyl(c + U * .055f, c + U * .064f, .0385f, .037f, fine ? 20 : 10);
      }
    }
    if (L.bag != 2 && L.bag != 3) return;
    hand(1, hx, pm);
    const vec3 ha = j[J_HAR], f = norm(flat(hf)), up = norm(j[J_CHEST] - j[J_PELVIS]);
    vec3 h = ha + hx * .088f + pm * .024f;
    if (const float k = smooth(-.16f, -.02f, dot(ha - j[J_CHEST], up)); k > 0) h = lerp(h, j[J_ELR] + (ha - j[J_ELR]) * .22f - vec3{0, .045f, 0}, k);  // the hand is up: it hangs in the crook of the arm
    const mat4 X = BodyKit::fr(f, {0, 1, 0}, cross(f, {0, 1, 0}), h);
    const int own = L.seed % 7, nc = fine ? 28 : 12;
    const auto handle = [&](float w, float top, float y, float z, float r, vec3 col) {
      m.X = X, m.st = S(col, M_CLOTH, .8f);
      for (float o : {-1.f, 1.f}) {
        const vec3 a{-w, y, o * z}, b{-top, -.006f, o * .006f}, c{top, -.006f, o * .006f}, d{w, y, o * z};
        m.cyl(a, b, r, r, 5, false), m.cyl(b, c, r, r, 5, false), m.cyl(c, d, r, r, 5, false);
      }
      m.X = mat4();
    };
    if (L.bag == 2 && own < 3) {  // of paper, with a flat bottom
      const vec3 kraft = own ? vec3{.47f, .39f, .30f} : L.bagC;
      sack(m, X, {{-.105f, .140f, .052f, 0}, {-.24f, .141f, .058f, 0}, {-.36f, .140f, .064f, 0}, {-.385f, .138f, .064f, 0}}, kraft, 6, .9f, nc), handle(.055f, .028f, -.11f, .046f, .0032f, kraft * .8f);
    } else if (L.bag == 2 && own < 5) {  // the soft one everybody brings along
      const vec3 col = own == 3 ? vec3{.62f, .58f, .48f} : L.bagC;
      sack(m, X, {{-.160f, .165f, .016f, .002f}, {-.185f, .168f, .028f, 0}, {-.26f, .166f, .058f, -.002f}, {-.35f, .160f, .070f, .003f}, {-.415f, .146f, .062f, 0}, {-.430f, .118f, .042f, 0}}, col, 6, .30f, nc), handle(.075f, .030f, -.17f, .014f, .0065f, col * .85f);
    } else if (L.bag == 2)  // thin, full of groceries
      sack(m, X, {{-.012f, .020f, .012f, 0}, {-.060f, .042f, .016f, 0}, {-.13f, .105f, .034f, 0}, {-.20f, .142f, .064f, .004f}, {-.29f, .150f, .086f, -.004f}, {-.36f, .128f, .080f, .003f}, {-.395f, .080f, .048f, 0}}, own == 5 ? vec3{.66f, .67f, .66f} : vec3{.34f, .37f, .40f}, 3, .1f, nc);
    else if (own < 3) {  // stiff leather
      m.X = X, m.st = S(L.bagC, M_PLAIN, .45f), m.roundBox({0, -.180f, 0}, {.198f, .138f, .038f}, .014f);
      m.st = S(0xa88a4a, M_METAL, .35f, 0, .9f);
      for (float o : {-.11f, .11f}) m.box({o, -.085f, .0f}, {.009f, .010f, .040f});
      m.st = S(0x1a1a1c, M_PLAIN, .5f), m.box({0, -.012f, 0}, {.055f, .008f, .011f});
      for (float o : {-.048f, .048f}) m.box({o, -.03f, 0}, {.007f, .022f, .010f});
      m.X = mat4();
    } else  // a soft one for the laptop
      sack(m, X, {{-.075f, .185f, .022f, 0}, {-.090f, .196f, .040f, 0}, {-.18f, .200f, .052f, 0}, {-.30f, .198f, .054f, 0}, {-.335f, .188f, .044f, 0}}, L.bagC, own < 5 ? 5 : 6, .75f, nc), handle(.070f, .040f, -.08f, .020f, .0068f, L.bagC * .7f);
  }
  static mat4 headFrame(const Skel &s, float grown) {
    const vec3 *j = s.j, fw = norm(j[J_LOOK] - j[J_HEAD]), hu = norm(projPlane(norm(j[J_HEAD] - j[J_NECK]), fw)), rt = cross(fw, hu);
    if (gHeadless) grown = .001f;
    mat4 X = BodyKit::fr(fw * grown, hu * grown, rt * grown, j[gHeadless ? J_NECK : J_HEAD]);
    return X;
  }
  // Glasses, in front of the eyes this face has: gap says how far apart they are.
  static void glasses(MB &m, const mat4 &X, const Look &L, float gap, bool fine) {
    const bool rose = L.glasses == 6, dark = L.glasses > 3, wire = L.glasses == 1 || L.glasses > 4;  // 6: gear.h
    const vec3 rim = rose ? vec3{.62f, .44f, .16f} : wire ? vec3{.32f, .30f, .28f} : L.glasses == 3 ? vec3{.12f, .06f, .035f} : vec3{.035f, .035f, .04f};
    const float w = wire ? .0007f : .0017f, z0 = .0315f + gap, y0 = -.001f, a_ = rose ? .0205f : .0225f, b_ = rose ? .0205f : .0165f;
    const Finish frame_ = S(rim, wire ? M_METAL : M_PLAIN, .3f, 0, wire ? .7f : 0);
    m.X = X;
    for (float o : {-1.f, 1.f}) {
      vec3 was;
      const int n = fine ? 22 : 10;
      const auto at = [&](float ca, float sa, float k) { const float y = y0 + b_ * k * sgn(sa) * powf(fabsf(sa), rose ? 1.f : .78f), z = z0 + a_ * k * sgn(ca) * powf(fabsf(ca), rose ? 1.f : .78f); return vec3{.1035f - z * z * 3.4f, y, o * z}; };
      if (dark) {
        m.st = S(rose ? 0xf07aa0 : 0x0c0d10, M_PLAIN, .10f);
        const uint32_t c = m.vert(at(0, 0, 1), {1, 0, 0}, {0, 0});
        for (int i = 0; i <= n; i++) m.vert(at(cosf(TAU * i / n), sinf(TAU * i / n), 1), norm(vec3{1, 0, o * .22f * cosf(TAU * i / n)}), {0, 0});
        for (int i = 0; i < n; i++) m.tri(c, c + 1 + i, c + 2 + i);
      }
      m.st = frame_;
      for (int i = 0; i <= n; i++) {
        const vec3 p = at(cosf(TAU * i / n), sinf(TAU * i / n), 1);
        if (i) m.cyl(was, p, w, w, 4, false);
        was = p;
      }
      const vec3 h = at(1, .32f, 1.02f), e{.022f, .006f, o * .0775f};  // hinge, and where it lies on the ear
      m.cyl(h, h + vec3{-.008f, 0, o * .0025f}, w * 1.3f, w * 1.3f, 4, false);
      m.cyl(h + vec3{-.008f, 0, o * .0025f}, e, w * 1.2f, w * 1.1f, 4, false);
      m.cyl(e, e + vec3{-.020f, -.016f, o * -.002f}, w * 1.1f, w * .9f, 4, false);
    }
    const float zi = z0 - a_;
    m.cyl({.1035f - zi * zi * 3.4f, y0 + .004f, -zi}, {.1055f, y0 + .0065f, 0}, w * 1.1f, w * 1.1f, 4, false);
    m.cyl({.1055f, y0 + .0065f, 0}, {.1035f - zi * zi * 3.4f, y0 + .004f, zi}, w * 1.1f, w * 1.1f, 4, false);
    m.X = mat4();
  }
  static void phones(MB &m, const mat4 &X, const Look &L) {
    const mat4 was = m.X;
    m.X = X, m.st = S(0xb8bcc2, M_METAL, .35f, 0, .8f);
    vec3 a{-.01f, 0, .088f};
    for (int i = 0; i < 10; i++) {
      const float t = PI * (i + 1) / 10, r = L.hatT == 1 || L.hairT == 2 ? 1.12f : 1;
      const vec3 b{-.01f, .152f * sinf(t) * r, .088f * cosf(t)};
      m.cyl(a, b, .005f, .005f, 5, false), a = b;
    }
    for (float o : {-1.f, 1.f}) {
      m.st = S(0x17171a, M_PLAIN, .6f), m.cyl({-.008f, .002f, o * .076f}, {-.008f, .002f, o * .098f}, .034f, .030f, 12);
      m.st = S(L.trim, M_PLAIN, .4f), m.cyl({-.008f, .002f, o * .098f}, {-.008f, .002f, o * .101f}, .018f, .016f, 10);
    }
    m.X = was;
  }
  void draw(MB &m, const Skel &s, const Look &L, int lod, int minimum = 0) {
    if (held > 96u << 20) thin();
    int q = std::max(minimum, levelOf(s, L, lod));
    Figure &f = of(L);
    if (!f.l[q].ready && madeAt == gTime)  // one is dressed in a picture, or it stutters where many come close at once: the others keep the level they have a moment longer
      for (int d = 1; d < (int)(sizeof f.l / sizeof *f.l); d++)
        for (int e : {q + d, q - d})
          if (e >= 0 && e < (int)(sizeof f.l / sizeof *f.l) && f.l[e].ready) q = e, d = 99;
    if (!f.l[q].ready) f.make(q), held += f.l[q].bytes(), madeAt = gTime;
    f.l[q].used = ++now;
    float now_[9] = {};
    if (q < 2) {
      const float t = gTime + L.seed * 7.31f, c = fmodf(t, 3.1f + (L.seed % 7) * .37f);
      const float lid = (L.fem ? .14f : .035f) + .10f * sat(-gFace.up);
      now_[0] = lerp(lid, 1.f, smooth(.0f, .06f, c) * smooth(.20f, .09f, c));
      if (gFace.talk > 0) {
        const float a = .5f + .5f * sinf(t * 21.f + .74f * sinf(t * 6.f)), b = .65f + .35f * sinf(t * 9.7f + 1.3f);
        now_[1] = gFace.talk * .32f * a * b, now_[3] = gFace.talk * .11f * (1 - a) * b, now_[4] = .25f * gFace.talk * sinf(t * 1.9f);
      }
      now_[2] = L.hero ? 0 : .05f + .05f * sinf(t * .21f);
      for (int h = 0; h < 2; h++) {
        const float pl = len(s.j[h ? J_PMR : J_PML] - s.j[h ? J_HAR : J_HAL]);
        float g = pl < .135f ? sat((pl - .075f) / .04f) : 0;
        if (h && (L.bag == 2 || L.bag == 3)) g = 1;
        now_[5 + h] = g, now_[7 + h] = !h && L.hold ? 1.f : 0;
        if (now_[7 + h] > 0) now_[5 + h] = 0;
        else if (pl < .135f && g < 1) {
          // The hold is about halfway to the fist. Follow the arc through
          // those two shapes to uncurl the fingertips on a free hand.
          const float t_ = .33f + .09f * sinf(t * 2.3f + h * PI) + .10f * gFace.talk;
          now_[5 + h] += (1 - g) * t_ * (1 + t_) * .5f;
          now_[7 + h] = -(1 - g) * t_ * (2 + t_);
        }
      }
    }
    f.draw(m, s, q, q < 2 ? now_ : nullptr, s.hid);
    if (L.hatT == 11) {  // a fire fighter's helmet is a hard thing of its own, see hatMesh
      Finish pal[C_N];
      pal[C_HAT] = S(L.hat, M_PLAIN, .35f), pal[C_HAT2] = S(0x17181a, M_PLAIN, .4f), pal[C_TRIM] = pal[C_HAT];
      stamp(m, hatMesh(11, q == 0 ? 2 : q < 3 ? 1 : 0), headFrame(s, f.grown), pal);
    }
    if (L.glasses && q < 3 && !(L.glasses > 3 && indoorsAt(s.j[J_HEAD]))) glasses(m, headFrame(s, f.grown), L, .003f * f.mix[BodyKit::S_EYEGAP] - (L.fem ? .0015f : 0), q == 0);
    if (L.phones && q < 3) phones(m, headFrame(s, f.grown), L);
    if ((L.hold || L.bag == 2 || L.bag == 3) && q < 3) carried(m, s, L, q == 0);
  }
};
static Figures figures;
