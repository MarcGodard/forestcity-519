// Lawns close by: real blades within some steps of the camera, over the painted grass of FS_SCENE, which takes over further out.
// Where grass is known by squares of a quarter of a metre, a few hundred of them asked a picture as he moves. A whole square metre of it is one patch, what is left along
// edges, trunks and slopes are small ones. The blades carry the material of the ground and stand on it, so they have its colours, its shade and its seasons.
#pragma once

struct Turf {
  static constexpr int N = 128, ASK = 500;  // squares each way, asked in one picture
  static constexpr float Q = .25f, FAR_ = 14, NEAR_ = 5;
  struct At {
    int a = 1 << 30, b = 0;
    float y = 0;
    uint8_t kind = 0, ok = 0;  // kind: 1 grass, 2 a road or a lot, 0 the rest or not known; ok: 1 blades stand here, 2 none: too near the edge, where a kerb lies on the grass
  };
  std::vector<At> at;
  GpuMesh whole[2], bit[2];  // close by, and further out with fewer and broader blades
  int turn = 0;
  float tall = 0;

  static void sow(Mesh &m, float half, int n, float wide, int seed) {
    Rng r(seed);
    const int side = (int)ceilf(sqrtf((float)n));
    for (int k = 0; k < side * side; k++) {
      const vec3 p{(((k % side) + r.r(.05f, .95f)) / side * 2 - 1) * half, -.02f, (((k / side) + r.r(.05f, .95f)) / side * 2 - 1) * half};
      const float a = r.r(0, TAU), h = r.r(.55f, 1), lean = r.r(.05f, .6f), b = r.r(0, TAU), w = wide * r.r(.7f, 1.2f);
      const vec3 s{cosf(a) * w, 0, sinf(a) * w}, tip = p + vec3{cosf(b) * lean * .05f, h, sinf(b) * lean * .05f};  // heights in lengths of the blade: the patch is stretched to them
      const uint32_t v = (uint32_t)m.v.size();
      const float own = r.r(.85f, 1.15f), dark = .82f * own, lit = 1.5f * own;
      for (int j = 0; j < 3; j++) {
        Vtx q{};
        q.p = j == 0 ? p - s : j == 1 ? p + s : tip;
        q.n = {0, 1, 0};
        const vec3 c = rgb(0x6c7e40) * powf(j == 2 ? lit : dark, 1 / 2.2f);  // the shader squares it
        q.c[0] = MB::b8(c.x), q.c[1] = MB::b8(c.y), q.c[2] = MB::b8(c.z), q.c[3] = 255;
        q.m[0] = M_GRASS, q.m[1] = MB::b8(.95f), q.m[3] = MB::b8(.1f);  // .1: the shader knows a blade by it
        m.v.push_back(q);
      }
      for (uint32_t c : {0u, 1u, 2u, 0u, 2u, 1u}) m.i.push_back(v + c);  // seen from both sides
    }
  }
  void make() {
    static const int COUNT[2] = {900, 320};
    static const float WIDE[2] = {.0027f, .0052f};
    for (int k = 0; k < 2; k++) {
      Mesh a, b;
      sow(a, .5f, COUNT[k], WIDE[k], 11 + k), sow(b, .115f, COUNT[k] / 16 + 1, WIDE[k], 23 + k);
      whole[k].commit(cook(a, 0, false)), bit[k].commit(cook(b, 0, false));
      whole[k].lies = bit[k].lies = true;
    }
  }
  // Mown to 6 or 7 cm in summer, short in the cold half of the year.
  static float height() {
    const float d = gEnv.leafDay();
    return lerp(.042f, .066f, smooth(105, 140, d) * (1 - smooth(285, 320, d))) * (1 - sat(gEnv.snow * 2.2f));
  }
  void draw(vec3 eye) {
    if (!gTown.on || R.lite) return;
    tall = height();
    const float up = eye.y - gTown.height(eye.x, eye.z, eye.y + .5f);
    if (tall < .012f || up > 9) return;  // seen from above no blade shows
    if (at.empty()) at.resize(N * N), make();
    const int a0 = (int)floorf(eye.x / Q) - N / 2, b0 = (int)floorf(eye.z / Q) - N / 2;
    turn = (turn + 61) % (N * N);  // and some again: a tile may have come since
    for (int k = 0; k < 61; k++) at[(turn + k) % (N * N)].a = 1 << 30;
    int left = ASK;
    const auto cell = [&](int a, int b) -> const At & {
      At &c = at[(size_t)(b & (N - 1)) * N + (a & (N - 1))];
      if (c.a == a && c.b == b) return c;
      static const At none;
      if (left <= 0) return none;
      left--;
      const float x = (a + .5f) * Q, z = (b + .5f) * Q;
      TownClass k;
      vec3 n;
      Ground g{gTown.height(x, z, eye.y + 3, &k, &n), n, SF_GRASS, -1};
      const bool grass = (k == TC_GRASS || k == TC_YARD) && !Kit::shedFloor({x, z});
      if (grass) W.over(x, z, eye.y + 3, g);
      c = {a, b, g.y, (uint8_t)(g.id >= 0 ? 0 : grass ? 1 : k == TC_ROAD || k == TC_DECK || k == TC_LOT ? 2 : 0), 0};
      return c;
    };
    const auto grows = [&](int a, int b) -> const At * {
      const At &c = cell(a, b);
      if (c.kind != 1) return nullptr;
      if (!c.ok) {
        uint8_t ok = 1;
        for (int j = -2; j <= 2; j++)
          for (int i = -2; i <= 2 && ok != 2; i++) {
            const At &e = cell(a + i, b + j);
            if (e.a != a + i || e.b != b + j) return nullptr;  // not known yet
            if (e.kind == 2 || (e.kind != 1 && std::max(abs(i), abs(j)) < 2)) ok = 2;
          }
        const_cast<At &>(c).ok = ok;
      }
      return c.ok == 1 ? &c : nullptr;
    };
    const float tf = FAR_ * FAR_;
    const auto put = [&](const GpuMesh &m, vec3 p, vec3 u, vec3 w, float size, int q, float h) {  // u, w: along the ground; q: quarter turns, so that no pattern shows
      const vec3 x = q == 0 ? u : q == 1 ? w : q == 2 ? -u : -w, z = q == 0 ? w : q == 1 ? -u : q == 2 ? -w : u;
      mat4 X{};
      X.m[0] = x.x * size, X.m[1] = x.y * size, X.m[2] = x.z * size;
      X.m[5] = h;
      X.m[8] = z.x * size, X.m[9] = z.y * size, X.m[10] = z.z * size;
      X.m[12] = p.x, X.m[13] = p.y, X.m[14] = p.z, X.m[15] = 1;
      R.inst(&m, X);
    };
    const int A0 = (int)floorf(a0 / 4.f), B0 = (int)floorf(b0 / 4.f);
    for (int B = B0 + 1; B < B0 + N / 4; B++)
      for (int A = A0 + 1; A < A0 + N / 4; A++) {
        const float cx = A + .5f, cz = B + .5f, dx = cx - eye.x, dz = cz - eye.z, dd = dx * dx + dz * dz;
        if (dd > tf) continue;
        const float d = sqrtf(dd), h = tall * smooth(FAR_, FAR_ - 4, d);
        if (h < .008f) continue;
        const int far_ = d > NEAR_, turnQ = (A * 7 + B * 13) & 3;
        const At *c[16];
        bool all = true;
        for (int k = 0; k < 16; k++) c[k] = grows(A * 4 + (k & 3), B * 4 + (k >> 2)), all &= c[k] != nullptr;
        float y = 0, gx = 0, gz = 0;  // its middle, and its rise in a metre
        if (all) {
          for (int k = 0; k < 16; k++) y += c[k]->y / 16, gx += c[k]->y * ((k & 3) - 1.5f) / 5, gz += c[k]->y * ((k >> 2) - 1.5f) / 5;
          for (int k = 0; k < 16; k++) all &= fabsf(y + gx * ((k & 3) - 1.5f) * Q + gz * ((k >> 2) - 1.5f) * Q - c[k]->y) < .025f;
        }
        if (all) {
          put(whole[far_], {cx, y, cz}, {1, gx, 0}, {0, gz, 1}, 1, turnQ, h);
          continue;
        }
        for (int k = 0; k < 16; k++)
          if (c[k]) {
            const int i = k & 3, j = k >> 2;
            const auto rise = [&](const At *e, const At *f, float w) { return e && f && fabsf(e->y - f->y) < .15f ? (f->y - e->y) / w : 0.f; };
            const float ux = rise(c[j * 4 + std::max(0, i - 1)], c[j * 4 + std::min(3, i + 1)], Q * (std::min(3, i + 1) - std::max(0, i - 1))), uz = rise(c[std::max(0, j - 1) * 4 + i], c[std::min(3, j + 1) * 4 + i], Q * (std::min(3, j + 1) - std::max(0, j - 1)));
            put(bit[far_], {(A * 4 + i + .5f) * Q, c[k]->y, (B * 4 + j + .5f) * Q}, {1, ux, 0}, {0, uz, 1}, 1, (turnQ + k) & 3, h);
          }
      }
  }
};
static Turf turf;
