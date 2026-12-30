// ============================================================================
//  11b'. REPAIR GARAGES
//     Real garages of a city pack that work as in life: things of type
//     "garage" in tools/cities/<name>.json, built by kit_garage.inc. In opening
//     hours the doors are up; a customer drives into a free bay, pays by the
//     damage and leaves with a sound car. They are honest people: a stolen car
//     is turned away, and nothing else is on offer.
//     Every other garage stays a shop with "a" on its door, see shopping.h.
// ============================================================================
struct Garages {
  std::vector<std::vector<float>> up;  // how far each door is open, 0..1
  int at = -1;                         // where a car is being seen to
  uint32_t gen = 0, done = 0;          // which one; the last that was
  long due = 0;                        // paid when the work is done
  float t = 0, look = 0;
  float shedLook = 0;
  std::vector<float> shedUp;  // the one of the bandshell: only its door, nobody works there
  int struck = 0;
  static constexpr float WORK = 6;  // seconds

  static bool open(const Kit::Garage &g) { return g.days >> Env::weekday(gEnv.day) & 1 && gEnv.hour >= g.from && gEnv.hour < g.to; }
  static std::string clock(int h) { return std::to_string((h + 11) % 12 + 1) + (h % 24 < 12 ? " AM" : " PM"); }
  static std::string hours(const Kit::Garage &g) { return (g.days == 62 ? "Monday to Friday, " : g.days == 126 ? "Monday to Saturday, " : "") + clock(g.from) + " to " + clock(g.to); }
  // Ontario, 2026: an hour in the shop is 120 dollars; parts and the glass, lamps, doors and wheels that are gone; 13 percent tax. No charge for a look.
  static long price(const Vehicle &c) {
    int gone = 0;
    for (uint32_t b = c.broken; b; b &= b - 1) gone++;
    const float bad = 1 - clampf(c.health, 0, 1), net = 60 + bad * (6 * 120 + 650) + std::min(gone, 8) * 85.f;
    return (long)roundf(net * 1.13f / 5) * 5;
  }
  static bool hurt(const Vehicle &c) { return c.health < .98f || c.dent >= 0 || c.broken; }
  static vec3 in(const Kit::Garage &g, const Kit::Garage::Bay &b, vec3 p) { return qrot(qaxis({0, 1, 0}, b.yaw), p - g.at(b.mid)); }  // x: out of the door

