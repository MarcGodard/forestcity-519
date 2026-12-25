// OAK STREET: neighbours in one street through a year, seven chapters. The plan with all its lines is llm-wiki/tales/oak-street.md.
// What it needs beside the table of stories.h: snow that is shovelled lane by lane, a street without current (Renderer::outage), a dog (stray.h), a bench in the
// middle of a closed street, somebody who follows him through a house. All that lives in `now` and goes when the chapter ends.
namespace tale {
namespace oak {
enum { HALINA, TERRENCE, SAM, JOY, MARCEL, BETH, BABCIA };  // the last: Halina again, where she has moved to
static const Story &story();
static Run *run() { return stories.run_ && &stories.run_->story == &story() ? stories.run_ : nullptr; }

// ---- her house: one of those for sale, open and furnished. Its coordinates: x inwards from the front door, z to the right, y from the ground ----
static int houseNo() {
  static int n = -2;
  if (n == -2) {
    n = -1;
    for (size_t i = 0; i < Kit::homes().size(); i++)
      if (len(Kit::homes()[i].door - vec2{3108.7f, -56.2f}) < 3) n = (int)i;
  }
  return n;
}
static const Kit::Home *house() { return houseNo() < 0 ? nullptr : &Kit::homes()[houseNo()]; }
static vec3 in(float x, float z) {
  const Kit::Home *h = house();
  return h ? h->at(x, Kit::Home::fy(0) + .1f, z) : vec3{3104, 0, -58};
}
static float faces(vec3 from, vec3 to) { return atan2f(to.z - from.z, to.x - from.x); }
static const Kit::Home::Room *room(int kind) {
  const Kit::Home::Room *o = nullptr;
  if (house())
    for (auto &r : house()->room)
      if (r.kind == kind) o = &r;
  return o;
}
static vec3 inRoom(int kind, float v, float along = 0) {  // v from the wall to the hall, along: from the middle of the way in
  const Kit::Home::Room *r = room(kind);
  return r ? in(r->d + along, r->right() ? r->z0 + v : r->z1 - v) : in(1.5f, 0);
}
static void stand(Run &r, int who, vec3 p, float yaw, int pose = 0, float up = 0) {
  CastMember &a = missions.act[who];
  a.put(r.id(who), p, yaw), a.pose = pose;
  r.spot[who] = tale::at(p.x, p.z, yaw * 180 / PI), r.away[who] = false;
  if (up > 0) a.p.y += up, a.to = a.home = a.p;
}
static void him(vec3 p, float yaw) {
  player.toFoot(onLand(p), yaw);
  mcam.yaw = cam.yaw = yaw, mcam.pitch = .12f;
}
static void lookAt(int who, vec3 p) {
  CastMember &a = missions.act[who];
  if (a.on) a.face = faces(a.p, p);
}
// In the dark: f, and so many minutes later.
static Step cut(std::function<void(Run &)> f, int minutes = 0) {
  return until([=](Run &r, float) {
    if (r.still == 0 || (r.still == 1 && places.dipT < 0)) {
      r.still = 1;
      places.dip([=] {
        if (Run *q = run()) {
          if (minutes) clockOn(minutes);
          f(*q), q->still = 2;
        }
      });
    }
    return r.still == 2;
  });
}

// ---- snow on a drive, pushed off with a shovel: he holds E and walks ----
struct Drive {
  vec3 o;      // the middle of its edge to the street
  float yaw, L, W, deep;
  int nu = 0, nv = 0;
  std::vector<float> h, y;  // of cells of CELL m; the ground at their corners
  float all = 0;
  bool done = true;
  static constexpr float CELL = .3f;
  vec3 f() const { return yawDir(yaw); }
  vec3 s() const { return {-f().z, 0, f().x}; }
  vec3 mid() const { return o + f() * (L * .5f); }
  vec3 at(float u, float v) const { return o + f() * u + s() * v; }
  void fill() {
    nu = (int)roundf(L / CELL), nv = (int)roundf(W / CELL);
    h.assign((size_t)nu * nv, 0), y.assign((size_t)(nu + 1) * (nv + 1), 0);
    all = 0, done = false;
    for (int i = 0; i < nu; i++)
      for (int j = 0; j < nv; j++) all += h[i * nv + j] = deep * (!i || !j || i == nu - 1 || j == nv - 1 ? .12f + .8f * rag(i, j) : .86f + .24f * rag(i, j)) * (.8f + .22f * sinf(i * 1.7f + j * .9f) + .16f * sinf(j * 2.3f - i * .6f) + (deep > .3f ? .55f * sinf(i * 12.9f + j * 78.2f) * cosf(j * 4.1f) : 0.f));
    for (int i = 0; i <= nu; i++)
      for (int j = 0; j <= nv; j++) {
        const vec3 p = at(i * CELL, (j - nv * .5f) * CELL);
        y[i * (nv + 1) + j] = W_(p);
      }
  }
  static float rag(int i, int j) { const float q = sinf(i * 12.9898f + j * 78.233f) * 43758.5f; return q - floorf(q); }
  static float W_(vec3 p) { return ::W.ground(p.x, p.z, gTown.lift(p.x, p.z) + .8f).y; }
  float left() const {
    float q = 0;
    for (float a : h) q += a;
    return all > 0 ? q / all : 0;
  }
  float push(vec3 b, vec3 d, float dt) {  // the blade is at b and goes along d; how much it takes
    if (done) return 0;
    const vec3 e{-d.z, 0, d.x};
    float got = 0;
    for (int i = 0; i < nu; i++)
      for (int j = 0; j < nv; j++) {
        float &q = h[i * nv + j];
        if (q <= 0) continue;
        const vec3 w = at((i + .5f) * CELL, (j + .5f - nv * .5f) * CELL) - b;
        if (fabsf(w.x * d.x + w.z * d.z) > .24f || fabsf(w.x * e.x + w.z * e.z) > .43f) continue;
        const float n = q < .02f ? 0 : q * expf(-22 * dt);
        got += q - n, q = n;
      }
    if (left() < .09f) std::fill(h.begin(), h.end(), 0.f), done = true;
    return got;
  }
  void draw(MB &b) const {
    if (h.empty()) return;
    b.st = S(0x4c4c4e, M_PLAIN, .6f);
    for (int i = 0; i < nu; i++) {  // the asphalt that comes out
      const float a = i * CELL, e = a + CELL, w = nv * CELL * .5f;
      const auto g = [&](int k, int j) { return y[k * (nv + 1) + j] + .018f; };
      vec3 p = at(a, -w), q = at(a, w), r = at(e, w), t = at(e, -w);
      p.y = g(i, 0), q.y = g(i, nv), r.y = g(i + 1, nv), t.y = g(i + 1, 0);
      b.quad(p, q, r, t);
      if (cross(q - p, r - p).y < 0) b.quad(t, r, q, p);
    }
    const auto H = [&](int i, int j) {  // at a corner: what the cells round it have
      float q = 0;
      for (int a : {i - 1, i})
        for (int c : {j - 1, j}) q += a < 0 || c < 0 || a >= nu || c >= nv ? 0 : h[a * nv + c];
      return q * .25f;
    };
    b.st = S(0xe6eaf0, M_PLAIN, .92f);
    static std::vector<uint32_t> id;
    static std::vector<float> top;
    id.assign(y.size(), 0), top.assign(y.size(), 0);
    for (int i = 0; i <= nu; i++)
      for (int j = 0; j <= nv; j++) top[i * (nv + 1) + j] = H(i, j);
    const auto T = [&](int i, int j) { return top[std::max(0, std::min(nu, i)) * (nv + 1) + std::max(0, std::min(nv, j))]; };
    for (int i = 0; i <= nu; i++)
      for (int j = 0; j <= nv; j++) {
        vec3 p = at(i * CELL, (j - nv * .5f) * CELL);
        const float k = T(i, j);
        p.y = y[i * (nv + 1) + j] + k + (k > .012f ? .012f : 0);
        const vec3 n = norm(vec3{0, 2 * CELL, 0} - f() * (T(i + 1, j) - T(i - 1, j)) - s() * (T(i, j + 1) - T(i, j - 1)) + (f() * (rag(i, j) - .5f) + s() * (rag(j + 7, i) - .5f)) * .22f);
        id[i * (nv + 1) + j] = b.vert(p, n, {i * CELL, j * CELL});
      }
    for (int i = 0; i < nu; i++)
      for (int j = 0; j < nv; j++) {
        const int q = i * (nv + 1) + j;
        if (std::max({top[q], top[q + 1], top[q + nv + 1], top[q + nv + 2]}) < .012f) continue;
        const uint32_t A = id[q], B = id[q + 1], C = id[q + nv + 2], D = id[q + nv + 1];
        b.tri(A, C, B), b.tri(A, D, C), b.tri(A, B, C), b.tri(A, C, D);
      }
  }
};
static Drive drives[4] = {{{3105.0f, 0, -48.85f}, -15.6f * PI / 180, 7.5f, 2.7f, .17f}, {{3107.4f, 0, 6.8f}, 164.4f * PI / 180, 5.7f, 3.9f, .17f}, {{3133.2f, 0, 36.9f}, -15.6f * PI / 180, 4.0f, 3.0f, .17f}, {{3101.7f, 0, -48.0f}, -15.6f * PI / 180, 1.5f, 3.3f, .42f}};  // hers, Sam's, that of the young ones, and what the plough leaves before hers
static const char *const DRIVE[] = {"HALINA'S DRIVE", "SAM'S DRIVE", "THE YOUNG ONES", "WHAT THE PLOUGH LEFT"};

// ---- somebody or something that comes behind him: along the way he went, so it finds every door he found ----
struct Trail {
  std::vector<vec3> p;
  size_t k = 0;
  void lay(vec3 q) {
    if (p.empty() || len(p.back() - q) > .45f) p.push_back(q);
  }
  bool next(vec3 me, float keep, vec3 &to) {
    while (k < p.size() && len(flat(p[k] - me)) < .7f) k++;
    for (size_t i = p.size(); i-- > k;)  // he has turned round: the shorter way
      if (len(flat(p[i] - me)) < .8f) k = i;
    if (k >= p.size() || len(flat(p.back() - me)) < keep) return false;
    return to = p[k], true;
  }
  void clear() { p.clear(), k = 0; }
};

static Stray kevin;
static struct Now {
  bool shovel = false, push = false;
  float load = 0, t = 0, scrape = 0, dark = 0;
  int said = 0, sam = 0;       // sam: 0 not yet, 1 on his way, 2 there, 3 out of the car
  int candles = 0;             // how many burn in town
  bool gen = false, supper = false, party = false;
  Trail trail;
  int seat[4] = {-1, -1, -1, -1};
  int dog = 0, spooks = 0;     // dog: 0 none, 1 waits in the park, 2 flees, 3 eats, 4 comes along, 5 sits in the car, 6 is home, 7 went home by himself
  float fear = 0, barkT = 0, dogT = 0;
  int away = -1;
  bool lift = false;
  bool pot = false;  // the plant is out, at p
  vec3 potAt{0, 0, 0};
} now;
static std::vector<int> closed;  // lanes, while the street has its party
static int dug = 0, job = 0;     // which drives he has to do; job: he does them after the end of the story

// ---- chapter 1: three drives before the street wakes up ----
static int nearest() {
  int o = -1;
  float best = 1e9f;
  for (int k = 0; k < 4; k++)
    if (dug >> k & 1 && !drives[k].done)
      if (const float d = len(flat(drives[k].mid() - hero.p)); d < best) best = d, o = k;
  return o;
}
static void snowOn(int which) {
  dug = which;
  for (int k = 0; k < 4; k++)
    if (which >> k & 1) drives[k].fill();
}
static void clearCars() {  // nobody's car stands on a drive he has to do
  for (auto &c : cars.v)
    if (c.on && !c.mission && c.id != hero.veh && !c.his)
      for (int k = 0; k < 4; k++)
        if (dug >> k & 1 && len(flat(c.p - drives[k].mid())) < drives[k].L * .5f + 2 && (len(c.p - hero.p) > 25 || c.mode == VM_PARKED)) {
          cars.remove(c.id);
          break;
        }
}
static bool dig(float dt, const std::string &task) {  // true: all done
  const int k = nearest();
  now.push = false;
  if (k < 0) return true;
  for (int i = 0; i < 4; i++)
    if (dug >> i & 1 && !drives[i].done) gDash.blip(drives[i].mid(), 0xffd040, BI_GOAL, true);
  const Drive &d = drives[k];
  const float off = len(flat(d.mid() - hero.p));
  if (!task.empty()) gDash.task = task, gDash.goalOn = off > d.L * .5f + 3, gDash.goal = d.mid();
  if (off < d.L * .5f + 3) gDash.meter = 1 - d.left(), gDash.meterName = DRIVE[k];
  if (hero.mode != PM_FOOT) return false;
  if (off > d.L * .5f + 2) return false;
  if (Run *q = run()) q->asks = true;  // E is for the shovel, not for a door or a car
  if (!gKeys.held) return gDash.own("Hold E and walk: push the snow off"), now.load = 0, false;
  gDash.own("Hold E and walk");
  now.push = true;
  const vec3 f = yawDir(hero.yaw), b = hero.p + f * .95f;
  const float v = len(player.hv);
  float got = 0;
  if (v > .2f)
    for (int i = 0; i < 4; i++)
      if (dug >> i & 1) got += drives[i].push(b, f, dt);
  const float most = k == 3 ? 1.15f : 1.9f;
  if (v > most) player.hv = player.hv * (most / v);
  now.load = damp(now.load, sat(got * 1.6f), got > 0 ? 6.f : 1.2f, dt);
  if (got > 0 && (now.scrape -= dt) < 0) now.scrape = .55f, noiseAt(SX_SCRAPE, b, .22f, .62f + .1f * sinf(gTime * 7));
  if (drives[k].done) snd.play(SX_CHECKPOINT, .5f);
  return nearest() < 0;
}
static void samComes(Run &r, float dt) {
  static const vec3 WAY[] = {{3096, 0, -45}, {3104.5f, 0, -18}, {3109.3f, 0, -2.5f}}, IN[] = {{3109.6f, 0, 4.5f}, {3106.5f, 0, 7.1f}, {3103.7f, 0, 7.9f}};
  static size_t k = 0;
  if (now.sam == 0) {
    if (r.t < 62) return;
    const Car c{0, VK_HATCH, tale::at(3081.6f, -89, 72), 0x5a7486, 1, Cond()};
    missions.car[0] = Stories::spawn(c), k = 0, now.sam = 1;
    if (Vehicle *v = r.car(0)) v->driver = DR_RACER, v->engine = true, r.wheel(0, SAM);
    return;
  }
  Vehicle *v = r.car(0);
  if (now.sam == 3) return;
  if (!v || v->wrecked || (now.sam == 1 && (now.t += dt) > 40)) {  // his car is gone, or somebody stands in its way: he comes on foot
    if (v) v->driver = DR_NONE, v->in = VehCtl(), v->in.brk = 1, v->in.hand = true;
    stand(r, SAM, kerb(3111, 16).at(), PI), now.sam = 3;
    if (!drives[1].done) r.m.set("sam", 1);
    return r.say(SAM, drives[1].done ? "Oh, thank you. Thank whoever. Good night." : "I left the car round the corner. I'll fetch it tomorrow. Good night.");
  }
  const bool free = drives[1].done;
  const auto to = [&](const vec3 *w, size_t n, float pace) {
    if (k >= n) return true;
    const vec3 e = k + 1 < n ? norm(flat(w[k + 1] - w[k])) * 3 : vec3{};
    missions.drv[0].drive(*v, gTown.up(w[k]), e, pace, false, dt);
    if (len(flat(w[k] - v->p)) < (n == 3 && k == n - 1 ? 2.2f : 4.5f)) k++;
    return k >= n;
  };
  const auto stop = [&] { v->in = VehCtl(), v->in.brk = 1, v->in.hand = true; };
  if (now.sam == 1) {
    if (!to(WAY, 3, 7)) return;
    now.sam = 2, k = 0, now.t = 0;
    if (!free) r.m.set("sam", 1), r.say(SAM, "It's okay. The seat goes back. I've slept in worse. I've slept in Sarnia.");
  }
  if (now.sam == 2) {
    if (!free) return stop();
    if (!to(IN, 3, 3) && now.t < 14) return void(now.t += dt);
    stop();
    if (len(v->v) > .4f) return;
    v->driver = DR_NONE;
    const vec3 q = v->at({-.2f, 0, -v->s().half.z - .7f});
    stand(r, SAM, q + vec3{0, .4f, 0}, v->yaw());
    snd.play(SX_DOOR);
    lookAt(SAM, hero.p);
    r.say(SAM, r.m.get("sam") ? "Is that for me? I was nearly asleep. Thank you. Good night." : "Oh, thank you. Thank whoever. Good night.");
    now.sam = 3;
  }
}
static bool shovelling(Run &r, float dt) {
  if (!now.shovel) now.shovel = true;
  clearCars();
  const auto once = [&](int k, bool when, int who, const char *text) {
    if (when && !(now.said >> k & 1) && gDash.line.empty()) now.said |= 1 << k, r.say(who, text);
  };
  once(0, r.t > 7, TERRENCE, "I do my own. What is she charging you?");
  once(1, drives[0].done, HALINA, "Beautiful. Now I can fall over in comfort.");
  once(2, drives[2].done, JOY, "Marcel! Somebody's stealing our snow!");
  samComes(r, dt);
  return dig(dt, "Clear the three drives. Sam comes home any minute") && now.sam == 3;
}

// ---- chapter 3: Kevin ----
static vec3 kevinHome() { return kerb(3130, 26).at() + vec3{-1.1f, .3f, -.9f}; }
static bool lawn(vec3 &p) {
  const TownClass k = gTown.at(p.x, p.z);
  if (k != TC_GRASS && k != TC_PATH) return false;
  p = onLand({p.x, gTown.lift(p.x, p.z) + 1, p.z});
  return Life::openGround(p) && !Life::blocked(p, .5f);
}
static void follow(Run *r, float dt) {  // along with him, on foot or in his car
  const Vehicle *v = hero.riding() && hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
  const bool car = v && v->s().cls == VC_CAR && v->s().seats > 1;
  now.trail.lay(hero.p);
  if (now.dog == 5) {
    if (!car) {
      now.dog = 4, now.trail.clear();
      const Vehicle &c = cars.v[now.away];
      kevin.put(c.on ? c.at({-.3f, .4f, c.s().half.z + .8f}) : hero.p, hero.yaw), snd.play(SX_DOOR, .6f);
    }
    return;
  }
  const float sp = len(flat(hero.v));
  if ((len(flat(kevin.p - hero.p)) > 110 || (kevin.stuck > 3 && len(flat(kevin.p - hero.p)) > 8)) && sp < (car ? 1.5f : 7.5f))  // left behind, by bus, by car or by a fence: he comes round the corner, a little out of breath
    for (float a : {PI, 2.4f, -2.4f, 1.6f, -1.6f, .8f, -.8f, 0.f}) {
      vec3 p = hero.p + yawDir(hero.yaw + a) * 15;
      const TownClass k = gTown.at(p.x, p.z);
      p = onLand({p.x, hero.p.y + .8f, p.z});
      if (k == TC_WATER || k == TC_BANK || fabsf(p.y - hero.p.y) > 1.5f || Life::blocked(p, .5f)) continue;
      kevin.put(p, faces(p, hero.p)), now.trail.clear(), now.dogT = 0;
      break;
    }
  const float d = len(flat(kevin.p - hero.p));
  kevin.eyes = true, kevin.look = hero.p + vec3{0, 1.5f, 0};
  if (car && sp < 1.5f) {
    const vec3 door = onLand(v->at({-.3f, .5f, v->s().half.z + .6f}));
    vec3 on_;
    if (len(flat(door - kevin.p)) > 8 && now.trail.next(kevin.p, 5, on_)) kevin.go(on_, 6.5f, true);  // the way he went, not through the houses
    else kevin.go(door, 4.5f);
    now.dogT += dt;
    if (kevin.stuck > 2 || now.dogT > 10) kevin.put(door, v->yaw());
    if (len(flat(door - kevin.p)) < 1.1f) now.dog = 5, now.dogT = 0, now.away = v->id, kevin.bark(.5f), snd.play(SX_DOOR, .6f);
    return;
  }
  vec3 to;
  if (now.trail.next(kevin.p, 1.9f, to))
    kevin.go(to, clampf(sp * 1.12f + (d > 12 ? 6.f : d > 4 ? 1.6f : .2f), 1.3f, 6.8f), true);
  else if (d < 2.6f && sp < .5f)
    kevin.stay(kevin.v < .1f && (now.dogT += dt) > 1.2f);
  if (sp > .5f) now.dogT = 0;
  if (d > 45 && r) gDash.hint("Kevin cannot keep up. Stop for him, he likes cars", .3f);
}
static bool coax(Run &r, float dt) {  // in the park
  if (!now.dog) {
    kevin.put(tale::at(4212, 952).at(), PI), kevin.stay(true);
    now.dog = 1, now.barkT = 2, now.fear = 0, now.spooks = 0;
  }
  const float d = len(flat(kevin.p - hero.p)), sp = len(flat(hero.v));
  const bool wheels = hero.mode != PM_FOOT;
  kevin.eyes = d < 40, kevin.look = hero.p + vec3{0, 1.6f, 0};
  if (now.dog == 7) {  // he has had enough and goes home by himself
    kevin.go(kevin.p + norm(flat(kevin.p - hero.p)) * 20, 6);
    return (now.dogT += dt) > 5 || d > 70;
  }
  missions.noGoal(d > 60 ? "The park by the path under the trees. Listen for him" : now.dog >= 3 ? "Kevin likes the sausage" : "Go slowly, or he runs. Hold X, or a light touch on the stick");
  if (d > 60) gDash.goalOn = true, gDash.goal = tale::at(4180, 925).at(), gDash.blip(gDash.goal, 0xffd040, BI_GOAL, true);
  if (now.dog == 2) {
    if (kevin.there(1.5f) || (now.dogT += dt) > 9) kevin.stay(true), now.dog = 1, now.fear = .25f, now.barkT = 2.5f;
    return false;
  }
  if (now.dog == 1) {
    kevin.happyTo = d < 6 && now.fear < .3f ? .6f : .1f;
    if ((now.barkT -= dt) < 0) now.barkT = 3.5f + 2.5f * fabsf(sinf(gTime)), d > 5 ? kevin.bark(d > 30 ? 1.2f : .8f) : void();
    now.fear = clampf(now.fear + dt * (d < 26 && (wheels ? sp > .5f : sp > 2.3f) ? .55f + sp * .06f : -.22f), 0, 1);
    kevin.wantSit = now.fear < .45f;
    if (d < 26) gDash.meter = 1 - now.fear, gDash.meterName = "KEVIN STAYS";
    if (now.fear >= 1 && d < 26) {
      if (++now.spooks > 3) {
        r.m.set("himself", 1), now.dog = 7, now.dogT = 0;
        r.say(YOU, "Fine. Go home, then. ...Is he going home?");
        return false;
      }
      kevin.bark(1);
      const float away = faces(hero.p, kevin.p);
      vec3 best = kevin.p;
      for (float a : {0.f, .5f, -.5f, 1.f, -1.f, 1.5f, -1.5f, 2.2f}) {
        vec3 p = kevin.p + yawDir(away + a) * 34;
        if (lawn(p) && len(flat(p - tale::at(4205, 945).at())) < 75) { best = p; break; }
      }
      kevin.go(best, 6.2f), now.dog = 2, now.dogT = 0, kevin.happyTo = 0;
      gDash.hint(now.spooks == 1 ? "Too fast. He thinks it is a game" : "He is off again. Slower", 4);
      return false;
    }
    if (d < 2.6f && !wheels && r.ask("hold out the sausage")) now.dog = 3, now.dogT = 0, kevin.happyTo = 1, snd.play(SX_CATCH, .4f);
    return false;
  }
  if (now.dog == 3) {
    now.dogT += dt;
    if (d > 1.05f && now.dogT < 5)
      kevin.go(hero.p + norm(flat(kevin.p - hero.p)) * .7f, 1.3f);
    else {
      if (kevin.pace > 0) kevin.stay(false), now.dogT = 5;
      kevin.wantSniff = now.dogT > 5.2f && now.dogT < 7.5f;
      if (now.dogT > 8.3f) return kevin.bark(.6f), now.dog = 4, now.trail.clear(), true;
    }
  }
  return false;
}
static bool bringHome(Run &r, float dt) {
  if (r.m.get("himself")) return true;
  follow(&r, dt);
  const vec3 h = kerb(3130, 26).at();
  missions.goal(h + yawDir(PI) * 2.4f, now.dog == 5 ? "Drive Kevin home. He is no trouble, he only breathes" : "Take Kevin home. He follows, and he likes cars", 1.5f);
  if (!near2(h, hero.p, now.dog == 5 ? 14.f : 9.f, 5) || (now.dog == 5 && len(flat(hero.v)) > 2)) return false;
  if (now.dog != 5 && len(flat(kevin.p - hero.p)) > 25) return false;
  if (now.dog == 5) return gDash.hint("Let him out", .3f), false;
  kevin.go(kevinHome(), 5), now.dog = 6, kevin.happyTo = 1;
  return true;
}

// ---- chapter 4: the bench stands in the middle of the closed street, its left end to the barrier in the north, its right end to the food ----
static const vec3 BENCH{3131.0f, 0, 57};
static const float BENCH_YAW = (72 + 90) * PI / 180;  // the way they look, to the west: at their left hand is the south
static vec3 seatAt(int k) { const vec3 f = yawDir(BENCH_YAW), s{-f.z, 0, f.x}; return BENCH + s * ((k - 1.5f) * .62f); }
static void shut(bool on) {
  if (on == !closed.empty()) return;
  if (!on) {
    for (int k : closed) traffic.geo[k].shut = false;
    closed.clear();
    return;
  }
  for (size_t i = 0; i < gMap.lane.size(); i++) {
    const Lane &l = gMap.lane[i];
    if (l.p.empty() || traffic.geo[i].shut) continue;
    const vec3 m = l.p[l.p.size() / 2];
    if (!l.link && m.x > 3060 && m.x < 3205 && m.z > -100 && m.z < 226 && fabsf(m.x - (3112.7f + .325f * m.z)) < 9) traffic.geo[i].shut = true, closed.push_back((int)i);
  }
}
static bool onStreet(vec3 p) { return p.z > -98 && p.z < 226 && fabsf(p.x - (3112.7f + .325f * p.z)) < 4.4f; }
static void quiet() {  // whoever still drives here when it is closed goes before the player looks
  for (auto &c : cars.v)
    if (c.on && !c.mission && !c.his && c.id != hero.veh && onStreet(c.p) && (len(flat(c.p - BENCH)) < 16 || (c.mode == VM_SIM && len(c.p - hero.p) > 50))) cars.remove(c.id);
}
static bool seats(Run &r, float) {  // who has been told where goes there and sits down
  bool all = true;
  for (int k = 0; k < 4; k++) {
    const int w = now.seat[k];
    if (w < 0 || !missions.act[w].on) continue;
    CastMember &a = missions.act[w];
    if (a.pose == PK_SIT) continue;
    const vec3 q = onLand(gTown.up(seatAt(k) + vec3{0, 1, 0})), f = q + yawDir(BENCH_YAW) * .55f;
    if (len(flat(f - a.p)) > .6f) {
      a.to = f, a.pace = 1.9f, all = false;
      continue;
    }
    stand(r, w, q, BENCH_YAW, PK_SIT, .46f);
  }
  return all;
}
static Step place(int k, const char *question) {
  const auto o = [&](const char *text, int who) { return Option{text, k == 0 ? "gate" : k == 1 ? "second" : "third", who, !is("gate", who) && !is("second", who)}; };
  return choose(question, {o("Halina", HALINA + 1), o("Joy", JOY + 1), o("Sam", SAM + 1), o("Terrence", TERRENCE + 1)}).also([](Run &r, float dt) { seats(r, dt); });
}
static Step sit(int k) {
  return until([k](Run &r, float) {
    static const char *N[] = {"gate", "second", "third"};
    int w = -1;
    if (k < 3)
      w = r.m.get(N[k]) - 1;
    else
      for (int q : {HALINA, JOY, SAM, TERRENCE})
        if (q != now.seat[0] && q != now.seat[1] && q != now.seat[2]) w = q;
    now.seat[k] = w;
    return true;
  });
}

// ---- chapter 5: from room to room with BETH behind him ----
static void behind(Run &r, float) {
  CastMember *a = r.person(BETH);
  if (!a) return;
  if (hero.mode == PM_FOOT) now.trail.lay(hero.p);
  vec3 to;
  if (now.trail.next(a->p, 1.7f, to)) {
    if (len(flat(a->to - to)) > .1f) a->to = to;  // walk() would forget that she is stuck
    a->pace = clampf(len(flat(a->p - hero.p)) * .8f, 1.3f, 3.4f);
    if (a->stuck > 2.5f) a->stuck = 0, a->p = onLand(to + vec3{0, .5f, 0});
  } else
    a->walk(a->p), a->face = faces(a->p, hero.p);
}
static Step show(int kind, const char *task) {
  return until([=](Run &r, float dt) {
    behind(r, dt);
    CastMember *a = r.person(BETH);
    if (!a) return r.there(BETH), false;
    const vec3 p = kind < 0 ? kerb(3104, -59).at() : inRoom(kind, .95f);
    missions.goal(p, task, .5f);
    if (len(flat(a->p - hero.p)) > 9) gDash.hint("Beth is behind you. Wait for her", .3f);
    return near2(p, hero.p, kind < 0 ? 3.f : 1.1f, 2) && len(flat(hero.v)) < 2 && len(flat(a->p - hero.p)) < 3.4f;
  });
}
static Step asked(const char *who, const char *question, const char *a, const char *b, int nth) {
  static const char *N[] = {"true1", "true2", "true3", "true4"};
  return choose(std::string(who) + question, {{a, N[nth], 1, Cond()}, {b, N[nth], 0, Cond()}}).also(behind);
}
static Cond frank() {
  return {[](const Memory &m) { return m.get("true1") + m.get("true2") + m.get("true3") + m.get("true4") >= 3; }};
}
static Cond hisOwn() {  // he has bought the very house
  return {[](const Memory &) { return houseNo() >= 0 && estate.owns(houseNo()); }};
}

// ---- things ----
static void candle(MB &b, vec3 p, float k = 1) {  // in a jar
  b.X = mTrans(p);
  b.st = S(0xe8e0cc, M_PLAIN, .5f, .25f), b.cyl({0, 0, 0}, {0, .07f, 0}, .026f, .026f, 10);
  b.st = S(0xffb050, M_PLAIN, .5f, 6), b.ball({.003f * sinf(gTime * 9 + p.x), .098f, 0}, {.008f, .02f, .008f}, 7, 5);
  b.st = S(0xb8c8c8, M_METAL, .2f, 0, .3f), b.cyl({0, .0f, 0}, {0, .012f, 0}, .045f, .045f, 12), b.cyl({0, .115f, 0}, {0, .125f, 0}, .046f, .046f, 12, false);
  b.X = mat4();
  R.light(p + vec3{0, .25f, 0}, vec3{1, .58f, .24f} * (k * (1.5f + .18f * sinf(gTime * 11 + p.x) + .1f * sinf(gTime * 23 + p.z))), 6 * sqrtf(k));
}
static void generator(MB &b, vec3 p, float yaw) {
  b.X = mAt(p, yaw);
  const float hum = .004f * sinf(gTime * 190);
  b.st = S(0x1c1d20, M_METAL, .5f);
  for (float z : {-.22f, .22f}) {
    b.cyl({-.32f, .05f, z}, {.32f, .05f, z}, .014f, .014f, 8), b.cyl({-.32f, .48f, z}, {.32f, .48f, z}, .014f, .014f, 8);
    for (float x : {-.32f, .32f}) b.cyl({x, .04f, z}, {x, .48f, z}, .014f, .014f, 8);
  }
  for (float x : {-.32f, .32f}) b.cyl({x, .48f, -.22f}, {x, .48f, .22f}, .014f, .014f, 8);
  b.st = S(0xa8281c, M_PLAIN, .35f), b.roundBox({0, .40f + hum, 0}, {.26f, .07f, .18f}, .03f);
  b.st = S(0x5c6066, M_METAL, .45f), b.box({-.10f, .20f + hum, 0}, {.15f, .12f, .14f});
  b.st = S(0x2a2c30, M_PLAIN, .5f), b.cyl({.05f, .2f + hum, 0}, {.27f, .2f + hum, 0}, .115f, .115f, 14);
  b.st = S(0xd8d4c8, M_PLAIN, .4f), b.box({.0f, .24f + hum, .205f}, {.10f, .06f, .008f});
  b.st = S(0x40e060, M_PLAIN, .4f, 3), b.ball({.06f, .27f + hum, .215f}, {.008f, .008f, .005f}, 6, 4);
  b.X = mat4();
}
static void barrier(MB &b, vec3 p, float yaw) {
  p.y = onLand(p + vec3{0, 1, 0}).y;
  b.X = mAt(p, yaw);  // across x: along the board
  for (float x : {-1.1f, 1.1f}) {
    b.st = S(0xd8d8d4, M_PLAIN, .5f);
    b.cyl({x, 0, -.28f}, {x, 1.05f, 0}, .022f, .022f, 6), b.cyl({x, 0, .28f}, {x, 1.05f, 0}, .022f, .022f, 6);
  }
  for (float y : {.62f, .95f})
    for (int k = 0; k < 8; k++) b.st = S(k & 1 ? 0xf0ede4 : 0xe05a18, M_PLAIN, .45f), b.box({-1.225f + k * .35f, y, .03f}, {.175f, .1f, .012f});
  b.X = mat4();
}
static void bench(MB &b) {
  const vec3 g = onLand(gTown.up(BENCH + vec3{0, 1, 0}));
  b.X = mAt(g, BENCH_YAW);  // x: the way they look
  b.st = S(0x8a5c34, M_WOOD, .6f);
  for (float x : {-.16f, 0.f, .16f}) b.box({x - .02f, .44f, 0}, {.07f, .02f, 1.32f});
  for (float y : {.62f, .80f}) b.box({-.29f, y, 0}, {.018f, .07f, 1.32f});
  b.st = S(0x2c2e30, M_METAL, .5f);
  for (float z : {-1.1f, 1.1f}) b.box({-.02f, .42f, z}, {.24f, .014f, .025f}), b.box({.18f, .21f, z}, {.02f, .21f, .025f}), b.box({-.25f, .44f, z}, {.02f, .44f, .025f});
  // the table with the food, at their right hand, a cloth over it
  b.X = mAt(g + vec3{0, 0, 0}, BENCH_YAW) * mTrans({.25f, 0, 2.75f});
  b.st = S(0xe8e4da, M_CLOTH, .8f), b.box({0, .74f, 0}, {.42f, .02f, .95f});
  for (float x : {-.42f, .42f}) b.box({x, .62f, 0}, {.006f, .13f, .95f});
  for (float z : {-.95f, .95f}) b.box({0, .62f, z}, {.42f, .13f, .006f});
  b.st = S(0x8a8e92, M_METAL, .5f);
  for (float x : {-.34f, .34f})
    for (float z : {-.85f, .85f}) b.cyl({x, 0, z}, {x, .72f, z}, .018f, .018f, 7);
  static const unsigned BOWL[] = {0xf2f0e8, 0x3a6a9a, 0xb84030, 0xf2f0e8, 0x6a8a4a}, FOOD[] = {0xe8d890, 0xe8d890, 0xc86838, 0x7a9a40, 0xe8d890};  // potato salad, potato salad, beans, greens, potato salad
  for (int k = 0; k < 5; k++) {
    const float z = -.72f + k * .36f, x = k & 1 ? .16f : -.12f;
    b.st = S(BOWL[k], M_PLAIN, .3f), b.cyl({x, .76f, z}, {x, .85f, z}, .08f, .14f, 16);
    b.st = S(FOOD[k], M_PLAIN, .8f), b.ball({x, .85f, z}, {.125f, .04f, .125f}, 12, 6);
  }
  for (int k = 0; k < 4; k++) b.st = S(0xf6f4ee, M_PLAIN, .4f), b.cyl({k & 1 ? -.26f : .3f, .76f, -.55f + k * .36f}, {k & 1 ? -.26f : .3f, .775f, -.55f + k * .36f}, .07f, .11f, 14);
  b.X = mat4();
}
static void shovel(MB &b, const Skel &k, vec3 f, float yard) {  // from his hands to the ground
  const vec3 a = k.j[J_HAR], c = k.j[J_HAL], d = norm(c - a), s{-f.z, 0, f.x};
  float L = d.y < -.1f ? (a.y - yard) / -d.y : 1.5f;
  L = clampf(L, .9f, 1.75f);
  const vec3 e = a + d * L;
  b.X = mat4();
  b.st = S(0xb08a58, M_WOOD, .6f), b.cyl(a - d * .1f, e, .016f, .016f, 8);
  b.st = S(0x202226, M_PLAIN, .5f), b.cyl(a - d * .12f - s * .06f, a - d * .12f + s * .06f, .014f, .014f, 7);
  const vec3 up = norm(vec3{0, 1, 0} - f * .35f);
  const auto P = [&](float z, float h, float x) { return e + s * z + up * h + f * x; };
  b.st = S(0x2f5f9a, M_PLAIN, .45f);
  for (int q = 0; q < 6; q++) {  // the blade, bent like a bow
    const float z0 = -.36f + q * .12f, z1 = z0 + .12f, x0 = .9f * z0 * z0, x1 = .9f * z1 * z1;
    b.quad(P(z0, -.02f, x0 + .05f), P(z1, -.02f, x1 + .05f), P(z1, .34f, x1), P(z0, .34f, x0));
    b.quad(P(z1, -.02f, x1 + .05f), P(z0, -.02f, x0 + .05f), P(z0, .34f, x0 - .012f), P(z1, .34f, x1 - .012f));
  }
  if (now.load > .05f) b.st = S(0xe6eaf0, M_PLAIN, .92f), b.ball(e + f * .24f + vec3{0, .04f, 0}, {.16f + .1f * now.load, .10f + .17f * now.load, .16f + .1f * now.load}, 12, 7), b.ball(e + f * .22f + s * .2f, {.15f, .08f + .12f * now.load, .15f}, 10, 6), b.ball(e + f * .22f - s * .2f, {.15f, .08f + .13f * now.load, .15f}, 10, 6);
}

static void parade() {
  kevin.put(gTown.up({3153, 1, 97}), PI), kevin.stay(true), kevin.happyTo = 1, now.dog = 6;
}
// The drives once the story is over. Every tick before the stories, while E is still to be had: stays() ends 60 m from her gate, the last drive is further off.
static void work(float dt) {
  if (!job) return;
  Memory *m = nullptr;
  for (size_t i = 0; i < stories.all_.size(); i++)
    if (stories.book()[i] == &story()) m = &stories.all_[i].m;
  if (!m || !m->over() || !stories.on() || run() || missions.cur >= 0 || gEnv.snow < .4f || len(flat(hero.p - drives[1].mid())) > 110) return void((job = 0, dug = 0));  // another game, another job, or he has gone
  now.shovel = true;
  clearCars();
  if (!dig(dt, "")) return;
  job = 0, now.shovel = false, stories.changes++;
  m->set("paid", gEnv.day);
  places.pay(120, "The drives of Oak Street"), hero.hp = 1;
  gDash.talk("BETH", m->get("beth") ? "I did Sam's. He slept in his bed, for once. Soup's on the stove." : "You're quick. Soup's on the stove.");
}
// Every tick, from game.h, whatever happens: what is his and the street's while a chapter lasts, and what goes with it.
static void tick(Snap &s) {
  const float dt = DT;
  Run *r = run();
  if (!stories.here()) return;
  static const Chapter *was = nullptr;
  const Chapter *ch = r ? &r->ch : nullptr;
  if (ch != was) {  // begun, or over
    const bool home = now.dog == 6, moved_ = was && !ch && !strcmp(was->key, "move");
    was = ch;
    if (ch && missions.st > 0) {  // a second try goes on in the middle: the stage of that step
      const Step &q = ch->step[std::min((size_t)missions.st, ch->step.size() - 1)];
      if (!strcmp(ch->key, "party")) now.party = true;
      if (!strcmp(ch->key, "dark")) now.gen = q.kind == Step::FIND, now.said = q.kind == Step::FIND, now.candles = (missions.st > 2 ? 1 : 0) | (missions.st > 4 ? 2 : 0);
      if (!strcmp(ch->key, "move") && q.too) parade();
    }
    if (!ch) {  // when one begins its first step has already set the stage
      if (now.party)
        for (size_t i = 0; i < stories.all_.size(); i++)
          if (stories.book()[i] == &story())
            for (size_t k = 0; k < stories.all_[i].stand.size(); k++)
              if (CastMember &a = stories.all_[i].stand[k]; a.on) a.pose = a.hold = 0, a.p = onLand(a.p), a.walk(onLand(story().who[k].at.at()));  // the bench is gone, the street is open again
      if (moved_)
        for (size_t i = 0; i < stories.all_.size(); i++)
          if (stories.book()[i] == &story() && stories.all_[i].m.n > story().find("move")) {  // she lives here now: not twice side by side
            CastMember &a = stories.all_[i].stand[HALINA], &b = stories.all_[i].stand[BABCIA];
            if (a.on) b = a, b.who = Stories::id((int)i, BABCIA), a.on = false;
          }
      now = Now();
      if (!home) kevin.on = false;
    }
  }
  const std::string key = ch ? ch->key : "";
  const Memory *m = nullptr;
  for (size_t i = 0; i < stories.all_.size(); i++)
    if (stories.book()[i] == &story()) m = r ? &r->m : &stories.all_[i].m;
  if (!m) return;
  const bool here = len(flat(hero.p - tale::at(3120, 0).at())) < 260;
  // the current: gone from the hour on at which she would call, back when they have eaten
  const tale::Chapter *next = !r && m->n < (int)story().chapter.size() ? &story().chapter[m->n] : ch;
  const bool dark = stories.on() && next && !strcmp(next->key, "dark") && !now.lift && (r || next->when.now(*m));
  now.dark = dark ? 1 : std::max(0.f, now.dark - dt * .8f);
  R.outage = {3130, 60, 215, now.lift && now.dark > .05f ? (sinf(gTime * 31) > .2f ? 1.f : 0.f) : now.dark > .5f ? 1.f : 0.f};
  // the house is sold: the sign says so
  static float lookT = 0;
  if (stories.on() && houseNo() >= 0 && (lookT -= dt) < 0) {
    lookT = 1;
    const bool sold = estate.owns(houseNo()) || m->n > story().find("house");
    if (Kit::homeSold[houseNo()] != sold) Kit::homeSold[houseNo()] = sold, Homes::board(houseNo());
    if (estate.first >= 0) chart.fixed[estate.first + houseNo()].col = estate.owns(houseNo()) ? Homes::MINE : sold ? 0x8a8478 : Homes::SALE;
  }
  shut(key == "party");
  if (key == "party") quiet();
  if (!r && !job) {
    now.shovel = false;
    if (dug && len(flat(hero.p - tale::at(3115, -10).at())) > 110) dug = 0;
  }
  // Kevin at home: beside Joy
  if (!r && m->n > story().find("dog") && stories.on()) {
    CastMember *joy = nullptr;
    for (size_t i = 0; i < stories.all_.size(); i++)
      if (stories.book()[i] == &story() && stories.all_[i].stand[JOY].on) joy = &stories.all_[i].stand[JOY];
    if (joy && !kevin.on && here) kevin.put(kevinHome(), PI), kevin.stay(true);
    if (kevin.on && (!joy || !here) && len(flat(hero.p - kevin.p)) > 45) kevin.on = false;
    if (kevin.on) {
      const float d = len(flat(kevin.p - hero.p));
      if (len(flat(kevin.p - kevinHome())) > 1.2f) kevin.go(kevinHome(), 2.2f);
      else kevin.stay(true);
      kevin.eyes = d < 18, kevin.look = hero.p + vec3{0, 1.5f, 0}, kevin.happyTo = d < 9 ? 1.f : .15f;
      if (d < 9 && (now.barkT -= dt) < 0) now.barkT = 22, kevin.bark(.6f);
    }
  }
  if (now.dog == 7 && key == "dog" && r->at > 5 && len(flat(kevinHome() - hero.p)) < 90) kevin.put(kevinHome(), PI), kevin.stay(true), kevin.happyTo = .7f, now.dog = 6;  // he was home first
  if (now.dog == 6 && kevin.pace > 0 && kevin.there(1)) kevin.stay(true);
  if (now.dog == 5 && now.away >= 0 && cars.v[now.away].on) {  // on the seat beside him
    const Vehicle &v = cars.v[now.away];
    vec3 q = v.local(player.seated(v, player.look).j[J_PELVIS]);
    kevin.p = v.at({q.x - .05f, q.y - .11f, -q.z}), kevin.yaw = v.yaw(), kevin.sit = 1, kevin.wantSit = true, kevin.v = kevin.pace = 0, kevin.to = kevin.p, kevin.wagT += dt * 9;
  } else
    kevin.step(dt);
  if (r && hero.mode == PM_FOOT)  // nobody stands inside anybody
    for (auto &a : missions.act)
      if (const vec3 d = flat(a.p - hero.p); a.on && !a.pose && len(d) < .62f && fabsf(a.p.y - hero.p.y) < 1) a.p += (len(d) > .02f ? norm(d) : yawDir(hero.yaw)) * std::min(.62f - len(d), dt * 3);
  if (now.gen && fmodf(gTime, .24f) < dt && len(flat(hero.p - tale::at(3079, -40).at())) < 60) noiseAt(SX_STROKE, gTown.up({3079, .5f, -40}), .8f, .8f);
  // his arms on the shovel
  if (now.shovel && hero.mode == PM_FOOT && player.ground && (hero.weapon == 0)) {
    vec3 *j = s.sk.j;
    s.flags &= ~SNF_BOARD;  // it lies on her step meanwhile
    const vec3 f = yawDir(hero.yaw), S0{-f.z, 0, f.x}, U{0, 1, 0}, hip = j[J_PELVIS];
    const float sc = player.look.scale, low = now.push ? 0 : .10f;
    const vec3 hand[2] = {hip + f * .56f + U * (-.10f + low) + S0 * .02f, hip + f * .20f + U * (.16f + low * .4f) + S0 * .10f};
    for (int q = 0; q < 2; q++) {
      const int a = q ? J_SHR : J_SHL, p = q ? J_PMR : J_PML;
      vec3 e = hand[q];
      j[a + 1] = ik2(j[a], e, UARM * sc, FARM * sc, S0 * (q ? 1.f : -1.f) - U * .8f - f * .3f);
      j[a + 2] = e, j[p] = e + (q ? U * -.05f + f * .04f : U * .05f + f * .04f);
    }
  }
}

static void draw(Run *r, const Memory &m, MB &b, const Snap &s, const View &v) {
  if (dug && gEnv.snow > .3f)
    for (int k = 0; k < 4; k++)
      if (dug >> k & 1) drives[k].draw(b);
  if (now.shovel && s.mode == PM_FOOT) shovel(b, s.sk, yawDir(s.heading), s.pos.y + (now.push ? .0f : .16f));
  if (now.dog != 5 || cars.v[std::max(0, now.away)].on) kevin.draw(b, v);
  if (!r) return;
  if (now.pot) drawThing(b, PLANT, now.potAt);
  if (now.gen) generator(b, onLand(gTown.up({3079, 1, -40})), .3f);
  const auto beside = [&](int w, float off) {
    const CastMember &a = missions.act[w];
    if (a.on) candle(b, a.p + yawDir(a.yaw + 1.3f) * off + vec3{0, .01f, 0});
  };
  if (now.candles & 1) beside(SAM, .5f);
  if (now.candles & 2) beside(JOY, .5f);
  if (now.supper) {
    const Kit::Home::Room *q = room(Kit::HR_LIVING);
    if (q) {
      const float D = q->z1 - q->z0;
      candle(b, in(q->x0 + 1.15f, q->z0 + D * .5f + .05f) + vec3{0, .32f, 0}, .7f), candle(b, in(q->x0 + 1.55f, q->z0 + D * .5f) + vec3{0, .32f, 0}, .45f);
      candle(b, in(q->x0 + .32f, q->z0 + .25f) + vec3{0, .41f, 0}, .45f);
    }
  }
  if (now.party) {
    bench(b);
    for (float x : {-2.6f, .1f, 2.8f}) {
      const vec3 d = yawDir(-18 * PI / 180);
      barrier(b, vec3{3083.0f, 0, -90} + d * x, -18 * PI / 180), barrier(b, vec3{3184.0f, 0, 218} + d * x, -18 * PI / 180);
    }
  }
  if (now.party) {
    static std::vector<Look> guest;
    if (guest.empty())
      for (int k = 0; k < 7; k++) guest.push_back(folk(131 + k * 17, k & 1, .15f + .11f * k, k % 3 ? 0 : 1, (unsigned[]){0xc8503a, 0x3a6a8a, 0xe8d8b0, 0x5a8a50, 0x8a4a7a, 0xd8a030, 0x40464e}[k], k % 2 ? 0x4a5a78 : 0x8a7a5c));
    static const float AT[][3] = {{-1.0f, 2.5f, 10}, {-1.1f, 3.3f, -15}, {-2.6f, 4.4f, 60}, {-3.1f, 5.4f, -40}, {-1.9f, 5.7f, -140}, {2.6f, -4.6f, 110}, {2.3f, -3.4f, -90}};  // round the table and in two knots further off: ahead and to the right of who sits on the bench, and the way they look
    const vec3 f = yawDir(BENCH_YAW), e{-f.z, 0, f.x};
    for (int k = 0; k < 7; k++) {
      NpcS n;
      n.id = (int16_t)(700 + k), n.p = onLand(gTown.up(BENCH + f * AT[k][0] + e * AT[k][1] + vec3{0, 1, 0})), n.yaw = BENCH_YAW + AT[k][2] * PI / 180, n.phase = k * 1.3f;
      n.hold = k % 3 ? 0 : HD_EAT, n.phone = k % 3 ? 0 : 1, n.talk = k % 3 && sinf(gTime * .7f + k * 2) > .2f ? 1.f : 0.f;
      const float d = len(n.p - v.eye);
      if (d < 150) drawPerson(b, personSkel(n, guest[k], s), guest[k], lodFor(d));
    }
    for (float z : {30.f, 57.f, 84.f}) {  // little flags across the street
      const vec3 c{3112.7f + .325f * z, 0, z}, o = yawDir(-18 * PI / 180);
      const auto P = [&](float u) { return gTown.up(c + o * u) + vec3{0, 5.4f - 1.1f * (1 - u * u / 49), 0}; };
      for (int k = 0; k < 28; k++) {
        const float u = -7 + k * .5f;
        const vec3 p = P(u), q = P(u + .5f), m = (p + q) * .5f + vec3{0, -.30f, 0} + yawDir(72 * PI / 180) * (.05f * sinf(gTime * 2.3f + k));
        b.st = S(0xe8e4da, M_CLOTH, .8f), b.cyl(p, q, .007f, .007f, 4, false);
        b.st = S((unsigned[]){0xd03a2c, 0xf0c030, 0x2f78b0, 0x3f9a50}[k % 4], M_CLOTH, .8f);
        const vec3 l = lerp(p, q, .1f), r_ = lerp(p, q, .9f);
        b.quad(l, r_, m, m), b.quad(r_, l, m, m);
      }
      for (float u : {-7.f, 7.f}) {
        const vec3 g = onLand(gTown.up(c + o * u + vec3{0, 1, 0}));
        b.st = S(0x9a8a70, M_WOOD, .7f), b.cyl(g, P(u) + vec3{0, .1f, 0}, .035f, .03f, 8);
      }
    }
  }
}

static Look halina() {
  Look l = folk(3, true, .97f, 3, 0x5a4a6a, 0x3a3436);
  return l.hatT = 9, l.hat = rgb(0xa84a3a), l.scale = .87f, l.glasses = 1, l;
}
static Look terrence() {
  Look l = folk(58, false, .85f, 5, 0x4a5238, 0x3c3a34);
  return l.hatT = 1, l.hat = rgb(0x6a3a28), l.beard = 3, l;
}
static Look sam() {
  Look l = folk(24, false, .3f, 2, 0x2c3a4a, 0x3a8a90);
  return l.shoe = rgb(0xe8e8e4), l;
}
static Look joy() {
  Look l = folk(37, true, .2f, 5, 0xe0a020, 0x35506a);
  return l.hairT = 14, l.hair = rgb(0x6a3420), l.makeup = 1, l;
}
static Look marcel() {
  Look l = folk(46, false, .25f, 0, 0x7a5a3a, 0x3a3a40);
  return l.longS = true, l.pat = 8, l.beard = 2, l.hatT = 1, l.hat = rgb(0x2a5a58), l;
}
static Look beth() {
  Look l = folk(71, true, .45f, 3, 0x3a5a50, 0x2c2c34);
  return l.hairT = 5, l.bag = 4, l;
}
static Cond moved(bool yes) {  // Halina: before she moves, and on Sundays again
  return {[=](const Memory &m) {
    const bool gone = m.n > story().find("move"), sunday = m.over() && Env::weekday(gEnv.day) == 0 && gEnv.hour >= 12 && gEnv.hour < 16;
    return yes ? gone && !sunday : !gone || sunday;
  }};
}

// What is left of it: the drives on a snowy morning, once a day, and soup on Sundays.
static void stays(Run &r) {
  const vec3 gate = kerb(3104, -59).at();
  if (job) return;  // see work()
  if (!near2(gate, hero.p, 3, 3) || hero.mode != PM_FOOT) return;
  if (gEnv.hour >= 5.5f && gEnv.hour < 11 && gEnv.snow > .5f && r.m.get("paid") != gEnv.day) {
    if (r.ask("do the drives, for $120 and soup")) job = 1, snowOn(r.m.get("beth") ? 5 : 7);
  } else if (Env::weekday(gEnv.day) == 0 && gEnv.hour >= 12 && gEnv.hour < 16 && r.m.get("soup") != gEnv.day) {
    if (r.ask("go in for Sunday soup")) {
      r.m.set("soup", gEnv.day);
      places.dip([] { clockOn(60), hero.hp = 1, hero.stamina = 1; });
      karma.add(1, "Sunday on Oak Street");
      static const char *say[] = {"You're too thin. Everybody on this street is too thin. Sit.", "Terrence brought venison. From this year. I nearly fainted.", "In my building they say hello in the elevator. I started that."};
      r.say(HALINA, say[gEnv.day / 7 % 3]);
    }
  }
}

static Story make() {
  Story S = {"oak", "OAK STREET", "Sixty houses, one snow blower, and a dog called Kevin.", {}, {}, {}, stays, {}, draw};
  const Spot GATE = kerb(3104, -59), HERS = kerb(3092, -41);
  S.who = {
      {"HALINA", halina, GATE, When().hours(8, 20).if_(moved(false)), {{"The sign? I put it up every spring. It keeps salesmen away."}, {"You look cold. Everybody looks cold. Come for soup, later.", after("snow")}, {"Fourteen people in my kitchen last Sunday. For the soup, they say.", over()}}},
      {"TERRENCE", terrence, HERS, When().hours(7, 21), {{"Afternoon. Or whatever it is."}, {"The machine's in good order. If you were wondering.", after("snow")}, {"I've been asked for supper twice this week. I had to buy a shirt.", after("dark")}, {"The hip's fine, thank you. It was never the hip.", after("party") && is("table")}}},
      {"SAM", sam, kerb(3111, 16), When().hours(15, 19), {{"Morning. Is it morning?"}, {"I slept eight hours. In a bed. I didn't know what to do with myself.", after("snow") && !is("sam")}}},
      {"JOY", joy, kerb(3130, 26), When().hours(9, 21), {{"Hi! Was I singing? I was singing."}, {"Kevin's home. Kevin's home every day now. It's the sausages.", after("dog")}}},
      {"MARCEL", marcel, kerb(3131, 30), When().hours(9, 21), {{"Do you know anything about guppies?"}, {"There's a guppy called Terrence. He keeps to himself.", after("dark") && is("plug", 1)}}},
      {"BETH", beth, GATE, When().hours(9, 20).if_(after("move") && moved(true)), {{"Fifty-one years of soup in that wallpaper. I'm not touching it."}}},
      {"HALINA", halina, kerb(3502, -816), When().hours(9, 18).if_(moved(true)), {{"Tenth floor! The pigeons say good morning to me by name."}}},
  };
  S.car = {{0, VK_TRUCK, tale::at(3087.6f, -66, 72), 0xf0eee8, 1, after("house") && !after("move"), 2}};
  // ---------------------------------------------------------------------------------------------------------------------------------------------
  S.chapter.push_back({"snow", "THE MAN WITH THE SHOVEL", HALINA, nullptr, When().hours(5.5f, 9).season(Env::WINTER).white(),
      {
          talk({{HALINA, "There you are! I phoned at five. You're the man with the shovel."}, {YOU, "I'm not really..."}, {HALINA, "Mine, the nurse, the young ones. Three drives. The shovel's by the step."}, {HALINA, "The nurse will be home any minute. He's been on his feet since yesterday."}}),
          until([](Run &, float) { return snowOn(7), true; }),
          until(shovelling),
          pass(5, "The plough goes by"),
          until([](Run &, float) { return snowOn(8), true; }),
          say({{TERRENCE, "Every time. He waits round the corner, you know. He waits."}}),
          choose("The plough has filled it in again", {{"Do it again", "again", 1}, {"Leave it. The soup is hot", "again", 0}}),
          until([](Run &, float dt) { return dig(dt, "Dig out Halina's drive, once more"); }).if_(is("again")),
          cut([](Run &r) {
            now.shovel = false;
            const vec3 a = inRoom(Kit::HR_KITCHEN, .55f, .1f), b = inRoom(Kit::HR_KITCHEN, 1.75f, -.1f);
            him(a, faces(a, b)), stand(r, HALINA, b, faces(b, a));
          }, 20),
          talk({{HALINA, "Twice! For nothing! Sit. You're too thin to argue.", is("again")}, {HALINA, "Good. Snow is patient. Soup isn't.", !is("again")}, {HALINA, "Barley. My mother's. How much do I owe you?"}, {YOU, "The soup's fine."}, {HALINA, "Fine! He says fine. It's the best on the street. Tell people."}}),
          until([](Run &, float) { return hero.hp = 1, hero.stamina = 1, true; }),
      },
      {{0, 4, "Three drives before breakfast"}}, "Paid in barley soup"});
  // ---------------------------------------------------------------------------------------------------------------------------------------------
  S.chapter.push_back({"dark", "DARK", HALINA, "It's dark. Is it dark by you? Come, I have candles and a gas stove. It's Halina. With the snow.", When().days(1).hours(18, 21).season(Env::WINTER).white(),
      {
          talk({{HALINA, "A branch on the wires. The whole street. I have three candles and a stove."}, {HALINA, "Give them one each. And bring what's thawing. We eat it before it turns."}, {YOU, "Who's them?"}, {HALINA, "Everybody. Don't be slow, it's cold."}}),
          give(SAM, "a candle", "Three candles: Sam first, he is up"),
          say({{SAM, "Lovely. My insulin was in the fridge. Now it's in a cooler on the step. It's a big fridge out here."}}).also([](Run &, float) { now.candles |= 1; }),
          give(JOY, "a candle", "A candle for Joy and Marcel"),
          say({{JOY, "Marcel's hugging the fish tank. Not holding. Hugging. He says it helps."}}).also([](Run &, float) { now.candles |= 2; }),
          until([](Run &r, float) {
            now.gen = true;
            const vec3 p = kerb(3092, -41).at();
            if (!now.said) r.away[TERRENCE] = false, stand(r, TERRENCE, gTown.up({3080.5f, 1, -40.6f}), PI), now.said = 1;
            missions.goal(p, "And one for Terrence", .9f);
            return near2(p, hero.p, 3, 4) && hero.mode == PM_FOOT && r.ask("knock at Terrence's");
          }),
          until([](Run &r, float dt) {
            if (r.t < dt * 1.5f) noiseAt(SX_THUD, hero.p + vec3{-3, 1.2f, 0}, .7f, 1.5f);
            if (r.t > .35f && r.t - dt <= .35f) noiseAt(SX_THUD, hero.p + vec3{-3, 1.2f, 0}, .7f, 1.5f);
            missions.noGoal("Nobody answers");
            return r.t > 3;
          }),
          find(tale::at(3079, -40), 26, NOTHING, "Something hums behind his house").help("Between his house and the next, towards the yard"),
          talk({{TERRENCE, "I heard you knock. I was going to answer. It's a small generator."}, {TERRENCE, "One plug. I've been sitting here working out who I'm going to be unfair to."}, {YOU, "How long have you had it?"}, {TERRENCE, "Since the last time. I meant to say something then, too."}}),
          choose("One plug. Who gets it?", {{"Marcel's fish", "plug", 1}, {"Sam's fridge, for the insulin", "plug", 2}, {"Terrence's own furnace", "plug", 3}}),
          talk({{TERRENCE, "Then I'm warm and nobody likes me. No. It goes to the fish."}}).if_(is("plug", 3)),
          until([](Run &, float) { return now.gen = false, true; }),
          talk({{MARCEL, "They're swimming. They're swimming! I'll name one after him."}, {YOU, "He'll pretend he doesn't care."}, {MARCEL, "Good. So will the fish."}}).if_(!is("plug", 2)),
          talk({{SAM, "It was fine on the step, I did say. No, it's very kind. I'll plug in the kettle."}}).if_(is("plug", 2)),
          go(GATE, "Supper is at Halina's, whatever it is", 3).onFoot(),
          cut([](Run &r) {
            now.supper = true, now.candles = 0;
            const Kit::Home::Room *q = room(Kit::HR_LIVING);
            if (!q) return;
            const float D = q->z1 - q->z0;
            const vec3 mid = in(q->x0 + 1.4f, q->z0 + D * .5f);
            const auto p = [&](int w, float u, float v, int pose = 0, float up = 0) {
              const vec3 a = in(q->x0 + u, q->z0 + v);
              stand(r, w, a, pose ? house()->yaw() - PI / 2 : faces(a, mid), pose, up);
            };
            p(SAM, .85f, D - .62f, PK_SIT, .45f), p(JOY, 1.75f, D - .62f, PK_SIT, .45f), p(MARCEL, 2.75f, D - .75f), p(TERRENCE, .35f, D * .5f + .1f), p(HALINA, 2.7f, D * .5f - .2f);
            const vec3 a = in(q->d, q->z0 + .45f);
            him(a, faces(a, mid));
          }, 110),
          talk({{HALINA, "Pierogi, fish sticks, and what is that?"}, {TERRENCE, "Venison. From 2016. I kept meaning to have people over."}, {JOY, "It's really good. Is it supposed to crunch?"}, {TERRENCE, "Fifty years on this street. I know everybody's licence plate. Not one birthday."}, {SAM, "That's the nicest thing anybody's said to me this week."}}),
          until([](Run &r, float dt) {
            missions.noGoal("Supper by candlelight");
            if (r.t > 1.5f) now.lift = true;
            if (r.t > 1.5f && r.t - dt <= 1.5f) snd.play(SX_CLICK, .5f, 0, .6f);
            return r.t > 3.4f;
          }),
          say({{MARCEL, "Oh. It's back."}, {HALINA, "So leave it off. Who's in a hurry?"}}),
          until([](Run &, float) { return gDash.line.empty(); }),
      },
      {{0, 5, "Supper in the dark"}}, "The power came back at ten. Nobody got up"});
  // ---------------------------------------------------------------------------------------------------------------------------------------------
  S.chapter.push_back({"dog", "KEVIN", JOY, "It's Joy, from Oak Street. Kevin's gone. The dog! Are you busy? Please don't be busy.", When().days(1).hours(9, 16).season(Env::SPRING).dry(),
      {
          talk({{JOY, "The gate was open. He's brown and white and he answers to nothing."}, {YOU, "Not to Kevin?"}, {MARCEL, "We thought it would be funny to call it across a park. It's not. It's really not."}}),
          talk({{TERRENCE, "What dog. ...Try the field at the end of Pine Street. Mornings."}, {TERRENCE, "Then the big park. That's after the second sausage."}, {YOU, "Whose sausage?"}, {TERRENCE, "Here. Take one. I don't feed him, if anybody asks. He has a very sad face."}}),
          go(tale::at(3500, -100), "The field by Pine Street", 14).onFoot(),
          say({{YOU, "Kevin! ...No. It's really not."}}),
          go(tale::at(4180, 925), "Not here. The big park, by the path under the trees", 55),
          until(coax),
          until(bringHome),
          talk({{JOY, "KEVIN! You idiot. You beautiful idiot.", !is("himself")}, {MARCEL, "Is he heavier? We only buy him the light kind.", !is("himself")},
                {JOY, "He's back! He came up the street by himself. His feet are disgusting.", is("himself")}, {YOU, "I nearly had him. Four times.", is("himself")},
                {MARCEL, "He smells like a barbecue. Why does he smell like a barbecue?"}, {YOU, "He has a very sad face."}}),
      },
      {{80, 3, "Brought Kevin home"}}, "Answers to sausage"});
  // ---------------------------------------------------------------------------------------------------------------------------------------------
  S.chapter.push_back({"party", "OAK STREET, CLOSED", MARCEL, "Marcel here. The street's closed today, with a permit and everything. I need you for the bench.", When().days(1).hours(14, 18).season(Env::SUMMER).dry(),
      {
          until([](Run &r, float) {
            now.party = true;
            r.place(HALINA, tale::at(3128.2f, 53.2f, 0)), r.place(SAM, tale::at(3130.2f, 61.5f, 200)), r.place(JOY, tale::at(3135.2f, 53, 160)), r.place(TERRENCE, kerb(3122, 48));
            return true;
          }),
          talk({{MARCEL, "One bench. Four people who shouldn't sit just anywhere. You know them, you do it."}, {MARCEL, "Last year I did it. By three o'clock I was alone with the salad."}}),
          talk({{HALINA, "I sit by the food. I made the food. I want to see who takes seconds."}}),
          talk({{SAM, "I'm on at seven. If I'm in the middle I'll have to climb over somebody. Again."}}),
          talk({{TERRENCE, "My left ear's no good. So who's on my right gets a conversation. Who's on my left gets a nod."}, {YOU, "Joy sings, you know."}, {TERRENCE, "Does she? Nobody tells me anything."}}),
          go(tale::at(3127.6f, 57.8f), "To the bench. The food is at their right hand", 2.2f).onFoot(),
          place(0, "The left end, away from the food:"), sit(0), place(1, "On the right of that:"), sit(1), place(2, "And next, before the last seat by the food:"), sit(2), sit(3),
          until([](Run &r, float dt) {
            missions.noGoal("They sit down");
            const bool ok = now.seat[0] == SAM && now.seat[1] == TERRENCE && now.seat[2] == JOY && now.seat[3] == HALINA;
            r.m.set("table", ok);
            return (seats(r, dt) && r.t > 1) || r.t > 14;
          }),
          pass(90, "Potato salad, then more potato salad"),
          until([](Run &r, float) {  // he hears her sing
            if (r.m.get("table")) {
              const vec3 p = onLand(gTown.up(BENCH + yawDir(BENCH_YAW) * 1.7f + vec3{0, 1, 0}));
              stand(r, TERRENCE, p, BENCH_YAW + PI), missions.act[TERRENCE].hold = HD_DANCE;
            }
            return true;
          }),
          say({{JOY, "Is Terrence... is that dancing?", is("table")},
               {TERRENCE, "It's my hip. It does that. Turn it up.", is("table")},
               {SAM, "Sorry. Sorry. Could you just... sorry. Is that the time?", !is("table") && !is("gate", SAM + 1)},
               {HALINA, "Somebody has put raisins in it. I can tell from here.", !is("table") && is("gate", SAM + 1) && Cond{[](const Memory &) { return now.seat[3] != HALINA; }}},
               {TERRENCE, "She's been singing? The whole time? Why did nobody say?", !is("table") && is("gate", SAM + 1) && Cond{[](const Memory &) { return now.seat[3] == HALINA; }}}}),
          until([](Run &r, float) { return missions.noGoal("Oak Street, closed"), r.t > 7 && gDash.line.empty(); }),
          talk({{MARCEL, "He's dancing. With the hip. You did that. With a bench!", is("table")}, {MARCEL, "Nobody left before four. That's a record. Next year, a second bench.", !is("table")}}),
      },
      {{0, 6, "A street that sat down together", -1, 0, 0, is("table")}, {0, 4, "The potato salad was fine", -1, 0, 0, !is("table")}}, "The street opened again at eleven. Officially at nine"});
  // ---------------------------------------------------------------------------------------------------------------------------------------------
  S.chapter.push_back({"house", "OPEN HOUSE", HALINA, "Halina. You have shoes? Good shoes? Come at once, a woman is looking at my house.", When().days(1).hours(10, 16).season(Env::AUTUMN),
      {
          talk({{HALINA, "The stairs to the cellar got longer. So I took a flat. It has an elevator."}, {HALINA, "You own it on paper and never moved me out. You're a good boy. Show it anyway.", hisOwn()}, {HALINA, "A woman's here to see it, and the agent has a cold. You have shoes. You show it."}, {YOU, "I don't know anything about houses."}, {HALINA, "You know this one. You've eaten in it."}}),
          walk(HALINA, kerb(3078, -100), true),
          until([](Run &r, float) { return stand(r, BETH, kerb(3099.5f, -72).at(), 72 * PI / 180), r.place(BETH, kerb(3104, -59)), true; }),
          talk({{BETH, "Hello. Fifty-one years in one house. What did they do right?"}, {YOU, "Come in. Mind the step. I think there's a step."}}),
          until([](Run &, float) { return now.trail.clear(), true; }),
          show(Kit::HR_LIVING, "Show her the front room"),
          asked("BETH", ": Is it quiet here?", "The plough at six. Otherwise yes", "Silent", 0),
          show(Kit::HR_KITCHEN, "Show her the kitchen"),
          asked("BETH", ": What's that on the wall?", "Soup", "I don't see anything", 1),
          show(Kit::HR_BED, "Show her the back bedroom"),
          asked("BETH", ": Will I like the neighbours?", "They'll feed you. You won't get a say", "You won't notice them", 2),
          show(-1, "And out again, to the gate"),
          asked("BETH", ": Why is she leaving?", "The stairs. Not the street", "No idea", 3),
          talk({{BETH, "Plough at six, soup on the wall, and they'll feed me. You're the worst agent I ever met.", frank()}, {BETH, "I'll take it.", frank()}, {BETH, "You're very good at this. That's what worries me.", !frank()}, {BETH, "I'm going to ask the man with the hat.", !frank()}}),
          walk(BETH, kerb(3095, -44)).if_(!frank()),
          talk({{TERRENCE, "I told her about the plough. And the venison. She laughed. I don't know what I did.", !frank()}, {YOU, "You sold a house, Terrence.", !frank()}, {TERRENCE, "So that's that, then. I never even fixed her gate.", frank()}, {YOU, "It's nine hundred metres. There's a bus.", frank()}, {TERRENCE, "...Is there."}}),
      },
      {{200, 2, "Showed a house, soup and all"}}, "Sold, soup included"});
  // ---------------------------------------------------------------------------------------------------------------------------------------------
  S.chapter.push_back({"move", "NINE HUNDRED METRES", TERRENCE, "It's Terrence. It's today. I rented a truck. I made a list. Come and lift things.", When().days(2).hours(9, 15).season(Env::AUTUMN).dry(),
      {
          talk({{TERRENCE, "The list says: the piano, then what holds the piano. Then there's a line I can't read."}, {TERRENCE, "I may have been upset when I wrote that one."}}),
          choose("What goes into the truck first?", {{"The china", "first", 2}, {"The piano, against the front wall", "first", 1}, {"The beds", "first", 3}}),
          choose("And what goes in last?", {{"The piano", "last", 2}, {"The china, on top", "last", 1}, {"The beds", "last", 3}}),
          say({{TERRENCE, "Heavy first, china last. You've done this before.", is("first") && is("last")}, {TERRENCE, "Hm. It'll slide about a bit. Drive like it's asleep.", !(is("first") && is("last"))}}),
          pass(60, "Everybody lifts, nobody helps"),
          ride(HALINA, "Halina rides in front, with the plant", 0),
          say({{HALINA, "I'm not crying, it's the wind. Down to the end first. I want them to see I have a driver."}}),
          until([](Run &r, float) {
            r.place(TERRENCE, kerb(3107, 3)), r.place(SAM, kerb(3121, 45)), r.place(MARCEL, kerb(3150, 88)), r.place(JOY, kerb(3151, 91.5f));
            return parade(), true;
          }),
          drive(tale::at(3181.0f, 212, 72), "Once down the street first. Slowly", 0).also([](Run &r, float) {
            const auto once = [&](int k, float z, int who, const char *t) {
              if (hero.p.z > z && !(now.said >> k & 1)) now.said |= 1 << k, r.say(who, t);
            };
            for (int w : {TERRENCE, SAM, JOY, MARCEL})
              if (CastMember *a = r.person(w)) a->face = faces(a->p, hero.p), a->hold = len(flat(a->p - hero.p)) < 30 ? HD_HAIL : 0;
            once(0, -8, TERRENCE, "Second gear! It likes second gear!");
            once(1, 32, SAM, "Come for supper! No. We'll come for supper!");
            once(2, 76, JOY, "Bye, Halina! Kevin, say bye!");
            if (hero.p.z > 84 && now.dog == 6) now.dog = 8, kevin.bark(1);
            if (now.dog == 8) kevin.go(hero.p + vec3{4.2f, 0, -5}, 6), kevin.happyTo = 1;
            if (hero.p.z > 185 && !(now.said >> 5 & 1)) now.said |= 1 << 5, r.say(HALINA, "Like a parade. A very short parade.");
          }),
          until([](Run &, float) { return now.dog = 9, kevin.stay(true), true; }),
          drive(tale::at(3504.5f, -819.8f, 69), "Halina's life to Ashland Avenue. The piano hears every hole", 0).smooth("PIANO", "tune").if_(is("first") && is("last")).later(16, {{HALINA, "The first winter I knew nobody. I phoned a man for the snow. He never came."}, {HALINA, "I did it with a frying pan. Next day there was a shovel at the door. Nobody ever said."}}),
          drive(tale::at(3504.5f, -819.8f, 69), "Halina's life to Ashland Avenue. The piano is not tied to much", 0).smooth("PIANO", "tune").from(.55f).if_(!(is("first") && is("last"))).later(16, {{HALINA, "The first winter I knew nobody. I phoned a man for the snow. He never came."}, {HALINA, "I did it with a frying pan. Next day there was a shovel at the door. Nobody ever said."}}),
          out(HALINA),
          until([](Run &r, float) {  // he goes round to her: the truck stands between them
            const CastMember &a = missions.act[HALINA];
            if (!r.there(HALINA)) return false;
            if (!now.pot) now.pot = true, now.potAt = onLand(a.p + yawDir(a.yaw) * .6f);  // at her feet, wherever the truck stands
            missions.goal(a.p, "See Halina to her door", .8f);
            if (!r.afoot()) return gDash.hint("Get out", .2f), false;
            return near2(a.p, hero.p, 2.6f, 3);
          }),
          talk({{HALINA, "Listen! That one was dead for thirty years. Did you hit something? Hit it again.", is("tune")}, {HALINA, "Not a scratch. You drive like a hearse. That's a compliment.", !is("tune")}, {HALINA, "Tenth floor. I can see my own chimney."}, {YOU, "Whose shovel was it?"}, {HALINA, "He thinks I don't know. The plant goes with you. It doesn't like elevators."}}),
          until([](Run &r, float) {
            missions.goal(now.potAt, "Take the plant. It is yours now", .8f);
            if (!near2(now.potAt, hero.p, 2.6f, 3)) return false;
            if (!r.afoot()) return gDash.hint("Get out for that", .2f), false;
            if (!r.ask("take the plant")) return false;
            return snd.play(SX_CATCH, .7f), now.pot = false, true;
          }),
      },
      {{250, 4, "Moved fifty-one years"}}, "Nine hundred metres, as Halina flies"});
  // ---------------------------------------------------------------------------------------------------------------------------------------------
  S.chapter.push_back({"again", "SNOW AGAIN", BETH, nullptr, When().days(1).hours(5.5f, 9).season(Env::WINTER).white(),
      {
          until([](Run &, float) {
            snowOn(7);
            for (int k = 0; k < 3; k++) std::fill(drives[k].h.begin(), drives[k].h.end(), 0.f), drives[k].done = true;
            return true;
          }),
          talk({{BETH, "Oh, thank goodness. I phoned at five. Are you the man with the shovel?"}, {YOU, "...Yes."}, {BETH, "Only, it's done. Somebody's done all of it. I don't understand this street."}}),
          until([](Run &r, float) { return stand(r, TERRENCE, gTown.up({3079.6f, 1, -40.4f}), 0), true; }),
          find(tale::at(3079.6f, -40.4f), 40, NOTHING, "Somebody is hiding a snow blower").help("He had the generator there, too"),
          talk({{TERRENCE, "I was testing the machine."}, {YOU, "On every drive?"}, {TERRENCE, "It's a thorough test."}, {YOU, "And the shovel, fifty-one years ago?"}, {TERRENCE, "That was my father. I only carried it."}}),
          go(GATE, "Back to Beth", 3).onFoot(),
          choose("Beth holds the shovel out to you", {{"\"I'm the man with the shovel\"", "beth", 0}, {"\"You'll want to keep that\"", "beth", 1}}),
          talk({{BETH, "Me? I don't know anybody here yet.", is("beth")}, {YOU, "That's how it starts.", is("beth")}, {BETH, "Then you'd better come in. There's a card on the stove. It says barley."}}),
          cut([](Run &r) {
            const vec3 a = inRoom(Kit::HR_KITCHEN, .55f, .1f), b = inRoom(Kit::HR_KITCHEN, 1.75f, -.1f);
            him(a, faces(a, b)), stand(r, BETH, b, faces(b, a));
          }, 70),
          talk({{BETH, "It needs salt. Does it need salt?"}, {YOU, "Never tell her that."}}),
          say({{HALINA, "I'm looking at your chimney. Is she giving you soup? ...Barley. Good. I left her the card."}}),
          until([](Run &r, float) { return missions.noGoal("Barley soup"), hero.hp = 1, r.t > 2 && gDash.line.empty(); }),
      },
      {{0, 6, "The man with the shovel"}}, "The plough waited round the corner"});
  return S;
}
static const Story &story() {
  static const Story S = make();
  return S;
}
static Add add(story());
}  // namespace oak
}  // namespace tale
static bool storyHouse(vec2 door) {  // homes.h: sold to somebody of a story
  using namespace tale;
  if (!stories.on() || oak::houseNo() < 0 || len(Kit::homes()[oak::houseNo()].door - door) > 1) return false;
  for (size_t i = 0; i < stories.all_.size(); i++)
    if (stories.book()[i] == &oak::story()) return stories.all_[i].m.n > oak::story().find("house") || (stories.run_ && &stories.run_->story == &oak::story() && !strcmp(stories.run_->ch.key, "house"));  // nor while he shows it to her
  return false;
}
