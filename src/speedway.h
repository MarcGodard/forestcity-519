#pragma once
// ============================================================================
//  4a3. THE SPEEDWAY
//     Delaware Speedway on Gideon Drive: its ground every two metres as the
//     federal lidar has it (the bank of the turns, the ditch of the infield,
//     the hill the stands lie on), the line of its wall, and the line a good
//     driver takes round it. Town::land() gives this ground inside the box, so
//     wheels, feet, cars and the picture all go by the same. Made by
//     tools/city_speedway.py, built in kit_speedway.inc, raced on in racing.h.
//     Round the track one counts metres along the wall, against the clock as
//     the cars go, and metres in from it.
// ============================================================================
vec2 lerp(vec2 a, vec2 b, float t);
struct Oval {
  bool on = false;
  bool calm =
      false; // an evening with him in it goes by as in life, see Riding::ask()
  float crowd = 0;   // how full the benches are, 0 to 1
  bool shut = false; // the gate in turn two, while they race
  float x0 = 0, z0 = 0, x1 = 0, z1 = 0, step = 2;
  int w = 0, h = 0;
  std::vector<float> y; // the ground, by corner of the grid
  std::vector<vec2> wall, line, concrete, pitwall, island[3], pitback[2],
      poleIn, poleOut, poleLot;
  std::vector<vec2> room; // by station of line: how far to the right (wall) and
                          // to the left (inside) of it there is track
  std::vector<float> at, bend; // by station of line: metres from the first one,
                               // and how sharply it turns, 1/m
  float round = 0;             // length of the line
  static std::vector<vec2> pairs(const std::string &s);

  // Outlines read off a photograph by hand are never quite smooth, and a car
  // that slides along a wall would hit every corner of it head on.
  static void tidy(std::vector<vec2> &p, bool closed, int times);

  static float gap(const std::vector<vec2> &p, vec2 q);

  // How far to the left of an outline a place lies (against the way it runs: x
  // east, z south), the way there, and false beyond its ends.
  static bool beside(const std::vector<vec2> &p, bool closed, vec2 q, float &d,
                     vec2 &n);

  bool in(float x, float z) const;
  float grid(float x, float z, vec2 *slope = nullptr) const;

  static bool inside(const std::vector<vec2> &p, float x, float z);

  // The station of the line nearest to a place, metres along it from the start
  // and finish line, and how far to the left of it (inside) the place lies.
  float along(vec2 p, float *left = nullptr, int *hint = nullptr) const;

  // A place so far round and so far to the left of the line; way: where it goes
  // there.
  vec2 place(float s, float left = 0, vec2 *way = nullptr,
             float *k = nullptr) const;

  vec2 wide(float s) const;

  // Out of the text of the pack. land: the ground as the pack has it, met at
  // the rim of the box.
  template <class T, class F> void read(const T &say, F &&land) {
    const std::vector<vec2> b = pairs(say("oval_box"));
    const std::string h64 = say("oval_heights");
    if (b.size() != 2 || h64.empty())
      return;
    x0 = b[0].x, z0 = b[0].y, x1 = b[1].x, z1 = b[1].y,
    step = std::max(.5f, (float)atof(say("oval_step").c_str()));
    w = (int)roundf((x1 - x0) / step) + 1,
    h = (int)roundf((z1 - z0) / step) + 1;
    y.clear();
    uint32_t bits = 0;
    int got = 0, mm = 0;
    std::vector<uint8_t> raw;
    for (char c : h64) {
      const int v = c >= 'A' && c <= 'Z'   ? c - 'A'
                    : c >= 'a' && c <= 'z' ? c - 'a' + 26
                    : c >= '0' && c <= '9' ? c - '0' + 52
                    : c == '+'             ? 62
                    : c == '/'             ? 63
                                           : -1;
      if (v < 0)
        continue;
      bits = bits << 6 | (uint32_t)v;
      if ((got += 6) >= 8)
        raw.push_back((uint8_t)(bits >> (got -= 8)));
    }
    if (raw.size() < (size_t)w * h * 2)
      return;
    for (size_t i = 0; i < (size_t)w * h; i++)
      mm += (int16_t)(raw[i * 2] | raw[i * 2 + 1] << 8),
          y.push_back(mm * .001f);
    for (int j = 0; j < h; j++)
      for (int i = 0; i < w; i++) {
        const float d = std::min({i, j, w - 1 - i, h - 1 - j}) * step,
                    t = clampf(d / 12, 0, 1);
        if (t < 1)
          y[(size_t)j * w + i] =
              lerp(land(x0 + i * step, z0 + j * step), y[(size_t)j * w + i],
                   t * t * (3 - 2 * t));
      }
    wall = pairs(say("oval_wall")), line = pairs(say("oval_line")),
    room = pairs(say("oval_room")), concrete = pairs(say("oval_concrete")),
    pitwall = pairs(say("oval_pitwall"));
    for (int i = 0; i < 3; i++)
      island[i] = pairs(say(("oval_island" + std::to_string(i)).c_str()));
    for (int i = 0; i < 2; i++)
      pitback[i] = pairs(say(("oval_pitback" + std::to_string(i)).c_str()));
    poleIn = pairs(say("oval_pole_in")), poleOut = pairs(say("oval_pole_out")),
    poleLot = pairs(say("oval_pole_lot"));
    const int n = (int)line.size();
    if (n < 20 || room.size() != line.size() || wall.size() < 20 ||
        island[0].size() < 3 || island[1].size() < 3 || island[2].size() < 3)
      return;
    tidy(wall, true, 14), tidy(pitwall, false, 3);
    for (int i = 0; i < n; i++)
      room[i].x = gap(wall, line[i]) - 1.4f;
    float area =
        0; // the cars go against the clock as seen on the map: x east, z south
    for (int i = 0; i < n; i++)
      area += line[i].x * line[(i + 1) % n].y - line[(i + 1) % n].x * line[i].y;
    if (area > 0)
      std::reverse(line.begin(), line.end()),
          std::reverse(room.begin(), room.end());
    int first = 0; // begins at the start and finish line
    float bd = 1e9f;
    for (int i = 0; i < n; i++)
      if (const float d = fabsf(line[i].y - START.y) +
                          (line[i].x < START.x - 40 ? 1e6f : 0);
          d < bd)
        bd = d, first = i;
    std::rotate(line.begin(), line.begin() + first, line.end()),
        std::rotate(room.begin(), room.begin() + first, room.end());
    at.assign(1, 0);
    bend.assign(n, 0);
    for (int i = 0; i < n; i++) {
      const vec2 a = line[(i + n - 2) % n], b2 = line[i], c = line[(i + 2) % n],
                 u = b2 - a, v = c - b2;
      const float U = sqrtf(u.x * u.x + u.y * u.y),
                  V = sqrtf(v.x * v.x + v.y * v.y),
                  W = sqrtf((c.x - a.x) * (c.x - a.x) +
                            (c.y - a.y) * (c.y - a.y));
      bend[i] = std::max(0.f, 2 * (u.y * v.x - u.x * v.y) / (U * V * W));
      const vec2 e = line[(i + 1) % n] - b2;
      at.push_back(at.back() + sqrtf(e.x * e.x + e.y * e.y));
    }
    round = at.back(), at.pop_back();
    on = true;
  }
  static constexpr vec2 START{
      -13645,
      5905.6f}; // where the line across the track meets that of the cars
};
