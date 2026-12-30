// ============================================================================
//  16. TRAFFIC
//     Who is on the road, where they appear and which of them are real cars.
//     How they drive is in 73a_drivers.inc, what is drawn in 73b_trafficdraw.inc.
// ============================================================================

// What a bus of a line does otherwise than the rest, see buses.h
static int busWay(const Traffic::Agent &a, int slot);         // its path over the junction behind plan[slot], -1 none from this lane
static float busGoes(const Traffic::Agent &a, float post);    // km/h
static bool busMind(int i, float dt);                         // lanes and stops. True: that is all for now
static void busYard(int i, float dt);                         // drives where there are no lanes
static float busHold(const Traffic::Agent &a);                // metres to where it leaves the street while somebody is in the way there, else 99
static void busBack(Traffic::Agent &a);                       // it is on a lane again after a knock
static bool busCreeps(const Traffic::Agent &a);               // it has stood so long among people on foot that it goes on at a walk, and they make way
static void busStep(float dt);
static void busFill();                                        // those that are about at this hour, after the player has been moved
// ---- the road, prepared ------------------------------------------------------
inline void Traffic::eval(int id, float s, vec3 &p, vec3 &d) const {
  const Lane &l = gMap.lane[id];
  const Geo &g = geo[id];
  if (g.line) {
    d = g.d;
    p = l.p[0] + d * s;
    return;
  }
  const int n = (int)l.p.size();
  int k = std::max(1, std::min(n - 1, 1 + (int)(s / l.len * (n - 1))));
  while (k > 1 && l.d[k - 1] > s) k--;
  while (k + 1 < n && l.d[k] < s) k++;
  const float h = l.d[k] - l.d[k - 1], u = (s - l.d[k - 1]) / h, u2 = u * u, u3 = u2 * u;
  const vec3 a = l.p[k - 1], b = l.p[k], ta = g.t[k - 1] * h, tb = g.t[k] * h;  // a smooth curve through the points, so that nobody turns in steps
  p = a * (2 * u3 - 3 * u2 + 1) + ta * (u3 - 2 * u2 + u) + b * (3 * u2 - 2 * u3) + tb * (u3 - u2);
  d = norm(a * (6 * u2 - 6 * u) + ta * (3 * u2 - 4 * u + 1) + b * (6 * u - 6 * u2) + tb * (3 * u2 - 2 * u));
}
// The point ds ahead of (or behind) the front axle, along the way this driver is going.
inline void Traffic::along(const Agent &a, float ds, vec3 &p, vec3 &d) const {
  float s = a.s + ds;
  int k = 0;
  if (s < 0) {
    int id = a.plan[0];
    for (int b : a.back) {
      if (b < 0) break;
      s += gMap.lane[b].len;
      id = b;
      if (s >= 0) break;
    }
    eval(id, std::max(s, 0.f), p, d);
    if (s < 0) p += d * s;
    return;
  }
  while (k < WAY - 1 && a.plan[k + 1] >= 0 && s > gMap.lane[a.plan[k]].len) s -= gMap.lane[a.plan[k++]].len;
  float L = gMap.lane[a.plan[k]].len;
  eval(a.plan[k], std::min(s, L), p, d);
  if (s > L) p += d * (s - L);
}
// How deep two boxes lie in each other, seen from above; below 0: apart.
static float deep(vec3 p, vec3 f, float hx, float hz, vec3 q, vec3 g, float gx, float gz) {
  float d = 99;
  const vec3 r{-f.z, 0, f.x}, s{-g.z, 0, g.x}, w = q - p;
  for (const vec3 &n : {f, r, g, s})
    d = std::min(d, hx * fabsf(dot(f, n)) + hz * fabsf(dot(r, n)) + gx * fabsf(dot(g, n)) + gz * fabsf(dot(s, n)) - fabsf(w.x * n.x + w.z * n.z));
  return d;
}
// Who stands on the next n pieces of his way, whatever lane he belongs to; -1 nobody.
inline int Traffic::blocker(const Agent &a, int n) const {
  const float hw = VEH[a.kind].half.z + .3f;
  for (int k = 1; k <= n; k++) {
    const Lane &l = gMap.lane[a.plan[k]];
    for (float s = 1; s < l.len; s += 2) {
      vec3 p, d;
      eval(a.plan[k], s, p, d);
      const vec3 r{-d.z, 0, d.x};
      const int x0 = (int)floorf((p.x - 8) / 20), x1 = (int)floorf((p.x + 8) / 20), z0 = (int)floorf((p.z - 8) / 20), z1 = (int)floorf((p.z + 8) / 20);
      for (int x = x0; x <= x1; x++)
        for (int z = z0; z <= z1; z++)
          for (int i = cell[(x & 31) * 32 + (z & 31)]; i >= 0; i = ob[i].next) {
            const Ob &o = ob[i];
            if (o.who >= 1000 || &ag[o.who] == &a || ag[o.who].v > 1 || fabsf(o.p.y - p.y) > 3) continue;
            if (deep(p, d, 1, hw, o.p, o.f, o.hx, o.hz) > 0) return o.who;
          }
    }
  }
  return -1;
}
static const float TIGHT = 11;  // metres between two junctions where no car can stand
// What the signs of a town say, lane by lane, and where people keep to it.
inline void Traffic::limits() {
  std::vector<uint8_t> calm(gTown.road.size(), 0);
  for (size_t i = 0; i < gTown.road.size(); i++) {
    const TownRoad &r = gTown.road[i];
    calm[i] = r.ring() || r.spd < 33 / 3.6f;
    if (calm[i] || r.spd > 45 / 3.6f || r.rank < 3) continue;
    const Kit::Way w(r.p);
    int n = 0, green = 0;
    for (float s = 6; s < w.len_; s += 12)
      for (float o : {-14.f, 14.f}) {
        vec3 d, c = w.at(s, &d);
        const TownClass k = gTown.at(c.x - d.z * (o > 0 ? r.hw + o : o - r.hw), c.z + d.x * (o > 0 ? r.hw + o : o - r.hw));
        n++, green += k == TC_GRASS || k == TC_PITCH || k == TC_SAND;
        if (o > 0)
          for (auto &p : gTown.poi) calm[i] |= p.kind == 4 && fabsf(p.p.x - c.x) < 90 && fabsf(p.p.y - c.z) < 90;
      }
    calm[i] |= green * 5 > n * 3;
  }
  for (size_t i = 0; i < gMap.lane.size(); i++) {
    const Lane &l = gMap.lane[i];
    for (auto *n : {&l.next, &l.bus})
      for (int k : *n) geo[k].up.push_back((int)i);
    const int from = l.link ? geo[i].from : (int)i;
    if (from < 0 || (l.link && l.turn != 0)) continue;
    const Lane &q = gMap.lane[from];
    geo[i].post = roundf(q.spd / .97f * 3.6f), geo[i].calm = q.road < (int)calm.size() && calm[q.road];
  }
}
inline void Traffic::survey() {
  const int n = (int)gMap.lane.size();
  geo.assign(n, Geo());
  clash.assign(n, {});
  lo.assign(n, 0);
  hi.assign(n, 0);
  stops.assign(n, {});
  for (int i = 0; i < n; i++)
    if (const Lane &l = gMap.lane[i]; !l.link) {
      if (gTown.on && l.road >= 0 && l.road < (int)gTown.road.size()) geo[i].halt = gTown.road[l.road].halt(l.n1 == gTown.road[l.road].n1);
      for (int k : l.next) geo[k].from = i;
      for (int k : l.bus) geo[k].from = i;
    }
  if (gTown.on) limits();
  for (int i = 0; i < n; i++) {
    const Lane &l = gMap.lane[i];
    Geo &g = geo[i];
    const auto &p = l.p;
    const int m = (int)p.size();
    g.d = norm(p[m - 1] - p[0]);
    for (auto &q : p) {
      g.line &= len(cross(q - p[0], g.d)) < .012f;
      g.level &= fabsf(q.y - p[0].y) < .004f;
    }
    g.pr = l.spd;
    if (l.link) g.pr = gMap.lane[g.from].spd + (l.turn == 0 ? 1.f : l.turn == 1 ? .4f : l.turn == 2 ? -3.f : 0.f) - (geo[g.from].halt ? 12 : 0);  // whoever has a stop sign goes after those who have none
    if (l.link && gTown.on) {  // and into a roundabout after those who are in it
      auto round = [&](int k) { return gMap.lane[k].road < (int)gTown.road.size() && gTown.road[gMap.lane[k].road].ring(); };
      if (round(l.next[0])) g.pr = round(g.from) ? 40 : std::min(g.pr, 1.f);
      else if (round(g.from)) g.pr = 40;
    }
    g.t.resize(m);
    g.lim.assign(m, 99);
    auto e = [&](int k) { return norm(p[k + 1] - p[k]); };
    for (int k = 0; k < m; k++) g.t[k] = k == 0 ? e(0) : k == m - 1 ? e(m - 2) : norm(e(k - 1) + e(k));
    if (l.link) {
      const auto &a = gMap.lane[g.from].p, &b = gMap.lane[l.next[0]].p;
      g.t[0] = norm(a[a.size() - 1] - a[a.size() - 2]);
      g.t[m - 1] = norm(b[1] - b[0]);
    }
    if (g.line) continue;
    for (int k = 0; k < m; k++) {
      int a = std::max(0, k - 1), b = std::min(m - 1, k + 1);
      float bend = acosf(clampf(dot(norm(flat(g.t[a])), norm(flat(g.t[b]))), -1, 1)) / std::max(.1f, l.d[b] - l.d[a]);
      g.lim[k] = sqrtf(2.7f / std::max(bend, .001f));
      g.vmin = std::min(g.vmin, g.lim[k]);
    }
  }
  for (int i = 0; i < n; i++)
    if (const Lane &l = gMap.lane[i]; !l.link && gMap.road[l.road].kind == RK_BROADWAY)
      for (int j = 0; j < n; j++) {  // Broadway runs across the avenues at a flat angle, in places without a junction
        const Lane &m = gMap.lane[j];
        if (m.link || gMap.road[m.road].kind != RK_AVENUE || len(l.p[0] - m.p[0]) > l.len + m.len) continue;
        bool near_ = false;
        for (float s = 0; s <= l.len && !near_; s += 2) {
          vec3 p, d, q, e;
          eval(i, s, p, d);
          const float t = dot(p - m.p[0], geo[j].d);
          eval(j, clampf(t, 0, m.len), q, e);
          near_ = t > 0 && t < m.len && len(p - q) < 2;
        }
        if (!near_) continue;
        geo[i].shut = true;
      }
  for (int i = 0; i < n; i++)
    if (const Lane &l = gMap.lane[i]; !l.link) {  // turns that would hold others up: into a stretch too short to wait in, or into a lane nobody uses. And roads
                                                  // that lead into fewer lanes than they have, or nowhere, get fewer cars
      auto poor = [&](int k) {
        const Lane &q = gMap.lane[k], &o = gMap.lane[q.next[0]];
        return geo[q.next[0]].shut || (q.turn != 0 && o.len < 16 && !(gTown.on && q.turn == -1 && inBox(o) && std::any_of(o.next.begin(), o.next.end(), [](int e) { return gMap.lane[e].turn == 0; })));  // where two divided roads cross everybody turns left by way of such a one. Left and left again is no way: that would be back where he came from
      };
      bool any = false;
      for (int k : l.next) any |= !poor(k);
      if (any)
        for (int k : l.next) geo[k].shut = poor(k);
    }
  for (int i = 0; i < n; i++)
    if (const Lane &l = gMap.lane[i]; !l.link && !l.next.empty()) {
      const Road &rd = gMap.road[l.road];
      const int same = (int)((gMap.node[l.n0].p.x - gMap.node[rd.n0].p.x == 0 && gMap.node[l.n0].p.z == gMap.node[rd.n0].p.z ? rd.fwd : rd.back).size());
      std::vector<int> out;
      bool back = true;
      for (int e : gMap.node[l.n1].in)
        if (gMap.lane[e].road == l.road)
          for (int k : gMap.lane[e].next)
            if (!geo[k].shut) {
              back &= gMap.lane[k].turn == 2;
              if (std::find(out.begin(), out.end(), gMap.lane[k].next[0]) == out.end()) out.push_back(gMap.lane[k].next[0]);
            }
      geo[i].ease = back ? .25f : std::min(1.f, (float)out.size() / std::max(1, same));
    }
  if (gTown.on)
    for (int pass = 0; pass < 3; pass++)
      for (int i = 0; i < n; i++)
        if (const Lane &l = gMap.lane[i]; !l.link && !l.next.empty()) {
          geo[i].left = true;
          for (int k : l.next) geo[i].left &= geo[k].shut || gMap.lane[k].turn == -1 || (gMap.lane[k].turn == 0 && geo[gMap.lane[k].next[0]].left);
        }
  if (gTown.on)  // two lanes side by side to turn left from need the crossing for themselves, and get an arrow
    for (int i = 0; i < n; i++)
      if (const Lane &l = gMap.lane[i]; !l.link && !l.bay && l.left >= 0 && !gMap.lane[l.left].bay && geo[i].left && geo[l.left].left) geo[i].spare = !l.next.empty() && (inBox(l) || inBox(gMap.lane[gMap.lane[l.next[0]].next[0]]));
  if (gTown.on) {
    std::map<std::pair<float, int>, std::pair<int, vec3>> own;  // by clock and phase: the half of a road that has the arrow. Only one side: two lanes from here and any from there meet in the middle
    for (int i = 0; i < n; i++)
      if (Lane &l = gMap.lane[i]; geo[i].spare && !inBox(l)) {
        const int h = l.road * 2 + l.against, p = l.phase & 1;
        const Junction &o = gMap.node[l.n1];
        const auto &w = own.insert({{o.off, p}, {h, o.p}}).first->second;
        if (o.calm || w.first != h || len(w.second - o.p) > 45) continue;
        for (auto &j : gMap.node)
          if (j.signal && !j.calm && j.off == o.off && len(j.p - o.p) < 45) j.arrow[p] = 9, j.heads[p] = norm(flat(l.p.back() - l.p[l.p.size() - 2]));  // all of a crossing has one clock
        for (int a = i; a >= 0; a = gMap.lane[a].left)
          for (int k : gMap.lane[a].next) gMap.lane[a].arrow = gMap.lane[k].arrow = true, geo[a].spare = geo[gMap.lane[k].next[0]].spare = false;
      }
  }
  if (gTown.on)
    for (int i = 0; i < n; i++)
      if (const Lane &l = gMap.lane[i]; !l.link && l.len < TIGHT && l.n0 >= 0 && l.n1 >= 0 && gMap.node[l.n0].rx > 1.5f && gMap.node[l.n1].rx > 1.5f && !inBox(l)) {  // with lights on both, room beyond is enough
        geo[i].tight = true;
        for (int e : gMap.node[l.n0].in)
          for (int k : gMap.lane[e].next)
            if (gMap.lane[k].next[0] == i) geo[i].feed.push_back(k);
      }
  if (gTown.on)  // which lanes end on the way, and where
    for (int i = 0; i < n; i++) {
      const Lane &l = gMap.lane[i];
      if (l.link || l.road < 0 || l.road >= (int)gTown.road.size() || !gTown.road[l.road].line) continue;
      if (l.over >= 0) {
        geo[i].ends = l.len, geo[i].into = l.over;
        continue;
      }
      for (int o : {l.left, l.right}) {
        if (o < 0) continue;
        const Lane &q = gMap.lane[o];
        if (q.red || l.red) continue;  // a painted taper does not open the bus lane
        const auto apart = [&](float s, bool end) { return len(gMap.at(i, end ? l.len - s : s) - gMap.at(o, end ? q.len - s : s)); };
        const float full = std::min(3.f, .9f * apart(l.len * .5f, false));
        // both of them come together: the one that nothing follows, or that nothing leads to, is the one that begins or ends
        const auto &line = *gTown.road[l.road].line;
        const int d = l.against, next = line.next[d], more = next < 0 ? 0 : (next & 1 ? gTown.road[next >> 1].back : gTown.road[next >> 1].fwd);
        const int mine = d ? gTown.road[l.road].back : gTown.road[l.road].fwd, first = std::max(0, -line.shift[d]), last = first + std::min(mine, more) - 1;
        if (!l.bay && next >= 0 && apart(0, true) < 1.5f && (o == l.right ? l.idx < first : l.idx > last)) {
          float s = 0;
          while (s < l.len * .9f && apart(s, true) < full) s += 2;
          geo[i].ends = l.len - s, geo[i].into = o;
        }
      }
    }
  if (gTown.on) {  // which lanes lead off the map and nowhere else, from their ends back
    for (int i = 0; i < n; i++)
      if (const Lane &l = gMap.lane[i]; !l.link && l.next.empty())
        if (const vec3 &q = l.p.back(); std::min({q.x - gTown.x0, gTown.x1 - q.x, q.z - gTown.z0, gTown.z1 - q.z}) < 8) geo[i].out = l.len;
    for (bool more = true; more;) {
      more = false;
      for (int i = 0; i < n; i++) {
        const Lane &l = gMap.lane[i];
        if (geo[i].out < INF || l.next.empty()) continue;
        float far_ = 0;
        for (int k : l.next)
          if (!geo[k].shut) far_ = std::max(far_, geo[k].out);
        if (far_ > 0 && far_ < 2000) geo[i].out = l.len + far_, more = true;
      }
    }
    for (bool more = true; more;) {
      more = false;
      for (int i = 0; i < n; i++)
        if (const Lane &l = gMap.lane[i]; !geo[i].blind && !l.next.empty() && ((l.link && l.turn == 2) || std::all_of(l.next.begin(), l.next.end(), [&](int k) { return geo[k].shut || geo[k].blind; }))) geo[i].blind = more = true;
    }
  }
  for (int nd = 0; nd < (int)gMap.node.size(); nd++) {  // which paths across a junction come too close to each other, and where
    std::vector<int> ln;
    for (int a : gMap.node[nd].in)
      {
        for (int k : gMap.lane[a].next)
          if (!geo[k].shut) ln.push_back(k);
        for (int k : gMap.lane[a].bus) ln.push_back(k);
      }
    std::vector<std::vector<vec3>> pt(ln.size()), rear(ln.size());  // rear: where the back axle is then, which cuts the corner
    const float st = .7f;
    for (size_t i = 0; i < ln.size(); i++) {
      vec3 b;
      for (float s = 0; s <= gMap.lane[ln[i]].len; s += st) {
        vec3 p, d;
        eval(ln[i], s, p, d);
        pt[i].push_back(p);
        b = s == 0 ? p - d * 2.9f : p + norm(b - p) * 2.9f;
        rear[i].push_back(b);
      }
    }
    for (size_t i = 0; i < ln.size(); i++)
      for (size_t j = 0; j < ln.size(); j++) {
        if (i == j || geo[ln[i]].from == geo[ln[j]].from) continue;
        Clash c{ln[j], INF, -INF, INF, -INF, false};
        for (size_t a = 0; a < pt[i].size(); a++)
          for (size_t b = 0; b < pt[j].size(); b++) {
            const auto near_ = [](vec3 q, float r) { return q.x * q.x + q.z * q.z < r * r && fabsf(q.y) < 3; };
            const auto meet = [&](float u, float v) { c.a0 = std::min(c.a0, u), c.a1 = std::max(c.a1, u), c.b0 = std::min(c.b0, v), c.b1 = std::max(c.b1, v); };
            if (near_(pt[i][a] - pt[j][b], 2.3f)) meet(a * st, b * st);
            else if (gTown.on && near_(pt[i][a] - rear[j][b], 2.4f)) meet(a * st, std::max(0.f, b * st - 2.9f));
            else if (gTown.on && near_(rear[i][a] - pt[j][b], 2.4f)) meet(std::max(0.f, a * st - 2.9f), b * st);
          }
        if (c.a0 < INF) {
          vec3 p, u, w;
          eval(ln[i], (c.a0 + c.a1) * .5f, p, u);
          eval(ln[j], (c.b0 + c.b1) * .5f, p, w);
          c.merge = dot(u, w) > .7f && c.a1 - c.a0 > 7 && c.b1 - c.b0 > 7;
          clash[ln[i]].push_back(c);
        }
      }
  }
  if (gTown.on) {  // Two who turn left before each other's nose, over one junction or over the two of a divided road: do two large cars fit past each other, with the room probe() wants between
                   // them? If not they take turns, or both stand there for good. A bus or a truck swings out and needs more
    std::vector<int> ln;
    for (int i = 0; i < n; i++)
      if (const Lane &l = gMap.lane[i]; l.link && l.turn == -1 && !geo[i].shut && l.p.size() > 1) ln.push_back(i);
    std::sort(ln.begin(), ln.end(), [](int a, int b) { return gMap.lane[a].p[0].x < gMap.lane[b].p[0].x; });
    const auto lay = [&](int k) {
      std::vector<std::pair<vec3, vec3>> o;  // front axle, which way the body lies
      vec3 b;
      for (float s = 0; s <= gMap.lane[k].len; s += .7f) {
        vec3 p, d;
        eval(k, s, p, d);
        b = o.empty() ? p - d * 2.9f : p + norm(b - p) * 2.9f;
        o.push_back({p, norm(flat(p - b))});
      }
      return o;
    };
    for (size_t x = 0; x < ln.size(); x++)
      for (size_t y = x + 1; y < ln.size(); y++) {
        const int i = ln[x], j = ln[y];
        const Lane &a = gMap.lane[i], &b = gMap.lane[j];
        const vec3 w = b.p[0] - a.p[0];
        if (w.x > 45) break;
        if (fabsf(w.z) > 45 || fabsf(w.y) > 4 || dot(norm(flat(a.p[1] - a.p[0])), norm(flat(b.p[1] - b.p[0]))) > -.5f) continue;
        if (std::any_of(clash[i].begin(), clash[i].end(), [&](const Clash &c) { return c.o == j; })) continue;
        Clash c{j, INF, -INF, INF, -INF, false}, big = c;
        const auto A = lay(i), B = lay(j);
        for (size_t u = 0; u < A.size(); u++)
          for (size_t v = 0; v < B.size(); v++) {
            const vec3 q = A[u].first - B[v].first, f = A[u].second, g = B[v].second;
            const float d2 = q.x * q.x + q.z * q.z;
            if (d2 > 36 || fabsf(q.y) > 3) continue;
            const auto meets = [&](Clash &k) { k.a0 = std::min(k.a0, u * .7f), k.a1 = std::max(k.a1, u * .7f), k.b0 = std::min(k.b0, v * .7f), k.b1 = std::max(k.b1, v * .7f); };
            if (deep(A[u].first - f * 1.7f, f, 2.8f, 1, B[v].first - g * 1.7f, g, 2.8f, 1) > -.35f) meets(c);
            if (d2 < 4.1f * 4.1f) meets(big);
          }
        if (c.a0 >= INF) c = big, c.big = true;
        if (c.a0 >= INF) continue;
        clash[i].push_back(c);
        std::swap(c.a0, c.b0), std::swap(c.a1, c.b1), c.o = i;
        clash[j].push_back(c);
      }
  }
  for (int i = 0; i < n; i++)
    if (gMap.lane[i].link && gMap.lane[i].turn != 0 &&
        !geo[i].shut) {  // where Broadway and an avenue have the green together nobody turns across the other one
      const int f = geo[i].from, rf = gMap.lane[f].road;
      bool cuts = false, other = false;
      for (const Clash &c : clash[i]) {
        const Lane &o = gMap.lane[c.o];
        const int ro = gMap.lane[geo[c.o].from].road;
        cuts |=
            !c.merge && o.turn == 0 && o.phase == gMap.lane[i].phase && ro != rf && (gMap.road[ro].kind == RK_BROADWAY) != (gMap.road[rf].kind == RK_BROADWAY);
      }
      for (int k : gMap.lane[f].next) other |= k != i && !geo[k].shut;
      geo[i].shut = (cuts || (gMap.lane[i].turn == 1 && gMap.lane[i].phase == 0 && len(gMap.node[gMap.lane[i].n0].p - vec3{264, 0, -912}) < 1)) &&
                    other;  // nor right out of the avenue at the rotary: those who cross there would hold up the lane for good
    }
  for (auto &c : clash) c.erase(std::remove_if(c.begin(), c.end(), [&](const Clash &q) { return geo[q.o].shut; }), c.end());
  if (gTown.on)
    for (int i = 0; i < n; i++)
      if (gMap.lane[i].link && !gMap.node[gMap.lane[i].n0].signal)
        for (const Clash &c : clash[i]) geo[i].minor |= !c.big && geo[c.o].pr > geo[i].pr - .5f;
  for (auto &nd : gMap.node)
    for (int i : nd.in) {
      const Lane &l = gMap.lane[i];
      if (gTown.on && gMap.crossed(l.n1) >= 0) geo[i].early = 2;  // the crosswalk lies over the end of his lane
      // A very short approach can start at the bar itself. Keep its lane for
      // steering and stop early by the part that could not be trimmed.
      if (gTown.on && (nd.signal || geo[i].halt) && (size_t)l.road < gTown.road.size()) {
        const auto &line = gTown.road[l.road].line;
        if (line && line->stop[!l.against].back) {
          const auto &bar = line->stop[!l.against];
          vec3 p, d;
          eval(i, l.len, p, d);
          const float away = -dot(d, bar.n);
          if (away > .4f) geo[i].early = clampf(-bar.distance(p) / away, 0, l.len + (geo[i].halt ? 8 : 0));
        } else if (geo[i].halt && nd.rx >= 1) {
          // Even without paint, leave the sidewalk clear. A bend can shorten the trim.
          const float back = len(flat(l.p.back() - nd.p));
          geo[i].early = std::max(geo[i].early, clampf(nd.rx + 3.2f - back, 0, l.len));
        }
      }
      const bool wide = gTown.on && !inBox(l);
      const auto clear = [&](int k, float back) {
        for (float s = 0; s < gMap.lane[k].len; s += 1) {
          vec3 p, d, q, e;
          eval(k, s, p, d);
          eval(i, l.len, q, e);
          const float x = dot(p - q, e), z = fabsf(dot(p - q, vec3{-e.z, 0, e.x}));
          if (x < (wide ? 1.2f : -1.f) && x > -back && z < (wide ? 2.45f : gTown.on ? 2.3f : 1.9f)) geo[i].early = std::max(geo[i].early, 1.2f - x);
        }
      };
      for (int j : nd.in)
        if (j != i) {
          for (auto *n : {&gMap.lane[j].next, &gMap.lane[j].bus})
            for (int k : *n)
              if (!geo[k].shut) clear(k, 9);
          if (wide && inBox(gMap.lane[j]))  // and who is on his way to it over the junction before, a few metres off
            for (int k : geo[j].up)
              if (!geo[k].shut && gMap.lane[geo[k].from].road != l.road) clear(k, 4);
        }
    }
}
// What people in Ontario drive, in hundredths. Statistics Canada, light vehicles registered in 2024 (The Daily, 2025-10-17): multi-purpose vehicles 41.9,
// passenger cars 35.0, pickups and vans together 23.1; new ones of early 2025 five pickups to one van. The average is 10.5 years old (S&P Global), so of
// the shells of the nineties one in twenty is left. where: 0 anywhere, 1 down town, 2 the country, 3 before homes.
static void fleet(float *w, int where, float hour) {
  static const struct { int8_t k; float share; } t[] = {{VK_CROSS, 39.3f}, {VK_SUV, 2.6f}, {VK_SALOON, 20.0f}, {VK_HATCH, 11.8f}, {VK_SEDAN, 1.7f}, {VK_COMPACT, 1.0f}, {VK_MUSCLE, .3f}, {VK_SPORT, .2f},
                                                        {VK_PICKUP, 16.1f}, {VK_MINIVAN, 5.0f}, {VK_VAN, 2.0f}};
  for (auto &q : t) w[q.k] = q.share;
  if (where == 1) w[VK_PICKUP] *= .7f, w[VK_SALOON] *= 1.15f, w[VK_HATCH] *= 1.2f;
  if (where == 2) w[VK_PICKUP] *= 1.7f, w[VK_HATCH] *= .7f, w[VK_SALOON] *= .8f;
  if (where == 3) w[VK_MINIVAN] *= 1.4f, w[VK_VAN] *= .6f;
  if (hour > 5 && hour < 7.5f) w[VK_PICKUP] *= 1.4f;  // to the building sites
}
static int whereIs(vec3 p) {
  const float R = len(flat(p));
  return R < 900 ? 1 : R > 9000 ? 2 : 0;
}
inline int8_t Traffic::anyCar(Rng &q, int where) {
  float w[VK_N] = {}, sum = 0;
  fleet(w, where, 12);
  for (float x : w) sum += x;
  float f = q.f() * sum;
  for (int k = 0; k < VK_N; k++)
    if ((f -= w[k]) < 0) return (int8_t)k;
  return VK_CROSS;
}
// City packs: cars at the kerbs of quiet streets and in rows on every parking lot, always the same ones.
inline void Traffic::townSpots() {
  const Town::Glance few;
  Rng q(4711);
  auto put = [&](vec3 p, float yaw) {
    Spot o;
    o.p = {p.x, gTown.height(p.x, p.z), p.z};
    o.yaw = yaw + q.r(-.02f, .02f);
    o.kind = q.chance(.02f) ? (int8_t)(q.chance(.5f) ? VK_CHOPPER : VK_SPORTBIKE) : anyCar(q, whereIs(p));
    o.locked = q.chance(.4f);
    spot.push_back(o);
  };
  kerbSpots();
  for (auto &p : gTown.poi)
    if (p.kind == 3)  // the force at home
      for (int k = 0; k < 4; k++) {
        float s = 0;
        const int l = gMap.nearest({p.p.x, 0, p.p.y}, &s, {0, 0, 0}, false, 90);
        if (l < 0) break;
        vec3 d, c = gMap.at(l, clampf(s + (k - 1.5f) * 6.6f, 0, gMap.lane[l].len), &d);
        const float w = gMap.road[gMap.lane[l].road].hw;
        const vec3 n{-d.z, 0, d.x};
        int o = 0;
        while (o < 40 && gTown.at(c.x + n.x * o * .25f, c.z + n.z * o * .25f) == TC_ROAD) o++;
        (void)w;
        put(c + n * (o * .25f - 1.1f), atan2f(d.z, d.x));
        spot.back().kind = VK_POLICE;
      }
  for (auto &p : gTown.poi)
    if (p.kind == 10 || p.kind == 11) {  // on the aprons and helipads; the way they face stands where a name would
      put({p.p.x, 0, p.p.y}, p.name * PI / 180);
      spot.back().kind = p.kind == 10 ? VK_PLANE : VK_HELI;
      spot.back().locked = false;
    }
  for (auto &r : gTown.stalls) {
    const float full = .25f + .45f * Rng((uint32_t)((int)floorf(r.p.x / 150) * 7919 + (int)floorf(r.p.y / 150))).f();  // some lots are busy
    const Rng keep = q;
    if (r.parked) q = Rng((uint32_t)(int)r.p.x * 7919u + (uint32_t)(int)r.p.y);
    for (int i = 0; i < r.n; i++)
      if (r.parked ? i < 4 && (r.parked >> i & 1) : q.chance(r.blue && i < 2 ? .2f : full)) {
        const vec2 c = r.p + r.u * ((i + .5f) * TownStalls::W + q.r(-.12f, .12f)) + r.v * (TownStalls::D * .5f + q.r(-.1f, .25f));
        put({c.x, 0, c.y}, atan2f(r.v.y, r.v.x) + (q.chance(.13f) ? PI : 0));  // a few have backed in
        Spot &o = spot.back();
        o.lot = (uint8_t)(1 + q.i(255));
        if (r.parked) {  // the first stays overnight, the rest follow the lot clock
          if (o.kind == VK_CHOPPER || o.kind == VK_SPORTBIKE) o.kind = anyCar(q, whereIs(o.p));
          o.lot = (r.parked & ((1 << i) - 1)) ? 150 : 1;
        }
        // Rows stand back to back: what is longer than its place stands out into the aisle
        const vec2 at{o.p.x, o.p.z};
        if (const float over = dot(at - r.p, r.v) + VEH[o.kind].half.x - (TownStalls::D - .08f); over > 0) o.p = {at.x - r.v.x * over, 0, at.y - r.v.y * over}, o.p.y = gTown.height(o.p.x, o.p.z);
      }
    if (r.parked) q = keep;
  }
  for (auto &t : gTown.thing) {  // whatever the city's file puts somewhere for good: the tank in the park, what stands in a yard
    const TownLook &k = gTown.looks[t.look];
    if (!k.is("type", "vehicle")) continue;
    if (k.is("kind", "car")) {  // somebody's, on a yard without stalls
      put({t.p.x, 0, t.p.y}, t.yaw);
      if (k.has("kept")) spot.back().locked = spot.back().kept = true;
      continue;
    }
    Spot o;
    o.p = {t.p.x, gTown.height(t.p.x, t.p.y), t.p.y};
    o.yaw = t.yaw;
    o.kind = k.is("kind", "tank") ? VK_TANK : k.is("kind", "lav") ? VK_LAV : -1;
    if (o.kind == VK_TANK && rollerSite(o.p.x, o.p.z)) {
      o.p.y = gTown.lift(o.p) + CURB + Kit::ROLLER_PAD;
      o.yaw -= PI;  // The baked vehicle point faces into the park. The tank looks back towards Central Avenue.
    }
    o.locked = false;
    if (o.kind >= 0) spot.push_back(o);
  }
  // Ambulances: in the bays of the hospitals that have them on the map, on the lot of the others.
  std::vector<vec2> bay;
  auto ambulance = [&](vec3 p, float yaw) {
    put(p, yaw);
    spot.back().kind = VK_VAN, spot.back().medic = true, spot.back().locked = false;
  };
  for (auto &t : gTown.thing)
    if (gTown.looks[t.look].is("type", "ambulance")) ambulance({t.p.x, 0, t.p.y}, t.yaw), bay.push_back(t.p);
  for (auto &p : gTown.poi) {
    if (p.kind != 2) continue;
    bool has = false;
    for (vec2 b : bay) has |= len(b - p.p) < 400;
    const TownStalls *lot = nullptr;
    float D = 170;
    for (auto &r : gTown.stalls)
      if (const float d = len(r.p - p.p); !has && r.n > 1 && d < D) D = d, lot = &r;
    if (!lot) continue;
    bay.push_back(p.p);
    for (int i = 0; i < 2; i++) {
      const vec2 c = lot->p + lot->u * ((i + .5f) * TownStalls::W) + lot->v * (TownStalls::D * .5f);
      for (auto &o : spot)
        if (len(flat(o.p) - vec3{c.x, 0, c.y}) < 1.6f) o.kind = -1;
      ambulance({c.x, 0, c.y}, atan2f(lot->v.y, lot->v.x));
    }
  }
}
// Cars on the driveways of one tile: always the same ones, whichever way the player came. So nothing here may ask what the tiles beside it were given.
inline void Traffic::homeCars(int a, int b, std::vector<Spot> &out) {
  const TownTile &t = gTown.get(a, b);
  const Rng keep = cars.r;
  struct Block {
    const TownHouse *h;
    vec2 lo, hi;
  };
  std::vector<Block> wall;  // what stands in this tile or reaches into it
  for (int j = std::max(0, b - 1); j <= std::min(gTown.nz - 1, b + 1); j++)
    for (int i = std::max(0, a - 1); i <= std::min(gTown.nx - 1, a + 1); i++)
      for (auto &h : gTown.get(i, j).house) {
        if (h.y0 > 0 || h.kind == TB_CANOPY) continue;
        Block k{&h, {1e9f, 1e9f}, {-1e9f, -1e9f}};
        for (vec2 q : h.p) k.lo = {std::min(k.lo.x, q.x), std::min(k.lo.y, q.y)}, k.hi = {std::max(k.hi.x, q.x), std::max(k.hi.y, q.y)};
        if (k.hi.x > t.x0 && k.hi.y > t.z0 && k.lo.x < t.x0 + Town::T && k.lo.y < t.z0 + Town::T) wall.push_back(k);
      }
  for (size_t id = 0; id < t.house.size(); id++) {
    const TownHouse &h = t.house[id];
    Kit::Drive d;
    if (!Kit::houseDrive(h, d)) continue;
    Rng q((uint32_t)h.seed * 31 + (uint32_t)((int)floorf(h.p[0].x * 3) * 7919 + (int)floorf(h.p[0].y * 3)));
    cars.r = Rng(q.next());
    const float u = q.f();
    const int own = u < .05f ? 0 : u < .36f ? 1 : u < .86f ? 2 : 3, wide = d.half > 2.2f ? 2 : 1, first = q.i(2);
    float next = d.from + q.r(.1f, .7f);
    for (int n = 0; n < own && next + 4.f < d.to;) {
      float end = next;
      for (int c = 0; c < wide && n < own; c++) {
        Spot o;
        o.kind = anyCar(q, 3);
        const float L = VEH[o.kind].half.x, W = VEH[o.kind].half.z, at = next + L + q.r(0, .35f);
        if (at + L > d.to) continue;
        const vec2 p = d.at(at, wide > 1 ? ((c + first) & 1 ? 1.24f : -1.24f) : q.r(-.12f, .12f)), v{-d.out.y, d.out.x};
        end = std::max(end, at + L);
        bool ok = true;
        const auto hit = [&](vec2 e, float l, float w) { return fabsf(dot(e - p, d.out)) < L + l && fabsf(dot(e - p, v)) < W + w; };
        for (float x : {-L, L})  // all of it on the strip, and in this tile
          for (float z : {-W, W}) {
            const vec2 e = p + d.out * x + v * z;
            ok = ok && e.x > t.x0 && e.y > t.z0 && e.x < t.x0 + Town::T && e.y < t.z0 + Town::T && gTown.at(e.x, e.y) == TC_LOT;
          }
        for (auto &f : t.fixed) ok = ok && !hit(f.p, .3f, .3f);
        for (auto &f : t.tree) ok = ok && !hit(f.p, .3f, .3f);
        for (auto &k : wall)  // the strips run on under the houses
          if (ok && p.x > k.lo.x - 5 && p.y > k.lo.y - 5 && p.x < k.hi.x + 5 && p.y < k.hi.y + 5) ok = !Kit::inWalls(p, d.out, {L + .2f, W + .2f}, k.h->p);
        for (auto &k : out)  // neighbours share a drive now and then
          if (ok && len(vec2{k.p.x, k.p.z} - p) < 7) {
            const vec2 f = vec2{cosf(k.yaw), sinf(k.yaw)} * (VEH[k.kind].half.x + .15f), s = vec2{-sinf(k.yaw), cosf(k.yaw)} * (VEH[k.kind].half.z + .15f), m{k.p.x, k.p.z};
            ok = !Kit::inWalls(p, d.out, {L + .15f, W + .15f}, {m + f + s, m + f - s, m - f - s, m - f + s});
          }
        for (int i = -1; i <= 1 && ok; i++)
          for (int j = -1; j <= 1; j++)
            for (int k : spotBin[(((int)floorf(p.x / 40) + i) & 63) * 64 + (((int)floorf(p.y / 40) + j) & 63)]) ok = ok && (spot[k].home || !hit({spot[k].p.x, spot[k].p.z}, L, L));
        if (!ok) continue;
        o.p = {p.x, gTown.height(p.x, p.y), p.y};
        o.yaw = atan2f(-d.out.y, -d.out.x) + (q.chance(.22f) ? PI : 0) + q.r(-.03f, .03f);  // some have backed in
        o.locked = q.chance(.6f);
        o.home = true;
        o.lot = (uint8_t)(1 + q.i(255));
        o.col = cars.paintFor(o.kind);
        o.id = PARKED + HOMES + ((uint32_t)Wrecks::id(t, (int)id) * 4 + n) % HOMES;
        out.push_back(o);
        n++;
      }
      if (end <= next) break;
      next = end + q.r(.5f, 1.1f);
    }
  }
  // Trailers at the back of plants and big stores, tail to the wall, side by side where the yard has room for them and for whoever fetches them
  std::vector<const TownStalls *> rows;
  for (auto &r : gTown.stalls)
    if (r.p.x > t.x0 - 60 && r.p.y > t.z0 - 60 && r.p.x < t.x0 + Town::T + 60 && r.p.y < t.z0 + Town::T + 60) rows.push_back(&r);
  const vec3 H = VEH[VK_TRAILER].half;
  for (size_t id = 0; id < t.house.size(); id++) {
    const TownHouse &h = t.house[id];
    if ((h.kind != TB_PLANT && h.kind != TB_STORE) || h.p.size() < 4 || h.y0 > 0 || h.H < 4.5f) continue;
    float area = 0;
    for (size_t i = 0; i < h.p.size(); i++) {
      const vec2 a = h.p[i], b = h.p[(i + 1) % h.p.size()];
      area += (a.x * b.y - a.y * b.x) * .5f;
    }
    if (fabsf(area) < 1300) continue;
    Rng q((uint32_t)h.seed * 37 + (uint32_t)((int)floorf(h.p[0].x * 3) * 7919 + (int)floorf(h.p[0].y * 3)));
    if (q.chance(.5f)) continue;
    int n = 0;
    for (size_t i = 0; i < h.p.size() && !n; i++) {
      const vec2 A = h.p[i], B = h.p[(i + 1) % h.p.size()];
      const float L = len(B - A);
      if (L < 16 || (int)i == h.main) continue;
      const vec2 u = (B - A) * (1 / L), v = area > 0 ? vec2{u.y, -u.x} : vec2{-u.y, u.x};
      const auto fits = [&](float at) {
        const vec2 p = A + u * at + v * (H.x + .5f);
        for (float x = -H.x; x < H.x + 14; x += 1.9f)  // room before its nose too
          for (float z : {-1.7f, 0.f, 1.7f}) {
            const vec2 e = p + v * x + u * z;
            if (e.x < t.x0 || e.y < t.z0 || e.x > t.x0 + Town::T || e.y > t.z0 + Town::T) return false;
            const TownClass c = gTown.at(e.x, e.y);
            if (c != TC_LOT && c != TC_YARD && c != TC_PAVED && c != TC_GRAVEL) return false;
            for (auto *r : rows)
              if (const vec2 d = e - r->p; dot(d, r->u) > -.5f && dot(d, r->u) < r->n * TownStalls::W + .5f && dot(d, r->v) > -.8f && dot(d, r->v) < TownStalls::D + .8f) return false;
            for (auto &k : wall)
              if (&*k.h != &h && e.x > k.lo.x - 2 && e.y > k.lo.y - 2 && e.x < k.hi.x + 2 && e.y < k.hi.y + 2 && Kit::inWalls(e, u, {1, 1}, k.h->p)) return false;
          }
        if (Kit::inWalls(p + v * .3f, v, {H.x + .1f, H.z + .4f}, h.p)) return false;
        const auto hit = [&](vec2 e, float l, float w) { return fabsf(dot(e - p, v)) < H.x + l && fabsf(dot(e - p, u)) < H.z + w; };
        for (auto &f : t.fixed)
          if (hit(f.p, .6f, .6f)) return false;
        for (auto &f : t.tree)
          if (hit(f.p, .8f, .8f)) return false;
        for (int a_ = -1; a_ <= 1; a_++)
          for (int b_ = -1; b_ <= 1; b_++)
            for (int k : spotBin[(((int)floorf(p.x / 40) + a_) & 63) * 64 + (((int)floorf(p.y / 40) + b_) & 63)])
              if (!spot[k].home && (flies(spot[k].kind) || hit({spot[k].p.x, spot[k].p.z}, 3, 3))) return false;
        for (auto &k : out)
          if (hit({k.p.x, k.p.z}, k.kind == VK_TRAILER || k.kind == VK_SEMI ? H.x : 3, k.kind == VK_TRAILER || k.kind == VK_SEMI ? H.z + .3f : 3)) return false;
        return true;
      };
      const int most = 1 + q.i(4);
      for (float at = 2.6f + q.r(0, 3); at < L - 2.6f && n < most; at += 3.9f) {
        if (!fits(at)) continue;
        Spot o;
        o.kind = n && q.chance(.2f) ? VK_SEMI : VK_TRAILER;
        const vec2 p = A + u * at + v * (VEH[o.kind].half.x + .5f + (o.kind == VK_SEMI ? 5 : 0));
        o.p = {p.x, gTown.height(p.x, p.y), p.y};
        o.yaw = atan2f(v.y, v.x);
        o.locked = q.chance(.6f), o.home = true, o.lot = 0;
        cars.r = Rng(q.next());
        o.col = cars.paintFor(o.kind);
        o.id = PARKED + HOMES + ((uint32_t)Wrecks::id(t, (int)id) * 4 + n) % HOMES;
        out.push_back(o), n++;
      }
    }
  }
  cars.r = keep;
}
// Those of the tiles round c: near ones at once, the rest one at a time. True when there are new ones.
inline bool Traffic::driveways(vec3 c) {
  if (!gTown.on) return false;
  if (drove.empty()) drove.assign((size_t)gTown.nx * gTown.nz, 0);
  bool more = false;
  int far_ = 0;
  for (int b = gTown.iz(c.z - 300); b <= gTown.iz(c.z + 300); b++)
    for (int a = gTown.ix(c.x - 300); a <= gTown.ix(c.x + 300); a++) {
      uint8_t &k = drove[(size_t)b * gTown.nx + a];
      if (k) continue;
      const float x = gTown.x0 + a * Town::T, z = gTown.z0 + b * Town::T;
      const float dx = std::max({x - c.x, 0.f, c.x - x - Town::T}), dz = std::max({z - c.z, 0.f, c.z - z - Town::T});
      if (dx * dx + dz * dz > 200 * 200 && far_++) continue;
      k = 1;
      std::vector<Spot> mine;
      homeCars(a, b, mine);
      for (auto &o : mine) spot.push_back(o), bin((int)spot.size() - 1);
      more = true;
    }
  return more;
}
// Reuse a marked stall when it already has a car. Extra spaces come last.
inline void Traffic::dealers() {
  enum Range { Used, Family, Prestige, Truck };
  static const struct Row {
    float x, z, degrees, step;
    int n;
    Range range;
    bool front, marked;
  } rows[] = {
#include "dealer_rows.inc"
  };
  static constexpr int8_t types[][6] = {
      {VK_HATCH, VK_SEDAN, VK_SALOON, VK_COMPACT, VK_CROSS, VK_SUV},
      {VK_CROSS, VK_HATCH, VK_SALOON, VK_CROSS, VK_MINIVAN, VK_SALOON},
      {VK_SALOON, VK_SPORT, VK_CROSS, VK_SALOON, VK_SUV, VK_SPORT},
      {VK_PICKUP, VK_CROSS, VK_SUV, VK_PICKUP, VK_PICKUP, VK_SALOON}};
  static constexpr unsigned paint[] = {0xececea, 0x181a1d, 0x55595d, 0xf6f6f2, 0x9da1a4, 0x192944, 0x282a2e, 0x962328, 0x305879, 0xc5c6c8};
  const Town::Glance few;
  for (auto &r : rows) {
    const float yaw = r.degrees * PI / 180;
    const vec3 step = vec3{-sinf(yaw), 0, cosf(yaw)} * r.step;
    Rng q(4711 + (uint32_t)(&r - rows));
    int model = 0, colour = 0;
    for (int i = 0; i < r.n; i++) {
      const vec3 p = vec3{r.x, 0, r.z} + step * (float)i;
      int j = (int)spot.size();
      if (r.marked)
        for (int a = -1; a <= 1; a++)
          for (int b = -1; b <= 1; b++)
            for (int k : spotBin[(((int)floorf(p.x / 40) + a) & 63) * 64 + (((int)floorf(p.z / 40) + b) & 63)])
              if (spot[k].lot && !spot[k].kerb && len(flat(spot[k].p) - p) < .7f) j = k;
      const bool add = j == (int)spot.size();
      if (add) spot.emplace_back();
      Spot &o = spot[j];
      if (i % 7 == 0 || r.range == Used) model = q.i(6);
      if (i % 3 == 0 || r.range == Used) colour = q.i(10);
      o.kind = types[r.range][model];
      if (r.front && i % 5 == 0) {
        o.kind = r.range == Truck ? VK_PICKUP : r.range == Family ? VK_CROSS : VK_SPORT;
        colour = q.i(10);
      }
      o.col = rgb(paint[colour]);
      o.p = {p.x, gTown.height(p.x, p.z), p.z};
      o.yaw = yaw;
      o.locked = true;
      o.lot = 0;
      o.display = 1;
      o.id = PARKED + j;
      if (add) bin(j);
    }
  }
}
static bool dealerCar(uint32_t gen) {
  const size_t i = gen - Traffic::PARKED;
  return i < traffic.spot.size() && traffic.spot[i].id == gen && traffic.spot[i].display == 1;
}
inline void Traffic::init() {
  survey();
  const int nb = (int)gMap.block.size();
  std::vector<std::vector<Kit::Spot>> raw(nb);
  std::vector<std::vector<vec3>> shelter(nb);
  std::vector<std::vector<Kit::Item>> rack(nb);
  World::parallel(nb, [&](int i) {
    const Block &b = gMap.block[i];
    Kit::kerbSpots(b, raw[i]);
    for (auto &q : Kit::furnish(b, Kit::plan(b)).item)
      if (q.kind == PR_SHELTER)
        shelter[i].push_back(q.p);
      else if (q.kind == PR_BIKERACK)
        rack[i].push_back(q);
  });
  for (auto &v : shelter)
    for (vec3 p : v) {
      float s = 0;
      int l = gMap.nearest(p, &s, {0, 0, 0}, false, 12);
      if (l >= 0 && gMap.lane[l].right < 0 && s > (gMap.node[gMap.lane[l].n0].rx < 1 ? .5f : 14) && s < gMap.lane[l].len - (gMap.node[gMap.lane[l].n1].rx < 1 ? .5f : 8)) stops[l].push_back(s);
    }
  if (gTown.on)
    for (auto &q : townStops()) {
      float s = 0;
      const int l = gMap.nearest(q.p + q.n * 1.7f, &s, q.d, false, 12);
      if (l >= 0 && gMap.lane[l].right < 0 && s > (gMap.node[gMap.lane[l].n0].rx < 1 ? .5f : 14) && s < gMap.lane[l].len - (gMap.node[gMap.lane[l].n1].rx < 1 ? .5f : 8)) stops[l].push_back(s);
    }
  // the cars that stand at the kerbs: always the same ones, chosen by the place
  for (int i = 0; i < nb; i++) {
    const Block &b = gMap.block[i];
    Rng q(b.id * 977 + 131);
    const int ds = districtAt({(b.x0 + b.x1) * .5f, 0, (b.z0 + b.z1) * .5f});
    const bool posh = ds == DS_MIDTOWN || (ds == DS_UPPER && b.i >= A6), west = ds == DS_HELLS || ds == DS_PIERS, show = ds == DS_THEATER;
    int wide = 0;
    for (auto &k : raw[i]) {
      Spot o;
      o.p = k.p;
      o.yaw = k.yaw;
      if (wide > 0) {
        wide--;
        continue;
      }
      const float full = k.want == 1 ? .8f : k.want == 2 ? .72f : k.want == 3 ? .78f : ds == DS_PIERS ? .6f : .86f;
      if (!q.chance(full)) {
        if (k.want == 0 && q.chance(.45f)) {
          o.kind = (int8_t)(q.chance(west ? .5f : .25f) ? VK_CHOPPER : q.chance(.5f) ? VK_SPORTBIKE : VK_SCOOTER);
          vec3 rt{-sinf(k.yaw), 0, cosf(k.yaw)};
          o.p += rt * .15f;
          o.yaw += .95f;
        }
      } else if (k.want == 1)
        o.kind = VK_CAB;
      else if (k.want == 2)
        o.kind = (int8_t)(q.chance(.6f) ? VK_TRUCK : VK_VAN);
      else {
        const float f = q.f();
        struct {
          int k;
          float w;
        } t[] = {{VK_SEDAN, .40f},
                 {VK_COMPACT, west ? .24f : .17f},
                 {VK_SUV, posh ? .18f : .13f},
                 {VK_VAN, k.want == 3 ? .04f : .11f},
                 {VK_CAB, .055f},
                 {VK_MUSCLE, west ? .055f : .03f},
                 {VK_SPORT, posh          ? .045f
                            : k.want == 3 ? .035f
                            : show        ? .016f
                                          : .006f},
                 {VK_LIMO, k.want == 3 ? 0
                           : show      ? .035f
                           : posh      ? .03f
                                       : .002f},
                 {VK_POLICE, .008f}};
        float sum = 0, at = 0;
        for (auto &e : t) sum += e.w;
        o.kind = VK_SEDAN;
        for (auto &e : t) {
          at += e.w / sum;
          if (f < at) {
            o.kind = (int8_t)e.k;
            break;
          }
        }
      }
      if (o.kind == VK_LIMO && !spot.empty()) {
        Spot &z = spot.back();
        if (len(z.p - o.p) < 8 && z.kind >= 0)
          o.kind = VK_SEDAN;
        else
          wide = 1;
      }
      if (o.kind == VK_SEDAN && k.want == 0) o.p += vec3{-sinf(k.yaw), 0, cosf(k.yaw)} * q.r(-.12f, .10f);
      o.p += yawDir(k.yaw) * q.r(-.25f, .25f);
      if (k.want != 3) o.yaw += q.r(-.012f, .012f);
      o.locked = q.chance(posh ? .5f : .34f);
      spot.push_back(o);
    }
    for (auto &k : rack[i])
      for (int e = 0; e < 2; e++)
        if (q.chance(.6f)) {
          Spot o;
          vec3 f = yawDir(k.yaw);
          o.p = k.p + f * (e ? .75f : -.75f);
          o.yaw = k.yaw + PI / 2 + q.r(-.15f, .15f);
          o.kind = (int8_t)(q.chance(.8f) ? VK_BMX : VK_SCOOTER);
          spot.push_back(o);
        }
  }
  if (gTown.on) townSpots();
  if (gTown.on && gTown.file == "london-on")  // came to the fire in the old pit
    for (vec3 q : Kit::pitCars()) {
      Spot o;
      const float x = Kit::PIT_X + q.x, z = Kit::PIT_Z + q.y;
      o.p = {x, gTown.lift(x, z), z};
      o.yaw = q.z;
      o.kind = q.y > 5 ? VK_MUSCLE : VK_SUV;
      o.pit = true;
      spot.push_back(o);
    }
  Rng keep = cars.r;
  cars.r = Rng(5150);
  for (auto &o : spot)
    if (o.kind >= 0) o.col = o.medic ? MEDIC : cars.paintFor(o.kind);
  cars.r = keep;
  // A real vehicle on the showroom floor. Keep earlier parking numbers stable.
  if (gTown.on && gTown.file == "london-on") {
    const Mall &m = Mall::mason();
    for (auto &bay : m.bays) {
      if (bay.store.trade != 'A') continue;
      Spot o;
      mat4 frame = m.along(bay.a, bay.b);
      o.p = m.world((bay.a + bay.b) * .5f) + xdir(frame, {-2.2f, 0, -3.96f});
      o.yaw = atan2f(frame.m[2], frame.m[0]) + .66f;
      o.kind = VK_SALOON;
      o.col = rgb(0xc12528);
      o.locked = true;
      spot.push_back(o);
    }
  }
  for (auto &w : Golf::rows())
    for (int i = 0; i < w.n; i++) {
      Spot o;
      const vec2 p = w.at + w.step * (float)i;
      o.p = {p.x, gTown.height(p.x, p.y), p.y};
      o.yaw = w.yaw * PI / 180 + .02f * ((i * 7) % 3 - 1);
      o.kind = VK_CART;
      o.col = i % 5 == 2 ? BAGGED : CART_PAINT;
      o.golf = true;
      spot.push_back(o);
    }
  spotBin.assign(64 * 64, {});
  for (int i = 0; i < (int)spot.size(); i++)
    if (spot[i].id = PARKED + i; spot[i].kind >= 0) bin(i);
  if (gTown.on && gTown.file == "london-on") dealers();
  ag.assign(AG, Agent());
  cell.assign(1024, -1);
  rec.assign(FAR_N, {});
  recT.assign(FAR_N, -1e9f);
  ready = true;
}

