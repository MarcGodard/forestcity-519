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
static void walkers(float radius) {
  const vec3 centre = flat(hero.p);
  const auto group = [](int kind) { return kind == WalkNet::PATH ? 1 : kind == WalkNet::CROSS ? 2 : 0; };
  float metres[3] = {};
  int people[4] = {}, seated = 0, pairs = 0, dogs = 0, jog = 0;
  std::set<int> used;
  life.net.near(centre, radius + 10, [&](int i) {
    if (!used.insert(i).second) return;
    const auto &l = life.at(i);
    const vec3 e = flat(l.p) - centre, d = flat(l.d);
    const float speed = len(d);
    if (speed < .001f) return;
    const float along = -dot(e, d) / speed, h2 = radius * radius - dot(e, e) + along * along;
    if (h2 <= 0) return;
    const float h = sqrtf(h2);
    metres[group(l.kind)] += std::max(0.f, std::min(speed * l.len, along + h) - std::max(0.f, along - h));
  });
  for (auto &n : life.folk())
    if (n.on && len(flat(n.p) - centre) <= radius) {
      seated += n.mode == Life::M_SIT;
      if (n.link < 0 || n.site >= 0 || n.post >= 0 || n.mall || n.puppet) people[3]++;
      else {
        people[group(life.at(n.link).kind)]++;
        pairs += n.mate >= 0 && !n.lead;
        dogs += !!(n.kit & KT_DOG);
        jog += n.jog;
      }
    }
  for (auto &f : life.fig)
    if (f.link >= 0 && len(flat(life.spot(life.at(f.link), f.s, f.lat)) - centre) <= radius) {
      people[group(life.at(f.link).kind)]++;
      pairs += f.mate >= 0;
      dogs += !!(f.kit & KT_DOG);
      jog += !!(f.kit & Life::FG_JOG);
    }
  int ahead = 0;  // of those on his way: what is left of the crowd in front of somebody who drives
  const auto front = [&](vec3 p) { const vec3 d = flat(p - hero.p); ahead += len(d) > 20 && len(d) < 140 && dot(norm(d), flat(hero.look)) > .94f; };
  for (auto &n : life.folk()) if (n.on) front(n.p);
  for (auto &f : life.fig) if (f.link >= 0) front(life.spot(life.at(f.link), f.s, f.lat));
  int riding = 0;
  for (const auto &a : traffic.ag)
    if (a.on && a.path >= 0 && len(flat(a.p) - centre) <= radius) riding++;
  fprintf(stderr, "walkers: %.0f %.0f hour %.2f radius %.0f sidewalk %d/%.0fm path %d/%.0fm crossing %d/%.0fm other %d seated %d pairs %d dogs %d jogging %d cycling %d ahead %d\n",
          centre.x, centre.z, gEnv.hour, radius, people[0], metres[0], people[1], metres[1], people[2], metres[2], people[3], seated, pairs, dogs, jog, riding, ahead);
}
// walknet: what lies under the ways of people on foot, how many of them hang together, how many end in nothing. Every town street of the city.
static void walkNet() {
  const WalkNet &net = life.net;
  static const char *const C[] = {"road", "sidewalk", "grass", "lot", "water", "wood", "farm", "sand", "yard", "pitch", "deck", "path", "paving", "drive", "gravel", "bank", "sett", "soffit", "shoulder", "nothing"};
  Town::Glance few;
  double m[3][TC_N + 1] = {}, all[3] = {};
  std::vector<int> up(net.node.size()), out(net.node.size());
  for (size_t i = 0; i < up.size(); i++) up[i] = (int)i;
  const std::function<int(int)> top = [&](int i) { return up[i] == i ? i : up[i] = top(up[i]); };
  int shown = 0;
  for (auto &l : net.link) {
    out[l.a]++, up[top(l.a)] = top(l.b);
    const int way = l.kind == WalkNet::CROSS ? 1 : l.kind == WalkNet::PATH ? 2 : 0;
    const vec3 a = net.node[l.a].p, e = net.node[l.b].p - a;
    float road = 0;
    for (float s = .5f; s < l.len; s += 1) {
      const vec3 p = a + e * (s / l.len);
      const TownClass k = gTown.at(p.x, p.z);
      m[way][std::min((int)k, (int)TC_N)]++, all[way]++;
      road += way != 1 && (k == TC_ROAD || k == TC_SETT);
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
  printf("walknet: %.0f km along streets, %.0f km across, %.0f km on paths; %zu nodes, %d of them ends, %zu pieces that hang together, the largest %d nodes, %d under six\n", all[0] / 2000, all[1] / 2000, all[2] / 2000, net.node.size(), ends, v.size(), v.empty() ? 0 : v[0], small);
  for (int c = 0; c < 3; c++) {
    printf("walknet: %s:", c == 2 ? "paths" : c ? "across" : "along");
    for (int k = 0; k <= TC_N; k++)
      if (m[c][k] > .002 * all[c]) printf(" %s %.1f%%", C[k], 100 * m[c][k] / all[c]);
    printf("\n");
  }
  fflush(stdout);
}

// Keep the same reaches as bridge=n. A pier can stop him without lifting him.
static void swimAcross(int k, vec3 m, vec3 o, float up) {
  ::W.stream(m, {0, 0, 0}, true);
  Input in;
  in.down[K_UP] = true;
  bool stuck = false;
  for (float offset : {0.f, 5.f, -5.f}) for (float reach : {14.f, 21.f}) for (int side : {0, 1}) {
    if (offset && (!stuck || reach > 14)) continue;
    const vec3 d = side ? -o : o, a = m - d * reach + vec3{-o.z, 0, o.x} * offset;
    if (!gTown.wet(a.x, a.z)) continue;
    player.toFoot(a, atan2f(d.z, d.x));
    hero.p.y = gTown.waterAt(a.x, a.z) - 1.27f;
    player.swim0();
    hero.look = d;
    player.clock = 0;
    for (int t = 0; t < (reach + 4) / DT && hero.mode == PM_SWIM && player.act == Player::A_MOVE && dot(hero.p - a, d) < 2 * reach; t++) {
      player.clock += DT;
      player.swimming(in, DT);
    }
    const float progress = dot(hero.p - a, d);
    const bool climbs = player.act == Player::A_CLIMB || player.act == Player::A_FENCE || player.act == Player::A_VAULT;
    const vec3 p = climbs ? player.lg.land : hero.p;
    const float water = gTown.waterAt(p.x, p.z);
    if (!offset && !climbs && hero.mode == PM_SWIM && progress < 2 * reach) stuck = true;
    fprintf(stderr, "%s: %d/%d/%.0f %.1f %.1f deck %.2f from %.1f %.1f %s after %.2f at %.2f %.2f height %.2f bed %.2f wet %d\n",
            offset ? "besidePier" : "passage", k, side, reach, m.x, m.z, up, a.x, a.z, climbs ? "climbs" : hero.mode != PM_SWIM ? "stands" : progress < 2 * reach ? "blocked" : "through",
            progress, p.x, p.z, p.y - water, ::W.ground(p.x, p.z, water + .3f).y - water, (int)gTown.wet(p.x, p.z));
  }
}

// Sweep every starting phase of a step. Measure motion relative to the walker.
static void knees() {
  if (!recordedWalk.on) {
    fprintf(stderr, "knees: no recordings\n");
    return;
  }
  const float changes[][3] = {{1.4f, 1.4f, 0}, {4, 4, 0}, {0, 1.4f, 5}, {1.4f, 0, 5}, {1.4f, 4, 8}, {4, 0, 8}, {1.4f, 0, 90}, {4, 1.4f, 90}, {1.4f, 4, 90}, {4, 0, 90}, {0, 4, 90}, {5.5f, 5.5f, 0}};
  for (auto &change : changes) {
    Rng r(317);
    const float dt = 1.f / 60;
    int jumps = 0, raw = 0, total = 0;
    float most = 0, where = 0, pace = 0, ankle = 0, pelvis = 0, prior = 0, leg = 0, shoe = 0, lift = 0;
    for (int id = 0; id < 16; id++) {
      const Look l = citizenLook(r);
      for (int step = 0; step < 40; step++) {
        NpcS n{};
        n.id = id;
        n.phase = TAU * step / 40;
        Footwork feet;
        Skel was{}, before{};
        float v = change[0];
        for (int t = 0; t <= 64; t++) {
          if (t > 12) v += clampf(change[1] - v, -dt * change[2], dt * change[2]);
          if (!n.speed && v > 0 && t) n.phase = TAU * ((id % 5) & 1 ? .17f : .67f);
          n.speed = v;
          n.phase += v * dt * TAU / cycleOf(l, v);
          const vec3 d = yawDir(n.yaw) * (v * dt);
          n.p += d;
          NpcS sample = feet.stride(n,t*dt);
          Skel clip = walkSkel(n.p, n.yaw, n.phase, sample.speed, 0, 0, false, l, id), k = clip;
          feet.fit(k, n, l, t * dt);
          if (t > 12)
            for (int h : {(int)J_HIPL, (int)J_HIPR}) {
              float dist = len(k.j[h + 1] - was.j[h + 1] - d);
              float plain = len(clip.j[h + 1] - before.j[h + 1] - d);
              total++, jumps += dist > .10f, raw += plain > .10f;
              leg = std::max(leg, fabsf(len(k.j[h + 1] - k.j[h]) - THIGH * l.scale));
              leg = std::max(leg, fabsf(len(k.j[h + 2] - k.j[h + 1]) - SHIN * l.scale));
              shoe = std::max(shoe, len(k.j[h + 2] - was.j[h + 2] - d));
              lift = std::max(lift, k.j[J_PELVIS].y - clip.j[J_PELVIS].y);
              if (dist <= most) continue;
              most = dist, where = fmodf(n.phase / TAU + (h == J_HIPL ? .5f : 0), 1.f), pace = v, prior = plain;
              ankle = len(k.j[h + 2] - was.j[h + 2] - d), pelvis = len(k.j[h] - was.j[h] - d);
            }
          was = k, before = clip;
        }
      }
    }
    fprintf(stderr, "knees: %.1f to %.1f at %.1f, %d over 10 cm in %d, %d before foot placement. Worst %.3f phase %.2f speed %.2f raw %.3f ankle %.3f hip %.3f length error %.4f peak ankle %.3f rise %.3f\n",
            change[0], change[1], change[2], jumps, total, raw, most, where, pace, prior, ankle, pelvis, leg, shoe, lift);
  }
}

// A front drive may lead to a space instead of a garage. Count those that actually touch a wall.
// Whatever stands on the asphalt: poles, lamps, signs, signals, hydrants. in: metres from there to the nearest kerb.
static void postsOnRoad() {
  static const char *const N[] = {"lamp", "posttop", "hydrant", "pole", "polelamp", "stop", "yield", "mail", "rack", "bench", "trash", "phone", "lamp2", "board", "board2", "lotlight"};
  std::map<std::string, std::array<int, 3>> sum;
  const auto look = [&](const std::string &what, vec2 p) {
    auto &k = sum[what];
    k[0]++;
    const auto road = [](vec2 q) { const TownClass c = gTown.at(q.x, q.y); return c == TC_ROAD || c == TC_SETT; };
    if (!road(p)) return;
    float in = 4;
    for (float r = .15f; r < 4 && in > 3.9f; r += .15f)
      for (int i = 0; i < 16; i++)
        if (!road(p + vec2{cosf(i * TAU / 16), sinf(i * TAU / 16)} * r)) {
          in = r;
          break;
        }
    k[1]++, k[2] += in > .4f;
    std::string name, cross;
    float best = 1e9f, next = 1e9f;
    for (int id : gTown.roadsIn[(size_t)gTown.iz(p.y) * gTown.nx + gTown.ix(p.x)]) {
      const TownRoad &r = gTown.road[id];
      const float d = Kit::offRoad(r, p);
      const std::string n = gTown.text(r.name);
      if (d < best) {
        if (n != name) next = best, cross = name;
        best = d, name = n;
      } else if (d < next && n != name) next = d, cross = n;
    }
    fprintf(stderr, "onroad: %s %.1f %.1f in %.2f %s, %.1f off its middle, %s at %.1f\n", what.c_str(), p.x, p.y, in, name.c_str(), best, cross.c_str(), next);
  };
  Kit kit;
  for (int j = 0; j < gTown.nz; j++)
    for (int i = 0; i < gTown.nx; i++) {
      Town::Glance glance;
      const TownTile &t = gTown.get(i, j);
      for (auto &q : t.fixed)
        if (q.kind < TownTile::FX_N && q.kind != TownTile::FX_LOTLIGHT) look(N[q.kind], q.p);
        else if (q.kind >= TownTile::FX_SIGN && q.kind <= TownTile::FX_SIGN_END) look("sign", q.p);
      Kit posts;
      posts.townSignposts(t, gTown.roadsIn[(size_t)j * gTown.nx + i]);
      for (auto &q : posts.props) look("signpost", {q.p.x, q.p.z});
    }
  for (int n = 0; n < (int)gTown.node.size(); n++)
    for (auto &c : Kit::townPosts(n)) look("signal", {c.p.x, c.p.z});
  for (auto &q : sum) fprintf(stderr, "onroad SUM %-9s %6d, %4d on the asphalt, %4d of them over .4 m from the kerb\n", q.first.c_str(), q.second[0], q.second[1], q.second[2]);
}
static void driveEnds() {
  int plans = 0, drives = 0, gates = 0, steep = 0, wall = 0, small = 0, shortGate = 0, lawn = 0;
  int units = 0, turf = 0, paved = 0, sunk[10] = {}, shown[5] = {};  // sunk: doors by the ground before them, -.5 to .5 m against the floor of the house
  for (int j = 0; j < gTown.nz; j++)
    for (int i = 0; i < gTown.nx; i++) {
      Town::Glance glance;
      for (auto &h : gTown.get(i, j).house) {
        const auto &b = h.plan;
        if (!b.style || h.y0 > 0) continue;
        // A row has one entrance per unit, even if it has no single drive in the plan.
        if (gTown.homely[b.style - 1].num("unit_garage", 0) > 0) {
          const vec2 home = h.p[(h.main + 1) % h.p.size()], u = norm(h.p[h.main] - home), face{-u.y, u.x};
          for (int e = 0; e < (int)h.p.size(); e++) {
            const vec2 a = h.p[(e + 1) % h.p.size()], edge = h.p[e] - a;
            const float w = len(edge);
            const int n = Kit::homeUnits(h, w);
            if (!n || w / n <= 5.4f || h.top(e) <= 4) continue;
            const vec2 d = edge * (1 / w), out{-d.y, d.x};
            if (e != b.door && (dot(face, out) <= .75f || dot(a + edge * .5f - home, face) <= (b.box[0].z0 + b.box[0].z1) * .5f - 1)) continue;
            for (int k = 0; k < n; k++) {
              const vec2 p = a + d * (k * w / n + (k & 1 ? 1.65f : w / n - 1.65f)) + out * .3f;
              if (fabsf(gTown.lift(p.x, p.y) - h.base) >= .45f) continue;
              units++;
              paved += Kit::homeUnitDrive(p - out * .3f, out);
              for (float t : {.3f, 1.f, 2.f, 3.f}) {
                const vec2 q = p + out * t;
                const TownClass ground = gTown.at(q.x, q.y);
                if (ground != TC_GRASS && ground != TC_YARD && ground != TC_WOOD) continue;
                if (++turf <= 12) fprintf(stderr, "rowgate: %.2f %.2f out %.3f %.3f bare at %.1f\n", p.x, p.y, out.x, out.y, t + .3f);
                break;
              }
            }
          }
        }
        if (h.kind != TB_HOUSE || b.driveHalf <= 0) continue;
        plans++;
        const bool garage = b.gate >= 0 && b.gate < (int)h.p.size();
        bool level = false;
        if (garage) {
          const vec2 a = h.p[(b.gate + 1) % h.p.size()], f = norm(h.p[b.gate] - a);
          const vec2 p = a + f * (b.gx + .5f * b.gw) + vec2{-f.y, f.x} * .3f;
          level = fabsf(gTown.lift(p.x, p.y) - h.base) < .5f;
          gates++, steep += !level;
          if (const float up = gTown.lift(p.x, p.y) - h.base; level) sunk[std::min(9, std::max(0, (int)((up + .5f) * 10)))]++, shown[std::min(4, std::max(0, (int)((up + .5f) * 5)))]++ < 3 ? fprintf(stderr, "gatefoot: %.1f %.1f out %.3f %.3f ground %.2f base %.2f\n", p.x, p.y, -f.y, f.x, up, h.base) : 0;
          const vec2 out{-f.y, f.x};
          for (float t : {.3f, 1.f, 2.f, 3.f}) {
            const vec2 q = p + out * t;
            const TownClass k = gTown.at(q.x, q.y);
            if (k != TC_GRASS && k != TC_YARD && k != TC_WOOD) continue;
            if (++lawn <= 30) fprintf(stderr, "gate: %.2f %.2f out %.3f %.3f bare at %.1f\n", p.x, p.y, out.x, out.y, t + .3f);
            break;
          }
        }
        Kit::Drive d;
        if (!Kit::houseDrive(h, d)) {
          shortGate += garage;
          continue;
        }
        drives++;
        if (level) continue;
        const float end = d.from > 0 ? 0 : d.from;
        if (!Kit::inWalls(d.at(end, 0), d.out, {.45f, .9f}, h.p)) continue;
        const vec2 p = d.at(end, 0);
        const bool tight = d.to - d.from < 5 || d.half < 1.2f;
        wall++, small += tight;
        if (wall <= 30 || (tight && small <= 25) || (garage && steep < 15))
          fprintf(stderr, "drive: %.2f %.2f out %.3f %.3f room %.2f x %.2f year %d%s\n", p.x, p.y, d.out.x, d.out.y, d.to - d.from, d.half * 2, b.year, garage ? " steep garage" : "");
      }
    }
  fprintf(stderr, "rowgate: %d of %d townhouse garage approaches over grass, %d with driveways\n", turf, units, paved);
  fprintf(stderr, "gate: %d of %d garage approaches over grass\n", lawn, gates);
  fprintf(stderr, "gatefoot: doors by the ground from -.5 to .5 m:");
  for (int k : sunk) fprintf(stderr, " %d", k);
  fprintf(stderr, "\n");
  fprintf(stderr, "drive: %d planned, %d found, %d garages (%d steep, %d drive not found), %d against a wall, %d of those under 5 by 2.4 m\n", plans, drives, gates, steep, shortGate, wall, small);
}

// Centre lines and actual paint after clipping, for tools/city_lane_check.py.
static void lanePaint() {
  const char *dir = getenv("GRIDLOCK_SAVES");
  if (!dir) return;
  FILE *out = fopen((std::string(dir) + "/lanes.txt").c_str(), "w");
  if (!out) return;
  std::vector<bool> used(gTown.road.size());
  for (int i = 0; i < (int)used.size(); i++) {
    const auto &r = gTown.road[i];
    if (!r.line) continue;
    const auto &l = *r.line;
    fprintf(out, "E %d %d %d %.3f %.3f %.3f %.3f %.3f %.3f %d %d\n", i, l.next[0], l.next[1], l.bare[0], l.bare[1], l.stop[0].back, l.stop[1].back, gMap.node[r.n0].rx, gMap.node[r.n1].rx, l.on[0], l.on[1]);
    if (r.bike[0].kind || r.bike[1].kind || r.arrows[0].find('B') != std::string::npos || r.arrows[1].find('B') != std::string::npos)
      fprintf(out, "D %d %.3f %d %d %.3f %.3f %d %d %s %s\n", i, r.hw, r.fwd, r.back, r.mid, r.laneW(std::max(r.fwd, r.back)), l.cycle[0], l.cycle[1], r.arrows[0].c_str(), r.arrows[1].c_str());
    if (r.bike[0].kind || r.bike[1].kind) {
      fprintf(out, "A %d", i);
      for (size_t k = 0; k < l.s.size(); k++) {
        float space = 100;
        if (r.back) space = l.way[0][0][k] - l.way[1][0][k];
        for (int d : {0, 1})
          for (size_t j = 1; j < l.way[d].size(); j++)
            space = std::min(space, (d ? -1 : 1) * (l.way[d][j][k] - l.way[d][j - 1][k]));
        fprintf(out, " %.3f", space);
      }
      fputc('\n', out);
    }
    const auto lane = [&](int side, int kind, auto section) {
      used[i] = true;
      fprintf(out, "L %d %d %d", i, side, kind);
      for (size_t k = 0; k < l.s.size(); k++) {
        fprintf(out, " %.4f %.4f %.4f %.6f %.6f", l.s[k], l.c[k].x, l.c[k].z, l.n[k].x, l.n[k].z);
        section(k);
      }
      fputc('\n', out);
    };
    for (int d : {0, 1}) {
      const auto &b = r.bike[d];
      if (b.kind && !l.rim[d].empty()) lane(d, b.kind + 8 * b.green, [&](size_t k) {
        fprintf(out, " %.4f %.4f %.4f", l.rim[d][k] + (d ? -1 : 1) * (l.separation(d, k) + l.ride[d][k] * .5f), l.ride[d][k], l.separation(d, k));
      });
      if (b.kind && !l.rim[d].empty()) {
        const auto &way = d && !r.back ? l.way[0].front() : l.way[d][l.way[d].size() - 1 - r.outside(d)];
        if (r.outside(d)) {
          fprintf(out, "O %d %d", i, d);
          for (size_t k = 0; k < l.s.size(); k++) fprintf(out, " %.3f", (l.way[d].back()[k] - l.rim[d][k]) * (d ? -1 : 1) - l.ride[d][k] - l.separation(d, k));
          fprintf(out, "\n");
        }
        fprintf(out, "F %d %d", i, d);
        for (size_t k = 0; k < l.s.size(); k++) fprintf(out, " %.3f", (l.rim[d][k] - way[k]) * (d ? -1 : 1));
        fputc('\n', out);
      }
      const auto &c = l.cut[d];
      for (size_t j = 0; j + 1 < c.size(); j++)
        if (busLane(r, d, j)) {
          const int side = !r.back && !j ? (r.medianBus ? 2 : 1) : d;
          const auto &row = londonBus[r.transit[d]];
          const auto &span = j ? row.curb : row.median;
          for (auto run : span) {
            if (!run.end) break;
            fprintf(out, "V %d %d %d %d\n", i, side, run.start, run.end);
          }
          lane(side, 0, [&](size_t k) {
            fprintf(out, " %.4f %.4f 0", (c[j][k] + c[j + 1][k]) * .5f, clampf(fabsf(c[j][k] - c[j + 1][k]) - .18f, 0, 3.6f));
          });
        }
    }
  }
  for (const auto &l : gMap.lane) {
    if (l.link) continue;
    for (int k : l.next)
      if (!gMap.lane[k].next.empty() && gMap.lane[gMap.lane[k].next[0]].red) fprintf(out, "R %d entry\n", l.road);
    if (!l.red) continue;
    fprintf(out, "R %d reserved", l.road);
    for (int k : l.next) fprintf(out, " %s", gMap.lane[k].turn == 1 ? "right" : "other");
    fputc('\n', out);
  }
  for (int j = 0; j < gTown.nz; j++)
    for (int i = 0; i < gTown.nx; i++) {
      Town::Glance glance;
      const auto &ids = gTown.roadsIn[(size_t)j * gTown.nx + i];
      if (std::none_of(ids.begin(), ids.end(), [&](int id) { return used[id]; })) continue;
      const auto &t = gTown.get(i, j);
      for (const auto &q : gTown.rampsAt(t.x0 + 1, t.z0 + 1)) {
        const vec2 p = (q.a + q.b) * .5f;
        if (q.ride && p.x >= t.x0 && p.y >= t.z0 && p.x < t.x0 + Town::T && p.y < t.z0 + Town::T)
          fprintf(out, "W %d %.3f %.3f %.3f %.3f\n", q.ride, q.a.x, q.a.y, q.b.x, q.b.y);
      }
      for (int id : ids) {
        if (!used[id]) continue;
        Kit kit;
        kit.townRoad(t, gTown.road[id], true);
        for (const auto &p : kit.props)
          if (p.kind == PR_FLEX) fprintf(out, "P %d %.4f %.4f\n", id, p.p.x, p.p.z);
        const auto &m = kit.mesh;
        for (size_t n = 0; n < m.i.size(); n += 3) {
          const auto &v = m.v[m.i[n]];
          if (v.m[0] != M_PAINT) continue;
          const char *ink = v.c[1] > v.c[0] ? "green" : v.c[0] > v.c[1] * 2 ? "red" : v.c[0] == v.c[1] ? "white" : "yellow";
          const auto &b = m.v[m.i[n + 1]].p, &c = m.v[m.i[n + 2]].p;
          fprintf(out, "T %d %s %.4f %.4f %.4f %.4f %.4f %.4f\n", id, ink, v.p.x, v.p.z, b.x, b.z, c.x, c.z);
        }
      }
      Kit k;
      k.townRoads(t, ids, true);
      size_t bytes = 0;
      if ((i + 7 * j) % 19 == 0 || (fabsf(t.x0 + 128) < 500 && fabsf(t.z0 + 128) < 500)) {
        Kit sample;
        sample.townTile(i, j, true);
        for (auto m : {&sample.mesh, &sample.walls, &sample.overhead, &sample.glass}) bytes += m->v.size() * sizeof(Vtx) + m->i.size() * sizeof(uint32_t);
      }
      fprintf(out, "C %d %zu %zu %zu %zu\n", j * gTown.nx + i, k.mesh.v.size(), k.mesh.i.size(), k.props.size(), bytes);
    }
  fclose(out);
}

static void carLots() {
  const char *dir = getenv("GRIDLOCK_SAVES");
  if (!dir) return;
  FILE *out = fopen((std::string(dir) + "/lots.txt").c_str(), "w");
  if (!out) return;
  int count = 0;
  for (int j = 0; j < gTown.nz; j++)
    for (int i = 0; i < gTown.nx; i++) {
      Town::Glance glance;
      const auto &t = gTown.get(i, j);
      for (const auto &f : t.fixed)
        if (f.kind == TownTile::FX_LOTLIGHT) fprintf(out, "PILLAR %.3f %.3f\n", f.p.x, f.p.y);
      for (const auto &h : t.house)
        for (const auto &s : h.shop) {
          if (s.sells != 'x' || s.wall >= (int)h.p.size()) continue;
          const vec2 a = h.p[s.wall], b = h.p[(s.wall + 1) % h.p.size()], x = a + (b - a) * s.x;
          fprintf(out, "D %d %d %d %.2f %.2f", i, j, s.name, x.x, x.y);
          for (auto v : h.p) fprintf(out, " %.2f %.2f", v.x, v.y);
          fputc('\n', out);
          count++;
        }
    }
  for (const auto &r : gTown.stalls)
    fprintf(out, "R %.3f %.3f %.6f %.6f %.6f %.6f %d %d\n", r.p.x, r.p.y, r.u.x, r.u.y, r.v.x, r.v.y, r.n, r.blue);
  for (const auto &s : traffic.spot)
    if (!s.home) fprintf(out, "P %u %.3f %.3f %.5f %d %d %d %d\n", s.id, s.p.x, s.p.z, s.yaw, s.kind, s.lot, s.kerb, s.locked);
  for (const auto &s : traffic.spot)
    if (s.display == 1) fprintf(out, "S %u %.3f %.3f %.3f %.5f %d %d %d %d %d %.3f %.3f %.3f %d %.3f %.3f\n", s.id, s.p.x, s.p.y, s.p.z, s.yaw, s.kind, s.locked, traffic.wanted(s), s.in, s.car, s.col.x, s.col.y, s.col.z, (int)gTown.at(s.p.x, s.p.z), s.kind < 0 ? 0 : VEH[s.kind].half.x, s.kind < 0 ? 0 : VEH[s.kind].half.z);
  fprintf(stderr, "lots: %d dealers, %zu rows, %zu spots\n", count, gTown.stalls.size(), traffic.spot.size());
  fclose(out);
}

static void dealerTest(int step) {
  static int index[2], car[2], count;
  if (step == 1) {
    std::vector<std::pair<float, int>> near;
    for (int i : traffic.near_) {
      const auto &k = traffic.spot[i];
      if (k.display && k.car >= 0) near.push_back({len(flat(hero.p - k.p)), i});
    }
    std::sort(near.begin(), near.end());
    count = std::min(2, (int)near.size());
    for (int j = 0; j < count; j++) index[j] = near[j].second;
  }
  int ok = 0;
  for (int j = 0; j < count; j++) {
    auto &k = traffic.spot[index[j]];
    if (step == 1) {
      car[j] = k.car;
      auto &v = cars.v[k.car];
      ok += v.locked && v.gen == k.id;
      if (j == 0) v.stolen = true;
      else v.wrecked = true, v.health = 0;
    } else if (step == 2) {
      ok += k.car < 0 && gTime - k.gone < 900;
      if (cars.v[car[j]].gen == k.id) cars.remove(car[j]);
      k.gone = gTime - 901;
    } else
      ok += k.car >= 0 && cars.v[k.car].locked && cars.v[k.car].gen == k.id && !cars.v[k.car].stolen && !cars.v[k.car].wrecked;
  }
  fprintf(stderr, "dealerTest: step %d, passed %d of 2\n", step, ok);
}

static void roadLines() {
  const char *dir = getenv("GRIDLOCK_SAVES");
  if (!dir) return;
  FILE *out = fopen((std::string(dir) + "/lines.txt").c_str(), "w");
  if (!out) return;
  for (int i = 0; i < (int)gTown.road.size(); i++) {
    const auto &r = gTown.road[i];
    if (!r.line) continue;
    const auto &l = *r.line;
    for (int d : {0, 1}) {
      const auto &stop = l.stop[!d];
      fprintf(out, "D %d %d %d %d %d %d %s %d %d %.2f %.2f %d %d %.2f\n", i, d, d ? r.back : r.fwd, r.left[d], r.right[d], r.bay[d],
              r.arrows[d].empty() ? "-" : r.arrows[d].c_str(), l.next[d], l.shift[d], stop.back, l.bare[!d], l.on[!d], stop.walk ? (int)stop.walk->flags : -1, r.mid);
      if (l.way[d].empty()) continue;
      for (size_t k = 0; k < l.s.size(); k++) {
        fprintf(out, "K %d %d %.3f %.3f %.3f %.5f %.5f", i, d, l.s[k], l.c[k].x, l.c[k].z, l.n[k].x, l.n[k].z);
        for (const auto &q : l.cut[d]) fprintf(out, " %.3f", q[k]);
        for (const auto &q : l.way[d]) fprintf(out, " %.3f", q[k]);
        if (!l.nose.empty() && r.bay[d]) fprintf(out, " %.3f", fabsf(l.cut[d][0][k] - l.nose[k]));
        fputc('\n', out);
      }
    }
    if (r.back && r.fwd && r.rank <= 4 && !r.tunnel() && !r.high() && !r.atop) {
      Town::Glance glance;
      for (float s = 1; s < l.len(); s += 3) {
        const float lo = l.at(l.way[1][0], s), hi = l.at(l.way[0][0], s);
        const float a = l.at(l.cut[1][0], s), b = l.at(l.cut[0][0], s);
        float w = 0, edge = 0;
        int kind = 0;
        for (float x = lo + .1f; x < hi; x += .2f) {
          const vec3 p = l.point(s, x);
          const int k = gTown.at(p.x, p.z);
          if (k != TC_ROAD && k != TC_DECK && k != TC_SETT) {
            if (!kind) edge = x - .1f, kind = k;
            w += .2f;
          }
        }
        if (kind || b - a > .5f || r.mid < 0) {
          const vec3 p = l.point(s, (a + b) * .5f);
          float lo = a, hi = b;
          if (!l.nose.empty()) (r.bay[0] ? lo : hi) = l.at(l.nose, s);
          fprintf(out, "M %d %.1f %.2f %.2f %.2f %.2f %.2f %.2f %d %.2f %.2f %d\n", i, s, p.x, p.z, a, b, edge, w, kind, lo, hi, l.island(s));
        }
      }
    }
  }
  {
    Town::Glance glance;
    for (int i = 0; i < (int)gMap.lane.size(); i++) {
      const auto &l = gMap.lane[i];
      if (l.link || (size_t)l.road >= gTown.road.size()) continue;
      const auto &r = gTown.road[l.road];
      const int slot = l.bay ? -1 : l.idx;
      const auto follow = [&](int id) {
        const auto &lane = gMap.lane[id];
        const auto &to = gTown.road[lane.road];
        if (r.high() || r.atop || r.tunnel() || to.high() || to.atop || to.tunnel()) return;
        float off = 0, shoulder = 0;
        for (float s = .25f; s < lane.len; s += .5f) {
          vec3 f;
          const vec3 p = gMap.at(id, s, &f);
          const int k = gTown.at(p.x, p.z);
          const auto clear = [](int t) { return t == TC_ROAD || t == TC_SETT || t == TC_DECK; };
          const vec3 wheel = vec3{-f.z, 0, f.x} * .79f;
          int edge = gTown.at(p.x + wheel.x, p.z + wheel.z);
          if (clear(edge)) edge = gTown.at(p.x - wheel.x, p.z - wheel.z);
          if (clear(edge)) shoulder = 0;
          else if ((shoulder += .5f) == 2.f)
            fprintf(out, "F %d %d %d %d %.2f %.2f %.1f %d\n", l.road, l.against, slot, lane.link ? id : -1, p.x, p.z, shoulder, edge);
          if (clear(k)) off = 0;
          else if ((off += .5f) == 1.5f)
            fprintf(out, "W %d %d %d %d %.2f %.2f %.1f %d\n", l.road, l.against, slot, lane.link ? id : -1, p.x, p.z, off, k);
        }
      };
      follow(i);
      fprintf(out, "I %d %d %d\n", i, inBox(l), traffic.geo[i].left);
      for (int k : l.bus)
        if (gMap.lane[k].turn != 2 && (size_t)gMap.lane[k].road < gTown.road.size()) follow(k);
      std::string turns;
      for (int k : l.next) {
        if (traffic.geo[k].shut) continue;
        const auto &q = gMap.lane[k];
        if (q.turn != 2 && (size_t)q.road < gTown.road.size()) follow(k);
        if (!q.next.empty()) fprintf(out, "J %d %d %d %d %.2f\n", i, k, q.next.front(), q.turn, q.len);
        turns += q.turn == -1 ? 'L' : q.turn == 1 ? 'R' : q.turn == 2 ? 'U' : 'T';
      }
      fprintf(out, "U %d %d %d %d %.2f %d %.2f %s\n", l.road, l.against, slot, i, l.len, l.red, traffic.geo[i].early, turns.empty() ? "-" : turns.c_str());
    }
  }
  for (int j = 0; j < gTown.nz; j++)
    for (int i = 0; i < gTown.nx; i++) {
      Town::Glance glance;
      const auto &ids = gTown.roadsIn[(size_t)j * gTown.nx + i];
      if (ids.empty()) continue;
      const auto &t = gTown.get(i, j);
      Kit k;
      for (int id : ids) {
        const auto &r = gTown.road[id];
        if (r.rank > 4 && !gMap.node[r.n0].signal && !gMap.node[r.n1].signal) continue;
        k.townRoad(t, r, true, [&](char ink, vec3 a, vec3 b, float value, int d, int lane, size_t from) {
          const auto &m = k.mesh;
          if (ink == 'B') {
            if (from < m.i.size()) fprintf(out, "B %d %d %.2f %.2f %.2f\n", id, d, value, a.x, a.z);
          } else if (ink == 'W' || ink == 'Y') {
            float area = 0;
            for (size_t u = from; u + 2 < m.i.size(); u += 3) {
              const vec3 p = m.v[m.i[u]].p;
              area += .5f * fabsf(cross(m.v[m.i[u + 1]].p - p, m.v[m.i[u + 2]].p - p).y);
            }
            const float miss = std::max(0.f, len(flat(a - b)) - area / std::max(value, .01f));
            const vec3 mid = (a + b) * .5f;
            const int surface = miss > .05f ? (int)gTown.at(mid.x, mid.z) : -1;
            int other = surface;
            if (miss > .5f && surface == TC_ROAD)
              for (int k = 0; k <= 16; k++) {
                vec3 p = lerp(a, b, k / 16.f);
                other = gTown.at(p.x, p.z);
                if (other != TC_ROAD) break;
              }
            fprintf(out, "S %d %c %.2f %.2f %.2f %.2f %.2f %d %d\n", id, ink, a.x, a.z, b.x, b.z, miss, surface, other);
          } else fprintf(out, "A %d %d %d %c %.2f %.2f %.2f %d\n", id, d, lane, ink, value, a.x, a.z, from < m.i.size());
        });
      }
      Kit sample;
      sample.townRoads(t, ids, true);
      fprintf(out, "C %d %zu %zu %zu %zu\n", j * gTown.nx + i, sample.mesh.v.size(), sample.mesh.i.size(), sample.props.size(),
              sample.mesh.v.size() * sizeof(Vtx) + sample.mesh.i.size() * sizeof(uint32_t));
    }
  fclose(out);
}

static void streets(int what) {
  if (!gTown.on) return;
  if (what == 6) return roadLines();
  if (what == 5) return carLots();
  if (what == 4) return lanePaint();
  if (what == 2) return driveEnds();
  if (what == 3) return postsOnRoad();
  BusTake::check();
  Town::Glance glance;
  int landings = 0, signs = 0, approaches = 0, bars = 0, late = 0, short_ = 0, red = 0, through = 0;
  std::vector<TownTile::Fixed> stops;
  for (int j = 0; j < gTown.nz; j++)
    for (int i = 0; i < gTown.nx; i++)
      for (auto &q : gTown.get(i, j).fixed) {
        if (q.kind == TownTile::FX_STOP) {
          const TownClass ground = gTown.get(i, j).at(q.p.x, q.p.y);
          if (ground == TC_ROAD || ground == TC_SETT || ground == TC_DECK)
            fprintf(stderr, "roadpost: stop %zu at %.1f %.1f ground %d\n", stops.size(), q.p.x, q.p.y, (int)ground);
          stops.push_back(q);
        }
        if (q.kind < TownTile::FX_SIGN || q.kind > TownTile::FX_SIGN_END) continue;
        signs++;
        if (!gTown.onCrossing(q.p, 2, true)) continue;
        landings++;
        fprintf(stderr, "landing: %.2f %.2f kind %d\n", q.p.x, q.p.y, q.kind);
      }
  // Generated signs can move again when they meet a tree or a kerb.
  int posts = 0, inWay = 0;
  for (size_t k = 0; k < gTown.ramps.size(); k++) {
    if (gTown.ramps[k].empty()) continue;
    Kit kit;
    kit.townSignposts(gTown.get((int)(k % gTown.nx), (int)(k / gTown.nx)), gTown.roadsIn[k]);
    for (const auto &q : kit.props) {
      posts++;
      if (!gTown.onCrossing({q.p.x, q.p.z}, 2, true)) continue;
      inWay++;
      fprintf(stderr, "signpost: %.2f %.2f kind %d\n", q.p.x, q.p.z, (int)q.tag - 1);
    }
  }
  fprintf(stderr, "signpost: %d on landings among %d candidates near ramps\n", inWay, posts);
  // Check the clipped paint. Studs by themselves can hide a missing crossing.
  for (const TownRoad &r : gTown.road) {
    if (!r.high() || !r.town() || r.rank < 2) continue;
    for (int side = 0; side < (r.twin ? 1 : 2); side++) {
      if (r.walks[side].empty()) continue;
      float s = 0, inside = 0;
      for (size_t i = 1; i < r.p.size(); i++) {
        const float d = len(flat(r.p[i] - r.p[i - 1]));
        const float walk = r.walk(side, s + d * .5f);
        if (walk > 0 && walk < r.hw && std::max(r.p[i].y, r.p[i - 1].y) > .3f) inside += d;
        s += d;
      }
      if (inside > 0) fprintf(stderr, "wideDeck: %s at %.1f %.1f side %d carries %.1f m outward\n", gTown.text(r.name), r.p[0].x, r.p[0].z, side, inside);
    }
  }
  int walks = 0, blank = 0;
  Mesh mesh;
  MB mb(&mesh);
  for (size_t i = 0; i < gTown.ramps.size(); i++)
    for (auto &q : gTown.ramps[i]) {
      const vec2 p = (q.a + q.b) * .5f;
      if (!(q.flags & 1) || i != (size_t)gTown.iz(p.y) * gTown.nx + gTown.ix(p.x)) continue;
      mesh.clear();
      Kit::townCrosswalk(mb, p, norm(q.b - q.a), len(q.b - q.a) * .5f + 4, 1, q.flags & 4);
      walks++;
      float area = 0;
      for (size_t k = 0; k + 2 < mesh.i.size(); k += 3) {
        const vec3 a = mesh.v[mesh.i[k]].p, b = mesh.v[mesh.i[k + 1]].p, c = mesh.v[mesh.i[k + 2]].p;
        area += .5f * fabsf(cross(b - a, c - a).y);
      }
      if (area < .1f) {
        blank++;
        // Lots and service lanes also have crossings on the map.
        int road = 0, lot = 0;
        const vec2 u = norm(q.b - q.a);
        for (float x = .125f; x < len(q.b - q.a); x += .25f) {
          const vec2 at = q.a + u * x;
          const auto k = gTown.at(at.x, at.y);
          road += k == TC_ROAD || k == TC_SETT || k == TC_DECK;
          lot += k == TC_LOT || k == TC_APRON;
        }
        fprintf(stderr, "blank: %.1f %.1f length %.1f flags %d road %.2f lot %.2f\n", p.x, p.y, len(q.b - q.a), q.flags, road * .25f, lot * .25f);
      }
      if (area < .1f || len(p - vec2{4511, -1769}) < 30 || len(p - vec2{2432, -3889}) < 30)
        fprintf(stderr, "painted: %.1f %.1f length %.1f area %.2f\n", p.x, p.y, len(q.b - q.a), area);
    }
  fprintf(stderr, "painted: %d crossings, %d with no paint on the ground\n", walks, blank);
  std::vector<int> used(stops.size());
  for (int i = 0; i < (int)gMap.lane.size(); i++) {
    const Lane &l = gMap.lane[i];
    if (l.link || (size_t)l.road >= gTown.road.size()) continue;
    const TownRoad &r = gTown.road[l.road];
    const int e = !l.against;
    if (!r.line) continue;
    const auto &line = *r.line;
    const auto &row = r.arrows[l.against];
    if (!l.red && l.next.empty() && !l.bus.empty()) fprintf(stderr, "trapped: lane %d on %d has only bus links\n", i, l.road);
    for (int k : l.next) {
      const Lane &to = gMap.lane[gMap.lane[k].next[0]];
      if (to.red && (to.next.empty() || to.counter || to.len > 45)) fprintf(stderr, "trapped: lane %d on %d enters red on %d\n", i, l.road, to.road);
    }
    if (!l.bay && row.size() + 1 == line.cut[l.against].size() && (size_t)l.idx < row.size() && row[l.idx] == 'B') {
      int right = 0;
      for (int q : l.next) right += gMap.lane[q].turn == 1;
      red++, through += (int)l.next.size() > right;
      fprintf(stderr, "red: lane %d road %d %s %s idx %d from %.0f %.0f to %.0f %.0f left %d right %d ways %d/%zu right\n", i, l.road, gTown.text(r.name), row.c_str(), l.idx, l.p.front().x, l.p.front().z, l.p.back().x, l.p.back().z, l.left, l.right, right, l.next.size());
    }
    if (row.find('B') != std::string::npos) {
      fprintf(stderr, "busway: %d road %d%s %s idx %d%s to", i, l.road, l.against ? "back" : "", row.c_str(), l.idx, l.bay ? "bay" : "");
      for (auto *list : {&l.next, &l.bus})
        for (int q : *list) {
          const auto &link = gMap.lane[q];
          const int to = link.next[0];
          fprintf(stderr, " %d>%d(%d)%s", link.turn, to, gMap.lane[to].road, list == &l.bus ? "bus" : traffic.geo[q].shut ? "shut" : "");
        }
      fprintf(stderr, " from");
      for (int q : traffic.geo[i].up) fprintf(stderr, " %d", traffic.geo[q].from);
      fprintf(stderr, " routes");
      if (!l.bay && !l.idx)
        for (auto &w : transit.way)
          if (std::find(w.item.begin(), w.item.end(), l.road * 2 + l.against) != w.item.end()) fprintf(stderr, " %s", w.no.c_str());
      fprintf(stderr, "\n");
    }
    if (!traffic.geo[i].halt) continue;
    const auto &bar = line.stop[e];
    const float room = l.len - traffic.geo[i].early;
    vec3 d;
    const vec3 p = gMap.at(i, room, &d);
    float off = bar.back ? bar.distance(p) : 0;
    if (bar.back && room < 0)
      for (int q : traffic.geo[i].up) {
        const Lane &link = gMap.lane[q];
        const float gap = bar.distance(gMap.at(q, link.len + room));
        fprintf(stderr, "barway: lane %d via %d from %d room %.2f plus link %.2f gap %.2f\n", i, q, traffic.geo[q].from, room, link.len, gap);
        off = gap;
      }
    bars += bar.back > 0;
    late += off < -.4f;
    short_ += room < 3;
    if (off < -.4f || room < 3 || l.road == 4536)
      fprintf(stderr, "stopline: %d %s road %d %.1f %.1f lane %.2f room %.2f bar %.2f misses %.2f start %.2f\n", i, gTown.text(r.name), l.road, p.x, p.z, l.len, room, bar.back, off, bar.back ? bar.distance(l.p.front()) : 0.f);
    if (l.idx || l.bay) continue;
    approaches++;
    const vec3 end = e ? line.c.back() : line.c.front();
    const vec3 back = norm(flat(line.point(e ? line.len() - 14 : 14, 0) - end));
    const float at = e ? line.len() - bar.back : bar.back;
    const vec3 approach = bar.back ? norm(flat(line.point(at - 1, 0) - line.point(at + 1, 0))) * (e ? 1.f : -1.f) : back;
    const vec3 side{approach.z, 0, -approach.x};
    float best = 1e9f, gap = 0, facing = 0, across = 0;
    int match = -1;
    for (int k = 0; k < (int)stops.size(); k++) {
      const auto &q = stops[k];
      const vec3 h{q.p.x, 0, q.p.y}, v = h - end;
      if (dot(flat(v), flat(v)) > 40 * 40) continue;
      const float angle = dot(yawDir(q.yaw), approach), out = dot(h - line.point(at, 0), side), along = bar.back ? bar.distance(h) : dot(h - p, back);
      const float cost = fabsf(out - r.hw - 2) + fabsf(along - 1) + 60 * (1 - angle);
      if (cost < best) best = cost, match = k, gap = along, facing = angle, across = out;
    }
    if (match >= 0) used[match]++;
    if (match < 0 || facing < .9f || fabsf(gap) > 7 || across < .5f * r.hw || l.road == 4536 || l.road == 358)
      fprintf(stderr, "stoppost: %s road %d at %.1f %.1f sign %d offset %.2f across %.2f facing %.2f bar %.2f end %.2f early %.2f signAt %.2f %.2f\n",
              gTown.text(r.name), l.road, p.x, p.z, match, gap, across, facing, bar.back, dot(p - end, back), traffic.geo[i].early,
              match < 0 ? 0 : stops[match].p.x, match < 0 ? 0 : stops[match].p.y);
  }
  for (size_t k = 0; k < stops.size(); k++)
    if (used[k] != 1) fprintf(stderr, "stoppost: %zu at %.2f %.2f yaw %.1f used %d times\n", k, stops[k].p.x, stops[k].p.y, stops[k].yaw * 57.3f, used[k]);
  fprintf(stderr, "streets: %d signs, %d on landings, %zu stop signs, %d approaches, %d lanes with bars, %d late, %d under 3 m, %d red lanes, %d with other ways than right\n", signs, landings, stops.size(), approaches, bars, late, short_, red, through);
}

// One line per visit to a stop or a street with red paint.
static void streetTraffic(float t) {
  struct Watch {
    uint32_t gen;
    int lane;
    float slow;
    bool stopped;
    int halted;
  };
  static Watch was[Traffic::AG];
  for (int k = 0; k < Traffic::AG; k++) {
    const auto &a = traffic.ag[k];
    if (!a.on || a.st != Traffic::T_DRIVE || a.plan[0] < 0) continue;
    Watch &w = was[k];
    const int id = a.plan[0];
    const Lane &l = gMap.lane[id];
    if (a.halted >= 0 && (w.gen != a.gen || w.halted != a.halted)) {
      const Lane &target = gMap.lane[a.halted];
      const TownRoad &road = gTown.road[target.road];
      const vec3 nose = a.F + a.dir * (VEH[a.kind].half.x - VEH[a.kind].axF);
      const auto &bar = road.line->stop[!target.against];
      fprintf(stderr, "rest: %.1f %u road %d lane %d on %d speed %.2f bumper %.2f %.2f bar %.2f gap %.2f\n",
              t, a.gen, target.road, a.halted, id, a.v, nose.x, nose.z, bar.back, bar.back ? bar.distance(nose) : 0);
    }
    if (w.gen == a.gen && w.lane == id) {
      w.halted = a.halted;
      w.slow = std::min(w.slow, a.v);
      w.stopped |= a.halted == id;
      continue;
    }
    if (w.gen && w.gen == a.gen && l.link && traffic.geo[w.lane].halt && a.back[0] == w.lane) {
      fprintf(stderr, "obey: %.1f %u road %d lane %d slow %.2f stopped %d\n", t, a.gen, gMap.lane[w.lane].road, w.lane, w.slow, w.stopped);
      if (!w.stopped)
        fprintf(stderr, "rolling: %u %s %.2f m/s age %.1f clear %.1f panic %.1f siren %d why %c wait %.1f\n", a.gen, VEH[a.kind].name, a.v, a.age, a.clear, a.panic, !!(a.lights & VL_SIREN), a.why ? a.why : '-', a.wait);
    }
    w = {a.gen, id, a.v, a.halted == id, a.halted};
    if (l.link || (size_t)l.road >= gTown.road.size()) continue;
    const auto &r = gTown.road[l.road];
    const auto &row = r.arrows[l.against];
    if (row.find('B') == std::string::npos || !r.line || row.size() + 1 != r.line->cut[l.against].size()) continue;
    fprintf(stderr, "uses: %.1f %u %s road %d lane %d %c %.1f turn %d next %d\n", t, a.gen, a.kind == VK_BUS ? "bus" : a.kind == VK_BMX ? "bike" : "car",
            l.road, id, l.bay || (size_t)l.idx >= row.size() ? '-' : row[l.idx], a.s, a.plan[1] < 0 ? 9 : gMap.lane[a.plan[1]].turn, a.plan[2]);
  }
}
