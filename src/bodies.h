// ============================================================================
//  6a. BODIES
//     People as meshes: parts of bodies, clothes, shoes and hair in one standing
//     pose, mixed from shapes (sex, build, age, some forty of the face), dressed
//     and bent to the 23 joints of a Skel. Made by tools/people (sources and
//     licences: README). The body under the clothes is not in the file.
// ============================================================================
#include "people_data.inc"
static bool gHeadless = false;  // whoever is drawn now is the player himself, who sees down at his own chest out of a headset
struct BodyKit {
  enum { L = 4 };
  enum Kind { K_SKIN = 1, K_EYES, K_TEETH, K_CLOTH, K_SHOE, K_HAIR };
  struct Delta {
    int id;
    float s;
    std::vector<int8_t> d;  // x of all corners, then y, then z
  };
  struct Finger {
    int point;
    vec4 pose[HP_N];
  };
  struct Part {
    std::string name;
    int kind = 0, tex = 255;
    bool two = false;
    float metre = 1;  // how much cloth one side of its map covers
    std::vector<vec3> p;
    std::vector<uint16_t> pi, idx[L];
    std::vector<vec2> uv;
    std::vector<uint8_t> bone, w, ao, zone;  // four of bone and w each
    std::vector<Delta> d;
    std::vector<Finger> fingers;
    int nv[L], np[L];  // the corners a level needs are the first ones
  };
  struct Map {
    std::string name;
    int s, ch;
    float metre = 0;  // for maps that belong to the part of another
    std::vector<uint8_t> px;  // RGBA
  };
  enum Shape {
    S_FEM, S_HEAVY, S_THIN, S_MUSC, S_OLD, S_ASIAN, S_AFRICAN, S_FAT, S_OVAL, S_ROUND, S_SQUARE, S_TRIANG, S_WIDE, S_TALL, S_BROW, S_TEMPLE, S_BROWANG, S_BROWUP, S_EYESIZE, S_EYEGAP, S_EYETILT, S_EYEFOLD, S_EYEBAG, S_EYEDEEP, S_NOSEWIDE, S_NOSELONG, S_NOSEOUT,
    S_NOSEHUMP, S_NOSETIP, S_NOSTRIL, S_MOUTHWIDE, S_LIPUP, S_LIPLOW, S_MOUTHUP, S_LAUGH, S_CHEEKBONE, S_CHEEK, S_CHINWIDE, S_CHINTALL, S_CHINOUT, S_JAW, S_EARSIZE, S_EAROUT, S_DBLCHIN, S_NECKWIDE, S_MOUTHANG, S_BROWSOFT, S_SMILES, S_BLINK, S_OPEN, S_SMILE, S_PURSE, S_BROWMOVE, S_GRIP, S_N = S_GRIP + HP_N
  };
  enum Bone { B_PELVIS, B_SPINE, B_CHEST, B_NECK, B_HEAD, B_CLAV, B_UARM, B_UARM2, B_FARM, B_FARM2, B_HAND, B_THIGH = B_CLAV + 12, B_THIGH2, B_SHIN, B_FOOT, B_JAW = B_THIGH + 8, B_CAP, B_ELBOW, B_ROLL1, B_ROLL3, B_N = B_CAP + 8 };
  std::vector<Part> part;
  std::vector<Map> map;
  bool on = false;
  int find(const char *n) const {
    for (size_t i = 0; i < part.size(); i++)
      if (part[i].name == n) return (int)i;
    return -1;
  }
  int layer(const char *n) const {  // of uBody, as FS_SCENE counts them; the two face masks precede the clothes
    for (size_t i = 0; i < map.size(); i++)
      if (map[i].name == n) return (int)i + 6;
    return -1;
  }
  // A fingertip can turn through half a circle. Give its new normal the last word of its offset.
  static void fingers(Part &p) {
    const int n = (int)p.p.size();
    std::vector<vec3> pos(n), normal(n);
    std::vector<Finger> all(n);
    std::vector<bool> moving(n);
    const auto &I = p.idx[0];
    for (const Delta &d : p.d) if (d.id >= S_GRIP && d.id < S_N) {
      const int h = d.id - S_GRIP;
      for (int i = 0; i < n; ++i) {
        const vec3 v{d.d[i] * d.s, d.d[i + n] * d.s, d.d[i + 2*n] * d.s};
        if (dot(v,v) > 1.e-8f) moving[i] = true;
        pos[i] = p.p[i] + v, normal[i] = {};
        all[i].point = i, all[i].pose[h] = {v.x, v.y, v.z, 0};
      }
      for (size_t t = 0; t < I.size(); t += 3) {
        int a = p.pi[I[t]], b = p.pi[I[t+1]], c = p.pi[I[t+2]];
        const vec3 v = cross(pos[b] - pos[a], pos[c] - pos[a]);
        normal[a] += v, normal[b] += v, normal[c] += v;
      }
      for (int i = 0; i < n; ++i) {
        const vec3 v = norm(normal[i]);
        const auto byte = [](float x) { return int(clampf(128.5f + x * 127, 1, 255)); };
        all[i].pose[h].w = float(byte(v.x) | byte(v.y) << 8 | byte(v.z) << 16);
      }
    }
    for (int i = 0; i < n; ++i) if (moving[i]) p.fingers.push_back(all[i]);
  }
  bool read(const std::vector<uint8_t> &r) {
    size_t at = 0;
    const auto num = [&](auto &v) { if (at + sizeof v <= r.size()) memcpy(&v, &r[at], sizeof v); at += sizeof v; };
    const auto words = [&](size_t n, auto &&put) {  // differences, low bytes then high ones
      if (at + n * 2 > r.size()) { at = r.size() + 1; return; }
      uint16_t v = 0;
      for (size_t i = 0; i < n; i++) v = (uint16_t)(v + (r[at + i] | r[at + n + i] << 8)), put(i, v);
      at += n * 2;
    };
    const auto text = [&] { char n[13] = {}; if (at + 12 <= r.size()) memcpy(n, &r[at], 12); at += 12; return std::string(n); };
    char tag[4];
    uint16_t np, nt, ns, nb, nc, nk;
    num(tag), num(np), num(nt), num(ns), num(nb), num(nc), num(nk);
    if (memcmp(tag, "FCP3", 4) || ns != S_N || nb != B_N) return false;
    // The cage: points of the plain body of each sex and how they move with every shape. What is worn has no shapes of its own, it goes with the points near it.
    struct Cage { std::vector<vec3> p; std::vector<Delta> d; } cage[2];
    for (Cage &c : cage) {
      c.p.resize(nc);
      for (int a = 0; a < 3; a++) words(nc, [&](size_t i, uint16_t v) { (&c.p[i].x)[a] = (int16_t)v / 8192.f; });
      for (int k = 0; k < nk; k++) {
        Delta d;
        uint8_t id;
        num(id), num(d.s);
        if (at + nc * 3u > r.size()) return false;
        d.id = id, d.d.assign((const int8_t *)&r[at], (const int8_t *)&r[at] + nc * 3), at += nc * 3;
        c.d.push_back(std::move(d));
      }
    }
    const auto follow = [&](Part &q, const Cage &c) {
      const int n = (int)q.p.size(), K = 7;
      std::vector<int> at_(n * K);
      std::vector<float> w(n * K);
      for (int i = 0; i < n; i++) {
        std::pair<float, int> b[K + 1];
        int m = 0;
        for (int k = 0; k < nc; k++) {
          const vec3 e = q.p[i] - c.p[k];
          const float d = dot(e, e);
          if (m == K && d >= b[K - 1].first) continue;
          int z = m < K ? m++ : K - 1;
          for (; z && b[z - 1].first > d; z--) b[z] = b[z - 1];
          b[z] = {d, k};
        }
        float all = 0;
        const float far_ = sqrtf(b[m - 1].first);  // the last one counts for nothing, so that nothing jumps where another takes its place
        for (int k = 0; k < m; k++) { const float d = sqrtf(b[k].first), v = std::max(1e-5f, 1 - d / far_) / (d + .012f); at_[i * K + k] = b[k].second, w[i * K + k] = v, all += v; }
        for (int k = 0; k < m; k++) w[i * K + k] /= all;
      }
      std::vector<float> o(n * 3);
      for (const Delta &d : c.d) {
        if (&c == &cage[1] && d.id == S_FEM) continue;
        float top = 0;
        for (int a = 0; a < 3; a++)
          for (int i = 0; i < n; i++) {
            float v = 0;
            for (int k = 0; k < K; k++) v += d.d[a * nc + at_[i * K + k]] * w[i * K + k];
            o[a * n + i] = v * d.s, top = std::max(top, fabsf(v * d.s));
          }
        if (top < 8e-4f) continue;
        Delta e{d.id, top / 127, std::vector<int8_t>(n * 3)};
        for (int i = 0; i < n * 3; i++) e.d[i] = (int8_t)lroundf(o[i] / e.s);
        q.d.push_back(std::move(e));
      }
    };
    for (int k = 0; k < np && at < r.size(); k++) {
      Part q;
      uint8_t kind, two, tex, nd, goes;
      uint16_t n, c;
      vec3 lo;
      float sc;
      q.name = text();
      num(kind), num(two), num(tex), num(nd), num(goes), num(n), num(c), num(lo.x), num(lo.y), num(lo.z), num(sc), num(q.metre);
      q.kind = kind, q.two = two, q.tex = tex;
      uint16_t a[8];
      uint32_t ni[4];
      num(a), num(ni);
      for (int i = 0; i < L; i++) q.nv[i] = a[i], q.np[i] = a[4 + i];
      q.p.resize(n), q.pi.resize(c), q.uv.resize(c), q.bone.resize(n * 4), q.w.resize(n * 4);
      words(n, [&](size_t i, uint16_t v) { q.p[i].x = lo.x + v * sc; }), words(n, [&](size_t i, uint16_t v) { q.p[i].y = lo.y + v * sc; }), words(n, [&](size_t i, uint16_t v) { q.p[i].z = lo.z + v * sc; });
      words(c, [&](size_t i, uint16_t v) { q.pi[i] = v; });
      words(c, [&](size_t i, uint16_t v) { q.uv[i].x = v / 32768.f; }), words(c, [&](size_t i, uint16_t v) { q.uv[i].y = v / 32768.f; });
      if (at + n * 10u > r.size()) return false;
      for (int b = 0; b < 4; b++) {
        for (int i = 0; i < n; i++) q.bone[i * 4 + b] = r[at + i];
        for (int i = 0; i < n; i++) q.w[i * 4 + b] = r[at + n + i];
        at += n * 2;
      }
      q.ao.assign(&r[at], &r[at] + n), at += n;
      q.zone.assign(&r[at], &r[at] + n), at += n;
      for (int l = 0; l < L; l++) q.idx[l].resize(ni[l]), words(ni[l], [&](size_t i, uint16_t v) { q.idx[l][i] = v; });
      for (int i = 0; i < nd; i++) {
        Delta d;
        uint8_t id;
        num(id), num(d.s);
        if (at + n * 3u > r.size()) return false;
        d.id = id, d.d.assign((const int8_t *)&r[at], (const int8_t *)&r[at] + n * 3), at += n * 3;
        q.d.push_back(std::move(d));
      }
      // Use the opening shape to find the lower lip, chin and lower teeth
      // on the common mesh. The upper teeth stay with the head.
      if (q.name == "head" || q.kind == K_TEETH) for (const Delta &d : q.d) if (d.id == S_OPEN) {
        for (int i = 0; i < n; i++) {
          if (q.bone[4*i] != B_HEAD || q.w[4*i] != 255) continue;
          const int w = int(255 * smooth(.001f, .010f, -d.s * d.d[n+i]));
          if (w) q.bone[4*i+1] = B_JAW, q.w[4*i+1] = w, q.w[4*i] -= w;
        }
      }
      if (goes) follow(q, cage[goes - 1]);
      if (q.name == "arms") fingers(q);
      part.push_back(std::move(q));
    }
    for (int k = 0; k < nt && at < r.size(); k++) {
      Map m;
      uint16_t s;
      uint8_t ch;
      float q;
      m.name = text(), num(s), num(ch), num(q);
      m.s = s, m.ch = ch, m.px.assign((size_t)s * s * 4, 255);
      const int n = s / 8, N = n * n;
      if (at + (size_t)N * 65 * ch > r.size()) return false;
      static float C[8][8];
      for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++) C[i][j] = (i ? .5f : .35355339f) * cosf((2 * j + 1) * i * PI / 16);
      int zig[64], z = 0;
      for (int d = 0; d < 15; d++)
        for (int i = 0; i < 8; i++)
          if (d - i >= 0 && d - i < 8) zig[z++] = i * 8 + d - i;
      for (int c = 0; c < ch; c++) {
        std::vector<int> dc(N);
        words(N, [&](size_t i, uint16_t v) { dc[i] = (int16_t)v; });
        const int8_t *ac = (const int8_t *)&r[at];
        at += (size_t)N * 63;
        for (int b = 0; b < N; b++) {
          float f[64] = {}, t[64], o[64];
          const auto qt = [&](int e) { return q * (3 + 1.6f * (e / 8 + e % 8)); };
          f[0] = dc[b] * qt(0);
          bool flat_ = true;
          for (int e = 1; e < 64; e++)
            if (const int v = ac[(size_t)(e - 1) * N + b]) f[zig[e]] = v * qt(zig[e]), flat_ = false;
          if (flat_) std::fill(o, o + 64, f[0] / 8);
          else {
            for (int i = 0; i < 8; i++)
              for (int x = 0; x < 8; x++) {
                float v = 0;
                for (int j = 0; j < 8; j++) v += f[i * 8 + j] * C[j][x];
                t[i * 8 + x] = v;
              }
            for (int x = 0; x < 8; x++)
              for (int y = 0; y < 8; y++) {
                float v = 0;
                for (int i = 0; i < 8; i++) v += t[i * 8 + x] * C[i][y];
                o[y * 8 + x] = v;
              }
          }
          const int by = b / n * 8, bx = b % n * 8;
          for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++) m.px[((size_t)(by + y) * s + bx + x) * 4 + c] = (uint8_t)clampf(o[y * 8 + x] + 128.f, 0, 255);
        }
      }
      num(m.metre);
      map.push_back(std::move(m));
    }
    for (Part &q : part) hemmed(q);
    return on = at == r.size() && !part.empty();
  }
  // The drape left the hem of the coats in points: its line is drawn smooth, and the rows above it follow.
  template <class F>
  static void level(Part &q, const std::vector<char> &trunk, const F &root) {
    std::map<std::pair<int, int>, int> edge;
    const auto &I = q.idx[0];
    for (size_t t = 0; t < I.size(); t += 3)
      for (int e = 0; e < 3; e++) {
        const int a = q.pi[I[t + e]], b = q.pi[I[t + (e + 1) % 3]];
        edge[{std::min(a, b), std::max(a, b)}]++;
      }
    float lowest = 9;
    for (const auto &e : edge)
      if (e.second == 1) lowest = std::min(lowest, std::min(q.p[e.first.first].y, q.p[e.first.second].y));
    std::map<int, std::vector<int>> next;
    for (const auto &e : edge)
      if (const int a = e.first.first, b = e.first.second; e.second == 1 && q.p[a].y < lowest + .14f && q.p[b].y < lowest + .14f && trunk[root(a)] && trunk[root(b)]) next[a].push_back(b), next[b].push_back(a);
    std::map<int, vec3> now, was;
    for (const auto &v : next) now[v.first] = q.p[v.first];
    const auto pass = [&](float k) {
      was = now;
      for (const auto &v : next)
        if (v.second.size() == 2) now[v.first] = lerp(was[v.first], (was[v.second[0]] + was[v.second[1]]) * .5f, k);
    };
    for (int i = 0; i < 24; i++) pass(.5f), pass(-.52f);  // points go, the girth stays
    std::map<int, vec3> flat_ = now;
    for (int i = 0; i < 160; i++) pass(.5f);
    std::vector<vec3> d(q.p.size(), vec3{0, 0, 0});
    std::vector<char> set(q.p.size(), 0);
    for (const auto &v : now) d[v.first] = vec3{flat_[v.first].x, v.second.y, flat_[v.first].z} - q.p[v.first], set[v.first] = 1;
    for (int ring = 0; ring < 5; ring++) {
      std::map<int, std::pair<vec3, int>> add;
      for (const auto &e : edge)
        for (int s = 0; s < 2; s++)
          if (const int a = s ? e.first.second : e.first.first, b = s ? e.first.first : e.first.second; set[a] && !set[b]) {
            auto &x = add[b];
            if (!x.second) x.first = {0, 0, 0};
            x.first += d[a], x.second++;
          }
      for (const auto &x : add) d[x.first] = x.second.first * (.78f / x.second.second), set[x.first] = 1;
    }
    for (size_t i = 0; i < q.p.size(); i++) q.p[i] += d[i];
  }
  // Coats only. Below the armpits the trunk hangs together without its sleeves, whose own hems are left alone.
  static void hemmed(Part &q) {
    if (q.kind != K_CLOTH || (q.name.find("_coat") == q.name.npos && q.name.find("_parka") == q.name.npos && q.name.find("_puffer") == q.name.npos)) return;
    const int n = (int)q.p.size();
    std::vector<int> of(n);
    for (int i = 0; i < n; i++) of[i] = i;
    const auto root = [&](int i) { while (of[i] != i) i = of[i] = of[of[i]]; return i; };
    const auto low = [&](int i) { return q.p[i].y < 1.12f; };
    const auto &I = q.idx[0];
    for (size_t t = 0; t < I.size(); t += 3)
      for (int e = 0; e < 3; e++)
        if (const int a = q.pi[I[t + e]], b = q.pi[I[t + (e + 1) % 3]]; low(a) && low(b)) of[root(a)] = root(b);
    std::vector<char> trunk(n, 0);
    for (int i = 0; i < n; i++)
      if (low(i) && fabsf(q.p[i].z) < .06f) trunk[root(i)] = 1;
    level(q, trunk, root);
  }
  void load() {
    std::vector<uint8_t> r;
    if (const char *f = getenv("GRIDLOCK_PEOPLE")) {  // to try another file
      std::vector<uint8_t> z;
      if (FILE *h = fopen(f, "rb")) {
        uint8_t b[65536];
        for (size_t n; (n = fread(b, 1, sizeof b, h)) > 0;) z.insert(z.end(), b, b + n);
        fclose(h);
      }
      uint32_t n = 0;
      if (z.size() > 8) memcpy(&n, z.data(), 4);
      uLongf k = n;
      if (!n || n > 80u << 20) return;
      r.resize(n);
      if (uncompress(r.data(), &k, z.data() + 4, (uLong)z.size() - 4) != Z_OK || k != n) r.clear();
    } else
      r = PEOPLE_PACK.open();
    if (!read(r)) fprintf(stderr, "people cannot be read\n"), part.clear(), map.clear(), on = false;
  }
  // Frames in the order of tools/people/rig.py, then the helpers in arms.py.
  typedef mat4 M;
  static M fr(vec3 x, vec3 y, vec3 z, vec3 p) {
    M r;
    r.m[0] = x.x, r.m[1] = x.y, r.m[2] = x.z, r.m[4] = y.x, r.m[5] = y.y, r.m[6] = y.z, r.m[8] = z.x, r.m[9] = z.y, r.m[10] = z.z, r.m[12] = p.x, r.m[13] = p.y, r.m[14] = p.z;
    return r;
  }
  static M yz(vec3 y, vec3 z, vec3 p) {
    y = norm(y), z = norm(projPlane(z, y));
    return fr(cross(y, z), y, z, p);
  }
  // Carry a transverse axis round a bend without twisting it.
  static vec3 swing(vec3 a, vec3 b, vec3 z) {
    const vec3 v = cross(a, b);
    return norm(projPlane(z + cross(v, z) + cross(v, cross(v, z)) / std::max(.001f, 1 + dot(a, b)), b));
  }
  static vec3 halfway(vec3 a, vec3 b, vec3 axis, float side) {
    // At a half turn the sum has lost its direction.
    return dot(a, b) < -.9998f ? norm(cross(axis, a)) * side : norm(a + b);
  }
  // The same frame holds the fingers and whatever is in them.
  static M palm(const Skel &s, int q, vec3 fallback = {0, 0, 1}) {
    const float o = q ? 1.f : -1.f;
    const vec3 h = s.j[q ? J_HAR : J_HAL], f = norm(h - s.j[q ? J_ELR : J_ELL]);
    const vec3 pm = s.j[q ? J_PMR : J_PML] - h, transverse = projPlane(pm, f);
    const vec3 w = len(transverse) > .001f ? norm(transverse) * -o : fallback;
    const float flex = clampf(dot(pm, f) / std::max(.018f, len(transverse)), -.70f, .70f);
    return yz(-(f + w * (o * flex)), w, h);
  }
  // The wrist changes the angle of the hand as it approaches the grip.
  static void grasp(Skel &s, int q, vec3 centre, vec3 pm, vec3 pole, vec3 offset, float scale) {
    const int a = q ? J_SHR : J_SHL;
    vec3 &h = s.j[a+2], &p = s.j[q ? J_PMR : J_PML];
    for (int pass = 0; pass < 3; pass++) {
      p = h + pm;
      h = centre - xdir(palm(s,q),offset) * scale;
      s.j[a+1] = ik2(s.j[a],h,UARM*scale,FARM*scale,pole);
    }
    p = h + pm;
  }
  static void frames(const Skel &s, M *F) {
    const vec3 *j = s.j;
    const vec3 hr = norm(j[J_HIPR] - j[J_HIPL]), sr = norm(j[J_SHR] - j[J_SHL]), up = norm(j[J_CHEST] - j[J_PELVIS]), nu = norm(j[J_NECK] - j[J_CHEST]), fw = norm(j[J_LOOK] - j[J_HEAD]), hu = norm(j[J_HEAD] - j[J_NECK]), hz = norm(cross(fw, hu));
    F[B_PELVIS] = yz(up, hr, j[J_PELVIS]), F[B_SPINE] = yz(up + nu * .25f, hr + sr, (j[J_PELVIS] + j[J_CHEST]) * .5f), F[B_CHEST] = yz(nu + up * .5f, sr, j[J_CHEST]), F[B_NECK] = yz(hu, sr + hz, j[J_NECK]);
    const vec3 hy = norm(projPlane(hu, fw));
    F[B_HEAD] = F[B_JAW] = fr(fw, hy, cross(fw, hy), j[J_HEAD]);
    if (gHeadless) F[B_HEAD] = F[B_JAW] = F[B_NECK] = fr(fw * .001f, hy * .001f, cross(fw, hy) * .001f, j[J_NECK]);
    const float *c = F[B_CHEST].m;
    const vec3 cx{c[0], c[1], c[2]}, cy{c[4], c[5], c[6]}, cz{c[8], c[9], c[10]};
    for (int q = 0; q < 2; q++) {
      const float o = q ? 1.f : -1.f;
      const vec3 S = j[q ? J_SHR : J_SHL], E = j[q ? J_ELR : J_ELL], H = j[q ? J_HAR : J_HAL], c0 = j[J_CHEST] + cy * .07f + cz * (o * .02f) + cx * .02f, out = norm(S - c0) * o, fx = norm(cross(cy, out));
      const int b = B_CLAV + q * 6;
      F[b] = fr(fx, norm(cross(out, fx)), out, S);
      const vec3 u = norm(E - S), f = norm(H - E), h = cross(u, f);
      const int cap = B_CAP + q * 4;
      // The deltoid rolls with the lift, but hardly with the turn of the elbow.
      const vec3 guide = (cz * o + cx * .35f) * (.42f * smooth(.52f, .98f, dot(u, cy)));
      const vec3 lift = norm(u - cy + guide), shoulder = swing(-cy, lift, cz), neutral = swing(lift, u, shoulder);
      F[cap] = yz(-lift, shoulder, S);
      // A straight arm has no reliable hinge. Fade in the pole as it bends.
      const float bend = dot(u, f), k = smooth(.998f, .875f, bend);
      const vec3 hinge = len(h) > 1.e-5f ? norm(h) : neutral;
      const vec3 mid = halfway(neutral, hinge, u, -o);
      const vec3 z1 = k < .5f ? norm(lerp(neutral, mid, k*2)) : norm(lerp(mid, hinge, k*2-1));
      const vec3 along = bend < -.9998f ? norm(cross(z1, u)) : norm(u + f);
      // When the palm nears the shoulder the two sides of the fold bear on one another.
      const float close = smooth(-.28f, -.98f, bend);
      const vec3 space = along * (.057f * len(H - E) * close);
      F[b + 1] = yz(-u, halfway(neutral, z1, u, -o), S);
      F[b + 2] = yz(-u, z1, (S + E) * .5f - space);
      const vec3 back = cross(along, z1);
      F[cap + 1] = yz(-along, swing(u, along, z1), E + back * (.004f * (1-bend)));
      for (int i = 0; i < 3; i++) F[cap + 1].m[4+i] *= 1 - .69f * close;

      // Pronation builds up from the elbow. Let the wrist itself bend into the palm plane.
      const vec3 zf = bend < -.9998f ? norm(projPlane(z1, f)) : swing(u, f, z1);
      F[b + 5] = palm(s, q, zf);
      const vec3 w = norm(projPlane(xdir(F[b + 5], {0, 0, 1}), f));
      const vec3 half = halfway(zf, w, f, -o);
      F[b + 3] = yz(-f, zf, E + space);
      F[cap + 2] = yz(-f, zf + half, lerp(E, H, .25f) + space);
      F[b + 4] = yz(-f, half, (E + H) * .5f + space * .55f);
      F[cap + 3] = yz(-f, half + w, lerp(E, H, .75f));
      const vec3 P = j[q ? J_HIPR : J_HIPL], K = j[q ? J_KNR : J_KNL], A = j[q ? J_ANR : J_ANL], tf = norm(j[q ? J_TOER : J_TOEL] - A), ft = norm(cross(tf, norm(A - j[q ? J_SOR : J_SOL])));
      const int t = B_THIGH + q * 4;
      const vec3 v = norm(K - P), g = norm(A - K), hk = cross(g, v);
      const float sk = len(hk), kk = smooth(.06f, .3f, sk);
      const vec3 yt = norm(projPlane(hr, v));
      vec3 kn = sk > 1e-6f ? norm(projPlane(hk * (1 / sk), v)) : yt;
      if (dot(kn, yt) < 0) kn = yt;
      const vec3 y1 = norm(yt * (1 - kk) + kn * kk);
      F[t] = yz(-v, yt * .6f + y1 * .4f, P), F[t + 1] = yz(-v, y1, (P + K) * .5f), F[t + 2] = yz(-g, norm(projPlane(y1, g)) * .7f + norm(projPlane(ft, g)) * .3f, K);
      const vec3 fu = norm(cross(ft, tf));
      F[t + 3] = fr(tf, fu, norm(cross(tf, fu)), A);
    }
  }
  // The pose the parts are in.
  static Skel stand(bool fem) {
    Skel s;
    vec3 *j = s.j;
    const float shw = fem ? .156f : .177f;
    const vec3 U{0, 1, 0}, X{1, 0, 0}, Z{0, 0, 1};
    j[J_PELVIS] = {0, .958f, 0};
    const vec3 sp = norm(U + X * .045f), nk = norm(sp + U * .5f);
    j[J_CHEST] = j[J_PELVIS] + sp * .36f, j[J_NECK] = j[J_CHEST] + nk * .138f + X * .010f, j[J_HEAD] = j[J_NECK] + norm(nk + U * .8f + X * .41f) * .131f, j[J_LOOK] = j[J_HEAD] + X * .2f;
    for (int q = 0; q < 2; q++) {
      const float o = q ? 1.f : -1.f;
      const vec3 S = j[J_CHEST] + nk * .047f + Z * (o * shw), E = S + norm(Z * (o * .20f) - U) * .268f, H = E + norm(Z * (o * .13f) + X * .22f - U) * .256f;
      j[q ? J_SHR : J_SHL] = S, j[q ? J_ELR : J_ELL] = E, j[q ? J_HAR : J_HAL] = H, j[q ? J_PMR : J_PML] = H - norm(Z * o - X * .35f) * .07f;
      const vec3 P = j[J_PELVIS] + Z * (o * .095f) - U * .03f;
      vec3 A{-.005f, ANKLE, o * .102f};
      j[q ? J_HIPR : J_HIPL] = P, j[q ? J_KNR : J_KNL] = ik2(P, A, THIGH, SHIN, X + Z * (o * .1f));
      j[q ? J_ANR : J_ANL] = A, j[q ? J_TOER : J_TOEL] = A + norm(X + Z * (o * .12f)) * .15f, j[q ? J_SOR : J_SOL] = A - U * ANKLE;
    }
    return s;
  }
  static M inv(const M &a) {  // of a frame
    M r;
    const float *m = a.m;
    for (int i = 0; i < 3; i++)
      for (int k = 0; k < 3; k++) r.m[k * 4 + i] = m[i * 4 + k];
    for (int i = 0; i < 3; i++) r.m[12 + i] = -(m[i * 4] * m[12] + m[i * 4 + 1] * m[13] + m[i * 4 + 2] * m[14]);
    return r;
  }
  // From the parts as they lie in the file to this skeleton. grown: his size; along each limb he is as long as the skeleton says.
  static void bones(const Skel &s, bool fem, float grown, M *out) {
    static M back[2][B_N];
    static Skel st[2];
    static bool done = false;
    if (!done) {
      for (int f = 0; f < 2; f++) {
        st[f] = stand(f);
        M F[B_N];
        frames(st[f], F);
        for (int b = 0; b < B_N; b++) back[f][b] = inv(F[b]);
      }
      done = true;
    }
    M F[B_N];
    frames(s, F);
    const vec3 *j = s.j, *r = st[fem].j;
    const auto k = [&](int a, int b) { return clampf(len(j[a] - j[b]) / len(r[a] - r[b]), grown * .75f, grown * 1.2f); };
    for (int b = 0; b < B_N; b++) {
      float y = grown;
      if (b <= B_CHEST) y = k(J_PELVIS, J_NECK);
      else if (b == B_NECK) y = k(J_NECK, J_HEAD);
      else if (b < B_THIGH) {
        const int q = (b - B_CLAV) / 6, e = (b - B_CLAV) % 6;
        if (e == 1 || e == 2) y = q ? k(J_SHR, J_ELR) : k(J_SHL, J_ELL);
        if (e == 3 || e == 4) y = q ? k(J_ELR, J_HAR) : k(J_ELL, J_HAL);
      } else if (b < B_JAW) {
        const int q = (b - B_THIGH) / 4, e = (b - B_THIGH) % 4;
        if (e < 2) y = q ? k(J_HIPR, J_KNR) : k(J_HIPL, J_KNL);
        if (e == 2) y = q ? k(J_KNR, J_ANR) : k(J_KNL, J_ANL);
      } else if (b >= B_CAP && (b - B_CAP) % 4 >= 2) {
        y = b < B_CAP + 4 ? k(J_ELL, J_HAL) : k(J_ELR, J_HAR);
      }
      for (int i = 0; i < 3; i++) F[b].m[i] *= grown, F[b].m[4 + i] *= y, F[b].m[8 + i] *= grown;
      out[b] = F[b] * back[fem][b];
    }
  }
};
static BodyKit bodyKit;