// ---- who, where and how many -------------------------------------------------
// A day in a town where people drive to work: share of its worst quarter hour, by the hour. Saturdays and Sundays start late and have no rush.
// Checked against cars counted at a line across the road (word gate of linux/play.inc) times the City's daily volumes: the City has no hours, so those are the shares of Toronto's streets
// with 20,000 to 45,000 cars a day (Midblock Vehicle Volume Counts, open data, 760 weekdays of 221 places, 2015 on): 5.4 % of a day at noon, 7.4 at 17:00, 2.4 at 23:00. At 23:00 the main
// crossings have 0.8 to 1.0 of that, Friday and Saturday nights no more.
static float byClock(const float (&k)[24], float h) {
  h = fmodf(h + 24, 24.f);
  const int i = std::min(23, (int)h);
  return lerp(k[i], k[(i + 1) % 24], h - i);
}
static float townTraffic(float h, int day) {
  static const float work[24] = {.10f, .06f, .04f, .04f, .06f, .16f, .42f, .82f, .92f, .66f, .60f, .64f, .70f, .68f, .72f, .86f, .98f, 1, .78f, .56f, .44f, .34f, .24f, .16f},
                     rest[24] = {.16f, .11f, .07f, .04f, .04f, .07f, .14f, .24f, .36f, .50f, .62f, .70f, .74f, .74f, .72f, .70f, .66f, .60f, .52f, .44f, .36f, .30f, .25f, .20f};
  const int w = Env::weekday(day);
  return byClock(w == 0 || w == 6 ? rest : work, h);
}
static float lotsFull(float h) {
  static const float k[24] = {.13f, .11f, .10f, .10f, .10f, .12f, .20f, .45f, .80f, .95f, 1, 1, 1, 1, 1, .98f, .92f, .85f, .78f, .68f, .52f, .36f, .24f, .17f};
  return byClock(k, h);
}
static float homesFull(float h, int day) {  // share of the cars of a street that stand before their houses
  static const float work[24] = {.96f, .97f, .97f, .97f, .96f, .94f, .89f, .80f, .72f, .68f, .66f, .65f, .65f, .65f, .66f, .69f, .74f, .80f, .84f, .86f, .88f, .91f, .94f, .95f},
                     rest[24] = {.95f, .96f, .97f, .97f, .97f, .96f, .95f, .94f, .90f, .84f, .78f, .74f, .72f, .71f, .70f, .71f, .73f, .76f, .78f, .80f, .82f, .86f, .90f, .93f};
  const int w = Env::weekday(day);
  return byClock(w == 0 || w == 6 ? rest : work, h);
}
#include "kerb.h"
inline bool Traffic::wanted(const Spot &k) const { return k.golf ? k.clear != 0 && Golf::open() : k.lot && !k.home && !k.kerb && Kit::fairGround({k.p.x, k.p.z}) && Kit::fairDay() ? false : k.pit ? Kit::pitParty() : k.kerb ? k.clear != 0 && k.lot <= kerbFull(k.kerb, gEnv.hour, gEnv.day, k.p) * 255 : k.lot <= (k.home ? homesFull(gEnv.hour, gEnv.day) : lotsFull(gEnv.hour)) * 255; }
// Cars per metre of lane at this hour. Midtown is slow all day and only thins out in the small hours; the theatres keep their streets busy until midnight.
inline float Traffic::density(int id) const {
  if (geo[id].shut || geo[id].spare) return 0;
  const Lane &l = gMap.lane[id];
  const Road &q = gMap.road[l.road];
  vec3 m = l.p[l.p.size() / 2];
  const int ds = districtAt(m + vec3{0, 5, 0});
  const float h = gEnv.hour;
  auto peak = [&](float at, float wide) {
    float d = fabsf(wrapPi((h - at) * PI / 12)) * 12 / PI;
    return std::max(0.f, 1 - d * d / (wide * wide));
  };
  float day = .30f + .42f * smooth(5.5f, 7.5f, h) * smooth(24.5f, 20, h) + .28f * peak(8.6f, 2.4f) + .34f * peak(17.6f, 3.2f);
  const TownRoad *tr = gTown.on ? &gTown.road[l.road] : nullptr;  // roads of a pack keep their number
  if (tr) {
    day = 1.08f * townTraffic(h, gEnv.day);
    const float R = len(flat(m));
    if (tr->rank < 4 && R > 900) {  // in to work, home again
      const float in = -dot(norm(flat(l.p.back() - l.p[0])), flat(m) / R), w = Env::weekday(gEnv.day);
      if (w > 0 && w < 6) day *= 1 + .32f * in * (peak(8, 2.2f) - peak(17, 2.6f));
    }
    if (const int w = Env::weekday(gEnv.day - (h < 4)); tr->core() && w > 4) day = std::max(day, .42f * smooth(20, 22, h) + .42f * smooth(3, 1.8f, h));  // Friday and Saturday night down town
  }
  if (ds == DS_THEATER) day = std::max(day, .85f * smooth(17, 19, h) + .9f * smooth(1.8f, .3f, h));
  static const float per[] = {4.0f, 5.4f, 5.2f, 5.2f, 5.0f, 4.2f, 4.0f, 3.7f, 0, 2.0f, 3.0f, 0};
  float k = !tr ? per[ds] : tr->core() ? 3.6f : tr->rank < 2 ? 1.5f : tr->rank < 4 ? 2.6f : tr->town() ? .8f : .7f;
  if (!tr && q.kind == RK_STREET) k *= stHW(33) < q.hw ? .85f : ds == DS_HELLS || ds == DS_TURTLE ? .55f : .72f;
  if (q.kind == RK_BROADWAY) k *= 1.05f;
  if (l.spd > 16) k = std::min(k, 3.4f);
  if (tr && tr->rank > 1) k = std::min(k, 36 / l.spd);  // the faster the further apart: about 1300 an hour and lane at the worst of the day, more than its lights let through
  if (tr && geo[id].halt) k = std::min(k, tr->core() ? 1.4f : .8f);  // more than about 300 an hour do not get past a stop sign
  return k * day * .01f * geo[id].ease;
}
// Of the lane l: the road of the pack it runs along, or none.
static const TownRoad *townOf(const Lane &l) { return gTown.on && !l.link && l.road >= 0 && l.road < (int)gTown.road.size() ? &gTown.road[l.road] : nullptr; }
// The side of its road with a bicycle lane right beside it, 0 right of the road, 1 left; or -1.
static int bikeSide(const Lane &l) {
  const TownRoad *r = townOf(l);
  if (!r || l.bay) return -1;
  const int d = l.against;
  if (r->bike[d].kind && l.idx == (d ? r->back : r->fwd) - 1 - r->outside(d)) return d;
  return !r->back && l.left < 0 && r->bike[1].kind ? 1 : -1;
}
static bool hauled(const TownRoad *r) { return r && (r->rank < 3 || (r->rank == 3 && !r->back && r->fwd == 1)) && !r->core() && !r->low; }  // where tractors with trailers go
inline int Traffic::kindFor(int id) {
  const Lane &l = gMap.lane[id];
  const Road &q = gMap.road[l.road];
  const int ds = districtAt(l.p[l.p.size() / 2] + vec3{0, 5, 0});
  const float h = gEnv.hour;
  const bool night = h > 22 || h < 5.5f, work = h > 7 && h < 18, fast = l.spd > 16;
  //                          cab  sedan comp sport musc suv  limo police van truck bus tank heli plane sbike chop scoot bmx
  static const float city[] = {45, 17, 5, .7f, 1.8f, 7, 1.6f, 1.7f, 6.5f, 3.4f, 0, 0, 0, 0, 1.4f, 1.0f, 1.4f, 2.6f, 0},
                     hell[] = {33, 22, 9, .5f, 4, 9, .8f, 1.7f, 9, 5, 0, 0, 0, 0, 1.4f, 2.0f, 1.0f, 1.6f, 0},
                     nj[] = {3, 36, 17, 1.2f, 6, 18, .8f, 1.6f, 9, 6, 0, 0, 0, 0, 1.4f, 2.2f, .6f, 0, 0},
                     town[] = {1.0f, 19, 14, .5f, 1.4f, 30, .15f, .3f, 6.5f, 3.4f, 0, 0, 0, 0, 1.2f, 1.0f, 1.2f, 2.6f, 0};  // a city pack: people here drive themselves
  const float *t = gTown.on ? town : q.kind == RK_JERSEY ? nj : ds == DS_HELLS || ds == DS_PIERS || ds == DS_BRIDGE || ds == DS_TURTLE ? hell : city;
  float w[VK_N], sum = 0;
  for (int k = 0; k < VK_N; k++) w[k] = k < VK_CROSS ? t[k] : 0;
  if (gTown.on) {  // private cars and vans, some 85 in a hundred, by the same shares as those that stand
    fleet(w, whereIs(l.p[l.p.size() / 2]), h);
    static const int8_t own[] = {VK_CROSS, VK_SUV, VK_SALOON, VK_HATCH, VK_SEDAN, VK_COMPACT, VK_MUSCLE, VK_SPORT, VK_PICKUP, VK_MINIVAN, VK_VAN};
    for (int k : own) w[k] *= .714f;
    if (work) w[VK_VAN] *= 2.4f;  // at work all day, the others stand
  }
  if (l.right < 0 && (q.kind == RK_AVENUE || q.hw > 8) && !fast && ds != DS_JERSEY) w[VK_BUS] = transit.on || (gTown.on && h > 1 && h < 5.5f) ? 0 : night ? 3 : 11;  // with a timetable they come by that
  if (night) {
    w[VK_CAB] *= 1.4f;
    w[VK_BMX] = 0;
    w[VK_TRUCK] *= 1.3f;
  }
  if (!work) w[VK_VAN] *= .5f;
  if (ds == DS_THEATER) {
    w[VK_LIMO] *= h > 17 || h < 2 ? 5.f : 2.f;
    if (h > 17) w[VK_CAB] *= 1.25f;
  }
  if (ds == DS_MIDTOWN) w[VK_LIMO] *= 2.2f;
  if (ds == DS_GARMENT && work) w[VK_VAN] *= 2, w[VK_TRUCK] *= 2;
  if (fast || q.kind == RK_BRIDGE) w[VK_BMX] = 0, w[VK_SCOOTER] = 0, w[VK_CAB] *= .7f, w[VK_SEDAN] *= gTown.on ? 1.f : 1.5f;
  if (const TownRoad *t = townOf(l); t && (t->bike[0].kind || t->bike[1].kind)) w[VK_BMX] = bikeSide(l) < 0 || night ? 0 : 7;  // only from the lane beside the one for them
  if (std::string(q.name) == "EAST RIVER DR") w[VK_TRUCK] = w[VK_BUS] = 0;
  if (hero.heat > 0) w[VK_POLICE] = 0;
  const bool low = gTown.on && l.road >= 0 && l.road < (int)gTown.road.size() && gTown.road[l.road].low;
  if (low) w[VK_TRUCK] = w[VK_BUS] = 0;
  for (float x : w) sum += x;
  // A quarter of what goes on the 401 here are tractors with trailers, half of it at night; on the big roads out to the plants one in fifty
  if (const TownRoad *t = townOf(l); !geo[id].blind && hauled(t)) sum += w[VK_SEMI] = sum * (t->rank < 2 ? (l.left < 0 && l.right >= 0 ? .04f : night ? .9f : .33f) : work ? .02f : .012f);
  float f = r.f() * sum;
  for (int k = 0; k < VK_N; k++)
    if ((f -= w[k]) < 0) return k;
  return VK_CAB;
}
// Could the player notice something appearing at p? Behind him, round a corner or beyond reach he could not.
inline bool Traffic::seen(vec3 p, float reach) {
  const vec3 eye = hero.mode == PM_BOARD ? cam.eye : mcam.eye, q = p + vec3{0, 1.2f, 0}, d = q - eye;
  const float L = len(d);
  if (L > reach) return false;
  if (L < 16) return true;
  float c = dot(d, flat(hero.look)) / (L * std::max(.05f, len(flat(hero.look))));
  if (player.lookBack) c = -c;
  if (c < .52f) return false;
  return W.clear(eye, q);
}
// How fast he drives on this lane where nothing holds him up, on a dry road.
inline float Traffic::goes(const Agent &a, int id) const {
  const Lane &l = gMap.lane[id];
  const Geo &g = geo[id];
  if (a.bus >= 0 && g.post > 0) return busGoes(a, g.post) / 3.6f;
  if (a.zeal < 0 || g.post <= 0) return l.spd * a.pace;
  if (a.shy > 0) return std::max(g.post * .8f, g.post - a.shy) / 3.6f;
  // km/h over the limit, from the slowest of those who keep up to the fastest, by quarters
  static const float K[][5] = {{-1, 1, 2, 4, 7}, {2, 5, 7.5f, 11, 17}, {4, 9, 13, 18, 27}, {5, 11, 15, 19, 28}, {4, 9, 12, 16, 26}};
  const TownRoad *r = gTown.on && l.road >= 0 && l.road < (int)gTown.road.size() ? &gTown.road[l.road] : nullptr;
  const float *k = K[g.calm ? 0 : g.post < 45 || (g.post < 55 && r && r->rank > 4) ? 1 : g.post < 58 ? 2 : g.post < 68 ? 3 : 4];
  const float u = std::min(a.zeal, .999f) * 4, h = gEnv.hour, late_ = g.calm || (h > 5.5f && h < 22) ? 0.f : 3.f;
  const int i = (int)u;
  float v = g.post + lerp(k[i], k[i + 1], u - i) + late_;
  if (a.kind == VK_TRUCK || longNose(a.kind)) v = std::min(v - 3, 105.f);  // Ontario has them governed to that
  return v / 3.6f;
}
// Puts a new driver on a lane. open: even where the player can see it, for filling the streets at the start.
inline bool Traffic::put(int id, float s, bool open, int haul, int bus) {
  if (gMap.lane[id].red && (bus < 0 || gMap.lane[id].counter)) return false;
  bool plough = false;  // one about, two while it snows, on roads worth it and high enough
  if (!haul && bus < 0 && Snow::lies() && gTown.on && gMap.lane[id].road >= 0 && gMap.lane[id].road < (int)gTown.road.size() && r.chance(.12f)) {
    const TownRoad &q = gTown.road[gMap.lane[id].road];
    int n = 0;
    for (auto &o : ag) n += o.on && ploughs(o.kind, o.col);
    plough = q.rank > 1 && !q.low && n < (gEnv.wet > .5f ? 2 : 1);
  }
  const int kind = bus >= 0 ? VK_BUS : plough ? VK_WORK : haul ? VK_TRUCK : kindFor(id);
  const VehSpec &sp = VEH[kind];
  const Lane &l = gMap.lane[id];
  const bool rig = kind == VK_SEMI;
  const float back = rig ? RIG : sp.axF + sp.half.x;
  if (s < back + 2 || s > l.len - sp.half.x - 3) return false;
  vec3 p, d;
  eval(id, s - sp.axF, p, d);
  const vec3 rt{-d.z, 0, d.x};
  const float D = len(flat(p - hero.p));
  if (open && bus >= 0 && hero.veh < 0 ? over(p, d) : D < (open ? 13.f : 30.f)) return false;
  vec3 p2, d2;
  if (rig) eval(id, s - sp.axF - TOW + 2.85f, p2, d2);
  auto hits = [&](vec3 q, float hx, float hz) {
    vec3 e = q - p;
    if (const vec3 g = q - p2; rig && fabsf(g.y) < 4 && fabsf(dot(g, d2)) < 8.1f + hx + 2 && fabsf(dot(g, vec3{-d2.z, 0, d2.x})) < 1.3f + hz + .35f) return true;
    return fabsf(e.y) < 4 && fabsf(dot(e, d)) < sp.half.x + hx + 2.2f && fabsf(dot(e, rt)) < sp.half.z + hz + .35f;
  };
  int slot_ = -1;
  for (int i = 0; i < AG; i++) {
    const Agent &o = ag[i];
    if (!o.on) {
      if (slot_ < 0) slot_ = i;
      continue;
    }
    if (hits(o.p, VEH[o.kind].half.x, VEH[o.kind].half.z)) return false;
    if (vec3 u; o.rig && hits(trailer(o, u), 8.1f, 1.3f)) return false;
  }
  if (slot_ < 0) return false;
  for (auto &c : cars.v)
    if (c.on && (c.mode != VM_RAIL || c.guest) && hits(c.p, c.s().half.x, c.s().half.z)) return false;
  if (!open && D < SIGHT && (seen(p, SIGHT) || (rig && seen(p2, SIGHT)))) return false;
  float go = l.spd * (rig ? .92f : .75f);
  go = std::min(go, sqrtf(3.2f * std::max(0.f, l.len - s - 5)));
  for (int e = lo[id]; e < hi[id]; e++) {
    const Agent &o = ag[ord[e]];
    const float f = o.s - rearOf(o) - s - (sp.half.x - sp.axF), b = s - back - o.s - noseOf(o);
    if (o.s > s) {
      go = std::min(go, sqrtf(o.v * o.v + 3.2f * std::max(0.f, f - 2.5f)));
      break;
    }
    if (b < 3 + o.v * 1.1f + std::max(0.f, o.v * o.v - go * go) / 5) return false;
  }
  if (gTown.on)
    for (auto &c : cars.v)  // and for what stands in the lane without being a driver of it, the player above all: he can still stop behind that
      if (c.on && (c.mode != VM_RAIL || c.guest)) {
        const vec3 e = c.p - p, f = c.fwd();
        const float x = dot(e, d), cx = fabsf(dot(f, d)), cz = fabsf(dot(f, rt)), v = std::max(0.f, dot(c.v, d));
        if (x > 0 && x < 90 && fabsf(e.y) < 4 && fabsf(dot(e, rt)) < sp.half.z + c.s().half.z * cx + c.s().half.x * cz + .4f)
          go = std::min(go, sqrtf(v * v + 3.2f * std::max(0.f, x - sp.half.x - c.s().half.x * cx - c.s().half.z * cz - 2.5f)));
      }
  if (gTown.on)
    for (int k : geo[id].up)  // nor right in front of somebody who comes along from the piece before
      for (int e : {k, geo[k].from})
        if (e >= 0 && hi[e] > lo[e]) {
          const Agent &o = ag[ord[hi[e] - 1]];
          const float b = s - back + gMap.lane[k].len + (e == k ? 0 : gMap.lane[e].len) - o.s - noseOf(o), dv = std::max(0.f, o.v - go);
          if (b < 3 + o.v * 1.5f + dv * dv / 4) return false;
        }
  Agent &a = ag[slot_];
  a = Agent();
  a.on = true;
  a.kind = (uint8_t)kind;
  a.gen = ++cars.gens;
  if (rig) a.rig = true, a.tgen = ++cars.gens, a.tcol = r.chance(.8f) ? rgb(0xf2f3f3) : rgb(0xb4b9bd);
  a.col = gTown.on && kind == VK_VAN && r.chance(.03f) ? MEDIC : plough ? PLOUGH : haul ? HAULER[haul - 1] : cars.paintFor(kind);
  a.drv = kind == VK_POLICE ? DR_COP : DR_CIVIL;
  a.at = tick;
  a.plan[0] = id;
  a.s = s;
  a.bus = bus;
  extend(a, 0);
  a.rude = kind == VK_CAB ? r.r(.35f, 1) : kind == VK_LIMO || kind == VK_BUS ? r.r(0, .4f) : r.r(0, .8f);
  a.pace = r.r(.84f, 1.08f) + a.rude * .10f;
  a.head = lerp(1.45f, .75f, a.rude) * r.r(.9f, 1.1f);
  a.s0 = lerp(2.7f, 1.4f, a.rude);
  a.A = lerp(1.9f, 2.9f, a.rude);
  a.off = r.r(.75f, 1.9f);
  a.vacant = kind == VK_CAB && r.chance(gEnv.hour > 16 && gEnv.hour < 19 ? .15f : .45f);
  if (kind == VK_BUS || kind == VK_TRUCK) a.A = 1.15f, a.pace *= .84f, a.s0 += .5f;
  if (rig) a.A = .75f, a.pace *= .84f, a.s0 += 1.5f, a.head = std::max(a.head, 1.5f);
  a.blind = VEH[kind].cls == VC_CAR && kind != VK_BUS && !rig && !plough && !haul && r.chance(.02f);
  if (plough || haul) a.rude = 0, a.s0 = 4.5f;
  if (kind == VK_BMX) a.pace = r.r(6.5f, 8.2f) / l.spd, a.A = 1.4f, a.head = .5f, a.s0 = 1;
  if (kind == VK_SCOOTER) a.pace = std::min(a.pace, 11 / l.spd);
  if (kind == VK_SPORTBIKE || kind == VK_CHOPPER) a.A = 3.6f, a.head = .7f, a.pace += .15f;
  if (sp.cls != VC_CAR) a.s0 = 1.2f;
  if (gTown.on && sp.cls != VC_BICYCLE && kind != VK_SCOOTER && !plough && !haul) {
    const float u = r.f(), h = gEnv.hour;
    a.zeal = kind == VK_BUS ? (u < .12f ? a.A = 1.9f, r.r(.95f, 1) : r.r(.2f, .72f)) : kind == VK_TRUCK || rig ? u * .6f : u;
    if (kind != VK_BUS && kind != VK_CAB) a.rude = .8f * lerp(a.rude / .8f, u, .5f);
    int n = 0;
    for (auto &o : ag) n += o.on && learns(o.kind, o.col);
    if (kind == VK_HATCH && !n && h > 8.5f && h < 19.5f && !gEnv.lamps() && geo[id].post < 75 && r.chance(.05f)) {
      a.col = LEARNER;
      a.shy = r.r(2, 5), a.rude = 0, a.head = 2.2f, a.s0 = 3.4f, a.A = 1, a.off = 1.6f, a.blind = false;
    } else if (sp.cls == VC_CAR && kind != VK_BUS && kind != VK_POLICE && !rig && r.chance(.035f))
      a.shy = r.r(5, 12), a.rude = 0, a.head = 1.9f, a.s0 = 3, a.A = std::min(a.A, 1.6f), a.blind = false;
  }
  a.v = std::min(go, goes(a, id));
  a.lat = a.latT = a.home = homeOf(a);
  a.odo = r.r(0, 50);
  a.mindT = r.f();
  stand(a);
  return true;
}
// Axles on the path, the body between them. Used when a car first appears or comes back to its lane from nowhere.
inline void Traffic::stand(Agent &a) {
  const VehSpec &sp = VEH[a.kind];
  vec3 d, e;
  along(a, 0, a.F, d);
  a.F += vec3{-d.z, 0, d.x} * a.lat;
  along(a, sp.axR - sp.axF, a.T, e);
  a.T += vec3{-e.z, 0, e.x} * a.lat;
  a.dir = norm(a.F - a.T);
  a.T = a.F - a.dir * (sp.axF - sp.axR);
  a.p = a.T - a.dir * sp.axR;
  if (a.rig) along(a, sp.axR - sp.axF - TOW, a.U, e), drag(a);
}
// The axles of the trailer follow the coupling, which sits right over those of the tractor.
inline void Traffic::drag(Agent &a) {
  const vec3 d = a.T - a.U;
  const float h = std::max(.1f, len(flat(d)));
  a.U = {a.T.x - d.x / h * TOW, a.U.y, a.T.z - d.z / h * TOW};
  if (geo[a.plan[0]].level && (a.back[0] < 0 || geo[a.back[0]].level) && (a.back[1] < 0 || geo[a.back[1]].level)) a.U.y = a.T.y;
  else if (const float y = W.ground(a.U.x, a.U.z, a.U.y + 1).y; fabsf(y - a.T.y) < 2.2f) a.U.y = y;
  else a.U.y = clampf(a.U.y, a.T.y - 1, a.T.y + 1);
}
// He drives no more: his trailer stays, on the coupling or off it.
inline void Traffic::loosen(Agent &a) {
  if (a.tail >= 0 && slot[a.tail] == a.tgen) slot[a.tail] = 0;
  if (a.tail >= 0 && cars.v[a.tail].on && cars.v[a.tail].gen == a.tgen) {
    stray.push_back({a.tail, a.tgen, gTime});
    if (cars.v[a.tail].mode == VM_RAIL) cars.v[a.tail].mode = VM_SIM, cars.v[a.tail].lane = -1;
  }
  a.tail = -1, a.rig = false;
}
inline void Traffic::drop(Agent &a) {
  if (a.tail >= 0) {
    if (slot[a.tail] == a.tgen && cars.v[a.tail].on && cars.v[a.tail].gen == a.tgen) cars.remove(a.tail);
    slot[a.tail] = 0, a.tail = -1;
  }
  if (a.car >= 0 && slot[a.car] == a.gen && cars.v[a.car].on && cars.v[a.car].gen == a.gen) cars.remove(a.car);
  if (a.car >= 0) slot[a.car] = 0;
  a.on = false;
  a.car = -1;
}
inline void Traffic::release(int car) {
  for (auto &a : ag)
    if (a.on && a.car == car) {
      loosen(a);
      slot[car] = 0;
      a.on = false;
      a.car = -1;
      Vehicle &c = cars.v[car];
      if (c.mode == VM_RAIL) c.mode = VM_SIM;
      c.lane = -1;
      c.in = VehCtl();
    }
}
inline void Traffic::sweep(vec3 p, float R) {
  for (auto &a : ag)
    if (a.on && len(a.p - p) < R) drop(a);
}

