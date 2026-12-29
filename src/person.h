// ============================================================================
//  17c. THE PLAYER'S OWN CHARACTER
//     A row of small numbers: they go into the save and to other players as they
//     are. What he is (body, face, hair) only he changes; what he wears is
//     whatever was put on last, by himself, by a shop or by his karma.
//     The server checks against the same table: PERSON in src/player.js of
//     forestcity-519-server. New numbers go at the end of both.
// ============================================================================

struct Person {
  enum { FORM, OWN, FEM, TALL, BUILD, AGE, SKIN, HAIR, HAIRC, BEARD, GLASSES, TOP, TOPC, TOP2, LEGS, LEGSC, SHOE, SHOEC, HAT, HATC, FACE, EYES, MAKEUP, FRECKLES, SEED,
         MODEL, SCULPT, CUT = SCULPT + Sculpt::N, PRINT, TROUSER, BAG, BAGC, SCARF,
         STYLE, TINT, GREY, WRAP, BROWS, WHISKERS, FRAMES,
         EARRINGS, EARSIDE, PIERCING, METAL, WATCH, BRACELET, WRIST, LEFTINK, RIGHTINK, FOOTWEAR, N };
  static bool slider(int i) { return i >= SCULPT && i < SCULPT + Sculpt::N; }
  // FORM 0: never made one, all is as in a game without this. OWN: wears his own clothes whatever his karma. SEED: what else sets two alike apart, rolled by surprise()
  int v[N] = {0, 0, 0, 4, 2, 0, 3, 0, 1, 3, 0, 1, 7, 12, 1, 5, 0, 1, 1, 9, 0, 0, 0, 0, 7};
  static int most(int i) {
    if (slider(i)) return 8;
    if (i >= CUT) {
      static const int extra[N-CUT] = {6, 4, 4, 2, 17, 1, 9, 8, 5, 2, 3, 6, 6, 7, 2, 6, 3, 4, 3, 1, 4, 4, 3};
      return extra[i-CUT];
    }
    static const int m[SCULPT] = {1, 1, 1, 8, 6, 4, 9, 14, 13, 3, 5, 8, 17, 17, 4, 17, 2, 17, 5, 17, 7, 3, 3, 1, 99, HEADS - FACES};
    return m[i];
  }
  bool made() const { return v[FORM]; }
  void mend() {
    for (int i = 0; i < N; i++) v[i] = std::max(0, std::min(most(i), v[i]));
  }

  static const unsigned *skins() {
    static const unsigned c[] = {0xd9b29e, 0xcda08a, 0xc4987c, 0xb67f5a, 0xa2714f, 0x8a5c3d, 0x744a2f, 0x6a4128, 0x503020, 0x432a1c};
    return c;
  }
  static const unsigned *hairs() {
    static const unsigned c[] = {0x14100e, 0x2c1c12, 0x5a3a20, 0x8a5f2c, 0xa8783c, 0xc8a468, 0x8a2c1c, 0x77736c, 0xd8d4cc, 0x3a6ad8, 0xd84a9a, 0x3fae3a, 0x5b3a8a, 0x1f7a80,
                                 0x211a18, 0x392725, 0x614630, 0x624038, 0x866e58, 0xa58c69, 0x9c6541, 0xbcb2a0};
    return c;
  }
  static const unsigned *cloths() {
    static const unsigned c[] = {0x17181c, 0x26262b, 0x5a5e66, 0x9a9c9e, 0xd8d4ca, 0x33456a, 0x1f2a40, 0x155663, 0x2c4a78, 0xb02a1c, 0x7c1a24, 0xb05a78, 0x7c786e, 0x8a6f4c, 0x4a2e1c, 0x3d5a3f, 0xc09a34, 0x5a4a8a};
    return c;
  }
  // The colour table of a number, or none.
  static const unsigned *paints(int i) { return i == SKIN ? skins() : i == HAIRC ? hairs() : i == TOPC || i == TOP2 || i == LEGSC || i == SHOEC || i == HATC || i == BAGC ? cloths() : nullptr; }
  float scale() const { return (v[FEM] ? .94f : 1.f) + .02f * (v[TALL] - 4); }

