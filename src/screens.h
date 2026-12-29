// ============================================================================
//  THREE SCREENS, AND WHAT HE HAS SET FOR THEM AND FOR A HEADSET
//     One wide window over three monitors, each with a perspective of its own:
//     as if they were windows to the city, standing round him the way they do
//     on his desk. Kept in views.txt beside the saved games, since it belongs
//     to the desk. Nothing here does anything until it is turned on.
// ============================================================================
struct Views {
  // a headset
  int vr = 0, steady = 1, foot = 1, ride = 0, turn = 0, narrow = 1, sheet = 1, up = 0, ahead = 0;  // steady: the horizon stays level. foot, ride: 1 through his own eyes. turn: 0 by 30 degrees, 1 by 45, 2 smoothly. up, ahead: cm
  int busy = 0;  // while a headset is being started. Still there at the next start: the game went down over it, and leaves it alone
  // three screens
  int three = 0, wide = 60, away = 65, angle = 50, edge = 10, real = 1;  // cm, cm, degrees, mm between picture and rim; real: behind the wheel in true size
  std::string file, said;
  struct Number {
    const char *w;
    int *v, lo, hi, step;
  };
  std::vector<Number> all() {
    return {{"vr", &vr, 0, 1, 1}, {"steady", &steady, 0, 1, 1}, {"foot", &foot, 0, 1, 1}, {"ride", &ride, 0, 1, 1}, {"turn", &turn, 0, 2, 1}, {"narrow", &narrow, 0, 1, 1}, {"sheet", &sheet, 0, 2, 1},
            {"up", &up, -20, 20, 1}, {"ahead", &ahead, -20, 20, 1}, {"starting", &busy, 0, 1, 1},
            {"three", &three, 0, 1, 1}, {"width", &wide, 30, 200, 1}, {"distance", &away, 30, 300, 1}, {"angle", &angle, 0, 75, 1}, {"edge", &edge, 0, 60, 1}, {"real", &real, 0, 1, 1}};
  }
  void open(const std::string &dir) {
    file = dir.empty() ? "" : dir + "/views.txt";
    FILE *f = file.empty() ? nullptr : fopen(file.c_str(), "r");
    char l[200], w[40];
    int v = 0;
    while (f && fgets(l, sizeof l, f))
      if (sscanf(l, "%39s %d", w, &v) == 2)
        for (auto &q : all())
          if (!strcmp(q.w, w)) *q.v = std::max(q.lo, std::min(q.hi, v));
    if (f) fclose(f);
    if (busy) vr = busy = 0, said = "VR was turned off: the last start with the headset did not come to an end.", save();
#ifndef PORTED
    vr = 0;
#endif
  }
  void save() {
    if (file.empty()) return;
    const std::string part = file + ".part";
    FILE *f = fopen(part.c_str(), "w");
    if (!f) return;
    fprintf(f, "FOREST CITY VIEWS 1\n");
    for (auto &q : all()) fprintf(f, "%s %d\n", q.w, *q.v);
    const bool ok = !ferror(f);
    if (!fclose(f) && ok) rename(part.c_str(), file.c_str());
  }

