  // ---- before the houses of a city pack: the driveway each has, and what is planted along its front ----
  // The strips are laid by driveways() in tools/city_bake.py. Which of its tries it took is not in the pack: found again on the land itself, by the same rule.
  struct Drive {
    vec2 a, out;  // on the line of the wall, and away from it
    float half, from, to;  // its half width; where along `out` a car may stand
    float x;      // of its middle along the wall
    vec2 at(float d, float side) const { return a + out * d + vec2{-out.y, out.x} * side; }
  };
  static bool houseDrive(const TownHouse &h, Drive &d) {
    if (h.kind != TB_HOUSE || h.y0 > 0 || h.p.size() < 3 || h.main >= (int)h.p.size() || gTown.looks[h.look].has("home")) return false;
    const vec2 s = h.p[(h.main + 1) % h.p.size()], t = h.p[h.main];
    const float w = len(t - s);
    if (w < 3) return false;
    const vec2 u = (t - s) * (1 / w), out{-u.y, u.x};
    const float g = houseFront(h, w).x;
    const auto lot = [&](vec2 p) { return gTown.at(p.x, p.y) == TC_LOT; };
    for (int k = 0; k < (g > 0 ? 1 : 2); k++) {
      const float x = g > 0 ? .7f + g / 2 : k ? -1.9f : w + 1.9f, half = g > 3 && h.era == TA_NEW ? 2.6f : g > 0 ? g / 2 + .05f : 1.35f, back = g > 0 ? .7f : -5.4f;
      d = {s + u * x, out, half, 0, 0, x};
      if (!lot(d.at(1.2f, 0)) || !lot(d.at(3, 0)) || !lot(d.at(1.6f, half - .3f)) || !lot(d.at(1.6f, .3f - half))) continue;
      if (lot(d.at(1.6f, half + .7f)) && lot(d.at(1.6f, -half - .7f))) continue;  // some yard of asphalt
      while (d.to < 32 && lot(d.at(d.to + .5f, 0))) d.to += .5f;
      while (d.from > back && lot(d.at(d.from - .5f, 0))) d.from -= .5f;
      if (g > 0) d.from = back;
      const TownClass e = gTown.at(d.at(d.to + .8f, 0).x, d.at(d.to + .8f, 0).y);
      d.to -= e == TC_ROAD || e == TC_SETT ? 1.2f : .35f;  // nobody parks across the pavement
      return d.to < 28;
    }
    return false;
  }
