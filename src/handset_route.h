// Use the two routes already found to price a trip. Prepare the little map on the same worker.
struct JobMap {
  float near_ = 0, way = 0;
  vec2 centre;
  float span = 1;
  struct Stroke {
    vec2 a, b;
    bool main;
  };
  std::vector<Stroke> streets;
  std::vector<vec2> fetch, trip;

  static vec2 ground(vec3 p) { return {p.x, p.z}; }
  vec2 point(vec3 p) const { return (ground(p) - centre) * (1 / span); }
  JobMap(vec3 me, vec3 a, vec3 b, vec3 head) {
    vec2 lo = ground(a), hi = lo;
    const auto trace = [&](const std::vector<vec3> &path, std::vector<vec2> &line) {
      float d = 0;
      for (size_t i = 0; i < path.size(); i++) {
        const vec2 p = ground(path[i]);
        if (i) d += len(path[i] - path[i - 1]);
        lo = {std::min(lo.x, p.x), std::min(lo.y, p.y)};
        hi = {std::max(hi.x, p.x), std::max(hi.y, p.y)};
        line.push_back(p);
      }
      return d;
    };
    near_ = trace(gMap.route(me, a, head), fetch);
    if (near_ <= 0 || near_ > 6000) return;
    way = trace(gMap.route(a, b), trip);
    if (way < 80) return;
    centre = (hi + lo) * .5f;
    span = std::max({hi.x - lo.x, hi.y - lo.y, 120.f});
    for (auto line : {&fetch, &trip}) {
      size_t n = 0;
      for (size_t i = 0; i < line->size(); i++) {
        const vec2 p = ((*line)[i] - centre) * (1 / span);
        if (!n || i + 1 == line->size() || len(p - (*line)[n - 1]) > .022f) (*line)[n++] = p;
      }
      line->resize(n);
    }
    // Thin out side streets as the map zooms out.
    const float r = span * .85f;
    const int rank = span > 3800 ? 1 : span > 1750 ? 3 : 6;
    std::vector<int> ids;
    for (int j = gTown.iz(centre.y - r); j <= gTown.iz(centre.y + r); j++)
      for (int i = gTown.ix(centre.x - r); i <= gTown.ix(centre.x + r); i++)
        for (int k : gTown.roadsIn[(size_t)j * gTown.nx + i])
          if (gTown.road[k].rank <= rank) ids.push_back(k);
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    for (int k : ids) {
      const auto &road = gTown.road[k];
      if (road.p.size() < 2) continue;
      vec2 p = point(road.p.front());
      for (size_t i = 1; i < road.p.size(); i++) {
        vec2 q = point(road.p[i]);
        if (i + 1 < road.p.size() && len(q - p) < .07f) continue;
        if (len(q - p) > .01f && std::min(p.x, q.x) < .85f && std::max(p.x, q.x) > -.85f &&
            std::min(p.y, q.y) < .85f && std::max(p.y, q.y) > -.85f)
          streets.push_back({p, q, road.rank < 3});
        p = q;
      }
    }
  }
};
