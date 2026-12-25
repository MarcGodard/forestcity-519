// CoreGraphics + CoreText subset on Cairo + FreeType.
#include "port.h"

#include <cairo/cairo-ft.h>
#include <cairo/cairo.h>
#ifndef _WIN32
#include <fontconfig/fontconfig.h>
#endif
#include <limits.h>
#include <sys/mman.h>  // on Windows this is where readlink comes from
#include <unistd.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <vector>

const char *const kCTFontAttributeName = "font", *const kCTForegroundColorFromContextAttributeName = "ctx", *const kCFBooleanTrue = "yes";
const int kCFTypeDictionaryKeyCallBacks = 0, kCFTypeDictionaryValueCallBacks = 0;

struct CFStr : CFObj {
  std::string s;
};
struct CTFont : CFObj {
  double size = 0;
  cairo_scaled_font_t *f = nullptr;
  ~CTFont() { cairo_scaled_font_destroy(f); }
};
struct CFAttr : CFObj {
  CTFont *font = nullptr;
  std::string s;
  ~CFAttr() {
    if (font) CFRelease(font);
  }
};
struct CTLine : CFObj {
  CTFont *font = nullptr;
  std::vector<cairo_glyph_t> g;
  double w = 0;
  ~CTLine() { CFRelease(font); }
};
void CFRelease(CFTypeRef o) {
  if (o && --o->refs == 0) delete o;
}
void CFRelease(CFStringRef o) { CFRelease((CFTypeRef)o); }
void CFRelease(CTFontRef o) { CFRelease((CFTypeRef)o); }
void CFRelease(CTLineRef o) { CFRelease((CFTypeRef)o); }
void CFRelease(CFAttributedStringRef o) { CFRelease((CFTypeRef)o); }

CFStringRef CFStringCreateWithCString(void *, const char *s, int) {
  CFStr *r = new CFStr;
  r->s = s;
  return r;
}
CFDictionaryRef CFDictionaryCreate(void *, const void **, const void **v, int, const int *, const int *) {
  CFAttr *a = new CFAttr;
  a->font = (CTFont *)v[0];
  a->font->refs++;
  return a;
}
CFAttributedStringRef CFAttributedStringCreate(void *, CFStringRef s, CFDictionaryRef d) {
  CFAttr *a = new CFAttr;
  a->font = d->font;
  a->font->refs++;
  a->s = s->s;
  return a;
}

