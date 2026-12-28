  // ---- the 401, the 402 and their ramps beside their lanes: the concrete wall in the middle, rumble strips, the gravel past the hard shoulder and steel rails
  // where the land falls away. Where all of it runs is worked out in highway.h ----
  static float frac_(float x);
  // Pieces of an edge about step metres long that lie in t: fn(a, b, across, metres from its start, number)
  template <class F>
  static void alongEdge(const TownTile &t, const std::vector<vec2> &p, const std::vector<vec2> &n, float step, F &&fn) {
    float s = 0;
    int k = 0;
    for (size_t i = 1; i < p.size(); i++) {
      const float l = len(p[i] - p[i - 1]);
      const int c = std::max(1, (int)roundf(l / step));
      for (int j = 0; j < c; j++, k++) {
        const float u = (float)j / c, v = (j + 1.f) / c;
        const vec2 a = p[i - 1] + (p[i] - p[i - 1]) * u, b = p[i - 1] + (p[i] - p[i - 1]) * v, m = (a + b) * .5f;
        if (m.x < t.x0 || m.y < t.z0 || m.x >= t.x0 + Town::T || m.y >= t.z0 + Town::T) continue;
        fn(a, b, norm(n[i - 1] + (n[i] - n[i - 1]) * u), norm(n[i - 1] + (n[i] - n[i - 1]) * v), s + l * u, k);
      }
      s += l;
    }
  }
  static bool verge(TownClass k);
  // Does the land fall away here, so that there is a rail? p on the outer edge of the shoulder, n away from the road.
  static bool falls(vec2 p, vec2 n);




  bool guided(const TownSides::Edge &e, vec2 p, vec2 n);











  void steelRail(vec2 a, vec2 b, vec2 na, vec2 nb, bool first, bool last, bool fine);















































  void middleWall(const TownTile &t, const TownSides::Middle &m, bool fine);












































  // Reeds in the ditch, higher than a car, in long patches. Nobody mows there.
  void reeds(const TownTile &t, const TownSides::Edge &e, bool fine);





























  void townHighway(const TownTile &t, bool fine);



























































