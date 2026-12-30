// ============================================================================
//  WINDSHIELDS
//     Rain and snow on the glass of vehicles close by, and the wipers that
//     take it off. The drops have no memory: each place of the glass has a
//     drop that comes and goes by the clock, and shows only if it came after
//     the blade was last there, which follows from the angle of the blade.
//     The shape of each screen is that of its body, see CarBuild::shield.
//     In dry weather nothing of this runs but wipers that lie still.
// ============================================================================
struct Shield {  // the windshield of one kind of vehicle, in body axes
  enum { NU = 17, NV = 7 };
  struct Blade {
    float z, s, R, r0, a0, a1, way;  // where it turns, across the glass and up it; reach, where the rubber begins; angles at rest and turned back; way: -1 mirrored
  } b[2];
  int blades = 0;
  bool level = false;  // two arms keep the blade upright, as on city buses. r0 is then half its length
  vec3 g[NU][NV];      // b from -1 to 1, h from the cowl to the roof
  vec3 o, up, n;
  float S = 0, W = 0;
  template <class F> void set(F f) {
    for (int i = 0; i < NU; i++)
      for (int j = 0; j < NV; j++) g[i][j] = f(i * 2.f / (NU - 1) - 1, (float)j / (NV - 1));
  }
  vec3 on(float u, float h) const {
    const float a = clampf(u * .5f + .5f, 0, 1) * (NU - 1), c = clampf(h, 0, 1) * (NV - 1);
    const int i = std::min(NU - 2, (int)a), j = std::min(NV - 2, (int)c);
    return lerp(lerp(g[i][j], g[i + 1][j], a - i), lerp(g[i][j + 1], g[i + 1][j + 1], a - i), c - j);
  }
  float high(vec3 p) const { return dot(p - o, up); }
  float wide(float h) const { return on(1, h).z; }
  // The point of the glass z to the right and s up it, lifted off by so much.
  vec3 at(float z, float s, float lift = 0) const {
    float h = s / S;
    vec3 p;
    for (int k = 0; k < 4; k++) p = on(z / wide(h), h), h = clampf(h + (s - high(p)) / S, 0, 1);
    return p + up * (s - high(p)) + vec3{0, 0, z - p.z} + n * lift;
  }
  void move(float x) {
    for (auto &c : g)
      for (vec3 &p : c) p.x += x;
    o.x += x;
  }
  void finish(vec3 k) {
    if (!blades) return;
    for (auto &c : g)
      for (vec3 &p : c) p = p * k;
    o = on(0, 0), up = norm(on(0, 1) - o), n = {up.y, -up.x, 0}, S = high(on(0, 1)), W = wide(0);
    const auto foot = [&](float z) { return high(on(z / W, 0)); };
    if (level) {
      for (int i = 0; i < 2; i++) {
        const float a = .33f * W, c = .37f * S, L = sqrtf(a * a + c * c);
        b[i] = {(i ? .52f : -.52f) * W, 0, L, .25f * S, atan2f(c, a), acosf(std::max(-.95f, -.38f * W / L)), i ? -1.f : 1.f};
      }
      return;
    }
    // Both turn about their left ends and lie to the right along the cowl, the one before the driver is the longer
    for (int i = 0; i < 2; i++) {
      Blade &q = b[i];
      q.z = (i ? .06f : -.68f) * W, q.s = foot(q.z) - .025f, q.R = std::min((i ? .80f : 1.12f) * W, .94f * S), q.r0 = .20f * q.R, q.way = 1;
      q.a0 = asinf(clampf((foot(q.z + q.R) + .035f - q.s) / q.R, 0, .6f)), q.a1 = q.a0;
      while (q.a1 < 1.85f) {
        const float z = q.z + q.R * cosf(q.a1 + .03f), s = q.s + q.R * sinf(q.a1 + .03f);
        if (z < -.95f * wide(s / S) || s > .97f * S) break;
        q.a1 += .03f;
      }
    }
    b[1].a1 = std::min(b[1].a1, b[0].a1 + .1f);
  }
  // Arms and blades, k of the way up. put: from body axes to where it is to be drawn.
  template <class F> void wipers(MB &m, float k, F put) const {
    for (int i = 0; i < blades; i++) {
      const Blade &q = b[i];
      const float a = lerp(q.a0, q.a1, k);
      const auto P = [&](float r, float lift) { return put(at(q.z + q.way * r * cosf(a), q.s + r * sinf(a), lift)); };
      const vec3 hub = put(at(q.z, q.s, .02f));
      m.st = {vec3{.055f, .057f, .06f}, M_PLAIN, .6f};
      m.cyl(put(at(q.z, q.s, -.02f)), put(at(q.z, q.s, .035f)), level ? .028f : .016f, level ? .024f : .013f, 8);
      if (level) {
        const vec3 c = P(q.R, .05f);
        m.cyl(put(at(q.z, q.s, .05f)), c, .012f, .009f, 6);
        m.cyl(put(at(q.z - q.way * .04f, q.s, .042f)), put(at(q.z + q.way * (q.R * cosf(a) - .04f), q.s + q.R * sinf(a), .042f)), .007f, .007f, 6);
        vec3 was;
        for (int e = 0; e <= 4; e++) {
          const vec3 p = put(at(q.z + q.way * q.R * cosf(a), q.s + q.R * sinf(a) + q.r0 * (e * .5f - 1), .014f));
          if (e) m.cyl(was, p, .009f, .009f, 5);
          was = p;
        }
        continue;
      }
      const float mid = (q.r0 + q.R) * .5f;
      m.cyl(hub, P(mid * .55f, .042f), .009f, .008f, 6), m.cyl(P(mid * .55f, .042f), P(mid, .024f), .008f, .005f, 6);
      vec3 was;
      for (int e = 0; e <= 6; e++) {
        const vec3 p = P(lerp(q.r0, q.R, e / 6.f), .009f);
        if (e) m.cyl(was, p, .0065f, .0065f, 5);
        was = p;
      }
    }
  }
};

