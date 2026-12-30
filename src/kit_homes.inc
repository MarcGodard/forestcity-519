  // ---- houses for sale: things of type "home" in a city's file (tools/city_homes.py). Everything inside follows from the size of the house, so it is the same every time. ----
  // Coordinates of a home: x in through the front door, z to the right as one enters, y above the pavement. An outer wall is HW thick, a floor lies HF and HF + HU up.
  static constexpr float HW = .3f, HF = .4f, HS = 3, HU = HS + .1f - .4f, HG = 5.9f;  // HS: height of a storey, HU: from floor to floor, HG: the garage, along the front and as deep
  enum HomeRoom { HR_LIVING, HR_KITCHEN, HR_DINING, HR_BED, HR_BATH, HR_POWDER, HR_STUDY };
  struct Home {
    vec2 door, in, side;
    float N, L, R, up, foot;  // how far in, to the left, to the right; ground floor's height above the sea; dollars a square foot
    int floors, seed;
    bool garage;
    std::string street, area;
    struct Room {
      int kind, fl;
      float x0, x1, z0, z1, d, w;  // d: middle of the way in along x, w: its width
      bool right() const { return z0 > 0; }
    };
    std::vector<Room> room;
    float h0 = -.7f, h1 = .7f;               // the hall, from front to back
    float s0 = 1.6f, s1 = 1.6f + 14 * .26f;  // stairs, along its left side
    static constexpr float SW = .95f;
    int beds = 0, baths = 0;
    long price = 0;
    int sqft = 0;
    vec3 at(float x, float y, float z) const {
      const vec2 q = door + in * x + side * z;
      return {q.x, up + CURB + y, q.y};
    }
    float yaw() const { return atan2f(in.y, in.x); }
    static float fy(int fl) { return HF + fl * HU; }
    void strip(int fl, bool right, float a, float b, std::vector<std::pair<int, float>> k) {  // rooms one behind the other, each with the depth it asks for; the last ones go if they do not fit
      float sum = 0;
      while (!k.empty()) {
        sum = 0;
        for (auto &q : k) sum += q.second;
        if (sum <= b - a + .01f) break;
        k.pop_back();
      }
      float x = a;
      for (size_t i = 0; i < k.size(); i++) {
        const float l = k[i].second * (b - a) / sum;
        Room q{k[i].first, fl, x, x + l, right ? h1 : -L, right ? R : h0, x + l * .5f, .95f};
        x += l;
        if (q.kind == HR_LIVING) q.w = 1.9f, q.d = q.x1 - 1.35f;
        if (q.kind == HR_KITCHEN) q.w = 1.3f, q.d = q.x0 + 1;
        if (q.kind == HR_BED) q.d = q.x0 + .8f;
        if (!right && floors > 1) {  // beside the stairs there is no way in
          const float lo = fl ? s0 - .75f : s0 - .7f, hi = s1 + .75f;
          if (q.d > lo && q.d < hi) q.d = q.x0 + .5f < lo && q.x1 < hi + .5f ? std::min(lo, .95f) : hi;
        }
        q.d = std::max(q.x0 + q.w * .5f + .1f, std::min(q.x1 - q.w * .5f - .1f, q.d));
        room.push_back(q);
      }
    }
    void plan() {
      const float gz = -(garage ? L + HW - HG : 0);
      h0 = floors > 1 ? -1.75f : -.7f;
      if (garage) h0 = std::min(h0, gz);
      const float a = HW;
      if (floors == 1) {
        if (garage) {
          strip(0, true, a, N, {{HR_LIVING, 4}, {HR_KITCHEN, 3.1f}, {HR_BED, 2.9f}});
          strip(0, false, HG, N, {{HR_BED, 2.6f}, {HR_BATH, 1.8f}});
        } else {
          strip(0, true, a, N, {{HR_LIVING, 4.2f}, {HR_KITCHEN, 3.2f}});
          strip(0, false, a, N, {{HR_BED, 2.8f}, {HR_BATH, 2}, {HR_BED, 2.8f}});
        }
      } else {
        strip(0, true, a, N, {{HR_LIVING, 4.2f}, {HR_KITCHEN, 3.2f}});
        if (garage)
          strip(0, false, HG, N, {{HR_POWDER, 1.7f}, {HR_STUDY, 2.4f}});
        else {
          strip(0, false, a, 4.6f, {{HR_DINING, 3}});
          strip(0, false, 4.6f, N, {{HR_POWDER, 2.2f}, {HR_STUDY, 2.3f}});
        }
        strip(1, true, a, N, {{HR_BED, 3}, {HR_BED, 3}});
        strip(1, false, a, 4.4f, {{HR_BED, 3}});
        strip(1, false, 4.4f, N, {{HR_BATH, 2.4f}, {HR_BED, 2.6f}});
      }
      for (auto &q : room) beds += q.kind == HR_BED, baths += q.kind == HR_BATH || q.kind == HR_POWDER;
      const float m2 = (N * (L + R)) * floors - (garage ? HG * (L + gz) : 0);
      sqft = (int)roundf(m2 * 10.764f / 10) * 10;
      price = (long)roundf(sqft * foot / 1000) * 1000 - 100;
    }
    // Where one lies or sits in a room, as homeRoom() furnishes it: head: 1 on the pillow, way: from the feet to it, or the way he looks from the toilet.
    bool spot(const Room &r, vec3 &p, vec3 &way) const {
      const float W_ = r.x1 - r.x0, D = r.z1 - r.z0 - .05f, d = r.d - r.x0;
      const auto P = [&](float u, float h, float v) { return at(r.x0 + u, fy(r.fl) + h, r.right() ? r.z0 + .05f + v : r.z1 - .05f - v); };
      if (r.kind == HR_BED) {
        const bool far_ = d < W_ * .5f, big = D > 3.2f && W_ > 3;
        const float bw = big ? 1.5f : 1.05f, bl = std::min(2.0f, D - .95f), b0 = far_ ? W_ - bw - (W_ > 2.9f ? .55f : .12f) : (W_ > 2.9f ? .55f : .12f);
        if (bl < 1.7f) return false;
        p = P(b0 + bw * .5f, .56f, D - .16f), way = norm(P(0, 0, 1) - P(0, 0, 0));
        return true;
      }
      if (r.kind != HR_BATH && r.kind != HR_POWDER) return false;
      const float tub = r.kind == HR_BATH && D > 2.3f ? .78f : 0;
      if (D - tub <= 1.58f) return false;
      const bool left = d > W_ * .5f;
      p = P(left ? .42f : W_ - .42f, 0, 1.35f + (D - tub > 2.2f ? .1f : 0)), way = norm(P(1, 0, 0) - P(0, 0, 0)) * (left ? 1.f : -1.f);
      return true;
    }
    long down() const { return (price / 50 + 99) / 100 * 100; }
    // Where he is: 0 outside, else floor + 1. q: his place in its coordinates.
    int inside(vec3 p, vec3 &q) const {
      const vec2 d = vec2{p.x, p.z} - door;
      q = {dot(d, in), p.y - up - CURB, dot(d, side)};
      if (q.x < 0 || q.x > N + HW || q.z < -L - HW || q.z > R + HW || q.y < -.5f || q.y > floors * HS + .5f) return 0;
      return 1 + (floors > 1 && q.y > HF + HU * .75f);
    }
  };
  static const std::vector<Home> &homes() {
    static const std::vector<Home> all = [] {
      std::vector<Home> o;
      if (gTown.on)
        for (auto &q : gTown.thing) {
          const TownLook &k = gTown.looks[q.look];
          if (!k.is("type", "home") || o.size() >= 512) continue;
          Home h;
          h.door = q.p;
          h.in = {-cosf(q.yaw), -sinf(q.yaw)}, h.side = {-h.in.y, h.in.x};
          h.N = k.num("depth", 9), h.L = k.num("left", 4), h.R = k.num("right", 4), h.up = k.num("up", 0), h.foot = k.num("foot", 400);
          h.floors = (int)k.num("floors", 1), h.garage = k.num("garage", 0) > 0, h.seed = (int)k.num("seed", 1);
          h.street = k.get("street"), h.area = k.get("area");
          h.plan();
          o.push_back(h);
        }
      return o;
    }();
    return all;
  }
  // Houses for sale that nobody lives in and nobody watches: locked at night, no lamp on, see burgle.h. 1 empty, 2 being done up, 0 any other. By lot of the place, far apart, so that a new
  // bake only moves some of them.
  static int homeVacant(int i) {
    static const std::vector<uint8_t> all = [] {
      const auto &h = homes();
      std::vector<uint8_t> o(h.size(), 0);
      std::vector<std::pair<uint32_t, int>> q;
      for (size_t k = 0; k < h.size(); k++)
        if (len(h[k].door - vec2{3108.7f, -56.2f}) > 60) q.push_back({((uint32_t)(int)roundf(h[k].door.x / 32) * 73856093u ^ (uint32_t)(int)roundf(h[k].door.y / 32) * 19349663u) * 2654435761u >> 7, (int)k});  // not the one of OAK STREET
      std::sort(q.begin(), q.end());
      std::vector<vec2> had;
      for (auto &k : q) {
        const vec2 d = h[(size_t)k.second].door;
        if (had.size() >= 14 || std::any_of(had.begin(), had.end(), [&](vec2 e) { return len(e - d) < 1100; })) continue;
        had.push_back(d), o[(size_t)k.second] = had.size() % 3 ? 1 : 2;
      }
      return o;
    }();
    return i >= 0 && i < (int)all.size() ? all[(size_t)i] : 0;
  }
  static bool homeOut(vec3 p, vec3 &to) {  // the next step of the way to the street, see wardOut()
    for (auto &h : homes()) {
      vec3 q;
      if (fabsf(h.door.x - p.x) > 16 || fabsf(h.door.y - p.z) > 16) continue;
      const int fl = h.inside(p, q) - 1;
      if (fl < 0) continue;
      const float sz = h.h0 + .05f + Home::SW * .5f, y = Home::fy(fl);
      if (q.z > h.h1 + .05f || q.z < h.h0 - .05f) {  // in a room: its door, then through it
        for (auto &r : h.room)
          if (r.fl == fl && q.x > r.x0 && q.x < r.x1 && r.right() == (q.z > 0)) {
            const float in = r.right() ? r.z0 + .6f : r.z1 - .6f, out = r.right() ? r.z0 - .55f : r.z1 + .5f;
            to = fabsf(q.x - r.d) > .3f ? h.at(r.d, y, in) : h.at(r.d, y, out);
            return true;
          }
        continue;
      }
      const bool stairs = h.floors > 1, on = stairs && q.z < h.h0 + Home::SW + .1f && q.x > h.s0 - .1f && q.x < h.s1 + .1f;
      if (on || (fl && q.x > h.s1 && fabsf(q.z - sz) < .25f && q.x < h.s1 + 1))
        to = h.at(h.s0 - .5f, Home::fy(0), sz);
      else if (fl)
        to = q.x < h.s1 + .35f ? h.at(h.s1 + .65f, y, (h.h0 + Home::SW + h.h1) * .5f) : h.at(h.s1 + .65f, y, sz);
      else
        to = fabsf(q.z) > .3f && q.x > .8f ? h.at(q.x, y, 0) : h.at(-5, 0, 0);
      return true;
    }
    return false;
  }
  // ---- any other dwelling of a city pack, for who wants to live there: a Home of which only the door, the street and the drive are known ----
  static bool dwelling(const TownHouse &h) {
    const TownLook &k = gTown.looks[h.look];
    if (h.y0 > 0 || h.p.size() < 3 || k.has("home") || k.has("type")) return false;
    const bool named = *gTown.text(h.name);
    return h.kind == TB_HOUSE ? h.shop.empty() && !named : h.kind == TB_FLATS || (h.kind == TB_ROW && h.floors > 1 && !named);
  }
  static float houseOff(const TownHouse &h, vec2 q) {  // metres from its walls, 0 inside
    float best = 1e9f;
    bool in = false;
    for (size_t a = 0, b = h.p.size() - 1; a < h.p.size(); b = a++) {
      const vec2 A = h.p[b], B = h.p[a], e = B - A;
      best = std::min(best, len(q - A - e * sat(dot(q - A, e) / std::max(.01f, dot(e, e)))));
      if ((A.y > q.y) != (B.y > q.y) && q.x < e.x * (q.y - A.y) / e.y + A.x) in = !in;
    }
    return in ? 0 : best;
  }
  template <class F>
  static void housesNear(vec2 q, float r, F &&fn) {
    for (int b = gTown.iz(q.y - r); b <= gTown.iz(q.y + r); b++)
      for (int a = gTown.ix(q.x - r); a <= gTown.ix(q.x + r); a++)
        for (auto &h : gTown.get(a, b).house) fn(h);
  }
  // Where its front door is, as townHouse(), townOldHouse() and townBlock() draw it. False: nobody can live there, for want of a door, a street or dry ground before it.
  static bool homeAt(const TownHouse &h, Home &o) {
    const size_t n = h.p.size();
    const vec2 a = h.p[(h.main + 1) % n], b = h.p[h.main % n];
    const float w = len(b - a);
    if (w < (h.kind == TB_FLATS ? 5.1f : 2.4f)) return false;
    const vec2 r = (b - a) * (1 / w);
    const TownLook &k = gTown.looks[h.look];
    float x = w * .5f, car = 0;
    if (h.plan.style) {
      const auto &p = h.plan;
      o = Home();
      o.door = homeDoor(h, &o.side), o.in = {o.side.y, -o.side.x};
      o.garage = p.gate != 255;
      o.L = dot(o.door - (a + r * p.driveX), o.side) - HW + 3.15f;  // Homes::kerb() finds the middle of the drive by it
    } else {
      if (h.kind == TB_HOUSE && !k.has("facade")) {
        if (h.old())
          x = oldHouse(h, k).door(w);
        else {
          const vec2 f = houseFront(h, w);
          car = f.x, x = f.y;
        }
      } else if (h.kind == TB_ROW) {  // between two shops: at the door of one E is for what it sells
        int bays = std::max(1, (int)roundf(w / 7.2f));
        for (auto &s : h.shop)
          if (s.wall == h.main && s.bays) bays = s.bays;
        x = bays > 1 ? w * (bays / 2) / bays : std::min(1.f, w * .15f);
      }
      o = Home();
      o.door = a + r * x, o.side = r, o.in = {r.y, -r.x};
      o.garage = car > 0, o.L = x - .7f - car * .5f - HW + 3.15f;  // Homes::kerb() finds the middle of the drive by it
    }
    o.N = o.R = 0, o.up = h.base, o.floors = h.floors, o.seed = h.seed;
    for (float d : {-1.1f, -2.6f}) {
      const vec3 q = o.at(d, 0, 0);
      const TownClass c = gTown.at(q.x, q.z);
      if (gTown.wet(q.x, q.z) || c == TC_WATER || (c == TC_ROAD && d > -2)) return false;
      bool in = false;
      housesNear({q.x, q.z}, 40, [&](const TownHouse &e) { in |= &e != &h && e.y0 < 2.4f && houseOff(e, {q.x, q.z}) <= 0; });
      if (in) return false;
      for (auto &t : gTown.rail)
        if (!t.bridge && q.x > t.lo.x - 4 && q.x < t.hi.x + 4 && q.z > t.lo.y - 4 && q.z < t.hi.y + 4)
          for (size_t i = 1; i < t.p.size(); i++) {
            const vec3 e = flat(t.p[i] - t.p[i - 1]), g = flat(q - t.p[i - 1]);
            if (len(g - e * sat(dot(g, e) / std::max(.01f, dot(e, e)))) < 3.5f) return false;
          }
    }
    float best = 150;  // the street it is on: the nearest with a name, those behind the house last. Far for the closes whose own lanes have none
    for (int z = gTown.iz(o.door.y - 150); z <= gTown.iz(o.door.y + 150); z++)
      for (int c = gTown.ix(o.door.x - 150); c <= gTown.ix(o.door.x + 150); c++)
        for (int i : gTown.roadsIn[(size_t)z * gTown.nx + c]) {
          const TownRoad &t = gTown.road[i];
          if (t.rank < 1 || t.tunnel() || t.bridge() || !*gTown.text(t.name)) continue;
          for (size_t j = 1; j < t.p.size(); j++) {
            const vec2 A{t.p[j - 1].x, t.p[j - 1].z}, e = vec2{t.p[j].x, t.p[j].z} - A, q = A + e * sat(dot(o.door - A, e) / std::max(.01f, dot(e, e))) - o.door;
            const float d = len(q) + (dot(q, o.in) > 0 ? 35 : 0);
            if (d < best) best = d, o.street = gTown.text(t.name);
          }
        }
    if (o.street.empty()) return false;
    if (!gTown.district.empty()) o.area = gTown.text(gTown.district[gTown.districtOf(o.door.x, o.door.y)].name);
    return true;
  }
  inline static std::atomic<bool> homeSold[512];  // told by homes.h, read by the workers that build tiles
  static int homeOf(const TownHouse &h) {
    if (!gTown.looks[h.look].has("home")) return -1;
    const vec2 a = h.p[(h.main + 1) % h.p.size()], b = h.p[h.main % h.p.size()];
    const float w = len(b - a);
    const vec2 d = a + (b - a) * ((w > 9 ? w * .62f : w * .5f) / w);
    for (size_t i = 0; i < homes().size(); i++)
      if (len(homes()[i].door - d) < .5f) return (int)i;
    return -1;
  }
  // The windows of a house in the suburbs, as townHouse() draws them. way: see houseFront(). fn(storey, which, middle, foot, width, height).
  template <class F>
  static void houseWindows(float w, bool front, vec2 way, int floors, float F_, F &&fn) {
    const float dx = front ? way.y : -9, gw = front ? way.x : 0;
    for (int f = 0; f < floors; f++) {
      const float y = f * F_ + (f ? .95f : 1.2f), wh = std::min(1.35f, F_ - 1.35f);
      if (wh < .5f) continue;
      const int n = std::max(1, (int)(w / (front ? 2.9f : 4.2f)));
      for (int k = 0; k < n; k++) {
        const float x = (k + .5f) * w / n;
        if (!f && front && (fabsf(x - dx) < 1.6f || (gw > 0 && x < gw + 1.7f))) continue;
        fn(f, k, x, y, front && !f ? 1.6f : 1.1f, wh);
      }
    }
  }
  struct HomePane {  // a window one can look through. side: 0 front, 1 right, 2 back, 3 left; a, b: along it (z in front and behind, else x)
    int side, fl;
    float a, b, y0, y1;
  };
  // Opens the house: cuts door and windows out of what is drawn since `from`, and puts walls, floors, rooms and furniture in. In place of townSolid().
  void townHome(const TownHouse &h, int id, const Mark &from) {
    const Home &q = homes()[id];
    const mat4 X = mAt({q.door.x, CURB, q.door.y}, q.yaw());
    const float top = q.floors * HS;
    std::vector<HomePane> win;
    homeDark = homeVacant(id) > 0;
    const auto inRoom = [&](int side, int fl, float a, float b) {  // no wall of a room ends in this window
      if (side == 0 && q.garage && !fl && a < q.h0) return false;
      if (side == 3 && q.garage && !fl && a < HG + .15f) return false;
      if (side == 0 || side == 2) {
        if (a > q.h0 + .1f && b < q.h1 - .1f) return side == 2 || fl > 0;
        for (auto &r : q.room)
          if (r.fl == fl && (side ? r.x1 > q.N - .1f : r.x0 < HW + .1f) && a > r.z0 + .1f && b < r.z1 - .1f) return true;
      } else
        for (auto &r : q.room)
          if (r.fl == fl && r.right() == (side == 1) && a > r.x0 + .1f && b < r.x1 - .1f) return true;
      return false;
    };
    townWalls(h, [&](MB &m, float w, int e, vec3 o, vec3 r) {
      const vec3 n = cross(r, vec3{0, 1, 0});
      m = facade(o, r, n);
      const auto cut = [&](float a, float b, float y0, float y1) {
        const std::vector<vec2> rim{{a, y0}, {b, y0}, {b, y1}, {a, y1}};
        holeCut(mesh, from.i, o, r, n, rim, nullptr);
      };
      const bool front = e == h.main;
      if (front) {
        const float dx = w > 9 ? w * .62f : w * .5f;
        cut(dx - .525f, dx + .525f, HF, 2.5f);
        hold(m, {0, 0, -HW}, {dx - .525f, top, 0}, SF_BRICK, false);
        hold(m, {dx + .525f, 0, -HW}, {w, top, 0}, SF_BRICK, false);
        hold(m, {dx - .525f, 2.5f, -HW}, {dx + .525f, top, 0}, SF_BRICK, false);
        hold(m, {dx - .525f, 0, -HW}, {dx + .525f, HF, 0}, SF_CONCRETE, false);
      } else
        hold(m, {0, 0, -HW}, {w, top, 0}, SF_BRICK, false);
      if (w < 2.4f) return;
      const vec2 d{r.x, r.z};
      const float u = dot(d, q.in), v = dot(d, q.side);
      houseWindows(w, front, houseFront(h, w), h.floors, HS, [&](int fl, int, float x, float y, float ww, float wh) {
        const auto local = [&](float s) {
          const vec2 p = vec2{o.x, o.z} + d * s - q.door;
          return vec2{dot(p, q.in), dot(p, q.side)};
        };
        const vec2 a = local(x - ww * .5f), b = local(x + ww * .5f);
        HomePane k{-1, fl, 0, 0, y, y + wh};
        if (fabsf(u) < .03f && std::max(fabsf(a.x), fabsf(b.x)) < .06f) k.side = 0;
        if (fabsf(u) < .03f && fabsf(a.x - q.N - HW) < .14f) k.side = 2;
        if (fabsf(v) < .03f && fabsf(a.y - q.R - HW) < .14f) k.side = 1;
        if (fabsf(v) < .03f && fabsf(a.y + q.L + HW) < .14f) k.side = 3;
        if (k.side < 0) return;
        k.a = k.side % 2 ? std::min(a.x, b.x) : std::min(a.y, b.y), k.b = k.side % 2 ? std::max(a.x, b.x) : std::max(a.y, b.y);
        if (!inRoom(k.side, fl, k.a, k.b)) return;
        cut(x - ww * .5f, x + ww * .5f, y, y + wh);
        win.push_back(k);
        m.st = S(0xf0eee6, M_PLAIN, .5f);
        for (float s : {-1.f, 1.f}) m.bbox({std::min(x + s * ww * .5f, x + s * (ww * .5f - .05f)), y, -.12f}, {std::max(x + s * ww * .5f, x + s * (ww * .5f - .05f)), y + wh, -.05f}, 0);
        for (float t : {0.f, wh * .5f - .025f, wh - .05f}) m.bbox({x - ww * .5f, y + t, -.12f}, {x + ww * .5f, y + t + .05f, -.05f}, 0);
        MB p(&glass);
        p.X = m.X;
        p.st = S(0x8c9c9c, M_PANE, .06f);
        p.quad({x - ww * .5f, y, -.085f}, {x + ww * .5f, y, -.085f}, {x + ww * .5f, y + wh, -.085f}, {x - ww * .5f, y + wh, -.085f});
      });
    });
    townSolid(h, CURB + top - .08f, CURB + top + townBox(h.p, 0).b * .3f);
    homeShell(q, X, win);
    for (auto &r : q.room) homeRoom(q, r, X, win);
    homeDark = false;
    homeSign(q, id);
  }
  struct Gap {
    float a, b, y0, y1;
  };
  // deep: with a second skin in the hollow behind it, or the sun creeps in along the corners.
  // A wall with openings in it, seen from the side n looks to: from u0 to u1 along `along`, at p. Its back is open.
  void homeLining(const mat4 &X, vec3 p, vec3 along, float u0, float u1, float y0, float y1, std::vector<Gap> g, Finish f, bool deep = true) {
    std::sort(g.begin(), g.end(), [](const Gap &a, const Gap &b) { return a.a < b.a; });
    MB m = mb();
    m.X = X;
    m.st = f;
    const auto piece = [&](float a, float b, float c, float d) {
      if (fabsf(b - a) > .01f && d - c > .01f) m.quad(p + along * a + vec3{0, c, 0}, p + along * b + vec3{0, c, 0}, p + along * b + vec3{0, d, 0}, p + along * a + vec3{0, d, 0});
    };
    const bool turn = u1 < u0;
    const float lo = std::min(u0, u1), hi = std::max(u0, u1);
    float x = lo;
    const auto put = [&](float a, float b, float c, float d) { b < a ? void() : turn ? piece(b, a, c, d) : piece(a, b, c, d); };
    for (auto &k : g) {
      if (k.b < lo || k.a > hi) continue;
      put(x, k.a, y0, y1), put(k.a, k.b, y0, k.y0), put(k.a, k.b, k.y1, y1);
      x = k.b;
    }
    put(x, hi, y0, y1);
    if (deep) homeLining(X, p + norm(cross(along * (u1 - u0), vec3{0, 1, 0})) * -.14f, along, u0, u1, y0 - .16f, y1 + .1f, g, f, false);
  }
  void homeBox(const mat4 &X, vec3 lo, vec3 hi, Finish f, int surf = -1) {
    lump(X, lo, hi, f, 0);
    if (surf >= 0) lumpSolid(X, lo, hi, surf);
  }
  static unsigned homeInk(const Home &h, int room, std::initializer_list<unsigned> c) { return c.begin()[(h.seed / 7 + room * 5) % c.size()]; }
  // Outer walls from inside, the walls between, floors, ceilings, stairs.
  void homeShell(const Home &q, const mat4 &X, const std::vector<HomePane> &win) {
    const float N = q.N, L = q.L, R = q.R;
    const Finish white = S(0xf2f0ea, M_PLAIN, .5f), hall = S(homeInk(q, 0, {0xe4dcc8, 0xdcdcd4, 0xd8d0c0, 0xe0d8d0}), M_PLAIN, .55f);
    const unsigned plank = homeInk(q, 1, {0x9a6c44, 0x7a5030, 0xb48a5c, 0x8c6240});
    for (int fl = 0; fl < q.floors; fl++) {
      const float y0 = Home::fy(fl), y1 = fl + 1 < q.floors ? HS - .08f : q.floors * HS - .36f, gx = q.garage && !fl ? HG : 0;
      const bool well = q.floors > 1;
      // floor: planks. The upper one has a hole over the stairs
      struct Slab {
        float x0, x1, z0, z1;
      };
      std::vector<Slab> sl;
      if (fl)
        sl = {{HW, q.s0, -L, R}, {q.s1, N, -L, R}, {q.s0, q.s1, -L, q.h0}, {q.s0, q.s1, q.h0 + Home::SW, R}};
      else if (gx > 0)
        sl = {{0, N, q.h0, R}, {gx, N, -L, q.h0}};
      else
        sl = {{0, N, -L, R}};
      for (auto &s : sl) {
        lump(X, {std::max(s.x0, .1f), fl ? y0 - .17f : -.2f, s.z0}, {s.x1, y0, s.z1}, S(plank, M_PLAIN, .32f), fl ? 0 : 4);
        lumpSolid(X, {s.x0 - .02f, fl ? y0 - .17f : -.3f, s.z0}, {s.x1 + .02f, y0, s.z1}, SF_WOOD);  // over each other: nobody falls through the seam
        MB m = mb();
        m.X = X;
        m.st = S(rgb(plank) * .62f, M_PLAIN, .45f);
        for (float z = ceilf(s.z0 / .19f) * .19f; z < s.z1; z += .19f) m.quad({s.x0, y0 + .006f, z + .012f}, {s.x1, y0 + .006f, z + .012f}, {s.x1, y0 + .006f, z}, {s.x0, y0 + .006f, z});
        m.st = S(0xf0ede4, M_PLAIN, .5f, .03f);  // the ceiling under it
        if (fl) m.quad({s.x0, y0 - .18f, s.z0}, {s.x1, y0 - .18f, s.z0}, {s.x1, y0 - .18f, s.z1}, {s.x0, y0 - .18f, s.z1});
      }
      if (fl + 1 == q.floors) {
        MB m = mb();
        m.X = X;
        m.st = S(0xf0ede4, M_PLAIN, .5f, .03f);
        m.quad({0, y1, -L}, {N, y1, -L}, {N, y1, R}, {0, y1, R});
      }
      // outer walls from inside, with the depth of the windows
      std::vector<Gap> g[4];
      if (!fl) g[0].push_back({-.525f, .525f, y0, 2.5f});
      for (auto &w : win)
        if (w.fl == fl) {
          g[w.side].push_back({w.a, w.b, w.y0, w.y1});
          const auto P = [&](float u, float y, float d) {  // d: out from the inner face
            return w.side == 0 ? vec3{HW - d, y, u} : w.side == 2 ? vec3{N + d, y, u} : w.side == 1 ? vec3{u, y, R + d} : vec3{u, y, -L - d};
          };
          const float D = HW - .04f, t = .035f;
          const auto slab = [&](float a, float b, float c, float d, float in) {
            const vec3 s = P(a, c, D), e = P(b, d, -in);
            lump(X, {std::min(s.x, e.x), std::min(s.y, e.y), std::min(s.z, e.z)}, {std::max(s.x, e.x), std::max(s.y, e.y), std::max(s.z, e.z)}, white, 0);
          };
          slab(w.a - t, w.b + t, w.y0 - t, w.y0 + .01f, .07f), slab(w.a - t, w.b + t, w.y1 - .01f, w.y1 + t, .02f);
          slab(w.a - t, w.a + .01f, w.y0, w.y1, .02f), slab(w.b - .01f, w.b + t, w.y0, w.y1, .02f);
        }
      const auto tint = [&](float x, float z) {  // of the room behind a piece of outer wall
        for (size_t i = 0; i < q.room.size(); i++) {
          const auto &r = q.room[i];
          if (r.fl == fl && x > r.x0 && x < r.x1 && z > r.z0 && z < r.z1) return homePaint(q, (int)i);
        }
        return hall;
      };
      std::vector<float> cz{-L, q.h0, q.h1, R}, cr{HW}, cl{HW};
      for (auto &r : q.room)
        if (r.fl == fl) (r.right() ? cr : cl).push_back(r.x1);
      if (gx > 0) cl.insert(cl.begin(), gx);
      for (auto *c : {&cr, &cl}) std::sort(c->begin(), c->end());
      for (size_t i = 0; i + 1 < cz.size(); i++) {
        const float m = (cz[i] + cz[i + 1]) * .5f;
        if (!(gx > 0 && !i)) homeLining(X, {HW, 0, 0}, {0, 0, 1}, cz[i + 1], cz[i], y0, y1, cutTo(g[0], cz[i], cz[i + 1]), tint(HW + .3f, m));
        homeLining(X, {N, 0, 0}, {0, 0, 1}, cz[i], cz[i + 1], y0, y1, cutTo(g[2], cz[i], cz[i + 1]), tint(N - .3f, m));
      }
      for (int s = 0; s < 2; s++) {
        auto &c = s ? cl : cr;
        c.push_back(N);
        for (size_t i = 0; i + 1 < c.size(); i++) {
          if (c[i + 1] - c[i] < .02f || (s && c[i] < gx - .01f)) continue;
          const float m = (c[i] + c[i + 1]) * .5f, z = s ? -L : R;
          homeLining(X, {0, 0, z}, {1, 0, 0}, s ? c[i] : c[i + 1], s ? c[i + 1] : c[i], y0, y1, cutTo(g[s ? 3 : 1], c[i], c[i + 1]), tint(m, z + (s ? .3f : -.3f)));
        }
      }
      if (gx > 0) lumpSolid(X, {0, 0, -L}, {gx, y1, q.h0}, SF_WOOD);  // the garage: closed
      // walls between: two faces, the ends of the openings cased in white
      const auto wall = [&](bool alongX, float at, float a, float b, std::vector<Gap> d, Finish one, Finish two) {
        const float t = .05f;
        std::sort(d.begin(), d.end(), [](const Gap &p, const Gap &q) { return p.a < q.a; });
        const auto box = [&](float a, float b, float c, float d) {
          if (b - a < .02f || d - c < .02f) return;
          const vec3 lo = alongX ? vec3{a, c, at - t} : vec3{at - t, c, a}, hi = alongX ? vec3{b, d, at + t} : vec3{at + t, d, b};
          lumpSolid(X, lo, hi, SF_WOOD);
          MB m = mb();
          m.X = X;
          if (alongX) {
            m.st = one, m.quad({b, c, at - t}, {a, c, at - t}, {a, d, at - t}, {b, d, at - t});
            m.st = two, m.quad({a, c, at + t}, {b, c, at + t}, {b, d, at + t}, {a, d, at + t});
          } else {
            m.st = one, m.quad({at - t, c, a}, {at - t, c, b}, {at - t, d, b}, {at - t, d, a});
            m.st = two, m.quad({at + t, c, b}, {at + t, c, a}, {at + t, d, a}, {at + t, d, b});
          }
        };
        float x = a;
        for (auto &k : d) {
          box(x, k.a, y0, y1), box(k.a, k.b, k.y1, y1);
          for (float s : {0.f, 1.f}) {
            const float u = s > 0 ? k.b : k.a - .06f, e = u + .06f;
            homeBox(X, alongX ? vec3{u, y0, at - .075f} : vec3{at - .075f, y0, u}, alongX ? vec3{e, k.y1 + .06f, at + .075f} : vec3{at + .075f, k.y1 + .06f, e}, white);
          }
          homeBox(X, alongX ? vec3{k.a, k.y1, at - .075f} : vec3{at - .075f, k.y1, k.a}, alongX ? vec3{k.b, k.y1 + .06f, at + .075f} : vec3{at + .075f, k.y1 + .06f, k.b}, white);
          x = k.b;
        }
        box(x, b, y0, y1);
      };
      for (int s = 0; s < 2; s++) {
        const auto &c = s ? cl : cr;
        for (size_t i = 0; i + 1 < c.size(); i++) {  // towards the hall
          if (c[i + 1] - c[i] < .02f) continue;
          const float m = (c[i] + c[i + 1]) * .5f, z = s ? q.h0 : q.h1;
          if (s && c[i] < gx - .01f) continue;
          std::vector<Gap> d;
          for (auto &r : q.room)
            if (r.fl == fl && r.right() == !s && r.x0 < m && r.x1 > m) d.push_back({r.d - r.w * .5f, r.d + r.w * .5f, y0, y0 + 2.08f});
          const Finish in = tint(m, z + (s ? -.3f : .3f));
          wall(true, z, c[i], c[i + 1], d, s ? in : hall, s ? hall : in);
        }
        for (size_t i = 0; i + 2 < c.size(); i++)
          if (c[i + 1] - c[i] > .02f && N - c[i + 1] > .02f && (!s || c[i + 1] > gx + .01f)) wall(false, c[i + 1], s ? -L : q.h1, s ? q.h0 : R, {}, tint(c[i + 1] - .3f, s ? q.h0 - .3f : q.h1 + .3f), tint(c[i + 1] + .3f, s ? q.h0 - .3f : q.h1 + .3f));
      }
      if (gx > 0) {
        MB m = mb();
        m.X = X;
        m.st = hall, m.quad({HW, y0, q.h0 + .05f}, {gx, y0, q.h0 + .05f}, {gx, y1, q.h0 + .05f}, {HW, y1, q.h0 + .05f});
        lumpSolid(X, {HW, 0, q.h0 - .1f}, {gx, y1, q.h0 + .05f}, SF_WOOD);
        if (well && !fl) homeBox(X, {HW, y1 - .01f, q.h0 - .02f}, {gx, y0 + HU - .004f, q.h0 + .05f}, hall);  // up to the floor above: one looks down on it from there
        m.st = tint(gx + .3f, q.h0 - .3f), m.quad({gx, y0, q.h0}, {gx, y0, -L}, {gx, y1, -L}, {gx, y1, q.h0});
      }
      if (well && !fl) {
        const int n = 14;
        const float rise = HU / n, run = (q.s1 - q.s0) / n, z0 = q.h0 + .05f, z1 = q.h0 + Home::SW;
        for (int i = 0; i < n; i++) {
          homeBox(X, {q.s0 + i * run, y0, z0}, {q.s0 + (i + 1) * run, y0 + (i + 1) * rise - .03f, z1 - .03f}, white);
          homeBox(X, {q.s0 + i * run - .025f, y0 + (i + 1) * rise - .03f, z0}, {q.s0 + (i + 1) * run, y0 + (i + 1) * rise, z1}, S(plank, M_PLAIN, .4f));
          homeBox(X, {q.s0 + (i + .5f) * run - .015f, y0 + (i + 1) * rise, z1 - .06f}, {q.s0 + (i + .5f) * run + .015f, y0 + (i + 1) * rise + .82f, z1 - .03f}, white);
        }
        const vec3 c = xform(X, vec3{(q.s0 + q.s1) * .5f, 0, (z0 + z1) * .5f});
        solid(SOL_WEDGE, {c.x, 0, c.z}, {(q.s1 - q.s0) * .5f, 0, (z1 - z0) * .5f}, q.yaw(), CURB + y0 - .1f, CURB + y0 + .06f, CURB + y0 + HU, SF_WOOD);
        MB m = mb();
        m.X = X;
        m.st = S(rgb(plank) * .7f, M_PLAIN, .35f);
        m.cyl({q.s0, y0 + rise + .84f, z1 - .045f}, {q.s1, y0 + HU + .84f, z1 - .045f}, .03f, .03f, 8, true);
      }
      if (well && fl) {  // a balustrade round the hole
        const float z = q.h0 + Home::SW + .03f, a = q.s0, b = q.s1;
        for (float x = a; x < b; x += .13f) homeBox(X, {x, y0, z - .015f}, {x + .03f, y0 + .88f, z + .015f}, white);
        for (float k = q.h0 + .1f; k < z; k += .13f) homeBox(X, {a - .035f, y0, k}, {a - .005f, y0 + .88f, k + .03f}, white);
        homeBox(X, {a - .05f, y0 + .88f, z - .035f}, {b, y0 + .93f, z + .035f}, S(plank, M_PLAIN, .35f));
        homeBox(X, {a - .055f, y0 + .88f, q.h0 + .05f}, {a + .015f, y0 + .93f, z}, S(plank, M_PLAIN, .35f));
        lumpSolid(X, {a, y0, z - .03f}, {b, y0 + .93f, z + .03f}, SF_WOOD);
        lumpSolid(X, {a - .05f, y0, q.h0}, {a, y0 + .93f, z}, SF_WOOD);
      }
      for (float x : {2.6f, N - 1.8f}) homeLamp(X, {x, y1, (q.h1 + q.h0 + (well ? Home::SW : 0)) * .5f}, 2.0f, 5);
    }
    // behind the linings: the house may go on further than its rooms
    lumpSolid(X, {N, 0, -L - .2f}, {N + .2f, q.floors * HS, R + .2f}, SF_WOOD);
    for (float z : {-L - .2f, R}) lumpSolid(X, {0, 0, z}, {N, q.floors * HS, z + .2f}, SF_WOOD);
    lumpSolid(X, {0, q.floors * HS - .36f, -L}, {N, q.floors * HS + .1f, R}, SF_WOOD);  // the top ceiling: keeps the camera and his jumps under the roof. So thick that ModeCam does not take its top for ground
    // the front door stands open against the wall, a mat before it
    const unsigned dc = homeInk(q, 2, {0x7a2420, 0x24405a, 0x2a4a34, 0x3a2a22, 0xe8e4d8});
    homeBox(X, {HW, HF + .01f, -.6f}, {HW + 1.0f, 2.48f, -.55f}, S(dc, M_PLAIN, .45f));
    homeBox(X, {HW + .86f, HF + .95f, -.55f}, {HW + .94f, HF + 1.0f, -.49f}, S(0xd8b860, M_METAL, .3f, 0, .8f));
    for (float s : {-1.f, 1.f}) homeBox(X, {.02f, HF, std::min(s * .525f, s * .56f)}, {HW + .01f, 2.52f, std::max(s * .525f, s * .56f)}, white);
    homeBox(X, {.01f, HF - .12f, -.525f}, {.12f, HF + .012f, .525f}, S(0x9a948a, M_PLAIN, .5f));
    homeBox(X, {.02f, 2.49f, -.56f}, {HW + .01f, 2.53f, .56f}, white);
    homeBox(X, {.45f, HF, -.45f}, {1.1f, HF + .02f, .45f}, S(0x4a4038, M_PLAIN, .5f));
  }
  static std::vector<Gap> cutTo(const std::vector<Gap> &g, float a, float b) {
    std::vector<Gap> o;
    for (auto &k : g)
      if (k.a > a - .05f && k.b < b + .05f) o.push_back(k);
    return o;
  }
  static Finish homePaint(const Home &h, int i) {
    const int k = h.room[i].kind;
    return S(k == HR_BATH || k == HR_POWDER ? homeInk(h, i, {0xc8dce0, 0xd4e0d0, 0xe8e4dc})
             : k == HR_KITCHEN              ? homeInk(h, i, {0xf0e2b8, 0xe8e6dc, 0xd8e0d0})
             : k == HR_BED                  ? homeInk(h, i, {0xc8d4dc, 0xe0d0d4, 0xd8dcc8, 0xe4dcc4, 0xd0c8dc})
                                            : homeInk(h, i, {0xd8c8a8, 0xc8d0c0, 0xe0d4c0, 0xc8b8a8}),
             M_PLAIN, .55f);
  }
  bool homeDark = false;  // of the one that is being built: nobody has left a light on
  void homeLamp(const mat4 &X, vec3 p, float k, float r) {  // on the ceiling at p
    MB m = mb();
    m.X = X;
    m.st = homeDark ? S(0xe8e4d8, M_PLAIN, .4f) : S(0xfff0d0, M_GLOW, .5f, .35f);
    m.cyl(p - vec3{0, .09f, 0}, p - vec3{0, .01f, 0}, .13f, .17f, 14, true);
    if (homeDark) return;
    lights.push_back({xform(X, p - vec3{0, .45f, 0}), vec3{1, .84f, .62f} * k, r, {0, 0, 0}, 0});
  }
  // Furniture. u runs along the hall, v from the hall to the outer wall; what does not fit is left out, and before the way in there is always room.
  void homeRoom(const Home &q, const Home::Room &r, const mat4 &X, const std::vector<HomePane> &win) {
    const float W_ = r.x1 - r.x0, D = r.z1 - r.z0 - .05f, y = Home::fy(r.fl), d = r.d - r.x0;
    const float ceil_ = r.fl + 1 < q.floors ? HS - .08f : q.floors * HS - .36f;  // the eaves hang lower than the walls go
    const bool right = r.right();
    Rng g(q.seed * 31 + (int)(r.x0 * 10) + r.fl * 77 + right * 13);
    const auto pick = [&](std::initializer_list<unsigned> c) { return c.begin()[g.i((int)c.size())]; };
    const auto P = [&](float u, float h, float v) { return vec3{r.x0 + u, y + h, right ? r.z0 + .05f + v : r.z1 - .05f - v}; };
    const auto put = [&](float u0, float u1, float v0, float v1, float h0, float h1, Finish f, int surf = -1) {
      const vec3 a = P(u0, h0, v0), b = P(u1, h1, v1);
      homeBox(X, {a.x, a.y, std::min(a.z, b.z)}, {b.x, b.y, std::max(a.z, b.z)}, f, surf);
    };
    const auto stop = [&](float u0, float u1, float v0, float v1, float h) {
      const vec3 a = P(u0, 0, v0), b = P(u1, h, v1);
      lumpSolid(X, {a.x, a.y, std::min(a.z, b.z)}, {b.x, b.y, std::max(a.z, b.z)}, SF_WOOD);
    };
    const auto rod = [&](vec3 a, vec3 b, float ra, float rb, Finish f, int n = 10) {
      MB m = mb();
      m.X = X;
      m.st = f;
      m.cyl(P(a.x, a.y, a.z), P(b.x, b.y, b.z), ra, rb, n, true);
    };
    const auto glazed = [&](float u0, float u1) {  // a window in the outer wall there
      for (auto &w : win)
        if (w.fl == r.fl && w.side == (right ? 1 : 3) && w.b > r.x0 + u0 && w.a < r.x0 + u1) return true;
      return false;
    };
    const Finish wood = S(pick({0x7a5234, 0x5c3c26, 0xa87c50, 0x4a3426}), M_PLAIN, .45f), white = S(0xf2f0ea, M_PLAIN, .4f), steel = S(0xb8bcbe, M_METAL, .35f, 0, .6f), dark = S(0x24262a, M_PLAIN, .4f);
    const auto table = [&](float u0, float u1, float v0, float v1, float h, Finish f) {
      put(u0, u1, v0, v1, h - .04f, h, f);
      for (float u : {u0 + .04f, u1 - .09f})
        for (float v : {v0 + .04f, v1 - .09f}) put(u, u + .05f, v, v + .05f, 0, h - .04f, f);
      stop(u0, u1, v0, v1, h);
    };
    const auto chair = [&](float u, float v, float eu, float ev, Finish f) {  // eu, ev: where its back is
      put(u - .2f, u + .2f, v - .2f, v + .2f, .42f, .47f, f);
      for (float a : {-.18f, .14f})
        for (float b : {-.18f, .14f}) put(u + a, u + a + .04f, v + b, v + b + .04f, 0, .42f, f);
      if (eu != 0)
        put(u + eu * .2f - .02f, u + eu * .2f + .02f, v - .2f, v + .2f, .47f, .92f, f);
      else
        put(u - .2f, u + .2f, v + ev * .2f - .02f, v + ev * .2f + .02f, .47f, .92f, f);
    };
    const auto picture = [&](float u, float v, bool side, float s) {  // side: on the wall across u, facing back to smaller u
      const Finish a = S(vec3{g.r(.2f, .8f), g.r(.2f, .8f), g.r(.2f, .8f)}, M_PLAIN, .5f), b = S(vec3{g.r(.2f, .9f), g.r(.2f, .9f), g.r(.2f, .9f)}, M_PLAIN, .5f);
      const float h = 1.55f;
      if (side) {
        put(u - .03f, u, v - s * .65f, v + s * .65f, h - s * .5f, h + s * .5f, wood), put(u - .04f, u - .03f, v - s * .58f, v + s * .58f, h - s * .43f, h + s * .43f, a), put(u - .05f, u - .04f, v - s * .3f, v + s * .4f, h - s * .3f, h + s * .05f, b);
      } else
        put(u - s * .65f, u + s * .65f, v - .03f, v, h - s * .5f, h + s * .5f, wood), put(u - s * .58f, u + s * .58f, v - .04f, v - .03f, h - s * .43f, h + s * .43f, a), put(u - s * .3f, u + s * .4f, v - .05f, v - .04f, h - s * .3f, h + s * .05f, b);
    };
    const auto lampOn = [&](float u, float v, float h) {
      rod({u, h, v}, {u, h + .22f, v}, .03f, .02f, wood), rod({u, h + .2f, v}, {u, h + .42f, v}, .15f, .1f, homeDark ? S(0xe8d8b0, M_PLAIN, .8f) : S(0xffe4b0, M_GLOW, .5f, .25f), 12);
    };
    const auto curtains = [&](unsigned c) {
      for (auto &w : win) {
        const bool mine = w.fl == r.fl && (w.side == (right ? 1 : 3) ? w.a > r.x0 && w.b < r.x1 : w.side == 0 ? r.x0 < HW + .1f && w.a > r.z0 && w.b < r.z1 : w.side == 2 && r.x1 > q.N - .1f && w.a > r.z0 && w.b < r.z1);
        if (!mine) continue;
        const float lo = w.side % 2 ? r.x0 : r.z0, hi = w.side % 2 ? r.x1 : r.z1;
        for (float s : {0.f, 1.f}) {
          const float a = std::max(lo + .08f, s > 0 ? w.b - .02f : w.a - .22f), b = std::min(hi - .08f, a + .24f), n0 = .03f, n1 = .09f;
          if (b - a < .06f) continue;
          const float f0 = w.side == 0 ? HW + n0 : w.side == 2 ? q.N - n1 : w.side == 1 ? q.R - n1 : -q.L + n0, f1 = f0 + n1 - n0;
          homeBox(X, w.side % 2 ? vec3{a, w.y0 - .25f, f0} : vec3{f0, w.y0 - .25f, a}, w.side % 2 ? vec3{b, w.y1 + .1f, f1} : vec3{f1, w.y1 + .1f, b}, S(c, M_PLAIN, .55f));
        }
      }
    };
    homeLamp(X, P(W_ * .5f, ceil_ - y, D * .5f), clampf(W_ * D * .2f, 1.7f, 3.2f), clampf(W_ + D, 4.2f, 7.5f));
    const auto rug = [&](float u0, float u1, float v0, float v1, unsigned c) {
      put(u0, u1, v0, v1, 0, .015f, S(c, M_PLAIN, .55f)), put(u0 + .12f, u1 - .12f, v0 + .12f, v1 - .12f, .015f, .02f, S(rgb(c) * 1.35f, M_PLAIN, .55f));
    };
    if (homeDark && (r.kind == HR_LIVING || r.kind == HR_DINING) && homeVacant((int)(&q - homes().data())) == 2) {  // the painters come back in the morning
      const Finish cloth = S(0xc8c4b8, M_CLOTH, .95f), board = S(0xb89868, M_WOOD, .7f);
      put(.15f, W_ - .1f, .9f, D - .1f, 0, .008f, cloth);
      const float a = .5f, e = std::min(W_ - .4f, 2.6f), v = D - .75f;
      for (float u : {a + .15f, e - .2f}) {
        put(u - .03f, u + .03f, v - .35f, v + .35f, .70f, .76f, board);
        for (float s : {-.3f, .3f}) rod({u - .04f, 0, v + s * 1.2f}, {u, .72f, v + s}, .022f, .022f, board, 6);
      }
      put(a, e, v - .28f, v + .28f, .76f, .79f, board), stop(a, e, v - .35f, v + .35f, .79f);
      for (int i = 0; i < 4; i++) {
        const float u = std::min(W_ - .3f, .5f + i * .34f), w = D - 1.45f + (i % 2) * .12f;
        rod({u, 0, w}, {u, .2f, w}, .09f, .09f, steel, 14), rod({u, .2f, w}, {u, .204f, w}, .08f, .08f, S(pick({0xe8dcc0, 0xa8c0b0, 0xd8a890}), M_PLAIN, .2f), 14);
      }
      if (W_ > 3.4f) put(W_ - .35f, W_ - .1f, D - 1.5f, D - .12f, 0, 1.25f, S(0xd8d6d0, M_PLAIN, .8f), SF_WOOD);  // plasterboard, stood on its edge
      return;
    }
    switch (r.kind) {
      case HR_LIVING: {
        const unsigned c = pick({0x4a5a6a, 0x7a4a3a, 0x5a6a4a, 0x8a7a60, 0x3a4048});
        const Finish f = S(c, M_PLAIN, .55f), pillow = S(pick({0xd8a040, 0xb04830, 0xe0dcc8}), M_PLAIN, .55f);
        const float s = std::min(2.1f, W_ - 1.2f), a = .35f, m = a + s * .5f;
        rug(a, a + s, D * .5f - .75f, D * .5f + .75f, pick({0x6a2c28, 0x2c3f5a, 0x5a5238}));
        put(a, a + s, D - 1.0f, D - .12f, .12f, .43f, f), put(a, a + s, D - .34f, D - .1f, .43f, .85f, f);
        for (float u : {a, a + s - .18f}) put(u, u + .18f, D - 1.0f, D - .1f, .1f, .62f, f);
        for (float u : {a + .22f, a + s - .6f}) put(u, u + .38f, D - .46f, D - .34f, .44f, .78f, pillow);
        stop(a, a + s, D - 1.0f, D - .1f, .5f);
        if (D > 2.9f) table(m - .5f, m + .5f, D * .5f - .22f, D * .5f + .22f, .4f, wood);
        put(a + .1f, a + 1.5f, .02f, .42f, 0, .5f, wood, SF_WOOD);  // the set, on the wall to the hall
        put(a + .4f, a + 1.2f, .06f, .46f, .5f, 1.1f, dark), put(a + .46f, a + 1.14f, .46f, .47f, .57f, 1.04f, homeDark ? S(0x14181c, M_PLAIN, .2f) : S(0x4a70a0, M_GLOW, .3f, .10f));
        if (W_ > 4.4f) {
          const float u = W_ - .85f;  // an armchair in the far corner, a lamp beside it
          put(u - .1f, u + .75f, D - .95f, D - .15f, .1f, .42f, f), put(u + .55f, u + .77f, D - .95f, D - .15f, .42f, .9f, f), put(u - .1f, u + .75f, D - .3f, D - .12f, .1f, .62f, f), stop(u - .1f, u + .77f, D - .95f, D - .12f, .5f);
        }
        if (W_ > 4.1f) picture(W_ - .06f, D * .45f, true, .8f);
        lampOn(a + 1.38f, .2f, .5f);
        curtains(pick({0xd8ccb0, 0xb0b8b8, 0xa86a50}));
        break;
      }
      case HR_KITCHEN: {
        const Finish door = S(pick({0xe8e4d8, 0xb08858, 0x5a7068, 0x8a6a48}), M_PLAIN, .45f), slab = S(pick({0x3a3c40, 0xd8d4c8, 0x7a6a5c}), M_PLAIN, .3f), floor = S(0xd8d4c8, M_PLAIN, .35f);
        put(.05f, W_ - .05f, 1.0f, D, 0, .012f, floor);
        const float b = W_ - .82f;
        put(.06f, b, D - .6f, D, .1f, .88f, door), put(.06f, b, D - .54f, D, 0, .1f, dark), put(.06f, b, D - .64f, D, .88f, .92f, slab);
        stop(.06f, b, D - .64f, D, .92f);
        for (float u = .1f; u + .5f < b; u += .55f) {
          put(u, u + .5f, D - .62f, D - .6f, .14f, .84f, S(door.col * .93f, M_PLAIN, .45f)), put(u + .42f, u + .45f, D - .65f, D - .62f, .66f, .8f, steel);
          if (!glazed(u - .1f, u + .65f)) put(u, u + .53f, D - .33f, D, 1.42f, 2.1f, door), put(u + .42f, u + .45f, D - .36f, D - .33f, 1.48f, 1.62f, steel);
        }
        const float s = b * .5f;  // sink in the middle, stove before the fridge
        put(s - .3f, s + .3f, D - .52f, D - .14f, .921f, .93f, S(0x8a9094, M_METAL, .3f, 0, .7f)), rod({s, .92f, D - .1f}, {s, 1.2f, D - .1f}, .015f, .015f, steel), rod({s, 1.2f, D - .1f}, {s, 1.18f, D - .3f}, .015f, .015f, steel);
        put(b - .64f, b - .02f, D - .66f, D - .02f, .02f, .935f, white), put(b - .56f, b - .1f, D - .67f, D - .66f, .25f, .7f, dark);
        for (float u : {b - .48f, b - .18f})
          for (float v : {D - .5f, D - .2f}) rod({u, .935f, v}, {u, .945f, v}, .09f, .09f, dark, 14);
        put(W_ - .78f, W_ - .06f, D - .72f, D - .02f, .02f, 1.75f, white, SF_METAL), put(W_ - .78f, W_ - .06f, D - .73f, D - .72f, 1.18f, 1.2f, dark), put(W_ - .74f, W_ - .71f, D - .77f, D - .73f, .7f, 1.1f, steel);
        const float w0 = D - .64f - .85f;  // what is left between counter and hall
        if (w0 > 1.5f && W_ > 2.9f) {
          const float v = .75f + (w0 - .75f) * .5f, u = std::max(d + .65f + .65f, W_ - 1.1f);
          const float um = std::min(u, W_ - 1.0f), l = std::min(.55f, um - .75f);
          table(um - l, um + l, v - .38f, v + .38f, .74f, wood);
          for (float e : {-1.f, 1.f}) {
            if (v - .55f > .35f) chair(um + e * .26f, v - .52f, 0, -1, wood);
            if (v + .75f < D - .64f - .55f) chair(um + e * .26f, v + .52f, 0, 1, wood);
          }
          rod({um, .74f, v}, {um, .82f, v}, .1f, .16f, S(0xc8683a, M_PLAIN, .4f), 14);
        }
        break;
      }
      case HR_DINING: {
        const float u = std::max(W_ * .5f, d + 1.2f), v = D * .5f + .1f, l = std::min(.8f, W_ - u - .5f), t = std::min(.45f, D * .5f - .75f);
        if (l > .4f && t > .28f) {
          rug(u - l - .5f, std::min(W_ - .1f, u + l + .5f), .35f, D - .2f, pick({0x5a2c30, 0x2c4450}));
          table(u - l, u + l, v - t, v + t, .75f, wood);
          for (float e : {-.5f, .5f}) chair(u + e * l, v - t - .12f, 0, -1, wood), chair(u + e * l, v + t + .12f, 0, 1, wood);
          rod({u, .75f, v}, {u, .95f, v}, .06f, .09f, S(0x8ab0c0, M_PLAIN, .2f), 12);
        }
        picture(W_ - .06f, D * .5f, true, .7f);
        curtains(0xc8b890);
        break;
      }
      case HR_BED: {
        const bool far_ = d < W_ * .5f, big = D > 3.2f && W_ > 3;
        const float bw = big ? 1.5f : 1.05f, bl = std::min(2.0f, D - .95f), b0 = far_ ? W_ - bw - (W_ > 2.9f ? .55f : .12f) : (W_ > 2.9f ? .55f : .12f), b1 = b0 + bw;
        if (bl < 1.7f) break;
        const Finish quilt = S(pick({0x3f5f7a, 0x8a4a50, 0x5f7a5a, 0xc8b070, 0x6a5a80, 0xd8d4cc}), M_PLAIN, .55f);
        put(b0 - .03f, b1 + .03f, D - .07f, D, 0, 1.05f, wood);
        put(b0, b1, D - bl, D - .07f, .1f, .32f, wood), put(b0 + .1f, b1 - .1f, D - bl + .1f, D - .2f, 0, .1f, dark), put(b0 + .02f, b1 - .02f, D - bl + .02f, D - .08f, .32f, .5f, white), put(b0 - .02f, b1 + .02f, D - bl, D - .62f, .3f, .56f, quilt);
        for (float u = b0 + .1f; u + .5f < b1 + .05f; u += bw * .5f) put(u, u + std::min(.55f, bw * .5f - .12f), D - .5f, D - .12f, .5f, .62f, white);
        stop(b0, b1, D - bl, D, .52f);
        for (float u : {b0 - .5f, b1 + .08f})
          if (u > .04f && u + .42f < W_ - .04f) put(u, u + .42f, D - .42f, D - .02f, 0, .5f, wood, SF_WOOD), lampOn(u + .21f, D - .22f, .5f);
        rug(std::max(.1f, b0 - .3f), std::min(W_ - .1f, b1 + .3f), D - bl - .35f, D - bl + .5f, pick({0x7a7060, 0x5a3c4a, 0x405060}));
        if (D - bl > 1.45f) {  // wardrobe on the wall to the hall, on the side the door is not
          const float a = far_ ? std::max(d + .7f, W_ - 1.35f) : .08f, e = far_ ? W_ - .08f : std::min(d - .7f, 1.35f);
          if (e - a > .7f) put(a, e, .02f, .58f, 0, 2.0f, wood, SF_WOOD), put((a + e) * .5f - .01f, (a + e) * .5f + .01f, .58f, .59f, .1f, 1.95f, dark), put((a + e) * .5f - .07f, (a + e) * .5f - .04f, .58f, .61f, .95f, 1.15f, steel), put((a + e) * .5f + .04f, (a + e) * .5f + .07f, .58f, .61f, .95f, 1.15f, steel);
        }
        if (W_ > 3.3f && far_ && D > 3.6f) picture(b0 - .7f > .4f ? b0 - .65f : .6f, D, false, glazed(b0 - 1.2f, b0) ? 0.f : .5f);
        curtains(pick({0xd8d0c0, 0x9ab0c0, 0xc89a90, 0xa8b498}));
        break;
      }
      case HR_BATH:
      case HR_POWDER: {
        put(.05f, W_ - .05f, .02f, D, 0, .012f, S(0xe4e8e8, M_PLAIN, .3f));
        for (float u = .35f; u < W_ - .1f; u += .3f) put(u, u + .012f, .02f, D, .012f, .014f, S(0xa8b0b0, M_PLAIN, .4f));
        for (float v = .3f; v < D; v += .3f) put(.05f, W_ - .05f, v, v + .012f, .012f, .014f, S(0xa8b0b0, M_PLAIN, .4f));
        const Finish china = S(0xf6f6f2, M_PLAIN, .2f);
        const bool left = d > W_ * .5f;  // fittings stand on the side the door is not
        const auto U = [&](float a, float b, float v0, float v1, float h0, float h1, Finish f, int s = -1) { left ? put(a, b, v0, v1, h0, h1, f, s) : put(W_ - b, W_ - a, v0, v1, h0, h1, f, s); };
        const float tub = r.kind == HR_BATH && D > 2.3f ? .78f : 0;
        if (tub > 0) {
          const float l = std::min(1.75f, W_ - .1f);
          U(.06f, .06f + l, D - .76f, D - .7f, 0, .56f, china), U(.06f, .06f + l, D - .08f, D, 0, .56f, china), U(.06f, .14f, D - .76f, D, 0, .56f, china), U(l - .02f, l + .06f, D - .76f, D, 0, .56f, china), U(.1f, l, D - .72f, D - .04f, 0, .2f, china);
          left ? stop(.06f, .06f + l, D - .76f, D, .56f) : stop(W_ - .06f - l, W_ - .06f, D - .76f, D, .56f);
          U(.07f, .12f, D - .42f, D - .36f, .62f, .74f, steel);
          U(l - .1f, l + .04f, D - .78f, D - .74f, .2f, 2.0f, S(0xb8d0d8, M_PLAIN, .55f));
        }
        U(.05f, .55f, .3f, .95f, .1f, .8f, wood, SF_WOOD), U(.05f, .58f, .27f, .98f, .8f, .85f, china), U(.14f, .46f, .42f, .82f, .851f, .856f, S(0xc8d0d0, M_PLAIN, .2f)), U(.08f, .14f, .59f, .65f, .85f, 1.0f, steel);
        U(.04f, .06f, .3f, .95f, 1.15f, 1.85f, S(0xb8ccd4, M_PLAIN, .12f));
        if (D - tub > 1.58f) {
          const float v = 1.35f + (D - tub > 2.2f ? .1f : 0);
          U(.05f, .24f, v - .2f, v + .2f, .4f, .78f, china), U(.2f, .66f, v - .17f, v + .17f, .2f, .42f, china), U(.24f, .7f, v - .19f, v + .19f, .42f, .45f, white), U(.2f, .5f, v - .11f, v + .11f, 0, .2f, china);
          left ? stop(.05f, .68f, v - .2f, v + .2f, .45f) : stop(W_ - .68f, W_ - .05f, v - .2f, v + .2f, .45f);
        }
        break;
      }
      case HR_STUDY: {
        const float u = W_ * .5f, l = std::min(.75f, W_ * .5f - .3f);
        table(u - l, u + l, D - .72f, D - .06f, .74f, wood);
        put(u - .22f, u + .22f, D - .5f, D - .1f, .76f, 1.14f, S(0xc8c4b4, M_PLAIN, .5f)), put(u - .17f, u + .17f, D - .51f, D - .5f, .82f, 1.09f, homeDark ? S(0x14181c, M_PLAIN, .2f) : S(0x5a8ab0, M_GLOW, .4f, .15f));  // it is 2002
        put(u - .22f, u + .22f, D - .7f, D - .56f, .74f, .765f, S(0xd0ccbc, M_PLAIN, .5f));
        chair(u, D - .95f, 0, -1, dark);
        const float a = d > W_ * .5f ? .06f : std::max(d + .65f, W_ - 1.1f), e = d > W_ * .5f ? std::min(1.1f, d - .65f) : W_ - .06f;
        if (e - a > .5f && D > 2) {
          put(a, e, .02f, .3f, 0, 1.8f, wood, SF_WOOD);
          for (int i = 0; i < 4; i++)
            for (float k = a + .05f; k < e - .1f;) {
              const float t = g.r(.025f, .06f);
              put(k, k + t, .3f, .32f, .1f + i * .43f, .1f + i * .43f + g.r(.2f, .33f), S(vec3{g.r(.15f, .8f), g.r(.12f, .6f), g.r(.12f, .6f)}, M_PLAIN, .5f)), k += t + (g.chance(.12f) ? .12f : .004f);
            }
        }
        curtains(0xb8b0a0);
        break;
      }
    }
  }
  void homeSign(const Home &q, int id) {  // on the lawn, for those who drive by
    for (float z : {2.4f, 3.1f, 1.8f, -1.8f})
      for (float x = -5; x < -1.9f; x += .5f) {
        const vec2 p = q.door + q.in * x + q.side * z;
        bool clear = true;
        for (float a : {-.6f, 0.f, .6f})
          for (float b : {-.6f, 0.f, .6f}) {
            const TownClass t = gTown.at(p.x + a, p.y + b);
            clear &= t == TC_GRASS || t == TC_YARD || t == TC_WOOD;
          }
        if (!clear) continue;
        prop(PR_FORSALE, {p.x, CURB, p.y}, atan2f(q.in.y, q.in.x), homeSold[id] ? 2 : 1);  // read by whoever comes along the street
        return;
      }
  }
  void homeBoard(int tag) {  // PR_FORSALE: what is written on it, on both sides
    for (float s : {-1.f, 1.f}) {
      MB m = on(mAt({0, 0, 0}, 0), {0, 0, 0}, {0, 0, s});
      m.st = S(0xf4f2ea, M_PLAIN, .5f);
      m.bbox({-.42f, .72f, .0f}, {.42f, 1.36f, .025f}, 0);
      m.st = S(0x9a2430, M_PLAIN, .5f);
      m.bbox({-.42f, 1.14f, .025f}, {.42f, 1.36f, .035f}, 0);
      shopName(m, "FOR SALE", 0, 0, 1.25f, .045f, .78f, .15f, 0xffffff, .05f);
      shopName(m, "THAMES & ELM", 1, 0, 1.02f, .035f, .76f, .12f, 0x24302c, .02f);
      shopName(m, "REALTY", 1, 0, .89f, .035f, .5f, .09f, 0x24302c, .02f);
      shopName(m, "FURNISHED - TOUR INSIDE", 0, 0, .78f, .035f, .78f, .06f, 0x9a2430, .02f);
      if (tag == 2) {
        m.st = S(0xd8a818, M_PLAIN, .5f);
        m.bbox({-.46f, .92f, .035f}, {.46f, 1.16f, .06f}, 0);
        shopName(m, "SOLD", 0, 0, 1.04f, .07f, .8f, .2f, 0x1c1c1e, .08f);
      }
    }
  }

  void homeTrim(int k) {
    MB m = mb();
    if (k == PR_SHEER) {
      for (int i = 0; i < 40; ++i) {
        m.st = S(i % 2 ? 0x8a7964 : 0xa0947e,M_CLOTH,.82f,.098f);
        m.box({i % 2 ? 0.f : -.033f,1.04f,(i-19.5f)*.085f},{.021f,1.055f,.044f});
      }
      return;
    }
    if (k == PR_SHOPDOOR) {  // a pane in a black frame, hung at +x
      m.st = S(0x242322,M_PLAIN,.46f);
      m.box({0,.32f,0},{.65f,.312f,.05f});
      m.box({0,2.2f,0},{.65f,.1f,.05f});
      for (float x : {-.6f,.6f}) m.box({x,1.38f,0},{.05f,.76f,.05f});
      m.st = S(0xb8a27c,M_METAL,.4f);
      m.cyl({-.56f,.93f,-.13f},{-.56f,.93f,.13f},.037f,.037f,8);
      MB g(&glass);
      g.st = S(0x485155,M_PANE,.1f,0,.17f);
      for (float s : {-1.f,1.f}) g.quad({-.55f*s,.62f,0},{.55f*s,.62f,0},{.55f*s,2.1f,0},{-.55f*s,2.1f,0});
      solidBox({-.66f,0,-.05f},{.66f,2.31f,.05f},SF_METAL);
      return;
    }
    const Finish leaf = S(0x303831,M_PLAIN,.47f);
    m.st = leaf;
    m.box({0,1.195f,0},{.626f,1.193f,.042f});
    solidBox({-.631f,0,-.046f},{.631f,2.39f,.046f},SF_WOOD,true);
    for (float d : {-1.f,1.f}) {
      for (float x : {-.271f,.271f})
        for (float y : {.51f,1.661f}) {
          float h = y < 1 ? .379f : .598f;
          m.st = S(0x191d19,M_PLAIN,.61f);
          m.box({x,y,d*.044f},{.217f,h,.006f});
          m.st = leaf;
          m.box({x,y,d*.051f},{.184f,h-.034f,.009f});
        }
      m.st = S(0xb49b60,M_METAL,.32f,.053f);
      m.box({.519f,1.038f,d*.052f},{.044f,.101f,.011f});
      m.ball({.519f,1.027f,d*.106f},{.044f,.044f,.054f},9,6);
    }
  }

  void sideFlight(MB m) {
    const Finish oak = S(0x925734, M_WOOD, .44f, .065f);
    const Finish ivory = S(0xeadabc, M_PLAIN, .52f, .083f);
    const Finish green = S(0x556959, M_PLAIN, .5f, .07f);
    m.st = green;
    m.bbox({-8.18f,0,1.86f}, {-2.15f,6.97f,2.01f});
    hold(m, {-8.18f,0,1.86f}, {-2.15f,6.97f,2.01f}, SF_WOOD, false);
    m.bbox({-8.24f,0,1.87f}, {-8.09f,6.97f,3.56f});
    hold(m, {-8.24f,0,1.87f}, {-8.09f,6.97f,3.56f}, SF_WOOD, false);
    m.bbox({-8.22f,2.53f,3.49f}, {-.63f,6.98f,3.54f});
    m.bbox({-6.64f,0,3.49f}, {-.63f,2.53f,3.54f});
    m.bbox({-8.22f,0,3.49f}, {-7.95f,2.53f,3.54f});
    m.st = S(0x53616a, M_PLAIN, .47f);
    m.box({-7.98f,1.34f,2.86f},{.048f,1.2f,.62f});
    m.st = ivory;
    for (float y : {.82f,1.88f}) m.box({-7.922f,y,2.86f},{.02f,.41f,.45f});
    m.st = S(0xffe4ac, M_PLAIN, .31f, .76f);
    m.box({-7.21f,2.86f,2.08f},{.14f,.17f,.08f});
    lights.push_back({xform(m.X,{-7.21f,2.8f,2.38f}), {1.6f,1.14f,.68f}, 3, {0,-1,0}, 0});
    m.box({-3.72f,4.26f,2.08f},{.14f,.17f,.08f});
    lights.push_back({xform(m.X,{-3.72f,4.2f,2.38f}), {1.7f,1.04f,.53f}, 3, {0,-1,0}, 0});
    m.st = ivory;
    for (float z : {2.038f,3.47f}) {
      strut(m,{-6.53f,.42f,z},{-1.756f,4.043f,z},.056f,.17f,true);
      strut(m,{-6.556f,1.361f,z},{-1.756f,4.987f,z},.065f,.053f,true);
    }
    m.st = oak;
    m.bbox({-8.11f,-.2f,2}, {-6.46f,.14f,3.78f});
    hold(m, {-8.11f,-.2f,2}, {-6.46f,.14f,3.78f}, SF_WOOD, false);
    for (int i = 0; i < 19; i++) {
      float x = -6.46f + .25f*i, y = .14f + (i+1)*.19f;
      m.st = ivory;
      m.bbox({x,0,2}, {x+.25f,y-.04f,3.53f});
      m.st = oak;
      m.bbox({x-.024f,y-.04f,2}, {x+.25f,y,3.53f});
    }
    const vec3 c = xform(m.X, {-4.085f,0,2.765f});
    solid(SOL_WEDGE, {c.x,0,c.z}, {2.375f,0,.775f}, 0, CURB, CURB+.22f, CURB+3.75f, SF_WOOD);
    m.st = oak;
    m.cyl({-6.63f,1.08f,2.12f}, {-1.68f,4.7f,2.12f}, .047f,.047f,9);
    for (int i = 0; i < 5; ++i) {
      float x = -6.47f + 1.17f*i;
      m.cyl({x,1.2f+i*.855f,2}, {x,1.2f+i*.855f,2.12f}, .023f,.023f,6);
    }
  }

  // Leather, rolled arms and a line of brass tacks on each face.
  void clubChair(MB m, int i) {
    m.X = m.X * mAt(RowHouse::chair(i), RowHouse::facing(i));
    const Finish hide = S(0x48241f, M_PLAIN, .27f, .021f), welt = S(0x301919, M_PLAIN, .45f, .025f);
    m.st = welt;
    for (float x : {-.35f,.35f})
      for (float z : {-.38f,.38f}) m.cyl({x,.01f,z}, {x,.19f,z}, .045f,.068f,7);
    m.st = hide;
    m.roundBox({-.024f,.242f,0}, {.46f,.13f,.5f}, .065f);
    m.roundBox({.091f,.397f,0}, {.344f,.088f,.345f}, .058f);
    m.roundBox({-.374f,.632f,0}, {.138f,.433f,.506f}, .106f);
    m.st = welt;
    m.cyl({.433f,.407f,-.291f}, {.433f,.407f,.291f}, .006f,.006f,6);
    for (int j = 0; j < 3; ++j)
      for (int k = 0; k < 4; ++k) {
        float y = .565f + j*.159f, z = (k-1.5f)*.166f + (j%2)*.062f;
        m.st = hide;
        m.ball({-.245f,y,z}, {.055f,.112f,.108f}, 8,4);
        m.st = welt;
        m.ball({-.202f,y+.054f,z-.057f}, {.013f,.013f,.013f}, 6,3);
      }
    for (float s : {-1.f,1.f}) {
      float z = s*.43f;
      m.st = hide;
      m.roundBox({.04f,.438f,z}, {.385f,.201f,.096f}, .066f);
      m.cyl({-.358f,.64f,z},{.402f,.64f,z}, .144f,.108f,16);
      m.ball({.401f,.64f,z}, {.061f,.108f,.108f},12,6);
      m.st = S(0xc7954f,M_METAL,.35f,.06f,.58f);
      for (int k = 0; k < 9; ++k) {
        float a = k*PI*.125f;
        m.ball({.444f,.64f+.082f*sinf(a),z+.082f*cosf(a)}, {.01f,.01f,.01f},6,3);
      }
      for (int k = 0; k < 7; ++k)
        m.ball({.428f,.34f+.049f*k,z+s*.039f}, {.01f,.01f,.01f},6,3);
    }
    hold(m, {-.5f,0,-.52f},{.43f,.64f,.52f}, SF_WOOD, false);
    hold(m, {-.5f,.62f,-.48f},{-.23f,1.05f,.48f}, SF_WOOD);
    MB shade(&glass);
    shade.X = m.X;
    shade.st = S(0x100d0b, M_PANE, .1f, 0, 1);
    shade.quadUV({-.88f,.035f,.9f},{.85f,.035f,.9f},{.85f,.035f,-.9f},{-.88f,.035f,-.9f},{-1,-1,1,1});
  }

  void studyLibrary(MB m) {
    m.X = m.X * mAt({-8.03f,0,-1.09f}, -PI/2);
    const Finish nut = S(0x452a20,M_WOOD,.44f,.036f), edge = S(0x543529,M_WOOD,.4f,.036f);
    Rng r(173);
    unsigned spine[] = {0x3e5142,0x394a59,0x72513f,0x6a3d31,0x463329,0x86755d,0x3a3330,0x602930};
    for (float x : {-1.98f,-.94f,.94f,1.98f}) {
      hold(m, {x-.52f,0,0},{x+.52f,2.83f,.414f}, SF_WOOD, false);
      m.st = S(0x694532,M_WOOD,.61f,.051f);
      m.box({x,1.4f,.047f},{.51f,1.4f,.048f});
      m.st = nut;
      m.box({x,.38f,.23f},{.52f,.38f,.21f});
      for (float s : {-1.f,1.f}) {
        m.st = nut;
        m.box({x+s*.232f,.4f,.448f},{.216f,.292f,.015f});
        m.box({x+s*.494f,1.79f,.231f},{.026f,1.02f,.184f});
        m.st = edge;
        m.box({x+s*.494f,1.79f,.424f},{.035f,1.02f,.013f});
        m.st = S(0xc49d57,M_METAL,.3f,.085f);
        m.ball({x+s*.056f,.55f,.485f},{.029f,.029f,.029f},7,4);
      }
      for (int j = 0; j <= 5; ++j) {
        float y = .78f+j*.389f;
        m.st = edge;
        m.box({x,y,.229f},{.519f,.021f,.216f});
        if (j == 5) break;
        float u = x-.449f, end = x+r.r(.32f,.46f);
        while (u < end-.082f) {
          float w = r.r(.035f,.058f), h = r.r(.253f,.306f), z = r.r(.343f,.392f);
          m.st = S(spine[r.i(8)],M_PLAIN,.56f,.055f);
          m.bbox({u,y+.02f,.11f},{u+w,y+h+.02f,z});
          m.st = S(0xb49765,M_PLAIN,.44f,.053f);
          m.box({u+w*.5f,y+h*.78f,z+.002f},{w*.41f,.009f,.003f});
          u += w+.004f;
        }
      }
      m.st = nut;
      m.box({x,2.796f,.243f},{.52f,.054f,.24f});
    }
    // A pendulum clock in the space between the bookcases.
    m.st = nut;
    m.box({0,1.79f,.149f},{.278f,.52f,.131f});
    m.box({0,1.29f,.166f},{.329f,.04f,.166f});
    m.cyl({0,2.06f,.079f},{0,2.06f,.284f},.323f,.323f,24);
    m.st = S(0x231815,M_PLAIN,.47f);
    m.box({0,1.545f,.283f},{.176f,.194f,.009f});
    m.st = S(0xc69955,M_METAL,.37f,.079f,.44f);
    m.cyl({0,1.447f,.3f},{0,1.74f,.3f},.01f,.01f,6);
    m.cyl({0,1.447f,.299f},{0,1.447f,.316f},.081f,.081f,16);
    m.cyl({0,2.06f,.282f},{0,2.06f,.307f},.279f,.279f,24);
    m.st = S(0xffedc9,M_PLAIN,.48f,.073f);
    m.cyl({0,2.06f,.309f},{0,2.06f,.313f},.249f,.249f,24);
    m.st = S(0x241914,M_PLAIN,.47f);
    romanHours(m, {0,2.06f,.316f},.24f);
    clockHands(m, {0,2.06f,.32f},.126f,.206f,.019f);
  }

  void studyRadio(MB m) {
    m.X = m.X * mTrans({-4.86f,0,-3.68f});
    hold(m, {-1.02f,0,-.3f},{1.02f,.82f,.31f}, SF_WOOD, false);
    const Finish oak = S(0x492c20,M_WOOD,.43f,.047f), brass = S(0xe2ba70,M_METAL,.38f,.094f,.51f);
    m.st = oak;
    m.roundBox({0,.46f,0},{1,.325f,.273f},.04f);
    for (float s : {-1.f,1.f}) {
      for (float d : {-1.f,1.f}) m.cyl({s*.89f,0,d*.195f},{s*.85f,.176f,d*.18f},.024f,.044f,8);
      m.box({s*.48f,.46f,.283f},{.462f,.283f,.017f});
      m.st = brass;
      m.box({s*.077f,.46f,.321f},{.009f,.093f,.01f});
      m.st = oak;
    }
    m.box({0,.805f,0},{1.026f,.029f,.31f});
    m.roundBox({0,1.074f,0},{.389f,.24f,.151f},.046f);
    m.st = S(0xdab988,M_CLOTH,.71f,.04f);
    m.box({0,1.153f,.153f},{.323f,.108f,.009f});
    m.st = oak;
    for (int k = -6; k <= 6; ++k) m.box({k*.047f,1.153f,.169f},{.006f,.108f,.009f});
    m.st = S(0x24190e,M_PLAIN,.46f);
    m.box({0,.936f,.153f},{.22f,.065f,.012f});
    m.st = S(0xffc063,M_GLOW,.36f,.36f);
    m.box({0,.937f,.168f},{.193f,.039f,.004f});
    m.st = S(0x371811,M_PLAIN,.39f);
    for (int k = -15; k <= 15; ++k) m.box({k*.012f,.965f,.174f},{.0015f,k%5 ? .008f : .017f,.002f});
    m.box({.037f,.937f,.175f},{.003f,.037f,.002f});
    for (float x : {-.289f,.289f}) {
      m.st = brass;
      m.cyl({x,.947f,.154f},{x,.947f,.193f},.046f,.049f,12);
      m.st = S(0x271c17,M_PLAIN,.36f);
      m.cyl({x,.947f,.191f},{x,.947f,.2f},.037f,.037f,12);
    }
    for (int i = 0; i < 3; ++i) {
      m.st = S(!i ? 0x223741 : i==1 ? 0x8c5724 : 0x632827,M_PLAIN,.48f,.051f);
      m.box({.693f,.861f+i*.055f,0},{.167f-i*.01f,.027f,.121f});
      m.st = S(0xeccfa6,M_PLAIN,.71f,.045f);
      m.box({.693f,.861f+i*.055f,.121f},{.153f-i*.01f,.019f,.003f});
    }
  }

  // A river in autumn, framed over the radio.
  static void studyPrint(MB m) {
    m.X = m.X * mTrans({-4.86f,2.041f,-3.962f});
    m.st = S(0x462817,M_WOOD,.33f,.041f);
    m.box({}, {1.016f,.58f,.041f});
    m.st = S(0xc3934b,M_METAL,.31f,.066f);
    m.box({0,0,.042f},{.979f,.543f,.006f});
    m.st = S(0xf4dbb5,M_PLAIN,.74f,.036f);
    m.box({0,0,.05f},{.968f,.531f,.004f});
    auto paint = [&](unsigned c, float x, float y, float z, float w, float h) {
      m.st = S(c,M_CLOTH,.94f,.066f);
      flatWall(m,x-w,x+w,y-h,y+h,z);
    };
    paint(0xa79479,0,.196f,.056f,.86f,.245f);
    paint(0x505957,0,-.241f,.056f,.86f,.2f);
    Rng r(19);
    for (int i = 0; i < 57; ++i) {
      float x = (i-28)*.0295f, h = r.r(.053f,.147f)+x*x*.214f;
      unsigned c = r.chance(.44f) ? 0x493e2d : r.chance(.5f) ? 0x6e5241 : 0x846248;
      paint(c,x,h*.5f-.058f,.058f+(i%3)*.001f,.016f,h*.5f);
      paint(c,x,-.06f-h*.29f,.058f+(i%3)*.001f,.016f,h*.29f);
    }
    for (int j = 0; j < 72; ++j)
      paint(r.chance(.6f) ? 0x60767a : 0x867768,r.r(-.77f,.77f),r.r(-.426f,-.093f),.063f,r.r(.013f,.082f),.003f);
    paint(0x332b2a,0,-.017f,.067f,.86f,.012f);
    for (float x : {-.45f,.45f}) paint(0x332b2a,x,-.059f,.068f,.021f,.055f);
    for (int i = 0; i <= 22; ++i) {
      float x = .04f*(i-11), y = .17f*(1-x*x*5.15f);
      paint(0x332b2a,x,y*.5f,.069f,.003f,y*.5f);
      paint(0x332b2a,x,y,.07f,.021f,.012f);
    }
  }

  void studyLamp(MB m) {
    m.X = m.X * mTrans({-4.43f,0,-.85f});
    hold(m,{-.37f,0,-.37f},{.37f,.65f,.37f},SF_WOOD,false);
    m.st = S(0x46291d,M_WOOD,.31f,.03f);
    m.cyl({0,.02f,0},{0,.088f,0},.285f,.21f,16);
    m.cyl({0,.088f,0},{0,.6f,0},.1f,.057f,12);
    m.cyl({0,.574f,0},{0,.651f,0},.38f,.408f,24);
    const Finish gold = S(0xc59857,M_METAL,.32f,.055f,.68f);
    m.st = gold;
    m.cyl({-.115f,.651f,0},{-.115f,.682f,0},.133f,.106f,16);
    m.cyl({-.115f,.68f,0},{-.115f,1.488f,0},.021f,.016f,9);
    m.ball({-.115f,1.506f,0},{.021f,.026f,.021f},8,5);
    m.st = S(0x2d5550,M_PLAIN,.22f,.044f);
    m.ball({-.115f,.843f,0},{.102f,.186f,.102f},12,8);
    m.st = S(0xffdfa0,M_PLAIN,.77f,.38f);
    m.cyl({-.115f,1.119f,0},{-.115f,1.454f,0},.269f,.177f,24);
    m.st = gold;
    m.cyl({-.115f,1.108f,0},{-.115f,1.124f,0},.27f,.27f,24,false);
    m.cyl({-.115f,1.45f,0},{-.115f,1.46f,0},.18f,.18f,24,false);
    m.cyl({.191f,.651f,0},{.191f,.699f,0},.081f,.11f,16);
    m.st = S(0x312a20,M_METAL,.35f);
    m.cyl({.191f,.699f,0},{.191f,.702f,0},.087f,.087f,16);
    lights.push_back({xform(m.X,{-.115f,1.089f,0}),{2.21f,1.32f,.64f},3.57f,{0,-1,0},0});
    lights.push_back({xform(m.X,{-.115f,2.21f,0}),{1.76f,1.03f,.51f},4.14f,{0,1,0},0});
  }

  static void studyRug(MB m) {
    m.X = m.X * mTrans({-4.15f,0,-.91f});
    const unsigned red = 0x532d2d, blue = 0x30333c, wheat = 0x8e7154, russet = 0x673b34;
    auto band = [&](float h, float r, unsigned c) {
      m.st = S(c,M_CLOTH,.98f,.018f);
      m.quad({-r,h,r},{r,h,r},{r,h,-r},{-r,h,-r});
    };
    band(.006f,2.25f,blue);
    band(.007f,2.211f,wheat);
    band(.008f,2.199f,red);
    band(.009f,2.137f,blue);
    band(.01f,1.931f,russet);
    band(.011f,1.893f,wheat);
    band(.012f,1.88f,blue);
    band(.013f,1.835f,red);
    auto bud = [&](float x, float z, float y, float w, float h, unsigned c) {
      m.st = S(c,M_CLOTH,.99f,.019f);
      m.quad({x-w,y,z},{x,y,z+h},{x+w,y,z},{x,y,z-h});
    };
    Rng r(18);
    for (int i = -13; i <= 13; ++i)
      for (float s : {-2.033f,2.033f})
        for (int q : {0,1}) {
          float x = q ? s : i*.151f, z = q ? i*.151f : s;
          bud(x,z,.012f,.081f,.09f,i%2 ? russet : 0x5b5045);
          bud(x,z,.013f,.041f,.041f,i%2 ? wheat : red);
          bud(x,z,.014f,.021f,.021f,blue);
        }
    for (int j = -10; j <= 10; ++j)
      for (int i = -9; i <= 9; ++i) {
        float x = .18f*i + (j%2)*.09f, z = .169f*j;
        unsigned c = r.chance(.56f) ? 0x3d3740 : 0x44292b;
        bud(x,z,.015f,.093f,.117f,c);
        bud(x,z,.016f,.069f,.09f,russet);
        bud(x,z,.017f,.042f,.064f,(i+j)%2 ? blue : 0x564a43);
        bud(x,z,.018f,.021f,.028f,r.chance(.6f) ? wheat : red);
      }
    for (int i = 0; i < 4; i++) {
      float w = .83f-i*.185f;
      bud(0,0,.019f+.002f*i,w,w*1.16f,i%2 ? russet : blue);
      for (int j = 0; j < 32; j++) {
        float a = j*PI/16, u = cosf(a), v = sinf(a), l = w/(fabsf(u)+fabsf(v));
        bud(u*l,v*l*1.16f,.02f+.002f*i,.049f,.056f,i%2 ? blue : wheat);
      }
    }
  }

  void upperFloor(MB m) {
    m.X = m.X * mTrans({0,RowHouse::floor,0});
    const mat4 room = m.X;
    const Finish oak = S(0x45291f,M_WOOD,.38f,.029f), wall = S(0x41574f,M_PLAIN,.72f,.044f);
    const Finish cornice = S(0xe9d8b3,M_PLAIN,.61f,.05f);
    auto panel = [&](float x, float z, float yaw, float w) {
      m.X = room * mAt({x,0,z},yaw);
      m.st = wall;
      m.box({0,2,0},{w,1.21f,.028f});
      m.st = oak;
      m.box({0,.441f,.021f},{w,.44f,.028f});
      m.box({0,.081f,.056f},{w,.08f,.022f});
      m.box({0,.878f,.04f},{w,.027f,.049f});
      int n = (int)ceilf(w*2.1f);
      for (int i = 1; i < n; i++)
        m.box({w*(2.f*i/n-1),.477f,.057f},{.033f,.38f,.017f});
      m.st = cornice;
      m.box({0,3.135f,0},{w,.076f,.083f});
      m.box({0,3.17f,0},{w,.041f,.138f});
      m.box({0,3.051f,0},{w,.013f,.065f});
    };
    panel(-8.076f,-1.09f,-PI/2,2.95f);
    panel(-4.425f,-4.04f,0,3.655f);
    panel(-5.115f,1.86f,PI,2.965f);
    panel(-.77f,-3.26f,PI/2,.78f);
    panel(-.77f,2.34f,PI/2,1.16f);
    m.X = room;
    m.st = oak;
    m.box({-.785f,.294f,-.65f},{.042f,.294f,1.84f});
    m.st = cornice;
    for (float z : {-2.46f,1.16f}) m.box({-.79f,1.611f,z},{.056f,1.1f,.106f});
    m.box({-.79f,2.765f,-.65f},{.056f,.08f,1.95f});
    m.st = wall;
    m.box({-.785f,3.025f,-.65f},{.027f,.181f,1.85f});
    m.st = S(0xb68649,M_METAL,.31f,.056f,.53f);
    m.cyl({-.96f,2.945f,-3.26f},{-.96f,2.945f,1.96f},.024f,.024f,9);
    for (float s : {-1.f,1.f}) {
      for (int j = 0; j < 12; ++j) {
        float z = -.65f + s*(1.58f+j*.072f);
        m.st = S(j%2 ? 0x543833 : 0x3e2d2a,M_CLOTH,.78f,.06f);
        m.cyl({j%2 ? -.966f : -.916f,.049f,z},{-.956f,2.946f,z},.066f,.05f,8);
      }
    }
    // Leave the east wall clear where the hall meets the head of the stair.
    m.st = oak;
    m.box({-2.139f,1.12f,1.924f},{.046f,1.12f,.122f});
    m.box({-1.459f,2.285f,1.924f},{.717f,.055f,.122f});
    m.st = wall;
    m.box({-1.459f,2.775f,1.924f},{.717f,.432f,.074f});
    hold(m,{-2.15f,2.24f,1.85f},{-.76f,3.2f,2},SF_WOOD);
    studyLibrary(m);
    studyPrint(m);
    studyRadio(m);
    studyRug(m);
    for (int i : {0,1}) clubChair(m,i);
    studyLamp(m);
    for (float x : {-6.56f,-3.16f}) {
      m.st = S(0xb38547,M_METAL,.35f,.054f,.44f);
      m.box({x,1.88f,-3.997f},{.064f,.177f,.033f});
      m.cyl({x,1.81f,-4},{x,1.81f,-3.764f},.017f,.017f,7);
      m.cyl({x,1.81f,-3.764f},{x,2.051f,-3.764f},.024f,.039f,7);
      m.st = S(0xffdfad,M_GLOW,.43f,.38f);
      m.cyl({x,1.984f,-3.764f},{x,2.227f,-3.764f},.145f,.093f,14);
      lights.push_back({xform(m.X,{x,2,-3.69f}),{1.85f,1.09f,.56f},2.94f,{0,-1,0},0});
    }
  }
