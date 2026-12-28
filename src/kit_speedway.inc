// Part of struct Kit, included by world_kit.h.
  // ---- Delaware Speedway (speedway.h): what stands on its ground. Places, lengths and the heights of land and roofs are measured (tools/city_speedway.py); heights
  //      of walls, fence and lamps, the boards and what is written on them are guesses after photographs, see llm-wiki/speedway.md ----
  static vec2 ovalStand(float x, float y);  // as t() in the tool: points read off one photograph
  static constexpr float OVAL_WALL = .95f, OVAL_THICK = .4f, OVAL_PIT = .35f, OVAL_FENCE = 4.3f;
  static constexpr int OVAL_ROWS = 22;
  static bool ovalGate(vec2 p);  // the opening in turn two that every car comes in by
  struct OvalStand {  // rows of benches from the front line a to the back line b, as one looks at the track from them
    vec2 a0, a1, b0, b1;
    int rows;
    float y0, y1;
    vec3 seat(int r, float u, vec3 *look = nullptr) const;





  };
  static OvalStand ovalSeats();





  static bool ovalAisle(float u);




  // What the grounds are laid with, after the aerial photographs: grey old asphalt, dark where everybody runs, pale concrete poured in bays along the pits and low in the
  // turns, brown dirt in the infield. All of it goes into the corners of the ground itself; how old asphalt is, stands in the blue of its colour, see townAsphalt().
  void ovalRubber(size_t from);




















   static vec4 tOval[14];
  static constexpr int OVAL_BOARDS = 9;
  static void paintOval();































  // A low wall of concrete along a line, w thick to its left. how: which colour the panel at so many metres has
  template <class F>
  void ovalWall(const TownTile &t, const std::vector<vec2> &p, bool closed, float h, float w, bool fine, int rim, F &&how) {
    const size_t n = p.size();
    float at = 0;
    for (size_t i = 0; i + (closed ? 0 : 1) < n; i++) {
      const vec2 a = p[i], b = p[(i + 1) % n], c = p[(i + 2) % n], z = p[(i + n - 1) % n], m = (a + b) * .5f;
      const float L = len(b - a);
      at += L;
      if (m.x < t.x0 || m.y < t.z0 || m.x >= t.x0 + Town::T || m.y >= t.z0 + Town::T || L < .01f) continue;
      const auto side = [](vec2 d) { d = norm(d); return vec2{d.y, -d.x}; };
      const bool first = !closed && !i, last = !closed && i + 2 >= n;
      const vec2 na = side(first ? b - a : b - z) * w, nb = side(last ? b - a : c - a) * w;
      const Finish f = how(at, m);
      if (f.param < 0) continue;
      const float ya = gTown.land(a.x, a.y), yb = gTown.land(b.x, b.y);
      const vec3 A{a.x, ya, a.y}, B{b.x, yb, b.y}, C{b.x + nb.x, yb, b.y + nb.y}, D{a.x + na.x, ya, a.y + na.y}, up{0, h, 0}, dn{0, -1.2f, 0};
      MB q = mb();
      q.st = f;
      const vec3 fa = lerp(A, D, .16f), fb = lerp(B, C, .16f), ga = lerp(D, A, .16f), gb = lerp(C, B, .16f);  // leans in a little towards the top
      q.quad(B + dn, A + dn, fa + up, fb + up), q.quad(D + dn, C + dn, gb + up, ga + up);
      q.st = S(0xc9c7bf, M_STONE, .85f, 0, .5f);
      q.quad(fb + up, fa + up, ga + up, gb + up);
      if (first) q.quad(A + dn, D + dn, ga + up, fa + up);
      if (last) q.quad(C + dn, B + dn, fb + up, gb + up);
      if (!fine) continue;
      const vec2 o = m + (na + nb) * .25f;
      const float y0 = std::min(ya, yb) - 1.2f, y1 = (ya + yb) * .5f + h;
      solid(SOL_BOX, {o.x, 0, o.y}, {L * .5f + .06f, 0, w * .5f}, atan2f(b.y - a.y, b.x - a.x), y0, y1, y1, SF_CONCRETE);
      if (rim == 1 || (rim && !first && !last)) sol.back().rim = rim;
    }
  }
  // Lattice mast with floodlights that look at a place. Whether they burn: Speedway::lights().
  void ovalMast(vec2 p, float h, vec2 to, int lamps, bool fine);























  void townOval(const TownTile &t, bool fine);























































































































































































