struct WiperState {
  // A wiper motor: once up and down in T, then it rests until P has gone by. Every vehicle listens to one of them.
  struct Motor {
    float u = 1e4f, T = 1.3f, P = 1.3f;
    bool lies() const { return u >= T; }
    float up() const { return lies() ? 0 : .5f - .5f * cosf(TAU * u / T); }
    void step(float dt, float rain) {
      u += dt;
      if (u < P || rain < .04f) return;
      u = std::max(0.f, u - P < T ? u - P : 0.f);
      T = rain < .7f ? 1.35f : .95f;                                          // 45 and 63 times a minute
      P = T + (rain < .22f ? 5.f : rain < .4f ? 2.4f : 0.f);  // drizzle, light rain
    }
  };
  enum { OWN = 8 };
  Motor motor[OWN + 1];
  float wet = 0, cap = 0, run = 0, flow = 0;       // of his own glass: how much falls on it, snow that stays where no blade comes, metres the drops have run and how fast
  float salt = 0;                                  // film of road salt in winter, but where the blades go
  float allWet = 0, allCap = 0, last = -1, dryT = 1e3f;  // of everybody's
};
struct Windshields : WiperState {
  struct Pane {
    const GpuMesh *m;
    mat4 x;
    int row, motor;
    bool mine;
    const Shield *s;
  };
  std::vector<Pane> list;
  Mesh arms;
  GpuMesh armsG;
  vec3 from;  // arms are kept near here
  Prog p;

