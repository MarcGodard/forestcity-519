// Window, keys, mouse: X11 + GLX + XInput2 (XWayland serves these on Wayland).
#include "port.h"

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/glx.h>
#include <X11/XKBlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/extensions/XInput2.h>
#include <X11/extensions/Xfixes.h>
#include <X11/extensions/Xrandr.h>
#include <X11/keysym.h>
#include <cairo.h>
#include <locale.h>
#include <time.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <vector>

static Display *D;
static Window W;
static GLXContext C;
static GLXFBConfig F;
static VisualID V;
static Atom aDelete, aState, aFull, aMaxV, aMaxH, aClip, aText, aHere;
std::string platPasted;
static XIC ic;
static bool typing = false;
static int W_ = 1, H_ = 1, xi = -1;
static bool focus = false, visible = true, mapped = false, grabbed = false;
static double back = -1;  // when focus came
static std::deque<PlatEvent> Q;

// evdev code -> macOS virtual key code, by place on board
static int macKey(int e) {
  static const short K[][2] = {
      {1, 53},  {2, 18},  {3, 19},  {4, 20},  {5, 21},  {6, 23},  {7, 22},  {8, 26},  {9, 28},  {10, 25}, {11, 29}, {12, 27}, {13, 24}, {14, 51},
      {15, 48}, {16, 12}, {17, 13}, {18, 14}, {19, 15}, {20, 17}, {21, 16}, {22, 32}, {23, 34}, {24, 31}, {25, 35}, {26, 33}, {27, 30}, {28, 36},
      {30, 0},  {31, 1},  {32, 2},  {33, 3},  {34, 5},  {35, 4},  {36, 38}, {37, 40}, {38, 37}, {39, 41}, {40, 39}, {41, 50}, {43, 42}, {44, 6},
      {45, 7},  {46, 8},  {47, 9},  {48, 11}, {49, 45}, {50, 46}, {51, 43}, {52, 47}, {53, 44}, {57, 49}, {96, 76}, {103, 126}, {108, 125},
      {105, 123}, {106, 124}, {42, 128}, {54, 128}, {29, 129}, {97, 129}};
  for (auto &k : K)
    if (k[0] == e) return k[1];
  return -1;
}
double platNow() {
  timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec + t.tv_nsec * 1e-9;
}
double platHz() {
  double hz = 60;
  int n = 0;
  Window ch;
  int wx = 0, wy = 0;
  XTranslateCoordinates(D, W, DefaultRootWindow(D), W_ / 2, H_ / 2, &wx, &wy, &ch);
  if (XRRScreenResources *r = XRRGetScreenResourcesCurrent(D, DefaultRootWindow(D))) {
    for (int i = 0; i < r->ncrtc; i++)
      if (XRRCrtcInfo *c = XRRGetCrtcInfo(D, r, r->crtcs[i])) {
        if (c->mode && ((wx >= c->x && wx < c->x + (int)c->width && wy >= c->y && wy < c->y + (int)c->height) || !n))
          for (int m = 0; m < r->nmode; m++)
            if (r->modes[m].id == c->mode && r->modes[m].hTotal && r->modes[m].vTotal) {
              hz = (double)r->modes[m].dotClock / ((double)r->modes[m].hTotal * r->modes[m].vTotal);
              n++;
            }
        XRRFreeCrtcInfo(c);
      }
    XRRFreeScreenResources(r);
  }
  return hz;
}
// No window at all: draws into memory, for tools/shot.sh. Needs no display.
bool platHidden(int w, int h, bool last) {
  W_ = w;
  H_ = h;
  auto list = (PFNEGLQUERYDEVICESEXTPROC)eglGetProcAddress("eglQueryDevicesEXT");
  auto show = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
  EGLDeviceEXT dev[8];
  EGLint n = 0, k = 0;
  if (!list || !show || !list(8, dev, &n)) return false;
  for (int i = 0; i < n; i++) {
    EGLDisplay d = show(EGL_PLATFORM_DEVICE_EXT, dev[i], nullptr);
    if (!d || !eglInitialize(d, nullptr, nullptr) || !eglBindAPI(EGL_OPENGL_API)) continue;
    const EGLint fa[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_NONE};
    const EGLint sa[] = {EGL_WIDTH, w, EGL_HEIGHT, h, EGL_NONE};
    const char *can = eglQueryString(d, EGL_EXTENSIONS);
    const bool low = last && can && strstr(can, "EGL_IMG_context_priority");
    const EGLint ca[] = {EGL_CONTEXT_MAJOR_VERSION, 4, EGL_CONTEXT_MINOR_VERSION, 1, EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, low ? EGL_CONTEXT_PRIORITY_LEVEL_IMG : EGL_NONE, EGL_CONTEXT_PRIORITY_LOW_IMG, EGL_NONE};
    EGLConfig c;
    if (!eglChooseConfig(d, fa, &c, 1, &k) || !k) continue;
    EGLSurface f = eglCreatePbufferSurface(d, c, sa);
    EGLContext x = eglCreateContext(d, c, EGL_NO_CONTEXT, ca);
    if (x && f && eglMakeCurrent(d, f, f, x)) return true;
  }
  return false;
}
// Xlib's own composing, not the desktop's input method, which would sit between the keys and the game.
static void context() {
  setlocale(LC_CTYPE, "");
  XSetLocaleModifiers("@im=none");
  XIM im = XOpenIM(D, nullptr, nullptr, nullptr);
  if (im) ic = XCreateIC(im, XNInputStyle, XIMPreeditNothing | XIMStatusNothing, XNClientWindow, W, XNFocusWindow, W, nullptr);
  if (ic) XSetICFocus(ic);
}
// The pine of scripts/icon.png, drawn: a program on Linux carries no picture of its own, and without this the taskbar shows a cog.
static void icon() {
  static const short T[][2] = {{512, 170}, {662, 420}, {602, 420}, {728, 590}, {640, 590}, {792, 760}, {548, 760}, {548, 860},
                               {476, 860}, {476, 760}, {232, 760}, {385, 590}, {297, 590}, {422, 420}, {362, 420}};
  std::vector<unsigned long> all;  // X wants a long for each 32 bits
  for (int n : {16, 24, 32, 48, 64, 128, 256}) {
    std::vector<unsigned> px(n * n);
    cairo_surface_t *f = cairo_image_surface_create_for_data((unsigned char *)px.data(), CAIRO_FORMAT_ARGB32, n, n, n * 4);
    cairo_t *c = cairo_create(f);
    cairo_scale(c, n / 1024., n / 1024.);
    auto plate = [&](double e, double r) {
      cairo_new_path(c);
      for (int k = 0; k < 4; k++) cairo_arc(c, k == 1 || k == 2 ? e + r : 1024 - e - r, k < 2 ? 1024 - e - r : e + r, r, k * M_PI / 2, (k + 1) * M_PI / 2);
      cairo_close_path(c);
    };
    cairo_set_source_rgb(c, 9 / 255., 58 / 255., 46 / 255.);
    plate(40, 200);
    cairo_fill(c);
    cairo_set_source_rgb(c, 224 / 255., 235 / 255., 230 / 255.);
    if (n >= 48) {  // mud in a small one
      plate(79, 164);
      cairo_set_line_width(c, 14);
      cairo_stroke(c);
    }
    for (auto &p : T) cairo_line_to(c, p[0], p[1]);
    cairo_fill(c);
    cairo_destroy(c);
    cairo_surface_destroy(f);
    all.push_back(n), all.push_back(n);
    for (unsigned p : px) {  // cairo has the colours multiplied by alpha, X does not
      const unsigned a = p >> 24;
      auto up = [&](int s) { return a ? std::min(255u, ((p >> s & 255) * 255 + a / 2) / a) << s : 0; };
      all.push_back(a << 24 | up(16) | up(8) | up(0));
    }
  }
  XChangeProperty(D, W, XInternAtom(D, "_NET_WM_ICON", False), XA_CARDINAL, 32, PropModeReplace, (unsigned char *)all.data(), all.size());
}

