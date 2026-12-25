// Draws what heaven.h knows: stars and planets as points, moon, sun, Milky Way, meteors and northern lights within FS_SKY. Included by renderer.h.
// How much of it the eye makes out hangs on one number, the faintest magnitude it still sees: the light of the city, moon, twilight, haze, lamps
// close by, and how long it has been in the dark.
static const char *VS_STAR = R"GLSL(
layout(location=0) in vec4 aS; layout(location=1) in vec4 aC;      // towards it, magnitude; colour, and a number of its own, below 0: does not twinkle and stands in the axes of the map
uniform mat4 uVP; uniform mat4 uStar; uniform vec3 uSpeed; uniform vec4 uSee; uniform vec3 uMoonAt; uniform float uMoonR;      // uSee: faintest magnitude, brightness, how much the air takes away
flat out vec3 vC; flat out vec3 vP;
float dens(vec2 p){ vec2 w=vec2(nsl(p*.7+.31,0.),nsl(p*.7+.77,0.))-.5; w=vec2(textureLod(uNoise,p*.7+.31,0.).g,textureLod(uNoise,p*.7+.77,0.).g)-.5; return nsl(p+w*.05,0.)*.72+nsl(p*3.1+w*.12+.4,0.)*.28; }
void main(){ vec3 d=aC.w<0.?aS.xyz:normalize(mat3(uStar)*aS.xyz+uSpeed); gl_Position=vec4(2.,2.,2.,1.); gl_PointSize=1.; vC=vec3(0.); vP=vec3(0.); if(d.y<-.012) return;
  float h=degrees(asin(clamp(d.y,-1.,1.))); if(aC.w>=0.){ h+=1.02/60./tan(radians(max(h,-1.)+10.3/(max(h,-1.)+5.11))); float s=sin(radians(h)); d=vec3(d.xz*(sqrt(1.-s*s)/length(d.xz)),s).xzy; } if(d.y<.002) return;
  float X=1./(d.y+.50572*pow(h+6.07995,-1.6364)),m=aS.w+uSee.z*(X-1.); if(m>uSee.x) return; if(distance(d,uMoonAt)<uMoonR) return;
  float f=uSee.y*(pow(2.,(uSee.x-m)*.7)-1.)*(1.-uFog.w*exp(-d.y*(PACK?mix(5.,.9,uFog.w*uFog.w):5.)))*LEFT(d);
  // clouds just as FS_SKY has them
#ifdef TOWN
  vec2 u=d.xz/(d.y+.30)*.075+vec2(uTime*.0006+uYear.y,.17+uYear.y*3.); float n=dens(u)+uCloud*.32+(nsl(u*7.3,0.)-.5)*.09+.012+uYear.z; f*=1.-smoothstep(mix(.548,.515,uCloud),mix(.590,.625,uCloud),n)*smoothstep(.015,.10,d.y);
#else
  vec2 u=d.xz/(d.y+.11)*.046+vec2(uTime*.0006,.17); f*=1.-smoothstep(.515,.625,dens(u)+uCloud*.32)*smoothstep(.015,.13,d.y);
#endif
  if(f<.0002) return;
  vec3 c=aC.rgb; if(aC.w>=0.){ float a=.05+.42*(1.-exp(-(X-1.)*.38)),t=uTime,s=aC.w; vec3 q=vec3(0.,.5,1.)*min(X-1.,6.)*.22; c*=max(1.+a*(sin(t*(9.+s*5.)+s*90.+q)+sin(t*(15.7-s*4.)+s*57.+q*1.7)+.7*sin(t*(5.3+s*3.)+s*31.))*.5,.08); }
  c*=mix(vec3(1.),vec3(1.,.80,.55),smoothstep(3.,14.,X));
  gl_Position=uVP*vec4(d*1000.,1.); if(gl_Position.w<=0.){ gl_Position=vec4(2.,2.,2.,1.); return; } gl_Position.z=.99999*gl_Position.w;
  float halo=min(f*.012,.05); vC=c*f; vP=vec3((gl_Position.xy/gl_Position.w*.5+.5)*uRes,halo/max(f,1e-4)); gl_PointSize=f<.25?6.:clamp(6.+4.*log2(f*4.),6.,18.); }
)GLSL";
// A point of light on whole pixels would jump from one to the next, and flicker: this one lies where it is, at any sharpness, spread over just enough of them.
static const char *FS_STAR = R"GLSL(
flat in vec3 vC; flat in vec3 vP; out vec4 o; void main(){ vec2 r=gl_FragCoord.xy-vP.xy; float q=dot(r,r); o=vec4(vC*(exp(-q*.80)+vP.z*exp(-q*.12)*smoothstep(81.,30.,q)),0.); }
)GLSL";

