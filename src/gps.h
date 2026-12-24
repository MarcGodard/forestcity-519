// ============================================================================
//  20b. TURN BY TURN
//     What a small screen on the dash says about the way the map has already
//     found (Chart::routing): the next turn, how far, into which street. The
//     turns are read off the lanes of the route on the thread that looks for
//     it, so a picture only measures how far along he is.
// ============================================================================

struct Gps {
  enum Way { STRAIGHT, KEEP_L, KEEP_R, LEFT, RIGHT, ROUND, BACK };
  struct Turn {
    float at, till;  // metres from the start of the route: where it begins, and where the street after it does
    int way;
    float ang;  // to the right of straight on, for the arrow
    std::string onto;
  };
  struct Route {
    std::vector<vec3> way;
    std::vector<float> d;  // metres to each point of it
    std::vector<Turn> turn;
  };
  static bool on;

  static std::string call(const std::string &s) {  // DUNDAS STREET as it stands on the sign, but not shouted
    std::string o = s;
    bool first = true;
    for (char &c : o) {
      if (!first && c >= 'A' && c <= 'Z') c += 32;
      first = c == ' ' || c == '-' || c == '.' || (first && !isalnum((unsigned char)c));
    }
    return o;
  }
  static Route plan(vec3 from, vec3 to, vec3 head) {
    Route o;
    std::vector<RoadMap::Leg> leg;
    o.way = gMap.route(from, to, head, &leg);
    o.d.assign(o.way.size(), 0);
    for (size_t i = 1; i < o.way.size(); i++) o.d[i] = o.d[i - 1] + len(flat(o.way[i] - o.way[i - 1]));
    std::vector<RoadMap::Leg> road;  // without the paths over junctions, which only tell where one begins
    std::vector<size_t> gate;
    size_t open = 0;
    bool link = false;
    for (auto &l : leg) {
      if (gMap.lane[l.lane].link) {
        if (!link) open = l.at;
        link = true;
        continue;
      }
      road.push_back(l), gate.push_back(link ? open : 0), link = false;
    }
    const auto name = [](int lane) { return std::string(gMap.road[gMap.lane[lane].road].name); };
    const auto ring = [](int lane) { return gTown.on && gTown.road[gMap.lane[lane].road].ring(); };
    const auto end = [](int lane) {
      const Lane &l = gMap.lane[lane];
      return norm(flat(l.p.back() - gMap.at(lane, std::max(0.f, l.len - 14))) + vec3{1e-4f, 0, 0});
    };
    const auto start = [](int lane) {
      const Lane &l = gMap.lane[lane];
      return norm(flat(gMap.at(lane, std::min(l.len, 24.f)) - l.p[0]) + vec3{1e-4f, 0, 0});
    };
    const auto bend = [](vec3 a, vec3 b) { return atan2f(a.x * b.z - a.z * b.x, dot(a, b)); };
    for (size_t i = 1; i < road.size(); i++) {
      if (!gate[i]) continue;  // only another lane of the same road
      const int a = road[i - 1].lane;
      size_t k = i;
      while (k + 1 < road.size() && ring(road[k].lane)) k++;
      const int b = road[k].lane;
      const float g = bend(end(a), start(b)), at = o.d[std::min(gate[i], o.d.size() - 1)], till = o.d[std::min(road[k].at, o.d.size() - 1)];
      if (ring(a) || k > i) {  // in one go from before the circle to the way out of it, also when the route begins inside
        if (!ring(b)) o.turn.push_back({ring(a) ? 0 : at, till, ROUND, g, name(b)});
        i = k;
        continue;
      }
      float least = 9, beside = 0;  // how straight on he could go instead, and to which side that is
      int ways = 0;
      std::vector<int> seen;
      for (int q : gMap.node[gMap.lane[a].n1].out) {
        const int r = gMap.lane[q].road;
        if (r == gMap.lane[a].road || std::find(seen.begin(), seen.end(), r) != seen.end()) continue;
        seen.push_back(r), ways++;
        if (r != gMap.lane[b].road) {
          const float e = bend(end(a), start(q));
          if (fabsf(e) < least) least = fabsf(e), beside = e;
        }
      }
      const std::string n = name(b);
      const bool same = n == name(a), other = least < fabsf(g) + .25f;
      if (fabsf(g) > 2.7f) o.turn.push_back({at, till, BACK, g, n});
      else if (ways < 2) continue;  // a corner without a choice is no turn
      else if (fabsf(g) > .6f && !(same && !other)) o.turn.push_back({at, till, g < 0 ? LEFT : RIGHT, g, n});
      else if (!same && least < .6f && fabsf(g - beside) > .05f && (fabsf(g) > .12f || fabsf(g) > least)) o.turn.push_back({at, till, g < beside ? KEEP_L : KEEP_R, g, n});  // a slip road leaves gently
    }
    return o;
  }
  static std::string far_(float m) {  // rounded as a dash does it
    if (m >= 9500) return fmt("%.0f km", m / 1000);
    if (m >= 950) return fmt("%.1f km", m / 1000);
    const int by = m > 190 ? 50 : m > 100 ? 20 : 10;
    return fmt("%d m", std::max(1, (int)roundf(m / by)) * by);
  }
  static float along(const Route &r, size_t i, vec3 p) {
    if (i + 1 >= r.way.size()) return r.d.empty() ? 0 : r.d.back();
    const vec3 e = flat(r.way[i + 1] - r.way[i]), d = flat(p - r.way[i]);
    return r.d[i] + sat(dot(d, e) / std::max(1e-3f, dot(e, e))) * (r.d[i + 1] - r.d[i]);
  }
  static void arrow(float x, float y, float s, const Turn *t, vec4 c) {  // a stem from below, a bend, a head
    const float g = !t ? 0 : t->way == KEEP_L ? -.55f : t->way == KEEP_R ? .55f : t->way == LEFT ? std::min(t->ang, -1.f) : t->way == RIGHT ? std::max(t->ang, 1.f) : t->ang, w = s * .17f;
    const auto head = [&](vec2 e, vec2 f) {
      const vec2 r{-f.y, f.x};
      ink.poly({e + f * (s * .32f), e + r * (s * .27f), e - r * (s * .27f)}, c);
    };
    if (t && t->way == BACK) {
      ink.line({x + s * .2f, y + s * .45f}, {x + s * .2f, y - s * .2f}, w, c), ink.line({x + s * .2f, y - s * .2f}, {x - s * .2f, y - s * .2f}, w, c), ink.line({x - s * .2f, y - s * .2f}, {x - s * .2f, y + s * .1f}, w, c);
      return head({x - s * .2f, y + s * .1f}, {0, 1});
    }
    const vec2 m{x, y + (t && t->way == ROUND ? -s * .02f : 0)}, f{sinf(g), -cosf(g)};
    ink.line({x, y + s * .5f}, m, w, c);
    if (t && t->way == ROUND) ink.ring(m.x, m.y, s * .2f, w * .8f, c);
    ink.disc(m.x, m.y, w * .5f, c);
    const vec2 e = m + f * (s * .26f);
    ink.line(m, e, w, c);
    head(e, f);
  }
  float a = 0, said = 0;
  std::string was;
  // Just above the round map; whatever stood there moves up (Hud::gps).
  void draw(const Route &r, size_t at, vec3 me, bool shown) {
    const bool drives = hero.riding() && hero.veh >= 0 && !flies(cars.v[hero.veh].kind), chase = missions.cur == Missions::VIGIL || missions.cur == Missions::STREET;
    const float p = r.way.size() > 1 ? along(r, at, me) : 0, left = r.way.size() > 1 ? r.d.back() - p : 0;
    const bool go = on && shown && drives && !chase && (gDash.goalOn || gDash.pinOn) && left > 25;
    a = damp(a, go ? 1.f : 0.f, 10, 1 / 60.f);
    hud.gps = 58 * a;
    if (a < .03f || !go) return;
    const Turn *t = nullptr, *then = nullptr;
    for (auto &q : r.turn)
      if (q.way == ROUND ? q.till > p : q.at + (q.till - q.at) * .6f > p) {
        if (!t) t = &q;
        else if (q.at - t->at < 90) then = &q;
        if (t != &q) break;
      }
    const float m = t ? std::max(0.f, (t->way == ROUND && p > t->at ? t->till : t->at) - p) : left;
    const std::string big = t && m < 22 ? "Now" : far_(m), street = t && !t->onto.empty() ? call(t->onto) : t ? t->way == ROUND ? "Through the roundabout" : "Next street" : "Straight on to the goal";
    Ink::Dim dim(ink, a);
    const float h = 50, x = 28, y = ink.H - 28 - 168 - 10 - h, tx = x + 50, w = clampf(std::max(ink.width(FN_BODY, 16, street), ink.width(FN_DIN, 23, big) + (then ? 44 : 0)) + 66, 168, 268);
    ink.plate(x, y, w, h, .84f, 8);
    const vec4 c = Ink::C(gDash.goalOn ? 0xffc531 : 0xff8fc4);
    arrow(x + 25, y + h * .5f, 32, t, c);
    ink.text(FN_DIN, 23, tx, y + 16.5f, Ink::C(0xffffff), big);
    if (then) arrow(x + w - 20, y + 17, 18, then, Ink::C(Ink::PAPER, .8f));
    ink.fit(FN_BODY, 16, tx, y + 36, Ink::C(Ink::PAPER), street, w - 60);
    hud.take(x, y, w, h);
  }
};
bool Gps::on = true;
static Gps gps;
