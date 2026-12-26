// For play.inc, inside struct Take: drives the vehicles of trades.h with the keys alone, as a person who looks before he turns. Nothing here moves a truck.
//   drivejob=v,1  (1: the streets are empty) the whole job from the seat, at v m/s on the road: gigrun on the streets, a plan of its own in yards (give a span, and gigrun=v,1 with the same)
//   yards       can a rig get to each dock from the street and away again? Only plans, needs no picture
struct Pilot {
  struct P {
    float x, z, a, b;  // middle of the rear axle, way it faces, way the trailer faces
    int8_t dir;
    float k;  // curve, 1/m
  };
  Yardage y;
  std::vector<float> room;  // metres to the nearest thing, by squares
  std::vector<P> way;
  size_t at = 0;
  bool rig = false;
  size_t most = 5000000, looked = 0;
  float lock = .9f;  // how much of it he uses
  int kind = VK_SEMI, why = 0;
  static constexpr int N = Yardage::N, A = 48;
  static float hitch() { return HITCH.x - VEH[VK_SEMI].axR; }
  float half(int k) const { return VEH[k].half.x; }
  float space(float x, float z) const {
    const int i = (int)floorf(x - y.mid.x) + N / 2, k = (int)floorf(z - y.mid.y) + N / 2;
    return i < 0 || k < 0 || i >= N || k >= N ? 0 : room[k * N + i];
  }
  void look(vec2 c, const std::vector<const Vehicle *> &mine) {
    y.survey(c);
    for (auto &q : cars.v) {
      if (!q.on || q.mode == VM_RAIL || dot(q.v, q.v) > .3f) continue;
      bool own = false;
      for (auto *m : mine) own |= m == &q;
      if (own || fabsf(q.p.x - c.x) > N / 2 || fabsf(q.p.z - c.y) > N / 2) continue;
      const vec3 h = q.s().half;
      for (float a = -h.x; a <= h.x; a += .5f)
        for (float b = -h.z; b <= h.z; b += .5f) {
          const vec3 p = q.at({a, 0, b});
          const int i = (int)floorf(p.x - y.mid.x) + N / 2, k = (int)floorf(p.z - y.mid.y) + N / 2;
          if (i >= 0 && k >= 0 && i < N && k < N) y.free_[k * N + i] = 0;
        }
    }
    room.assign(N * N, 9);
    for (int k = 0; k < N; k++)
      for (int i = 0; i < N; i++)
        if (!y.free_[k * N + i]) room[k * N + i] = 0;
    for (int pass = 0; pass < 2; pass++)
      for (int q = 0; q < N * N; q++) {
        const int e = pass ? N * N - 1 - q : q, i = e % N, k = e / N, s = pass ? 1 : -1;
        const auto t = [&](int di, int dk, float d) {
          if (i + di >= 0 && i + di < N && k + dk >= 0 && k + dk < N) room[e] = std::min(room[e], room[(k + dk) * N + i + di] + d);
        };
        t(s, 0, 1), t(0, s, 1), t(s, s, 1.414f), t(-s, s, 1.414f);
      }
  }
  P start{0, 0, 0, 0, 1, 0};
  bool fits(const P &p, float air) const {
    if (len(vec2{p.x - start.x, p.z - start.z}) < 9) air = std::min(air, 1.05f);  // out of a gap he stands in
    const VehSpec &s = VEH[kind];
    for (float d = -s.half.x + 1.1f; d <= s.half.x - 1; d += 1.2f)
      if (space(p.x + cosf(p.a) * (d - s.axR), p.z + sinf(p.a) * (d - s.axR)) < air) return false;
    if (!rig) return true;
    const vec2 h{p.x + cosf(p.a) * hitch(), p.z + sinf(p.a) * hitch()};
    for (float d = -VEH[VK_TRAILER].half.x + 1.1f; d < 5; d += 1.3f)
      if (space(h.x + cosf(p.b) * (d - KINGPIN.x), h.y + sinf(p.b) * (d - KINGPIN.x)) < air) return false;
    return true;
  }
  P go(P p, float k, float ds) const {
    const float h = hitch(), be = wrapPi(p.a - p.b), da = k * ds;
    p.x += cosf(p.a + da * .5f) * ds, p.z += sinf(p.a + da * .5f) * ds;
    p.a = wrapPi(p.a + da);
    if (rig) p.b = wrapPi(p.b + ds * (sinf(be) + h * k * cosf(be)) / TOW);
    else p.b = p.a;
    p.k = k, p.dir = ds < 0 ? -1 : 1;
    return p;
  }
  // From a to where `done` says yes. guess: metres still to go, never 0 before.
  bool plan(P a, const std::function<bool(const P &)> &done, const std::function<bool(vec2)> &goal, float air = 1.5f, bool back = false) {  // back: looked for from its end, where it is narrow, and turned round
    way.clear(), at = 0, start = a;
    std::vector<float> far_(N * N, 1e9f);
    std::vector<int> q;
    for (int e = 0; e < N * N; e++)
      if (room[e] >= air && goal({y.mid.x + e % N - N / 2 + .5f, y.mid.y + e / N - N / 2 + .5f})) far_[e] = 0, q.push_back(e);
    for (size_t n = 0; n < q.size(); n++)
      for (int o : {1, -1, N, -N})
        if (const int e = q[n] + o; e >= 0 && e < N * N && room[e] >= air && far_[e] > 1e8f) far_[e] = far_[q[n]] + 1, q.push_back(e);
    const auto guess = [&](const P &p) {
      const int i = (int)floorf(p.x - y.mid.x) + N / 2, k = (int)floorf(p.z - y.mid.y) + N / 2;
      return i < 0 || k < 0 || i >= N || k >= N ? 1e9f : far_[k * N + i] * .85f;
    };
    struct Node {
      P p;
      float g;
      int from;
    };
    std::vector<Node> node{{a, 0, -1}};
    std::unordered_map<uint64_t, float> seen;
    typedef std::pair<float, int> F;
    std::priority_queue<F, std::vector<F>, std::greater<F>> open;
    open.push({guess(a), 0});
    why = 1;
    if (guess(a) > 1e8f)  // too close to something: the nearest way on
      for (int e = 0; e < N * N; e++)
        if (const float d = len(vec2{y.mid.x + e % N - N / 2 + .5f - a.x, y.mid.y + e / N - N / 2 + .5f - a.z}); d < 9 && far_[e] > 1e8f) far_[e] = 60;
    if (guess(a) > 1e8f) return false;
    const float K = tanf(VEH[kind].steer * lock) / (VEH[kind].axF - VEH[kind].axR);
    const auto key = [&](const P &p) {
      return (uint64_t)((int)floorf(p.x - y.mid.x) + 200) << 40 | (uint64_t)((int)floorf(p.z - y.mid.y) + 200) << 28 | (uint64_t)((int)floorf((p.a + PI) / TAU * A) % A) << 14 | (uint64_t)(rig ? (int)floorf((p.b + PI) / TAU * A) % A : 0) << 4 | (p.dir > 0);
    };
    why = 2;
    while (!open.empty() && node.size() < most) {
      const int n = open.top().second;
      open.pop();
      const Node e = node[n];
      if (const auto s = seen.find(key(e.p)); s != seen.end() && s->second < e.g - 1e-3f) continue;
      if (done(e.p)) {
        for (int i = n; i >= 0; i = node[i].from) way.push_back(node[i].p);
        if (back) {
          for (size_t i = 0; i < way.size(); i++) way[i].dir = -way[i].dir;  // it stands from the far end already: only what leads to each is one off
          for (size_t i = way.size(); i-- > 1;) way[i].dir = way[i - 1].dir, way[i].k = way[i - 1].k;
        } else
          std::reverse(way.begin(), way.end());
        if (way.size() > 1) way[0].dir = way[1].dir;
        why = 0;
        return true;
      }
      for (int dir : {1, -1})
        for (float k : {0.f, K * .5f, -K * .5f, K, -K}) {
          P p = e.p;
          bool ok = true;
          for (int i = 0; ok && i < 2; i++) {
            p = go(p, k, dir * .8f);
            ok = !rig || fabsf(wrapPi(p.a - p.b)) < ((back ? -dir : dir) < 0 ? .85f : 1.15f);
          }
          if (!ok || !fits(p, air)) continue;
          const float g = e.g + 1.6f * ((back ? -dir : dir) < 0 ? 1.7f : 1) + (dir != e.p.dir && e.from >= 0 ? 14 : 0) + fabsf(k - e.p.k) * 3 / K * .3f, h = guess(p);
          if (h > 1e8f) continue;
          auto &s = seen[key(p)];
          if (s > 0 && s <= g) continue;
          s = g;
          node.push_back({p, g, n}), open.push({g + h * 2.2f, (int)node.size() - 1});
        }
    }
    looked = node.size();
    return false;
  }
  static P from(const Vehicle &c, const Vehicle *t) {
    const vec3 p = c.at({c.s().axR, 0, 0});
    return {p.x, p.z, c.yaw(), t ? t->yaw() : c.yaw(), 1, 0};
  }
  // ---- places ----
  static P docked(const Trades::Dock &d, float gap) {
    const vec2 v = Trades::outOf(d), h = d.p + v * (KINGPIN.x - .5f + gap - hitch());
    return {h.x, h.y, d.yaw * PI / 180, d.yaw * PI / 180, 1, 0};
  }
  bool toDock(P a, const Trades::Dock &d) {  // from where he stands, or further on along his lane
    const vec2 v{cosf(a.a), sinf(a.a)};
    const auto on = [&](vec2 p, float aside) {
      const vec2 e = p - vec2{a.x, a.z};
      return fabsf(-e.x * v.y + e.y * v.x) < aside && dot(e, v) > -.5f && dot(e, v) < 45;
    };
    if (!plan(docked(d, 1.2f), [&](const P &p) { return on({p.x, p.z}, .7f) && fabsf(wrapPi(p.a - a.a)) < .1f && fabsf(wrapPi(p.b - a.b)) < .12f; }, [&](vec2 p) { return on(p, 1); }, 1.4f, true)) return false;
    const float l = (way[0].x - a.x) * v.x + (way[0].z - a.z) * v.y;
    std::vector<P> o;
    for (float s = 0; s < l - .8f; s += 1.6f) o.push_back({a.x + v.x * s, a.z + v.y * s, a.a, a.a, 1, 0});
    way.insert(way.begin(), o.begin(), o.end());
    return true;
  }
  bool fromAnyLane(const Trades::Dock &d) {  // is there a way in at all?
    return plan(docked(d, 1.2f), [&](const P &p) {
      if (gTown.at(p.x, p.z) != TC_ROAD || fabsf(wrapPi(p.a - p.b)) > .12f) return false;
      float s;
      vec3 q;
      const vec3 e{p.x, gTown.lift(p.x, p.z), p.z};
      const int l = gMap.nearest(e, &s, yawDir(p.a), false, 3);
      return l >= 0 && !gMap.lane[l].link && gTown.road[gMap.lane[l].road].rank < 7 && s > 14 && len(flat(gMap.at(l, s, &q) - e)) < 1 && dot(q, yawDir(p.a)) > .99f;
    }, [&](vec2 p) {
      float s;
      if (gTown.at(p.x, p.y) != TC_ROAD) return false;
      const int l = gMap.nearest({p.x, gTown.lift(p.x, p.y), p.y}, &s, {0, 0, 0}, false, 3);
      return l >= 0 && gTown.road[gMap.lane[l].road].rank < 7;
    }, 1.35f, true);
  }
  bool toTrailer(P a, vec3 pin, float face) {
    const vec2 v{cosf(face), sinf(face)}, u{-v.y, v.x}, o{pin.x, pin.z};
    return plan(a, [&](const P &p) {
      const vec2 e = vec2{p.x, p.z} - o;
      return fabsf(wrapPi(p.a - face)) < .08f && fabsf(dot(e, u)) < .3f && dot(e, v) > 2.5f && dot(e, v) < 12;
    }, [&](vec2 p) { const vec2 e = p - o; return fabsf(dot(e, u)) < 1 && dot(e, v) > 2.5f && dot(e, v) < 12; }, 1.45f);
  }
  bool toRoad(P a, float air = 1.5f) {
    return plan(a, [&](const P &p) {
      if (gTown.at(p.x, p.z) != TC_ROAD || fabsf(wrapPi(p.a - p.b)) > .5f) return false;
      float s;
      const vec3 e{p.x, gTown.lift(p.x, p.z), p.z};
      vec3 d;
      const int l = gMap.nearest(e, &s, yawDir(p.a), false, 3);
      return l >= 0 && !gMap.lane[l].link && gTown.road[gMap.lane[l].road].rank < 7 && len(flat(gMap.at(l, s, &d) - e)) < (rig ? 1.2f : 2.f) && dot(d, yawDir(p.a)) > (rig ? .97f : .88f);
    }, [&](vec2 p) {
      float s;
      if (gTown.at(p.x, p.y) != TC_ROAD) return false;
      const int l = gMap.nearest({p.x, gTown.lift(p.x, p.y), p.y}, &s, {0, 0, 0}, false, 3);
      return l >= 0 && gTown.road[gMap.lane[l].road].rank < 7;
    }, air);
  }
  bool toLine(P a, vec3 to, float face, float along0, float along1, float aside, float turn) {  // a truck without a trailer: onto a line, facing along it
    const vec2 v{cosf(face), sinf(face)}, u{-v.y, v.x}, o{to.x, to.z};
    return plan(a, [&](const P &p) {
      const vec2 e = vec2{p.x, p.z} - o;
      return fabsf(wrapPi(p.a - face)) < turn && fabsf(dot(e, u)) < aside && dot(e, v) > along0 && dot(e, v) < along1;
    }, [&](vec2 p) { const vec2 e = p - o; return fabsf(dot(e, u)) < aside + .6f && dot(e, v) > along0 && dot(e, v) < along1; }, 1.4f);
  }
  // ---- the keys ----
  // Follows the way. False when it is through; lost says it is too far off it.
  bool lost = false;
  float waited = 0;
  bool follow(Vehicle &c, const Vehicle *t, bool *want, int i, float top) {
    lost = false;
    if (at >= way.size()) return false;
    const P me = from(c, t);
    size_t end = at;
    while (end + 1 < way.size() && way[end + 1].dir == way[at].dir) end++;
    float bd = 1e9f;
    size_t b = at;
    for (size_t k = at; k <= std::min(end, at + 6); k++)
      if (const float d = len(vec2{way[k].x - me.x, way[k].z - me.z}); d < bd) bd = d, b = k;
    at = b;
    if (bd > 3.5f) lost = true;
    const P &p = way[at], &e = way[end];
    const int dir = p.dir;
    const float left = end > at + 2 ? (end - at) * 1.6f : dir * ((e.x - me.x) * cosf(me.a) + (e.z - me.z) * sinf(me.a)), v = c.speed();
    if (left < .35f && at + 1 >= end) {
      want[K_OLLIE] = true;
      if (fabsf(v) < .15f) at = end + 1;
      return at < way.size();
    }
    const VehSpec &s = c.s();
    const P &n = way[std::min(end, at + 1)];
    float k = n.k;
    const float V = std::max(.8f, fabsf(v));
    if (dir > 0) {
      const P &g = way[std::min(end, at + 3)];
      const float dx = g.x - me.x, dz = g.z - me.z, d = std::max(1.5f, len(vec2{dx, dz})), off = wrapPi(atan2f(dz, dx) - me.a);
      if (d > 2) k = 2 * sinf(off) / d;
    } else if (t) {
      const vec2 h{me.x + cosf(me.a) * hitch(), me.z + sinf(me.a) * hitch()}, B = h - vec2{cosf(me.b), sinf(me.b)} * TOW;
      const vec2 ph{p.x + cosf(p.a) * hitch(), p.z + sinf(p.a) * hitch()}, Q = ph - vec2{cosf(p.b), sinf(p.b)} * TOW;
      const float off = dot(B - Q, vec2{-sinf(p.b), cosf(p.b)}), be = wrapPi(me.a - me.b), tb = wrapPi(me.b - p.b - clampf(.22f * off, -.3f, .3f));
      const float aim = clampf(wrapPi(p.a - p.b) + 1.3f * tb, -.9f, .9f);
      k = sinf(be) / TOW - .45f * wrapPi(aim - be);
    } else {
      const float off = dot(vec2{me.x - p.x, me.z - p.z}, vec2{-sinf(p.a), cosf(p.a)});
      k = p.k + .8f * wrapPi(me.a - p.a - clampf(.3f * off, -.4f, .4f));
    }
    const float st = clampf(atanf((s.axF - s.axR) * k), -s.steer, s.steer);
    (void)V;
    want[K_RIGHT] = c.steer < st - .02f, want[K_LEFT] = c.steer > st + .02f;
    float go = std::min(dir > 0 ? top : std::min(top, 1.5f), sqrtf(std::max(.04f, 2 * .7f * (left - .1f))));
    for (auto &o : cars.v) {  // somebody in the way: wait
      if (!o.on || o.id == c.id || (t && o.id == t->id)) continue;
      const vec3 r = c.local(o.p);
      if (r.x * dir > 0 && fabsf(r.x) < s.half.x + o.s().half.x + 2 && fabsf(r.z) < 1.9f && len(o.v) > .3f && waited < 6) go = 0;
    }
    waited = fabsf(v) < .1f ? waited + 1 / 60.f : 0;
    if (go <= 0) want[K_OLLIE] = true;
    else if (dir > 0) want[K_UP] = v < go, want[K_DOWN] = v > go + .8f;
    else want[K_DOWN] = -v < go, want[K_UP] = -v > go + .4f && i % 2 == 0;
    return true;
  }
};
Pilot pilot;
bool piloting = false;  // gigrun leaves the keys alone
void yards(bool all) {  // all: every trailer the town has at a wall, not only the docks of trades_places.inc
  struct Yd {
    vec2 p;
    float yaw;
    std::string name;
  };
  std::vector<Yd> D;
  if (!all)
    for (auto &d : Trades::docks()) D.push_back({d.p, d.yaw, d.name});
  else
    for (int b = 0; b < gTown.nz; b++)
      for (int a = 0; a < gTown.nx; a++) {
        std::vector<Traffic::Spot> o;
        traffic.homeCars(a, b, o);
        for (auto &k : o)
          if (k.kind == VK_TRAILER) D.push_back({{k.p.x, k.p.z}, k.yaw * 57.29578f, ""});
      }
  int bad = 0;
  for (size_t i = 0; i < D.size(); i++) {
    const Trades::Dock d{D[i].p, D[i].yaw, D[i].name.c_str(), 0};
    const vec2 v = Trades::outOf(d);
    pilot.kind = VK_SEMI, pilot.rig = true, pilot.most = 900000, pilot.lock = .9f;
    pilot.look(d.p + v * 24.f, {});
    if (all) {
      bool ok = true;
      for (float x = 10; ok && x < 36; x += 2)
        for (float z : {-1.6f, 0.f, 1.6f}) {
          const vec2 e = d.p + v * x + vec2{-v.y, v.x} * z;
          ok = ok && pilot.space(e.x, e.y) > .3f;
        }
      if (!ok) continue;
    }
    const float face = d.yaw * PI / 180;
    const vec2 ax = d.p + v * (KINGPIN.x - Pilot::hitch() + 1.5f);
    const Pilot::P a{ax.x, ax.y, face, face, 1, 0};
    if (!pilot.fits(a, 1.35f)) continue;
    const auto sum = [&](float &s, int &t) {
      s = 1.6f * pilot.way.size(), t = 0;
      for (size_t k = 1; k < pilot.way.size(); k++) t += pilot.way[k].dir != pilot.way[k - 1].dir;
    };
    float s1 = 0, s2 = 0;
    int t1 = 0, t2 = 0;
    const bool out = pilot.toRoad(a, 1.35f);
    const int no = pilot.why;
    std::string street = D[i].name;
    if (out) {
      sum(s1, t1);
      const auto e = pilot.way.back();
      float s;
      if (const int l = gMap.nearest({e.x, gTown.lift(e.x, e.z), e.z}, &s, yawDir(e.a), false, 3); l >= 0) street = gTown.text(gTown.road[gMap.lane[l].road].name);
    }
    if (!out && all) continue;
    const bool in = pilot.fromAnyLane(d);
    const int ni = pilot.why;
    if (in) sum(s2, t2);
    bad += !out || !in;
    fprintf(stderr, "yard %zu %.1f %.1f %.1f %s: out %s (%d) %.0f m %d turns, in %s (%d) %.0f m %d turns\n", i, d.p.x, d.p.y, D[i].yaw, street.c_str(), out ? "yes" : "NO", no, s1, t1, in ? "yes" : "NO", ni, s2, t2);
  }
  for (auto &q : Trades::stands()) {  // and can what is lent out get away from where it waits?
    const float a = q.yaw * PI / 180, r = VEH[q.kind].axR;
    pilot.kind = q.kind, pilot.rig = false, pilot.most = 6000000, pilot.lock = 1;
    std::vector<const Vehicle *> none;
    pilot.look(q.at, none);
    const Pilot::P p{q.at.x + cosf(a) * r, q.at.y + sinf(a) * r, a, a, 1, 0};
    const bool ok = pilot.toRoad(p, 1.4f);
    fprintf(stderr, "stand %s %.0f %.0f: fits %d, out %s (%d, %zu looked at), %.0f m, room %.1f\n", q.map, q.at.x, q.at.y, pilot.fits(p, 1.05f), ok ? "yes" : "NO", pilot.why, pilot.looked, pilot.way.size() * 1.6f, pilot.space(p.x, p.z));
  }
  for (auto &d : Trades::docks())  // where else a truck could wait: beside a dock
    for (float o : {-11.7f, -7.8f, 7.8f, 11.7f}) {
      if (all || strstr(d.name, "Adelaide") == nullptr) break;
      const vec2 v = Trades::outOf(d), c = d.p + vec2{-v.y, v.x} * o - v * 3.f;
      const float a = d.yaw * PI / 180, r = VEH[VK_WORK].axR;
      pilot.kind = VK_WORK, pilot.rig = false;
      std::vector<const Vehicle *> none;
      pilot.look(c, none);
      const Pilot::P p{c.x + v.x * r, c.y + v.y * r, a, a, 1, 0};
      const bool ok = pilot.toRoad(p, 1.4f);
      fprintf(stderr, "beside %s %+.1f: %.1f %.1f, fits %d, out %s, %.0f m\n", d.name, o, c.x, c.y, pilot.fits(p, 1.05f), ok ? "yes" : "NO", pilot.way.size() * 1.6f);
    }
  fprintf(stderr, "yards: %zu, %d of them a trap\n", D.size(), bad);
  pilot = Pilot();
}
// ---- whole jobs ----
vec3 driveTo{0, 0, 0};  // where gigrun goes instead of to the mark of the job
bool driveToOn = false;
struct Driver {
  int what = 0;  // 0 on the street, 1 out to it, 2 to the trailer, 3 to the dock, 4 to a line
  bool road = false, door = false;
  const void *seen = nullptr;
  float next = 0, t0 = 0, press = 0, line = 0;
  size_t leg = 0;  // of a ploughed street
  int trade = -1, st = -1;
  std::string said;
} drv;
void tell(float t, const std::string &s) {
  if (s != drv.said) fprintf(stderr, "drive %.1f: %s\n", t, s.c_str());
  drv.said = s;
}
void driveJob(float top, bool alone, bool *want, int i, float t) {
  if (alone && i % 20 == 0)
    for (auto &o : cars.v)
      if (o.on && o.mode == VM_RAIL && !o.mission && len(o.p - hero.p) < 130) cars.remove(o.id);
  if (alone && trades.paper.on && trades.st == Trades::TAKE)  // gigrun waits for ever behind what is parked before him
    for (auto &q : trades.paper.other)
      if (Vehicle *o = Trades::of(q)) cars.remove(o->id);
  piloting = true, driveToOn = false, hero.heat = 0;  // it is rude in traffic, and the police are not what is tried here
  Vehicle *c = hero.veh >= 0 && hero.riding() ? &cars.v[hero.veh] : nullptr;
  if (trades.as < 0) {
    if (drv.trade >= 0) tell(t, fmt("job over, $%ld", hero.cash));
    drv = Driver();
    pilot.way.clear();
    if (c) want[K_OLLIE] = true;
    return;
  }
  if (drv.trade != trades.as || drv.st != trades.st) drv.road = false, drv.trade = trades.as, drv.st = trades.st, pilot.way.clear(), drv.what = 0, drv.next = 0, tell(t, fmt("trade %d step %d: %s", trades.as, trades.st, gDash.task.c_str()));
  const auto act = [&](int key) {
    if (t < drv.press) return;
    drv.press = t + 1.5f, want[key] = true;
  };
  const auto stand = [&] { want[K_OLLIE] = true; };
  if (!c) {  // on foot he only does the cable
    Vehicle *b = Trades::of(trades.bed);
    if (trades.as != Trades::TOW || !b) return;
    if (trades.stage == Trades::BED_HOOK) return towHook(), act(K_ACT);
    if (trades.stage >= Trades::BED_FULL && t > drv.press) {
      if (drv.door) want[K_ENTER] = true, drv.press = t + 7;  // getting in takes its time
      else player.toFoot(onLand(b->at({b->s().door.x, .3f, b->s().door.z - .5f})), b->yaw() + PI / 2), drv.press = t + .8f;
      drv.door = !drv.door;
    }
    return;
  }
  Vehicle *b = cars.mate(*c);
  if (b && b->kind != VK_TRAILER) b = nullptr;
  pilot.kind = c->kind, pilot.rig = b != nullptr;
  if (trades.wait > 0) return stand();
  if (b && b->run[0] > .02f && trades.wait <= 0) return stand(), act(K_ACT);
  if (pilot.at < pilot.way.size()) {
    if (pilot.follow(*c, b, want, i, drv.what == 4 && drv.line > 0 ? drv.line : 3.5f)) {
      if (pilot.waited > 25) {  // by what?
        const vec3 h = c->s().half;
        for (int k = 0; k < 24; k++) {
          const vec3 l = k < 12 ? vec3{k & 1 ? h.x : -h.x, .4f + .5f * (k / 4), k & 2 ? h.z : -h.z} : vec3{h.x * (k % 6 - 2.5f) / 2.5f, .4f + .6f * (k / 18), k & 1 ? h.z : -h.z};
          const vec3 d = k < 12 ? c->fwd() * (k & 1 ? 1.f : -1.f) : c->right() * (k & 1 ? 1.f : -1.f);
          if (const float g = W.ray(c->at(l) - d * .5f, d, 1.6f); g < 1.5f) fprintf(stderr, "stuck: %s %.1f %.1f %.1f: wall at %.2f\n", k < 12 ? "end" : "side", l.x, l.y, l.z, g - .5f);
        }
        for (auto &o : cars.v)
          if (o.on && o.id != c->id && len(o.p - c->p) < 14) fprintf(stderr, "stuck: a %s at %.1f %.1f, mode %d, v %.1f\n", o.name(), c->local(o.p).x, c->local(o.p).z, (int)o.mode, len(o.v));
        for (float z = -5; z <= 5; z += .5f) {  // the ground, in cm over that of the map
          std::string row;
          for (float x = -8; x <= 8; x += .5f) {
            const vec3 p = c->p + vec3{x, 0, z};
            row += fmt("%4.0f", 100 * (W.ground(p.x, p.z, c->p.y + .7f).y - gTown.lift(p.x, p.z)));
          }
          fprintf(stderr, "ground %.1f:%s\n", c->p.z + z, row.c_str());
        }
        fprintf(stderr, "stuck: at %.1f %.1f yaw %.0f, by the plan %.1f %.1f\n", c->p.x, c->p.z, c->yaw() * 57.3f, pilot.way[pilot.at].x, pilot.way[pilot.at].z);
      }
      if (pilot.lost || pilot.waited > 25) tell(t, pilot.lost ? "off the way, looks again" : "blocked, looks again"), pilot.way.clear(), pilot.waited = 0, drv.next = t + 1;
      return;
    }
    if (drv.what == 1) drv.road = true, tell(t, "on the street");
    if (drv.line > 0) drv.line = 0, drv.leg++;
    drv.what = 0;
  }
  const bool still_ = fabsf(c->speed()) < .2f;
  std::vector<const Vehicle *> mine{c};
  if (b) mine.push_back(b);
  if (const Vehicle *q = Trades::of(trades.cargo); q && trades.stage >= Trades::BED_WINCH) mine.push_back(q);
  const auto plan = [&](int what, vec2 mid, const char *name, auto &&go) {  // stop, look round, drive it
    if (!still_) return stand(), want[K_DOWN] = c->speed() > .5f, true;
    if (t < drv.next) return stand(), true;
    drv.next = t + 4;
    pilot.look(mid, mine);
    const bool ok = go();
    int turns = 0;
    for (size_t k = 1; k < pilot.way.size(); k++) turns += pilot.way[k].dir != pilot.way[k - 1].dir;
    tell(t, fmt("%s: %s, %.0f m, %d turns", name, ok ? "a way" : pilot.why == 1 ? "no way at all" : "no way with this truck", pilot.way.size() * 1.6f, turns));
    if (ok) drv.what = what;
    return ok;
  };
  const Pilot::P me = Pilot::from(*c, b);
  const vec2 at{c->p.x, c->p.z};
  const auto street = [&] {  // until he is on it nobody drives by the map
    if (drv.road) return void(piloting = false);
    plan(1, at, "out to the street", [&] { return pilot.toRoad(me, 1.75f) || pilot.toRoad(me, 1.4f); });
  };
  if (trades.as == Trades::HAUL) {
    const Trades::Dock &d = Trades::docks()[b ? trades.load.to : trades.load.from];
    if (!b) {
      Vehicle *q = Trades::of(trades.rig);
      const vec3 pin = q ? q->at(KINGPIN) : vec3{0, 0, 0};
      if (!q || len(flat(pin - c->p)) > 80) return street();
      const vec3 l = c->local(pin) - HITCH;
      if (l.x < 1 && l.x > -14 && fabsf(l.z) < .5f + fabsf(l.x) * .03f && fabsf(wrapPi(q->yaw() - c->yaw())) < .12f) return backUp(1.4f, want, i);
      plan(2, {pin.x, pin.z}, "before the trailer", [&] { return pilot.toTrailer(me, pin, q->yaw()); });
      return;
    }
    const Trades::Lie l = trades.lie(*b, d);
    if (l.gap > -1 && l.gap < 15 && fabsf(l.off) < 1.0f && fabsf(l.bend) < .16f && fabsf(wrapPi(c->yaw() - b->yaw())) < .4f) {
      if (trades.home(*b, nullptr) && still_) return stand(), act(K_ACT);
      return backUp(1.2f, want, i);
    }
    const vec2 v = Trades::outOf(d), mid = d.p + v * 24.f;
    if (len(at - mid) > 85) return street();
    if (!plan(3, mid, "onto the dock", [&] { return pilot.toDock(me, d); }) && len(at - mid) > 45) street();
    return;
  }
  if (trades.as == Trades::TOW) {
    if (!gigs.row.empty()) return stand(), act(K_ACT);
    if (trades.paper.waits) return stand();
    if (trades.paper.on && trades.stage == Trades::BED_UP) {
      const vec2 o = Trades::docks()[trades.call.dock].p;
      if (trades.st == Trades::LEAVE) return driveTo = Trades::ground(o), driveToOn = true, street();
      if (!trades.st && len(flat(trades.call.at - c->p)) > 60) return driveTo = trades.call.at, driveToOn = true, street();
    }
    if (trades.stage == Trades::BED_HOOK) return stand(), act(K_ENTER);
    if (trades.stage != Trades::BED_UP && trades.stage != Trades::BED_FULL) return stand();
    Vehicle *q = Trades::of(trades.called);
    if (!trades.st) {
      if (!q || len(q->p - c->p) > 60) return street();
      if (Trades::reachable(*c, *q)) return still_ ? act(K_ACT) : stand();
      const VehSpec &s = c->s();
      const float m = q->s().half.x - TowDeck::foot() + s.axR;
      if (!plan(4, {q->p.x, q->p.z}, "before the car", [&] { return pilot.toLine(me, q->p, q->yaw(), m + .8f, m + 5.5f, .6f, .1f); })) want[K_OLLIE] = true;
      return;
    }
    const float d = len(flat(trades.drop_ - c->p));
    if (d < 9.5f) return still_ ? act(K_ACT) : stand();
    if (d > 60) return street();
    const vec2 o{trades.drop_.x, trades.drop_.z};
    if (!plan(4, o, "to where it is let down", [&] { return pilot.plan(me, [&](const Pilot::P &p) { return len(vec2{p.x, p.z} - o) < 6; }, [&](vec2 p) { return len(p - o) < 6; }, 1.4f); })) want[K_OLLIE] = true;
    return;
  }
  if (trades.as == Trades::PLOW) {
    std::vector<vec3> P_;
    size_t leg = drv.leg;
    for (int id : trades.street.road) {
      const TownRoad &q = gTown.road[id];
      const int n = std::max(1, (int)ceilf((q.hw - .3f) / 2.4f));
      if (leg >= (size_t)n * 2) {
        leg -= n * 2;
        continue;
      }
      const float o = std::min(q.hw - 1.5f, 1.2f + 2.4f * (leg / 2));
      std::vector<vec3> p = q.p;
      if (leg & 1) std::reverse(p.begin(), p.end());
      for (size_t k = 1; k < p.size(); k++) {
        const vec3 e = flat(p[k] - p[k - 1]);
        const float l = len(e);
        for (float s = k == 1 ? 3.f : 0.f; s < l - (k + 1 == p.size() ? 7.f : 0.f); s += 1.6f) P_.push_back(p[k - 1] + e * (s / std::max(.01f, l)) + vec3{-e.z, 0, e.x} * (o / std::max(.01f, l)));
      }
      break;
    }
    if (P_.size() < 3) return drv.leg = P_.empty() ? 0 : drv.leg + 1, void();
    const float a = atan2f(P_[1].z - P_[0].z, P_[1].x - P_[0].x);
    const vec2 e = vec2{me.x - P_[0].x, me.z - P_[0].z}, v{cosf(a), sinf(a)};
    const bool begun = fabsf(wrapPi(me.a - a)) < .35f && fabsf(dot(e, vec2{-v.y, v.x})) < 2.2f && dot(e, v) < 12 && dot(e, v) > -3.2f;
    if (!begun && len(flat(P_[0] - c->p)) > 16) {  // the lanes lead round the block to it, the right way about
      drv.road |= gTown.at(me.x, me.z) == TC_ROAD;
      driveTo = P_[0], driveToOn = true;
      if (c->run[0] < .5f && len(flat(P_[0] - c->p)) > 400) return stand(), act(K_ACT);
      return street();
    }
    if (c->run[0] > .5f) return stand(), act(K_ACT);
    if (begun) {
      pilot.way.clear(), pilot.at = 0;
      for (size_t k = 0; k < P_.size(); k++) {
        const vec3 g = P_[std::min(P_.size() - 1, k + 1)] - P_[k ? k - 1 : 0];
        const float y = atan2f(g.z, g.x);
        pilot.way.push_back({P_[k].x, P_[k].z, y, y, 1, 0});
      }
      for (size_t k = 0; k < pilot.way.size(); k++)
        if (len(vec2{pilot.way[k].x - me.x, pilot.way[k].z - me.z}) < len(vec2{pilot.way[pilot.at].x - me.x, pilot.way[pilot.at].z - me.z})) pilot.at = k;
      drv.what = 4, drv.line = top;
      return tell(t, fmt("strip %zu, %.0f m, share %.2f", drv.leg, P_.size() * 1.6f, trades.share));
    }
    if (!plan(4, {P_[0].x, P_[0].z}, "to the next strip", [&] { return pilot.toLine(me, P_[0], a, -2.5f, 11, 1.7f, .3f); })) want[K_OLLIE] = true, drv.leg += still_ && drv.next > t + 3.9f;
    return;
  }
  if (trades.as == Trades::BINS) {
    for (auto &h : trades.hand)
      if (h.off || h.set) return stand();
    if (trades.packT > 0) return stand();
    const int kind = Trades::binsOf(*c);
    const Rounds::Set *o = nullptr;
    float bd = 1e9f;
    for (auto &q : rounds.set)
      if (q.shown && Rounds::open(q, kind))
        if (const float d = len(flat(q.p - c->p)) + (dot(q.p - c->p, c->fwd()) < -7 ? 45.f : 0); d < bd) bd = d, o = &q;
    driveTo = Trades::ground(trades.area), driveToOn = true;
    if (o) {
      if (Trades::reach_(c->at({-4.3f, 0, 0}), o->p) && t < drv.next) return stand();
      driveTo = gMap.at(o->lane, o->s + 8.5f);
      if (Trades::reach_(c->at({-4.3f, 0, 0}), o->p) && dot(o->p - c->at({-4.3f, 0, 0}), c->fwd()) < 2.f) return drv.next = t + 6, stand();
      tell(t, fmt("bins: houses %d of %d", trades.houses, trades.aim));
    }
    return street();
  }
}