  int swept = 0;     // for the ears: 1 his blades have just set off, 2 they come back, + 4 over glass that is almost dry
  bool any() const { return allWet > .01f || wet > .01f || allCap > .01f || cap > .01f || salt > .05f; }
  bool moves(int m) const { return !motor[m].lies(); }
  // Once a picture. covered: something keeps the rain off his vehicle; v: how fast that goes ahead, m/s.
  void step(float now, bool covered, float v, vec3 eye) {
    const float dt = last < 0 || now < last ? 0 : std::min(now - last, 60.f), rain = gEnv.rain, white = gEnv.white;
    last = now;
    salt = gTown.on && gEnv.season == Env::WINTER ? sat(gEnv.snow * 2) : 0;
    list.clear(), arms.clear(), swept = 0;
    from = {floorf(eye.x), floorf(eye.y), floorf(eye.z)};
    if (rain < .02f && !any()) {
      for (Motor &m : motor) m.step(dt, 0);
      return;
    }
    const auto go = [&](float &w, float &c, float falls) {
      const float to = falls > .02f ? sat(.35f + .75f * falls) : 0;
      w = w < to ? std::min(to, w + dt * .25f) : std::max(to, w - dt * .05f);
      c = clampf(c + dt * (falls > .02f && white > .5f ? .035f * falls : -.02f), 0, 1);
    };
    const float mine = covered ? 0 : rain;
    go(allWet, allCap, rain), go(wet, cap, mine);
    dryT = mine > .02f ? 0 : dryT + dt;
    for (int i = 0; i < OWN; i++) motor[i].step(dt * (.94f + .015f * i), rain * (.88f + .035f * i));
    Motor &own = motor[OWN];
    const float was = own.u, half = own.T * .5f;
    own.step(dt, dryT < 14 ? std::max(rain, .05f) : 0);
    swept = own.u < was ? 1 : was < half && own.u >= half ? 2 : 0;
    if (swept && wet < .45f) swept += 4;
    flow = lerp(-.045f, .30f, smooth(9, 32, fabsf(v)));  // the wind of driving holds them up at some 60 km/h and carries them off beyond
    run += flow * dt;
  }
  void init();
  void draw(const mat4 &from_, vec3 eye, float w, float h);
};
static Windshields shields;

// Where raindrops burst about the eye: height of the ground by squares of half a metre, a few hundred of them a picture as he moves. None on water below its surface, none in grass.
struct Wet {
  enum { N = 64 };
  static void chart(vec3 eye) {
    static int A[N * N], B[N * N], turn = 0;
    static bool any = false;
    if (!any) std::fill(A, A + N * N, 1 << 30), any = true;
    if (gEnv.rain < .02f || gEnv.white > .5f) return;
    const int a0 = (int)floorf(eye.x * 2) - N / 2, b0 = (int)floorf(eye.z * 2) - N / 2;
    turn = (turn + 61) % (N * N);  // and a few again: a tile may have come since
    for (int k = turn; k < turn + 61; k++) A[k % (N * N)] = 1 << 30;
    int left = 500;
    for (int b = b0; b < b0 + N && left; b++)
      for (int a = a0; a < a0 + N && left; a++) {
        const int i = (b & (N - 1)) * N + (a & (N - 1));
        if (A[i] == a && B[i] == b) continue;
        A[i] = a, B[i] = b, left--;
        const float x = a * .5f + .25f, z = b * .5f + .25f;
        const Ground g = W.ground(x, z, eye.y + .5f);
        const float wy = waterY(x, z);
        R.wetY[i] = wy > g.y ? wy : g.surf == SF_GRASS || g.surf == SF_DIRT || gEnv.snow > .5f ? -1e4f : g.y;
        R.wetNew = true;
      }
  }
};

static const char *FS_SHIELD = R"GLSL(
in vec3 vP; in vec4 vN; in vec3 vE; in vec3 vB; layout(location=0) out vec4 oC;
uniform mat4 uVP; uniform sampler2D uTex,uRoof; uniform vec4 uB0[2],uB1[2],uMotor,uState; uniform vec3 uO,uUpw; uniform float uMine,uSalt;
// uB0: where the blade turns, its reach, where it begins; uB1: angles, side, whether it stays upright. uMotor: time into the stroke, its length, that until the next, blades. uState: how much falls, snow that stays, metres run, how fast
float past(float q){ float a=uMotor.y*acos(clamp(1.-2.*q,-1.,1.))/6.2831853,b=uMotor.y-a,u=uMotor.x; return u>=b?u-b:u>=a?u-a:u+max(uMotor.z,uMotor.y)-b; }
float since(vec2 p){ float s=1e4; for(int i=0;i<int(uMotor.w);i++){ vec2 v=vec2((p.x-uB0[i].x)*uB1[i].z,p.y-uB0[i].y); float q,in_;
    if(uB1[i].w>.5){ float a=acos(clamp(v.x/uB0[i].z,-1.,1.)); q=(a-uB1[i].x)/(uB1[i].y-uB1[i].x); in_=step(abs(v.y-uB0[i].z*sin(a)),uB0[i].w); }
    else { float r=length(v),a=atan(v.y,v.x); q=(a-uB1[i].x)/(uB1[i].y-uB1[i].x); in_=step(uB0[i].w,r)*step(r,uB0[i].z); }
    if(in_>.5&&q>-.02&&q<1.01) s=min(s,past(q)); } return s; }
