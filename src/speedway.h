// ============================================================================
//  4a3. THE SPEEDWAY
//     Delaware Speedway on Gideon Drive: its ground every two metres as the
//     federal lidar has it (the bank of the turns, the ditch of the infield, the
//     hill the stands lie on), the line of its wall, and the line a good driver
//     takes round it. Town::land() gives this ground inside the box, so wheels,
//     feet, cars and the picture all go by the same. Made by
//     tools/city_speedway.py, built in kit_speedway.inc, raced on in racing.h.
//     Round the track one counts metres along the wall, against the clock as the
//     cars go, and metres in from it.
// ============================================================================
static inline vec2 lerp(vec2 a, vec2 b, float t) { return a + (b - a) * t; }
struct FineLand {
  bool on = false;
  float x0 = 0, z0 = 0, x1 = 0, z1 = 0, step = 2;
  int w = 0, h = 0;
  std::vector<float> y;                          // the ground, by corner of the grid
  bool in(float x, float z) const { return on && x > x0 && z > z0 && x < x1 && z < z1; }
  float grid(float x, float z, vec2 *slope = nullptr) const {  // triangles cut as those of Town::grid
    const float u = clampf((x - x0) / step, 0, w - 1.001f), v = clampf((z - z0) / step, 0, h - 1.001f);
    const int a = (int)u, b = (int)v;
    const float *q = &y[(size_t)b * w + a];
    const float s = u - a, t = v - b, dx = s >= t ? q[1] - q[0] : q[w + 1] - q[w], dz = s >= t ? q[w + 1] - q[1] : q[w] - q[0];
    if (slope) *slope = vec2{dx, dz} * (1 / step);
    return q[0] + dx * s + dz * t;
  }
};

