// Shops, pickups, tapes, skate spots and races of a city pack: the lists of New York, seated on the pavements of the city that is loaded. Offsets from the
// start are kept, so what was round the corner there is round the corner here.
static bool townLot(vec3 c, float r) {  // open tarmac all round
  for (float z = -r; z <= r; z += 2)
    for (float x = -r; x <= r; x += 2)
      if (gTown.at(c.x + x, c.z + z) != TC_LOT) return false;
  return true;
}
static vec3 townLotNear(vec3 p, float r) {
  for (int k = 0; k < 6000; k++) {  // outwards in a spiral
    const float a = k * 2.399963f, d = 9 * sqrtf((float)k);
    const vec3 q{p.x + cosf(a) * d, 0, p.z + sinf(a) * d};
    if (gTown.rough(q.x, q.z) != TC_LOT || !townLot(q, r)) continue;
    bool stall = false;
    for (auto &w : gTown.stalls) {
      const vec2 l = vec2{q.x, q.z} - w.p;
      const float x = dot(l, w.u), y = dot(l, w.v);
      stall |= x > -3 && x < w.n * TownStalls::W + 3 && y > -2 && y < TownStalls::D + 2;
    }
    if (!stall) return gTown.up(q);
  }
  return pavement(p);
}
static void seatPlaces() {
  if (!gTown.on) return;
  const vec3 o = startAt() - vec3{-33, 0, -1}, far{MAP_X1 - 40, -500, MAP_Z1 - 40};
  auto on = [&](vec3 p, float up = .86f) { return pavement(flat(p) + flat(o)) + vec3{0, up, 0}; };
  for (auto &q : PICKS) q.p = on(q.p);
  float yaw = 0;
  STALL[0].p = pavement(flat(o) + STALL[0].p, &yaw);
  STALL[0].yaw = yaw + PI;
  int goods = 0;
  for (auto &q : PICKS)
    if (q.price && q.kind >= PU_BAT) q.p = STALL[0].p + qrot(qaxis({0, 1, 0}, -STALL[0].yaw), {0, .86f, -1.2f + .8f * goods++});
  for (int i = 0; i < SPRAY_N; i++) {
    static const vec3 at[] = {{-300, 0, -50}, {350, 0, 650}, {-1700, 0, 180}};
    SPRAY[i].p = townLotNear(flat(o) + at[i], 6);
    float s = 0;
    const int l = gMap.nearest(SPRAY[i].p, &s, {0, 0, 0}, false, 90);
    vec3 d{1, 0, 0};
    if (l >= 0) gMap.at(l, s, &d);
    SPRAY[i].yaw = atan2f(d.z, d.x);
  }
  SAFE.p = pavement(startAt() + vec3{54, 0, -10}, &yaw);
  SAFE.yaw = yaw + PI;
  WANTED.p = far;
  MOTORS.p = pavement(startAt() + vec3{-60, 0, 40}, &yaw);
  MOTORS.yaw = yaw + PI;
  AT_RIDE = pavement(MOTORS.p + vec3{cosf(yaw + PI / 2) * 11, 0, sinf(yaw + PI / 2) * 11}, &yaw) + vec3{0, 1, 0};
  YAW_RIDE = yaw + PI / 2;
  for (auto &t : TAPES) t = on(t, .9f);
  int k = 0;
  for (auto &q : RAMPS) {  // launch ramps stand on parking lots around the middle, each with a jump to its name
    const float a = k * .785f + .4f, R_ = 260 + 170.f * k;
    q.p = townLotNear(startAt() + vec3{cosf(a) * R_, 0, sinf(a) * R_}, 7);
    q.yaw = 0;
    k++;
  }
  static const char *lift[] = {"LOT NUMBER ONE", "NO PARKING", "PAY AND DISPLACE", "TWO HOUR LIMIT", "PERMIT HOLDERS ONLY", "TOW ZONE", "OVERFLOW", "COMPACT CARS ONLY"};
  for (int i = 0; i < JUMP_N; i++) {
    if (i < 8)
      JUMPS[i] = {lift[i], RAMPS[i].p + vec3{0, 2.5f, 0}, 9, RAMPS[i].yaw, 14, false};
    else
      JUMPS[i].p = far;
  }
  static std::deque<std::string> parks;  // each park has its name on its own plan, few have one on the map
  parks.clear();
  int used = 0;
  for (auto &t : gTown.thing)
    if (const TownLook &l = gTown.looks[t.look]; l.is("type", "skatepark") && used < SPOT_MAX - 1) {
      vec2 at{t.p.x, t.p.y};
      for (auto &q : gTown.poi)
        if (q.kind == 6 && len(q.p - at) < 60) at = q.p;
      const std::string name = l.has("map") ? l.get("map") : "SKATE PARK";
      if (l.has("map") && std::find(parks.begin(), parks.end(), name) != parks.end()) continue;  // one in two pieces
      parks.push_back(name);
      SPOTS[++used] = {parks.back().c_str(), gTown.up({at.x, 1, at.y}), 70, 60, 0, 0};
    }
  SPOT_N = std::max(8, used + 1);
  SPOTS[0].p = pavement(startAt() + vec3{12, 0, 14}) + vec3{0, .86f, 0};
  SPOTS[0].name = "THE SQUARE";
  for (int i = used + 1; i < SPOT_N && !gTown.district.empty(); i++) {
    const auto &d = gTown.district[(i * 3) % gTown.district.size()];
    SPOTS[i].p = pavement({d.p.x, 0, d.p.y}) + vec3{0, .86f, 0};
    SPOTS[i].name = gTown.text(d.name);
  }
  for (int i = 0; i < SPOT_N; i++) spotLevel(SPOTS[i]);
  static std::deque<std::string> names;
  const size_t nd = gTown.district.size();
  for (int i = 0; i < RACE_N && nd > 1; i++) {  // from one district to another by the quickest way
    const auto &a = gTown.district[(size_t)i % nd], &b = gTown.district[(size_t)(i * 5 + 3) % nd];
    const auto way = gMap.route({a.p.x, 0, a.p.y}, {b.p.x, 0, b.p.y});
    if (way.size() < 8) continue;
    std::vector<vec3> g;
    float s = 0, next = 60;
    for (size_t q = 1; q < way.size() && g.size() < 14; q++) {
      s += len(way[q] - way[q - 1]);
      if (s >= next) g.push_back(way[q] + vec3{0, 1, 0}), next = s + (i == 3 ? 110.f : 230.f);
    }
    if (g.size() < 3) continue;
    names.push_back(std::string(gTown.text(a.name)) + " DASH");
    RACES[i].name = names.back().c_str();
    RACES[i].gate = g;
    const vec3 d = norm(flat(g[1] - g[0]));
    RACES[i].yaw = atan2f(d.z, d.x);
  }
}
// Things of the city's file that have something to say to whoever comes near, once each time he comes.
static void greet(vec3 p) {
  struct Here {
    vec2 at;
    float r;
    const char *say;
    bool in;
  };
  static std::vector<Here> all = [] {
    std::vector<Here> o;
    for (auto &t : gTown.thing)
      if (const TownLook &k = gTown.looks[t.look]; k.has("say")) o.push_back({t.p, k.num("r", 30), k.get("say"), false});
    return o;
  }();
  for (Here &h : all) {
    const float d = len(vec2{p.x, p.z} - h.at);
    if (!h.in && d < h.r) h.in = true, gDash.hint(h.say, 8);
    if (h.in && d > h.r * 1.6f) h.in = false;
  }
}
