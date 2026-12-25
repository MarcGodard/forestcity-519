  // ==== the truck of the city: snow in winter, dust in the other seasons ====
  struct Street {
    std::string name;
    std::vector<int> road;
    float len = 0, near_ = 0;
    long pay = 0;
    vec3 at;
    std::vector<std::pair<int, int>> cell;  // squares of a metre that are to be clear
  };
  std::vector<Street> streets;
  Street street;
  vec3 last;
  bool lastOn = false;
  float share = 0, lookT = 0, leverT = 0;
  static constexpr float ENOUGH = .88f;
  static Vehicle *plough() { return hero.riding() && hero.veh >= 0 && ploughs(cars.v[hero.veh].kind, cars.v[hero.veh].col) && !cars.v[hero.veh].wrecked ? &cars.v[hero.veh] : nullptr; }

  void findStreets() {
    streets.clear();
    const auto &R_ = gTown.road;
    const vec2 me{hero.p.x, hero.p.z};
    const auto good = [&](int i) {
      const TownRoad &q = R_[i];
      return q.rank > 4 && q.rank < 8 && !q.tunnel() && !q.bridge() && !q.dips && !q.low && q.hw > 2.9f && q.hw < 7 && q.fwd + q.back <= 2 && *gTown.text(q.name);
    };
    const auto length_ = [&](int i) {
      float l = 0;
      for (size_t k = 1; k < R_[i].p.size(); k++) l += len(flat(R_[i].p[k] - R_[i].p[k - 1]));
      return l;
    };
    std::vector<int> all;
    const float far_ = 1300 + 500.f * rank(PLOW);
    for (int i = 0; i < (int)R_.size(); i++)
      if (good(i))
        if (const vec3 m = R_[i].p[R_[i].p.size() / 2]; len(vec2{m.x, m.z} - me) < far_) all.push_back(i);
    const float want = 260 + 130.f * rank(PLOW);
    for (int n = 0; n < 200 && streets.size() < 3 && !all.empty(); n++) {
      const int i = all[r.i((int)all.size())];
      Street s;
      s.name = gTown.text(R_[i].name);
      bool same = false;
      for (auto &q : streets) same |= q.name == s.name;
      if (same) continue;
      s.road = {i}, s.len = length_(i);
      for (size_t k = 0; k < s.road.size() && s.len < want; k++)  // on along the same street
        for (int j : all)
          if (const TownRoad &a = R_[s.road[k]], &b = R_[j]; s.len < want && b.name == a.name && std::find(s.road.begin(), s.road.end(), j) == s.road.end() && (a.n0 == b.n0 || a.n0 == b.n1 || a.n1 == b.n0 || a.n1 == b.n1)) s.road.push_back(j), s.len += length_(j);
      if (s.len < want * .6f || s.len > want * 2.2f) continue;
      const vec3 m = R_[i].p[R_[i].p.size() / 2];
      s.at = ground({m.x, m.z}), s.near_ = len(flat(s.at - hero.p));
      const float mins = (s.len * 2.f * R_[i].hw / (2.1f * 5) + s.near_ * 1.35f / 10 + 50) / 60;
      const bool night = gEnv.hour > 21 || gEnv.hour < 6;
      s.pay = lroundf(mins * 46 * (1 + .08f * rank(PLOW)) * (Snow::lies() && gEnv.rain > .1f ? 1.25f : 1) * (night ? 1.15f : 1) / 5) * 5;
      streets.push_back(s);
    }
  }
  void cells(Street &s) const {
    std::set<std::pair<int, int>> o;
    std::vector<vec4> kept;  // where cars stand at the kerb nobody ploughs
    for (auto &k : traffic.spot)
      if (!k.home && k.kind >= 0 && len(flat(k.p - s.at)) < s.len + 60) kept.push_back({k.p.x, k.p.z, cosf(k.yaw), sinf(k.yaw)});
    for (int i : s.road) {
      const TownRoad &q = gTown.road[i];
      for (size_t k = 1; k < q.p.size(); k++) {
        const float w = q.hw;
        for (int z = (int)floorf(std::min(q.p[k].z, q.p[k - 1].z) - w); z <= std::max(q.p[k].z, q.p[k - 1].z) + w; z++)
          for (int x = (int)floorf(std::min(q.p[k].x, q.p[k - 1].x) - w); x <= std::max(q.p[k].x, q.p[k - 1].x) + w; x++) {
            const vec2 p{x + .5f, z + .5f};
            if (Kit::offRoad(q, p) > w - 1.1f || gTown.at(p.x, p.y) != TC_ROAD) continue;
            bool car = false;
            for (auto &e : kept)
              if (const vec2 d = p - vec2{e.x, e.y}; fabsf(d.x) < 7 && fabsf(d.y) < 7) car |= fabsf(d.x * e.z + d.y * e.w) < 5.5f && fabsf(-d.x * e.w + d.y * e.z) < 1.9f;
            if (!car) o.insert({x, z});
          }
      }
    }
    s.cell.assign(o.begin(), o.end());
  }
  // The work itself, on a job or not.
  void sweep(float dt) {
    Vehicle *c = plough();
    const bool snow = Snow::lies();
    if (!c || !gTown.on) return void(lastOn = false);
    c->run[1] = damp(c->run[1], c->run[0] > .5f ? 1.f : 0.f, 3, dt);
    const float v = c->speed();
    if (c->run[0] > .5f || v < .6f || c->up().y < .8f) return void(lastOn = false);
    if (swept.white != snow) swept.clear(), swept.white = snow;
    const vec3 p = c->at({snow ? 4.1f : 3.4f, 0, 0});
    const Ground g = W.ground(p.x, p.z, p.y + .5f);
    if (g.surf != SF_ASPHALT) return void(lastOn = false);
    const float L = lastOn ? len(flat(p - last)) : 0;
    int fresh = 0;
    if (!lastOn || L > 4) last = p, lastOn = true;
    else if (L > .5f) fresh = swept.strip(last, p, snow ? 1.45f : 2.4f, snow), last = p;
    if (snow) {
      c->v -= flat(c->fwd()) * (std::min(v, (.25f + .035f * v) * dt));  // what it pushes along
      if (fx.r.chance(.05f * v)) fx.tyre(c->at({4.1f, .15f, 1.45f}), c->v * .45f + c->right() * (.8f + .18f * v), .5f + .05f * v, SF_SNOW);
      if (fresh > 2 && fmodf(gTime, .5f) < dt) noiseAt(SX_SCRAPE_CAR, p, .22f, .55f);
    } else
      for (float z : {-1.6f, -.5f, .5f, 1.6f})
        if (fx.r.chance(.5f)) fx.spray(c->at({3.5f, .42f, z}), norm(c->fwd() * .8f + c->right() * (z * .35f) + vec3{0, -.12f, 0}), 3, 4.5f + v, {.72f, .78f, .82f}, .35f, .028f, Fx::DROP, 9, .40f);
  }
  const char *lever(const Vehicle &c) const { return Snow::lies() ? c.run[0] > .5f ? "blade down" : "blade up" : c.run[0] > .5f ? "water on" : "water off"; }
  void pull(Vehicle &c) {
    c.run[0] = c.run[0] > .5f ? 0 : 1;
    snd.play(SX_AIRBRAKE, .35f, 0, 1.3f);
    if (c.run[0] < .5f) noiseAt(SX_CLANK, c.at({4, .3f, 0}), Snow::lies() ? .5f : .2f, .6f);
  }
  void plougher(float dt) {  // in the cab, E
    Vehicle *c = plough();
    if (!c || gigs.phone() || gDash.owned()) return;
    const bool stands = len(c->v) < .5f, ask_ = as < 0 && missions.cur < 0 && stands && missions.restT <= 0;
    leverT += dt;
    if (ask_) gDash.hint("E: which street, and the lever", .2f);
    else if (leverT < 10 || stands) gDash.hint(std::string("E: ") + lever(*c), .2f);
    if (!gKeys.act) return;
    gKeys.act = false;
    if (!ask_) return pull(*c);
    gigs.row.clear();
    if (!gEnv.live) {
      findStreets();
      for (size_t i = 0; i < streets.size(); i++) gigs.row.push_back({Gigs::TRADE + 10 + (int)i, fmt("$%ld  %s, %s", streets[i].pay, nice(streets[i].name).c_str(), far_(streets[i].near_).c_str()), nullptr});
    }
    std::string s = lever(*c);
    s[0] = (char)toupper(s[0]);
    gigs.row.push_back({Gigs::TRADE + 19, s, nullptr}), gigs.row.push_back({Gigs::AWAY, "Never mind", nullptr});
    gigs.title = Snow::lies() ? "STREETS TO PLOUGH" : "STREETS TO WASH", gigs.at = 0, gigs.pageT = -6;
    snd.play(SX_CLICK, .5f, 0, 1.4f);
  }
  static std::string nice(const std::string &s) {  // DUNDAS STREET: Dundas Street
    std::string o = s;
    for (size_t i = 1; i < o.size(); i++)
      if (isalpha((unsigned char)o[i - 1]) || o[i - 1] == '\'') o[i] = (char)tolower(o[i]);
    return o;
  }
  void takeStreet(int k) {
    Vehicle *c = plough();
    if (!c || missions.cur >= 0) return;
    if (k == 9) return pull(*c);
    if (k < 0 || k >= (int)streets.size()) return;
    street = streets[k];
    cells(street);
    if (street.cell.size() < 200) return gDash.hint("The office calls: that one is done already. Ask again", 4);
    missions.sideBegin(Missions::TRADE);
    drop();
    as = PLOW, share = 0, shape = 1, knockT = sayT = lookT = 0, leverT = 0;
    gigs.feelStart();
    if (swept.white != Snow::lies()) swept.clear(), swept.white = Snow::lies();
    gDash.talk("CITY WORKS", Snow::lies() ? r.chance(.5f) ? "Start in the middle and push it to the side, one lane after the other. What the blade leaves on the right you take with the next pass." : "Slow is fast. Over forty it all lands in front gardens, and then they phone me."
                                          : "Both sides, please. They have been waiting since the last rain, and nobody remembers when that was.");
  }
  void ploughing(float dt) {
    Vehicle *c = plough();
    sayT = std::max(0.f, sayT - dt);
    if (giveUp("STREET LEFT", "Somebody else gets to it by and by", .4f, dt)) return;
    if (Snow::lies() != swept.white) return failed("NO NEED ANY MORE", "The weather has changed its mind", care[PLOW]);
    if (!truckLost(c, dt, [](const Vehicle &q) { return ploughs(q.kind, q.col); })) return;
    float bad;
    const int f = gigs.feel(dt, bad, 9);
    knockT = std::max(0.f, knockT - dt);
    if (f & 1 && knockT <= 0) {
      shape = std::max(0.f, shape - .06f - bad * .3f), knockT = 1.5f;
      if (sayT <= 0) gDash.hint("The city pays for that. From your money", 3), sayT = 8;
    }
    if (c->run[0] < .5f && c->speed() > 12.5f) {
      shape = std::max(0.f, shape - .02f * dt);
      if (sayT <= 0) gDash.hint(Snow::lies() ? "Too fast: it lands in front gardens" : "Too fast: the street stays dry", 2.5f), sayT = 8;
    }
    if ((lookT -= dt) <= 0) {
      lookT = .4f;
      int n = 0;
      float bd = 1e9f;
      const vec3 q = c->at({9, 0, 0});
      for (auto &e : street.cell) {
        if (swept.at(e.first, e.second) & Swept::BARE) {
          n++;
          continue;
        }
        const float dx = e.first + .5f - q.x, dz = e.second + .5f - q.z, d = dx * dx + dz * dz;
        if (d < bd) bd = d, spot_ = {e.first + .5f, e.second + .5f};
      }
      share = (float)n / street.cell.size();
    }
    const vec3 to = ground(spot_);
    const bool there = len(flat(to - hero.p)) < 60;
    missions.goal(there ? to : street.at, std::string(Snow::lies() ? "Plough " : "Wash ") + nice(street.name), 1.2f, there);
    gDash.meter = sat(share / ENOUGH), gDash.meterName = Snow::lies() ? "CLEARED" : "WASHED";
    if (there && c->run[0] > .5f) gDash.hint(std::string("E: ") + lever(*c), .2f);
    if (share < ENOUGH) return;
    const int n = rank(PLOW);
    const long sum = std::max(20L, lroundf(street.pay * (.4f + .6f * shape) / 5) * 5);
    finish(PLOW, sum, shape > .95f ? "a clean job" : shape > .6f ? "less what you ran into" : "less a good deal of the street");
    if (shape > .95f) karma.add(2, "A street people can walk across");
    gDash.talk("CITY WORKS", std::string(shape > .95f ? r.chance(.5f) ? "A lady there says you may plough hers every morning." : "That is a street again. Next one?" : "It is done. We will not talk about the rest.") + promoted(PLOW, n));
  }
  vec2 spot_{0, 0};
