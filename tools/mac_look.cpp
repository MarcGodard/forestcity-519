// Draws one place on a Mac without a window, saves it and counts broken numbers behind each step of the picture. Run from the repository: mac_look x z yaw hour day-of-month
#define GAME_TEST
#include "gridlock.cpp"
#include <OpenGL/OpenGL.h>
static const int W0 = 1440, H0 = 810;
static GLuint fb, col, dep;
static void count(const char *what, const Target &t, int ch) {
  if (!t.tex) return (void)printf("  %s: none\n", what);
  std::vector<float> px((size_t)t.w * t.h * 4);
  glBindTexture(GL_TEXTURE_2D, t.tex);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_FLOAT, px.data());
  long nan = 0, inf = 0, big = 0, neg = 0, black = 0;
  float top = 0;
  for (size_t i = 0; i < px.size(); i += 4) {
    bool n = false, f = false, b = false, m = false;
    for (int c = 0; c < ch; c++) {
      uint32_t u;
      memcpy(&u, &px[i + c], 4);
      const bool e = (u & 0x7f800000) == 0x7f800000;
      n |= e && (u & 0x7fffff), f |= e && !(u & 0x7fffff);
      if (!e) b |= px[i + c] > 20, m |= px[i + c] < -.001f, top = std::max(top, px[i + c]);
    }
    nan += n, inf += f, big += b, neg += m;
  }
  printf("  %-8s %4d x %4d  no number %ld, endless %ld, over 20 %ld, below 0 %ld, highest %.3g\n", what, t.w, t.h, nan, inf, big, neg, top);
}
static void save(const char *name) {
  std::vector<uint8_t> px((size_t)W0 * H0 * 3);
  glBindFramebuffer(GL_READ_FRAMEBUFFER, fb);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, W0, H0, GL_RGB, GL_UNSIGNED_BYTE, px.data());
  if (FILE *o = fopen(name, "wb")) {
    fprintf(o, "P6 %d %d 255\n", W0, H0);
    for (int r = H0 - 1; r >= 0; r--) fwrite(&px[(size_t)r * W0 * 3], 3, W0, o);
    fclose(o);
  }
}
int main(int argc, char **argv) {
  setvbuf(stdout, nullptr, _IONBF, 0);
  CGLPixelFormatAttribute hard[] = {kCGLPFAOpenGLProfile, (CGLPixelFormatAttribute)0x4100, kCGLPFAColorSize, (CGLPixelFormatAttribute)24, kCGLPFAAccelerated, (CGLPixelFormatAttribute)0};
  CGLPixelFormatObj pf = nullptr;
  GLint n = 0;
  CGLError e = CGLChoosePixelFormat(hard, &pf, &n);
  if (e || !pf) {
    printf("no graphics chip: %s\n", CGLErrorString(e));
    hard[4] = (CGLPixelFormatAttribute)0;
    if (CGLChoosePixelFormat(hard, &pf, &n) || !pf) return printf("no OpenGL 4.1\n"), 1;
  }
  CGLContextObj ctx = nullptr;
  CGLCreateContext(pf, nullptr, &ctx);
  CGLSetCurrentContext(ctx);
  printf("card: %s, %s\n", glGetString(GL_RENDERER), glGetString(GL_VERSION));
  GLuint vao;
  glGenVertexArrays(1, &vao), glBindVertexArray(vao);
  glGenFramebuffers(1, &fb), glGenRenderbuffers(1, &col), glGenRenderbuffers(1, &dep);
  glBindFramebuffer(GL_FRAMEBUFFER, fb);
  glBindRenderbuffer(GL_RENDERBUFFER, col), glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, W0, H0), glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, col);
  glBindRenderbuffer(GL_RENDERBUFFER, dep), glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, W0, H0), glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, dep);
  char city[] = "london-on", *args[] = {argv[0], city, nullptr};
  chooseCity(2, args);
  saves.open(""), net.open(""), rims.open(""), views.open("");
  saves.told = true, weather.still = 1;
  const double t0 = now();
  game.init();
  printf("ready after %.1f s\n", now() - t0);
  front.leave();
  front.title = false;
  game.mode = Game::PLAY;
  const float x = argc > 1 ? atof(argv[1]) : -83, z = argc > 2 ? atof(argv[2]) : -528, yaw = (argc > 3 ? atof(argv[3]) : 90) * PI / 180, hour = argc > 4 ? atof(argv[4]) : 17.17f;
  struct Try { const char *name; unsigned off; } tries[] = {{"all", 0}, {"no-reflections", Cost::SCREEN}, {"no-shade", Cost::SHADE}, {"no-glass", Cost::GLASS}, {"no-cars", Cost::CARS}, {"no-shadows", Cost::SHADOWS}, {"again", 0}};
  gEnv.day = Env::dayOf(2026, 12, argc > 5 ? atoi(argv[5]) : 29);
  gEnv.hour = hour;
  R.sharpness(1), R.lite = false, R.budget = 1e6f, R.calm = 0;
  player.toFoot({x, gTown.lift(x, z), z}, yaw);
  mcam.yaw = yaw;
  ::W.stream(hero.p, {0, 0, 0}, true);
  View v;
  for (int i = 0; i < 90; i++) game.in = Input(), v = game.advance(1 / 60.f, true), gEnv.hour = hour;
  for (auto &t : tries) {
    Cost::off = t.off;
    R.lite = false, R.sharpness(1), R.budget = 1e6f;
    const double a = now();
    for (int i = 0; i < 12; i++) game.in = Input(), v = game.advance(1 / 60.f, true), gEnv.hour = hour, game.draw(v, 1 / 60.f, fb, W0, H0, 1), glFinish();
    printf("%s: %.0f ms a picture, at %.0f %.0f, day %d hour %.1f snow %.2f wet %.2f, mistake %x\n", t.name, (now() - a) / 12 * 1000, hero.p.x, hero.p.z, gEnv.day, gEnv.hour, gEnv.snow, gEnv.wet, glGetError());
    count("scene", R.hdr, 4), count("reflect", R.ssrT, 4), count("air", R.airT, 3), count("shade", R.aoT, 1), count("shade 2", R.aoB, 2), count("bloom", R.bloom[0], 3), count("eye", R.eyeT, 2), count("depth", R.zT, 1);
    save(fmt("%s.ppm", t.name).c_str());
  }
  fflush(stdout);
  _exit(0);
}
