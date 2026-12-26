  // ---- water out of a hose or the monitor of a pumper, members of Fx. All of it comes from the picture (VehS::ex of the truck), so replays and other players show the same.
  // A drop keeps the way it left the nozzle with: swing it, and the stream bends. ex: 0, 1 the monitor's turn and rise; 2 how far it is open; 3 4 5 the nozzle from the truck's
  // middle, 6 7 its yaw and pitch, 8 the side a hose is laid out on, 0 none; 9 the share of the tank that is used.
  struct Jet {
    uint32_t gen = 0;
    struct Was {
      vec3 p, v;
      float open;
    };
    static const int N = 100;  // of 1 / 30 s
    Was was[N];
    int at = 0, n = 0;
    float t = 0, cut = 0, seen = 0;  // cut: seconds of flight until something is in the way
    vec3 land, dir;
    bool wet = false, big = false;   // wet: water arrives there
    int car = -1;
  };
  std::vector<Jet> jets;
  static constexpr float DRAG = .55f;
  static vec3 flight(const Jet::Was &w, float t) {
    const float e = (1 - expf(-DRAG * t)) / DRAG;
    return w.p + w.v * e - vec3{0, 9.8f * (t - e) / DRAG, 0};
  }
  static vec3 flying(const Jet::Was &w, float t) { return w.v * expf(-DRAG * t) - vec3{0, 9.8f * (1 - expf(-DRAG * t)) / DRAG, 0}; }
  static vec3 nozzle(const VehS &o) { return o.p + vec3{o.ex[3], o.ex[4], o.ex[5]}; }
  void hoses(const Snap &s, float dt) {
    for (int i = 0; i < VEH_MAX; i++) {
      const VehS &o = s.veh_[i];
      if (o.kind != VK_PUMPER || len(o.p - s.pos) > 170) continue;
      Jet *q = nullptr;
      for (Jet &e : jets)
        if (e.gen == o.gen) q = &e;
      if (!q) {
        if (o.ex[2] < .02f) continue;
        jets.push_back(Jet()), q = &jets.back(), q->gen = o.gen, q->t = 1 / 30.f;
      }
      q->seen = s.t, q->car = i, q->big = o.ex[2] > 1;
      if ((q->t += dt) < 1 / 30.f) continue;
      q->t = std::min(q->t - 1 / 30.f, 1 / 30.f);
      const float open = q->big ? o.ex[2] - 1 : o.ex[2], v = (q->big ? 36.f : 25.f) * sqrtf(sat(open));
      q->at = (q->at + 1) % Jet::N, q->n = std::min(q->n + 1, (int)Jet::N);
      q->was[q->at] = {nozzle(o), vec3{cosf(o.ex[6]) * cosf(o.ex[7]), sinf(o.ex[7]), sinf(o.ex[6]) * cosf(o.ex[7])} * v, open};
      reach(*q, i);
      splash(*q);
    }
    for (size_t i = 0; i < jets.size();)
      if (jets[i].n == 0 || s.t - jets[i].seen > 1 || s.t < jets[i].seen - 1 || empty(jets[i])) jets[i] = jets.back(), jets.pop_back();
      else i++;
  }
  static bool empty(const Jet &q) {
    for (int k = 0; k < q.n; k++)
      if (ago(q, k).open > .02f) return false;
    return true;
  }
  static const Jet::Was &ago(const Jet &q, int k) { return q.was[(q.at - k + Jet::N) % Jet::N]; }
  void reach(Jet &q, int own) {
    q.wet = false, q.cut = (q.n - 1) / 30.f;
    vec3 a = ago(q, 0).p;
    for (int k = 2; k < q.n; k += 2) {
      const vec3 b = flight(ago(q, k), k / 30.f), d = b - a;
      const float L = len(d);
      if (L > 6) return void(q.cut = (k - 2) / 30.f);  // between two waters
      if (L < .01f) continue;
      const vec3 u = d / L;
      float t = W.ray(a, u, L);
      vec3 n;
      for (const Vehicle &c : pool())
        if (c.on && c.id != own && len(c.p - a) < c.s().half.x + L + 1) t = std::min(t, carHit(c, a, u, t));
      const float g = terrainY(b.x, b.z, b.y);
      if (t >= L && b.y < g) t = L * sat((a.y - g) / std::max(.01f, a.y - b.y));
      if (t < L) {
        q.cut = (k - 2 + 2 * t / L) / 30.f, q.land = a + u * t, q.dir = u, q.wet = ago(q, k).open > .05f;
        return;
      }
      a = b;
    }
  }
  static const Vehicle *carPool;
  struct Cars {
    const Vehicle *begin() const { return carPool; }
    const Vehicle *end() const { return carPool ? carPool + VEH_MAX : nullptr; }
  };
  static Cars pool() { return {}; }
  static float carHit(const Vehicle &c, vec3 o, vec3 d, float best);  // carRay(), which comes later
  void splash(const Jet &q) {  // 30 times a second
    const vec3 water{.90f, .95f, 1.f};
    const Jet::Was &w = ago(q, 0);
    const float m = q.big ? 2.f : 1.f;
    if (w.open > .05f)
      for (int i = 0; i < 2; i++) add(w.p + norm(w.v) * r.r(0, .4f), w.v * r.r(.6f, .95f) + r.dir() * r.r(.4f, 1.6f), .7f, r.r(.006f, .014f), .02f, water, .6f, DROP, 9.8f, .6f);
    for (int i = 0; i < 3 * m; i++) {  // torn off on the way
      const float t = r.r(.15f, std::max(.2f, q.cut));
      const Jet::Was &e = ago(q, std::min(q.n - 1, (int)(t * 30)));
      if (e.open < .05f || t > q.cut) continue;
      add(flight(e, t) + r.dir() * (.05f + .10f * t), flying(e, t) * r.r(.7f, .95f) + r.dir() * (.4f + t), r.r(.4f, 1.f), r.r(.008f, .018f), .02f, water, .55f, DROP, 9.8f, .5f);
      if (i == 0 && t > .4f) add(flight(e, t), flying(e, t) * .5f, r.r(.5f, 1.f), .18f * m, .8f * m, water, .06f, VAPOUR, 1.5f, 1.2f);
    }
    if (!q.wet) return;
    const vec3 back = q.dir * -1.f;
    for (int i = 0; i < 9 * m; i++) {
      vec3 d = r.dir();
      if (dot(d, back) < 0) d = d * -1.f;
      add(q.land + back * .08f + r.dir() * (.12f * m), d * r.r(1, 4.5f) + vec3{0, r.r(.4f, 2.4f), 0}, r.r(.25f, .7f), r.r(.006f, .016f), .012f, water, .7f, DROP, 9.8f, .3f);
    }
    if (r.chance(.6f)) add(q.land + back * .2f, back * r.r(.4f, 1.6f) + vec3{0, r.r(.3f, 1.1f), 0}, r.r(.5f, 1.1f), .25f * m, 1.0f * m, water, .10f, VAPOUR, .8f, 1.4f);
  }
  void drawHoses(const View &v, vec3 f) {
    for (const Jet &q : jets) {
      if (q.n < 2 || len(ago(q, 0).p - v.eye) > 170) continue;
      const int K = (int)std::min(q.n - 1.f, ceilf(q.cut * 30));
      const float m = q.big ? 1.7f : 1;
      static const vec3 c{.88f, .94f, 1.f};
      for (int e = 0; e < 3; e++) {  // a hard core, and two veils that spread round it
        vec3 pa, sa;
        float ua = 0, aa = 0;
        for (int k = 0; k <= K; k++) {
          const float t = std::min(k / 30.f, q.cut);
          const Jet::Was &w = ago(q, std::min(k, q.n - 1));
          const vec3 dir = flying(w, t), wob = e ? vec3{sinf(gTime * 9 + t * 11 + e * 2.f), .7f * sinf(gTime * 7.3f + t * 13 + e), cosf(gTime * 8 + t * 9 + e * 3.f)} * (.10f * t * m) : vec3{0, 0, 0};
          const vec3 p = flight(w, t) + wob, sd = norm(cross(dir, p - v.eye)) * ((e ? .035f + .30f * t : .020f + .11f * t) * m);
          const float al = sqrtf(sat(w.open)) * (e ? .30f : .85f * (1 - .25f * sat(t / 2))), u = t;
          if (k) {
            const vec3 x[4] = {pa - sa, pa + sa, p + sd, p - sd};
            const float uv[4][2] = {{-1, ua}, {1, ua}, {1, u}, {-1, u}}, d = dot((pa + p) * .5f - v.eye, f);
            if (d > .15f && (al > .02f || aa > .02f) && len(p - pa) < 4) {
              quad(d, x, uv, c, 1, JET, e * .37f, e ? .05f : .03f);
              Quad &o = qs.back();
              o.v[0].c[3] = o.v[1].c[3] = MB::b8(aa), o.v[2].c[3] = o.v[3].c[3] = MB::b8(al);
            }
          }
          pa = p, sa = sd, ua = u, aa = al;
        }
      }
    }
  }
