// ============================================================================
//  2. RENDERER
//     One vertex format, one "uber" material shader with procedural surfaces.
//     Frame: sun shadow cascades -> mirrored scene (puddles, water) -> HDR MSAA
//     scene -> ambient occlusion, bloom, sun shafts -> grade (or VHS look).
// ============================================================================

enum Mat : uint8_t {
  M_PLAIN,
  M_BRICK,
  M_ASPHALT,
  M_SIDEWALK,
  M_WINDOW,
  M_SHOPWIN,
  M_SIGN,
  M_METAL,
  M_WOOD,
  M_PLY,
  M_WATER,
  M_CLOTH,
  M_LEAF,
  M_FENCE,
  M_STONE,
  M_PAVER,
  M_GLOW,
  M_CARPAINT,
  M_SKIN,
  M_PAINT,
  M_ROOF,
  M_CORRUGATE,
  M_PANE,
  M_RUBBER,
  M_GRIP,
  M_GRASS,
  M_ROCK,
  M_RIVER,
  M_CURTAIN,
  M_FACADE,
  M_SCREEN,
  M_WEAR,
  M_HAIR,
  M_FLESH,
  M_BODY,  // the last four only on people, see drawPerson: they have a program of their own, FM_BODY. For the rest see the renderer notes: M_FACADE and M_CURTAIN draw a whole wall of windows on one quad, M_SCREEN is a moving video billboard
  M_INDOOR,
  M_HAND  // clock hand: turn about the pin in VS_SCENE, then shade as metal
};

static const int LX = 7, LY = 3, LZ = 4, LN = LX * LY * LZ;  // soft-body lattice: nodes along the length, height and width of a vehicle

struct Vtx {
  vec3 p, n;
  vec2 uv;
  uint8_t c[4];
  uint8_t m[4];
  uint8_t lod = 0;  // 1: only in the finest level, 2: only in the coarser ones, whole. See cook()
  uint16_t house = 0;  // of Mesh::house, from 1 on
};  // m = material, roughness, emissive, parameter
struct Finish {
  vec3 col{.8f, .8f, .8f};
  Mat mat = M_PLAIN;
  float rough = .7f, emis = 0, param = 0;
};
struct Mesh {
  std::vector<Vtx> v;
  std::vector<uint32_t> i;
  std::vector<vec2> house;  // where each stands that changes between near and far as one (Vtx::lod)
  uint16_t now = 0;         // the one being built
  void clear() {
    v.clear();
    i.clear();
    house.clear(), now = 0;
  }
};
struct Ring {
  vec3 c, a, b;
  vec3 col;
  Mat mat = M_CLOTH;
  float rough = .85f;
};  // ellipse cross-section used by lofts

static Finish S(vec3 c, Mat m = M_PLAIN, float r = .7f, float e = 0, float p = 0) {
  Finish s;
  s.col = c;
  s.mat = m;
  s.rough = r;
  s.emis = e;
  s.param = p;
  return s;
}
static Finish S(unsigned h, Mat m = M_PLAIN, float r = .7f, float e = 0, float p = 0) { return S(rgb(h), m, r, e, p); }

struct MB {  // mesh builder: writes into a Mesh through a transform
  Mesh *out;
  mat4 X;
  Finish st;
  uint8_t lod = 0;  // see Vtx
  bool animated;  // the scene can queue a pose. Building a static model still needs its vertices here.
  explicit MB(Mesh *m, bool animate = false) : out(m), animated(animate) {}
  static uint8_t b8(float f) { return (uint8_t)(sat(f) * 255.f + .5f); }
  uint32_t vert(vec3 p, vec3 n, vec2 uv) {
    Vtx v;
    v.p = xform(X, p);
    v.n = norm(xdir(X, n));
    v.uv = uv;
    v.c[0] = b8(st.col.x);
    v.c[1] = b8(st.col.y);
    v.c[2] = b8(st.col.z);
    v.c[3] = 255;
    v.m[0] = st.mat;
    v.m[1] = b8(st.rough);
    v.m[2] = b8(st.emis);
    v.m[3] = b8(st.param);
    v.lod = lod;
    v.house = out->now;
    out->v.push_back(v);
    return (uint32_t)out->v.size() - 1;
  }
  void tri(uint32_t a, uint32_t b, uint32_t c) {
    out->i.push_back(a);
    out->i.push_back(b);
    out->i.push_back(c);
  }
  // Counter-clockwise quad seen from outside. UVs default to metres measured along the edges.
  void quad(vec3 a, vec3 b, vec3 c, vec3 d) {
    vec3 n = cross(b - a, c - a), t, w;
    if (dot(n, n) < 1e-10f) n = cross(c - a, d - b);  // two corners in one place, as at the foot of a wall that runs out
    n = norm(n);
    if (fabsf(n.y) > .75f) {
      t = norm(vec3{1, 0, 0} - n * n.x);
      w = cross(t, n);
    } else {
      t = norm(cross(vec3{0, 1, 0}, n));
      w = cross(n, t);
    }
    auto uv = [&](vec3 p) { return vec2{dot(p, t), dot(p, w)}; };
    uint32_t i = vert(a, n, uv(a));
    vert(b, n, uv(b));
    vert(c, n, uv(c));
    vert(d, n, uv(d));
    tri(i, i + 1, i + 2);
    tri(i, i + 2, i + 3);
  }
  void quadUV(vec3 a, vec3 b, vec3 c, vec3 d, vec4 r) {  // r = u0 v0 u1 v1, a is bottom-left
    vec3 n = norm(cross(b - a, c - a));
    uint32_t i = vert(a, n, {r.x, r.y});
    vert(b, n, {r.z, r.y});
    vert(c, n, {r.z, r.w});
    vert(d, n, {r.x, r.w});
    tri(i, i + 1, i + 2);
    tri(i, i + 2, i + 3);
  }
  void box(vec3 c, vec3 h, int skip = 0) {  // skip bits: 1=-x 2=+x 4=-y 8=+y 16=-z 32=+z
    vec3 a = c - h, b = c + h;
    if (!(skip & 32)) quad({a.x, a.y, b.z}, {b.x, a.y, b.z}, {b.x, b.y, b.z}, {a.x, b.y, b.z});
    if (!(skip & 16)) quad({b.x, a.y, a.z}, {a.x, a.y, a.z}, {a.x, b.y, a.z}, {b.x, b.y, a.z});
    if (!(skip & 2)) quad({b.x, a.y, b.z}, {b.x, a.y, a.z}, {b.x, b.y, a.z}, {b.x, b.y, b.z});
    if (!(skip & 1)) quad({a.x, a.y, a.z}, {a.x, a.y, b.z}, {a.x, b.y, b.z}, {a.x, b.y, a.z});
    if (!(skip & 8)) quad({a.x, b.y, b.z}, {b.x, b.y, b.z}, {b.x, b.y, a.z}, {a.x, b.y, a.z});
    if (!(skip & 4)) quad({a.x, a.y, a.z}, {b.x, a.y, a.z}, {b.x, a.y, b.z}, {a.x, a.y, b.z});
  }
  void bbox(vec3 lo, vec3 hi, int skip = 0) { box((lo + hi) * .5f, (hi - lo) * .5f, skip); }
  void roundBox(vec3 c, vec3 h, float r) {  // box with chamfered edges; catches highlights
    r = std::min(r, std::min(h.x, std::min(h.y, h.z)) * .98f);
    vec3 q = h - vec3{r, r, r};
    for (int ax = 0; ax < 3; ax++)
      for (int s = -1; s <= 1; s += 2) {
        vec3 n{ax == 0 ? (float)s : 0, ax == 1 ? (float)s : 0, ax == 2 ? (float)s : 0};
        vec3 u = ax == 0 ? vec3{0, 1, 0} : ax == 1 ? vec3{0, 0, 1} : vec3{1, 0, 0}, w = cross(n, u);
        vec3 o = c + n * (ax == 0 ? h.x : ax == 1 ? h.y : h.z), U = u * fabsf(dot(u, q)), W = w * fabsf(dot(w, q));
        quad(o - U - W, o + U - W, o + U + W, o - U + W);
      }
    for (int e = 0; e < 12; e++) {
      int ax = e / 4, a1 = (ax + 1) % 3, a2 = (ax + 2) % 3;
      float s1 = e & 1 ? 1 : -1, s2 = e & 2 ? 1 : -1;
      auto v = [&](int k, float f) { return vec3{k == 0 ? f : 0, k == 1 ? f : 0, k == 2 ? f : 0}; };
      auto g = [&](vec3 t, int k) { return k == 0 ? t.x : k == 1 ? t.y : t.z; };
      vec3 L = v(ax, g(q, ax)), A = c + v(a1, s1 * g(h, a1)) + v(a2, s2 * g(q, a2)), B = c + v(a1, s1 * g(q, a1)) + v(a2, s2 * g(h, a2));
      vec3 n = v(a1, s1) + v(a2, s2);
      if (dot(cross(L * 2.f, B - A), n) > 0)
        quad(A - L, A + L, B + L, B - L);
      else
        quad(A + L, A - L, B - L, B + L);
    }
    for (int k = 0; k < 8; k++) {
      float sx = k & 1 ? 1 : -1, sy = k & 2 ? 1 : -1, sz = k & 4 ? 1 : -1;
      vec3 A = c + vec3{sx * h.x, sy * q.y, sz * q.z}, B = c + vec3{sx * q.x, sy * h.y, sz * q.z}, C = c + vec3{sx * q.x, sy * q.y, sz * h.z},
           n = norm(vec3{sx, sy, sz});
      uint32_t i = vert(A, n, {A.x, A.y});
      vert(B, n, {B.x, B.y});
      vert(C, n, {C.x, C.y});
      if (sx * sy * sz > 0) tri(i, i + 1, i + 2);
      else tri(i, i + 2, i + 1);
    }
  }
  void cyl(vec3 a, vec3 b, float r0, float r1, int seg = 12, bool caps = true) {
    vec3 d = norm(b - a), u = fabsf(d.y) < .9f ? norm(cross(d, vec3{0, 1, 0})) : norm(cross(d, vec3{1, 0, 0})), w = cross(d, u);
    float L = len(b - a), sl = L > 1e-5f ? (r0 - r1) / L : 0;
    uint32_t base = 0;
    for (int i = 0; i <= seg; i++) {
      float t = TAU * i / seg;
      vec3 n = u * cosf(t) + w * sinf(t);
      uint32_t k = vert(a + n * r0, n + d * sl, {t * r0, 0});
      vert(b + n * r1, n + d * sl, {t * r0, L});
      if (!i) base = k;
    }
    for (int i = 0; i < seg; i++) {
      uint32_t k = base + i * 2;
      tri(k, k + 2, k + 3);
      tri(k, k + 3, k + 1);
    }
    if (caps)
      for (int e = 0; e < 2; e++) {
        vec3 c = e ? b : a, n = e ? d : -d;
        float r = e ? r1 : r0;
        if (r < 1e-4f) continue;
        uint32_t m = vert(c, n, {0, 0});
        for (int i = 0; i <= seg; i++) {
          float t = TAU * i / seg;
          vec3 q = u * cosf(t) + w * sinf(t);
          vert(c + q * r, n, {cosf(t) * r, sinf(t) * r});
        }
        for (int i = 0; i < seg; i++) tri(m, m + 1 + i + (e ? 0 : 1), m + 1 + i + (e ? 1 : 0));
      }
  }
  void tube(const std::vector<vec3> &p, float r, int seg = 8) {
    for (size_t i = 0; i + 1 < p.size(); i++) cyl(p[i], p[i + 1], r, r, seg, false);
    for (auto &q : p) ball(q, {r, r, r}, seg, 4);
  }
  void ball(vec3 c, vec3 r, int seg = 14, int ring = 9) {
    uint32_t base = (uint32_t)out->v.size();
    for (int j = 0; j <= ring; j++)
      for (int i = 0; i <= seg; i++) {
        float a = PI * j / ring - PI / 2, t = TAU * i / seg;
        vec3 n{cosf(a) * cosf(t), sinf(a), cosf(a) * sinf(t)};
        vert(c + n * r, {n.x / r.x, n.y / r.y, n.z / r.z}, {t * r.x, a * r.y});
      }
    for (int j = 0; j < ring; j++)
      for (int i = 0; i < seg; i++) {
        uint32_t k = base + j * (seg + 1) + i;
        tri(k, k + seg + 1, k + seg + 2);
        tri(k, k + seg + 2, k + 1);
      }
  }
  // A leafy crown to look at from afar: three upright pictures of one crossing each other and one lying flat, shaded like a ball. e: half sizes.
  void crown(vec3 c, vec3 e, vec3 col, float turn = 0) {
    Finish keep = st;
    st = S(col, M_LEAF, .9f, 0, .5f);
    for (int k = 0; k < 4; k++) {
      float a = turn + k * PI / 3;
      vec3 u = vec3{cosf(a), 0, sinf(a)} * (e.x * 1.22f), w = k < 3 ? vec3{0, e.y * 1.18f, 0} : vec3{-sinf(a), 0, cosf(a)} * (e.z * 1.22f),
           o = k < 3 ? c : c + vec3{0, e.y * .22f, 0};
      uint32_t v = (uint32_t)out->v.size();
      for (int i = 0; i < 4; i++) {
        float x = i == 1 || i == 2 ? 1.f : -1.f, y = i > 1 ? 1.f : -1.f;
        vert(o + u * x + w * y, u * (x / e.x) + w * (y / (k < 3 ? e.y : e.z)) + vec3{0, k < 3 ? .3f : 1.4f, 0}, {k + (x + 1) * .5f, (y + 1) * .5f});
      }
      tri(v, v + 1, v + 2);
      tri(v, v + 2, v + 3);
    }
    st = keep;
  }
  // Smooth surface through a list of elliptical rings; the workhorse behind people, cars and cloth.
  void loft(const Ring *rg, int n, int seg = 12, bool caps = true, float pw = 1.f) {
    uint32_t base = (uint32_t)out->v.size();
    Finish keep = st;
    std::vector<vec3> P(n * (seg + 1));
    for (int j = 0; j < n; j++)
      for (int i = 0; i <= seg; i++) {
        float t = TAU * (i % seg) / seg, c = cosf(t), s = sinf(t);
        if (pw != 1.f) {
          c = sgn(c) * powf(fabsf(c), pw);
          s = sgn(s) * powf(fabsf(s), pw);
        }
        P[j * (seg + 1) + i] = rg[j].c + rg[j].a * c + rg[j].b * s;
      }
    for (int j = 0; j < n; j++) {
      st.col = rg[j].col;
      st.mat = rg[j].mat;
      st.rough = rg[j].rough;
      for (int i = 0; i <= seg; i++) {
        int ip = (i + 1) % seg, im = (i + seg - 1) % seg, jp = std::min(j + 1, n - 1), jm = std::max(j - 1, 0);
        vec3 q = P[j * (seg + 1) + i], du = P[j * (seg + 1) + ip] - P[j * (seg + 1) + im], dv = P[jp * (seg + 1) + i] - P[jm * (seg + 1) + i];
        vec3 nn = cross(du, dv);
        vec3 rad = q - rg[j].c;
        if (len(nn) < 1e-9f) nn = rad;
        if (dot(nn, rad) < 0 && len(rad) > 1e-5f) nn = -nn;
        vert(q, nn, {(float)i / seg, (float)j / std::max(1, n - 1)});
      }
    }
    for (int j = 0; j + 1 < n; j++)
      for (int i = 0; i < seg; i++) {
        uint32_t k = base + j * (seg + 1) + i;
        tri(k, k + seg + 1, k + seg + 2);
        tri(k, k + seg + 2, k + 1);
      }
    if (caps)
      for (int e = 0; e < 2; e++) {
        int j = e ? n - 1 : 0;
        st.col = rg[j].col;
        st.mat = rg[j].mat;
        st.rough = rg[j].rough;
        vec3 nn = norm(rg[j].c - rg[e ? n - 2 : 1].c);
        uint32_t m = vert(rg[j].c, nn, {0, 0});
        for (int i = 0; i <= seg; i++) vert(P[j * (seg + 1) + i], nn, {0, 0});
        for (int i = 0; i < seg; i++) tri(m, m + 1 + i, m + 2 + i);
      }
    st = keep;
  }
};

// ---- scene shaders: sky, haze, reflections, lamps and every procedural material ----

// Shared by every stage that needs light, sky or weather. The Frame block is filled once per frame by Renderer::environment().
static const char *GLSL_COMMON = R"GLSL(
layout(std140) uniform Frame{ mat4 uSh[4]; vec4 uPal[18],uPud[16],uRip[8]; vec4 uSunT,uSunC,uSky,uMoon,uEnvA,uEnvB,uGridP,uFog,uRainP; mat4 uRainM; vec4 uSeas,uEdge,uEdgeK,uHor[8],uIce,uYear,uDome,uOpenK,uOut,uArcade,uCourts,uConcourse,uGames,uCinema,uGate; };
#define PACK (uRainP.y>.5)      // a city pack: heights above the sea say nothing there
      // uYear.x: day of the year, for the trees of a city pack; y: which part of the pattern the clouds of that day are; z: how much more or less of them than usual. w: 1 when FS_SSR lays the sky and the banks on open water, which then must not have the sky already. uSeas: snow on the ground, then 1 in summer, in spring, in winter; nothing of these in autumn
      // uDome, at night: light over the city low in the sky, xz towards it, y all round, w towards it
#define uSun uSunT.xyz
// High Score and its stair have their own lights after the mall closes.
bool gamesRoom(vec3 at, out vec2 p){
  vec2 d=at.xz-uGames.xy;
  vec2 u=.70710678*vec2(uConcourse.z-uConcourse.w,uConcourse.z+uConcourse.w);
  p=vec2(dot(d,u),dot(d,vec2(-u.y,u.x)));
  if(p.x>40.&&p.x<52.&&p.y>47.&&p.y<67.5) return true;
  if(at.y<uArcade.z-uConcourse.y-.01) return false;
  return (p.x> -19.5&&p.x<51.3&&p.y>8.&&p.y<66.8)||(p.x>1.&&p.x<18.&&p.y> -1.2&&p.y<=8.);
}
bool cinemaRoom(vec3 at, out vec2 p){
  vec2 d=at.xz-uCinema.xy;
  vec2 u=.70710678*vec2(uConcourse.z-uConcourse.w,uConcourse.z+uConcourse.w);
  p=vec2(dot(d,u),dot(d,vec2(-u.y,u.x)));
  return p.y> -69.4&&p.y<.22&&(p.y< -30.5?p.x> -49.3&&p.x<16.3:p.x> -12.7&&p.x<11.3&&at.y<uArcade.z+5.1);
}
// Of the lamps in a mall: 0 before its door, 1 behind it. Far along the hall the line of the door means nothing.
float behindDoor(vec2 p){
  float l=length(uGate.zw); if(l<.5) return 1.;
  float k=smoothstep(1.5,-1.5,dot(p-uGate.xy,uGate.zw)/l);
  return l>1.5?max(k,smoothstep(14.,20.,distance(p,uGate.xy))):k;
}
float indoorLight(vec3 at){
  vec2 p;
  if(uGames.w>0.&&gamesRoom(at,p)) return uGames.z;
  if(uCinema.w>0.&&cinemaRoom(at,p)) return uCinema.z*(p.y< -30.5&&(p.y< -50.||p.y> -45.)?.24:1.);
  return uArcade.w;
}
#define uTime uSunT.w
#define uSunCol uSunC.rgb
#define uExp uSunC.a
#define uStreetLamps uSky.w      // same switch and dusk fade for glass, light on the road and distant points
#define uNight uEnvA.x
#define uWet uEnvA.y
#define uRain uEnvA.z
#define uHomes uEnvA.w
float power(vec2 p){ return distance(p,uOut.xy)<uOut.z?1.-uOut.w:1.; }      // 0 where the street has no current, see Renderer::outage
#define uOffice uEnvB.x
#define uGain uEnvB.y
#define uCloud uEnvB.z
#define uNPud int(uEnvB.w)
uniform vec3 uCam; uniform vec2 uRes; uniform sampler2D uNoise,uLDat; uniform usampler2D uLIdx;
const float PI=3.14159265;
float h11(float p){p=fract(p*.1031);p*=p+33.33;p*=p+p;return fract(p);}
float h21(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
vec2 h22(vec2 p){vec3 q=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));q+=dot(q,q.yzx+33.33);return fract((q.xx+q.yz)*q.zy);}
float nsl(vec2 p,float l){return textureLod(uNoise,p,l).r;}
float lum(vec3 c){return dot(c,vec3(.25,.66,.09));}
float toSun(vec3 d){ return dot(normalize(d.xz+1e-5),normalize(uSky.xz+1e-5))*.5+.5; }      // 1 towards the sun's side of the horizon, 0 away from it
// Past the border of a city pack, see edge.h. uEdge: the border, x0 z0 x1 z1. uEdgeK, nothing but 0 in the city: x how far the ground may give way, y the sky, z how bright a line is, w how little it rains
float outOf(vec2 p){ return length(max(max(uEdge.xy-p,p-uEdge.zw),0.)); }
float gloomAt(vec3 d){ return uEdgeK.y>0.?uEdgeK.y*smoothstep(260.,960.,outOf(uCam.xz+normalize(d).xz*700.))*.998:0.; }      // the sky goes out where it stands over nothing, and stays over the city behind
#ifdef RAWSKY
#define LEFT(d) 1.
#else
#define LEFT(d) (1.-gloomAt(d))
#endif
vec3 hazeCol(vec3 d){ float az=toSun(d); return mix(uPal[7].rgb,uPal[6].rgb,az*az*az)*LEFT(d); }
vec3 skyCol(vec3 d){
  float h=clamp(d.y,0.,1.), s=max(dot(d,uSky.xyz),0.), az=toSun(d), a3=az*az*az;
  vec3 c=mix(mix(uPal[1].rgb,uPal[0].rgb,a3),mix(uPal[3].rgb,uPal[2].rgb,a3*az),smoothstep(0.,.26,h)); c=mix(c,uPal[4].rgb,smoothstep(.12,.80,h));
  c+=uPal[7].rgb*((uDome.y+uDome.w*pow(max(dot(normalize(d.xz+1e-5),uDome.xz)*.5+.5,0.),3.))*exp(-h*6.));
  return (c+uPal[5].rgb*(pow(s,7.)*.42+pow(s,80.)*1.1))*LEFT(d);
}
// What a shiny surface at height y sees: sky, and the buildings that stand round the camera, see World::horizon, their windows lit at night. Open country shows its trees only.
float horAt(int i){ i&=31; return uHor[i>>2][i&3]; }
vec3 envAt(vec3 d,float rough,float y){
  vec3 c=skyCol(vec3(d.x,abs(d.y),d.z));
  float az=atan(d.z,d.x)*9.; float id=floor(az); float top=(.16+.34*h11(id+3.))/(1.+max(y-6.,0.)*.016);
  if(PACK){ az=atan(d.z,d.x)*(16./PI)+32.; id=floor(az); int i=int(id); float f=az-id,k=.06+rough;
    top=mix(horAt(i),horAt(f<.5?i-1:i+1),.5*smoothstep(.5-k,.5,abs(f-.5)))-max(y-uCam.y-4.,0.)*.012;
    c=mix(vec3(.052,.060,.038)*uPal[16].w*LEFT(d),c,smoothstep(.02-rough*.2,.07+rough*.4,abs(d.y)+.02*sin(az*1.5*PI))); }
  float w=mix(.004,.25,rough), b=(1.-smoothstep(top-w,top+w,d.y))*(PACK?smoothstep(.02,.05,top):1.);
  vec2 g=vec2(fract(az)*5.,d.y*34.); vec2 f=abs(fract(g)-.5);
  float win=smoothstep(.36+rough*.5,.30-rough*.8,max(f.x,f.y))*(1.-smoothstep(.05,.4,rough))*(PACK?mix(.25,.7,uNight):1.), lit=step(1.-uHomes*.45,h21(floor(g)+id));
  vec3 bc=mix(vec3(.15,.11,.09),vec3(.22,.19,.17),h11(id))*uPal[16].w; bc=mix(bc,vec3(.07,.09,.13)*uPal[16].w,win*.7);
  bc*=.65+.75*max(dot(normalize(d.xz+1e-4),-normalize(uSky.xz+1e-5)),0.); bc+=vec3(.55,.36,.20)*uGain*mix(uHomes*.10,win*lit*.5,1.-smoothstep(.05,.4,rough));
  c=mix(c,bc,b);
  if(d.y<0.) c=mix(c,uPal[16].rgb,smoothstep(0.,-.12-rough*.3,d.y));
  return c;
}
// The same for open water: no street stands around a river, only its banks.
vec3 envSea(vec3 d,float rough,float y){ if(!PACK) return envAt(d,rough,y); return mix(vec3(.052,.060,.038)*uPal[16].w,skyCol(vec3(d.x,abs(d.y),d.z)),smoothstep(.02-rough*.2,.09+rough*.4,d.y+.02*sin(atan(d.z,d.x)*23.))); }
// Aerial perspective: a light, height-dependent haze. A kilometre of street stays readable; rain and fog thicken it.
float hazeAmt(vec3 p){ vec3 v=p-uCam; float d=length(v),k=v.y/uFog.y,h=exp(-max(uCam.y,0.)/uFog.y)*(abs(k)>.001?(1.-exp(-k))/k:1.); return 1.-exp(-d*uFog.x*h-uFog.z*(1.-exp(-d/170.))*min(h,1.)); }
// No number, or an endless one? Asked of its bits: compilers may assume that there is no such thing and leave out x!=x and every comparison made for it, and on Apple chips they do.
bool odd(float x){ return (floatBitsToUint(x)&0x7f800000u)==0x7f800000u; }
vec4 sound(vec4 c){ return odd(c.r)||odd(c.g)||odd(c.b)||odd(c.a)?vec4(0.):c; }      // one odd dot in the picture is enough: the windows of cars look into the picture before, so it comes back larger each time, and the bloom makes a lamp of it
vec3 fogged(vec3 c,vec3 p){ return mix(c,hazeCol(p-uCam),min(hazeAmt(p),.97)); }
// ---- lamps, headlights, sirens, neon. Each cell of a map-aligned grid lists the lights that reach it, strongest first ----
void lamps(vec3 p,vec3 n,vec3 v,float rough,float wrap,inout vec3 dif,inout vec3 spe){
  if(uGridP.w<.5) return; ivec2 c=ivec2(floor((p.xz-uGridP.xy)*uGridP.z)); if(min(c.x,c.y)<0||max(c.x,c.y)>=96) return; float a=max(rough*rough,.02),a2=a*a;
  for(int k=0;k<16;k++){ uint q=texelFetch(uLIdx,ivec2(c.x*4+(k>>2),c.y),0)[k&3]; if(q==0u) return; int i=int(q)-1;
    vec4 A=texelFetch(uLDat,ivec2(0,i),0); vec3 L=A.xyz-p; float d2=dot(L,L),w=1.-d2*A.w; if(w<=0.) continue; vec4 B=texelFetch(uLDat,ivec2(1,i),0); L*=inversesqrt(d2+1e-4);
    float at=w*w/(1.+d2*A.w*7.),gz=.22,hi=24.; if(B.w>0.){ vec4 D=texelFetch(uLDat,ivec2(2,i),0); float c=clamp((-dot(L,D.xyz)-B.w)/(1.-B.w),0.,1.); at*=D.w>.5?c*c*(1.8-.8*c)*mix(1.,.16,smoothstep(-.015,.07,-L.y)):smoothstep(0.,.45,c); if(D.w>.5){ gz=.12; hi=7.; at*=min(1.,.2+d2*.02)*mix(.36,1.,abs(n.y)); } } if(at<.002) continue;      // a headlight is brightest in its middle, fades out sideways and is cut off above the lamp, so that it lights the road and not the faces
    float nl=dot(n,L); if(B.w>0.) nl=mix(nl,1.,gz*step(0.,nl)); dif+=B.rgb*(at*max((nl+wrap)/(1.+wrap),0.));
    if(rough<.8){ vec3 H=normalize(L+v); float nh=clamp(dot(n,H),0.,1.),dd=nh*nh*(a2-1.)+1.; spe+=B.rgb*(at*min(a2/(dd*dd),hi)*.25*clamp(nl,0.,1.)*(.04+.96*pow(1.-clamp(dot(v,H),0.,1.),5.))); } }
}
#ifdef COLOUR
// Has the ground at p lost its surface? By squares of the grid it is built on, each at its own distance. kind: 3 land, 2 road, 1 its paint
float gone1(vec2 p){ vec2 c=floor((p-uEdge.xy)/16.)+.5; float a=uEdgeK.x*smoothstep(370.,670.,outOf(uEdge.xy+c*16.)),t=.04+.9*h21(c); return a>0.?smoothstep(t-.03,t+.03,a):0.; }
float gone(vec2 p,vec2 f){ f=min(f,vec2(24.))*.36; return .25*(gone1(p+f)+gone1(p-f)+gone1(p+vec2(f.x,-f.y))+gone1(p+vec2(-f.x,f.y))); }      // f: a pixel on the ground, so that squares far off do not flicker
// A line every per metres, w to either side of it, over a pixel f metres wide: never narrower than the pixel but paler, and an even tone where they run together.
float ruled(float x,float per,float f,float w){ float q=abs(fract(x/per+.5)-.5)*per,u=max(w,f*.75); return mix((1.-smoothstep(u-f*.75,u+f*.75,q))*min(w/u,1.),min(2.*w/per,1.),smoothstep(.22,.55,f/per)); }
vec3 wire(vec3 p,vec3 e,int kind,vec2 uv){
  vec2 f=vec2(length(vec2(dFdx(e.x),dFdy(e.x))),length(vec2(dFdx(e.z),dFdy(e.z)))),g=vec2(length(vec2(dFdx(uv.x),dFdy(uv.x))),length(vec2(dFdx(uv.y),dFdy(uv.y))))+1e-5; f+=1e-5;
  float d=outOf(p.xz),D=length(e),left=1.-smoothstep(760.,1090.,d),w=(.022+D*.0007)*mix(.35,1.,left),l; if(d>1102.) return vec3(0.);
  if(kind==3){ vec2 q=(p.xz-uEdge.xy); float a=ruled(q.x,16.,f.x,w),b=ruled(q.y,16.,f.y,w); l=(a+b-a*b)*mix(.3,1.,left)*(1.-smoothstep(-.05,.05,smoothstep(810.,1080.,d)-h21(floor(q/16.)+7.5))); }
  else if(kind==2){ float a=ruled(uv.x-.06,64.,g.x,w*1.5),b=ruled(uv.y,8.,g.y,w)*.5; l=(a+b-a*b)*mix(.45,1.2,left); }
  else l=.24*mix(.3,1.,left);
  float m=max(f.x,f.y); l=max(l,(1.-smoothstep(m*.5,m*1.5+.05,abs(d-1099.)))*min(1.,.08/m+.3));      // the last line
  if(l<.002) return vec3(0.); vec3 dl=vec3(0.),sl=dl; lamps(p,vec3(0.,1.,0.),normalize(-e),1.,1.,dl,sl);
  return l*(vec3(.13,1.,.36)*uEdgeK.z+dl*vec3(.45,1.,.62)*.6);
}
#endif
// The city's street lamps beyond the reach of real lights: pools along the kerbs, seen from afar as strings of orange. x: strength at p
float lampGlow(vec3 p){ float d=length(p.xz-uCam.xz),f=smoothstep(120.,175.,d)*power(p.xz); if(f<=0.||uStreetLamps<=0.) return 0.; vec2 q=p.xz; float in_=PACK?1.:step(-478.,q.x)*step(q.x,1908.),lo=PACK?0.:in_>0.?p.y:q.x<-1370.?p.y-40.:p.y-2.; f*=mix(.14,1.,in_); float r=(.55+.45*cos(q.x*.2417))*(.55+.45*cos(q.y*.2417)); return (PACK?.55:1.)*f*uStreetLamps*exp(-max(lo-1.,0.)*.13)*mix(.45,.35+r,exp(-d*.0018)); }
// ---- rain lying on the ground. x: damp, y: standing water, z: depth ----
vec3 pools(vec2 p){ if(uWet<.01) return vec3(0.); float n=nsl(p*.021,1.)*.55+nsl(p*.093+.31,1.)*.45; return vec3(uWet,smoothstep(.565,.625,n+uWet*.055)*smoothstep(.15,.7,uWet),clamp((n-.55)*6.,0.,1.)); }
// ---- ice, as Snow::ice() has it: which squares of 2 m it forms on, how far it has, and the patches it comes in ----
uniform sampler2D uIceMap;
// What a plough or a sprinkler has been over, see Swept: x bare, y a ridge of snow. By squares of a metre, four to one of the chart
vec2 sweptAt(vec2 p,float y){ if(uIce.w<.1||uIce.w>.5&&uIce.w<1.5) return vec2(0.); vec2 e=abs(p-uCam.xz); float far=max(e.x,e.y); if(far>250.) return vec2(0.); vec2 g=p-.5,c=floor(g),u=smoothstep(0.,1.,g-c),o=vec2(0.); for(int i=0;i<4;i++){ ivec2 q=ivec2(c)+ivec2(i&1,i>>1); vec4 t=texelFetch(uIceMap,(q>>1)&255,0); if(y<=t.a) continue; int b=int(t.g+.5)>>(1+2*((q.x&1)+2*(q.y&1))); o+=vec2(float(b&1),float(b>>1&1))*mix(1.-u.x,u.x,float(i&1))*mix(1.-u.y,u.y,float(i>>1)); }
  return o*smoothstep(250.,215.,far); }
float iceAt(vec2 p,float y){ if(uIce.w<.5) return 0.; float n=sin(p.x*.83+sin(p.y*.47)*2.)+sin(p.y*1.07+sin(p.x*.39)*2.); vec2 e=abs(p-uCam.xz); float far=max(e.x,e.y); if(n<.55||far>122.) return 0.; vec2 g=p*.5-.5,c=floor(g),u=g-c; vec3 w=vec3(0.); for(int i=0;i<4;i++){ ivec2 q=ivec2(i&1,i>>1); vec4 t=texelFetch(uIceMap,(ivec2(c)+q)&255,0); t.g=mod(t.g,2.); if(y>t.a) w+=t.rgb*mix(1.-u.x,u.x,float(q.x))*mix(1.-u.y,u.y,float(q.y)); }      // a: what lies lower is under a bridge, where no rain falls
  float f=mix(1.9,.55,clamp(dot(w,uIce.rgb),0.,1.)); return smoothstep(f,f+.25,n)*smoothstep(122.,100.,far); }
vec2 dropRings(vec2 p,float cell,float rate){      // slope of small rings from scattered falling drops
  vec2 g=vec2(0.); for(int k=0;k<3;k++){ vec2 q=p/cell+float(k)*7.31; vec2 gi=floor(q); float s=h21(gi+float(k)*13.),t0=uTime*rate+s*7.,t=fract(t0); vec2 dv=(fract(q)-.5-(h22(gi+floor(t0)*3.7)-.5)*.5)*cell; float r=length(dv),x=(r-t*cell*.46)/(cell*.075);
    g+=dv/(r+1e-3)*cos(x*2.4)*exp(-x*x*.55)*(1.-t)*(1.-t)*smoothstep(.02,.22,t); } return g;
}
// An inland river slides by like oil, with a breath of wind here and there.
float riverAmp(vec2 p){ float w=nsl(p*.017+uTime*vec2(.004,-.003),2.); return .035+.10*w*w+.10*uRain; }
// River surface: wind waves from three layers of a slope map. xy: mean slope over the pixel, z: how much the slopes inside it vary, w: height
uniform sampler2D uWave;
vec4 river(vec2 p,float amp){ vec2 w=vec2(-.79,.61)*uTime; vec4 a=texture(uWave,(p+w*1.7)/11.),b=texture(uWave,(p.yx*vec2(1.,-1.)+w.yx*2.6)/37.+.3),c=texture(uWave,(p+w*4.1)/131.+.6); vec2 bs=vec2(-b.y,b.x);
  vec2 s=a.xy*.55+bs*.60+c.xy*.45; float v=max(a.z-dot(a.xy,a.xy),0.)*.30+max(b.z-dot(b.xy,b.xy),0.)*.36+max(c.z-dot(c.xy,c.xy),0.)*.20; return vec4(s*amp,v*amp*amp,a.w*.25+b.w*.4+c.w*.35); }
)GLSL";

// Attributes 5..9 place an instance: rows of its matrix, paint colour (w: use it) and 1 + its row in the deformation texture. Static tiles leave them at their
// constant defaults.
static const char *VS_SCENE = R"GLSL(
layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in vec4 aC; layout(location=4) in vec4 aM;
layout(location=5) in vec4 aI0; layout(location=6) in vec4 aI1; layout(location=7) in vec4 aI2; layout(location=8) in vec4 aTint; layout(location=9) in float aDef;
#if defined(COVER)||defined(SEEN)
invariant gl_Position;
#endif
uniform mat4 uVP; uniform vec3 uFrom; uniform sampler2D uDef; uniform float uGust,uHour;   // uVP looks out from uFrom. Kilometres off the middle of the map a float knows millimetres at best, and a plate would sink into its bumper
#ifdef MIRROR
uniform float uPlane;
#endif
#ifdef COLOUR
out vec4 vN; out vec4 vC;
#ifdef P_BODY
out float vU;                                      // how far round a sleeve, a leg or the trunk
#endif
#endif
#if defined(COLOUR)||defined(CUTDEPTH)
out vec3 vP; out vec2 vUV; flat out int vId;
#ifdef COLOUR
uniform vec3 uCam;
#endif
out vec3 vE;                                                         // vP from the eye. Kilometres from the origin vP comes in steps of half a millimetre, wider than a pixel on the dashboard: slopes are taken from this
#endif
// Soft body: trilinear displacement by the vehicle's lattice (same as latticeAt), and the normal carried through its gradient so that creases catch the light.
float fold(float x){ x=abs(fract(x)-.5)*2.; return x*x*1.7+x*.3-1.; }
// Sheet metal does not shrink, it folds: sharp crests over round valleys that cross each other at a slant. p: undeformed point, k: how much the skin is squeezed along the car, across it, and sheared. Height in metres.
vec4 folds(vec3 p){ float s=p.z*.9+p.y*1.15,w=sin(s*1.7+p.x*2.9)*.30+sin(p.x*4.7-s*3.1+1.)*.17,u=.5+.5*sin(p.x*2.3-s*3.7+w*3.),v=1.-.75*u; return vec4(fold(p.x*1.7+s*.95+w)*(.35+.65*u),fold(p.x*2.1-s*1.4-w*.8+.3)*v,fold(p.x*4.3+s*2.7+w*2.+.1)*(1.-abs(u*2.-1.)*.6),fold(s*2.3+p.x*.5+w)*(.4+.6*v)); }
float crease(vec4 f,vec3 k){ return k.x*(.085*f.x+.075*f.y+.022*f.z)+k.y*(.085*f.w+.04*f.y)+k.z*(.03*f.x+.03*f.y); }
// The folds rise along a direction that depends on the place alone, not on the normal, so that panels that share an edge stay closed.
void bend(inout vec3 p,inout vec3 n,out vec3 sq,out float amt){ int r=int(aDef+.5)-1; vec4 h=texelFetch(uDef,ivec2(84,r),0); vec3 g=clamp((vec3(p.x,p.y-h.w,p.z)/h.xyz*.5+.5)*vec3(6.,2.,3.),vec3(0.),vec3(5.999,1.999,2.999)); ivec3 i=ivec3(g); vec3 f=g-vec3(i),o=vec3(0.),dx=o,dy=o,dz=o;
  for(int c=0;c<8;c++){ ivec3 e=ivec3(c&1,(c>>1)&1,c>>2); vec3 d=texelFetch(uDef,ivec2(((i.x+e.x)*3+i.y+e.y)*4+i.z+e.z,r),0).xyz,w=mix(1.-f,f,vec3(e)),s=vec3(e)*2.-1.; o+=d*(w.x*w.y*w.z); dx+=d*(s.x*w.y*w.z); dy+=d*(s.y*w.x*w.z); dz+=d*(s.z*w.x*w.y); }
  vec3 X=vec3(1,0,0)+dx*3./h.x,Y=vec3(0,1,0)+dy/h.y,Z=vec3(0,0,1)+dz*1.5/h.z; sq=clamp(vec3(1.-X.x,1.-Z.z,.5*(abs(X.y)+abs(X.z)+abs(Z.x)+abs(Z.y))),vec3(0.),vec3(.8,.8,.5)); vec3 q=p; p+=o+normalize(vec3(0.,.35+max(p.y-h.w,-.2*h.y),p.z))*(crease(folds(q),sq)*.55); n=n.x*cross(Y,Z)+n.y*cross(Z,X)+n.z*cross(X,Y); amt=length(o); }
#if defined(P_BASE)&&defined(COLOUR)
out vec3 vB; out vec3 vK;
#ifndef P_BODY
flat out int vKit;      // of a customized car, see coat(): 1 + its rows, part of it << 8, how dark the metal was meant to be << 16. 0: any other
#endif
#endif
void main(){ vec3 p=aP,n=aN.xyz,sq=vec3(0.); float amt=0.; int m=int(aM.x*255.+.5); if(aDef>.5){ bend(p,n,sq,amt); if(m==19||m==6) p+=normalize(n)*min(.16*(sq.x+sq.y+sq.z)+.02*amt,.035); }
#ifdef TOWN
  if(m==36){  // aUV measures metres from the pin with the hand pointing to twelve
    float a=6.28318531*fract(aM.w>0.?uHour:uHour/12.);
    vec2 d=mat2(cos(a),-sin(a),sin(a),cos(a))*aUV-aUV;
    p+=normalize(cross(vec3(0.,1.,0.),n))*d.x+vec3(0.,d.y,0.); m=7;
  }
#endif
  vec4 q=vec4(p,1.),w=vec4(dot(aI0,q),dot(aI1,q),dot(aI2,q),1.); vec3 sway=w.xyz; if(m==12){ float g=uGust,a=.035+.03*sin(g*.43+w.x*.031+w.z*.023); w.x+=a*sin(g*1.9+w.x*.55+w.z*.37+w.y*.6)+.012*sin(g*6.3+dot(w.xyz,vec3(2.1,3.3,1.7))); w.z+=a*cos(g*1.6+w.x*.41-w.z*.52+w.y*.5); w.y+=.5*a*sin(g*2.7+w.x*.9+w.z*.7); } sway=m==12?w.xyz-sway:vec3(0.);      // foliage stirs in the wind
#if defined(COLOUR)&&defined(TOWN)&&defined(P_BASE)
  float wire=0.; if(m==0&&aM.w>.99){ float r=aM.y*.1,g=clamp(length(w.xyz-uCam)*.00075-r,0.,.45); p+=n*g; wire=g/(g+r); }      // wires, see Kit::townWires: never much thinner than a pixel, or they fall to pieces, and paler for it. aM.y: ten times how thick they are
#endif
  gl_Position=uVP*vec4(vec3(dot(aI0.xyz,p),dot(aI1.xyz,p),dot(aI2.xyz,p))+(vec3(aI0.w,aI1.w,aI2.w)-uFrom)+sway,1.);
#ifdef COLOUR
  vN=vec4(dot(aI0.xyz,n),dot(aI1.xyz,n),dot(aI2.xyz,n),amt); vec3 c=aC.rgb; if(m==17&&aTint.w>0.) c*=aTint.rgb; if(m==0&&aTint.w>.7&&aTint.w<.8&&c.g>c.r*1.02&&c.b<c.g*.82) c=aTint.rgb*min(c.g*4.65,1.15); c=pow(c,vec3(2.2)); c*=.94-.30*pow(dot(c,vec3(.33)),1.5); vC=vec4(c,m==12||m==1||m==14?aC.a:aM.y);      // brick and stone: how clean, see Kit::stained()
#ifdef P_BODY
  vU=aC.a;
#elif defined(P_RICH)
  if(m==5) vC.r=aC.r;      // trading days, without colour correction
#endif
      // leaves: how much light reaches them inside the crown

  vE=vec3(dot(aI0.xyz,p),dot(aI1.xyz,p),dot(aI2.xyz,p))+(vec3(aI0.w,aI1.w,aI2.w)-uCam);
#ifdef TOWN
#ifdef P_BASE
  if(m==35&&aM.w>.074&&aM.w<.085){
    // The low three bits choose the package. Change the dyes by shelf and by product.
    float tag=max(0.,aTint.x-1.);
    float dye=fract(.618*floor(tag/8.)+dot(aC.rgb,vec3(2.,3.,1.)));
    vec3 ink=dye<.32?c:dye<.66?c.brg:c.gbr;
    vC=vec4(mix(ink,vec3(.8,.76,.68),.25*step(.83,dye)),mod(tag,8.));
  }
  if(m==0&&aM.w>.99) vC=vec4(mix(vC.rgb,vec3(.16,.19,.24),.60*wire),.75);
#endif
  if(m==2&&aM.y>.99) gl_Position.z-=gl_Position.w*2e-7;              // lanes over their road
#endif
  if(m==19||m==6) gl_Position.z-=gl_Position.w*5e-7;                 // paint and posters win over the surface they lie on, however far away
#endif
#if defined(P_BASE)&&defined(COLOUR)
  vB=aP; vK=sq;
#ifndef P_BODY
  vKit=m==17&&aTint.w>1.5?int(aTint.w+.5)-1|int(aM.z*15.+.5)<<8|int(aC.r*255.+.5)<<16:0;
#endif
#endif
#ifdef CUTDEPTH
  vE=gl_Position.w>0.?vec3(dot(aI0.xyz,p),dot(aI1.xyz,p),dot(aI2.xyz,p))+(vec3(aI0.w,aI1.w,aI2.w)-uFrom):vec3(0.);
#endif
#if defined(COLOUR)||defined(CUTDEPTH)
  vP=w.xyz; vUV=aUV; vId=m|int(aM.w*255.+.5)<<8|(m==17&&aTint.w>1.5?0:int(aM.z*255.+.5))<<16; if(m==17&&aTint.w>0.&&aTint.w<1.5&&fract(sin(dot(floor(aTint.rgb*63.),vec3(1.,7.,31.)))*43.7)>.42) vId|=1<<24; if(aDef>.5) vId|=1<<25; if(aTint.w<-.5) vId|=1<<26; 
#if defined(TOWN)&&defined(P_BASE)
  if(aTint.w>0.&&(m==17||m==0||m==7||m==23)){ float o=fract(sin(dot(floor(aTint.rgb*63.),vec3(17.,3.,11.)))*91.7); if(m==17) vId=(vId&~0xff00)|int(o*255.)<<8; else vId|=1<<30; }      // how dirty this car is; and what else hangs on it low down
#endif
#ifndef P_BODY
  if(m!=12) vId|=(3-int(aC.a*3.+.5))<<27;
#endif
      // bits 27 and 28: land past the border, see edge.h; bit 24: this colour of car paint carries flakes; 25: the body is bent; 26: stands outdoors for good, so that snow settles on it
#endif
#if defined(TOWN)&&(defined(COLOUR)||defined(CUTDEPTH))
  if(m==12&&aM.z<.002&&abs(aI0.w)+abs(aI2.w)>0.) vId|=(((int(floor(aI0.w))*73)^(int(floor(aI2.w))*151))&255|1)<<16;      // which tree it is, as Kit::leafOwn()
#endif
#if defined(TOWN)&&defined(COLOUR)
  if(m==12&&aTint.w<-.5&&abs(aI0.w)+abs(aI2.w)>0.&&mod(floor(aI0.w)*7.+floor(aI2.w)*3.,15.)<.5) vId|=1<<30;      // one tree in fifteen, as redTree(): those that stand by themselves
#endif
#ifdef MIRROR
  gl_ClipDistance[0]=w.y-uPlane-.012;
#endif
}
)GLSL";

// Foliage picture (Renderer::makeLeaves), shared by the scene and the shadow maps. Layers: 0 a branch of small leaves, 1 a twig of big ones, 2 a closed hedge
// that tiles, 3 the crown of a whole tree, 4 leaves lying about. The parameter of M_LEAF picks one: 0 a card (one picture per unit of uv, turned over by its
// whole part; small cards get big leaves), .25 litter, .5 crown, 1 hedge.
// In winter 5 and 6, bare twigs, take the place of 0, 1 and 3. Of the trees of a city pack, foot of the picture where it grows from: .65 a bough of maple, 7, bare 8;
// .85 a bough of spruce, 9; .92 a whole spruce, 10; .78 reeds with their plumes, 11.
static const char *LEAF_GLSL = R"GLSL(
uniform sampler2DArray uLeaf;
// The year of a tree over London, h: which one, 0 .. 1. x: how much of its leaves are out, y: how far they have turned. Buds open from 22 April, the last
// crowns are full on 24 May; from 26 September one after another turns, the colours are at their best past the middle of October, most are bare by 12 November.
vec2 leafLife(float d,float h){ return vec2(clamp((d-112.-h*12.)/20.,0.,1.)*(1.-clamp((d-290.-h*20.)/16.,0.,1.)),clamp((d-268.-h*18.)/18.,0.,1.)); }
float leafLess(float front,float life){ return .9*smoothstep(-.10,.14,front-life*1.25+.11); }      // off the cover: clump by clump
float leafLayer(float par,float metres,float bare){ if(par>.755&&par<.795) return 11.; if(par>.8&&par<.96) return par>.88?10.:9.; if(par>.6&&par<.75) return bare>.5?8.:7.; if(bare>.5&&par<.75&&!(par>.15&&par<.4)) return par>.4?6.:5.; return par>.75?2.:par>.4?3.:par>.15?4.:metres>1.15?0.:1.; }
vec2 leafUV(vec2 uv,float par){ if(par>.6) return uv; vec2 k=floor(uv),f=uv-k; float h=fract(sin(dot(k,vec2(12.98,78.23)))*437.5); if(h>.5) f.x=1.-f.x; if(par<.4&&fract(h*7.)>.5) f.y=1.-f.y; return f; }
)GLSL";

// The scene shader is compiled once per family of materials (P_BASE, P_GROUND, P_WALL, P_RICH, P_CUT, P_PANE, and P_BODY for people): small programs keep far more pixels in flight on
// the GPU than one that knows everything. LOW: the mirror image in puddles.
static const char *FS_SCENE = R"GLSL(
in vec3 vP; in vec4 vN; in vec2 vUV; in vec4 vC; flat in int vId; in vec3 vE;
#ifdef P_BODY
in float vU;
#endif
#ifdef P_BASE
in vec3 vB; in vec3 vK;                           // cars: the point on the undamaged body, and how much the skin there is squeezed
float fold(float x){ x=abs(fract(x)-.5)*2.; return x*x*1.7+x*.3-1.; }
vec4 folds(vec3 p){ float s=p.z*.9+p.y*1.15,w=sin(s*1.7+p.x*2.9)*.30+sin(p.x*4.7-s*3.1+1.)*.17,u=.5+.5*sin(p.x*2.3-s*3.7+w*3.),v=1.-.75*u; return vec4(fold(p.x*1.7+s*.95+w)*(.35+.65*u),fold(p.x*2.1-s*1.4-w*.8+.3)*v,fold(p.x*4.3+s*2.7+w*2.+.1)*(1.-abs(u*2.-1.)*.6),fold(s*2.3+p.x*.5+w)*(.4+.6*v)); }      // the same as in the vertex shader
float crease(vec4 f,vec3 k){ return k.x*(.085*f.x+.075*f.y+.022*f.z)+k.y*(.085*f.w+.04*f.y)+k.z*(.03*f.x+.03*f.y); }
#endif
layout(location=0) out vec4 oC;                    // alpha: how strongly wet ground here mirrors the screen, picked up by the reflection pass
uniform sampler2DArray uAtlas; uniform sampler2D uRefl,uWear,uWords,uRear,uCity,uCover,uStrew,uOpen; uniform vec4 uCityK; uniform float uRearOn; uniform sampler2DArrayShadow uShadow; uniform float uPlane;
#ifdef LOW
const bool hi=false;
#else
const bool hi=true;
#endif
#define ENV(d,r) envAt(d,r,vP.y)
#ifdef SEEN
#define GONE
#else
#define GONE discard
#endif
#ifdef COVER
vec4 out_(vec3 c,float a){ int e=(vId>>27)&3; return vec4(0.,0.,0.,uEdgeK.x>0.&&e>0?a*(1.-gone(vP.xz,max(abs(dFdx(vE.xz)),abs(dFdy(vE.xz))))):a); }
#define out_ outLit
#endif
vec4 out_(vec3 c,float a){ if(odd(a)) a=0.; c=!odd(c.r+c.g+c.b)&&c.r+c.g+c.b<1e20?min(c,vec3(48.)):vec3(0.); if(uEdgeK.x>0.){ int e=(vId>>27)&3; float g=e>0?gone(vP.xz,max(abs(dFdx(vE.xz)),abs(dFdy(vE.xz)))):0.; if(g>0.){ c=mix(c,wire(vP,vE,e,vUV),g); return vec4(mix(fogged(c,vP),c,g*uEdgeK.y*.8),a*(1.-g)); } } return vec4(fogged(c,vP),a); }      // what leaves the shader: neither a glint near infinity nor a sliver of a triangle with no direction may get into the smaller copies of the picture. The test comes first: min() turns no number into 48 on some drivers, and those pixels shone white
float ns(vec2 p){return texture(uNoise,p).r;}
// Northbound. A passing train and the reflection of the high bridge.
vec3 northbound(vec2 uv,float start){
  float t=mod(floor((uTime+start)*24.)/24.,24.);
  vec2 p=uv*vec2(2.,1.);
  float ripple=ns(vec2(p.x*.83,p.y*12.+.24*t))-.5;
  bool lake=p.y<.31;
  if(lake){
    p.x+=ripple*(.08+.33*(.31-p.y));
    p.y=.62-p.y+.048*ripple;
  }
  float night=smoothstep(3.,20.,t), pan=.018*t;
  vec2 moon=p-vec2(1.54-pan,.68-.013*t);
  float r=length(moon);
  vec3 glow=mix(vec3(1.9,.47,.088),vec3(.37,.074,.086),night);
  vec3 sky=mix(glow,vec3(.021,.04,.13),smoothstep(.42,.99,p.y));
  sky+=glow*1.05*exp(-6.*r)+vec3(3.3,2.1,1.1)*(1.-smoothstep(.087,.091,r));
  float cloud=ns((p+vec2(pan*1.42,0))*vec2(.43,2.21));
  sky*=.72+.4*cloud;
  vec2 star=vec2(p.x+pan,p.y)*99.;
  if(h21(floor(star))>.988) sky+=night*(1.-smoothstep(.02,.18,length(fract(star)-.5)));
  for(int i=0;i<3;i++){
    float k=float(i),x=p.x+pan*(1.4+.85*k);
    float h=.534-.067*k+.068*sin(x*5.+k*2.)+.044*sin(10.*x+2.*k);
    h+=ns(vec2(x*.83,k*.33))*.066;
    float pine=x*53., leaf=h21(vec2(floor(pine),k));
    h+=(1.-2.*abs(fract(pine)-.5))*.049*leaf;
    sky=mix(sky,mix(vec3(.32,.105,.148),vec3(.024,.025,.071),k*.5)*(1.-.63*night),smoothstep(-.002,.002,h-p.y));
  }
  // Steel bents and paired cross braces below the track.
  float x=p.x+pan*3.2,y=p.y-.535;
  float bay=abs(mod(x,.32)-.16), strut=abs(mod(x,.08)-.04);
  vec3 iron=vec3(.012,.009,.027);
  if(abs(y)<.013||(y<0.&& (bay<.019-.111*y||abs(bay-abs(mod(y,.24)-.12))<.005||
     (y>-.066&&(abs(y+.061)<.005||abs(strut+.75*y-.045)<.004))))) sky=iron;
  // Locomotive, lit coaches and the last red lamp.
  float behind=t*.195-.29-x;
  if(behind>-.33&&behind<2.14&&y>0.&&y<.18){
    float car=mod(behind,.2675), edge=min(car,.2675-car);
    bool engine=behind<.2675;
    if(behind>0.&&((y<.032&&edge>.029&&edge<.082)||abs(y-.035)<.005)) sky=iron;
    if(behind>0.&&edge>.004&&y>.031&&y<.115&&(!engine||behind>.042||y<.071+behind)){
      sky=y<.047||y>.104?iron:vec3(.086,.021,.029);
      if(y>.056&&y<.063) sky=vec3(.87,.31,.057);
      if(y>.074&&y<.098&&(engine?behind>.037&&behind<.068:edge>.023&&fract(car*37.38)>.28))
        sky=mix(vec3(.32,.094,.02),vec3(2.3,.94,.23),step(.25,h21(vec2(floor(behind*37.38),0))));
    }
    float lamp=length(vec2(behind-.009,y-.071));
    sky+=vec3(5.,3.5,1.4)*exp(-79.*lamp);
    if(behind<0.&&y<.071&&y>.061+behind*.18) sky+=vec3(1.,.49,.14)*exp(13.*behind);
    sky+=vec3(3.,.025,0.)*exp(-112.*length(vec2(behind-2.136,y-.063)));
  }
  if(lake) sky=vec3(.016,.036,.088)+sky*max(.05,.43+ripple);
  return sky*smoothstep(0.,.87,min(t,24.-t));
}
// Broad patches on the ground of a pack: one sample, where ns() takes up to eight at a flat angle that nobody can tell from it. l: log2 of the pixel in texels, less one
#ifdef TOWN
float nw(vec2 p,float l){return textureLod(uNoise,p,max(l,0.)).r;}
#else
float nw(vec2 p,float l){return ns(p);}
#endif
#ifdef TOWN
// The city from the air, see World::farPicture. t: colour, a: how much of it is gardens with houses. white: how much of it lies white in snow. Both were settled for each point of the
// picture: told here, from a colour between two points, there would be a river between a lawn and a roof. uStrew: roofs, crowns, light and shade of them, and the crowns of a wood.
// The card finds the size of a pixel by itself, so only for whole triangles or where the edge of a branch has no weight
vec3 cityCol(vec2 p,vec4 t,float white){
  const mat2 T=mat2(.94,.34,-.34,.94)/1024.; vec4 s=texture(uStrew,T*p,1.3*smoothstep(1700.,5000.,length(p-uCam.xz))); vec3 a=t.rgb; float yard=t.a,bare=1.-smoothstep(122.,150.,uYear.x)*(1.-smoothstep(285.,312.,uYear.x)),wood=(1.-yard)*smoothstep(.055,.035,a.g)*smoothstep(.1,.3,1.-a.r/max(a.g,1e-3));
  a=mix(a,mix(mix(a*.75,vec3(.069,.062,.056),s.r),vec3(.022,.036,.011),s.g),yard); float green=1.-a.r/max(a.g,1e-3),lit=mix(1.,s.b*2.,yard)*mix(1.,.35+1.3*s.a,wood);
  a=mix(a,lum(a)*mix(vec3(1.28,1.,.66),vec3(1.02,1.,.98),uSeas.x),bare*smoothstep(.02,.25,green)*mix(.8,1.,uSeas.x))*lit; if(uSeas.x<=0.) return a;
  float lies=mix(white*mix(1.,.4+1.2*s.a,wood),mix(mix(.80,.88,s.r),0.,s.g),yard);
  a*=1.-.6*uSeas.x*(1.-smoothstep(0.,.10,lies)); return mix(a,vec3(.50,.52,.55)*mix(1.,.25+1.5*s.b,yard),uSeas.x*min(lies,.9)); }
#endif

float shadowTap(vec3 t,float c,mat2 R){
  const vec2 K[8]=vec2[8](vec2(-.32,-.94),vec2(.52,-.68),vec2(.96,-.1),vec2(.46,.52),vec2(-.15,.95),vec2(-.72,.45),vec2(-.85,-.32),vec2(.08,-.12));
  float r=0.; const float px=1./2048.; for(int i=0;i<8;i++) r+=texture(uShadow,vec4(t.xy+R*K[i]*px,c,t.z)); return r/8.;
}
float shadowAt(vec3 p,vec3 n){                     // four cascades, each fading into the next near its edge. Bias: 1 is 900 m, the last 4460; more than a few cm near by and a thing floats off its shadow
  float an=h21(gl_FragCoord.xy)*6.283,r=1.,k=1.; mat2 R=mat2(cos(an),sin(an),-sin(an),cos(an));
  for(int c=0;c<4;c++){
    vec3 q=p+n*(c==0?.025:c==1?.06:c==2?.20:.80),t=(uSh[c]*vec4(q,1.)).xyz*.5+.5; vec2 e=abs(t.xy-.5); float m=max(e.x,e.y); if(m>.49||t.z>=1.||(c==0&&t.z<.345)) continue;      // .345: 109 m from him towards the sun, see NEAR_SUN. What stands there lies in the first map as copied from the second
    float s=shadowTap(vec3(t.xy,t.z-(c==0?.000035:c==1?.0001:c==2?.00035:.0002)),float(c),R*(c==0?1.8:c==1?1.3:1.1)); r=k<1.?mix(s,r,k):s; if(k<1.||m<.44) return r; k=1.-smoothstep(.44,.49,m);
  }
  return r;
}
vec3 bump(vec3 n,float h,float k){                 // perturb a normal from a scalar height, using screen derivatives
  vec3 dx=dFdx(vE),dy=dFdy(vE); vec3 r1=cross(dy,n),r2=cross(n,dx); float det=dot(dx,r1);
  float a=dFdx(h),b=dFdy(h); if(!(abs(a)<3.)) a=0.; if(!(abs(b)<3.)) b=0.;      // called inside branches: where the pixel next door took another one its height is anything at all, on NVIDIA chips
  vec3 m=abs(det)*n-sign(det)*(a*r1+b*r2)*k; float l=dot(m,m); return l>1e-36&&l<1e36?m*inversesqrt(l):n;
}
// Repeating line of half width w (in periods) that fades to its average once a period is smaller than a pixel.
float pline(float x,float w,float f){ f=max(f,1e-4); float d=abs(fract(x-.5)-.5); return mix(clamp((min(d+f*.5,w)-max(d-f*.5,-w))/f,0.,1.),min(2.*w,1.),smoothstep(.35,1.1,f)); }
float above(float e,float x,float f){ return clamp((x-e)/max(f,1e-4)+.5,0.,1.); }     // step() softened over the pixel footprint f
float inside(vec2 q,vec2 lo,vec2 hi,vec2 f){ vec2 k=clamp((min(q+f*.5,hi)-max(q-f*.5,lo))/f,0.,1.); return k.x*k.y; }      // share of the pixel that a rectangle covers
float bar(float x,float c,float w,float f){ return clamp((min(x+f*.5,c+w)-max(x-f*.5,c-w))/f,0.,1.); }
vec3 desat(vec3 c,float s){ return mix(vec3(lum(c)),c,s); }
#ifdef TOWN
float skyOver(vec3 p){ if(uOpenK.z<=0.) return .8; vec2 u=(p.xz-uOpenK.xy)*vec2(uOpenK.z,-uOpenK.z)+.5; float e=max(abs(u.x-.5),abs(u.y-.5)); if(e>=.5) return .8; vec3 t=textureLod(uOpen,u,0.).rgb; return mix(mix(t.r,1.,smoothstep(.15,1.05,(p.y-t.b)/t.g)),.8,smoothstep(.40,.49,e)); }      // see FS_OPEN
#endif
#ifdef TOWN
#define OVER mix(.30,1.,skyOver(vP+N*1.1))      // under trees and between houses a car mirrors those, not the sky
#else
#define OVER 1.
#endif
vec3 ambient(vec3 n,float y){                      // sky above, glow from the sun side, light bounced off sunny walls. Down in a street less sky shows, and more of what arrives has been thrown from wall to wall, which makes it warmer
  vec3 sf=normalize(vec3(uSky.x,0.,uSky.z)+1e-5); vec3 a=mix(uPal[9].rgb,uPal[8].rgb,n.y*.5+.5)+uPal[10].rgb*max(dot(n,sf),0.)+uPal[11].rgb*max(-dot(n,sf),0.); float open_=smoothstep(-.5,24.,y+n.y*4.);
#ifdef TOWN
  return a*mix(vec3(1.),vec3(.92,.91,.89),uPal[16].w)*mix(mix(.50,.90,uNight),1.,skyOver(vP+n*1.1))*mix(.86,1.,open_);      // a clear noon gives open shade a fifth of the sun, a street under trees a seventh, a wood a fourteenth, and no colour of its own. At night the sky gives next to nothing and the lamps of the town all of it, from everywhere
#endif
  return a*mix(vec3(1.),vec3(1.42,1.33,1.20),uPal[16].w)*mix(mix(vec3(.80),vec3(1.08,.96,.82),uPal[16].w),vec3(1.),open_); }

// Fallen leaves on stone and in the gutter, October and November. k: how many lie here, 0 .. 1. Rust, gold and brown, each its own size and turn
#ifdef TOWN
vec3 leavesOn(vec3 a,vec2 p,float k,float fg){ k*=smoothstep(280.,303.,uYear.x)*(1.-smoothstep(330.,350.,uYear.x))*(1.-uSeas.x); if(k<=.01||fg>.25) return a;
  for(int i=0;i<2;i++){ vec2 q=p*(i==0?8.3:6.1)+float(i)*3.7,c=floor(q),o=h22(c+5.),v=fract(q)-.3-.4*o; float t=o.x*6.283; v=mat2(cos(t),-sin(t),sin(t),cos(t))*v; float h=h21(c+float(i)*9.); float l=step(h,k)*smoothstep(.30+fg*8.,.24,length(v*vec2(1.,1.7))+.05*sin(atan(v.y,v.x)*5.)); a=mix(a,mix(vec3(.145,.070,.026),h>k*.5?vec3(.180,.122,.036):vec3(.095,.060,.035),o.y)*(.7+.5*o.x),l*(1.-smoothstep(.06,.25,fg))+k*.30*smoothstep(.03,.2,fg)*(i==0?1.:0.)); }
  return a; }
#endif

#if defined(P_BASE)&&!defined(P_BODY)
// ---- the paint of a customized car, see custom.h ----
// Everything is laid out on the undamaged body, in metres: along it by x, from the middle of the hood outwards and over the shoulder down to the sill by one
// running number, so that a flame goes round the edge of a fender as tape does. Rows: KitArt::rows() in custom_parts.h.
flat in int vKit;
vec4 kit(int i){ return texelFetch(uLDat,ivec2(i%3,480+((vKit&255)-1)*5+i/3),0); }
vec3 art(vec4 r,vec2 q,float px){ return textureLod(uAtlas,vec3(fract(r.x)+(r.z-r.x)*q.x,mix(r.y,r.w,q.y),floor(r.x)),log2(max(px,1.))).rgb; }
float cover(float d,float f){ return clamp(d/max(f,1e-5)+.5,0.,1.); }      // d: metres inside the edge, f: size of a pixel
void coat(vec3 b,vec3 N,vec3 V,inout vec3 alb,inout float rough,inout float metal,inout float clear){
  int zone=(vKit>>8)&15; float shade=float((vKit>>16)&255)/255.; shade*=shade; float nv=clamp(dot(N,V),0.,1.);
  vec4 k0=kit(0),k1=kit(1); vec3 c=k0.rgb; int fin=int(k0.w+.5); float bare=0.,own=1.;
  if(zone>0){ vec4 q=kit(zone==1?10:11); c=q.rgb; fin=int(q.w+.5); }
  else {
    vec4 S=kit(2),X=kit(3),E=kit(4); vec3 dx=dFdx(b),dy=dFdy(b),nb=normalize(cross(dx,dy)+1e-12); vec3 f=max(abs(dx)+abs(dy),vec3(1e-5)); float px=length(f);
    // S: height of the shoulder at the nose, the foot of the windshield, the end of the glass, and of the sill. X: where those three are; half width. E: tail, end of roof, mirrors out from
    float belt=b.x>X.y?mix(S.y,S.x,(b.x-X.y)/(X.x-X.y)):mix(S.y,S.z,clamp((X.y-b.x)/(X.y-X.z),0.,1.)),az=abs(b.z),down=clamp((belt-.02-b.y)/(belt-S.w),0.,1.),v=.5*min(az/X.w,1.)+.5*down; bool side=abs(nb.z)>.45&&az>.5*X.w,top_=b.y>belt+.10&&b.x<X.y+.25&&b.x>E.x+.02;
    {
      int two=int(k1.w+.5); float m=0.;
      if(two==1) m=top_?1.:0.; else if(two==2) m=cover(mix(S.w,belt,.5)-b.y,f.y); else if(two==3) m=side||top_?0.:step(.3,nb.y)*step(X.y-.3,b.x); else if(two==4) m=top_||(!side&&nb.y>.3)?1.:0.;
      c=mix(c,k1.rgb,m);
      vec4 a=kit(7); int fl=int(a.w+.5);      // flames under stripes, as they are laid
      float behind=X.x-b.x;
      if(fl>0&&!top_&&(az<E.z||b.y<belt-.12)){
        vec4 e=kit(8),o=kit(9); float len=e.w,u=behind/len; vec2 q=vec2(u,v); float ghost=o.w; float t=clamp(u*1.55,0.,1.);
        if(fl<7){ vec4 r=kit(fl<4?12:13); int ch=(fl-1)%3; float tx=max(px/len*1024.,1.),d=(art(r,vec2(min(u,.998),clamp(v,.002,.998)),tx)[ch]-.5)*48./512.*1.7*mix(.8,1.,smoothstep(2.4,3.4,len)); if(u>.995) d=-.08; if(u<.004) d=.08;
          float ds=(art(r,vec2(min(u+.012,.998),clamp(v-.014,.002,.998)),tx*1.5)[ch]-.5)*.16; if(ghost<.5) c*=1.-.42*smoothstep(-.022,.012,ds)*step(u,.98);      // a soft shadow under it, as the airbrush puts it
          vec3 q1=mix(a.rgb,e.rgb,smoothstep(.12,.85,t)); q1=mix(q1,e.rgb*.92,smoothstep(.030,.002,d)*(.35+.45*t)); q1*=mix(.70,.80,smoothstep(.01,.05,d));
          float cv=cover(d,px); if(ghost>.5) c=mix(c,mix(c,a.rgb,.20+.30*pow(1.-nv,1.3)),cv*(.75+.25*smoothstep(.03,.0,d))); else { c=mix(c,q1,cv); own-=.75*cv; }
          if(o.r>-.5) c=mix(c,o.rgb,cover(.0024-abs(d),px)*smoothstep(.02,.008,px)); }
        else { float n1=ns(vec2(b.x*.20+.1,v*1.25+.2)),n2=ns(vec2(b.x*.62-n1*.55,v*4.1+n1*.8)),n3=ns(vec2(b.x*1.5+n2*.6,v*9.7-n2*.9)),w=u*1.75+(n1-.5)*.55+(1.-v)*.12;      // true fire: thin veils over each other, licks torn out of them
          float s=n2*.62+n3*.38,g1=smoothstep(.02,.24,s-w*.62+.10),l1=smoothstep(.10,0.,abs(n2-.5+(n3-.5)*.35))*smoothstep(1.25,.25,w),g2=smoothstep(.0,.20,s-w*.95+.05),l2=smoothstep(.055,0.,abs(n3-.48+(n1-.5)*.5))*smoothstep(1.,.15,w);
          c=mix(c,e.rgb*.55,max(g1*.85,l1*.55)); c=mix(c,mix(e.rgb,a.rgb,.45),max(g2*.80,l1*l1*.6)); c=mix(c,a.rgb*1.05,max(l2*.65,smoothstep(.10,.42,s-w*1.25)*.85)); own-=.6*max(g1,l1); }
      }
      vec4 r=kit(5),sc=kit(6); int st=int(mod(r.w+.5,16.));
      if(st>0){ float w=sc.w,z=b.z,d=-1.,l=-1.; bool ok=!side;      // stripes from nose to tail, over whatever is painted
        if(st==1) d=w*.5-abs(az-(.055+w*.5)),l=.006-abs(az-(.055+w+.022)); else if(st==2) d=w-az,l=.007-abs(az-(w+.028)); else if(st==3) d=w*.5-abs(z+X.w*.36),l=.012-abs(z+X.w*.36-w*.5-.045); else if(st==4){ d=w*.5-abs(az-(.055+w*.5)); ok=ok&&b.x>X.y-.35&&!top_; } else { d=max(w*.55-abs(az-X.w*.62),-1.); ok=ok&&!top_&&b.x>X.y-.1; }
        float cv=ok?max(cover(d,f.z),cover(l,f.z)*smoothstep(.03,.012,px)):0.; c=mix(c,r.rgb,cv); own-=cv*.75; if(r.w>15.5) bare=max(bare,cv); }
    }
    own=clamp(own,0.,1.);
  }
  alb=c*shade*(.90+.10*ns(vP.xz*.5)); clear=1.; metal=0.; rough=.42;
  if(bare>0.){ alb=mix(alb,vec3(.80,.81,.82)*c*1.1,bare); metal=bare; rough=mix(rough,.10,bare); clear=1.-bare; }
  if(shade<.4) return;
  if(fin==1||fin==3){ float s=smoothstep(.0045,.0014,length(fwidth(b))),h=s>0.?h21(floor(b.xy*640.)+floor(b.z*640.)*7.):0.; float w=own*(1.-bare);
    if(fin==1){ alb*=mix(1.,mix(.66,1.24,pow(nv,1.3)),w); metal=max(metal,.42*w); } else { alb=mix(alb,pow(max(alb,vec3(1e-4)),vec3(mix(1.,1.65,pow(1.-nv,.8))))*mix(1.45,.55,pow(1.-nv,.7)),w); metal=max(metal,.66*w); }
    alb*=1.+w*s*(1.2*step(.955,h)-.054); rough=mix(rough,.34,w); }
  else if(fin==2){ float e=pow(1.-nv,1.35),h=ns(b.xy*.35+b.z*.2); vec3 q=lum(alb)*vec3(.86,1.02,1.22)+mix(alb.gbr,alb.brg,smoothstep(.35,.65,h))*.35; alb=mix(alb*mix(.92,1.12,nv),q,own*(1.-bare)*.62*e); metal=max(metal,.24*own); rough=.36; }
  else if(fin==4){ clear*=.30; rough=.34; }
  else if(fin==5){ clear=0.; rough=mix(.64,rough,bare); }
  else if(fin==6){ alb=c*shade; metal=zone==1?.5:1.; rough=zone==1?.22:.09; clear=0.; }
}
#endif

// ---- standing water ----
#if defined(P_GROUND)||defined(P_RICH)
vec3 mirror(vec2 g){                               // half-resolution mirror image, four taps to smooth its edges
  vec2 u=gl_FragCoord.xy/uRes+g,e=1./vec2(textureSize(uRefl,0)); return .25*(texture(uRefl,u+e*vec2(.75,.3)).rgb+texture(uRefl,u+e*vec2(-.3,.75)).rgb+texture(uRefl,u-e*vec2(.75,.3)).rgb+texture(uRefl,u-e*vec2(-.3,.75)).rgb);
}
vec3 puddle(vec2 p){                               // the skate block's own puddles. x: damp ground, y: water cover, z: depth
  if(max(abs(p.x)-92.,abs(p.y-20.)-62.)>0.) return vec3(0.); float L=-9.; for(int i=0;i<uNPud;i++){ vec4 q=uPud[i]; if(q.z>.1) L=max(L,1.-length((p-q.xy)/vec2(1.,q.w))/q.z); }
  if(L<-.7) return vec3(0.);
  L+=(nsl(p*.13,3.)-.5)*.75+(nsl(p*.43+.3,2.)-.5)*.34-.08;
  return vec3(smoothstep(-.42,.02,L)*(.75+.5*nsl(p*.9,2.)),smoothstep(.0,.11,L),clamp(L*2.2,0.,1.));
}
vec2 waves(vec2 p,float k0){                       // slope of a few crossing wavelets
  vec2 g=vec2(0.); float ph=nsl(p*.21,3.)*9.; for(int i=0;i<5;i++){ float f=float(i),a=f*2.4+.7,k=k0*(1.+f*.62); vec2 d=vec2(cos(a),sin(a)); g+=d*cos(dot(p,d)*k+uTime*sqrt(9.8*k)*.55+ph)/(1.+f*.35); } return g;
}
vec2 wakeRings(vec2 p){ vec2 g=vec2(0.); for(int i=0;i<8;i++){ vec4 q=uRip[i]; if(q.w<=0.) continue; vec2 dv=p-q.xy; float r=length(dv),x=(r-q.z*.95)/(.07+q.z*.05); g+=dv/(r+.02)*sin(x*3.)*exp(-x*x*.35)*q.w*q.w; } return g; }
#endif

// ---- rooms behind glass ----
#if defined(P_WALL)||defined(P_RICH)
float sq2(float x){ return x*x; }
vec3 pack(float h){                                // printed packaging: a handful of ink colours rather than a rainbow
  const vec3 K[10]=vec3[10](vec3(.52,.07,.05),vec3(.62,.44,.09),vec3(.60,.57,.50),vec3(.07,.14,.36),vec3(.09,.27,.12),vec3(.58,.24,.06),vec3(.25,.15,.08),vec3(.55,.48,.36),vec3(.10,.30,.34),vec3(.44,.10,.16)); return desat(K[int(fract(h)*9.99)],.88);
}
// What a pane mirrors: the houses over the road, 19 m away, with their windows, shops and parked cars, the road, over them the sky. Made up, but it moves as the real ones would.
// Where the skyline is low nobody stands there. y0: height of the pavement
vec3 across(vec3 R,vec3 N,float y0,float fw,float dist,float rough){
  vec3 sky=ENV(R,rough);
#ifdef TOWN
  float rn=dot(R,N),k=smoothstep(.05,.22,rn); if(k<=0.) return sky; float az=atan(R.z,R.x)*(16./PI)+32.,hz=mix(horAt(int(floor(az))),horAt(int(floor(az))+1),fract(az));
  float t=19./rn; vec3 h=vP+R*t; float y=h.y-y0,x=dot(h.xz,normalize(vec2(N.z,-N.x))+1e-5),id=floor(x/7.3),a=h11(id*1.7+3.),H=min(6.8+6.5*a,1.6+hz*19.),f=fw*(1.+t/max(dist,1.)),near=1.-smoothstep(.25,1.1,f),nite=uNight;
  vec3 c; float b=smoothstep(.05,.14,hz)*k;
  if(y<0.){ float s=(y0-vP.y)/min(R.y,-1e-3)*rn; c=mix(vec3(.19,.185,.175),vec3(.085),smoothstep(3.8,4.2,s))*(ambient(vec3(0.,1.,0.),y0)+uSunCol*max(uSun.y,0.)*.6); return mix(sky,c,k); }
  vec3 L=ambient(-N,vP.y)+uSunCol*max(-dot(N,uSun),0.)*smoothstep(-2.,2.,y-9.*(1.-min(1.,uSun.y*2.2)));      // low sun reaches only the upper floors
  c=mix(vec3(.33,.27,.17),vec3(.22,.095,.065),step(.50,h11(id+3.))); c=mix(c,mix(vec3(.45,.43,.39),vec3(.12,.13,.14),step(.8,a)),step(.68,h11(id+9.)))*(.8+.3*h11(floor(y/3.4)+id));
  vec2 g=vec2(fract(x/2.43)-.5,fract((y-4.3)/3.3)-.5),e=vec2(floor(x/2.43),floor((y-4.3)/3.3)); float win=step(4.4,y)*mix(step(abs(g.x),.21)*step(abs(g.y),.29),.24,1.-near),shop=step(.45,y)*step(y,3.)*mix(step(abs(g.x),.44),.88,1.-near),sg=step(3.1,y)*step(y,3.9)*step(.27,hz); shop*=step(.27,hz);      // shops only where houses stand close
  c=mix(c,desat(pack(h11(id+5.)),.6)*.6,sg)*L; vec3 lamp=vec3(1.,.74,.44)*uGain; c=mix(c,vec3(.035,.042,.055)*uPal[16].w+lamp*.32*step(1.-uHomes,h21(e+id)),win); c=mix(c,vec3(.05,.052,.055)*uPal[16].w+lamp*mix(.10,.42,nite)*step(.55,h11(id+17.)),shop);
  float car=floor(x/5.7),u=fract(x/5.7)-.5,hc=h11(car+.7); if(hc>.35&&abs(u)<.40&&y<1.45-3.2*max(abs(u)-.18,0.)&&y>.18) c=mix(pack(fract(hc*7.)),vec3(.35),.6)*L*(y>.92?.25:1.);
  return mix(sky,c,b*(1.-smoothstep(H-.1-f*.5,H+.1+f*.5,y)));
#else
  return sky;
#endif
}
// Light of a lit room by its hash: mostly warm bulbs, some tubes, a few televisions.
vec3 bulb(float r,float office){ vec3 c=mix(mix(vec3(1.0,.62,.31),vec3(1.0,.80,.54),h11(r*31.)),vec3(.80,.94,.98),step(1.-.22-.45*office,h11(r*53.))); float tv=step(.955,h11(r*71.))*(1.-office); return mix(c,vec3(.34,.50,.95)*(.65+.35*h11(floor(uTime*3.+r*90.)+r)),tv); }
// A box room seen from its window at p (x, y across the opening, z into the building) along d. r: its hash, lit: 0 dark, 1 lights on.
vec3 roomAt(vec3 p,vec3 d,vec3 room,float r,float lit,float office){
  vec3 inv=1./(max(abs(d),vec3(1e-4))*(step(vec3(0.),d)*2.-1.)),t=max(-p*inv,(room-p)*inv); t.z=(room.z-p.z)*inv.z; float k=min(t.x,min(t.y,t.z)); vec3 h=p+d*k,c=mix(vec3(.52,.44,.34),vec3(.36,.42,.42),h11(r*91.)); c=mix(c,vec3(.58,.58,.55),office); float gl=0.;
  if(k==t.z){ c*=.85; vec2 f=abs(h.xy-vec2(room.x*(.3+.4*h11(r*7.)),1.7)); if(f.x<.42&&f.y<.30&&office<.5) c=mix(vec3(.30,.13,.09),vec3(.10,.17,.24),h11(r*13.)); c*=1.-.6*step(h.y,.82)*step(abs(h.x-room.x*.5),.9); if(office>.5) c*=1.-.45*step(h.y,1.35)*step(.3,fract(h.x*.62+r)); }
  else if(k==t.y){ if(h.y>1.6){ c=vec3(.66,.62,.54); if(office>.5){ vec2 g=abs(fract(vec2(h.x/1.6,h.z/1.9))-.5); gl=step(g.x,.36)*step(g.y,.07); } else gl=smoothstep(.20,.13,length(h.xz-room.xz*.5)); } else c=vec3(.20,.13,.08); }
  else c*=1.-.5*step(h.y,.75+.9*h11(r*3.))*step(abs(h.z-room.z*.55),.7);
  vec3 b=bulb(r,office); return c*(b*uGain*lit*(.30+.62*smoothstep(.3,3.2,h.y))*exp(-h.z*.10)+vec3(.10,.12,.16)*uPal[16].w*exp(-h.z*.22)*(1.-h.z*.12))+b*gl*lit*uGain*1.5;
}
#endif
#ifdef P_WALL
float glint(){ return (1.+1.5*uNight*smoothstep(150.,1100.,distance(vP,uCam)))*mix(1.,.20,uPal[16].w*uPal[16].w); }      // lit windows read brighter against the dark from afar, as they do to the eye; beside a sunny wall a lamp in a room is next to nothing
// The glass of one window: q runs over the opening from lo to up (metres), id its hash, V3 the view in wall space (z inwards). Rooms up close, a flat average far away.
vec3 windowCol(vec2 q,vec2 lo,vec2 up,float r,vec3 d,vec3 N,vec3 V,float sh,float fw,float lit,float office,float far){
  vec2 cq=clamp((q-lo)/(up-lo),0.,1.); float near=1.-smoothstep(.03,.09,fw); vec3 b=bulb(r,office)*glint(),in_=mix(vec3(.028,.032,.042)*uPal[16].w,b*uGain*.36,lit);
  if(near>0.&&hi) in_=mix(in_,roomAt(vec3(q.x+1.6,q.y,0.),d,vec3(3.2,3.35,office>.5?7.:4.),r,lit,office),near);
  float bl=h11(r*37.),ty=h11(r*61.),m; vec3 day=ambient(N,vP.y)*(PACK?.44:.62)+uSunCol*max(dot(N,uSun),0.)*sh*(PACK?.36:.58),bc; vec3 back=b*uGain*lit*(office>.5?.20:.30);
  if(office>.5){ m=above(1.-bl*bl*.95,cq.y,fw)*step(.25,ty); bc=vec3(.60,.60,.56)*mix(.55+.45*smoothstep(0.,.4,abs(fract(q.y/.055)-.5)*2.),.80,smoothstep(.012,.035,fw)); }      // venetian blinds, down by different amounts
  else if(ty>.62){ m=step(.12,bl)*above(.24+.05*bl,abs(cq.x-.5),fw); bc=mix(vec3(.60,.56,.47),mix(vec3(.42,.47,.48),vec3(.36,.20,.15),step(.7,h11(r*17.))),h11(r*5.))*(.72+.28*sin(q.x*70.+sin(q.y*2.)*.6)*(1.-smoothstep(.01,.04,fw))); }      // curtains
  else if(ty<.10){ m=.42; bc=vec3(.66,.65,.60)*(.85+.15*sin(q.x*46.)); }      // lace, one sees through it
  else { m=step(.16,bl)*above(.92-bl*.72,cq.y,fw); bc=mix(vec3(.62,.58,.48),vec3(.50,.52,.50),h11(r*5.)); }                                                                       // roller shades
  in_=mix(in_,bc*(day+back),m);
  if(near>0.&&office<.5){ float w=h11(r*97.);      // what stands on the sill: a plant, bottles and boxes
    if(w>.80){ vec2 e=(q-vec2(mix(lo.x,up.x,.2+.6*h11(r*83.)),lo.y+.17))/vec2(.17,.20); e+=(vec2(ns(q*1.3+r),ns(q*1.3+r+.4))-.5)*1.3; in_=mix(in_,mix(vec3(.05,.10,.03),vec3(.10,.17,.05),ns(q*3.1))*(day+back*.5)*1.4,near*(1.-smoothstep(.8,1.05,length(e)))); in_=mix(in_,vec3(.30,.13,.07)*(day+back*.5),near*step(abs(q.x-mix(lo.x,up.x,.2+.6*h11(r*83.))),.06)*step(q.y,lo.y+.10)); }
    else if(w<.20){ float g=floor(q.x/.11),t=h11(g+r*311.); in_=mix(in_,mix(vec3(.10,.16,.12),vec3(.42,.38,.31),h11(g*3.1+r))*(day+back*.5),near*step(.4,t)*step(q.y,lo.y+.06+.26*t)*step(abs(fract(q.x/.11)-.5),.36)); } }
  vec3 mean=mix(mix(vec3(.030,.034,.044)*uPal[16].w,b*uGain*.33,lit),vec3(.5,.48,.42)*(day+back),.33); return mix(in_,mean,far);
}
#endif
#ifdef P_RICH
// Two glass shelves of a counter with what is sold there: trays of one kind each, buns, rolls, bowls, slices.
vec3 food_(vec2 q,float seed,float f){
  float r=floor(q.y/.20),y=fract(q.y/.20)*.20,tr=floor(q.x/.46+r*.5),o=h11(tr*1.7+r*5.3+seed),w=mix(.055,.13,fract(o*7.3)),x=(fract(q.x/w)-.5)*w,near=1.-smoothstep(.02,.07,f),v=h21(vec2(floor(q.x/w),r)+seed),hi_=mix(.030,.085,fract(o*3.1))*(.85+.3*v);
  vec3 c=o<.42?mix(vec3(.46,.27,.12),vec3(.30,.15,.07),fract(o*11.)):o<.62?mix(vec3(.58,.52,.40),vec3(.50,.40,.24),fract(o*13.)):o<.78?mix(vec3(.20,.27,.10),vec3(.44,.12,.06),step(.5,v)):vec3(.55,.53,.49);
  float top=hi_*mix(1.,sqrt(max(0.,1.-sq2(x/w*2.1))),near*step(.25,fract(o*5.)));
  c*=(.72+.45*y/hi_)*(.85+.3*v); vec3 b=mix(vec3(.10,.095,.09),vec3(.42,.42,.40),step(.185,y)); return mix(b,c,(1.-above(top,y,f))*step(.10,h21(vec2(tr,r+3.)+seed))*step(.03,fract(q.x/.46+r*.5)));
}
// A shelf bay seen face on: groups of repeated products, shelf boards with a price strip, dark gaps.
vec3 shelves(vec2 q,float rh,float seed,float f,float gaudy){
  float row=floor(q.y/rh), y=fract(q.y/rh), fy=f/rh, gx=q.x/.42+row*.37; float gi=floor(gx); vec2 id=vec2(gi+seed*17.,row); float hh=h21(id),h2=h21(id+41.3),u=mix(.055,.14,h2),x=fract(q.x/u);
  vec3 c=mix(vec3(.46,.40,.31)*(.6+.6*h2),pack(mix(h11(floor(hh*3.)+seed*37.),hh,step(.72,h2))),step(h21(id+7.),.45+.5*gaudy));      // most goods in a shop share three colours of its own
  float near=1.-smoothstep(.03,.10,f), top=mix(.52,.86,h21(id+3.1));
  float item=(1.-above(top,y,fy))*mix(1.,.72+.28*smoothstep(.0,.18,min(x,1.-x)),near)*step(.06,h2); c*=1.-.35*near*above(.35*top,y,fy)*(1.-above(.62*top,y,fy))*step(.5,h21(id+19.));
  vec3 b=mix(vec3(.030,.026,.022),c*(.55+.45*y/top),item); return mix(b,mix(vec3(.62,.60,.54),vec3(.45,.10,.06),step(.8,h21(id+5.))),(1.-above(.075,y,fy))*.8*mix(.6,1.,near));
}
// A dressed shop behind its window; the trade follows from the position along the street. From room 56 on: those of a city pack, see Kit::windowRoom.
vec3 rail_(vec2 q,float seed,float f,vec3 wall){      // clothes on a rail, folded things on the board above
  float g=q.x/.085,id=floor(g),lo=.52+.34*h11(floor(id*.13)+seed); vec3 c=pack(h11(floor(id*.34)+seed*9.))*(.50+.60*mix(fract(g+.18*sin(q.y*7.+id)),.5,smoothstep(.02,.07,f)));
  c=mix(wall,c,step(lo,q.y)*step(q.y,1.52)*step(.10,h11(id+seed))); c=mix(c,vec3(.55),(1.-smoothstep(.0,.012+f,abs(q.y-1.60)))); return q.y>1.78&&q.y<2.3?shelves(q-vec2(0.,1.78),.26,seed+5.,f,.5):c;
}
// Tins and boxes with a label, for grocers, chemists and hardware; pale: more white ones.
vec3 stock(vec2 q,float rh,float seed,float f,float pale){
  float row=floor(q.y/rh),y=fract(q.y/rh),near=1.-smoothstep(.03,.10,f); vec2 id=vec2(floor(q.x/.55+row*.41)+seed*17.,row); float u=mix(.08,.22,h21(id+11.)),x=abs(fract(q.x/u)-.5)*2.,top=mix(.45,.80,h21(id+3.1)),tin=step(.5,h21(id+23.));
  vec3 c=mix(pack(h21(id)),vec3(.76,.74,.69),pale*step(.35,h21(id+31.))); c=mix(c,mix(vec3(.84,.81,.73),pack(h21(id+8.)),.35),.85*near*step(.28*top,y)*step(y,.66*top)); c*=mix(.85,mix(.92,.50+.55*sqrt(max(0.,1.-x*x)),tin),near);
  float item=(1.-above(top,y,f/rh))*mix(.9,step(x,mix(.96,.86,tin)),near); c=mix(vec3(.15,.135,.12),c,item); return mix(c,vec3(.60,.58,.53),(1.-above(.07,y,f/rh))*.85);
}
// Open boards with bowls, vases and pots, each by itself; bloom: flowers in the vases.
vec3 homeware(vec2 q,float seed,float f,float bloom){
  float row=floor(q.y/.48),y=fract(q.y/.48)*.48,x=(fract(q.x/.34)-.5)*.34; vec2 id=vec2(floor(q.x/.34)+seed*13.,row); float a=h21(id),k=bloom>.5?.5:h21(id+5.);
  float bowl=max(length(vec2(x,y-.16)/vec2(.115,.115))-1.,(y-.16)*12.),vase=min(length(vec2(x,y-.14)/vec2(.062,.10))-1.,max(abs(x)/.026-1.,abs(y-.24)/.05-1.)),pot=max(abs(x)/.095-1.,abs(y-.115)/.075-1.),d=k<.36?bowl:k<.68?vase:pot;
  vec3 c=vec3(.30,.27,.23)*(.70+.35*y/.48),t=1.25*mix(vec3(.80,.77,.71),pack(h21(id+9.)),.55)*(.55+.50*sqrt(max(0.,1.-x*x/.0145))); if(bloom>.5){ vec2 g=q/.045,o=vec2(x,y-.355); c=mix(c,vec3(.12,.24,.08),step(abs(x),.05)*step(.26,y)*step(y,.36)); c=mix(c,mix(vec3(.13,.27,.09),pack(h21(id+2.)),step(.35,h21(floor(g)+id))),smoothstep(.105+f,.105-f,length(o))); }
  c=mix(c,t,(1.-smoothstep(-f*8.,f*8.,d))*(bloom>.5?1.:step(.16,a))); return mix(c,vec3(.42,.29,.18),1.-above(.035,y,f));
}
vec3 shoeWall(vec2 q,float seed,float f){      // side on, one of each
  float row=floor(q.y/.30),y=fract(q.y/.30)*.30,x=(fract(q.x/.31)-.5)*.31; vec2 id=vec2(floor(q.x/.31)+seed*13.,row); float a=h21(id),hi_=.085+.075*smoothstep(-.03,.09,x)*(.6+.8*h21(id+4.));
  vec3 c=vec3(.56,.54,.50)*(.70+1.0*y),t=mix(vec3(.10,.08,.07),pack(h21(id+9.)),step(.45,a)*.8); t=mix(t,vec3(.80,.78,.74),step(y,.052)); c=mix(c,t,step(abs(x),.12)*step(.035,y)*(1.-above(hi_,y,f))*step(.10,h21(id+1.))); return mix(c,vec3(.72,.70,.66),1.-above(.028,y,f));
}
// One florist's bench. q is measured from the shelf, in metres. Space between
// the stems gives a view of the benches and shelves farther into the room.
vec4 bouquet(vec2 q,float seed,float fw){
  float cell=floor(q.x/.68),x=mod(q.x,.68)-.34,y=q.y;
  vec2 id=vec2(cell,seed);
  float r=h21(id),height=.24+.12*r,f=max(.002,min(.034,fw));
  bool plant=mod(cell+floor(seed),4.)==0.;
  if(y<0.||y>1.05) return vec4(0.);
  if(y<height){
    float w=.102+.035*y/height+.01*step(height-.028,y);
    vec3 paint=plant?vec3(.77,.30,.12):r<.4?vec3(.98,.93,.81):vec3(.48,.56,.56);
    paint*=.56+.58*sqrt(max(0.,1.-x*x/(w*w)))+.22*step(height-.028,y);
    return vec4(paint,1.-smoothstep(w-f,w+f,abs(x)));
  }
  float t=y-height,s=.34+r*.24;
  vec4 a=vec4(0.);
  for(int j=-2;j<=2;j++){
    float k=float(j),b=h21(id+k+5.),tip=s*(1.-.112*abs(k))+.07*(b-.5);
    float u=t/tip,dx=x-k*(.027+.076*u);
    if(u>1.) continue;
    float leaf=sin(3.14159*u),w=plant?.062*leaf:.006+.041*leaf*(1.-smoothstep(.56,.92,u));
    float m=1.-smoothstep(w-f,w+f,abs(dx+.017*leaf*sin(7.*u+k)));
    vec3 green=mix(vec3(.045,.18,.046),vec3(.21,.43,.085),b)*(.68+.52*u+.19*step(0.,dx));
    a=mix(a,vec4(green,1.),m);
  }
  if(!plant){
    vec3 petals=r<.32?vec3(1.,.96,.84):r<.57?vec3(1.,.63,.08):r<.82?vec3(.97,.11,.19):vec3(1.,.46,.57);
    for(int j=0;j<9;j++){
      float k=float(j),row=step(4.5,k),b=h21(id+k+3.);
      float z=k-2.-4.5*row;
      vec2 o=vec2(x-z*.107,t-s+.055*abs(z)+.118*row-.062*(b-.5));
      float radius=.067+.024*b;
      if(abs(o.x)>radius+f||abs(o.y)>radius+f) continue;
      float d=length(o),v=cos(6.*atan(o.y,o.x+.00001)+k);
      float edge=radius*(.88+.12*v);
      vec3 col=mix(petals,vec3(1.,.98,.88),step(.78,b))*(1.1+.18*v-.28*d/radius);
      col=mix(vec3(.97,.55,.065),col,smoothstep(.021-f,.021+f,d));
      a=mix(a,vec4(col,1.),1.-smoothstep(edge-f,edge+f,d));
    }
  }
  return a;
}
// Army surplus. Webbing on canvas rucksacks, bedrolls and field cases.
// The same goods deeper in the shop sit on a second tier of shelves.
vec4 campGear(vec2 p,float f){
  float bay=floor(p.x/.79),x=mod(p.x,.79)-.395,a=abs(x),y=p.y;
  float id=h11(bay+17.);
  vec3 trim=vec3(.085,.082,.055),brass=vec3(.77,.63,.34);
  vec3 cloth=mix(vec3(.20,.27,.13),vec3(.52,.41,.23),id),c=cloth;
  float edge;
  if(mod(bay,3.)<1.){
    // Rucksack, top flap, pouch and two buckles.
    edge=length(max(vec2(a-.17,abs(y-.35)-.23),0.))-.12;
    if(y>.52) c*=1.3;
    if(y<.5&&abs(a-.218)<.024) c=trim;
    if(a<.157&&abs(y-.238)<.14) c*=y>.31?1.3:.72;
    if(abs(a-.123)<.025&&y>.39) c=abs(y-.442)<.027?brass:trim;
    if(abs(y-.518)<.012||y<.068) c=trim;
  }else if(mod(bay,3.)<2.){
    // Two rolled sleeping bags with compression straps.
    float row=step(.29,y),v=y-.29*row;
    edge=length(max(vec2(a-.267,abs(v-.145)-.048),0.))-.094;
    if(row>.5) c=mix(vec3(.81,.26,.07),vec3(.13,.32,.42),step(.48,id));
    c*=.55+.54*sin(v*10.);
    if(abs(a-.216)<.023) c=trim;
  }else{
    edge=max(a-.331,abs(y-.213)-.208);
    c*=.74+.26*step(.3,fract(x*9.));
    if(y>.32) c=cloth*1.2;
    if(abs(y-.32)<.014||abs(y-.055)<.016||a>.308) c=trim;
    if(abs(a-.228)<.032&&abs(y-.318)<.069) c=brass;
    if(a<.104&&abs(y-.204)<.036) c=trim;
  }
  return vec4(c*(.97-.56*x),1.-smoothstep(-f,f,edge));
}
// Framed landscapes, with a different sky and hills on each canvas.
vec3 studioWall(vec2 p,float f){
  float id=floor(p.x/1.68),s=h11(id+3.7);
  vec2 a=vec2(mod(p.x,1.68)-.84,p.y-1.69);
  float edge=max(abs(a.x)-.59+s*.13,abs(a.y)-.48-s*.16);
  vec3 wall=vec3(.78,.76,.72)*(p.y<.09?.32:1.);
  if(edge>f) return wall;
  vec3 sky=mix(vec3(.09,.30,.46),vec3(.81,.30,.12),s);
  vec3 paint=mix(sky,vec3(.97,.76,.42),.62-a.y);
  if(length(a-vec2(s*.56-.28,.18))<.108) paint=vec3(1.,.93,.61);
  float hill=.12*sin(a.x*6.+id)+.035*sin(a.x*11.-id);
  if(a.y<hill) paint=mix(vec3(.07,.17,.24),vec3(.36,.17,.07),s);
  if(a.y<-.16-hill*.7) paint=vec3(.03,.08,.09);
  if(a.y<-.26) paint=sky*(.61+.22*sin(a.y*68.+a.x*3.));
  paint=mix(paint,vec3(.045),smoothstep(-.047-f,-.047+f,edge));
  return mix(paint,wall,smoothstep(-f,f,edge));
}
// hrs: when it opens and closes, and a number of its own, see Kit::shopGlass(); opening at 0: always lit
vec3 interior(vec3 N,vec3 V,vec2 uv,float dist,float fw,float sh,vec3 hrs){
  float on_=1.,o=hrs.x*24.,e=hrs.y*32.,t=uPal[17].w;
  int day=int(uPal[15].w);
  if(hrs.x>0.){
    if(t<e-24.){ t+=24.; day=(day+6)%7; }
    on_=smoothstep(o-.4,o-.2,t)*(1.-smoothstep(e+.1,e+.3,t));
    on_=max(on_,hrs.z<.45?.015:hrs.z<.8?.09:.30);
  }
  if((int(vC.r*255.+.5)&(1<<day))==0) on_=.015;
  vec3 R=normalize(cross(vec3(0,1,0),N)+vec3(1e-5,0.,0.)),d=vec3(dot(-V,R),-V.y,max(dot(V,N),.03)); vec3 sl=vec3(dot(uSun,R),uSun.y,-dot(uSun,N));
  float si=floor(uv.x/25.2),i=mod(si,14.); if(si>55.5) i+=20.; vec3 p=vec3(uv.x-si*25.2,uv.y,0.);
  bool displayFlowers=i==23., lobby=i==32.;
  bool displayStock=i==33., studio=si==112.;
  bool camping=si==113.||si==114., campWindow=si==113.;
  if(camping){ i=29.; si=113.; }
  if(displayStock){ i=29.; si-=4.; }
  if(i==31.){ i=23.; si-=8.; } // florist's door
  float sd=h11(si+4.7),D=5.4+1.8*sd;
  vec3 tone=mix(vec3(1.0,.90,.74),vec3(.84,.96,1.0),step(.45,h11(si*3.+.2))); bool cool=i==3.||i==7.; float vr=i==4.||i==10.||i==11.||i==2.||i==8.?mod(floor(si/14.),4.):i==26.||i==30.?1.:0.; if(cool) tone=vec3(.74,.90,1.05);
  bool records=i==1.,food=i==2.||i==8.||i==25.||i==26.,net=i==3.,skate=i==5.,wash=i==7.,cuts=i==12.,desk=i==6.||i==9.||i==13.||i==20.,wares=i>26.5&&i<29.5,open_=i>20.5&&i<23.5; float gaudy=i==11.?1.:i==10.?.25:.6;
  if(hrs.x>0.){ si+=floor(hrs.z*61.)*.413; sd=h11(si+4.7); }      // the same trade, another shop: its own colours and goods
  vec3 wall=mix(vec3(.46,.42,.35),.30+.22*cos(6.28*(h11(si*7.7)*.35+vec3(0.,.12,.25))),.55); if(net) wall=vec3(.07,.08,.15); if(cuts) wall=vec3(.50,.52,.52);
  float tb=D/d.z,ty=d.y>0.?(3.0-p.y)/d.y:-p.y/min(d.y,-1e-4),tx=d.x<0.&&p.x>2.6?(2.6-p.x)/min(d.x,-1e-4):1e4; float k=min(tb,min(ty,tx)); vec3 h=p+d*k,c; float glow=0.;
  float f=fw*(dist+k)/dist;
  if(k==tb){ vec2 q=h.xy; c=wall;                  // back wall, dressed for the trade
    if(studio) c=studioWall(q,f);
    else if(camping&&q.y<2.4){
      vec2 shelf=vec2(q.x+floor(q.y/.8)*1.58,mod(q.y,.8));
      vec4 gear=campGear(shelf,f);
      c=shelf.y>.738?vec3(.48,.45,.39):mix(vec3(.08,.075,.064),gear.rgb,gear.a);
    }
    else if(lobby){
      // Brushed steel elevator doors, a lit floor indicator and a call button.
      float x=mod(q.x,6.6)-3.3,a=abs(x);
      c=mix(wall,vec3(.64,.61,.54),.62)*(q.y<.13?.35:1.);
      if(a<.94&&q.y<2.38) c=vec3(.18,.17,.16);
      if(a<.815&&q.y<2.26) c=vec3(.50,.53,.56)*(.82+.22*cos(5.*a+q.y*.3))*(a<.012?.18:1.);
      if(a<.19&&abs(q.y-2.55)<.086){ c=vec3(.05); if(a<.036&&abs(q.y-2.55)<.05){ c=vec3(1.,.57,.15); glow=1.; } }
      if(abs(x-1.14)<.074&&abs(q.y-1.13)<.16) c=vec3(.24)+.56*step(length(vec2(x-1.14,q.y-1.18)),.036);
      if(abs(x+2.25)<.54&&abs(q.y-1.63)<.5) c=vec3(.12,.20,.22)+.38*step(.84,fract(q.y*8.))*step(abs(x+2.25),.4);
    }
    else if(i==20.){ float dx=abs(fract(q.x/4.6+sd)-.5)*4.6; c=wall*(q.y<1.02?.70:1.)*(1.-.4*step(abs(q.y-1.02),.025)); if(dx<.52&&q.y<2.12) c=dx<.45&&q.y<2.05?vec3(.17,.145,.12):vec3(.50,.47,.42); }      // nobody knows what they sell
    else if(i==22.) c=q.y<2.1?shoeWall(q,sd,f):wall; else if(open_) c=q.y<2.4?homeware(q,sd,f,i-22.):wall;
    else if(wares) c=q.y<2.3?stock(q,i==29.?.46:.38,sd,f,i==28.?.9:i==29.?.25:.12):wall;
    else if(records){ vec2 g=q/.36; vec2 id=floor(g); vec2 e=abs(fract(g)-.5); vec3 s=pack(h21(id+si))*mix(.35,1.2,h21(id+9.)); s=mix(s,pack(h21(id+27.)),step(length(fract(g)-.5),.2)); c=mix(wall,s,(1.-above(.43,max(e.x,e.y),f/.36))*step(1.0,q.y)*(1.-above(2.52,q.y,f))); if(q.y<1.) c=shelves(q,.33,sd,f,.9); }
    else if(skate){ float g=q.x/.27; vec2 e=vec2(abs(fract(g)-.5)*.27,abs(q.y-1.75)); float dk=length(max(vec2(e.x,e.y-.30),0.))-.095; vec3 s=pack(h11(floor(g)*1.7+si)); s=mix(s,pack(h11(floor(g)*3.1+4.)),step(abs(q.y-1.75),.14)); c=mix(wall,s,smoothstep(f,0.,dk)); if(q.y<1.05) c=shelves(q,.35,sd,f,.4); }
    else if(food&&vr==1.){ vec2 g=vec2(q.x/1.15,q.y); vec2 id=vec2(floor(g.x),3.),e=abs(vec2((fract(g.x)-.5)*1.15,q.y-1.72)); float fr=max(e.x-.20-.12*h21(id+si),e.y-.27); c=mix(pack(h11(si*8.7)),vec3(.48,.34,.22),.55)*.85; c=mix(c,mix(pack(h21(id+sd))*(.4+.7*fract(q.x*1.3+q.y)),vec3(.52,.40,.20),step(-.045,fr)),step(fr,0.));      // a dining room: panelling and pictures
      if(q.y<1.) c=vec3(.19,.105,.055)*(1.-.4*step(.93,fract(q.x/.45))*(1.-smoothstep(.02,.05,f)))*(q.y>.93?1.7:1.); }
    else if(food&&vr==3.){ float x=q.x/.115,b=floor(x),r=floor(q.y/.40),y=fract(q.y/.40),a=h21(vec2(b+si*3.,r)),bw=y<.42+.12*a?.34:.12; c=vec3(.17,.09,.05); if(q.y>1.2&&q.y<2.4){ c=vec3(.95,.52,.20)*(.45+.55*y); glow=.55; float s=step(y,.62+.18*a)*step(.12,a)*mix(step(abs(fract(x)-.5),bw),.55,smoothstep(.03,.08,f)); c=mix(c,mix(vec3(.05,.10,.04),vec3(.22,.07,.02),h21(vec2(b,r+9.)))*(.6+a),s); glow*=1.-s; if(y<.07){ c=vec3(.10,.055,.03); glow=0.; } } }      // a bar: bottles in front of a lit wall
    else if(food){ if(q.y>1.75&&q.y<2.5){ vec2 g=vec2(fract(q.x/1.3),(q.y-1.75)/.75); glow=step(.03,g.x)*step(g.x,.97); c=mix(mix(vec3(.75,.70,.58),vec3(.12,.11,.10),step(.5,h11(si*2.3))),pack(h11(si*5.1)),step(.8,g.y)); float tx1=step(.45,h21(vec2(floor(q.x/.05),floor(g.y*9.))))*step(.3,fract(g.y*9.))*step(g.y,.78); c=mix(c,vec3(.90,.86,.74)-c*.98,.75*mix(tx1,.35,smoothstep(.02,.06,f))); } else if(q.y<1.75){ vec3 tile=sd<.3?vec3(.42,.42,.40):mix(pack(h11(si*8.7)),vec3(.50,.47,.40),.35); c=mix(tile*(1.-.3*max(step(.92,fract(q.x/.2)),step(.92,fract(q.y/.2)))*(1.-smoothstep(.01,.03,f))),vec3(.10,.10,.10),step(abs(fract(q.x/1.7)-.5),.32)*step(.7,q.y)*step(q.y,1.5)); if(abs(fract(q.x/1.7)-.5)<.25&&q.y>.95&&q.y<1.1&&h11(si*1.9)>.6) { c=vec3(1.0,.42,.10); glow=.8; } } }
    else if(net){ c=wall*(.7+.6*q.y/3.); vec2 g=vec2(fract(q.x/2.4)-.5,q.y-2.); glow=step(length(g*vec2(2.4,1.)),.34)*step(.27,length(g*vec2(2.4,1.))); c=mix(c,vec3(.15,.75,.85),glow); }
    else if(wash){ vec2 g=vec2(fract(q.x/.74)-.5,q.y-(q.y>1.05?1.55:.52)); vec2 e=abs(g)*vec2(.74,1.); float r=length(g*vec2(.74,1.)); c=q.y<2.1?mix(vec3(.55,.57,.58),vec3(.60),step(r,.24)):wall; c=mix(c,vec3(.035,.05,.06),step(r,.19)); c*=1.-.6*step(.345,e.x); }
    else if(cuts){ vec2 e=abs(vec2(fract(q.x/1.8)-.5,(q.y-1.65)/1.8))*1.8; c=mix(wall,vec3(.20,.24,.27)+.12*step(.3,fract((q.x+q.y)*.9)),step(e.x,.55)*step(e.y,.55)); if(q.y<.95&&q.y>.8) c=vec3(.10,.08,.07); }
    else if(i==0.){ if(q.y<2.15){ float g=fract(q.x/.78); c=shelves(q,.36,sd,f,1.)*vec3(1.1,1.25,1.4); glow=.45; c=mix(c,vec3(.10,.10,.11),step(abs(g-.5),.5)*step(.455,abs(g-.5))); } else if(q.y<2.45){ c=vec3(.55,.05,.05); glow=.5; } }
    else if(desk&&i!=9.){ vec2 g=q/vec2(.24,.30); vec2 id=floor(g),e=abs(fract(g)-.5); c=mix(wall*.8,pack(h21(id+si)),step(max(e.x*1.2,e.y),.34)*step(1.,q.y)*step(q.y,2.4)*step(.2,h21(id+2.))); }
    else if(vr==1.) c=rail_(q,sd,f,wall);
    else if(vr==2.){ vec2 g=q/vec2(.72,.62)+vec2(0.,.12); vec2 id=floor(g),e=abs(fract(g)-.5)*vec2(.72,.62); float fr=max(e.x-.16-.12*h21(id+si),e.y-.20); c=mix(wall,mix(pack(h21(id+sd))*(.5+.7*fract(q.x*1.3+q.y)),vec3(.62,.56,.42),step(-.035,fr)),step(fr,0.)*step(1.,q.y)*step(q.y,2.6)); if(q.y<.95) c=shelves(q,.31,sd,f,gaudy); }
    else c=q.y<2.3?shelves(q,.36,sd,f,gaudy):wall;
    c*=mix(1.,.45,smoothstep(1.6,3.,abs(fract(q.x/6.3+sd)-.5)*6.3)*.6); }
  else if(k==ty){ if(d.y>0.){ bool spots=vr==1.||vr==3.||open_||i==22.||hrs.z>.6; c=spots?vec3(.20,.19,.175)*(.8+.4*sd):vec3(.34,.33,.30); vec2 g=spots?vec2(fract(h.x/1.25)-.5,fract(h.z/1.5)-.5)*vec2(1.25,1.5):vec2(fract(h.x/1.9)-.5,fract(h.z/1.7)-.5); float s=spots?1.-smoothstep(.05,.055+f,length(g)):smoothstep(.42+f,.40,abs(g.x))*(1.-smoothstep(.045,.05+f,abs(g.y))); if(spots) s=mix(s,.007,smoothstep(.10,.35,f)); glow=s*(spots?3.6:2.1); c=mix(c,vec3(1.),s); }
    else { vec2 g=floor(h.xz/.4); c=mix(vec3(.24,.21,.17),vec3(.33,.30,.26),mod(g.x+g.y,2.)*step(f,.2)*step(.35,sd)); } }
  else if(studio) c=studioWall(h.zy,f)*.84;
  else if(i>19.5&&i!=24.&&i!=30.) c=h.y>2.2||i==20.||lobby||food?wall*.8:i==22.?shoeWall(h.zy,sd+3.,f):open_?homeware(h.zy,sd+3.,f,i-22.):stock(h.zy,.38,sd+3.,f,i==28.?.9:.15);
  else c=h.y<2.2&&!net&&!cuts&&!food?(vr==1.?rail_(h.zy,sd+3.,f,wall*.8):shelves(h.zy,.36,sd+3.,f,gaudy)):wall*.8;
  // an island or counter part way in gives the parallax that sells the depth
  float zc=desk||food?2.1:2.5,hc=food||desk?1.08:net?1.2:records?.98:wash?.55:cuts?1.15:1.38, tc=zc/d.z; vec3 q=p+d*tc; float px=net?1.15:cuts?1.8:desk||food?30.:3.1, gx=fract(q.x/px), gw=net||cuts?.62:desk||food?1.:.72; bool dine=food&&vr==1.,bar_=food&&vr==3.; if(dine){ px=1.75; gx=fract(q.x/px); }
  if(lobby&&tc<k&&q.y<1.85){
    // Leave the route down the middle clear. Reception on one side,
    // three upholstered seats and a planter on the other.
    float x=mod(q.x,6.6)-3.3,y=q.y,a=abs(x+1.96);
    bool hit=false;
    vec3 paint=vec3(.06,.07,.08);
    if(a<1.12&&y<1.06){
      hit=true;
      paint=y>.99?vec3(.74,.71,.64):y<.10?vec3(.09):vec3(.38,.19,.10)*(.81+.19*step(.025,fract(x*3.)));
    }else if((a<.27&&abs(y-1.36)<.17)||(a<.04&&y<1.3)) hit=true;
    if(x>.85&&x<2.77){
      float e=abs(mod(x-.85,.64)-.32);
      if((e<.28&&y>.38&&y<.94-.08*e)||(abs(e-.23)<.023&&y<.46)){
        hit=true;
        if(y>.38) paint=mix(vec3(.06,.20,.23),vec3(.28,.13,.09),sd)*(y<.50?1.35:1.);
      }
    }
    float b=x-3.;
    if(abs(b)<.15+.08*y&&y<.53){ hit=true; paint=vec3(.65,.59,.45)*(.9-b*1.6); }
    if(y>=.50&&y<1.7&&abs(b)<.45){
      for(int j=-2;j<=2;j++){
        float t=(y-.5)/(1.16-.17*abs(float(j)));
        if(t<1.&&abs(b-.19*float(j)*t)<.012+.070*sin(3.14*t)){
          hit=true; paint=vec3(.08,.30,.085)*(.8+.28*t+.14*float(j));
        }
      }
    }
    if(hit){ c=paint; h=q; k=tc; glow=0.; }
  }
  if(studio&&tc<k&&q.y<1.25){
    // Worktables with wood tops, paint tins and jars of brushes.
    float x=mod(q.x,3.8)-1.9,y=q.y;
    bool leg=abs(abs(x)-1.23)<.053&&y<.83,top=abs(x)<1.42&&y>.81&&y<.91;
    bool tin=abs(x-.77)<.103&&y>.90&&y<1.10,jar=abs(x+.92)<.081&&y>.90&&y<1.04;
    bool brushes=abs(x+.92)<.014+(y-1.)*.33&&y>1.02&&fract((x+.92)*34.)<.51;
    if(leg||top||tin||jar||brushes){
      c=top?vec3(.65,.38,.18):leg?vec3(.14,.11,.09):tin?vec3(.87,.32,.09):jar?vec3(.11,.25,.29):vec3(.19,.11,.05);
      h=q; k=tc; glow=0.;
    }
  }
  if(!lobby&&!studio&&tc<k&&q.y<hc&&gx<gw){ float ff=fw*(dist+tc)/dist,gl=0.; vec2 u=vec2(gx*px,q.y); vec3 ci=vec3(.03); bool on=true;
    if(net){ vec2 e=abs(vec2(u.x-.36,q.y-.98)); if(q.y>.74){ on=max(e.x-.21,e.y-.18)<0.; ci=vec3(.42,.40,.35); if(e.x<.165&&e.y<.13){ ci=mix(vec3(.10,.30,.75),vec3(.35,.70,.90),h21(vec2(floor(q.x/px),floor(uTime*.4)))); gl=1.4; } } else if(q.y>.70) ci=vec3(.34,.24,.15); }
    else if(cuts){
      // Hydraulic salon chair with a foot plate, arms and a padded back.
      float x=abs(u.x-.5),y=q.y;
      bool pedestal=y<.47&&x<(y<.055?.305:y<.24?.071:.046);
      bool arm=y>.48&&y<.75&&abs(x-.29)<(y<.69?.016:.045);
      bool seat=y>.43&&y<.56&&x<.285;
      bool pad=length(max(vec2(x-.17,abs(y-.825)-.166),0.))<.075;
      on=pad||seat||arm||pedestal;
      ci=vec3(.20+.42*step(.45,fract(x*32.)))*(y<.02?.4:1.);
      if(pad||seat||(arm&&y>.69)) ci=vec3(.075,.054,.046)*(.6+.55*y+.52*step(.214,x));
      if(pad&&abs(y-.69)<.01) ci*=.44;
    }
    else if(records) ci=q.y>.70?mix(pack(h11(floor(q.x/.05)+si)),vec3(.32,.24,.17),smoothstep(.02,.06,ff)):vec3(.20,.13,.075)*(q.y<.12?.3:1.);
    else if(dine){ float tx_=abs(u.x-.54),cx=abs(u.x-1.40); bool tb_=tx_<.52&&q.y<.78&&(q.y>.50||tx_<.05); on=tb_||(cx<.19&&q.y<.95&&(q.y>.42||cx>.155)); ci=!tb_?vec3(.17,.09,.05)*(.75+.5*step(.12,fract(u.y/.11))):q.y>.50?mix(vec3(.60,.56,.48),pack(h11(si*3.9)),.55*step(.5,fract(q.x/.13))*step(ff,.08))*(q.y>.74?1.15:.8):vec3(.05); }
    else if(bar_) ci=q.y>1.02?vec3(.42,.24,.12):vec3(.20,.11,.06)*(1.-.45*step(.94,fract(q.x/.6)))*(q.y<.12?.4:1.);
    else if(food||desk){ ci=q.y>1.02?vec3(.50,.48,.44):mix(pack(h11(si*3.9)),vec3(.42,.40,.36),desk?.8:step(.6,sd)); if(q.y>.55&&q.y<1.&&food){ ci=mix(vec3(.10,.09,.08),food_(q.xy-vec2(0.,.56),si,ff),step(.56,q.y)); gl=.18; } ci*=q.y<.1?.3:1.; }
    else if(wash) ci=vec3(.52,.24,.05)*(q.y>.42?1.:.12);
    else if(open_){ float e=abs(u.x-1.1); on=q.y<.80&&(q.y>.74||abs(e-1.02)<.05); ci=vec3(.36,.24,.14)*(q.y>.74?1.3:.8); }
    else if(i==27.){ vec2 g=q.xy/.105,o=fract(g)-.5; on=q.y<.98; ci=q.y<.60?vec3(.30,.20,.11)*(.8+.3*step(.12,fract(q.y/.15))):mix(vec3(.10,.08,.05),mix(vec3(.62,.16,.08),mix(vec3(.75,.48,.10),vec3(.22,.42,.10),step(.66,h11(floor(q.x/.62)+si))),step(.33,h11(floor(q.x/.62)+si)))*(1.1-1.2*dot(o,o)),mix(step(length(o),.47),.8,smoothstep(.03,.08,ff))); }      // fruit in crates
    else if(wares) ci=stock(vec2(q.x,q.y+.02),.34,sd+1.,ff,i==28.?.9:.25);
    else if(vr==1.){ ci=rail_(vec2(q.x,q.y+.22),sd+1.,ff,vec3(.03)); on=q.y>.3; } else ci=shelves(vec2(q.x,q.y+.02),.34,sd+1.,ff,gaudy);
    if(on){ c=ci; glow=gl; h=q; k=tc; } }
  if(i==23.&&tc<k&&gx<gw&&q.y>=.80&&q.y<1.88){
    vec4 stock_=bouquet(vec2(q.x,q.y-.80),si+11.,fw*(dist+tc)/dist);
    if(stock_.a>.5){ c=stock_.rgb; glow=.28; h=q; k=tc; }
  }
  if(dine&&tc<k&&q.y>1.9&&q.y<3.&&abs(gx*px-.54)<(q.y>2.12?.012:.09+.55*(2.12-q.y))){ c=q.y>2.12?vec3(.04):vec3(1.,.66,.30); glow=q.y>2.12?0.:1.5; h=q; k=tc; }      // a lamp over every table
  // Flat shoppers only read at street distances. Fade by the distance to
  // each figure's centre so the whole figure recedes together across panes.
  if(hrs.x>0.&&on_>.5&&!net&&!lobby&&!studio&&tb>0.){      // somebody behind the counter, somebody looking round; others an hour later
    for(int n=0;n<2;n++){ float zp=n==0?(i==23.?2.98:1.35):desk||food?2.75:3.6,tp=zp/d.z,w=n==0?3.1:2.6; vec3 a=p+d*tp; float g=floor(a.x/w),o=h21(vec2(g+float(n)*17.,si*1.31+floor(uPal[17].w+h11(g))*3.7)); if(tp>k||o<(n==0?.74:.50)) continue;
      float sz=.92+.13*fract(o*31.); vec2 u=vec2(a.x-(g+.5+.35*(fract(o*57.)-.5))*w+.012*sin(uTime*.7+o*50.),a.y/sz); if(u.y>1.72||abs(u.x)>.30) continue;
      float crowd=smoothstep(21.,34.,length(d*dist+vec3(a.x-p.x-u.x,1.35-p.y,zp)));
      if(crowd<=0.) continue;
      vec3 behind=c; float before=glow;
      float tw=mix(.145,.215,smoothstep(.86,1.30,u.y))-.15*smoothstep(1.33,1.48,u.y),up_=max(abs(u.x)-tw,max(u.y-1.48,.86-u.y)),lg=max(abs(abs(u.x)-.085)-.073,u.y-.88),hd=length((u-vec2(0.,1.585))/vec2(.082,.115))-1.; if(min(up_,min(lg,hd))>0.) continue;
      float brow=1.635-.018*fract(o*91.)-.045*smoothstep(.044,.078,abs(u.x));      // the hair curves down at the temples, clear of both eyes
      vec3 sk=mix(vec3(.50,.33,.24),vec3(.20,.11,.07),step(.7,fract(o*13.))); c=hd<0.?(u.y>brow?mix(vec3(.05,.035,.025),vec3(.24,.16,.09),fract(o*71.)):sk*(1.-.75*step(abs(abs(u.x)-.031),.011)*step(abs(u.y-1.594),.006))*(1.-.35*step(abs(u.x),.024)*step(abs(u.y-1.527),.005))):up_<0.?mix(pack(fract(o*41.)),vec3(.24),.45):vec3(.045,.05,.065); if(up_<0.&&abs(u.x)>tw-.055&&u.y<1.12) c=sk; c*=.72+.40*sqrt(max(0.,1.-u.x*u.x*18.)); c=mix(behind,c,crowd); glow=before*(1.-crowd); h=mix(h,a,crowd); k=mix(k,tp,crowd); } }
  if(campWindow){
    float tw=.49/d.z; vec3 w=p+d*tw;
    if(tw<k&&w.y<1.74){
      vec4 gear=w.y<.98?vec4(vec3(.31,.25,.17)*(w.y>.92?1.6:.85),1.):campGear(vec2(w.x,w.y-.98),fw*(dist+tw)/dist);
      if(gear.a>.01){ c=mix(c,gear.rgb,gear.a); glow=mix(glow,.35,gear.a); h=w; k=tw; }
    }
  }
  if(displayFlowers){
    float tw=.31/d.z; vec3 w=p+d*tw;
    if(tw<k&&w.y<2.06){
      vec4 bunch=w.y<1.?vec4(vec3(.43,.28,.16)*(.75+.5*step(.94,w.y)),1.):bouquet(vec2(w.x,w.y-1.),si,fw);
      if(bunch.a>.01){ c=mix(c,bunch.rgb,bunch.a); glow=mix(glow,.28,bunch.a); h=w; k=tw; }
    }
  }
  if(displayStock){
    // Shallow shelves of boxed goods, with a gap above the last row.
    float tw=.36/d.z; vec3 w=p+d*tw;
    if(tw<k&&w.y<1.62){
      vec2 s=vec2(w.x*.55,w.y-.36);
      c=s.y<0.?vec3(.51,.44,.34):stock(s,.42,sd+8.,fw*(dist+tw)/dist,.42);
      h=w; k=tw; glow=.87;
    }
  }
  // goods in the window itself, standing on the sill in daylight
  if((i<19.5||i==24.)&&!net&&!wash&&!cuts&&!dine&&!bar_){ float tw=.42/d.z; vec3 w=p+d*tw; float g=w.x/.62; vec2 id=vec2(floor(g),si); float a=h21(id),bw=mix(.10,.24,h21(id+3.)),bh=.62+mix(.12,.50,h21(id+5.)); if(tw<k&&a>.42&&w.y<bh&&abs(fract(g)-.5)*.62<bw){ vec2 e=vec2(abs(fract(g)-.5)*.62/bw,(w.y-.6)/(bh-.6)); c=pack(h21(id+8.)); c=mix(c,pack(h21(id+13.)),step(.42,e.y)*step(e.y,.74)*step(e.x,.78)); c*=.75+.25*e.y; h=w; k=tw; glow=0.; } }
  float sy=h.y+uSun.y*h.z/max(-sl.z,.05); float beam=sl.z<0.&&h.z>.05?step(.62,sy)*step(sy,2.7)*sh:0.; if(h.z<.05) beam=0.;
  float dim=on_*mix(1.,.44,uPal[16].w); vec3 light=tone*uGain*dim*(.34+.50*smoothstep(-.2,3.,h.y))*mix(1.,.66,h.z/D)*(.72+.5*ns(h.xz*.13+si))+vec3(.24,.26,.30)*uPal[16].w*exp(-h.z*.9)+uSunCol*beam*.42; return c*(light+tone*uGain*glow*.80*dim);
}
// ---- moving pictures on the big screens. u: 0..1 each way, a: width over height ----
float word(vec2 q,float k,float w){ q=q/vec2(w,w*.25)+.5; if(min(q.x,q.y)<0.||max(q.x,q.y)>1.) return 0.; return texture(uWords,vec2((mod(k,4.)+q.x)*.25,.25+(floor(k*.25)+1.-q.y)*.125)).r; }       // printed word k centred on the origin, w wide and a quarter as high
float ticker(float x,float y,float row,float sp){ return y<0.||y>1.?0.:texture(uWords,vec2(fract(x/32.+uTime*sp),(row+1.-y)/16.)).r; }    // x in letter heights
float blob(vec2 p,vec2 c,vec2 r){ return length((p-c)/r)-1.; }
float seg(vec2 p,vec2 a,vec2 b,float w){ vec2 e=b-a; return length(p-a-e*clamp(dot(p-a,e)/dot(e,e),0.,1.))-w; }
float dancer(vec2 p,float b){                    // distance to a figure dancing on the spot; b: the beat
  float s=sin(b),k=abs(sin(b*.5)),z=.05*s; vec2 h=vec2(z,-.06+.03*k),sl=h+vec2(-.085-z,.20),sr=h+vec2(.085-z,.20),el=sl+vec2(-.13,.05+.10*s),er=sr+vec2(.13,.05-.10*s),kl=h+vec2(-.12-.04*s,-.16+.05*k),kr=h+vec2(.12-.05*s,-.17),fl=vec2(-.15,-.40+.06*max(s,0.)),fr=vec2(.14,-.40+.06*max(-s,0.));
  float d=min(blob(p,h+vec2(-z*.6,.33),vec2(.070,.085))*.07,seg(p,h+vec2(0.,.02),h+vec2(-z*.8,.17),.090)); d=min(d,min(seg(p,h,kl,.066),seg(p,h,kr,.066))); d=min(d,min(seg(p,kl,fl,.048),seg(p,kr,fr,.048))); d=min(d,min(seg(p,fl,fl+vec2(-.05,-.005),.034),seg(p,fr,fr+vec2(.05,-.005),.034)));
  d=min(d,min(seg(p,sl,el,.038),seg(p,sr,er,.038))); return min(d,min(seg(p,el,el+vec2(.02+.05*s,.15),.030),seg(p,er,er+vec2(-.02+.05*s,.14),.030)));
}
vec3 screenCol(int ch,vec2 u,float a,float seed){
  vec2 p=(u-.5)*vec2(a,1.); float t=uTime,m=min(a,1.); vec3 c=vec3(0.); p/=m;
  if(ch==0){ vec2 q=vec2(u.x*a,fract(u.y*3.)); float r=floor(u.y*3.); float s=ticker(q.x*3.*1.3,(q.y-.16)*1.45,r,.010+.004*r); vec3 k=r<.5?vec3(1.,.55,.06):r<1.5?vec3(.95,.16,.10):vec3(.25,.95,.35); c=vec3(.012)+k*s; }
  else if(ch==1){ float b=floor(u.x*7.); c=vec3(step(b,1.)+step(4.,b)*step(b,5.),step(b,3.),1.-mod(b,2.)); c=u.y<.25?vec3(.03+.9*step(.4,u.x)*step(u.x,.6)):c*.75; c=mix(c,vec3(1.),smoothstep(.02,.0,abs(u.y-fract(t*.21)))*.5); }
  else if(ch==2){ float g=.5+.5*sin(t*.8); c=mix(vec3(.55,.02,.02),vec3(.95,.12,.03),u.y+.25*sin(p.x*3.+t)); vec2 q=p*mat2(cos(.12*sin(t)),sin(.12*sin(t)),-sin(.12*sin(t)),cos(.12*sin(t))); float w=.115-.055*smoothstep(.02,.20,q.y)+.02*smoothstep(-.10,-.25,q.y); float b=max(abs(q.x)-w,abs(q.y+.02)-.36); float sh=.35+.65*smoothstep(-w,w,q.x)*smoothstep(w,.2*w,q.x)*1.4; vec3 gl=vec3(.20,.06,.02)*sh+vec3(.7,.5,.4)*smoothstep(.012,.0,abs(q.x+w*.55)); gl=mix(gl,vec3(.95,.93,.88)*sh,step(abs(q.y+.08),.075)); c=mix(c,gl,step(b,0.)); vec2 bb=fract(vec2(p.x*7.,p.y*7.-t*.7))-.5; c+=.25*step(length(bb),.09)*step(.7,h21(floor(vec2(p.x*7.,p.y*7.-t*.7)))); c=mix(c,vec3(1.,.95,.85),word(p-vec2(0.,.40+.01*g),0.,.80)); }
  else if(ch==3){ float A=max(a,1.),nb=floor(A/.72+.5),bw=A/nb,i=floor((p.x+A*.5)/bw),b=t*7.5+i*2.1,k=clamp(1./a,1.,1.55),n=mod(floor(t*.4)+i,3.); vec3 bg=n<.5?vec3(.90,.36,.12):n<1.5?vec3(.10,.52,.56):vec3(.80,.62,.14); p.x-=(i+.5)*bw-A*.5; p/=k; c=bg*(1.05-.45*length(p))*(1.+.16*step(.5,fract(length(p-vec2(0.,.06))*4.5-t*.9))); c=mix(c,bg*.42,smoothstep(-.405,-.41,p.y));      // a dancer in each band of colour, over spreading rings, with two echoes of the step before
    c=mix(c,c*.72,step(dancer(p-vec2(-.17,0.),b-1.1),0.)); c=mix(c,c*.72,step(dancer(p-vec2(.17,0.),b-1.1),0.)); c=mix(c,vec3(.012,.010,.016),step(dancer(p,b),0.)); vec2 h=vec2(.02*sin(b),.27+.03*abs(sin(b*.5))); c=mix(c,vec3(1.,.93,.80),step(abs(blob(p,h,vec2(.085,.098)))-.09,0.)*step(h.y,p.y)); c=mix(c,vec3(1.,.93,.80),step(min(blob(p,h+vec2(-.078,-.008),vec2(.020,.034)),blob(p,h+vec2(.078,-.008),vec2(.020,.034))),0.)); c=mix(c,vec3(1.),word(p-vec2(0.,-.46),1.,.42)); }
  else if(ch==4){ c=vec3(.01,.02,.05)+vec3(.02,.06,.12)*max(pline(u.x*12.,.03,.02),pline(u.y*7.,.03,.02)); float x=u.x+t*.03,y=.30+.42*nsl(vec2(x*.11,.37+seed),1.)+.10*nsl(vec2(x*.7,.7),0.); vec3 k=mix(vec3(.95,.15,.10),vec3(.2,.95,.35),step(.5,nsl(vec2(floor(x*8.)/8.*.11+.1,.37+seed),1.))); c+=k*(smoothstep(.02,.004,abs(u.y-y))+.22*step(u.y,y)*step(.17,u.y)); if(u.y<.15) c=vec3(.5,.04,.03)+ticker(u.x*a*7.,(u.y-.02)*8.5,3.,.012); }
  else if(ch==5){ c=mix(vec3(.90,.40,.02),vec3(.95,.70,.05),u.y); c=mix(c,vec3(1.,.9,.3),.45*step(.5,fract((p.x+p.y*.5)*3.-t*.4))); vec2 q=p-vec2(.03*sin(t*2.),.02+.05*abs(sin(t*2.))); float so=max(abs(q.x)-.36,abs(q.y+.13)-.030),up_=max(max(q.y-.10+.55*max(q.x+.02,0.),-q.y-.10),abs(q.x)-.34); up_=min(up_,max(abs(q.x+.24)-.10,abs(q.y-.04)-.13)); c=mix(c,vec3(.10,.14,.55),step(up_,0.)); c=mix(c,vec3(.98),step(so,0.)); float sw=abs(q.y+.02-.35*(q.x+.05)*(q.x+.05)-.02)-.022*(1.-smoothstep(-.2,.3,q.x)); c=mix(c,vec3(.95,.2,.1),step(max(sw,abs(q.x)-.22),0.)*step(up_,0.)); c=mix(c,vec3(.10,.08,.12),word(p-vec2(0.,-.36),2.,.85)); }
  else if(ch==6){ c=mix(vec3(.02,.10,.35),vec3(.10,.45,.75),u.y)+.10*sin(length(p-vec2(-.2,0.))*30.-t*4.); vec2 q=p-vec2(-.18,-.02); float bd=min(max(abs(q.x)-.11,abs(q.y+.14)-.15),max(abs(q.x)-.11,abs(q.y-.17)-.15)); c=mix(c,vec3(.72,.75,.80)*(.8+.3*q.y),step(bd,0.)); c=mix(c,mix(vec3(.15,.75,.35),vec3(.95,.8,.2),step(.5,fract(t*.5+q.y*3.))),step(max(abs(q.x)-.08,abs(q.y-.18)-.10),0.)); vec2 kp=abs(fract((q-vec2(-.09,-.27))/vec2(.06,.052))-.5); c=mix(c,vec3(.10,.12,.2),step(max(kp.x,kp.y),.34)*step(max(abs(q.x)-.09,abs(q.y+.16)-.11),0.)); c=mix(c,vec3(1.),word(p-vec2(.22,.10),3.,.42)+word(p-vec2(.22,.0),4.,.42)); }
  else if(ch==7){ c=mix(vec3(.02,.06,.20),vec3(.06,.18,.42),u.y)*(.8+.4*step(.5,fract(p.x*3.+t*.05))); float hd=blob(p,vec2(-.05+.006*sin(t*2.3),.12),vec2(.105,.135)); float bd=max(blob(p,vec2(-.05,-.34),vec2(.30,.32)),0.); c=mix(c,vec3(.08,.08,.12),step(bd,0.)); c=mix(c,vec3(.9),step(max(abs(p.x+.05)-.05,abs(p.y+.09)-.07),0.)); c=mix(c,vec3(.7,.1,.08),step(max(abs(p.x+.05)-.018,abs(p.y+.11)-.09),0.)); c=mix(c,vec3(.80,.55,.42),step(hd,0.)); c=mix(c,vec3(.16,.09,.05),step(hd,0.)*step(.175,p.y)); c=mix(c,vec3(.35,.08,.07),step(blob(p,vec2(-.05,.055),vec2(.032,.006+.012*abs(sin(t*9.)*sin(t*3.1)))),0.)); if(u.y<.24){ c=u.y>.13?vec3(.75,.05,.05):vec3(.93); c=mix(c,u.y>.13?vec3(1.):vec3(.05),u.y>.13?word(vec2(u.x*a-.30,u.y-.185),5.,.55):ticker(u.x*a*10.,(u.y-.015)*9.5,1.,.010)); } }
  else if(ch==8){ float n=22.,i=floor(u.x*n),e=.18+.70*nsl(vec2(i*.071,t*.35),0.)*(.6+.5*abs(sin(t*4.+i*.4))); vec3 k=.5+.5*cos(6.28*(u.y*.6+t*.1+vec3(0.,.33,.67))); c=k*step(u.y,e)*step(.14,fract(u.x*n))*step(.2,fract(u.y*26.)); c+=k.zxy*.12; }
  else if(ch==9){ if(abs(u.y-.5)<.36){ float n=nsl(p*.22+vec2(t*.012,-t*.02),1.),f=nsl(p*.5+n*.3-vec2(0.,t*.05),0.); c=mix(vec3(.02,.01,.03),vec3(1.0,.42,.08),smoothstep(.35,.75,f+.25-length(p)*.6))+vec3(1.,.9,.6)*pow(max(1.-length(p*vec2(1.,1.6))*1.6,0.),3.)*(.7+.3*sin(t*13.)); c=mix(c,vec3(1.),word(p,6.+step(.5,fract(t*.2)),.90)*smoothstep(0.,.2,abs(fract(t*.2+.5)-.5))); } }
  else if(ch==10){ float hr=floor(uPal[17].w),mi=floor(fract(uPal[17].w)*60.); vec2 q=p*vec2(5.2,3.1)+vec2(2.6,.0); float i=floor(q.x); if(i>=0.&&i<5.&&abs(q.y)<.75){ float dg=i<.5?floor(hr/10.):i<1.5?mod(hr,10.):i<2.5?-1.:i<3.5?floor(mi/10.):mod(mi,10.); vec2 g=vec2(fract(q.x)-.5,q.y); if(dg<-.5) c=vec3(1.,.25,.05)*step(length(vec2(g.x,abs(g.y)-.25)),.09); else { int s=int[10](0x77,0x12,0x5D,0x5B,0x3A,0x6B,0x6F,0x52,0x7F,0x7B)[int(dg)]; float w=.075,o=0.; vec2 e=abs(g); 
        o=max(o,float((s>>6)&1)*step(abs(g.y-.6),w)*step(e.x,.26)); o=max(o,float((s>>5)&1)*step(abs(g.x+.33),w)*step(abs(g.y-.3),.24)); o=max(o,float((s>>4)&1)*step(abs(g.x-.33),w)*step(abs(g.y-.3),.24)); o=max(o,float((s>>3)&1)*step(abs(g.y),w)*step(e.x,.26)); o=max(o,float((s>>2)&1)*step(abs(g.x+.33),w)*step(abs(g.y+.3),.24)); o=max(o,float((s>>1)&1)*step(abs(g.x-.33),w)*step(abs(g.y+.3),.24)); o=max(o,float(s&1)*step(abs(g.y+.6),w)*step(e.x,.26)); c=vec3(1.,.25,.05)*o; } } c+=vec3(.03,.01,.01); }
  else if(ch==11){ float hz=.06; c=u.y>.5+hz?mix(vec3(1.,.45,.15),vec3(.15,.12,.45),(u.y-.5)*2.):vec3(.05); if(u.y>.5+hz) c=mix(c,vec3(1.,.85,.4),smoothstep(.16,.15,length(p-vec2(0.,.16)))); if(u.y<.5+hz){ float z=.12/(.5+hz-u.y+.01),x=p.x*z; c=mix(vec3(.05,.05,.06),vec3(.9,.8,.3),step(abs(x),.03)*step(.5,fract(z*1.5+t*3.))); c=mix(c,vec3(.12,.05,.14),step(.55,abs(x))); } vec2 q=p-vec2(.03*sin(t*.9),-.20+.004*sin(t*21.)); float b=min(max(abs(q.x)-.25,abs(q.y)-.055),max(abs(q.x)-.17+max(q.y-.06,0.)*.7,abs(q.y-.10)-.055)); c=mix(c,vec3(.80,.05,.03),step(b,0.)); c=mix(c,vec3(1.,.1,.05)*1.5,step(max(abs(abs(q.x)-.18)-.05,abs(q.y-.01)-.017),0.)); c=mix(c,vec3(.02),step(max(abs(abs(q.x)-.17)-.05,abs(q.y+.075)-.03),0.)); c=mix(c,vec3(1.),word(p-vec2(0.,.40),8.,.75)); }
  else if(ch==12){ c=mix(vec3(.03,.02,.05),vec3(.45,.22,.30),smoothstep(.0,1.,u.x+.3*sin(u.y*3.+t*.4))); float f=blob(p,vec2(.14,.06),vec2(.20,.29)); f=min(f,seg(p,vec2(.16,-.2),vec2(.22,-.5),.09)); f=min(f,max(blob(p,vec2(-.055,.05),vec2(.045,.05)),0.)); c=mix(c,vec3(.02,.01,.02),step(f,0.)*.95); c=mix(c,vec3(.95,.70,.35),step(max(abs(p.x+.22)-.055,abs(p.y+.17)-.09),0.)*(.6+.5*smoothstep(-.28,-.17,p.x))); c=mix(c,vec3(.95,.85,.7),word(p-vec2(0.,-.40),9.,.6)); }
  else if(ch==13){ c=mix(vec3(.95,.70,.05),vec3(.90,.35,.02),length(p)*1.4); c=mix(c,vec3(1.,.85,.2),.4*step(.5,fract(atan(p.y,p.x)*1.91+t*.08))); vec2 q=p-vec2(0.,-.02); float o=.03*abs(sin(t*2.2)); 
    c=mix(c,vec3(.72,.38,.12),step(max(blob(q,vec2(0.,.06+o*2.),vec2(.30,.20)),-(q.y-.06-o*2.)),0.)); c=mix(c,vec3(.25,.65,.12),step(abs(q.y-.035-o*1.4-.012*sin(q.x*40.))-.018,0.)*step(abs(q.x),.32)); c=mix(c,vec3(.98,.75,.05),step(max(abs(q.y+.005-o)-.016,abs(q.x)-.30),0.)); c=mix(c,vec3(.28,.12,.05),step(max(abs(q.y+.055-o*.5)-.035,abs(q.x)-.29),0.)); c=mix(c,vec3(.75,.42,.15),step(max(abs(q.y+.14)-.045,abs(q.x)-.28),0.)); c=mix(c,vec3(.75,.05,.03),word(p-vec2(0.,.38),10.,.85)); }
  else if(ch==14){ float n=nsl(p*.12+vec2(t*.01,0.),2.),k=sin(p.x*5.+n*14.+t)+sin(p.y*6.-n*11.+t*.7); c=.5+.5*cos(k*1.5+vec3(0.,1.6,3.2)+t*.3); c*=c; c=mix(c,vec3(1.),word(p,11.,.80)*smoothstep(.1,.3,fract(t*.1))); }
  else { vec2 q=floor(p*56.); c=vec3(.01,.01,.04)+.5*step(.992,h21(q+floor(t*.5))); vec2 g=q-vec2(floor(sin(t*.6)*8.),4.); vec2 k=floor(g/vec2(12.,10.)); vec2 e=mod(g,vec2(12.,10.)); if(abs(k.x+.5)<2.&&k.y>=0.&&k.y<2.){ float x=abs(e.x-5.),y=e.y,fr=step(.5,fract(t*1.5)); bool on=(y==3.||y==4.)&&x<6.||y==5.&&x<5.&&x!=2.||y==6.&&x<4.||y==7.&&x==3.||y==2.&&(fr>.5?x==2.:x==4.)||y==1.&&(fr>.5?x==4.:x==1.); if(on) c=k.y<.5?vec3(.3,1.,.4):vec3(1.,.4,.9); } float sx=floor(sin(t*1.1)*16.); if(q.y>-22.&&q.y<-18.&&abs(q.x-sx)<(q.y<-20.?5.:1.5)) c=vec3(.3,.8,1.); if(q.x==sx&&mod(q.y+22.-floor(t*40.),44.)<3.&&q.y>-18.) c=vec3(1.,1.,.4); c=mix(c,vec3(1.,.9,.3),word(p-vec2(0.,.42),12.,.5)); }
  return c;
}
#endif

#ifdef P_BODY
// What people wear. uv: metres round and along a sleeve, a leg or the trunk. fab: see Skin::fab. f: folds, across the tube above .5, along it below.
float sq(float x){return x*x;}      // pow() of a negative number is undefined
void wear(vec2 uv,int fab,float f,inout vec3 alb,inout vec3 N){
  float w=max(fwidth(uv.x),fwidth(uv.y)); if(w>.022){ alb=desat(alb,.80)*mix(1.,.93,smoothstep(.55,.9,f)); return; }      // farther off none of it can be seen
  float nr=1.-smoothstep(.0008,.004,w),md=1.-smoothstep(.009,.022,w),n1=nsl(uv*.85,2.6),n2=nsl(uv*vec2(.55,.7)+.37,2.6),n3=nr>0.?ns(uv*5.3):.5;
  float x=smoothstep(.02,.62,f*2.-1.),l=smoothstep(.0,.7,1.-f*2.),stiff=fab>100?1.5:fab>80?1.15:fab<40?.8:1.;
  float a=uv.y*58.+7.*n1+1.7*sin(uv.x*15.+5.*n2),b=uv.y*34.-6.*n2+2.4*sin(uv.x*10.+4.*n1+2.),r1=.5+.5*sin(a),r2=.5+.5*sin(b); r1*=r1*r1; r2*=r2*r2;
  float h=(.75*r1*smoothstep(.42,.58,n2)+1.1*r2*smoothstep(.60,.44,n1))*x, d=uv.x*68.+4.*n1+2.*sin(uv.y*5.+4.*n2),r3=.5+.5*sin(d); h+=r3*r3*l*1.3;
  if(hi) N=bump(N,h*md,.0125*stiff); alb*=mix(1.,.76+.42*h/(.35+max(x,l)),md*max(x,l)*.8);      // light does not reach into a fold
  alb=desat(alb,.80)*(.92+.10*n1+.06*n3);
  if(nr<=0.){ if(fab>80&&fab<100) alb*=.96; return; }
  if(fab>80&&fab<100){ float t=texture(uNoise,uv*vec2(9.,1.7)).b,k=fract((uv.x+uv.y*.6)*420.); alb*=.80+.26*t+.10*n3; alb=mix(alb,alb*1.35+.012,smoothstep(.45,.8,h)*.35*md); alb*=1.+.16*(k-.5)*(1.-smoothstep(.0003,.0012,w)); }      // denim: threads, pale on the crests
  else if(fab<40) alb*=1.+.07*(abs(fract(uv.x*300.)-.5)*4.-1.)*(1.-smoothstep(.0004,.0014,w));      // jersey
  else if(fab<80) alb*=1.+.12*(texture(uNoise,uv*13.).b-.5)*nr;
  if(fab==125){ float p=abs(fract(uv.x*7.5+.5)-.5)/7.5,e=length(vec2((.5-abs(fract(uv.x*7.5+.5)-.5))/7.5,(uv.y-.30)*.45)),up=smoothstep(.085,.10,uv.y); alb*=1.-up*nr*(.42*exp(-p*p/.0000012)+.55*smoothstep(.0032,.0022,e)-.10*exp(-sq((p-.006)/.0010))*step(.4,fract(uv.y*90.))); if(hi) N=bump(N,up*nr*(1.-exp(-p*p/.0000060)),.0016); }      // a cap: six panels, holes for air
  else if(fab==127){ float k=uv.x*118.,c=abs(fract(k)-.5)*2.,e=c*c+.35*abs(fract(uv.y*78.+.5*abs(fract(k)-.5)*2.)-.5),far=1.-smoothstep(.0014,.0040,w); alb*=1.-.42*e*far; if(hi) N=bump(N,(1.-e)*far,.0018); }      // a toque: knitted in ribs
  float s=min(uv.x,1.); alb*=1.-.38*(1.-smoothstep(.0008,.0018+w,abs(s-.0015)))*step(fab,110)*nr;                 // the seam down the side
}
// What a tailor adds, by Garment in characters.h (g: low four bits; the rest is its variant). uv.y: height over the hips + 1 on a trunk, 1 at the end of a sleeve or a leg. u: how far round, .25 in front, .75 behind.
// h: relief in metres. All of it is lines and patches a few millimetres wide, so everything fades by how much of a pixel it covers.
#define LINE(d,r) clamp(.5+((r)-abs(d))/w,0.,min(1.,2.*(r)/w))
#define IN(d) clamp(.5-(d)/w,0.,1.)
float box_(vec2 p,vec2 b,float r){ vec2 e=abs(p)-b+r; return length(max(e,0.))+min(max(e.x,e.y),0.)-r; }
void checks(vec2 p,int s,float w,inout vec3 alb){      // woven in or printed: 1 buffalo check, 2 fine check, 3 stripes down, 4 stripes round, 5 tartan
  bool light=s>15?s>31:lum(alb)>.19;
  s=s&15;
  if(s==1||s==5){ float c=s==1?.050:.064,k=1.-smoothstep(.25,.7,w/c); vec2 q=abs(fract(p/c)-.5)*c,e=clamp(.5+(q-c*.25)/w,0.,1.); vec3 a=alb*.16,m=alb*(s==1?mix(1.,.42,e.x)*mix(1.,.42,e.y):.45+.55*(e.x+e.y)*.5); if(s==5){ vec2 l=vec2(LINE(q.x,.0022),LINE(q.y,.0022)); m=mix(m,vec3(.42,.40,.34)*max(lum(alb)*2.2,.35),.55*max(l.x,l.y)); } alb=mix(alb*(s==1?.52:.70),m,k); }
  else if(s==2){ vec2 q=abs(fract(p/.0135)-.5)*.0135; float l=max(LINE(q.x,.0009),LINE(q.y,.0009)); alb*=1.-.45*l; }
  else if(s==3){ float q=abs(fract(p.x/.0085)-.5)*.0085; alb*=1.-.36*LINE(q,.0013); }
  else if(s==4){ float q=abs(fract(p.y/.034)-.5)*.034; alb=mix(alb,light?vec3(.035,.042,.075):vec3(.50,.49,.46),LINE(q,.0060)); }
  else if(s==7){                                // a small repeat in two inks
    vec2 tile=p/.033;
    tile.x+=.5*mod(floor(tile.y),2.);
    vec2 q=fract(tile)-.5;
    float leaf=length((q-vec2(.08,.04))*vec2(1.,2.))-.13;
    float petal=length((q+vec2(.05,.07))*vec2(2.,1.))-.14;
    float ink=1.-smoothstep(-w,w,.033*min(leaf,petal));
    alb=mix(alb,light?vec3(.085,.078,.068):vec3(.32,.28,.20),.57*ink*(1.-smoothstep(.003,.009,w)));
  }
  else if(s==11){                               // a fine double stripe
    float y=abs(fract(p.y/.055)-.5)*.055;
    float thread=max(LINE(y,.003),LINE(y-.0075,.001));
    alb=mix(alb,light?vec3(.058,.061,.075):vec3(.39,.36,.31),thread*.81);
  }
  else if(s==12){                               // interlocking diamonds and a thread on the bias
    vec2 q=p/vec2(.113,.149);
    float d=dot(abs(fract(q)-.5),vec2(1.));
    float f=1.-smoothstep(.006,.023,w);
    alb=mix(alb,alb*.53+vec3(.053,.034,.022),f*(1.-smoothstep(.46,.54,d)));
    float thread=abs(dot(abs(fract(q+vec2(.5,0.))-.5),vec2(1.))-.50)*.093;
    alb=mix(alb,vec3(.39,.36,.32),.55*LINE(thread,.0018)*f);
  }
}
void garment(vec2 uv,int g,float u,float w,inout vec3 alb,inout float rough,out float h){
  int k=g&15,s=g>>4; h=0.; float C=u>.03?uv.x/u:.9,v=uv.y-1.,dark=0.,L=lum(vC.rgb); vec3 thread=L<.05?alb*1.7+.012:alb*.55;
  if(k==0){                                        // round the head: 1 the layers of a turban, which meet over the brow, 2 the folds of a scarf
    float x=abs(fract(uv.x/.8+.5)-.5)*.8; if(s==1){ float c=(uv.y+.17*(1.-exp(-x/.115))+.012*ns(uv*.9))/.026,t=fract(c),q=1.-smoothstep(.003,.009,w),e=smoothstep(0.,.75,t)*smoothstep(1.,.80,t); h=e*.0030*q; alb*=1.-.40*q*(1.-e); } else { float c=uv.y*40.+6.*nsl(uv*.8,2.)+2.*sin(uv.x*8.),q=1.-smoothstep(.005,.014,w); h=.0013*sin(c)*q; alb*=1.-.08*q*(.5-.5*sin(c)); }
    return; }
  if(k<9){                                         // the trunk
    float x=(u-.25)*C*1.18,bx=(u-.75)*C*1.18,ax=abs(x),side=min(abs(u-.5),min(u,1.-u))*C; bool fr=u<.5;
    float seam=LINE(side,.0010)*step(v,.36);
    if(k==1){ if(s>0&&s<6) checks(vec2(x,uv.y),s,w,alb); dark=max(seam*.7,.8*LINE(v+.070,.0007)); h=-seam*.0010;
      if(s==6){ float p=max(ax-.019,.33-v),b=length(vec2(x,mod(v-.36,.045)-.0225)); dark=max(dark,fr?LINE(p,.0008):0.); if(fr&&v<.49&&v>.34){ float o=IN(b-.0050); alb=mix(alb,L>.2?vec3(.12):vec3(.45),o); h+=o*.0012; } }      // three buttons
      else if(s==7&&fr){ vec2 q=vec2(x,v-.27); float e=IN(abs(length(q)-.052)-.006),m=IN(max(abs(q.y+.012+.5*abs(q.x))-.0075,abs(q.x)-.034)),b=IN(max(abs(q.y+.075)-.0045,abs(q.x)-.060)); vec3 ink=L>.16?vec3(.05,.06,.09):vec3(.46,.45,.41); alb=mix(alb,ink,max(max(e,m),b)*(.75+.25*texture(uNoise,uv*9.).b)); }      // a print of no brand
      else if(s==8){ float r=abs(fract(uv.x/.0105)-.5)*2.; h+=.0013*r*(1.-smoothstep(.003,.008,w)); alb*=1.-.22*r*(1.-smoothstep(.003,.008,w)); }      // knitted in ribs
      else if(s==9&&fr) alb=mix(alb,L>.16?vec3(.05,.06,.09):vec3(.40,.39,.36),IN(abs(v-.27)-.045));      // a broad band over the chest
      else if(s==10&&fr){ float m=IN(box_(vec2(x-.075,v-.30),vec2(.024,.014),.004)); alb=mix(alb,L>.16?vec3(.05,.06,.09):vec3(.46,.45,.41),m); } }
    else if(k==2){ checks(vec2(x,uv.y),s,w,alb); dark=seam*.7; h=-seam*.0010;
      if(fr){ float edge=LINE(ax-.0145,.0006),b=length(vec2(x,mod(v+.055,.088)-.044)),o=IN(b-.0056),po=box_(vec2(x-.082,v-.318),vec2(.052,.060),.006); dark=max(dark,max(edge*.75,LINE(po,.0008)*.8*step(v,.40))); dark=max(dark,LINE(po-.004,.0004)*.35); h+=IN(ax-.0155)*.0014+IN(po)*.0009+o*.0013; alb=mix(alb,L>.12?vec3(.40,.39,.36):vec3(.055),o); alb*=1.-.5*LINE(b-.0060,.0007); alb*=1.-.6*(LINE(b,.0011)); }
      else dark=max(dark,max(LINE(v-.385,.0008)*.8,LINE(abs(bx)-.012,.0007)*step(v,.385)*.6)); }
    else if(k==3){ dark=seam*.6; if(fr){ float t=clamp((v+.02)/.11,0.,1.),e=ax-mix(.150,.092,t),top=v-.095,po=max(max(e,top),-.045-v); dark=max(dark,LINE(po,.0011)*.9); h+=IN(po)*.0045; alb*=1.-.45*smoothstep(.016,.0,abs(e+.002))*step(-.02,v)*step(v,.093)*step(0.,e+.004); 
        if((s&1)!=0){ float t2=LINE(x,.0032); alb=mix(alb,vec3(.10),t2); dark=max(dark,LINE(ax-.013,.0007)*.8); h+=t2*.0022; } if((s&2)!=0){ vec2 q=vec2(x,v-.265); float a=IN(max(abs(q.y)-.0125,abs(q.x)-.095))*step(.16,fract(q.x*28.)),b=IN(max(abs(q.y+.030)-.004,abs(q.x)-.060)); vec3 ink=L>.14?vec3(.045,.05,.075):vec3(.44,.43,.40); alb=mix(alb,ink,max(a,b)*.92); } } }
    if((k==3||k==8)&&v<-.045){ float r=abs(fract(uv.x/.0056)-.5)*2.,q=1.-smoothstep(.002,.006,w); alb*=1.-.24*r*q; h+=r*q*.0011; }
    if(k==4){ dark=seam*.8;
      if(s==1){ float yo=v-.335+.02*ax; dark=max(dark,max(LINE(yo,.0008),LINE(yo+.006,.0006))); if(fr){ float vs=ax-mix(.045,.085,clamp((v+.08)/.42,0.,1.)); dark=max(dark,max(LINE(vs,.0008),LINE(vs+.006,.0006))*step(yo,0.)); float fl=box_(vec2(ax-.090,v-.305),vec2(.046,.030),.008); dark=max(dark,LINE(fl,.0008)); h+=IN(fl)*.0018+IN(ax-.018)*.0016; float b=min(length(vec2(x,mod(v+.055,.088)-.044)),length(vec2(ax-.090,v-.288))),o=IN(b-.0078); dark=max(dark,LINE(ax-.018,.0007)); alb=mix(alb,vec3(.23,.15,.09),o); h+=o*.0020; } thread=mix(vec3(.24,.13,.045),thread,.35); }
      else { if(fr){ float z=LINE(x,.0022); dark=max(dark,LINE(ax-.012,.0008)*.7); h+=IN(ax-.011)*.0016; alb=mix(alb,vec3(.16,.16,.165)*(.6+.8*step(.5,fract(uv.y*260.))*(1.-smoothstep(.0006,.002,w))+.4*smoothstep(.0006,.002,w)),z); h-=z*.0014;
          float po=dot(vec2(ax-.118,v-.035),vec2(.96,.28)),pl=dot(vec2(ax-.118,v-.035),vec2(-.28,.96)); if(s==3){ float fl=box_(vec2(ax-.112,v-.055),vec2(.060,.028),.006),bg=box_(vec2(ax-.112,v+.005),vec2(.058,.085),.008); dark=max(dark,max(LINE(fl,.0011),LINE(bg,.0009)*.7)); h+=IN(bg)*.0024+IN(fl)*.0022; alb*=1.-.35*smoothstep(.007,0.,abs(v-.024))*step(v,.027)*step(abs(ax-.112),.060); float sn=IN(length(vec2(x-.018,mod(v+.04,.115)-.0575))-.0062); alb=mix(alb,vec3(.10),sn); h+=sn*.0016; } else { float we=max(abs(po)-.0050,abs(pl)-.062); dark=max(dark,LINE(we,.0010)); alb*=1.-.55*IN(max(abs(po)-.0012,abs(pl)-.060)); h+=IN(we)*.0010; } }
        dark=max(dark,LINE(v-(fr?.345:.375),.0009)*.75); if(s==2){ rough=.50; h+=.0009*(texture(uNoise,uv*7.).b-.5)*(1.-smoothstep(.001,.004,w)); alb*=.86+.30*texture(uNoise,uv*vec2(1.7,1.1)).b; } if(s==4){ vec2 q=abs(fract(vec2(uv.x+uv.y,uv.x-uv.y)/.078)-.5)*.078; float c=min(q.x,q.y); dark=max(dark,LINE(c,.0009)*.7); h+=.0045*smoothstep(0.,.02,c); } } }
    else if(k==5){ dark=seam*.7; if(fr){ float e=x+.026+(s==1?.045:0.),b=s==1?min(length(vec2(ax-.062,mod(v+.10,.115)-.0575)),9.):length(vec2(x,mod(v+.10,.115)-.0575)),o=IN(b-.0115)*step(v,.33)*step(-.24,v); dark=max(dark,LINE(e,.0010)); h+=IN(-e)*.0022; alb*=1.-.40*smoothstep(-.012,0.,e)*step(e,0.); alb=mix(alb,L>.10?vec3(.05,.035,.022):vec3(.016),o); alb*=1.-.6*IN(b-.0022)*step(v,.33)*step(-.24,v); h+=o*.0030;
        float fl=box_(vec2(ax-.125,v+.035),vec2(.062,.022),.006); dark=max(dark,LINE(fl,.0012)); alb*=1.-.35*smoothstep(-.012,0.,v+.057)*step(v,-.057)*step(abs(ax-.125),.062); h+=IN(fl)*.0024; } else { dark=max(dark,LINE(bx,.0009)*.6); alb*=1.-.55*LINE(bx,.0022)*step(v,-.16); } }
    else if(k==6){ dark=seam*.6; if(fr){ float e=x+.014+.09*max(-.04-v,0.)*max(-.04-v,0.)*9.,b=length(vec2(x,v-(v>.075?.125:.025))),o=IN(b-.0085); alb*=1.-.45*smoothstep(-.010,0.,e)*step(e,0.)*step(v,.20); dark=max(dark,LINE(e,.0009)*step(v,.20)); alb=mix(alb,alb*.35+.004,o); h+=o*.0022+IN(-e)*.0014*step(v,.2); float fl=box_(vec2(ax-.108,v+.030),vec2(.058,.020),.004),br=max(abs(v-.300+.12*(x-.09))-.0075,abs(x-.092)-.042); dark=max(dark,max(LINE(fl,.0010),LINE(br,.0009))); h+=IN(fl)*.0016+IN(br)*.0008; alb*=1.-.3*smoothstep(-.010,0.,v+.050)*step(v,-.050)*step(abs(ax-.108),.058); float dt=LINE(abs(ax-.075),.0010)*step(v,.22)*step(-.02,v); dark=max(dark,dt*.5); } else { dark=max(dark,LINE(bx,.0009)*.7); alb*=1.-.5*LINE(bx,.0016)*step(v,-.06); } if(s==3){ float q=abs(fract(x/.014)-.5)*.014; alb*=1.+.5*LINE(q,.0005); } }
    else if(k==7){ if(fr){ float z=LINE(x,.0024),po=dot(vec2(ax-.120,v-.045),vec2(.95,.31)),pl=dot(vec2(ax-.120,v-.045),vec2(-.31,.95)); alb*=1.-.35*LINE(ax-.011,.0010); alb=mix(alb,vec3(.13),z); h-=z*.002; alb*=1.-.55*IN(max(abs(po)-.0018,abs(pl)-.065)); } }
    else if(k==8){ dark=seam*.6; float rg=ax-.030-(.47-v)*.75; dark=max(dark,LINE(rg,.0009)*step(.24,v)); if(fr){ float z=LINE(x,.0020); alb=mix(alb,vec3(.30),z); h+=LINE(ax-.007,.0008)*.0010-z*.001; dark=max(dark,LINE(ax-.010,.0007)*.6); } }
  } else {
    float up_=-v,front=(u-.25)*C,back=(u-.75)*C;   // up_: metres from the end
    if(k==9){ int t=s&7; bool left=s>7; float ou=left?abs(u-.5)*C:min(u,1.-u)*C,inn=left?min(u,1.-u)*C:abs(u-.5)*C; dark=max(LINE(ou,.0009),LINE(inn,.0008))*.8;
      if(t==1){ dark=max(dark,LINE(ou-.008,.0006)); float fd=exp(-front*front/.0022)*(.55*exp(-(up_-.66)*(up_-.66)/.016)+.45*exp(-(up_-.44)*(up_-.44)/.006)); fd+=.35*exp(-back*back/.004)*exp(-(up_-.70)*(up_-.70)/.010); alb=mix(alb,alb*1.55+.012,fd*.55*(.6+.8*ns(uv*2.1))); thread=mix(vec3(.27,.16,.06),alb*.6,.45); }
      if(t==2){ float cr=max(LINE(front,.0011),LINE(back,.0011)); alb*=1.+.22*cr; h+=smoothstep(.012,0.,min(abs(front),abs(back)))*.0022*step(up_,.80); }
      if(t<2||t==4){ float bp=box_(vec2(back,up_-.745),vec2(.056,.066),.014); if(t==1){ dark=max(dark,max(LINE(bp,.0008),LINE(bp+.005,.0006))); h+=IN(bp)*.0010; } else alb*=1.-.5*IN(max(abs(up_-.785)-.0014,abs(back)-.055)); float sl=ou-.018-.55*max(up_-.76,0.); alb*=1.-.45*LINE(sl,.0012)*step(.745,up_)*step(u,.5); }
      if(t==4){ float c=box_(vec2(ou,up_-.50),vec2(.075,.085),.008),f=box_(vec2(ou,up_-.565),vec2(.079,.024),.005); dark=max(dark,max(LINE(c,.0009),LINE(f,.0010))); h+=IN(c)*.0028+IN(f)*.0020; alb*=1.-.35*smoothstep(-.010,0.,up_-.541)*step(up_,.541)*step(ou,.079); }
      dark=max(dark,LINE(up_-(t==2?9.:.022),.0007)); if(t==3){ float r=abs(fract(uv.x/.006)-.5)*2.; if(up_<.055) alb*=1.-.25*r*(1.-smoothstep(.002,.005,w)); dark=max(dark,LINE(up_-.056,.0010)); } }
    else if(k==10){ checks(uv,s,w,alb); float o=IN(length(vec2((u-.60)*C,up_-.030))-.0048); dark=LINE(up_-.062,.0009)+LINE(up_-.004,.0006)*.6; h=IN(up_-.062)*.0012+o*.0012; alb=mix(alb,L>.12?vec3(.40,.39,.36):vec3(.055),o); }
    else if(k==12){ if(s>0&&s<6) checks(uv,s,w,alb); float r=abs(fract(uv.x/(s==8?.0105:.0052))-.5)*2.,q=(1.-smoothstep(.002,.006,w))*(s==8?1.:IN(up_-.055)); alb*=1.-.22*r*q; h=r*q*.0010; dark=s==8?0.:LINE(up_-.056,.0008)*.7; }
    else if(k==11){ dark=LINE(up_-.045,.0009)*.7+LINE(min(abs(u-.5),1.)*C,.0009)*.6; h=IN(up_-.045)*.0010; if(s==1){ dark=max(dark,LINE(up_-.052,.0007)); thread=mix(vec3(.24,.13,.045),thread,.35); } if(s==2){ rough=.50; h+=.0009*(texture(uNoise,uv*7.).b-.5)*(1.-smoothstep(.001,.004,w)); alb*=.86+.30*texture(uNoise,uv*vec2(1.7,1.1)).b; } if(s==4){ vec2 q=abs(fract(vec2(uv.x+uv.y,uv.x-uv.y)/.078)-.5)*.078; float c=min(q.x,q.y); dark=max(dark,LINE(c,.0009)*.7); h+=.0045*smoothstep(0.,.02,c); } if(s==6){ dark=0.; for(int i=0;i<3;i++){ float o=IN(length(vec2((u-.62)*C,up_-.022-.016*float(i)))-.0048); alb=mix(alb,alb*.35+.004,o); h+=o*.0014; } } }
    else if(k==13){ checks(uv,s,w,alb); dark=LINE(min(abs(u-.5),min(u,1.-u))*C,.0009)*.6; }
    else if(k==15){ checks(uv,s,w,alb); dark=LINE(up_-.018,.0007); }
    else if(k==14){ float r=abs(fract(uv.x/.0056)-.5)*2.,q=1.-smoothstep(.002,.006,w); alb*=1.-.26*r*q; h=r*q*.0011; }
  }
  alb=mix(alb,thread,clamp(dark,0.,1.)*.62); h-=dark*.0011;
}
// Shoes of shoeMesh(). fab 150 sneaker, 170 leather, 190 boot, 210 and 230 their soles.
void shoe(vec2 uv,int fab,inout vec3 alb,inout float rough,inout float spec,inout vec3 N){
  float w=max(max(fwidth(uv.x),fwidth(uv.y)),.0004),nr=1.-smoothstep(.003,.014,w),n=ns(uv*3.1),t=texture(uNoise,uv*11.).b;
  if(fab>200){ float v=uv.y*2.; alb*=.80+.20*n; if(fab<220){ alb*=mix(1.,.55,smoothstep(.38,.34,v)); alb*=1.-.45*nr*(1.-smoothstep(.0,.03+w*2.,abs(v-.62))); alb*=mix(1.,.80,nr*smoothstep(.2,.8,fract(uv.x*42.))*step(v,.60)*step(.40,v)); } else alb*=mix(.7,1.,smoothstep(.3,.7,v)); return; }
  float x=uv.y*.552-.078,s=sin(uv.x*7.854),L=lum(alb); vec3 dark=alb*.55;
  #define SEAM(d) (1.-smoothstep(.0,.0016+w*.6,abs(d)))
  if(fab<160){
    vec3 other=L>.14?alb*.42:mix(alb,vec3(.42),.45); float toe=x-.128-.022*(1.-s)*.5,heel=-.036-.012*s-x,eye=max(abs(x-.062)-.050,.52+.10*smoothstep(.03,.11,x)-s);
    alb*=.86+.22*t*nr+.05*n; alb=mix(alb,mix(alb,other,.50),smoothstep(-.002,.002,toe)); alb=mix(alb,other,.75*smoothstep(-.002,.002,heel));
    float bars=min(abs(x+s*.022-.045)-.0055,abs(x+s*.022-.068)-.0055); alb=mix(alb,other,.95*smoothstep(.0015+w*.4,-.0015-w*.4,bars)*step(s,.50)*step(-.80,s)); alb=mix(alb,other,.55*step(s,-.62)*step(x,.128));
    float tongue=smoothstep(.02,-.02,eye); alb=mix(alb,dark,tongue*.8); float b=smoothstep(.30,.16,abs(fract((x-.012)/.0165+.35*sign(cos(uv.x*7.854))*(1.-s))-.5)); alb=mix(alb,vec3(.34),tongue*b*smoothstep(.58,.70,s)*mix(.35,.9,nr)*step(.012,x)*step(x,.108));
    float sm=max(max(SEAM(toe),SEAM(heel)),SEAM(eye*.03)); alb*=1.-.40*sm*nr; if(hi) N=bump(N,(tongue*b-sm*.6)*nr,.0022); rough=.8;
  } else {
    bool boot=fab>180; float cap=x-.112,back=-.020-x,lc=smoothstep(.62,.78,s)*step(.004,x)*step(x,boot?.095:.066),b=smoothstep(.30,.14,abs(fract((x-.006)/.0155)-.5));
    alb*=boot?.80+.24*n+.10*t*nr:.90+.12*n; float sm=max(max(SEAM(cap+.010*s*s),SEAM(back)*step(s,.6)),SEAM((s-.60)*.03)*step(-.01,x)*step(x,.10)); alb*=1.-.45*sm*nr; alb=mix(alb,boot?vec3(.16,.12,.07):alb*.45,lc*b*mix(.4,.9,nr));
    float crease=smoothstep(.5,1.,sin((x-.080)*420.+n*3.))*smoothstep(.030,.012,abs(x-.090))*smoothstep(.1,.6,s); if(hi) N=bump(N,(lc*b-sm*.5+crease*.5)*nr,.0022); rough=boot?.80:.34; spec=boot?.03:.055; }
}
// A face, painted on the bare head of headMesh(). q: metres from its middle line and height above the middle of the head, the same place on every face. The bits come from faceFinish().
void face(vec2 uv,int f1,int f2,int f3,int now,inout vec3 alb,inout float rough,inout float clear,inout vec3 N){
  // The street's own: the whole numbers in uv say who. t1: thick brows, t2: how high they sit, t3: full lips, t4: wide mouth, t5: heavy lids, t6: slant, t7: sockets
  bool town=(f1&128)!=0; vec2 kk=town?floor(uv+.5):vec2(0.); uv-=kk; float kn=kk.x*17.+kk.y*3.7,t1=1.,t2=0.,t3=1.,t4=1.,t5=1.,t6=.0011,t7=1.; if(town){ t1=mix(.55,1.50,h11(kn+.31)); t2=mix(-.0020,.0020,h11(kn+1.73)); t3=mix(.70,1.30,h11(kn+2.9)); t4=mix(.86,1.10,h11(kn+4.1))*((f1&16)!=0?.92:1.); t5=mix(.66,.92,h11(kn+5.7)); t6=mix(-.0014,.0024,h11(kn+7.3)); t7=.50; }
  vec2 q=vec2(abs(uv.x),uv.y); float side=uv.x<0.?-1.:1.,w=clamp(fwidth(uv.y)+fwidth(q.x),.0003,.02)*.6,x=q.x,y=q.y,nr=1.-smoothstep(.0012,.006,w); int beard=(f1>>1)&7,age=(f1>>5)&3,scalp=(f2>>6)&3; bool fem=(f1&16)!=0;
  float seed=h11(float(f2*7+f3)+.5),v=float(f2&15)/15.; int tn=(f2>>4)&3; vec3 hair=pow(v*(tn==0?vec3(1.,.97,.93):tn==1?vec3(1.,.70,.48):tn==2?vec3(1.,.52,.28):vec3(1.,.80,.52)),vec3(2.2)),sk=alb; float light=smoothstep(.10,.45,sk.g);
  #define BLOB(cx,cy,rx,ry) exp(-dot((q-vec2(cx,cy))/vec2(rx,ry),(q-vec2(cx,cy))/vec2(rx,ry)))
  float n1=ns(uv*4.3+seed*3.),n2=ns(uv*17.+seed),n3=texture(uNoise,uv*21.).b; vec3 red=sk*mix(vec3(.96,.74,.70),vec3(1.10,.66,.60),light),deep=sk*vec3(.60,.46,.42);
  alb=sk*(.90+.13*n1+.09*n2);
  float fl=.50*BLOB(.043,-.022,.020,.017)+.40*BLOB(0.,-.033,.013,.012)+.22*BLOB(0.,-.105,.018,.012); alb=mix(alb,red,clamp(fl*(.55+.9*n1),0.,1.)*(fem?.9:.75));
  if((f3&4)!=0&&nr>0.) alb=mix(alb,sk*vec3(.62,.44,.34),smoothstep(.62,.80,ns(uv*31.+.2))*smoothstep(.10,.6,BLOB(.026,-.012,.034,.020))*.26*nr);      // freckles
  if(!fem) alb=mix(alb,mix(sk,hair+.04,.35)*vec3(.92,.97,1.02),.16*smoothstep(-.040,-.060,y)*smoothstep(.10,.06,x));      // a shaven chin is a shade cooler
  // hollows the light does not find: sockets, beside the nose, under it and under the lip
  float old=float(age); alb=mix(alb,deep,clamp(t7*(fem?.16:.32)*BLOB(.0195,.0185,.008,.010)+t7*(fem?.10:.17)*BLOB(.033,.0225,.019,.006)+(.13+.07*old)*BLOB(.028,.0010,.013,.0048)+(fem?.20:.40)*BLOB(.0205,-.0365,.0022,.0065)+.32*BLOB(0.,-.0470,.013,.0035)+.22*BLOB(0.,-.0850,.014,.0045),0.,.8));
  float H=0.; float fold=x-mix(.0205,.0320,clamp((-.036-y)/.028,0.,1.)); alb=mix(alb,deep,((fem?.03:.09)+.13*old)*exp(-fold*fold/.0000045)*smoothstep(-.033,-.040,y)*smoothstep(-.070,-.060,y)); H-=(.0003+.0006*old)*exp(-fold*fold/.0000060)*smoothstep(-.033,-.040,y)*smoothstep(-.070,-.060,y);
  if(age>1){ float l=sin(y*620.+sin(x*70.+seed*9.)*1.3); float fr=(old-1.)*smoothstep(.25,1.,l)*smoothstep(.046,.055,y)*smoothstep(.082,.074,y)*smoothstep(.045,.030,x)*nr; fr*=.35+1.1*n1; alb*=1.-.07*fr; H-=.00034*fr; alb*=1.-.10*(old-1.)*smoothstep(.5,1.,sin((y-.012)*900.+(x-.05)*300.*sign(y-.012)))*BLOB(.054,.012,.006,.010)*nr; }
  alb=mix(alb,deep*.25,smoothstep(.75,.35,length((q-vec2(.0078,-.0432))/vec2(.0046,.0021)))*.85);                          // nostrils
  // mouth
  float mx=x/(.0250*t4),my=-.0660+(fem?.0024:.0017)*mx*mx+(seed-.5)*.0016*mx*mx,m1=sqrt(max(1.-mx*mx,0.)),up=my+((fem?.0080:.0070)+.0010*exp(-sq((x-.0045)/.003))-.0010*exp(-x*x/.000004))*t3*pow(m1,1.25),ta=now<255?float((now>>2)&3)/3.*smoothstep(.30,.62,ns(vec2(uTime*.55,seed*9.)))*(.35+.65*abs(sin(uTime*11.+3.*sin(uTime*3.7)))):0.,gap=ta*.0085*pow(m1,1.6),lo=my-gap-(fem?.0108:.0095)*t3*pow(m1,1.1); int mk=(f3>>4)&3;
  float lip=smoothstep(-w-.0006,w+.0006,min(up-y,y-lo))*step(x,.0250*t4); vec3 lc=sk*mix(vec3(.80,.56,.55),vec3(.90,.54,.52),light); if(mk==3) lc=mix(lc,vec3(.36,.045,.055),.62); else if(mk==2) lc=mix(lc,vec3(.45,.13,.14),.45); else if(fem) lc=mix(lc,sk*vec3(1.,.50,.50),.35); if(!fem) lc=mix(lc,sk,.35);
  lc*=(y>my?.80:1.02)*(.90+.2*ns(vec2(uv.x*60.,uv.y*6.))); alb=mix(alb,lc,lip*.92); rough=mix(rough,.40,lip); alb=mix(alb,deep*.30,exp(-sq((y-my)/(.0009+w*.7)))*smoothstep(1.08,.92,mx)*mix(.75,.45,smoothstep(.001,.005,w)));
  if(gap>.0003){ float in_=smoothstep(-w*.6,w*.6,min(my-y,y-my+gap)); alb=mix(alb,mix(vec3(.030,.010,.009),vec3(.36,.34,.30),smoothstep(-.0005,.0005,y-my+.0032)*smoothstep(.75,.5,mx)),in_); }      // he speaks: the upper teeth, the dark below
  H+=.0008*lip*m1-.0013*exp(-sq((y-my)/.0011))*smoothstep(1.12,.9,mx)-.0009*exp(-sq((mx-1.06)/.10)-sq((y-my)/.0024));      // full lips, the line between them, dimpled corners
  // beard, over the skin but round the lips
  if(beard>0){ float hole=smoothstep(1.12,.92,length((q-vec2(0.,-.0680))/vec2(.0255,.0125))),top=x<.034?-.0475:mix(-.050,.004,smoothstep(.034,.078,x)),j=(ns(vec2(uv.x*23.,uv.y*7.))-.5)*(town?.021:.012),full=smoothstep(top+.004,top-.007,y+j)*(1.-hole)*smoothstep(.112,.096,x),goat=smoothstep(.034,.026,x+j)*smoothstep(-.0445,-.0500,y)*(1.-hole);
    float g=texture(uNoise,vec2(uv.x*9.+uv.y*2.,uv.y*2.6)).b,k=beard==2?full*.97:beard==1?goat*.95:full*(.30+.25*n3); alb=mix(alb,(beard==3?mix(sk*.5,hair,.6):hair*mix(1.,.55+.95*g,nr)+.006),k); rough=mix(rough,.8,k); if(hi&&beard<3) N=bump(N,g*k*nr,.0016); }
  // brows: short hairs that lean outwards
  float bt=(x-.0105)/.0415,bc=(fem?mix(.0352,.0406,smoothstep(0.,.66,bt))-.0058*smoothstep(.55,1.10,bt):mix(.0338,.0405,smoothstep(0.,.62,bt))-.0066*smoothstep(.62,1.05,bt))+t2,bh=(fem?.0025:.0037)*t1*(1.15-.75*bt)*smoothstep(-.02,.10,bt)*smoothstep(1.04,.85,bt); if(bt>-.05&&bt<1.08){ float s=ns(vec2(uv.x*42.-(y-bc)*side*30.,uv.y*13.)),k=smoothstep(bh+w+.0008,bh*.35,abs(y-bc))*step(.0002,bh); alb=mix(alb,hair*.75+.004,k*mix(.72,mix(.45,1.,s),nr)*(tn==3?.62:.88)*(fem?.85:1.)); }
  // eyes. Their lids are the surface of the head, the ball shows through an opening in it
  float bl=fract(uTime*(.21+.10*seed)+seed*17.),open=1.-smoothstep(.0,.010,bl)*smoothstep(.034,.018,bl); vec2 gz=(vec2(h11(floor(uTime*.7+seed*50.)+seed),h11(floor(uTime*.7+seed*50.)+seed+7.))-.5)*vec2(.0036,.0014); if(now<255) gz=vec2((float(now>>4)/7.-1.)*.0056,(float(now&3)-1.)*.0011);
  float e=(x-.0315)/.0158,ey=y-.0128-t6*e,a1=max(1.-e*e,0.),lu=(fem?.0065:.0047)*t5*mix(.88,1.08,fract(seed*5.))*pow(a1,.62)*(1.+.12*e*(-1.))*open-.0036*(1.-open)*a1,ll=-(fem?.0047:.0042)*pow(a1,.80),in_=smoothstep(-w*.6,w*.6,min(lu-ey,ey-ll))*step(abs(e),1.);
  alb=mix(alb,deep,.30*exp(-sq((ey-lu-.0040)/.0011))*a1*nr);                                        // the crease above
  if(fem&&mk>1) alb=mix(alb,sk*vec3(.50,.36,.34),.45*smoothstep(.0055,.0,ey-lu)*step(lu,ey)*a1);
  if(in_>0.){ vec2 d=vec2(x-.0315-side*gz.x,ey-.0004-gz.y); float r=length(d),R=.0060; vec3 ball=vec3(.34,.32,.31)*(town?.80:1.)*(1.-.35*e*e); ball=mix(ball,vec3(.42,.20,.17),smoothstep(-.80,-.97,e)); int ir=f3&3; vec3 ic=ir==0?vec3(.060,.028,.013):ir==1?vec3(.135,.085,.035):ir==2?vec3(.105,.170,.240):vec3(.100,.150,.090);
    ic*=.65+.8*ns(vec2(atan(d.y,abs(d.x)<1e-7?1e-7:d.x)*1.3,r*20.)); ic*=1.-.65*smoothstep(R*.72,R,r); ic=mix(ic,vec3(.004),smoothstep(.0026+w*.5,.0021-w*.3,r)); ball=mix(ball,ic,smoothstep(R+w*.6,R-w*.6,r)); ball*=1.-.66*smoothstep(.0036,.0,lu-ey); ball+=vec3(.40)*smoothstep(.0011+w*.5,.0005,length(d-vec2(-.0016*side,.0019)))*nr;
    alb=mix(alb,ball,in_); rough=mix(rough,.35,in_); clear=.55*in_*nr; }
  H+=.0012*(1.-in_)*exp(-sq(max(ey-lu,0.)/.0032))*step(ll,ey)*a1+.0006*exp(-sq((ey-ll+.0014)/.0013))*a1-.0011*exp(-sq((ey-lu-.0042)/.0011))*a1;      // lids are thicker than paint, with a crease above
  float lash=exp(-sq((ey-lu)/((fem?.00085:.0006)+w*.55)))*smoothstep(1.04,.9,abs(e)); alb=mix(alb,vec3(.010,.008,.007)+hair*.25,lash*(fem?.92:.66)*mix(1.,.6,smoothstep(.001,.004,w))); alb=mix(alb,deep*.7,.42*exp(-sq((ey-ll)/(.0006+w*.5)))*step(abs(e),1.));
  // where the hair begins: short, thin hairs under the edge of what is modelled
  float hl=mix(.0835,.040,smoothstep(.034,.0655,x)); hl=mix(hl,-.018,smoothstep(.0655,.0725,x)); if(x>.084) hl=mix(.030,-.066,smoothstep(.090,.150,x)); if(fem&&x<.084) hl+=.002; float sj=(ns(vec2(uv.x*37.,uv.y*5.))-.5)*.013,km=smoothstep(-.0035,.0060,y-hl+sj);
  if(scalp==3) km=0.;
  if(scalp==2) km*=smoothstep(.074,.060,y+sj)*smoothstep(.062,.070,x+sj*.4)+.10*smoothstep(.06,.09,y); if(scalp==1) km*=.52+.22*n3; alb=mix(alb,hair*(.75+.4*n3)+.004,km*(scalp==1?1.:.93)); rough=mix(rough,.7,km);
  rough=mix(rough,.44,.6*max(BLOB(0.,-.026,.010,.016),BLOB(0.,.058,.034,.016))*(1.-km)); if(hi) N=bump(N,(n3+n2*.7)*nr*.00022+H*mix(1.,.0,smoothstep(.0012,.005,w)),1.);
}
#endif
//PERSON<
#if defined(P_BODY)
// The people of bodies.h: what their maps say, and what is painted on the spot. kind: 0 head, 1 other skin, 2 eyes, 3 teeth, 4 shoes, from 8 on a layer of uBody: clothes, from 128 on hair.
uniform sampler2DArray uFaceT,uBody; uniform float uMetre[64]; uniform int uLash;
#ifdef ROCKET_CAST
uniform sampler2DArray uCast;
#endif
vec3 relief(vec2 r,vec2 uv,vec3 N){ vec3 px=dFdx(vE),py=dFdy(vE); vec2 a=dFdx(uv),b=dFdy(uv); float d=a.x*b.y-a.y*b.x; if(abs(d)<1e-14) return N; vec3 T=(px*b.y-py*a.y)*sign(d),B=(py*a.x-px*b.x)*sign(d); T-=N*dot(N,T); B-=N*dot(N,B); return normalize(N*sqrt(max(1.-dot(r,r),.04))+T/max(length(T),1e-9)*r.x+B/max(length(B),1e-9)*r.y); }
vec3 hairCol(int b){ float v=float(b&15)/15.; v*=v; int t=(b>>4)&3; return v*(t==0?vec3(1.,.96,.91):t==1?vec3(1.,.665,.50):t==2?vec3(1.,.45,.30):vec3(1.,.80,.57))*.60; }
void person(vec2 uv,int kind,int a,int b,float zone,inout vec3 alb,inout float rough,inout float spec,inout float wrap,inout float clear,inout vec3 N,inout vec3 hairT,out float cover){
  cover=1.; float fw_=max(length(dFdx(uv)),length(dFdy(uv)));
#ifdef ROCKET_CAST
  if(kind>=5 && kind<=7){                         // scripted adult comparison, see rocket_cast.h
    vec4 t=texture(uCast,vec3(uv,float(b)));
    if(kind==7){ cover=smoothstep(.10,.67,t.a); if(cover<.02) GONE; if(dot(N,vE)>0.) N=-N; }
    // The colour maps already contain warm light. Ease it off the skin before adding the sun.
    float warm=smoothstep(.02,.13,t.r-t.b)*smoothstep(.0,.07,t.g-t.b);
    alb=desat(t.rgb,.80-.21*warm)*(.94-.30*pow(dot(t.rgb,vec3(.33)),1.5));
    alb*=mix(vec3(1.),vec3(.91,.945,1.),warm);
    // The vertex colour's fourth byte marks the eyes and the inside of the mouth.
    alb*=1.-.46*zone*(1.-warm)*smoothstep(.05,.32,lum(t.rgb));
    // A bright spot on the dark crown reads as a solid shell across the hair cards.
    float skin=kind==6?smoothstep(.012,.075,lum(t.rgb)):0.;
    rough=mix(.91,.60,skin); spec=mix(.009,.022,skin); wrap=mix(.12,.20,skin);
    return;
  }
#endif
  if(kind<2){
    // Keep the response monotone into the shadows, including the baked shade of the lids.
    float l=smoothstep(.03,.40,alb.g);
    alb=desat(alb,mix(.50,.74,l))*(.314+.108/(.052+alb.g));
    wrap=.35; rough=.58; spec=.022;
    float w=length(fwidth(vE)),nr=1.-smoothstep(.00065,.003,w),age=float((a>>4)&3)/3.;
    // One grain of uNoise is 1/512 of a tile. Give the pores about a third of a millimetre.
    vec2 su=uv*(kind==0?vec2(1.,.66):vec2(5.,5.))+vec2(.13,.37)*float(a+3*b);
    float live=kind==0?smoothstep(.15,.42,uv.y):1.;
    float flow=ns(su*2.7),mottle=ns(su*4.6);
    float grain=texture(uNoise,su*.79).b, pore=texture(uNoise,su*2.04+.31).b;
    float fleck=smoothstep(.62,.91,grain)*smoothstep(.44,.71,mottle);
    float detail=((pore-.5)*.126+(grain-.5)*.127)*live;
    alb*=1.+(flow-.5)*.085*live+(detail-.084*fleck*live)*nr;
    alb*=mix(vec3(1.),vec3(1.012,.97,.96),smoothstep(.38,.76,mottle)*nr*live);
    if(kind==0){
      vec4 f=texture(uFaceT,vec3(uv,0.)),h=texture(uFaceT,vec3(uv,1.));
      int by=a&3,bd=(a>>2)&3,mk=b>>6;
      bool fem=(a&128)!=0;
      if(!fem){ bd+=mk*4; mk=0; }
      float layer=fem?3.:2.;
      vec4 skin=texture(uFaceT,vec3(uv,layer));
      if(age>.34) skin=mix(skin,texture(uFaceT,vec3(uv,layer+2.)),smoothstep(.34,1.,age));
      skin-=.5;
      alb*=clamp(1.+skin.rgb*1.08,.61,1.22);
      alb*=mix(vec3(1.),vec3(1.032,.912,.895),f.g*(.45+.30*mottle));
      float centre=1.-smoothstep(.035,.125,abs(uv.x-.5));
      rough-=.11*centre*smoothstep(.44,.64,uv.y);
      if((a&64)!=0) alb*=1.-.44*smoothstep(.64,.78,texture(uNoise,su*.46).b)*smoothstep(.12,.72,f.g);
      int shade=int(zone*255.+.5);
      float rose=float(shade&63)/63.;
      vec3 lip=alb*mix(vec3(.88,.79,.72),vec3(1.,.71,.69),rose);
      lip*=mix(vec3(1.),vec3(.94,.95,.96),l);
      if(mk>0){
        vec3 tint=mk==1?vec3(.235,.091,.079):mk==2?vec3(.184,.041,.042):vec3(.154,.057,.065);
        lip=mix(lip,tint,mk==1?.33:.58);
      }
      alb=mix(alb,lip,f.r); rough=mix(rough,mk>0?.39:.50,f.r);
      vec3 hc=max(vec3(.008,.006,.005),pow(hairCol(b),vec3(2.2)));
      float br=by==0?h.r:by==1?h.g:h.b;
      float brow=1.-exp(-br*(fem?1.76:2.48));
      alb=mix(alb,min(hc,vec3(.107,.080,.067))*mix(.48,.94,grain),brow);
      // Blend a cool beard shadow out into separate shafts.
      float beard=f.b;
      if(bd==2) beard*=(1.-smoothstep(.085,.14,abs(uv.x-.5)))*smoothstep(.24,.29,uv.y);
      // The mouth UVs move with the lips, even on a face with a long chin.
      if(bd>=4){
        float x=abs(uv.x-.5),y=uv.y+(mottle-.5)*.008;
        float cheek=smoothstep(.059,.171,x);
        float side=smoothstep(.137,.17,x);
        float stache=smoothstep(.448,.469,y+.016*smoothstep(.025,.06,x))*(1.-smoothstep(.051,.068,x));
        float jaw=1.-smoothstep(.355,.381,y-.079*cheek);
        float shadow=beard;
        if(bd==4||bd==5){
          beard=max(beard,.76*(1.-smoothstep(.478,.50,y+.019*smoothstep(.023,.064,x)))*(1.-smoothstep(.1,.57,f.r)));
          beard*=stache;
          if(bd==5) alb=mix(alb,hc,shadow*(.10+.36*smoothstep(.42,.74,grain)*nr));
        }
        if(bd==6) beard*=max(jaw,side);
        if(bd==7) beard*=max(stache,max(side,1.-smoothstep(.411,.433,y-.027*cheek)));
        if(bd==8) beard*=(1.-smoothstep(.022,.038,x))*(1.-smoothstep(.396,.42,y));
        if(bd==9) beard*=side*smoothstep(.426,.451,y);
      }
      float shaft=texture(uNoise,vec2(uv.x*1.86+.22*flow*.025,uv.y*.38)).b;
      float roots=smoothstep(.46,.79,grain*.45+shaft*.55)*nr;
      if(!fem&&bd==0) alb*=mix(vec3(1.),vec3(.86,.90,.93),beard*.72);
      if(bd==1){
        alb*=mix(vec3(1.),vec3(.75,.81,.86),beard);
        alb=mix(alb,hc,beard*(.13+roots*.49));
      }
      if(bd>=2){
        float edge=beard*clamp(.90+.13*flow+.29*mottle,0.,1.2);
        float k=mix(edge,smoothstep(.04,.92,edge+(shaft-.5)*.97+(grain-.5)*.32),.69*nr);
        k=clamp(k,0.,1.)*smoothstep(0.,.18,beard);
        vec3 hair=desat(hc,.82)*mix(.48,.74,smoothstep(.6,.82,hairCol(b).b/(hairCol(b).r+.001)));
        alb=mix(alb,hair*(.39+1.38*shaft)+.002,k*(.92+.08*grain));
        rough=mix(rough,.79,k);
        detail+=k*(shaft-.5)*1.3;
      }
      int cut=shade>>6;
      float sc=h.a;
      if(cut==1) sc=0.;
      if(cut==2){
        // Short hairs pick up more of the skin tone at the temples.
        float top=smoothstep(.59,.90,uv.y);
        float root=textureLod(uFaceT,vec3(uv,1.),4.).a;
        float buzz=smoothstep(.49,.74,.67*pore+.33*shaft);
        sc=mix(sc,root,.66)*(.17+.83*top)*(.13+.67*buzz+.08*mottle);
        hc=min(mix(hc,vec3(lum(hc)),.57),alb*.61);
        detail+=sc*(pore-.5)*.89;
      }
      if(cut==0){
        float side=abs(fract(uv.x)-.5);
        float edge=.765+.125*smoothstep(.23,.45,side)+.029*(flow-.5);
        sc*=smoothstep(.123,.27,side)*(1.-smoothstep(edge-.046,edge+.063,uv.y))*(.41+.57*shaft);
        hc=min(mix(hc,vec3(lum(hc)),.32),alb*.68);
      }
      if(hi && cut==3 && uv.y>.64){
        float strand=texture(uNoise,vec2(uv.x*2.7+.13*uv.y,uv.y*.14)).b;
        float fringe=textureLod(uFaceT,vec3(uv+vec2(0.,.007+.014*strand),1.),2.).a;
        sc=max(sc,fringe*(.05+.69*strand)*nr*smoothstep(.64,.75,uv.y));
      }
      alb=mix(alb,hc*(.27+.66*shaft)+alb*.012,clamp(sc,0.,.992)); rough=mix(rough,.72,sc);
      float line=f.a*(age*age*.85+.085);
      alb*=1.-.32*line;
      if(age>.6){
        float spot=texture(uNoise,su*.175).b;
        float face=smoothstep(.34,.51,uv.y)*(1.-smoothstep(.79,.90,uv.y));
        alb*=mix(vec3(1.),vec3(.91,.86,.83),.65*age*face*smoothstep(.55,.96,spot));
      }
      if(hi){
        float crease=ns(uv*vec2(23.,4.))-.5;
        N=bump(N,(detail*.00020+skin.a*.00025+crease*f.r*.00015)*nr-line*.00049,1.);
      }
    } else {
      int ink=a&15;
      if(ink>0 && ink<=4){
        // The inside seam is in the angle, never across a triangle.
        float y=uv.y, t=(y-.875)/.230;
        if(t>0. && t<1.){
          vec2 r=vec2(uv.x-.5-(.068-.207*(y-.875)+.013*smoothstep(.99,1.11,y)),
                      zone*.2+.13-(.260-.168*(y-.875)));
          float u=.538+atan(r.x,r.y)*.159155;
          vec4 print_=textureLod(uBody,vec3(u,t,float(b)),log2(max(1.,w*1680.)));
          float dye=print_[ink-1]*(.93+.13*(grain-.5));
          vec3 black=vec3(.074,.131,.184)*alb+vec3(.002,.004,.005);
          alb=mix(alb,black,dye);
        }
        zone=.68*(1.-smoothstep(.012,.070,abs(y-1.104)))+.37*(1.-smoothstep(.764,.815,y));
      }
      alb*=mix(vec3(1.),vec3(.97,.81,.76),zone*(.65+.35*mottle));
      rough+=.08*zone;
      if(hi) N=bump(N,detail*nr,.00022+.00011*age);
    }
  }
  else if(kind==2){                                // eyes: white, iris, pupil, and a wet front over all
    vec2 p=(uv-vec2(.5,.485))*2.;
    float r=length(p),q=atan(p.y,p.x);
    const float I=.407;
    vec3 ir=a==0?vec3(.081,.037,.017):a==1?vec3(.134,.092,.043):a==2?vec3(.082,.121,.147):vec3(.094,.119,.076);
    float fb=ns(vec2(q*3.2,r*1.1))*.6+ns(vec2(q*9.,r*2.))*.4;
    // The shadow of the top lid stays put while the iris moves.
    float lid=smoothstep(.405,.636,zone),corner=smoothstep(.41,.91,abs(p.x));
    vec3 wh=mix(vec3(.35,.33,.309),vec3(.16,.093,.084),corner);
    vec3 ic=ir*(.42+1.26*fb)*mix(1.46,.71,smoothstep(.18,.40,r));
    ic=mix(ic,ir*.21,smoothstep(I*.78,I,r));
    ic=mix(vec3(.003),ic,smoothstep(.166,.197,r));
    float edge=min(.15,.55*fw_+.017);
    alb=mix(ic,wh,smoothstep(I-edge,I+edge,r))*vC.rgb*(1.02-.62*lid);
    float spot=length((p-vec2(-.102,.074))*vec2(.82,1.2));
    float sky=smoothstep(.02,.18,p.y)*(1.-smoothstep(.2,.39,r));
    alb+=vec3(.48,.53,.59)*((1.-smoothstep(.009,.074,spot))*(1.-smoothstep(.03,.10,fw_))+.069*sky);
    rough=.32; spec=.018; clear=.13; wrap=.22; }
  else if(kind==3){ alb=vec3(.32,.283,.26)*vC.rgb; rough=.57; spec=.016; }
  else if(kind==4 && a==5){                     // a curved, tinted lens catches the sky above the horizon
    float sky=smoothstep(-.07,.16,reflect(normalize(vE),N).y);
    alb=alb*(1.-.42*sky)+vec3(.050,.068,.082)*sky;
    spec=.067+.08*sky; clear=.62; rough=.16;
  }
  else if(kind==4 && a==4){                     // black shell buttons
    rough=.37; spec=.045; clear=.17;
  }
  else if(kind==4 && a==2){                     // polished brass
    rough=.27; spec=.24; clear=.48;
    alb*=.82+.34*smoothstep(.24,.70,dot(N,normalize(-vE)));
  }
  else if(kind==4){
    // In mm from the ankle, and above the top of the sole.
    vec2 q=uv*200.-vec2(90.,80.);
    float x=q.x,z=abs(q.y),h=zone*255.-32.,w=length(fwidth(vE))*1000.;
    float fine=1.-smoothstep(.8,3.2,w),grain=texture(uNoise,uv*.75).b-.5;
    bool sport=a==0||a==6||a==7,boot=a==3||a==8;
    bool track=a==6, highTop=a==7, elastic=a==8;
    rough=sport?.84:elastic?.44:boot?.66:.40; spec=.034; wrap=.08;
    alb*=1.+grain*(boot?.34:.18)*fine;
    if(h>150.){                                      // socks, laces and lining
      if(h<175.){
        float rib=abs(fract(uv.x*64.)-.5)*2.;
        alb*=1.-.24*rib*fine-.14*(1.-smoothstep(.002,.006,abs(uv.y-.833)));
        rough=.96;
      } else if(h>195.) alb*=boot?.21:.64;
      else rough=.87;
    } else if(h<.3){
      float tread=step(h,sport?-17.:boot?-20.:-10.);
      float lug=fract((x-.44*z)/(boot?14.:9.));
      vec3 rubber=sport?vec3(.52,.50,.46):boot?vec3(.045,.036,.027):vec3(.019,.016,.015);
      if(track){
        float arch=1.-smoothstep(6.,39.,abs(x-31.));
        rubber=mix(rubber,vec3(.041,.038,.036),1.-smoothstep(-16.,-13.,h+8.*arch+9.*(1.-smoothstep(-30.,55.,x))));
        rubber*=1.-.19*smoothstep(-12.,-8.,h);
      }
      if(highTop) rubber*=1.-.73*(1.-smoothstep(.58,1.58,abs(h+6.)));
      alb=rubber*(1.-.24*(1.-smoothstep(0.,2.,abs(h+4.)))-.30*tread);
      alb*=1.-.52*tread*fine*(1.-smoothstep(.05,.14,abs(lug-.5)));
      if(hi) N=bump(N,fine*tread*abs(lug-.5),.0021);
      rough=.78;
    } else {
      float cap=x+.009*z*z-(boot?131.:sport?141.:137.);
      float heel=x+34.-h*.33;
      float quarter=x+.49*h-97.+z*.21;
      float tongue=max(z-(a==1?14.:17.),max(44.-x,x-(a==1?97.:120.)));
      float facing=max(z-(a==1?22.:26.),max(39.-x,x-(a==1?102.:125.)));
      float line=min(min(abs(cap),abs(heel)),min(abs(quarter),abs(facing)));
      float seam=1.-smoothstep(.3,.98+.36*w,line);
      float thread=(1.-smoothstep(.2,.82,abs(line-2.2)))*step(.23,fract((x+z+h)*.23));
      float welt=1.-smoothstep(0.,3.,h);
      float vamp=1.-smoothstep(-1.,1.,tongue);
      float trim=1.-smoothstep(-1.,1.,facing);
      if(elastic){
        float panel=length(vec2(x*.78,max(76.-h,0.)))-23.;
        seam=1.-smoothstep(.54,1.68+w*.33,abs(panel));
        thread=(1.-smoothstep(0.,1.,abs(panel-3.)))*step(.28,fract((x+h)*.2));
        alb=mix(alb,vec3(.021,.017,.016)*(.88+.23*fine*sin(3.7*x)),1.-smoothstep(-1.,1.,panel));
        vamp=trim=0.;
        clear=.11;
      }
      if(track){
        float panel=h-16.-.21*(x-12.)+14.*smoothstep(57.,99.,x);
        float light=smoothstep(.0,2.,panel)*smoothstep(-42.,-16.,x)*(1.-smoothstep(67.,104.,x));
        light=max(light,(1.-smoothstep(-3.,0.,heel))*.79);
        alb=mix(alb,mix(vec3(.49,.48,.435),vec3(.083,.101,.13),smoothstep(.13,.32,lum(alb))),light*.86);
        seam=max(seam,(1.-smoothstep(.0,1.13+.47*w,abs(panel)))*step(-38.,x)*step(x,99.));
      }
      if(highTop){
        float border=abs(h-75.-.22*x);
        seam=max(seam,1.-smoothstep(.35,1.25+.36*w,border));
        alb=mix(alb,vec3(.62,.58,.51),smoothstep(-1.,1.,cap));
        alb*=1.-.53*smoothstep(78.,89.,h-.22*x);
      }
      float stepX=boot||highTop?10.8:a==1?14.:13.;
      float holes=step(x,a==1?95.:118.)*step(46.,x);
      vec2 d=vec2((fract((x-50.)/stepX+.5)-.5)*stepX,z-(a==1?17.:20.));
      float eyelet=(1.-smoothstep(2.1,3.1,length(d)))*trim*fine*holes;
      if(highTop) eyelet=max(eyelet,(1.-smoothstep(3.,4.,length(d)))*trim*holes);
      if(!elastic) alb*=mix(1.,sport?.79:.86,step(0.,cap)+step(heel,0.));
      alb*=1.-.36*welt-.28*vamp-.13*trim;
      alb*=1.-.41*seam*(1.-smoothstep(1.,5.,w));
      alb+=(alb*.18+vec3(sport?.044:.021))*thread*fine;
      alb=mix(alb,vec3(.17,.15,.13)*smoothstep(.94,1.64,length(d)),eyelet);
      if(sport && !highTop){
        float mesh=length(fract(vec2(x+h,z+h*.36)*.29)-.5);
        alb*=1.-.32*fine*(1.-smoothstep(.13,.33,mesh))*(1.-trim)*step(cap,0.);
      } else if(!boot) clear=.12;
      if(hi) N=bump(N,fine*(thread*.23-seam-vamp*.8+eyelet+grain*.12),.0011);
    }
  }
  else if(kind<128){                               // clothes. a: cloth | pattern << 4, b: how much it has seen
    vec4 t=texture(uBody,vec3(uv,float(kind-8))); vec2 r=t.xy*2.-1.; int f=a&15,p=a>>4; float M=(f==7||(f>=9&&f!=12))?1.:uMetre[kind-8]; vec2 m=uv*M; float w=max(length(dFdx(m)),length(dFdy(m))),nr=1.-smoothstep(.0008,.0035,w),md=1.-smoothstep(.003,.012,w),old=float(b&15)/15.;
    if(dot(N,normalize(vE))>.12) N=-N;                 // the inner side, seen where cloth folds under a raised arm
    // A deep crease in the map cannot turn the sleeve inside out.
    if(f==12) r=vec2(0.);
    r*=min(f==3||f==5?1.15:1.05,.54/max(.001,length(r)));
    N=relief(r,uv,N); float ao=mix(.52,1.,smoothstep(.25,.95,t.z)); float n1=ns(m*1.3),n2=ns(m*5.1),g=texture(uNoise,m*3.1).b;
    int printStyle=p+((b&128)!=0?32:16);
    if(p==4||p==11) checks(vec2(m.x,.72*zone+.78),printStyle,max(.72*fwidth(zone),.0002),alb);
    else if(p>0) checks(m,printStyle,max(w,.0002),alb);
    wrap=.14; spec=.028; rough=.93; alb*=.92+.16*n1;
    if(f==1){ float ed=clamp((t.z-.70)*1.6,0.,1.)*smoothstep(.40,.70,n2),fade=smoothstep(.45,.75,ns(m*vec2(.9,.55)+.3)); alb=mix(alb,alb*1.7+.014,.35*fade+.35*ed*old); float tw=abs(fract((m.x+m.y*.6)*640.)-.5)*2.; alb*=1.+(tw-.5)*.34*nr; alb*=.90+.22*texture(uNoise,m*vec2(23.,3.)).b; alb*=.97+.10*g; }
    else if(f==2){ alb*=1.+(texture(uNoise,m*17.).b-.5)*.38*md; if(hi) N=bump(N,texture(uNoise,m*21.).b*md,.0007); rough=.97; }
    else if(f==3){ rough=.46; spec=.036; wrap=.08; if(hi) N=bump(N,ns(m*vec2(11.,8.))*md,.0009); }
    else if(f==4){ vec2 q=vec2(m.x/.0046,m.y/.0062); q.y+=abs(fract(q.x)-.5)*.9; float k=(1.-abs(fract(q.x)-.5)*2.)*(1.-abs(fract(q.y)-.5)*1.2),v=1.-smoothstep(.0008,.0030,w); alb*=mix(1.,.66+.60*k,v); if(hi) N=bump(N,k*v,.0011); rough=.97; }
    else if(f==5){ rough=.59; spec=.031; clear=.034; float c=texture(uNoise,m*3.).b; alb*=.89+.22*c; if(hi) N=bump(N,c*nr,.00017); }
    else if(f==7){                                // reflective tape on mesh
      float side=abs(uv.x-.5),y=uv.y+.75;
      float aa=max(.00035,w*.64),front=smoothstep(.46,.64,zone);
      float opening=mix(1.394,1.265,front)+side*mix(.65,1.65,front);
      float arm=mix(.224,.135,smoothstep(1.152,1.325,y))-.033*smoothstep(1.36,1.46,y);
      float cut=min(min(y-.974,opening-y),arm-side);
      float vest=smoothstep(-aa,aa,cut);
      float piping=1.-smoothstep(.003-aa,.004+aa,abs(cut-.004));
      float edge=min(abs(y-1.050)-.021,max(1.050-y,abs(side-.081)-.019));
      float silver=1.-smoothstep(-aa,aa,edge);
      float border=1.-smoothstep(.002-aa,.003+aa,edge);
      float zip=(1.-smoothstep(.004-aa,.005+aa,side))*front;
      float thread=(1.-smoothstep(.0002,.0011,abs(edge+.002)))*nr;
      float tab=max(abs(side-.081)-.024,abs(y-1.278)-.007);
      float strip=(1.-smoothstep(-aa,aa,tab))*front;
      vec2 mesh=abs(fract(uv/.0035)-.5);
      vec3 cloth=vec3(.244,.077,.026)*(.88+.20*n1+.08*g-.22*nr*(1.-smoothstep(.13,.3,length(mesh))));
      cloth=mix(cloth,vec3(.48,.46,.23),border);
      cloth=mix(cloth,vec3(.31,.31,.30)*(.91+.17*nr*g-.21*thread),silver);
      cloth=mix(cloth,vec3(.072,.065,.055)*(.8+.4*fract(y*190.)*nr),max(zip,strip));
      alb=mix(alb,cloth,vest)*(1.-.25*piping-.27*md*(1.-smoothstep(.002,.012,abs(cut))));
      rough=mix(.88,.48,silver*vest);
      spec=mix(.026,.072,silver*vest);
      if(hi) N=bump(N,md*(piping+vest*(2.6+silver+border*.42-thread*.37+zip+strip)),.0011);
    }
    else if(f==8){
      float card=smoothstep(.33,.405,t.a);
      alb*=1.+.17*nr*(g-.5);
      alb=mix(alb,mix(vec3(.035,.104,.152),vec3(.37,.385,.38),smoothstep(.425,.670,t.a)),card);
    }
    else if(f==9){                                // apron hem and divided pocket
      float z=abs(uv.x-.5),y=uv.y+.50;
      float front=1.-step(.28,zone);
      float pocket=max(z-.124,abs(y-.901)-.075);
      float lip=min(abs(y-1.223),abs(y-.628));
      float line=min(lip,min(abs(pocket+.004),max(pocket,z)));
      float stitch=(1.-smoothstep(.0002,.0014,line))*nr*front;
      float panel=(1.-smoothstep(-.001,.001,pocket))*front;
      alb*=1.-.19*stitch-.056*panel+.24*nr*(g-.5);
      if(hi) N=bump(N,panel*.0017-stitch*.00074,.94);
    }
    else if(f==10){                               // canvas, webbing or oiled leather
      bool backpack=(b&32)!=0,leather=(b&128)!=0;
      float y=m.y+.75,x=abs(m.x-.50);
      float body=1.-step(.30,zone);
      float flap=backpack?0.:body*smoothstep(.891,.903,y);
      float lip=min(abs(y-.903),abs(x-.114));
      float sew=(1.-smoothstep(.0002,.0012,abs(lip-.005)))*nr*step(.30,fract((x+y)*207.));
      float tab=max(abs(y-.931)-.028,x-.013);
      float latch=(1.-smoothstep(.0,.0015,tab))*flap;
      float weave=texture(uNoise,m*vec2(17.,29.)).b-.5;
      alb*=.91+.29*(g-.5)*md+.27*weave*nr+flap*(.18+.56*sew-.42*(1.-smoothstep(.001,.004,lip)))-.26*latch;
      alb+=vec3(.18,.132,.071)*latch*(1.-smoothstep(.003,.005,length(vec2(x,y-.919))));
      rough=leather?.52:.84; spec=leather?.045:.027;
      if(hi) N=bump(N,md*(flap+sew*.31*flap+g*.21+latch*.72+weave*.092),.0013);
    }
    else if(f==11){                               // rows of knit and two bands at the ends
      float tail=step(.30,zone),y=m.y-.228-.12*(m.x-.52);
      vec2 st=mix(m.yx,m,tail)/vec2(.0045,.0057);
      st.y+=abs(fract(st.x)-.5)*.94;
      vec2 yarn=abs(fract(st)-.5)*2.;
      float rib=(1.-yarn.x)*(1.-yarn.y);
      float band=min(abs(y-.038)-.008,abs(y-.059)-.003);
      float woven=tail*(1.-smoothstep(-.001,.001+w,band));
      alb*=1.+(.68*rib-.20)*nr+.29*(g-.5)*md;
      alb=mix(alb,alb*.55+vec3(.062,.055,.041),woven);
      alb*=1.-.18*step(.36,zone);
      rough=.97;
      if(hi) N=bump(N,nr*rib+md*g*.21,.0016);
    }
    else if(f==12){                               // worsted, poplin and the silk knot
      float shirt=smoothstep(.34,.66,t.g),tie=shirt*smoothstep(.37,.63,t.r);
      float twill=abs(fract((m.y-.33*m.x)*59.)-.5);
      alb=mix(alb,vec3(.50,.488,.46),shirt-tie);
      alb*=1.+(g-.5)*.23*md+.18*tie*md*(1.-smoothstep(.035,.124,twill));
      rough=.95-.39*tie;
      spec=.027+.017*tie;
      if(hi) N=bump(N,md*(g*.4+1.5*tie),.001);
    }
    else if(f==13){                               // piping along the outside of the leg or sleeve
      bool sleeve=(b&16)!=0;
      float side=smoothstep(sleeve?.555:.36,sleeve?.652:.431,zone);
      float seam=abs(uv.x-.5),aa=max(.0004,.64*w);
      float tape=side*(1.-smoothstep(.003-aa,.003+aa,abs(seam-.007)));
      if((b&128)==0) tape=0.;
      float cuff=1.-smoothstep(.15,.16,uv.y-(sleeve?.743:0.));
      float rib=abs(fract(uv.x*224.)-.5)*2.;
      alb=mix(alb,lum(alb)<.19?vec3(.43,.42,.396):vec3(.043,.050,.068),tape*(1.-cuff));
      alb*=1.+(rib-.67)*nr*cuff*.36+(g-.5)*md*.21;
      if(hi) N=bump(N,nr*cuff*rib+md*(g*.22+tape*.70),.0012);
      rough=.75;
    }
    else if(f==14){                               // two folds and a flap on the thigh
      float x=abs(uv.x-.5),y=uv.y-.669,aa=max(.00035,w*.55);
      float side=smoothstep(.341,.44,zone);
      float box=max(x-.061,abs(y)-.078);
      float pocket=side*(1.-smoothstep(-aa,aa,box));
      float edge=y-.036-.14*x;
      float flap=pocket*smoothstep(-aa,aa,edge);
      float fold=pocket*(1.-smoothstep(.010,.015,abs(x-.003)));
      float seam=side*(1.-smoothstep(.0004,.0016,abs(box+.004)))*nr;
      float snap=flap*(1.-smoothstep(.004-aa,.005+aa,length(vec2(x-.039,y-.057))));
      float shadow=pocket*(1.-smoothstep(.001,.008,abs(edge)));
      alb*=1.+md*(.17*(g-.5)+.09*flap-.26*shadow-.16*seam+.058*fold-.51*snap);
      if(hi) N=bump(N,md*(pocket*3.+flap*2.+fold+snap*1.6-.44*seam+.23*g),.0013);
    }
    else if(f==15){                               // pressed overlap on the cook's jacket
      float edge=abs(uv.x-.561),y=uv.y+.75;
      float front=smoothstep(.57,.66,zone)*smoothstep(1.19,1.26,y);
      float fold=(1.-smoothstep(.001,.004,edge))*front*md;
      alb*=1.+.12*nr*(g-.5)-.16*fold;
      if(hi) N=bump(N,md*g*.055-fold,.0013);
    }
    else if(f==6){ alb*=1.+(texture(uNoise,m*29.).b-.5)*.22*nr; alb*=.96+.08*g; }
    else { alb*=1.+(texture(uNoise,m*25.).b-.5)*.16*nr; if(hi) N=bump(N,n2*md,.0008); }
    if((b&16)!=0&&(t.a>.80||(p==0&&zone*255.>19.&&zone*255.<21.))){ float k=abs(fract(m.x/.0062)-.5)*2.; alb*=1.-.26*(1.-k)*nr; if(hi) N=bump(N,k*nr,.0013); }
    float mk=t.a>.86||(f==8&&t.a>.32)?0.:t.a;
    if((b&16)!=0&&(f==0||f==4)&&mk>.34) mk=0.;
    if(mk>.05){
      float seam=smoothstep(.05,.22,mk)*(1.-smoothstep(.28,.38,mk));
      bool zip=(b&32)!=0;
      if(zip||mk>.66){
        float tooth=abs(fract(max(m.x,m.y)*240.)-.5)*2.;
        alb=mix(alb,vec3(.075,.075,.08)*(1.+nr*(.6*tooth-.3)),zip?smoothstep(.34,.50,mk):smoothstep(.62,.72,mk));
      } else if(mk>.32 && (b&64)==0){
        float button=smoothstep(.32,.48,mk);
        vec3 shell=lum(vC.rgb)>.10?vec3(.26,.24,.208):vec3(.16,.15,.14);
        alb=mix(alb,shell,button);
        rough=mix(rough,.33,button);
        spec=mix(spec,.054,button);
      }
      // A thread is narrower than the footprint of a texel even on the closest shirt.
      float cotton=1.-smoothstep(.00046,.00145,w);
      alb=mix(alb,f==1?alb*.83+vec3(.009,.008,.007):alb*.89,seam*cotton);
    }
    alb*=ao; }
  else {
    vec4 t=texture(uBody,vec3(uv,float(kind-128)));
    bool lash=kind==128+uLash;
    float strand=lash?.5:t.b;
    float s=clamp(t.r+(strand-.5)*.81,0.,1.);
    cover=clamp((t.g-.42)/max(fwidth(t.g),.08)+.5,0.,1.);
    if(lash) cover*=.31*smoothstep(.51,.82,t.g);
    else {
      float mm=zone*255.;
      if(mm<20.) cover*=smoothstep(.02,.86,mm/15.+(strand-.5)*1.22);
    }
    if(cover<.03) GONE;
    float mn=min(alb.r,min(alb.g,alb.b)),mx=max(alb.r,max(alb.g,alb.b));
    float grey=smoothstep(.70,.85,mn/(mx+1e-4))*smoothstep(.05,.10,mx);
    alb=desat(max(alb,vec3(.009,.007,.006)),.82)*mix(.26+1.14*s*s+.64*s,.36+1.07*s,grey);
    alb*=1.-.24*smoothstep(.073,.30,mx);
    wrap=.15; rough=.74; spec=.010;
    if(!lash && hi){
      // Turn the comb direction from the map into the tangent on this lock.
      float turn=(t.a-.5+.5*float(a))*PI;
      vec2 across=vec2(-sin(turn),cos(turn));
      vec3 axis=dFdx(vE)*dot(dFdy(uv),across)-dFdy(vE)*dot(dFdx(uv),across);
      if(dot(axis,axis)>1.e-22) hairT=normalize(normalize(axis)+N*(strand-.5)*.61);
      N=bump(N,t.r*.00024+strand*.00013,1.);
    }
    if(dot(N,-normalize(vE))<0.) N=-N;
  }
}
#endif
//PERSON>

void main(){
  vec3 Ng=cross(dFdx(vE),dFdy(vE)); { float g2=dot(Ng,Ng); Ng=g2>0.?Ng*inversesqrt(g2):normalize(vN.xyz); } vec3 V=-vE; float dist=length(V); V/=dist; if(dot(Ng,V)<0.) Ng=-Ng;
  vec3 N=normalize(vN.xyz); if(dot(N,Ng)<0.) N=-N;
  int id=vId&255; float par=float((vId>>8)&255)/255.; vec3 alb=vC.rgb; float rough=vC.a, metal=0., em=float((vId>>16)&255)/255.*8.*uGain, alpha=1., spec=.04, clear=0., wrap=0.; float em_=float((vId>>16)&255)/255.; vec3 emi=id==12||(PACK&&id==3)?vec3(0.):alb*em,hairT=vec3(0.); vec2 uv=vUV; vec3 wet=vec3(0.),film=vec3(0.);
  vec2 f2=max(abs(dFdx(uv)),abs(dFdy(uv)))+1e-6, fp=max(abs(dFdx(vP.xz)),abs(dFdy(vP.xz))); float fw=max(f2.x,f2.y), fg=max(fp.x,fp.y);     // pixel footprint in uv and on the ground
  float close=1.-smoothstep(.008,.05,fw),far_=1.;
#ifdef TOWN
  vec2 px_=dFdx(vP.xz),py_=dFdy(vP.xz);      // before any branch: inside one they are undefined
#endif
#if defined(P_BASE)&&defined(TOWN)&&!defined(P_BODY)
  if(id==35){      // mall finishes, under cover. A field of soft pools from the downlights, even when the sky is dark.
    vec2 grid=uv/.61; float up=max(N.y,0.),lit=power(vP.xz)*uArcade.w;
    vec2 d=vP.xz-uArcade.xy,a=vP.xz-uCourts.xy,b=vP.xz-uCourts.zw;
    if(uConcourse.y>0.&&uArcade.w<.9){      // the north anchor keeps its own hours
      vec2 p=vec2(dot(d,uConcourse.zw),dot(d,vec2(-uConcourse.w,uConcourse.z)));
      if(p.x> -20.4&&p.x<103.6&&p.y< -70.4) lit=power(vP.xz);
    }
    float glow=max(exp(-.006*dot(d,d)),exp(-.014*min(dot(a,a),dot(b,b))))*uPal[16].w;
    float height=vP.y-uArcade.z;
    if(uConcourse.y<0.&&height>=-uConcourse.y-.01) height+=uConcourse.y;
    vec3 light=vec3(1.,.966,.925)*(.42+.29*up+.10*N.x-.065*N.z);
    light*=.55+.45*smoothstep(0.,.42,height+up);
    light*=.82+.24*ns(vP.xz*.18+height*.02);
    light*=1.-.21*smoothstep(2.7,4.1,height)*(1.-abs(N.y));
    float shine=0.;
    if(par>.275&&par<.285){      // Cherryhill's narrow fired tiles
      vec2 tile=uv*vec2(4.1,8.2),w=f2*vec2(4.1,8.2);
      tile.x+=.5*mod(floor(tile.y),2.);
      float seam=max(pline(tile.x,.013,w.x),pline(tile.y,.024,w.y));
      alb*=.83+.30*h21(floor(tile))*(1.-smoothstep(.2,.8,w.y))+.18*seam;
      shine=.078*pow(1.-clamp(dot(N,V),0.,1.),3.);
    } else if(par>.1&&par<.6){
      if(par<.14){ grid*=1.32; light*=vec3(.87,1.02,1.19); }
      else if(par<.18){ grid*=.7; light*=vec3(1.45,1.14,.88); }
      else if(par>.23&&par<.27) grid*=1.9;
      else if(par>.42) grid*=1.5;
      float seam=max(pline(grid.x,.005,f2.x/.61),pline(grid.y,.005,f2.y/.61));
      alb*=1.-.33*seam+.055*(h21(floor(grid))-.5)*(1.-smoothstep(.1,.45,fw));
      vec2 g=fract(grid/7.)-.5;
      light*=par<.3 ? .74+.27*exp(-7.*dot(g,g)) : .62+.75*exp(-9.*dot(g,g));
      if(uConcourse.y<0.&&((par>.205&&par<.215)||(par>.37&&par<.39))){
        // Cool daylight below the lanterns, warm pools along the shops.
        vec2 panel=abs(uv-vec2(-29.7,5.4));
        float bay=fract((panel.x+5.)/20.)-.5;
        float skylight=exp(-14.*bay*bay-.021*panel.y*panel.y)*(1.-smoothstep(42.,55.,panel.x));
        float day=max(skylight*uPal[16].w,glow);
        light*=mix(vec3(1.01,.87,.75),vec3(.84,.99,1.28),day);
        light+=vec3(.09,.18,.34)*day*up;
      }
      if(par<.3){
        if(par>.18&&par<.23&&up>.95){
          // The polished concourse picks up long streaks of light. Shops have matte tile or carpet.
          vec3 r=reflect(-V,N);
          vec2 t=fract((vP.xz+4.3*r.xz/max(r.y,.05))/4.27)-.5;
          float along=dot(t,r.xz);
          float smear=max(0.,dot(t,t)-.89*along*along);
          shine=.043*exp(-49.*smear)*(1.-smoothstep(.01,.105,fg))+.125*pow(max(0.,1.-r.y),4.);
          vec2 sky=d+8.*r.xz/max(.1,r.y);
          shine+=glow*.53*exp(-.008*dot(sky,sky));
        }
      } else {
        float d=length(g); light+=vec3(.25,.22,.19)*exp(-34.*d*d)+vec3(4.)*(1.-smoothstep(.024,.031+fw*.2,d));
      }
    } else if(par>.86&&par<.88){
      alb*=1.-.44*pline(uv.y*68.,.24,f2.y*68.);
    } else if(par>.9){
      if(par<.97){
        float row=floor(uv.y/.182);
        vec2 board=vec2(uv.x/1.34+h11(row),uv.y/.182);
        alb*=.80+.30*h21(floor(board))-.23*max(pline(board.x,.002,f2.x),pline(board.y,.009,f2.y/.182));
        light*=vec3(1.29,1.12,.91);
        shine=.135*pow(max(0.,1.-abs(dot(N,V))),3.);
      }
      vec2 wood=uv*vec2(.42,24.);
      alb=mix(alb,vec3(lum(alb)),.23)*(.74+.33*ns(wood)+.18*ns(wood*3.));
    } else if(par>.064&&par<.085){
      // A strip of stock costs two triangles, including the gaps between bottles.
      int packType=par<.074?1:int(vC.a+.5);
      vec2 f=fract(uv);
      float detail=1.-smoothstep(.08,.46,fw);
      float seam=pline(uv.x,.025,f2.x),edge=abs(f.x-.5)*2.;
      float seed=fract(dot(alb,vec3(1.9,3.1,4.7)));
      vec3 cream=vec3(.96,.9,.75);
      vec3 paper=alb;
      if(packType==3){
        float fold=pline(f.y*4.,.068,f2.y*4.);
        paper=mix(paper,vec3(lum(paper)),.52)*(.96-.55*fold-.36*edge*edge);
        if(abs(f.x-.76)<.103) paper=mix(paper,cream,.83);
      } else if(packType==4){
        float stripe=abs(f.y-.41+.09*f.x);
        paper=mix(cream,alb,.92*(1.-smoothstep(.14,.15,stripe)));
        paper*=.96-.46*edge*edge;
        if(stripe<.038&&edge<.61) paper=cream;
      } else if(packType==5){
        paper=mix(alb,vec3(.48,.51,.53),.52)*(.67+.47*f.y);
        if(f.y>.91) paper=vec3(.095);
        if(abs(f.y-.57)<.14&&edge<.56) paper=cream;
      } else {
        float band=abs(f.y-.64-.16*(seed-.46)-.12*(f.x-.5));
        vec3 accent=mix(vec3(.78,.21,.06),vec3(.95,.78,.28),seed);
        float illustration=length((f-vec2(.42+.16*seed,.28))*vec2(1.,1.28));
        if(seed>.66) paper=mix(paper,cream,.73*step(f.y,.48+.31*f.x));
        if(seed<.36) paper*=.65+.35*step(.5,f.y);
        paper=mix(paper,accent,.81*(1.-smoothstep(.21,.24,illustration)));
        paper=mix(paper,cream,.88*(1.-smoothstep(.092,.103,band)));
        paper*=1.-.8*step(edge,.66)*step(band,.052)*step(.25,fract((9.+floor(seed*7.))*f.x));
        if(packType==1||packType==2){
          if(packType==1){
            float width=.86-.53*smoothstep(.68,.87,f.y);
            if(f.y>.875) paper=seed>.5?cream:vec3(.04);
            paper=mix(vec3(.014),paper,1.-smoothstep(width-.018,width+.018,edge));
          } else if(abs(f.y-.5)>.46) paper=vec3(.54);
          paper*=1.-.64*edge*edge;
          paper+=.18*(1.-smoothstep(.017,.09,abs(f.x-.31)));
        }
      }
      paper*=.69+.31*smoothstep(0.,.15,min(f.y,1.-f.y));
      alb=mix(alb,paper*(1.-.8*seam),detail);
    }
    vec2 room;
    if(uGames.w>0.&&gamesRoom(vP,room)){
      lit=power(vP.xz)*uGames.z;
      if(room.x<24.&&room.y<40.){
        // The banks of cabinets throw alternating blue and violet onto the carpet.
        float row=abs(fract((room.y-14.)/6.55+.5)-.5);
        float pool=exp(-26.*(row-.18)*(row-.18));
        light*=vec3(.32,.39,.68);
        light+=mix(vec3(.12,.22,1.25),vec3(1.05,.06,.56),.5+.5*sin(room.x*1.13+room.y*.47))*pool*(.16+up*.55);
      }
    }
    if(uCinema.w>0.&&cinemaRoom(vP,room)){
      lit=power(vP.xz)*uCinema.z;
      if(room.y< -50.||room.y> -45.&&room.y< -30.5){
        light*=vec3(.23,.29,.49)*(.85+.15*sin(uTime*.53));
        shine=0.;
      }
    }
    if(par>.61&&par<.65) lit=max(lit,.51*power(vP.xz));   // service lights
    vec3 c=alb*(light+em_*6.)+shine;
    c=c*(vec3(.005,.012,.028)+lit)+alb*vec3(.51,.62,.73)*glow*(.52+.74*up);
    if(lit<.3 && height<5.4){
      vec2 aisle=fract(vP.xz/14.)-.5;
      c+=vec3(.065,.079,.082)*alb*exp(-30.*dot(aisle,aisle))*(.32+up);
    }
    if(par>.885&&par<.895){
      c=uCinema.z>.5?northbound(uv,vC.r*24.)*lit:vec3(.004);
    } else if(par>.6&&par<.61){   // Orbit, between games
      vec2 p=(uv-.5)*vec2(1.12,1.);
      float r=length(p), t=uTime+vC.r*21.;
      vec3 sky=vec3(.012,.006,.062)+.51*step(.984,h21(floor(p*48.)));
      if(r<.15) sky=mix(vec3(.14,.02,.34),vec3(.05,.75,1.05),.5+3.*p.y+.12*sin(p.y*180.+uTime));
      if(min(abs(r-.227),abs(r-.36))<.006) sky=vec3(.34,.12,.63);
      if(length(p-.36*vec2(cos(t),sin(t)))<.033) sky=vec3(1.4,.42,.08);
      if(length(p-.227*vec2(sin(t*1.5),cos(t*1.5)))<.036) sky=vec3(1.6,1.8,1.);
      c=uGames.z>.5?lit*sky:vec3(.003);
    } else if(par>.845&&par<.865){   // Moving lane markings, distant lamps and the tail lights ahead
      float t=uTime+vC.r*15.;
      float h=max(.01,.58-uv.y), s=(uv.x-.5)/h+.2*sin(t*.8+h*4.);
      float run=.95/h+t*4.;
      vec3 picture=vec3(.021,.012,.079);
      if(uv.y>.58){
        picture=mix(vec3(.94,.18,.11),vec3(.046,.016,.15),smoothstep(.58,1.,uv.y));
        if(length((uv-vec2(.61,.77))*vec2(1.12,1.))<.12) picture=vec3(1.6,.78,.27);
        if(uv.y<.6+.12*h11(floor(uv.x*23.))) picture=vec3(.034,.016,.098);
      }
      if(h>.01&&abs(s)<.96){
        picture=vec3(.046,.056,.089);
        if(abs(s)>.85) picture=mix(vec3(.1,.8,.95),vec3(.93,.09,.21),step(.5,fract(run)));
        if(abs(abs(s)-.31)<.027&&fract(run*1.4)<.54) picture=vec3(.99,.79,.31);
      }
      vec2 car=abs(vec2(s-.34*sin(t*.91),h-.24));
      if(car.x<.29&&car.y<.046) picture=car.y<.013&&car.x>.115?vec3(2.,.03,.01):vec3(.028,.008,.045);
      c=uGames.z>.5?lit*picture:vec3(.003);
    } else if(par>.65&&par<.845){
      float sky=.82+.26*ns(vP.xz*.056+uTime*.002);
      c=alb*(.017+2.8*uPal[16].w*sky);
    }
    vec3 ld=vec3(0.),ls=ld;
    if(dist<50.) lamps(vP,N,V,rough,0.,ld,ls);
    oC=out_(uGain*c+alb*ld+ls,0.); return;
  }
  bool sheet=id==0&&abs(par-.33)<.01;
  if(sheet){                     // the city beyond its tiles, see World::farPicture: one sheet, painted from the overview
    vec2 u=(vP.xz-uCityK.xy)*uCityK.zw; alb=cityCol(vP.xz,texture(uCity,u),uSeas.x>0.?texture(uCover,u).r:0.);
  }
#else
  const bool sheet=false;
#endif

#ifdef P_WALL
  bool lid=(id==29||id==28)&&abs(N.y)>.7,fac=id==29&&!lid,cur=id==28&&!lid,brick=id==1,stone=id==14; float open=0.,pane=0.,sh=-1.; vec3 glass=vec3(0.);
  if(fac||cur){                                    // a whole wall of windows on one quad
    vec3 R3=normalize(cross(vec3(0,1,0),N)+vec3(1e-4,0,0)); vec3 d=vec3(dot(-V,R3),-V.y,max(dot(V,N),.05)),sl=vec3(dot(uSun,R3),uSun.y,-dot(uSun,N)); sh=dot(N,uSun)>0.?shadowAt(vP,Ng):0.; float bh=h11(floor(uv.x/64.)*1.7+3.),day=uPal[16].w; int st=int(par*8.+.5);
    if(fac){
      const vec4 WR[8]=vec4[8](vec4(.62,.90,2.75,.15),vec4(.74,.85,2.85,.24),vec4(1.34,.95,2.45,.07),vec4(.72,.72,2.92,.34),vec4(1.34,.62,3.04,.50),vec4(1.46,.98,3.18,.06),vec4(1.30,.72,3.02,.20),vec4(.70,.90,2.80,.20));      // half width, sill, head, depth of the reveal
      const vec2 P=vec2(3.2,3.4); vec4 w=WR[st]; vec2 id2=floor(uv/P),q=uv-id2*P-vec2(1.6,0.),lo=vec2(-w.x,w.y),up=vec2(w.x,w.z); float r=h21(id2*1.37+7.3),far=smoothstep(.40,1.0,max(f2.x/P.x,f2.y/P.y)),near=1.-smoothstep(.05,.14,fw),mean=(up.x-lo.x)*(up.y-lo.y)/(P.x*P.y);
      vec2 g=q+d.xy/d.z*w.w*near; open=inside(q,lo,up,f2); pane=open*inside(g,lo,up,f2); open=mix(open,mean,far); pane=mix(pane,mean*.93,far);
      bool off=st>=3&&st<=5; float lv=max(log2(fw*2.2),0.),cs=exp2(floor(lv)); vec2 lc=floor(id2/cs); float share=off?uOffice*mix(.25,1.5,h21(vec2(floor(id2.y),floor(uv.x/64.)*3.1))):uHomes; share=clamp(share,0.,.96)*power(vP.xz); float lit=mix(step(1.-share,h21(lc*2.13+.7)),share,1.-1./(cs*mix(1.,2.,fract(lv))));
      if(pane>.004){
        float shg=sh; if(near>0.&&sh>0.&&sl.z<0.){ vec2 s3=g+sl.xy/max(-sl.z,.04)*w.w; shg*=mix(1.,inside(s3,lo,up,vec2(.03)),near); }
        glass=windowCol(g,lo,up,r,d,N,V,shg,fw,lit,off?1.:0.,far);
        vec2 e=g; float fr=1.-inside(e,lo+.05,up-.05,f2),mid=(lo.y+up.y)*.5; vec3 fc=vec3(.42,.40,.36);
        if(st<=1||st==3||st==7){ fr=max(fr,bar(e.y,mid,.025,f2.y)); if(st==1) fr=max(fr,bar(e.x,0.,.018,f2.x)); fc=mix(vec3(.10,.09,.08),vec3(.50,.47,.40),step(.45,h11(bh*17.))); if(st==7) fc=vec3(.07,.10,.08); }
        else if(st==2){ fr=max(fr,max(bar(abs(e.x),.50,.03,f2.x),bar(e.y,1.45,.025,f2.y)*step(.50,abs(e.x)))); fc=vec3(.45,.46,.46); }
        else if(st==6){ vec2 mt=(e-lo)/vec2(.433,.46); fr=max(fr,max(pline(mt.x,.035,f2.x/.433),pline(mt.y,.035,f2.y/.46))); fc=vec3(.075,.095,.09); }
        else { fr=max(fr,max(bar(e.x,0.,.03,f2.x),st==4?bar(e.y,2.35,.03,f2.y):0.)); fc=vec3(.20,.20,.20); }
        fr=mix(fr,.16,far); vec2 tl=(h22(id2+bh*9.)-.5)*(.012+.02*step(3.,float(st)))*(1.-far); float wob=(nsl(g*vec2(.055,.04)+r,3.)-.5)*.03*near; vec3 n2=normalize(N+R3*(tl.x+wob)+vec3(0,1,0)*(tl.y+wob*.6)),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,off?.20:.11);
        vec3 sky_=ENV(R,mix(.14,.40,smoothstep(.03,.25,fw))); if(PACK) sky_=desat(sky_,.45)*.85;
        glass=mix(glass*mix(1.,.80,float(off)),sky_,F)+uSunCol*pow(max(dot(R,uSun),0.),mix(900.,120.,far))*shg*mix(7.,1.2,far);
        glass=mix(glass,fc*(ambient(N,vP.y)*.8+uSunCol*max(dot(N,uSun),0.)*shg),fr);
        if((st==0||st==2||st==7)&&fract(r*13.7)<.17&&near>0.){ float ac=inside(q,vec2(-.33,lo.y-.02),vec2(.33,lo.y+.40),f2)*near; vec3 k=vec3(.42,.41,.37)*(.75+.25*smoothstep(.2,.5,abs(fract(q.y/.05)-.5)))*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh); glass=mix(glass,k,ac); }      // a window air conditioner
      }
      float jam=clamp(open-pane,0.,1.),dress=0.; brick=st==0||st==2||st==6||st==7; stone=!brick; vec3 trim=mix(vec3(.50,.46,.38),vec3(.32,.20,.15),step(.6,h11(bh*7.)));
      if(st==2) alb=mix(alb,vec3(.50),.25);
      if(st==0||st==1||st==7||st==6){ float sill=inside(q,vec2(lo.x-.10,lo.y-.14),vec2(up.x+.10,lo.y),f2),lin=st==1?0.:inside(q,vec2(lo.x-.13,up.y),vec2(up.x+.13,up.y+.22),f2); dress=max(sill,lin); if(st==7) dress=max(dress,(inside(q,vec2(lo.x-.14,lo.y),vec2(up.x+.14,up.y),f2)-open)); if(st==1) trim=alb*1.08; if(st==6) trim=vec3(.34,.32,.29); dress=mix(dress,.07,far); }
      if(st==7||st==1){ float bd=pline((uv.y+.35)/(3.4*4.),.018,f2.y/13.6); dress=max(dress,bd); }
      if(st==3){ float rib=inside(vec2(abs(q.x),0.),vec2(1.12,-1.),vec2(1.7,1.),vec2(f2.x,.1)),sp=(1.-step(1.12,abs(q.x))); alb*=mix(mix(1.,.62,sp*(1.-far)),.85,far); N=normalize(N+R3*(.5*bar(q.x,-1.12,.05,f2.x)-.5*bar(q.x,1.12,.05,f2.x))*(1.-far)); dress=0.; }
      if(st==4){ float jt=max(pline(uv.x/3.2,.004,f2.x/3.2),pline(uv.y/3.4,.004,f2.y/3.4)); alb*=1.-.4*jt; }
      if(st==5){ float jt=max(pline(uv.x/1.6,.008,f2.x/1.6),max(bar(q.y,.86,.02,f2.y),bar(q.y,3.30,.02,f2.y))); alb*=1.-.55*mix(jt,.05,far); stone=false; rough=.35; metal=.15; }
      if(!off||st==4){ float str=ns(vec2(q.x*.9+r*3.,uv.y*.05)); alb*=1.-.20*smoothstep(.45,.75,str)*step(abs(q.x),w.x+.1)*smoothstep(lo.y,lo.y-.7,q.y)*step(q.y,lo.y)*(1.-far); }      // rain streaks under the sills
      alb=mix(alb,trim,dress); if(dress>.5) brick=stone=false,alb*=.8+.35*ns(uv*.23);
            if(jam>.01){ vec3 jn=g.x>up.x?-R3:g.x<lo.x?R3:g.y>up.y?vec3(0,-1,0):vec3(0,1,0); alb=mix(alb,(g.y<lo.y?trim:alb*.85),jam/max(1.-pane,.02)); N=normalize(mix(N,jn,jam)); brick=stone=false; }
    } else {                                       // curtain wall: mullions every 1.6 m, a spandrel band at every 3.9 m floor
      const vec3 TN[7]=vec3[7](vec3(.10,.22,.22),vec3(.20,.13,.07),vec3(.22,.24,.25),vec3(.035,.038,.045),vec3(.07,.20,.13),vec3(.09,.17,.30),vec3(.20,.25,.29)); vec3 tn=TN[clamp(st,0,6)]; const vec2 P=vec2(1.6,3.9); vec2 id2=floor(uv/P),q=uv-id2*P; float far=smoothstep(.40,1.0,max(f2.x/P.x,f2.y/P.y)),near=1.-smoothstep(.05,.14,fw),ofw=smoothstep(.35,.9,f2.y/P.y);
      float sp=mix(1.-above(.98,q.y,f2.y),.25,ofw),mu=max(pline(uv.x/P.x,.026,f2.x/P.x),max(bar(q.y,.98,.035,f2.y),bar(q.y,.03,.03,f2.y)+bar(q.y,3.9,.03,f2.y))); if(ofw>0.) mu=mix(mu,.08,ofw);
      float fh=h21(vec2(id2.y,floor(uv.x/64.)*7.7)),lv=max(log2(fw*3.4),0.),cs=exp2(floor(lv)); vec2 room=vec2(floor(id2.x/3.),id2.y),lc=floor(room/cs); float share=clamp(uOffice*mix(.15,1.7,fh),0.,.97),lit=mix(step(1.-share,h21(lc*2.13+4.1)),share,1.-1./(cs*mix(1.,2.,fract(lv)))),r=h21(room+bh*31.); vec3 b=mix(vec3(1.,.90,.72),vec3(.84,.96,1.),step(.5,fract(r*7.+bh)));
      vec3 in_=mix(vec3(.030,.034,.040)*day,b*uGain*.40*glint(),lit); if(near>0.&&hi){ vec3 rc=roomAt(vec3(uv.x-room.x*4.8,q.y,0.),d,vec3(4.8,3.25,9.),r,lit,1.); float bl=step(.45,fract(r*17.)),bd=bl*above(3.6-2.2*fract(r*41.),q.y,fw); in_=mix(in_,rc,near); in_=mix(in_,vec3(.55)*(ambient(N,vP.y)*.3+b*lit*uGain*.2),bd*near); }
      in_*=mix(vec3(.9),tn*3.2,.6); in_=mix(in_,tn*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh)*.55,sp);
      vec2 tl=(h22(id2+bh*5.)-.5)*.016*(1.-far); vec2 pq=(q/P-.5)*vec2(1.,.6); vec3 n2=normalize(N+R3*(tl.x+pq.x*.010*(1.-far))+vec3(0,1,0)*(tl.y+pq.y*.010*(1.-far))),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,st==2||st==6?.42:st==3?.16:.30); vec3 rt=mix(vec3(1.),tn/max(max(tn.r,tn.g),tn.b),.45);
      glass=mix(in_,ENV(R,mix(.10,.35,smoothstep(.03,.25,fw)))*rt,F)+uSunCol*rt*pow(max(dot(R,uSun),0.),mix(1200.,160.,far))*sh*mix(9.,1.6,far); pane=1.-clamp(mu,0.,1.); alb=st==1?vec3(.17,.12,.07):st==3?vec3(.05):vec3(.36,.37,.38); metal=.5; rough=.4; open=1.;
    }
  }
  if(lid){ float g=texture(uNoise,vP.xz*.9).b,l=ns(vP.xz*.031); alb=mix(vec3(.17,.155,.14),vec3(.26,.245,.22),h21(floor(vP.xz/30.)))*(.6+.5*l)*(.8+.4*g); rough=.95; }      // the flat top of a box whose walls are one of these
  float drip=id==1||id==14?1.-vC.a:0.;      // water stains, see Kit::stained()
  if(id==1&&abs(par-.86)<.003){      // clean commercial brick, larger face and flush joints
    vec2 sz=vec2(.30,.10), b=uv/sz, f=f2/sz;
    b.x+=.5*mod(floor(b.y),2.);
    float mortar=max(pline(b.y,.059,f.y),pline(b.x,.019,f.x));
    float v=(h21(floor(b))-.5)*(1.-smoothstep(.32,1.,f.y));
    float grit=texture(uNoise,uv*2.2).b-.5;
    alb=mix(alb*(1.+.23*v+.14*grit*close),mix(alb,vec3(.40,.37,.34),.62),mortar);
    if(hi) N=bump(N,(.14*grit-mortar)*.003*(1.-smoothstep(.12,.5,f.y)),1.);
    rough=.88;
  } else if(pane<.996&&brick){                            // running bond, each brick with a fire and an age of its own. par over .9: split stone; .7 to .8: painted over
    vec2 sz=par>.9?vec2(.47,.15):vec2(.215,.075), b=uv/sz, fb=f2/sz; float rowf=floor(b.y); b.x+=.5*mod(rowf,2.); vec2 c=vec2(floor(b.x),rowf); float far=smoothstep(.30,.85,fb.y);
    float m=max(pline(b.y,.075,fb.y),pline(b.x,.028,fb.x))*(1.-.6*far); float v=mix(h21(c),.5,far),v2=mix(h21(c+9.),.5,far),v3=mix(h21(c+23.),.5,far),grit=texture(uNoise,uv*2.3).b;
    float buff=smoothstep(.20,.34,(alb.g-alb.b)/max(alb.r,.01))*(fac||par<.65?1.:0.),paint=!fac&&par>.69&&par<.81||par<.9&&(lum(alb)<.023||(alb.r-alb.b)/max(alb.r,.01)<.30)?1.:0.; vec2 pq=uv+vec2(ns(uv*.11),ns(uv*.13+.4))*.9; float fix_=smoothstep(.70,.715,h21(floor(pq/vec2(2.7,1.9))+3.))*smoothstep(.52,.56,ns(pq*.043+.17))*(1.-paint);      // fix_: pointed again
    float patchy=ns(uv*.09),blot=ns(uv*.31+.6),soot=ns(uv*vec2(.35,.035));
    vec3 a0=desat(alb,mix(.70,.70,buff)),bc=a0*mix(.72+.50*v,.70+.46*v,buff); bc*=mix(mix(vec3(1.06,.96,.92),vec3(.92,1.02,1.06),v2),mix(vec3(1.06,.98,.90),vec3(.90,.97,1.10),v2),buff);
    float burnt=mix(step(.95,v2),smoothstep(.86,.93,v3+.22*(patchy-.5)),buff)*(1.-far)+far*mix(.05,.10,buff); bc*=mix(1.,mix(.55,.60,buff),burnt); bc=mix(bc,bc*vec3(1.08,.92,.82),smoothstep(.16,.10,v3)*(1.-far)*buff);      // yellow London brick: grey, pink and black ones in it
    bc*=mix(1.,.80+.40*grit,close); vec3 mort=mix(vec3(.21,.195,.18),alb,mix(.25,.42,buff)); mort=mix(mort,vec3(.30,.285,.26),fix_*.6); bc=mix(bc,bc*1.05,fix_);
    if(paint>.5){
      alb=desat(alb,.72);
      bc=alb*(.95+.07*v); mort=alb*.90; m*=.55;
      // rearWall marks weathered paint explicitly. Keep chips within individual bricks.
      if(id==1&&abs(par-.79)<.005&&abs(Ng.y)<.1){
        vec2 spot=(fract(b)-.25-.5*vec2(v2,v3))*sz;
        float chip=step(.985,v)*(1.-smoothstep(.006,.017,length(spot)+.011*(grit-.5)))*(1.-far);
        bc=mix(bc,vec3(.135,.086,.057),.65*chip);
      }
    }
    // Paint covers the mineral bloom and pavement salt. Keep the brick relief under it.
    float wide_=1.-.35*smoothstep(.12,.5,fb.y);
    alb=mix(bc,mort,m);
    if(paint<.5){
      alb*=1.+(.40*patchy-.20)*wide_;
      alb*=mix(1.,mix(.80,.66,buff),smoothstep(.48,.78,soot)*wide_);
      alb*=mix(1.,.80,smoothstep(.55,.75,blot)*.7*wide_);
      alb=mix(alb,alb*vec3(1.12,1.08,1.04)+.012,smoothstep(.62,.8,ns(uv*vec2(.22,.11)+.4))*.6);
      if(!fac&&par<.9){
        float foot=(1.-smoothstep(.0,.95,uv.y+(blot-.5)*.9))*step(-.3,uv.y);
        alb*=1.-.34*foot;
        alb=mix(alb,vec3(.36,.35,.32),.22*foot*smoothstep(.45,.85,nsl(uv*vec2(.21,.37)+.8,1.))*(1.-far));
      }
    }
    rough=.92; if(hi) N=bump(N,(v*.32+grit*.35)*(1.-m)-m*mix(1.,.35,max(fix_,paint*.7)),.0042*(1.-far)*(1.-smoothstep(.10,.28,fb.y))*(1.-smoothstep(.03,.12,fw)));
  } else if(pane<.996&&stone){                     // cut stone; param = block size
    alb=desat(alb,1.-.35*smoothstep(.45,.8,(alb.r-alb.b)/max(alb.r,.01)));      // no stone is as red as a brick
    if(!fac&&par>.02&&par<.045){ float l=ns(uv*.17+.4),q=ns(uv*vec2(.7,.07)+.2); alb*=(.86+.24*l)*mix(1.,.88,smoothstep(.45,.75,q))*(1.-.28*smoothstep(.45,.0,uv.y+(l-.5)*.5)*step(-.3,uv.y)); rough=.62; }      // boards and sheet, painted: dust and runs of rain
    else if(!fac&&par>.02&&par<.09){ float g=texture(uNoise,uv*1.7).b,l=ns(uv*.13),q=ns(uv*.41+.3),ck=smoothstep(.012,.0,abs(ns(uv*.035+.6)-.5))*smoothstep(.5,.62,ns(uv*.05+.1))*close; alb*=(.80+.26*l+.10*g*close)*mix(1.,.86,smoothstep(.55,.75,q))*mix(1.,.80,smoothstep(.5,.8,ns(uv*vec2(.5,.05)+.2)))*(1.-.45*ck); alb*=1.-.30*smoothstep(.8,.0,uv.y+(q-.5)*.9)*step(-.3,uv.y); rough=.88; if(hi) N=bump(N,g*.35*close-ck,.003); }      // render, painted: no joints, hair cracks
    else {
    vec2 bs=fac?vec2(1.6,.85):mix(vec2(.9,.45),vec2(2.4,1.0),par); vec2 b=uv/bs; b.x+=.5*mod(floor(b.y),2.); float fs=smoothstep(.4,1.2,fw/bs.y),j=max(pline(b.x,.007/bs.x,f2.x/bs.x),pline(b.y,.007/bs.y,f2.y/bs.y)); float g=texture(uNoise,uv*1.1).b,l=ns(uv*.13); alb*=(.74+.20*mix(h21(floor(b)),.5,fs))*(.72+.35*l+.18*g); alb*=1.-.45*j; alb*=mix(1.,.83,smoothstep(.5,.8,ns(uv*vec2(.5,.05)+.2))); rough=.85; if(hi) N=bump(N,g*.3*close-j,.003); }
#ifdef TOWN
    if(par>.88&&par<.96){      // kerb, and from .93 the gutter below it: uv is metres along and across
      float n1=ns(vec2(uv.x*.31,vP.y*.4+.3)),n2=ns(vP.xz*1.7+vP.y*vec2(1.9,1.4)),n3=texture(uNoise,vP.xz*1.3+vP.y*vec2(1.5,1.1)).b; bool gut=par>.93; alb*=(.62+.34*n1+.30*n2)*(.80+.40*n3)*mix(vec3(1.),vec3(1.03,1.,.93),n1);
      if(gut){ float d=uv.y; alb*=1.-.62*smoothstep(.12,.30,d+(n2-.5)*.16+(n1-.5)*.14); alb*=.80; alb=mix(alb,vec3(.092,.088,.080)*(.8+.4*n3),smoothstep(.05,.02,d-(n1-.5)*.10-(n2-.5)*.05)); alb*=1.-.7*bar(fract(uv.x/3.05)*3.05,.02,.006,f2.x); }      // what the rain leaves against the stone, and asphalt that creeps over the edge
      if(gut) alb=leavesOn(alb,vP.xz,.95*smoothstep(.02,.22,uv.y+(n1-.5)*.3),fg);
      else { alb*=mix(.74+.20*n2,1.,smoothstep(.2,.8,N.y)); alb*=1.-.30*smoothstep(.52,.80,ns(vP.xz*.21+.4))*smoothstep(.95,.6,N.y); }      // rubber of tyres on its face
    }
#endif
  } else if(id==4){                                // apartment glass with a room behind it, set in a modelled frame
    vec2 cid=floor(uv/vec2(3.1,3.3)),lq=vec2(uv.x-cid.x*3.1-1.55,uv.y-cid.y*3.3); float r=h21(cid*1.7+floor(vP.xz*.05)); vec3 R3=normalize(cross(vec3(0,1,0),N)+vec3(1e-4,0,0)); sh=shadowAt(vP,N); float share=mix(uHomes,uOffice*.6,step(.8,h21(floor(vP.xz*.02))))*power(vP.xz),far=smoothstep(.5,1.6,fw),lit=mix(step(1.-share,fract(r*7.13)),share,far);
    vec3 inn=windowCol(vec2(lq.x*1.05,lq.y),vec2(-.72,.9),vec2(.72,2.7),r,vec3(dot(-V,R3),-V.y,max(dot(V,N),.05)),N,V,sh,fw,lit,0.,far);
    float wob=(nsl(uv*vec2(.055,.04),3.)-.5)*.05*(1.-smoothstep(.05,.3,fw)); vec2 lean=(h22(cid+3.)-.5)*.05; vec3 n2=normalize(N+R3*lean.x+vec3(wob,wob*.6+lean.y,-wob)),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,mix(.20,.13,uNight));
    vec3 sky_=across(R,N,min(vP.y-1.,uCam.y-1.7),fw,dist,mix(.05,.4,smoothstep(.03,.25,fw))); if(PACK) sky_=desat(sky_,.45)*.85;      // from the street a pane is grey rather than blue
    vec3 c=inn*.90*(1.-F)+sky_*F; c=mix(c,vec3(.30,.27,.22)*(ambient(N,vP.y)*.4+uSunCol*sh*.2),ns(uv*vec2(.21,.33))*.025)+uSunCol*pow(max(dot(R,uSun),0.),900.)*sh*6.; vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.25,0.,dl,sl); oC=vec4(fogged(c+dl*.04+sl*.5,vP),0.); return;
  }
  if(drip>0.){ float t=ns(vec2(uv.x*1.9,uv.y*.045+.3)),t2=texture(uNoise,vec2(uv.x*.9+.5,uv.y*.05)).b,k=drip*mix(.55,1.,smoothstep(.35,.62,t))*(.7+.5*t2); alb*=1.-.62*clamp(k,0.,1.); alb=mix(alb,lum(alb)*vec3(1.02,1.02,.96),.4*drip); }
#endif

#ifdef P_GROUND
  if(id==2||id==19){                               // asphalt, and paint worn into it
    vec2 p=vP.xz; float g=texture(uNoise,p*1.7).b, l=ns(p*.045), q=ns(p*.23+.4); vec4 w1=texture(uWear,p/12.); vec3 a; float ck=0.,seal=0.,oil=0.; bool block=abs(p.x)<88.&&abs(p.y)<6.&&vP.y<3.;
    if(block){                                     // the skate block keeps its own well-worn street
      vec4 w2=texture(uWear,mat2(.8,.6,-.6,.8)*p/17.+.37); a=vec3(.097,.095,.092)*(.72+.38*l+.24*q)*(.72+.56*g); a+=.05*smoothstep(.80,.95,g)*close;                     // aggregate showing through
      float ln=abs(abs(p.y)-2.); a*=1.+.10*smoothstep(.45,.15,abs(ln-.78)); a*=1.-.24*smoothstep(.55,.05,ln+(q-.5)*.5)*smoothstep(.25,.7,ns(vec2(p.x*.05,3.7))); a*=1.-.42*smoothstep(4.9,6.,abs(p.y)+(q-.5)*.8);      // wheel tracks, drip line, gutter grime
      vec2 cs=vec2(11.,5.2),pc=floor((p+vec2(3.,.8))/cs),pf=(fract((p+vec2(3.,.8))/cs)-.5)*cs; float hp=h21(pc); if(hp>.60){ vec2 hs=vec2(.6+4.*h21(pc+3.),.45+1.6*h21(pc+5.)); vec2 e=abs(pf-(h22(pc+8.)-.5)*(cs-hs*2.)*.9)-hs; float bd=max(e.x,e.y)+(q-.5)*.05; float in_=smoothstep(.012+fg,-.012,bd); a=mix(a,mix(vec3(.066,.066,.068),vec3(.150,.144,.135),step(.86,hp))*(.7+.35*l+.6*(g-.5)),in_*.9); seal=smoothstep(.034+fg,.02,abs(bd)); w1*=1.-in_; w2*=1.-in_*.8; }  // utility cuts
      float al=w1.b*smoothstep(.60,.72,ns(p*.052+.23)); ck=max(max(w1.r*smoothstep(.36,.50,l),w2.r*smoothstep(.56,.68,ns(p*.031+.6))),al); seal=max(seal,max(w1.g*smoothstep(.40,.46,ns(p*.027+.1)),smoothstep(.030+fg,.012,abs(p.y+.10*(ns(p*.05)-.5)-.42)))); a*=1.-.30*smoothstep(.62,.72,ns(p*.052+.23)); oil=max(smoothstep(.70,.82,ns(p*.13+.7)),w2.a);
    } else {                                       // the rest of the city: lanes worn along the grid, blocks resurfaced at different times, the odd trench
#ifdef TOWN
      // Every street has its age (in the blue of its colour, see townAsphalt). Its lanes are laid over it as ribbons, rough 1: uv is metres along and off the middle of the lane
      float mid=ns(p*.017+.7),age=vC.b>vC.g*1.35?clamp((vC.b-.045)/.155,0.,1.):clamp(.45+1.1*(ns(p*.0063+.2)-.5),.1,.8); vec2 r2=mat2(.8,.6,-.6,.8)*p;
      a=mix(vec3(.056,.056,.056),vec3(.104,.100,.090),age)*(.80+.24*mid+.12*l+.10*q)*(.86+.28*g);
      a*=1.+((texture(uNoise,r2*.23).b-.5)*.24*(1.-smoothstep(.012,.05,fg))+(texture(uNoise,r2*.057+.3).b-.5)*.15*(1.-smoothstep(.05,.2,fg)))*(.6+.5*age);      // stones and the coarse grain between them: each fades where a pixel swallows it
      oil=max(smoothstep(.62,.76,ns(r2*.057+.7)*.55+ns(p*.0127+.2)*.45),texture(uWear,r2/23.+.2).a*smoothstep(.55,.70,ns(p*.0091+.5)))*.5;
      ck=w1.r*smoothstep(.50,.68,ns(p*.0137+.4))*age*.8; seal=w1.g*smoothstep(.55,.62,ns(p*.0113+.1))*.7;
      if(rough>.975){
        vec3 a0=a; float ck0=ck,seal0=seal; float s=uv.x,t=uv.y,d=abs(t),k0=.5+.5*smoothstep(.3,.7,ns(vec2(s*.013,.3)));
        a*=1.+mix(-.20,.20,age)*k0*smoothstep(.36,.08,abs(d-.80+(q-.5)*.16));                               // wheels polish an old road and blacken a new one
        a*=1.-.26*smoothstep(.62,.05,d+(q-.5)*.35)*smoothstep(.05,.95,ns(vec2(s*.021,t*.02+.6)));            // what drips between them
        a*=1.-.13*smoothstep(1.7,2.4,d+(q-.5)*.8);
        a*=1.+(.11+.12*age)*(ns(vec2(s*.006,t*.31+.2))-.5)+.13*(ns(vec2(s*.027,t*1.1))-.5)*smoothstep(.35,.65,ns(vec2(s*.011,t*.13+.6)));      // the paver and ten thousand wheels leave streaks along the road
        float c=floor(s/31.),h=h21(vec2(c,3.)),in_=0.;
        if(h<.10+.42*age){ vec2 hs=vec2(.6+6.*h21(vec2(c,5.))*h21(vec2(c,6.)),.40+.75*h21(vec2(c,7.))),e2=abs(vec2(s-(c+.5)*31.,t)-(h22(vec2(c,9.))-.5)*2.*(vec2(15.,1.65)-hs))-hs; e2+=(q-.5)*.08; in_=smoothstep(.02+f2.x,-.02,e2.x)*smoothstep(.02+f2.y,-.02,e2.y); a=mix(a,mix(vec3(.055,.055,.057),vec3(.125,.122,.115),h21(vec2(c,8.)))*(.80+.25*l+.3*g),in_*.85); seal=max(seal*(1.-in_),.75*max(smoothstep(.045+f2.x,.015,abs(e2.x))*step(e2.y,.03)*(1.-smoothstep(.04,.2,f2.x)),smoothstep(.045+f2.y,.015,abs(e2.y))*step(e2.x,.03)*(1.-smoothstep(.04,.2,f2.y)))); }      // cut open and filled again
        c=floor(s/8.); h=h21(vec2(c,11.)); if(h<.10+.60*age){ float x=(c+.5)*8.+(fract(h*57.)-.5)*5.+(ns(vec2(t*.10,c*.37))-.5)*.7+(q-.5)*.5; bool tar=fract(h*91.)<.35; x+=(g-.5)*.05; float b=bar(s,x,tar?.008+.022*ns(vec2(t*1.7,c)):.003+.009*ns(vec2(t*2.3,c)),f2.x)*(1.-in_); if(tar) seal=max(seal,b*.9); else ck=max(ck,b); }      // cracks across, a third of them filled with tar
        c=floor(s/47.); h=h21(vec2(c,13.)); if(h<.55*age){ float x=(fract(h*37.)<.5?-1.25:1.25)+(ns(vec2(s*.045,c*.21))-.5)*.7; x+=(g-.5)*.06+(ns(vec2(s*.9,c))-.5)*.16; float b=(1.-in_)*smoothstep(.5,.42,abs(fract(s/47.)-.5)); if(fract(h*71.)<.35) seal=max(seal,bar(t,x,.008+.018*ns(vec2(s*1.3,c)),f2.y)*.8*b); else ck=max(ck,bar(t,x,.002+.012*ns(vec2(s*1.9,c)),f2.y)*b); }      // and along
        c=floor(s/80.); h=h21(vec2(c,17.)); if(h<.5&&par<.5){ vec2 m=vec2(s-(c+.2+.6*fract(h*29.))*80.,t-(fract(h*83.)-.5)*1.1); float r=length(m); if(r<.6){ float ff=max(f2.x,f2.y),mk=max(abs(fract(m.x/.075)-.5),abs(fract(m.y/.075)-.5)),st=mix(smoothstep(.34,.24,mk),.45,smoothstep(.005,.025,ff));
          a=mix(a,mix(a*.72,vec3(.052,.046,.040)*(.6+.9*st),smoothstep(.335+ff,.325,r)),smoothstep(.45+ff,.40,r)*smoothstep(.6,.5,r)*(1.-smoothstep(.10,.30,ff))); if(r<.45) seal*=.2,ck*=.2; } }      // iron covers in their collar of newer asphalt
        float run=smoothstep(.978,.998,rough); a=mix(a0,a,run); ck=mix(ck0,ck,run); seal=mix(seal0,seal,run);
      }
#else
      bool isl=!PACK&&p.x>-478.&&p.x<1908.&&vP.y<2.; float ax=mod(p.x+528.,176.)-88.,sz=mod(p.y+38.,76.)-38.; bool av=isl&&abs(ax)<13.; float s=av?p.y:p.x,t=av?ax:sz,e=isl?(av?abs(ax)-8.:abs(sz)-6.):-9.; if(isl&&e>4.) t=p.x*.96-p.y*.19,s=p.y,e=-9.; vec2 blk=isl?floor(vec2((p.x+(av?528.:440.))/176.,(p.y+38.)/(av?152.:76.))):floor(p/90.); float age=h21(blk+(av?31.:0.)),big=ns(p*.0063+.2),mid=ns(p*.017+.7);
      a=mix(vec3(.040,.041,.044),vec3(.063,.062,.061),age*.7+.3*big)*(.82+.24*mid+.14*l+.10*q)*(.76+.48*g); a+=.028*smoothstep(.80,.95,g)*close*age;
      float ln=isl||(vP.y>3.&&!PACK)?(av?abs(fract(t/3.5+.5)-.5)*3.5:abs(abs(t)-1.8)):9.; a*=1.+.09*smoothstep(.50,.10,abs(ln-.78)); a*=1.-.20*smoothstep(.60,.05,ln+(q-.5)*.6)*smoothstep(.30,.75,ns(vec2(s*.031,floor(t/3.5+.5)*.13+.3)));      // polished wheel tracks, a darker drip line between them
      a*=1.-.38*smoothstep(-1.3,.1,e+(q-.5)*1.2)*step(e,3.);
      vec2 cs=vec2(37.,3.3),k=vec2(s+11.*h11(floor(t/cs.y)+3.),t)/cs,pc=floor(k),pf=(k-pc-.5)*cs; float hp=h21(pc+blk*3.); if(hp>.80&&isl){ vec2 hs=vec2(1.2+15.*h21(pc+3.)*h21(pc+4.),.30+1.0*h21(pc+5.)); vec2 e2=abs(pf-(h22(pc+8.)-.5)*(cs-hs*2.)*.9)-hs; float bd=max(e2.x,e2.y)+(q-.5)*.10+(l-.5)*.2,in_=smoothstep(.03+fg,-.03,bd),nw=h21(pc+9.); a=mix(a,mix(vec3(.052,.053,.056),vec3(.104,.102,.098),nw)*(.75+.35*l+.5*(g-.5)),in_*.75); seal=.6*smoothstep(.05+fg,.02,abs(bd))*(1.-smoothstep(.05,.3,fg)); w1*=1.-in_; }
      float m1=smoothstep(.54,.70,ns(p*.0137+.4))*age; ck=max(w1.r*m1,w1.b*smoothstep(.70,.78,ns(p*.0191+.23))*step(.4,age)*.8); seal=max(seal,w1.g*smoothstep(.55,.62,ns(p*.0113+.1))*.8); 
      if(isl&&h21(floor(p/7.)+3.)>.9875){ vec2 mc=fract(p/7.)*7.-3.5-2.*(h22(floor(p/7.))-.5),mk=abs(fract(mc/.075)-.5); float mr=length(mc),st=mix(smoothstep(.34,.24,max(mk.x,mk.y)),.4,smoothstep(.015,.05,fg)); a=mix(a,mix(vec3(.026,.025,.024),vec3(.085,.080,.074),mr>.345?smoothstep(.006+fg,.0,abs(mr-.352))*-.8+.8:st),smoothstep(.41+fg,.40,mr)); }      // cast iron covers: a waffle of studs in a ring
      vec2 r2=mat2(.8,.6,-.6,.8)*p; oil=max(smoothstep(.60,.74,ns(r2*.057+.7)*.55+ns(p*.0127+.2)*.45),texture(uWear,r2/23.+.2).a*smoothstep(.55,.70,ns(p*.0091+.5)))*.7;
#endif
    }
    if(id==2&&par>.74&&par<.82){ float x=abs(fract(uv.x/.30)-.5)*.30; a*=1.-.50*mix(smoothstep(.065,.040,x),.34,smoothstep(.08,.20,f2.x))*smoothstep(0.,.08,.5-abs(uv.y-.5)); }      // rumble strip
    a*=1.-.80*ck; a=mix(a,vec3(.020,.020,.022),seal*.88); a*=1.-.36*oil; rough=.94-.20*oil-.14*seal;
    if(id==19&&par<.5){
      float w;
#ifdef TOWN
      if(par>.33&&par<.37){                         // red bus lanes: tyres and paving joints
        float wheel=1.-smoothstep(.06,.34,abs(abs(uv.x)-.90+(q-.5)*.12));
        float seam=max(max(seal,ck),1.-smoothstep(.02,.16,uv.y));
        w=.90-max(wheel*(.10+.47*smoothstep(.55,.91,g*.65+q*.35)),seam*(.88-.55*g));
      } else
#endif
        w=.90*smoothstep(.26,.50,texture(uNoise,p*.9+.3).r*.6+ns(p*.17)*.55)*(1.-.85*ck);
      a=mix(a,desat(alb,.82)*(.55+.30*q+.16*g),mix(w,.72,smoothstep(.05,.3,fg))); rough=.75;
    }
    alb=a; if(vP.y<3.&&p.y>-7.) wet=puddle(p); film=pools(p); if(hi) N=bump(N,g*.55*close*(1.-seal)+l*.3,.0042*(1.-smoothstep(.01,.05,fg)));
  } else if(id==3){                                // sidewalk flags with joints, gum, stains and the odd hairline crack
    vec2 p=vP.xz;
#ifdef TOWN
    if(em_>0.){ float an=em_*1.5708; vec2 o=floor(p/256.)*256.; p=o+mat2(cos(an),-sin(an),sin(an),cos(an))*(p-o); }      // laid along its street, see Kit::townLand
#endif
    float bay=par>.5?5.2:1.52,seam=par>.5?.0028:.0065; vec2 c=p/bay; float j=max(pline(c.x,seam,fp.x/bay),pline(c.y,seam,fp.y/bay)),ff=smoothstep(.4,1.1,fg/bay); vec2 ci=floor(c); float t=mix(par>.5?.5+.5*h21(ci):h21(ci),.5,ff);      // par 1: concrete poured in wide bays
    float g=texture(uNoise,p*1.3).b,l=ns(p*.07),q=ns(p*.31); alb*=(.60+.20*t)*(.68+.36*l+.24*q)*(.84+.32*g)*mix(vec3(1.02,1.,.96),vec3(.96,1.,1.04),mix(h21(ci+2.),.5,ff));
    vec2 gc=p*2.3; vec2 gi=floor(gc); vec2 go=h22(gi); float gz=h21(gi+4.),gum=smoothstep(.30,.75,ns(p*.043+.6))*step(.74,gz)*smoothstep(.02+fg*2.,-.01,length((fract(gc)-.15-.7*go)*vec2(1.,.8+.5*go.x))-.045-.3*(gz-.74)); alb=mix(alb,vec3(.055),gum*.7);
    float ck=texture(uWear,p/9.+h22(ci)).r*step(.78,h21(ci+6.))*(1.-ff); alb*=1.-.7*ck; alb*=1.-.60*j; alb*=1.-.30*smoothstep(.58,.78,ns(p*.11+.3)); alb*=1.-.45*texture(uWear,p/10.).a;
#ifdef TOWN
    { float h=h21(ci+11.); alb*=mix(1.,h>.90?.74:h>.82?1.16:1.,1.-ff); vec2 tl=(h22(ci+15.)-.5)*step(.45,h21(ci+17.))*(1.-ff); N=normalize(N+vec3(tl.x,0.,tl.y)*.11);      // a slab laid anew now and then, and what the frost has lifted
      float gr=uSeas.y+uSeas.z>.5?1.:.35,tf=ns(p*2.9+.3),wj=max(pline(c.x,.004+.020*tf*tf,fp.x/bay),pline(c.y,.004+.020*tf*tf,fp.y/bay))*smoothstep(.55,.72,ns(p*.23+.7)*.6+tf*.5)*(1.-ff); alb=mix(alb,mix(vec3(.060,.052,.036),vec3(.052,.064,.028),gr)*(.5+.9*g),wj*.75); alb=leavesOn(alb,vP.xz,.34*smoothstep(.45,.75,ns(vP.xz*.19+.2)),fg); }      // weeds in the joints
#endif
    if(par>.5) alb*=1.-.25*texture(uWear,p/31.).r; wet=puddle(vP.xz); film=pools(vP.xz)*vec3(1.,.55,1.); rough=.90; if(hi) N=bump(N,g*.4*close-j,.0035*(1.-smoothstep(.01,.05,fg)));
  } else if(id==15){                               // hexagonal plaza pavers
    vec2 p=vP.xz/.32; const vec2 s=vec2(1.,1.7320508); vec4 hc=floor(vec4(p,p-vec2(.5,1.))/s.xyxy)+.5; vec4 h=vec4(p-hc.xy*s,p-(hc.zw+.5)*s); vec4 z=dot(h.xy,h.xy)<dot(h.zw,h.zw)?vec4(h.xy,hc.xy):vec4(h.zw,hc.zw+.5);
    vec2 a=abs(z.xy); float d=.5-max(dot(a,s*.5),a.x); float k=fg/.32; float j=mix(clamp((.034-d)/max(k,.02)+.5,0.,1.),.13,smoothstep(.12,.45,k)); float fd=1.-smoothstep(.2,.7,k),l=ns(vP.xz*.06),g=texture(uNoise,vP.xz*1.4).b,q=ns(vP.xz*.27+.1),t=mix(.5,h21(z.zw),fd);
    alb*=(.70+.30*t)*(.66+.42*l+.16*q)*(.84+.32*g)*mix(vec3(1.05,.98,.93),vec3(.95,1.,1.05),mix(.5,h21(z.zw+7.),fd)); alb*=1.-.52*j; alb*=1.-.35*smoothstep(.60,.78,ns(vP.xz*.10+.5)); alb*=1.-.4*texture(uWear,vP.xz/11.).a; wet=puddle(vP.xz); rough=.88; if(hi) N=bump(N,g*.35*close-j,.0045*fd*step(k,.5));
    film=pools(vP.xz)*vec3(1.,.55,1.);
  }
#endif

#ifdef P_RICH
  if(id==5){                                       // shop glass with a dressed interior behind it
    float lit,sh=shadowAt(vP,N); vec3 inn=interior(N,V,uv,dist,fw,sh,vec3(par,vC.a,float((vId>>16)&255)/255.));
    float wob=(nsl(uv*vec2(.055,.04),3.)-.5)*(PACK?.011:.05); vec3 n2=normalize(N+vec3(wob,wob*.6,-wob)); vec3 R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,mix(.19,.10,uNight));
    vec3 e=PACK?desat(across(R,N,vP.y-uv.y,fw,dist,.16),.75)*.95:ENV(R,.10); float s=pow(max(dot(R,uSun),0.),900.)*sh; float dirt=ns(uv*vec2(.21,.33))*.25+smoothstep(1.0,.55,uv.y)*.5; vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.2,0.,dl,sl);
    vec3 c=mix(inn*.90*(1.-F)+e*F,vec3(.30,.27,.22)*(ambient(N,vP.y)*.4+uSunCol*sh*.2),dirt*(PACK?.17:.10))+uSunCol*s*6.+sl*.6+dl*.05; oC=out_(c,0.); return;
  } else if(id==30){                               // video billboard: LED dots up close
    if(dot(vN.xyz,V)<0.){ oC=out_(vec3(.045,.047,.050)*(.7+.6*ns(vP.xz*.7+vP.y*1.3))*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*shadowAt(vP,N)),0.); return; }
    vec3 Px=dFdx(vE),Py=dFdy(vE); vec2 ux=dFdx(uv),uy=dFdy(uv); float det=ux.x*uy.y-uy.x*ux.y; det=abs(det)<1e-12?1e-12:det; float su=length(Px*uy.y-Py*ux.y),sv=length(Py*ux.x-Px*uy.x),a=clamp(su/max(sv,1e-9),.1,10.); a=exp2(floor(log2(a)*4.+.5)*.25); float W=su/abs(det);
    int ch=int(par*16.+.5)&15; vec2 cell=clamp(vec2(W,W/a)/.055,vec2(1.),vec2(4e3)),u=uv; float px=max(f2.x*cell.x,f2.y*cell.y),led=1.-smoothstep(.25,.6,px); u=mix(u,(floor(u*cell)+.5)/cell,led); vec3 c=pow(max(screenCol(ch,clamp(u,0.,1.),a,h21(floor(vP.xz*.1))),0.),vec3(1.6)); vec2 e=fract(uv*cell)-.5; c*=mix(1.,smoothstep(.55,.25,length(e))*1.9,led*.85);
    vec3 R=reflect(-V,N); float sh=shadowAt(vP,N); c=c*max(em,1.2*uGain)*mix(.34,.52,uNight)+vec3(.008)*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh)+ENV(R,.5)*.012; oC=out_(c,0.); return;
  } else if(id==10){                               // fountain water over a tiled floor
    vec2 p=vP.xz,c0=p-uPud[0].xy; float r=length(c0),sh=shadowAt(vP,vec3(0,1,0)); bool pool=par<.5; vec2 g=waves(p,9.)*.016; float turb=0.;
    if(pool){ float a=atan(c0.y,c0.x),sg=PI*.2,ai=(a-sg*floor(a/sg+.5)); vec2 dv=vec2(r*cos(ai)-1.8,r*sin(ai)); float rr=length(dv); vec2 er=c0/max(r,.01),et=vec2(-er.y,er.x); vec2 dd=(er*dv.x+et*dv.y)/(rr+.02);          // rings where the ten rim jets and the overflow land
      g+=dd*sin(rr*34.-uTime*11.)*exp(-rr*1.9)*.13; float r2=r-1.42; g+=er*sign(r2)*sin(abs(r2)*30.-uTime*9.)*exp(-abs(r2)*2.4)*.10; turb=smoothstep(.34,.05,rr)+smoothstep(.22,.02,abs(r2)); g+=dropRings(p,.55,1.6)*.10*smoothstep(3.2,1.8,r); }
    else { g+=c0/max(r,.01)*sin(r*26.-uTime*8.)*.09*exp(-r*.8); turb=smoothstep(.36,.10,r); }
    g*=1.-.75*smoothstep(.012,.09,fg); g+=(vec2(nsl(p*1.3+uTime*.11,1.),nsl(p*1.3-uTime*.13+.4,1.))-.5)*turb*.35; N=normalize(vec3(-g.x,1.,-g.y));
    vec3 R=reflect(-V,N); R.y=abs(R.y); float nv=max(dot(N,V),0.),F=.02+.98*pow(1.-nv,5.); bool mir=hi&&pool&&abs(vP.y-uPlane)<.12; vec3 rf=mir?mirror(g*vec2(.55,.35)):ENV(R,.05);
    float dep=pool?.30:.12; vec3 T=refract(-V,N,.75); vec2 b=p+T.xz/max(-T.y,.2)*dep; vec2 bw=b-uPud[0].xy; float bf=fg*1.3/.22; float tl=max(pline(b.x/.22,.035,bf),pline(b.y/.22,.035,bf)); float tv=h21(floor(b/.22));
    vec3 bed=mix(vec3(.20,.33,.34),vec3(.26,.40,.39),mix(tv,.5,smoothstep(.3,1.,bf)))*(1.-.35*tl); if(!pool) bed=vec3(.24,.29,.27); bed*=.72+.4*ns(b*.3);
    vec2 cu=b*2.1+vec2(uTime*.10,-uTime*.07); float c1=1.-abs(nsl(cu*.13,2.)*2.-1.),c2=1.-abs(nsl(cu*.17+.3-uTime*.013,2.)*2.-1.); float cau=pow(clamp(c1*c2*1.12,0.,1.),7.)*2.6;
    vec3 deep=bed*(vec3(.16,.21,.27)*uPal[16].w+uSunCol*sh*.52*(.62+cau))*mix(vec3(1.),vec3(.66,.90,.92),clamp(dep*2.4/max(nv,.3),0.,1.)); vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.12,0.,dl,sl); deep+=bed*dl; vec3 H=normalize(V+uSun); float s=pow(max(dot(N,H),0.),700.)*sh;
    float foam=turb*smoothstep(.42,.70,nsl(p*1.1+vec2(uTime*.23,-uTime*.19),.5)); vec3 c=deep*(1.-F)+rf*F+uSunCol*s*8.+sl; c=mix(c,vec3(.80,.84,.86)*(uPal[8].rgb*.52+uSunCol*sh*.42),foam*.72); oC=out_(c,0.); return;
  } else if(id==27){                               // big water: wind waves, a sun path, foam along the shore; colour = its body, param = how rough
#ifdef TOWN
    vec2 p=vP.xz; float amp=riverAmp(p),sh=shadowAt(vP,vec3(0,1,0));
#else
    vec2 p=vP.xz; float amp=.35+1.1*par+.25*uRain,sh=shadowAt(vP,vec3(0,1,0));
#endif
    vec4 wv=river(p,amp); float shore=min(min(abs(p.x+478.),abs(p.x+1270.)),abs(p.x-1908.)); if(min(shore,0.)<0.) shore=0.; vec2 g=wv.xy; if(uRain>.05&&fg<.12) g+=dropRings(p,.9,1.1)*.10*uRain;
    N=normalize(vec3(-g.x,1.,-g.y)); float nv=max(dot(N,V),.001),flat_=max(V.y,.001),F=.02+.98*pow(1.-max(nv,.06),5.); F*=1./(1.+wv.z*9.);
#ifdef TOWN
    F=(.03+.97*pow(1.-max(nv,.06),4.2))/(1.+wv.z*4.);      // a little more than still water does: from a bridge the banks must show in it as they do in photographs
    alb*=mix(vec3(.72,.74,.70),vec3(1.32,1.24,1.06),smoothstep(.45,.75,ns(p*.011+.3)*.7+ns(p*.043)*.3));      // over gravel it is lighter
    float dp=max(rough*2.+(ns(p*.37)-.5)*.55*smoothstep(0.,.3,rough*2.),0.),shoal=1.-smoothstep(.02,.75,dp),floe=uSeas.x>.01?uSeas.x*smoothstep(.62,.40,dp+(ns(p*.23)-.5)*.75+(ns(p*1.9)-.5)*.16):0.;      // rough: how deep, 2 m and more at 1. The bed shows through where one can wade
    if(shoal>0.) alb=mix(alb,vec3(.165,.140,.098)*(.55+.9*texture(uNoise,p*1.3).b),shoal*.36);
#endif
    vec3 R=reflect(-V,N); R.y=abs(R.y)+.02+wv.z*.6; R=normalize(R);
    vec3 body=alb*(PACK?uPal[8].rgb*.70+uSunCol*sh*.60*max(uSun.y,0.):uPal[8].rgb*.42+uSunCol*sh*.16*max(uSun.y,0.))*mix(.75,1.35,wv.w);      // in a pack: silt, which throws back what light goes in
    vec3 c=body*(1.-F)+(hi?1.-uYear.w:1.)*envSea(R,clamp(.12+wv.z*2.,0.,.6),vP.y)*F;
    vec3 H=normalize(V+uSun); float a2=clamp(.0009+wv.z*1.1,.0009,.25); float ch=max(dot(N,H),1e-3),tn=(1.-ch*ch)/(ch*ch),D=exp(-tn/a2)/(PI*a2*ch*ch*ch*ch); c+=uSunCol*sh*min(D*.06,14.)*(.02+.98*pow(1.-max(dot(V,H),0.),5.))*max(uSun.y*2.,.12)/max(nv,.08);      // slopes inside the pixel widen the highlight, so the glitter path never sparkles
    float fn=nsl(p*.11+uTime*vec2(.011,-.007),0.)*.6+nsl(p*.031-uTime*vec2(.004,.006),0.)*.4,lace=1.-5.*abs(nsl(p*.19+(fn-.5)*.35+uTime*vec2(.004,-.003),0.)-.5),edge=smoothstep(7.,.2,shore+(fn-.5)*7.+sin(uTime*.6+p.y*.07)*.8),fo=edge*mix(smoothstep(.35,.95,lace),.8,smoothstep(.9,.1,shore+sin(uTime*.9+p.y*.21)*.4))*smoothstep(.02,.35,lace+edge*.5); fo=PACK?0.:max(fo,smoothstep(.70,.80,wv.w+.12*(fn-.5))*.5*par*(1.-smoothstep(.2,1.2,fg))); c=mix(c,vec3(.62,.66,.68)*(uPal[8].rgb*.55+uSunCol*sh*.35),fo*.75);
#ifdef TOWN
    if(floe>0.){ c=mix(c,mix(vec3(.40,.45,.48),vec3(.80,.83,.86),smoothstep(.35,.65,ns(p*.61+.7)))*(uPal[8].rgb*.62+uSunCol*sh*.50*max(uSun.y,0.)),floe*.92); fo=max(fo,floe); }      // ice grows from the banks
#endif
    vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,clamp(.12+wv.z*2.,0.,.7),0.,dl,sl); c+=sl*.5+dl*alb*.3; oC=out_(c,hi?4.+(uYear.w>.5?sqrt(F*(1.-hazeAmt(vP))):F*(1.-fo)*(1.-hazeAmt(vP))):0.); return;      // 4 and up: open water, see mir(); FS_SSRMIX squares it
  } else if(id==25&&par>.4){                       // under swings and slides: wood chips, or with a lower parameter sand
    vec2 p=vP.xz; float n=texture(uNoise,p*2.3).b,m=texture(uNoise,p.yx*.71+.3).b,l=ns(p*.19),q=ns(p*.83+.2),nr=1.-smoothstep(.008,.035,fg); vec2 u=(n>.52?mat2(.8,.6,-.6,.8):mat2(.3,-.954,.954,.3))*p*vec2(13.,31.); u.x+=h11(floor(u.y))*7.; float c=par>.75?mix(.5,h21(floor(u)),nr):.5;
    alb=desat(alb,.48)*(.60+.55*c)*(.74+.42*n)*(.66+.34*l+.30*q); if(par>.75) alb=mix(alb,vec3(.16,.13,.10),smoothstep(.62,.85,c)*.25*nr); rough=.95; wrap=.2; if(hi) N=bump(N,c*.6*nr+n*.5+m*.3,par>.75?.010:.005); alb*=mix(1.,.62,uWet);
  } else if(id==25){                               // grass: clumps, blades close by, worn paths and fallen leaves
    vec2 p=vP.xz; float bl=1.-smoothstep(.006,.03,fg),lb=log2(fg)+8.,thin_=0.;
#ifdef TOWN
    thin_=abs(px_.x*py_.y-px_.y*py_.x)/max(max(length(px_),length(py_)),1e-6);      // the pixel's narrow side. The fine grain has no broad part, see makeNoise: under a pixel of some 30 texels it is .5
#endif
    float l=nw(p*.021,lb-5.57),q=nw(p*.13+.3,lb-2.94),g=thin_<.03?texture(uNoise,p*1.9).b:.5,b=bl>0.?ns(p*vec2(2.7,2.1)):.5; alb=desat(alb,.50)*vec3(1.04,1.,.90)*(.50+.36*l+.26*q)*(.72+.56*g)*mix(vec3(.94,1.,.88),vec3(1.20,1.02,.78),smoothstep(.30,.72,nw(p*.037+.6,lb-4.76))); alb*=mix(1.,.62+.75*b,bl); float dry=smoothstep(.62,.80,nw(p*.05+.13,lb-4.32)+.18*(q-.5)); alb=mix(alb,vec3(.170,.135,.085)*(.7+.6*q),dry*.60);
    vec2 li=vec2(0.); float lf=0.; if(fg<.2){ vec2 lp=p*3.1; li=floor(lp); vec2 lo=h22(li+5.),lv=(fract(lp)-.25-.5*lo)*mat2(cos(lo.x*6.),sin(lo.x*6.),-sin(lo.x*6.),cos(lo.x*6.)); lf=step(.72,h21(li+1.)+.30*(nw(p*.06,lb-4.06)-.5))*smoothstep(.17+fg*3.,.14,length(lv*vec2(1.,1.8)))*(1.-smoothstep(.05,.2,fg)); }
    if(uSeas.y+uSeas.z>.5){ float gl=lum(alb),field=smoothstep(1.0,1.25,vC.r/max(vC.g,1e-3)); alb=mix(alb,LAWN*gl,.80-.45*field); lf*=.04; }
#ifdef TOWN
    else lf*=uYear.x>200.?smoothstep(278.,308.,uYear.x):.35;
#endif
      // a field keeps some of its straw
#ifdef TOWN
    { float green=uSeas.y+uSeas.z,cl=thin_<.1?texture(uNoise,p*.55+.2).b:.5; alb*=green>.5?mix(1.,.62,smoothstep(1.0,1.25,vC.r/max(vC.g,1e-3))):.66; alb*=(.58+.52*cl+.32*texture(uNoise,p*.23+.6).r)*mix(1.,.50+g,bl);      // clover, tufts, a mower's uneven work
      float bare=smoothstep(.60,.74,nw(p*.083+.37,lb-3.59)*.7+q*.3)*.45; if(par>.2) bare=max(bare,.62*smoothstep(.9,.05,uv.y+(texture(uNoise,p*.35).r-.5)*1.3)); alb=mix(alb,vec3(.088,.074,.034)*(.6+.8*g),bare*(green>.5?.75*uSeas.y+.25:.3)); }      // straw in July, first of all along the hot kerb
    if(fg<.2) alb*=1.+(fg<.05?(texture(uNoise,p*.31).b-.5)*.90*(1.-smoothstep(.012,.05,fg)):0.)+(texture(uNoise,p*.083+.4).b-.5)*.55*(1.-smoothstep(.05,.2,fg));      // tufts, down to where a pixel swallows them
    float farm=smoothstep(1.08,1.18,vC.r/max(vC.g,1e-3)); if(farm>0.){      // farmland by the day of the year: bare earth in rows, corn or beans from the middle of June, stubble once it is in
      float d=uYear.x,row=mix(.5+.5*sin((p.x*.31+p.y*.95)*8.27+(q-.5)*1.5),.5,smoothstep(.06,.25,fg)),crop=smoothstep(158.,196.,d)*(1.-smoothstep(262.,290.,d)),cut_=smoothstep(262.,290.,d);
      vec3 soil=vec3(.098,.074,.050)*(.62+.55*row),s=mix(mix(soil,vec3(.048,.078,.020)*(.55+.75*row),crop*(.55+.45*row)),mix(soil,vec3(.200,.155,.085),.35+.45*row),cut_);
      alb=mix(alb,s*(.70+.34*l+.30*q)*(.62+.76*g),farm); lf*=1.-farm; }
    float mud=smoothstep(.74,.24,rough+(q-.5)*.30+(texture(uNoise,p*.9).b-.5)*.34); if(mud>0.){ alb=mix(alb,mix(vec3(.092,.074,.050),vec3(.050,.040,.028),smoothstep(.45,.12,rough))*(.55+.5*l+.3*q)*(.55+.9*g),mud*.93); lf*=1.-.7*mud;
      float peb=mud*smoothstep(.52,.66,ns(p*.043+.7)*.62+ns(p*.19)*.38); if(peb>0.){ float s_=texture(uNoise,p*1.7).b,t_=texture(uNoise,p.yx*.63+.2).r; alb=mix(alb,mix(vec3(.105,.098,.084),vec3(.225,.212,.185),smoothstep(.35,.68,s_))*(.55+.8*t_)*mix(1.,.55,smoothstep(.45,.12,rough)),peb*.9); } }      // the edge of a creek: bare earth, wet where the water stands. Given in place of roughness, which is blended between corners
#endif
    alb=mix(alb,mix(vec3(.36,.20,.03),vec3(.30,.09,.02),h21(li+9.)),lf*(par>.05&&par<.15?0.:.9)); rough=.92; wrap=.25; if(par>.05&&par<.15) Ng=vec3(0.,1.,0.),wrap=.5; else if(hi) N=bump(N,(b+g)*bl*.5+q*.5,.02*bl+.004);      // .1: a blade, see turf.h, lit as the lawn it stands in
    alb*=mix(1.,mix(.72,.88,uNight),uWet)*(1.+.8*uNight);
#ifdef TOWN
  } else if(id==26&&par>.4){                       // crushed stone beside a country road; the strip along its outer edge is half grown over
    vec2 p=vP.xz; float g=texture(uNoise,p*2.3).b,m=ns(p*.19),w=texture(uNoise,p*.47+.3).r; alb*=(.34+.24*m+.40*g)*mix(vec3(1.05,1.,.93),vec3(.96,1.,1.04),w); float weed=smoothstep(.60,.72,w*.6+m*.4)*.45; if(par>.7) weed=max(weed,smoothstep(.75,.30,uv.y+(w-.5)*1.1+(m-.5)*.6));
    vec3 gr=uSeas.y+uSeas.z>.5?LAWN*.105+vec3(.022,.024,.013):vec3(.066,.060,.036); alb=mix(alb,gr*(.55+.9*g),weed); rough=.95; if(hi) N=bump(N,g*close,.006);
#endif
  } else if(id==26){                               // rock: weathered beds that tilt a little, broken by joints, with stains running down and lichen on the ledges
    vec3 an=pow(abs(N),vec3(6.)); an/=an.x+an.y+an.z; vec2 h=vec2(ns(vP.xz*.013),ns(vP.zy*.017+.4))-.5; float bed=vP.y+dot(vP.xz,vec2(.07,-.05))+h.x*3.5+h.y*1.5,along=vP.x*.75-vP.z*.66,b1=floor(bed/1.35+.35*h.y),s1=h11(b1*1.7+3.),fy=fract(bed/1.35+.35*h.y);
    float g=an.x*texture(uNoise,vP.zy*.75).b+an.y*texture(uNoise,vP.xz*.75).b+an.z*texture(uNoise,vP.xy*.75).b,m=an.x*ns(vP.zy*vec2(.11,.17))+an.y*ns(vP.xz*.12)+an.z*ns(vP.xy*vec2(.11,.17)),f=an.x*ns(vP.zy*vec2(.62,.85)+.3)+an.y*ns(vP.xz*.66+.3)+an.z*ns(vP.xy*vec2(.62,.85)+.3); float wd=2.2+3.*h11(b1+9.),jx=along/wd+s1*7.+(m-.5)*.5,jt=smoothstep(.030+fg*.3,.0,abs(fract(jx)-.5)*step(.35,h21(vec2(floor(jx+.5),b1)))+.0)*(1.-an.y),lb=smoothstep(.10,.0,min(fy,1.-fy)*1.35)*(1.-an.y),blk=h21(vec2(floor(jx+.5),b1+5.));
    alb=desat(alb,.75)*(.62+.42*m+.34*f)*(.78+.44*g)*mix(.86,1.12,blk*.7+.3*s1)*mix(vec3(1.04,.99,.94),vec3(.96,1.,1.04),s1); alb*=1.-.50*jt; alb*=1.-.22*lb; float run=ns(vec2(along*.42,vP.y*.021)); alb*=mix(1.,.66,smoothstep(.52,.78,run)*(1.-an.y)); alb=mix(alb,vec3(.17,.17,.115)*(.6+.8*g),smoothstep(.50,.74,f*.45+m*.35+.32*(N.y-.25))*.55); alb=mix(alb,vec3(.16,.135,.095)*(.6+.8*f),smoothstep(.70,.95,N.y)*.55); alb*=mix(1.,.6,uWet); rough=mix(.90,.45,uWet*.8);
    if(hi) N=bump(N,(m*1.3+f*.9+g*.25+blk*.5)*(1.-smoothstep(.12,.9,fg))-jt*.5-lb*.45,.085*(1.-smoothstep(.15,1.2,fg)));
  }
#endif

#ifdef P_CUT
  float edge=smoothstep(.10,.22,abs(dot(normalize(cross(dFdx(vE),dFdy(vE))),V)));      // before the first GONE: a neighbour that is gone has no slope to give
  if(id==6&&rough<.02){                            // glass of a mirror: his own show what is behind him
    if(uRearOn>.5&&length(vP-uCam)<3.6){ vec2 x=dFdx(uv),y=dFdy(uv); alb=vec3(0.); rough=1.; spec=0.;
      emi=.23*(textureLod(uRear,uv+x*.12+y*.38,0.).rgb+textureLod(uRear,uv-x*.38+y*.12,0.).rgb+textureLod(uRear,uv-x*.12-y*.38,0.).rgb+textureLod(uRear,uv+x*.38-y*.12,0.).rgb); }
    else { alb=vec3(.02); emi=ENV(reflect(-V,N),.05)*.8; rough=.5; }
  } else if(id==6){                                // printed signage
    vec4 t=texture(uAtlas,vec3(fract(uv.x),uv.y,floor(uv.x))); alpha=t.a; if(alpha<.35) GONE; alb=desat(t.rgb,.90)*vC.rgb*.90; emi=alb*em; if(abs(par-.239)<.002) emi*=indoorLight(vP); alb*=.80+.3*ns(vP.xz*.4+vP.y*.3); if(par>.5) alpha=1.; if(rough<.68&&dot(vN.xyz,V)<0.){ alb=vec3(.115,.118,.122)*(.7+.6*ns(vP.xz*.9+vP.y*1.7)); emi=vec3(0.); } rough=.55;      // from behind: plain sheet metal; cloth (rough) shows through
  } else if(id==12){                               // foliage: cards cut out by a picture of twigs, lit as one soft crown
    vec2 dx=dFdx(uv),dy=dFdy(uv); bool leafy=par<.75&&alb.b<alb.g*.95;
#ifdef TOWN
    float own=float((vId>>16)&255)/255.; vec2 life=par<.75?leafLife(uYear.x,own):vec2(1.,0.); float bare=life.x<.12?1.:0.;
#else
    float bare=uSeas.w;
#endif
    float lay=leafLayer(par,length(dFdx(vP))/max(length(dx),1e-7),bare); if(par>.15&&par<.4&&uSeas.y+uSeas.z+uSeas.w>.5) GONE; vec4 t=textureGrad(uLeaf,vec3(leafUV(uv,par),lay),dx,dy);
#ifdef TOWN
    if(par<.75&&bare<.5) t.a-=leafLess(t.b,life.x);
#else
    if(uSeas.z>.5&&leafy) t.a-=.10;
#endif
    alpha=clamp((t.a-.5)/max(fwidth(t.a),.02)+.5,0.,1.); if(lay==8.) alpha=mix(alpha,min(t.a*(PACK?2.3:1.6),1.),smoothstep(.5,1.1,length(dx)*512.)); if(alpha<.02) GONE;
    float sh=t.r*1.35+.10,hue=t.g-.5; float old_=clamp((alb.r/max(alb.g,1e-3)-.6)*.55,0.,1.);      // old_: how far it had turned, which tells one tree from the next
#ifdef TOWN
    if(leafy&&bare<.5){
      float k=fract(own*7.31); vec3 fall=k<.30?vec3(.200,.135,.022):k<.56?vec3(.128,.116,.024):k<.76?vec3(.130,.070,.024):k<.88?vec3(.200,.088,.018):vec3(.150,.036,.016);
      alb=mix(mix(vec3(.041,.069,.029),vec3(.064,.087,.035),old_),vec3(.105,.145,.042),.75*(1.-smoothstep(122.,165.,uYear.x)));
      if(fract(own*3.7)>.94&&uYear.x<136.) alb=mix(vec3(.62,.36,.42),vec3(.66,.62,.60),step(.5,t.g));      // crab apples and magnolias
      alb=mix(alb,fall,clamp(life.y*1.5-t.g*.5,0.,1.)); hue*=mix(.4,.8,life.y);
    }
    if(leafy&&bare>.5) alb=vec3(.062,.052,.044);
#else
    if(leafy&&uSeas.y>.5) alb=mix(vec3(.050,.112,.022),vec3(.088,.145,.026),old_);
    if(leafy&&uSeas.z>.5){ alb=mix(vec3(.125,.215,.040),vec3(.170,.235,.060),old_); if(old_>.80&&h21(floor(uv)*1.7+floor(t.g*5.))>.42) alb=mix(vec3(.72,.40,.47),vec3(.74,.68,.66),step(.5,t.g)); }      // the reddest ones flower
    if(leafy&&uSeas.w>.5) alb=vec3(.105,.082,.066);
#endif
#ifdef TOWN
    if(leafy&&((vId>>30&1)!=0||abs(par-.70)<.02||abs(par-.55)<.02||abs(par-.05)<.02)&&bare<.5) alb=vec3(.060,.018,.024),hue=0.;      // the dark red maple of every other street, see redTree()
    if(lay>10.5){ float g=smoothstep(128.,168.,uYear.x)*(1.-smoothstep(250.,292.,uYear.x)); alb=mix(vec3(.205,.160,.092),vec3(.092,.118,.040),g*(1.-.35*t.g)); if(t.g>.97) alb=mix(vec3(.190,.150,.100),vec3(.120,.082,.062),smoothstep(200.,235.,uYear.x)*(1.-smoothstep(290.,340.,uYear.x))); hue=0.; sh*=mix(.38,1.,smoothstep(0.,.65,uv.y)); }      // green for a summer only, straw the rest of the year
    if(par<.75) sh*=mix(.76,1.,smoothstep(.15,1.05,length(vN.xyz)))*mix(.82,1.,smoothstep(-.75,.45,vN.y));      // little light gets into a crown or under it
#endif
    alb=desat(alb,.86)*mix(vec3(1.),vec3(1.22,.96,.62),hue*(1.-.6*max(uSeas.y,uSeas.z)))*sh*(.60+.62*t.b); if(uSeas.x>0.) alb=mix(alb,leafy?vec3(.60,.59,.57):vec3(.62,.66,.72),uSeas.x*(leafy?(PACK?.04:.13)*smoothstep(.45,.75,t.r)*smoothstep(-.2,.5,vN.y):.75*smoothstep(.45,.8,N.y))); N=normalize(vN.xyz+vec3(0,.25,0)+V*.6*max(1.-length(vN.xyz),0.)); wrap=.45; rough=.72; spec=.03; alb*=mix(1.,.8,uWet);
#ifdef TOWN
#define THROUGH .40
#else
#define THROUGH .62
#endif
    float back=max(dot(-N,uSun),0.)*.55+pow(max(dot(-V,uSun),0.),4.)*.8; if(uSunCol.g>.002) emi+=alb*vec3(1.05,1.,.55)*uSunCol*back*shadowAt(vP+uSun*.35,uSun)*THROUGH;      // the sun shining through
  } else {                                         // chain link
    vec2 g=vec2(uv.x+uv.y,uv.x-uv.y)/.085; vec2 f=abs(fract(g)-.5); float d=.5-max(f.x,f.y); float k=fw/.085;
    // Yard wire stays fine even as the holes grow smaller than a pixel.
    if(par>.5) alpha=mix(clamp((.043-d)/k+.5,0.,1.),.19,smoothstep(.14,.46,k));
    else alpha=mix(1.-smoothstep(.10,.10+k*1.4,d),.36,smoothstep(.5,1.4,k));
    if(alpha<.06) GONE; metal=.7; rough=.45;
  }
#endif
#ifdef P_CUT
  if(id==12){ alb*=PACK?pow(vC.a,.75):vC.a; emi*=PACK?pow(vC.a,.75):vC.a; if(par>.6&&par<.96){ alpha*=edge; if(alpha<.02) GONE; } }      // boughs of a tree: how deep inside they are; seen from the edge one would be a streak
#ifdef COVER
#undef out_
  oC=out_(vec3(0.),alpha); return;
#endif
#endif
#ifdef P_PANE
  if(par>.99){
    oC=out_(vec3(.004),.69*exp(-2.6*dot(uv,uv))); return;
  }
  if(par>.88){
    vec3 r=reflect(-V,N);
    vec2 g=abs(fract((vP.xz+r.xz*clamp((4.+uArcade.z-vP.y+(uConcourse.y<0.&&vP.y>uArcade.z+5.?-uConcourse.y:0.))/max(r.y,.01),0.,27.))/4.27)-.5);
    float lamp=exp(-260.*dot(g,g))*smoothstep(.06,.22,r.y);
    float f=pow(1.-clamp(dot(V,N),0.,1.),4.);
    oC=out_(vec3(.21,.28,.31)*uGain*(.025+uArcade.w)*(.94+f+lamp*10.),.16+.38*f+.2*lamp); return;
  }
  { vec3 R=reflect(-V,N); float F=.06+.94*pow(1.-clamp(dot(N,V),0.,1.),5.); vec3 c=mix(alb*.25*uPal[16].w,ENV(R,.05),F),dl=vec3(0.),sl=dl; lamps(vP,N,V,.15,0.,dl,sl); c+=uSunCol*pow(max(dot(R,uSun),0.),700.)*5.*shadowAt(vP,N)+sl*.6; oC=out_(c,clamp(F+.16+par,0.,1.)); return; }      // clear panes, blended
#endif

#if defined(P_BODY)
  emi=vec3(0.); float cover_=1.; int kind_=(vId>>8)&255;
  // A thin triangle on a bent joint can turn inside out. Skin always has an outside.
  if(id==34 && kind_<2){
    N=normalize(vN.xyz);
    Ng=N;
  }
  if(id==34) person(uv,kind_,int(vC.a*255.+.5),(vId>>16)&255,vU,alb,rough,spec,wrap,clear,N,hairT,cover_);
  else if(id==31){ float f=vC.a; int fab=(vId>>8)&255; wrap=.26; if(fab>130){ rough=.85; spec=.03; wrap=.1; shoe(uv,fab,alb,rough,spec,N); } else { wrap=.14; wear(uv,fab,f,alb,N); rough=fab>115?.66:.95; spec=fab>110?.034:.028; int g=(vId>>16)&255; if(g>0){ float w=max(max(fwidth(uv.x),fwidth(uv.y)),.0002),h; if(w<.05){ garment(uv,g,vU,w,alb,rough,h); if(hi) N=bump(N,h*(1.-smoothstep(.003,.010,w)),1.); } else if((g&15)==2||(g&15)==10) alb*=(g>>4)==1?.52:(g>>4)==5?.70:1.; } } }
  else if(id==32){                                 // hair: strands along uv.y, shining across them. Grey hair is dark and white strands side by side. From 8 on it is a lock, see hairMesh, and ends strand by strand
    bool gone_=false; if(uv.y>7.5){ float t=uv.y-8.,s=texture(uNoise,vec2(uv.x*2.9,t*.035)).b*1.5-.25; gone_=s<smoothstep(.42,1.04,t)*close; uv.y=t*.055; }
    float s1=texture(uNoise,vec2(uv.x*2.3,uv.y*.055)).b,s2=ns(vec2(uv.x*1.6+uv.y*.10,uv.y*.11)); float s3=ns(vec2(uv.x*4.3+uv.y*.35,uv.y*.33)); alb*=mix(1.,(.36+.66*s1+.36*s2)*(.66+.62*s3),close); wrap=.10; { float mn=min(alb.r,min(alb.g,alb.b)),mx=max(alb.r,max(alb.g,alb.b)); alb*=mix(1.,.90+.42*smoothstep(.35,.65,s1),smoothstep(.70,.85,mn/(mx+1e-4))*smoothstep(.05,.10,mx)*close); } hairT=dFdx(vE)*dFdy(uv.x)-dFdy(vE)*dFdx(uv.x); hairT=dot(hairT,hairT)>1e-20?normalize(hairT):vec3(0.,1.,0.); hairT=normalize(hairT+N*(s1-.5)*.7); if(hi) N=bump(N,(s1+s3*1.6)*close,.0016);  rough=.6; spec=.03; if(gone_) GONE; }
  else { int f1=(vId>>8)&255; wrap=.22; float l=smoothstep(.03,.40,alb.g); alb=desat(alb,mix(.76,.84,l))*mix(1.02,.55,l); int f3=int(vC.a*255.+.5); rough=.52; spec=.028; if((f1&1)!=0) face(uv,f1,(vId>>16)&255,f3,int(vU*255.+.5),alb,rough,clear,N); else { uv+=vE.xz*.002+vE.yy*.001; float w=max(fwidth(uv.x),fwidth(uv.y)),nr=1.-smoothstep(.001,.005,w),n=ns(uv*6.1),p=texture(uNoise,uv*23.).b; alb*=vec3(1.,.985,.975)*(.90+.14*ns(uv*.9)+.10*n); alb=mix(alb,alb*vec3(1.05,.88,.86),.55*smoothstep(.45,.75,n)); if(hi) N=bump(N,(p+n*.6)*nr,.00025); } }
#ifdef COVER
  oC=vec4(0.,0.,0.,cover_); return;
#endif
#elif defined(P_BASE)
  if(id==7){                                // metal; param = bare metal amount
    metal=par; float s=ns(uv*vec2(.7,3.)); rough=clamp(rough*(.75+.5*s),.05,1.); alb*=.82+.3*s;
    alb=desat(alb,.82)*mix(.92,1.,par); clear=(1.-par)*.35;
    // Rust belongs to weathered steel (the bins in service lanes), never to all painted metal.
    if(abs(par-.23)<.003){
      float rust=smoothstep(.78,.93,ns(uv*vec2(1.2,.6)+vP.zx*.043)*.65+ns(uv*vec2(4.,1.3))*.45);
      alb=mix(alb,vec3(.12,.065,.04),rust*.25); clear*=1.-rust;
    }
  } else if(id==8||id==9){                         // planks / skate-lite plywood
    if(id==8&&par>.5){ float br=ns(uv*vec2(1.7,.30)); alb*=.45+1.0*br; rough=.95; if(hi) N=bump(N,br*close,.010); }      // bark: furrows running up the trunk
    else { float w=id==8?.14:1.22; float k=floor(uv.y/w); float f=fract(uv.y/w); vec2 q=vec2(uv.x*.35+h11(k)*7.,uv.y*(id==8?3.5:1.2)); float gr=ns(q)*.7+ns(q*vec2(3.,4.))*.3;
    alb=desat(alb,.86)*(.62+.55*gr)*(id==8?.82+.3*h11(k+2.):1.); float j=pline(uv.y/w,.004/w,f2.y/w); alb*=1.-.65*j; rough=id==8?.75:.55; if(hi) N=bump(N,gr*close-j,.0016);
    if(id==9){ float sc=smoothstep(.56,.72,texture(uNoise,uv*vec2(.12,1.9)).r); alb=mix(alb,alb*.58,sc*.5); alb*=1.-.35*smoothstep(.55,.8,ns(uv*.17+.2)); } }
  } else if(id==11){ float w=ns(uv*2.3); alb=desat(alb,.94)*(.88+.10*w+.08*ns(uv*7.1)); wrap=.30; rough=.95; spec=.03;           // cloth
  } else if(id==16){                               // neon, lamps
    emi=alb*(em+1.5*uGain);
    if(par>.99){ emi*=uStreetLamps*power(vP.xz); alb=vec3(.28,.30,.31); }      // streetLampGlass: dull diffuser under the light
    else if((vId>>26&1)!=0) emi*=power(vP.xz);
  } else if(id==17){                               // car paint under clear coat. Some colours carry flakes, all carry dust near the sills and streaks where the rain ran down
    vec3 b=vB; float sat_=max(alb.r,max(alb.g,alb.b)),fl=(vId>>24&1)!=0?step(sat_,.62):0.; clear=1.; rough=max(rough,.42); alb=desat(alb,.94)*(.80+.08*ns(vP.xz*.5));
    float dust=smoothstep(.85,.22,b.y)*(.45+.55*ns(b.xy*vec2(.7,1.3)+b.z)),run=smoothstep(.50,.95,ns(vec2(b.x*2.1+b.z*1.7,b.y*.16+.3)))*smoothstep(.55,.25,abs(N.y)); dust=max(dust,run*.30)*mix(.45,1.,smoothstep(.02,.22,lum(alb)));
#ifdef TOWN
    dust*=.35*(1.-uSeas.w);      // the veil below has taken its place
#endif
#ifndef P_BODY
    if(vKit>0) coat(b,N,V,alb,rough,metal,clear);
#endif
    alb=mix(alb,vec3(.13,.115,.10),dust*.42); clear*=1.-dust*.62;
#ifdef TOWN
    { vec3 nb=normalize(cross(dFdx(b),dFdy(b))+vec3(1e-12)); float px=length(fwidth(b)),side_=smoothstep(.5,.8,abs(nb.z)),back=step(b.x,-.6)*smoothstep(.45,.8,abs(nb.x)),sp=mix(texture(uNoise,b.xy*vec2(1.1,1.6)+b.z*.7).b,.5,smoothstep(.02,.12,px));
      // A veil without spots: thick on the sills, thrown up behind each wheel and drawn out backwards by the wind, and what swirls behind the car on its tail
      vec2 e=uv.x>50.?uv-100.:vec2(9.); vec2 plume=smoothstep(.12,.50,e)*exp(-max(e-.5,0.)*.85)*(1.-smoothstep(.12+.08*e,.55+.24*min(e,vec2(1.6)),vec2(b.y)))*side_;
      float drawn=ns(vec2(b.x*.55+b.z*.3,(b.y+.16*b.x)*9.)),low=1.-smoothstep(.10,1.05,b.y+(ns(vec2(b.x*.9,b.z*.9+3.))-.5)*.12); low*=low;
      float f=max(.62*low+.95*max(plume.x,plume.y)*(.72+.45*drawn),back*(.78-.42*smoothstep(.5,1.5,b.y))*(.9+.2*drawn))+.08*(1.-.75*smoothstep(.7,1.7,b.y)); f*=1.-.72*smoothstep(.5,.8,abs(nb.y)); f=clamp(f*(mix(.08,.50,par*par)+uSeas.w*(.72+.18*par))*(.90+.20*sp)*(1.-.45*uRain),0.,.90);      // brown dust, in winter dried salt
      float pale=smoothstep(.05,.45,lum(alb)); alb=mix(alb,mix(vec3(.130,.114,.094),mix(vec3(.262,.268,.274),vec3(.158,.158,.156),pale),uSeas.w)*mix(1.,.42,uWet),f); clear*=1.-.85*f; rough=mix(rough,.9,f);
      if(uWet>.15&&px<.007){ vec2 p=(abs(nb.y)>.5?b.xz:abs(nb.x)>.6?b.zy:b.xy)*85.; float h=0.; for(int k=0;k<2;k++){ vec2 g=floor(p),e=h22(g+float(k)*17.),d=fract(p)-.5-(e-.5)*.55; float r=.10+.24*e.x*e.y+.06*e.x; h=max(h,step(h21(g+float(k)*5.+3.),.75*uWet)*sqrt(max(1.-dot(d,d)/(r*r),0.))*r); p=p*.57+vec2(3.7,1.9); } if(hi) N=bump(N,h*smoothstep(.007,.002,px),.011); alb*=1.-.25*step(.02,h); }      // water stands on wax in beads
    }
#endif
    if(hi&&fl>0.){ alb*=mix(.74,1.22,pow(clamp(dot(N,V),0.,1.),1.4)); metal=.38; rough=.38; float c0=smoothstep(.0035,.0012,length(fwidth(b))); if(c0>0.) alb*=1.+c0*(1.1*step(.955,h21(floor(b.xy*620.)+floor(b.z*620.)*7.))-.05); }
    if((vId>>25&1)!=0){                      // bent: the folds again, sharp to the pixel, scuffs where something rubbed, and a little bare metal where a fold is sharp enough to crack the paint
      vec4 f=folds(b); vec3 k=max(vK-.015,0.); float bent=smoothstep(.01,.06,vN.w),dm=min(k.x+k.y+k.z,1.); if(hi) N=bump(N,crease(f,k)*bent,.8);
      float n=ns(b.xy*.42+b.z*.31),m=ns(b.zy*1.3+b.x*.9),near=smoothstep(.10,.42,vN.w),rub=near*smoothstep(.55,.72,n*.5+m*.5+dm*.10),lines=ns(vec2(b.x*.55+b.z*.5,b.y*4.6)); rub*=smoothstep(.40,.64,lines)*.9+.1;
      vec4 e4=smoothstep(vec4(.80),vec4(.985),abs(f))*vec4(k.x+k.z*.5,k.x+k.z*.5,k.x*.6,k.y); float crack=max(max(e4.x,e4.y),max(e4.z,e4.w)); crack=smoothstep(.16,.46,crack*(.35+1.3*m)*smoothstep(.42,.60,n+dm*.12));
      vec3 mark=mix(vec3(.115,.11,.105),vec3(.05,.047,.044),smoothstep(.03,.30,lum(alb))); alb=mix(alb*mix(1.,.80,smoothstep(.05,.7,dm)),mark,rub*.62); alb=mix(alb,vec3(.20,.195,.19),crack*.75); metal=max(metal,crack*.55); clear*=1.-.80*max(rub,crack); rough=mix(rough,mix(.66,.42,crack),max(rub,crack)); }
  } else if(id==18){ wrap=.25; rough=.6; alb=desat(alb,.95)*.80;            // skin of what is no person: hands of a statue, a waiter behind glass
  } else if(id==20&&par>.05&&par<.25){    // rolls of roofing felt and patches of gravel
    vec2 bay=vec2(1.05,8.4),q=uv/bay,df=f2/bay;
    q.y+=floor(q.x)*.37;
    float seam=max(pline(q.x,.022,df.x),pline(q.y,.004,df.y)),g=texture(uNoise,uv*.38).b;
    float damp=ns(uv*.021)*.63+ns(uv*.111)*.24+g*.13;
    if(par>.18) alb=mix(alb,vec3(.21,.078,.029),smoothstep(.55,.72,damp));
    alb*=mix(.85+.3*h21(floor(q)),1.,smoothstep(.12,.72,fw))*(.51+.88*damp)*(.48+1.04*g)*(1.-.43*seam);
    if(hi) N=bump(N,(g-.46*seam)*(1.-smoothstep(.04,.18,fw)),.005);
    rough=.94;
  } else if(id==20){ float g=texture(uNoise,uv*.9).b,l=ns(uv*.07); if(par>.25) alb*=(.93+.14*l)*(.86+.28*g)*(1.-.28*pline(uv.y/.14,.10,f2.y/.14)*(1.-smoothstep(.04,.12,f2.y))); else alb*=(.6+.6*l)*(.8+.4*g); rough=.95;      // par: shingles in courses, else tar
  } else if(id==21&&par>.75){ float f=fract(uv.y/.13),k=smoothstep(.022,.007,f2.y); alb*=(1.-.34*pline(uv.y/.13+.07,.075,f2.y/.13))*(1.-.10*(f-.5)*smoothstep(.10,.03,f2.y))*(.94+.10*ns(uv*.31)); if(hi) N=bump(N,(1.-f)*k,.003*(1.-smoothstep(.02,.08,fw))); rough=.8;      // boards of siding, each in the shade of the one above
  } else if(id==21){ float f=fract(uv.y/.09),k=smoothstep(.045,.012,f2.y); f=sqrt(max(4.*f*(1.-f),0.)); alb*=mix(.92,.52+.48*f,k); if(hi) N=bump(N,f*k,.004*(1.-smoothstep(.02,.08,fw))); metal=.35; rough=.5;
  } else if(id==23){ rough=.9; alb*=.8+.4*texture(uNoise,uv*2.).b;
  } else if(id==24){ float g=texture(uNoise,uv*9.).b; alb*=.6+.9*g; rough=.95; }
#ifdef TOWN
  if((vId>>30&1)!=0&&id==0&&rough>.70&&hi){ float px=length(fwidth(vB)),k=smoothstep(.0035,.0008,px); if(k>0.) N=bump(N,texture(uNoise,(vB.zx+vB.yy*vec2(.6,1.))*5.5).b*k,.0016); }      // grain of dashboards and door cards
  if((vId>>30&1)!=0&&id==0&&rough<.32){      // lamps and black plastic with a shine. Behind red and amber glass small prisms, that seem to lie deeper as one goes by
    clear=.8; float mx=max(alb.r,.001); if(alb.r>.02&&alb.b<mx*.45){ float px=max(fwidth(vB.z),fwidth(vB.y)); vec2 p=vec2(vB.z+vB.x*.6,vB.y)+vec2(dot(V.xz,vec2(1.,-1.)),V.y)*.018; vec2 e=abs(fract(p*vec2(84.,64.))-.5)*2.; float k=(1.-max(e.x,e.y)); alb*=mix(.66+.9*k*k,.85,smoothstep(.003,.009,px)); }
  }
  if((vId>>30&1)!=0&&id!=12){ float f=smoothstep(.60,.15,vB.y)*(.18+uSeas.w*.42)*(.5+.9*ns(vB.xy*vec2(1.3,2.1)+vB.z*.9))*(1.-.45*uRain); alb=mix(alb,mix(vec3(.115,.102,.085),vec3(.27,.275,.28),uSeas.w)*mix(1.,.42,uWet),min(f,.8)); rough=mix(rough,.92,f); }      // tyres, sills and rims of a car
#endif
#endif

#if defined(P_BASE)||defined(P_WALL)||defined(P_GROUND)||defined(P_RICH)
  bool dry_=(id==2||id==3)&&par>.97||(id==19||id==26||id==8)&&par>.15&&par<.25; if(dry_){ wet=vec3(0.); film=vec3(0.); }
#if defined(P_BASE)&&defined(TOWN)
  bool heap=id==0&&abs(par-.5)<.01;
  if(heap){ vec2 p=vP.xz+vP.y*vec2(1.3,1.1); float a=ns(p*.35),b=ns(p*1.3+.3),c=texture(uNoise,p*1.9).b; alb*=(.62+.42*a+.34*b)*(.80+.40*c); alb=mix(alb,vec3(.076,.078,.082),smoothstep(.66,.80,b*.6+c*.5)*smoothstep(.55,.25,lum(vC.rgb))*.7); wrap=.30; rough=.86; if(hi) N=bump(N,b*.8+c*.25,.10*(1.-smoothstep(.02,.12,fg))); }      // ploughed snow, see Kit::townBanks: crumbs, and what the road gave it
#else
  const bool heap=false;
#endif
#ifdef P_GROUND
  vec2 swept_=(id==2||id==19)&&!dry_&&Ng.y>.6?sweptAt(vP.xz+(vec2(ns(vP.xz*.21),ns(vP.zx*.21+.4))-.5)*.5,vP.y):vec2(0.);
  if(uSeas.x<=.01) film.x=max(film.x,.9*swept_.x*(1.-wet.y)),alb*=1.-.22*swept_.x;      // washed
#endif
  if(!sheet&&!heap&&uSeas.x>.01&&(vId>>26&1)!=0&&Ng.y>.40&&(rough>(id==7?.65:.56)||id==2||id==19)&&!dry_){      // snow (none on a street, pavement or track under a lid, see drape() in kit_town.inc): deep on lawns and roofs, trodden on pavements, ploughed off the roads. Smooth floors are indoors
    vec2 p=vP.xz; float a=ns(p*.047),b=ns(p*.21+.3),c=texture(uNoise,p*1.1).b,n=a*.5+b*.35+c*.15,k,dirt=0.,lump=PACK?nsl(p*.9,max(log2(fg)+7.8,0.))*.6+nsl(p*2.3+.2,max(log2(fg)+9.2,0.))*.4:0.;
#ifdef P_GROUND
    if(id==2||id==19){ float lot=smoothstep(.055,.064,lum(vC.rgb))*step(1.5,float(id==2?2:0)); k=mix(smoothstep(.64,.74,n)*.22,smoothstep(.46,.60,n)*.78,lot); dirt=.45; alb=mix(alb,vec3(.078,.084,.094)*(.70+.6*b),uSeas.x*(id==19&&par<.5?.35:.60)); film.x=max(film.x,uSeas.x*.55*smoothstep(.62,.36,a));       // salt, and here and there it is wet
      if(id==19&&par>.5){ float t=abs(abs(abs(vUV.x)-2.05)-.78)+(b-.5)*.30,w=smoothstep(.52,.12,t)*smoothstep(.72,.40,a*.5+b*.3+c*.2); k=max(k,mix(.95,.34,w)*(.86+.14*c)*smoothstep(-.5,5.,vUV.y+(b-.5)*7.)*smoothstep(0.,1.5,vC.a*10.-abs(vUV.x)+(b-.5)*1.6)); dirt=mix(.30,.75,w); }
      if(swept_.x+swept_.y>0.){ float s_=swept_.x; k=mix(k,.10*smoothstep(.5,.8,c)+.30*smoothstep(.62,.78,n),s_); film.x=max(film.x,.35*s_*uSeas.x); k=max(k,.98*smoothstep(.25,.7,swept_.y)); dirt=mix(dirt,.55,swept_.y); } }      // a side street: driven hard, thin where the wheels run
    else { k=smoothstep(.44,.58,n)*.85; dirt=.12; alb=mix(alb,alb*.80+vec3(.022),uSeas.x); film.x=max(film.x,uSeas.x*.22*(1.-k)); }
#else
    bool flat_=Ng.y>.97&&(vP.y<.6||PACK)&&(id==14||id==26); k=id==25?.965-.5*smoothstep(.60,.72,b*.6+c*.4)*smoothstep(.55,.40,a):flat_&&id==14?(par<.25?smoothstep(.60,.72,n)*.35:smoothstep(.40,.54,n)*.90):smoothstep(.42,.68,Ng.y)*.96; if(id==0&&vC.r>.62) k=max(k,.6);
#endif
    k*=uSeas.x; vec3 sn_=PACK?mix(vec3(.55,.58,.63),vec3(.24,.23,.21),dirt*smoothstep(.75,.45,n))*(.58+.20*a+.22*b+.34*lump+.10*c):mix(vec3(.68,.72,.79),vec3(.30,.29,.28),dirt*smoothstep(.75,.45,n))*(.90+.12*a+.06*c); alb=mix(alb,sn_,k); film*=1.-k; metal*=1.-k; rough=mix(rough,.86,k); wrap=mix(wrap,.30,k); vec3 up_=vec3(0.,1.,0.); N=normalize(mix(N,up_+vec3(a-.5,0.,b-.5)*.18,k*.75)); if(hi) N=bump(N,(b*.6+c*(PACK?.12:.25)+lump*1.4)*k,(PACK?.075:.030)*(1.-smoothstep(.02,.12,fg)));
#ifdef P_WALL
    pane*=1.-k;
#endif
  }
#endif
  // ---- lighting
#ifdef P_GROUND
  float ice_=(id==2||id==19)&&!dry_?iceAt(vP.xz+(vec2(ns(vP.xz*.11),ns(vP.zx*.11+.4))-.5)*1.6,vP.y):0.;
  if(ice_>0.){ ice_*=.70+.30*texture(uNoise,vP.xz*.37).b; alb*=1.-.32*ice_; film*=1.-.6*ice_; wet.y*=1.-ice_; rough=mix(rough,.55,ice_); N=normalize(mix(N,vec3(0.,1.,0.),.8*ice_)); }      // smooth and a little darker, like a place that has not dried
#endif
  float damp=max(min(wet.x,1.),film.x), mw=0.;
  if(damp>0.){ alb*=mix(1.,.46,damp); alb=desat(alb,1.+.25*damp); rough=mix(rough,mix(.38,.27,film.x),damp*.85); spec=mix(spec,.05,damp); N=normalize(mix(N,vec3(0.,1.,0.),damp*.6+.35*film.y)); }
#if defined(P_BASE)||defined(P_WALL)
  if(uWet>0.){ float k=uWet*smoothstep(.1,.7,Ng.y+.12); alb*=1.-.35*k; rough=mix(rough,min(rough,.42),k); }
#endif
#if defined(TOWN)&&!defined(P_BODY)&&!defined(P_PANE)
  if(uStreetLamps>0.&&dist>120.&&uCityK.z>0.) far_=clamp(textureLod(uCover,(vP.xz-uCityK.xy)*uCityK.zw,4.).g*6.,.04,1.);      // no lamps, no light: fields and woods lie dark
#endif
  float ndl=dot(N,uSun);
  bool sunlight=ndl>-wrap&&uSunCol.g>.002;
#if defined(TOWN)&&defined(P_BODY)&&defined(SEEN)
  if(dist<uConcourse.x-1.&&vP.y>uArcade.z-.4&&vP.y<uArcade.z+5.-min(0.,uConcourse.y)) sunlight=false;
#endif
  float sn=sunlight?shadowAt(vP,Ng):0.,dif=max((ndl+wrap)/(1.+wrap),0.)*sn; vec3 ld=uPal[17].rgb*(lampGlow(vP)*far_*(.6+.4*N.y)),ls=vec3(0.); lamps(vP,N,V,rough,wrap,ld,ls); vec3 amb=ambient(N,vP.y);
#ifdef ROCKET_CAST
  // The photos on faces and hands already carry direct light.
  if(id==34&&(kind_==5||kind_==6)){
    float skin=kind_==6?1.:smoothstep(.035,.18,alb.r-alb.b)*smoothstep(.0,.06,alb.g-alb.b);
    dif*=1.-skin*(.22+.17*smoothstep(.07,.31,lum(alb)));
  }
#endif
  vec3 F0=mix(vec3(spec),alb,metal); vec3 dcol=alb*(1.-metal);
  vec3 H=normalize(V+uSun); float a=max(rough*rough,.012),nh=max(dot(N,H),0.),vh=clamp(dot(V,H),0.,1.),nv=clamp(dot(N,V),.03,1.); float dd=nh*nh*(a*a-1.)+1.; float D=a*a/(PI*dd*dd); float k=(rough+1.)*(rough+1.)/8.; float nl=max(ndl,0.); float G=1./((nv*(1.-k)+k)*(nl*(1.-k)+k)); vec3 F=F0+(1.-F0)*pow(1.-vh,5.);
  vec3 c=dcol*(uSunCol*dif+amb+ld)+uSunCol*F*min(D*G*.25,16.)*nl*sn+ls*mix(vec3(1.),alb*14.,metal);
  vec3 R=reflect(-V,N); vec3 Fe=F0+(max(vec3(1.-rough),F0)-F0)*pow(1.-nv,5.);
  float shine=id==12?(PACK?0.:1.):PACK&&Ng.y>.6&&metal<.3?1.-smoothstep(.45,.6,rough):rough<.86||metal>.3?1.:0.;      // what lies flat and dry out of doors shows no sky: tar lines, oil and gutters glinted like ice
#ifdef P_GROUND
  if(film.x>0.&&Ng.y>.6){ mw=(.04+.96*pow(1.-clamp(dot(normalize(mix(N,vec3(0,1,0),film.y)),V),0.,1.),mix(3.6,5.,film.y)))*mix(film.x*.95,1.,film.y)*(1.-wet.y); c*=1.-.35*film.y*film.z; }      // the reflection itself is added by the screen-space pass. Dry ground mirrors nothing, by day or night: it reads as rain or ice
  if(!hi||mw==0.||film.x<=0.)
#endif
  if(shine>0.) c+=OVER*shine*ENV(R,rough)*Fe*mix(.55,1.,metal)*(1.-rough*.55);
#ifdef P_GROUND
  if(ice_>0.) c+=vec3(.97,1.,1.02)*lum(ENV(R,.30))*(.01+.42*pow(1.-nv,4.))*ice_;      // a dull shine without the colour of the sky, seen at a flat angle
#endif
#ifdef P_BASE
  if(clear>0.){ float Fc=.04+.96*pow(1.-nv,5.); vec3 dl=vec3(0.),sl=dl; if(uGridP.w>.5) lamps(vP,N,V,.12,0.,dl,sl); c=mix(c,OVER*ENV(R,id==17?.21:mix(.05,.20,uNight)),Fc*clear); c+=(uSunCol*pow(max(dot(R,uSun),0.),420.)*5.*sn+sl)*clear; }
#ifdef P_BODY
  // Soft sky bounce on skin in the shadows, especially along the cheek and ear.
  if(id==34 && kind_<2) c+=amb*(.12*dcol+vec3(.013,.011,.009))*(1.-dif)*(.7+.55*(1.-nv));
  if(id==33||(id==34&&kind_<2)) c+=vec3(.42,.11,.05)*dcol*uSunCol*smoothstep(-.30,.12,ndl)*smoothstep(.42,.05,ndl)*sn*.18;      // light that comes out again beside where it went in
  if((id==31||(id==34&&kind_>=8&&kind_<128))&&rough>.8) c+=dcol*(amb*.55+uSunCol*sn*.16)*pow(1.-nv,3.);      // the nap of cloth catches light at its outline: what separates wool and cotton from clay
  if(dot(hairT,hairT)>.5){ float gleam=id==34?.48:.9; float th=dot(hairT,H),s=sqrt(max(1.-th*th,0.)); c+=(uSunCol*sn*smoothstep(-.2,.4,ndl)*(.030*pow(s,90.)+alb*.55*pow(s,22.))+amb*(.02+.25*alb)*sq(1.-abs(dot(hairT,V))))*gleam; }
#endif
  if((id==18||id==11||id>30)&&uNight>.01) c+=dcol*vec3(.70,.82,1.)*uNight*(.055+.24*pow(1.-nv,2.5)*max(.35+N.y,0.))*smoothstep(16.,6.,distance(vP,uCam));      // people close by never sink into the dark altogether
#endif
#if defined(P_BODY)&&defined(TOWN)
  if(uConcourse.x>0.&&vP.y>uArcade.z-.4&&vP.y<uArcade.z+5.-min(0.,uConcourse.y)){
    vec3 lamps_=vec3(1.,.94,.87)*max(.10,.36+.29*N.y-.11*N.x+.075*N.z);
    c+=dcol*lamps_*smoothstep(0.,1.,uConcourse.x)*behindDoor(vP.xz)*power(vP.xz)*uGain*indoorLight(vP)*smoothstep(0.,.44,vP.y-uArcade.z)*smoothstep(55.,24.,dist);
  }
#endif
  if(uRainP.x>0.){ float L=distance(vP,uCam); c+=dcol*vec3(1.,.93,.82)*uRainP.x*max(dot(N,V),0.)/(1.+.07*L*L); }      // the lamp on the video camera, in replays of tricks after dark
#ifdef P_GROUND
  if(wet.y>.004&&Ng.y>.6){                         // the block's puddles: a clean mirror of the scene, disturbed by drops and wheels
    vec2 p=vP.xz; vec2 g=waves(p,13.)*.0022; vec2 jp=p-uPud[1].xy+vec2(.5,.75); float jet=uNPud>1?smoothstep(2.2,.2,length(jp)):0.; if(jet>.01) g+=dropRings(p,.34,1.9)*.085*jet+waves(p*1.7,16.)*.012*jet; g+=dropRings(p,1.7,.35)*.012; if(uRain>.02) g+=dropRings(p,.5,1.6)*.05*uRain; g+=wakeRings(p)*.075; g*=1.-.8*smoothstep(.01,.08,fg);
    vec3 wn=normalize(vec3(-g.x,1.,-g.y)); float Fw=.05+.95*pow(1.-clamp(dot(wn,V),0.,1.),3.4); bool mir=hi&&abs(vP.y-uPlane)<.2;
    vec3 rf=mir?mirror(g*vec2(.75,.55)):ENV(reflect(-V,wn),.05); float s=pow(max(dot(wn,H),0.),900.)*sn; c=mix(c,c*mix(.85,.50,wet.z)*(1.-Fw)+rf*Fw+uSunCol*s*6.,wet.y);
    if(jet>.3){ float fo=smoothstep(.45,1.,jet)*smoothstep(.40,.86,nsl(p*.9+vec2(-uTime*.05,uTime*.21),.5)*.6+nsl(p*2.3-vec2(uTime*.11,uTime*.33),0.)*.4); c=mix(c,vec3(.80,.84,.86)*(uPal[8].rgb*.52+ld*.28+uSunCol*sn*.42),fo*.75*wet.y); }      // churned white where the hydrant lands
  }
#endif
#ifdef P_WALL
  c=mix(c,glass+ls*.5,pane);
#endif
#if defined(TOWN)&&!defined(P_BODY)&&!defined(P_PANE)
  if(!sheet&&uCityK.z>0.&&dist>1270.&&length(vE.xz)<2200.&&(id==12||Ng.y>.5)){      // the last tiles turn into that picture by and by, all but walls and towers
    vec2 u=(vP.xz-uCityK.xy)*uCityK.zw; float l=max(log2(max(fg,.01)/8.)-.5,0.); vec3 t=cityCol(vP.xz,textureLod(uCity,u,l),uSeas.x>0.?textureLod(uCover,u,l).r:0.); c=mix(c,t*(uSunCol*max(uSun.y,0.)*.9+ambient(vec3(0.,1.,0.),vP.y)+ld),smoothstep(1270.,1480.,dist)*(1.-smoothstep(1980.,2200.,length(vE.xz)))*.85); }      // World::FAR_DROP and the width of a tile: they stay that long when he leaves
#endif
  c+=emi;
#ifdef P_CUT
  oC=out_(c,alpha);
#elif defined(P_BODY)
  oC=out_(c,cover_);      // hair ends in single strands: how many samples it covers
#else
  oC=out_(c,mw*(1.-hazeAmt(vP)));
#endif
}
)GLSL";
// ---- helper, particle and post shaders ----

static const char *FS_DEPTH = R"GLSL(
in vec3 vP; in vec2 vUV; flat in int vId; in vec3 vE; uniform float uBare,uFull,uUnder;      // uUnder: asked what keeps off the sky and the rain; a bare crown lets most of both through, one in leaf half. uBare: in a city pack the day of the year, see leafLife. uFull: leaves only, and of those what FS_SCENE paints without a gap
uniform sampler2DArray uAtlas;
void main(){ int id=vId&255; 
#ifdef TOWN
  float par0=float((vId>>8)&255)/255.; vec2 life=id==12&&par0<.75?leafLife(uBare,float((vId>>16)&255)/255.):vec2(1.,0.); float bare=life.x<.12?1.:0.;
#else
  float bare=uBare,par0=float((vId>>8)&255)/255.;
#endif
  if(uUnder>.5&&id==12&&par0<.75&&fract(sin(dot(floor(vP.xz/1.6),vec2(12.98,78.23)))*437.5)>(bare>.5?.30:.55)) discard;
  if(uFull>.5&&(id!=12||bare>.5)) discard; if(id==13){ vec2 g=vec2(vUV.x+vUV.y,vUV.x-vUV.y)/.085; vec2 f=abs(fract(g)-.5); if(.5-max(f.x,f.y)>(par0>.5?.052:.13)) discard; }
  if(id==12){ float par=float((vId>>8)&255)/255.; vec2 dx=dFdx(vUV),dy=dFdy(vUV); vec4 t=textureGrad(uLeaf,vec3(leafUV(vUV,par),leafLayer(par,length(dFdx(vP))/max(length(dx),1e-7),bare)),dx,dy); float a=t.a;
#ifdef TOWN
    if(par<.75&&bare<.5) a-=leafLess(t.b,life.x);
#endif
    bool bough=par>.6&&par<.96; float f=fwidth(a),e=abs(dot(normalize(cross(dFdx(vE),dFdy(vE))),normalize(vE)));
    if(uFull>.5&&par>.15&&par<.4) discard; if(a<(uFull>.5?.66+.5*f:bare>.5&&bough&&par<.75?.2:.5)) discard;
    if(uFull>.5&&bough&&e<.26) discard; }
  if(id==6&&texture(uAtlas,vec3(fract(vUV.x),vUV.y,floor(vUV.x))).a<.4) discard; }
)GLSL";

// Into the shadow map close by, first: what stands far towards the sun, out of the map of 48 m. A low sun shines through whole woods, and drawing them all at a
// centimetre a texel took 20 ms. At 120 m a real shadow has an edge a metre wide, so five centimetres and a little scatter are still sharper than it should be.
static const char *FS_FARCAST = R"GLSL(
in vec2 q; uniform sampler2DArray uKeep; uniform mat4 uTo; uniform vec3 uAt;      // uTo: from this map into that one. uAt: where its texels lie in the world, so that the scatter stands still, and how near the sun counts as far
void main(){ vec2 n=q*2.-1.; vec4 t=uTo*vec4(n,0.,1.); vec2 g=floor((n-uAt.xy)*1024.); float a=h21(mod(g,911.))*6.283,b=sqrt(h21(mod(g.yx,877.)+37.));
  vec2 u=t.xy*.5+.5+vec2(cos(a),sin(a))*b*1.3/2048.; if(min(u.x,u.y)<0.||max(u.x,u.y)>1.) discard;
  float z=texture(uKeep,vec3(u,0.)).r; if(z>=1.) discard; z=z*2.-1.-t.z; if(z>uAt.z) discard; gl_FragDepth=clamp(z*.5+.5,0.,1.); }
)GLSL";

static const char *VS_FULL = R"GLSL(
out vec2 q; void main(){ q=vec2((gl_VertexID<<1)&2,gl_VertexID&2); gl_Position=vec4(q*2.-1.,.99999,1.); }
)GLSL";

static const char *FS_SKY = R"GLSL(
in vec2 q; out vec4 o; uniform vec3 uDir[3]; uniform sampler2D uMoonT,uMilkyT; uniform vec3 uMoonS,uMoonK,uUmb; uniform vec4 uMoonP,uMilkyK,uMetA,uMetB; uniform mat4 uMoonA,uMilky; uniform vec3 uSunP; uniform float uAurora;      // see Night::inSky. uMoonP: its radius, that of a pixel, of the earth's shadow and its soft rim
float dens(vec2 p){ vec2 w=vec2(texture(uNoise,p*.7+.31).g,texture(uNoise,p*.7+.77).g)-.5; return texture(uNoise,p+w*.05).r*.72+texture(uNoise,p*3.1+w*.12+.4).r*.28; }
#ifdef TOWN
#define STREAKS .09
#else
#define STREAKS .34
#endif
void main(){ vec3 d=normalize(uDir[2]+uDir[0]*(q.x*2.-1.)+uDir[1]*(q.y*2.-1.)); vec3 c=skyCol(d); float s=dot(d,uSky.xyz),mu=max(s,0.),ms=max(dot(d,uMoon.xyz),0.);
  if(uMilkyK.g>0.&&d.y>0.){ vec3 g=mat3(uMilky)*d; float b=asin(clamp(g.z,-1.,1.))/(PI*.5); vec2 u=vec2(atan(g.y,g.x)/(2.*PI),.5+.5*sign(b)*sqrt(abs(b))); float m=textureLod(uMilkyT,u,0.).r; m*=m*(.86+.28*nsl(g.xy*1.7+g.z*2.3,1.)); c+=uMilkyK.rgb*max(m-.05,0.)*exp(-.22/(d.y+.05)); }
  if(uMetA.w>0.){ vec3 n=normalize(cross(uMetA.xyz,uMetB.xyz)),e=uMetB.xyz-uMetA.xyz; float t=dot(d-uMetA.xyz,e)/max(dot(e,e),1e-9),x=dot(d,n)/uMoonP.y; if(t>0.&&t<1.02&&dot(d,uMetA.xyz)>0.) c+=vec3(.92,1.,.96)*uMetA.w*t*t*exp(-x*x*.9)*smoothstep(1.02,1.,t); }
  if(uAurora>0.&&d.y>0.&&d.z<.3){ float a=atan(d.x,-d.z),f=.10+.05*sin(a*2.3+uTime*.011)+.05*nsl(vec2(a*.21,uTime*.0021),1.),r=.2+smoothstep(.38,.72,nsl(vec2(a*1.1+uTime*.0035,uTime*.0011),1.))*(.35+.9*nsl(vec2(a*3.7-uTime*.002,uTime*.0017+.4),2.)),y=d.y-f; float v=smoothstep(-.05,.02,y)*exp(-max(y,0.)*(11.-4.*r)); c+=uAurora*smoothstep(1.35,.5,abs(a))*(vec3(.32,1.,.45)*v*(.45+.55*r)+vec3(.85,.16,.30)*r*smoothstep(.02,.22,y)*exp(-max(y,0.)*4.2)*.32+vec3(.10,.28,.14)*exp(-abs(y)*5.)); }
  if(ms>.9997){ vec3 e=(d-uMoon.xyz)/uMoonP.x; float r=length(e),a=clamp((1.-r)*uMoonP.x/uMoonP.y+.5,0.,1.);      // the moon, as it stands to the sun: its own face, turned as it is
    if(a>0.){ float m1=sqrt(max(1.-r*r,0.)); vec3 n=normalize(e-uMoon.xyz*m1),b=mat3(uMoonA)*n; float al=textureLod(uMoonT,vec2(atan(b.y,b.x)*(.9/PI)+.5,.5-asin(clamp(b.z,-1.,1.))/PI),max(log2(115.*uMoonP.y/uMoonP.x),0.)).r; al=.07+1.75*al*al;
      float m0=dot(n,uMoonS); vec3 l=vec3(max(m0,0.)*(1.2/(max(m0,0.)+m1+.02)+.4)); if(uMoonP.z>0.){ vec3 h=n-uUmb; h-=uMoonS*dot(h,uMoonS); float s=length(h); l*=1.-.8*smoothstep(uMoonP.w,uMoonP.z,s); l=mix(l,vec3(.115,.030,.011)*uSunP.z*(.35+.9*pow(s/uMoonP.z,3.)),smoothstep(uMoonP.z+.14,uMoonP.z-.10,s)*step(0.,m0)); }
      c+=uMoonK*al*a*(l+vec3(.011,.013,.016)*(1.-uMoon.w)); } }
  if(uMoon.w>.001) c+=uMoon.w*vec3(.24,.26,.31)*(pow(ms,6000.)*.20+pow(ms,900.)*.08+pow(ms,60.)*.03);
  if(d.y>.004){ vec2 p=d.xz/(d.y+.11); vec2 e=normalize(uSky.xz+1e-5);
    float ci=texture(uNoise,vec2(dot(p,vec2(.8,.6))*.012,dot(p,vec2(-.6,.8))*.060)+uTime*.0002).r; c=mix(c,uPal[12].rgb*.74+uPal[14].rgb*.53*mu*mu,smoothstep(.52,.80,ci)*STREAKS*smoothstep(.05,.3,d.y));                          // high streaks
#ifdef TOWN
    vec2 pc=d.xz/(d.y+.30),of_=vec2(uTime*.0006+uYear.y,.17+uYear.y*3.),u=pc*.075+of_,ua=d.xz/(d.y+.355)*.075+of_+e*.004; float fr=(texture(uNoise,u*7.3).r-.5)*.09,n=dens(u)+uCloud*.32+fr+.012+uYear.z,n2=dens(ua)+uCloud*.32+fr*.4+.012+uYear.z,cl=smoothstep(mix(.548,.515,uCloud),mix(.590,.625,uCloud),n)*smoothstep(.015,.10,d.y);
    float lit=clamp(.52+(n-n2)*9.,0.,1.)*mix(1.,.45,smoothstep(.60,.76,n))*(1.-.55*uCloud);      // heaps: a hard white top where the sky is open above, a flat grey foot
#else
    vec2 u=p*.046+vec2(uTime*.0006,.17); float n=dens(u)+uCloud*.32,n2=dens(u+e*.011)+uCloud*.32; float cl=smoothstep(.515,.625,n)*smoothstep(.015,.13,d.y); float lit=clamp(.5+(n-n2)*5.5,0.,1.)*mix(1.,.62,smoothstep(.60,.80,n))*(1.-.55*uCloud);       // fair-weather heaps, lit from the sun side
#endif
    vec3 cc=mix(uPal[13].rgb,uPal[12].rgb,lit)+uPal[14].rgb*pow(mu,6.)*(1.-.6*cl)*(1.-uCloud)+uMoon.w*vec3(.10,.12,.17)*pow(ms,24.)*(1.-cl*.7); c=mix(c,mix(cc,hazeCol(d),smoothstep(.22,.03,d.y)*.7),cl*.90); }
  if(s>.995&&uCloud<1.){ float r=distance(d,uSky.xyz)/uSunP.x,a=clamp((1.-r)*uSunP.x/uMoonP.y+.5,0.,1.)*(.55+.45*sqrt(max(1.-r*r,0.))); if(uSunP.y>0.) a=max(a-clamp((uMoonP.x-distance(d,uMoon.xyz))/uMoonP.y+.5,0.,1.),0.);      // half a degree and no more; what makes it look larger is its glare
    c+=uPal[15].rgb*(3.*a+(1.-uSunP.y)*(.55*exp(-r*.75)+.05*exp(-r*.16)))*(1.-uCloud); }
 if(d.y<0.) c=mix(c,hazeCol(d),smoothstep(0.,-.03,d.y)); o=vec4(mix(c,hazeCol(d),uFog.w*exp(-max(d.y,0.)*(PACK?mix(5.,.9,uFog.w*uFog.w):5.))),0.);
  if(uEdgeK.y>0.){ float g=gloomAt(d); o.rgb*=(1.-g)*(1.-g); const float S=PI/18.; vec2 a=vec2(atan(d.z,d.x),asin(clamp(d.y,-1.,1.)))/S; vec2 m=abs(fract(a+.5)-.5)*S*vec2(cos(a.y*S),1.); float px=1.1/uRes.y,late=smoothstep(720.,1000.,outOf(uCam.xz));      // where it was, for a while, the lines it hung on
    vec2 l=1.-smoothstep(vec2(0.),vec2(px*1.8),m); o.rgb+=vec3(.13,1.,.36)*uEdgeK.z*.10*g*g*max(l.x,l.y)*smoothstep(.0,.06,d.y)*smoothstep(1.25,.3,a.y*S)*(1.-smoothstep(-.06,.06,.35+late*.7-h21(floor(a)+31.5))); } }
)GLSL";

static const char *VS_PART = R"GLSL(
layout(location=0) in vec4 aPS; layout(location=1) in vec4 aCol; layout(location=2) in vec2 aQ; layout(location=3) in vec2 aK;
uniform mat4 uVP; out vec4 vC; out vec2 vQ; flat out vec2 vK; flat out float vS; out vec3 vP; out vec3 vL;
void main(){ vC=aCol; vQ=aQ; vK=aK; vS=aPS.w; vP=aPS.xyz; vL=vec3(0.); if(aK.x<7.5){ vL=uPal[17].rgb*lampGlow(vP); vec3 sp=vec3(0.); lamps(vP,vec3(0.,1.,0.),vec3(0.,1.,0.),1.,3.,vL,sp); vL/=max(1.,max(vL.r,vL.g)); } gl_Position=uVP*vec4(aPS.xyz,1.); }
)GLSL";
// kinds: 0 water drop, 1 vapour or dust, 2 spark, 3 leaf, 4 water jet (q.y = seconds in flight), 5 falling water sheet, 6 flame, 7 mark on the ground, 8
// contact shadow, 9 crumbs of glass and trim, 10 column of light over a marker
static const char *FS_PART = R"GLSL(
in vec4 vC; in vec2 vQ; flat in vec2 vK; flat in float vS; in vec3 vP; in vec3 vL; out vec4 o; uniform sampler2DArrayShadow uShadow;
void main(){ float r=length(vQ),a,k=vK.x,sd=vK.y; vec3 c=vC.rgb;      // vapour carries the height of the ground in sd as well: eighths of a metre, times 8
  if(k>7.5&&k<8.5){ float R=min(min(vS,sd),.35); vec2 e=abs(vQ)-vec2(vS,sd)+R; float d=length(max(e,0.))+min(max(e.x,e.y),0.)-R; a=(1.-smoothstep(-c.r*.25,c.r,d))*vC.a*(1.-hazeAmt(vP)); if(a<.004) discard; o=vec4(0.,0.,0.,a); return; }      // 8 contact shadow: a soft box, vQ in metres from its middle, vS and sd its half sizes, c.r the width of the rim
  if(k>9.5){ float x=1.-vQ.x*vQ.x,y=vQ.y*.5+.5; a=x*x*x*smoothstep(-.03,.34,y)*(1.-y)*(1.-y)*vC.a; o=vec4(c*5.*(1.-.35*uNight)*a*mix(uGain,1.,.4),0.); return; }      // 10 column of light: no edge anywhere
  if(k>1.5&&k<2.5){ a=exp(-vQ.y*vQ.y*4.)*smoothstep(1.,.3,abs(vQ.x))*vC.a; o=vec4(c*10.*a*mix(uGain,1.,.4),0.); return; }
  if(k>5.5&&k<6.5){ vec2 u=vQ*vec2(.17,.13)+vec2(sd*.37,sd*.71-uTime*.42); float n=nsl(u,0.)*.62+nsl(u*2.7+vec2(0.,-uTime*.5),0.)*.38,e=(1.-r)*1.25+(n-.5)*1.5-max(vQ.y,0.)*.25; a=smoothstep(.02,.75,e)*smoothstep(1.,.75,r); vec3 h=mix(vec3(.85,.10,.01),vec3(1.,.42,.06),smoothstep(.0,.45,a)); h=mix(h,vec3(1.,.82,.45),smoothstep(.45,1.,a)); float bg=smoothstep(.45,1.1,vS); o=vec4(h*c*(a*vC.a*mix(7.,2.3,bg)*(1.-.45*uNight)),a*vC.a*mix(.35,.88,bg)); return; }      // 6 flame. Big ones hide each other, so that a fireball keeps its billows
  vec3 vd=normalize(vP-uCam); float mu=max(dot(vd,uSun),0.),sh=1.; for(int i=0;i<4;i++){ vec3 t=(uSh[i]*vec4(vP,1.)).xyz*.5+.5; if(all(greaterThan(t.xy,vec2(.01)))&&all(lessThan(t.xy,vec2(.99)))){ sh=texture(uShadow,vec4(t.xy,float(i),t.z-.001)); break; } }
  vec3 sky=uPal[8].rgb*vec3(.47,.53,.60)+vL*.8;
  if(k<.5){ a=smoothstep(1.,.45,r); float gl=smoothstep(.5,.0,length(vQ-vec2(.2,.3))); c=c*(sky*1.15+uSunCol*sh*(.13+.50*pow(mu,5.)))+(uSunCol*sh+vL)*gl*.30; }
  else if(k<1.5){ float gy=floor(sd/8.)/8.; sd=mod(sd,8.); float n=nsl(vQ*.085+sd*.37-vec2(0.,uTime*.012),1.)*.62+nsl(vQ*.24+sd*.71,1.)*.38; a=clamp((1.-r*r)*1.15-smoothstep(.10,1.1,vS)*(1.-n)*1.25,0.,1.); a*=a*(3.-2.*a)*smoothstep(-.10,.12+vS*.3,vP.y-gy); c*=sky*1.15+uSunCol*sh*(.16+.75*pow(mu,5.)); }
  else if(k>8.5){ vec2 g=vP.xz*31.,i=floor(g); float h=h21(i+sd),z=max(fwidth(g.x),fwidth(g.y)),t=h21(i+7.7),cv=smoothstep(1.,.1,r)*vC.a; vec2 p=(fract(g)-.5)*mat2(cos(h*40.),sin(h*40.),-sin(h*40.),cos(h*40.))*vec2(1.,1.+1.6*t); a=mix(step(1.-.55*cv,h)*step(max(abs(p.x),abs(p.y)),.16+.22*t),cv*.10,smoothstep(.25,.9,z)); c=t<.55?vec3(.42,.55,.55):t<.85?vec3(.03):c; c*=sky*1.1+uSunCol*sh*(.45+1.6*step(.93,h21(i+2.))); }      // 9 crumbs of glass, plastic and paint
  else if(k>6.5){ float e=max(abs(vQ.x),length(vQ)*step(.001,abs(vQ.y)+abs(dFdx(vQ.y))+abs(dFdy(vQ.y)))),n=nsl(vP.xz*.9+sd,0.); a=smoothstep(1.,.62,e+(n-.5)*.35)*(.72+.5*(n-.3)); if(vS>.5){      // in snow it has walls: dark on the side of the sun, bright on the other. vS 1 pressed smooth by a sled, 2 a step
      vec2 px=dFdx(vP.xz),py=dFdy(vP.xz),q=vec2(dFdx(e),dFdy(e)),O=vec2(q.x*py.y-q.y*px.y,q.y*px.x-q.x*py.x)*sign(px.x*py.y-px.y*py.x); float low=length(uSun.xz),t=-dot(O/max(length(O),1e-9),uSun.xz/max(low,1e-4))*smoothstep(vS>1.5?.10:.74,vS>1.5?.75:.97,e)*low*clamp(dot(uSunCol,vec3(.4)),0.,1.)*mix(.25,1.,sh);
      c=mix(c,vec3(.93,.95,.98),smoothstep(.05,.8,t)*(vS>1.5?.55:.85))*(1.-.80*smoothstep(.0,.7,-t)); a=mix(a,min(1.,a*1.3+.15*step(e,.9)),abs(t)); float gl=pow(max(dot(reflect(vd,vec3(0.,1.,0.)),uSun),0.),24.)*step(vS,1.5); c=c*(sky*1.1+uSunCol*sh*.5)+uSunCol*sh*gl*.55; }
    else c*=sky*1.1+uSunCol*sh*.5; }      // 7 tyre mark, scorch, foam
  else if(k<3.5){ if(uSeas.y+uSeas.z+uSeas.w>.5) discard; float w=.62*(1.-vQ.x*vQ.x)*(.85+.3*vQ.x); a=smoothstep(w,w-.12,abs(vQ.y)); c*=(.75+.35*smoothstep(.0,.12,abs(vQ.y)))*(sky*1.1+uSunCol*sh*(.42+.5*pow(mu,3.))); }
  else { float t=vQ.y,e=k<4.5?abs(vQ.x):0.; vec2 u=k<4.5?vec2(vQ.x*.035+sd,(t-uTime)*.42):vec2(vQ.x*.16,(t*.55-uTime)*.30);      // moving water: long streaks that travel with the flow and tear apart as it falls
    float n=nsl(u*vec2(1.,.55),0.)*.55+nsl(u*vec2(3.1,1.4)+.37,0.)*.45,br=k<4.5?smoothstep(.10,vK.y<0.?.6:.8,t):smoothstep(.05,.5,t)*.75; a=smoothstep(.30+br*.30,.44+br*.36,n+(1.-br)*.22)*smoothstep(1.,.35,e+(n-.5)*.9*br);
    a*=k<4.5?.70+.45*n:mix(.60,1.,smoothstep(.02,.40,t)); float gl=smoothstep(.60,.74,n); c=c*(sky*1.05+uSunCol*sh*(.12+.55*pow(mu,5.)))*(.78+.5*n)+(uSunCol*sh+vL)*gl*.30; }
  a*=vC.a; if(uEdgeK.x>0.&&(k>6.5||(k>.5&&k<1.5))) a*=1.-smoothstep(480.,630.,outOf(vP.xz)); if(a<.004) discard; o=vec4(fogged(c,vP)*a,a); }      // no dust and no tyre marks where there is no ground, see edge.h
)GLSL";

// Every street lamp of a city pack too far off to be a lamp: a point some pixels wide, so that it neither goes out nor sparkles in flight. Beyond FAR_K metres it grows
// dimmer, or they would run into one bright line towards the horizon.
static const char *VS_LAMP = R"GLSL(
layout(location=0) in vec4 aL; uniform mat4 uVP; out vec3 vC;
void main(){ float d=distance(aL.xyz,uCam),on=smoothstep(110.,190.,d)*uStreetLamps*power(aL.xz),k=d/2200.; float up=smoothstep(12.,72.,uCam.y-aL.y); on*=mix(1.,clamp(abs(uCam.y-aL.y)/d*25.,.2,1.),smoothstep(900.,1800.,d)); gl_Position=on>0.?uVP*vec4(aL.xyz,1.):vec4(0.,0.,-2.,1.);
  vec4 n=uVP*vec4(mix(aL.xyz,uCam,min(mix(1.5,16.,up)/d,.3)),1.); if(on>0.) gl_Position.z=n.z/n.w*gl_Position.w;      // seen from above they shine through the crowns, as lamps do
  float near=smoothstep(2600.,250.,d); gl_PointSize=max(mix(2.9,4.6,near)*max(uRes.y/1080.,.6),1.1*uRes.y/d);
  vC=(aL.w>.5?vec3(1.,.55,.22):vec3(1.,.88,.68))*uGain*on*mix(1.25,2.6,near)*(1.-hazeAmt(aL.xyz))/(1.+k*k); }
)GLSL";
static const char *FS_LAMP = R"GLSL(
in vec3 vC; out vec4 o; void main(){ vec2 q=gl_PointCoord*2.-1.; float r=dot(q,q); if(r>1.) discard; o=vec4(vC*exp(-r*3.2)*(1.-r),0.); }
)GLSL";

// Falling rain: in boxes that travel with the camera, placed from their number alone. A drop has no light of its own: in it one sees the sky and the street upside down, so it is
// a faint grey before a dark wall and all but gone before the sky. Only against a lamp, a headlight or a lit window it flashes. The first ones fall, then come splashes on the
// ground, then what drips from awnings and canopies. dry looks at a streak's lower end (.0008 of the roof map = 37 cm), else tails hang out of ceilings.
static const char *VS_RAIN = R"GLSL(
uniform mat4 uVP; uniform vec4 uCab[3]; uniform sampler2D uRoof,uTex; out vec3 vQ; out vec4 vC;
const int FALL=17000,SPLASH=6000;
// What a drop shows of the lamps: little from most sides, much when it stands before one
vec3 through(vec3 p,vec3 d){ vec3 s=vec3(0.); if(uGridP.w<.5) return s; ivec2 c=ivec2(floor((p.xz-uGridP.xy)*uGridP.z)); if(min(c.x,c.y)<0||max(c.x,c.y)>=96) return s;
  for(int k=0;k<16;k++){ uint q=texelFetch(uLIdx,ivec2(c.x*4+(k>>2),c.y),0)[k&3]; if(q==0u) break; int i=int(q)-1; vec4 A=texelFetch(uLDat,ivec2(0,i),0); vec3 L=A.xyz-p; float d2=dot(L,L),w=1.-d2*A.w; if(w<=0.) continue; vec4 B=texelFetch(uLDat,ivec2(1,i),0); L*=inversesqrt(d2+1e-4);
    float at=w*w/(1.+d2*A.w*7.); if(B.w>0.){ vec4 D=texelFetch(uLDat,ivec2(2,i),0); float e=clamp((-dot(L,D.xyz)-B.w)/(1.-B.w),0.,1.); at*=D.w>.5?e*e*(1.8-.8*e):smoothstep(0.,.45,e); } float f=max(dot(d,L),0.); f*=f; f*=f; s+=B.rgb*(at*(.15+.45*f+2.2*f*f*f)); }
  return s/(.7+.55*max(s.r,max(s.g,s.b))); }      // never more than about white: he is used to the lamp behind it
float roofAt(vec3 p,out float z){ vec4 t=uRainM*vec4(p,1.); vec2 u=t.xy*.5+.5; z=t.z*.5+.5; return min(u.x,u.y)>0.&&max(u.x,u.y)<1.?texture(uRoof,u).r:1.; }
float groundAt(vec2 p){ return texelFetch(uTex,ivec2(floor(p*2.))&63,0).r; }      // see Wet in windshield.h
bool cabin(vec3 p){ vec4 a=vec4(p,1.); return max(abs(dot(a,uCab[0])),max(abs(dot(a,uCab[1])),abs(dot(a,uCab[2]))))<1.; }      // inside the vehicle he sits in: the map of roofs knows only what stands still
bool unseen(vec3 p,float al){ vec4 g=uVP*vec4(p,1.); return al<.004||cabin(p)||g.w<.05||max(abs(g.x),abs(g.y))>g.w+.6; }      // most drops of a box are beside or behind him: no lamps for those
void main(){ int i=gl_VertexID/6,c=gl_VertexID%6; vec2 q=vec2(c==1||c==2||c==4?1.:-1.,c>1&&c!=3?1.:0.); float s=float(i),z; vec3 h=vec3(h11(s*.717+1.),h11(s*1.313+7.),h11(s*.531+3.)); bool sn=uRainP.z>.5; vC=vec4(0.); vQ=vec3(q,-1.); gl_Position=vec4(0.,0.,2.,1.);
  float share=uRain*(1.-uEdgeK.w)-uEdgeK.w*.001; vec3 sky=uPal[8].rgb;
  if(sn){ if(i>=FALL||h.z>share*1.05) return; bool by=i<9000; vec3 B=by?vec3(13.,9.,13.):vec3(32.,18.,32.),v=vec3(-.55,-1.05-.55*h.x,.30),p=uCam+mod(h*B+v*uTime-uCam,B)-B*.5; if(roofAt(p,z)<z+.0001) return;
    p+=vec3(sin(uTime*1.1+s),0.,cos(uTime*.9+s*1.7))*.16; vec3 e=p-uCam; float d=length(e); vec3 rt=normalize(vec3(-e.z,0.,e.x)),ut=normalize(cross(rt,e)); float r=.007+.009*h.y,m=max(r,d*1.5/uRes.y),al=min(r*r/(m*m)*1.6,1.)*(by?smoothstep(6.4,4.6,d)*smoothstep(.4,1.4,d):smoothstep(16.,11.,d)*smoothstep(3.6,5.6,d));
    if(unseen(p,al)) return; vec3 l=sky*.72+uSunCol*.10,sp=vec3(0.); lamps(p,vec3(0,1,0),vec3(0,1,0),1.,3.,l,sp); l+=through(p,e/d)*.8; vC=vec4(min(l*.85,vec3(1.)),al); gl_Position=uVP*vec4(p+(rt*q.x+ut*(q.y*2.-1.))*m,1.); return; }      // as white as the snow on the ground, no whiter: before a grey sky they are the darker ones
  if(i<FALL){ float g=h.z*h.z; if(g>share*1.05) return;      // a drizzle has small slow drops, a downpour those and large ones
    bool by=i<10000; vec3 B=by?vec3(15.,11.,15.):vec3(34.,18.,34.),v=vec3(-1.2,-(5.2+3.6*h.z),.75); vec3 p=uCam+mod(vec3(h.xy,h11(s*.911+5.)).xzy*B+v*uTime-uCam,B)-B*.5; if(roofAt(p,z)<z+.0008) return;
    vec3 e=p-uCam,dir=normalize(v),sd=normalize(cross(dir,e)); float d=length(e),w=.0008+.0009*h.z,m=max(w,d*.95/uRes.y),al=min(w/m,1.)*(by?smoothstep(7.4,5.,d)*smoothstep(.7,2.,d):smoothstep(17.,11.,d)*smoothstep(4.5,7.,d)); vec3 o=e/d; if(unseen(p,al)||cabin(p+v*.028)) return;
    vec3 T=through(p,o); vC=vec4(sky*.5+T,al*(.24+.42*min(lum(T),1.))); vQ.z=-1.; gl_Position=uVP*vec4(p+sd*q.x*m+dir*(q.y*length(v)*.028),1.); return; }
  if(i<FALL+SPLASH){ if(h.z>share*1.1) return; const float T=.125; float n=uTime/T+h.x,k=mod(floor(n),1021.),a=fract(n); vec2 r=vec2(h11(s*.313+k*.731),h11(s*.577+k*.417)),B=vec2(18.),x=uCam.xz+mod(r*B-uCam.xz,B)-B*.5; float y=groundAt(x); if(y<-9000.) return; vec3 p=vec3(x.x,y+.004,x.y); if(roofAt(p+vec3(0.,.1,0.),z)<z) return;
    vec3 e=p-uCam; float d=length(e),R=(.011+.030*h.y*h.y*(.5+.5*h.y))*(.6+.5*share),m=max(R,d*1.3/uRes.y),al=min(R*R/(m*m),1.)*smoothstep(9.,4.5,d); if(unseen(p,al)) return; vec3 rt=normalize(vec3(-e.z,0.,e.x)); vC=vec4(sky*.53+through(p+vec3(0.,.1,0.),e/d)*.48,al*.216*(1.+h.x)); vQ=vec3(q,a); gl_Position=uVP*vec4(p+rt*q.x*m*1.25+vec3(0.,q.y*m*1.15,0.),1.); return; }
  // Drips: a random place about him that lies just outside the edge of something two to five metres up
  if(h.z>smoothstep(.05,.5,share)) return; vec2 B=vec2(26.),x=uCam.xz+mod(vec2(h11(s*.219+2.),h11(s*.417+9.))*B-uCam.xz,B)-B*.5; float y=groundAt(x); if(y<-9000.) return; float a=h.y*6.2832,zz,r0=roofAt(vec3(x.x,y+.3,x.y),z),r1=roofAt(vec3(x.x+cos(a)*.26,y+.3,x.y+sin(a)*.26),zz); if(r0<z||r1>=zz) return; float up=(zz-r1)*459.+.3; if(up<2.1||up>5.5) return;
  float per=.7+1.6*h.x,t=fract(uTime/per+h.y)*per,fall=4.9*t*t; if(fall>up-.05) return; vec3 p=vec3(x.x,y+up-.05-fall,x.y),e=p-uCam; if(cabin(p)) return; float d=length(e),m=max(.0022,d*1.1/uRes.y); vC=vec4(sky*.55+through(p,e/d),min(.0022/m,1.)*.5*smoothstep(13.,9.,d)); gl_Position=uVP*vec4(p+normalize(vec3(-e.z,0.,e.x))*q.x*m+vec3(0.,q.y*max(.012,9.8*t*.024),0.),1.);
}
)GLSL";
static const char *FS_RAIN = R"GLSL(
in vec3 vQ; in vec4 vC; out vec4 o;
void main(){ float a; if(uRainP.z>.5) a=smoothstep(1.,.35,length(vec2(vQ.x,vQ.y*2.-1.)));
  else if(vQ.z<0.) a=(1.-vQ.x*vQ.x)*smoothstep(0.,.35,vQ.y)*smoothstep(1.,.55,vQ.y);
  else { float t=vQ.z,x=vQ.x/(.40+.60*t),y=vQ.y/(.20+2.6*t*(1.-t)); a=exp(-3.2*(x*x+y*y))*(1.-.45*exp(-9.*x*x)*t)*smoothstep(1.,.6,max(abs(vQ.x),vQ.y))*(1.-t)*(1.+.5*t); }      // a breath of water, a little hollow as it opens: from a few steps off nobody sees more
  a*=vC.a; if(a<.002) discard; o=vec4(vC.rgb*a,a); }
)GLSL";

// Trees out there once their surface is gone: lines of even width on the screen. aA to aB is one of them, aQ: which side of it, which end.
static const char *VS_WIRE = R"GLSL(
layout(location=0) in vec3 aA; layout(location=1) in vec3 aB; layout(location=2) in vec2 aQ;
uniform mat4 uVP; uniform vec4 uAt; mat3 turned(){ float t=fract(uAt.x*.137)*6.283,c=cos(t),s=sin(t); return mat3(c,0.,s,0.,1.,0.,-s,0.,c); } out float vS; out vec3 vC;
void main(){ vec3 A=turned()*aA,B=turned()*aB,p=mix(A,B,aQ.y)*uAt.w+uAt.xyz; vec4 a=uVP*vec4(A*uAt.w+(uAt.xyz-uCam),1.),b=uVP*vec4(B*uAt.w+(uAt.xyz-uCam),1.); const float N=.2; if(a.w<N&&b.w<N){ gl_Position=vec4(0.,0.,2.,1.); vS=0.; vC=vec3(0.); return; }
  if(a.w<N) a=mix(a,b,(N-a.w)/(b.w-a.w)); else if(b.w<N) b=mix(b,a,(N-b.w)/(a.w-b.w)); vec2 t=(b.xy/b.w-a.xy/a.w)*uRes; t=length(t)>1e-3?normalize(t):vec2(1.,0.); vec4 c=aQ.y>.5?b:a; vS=aQ.x*2.; c.xy+=vec2(-t.y,t.x)*aQ.x*4./uRes*c.w; gl_Position=c;
  vec3 dl=vec3(0.),sl=dl; lamps(p,vec3(0.,1.,0.),vec3(0.,1.,0.),1.,3.,dl,sl); vC=vec3(.13,1.,.36)*uEdgeK.z+dl*vec3(.45,1.,.62)*.4; }
)GLSL";
static const char *FS_WIRE = R"GLSL(
in float vS; in vec3 vC; out vec4 o; uniform float uK; void main(){ o=vec4(vC*(uK*(1.-smoothstep(.2,1.3,abs(vS)))),0.); }
)GLSL";
// The four samples of a pixel become one, the bright ones held back: by plain light a lamp or a glint a hundred times brighter than white makes white every pixel
// of which it covers a corner, and such edges flicker as one moves. Alpha of water has 4 added, so its mean with the shore means nothing: what mirrors is averaged
// without the 4 (squared, as FS_SSRMIX uses it) and the 4 comes back. Else a dotted line of black and white runs round every water and all that stands before it. Glass and smoke before water pull alpha below 4: that mirrors nothing.
static const char *FS_JOIN = R"GLSL(
out vec4 o; uniform sampler2DMS uDepth; void main(){ vec3 c=vec3(0.); float a=0.,s=0.,sq=0.; bool sea=false; for(int i=0;i<4;i++){ vec4 t=sound(texelFetch(uDepth,ivec2(gl_FragCoord.xy),i)); float w=1./(1.+min(max(t.r,max(t.g,t.b))*uExp,3.)),m=t.a>2.?clamp(t.a-4.,0.,1.):min(t.a,1.); sea=sea||t.a>2.; c+=t.rgb*w; a+=t.a; sq+=m*m; s+=w; } o=vec4(c/s,sea?4.+sqrt(sq*.25):a*.25); }
)GLSL";
static const char *FS_LINZ = R"GLSL(
out vec4 o; uniform sampler2DMS uDepth; uniform mat4 uP; void main(){ o=vec4(uP[3][2]/(texelFetch(uDepth,ivec2(gl_FragCoord.xy)*2,0).r*2.-1.+uP[2][2])); }        // half-size view depth
)GLSL";
// Reflections on wet streets and water: follows the mirrored ray through the picture itself, half size. What it cannot find there comes from the sky and the
// stand-in canyon.
static const char *FS_SSR = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uZ; uniform mat4 uVP; uniform vec3 uRight,uUp,uFwd;
float mir(float a){ return a>2.?clamp(a-4.,0.,1.):min(a,1.); }      // how strongly it mirrors; the scene adds 4 where it is open water
vec3 at(vec2 u,float z){ return uCam+(uFwd+uRight*(u.x*2.-1.)+uUp*(u.y*2.-1.))*z; }
void main(){ float a0=texelFetch(uTex,ivec2(gl_FragCoord.xy)*2,0).a,m=mir(a0);      // one point, that of FS_LINZ: between water and land there is no mean
  if(m<.004){ o=vec4(0.); return; } float z=texelFetch(uZ,ivec2(gl_FragCoord.xy),0).r; vec3 p=at(q,z),V=normalize(uCam-p); float d=length(uCam-p); ivec2 t4=ivec2(gl_FragCoord.xy)&3; int b4=(t4.x^t4.y)&1,c4=t4.y&1,d4=((t4.x^t4.y)>>1)&1,e4=t4.y>>1; vec2 r=(vec2(b4*8+c4*4+d4*2+e4,e4*8+d4*4+c4*2+b4)+h21(gl_FragCoord.xy+7.))/16.;      // sixteen directions in every 4 x 4 pixels, which the pass that adds the reflections averages
  vec3 n; float rg;
  bool sea=PACK?a0>2.:p.y<-1.2;
  if(sea){ vec4 w=river(p.xz,PACK?riverAmp(p.xz):.55+.25*uRain); n=normalize(vec3(-w.x,1.,-w.y)); rg=sqrt(w.z)*.8; }      // open water
  else { vec3 k=pools(p.xz); float g=nsl(p.xz*1.7,0.); vec2 b=(vec2(texture(uNoise,p.xz*2.3).b,texture(uNoise,p.zx*2.3+.4).b)-.5)*.16*(1.-k.y)/(1.+d*.05); if(uRain>.02) b+=dropRings(p.xz,.42,1.7)*.13*sqrt(uRain)*k.y/(1.+d*.12); n=normalize(vec3(b.x,1.,b.y)); rg=mix(mix(.20,.10+.05*g,min(k.x*1.6,1.)),.006,k.y); }
  vec3 f=normalize(vec3(-V.x,0.,-V.z)+1e-5); n=normalize(n+f*(r.x-.5)*rg*1.2+cross(f,vec3(0,1,0))*(r.y-.5)*rg*.22);                   // roughness smears along the line of sight, which is what draws lamps out into long streaks
  vec3 R=reflect(-V,n); if(R.y<.01) R=normalize(vec3(R.x,.01,R.z)); vec3 c=sea?envSea(R,.12,p.y+1.):envAt(R,.12,p.y+1.); float t=.12+z*.012,s0=0.,L=0.; bool hit=false,hid=false; float grow=1.24+.06*r.x;
  for(int i=0;i<26;i++){ vec3 w=p+R*t; vec4 h=uVP*vec4(w,1.); if(h.w<.1) break; vec2 u=h.xy/h.w*.5+.5; if(min(u.x,u.y)<0.||max(u.x,u.y)>1.) break; float zz=textureLod(uZ,u,0.).r,dz=h.w-zz; if(dz>0.&&dz<.6+(t-s0)*1.5){ hit=true; L=t; break; } hid=hid||dz>0.; s0=t; t=t*grow+.10; if(t>900.) break; }
  if(hit){ float a=s0,b=L; for(int i=0;i<5;i++){ float mt=(a+b)*.5; vec4 h=uVP*vec4(p+R*mt,1.); vec2 u=h.xy/h.w*.5+.5; if(h.w>textureLod(uZ,u,0.).r) b=mt; else a=mt; } vec4 h=uVP*vec4(p+R*b,1.); vec2 u=h.xy/h.w*.5+.5; vec2 e=smoothstep(vec2(0.),vec2(.06,.10),min(u,1.-u)); float sp=rg*b/(z+b*.6)*uRes.y*1.5; float ml=clamp(log2(max(sp,1.)),0.,5.); vec3 k=textureLod(uTex,u+(r.yx-.5)*exp2(ml)*.6/uRes,ml).rgb; float l=lum(k)*uExp; k*=min(1.+uNight*4.5*smoothstep(.06,.5,l),mix(6.,1.5,smoothstep(.01,.10,rg))/max(l,1e-3)); c=mix(c,k,e.x*e.y); }        // signs are far brighter than a picture can show: their reflections say so
  else if(hid) c*=mix(.85,.40,uNight);           // lost behind something close: most likely a dark wall, not open sky
  o=sound(vec4(c*m,m)); }
)GLSL";
static const char *FS_SSRMIX = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uSsr,uZ; uniform sampler2DMS uDepth;      // uDepth: the picture before its samples were joined. The joined one is being drawn into, and what a card reads there is anybody's guess
float mir(float a){ return a>2.?clamp(a-4.,0.,1.):min(a,1.); }      // how strongly it mirrors; the scene adds 4 where it is open water
void main(){ float a=0.,sq=0.; bool sea=false; for(int i=0;i<4;i++){ float t=sound(texelFetch(uDepth,ivec2(gl_FragCoord.xy),i)).a,k=t>2.?clamp(t-4.,0.,1.):min(t,1.); sea=sea||t>2.; a+=t; sq+=k*k; } float m=mir(sea?4.+sqrt(sq*.25):a*.25); if(m<.004) discard; vec2 e=1./vec2(textureSize(uSsr,0)); float z=texture(uZ,q).r; vec4 s=vec4(0.); float w=1e-4; for(int y=0;y<4;y++)for(int x=0;x<4;x++){ vec2 u=q+(vec2(x,y)-1.5)*e; vec4 t=texture(uSsr,u); float k=step(.004,t.a)/((1.+abs(texture(uZ,u).r-z)*.6)*(1.+lum(t.rgb)*uExp*.35)); s+=t*k; w+=k; } o=sound(vec4(s.rgb/max(s.a,1e-4)*m*m,0.)); }
)GLSL";
// Only to count: is there anything in the picture that mirrors it?
static const char *FS_PROBE = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; void main(){ float a=textureLod(uTex,q,0.).a; if((a>2.?a-4.:a)<.004) discard; o=vec4(0.); }
)GLSL";
// Light scattered by the air between the eye and what it sees, half size: halos around lamps and the beams of headlights. uL: place and beam (cosine of its
// half angle, 0 all round), colour, direction of each of the strongest lights in view.
static const char *FS_AIR = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uZ; uniform vec3 uRight,uUp,uFwd; uniform vec4 uL[45]; uniform int uN; uniform float uDens;
void main(){ float z=min(texelFetch(uZ,ivec2(gl_FragCoord.xy),0).r,900.); vec3 d=uFwd+uRight*(q.x*2.-1.)+uUp*(q.y*2.-1.); float k=length(d),D=z*k; d/=k; vec3 s=vec3(0.);
  for(int i=0;i<uN;i++){ vec4 A=uL[i*3]; vec3 B=uL[i*3+1].rgb,l=A.xyz-uCam; float b=dot(l,d),h=sqrt(max(dot(l,l)-b*b,0.)+.06),g=(atan((D-b)/h)+atan(b/h))/h; if(A.w>0.){ vec3 e=d*clamp(b,0.,D)-l; float c=dot(e,uL[i*3+2].xyz)/(length(e)+1e-3); g*=smoothstep(A.w-.05,1.,c)*1.6+.05; } s+=B*max(g-.02,0.); }
  o=sound(vec4(min(s*uDens,vec3(6.)),1.)); }
)GLSL";
static const char *FS_COPY = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; void main(){ o=vec4(texture(uTex,q).rgb,0.); }
)GLSL";
// The eye's own exposure: brightness of the picture, weighted to its middle and the ground, smoothed over time in a single pixel. uRate 1 takes the new value
// at once.
static const char *FS_METER = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uZ; uniform float uRate; void main(){ float s=0.,w=0.; for(int y=0;y<11;y++)for(int x=0;x<17;x++){ vec2 u=(vec2(x,y)+.5)/vec2(17.,11.),c=u-vec2(.5,.42); float k=exp(-dot(c,c)*5.)*(texture(uZ,u).r>3000.?.25:1.); s+=k*log2(clamp(lum(textureLod(uTex,u,0.).rgb)*uExp,.006,2.5)); w+=k; }
#ifdef TOWN
#define GREY .114
#define NIGHT .056
#else
#define GREY .185
#define NIGHT .074
#endif
  float want=exp2(clamp((log2(mix(GREY,NIGHT,uNight))-s/w)*mix(PACK?.50:.42,.30,uNight),-.55,mix(PACK?1.:.55,.70,uNight))); if(odd(want)||!(want>.05&&want<20.)) want=1.; float m=s/w; if(odd(m)||!(abs(m)<50.)) m=0.; o=vec4(want,m,0.,clamp(uRate,0.,1.)); }
)GLSL";
// How much sky stands over a place, between houses and under trees. Told from a picture of all that stands, taken from above: the angle up to the roofs in twelve directions.
// r: share of the light of the whole sky that comes down to the ground, g: metres above it from which the sky is open, b: height of the ground
static const char *FS_OPEN = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; uniform vec4 uOpenAt;      // uOpenAt: half its width in metres, height of the camera, depth of the picture
float top(vec2 u){ return uOpenAt.y-1.-textureLod(uTex,u,0.).r*uOpenAt.z; }
void main(){ float R=.5/uOpenAt.x,own=top(q),low=own; for(int y=-3;y<=3;y++)for(int x=-3;x<=3;x++) low=min(low,top(q+vec2(x,y)*4.*R)); float eye=low+1.2,v=0.,hi=0.;
  for(int i=0;i<12;i++){ float a=(float(i)+.5)*.5235988; vec2 d=vec2(cos(a),sin(a))*R; float t=0.,m=0.,l=1.4; for(int k=0;k<8;k++){ float h=top(q+d*l)-eye; t=max(t,h/l); if(l<26.) m=max(m,h); l*=1.62; } v+=1./(1.+t*t); hi+=m; }
  v/=12.; if(own-low>2.6) v*=.55;      // a crown or a roof right over it
  o=vec4(v,max(hi/12.,3.),low,1.); }
)GLSL";
static const char *FS_AO = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uZ; uniform mat4 uP;
vec3 pos(vec2 u){ u=floor(u*uRes); float z=texture(uZ,(u+.5)/uRes).r; u=(u+.25)/uRes; return vec3((u*2.-1.+uP[2].xy)*z/vec2(uP[0][0],uP[1][1]),-z); }      // rebuilt where the depth was taken, else flat ground shades itself in bands
void main(){ vec3 p=pos(q); if(-p.z>120.){ o=vec4(1); return; } vec2 e=1./uRes; vec3 a=pos(q+vec2(e.x,0))-p,b=p-pos(q-vec2(e.x,0)),c=pos(q+vec2(0,e.y))-p,d=p-pos(q-vec2(0,e.y)); if(a.z<-.012&&b.z>.012){ o=vec4(1.,-p.z/120.,0.,1.); return; }      // a blade of grass or a wire: ground to its left and right, no wall that shades it
  vec3 dx=abs(a.z)<abs(b.z)?a:b,dy=abs(c.z)<abs(d.z)?c:d; vec3 n=normalize(cross(dx,dy));
  float R=.80, occ=0.; vec2 g=mod(gl_FragCoord.xy,4.); float ph=(g.x+g.y*4.)*.3927+mod(g.x*7.+g.y*3.,5.); float sr=min(R*uP[1][1]*.5/max(-p.z,.3),.16);
  for(int i=0;i<12;i++){ float t=(float(i)+.5)/12.; float an=ph+float(i)*2.39996; vec2 u=q+vec2(cos(an)*uRes.y/uRes.x,sin(an))*sr*sqrt(t); vec3 v=pos(u)-p; float l=length(v); occ+=max(dot(n,v)/(l+1e-4)-.09,0.)*smoothstep(R*1.6,R*.2,l); }
  float ao=clamp(1.-occ/12.*2.2,0.,1.); o=vec4(mix(ao,1.,smoothstep(50.,110.,-p.z)),-p.z/120.,0.,1.); }
)GLSL";
static const char *FS_BLUR = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uZ; uniform vec3 uSunS;
float rays(vec2 u){ vec2 d=uSunS.xy-u; float g=0.,jt=h21(gl_FragCoord.xy); for(int i=0;i<16;i++){ vec2 v=u+d*(float(i)+jt)/16.*.85; if(v.x<0.||v.y<0.||v.x>=1.||v.y>=1.) break; g+=step(3000.,texture(uZ,v).r)*(1.-float(i)/21.); } vec2 a=d*vec2(uRes.x/uRes.y,1.); return g/16.*exp(-dot(a,a)*2.2); }      // open sky between this pixel and the sun
void main(){ vec2 e=1./uRes; float z=texture(uTex,q).g,s=0.,w=1e-4; for(int y=-2;y<2;y++)for(int x=-2;x<2;x++){ vec2 t=texture(uTex,q+(vec2(x,y)+.5)*e).rg; float k=.02+max(0.,1.-abs(t.g-z)/(.004+z*.06)); s+=t.r*k; w+=k; } o=vec4(s/w,uSunS.z>0.?rays(q):0.,0.,1.); }
)GLSL";
static const char *FS_DOWN = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; uniform float uFirst; void main(){ vec2 e=1./vec2(textureSize(uTex,0)); vec3 c=vec3(0); float w=0.; for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){ vec3 t=min(textureLod(uTex,q+vec2(x,y)*e*mix(1.5,1.9,uFirst),0.).rgb,vec3(40.)); float k=uFirst>.5?1./(1.+max(t.r,max(t.g,t.b))):1.; c+=t*k; w+=k; } c/=w; if(uFirst>.5){ float l=max(c.r,max(c.g,c.b))*uExp/.94; c*=smoothstep(1.5,3.6,l); } o=vec4(c,1.); }
)GLSL";
static const char *FS_UP = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; void main(){ vec2 e=1./vec2(textureSize(uTex,0)); vec3 c=texture(uTex,q).rgb*4.; c+=(texture(uTex,q+vec2(e.x,0)).rgb+texture(uTex,q-vec2(e.x,0)).rgb+texture(uTex,q+vec2(0,e.y)).rgb+texture(uTex,q-vec2(0,e.y)).rgb)*2.; c+=texture(uTex,q+e).rgb+texture(uTex,q-e).rgb+texture(uTex,q+vec2(e.x,-e.y)).rgb+texture(uTex,q+vec2(-e.x,e.y)).rgb; o=vec4(c/16.,1.); }
)GLSL";
static const char *FS_POST = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uBloom,uAO,uZ,uMeter; uniform sampler2DMS uDepth; uniform vec3 uSunS; uniform vec3 uBal; uniform float uVhs,uDof,uFocus,uFade,uSat,uNear,uFar;
uniform vec2 uInner; uniform vec4 uLens;      // of a headset or a side screen: x 1: no darker rim, y: how much the view is narrowed, zw: where straight ahead is
float lin(vec2 u){ ivec2 sz=ivec2(uInner); float z=texelFetch(uDepth,clamp(ivec2(u*vec2(sz)),ivec2(0),sz-1),0).r*2.-1.; return 2.*uNear*uFar/(uFar+uNear-z*(uFar-uNear)); }
vec3 scene(vec2 u){ vec3 c=textureLod(uTex,u,0.).rgb; return c*mix(1.,texture(uAO,u).r,.90-.55*smoothstep(.35,1.4,lum(c)*uExp)); }        // occlusion mostly dims ambient light
vec3 aces(vec3 x){ return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.); }
void main(){ vec2 u=q; float t=uTime;
  if(uVhs>.01){ vec2 c=u-.5; float r2=dot(c*vec2(uRes.x/uRes.y,1.),c*vec2(uRes.x/uRes.y,1.)); u=.5+c*(1.-.15*uVhs+.13*uVhs*r2); float ln=floor(u.y*240.); u.x+=(h21(vec2(ln,floor(t*30.)))-.5)*.0012*uVhs; float tr=smoothstep(.03,.0,abs(fract(u.y*.4+t*.09)-.5)); u.x+=tr*(h21(vec2(ln,floor(t*24.)))-.35)*.0035*uVhs; }
  vec3 c;
  if(uDof>.01){ float z=lin(u),coc=clamp((z-uFocus)/z*uDof,-1.,1.); float mr=.012; vec3 s=vec3(0); float w=0.; float ph=h21(gl_FragCoord.xy)*6.28; for(int i=0;i<36;i++){ float r=sqrt((float(i)+.5)/36.),a=float(i)*2.39996+ph; vec2 v=u+vec2(cos(a)*uRes.y/uRes.x,sin(a))*r*mr; float zz=texture(uZ,v).r; float cc=clamp((zz-uFocus)/zz*uDof,-1.,1.); if(zz>z+.3) cc=min(abs(cc),abs(coc)); float k=smoothstep(r-.15,r+.15,abs(cc))+.004; s+=min(scene(v),vec3(12.))*k; w+=k; } c=s/w; c=mix(scene(u),c,smoothstep(.02,.10,max(abs(coc),.0)+.02)); }
  else c=scene(u);
  if(uVhs>.01){ vec2 e=vec2(.0015*uVhs,0.); c.r=mix(c.r,scene(u+e).r,.8); c.b=mix(c.b,scene(u-e).b,.8); }
  c+=texture(uBloom,u).rgb*.065*(1.+.7*uVhs)*mix(1.,PACK?2.4:1.5,uNight);
  c+=min(uSunCol*vec3(.35,.34,.31),vec3(1.))*texture(uAO,u).g*.24*uSunS.z;
  c=aces(c*uExp*texelFetch(uMeter,ivec2(0),0).r*(1.+.16*uVhs)); c=pow(c,vec3(1./2.2));
  float l=dot(c,vec3(.299,.587,.114)); c=mix(vec3(l),c,uSat*mix(1.,.45+.55*smoothstep(.02,.32,l),uNight)); 
#ifdef TOWN
  c=max(mix(vec3(l),c,mix(1.24,1.,uNight)),0.); c=mix(c,c*c*(3.-2.*c),mix(.15+.40*smoothstep(.10,.40,l)*(1.-smoothstep(.68,.92,l)),.13,uNight));      // contrast for what lies between: none for the shade, none for the whites
  c*=mix(vec3(1.),vec3(.97,1.,1.05),uNight*(1.-smoothstep(.12,.80,l))); const float RIM=.12;
#else
  c=mix(c,c*c*(3.-2.*c),.24*(1.-.45*uNight)); c*=mix(mix(vec3(1.005,1.,.995),vec3(.97,1.,1.05),uNight),vec3(1.035,1.0,.945),smoothstep(.12,.80,l)); c+=vec3(.012,.008,.004)*(1.-l)*(1.-uNight); const float RIM=.50;
#endif
  c*=mix(uBal,vec3(1.),uNight);
  vec2 vq=q-.5; c*=1.-dot(vq,vq)*(RIM+.22*uVhs)*(1.-uLens.x); if(uLens.y>0.) c*=1.-uLens.y*smoothstep(.27,.50,length((q-uLens.zw)*vec2(uRes.x/uRes.y,1.)));
 
  if(uVhs>.01){ float ln=.5+.5*sin(q.y*uRes.y*PI*.5); c*=1.-.05*uVhs*ln; c=mix(c,c*vec3(1.03,1.,.95)+vec3(.012,.010,.022),uVhs); c+=(h21(gl_FragCoord.xy+floor(t*30.)*7.)-.5)*.045*uVhs; }
  c+=(h21(gl_FragCoord.xy+fract(t)*91.)-.5)*.012; o=vec4(c*uFade,1.); }
)GLSL";

// The mirror over the windscreen: what is behind the car, in a dark frame with round corners.
static const char *FS_REAR = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uMeter; uniform float uFade,uSnow,uSplit; uniform vec2 uPart,uMid; void main(){ vec2 p=abs(q-.5)*uRes,h=uRes*.5; float r=uRes.y*.24; vec2 e=max(p-h+r,0.); float d=length(e)-r,b=uRes.y*.045;
  vec2 u=(q-.5)*uRes/(uRes-2.*b)*uPart+uMid,x=uPart/uRes; vec3 c=.25*(textureLod(uTex,u+x*vec2(.12,.38),0.).rgb+textureLod(uTex,u+x*vec2(-.38,.12),0.).rgb+textureLod(uTex,u+x*vec2(-.12,-.38),0.).rgb+textureLod(uTex,u+x*vec2(.38,-.12),0.).rgb);
  if(uSnow>.01){ float n=texture(uNoise,u*vec2(1.9,.5)).r*.40+texture(uNoise,u*vec2(6.,1.6)+.3).r*.35+texture(uNoise,u*vec2(9.,2.3)).b*.25; c=mix(c,envAt(vec3(0.,1.,0.),.4,3.)*(.42+.2*n),smoothstep(.86-uSnow,.98-uSnow,n)); }  // as on the window itself, see windshield.h, with the light behind it
  c*=uExp*texelFetch(uMeter,ivec2(0),0).r*.92; c=clamp((c*(2.51*c+.03))/(c*(2.43*c+.59)+.14),0.,1.); c=pow(c,vec3(1./2.2)); c=mix(c,c*vec3(.93,.98,1.03),.7);
  if(uSplit>.5) d=max(d,-abs(q.x-.5)*uRes.x-b*.5);
  c=mix(c,vec3(.030,.030,.034)+.05*smoothstep(.0,.9,q.y),smoothstep(-b-1.,-b,d)); o=vec4(c*uFade,1.-smoothstep(-1.,0.,d)); }
)GLSL";

static const char *VS_UI = R"GLSL(
layout(location=0) in vec2 aP; layout(location=1) in vec2 aUV; layout(location=2) in vec4 aC; uniform vec2 uScr; out vec2 vU; out vec4 vC; void main(){ vU=aUV; vC=aC; gl_Position=vec4(aP.x/uScr.x*2.-1.,1.-aP.y/uScr.y*2.,0.,1.); }
)GLSL";
static const char *FS_UI = R"GLSL(
in vec2 vU; in vec4 vC; out vec4 o; uniform sampler2D uFont; void main(){ float a=vU.x<0.?1.:texture(uFont,vU).r; o=vec4(vC.rgb,vC.a*a); }
)GLSL";

struct Prog {
  GLuint id = 0;
  std::vector<std::pair<std::string, GLint>> loc;
  GLint u(const char *n) {
    for (auto &l : loc)
      if (l.first == n) return l.second;
    GLint g = glGetUniformLocation(id, n);
    loc.push_back({n, g});
    return g;
  }
  void use() { glUseProgram(id); }
  void f(const char *n, float a) { glUniform1f(u(n), a); }
  void i(const char *n, int a) { glUniform1i(u(n), a); }
  void v2(const char *n, float a, float b) { glUniform2f(u(n), a, b); }
  void v3(const char *n, vec3 a) { glUniform3f(u(n), a.x, a.y, a.z); }
  void m(const char *n, const mat4 &a) { glUniformMatrix4fv(u(n), 1, GL_FALSE, a.m); }
};
// Every sampler keeps one texture unit for good, so a pass only binds what changes.
enum Unit { TU_NOISE, TU_ATLAS, TU_REFL, TU_SHADOW, TU_WEAR, TU_LDAT, TU_LIDX, TU_WAVE, TU_WORDS, TU_DEF, TU_A, TU_B, TU_C, TU_D, TU_E, TU_LEAF, TU_METER, TU_REAR, TU_ICE, TU_FAR, TU_COVER, TU_STREW, TU_MOON, TU_MILKY, TU_OPEN, TU_FACE, TU_BODY };
static bool gLawn = false;  // a city pack's lawns: darker than the parks of the built-in New York
static void gaveUp(const char *kind, const char *name, const char *log);  // report.h
static GLuint compileStage(GLenum t, const char *name, const char *src, bool common, std::string defs) {
  GLuint s = glCreateShader(t);
  defs += gLawn ? "#define TOWN\n#define LAWN (uSeas.y>.5?vec3(.225,.300,.090):vec3(.27,.40,.115))\n" : "#define LAWN (uSeas.y>.5?vec3(.62,1.16,.34):vec3(.74,1.30,.36)*1.10)\n";
  if (const char *e = getenv("GRIDLOCK_GLSL")) defs += std::string("#define ") + e + "\n";  // for trying things in a shader
  const char *p[4] = {"#version 410 core\n", defs.c_str(), common ? GLSL_COMMON : "", src};
  glShaderSource(s, 4, p, nullptr);
  glCompileShader(s);
  GLint ok;
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[4096];
    glGetShaderInfoLog(s, sizeof log, nullptr, log);
    fprintf(stderr, "shader %s failed:\n%s\n", name, log);
    gaveUp("shader", name, log);
    exit(1);
  }
  return s;
}
static Prog makeProg(const char *name, const char *vs, const char *fs, const std::string &defs = "", bool vsCommon = false, bool fsCommon = true, const char *const *capture = nullptr) {
  Prog p;
  p.id = glCreateProgram();
  GLuint a = compileStage(GL_VERTEX_SHADER, name, vs, vsCommon, defs), b = compileStage(GL_FRAGMENT_SHADER, name, fs, fsCommon, defs);
  glAttachShader(p.id, a);
  glAttachShader(p.id, b);
  if (capture) glTransformFeedbackVaryings(p.id, 5, capture, GL_INTERLEAVED_ATTRIBS);
  glLinkProgram(p.id);
  GLint ok;
  glGetProgramiv(p.id, GL_LINK_STATUS, &ok);
  if (!ok) {
    char log[4096];
    glGetProgramInfoLog(p.id, sizeof log, nullptr, log);
    fprintf(stderr, "link %s failed:\n%s\n", name, log);
    gaveUp("link", name, log);
    exit(1);
  }
  glDeleteShader(a);
  glDeleteShader(b);
  GLuint k = glGetUniformBlockIndex(p.id, "Frame");
  if (k != GL_INVALID_INDEX) glUniformBlockBinding(p.id, k, 0);
  p.use();
  static const std::pair<const char *, int> un[] = {{"uNoise", TU_NOISE}, {"uAtlas", TU_ATLAS}, {"uRefl", TU_REFL}, {"uShadow", TU_SHADOW}, {"uWear", TU_WEAR},
                                                    {"uLDat", TU_LDAT},   {"uLIdx", TU_LIDX},   {"uWave", TU_WAVE}, {"uWords", TU_WORDS},   {"uDef", TU_DEF},
                                                    {"uLeaf", TU_LEAF},   {"uMeter", TU_METER}, {"uRear", TU_REAR}, {"uIceMap", TU_ICE}, {"uCity", TU_FAR}, {"uCover", TU_COVER}, {"uStrew", TU_STREW}, {"uMoonT", TU_MOON}, {"uMilkyT", TU_MILKY}, {"uOpen", TU_OPEN}, {"uFaceT", TU_FACE}, {"uBody", TU_BODY}, {"uTex", TU_A},     {"uZ", TU_B},           {"uDepth", TU_C},
                                                    {"uBloom", TU_D},     {"uSsr", TU_D},       {"uAO", TU_E},      {"uRoof", TU_E},        {"uFont", TU_A}, {"uKeep", TU_E}, {"uCast", TU_B}};
  for (auto &q : un) {
    GLint l = glGetUniformLocation(p.id, q.first);
    if (l >= 0) glUniform1i(l, q.second);
  }
  return p;
}

// Side planes of a view volume; meshes are skipped chunk by chunk when they fall outside.
struct Cull {
  vec4 p[5];
  int n;
  Cull(const mat4 &a, bool persp) : n(persp ? 5 : 4) {  // shadow volumes only use the four sides (casters may sit nearer the sun)
    const float *m = a.m;
    for (int i = 0; i < n; i++) {
      int r = i / 2;
      float s = i & 1 ? -1.f : 1.f;
      vec4 q{m[3] + s * m[r], m[7] + s * m[4 + r], m[11] + s * m[8 + r], m[15] + s * m[12 + r]};
      float l = 1 / len(vec3{q.x, q.y, q.z});
      p[i] = {q.x * l, q.y * l, q.z * l, q.w * l};
    }
  }
  void within(vec3 sn, float far_) { p[n++] = {-sn.x, -sn.y, -sn.z, far_}; }  // shadow volumes: nothing further towards the sun than this
  bool out(vec3 c, vec3 h) const {
    for (int i = 0; i < n; i++) {
      const vec4 &q = p[i];
      if (q.x * c.x + q.y * c.y + q.z * c.z + q.w < -(fabsf(q.x) * h.x + fabsf(q.y) * h.y + fabsf(q.z) * h.z)) return true;
    }
    return false;
  }
  bool out(vec3 c, float r) const {
    for (int i = 0; i < n; i++) {
      const vec4 &q = p[i];
      if (q.x * c.x + q.y * c.y + q.z * c.z + q.w < -r) return true;
    }
    return false;
  }
};

// What tall walls hide: a small picture of 1 / distance, drawn on the CPU from the big walls nearest the camera. Whatever lies wholly behind it is never sent
// to the GPU.
struct Veil {
  static const int VW = 320, VH = 192, BK = 8;
  std::vector<float> z, lo;
  mat4 M;  // z: per pixel; lo: smallest value of each 8 x 8 block
  void begin(const mat4 &vp) {
    M = vp;
    z.assign(VW * VH, 0.f);
    lo.assign(VW / BK * (VH / BK), 0.f);
  }
  vec4 clip(vec3 p) const {
    const float *m = M.m;
    return {m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], 0, m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15]};
  }
  static vec3 pixel(vec4 c) {
    float i = 1 / c.w;
    return {(c.x * i * .5f + .5f) * VW, (c.y * i * .5f + .5f) * VH, i};
  }
  void wall(const vec3 *p) {
    vec4 a[3] = {clip(p[0]), clip(p[1]), clip(p[2])};
    vec3 q[4];
    int n = 0;
    const float N = .4f;
    for (int i = 0; i < 3; i++) {
      const vec4 &u = a[i], &v = a[(i + 1) % 3];
      if (u.w > N) q[n++] = pixel(u);
      if ((u.w > N) != (v.w > N)) {
        float t = (N - u.w) / (v.w - u.w);
        q[n++] = pixel({lerp(u.x, v.x, t), lerp(u.y, v.y, t), 0, N});
      }
    }
    for (int k = 2; k < n; k++) {
      vec3 A = q[0], B = q[k - 1], C = q[k];
      float ar = (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x);
      if (fabsf(ar) < .5f) continue;
      if (ar < 0) {
        std::swap(B, C);
        ar = -ar;
      }
      float gx = ((B.z - A.z) * (C.y - A.y) - (C.z - A.z) * (B.y - A.y)) / ar, gy = ((C.z - A.z) * (B.x - A.x) - (B.z - A.z) * (C.x - A.x)) / ar,
            z0 = A.z - gx * A.x - gy * A.y - .5f * (fabsf(gx) + fabsf(gy));
      int y0 = std::max(0, (int)std::min({A.y, B.y, C.y})), y1 = std::min(VH - 1, (int)std::max({A.y, B.y, C.y}));
      const vec3 *e[4] = {&A, &B, &C, &A};
      for (int y = y0; y <= y1; y++) {
        float cy = y + .5f, l = 0, r = VW;
        for (int i = 0; i < 3; i++) {
          float dx = e[i + 1]->x - e[i]->x, dy = e[i + 1]->y - e[i]->y, f = dx * (cy - e[i]->y) + dy * e[i]->x;
          if (dy > 1e-6f)
            r = std::min(r, f / dy);
          else if (dy < -1e-6f)
            l = std::max(l, f / dy);
          else if (f < 0)
            r = -1;
        }
        float *o = &z[y * VW], v = z0 + gy * cy + gx * .5f;
        for (int x = std::max(0, (int)ceilf(l - .5f)), xe = std::min(VW - 1, (int)floorf(r - .5f)); x <= xe; x++) o[x] = std::max(o[x], v + gx * x);
      }
    }
  }
  void finish() {
    for (int b = 0; b < VH / BK; b++)
      for (int a = 0; a < VW / BK; a++) {
        float m = 1e9f;
        for (int y = 0; y < BK; y++)
          for (int x = 0; x < BK; x++) m = std::min(m, z[(b * BK + y) * VW + a * BK + x]);
        lo[b * (VW / BK) + a] = m;
      }
  }
  bool hides(vec3 c, vec3 h) const {
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, zn = 0;
    for (int i = 0; i < 8; i++) {
      vec4 q = clip({c.x + (i & 1 ? h.x : -h.x), c.y + (i & 2 ? h.y : -h.y), c.z + (i & 4 ? h.z : -h.z)});
      if (q.w < .3f) return false;
      vec3 s = pixel(q);
      x0 = std::min(x0, s.x);
      x1 = std::max(x1, s.x);
      y0 = std::min(y0, s.y);
      y1 = std::max(y1, s.y);
      zn = std::max(zn, s.z);
    }
    int a0 = std::max(0, (int)floorf(x0) - 1), a1 = std::min(VW - 1, (int)floorf(x1) + 1), b0 = std::max(0, (int)floorf(y0) - 1),
        b1 = std::min(VH - 1, (int)floorf(y1) + 1);
    zn *= 1.002f;  // a pixel of margin, so nothing peeps past the edge of a wall
    for (int b = b0 / BK; b <= b1 / BK; b++)
      for (int a = a0 / BK; a <= a1 / BK; a++) {
        if (lo[b * (VW / BK) + a] > zn) continue;
        for (int y = std::max(b0, b * BK), ye = std::min(b1, b * BK + BK - 1); y <= ye; y++)
          for (int x = std::max(a0, a * BK), xe = std::min(a1, a * BK + BK - 1); x <= xe; x++)
            if (z[y * VW + x] <= zn) return false;
      }
    return true;
  }
  // Clip the whole shadow against the camera before testing it behind a wall.
  bool hidesShadow(const Cull &view, vec3 c, float radius, vec3 sun) const {
    float end = 1e9f;
    float r = radius + .75f;  // include the shadow filter and normal offset
    for (int i = 0; i < view.n; i++) {
      vec4 p = view.p[i];
      vec3 n{p.x, p.y, p.z};
      float d = dot(n, sun);
      if (d > 1e-5f) end = std::min(end, (dot(n, c) + p.w + r) / d);
    }
    if (end < 0) return true;
    if (end > 160) return false;
    vec3 h{r, r, r}, span{fabsf(sun.x), fabsf(sun.y), fabsf(sun.z)};
    // Short pieces near the caster keep a long shadow from crossing a doorway.
    for (float a = 0, step = 8; a < end; a += step, step *= 3) {
      float half = .5f * std::min(end - a, step);
      if (!hides(c - sun * (a + half), h + span * half)) return false;
    }
    return true;
  }
};

// Families of materials, one shader each. Ground never casts shadows; panes are blended last.
enum Fam : uint8_t { FM_BASE, FM_GROUND, FM_WALL, FM_RICH, FM_CUT, FM_PANE, FM_BODY, FM_N };
static Fam famOf(uint8_t m) {
  switch (m) {
    case M_ASPHALT:
    case M_PAINT:
    case M_SIDEWALK:
    case M_PAVER:
      return FM_GROUND;
    case M_BRICK:
    case M_STONE:
    case M_WINDOW:
    case M_FACADE:
    case M_CURTAIN:
      return FM_WALL;
    case M_SHOPWIN:
    case M_WATER:
    case M_RIVER:
    case M_SCREEN:
    case M_GRASS:
    case M_ROCK:
      return FM_RICH;
    case M_SIGN:
    case M_LEAF:
    case M_FENCE:
      return FM_CUT;
    case M_PANE:
      return FM_PANE;
    case M_WEAR:
    case M_HAIR:
    case M_FLESH:
    case M_BODY:
      return FM_BODY;
    default:
      return FM_BASE;
  }
}
struct GVtx {
  vec3 p;
  uint32_t n;
  vec2 uv;
  uint8_t c[4], m[4];
};  // what the GPU gets: 32 bytes, normal in 10 bits an axis
static const int LODS = 4;
static const float LOD_SIZE[LODS] = {0, .06f, .15f, .4f};  // levels of detail: parts below this size in metres are gone and points closer than it are merged
struct Chunk {
  vec3 c, h;
  uint32_t first[LODS], n[LODS];
  Fam fam;
  vec3 at, reach;  // the box its level goes by: with houses in it that of all families in the cell, so that wall, door and glass change together
  bool fitting;
};  // centre, half size, index range of each level
struct Cooked {
  std::vector<GVtx> v;
  std::vector<uint32_t> i;
  std::vector<Chunk> ch;
  std::vector<vec3> wall;
  vec3 lo, hi;
};  // a mesh sorted for the GPU, and the corners of its biggest walls; made on any thread
// Finds equal keys: same(i, j) compares two items, hash(i) mixes one; returns for each item the first one equal to it.
template <class H, class E>
static std::vector<uint32_t> firstOf(uint32_t n, H &&hash, E &&same) {
  uint32_t cap = 16;
  while (cap < n * 2) cap *= 2;
  std::vector<uint32_t> tab(cap, ~0u), o(n);
  for (uint32_t i = 0; i < n; i++) {
    uint32_t h = hash(i) * 2654435761u;
    for (h = (h ^ h >> 15) & (cap - 1);; h = (h + 1) & (cap - 1)) {
      if (tab[h] == ~0u) {
        tab[h] = o[i] = i;
        break;
      }
      if (same(tab[h], i)) {
        o[i] = tab[h];
        break;
      }
    }
  }
  return o;
}
struct Cell3 {
  int x, y, z;
  bool operator==(const Cell3 &o) const { return x == o.x && y == o.y && z == o.z; }
  uint32_t mix() const { return (uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u ^ (uint32_t)z * 83492791u; }
};
static std::vector<Cell3> cellsOf(const Mesh &m, float k) {
  std::vector<Cell3> o(m.v.size());
  for (size_t i = 0; i < o.size(); i++) {
    vec3 p = m.v[i].p;
    o[i] = {(int)floorf(p.x * k), (int)floorf(p.y * k), (int)floorf(p.z * k)};
  }
  return o;
}
static const uint8_t TWIG = 240;  // the roughness that marks them, see Kit::grownTree()
// Coarsest level at which each triangle still shows, judged by the whole connected piece it belongs to: a small box counts as small, a sliver of a wall does
// not.
static std::vector<uint8_t> partLevels(const Mesh &m) {
  const uint32_t nv = (uint32_t)m.v.size();
  auto cl = cellsOf(m, 512);
  auto up = firstOf(nv, [&](uint32_t i) { return cl[i].mix(); }, [&](uint32_t a, uint32_t b) { return cl[a] == cl[b]; });
  auto root = [&](uint32_t i) {
    while (up[i] != i) i = up[i] = up[up[i]];
    return i;
  };
  for (size_t t = 0; t + 2 < m.i.size(); t += 3) {
    uint32_t a = root(m.i[t]), b = root(m.i[t + 1]), c = root(m.i[t + 2]);
    up[b] = a;
    up[root(c)] = a;
  }
  std::vector<vec3> lo(nv, vec3{1e9f, 1e9f, 1e9f}), hi(nv, vec3{-1e9f, -1e9f, -1e9f});
  for (uint32_t i = 0; i < nv; i++) {
    uint32_t r = root(i);
    vec3 p = m.v[i].p;
    lo[r] = {std::min(lo[r].x, p.x), std::min(lo[r].y, p.y), std::min(lo[r].z, p.z)};
    hi[r] = {std::max(hi[r].x, p.x), std::max(hi[r].y, p.y), std::max(hi[r].z, p.z)};
  }
  std::vector<uint8_t> o(m.i.size() / 3);
  for (size_t t = 0; t < o.size(); t++) {
    uint32_t r = root(m.i[t * 3]);
    vec3 d = hi[r] - lo[r];
    float a = std::max(d.x, std::max(d.y, d.z)), c = std::min(d.x, std::min(d.y, d.z)), b = d.x + d.y + d.z - a - c, s = sqrtf(a * std::max(b, a * .02f));
    int k = LODS - 1;
    while (k > 0 && s < LOD_SIZE[k] * 1.5f) k--;
    o[t] = famOf(m.v[m.i[t * 3]].m[0]) == FM_CUT ? LODS - 1 : (uint8_t)k;
    if (const Vtx &v = m.v[m.i[t * 3]]; v.m[0] == M_WOOD && v.m[1] == TWIG) o[t] = std::min<uint8_t>(o[t], 1);  // the lesser limbs of a tree: from 70 m on the crown alone
  }
  return o;  // leaves are small but make up a tree
}
// Sorts triangles by family and cell, turns them to face along their normals, and adds the coarser levels, which use the same vertices. grain: cell size in
// metres, 0 for a single cell; lod: false for meshes that are rebuilt every frame.
static Cooked cook(const Mesh &m, float grain, bool lod = true, const std::vector<uint32_t> *own = nullptr) {  // own: which thing a point belongs to, when each can be taken away by itself
  Cooked o;
  size_t nt = m.i.size() / 3;
  o.i.resize(nt * 3);
  o.v.resize(m.v.size());
  o.lo = {1e9f, 1e9f, 1e9f};
  o.hi = {-1e9f, -1e9f, -1e9f};
  auto cell = [&](float v) { return (uint32_t)std::max(0, std::min(1023, (int)floorf((v + 4096) / grain))); };
  for (size_t k = 0; k < m.v.size(); k++) {
    const Vtx &a = m.v[k];
    auto q = [](float f) { return (uint32_t)((int)lrintf(clampf(f, -1, 1) * 511) & 1023); };
    GVtx &g = o.v[k];
    g.p = a.p;
    g.n = q(a.n.x) | q(a.n.y) << 10 | q(a.n.z) << 20;
    g.uv = a.uv;
    memcpy(g.c, a.c, 4);
    memcpy(g.m, a.m, 4);
  }
  std::vector<uint64_t> key;
  key.reserve(nt);
  const uint32_t COARSE = 1u << 31;  // what only the coarser levels show goes last in its part, so that the finest is one run
  const bool levels = lod && nt >= 60;
  for (size_t t = 0; t < nt; t++) {
    const Vtx &a = m.v[m.i[t * 3]];
    if (a.lod == 2 && !levels) continue;
    // Each cell picks its level by itself. With a wall in one and what stands for it from afar in the next, both were gone at some distances.
    const vec2 at = a.lod && a.house ? m.house[a.house - 1] : vec2{a.p.x, a.p.z};
    uint32_t area = grain > 0 ? cell(at.x) << 10 | cell(at.y) : 0;
    if (grain > 0 && (a.m[0] == M_INDOOR || (a.m[0] == M_SIGN && a.m[3] == 61))) {
      // Keep a shelf in its own shop. A long wall in the same box defeats culling.
      const vec3 b = m.v[m.i[t * 3 + 1]].p - a.p, c = m.v[m.i[t * 3 + 2]].p - a.p;
      if (dot(b, b) < 16 && dot(c, c) < 16) {
        auto small = [](float v) { return (uint32_t)(int)floorf(v / 5) & 1023; };
        // Separate the stock downstairs, the signs above it and the next floor.
        vec3 centre = a.p + (b + c) / 3;
        uint32_t band = (uint32_t)(int)floorf(centre.y / 3) & 127;
        area = (band << 25) | (1u << 24) | (small(centre.x) << 10) | small(centre.z);
      }
    }
    key.push_back((uint64_t)((uint32_t)famOf(a.m[0]) << 20 | area) << 32 | (a.lod == 2 ? COARSE : 0) | (uint32_t)t);
  }
  nt = key.size();
  o.i.resize(nt * 3);
  if (grain > 0)
    std::sort(key.begin(), key.end());
  else {
    size_t at[FM_N + 1] = {};
    for (uint64_t k : key) at[(k >> 52) + 1]++;
    for (int f = 0; f < FM_N; f++) at[f + 1] += at[f];
    std::vector<uint64_t> t(nt);
    for (uint64_t k : key) t[at[k >> 52]++] = k;
    key.swap(t);
  }
  std::vector<std::pair<uint32_t, size_t>> homes;  // cell, part
  for (size_t t = 0; t < nt;) {
    size_t e = t, fine = 0;
    bool home = false;
    uint64_t k0 = key[t] >> 32;
    vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
    Chunk c{};
    for (; e < nt && key[e] >> 32 == k0; e++) {
      const uint32_t *w = &m.i[(size_t)((uint32_t)key[e] & ~COARSE) * 3];
      fine += !((uint32_t)key[e] & COARSE);
      const Vtx &va = m.v[w[0]], &vb = m.v[w[1]], &vc = m.v[w[2]];
      home |= va.lod && va.house;
      bool rev = lod && dot(cross(vb.p - va.p, vc.p - va.p), va.n + vb.n + vc.n) < 0;
      for (int j = 0; j < 3; j++) {
        uint32_t q = o.i[e * 3 + j] = w[rev ? 2 - j : j];
        vec3 p = m.v[q].p;
        lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
        hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
      }
    }
    c.c = (lo + hi) * .5f;
    c.h = (hi - lo) * .5f;
    c.fam = (Fam)((k0 >> 20) & 15);
    c.at = c.c, c.reach = c.h;
    if (home) homes.push_back({(uint32_t)(k0 & 0xfffff), o.ch.size()});
    c.fitting = (k0 & (1u << 24)) != 0;
    for (int l = 0; l < LODS; l++) {
      c.first[l] = (uint32_t)t * 3;
      c.n[l] = (uint32_t)(l ? e - t : fine) * 3;
    }
    o.ch.push_back(c);
    o.lo = {std::min(lo.x, o.lo.x), std::min(lo.y, o.lo.y), std::min(lo.z, o.lo.z)};
    o.hi = {std::max(hi.x, o.hi.x), std::max(hi.y, o.hi.y), std::max(hi.z, o.hi.z)};
    t = e;
  }
  std::sort(homes.begin(), homes.end());
  for (size_t a = 0, b; a < homes.size(); a = b) {
    vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
    for (b = a; b < homes.size() && homes[b].first == homes[a].first; b++) {
      const Chunk &c = o.ch[homes[b].second];
      const vec3 p = c.c - c.h, q = c.c + c.h;
      lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)}, hi = {std::max(hi.x, q.x), std::max(hi.y, q.y), std::max(hi.z, q.z)};
    }
    for (size_t k = a; k < b; k++) o.ch[homes[k].second].at = (lo + hi) * .5f, o.ch[homes[k].second].reach = (hi - lo) * .5f;
  }
  for (size_t t = 0; t < nt && lod; t++) {
    const Vtx &a = m.v[o.i[t * 3]], &b = m.v[o.i[t * 3 + 1]], &c = m.v[o.i[t * 3 + 2]];
    bool indoor = grain > 0 && a.m[0] == M_INDOOR;
    if ((indoor || famOf(a.m[0]) == FM_WALL || a.m[0] == M_ROOF) && len(cross(b.p - a.p, c.p - a.p)) > (indoor ? 6 : 20))
      for (vec3 p : {a.p, b.p, c.p}) o.wall.push_back(p);
  }
  if (!levels) return o;
  auto lev = partLevels(m);
  const std::vector<uint32_t> full = o.i;
  std::vector<uint32_t> all;  // of each part, the finest level and what only the others show
  for (auto &c : o.ch) all.push_back(c.n[1]);
  o.i.reserve(nt * 6);
  auto near_ = [&](uint32_t a, uint32_t b) {  // two house fronts share a corner but not their windows: there the texture coordinates have to agree too
    if (own && (*own)[a] != (*own)[b]) return false;
    const uint8_t k = m.v[a].m[0];
    if (k == M_SIGN) return m.v[a].uv.x == m.v[b].uv.x && m.v[a].uv.y == m.v[b].uv.y;  // letters side by side: a corner taken from the next one tears both
    if (k == M_ASPHALT && m.v[a].m[1] == 255) return m.v[b].m[1] == 255 && fabsf(m.v[a].uv.x - m.v[b].uv.x) + fabsf(m.v[a].uv.y - m.v[b].uv.y) < .8f;  // lanes side by side, see townWear
    if (k != M_FACADE && k != M_CURTAIN && k != M_WINDOW && k != M_SHOPWIN && k != M_SCREEN) return true;
    vec2 d = m.v[a].uv - m.v[b].uv;
    const float t = k == M_SCREEN ? .01f : .8f;
    return fabsf(d.x) < t && fabsf(d.y) < t && abs(m.v[a].c[0] - m.v[b].c[0]) + abs(m.v[a].c[1] - m.v[b].c[1]) + abs(m.v[a].c[2] - m.v[b].c[2]) < 12;
  };
  for (int l = 1; l < LODS; l++) {  // merge points of one material that face the same way and share a cell of this level's size
    auto cl = cellsOf(m, 1 / LOD_SIZE[l]);
    std::vector<uint32_t> tag(m.v.size());
    for (size_t i = 0; i < tag.size(); i++) {
      const Vtx &v = m.v[i];
      tag[i] = (uint32_t)(lrintf(v.n.x * 1.4f) + 1) | (uint32_t)(lrintf(v.n.y * 1.4f) + 1) << 2 | (uint32_t)(lrintf(v.n.z * 1.4f) + 1) << 4 |
               (uint32_t)v.m[0] << 6 | (uint32_t)(v.c[0] >> 6) << 14 | (uint32_t)(v.c[1] >> 6) << 16 | (uint32_t)(v.c[2] >> 6) << 18 |
               (uint32_t)(v.m[2] >> 5) << 20;
    }
    auto rep = firstOf((uint32_t)m.v.size(), [&](uint32_t i) { return cl[i].mix() ^ tag[i] * 40503u; },
                       [&](uint32_t a, uint32_t b) { return tag[a] == tag[b] && cl[a] == cl[b] && near_(a, b); });
    for (auto &c : o.ch) {
      uint32_t f = (uint32_t)o.i.size();
      for (uint32_t k = c.first[0], e = k + all[&c - o.ch.data()]; k < e; k += 3) {
        const uint8_t own_ = m.v[full[k]].lod;
        if (own_ == 1) continue;
        if (own_ == 2 || m.v[full[k]].m[0] == M_HAND) {  // keep both independent even where they meet at the pin
          o.i.insert(o.i.end(), &full[k], &full[k] + 3);
          continue;
        }
        if (lev[(uint32_t)key[k / 3]] < l) continue;
        uint32_t q[3] = {full[k], full[k + 1], full[k + 2]};
        if (c.fam != FM_CUT)
          for (uint32_t &i : q) i = rep[i];
        else if (m.v[q[0]].m[0] == M_LEAF && m.v[q[0]].m[3] < 200 &&
                 ((m.v[q[0]].m[3] > 155 && m.v[q[0]].m[3] < 190) || m.v[q[0]].m[1] == 255 ? m.v[q[0]].m[1] < (l == 1 ? 95 : l == 2 ? 138 : 172)  // the boughs of a tree: those deep inside go first
                                                                 : l > 1 && (uint32_t)key[k / 3] / 2 * 2654435761u >> 24 > (l == 2 ? 190u : 130u)))
          continue;
        if (const Vtx &a = m.v[q[0]]; l > 1 && a.m[0] == M_LEAF && a.m[3] > 155 && a.m[3] < 230) {  // a bough is no longer folded: its outer corners alone, see Kit::leafCard
          bool half = false;
          for (uint32_t i : q) half |= m.v[i].uv.x == 1;
          if (half) continue;
          for (uint32_t &i : q) i += m.v[i].uv.x == .5f;
        }
        if (q[0] == q[1] || q[1] == q[2] || q[0] == q[2]) continue;
        o.i.insert(o.i.end(), q, q + 3);
      }
      c.first[l] = f;
      c.n[l] = (uint32_t)o.i.size() - f;
    }
  }
  return o;
}
// The short form of cook() for the mesh of all that moves, which is made anew for every picture: one part per family, a single level, one box around
// everything, and the memory is kept.
static void brew(const Mesh &m, Cooked &o) {
  static const std::array<uint8_t, 256> FAM = [] {
    std::array<uint8_t, 256> t;
    for (int i = 0; i < 256; i++) t[i] = famOf((uint8_t)i);
    return t;
  }();
  const size_t nv = m.v.size(), nt = m.i.size() / 3;
  o.v.resize(nv);
  o.i.resize(nt * 3);
  o.ch.clear();
  float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
  for (size_t k = 0; k < nv; k++) {
    const Vtx &a = m.v[k];
    GVtx &g = o.v[k];
    auto q = [](float f) { return (uint32_t)((int)(clampf(f, -1, 1) * 511 + 512.5f) - 512) & 1023; };
    g.p = a.p;
    g.n = q(a.n.x) | q(a.n.y) << 10 | q(a.n.z) << 20;
    g.uv = a.uv;
    memcpy(g.c, a.c, 4);
    memcpy(g.m, a.m, 4);
    const float p[3] = {a.p.x, a.p.y, a.p.z};
    for (int j = 0; j < 3; j++) {
      lo[j] = std::min(lo[j], p[j]);
      hi[j] = std::max(hi[j], p[j]);
    }
  }
  uint32_t n[FM_N] = {}, at[FM_N] = {};
  for (size_t t = 0; t < nt; t++) n[FAM[m.v[m.i[t * 3]].m[0]]] += 3;
  for (int f = 1; f < FM_N; f++) at[f] = at[f - 1] + n[f - 1];
  o.lo = {lo[0], lo[1], lo[2]};
  o.hi = {hi[0], hi[1], hi[2]};
  for (int f = 0; f < FM_N; f++)
    if (n[f]) {
      Chunk c{};
      c.c = (o.lo + o.hi) * .5f;
      c.h = (o.hi - o.lo) * .5f;
      c.at = c.c, c.reach = c.h;
      c.fam = (Fam)f;
      for (int l = 0; l < LODS; l++) {
        c.first[l] = at[f];
        c.n[l] = n[f];
      }
      o.ch.push_back(c);
    }
  for (size_t t = 0; t < nt; t++) {
    const uint32_t *w = &m.i[t * 3];
    uint32_t &k = at[FAM[m.v[w[0]].m[0]]];
    memcpy(&o.i[k], w, 12);
    k += 3;
  }
}
struct InstV {
  float m[12];
  float tint[4];
  float def, pad[3];
};  // one instance as the vertex shader reads it
struct GpuMesh {
  int posed = -1;  // first vertex in the shared buffer of posed people, already in world space
  GLuint vao = 0, vb = 0, ib = 0;
  mutable GLuint vaoI = 0;
  GLsizei n = 0;
  size_t bytes = 0;
  std::vector<Chunk> ch;
  std::vector<vec3> wall;
  bool lies = false;  // too low for a shadow or a mirror, see turf.h
  vec3 c, h;  // vaoI: the same buffers with per-instance attributes; wall: big walls, three corners each; c, h: bounds
  void layout(GLuint &a) const {
    glGenVertexArrays(1, &a);
    glBindVertexArray(a);
    glBindBuffer(GL_ARRAY_BUFFER, vb);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ib);
    for (int k = 0; k < 5; k++) glEnableVertexAttribArray(k);
    glVertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(GVtx), (void *)offsetof(GVtx, p));
    glVertexAttribPointer(1, 4, GL_INT_2_10_10_10_REV, 1, sizeof(GVtx), (void *)offsetof(GVtx, n));
    glVertexAttribPointer(2, 2, GL_FLOAT, 0, sizeof(GVtx), (void *)offsetof(GVtx, uv));
    glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, 1, sizeof(GVtx), (void *)offsetof(GVtx, c));
    glVertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, 1, sizeof(GVtx), (void *)offsetof(GVtx, m));
  }
  void bind() {
    if (!vb) {
      glGenBuffers(1, &vb);
      glGenBuffers(1, &ib);
      layout(vao);
    }
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vb);
  }
  void known(const Cooked &m) {  // what it is made of: from here on it is drawn
    ch = m.ch;
    wall = m.wall;
    c = (m.lo + m.hi) * .5f;
    h = (m.hi - m.lo) * .5f;
    const size_t b = m.v.size() * sizeof(GVtx) + m.i.size() * 4;
    Cost::held += (long long)b - (long long)bytes, bytes = b;
    n = 0;
    for (auto &q : ch) n += (GLsizei)q.n[0];
  }
  void commit(const Cooked &m, bool dyn = false) {  // GL thread only
    bind();
    GLenum use = dyn ? GL_STREAM_DRAW : GL_STATIC_DRAW;
    glBufferData(GL_ARRAY_BUFFER, m.v.size() * sizeof(GVtx), m.v.data(), use);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, m.i.size() * 4, m.i.data(), use);
    known(m);
    Cost::sent += bytes;
  }
  // The same a piece at a time, for a mesh that nobody sees yet: at most room bytes now. at: how far it has come. True once all of it is there.
  bool send(const Cooked &m, size_t &at, size_t &room) {
    const size_t V = m.v.size() * sizeof(GVtx), I = m.i.size() * 4;
    if (at >= V + I && vb) return true;
    if (!room) return false;
    const bool first = !vb;
    bind();
    if (first) glBufferData(GL_ARRAY_BUFFER, V, nullptr, GL_STATIC_DRAW), glBufferData(GL_ELEMENT_ARRAY_BUFFER, I, nullptr, GL_STATIC_DRAW);
    while (room && at < V + I) {
      const bool v = at < V;
      const size_t from = v ? at : at - V, k = std::min(room, (v ? V : I) - from);
      glBufferSubData(v ? GL_ARRAY_BUFFER : GL_ELEMENT_ARRAY_BUFFER, from, k, (const char *)(v ? (const void *)m.v.data() : (const void *)m.i.data()) + from);
      at += k, room -= k, Cost::sent += k;
    }
    if (at < V + I) return false;
    known(m);
    return true;
  }
  void upload(const Mesh &m, bool dyn = false) {
    if (!dyn) return commit(cook(m, 0));
    static Cooked o;
    brew(m, o);
    commit(o, true);
  }  // small things that move or repeat; tiles are cooked with a grain
  void free() {
    if (vb) {
      glDeleteVertexArrays(1, &vao);
      if (vaoI) glDeleteVertexArrays(1, &vaoI);
      glDeleteBuffers(1, &vb);
      glDeleteBuffers(1, &ib);
    }
    Cost::held -= bytes, bytes = 0;
    vao = vaoI = vb = ib = 0;
    n = 0;
    ch.clear();
    wall.clear();
  }
  // Draws k instances of one family, whose data starts at byte `at` of the instance buffer.
  void instances(GLuint ivb, size_t at, int k, int fam, int lod) const {
    for (auto &q : ch)
      if (q.fam == fam && q.n[lod]) {
        if (!vaoI) {
          layout(vaoI);
          for (int a = 5; a < 10; a++) {
            glEnableVertexAttribArray(a);
            glVertexAttribDivisor(a, 1);
          }
        }
        glBindVertexArray(vaoI);
        glBindBuffer(GL_ARRAY_BUFFER, ivb);
        for (int a = 0; a < 4; a++) glVertexAttribPointer(5 + a, 4, GL_FLOAT, 0, sizeof(InstV), (void *)(at + a * 16));
        glVertexAttribPointer(9, 1, GL_FLOAT, 0, sizeof(InstV), (void *)(at + offsetof(InstV, def)));
        glDrawElementsInstanced(GL_TRIANGLES, (GLsizei)q.n[lod], GL_UNSIGNED_INT, (void *)(size_t)(q.first[lod] * 4), k);
        Cost::calls++, Cost::runs++, Cost::tris += (double)q.n[lod] * k / 3;
      }
  }
};

#include "skinning.h"

struct Target {
  GLuint fb = 0, tex = 0, depth = 0;
  int w = 0, h = 0;
};
static GLuint makeTex(int w, int h, GLenum ifmt, GLenum fmt, GLenum type, const void *px, bool lin = true, GLenum wrap = GL_CLAMP_TO_EDGE) {
  GLuint t;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glTexImage2D(GL_TEXTURE_2D, 0, ifmt, w, h, 0, fmt, type, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, lin ? GL_LINEAR : GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, lin ? GL_LINEAR : GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
  return t;
}
static void mips() {
  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 8);
}

struct View {
  vec3 eye, at;
  float fov = 1.0f, roll = 0;
  vec3 up{0, 1, 0};
  float dof = 0, focus = 6, vhs = 0, fade = 1, sat = 1.04f;
  vec3 keep;
  float low = 0;
  bool live = false;
  int tailCam = -1;  // vehicle carrying the reversing camera
  uint32_t trailerGen = 0;  // still in the shot while the camera returns to the tractor
};  // live: the camera behind the player. What moves in between it and keep, or the point low metres below, is drawn thin
// One of several pictures of the same moment: an eye of a headset, or one of three screens, see screens.h and vr.h. l, r, d, u: tangents of the angles to its edges, seen from eye along fwd.
struct Facet {
  vec3 eye, fwd, right, up;
  float l = -1, r = 1, d = -1, u = 1;
  GLuint fb = 0;
  int x = 0, y = 0, w = 0, h = 0;  // where it goes. All of one moment are of one size
  GLuint mask = 0;                 // triangles of what the glass of a headset never shows, corners as in l to u
  int maskN = 0;
  mat4 P(float n, float f) const {
    mat4 m = mPersp(1, 1, n, f);
    m.m[0] = 2 / (r - l), m.m[5] = 2 / (u - d), m.m[8] = (r + l) / (r - l), m.m[9] = (u + d) / (u - d);
    return m;
  }
  mat4 V() const { return mLook(eye, eye + fwd, up); }
};
static float gWide = 0;  // the picture reaches further to the sides than the angle in View says, for a headset or three screens: tangent of its rim, else 0
// The writing over the picture hangs in the world as a sheet of glass, seen from the head: what it says about a place has to stand before that place.
static struct Sheet {
  bool on = false;    // in this picture
  bool clear = false;  // what is written goes on glass and not on the picture: alpha has to come out right
  mat4 VP;
  bool at(vec3 p, float W, float H, float &x, float &y) const {
    const float *m = VP.m, w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
    if (w < .1f) return false;
    const vec3 c = xform(VP, p);
    x = (c.x / w * .5f + .5f) * W, y = (.5f - c.y / w * .5f) * H;
    return true;
  }
  void blend() const {
    if (clear) glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    else glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  }
} gSheet;
struct Puddle {
  float x, z, r, sq;
};
struct PartV {
  float px, py, pz, s;
  uint8_t c[4];
  float qx, qy, k, pad;
};

// Time of day and weather. hour runs 0..24; everything that changes with it reads it here.
struct Env {
  static constexpr float FAST = 1 / 3.f;  // game minutes per real second when he plays alone: twenty times as fast as life
  float hour = 17.1f, rain = 0, wet = 0, fog = 0;
  bool live = false;  // in a shared world hour and day are those on the clocks of London, and nothing he does moves them, see Net::tock
  float utc = 0;      // then: how far those clocks are ahead of UTC, as the server says; 0: worked out from the date
  float rail = 0;     // then: hour and number of the trains' own day, which goes on at FAST, or one would come by every two hours
  int railDay = 0;
  bool calm = false;  // alone: he waits for a bus or rides one, and the clock goes as in life, see buses.h
  float pace = 1;     // then: a late bus slows the clock down a little, and is on time again
  double lag = 0;     // hours the trains have got ahead of it meanwhile
  float rate() const { return live ? 1 / 60.f : calm ? pace / 60 : FAST; }
  float railHour() const { return live ? rail : (float)fmod(hour + lag, 24.); }
  int railDate() const { return live ? railDay : day + (int)floor((hour + lag) / 24); }
  enum Season { SPRING, SUMMER, AUTUMN, WINTER };
  int day = 0;          // the date, in days since 1970
  int season = AUTUMN;  // follows from it, see Front::apply
  bool real = false;    // the sun goes by the date, else by what suits the season
  float snow = 0;       // how much of it lies about, 0 .. 1: the shaders draw it, and whatever slides may ask
  float white = 0;      // whether what falls is snow
  float cloud = 0, temp = 10;  // of all this decides weather.h
  float water = 0;      // of wet, what everybody in one world agrees on: ice follows from it
  vec3 ice;             // how far ice has formed where water lies: x on bridges, y on roads, z on those that are salted. See Weather::freeze, Snow::ice
  bool rose = false;    // seen through pink glasses
  float pink = 0;       // how much of their colour is on the picture: none in a room, where he takes them off
  float late() const { return season == WINTER ? -2.1f : season == SUMMER ? .5f : season == SPRING ? -.4f : 0; }  // hours the sun sets later than in autumn, and rises earlier
  float dec() const { return season == WINTER ? -20.f : season == SUMMER ? 23.f : season == SPRING ? 8.f : 15.f; }
  float slept = 0;  // minutes gone by at a stroke, until the phone has taken note
  double fine = 0;  // the hour to the last bit
  float seen = -1;  // hour as pass() left it
  void pass(float minutes) {
    if (minutes > 1) slept += minutes;  // not the clock as it runs
    if (hour != seen) fine = hour;  // somebody has set the clock
    fine += minutes / 60.;          // a tick at life's pace is less than a float holds beside twenty o'clock
    if (fine >= 24) fine -= 24, day++;
    hour = seen = (float)fine;
    if (hour >= 24) hour = seen = 0, fine = 0, day++;
  }
  static std::string clock(float h) {
    const int m = (int)(fmodf(h + 24, 24.f) * 60);
    return std::to_string((m / 60 + 11) % 12 + 1) + (m % 60 < 10 ? ":0" : ":") + std::to_string(m % 60) + (m < 720 ? " AM" : " PM");
  }
  static int dayOf(int y, int m, int d) {  // Howard Hinnant's way through the calendar
    y -= m <= 2;
    const int era = (y >= 0 ? y : y - 399) / 400, yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
  }
  static void dateOf(int day, int &y, int &m, int &d) {
    const int z = day + 719468, era = (z >= 0 ? z : z - 146096) / 146097, doe = z - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365,
              doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    d = doy - (153 * mp + 2) / 5 + 1;
    m = mp + (mp < 10 ? 3 : -9);
    y = yoe + era * 400 + (m <= 2);
  }
  static int yearDay(int day) {
    int y, m, d;
    dateOf(day, y, m, d);
    return day - dayOf(y, 1, 1);
  }
  float leafDay() const { return rose ? 196.f : (float)yearDay(day); }  // for the trees, see leafLife() in LEAF_GLSL
  static int seasonOf(int day) {
    int y, m, d;
    dateOf(day, y, m, d);
    const int q = m * 100 + d;
    return q < 316 || q >= 1201 ? WINTER : q < 601 ? SPRING : q < 916 ? SUMMER : AUTUMN;
  }
  static std::string date(int day, bool week = true) {
    static const char *W[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"}, *M[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
    int y, m, d;
    dateOf(day, y, m, d);
    return (week ? std::string(W[weekday(day)]) + " " : std::string()) + M[m - 1] + " " + std::to_string(d) + (week ? "" : " " + std::to_string(y));
  }
  static int weekday(int day) { return ((day + 4) % 7 + 7) % 7; }  // 0 is Sunday
  // London, Ontario: clocks go forward on the second Sunday of March and back on the first of November.
  static float clockOf(int day, float h) {
    int y, m, d;
    dateOf(day, y, m, d);
    const auto sunday = [&](int month, int n) { return dayOf(y, month, 7 * n) - weekday(dayOf(y, month, 7 * n)); };
    const double t = day + h / 24;
    return t >= sunday(3, 2) + 2 / 24. && t < sunday(11, 1) + 2 / 24. ? -4.f : -5.f;
  }
  // The other way round: the hours of that day at which the upper rim of the sun comes up and goes down.
  static vec2 daylight(int day) {
    const float zone = clockOf(day, 12), noon = 12 + 81.25f / 15 + zone;
    vec2 o;
    for (int k = 0; k < 2; k++) {
      float a = noon, b = noon + (k ? 11.f : -11.f);
      for (int i = 0; i < 14; i++) (overhead(day, (a + b) * .5f, zone).y > -.0145f ? a : b) = (a + b) * .5f;
      (k ? o.y : o.x) = a;
    }
    return o;
  }
  // Towards the sun over London, x east and z south: the usual short formula, good to a hundredth of a degree: quick, for all who only want to know how high he stands. The sky itself goes by heavens().
  static vec3 overhead(int day, float h, float zone) {
    const double D = 3.14159265358979 / 180, n = day - 10957.5 + (h - zone) / 24, g = (357.529 + .98560028 * n) * D, L = (280.459 + .98564736 * n + 1.915 * sin(g) + .020 * sin(2 * g)) * D, e = 23.437 * D,
                 dec = asin(sin(e) * sin(L)), ha = fmod(280.46062 + 360.98564737 * n - 81.25, 360) * D - atan2(cos(e) * sin(L), cos(L)), la = 42.98 * D;
    return vec3{(float)(-cos(dec) * sin(ha)), (float)(sin(la) * sin(dec) + cos(la) * cos(dec) * cos(ha)), (float)(sin(la) * cos(dec) * cos(ha) - cos(la) * sin(dec))};
  }
  float ahead() const { return live && utc != 0 ? 12.9f - (12 + 81.25f / 15) - utc : 0; }  // of the sun of orb() before the clocks of London, in a shared world
  vec3 sunAt(int d, float h) const {
    if (!real) h += ahead();
    if (!real) return orb(fmodf(h + 48, 24.f), dec());
    return overhead(d, h, utc != 0 ? utc : clockOf(d, h));
  }
  // 0 by day .. 1. In a city pack as deep as the sun stands: street lamps come on some fifteen minutes after sunset, as London's do.
  float night() const {
    if (real) {
      thread_local float h0 = -1, u0 = 0, n0 = 0;  // asked for every car
      thread_local int d0 = 0;
      if (h0 != hour || d0 != day || u0 != utc) h0 = hour, d0 = day, u0 = utc, n0 = smooth(.0175f, -.156f, sunAt(day, hour).y);
      return n0;
    }
    float h = fmodf(hour + ahead() + 24, 24.f);
    return h > 12 ? smooth(18.6f, 20.4f, h - late()) : 1 - smooth(5.2f, 6.8f, h + late());
  }
  bool lamps() const { return night() > .25f; }
  bool dim() const { return lamps() || rain > .3f || fog > .25f; }  // whoever drives has his lights on
  float air() const { return temp; }  // degrees outside, for a thermometer
  // New York: towards the sun as seen from the turned Manhattan grid in late summer: it sets over New Jersey. In the afternoon it
  // lags a little to the south, so that it still reaches into the cross streets.
  static vec3 orb(float hour, float dec) {
    float ha = (hour - 12.9f) * PI / 12, la = 40.7f * PI / 180;
    dec *= PI / 180;
    float up = sinf(la) * sinf(dec) + cosf(la) * cosf(dec) * cosf(ha), east = -cosf(dec) * sinf(ha),
          north = cosf(la) * sinf(dec) - sinf(la) * cosf(dec) * cosf(ha),
          g = (29 + (dec > 0 ? 38 * smooth(12.5f, 16.5f, hour) * smooth(19.8f, 17.3f, hour) : 0)) * PI / 180;
    return norm(vec3{east * cosf(g) - north * sinf(g), up, -(north * cosf(g) + east * sinf(g))});
  }
};
static Env gEnv;

// Sun, moon, planets and stars as they stand over the city at this moment, see heaven.h. In a shared world that is the sky of the real London at this minute.
// New York has it for the evening of 21 September 2002; only its sun goes its own way, see Env::orb().
static const Heaven::Now &heavens() {
  thread_local Heaven::Now o;
  thread_local float h0 = -1, u0 = 0;
  thread_local int d0 = -1;
  thread_local bool r0 = false;
  const Env &e = gEnv;
  if (h0 != e.hour || d0 != e.day || u0 != e.utc || r0 != e.real) {
    h0 = e.hour, d0 = e.day, u0 = e.utc, r0 = e.real;
    if (e.real) Heaven::look(e.day, e.hour, e.utc != 0 ? e.utc : Env::clockOf(e.day, e.hour), Heaven::LONDON, o);
    else Heaven::look(Env::dayOf(2002, 9, 21) + (e.hour < 12), e.hour + e.ahead() - .08, -4, Heaven::YORK, o);
  }
  return o;
}

// Colours of sky and light by the height of the sun, in linear HDR units; blended between rows.
enum Pal {
  PA_HOR,
  PA_HOR2,
  PA_MID,
  PA_MID2,
  PA_ZEN,
  PA_GLOW,
  PA_HAZE,
  PA_HAZE2,
  PA_UP,
  PA_DOWN,
  PA_SIDE,
  PA_BACK,
  PA_CLOUD,
  PA_CLOUD2,
  PA_RIM,
  PA_SUN,
  PA_N
};  // horizon on the sun's side and opposite, the same further up, zenith, glow around the sun, haze likewise, ambient light from above, below, the sun's side
    // and behind, clouds lit, shaded and rimmed, sunlight
struct SkyKey {
  float e, exp;
  vec3 c[PA_N];
};  // e: degrees above the horizon; exp: exposure
static const SkyKey SKY[] = {{-18,
                              1.95f,
                              {{.066f, .044f, .034f},
                               {.056f, .040f, .036f},
                               {.021f, .019f, .026f},
                               {.018f, .018f, .028f},
                               {.0055f, .0075f, .017f},
                               {0, 0, 0},
                               {.050f, .036f, .029f},
                               {.044f, .034f, .031f},
                               {.072f, .074f, .100f},
                               {.082f, .062f, .048f},
                               {0, 0, 0},
                               {0, 0, 0},
                               {.030f, .029f, .038f},
                               {.014f, .014f, .020f},
                               {0, 0, 0},
                               {0, 0, 0}}},
                             {-9,
                              1.75f,
                              {{.080f, .050f, .050f},
                               {.050f, .050f, .078f},
                               {.035f, .038f, .078f},
                               {.026f, .034f, .082f},
                               {.012f, .018f, .050f},
                               {.05f, .02f, .01f},
                               {.060f, .046f, .046f},
                               {.044f, .045f, .066f},
                               {.072f, .085f, .145f},
                               {.060f, .050f, .050f},
                               {.004f, .003f, .002f},
                               {0, 0, 0},
                               {.055f, .050f, .070f},
                               {.028f, .028f, .046f},
                               {0, 0, 0},
                               {0, 0, 0}}},
                             {-4,
                              1.42f,
                              {{.60f, .22f, .11f},
                               {.16f, .15f, .23f},
                               {.30f, .20f, .26f},
                               {.085f, .11f, .24f},
                               {.030f, .055f, .16f},
                               {.75f, .30f, .10f},
                               {.36f, .20f, .14f},
                               {.13f, .13f, .19f},
                               {.17f, .19f, .30f},
                               {.085f, .075f, .085f},
                               {.06f, .035f, .025f},
                               {.02f, .014f, .012f},
                               {.60f, .28f, .20f},
                               {.12f, .11f, .18f},
                               {.5f, .18f, .07f},
                               {0, 0, 0}}},
                             {0,
                              1.12f,
                              {{1.32f, .53f, .20f},
                               {.40f, .31f, .42f},
                               {.74f, .39f, .37f},
                               {.19f, .24f, .46f},
                               {.050f, .105f, .29f},
                               {1.3f, .44f, .13f},
                               {.86f, .41f, .23f},
                               {.29f, .27f, .36f},
                               {.40f, .40f, .52f},
                               {.19f, .16f, .16f},
                               {.15f, .085f, .05f},
                               {.08f, .05f, .035f},
                               {1.45f, .66f, .36f},
                               {.28f, .24f, .34f},
                               {1.1f, .45f, .15f},
                               {1.15f, .44f, .14f}}},
                             {6,
                              .99f,
                              {{1.42f, .82f, .42f},
                               {.50f, .44f, .52f},
                               {.78f, .56f, .44f},
                               {.22f, .33f, .60f},
                               {.062f, .145f, .38f},
                               {1.1f, .58f, .24f},
                               {.92f, .60f, .37f},
                               {.38f, .40f, .50f},
                               {.56f, .58f, .70f},
                               {.27f, .22f, .195f},
                               {.17f, .11f, .07f},
                               {.115f, .075f, .05f},
                               {1.45f, .92f, .60f},
                               {.38f, .36f, .46f},
                               {1.0f, .55f, .22f},
                               {2.35f, 1.22f, .55f}}},
                             {15,
                              .94f,
                              {{1.36f, .88f, .49f},
                               {.52f, .50f, .60f},
                               {.78f, .60f, .45f},
                               {.23f, .37f, .65f},
                               {.068f, .168f, .43f},
                               {1.0f, .58f, .25f},
                               {.92f, .65f, .42f},
                               {.40f, .45f, .58f},
                               {.62f, .67f, .79f},
                               {.30f, .25f, .215f},
                               {.17f, .12f, .075f},
                               {.125f, .085f, .055f},
                               {1.25f, .98f, .76f},
                               {.40f, .41f, .51f},
                               {.95f, .55f, .22f},
                               {2.75f, 1.72f, .95f}}},
                             {30,
                              .94f,
                              {{1.30f, .88f, .50f},
                               {.52f, .53f, .64f},
                               {.78f, .60f, .44f},
                               {.23f, .38f, .66f},
                               {.070f, .175f, .44f},
                               {1.0f, .58f, .25f},
                               {.90f, .65f, .43f},
                               {.40f, .46f, .60f},
                               {.64f, .70f, .82f},
                               {.31f, .26f, .22f},
                               {.17f, .12f, .075f},
                               {.125f, .085f, .055f},
                               {1.16f, .98f, .82f},
                               {.40f, .42f, .52f},
                               {.95f, .55f, .22f},
                               {2.62f, 1.80f, 1.10f}}},
                             {62,
                              .84f,
                              {{.86f, .92f, 1.0f},
                               {.66f, .76f, .92f},
                               {.42f, .58f, .86f},
                               {.27f, .46f, .80f},
                               {.075f, .20f, .52f},
                               {.55f, .50f, .42f},
                               {.62f, .70f, .80f},
                               {.50f, .62f, .80f},
                               {.72f, .82f, .98f},
                               {.40f, .38f, .35f},
                               {.10f, .09f, .08f},
                               {.11f, .10f, .085f},
                               {1.20f, 1.18f, 1.15f},
                               {.52f, .56f, .64f},
                               {.3f, .28f, .24f},
                               {2.62f, 2.32f, 1.94f}}}};

struct Light {
  vec3 p, c;
  float r;
  vec3 d;
  float cone;
};  // point light when cone is 0, else a spot along d with cos half-angle cone
struct FrameU {
  mat4 sh[4];
  vec4 pal[18], pud[16], rip[8];
  vec4 sunT, sunC, sky, moon, envA, envB, grid, fog, rainP;
  mat4 rainM;
  vec4 seas, edge, edgeK, hor[8], ice, year, dome, openK, out, arcade, courts, concourse, games, cinema, gate;
};  // the shaders' Frame block, std140

// Everything as large as the picture but the samples, which are two thirds of it, see Renderer::samples. One set for each step of the sharpness; what has been made is kept.
struct Targets {
  int W = 0, H = 0, made = 0;
  static const int BL = 5;
  Target hdr, refl, zT, ssrT, aoT, aoB, airT, bloom[BL];
  Target also[2];  // hdr of the second and third lens: drops on glass look into the picture before, which has to be their own
};

#include "night.inc"

struct Renderer : Targets {
  Night night;
  static const int SM = 2048, CASC = 4, GRID = 96, LMAX = 480, DMAX = 160, KITS = 40 /* customized cars in one picture */, KITROWS = 5;
  static constexpr float CELL = 7;  // shadow map size and cascades, light grid cells and their size in metres, lights and bent vehicles per frame
  bool pack = false;
  float hor[32] = {};  // how high the buildings stand round the camera, see World::horizon
  Prog open, scene[FM_N], low[FM_N], cover, seen, bodyCover, bodySeen, depth, depthCut, farCast, sky, part, rainP, linz, joinP, ssr, ssrMix, probe, air, copy, meter, ao, blur, down, up, post, ui;
  GpuMesh dyn;
  Skinning skin;
  std::vector<const GpuMesh *> statics, glassy;
  struct Fade {
    std::vector<const GpuMesh *> m;
    float k;
    bool rest;
  };
  std::vector<Fade> fades;  // fades: pairs of meshes changing places in the main view. The first covers k of each pixel's samples, the other the rest
  std::vector<Light> lights;
  int statVer = 0;
  GLuint farPic = 0, farCover = 0, farStrew = 0;  // the whole city from the air, see World::farPicture and cityCol()
  void farPicture(int w, int h, const std::vector<uint8_t> &px, const std::vector<uint8_t> &cover, int n, const std::vector<uint8_t> &strew, vec4 k) {
    farPic = makeTex(w, h, GL_SRGB8_ALPHA8, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    mips();
    farCover = makeTex(w, h, GL_RG8, GL_RG, GL_UNSIGNED_BYTE, cover.data());
    mips();
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 2);
    farStrew = makeTex(n, n, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, strew.data(), true, GL_REPEAT);
    mips();
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 2);  // it is to fade, and more of them cost .2 ms from the air
    for (int f = 0; f < FM_N; f++)
      for (Prog *p : {&scene[f], &low[f], &seen})
        if (p->id) p->use(), glUniform4f(p->u("uCityK"), k.x, k.y, k.z, k.w);  // there is no low program of panes, and an error left here would tell stock() that the card has no room
  }
  GLuint noise = 0, wear = 0, wave = 0, atlas = 0, font = 0, words = 0, emptyVao = 0, ubo = 0, ivb = 0, defTex = 0, leaf = 0, lDat = 0, lIdx = 0, smTex = 0,
         smFb[CASC] = {}, keepTex = 0, keepFb[2] = {}, roofTex = 0, roofFb = 0, highTex = 0, highFb = 0;
  struct Rear {
    bool on = false;
    vec3 up;
    bool seat = false, over = false;
    float snow = 0;
    bool sides = false;  // tall mirrors only, also shown side by side over the hood
    struct Glass {
      vec3 eye, at;
      bool present = false;
      float clip = 0;
    } glass[3];  // left, right, inside
  } rear;  // what the driver sees over his shoulder, asked for anew every picture
  Target rearT;
  struct {  // past the border of a city pack, set by edge.h for every picture. k: uEdgeK
    vec4 box{0, 0, 0, 0}, k{0, 0, 0, 0};
    float dark = 0;  // 1: no daylight is left out here, wherever one looks
    struct Wire {
      vec3 p;
      float h;
      bool cone;
      float a;
    };
    std::vector<Wire> wire;  // trees: foot, height, spruce or crown, how bright
    GLuint vao = 0, vb = 0;
    GLsizei n[2] = {};
  } edge;
  Prog wireP;
  void wires(const mat4 &vp, vec3 eye, float w, float h) {
    if (edge.wire.empty()) return;
    if (!edge.vao) {
      std::vector<float> v;
      const auto line = [&](vec3 a, vec3 b) {
        for (int c : {0, 1, 2, 2, 1, 3}) v.insert(v.end(), {a.x, a.y, a.z, b.x, b.y, b.z, c & 1 ? 1.f : -1.f, c & 2 ? 1.f : 0.f});
      };
      const auto round = [](float r, float y, int k, int n) { return vec3{r * cosf(k * TAU / n), y, r * sinf(k * TAU / n)}; };
      for (int cone = 0; cone < 2; cone++) {
        const GLsizei was = (GLsizei)v.size() / 8;
        const int n = cone ? 6 : 7, m = cone ? 6 : 5;
        const auto at = [&](int k, int j) {  // ring j of m from below
          const float t = (float)j / m;
          const float u = fabsf(fmodf(sinf((k % n) * 12.9898f + j * 78.233f) * 43.758f, 1));  // no two sides alike
          return cone ? round(.19f * (1 - t) * (j % 2 ? .72f : 1) * (.85f + .3f * u), .10f + .90f * t - (j % 2 ? 0 : .02f * u), k, n)
                      : round(.34f * powf(sinf(PI * t), .7f) * (.68f + .42f * u), .62f - .36f * cosf(PI * t) + (j && j < m ? .05f * (u - .5f) : 0), k, n);
        };
        line({0, 0, 0}, {0, cone ? .12f : .30f, 0});
        for (int j = 0; j < m; j++)
          for (int k = 0; k < n; k++) {
            line(at(k, j), at(k, j + 1));
            if (j) line(at(k, j), at(k + 1, j));
            if (j && j < m - 1 && (!cone || j % 2)) line(at(k, j), at(k + 1, j + 1));
          }
        edge.n[cone] = (GLsizei)v.size() / 8 - was;
      }
      glGenVertexArrays(1, &edge.vao);
      glGenBuffers(1, &edge.vb);
      glBindVertexArray(edge.vao);
      glBindBuffer(GL_ARRAY_BUFFER, edge.vb);
      glBufferData(GL_ARRAY_BUFFER, v.size() * 4, v.data(), GL_STATIC_DRAW);
      for (int k = 0; k < 3; k++) {
        glEnableVertexAttribArray(k);
        glVertexAttribPointer(k, k < 2 ? 3 : 2, GL_FLOAT, 0, 32, (void *)(size_t)(k * 12));
      }
    }
    common(wireP, eye, w, h);
    wireP.m("uVP", vp);
    glBindVertexArray(edge.vao);
    for (auto &q : edge.wire) {
      glUniform4f(wireP.u("uAt"), q.p.x, q.p.y, q.p.z, q.h);
      wireP.f("uK", q.a);
      glDrawArrays(GL_TRIANGLES, q.cone ? edge.n[0] : 0, edge.n[q.cone]);
    }
  }
  Prog rearP;
  Target eyeT;
  GLuint seenQ[3][3] = {};  // for each lens: whether something mirrored in the last pictures: most dry ones have nothing, and need none of that work
  int seenAt = 0;
  bool seenOn[3][3] = {}, mirrors = true, asked = false;
  bool glassLooks = false;  // drops or snow on a windshield, which look into the smaller copies of the picture before
  void look(int lens = 0, int of = 1) {
    GLuint &q = seenQ[lens][seenAt];
    if (!q) glGenQueries(1, &q);
    if (seenOn[lens][seenAt]) {
      GLuint64 any = 1;
      glGetQueryObjectui64v(q, GL_QUERY_RESULT, &any);  // three pictures old, so nobody waits
      mirrors = any || (lens && mirrors);
    }
    full(ssrT);
    glColorMask(0, 0, 0, 0);
    probe.use();
    glBeginQuery(GL_ANY_SAMPLES_PASSED, q);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glEndQuery(GL_ANY_SAMPLES_PASSED);
    glColorMask(1, 1, 1, 1);
    seenOn[lens][seenAt] = true;
    if (lens == of - 1) seenAt = (seenAt + 1) % 3;
  }
  std::vector<Targets> kept;  // the sets for the other steps
  bool plenty = false;        // of memory on the card: else no more than two of them
  vec3 lastEye{1e9f, 0, 0};
  float lastHour = -9, lastT = 0, beams = 1;
  vec4 cab[3];  // axes of the vehicle the camera is in, each over half its size, w: less its middle. Nothing falls in there
  Prog lampP;
  GLuint lampVao = 0, lampVb = 0;
  int lampN = 0;
  void farLamps(const std::vector<vec4> &at) {  // w: 1 a yellow one
    if (!lampVao) glGenVertexArrays(1, &lampVao), glGenBuffers(1, &lampVb);
    glBindVertexArray(lampVao);
    glBindBuffer(GL_ARRAY_BUFFER, lampVb);
    glBufferData(GL_ARRAY_BUFFER, at.size() * sizeof(vec4), at.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, 0, sizeof(vec4), nullptr);
    lampN = (int)at.size();
    night.city(at);
  }
  GLuint partVao = 0, partVb = 0, uiVao = 0, uiVb = 0;
  vec3 sun{0, 1, 0}, sunCol, shSun{0, 0, 0};
  float exposure = .94f, scale = 1;
  std::vector<Puddle> pud;
  vec4 rip[8];
  float nearZ = .16f;  // farther only in a picture from above, see Game::chartOf
  static constexpr float farZ = 6000;
  bool flatLight = false;  // no shadows, for the same
  FrameU fr;
  std::vector<PartV> parts;
  struct Inst {
    const GpuMesh *m;
    mat4 x;
    vec4 tint;
    int def, thin;
  };
  std::vector<Inst> insts;
  int thin = 0;  // thin: how many of a pixel's four samples to leave out, for things that stand in the way of the camera
  // Queue a mesh for this frame. tint.rgb multiplies car paint (tint.w > 0 turns it on); def is a row of the deformation texture, or -1.
  void inst(const GpuMesh *m, const mat4 &x, vec4 tint = {1, 1, 1, 0}, int def = -1) { insts.push_back({m, x, tint, def, thin}); }
  // Uploads one vehicle's lattice for this frame (displacement of each node in the body frame, metres; node (i, j, k) is at index (i * LY + j) * LZ + k) and
  // returns the row to pass to inst(), or -1 when the frame is full.
  std::vector<vec4> defs;
  int defN = 0;
  int defRow(vec3 half, float cy, const vec3 *d) {
    if (defN >= DMAX) return -1;
    vec4 *o = &defs[defN * (LN + 1)];
    for (int i = 0; i < LN; i++) o[i] = {d[i].x, d[i].y, d[i].z, 0};
    o[LN] = {half.x, half.y, half.z, cy};
    return defN++;
  }
  // The paint of one customized car for this frame, see coat(). Returns the w that its colour takes, or 1, plain paint, when there is no room left.
  std::vector<vec4> kits;
  int kitN = 0;
  float kitRow(const vec4 *q) {
    if (kitN >= KITS) return 1;
    kits.resize(KITS * KITROWS * 3);
    std::copy(q, q + KITROWS * 3, &kits[kitN * KITROWS * 3]);
    return (float)(1 + ++kitN);
  }
  // Queue a light for this frame. col: linear light on a surface close to it (1 is a pool under a street lamp, daylight is about 3; it falls to a third a
  // quarter of the way out). r: reach in metres. d, cone: spot direction and cosine of its half angle; leave out for a point light.
  void light(vec3 p, vec3 col, float r, vec3 d = {0, 0, 0}, float cone = 0) { lights.push_back({p, col, r, d, cone}); }

  vec4 courts{}, concourse{}, games{}, cinema{}, gate{};  // gate: the nearest door of a mall, x, z and the way out of it, twice as long while the camera is inside
  std::function<float(vec3, float, vec3)> roofShade;
  vec4 arcade{0, 0, 0, 1};
  vec4 outage;  // x, z, radius: no lamp and no window burns there; w: 1, or how far it has gone out
  float power(vec3 p) const { return len(vec2{p.x - outage.x, p.z - outage.y}) < outage.z ? 1 - outage.w : 1; }
  std::vector<vec4> bulbs;  // w: 1 a yellow one
  enum { ICE = 256 };  // squares of 2 m to a side of the chart of where ice forms, see Snow::chart. It goes round and round
  vec4 ice;
  std::vector<vec4> iceMap = std::vector<vec4>(ICE * ICE);
  // Height of the ground about the eye, by half metres, 64 x 64 of them that go round: where drops burst. See Wet in windshield.h
  std::vector<float> wetY = std::vector<float>(64 * 64, -1e4f);
  bool wetNew = false;
  GLuint wetTex = 0;
  std::function<void(const mat4 &, vec3, float, float)> wetGlass;  // drops on the windows of cars, see windshield.h
  bool iceNew = false, iceAgain = false;  // Again: all of it anew
  GLuint iceTex = 0;
  static bool amber(float x, float z) { return !gLawn || (((int)floorf(x) * 13 ^ (int)floorf(z) * 7) & 7) < 2; }  // by the foot of the lamp. In London three in four are white by now
  void lamp(vec3 p, vec3 foot) { bulbs.push_back({p.x, p.y, p.z, amber(foot.x, foot.z) ? 1.f : 0.f}); }  // the standard street lamp; p: its bulb
  void lampLights(vec3 eye) {
    for (const vec4 &b : bulbs) {
      const vec3 p{b.x, b.y, b.z};
      if (float k = smooth(185, 125, len(flat(p - eye))) * fr.sky.w * power(p); k > 0) light(p, (b.w > .5f ? vec3{2.5f, 1.43f, .60f} : vec3{1.95f, 1.72f, 1.36f}) * k, 22, {0, -1, 0}, .26f);
    }
    bulbs.clear();
  }  // farther away lampGlow in the shaders takes over

  void init(const std::function<void(float)> &show) {  // show: told now and then how far it has come, 0 .. 1 of the whole start
    skin.init();
    static const char *fam[FM_N] = {"P_BASE", "P_GROUND", "P_WALL", "P_RICH", "P_CUT", "P_PANE", "P_BASE\n#define P_BODY"};
    for (int f = 0; f < FM_N; f++) {
      std::string d = std::string("#define COLOUR\n#define ") + fam[f] + "\n" + (f == FM_CUT ? LEAF_GLSL : "");
      if (f == FM_BODY && getenv("GRIDLOCK_SHOTS")) d += "#define ROCKET_CAST\n";
      scene[f] = makeProg(fam[f], VS_SCENE, FS_SCENE, d);
      if (f != FM_PANE) low[f] = makeProg(fam[f], VS_SCENE, FS_SCENE, d + "#define LOW\n#define MIRROR\n");
      if (f == FM_CUT) cover = makeProg("P_CUT, cover", VS_SCENE, FS_SCENE, d + "#define COVER\n"), seen = makeProg("P_CUT, seen", VS_SCENE, FS_SCENE, d + "#define SEEN\n");
      if (f == FM_BODY && gLawn) {
        bodyCover = makeProg("crowd cover", VS_SCENE, FS_SCENE, d + "#define COVER\n");
        bodySeen = makeProg("crowd colour", VS_SCENE, FS_SCENE, d + "#define SEEN\n");
      }
      show(.1f + .05f * (f + 1));
    }
    depth = makeProg("depth", VS_SCENE, "void main(){}", "", false, false);
    depthCut = makeProg("depth cut-out", VS_SCENE, FS_DEPTH, std::string("#define CUTDEPTH\n") + LEAF_GLSL, false, false);
    sky = makeProg("sky", VS_FULL, FS_SKY, "#define RAWSKY\n");
    night.init();
    wireP = makeProg("wire", VS_WIRE, FS_WIRE, "", true);
    part = makeProg("particles", VS_PART, FS_PART, "", true);
    lampP = makeProg("far lamps", VS_LAMP, FS_LAMP, "", true);
    rainP = makeProg("rain", VS_RAIN, FS_RAIN, "", true);
    linz = makeProg("depth resolve", VS_FULL, FS_LINZ);
    joinP = makeProg("sample resolve", VS_FULL, FS_JOIN);
    ssr = makeProg("reflections", VS_FULL, FS_SSR);
    probe = makeProg("probe", VS_FULL, FS_PROBE);
    ssrMix = makeProg("reflection mix", VS_FULL, FS_SSRMIX);
    air = makeProg("air light", VS_FULL, FS_AIR);
    copy = makeProg("copy", VS_FULL, FS_COPY);
    farCast = makeProg("far casters", VS_FULL, FS_FARCAST);
    rearP = makeProg("rear", VS_FULL, FS_REAR);
    meter = makeProg("exposure meter", VS_FULL, FS_METER);
    ao = makeProg("ao", VS_FULL, FS_AO);
    open = makeProg("open sky", VS_FULL, FS_OPEN);
    blur = makeProg("blur", VS_FULL, FS_BLUR);
    down = makeProg("down", VS_FULL, FS_DOWN);
    up = makeProg("up", VS_FULL, FS_UP);
    post = makeProg("post", VS_FULL, FS_POST);
    ui = makeProg("ui", VS_UI, FS_UI, "", false, false);
    glGenVertexArrays(1, &emptyVao);
    makeWear();
    makeWaves();
    makeLeaves();
    glGenBuffers(1, &ubo);
    glGenBuffers(1, &ivb);
    auto depthArray = [&](GLuint &t, GLuint *fb, int n, bool cmp) {
      glGenTextures(1, &t);
      glBindTexture(GL_TEXTURE_2D_ARRAY, t);
      glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT32F, SM, SM, n, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
      GLenum f = cmp ? GL_LINEAR : GL_NEAREST;
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, f);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, f);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
      if (cmp) {
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
      }
      glGenFramebuffers(n, fb);
      for (int i = 0; i < n; i++) {
        glBindFramebuffer(GL_FRAMEBUFFER, fb[i]);
        glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, t, 0, i);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        glClear(GL_DEPTH_BUFFER_BIT);
      }
    };
    depthArray(smTex, smFb, CASC, true);
    depthArray(keepTex, keepFb, 2, false);
    wetTex = makeTex(64, 64, GL_R32F, GL_RED, GL_FLOAT, wetY.data(), false);
    iceTex = makeTex(ICE, ICE, GL_RGBA16F, GL_RGBA, GL_FLOAT, iceMap.data(), false);
    highTex = makeTex(512, 512, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, false);
    glGenFramebuffers(1, &highFb);
    glBindFramebuffer(GL_FRAMEBUFFER, highFb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, highTex, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    for (Target &t : openT) t = makeTarget(256, 256, GL_RGBA16F, false);
    roofTex = makeTex(512, 512, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, false);
    glGenFramebuffers(1, &roofFb);
    glBindFramebuffer(GL_FRAMEBUFFER, roofFb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, roofTex, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    defs.resize(DMAX * (LN + 1));
    defTex = makeTex(LN + 1, DMAX, GL_RGBA32F, GL_RGBA, GL_FLOAT, defs.data(), false);
    lDat = makeTex(3, LMAX + KITS * KITROWS, GL_RGBA32F, GL_RGBA, GL_FLOAT, nullptr, false);
    lIdx = makeTex(GRID * 4, GRID, GL_RGBA16UI, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT, nullptr, false);
    glGenVertexArrays(1, &partVao);
    glGenBuffers(1, &partVb);
    glBindVertexArray(partVao);
    glBindBuffer(GL_ARRAY_BUFFER, partVb);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, 0, sizeof(PartV), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(PartV), (void *)16);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, 0, sizeof(PartV), (void *)20);
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 2, GL_FLOAT, 0, sizeof(PartV), (void *)28);
    glGenVertexArrays(1, &uiVao);
    glGenBuffers(1, &uiVb);
    glBindVertexArray(uiVao);
    glBindBuffer(GL_ARRAY_BUFFER, uiVb);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, 0, 32, (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, 0, 32, (void *)8);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, 0, 32, (void *)16);
  }
  void makeNoise() {  // R,G: tiling fbm   B: fine grain   A: fbm for cracks
    const int N = 512;
    std::vector<uint16_t> px(N * N * 4);
    Rng r(5);
    std::vector<float> g(N * N * 4);
    auto b16 = [](float v) { return (uint16_t)(sat(v) * 65535 + .5f); };  // 16 bits, or the broad layers would show steps
    auto layer = [&](int ch, int f, float amp) {
      std::vector<float> l(f * f);
      for (auto &v : l) v = r.f();
      for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
          float u = (float)x * f / N, v = (float)y * f / N;
          int a = (int)u, b = (int)v;
          u -= a;
          v -= b;
          u = u * u * (3 - 2 * u);
          v = v * v * (3 - 2 * v);
          float t = lerp(lerp(l[b * f + a], l[b * f + (a + 1) % f], u), lerp(l[(b + 1) % f * f + a], l[(b + 1) % f * f + (a + 1) % f], u), v);
          g[(y * N + x) * 4 + ch] += t * amp;
        }
    };
    for (int c : {0, 1, 3}) {
      float a = .5f;
      for (int f = 8; f <= 256; f *= 2) {
        layer(c, f, a);
        a *= .5f;
      }
    }
    for (int i = 0; i < N * N; i++) {
      for (int c : {0, 1, 3}) px[i * 4 + c] = b16((g[i * 4 + c] / .984f - .5f) * 1.5f + .5f);
    }
    std::vector<float> w(N * N), b(N * N);
    for (auto &v : w) v = r.f() - .5f;  // grain with its low frequencies removed, so tiling never shows as bands
    for (int pass = 0; pass < 2; pass++) {
      const auto &src = pass ? b : w;
      std::vector<float> t(N * N);
      for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
          float sum = 0;
          for (int k = -3; k <= 3; k++) sum += pass ? src[((y + k) & (N - 1)) * N + x] : src[y * N + ((x + k) & (N - 1))];
          t[y * N + x] = sum / 7;
        }
      b.swap(t);
    }
    for (int i = 0; i < N * N; i++) px[i * 4 + 2] = b16(w[i] - b[i] + .5f);
    noise = makeTex(N, N, GL_RGBA16, GL_RGBA, GL_UNSIGNED_SHORT, px.data(), true, GL_REPEAT);
    mips();
  }
  void makeWear() {  // tiling road wear, 12 m across.  R: cracks  G: tar sealant  B: alligator cracking  A: drips
    const int N = 2048;
    const float S = N / 12.f;
    std::vector<uint8_t> px((size_t)N * N * 4, 0);
    Rng r(41);
    auto dab = [&](float x, float y, float rad, int ch, float v) {
      int q = (int)ceilf(rad + .5f), ix = (int)floorf(x), iy = (int)floorf(y);
      for (int j = -q; j <= q; j++)
        for (int i = -q; i <= q; i++) {
          float dx = ix + i + .5f - x, dy = iy + j + .5f - y, a = sat(rad + .5f - sqrtf(dx * dx + dy * dy)) * v;
          uint8_t &o = px[((size_t)((iy + j) & (N - 1)) * N + ((ix + i) & (N - 1))) * 4 + ch];
          o = std::max(o, MB::b8(a));
        }
    };
    std::function<void(float, float, float, float, float, int)> crack = [&](float x, float y, float dir, float L, float w,
                                                                            int depth) {  // jagged walk with side branches, tapering out
      float a = dir, k = 1;
      for (float s = 0; s < L; s += 1) {
        if (r.chance(.22f)) a += r.r(-.75f, .75f);
        a += (dir - a) * .07f;
        dir += r.r(-.012f, .012f);
        if (r.chance(.03f)) k = r.r(.35f, 1.25f);
        x += cosf(a);
        y += sinf(a);
        dab(x, y, w * k * (1 - .7f * s / L), 0, .95f);
        if (depth < 2 && r.chance(.0035f)) crack(x, y, dir + (r.chance(.5f) ? 1 : -1) * r.r(.5f, 1.3f), L * r.r(.10f, .32f), w * .75f, depth + 1);
      }
    };
    for (int i = 0; i < 17; i++) crack(r.r(0, N), r.r(0, N), (r.chance(.6f) ? 0 : PI / 2) + r.r(-.35f, .35f), S * r.r(2.5f, 9), r.r(.7f, 1.35f), 0);
    for (int i = 0; i < 7; i++) {
      float x = r.r(0, N), y = r.r(0, N), d = r.r(0, TAU), a = d, w = r.r(3.2f, 4.6f), k = 1, L = S * r.r(2, 6);
      for (float s = 0; s < L; s += 1.5f) {
        a += r.r(-.09f, .09f) + (d - a) * .012f;
        k = clampf(k + r.r(-.05f, .05f), .7f, 1.25f);
        x += cosf(a) * 1.5f;
        y += sinf(a) * 1.5f;
        dab(x, y, w * k * smooth(0, 30, std::min(s, L - s)), 1, 1);
      }
    }
    const int C = 80;
    std::vector<vec2> P(C * C);
    for (int i = 0; i < C * C; i++) P[i] = {(i % C + r.r(.12f, .88f)) * N / C, (i / C + r.r(.12f, .88f)) * N / C};
    for (int j = 0; j < C; j++)
      for (int i = 0; i < C; i++)
        for (int e = 0; e < 2; e++) {
          if (r.chance(.13f)) continue;
          int i2 = i + (e == 0), j2 = j + (e == 1);
          vec2 a = P[j * C + i], b = P[(j2 % C) * C + i2 % C];
          if (i2 == C) b.x += N;
          if (j2 == C) b.y += N;
          vec2 m = (a + b) * .5f + vec2{r.r(-4, 4), r.r(-4, 4)};
          float w = r.r(.45f, 1.0f);
          for (int h = 0; h < 2; h++) {
            vec2 u = h ? m : a, v = h ? b : m;
            float L = len(v - u);
            for (float s = 0; s < L; s += 1) {
              vec2 q = u + (v - u) * (s / L);
              dab(q.x, q.y, w, 2, .9f);
            }
          }
        }
    for (int i = 0; i < 34; i++) {
      float x = r.r(0, N), y = r.r(0, N), sp = r.r(8, 60);
      for (int k = r.i(26) + 4; k > 0; k--) {
        float a = r.r(0, TAU), d = sp * r.f();
        dab(x + cosf(a) * d, y + sinf(a) * d, r.r(.8f, 5.5f) * (1 - .6f * d / sp), 3, r.r(.25f, .8f));
      }
    }
    wear = makeTex(N, N, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, px.data(), true, GL_REPEAT);
    mips();
  }
  void makeWaves() {  // tiling wind waves. RG: slope  B: slope squared, so that mip levels know how rough the water inside a pixel is  A: height
    const int N = 256;
    std::vector<float> g((size_t)N * N * 4, 0);
    Rng r(99);
    struct Wv {
      int a, b;
      float ph, amp;
    };
    std::vector<Wv> w;
    for (int i = 0; i < 46; i++) {
      float k = 1.5f * powf(1.075f, (float)i), t = r.r(-1.15f, 1.15f);
      Wv q{(int)lrintf(k * cosf(t)), (int)lrintf(k * sinf(t)), r.r(0, TAU), 0};
      float kk = sqrtf((float)(q.a * q.a + q.b * q.b));
      if (kk < 1) continue;
      q.amp = .085f / (kk * powf(kk, .12f));
      w.push_back(q);
    }
    std::vector<float> sn(N), cs(N);
    for (int i = 0; i < N; i++) {
      sn[i] = sinf(TAU * i / N);
      cs[i] = cosf(TAU * i / N);
    }
    for (auto &q : w) {
      float sp = sinf(q.ph), cp = cosf(q.ph);
      for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
          int k = ((q.a * x + q.b * y) % N + N) % N;
          float s = sn[k] * cp + cs[k] * sp, c = cs[k] * cp - sn[k] * sp;
          float *o = &g[((size_t)y * N + x) * 4];
          o[0] += q.amp * q.a * c;
          o[1] += q.amp * q.b * c;
          o[3] += q.amp * s;
        }
    }
    for (size_t i = 0; i < g.size(); i += 4) {
      g[i + 2] = g[i] * g[i] + g[i + 1] * g[i + 1];
      g[i + 3] = sat(g[i + 3] * 1.4f + .5f);
    }
    wave = makeTex(N, N, GL_RGBA16F, GL_RGBA, GL_FLOAT, g.data(), true, GL_REPEAT);
    mips();
  }
  GLuint faceT = 0, bodyT = 0, castT = 0;
  // The maps of people, see bodies.h: big ones for the face, the others one layer each. metre: how much cloth a layer covers
  void people(const std::vector<std::pair<int, const uint8_t *>> &map, const std::vector<float> &metre, int lash) {
    for (int big = 0; big < 2; big++) {
      const int N = big ? 1024 : 512;
      std::vector<const uint8_t *> l;
      for (auto &q : map)
        if (q.first == N) l.push_back(q.second);
      GLuint &t = big ? faceT : bodyT;
      glGenTextures(1, &t);
      glActiveTexture(GL_TEXTURE0 + (big ? TU_FACE : TU_BODY));
      glBindTexture(GL_TEXTURE_2D_ARRAY, t);
      glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
      glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, N, N, (int)l.size(), 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
      for (size_t i = 0; i < l.size(); i++) glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, (int)i, N, N, 1, GL_RGBA, GL_UNSIGNED_BYTE, l[i]);
      glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, 8);
    }
    for (Prog *p : {&scene[FM_BODY], &low[FM_BODY], &bodyCover, &bodySeen})
      if (p->id) {
        p->use();
        if (p != &bodyCover) glUniform1fv(p->u("uMetre"), (int)metre.size(), metre.data());
        p->i("uLash", lash);
      }
  }
  void makeLeaves() {  // R: light and shade on each leaf  G: its hue  B: how near the front it lies  A: cover. See LEAF_GLSL for the layers
    const int N = 512, K = 12;
    std::vector<vec4> px((size_t)N * N);
    std::vector<uint8_t> out;
    glGenTextures(1, &leaf);
    glBindTexture(GL_TEXTURE_2D_ARRAY, leaf);
    for (int l = 0, n = N; n; l++, n /= 2) glTexImage3D(GL_TEXTURE_2D_ARRAY, l, GL_RGBA8, n, n, K, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, 4);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (int k = 0; k < K; k++) {
      Rng r(77 + k);
      std::fill(px.begin(), px.end(), vec4{0, 0, 0, 0});
      auto one = [&](float cx, float cy, float a, float L, float w, float tone, float hue,
                     float front) {  // a pointed oval from its stalk at (cx, cy), one half in shade, with a pale midrib
        cx *= N;
        cy *= N;
        L *= N;
        w *= N;
        float c = cosf(a), s = sinf(a);
        int x0 = (int)floorf(cx + std::min(0.f, c * L) - w), x1 = (int)ceilf(cx + std::max(0.f, c * L) + w), y0 = (int)floorf(cy + std::min(0.f, s * L) - w),
            y1 = (int)ceilf(cy + std::max(0.f, s * L) + w);
        for (int y = y0; y <= y1; y++)
          for (int x = x0; x <= x1; x++) {
            float dx = x + .5f - cx, dy = y + .5f - cy, u = (dx * c + dy * s) / L, v = dy * c - dx * s;
            if (u <= 0 || u >= 1) continue;
            float cov = sat(w * powf(sinf(PI * powf(u, .72f)), .85f) - fabsf(v) + .5f);
            if (cov <= 0) continue;
            vec4 &o = px[(size_t)(y & (N - 1)) * N + (x & (N - 1))];
            float t = tone * (v > 0 ? 1.f : .74f) * (1 + .22f * sat(1 - fabsf(v) / (w * .16f + .4f)) - .12f * u);
            o = {lerp(o.x, t, cov), lerp(o.y, hue, cov), lerp(o.z, front, cov), std::max(o.w, cov)};
          }
      };
      const auto stick = [&](float x0, float y0, float x1, float y1, float w0, float w1, float tone, float hue, float front) {  // as wide at one end as the next begins, and never too thin for the cut-out: seen from below at arm's length a bough hangs together
        x0 *= N, y0 *= N, x1 *= N, y1 *= N, w0 = std::max(w0 * N, .85f), w1 = std::max(w1 * N, .85f);
        const float dx = x1 - x0, dy = y1 - y0, L2 = std::max(dx * dx + dy * dy, 1e-4f);
        for (int y = (int)floorf(std::min(y0, y1) - w0 - 1); y <= (int)ceilf(std::max(y0, y1) + w0 + 1); y++)
          for (int x = (int)floorf(std::min(x0, x1) - w0 - 1); x <= (int)ceilf(std::max(x0, x1) + w0 + 1); x++) {
            const float ex = x + .5f - x0, ey = y + .5f - y0, u = clampf((ex * dx + ey * dy) / L2, 0, 1), px_ = ex - dx * u, py_ = ey - dy * u, cov = sat(lerp(w0, w1, u) - sqrtf(px_ * px_ + py_ * py_) + .5f);
            if (cov <= 0) continue;
            vec4 &o = px[(size_t)(y & (N - 1)) * N + (x & (N - 1))];
            const float t = tone * (px_ * dy - py_ * dx > 0 ? 1.f : .8f);
            o = {lerp(o.x, t, cov), lerp(o.y, hue, cov), lerp(o.z, front, cov), std::max(o.w, cov)};
          }
      };
      auto twig = [&](int n, float size, float R0) {
        float ph = r.r(0, 9);
        for (int i = 0; i < n; i++) {
          float t = r.r(0, TAU), q = R0 * powf(r.f(), .56f) * (.74f + .20f * sinf(t * 3 + ph) + .20f * sinf(t * 7 + ph * 2)), k_ = size * r.r(.8f, 1.2f);
          one(.5f + cosf(t) * q, .5f + sinf(t) * q, t + r.r(-1.1f, 1.1f), k_, k_ * r.r(.25f, .33f), r.r(.42f, .92f), r.f(), (float)i / n);
        }
      };
      if (k == 0)
        twig(300, .078f, .43f);
      else if (k == 1)
        twig(84, .150f, .35f);
      else if (k == 2)
        for (int i = 0; i < 760; i++) {
          float q = .115f * r.r(.8f, 1.2f);
          one(r.f(), r.f(), r.r(0, TAU), q, q * r.r(.25f, .33f), r.r(.40f, .92f), r.f(), i / 760.f);
        }
      else if (k == 3)
        for (int c = 0; c < 46; c++) {
          float t = r.r(0, TAU), q = .37f * powf(r.f(), .55f), x = .5f + cosf(t) * q, y = .5f + sinf(t) * q, R0 = r.r(.055f, .095f),
                up = .62f + .30f * (y - .3f), h = r.f();
          for (int i = 0; i < 70; i++) {
            float a = r.r(0, TAU), d = R0 * sqrtf(r.f()), k_ = r.r(.026f, .038f);
            one(x + cosf(a) * d, y + sinf(a) * d, r.r(0, TAU), k_, k_ * .36f, sat(up + .34f * sinf(a) * d / R0 + r.r(-.12f, .12f)), lerp(h, r.f(), .4f),
                c / 46.f);
          }
        }  // y runs up a crown, so its top is lit and its underside dark
      else if (k == 7) {  // clumps of maple leaves, spread like a fan
        for (int c = 0; c < 26; c++) {  // the bough is 3 m, a leaf of maple 10 to 13 cm
          const float a = PI / 2 + (c * .618f - floorf(c * .618f) - .5f) * 2.3f, L = .12f + .72f * sqrtf((c + .5f) / 26), R0 = r.r(.070f, .125f), h = r.f(), own = r.r(-.13f, .13f);
          const float x = clampf(.5f + cosf(a) * L, .15f, .85f), y = clampf(.05f + sinf(a) * L, .14f, .85f);
          for (int i = 0; i < 92; i++) {
            const float b = r.r(0, TAU), d = R0 * sqrtf(r.f()) * (.8f + .2f * sinf(b * 3 + h * 9)) * (i % 4 ? 1 : 1.55f), q = r.r(.0155f, .0225f), to = r.r(0, TAU), tone = sat(.62f + own + .28f * sinf(b) * d / R0 + r.r(-.26f, .26f)),
                        hue = lerp(h, r.f(), .4f);
            for (int j : {-2, 2, -1, 1, 0}) one(x + cosf(b) * d, y + sinf(b) * d, to + j * .62f, q * (1 - .17f * abs(j)), q * .25f, tone, hue, (c + i / 92.f) / 26);
          }
        }
      } else if (k == 9) {  // a bough of spruce: twigs to either side of a stem, needles on both
        for (int i = 0; i < 34; i++)
          for (float s : {-1.f, 1.f}) {
            const float y = .04f + .86f * i / 34, L = (.44f * powf(1 - y, .75f) + .05f) * r.r(.62f, 1.08f), a = PI / 2 - s * r.r(.85f, 1.15f), t0 = r.r(.45f, .75f), h = r.f();
            one(.5f, y, a, L, .0035f, .35f, h, .2f);
            for (float d = 0; d < L; d += .0085f)
              for (float e : {-1.f, 1.f}) one(.5f + cosf(a) * d, y + sinf(a) * d, a + e * r.r(.35f, .95f), r.r(.026f, .038f), .0036f, sat(t0 + .25f * d / L + r.r(-.1f, .1f)), lerp(h, r.f(), .3f), .35f + .6f * d / L);
          }
        for (float y = .03f; y < .93f; y += .008f)
          for (float e : {-1.f, 1.f}) one(.5f, y, PI / 2 + e * r.r(.3f, .8f), .036f, .0036f, r.r(.5f, .8f), r.f(), .8f);
      } else if (k == 11)  // reeds: stalks with long leaves that hang over, and a plume on every other one. Goes on to both sides
        for (int i = 0; i < 74; i++) {
          const float x = r.f(), h = r.r(.52f, .80f), a = PI / 2 + r.r(-.07f, .07f), hue = r.f(), f = i / 74.f, X = x + cosf(a) * h;
          one(x, .004f, a, h, .0036f, r.r(.45f, .7f), hue, f);
          for (int j = 0; j < 5; j++) {
            const float t = r.r(.10f, .92f), b = a + (r.chance(.5f) ? 1.f : -1.f) * r.r(.25f, .75f), L = r.r(.14f, .26f);
            one(x + cosf(a) * h * t, .004f + h * t, b, std::min(L, (.97f - h * t) / std::max(.2f, sinf(b))), .0062f, sat(.35f + .5f * t + r.r(-.1f, .1f)), hue, f);
          }
          if (i % 5 < 3)
            for (int j = 0; j < 16; j++) one(X + r.r(-.004f, .004f), h - .03f + j * .0072f, a + r.r(-.5f, .5f), r.r(.03f, .055f), .0042f, r.r(.5f, .9f), 1, 1);
        }
      else if (k == 10)  // a whole spruce: ragged tiers that hang
        for (int i = 0; i < 17; i++) {
          const float f = i / 17.f, R = .44f * powf(1 - f, .85f) + .02f;
          for (float s : {-1.f, 1.f})
            for (int b = 0; b < 3; b++) {
              const float L = R * r.r(.45f, 1.08f), y = .05f + .87f * f + r.r(-.02f, .02f), h = r.f();
              for (float d = 0; d < L; d += .009f)
                for (int e = 0; e < 2; e++) one(.5f + s * d, y - d * .22f + .05f * d / L, -PI / 2 + s * r.r(-.2f, .9f), r.r(.03f, .055f), .0055f, sat(.80f - .3f * e + r.r(-.15f, .15f)), h, sat(.3f + .6f * d / R));
            }
        }
      else if (k > 4) {  // bare twigs: 5 from the middle outwards, 6 up from the foot of a crown, 8 up from the foot of a bough
        std::function<void(float, float, float, float, float, int)> grow = [&](float x, float y, float a, float L, float w, int deep) {
          for (int i = 0; i < 4; i++) {
            stick(x, y, x + cosf(a) * L * .25f, y + sinf(a) * L * .25f, w, w * .86f, .55f + .4f * sat(sinf(a)), r.f(), deep / 5.f);
            x += cosf(a) * L * .25f, y += sinf(a) * L * .25f;
            a += r.r(-.22f, .22f);
            w *= .86f;
            if (deep && x > .03f && x < .97f && y > .03f && y < .97f)
              for (float s : {-1.f, 1.f})
                if (r.chance(k == 8 ? .42f : .72f)) grow(x, y, a + s * r.r(.35f, .85f), L * r.r(.42f, .66f), w * .72f, deep - 1);
          }
        };
        if (k == 5)
          for (int i = 0; i < 6; i++) grow(.5f, .5f, i * TAU / 6 + r.r(-.3f, .3f), .40f, .0046f, 2);
        else if (k == 8)
          for (int i = 0; i < 3; i++) grow(.5f, .03f, PI / 2 + (i - 1) * .40f + r.r(-.08f, .08f), .74f, .0052f, 3);
        else
          for (int i = 0; i < 5; i++) grow(.5f + (i - 2) * .02f, .06f, PI / 2 + (i - 2) * .42f + r.r(-.1f, .1f), .66f, .0062f, 3);
      } else
        for (int i = 0; i < 17; i++) {
          float q = r.r(.13f, .20f);
          one(r.r(.14f, .86f), r.r(.14f, .86f), r.r(0, TAU), q, q * r.r(.27f, .36f), r.r(.45f, .92f), r.f(), 1);
        }
      vec4 mean{0, 0, 0, 0};
      float cov = 0;
      for (vec4 &q : px) {
        mean.x += q.x * q.w;
        mean.y += q.y * q.w;
        mean.z += q.z * q.w;
        mean.w += q.w;
        cov += q.w > .5f;
      }
      mean = {mean.x / mean.w, mean.y / mean.w, mean.z / mean.w, 0};
      cov /= N * N;
      std::vector<vec4> a = px, b;
      for (vec4 &q : a) q = {q.x * q.w, q.y * q.w, q.z * q.w, q.w};
      for (int l = 0, n = N; n; l++, n /= 2) {  // smaller copies keep the same share of cover, so that trees do not thin out with distance
        if (l) {
          b.assign((size_t)n * n, vec4{0, 0, 0, 0});
          for (int y = 0; y < n; y++)
            for (int x = 0; x < n; x++)
              for (int e = 0; e < 4; e++) {
                const vec4 &q = a[(size_t)(y * 2 + (e >> 1)) * n * 2 + x * 2 + (e & 1)];
                vec4 &o = b[(size_t)y * n + x];
                o = {o.x + q.x * .25f, o.y + q.y * .25f, o.z + q.z * .25f, o.w + q.w * .25f};
              }
          a.swap(b);
        }
        float lo = .5f, hi = 6;
        for (int i = 0; i < 12 && l; i++) {
          float m = (lo + hi) * .5f, c = 0;
          for (auto &q : a) c += q.w * m > .5f;
          (c / (n * n) < cov ? lo : hi) = m;
        }
        float sc = l && k != 8 ? lo : 1;  // bare twigs thin out into a haze instead of growing into blots
        out.resize((size_t)n * n * 4);
        for (int i = 0; i < n * n; i++) {
          const vec4 &q = a[i];
          float w = q.w > 1e-3f ? 1 / q.w : 0;
          vec4 o = w > 0 ? vec4{q.x * w, q.y * w, q.z * w, q.w * sc} : mean;
          out[i * 4] = MB::b8(o.x);
          out[i * 4 + 1] = MB::b8(o.y);
          out[i * 4 + 2] = MB::b8(o.z);
          out[i * 4 + 3] = MB::b8(o.w);
        }
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY, l, 0, 0, k, n, n, 1, GL_RGBA, GL_UNSIGNED_BYTE, out.data());
      }
    }
  }
  // Height of the mirror plane: the street, the raised park or the fountain pool, whichever water is closest in view.
  float mirrorPlane(vec3 eye, vec3 fwd) const {
    float best = 1e9f, y = 0;
    for (auto &q : pud) {
      bool pool = q.r < .1f;
      float r = pool ? 3.2f : q.r, dx = std::max(0.f, fabsf(q.x - eye.x) - r), dz = std::max(0.f, fabsf(q.z - eye.z) - r * q.sq), d = dx * dx + dz * dz;
      if ((q.x - eye.x) * fwd.x + (q.z - eye.z) * fwd.z < -r) d += 900;
      if (d < best) {
        best = d;
        y = pool ? .42f : fabsf(q.z) < 6 ? 0.f : .14f;
      }
    }
    return y;
  }
  // Screen rectangle, in mirror-texture pixels, that covers the skate block's visible puddles. Returns false when there are none within sight.
  bool mirrorRect(const mat4 &VP, vec3 eye, int *rc) const {
    float x0 = 1, y0 = 1, x1 = -1, y1 = -1;
    Cull cu(VP, true);
    for (auto &q : pud) {
      bool pool = q.r < .1f;
      float r = pool ? 3.4f : q.r * 1.1f, y = pool ? .42f : fabsf(q.z) < 6 ? 0.f : .14f, hz = pool ? r : r * q.sq;
      if (fabsf(q.x - eye.x) + fabsf(q.z - eye.z) > 95 || eye.y > 30 || cu.out({q.x, y, q.z}, {r, .05f, hz})) continue;
      for (int i = 0; i < 4; i++) {
        vec3 p{q.x + (i & 1 ? r : -r), y, q.z + (i & 2 ? hz : -hz)};
        float w = VP.m[3] * p.x + VP.m[7] * p.y + VP.m[11] * p.z + VP.m[15];
        if (w < .2f) {
          x0 = y0 = -1;
          x1 = y1 = 1;
          break;
        }
        vec3 c = xform(VP, p) / w;
        x0 = std::min(x0, c.x);
        x1 = std::max(x1, c.x);
        y0 = std::min(y0, c.y);
        y1 = std::max(y1, c.y);
      }
    }
    x0 = clampf(x0 - .06f, -1, 1);
    y0 = clampf(y0 - .10f, -1, 1);
    x1 = clampf(x1 + .06f, -1, 1);
    y1 = clampf(y1 + .10f, -1, 1);
    if (x1 <= x0 || y1 <= y0) return false;
    rc[0] = (int)((x0 * .5f + .5f) * refl.w);
    rc[1] = (int)((y0 * .5f + .5f) * refl.h);
    rc[2] = (int)((x1 - x0) * .5f * refl.w) + 1;
    rc[3] = (int)((y1 - y0) * .5f * refl.h) + 1;
    return true;
  }
  static Target makeTarget(int w, int h, GLenum fmt, bool dep) {
    Target t;
    t.w = w;
    t.h = h;
    glGenFramebuffers(1, &t.fb);
    glBindFramebuffer(GL_FRAMEBUFFER, t.fb);
    t.tex = makeTex(w, h, fmt, GL_RGBA, GL_FLOAT, nullptr);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.tex, 0);
    if (dep) {
      t.depth = makeTex(w, h, GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, false);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, t.depth, 0);
    }
    return t;
  }
  static void freeTarget(Target &t) {
    if (t.fb) {
      glDeleteFramebuffers(1, &t.fb);
      glDeleteTextures(1, &t.tex);
      if (t.depth) glDeleteTextures(1, &t.depth);
    }
    t = Target();
  }
  // Four samples a point, 200 MB on a wide screen: made once, large enough for full sharpness, and only a corner of them is used when the picture is softer. Passes
  // that read them go by the pixel and never ask how large they are.
  GLuint msFb = 0, msCol = 0, msDep = 0;
  int msW = 0, msH = 0;
  void samples(int w, int h) {
    if (msFb && msW >= w && msH >= h && (roam || (float)msW * msH < 1.3f * w * h)) return;
    LAP("Renderer::samples");
    if (msFb) glDeleteFramebuffers(1, &msFb), glDeleteTextures(1, &msCol), glDeleteTextures(1, &msDep);
    w += 8, h += 8;  // each step of the sharpness rounds a little differently
    msW = w, msH = h;
    glGenFramebuffers(1, &msFb);
    glBindFramebuffer(GL_FRAMEBUFFER, msFb);
    glGenTextures(1, &msCol);
    glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, msCol);
    glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, 4, GL_RGBA16F, w, h, GL_TRUE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D_MULTISAMPLE, msCol, 0);
    glGenTextures(1, &msDep);
    glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, msDep);
    glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, 4, GL_DEPTH_COMPONENT32F, w, h, GL_TRUE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D_MULTISAMPLE, msDep, 0);  // a texture, so the post passes can read depth without a resolve
  }
  static constexpr int PIECES = 7;
  std::vector<Facet> lenses;  // none: one picture through the camera of View. The first is the one that counts for light and exposure
  bool more = false;         // another lens comes after this one
  bool head = false;         // the lenses are his own eyes: shoulders and walls come nearer to them than to any camera
  float narrow = 0;          // how much less he sees at the rim, against the sickness of a headset
  int most = 1;              // lenses there may be from now on
  bool roam = false;         // a headset goes to and fro between two sizes: what has been made is kept
  int pieces() const { return PIECES + most - 1; }
  // Makes piece t.made. Each is cleared at once: the driver finds the memory only when something is drawn into it.
  static void piece(Targets &t) {
    const int w = t.W, h = t.H, hw = std::max(1, w / 2), hh = std::max(1, h / 2);
    glColorMask(1, 1, 1, 1), glDepthMask(GL_TRUE), glDisable(GL_SCISSOR_TEST);
    switch (t.made++) {
      case 0:
      case 7:
      case 8: {
        Target &q = t.made == 1 ? t.hdr : t.also[t.made - 8];
        q = makeTarget(w, h, GL_RGBA16F, false);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 5);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D);
        break;
      }
      case 1: t.airT = makeTarget(hw, hh, GL_R11F_G11F_B10F, false); break;
      case 2: t.refl = makeTarget(hw, hh, GL_RGBA16F, true); break;
      case 3:
        t.zT = makeTarget(hw, hh, GL_R32F, false);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        break;
      case 4: t.ssrT = makeTarget(hw, hh, GL_RGBA16F, false); break;
      case 5:
        t.aoT = makeTarget(hw, hh, GL_RG16F, false);
        t.aoB = makeTarget(hw, hh, GL_RG8, false);
        break;
      case 6: {
        int bw = w / 2, bh = h / 2;
        for (auto &b : t.bloom) {
          bw = std::max(1, bw / 2);
          bh = std::max(1, bh / 2);
          b = makeTarget(bw, bh, GL_R11F_G11F_B10F, false);
        }
      }
    }
    glClearColor(0, 0, 0, 0), glClear(GL_COLOR_BUFFER_BIT);
  }
  static void wipe(Targets &t) {
    for (Target *q : {&t.hdr, &t.refl, &t.zT, &t.ssrT, &t.aoT, &t.aoB, &t.airT, &t.also[0], &t.also[1]}) freeTarget(*q);
    for (auto &b : t.bloom) freeTarget(b);
    t = Targets();
  }
  float aim = 1;  // the sharpness that is being made ready
  void sharpness(float s) { scale = aim = s; }
  static constexpr float STEP[] = {1, .93f, .87f, .81f, .76f, .72f, .66f, .60f, .55f};
  static float under(float s) {
    for (float q : STEP)
      if (q <= s + .001f) return q;
    return STEP[8];
  }
  static bool near_(const Targets &t, int w, int h) { return abs(t.W - w) < 4 && abs(t.H - h) < 4; }
  Targets *setOf(int w, int h) {
    for (auto &t : kept)
      if (near_(t, w, h)) return &t;
    return nullptr;
  }
  // The driver takes up to 9 ms to find room for one of the large ones, so a step that was never used before gets one a picture while the old set is still
  // in use. True once all are there.
  bool make(int w, int h) {
    Targets *t = setOf(w, h);
    if (!t && !plenty && kept.size() > 1) wipe(kept.front()), kept.erase(kept.begin());
    if (!t) kept.emplace_back(), t = &kept.back(), t->W = w, t->H = h;
    if (t->made < pieces()) piece(*t);
    return t->made >= pieces();
  }
  // Asked for before every picture.
  void prepare(int w, int h) {
    if (aim == scale) return;
    LAP("Renderer::prepare (targets for another sharpness)");
    if (!make(std::max(64, (int)(w / scale * aim)), std::max(64, (int)(h / scale * aim)))) return;
    gpuMs *= (.2f + .8f * aim * aim) / (.2f + .8f * scale * scale);
    scale = aim;
    calm = 0, stale = 4;
  }
  void resize(int w, int h) {
    if (!eyeT.fb) eyeT = makeTarget(1, 1, GL_RGBA16F, false), lastHour = -9;
    if (made < pieces() || !near_(*this, w, h)) {
      LAP("Renderer::resize");
      Targets &now = *this, *t = setOf(w, h);
      if (t && t->made >= pieces() && made >= pieces()) {
        std::swap(now, *t);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, t->hdr.fb), glBindFramebuffer(GL_DRAW_FRAMEBUFFER, hdr.fb);
        glBlitFramebuffer(0, 0, t->W, t->H, 0, 0, W, H, GL_COLOR_BUFFER_BIT, GL_LINEAR);  // drops on glass look into the picture before
        glBindTexture(GL_TEXTURE_2D, hdr.tex), glGenerateMipmap(GL_TEXTURE_2D);
      } else if (roam && kept.size() < 12) {
        if (W && !near_(now, w, h)) kept.push_back(now), now = Targets(), t = setOf(w, h);
        if (t) std::swap(now, *t), kept.erase(kept.begin() + (t - kept.data()));
        W = w, H = h;
        while (made < pieces()) piece(now);
      } else {  // another window
        for (auto &q : kept) wipe(q);
        kept.clear();
        wipe(now);
        W = w, H = h;
        while (made < pieces()) piece(now);
      }
    }
    samples((int)ceilf(w / scale) + 2, (int)ceilf(h / scale) + 2);
    prepare(w, h);
  }
  // While the loading picture stands: the sets for every step a fast screen may ask for, 300 MB on a wide one, where the card says that it has plenty.
  void stock() {
    GLint left = 0;
    glGetIntegerv(0x9049, &left);  // KB, GL_NVX_gpu_memory_info
    while (glGetError()) left = 0;
    plenty = left >= 3 << 20;
    if (!plenty) return;
    const int w = W, h = H;
    for (float q : STEP)
      if (q < 1 && q >= .66f)
        while (!make(std::max(64, (int)(w * q)), std::max(64, (int)(h * q)))) {}
  }
  static void tex(int u, GLenum t, GLuint id) {
    glActiveTexture(GL_TEXTURE0 + u);
    glBindTexture(t, id);
  }
  static void common(Prog &p, vec3 cam, float w, float h) {
    p.use();
    p.v3("uCam", cam);
    p.v2("uRes", w, h);
  }
  void full(Target &t) {
    glBindFramebuffer(GL_FRAMEBUFFER, t.fb);
    glViewport(0, 0, t.w, t.h);
    glBindVertexArray(emptyVao);
  }

  // ---- light and weather of this moment -----------------------------------
  static float byHour(const float (*k)[2], int n, float h) {
    for (int i = 1; i < n; i++)
      if (h < k[i][0]) return lerp(k[i - 1][1], k[i][1], (h - k[i - 1][0]) / (k[i][0] - k[i - 1][0]));
    return k[n - 1][1];
  }
  void environment() {
    const float hr = fmodf(gEnv.hour + 48, 24.f), rain = sat(gEnv.rain), fog = sat(gEnv.fog), nt = gEnv.night(), grey = std::max(sat(rain * 1.4f), .85f * smooth(.45f, 1, gEnv.cloud));
    vec3 s = gEnv.sunAt(gEnv.day, gEnv.hour), c[PA_N];
    const Heaven::Now &o = heavens();
    const vec3 mo = o.body[Heaven::MOON].d;
    float e = asinf(s.y) * 180 / PI, ex;
    const int NK = (int)(sizeof SKY / sizeof *SKY);
    int k = 1;
    while (k + 1 < NK && SKY[k].e < e) k++;
    float t = sat((e - SKY[k - 1].e) / (SKY[k].e - SKY[k - 1].e));
    for (int i = 0; i < PA_N; i++) c[i] = lerp(SKY[k - 1].c[i], SKY[k].c[i], t);
    ex = lerp(SKY[k - 1].exp, SKY[k].exp, t);
    if (gLawn) {  // a clear day over Ontario: deep blue overhead, less of a white veil towards the sun. Dawn and dusk stay as they are
      const float day = smooth(5, 22, e);
      for (int i : {PA_HOR, PA_MID}) c[i] = lerp(c[i], c[i + 1], .55f * day);
      for (int i : {PA_MID, PA_MID2}) c[i] = lerp(c[i], c[i] * vec3{.24f, .47f, .80f}, day);
      c[PA_ZEN] = lerp(c[PA_ZEN], c[PA_ZEN] * vec3{.45f, .66f, .86f}, day);
      c[PA_GLOW] *= 1 - .5f * day;
      // Sunlight is orange only as long as he stands low: at thirty degrees it is nearly white, and so is what it throws back.
      const auto pale = [&](int i, vec3 to, float k) { c[i] = lerp(c[i], to * ((c[i].x * .25f + c[i].y * .66f + c[i].z * .09f) / (to.x * .25f + to.y * .66f + to.z * .09f)), k); };
      pale(PA_SUN, lerp(vec3{1, .80f, .56f}, vec3{1, .93f, .82f}, smooth(13, 45, e)), smooth(3, 14, e));
      for (int i : {PA_DOWN, PA_SIDE, PA_BACK}) pale(i, vec3{1, .95f, .87f}, .7f * smooth(3, 14, e));
      for (int i : {PA_HOR, PA_MID, PA_GLOW, PA_HAZE, PA_RIM}) pale(i, vec3{1, .97f, .90f}, .85f * smooth(3, 14, e));  // or the blue behind it turns pink
      // Low down the sky here is a pale blue, never cream or violet: away from the sun at any hour, on his side while he stands high.
      const float set = smooth(-14, -5, e);
      for (int i : {PA_HOR2, PA_MID2, PA_HAZE2}) c[i] = lerp(c[i], lerp(vec3{.84f, 1.02f, 1.34f}, vec3{.66f, 1.03f, 1.30f}, day) * (c[i].x * .25f + c[i].y * .66f + c[i].z * .09f), .9f * set);
      for (int i : {PA_HOR, PA_HAZE}) c[i] = lerp(c[i], c[i + 1], .75f * day);
      const float deep = .75f * smooth(-8, -15, e);  // a small city's glow is grey, not brown
      for (int i : {PA_HOR, PA_HOR2, PA_MID, PA_MID2, PA_HAZE, PA_HAZE2, PA_DOWN}) c[i] = lerp(c[i], vec3{.96f, 1, 1.12f} * (c[i].x * .25f + c[i].y * .66f + c[i].z * .09f), deep);
      c[PA_MID] = lerp(c[PA_MID], vec3{1.05f, 1.02f, .94f} * (c[PA_MID].x * .25f + c[PA_MID].y * .66f + c[PA_MID].z * .09f), .7f * set * (1 - day));
      c[PA_GLOW] = lerp(c[PA_GLOW], vec3{1.30f, 1.03f, .40f} * (c[PA_GLOW].x * .25f + c[PA_GLOW].y * .66f + c[PA_GLOW].z * .09f), .8f * set * (1 - day));  // dusk: gold into grey blue, with no purple between
      c[PA_UP] = lerp(c[PA_UP], vec3{.86f, 1.01f, 1.24f} * (c[PA_UP].x * .25f + c[PA_UP].y * .66f + c[PA_UP].z * .09f), .85f * set);
      const auto tint = [&](int i, vec3 to, float k) { c[i] = lerp(c[i], to * (c[i].x * .25f + c[i].y * .66f + c[i].z * .09f), k); };
      tint(PA_ZEN, {.42f, 1.10f, 1.75f}, .85f * set * (1 - day));  // red light from the west and a violet top would meet in pink
      c[PA_GLOW] *= 1 - .45f * set * (1 - day);
      tint(PA_HOR, {1.65f, .86f, .30f}, .7f * set * (1 - day));
      for (int i : {PA_CLOUD, PA_CLOUD2, PA_RIM}) tint(i, {1.16f, .98f, .74f}, .7f * set * (1 - day));
      for (int i : {PA_HOR, PA_HOR2, PA_MID, PA_MID2, PA_ZEN, PA_HAZE, PA_HAZE2, PA_UP, PA_DOWN}) c[i] *= 1 - .42f * smooth(-6, -13, e);  // away from the lamps it is dark
      c[PA_CLOUD] = lerp(c[PA_CLOUD], vec3{1.35f, 1.34f, 1.33f}, day);
      c[PA_CLOUD2] = lerp(c[PA_CLOUD2], vec3{.47f, .53f, .62f}, day);
    }
    auto lum = [](vec3 v) { return v.x * .25f + v.y * .66f + v.z * .09f; };
    float L = lum(c[PA_HOR2]) * .8f + lum(c[PA_ZEN]) * .3f;
    vec3 g = lerp(vec3{.93f, 1, 1.09f} * L, (gLawn ? vec3{.071f, .069f, .069f} : vec3{.082f, .067f, .060f}), nt);
    for (int i : {PA_HOR, PA_HOR2}) c[i] = lerp(c[i], g, grey * .92f);
    for (int i : {PA_MID, PA_MID2}) c[i] = lerp(c[i], g * .82f, grey * .92f);
    c[PA_ZEN] = lerp(c[PA_ZEN], g * .62f, grey * .92f);
    for (int i : {PA_HAZE, PA_HAZE2}) c[i] = lerp(c[i], g * .86f, std::max(grey * .92f, fog));
    for (int i : {PA_GLOW, PA_SIDE, PA_BACK, PA_RIM})
      c[i] *= 1 - .93f * grey;  // an overcast flattens everything towards grey; at night it throws the light of the city back
    c[PA_CLOUD] = lerp(c[PA_CLOUD], g * .86f, grey);
    c[PA_CLOUD2] = lerp(c[PA_CLOUD2], g * .50f, grey);
    c[PA_UP] = lerp(c[PA_UP], lerp(vec3{.95f, 1, 1.05f} * (lum(c[PA_UP]) * .80f), (gLawn ? vec3{.101f, .100f, .102f} : vec3{.112f, .098f, .094f}), nt), grey);
    c[PA_DOWN] = lerp(c[PA_DOWN], vec3{1, 1, 1} * (lum(c[PA_DOWN]) * lerp(.75f, 1.2f, nt)), grey);
    ex *= 1 + .20f * grey;
    bool moon = e < -2.5f;
    const float full = powf(night.moonlight, .7f);  // the eye makes up for some of what half a moon lacks
    float mi = 1.3f * smooth(-3, -10, e) * full * (1 - .9f * grey);
    sun = moon ? mo : s;
    sunCol = moon ? vec3{.122f, .146f, .200f} * mi : c[PA_SUN] * (smooth(-1.5f, 2.f, e) * (1 - .97f * grey) * (1 - .7f * fog));
    exposure = ex;
    const float deep = smooth(-7, -15, e), town = gLawn ? lerp(.40f, 1.15f, sqrtf(sat(night.glow))) : 1;  // over dark land the night is darker than over the lamps of the city
    for (int i : {PA_HOR, PA_HOR2, PA_MID, PA_MID2, PA_ZEN, PA_HAZE, PA_HAZE2, PA_CLOUD, PA_CLOUD2}) c[i] = c[i] * lerp(1, town, deep) + vec3{.0030f, .0048f, .0080f} * (deep * full * (1 - grey));
    c[PA_UP] *= lerp(1, sqrtf(town), deep);
    if (gLawn) for (int i : {PA_CLOUD, PA_CLOUD2}) c[i] = lerp(c[i], vec3{1.03f, 1, .97f} * (lum(c[i]) * lerp(.28f, 1.f, sqrtf(sat(night.glow)))) + vec3{.010f, .013f, .018f} * (full * (i == PA_CLOUD ? 1.f : .4f) * (1 - grey)), deep);  // lit from below, by the city; away from it they are black holes among the stars
    fr.dome = {};
    if (const float l = len(night.dome); gLawn && l > 1e-3f) fr.dome = {night.dome.x / l, .15f * deep * sat(night.glow), night.dome.z / l, deep * 1.3f * sat(l * 1.6f)};
    if (o.covered > 0) {  // the eye does not notice half a sun missing, only the last tenth
      const float k = powf(1 - o.covered + .0004f, .4f);
      sunCol *= moon ? 1 : k;
      for (int i = 0; i < PA_N; i++) c[i] *= k;
    }
    static const float HM[][2] = {{0, .30f},  {2, .13f},     {4.5f, .06f},  {6.5f, .30f},  {8, .28f}, {10, .16f},
                                  {15, .18f}, {17.1f, .34f}, {19.5f, .60f}, {21.5f, .62f}, {24, .30f}},
                       OF[][2] = {{0, .17f},  {3, .10f},  {5.5f, .12f}, {8, .55f}, {16, .55f},
                                  {18, .72f}, {20, .52f}, {22, .30f},   {24, .17f}};  // share of windows lit through the day: homes, offices
    const float left = 1 - edge.dark;
    sunCol *= left * left;
    if (gLawn) c[PA_DOWN] += (c[PA_UP] * .34f + sunCol * (.13f * std::max(sun.y, 0.f))) * gEnv.snow;  // snow throws the light back up: no wall in shade is dark above it
    for (int i = 0; i < PA_SUN; i++) c[i] *= std::max(.03f, left * left), fr.pal[i] = {c[i].x, c[i].y, c[i].z, 0};
    vec3 d = c[PA_SUN] * 8.f * left * left * smooth(-3, 0, e) / (o.covered > 0 ? powf(1 - o.covered + .0004f, .4f) : 1);
    fr.pal[15] = {d.x, d.y, d.z, float(Env::weekday(gEnv.day))};
    float day = lum(c[PA_UP]) / .70f, gain = .94f / ex * lerp(1, 1.2f, nt);
    fr.pal[16] = {.16f * day + .012f, .145f * day + .008f, .135f * day + .005f, day};
    fr.pal[17] = gLawn ? vec4{.53f * gain, .41f * gain, .28f * gain, hr} : vec4{.62f * gain, .36f * gain, .155f * gain, hr};
    fr.sunT = {sun.x, sun.y, sun.z, gTime};
    fr.sunC = {sunCol.x, sunCol.y, sunCol.z, ex};
    const vec3 seen = gEnv.real ? o.body[Heaven::SUN].d : s;
    fr.sky = {seen.x, seen.y, seen.z, gEnv.lamps() ? smooth(.22f, .60f, nt) : 0.f};
    fr.moon = {mo.x, mo.y, mo.z, smooth(-1, -9, e) * smooth(-.01f, .06f, mo.y) * full * (1 - .97f * grey)};
    const float air = 1 / (std::max(mo.y, 0.f) + .07f);
    night.moonCol = vec3{expf(-.045f * air), expf(-.085f * air), expf(-.17f * air)} * (.31f * smooth(-.012f, .01f, mo.y) * (1 - grey));
    night.lumK = std::max(.0008f, .30f * lum(lerp(c[PA_ZEN], c[PA_MID], .4f)));
    fr.envA = {nt, sat(gEnv.wet) * (1 - .45f * std::max(gEnv.snow, gEnv.white)), rain, byHour(HM, 11, hr) * (gLawn ? lerp(.45f, 1, nt) : 1)};  // few turn on a light while the sun is up
    fr.seas = {gEnv.snow, gEnv.season == Env::SUMMER ? 1.f : 0, gEnv.season == Env::SPRING ? 1.f : 0, gEnv.season == Env::WINTER ? 1.f : 0};
    fr.ice = ice;
    const float w = gEnv.day * 24.f + gEnv.hour;
    fr.year = {gEnv.leafDay(), (float)((gEnv.day * 7919) % 512) / 512, .022f * sinf(w * .37f) + .018f * sinf(w * .11f + 1) - .014f - .12f * smooth(0, -12, e) * (1 - smooth(.10f, .55f, std::max(gEnv.cloud, rain))), 0};  // the heaps of a fair day sink away after sunset, and a clear night is clear
    fr.edge = edge.box;
    fr.arcade = arcade, fr.courts = courts, fr.concourse = concourse, fr.games = games, fr.cinema = cinema, fr.gate = gate;
    fr.out = outage;
    fr.edgeK = {edge.k.x, edge.k.y, .34f / ex, edge.k.w};
    if (edge.k.x <= 0) fr.edgeK.z = 0;
    fr.envB = {byHour(OF, 9, hr), gain, std::max(grey, .6f * gEnv.cloud), (float)std::min<int>(16, (int)pud.size())};
    const float thin = gLawn ? .32f : 1;  // in clear air towers three kilometres off keep their colours
    fr.fog = {(.00017f + .00005f * smooth(35, 8, fabsf(e))) * thin + .0010f * rain * rain + .009f * fog * fog, 200,
              (.05f + .05f * smooth(45, 10, fabsf(e))) * thin + .15f * rain + .3f * fog, sat(.35f * rain + fog)};
    for (int i = 0; i < 16; i++) fr.pud[i] = i < (int)pud.size() ? vec4{pud[i].x, pud[i].z, pud[i].r, pud[i].sq} : vec4{};
    for (int i = 0; i < 8; i++) fr.rip[i] = rip[i];
  }
  // Lights go into a texture, and each 7 m cell of a grid around the camera lists the ones that reach it.
  void gridLights(vec3 eye) {
    const float R = CELL * GRID * .5f;
    float x0 = floorf(eye.x / CELL) * CELL - R, z0 = floorf(eye.z / CELL) * CELL - R;
    struct Q {
      float k;
      int i;
    };
    static std::vector<Q> ord;
    ord.clear();
    for (int i = 0; i < (int)lights.size(); i++) {
      Light &l = lights[i];
      float d = len(vec3{l.p.x - eye.x, 0, l.p.z - eye.z}), f = 1 - smooth(R * .72f, R * .93f, d);
      if (f <= 0 || l.r <= 0) continue;
      l.c *= f;
      ord.push_back({d / l.r, i});
    }
    if (ord.size() > (size_t)LMAX) {
      std::nth_element(ord.begin(), ord.begin() + LMAX, ord.end(), [](const Q &a, const Q &b) { return a.k < b.k; });
      ord.resize(LMAX);
    }
    fr.grid = {x0, z0, 1 / CELL, (float)ord.size()};
    if (ord.empty()) return;
    static std::vector<vec4> dat;
    dat.assign((size_t)LMAX * 3, vec4{});
    struct Slot {
      float k;
      uint16_t i;
    };
    static std::vector<Slot> cell;
    static std::vector<uint8_t> cnt;
    cell.resize((size_t)GRID * GRID * 16);
    cnt.assign((size_t)GRID * GRID, 0);
    for (int n = 0; n < (int)ord.size(); n++) {
      const Light &l = lights[ord[n].i];
      bool spot = l.cone > 0;
      vec3 dir = spot ? norm(l.d) : vec3{0, -1, 0};
      vec3 c = l.c * fr.envB.y;
      dat[n * 3] = {l.p.x, l.p.y, l.p.z, 1 / (l.r * l.r)};
      dat[n * 3 + 1] = {c.x, c.y, c.z, spot ? l.cone : 0};
      dat[n * 3 + 2] = {dir.x, dir.y, dir.z, spot && fabsf(dir.y) < .3f ? 1.f : 0.f};
      float pw = c.x + c.y + c.z, sn = spot ? sqrtf(std::max(0.f, 1 - l.cone * l.cone)) : 0, fl = sqrtf(dir.x * dir.x + dir.z * dir.z);
      int a0 = std::max(0, (int)((l.p.x - l.r - x0) / CELL)), a1 = std::min(GRID - 1, (int)((l.p.x + l.r - x0) / CELL)),
          b0 = std::max(0, (int)((l.p.z - l.r - z0) / CELL)), b1 = std::min(GRID - 1, (int)((l.p.z + l.r - z0) / CELL));
      for (int b = b0; b <= b1; b++)
        for (int a = a0; a <= a1; a++) {
          float cx = x0 + (a + .5f) * CELL - l.p.x, cz = z0 + (b + .5f) * CELL - l.p.z, d = sqrtf(cx * cx + cz * cz), m = CELL * .71f;
          if (d > l.r + m) continue;
          if (spot && fl > .6f && d > m) {
            float along = (cx * dir.x + cz * dir.z) / fl, off = fabsf(cx * dir.z - cz * dir.x) / fl;
            if (along < -m || (off - m) * l.cone > (along + m) * sn * 1.05f) continue;
          }  // cells beside a headlight's cone
          float q = std::max(0.f, d - m) / l.r, k = pw * (1 - q * q) / (1 + 7 * q * q);
          int ci = b * GRID + a;
          Slot *s = &cell[(size_t)ci * 16];
          int nn = cnt[ci];
          if (nn == 16) {
            if (s[15].k >= k) continue;
            nn = 15;
          }
          int at = nn;
          while (at > 0 && s[at - 1].k < k) {
            s[at] = s[at - 1];
            at--;
          }
          s[at] = {k, (uint16_t)(n + 1)};
          cnt[ci] = (uint8_t)(nn + 1);
        }
    }
    static std::vector<uint16_t> ix;
    ix.assign((size_t)GRID * GRID * 16, 0);
    for (int i = 0; i < GRID * GRID; i++)
      for (int j = 0; j < cnt[i]; j++) ix[(size_t)i * 16 + j] = cell[(size_t)i * 16 + j].i;
    tex(TU_LDAT, GL_TEXTURE_2D, lDat);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 3, (GLsizei)ord.size(), GL_RGBA, GL_FLOAT, dat.data());
    tex(TU_LIDX, GL_TEXTURE_2D, lIdx);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GRID * 4, GRID, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT, ix.data());
  }

  // Picks the fifteen lights that glow most in the air in front of the camera, by what they add to it: signals and lit windows add nothing and must not take a place. The weakest
  // of them fade out, and every light keeps its share from picture to picture and only eases to another, or one more car dims a row of street lamps at once.
  void airLights(vec3 eye, vec3 fwd) {
    struct Q {
      float k, f;
      int i;
    };
    struct Share {
      vec3 p;
      float w;
      bool beam;
    };
    static std::vector<Q> o;
    static std::vector<Share> had, has;
    o.clear(), has.clear();
    air_.clear();
    const bool cut = len(eye - lastEye) > 12 || had.empty();
    const float dt = clampf(gTime - lastT, 0, .1f);
    for (int i = 0; i < (int)lights.size(); i++) {
      const Light &l = lights[i];
      const vec3 e = l.p - eye;
      const float d = len(e), a = dot(e, fwd);
      if (a < -l.r * .5f || d > 260) continue;
      const float f = (l.cone > .5f ? .55f : l.r > 24 ? .25f : sat(l.r * .09f - .15f)) * smooth(260, 150, d) * smooth(-l.r * .5f, l.r * .1f, a);
      if (const float k = (l.c.x + l.c.y + l.c.z) * f * lerp(.45f, 1, smooth(.35f, .65f, a / std::max(d, .1f))) / (d + 6); k > 1e-5f) o.push_back({k, f, i});
    }
    const size_t most = 15, n = std::min<size_t>(o.size(), most + 12);
    std::partial_sort(o.begin(), o.begin() + n, o.end(), [](const Q &a, const Q &b) { return a.k > b.k; });
    const float last = n > most ? o[most].k : 0;
    for (size_t i = 0; i < n; i++) {
      const Light &l = lights[o[i].i];
      const float to = i < most ? last > 0 ? sat((o[i].k - last) / (last * .5f + 1e-6f)) : 1 : 0;
      float w = cut ? to : 0, best = 2.2f;  // that far a car goes in a long picture
      if (!cut)
        for (const Share &q : had)
          if (const float d = len(q.p - l.p); q.beam == (l.cone > .5f) && d < best) best = d, w = q.w;
      if (!cut) w += (to - w) * (1 - expf(-4 * dt));
      if (w < .004f) continue;
      has.push_back({l.p, w, l.cone > .5f});
      if (air_.size() >= most * 3) continue;
      const vec3 c = l.c * (fr.envB.y * o[i].f * w), d = l.cone > .5f ? norm(l.d) : vec3{0, 0, 0};
      air_.push_back({l.p.x, l.p.y, l.p.z, l.cone > .5f ? l.cone : 0});
      air_.push_back({c.x, c.y, c.z, 0});
      air_.push_back({d.x, d.y, d.z, 0});
    }
    had.swap(has);
  }

  // ---- geometry -------------------------------------------------------------
  struct Run {
    GLuint vao;
    uint32_t first, n;
    float d;  // metres from the eye
    bool fitting = false;
  };
  std::vector<Run> runs[FM_N];
  // Collects the index ranges of whatever a view can see, one list per family, neighbours joined. Detail finer than fine metres, or than small times its
  // distance from eye, is left out.
  void see(const Cull &cu, const std::vector<const GpuMesh *> &src, vec3 eye, float small, float fine = 0, float maxD = 1e9f, const Veil *veil = nullptr, const vec3 *sun = nullptr) {
    for (auto &r : runs) r.clear();
    auto gap = [&](vec3 c, vec3 h) {
      vec3 d{std::max(0.f, fabsf(c.x - eye.x) - h.x), std::max(0.f, fabsf(c.y - eye.y) - h.y), std::max(0.f, fabsf(c.z - eye.z) - h.z)};
      return len(d);
    };
    for (const GpuMesh *m : src) {
      if (!m->n || cu.out(m->c, m->h) || (maxD < 1e8f && gap(m->c, m->h) > maxD) || (veil && veil->hides(m->c, m->h))) continue;
      for (auto &q : m->ch) {
        if (m->ch.size() > 1 && (cu.out(q.c, q.h) || (veil && veil->hides(q.c, q.h)))) continue;
        if (q.fitting && !small && fine > 0 && roofShade && roofShade(q.c, len(q.h), shSun)) continue;
        int l = level(std::max(fine, small * gap(q.at, q.reach)));
        uint32_t n = q.n[l], at = q.first[l];
        if (!n) continue;
        auto &r = runs[q.fam];
        if (sun && q.fam == FM_CUT)
          r.push_back({m->vao, at, n, -dot(q.c, *sun)});
        else if (!r.empty() && r.back().vao == m->vao && r.back().first + r.back().n == at) {
          r.back().n += n;
          r.back().fitting &= q.fitting;
        } else
          r.push_back({m->vao, at, n, gap(q.c, q.h), q.fitting});
      }
    }
    if (veil || sun) std::stable_sort(runs[FM_CUT].begin(), runs[FM_CUT].end(), [](const Run &a, const Run &b) { return a.d < b.d; });  // near trees first: they hide much of the others
  }
  static int level(float size) {
    int l = 0;
    while (l + 1 < LODS && LOD_SIZE[l + 1] <= size) l++;
    return l;
  }  // the coarsest level whose losses stay below this size
  static void solidSides(int f, bool mirrored, bool both = false) {
    if (!both && (f == FM_WALL || f == FM_GROUND)) {
      glEnable(GL_CULL_FACE);
      glFrontFace(mirrored ? GL_CW : GL_CCW);
    } else
      glDisable(GL_CULL_FACE);
  }  // walls and roads are closed bodies: their far sides need no drawing
  static void still() {
    glVertexAttrib4f(5, 1, 0, 0, 0);
    glVertexAttrib4f(6, 0, 1, 0, 0);
    glVertexAttrib4f(7, 0, 0, 1, 0);
    glVertexAttrib4f(8, 1, 1, 1, 0);
    glVertexAttrib1f(9, 0);
  }  // identity placement for meshes that are not instances
  void play(int f, bool depthOnly = false) const {
    GLuint v = 0;
    still();
    for (auto &r : runs[f]) {
      // Distant stock and the street through a doorway cover very few pixels.
      if (depthOnly && ((r.fitting && r.d > 8) || (concourse.x > 0 && r.d > 32))) continue;
      if (r.vao != v) {
        glBindVertexArray(v = r.vao);
        glVertexAttrib4f(8, 1, 1, 1, v == dyn.vao ? 0.f : -1.f);  // people are not snowed on
      }
      glDrawElements(GL_TRIANGLES, (GLsizei)r.n, GL_UNSIGNED_INT, (void *)(size_t)(r.first * 4));
      if (prof && f == FM_BODY && v == dyn.vao) bodyCalls++;
      Cost::calls++, Cost::tris += r.n / 3;
    }
  }
  struct Batch {
    const GpuMesh *m;
    int at, n, lod;
  };
  std::vector<InstV> iv;
  std::vector<vec4> sph;
  // Sorts the queue by mesh so that every pass can draw each mesh once.
  void sortInsts() {
    std::stable_sort(insts.begin(), insts.end(), [](const Inst &a, const Inst &b) { return a.m < b.m; });
    iv.clear();
    sph.clear();
    for (auto &i : insts) {
      vec3 c = xform(i.x, i.m->c);
      float s = len(vec3{i.x.m[0], i.x.m[1], i.x.m[2]});
      sph.push_back({c.x, c.y, c.z, (len(i.m->h) + (i.def >= 0 ? .4f : 0)) * std::max(s, .01f)});
    }
  }
  Veil veil;
  std::vector<vec4> air_;                                // what FS_AIR needs: the lights in view that show in the air
  void hang(const Cull &cu, const mat4 &vp, vec3 eye) {  // draws the veil from the walls that fill most of the view
    struct Q {
      float k;
      const vec3 *p;
    };
    static std::vector<Q> w;
    w.clear();
    veil.begin(vp);
    for (const GpuMesh *m : statics) {
      if (m->wall.empty() || cu.out(m->c, m->h)) continue;
      for (size_t i = 0; i < m->wall.size(); i += 3) {
        const vec3 *p = &m->wall[i];
        vec3 n = cross(p[1] - p[0], p[2] - p[0]), e = eye - p[0];
        float f = dot(n, e);
        if (f <= 0) continue;
        vec3 c = (p[0] + p[1] + p[2]) / 3;
        if (roofShade && cu.out(c, std::max({len(p[0] - c), len(p[1] - c), len(p[2] - c)}))) continue;
        float d = std::max(4.f, len(c - eye) - .5f * sqrtf(len(n))), k = len(n) / (d * d);
        if (k > .003f) w.push_back({k, p});
      }
    }
    // The openings along a gallery cut the ceiling into many little triangles.
    const size_t limit = concourse.x > 0 ? 1200 : 400;
    if (w.size() > limit) {
      std::nth_element(w.begin(), w.begin() + limit, w.end(), [](const Q &a, const Q &b) { return a.k > b.k; });
      w.resize(limit);
    }
    for (auto &q : w) veil.wall(q.p);
    veil.finish();
  }
  // Instances inside a view, grouped by mesh and detail. small and fine as in see(); whole things below these sizes go as well.
  std::vector<Batch> pick(const Cull &cu, vec3 eye, float small, float fine = 0, float maxD = 1e9f, const Veil *veil = nullptr, int only = -1, const Cull *fromHall = nullptr, int cascade = 0) {
    std::vector<Batch> o;
    static std::vector<InstV> by[LODS];
    for (size_t i = 0; i < insts.size();) {
      const GpuMesh *m = insts[i].m;
      for (; i < insts.size() && insts[i].m == m; i++) {
        if (m->lies && only < 0) continue;
        if (only >= 0 && insts[i].thin != only) continue;
        const vec4 &s = sph[i];
        vec3 c{s.x, s.y, s.z};
        float d = std::max(0.f, len(c - eye) - s.w), sz = std::max(fine, small * d);
        if (s.w * 2 < sz || d > maxD || cu.out(c, s.w)) continue;
        if (veil) {
          vec3 h{s.w, s.w, s.w};
          if (concourse.x > 0 && insts[i].def < 0 && m->posed < 0) {
            // The sphere around a rack can reach past a doorway or through the floor.
            const float *a = insts[i].x.m;
            auto extent = [&](int k) { return fabsf(a[k]) * m->h.x + fabsf(a[k+4]) * m->h.y + fabsf(a[k+8]) * m->h.z + .04f; };
            h = {extent(0), extent(1), extent(2)};
          }
          if (veil->hides(c, h)) continue;
        }
        if (fine > 0 && roofShade && roofShade(c, s.w, shSun)) continue;
        if (fromHall && this->veil.hidesShadow(*fromHall, c, s.w, cs[cascade].sun)) continue;
        if (m->posed >= 0) {
          o.push_back({m, 0, 1, 0});
          continue;
        }
        const Inst &q = insts[i];
        InstV v{};
        for (int r = 0; r < 3; r++)
          for (int k = 0; k < 4; k++) v.m[r * 4 + k] = q.x.m[k * 4 + r];
        v.tint[0] = q.tint.x;
        v.tint[1] = q.tint.y;
        v.tint[2] = q.tint.z;
        v.tint[3] = q.tint.w;
        v.def = (float)(q.def + 1);
        by[level(sz)].push_back(v);
      }
      for (int l = 0; l < LODS; l++)
        if (!by[l].empty()) {
          if (m->n) o.push_back({m, (int)iv.size(), (int)by[l].size(), l});
          iv.insert(iv.end(), by[l].begin(), by[l].end());
          by[l].clear();
        }
    }
    return o;
  }
  void play(const std::vector<Batch> &b, int f) const {
    bool identity = false;
    for (auto &q : b) {
      const GpuMesh &m = *q.m;
      if (m.posed < 0) {
        m.instances(ivb, (size_t)q.at * sizeof(InstV), q.n, f, q.lod);
        identity = false;
      } else for (const Chunk &c : m.ch) if (c.fam == f) {
        if (!identity) still(), identity = true;
        glBindVertexArray(m.vao);
        glDrawElementsBaseVertex(GL_TRIANGLES, c.n[0], GL_UNSIGNED_INT, (void *)(size_t)(c.first[0] * 4), m.posed);
        Cost::calls++, Cost::tris += c.n[0] / 3;
        if (prof && f == FM_BODY) bodyCalls++;
      }
    }
  }

  // ---- shadows ---------------------------------------------------------------
  // Cascade 0 hugs the player and is drawn afresh. The still parts of 1 and 2 are kept and only the moving things added; 3 covers the skyline and holds nothing
  // that moves.
  bool farTurn = false, clippedFar = false;
  mat4 farView;
  struct Casc {
    mat4 M;
    vec3 at{1e9f, 0, 0}, sun;
    int ver = -1, age = 0;
  };
  Casc cs[CASC];
  static mat4 sunView(vec3 ctr, vec3 sn, float r) {  // orthographic, snapped to whole texels so that edges hold still while the camera moves
    const float D = r > 300 ? 2200.f : 420.f;
    mat4 L = mLook(ctr + sn * D, ctr, {0, 1, 0});
    float tx = 2 * r / SM;
    vec3 o = xform(L, {0, 0, 0});
    L.m[12] -= fmodf(o.x, tx);
    L.m[13] -= fmodf(o.y, tx);
    return mOrtho(-r, r, -r, r, 1, D * 2 + 60) * L;
  }
  static constexpr float NEAR_SUN = 120;  // at 60 the shadow of a bare tree across the street lost its light spots, at 200 a wood in the evening costs four times as much
  // Is the map close by wholly inside the one of 48 m? Not when the camera is far behind him.
  bool farCasters(const mat4 &near_) {
    mat4 to = cs[1].M * mInv(near_);
    for (int i = 0; i < 2; i++)
      if (fabsf(to.m[12 + i]) + fabsf(to.m[i]) + fabsf(to.m[4 + i]) > .995f) return false;
    const vec4 at{near_.m[2], near_.m[6], near_.m[10], 0};
    tex(TU_E, GL_TEXTURE_2D_ARRAY, keepTex);
    glBindVertexArray(emptyVao);
    glDisable(GL_POLYGON_OFFSET_FILL);
    farCast.use();
    farCast.m("uTo", to);
    farCast.v3("uAt", {near_.m[12], near_.m[13], -NEAR_SUN * len(vec3{at.x, at.y, at.z}) + (near_.m[2] * cs[0].at.x + near_.m[6] * cs[0].at.y + near_.m[10] * cs[0].at.z + near_.m[14])});
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glEnable(GL_POLYGON_OFFSET_FILL);
    return true;
  }
  void cast(const mat4 &vp, bool still_, const std::vector<Batch> *moving, float fine, bool under = false, const vec3 *sun = nullptr, const vec3 *from = nullptr) {  // under: undersides count too. from: still things no further from there than NEAR_SUN towards the sun
    Cull cu(vp, false), all = cu;
    if (from) cu.within(*sun, dot(*from, *sun) + NEAR_SUN);
    static std::vector<const GpuMesh *> dy;
    dy = {&dyn};
    for (int k = 0; k < 2; k++) {
      if (k ? !moving : !still_) continue;
      see(k ? all : cu, k ? dy : statics, {0, 0, 0}, 0, k ? 0 : fine, 1e9f, nullptr, sun);
      for (int cut = 0; cut < 2; cut++) {
        Prog &p = cut ? depthCut : depth;
        p.use();
        p.m("uVP", vp);
        p.v3("uFrom", {0, 0, 0});
        p.f("uGust", gTime);
        p.f("uHour", gEnv.hour);
        if (cut) p.f("uUnder", under);
        if (cut) p.f("uBare", gEnv.real ? gEnv.leafDay() : gEnv.season == Env::WINTER ? 1.f : 0.f);
        for (int f : {(int)FM_BASE, (int)FM_BODY, (int)FM_WALL, (int)FM_RICH, (int)FM_CUT})
          if ((f == FM_CUT) == (cut == 1) && !(cut && Cost::without(Cost::LEAVES))) {
            solidSides(f, false, under);
            play(f);
            if (k) play(*moving, f);
          }
      }
    }
    glDisable(GL_CULL_FACE);
  }

  // ---- profiling, and the resolution the main loop should use ----------------
  // scale follows the GPU's own time: down in steps when a frame needs more than the budget, back up when there is plenty to spare.
  GLuint tq[4] = {};
  int tqAt = 0;
  bool tqOn[4] = {};
  float gpuMs = 0;
  int calm = 0, stale = 0;  // stale: readings still to come for pictures of the sharpness before
  float budget = 13.5f, least = .55f;  // ms, and how far down scale may go
  bool dozing = false;  // dozing: only a few pictures a second are made and the chip runs at its slowest, which says nothing about what it can do
  int tqTurn = 0;       // only one picture in four is timed: asking costs a break in the GPU's work
  void clockStart() {
    if (tqTurn = (tqTurn + 1) & 3; tqTurn) return;
    if (!tq[0]) glGenQueries(4, tq);
    if (tqOn[tqAt]) {
      GLint ok = 0;
      glGetQueryObjectiv(tq[tqAt], GL_QUERY_RESULT_AVAILABLE, &ok);
      if (ok) {
        GLuint64 ns = 0;
        glGetQueryObjectui64v(tq[tqAt], GL_QUERY_RESULT, &ns);
        float ms = ns * 1e-6f;
        if (stale > 0) stale--;
        else if (ms > .05f && ms < 400) {
          gpuMs = gpuMs == 0 ? ms : lerp(gpuMs, ms, .2f);
          pace();
        }
      }
    }
    glBeginQuery(GL_TIME_ELAPSED, tq[tqAt]);
  }
  void clockStop() {
    if (tqTurn) return;
    glEndQuery(GL_TIME_ELAPSED);
    tqOn[tqAt] = true;
    tqAt = (tqAt + 1) & 3;
  }
  bool lite =
      false;  // the last resort for slow graphics: coarser meshes sooner, no mirrored scene, no beams of light, no reflections of the screen on dry ground
  // The sharpness that would take ms. About a fifth of a full picture does not go by the number of points: measured, between none in the air and a quarter at night.
  float fits(float ms) const {
    if (gpuMs <= 0) return scale;
    const float full = gpuMs / (.2f + .8f * scale * scale);
    return sqrtf(std::max(0.f, ms / full - .2f) / .8f);
  }
  void pace() {
    if (aim != scale) return;
    if (dozing) calm = 0;
    if (++calm < 12) return;
    const float s = under(fits(budget * .92f));
    if (gpuMs > budget) {
      if (scale > least)
        aim = std::max(under(least), std::min(s, under(scale - .02f)));
      else if (!lite && calm > 90 && least < .6f && gpuMs > budget * 1.1f) {  // one move leads to the lowest step, so give it time to show what it costs
        lite = true;
        calm = 0;
      }
    } else if (calm > 60) {
      if (s > scale)
        aim = s;
      else if (scale == 1 && lite && gpuMs < budget * .6f) {
        lite = false;
        calm = 0;
      }
    }
  }

  // What each step of the picture costs the card, for "pace" in linux/play.inc.
  bool prof = false;
  std::vector<std::pair<const char *, GLuint>> stamps;
  std::map<std::string, std::pair<double, int>> spent;
  void stamp(const char *name) {
    if (!prof) return;
    GLuint q;
    glGenQueries(1, &q);
    glQueryCounter(q, GL_TIMESTAMP);
    stamps.push_back({name, q});
  }
  double tris[FM_N] = {};  // drawn in the main view while prof is set
  mutable long bodyCalls = 0;  // the moving mesh of people, including shadows and reflections
  double spend(std::vector<std::pair<const char *, GLuint>> &stamps) {  // ms from the first to the last; waits for the card if it has to
    GLuint64 was = 0, first = 0;
    for (auto &q : stamps) {
      GLuint64 t = 0;
      glGetQueryObjectui64v(q.second, GL_QUERY_RESULT, &t);
      if (was) spent[q.first].first += (t - was) * 1e-6, spent[q.first].second++;
      else first = t;
      was = t;
      glDeleteQueries(1, &q.second);
    }
    stamps.clear();
    return (was - first) * 1e-6;
  }

  void render(const View &v, vec3 focus, GLuint outFb, int outW, int outH) {
    Cost::Laps laps;
    laps.to("render: lights and setup");
    clockStart();
    stamp("start");
    const bool packed = concourse.x > 0 && skin.used >= 10;
    mat4 P = mPersp(v.fov, (float)W / H, nearZ, farZ);
    vec3 fwd = norm(v.at - v.eye), upv = v.up;
    if (v.roll != 0) upv = qrot(qaxis(fwd, v.roll), upv);
    mat4 Vm = mLook(v.eye, v.at, upv), VP = P * Vm;
    const vec3 ahead = fwd;  // of all lenses together. What belongs to the moment and not to a lens is worked out from here and from v.eye: light, shadows, levels of detail
    vec3 eye = v.eye;
    const int many = std::max(1, (int)lenses.size());
    const bool lensed = !lenses.empty();
    const auto lens = [&](int i) {  // from here on P, Vm, VP, eye and fwd are those of this one
      if (!lensed) return;
      const Facet &q = lenses[i];
      P = q.P(nearZ, farZ), Vm = q.V(), VP = P * Vm, eye = q.eye, fwd = q.fwd, upv = q.up;
    };
    lens(0);
    environment();
    lampLights(v.eye);
    night.eyes(v.eye, lights, heavens(), std::max(sat(gEnv.rain * 1.4f), smooth(.45f, 1, gEnv.cloud)), sat(gEnv.fog), len(v.eye - lastEye) > 12 || fabsf(gEnv.hour - lastHour) > .2f);
    night.step(heavens());
    airLights(v.eye, ahead);
    gridLights(v.eye);
    lights.clear();
    // which shadow maps need work: the sun moves in steps of a thirtieth of a degree, the big maps take turns
    static const float R[CASC] = {12, 48, 175, 760}, SNAP[CASC] = {0, 8, 24, 110};
    static const int WAIT[CASC] = {0, 0, 14, 45};
    vec3 ls = norm(vec3{sun.x, std::max(sun.y, .055f), sun.z});
    if (len(ls - shSun) > .0005f) shSun = ls;
    if (packed && roofShade)
      fr.concourse.x += roofShade({v.eye.x, arcade.z - .4f, v.eye.z}, 0, shSun);
    const bool lit = sunCol.y > .002f && !flatLight && !Cost::without(Cost::SHADOWS);
    bool redo[CASC] = {true, false, false, false};
    int budget = 1;
    for (int c = 0; c < CASC; c++) {
      Casc &k = cs[c];
      float g = SNAP[c];
      vec3 a = c == 0 ? focus : v.eye + flat(ahead) * (c == 1 ? 16.f : c == 2 ? 40.f : 0.f);
      if (c) a = {floorf(a.x / g + .5f) * g, c == 1 ? floorf(a.y / 6) * 6 : 0.f, floorf(a.z / g + .5f) * g};
      k.age++;
      bool moved = len(a - k.at) > .01f, far = len(a - k.at) > R[c] * .4f;
      if (c) {
        redo[c] = lit && !(c > 1 && Cost::without(Cost::FARSHADE)) && (far || ((moved || k.ver != statVer || len(k.sun - shSun) > 1e-6f) && k.age > WAIT[c]));
        if (c >= 2 && redo[c] && !far && budget-- <= 0) redo[c] = false;
      }
      if (redo[c]) {
        k.at = a;
        k.sun = shSun;
        k.ver = statVer;
        k.age = 0;
        k.M = sunView(a, shSun, R[c]);
      }
      fr.sh[c] = k.M;
    }
    const bool raining = gEnv.rain > .02f || gEnv.wet > .02f;
    const bool looked = glassLooks;  // in the picture before
    const bool river = pack || v.eye.x < -150 || v.eye.x > 1500 || v.eye.y > 25;
    const bool ask = !raining && river && !lite;
    if (ask && (!asked || len(v.eye - lastEye) > 12)) mirrors = true, memset(seenOn, 0, sizeof seenOn);  // a cut, or the first picture after rain: the answers are about another place
    asked = ask;
    const bool had = mirrors;  // look() may change it after the water is drawn, and the two must agree
    fr.year.w = pack && (raining || (!lite && had) || looked) && !Cost::without(Cost::SCREEN);
    vec3 ra{floorf(v.eye.x / 10) * 10, 0, floorf(v.eye.z / 10) * 10};
    fr.rainM = mOrtho(-45, 45, -45, 45, 1, 460) * mLook(ra + vec3{0, 420, 0}, ra, {0, 0, -1});
    openUse = pack ? openNow : -1;
    fr.openK = {openAt.x, openAt.z, openUse < 0 ? 0 : 1 / 384.f, 0};
    for (int i = 0; i < 8; i++) fr.hor[i] = {hor[i * 4], hor[i * 4 + 1], hor[i * 4 + 2], hor[i * 4 + 3]};
    fr.rainP = {fr.envA.x * smooth(.2f, .45f, v.vhs) * .9f, pack ? 1.f : 0.f, gEnv.white, 0};
    const float plane = mirrorPlane(v.eye, ahead);
    mat4 M;
    M.m[5] = -1;
    M.m[13] = 2 * plane;
    struct Part {  // what each lens has of its own before anything is drawn
      Cull view{mat4(), true};
      int rc[4];
      bool mirror;
      mat4 RVP;
      vec3 rcam;
      std::vector<Batch> inMain, inMirror, inThin[3];
    };
    static Part part_[3];
    const auto mirrored = [&](Part &q) {
      q.mirror = mirrorRect(VP, eye, q.rc) && !lite;
      q.RVP = P * Vm * M;
      q.rcam = {eye.x, 2 * plane - eye.y, eye.z};
    };
    mirrored(part_[0]);
    bool mirror = part_[0].mirror;
    const float px = (lensed ? lenses[0].u - lenses[0].d : 2 * tanf(v.fov * .5f)) / H * (lite ? 2.8f : 1.6f), crude = lite ? 6.f : 3.f;
    auto TX = [crude](int c) { return R[c] / SM * crude; };
    Cull view(VP, true);
    laps.to("render: hang (veil of walls)");
    hang(view, VP, eye);
    if (skin.used) {
      stamp("lights and visibility");
      laps.to("render: pose people");
      // Skip the pose too if the walls hide it from every view and it casts no shadow.
      if (packed && !mirror && !rear.on && roofShade && !lensed)
        for (size_t i = 0; i < skin.used; i++) {
          auto &j = skin.job[i];
          vec3 c = j.mesh.c;
          float r = len(j.mesh.h);
          if (!j.thin && (!lit || roofShade(c, r, shSun)) && (view.out(c, r) || veil.hides(c, {r, r, r}))) j.model.reset();
        }
      skin.run();
      for (size_t i = 0; i < skin.used; i++)
        if (skin.job[i].mesh.posed >= 0) insts.push_back({&skin.job[i].mesh, mat4(), {1, 1, 1, 0}, -1, skin.job[i].thin});
      skin.used = 0;
      stamp("pose people");
    }
    laps.to("render: pick (instances per view)");
    sortInsts();
    std::vector<Batch> inSh[3];
    bool any = false;
    for (auto &q : insts) any |= q.thin > 0;
    for (int i = 0; i < many; i++) {
      Part &q = part_[i];
      if (i) lens(i), mirrored(q), hang(view = Cull(VP, true), VP, eye);
      q.view = view;
      q.inMain = pick(view, v.eye, px, 0, 1e9f, &veil, 0), q.inMirror.clear();
      for (int k = 0; k < 3; k++) q.inThin[k] = any ? pick(view, v.eye, px, 0, 1e9f, nullptr, k + 1) : std::vector<Batch>();
      if (i + 1 < many || i) std::swap(veil, veils[i]);
    }
    if (many > 1) lens(0), view = part_[0].view;
    const auto unseen = [&](vec3 c, float r) {
      for (int i = 0; i < many; i++)
        if (!part_[i].view.out(c, r)) return false;
      return true;
    };
    const bool back = rear.on && !lite;
    const bool carWings = rear.seat && !rear.sides;
    mat4 BVP[3];
    std::vector<Batch> inRear[3];
    int rearX[3] = {}, rearW[3] = {};
    const float rearUp = rear.sides ? .25f : .235f;
    float bpx = 0, centreZ = P.m[14];
    if (back) {
      if (!rearT.fb) rearT = makeTarget(std::max(1000, std::min(2400, outW * 3 / 4)), std::max(236, std::min(564, outW * 3 / 4 * 564 / 2400)), GL_RGBA16F, true);
      bpx = 2 * rearUp / rearT.h * 2.f;
      // The hood gets one wide picture or two tall ones. In a car the inside mirror takes the middle half.
      const int wing = rear.sides ? rearT.w / 2 : rear.seat ? rearT.w / 4 : 0;
      for (int k = 0; k < 3; k++) {
        const auto &g = rear.glass[k];
        if (!g.present || (rear.seat && unseen(g.eye, rear.sides ? .38f : .22f))) continue;
        rearX[k] = k == 0 ? 0 : k == 1 ? rearT.w - wing : wing;
        rearW[k] = k == 2 ? rearT.w - 2 * wing : wing;
        const float aspect = k == 2 ? (float)rearW[k] / rearT.h : .31f / rearUp;
        mat4 B = mPersp(2 * atanf(rearUp), aspect, std::max(nearZ, g.clip), farZ);
        if (k == 2) centreZ = B.m[14];
        B.m[0] = -B.m[0];  // the way a mirror shows it
        BVP[k] = B * mLook(g.eye, g.at, rear.up);
        // The little door mirrors are only a few dozen pixels across. Keep moving traffic current
        // but leave out distant detail and the extra depth pass used on larger views.
        const bool small = carWings && k < 2;
        inRear[k] = pick(Cull(BVP[k], true), g.eye, small ? .012f : bpx, 0, small ? 125 : 320);
      }
    }
    for (int i = 0; i < many; i++)
      if (Part &q = part_[i]; q.mirror) q.inMirror = pick(Cull(q.RVP, true), q.rcam, px * 3, 0, 130);
    bool reuseFar = false;
    if (lit) {
      bool hall = concourse.x > 0 && !mirror && !rear.on && !lensed;
      // A view through the doors needs very few shadows from the lot.
      bool enclosed = hall && std::count_if(veil.lo.begin(), veil.lo.end(), [](float z) { return z > 1.f / 40; }) > int(veil.lo.size() * .8f);
      // Reuse a clipped map only for the same view.
      reuseFar = !redo[2] && (farTurn = !farTurn) && (!clippedFar || (hall && std::equal(VP.m, VP.m + 16, farView.m)));
      if (!reuseFar) clippedFar = enclosed, farView = VP;
      for (int c = 0; c < (reuseFar ? 2 : 3); c++)
        inSh[c] = pick(Cull(fr.sh[c], false), v.eye, c ? .004f : 0.f, TX(c), 1e9f, nullptr, -1, (c == 2 ? enclosed : hall) ? &view : nullptr, c);
    }
    laps.to("render: instances to the card");
    glBindBuffer(GL_ARRAY_BUFFER, ivb);
    if (!iv.empty()) glBufferData(GL_ARRAY_BUFFER, iv.size() * sizeof(InstV), iv.data(), GL_STREAM_DRAW);
    tex(TU_DEF, GL_TEXTURE_2D, defTex);
    if (defN) glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, LN + 1, defN, GL_RGBA, GL_FLOAT, defs.data());
    defN = 0;
    if (kitN) tex(TU_LDAT, GL_TEXTURE_2D, lDat), glTexSubImage2D(GL_TEXTURE_2D, 0, 0, LMAX, 3, kitN * KITROWS, GL_RGBA, GL_FLOAT, kits.data());
    kitN = 0;
    glBindBuffer(GL_UNIFORM_BUFFER, ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof fr, &fr, GL_STREAM_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);
    tex(TU_NOISE, GL_TEXTURE_2D, noise);
    tex(TU_ATLAS, GL_TEXTURE_2D_ARRAY, atlas);
    tex(TU_WEAR, GL_TEXTURE_2D, wear);
    tex(TU_WAVE, GL_TEXTURE_2D, wave);
    if (farPic) tex(TU_FAR, GL_TEXTURE_2D, farPic), tex(TU_COVER, GL_TEXTURE_2D, farCover), tex(TU_STREW, GL_TEXTURE_2D, farStrew);
    tex(TU_LEAF, GL_TEXTURE_2D_ARRAY, leaf);
    if (faceT) tex(TU_FACE, GL_TEXTURE_2D_ARRAY, faceT), tex(TU_BODY, GL_TEXTURE_2D_ARRAY, bodyT);
    if (castT) tex(TU_B, GL_TEXTURE_2D_ARRAY, castT);
    tex(TU_WORDS, GL_TEXTURE_2D, words);
    tex(TU_LDAT, GL_TEXTURE_2D, lDat);
    tex(TU_LIDX, GL_TEXTURE_2D, lIdx);
    tex(TU_REFL, GL_TEXTURE_2D, noise);
    tex(TU_ICE, GL_TEXTURE_2D, iceTex);
    static float iceAt = -9;
    if (iceNew && fabsf(gTime - iceAt) > .06f) iceAt = gTime, glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, ICE, ICE, GL_RGBA, GL_FLOAT, iceMap.data()), iceNew = false;

    laps.to("render: submit shadows");
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.6f, 2.f);
    glEnable(GL_DEPTH_CLAMP);
    glViewport(0, 0, SM, SM);
    tex(TU_SHADOW, GL_TEXTURE_2D_ARRAY, 0);
    if (lit)
      for (int c : {1, 0, 2, 3}) {  // the first takes part of the second
        const mat4 &M_ = fr.sh[c];
        if (c == 0 || c == 3) {
          if (!redo[c]) continue;
          glBindFramebuffer(GL_FRAMEBUFFER, smFb[c]);
          glClear(GL_DEPTH_BUFFER_BIT);
          const bool part = c == 0 && farCasters(M_);
          cast(M_, true, c ? nullptr : &inSh[0], TX(c), false, c ? nullptr : &shSun, part ? &cs[0].at : nullptr);
          stamp(c ? "shadows: skyline (760 m)" : "shadows: near (12 m)");
          continue;
        }
        if (redo[c]) {
          glBindFramebuffer(GL_FRAMEBUFFER, keepFb[c - 1]);
          glClear(GL_DEPTH_BUFFER_BIT);
          cast(M_, true, nullptr, TX(c), false, c == 1 ? &shSun : nullptr);
          stamp(c == 1 ? "shadows: 48 m, still" : "shadows: 175 m, still");
        }
        if (c == 2 && reuseFar) continue;  // what moves more than fifty metres away may do so every other picture
        glBindFramebuffer(GL_READ_FRAMEBUFFER, keepFb[c - 1]);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, smFb[c]);
        glBlitFramebuffer(0, 0, SM, SM, 0, 0, SM, SM, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER, smFb[c]);
        cast(M_, false, &inSh[c], 0);
        stamp(c == 1 ? "shadows: 48 m, moving" : "shadows: 175 m, moving");
      }
    if (raining && (len(ra - roofAt) > .1f || roofVer != statVer)) {
      roofAt = ra;
      roofVer = statVer;
      glBindFramebuffer(GL_FRAMEBUFFER, roofFb);
      glViewport(0, 0, 512, 512);
      glClear(GL_DEPTH_BUFFER_BIT);
      cast(fr.rainM, true, nullptr, .6f, true);
    }  // what shelters from the rain. Tops of decks and lids are ground, which casts nothing: their undersides stand in for them
    stamp("shadows: rain roof");
    if (pack) {
      const float HALF = 192, UP = 460;
      // 24: whole texels of both pictures, or edges of shade creep
      const vec3 to{floorf(v.eye.x / 24 + .5f) * 24, 0, floorf(v.eye.z / 24 + .5f) * 24};
      const float base = floorf(v.eye.y / 100) * 100;  // hills
      if (openDue) {  // the second half of the work, a picture later
        openDue = false;
        openNow = openNow == 0;
        full(openT[openNow]);
        common(open, v.eye, 256, 256);
        glUniform4f(open.u("uOpenAt"), HALF, openTo.y + UP, 900, 0);
        tex(TU_A, GL_TEXTURE_2D, highTex);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        openAt = openTo;
      } else if (len(flat(to - openAt)) > 1 || openVer != statVer)
        if (const bool far = len(flat(to - openAt)) > 60; far || gTime - openT0 > .35f || gTime < openT0) {
          openT0 = gTime, openVer = statVer, openTo = {to.x, base, to.z}, openDue = true;
          glBindFramebuffer(GL_FRAMEBUFFER, highFb);
          glViewport(0, 0, 512, 512);
          glClear(GL_DEPTH_BUFFER_BIT);
          cast(mOrtho(-HALF, HALF, -HALF, HALF, 1, 901) * mLook(openTo + vec3{0, UP, 0}, openTo, {0, 0, -1}), true, nullptr, .8f, true);
        }
      if (openUse >= 0) tex(TU_OPEN, GL_TEXTURE_2D, openT[openUse].tex);  // what fr.openK speaks of
    }
    stamp("shadows: open sky");
    laps.to("render: submit mirrors");
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_DEPTH_CLAMP);
    tex(TU_SHADOW, GL_TEXTURE_2D_ARRAY, smTex);
    tex(TU_E, GL_TEXTURE_2D, roofTex);

    if (!parts.empty()) {
      glBindBuffer(GL_ARRAY_BUFFER, partVb);
      glBufferData(GL_ARRAY_BUFFER, parts.size() * sizeof(PartV), parts.data(), GL_STREAM_DRAW);
    }
    const auto from = [&](const mat4 &vp) {  // put the origin at the eye, keeping the projection's own near plane
      mat4 m = vp;
      m.m[12] = m.m[13] = m.m[15] = 0, m.m[14] = &vp == BVP + 2 ? centreZ : P.m[14];
      return m;
    };
    auto drawParts = [&](const mat4 &vp, vec3 cam, float w, float h) {
      if (parts.empty()) return;
      common(part, cam, w, h);
      part.m("uVP", vp);
      glBindVertexArray(partVao);
      glDrawArrays(GL_TRIANGLES, 0, (GLsizei)parts.size());
    };
    auto drawSky = [&](const mat4 &vp, vec3 cam, float w, float h) {
      common(sky, cam, w, h);
      const float *m = vp.m;  // right, up and ahead out of its rows: by way of the inverse and places on the map a narrow view, and the moon in it, would come in steps
      const vec3 X{m[0], m[4], m[8]}, Y{m[1], m[5], m[9]}, Z{m[3], m[7], m[11]};
      vec3 dir[3] = {X / dot(X, X), Y / dot(Y, Y), Z};
      if (lensed) {  // its middle need not be straight ahead
        const float k = 1 / dot(X, cross(Y, Z));
        dir[0] = cross(Y, Z) * k, dir[1] = cross(Z, X) * k, dir[2] = cross(X, Y) * k;
      }
      sky.v3("uDir[0]", dir[0]), sky.v3("uDir[1]", dir[1]), sky.v3("uDir[2]", dir[2]);
      const bool main = &vp == &VP, rear = !main && back && (&vp == BVP || &vp == BVP + 1 || &vp == BVP + 2);
      const float half = rear ? rearUp : lensed ? (lenses[0].u - lenses[0].d) / 2 : tanf(v.fov * .5f);
      night.inSky(sky, heavens(), 2 * half / h);
      glBindVertexArray(emptyVao);
      glDepthMask(GL_FALSE);
      glDrawArrays(GL_TRIANGLES, 0, 3);
      glDepthMask(GL_TRUE);
      if (main) stamp("sky");
      if (!Cost::without(Cost::STARS)) night.draw(from(vp), cam, w, h, main ? h / scale : h, half, main ? scale : 1, heavens(), main);
    };
    const auto first = [&](const mat4 &vp, vec3 eye, bool mirrored) {
      glEnable(GL_POLYGON_OFFSET_FILL);
      glPolygonOffset(1, 4);
      depth.use();
      depth.m("uVP", from(vp));
      depth.v3("uFrom", eye);
      depth.f("uGust", gTime);
      depth.f("uHour", gEnv.hour);
      for (int f : {(int)FM_WALL, (int)FM_GROUND, (int)FM_RICH, (int)FM_BASE}) solidSides(f, mirrored), play(f, true);  // not people: their hair ends strand by strand, its depth alone would leave holes
      glDisable(GL_POLYGON_OFFSET_FILL);
    };
    bool covered = false, crowd = false;
    const auto solid = [&](Prog &p, const mat4 &vp, vec3 cam, float w, float h) {
      common(p, cam, w, h);
      p.m("uVP", from(vp));
      p.v3("uFrom", cam);
      p.f("uPlane", plane);
      p.f("uRearOn", 0);
      p.f("uGust", gTime);
      p.f("uHour", gEnv.hour);
    };
    auto opaque = [&](Prog *pr, const mat4 &vp, vec3 cam, float w, float h, const std::vector<Batch> &b) {
      for (int f : {(int)FM_BASE, (int)FM_BODY, (int)FM_WALL, (int)FM_RICH, (int)FM_GROUND, (int)FM_CUT}) {
        if (f == FM_CUT && Cost::without(Cost::LEAVES)) continue;
        if (f == FM_CUT) {
          glEnable(GL_BLEND);
          glBlendFuncSeparate(GL_ONE, GL_ZERO, GL_ZERO, GL_ZERO);
          if (pr == scene && !covered) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        }
        const bool folk = f == FM_BODY;  // as above: the alpha of hair only says which samples it covers
        if (folk) glEnable(GL_BLEND), glBlendFuncSeparate(GL_ONE, GL_ZERO, GL_ZERO, GL_ZERO);
        if (folk && pr == scene && !crowd) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        const bool sure = folk ? crowd : f == FM_CUT && covered;
        Prog &p = sure ? (folk ? bodySeen : seen) : pr[f];
        solid(p, vp, cam, w, h);
        p.f("uRearOn", pr == scene && back && rear.seat);
        if (sure) glDepthFunc(GL_EQUAL), glDepthMask(GL_FALSE);
        solidSides(f, pr == low);
        play(f);
        play(b, f);
        if (sure) {
          glDepthFunc(GL_LEQUAL), glDepthMask(GL_TRUE);
          if (folk) crowd = false;
          else covered = false;
        }
        if (folk) glDisable(GL_BLEND), glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        static const char *N[FM_N] = {"main: base", "main: ground", "main: wall", "main: rich", "main: cut", "", "main: people"};
        if (pr == scene) stamp(N[f]);
        if (pr == scene && prof) {
          for (auto &r : runs[f]) tris[f] += r.n / 3;
          for (auto &q : b)
            for (auto &c : q.m->ch)
              if (c.fam == f) tris[f] += (double)c.n[q.lod] * q.n / 3;
        }
      }
      glDisable(GL_CULL_FACE);
      glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
      glDisable(GL_BLEND);
    };
    static std::vector<const GpuMesh *> all;
    all = statics;
    all.push_back(&dyn);
    for (auto &q : fades)
      if (!q.rest)
        for (auto *m : q.m) all.erase(std::find(all.begin(), all.end(), m));
    for (int turn = 0; turn < many; turn++) {
    Part &own = part_[turn];
    auto &inMain = own.inMain, &inMirror = own.inMirror;
    auto &inThin = own.inThin;
    const mat4 &RVP = own.RVP;
    const vec3 rcam = own.rcam;
    const int *rc = own.rc;
    if (lensed) lens(turn), view = own.view, mirror = own.mirror;
    if (many > 1) std::swap(veil, veils[turn]);
    if (turn) glEnable(GL_DEPTH_TEST), glDepthMask(GL_TRUE), glDisable(GL_BLEND), std::swap(hdr, also[turn - 1]);
    if (turn) {  // the last steps of the one before took these places
      tex(TU_REFL, GL_TEXTURE_2D, noise), tex(TU_E, GL_TEXTURE_2D, roofTex);
      if (castT) tex(TU_B, GL_TEXTURE_2D_ARRAY, castT);
    }
    if (mirror) {  // mirrored scene for the puddles; only the part of the screen that shows them is worth drawing
      full(refl);
      glEnable(GL_SCISSOR_TEST);
      glScissor(rc[0], rc[1], rc[2], rc[3]);
      glClearColor(0, 0, 0, 0);
      glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
      glEnable(GL_CLIP_DISTANCE0);
      see(Cull(RVP, true), all, rcam, px * 3, 0, 260);
      float w = (float)refl.w, h = (float)refl.h;
      opaque(low, RVP, rcam, w, h, inMirror);
      glDisable(GL_CLIP_DISTANCE0);
      drawSky(RVP, rcam, w, h);
      glEnable(GL_BLEND);
      glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
      glDepthMask(GL_FALSE);
      drawParts(RVP, rcam, w, h);
      glDepthMask(GL_TRUE);
      glDisable(GL_BLEND);
      glDisable(GL_SCISSOR_TEST);
      tex(TU_REFL, GL_TEXTURE_2D, refl.tex);
    }
    stamp("mirrored scene");
    if (back && !turn) {
      tex(TU_REAR, GL_TEXTURE_2D, 0);
      full(rearT);
      glClearColor(0, 0, 0, 0);
      glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
      for (int k = 0; k < 3; k++) {
        if (!rearW[k]) continue;
        const float w = (float)rearW[k], h = (float)rearT.h;
        const vec3 from_ = rear.glass[k].eye;
        glViewport(rearX[k], 0, (int)w, (int)h);
        const bool small = carWings && k < 2;
        see(Cull(BVP[k], true), all, from_, small ? .012f : bpx, 0, small ? 300 : 900);
        if (!small && !Cost::without(Cost::FIRST)) {  // as in the main view below
          glColorMask(0, 0, 0, 0);
          first(BVP[k], from_, true);
          glColorMask(1, 1, 1, 1);
        }
        opaque(low, BVP[k], from_, w, h, inRear[k]);
        drawSky(BVP[k], from_, w, h);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        drawParts(BVP[k], from_, w, h);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
      }
    }
    stamp("rear view");
    laps.to("render: see (culling, main view)");
    // main view
    const float fw = (float)W, fh = (float)H;
    glBindFramebuffer(GL_FRAMEBUFFER, msFb);
    glViewport(0, 0, W, H);
    glClearColor(0, 0, 0, 0);
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    glEnable(GL_MULTISAMPLE);
    if (back) tex(TU_REAR, GL_TEXTURE_2D, rearT.tex);
    if ((rear.on && rear.seat) || head) glEnable(GL_DEPTH_CLAMP);  // roof and pillar beside his head are nearer than the near plane where the picture is wide
    see(view, all, v.eye, px, 0, 1e9f, &veil);
    if (lensed && lenses[turn].maskN) {
      const Facet &q = lenses[turn];
      if (!maskP.id) maskP = makeProg("mask", "layout(location=0) in vec2 aP; uniform vec4 uAt; void main(){ gl_Position=vec4(aP*uAt.xy+uAt.zw,-1.,1.); }", "out vec4 o; void main(){ o=vec4(0.); }", "", false, false);
      maskP.use();
      glUniform4f(maskP.u("uAt"), 2 / (q.r - q.l), 2 / (q.u - q.d), -(q.r + q.l) / (q.r - q.l), -(q.u + q.d) / (q.u - q.d));
      glBindVertexArray(q.mask);
      glDrawArrays(GL_TRIANGLES, 0, q.maskN);
    }
    laps.to("render: submit depth only");
    if (!Cost::without(Cost::FIRST)) {  // the city alone, depth only and a hair further off, walls first: what is hidden is not painted at all. A quarter less work downtown
      glColorMask(0, 0, 0, 0);
      first(VP, eye, false);
      // Leaves, fences and signs: first which points of which samples they cover, by the same reckoning as ever, then colour for exactly those, see opaque().
      // A crown is many leaves deep, and every one of them used to be lit.
      if (!Cost::without(Cost::LEAVES)) {
        stamp("main: depth only");
        glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        solid(cover, VP, eye, fw, fh);
        solidSides(FM_CUT, false);
        play(FM_CUT), play(inMain, FM_CUT);
        glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        stamp("main: cover of cut-outs");
        covered = true;
      }
      // At packed tables the same pixel can cross several coats, faces and layers of hair.
      if (packed && bodyCover.id) {
        glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        solid(bodyCover, VP, eye, fw, fh);
        solidSides(FM_BODY, false);
        play(FM_BODY), play(inMain, FM_BODY);
        glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        stamp("main: crowd cover");
        crowd = true;
      }
      glColorMask(1, 1, 1, 1);
      stamp("main: depth only");
    }
    laps.to("render: submit main view");
    opaque(scene, VP, eye, fw, fh, inMain);
    stamp("last of the solid things");
    if (!fades.empty()) {
      static const GLbitfield some[] = {0, 1, 9, 11, 15};
      glEnable(GL_SAMPLE_MASK);
      for (auto &q : fades) {
        const GLbitfield b = some[(int)(q.k * 4 + .5f)];
        glSampleMaski(0, q.rest ? 15 & ~b : b);
        see(view, q.m, v.eye, px, 0, 1e9f, &veil);
        opaque(scene, VP, eye, fw, fh, {});
      }
      glDisable(GL_SAMPLE_MASK);
    }
    auto thinly = [&](const std::function<void(const std::vector<Batch> &)> &draw) {
      static const GLbitfield some[] = {11, 9, 1};
      if (!any) return;
      glEnable(GL_SAMPLE_MASK);
      for (int k = 0; k < 3; k++)
        if (!inThin[k].empty()) {
          glSampleMaski(0, some[k]);
          draw(inThin[k]);
        }
      glDisable(GL_SAMPLE_MASK);
    };
    thinly([&](const std::vector<Batch> &b) {
      see(view, {}, v.eye, px);
      opaque(scene, VP, eye, fw, fh, b);
    });
    stamp("fades and thin");
    laps.to("render: submit glass and rest");
    drawSky(VP, eye, fw, fh);
    stamp("stars");
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    see(view, Cost::without(Cost::GLASS) ? std::vector<const GpuMesh *>() : glassy, v.eye, px, 0, 1e9f, &veil);
    common(scene[FM_PANE], eye, fw, fh);
    scene[FM_PANE].m("uVP", from(VP));
    scene[FM_PANE].v3("uFrom", eye);
    play(FM_PANE);
    play(inMain, FM_PANE);
    thinly([&](const std::vector<Batch> &b) { play(b, FM_PANE); });
    stamp("glass");
    glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    drawParts(VP, eye, fw, fh);
    if (lampN && fr.envA.x > .22f) {
      common(lampP, eye, fw, fh);
      lampP.m("uVP", VP);
      glEnable(GL_PROGRAM_POINT_SIZE);
      glBindVertexArray(lampVao);
      glDrawArrays(GL_POINTS, 0, lampN);
      glDisable(GL_PROGRAM_POINT_SIZE);
    }
    wires(from(VP), eye, fw, fh);
    if (gEnv.rain > .02f) {
      common(rainP, eye, fw, fh);
      rainP.m("uVP", VP);
      glUniform4fv(rainP.u("uCab"), 3, &cab[0].x);
      tex(TU_A, GL_TEXTURE_2D, wetTex);
      if (wetNew) glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 64, 64, GL_RED, GL_FLOAT, wetY.data()), wetNew = false;
      glBindVertexArray(emptyVao);
      glDrawArrays(GL_TRIANGLES, 0, 6 * (gEnv.white > .5f ? 17000 : 17000 + 6000 + 1800));
    }
    if (!turn) glassLooks = false;
    more = turn + 1 < many;
    if (wetGlass) tex(TU_A, GL_TEXTURE_2D, hdr.tex), wetGlass(from(VP), eye, fw, fh);
    stamp("particles, wires, rain");
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glDisable(GL_DEPTH_TEST);
    full(hdr);
    joinP.use();
    tex(TU_C, GL_TEXTURE_2D_MULTISAMPLE, msCol);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    // post
    vec3 sp = eye + sun * 100.f;
    const float *m = VP.m;
    float cw = m[3] * sp.x + m[7] * sp.y + m[11] * sp.z + m[15];
    vec3 c = xform(VP, sp);
    vec3 ss{0, 0, 0};
    if (cw > 0 && sunCol.x > .3f) ss = {c.x / cw * .5f + .5f, c.y / cw * .5f + .5f, sat(dot(fwd, sun) * 2.f - .4f) * sat(sunCol.x)};
    auto tri = [] { glDrawArrays(GL_TRIANGLES, 0, 3); };
    full(zT);
    linz.use();
    tex(TU_C, GL_TEXTURE_2D_MULTISAMPLE, msDep);
    linz.m("uP", P);
    tri();
    stamp("resolve and depth");
    tex(TU_B, GL_TEXTURE_2D, zT.tex);
    tex(TU_A, GL_TEXTURE_2D, hdr.tex);
    const float th = tanf(v.fov * .5f);
    const vec3 rt = norm(cross(fwd, upv));
    vec3 rgt = rt * (th * W / H), top = cross(rt, fwd) * th, mid = fwd;
    if (lensed) {
      const Facet &q = lenses[turn];
      mid = fwd + rt * ((q.r + q.l) / 2) + cross(rt, fwd) * ((q.u + q.d) / 2);
      rgt = rt * ((q.r - q.l) / 2), top = cross(rt, fwd) * ((q.u - q.d) / 2);
    }
    auto rays = [&](Prog &p) {
      p.v3("uFwd", mid);
      p.v3("uRight", rgt);
      p.v3("uUp", top);
    };
    if (ask) look(turn, many);
    if ((raining || (ask && had) || glassLooks || looked) && !Cost::without(Cost::SCREEN)) {  // wet streets and open water mirror what is on the screen
      tex(TU_A, GL_TEXTURE_2D, hdr.tex);
      glGenerateMipmap(GL_TEXTURE_2D);
      full(ssrT);
      common(ssr, eye, (float)ssrT.w, (float)ssrT.h);
      ssr.m("uVP", VP);
      rays(ssr);
      tri();
      glBindFramebuffer(GL_FRAMEBUFFER, hdr.fb);
      glViewport(0, 0, W, H);
      tex(TU_D, GL_TEXTURE_2D, ssrT.tex);
      tex(TU_C, GL_TEXTURE_2D_MULTISAMPLE, msCol);
      ssrMix.use();
      glEnable(GL_BLEND);
      glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
      tri();
      tex(TU_C, GL_TEXTURE_2D_MULTISAMPLE, msDep);
      glDisable(GL_BLEND);
    }
    stamp("screen reflections");
    beams = damp(beams, lite ? 0.f : 1.f, 2.5f, clampf(gTime - lastT, 0, .1f));  // the last resort takes them away, but not from one picture to the next
    if (!air_.empty() && (!lite || beams > .02f)) {
      full(airT);
      common(air, eye, (float)airT.w, (float)airT.h);
      rays(air);
      glUniform4fv(air.u("uL"), (GLsizei)air_.size(), &air_[0].x);
      air.i("uN", (int)air_.size() / 3);
      air.f("uDens", (.010f + .018f * fr.envA.z + .10f * sat(gEnv.fog)) * (lite ? beams : std::max(beams, .02f)));
      tri();
      glBindFramebuffer(GL_FRAMEBUFFER, hdr.fb);
      glViewport(0, 0, W, H);
      tex(TU_A, GL_TEXTURE_2D, airT.tex);
      copy.use();
      glEnable(GL_BLEND);
      glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
      tri();
      glDisable(GL_BLEND);
      tex(TU_A, GL_TEXTURE_2D, hdr.tex);
    }
    if (!turn) {  // one exposure for all
      const bool cut = len(v.eye - lastEye) > 12 || fabsf(gEnv.hour - lastHour) > .2f;
      const float dt = clampf(gTime - lastT, 0, .1f);
      lastEye = v.eye;
      lastHour = gEnv.hour;
      lastT = gTime;
      full(eyeT);
      common(meter, v.eye, 1, 1);
      meter.f("uRate", cut ? 1.f : 1 - expf(-1.4f * dt));
      if (cut)
        glDisable(GL_BLEND);
      else
        glEnable(GL_BLEND);
      glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
      tri();
      glDisable(GL_BLEND);
      tex(TU_METER, GL_TEXTURE_2D, eyeT.tex);
    }
    stamp("beams, meter");
    if (!Cost::without(Cost::SHADE)) {
    full(aoT);
    common(ao, eye, (float)aoT.w, (float)aoT.h);
    ao.m("uP", P);
    tri();
    full(aoB);
    common(blur, eye, (float)aoT.w, (float)aoT.h);
    tex(TU_A, GL_TEXTURE_2D, aoT.tex);
    blur.v3("uSunS", ss);
    tri();
    }
    stamp("contact shade");
    down.use();
    for (int i = 0; i < BL; i++) {
      full(bloom[i]);
      tex(TU_A, GL_TEXTURE_2D, i ? bloom[i - 1].tex : hdr.tex);
      down.f("uFirst", i ? 0 : 1);
      tri();
    }
    up.use();
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    for (int i = BL - 1; i > 0; i--) {
      full(bloom[i - 1]);
      tex(TU_A, GL_TEXTURE_2D, bloom[i].tex);
      tri();
    }
    glDisable(GL_BLEND);
    stamp("bloom");
    if (lensed) outFb = lenses[turn].fb, outW = lenses[turn].w, outH = lenses[turn].h;
    const int outX = lensed ? lenses[turn].x : 0, outY = lensed ? lenses[turn].y : 0;
    glBindFramebuffer(GL_FRAMEBUFFER, outFb);
    glViewport(outX, outY, outW, outH);
    glBindVertexArray(emptyVao);
    common(post, eye, (float)outW, (float)outH);
    if (const Facet *q = lensed ? &lenses[turn] : nullptr) glUniform4f(post.u("uLens"), 1, narrow, -q->l / (q->r - q->l), -q->d / (q->u - q->d));
    else glUniform4f(post.u("uLens"), 0, 0, 0, 0);
    tex(TU_A, GL_TEXTURE_2D, hdr.tex);
    tex(TU_D, GL_TEXTURE_2D, bloom[0].tex);
    tex(TU_E, GL_TEXTURE_2D, aoB.tex);
    post.v3("uSunS", ss);
    post.v3("uBal", gEnv.rose ? bal * lerp(vec3{1, 1, 1}, vec3{1.06f, .97f, 1.01f}, gEnv.pink) : bal);
    post.f("uVhs", v.vhs);
    post.f("uDof", v.dof);
    post.f("uFocus", v.focus);
    post.f("uFade", v.fade);
    post.f("uSat", v.sat);
    post.f("uNear", nearZ);
    post.f("uFar", farZ);
    post.v2("uInner", (float)W, (float)H);
    tri();
    glDisable(GL_DEPTH_CLAMP);
    if (back && rear.over && !turn) {
      const int h = (int)(outH * .125f), w = (int)(h * 4.4f);
      glViewport(outX + (outW - w) / 2, outY + outH - h - (int)(outH * .016f), w, h);
      common(rearP, v.eye, (float)w, (float)h);
      tex(TU_A, GL_TEXTURE_2D, rearT.tex);
      rearP.f("uFade", v.fade), rearP.f("uSnow", rear.snow);
      rearP.f("uSplit", rear.sides);
      if (rear.sides) rearP.v2("uPart", 1, .56f), rearP.v2("uMid", .5f, .64f);  // side by side
      else rearP.v2("uPart", .56f, .56f / 4.4f * rearT.w / rearT.h), rearP.v2("uMid", .5f, .5f);
      glEnable(GL_BLEND);
      glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
      tri();
      glDisable(GL_BLEND);
      glViewport(outX, outY, outW, outH);
    }
    stamp("last pass");
    if (turn) std::swap(hdr, also[turn - 1]);
    if (many > 1) std::swap(veil, veils[turn]);
    }
    roofShade = nullptr;
    rear.on = false;
    clockStop();
  }
  Veil veils[3];  // one for each lens
  Prog maskP;
  vec3 bal{1, 1, 1};  // colour balance by day; the golden light of New York is not everywhere
  vec3 roofAt{1e9f, 0, 0};
  int roofVer = -1;
  Target openT[2];  // how much sky each place sees, see FS_OPEN: the one in use and the next
  vec3 openAt{1e9f, 0, 0}, openTo{1e9f, 0, 0};
  int openVer = -1, openNow = -1, openUse = -1;
  bool openDue = false;
  float openT0 = -9;
};
static Renderer R;