bool arc(vec2 p){ for(int i=0;i<int(uMotor.w);i++){ vec2 v=vec2((p.x-uB0[i].x)*uB1[i].z,p.y-uB0[i].y); if(uB1[i].w>.5){ float a=acos(clamp(v.x/uB0[i].z,-1.,1.)); if(a>uB1[i].x&&a<uB1[i].y&&abs(v.y-uB0[i].z*sin(a))<uB0[i].w) return true; } else { float r=length(v),a=atan(v.y,v.x); if(r>uB0[i].w&&r<uB0[i].z&&a>uB1[i].x-.02&&a<uB1[i].y) return true; } } return false; }      // do the blades ever get there?
float ns(vec2 p){ return texture(uNoise,p).r; }
// xy: slope of the drop, z: how much of the pixel it covers
void beads(inout vec3 o,vec2 p,float c,vec2 r,float life,float share,float s,float px){
  vec2 g=p/c,i=floor(g); vec2 h=h22(i*1.31+c*977.); float t=uTime/life+h.x*17.,k=mod(floor(t),512.),a=fract(t)*life; if(a>s||h21(i+k*1.7+c*131.)>share) return;
  vec2 j=h22(i*.73+k*3.1+5.); float R=mix(r.x,r.y,j.x*j.x)*smoothstep(0.,.05,a)*smoothstep(1.,.82,a/life); vec2 q=(fract(g)-.5)*c-(h22(i+k*.37)-.5)*(c-2.2*r.y); q.x*=1.+.35*(j.y-.5); q.y*=1.-.30*j.x; q+=R*.22*sin(q.yx/R*2.3+j*40.);
  float l=length(q)/R,m=smoothstep(1.+px/R*.7,1.-px/R*.7,l)*min(1.,R/px); if(m>o.z) o=vec3(q/R,m); }
void runs(inout vec3 o,vec2 p,float s,float px,float v){      // drops too heavy to stay, each in its own track, and the beads they leave behind
  const float w=.052,H=.95; float c=floor(p.x/w); vec2 h=h22(vec2(c*3.7,1.)),e=h22(vec2(c,9.)); if(e.x>.30+.55*uState.x) return; float k=.55+.9*h.x,y=fract(h.y+uState.z*k/H)*H-.06,way=v<0.?-1.:1.,sp=max(abs(v),.012)*k;
  float x=(c+.5)*w+(e.y-.5)*w*.5+.0045*sin(p.y*41.+h.x*20.)+.0022*sin(p.y*97.+h.y*20.); vec2 q=vec2(p.x-x,p.y-y);
  float R=.0024+.0016*h.x; vec2 d=q/vec2(R,R*1.45); float l=length(d),m=smoothstep(1.+px/R,1.-px/R,l); if(m>o.z&&(way<0.?H-.06-y:y+.06)/sp<s) o=vec3(d,m);
  float b=-q.y*way; if(b>0.&&b/sp<s&&b<.30){ float n=fract(p.y/.011+h.x*9.),z=R*(.75-.5*b/.30)*(.35+.65*h11(floor(p.y/.011+h.x*9.)+c)); vec2 t=vec2(q.x,(n-.5)*.011)/z; l=length(t); m=smoothstep(1.+px/z,1.-px/z,l)*smoothstep(.30,.18,b); if(m>o.z) o=vec3(t,m); } }