// The player has been moved: start again around the new place, with queues at the lights as if it had always been there.
inline void Traffic::reset(vec3 c) {
  for (auto &a : ag)
    if (a.on) {
      if (a.car >= 0 && a.car == hero.veh)
        loosen(a), slot[a.car] = 0, a.on = false;
      else
        drop(a);
    }
  for (auto &o : spot)
    if (o.car >= 0) {
      Vehicle &v = cars.v[o.car];
      if (v.on && slot[o.car] && o.car != hero.veh) cars.remove(o.car);
      slot[o.car] = 0;
      o.car = -1;
    }
  mid = spotMid = {1e6f, 0, 0};
  act.clear();
  jam = 0;
  coverage(c);
  for (int pass = 0; pass < 3; pass++)
    for (auto &q : act) {
      const float n = q.want * ease * (q.b - q.a) / 3;
      int k = (int)n + (r.f() < n - (int)n);
      while (k-- > 0) put(q.lane, r.r(q.a + 4, q.b - 4), true);
    }
  const float dt = .1f;
  for (int k = 170; k-- > 0;) {
    clock_ = gTime - k * dt;
    sort();
    obstacles();
    for (int i = 0; i < AG; i++)
      if (ag[i].on) {
        think(i);
        move(i, dt);
        if ((k + i) % 3 == 0) ponder(i, .3f);
      }
  }
  clock_ = gTime;
  for (auto &a : ag) {
    a.at = tick;
    a.wait = std::min(a.wait, 3.f);
  }
  if (transit.on) sort(), busFill();
}
// The lanes in reach and how many cars each should carry. The road the player is on, and what he can look along, gets its full share.
inline void Traffic::coverage(vec3 c) {
  if (len(flat(c - mid)) < 18 && actT > 0) return;
  mid = c;
  actT = 6;
  std::vector<int> ln;
  gMap.around(c, SIGHT + 20, ln);
  act.clear();
  float sum = 0;
  for (int id : ln) {
    const Lane &l = gMap.lane[id];
    vec3 a = l.p[0], b = l.p.back();
    float d = INF;
    for (auto &q : l.p) d = std::min(d, len(flat(q - c)));
    if (d > SIGHT + 20 || l.len < 16 || l.bay || l.red) continue;
    const bool sight = fabsf(cross(norm(flat(b - a)), flat(c - a)).y) < 24 || d < 100;
    float w = density(id) * (sight ? 1.f : .5f);
    if (geo[id].out < INF) w *= smooth(60, 480, geo[id].out - l.len * .5f);
    Act q{id, w, 0, l.len};
    if (gTown.on && l.len > 150) {
      const auto in = [&](float s) { return len(flat(gMap.at(id, s) - c)) < SIGHT + 20; };
      while (q.a < l.len - 30 && !in(q.a)) q.a += 10;
      while (q.b > q.a + 20 && !in(q.b)) q.b -= 10;
    }
    act.push_back(q);
    sum += w * (q.b - q.a);
  }
  const float most = AG * .9f;
  if (sum > most)
    for (auto &q : act) q.want *= most / sum;
}
inline void Traffic::refill(vec3 c) {
  // jam: share of drivers who have been standing for long without a red light. The more it is, the fewer come and the sooner those out of sight leave, so that
  // a full junction clears again. Every lane has its own share, but lanes that a green light has just emptied would draw in more and more cars, so there is a
  // limit for all of them together too. A chase empties the streets: people hear it coming
  if (gTown.on && tick % 60 == 0) {  // over all of them, or it would take minutes to notice that the queue is gone
    int on = 0, held = 0;
    for (auto &o : ag) on += o.on && o.st == T_DRIVE, held += o.on && o.st == T_DRIVE && o.wait > 12;
    jam += ((float)held / std::max(on, 20) - jam) * .1f;
  }
  if (tick % 60 == 0) leaving = (int)std::count_if(ag.begin(), ag.end(), [](const Agent &o) { return o.on && o.halt == H_LEAVE; });
  coverage(c);
  if (act.empty()) return;
  const float few = ease * (1 - .6f * sat(jam * 8 - .1f)) * (hero.heat > 2 ? .38f : hero.heat > 1 ? .55f : 1.f), soon = 1 + 2.5f * sat(jam * 8 - .1f);
  float all = 0;
  for (auto &q : act) all += q.want * (q.b - q.a);
  all = (all * 1.2f + (gTown.on ? 8 : 60)) * few;
  for (int k = 0; k < 4 && ord.size() < all; k++) {
    const Act &q = act[r.i((int)act.size())];
    const float L = q.b - q.a, n = (float)(hi[q.lane] - lo[q.lane]);
    if (n + r.f() > q.want * L * few) continue;
    float held = 0;
    for (int e = lo[q.lane]; e < hi[q.lane]; e++) held += ag[ord[e]].wait;
    if (held > 5 * n && n > 1) continue;
    float s = q.a + r.r(4, L - 4);
    if (gTown.on && L > 150)  // a highway lies open as far as one sees: they come from where that ends, or hardly any would ever get there
      for (int e = 0; e < 12; e++) {
        const float x = q.a + r.r(4, L - 4);
        vec3 d;
        const vec3 p = flat(gMap.at(q.lane, x, &d) - c);
        if (const float D = len(p); D > SIGHT && D < GONE && dot(p, d) < 0) {
          s = x;
          break;
        }
      }
    if (const float left = geo[q.lane].out - s; (left < 480 && r.f() > smooth(60, 480, left)) || (left < 1200 && leaving > 3)) continue;  // enough of them stand there already
    if (put(q.lane, s, false)) {
      sort();
      break;
    }
  }
  Agent &a = ag[tick % AG];
  if (!a.on || a.st != T_DRIVE) return;
  const float d = len(flat(a.p - c));
  const bool clean = a.car < 0 || (!cars.v[a.car].mission && !cars.v[a.car].stolen);
  if (!clean) return;
  if (learns(a.kind, a.col) && gEnv.lamps() && d > 60 && !shown(a)) return drop(a);
  if (const float left = geo[a.plan[0]].out - a.s; left < (leaving > 3 ? 1200 : 480) && (leaving > 3 || a.halt == H_LEAVE || r.f() > smooth(60, 480, left)) && !shown(a, SIGHT)) return drop(a);
  if (a.bus >= 0) return;  // buses.h sees to it
  if (rounds.keeps(a) && d < GONE) return;  // it and its crew go together, and out of sight for good
  const float w = a.wait * soon;
  if (!gTown.on) jam += ((a.wait > 12) - jam) * .0015f;
  if (d > GONE || (d > (hero.heat > 1 ? 60 : 110) && ord.size() > all * 1.06f && !shown(a)) || (d > 120 && w > 10 && !shown(a)) ||
      (d > 60 && a.slow > 48 && !shown(a)) || (d > 90 && w > 22 && !shown(a)) || (d > 45 && w > 45 && !shown(a)) ||
      (d > 170 && gMap.lane[a.plan[0]].link == false && hi[a.plan[0]] - lo[a.plan[0]] > 3 + 26 * gMap.lane[a.plan[0]].len * .01f && !shown(a)))
    drop(a);
}