struct Night {
  Prog star;
  GLuint vao = 0, vb = 0, wVao = 0, wVb = 0, face = 0, milky = 0;
  int n = 0, wander = 0;
  static constexpr int MOST = 24;
  float faintest = 4;     // magnitude the eye makes out now
  float open = 4;         // and what it will once used to it
  float glow = .6f;       // light of the city overhead: 1 down town
  vec3 dome{0, 0, 0};     // towards where most of it comes from, longer the more it lies to one side
  float took = 0, lastT = 0, glowT = -9;
  int show = 0;           // for scripts: 1 a satellite, 2 a meteor, 4 northern lights
  float force = 0;        // for scripts: the faintest magnitude, whatever the light
  vec4 metA, metB;        // a meteor from here to there; w: how bright, how much of the trail is lit
  float aurora = 0;
  std::vector<vec4> lamps;  // of the city, by square kilometres: x, z, how many

  static float dice(int64_t a, int b) {
    uint64_t h = (uint64_t)a * 0x9e3779b97f4a7c15ull ^ (uint64_t)(b + 7) * 0xc2b2ae3d27d4eb4full;
    h = (h ^ h >> 30) * 0xbf58476d1ce4e5b9ull, h = (h ^ h >> 27) * 0x94d049bb133111ebull;
    return (float)((h ^ h >> 31) >> 40) / 16777216.f;
  }
  static vec3 tint(float bv) {  // of a star as the eye has it: paler than the numbers say
    const float t = clampf(bv, -.3f, 1.9f);
    const vec3 c = t < .3f ? lerp(vec3{.72f, .82f, 1.12f}, vec3{1, 1, 1}, (t + .3f) / .6f) : t < .9f ? lerp(vec3{1, 1, 1}, vec3{1.10f, .97f, .78f}, (t - .3f) / .6f) : lerp(vec3{1.10f, .97f, .78f}, vec3{1.28f, .84f, .50f}, t - .9f);
    return c;
  }

