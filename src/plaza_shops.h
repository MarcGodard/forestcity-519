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
    h.shop = std::move(doors);
    return true;
  }
  static Plaza sherwood();
  static std::vector<Plaza> survey(const std::string &city, std::vector<std::string> &names) {
    if (city != "london-on") return {};
    std::vector<Plaza> rows = {sherwood()};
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