  // Out of hours a door stays up while he is in there or under it, while his car is, and while any car stands in the doorway.
  static bool held(const Kit::Garage &g, const Kit::Garage::Bay &b, bool up_) {
    const vec3 l = in(g, b, hero.p);
    if (l.x < (up_ ? 3 : -.2f) && l.x > -b.deep - 1 && fabsf(l.z) < b.w * .5f + .4f && fabsf(l.y) < 4) return true;
    const vec3 out = yawDir(b.yaw), side{-out.z, 0, out.x};
    for (auto &c : cars.v) {
      if (!c.on) continue;
      const vec3 q = in(g, b, c.p), h = c.s().half;
      const float x = fabsf(dot(c.fwd(), out)) * h.x + fabsf(dot(c.right(), out)) * h.z, z = fabsf(dot(c.fwd(), side)) * h.x + fabsf(dot(c.right(), side)) * h.z;
      if (fabsf(q.y) > 4 || fabsf(q.z) > b.w * .5f + z || q.x - x > .3f || q.x < -b.deep - 1) continue;
      if (q.x + x > -.3f || c.his) return true;
    }
    return false;
  }
  void doors(const Kit::Garage &g, std::vector<float> &u, float dt) {
    const bool day = open(g);
    look -= dt;
    for (size_t i = 0; i < g.bay.size(); i++) {
      const auto &b = g.bay[i];
      const bool want = day || held(g, b, u[i] > .5f);
      if (want != (u[i] > .5f) && len(flat(hero.p - g.p)) < 60 && (u[i] == 0 || u[i] == 1)) snd.play(SX_SHUTTER, .35f, 0, .9f);
      u[i] = clampf(u[i] + (want ? dt : -dt) / 1.6f, 0, 1);
    }
    if (look > 0) return;
    look = .25f;
    for (size_t i = 0; i < g.bay.size(); i++) {  // the leaf holds as a wall does while it is down: kit_garage.inc puts it there with its middle at the sill
      const vec3 m = g.at(g.bay[i].mid);
      W.near(m.x, m.z, 1, [&](int k, const Solid &s) {
        if (fabsf(s.cx - m.x) + fabsf(s.cz - m.z) > .02f || s.surf != SF_METAL) return false;
        Solid &q = W.sol[k];
        const bool away = q.y0 > 5e3f, free = u[i] > .6f;
        if (free != away) q.y0 += free ? 1e4f : -1e4f, q.ya += free ? 1e4f : -1e4f, q.yb += free ? 1e4f : -1e4f;
        return true;
      });
    }
  }
  bool busy() const { return at >= 0; }
  void step(float dt) {
    if (!gTown.on) return;
    if (const Kit::Garage *s = Kit::shed(); s && len2(flat(hero.p - s->p)) < 150 * 150 && !gWrecks.of(Kit::shedHouse).down) {
      if (shedUp.empty()) shedUp.push_back(open(*s) ? 1.f : 0.f);
      std::swap(look, shedLook), doors(*s, shedUp, dt), std::swap(look, shedLook);
    }
    const auto &all = Kit::garages();
    if (up.size() != all.size()) {
      up.clear();
      for (auto &g : all) up.push_back(std::vector<float>(g.bay.size(), open(g) ? 1.f : 0.f));
    }
    for (size_t i = 0; i < all.size(); i++) {
      if (len2(flat(all[i].p - hero.p)) > 250 * 250) {
        for (size_t k = 0; k < up[i].size(); k++) up[i][k] = open(all[i]) || held(all[i], all[i].bay[k], true);
        continue;
      }
      doors(all[i], up[i], dt);
      if (at < 0 && hero.hp > 0) serve((int)i);
    }
    if (at >= 0) work(dt);
  }
  void serve(int i) {
    const Kit::Garage &g = Kit::garages()[i];
    const std::string name = g.k->get("map");
    const Kit::Garage::Bay *b = nullptr;
    float near_ = 1e9f;
    for (size_t k = 0; k < g.bay.size(); k++)
      if (const float d = len(flat(g.at(g.bay[k].mid) - hero.p)); !g.bay[k].lift && d < near_) near_ = d, b = &g.bay[k];
    if (!b || near_ > 14 || fabsf(hero.p.y - g.p.y) > 3) {
      if (near_ > 25) done = 0;
      return;
    }
    Vehicle *c = hero.veh >= 0 && hero.mode == PM_CAR ? &cars.v[hero.veh] : nullptr;
    const auto say = [&](const std::string &s) {
      if (gDash.tipT <= 0 || gDash.tip.compare(0, 7, "That is")) gDash.hint(s, .2f);  // what it costs and what he has stays up for a while
    };
    if (!open(g)) return say(name + " is closed. Open " + hours(g) + ".");
    if (!c || c->s().cls != VC_CAR) {
      if (near_ < 5) say(name + ": drive in with your car and it gets fixed.");
      return;
    }
    const vec3 l = in(g, *b, c->p);
    const bool inside = l.x < .4f && l.x > -b->deep - .5f && fabsf(l.z) < b->w * .5f, big = c->s().half.x > b->deep * .5f - .1f || c->s().half.z * 2 > b->w - .3f, wait = l.x > 0 && l.x < 9 && fabsf(l.z) < 3;
    if (hero.heat > 0) return say(name + ": sorry, not with the police behind you.");
    // Only what he has bought: whatever else he drives was somebody's, also under new paint. Nothing of the police.
    if (c->wails() || !missions.his(*c)) return say(name + ": sorry, we only work on a customer's own car.");
    if (c->wrecked) return say(name + ": sorry, that one is past repair.");
    if (c->fireT > 0 || c->burn > 0) return say(name + ": sorry, not while it is on fire. Please get out!");
    if (!hurt(*c)) return c->gen == done ? void() : say(name + ": nothing to fix on that one. No charge.");
    if (big && !wait) return say(name + ": too long for the bay. Stop right before the open door.");
    if (!big && !inside) return say(name + ": drive into the open bay.");
    if (len(c->v) > 1) return;
    const long d = price(*c);
    say("E: repair the car, $" + commas(d) + " with tax  (" + name + ")");
    if (!gKeys.act) return;
    gKeys.act = false;
    if (hero.cash < d) return void(places.spend(d));  // says what he lacks
    at = i, due = d, gen = c->gen, t = 0, struck = 0;
  }
  void work(float dt) {
    Vehicle *c = hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
    const Kit::Garage &g = Kit::garages()[at];
    t += dt;
    if (!c || c->gen != gen || hero.hp <= 0 || hero.busted || c->fireT > 0) return void(at = -1);  // nothing done, nothing paid
    c->v = c->w = {0, 0, 0};
    c->in = VehCtl(), c->in.brk = 1;
    if (const int k = (int)((t - 1.2f) / .55f); t > 1.2f && k != struck && t < WORK - 1.4f) struck = k, snd.play(k % 3 ? SX_CLANK : SX_HAMMER, .4f, 0, .9f + .1f * (k % 4)), k % 3 ? (void)0 : fx.sparks(c->at({(k & 1 ? 1.f : -1.f) * c->s().half.x, .35f, c->s().half.z}), {0, 1, 0}, 6);
    gDash.hint(std::string(g.k->get("map")) + ": working on it.", .2f);
    if (t > WORK * .6f && due) {
      if (!places.spend(due)) return void(at = -1);
      Places::mend(*c), due = 0;
    }
    if (t < WORK) return;
    snd.play(SX_BELL, .5f);
    gDash.say("READY TO GO", std::string(g.k->get("map")) + ": all fixed. Drive safely.", 0x6ab0ff, 3);
    done = gen, at = -1;
  }

