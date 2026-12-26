// A walk along every sidewalk and path and down every lane, for play.inc, inside struct Take. Nobody and nothing that moves is asked, only what stands there.
//   sidewalks=k,n  part k of n of the ways in $GRIDLOCK_WAYS (tools/city_walk.py look writes them, its table reads what comes out)
// Lines: stroll|kind|x|z|how bad|number of the way|words
static const char *strollName(const Solid &s, std::string &o) {
  static const char *const T[] = {"a wall or box", "a slope", "a ramp", "a round thing", "a block"};
  if (s.prop >= 0) {
    const Prop &p = ::W.props[s.prop];
    o = std::string(PROPS[p.kind].name) + (p.kind >= PR_FENCE && p.kind <= PR_FENCE_END ? p.kind == PR_FENCE + 2 ? " of chain link" : p.kind == PR_FENCE_END ? "" : " of boards" : p.kind == PR_FENCE3 ? " round a court" : "");
    for (char &c : o) c = (char)tolower(c);
    return o.c_str();
  }
  if (s.house >= 0) o = "building";
  else if (s.t == SOL_WEDGE && s.hz < .18f) o = "low wall";
  else o = T[s.t];
  return o.c_str();
}
static float high(long i, const std::vector<std::pair<const Solid *, long>> &by) {
  for (auto &q : by)
    if (q.second == i) return std::max(q.first->ya, q.first->yb);
  return 0;
}
static void stroll(int part, int parts) {
  static constexpr float STEP = .43f, R = .3f;  // what he climbs, and half of him, see World::collide()
  const char *path = getenv("GRIDLOCK_WAYS");
  FILE *f = path ? fopen(path, "rb") : nullptr;
  if (!f) return void(fprintf(stderr, "stroll: no GRIDLOCK_WAYS\n"));
  struct Pt {
    float way, x, z, ux, uz, half;
  };
  std::vector<Pt> all;
  fseek(f, 0, SEEK_END);
  all.resize(ftell(f) / sizeof(Pt));
  rewind(f);
  all.resize(fread(all.data(), sizeof(Pt), all.size(), f));
  fclose(f);
  struct Here {
    std::vector<Pt> walk;
    std::vector<std::array<float, 5>> lane;  // x, y, z, across it
    std::vector<uint8_t> link;
  };
  std::map<std::pair<int, int>, Here> at;
  for (auto &p : all) at[{gTown.ix(p.x), gTown.iz(p.z)}].walk.push_back(p);
  for (auto &l : gMap.lane) {
    if (l.road >= 0 && gTown.road[l.road].tunnel()) continue;
    for (float s = .5f; s < l.len; s += 1) {
      vec3 d;
      const vec3 p = gMap.at((int)(&l - gMap.lane.data()), s, &d);
      auto &h = at[{gTown.ix(p.x), gTown.iz(p.z)}];
      h.lane.push_back({p.x, p.y, p.z, -d.z, d.x}), h.link.push_back(l.link ? l.turn < 0 ? 2 : 1 : 0);
    }
  }
  const auto say = [](const char *kind, float x, float z, float v, int way, const char *words) { printf("stroll|%s|%.1f|%.1f|%.2f|%d|%s\n", kind, x, z, v, way, words); };
  int k = 0;
  size_t n = 0;
  const double t0 = now();
  for (auto &t : at) {
    if ((k++ * parts) / (int)at.size() != part) continue;  // neighbours go together: less to load
    const vec2 m{gTown.x0 + (t.first.first + .5f) * Town::T, gTown.z0 + (t.first.second + .5f) * Town::T};
    ::W.stream({m.x, gTown.lift(m.x, m.y), m.y}, {0, 0, 0}, true);
    std::vector<Traffic::Spot> cars_;
    for (int j = -1; j <= 1; j++)
      for (int i = -1; i <= 1; i++)
        if (t.first.first + i >= 0 && t.first.second + j >= 0 && t.first.first + i < gTown.nx && t.first.second + j < gTown.nz) traffic.homeCars(t.first.first + i, t.first.second + j, cars_);
    std::map<std::pair<int, long>, std::array<float, 5>> bar;  // one line for each thing on each way: the narrowest gap beside it, how wide the way is
    std::map<std::pair<int, long>, std::string> name;
    std::set<std::array<int, 3>> told;
    Pt was{-1};
    float y = 0;
    for (auto &p : t.second.walk) {
      n++;
      const bool on = was.way == p.way && fabsf(p.x - was.x) + fabsf(p.z - was.z) < 1.8f;
      const float land = gTown.lift(p.x, p.z);
      if (!on) y = ::W.ground(p.x, p.z, land + (p.half < 0 ? 12 : 1.2f)).y;  // the sidewalk of a street lies on the ramp up to its bridge
      else
        for (int i = 1; i <= 4; i++) {
          const float x = lerp(was.x, p.x, i / 4.f), z = lerp(was.z, p.z, i / 4.f), g = ::W.ground(x, z, y + STEP).y;
          if (const float real = gTown.height(x, z, y + 2); (g < y - STEP || real > y + STEP) && told.insert({(int)p.way, (int)floorf(x / 6), (int)floorf(z / 6)}).second)
            say(g < y - STEP ? "drop on the way" : "step too high", x, z, g < y - STEP ? y - g : real - y, (int)p.way, "");
          y = std::max(g, gTown.height(x, z, y + 2));
        }
      was = p;
      const vec2 o{-p.uz, p.ux};
      const float w = std::max(.3f, fabsf(p.half));
      std::vector<std::pair<const Solid *, long>> by;
      ::W.near(p.x, p.z, w + .4f, [&](int, const Solid &s) {
        if (std::max(s.ya, s.yb) > y + STEP && s.y0 < y + 1.75f && !::W.cone(s) && !(s.prop >= 0 && !PROPS[::W.props[s.prop].kind].solid)) by.push_back({&s, s.prop >= 0 ? s.prop : -1 - (long)(&s - ::W.sol.data())});
        return false;
      });
      const auto over = [&](float u) {  // which of them is in the way there
        const float x = p.x + o.x * u, z = p.z + o.y * u;
        for (auto &q : by) {
          float a, b;
          if (q.first->local(x, z, a, b, .05f) && q.first->top(clampf(a, -q.first->hx, q.first->hx)) > y + STEP) return q.second;
        }
        return 1L << 40;
      };
      const auto car = [&](float u) {
        const float x = p.x + o.x * u, z = p.z + o.y * u;
        for (auto &c : cars_) {
          const vec3 e = yawDir(c.yaw), h = VEH[c.kind].half;
          const float a = x - c.p.x, b = z - c.p.z;
          if (fabsf(a * e.x + b * e.z) < h.x && fabsf(-a * e.z + b * e.x) < h.z) return true;
        }
        return false;
      };
      float run = 0, best = 0;
      std::set<long> in;
      bool parked = false;
      for (float u = -w; u <= w + .001f; u += .1f) {
        long who = over(u);
        if (who == 1L << 40 && !cars_.empty() && car(u)) who = 1L << 41;
        if (who == 1L << 40) best = std::max(best, run += .1f);
        else run = 0, in.insert(who);
      }
      for (long i : in) {
        auto &q = bar[{(int)p.way, i}];
        if (q[3] == 0 || best < q[2]) q = {p.x, p.z, best, 2 * w, i == 1L << 41 ? 1.5f : high(i, by) - y};
        if (std::string &s = name[{(int)p.way, i}]; s.empty()) {
          if (i == 1L << 41) s = "parked car";
          else strollName(i >= 0 ? *std::find_if(by.begin(), by.end(), [&](auto &b) { return b.second == i; })->first : ::W.sol[-1 - i], s);
        }
      }
    }
    std::set<std::array<int, 4>> near_;  // a fence is many panels: one line for each 6 m of it
    for (auto &q : bar) {
      const auto &v = q.second;
      const std::string &s = name[q.first];
      const char *how = v[2] < 2 * R ? "shut by " : v[2] < .9f ? "narrow by " : nullptr;
      if (!how || !near_.insert({q.first.first, (int)floorf(v[0] / 6), (int)floorf(v[1] / 6), (int)std::hash<std::string>()(s)}).second) continue;
      char b[80];
      snprintf(b, sizeof b, "%.1f of %.1f m free, it is %.1f high", v[2], v[3], v[4]);
      say((how + s).c_str(), v[0], v[1], v[3] - v[2], q.first.first, b);
    }
    std::set<std::array<int, 3>> lanes, grazed;
    for (size_t i = 0; i < t.second.lane.size(); i++) {
      const auto &p = t.second.lane[i];
      n++;
      if (p[1] > gTown.lift(p[0], p[2]) + .5f) continue;  // on a bridge
      int hits = 0;
      TownClass on = TC_ROAD;
      for (float u : {-.8f, 0.f, .8f}) {
        const TownClass c = gTown.at(p[0] + p[3] * u, p[2] + p[4] * u);
        if (c == TC_GRASS || c == TC_PAVED || c == TC_WALK || c == TC_YARD || c == TC_PATH) hits += u == 0 ? 2 : 1, on = c;
      }
      if (!hits) continue;
      const std::array<int, 3> k{t.second.link[i], (int)floorf(p[0] / 8), (int)floorf(p[2] / 8)};
      if (hits < 2 ? grazed.insert(k).second : lanes.insert(k).second) {
        static const char *const N[] = {"in a lane", "across a junction", "in a left turn"}, *const C[] = {"road", "sidewalk", "grass", "lot", "water", "wood", "farm", "sand", "yard", "pitch", "deck", "path", "paving"};
        say((std::string(hits < 2 ? "curb brushed by a wheel " : "curb under a car ") + N[t.second.link[i]]).c_str(), p[0], p[2], hits, -1, C[on]);
      }
    }
  }
  printf("stroll: part %d of %d, %zu points, %.0f s\n", part, parts, n, now() - t0);
  fflush(stdout);
}
// walknet: what lies under the ways of people on foot, how many of them hang together, how many end in nothing. Every town street of the city.
static void walkNet() {
  const WalkNet &net = life.net;
  static const char *const C[] = {"road", "sidewalk", "grass", "lot", "water", "wood", "farm", "sand", "yard", "pitch", "deck", "path", "paving", "drive", "gravel", "bank", "sett", "soffit", "shoulder", "nothing"};
  double m[2][TC_N + 1] = {}, all[2] = {};
  std::vector<int> up(net.node.size()), out(net.node.size());
  for (size_t i = 0; i < up.size(); i++) up[i] = (int)i;
  const std::function<int(int)> top = [&](int i) { return up[i] == i ? i : up[i] = top(up[i]); };
  int shown = 0;
  for (auto &l : net.link) {
    out[l.a]++, up[top(l.a)] = top(l.b);
    const bool cross = l.kind == WalkNet::CROSS;
    const vec3 a = net.node[l.a].p, e = net.node[l.b].p - a;
    float road = 0;
    for (float s = .5f; s < l.len; s += 1) {
      const vec3 p = a + e * (s / l.len);
      const TownClass k = gTown.at(p.x, p.z);
      m[cross][std::min((int)k, (int)TC_N)]++, all[cross]++;
      road += !cross && (k == TC_ROAD || k == TC_SETT);
    }
    if (road > 8 && l.a < l.b && shown++ < 25) printf("walknet: %.0f m in the road at %.0f %.0f\n", road, a.x + e.x * .5f, a.z + e.z * .5f);
  }
  std::map<int, int> size;
  int ends = 0;
  for (size_t i = 0; i < up.size(); i++)
    if (out[i]) size[top((int)i)]++, ends += out[i] == 1;
  std::vector<int> v;
  for (auto &q : size) v.push_back(q.second);
  std::sort(v.rbegin(), v.rend());
  int small = 0;
  for (int q : v) small += q < 6;
  printf("walknet: %.0f km along streets, %.0f km across; %zu nodes, %d of them ends, %zu pieces that hang together, the largest %d nodes, %d under six\n", all[0] / 2000, all[1] / 2000, net.node.size(), ends, v.size(), v.empty() ? 0 : v[0], small);
  for (int c = 0; c < 2; c++) {
    printf("walknet: %s:", c ? "across" : "along");
    for (int k = 0; k <= TC_N; k++)
      if (m[c][k] > .002 * all[c]) printf(" %s %.1f%%", C[k], 100 * m[c][k] / all[c]);
    printf("\n");
  }
  fflush(stdout);
}
