// A directory for a plaza with street doors. Metres from the left of a wall.
struct Plaza {
  struct Front {
    int edge;
    float x, width;
    const char *name;
    char trade, sells;
    unsigned panel, ink;
    int number = 0;
  };
  enum Site { SHERWOOD, NORTHLAND, NORTH_STORE, NORTH_MARKET, OXBURY, OX_PANEL, OAKRIDGE, OAK_BANK, OAK_DRUGS, OAK_MARKET } site;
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
      for (auto &old : h.shop)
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
  static void oakridge(std::vector<Plaza> &rows);
  static void northland(std::vector<Plaza> &rows, std::vector<TownLook> &looks, std::vector<TownThing> &things);
  static void oxbury(std::vector<Plaza> &rows);
  static bool oxburyLot(float x, float z);
  static bool oakridgeLot(float x, float z);
  // Aerials show pavement in gaps between the mapped parking rows.
  // Move those triangles before indexing so tyres feel the same surface.
  static void pave(TownTile &t) {
    auto near = [&](vec2 p) { return fabsf(t.x0 + 128 - p.x) < 310 && fabsf(t.z0 + 128 - p.y) < 310; };
    const vec2 oxCorner{3153, -2595}, oakCorner{-5922, 690};
    bool ox = near(oxCorner);
    if (!ox && !near(oakCorner)) return;
    TownLayer lot;
    lot.k = TC_LOT;
    for (auto &l : t.layer) {
      if (l.k != TC_GRASS || !l.dip.empty()) continue;
      size_t keep = 0;
      for (size_t i = 0; i + 2 < l.i.size(); i += 3) {
        vec2 p = (l.v[l.i[i]] + l.v[l.i[i+1]] + l.v[l.i[i+2]]) * (1.f / 3);
        vec2 d = p - (ox ? oxCorner : oakCorner);
        float x = dot(d, vec2{.938f, -.346f}), z = dot(d, vec2{.346f, .938f});
        if (ox ? oxburyLot(x, z) : oakridgeLot(x, z)) {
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
    lot.up.assign(lot.v.size(), 255);  // Both lots meet the walk at kerb height.
    t.layer.push_back(std::move(lot));
  }
  static std::vector<Plaza> survey(const std::string &city, std::vector<std::string> &names,
                                   std::vector<TownLook> &looks, std::vector<TownThing> &things) {
    if (city != "london-on") return {};
    std::vector<Plaza> rows = {sherwood()};
    northland(rows, looks, things);
    oxbury(rows);
    oakridge(rows);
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