// ---- fonts ----
static std::string fontDir() {  // next to program, else next to this source
  char b[PATH_MAX];
  const ssize_t n = readlink("/proc/self/exe", b, sizeof b - 1);
  std::string d = n > 0 ? std::string(b, n) : "";
  d = d.substr(0, d.rfind('/')) + "/linux/fonts/";
  if (!access(d.c_str(), R_OK)) return d;
  const std::string src = __FILE__;
  return src.substr(0, src.rfind('/') + 1) + "fonts/";
}
static cairo_font_face_t *face(const std::string &name) {
  static std::mutex m;
  static std::map<std::string, cairo_font_face_t *> have;
  std::lock_guard<std::mutex> l(m);
  auto it = have.find(name);
  if (it != have.end()) return it->second;
  static const struct {
    const char *mac, *file, *family;
  } K[] = {{"HelveticaNeue-CondensedBlack", "BarlowCondensed-ExtraBold.ttf", 0},
           {"HelveticaNeue-CondensedBold", "BarlowCondensed-Bold.ttf", 0},
           {"DINCondensed-Bold", "BarlowCondensed-Bold.ttf", 0},
           {"Futura-CondensedExtraBold", "BarlowCondensed-Black.ttf", 0},
           {"Impact", "Anton-Regular.ttf", 0},
           {"MarkerFelt-Wide", "PermanentMarker-Regular.ttf", 0},
           {"Copperplate-Bold", "MarcellusSC-Regular.ttf", 0},
           {"BrushScriptMT", "KaushanScript-Regular.ttf", 0},
           {"Rockwell-Bold", "Arvo-Bold.ttf", 0},
           {"Chalkduster", "CabinSketch-Bold.ttf", 0},
           {"SnellRoundhand-Black", "Pacifico-Regular.ttf", 0},
           {"ChalkboardSE-Bold", "LuckiestGuy-Regular.ttf", 0},
           {"ArialRoundedMTBold", "VarelaRound-Regular.ttf", 0},
           {"Avenir-Heavy", "Poppins-SemiBold.ttf", 0},
           {"Avenir-Light", "Poppins-Light.ttf", 0},
           {"Baskerville-SemiBold", "CrimsonText-SemiBold.ttf", 0},
           {"Phosphate-Solid", "StardosStencil-Bold.ttf", 0},
           {"Luminari-Regular", "MedievalSharp.ttf", 0},
           {"Didot-Bold", "AbrilFatface-Regular.ttf", 0},
           {"Menlo-Bold", 0, "DejaVu Sans Mono:bold"},
           {"Helvetica-Bold", 0, "Liberation Sans,Nimbus Sans,Arial:bold"}};
  const char *file = nullptr, *fam = "sans:bold";
  for (auto &k : K)
    if (name == k.mac) {
      file = k.file;
      if (k.family) fam = k.family;
    }
  std::string path = file ? fontDir() + file : "";
  if (file && access(path.c_str(), R_OK)) {
    fprintf(stderr, "font missing: %s\n", path.c_str());
    file = nullptr;
  }
  int index = 0;
#ifdef _WIN32
  if (!file) path = std::string(getenv("SystemRoot") ? getenv("SystemRoot") : "C:/Windows") + (name == "Menlo-Bold" ? "/Fonts/consolab.ttf" : "/Fonts/arialbd.ttf");
#else
  if (!file) {
    FcPattern *p = FcNameParse((const FcChar8 *)fam);
    FcConfigSubstitute(nullptr, p, FcMatchPattern);
    FcDefaultSubstitute(p);
    FcResult res;
    FcPattern *q = FcFontMatch(nullptr, p, &res);
    FcChar8 *f = nullptr;
    if (q && FcPatternGetString(q, FC_FILE, 0, &f) == FcResultMatch) path = (const char *)f;
    if (q) FcPatternGetInteger(q, FC_INDEX, 0, &index);
    if (q) FcPatternDestroy(q);
    FcPatternDestroy(p);
  }
#endif
  static FT_Library lib;
  if (!lib) FT_Init_FreeType(&lib);
  FT_Face ft = nullptr;
  if (FT_New_Face(lib, path.c_str(), index, &ft)) {
    fprintf(stderr, "cannot load font %s for %s\n", path.c_str(), name.c_str());
    exit(1);
  }
  return have[name] = cairo_ft_font_face_create_for_ft_face(ft, FT_LOAD_NO_HINTING);
}
CTFontRef CTFontCreateWithName(CFStringRef name, double size, const void *) {
  CTFont *f = new CTFont;
  f->size = size = std::max(size, .01);
  cairo_matrix_t fm, id;
  cairo_matrix_init(&fm, size, 0, 0, -size, 0, 0);  // y up
  cairo_matrix_init_identity(&id);
  cairo_font_options_t *o = cairo_font_options_create();
  cairo_font_options_set_hint_style(o, CAIRO_HINT_STYLE_NONE);
  cairo_font_options_set_hint_metrics(o, CAIRO_HINT_METRICS_OFF);
  f->f = cairo_scaled_font_create(face(name->s), &fm, &id, o);
  cairo_font_options_destroy(o);
  return f;
}
static std::vector<cairo_glyph_t> shape(CTFont *f, const char *s, int n, double *w) {
  cairo_glyph_t *g = nullptr;
  int k = 0;
  std::vector<cairo_glyph_t> r;
  if (cairo_scaled_font_text_to_glyphs(f->f, 0, 0, s, n, &g, &k, nullptr, nullptr, nullptr) == CAIRO_STATUS_SUCCESS) r.assign(g, g + k);
  if (w) {
    cairo_text_extents_t e{};
    if (k) cairo_scaled_font_glyph_extents(f->f, g, k, &e);
    *w = e.x_advance;
  }
  cairo_glyph_free(g);
  return r;
}
double CTFontGetCapHeight(CTFontRef f) {
  cairo_text_extents_t e;
  cairo_scaled_font_text_extents(f->f, "H", &e);
  return e.height;
}
bool CTFontGetGlyphsForCharacters(CTFontRef f, const UniChar *u, CGGlyph *g, long n) {  // up to U+07FF
  for (long i = 0; i < n; i++) {
    const char c[2] = {(char)(u[i] < 128 ? u[i] : 0xc0 | u[i] >> 6), (char)(0x80 | (u[i] & 0x3f))};
    auto v = shape(f, c, u[i] < 128 ? 1 : 2, nullptr);
    g[i] = v.empty() ? 0 : (CGGlyph)v[0].index;
  }
  return true;
}
CGRect CTFontGetBoundingRectsForGlyphs(CTFontRef f, int, const CGGlyph *g, CGRect *r, long n) {
  for (long i = 0; i < n; i++) {
    cairo_glyph_t q{g[i], 0, 0};
    cairo_text_extents_t e;
    cairo_scaled_font_glyph_extents(f->f, &q, 1, &e);
    r[i] = CGRectMake(e.x_bearing, e.y_bearing, e.width, e.height);  // font matrix is y up, so bearing is bottom edge
  }
  return n ? r[0] : CGRect{};
}
double CTFontGetAdvancesForGlyphs(CTFontRef f, int, const CGGlyph *g, CGSize *a, long n) {
  double s = 0;
  for (long i = 0; i < n; i++) {
    cairo_glyph_t q{g[i], 0, 0};
    cairo_text_extents_t e;
    cairo_scaled_font_glyph_extents(f->f, &q, 1, &e);
    a[i] = {e.x_advance, 0};
    s += e.x_advance;
  }
  return s;
}
CTLineRef CTLineCreateWithAttributedString(CFAttributedStringRef a) {
  CTLine *l = new CTLine;
  l->font = a->font;
  l->font->refs++;
  l->g = shape(a->font, a->s.c_str(), (int)a->s.size(), &l->w);
  return l;
}
double CTLineGetTypographicBounds(CTLineRef l, double *, double *, double *) { return l->w; }

