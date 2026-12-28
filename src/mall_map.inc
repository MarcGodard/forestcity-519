  // The same slab and walls as the collision map. Keep the openings clear at this scale.
  void mallPlan(const Eye &e, float r, const MallPaths &floor) {
    const Mall &m = *floor.mall;
    auto aim = [&](vec3 p) { return e.to({p.x, p.z}); };
    auto at = [&](vec2 q) { return aim(m.at(q)); };
    auto fill = [&](std::vector<vec2> shape, unsigned colour) {
      for (vec2 d : {vec2{1, 0}, {-1, 0}, {0, 1}, {0, -1}})
        if (std::all_of(shape.begin(), shape.end(), [&](vec2 q) { return dot(q - e.mid, d) > r; })) return;
      inRound(std::move(shape), e.mid, r, Ink::C(colour));
    };
    auto line = [&](vec2 a, vec2 b, float width, unsigned colour) {
      float l = len(b - a);
      if (l < .1f) return;
      vec2 u = (b - a) * (1 / l), d = e.mid - a;
      float t = dot(d, u), side = dot(d, vec2{u.y, -u.x});
      float room = r * r - side * side;
      if (room <= 0) return;
      float lo = std::max(0.f, t - sqrtf(room)), hi = std::min(l, t + sqrtf(room));
      if (hi > lo) ink.line(a + u * lo, a + u * hi, width, Ink::C(colour));
    };
    for (auto &piece : floor.slab) {
      std::vector<vec2> q;
      for (vec2 v : piece) q.push_back(e.to(v));
      fill(std::move(q), 0xb0c4b8);
    }
    for (auto &l : m.halls) line(at(l.a), at(l.b), 5.7f * e.k, 0xece4c9);
    bool closed = !m.open();
    for (auto &shop : m.bays) {
      vec2 a = at(shop.a), b = at(shop.b), c = (a + b) * .5f;
      char k = shop.store.trade | 32;
      bool food = k == 'r' || k == 'y';
      if (len(shop.a - shop.left) > .1f)
        fill({a, b, at(shop.right), at(shop.left)}, k == 'v' || shop.store.display ? 0x394449 : food ? 0xad7357 : 0x517482);
      float w = len(b - a);
      if (len(c - e.mid) > r + w * .5f) continue;
      bool shut = shop.store.hours == Mall::SHOP ? closed : !m.open(shop.store.hours);
      if (shop.store.display || shut || k == 'v' || food) line(a, b, 1.6f, shut && k != 'v' && !shop.store.display ? 0xc45239 : 0x23373c);
      else {
        vec2 opening = norm(b - a) * (Mall::opening(w / e.k) * e.k);
        line(a, c - opening, 1.6f, 0x23373c);
        line(b, c + opening, 1.6f, 0x23373c);
      }
    }
    for (auto &wall : floor.partitions) line(e.to(wall.a), e.to(wall.b), 1.4f, 0x23373c);
    for (auto &g : m.galleries) {
      if (g.kind == Mall::Gallery::VOID_ROOM) continue;
      vec2 a = at(g.a), b = at(g.b);
      if (g.kind == Mall::Gallery::WELL) {
        if (m.rise) line(a, b, g.half * 2 * e.k, 0x667476);
        continue;
      }
      vec2 u = norm(b - a), v = vec2{u.y, -u.x} * (g.half * e.k);
      line(a, b, len(v) * 2, 0x29424a);
      for (int i = 1; i < 9; i++) {
        vec2 q = a + (b - a) * (i * .1f);
        line(q - v, q + v, 1, 0xf0e6c8);
      }
    }
    for (auto &stair : m.stairs) {
      vec2 a = at(stair.a), b = at(stair.b), d = norm(b - a), v = vec2{d.y, -d.x} * (1.4f * e.k);
      line(a, b, len(v) * 2, 0x29424a);
      for (int i = 1; i < 10; i++) {
        vec2 q = a + (b - a) * (i * .1f);
        line(q - v, q + v, 1, 0xf0e6c8);
      }
    }
    for (auto &gate : floor.gates) {
      vec2 a = aim(gate.p);
      if (len(a - e.mid) > r - 5) continue;
      bool shut = !gate.freight && !m.open(gate.hours);
      vec2 u = norm(aim(gate.p + gate.out) - a), v{u.y, -u.x};
      ink.disc(a.x, a.y, 5.8f, Ink::C(shut ? 0xc45239 : gate.freight ? 0xb67625 : 0x16724b), 1.3f, Ink::C(0x142d34));
      if (shut && gate.hours != Mall::HALL) ink.line(a - v * 3, a + v * 3, 2, Ink::C(0xffffff));
      else for (float s : {-1.f, 1.f}) ink.line(a - u * 1.5f + v * (s * 2.8f), a + u * 2, 1.7f, Ink::C(0xffffff));
    }
  }