  // ---- three screens ----
  bool now = false;  // in this picture
  // A third of the window is a screen: narrower than one and a half times its height it cannot be three.
  bool fits(int pw, int ph) const { return three && pw >= ph * 3 / 2; }
  float across(float x) const { return now ? x * 3 - 1 : x; }  // share of the window to share of the middle one, for the mouse
  static vec3 upOf(const View &v, vec3 f) { return v.roll != 0 ? qrot(qaxis(f, v.roll), v.up) : v.up; }
  // Where the three stand: x to the right, z ahead, in metres from the eye. seat: behind the wheel, where a dashboard has a size he knows.
  void lenses(const View &v, int pw, int ph, bool seat) const {
    const int w = pw / 3;
    const vec3 f = norm(v.at - v.eye), rt = norm(cross(f, upOf(v, f))), up = cross(rt, f);
    const float W = wide * .01f, H = W * ph / w, b = edge * .001f, a = angle * PI / 180;
    const float D = seat && real ? away * .01f : H * .5f / tanf(v.fov * .5f);  // else he sits where the camera of the game has its usual angle, and the side screens go along
    R.lenses.assign(3, Facet());
    for (int i = 0; i < 3; i++) {
      Facet &q = R.lenses[i];
      q.eye = v.eye, q.up = up, q.w = w, q.h = ph;
      if (!i) {
        q.fwd = f, q.right = rt, q.x = w;
        q.r = W * .5f / D, q.l = -q.r, q.u = H * .5f / D, q.d = -q.u;
        continue;
      }
      const float s = i == 1 ? -1 : 1, c = cosf(a), n = sinf(a), hx = W * .5f + b;  // the hinge between two frames, mirrored for the left
      const float d = std::max(.02f, hx * n + D * c), in = (hx * c - D * n + b) / d, out = in + W / d;
      q.fwd = rt * (s * n) + f * c, q.right = rt * c - f * (s * n), q.x = i == 1 ? 0 : 2 * w;
      q.l = s > 0 ? in : -out, q.r = s > 0 ? out : -in, q.u = H * .5f / d, q.d = -q.u;
    }
    R.most = 3;
  }
  // Tangent of the angle from straight ahead beyond which none of them shows anything.
  static float reach() {
    float m = 0;
    const vec3 f = R.lenses[0].fwd;
    for (const Facet &q : R.lenses)
      for (int k = 0; k < 4; k++) m = std::max(m, acosf(clampf(dot(norm(q.fwd + q.right * (k & 1 ? q.r : q.l) + q.up * (k & 2 ? q.u : q.d)), f), -1, 1)));
    return tanf(std::min(m + .03f, 1.53f));
  }
};
static Views views;

// What is written, on a sheet of its own: for the middle one of three screens, and for the window beside a headset.
struct Pane {
  GLuint fb = 0, tex = 0, vao = 0;
  int w = 0, h = 0;
  Prog prog;
  GLuint take(int w_, int h_) {
    if (w_ != w || h_ != h || !fb) {
      if (tex) glDeleteTextures(1, &tex);
      if (!fb) glGenFramebuffers(1, &fb);
      w = w_, h = h_;
      tex = makeTex(w, h, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
      glBindFramebuffer(GL_FRAMEBUFFER, fb);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    }
    wipe(fb, 0, 0, w, h, 0);
    return fb;
  }
  static void wipe(GLuint fb, int x, int y, int w, int h, float a) {
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glViewport(x, y, w, h);
    glEnable(GL_SCISSOR_TEST), glScissor(x, y, w, h);
    glClearColor(0, 0, 0, a), glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
  }
  // Lays a picture into that part of fb. k: so much of its width and height, m: from around there. linear: the card turns its colours into light as it reads them, and here they have to be colours again.
  void lay(GLuint what, GLuint to, int x, int y, int w, int h, bool glass, vec2 k = {1, 1}, vec2 m = {.5f, .5f}, bool linear = false) {
    if (!prog.id) prog = makeProg("sheet", "uniform vec4 uAt; out vec2 vU; void main(){ vec2 p=vec2(gl_VertexID&1,gl_VertexID>>1); vU=(p-.5)*uAt.xy+uAt.zw; gl_Position=vec4(p*2.-1.,0.,1.); }",
                                  "in vec2 vU; out vec4 o; uniform sampler2D uPic; uniform float uLin; void main(){ o=texture(uPic,vU); if(uLin>.5) o.rgb=mix(o.rgb*12.92,1.055*pow(max(o.rgb,vec3(1e-5)),vec3(1./2.4))-.055,step(.0031308,o.rgb)); }", "", false, false);
    if (!vao) glGenVertexArrays(1, &vao);
    glBindFramebuffer(GL_FRAMEBUFFER, to);
    glViewport(x, y, w, h);
    glDisable(GL_DEPTH_TEST);
    if (glass) glEnable(GL_BLEND), glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    else glDisable(GL_BLEND);
    prog.use(), prog.i("uPic", TU_A);
    glUniform4f(prog.u("uAt"), k.x, k.y, m.x, m.y), prog.f("uLin", linear);
    Renderer::tex(TU_A, GL_TEXTURE_2D, what);
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glDisable(GL_BLEND);
  }
};
