// ============================================================================
//  STREETS BELOW THE TRACKS
//     A cut in the land of a city pack: the street goes down between two walls
//     and passes under a lid that carries tracks and, sometimes, another
//     street. Only the depth is kept here: Town::lift() takes it off the land,
//     so whatever goes by the ground goes down with it, and Town::land() is
//     what lies on top. Made by tools/city_under.py, built in kit_under.inc.
//     A railway in a cutting (rail) is the other way round: under its lid lift()
//     is the street on top, and only who asks from below it gets the floor.
//     Without a lid it also makes a wall between two streets: on one side it is
//     cut into the land, on the other it lies as high as that.
// ============================================================================
struct Underpass {
  static constexpr float LID = .8f, WALK = 2.2f, WALL = .3f, BERM = .25f;  // LID, WALK, WALL as in tools/city_under.py; BERM: the wall between carriageway and pavement
  enum Zone { OUT, ROAD, PATH };
  std::vector<vec2> p, n;  // stations along the middle, and the way to its right
  std::vector<float> d, s;  // how deep the street lies there, and metres along
  std::vector<vec2> over;   // streets on the lid: from, to
  float R = 0, W = 0;       // half of the carriageway; to the wall
  float l0 = 0, l1 = 0;     // the lid: from and to, metres along
  int look = 0;
  bool rail = false;        // d is then the height of its floor, no depth
  float fade = 14;          // metres in which it leaves the land
  vec2 lo, hi;
  void make(const std::vector<float> &axis) {
    for (size_t i = 0; i + 2 < axis.size(); i += 3) p.push_back({axis[i], axis[i + 1]}), d.push_back(axis[i + 2]);
    lo = {1e9f, 1e9f}, hi = {-1e9f, -1e9f};
    for (size_t i = 0; i < p.size(); i++) {
      const vec2 e = p[std::min(i + 1, p.size() - 1)] - p[i ? i - 1 : 0], b = i ? p[i] - p[i - 1] : vec2{0, 0};
      const float l = std::max(.01f, sqrtf(e.x * e.x + e.y * e.y));
      n.push_back({-e.y / l, e.x / l});
      s.push_back(i ? s.back() + sqrtf(b.x * b.x + b.y * b.y) : 0);
      lo = {std::min(lo.x, p[i].x - W - 1), std::min(lo.y, p[i].y - W - 1)}, hi = {std::max(hi.x, p[i].x + W + 1), std::max(hi.y, p[i].y + W + 1)};
    }
  }
  // Which side of the line across the street at station i, metres; above 0 is further on.
  float past(size_t i, vec2 q) const { return (q.x - p[i].x) * n[i].y - (q.y - p[i].y) * n[i].x; }
  // Metres along, and off the middle to the right. False: before its beginning or past its end.
  bool find(float x, float z, float &along, float &off, size_t *at = nullptr) const {
    const vec2 q{x, z};
    if (p.size() < 2 || x < lo.x || z < lo.y || x > hi.x || z > hi.y || past(0, q) < 0 || past(p.size() - 1, q) > 0) return false;
    const vec2 c = p.back() - p[0], w = q - p[0];
    size_t i = (size_t)clampf((w.x * c.x + w.y * c.y) / (c.x * c.x + c.y * c.y) * (p.size() - 1), 0, p.size() - 2.f);
    while (i > 0 && past(i, q) < 0) i--;
    while (i + 2 < p.size() && past(i + 1, q) > 0) i++;
    const float a = past(i, q), b = past(i + 1, q), u = a / std::max(1e-4f, a - b);
    const vec2 m = p[i] + (p[i + 1] - p[i]) * u, k = n[i] + (n[i + 1] - n[i]) * u;
    along = s[i] + (s[i + 1] - s[i]) * u, off = (x - m.x) * k.x + (z - m.y) * k.y;
    if (at) *at = i;
    return true;
  }
  Zone zone(float off) const { return fabsf(off) < R ? ROAD : fabsf(off) < W ? PATH : OUT; }
  static float share(Zone z) { return z == ROAD ? 1 : z == PATH ? .76f : 0; }  // the pavements stay higher, as they do there
  float deep(float along) const {
    size_t i = std::min(d.size() - 2, (size_t)(std::max(0.f, along) / s.back() * (d.size() - 1)));
    while (i > 0 && s[i] > along) i--;
    while (i + 2 < d.size() && s[i + 1] < along) i++;
    return lerp(d[i], d[i + 1], clampf((along - s[i]) / (s[i + 1] - s[i]), 0, 1));
  }
  vec2 at(float along, float off, vec2 *right = nullptr) const {
    size_t i = std::min(d.size() - 2, (size_t)(std::max(0.f, along) / s.back() * (d.size() - 1)));
    while (i > 0 && s[i] > along) i--;
    while (i + 2 < d.size() && s[i + 1] < along) i++;
    const float u = clampf((along - s[i]) / (s[i + 1] - s[i]), 0, 1);
    const vec2 k = n[i] + (n[i + 1] - n[i]) * u;
    if (right) *right = k;
    return p[i] + (p[i + 1] - p[i]) * u + k * off;
  }
  // Metres the ground lies below the land at a place, and how that changes on the way east and south.
  float sunk(float x, float z, vec2 *slope = nullptr) const {
    float a, o;
    size_t i;
    if (!find(x, z, a, o, &i)) return 0;
    const Zone k = zone(o);
    if (k == OUT) return 0;
    const float g = (d[i + 1] - d[i]) / (s[i + 1] - s[i]) * share(k);
    if (slope) *slope = vec2{n[i].y, -n[i].x} * g;
    return deep(a) * share(k);
  }
  bool lidded(float along) const { return along > l0 && along < l1; }
  float share(float along) const { return clampf(std::min(along, s.back() - along) / fade, 0, 1); }  // of the way down, where it begins and ends
};
