// ============================================================================
//  11e. WHAT THE CARVINGS SAY
//     Whoever stops in front of one of the odd things of kit_odd.inc on foot
//     reads its line, at most once a minute each.
// ============================================================================
struct Carvings {
  std::vector<float> rest;  // seconds until each may speak again
  void step(float dt) {
    if (!gTown.on || gTown.file != "london-on") return;
    const auto &all = Kit::odds();
    rest.resize(all.size(), 0);
    for (size_t i = 0; i < all.size(); i++) {
      rest[i] = std::max(0.f, rest[i] - dt);
      const auto &o = all[i];
      if (!o.line || rest[i] > 0 || hero.mode != PM_FOOT || hero.hp <= 0 || gDash.tipT > 0) continue;  // not over what somebody else has to tell
      const vec3 w = hero.p - vec3{o.x, hero.p.y, o.z}, f = yawDir(o.yaw());
      const float u = fabsf(dot(w, f)) - o.a, v = fabsf(w.z * f.x - w.x * f.z) - o.b;  // from its outline: the band is wide
      if (len(vec2{std::max(u, 0.f), std::max(v, 0.f)}) > 2.5f || fabsf(hero.p.y - gTown.lift(o.x, o.z)) > 3) continue;
      gDash.hint(std::string(o.name) + ": \"" + o.line + "\"", 4.5f);
      rest[i] = 60;
    }
  }
};
static Carvings carvings;
