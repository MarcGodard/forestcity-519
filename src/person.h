// ============================================================================
//  17c. THE PLAYER'S OWN CHARACTER
//     Twenty-five small numbers: they go into the save and to other players as they
//     are. What he is (body, face, hair) only he changes; what he wears is
//     whatever was put on last, by himself, by a shop or by his karma.
//     The server checks against the same table: PERSON in src/player.js of
//     forestcity-519-server. New numbers go at the end of both.
// ============================================================================

struct Person {
  enum { FORM, OWN, FEM, TALL, BUILD, AGE, SKIN, HAIR, HAIRC, BEARD, GLASSES, TOP, TOPC, TOP2, LEGS, LEGSC, SHOE, SHOEC, HAT, HATC, FACE, EYES, MAKEUP, FRECKLES, SEED, N };
  // FORM 0: never made one, all is as in a game without this. OWN: wears his own clothes whatever his karma. SEED: what else sets two alike apart, rolled by surprise()
  int v[N] = {0, 0, 0, 4, 2, 0, 3, 0, 1, 3, 0, 1, 7, 12, 1, 5, 0, 1, 1, 9, 0, 0, 0, 0, 7};
  static int most(int i) {
    static const int m[N] = {1, 1, 1, 8, 6, 4, 9, 14, 13, 3, 5, 8, 17, 17, 4, 17, 2, 17, 5, 17, 7, 3, 3, 1, 99};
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
    static const unsigned c[] = {0x14100e, 0x2c1c12, 0x5a3a20, 0x8a5f2c, 0xa8783c, 0xc8a468, 0x8a2c1c, 0x77736c, 0xd8d4cc, 0x3a6ad8, 0xd84a9a, 0x3fae3a, 0x5b3a8a, 0x1f7a80};
    return c;
  }
  static const unsigned *cloths() {
    static const unsigned c[] = {0x17181c, 0x26262b, 0x5a5e66, 0x9a9c9e, 0xd8d4ca, 0x33456a, 0x1f2a40, 0x155663, 0x2c4a78, 0xb02a1c, 0x7c1a24, 0xb05a78, 0x7c786e, 0x8a6f4c, 0x4a2e1c, 0x3d5a3f, 0xc09a34, 0x5a4a8a};
    return c;
  }
  // The colour table of a number, or none.
  static const unsigned *paints(int i) { return i == SKIN ? skins() : i == HAIRC ? hairs() : i == TOPC || i == TOP2 || i == LEGSC || i == SHOEC || i == HATC ? cloths() : nullptr; }
  float scale() const { return (v[FEM] ? .94f : 1.f) + .02f * (v[TALL] - 4); }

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
    l.hairT = l.hatT && v[HAIR] == 10 ? 3 : v[HAIR];
    l.hair = lerp(rgb(hairs()[v[HAIRC]]), rgb(0xa8a49c), .85f * smooth(.35f, 1, l.age));
    l.beard = l.fem ? 0 : v[BEARD];
    l.glasses = v[GLASSES];
    l.face = v[FACE], l.eyes = v[EYES], l.makeup = l.fem ? v[MAKEUP] : 0, l.freckles = v[FRECKLES], l.seed = v[SEED];
  }
  // His own clothes.
  Look own() const {
    static const int kind[] = {0, 0, 1, 2, 2, 3, 4, 5, 6}, hat[] = {0, 1, 2, 2, 3, 4};
    static const float wide[] = {1.15f, 1.55f, 1.05f, 1.3f, 1.1f};
    const auto c = [&](int i) { return rgb(cloths()[v[i]]); };
    Look l = skaterLook();
    const int t = v[TOP], g = v[LEGS];
    l.topT = kind[t], l.longS = t == 1, l.open = t == 3, l.stripes = t == 8;
    l.top = c(TOPC);
    if (t == 1 || t == 3) l.top2 = c(TOP2);
    if (t == 6 || t == 8) l.trim = c(TOP2);
    l.pants = c(LEGSC), l.baggy = wide[g], l.skirt = g == 4;
    if (g == 3) l.wear |= WR_SHORTS;
    l.shoeT = v[SHOE], l.shoe = c(SHOEC);
    if (l.shoeT) l.sole = rgb(0x17171a);
    l.hatT = hat[v[HAT]], l.capBack = v[HAT] == 3, l.hat = c(HATC);
    if (l.skirt) l.trim = t == 6 || t == 8 ? l.trim : l.skin;
    return l;
  }
  // The hair he has now, wherever it is from.
  void hairOf(const Look &l) {
    v[HAIR] = l.hairT, v[BEARD] = l.beard;
    float best = 1e9f;
    for (int i = 0; i <= most(HAIRC); i++)
      if (const float d = len(rgb(hairs()[i]) - l.hair); d < best) best = d, v[HAIRC] = i;
  }
  void surprise(Rng &r) {
    static const int plain[] = {0, 1, 2, 3, 5, 6, 7, 12, 13, 14, 15}, cut[2][12] = {{0, 0, 2, 3, 6, 7, 8, 4, 11, 11, 12, 13}, {1, 1, 4, 5, 5, 9, 2, 12, 14, 14, 13, 4}};
    const auto cloth = [&] { return r.chance(.88f) ? plain[r.i(11)] : r.i(18); };
    v[FORM] = v[OWN] = 1;
    v[FEM] = r.i(2);
    v[TALL] = r.i(5) + r.i(5), v[BUILD] = std::min(6, r.i(4) + r.i(4)), v[AGE] = std::min(r.i(5), r.i(5));
    v[SKIN] = r.i(10);
    v[HAIR] = r.chance(.05f) ? 10 : cut[v[FEM]][r.i(12)];
    v[HAIRC] = v[SKIN] > 5 ? r.i(2) : r.chance(.9f) ? r.i(7) : 9 + r.i(5);
    v[BEARD] = v[FEM] || r.chance(.4f) ? 0 : 1 + r.i(3);
    v[GLASSES] = r.chance(.3f) ? 1 + r.i(5) : 0;
    v[FACE] = r.i(8), v[EYES] = v[SKIN] > 4 ? 0 : r.i(4), v[MAKEUP] = v[FEM] ? r.i(4) : 0, v[FRECKLES] = v[SKIN] < 3 && r.chance(.3f), v[SEED] = r.i(100);
    v[TOP] = r.i(9), v[TOPC] = cloth(), v[TOP2] = v[TOP] == 6 ? r.i(18) : v[TOP] == 8 || r.chance(.5f) ? 4 : v[TOPC] < 4 || r.chance(.5f) ? 3 : 1;
    v[LEGS] = v[FEM] && r.chance(.3f) ? 4 : v[TOP] == 5 || v[TOP] == 6 ? 0 : r.i(4);
    v[LEGSC] = v[TOP] == 6 ? v[TOPC] : plain[r.i(11)];
    v[SHOE] = v[TOP] == 6 ? 1 : r.i(3), v[SHOEC] = r.i(5);
    v[HAT] = r.chance(.6f) ? 0 : 1 + r.i(5), v[HATC] = r.chance(.5f) ? plain[r.i(11)] : v[TOPC];
  }

  std::string text() const {
    std::string s = "[";
    for (int i = 0; i < N; i++) s += (i ? "," : "") + std::to_string(v[i]);
    return s + "]";
  }
  // From another player: all of it in order, or nobody. More than these is from a newer game.
  static Person read(const Js &l) {
    Person p;
    if (l.kind != Js::LIST || l.kids.size() < N) return p;
    for (int i = 0; i < N; i++) {
      const Js &q = l.kids[i].second;
      if (q.kind != Js::NUM || !(q.n >= 0 && q.n <= most(i)) || q.n != floor(q.n)) return Person();
      p.v[i] = (int)q.n;
    }
    return p;
  }
};