// ---- the tick ----------------------------------------------------------------
// Agents in the order they stand on their lanes. The order hardly changes from tick to tick, so sorting by insertion is next to free.
inline void Traffic::sort() {
  for (int l : touched) lo[l] = hi[l] = 0;
  touched.clear();
  static std::vector<uint8_t> has;
  has.assign(AG, 0);
  size_t n = 0;
  for (int i : ord)
    if (ag[i].on && ag[i].st == T_DRIVE) ord[n++] = i, has[i] = 1;
  ord.resize(n);
  for (int i = 0; i < AG; i++)
    if (ag[i].on && ag[i].st == T_DRIVE && !has[i]) ord.push_back(i);
  auto less = [&](int a, int b) {
    const Agent &x = ag[a], &y = ag[b];
    return x.plan[0] != y.plan[0] ? x.plan[0] < y.plan[0] : x.s < y.s;
  };
  for (size_t i = 1; i < ord.size(); i++) {
    int v = ord[i];
    size_t j = i;
    while (j > 0 && less(v, ord[j - 1])) {
      ord[j] = ord[j - 1];
      j--;
    }
    ord[j] = v;
  }
  for (size_t i = 0; i < ord.size();) {
    int l = ag[ord[i]].plan[0];
    size_t j = i;
    while (j < ord.size() && ag[ord[j]].plan[0] == l) j++;
    lo[l] = (int)i;
    hi[l] = (int)j;
    touched.push_back(l);
    i = j;
  }
}
// Everything a driver must not run into, hashed by place.
inline void Traffic::obstacles() {
  asks.clear();
  for (int i : ord)
    if (Agent &a = ag[i]; a.askLane >= 0) {
      if (a.wait < 1 && geo[a.plan[0]].into != a.askLane) {
        a.askLane = -1;
        a.asked = 0;
        continue;
      }
      const Lane &l = gMap.lane[a.askLane];
      asks.push_back({a.askLane, i, a.s * l.len / gMap.lane[a.plan[0]].len - rearOf(a)});
    }
  ob.clear();
  for (int i = 0; i < AG; i++)
    if (const Agent &a = ag[i]; a.on && (a.st == T_DRIVE || a.st == T_YARD)) {
      const VehSpec &s = VEH[a.kind];
      ob.push_back({a.p, a.dir, a.dir * a.v, s.half.x, s.half.z, i, -1});
      if (a.rig) {
        vec3 d;
        const vec3 p = trailer(a, d);
        ob.push_back({p, d, d * a.v, VEH[VK_TRAILER].half.x, VEH[VK_TRAILER].half.z, i, -1});
      }
    }
  for (auto &c : cars.v)
    if (c.on && (c.mode != VM_RAIL || c.guest)) ob.push_back({c.p, norm(flat(c.fwd())), c.v, c.s().half.x, c.s().half.z, 1000 + c.id, -1});
  if (recd.count) {
    const Snap &s = recd.at(recd.count - 1);
    for (int i = 0; i < NPC_N; i++) {
      const NpcS &n = s.npc[i];
      if (n.id < 0 || n.pose == PK_DRIVE || n.pose == PK_ENTER) continue;
      vec3 f = yawDir(n.yaw);
      ob.push_back({n.p, f, f * n.speed, .3f, .3f, 2000 + i, -1});
    }
  }
  if (dot(onCross, onCross) > 0) {  // and the next steps with it: nobody cuts in before her. Not where a car stands already, it is to drive on
    const vec3 w = flat(crossTo - onCross), u = norm(w);
    for (float k : {0.f, 1.5f, 3.f}) {
      const vec3 p = onCross + u * k;
      if (k > len(w) || (k > 0 && life.carAt(p, .4f) >= 0)) break;
      ob.push_back({p, {1, 0, 0}, {0, 0, 0}, .5f, .5f, 3001, -1});
    }
  }
  if (!hero.riding() && hero.mode != PM_SWIM && hero.mode != PM_RIDE) {
    const float r = gear.on(Gear::SHINE) && gEnv.lamps() ? 1.2f : .32f;  // seen from further off, and passed with more room
    ob.push_back({hero.p, yawDir(hero.yaw), hero.v, r, r, 3000, -1});
  }
  std::fill(cell.begin(), cell.end(), -1);
  for (int i = 0; i < (int)ob.size(); i++) {
    int k = ((int)floorf(ob[i].p.x / 20) & 31) * 32 + ((int)floorf(ob[i].p.z / 20) & 31);
    ob[i].next = cell[k];
    cell[k] = i;
  }
}
// Keep riding on the Parkway at forks. Stop where it meets the street.
static int onward(int id) {
  const auto &l = life.at(id);
  int best = -1;
  float straight = .45f;
  const auto &out = life.net.node[l.b].out;
  for (int i : out) {
    const auto &q = life.at(i);
    if (q.trail == 3 && dot(l.d, q.d) > straight) best = i, straight = dot(l.d, q.d);
  }
  if (best < 0)  // over a short piece between two of its ends
    for (int i : out) {
      const auto &q = life.at(i);
      if (q.kind != WalkNet::PATH || q.trail == 3 || q.len > 8 || dot(l.d, q.d) <= straight) continue;
      for (int j : life.net.node[q.b].out)
        if (life.at(j).trail == 3 && dot(q.d, life.at(j).d) > .3f) best = i;
    }
  return best;
}
inline void Traffic::parkway(vec3 c, bool fresh) {
  if (gTown.file != "london-on" || gEnv.night() > .25f || gEnv.rain > .55f || gEnv.snow > .1f) return;
  Rng lot(life.net.cellOf(c) + gEnv.day * 31 + (int)gEnv.hour * 347);
  const float chance = lot.f();
  int path = -1;
  float s = 0, best = 150;
  Rng pick(tick + 313);
  life.net.near(c, 150, [&](int i) {
    const auto &l = life.at(i);
    if (l.trail != 3 || l.len < 8 || life.footfall(l.p, l) * .46f < chance) return;
    const float u = pick.r(2, l.len - 2);
    const vec3 p = l.p + l.d * u;
    const float d = len(p - c);
    if (d < (fresh ? 14 : 55) || d >= best || (!fresh && life.seen(p))) return;
    const int way = dot(p - c, l.d) > 0 ? l.rev : i;
    const float at = way == i ? u : l.len - u;
    float reach = l.len - at;
    for (int j = onward(way); j >= 0 && reach < 65; j = onward(j)) reach += life.at(j).len;
    if (reach < 65 || life.crowded(p, 4) || Life::blocked(p, 1)) return;
    path = way, s = at, best = d;
  });
  if (path < 0) return;
  const auto &l = life.at(path);
  const vec3 F = life.spot(l, s, .53f);
  if (!fresh && life.seen(F - l.d * VEH[VK_BMX].axF)) return;
  Agent *space_ = nullptr;
  for (auto &o : ag) {
    if (!o.on) space_ = &o;
    else if (o.path >= 0 || len(o.p - F) < 6) return;
  }
  for (auto &v : cars.v) if (v.on && len(v.p - F) < 6) return;
  if (!space_ || geo.empty()) return;
  Agent &a = *space_;
  a = Agent();
  a.on = true, a.st = T_YARD, a.kind = VK_BMX, a.path = path;
  a.plan[0] = 0, a.at = tick, a.gen = ++cars.gens, a.col = cars.paintFor(VK_BMX);
  a.pace = pick.r(4.4f, 5.5f), a.want = a.pace, a.v = fresh ? 2.5f : a.pace, a.s = s, a.lat = a.latT = std::min(l.hi, .53f);
  a.dir = l.d, a.F = F, a.p = F - a.dir * VEH[VK_BMX].axF, a.T = a.p + a.dir * VEH[VK_BMX].axR;
  if (fresh && best < 55) wake((int)(space_ - ag.data()));  // Give arriving walkers a bike to steer clear of.
}
inline void Traffic::pedal(Agent &a, float dt) {
  a.wait = a.v < .1f ? a.wait + dt : 0;
  if ((tick & 7) == 0) {
    if ((len(a.p - hero.p) > 155 || a.wait > 6 || gEnv.night() > .25f) && !life.seen(a.p)) return drop(a);
    float gap = 16, width = .55f;
    int j = a.path;
    float s = a.s;
    pn = 0;
    px_[1] = 1;
    for (; pn < 16; pn++, s++) {
      while (j >= 0 && s > life.at(j).len) s -= life.at(j).len, j = onward(j);
      if (j < 0) { gap = pn - 1.f; break; }
      const auto &l = life.at(j);
      pp[pn] = l.p + l.d * s, pd[pn] = l.d;
      if (pn < 6) width = std::min(width, l.hi);
      if (Life::blocked(life.spot(l, s, a.lat), .32f)) gap = std::min(gap, pn - .5f);
    }
    gather_(a, 16);
    const Hit right = probe(a, width, .06f);
    a.latT = width;
    float clear = right.d;
    if (right.d < 8 || a.lat < 0) {
      const Hit left = probe(a, -width, .06f);
      if (left.d > right.d + 2) a.latT = -width, clear = left.d;
    }
    a.want = std::min(a.pace, sqrtf(5 * std::max(0.f, std::min(gap, clear) - 2.f)));
  }
  if (const auto &l = life.at(a.path); a.wait > 1 && l.len - a.s < 4.5f && onward(a.path) < 0) {  // the end of the path: he turns the bike about and rides back
    const float yaw = Life::toYaw(a.dir), off = wrapPi(Life::toYaw(l.d * -1.f) - yaw), wb = VEH[VK_BMX].axF - VEH[VK_BMX].axR;
    const vec3 to = yawDir(yaw + clampf(off, -1.7f * dt, 1.7f * dt)) * wb;
    a.T = {a.F.x - to.x, a.T.y, a.F.z - to.z}, a.v = 0;
    if (fabsf(off) < .05f) a.path = l.rev, a.s = l.len - a.s, a.lat = -a.lat, a.wait = 0;
    return axles(a, a.dir, dt);
  }
  a.v += clampf(a.want - a.v, -4 * dt, 1.4f * dt);
  a.lat += clampf(a.latT - a.lat, -dt, dt);
  a.odo += a.v * dt, a.s += a.v * dt;
  while (a.s > life.at(a.path).len) {
    const int j = onward(a.path);
    if (j < 0) { a.v = 0, a.s = life.at(a.path).len; break; }
    a.s -= life.at(a.path).len, a.path = j;
  }
  const auto &l = life.at(a.path);
  a.F = life.spot(l, a.s, a.lat);
  a.T.y = a.F.y - l.d.y * (VEH[VK_BMX].axF - VEH[VK_BMX].axR);
  axles(a, l.d, dt);
}
inline void Traffic::step(float dt, vec3 c) {
  if (!ready) init();
  tick++;
  clock_ = gTime;
  actT -= dt;
  const bool fresh = len(flat(c - last)) > 60;
  if (fresh) reset(c);
  if (fresh || tick % 240 == 0) parkway(c, fresh);
  last = c;
  hear(c);
  for (int i = 0; i < AG; i++) {
    Agent &a = ag[i];
    if (!a.on || a.car < 0) continue;
    Vehicle &v = cars.v[a.car];
    if (!v.on || v.gen != a.gen) {
      loosen(a);
      slot[a.car] = 0;
      a.on = false;
      continue;
    }
    if (v.driver == DR_PLAYER || v.stolen || v.mission) {
      loosen(a);
      slot[a.car] = 0;
      stray.push_back({a.car, a.gen, gTime});
      a.on = false;
      continue;
    }
    if (a.tail >= 0) {
      Vehicle &t = cars.v[a.tail];
      if (!t.on || t.gen != a.tgen || !cars.mate(v)) loosen(a), v.mode = VM_SIM;  // torn off
      else if (t.mode != VM_RAIL && v.mode == VM_RAIL) v.mode = VM_SIM, v.lane = -1, v.in = VehCtl(), v.in.brk = 1;
    }
    if ((a.st == T_DRIVE || a.st == T_YARD) && v.mode != VM_RAIL) {
      a.st = T_HIT;
      a.tm = 0;
      a.wait = 0;
    }
  }
  if (transit.on) busStep(dt);
  sort();
  obstacles();
  for (int i = 0; i < AG; i++) {
    Agent &a = ag[i];
    if (!a.on) continue;
    if (a.st == T_YARD) {
      if (a.path >= 0) pedal(a, dt), a.at = tick;
      else if (a.car >= 0 || !((tick + i) & 3)) busYard(i, a.car >= 0 ? dt : (tick - a.at) * dt), a.at = tick;
      if (a.on && a.car >= 0) sync(i, dt);
      continue;
    }
    if (a.st != T_DRIVE) {
      crashed(i, dt);
      continue;
    }
    const int ph = (int)((tick + i) & 3);
    if (a.car >= 0) {
      if (ph & 1) think(i);
      move(i, dt);
      sync(i, dt);
    } else if (!ph) {
      think(i);
      move(i, (tick - a.at) * dt);
    }
    a.at = a.car >= 0 || !ph ? tick : a.at;
    if (((tick + i) & 31) == 0 && ag[i].on) ponder(i, 32 * dt);
  }
  refill(c);
  if ((tick & 3) == 0) {
    promote(c);
    record();
  }
  if (tick % 5 == 0) parked(c);
}

// ---- which of them are real --------------------------------------------------
// The nearest drivers hold slots in `cars`. Either side of the border looks the same, so this may happen in plain sight.
inline bool Traffic::wake(int i) {  // a driver gets a real car. False: no place left
  Agent &a = ag[i];
  int free_ = 0;
  for (auto &v : cars.v) free_ += !v.on;
  if (free_ <= KEEP + a.rig) return false;
  if (a.at != tick && a.st == T_DRIVE) {
    move(i, (tick - a.at) * DT);
    a.at = tick;
  }
  const int car = cars.spawn(a.kind, a.p, atan2f(a.dir.z, a.dir.x), VM_RAIL, a.col);
  if (car < 0) return false;
  Vehicle &v = cars.v[car];
  v.gen = a.gen;
  v.driver = a.drv;
  v.engine = VEH[a.kind].cls != VC_BICYCLE;
  a.car = car;
  slot[car] = a.gen;
  for (int k = 0; k < 4; k++) v.spin[k] = a.odo / v.s().wheelR, v.contact[k] = true;
  if (a.rig) {
    a.tail = cars.hang(car, a.tcol);
    cars.v[a.tail].gen = slot[a.tail] = a.tgen;
    cars.couple(car, a.tail);
    for (int k = 0; k < 4; k++) cars.v[a.tail].spin[k] = v.spin[k], cars.v[a.tail].contact[k] = true;
  }
  sync(i, DT);
  return true;
}
inline void Traffic::promote(vec3 c) {
  int other = 0;
  for (auto &v : cars.v) other += v.on && !slot[v.id];
  const int room = std::max(0, std::min(VEH_MAX - KEEP - other, +DRIVE)), most = std::max(0, room - std::min(kerb, room / 3));
  const vec3 q = c + flat(hero.v) * .7f;
  static std::vector<std::pair<float, int>> o;
  o.clear();
  for (int i = 0; i < AG; i++) {
    Agent &a = ag[i];
    if (!a.on) continue;
    float d = len(a.p - q);
    if (a.car >= 0) d = (a.st != T_DRIVE && a.st != T_YARD) || cars.v[a.car].health < .97f || cars.v[a.car].dent >= 0 ? d * .4f : d * .85f;
    if (d < 150)
      o.push_back({d, i});
    else if (a.car >= 0)
      o.push_back({1e4f + d, i});
  }
  std::sort(o.begin(), o.end());
  int left = most;
  for (auto &e : o) {
    Agent &a = ag[e.second];
    if (e.first < 1e4f && left > a.rig) {
      left -= 1 + a.rig;
      continue;
    }
    if (a.car < 0) continue;
    Vehicle &v = cars.v[a.car];
    if ((a.st != T_DRIVE && a.st != T_YARD) || v.health < .97f || v.dent >= 0 || v.broken || v.driver < 0) {
      if (e.first > 90 && !shown(a))
        drop(a);
      else
        left--;
      continue;
    }
    if (a.tail >= 0) {
      const Vehicle &t = cars.v[a.tail];
      if (t.health < .97f || t.dent >= 0 || t.broken) {
        if (e.first > 90 && !shown(a)) drop(a);
        else left -= 2;
        continue;
      }
      slot[a.tail] = 0, cars.remove(a.tail), a.tail = -1;
    }
    slot[a.car] = 0;
    cars.remove(a.car);
    a.car = -1;
  }
  left = most;
  for (auto &e : o) {
    Agent &a = ag[e.second];
    if ((left -= 1 + a.rig) < 0 || e.first >= 1e4f) break;
    if (a.car < 0 && !wake(e.second)) break;
  }
}
// Whether two bodies meet as seen from above, by their boxes. f, g: which way they face, h, w: their halves.
static bool meet(vec3 p, vec3 f, vec3 h, vec3 q, vec3 g, vec3 w) {
  const vec3 r{-f.z, 0, f.x}, s{-g.z, 0, g.x}, d = flat(q - p);
  for (vec3 a : {f, r, g, s})
    if (fabsf(dot(d, a)) > h.x * fabsf(dot(f, a)) + h.z * fabsf(dot(r, a)) + w.x * fabsf(dot(g, a)) + w.z * fabsf(dot(s, a))) return false;
  return true;
}
// For a film: only the spaces its recording brought along, each as it was then.
inline void Traffic::kerbs(vec3 c) {
  near_.clear();
  for (int i = 0; i < (int)spot.size(); i++)
    if (len(flat(spot[i].p - c)) < 270) near_.push_back(i);
}
// Nobody drives on in that.
static bool broke(const Vehicle &c) { return c.health < .22f || c.fireT > 0 || c.wrecked || c.up().y < .5f || c.broken >> VP_WHEEL_FL & 15; }
static bool inLane(const Vehicle &c) { return gMap.nearest(c.p, nullptr, {0, 0, 0}, true, 2.5f) >= 0; }
// The kerb. A space keeps its car; when somebody drives it away the space stays empty for a while.
inline bool Traffic::set(Spot &k) {  // a parked car becomes real, unless something stands in its place. False: no place left
  int free_ = 0;
  for (auto &v : cars.v) free_ += !v.on;
  if (free_ <= KEEP) return false;
  const vec3 p = k.p;
  bool taken = len(flat(hero.p - p)) < 1.2f && !hero.riding();
  for (auto &v : cars.v)
    if (v.on && fabsf(v.p.y - p.y) < 3 && len(flat(v.p - p)) < VEH[k.kind].half.x + v.s().half.x + 2) taken |= meet(p, yawDir(k.yaw), VEH[k.kind].half, v.p, norm(flat(v.fwd()) + vec3{1e-4f, 0, 0}), v.s().half);
  if (taken) {
    if (len(flat(hero.p - p)) < 1.2f && !hero.riding()) k.gone = gTime;
    return true;
  }
  const int i = cars.spawn(k.kind, p, k.yaw, VM_PARKED, k.col);
  if (i < 0) return false;
  if (k.kind == VK_TANK && rollerSite(p.x, p.z)) cars.v[i].q = qaxis({0, 1, 0}, -k.yaw);  // level slab above the sloping lawn
  cars.v[i].gen = k.id;
  if (k.gone > 0) holes.healed(k.id, k.gone + 900);  // another car than the one that was shot at here
  cars.v[i].locked = k.locked, cars.v[i].kept = k.kept;
  k.car = i;
  slot[i] = k.id;
  return true;
}
// Before his shell or bullet flies: the first car it would meet that is only drawn becomes real, however far.
inline void Traffic::harden(vec3 o, vec3 d, float far_) {
  int driver = -1, space = -1;
  const auto meets = [&](int kind, vec3 p, vec3 f) {
    const float t = dot(p - o, d);
    if (t < 0 || t > far_ + VEH[kind].half.x || len(p + vec3{0, VEH[kind].cy, 0} - o - d * t) > VEH[kind].half.x + 1) return false;
    Vehicle c;
    c.kind = kind, c.p = p, c.q = qbasis(f, norm(projPlane({0, 1, 0}, f)));
    const float l = carRay(c, o, d, far_);
    return l < far_ && (far_ = l, true);
  };
  for (int i = 0; i < AG; i++)
    if (const Agent &a = ag[i]; a.on && a.car < 0) {
      vec3 f;
      if (meets(a.kind, a.p, a.dir)) driver = i;
      if (a.rig && meets(VK_TRAILER, trailer(a, f), f)) driver = i;
    }
  for (int i : near_)
    if (const Spot &k = spot[i]; k.in && k.car < 0 && gTime - k.gone >= 900 && meets(k.kind, k.p, yawDir(k.yaw))) space = i;
  if (space >= 0) set(spot[space]);
  else if (driver >= 0) wake(driver);
}
inline bool Traffic::occupied(const Spot &k, const Vehicle *const *still, int n) const {
  if (len(flat(k.p - ride)) < 5 && !flies(k.kind)) return true;
  const vec3 f = yawDir(k.yaw), h = VEH[k.kind].half;
  for (int j = 0; j < n; j++) {
    const auto &v = still ? *still[j] : cars.v[j];
    if (!v.on || (!still && (v.mode == VM_RAIL || dot(v.v, v.v) > 1))) continue;
    if (v.id == k.car || slot[v.id] >= PARKED || fabsf(v.p.y - k.p.y) > 3 || len(flat(v.p - k.p)) > h.x + v.s().half.x + 2) continue;
    if (meet(k.p, f, h, v.p, norm(flat(v.fwd()) + vec3{1e-4f, 0, 0}), v.s().half)) return true;
  }
  return false;
}
inline void Traffic::parked(vec3 c) {
  const bool leap = fullAt < 0 || fabsf(wrapPi((gEnv.hour - fullAt) * PI / 12)) > .1f;  // slept, or started: everybody where he is at that hour
  fullAt = gEnv.hour;
  // The same few vehicles can block or approach hundreds of spaces.
  const Vehicle *still[VEH_MAX], *fast[VEH_MAX];
  int ns = 0, nf = 0;
  for (auto &v : cars.v)
    if (v.on) {
      if (v.mode != VM_RAIL && dot(v.v, v.v) <= 1) still[ns++] = &v;
      if (v.mode == VM_SIM && v.id != hero.veh && dot(v.v, v.v) > 9) fast[nf++] = &v;
    }
  if (driveways(c) || len(flat(c - spotMid)) > 9) {
    round++;
    spotMid = c;
    near_.clear();
    for (int a = -7; a <= 7; a++)
      for (int b = -7; b <= 7; b++)
        for (int i : spotBin[(((int)floorf(c.x / 40) + a) & 63) * 64 + (((int)floorf(c.z / 40) + b) & 63)])
          if (len(flat(spot[i].p - c)) < 270) {  // before gather() begins to draw it
            Spot &k = spot[i];
            if (k.golf && k.clear < 0) k.clear = Golf::fits({k.p.x, k.p.z}, k.yaw);
            if (k.kerb && k.clear < 0) k.clear = !kerbHeld(k.p, k.yaw, VEH[k.kind].half);  // asked once
            if (k.met + 1 != round) k.in = wanted(k) && !occupied(k, still, ns);
            k.met = round;
            near_.push_back(i);
          }
  }
  int other = 0, moving = 0;
  for (auto &v : cars.v)
    if (v.on) {
      if (!slot[v.id])
        other++;
      else if (slot[v.id] < PARKED)
        moving++;
    }
  const int room = std::max(0, std::min(VEH_MAX - KEEP - other, +ROOM)), most = std::max(0, std::min(room - moving, +STAND));
  const vec3 q = c + flat(hero.v) * .5f;
  static std::vector<std::pair<float, int>> o;
  o.clear();
  for (int i : near_) {
    Spot &k = spot[i];
    if (k.in != wanted(k) && (leap || !seen(k.p, 262)) && (k.in || !occupied(k, still, ns))) k.in = !k.in;
    if (k.gone > 0 && gTime - k.gone > 890 && gTime - k.gone < 1e5f && seen(k.p, 262)) k.gone = gTime - 890;  // nor does one come back before his eyes
    if (k.in && len(flat(k.p - ride)) < 5 && occupied(k, still, ns)) k.in = false;
    if (k.in && k.car < 0 && gTime - k.gone >= 900 && occupied(k, still, ns)) k.gone = gTime;  // else it would be drawn right through what stands there
    if (k.car >= 0) {
      Vehicle &v = cars.v[k.car];
      if (!v.on || v.gen != k.id) {
        slot[k.car] = 0;
        k.car = -1;
        k.gone = gTime;
        continue;
      }
      if (v.mode != VM_PARKED || v.driver >= 0 || v.stolen || v.mission || v.health < .97f || v.dent >= 0 || len(flat(v.p - k.p)) > .4f) {
        if (player.target == k.car && v.driver < 0) continue;
        slot[k.car] = 0;
        stray.push_back({k.car, v.gen, gTime});
        k.car = -1;
        k.gone = gTime;
        continue;
      }
      if (!k.in && player.target != k.car) {  // off to work
        slot[k.car] = 0;
        cars.remove(k.car);
        k.car = -1;
        continue;
      }
    } else if (gTime - k.gone < 900 || !k.in)
      continue;
    float d = len(flat(k.p - q));
    for (int j = 0; j < nf; j++)
      if (fast[j]->on) d = std::min(d, len(flat(k.p - fast[j]->p - fast[j]->v * .4f)) + 8);
    if (k.car >= 0) d *= .85f;
    if (flies(k.kind)) d *= .3f;  // seen across the whole apron
    if (d < 70 || k.car >= 0) o.push_back({d, i});
  }
  std::sort(o.begin(), o.end());
  kerb = 0;
  for (auto &e : o) kerb += e.first < 55;
  for (size_t e = 0; e < o.size(); e++) {
    Spot &k = spot[o[e].second];
    if ((int)e < most && o[e].first < 70) continue;
    if (k.car >= 0) {
      slot[k.car] = 0;
      cars.remove(k.car);
      k.car = -1;
    }
  }
  for (size_t e = 0; e < o.size() && (int)e < most; e++) {
    Spot &k = spot[o[e].second];
    if (k.car >= 0 || o[e].first >= 70) continue;
    if (!set(k)) break;
  }
  if (other > VEH_MAX - KEEP - ROOM) {  // wrecks eat into the room of the living: the farthest has to go, even before his eyes
    int far_ = -1;
    float d = 35;
    for (auto &k : stray)
      if (const Vehicle &v = cars.v[k.car]; v.on && v.gen == k.gen && v.wrecked && !v.mission && k.car != hero.veh && len(flat(v.p - c)) > d) d = len(flat(v.p - c)), far_ = k.car;
    if (far_ >= 0) cars.remove(far_);
  }
  // what was ours once and stands about: taken away when nobody can see it any more
  for (size_t i = 0; i < stray.size();) {
    Vehicle &v = cars.v[stray[i].car];
    if (!v.on || v.gen != stray[i].gen) {
      stray[i] = stray.back();
      stray.pop_back();
      continue;
    }
    if (v.driver == DR_PLAYER || v.mission || (v.kind == VK_TRAILER && cars.mate(v)) || stray[i].car == hero.veh || player.target == stray[i].car) {
      stray[i].t = gTime;
      i++;
      continue;
    }
    const float d = len(flat(v.p - c)), t = gTime - stray[i].t;
    const bool alone = v.driver == DR_NONE && !v.stolen && !v.his, still = dot(v.v, v.v) < .1f, car = v.s().cls == VC_CAR, bad = broke(v) || v.kind == VK_TRAILER;  // nobody drives off with a trailer
    // left after a chase, not fit to drive, or a motorcycle without its rider, on the road: towed away
    if (alone && t > 25 && d > 22 && (stray[i].soon || ((bad || !car) && inLane(v))) && !seen(v.p)) {
      cars.remove(stray[i].car);
      stray[i] = stray.back();
      stray.pop_back();
      continue;
    }
    if (alone && !v.wrecked && !(v.broken >> VP_WHEEL_FL & 15) && t > 14 && d < 120 && hero.heat <= 0 && still && v.health > .35f && (!car || v.up().y > .6f) && len(v.p - hero.p) > 4 && v.kind != VK_TRAILER && v.kind != VK_CART && fetch(v.id)) {
      stray[i] = stray.back();
      stray.pop_back();
      continue;
    }
    if (alone && car && !bad && v.kind != VK_CART && v.health > .35f && t > (stray[i].soon ? 40 : 75) && len(v.p - hero.p) > 9 && hero.heat <= 0 && still && inLane(v)) {
      v.driver = DR_CIVIL;  // nobody came by to fetch it: whoever left it is back
      if (adopt(v.id, true)) {
        v.in = VehCtl();
        stray[i] = stray.back();
        stray.pop_back();
        continue;
      }
      v.driver = DR_NONE;
    }
    const bool own = (v.stolen || v.his) && !v.wrecked, many = stray.size() > (own ? 14u : v.wrecked ? 4u : 8u);
    if (v.driver <= DR_CIVIL &&
        ((own ? d > 260 && t > 90 : d > 110 && t > 6) || (many && (own ? d > 110 : d > 22) &&
                                                          t > (own         ? 90
                                                               : v.wrecked ? 15
                                                                           : 40))) &&
        !seen(v.p)) {
      cars.remove(stray[i].car);
      stray[i] = stray.back();
      stray.pop_back();
      continue;
    }
    i++;
  }
}
// ---- how they drive ----------------------------------------------------------
// think() looks at the road ahead and asks for an acceleration, move() carries it out, ponder() takes the slower decisions: lanes, stops, horns.

static bool longTurn(int kind) { return VEH[kind].axF - VEH[kind].axR > 4; }  // so long that it takes a turn wide
static const float HANDS[VK_N] = {1, 1, 1.12f, 1, 1, 1, .8f, 1, .95f, .82f, .72f, .6f, .6f, .6f, 1.25f, 1.15f, 1.15f, 1.15f, .6f, 1, .9f, 1, 1.08f, .93f, .55f, .55f, 1.2f, .60f, .60f, .8f};  // how briskly each kind takes a bend

inline int Traffic::pick(const Agent &a, int id) {  // the way across the next junction
  const auto &nx = gMap.lane[id].next;
  if (nx.empty()) return -1;
  if (nx.size() == 1) return nx[0];
  const bool long_ = a.kind == VK_BUS || a.kind == VK_LIMO;
  float w[24], sum = 0;
  const int n = std::min(24, (int)nx.size());
  float left = 0;  // metres to the end of that lane
  for (int k = 0; k < WAY && a.plan[k] >= 0; k++) {
    left += gMap.lane[a.plan[k]].len;
    if (a.plan[k] == id) break;
  }
  const bool late = gTown.on && left - a.s < (a.v * a.v - 36) / 5 + 6;  // too late to slow down for a turn
  for (int i = 0; i < n; i++) {
    const Lane &k = gMap.lane[nx[i]];
    const int out = k.next[0];
    const Lane &l = gMap.lane[out];
    float q = k.turn == 0 ? 1.f : k.turn == 2 ? .004f : .42f;
    if (long_ && k.turn != 0) q *= .02f;
    if ((a.kind == VK_TRUCK || a.kind == VK_WORK) && k.turn != 0) q *= .4f;
    if (a.kind == VK_SEMI) q *= (k.turn != 0 ? .02f : 1) * (geo[nx[i]].blind ? 1e-6f : hauled(townOf(l)) ? 1 : .002f);
    if (gMap.road[l.road].kind == RK_STREET && k.turn != 0 && a.kind == VK_BUS) q *= .1f;
    q *= .25f + std::min(1.f, density(out) * 22);
    if (l.bay || geo[out].left) q *= geo[out].spare ? .01f : .42f;  // it only leads to the left
    const float full = (hi[out] - lo[out]) * 8.f / l.len;
    q *= full > .8f ? .06f : full > .55f ? .45f : 1;
    if (gTown.on && (a.kind == VK_TRUCK || longNose(a.kind) || a.kind == VK_BUS) && l.road >= 0 && l.road < (int)gTown.road.size() && gTown.road[l.road].low) q *= 1e-4f;  // they know the sign. The player need not
    if (a.panic > 0) q *= dot(norm(flat(l.p.back() - l.p[0])), norm(flat(l.p[0] - a.fear))) > .3f ? 1.f : .1f;
    if (l.next.empty()) q *= .01f;
    q *= geo[out].ease;
    if (k.turn == 0 && gMap.road[l.road].kind != gMap.road[gMap.lane[id].road].kind) q *= .2f;
    if (const int h = hauls(a.kind, a.col); h && Rounds::working() && rounds.on(a)) q *= Rounds::sideStreet(out) ? 1 + 4 * std::min(6, rounds.left(out, h - 1)) : .3f;  // where bins are still out, and off the big roads
    if (geo[out].out < 1200) q *= .15f;  // who can leaves by the last ramp before the road is closed
    if (late && k.turn != 0) q *= .001f;
    if (geo[nx[i]].shut || geo[out].shut) q = 1e-9f;
    w[i] = q;
    sum += q;
  }
  float f = r.f() * sum;
  for (int i = 0; i < n; i++)
    if ((f -= w[i]) < 0) return nx[i];
  return nx[0];
}
inline void Traffic::extend(Agent &a, int from) {
  for (int k = from + 1; k < (gTown.on ? WAY : 4); k++)
    a.plan[k] = a.plan[k - 1] < 0 ? -1 : gMap.lane[a.plan[k - 1]].link ? gMap.lane[a.plan[k - 1]].next[0] : a.bus >= 0 ? busWay(a, k - 1) : pick(a, a.plan[k - 1]);
}

