// ============================================================================
//  PLAYGROUND SWINGS
//     The frames stand in the tiles (kit_play.inc); the seats hang here, where
//     they can move: a little in the wind, each in its own time. Nobody is on
//     them: this town has no children in harm's way.
// ============================================================================
struct Swings {
  struct Set {
    vec3 p;
    float yaw;
    int bays, bucket;
    unsigned id;
    int piece;  // of wreck.h
  };
  std::vector<Set> all;
  bool read = false;
  void find() {
    read = true;
    for (auto &q : gTown.thing) {
      const TownLook &k = gTown.looks[q.look];
      if (!k.is("type", "playground")) continue;
      const auto s = k.nums("set");
      for (size_t i = 0; i + 8 < s.size(); i += 9)
        if ((int)s[i] == Kit::PK_SWING) all.push_back({{s[i + 1], gTown.lift(q.p.x, q.p.y) + CURB, s[i + 2]}, s[i + 3] * PI / 180, (int)s[i + 4], (int)s[i + 5], (unsigned)all.size(), Wrecks::pieceOf(q, (int)(i / 9))});
    }
  }
  void draw(MB &b, const Snap &s, const View &v) {
    if (!gTown.on) return;
    if (!read) find();
    for (auto &q : all) {
      const float d = fabsf(q.p.x - v.eye.x) + fabsf(q.p.z - v.eye.z);
      if (d > 170 || (q.piece >= 0 && gWrecks.of(q.piece).down)) continue;
      b.X = mAt(q.p, q.yaw);
      for (int i = 0; i < q.bays * 2; i++) {
        const float ph = q.id * 2.4f + i * 1.7f, gust = .55f + .45f * sinf(s.t * .17f + q.id), w = (q.bucket >> (i / 2) & 1) ? 2.38f : 2.29f;  // a pendulum of its length
        Kit::swingHang(b, Kit::swingSeat(q.bays, i), .055f * gust * sinf(s.t * w + ph) + .015f * sinf(s.t * .31f + ph), q.bucket >> (i / 2) & 1, d < 45);
      }
    }
    b.X = mat4();
  }
};
static Swings swings;
