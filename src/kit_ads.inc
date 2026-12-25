  // ---- billboards along the roads (cities/<name>.boards.json). The prototype looks along +x; pictures, and whatever only one with two faces has, hang on the tag ----
  static constexpr float BW = 6.1f, BH = 3.05f, BY = 2.7f, MW = 7.3f, MH = 3.65f, MY = 5.6f;  // poster and foot of it: on a frame, on a mast
  static bool isBoard(int kind) { return kind >= PR_BB_FRAME && kind <= PR_BB_DIGITAL; }
  void boardWalk(MB &m, float s, float y, float w, bool lamps) {  // to paste from: a grating before the picture with a rail, lamps on arms beyond it
    m.st = S(0x3c4244, M_METAL, .6f, 0, .5f);
    m.bbox({s > 0 ? .22f : -.92f, y - .34f, -w * .5f}, {s > 0 ? .92f : -.22f, y - .29f, w * .5f});
    for (float z = -w * .5f + .1f; z <= w * .5f; z += (w - .2f) / 4) m.bbox({s > 0 ? .0f : -.92f, y - .42f, z - .03f}, {s > 0 ? .92f : -.0f, y - .34f, z + .03f});
    if (!lamps) return;
    for (int i = 0; i < 3; i++) {
      const float z = (i - 1) * w * .33f;
      m.st = S(0x3c4244, M_METAL, .6f, 0, .5f);
      m.cyl({.9f * s, y - .32f, z}, {1.55f * s, y - .22f, z}, .025f, .025f, 5, false);
      m.box({1.6f * s, y - .2f, z}, {.10f, .07f, .24f});
      m.st = S(0xfff0d8, M_GLOW, .5f, .35f);
      m.bbox({1.56f * s - .05f, y - .135f, z - .2f}, {1.56f * s + .05f, y - .125f, z + .2f});
    }
  }
  void boardProp(int kind) {
    MB m = mb();
    const bool low = kind == PR_BB_FRAME, dig = kind == PR_BB_DIGITAL;
    const float w = low ? BW : MW, h = low ? BH : MH, y = low ? BY : MY, d = dig ? .30f : .13f;
    if (low) {
      m.st = S(0x4a3d30, M_WOOD, .9f);
      for (float z : {-2.5f, -.85f, .85f, 2.5f}) {
        m.bbox({-.11f, -.8f, z - .11f}, {.11f, y + h * .96f, z + .11f});
        solid(SOL_BOX, {0, 0, z}, {.12f, 0, .12f}, 0, -.5f, y, y, SF_WOOD, true);
      }
      for (float s : {-1.f, 1.f}) m.cyl({0, .5f, s * .85f}, {0, y - .3f, s * 2.5f}, .05f, .05f, 5, false);
    } else {
      m.st = S(dig ? 0x2c3033 : 0x6a7276, M_METAL, .5f, 0, .5f);
      m.cyl({0, -.8f, 0}, {0, y - .05f, 0}, .42f, .38f, 20, false);
      m.cyl({0, -.3f, 0}, {0, .06f, 0}, .72f, .72f, 16);
      m.bbox({-.16f, y - .30f, -w * .46f}, {.16f, y - .02f, w * .46f});
      solid(SOL_CYL, {0, 0, 0}, {.42f, 0, .42f}, 0, -.5f, y, y, SF_METAL, true);
    }
    m.st = S(dig ? 0x121416 : 0x2f3538, M_METAL, .6f, 0, .3f);  // the box behind the pictures, a rim round them
    m.bbox({-d, y - .1f, -w * .5f - .1f}, {d, y + h + .1f, w * .5f + .1f});
    solid(SOL_BOX, {0, 0, 0}, {d, 0, w * .5f + .1f}, 0, y - .1f, y + h + .1f, y + h + .1f, SF_METAL, true);
    boardWalk(m, 1, y, w, !dig);
    if (!low) boardWalk(m, -1, y, w, false);
  }
  void boardFaces(int kind, uint32_t tag) {
    const bool low = kind == PR_BB_FRAME, dig = kind == PR_BB_DIGITAL;
    const float w = low ? BW : MW, h = low ? BH : MH, y = low ? BY : MY, d = (dig ? .30f : .13f) + .02f;
    for (int k = 0; k < 2; k++) {
      const float s = k ? -1.f : 1.f;
      if (k && !(tag >> 20 & 1)) {  // bare back: ribs
        MB m = mb();
        m.st = S(0x575d60, M_METAL, .6f, 0, .4f);
        for (float z = -w * .5f + .3f; z < w * .5f; z += .9f) m.bbox({-d - .08f, y, z - .04f}, {-d, y + h, z + .04f});
        for (float a : {.2f, .8f}) m.bbox({-d - .1f, y + h * a, -w * .5f}, {-d, y + h * a + .08f, w * .5f});
        continue;
      }
      MB m = mb();
      if (k && low) boardWalk(m, -1, y, w, true);
      const Ads::Ad *a = ads.of(tag, k);
      if (a) sign({d * s, y, w * .5f * s}, {0, 0, -w * s}, {0, h, 0}, a->uv, dig ? .22f : .17f, {1, 1, 1}, true);
      else m.st = S(dig ? 0x050607 : 0xb9b6ac, M_PLAIN, .8f), m.quad({d * s, y, w * .5f * s}, {d * s, y, -w * .5f * s}, {d * s, y + h, -w * .5f * s}, {d * s, y + h, w * .5f * s});  // screen off, or bare paper
    }
  }
  void adBoards(const TownTile &t) {
    const auto i = ads.boardIn.find({gTown.ix(t.x0 + 1), gTown.iz(t.z0 + 1)});
    if (i != ads.boardIn.end())
      for (int k : i->second) {
        const Ads::Board &b = ads.board[k];
        const vec3 n = yawDir(b.yaw), u{-n.z, 0, n.x};
        // The same thing out of another list, and trees that would grow through the picture or right before it.
        props.erase(std::remove_if(props.begin(), props.end(), [&](const Prop &q) {
          const vec3 d = flat(q.p - b.p);
          const bool tree = (q.kind >= PR_TREE_A && q.kind <= PR_TREE_C) || (q.kind >= PR_YARD && q.kind <= PR_TALL_END) || (q.kind >= PR_SPRUCE && q.kind <= PR_CEDAR);
          return ((q.kind == PR_BOARD || q.kind == PR_BOARD_S) && len(d) < 9) || (tree && fabsf(dot(d, u)) < 6 && dot(d, n) < 14 && dot(d, n) > (b.faces == 2 ? -14 : -4));
        }), props.end());
        prop(PR_BB_FRAME + b.kind, b.p, b.yaw, (uint32_t)k + 1);
      }
  }