  // Keep a nearby cut and colour in the numbers the first games see.
  // Four early cuts were retired. Their rows keep the original fallback.
  static int cutNumber(int k) { return k < 15 ? k : k+4; }
  int style() const { return v[STYLE] > 4 ? v[STYLE]+14 : v[HAIR]; }
  int shoes() const { return v[FOOTWEAR] ? v[FOOTWEAR]+2 : v[SHOE]; }
  void shoes(int k) {
    v[FOOTWEAR] = k < 3 ? 0 : k-2;
    v[SHOE] = k < 3 ? k : k == 5 ? 2 : 0;
  }
  int frames() const { return v[FRAMES] ? v[FRAMES]+5 : v[GLASSES]; }
  void frames(int k) {
    static const int old[] = {1, 3, 2, 5, 5, 4};
    v[FRAMES] = k < 6 ? 0 : k - 5;
    v[GLASSES] = k < 6 ? k : old[k-6];
  }
  int tint() const { return v[TINT] ? v[TINT]+13 : v[HAIRC]; }
  int beard() const { return v[WHISKERS] ? v[WHISKERS]+3 : v[BEARD]; }
  void beard(int k) {
    v[WHISKERS] = k < 4 ? 0 : k - 3;
    v[BEARD] = shortBeard(k);
  }
  int hat() const { return v[WRAP] ? v[WRAP]+5 : v[HAT]; }
  void style(int k) {
    static const int old[] = {5, 5, 4, 0, 13, 9, 2, 8, 11};
    v[STYLE] = k < 15 ? 0 : k - 14;
    v[HAIR] = k < 15 ? k : old[k-15];
  }
  void tint(int k) {
    static const int old[] = {0, 1, 2, 2, 3, 5, 3, 8};
    v[TINT] = k < 14 ? 0 : k - 13;
    v[HAIRC] = k < 14 ? k : old[k-14];
  }
  void hat(int k) {
    v[WRAP] = k < 6 ? 0 : k - 5;
    v[HAT] = k < 6 ? k : 1;
  }
  int choice(int id) const {
    if (id == SHOE) return shoes();
    if (id == HAIR) return style() < 15 ? style() : style()-4;
    if (id == GLASSES) return frames();
    return id == FACE ? model() : id == TOP ? top() : id == LEGS ? legs() : id == HAIRC ? tint() : id == HAT ? hat() : id == BEARD ? beard() : v[id];
  }
  static int count(int id) {
    if (id == SHOE) return most(SHOE) + 1 + most(FOOTWEAR);
    if (id == HAIR) return most(HAIR) + 1 + most(STYLE) - 4;
    if (id == GLASSES) return most(GLASSES) + 1 + most(FRAMES);
    return id == FACE ? HEADS : most(id) + 1 + (id == TOP ? most(CUT) : id == LEGS ? most(TROUSER) : id == HAIRC ? most(TINT) : id == HAT ? most(WRAP) : id == BEARD ? most(WHISKERS) : 0);
  }