// Whatever lies near the next `reach` metres of the way.
inline void Traffic::gather_(const Agent &a, float reach) {
  cand.clear();
  const vec3 m = pp[pn / 2];
  const float R = reach * .5f + 9 + (a.rig ? RIG : 0);  // back to the end of a trailer
  const int x0 = (int)floorf((m.x - R) / 20), x1 = (int)floorf((m.x + R) / 20), z0 = (int)floorf((m.z - R) / 20), z1 = (int)floorf((m.z + R) / 20);
  for (int x = x0; x <= x1; x++)
    for (int z = z0; z <= z1; z++)
      for (int i = cell[(x & 31) * 32 + (z & 31)]; i >= 0; i = ob[i].next) {
        const Ob &o = ob[i];
        if (o.who < 1000 && ag[o.who].gen == a.gen) continue;
        vec3 d = o.p - m;
        if (d.x * d.x + d.z * d.z < (R + o.hx) * (R + o.hx) && fabsf(d.y) < 9) cand.push_back(i);
      }
}
static inline float slope(const Traffic::Agent &a) {
  return lerp(.85f, .36f, smooth(2.5f, 7, a.v));
}  // metres to the side per metre ahead a driver is prepared to steer
static inline float swing(const Traffic::Agent &a) {
  return 3 + 1.5f * (VEH[a.kind].axF - VEH[a.kind].axR);
}  // clear road needed in front to get round something
// How far the way is clear if the driver moves over to `lat`, measured from the front bumper.
inline Traffic::Hit Traffic::probe(const Agent &a, float lat, float margin) {
  const VehSpec &sp = VEH[a.kind];
  const float nose = sp.half.x - sp.axF, hw = sp.half.z, lag = (sp.axF - sp.axR) * .8f, turn = fabsf(lat - a.lat) < .05f ? 99.f : slope(a) / fabsf(lat - a.lat),
              rate = (sp.cls == VC_CAR ? 2.f : 3.f) / std::max(a.v, .5f);
  Hit h;
  const bool creeps = a.bus >= 0 && busCreeps(a);
  auto side = [&](float x) {
    return a.lat + (lat - a.lat) * std::max(0.f, std::min(1 - expf(-rate * (x - a.v * .18f)), (x - .3f) * turn));
  };  // side: where move() will have brought the car after x metres
  for (int i : cand) {
    const Ob &o = ob[i];
    if (o.who < 1000 && dot(o.p - a.p, a.dir) < 0) continue;  // of two side by side the one behind waits, not both
    const bool walks = o.who >= 2000;
    if (creeps && walks && o.who < 3000) continue;
    const int n = walks ? 2 : std::max(1, std::min(5, (int)(o.hx / o.hz + .6f)));
    const float big = o.hx + hw + fabsf(lat) + 3.5f;
    bool close = false;
    for (int j = 0; j < pn && !close; j++) {
      const float x = o.p.x - pp[j].x, z = o.p.z - pp[j].z;
      close = x * x + z * z < big * big;
    }
    if (!close) continue;
    const vec3 rt{-o.f.z, 0, o.f.x};
    for (int k = 0; k < n + (n > 1 ? 4 : 0); k++) {  // a box as a row of circles and its four corners
      const bool tip = k >= n;
      const float r = tip ? .06f : o.hz, R = r + hw + (walks ? margin + .22f : margin);
      vec3 c = walks    ? o.p + o.v * (k * .8f)
               : tip    ? o.p + o.f * ((k & 1 ? 1.f : -1.f) * (o.hx - r)) + rt * ((k - n < 2 ? 1.f : -1.f) * (o.hz - r))
               : n == 1 ? o.p
                        : o.p + o.f * ((o.hx - o.hz) * (2.f * k / (n - 1) - 1));
      int b = 0;
      float bd = INF;
      for (int j = 0; j < pn; j++) {
        float x = c.x - pp[j].x, z = c.z - pp[j].z, d = x * x + z * z;
        if (d < bd) bd = d, b = j;
      }
      vec3 e = c - pp[b];
      if (fabsf(e.y) > 2.6f) continue;
      const float x = b * px_[1] + dot(e, pd[b]);
      if (x < nose - .4f || (b == pn - 1 && x > b * px_[1] + 1.5f)) continue;
      const float z = -e.x * pd[b].z + e.z * pd[b].x, dev = std::min(fabsf(z - side(x)), fabsf(z - side(x - lag)));
      if (dev > R) continue;
      const float q = sat((dev - hw) / r), d = x - r * sqrtf(1 - q * q) - nose;
      if (d < h.d) h = {d, dot(o.v, pd[b]), o.who};
    }
  }
  return h;
}
// Is somebody right next to this car on the side it wants to move to?
inline int Traffic::beside(const Agent &a, float lat, float slack) const {
  const float way = lat > a.lat ? 1.f : -1.f;
  vec3 p = a.p, f = a.dir;
  for (int k = 0; k <= a.rig; k++) {  // the trailer needs the room as well
    if (k) p = trailer(a, f);
    const VehSpec &sp = VEH[k ? (int)VK_TRAILER : (int)a.kind];
    const float nose = sp.half.x + slack, reach = sp.half.z + std::min(.9f, fabsf(lat - a.lat)) + .12f;
    const vec3 rt = vec3{-f.z, 0, f.x} * way;
    for (int i : cand) {
      const Ob &o = ob[i];
      const vec3 d = o.p - p;
      if (fabsf(d.y) > 2.5f || (slack < 0 && o.who >= 1000 && o.who < 2000 && cars.v[o.who - 1000].driver == DR_NONE)) continue;  // where his lane ends nobody waits for an empty car
      const float cx = fabsf(dot(o.f, f)), cz = fabsf(dot(o.f, rt)), x = dot(d, f), z = dot(d, rt);
      if (z > 0 && z - (o.hz * cx + o.hx * cz) < reach && fabsf(x) < nose + o.hx * cx + o.hz * cz) return o.who;
    }
  }
  return -1;
}
// Is the player, or a car that is not driven by the lanes, coming up on the side this car would move to? from, to: metres right of the middle of the lane, there s along it.
inline bool Traffic::coming(const Agent &a, int lane, float s, float from, float to, float care) const {
  const VehSpec &sp = VEH[a.kind];
  const Lane &l = gMap.lane[lane];
  for (auto &o : ob) {
    if (o.who < 1000 || o.who >= 2000 || o.who == 1000 + a.car) continue;
    const float x = dot(o.p - a.F, a.dir);
    if (x > 0 || x < -90) continue;
    vec3 p, d;
    eval(lane, clampf(s + x, 0, l.len), p, d);  // the lane may bend back there
    const vec3 q = o.p - p;
    const float z = dot(q, vec3{-d.z, 0, d.x}), v = std::max(0.f, dot(o.v, d));
    if (fabsf(q.y) > 3 || fabsf(z - to) > sp.half.z + o.hz + .3f || fabsf(z - to) > fabsf(z - from) || v < 1) continue;
    if (-x - rearOf(a) - o.hx < (2 + v * .5f + std::max(0.f, v - a.v) * 1.7f) * care) return true;
  }
  return false;
}
// Does somebody come the other way, or stand there? Then nobody pulls out into that lane: they would face each other for good. Who has waited long is let through, see think().
inline bool Traffic::against(const Agent &a) const {
  for (auto &o : ob) {
    const vec3 d = o.p - a.p;
    const float x = dot(d, a.dir), go = len(o.v);
    if (o.who < 2000 && x > 0 && x < (go < 1 ? 30.f : a.wait > 20 ? std::max(42.f, 4.5f * go) : std::max(70.f, 6 * go)) && fabsf(d.y) < 4 && dot(o.f, a.dir) < -.5f && fabsf(dot(d, vec3{-a.dir.z, 0, a.dir.x})) < 6 && (o.who < 1000 || dot(o.v, o.v) > 1)) return true;
  }
  return false;
}
// Room in front of the bumper (way 1) or behind the car (way -1), straight along the body.
inline float Traffic::space(const Agent &a, int me, float way, int *who) const {
  const VehSpec &sp = VEH[a.kind];
  const vec3 f = a.dir * way, rt{-f.z, 0, f.x};
  float room = 20;
  for (auto &o : ob) {
    if (o.who == me || o.who == 1000 + a.car) continue;
    const vec3 d = o.p - a.p;
    const float x = dot(d, f), cx = fabsf(dot(o.f, f)), cz = fabsf(dot(o.f, rt));
    if (x < 0 || fabsf(d.y) > 3 || fabsf(dot(d, rt)) > sp.half.z + .25f + o.hx * cz + o.hz * cx) continue;
    const float free_ = x - sp.half.x - (o.hx * cx + o.hz * cz) + std::min(0.f, dot(o.v, f)) * 1.5f;
    if (free_ < room) {
      room = free_;
      if (who) *who = o.who;
    }
  }
  return room;
}
// How hard the driver who is being asked would brake and pull away, as a share of what he does on a dry road. Set by think(), 1 outside winter.
static float gFoot = 1;
static bool gBrisk = false;  // the lights are what he waits for, or drives over a crossing with some: a queue there closes up while it gets going. Without lights that only fills the crossing
static inline float follow(float gap, float vl, float v, float A, float T, float s0) {  // the braking half of the intelligent driver model
  if (gap < .05f) return -8;
  const float s = s0 + std::max(0.f, v * T + v * (v - vl) / (2 * sqrtf(A * 2.6f * gFoot)));
  float z = (s / gap) * (s / gap);
  if (gBrisk && z < 1 && vl > v - .3f) z *= lerp(1.f, z, sat((vl - v + .3f) / .6f));  // the one ahead gets away from him: he stays closer than the model has it, or a queue takes three seconds a car over the line instead of two
  return std::max(-8.f, A * (1 - z));
}
// A little more than it takes to stand after d metres: nobody brakes harder than that for what stands still.
static inline float enough(float d, float v) { return -.8f - .65f * v * v / std::max(.2f, d); }
// Behind something that drives. In a city pack nobody stands on the brakes because a car that is hardly slower has moved in close ahead: as hard as it takes, and he drops back.
static inline float trail(float gap, float vl, float v, float A, float T, float s0) {
  const float w = follow(gap, vl, v, A, T, s0), dv = std::max(0.f, v - vl);
  if (gTown.on && vl < 1 && gap > 1) return std::max(w, enough(gap - .8f, v));
  return !gTown.on || vl < 1 || gap < 1 ? w : std::max(w, -2 - .8f * dv * dv / std::max(.5f, gap - std::min(s0, 1.5f)));
}
static inline float eta(float d, float v, float A) { return (sqrtf(v * v + 2 * A * std::max(0.f, d)) - v) / A; }  // seconds for d metres, speeding up
static inline float halt(float d, float v) {
  return d < .12f ? (v > .05f ? -5.f : 0) : v * v / (2 * d) < 1.1f * gFoot && d > v * 1.1f + 1 ? 99.f : std::max({-8.f, follow(d + 1, 0, v, 2 * gFoot, .55f, 1), gTown.on ? enough(d, v) : -8.f});
}  // to come to rest d ahead

// Does somebody come to the path across a junction in less than `me` seconds who is not on the lane before it yet? more: metres from the start of that lane.
inline bool Traffic::nearing(const Agent &a, int lane, int path, float more, float me, float mine, float his, bool merge) const {
  for (int k : geo[lane].up) {
    const int e = geo[k].from;
    if (geo[k].shut || e < 0 || (gMap.node[gMap.lane[k].n0].signal && gMap.lamp(gMap.lane[k], clock_) == SG_RED && !inBox(gMap.lane[e]))) continue;
    float to = more;
    bool stands = false;
    for (int p : {k, e}) {
      to += gMap.lane[p].len;
      for (int i = hi[p] - 1; i >= lo[p] && !stands; i--) {
        const Agent &x = ag[ord[i]];
        const float d = to - x.s - noseOf(x);
        stands = x.v < 2;  // nobody comes past him
        if (d > 130 || stands) break;
        if (x.gen != a.gen && his >= mine - .2f && std::find(x.plan, x.plan + WAY, path) != x.plan + WAY && eta(d, x.v, 1.5f) < me + (merge ? clampf((x.v - 11) * .2f, 0, 1.8f) : 0)) return true;
      }
    }
    if (to < 130 && !stands && nearing(a, e, path, to, me, mine, his, merge)) return true;
  }
  return false;
}
// The last few metres can belong to the preceding turn.
static bool needsStop(Traffic::Agent &a, int lane, float line) {
  if (a.halted == lane) return false;
  if (a.v >= .1f || line >= 1.6f || (learns(a.kind, a.col) && a.slow <= 2.5f)) return true;
  a.halted = lane;
  return false;
}