  void init() {
    star = makeProg("stars", VS_STAR, FS_STAR, "", true);
    std::vector<vec4> v;
    for (auto &s : Heaven::stars()) {
      const vec3 c = tint(s.bv);
      v.push_back({s.at.x, s.at.y, s.at.z, s.mag}), v.push_back({c.x, c.y, c.z, dice(n++, 1)});
    }
    const auto make = [](GLuint &vao, GLuint &vb, const vec4 *p, size_t k, GLenum use) {
      glGenVertexArrays(1, &vao), glGenBuffers(1, &vb);
      glBindVertexArray(vao), glBindBuffer(GL_ARRAY_BUFFER, vb);
      glBufferData(GL_ARRAY_BUFFER, k * sizeof(vec4), p, use);
      for (int i = 0; i < 2; i++) glEnableVertexAttribArray(i), glVertexAttribPointer(i, 4, GL_FLOAT, 0, 2 * sizeof(vec4), (void *)(i * sizeof(vec4)));
    };
    make(vao, vb, v.data(), v.size(), GL_STATIC_DRAW);
    make(wVao, wVb, nullptr, MOST * 2, GL_STREAM_DRAW);
    const auto pic = [](int unit, GLuint &t, int w, int h, const std::vector<uint8_t> &p, GLenum side) {
      glGenTextures(1, &t);
      glActiveTexture(GL_TEXTURE0 + unit), glBindTexture(GL_TEXTURE_2D, t);
      glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, w, h, 0, GL_RED, GL_UNSIGNED_BYTE, p.data());
      glGenerateMipmap(GL_TEXTURE_2D);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR), glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, side), glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    };
    std::vector<uint8_t> m = MOON_PACK.open();
    for (int i = 0; i < (int)m.size(); i++) m[i] += i % 256 ? m[i - 1] : 0;
    for (uint8_t &q : m) q = (uint8_t)(q * 4 + 2);
    pic(TU_MOON, face, 256, 256, m, GL_CLAMP_TO_EDGE);
    pic(TU_MILKY, milky, 360, 96, MILKY_PACK.open(), GL_REPEAT);
  }

  void city(const std::vector<vec4> &at) {
    std::map<std::pair<int, int>, vec4> by;
    for (auto &q : at) {
      vec4 &b = by[{(int)floorf(q.x / 1000), (int)floorf(q.z / 1000)}];
      b.x += q.x, b.y += q.z, b.z++;
    }
    lamps.clear();
    for (auto &b : by) lamps.push_back({b.second.x / b.second.z, b.second.y / b.second.z, b.second.z, 0});
    glowT = -9;
  }
  // Walker's law: the light over a town falls with the distance to the power of two and a half.
  void lit(vec3 eye) {
    if (gTime - glowT < .5f && gTime >= glowT) return;
    glowT = gTime;
    if (lamps.empty()) {
      glow = gLawn ? .6f : 1.6f, dome = {};
      return;
    }
    float all = 0;
    vec3 to;
    for (auto &b : lamps) {
      const float x = b.x - eye.x, z = b.y - eye.z, d2 = x * x + z * z, k = b.z * powf(1 + d2 / 1.44e6f, -1.25f);
      all += k, to += vec3{x, 0, z} * (k / sqrtf(d2 + 1e6f));
    }
    glow = all / FULL, dome = to / FULL;
  }
  static constexpr float FULL = 3500;  // what that comes to down town

  // Which light there is for the eye. s: sun, both without air. cut: another place or time, he is used to it.
  void eyes(vec3 eye, const std::vector<Light> &lights, const Heaven::Now &o, float grey, float fog, bool cut) {
    lit(eye);
    const Heaven::Look &m = o.body[Heaven::MOON], &s = o.body[Heaven::SUN];
    const float e = asinf(sunUp(s)) * 180 / PI;
    moonlight = powf(10, -.4f * (m.mag + 12.73f)) * (1 - o.dimmed) * smooth(-.01f, .25f, m.d.y) * expf(-.18f / (std::max(m.d.y, 0.f) + .06f));
    const float bright = 1 + 34 * powf(glow, 1.3f) + 30 * moonlight + powf(10, .4f * (std::min(e, 4.f) + 14.2f)) * powf(1 - o.covered + 1e-5f, 1.f);  // of the sky overhead, in parts of that of a dark one
    const float sqm = 21.75f - 2.5f * log10f(bright);
    open = 7.93f - 5 * log10f(powf(10, 4.316f - sqm / 5) + 1) - 4 * grey - 1.5f * fog;
    float near_ = 0;
    for (const Light &l : lights) {
      const vec3 to = eye - l.p;
      const float d = len(to), q = d / std::max(l.r, .1f);
      if (q >= 1) continue;
      if (l.cone > 0 && dot(to, norm(l.d)) < l.cone * d) continue;
      near_ += (l.c.x * .25f + l.c.y * .66f + l.c.z * .09f) * (1 - q * q) * (1 - q * q) / (1 + 7 * q * q);
    }
    open -= 1.4f * sat(near_ * .9f);
    const float dt = clampf(gTime - lastT, 0, .1f);
    lastT = gTime;
    faintest = cut ? open : lerp(faintest, open, 1 - expf(-dt * (open < faintest ? 2.f : .055f)));  // blinded at once, used to the dark in a minute
    if (force) faintest = open = force;
  }
  float moonlight = 0;  // on the ground, in parts of a full moon overhead
  static float sunUp(const Heaven::Look &s) { return gEnv.real ? s.bare.y : gEnv.sunAt(gEnv.day, gEnv.hour).y; }

  // Seconds that go by as in life: the same for everybody in a shared world, for these are too quick for a clock that runs twenty times too fast.
  static double seconds() { return gEnv.live ? (gEnv.day * 24. + gEnv.hour - gEnv.utc) * 3600 : gEnv.day * 7919. + gTime; }

  void visitors(const Heaven::Now &o, std::vector<vec4> &out) {
    const double T = seconds();
    const vec3 sun = o.body[Heaven::SUN].bare;
    for (int k = 0; k < 2; k++) {  // satellites: some six an hour that one can see, now and then the space station. Only as long as the sun still reaches them up there
      const double span = 420, t = T + k * span / 2;
      const int64_t id = (int64_t)floor(t / span) * 2 + k;
      const bool station = dice(id, 2) < .10f;
      if (dice(id, 1) > .34f && !(show & 1 && !k)) continue;
      const float r = 6371 + (station ? 418 : lerp(480, 900, dice(id, 3))), a = (float)(t - floor(t / span) * span - span / 2) * sqrtf(398600 / (r * r * r)),
                  head = station ? (dice(id, 4) < .5f ? 45.f : 135.f) * PI / 180 : dice(id, 4) * TAU, off = (dice(id, 5) - .5f) * .16f;
      const vec3 u{sinf(head), 0, -cosf(head)}, v{u.z, 0, -u.x}, P = vec3{0, 1, 0} * (r * cosf(off) * cosf(a)) + u * (r * sinf(a)) + v * (r * sinf(off) * cosf(a)), to = P - vec3{0, 6371, 0};
      const float d = len(to), along = dot(P, sun);
      if (to.y < 0) continue;
      const float in = along > 0 ? 1 : smooth(6375, 6425, len(P - sun * along));
      if (in < .02f) continue;
      const float mag = (station ? -1.6f : lerp(2.6f, 5.2f, dice(id, 6))) + 5 * log10f(d / 1000) - 2.5f * log10f(in) + .8f * dot(to / d, sun);
      const vec3 q = to / d;
      out.push_back({q.x, q.y, q.z, mag}), out.push_back({1, .97f, .90f, -1});
    }
    // meteors: the ones of every night, and the showers. day: of the year, UT; hours: how many an hour with the radiant overhead; wide: days to either side
    static const struct {
      float day, wide, hours, ra, dec;
    } SHOWER[] = {{3.4f, .35f, 110, 230, 49}, {111.8f, 1, 18, 271, 34}, {125.4f, 3, 50, 338, -1}, {211, 4, 25, 340, -16}, {223.9f, 1.6f, 100, 48, 58},
                  {293.6f, 3, 20, 95, 16}, {320.6f, 1, 15, 152, 22}, {347.1f, 1.1f, 150, 112, 33}, {355.7f, .8f, 10, 217, 76}};
    metA = metB = {};
    const float slot = 7;
    const int64_t id = (int64_t)floor(T / slot);
    const float t = (float)(T - id * (double)slot), date = Env::yearDay(gEnv.day) + (gEnv.hour + 5) / 24;
    float p = dice(id, 11) * 3600 / slot, from = 6;
    vec3 way;
    bool falls = p < from;
    for (auto &s : SHOWER) {
      const vec3 rad = Heaven::star(o, s.ra, s.dec);
      if (falls || rad.y < .05f) continue;
      const float x = (date - s.day) / s.wide;
      from += s.hours * expf(-x * x) * rad.y;
      if (p < from) falls = true, way = rad;
    }
    if (show & 2) falls = true;
    if (falls) {
      const float az = dice(id, 12) * TAU, y = lerp(.22f, .95f, dice(id, 13)), c = sqrtf(1 - y * y), mag = 3.6f + 1.3f * logf(std::max(dice(id, 14), .004f)) - (show & 2 ? 2 : 0), lasts = .25f + .5f * dice(id, 15),
                  length = (.07f + .16f * dice(id, 16)), at = t - dice(id, 17) * (slot - 1);
      const vec3 a{c * cosf(az), y, c * sinf(az)};
      if (dot(way, way) < .1f) way = norm(vec3{dice(id, 18) - .5f, .8f, dice(id, 19) - .5f});
      const vec3 dir = norm(a - way * dot(a, way)), b = norm(a + norm(dir - a * dot(dir, a)) * length);
      if (at > 0 && at < lasts + .25f && mag < faintest) {
        const float head = sat(at / lasts), tail = sat((at - .22f) / lasts), k = (powf(2, (faintest - mag) * .7f) - 1) * sinf(PI * sat(at / (lasts + .25f)));
        const vec3 A = norm(lerp(a, b, tail)), B = norm(lerp(a, b, head));
        metA = {A.x, A.y, A.z, k}, metB = {B.x, B.y, B.z, 1};
      }
    }
    // Northern lights reach London a few nights in a year.
    const int eve = gEnv.day - (gEnv.hour < 12);
    const float h = gEnv.hour < 12 ? gEnv.hour + 24 : gEnv.hour;
    aurora = !gEnv.real ? 0 : dice(eve, 21) < .014f || show & 4 ? (.4f + .6f * dice(eve, 22)) * (show & 4 ? 1 : sat(.5f + .8f * sinf(h * 2.1f + 6 * dice(eve, 23)))) * smooth(4.2f, 6.2f, faintest) : 0;
  }

  // After eyes(), once a picture. look: how bright the sky is that they stand before.
  void step(const Heaven::Now &o) {
    static std::vector<vec4> v;
    v.clear();
    static const vec3 C[] = {{1, .93f, .84f}, {1.05f, 1, .88f}, {1.30f, .78f, .48f}, {1.06f, .99f, .86f}, {1.10f, .96f, .74f}};
    for (int k = 0; k < 5; k++) {
      const Heaven::Look &q = o.body[Heaven::MERCURY + k];
      v.push_back({q.d.x, q.d.y, q.d.z, q.mag}), v.push_back({C[k].x, C[k].y, C[k].z, -1});
    }
    visitors(o, v);
    wander = (int)v.size() / 2;
    glBindBuffer(GL_ARRAY_BUFFER, wVb);
    glBufferData(GL_ARRAY_BUFFER, MOST * 2 * sizeof(vec4), nullptr, GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, v.size() * sizeof(vec4), v.data());
  }

  static void mat3(Prog &p, const char *n, const vec3 r[3]) {  // rows
    mat4 m;  // as four by four: the only kind the lists of GL calls for Windows and Linux have
    for (int i = 0; i < 3; i++) m.m[i] = r[i].x, m.m[4 + i] = r[i].y, m.m[8 + i] = r[i].z;
    p.m(n, m);
  }
  vec3 moonCol, dark;  // light of the lit moon as it comes through the air; of the sky about the stars
  // For FS_SKY. pix: radians a pixel of the picture
  void inSky(Prog &p, const Heaven::Now &o, float pix) {
    glActiveTexture(GL_TEXTURE0 + TU_MOON), glBindTexture(GL_TEXTURE_2D, face);  // here, for whoever makes a texture binds it to the unit that was last in use
    glActiveTexture(GL_TEXTURE0 + TU_MILKY), glBindTexture(GL_TEXTURE_2D, milky);
    const Heaven::Look &m = o.body[Heaven::MOON], &s = o.body[Heaven::SUN];
    p.v3("uMoonS", m.light), p.v3("uMoonK", moonCol), p.v3("uUmb", o.shade);
    glUniform4f(p.u("uMoonP"), m.size / 2, pix, o.dimmed > 0 ? o.umbra : 0, o.half);
    mat3(p, "uMoonA", o.moon);
    glUniform3f(p.u("uSunP"), s.size / 2, o.covered, .12f + .88f * smooth(.7f, 1, o.dimmed));  // beside what is still in the sun the eye finds the shadow black; its red comes out last
    // galactic axes, by way of those of 2000
    static const vec3 G[3] = {{-.0548756f, -.8734371f, -.4838350f}, {.4941094f, -.4448296f, .7469822f}, {-.8676661f, -.1980764f, .4559838f}};
    vec3 g[3];
    for (int i = 0; i < 3; i++) g[i] = {dot(o.star[0], G[i]), dot(o.star[1], G[i]), dot(o.star[2], G[i])};
    mat3(p, "uMilky", g);
    const float mw = smooth(5.1f, 6.35f, faintest) * lumK * 13;
    glUniform4f(p.u("uMilkyK"), mw, mw * .98f, mw * .97f, 0);
    glUniform4f(p.u("uMetA"), metA.x, metA.y, metA.z, metA.w * lumK * 6), glUniform4f(p.u("uMetB"), metB.x, metB.y, metB.z, metB.w);
    p.f("uAurora", aurora * lumK * 14);
  }
  float lumK = .003f;  // the least light that shows against the sky

  // vp: without the way to the eye. tall: height of the picture as it is shown, half: tangent of half its angle, sharp: share of its points that are drawn
  void draw(const mat4 &vp, vec3 cam, float w, float h, float tall, float half, float sharp, const Heaven::Now &o, bool all) {
    if (faintest < -4.8f) return;
    common_(star, cam, w, h);
    const Heaven::Look &m = o.body[Heaven::MOON];
    const float zoom = tall / 1080 * .5463f / half, lim = faintest + clampf(5 * log10f(zoom), -.5f, 6.f);  // a narrower view shows more, as a glass does
    star.m("uVP", vp);
    mat3(star, "uStar", o.star);
    star.v3("uSpeed", o.speed), star.v3("uMoonAt", m.d), star.f("uMoonR", m.size / 2);
    glUniform4f(star.u("uSee"), lim, 21 * lumK * powf(std::max(sharp, .3f), 1.4f), .22f + .5f * sat(gEnv.fog), 0);
    glEnable(GL_BLEND), glEnable(GL_PROGRAM_POINT_SIZE);
    glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
    glDepthMask(GL_FALSE);
    glBindVertexArray(vao);
    const auto &s = Heaven::stars();
    const int k = (int)(std::upper_bound(s.begin(), s.end(), all ? lim : std::min(lim, 3.5f), [](float a, const Heaven::Star &b) { return a < b.mag; }) - s.begin());
    if (k && lim > -1.5f) glDrawArrays(GL_POINTS, 0, k);
    glBindVertexArray(wVao);
    glDrawArrays(GL_POINTS, 0, wander);
    glDisable(GL_PROGRAM_POINT_SIZE), glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
  }
  static void common_(Prog &p, vec3 cam, float w, float h) {
    p.use();
    p.v3("uCam", cam);
    p.v2("uRes", w, h);
  }
};