  GpuMesh leaf;  // one garage door, 1 x 1 m
  void draw(const View &v) {
    if (!gTown.on) return;
    const auto &all = Kit::garages();
    const Kit::Garage *shed = shedUp.empty() ? nullptr : Kit::shed();
    for (size_t i = 0; i <= all.size(); i++) {
      if (i == all.size() ? !shed || gWrecks.of(Kit::shedHouse).down : i >= up.size()) continue;
      const Kit::Garage &g = i == all.size() ? *shed : all[i];
      const std::vector<float> &u_ = i == all.size() ? shedUp : up[i];
      if (len2(flat(g.p - v.eye)) > 400 * 400) continue;
      if (!leaf.n) {
        Mesh m;
        MB b(&m);
        b.st = S(0xdcdad2, M_PLAIN, .6f);
        b.box({0, .5f, 0}, {.03f, .5f, .5f});
        b.st = S(0x20282c, M_PLAIN, .1f);
        for (float s : {-1.f, 1.f})
          for (int r = 1; r < 5; r++)
            for (int k = 0; k < 4; k++) b.box({s * .032f, .1f + r * .2f, -.375f + k * .25f}, {.003f, .075f, .105f});
        leaf.upload(m);
      }
      for (size_t k = 0; k < g.bay.size(); k++) {
        const auto &b = g.bay[k];
        const mat4 X = mTrans(g.at(b.mid)) * mYaw(b.yaw);
        const float u = smooth(0, 1, u_[k]), h = b.h * (1 - u);
        if (h > .02f) {
          mat4 Q;
          Q.m[5] = h, Q.m[10] = b.w;
          R.inst(&leaf, X * mTrans({-.12f, u * b.h, 0}) * Q);
        }
        if (u_[k] > .3f && len2(flat(g.p - v.eye)) < 90 * 90) R.light(xform(X, {-std::min(b.deep * .5f, 3.2f), b.h - .15f, 0}), vec3{1, .98f, .92f} * (1.4f * u_[k]), 6);
      }
    }
  }
};
static Garages garages;