// The junction in front: lights, room beyond it and whose turn it is. Returns the acceleration it allows; hold is set when something other than a light is the
// reason to wait.
inline float Traffic::junction(Agent &a, float &hold) {
  const int now_ = a.plan[0];
  const Lane &l = gMap.lane[now_];
  const VehSpec &sp = VEH[a.kind];
  const float nose = sp.half.x - sp.axF, body = nose + rearOf(a), v = a.v, end = l.len - a.s;
  const int lk = l.link ? now_ : a.plan[1];
  if (lk < 0) {
    if (geo[now_].out < INF && !shown(a, SIGHT)) return 99;  // a one way road that leaves the map: on, and gone
    return halt(end - nose - 1, v);
  }
  const float base = l.link ? -a.s : end, line = end - nose - a.off - (l.link ? 0 : geo[now_].early);
  const bool before = !l.link && end - nose > .15f;
  if (!l.link && line > v * v * .25f + v * 1.5f + 9) return 99;
  const Lane &q = gMap.lane[lk];
  // The next junction is so close that he cannot stand between the two: whoever goes in has to come out on the far side, so both of them have to be free
  const bool through = gTown.on && before && a.plan[2] >= 0 && a.plan[3] >= 0 && geo[a.plan[2]].tight;
  const bool inside = l.link || geo[now_].tight;
  float best = 99;
  const Junction &j = gMap.node[q.n0];
  Signal sg = gMap.lamp(q, clock_);
  const bool out = a.panic > 0 || a.lights & VL_SIREN || (a.clear > 0 && !(gTown.on && sg == SG_RED && !inBox(l)));  // he makes way for a siren, but not over a red light
  if (gTown.on && before && sg == SG_GREEN && v < .3f && !out) {  // it takes the first one a moment to see that it is green, and now and then somebody dreams
    const uint32_t h = a.gen * 2654435761u >> 16;
    if (gMap.lamp(q, clock_ - (h % 40 ? .7f + (h >> 6) % 100 * .013f : 3.5f)) == SG_RED) sg = SG_RED;
  }
  const bool red = gTown.on && j.signal && sg == SG_RED && !out && !(before && inBox(l));
  if (a.edge != lk || !red) a.edge = -1;
  float step = 0;  // how far into the crossing the first one may roll for the player's siren: a car's length, and not to where others drive
  if (red && (a.part > 0 || a.edge >= 0) && a.kind != VK_BMX) {
    step = 5;
    for (const Clash &c : clash[lk])
      if (gMap.lane[c.o].phase != q.phase) step = std::min(step, c.a0 - .6f);
    if (step < 1) step = 0;
    if (step > 0 && before && line < 6 && v < 2) a.edge = lk;
    if (a.edge >= 0 && !before) return a.why = 'l', halt(a.part > 0 ? std::max(0.f, base + step - nose) : 0, v);
  }
  const float hard = v * v / (2 * std::max(line, .1f)), firm = gTown.on ? 4.5f : 6;  // whom he sees too late to stop for like that he meets farther in, or lets him brake
  auto stop = [&](bool light, char why = 'l', int whom = -1) {
    a.why = why;
    a.whom = whom;
    best = std::min(best, halt(std::max(line, -.2f), v));
    if (!light) hold = std::min(hold, std::max(line, 0.f));
    a.run = false;
  };  // hard: braking it takes to stop at the line
  if (before) {
    if (a.give > 0 && !out && hard < 6) {
      stop(false, 's');
      return best;
    }
    if (j.signal && !out && !inBox(l)) {
      if (sg == SG_RED && (!a.run || hard < 5)) {
        stop(true);
        if (a.part > 0 && a.edge >= 0) best = halt(std::max(0.f, base + step - nose), v);
        return best;
      }
      if (sg == SG_YELLOW && (!a.run || v < 3 || (gTown.on && hard < 3 * gFoot))) {
        if (a.stops == now_ || hard < (3.8f - a.rude * .8f) * gFoot || (hard < (gTown.on ? 6 * gFoot * gFoot : 6) && line > v * (gTown.on ? 2.55f : 2.7f))) {
          stop(true);
          if (gTown.on && line > 2) best = std::min(best, -1.05f * hard), a.stops = now_;  // at once and evenly, and he does not change his mind half way
          return best;
        }
        a.run = true;
      }
      if (sg == SG_GREEN) a.run = false, a.stops = -1;
    }
    if (q.turn == 1 || q.turn == -1)  // across the bicycle lane beside his own: whoever rides straight on there goes first
      if (const int sd = bikeSide(l); sd >= 0 && (sd == (int)l.against) == (q.turn == 1) && !out && a.kind != VK_BMX && a.squeeze <= 0 && hard < 6) {
        const float soon = std::max(line, 0.f) / std::max(v, 3.f) + 2.5f;
        const auto rides = [&](const Agent &x) { return x.kind == VK_BMX && x.home * q.turn > 1 && x.wait < 3; };
        for (int i = lo[now_]; i < hi[now_]; i++)
          if (const Agent &x = ag[ord[i]]; rides(x) && x.plan[1] >= 0 && gMap.lane[x.plan[1]].turn == 0 && l.len - x.s < 4 + x.v * soon) return stop(false, 'c', ord[i]), best;
        for (int k : l.next)
          for (int i = lo[k]; i < hi[k]; i++)
            if (const Agent &x = ag[ord[i]]; gMap.lane[k].turn == 0 && rides(x) && x.s < 9) return stop(false, 'c', ord[i]), best;
      }
    // room on the far side? Most drivers keep the crossing clear
    const int ex = q.next[0];
    if (through && !out && a.squeeze <= 0) {  // nobody stops between two junctions that belong together, nor goes in while somebody stands there or the light behind it is red
      const Lane &far = gMap.lane[a.plan[3]];
      bool full = (gMap.lamp(far, clock_) != SG_GREEN || (gTown.on && gMap.node[far.n0].signal && gMap.lamp(far, clock_ + eta(std::max(0.f, line) + q.len + gMap.lane[ex].len, v, 2)) == SG_RED)) && gMap.lane[ex].len < body + 3;  // nor red before he is through. Where he fits in one may wait for the green there
      int who = -1;
      for (int i = lo[ex]; i < hi[ex]; i++)
        if (ag[ord[i]].v < 2) full = true, who = ord[i];
      for (int k : geo[ex].feed)
        for (int i = lo[k]; i < hi[k]; i++)
          if (ag[ord[i]].v < 1 && ag[ord[i]].wait > 1) full = true, who = ord[i];
      if (full && hard < firm) {
        stop(false, 'w', who);
        return best;
      }
    }
    if (gTown.on && geo[now_].left && inBox(gMap.lane[ex]) && !q.arrow && !out && a.squeeze <= 0 && hard < firm)  // one at a time waits in the middle to turn left: the second would stand across the way of those who turn left from the other side
      for (int k : {lk, ex})
        if (lo[k] < hi[k]) {
          stop(false, 'k', ord[lo[k]]);
          return best;
        }
    // that is still inside a wide crossing: then behind all of it, and whoever is on the way there takes his share
    const int on = (inBox(gMap.lane[ex]) || through) && a.plan[2] == ex ? a.plan[3] : -1, last = on >= 0 ? gMap.lane[on].next[0] : ex;
    float room = on >= 0 ? gMap.lane[ex].len + gMap.lane[on].len : 0, vl = 0, need = body + 1.2f;
    int who = -1;
    if (lo[last] < hi[last]) {
      const Agent &o = ag[ord[lo[last]]];
      room += o.s - rearOf(o);
      vl = o.v;
      who = ord[lo[last]];
    } else
      room = INF;
    if (on >= 0)
      for (int k : {ex, on})
        for (int i = lo[k]; i < hi[k]; i++) {
          const Agent &o = ag[ord[i]];
          need += noseOf(o) + rearOf(o) + 1.8f;
          if (o.v < 1) room = 0, who = ord[i];
        }
    if (on >= 0 && gTown.on)  // several lanes come out of it into this one: those in the lanes beside his own take their share as well
      for (int e : gMap.node[gMap.lane[last].n0].in)
        if (const Lane &o = gMap.lane[e]; e != ex && inBox(o))
          for (int k : o.next)
            if (gMap.lane[k].next[0] == last) {
              const auto share = [&](int m) {
                for (int i = lo[m]; i < hi[m]; i++) need += noseOf(ag[ord[i]]) + rearOf(ag[ord[i]]) + 1.8f;
              };
              share(k), share(e);
              for (int b : gMap.node[o.n0].in)
                for (int m : gMap.lane[b].next)
                  if (gMap.lane[m].next[0] == e) share(m);
            }
    if (on >= 0 && a.squeeze <= 0 && hard < firm)
      if (const int o = blocker(a, 3); o >= 0) {  // somebody is stuck across his way through it
        stop(false, 'o', o);
        return best;
      }
    if (room < 60 && a.squeeze <= 0) {
      for (int e : gMap.node[q.n0].in)
        for (int k : gMap.lane[e].next)
          if (gMap.lane[k].next[0] == ex)
            for (int i = lo[k]; i < hi[k]; i++) {
              need += noseOf(ag[ord[i]]) + rearOf(ag[ord[i]]) + 1.8f;
              if (ag[ord[i]].v < .3f) who = ord[i];
            }
      if (room + (gTown.on && vl < 3 ? 0 : vl * 2.2f) < need && !(a.rude > .93f && room + body * .7f > need && a.wait < 9) && hard < firm) {
        stop(false, 'x', who);
        return best;
      }
    }
  }
  if (!l.link && geo[now_].halt && !j.signal && !out && needsStop(a, now_, line)) {
    stop(false, 'h');
    return best;
  }
  const bool minor = !j.signal && !l.link;
  bool cross_ = false;
  const int me_ = (int)(&a - &ag[0]);
  for (int part = 0; part < (through ? 2 : 1); part++)
  for (const Clash &c : clash[part ? a.plan[3] : lk]) {  // everybody whose path crosses this one
    const Lane &o = gMap.lane[c.o];
    const int lk_ = part ? a.plan[3] : lk;
    const Junction &j_ = gMap.node[gMap.lane[lk_].n0];
    const float base_ = part ? base + q.len + gMap.lane[a.plan[2]].len : base, zone = base_ + c.a0 - nose;
    if (zone < -.4f) continue;
    const float past = zone + (c.a1 - c.a0) + body;
    bool yield_ = false, wait_ = false;
    int whom = -1;
    const bool big_ = c.big && !longTurn(a.kind);  // then only the big ones of the other side matter
    cross_ |= !c.big && geo[c.o].pr > geo[lk_].pr - .5f;
    for (int i = lo[c.o]; i < hi[c.o]; i++) {
      const Agent &x = ag[ord[i]];
      if ((a.squeeze > 0 && x.v < .5f) || (big_ && !longTurn(x.kind))) continue;
      if (x.s - rearOf(x) > c.b1 || x.gen == a.gen || (x.v < .1f && x.wait > 1.5f && x.foe >= 0 && x.foe < 1000 && &ag[x.foe] == &a)) continue;
      const bool in = x.s + noseOf(x) > c.b0 - .3f;
      if (!in && gMap.lane[c.o].link && x.v < .1f && x.wait > 1.5f && x.foe >= 2000 && j.signal && sg == SG_GREEN && gMap.lane[c.o].phase != q.phase)
        continue;  // caught by people at the edge of the junction: let him stand, he is in nobody's way yet
      if (part && in && c.merge && x.v > 2) continue;
      if (!part && c.merge && in) {
        const float gap = base + c.a0 + (x.s - c.b0) * (c.a1 - c.a0) / (c.b1 - c.b0) - rearOf(x) - nose;
        if (gap > -.5f) {
          const float w = follow(gap, x.v, v, a.A * gFoot, a.head * (2 - gFoot), a.s0);
          if (w < best) best = w, a.why = 'm', a.whom = ord[i];
          hold = std::min(hold, gap);
          continue;
        }
      }
      if (x.v > 2 && !c.merge && (x.foe < 0 || x.cd[0] > 6) && eta(c.b1 + rearOf(x) - x.s, x.v, .5f) + .7f < eta(std::max(0.f, zone), v, 3))
        continue;  // the paths run together for a while: fall in behind him. Or he will be gone before this one gets there
      if (in || before || (x.ticket < a.ticket && !(a.wait > 3 && x.v < .1f && x.wait > 3))) wait_ = true, whom = ord[i];
    }
    // those still on their way to it: the better road goes first, but who has waited longer gains right of way over those who can still stop
    const int from = geo[c.o].from;
    if (geo[from].tight && !wait_ && !inside)  // who is already between the two junctions, or on his way in there, comes out first
      for (int k : geo[from].feed)
        for (int i = lo[k]; i < hi[k]; i++)
          if (const Agent &x = ag[ord[i]]; x.v > .5f && x.plan[2] == c.o && x.gen != a.gen && !(big_ && !longTurn(x.kind)) && !(x.foe >= 0 && x.foe < 1000 && &ag[x.foe] == &a))
            wait_ |= eta(gMap.lane[k].len - x.s + gMap.lane[from].len + c.b0, x.v, 1.5f) < std::max(eta(past, v, 2), past / geo[lk_].vmin) + 1;
    if (before && !wait_ && !c.big && !(gTown.on && j_.signal) && a.wait < (geo[from].halt && gTown.on ? 7 : 2.5f) && hard < 2.4f && lo[from] < hi[from]) {
      const Agent &x = ag[ord[hi[from] - 1]];
      wait_ = (geo[from].halt && gTown.on ? x.stood > 20 : x.wait > (geo[lk_].pr < 40 ? 5 : 30)) && x.v < .5f && x.plan[1] == c.o && gMap.lane[from].len - x.s < 5;
      if (wait_) whom = ord[hi[from] - 1];
    }  // lets somebody in who has waited long enough, longer beside a roundabout
    if (!wait_ && !(j_.signal && gMap.lamp(o, clock_) == SG_RED && !inBox(gMap.lane[from]))) {
      bool lets_ = false;  // somebody stands there: nobody comes past him
      const float mine = geo[lk_].pr + std::min(a.wait, 7.f) * .5f + (geo[now_].tight ? 20 : 0), me = std::max(eta(past, v, 2), past / geo[lk_].vmin), len_ = gMap.lane[from].len;
      for (int i = hi[from] - 1; i >= lo[from]; i--) {
        const Agent &x = ag[ord[i]];
        const float d = len_ - x.s - noseOf(x) + c.b0;
        if (d > (gTown.on ? 130 : 60)) break;
        lets_ |= x.v < .5f;
        if (x.v < .5f && x.wait > 1.5f) break;
        if (x.why == 'c' && x.whom == me_ && x.v < 6) {  // that one brakes to let him in
          lets_ = true;
          break;
        }
        if (x.plan[1] != c.o || (big_ && !longTurn(x.kind))) continue;
        const float his = geo[c.o].pr + std::min(x.wait, 7.f) * .5f + (geo[from].tight ? 20 : 0), brake = x.v * x.v / (2 * std::max(.5f, d - c.b0 - 1));
        if (brake < 3 && (his < mine - .2f || (his < mine + .2f && d > base_ - nose + c.a0))) continue;
        const float t = eta(d, x.v, 1.5f);
        if (t < me + std::max(-1.f, .9f - a.wait * .12f) + (gTown.on && c.merge ? clampf((x.v - 11) * .2f, 0, 1.8f) : 0)) {  // in front of a fast one he needs time to get going
          yield_ = true, whom = ord[i];
          break;
        }
      }
      if (!yield_ && !lets_ && !c.big && gTown.on && len_ < 130)  // and those on the pieces of road before that one
        yield_ = nearing(a, from, c.o, len_ + c.b0, me + std::max(-1.f, .9f - a.wait * .12f), mine, geo[c.o].pr, c.merge);
    }
    if (!wait_ && !yield_) continue;
    if (before && hard < firm && (wait_ || !j.signal || q.turn != -1)) {
      stop(false, wait_ ? 'c' : 'y', whom);
      return best;
    }
    a.why = wait_ ? 'c' : 'y';
    a.whom = whom;
    const float d = std::max(0.f, zone - .5f);
    best = std::min(best, halt(d, v));
    hold = std::min(hold, d);
  }
  if (minor && cross_ && before) {
    const float t = 3.4f;
    if (v > t && line < (v * v - t * t) / 4.4f) best = std::min(best, -2.2f);
  }  // nobody rushes into a crossing without lights
  return best;
}
// The rules above go by lanes, and lanes of different roads lie on top of each other where they meet at a flat angle. This one goes by the bodies: whoever has the other in front of him stops.
inline int Traffic::bump(const Agent &a) const {
  const VehSpec &sp = VEH[a.kind];
  const float t = .1f + a.v / 8, wb = sp.axF - sp.axR;
  const vec3 now_ = norm(flat(a.dir));
  vec3 p[3], f[3], T = a.T;
  for (int k = 0; k < 3; k++) {  // on the way to a stop
    const float u = t * (k + 1) / 3;
    vec3 F, d;
    along(a, .15f + a.v * .05f + a.v * u - 4 * u * u, F, d);
    float side = a.latV * u;
    if (const float left = a.latT - a.lat; gTown.on && side * left > 0 && fabsf(side) > fabsf(left)) side = left;  // he does not drift on past the lane he moves to
    F += vec3{-d.z, 0, d.x} * (a.lat + side);
    f[k] = norm(flat(F - T));
    T = F - f[k] * wb;
    p[k] = T - f[k] * sp.axR;
  }
  for (int i : cand) {
    const Ob &o = ob[i];
    const vec3 w = o.p - a.p;
    if (o.who >= 2000 || o.who == 1000 + a.car || fabsf(w.y) > 2.5f || dot(w, now_) < 0) continue;
    const float was = std::max(.04f, deep(a.p, now_, sp.half.x, sp.half.z, o.p, o.f, o.hx, o.hz) + .01f);
    const float go = len(o.v);
    for (int k = 0; k < 3; k++) {  // he brakes as well: an oncoming car in a bend, or one that rolls up to its red light, does not come on for ever
      const float u = std::min(t * (k + 1) / 3, go / 8);
      if (deep(p[k], f[k], sp.half.x, sp.half.z, o.p + o.v * (u - 4 * u * u / std::max(go, .01f)), o.f, o.hx, o.hz) > was) return o.who;
    }
  }
  return -1;
}
// Distance from the driving line out to the bicycle stripe, lane width and buffer.
static vec3 bikeStripe(int id, float s, int side) {
  const Lane &l = gMap.lane[id];
  const TownRoad &r = *townOf(l);
  const TownLine &q = *r.line;
  const vec3 p = flat(gMap.at(id, s));
  float best = 1e9f, t = 0;
  size_t k = 1;
  for (size_t i = 1; i < q.s.size(); i++) {
    const vec3 a = p - flat(q.c[i - 1]), d = flat(q.c[i] - q.c[i - 1]);
    const float f = sat(dot(a, d) / std::max(.0001f, dot(d, d)));
    const vec3 v = a - d * f;
    if (dot(v, v) < best) best = dot(v, v), t = f, k = i;
  }
  const auto at = [&](const auto &v) { return lerp(v[k - 1], v[k], t); };
  const vec3 n = at(q.n);
  const float x = dot(p - flat(at(q.c)), n) / std::max(.25f, dot(n, n));
  return {(at(q.rim[side]) - x) * (side ? -1.f : 1.f), at(q.ride[side]), q.buffer[side].empty() ? 0 : at(q.buffer[side])};
}
// A bicycle keeps to the lane for those where there is one beside its own.
inline float Traffic::homeOf(const Agent &a) const {
  const bool on = !gMap.lane[a.plan[0]].link;
  if (a.kind != VK_BMX || (!on && (a.plan[1] < 0 || gMap.lane[a.plan[0]].turn != 0))) return 0;
  const int id = a.plan[on ? 0 : 1];
  const Lane &l = gMap.lane[id];
  const int side = bikeSide(l);
  if (side < 0) return 0;
  const vec3 stripe = bikeStripe(id, on ? a.s : 0, side);
  return std::max(0.f, stripe.x + stripe.z + stripe.y * .5f) * (side == (int)l.against ? 1 : -1);
}
// How far he pulls over to stop there: as he wants, but not into a bicycle lane.
inline float Traffic::kerbRoom(const Agent &a, int lane, float s, float want) const {
  const Lane &l = gMap.lane[lane];
  const TownRoad *r = townOf(l);
  return r && r->bike[l.against].kind ? clampf(bikeStripe(lane, s, l.against).x - VEH[a.kind].half.z - .1f, 0, want) : want;
}
// Has he heard the siren, and got over the surprise? A learner takes longer.
inline bool Traffic::yields(const Agent &a) const {
  return a.hark > 0 && a.heard > .3f + (a.gen * 2654435761u >> 24) * (.9f / 255) + (learns(a.kind, a.col) ? 1.2f : 0);
}
// Could the siren get past where he is, with him that far right of the middle of his lane? Whoever stands beside him counts as well; who drives is gone by then.
inline bool Traffic::leaves(const Agent &a, float lat) const {
  const Lane &l = gMap.lane[a.plan[0]];
  vec3 m, d;
  eval(a.plan[0], a.s, m, d);
  const vec3 rt{-d.z, 0, d.x};
  const float mid = gMap.aside(a.plan[0], a.s), hw = gMap.road[l.road].hw, me = VEH[a.kind].half.z, long_ = VEH[a.kind].half.x + 2;
  std::pair<float, float> e[24] = {{-99, -mid - hw}, {hw - mid, 99}, {lat - me, lat + me}};
  int n = 3;
  for (int i : cand) {
    const Ob &o = ob[i];
    const vec3 w = o.p - a.p;
    if (n == 24 || o.who >= 2000 || o.who == 1000 + a.car || o.who == 1000 + hero.veh || fabsf(w.y) > 3 || dot(o.v, o.v) > 4) continue;
    const float c = fabsf(dot(o.f, d)), s = fabsf(dot(o.f, rt)), z = dot(o.p - m, rt), half = o.hx * s + o.hz * c;
    if (fabsf(dot(w, d)) < long_ + o.hx * c + o.hz * s && fabsf(z) < 20) e[n++] = {z - half, z + half};
  }
  std::sort(e, e + n);
  float end = -99;
  for (int k = 0; k < n; k++) {
    if (k && e[k].first - end > 3) return true;  // a fire truck has room
    end = std::max(end, e[k].second);
  }
  return false;
}
inline void Traffic::think(int i) {
  Agent &a = ag[i];
  if (const float to = homeOf(a); to != a.home) {
    if (fabsf(a.latT - a.home) < .01f) a.latT = to;
    a.home = to;
  }
  if (a.latT > 0 && a.kind != VK_BMX && a.halt == H_NONE && a.way <= 0) a.latT = kerbRoom(a, a.plan[0], a.s, a.latT);  // he went round something, and now a bicycle lane begins
  const VehSpec &sp = VEH[a.kind];
  const Lane &l = gMap.lane[a.plan[0]];
  const Geo &g = geo[a.plan[0]];
  const float nose = sp.half.x - sp.axF, v = a.v, end = l.len - a.s;
  const bool two = sp.cls != VC_CAR;
  const float reach = clampf(v * v * .2f + v * 1.1f + 8, 10, gTown.on ? 84 : 50), st = std::max(2.3f, (reach + nose) / 24);
  pn = 0;
  px_[1] = st;
  for (float d = 0; d < reach + nose && pn < 25; d += st) along(a, d, pp[pn], pd[pn]), pn++;
  gather_(a, reach);
  // what lies on the road, here and as far as he looks. In snow he pulls away and brakes with a lighter foot, keeps further back and takes bends slower
  float foot = 1;
  if (Snow::lies()) {
    float to = -a.s;
    for (int k = 0; k < WAY && a.plan[k] >= 0 && to < 60; k++) {
      const Lane &q = gMap.lane[a.plan[k]];
      const bool white = gTown.on && q.road >= 0 && q.road < (int)gTown.road.size() && Kit::packedRoad(gTown.road[q.road]);
      foot = std::min(foot, white ? lerp(.56f, .50f, sat(gEnv.wet)) : lerp(.80f, .60f, sat(gEnv.wet)));
      to += q.len;
    }
    foot = lerp(1, foot, Snow::share());
  }
  if (gEnv.ice.x > .02f || Snow::lies()) {  // where it freezes first, slower long before
    float to = -a.s;
    for (int k = 0; k < WAY && a.plan[k] >= 0 && to < 90; k++) {
      const Lane &q = gMap.lane[a.plan[k]];
      if (const TownRoad *w = townOf(q)) foot = std::min(foot, Snow::care(*w));
      to += q.len;
    }
  }
  gFoot = foot;
  gBrisk = gTown.on && (l.link ? l.n0 : l.n1) >= 0 && gMap.node[l.link ? l.n0 : l.n1].signal;
  const float A = a.A * foot, s0_ = a.part > 0 && v < 2 ? .7f : a.s0;  // for a siren they close up, or nobody gets room to steer aside
  // the speed this stretch allows
  float top = goes(a, a.plan[0]);
  if (const float law = g.post / 3.6f; foot < 1 && a.zeal >= 0 && law > 0 && top > law) top = lerp(law, top, .3f);  // on snow few go over it
  const float sees = gTown.on ? std::max(46.f, v * v * .25f + 6) : 46;
  const float hands = HANDS[a.kind] * sqrtf(foot), bend = (1.9f + a.rude) * foot;
  if (foot < 1) top *= .58f + .42f * foot;
  if (a.panic > 0) top = std::max(a.zeal < 0 ? top * 1.5f : std::max(top, l.spd * 1.5f), 14.f);
  if (a.way > 0 && a.clear <= 0) top *= .30f;
  if (a.part > 0 && a.edge >= 0) top = std::min(top, 1.5f);
  if (a.limp) top = std::min(top, 5.f);
  if (a.squeeze > 0) top = std::min(top, 2.f);
  if (a.bus >= 0 && busCreeps(a)) top = std::min(top, 1.1f);
  if (ploughs(a.kind, a.col)) top = std::min(top, 8.5f);
  if (hauls(a.kind, a.col)) top = std::min(top, rounds.slow(a) ? 5.f : 12.f);
  if (gEnv.wet > .4f) top *= .88f;
  top *= 1 - .2f * sat(gEnv.fog);
  if (!g.line)
    for (size_t k = 0; k < l.d.size(); k++)
      if (float d = l.d[k] - a.s; d > -2.5f && d < sees - 6) top = std::min(top, sqrtf(g.lim[k] * g.lim[k] * hands * hands + 2 * bend * std::max(0.f, d)));
  float at = end;
  for (int k = 1; k < WAY && a.plan[k] >= 0 && at < sees; k++) {
    if (const Geo &q = geo[a.plan[k]]; !q.line)
      top = std::min(top, sqrtf(q.vmin * q.vmin * hands * hands + 2 * bend * std::max(0.f, at)));
    else if (gMap.lane[a.plan[k]].spd < l.spd || q.calm)
      top = std::min(top, sqrtf(powf(goes(a, a.plan[k]), 2) + 2 * bend * std::max(0.f, at)));
    at += gMap.lane[a.plan[k]].len;
    if (k + 1 < WAY && a.plan[k + 1] >= 0 && geo[a.plan[k + 1]].minor && at < sees) top = std::min(top, sqrtf(2 * bend * std::max(0.f, at - gMap.lane[a.plan[k]].len) + 5 * std::max(3.f, gMap.lane[a.plan[k]].len - 2)));  // nor may he come round the corner too fast to give way
    if (geo[a.plan[k]].halt && at < sees + 14) top = std::min(top, sqrtf(2 * bend * std::max(1.f, at - 2)));  // a stop sign at the end of a short piece: he must know of it before he is on it
  }
  float want = v <= top ? A * (1 - powf(v / std::max(.5f, top), 4)) : -std::min(3.f, (v - top) * 1.4f), head = a.panic > 0 ? .5f : a.head * (2 - foot);
  int foe = -1;
  float hold = INF, gap = INF, vl = 0;
  // the car ahead on this lane and the next ones
  {
    float off = 0;
    const float hw = sp.half.z, far_ = gTown.on ? std::max(90.f, v * v * .3f + 20) : 90;
    int k = 0, e = (int)(std::find(ord.begin() + lo[a.plan[0]], ord.begin() + hi[a.plan[0]], i) - ord.begin()) + 1;
    for (; k < WAY && a.plan[k] >= 0 && off - a.s < far_; k++) {
      const int id = a.plan[k];
      if (k) e = lo[id];
      bool found = false;
      for (; e < hi[id]; e++) {
        const Agent &o = ag[ord[e]];
        if (&o == &a) continue;
        const float side = hw + VEH[o.kind].half.z + .12f;
        if (fabsf(o.lat - a.lat) > side && fabsf(o.latT - a.latT) > side) continue;
        const float d = off + o.s - rearOf(o) - a.s - nose;
        if (d < -1) continue;
        gap = d;
        vl = o.v;
        foe = ord[e];
        found = true;
        break;
      }
      if (found) break;
      off += gMap.lane[id].len;
    }
  }
  if (gap < INF) want = std::min(want, trail(gap, vl, v, A, head, vl < .1f && ag[foe].halt != H_NONE && !two ? 5.6f : s0_));
  a.cd[0] = gap, a.lead = foe;
  int lets = -1;  // whom he lets in
  for (const Ask &q : asks)
    if (const float d = q.s - a.s - nose; q.lane == a.plan[0] && q.who != i && v >= 6 && geo[ag[q.who].plan[0]].into == q.lane) {
      if (d > v * v / 3.4f && d < v * v / 3.4f + 14) want = std::min(want, -1.3f);  // that one's lane ends: a lighter foot, and he fits in
    } else if (q.lane == a.plan[0] && q.who != i && v < 6) {
      // change() asks for two metres behind him: who stands closer than that lets nobody in, so he goes on and the next one does
      if (d > (gTown.on ? 2.2f : -.3f) && d < 16 && a.squeeze <= 0 && (!gTown.on || v * v < 5 * (d - 2))) {
        const float w = follow(gTown.on ? d - 1 : d + 1.2f, 0, v, A, .8f, 1.4f);
        if (w < want) want = w, lets = q.who;
      }
    }  // somebody is stuck and wants in: let him
  for (int id : g.over)
    for (int e = lo[id]; e < hi[id]; e++) {  // another road runs across this one at a flat angle: who is ahead goes first
      const Agent &o = ag[ord[e]];
      const vec3 q = o.F - a.F, rt{-a.dir.z, 0, a.dir.x};
      const float x = dot(q, a.dir), z = dot(q, rt);
      if (x < 0 || x > 40 || fabsf(z) > sp.half.z + VEH[o.kind].half.z + 1 + std::max(0.f, x - 6) * .12f || z * dot(o.dir, rt) > 0) continue;
      const float d = x - rearOf(o) - nose;
      want = std::min(want, d < .8f ? v > .6f * o.v ? -2.5f : 0 : follow(d, o.v, v, A, head, a.s0));
    }
  float ahead = gap, aheadV = vl;
  // anything else in the way: people, wrecks, the player, somebody's tail across the lane
  const float slim = clampf(.36f - a.wait * .04f, 0, .2f);
  const bool pull = gTown.on && yields(a) && (!l.link || a.edge >= 0) && a.panic <= 0 && a.halt == H_NONE && a.kind != VK_BMX;
  if (pull) {  // a siren: to the edge of the road, as far as there is room beside what stands there, or away from the gap between the lanes
    const TownRoad *tr = townOf(l);
    float to = a.aside < 0 ? -.95f : l.link ? 1.3f : l.right < 0 ? clampf(gMap.road[l.road].hw - (tr ? tr->taken(l.against) : 0) - gMap.aside(a.plan[0], a.s) - sp.half.z - .2f, 0, 2.2f) : a.from < 0 ? 0 : .9f;
    if (a.gen % 12 == 5) to *= .4f;  // somebody always makes a poor job of it
    const float now_ = v < 3 ? probe(a, a.lat, .25f).d - .4f : INF;  // in a queue: no worse than straight on will do
    a.latT = a.lat;
    for (int k = 4; k > 0; k--)
      if (const float q = to * k / 4; (q - a.lat) * a.aside > -.1f && (probe(a, q, .25f).d > std::min(v * v / 5 + 5, now_) && (fabsf(q - a.lat) < .3f || beside(a, q) < 0))) {  // else where he is
        a.latT = q;
        break;
      }
    a.sig = to < 0 ? VL_LEFT : VL_RIGHT, a.sigT = 1;
  }
  Hit h = probe(a, a.latT, slim);
  const float need = v * v / 7 + 5;
  if (gTown.on && fabsf(a.latT - a.home) > 2.2f && a.halt == H_NONE && a.way <= 0)  // out in the lane of the others: back as soon as his own is free
    if (const Hit e = probe(a, a.home, .2f); e.d > need + 7 && beside(a, a.home) < 0) a.latT = a.home, h = e;
  if (!pull && h.d < std::min(need + 9, 26.f) && h.who != foe && (h.who >= 1000 || ag[h.who].halt || two || a.wait > 4)) {  // go round it?
    const Road &rd = gMap.road[l.road];
    const TownRoad *tr = townOf(l);
    const auto edge = [&](int side) {  // how far out he may go: not among parked cars, nor into a bicycle lane unless he rides there
      const float w = tr ? tr->taken(side) : 0;
      return rd.hw - (a.home != 0 ? .25f : w > 0 ? w : rd.kind == RK_BRIDGE || l.spd > 16 ? .5f : 2.35f);
    };
    const float mid_ = gMap.aside(a.plan[0], a.s), curb = edge(l.against), wide = std::max(1.75f, sp.half.z + .9f),
                round = gTown.on && l.link && h.who == 3000 && a.slow > 3 && dot(onCross, onCross) == 0 ? wide + .1f : 0,  // he stands there on foot: round him, or nobody gets over this crossing any more
                right = l.right >= 0 ? 2.1f : std::max(round, curb - mid_ - sp.half.z),
                left = l.left >= 0       ? 2.1f
                       : rd.back.empty() ? std::max(round, edge(1) + mid_ - sp.half.z)
                                         : std::max(round, mid_ - sp.half.z + (tr && !two ? .35f : -.2f));  // on a narrow street a little over the middle: who comes the other way still has room
    const int first = h.who;
    const float first_ = h.d;  // he needs room to get back to his own side before the junction
    const bool queue = gTown.on && !two && first < 1000 && ag[first].halt == H_NONE && !l.link && end < 40 && gMap.node[l.n1].signal;  // at the lights he may pass a left turner on the right, never on the left: he would stand nose to nose with those who turn left from the other side, and nobody gets out of that
    float bestD = h.d + 5, bl = a.latT;
    for (float q : {.55f, -.55f, 1.05f, -1.05f, 1.3f, -1.3f, wide, -wide}) {
      q += a.home;
      if (q > right || -q > left || (queue && q < std::min(a.lat, a.home) - .1f) || (a.bus >= 0 && first < 1000 && ag[first].halt == H_NONE && fabsf(q - a.home) > .6f) || (!two && a.wait < 1.2f && v > 1 && fabsf(q - a.home) > 1.3f)) continue;
      Hit e = probe(a, q, a.wait > 8 ? .08f : .16f);
      if (e.d > bestD + fabsf(q - a.home) * 2) bestD = e.d, bl = q, h = e;
    }
    bool full = false;  // a queue stands behind it: he would drive along that against those who come the other way, and never get back in
    if (gTown.on && !l.link)
      for (int k = lo[a.plan[0]]; k < hi[a.plan[0]]; k++)
        if (const Agent &o = ag[ord[k]]; o.v < 2 && fabsf(o.lat) < 1.2f && o.s - a.s > nose + first_ + 1 && o.s - a.s < nose + first_ + 24) full |= ord[k] != first;
    if (!full && (a.bus < 0 || first >= 1000) && !rd.back.empty() && l.left < 0 && !l.bay && a.wait > 6 && !l.link && end > (a.bus >= 0 ? 14 : gTown.on && first < 1000 ? first_ + 32 : 24) && l.phase >= 0 && (!gTown.on || (first >= 1000 || ag[first].halt != H_NONE) && !against(a))) {
      const float q = -2 * mid_;
      Hit e = probe(a, q, .2f);
      if (e.d > bestD + 14) bestD = e.d, bl = q, h = e;
    }
    if (a.bus >= 0 && a.wait > 15 && !l.link && first >= 1000 && first < 2000)  // a long one that has stood there a while takes what room there is, with a wheel on the edge of the other side
      for (float k = std::min(1.1f, curb - mid_ - sp.half.z + .5f); k > -2 * mid_ - .8f; k -= .17f)
        if (const Hit f = probe(a, k, .03f); f.d > bestD + 8) bestD = f.d, bl = k, h = f;
    if (beside(a, bl) < 0 && (fabsf(bl - a.lat) < .8f || !coming(a, a.plan[0], a.s, a.lat, bl)))
      a.latT = bl;
    else
      h = probe(a, a.latT, slim);  // he stays where he is, so what is there counts
    a.mindT = std::min(a.mindT, 0.f);
  } else if (a.latT != a.home && a.halt == H_NONE && a.way <= 0 && a.mindT <= 0 && h.d > 9 && probe(a, a.home, .2f).d > std::min(need + 9, 26.f) && !coming(a, a.plan[0], a.s, a.lat, a.home))
    a.latT = a.home;
  if (a.blind && a.latT == 0 && fabsf(a.lat) > 1.2f && fabsf(a.lat) < 2.4f && coming(a, a.plan[0], a.s, a.lat, 0)) a.latT = sgn(a.lat) * 2, blow(a, .5f);  // one who did not look sees him now, half way over
  a.shut = fabsf(a.latT - a.lat) > .12f && beside(a, a.latT) >= 0;
  // (in front of something that will not move, room enough to steer round it is kept)
  if (h.d < INF) {
    const bool person = h.who >= 2000;
    const float s0 = h.who >= 1000 ? fabsf(h.v) < .3f && !two ? a.age - a.lastBack < 15 ? swing(a) : 5.2f : person ? 1.5f : 1.f : a.s0 * .6f;
    float f = (person && !gTown.on ? follow : trail)(h.d, std::max(0.f, h.v), v, A, person ? .5f : head * .8f, s0);
    if (f < want) want = f;
    if (h.d < gap - .5f) {
      gap = h.d;
      vl = h.v;
      foe = h.who;
      if (h.who >= 1000 && h.who < 2000 && ((cars.v[h.who - 1000].engine && (cars.v[h.who - 1000].guest || h.who - 1000 == hero.veh)) || (hero.veh >= 0 && cars.mate(cars.v[h.who - 1000]) == &cars.v[hero.veh])) && !cars.v[h.who - 1000].wrecked) ahead = gap, aheadV = vl;  // a player waits like anybody else; what is left standing is driven round
    }
  }
  a.cd[2] = h.d;
  const auto stops_ = [&](Signal s, float d) {  // on yellow as in junction()
    const float hard = v * v / (2 * std::max(d, .1f));
    return s == SG_RED || hard < (3.8f - a.rude * .8f) * foot || (hard < 6 * foot * foot && d > v * 2.55f);
  };
  for (int k = l.link ? 1 : 2; k + 1 < WAY && a.plan[k + 1] >= 0; k += 2) {
    const int lk = a.plan[k + 1];
    float d = end - nose - a.off - (a.plan[k] >= 0 ? geo[a.plan[k]].early : 0);
    for (int e = 1; e <= k; e++) d += a.plan[e] >= 0 ? gMap.lane[a.plan[e]].len : 0;
    // A bumper can reach the bar while the wheels are still on the way in.
    const int id = a.plan[k];
    if (id >= 0 && geo[id].halt && !g.halt && a.panic <= 0 && !(a.lights & VL_SIREN) && a.clear <= 0 &&
        d < v * v * .25f + v * 1.5f + 9 && !gMap.node[gMap.lane[id].n1].signal) {
      if (needsStop(a, id, d)) want = std::min(want, halt(d, v));
      break;
    }
    if (lk >= 0 && a.panic <= 0 && gMap.lane[lk].link && !inBox(gMap.lane[a.plan[k]]) && d < v * v * .25f + v * 1.5f + 9 &&
        gMap.lamp(gMap.lane[lk], clock_) != SG_GREEN && (!gTown.on || stops_(gMap.lamp(gMap.lane[lk], clock_), d)))
      want = std::min(want, halt(d, v));
  }  // the lights after the next one, when they are close behind it
  a.whom = lets, a.why = lets >= 0 ? 'a' : 0;
  const float jn = junction(a, hold);
  a.cd[1] = hold;
  bool light = false;
  if (jn < 90) {
    light = hold >= INF;
    want = std::min(want, jn);
  }
  if (a.bus >= 0)
    if (const float d = busHold(a); d < 90) want = std::min(want, halt(std::max(d, 0.f), v));
  if (g.into >= 0 && a.panic <= 0 && (a.bus < 0 || l.over < 0)) {  // his lane ends: he waits until he is let in, see ponder()
    if (a.wait > 20) a.wait = std::max(a.wait, 30.f);
    const float d = g.ends + 5 - a.s - nose;
    const int by = beside(a, a.lat + (g.into == l.left ? -1.7f : 1.7f), -.4f);
    const bool go = a.squeeze > 0, room = by < 0;
    if (d > -2 && !go && (a.wait < 20 || !room)) {
      const float w = halt(std::max(d, 0.f), v);
      if (w < 90) want = std::min(want, w), a.why = 'e', a.whom = by, a.cd[1] = std::min(a.cd[1], std::max(d, 0.f));
    } else if (d <= -2 && !room && !(gTown.on && by < 1000 && dot(ag[by].F - a.F, a.dir) + noseOf(ag[by]) < nose))  // whose nose is ahead goes, or both stand there for good
      want = std::min(want, v > .5f ? -4.f : 0), a.why = 'e', a.whom = by;
  }
  if (const float d = trains.halt(a.plan, WAY, a.s + nose, v, ahead, aheadV, nose + rearOf(a)); d < 90) want = std::min(want, halt(d, v)), light = true;
  if (a.halt != H_NONE && a.haltLane == a.plan[0]) {
    const float d = a.haltS - a.s;
    if (d > -2) want = std::min(want, halt(std::max(d, 0.f), v));
  } else if (a.halt == H_BUS && !l.link) {  // the stop lies behind the next joint
    if (a.plan[2] == a.haltLane && a.plan[1] >= 0) want = std::min(want, halt(end + gMap.lane[a.plan[1]].len + a.haltS, v));
    else a.halt = H_NONE, a.haltLane = -1;
  }
  if (gTown.on && fabsf(a.lat) < 2)  // somebody comes round a parked car on his side: he stops well before him, and leaves him the room to get back
    for (int q : cand) {
      const Ob &o = ob[q];
      if (o.who >= 1000 || dot(o.f, a.dir) > -.7f || ag[o.who].lat > -2.2f || ag[o.who].plan[0] == a.plan[0] || gMap.lane[ag[o.who].plan[0]].left >= 0 || (ag[o.who].whom == i && ag[o.who].v < .1f)) continue;  // but not for one who waits for him himself
      if (a.bus >= 0 && ag[o.who].v < .1f && ag[o.who].wait > 8) continue;  // that one cannot get back any more: the two would wait for each other
      const vec3 w = o.p - a.p;
      const float x = dot(w, a.dir) - o.hx - sp.half.x;
      if (x > -1 && x < 60 && fabsf(dot(w, vec3{-a.dir.z, 0, a.dir.x})) < sp.half.z + o.hz + .4f) want = std::min(want, halt(std::max(0.f, x - 16), v));
    }
  if (a.way > 0 && v < 2.2f && gap > 7) want = std::max(want, .3f);
  if (pull && a.from < 0) want = std::min(want, v > std::max(6.f, l.spd * .5f) ? -1.8f : v > std::max(5.f, l.spd * .4f) ? 0 : INF);
  if (pull && a.from > 0 && !l.link) {  // and there he stands until it is past. Not in a crossing, on rails or a bridge, nor before a green light, nor where nobody could get past him: he goes on ahead of it to the
                                        // next place with room. While it is far off he only rolls on slowly: those between the two need the road before them to steer aside
    const float at_ = a.s + v * v / 4.4f, room = l.len - at_ - nose, slow = std::max(3.f, l.spd * .4f);
    const bool stay = a.nigh < 30 && a.lat > -1.4f && a.lat < 2.4f && at_ - rearOf(a) > 2 && room > -1 && gMap.road[l.road].kind != RK_BRIDGE && !gTown.road[l.road].atop && !trains.on(a.plan[0], at_ - rearOf(a) - 1, at_ + nose + 1) &&
                      (room > 12 || (a.plan[1] >= 0 && gMap.node[l.n1].signal && gMap.lamp(gMap.lane[a.plan[1]], clock_) != SG_GREEN)) && leaves(a, a.latT);
    if (!stay) want = std::min(want, v > slow + 1 ? -1.8f : v > slow ? 0 : INF);
    else if (fabsf(a.latT - a.lat) < .25f || v > 2) want = std::min(want, v > .1f ? -2.3f : 0);
    else want = std::min(want, v > 1.3f ? 0 : INF);
    a.quiet = 1;
  }
  // standing still: do not creep, and know why
  if (v < .02f && want < .25f) want = std::min(want, 0.f);
  if (v < .05f && gap < s0_ + .8f && a.part <= 0 && vl < .4f && fabsf(a.latT - a.lat) < .3f) want = std::min(want, 0.f);
  if (light || (a.halt != H_NONE && a.haltLane == a.plan[0] && a.haltS - a.s < 1 && !(a.bus >= 0 && a.slow > 12)))  // a bus that waits for its time is driven round, not waited for
    a.quiet = 1;
  else if (foe >= 0 && foe < 1000 && gap < 12)
    a.quiet = std::max(a.quiet, ag[foe].quiet - .01f);  // a little less from car to car, or two who wait for each other would think for good it is the light
  a.foe = gap < 14 ? foe : -1;
  if (const int o = bump(a); o >= 0) want = std::min(want, v > .1f ? -8.f : 0), a.foe = o, a.why = 'b', a.cd[0] = std::min(a.cd[0], 0.f);
  if (foot < 1 && gap > 1.5f) want = std::max(want, -8.5f * foot * foot);  // no more than the road gives
  if (a.cede > 0) want = std::min(want, v > .1f ? -3.f : 0);
  a.want = want;
  gFoot = 1, gBrisk = false;
}

