// ============================================================================
//  11g. PLACES LONDONERS REMEMBER
//     Whoever comes on foot to one of the places of kit_remember.inc reads its
//     line, once each time he comes. What people nearby say goes through
//     Crowd::speak in street_life.h, the party in the pit through posts() there.
// ============================================================================
struct Remember {
  std::vector<char> in;
  void step() {
    if (!gTown.on || gTown.file != "london-on" || hero.mode != PM_FOOT || hero.hp <= 0) return;
    const auto &all = Kit::pasts();
    in.resize(all.size(), 0);
    for (size_t i = 0; i < all.size(); i++) {
      const auto &q = all[i];
      const float d = len(vec2{hero.p.x - q.x, hero.p.z - q.z});
      if (in[i] && d > q.r * 2 + 6) in[i] = 0;
      if (!q.line || in[i] || d > q.r || gDash.tipT > 0 || fabsf(hero.p.y - gTown.lift(q.x, q.z)) > 4) continue;  // not over what somebody else has to tell
      gDash.hint(q.line, 6);
      in[i] = 1;
    }
  }
};
static Remember remember;