// Somebody dressed: his parts mixed and coloured once, then only bent every frame.
struct Figure {
  struct Wear {
    int part;
    vec3 col;
    uint8_t a = 0, b = 0, k = 0;  // for FS_SCENE, see person() there
    int from = 0, to = 255;       // which zones of it show
    float puff = 0;               // out along the normal
    float cut = 0;                // nothing below this height: trousers become shorts
    float lo = -1, hi = 9;        // skin only between these heights: the rest is under shoes and skirt, and would come through where they bend
    float tuck = 0;               // from this height up it is pulled in, under what hangs over it
    int shade = -1;               // scalp and lip colours on the head, otherwise the zone
    bool in = false;              // of the head: the chest keeps clear of a closed top
    bool over = false;            // worn over a coat: puff moves it away from the trunk as it is, a strap must not swell
    bool under = false;           // drawn with something else worn under it, in
    vec3 col2, col3;              // these colours: zones 128 and 129
    int onto = -1;                // lies on this one of wear, whatever build and folds do to it, and moves along
    bool top = false;
    bool bib = false;             // just the front of a tee inside an open shirt
    float ease = 0;               // extra room below the seat
    bool boot = false, socks = false;
    uint8_t bands = 0;            // of a fire fighter's suit: 1 coat, 2 trousers
  };
  struct Level {
    Skinning::Ref gpu;
    std::vector<vec3> p, n;
    std::vector<uint8_t> bone, w;
    std::vector<uint32_t> pi, i;
    std::vector<Vtx> v;
    struct Loose { uint32_t p, i, j; float off; };  // corner that hangs round the thighs; or, off 0: cloth from p on, corners i to j of the triangles
    std::vector<Loose> loose, cloth;
    struct Face { int id; std::vector<std::pair<uint32_t, vec3>> d; };
    std::vector<Face> face;
    const BodyKit::Part *arms = nullptr;
    int wrist = 0, armPoints = 0;
    vec3 bridge{}, ear{}, lobe{}, helix{}, nostril{}, septum{};
    float lens = 0;
    int eye[2] = {}, teeth[2] = {};  // corners of the eyes, for where they look; places of the teeth, which are there only while the mouth is open
    bool legs = false, skirt = false, coat = false, apron = false, scarf = false, ready = false;
    long used = 0;
    size_t bytes() const { return p.capacity() * 2 * sizeof(vec3) + bone.capacity() * 2 + (pi.capacity() + i.capacity()) * 4 + v.capacity() * sizeof(Vtx); }
  } l[BodyKit::L];
  std::vector<Wear> wear;
  float mix[BodyKit::S_N] = {};
  bool fem = false;
  int under = 0;  // shape of the hat over the hair
  float grown = 1, tilt = 0;
  uint64_t key = 0;
  long used = 0;
  // Where a line that runs level from front (side 1) or back (-1) meets a garment: how far out, and the corner next to it.
  struct Laid { const BodyKit::Part *P; const vec3 *p; int q; };
  static bool meets(const Laid &g, float y, float z, float side, float &x, int &near) {
    const auto &I = g.P->idx[g.q];
    bool any = false;
    for (size_t t = 0; t < I.size(); t += 3) {
      const int k[3] = {g.P->pi[I[t]], g.P->pi[I[t + 1]], g.P->pi[I[t + 2]]};
      const vec3 a = g.p[k[0]], b = g.p[k[1]], c = g.p[k[2]];
      if (y < std::min(a.y, std::min(b.y, c.y)) || y > std::max(a.y, std::max(b.y, c.y)) || z < std::min(a.z, std::min(b.z, c.z)) || z > std::max(a.z, std::max(b.z, c.z))) continue;
      const float d = (b.y - a.y) * (c.z - a.z) - (b.z - a.z) * (c.y - a.y);
      if (fabsf(d) < 1e-12f) continue;
      const float v = ((y - a.y) * (c.z - a.z) - (z - a.z) * (c.y - a.y)) / d, w = ((b.y - a.y) * (z - a.z) - (b.z - a.z) * (y - a.y)) / d;
      if (v < 0 || w < 0 || v + w > 1) continue;
      const float at = a.x + (b.x - a.x) * v + (c.x - a.x) * w;
      if (any && at * side <= x * side) continue;
      any = true, x = at, near = v > .5f ? k[1] : w > .5f ? k[2] : k[0];
    }
    return any;
  }
  static int armWeight(const BodyKit::Part &p, int i) {
    int arm = 0;
    for (int j = 4*i; j < 4*i+4; ++j) {
      const int b = p.bone[j];
      if ((b >= BodyKit::B_CLAV && b < BodyKit::B_THIGH && (b - BodyKit::B_CLAV) % 6) || b >= BodyKit::B_CAP)
        arm += p.w[j];
    }
    return arm;
  }
  // A taut strap bridges the hollows between folds. Take the outline at each height, sleeves excluded.
  static void straps(const Laid &g, const BodyKit::Part &P, vec3 *p, bool apron) {
    const bool pack=P.name=="backpack";
    const int rows=16, around=24;
    float depth[rows][around]={};
    vec3 dir[around];
    for (int k=0;k<around;k++) {
      const float a=k*(6.2831853f/around);
      dir[k]={cosf(a),0,sinf(a)};
    }
    for (int i=0;i<g.P->np[g.q];i++) {
      const vec3 a=g.p[i];
      if (a.y<.930f || a.y>1.447f) continue;
      if (armWeight(*g.P,i)>68) continue;
      const float h=(a.y-.97f)/.03f;
      for (int row=std::max(0,int(h)-1);row<=std::min(rows-1,int(h)+2);row++) {
        const float penalty=.005f*(row-h)*(row-h);
        for (int k=0;k<around;k++) depth[row][k]=std::max(depth[row][k],dot(a,dir[k])-penalty);
      }
    }
    for (int i=0;i<P.np[g.q];i++) {
      const vec3 a=P.p[i];
      const bool bib=apron && P.zone[i]<78;
      if ((!apron && P.zone[i]<78) || a.y>1.459f || a.y<.906f) continue;
      const vec3 plane{p[i].x,0,p[i].z};
      const float r=len(plane);
      if (r<.04f) continue;
      const vec3 d=plane/r;
      const float h=clampf((p[i].y-.97f)/.03f,0,rows-1.001f);
      const int row=int(h);
      float limit=.31f;
      for (int k=0;k<around;k++) {
        const float reach=lerp(depth[row][k],depth[row+1][k],h-row);
        const float c=dot(d,dir[k]);
        if (bib) {
          if (dir[k].x>.22f) limit=std::min(limit,(reach-dir[k].z*p[i].z)/dir[k].x);
        } else if (c>.32f) limit=std::min(limit,reach/c);
      }
      if (bib) {
        // Let the panel clear the shirt without pulling the two edges apart.
        p[i].x+=smooth(.906f,.989f,a.y)*clampf(limit+.014f-p[i].x,0,.052f);
        continue;
      }
      float contact=smooth(1.008f,1.078f,a.y);
      if (apron) contact=a.y<1.15f ? smooth(.118f,.056f,a.x) : smooth(1.214f,1.254f,a.y);
      if (pack) contact=smooth(-.106f,-.038f,a.x);
      const float top=apron ? smooth(1.445f,1.399f,a.y) : smooth(1.460f,1.405f,a.y);
      const float t=contact*top*smooth(.063f,.091f,limit);
      // Allow for the thickness of the pad and the binding.
      const float gap=apron ? .009f : pack ? .016f : .014f;
      p[i]+=d*(t*clampf(limit+gap-r,-.043f,.053f)*(pack ? .74f : 1.f));
    }
  }
  // A tie rests on the high points of the shirt. Keep the two edges level across folds.
  static void necktie(const Laid &g, const BodyKit::Part &P, vec3 *p) {
    float depth[25]={};
    for (int row=0;row<25;row++) {
      const float y=.96f+.02f*row;
      float x=0;
      for (int k=0;k<g.P->np[g.q];k++) {
        const vec3 a=g.p[k];
        if (fabsf(a.z)>.044f || fabsf(y-a.y)>.06f) continue;
        x=std::max(x,a.x-13*(y-a.y)*(y-a.y));
      }
      depth[row]=lerp(std::max(.096f,x),.105f+.006f*smooth(1.41f,1.38f,y),smooth(1.38f,1.43f,y));
    }
    for (int i=0;i<P.np[g.q];i++) {
      const vec3 a=P.p[i];
      float h=clampf((a.y-.96f)*50,0,23.999f);
      int j=int(h);
      p[i]={lerp(depth[j],depth[j+1],h-j)+.010f+a.x-.12f,a.y,a.z};
    }
  }
  // Anchor each button to the outside of the coat after fitting it.
  static void buttons(Level &o, const BodyKit::Part &part, int q, uint32_t p0, bool chef) {
    for (int row = 0; row < (chef ? 3 : 4); ++row) for (float side : {-1.f, 1.f}) {
      const float y = chef ? 1.379f-.052f*row : 1.295f-.103f*row;
      const float z = side*(chef ? .045f : .061f-.005f*row);
      float x = 0;
      int k = 0;
      if (!meets({&part, o.p.data()+p0, q}, y, z, 1, x, k) || x < .04f) continue;
      const vec3 n = norm(vec3{1,0,0} + o.n[p0+k]*.7f);
      const vec3 across = norm(cross(n,{0,1,0})), up = cross(across,n);
      uint8_t bone[4], weights[4];
      memcpy(bone, o.bone.data()+4*(p0+k), 4);
      memcpy(weights, o.w.data()+4*(p0+k), 4);
      const uint32_t v = (uint32_t)o.v.size();
      const int count = q ? 7 : 12;
      for (int i=-1; i<2*count; i++) {
        const float a = TAU*i/count;
        const vec3 r = i<0 ? vec3{0,0,0} : up*cosf(a)+across*sinf(a);
        const vec3 p = vec3{x,y,z} + n*(i<0 ? .006f : i<count ? .003f : -.002f) + r*(chef ? .0068f : .0087f);
        Vtx corner{};
        corner.c[0]=230, corner.c[1]=177, corner.c[2]=74, corner.c[3]=255;
        // Draw the dome in the same pass as the cloth underneath.
        corner.m[0]=M_BODY, corner.m[1]=chef ? 4 : 2, corner.m[3]=4;
        if (chef) corner.c[0]=26, corner.c[1]=25, corner.c[2]=23;
        o.pi.push_back((uint32_t)o.p.size()), o.v.push_back(corner);
        o.p.push_back(p), o.n.push_back(norm(n*(i<count ? .86f : .10f)+r*.85f));
        o.bone.insert(o.bone.end(),bone,bone+4), o.w.insert(o.w.end(),weights,weights+4);
      }
      for (int i=0; i<count; ++i) {
        const uint32_t a=v+1+i, b=v+1+(i+1)%count;
        o.i.insert(o.i.end(), {v,a,b,a,a+count,b,b,a+count,b+count});
      }
    }
  }
  // Bands and letters that shine back are cut out of the cloth and laid a little over it, so that they bend with it.
  static void shine(Level &o, const BodyKit::Part &P, int q, uint32_t p0, int kind) {
    const vec3 lime{.50f, .60f, .05f}, bright{.60f, .62f, .62f};
    const auto put = [&](vec3 p, vec3 n, const uint8_t *bone, const uint8_t *w, vec3 col, bool bare) {
      Vtx v;
      v.p = v.n = {0, 0, 0}, v.uv = {0, 0};
      v.c[0] = MB::b8(col.x), v.c[1] = MB::b8(col.y), v.c[2] = MB::b8(col.z), v.c[3] = 255;
      v.m[0] = M_PLAIN, v.m[1] = bare ? 90 : 190, v.m[2] = v.m[3] = 0;
      o.pi.push_back((uint32_t)o.p.size()), o.v.push_back(v), o.p.push_back(p), o.n.push_back(n);
      o.bone.insert(o.bone.end(), bone, bone + 4), o.w.insert(o.w.end(), w, w + 4);
      return (uint32_t)o.v.size() - 1;
    };
    struct C { vec3 p, n; float y; uint8_t bone[4], w[4]; };
    const auto mid = [](const C &a, const C &b, float t) {
      C r;
      r.p = lerp(a.p, b.p, t), r.n = norm(lerp(a.n, b.n, t)), r.y = lerp(a.y, b.y, t);
      float k[BodyKit::B_N] = {};
      for (int i = 0; i < 4; i++) k[a.bone[i]] += a.w[i] * (1 - t), k[b.bone[i]] += b.w[i] * t;
      float v[4], all = 0;
      for (int i = 0; i < 4; i++) {
        float *b_ = std::max_element(k, k + BodyKit::B_N);
        r.bone[i] = (uint8_t)(b_ - k), v[i] = *b_, all += *b_, *b_ = 0;
      }
      int left = 255;
      for (int i = 1; i < 4; i++) r.w[i] = (uint8_t)(v[i] / all * 255), left -= r.w[i];
      r.w[0] = (uint8_t)left;
      return r;
    };
    const auto band = [&](float y0, float y1, bool arm, float out, vec3 col, bool bare) {
      const auto &I = P.idx[q];
      std::vector<C> f, g;
      for (size_t t = 0; t < I.size(); t += 3) {
        f.clear();
        int arms = 0;
        for (int e = 0; e < 3; e++) {
          const int k = P.pi[I[t + e]];
          C c;
          c.p = o.p[p0 + k], c.n = o.n[p0 + k], c.y = P.p[k].y;
          memcpy(c.bone, &o.bone[(p0 + k) * 4], 4), memcpy(c.w, &o.w[(p0 + k) * 4], 4);
          int a = 0;
          for (int i = 0; i < 4; i++) a += ((c.bone[i] > BodyKit::B_CLAV && c.bone[i] < BodyKit::B_THIGH) || c.bone[i] >= BodyKit::B_CAP) ? c.w[i] : 0;
          arms += a > 127, f.push_back(c);
        }
        if ((arms > 1) != arm) continue;
        for (int s = 0; s < 2 && !f.empty(); s++) {
          const auto in = [&](const C &c) { return s ? y1 - c.y : c.y - y0; };
          g.clear();
          for (size_t i = 0; i < f.size(); i++) {
            const C &a = f[i], &b = f[(i + 1) % f.size()];
            const float u = in(a), v = in(b);
            if (u >= 0) g.push_back(a);
            if ((u >= 0) != (v >= 0)) g.push_back(mid(a, b, u / (u - v)));
          }
          f.swap(g);
        }
        if (f.size() < 3) continue;
        uint32_t v0 = 0;
        for (size_t i = 0; i < f.size(); i++) {
          const uint32_t v = put(f[i].p + f[i].n * out, f[i].n, f[i].bone, f[i].w, col, bare);
          if (!i) v0 = v;
          if (i > 1) o.i.push_back(v0), o.i.push_back(v - 1), o.i.push_back(v);
        }
      }
    };
    const auto pair = [&](float y, bool arm) { band(y - .031f, y + .031f, arm, .003f, lime, false), band(y - .012f, y + .012f, arm, .0045f, bright, true); };
    if (kind == 2) return pair(.27f, false);
    pair(.93f, false), pair(1.22f, false), pair(.95f, true);
    if (q > 2) return;
    // FIRE across the shoulders: strokes of (letter, from x y, to x y)
    static const float A[][5] = {{0, 0, 0, 0, 1}, {0, 0, 1, .62f, 1}, {0, 0, .52f, .5f, .52f}, {1, 0, 0, 0, 1}, {2, 0, 0, 0, 1}, {2, 0, 1, .52f, .94f}, {2, .52f, .94f, .52f, .58f}, {2, 0, .5f, .52f, .58f}, {2, .26f, .5f, .60f, 0}, {3, 0, 0, 0, 1}, {3, 0, 1, .62f, 1}, {3, 0, .52f, .5f, .52f}, {3, 0, 0, .62f, 0}}, at[] = {-.094f, -.030f, .004f, .070f};
    const float h = .070f, w = .0068f;
    const std::vector<vec3> now(o.p.begin() + p0, o.p.begin() + p0 + P.np[q]);
    const Laid g{&P, now.data(), q};
    for (auto &a : A) {
      const float x0 = at[(int)a[0]] + a[1] * h, x1 = at[(int)a[0]] + a[3] * h, y0 = 1.315f + a[2] * h, y1 = 1.315f + a[4] * h, dx = x1 - x0, dy = y1 - y0, l = std::max(1e-4f, sqrtf(dx * dx + dy * dy)), nx = dy / l * w, ny = -dx / l * w;
      uint32_t v[3][2];
      bool all = true;
      for (int i = 0; i < 3; i++)
        for (int e = 0; e < 2; e++) {
          const float z = lerp(x0, x1, i * .5f) + (e ? nx : -nx), y = lerp(y0, y1, i * .5f) + (e ? ny : -ny);
          float x = 0;
          int k = 0;
          if (!meets(g, y, z, -1, x, k)) { all = false; continue; }
          uint8_t bn[4], bw[4];
          memcpy(bn, &o.bone[(p0 + k) * 4], 4), memcpy(bw, &o.w[(p0 + k) * 4], 4);
          v[i][e] = put({x - .005f, y, z}, {-1, 0, 0}, bn, bw, bright, true);
        }
      if (!all) continue;
      for (int i = 0; i < 2; i++) o.i.insert(o.i.end(), {v[i][0], v[i][1], v[i + 1][1], v[i][0], v[i + 1][1], v[i + 1][0]});
    }
  }
  // Gather the back from the seat as the heel rises.
  static void gather(mat4 &rear, const mat4 &thigh, float bend) {
    rear = thigh;
    const float take = std::min(.78f, .37f*bend + .10f*smooth(.025f,.23f,bend));
    for (int i=0;i<3;i++) {
      const float d = take * rear.m[4+i];
      rear.m[12+i] += .82f*d;
      rear.m[4+i] -= d;
    }
  }
  // Only skirts and shorts need a kneecap and a free hem.
  enum { PATELLA = BodyKit::B_N, CALF = PATELLA + 2, EDGE = CALF + 2 };
  static int knees(const Level &o, const Skel &s, float size, mat4 *B) {
    if (!o.legs) return PATELLA;
    const vec3 *j = s.j, belt = norm(j[J_HIPR]-j[J_HIPL]);
    for (int q : {0,1}) {
      const int h = q ? J_HIPR : J_HIPL;
      const vec3 k = j[h+1], down = norm(k-j[h]), shin = norm(j[h+2]-k);
      const vec3 axis = norm(down+shin+cross(belt,down)*.009f), side = norm(projPlane(belt,axis));
      const float sign = q ? 1.f : -1.f, bend = smooth(.95f,-.16f,dot(down,shin));
      const vec3 centre{.038f,.500f,.102f*sign};
      const vec3 front = cross(side,axis);
      B[PATELLA+q] = BodyKit::fr(front*size,-axis*(size*(1-.51f*bend)),side*size,k+front*(.011f*bend*size))*mTrans(-centre);
      // The upper calf flattens against the thigh in deep flexion.
      mat4 &calf = B[CALF+q];
      calf = B[BodyKit::B_SHIN+4*q];
      const float press = smooth(-.25f,-.79f,dot(down,shin))*.049f;
      for (int i=0;i<3;i++) calf.m[12+i]+=press*calf.m[i];
      if (o.skirt) {
        gather(B[EDGE+q],B[BodyKit::B_THIGH2+4*q],1-dot(down,shin));
        continue;
      }
      const vec3 z = norm(projPlane(belt,down)), x = cross(z,down);
      const vec3 hinge = projPlane(-shin,down);
      const float turn = 1-dot(down,shin);
      const vec3 forward = norm(hinge + cross(belt,down)*.11f);
      const float slope = .34f*turn;
      const float ride = .034f*turn;
      const vec3 lift = down*slope;
      B[EDGE+q] = BodyKit::fr((x+lift*dot(x,forward))*size, -down*size,
                              (z+lift*dot(z,forward))*size,k-down*(ride*size))*mTrans(-centre);
    }
    return EDGE+2;
  }
  // Follow the stride even when playing back without a clock.
  static int tails(const Level &o, const Skel &s, mat4 *B, int at) {
    if (!o.scarf && !o.apron) return at;
    const vec3 *j=s.j, up=norm(j[J_CHEST]-j[J_PELVIS]), side=norm(j[J_HIPR]-j[J_HIPL]), front=norm(cross(up,side));
    float lift[2];
    for (int q : {0,1}) {
      const int h=q ? J_HIPR : J_HIPL;
      const vec3 thigh=j[h+1]-j[h];
      lift[q]=clampf(atan2f(dot(thigh,front),-dot(thigh,up)),-.09f,1.95f);
    }
    const float swing=clampf(lift[0]-lift[1],-1,1);
    if (o.scarf) {
      const vec3 p{.180f,1.291f,.043f};
      const float lean=std::max(0.f,-front.y), billow=.041f*fabsf(swing)+.35f*lean;
      const float trail=clampf(j[J_ANL].y-j[J_ANR].y,-.23f,.23f);
      const float sway=.018f*swing-.046f*trail+.34f*dot(up,side);
      B[at]=B[BodyKit::B_CHEST]*mTrans(p)*mQuat(qaxis({1,0,0},sway))*mQuat(qaxis({0,0,1},billow))*mTrans(-p);
      const vec3 tip{.193f,1.174f,.048f};
      B[at+1]=B[at]*mTrans(tip)*mQuat(qaxis({1,0,0},sway*.75f))*mQuat(qaxis({0,0,1},lean*.45f-billow*.53f))*mTrans(-tip);
      at+=2;
    }
    if (o.apron) {
      const vec3 p{.067f,.954f,0}, edge{.158f,.788f,0};
      const float liftBoth=std::max(lift[0],lift[1]);
      const float seated=smooth(.88f,1.37f,std::min(lift[0],lift[1]));
      const float lean=std::max(0.f,-front.y);
      for (int q : {0,1}) {
        // The top rests against the thigh. The last handspan turns back down.
        const float reach=lift[q]*.42f+liftBoth*.58f;
        const float pitch=std::max(.012f+lean*.58f,reach-.136f+.159f*seated);
        const float hang=std::min(.183f,pitch*.44f)*(1-seated)+.029f*swing;
        B[at+q]=B[BodyKit::B_PELVIS]*mTrans(p)*mQuat(qaxis({0,0,1},pitch))*mTrans(-p);
        B[at+2+q]=B[at+q]*mTrans(edge)*mQuat(qaxis({0,0,1},-hang))*mTrans(-edge);
      }
      at+=4;
    }
    return at;
  }
  static void weights(Level &o, int i, const int *joint, const float *weight) {
    // The draw loop stops at the first empty slot.
    float sum=0;
    int used=0, at=i*4;
    for (int c=0;c<4;c++) {
      sum+=weight[c];
      int next=c==3 ? 255 : (int)(255*sum+.5f);
      if (next>used) o.bone[at]=joint[c], o.w[at++]=next-used, used=next;
    }
    while (at<i*4+4) o.bone[at]=0, o.w[at++]=0;
  }
  // Keep seams, straps and pockets on the same twist through the waist.
  static void waist(Level &o, int i, float y) {
    const float back = .12f + .88f * smooth(1.006f, 1.158f, y);
    const float chest = smooth(1.158f, 1.255f, y);
    const int joint[] = {BodyKit::B_PELVIS, BodyKit::B_SPINE, BodyKit::B_CHEST, 0};
    const float weight[] = {1-back, back*(1-chest), back*chest, 0};
    weights(o,i,joint,weight);
  }
  // A high knee folds the front up. Keep the sides and back hanging from the belt.
  static void jacket(Level &o, int i, vec3 a) {
    if (a.y >= .965f) return waist(o,i,a.y);
    const float front = smooth(-.055f,.083f,a.x);
    const float fold = .86f * front * smooth(.965f,.702f,a.y);
    const float side = sat(.5f+a.z/.196f);
    const int joint[] = {BodyKit::B_PELVIS, BodyKit::B_SPINE, BodyKit::B_THIGH, BodyKit::B_THIGH+4};
    const float weight[] = {.88f-fold, .12f, (1-side)*fold, side*fold};
    weights(o,i,joint,weight);
  }
  // A longer skirt or coat follows each knee below the seat.
  static void hem(Level &o, int i, vec3 a, bool split, bool coat = false) {
    const float waistline = coat ? .935f : .91f;
    if (a.y >= waistline) return waist(o,i,a.y);
    // Keep the front on the near knee. Spread the pull across the seat.
    const float seam = lerp(.106f,.062f,smooth(-.06f,.07f,a.x));
    const float width = split ? .007f+.197f*smooth(.695f,.825f,a.y) : lerp(seam,coat ? .164f : .204f,smooth(.445f,.76f,a.y));
    const float side = sat(.5f+a.z/width);
    const float k = split ? smooth(.86f,.632f,a.y) : smooth(waistline,coat ? .68f : .631f,a.y);
    int left = BodyKit::B_THIGH2, right = left+4;
    float w = side;
    if (!split && a.y < .82f) {
      const int rear = o.skirt ? EDGE : int(BodyKit::B_THIGH);
      const int step = o.skirt ? 1 : 4;
      if (side == 0 || side == 1) {
        left += 4*int(side);
        right = rear+step*int(side);
        w = smooth(.109f,-.026f,a.x);
      } else if (a.x < .04f) {
        left = rear;
        right = rear+step;
      }
    }
    const int joint[] = {BodyKit::B_PELVIS, BodyKit::B_SPINE, left, right};
    const float weight[] = {.88f*(1-k), .12f*(1-k), (1-w)*k, w*k};
    weights(o,i,joint,weight);
  }
  static void lower(Level &o, int i, vec3 a) {
    const int q = a.z>0, t = BodyKit::B_THIGH + q*4;
    int joint[4];
    float weight[4];
    if (a.y <= .142f) return;
    const float jointWidth = lerp(.096f,.080f,smooth(.010f,.074f,a.x));
    const float above = smooth(.50f,.50f+jointWidth,a.y), below = smooth(.50f,.50f-jointWidth,a.y);
    const float calf = below*smooth(.079f,-.045f,a.x)*smooth(.205f,.315f,a.y);
    joint[0]=t+1, joint[1]=t+2, joint[2]=PATELLA+q, joint[3]=CALF+q;
    weight[0]=above, weight[1]=below-calf, weight[2]=1-above-below, weight[3]=calf;
    weights(o,i,joint,weight);
  }
  void make(int q) {
    Level &o = l[q];
    o = Level();
    std::vector<uint32_t> began;
    for (const Wear &w : wear) {
      const BodyKit::Part &P = bodyKit.part[w.part];
      const uint32_t p0 = (uint32_t)o.p.size(), v0 = (uint32_t)o.v.size(), i0 = (uint32_t)o.i.size();
      const int np = P.np[q], nv = P.nv[q], n = (int)P.p.size();
      began.push_back(p0);
      o.p.insert(o.p.end(), P.p.begin(), P.p.begin() + np);
      vec3 *p = &o.p[p0];
      if (q < 2 && !P.fingers.empty()) o.arms = &P, o.wrist = (int)p0, o.armPoints = np;
      for (const auto &d : P.d) {
        const int8_t *x = d.d.data();
        if (d.id >= BodyKit::S_BLINK) {
          if (q > 1 || d.id >= BodyKit::S_GRIP) continue;
          Level::Face f{d.id - BodyKit::S_BLINK, {}};
          for (int i = 0; i < np; i++)
            if (const vec3 e{x[i] * d.s, x[n + i] * d.s, x[2 * n + i] * d.s}; dot(e, e) > 4e-8f) f.d.push_back({p0 + i, e});
          o.face.push_back(std::move(f));
          continue;
        }
        const float k = mix[d.id] * d.s;
        // A little more lift at one brow.
        if (d.id == BodyKit::S_BROWUP) {
          const float t = -.10f * tilt * d.s;
          for (int i = 0; i < np; i++) {
            const float v = k + t * clampf(P.p[i].z * 55, -1, 1);
            p[i].x += x[i] * v, p[i].y += x[n + i] * v, p[i].z += x[2 * n + i] * v;
          }
          continue;
        }
        if (k == 0) continue;
        for (int i = 0; i < np; i++) p[i].x += x[i] * k, p[i].y += x[n + i] * k, p[i].z += x[2 * n + i] * k;
      }
      if (under && P.kind == BodyKit::K_HAIR && P.name!="lashes") {  // what a hat covers is pressed into the skull, so that nothing comes through
        const vec3 c=BodyKit::stand(false).j[J_HEAD]+vec3{-.016f,.022f,0};
        for (int i = 0; i < np; i++) {
          const vec3 d = p[i] - c;
          const float a = fabsf(atan2f(d.z, d.x)), e = atan2f(d.y, hypotf(d.x, d.z));
          // Start compressing at the actual brim. Keep the sideburns and nape.
          float rim=lerp(.34f,.33f,sat(a/.7f))-.13f*sat((a-.7f)/.7f)-.22f*sat((a-1.4f)/.9f)-.04f*sat((a-2.3f)/.84f);
          if (under==1) rim=.30f-.36f*smooth(.21f,1.35f,a)-.44f*smooth(1.35f,2.63f,a);
          if (under==3 || under==4) rim=.30f-.32f*sat(a/3.14f);
          if (under==7) rim=.34f-.24f*sat(a/3.14f);
          // Gather the lengths just inside the brim, then tuck the roots away.
          const float reach=hypotf(d.x,d.z);
          const float radius=reach/std::max(.001f,hypotf(d.x/.104f,d.z/.075f));
          const float limit=radius*(under==3 ? 1.063f : 1.f);
          const float snug=smooth(rim-.50f,rim-.03f,e);
          const float press=smooth(rim-.052f,rim+.21f,e);
          const float scale=lerp(1.f,std::min(1.f,limit/reach),snug);
          p[i]=c+d*(scale*(1-.28f*press));
        }
      }
      const bool legs = P.name == "legs", skirt = P.name == "f_skirt";
      const bool scarf = P.name == "scarf", apron = P.name == "apron";
      if (scarf || apron) {
        o.apron |= apron;
        o.scarf |= scarf;
        for (int i = 0; i < np; i++) {
          const vec3 a=P.p[i];
          if (scarf && a.y<1.392f) {
            const float end=smooth(1.395f,1.075f,a.y);
            p[i].x+=end*(.010f+.028f*mix[BodyKit::S_HEAVY]+.004f*cosf(a.z*77+a.y*29));
            p[i].z+=end*(.026f+.009f*sinf(a.y*36));
            p[i].y+=end*(a.z-.04f)*.12f;
          }
        }
      }
      const bool coat=P.name=="m_coat" || P.name=="f_coat";
      o.coat |= coat;
      if (w.top) {
        // Ease over the hip, keeping the sleeves narrow.
        for (int i=0;i<np;i++) {
          const vec3 a=P.p[i];
          const float flare=smooth(.946f,.764f,a.y)*(1-armWeight(P,i)/255.f);
          p[i].x+=flare*(a.x-.019f)*(coat ? .32f : .21f);
          p[i].x+=.020f*flare*smooth(.033f,.103f,a.x)*smooth(.875f,.787f,a.y);
          p[i].z+=flare*a.z*(coat ? .148f : .067f);
          if (coat) p[i].x+=flare*(.012f*smooth(.045f,.12f,a.x)-.014f*smooth(-.038f,-.095f,a.x));
        }
      }
      const bool trousers=P.name=="m_trousers" || P.name=="m_jeans" || P.name=="f_jeans";
      if (trousers && !w.cut) {
        for (int i=0;i<np;i++) {
          const vec3 a=P.p[i];
          if (a.y>.865f) continue;
          const float sign=a.z>0 ? 1.f : -1.f;
          const float ankle=smooth(.254f,.133f,a.y);
          const float cx=lerp(-.005f,.034f,smooth(.158f,.515f,a.y));
          const vec3 d{p[i].x-cx,0,p[i].z-sign*.102f};
          const float radius=len(d);
          if (radius<.012f) continue;
          // Keep clearance at the knee and let the cloth fall past the calf.
          const float fall=smooth(.815f,.695f,a.y)*smooth(.125f,.320f,a.y);
          const float inside=smooth(.010f,.053f,fabsf(a.z));
          const float loose=w.a==13 || w.a==14 ? .002f : .008f;
          const float extra=w.ease*smooth(.865f,.678f,a.y)+loose*fall*inside;
          p[i].x-=.008f*fall*smooth(.060f,-.035f,a.x)*smooth(.648f,.479f,a.y);
          const float room=std::max(radius+extra,w.boot ? .078f : .055f);
          p[i]+=d*(lerp(extra,room-radius,ankle)/radius);
          p[i].y+=ankle*(w.boot ? .042f : .009f);
          if (w.a==13 && !w.boot) {
            const float gather=smooth(.228f,.133f,a.y);
            p[i]=lerp(p[i],vec3{cx,p[i].y,sign*.102f}+d*(.053f/radius),gather);
            p[i].y+=.019f*gather;
          } else if (w.a==14) {
            const float side=smooth(.123f,.156f,fabsf(a.z));
            const float flap=smooth(.079f,.057f,fabsf(a.x-.032f))*smooth(.094f,.069f,fabsf(a.y-.667f));
            p[i].z+=sign*.012f*flap*side;
          }
        }
      }
      if (P.kind==BodyKit::K_SHOE) {
        for (int i=0;i<np;i++) if (P.zone[i]==196) {
          // Tuck the sock inside a trouser cuff and fit the ribbing to the shin.
          const vec3 a=P.p[i], centre{-.008f,a.y,a.z>0 ? .102f : -.102f};
          const float rib=smooth(.118f,.175f,a.y);
          p[i]=lerp(a,centre,w.socks ? .017f*rib : .27f);
          if (!w.socks) p[i].y-=.036f*rib;
        }
      }
      if (legs || skirt) {
        o.legs = true;
        o.skirt |= skirt;
        for (int i = 0; i < np; i++) {
          const vec3 a = P.p[i];
          const float sign = a.z>0 ? 1.f : -1.f;
          if (legs) {
            // Taper the hidden ends inside the garment and sock, past the cut line.
            const float tuck = o.skirt ? .72f*smooth(.526f,.676f,a.y) : .57f*smooth(.547f,.710f,a.y);
            p[i]=lerp(p[i],vec3{.031f,p[i].y,.102f*sign},tuck);
            if (a.y<.243f) {
              const vec3 core{-.011f,p[i].y,.102f*sign};
              const vec3 r=p[i]-core;
              const float d=hypotf(r.x/.032f,r.z/.024f);
              if (d>.25f) p[i]=lerp(p[i],core+r/d,smooth(.242f,.198f,a.y));
            }
          } else {
            // Round the corners of the skirt about the knees, retaining the folds.
            const vec3 d{p[i].x-.038f,0,sign*std::max(0.f,fabsf(p[i].z)-.102f)};
            const float radius=len(d);
            if (radius>.01f) {
              const float r=.119f+.011f*smooth(.02f,-.10f,d.x);
              p[i]+=d*(.74f*smooth(.74f,.469f,a.y)*(r/radius-1));
            }
          }
        }
      }
      if (P.name=="tie" && w.onto>=0)
        necktie({&bodyKit.part[wear[w.onto].part], &o.p[began[w.onto]], q},P,p);
      const bool fitted=w.onto>=0 && (apron || P.name=="satchel" || P.name=="backpack");
      if (fitted) {
        // The binding changes direction when fitted. Do it before finding normals.
        for (int i=0;i<np;i++) p[i]+=norm(vec3{p[i].x,std::max(0.f,p[i].y-1.32f),p[i].z})*w.puff;
        if (P.name=="satchel")
          for (int i=0;i<np;i++) {
            // Sling the bag behind the arm. The front strap goes round the ribs.
            const float t = P.zone[i]<78 ? 1 : smooth(p[i].x>0 ? 1.215f : 1.31f,1.012f,P.p[i].y);
            const float angle = 1.46f*t, c=cosf(angle), d=sinf(angle);
            const vec3 v=p[i];
            p[i].x=c*v.x+d*v.z+.042f*t;
            p[i].z=c*v.z-d*v.x;
          }
        straps({&bodyKit.part[wear[w.onto].part], &o.p[began[w.onto]], q},P,p,apron);
      }
      std::vector<vec3> N(np, vec3{0, 0, 0});
      const auto &I = P.idx[q];
      for (size_t t = 0; t < I.size(); t += 3) {
        const int a = P.pi[I[t]], b = P.pi[I[t + 1]], c = P.pi[I[t + 2]];
        const vec3 e = cross(p[b] - p[a], p[c] - p[a]);
        N[a] += e, N[b] += e, N[c] += e;
      }
      for (vec3 &e : N) e = dot(e, e) > 1e-20f ? norm(e) : vec3{0, 1, 0};
      if (w.puff != 0 && P.name == "hijab") {  // leave the face opening alone, lift the drape clear of the coat
        for (int i = 0; i < np; ++i) {
          const vec3 a = P.p[i];
          const float d = w.puff * (1 - smooth(1.445f, 1.513f, a.y));
          p[i] += norm(vec3{a.x, .13f, a.z * .5f}) * d;
          const float shoulder = smooth(.038f, .080f, fabsf(a.z)) * smooth(1.32f, 1.426f, a.y);
          p[i].y += .023f * shoulder * smooth(1.510f,1.461f,a.y);
          p[i].y += d * shoulder * (1.34f - .51f * smooth(.11f, .17f, fabsf(a.z)));
        }
      } else if (w.puff != 0 && !fitted)
        for (int i = 0; i < np; i++) {
          float puff = w.puff;
          if (P.kind == BodyKit::K_HAIR) puff *= smooth(0, 14, P.zone[i]);
          p[i] += (w.over ? norm(vec3{p[i].x, std::max(0.f, p[i].y - 1.32f), p[i].z}) : N[i]) * puff;
        }
      if (w.tuck > 0)
        for (int i=0;i<np;i++) {
          // A fold can face inwards. Gather towards the leg.
          const vec3 a=P.p[i];
          const bool longCoat=w.tuck<.65f;
          const float tuck=w.tuck-(!longCoat && w.tuck<.86f ? (skirt ? .096f : .112f) : 0);
          const float gather=(skirt && longCoat ? .109f : .37f)*smooth(tuck-.052f,tuck+.043f,a.y);
          p[i].x=lerp(p[i].x,.018f,gather);
          // Gather each leg separately below the seat. Leave the full hip width below a jacket.
          if (skirt) p[i].z*=1-gather;
          else if (longCoat) p[i].z=lerp(p[i].z,a.z>0 ? .096f : -.096f,gather);
          else p[i].z*=1-.20f*smooth(w.tuck-.045f,w.tuck+.062f,a.y);
        }
      if (w.cut > 0 && P.kind != BodyKit::K_HAIR)  // the hem is where it is cut: whatever reaches over it ends there
        for (int i = 0; i < np; i++) {
          const vec3 a=P.p[i];
          const float k=smooth(.658f,w.cut,a.y), sign=a.z>0 ? 1.f : -1.f;
          const vec3 d{p[i].x-.038f,0,p[i].z-.102f*sign};
          if (len(d)>.01f) p[i]+=d*(k*(clampf(len(d),.078f,.099f)/len(d)-1));
          p[i].y=lerp(p[i].y,std::max(a.y,w.cut),k);
        }
      if (P.name == "head" && q<3) {
        // Measure after shaping the head. Keep the top rim clear of the brow.
        static const vec3 pivot=BodyKit::stand(false).j[J_HEAD];
        float nose=1, ear=1, lobe=1, helix=1, nostril=1, septum=1;
        for (int i=0;i<np;i++) {
          const vec3 a=P.p[i];
          if (a.y<1.52f || a.y>1.62f || a.z<0) continue;
          if (q<2 && a.y<1.59f) {
            const auto pin = [&](vec3 site, float &best, vec3 &at) {
              const float d=dot(a-site,a-site);
              if (d<best) best=d, at=p[i]-pivot;
            };
            if (a.z>.064f) {
              pin({.051f,1.546f,.077f},lobe,o.lobe);
              pin({.038f,1.575f,.081f},helix,o.helix);
            } else if (a.x>.135f) {
              pin({.157f,1.548f,.014f},nostril,o.nostril);
              pin({.158f,1.534f,.001f},septum,o.septum);
            }
          }
          if (a.y<1.55f) continue;
          const vec3 b=a-vec3{.151f,1.583f,0}, e=a-vec3{.047f,1.590f,.075f};
          if (dot(b,b)<nose) nose=dot(b,b), o.bridge=p[i]-pivot;
          if (dot(e,e)<ear) ear=dot(e,e), o.ear=p[i]-pivot;
          if (a.y>1.59f && a.z<.058f) o.lens=std::max(o.lens,p[i].x-pivot.x+2.6f*p[i].z*p[i].z+.003f);
        }
      }
      if (P.name == "head")
        for (int i = 0; i < np; i++) {
          const vec3 a=P.p[i];
          // Leave only the V of skin between the plackets near the armholes.
          const float tuck=smooth(.046f,.096f,fabsf(a.z))*smooth(1.424f,1.347f,a.y)
                          +.63f*smooth(.071f,.10f,fabsf(a.z))*smooth(1.463f,1.422f,a.y);
          p[i] += -N[i]*((w.in && P.zone[i]==1 ? .006f : 0)+.026f*tuck);
        }
      if (P.kind == BodyKit::K_TEETH) {
        o.teeth[0] = (int)p0, o.teeth[1] = (int)p0 + np;
        for (int i = 0; i < np; i++) p[i].x -= .001f;  // behind the lips even on the flatter faces
      }
      if (P.kind == BodyKit::K_EYES) o.eye[0] = (int)v0, o.eye[1] = (int)v0 + nv;
      o.n.insert(o.n.end(), N.begin(), N.end());
      o.bone.insert(o.bone.end(), P.bone.begin(), P.bone.begin() + np * 4), o.w.insert(o.w.end(), P.w.begin(), P.w.begin() + np * 4);
      // Reserve the two upper thigh slots for the jacket or coat.
      for (size_t k=4*p0;k<o.bone.size();k++)
        if (o.bone[k]==BodyKit::B_THIGH || o.bone[k]==BodyKit::B_THIGH+4) ++o.bone[k];
      if (w.top || skirt || P.name=="satchel" || P.name=="tie" || P.name=="backpack")
        for (int i=0;i<np;i++) {
          const vec3 a=P.p[i];
          if (a.y>1.248f || armWeight(P,i)>0) continue;
          if (w.top && !coat) jacket(o,p0+i,a);
          else if (coat || skirt) hem(o,p0+i,a,false,coat);
          else if (P.name=="satchel") waist(o,p0+i,P.zone[i]<78 ? .92f : a.y);
          else if (P.name=="tie" || P.zone[i]>=78) waist(o,p0+i,a.y);
        }
      if (trousers)
        for (int i=0;i<np;i++) {
          const vec3 a=P.p[i];
          if (a.y>.55f) hem(o,p0+i,a,true);
        }
      if (legs)
        for (int i = 0; i < np; i++) lower(o, p0+i, P.p[i]);
      if (scarf || apron) {
        const int start=o.legs ? EDGE+2 : PATELLA;
        for (int i = 0; i < np; i++) {
          const vec3 a=P.p[i];
          const float freeEnd=scarf ? smooth(1.347f,1.202f,a.y) : smooth(1.004f,.862f,a.y);
          if (freeEnd<=0) continue;
          const int index=start+(apron && o.scarf ? 2 : 0);
          const float left=scarf ? smooth(1.081f,1.203f,a.y) : smooth(.085f,-.085f,a.z);
          const float edge=scarf ? 0.f : smooth(.841f,.674f,a.y);
          const int fixed=scarf ? BodyKit::B_CHEST : BodyKit::B_PELVIS;
          const int joint[] = {index,index+1,edge>0 ? index+2 : fixed,index+3};
          const float weight[] = {left*freeEnd*(1-edge),(1-left)*freeEnd*(1-edge),1-freeEnd+left*edge,(1-left)*edge};
          weights(o,p0+i,joint,weight);
        }
      }
      if (w.cut > 0 && P.kind == BodyKit::K_CLOTH)
        for (int i = 0; i < np; i++) {
          const vec3 a=P.p[i];
          if (a.y>.71f) continue;
          const int side=a.z>0;
          const int joint[]={BodyKit::B_THIGH2+4*side,EDGE+side,0,0};
          const float rise=smooth(.71f,w.cut,a.y);
          const float weight[]={1-rise,rise,0,0};
          weights(o,p0+i,joint,weight);
        }
      // Only the work clothes have the armhole marked in the bake.
      const bool fittedVest = w.a == 7 && P.kind == BodyKit::K_CLOTH &&
          P.name.find("_tee") == P.name.npos && P.name.find("_sweater") == P.name.npos && P.name.find("_parka") == P.name.npos;
      for (int i = 0; i < nv; i++) {
        const int k = P.pi[i];
        const float open = powf(P.ao[k] / 255.f, .8f), ao = P.kind == BodyKit::K_EYES ? 1 : P.kind == BodyKit::K_SKIN ? .73f + .27f * open : .42f + .58f * open;
        Vtx v;
        v.p = v.n = {0, 0, 0}, v.uv = P.uv[i];
        if (scarf && P.zone[k]>=80) v.uv={P.p[k].z+.5f,P.p[k].y-.80f};
        if (w.a==10 && P.kind==BodyKit::K_CLOTH)
          v.uv={P.name=="backpack" ? P.p[k].z+.5f : P.p[k].x+.5f,P.p[k].y-.75f};
        if (apron) v.uv={P.p[k].z+.5f,P.p[k].y-.50f};
        const int dye = P.kind == BodyKit::K_SHOE ? (P.zone[k]==196 ? 128 : P.zone[k]==216 ? 129 : 0) : P.zone[k];
        const vec3 col = (!w.under || dye < 128 ? w.col : dye == 128 ? w.col2 : w.col3) * ao;
        v.c[0] = MB::b8(col.x), v.c[1] = MB::b8(col.y), v.c[2] = MB::b8(col.z), v.c[3] = w.shade < 0 ? P.zone[k] : (uint8_t)w.shade;
        if (P.kind==BodyKit::K_CLOTH && (w.b&16) && P.name.size()>2 && P.name[1]=='_') v.c[3]=63;
        // Carry the same stripe across both panels and the seams between their UV islands.
        if (P.kind==BodyKit::K_CLOTH && (w.a>>4==4 || w.a>>4==11))
          v.c[3]=MB::b8((P.p[k].y-.78f)/.72f);
        if ((w.a==13 || w.a==14) && trousers) {
          const vec3 a=P.p[k];
          const float mid=lerp(-.005f,.034f,smooth(.16f,.51f,a.y));
          v.uv={a.x-mid+.5f,a.y};
          v.c[3]=MB::b8(3.f*fabsf(a.z));
        }
        if (w.a==13 && !trousers && P.kind==BodyKit::K_CLOTH) {
          const vec3 a=P.p[k];
          const float mid=.018f+.047f*smooth(1.115f,.850f,a.y);
          v.uv={a.x-mid+.5f,a.y};
          v.c[3]=MB::b8(3.f*fabsf(a.z));
        }
        if ((w.a==7 || w.a==15) && P.kind==BodyKit::K_CLOTH) {
          const vec3 a=P.p[k];
          const float out=.120f*smooth(.095f,.84f,(fittedVest ? armWeight(P,k) : P.zone[k])/255.f);
          v.uv={a.z+.5f+(a.z>0 ? out : -out),a.y-.75f};
          v.c[3]=MB::b8(.5f+2*a.x);
        }
        if (P.kind == BodyKit::K_EYES) v.c[3] = MB::b8(v.uv.y);  // before the eyes turn
        if (!P.fingers.empty() && w.k == 1) {
          const vec3 a = P.p[k];
          const float elbow = smooth(.070f,.012f,fabsf(a.y-1.104f)) * smooth(.063f,.002f,a.x);
          const float fingers = smooth(.815f,.764f,a.y);
          v.c[3] = MB::b8(elbow*.68f + .37f * fingers);
        }
        v.m[0] = M_BODY, v.m[1] = w.a, v.m[2] = w.b, v.m[3] = w.k;
        if (w.k==1 && w.b && !P.fingers.empty()) {
          const vec3 a=P.p[k];
          const int ink=(w.b>>(a.z>0 ? 4 : 0)) & 15;
          v.m[2]=0;
          if (ink) {
            static const int layer=bodyKit.layer("ink");
            if (layer>=8) {
              // Wrap in the standing pose so the drawing rolls with the skin.
              v.m[1]|=ink;
              v.m[2]=layer-8;
              v.uv={a.x+.5f,a.y};
              v.c[3]=MB::b8(5.f*(fabsf(a.z)-.13f));
            }
          }
        }
        o.v.push_back(v), o.pi.push_back(p0 + k);
      }
      const auto shows = [&](uint16_t v) { const int z = P.zone[P.pi[v]]; const float y = P.p[P.pi[v]].y; return z >= w.from && z <= w.to && y > w.lo && y < w.hi; };
      // Keep a margin under the two plackets. The rest, especially the
      // sleeves, would break through when the shoulders turn.
      const auto inside = [&](uint16_t v) {
        const vec3 a = P.p[P.pi[v]];
        return a.x > .032f && fabsf(a.z) < .109f;
      };
      for (size_t t = 0; t < I.size(); t += 3)
        if (w.bib && !inside(I[t]) && !inside(I[t + 1]) && !inside(I[t + 2])) continue;
        else if (w.tuck > 0 && std::min({P.p[P.pi[I[t]]].y,P.p[P.pi[I[t+1]]].y,P.p[P.pi[I[t+2]]].y}) > w.tuck+.095f) continue;
        else if (w.cut > 0 && std::max(P.p[P.pi[I[t]]].y, std::max(P.p[P.pi[I[t + 1]]].y, P.p[P.pi[I[t + 2]]].y)) < w.cut) continue;
        else if (P.kind == BodyKit::K_CLOTH || (shows(I[t]) && shows(I[t + 1]) && shows(I[t + 2]))) o.i.push_back(v0 + I[t]), o.i.push_back(v0 + I[t + 1]), o.i.push_back(v0 + I[t + 2]);
      if (P.kind == BodyKit::K_CLOTH && q < 2) o.cloth.push_back({p0, i0, (uint32_t)o.i.size(), 0});
      if (apron && q<3)
        for (int i=0;i<np;i++)
          if (P.p[i].y<.938f) o.loose.push_back({p0+i,0,0,.041f});
      if (q < 2 && P.kind == BodyKit::K_CLOTH && ((w.b & 64) || w.a==15)) buttons(o, P, q, p0, w.a==15);
      if (w.bands) shine(o, P, q, p0, w.bands);
    }
    o.ready = true;
  }
  static Skinning::Ref upload(const Level &o) {
    // Gather changes by position so the shader can read them in one pass.
    // Only folded cloth needs to look up the other two corners of a triangle.
    struct Point {
      int shapes = 0, edges = 0, at = 0, neighbour = 0;
      float loose = 0;
      bool finger = false;
    };
    std::vector<Point> point(o.p.size());
    for (const auto &f : o.face)
      for (const auto &d : f.d) point[d.first].shapes++;
    for (const auto &e : o.loose) point[e.p].loose = e.off;
    for (const auto &c : o.cloth)
      for (uint32_t i = c.i; i < c.j; i++) point[o.pi[o.i[i]]].edges++;
    int count = 0;
    for (auto &p : point) {
      p.at = count;
      count += p.shapes + p.edges;
      if (p.edges) p.neighbour = count, count += 3;
    }
    std::vector<vec4> detail(count);
    if (o.arms) for (const auto &f : o.arms->fingers) {
      if (f.point >= o.armPoints) break;
      auto &p = point[o.wrist + f.point];
      p.at = (int)detail.size(), p.finger = true;
      detail.insert(detail.end(), f.pose, f.pose + HP_N);
    }
    std::vector<Skinning::Vertex> v(o.v.size());
    for (size_t i = 0; i < v.size(); i++) {
      const int k = o.pi[i];
      const Point &p = point[k];
      Skinning::Vertex &a = v[i];
      a.p = o.p[k], a.n = o.n[k], a.uv = o.v[i].uv;
      memcpy(a.c, o.v[i].c, 4), memcpy(a.m, o.v[i].m, 4);
      memcpy(a.joint, &o.bone[k * 4], 4), memcpy(a.weight, &o.w[k * 4], 4);
      float kind = (int)i >= o.eye[0] && (int)i < o.eye[1] ? 1 : k >= o.teeth[0] && k < o.teeth[1] ? 2 : 0;
      if (p.finger) kind = a.p.z > 0 ? 4 : 3;
      a.detail = {float(p.at), float(p.shapes + 16 * p.edges), p.loose, kind};
      if (p.edges) {
        const auto four = [](const uint8_t *b, float w) { return vec4{b[0]*w, b[1]*w, b[2]*w, b[3]*w}; };
        detail[p.neighbour] = {a.p.x, a.p.y, a.p.z, p.loose};
        detail[p.neighbour + 1] = four(a.joint, 1);
        detail[p.neighbour + 2] = four(a.weight, 1 / 255.f);
      }
    }
    for (const auto &f : o.face)
      for (const auto &d : f.d) detail[point[d.first].at++] = {d.second.x, d.second.y, d.second.z, float(f.id)};
    for (const auto &c : o.cloth)
      for (uint32_t i = c.i; i < c.j; i += 3) {
        const auto at = [&](int k) -> Point & { return point[o.pi[o.i[i + k % 3]]]; };
        for (int k = 0; k < 3; k++) detail[at(k).at++] = {float(at(k+1).neighbour), float(at(k+2).neighbour), 0, 0};
      }
    return R.skin.upload(v, o.i, detail);
  }
  void draw(MB &m, Skel s, int q, const float *now, const HandNow *hand, int hid = 0) {
    if (!l[q].ready) make(q);
    Level &o = l[q];
    // Keep the small triangles of folded cloth precise even miles from the origin.
    const vec3 centre = s.j[J_PELVIS];
    for (vec3 &p : s.j) p = p - centre;
    BodyKit::M B[EDGE+8];
    BodyKit::bones(s, fem, grown, B);
    const int count = tails(o,s,B,knees(o,s,grown,B));
    if (now && now[1] > 0) {
      // Hinge just in front of the ear in the standing mesh. Lip shapes
      // supply the smaller movements around this turn.
      const float a = .18f * now[1], c = cosf(a), t = sinf(a);
      const vec3 pivot{.044f, 1.575f, 0}, x{c, -t, 0}, y{t, c, 0};
      B[BodyKit::B_JAW] = B[BodyKit::B_HEAD] * BodyKit::fr(x, y, {0, 0, 1}, pivot - x * pivot.x - y * pivot.y);
    }
    for (int h = 0; h < 2; h++)
      if (hid >> h & 1) {  // in a pocket: drawn as a point at the wrist
        const vec3 w = s.j[h ? J_HAR : J_HAL];
        float *m = B[BodyKit::B_HAND + h * 6].m;
        for (int e = 0; e < 12; e++) m[e] *= .02f;
        for (int e = 0; e < 3; e++) m[12 + e] = (&w.x)[e] * .98f + m[12 + e] * .02f;
      }
    const vec3 *j = s.j, trunk = norm(j[J_CHEST] - j[J_PELVIS]), tl = norm(j[J_KNL] - j[J_HIPL]), tr = norm(j[J_KNR] - j[J_HIPR]);
    if (!o.coat || !o.skirt) for (int q : {0,1}) {
      mat4 &fold = B[BodyKit::B_THIGH+4*q];
      if (o.coat) {
        const int h = q ? J_HIPR : J_HIPL;
        gather(fold,B[BodyKit::B_THIGH2+4*q],.74f*(1-dot(q ? tr : tl,norm(j[h+2]-j[h+1]))));
        continue;
      }
      fold = B[BodyKit::B_PELVIS];
      const float lift = sat((.832f + dot(q ? tr : tl,trunk))*1.4f);
      for (int k=0;k<3;k++) fold.m[12+k]+=lift*(.045f*fold.m[k]+.29f*fold.m[4+k]);
    }
    const bool bent = o.apron && std::max(dot(tl, trunk), dot(tr, trunk)) > -.91f, up = std::max(dot(norm(j[J_ELL] - j[J_SHL]), trunk), dot(norm(j[J_ELR] - j[J_SHR]), trunk)) > -.1f;
    if (m.animated && ::R.skin.on) {
      if (!o.gpu) o.gpu = upload(o);
      vec4 *a = ::R.skin.add(o.gpu, ::R.thin, centre, B, count);
      if (now) {
        a[0] = {now[0], now[1], now[2], now[3]};
        a[1] = {now[4], float(hand[0].pose), hand[0].amount, float(hand[1].pose)};
      }
      a[2] = {now ? hand[1].amount : 0, gFace.side * .15f, gFace.up * .07f, float(bent)};
      const auto put = [](vec3 p, float w) { return vec4{p.x, p.y, p.z, w}; };
      a[3] = put(j[J_HEAD], float(bent || up));
      a[4] = put(j[J_HIPL], grown), a[5] = put(j[J_KNL] - j[J_HIPL], mix[BodyKit::S_HEAVY] * .020f);
      a[6] = put(j[J_HIPR], 0), a[7] = put(j[J_KNR] - j[J_HIPR], 0);
      a[8] = put(centre, 0);
      return;
    }
    static std::vector<vec3> P, N, R;
    P.resize(o.p.size()), N.resize(o.p.size());
    const vec3 *src = o.p.data();
    if (now && (!o.face.empty() || o.arms)) {
      R = o.p;
      for (const auto &f : o.face)
        if (const float k = now[f.id] * (f.id == 1 ? .65f : 1.f); k != 0)
          for (const auto &d : f.d) R[d.first] += d.second * k;
      if (o.arms) std::copy_n(o.n.data()+o.wrist, o.armPoints, N.data()+o.wrist);
      if (o.arms) for (const auto &f : o.arms->fingers) {
        if (f.point >= o.armPoints) break;
        const int i = o.wrist + f.point;
        const HandNow &h = hand[o.p[i].z > 0];
        const vec4 a = f.pose[h.pose];
        R[i] += vec3{a.x,a.y,a.z} * h.amount;
        const auto component = [&](int k) { return (((int(a.w) >> k) & 255) - 128) / 127.f; };
        N[i] = lerp(o.n[i], vec3{component(0),component(8),component(16)}, h.amount);
      }
      src = R.data();
    }
    for (size_t i = 0; i < o.p.size(); i++) {
      const uint8_t *b = &o.bone[i * 4], *w = &o.w[i * 4];
      float a[12];
      const float *f = B[b[0]].m;
      const float k0 = w[0] * (1 / 255.f);
      for (int e = 0; e < 12; e++) a[e] = f[e / 3 * 4 + e % 3] * k0;
      for (int c = 1; c < 4 && w[c]; c++) {
        const float *g = B[b[c]].m, k = w[c] * (1 / 255.f);
        for (int e = 0; e < 12; e++) a[e] += g[e / 3 * 4 + e % 3] * k;
      }
      const vec3 p = src[i], n = now && i - o.wrist < (size_t)o.armPoints ? N[i] : o.n[i];
      P[i] = {a[0] * p.x + a[3] * p.y + a[6] * p.z + a[9], a[1] * p.x + a[4] * p.y + a[7] * p.z + a[10], a[2] * p.x + a[5] * p.y + a[8] * p.z + a[11]};
      const vec3 e{a[0] * n.x + a[3] * n.y + a[6] * n.z, a[1] * n.x + a[4] * n.y + a[7] * n.z, a[2] * n.x + a[5] * n.y + a[8] * n.z};
      N[i] = e * (1 / sqrtf(std::max(1e-12f, dot(e, e))));
    }
    if (bent)
      for (const auto &e : o.loose) {
        vec3 &p = P[e.p];
        const float heavy = mix[BodyKit::S_HEAVY] * .020f;
        for (int k = 0; k < 2; k++) {
          const vec3 a = j[k ? J_HIPR : J_HIPL], d = j[k ? J_KNR : J_KNL] - a;
          const float t = clampf(dot(p - a, d) / dot(d, d), .15f, 1.f), r = (lerp(.088f, .070f, t) + heavy * (1 - t)) * grown + e.off;
          const vec3 c = a + d * t, v = p - c;
          if (const float l = len(v); l < r && l > .01f) p = c + v * (r / l);
        }
      }
    if (bent || up)  // where cloth folds this far, turned normals point anywhere: they are taken from how it lies now
      for (const auto &c : o.cloth) {
        for (uint32_t i = c.i; i < c.j; i++) N[o.pi[o.i[i]]] = {0, 0, 0};
        for (uint32_t i = c.i; i < c.j; i += 3) {
          const uint32_t a = o.pi[o.i[i]], b = o.pi[o.i[i + 1]], d = o.pi[o.i[i + 2]];
          const vec3 e = cross(P[b] - P[a], P[d] - P[a]);
          N[a] += e, N[b] += e, N[d] += e;
        }
        for (uint32_t i = c.i; i < c.j; i++) {
          vec3 &n = N[o.pi[o.i[i]]];
          const float l = dot(n, n);
          n = l > 1e-20f ? n * (1 / sqrtf(l)) : vec3{0, 1, 0};
        }
      }
    if (!now || now[1] < .04f)
      for (int i = o.teeth[0]; i < o.teeth[1]; i++) P[i] = s.j[J_HEAD];
    auto &to = *m.out;
    const uint32_t b = (uint32_t)to.v.size();
    to.v.insert(to.v.end(), o.v.begin(), o.v.end());
    for (size_t i = 0; i < o.v.size(); i++) to.v[b + i].p = centre + P[o.pi[i]], to.v[b + i].n = N[o.pi[i]];
    if (gFace.side != 0 || gFace.up != 0)
      for (int i = o.eye[0]; i < o.eye[1]; i++) to.v[b + i].uv = to.v[b + i].uv - vec2{gFace.side * .15f, gFace.up * .07f};
    const size_t k = to.i.size();
    to.i.resize(k + o.i.size());
    for (size_t i = 0; i < o.i.size(); i++) to.i[k + i] = b + o.i[i];
  }
};