// Does everybody he waits for wait for him in the end? Then nobody would ever go. One of such a ring at a time tries to get out.
inline bool Traffic::knotted(int i) const {
  int q[64] = {i}, n = 1;
  bool ring = false;
  for (int k = 0; k < n; k++) {
    const Agent &a = ag[q[k]];
    if (a.squeeze > 0 && k) return false;
    for (int o : {a.foe, a.whom}) {
      if (o < 0 || o >= 1000 || !ag[o].on || ag[o].v > .3f || (o != i && ag[o].wait <= 1)) continue;
      ring |= o == i;
      if (n < 64 && std::find(q, q + n, o) == q + n) q[n++] = o;
    }
  }
  return ring;
}
inline void Traffic::move(int i, float dt) {
  Agent &a = ag[i];
  const VehSpec &sp = VEH[a.kind];
  const Lane *l = &gMap.lane[a.plan[0]];
  a.age += dt;
  a.quiet -= dt;
  a.panic = std::max(0.f, a.panic - dt);
  a.way = std::max(0.f, a.way - dt);
  a.clear = std::max(0.f, a.clear - dt);
  a.part = std::max(0.f, a.part - dt);
  a.heard = a.hark > 0 ? a.heard + dt : 0;
  a.hark = std::max(0.f, a.hark - dt);
  a.squeeze = std::max(0.f, a.squeeze - dt);
  a.give = std::max(0.f, a.give - dt);
  a.stood = a.halted == a.plan[0] ? a.stood + dt : 0;
  a.honk -= dt;
  a.sigT = std::max(0.f, a.sigT - dt);
  a.mindT -= dt;
  if (a.v < .4f && a.quiet <= 0)
    a.wait += dt;
  else if (a.v > 1.5f)
    a.wait = std::max(0.f, a.wait - dt * 6);
  a.knot = a.v > 2 ? 0 : a.squeeze > 0 ? a.knot : a.v < .3f && a.wait > 1 && knotted(i) ? a.knot + dt : std::min(a.knot, 0.f);
  a.cede = std::max(0.f, a.cede - dt);
  if (a.letsT > 0) {  // he does not come forward again before the other one is past him, or they stand nose to nose once more, and so on for good
    const Agent &o = ag[a.lets];
    const vec3 w = o.p - a.p;
    a.letsT = o.on && o.gen == a.letsG && len(w) < 22 && dot(w, a.dir) > 0 ? a.letsT - dt : 0;
    if (a.letsT > 0) a.cede = std::max(a.cede, .3f);
  }
  if (gTown.on && a.knot > 4 && a.squeeze <= 0 && a.bus < 0 && !a.rig) {  // two face to face: who came last goes back and lets the other one by, or he who has the room, and who is still at the line does so for a truck that needs his room to turn. A bus or a rig does not go back, so the other one does
    int f = a.foe >= 0 && a.foe < 1000 && ag[a.foe].foe == i ? a.foe : -1;
    for (int k = 0; k < (int)ag.size() && f < 0; k++)  // or somebody comes the other way whom he holds up while he stands behind another one, who cannot go back before he does
      if (const Agent &o = ag[k]; o.on && o.foe == i && o.v < .3f && dot(a.dir, o.dir) < (a.knot > 5 ? .5f : -.3f) && len(o.p - a.p) < 20) f = k;  // after another second also one from the side: four who turn left lock the middle of a wide crossing in a ring
    const auto back = [&](int k) {  // metres that one can go back
      const Agent &o = ag[k];
      const int q = o.back[0];  // from a short piece in the middle also over the one before
      return std::min({o.s + (q < 0 ? 0 : gMap.lane[q].link || geo[q].tight ? gMap.lane[q].len : 1), space(o, k, -1) - .6f, trains.behind(o.plan[0], o.s - rearOf(o)), trains.behind(o.back[0], o.back[0] < 0 ? 0 : gMap.lane[o.back[0]].len + o.s - rearOf(o))});
    };
    if (f >= 0 && (gMap.lane[ag[f].plan[0]].link || geo[ag[f].plan[0]].tight) &&
        (l->link || geo[a.plan[0]].tight ? ag[f].ticket < a.ticket || ag[f].bus >= 0 || ag[f].rig || back(f) <= 1 : l->len - a.s < 12 && dot(a.dir, ag[f].dir) < .5f))
      if (const float room = back(i); room > 1)
        a.back_ = std::min(room, 7.f), a.lastBack = a.age, a.cede = a.back_ / 1.3f + 5, a.knot = -4, a.lets = f, a.letsG = ag[f].gen, a.letsT = 25;
  }
  if (a.knot > 6 && a.squeeze <= 0) a.squeeze = 6, a.knot = -4;  // he takes his turn whatever the rules say, slowly, and only where there is room
  a.slow = a.v < 1.5f ? a.slow + dt : std::max(0.f, a.slow - dt * (a.v > 5 ? 9 : 2));
  if (a.back_ > 0) {  // a few steps back the way he came, to get out from behind something. Straight back out of a turn he would end up crosswise in the lanes of the others
    if (space(a, i, -1) < .5f) a.back_ = 0;  // somebody has come up behind him meanwhile
    const float go = std::min(a.back_, 1.3f * dt), wb = sp.axF - sp.axR;
    a.back_ -= go;
    a.v = a.acc = a.latV = 0;
    if (a.s < go + .1f && a.back[0] >= 0) {
      for (int q = WAY - 1; q > 0; q--) a.plan[q] = !gTown.on && q > 3 ? -1 : a.plan[q - 1];
      a.plan[0] = a.back[0];
      a.back[0] = a.back[1];
      a.back[1] = -1;
      a.s += gMap.lane[a.plan[0]].len;
    } else if (a.s < go + .1f) {
      a.back_ = 0;
      return;
    }
    a.s -= go;
    vec3 t, b, e;
    along(a, 0, a.F, t);
    a.F += vec3{-t.z, 0, t.x} * a.lat;
    along(a, -wb, b, e);
    b += vec3{-e.z, 0, e.x} * a.lat;
    a.T = a.T - a.dir * go;
    const vec3 w = b - a.T;
    a.T += w * std::min(1.f, go * .6f / std::max(.01f, len(w)));  // the back wheels find the path again little by little
    a.dir = norm(a.F - a.T);
    a.T = a.F - a.dir * wb;
    a.p = a.T - a.dir * sp.axR;
    a.odo -= go;
    a.lights = (a.lights & ~VL_BRAKE) | VL_REVERSE;
    return;
  }
  const float d = a.want - a.acc;
  a.acc += clampf(d, -(a.want < -4 ? 90.f : 26.f) * dt, (a.v < .1f ? 9.f : 14.f) * dt);
  a.v = std::max(0.f, a.v + a.acc * dt);
  if (a.v < .10f && a.want <= 0) a.v = 0, a.acc = std::max(a.acc, 0.f);
  {
    float k = 0;
    if (!geo[a.plan[0]].line && a.v > 0) {
      vec3 p, d, e;
      eval(a.plan[0], std::max(0.f, a.s - .3f), p, d);
      eval(a.plan[0], std::min(l->len, a.s + .3f), p, e);
      k = -cross(d, e).y / .6f;
    }
    a.s += a.v * dt / clampf(1 - a.lat * k, .45f, 9);
  }
  a.odo += a.v * dt;
  while (a.s > l->len) {  // on to the next piece of road
    if (a.plan[1] < 0) {
      if (geo[a.plan[0]].out < INF && shown(a, SIGHT)) {
        a.s = l->len, a.v = 0;
        break;
      }
      if (a.bus >= 0) {  // it has to be in another lane first
        a.s = l->len, a.v = 0;
        break;
      }
      drop(a);
      return;
    }
    a.s -= l->len;
    a.back[1] = a.back[0];
    a.back[0] = a.plan[0];
    if (a.halted == a.back[0]) a.halted = -1;
    for (int k = 0; k + 1 < WAY; k++) a.plan[k] = a.plan[k + 1];
    a.plan[WAY - 1] = -1, a.stops = -1;
    const bool link = gMap.lane[a.plan[0]].link;
    if (link)
      a.ticket = ++tickets;
    else {
      a.run = false;
      extend(a, 0);
    }
    extend(a, link ? 1 : 2);
    l = &gMap.lane[a.plan[0]];
    if (a.haltLane == a.back[0]) a.halt = H_NONE, a.haltLane = -1, a.latT = 0;
  }
  if (a.halt != H_NONE && a.haltLane == a.plan[0]) {
    if (a.haltS - a.s < (a.halt == H_LEAVE ? 60 : 14)) a.latT = a.haltLat;
    if (gTown.on && a.slow > 6 && a.haltS - a.s >= 1.2f && a.haltS - a.s < 14) {  // a parked car keeps him from getting there: he would shunt before it for good, and the whole street behind him wait
      if (a.halt == H_BUS && a.foe >= 1000 && a.foe < 2000 && a.v < .1f) a.haltS = a.s + .5f, a.haltLat = a.lat;  // the doors open where he is
      else if (a.halt == H_FARE || a.halt == H_GOODS) a.halt = H_NONE, a.haltLane = -1, a.latT = 0, a.sig = VL_LEFT, a.sigT = 2.5f;
    }
    if (a.v < .05f && a.haltS - a.s < 1.2f && (a.haltT -= dt) <= 0 && !coming(a, a.plan[0], a.s, a.lat, 0)) a.halt = H_NONE, a.haltLane = -1, a.latT = 0, a.sig = VL_LEFT, a.sigT = 2.5f;
  }
  float to = a.latT;
  if (l->link && l->turn != 0 && sp.cls != VC_CAR) to = clampf(to, -.8f, .8f);
  if (l->link && l->turn != 0 && l->turn != 2 && longTurn(a.kind)) to = -(float)l->turn * std::min(1.6f, (sp.axF - sp.axR - 3) * .5f);
  const float side = std::min(2.2f, slope(a) * a.v), lv = a.shut ? 0 : clampf((to - a.lat) * (sp.cls == VC_CAR ? 2.f : 3.f), -side, side);
  a.latV += (lv - a.latV) * std::min(1.f, 5.5f * dt);
  a.latV = clampf(a.latV, -side, side);
  a.lat += a.latV * dt;
  vec3 t, e, b;
  along(a, 0, a.F, t);
  a.F += vec3{-t.z, 0, t.x} * a.lat;
  const float wb = sp.axF - sp.axR;
  if (!geo[a.plan[0]].level || (a.back[0] >= 0 && !geo[a.back[0]].level)) {
    along(a, -wb, b, e);
    a.T.y = b.y;
  } else
    a.T.y = a.F.y;
  axles(a, t, dt);
  // lamps
  const int nx = l->link ? a.plan[0] : l->len - a.s < (gTown.on ? std::max(learns(a.kind, a.col) ? 60.f : 34.f, a.v * 3) : 34) ? a.plan[1] : -1;
  int s = a.sigT > 0 ? a.sig : 0;
  if (nx >= 0 && a.rude < .9f) {
    const int tn = gMap.lane[nx].turn;
    s |= tn == 0 ? 0 : tn == 1 ? VL_RIGHT : VL_LEFT;
  }
  if (a.rude < .9f && (l->bay || (nx >= 0 && gMap.lane[gMap.lane[nx].next[0]].bay))) s |= VL_LEFT;
  if (a.halt == H_BUS)
    s = VL_RIGHT;
  else if (a.halt != H_NONE && a.haltS - a.s < 16 && a.haltLane == a.plan[0])
    s = VL_LEFT | VL_RIGHT;
  if (a.limp) s = VL_LEFT | VL_RIGHT;
  if (sp.cls == VC_BICYCLE) s = 0;
  a.late = a.late ? a.acc < -.25f || a.v < .25f : a.acc < -.9f || a.v < .02f;
  const bool dark = gEnv.dim() || sp.cls == VC_MOTO || ploughs(a.kind, a.col) || hauls(a.kind, a.col);
  a.lights = s | (a.late && sp.cls != VC_BICYCLE ? VL_BRAKE : 0) | (dark && sp.cls != VC_BICYCLE ? VL_HEAD : 0) | (a.vacant ? VL_TAXI : 0) |
             (a.honk > 0 ? VL_HORN : 0);
}
inline void Traffic::axles(Agent &a, vec3 t, float dt) {
  const VehSpec &sp = VEH[a.kind];
  const float wb = sp.axF - sp.axR;
  vec3 q = a.F - a.T;
  const float h = std::max(.1f, len(flat(q))), r_ = wb / sqrtf(1 + (q.y / h) * (q.y / h));
  q = vec3{q.x / h * r_, q.y, q.z / h * r_};
  a.T = {a.F.x - q.x, a.T.y, a.F.z - q.z};
  const vec3 was = a.dir;
  a.dir = norm(q);
  a.p = a.T - a.dir * sp.axR;
  if (a.rig) drag(a);
  const float turn = dt > 0 ? -cross(was, a.dir).y / dt : 0,
              aim = clampf(wrapPi(atan2f(t.z, t.x) + (a.v > .3f ? atan2f(a.latV, a.v) : 0) - atan2f(a.dir.z, a.dir.x)), -sp.steer, sp.steer);
  a.steer = damp(a.steer, a.v > .05f ? aim : a.steer, 14, dt);
  const float dive = clampf(a.acc * .0052f, -.024f, .014f);
  a.diveV += ((dive - a.dive) * 110 - a.diveV * 9) * dt;
  a.dive += a.diveV * dt;
  a.roll = damp(a.roll, clampf(-turn * a.v * .011f, -.035f, .035f), 6, dt);
  if (dt > .05f) a.dive = dive, a.diveV = 0;
}
// Hands the agent's state to its vehicle.
inline void Traffic::sync(int i, float dt) {
  Agent &a = ag[i];
  if (!a.on || a.car < 0) return;
  Vehicle &c = cars.v[a.car];
  const VehSpec &sp = VEH[a.kind];
  vec3 F = a.F, T = a.T;
  if (!geo[a.plan[0]].level || a.st == T_YARD)
    for (vec3 *q : {&F, &T}) {
      Ground g = W.ground(q->x, q->z, q->y + .5f);
      if (fabsf(g.y - q->y) < .4f) q->y = g.y;
    }
  const vec3 f = norm(F - T);
  c.p = T - f * sp.axR;
  quat q = qbasis(f, {0, 1, 0});
  if (sp.cls == VC_CAR) q = qmul(q, qmul(qaxis({0, 0, 1}, a.dive), qaxis({1, 0, 0}, a.roll)));
  c.q = q;
  const float go = a.back_ > 0 ? -1.3f : a.v;
  c.v = f * go;
  c.w = {0, 0, 0};
  c.steer = a.steer;
  c.in = VehCtl();
  c.lane = a.path >= 0 ? -1 : a.plan[0];
  c.laneS = a.s - sp.axF;
  c.lights = a.lights;
  c.driver = a.halt == H_GOODS && a.v < .1f && a.haltT > 4 ? (int)DR_NONE : (int)a.drv;
  c.thr = a.acc > .3f ? sat(a.acc / a.A) : 0;
  c.idle = 0;
  const float tr = suspTravel(a.kind);
  for (int w = 0; w < 4; w++) {
    const float x = w < 2 ? sp.axF : sp.axR, z = w & 1 ? sp.track : -sp.track;
    c.susp[w] = sp.cls == VC_CAR ? clampf(SUSP_REST + (z * a.roll - x * a.dive) / tr, 0, 1) : SUSP_REST;
    c.spin[w] = fmodf(c.spin[w] + go / sp.wheelR * dt, TAU * 40);
    c.wv[w] = go / sp.wheelR;
    c.slip[w] = 0;
  }
  static const float GEAR[] = {0, 5.5f, 11, 17, 25, 60};
  int k = 1;
  while (k < 5 && a.v > GEAR[k]) k++;
  c.gear = k;
  if (a.tail >= 0) {
    Vehicle &t = cars.v[a.tail];
    vec3 d;
    t.p = trailer(a, d), t.q = qbasis(d, {0, 1, 0}), t.v = d * go, t.w = {0, 0, 0}, t.lights = a.lights, t.idle = 0, t.lane = a.plan[0];
    for (int w = 0; w < 4; w++) t.susp[w] = SUSP_REST, t.wv[w] = go / sp.wheelR, t.spin[w] = c.spin[2], t.slip[w] = 0;
  }
  c.rpm = damp(c.rpm, (a.kind == VK_BUS || a.kind == VK_TRUCK || a.rig ? .6f : 1.f) * (880 + 2300 * (a.v - GEAR[k - 1]) / (GEAR[k] - GEAR[k - 1]) + c.thr * 500), 7, dt);
}

// ---- decisions ---------------------------------------------------------------
inline void Traffic::blow(Agent &a, float loud) {
  if (a.honk > 0) return;
  a.honk = r.r(.35f, .75f);
  if (gTown.on && r.chance(.6f)) return;  // Londoners would rather wait
  if (clock_ < gTime - .001f || (gTime - hornAt < .16f && gTime >= hornAt)) return;
  hornAt = gTime;
  static const float P[VK_N] = {1, .94f, 1.22f, 1.05f, .86f, .9f, .92f, 1, .97f, .72f, .66f, .6f, 1, 1, 1.3f, 1.05f, 1.55f, 1, .66f, 1, .9f, 1.02f, 1.1f, .97f, .62f, 1, .8f, .62f, .62f, 1.6f};
  noiseAt(a.kind == VK_BMX ? SX_BELL : SX_HORN, a.p + vec3{0, 1, 0}, loud, P[a.kind] * lerp(.96f, 1.04f, (a.gen & 31) / 31.f));
  if (a.kind != VK_BMX) gEvents.push(EV_HORN, a.p, 1, a.car, a.drv);
}
// Moves over to lane `to` when that is worth `gain` m/s2 and nobody is in the way.
inline bool Traffic::change(int i, int to, float gain) {
  if (geo[to].shut || (geo[to].spare && ag[i].bus < 0)) return false;  // a bus goes over one lane at a time, so it has to pass through that one too
  Agent &a = ag[i];
  const VehSpec &sp = VEH[a.kind];
  const Lane &l = gMap.lane[to];
  if (l.counter || (a.bus < 0 && (gMap.lane[a.plan[0]].red || (l.red && (l.next.empty() || l.len - a.s > 45))))) return false;
  float s = a.s;
  vec3 p, d;
  for (int k = 0; k < 2; k++) {
    eval(to, clampf(s, 0, l.len), p, d);
    s += dot(a.F - p, d);
  }
  const float nose = noseOf(a), rear = rearOf(a);
  if (s < rear + 1 || s > l.len - 8) return false;
  eval(to, s, p, d);
  const float side = dot(a.F - p, vec3{-d.z, 0, d.x});
  if (fabsf(side) > 5 || coming(a, to, s, side, 0, a.blind ? .6f : 1)) return false;
  float ahead = INF, va = 0;
  for (int e = lo[to]; e < hi[to]; e++) {
    const Agent &o = ag[ord[e]];
    const float f = o.s - rearOf(o) - s - nose, b = s - rear - o.s - noseOf(o);
    if (f < 1.2f && b < 1.2f) return false;
    if (o.s > s && f < ahead) ahead = f, va = o.v;
    if (o.s <= s && b < 2 + o.v * .5f + std::max(0.f, o.v - a.v) * (a.wait > 5 ? .8f : 1.7f)) return false;
  }
  for (int k : geo[to].up)  // and who comes from the piece before
    for (int id : {k, geo[k].from})
      if (hi[id] > lo[id]) {
        const Agent &o = ag[ord[hi[id] - 1]];
        const float b = s - rear + gMap.lane[id].len + (id == k ? 0 : gMap.lane[k].len) - o.s - noseOf(o);
        if (&o != &a && o.v > 1 && b < 2 + o.v * .5f + std::max(0.f, o.v - a.v) * 1.7f) return false;
      }
  for (int id : geo[to].over)
    for (int e = lo[id]; e < hi[id]; e++) {
      const Agent &o = ag[ord[e]];
      const vec3 q = o.F - p;
      const float x = dot(q, d), z = dot(q, vec3{-d.z, 0, d.x});
      if (&o != &a && fabsf(z) < sp.half.z + VEH[o.kind].half.z + .7f && x < nose + rearOf(o) + 1.5f && x > -rear - noseOf(o) - 1.5f - o.v * .6f) return false;
    }
  const float now_ =
                  gTown.on && a.foe < 0 && a.lead >= 0 && a.cd[0] < 70 ? std::min(follow(std::max(.1f, a.cd[0]), ag[a.lead].v, a.v, a.A, a.head, a.s0), a.A) :
                  a.foe >= 0 ? std::min(follow(std::max(.1f, std::min(a.cd[0], a.cd[2])), a.foe < 1000 ? ag[a.foe].v : 0, a.v, a.A, a.head, a.s0), a.A) : a.A,
              then = ahead < INF ? std::min(a.A, follow(ahead, va, a.v, a.A, a.head, a.s0)) : a.A;
  const bool longer = a.v < 1 && ahead > a.cd[0] + 9;
  if (then - now_ < gain && !longer) return false;
  if (then < -1.5f) return false;
  const float st = 2.3f;
  pn = 0;
  px_[1] = st;
  for (float x = 0; x < 26 && pn < 14; x += st) along(a, x, pp[pn], pd[pn]), pn++;
  gather_(a, 26);
  Hit h = probe(a, -side, .15f);
  if (h.d < 6 + a.v * .8f && h.who >= 1000) return false;
  for (int e : cand)
    if (ob[e].who >= 1000) {
      const Ob &o = ob[e];
      vec3 q = o.p - p;
      const float x = dot(q, d), z = dot(q, vec3{-d.z, 0, d.x});
      if (fabsf(z) < sp.half.z + o.hz + .2f && x > -rear - o.hx - 1.5f && x < nose + o.hx + 1) return false;
    }
  const bool right = to == gMap.lane[a.plan[0]].right;
  a.plan[0] = to;
  a.askLane = -1;
  a.asked = 0;
  a.s = s;
  a.lat = side;
  a.latT = 0;
  a.back[0] = a.back[1] = -1;
  extend(a, 0);
  a.sig = right ? VL_RIGHT : VL_LEFT;
  a.sigT = a.rude > .8f ? 0 : 2.2f;
  a.mindT = r.r(3, 7) * (1.3f - a.rude);
  a.run = false, a.stops = -1;
  sort();
  return true;
}
inline void Traffic::ponder(int i, float dt) {
  Agent &a = ag[i];
  const Lane &l = gMap.lane[a.plan[0]];
  if (const float left = geo[a.plan[0]].out - a.s; left < 430 && !l.link && a.halt != H_LEAVE && shown(a, SIGHT)) {  // the road is closed ahead and somebody looks on: over to the nearer shoulder, one behind the other
    const Road &rd = gMap.road[l.road];
    const float mid_ = gMap.aside(a.plan[0], a.s), right = rd.hw + 1.1f - mid_, wide = mid_ < -.5f ? -(rd.hw + 1.1f + mid_) : right;
    for (float s = a.s + std::max(14.f, a.v * a.v / 4 + 12); s < l.len - 9; s += 4) {
      const vec3 at = gMap.at(a.plan[0], s);
      bool ok = true;
      for (auto &o : ag)
        if (o.on && &o != &a && o.halt == H_LEAVE) ok &= len(gMap.at(o.haltLane, o.haltS) - at) > 15 || (o.haltLat > 0) != (wide > 0);
      if (!ok) continue;
      a.halt = H_LEAVE, a.haltLane = a.plan[0], a.haltS = s, a.haltT = 1e9f, a.haltLat = wide;
      break;
    }
  }
  const bool car = VEH[a.kind].cls == VC_CAR, real = clock_ >= gTime - .001f;
  const float end = l.len - a.s, near = len(a.p - hero.p);
  const bool walls = gTown.on && l.road >= 0 && l.road < (int)gTown.road.size() && gTown.road[l.road].dips;  // nobody gets out in an underpass
  if (a.bus >= 0 && busMind(i, dt)) return;
  if (l.red && a.bus < 0) return;  // committed to turning right
  if (!l.link && a.halt == H_NONE && a.panic <= 0 && hauls(a.kind, a.col)) rounds.next(a);
  if (!l.link && a.halt == H_NONE && end > 26 && a.panic <= 0 && a.way <= 0) {  // reasons to stop at the kerb
    if (a.kind == VK_BUS && transit.on) {
    } else if (a.kind == VK_BUS) {
      const int on = a.plan[1] >= 0 && a.plan[2] >= 0 && gMap.node[l.n1].rx < 1 ? a.plan[2] : -1;  // the road runs on there in another piece, and the stop may lie just behind the joint
      for (int k = 0; k < (on >= 0 ? 2 : 1) && a.halt == H_NONE; k++) {
        const int id = k ? on : a.plan[0];
        const Lane &q = gMap.lane[id];
        for (float s : stops[id])
          if (const float d = k ? end + gMap.lane[a.plan[1]].len + s : s - a.s; d > 6 && d < 45 && r.chance(.55f)) {
            a.halt = H_BUS;
            a.haltLane = id;
            a.haltS = std::min(s + VEH[a.kind].axF * .6f, q.len - (gMap.node[q.n1].rx < 1 ? .5f : 7));
            a.haltT = r.r(7, 13);
            a.haltLat = std::max(0.f, gMap.road[q.road].hw - gMap.aside(id, a.haltS) - 1.27f - .45f);
            if (const TownRoad *t = townOf(q); t && t->bike[q.against].kind == 3) a.haltLat = kerbRoom(a, id, a.haltS, a.haltLat);  // over a painted line he does go to his stop
            break;
          }
      }
    } else if (a.kind == VK_CAB && !walls && l.right < 0 && a.s > 8 && end > 34 && a.age > 6 &&
               r.chance(.035f * dt / .27f * (gMap.road[l.road].kind == RK_BRIDGE || l.spd > 16 ? 0 : 1))) {
      a.halt = H_FARE;
      a.haltLane = a.plan[0];
      a.haltS = a.s + a.v * a.v / 3.5f + r.r(5, 14);
      if (a.haltS > l.len - 15)
        a.halt = H_NONE, a.haltLane = -1;
      else
        a.haltT = r.r(4, 9), a.haltLat = kerbRoom(a, a.plan[0], a.haltS, l.phase == 1 ? .32f : .9f), a.vacant = !a.vacant;
    } else if ((a.kind == VK_VAN || (a.kind == VK_TRUCK && !ploughs(a.kind, a.col) && !hauls(a.kind, a.col))) && !walls && l.right < 0 && l.left >= 0 && l.spd < 16 && a.age > 5 && gEnv.hour > 6 && gEnv.hour < 21 &&
               r.chance(.028f * dt / .27f)) {
      int n = 0;
      for (auto &o : ag)
        if (o.on && o.halt == H_GOODS) n += len(o.p - a.p) < 90 ? 9 : 1;
      a.haltS = a.s + a.v * a.v / 3.5f + r.r(4, 20);
      if (n < 6 && a.haltS < l.len - 20) {
        a.halt = H_GOODS;
        a.haltLane = a.plan[0];
        a.haltT = r.r(25, 80);
        a.haltLat = kerbRoom(a, a.plan[0], a.haltS, a.kind == VK_TRUCK ? l.phase == 1 ? .05f : .75f : l.phase == 1 ? .3f : .85f);
      }
    }
  }
  // lanes: past somebody slow, out of a stuck queue, or simply where there is more room
  const Geo &g = geo[a.plan[0]];
  if (a.bus < 0 && l.right >= 0 && gMap.lane[l.right].red && !gMap.lane[l.right].next.empty() && end < 45 && end > 23 && a.s > 6 &&
      a.halt == H_NONE && a.v > 2 && a.v < 14 && a.way <= 0 && r.chance(.09f * dt) && change(i, l.right, -99)) return;
  if (g.into >= 0 && (a.bus < 0 || l.over < 0) && a.halt == H_NONE && a.way <= 0 && a.s > 6 && g.ends - a.s < 45 + a.v * 4) {  // his own ends: over as soon as somebody leaves room
    if (change(i, g.into, -99)) return;
    a.sig = g.into == l.right ? VL_RIGHT : VL_LEFT, a.sigT = 1;
    if (a.wait > 1 || g.ends - a.s < 25) a.askLane = g.into;
  } else if (gTown.on && a.from > 0 && a.aside > 0 && yields(a) && !l.link && l.right >= 0 && a.halt == H_NONE && a.bus < 0 && a.v > 3 && end > 15 && a.s > 6 && !(geo[l.right].ends - a.s < 90) && change(i, l.right, -99)) {
    return;  // a siren behind him: over to the right while there is room. Who stands in a queue would only stand across two lanes
  } else if ((a.bus < 0 || a.wait > 8) && !l.link && !l.bay && a.mindT <= 0 && a.halt == H_NONE && end > 15 && a.s > 6 && a.way <= 0 && (l.left >= 0 || l.right >= 0) && fabsf(a.lat - a.latT) < .5f) {
    const bool stuck = a.foe >= 0 && (a.foe >= 1000 || ag[a.foe].halt != H_NONE);
    float g = stuck || a.wait > 4 ? .12f : a.kind == VK_BUS ? 3.f : lerp(1.5f, .5f, a.rude);
    int x = r.chance(.5f) ? l.left : l.right, y = x == l.left ? l.right : l.left;
    for (int *q : {&x, &y})
      if (*q >= 0 && (geo[*q].ends - a.s < 90 || (a.bus < 0 && gMap.lane[*q].red))) *q = -1;  // not into one that ends
    if (a.kind == VK_BUS && l.right >= 0 && a.bus < 0) x = l.right, y = -1, g = -.6f;
    if (a.shy > 0 && l.right >= 0 && !gMap.lane[l.right].red && !gMap.lane[l.right].bay && !stuck && a.wait < 4) x = geo[l.right].ends - a.s < 90 ? -1 : l.right, y = -1, g = -.4f;  // the slow keep right
    if (!car && a.kind == VK_BMX) g = 9;
    if ((x < 0 || !change(i, x, g)) && (y < 0 || !change(i, y, g)) && a.wait > 3 && stuck && car && a.v < 1) {
      a.asked = a.asked > 14 ? -8 : a.asked + dt;
      const int to = x >= 0 ? x : y;
      if (a.asked > 0)
        a.askLane = to, a.sig = to == l.right ? VL_RIGHT : VL_LEFT, a.sigT = 1;
      else
        a.askLane = -1;
    }
  }
  if (!real) return;
  const bool hot = a.foe >= 0 && a.foe != 3000 ? a.foe >= 1000 || ag[a.foe].halt != H_NONE : true,
             him = a.foe == 3000 || (hero.veh >= 0 && a.foe == 1000 + hero.veh);
  if (a.v < 1 && near < 130 && a.honk < -(him ? 1.6f : 11.f) * (1.5f - a.rude) && (him || gTime - hornAt > 1.2f || gTime < hornAt) &&
      ((a.wait > (him ? 1.f : 7.f - 3 * a.rude) && r.chance(him   ? .5f
                                                            : hot ? .10f
                                                                  : .035f)) ||
       (a.quiet > 0 && a.foe >= 0 && a.foe < 1000 && ag[a.foe].quiet <= 0 && ag[a.foe].v < .3f && a.rude > .5f && r.chance(.06f)))) {
    blow(a, him ? .55f : .42f);
    if (him && near < 16 && car && r.chance(.3f)) noiseAt(SX_SHOUT, a.p + vec3{0, 1, 0}, .5f, a.gen & 1 ? 1.6f : 1);
  }
  if (a.want < -5 && a.v > 4 && a.honk < -1 && r.chance(.1f)) {
    blow(a, .5f);
    if (a.v > 8 && near < 60 && car) noiseAt(SX_SKID, a.p, .25f, 1.1f);
  }
  if (a.lead >= 0 && learns(ag[a.lead].kind, ag[a.lead].col) && a.cd[0] < 16 && a.v > 5 && a.rude > .45f && a.honk < -25 && near < 130 && r.chance(.02f)) blow(a, .35f);  // some have no patience with a learner
  if (!l.link && a.wait > 9 && end > 8 && l.next.size() > 1 && r.chance(.2f)) extend(a, 0);
  // no way round from here: back up a little, and so does the queue behind if it has to
  a.push -= dt;
  const bool front = a.push > 0, ring = a.squeeze > 0 && a.foe >= 0 && a.foe < 1000;
  if (a.v < .05f && (car || front) && a.back_ <= 0 && !a.rig /* it would fold up */ && (a.bus < 0 || front || (a.foe >= 1000 && !l.link)) && (!l.link || fabsf(a.lat) < 2.5f) &&
      ((a.wait > 3 && a.age - a.lastBack > 3 && std::min(a.cd[0], a.cd[2]) < swing(a) - 1 && a.foe >= 0 &&
        ((a.foe >= 1000 && !(a.foe >= 2000 && a.foe - 2000 < NPC_ALL && life.npc[a.foe - 2000].sp > .3f)) || (a.foe < 1000 && (ag[a.foe].halt == H_GOODS || ag[a.foe].halt == H_ROUND)) ||
         ring)) ||
       front)) {  // people who walk past are waited for
    int who = -1;
    const float room = std::min(l.link || a.back[0] >= 0 ? 12 : a.s - 5, std::min({space(a, i, -1, &who), trains.behind(a.plan[0], a.s - rearOf(a)), trains.behind(a.back[0], a.back[0] < 0 ? 0 : gMap.lane[a.back[0]].len + a.s - rearOf(a))})) - .6f,
                need = front ? 3.f : swing(a) - std::min(a.cd[0], a.cd[2]);
    if (room < need && who >= 0 && who < 1000) ag[who].push = .8f;
    if (room > std::min(need, 1.f)) {
      a.back_ = std::min(need, room), a.lastBack = a.age, a.push = 0;
      if (gTown.on && l.link && a.foe == 3000) a.cede = a.back_ / 1.3f + 4;  // while he is back others get out from beside him
    }
  }
}

