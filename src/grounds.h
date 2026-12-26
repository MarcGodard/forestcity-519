// ---- where sports are played: places and sizes from OpenStreetMap. Built by kit_sports.inc, played on by sports.h and the sport_*.h files ----
struct Grounds {
  static bool here() { return gTown.on && gTown.file == "london-on"; }
  struct Rink {
    const char *name;
    float x, z, yaw, hl, hw, r;  // middle, way of the long side, half sizes, radius of the corners
    bool boards;
    mat4 X;
    float edge(vec2 p, vec2 *n = nullptr) const {  // metres to the outline, below 0 inside; n: outward
      const vec2 q{fabsf(p.x) - hl + r, fabsf(p.y) - hw + r}, o{std::max(q.x, 0.f), std::max(q.y, 0.f)};
      const float l = len(o);
      if (n) {
        const vec2 k = l > 1e-4f ? o * (1 / l) : q.x > q.y ? vec2{1, 0} : vec2{0, 1};
        *n = {k.x * sgn(p.x), k.y * sgn(p.y)};
      }
      return l + std::min(std::max(q.x, q.y), 0.f) - r;
    }
    std::vector<vec2> outline(int k = 7) const {  // from the middle of the right side on, towards +y
      std::vector<vec2> o;
      const vec2 c[] = {{hl - r, hw - r}, {-hl + r, hw - r}, {-hl + r, -hw + r}, {hl - r, -hw + r}};
      for (int q = 0; q < 4; q++)
        for (int i = 0; i <= k; i++) {
          const float a = (q + (float)i / k) * PI * .5f;
          o.push_back(c[q] + vec2{cosf(a), sinf(a)} * r);
        }
      return o;
    }
    float gate() const { return -hl * .35f; }  // x of the way in, on the side +y
  };
  static constexpr float GATE = 1.3f;  // half its width
  static const std::vector<Rink> &rinks() {
    static const std::vector<Rink> none;
    if (!here()) return none;  // before the rest: another city has no land to ask for its height
    static const std::vector<Rink> all = [] {
      std::vector<Rink> v = {{"King's outdoor rink", -713.6f, -3226.9f, 154.55f * PI / 180, 24.2f, 9.7f, 5, true}, {"the rink in Victoria Park", 50.05f, -600.6f, 70.19f * PI / 180, 18.2f, 15.0f, 5, false}};
      for (auto &r : v) {
        r.X = mAt({r.x, 0, r.z}, r.yaw);
        float y = -1e9f;
        for (float a = -1; a < 1.1f; a += .25f)
          for (float b = -1; b < 1.1f; b += .25f) {
            const vec3 p = xform(r.X, {a * r.hl, 0, b * r.hw});
            y = std::max(y, gTown.lift(p.x, p.z));
          }
        r.X.m[13] = y + CURB + .05f;
      }
      return v;
    }();
    return all;
  }
  // Basketball: middle, way of the long side in degrees, length, width, how many baskets. OpenStreetMap tells the number of some; where it does not, short courts have one.
  struct Court {
    float x, z, deg, l, w;
    int hoops;
    const char *park;
    static constexpr float IN = 1.5f, RIM = 3.05f;  // rim inside the end line, height
    mat4 end(int k) const {  // under the rim, x into the court, y 0 the ground
      const float a = deg * PI / 180 + (k ? PI : 0), d = l * .5f - IN;
      const vec3 p{x + cosf(a) * d, 0, z + sinf(a) * d};
      return mAt({p.x, gTown.lift(p.x, p.z) + CURB, p.z}, a + PI);
    }
  };
  static const std::vector<Court> &courts() {
    static const std::vector<Court> none, all = {
        {-9361.2f, 1280.1f, 121.2, 25.1f, 14.7f, 2, "Riverbend Park"}, {-8992.6f, 2600.3f, 124.4, 20.8f, 14.7f, 2, "Upperpoint Park"}, {-6828.7f, 2086.3f, 24.4, 18.5f, 12.1f, 2, ""},
        {-6190.9f, -4836.0f, 69.6, 29.5f, 14.0f, 2, "Foxfield District Park"}, {-6158.6f, -2836.9f, 162.7, 24.9f, 16.0f, 2, "Blackacres Park"}, {-4865.9f, 4001.9f, 171.6, 12.7f, 9.6f, 1, "Cresthaven Park"},
        {-4863.3f, -14.9f, 70.9, 26.0f, 16.0f, 2, "Huntington Park"}, {-4430.2f, -503.2f, 67, 12.5f, 8.8f, 1, "Beaverbrook Woods"}, {-4299.1f, -1179.1f, 155.7, 12.6f, 7.9f, 2, ""},
        {-3976.9f, -254.0f, 157.3, 22.0f, 16.0f, 2, "Capulet Park"}, {-3824.1f, -549.4f, 113.7, 17.0f, 12.8f, 2, ""}, {-3786.7f, 5627.0f, 160.1, 22.3f, 14.2f, 2, "Regiment Park"},
        {-3578.4f, -3796.0f, 53.2, 11.2f, 11.1f, 1, "Ambleside Park"}, {-3148.5f, -1287.2f, 162.5, 24.8f, 15.9f, 2, "Chesham Heights Park"}, {-2629.6f, 80.5f, 116.8, 21.8f, 16.0f, 2, "Sugarcreek Park"},
        {-2518.1f, -6309.6f, 157.2, 13.2f, 8.8f, 1, "Heron Haven Park"}, {-2293.1f, -1364.2f, 160.7, 23.1f, 13.6f, 2, ""}, {-1888.3f, -4169.4f, 163.7, 25.2f, 15.1f, 2, "Carriage Hill Park"},
        {-1886.2f, 8510.7f, 160.9, 27.8f, 14.5f, 2, ""}, {-1690.0f, -7183.0f, 74.7, 22.4f, 14.6f, 2, "Powell Park"}, {-1539.6f, 6504.6f, 80.4, 24.0f, 15.8f, 2, "Middleton Park"},
        {-1443.7f, 1763.9f, 89.7, 21.1f, 15.8f, 2, "Murray Park"}, {-1404.2f, 688.3f, 1.6, 21.7f, 15.5f, 2, "Evergreen Park"}, {-1362.7f, 5196.4f, 178.2, 21.7f, 15.6f, 2, "Westbury Park"},
        {-1348.2f, -1040.0f, 68.2, 34.2f, 15.7f, 2, "Kensington Park"}, {-1247.2f, -343.8f, 49.3, 24.9f, 14.7f, 2, "West Lions Park"}, {-1238.0f, -354.8f, 138.7, 13.6f, 13.1f, 1, "West Lions Park"},
        {-399.8f, 3767.0f, 23.7, 11.1f, 11.0f, 1, "Highland Woods"}, {-282.5f, -7591.8f, 161.1, 13.3f, 9.9f, 1, "Forest Hill Park"}, {-226.8f, 4254.4f, 116.5, 19.9f, 13.9f, 2, "Earl Nichols Park"},
        {-224.8f, -1963.7f, 160.7, 33.4f, 16.0f, 2, "Doidge Park"}, {131.7f, -1195.5f, 69.2, 9.7f, 9.4f, 1, "Piccadilly Park"}, {136.6f, -5464.0f, 158.6, 28.1f, 12.2f, 2, ""},
        {157.1f, -6164.4f, 153, 32.8f, 15.0f, 2, "Constitution Park"}, {198.8f, -1646.4f, 69.6, 33.0f, 14.8f, 2, ""}, {345.0f, -3350.5f, 88, 21.5f, 15.8f, 2, ""},
        {594.4f, 1052.4f, 161.1, 9.5f, 8.0f, 1, "Richard B. Harrison Park"}, {778.0f, -880.4f, 70.5, 18.3f, 7.7f, 2, ""}, {1144.2f, -2344.7f, 68.8, 21.9f, 12.0f, 2, "Carling Park"},
        {1150.2f, -2328.6f, 158.7, 11.8f, 9.5f, 1, "Carling Park"}, {1190.9f, -6274.6f, 54.5, 15.4f, 12.0f, 1, "Fanshawe Optimist Little League Park"}, {1250.1f, 3258.0f, 119, 14.2f, 13.5f, 1, ""},
        {1348.9f, 792.3f, 159.6, 26.0f, 15.0f, 2, "Meredith Park"}, {1375.4f, 5706.8f, 173.7, 26.0f, 15.0f, 2, "White Oaks Park"}, {1406.3f, -3696.7f, 88.9, 24.9f, 15.2f, 2, "Ed Blake Park"},
        {1645.7f, -1642.7f, 113.2, 27.4f, 16.0f, 2, "Carling Heights Optimist Community Park"}, {2134.6f, -6976.0f, 68.8, 28.9f, 16.0f, 2, ""}, {2171.3f, -3182.0f, 70, 22.3f, 14.4f, 2, "Huron Heights Park"},
        {2535.3f, -1530.9f, 113.1, 25.4f, 13.9f, 2, "Boyle Park"}, {2556.0f, -1532.0f, 24.3, 12.3f, 8.3f, 1, "Boyle Park"}, {2676.1f, -116.1f, 166, 19.4f, 14.0f, 2, "CNRA Park"},
        {2745.0f, 1931.3f, 171.2, 21.0f, 15.2f, 2, "Glen Cairn Park (East)"}, {2751.5f, -2172.7f, 73.1, 23.8f, 14.5f, 2, "Mornington Park"}, {3035.6f, -2838.6f, 101.4, 12.0f, 8.7f, 1, "Flanders Park"},
        {3251.5f, -3322.0f, 156.7, 24.0f, 16.0f, 2, ""}, {3395.9f, -3372.6f, 74.7, 23.9f, 16.0f, 2, ""}, {3486.3f, 4748.8f, 167.4, 18.3f, 14.4f, 2, ""},
        {3487.7f, 4594.2f, 74.3, 26.4f, 12.9f, 2, "Westminster Optimist Park"}, {3490.3f, 4766.8f, 167.4, 18.3f, 14.4f, 2, ""}, {3492.1f, -3113.8f, 25.6, 24.0f, 16.0f, 2, ""},
        {3498.9f, -4652.6f, 0, 12.4f, 8.2f, 1, "Huronview Park"}, {3572.7f, -4152.6f, 67.9, 28.0f, 13.3f, 2, "Stronach Park"}, {3802.1f, -3318.4f, 158.8, 16.8f, 13.2f, 2, ""},
        {3811.1f, -3296.0f, 68.6, 28.7f, 15.5f, 2, ""}, {4054.4f, 4633.9f, 106.5, 13.1f, 8.2f, 1, "Heritage Park"}, {4193.6f, 901.0f, 35.4, 25.3f, 15.8f, 2, "St. Julien Park"},
        {4513.5f, 1818.6f, 136.2, 12.8f, 10.2f, 1, "Naiomi-Almeida Park"}, {5262.4f, -4014.4f, 69, 35.0f, 14.1f, 2, "3M Anniversary Park"}, {5471.5f, -2897.1f, 27.6, 37.4f, 14.6f, 2, "Culver Park"},
        {5472.1f, -1495.6f, 23.2, 24.7f, 16.0f, 2, "East Lions Park"}, {5855.6f, 2726.5f, 157.7, 24.6f, 14.5f, 2, "Caroll Park"}, {6017.5f, -2632.7f, 158.8, 11.9f, 10.6f, 1, ""},
        {6668.1f, 938.8f, 143.9, 25.0f, 12.5f, 2, "River East Optimist Park"}, {8343.4f, -847.5f, 72.6, 12.6f, 11.6f, 1, "Grampian Woods"},
    };
    return here() ? all : none;
  }
  // Disc golf in Rivers Edge: the course is there, where its holes run is laid by eye through the trees of the map.
  struct Hole {
    float x0, z0, x1, z1;  // where one throws from, and the basket
    static vec3 up(float x, float z) { return {x, gTown.lift(x, z) + CURB, z}; }
    vec3 tee() const { return up(x0, z0); }
    vec3 basket() const { return up(x1, z1); }
  };
  static const std::vector<Hole> &holes() {
    static const std::vector<Hole> none, all = {
        {3885, 1108, 3862, 1190}, {3880, 1203, 3935, 1256}, {3927, 1272, 3862, 1289}, {3866, 1306, 3912, 1371}, {3926, 1352, 3956, 1291}, {3950, 1274, 3893, 1190},
    };
    return here() ? all : none;
  }
  // The hill on the municipal golf course where the land falls the most at once and runs out flat: 8.5 m down in 45. x down the hill, y and z in the world's own heights.
  struct Hill {
    float x, z, yaw, line;  // the top; line: metres to the two flags
    vec2 at(float s, float w) const { return {x + cosf(yaw) * s - sinf(yaw) * w, z + sinf(yaw) * s + cosf(yaw) * w}; }
    vec2 of(vec3 p) const {
      const float a = p.x - x, b = p.z - z;
      return {a * cosf(yaw) + b * sinf(yaw), -a * sinf(yaw) + b * cosf(yaw)};
    }
    // Somebody has built a jump across the middle: how high the snow lies there.
    static constexpr float J0 = 27, J1 = 30.4f, JH = .62f, JW = 1.7f;
    float heap(float s, float w) const { return s > J0 && s < J1 && fabsf(w) < JW ? JH * smooth(0, 1, (s - J0) / (J1 - J0)) : 0; }
  };
  static const Hill &hill() {
    static const Hill h{-4516, 1950, PI * .5f, 74};
    return h;
  }
  // The white halls of the University Tennis Centre, held up by air, three courts in each: measured on the city's aerial photo.
  struct Dome {
    vec2 c;           // middle
    float yaw, A, B;  // way of the long side, half sizes. The courts lie across it
    mat4 X;           // its floor
    static constexpr float H = 10.5f, P = 2.6f;
    float rho(vec2 q) const { return powf(powf(fabsf(q.x) / A, 6) + powf(fabsf(q.y) / B, 6), 1 / 6.f); }  // 0 in the middle, 1 where the skin meets the ground
    static float up(float r) { return H * sqrtf(std::max(0.f, 1 - powf(r, P))); }
    static float at(float y) { return powf(std::max(0.f, 1 - y * y / (H * H)), 1 / P); }  // and back
    float high(vec2 q) const { return up(rho(q)); }
  };
  // Ways in: from the parking lot into the north dome, and from there into the south one. X: out along x from the middle of the way, on the floor.
  struct Lock {
    mat4 X;
    float l;  // half its length
    bool front;
    static constexpr float W = 1.15f, H = 3;  // half its width; so high that the camera behind him does not take the lid for ground
  };
  static float domeFloor() { return gTown.lift(-1630.6f, -2544.4f) + CURB + .06f; }
  static const std::vector<Dome> &domes() {
    static const std::vector<Dome> none;
    if (!here()) return none;
    static const std::vector<Dome> all = [] {
      std::vector<Dome> v = {{{-1624.9f, -2562.4f}, 3.9f * PI / 180, 22.6f, 17.4f}, {{-1636.4f, -2526.4f}, 4.3f * PI / 180, 22.8f, 17.3f}};
      for (auto &d : v) d.X = mAt({d.c.x, domeFloor(), d.c.y}, d.yaw);
      return v;
    }();
    return all;
  }
  static const std::vector<Lock> &locks() {
    static const std::vector<Lock> none;
    if (domes().empty()) return none;
    static const std::vector<Lock> all = [] {
      const Dome &n = domes()[0];
      const vec3 a = xform(n.X, vec3{7, 0, -n.B - .9f});
      return std::vector<Lock>{{mAt(a, n.yaw - PI * .5f), 2.0f, true}, {mAt({-1630, domeFloor(), -2544.2f}, 4.1f * PI / 180 - PI * .5f), 2.3f, false}};
    }();
    return all;
  }
  static const Dome *domeAt(vec3 p, float more = 0) {
    for (auto &d : domes())
      if (fabsf(p.x - d.c.x) < 32 && fabsf(p.z - d.c.y) < 32 && d.rho(into(d.X, p)) < 1 + more && fabsf(p.y - d.X.m[13] - 5) < 6.5f) return &d;
    return nullptr;
  }
  static bool ice() { return gEnv.season == Env::WINTER && here(); }
  static vec2 into(const mat4 &X, vec3 p) {  // x and z in that frame
    const vec3 d = p - vec3{X.m[12], X.m[13], X.m[14]};
    return {dot(d, xdir(X, {1, 0, 0})), dot(d, xdir(X, {0, 0, 1}))};
  }
  static const Rink *rinkAt(vec3 p, float more = 0) {
    for (auto &r : rinks())
      if (fabsf(p.x - r.x) < 40 && fabsf(p.z - r.z) < 40 && r.edge(into(r.X, p)) < more && fabsf(p.y - r.X.m[13]) < 2) return &r;
    return nullptr;
  }
  static bool keepOff(vec2 p) {  // nothing the map planted stands here
    for (auto &r : rinks())
      if (fabsf(p.x - r.x) < 40 && fabsf(p.y - r.z) < 40 && r.edge(into(r.X, {p.x, 0, p.y})) < 1.2f) return true;
    if (here() && fabsf(p.x + 1630) < 40 && fabsf(p.y + 2544) < 45) {
      for (auto &d : domes())
        if (const float r = d.rho(into(d.X, {p.x, 0, p.y})); r > 1 && r < 1.05f) return true;
      for (auto &l : locks())
        if (const vec2 q = into(l.X, {p.x, 0, p.y}); fabsf(q.y) < 2 && q.x > 0 && q.x < l.l + (l.front ? 4 : 0)) return true;
    }
    if (here() && p.x > 3650 && p.x < 4050 && p.y > 850 && p.y < 1450)
      for (auto &h : holes())
        if (len(p - vec2{h.x0, h.z0}) < 3.2f || len(p - vec2{h.x1, h.z1}) < 2.2f) return true;
    if (here() && fabsf(p.x - hill().x) < 110 && fabsf(p.y - hill().z) < 110)
      if (const vec2 q = hill().of({p.x, 0, p.y}); q.x > -9 && q.x < 100 && fabsf(q.y) < 9) return true;
    return false;
  }
};
// Water lies level, so the land was made level for it before the first winter. Tennis courts too.
static void levelRinks(Town &t) {
  if (t.file != "london-on") return;
  struct Flat {
    float x, z, yaw, hl, hw;
  };
  static const Flat F[] = {{-713.6f, -3226.9f, 154.55f, 24.2f, 9.7f}, {50.05f, -600.6f, 70.19f, 18.2f, 15.0f}, {-1630.6f, -2544.4f, 4.1f, 29, 36}};  // the last: under both tennis domes
  for (auto &r : F) {
    const float a = r.yaw * PI / 180, c = cosf(a), s = sinf(a);
    std::vector<size_t> in;
    long sum = 0;
    for (size_t i = 0; i < t.hill.size(); i++) {
      const float x = t.x0 + (i % t.gx) * Town::G - r.x, z = t.z0 + (i / t.gx) * Town::G - r.z;
      if (fabsf(x * c + z * s) < r.hl + Town::G && fabsf(-x * s + z * c) < r.hw + Town::G) in.push_back(i), sum += t.hill[i];
    }
    if (in.empty()) continue;
    const int y = (int)(sum / (long)in.size());
    for (size_t i : in) t.deep[i] = (int16_t)(t.deep[i] + y - t.hill[i]), t.hill[i] = (int16_t)y;
  }
}
