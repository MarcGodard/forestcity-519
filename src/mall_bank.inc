// The two car parks meet on the bend. The garden runs along the upper walk
// to the restaurant corner. Limits from the City's 2026 aerial.
struct MasonBank {
  float x, crest, toe, high, low;
  explicit MasonBank(float X) : x(X) {
    // Ease into the bend and finish the drop well before the stair.
    float u = sat((x + 2558) / 39);
    float k = lerp(u, smooth(0, 1, u), .45f);
    high = 12.3f + 2.2f * k;
    low = 12.3f - 3.7f * k;
    crest = -4611 + .42f * std::min(0.f, x + 2509) + .68f * std::min(0.f, x + 2548);
    crest = std::max(-4638.38f, crest);
    toe = crest + lerp(1.8f, 8.5f, sat((x + 2558) / 10)) + 1.5f * sat((x + 2516) / 7);
    if (x > -2505) toe += .414f * (x + 2505);
  }
  static bool garden(vec2 p) {
    if (p.x <= -2559 || p.x >= -2497) return false;
    MasonBank b(p.x);
    return p.y >= b.crest - 5 && p.y <= b.toe + 1;
  }
  static void grade(Town &t) {
    FineLand &g = t.terrace;
    g.x0 = -2576, g.z0 = -4672, g.x1 = -2416, g.z1 = -4576;
    g.step = 1, g.w = int(g.x1 - g.x0) + 1, g.h = int(g.z1 - g.z0) + 1;
    g.y.resize(g.w * g.h);
    for (int i = 0; i < g.w; i++) {
      float x = g.x0 + i;
      MasonBank b(x);
      for (int j = 0; j < g.h; j++) {
        float z = g.z0 + j, y = t.grid(t.hill, x, z);
        // Leave room under the two terraces and the stair landing.
        float down = sat((z - b.crest + .85f) / ((b.toe - b.crest) * .56f));
        float h = lerp(b.high, b.low, down);
        if (x >= -2509 && x <= -2505) h = lerp(b.high, b.low, sat((z + 4611.6f) / 9.4f));
        // Carry the high lot to the north face, then cut back inside
        // the blind corner before the first lower shop.
        if (x > -2501) {
          float wall = -4611.03f - .414f * (x + 2501.73f);
          h = lerp(h, lerp(b.high, b.low, smooth(wall, wall + 6, z)), smooth(-2501, -2497, x));
        }
        float k = smooth(g.x0, -2558, x) * smooth(-2448, -2480, x) *
                  smooth(g.z0, std::min(b.crest - 6, -4627.f), z) * smooth(g.z1, -4595, z);
        // The recess next to door 1 shares a survey cell with shops below.
        float corner = smooth(-2448, -2435, x) * smooth(-2421, -2427, x) *
                       smooth(-4662, -4656, z) * smooth(-4631, -4637, z);
        g.y[j * g.w + i] = lerp(lerp(y, h, k), b.high, corner);
      }
    }
    g.on = true;
  }
};