bool platOpen(const char *title) {
  D = XOpenDisplay(nullptr);
  if (!D) {
    fprintf(stderr, "Cannot open the X display.\n");
    return false;
  }
  const int S = DefaultScreen(D);
  const int fa[] = {GLX_X_RENDERABLE, True, GLX_DRAWABLE_TYPE, GLX_WINDOW_BIT, GLX_RENDER_TYPE, GLX_RGBA_BIT, GLX_DOUBLEBUFFER, True,
                    GLX_RED_SIZE, 8, GLX_GREEN_SIZE, 8, GLX_BLUE_SIZE, 8, 0};
  int n = 0;
  GLXFBConfig *fc = glXChooseFBConfig(D, S, fa, &n), cfg = nullptr;
  XVisualInfo *vi = nullptr;
  for (int i = 0; i < n && !vi; i++) {  // 24 bit: a 32 bit visual lets desktop show through
    XVisualInfo *v = glXGetVisualFromFBConfig(D, fc[i]);
    if (v && v->depth == 24)
      vi = v, cfg = fc[i];
    else if (v)
      XFree(v);
  }
  if (fc) XFree(fc);
  if (!vi) {
    fprintf(stderr, "No usable OpenGL display mode.\n");
    return false;
  }
  int sw = DisplayWidth(D, S), sh = DisplayHeight(D, S);
  int w = std::min(1440, sw * 92 / 100), h = std::min(w * 9 / 16, sh * 85 / 100);
  w = h * 16 / 9;
  XSetWindowAttributes a{};
  a.colormap = XCreateColormap(D, RootWindow(D, S), vi->visual, AllocNone);
  a.background_pixel = 0;
  a.event_mask = KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask | FocusChangeMask | PropertyChangeMask | StructureNotifyMask |
                 VisibilityChangeMask;
  W = XCreateWindow(D, RootWindow(D, S), 0, 0, w, h, 0, vi->depth, InputOutput, vi->visual, CWColormap | CWBackPixel | CWEventMask, &a);
  W_ = w;
  H_ = h;
  XStoreName(D, W, title);
  XClassHint ch{(char *)"forest-city", (char *)"Forest City"};
  XSetClassHint(D, W, &ch);
  icon();
  XSizeHints sz{};
  sz.flags = PMinSize;
  sz.min_width = 640;
  sz.min_height = 360;
  XSetWMNormalHints(D, W, &sz);
  aDelete = XInternAtom(D, "WM_DELETE_WINDOW", False);
  aState = XInternAtom(D, "_NET_WM_STATE", False);
  aFull = XInternAtom(D, "_NET_WM_STATE_FULLSCREEN", False);
  aMaxV = XInternAtom(D, "_NET_WM_STATE_MAXIMIZED_VERT", False);
  aMaxH = XInternAtom(D, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
  aClip = XInternAtom(D, "CLIPBOARD", False);
  aText = XInternAtom(D, "UTF8_STRING", False);
  aHere = XInternAtom(D, "FOREST_CITY_PASTE", False);
  XSetWMProtocols(D, W, &aDelete, 1);
  auto mk = (PFNGLXCREATECONTEXTATTRIBSARBPROC)glXGetProcAddressARB((const GLubyte *)"glXCreateContextAttribsARB");
  const int ca[] = {GLX_CONTEXT_MAJOR_VERSION_ARB, 4, GLX_CONTEXT_MINOR_VERSION_ARB, 1, GLX_CONTEXT_PROFILE_MASK_ARB, GLX_CONTEXT_CORE_PROFILE_BIT_ARB, 0};
  XSetErrorHandler([](Display *d, XErrorEvent *e) {
    char b[200];
    XGetErrorText(d, e->error_code, b, sizeof b);
    fprintf(stderr, "X11: %s (request %d.%d)\n", b, e->request_code, e->minor_code);
    return 0;
  });
  C = mk ? mk(D, cfg, nullptr, True, ca) : nullptr;
  F = cfg, V = vi->visualid;
  XFree(vi);
  if (!C || !glXMakeCurrent(D, W, C)) {
    fprintf(stderr, "OpenGL 4.1 is not available on this computer.\n");
    return false;
  }
  if (auto si = (PFNGLXSWAPINTERVALEXTPROC)glXGetProcAddressARB((const GLubyte *)"glXSwapIntervalEXT")) si(D, W, 1);
  fprintf(stderr, "OpenGL: %s, %s\n", glGetString(GL_RENDERER), glGetString(GL_VERSION));
  int ev, er, ma = 2, mi = 0;
  if (XQueryExtension(D, "XInputExtension", &xi, &ev, &er) && XIQueryVersion(D, &ma, &mi) == Success) {
    unsigned char m[XIMaskLen(XI_RawMotion)] = {};
    XISetMask(m, XI_RawMotion);
    XIEventMask em{XIAllMasterDevices, sizeof m, m};
    XISelectEvents(D, DefaultRootWindow(D), &em, 1);
  } else
    xi = -1;
  context();
  XkbSetDetectableAutoRepeat(D, True, nullptr);  // held key sends no false releases
  XMapRaised(D, W);
  XFlush(D);
  return true;
}
void platGrab(bool on) {
  if (on == grabbed) return;
  grabbed = on;
  if (on) {
    XFixesHideCursor(D, W);
    XGrabPointer(D, W, True, ButtonPressMask | ButtonReleaseMask | PointerMotionMask, GrabModeAsync, GrabModeAsync, W, None, CurrentTime);
    XWarpPointer(D, None, W, 0, 0, 0, 0, W_ / 2, H_ / 2);
  } else {
    XUngrabPointer(D, CurrentTime);
    XFixesShowCursor(D, W);
  }
  XFlush(D);
}
void platClose() {
  if (!D) return;
  platGrab(false);
  XUnmapWindow(D, W);
  XFlush(D);  // context stays: game's GL objects may still go away after this
}
void platFull() {
  XEvent e{};
  e.xclient.type = ClientMessage;
  e.xclient.window = W;
  e.xclient.message_type = aState;
  e.xclient.format = 32;
  e.xclient.data.l[0] = 2;  // toggle
  e.xclient.data.l[1] = (long)aFull;
  e.xclient.data.l[3] = 1;
  XSendEvent(D, DefaultRootWindow(D), False, SubstructureRedirectMask | SubstructureNotifyMask, &e);
}
void platBeat(bool on) {
  if (!D) return;
  if (auto si = (PFNGLXSWAPINTERVALEXTPROC)glXGetProcAddressARB((const GLubyte *)"glXSwapIntervalEXT")) si(D, W, on);
}
void platCurrent() {
  if (C && glXGetCurrentContext() != C) glXMakeCurrent(D, W, C);
}
void platGraphics(void *o[5]) { o[0] = D, o[1] = (void *)V, o[2] = F, o[3] = (void *)W, o[4] = C; }
const char *platGraphicsExtension() { return nullptr; }
// Asks the desktop to lay the full screen over every monitor. Those of a driver that joins them (Surround, Eyefinity) are one already.
void platSpan(bool on) {
  if (!D) return;
  int n = 0, side[4] = {};  // top, bottom, left, right
  XRRMonitorInfo *m = XRRGetMonitors(D, DefaultRootWindow(D), True, &n);
  if (!m) return;
  int here = 0;
  Window ch;
  int wx = 0, wy = 0;
  XTranslateCoordinates(D, W, DefaultRootWindow(D), W_ / 2, H_ / 2, &wx, &wy, &ch);
  for (int i = 0; i < n; i++) {
    if (wx >= m[i].x && wx < m[i].x + m[i].width && wy >= m[i].y && wy < m[i].y + m[i].height) here = i;
    if (m[i].y < m[side[0]].y) side[0] = i;
    if (m[i].y + m[i].height > m[side[1]].y + m[side[1]].height) side[1] = i;
    if (m[i].x < m[side[2]].x) side[2] = i;
    if (m[i].x + m[i].width > m[side[3]].x + m[side[3]].width) side[3] = i;
  }
  XRRFreeMonitors(m);
  if (n < 2) return;
  XEvent e{};
  e.xclient.type = ClientMessage;
  e.xclient.window = W;
  e.xclient.message_type = XInternAtom(D, "_NET_WM_FULLSCREEN_MONITORS", False);
  e.xclient.format = 32;
  for (int i = 0; i < 4; i++) e.xclient.data.l[i] = on ? side[i] : here;
  e.xclient.data.l[4] = 1;
  XSendEvent(D, DefaultRootWindow(D), False, SubstructureRedirectMask | SubstructureNotifyMask, &e);
}
static bool whole(bool &large) {  // large: as big as the desktop lets a window be
  Atom type;
  int form;
  unsigned long n = 0, more = 0;
  unsigned char *p = nullptr;
  bool on = false, v = false, h = false;
  if (XGetWindowProperty(D, W, aState, 0, 32, False, XA_ATOM, &type, &form, &n, &more, &p) == Success && p && form == 32)
    for (unsigned long i = 0; i < n; i++) on |= ((Atom *)p)[i] == aFull, v |= ((Atom *)p)[i] == aMaxV, h |= ((Atom *)p)[i] == aMaxH;
  if (p) XFree(p);
  large = v && h;
  return on;
}
bool platWhole() {
  bool large;
  return whole(large);
}
// Whoever makes the window as large as it gets wants the full screen. First back to its own size, or leaving the full screen would lead here again. Not in the first
// moments of the window and right after the full screen: then the desktop does it, not he.
static bool grown() {
  static bool was = false, full = false;
  static double calm = -1;
  bool large = false;
  const bool on = whole(large), just = large && !was && !on;
  if (on || full || calm < 0) calm = platNow() + 1.5;
  was = large, full = on;
  if (!just || platNow() < calm) return false;
  XEvent e{};
  e.xclient.type = ClientMessage;
  e.xclient.window = W;
  e.xclient.message_type = aState;
  e.xclient.format = 32;
  e.xclient.data.l[1] = (long)aMaxV;
  e.xclient.data.l[2] = (long)aMaxH;
  e.xclient.data.l[3] = 1;
  XSendEvent(D, DefaultRootWindow(D), False, SubstructureRedirectMask | SubstructureNotifyMask, &e);
  return true;
}
static void take(XEvent &e) {
  auto put = [](PlatEv t, int c = 0, bool d = false, float x = 0, float y = 0) { Q.push_back({t, c, d, x, y}); };
  switch (e.type) {
    case KeyPress:
    case KeyRelease: {
      const bool d = e.type == KeyPress;
      const int c = (int)e.xkey.keycode - 8;
      static bool was = false;
      if (!d && (c == 87 || c == 28)) was = false;  // Alt may be let go before Enter
      if (c == 87 || (c == 28 && (e.xkey.state & Mod1Mask))) {  // F11, Alt+Enter
        if (d && !was) put(PE_FULL);
        was = d;
        if (d) break;
      }
      char s[8] = "", u[8] = "";  // UTF-8 as the layout, Shift, AltGr, Caps Lock and Compose make it; without an input context Latin-1 only
      Status st = 0;
      if (d && ic) {
        const int n = Xutf8LookupString(ic, &e.xkey, u, 7, nullptr, &st);
        u[st == XLookupChars || st == XLookupBoth ? std::min(7, std::max(0, n)) : 0] = 0;
      } else if (d && XLookupString(&e.xkey, s, 7, nullptr, nullptr) == 1) {
        const unsigned char q = (unsigned char)s[0];
        if (q < 128) u[0] = (char)q;
        else u[0] = (char)(0xc0 | q >> 6), u[1] = (char)(0x80 | (q & 63));
      }
      const int k = macKey(c);
      if (k < 0 && !u[0]) break;
      put(PE_KEY, k, d);
      std::copy(u, u + 8, Q.back().text);
      break;
    }
    case SelectionNotify: {
      Atom type;
      int form;
      unsigned long n = 0, more = 0;
      unsigned char *p = nullptr;
      if (e.xselection.property != aHere || XGetWindowProperty(D, W, aHere, 0, 1024, True, aText, &type, &form, &n, &more, &p) != Success) break;
      if (type == aText && form == 8) platPasted.assign((const char *)p, n), put(PE_PASTE);
      if (p) std::fill(p, p + n * (form / 8), 0), XFree(p);
      if (more) XDeleteProperty(D, W, aHere);
      break;
    }
    case ButtonPress:
    case ButtonRelease: {
      const int b = (int)e.xbutton.button;
      const bool d = e.type == ButtonPress;
      if (b == 4 || b == 5) {
        if (d) put(PE_WHEEL, 0, false, 0, b == 4 ? 1 : -1);
      } else if (d && platNow() - back < .2) {  // click that only brings window back does nothing else
      } else if (b == 1 || b == 3)
        put(PE_BUTTON, b, d, (float)e.xbutton.x, (float)e.xbutton.y);
      break;
    }
    case MotionNotify:
      if (!grabbed) put(PE_MOVE, 0, false, (float)e.xmotion.x, (float)e.xmotion.y);
      break;
    case GenericEvent:
      if (e.xcookie.extension == xi && XGetEventData(D, &e.xcookie)) {
        if (e.xcookie.evtype == XI_RawMotion && grabbed) {
          auto *r = (XIRawEvent *)e.xcookie.data;
          double v[2] = {}, *q = r->valuators.values;
          for (int i = 0; i < 2 && i < r->valuators.mask_len * 8; i++)
            if (XIMaskIsSet(r->valuators.mask, i)) v[i] = *q++;
          put(PE_LOOK, 0, false, (float)v[0], (float)v[1]);
        }
        XFreeEventData(D, &e.xcookie);
      }
      break;
    case FocusIn:
      if (e.xfocus.mode == NotifyNormal || e.xfocus.mode == NotifyWhileGrabbed) focus = true, back = platNow();
      if (e.xfocus.mode == NotifyUngrab) {  // releases during desktop's grab never arrive: let go of all keys no longer down
        char m[32];
        XQueryKeymap(D, m);
        bool on[256] = {};
        for (int c = 8; c < 256; c++)
          if (int k = macKey(c - 8); k >= 0 && (m[c >> 3] >> (c & 7) & 1)) on[k] = true;
        for (int c = 8; c < 256; c++)
          if (int k = macKey(c - 8); k >= 0 && !on[k]) put(PE_KEY, k, false);
      }
      break;
    case FocusOut:  // NotifyGrab: desktop shortcut or volume key, focus comes back by itself
      if (e.xfocus.mode == NotifyNormal || e.xfocus.mode == NotifyWhileGrabbed) {
        focus = false;
        put(PE_AWAY);
      }
      break;
    case ConfigureNotify:
      W_ = e.xconfigure.width;
      H_ = e.xconfigure.height;
      put(PE_PLACE);
      break;
    case PropertyNotify:
      if (e.xproperty.atom == aState && grown()) put(PE_FULL);
      break;
    case MapNotify: mapped = true; break;
    case UnmapNotify: mapped = false; break;
    case VisibilityNotify: visible = e.xvisibility.state != VisibilityFullyObscured; break;
    case MappingNotify: XRefreshKeyboardMapping(&e.xmapping); break;
    case ClientMessage:
      if ((Atom)e.xclient.data.l[0] == aDelete) put(PE_CLOSE);
      break;
  }
}
bool platNext(PlatEvent &o) {
  while (Q.empty() && XPending(D)) {
    XEvent e;
    XNextEvent(D, &e);
    if (typing && XFilterEvent(&e, None)) continue;
    take(e);
  }
  if (Q.empty()) return false;
  o = Q.front();
  for (volatile char &c : Q.front().text) c = 0;  // may have been a letter of a password
  Q.pop_front();
  return true;
}
void platType(bool on) {
  if (ic && typing && !on) free(Xutf8ResetIC(ic));  // half a letter does not wait for the next field
  typing = on;
}
void platPaste() { XConvertSelection(D, aClip, aText, aHere, W, CurrentTime); }
bool platActive() { return focus; }
bool platVisible() { return mapped && visible; }
void platSize(int &w, int &h) { w = W_, h = H_; }
void platSwap() { glXSwapBuffers(D, W); }
void platPointer(float &x, float &y) {
  Window a, b;
  int rx, ry, wx = -1, wy = -1;
  unsigned m;
  if (!XQueryPointer(D, W, &a, &b, &rx, &ry, &wx, &wy, &m)) wx = wy = -1;
  x = (float)wx;
  y = (float)wy;
}
char platLabel(int i) {
  static const unsigned char E[] = {30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50, 49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44};
  const KeySym s = XkbKeycodeToKeysym(D, (KeyCode)(E[i] + 8), 0, 0);
  return s > 32 && s < 127 ? (char)toupper((int)s) : 0;
}