void main(){
  vec3 nb=normalize(cross(dFdx(vB),dFdy(vB))),d=vB-uO; vec3 out_n=vec3(uUpw.y,-uUpw.x,0.); bool side=abs(nb.z)>.75,front=!side&&uMotor.w>0.&&abs(dot(d,out_n))<.30&&dot(d,uUpw)>-.04;
  vec2 p=side?vB.xy:front?vec2(vB.z,dot(d,uUpw)):vec2(vB.z,vB.y*1.25),Px=dFdx(p),Py=dFdy(p); float dt=Px.x*Py.y-Px.y*Py.x; if(abs(dt)<1e-14) discard; mat2 J=inverse(mat2(Px,Py)); vec3 T1=dFdx(vE)*J[0].x+dFdy(vE)*J[0].y,T2=dFdx(vE)*J[1].x+dFdy(vE)*J[1].y; float px=max(length(vec2(Px.x,Py.x)),length(vec2(Px.y,Py.y)));
  float open=1.; if(uMine<.5){ vec4 t=uRainM*vec4(vP,1.); vec2 u=t.xy*.5+.5; if(min(u.x,u.y)>0.&&max(u.x,u.y)<1.) open=step(t.z*.5+.5+.0008,texture(uRoof,u).r); }
  float wet=uState.x*open,snow=uRainP.z,s=front?since(p):1e4,v=front?uState.w:-.045,near=smoothstep(.0045,.0015,px); if(wet<.01&&uState.y<.01&&uSalt<.01) discard;
  vec3 o=vec3(0.); float some=wet*mix(1.,.30,snow),calm=1.-.6*smoothstep(.02,.25,v);
  beads(o,p,.0060,vec2(.0006,.0014),7.,.62*some,s,px);
  beads(o,p+.37,.0125,vec2(.0010,.0027),11.*calm,.50*some*calm,s,px);
  beads(o,p+.11,.0270,vec2(.0018,.0042),13.*calm,.38*some*calm,s,px);
  if(snow<.5) runs(o,p,s,px,v);
  vec2 uv=gl_FragCoord.xy/uRes; vec3 veil=textureLod(uTex,uv,3.).rgb; float film=.07*wet*(1.-snow)*smoothstep(0.,4.,s);
  if(front&&uMotor.w>0.) film=max(film,.30*exp(-s*7.)*smoothstep(.35,.75,ns(vec2(length(p-uB0[0].xy)*9.,.3)))*step(uMotor.x,uMotor.y)*(1.-snow));      // what the rubber leaves for a moment
  vec4 c=vec4(veil,1.)*film;
  if(o.z>0.){ // a drop is a small strong lens: it shows what is behind it upside down, and the sky or the lamps from the side
    vec3 w=T1*o.x+T2*o.y; vec4 q=uVP*vec4(w,0.); float l=dot(o.xy,o.xy); vec3 a=textureLod(uTex,clamp(uv-q.xy*vec2(.13,.17),.03,.97),2.+2.*near).rgb,e=envAt(normalize(vE/length(vE)-w*.75),.12,vP.y);
    a=mix(a,e,.30)*mix(1.04,.42,smoothstep(.45,1.05,l))+e*.10*smoothstep(.35,.0,length(o.xy-vec2(-.25,.45))); 
    if(uMine<.5){ vec3 nw=normalize(cross(T1,T2)); if(dot(nw,vE)>0.) nw=-nw; vec3 r=reflect(normalize(vE),normalize(nw+w*.9)); a=a*.55+envAt(vec3(r.x,abs(r.y),r.z),.12,vP.y)*(.16+.75*smoothstep(.25,1.,l)); }      // from the street they are bright beads before a dark cabin
    c=mix(c,vec4(a,1.),o.z*.93*mix(.75,1.,near)); }
  if(snow>.01||uState.y>.01){ // flakes stay as white crumbs until the blade comes, and lie where it never does
    float n=ns(p*vec2(5.3,3.1))*.40+ns(p*vec2(17.,11.)+.3)*.35+texture(uNoise,p*23.).b*.25,edge=smoothstep(1.,.0,p.y/.9),cov=uState.y*open*(s>60.?front?.28+.52*edge:side?.32:.75:0.); float m=cov>.01?smoothstep(.86-cov,.98-cov,n):0.; vec3 f=vec3(0.);
    beads(f,p+.7,.0130,vec2(.0016,.0042),9.,.85*snow*wet,s,px*2.5); beads(f,p+.2,.0210,vec2(.0025,.0060),12.,.60*snow*wet,s,px*2.5); m=max(m*.93,f.z*(1.-.45*dot(f.xy,f.xy))*.80);
    vec3 up=envAt(vec3(0.,1.,0.),.4,vP.y),lit=mix(up*.85+uSunCol*.08,veil,.15)*(uMine>.5?.80:1.); lit=mix(lit,vec3(lum(lit)),.75)*(.9+.2*n); c=mix(c,vec4(lit,1.),m); }
  if(uSalt>.01&&c.a<.9){ // salt: a grey film, thinner and in fine arcs where the blades have been, thickest on the rear window
    float g=.75+.35*ns(p*vec2(1.7,.9))+.15*texture(uNoise,p*9.).b,a=front?(arc(p)?.045+.05*smoothstep(.45,.75,ns(vec2(length(p-uB0[0].xy)*14.,.7))):.30+.18*smoothstep(.35,.0,p.y)):side?.13+.12*smoothstep(1.35,.85,vB.y):.34; a*=uSalt*g*(1.-.6*wet)*(uMine>.5?.75:1.); vec3 l=envAt(vec3(0.,1.,0.),.4,vP.y)*.42+uSunCol*.05; l=mix(l,vec3(lum(l)),.6); c=mix(vec4(l,1.)*a+c*(1.-a),c,c.a); }
  c=sound(c); if(c.a<.003) discard; oC=c; }
)GLSL";

