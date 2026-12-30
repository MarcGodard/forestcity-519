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
    for (int i = 0; i < Sculpt::N; ++i)
      if (l.sculpt.v[i]) in(i * 256 + l.sculpt.v[i]);
    if (l.sculpt.leftInk || l.sculpt.rightInk || l.sculpt.footwear)
      in(0x1000000u | l.sculpt.leftInk | l.sculpt.rightInk << 8 | l.sculpt.footwear << 16);
    if (l.sculpt.brows) in(Sculpt::N * 256 + l.sculpt.brows);
    return h;
  }
  static vec3 cloth(vec3 c) { return c * std::min(1.f, .62f / std::max(.01f, std::max(c.x, std::max(c.y, c.z)))); }  // white is kept below burning out in the sun
  // A face: the number picks its features, the town number shifts all of them a little, so that no two are the same.
  static void features(const Look &L, float *w) {
    typedef BodyKit K;
    Rng a((uint32_t)(L.face * 7919 + (L.fem ? 104729 : 31))), b((uint32_t)(L.town * 2654435761u ^ (uint32_t)L.seed * 40503u));
    const auto bell = [](Rng &r) { return (r.f() + r.f() + r.f() - 1.5f) / 1.5f; };
    const bool full = L.face == 6 || L.face == 7 || L.face >= 32, dark = std::max(L.hair.x, L.hair.y) < .13f || L.age > .69f;
    const bool custom = !L.town && L.face >= FACES;
    const float east = custom ? (L.face >= 24 && L.face < 32 ? 1.f : 0.f) : !full && dark && L.skin.y > .45f && L.skin.y < .72f && L.skin.x - L.skin.z < .34f ? ((L.seed * 13 + L.town) % 10 < 4 ? 1.f : 0) : 0;
    if (full) w[K::S_AFRICAN] = .62f + .38f * a.f();
    if (east) w[K::S_ASIAN] = .70f + .30f * a.f(), w[K::S_EYEFOLD] = .15f * a.f();
    if (!custom && !full && !east && L.skin.y < .50f) w[K::S_AFRICAN] = .22f, w[K::S_NOSEHUMP] = .25f;
    static const struct { int id; float r; } F[] = {{K::S_FAT, .50f}, {K::S_WIDE, .32f}, {K::S_TALL, .30f}, {K::S_BROW, .35f}, {K::S_TEMPLE, .45f}, {K::S_BROWANG, .45f}, {K::S_BROWUP, .45f}, {K::S_EYESIZE, .38f}, {K::S_EYEGAP, .32f}, {K::S_EYETILT, .50f}, {K::S_EYEDEEP, .35f}, {K::S_NOSEWIDE, .50f},
      {K::S_NOSELONG, .50f}, {K::S_NOSEOUT, .45f}, {K::S_NOSEHUMP, .60f}, {K::S_NOSETIP, .60f}, {K::S_NOSTRIL, .45f}, {K::S_MOUTHWIDE, .45f}, {K::S_LIPUP, .50f}, {K::S_LIPLOW, .50f}, {K::S_MOUTHUP, .35f}, {K::S_CHEEKBONE, .60f}, {K::S_CHEEK, .55f}, {K::S_CHINWIDE, .50f}, {K::S_CHINTALL, .45f}, {K::S_CHINOUT, .50f}, {K::S_JAW, .45f},
      {K::S_EARSIZE, .60f}, {K::S_EAROUT, .60f}, {K::S_NECKWIDE, .30f}};
    for (const auto &f : F) w[f.id] += f.r * (bell(a) * 1.25f + (L.town ? bell(b) * .55f : 0)) * (L.fem ? .85f : 1.f);
    const int form = K::S_OVAL + (int)(a.f() * 3.99f);  // oval, round, square, pointed
    w[form] = .15f + .45f * a.f();
    // Keep the brow ridge and angle of the jaw even on the leanest faces.
    w[K::S_SQUARE] += L.fem ? .03f : .23f;
    w[K::S_ROUND] *= .60f;
    w[K::S_TALL] += .095f;
    w[K::S_JAW] = .68f*w[K::S_JAW] + (L.fem ? .04f : .20f);
    w[K::S_CHINWIDE] += L.fem ? .08f : .31f;
    w[K::S_CHINOUT] += L.fem ? .06f : .19f;
    w[K::S_CHINTALL] *= .58f;
    w[K::S_BROW] += L.fem ? .10f : .34f;
    w[K::S_EYESIZE] = .75f*w[K::S_EYESIZE] - (L.fem ? .055f : .15f);
    w[K::S_MOUTHWIDE] += .245f;
    w[K::S_CHEEK] -= .105f;
    w[K::S_NOSEOUT] += .12f;
    w[K::S_NECKWIDE] += L.fem ? .06f : .24f;
    w[K::S_LIPUP] = .72f * w[K::S_LIPUP] + (L.fem ? .02f : -.07f);
    w[K::S_LIPLOW] = .71f * w[K::S_LIPLOW] + (L.fem ? .03f : -.04f);
    // at rest most people look calm, some of them pleased
    w[K::S_BROWSOFT] = .18f + .21f * a.f(), w[K::S_BROWUP] += L.fem ? .15f : .11f, w[K::S_BROWANG] = w[K::S_BROWANG] * .44f - .18f;
    w[K::S_MOUTHANG] = .45f + .25f * bell(b);
    w[K::S_SMILES] = .105f + .16f * b.f();
    w[K::S_FAT] = .68f * w[K::S_FAT] + .34f * L.belly + .65f * std::max(0.f, L.bulk - 1.08f), w[K::S_DBLCHIN] = clampf(L.belly * .8f - .2f, 0, 1);
    w[K::S_OLD] = clampf(.025f + L.age * .87f, .07f, .88f), w[K::S_EYEBAG] = clampf(.065f + .6f*L.age, 0, .6f), w[K::S_LAUGH] = clampf(.12f + .68f*L.age, 0, .75f);
    // Use the same deltas on the head, lashes, teeth, eyes and hair.
    static const struct { int shape; float range; } edit[] = {
      {K::S_WIDE,.56f}, {K::S_TALL,.43f}, {K::S_TEMPLE,.65f}, {K::S_CHEEKBONE,.73f}, {K::S_CHEEK,.63f},
      {K::S_JAW,.73f}, {K::S_CHINWIDE,.67f}, {K::S_CHINTALL,.55f}, {K::S_CHINOUT,.67f}, {K::S_EARSIZE,.74f}, {K::S_EAROUT,.80f},
      {K::S_EYESIZE,.38f}, {K::S_EYEGAP,.49f}, {K::S_EYETILT,.67f}, {K::S_EYEDEEP,.51f}, {K::S_EYEFOLD,.46f},
      {K::S_BROW,.57f}, {K::S_BROWANG,.70f}, {K::S_BROWUP,.60f},
      {K::S_NOSEWIDE,.64f}, {K::S_NOSELONG,.61f}, {K::S_NOSEHUMP,.81f}, {K::S_NOSEOUT,.68f}, {K::S_NOSETIP,.68f},
      {K::S_NOSTRIL,.54f}, {K::S_MOUTHWIDE,.54f}, {K::S_MOUTHUP,.44f}, {K::S_LIPUP,.45f}, {K::S_LIPLOW,.47f},
      {K::S_MOUTHANG,.53f}, {K::S_NECKWIDE,.51f}
    };
    static_assert(sizeof edit / sizeof *edit == Sculpt::MUSCLE, "one target per facial measure");
    for (int i = 0; i < Sculpt::MUSCLE; ++i) if (L.sculpt.v[i]) {
      float &x = w[edit[i].shape];
      x = clampf(x + edit[i].range * .194f * Sculpt::steps(L.sculpt.v[i]), -.75f, .84f);
    }
  }
  static uint8_t hairByte(vec3 h, int hi2) {  // as faceFinish()
    const vec3 c = h * std::min(1.f, .60f / (std::max(h.x, std::max(h.y, h.z)) + 1e-4f));
    const float v = std::max(c.x, std::max(c.y, c.z)) + 1e-4f, g = c.y / v, b = c.z / v;
    return (uint8_t)((int)(sqrtf(sat(v / .60f)) * 15 + .5f) | (b > .80f ? 0 : g < .60f ? 2 : g > .765f ? 3 : 1) << 4 | hi2 << 6);
  }
  static void dress(const Look &L, Figure &f) {
    typedef BodyKit K;
    static const int HEAD = bodyKit.find("head"), EYES = bodyKit.find("eyes"), TEETH = bodyKit.find("teeth"), LASH = bodyKit.find("lashes"), ARMS = bodyKit.find("arms"), LEGS = bodyKit.find("legs");
    float *w = f.mix;
    f.fem = L.fem, f.grown = L.scale, f.under = L.hatT == 5 ? 0 : L.hatT;
    features(L, w);
    w[K::S_FEM] = L.fem;
    w[K::S_HEAVY] = clampf(L.belly * .62f + (L.bulk - 1) * 1.6f, 0, 1.15f), w[K::S_THIN] = clampf((1 - L.bulk) * 3.2f, 0, .55f), w[K::S_MUSC] = L.hero ? .25f : clampf((L.bulk - 1.02f) * 2 - L.belly, 0, .4f);
    if (const int level = Sculpt::steps(L.sculpt.v[Sculpt::MUSCLE]))
      w[K::S_MUSC] = .25f + (level > 0 ? .135f : .0625f) * level;
    const uint32_t id = (uint32_t)(L.seed + 1) * 2654435761u;
    f.tilt = ((id >> 15) & 255) / 127.5f - 1;
    const int town = L.town;
    const auto lay = [](int part) { return (uint8_t)(8 + bodyKit.part[part].tex - 2); };
    const auto add = [&](const char *n, vec3 c, uint8_t a, uint8_t b, float puff = 0) {
      int p = bodyKit.find((std::string(L.fem ? "f_" : "m_") + n).c_str());
      if (p < 0) p = bodyKit.find((std::string(L.fem ? "m_" : "f_") + n).c_str());  // a man in a skirt: there is one cut only
      if (p < 0) return;
      // The blues of indigo and the pigment in jersey lose colour in the wash.
      const int fabric = a & 15;
      if (fabric == 1 || fabric == 0 || fabric == 4) {
        const float grey = dot(c,vec3{.25f,.63f,.12f});
        const float dye = fabric == 1 ? .44f : fabric == 4 ? .81f : a == 0 ? .46f : .68f;
        c = lerp(vec3{grey,grey,grey}, c, dye);
      }
      // Keep the ink the same colour even in the shadow under an arm.
      if ((a>>4) == 4 || (a>>4) == 7 || (a>>4) == 11)
        if (dot(c,vec3{.23f,.66f,.11f}) > .19f) b |= 128;
      f.wear.push_back({p, cloth(c), a, b, lay(p), 0, 255, puff});
    };
    const bool scrubs = (L.wear & WR_BADGE) && !(L.wear & WR_BELT) && L.topT == 0 && L.hatT != 9;
    const bool vest = L.wear & WR_VEST;
    const bool cook = (L.wear & WR_APRON) && L.topT == 2;
    const bool shorts = L.wear & WR_SHORTS && !L.skirt, tie = L.wear & WR_TIE, shirt = L.topT == 0 && (L.shirt || tie), longS = !scrubs && (L.topT || L.longS || shirt);
    // the skin that shows
    const int ages = (int)(sat(L.age) * 3 + .5f), beard = L.beard == 3 ? 1 : L.beard == 1 ? 2 : L.beard == 2 ? 3 : L.beard;
    const bool open = (scrubs || shirt || (!vest && L.topT == 2 && L.pat != 4 && !cook) || L.topT == 4) && !(L.hatT == 9 || L.wear & WR_SCARF);  // a collar that shows some chest
    const int row = (town ? town : L.face) % 3;
    const int brows = L.sculpt.brows ? L.sculpt.brows - 1 : row == 1 && L.fem ? 2 : row;
    f.wear.push_back({HEAD, L.skin, (uint8_t)(brows | (beard & 3) << 2 | ages << 4 | L.freckles << 6 | L.fem << 7), hairByte(L.hair, L.fem ? L.makeup & 3 : beard >> 2), 0, 0, L.hatT == 9 ? 0 : 1});
    // Six bits of lip colour, two of hair coverage.
    const int scalp = L.hairT == 22 ? 1 : L.hairT == 8 ? 0 : L.hairT == 3 || (!town && (L.hairT == 10 || L.hairT == 19)) ? 2 : 3;
    f.wear.back().shade = scalp * 64 + int(id >> 20 & 63);
    f.wear.back().in = !open;
    f.wear.push_back({EYES, vec3{1, 1, 1}, (uint8_t)L.eyes, 0, 2});
    f.wear.push_back({TEETH, vec3{1, 1, 1}, 0, 0, 3});
    if (LASH >= 0) f.wear.push_back({LASH, L.fem ? vec3{.012f, .010f, .010f} : vec3{.05f, .035f, .025f}, 0, 0, (uint8_t)(128 + bodyKit.part[LASH].tex - 2)});
    if (L.wear & WR_GLOVES) f.wear.push_back({ARMS, cloth(L.glove), 5, 8, 8, 0, 0, .0025f});
    else {
      const uint8_t ink=longS ? 0 : L.sculpt.leftInk | (L.sculpt.rightInk << 4);
      f.wear.push_back({ARMS, L.skin, (uint8_t)(ages << 4), ink, 1, 0, longS ? 0 : 2});
    }
    // below
    const int extra=L.sculpt.footwear;
    const int pairType=extra && extra<=3 && L.shoeT==(extra==3 ? 2 : 0) ? extra+2 : std::max(0,std::min(2,L.shoeT));
    const bool jeans = L.legT == 1 || (!L.legT && L.pants.z > L.pants.x * 1.25f && L.topT != 4 && L.topT != 6 && !(L.wear & WR_BELT));
    const uint8_t old = (uint8_t)(id >> 7 & 15);
    if (L.skirt) add("skirt", L.pants, 6, old);
    else if (scrubs) add(L.fem ? "jeans" : "trousers", L.pants, 6, old);
    else if (jeans || L.fem) add("jeans", L.pants, jeans ? 1 : L.legT == 3 ? 0 : 6, old);
    else add("trousers", L.pants, L.legT == 2 || L.topT == 4 ? 2 : L.legT == 3 || L.stripes ? 0 : 6, old);
    f.wear.back().tuck = L.topT == 3 ? (L.fem ? .57f : .607f) : L.topT == 5 || (L.topT == 2 && L.pat == 4) ? .775f :
                         L.topT == 4 || L.topT == 2 ? (L.fem ? .825f : .852f) : (longS && !shirt) || scrubs ? .872f : .91f;
    if (L.wear & WR_BUNKER) f.wear.back().bands = 2, f.wear.back().puff = .010f;
    if (shorts) f.wear.back().cut = .555f, f.wear.back().puff = L.fem ? .015f : .009f;
    if (!L.skirt && !shorts) {
      Figure::Wear &leg=f.wear.back();
      leg.ease=clampf(.038f*(L.baggy-1),-.006f,.021f);
      if (scrubs || (L.wear & WR_VEST)) leg.ease=std::max(.010f,leg.ease);
      else if ((L.legT>=3 || L.stripes) && !(L.wear & WR_BUNKER)) {
        leg.a=L.legT==4 ? 14 : 13;
        leg.k=(uint8_t)bodyKit.layer("plain");
        leg.ease=std::max(.009f,leg.ease);
        if (L.stripes) leg.b|=128;
      }
      leg.boot=pairType==2 || pairType>=4;
    }
    if (L.skirt || shorts) {
      const vec3 legs = L.skirt ? legColour(L) : L.skin;
      if (legs.x == L.skin.x && legs.y == L.skin.y) f.wear.push_back({LEGS, L.skin, 0, 0, 1, 0, 1});
      else f.wear.push_back({LEGS, cloth(legs), 0, 0, 1, 0, 1, .001f});
      f.wear.back().lo = .095f;
      f.wear.back().hi = shorts ? .70f : .677f;
    }
    const size_t firstTop = f.wear.size();
    if (vest) {
      // Lay the vest on the outer garment. Tuck ties inside the closed front.
      const char *cut = L.topT == 2 ? "parka" : L.topT == 3 ? "coat" : L.topT == 4 ? "suit" :
                        L.topT == 5 ? "puffer" : shirt ? "shirt" : longS ? "sweater" : "tee";
      add(cut, L.top, 7, old);
      Figure::Wear &shell = f.wear.back();
      shell.k = (uint8_t)bodyKit.layer("plain");
      if (L.topT == 4) shell.under = true, shell.col2 = shell.col3 = vec3{.60f, .60f, .585f};
    } else if (scrubs) add("scrub",L.top,8,old);
    else if (cook) {
      add("sweater",L.top,15,old);
      f.wear.back().k=(uint8_t)bodyKit.layer("plain");
    }
    else if (L.topT == 0) {
      const int print = L.pat==4 || L.pat==7 || L.pat==11 || L.pat==12 ? L.pat<<4 : 0;
      if (shirt && !tie && !L.fem && L.town && L.age < .6f && (id >> 13 & 3) == 0) {  // open, over a tee
        static const vec3 T[] = {{.50f, .49f, .47f}, {.05f, .052f, .06f}, {.22f, .225f, .23f}, {.42f, .41f, .38f}};
        add("tee", T[id >> 17 & 3], 0, old, -.009f);
        f.wear.back().bib = true;
        add("open", L.top, (uint8_t)(6 | (L.pat <= 5 ? L.pat : 0) << 4), old);
      } else if (shirt) add("shirt", L.top, (uint8_t)(6 | (L.pat <= 5 ? L.pat : 0) << 4), old);
      else if (L.longS) add("sweater", L.top, (uint8_t)(print | (L.pat == 8 || L.pat == 12 ? 4 : 0)), (uint8_t)(old | 16));
      else add("tee", L.top, (uint8_t)print, old);
    } else if (L.wear & WR_BUNKER) add("parka", L.top, 6, old), f.wear.back().bands = 1;
    else if (L.topT == 3) add("coat", L.top, 2, old);
    else if (L.topT == 4) add("suit", L.top, 12, old), f.wear.back().under = true, f.wear.back().col2 = vec3{.60f, .60f, .585f}, f.wear.back().col3 = L.trim.x == L.skin.x ? vec3{.10f, .12f, .20f} : cloth(L.trim);
    else if (L.topT == 2 && L.pat != 4) add("jacket", L.top, L.pat == 2 ? 5 : L.pat == 1 ? 1 : 6, old), f.wear.back().under = true, f.wear.back().col2 = f.wear.back().col3 = cloth(L.wear & (WR_PATCH | WR_APRON) ? L.top : L.top2);  // a uniform goes on under it
    else if (L.topT == 5 && L.wear & WR_BELT) add("parka", L.top, 6, old);  // soldiers: a field jacket, no down
    else if (L.topT == 5) add("puffer", L.top, 3, (uint8_t)(old | 32));
    else if (L.topT == 2) add("parka", L.top, 3, old);
    else if (L.topT==6) {
      add("sweater",L.top,13,(uint8_t)(old|16|128));
      f.wear.back().k=(uint8_t)bodyKit.layer("plain");
    } else {
      add("sweater", L.top, 0, (uint8_t)(old | 16));
      if (const int p = bodyKit.layer(L.fem ? "f_hoodie" : "m_hoodie"); L.topT == 1 && p > 0) f.wear.back().k = (uint8_t)p;
    }
    const int outer=(int)f.wear.size()-1;
    if (L.wear & WR_BRASS) f.wear.back().b |= 64;
    for (size_t i = firstTop; i < f.wear.size(); ++i) f.wear[i].top = true;
    // shoes
    static const int SHOE[] = {bodyKit.find("runner"), bodyKit.find("shoe"), bodyKit.find("boot"),
                               bodyKit.find("trainer"), bodyKit.find("highTop"), bodyKit.find("chelsea")};
    static const uint8_t finish[] = {0,1,3,6,7,8};
    const int style=SHOE[pairType]<0 ? 0 : pairType;
    const vec3 socks=style==1 || L.skirt || (id>>11 & 1) ? vec3{.032f,.032f,.037f} : vec3{.51f,.50f,.47f};
    f.wear.push_back({SHOE[style], cloth(L.shoe), finish[style], 0, 4});
    Figure::Wear &pair=f.wear.back();
    pair.under=true;
    pair.socks=L.skirt || shorts;
    pair.col2=socks;
    pair.col3=style==0 || style==3 || style==4 ? vec3{.53f,.52f,.48f} : style==1 ? L.shoe*.32f : vec3{.21f,.136f,.069f};
    // on the head and round the neck
    const auto on = [&](const char *n, vec3 c, uint8_t a, uint8_t b) {
      const int p = bodyKit.find(n);
      if (p >= 0) f.wear.push_back({p, cloth(c), a, b, lay(p)});
    };
    static const char *const HAT[] = {"", "toque", "cap", "bucket", "fedora", "hoodup", "service", "hardhat", "cook", "hijab", "turban"};
    static const uint8_t MADE[] = {0, 4, 6, 6, 2, 0, 2, 3, 6, 0, 6};
    if (L.hatT > 0 && L.hatT < 11) {
      on(L.hatT==2 && L.capBack ? "capback" : HAT[L.hatT], L.hat, MADE[L.hatT], L.hatT == 1 ? 16 : 0);
      if (L.hatT == 9 && !f.wear.empty()) f.wear.back().puff = L.topT == 5 ? .032f : L.topT == 2 || L.topT == 3 ? .021f : .011f;
      if (L.hatT == 6 && !f.wear.empty()) f.wear.back().under = true, f.wear.back().col2 = {.016f, .016f, .019f}, f.wear.back().col3 = rgb(0xc9a24a);
    }
    if (L.topT == 3 && !vest && L.hatT != 9) on("turn", L.top * .92f, 2, 0);
    if (cook && L.hatT != 9) on("chef",L.top,6,0);
    else if (L.hatT != 9 && ((vest && (L.topT == 2 || L.topT == 3)) || L.topT == 5 || (L.topT == 2 && L.pat == 4) || L.wear & WR_BUNKER)) on("stand", L.top, 3, 0);
    if (L.wear & WR_SCARF) on("scarf", lerp(L.top2,vec3{.23f,.20f,.18f},.18f), 11, id >> 5 & 1), f.wear.back().puff = L.topT == 5 ? .012f : 0;
    if ((L.topT == 1 || L.wear & WR_HOOD) && L.hatT != 5) {
      const vec3 fleece = f.wear[outer].col;
      on("hood", L.topT == 1 ? fleece : L.hood, 0, 0);
    }
    if (L.topT == 1 && L.hatT != 5) {
      on("strings", vec3{.49f,.48f,.45f}, 0, 0);
      f.wear.back().under = true, f.wear.back().col2 = {.25f,.24f,.23f};
    }
    // what goes over it
    const float out = L.topT == 5 && !(L.wear & WR_BELT) ? .036f : L.topT == 2 && L.pat != 4 ? .030f : L.topT == 3 || L.topT == 2 || L.topT == 5 ? .024f : L.topT ? .010f : 0;
    const auto more = [&](const char *n, vec3 c, uint8_t a, vec3 second = {0, 0, 0}) {
      const int p = bodyKit.find(n);
      if (p < 0) return;
      f.wear.push_back({p, cloth(c), a, 0, lay(p), 0, 255, out});
      f.wear.back().over = true, f.wear.back().under = second.x > 0, f.wear.back().col2 = second;
    };
    const vec3 metal{.45f, .46f, .48f};
    if (L.wear & WR_APRON) {
      more("apron",L.trim,9);
      f.wear.back().puff=.003f, f.wear.back().onto=outer;
    }
    if (L.wear & WR_BELT) more("duty", {.030f, .029f, .032f}, 5, metal);
    else if (L.wear & WR_POUCH) more("belt", L.bagC, 5, metal);
    if (tie && !vest && L.topT == 0) {
      int on_ = -1;
      for (size_t i = 0; i < f.wear.size(); i++)
        if (bodyKit.part[f.wear[i].part].name == (L.fem ? "f_shirt" : "m_shirt")) on_ = (int)i;
      const float grey=dot(L.trim,vec3{.25f,.63f,.12f});
      more("tie", lerp(L.trim,vec3{grey,grey,grey},.32f)*.84f, 6, cloth(L.top)), f.wear.back().puff = 0, f.wear.back().onto = on_;
    }
    if (L.wear & WR_BADGE && !scrubs) more("badge", rgb(0xd2aa48), 5);
    if (L.wear & WR_PATCH) more("patches", rgb(0x24427e), 4), f.wear.back().puff = std::min(out, .010f);  // sleeves stand off the arm less than a jacket off the chest
    if (L.bag == 1) more("backpack", L.bagC, 10), f.wear.back().onto=outer, f.wear.back().b=32;
    if (L.bag == 4) {
      more("satchel", L.bagC, 10);
      f.wear.back().onto=outer;
      if (L.bagC.x > L.bagC.z * 1.22f || (id >> 13 & 1)) f.wear.back().b=128;
    }
    // hair
    static const char *const M[] = {
      "short01", "long01", "afro01", "", "ponytail01", "jaw", "spikes", "rows", "", "knot", "crest", "short02",
      "quiff", "curls", "shoulder", "jaw", "jaw", "ponytail01", "short01", "taper", "puff", "coils", "", "part"
    };
    const int cut = std::max(0, std::min(23, L.hairT));
    const char *h = M[cut];
    if (town) {
      if (cut == 7) h = "short04";
      if (cut == 6 || cut == 10 || cut == 12) h = "short01";
      if (cut == 9) h = "ponytail01";
      if (cut == 13) h = "short02";
    }
    if (L.fem && (cut == 0 || (town && (cut == 11 || cut == 12)))) h = "short04";
    if (L.hatT && (cut == 9 || cut == 20)) h = "part";
    if (*h && !(L.hatT == 5 || L.hatT >= 9)) {
      const int p = bodyKit.find(h);
      const vec3 c = L.hair * std::min(1.f, .60f / (std::max(L.hair.x, std::max(L.hair.y, L.hair.z)) + 1e-4f));
      if (p >= 0) {
        static const int longHair = bodyKit.find("long01");
        const bool parted = longHair >= 0 && bodyKit.part[p].tex == bodyKit.part[longHair].tex;
        f.wear.push_back({p, c, (uint8_t)parted, 0, (uint8_t)(128 + bodyKit.part[p].tex - 2)});
        if (parted) f.wear.back().under = true, f.wear.back().col2 = L.skin * (cut==7 ? .57f : .72f);
      }
      if (p >= 0 && !f.under && !f.wear.back().a && bodyKit.part[p].name!="curls" && cut<19)
        f.wear.back().puff = bodyKit.part[p].name=="short04" ? .002f : .004f;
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
  static void mobile(MB &m, const Skel &s, int q, float scale, bool lit, bool fine) {
    const mat4 was = m.X, palm = BodyKit::palm(s, q);
    const float side = q ? -1.f : 1.f;
    m.X = BodyKit::fr(xdir(palm, {0,-1,0}), xdir(palm, {0,0,side}), xdir(palm, {-side,0,0}),
                      xform(palm, vec3{0, -.088f, side*.031f} * scale));
    m.st = S(0x27292c, M_PLAIN, .30f);
    m.roundBox({}, PHONE, .0035f);
    m.st = lit ? S(0xa8b5c3, M_GLOW, .4f, .025f) : S(0x101218, M_PLAIN, .12f, .05f);
    m.box({0, .0042f, 0}, {PHONE.x-.005f, .0005f, PHONE.z-.003f});
    if (fine) {
      m.st = S(0x55585f, M_METAL, .26f);
      m.box({.018f, 0, -.034f}, {.012f, .0016f, .0007f});
      for (float x : {.047f,.060f}) {
        m.st = S(0x58585e, M_METAL, .23f);
        m.cyl({x,-.004f,.021f}, {x,-.006f,.021f}, .006f, .0056f, 10);
        m.st = S(0x080c12, M_PLAIN, .12f);
        m.cyl({x,-.006f,.021f}, {x,-.0065f,.021f}, .0046f, .0046f, 10);
      }
      if (lit) for (int i = 0; i < 4; ++i) {
        m.st = S(i&1 ? 0x3773a7 : 0x748493, M_GLOW, .45f, .02f);
        m.box({.043f-i*.025f, .0048f, i&1 ? .010f : -.008f}, {.007f,.0001f,i&1 ? .014f : .017f});
      }
    }
    m.X = was;
  }
  static void carried(MB &m, const Skel &s, const Look &L, bool fine) {
    const vec3 *j = s.j, hf = norm(cross(j[J_CHEST] - j[J_PELVIS], j[J_HIPR] - j[J_HIPL]));
    const auto hand = [&](int q, vec3 &hx, vec3 &pm) {
      const mat4 frame = BodyKit::palm(s, q);
      hx = xdir(frame, {0,-1,0}), pm = xdir(frame, {0,0,q ? -1.f : 1.f});
    };
    vec3 hx, pm;
    if (L.hold && !(s.hid & 1) && gFace.hands[0].pose != HP_SHUTTER) {
      if (L.hold == 1) mobile(m, s, 0, L.scale, false, fine);
      else {
        hand(0, hx, pm);
        const vec3 U{0, 1, 0}, c = j[J_HAL] + (hx * .076f + pm * .054f + U * .011f) * L.scale;
        const int n = fine ? 20 : 10;
        m.st = S(0xded8c9, M_PLAIN, .71f);
        m.cyl(c - U * .057f, c + U * .055f, .0255f, .033f, n);
        m.st = S(0x946942, M_PLAIN, .81f);
        m.cyl(c - U * .031f, c + U * .029f, .0282f, .0324f, n, false);
        m.st = S(0x3b3230, M_PLAIN, .4f);
        m.cyl(c + U * .054f, c + U * .061f, .0355f, .035f, n);
        if (fine) {
          m.cyl(c + U * .061f, c + U * .065f, .033f, .031f, n);
          m.cyl(c + U * .065f, c + U * .067f, .030f, .029f, n);
          m.st = S(0x171313, M_PLAIN, .6f);
          const vec3 spout = c + U * .067f - norm(flat(hf)) * .024f;
          m.cyl(spout, spout + U * .0004f, .003f, .003f, 8);
        }
      }
    }
    if (L.bag != 2 && L.bag != 3) return;
    hand(1, hx, pm);
    const vec3 ha = j[J_HAR], f = norm(flat(hf)), up = norm(j[J_CHEST] - j[J_PELVIS]);
    vec3 h = ha + (hx * .081f + pm * .033f) * L.scale;
    if (const float k = smooth(-.16f, -.02f, dot(ha - j[J_CHEST], up)); k > 0) h = lerp(h, j[J_ELR] + (ha - j[J_ELR]) * .22f - vec3{0, .045f, 0}, k);  // the hand is up: it hangs in the crook of the arm
    // The bag trails the hand as the other heel comes up.
    const float trail = clampf((j[J_ANL].y - j[J_ANR].y) * .32f, -.064f, .064f);
    const vec3 vertical{0,1,0}, axis = norm(vertical + f * trail);
    const mat4 X = BodyKit::fr(cross(axis,cross(f,vertical)), axis, cross(f,vertical), h);
    const int own = L.seed % 7, nc = fine ? 28 : 12;
    const auto handle = [&](float w, float top, float y, float z, float r, vec3 col) {
      m.X = X, m.st = S(col, M_CLOTH, .8f);
      for (float o : {-1.f, 1.f}) {
        const vec3 a{-w, y, o * z}, b{-top, 0, o * .005f}, c{top, 0, o * .005f}, d{w, y, o * z};
        m.cyl(a, b, r, r, 5, false), m.cyl(b, c, r, r, 5, false), m.cyl(c, d, r, r, 5, false);
      }
      m.X = mat4();
    };
    if (L.bag == 2 && own < 3) {  // of paper, with a flat bottom
      const vec3 kraft = own ? vec3{.47f, .39f, .30f} : L.bagC;
      sack(m, X, {{-.105f, .140f, .052f, 0}, {-.24f, .141f, .058f, 0}, {-.36f, .140f, .064f, 0}, {-.385f, .138f, .064f, 0}}, kraft, 6, .9f, nc), handle(.072f, .051f, -.11f, .046f, .0032f, kraft * .8f);
    } else if (L.bag == 2 && own < 5) {  // the soft one everybody brings along
      const vec3 col = own == 3 ? vec3{.62f, .58f, .48f} : L.bagC;
      sack(m, X, {{-.160f, .165f, .016f, .002f}, {-.185f, .168f, .028f, 0}, {-.26f, .166f, .058f, -.002f}, {-.35f, .160f, .070f, .003f}, {-.415f, .146f, .062f, 0}, {-.430f, .118f, .042f, 0}}, col, 6, .30f, nc), handle(.075f, .051f, -.17f, .014f, .0065f, col * .85f);
    } else if (L.bag == 2)  // thin, full of groceries
      sack(m, X, {{-.012f, .020f, .012f, 0}, {-.060f, .042f, .016f, 0}, {-.13f, .105f, .034f, 0}, {-.20f, .142f, .064f, .004f}, {-.29f, .150f, .086f, -.004f}, {-.36f, .128f, .080f, .003f}, {-.395f, .080f, .048f, 0}}, own == 5 ? vec3{.66f, .67f, .66f} : vec3{.34f, .37f, .40f}, 3, .1f, nc);
    else if (own < 3) {  // stiff leather
      m.X = X, m.st = S(L.bagC, M_PLAIN, .45f), m.roundBox({0, -.180f, 0}, {.198f, .138f, .038f}, .014f);
      m.st = S(0xa88a4a, M_METAL, .35f, 0, .9f);
      for (float o : {-.11f, .11f}) m.box({o, -.085f, .0f}, {.009f, .010f, .040f});
      m.st = S(0x1a1a1c, M_PLAIN, .5f), m.box({0, 0, 0}, {.055f, .008f, .010f});
      for (float o : {-.048f, .048f}) m.box({o, -.025f, 0}, {.007f, .025f, .010f});
      m.X = mat4();
    } else  // a soft one for the laptop
      sack(m, X, {{-.075f, .185f, .022f, 0}, {-.090f, .196f, .040f, 0}, {-.18f, .200f, .052f, 0}, {-.30f, .198f, .054f, 0}, {-.335f, .188f, .044f, 0}}, L.bagC, own < 5 ? 5 : 6, .75f, nc), handle(.070f, .051f, -.08f, .020f, .0068f, L.bagC * .7f);
  }
  static mat4 headFrame(const Skel &s, float grown) {
    const vec3 *j = s.j, fw = norm(j[J_LOOK] - j[J_HEAD]), hu = norm(projPlane(norm(j[J_HEAD] - j[J_NECK]), fw)), rt = cross(fw, hu);
    if (gHeadless) grown = .001f;
    mat4 X = BodyKit::fr(fw * grown, hu * grown, rt * grown, j[gHeadless ? J_NECK : J_HEAD]);
    return X;
  }
  // Glasses, in front of the eyes this face has: gap says how far apart they are.
  static void glasses(MB &m, const mat4 &X, const Look &L, const Figure::Level &head, float gap, bool fine) {
    const int style=L.glasses;
    const bool rose=style==6, gold=style==7, cat=style==8, brow=style==9, pilot=style==10, smoke=style==11, large=style==12;
    const bool round=rose || style==3 || gold || smoke;
    const bool wire=style==1 || style==5 || rose || gold || brow || pilot || smoke;
    const vec3 rim=rose || pilot || gold ? rgb(0xc6a361) : cat ? rgb(0x5c1f32) : large ? rgb(0x391c12) :
      smoke ? rgb(0x605854) : wire ? rgb(0x918478) : style==3 ? rgb(0x3d2317) : rgb(0x0b0b0e);
    const float w=wire ? .00094f : large ? .00235f : .00186f;
    const float a_=large || pilot ? .027f : round ? .023f : .0255f;
    const float b_=large || pilot || smoke ? .022f : round ? .0205f : wire ? .016f : .018f;
    const float z0=a_+.009f+gap, y0=head.bridge.y-(pilot ? .006f : .003f);
    const float front=std::max(head.lens,head.bridge.x+.0045f);
    const float shape=round ? .98f : wire || cat ? .74f : .62f;
    const Finish frame_=wire ? S(rim,M_BODY,2/255.f,0,4/255.f) : S(rim,M_PLAIN,.30f);
    m.X=X;
    for (float o : {-1.f, 1.f}) {
      const int n=fine ? 28 : 10;
      const auto at = [&](float ca, float sa) {
        float y=y0+b_*sgn(sa)*powf(fabsf(sa),shape), z=z0+a_*sgn(ca)*powf(fabsf(ca),shape);
        if (cat) {
          const float lift=smooth(-.52f,1.f,ca)*smooth(-.77f,.46f,sa);
          y+=.007f*lift, z+=.003f*lift;
        }
        if (pilot) z+=.005f*sat(-sa)*(1-ca*ca), y-=.003f*ca*(1-sa*sa);
        return vec3{front-z*z*2.6f+(y-y0)*.070f,y,o*z};
      };
      vec3 path[28];
      for (int i=0;i<n;++i) path[i]=at(cosf(TAU*i/n),sinf(TAU*i/n));
      if (L.shades()) {
        const unsigned tint=rose ? 0xf07aa0 : pilot ? 0x253630 : large ? 0x522922 : smoke ? 0x323246 : 0x202630;
        m.st=S(tint,M_BODY,5/255.f,0,4/255.f);
        const uint32_t c=m.vert(at(0,0)+vec3{.0014f,0,0},norm(vec3{1,-.07f,o*.16f}),{0,0});
        for (int i=0;i<n;i++) {
          const vec3 v=path[i];
          m.st.col=rgb(tint)*(.92f-.37f*clampf((v.y-y0)/b_,-1,1));
          m.vert(v,norm(vec3{1,-.07f+8*(v.y-y0),v.z*5.2f+8*(v.z-o*z0)}),{0,0});
        }
        for (int i=0;i<n;i++) {
          const uint32_t j=c+1+i,k=c+1+(i+1)%n;
          if (o>0) m.tri(c,k,j); else m.tri(c,j,k);
        }
      }
      // Join the rim through each bend so light runs along its whole length.
      const uint32_t first=(uint32_t)m.out->v.size();
      const int sides=fine ? 6 : 4;
      for (int i=0;i<n;++i) {
        const vec3 tangent=norm(path[(i+1)%n]-path[(i+n-1)%n]);
        const vec3 across=norm(cross(tangent,{1,0,0})), facing=cross(across,tangent);
        const float top=smooth(-.003f,.005f,path[i].y-y0);
        const float width=w*(1+(brow ? 1.72f : cat ? .36f : .08f)*top);
        m.st=brow && top>.5f ? S(0x2f1910,M_PLAIN,.32f) : frame_;
        for (int k=0;k<sides;k++) {
          const vec3 axis=facing*cosf(TAU*k/sides)+across*sinf(TAU*k/sides);
          m.vert(path[i]+axis*width,axis,{0,0});
          const uint32_t j=first+sides*i, l=first+sides*((i+1)%n);
          const int next=(k+1)%sides;
          m.tri(j+k,j+next,l+next);
          m.tri(j+k,l+next,l+k);
        }
      }
      m.st=frame_;
      if (pilot) m.cyl(at(-.72f,.694f),{front,y0+.017f,0},w,w,5,false);
      const vec3 h=at(.924f,.383f), hinge=h+vec3{-.004f,.0006f,o*.007f};
      const vec3 e{head.ear.x,head.ear.y+.001f,o*head.ear.z};
      const vec3 bow=lerp(hinge,e,.61f)+vec3{0,.001f,o*.0055f};
      m.cyl(h,hinge,w*1.45f,w*1.55f,5,false);
      m.cyl(hinge,bow,w*1.38f,w*1.18f,5,false);
      m.cyl(bow,e,w*1.18f,w*1.11f,5,false);
      m.cyl(e,e+vec3{-.020f,-.016f,o*-.002f},w*1.16f,w,5,false);
      const vec3 inner=at(-.966f,.259f), rest{head.bridge.x+.003f,head.bridge.y+.002f,0};
      m.cyl(inner,rest,w*1.14f,w*1.10f,5,false);
      if (fine) {
        const vec3 pad{head.bridge.x-.001f,head.bridge.y-.0035f,o*.007f};
        m.cyl(inner,pad,.00085f,.0011f,5,false);
        m.st=S(0x917864,M_PLAIN,.55f);
        m.ball(pad,{.0022f,.0040f,.0016f},6,4);
        m.st=S(wire ? 0x655746 : 0x95846e,M_METAL,.32f);
        m.ball(hinge,{.0017f,.0016f,.0019f},6,4);
      }
    }
    m.X = mat4();
  }
  static Finish polish(const Sculpt &a) {
    const unsigned metal[] = {0xd0d2d4,0xf3b653,0xde9377,0x47444a};
    return S(metal[a.metal & 3],M_BODY,2/255.f,0,4/255.f);
  }
  // Round wire, including the open ends of a septum ring.
  static void hoop(MB &m, vec3 centre, vec3 u, vec3 v, float wire, int n, float gap=0) {
    const vec3 side=norm(cross(u,v));
    const uint32_t base=(uint32_t)m.out->v.size();
    const int sides=n<12 ? 4 : 7;
    for (int i=0;i<=n;i++) {
      const float a=gap+(TAU-2*gap)*i/n;
      const vec3 p=centre+u*cosf(a)+v*sinf(a), r=norm(cross(v*cosf(a)-u*sinf(a),side));
      for (int j=0;j<sides;j++) {
        const float b=TAU*j/sides;
        const vec3 axis=r*cosf(b)+side*sinf(b);
        const uint32_t k=m.vert(p+axis*wire,axis,{0,0}), l=base+i*sides+(j+1)%sides;
        if (i) m.tri(k-sides,k,l), m.tri(k-sides,l,l-sides);
      }
      if (gap && (i==0 || i==n)) m.ball(p,{wire*2,wire*2,wire*2},7,5);
    }
  }
  static void piercings(MB &m, const mat4 &X, const Look &L, const Figure::Level &head, bool fine) {
    const Sculpt &a=L.sculpt;
    const int type=a.earrings, n=fine ? 20 : 9;
    const Finish metal=polish(a);
    m.X=X;
    const vec3 up{0,1,0};
    if (type && L.hatT!=9 && !L.phones) for (float o : {-1.f,1.f}) {
      if (a.earSide && a.earSide!=(o<0 ? 1 : 2)) continue;
      const vec3 out{.43f,0,.903f*o}, lobe{head.lobe.x,head.lobe.y,head.lobe.z*o};
      const vec3 stud=lobe+out*.0013f;
      m.st=metal;
      if (type==1 || type==2 || type==6 || type==7) {
        if (fine) m.cyl(lobe-out*.003f,stud,.0014f,.0033f,8,false);
        if (type==2) m.st=S(0xe3d9c9,M_PLAIN,.26f);
        const float r=type==2 ? .0046f : .0033f;
        m.ball(stud,{r,r,r},fine ? 10 : 6,fine ? 6 : 4);
      }
      if (type>=3 && type<=5) {
        const float r=type==4 ? .021f : .0087f;
        const vec3 c=lobe+out*.001f-up*r;
        hoop(m,c,up*r,out*r,type==4 ? .00122f : .00172f,n);
        if (type==5 && fine) hoop(m,c+vec3{-.0046f,.004f,o*.002f},up*.007f,out*.007f,.00122f,16);
      }
      if (type==6) {
        const vec3 end=stud-up*.032f+out*.003f;
        m.cyl(stud,end,.00092f,.00067f,5,false);
        hoop(m,end,up*.012f,vec3{.69f,0,-.72f*o}*.0067f,.001f,n);
        m.st=S(0xa3c9c5,M_PLAIN,.18f);
        m.ball(end-up*.003f,{.0036f,.0062f,.0036f},8,5);
      }
      if (type==7) {
        const vec3 c{head.helix.x,head.helix.y,o*head.helix.z};
        hoop(m,c,vec3{.006f,0,0},vec3{0,-.001f,o*.005f},.00152f,n);
        if (fine) hoop(m,c+vec3{.001f,-.005f,0},vec3{.006f,0,0},vec3{0,-.001f,o*.005f},.0011f,14);
      }
    }
    if (a.nose && fine) {
      m.st=metal;
      const float o=a.nose%2 ? -1.f : 1.f;
      const vec3 p{head.nostril.x,head.nostril.y,o*head.nostril.z};
      if (a.nose<=2) m.ball(p+vec3{.0005f,0,o*.00065f},{.0021f,.0021f,.0021f},9,6);
      else if (a.nose<=4) hoop(m,p+vec3{0,-.0057f,-o*.001f},up*.0057f,vec3{.0026f,0,o*.0049f},.00083f,16);
      else hoop(m,{head.septum.x+.001f,head.septum.y+.0006f,0},-up*.0058f,{0,0,.0062f},.00092f,18,a.nose==6 ? .61f : 0);
    }
    m.X=mat4();
  }
  // The case rides above the joint, so it follows forearm roll without bending with the palm.
  static void wristwear(MB &m, const Skel &s, const Look &L, bool fine) {
    const Sculpt &a=L.sculpt;
    const Finish metal=polish(a);
    for (int h=0;h<2;h++) {
      const int watch=h==a.wrist ? a.watch : 0, band=h==a.wrist ? 0 : a.bracelet;
      if ((!watch && !band) || (s.hid>>h & 1)) continue;
      const vec3 w=s.j[h ? J_HAR : J_HAL], y=norm(s.j[h ? J_ELR : J_ELL]-w);
      const vec3 palm=s.j[h ? J_PMR : J_PML]-w;
      vec3 z=projPlane(-palm,y);
      if (len(z)<.0005f) continue;
      z=norm(z);
      const vec3 x=cross(y,z);
      const float scale=L.scale*.001f;
      m.X=BodyKit::fr(x*scale,y*scale,z*scale,w+y*(33*scale));
      const float thick=(L.fem ? .94f : 1.f)*clampf(.54f+.46f*L.bulk,.93f,1.11f);
      const float width=30.5f*thick, depth=25.5f*thick;
      const int n=fine ? 24 : 10;
      m.st=metal;
      if (band==1) {
        hoop(m,{0,0,0},{width+1,0,0},{0,0,depth+1},2.6f,n);
        if (fine) hoop(m,{0,6,0},{width+2,0,0},{0,0,depth+2},1.45f,n);
      } else if (band==2 && !fine) {
        m.st=S(0x342016,M_PLAIN,.38f);
        hoop(m,{0,0,0},{width+1,0,0},{0,0,depth+1},3.8f,n);
      } else if (band==2) {
        for (int i=0;i<24;i++) {
          const float angle=TAU*i/24;
          m.st=i%6 ? S(0x342016,M_PLAIN,.38f) : metal;
          m.ball({(width+1)*sinf(angle),0,(depth+1)*cosf(angle)},{4,4,4},6,4);
        }
      } else {
        // Roll the edge of the strap back towards the skin.
        const bool links=watch==3;
        const float half=watch==4 ? 11.f : band ? 6.f : 9.5f;
        const Finish strap=links ? metal : S(watch==2 || band ? 0x44291d : 0x191a1e,M_PLAIN,watch==4 ? .87f : .53f);
        Ring rows[4];
        for (int i=0;i<4;i++) {
          const float k=i==0 || i==3 ? -2.6f : 1.f;
          rows[i]={{0,(i<2 ? -1 : 1)*(half-k*.43f),0},{width+k,0,0},{0,0,depth+k},strap.col,strap.mat,strap.rough};
        }
        m.st=strap;
        m.loft(rows,4,n,false);
        if (band && fine) {
          m.st=metal;
          m.roundBox({0,0,depth+1},{9,5.8f,1.6f},1.4f);
        }
        if (fine && links) for (int i=0;i<n;i++) {
          const float angle=TAU*i/n;
          const vec3 u{width*sinf(angle),0,depth*cosf(angle)};
          m.st=S(0x362f27,M_PLAIN,.48f);
          m.cyl(u*1.034f-vec3{0,9,0},u*1.034f+vec3{0,9,0},.48f,.48f,4,false);
        }
      }
      if (!watch) continue;
      const float face=depth+9;
      if (watch==4) {
        m.st=S(0x35383a,M_METAL,.28f,0,.45f);
        m.roundBox({0,0,depth+3},{18,21,6},4);
        m.st=S(0x090f17,M_PLAIN,.13f);
        m.roundBox({0,0,face},{16,19,1},1);
      } else {
        const int k=fine ? 26 : 10;
        m.st=metal;
        m.cyl({0,0,depth-4},{0,0,face-2},20,20,k,false);
        m.cyl({0,0,face-2},{0,0,face},20,18.9f,k);
        m.cyl({19,0,face-5},{22,0,face-5},2.6f,2.6f,8);
        m.st=S(watch==1 ? 0xdedacf : 0x18212a,M_PLAIN,.21f);
        m.cyl({0,0,face},{0,0,face+.32f},17.2f,17.2f,k);
      }
      if (fine) {
        m.st=S(watch==1 ? 0x202329 : 0xebe4d0,M_PLAIN,.43f);
        const auto hand=[&](float t, float r, float end, float size, float lift) {
          const vec3 dir{sinf(t*TAU),cosf(t*TAU),0}, c{0,0,face+lift};
          const vec3 edge{dir.y*size,-dir.x*size,0};
          m.quad(c+dir*r-edge,c+dir*r+edge,c+dir*end+edge,c+dir*end-edge);
        };
        if (watch!=4) for (int i=0;i<60;i++) if (i%5) hand(i/60.f,14.9f,16.2f,.19f,.96f);
        for (int i=0;i<12;i++) hand(i/12.f,i%3 ? 13.f : 11.5f,15.8f,.53f,1.2f);
        hand(gEnv.hour/12.f,-2,10,1,1.46f);
        hand(gEnv.hour,-2,13,.73f,1.72f);
        m.st=S(0xc65736,M_PLAIN,.45f);
        m.ball({0,0,face+2},{1.5f,1.5f,1},7,4);
      }
    }
    m.X=mat4();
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
    float now_[5] = {};
    HandNow hand[2];
    if (q < 2) {
      const float t = gTime + L.seed * 7.31f, c = fmodf(t, 3.1f + (L.seed % 7) * .37f);
      const float squint = gFace.glare * (L.shades() ? .25f : 1.f) + gFace.cold * .37f;
      const float lid = sat(.080f + .080f * sat(-gFace.up) + .18f * squint - .12f * gFace.fear);
      now_[0] = lerp(lid, 1.f, smooth(.0f, .06f, c) * smooth(.20f, .09f, c));
      if (gFace.talk > 0) {
        const float a = .5f + .5f * sinf(t * 21.f + .74f * sinf(t * 6.f)), b = .65f + .35f * sinf(t * 9.7f + 1.3f);
        now_[1] = gFace.talk * .49f * a * b;
        now_[3] = gFace.talk * .21f * (1 - a) * b;
        now_[4] = .29f * gFace.talk * sinf(t * 1.9f);
      }
      now_[1] += .16f * gFace.fear + .19f * gFace.joy;
      // A passing smile softens the lower lid and goes away at a fright.
      const float warm = smooth(.26f,.82f, float((uint32_t(L.seed)*2654435761u) >> 24)/255.f);
      const float smile = L.hero ? 0 : (.113f + warm*(.18f + .131f*sinf(t*.48f))) * (1-gFace.cold*.60f);
      now_[0] = lerp(now_[0],1.f,smile*.13f*(1-gFace.fear));
      now_[2] = lerp(smile, .56f, gFace.joy)*(1-gFace.fear) - gFace.fear*(f.mix[BodyKit::S_SMILES]+.08f);
      now_[4] += .31f*smile;
      now_[3] += gFace.cold * (.13f + .04f * sinf(t * 33.f));
      now_[4] += .52f * gFace.fear - .32f * squint + .20f * gFace.joy;
      for (int h = 0; h < 2; h++) {
        const float pl = len(s.j[h ? J_PMR : J_PML] - s.j[h ? J_HAR : J_HAL]);
        const float g = pl < .135f ? sat((pl - .075f) / .04f) : 0;
        if (gFace.hands[h].amount > 0) hand[h] = gFace.hands[h];
        else if (!h && L.hold) hand[h] = {L.hold == 1 ? HP_MOBILE : HP_CUP, 1};
        else if (h && (L.bag == 2 || L.bag == 3)) hand[h] = {HP_HANDLE, 1};
        else if (g > 0) hand[h] = {HP_FIST, g};
        else hand[h] = {HP_SPREAD, .28f + .11f * sinf(t * 2.3f + h * PI) + .12f * sat(gFace.talk)};
      }
    }
    f.draw(m, s, q, q < 2 ? now_ : nullptr, hand, s.hid);
    if (L.hatT == 11) {  // a fire fighter's helmet is a hard thing of its own, see hatMesh
      Finish pal[C_N];
      pal[C_HAT] = S(L.hat, M_PLAIN, .35f), pal[C_HAT2] = S(0x17181a, M_PLAIN, .4f), pal[C_TRIM] = pal[C_HAT];
      stamp(m, hatMesh(11, q == 0 ? 2 : q < 3 ? 1 : 0), headFrame(s, f.grown), pal);
    }
    if (L.glasses && q < 3 && !(L.shades() && indoorsAt(s.j[J_HEAD]))) glasses(m, headFrame(s, f.grown), L, f.l[q], .003f * f.mix[BodyKit::S_EYEGAP] - (L.fem ? .0015f : 0), q == 0);
    if (q<2 && (L.sculpt.earrings || L.sculpt.nose)) piercings(m,headFrame(s,f.grown),L,f.l[q],q==0);
    if (q<2 && (L.sculpt.watch || L.sculpt.bracelet) && L.bareWrists()) wristwear(m,s,L,q==0);
    if (L.phones && q < 3) phones(m, headFrame(s, f.grown), L);
    if ((L.hold || L.bag == 2 || L.bag == 3) && q < 3) carried(m, s, L, q == 0);
  }
};
static Figures figures;