  // What he is, over whatever he wears.
  void body(Look &l) const {
    static const float bulk[] = {.90f, .95f, 1, 1.05f, 1.10f, 1.15f, 1.21f}, belly[] = {0, 0, 0, .1f, .3f, .65f, 1};
    l.fem = v[FEM];
    l.scale = scale();
    l.bulk = bulk[v[BUILD]] * (l.fem ? .97f : 1.f);
    l.belly = belly[v[BUILD]] * (l.fem ? .5f : 1.f);
    l.age = v[AGE] * .25f;
    const bool bare = l.skirt && l.trim.x == l.skin.x;  // no tights, as in drawPerson
    l.skin = rgb(skins()[v[SKIN]]);
    if (bare) l.trim = l.skin;
    l.hairT = l.hatT && style() == 10 ? 3 : style();
    const float grey = v[GREY] ? (v[GREY] - 1) * .25f : .85f * smooth(.35f, 1, l.age);
    l.hair = lerp(rgb(hairs()[tint()]), rgb(0xa8a49c), grey);
    l.sculpt.leftInk = v[LEFTINK], l.sculpt.rightInk = v[RIGHTINK];
    l.sculpt.brows = (uint8_t)v[BROWS];
    l.sculpt.earrings = v[EARRINGS], l.sculpt.earSide = v[EARSIDE], l.sculpt.nose = v[PIERCING];
    l.sculpt.metal = v[METAL], l.sculpt.watch = v[WATCH], l.sculpt.bracelet = v[BRACELET], l.sculpt.wrist = v[WRIST];
    l.beard = l.fem ? 0 : beard();
    l.glasses = frames() < 6 ? frames() : frames()+1;  // 6 belongs to the pink glasses in gear
    for (int i = 0; i < Sculpt::N; ++i) l.sculpt.v[i] = (uint8_t)v[SCULPT+i];
    l.face = model(), l.eyes = v[EYES], l.makeup = l.fem ? v[MAKEUP] : 0, l.freckles = v[FRECKLES], l.seed = v[SEED];
  }
  int model() const { return v[MODEL] ? FACES + v[MODEL] - 1 : v[FACE]; }
  void model(int id) {
    // Leave a similar face for games with the first eight heads.
    v[FACE] = id < FACES ? id : id >= HEADS-8 ? 6 + id%2 : id%6;
    v[MODEL] = id < FACES ? 0 : id - FACES + 1;
  }
  int top() const { return v[CUT] ? 8 + v[CUT] : v[TOP]; }
  bool canScarf() const { return hat() != 6 && top() != 2 && top() != 3 && top() != 12 && top() != 13; }
  int legs() const { return v[TROUSER] ? 4 + v[TROUSER] : v[LEGS]; }
  void top(int t) {
    static const int fallback[] = {1, 1, 1, 3, 3, 7};
    v[CUT] = t < 9 ? 0 : t - 8;
    v[TOP] = t < 9 ? t : fallback[t - 9];
  }
  void legs(int g) {
    v[TROUSER] = g < 5 ? 0 : g - 4;
    v[LEGS] = g < 5 ? g : g >= 7 ? 1 : 0;
  }
  // His own clothes.
  Look own() const {
    static const int kind[] = {0, 0, 1, 2, 2, 3, 4, 5, 6, 0, 0, 0, 2, 2, 2}, hats[] = {0, 1, 2, 2, 3, 4, 9, 10};
    static const float wide[] = {1.15f, 1.55f, 1.05f, 1.3f, 1.1f, 1.14f, 1.08f, 1.30f, 1.35f};
    const auto c = [&](int i) { return rgb(cloths()[v[i]]); };
    Look l = skaterLook();
    const int t = top(), g = legs();
    l.topT = kind[t], l.longS = t == 1 || (t >= 9 && t <= 11), l.open = t == 3 || t == 12 || t == 13, l.stripes = t == 8;
    l.top = c(TOPC);
    l.shirt = t == 9 || t == 10;
    static const int woven[] = {0, 1, 2, 3, 5}, jersey[] = {0, 4, 11, 7, 12};
    if (t <= 1 || t == 11) l.pat = t == 11 && !v[PRINT] ? 8 : jersey[v[PRINT]];
    if (l.shirt) l.pat = woven[v[PRINT]];
    if (t >= 12) l.pat = t == 14 ? 4 : t - 11;
    if (t == 10) l.wear |= WR_TIE;
    if (v[SCARF] && canScarf()) l.wear |= WR_SCARF;
    if (t == 1 || l.open || (l.wear & WR_SCARF)) l.top2 = c(TOP2);
    l.bag = v[BAG] == 2 ? 4 : v[BAG];
    if (l.bag) l.bagC = c(BAGC);
    if (g >= 5) l.legT = g - 4;
    l.pants = c(LEGSC), l.baggy = wide[g], l.skirt = g == 4;
    if (g == 3) l.wear |= WR_SHORTS;
    l.sculpt.footwear = v[FOOTWEAR];
    l.shoeT = v[SHOE], l.shoe = c(SHOEC);
    if (l.shoeT) l.sole = rgb(0x17171a);
    l.hatT = hats[hat()], l.capBack = hat() == 3, l.hat = c(HATC);
    if (t == 6 || t == 8 || t == 10) l.trim = c(TOP2);  // legColour keeps tie dye off the legs
    else if (l.skirt) l.trim = l.skin;
    return l;
  }
  // The hair he has now, wherever it is from.
  void hairOf(const Look &l, bool dyed) {
    style(l.hairT), beard(l.beard), v[GREY] = dyed ? 1 : 0;
    float best = 1e9f;
    for (int i = 0; i < count(HAIRC); i++)
      if (const float d = len(rgb(hairs()[i]) - l.hair); d < best) best = d, tint(i);
  }
  void surprise(Rng &r) {
    static const int plain[] = {0, 1, 2, 3, 5, 6, 7, 12, 13, 14, 15}, cut[2][12] = {{0, 0, 2, 3, 6, 7, 8, 4, 11, 11, 12, 13}, {1, 1, 4, 5, 5, 9, 2, 12, 14, 14, 13, 4}};
    const auto cloth = [&] { return r.chance(.88f) ? plain[r.i(11)] : r.i(18); };
    v[FORM] = v[OWN] = 1;
    v[FEM] = r.i(2);
    v[TALL] = r.i(5) + r.i(5), v[BUILD] = std::min(6, r.i(4) + r.i(4)), v[AGE] = std::min(r.i(5), r.i(5));
    v[SKIN] = r.i(10);
    const int extra[2][8] = {{0, 11, 7, 19, 3, 19, 12, 13}, {1, 5, 4, 7, 20, 21, 9, 14}};
    style(r.chance(.37f) ? extra[v[FEM]][r.i(8)] : cut[v[FEM]][r.i(12)]);
    const int hair[] = {0, 1, 1, 2, 14, 15, 16, 17, 18, 19, 20, 21};
    tint(v[SKIN] > 5 ? hair[r.i(6)] : r.chance(.94f) ? hair[r.i(12)] : 9 + r.i(5));
    v[GREY] = 0, v[BROWS] = r.i(4);
    static const int trim[] = {1,2,2,3,3,3,4,5,7,7};
    beard(v[FEM] || r.chance(.4f) ? 0 : trim[r.i(10)]);
    static const int specs[] = {1, 2, 2, 3, 4, 5, 6, 7, 8, 8, 9, 10, 11};
    frames(r.chance(.3f) ? specs[r.i(13)] : 0);
    v[EYES] = v[SKIN] > 4 ? 0 : r.i(4), v[MAKEUP] = v[FEM] ? r.i(4) : 0, v[FRECKLES] = v[SKIN] < 3 && r.chance(.3f), v[SEED] = r.i(100);
    // Pick clothes as outfits. Keep the shoes and accessories in the same family.
    static const int looks[][5] = {
      {9,10,1,5,2}, {2,2,0,5,0}, {0,4,0,8,0}, {11,15,4,6,2},
      {9,4,3,6,1}, {6,6,10,6,1}, {10,3,6,2,1}, {5,1,12,2,2},
      {13,14,4,5,2}, {12,5,4,1,0}, {0,1,3,13,0}, {3,15,3,5,2},
      {1,12,1,6,0}, {14,6,12,1,2}, {8,6,4,6,0}, {7,10,2,1,2}
    };
    const int *a = looks[r.i(16)];
    top(a[0]);
    v[TOPC] = a[1], v[TOP2] = a[2], v[LEGSC] = a[3];
    shoes(!a[4] && r.chance(.42f) ? 3+r.i(2) : a[4]==2 && r.chance(.32f) ? 5 : a[4]);
    v[PRINT] = top() == 9 ? 1 + r.i(4) : r.chance(.44f) ? 1 + r.i(4) : 0;
    const bool formal = top() == 6 || top() == 10, winter = top() == 5 || top() == 7 || top() == 14;
    legs(top() == 8 ? 7 : v[FEM] && r.chance(.19f) ? 4 : formal ? 6 : top() == 0 && r.chance(.2f) ? 3 : r.chance(.55f) ? 5 : r.chance(.24f) ? 8 : r.i(3));
    v[SHOEC] = a[4] == 0 ? (r.chance(.6f) ? 4 : 1) : r.chance(.4f) ? 14 : 0;
    hat(winter && r.chance(.46f) ? 1 : !formal && r.chance(.10f) ? 2 : 0);
    v[HATC] = cloth(), v[SCARF] = winter && r.chance(.48f);
    v[BAG] = r.chance(.31f) ? (formal || r.chance(.36f) ? 2 : 1) : 0;
    v[BAGC] = v[BAG] == 2 ? 14 : r.chance(.5f) ? 6 : 1;
    v[METAL] = r.chance(.86f) ? r.i(2) : 2 + r.i(2);
    v[EARRINGS] = r.chance(v[FEM] ? .57f : .12f) ? 1 + r.i(v[FEM] ? 7 : 3) : 0;
    v[EARSIDE] = v[FEM] || r.chance(.52f) ? 0 : 1 + r.i(2);
    v[PIERCING] = !formal && r.chance(.083f) ? 1 + r.i(6) : 0;
    v[WATCH] = r.chance(formal ? .74f : .35f) ? 1 + r.i(formal ? 3 : 4) : 0;
    v[WRIST] = r.chance(.12f);
    v[BRACELET] = !formal && r.chance(.18f) ? 1 + r.i(3) : 0;
    v[LEFTINK] = r.chance(.09f) ? 1+r.i(4) : 0;
    v[RIGHTINK] = !v[LEFTINK] && r.chance(.095f) ? 1+r.i(4) : 0;
    model(r.i(HEADS));
    for (int i = 0; i < Sculpt::N; ++i) v[SCULPT+i] = Sculpt::code(r.i(3) - r.i(3));
  }

  std::string text() const {
    std::string s = "[";
    for (int i = 0; i < N; i++) s += (i ? "," : "") + std::to_string(v[i]);
    return s + "]";
  }
  // From another player: all of it in order, or nobody. More than these is from a newer game.
  static Person read(const Js &l) {
    Person p;
    if (l.kind != Js::LIST || l.kids.size() < MODEL) return p;
    for (int i = 0; i < N && i < (int)l.kids.size(); i++) {
      const Js &q = l.kids[i].second;
      if (q.kind != Js::NUM || q.literal || !(q.n >= 0 && q.n <= most(i)) || q.n != floor(q.n)) return Person();
      p.v[i] = (int)q.n;
    }
    return p;
  }
};