inline void Windshields::init() { p = makeProg("windshield", VS_SCENE, FS_SHIELD, "#define COLOUR\n#define P_BASE\n"); }
inline void Windshields::draw(const mat4 &view, vec3 eye, float w, float h) {  // onto the picture so far; drops look into that of a moment ago
  if (list.empty()) return;
  R.glassLooks = true;
  p.use();
  p.v3("uCam", eye), p.v2("uRes", w, h);
  p.m("uVP", view), p.v3("uFrom", eye);
  p.f("uGust", gTime);
  for (const Pane &q : list) {
    const mat4 &x = q.x;
    for (int r = 0; r < 3; r++) glVertexAttrib4f(5 + r, x.m[r], x.m[4 + r], x.m[8 + r], x.m[12 + r]);
    glVertexAttrib4f(8, 1, 1, 1, 0);
    glVertexAttrib1f(9, (float)(q.row + 1));
    const Motor &t = motor[q.motor];
    p.v3("uO", q.s->o), p.v3("uUpw", q.s->up);
    vec4 b[4] = {};
    for (int i = 0; i < 2; i++) {
      const auto &e = q.s->b[i];
      b[i] = {e.z, e.s, e.R, e.r0}, b[2 + i] = {e.a0, e.a1, e.way, q.s->level ? 1.f : 0.f};
    }
    glUniform4fv(p.u("uB0"), 2, &b[0].x), glUniform4fv(p.u("uB1"), 2, &b[2].x);
    glUniform4f(p.u("uMotor"), t.u, t.T, t.P, (float)q.s->blades);
    glUniform4f(p.u("uState"), q.mine ? wet : allWet, q.mine ? cap : allCap, q.mine ? run : -.045f * fmodf(gTime, 4000), q.mine ? flow : -.045f);
    p.f("uMine", q.mine), p.f("uSalt", salt);
    glBindVertexArray(q.m->vao);
    for (auto &c : q.m->ch) glDrawElements(GL_TRIANGLES, (GLsizei)c.n[0], GL_UNSIGNED_INT, (void *)(size_t)(c.first[0] * 4));
  }
  if (!R.more) list.clear();
}