// ---- pictures ----
struct State {
  double fill[4] = {0, 0, 0, 1}, stroke[4] = {0, 0, 0, 1};
  bool clear = false;
  int text = kCGTextFill;
};
struct CGCtx {
  cairo_t *c;
  cairo_surface_t *s;
  uint8_t *px;
  size_t w, h, stride;
  bool gray;
  double tx = 0, ty = 0;
  State st;
  std::vector<State> stack;
};
CGContextRef CGBitmapContextCreate(void *px, size_t w, size_t h, size_t, size_t stride, CGColorSpaceRef cs, int) {
  CGCtx *g = new CGCtx;
  g->px = (uint8_t *)px;
  g->w = w;
  g->h = h;
  g->stride = stride;
  g->gray = cs == 1;
  // gray strides need not be multiple of 4, which Cairo wants: own surface, copied at release
  g->s = g->gray ? cairo_image_surface_create(CAIRO_FORMAT_A8, (int)w, (int)h)
                 : cairo_image_surface_create_for_data(g->px, CAIRO_FORMAT_ARGB32, (int)w, (int)h, (int)stride);
  g->c = cairo_create(g->s);
  cairo_translate(g->c, 0, (double)h);
  cairo_scale(g->c, 1, -1);
  cairo_set_line_width(g->c, 1);
  cairo_set_tolerance(g->c, .05);
  return g;
}
void CGContextRelease(CGContextRef g) {
  if (!g) return;
  if (cairo_status(g->c)) fprintf(stderr, "paint: %s\n", cairo_status_to_string(cairo_status(g->c)));
  cairo_surface_flush(g->s);
  if (g->gray)
    for (size_t y = 0; y < g->h; y++)
      memcpy(g->px + y * g->stride, cairo_image_surface_get_data(g->s) + y * cairo_image_surface_get_stride(g->s), g->w);
  cairo_destroy(g->c);
  cairo_surface_destroy(g->s);
  delete g;
}
// Cairo keeps BGRA, atlas wants RGBA: red and blue swap in colour, not in pixels.
static void ink(CGCtx *g, const double *k, bool stroke) {
  auto go = [&](bool keep) {
    if (stroke)
      keep ? cairo_stroke_preserve(g->c) : cairo_stroke(g->c);
    else
      keep ? cairo_fill_preserve(g->c) : cairo_fill(g->c);
  };
  if (g->st.clear) {
    cairo_set_operator(g->c, CAIRO_OPERATOR_DEST_OUT);
    cairo_set_source_rgba(g->c, 0, 0, 0, 1);
    go(false);
  } else if (g->gray) {  // A8 has no black: take away, then add light
    const double v = k[0] * .299 + k[1] * .587 + k[2] * .114;
    cairo_set_operator(g->c, CAIRO_OPERATOR_DEST_OUT);
    cairo_set_source_rgba(g->c, 0, 0, 0, k[3]);
    go(true);
    cairo_set_operator(g->c, CAIRO_OPERATOR_ADD);
    cairo_set_source_rgba(g->c, 0, 0, 0, k[3] * v);
    go(false);
  } else {
    cairo_set_operator(g->c, CAIRO_OPERATOR_OVER);
    cairo_set_source_rgba(g->c, k[2], k[1], k[0], k[3]);
    go(false);
  }
}
void CGContextSaveGState(CGContextRef g) {
  cairo_save(g->c);
  g->stack.push_back(g->st);
}
void CGContextRestoreGState(CGContextRef g) {
  cairo_restore(g->c);
  g->st = g->stack.back();
  g->stack.pop_back();
}
void CGContextTranslateCTM(CGContextRef g, double x, double y) { cairo_translate(g->c, x, y); }
void CGContextScaleCTM(CGContextRef g, double x, double y) {
  if (x && y) cairo_scale(g->c, x, y);
}
void CGContextRotateCTM(CGContextRef g, double a) { cairo_rotate(g->c, a); }
static void put(double *k, double r, double g, double b, double a) { k[0] = r, k[1] = g, k[2] = b, k[3] = a; }
void CGContextSetRGBFillColor(CGContextRef c, double r, double g, double b, double a) { put(c->st.fill, r, g, b, a); }
void CGContextSetRGBStrokeColor(CGContextRef c, double r, double g, double b, double a) { put(c->st.stroke, r, g, b, a); }
void CGContextSetGrayFillColor(CGContextRef c, double v, double a) { put(c->st.fill, v, v, v, a); }
void CGContextSetLineWidth(CGContextRef g, double w) { cairo_set_line_width(g->c, w); }
void CGContextSetLineCap(CGContextRef g, int k) { cairo_set_line_cap(g->c, (cairo_line_cap_t)k); }
void CGContextSetLineJoin(CGContextRef g, int k) { cairo_set_line_join(g->c, (cairo_line_join_t)k); }
void CGContextSetBlendMode(CGContextRef g, int m) { g->st.clear = m == kCGBlendModeClear; }
static void rect(CGCtx *g, CGRect r) {
  cairo_new_path(g->c);
  cairo_rectangle(g->c, r.origin.x, r.origin.y, r.size.width, r.size.height);
}
static void oval(CGCtx *g, CGRect r) {
  cairo_new_path(g->c);
  if (r.size.width == 0 || r.size.height == 0) return;  // zero scale would poison context
  cairo_save(g->c);
  cairo_translate(g->c, r.origin.x + r.size.width * .5, r.origin.y + r.size.height * .5);
  cairo_scale(g->c, fabs(r.size.width) * .5, fabs(r.size.height) * .5);
  cairo_arc(g->c, 0, 0, 1, 0, 2 * M_PI);
  cairo_close_path(g->c);
  cairo_restore(g->c);
}
void CGContextFillRect(CGContextRef g, CGRect r) { rect(g, r), ink(g, g->st.fill, false); }
void CGContextStrokeRect(CGContextRef g, CGRect r) { rect(g, r), ink(g, g->st.stroke, true); }
void CGContextClearRect(CGContextRef g, CGRect r) {
  const bool was = g->st.clear;
  g->st.clear = true;
  CGContextFillRect(g, r);
  g->st.clear = was;
}
void CGContextFillEllipseInRect(CGContextRef g, CGRect r) { oval(g, r), ink(g, g->st.fill, false); }
void CGContextStrokeEllipseInRect(CGContextRef g, CGRect r) { oval(g, r), ink(g, g->st.stroke, true); }
void CGContextClipToRect(CGContextRef g, CGRect r) { rect(g, r), cairo_clip(g->c); }
void CGContextMoveToPoint(CGContextRef g, double x, double y) { cairo_move_to(g->c, x, y); }
void CGContextAddLineToPoint(CGContextRef g, double x, double y) { cairo_line_to(g->c, x, y); }
void CGContextAddQuadCurveToPoint(CGContextRef g, double cx, double cy, double x, double y) {
  double a, b;
  cairo_get_current_point(g->c, &a, &b);
  cairo_curve_to(g->c, a + (cx - a) * 2 / 3, b + (cy - b) * 2 / 3, x + (cx - x) * 2 / 3, y + (cy - y) * 2 / 3, x, y);
}
void CGContextClosePath(CGContextRef g) { cairo_close_path(g->c); }
void CGContextFillPath(CGContextRef g) { ink(g, g->st.fill, false); }
void CGContextStrokePath(CGContextRef g) { ink(g, g->st.stroke, true); }
void CGContextSetTextMatrix(CGContextRef, int) {}
void CGContextSetTextDrawingMode(CGContextRef g, int m) { g->st.text = m; }
void CGContextSetTextPosition(CGContextRef g, double x, double y) { g->tx = x, g->ty = y; }
static void glyphs(CGCtx *g, CTFont *f, const cairo_glyph_t *q, int n) {
  if (n <= 0) return;
  cairo_new_path(g->c);
  cairo_matrix_t fm;
  cairo_matrix_init(&fm, f->size, 0, 0, -f->size, 0, 0);
  cairo_save(g->c);
  cairo_set_font_face(g->c, cairo_scaled_font_get_font_face(f->f));
  cairo_set_font_matrix(g->c, &fm);
  cairo_font_options_t *o = cairo_font_options_create();
  cairo_scaled_font_get_font_options(f->f, o);
  cairo_set_font_options(g->c, o);
  cairo_font_options_destroy(o);
  auto path = [&] { cairo_glyph_path(g->c, q, n); };
  path();
  ink(g, g->st.fill, false);
  if (g->st.text == kCGTextFillStroke) {
    path();
    ink(g, g->st.stroke, true);
  }
  cairo_restore(g->c);
}
void CTFontDrawGlyphs(CTFontRef f, const CGGlyph *g, const CGPoint *p, size_t n, CGContextRef c) {
  std::vector<cairo_glyph_t> q(n);
  for (size_t i = 0; i < n; i++) q[i] = {g[i], p[i].x, p[i].y};
  glyphs(c, f, q.data(), (int)n);
}
void CTLineDraw(CTLineRef l, CGContextRef c) {
  std::vector<cairo_glyph_t> q = l->g;
  for (auto &g : q) g.x += c->tx, g.y += c->ty;
  glyphs(c, l->font, q.data(), (int)q.size());
}