// ---- what happens to them ----------------------------------------------------
inline void Traffic::hear(vec3) {
  for (const Event &e : gEvents.last) {
    const bool shot = e.type == EV_SHOT, bang = e.type == EV_EXPLODE;
    if (shot || bang) {
      for (auto &a : ag)
        if (a.on && a.st == T_DRIVE) {
          const float d = len(a.p - e.p);
          if (d > (bang ? 90 : 55)) continue;
          const bool fresh = a.panic <= 0;
          a.panic = std::max(a.panic, r.r(6, 11));
          a.fear = e.p;
          if (a.halt != H_NONE) a.halt = H_NONE, a.haltLane = -1, a.latT = 0;
          if (!fresh) continue;
          extend(a, gMap.lane[a.plan[0]].link ? 1 : 0);
          if (r.chance(.25f)) blow(a, .5f);
          if (a.car >= 0 && a.v < 1.5f && d < 32 && VEH[a.kind].cls == VC_CAR && a.kind != VK_BUS && a.drv == DR_CIVIL && r.chance(d < 14 ? .22f : .06f))
            getOut(a, 1);
        }
    } else if (e.type == EV_HORN && e.by == DR_PLAYER) {
      const vec3 f = yawDir(hero.yaw);
      for (auto &a : ag)
        if (a.on && a.st == T_DRIVE) {
          vec3 d = a.p - e.p;
          if (dot(d, f) > 0 && dot(d, f) < 26 && fabsf(cross(f, d).y) < 2.2f && a.halt == H_NONE) {
            a.wait = std::max(a.wait, 5.f);
            a.mindT = 0;
            if (r.chance(.2f)) blow(a, .4f);
          }
        }
    } else if (e.type == EV_CRASH && e.mag > 4)
      for (auto &a : ag)
        if (a.on && a.st == T_DRIVE && a.honk < -3 && len(a.p - e.p) < 30 && r.chance(.12f)) blow(a, .4f);
  }
  if (tick % 15 == 0)
    for (auto &v : cars.v)
      if (v.on &&
          ((v.siren && (len(v.v) > 4 || (gTown.on && (v.id == hero.veh || (v.kind == VK_PUMPER && !v.in.hand))))) ||
           (v.id == hero.veh && hero.heat > 1 &&
            len(v.v) >
                8))) {  // sirens, and whoever they are after: out to the sides, over the crossing if that is close, and nobody drives in from the side streets
        const bool his = gTown.on && v.siren && (v.id == hero.veh || v.kind == VK_PUMPER);  // an engine on its way has the same rights
        if (his && v.id == hero.veh && len(v.v) > 3) rushed = gTime;  // who stands with the siren on for long is there, and the others may go by
        const vec3 f = his && len(v.v) < 4 ? norm(flat(v.fwd())) : norm(flat(v.v));
        const float reach = gTown.on && v.siren ? 100 + 4 * len(v.v) : 35 + 2.5f * len(v.v);  // the whole queue before him, or nobody at its head makes the room
        for (auto &a : ag)
          if (a.on && a.st == T_DRIVE && a.car != v.id) {
            const vec3 d = a.p - v.p;
            const float x = dot(d, f), z = cross(f, d).y;
            if (x < (gTown.on && v.siren && fabsf(z) > 1.6f ? -14 : -4) || x > reach || fabsf(z) > 45 || fabsf(d.y) > 4 || a.halt == H_GOODS) continue;
            const Lane &l = gMap.lane[a.plan[0]];
            const float end = l.len - a.s;
            if (l.link && a.edge < 0) continue;  // over the line at a red light he still makes room
            if (fabsf(dot(a.dir, f)) < .5f) {
              const vec3 q = l.p.back() - v.p;
              if (end < 40 && dot(q, f) > 0 && fabsf(cross(f, q).y) < 22 && !(gTown.on && (inBox(l) || geo[a.plan[0]].tight))) a.give = .5f;  // who is in the middle already goes on out of it
              continue;
            }
            const bool town = gTown.on && v.siren, moves = len(v.v) > 3 || (v.id == hero.veh && gTime >= rushed && gTime - rushed < 10);
            if (town && moves && dot(a.dir, f) < -.5f && fabsf(z) < 12 + x * .1f && l.left < 0 && l.right < 0 && !gMap.road[l.road].back.empty()) a.hark = 1, a.from = -1, a.aside = 1;  // it comes towards him, on a road with one lane each way
            if (fabsf(z) > 9 + (town ? std::max(0.f, x) * .12f : 0) || dot(a.dir, f) < .5f) continue;
            if (end < 48 && x > -4) a.clear = 1.2f;  // those beside him or a little behind only stop: nobody drives by on the other side
            if (his && x > -4) a.part = 1.2f;
            if (town) {
              const float across = dot(d, vec3{-f.z, 0, f.x});
              if (a.hark <= 0) a.aside = across > 1.6f ? 1 : across < -1.6f || (l.left < 0 && l.right >= 0 && a.v < 3) ? -1 : 1;  // away from his lane; those ahead in it from the lanes beside, and on one lane to the kerb
              if (moves && (x > 1 || fabsf(z) > 1.6f)) a.hark = .7f + (a.gen >> 4) % 16 * .08f, a.from = 1, a.nigh = x;
              if (moves || !his) continue;
            }
            if (end < 14 && !his) continue;
            a.way = 1.2f;
            const bool one = l.left < 0 && l.right < 0;
            a.latT = one || l.left >= 0 ? (l.right >= 0 ? .85f : 1.0f) : -.95f;
            if (l.left >= 0 && l.right >= 0) a.latT = z < 0 ? .85f : -.85f;
            if (a.home != 0) a.latT = a.home;
          }
      }
}
// The driver leaves the car where it is. mood 0: he has a word with the player first; 1: he runs.
inline void Traffic::getOut(Agent &a, int mood) {
  if (a.car < 0) return;
  Vehicle &c = cars.v[a.car];
  const Look who = crewOf(c);
  const vec3 d = c.s().door;
  vec3 q = c.at({d.x, 0, d.z * (a.kind == VK_BUS ? 1.05f : 1.f)});
  q.y = W.ground(q.x, q.z, c.p.y + .8f).y;
  life.stepOut(q, atan2f(hero.p.z - q.z, hero.p.x - q.x) + (mood ? PI : 0), who, mood);
  noiseAt(SX_DOOR, q, .5f);
  if (!mood) noiseAt(SX_SHOUT, q + vec3{0, 1.6f, 0}, .8f, who.fem ? 1.6f : 1);
  c.driver = DR_NONE;
  c.door = c.s().cls == VC_CAR && a.kind != VK_BUS ? 1.f : 0;
  c.locked = false;
  c.in = VehCtl();
  if (c.mode == VM_RAIL) c.mode = VM_SIM, c.in.hand = true;
  c.lane = -1;
  loosen(a);
  slot[a.car] = 0;
  stray.push_back({a.car, a.gen, gTime});
  a.on = false;
  a.car = -1;
}
// Physics has this car. When it has come to rest its driver collects himself and drives on, limps on, or gives up.
inline void Traffic::crashed(int i, float dt) {
  Agent &a = ag[i];
  Vehicle &c = cars.v[a.car];
  a.p = c.p;
  a.dir = norm(flat(c.fwd()));
  a.v = len(c.v);
  a.tm += dt;
  if (player.target == a.car) {
    a.tm = 0;
    if (c.mode == VM_RAIL) c.mode = VM_SIM;
    return;
  }
  if (c.driver < 0) {
    if (VEH[a.kind].cls != VC_CAR || c.wrecked) {
      loosen(a);
      slot[a.car] = 0;
      stray.push_back({a.car, a.gen, gTime});
      a.on = false;
      return;
    }
  }
  const Vehicle *h = hero.mode == PM_CAR && hero.veh >= 0 && hero.veh != a.car ? &cars.v[hero.veh] : nullptr;
  const bool shoved = h && h->in.thr > .3f && dot(h->fwd(), c.p - h->p) > 0 &&
                      len(flat(h->p - c.p)) < c.s().half.x + h->s().half.x + .7f;  // his foot slips off the brake when the player pushes
  c.in = VehCtl();
  c.in.brk = shoved ? .10f : 1;
  c.lights |= a.limp ? VL_LEFT | VL_RIGHT : 0;
  const bool bad = broke(c), still = len(c.v) < .4f;
  if (bad && (still || c.fireT > 1.2f) && a.tm > .8f) {
    getOut(a, c.fireT > 0 || c.health < .1f || (a.gen & 3) ? 1 : 0);
    return;
  }
  if (!still && a.st == T_HIT) return;
  if (a.st == T_HIT) {
    a.wait += dt;
    const float dazed = 1.0f + (a.gen % 13) * .16f + sat(c.hitV / 14) * 1.5f;
    if (a.wait < dazed) return;
    const bool him = c.blame == DR_PLAYER && len(hero.p - c.p) < 24;
    if (him && c.hitV > 3 && (a.gen >> 3) % 100 < 30 && a.kind != VK_BUS && VEH[a.kind].cls == VC_CAR) {
      getOut(a, (a.gen >> 6) % 3 == 0);
      return;
    }
    if (him) noiseAt(SX_SHOUT, c.p + vec3{0, 1, 0}, .7f, a.gen & 1 ? 1.6f : 1), a.honk = 0, blow(a, .5f);
    a.st = T_BACK;
    a.tm = 0;
    a.wait = 0;
    a.limp = c.health < .55f;
  }
  if (rejoin(a) || (gTown.on && a.tm > 6 && rejoin(a, true))) return;
  if (a.tm > 13) {
    gaveUp++;
    getOut(a, 0);
    return;
  }  // steer back by hand, forwards and backwards in turns
  float s = 0;
  int l = gMap.nearest(c.p, &s, a.dir, true, 9);
  if (l < 0) l = gMap.nearest(c.p, &s, {0, 0, 0}, true, 16);
  if (l < 0) return;
  vec3 p, d;
  eval(l, s, p, d);
  const vec3 q = p + d * 6.5f;
  const float ahead = space(a, i, 1), behind = space(a, i, -1);
  const bool back = (fmodf(a.tm, 4.6f) > 2.6f || ahead < 1.2f) && behind > 1;
  const float err = dot(a.dir, d) > .3f ? atan2f(c.local(q).z, c.local(q).x) : wrapPi(atan2f(d.z, d.x) - c.yaw());
  c.in.brk = 0;
  c.in.thr = back ? (c.speed() > -2.4f ? -.5f : 0) : c.speed() < 2.6f && ahead > 1 ? .45f : 0;
  if (!back && ahead < 1) c.in.brk = 1;
  c.in.steer = clampf(err * 1.6f, -1, 1) * (back ? -1.f : 1.f);
  c.lights |= VL_LEFT | VL_RIGHT;
}
// A car that stands more or less along a lane is put back on its rails exactly where it is.
// loose: he has tried to steer back for a while and stands in a crossing: any path not too far off his heading will do, or he would leave the car there and nobody gets by.
inline bool Traffic::rejoin(Agent &a, bool loose) {
  Vehicle &c = cars.v[a.car];
  const VehSpec &sp = c.s();
  if (gTown.on ? dot(c.up(), terrainN(c.p.x, c.p.z)) < .985f : c.up().y < .985f && fabsf(c.p.y) < .3f) return false;
  if (len(c.v) > 1.2f || len(c.w) > .5f) return false;
  Vehicle *const t = c.kind == VK_SEMI ? cars.mate(c) : nullptr;
  if (t && (t->up().y < .985f || len(t->v) > 1.2f || dot(t->fwd(), c.fwd()) < .6f)) return false;
  const vec3 F = c.at({sp.axF, 0, 0}), f = norm(flat(c.fwd()));
  float s = 0;
  int l = gMap.nearest(F, &s, f, false, 4.4f, a.bus < 0);
  if (l < 0) l = gMap.nearest(F, &s, f, true, 4.4f, a.bus < 0);
  vec3 p, d;
  const bool shut_ = l >= 0 && gMap.lane[l].link && geo[l].shut;
  if (loose || shut_) {
    float best = 4.4f;
    const auto look = [&](int k) {
      for (float x = .5f; x < gMap.lane[k].len; x += .5f) {
        eval(k, x, p, d);
        const float m = len(F - p) + (loose ? 3 * (1 - dot(d, f)) : 0);
        if (m < best && dot(d, f) > (loose ? .3f : .62f)) best = m, l = k, s = x;
      }
    };
    const int at = shut_ ? gMap.lane[l].n0 : -1;
    l = -1;
    for (size_t nd = 0; nd < gMap.node.size(); nd++)
      if (loose ? len(gMap.node[nd].p - F) < 24 : (int)nd == at)
        for (int e : gMap.node[nd].in) {
          if (loose && !geo[e].shut && !gMap.lane[e].red) look(e);
          for (int k : gMap.lane[e].next)
            if (!geo[k].shut) look(k);
        }
  }  // nobody drives there: the nearest way that is open
  if (l < 0) return false;
  eval(l, s, p, d);
  s = clampf(s + dot(F - p, d), 0, gMap.lane[l].len);
  eval(l, s, p, d);
  const float side = dot(F - p, vec3{-d.z, 0, d.x});
  if (dot(d, f) < (loose ? .3f : .62f) || fabsf(side) > 4.2f || fabsf(F.y - p.y) > .35f || s < .5f || s > gMap.lane[l].len - .5f) return false;
  a.plan[0] = l;
  a.path = -1;
  a.back[0] = a.back[1] = -1;
  a.s = s;
  a.lat = side;
  a.latV = 0;
  a.latT = 0;
  a.v = a.acc = a.want = 0;
  a.F = F;
  a.F.y = p.y;
  a.T = c.at({sp.axR, 0, 0});
  a.T.y = p.y;
  a.dir = f;
  a.halt = H_NONE;
  a.haltLane = -1;
  a.run = false, a.stops = -1;
  a.wait = 0;
  a.dive = a.diveV = a.roll = 0;
  a.honk = 0;
  extend(a, 0);
  a.ticket = ++tickets;
  a.st = T_DRIVE;
  if (a.bus >= 0) busBack(a), extend(a, 0);
  a.at = tick;
  if (a.rig = t; t) {
    a.U = t->at({VEH[VK_TRAILER].axR, 0, 0}), a.tcol = t->col, a.tail = t->id, slot[t->id] = a.tgen = t->gen;
    t->mode = VM_RAIL, t->lane = l, t->v = t->w = {0, 0, 0};
    drag(a);
  }
  c.mode = VM_RAIL;
  c.lane = l;
  c.v = c.w = {0, 0, 0};
  sort();
  return true;
}
inline bool Traffic::adopt(int car, bool steer) {
  if (car < 0 || !cars.v[car].on || cars.v[car].driver < DR_CIVIL || slot[car] || cars.v[car].kind == VK_TRAILER || cars.v[car].kind == VK_CART) return false;  // no lane would hold a cart to its 24 km/h
  for (auto &a : ag)
    if (!a.on) {
      Vehicle &c = cars.v[car];
      a = Agent();
      a.on = true;
      a.kind = (uint8_t)c.kind;
      a.gen = c.gen;
      a.col = c.col;
      a.drv = (int8_t)c.driver;
      a.car = car;
      a.off = r.r(.8f, 1.8f);
      a.rude = .3f;
      a.at = tick;
      if (!rejoin(a)) {
        if (!steer) {
          a.on = false;
          a.car = -1;
          return false;
        }
        a.st = T_BACK;
        a.p = c.p;
        a.dir = norm(flat(c.fwd()));
        if (c.mode != VM_SIM) c.mode = VM_SIM;
      }
      slot[car] = a.gen;
      return true;
    }
  return false;
}
// An abandoned car or motorcycle stands in the way: whoever walks closest goes there, gets in and drives on.
inline bool Traffic::fetch(int car) {
  Vehicle &v = cars.v[car];
  const vec3 f = yawDir(v.yaw()), to = v.p + vec3{f.z, 0, -f.x} * (v.up().y < .6f ? 1.3f : v.s().half.z + .45f);
  int b = -1;
  float bd = 26;
  for (int i = 0; i < NPC_N; i++) {
    auto &n = life.npc[i];
    if (!n.on || n.rag >= 0 || n.puppet || n.vendor || n.ward || n.kit || n.car >= 0) continue;
    const float D = len(flat(n.p - to));
    if ((n.mode == Life::M_GO || n.mode == Life::M_ACT) && len(flat(n.goal - to)) < .5f) {
      if (D > .8f && (n.t < 0 || D > 2.6f)) return false;
      v.driver = DR_CIVIL;
      if (v.up().y < .9f) v.q = qaxis({0, 1, 0}, -v.yaw()), v.p.y += .3f, v.w = v.v = {0, 0, 0};
      if (adopt(car, true)) {
        life.drop(i);
        v.in = VehCtl();
        return true;
      }
      v.driver = DR_NONE;
      return false;
    }
    if (n.mode == Life::M_WALK && n.mate < 0 && fabsf(n.p.y - v.p.y) < 1.5f && D < bd) bd = D, b = i;
  }
  if (b >= 0) {
    auto &n = life.npc[b];
    n.mode = Life::M_GO;
    n.act = Life::AC_NONE;
    n.goal = to;
    n.t = -bd / 2;
    n.want = std::max(n.want, 1.9f);
    n.fuss = 3;
  }
  return false;
}
// ---- what is drawn -----------------------------------------------------------
// The drivers without a slot in `cars` are written down thirty times a second for as long as a replay can reach back.
inline void Traffic::record() {
  const int k = (int)(recN++ % FAR_N);
  recT[k] = gTime;
  auto &o = rec[k];
  o.clear();
  for (auto &a : ag)
    if (a.on && a.car < 0) {
      const float late = (tick - a.at) * DT;
      o.push_back({a.p + a.dir * (a.v * late), a.v, atan2f(a.dir.z, a.dir.x), asinf(clampf(a.dir.y, -1, 1)), fmodf(a.odo, 500.f), a.gen, a.lights, a.kind,
                   b8(a.col.x), b8(a.col.y), b8(a.col.z)});
      if (vec3 d; a.rig) {
        const vec3 p = trailer(a, d);
        o.push_back({p + d * (a.v * late), a.v, atan2f(d.z, d.x), asinf(clampf(d.y, -1, 1)), fmodf(a.odo, 500.f), a.tgen, a.lights, VK_TRAILER, b8(a.tcol.x), b8(a.tcol.y), b8(a.tcol.z)});
      }
    }
}
// Vehicles for the renderer beyond those in the snapshot: far traffic as it was at that moment, and the cars at the kerbs.
inline void Traffic::gather(const Snap &s, const View &v) {
  extra.clear();
  if (!ready || !recN) return;
  uint32_t here[VEH_MAX];
  int nh = 0;
  for (auto &o : s.veh_)
    if (o.kind >= 0) here[nh++] = o.gen;
  std::sort(here, here + nh);
  auto real = [&](uint32_t g) { return std::binary_search(here, here + nh, g); };
  const vec3 look = norm(v.at - v.eye);
  const float side = 1 / sqrtf(1 + powf(std::max(gWide, tanf(std::min(v.fov, 2.4f) * .5f) * 2.05f), 2));
  auto inView = [&](vec3 p, float R) {
    const vec3 d = p - v.eye;
    const float x = dot(d, look), L = len(d);
    return L < 14 || x > L * side - R * 1.6f || (gBehind && -x > L * .8f - R);
  };
  long a = std::max(0L, recN - FAR_N), b = recN - 1;
  while (a < b) {
    const long m = (a + b + 1) / 2;
    if (recT[m % FAR_N] <= s.t + 1e-3f)
      a = m;
    else
      b = m - 1;
  }
  const float dt = clampf(s.t - recT[a % FAR_N], 0, .05f);
  for (auto &f : rec[a % FAR_N]) {
    const vec3 d{cosf(f.yaw) * cosf(f.pitch), sinf(f.pitch), sinf(f.yaw) * cosf(f.pitch)}, p = f.p + d * (f.v * dt);
    if (!inView(p, f.kind == VK_TRAILER ? 10 : 6) || real(f.gen)) continue;
    VehS o;
    o.p = p;
    o.q = qbasis(d, {0, 1, 0});
    o.col = {f.r / 255.f, f.g / 255.f, f.b / 255.f};
    o.kind = f.kind;
    o.gen = f.gen;
    o.lights = f.lights;
    o.driver = f.kind == VK_POLICE ? DR_COP : DR_CIVIL;
    o.spinF = o.spinR = fmodf((f.odo + f.v * dt) / VEH[f.kind].wheelR, TAU * 40);
    for (float &q : o.susp) q = VEH[f.kind].cls == VC_CAR ? SUSP_REST : BIKE_SAG;
    if (VEH[f.kind].cls != VC_CAR) o.ex[BX_KICK] = -sat(1.2f - f.v);
    extra.push_back(o);
  }
  for (int i : near_) {
    const Spot &k = spot[i];
    if (!k.in || (s.t - k.gone < 900 && (s.t > k.gone || k.gone > 1e8f)) || !inView(k.p, 4) || len(k.p - v.eye) > 250 || real(k.id)) continue;
    VehS o;
    o.p = k.p;
    o.q = qaxis({0, 1, 0}, -k.yaw);
    if (vec2 e; (k.home || k.display == 1) && (gTown.lift(k.p.x, k.p.z, &e), true)) o.q = qbasis(norm(projPlane(yawDir(k.yaw), Town::normal(e))), Town::normal(e));  // as Garage::spawn()
    o.col = k.col;
    o.kind = k.kind;
    o.gen = k.id;
    for (float &q : o.susp) q = VEH[k.kind].cls == VC_CAR ? SUSP_REST : BIKE_SAG;
    if (k.kind == VK_TRAILER) o.ex[0] = 1;
    if (VEH[k.kind].cls != VC_CAR) o.ex[BX_KICK] = 1, o.steer = .30f;
    extra.push_back(o);
  }
  for (auto &g : Kit::garages()) {  // customers' cars on the lifts, another one every day
    if (len(flat(g.p - v.eye)) > 160) continue;
    for (size_t i = 0; i < g.bay.size(); i++) {
      const auto &b = g.bay[i];
      if (!b.lift) continue;
      Rng r((uint32_t)(gEnv.day * 7919 + i * 31 + 5));
      VehS o;
      o.p = xform(g.X * mTrans(b.mid) * mYaw(b.yaw - g.yaw), {-std::min(b.deep * .5f, 3.2f), Kit::LIFT + .1f, 0});
      o.q = qaxis({0, 1, 0}, -b.yaw);
      static const int8_t kind[] = {VK_HATCH, VK_SALOON, VK_CROSS};
      static const unsigned paint[] = {0x9a2a24, 0xc8ccd0, 0x24344e, 0x2c4a38, 0x6a6e74, 0xe4e2dc};
      o.kind = kind[r.i(3)], o.col = rgb(paint[r.i(6)]), o.gen = 0x7a000000u + (uint32_t)(&g - Kit::garages().data()) * 16 + (uint32_t)i;
      for (float &q : o.susp) q = 0;  // the wheels hang
      extra.push_back(o);
    }
  }
}
static const std::vector<VehS> &farTraffic(const Snap &s, const View &v) {
  traffic.gather(s, v);
  return traffic.extra;
}

// ---- signals -----------------------------------------------------------------
// Lamps in the housings of Kit::signalHeads, as instances of a few small meshes. They depend on the time and gSignals alone; a clip brings the latter along, see ClipTape.
struct SignalArt {
  enum { LAMP = 0, HAND = 3, MAN = 4, LEFT = 5, BOX = 6 };
  GpuMesh m[7];
  std::vector<std::vector<Kit::SignalHead>> head;
  void init() {
    static const unsigned lit[] = {0x2ee68a, 0xffb81c, 0xff2a14};
    for (int i = 0; i < 3; i++) {
      Mesh o;
      MB b(&o);
      b.st = S(lit[i], M_GLOW, .5f, .62f);
      b.cyl({.021f, 0, 0}, {.034f, 0, 0}, .112f, .098f, 14);
      b.st = S(lerp(rgb(lit[i]), vec3{1, 1, 1}, .45f), M_GLOW, .5f, .8f);
      b.cyl({.034f, 0, 0}, {.037f, 0, 0}, .055f, .05f, 10);
      m[i].upload(o);
    }
    auto bar = [](MB &b, float z0, float y0, float z1, float y1, float w) {
      vec3 p{.0395f, y0, z0}, q{.0395f, y1, z1}, d = norm(q - p), n{0, -d.z * w, d.y * w};
      b.quad(p + n, p - n, q - n, q + n);
      b.quad(p - n, p + n, q + n, q - n);
    };
    {
      Mesh o;
      MB b(&o);
      b.st = S(0xff6a1c, M_GLOW, .5f, .62f);
      bar(b, 0, -.10f, 0, .012f, .042f);
      static const float f[4][2] = {{-.032f, .078f}, {-.011f, .10f}, {.011f, .096f}, {.032f, .07f}};
      for (auto &q : f) bar(b, q[0], .0f, q[0], q[1], .0082f);
      bar(b, .034f, -.045f, .073f, .018f, .0095f);
      m[HAND].upload(o);
    }
    {
      Mesh o;
      MB b(&o);
      b.st = S(0xf6f2e6, M_GLOW, .5f, .55f);
      b.cyl({.038f, .088f, .004f}, {.040f, .088f, .004f}, .017f, .017f, 9);
      bar(b, .002f, .066f, -.004f, -.008f, .019f);
      bar(b, -.004f, -.006f, .026f, -.055f, .0095f);
      bar(b, .026f, -.055f, .022f, -.105f, .0085f);
      bar(b, -.006f, -.006f, -.024f, -.06f, .0095f);
      bar(b, -.024f, -.06f, -.052f, -.098f, .0085f);
      bar(b, .006f, .056f, .040f, .018f, .0075f);
      bar(b, .040f, .018f, .060f, .026f, .0065f);
      bar(b, -.004f, .056f, -.034f, .026f, .0075f);
      bar(b, -.034f, .026f, -.040f, -.010f, .0065f);
      m[MAN].upload(o);
    }
    {
      Mesh o;
      MB b(&o);
      b.st = S(0x2ee68a, M_GLOW, .5f, .62f);
      bar(b, .085f, 0, -.05f, 0, .016f);
      bar(b, -.085f, .004f, -.02f, .066f, .016f);
      bar(b, -.085f, -.004f, -.02f, -.066f, .016f);
      m[LEFT].upload(o);
    }
    {  // the head for those who turn left, on the end of the arm
      Mesh o;
      MB b(&o);
      Kit::housing(b, {0, 0, 0}, 0, false);
      b.st = S(0xd8a010, M_PLAIN, .5f);
      b.box({-.07f, 0, 0}, {.012f, .6f, .3f});
      b.st = S(0xa8b0b4, M_METAL, .5f, 0, .4f);
      b.cyl({-.15f, 0, .1f}, {-.15f, 0, .95f}, .035f, .035f, 6);
      m[BOX].upload(o);
    }
    head.resize(gMap.node.size());
    for (size_t i = 0; i < head.size(); i++)
      if (gMap.node[i].signal) Kit::signalHeads((int)i, head[i]);
  }
};
static SignalArt signalArt;
// Behind a bus or a truck the camera rides at the height of the lights, and one of them could fill the whole picture.
static float overSignals(vec3 eye) {
  float y = -1e9f;
  for (size_t i = 0; i < signalArt.head.size(); i++) {
    if (signalArt.head[i].empty() || len(gMap.node[i].p - eye) > 60) continue;
    for (auto &h : signalArt.head[i])
      if (const float d = len(flat(h.p - eye)); !W.signalDown(h.post) && d < 2.2f && fabsf(eye.y - h.p.y) < 2.2f && eye.y > h.p.y - 1) y = std::max(y, h.p.y + .1f + 1.4f * smooth(2.2f, 1.1f, d));
  }
  return y;
}
inline void Traffic::drawSignals(MB &b, vec3 eye) {
  for (auto &o : extra)
    if (VEH[o.kind].cls != VC_CAR && o.driver >= 0)
      if (float L = len(o.p - eye); L < 150 || (o.kind == VK_BMX && gTown.on)) {
        bool lid = o.kind != VK_BMX;
        Look l = driverLook(o);
        Skel k = riderSkel(o, l, lid ? 0 : .5f);
        if (lid) l.hatT = 0, l.hairT = 3;
        drawPerson(b, k, l, 2);
        if (lid) drawHelmet(k, o.kind == VK_SCOOTER ? rgb(0xeeeae0) : o.kind == VK_CHOPPER ? rgb(0x18181a) : o.col, true);
      }  // riders of the bikes in far traffic
  static const vec3 glow[] = {{.10f, 1, .45f}, {1, .62f, .08f}, {1, .10f, .05f}};
  const float dark = gEnv.night();
  int lights = 0;
  if (signalArt.head.empty()) signalArt.init();
  for (size_t id = 0; id < signalArt.head.size(); id++) {
    const vec3 c = gMap.node[id].p;
    const float D = len(c - eye);
    if (D > 330 || signalArt.head[id].empty()) continue;
    for (auto &h : signalArt.head[id]) {
      const vec3 d = h.p - eye;
      if (dot(d, h.n) > 0 || W.signalDown(h.post)) continue;
      const Signal s = gMap.light((int)id, h.phase, gTime);
      const mat4 X = mAt(h.p, atan2f(h.n.z, h.n.x));
      if (h.phase > 1) R.inst(&signalArt.m[SignalArt::BOX], X);
      if (h.walk) {
        if (D > 130) continue;
        const bool go = s == SG_GREEN && gMap.light((int)id, h.phase, gTime + 6) == SG_GREEN, wait = s == SG_RED;
        if (go || wait || fmodf(gTime, 1.f) < .55f) R.inst(&signalArt.m[go ? SignalArt::MAN : SignalArt::HAND], X);
        continue;
      }
      R.inst(&signalArt.m[h.phase > 1 && s == SG_GREEN ? (int)SignalArt::LEFT : s], X * mTrans({0, (s - 1) * .3f, 0}));
      if (dark > .3f && D < 60 && lights < 14 && h.p.y - (gTown.on ? gTown.lift(h.p) : 0) > 4) {
        lights++;
        R.light(h.p + h.n * .7f + vec3{0, (s - 1) * .3f, 0}, glow[s] * (dark * .8f), 9);
      }
    }
  }
}
