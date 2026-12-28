  // Part of Life. Only the public near the player take places in the crowd.
  enum { CUSTOMER = 1, DINER, SERVER, CLERK, GUARD };
  const Mall *visiting = nullptr;
  float quietUntil = 0, guardUntil = 0;
  int mallTime = -1;
  bool staffPass = false;

  void mallCrowd(bool fresh) {
    auto a = W.mallAt(me);
    if (!a)
      for (auto w : W.arcades)
        for (auto &gate : w->gates)
          if (len(gate.p - me) < 19) a = w;
    if (!a && !visiting) return;
    int minute = gEnv.day * 1440 + int(gEnv.hour * 60);
    bool jump = abs(mallTime - minute) > 30;
    mallTime = minute;
    fresh |= jump;
    if (fresh || (a && a->mall != visiting)) quietUntil = guardUntil = 0;
    bool now = fresh || (a && a->mall != visiting);
    visiting = a ? a->mall : nullptr;
    int seats = 0, guards = 0, workers = 0, shoppers = 0;
    bool open = visiting && visiting->open(), walking = visiting && (open || visiting->open(Mall::HALL));
    for (Npc &n : folk()) {
      if (!n.on || !n.mall) continue;
      float d = len(n.p - me);
      int i = (int)(&n - npc);
      if (jump || d > 75 || (!a && !upset(n)) || (d > 45 && !seen(n.p))) {
        drop(i);
        continue;
      }
      if (!a) {
        n.mall = 0;
        continue;
      }
      if (n.mode == M_FLEE || n.dread > 0 || n.mode == M_COWER) quietUntil = gTime + 22;
      if (n.mall == GUARD) guards++;
      else if ((!walking || (!open && n.mall != CUSTOMER)) && up(n) && !upset(n)) {
        if (!seen(n.p)) {
          drop(i);
          continue;
        }
        if (n.mode == M_SIT) unseat(n);
        n.mall = CUSTOMER;
        n.mode = M_WALK;
        n.hold = HD_NONE;
        n.stopT = 0;
        n.depart = true;
      } else if (n.mode == M_SIT) seats++;
      else if (n.mall == CLERK || n.mall == SERVER) workers++;
      else shoppers++;
    }
    if (!a || fabsf(me.y - a->o.y) > 3.2f) return;
    const Mall &p = *visiting;
    int room = NPC_N - 6 - tally();
    auto add = [&](vec3 pt, float yaw, int role, int mode, int act, int seat = -1) {
      if (room <= 0 || len(pt - me) < 1.25f || len(pt - me) > 44 || crowded(pt, .8f)) return false;
      if ((role == CUSTOMER && p.privateArea(pt)) || (!now && seen(pt))) return false;
      if (seat < 0 && (a->hops[a->cell(pt)] < 0 || blocked(pt, .27f))) return false;
      int i = settle(pt, yaw, mode, act);
      if (i < 0) return false;
      room--;
      Npc &n = npc[i];
      n.gy = a->o.y;
      n.mall = role, n.seatProp = seat, n.link = -1;
      n.want = r.r(.9f, 1.48f);
      n.stopT = r.r(3, 15);
      if (mode == M_ACT) n.fuss = r.r(5, 15);
      n.look.hold = 0;
      if (role == CUSTOMER) {
        if (open && r.chance(.55f)) {
          n.look.bag = 2;
          n.look.bagC = rgb(r.chance(.5f) ? 0xc6643f : 0x2c738d);
        } else if (r.chance(.3f)) n.look.hold = 2;
      } else if (role == DINER) {
        n.look.bag = 0;
        n.b = -2;
        n.fuss = r.r(38, 130);
      } else {
        Look &l = n.look;
        bool guard = role == GUARD, food = role == SERVER;
        l.topT = 0, l.shirt = true, l.bag = 0, l.pat = 0, l.hatT = food ? 2 : 0;
        l.wear = guard ? WR_BADGE | WR_PATCH | WR_POUCH : food ? WR_APRON : 0;
        l.glasses = 0, l.phones = l.skirt = l.stripes = false;
        l.hat = l.top = rgb(guard ? 0x91b6ca : food ? (i % 2 ? 0x9c3038 : 0x28413a) : 0x332f35);
        l.pants = rgb(0x22242b);
        l.top2 = rgb(0xf1eade);
        n.guts = guard ? .72f : r.f();
      }
      return true;
    };
    if (!guards && gTime >= quietUntil) {
      vec3 desk = p.world(p.desk);
      for (int j = 0; j < 36; j++) {
        vec3 spot = (open && j < 5 && len(desk - me) < 30) ? desk + yawDir(r.r(0, TAU)) * 3 :
                     vec3{me.x, a->o.y, me.z} + yawDir(r.r(0, TAU)) * r.r(7, 23);
        if (!open && a->routes(true)[a->cell(spot)] < 0) continue;
        if (!walking && j < 22 && !W.clear(spot + vec3{0, 1.6f, 0}, me + vec3{0, 1, 0})) continue;
        if (add(spot, toYaw(me - spot), GUARD, M_WALK, AC_NONE)) break;
      }
    }
    if (!walking || quietUntil > gTime || room <= 0) return;
    bool lunch = (gEnv.hour > 11.3f && gEnv.hour < 14.4f) || (gEnv.hour > 16 && gEnv.hour < 19);
    if (open) {
      if (seats < (lunch ? 33 : 18)) {
        W.near(me.x, me.z, 36, [&](int, const Solid &s) {
          if (s.prop < 0 || W.props[s.prop].kind != PR_DINING) return false;
          auto &q = W.props[s.prop];
          if (q.broken || fabsf(q.p.y - a->o.y) > .3f) return false;
          for (int dir : {1, -1}) {
            if (seats >= (lunch ? 33 : 18) || !r.chance(lunch ? .56f : .29f)) continue;
            float yaw = q.yaw + dir * PI / 2;
            vec3 pt = q.p - yawDir(yaw) * .65f + vec3{0, .475f, 0};
            if (add(pt, yaw, DINER, M_SIT, r.chance(.82f) ? AC_BUY : AC_PAPER, s.prop)) seats++;
          }
          return seats >= (lunch ? 33 : 18) || room <= 0;
        });
      }
      vec3 desk = p.world(p.desk);
      if (add(desk, p.yaw + PI * .75f, CLERK, M_STAND, AC_CHAT)) workers++;
      // Staff nearby counters first, before using up the last few places.
      std::vector<std::pair<float, int>> shops;
      for (int i = 0; i < (int)p.bays.size(); i++) {
        auto &b = p.bays[i];
        vec3 delta = p.world((b.a + b.b) * .5f) - me;
        if (dot(delta, delta) < 1600 && (b.store.trade | 32) != 'v') shops.emplace_back(dot(delta, delta), i);
      }
      std::sort(shops.begin(), shops.end());
      for (auto shop : shops) {
        if (workers >= 16 || room <= 0) break;
        auto &b = p.bays[shop.second];
        vec3 l = p.world(b.a), u = p.world(b.b) - l, c = l + u * .5f;
        vec3 v = side(norm(u));
        char k = b.store.trade | 32;
        bool food = k == 'r' || k == 'y';
        float depth = p.till(b);
        if (food || depth > 0) {
          vec3 pt = food ? c - v * 1.55f : c - v * (depth + .96f);
          if (food && len(u) > 3.9f) pt -= norm(u) * (len(u) * .26f - .37f);
          if (add(pt, toYaw(v), food ? SERVER : CLERK, M_STAND, food ? AC_VEND : AC_CHAT)) workers++;
        }
        if (shoppers < 11 && r.chance(.6f) && add(c + v * 1.33f, toYaw(-v), CUSTOMER, M_ACT, food ? AC_BUY : AC_SHOP)) {
          shoppers++;
        }
      }
    }
    int want = open ? (seats > 15 ? 16 : 27) : 7;
    for (int j = 0; room > 0 && shoppers < want && j < (now ? 260 : 34); j++) {
      vec3 pt = vec3{me.x, a->o.y, me.z} + yawDir(r.r(0, TAU)) * r.r(3, 43);
      vec3 along = yawDir(r.r(0, TAU));
      if (j % 3 && !p.halls.empty()) {
        auto &line = p.halls[r.i((int)p.halls.size())];
        vec3 start = p.world(line.a), ab = p.world(line.b) - start;
        along = norm(ab) * (r.chance(.5f) ? 1.f : -1.f);
        pt = start + ab * sat(dot(pt - start, ab) / dot(ab, ab)) + side(along) * r.r(-2, 2);
      } else if (!open) continue;
      if (add(pt, toYaw(along), CUSTOMER, M_WALK, AC_NONE)) shoppers++;
    }
  }

  float mallMove(Npc &n) {
    auto a = W.mallAt(n.p);
    bool run = n.mode == M_FLEE, leave = n.depart || run;
    if (!a) {
      n.mall = 0, n.depart = false;
      n.goal = n.p + n.dir * 5;
      n.link = net.find(n.p, 40);
      return run ? 4 : n.want;
    }
    if (leave) {
      if (n.think <= .02f) n.goal = a->escape(n.p, !a->mall->open(Mall::HALL));
      return run ? (n.limp > 0 ? 2.3f : 4.2f) : n.want;
    }
    if (n.mall == GUARD && guardUntil > gTime) {
      n.goal = n.eye;
      return len(flat(n.goal - n.p)) < 2.6f ? 0 : 2.8f;
    }
    if (n.t > n.stopT && n.mall != GUARD) {
      n.mode = M_ACT, n.act = r.chance(.3f) ? AC_TEXT : AC_SHOP;
      n.face = n.yaw + r.r(-1.8f, 1.8f);
      n.fuss = r.r(1.5f, 5);
      n.goal = n.p;
      n.t = 0;
      return 0;
    }
    if (len(flat(n.goal - n.p)) < .7f) n.goal = a->stroll(n.p, n.dir, r, !a->mall->open(), n.mall == CUSTOMER);
    return n.want;
  }
