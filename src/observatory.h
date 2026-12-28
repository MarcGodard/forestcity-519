// ============================================================================
//  11k. THE OBSERVATORY
//     The Hume Cronyn Memorial Observatory on the campus: a stone house of 1940
//     with a dome of dark grey metal that turns, a slit that opens, and a long
//     refractor. Shape after photographs on Wikimedia Commons (CC BY-SA 4.0),
//     telescope after the university's own page: 254 mm, 4386 mm long. What he
//     sees in it stands where heavens() says it stands. On clear nights only.
// ============================================================================
namespace tale {
struct Dome {
  static constexpr float R_ = 3.45f, SLIT = .62f;
  vec2 c{-2082.4f, -2445.6f};
  float turn = 200 * PI / 180, open = 0;  // where the slit looks (yaw), and how far it is open
  float aim = 0, tilt = .7f;              // the telescope
  float base = -1e9f;
  float foot() {  // the roof it stands on
    if (base > -1e8f) return base;
    if (!Driver::loaded({c.x, 0, c.y})) return -1e9f;
    base = gTown.lift(c.x, c.y) + 9.2f;
    const TownTile &t = gTown.get(gTown.ix(c.x), gTown.iz(c.y));
    for (auto &h : t.house)
      if (h.y0 <= 0 && h.p.size() > 2 && Deeds::off(h.p, c) <= 0) base = h.base + h.H;
    return base;
  }
  vec3 dir() const { return {cosf(tilt) * cosf(aim), sinf(tilt), cosf(tilt) * sinf(aim)}; }
  vec3 pivot() { return {c.x, foot() + 1.75f, c.y}; }
  // Strips side by side along the slit, each an arch over the top. from, to: degrees over the top, 0 the way the slit looks.
  static void strip(MB &b, float z0, float z1, float R, float from, float to, bool in) {
    const int n = std::max(1, (int)ceilf((to - from) / 7.5f));
    uint32_t was = 0;
    for (int i = 0; i <= n; i++) {
      const float a = (from + (to - from) * i / n) * PI / 180;
      uint32_t k = 0;
      for (float z : {z0, z1}) {
        const float r = sqrtf(std::max(0.f, R * R - z * z));
        const vec3 p{r * cosf(a), r * sinf(a), z};
        const uint32_t v = b.vert(p, norm(p) * (in ? -1.f : 1.f), {a * R, z});
        if (z == z0) k = v;
      }
      if (i) in ? (b.tri(was, k, was + 1), b.tri(was + 1, k, k + 1)) : (b.tri(was, was + 1, k), b.tri(was + 1, k + 1, k));
      was = k;
    }
  }
  void draw(MB &b, const View &v, bool within) {
    const float glow = within ? .02f : 0;  // a red lamp, so that eyes stay used to the dark
    const float y = foot(), d = len(vec2{v.eye.x, v.eye.z} - c);
    if (y < -1e8f || d > 900 || v.fov < .2f) return;
    b.X = mAt({c.x, y, c.y}, turn);
    static const float Z[] = {-3.45f, -3.3f, -2.9f, -2.3f, -1.7f, -1.15f, -SLIT, SLIT, 1.15f, 1.7f, 2.3f, 2.9f, 3.3f, 3.45f};
    const Finish metal = S(0x4a4c50, M_METAL, .5f, 0, .2f), cream = S(within ? 0x8a4c3c : 0xd8d0bc, M_PLAIN, .9f, glow);
    for (int in = 0; in < (within || d < 12 ? 2 : 1); in++) {
      b.st = in ? cream : metal;
      const float r = in ? R_ - .1f : R_;
      for (int i = 0; i < 13; i++) i == 6 ? strip(b, Z[i], Z[i + 1], r, 98, 180, in) : strip(b, Z[i] * r / R_, Z[i + 1] * r / R_, r, 0, 180, in);
      b.st = in ? cream : S(0x5a6e64, M_METAL, .55f, 0, .2f);  // the shutter slides back over the top
      strip(b, -SLIT - .06f, SLIT + .06f, R_ + (in ? .06f : .12f), 82 * open, 100 + 80 * open, in);
    }
    b.st = S(0x5a6e64, M_METAL, .55f, 0, .2f);
    for (float z : {-SLIT, SLIT}) {
      strip(b, z - .05f, z + .05f, R_ + .15f, 0, 180, false);
      // The shutter rails stand proud of the dome. Close both sides of
      // each track down to the roof without obstructing the moving slit.
      if (d < 120) {
        for (float edge : {z - .05f, z + .05f}) {
          const auto rib = [edge](int i, float r) {
            const float a = i * PI / 24, l = sqrtf(r * r - edge * edge);
            return vec3{l * cosf(a), l * sinf(a), edge};
          };
          for (int i = 0; i < 24; i++) {
            const vec3 a = rib(i, R_ - .04f), v1 = rib(i, R_ + .15f),
                       v2 = rib(i + 1, R_ + .15f), e = rib(i + 1, R_ - .04f);
            if (edge < z) b.quad(e, v2, v1, a);
            else b.quad(a, v1, v2, e);
          }
        }
      }
    }
    if (d < 120) {  // seams
      b.st = S(0x3a3c40, M_METAL, .6f);
      for (float z : {-2.9f, -2.3f, -1.7f, -1.15f, 1.15f, 1.7f, 2.3f, 2.9f}) strip(b, z - .02f, z + .02f, R_ + .02f, 0, 180, false);
    }
    b.X = mTrans({c.x, y, c.y});
    b.st = S(0x6a655a, M_STONE, .85f, 0, .5f), b.cyl({0, -.35f, 0}, {0, .04f, 0}, R_ + .12f, R_ + .12f, 36, false);
    if (within) {
      b.st = S(0x6e6a62, M_PLAIN, .9f), b.cyl({0, .01f, 0}, {0, .03f, 0}, R_ - .1f, R_ - .1f, 36);
      b.st = S(0x2e2a2a, M_METAL, .5f), b.cyl({0, .06f, 0}, {0, .2f, 0}, R_ - .16f, R_ - .16f, 36, false);
    }
    if (within || (d < 60 && open > .1f)) {
      b.st = S(0xc49a7c, M_PLAIN, .5f, glow), b.cyl({0, 0, 0}, {0, 1.62f, 0}, .26f, .17f, 4);
      const vec3 q = dir(), p{0, 1.75f, 0}, s = norm(cross(q, vec3{0, 1, 0}));
      b.st = S(0x2e2e34, M_METAL, .4f), b.cyl(p - s * .5f, p + s * .3f, .07f, .07f, 12);
      for (int i = 0; i < 4; i++) b.cyl(p - s * (.52f + i * .07f), p - s * (.56f + i * .07f), .17f, .17f, 16);
      const vec3 o = p + s * .3f;
      b.st = S(0x3a2a78, M_METAL, .3f, glow), b.cyl(o - q * 1.35f, o + q * 1.95f, .115f, .135f, 20);
      b.st = S(0x55605e, M_METAL, .45f);
      for (float k : {-1.35f, -.6f, .1f, .9f, 1.9f}) b.cyl(o + q * k, o + q * (k + .07f), .155f, .155f, 20);
      b.st = S(0x2a2c30, M_METAL, .4f), b.cyl(o - q * 1.6f, o - q * 1.35f, .04f, .06f, 14), b.cyl(o + s * .24f - q * .3f, o + s * .24f + q * .75f, .12f, .12f, 18), b.cyl(o - s * .2f - q * 1.2f, o - s * .2f - q * .5f, .03f, .035f, 10);
    }
    if (d < 120) {  // the sun clock on the path before the door
      const vec3 g = onLand({-2085.3f, gTown.lift(-2085.3f, -2464) + 1, -2464});
      b.X = mAt(g, -4.4f * PI / 180), b.st = S(0xa89e8e, M_STONE, .9f, 0, .5f);
      b.box({0, .07f, 0}, {.52f, .07f, .42f}), b.box({0, .62f, 0}, {.36f, .50f, .26f}), b.cyl({-.36f, 1.1f, 0}, {.36f, 1.1f, 0}, .2f, .2f, 16);
      b.st = S(0x4c8a7c, M_METAL, .5f), b.cyl({0, 1.3f, 0}, {0, 1.42f, 0}, .05f, .05f, 10), b.cyl({0, 1.42f, 0}, {.05f, 1.56f, .1f}, .06f, .2f, 16), b.cyl({.05f, 1.56f, .1f}, {.09f, 1.68f, .19f}, .2f, .08f, 16);
    }
    b.X = mat4();
  }
};
static Dome dome;

// ---- one evening at the telescope: three things that are up, one after the other ----
struct Night : Play {
  struct Aim {
    std::string name, says;
    float fov;         // through the eyepiece, radians
    int body = -1;     // of Heaven, else a star or cluster
    double ra = 0, dec = 0;
    int dust = 0;      // members too faint for the catalogue: scattered by hand
    float wide = 0;    // and how wide, radians
  };
  std::vector<Aim> aim;
  int at = 0, stage = 0;  // 0 the dome, 1 the finder, 2 the eyepiece
  float shutter = 0, blur = 0, ok = 0, readT = 0;
  float px = 0, py = 0;   // how far the telescope is off, radians
  bool shut = false;
  Night() { most = 1; }
  const char *name() const override { return stage == 0 ? "THE DOME" : stage == 1 ? "THE FINDER" : "THE BIG ONE"; }
  const char *why() const override { return shut ? "Clouds. The slit closes, and everybody sighs" : "Another night"; }
  static float up(vec3 d) { return asinf(clampf(d.y, -1, 1)); }
  static vec3 to(const Aim &a) { return a.body >= 0 ? heavens().body[a.body].d : Heaven::star(heavens(), a.ra, a.dec); }
  static bool clear() { return gEnv.rain < .05f && gEnv.fog < .2f && gEnv.cloud < .45f; }
  static bool dark() { return heavens().body[Heaven::SUN].up < -9; }
  static std::vector<Aim> evening() {
    std::vector<Aim> o;
    const float LOW = 16 * PI / 180;
    if (up(heavens().body[Heaven::MOON].d) > LOW && heavens().body[Heaven::MOON].lit > .03f) o.push_back({"THE MOON", "The flat grey parts are lava, and it has been cold for three billion years. Look at the edge of the shadow, there the mountains stand up.", .0118f, Heaven::MOON});
    static const std::pair<int, const char *> P[] = {{Heaven::SATURN, "It does not look real. Everybody says that. The ring is hundreds of thousands of kilometres wide and thinner than this building is long, most of it."},
                                                     {Heaven::JUPITER, "The dots in a line are moons. Somebody saw them in 1610, with a worse telescope than yours, and got into a lot of trouble."},
                                                     {Heaven::VENUS, "It has a shape, like the moon has. All cloud. Nobody has ever seen the ground from here."},
                                                     {Heaven::MARS, "Small, and the colour of an old truck. For the same reason: rust."}};
    int planets = 0;
    for (auto &p : P)
      if (up(heavens().body[p.first].d) > LOW && planets < 1) planets++, o.push_back({p.first == Heaven::SATURN ? "SATURN" : p.first == Heaven::JUPITER ? "JUPITER" : p.first == Heaven::VENUS ? "VENUS" : "MARS", p.second, p.first == Heaven::JUPITER ? .0032f : .0011f, p.first});
    std::vector<Aim> C{{"THE PLEIADES", "Most people count six. When they lit up there were dinosaurs to see it.", .030f, -1, 56.87, 24.11, 26, .006f},
                       {"THE BEEHIVE", "A smudge without a telescope. With one it is a town at night, from a plane.", .026f, -1, 130.05, 19.62, 44, .007f},
                       {"THE CLUSTER IN HERCULES", "A few hundred thousand suns in one ball. This light set out more than twenty thousand years ago.", .0070f, -1, 250.42, 36.46, 260, .0011f},
                       {"THE DOUBLE CLUSTER", "Two towns side by side. Seven thousand years for the light, so do not wave.", .022f, -1, 34.9, 57.13, 90, .005f},
                       {"ALBIREO", "One gold, one blue. Without the telescope it is one star, and nobody is the wiser.", .0011f, -1, 292.68, 27.96}};
    for (float low : {.55f, LOW})  // what stands high first
      for (auto &q : C)
        if (o.size() < 3 && up(to(q)) > low && std::none_of(o.begin(), o.end(), [&](const Aim &a) { return a.name == q.name; })) o.push_back(q);
    return o;
  }
  void begin() override { aim = evening(), dome.turn = 200 * PI / 180, dome.open = 0, next(); }
  void next() {
    stage = 0, ok = 0;
    const vec3 d = to(aim[at]);
    dome.aim = atan2f(d.z, d.x), dome.tilt = up(d);
  }
  void step(float dt) override {
    if (aim.empty() || !clear() || !dark()) return void((shut = true, bad = most));
    const vec3 d = to(aim[at]);
    if (readT > 0) {
      if ((readT -= dt) > 0 && !(e() && readT < 7)) return;
      readT = 0;
      if (++at == (int)aim.size()) return void((at--, done = true));
      return next();
    }
    if (stage == 0) {
      if (dome.open < 1) {
        if (in.down[K_ACT] || in.down[K_OLLIE]) dome.open = std::min(1.f, dome.open + dt * .3f), shutter += dt;
        if (shutter > .5f) shutter = 0, snd.play(SX_CLANK, .3f, 0, .5f);
        return;
      }
      const float s = in.across();
      dome.turn = wrapPi(dome.turn + s * .55f * dt);
      if (s != 0 && fmodf(t, .55f) < dt) snd.play(SX_LOCO, .10f, 0, 1.6f);
      if (fabsf(wrapPi(dome.turn - dome.aim)) < .10f && e()) stage = 1, px = r.r(.018f, .034f) * (r.chance(.5f) ? 1 : -1), py = r.r(.012f, .026f) * (r.chance(.5f) ? 1 : -1), snd.play(SX_CLICK, .5f);
      return;
    }
    const float v = stage == 1 ? .012f : 0;
    px -= in.across() * v * dt, py -= in.along() * v * dt;
    px = clampf(px, -.05f, .05f), py = clampf(py, -.05f, .05f);
    if (stage == 1) {
      if (len(vec2{px, py}) < .0022f && e()) stage = 2, blur = r.r(.6f, 1.f) * (r.chance(.5f) ? 1 : -1), ok = 0, snd.play(SX_CLICK, .5f, 0, 1.4f);
      return;
    }
    blur = clampf(blur + (in.along() != 0 ? in.along() : in.across()) * .34f * dt, -1.2f, 1.2f);
    ok = fabsf(blur) < .05f && in.along() == 0 && in.across() == 0 ? ok + dt : 0;
    if (ok > .8f) readT = 14, snd.play(SX_CHECKPOINT, .4f), blur = 0;
  }
  bool look(View &v) const {  // the camera is his eye
    if (aim.empty()) return false;
    const vec3 d = to(aim[at]);
    if (stage == 0) {
      const vec3 f = norm(flat(d));
      v.eye = dome.pivot() - f * 2.7f + cross(f, vec3{0, 1, 0}) * .9f + vec3{0, -.45f, 0};
      v.at = v.eye + norm(f + vec3{0, clampf(tanf(dome.tilt) * .8f, .55f, 1.3f), 0}), v.fov = 1.25f;
    } else {
      const vec3 s = norm(cross(d, vec3{0, 1, 0})), u = cross(s, d);
      v.eye = dome.pivot() + vec3{0, 70, 0};  // over the roofs next door: the sky is the same from there
      v.at = v.eye + norm(d + s * px + u * py) * 10.f, v.fov = stage == 1 ? .105f : aim[at].fov;
      if (stage == 2) v.dof = std::min(1.f, fabsf(blur) * 1.6f), v.focus = 1;
    }
    v.up = {0, 1, 0}, v.roll = 0, v.live = false, v.low = 0;
    return true;
  }
  // What a bare point in the sky is too small for: discs, bands, rings, moons, and the faint ones of a cluster.
  void eyepiece() const {
    const float H = ink.H, cx = ink.W * .5f, cy = H * .5f, R = H * .46f, one = H / aim[at].fov, soft = fabsf(blur) * 60;
    const Aim &a = aim[at];
    const auto spot = [&](float x, float y, float r, unsigned c, float k) { soft < 1 ? ink.disc(x, y, r, C(c, k)) : ink.shade(x - r - soft * .3f, y - r - soft * .3f, 2 * r + soft * .6f, 2 * r + soft * .6f, r + soft * .3f, soft, C(c, k / (1 + soft * .05f))); };
    if (a.dust) {
      Rng q(a.name.size() * 77u);
      const bool two = a.name == "THE DOUBLE CLUSTER";
      for (int i = 0; i < a.dust; i++) {
        const float w = powf(q.r(0, 1), a.dust > 200 ? 1.7f : two ? 1.3f : .8f) * a.wide * (two ? .6f : 1) * one, k = q.r(0, TAU), m = q.r(.25f, .8f);
        spot(cx + w * cosf(k) + (two ? i & 1 ? .0037f * one : -.0037f * one : 0), cy + w * sinf(k), a.dust > 200 ? .9f : 1.1f, 0xf0f0ff, m * (soft > 1 ? .5f : 1));
      }
    }
    if (a.body < 0 || a.body == Heaven::MOON) return;
    const Heaven::Look &q = heavens().body[a.body];
    const vec3 s = norm(cross(q.d, vec3{0, 1, 0})), u = cross(s, q.d);
    const auto flat_ = [&](vec3 w) { return vec2{dot(w, s), -dot(w, u)}; };
    const float r = std::max(3.f, q.size * .5f * one);
    vec2 n = flat_(q.axis), l = flat_(q.light);
    n = len(n) > 1e-3f ? n * (1 / len(n)) : vec2{0, -1};
    const vec2 e_{-n.y, n.x}, c{cx, cy};
    const float k = soft > 1 ? 1 / (1 + soft * .08f) : 1;
    if (a.body == Heaven::SATURN) {
      const float b_ = std::max(.03f, fabsf(q.ring)), near_ = q.ring > 0 ? 1.f : -1.f;
      const auto ring = [&](int half) {  // the far half goes behind the ball
        for (float w = 1.24f; w < 2.27f; w += .035f) {
          if (w > 1.95f && w < 2.03f) continue;  // Cassini's gap
          vec2 was;
          for (int i = 0; i <= 24; i++) {
            const float g = PI * i / 24 + (half ? 0 : PI);
            const vec2 p = c + (e_ * cosf(g) - n * (sinf(g) * b_ * near_)) * (r * w);
            if (i)
              for (int j = 0; j < (soft > 1 ? 6 : 1); j++) {
                const vec2 o_ = soft > 1 ? vec2{cosf(j * 1.047f), sinf(j * 1.047f)} * (soft * .35f) : vec2{0, 0};
                ink.line(was + o_, p + o_, r * .045f + soft * .12f, C(w < 1.52f ? 0x8a7c62 : 0xd8c8a0, (w < 1.52f ? .5f : .9f) * (soft > 1 ? k * .2f : 1)));
              }
            was = p;
          }
        }
      };
      ring(0), spot(cx, cy, r, 0xe8d4a0, k), ring(1);
      return;
    }
    static const unsigned COL_[] = {0, 0, 0xb8b0a8, 0xfaf4e0, 0xd87a48, 0xe8d8bc, 0};
    spot(cx, cy, r, COL_[a.body], k);
    if (a.body == Heaven::JUPITER) {
      if (soft < 14)
        for (float b_ : {-.30f, .26f}) ink.line(c + n * (r * b_) - e_ * (r * .93f), c + n * (r * b_) + e_ * (r * .93f), r * .17f, C(0xa87850, .75f * k));
      // The four big moons after Meeus, chapter 44, the short way: good to a tenth of the width of the planet.
      const double d = Heaven::julian(gEnv.day, gEnv.hour, Env::clockOf(gEnv.day, gEnv.hour)) - 2451545., D = Heaven::DEG;
      const double V_ = 172.74 + .00111588 * d, M_ = 357.529 + .9856003 * d, N_ = 20.020 + .0830853 * d + .329 * sin(V_ * D), J_ = 66.115 + .9025179 * d - .329 * sin(V_ * D);
      const double A_ = 1.915 * sin(M_ * D) + .020 * sin(2 * M_ * D), B_ = 5.555 * sin(N_ * D) + .168 * sin(2 * N_ * D), K_ = J_ + A_ - B_;
      const double Re = 1.00014 - .01671 * cos(M_ * D), Rj = 5.20872 - .25208 * cos(N_ * D), De = sqrt(Rj * Rj + Re * Re - 2 * Rj * Re * cos(K_ * D)), psi = asin(Re / De * sin(K_ * D)) / D, dd = d - De / 173;
      static const double U0[] = {163.8069, 358.4140, 5.7176, 224.8092}, U1[] = {203.4058646, 101.2916335, 50.2345180, 21.4879800}, FAR_[] = {5.9057, 9.3966, 14.9883, 26.3627};
      for (int i = 0; i < 4; i++) {
        const double g = (U0[i] + U1[i] * dd + psi - B_) * D;
        const vec2 p = c - e_ * (float)(FAR_[i] * sin(g) * r);  // west is positive there
        if (cos(g) > 0 || fabs(FAR_[i] * sin(g)) > 1) spot(p.x, p.y, 2.1f, 0xf4f0e4, .95f * k);
      }
      return;
    }
    if (q.lit < .97f && soft < 20) {  // the dark side, cut off along the line between day and night
      l = len(l) > 1e-3f ? l * (1 / len(l)) : vec2{1, 0};
      const vec2 m{-l.y, l.x};
      std::vector<vec2> o;
      const float g = 1 - 2 * q.lit;
      vec2 was{0, 0}, wo{0, 0};
      for (int i = 0; i <= 16; i++) {
        const float h = -1 + i / 8.f, w = sqrtf(std::max(0.f, 1 - h * h));
        const vec2 x0 = c + m * (h * r * 1.03f) - l * (w * r * 1.06f), x1 = c + m * (h * r * 1.03f) + l * (w * r * g);
        if (i) ink.poly({was, wo, x1, x0}, C(0x05070c));
        was = x0, wo = x1;
      }
    }
  }
  void draw(float x, float y, float w, float h) override {}
  bool whole() const override { return true; }
  void screen() override {  // over the whole picture, in place of the panel
    const float W_ = ink.W, H = ink.H, cx = W_ * .5f, cy = H * .5f, R = H * .46f;
    if (stage == 2) eyepiece();
    if (stage) {
      ink.ring(cx, cy, R + W_ * .5f, W_, C(0x030304));
      if (stage == 1 && aim[at].body != Heaven::MOON) {  // to the bare eye it is a point, or a little cloud
        const float one = H / .105f, x = cx - px * one, y = cy + py * one, r = aim[at].dust ? 9 : 2.4f;
        if (len(vec2{x - cx, y - cy}) < R) ink.shade(x - r, y - r, 2 * r, 2 * r, r, aim[at].dust ? 9 : 2, C(0xf4f2ff, aim[at].dust ? .45f : 1));
      }
      if (stage == 1) ink.line({cx - R, cy}, {cx - 12, cy}, 1.5f, C(0xc03020, .8f)), ink.line({cx + 12, cy}, {cx + R, cy}, 1.5f, C(0xc03020, .8f)), ink.line({cx, cy - R}, {cx, cy - 12}, 1.5f, C(0xc03020, .8f)), ink.line({cx, cy + 12}, {cx, cy + R}, 1.5f, C(0xc03020, .8f));
      if (stage == 1 && len(vec2{px, py}) < .0022f) ink.ring(cx, cy, 16, 2, C(GREEN));
    }
    const float ph = readT > 0 ? 112 : 84, pw = std::min(760.f, W_ - 40), x0 = (W_ - pw) * .5f, y0 = H - ph - 18;
    ink.plate(x0, y0, pw, ph, .88f, 12);
    if (aim.empty()) return;
    ink.text(FN_CAPS, 18, x0 + 20, y0 + 22, C(Stories::COL), aim[at].name), ink.text(FN_CAPS, 15, x0 + pw - 20, y0 + 22, C(SOFT), fmt("%d of %d", at + 1, (int)aim.size()), 1);
    if (readT > 0) {
      float yy = y0 + 50;
      for (auto &l : ink.wrap(FN_BODY, 18, aim[at].says, pw - 40)) ink.text(FN_BODY, 18, x0 + 20, yy, C(PAPER), l), yy += 23;
      return hud.take(x0, y0, pw, ph);
    }
    float kx = x0 + 20;
    const float ky = y0 + 56;
    const auto key = [&](const char *k, const char *what) { kx += ink.keys(kx, ky, k, 13) + 7, kx += ink.text(FN_BODY, 16, kx, ky, C(PAPER), what) + 18; };
    if (stage == 0 && dome.open < 1) key("E", "Hold: open the slit");
    else if (stage == 0) {
      const float d = wrapPi(dome.turn - dome.aim);
      if (fabsf(d) < .10f) key("E", "Look through the finder");
      else key("A D", fmt("Turn the dome, the slit is %d degrees off", (int)(fabsf(d) * 180 / PI)).c_str());
    } else if (stage == 1) len(vec2{px, py}) < .0022f ? key("E", "Over to the big one") : key("A D W S", "Bring it to the cross");
    else key("W S", "Focus, slowly, then hands off");
    key("F", "Go down");
    hud.take(x0, y0, pw, ph);
  }
  std::vector<std::pair<const char *, const char *>> keys() const override { return {}; }
  bool can(Input &i) override {
    if (readT > 0) return readT < 6.9f ? (i.hit[K_ACT] = true) : true;
    if (stage == 0) {
      if (dome.open < 1) return i.down[K_ACT] = true;
      const float d = wrapPi(dome.turn - dome.aim);
      return fabsf(d) < .09f ? (i.hit[K_ACT] = true) : (i.down[d > 0 ? K_LEFT : K_RIGHT] = true);
    }
    if (stage == 1) {
      if (len(vec2{px, py}) < .002f) return i.hit[K_ACT] = true;
      i.down[K_RIGHT] = px > .001f, i.down[K_LEFT] = px < -.001f, i.down[K_UP] = py > .001f, i.down[K_DOWN] = py < -.001f;
      return true;
    }
    i.down[K_UP] = blur < -.03f, i.down[K_DOWN] = blur > .03f;
    return true;
  }
};
static Night *watching() { return plays.on() ? dynamic_cast<Night *>(plays.now) : nullptr; }
static void domeDraw(MB &b, const View &v) {
  if (!Stories::here()) return;
  static float was = 0;
  if (!watching()) dome.open = std::max(0.f, dome.open - clampf(gTime - was, 0, .1f) * .12f);  // somebody closes it behind him
  was = gTime;
  dome.draw(b, v, watching() != nullptr);
}
static bool domeView(View &v) {
  const Night *n = watching();
  return n && !missions.talking() && !places.busy() && n->look(v);
}

namespace observatory {
static Look margit() {
  Look l = folk(931, true, .7f, 3, 0x3a4a5a, 0x2a2b30);
  return l.glasses = 1, l.hairT = 5, l;
}
static const Story S = [] {
  const When w = When().days(1).hours(17, 2).if_({[](const Memory &) { return Night::dark() && Night::clear(); }}).say("On clear nights, once it is really dark");
  Story s{"cronyn", "CLEAR TONIGHT", "The Hume Cronyn Observatory at Western has stood there since 1940, and on a clear night somebody opens the dome.",
          {{"MARGIT", margit, at(-2084.8f, -2455.5f, 270), w}},
          {},
          {{"do", "CLEAR TONIGHT", 0, nullptr, w,
            {talk({{0, "Clear tonight. You have no idea how seldom I get to say that."},
                   {0, "The telescope is older than both of us and it only knows one thing. You turn the dome, I hold the coffee."}}),
             pass(3, "Up the stairs, in red light"), play(Night()),
             talk({{0, "Now you will look up on the way home. Everybody does. Mind the curb."}})},
            {{0, 3, "Looked up"}}, "The dome closes with a sound like an old bus"}}};
  return s.again = true, s;
}();
static Add add(S);
}  // namespace observatory
}  // namespace tale