struct Oval : FineLand {
  bool calm = false;  // an evening with him in it goes by as in life, see Riding::ask()
  float crowd = 0;    // how full the benches are, 0 to 1
  bool shut = false;  // the gate in turn two, while they race
  std::vector<vec2> wall, line, concrete, pitwall, island[3], pitback[2], poleIn, poleOut, poleLot;
  std::vector<vec2> room;                        // by station of line: how far to the right (wall) and to the left (inside) of it there is track
  std::vector<float> at, bend;                   // by station of line: metres from the first one, and how sharply it turns, 1/m
  float round = 0;                               // length of the line
  static std::vector<vec2> pairs(const std::string &s) {
    std::vector<vec2> o;
    const char *q = s.c_str();
    float a, b;
    for (int n; sscanf(q, "%f %f%n", &a, &b, &(n = 0)) == 2 && n; q += n) o.push_back({a, b});
    return o;
  }
  // Outlines read off a photograph by hand are never quite smooth, and a car that slides along a wall would hit every corner of it head on.
  static void tidy(std::vector<vec2> &p, bool closed, int times) {
    for (size_t i = 1; i + 1 < p.size();) {  // a point set twice, there and back
      const vec2 a = p[i] - p[i - 1], b = p[i + 1] - p[i];
      if (a.x * b.x + a.y * b.y < 0) p.erase(p.begin() + i);
      else i++;
    }
    const size_t n = p.size();
    for (int k = 0; k < times * 2 && n > 4; k++) {  // every second step gives back what the one before has shrunk
      const float w = k & 1 ? -.53f : .5f;
      const std::vector<vec2> o = p;
      for (size_t i = closed ? 0 : 1; i < (closed ? n : n - 1); i++) p[i] = o[i] * (1 - w) + (o[(i + n - 1) % n] + o[(i + 1) % n]) * (w * .5f);
    }
  }
  static float gap(const std::vector<vec2> &p, vec2 q) {  // from a place to a closed outline
    float o = 1e18f;
    for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) {
      const vec2 e = p[i] - p[j], d = q - p[j];
      const vec2 c = d - e * clampf((d.x * e.x + d.y * e.y) / std::max(1e-6f, e.x * e.x + e.y * e.y), 0, 1);
      o = std::min(o, c.x * c.x + c.y * c.y);
    }
    return sqrtf(o);
  }
  // How far to the left of an outline a place lies (against the way it runs: x east, z south), the way there, and false beyond its ends.
  static bool beside(const std::vector<vec2> &p, bool closed, vec2 q, float &d, vec2 &n) {
    float best = 1e18f;
    const size_t m = p.size();
    for (size_t i = 0; i + (closed ? 0 : 1) < m; i++) {
      const vec2 a = p[i], e = p[(i + 1) % m] - a, r = q - a;
      const float L = e.x * e.x + e.y * e.y, u = (r.x * e.x + r.y * e.y) / std::max(1e-6f, L);
      if (!closed && ((!i && u < 0) || (i + 2 == m && u > 1))) continue;
      const vec2 c = r - e * clampf(u, 0, 1);
      if (const float k = c.x * c.x + c.y * c.y; k < best) {
        const float l = 1 / sqrtf(L);
        best = k, n = vec2{e.y * l, -e.x * l}, d = r.x * n.x + r.y * n.y;
      }
    }
    return best < 9;
  }
  static bool inside(const std::vector<vec2> &p, float x, float z) {
    bool o = false;
    for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++)
      if ((p[i].y > z) != (p[j].y > z) && x < (p[j].x - p[i].x) * (z - p[i].y) / (p[j].y - p[i].y) + p[i].x) o = !o;
    return o;
  }
  // The station of the line nearest to a place, metres along it from the start and finish line, and how far to the left of it (inside) the place lies.
  float along(vec2 p, float *left = nullptr, int *hint = nullptr) const {
    const int n = (int)line.size();
    int best = 0;
    float bd = 1e18f;
    const int from = hint && *hint >= 0 ? *hint - 6 : 0, to = hint && *hint >= 0 ? *hint + 7 : n;
    for (int k = from; k < to; k++) {
      const int i = (k % n + n) % n;
      const vec2 e = line[i] - p;
      if (const float d = e.x * e.x + e.y * e.y; d < bd) bd = d, best = i;
    }
    if (hint && *hint >= 0 && bd > 900) return *hint = -1, along(p, left, hint);
    const auto to_ = [&](int i, float &u, float &o) {
      const vec2 a = line[i], e = line[(i + 1) % n] - a, q = p - a;
      const float L = sqrtf(e.x * e.x + e.y * e.y);
      u = (q.x * e.x + q.y * e.y) / L, o = (q.x * e.y - q.y * e.x) / L;
      return L;
    };
    float u, o;
    int i = best;
    if (float L = to_(i, u, o); u < 0) i = (i + n - 1) % n, L = to_(i, u, o), u = std::min(u, L);
    if (hint) *hint = best;
    if (left) *left = o;
    float s = at[i] + u;
    return s < 0 ? s + round : s >= round ? s - round : s;
  }
  // A place so far round and so far to the left of the line; way: where it goes there.
  vec2 place(float s, float left = 0, vec2 *way = nullptr, float *k = nullptr) const {
    const int n = (int)line.size();
    s = fmodf(s, round);
    if (s < 0) s += round;
    int i = std::min(n - 1, (int)(s / round * n));
    while (i > 0 && at[i] > s) i--;
    while (i + 1 < n && at[i + 1] <= s) i++;
    const vec2 a = line[i], b = line[(i + 1) % n], c = line[(i + 2) % n], z = line[(i + n - 1) % n];
    const float L = (i + 1 < n ? at[i + 1] : round) - at[i], u = (s - at[i]) / L;
    vec2 d = (b - z) * (1 - u) + (c - a) * u;
    d = d * (1 / sqrtf(d.x * d.x + d.y * d.y));
    if (way) *way = d;
    if (k) *k = lerp(bend[i], bend[(i + 1) % n], u);
    return a + (b - a) * u + vec2{d.y, -d.x} * left;
  }
  vec2 wide(float s) const {  // x: track to the right of the line there, y: to the left
    const int n = (int)line.size();
    s = fmodf(s, round);
    if (s < 0) s += round;
    const float u = s / round * n;
    const int i = std::min(n - 1, (int)u);
    return room[i] + (room[(i + 1) % n] - room[i]) * (u - i);
  }
  // Out of the text of the pack. land: the ground as the pack has it, met at the rim of the box.
  template <class T, class F>
  void read(const T &say, F &&land) {
    const std::vector<vec2> b = pairs(say("oval_box"));
    const std::string h64 = say("oval_heights");
    if (b.size() != 2 || h64.empty()) return;
    x0 = b[0].x, z0 = b[0].y, x1 = b[1].x, z1 = b[1].y, step = std::max(.5f, (float)atof(say("oval_step").c_str()));
    w = (int)roundf((x1 - x0) / step) + 1, h = (int)roundf((z1 - z0) / step) + 1;
    y.clear();
    uint32_t bits = 0;
    int got = 0, mm = 0;
    std::vector<uint8_t> raw;
    for (char c : h64) {
      const int v = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
      if (v < 0) continue;
      bits = bits << 6 | (uint32_t)v;
      if ((got += 6) >= 8) raw.push_back((uint8_t)(bits >> (got -= 8)));
    }
    if (raw.size() < (size_t)w * h * 2) return;
    for (size_t i = 0; i < (size_t)w * h; i++) mm += (int16_t)(raw[i * 2] | raw[i * 2 + 1] << 8), y.push_back(mm * .001f);
    for (int j = 0; j < h; j++)
      for (int i = 0; i < w; i++) {
        const float d = std::min({i, j, w - 1 - i, h - 1 - j}) * step, t = clampf(d / 12, 0, 1);
        if (t < 1) y[(size_t)j * w + i] = lerp(land(x0 + i * step, z0 + j * step), y[(size_t)j * w + i], t * t * (3 - 2 * t));
      }
    wall = pairs(say("oval_wall")), line = pairs(say("oval_line")), room = pairs(say("oval_room")), concrete = pairs(say("oval_concrete")), pitwall = pairs(say("oval_pitwall"));
    for (int i = 0; i < 3; i++) island[i] = pairs(say(("oval_island" + std::to_string(i)).c_str()));
    for (int i = 0; i < 2; i++) pitback[i] = pairs(say(("oval_pitback" + std::to_string(i)).c_str()));
    poleIn = pairs(say("oval_pole_in")), poleOut = pairs(say("oval_pole_out")), poleLot = pairs(say("oval_pole_lot"));
    const int n = (int)line.size();
    if (n < 20 || room.size() != line.size() || wall.size() < 20 || island[0].size() < 3 || island[1].size() < 3 || island[2].size() < 3) return;
    tidy(wall, true, 14), tidy(pitwall, false, 3);
    for (int i = 0; i < n; i++) room[i].x = gap(wall, line[i]) - 1.4f;
    float area = 0;  // the cars go against the clock as seen on the map: x east, z south
    for (int i = 0; i < n; i++) area += line[i].x * line[(i + 1) % n].y - line[(i + 1) % n].x * line[i].y;
    if (area > 0) std::reverse(line.begin(), line.end()), std::reverse(room.begin(), room.end());
    int first = 0;  // begins at the start and finish line
    float bd = 1e9f;
    for (int i = 0; i < n; i++)
      if (const float d = fabsf(line[i].y - START.y) + (line[i].x < START.x - 40 ? 1e6f : 0); d < bd) bd = d, first = i;
    std::rotate(line.begin(), line.begin() + first, line.end()), std::rotate(room.begin(), room.begin() + first, room.end());
    at.assign(1, 0);
    bend.assign(n, 0);
    for (int i = 0; i < n; i++) {
      const vec2 a = line[(i + n - 2) % n], b2 = line[i], c = line[(i + 2) % n], u = b2 - a, v = c - b2;
      const float U = sqrtf(u.x * u.x + u.y * u.y), V = sqrtf(v.x * v.x + v.y * v.y), W = sqrtf((c.x - a.x) * (c.x - a.x) + (c.y - a.y) * (c.y - a.y));
      bend[i] = std::max(0.f, 2 * (u.y * v.x - u.x * v.y) / (U * V * W));
      const vec2 e = line[(i + 1) % n] - b2;
      at.push_back(at.back() + sqrtf(e.x * e.x + e.y * e.y));
    }
    round = at.back(), at.pop_back();
    on = true;
  }
  static constexpr vec2 START{-13645, 5905.6f};  // where the line across the track meets that of the cars
};
