// A directory for a plaza with street doors. Metres from the left of a wall.
struct Plaza {
  struct Front {
    int edge;
    float x, width;
    const char *name;
    char trade, sells;
    unsigned panel, ink;
    int week = -1, number = 0;
  };
  enum Site { SHERWOOD, NORTHLAND, NORTH_STORE, NORTH_MARKET, OXBURY, OX_PANEL, OAKRIDGE, OAK_BANK, OAK_DRUGS, OAK_MARKET, GIBRALTAR, SOUTHDALE, ADELAIDE } site;
  vec2 corner;
  size_t sides;
  std::vector<Front> front;

  bool fits(const TownHouse &h) const {
    return !h.y0 && h.p.size() == sides && len(h.p[0] - corner) < 2;
  }
  // Keep the hours of returning tenants. A new shop uses the ordinary hours of its trade.
  bool place(TownHouse &h) const {
    if (!fits(h)) return false;
    std::vector<TownHouse::Shop> doors;
    for (auto &f : front) {
      float w = len(h.p[f.edge] - h.p[(f.edge + 1) % sides]);
      if (w < f.x + f.width / 2) return false;
      TownHouse::Shop s{f.number, f.edge, f.x / w, f.trade, f.sells};
      s.share = f.width / w;
      if (f.week >= 0) s.week = f.week;
      else for (auto &old : h.shop)
        if (old.name == s.name) s.nth = old.nth;
      doors.push_back(s);
    }
    // Keep the grocery roof and the collision surface at the same height.
    if (site == OAK_MARKET) h.H = 9.3f, h.floors = 1;
    h.shop = std::move(doors);
    return true;
  }
  static constexpr vec2 highbury{2858.59f, -3802.95f};
  static Plaza sherwood();
  static Plaza southdale();
  static Plaza adelaide();
  static constexpr vec2 southBoard{2971.42f, 4351.73f};
  static Plaza gibraltar(std::vector<Week> &weeks);
  static void oakridge(std::vector<Plaza> &rows);
  static void northland(std::vector<Plaza> &rows, std::vector<TownLook> &looks, std::vector<TownThing> &things);
  static void oxbury(std::vector<Plaza> &rows);
  static bool oxburyLot(float x, float z);
  static bool oakridgeLot(float x, float z);
  static constexpr vec2 oxCorner{3153, -2595}, oakCorner{-5922, 690};
  static bool near(const TownTile &t, vec2 p) { return fabsf(t.x0 + 128 - p.x) < 310 && fabsf(t.z0 + 128 - p.y) < 310; }
  enum Lot { NONE, OX_LOT, OAK_LOT, WHITE_LOT, ADELAIDE_LOT, MASON_LOT, DEALER_LOT };
  // City parking outlines where only the drives made it into the pack.
  struct Pad {
    vec2 centre, along;
    float w, h;
  };
  static constexpr Pad pads[] = {
      {{4465.32f, -1832.17f}, {-0.93969f, 0.34202f}, 13.5f, 55.5f},
      {{4446.97f, -1889.88f}, {-0.93969f, 0.34202f}, 10.0f, 5.0f},
      {{-488.27f, 4763.92f}, {0.08716f, 0.99619f}, 6.0f, 38.0f},
      {{-547.54f, 4860.96f}, {0.08716f, 0.99619f}, 6.5f, 21.5f},
      {{-1301.38f, 5459.26f}, {-0.66913f, 0.74314f}, 21.0f, 25.0f},
      {{-1359.23f, 5537.70f}, {-0.66913f, 0.74314f}, 76.0f, 34.5f},
      {{-1468.61f, 5662.52f}, {-0.66913f, 0.74314f}, 58.5f, 36.0f},
      {{5828.39f, -687.39f}, {0.92718f, -0.37461f}, 5.5f, 18.0f},
      {{5822.04f, -669.72f}, {0.92718f, -0.37461f}, 7.0f, 4.0f},
      {{1490.74f, -229.94f}, {0.93358f, -0.35837f}, 34.0f, 18.0f},
      {{7702.59f, 234.20f}, {-0.98481f, -0.17365f}, 7.0f, 12.0f},
      {{111.08f, 5825.86f}, {0.99255f, -0.12187f}, 52.0f, 10.0f},
      {{-3066.34f, 11384.54f}, {-0.30902f, -0.95106f}, 13.5f, 12.5f},
      {{-3071.18f, 11334.06f}, {-0.30902f, -0.95106f}, 3.0f, 23.5f},
      {{-2403.16f, 13401.07f}, {-0.30902f, -0.95106f}, 12.0f, 32.0f},
      {{-2439.70f, 13382.45f}, {-0.30902f, -0.95106f}, 17.0f, 5.0f},
      {{7967.64f, -2972.87f}, {0.93969f, -0.34202f}, 14.0f, 70.0f},
      {{7934.22f, -3009.12f}, {0.93969f, -0.34202f}, 5.0f, 6.5f},
      {{7969.93f, -3033.83f}, {0.93969f, -0.34202f}, 9.0f, 12.5f},
  };
  static Lot lotAt(const TownTile &t) {
    if (near(t, {-2525, -4616})) return MASON_LOT;
    if (near(t, oxCorner)) return OX_LOT;
    if (near(t, oakCorner)) return OAK_LOT;
    if (near(t, {2008, 5634}) || near(t, {2176, 5850})) return WHITE_LOT;
    if (near(t, {2816, 4458})) return ADELAIDE_LOT;
    for (auto &q : pads)
      if (near(t, q.centre)) return DEALER_LOT;
    return NONE;
  }
  static bool inLot(vec2 p, Lot site) {
    if (site == DEALER_LOT) {
      for (auto &q : pads) {
        const vec2 d = p - q.centre;
        if (fabsf(dot(d, q.along)) < q.w && fabsf(dot(d, vec2{-q.along.y, q.along.x})) < q.h) return true;
      }
      return false;
    }
    if (site == MASON_LOT) {
      // Both approaches to the garden are paved up to the walks.
      float z = p.y + 4611 - .42f * (p.x + 2509);
      return (p.x > -2567 && p.x < -2486 && z > -26 && z < 24 && p.y > -4654) ||
             (p.x > -2500 && p.x < -2485 && p.y > -4600 && p.y < -4586);
    }
    // Gaps between parking rows and the lane round the two end restaurants.
    if (site == ADELAIDE_LOT)
      return (p.x > 2761 && p.x < 2855 && p.y > 4440 && p.y < 4471) ||
             (p.x > 2852 && p.x < 2861 && p.y > 4465 && p.y < 4502);
    if (site == WHITE_LOT) {
      // The 2026 aerial shows continuous parking and loading aprons on the north face.
      vec2 d = p - vec2{2040, 5809};
      float x = dot(d, vec2{.98404f, -.17794f}), z = dot(d, vec2{.17794f, .98404f});
      if (x > -149 && x < -137 && z > -74 && z < -63) return true;
      if (x > -118 && x < 114 && z > -210 && z < -120) return true;
      if (x > 137 && x < 147 && z >= 18 && z < 98) return true;
      if (x > 11 && x < 22 && z > 125 && z < 138) return true;
      return x > 137 && x < 174 && z > -55 && z < 18;
    }
    bool ox = site == OX_LOT;
    vec2 d = p - (ox ? oxCorner : oakCorner);
    float x = dot(d, vec2{.938f, -.346f}), z = dot(d, vec2{.346f, .938f});
    return ox ? oxburyLot(x, z) : oakridgeLot(x, z);
  }
  // The trees of that grass go with it: the real lots have none, and one in bare asphalt is only hit.
  static void fell(TownTile &t) {
    if (near(t, southBoard))
      t.tree.erase(std::remove_if(t.tree.begin(), t.tree.end(), [](const TownTile::Tree &q) { return len(q.p - southBoard) < 3.2f; }), t.tree.end());
    Lot site = lotAt(t);
    if (site == NONE) return;
    auto paved = [&](vec2 p) {
      for (auto &l : t.layer)
        for (size_t i = 0; l.k == TC_LOT && i + 2 < l.i.size(); i += 3) {
          bool neg = false, pos = false;
          for (int j = 0; j < 3; j++) {
            vec2 a = l.v[l.i[i+j]], b = l.v[l.i[i+(j+1)%3]];
            float c = (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
            neg |= c < 0, pos |= c > 0;
          }
          if (!(neg && pos)) return true;
        }
      return false;
    };
    t.tree.erase(std::remove_if(t.tree.begin(), t.tree.end(), [&](const TownTile::Tree &q) { return inLot(q.p, site) && paved(q.p); }), t.tree.end());
  }
  // Aerials show pavement in gaps between the mapped parking rows.
  // Move those triangles before indexing so tyres feel the same surface.
  static void pave(TownTile &t) {
    Lot site = lotAt(t);
    if (site == NONE) return;
    if (site == DEALER_LOT) {
      std::vector<TownSides::Quad> cuts;
      for (auto &q : pads) {
        vec2 a = q.along * q.w, b = vec2{-q.along.y, q.along.x} * q.h;
        vec2 r{fabsf(a.x) + fabsf(b.x), fabsf(a.y) + fabsf(b.y)}, p = q.centre;
        if (fabsf(p.x - t.x0 - 128) > 128 + r.x || fabsf(p.y - t.z0 - 128) > 128 + r.y) continue;
        cuts.push_back({{p - a - b, p + a - b, p + a + b, p - a + b}, p - r, p + r, false});
      }
      if (!cuts.empty()) TownSides::cutQuads(t, cuts, TC_LOT);
      return;
    }
    TownLayer lot;
    lot.k = TC_LOT;
    for (auto &l : t.layer) {
      if (l.k != TC_GRASS || !l.dip.empty()) continue;
      size_t keep = 0;
      for (size_t i = 0; i + 2 < l.i.size(); i += 3) {
        vec2 p = (l.v[l.i[i]] + l.v[l.i[i+1]] + l.v[l.i[i+2]]) * (1.f / 3);
        if (inLot(p, site)) {
          for (int j = 0; j < 3; j++) {
            lot.i.push_back((uint32_t)lot.v.size());
            lot.v.push_back(l.v[l.i[i+j]]);
          }
        } else {
          for (int j = 0; j < 3; j++) l.i[keep++] = l.i[i+j];
        }
      }
      l.i.resize(keep);
    }
    if (lot.i.empty()) return;
    lot.up.assign(lot.v.size(), 255);  // The lots meet the walk at kerb height.
    t.layer.push_back(std::move(lot));
  }
  static std::vector<Plaza> survey(const std::string &city, std::vector<std::string> &names,
                                   std::vector<TownLook> &looks, std::vector<TownThing> &things, std::vector<Week> &weeks) {
    if (city != "london-on") return {};
    std::vector<Plaza> rows = {sherwood()};
    northland(rows, looks, things);
    oxbury(rows);
    oakridge(rows);
    rows.push_back(gibraltar(weeks));
    rows.push_back(southdale());
    rows.push_back(adelaide());
    // Finish the name table before any workers take references into it.
    for (auto &row : rows)
      for (auto &f : row.front) {
        auto it = std::find(names.begin(), names.end(), f.name);
        f.number = int(it - names.begin());
        if (it == names.end()) names.emplace_back(f.name);
      }
    return rows;
  }
};
#include "plaza_sherwood.inc"
#include "plaza_northland.inc"
#include "plaza_oxbury.inc"
#include "plaza_oakridge.inc"
#include "plaza_gibraltar.inc"
#include "plaza_southdale.inc"
#include "plaza_adelaide.inc"
