// Window, keys, mouse on Windows. Same calls as linux/screen.cpp.
#define _WIN32_WINNT 0x0A00
#define NOMINMAX
#define UNICODE
#include <windows.h>

#include "../linux/port.h"

#include <windowsx.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>

#define X(T, F) T F;
extern "C" {
GL_NEW(X)
}
#undef X

static HWND W;
static HDC DC;
static HGLRC C;
std::string platPasted;
static int W_ = 1, H_ = 1;
static bool focus = false, shown = false, grabbed = false;
static double back = -1;  // when focus came
static wchar_t half = 0;  // first part of a letter that takes two
static std::deque<PlatEvent> Q;

static int macKey(int e) {  // key by place on board (evdev, which is the PC's own numbering) -> macOS virtual key code, as in linux/screen.cpp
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
  static LARGE_INTEGER f = [] { LARGE_INTEGER q; QueryPerformanceFrequency(&q); return q; }();
  LARGE_INTEGER t;
  QueryPerformanceCounter(&t);
  return (double)(t.QuadPart / f.QuadPart) + (double)(t.QuadPart % f.QuadPart) / (double)f.QuadPart;
}
double platHz() {
  MONITORINFOEXW m;
  m.cbSize = sizeof m;
  DEVMODEW d{};
  d.dmSize = sizeof d;
  if (!GetMonitorInfoW(MonitorFromWindow(W, MONITOR_DEFAULTTONEAREST), &m) || !EnumDisplaySettingsW(m.szDevice, ENUM_CURRENT_SETTINGS, &d) || d.dmDisplayFrequency < 24) return 60;
  const int hz = (int)d.dmDisplayFrequency;
  return hz == 59 || hz == 119 || hz == 143 ? (hz + 1) / 1.001 : hz;
}
static void put(PlatEv t, int c = 0, bool d = false, float x = 0, float y = 0) { Q.push_back({t, c, d, x, y}); }
static void utf8(const wchar_t *w, int n, char *to) {
  const int k = WideCharToMultiByte(CP_UTF8, 0, w, n, to, 7, nullptr, nullptr);
  to[std::max(0, k)] = 0;
}
static void key(const MSG &m, bool d) {
  const int s = (int)(m.lParam >> 16 & 0xff);
  const bool far_ = m.lParam >> 24 & 1;
  int c = s;
  if (far_) c = s == 0x48 ? 103 : s == 0x50 ? 108 : s == 0x4b ? 105 : s == 0x4d ? 106 : s == 0x1c ? 96 : s == 0x1d ? 97 : s == 0x35 ? 53 : -1;
  if (d && !(m.lParam >> 30 & 1) && (m.wParam == VK_F11 || (m.wParam == VK_RETURN && GetKeyState(VK_MENU) < 0))) return put(PE_FULL);
  if (m.wParam == VK_F11 || (d && m.wParam == VK_RETURN && GetKeyState(VK_MENU) < 0)) return;
  char u[8] = "";
  if (d) {
    TranslateMessage(&m);  // what it types comes at once, and belongs to this key
    MSG t;
    while (PeekMessageW(&t, W, WM_CHAR, WM_DEADCHAR, PM_REMOVE)) {
      if (t.message != WM_CHAR) continue;
      const wchar_t w = (wchar_t)t.wParam;
      if (IS_HIGH_SURROGATE(w)) half = w;
      else if (IS_LOW_SURROGATE(w) && half) {
        const wchar_t p[2] = {half, w};
        utf8(p, 2, u), half = 0;
      } else
        utf8(&w, 1, u);
    }
  }
  const int k = c > 0 ? macKey(c) : -1;
  if (k < 0 && !u[0]) return;
  put(PE_KEY, k, d);
  std::copy(u, u + 8, Q.back().text);
  SecureZeroMemory(u, sizeof u);
}
static void clip() {  // the pointer stays in the middle of the window while the game looks around with it
  RECT r;
  GetClientRect(W, &r);
  POINT p{r.right / 2, r.bottom / 2};
  ClientToScreen(W, &p);
  const RECT one{p.x, p.y, p.x + 1, p.y + 1};
  ClipCursor(&one);
}
// Shift five times, or held for eight seconds, brings up a question of Windows about sticky keys: here that is sprinting. Off while the window has the keys.
static void shiftAsks(bool on) {
  static STICKYKEYS s{sizeof s};
  static FILTERKEYS f{sizeof f};
  static TOGGLEKEYS t{sizeof t};
  static bool off = false;
  if (on != off) return;
  if (!on) {
    if (!SystemParametersInfoW(SPI_GETSTICKYKEYS, sizeof s, &s, 0) || !SystemParametersInfoW(SPI_GETFILTERKEYS, sizeof f, &f, 0) || !SystemParametersInfoW(SPI_GETTOGGLEKEYS, sizeof t, &t, 0)) return;
  }
  off = !on;
  STICKYKEYS s1 = s;
  FILTERKEYS f1 = f;
  TOGGLEKEYS t1 = t;
  // who uses them keeps them
  if (off && !(s.dwFlags & SKF_STICKYKEYSON)) s1.dwFlags &= ~(SKF_HOTKEYACTIVE | SKF_CONFIRMHOTKEY);
  if (off && !(f.dwFlags & FKF_FILTERKEYSON)) f1.dwFlags &= ~(FKF_HOTKEYACTIVE | FKF_CONFIRMHOTKEY);
  if (off && !(t.dwFlags & TKF_TOGGLEKEYSON)) t1.dwFlags &= ~(TKF_HOTKEYACTIVE | TKF_CONFIRMHOTKEY);
  SystemParametersInfoW(SPI_SETSTICKYKEYS, sizeof s1, &s1, 0);
  SystemParametersInfoW(SPI_SETFILTERKEYS, sizeof f1, &f1, 0);
  SystemParametersInfoW(SPI_SETTOGGLEKEYS, sizeof t1, &t1, 0);
}
static bool full = false, asked = false;  // asked: for the full screen, but not there yet
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  switch (m) {
    case WM_CLOSE: return put(PE_CLOSE), 0;
    case WM_SIZE:
      shown = a != SIZE_MINIMIZED;
      if (shown) W_ = std::max(1, (int)LOWORD(b)), H_ = std::max(1, (int)HIWORD(b));
      if (grabbed && shown) clip();
      if (a == SIZE_MAXIMIZED && !full && !asked) asked = true, put(PE_FULL);  // pushed against the top of the screen, or by a key of Windows
      return put(PE_PLACE), 0;
    case WM_MOVE:
      if (grabbed) clip();
      return put(PE_PLACE), 0;
    case WM_GETMINMAXINFO: return ((MINMAXINFO *)b)->ptMinTrackSize = {640, 360}, 0;
    case WM_ERASEBKGND: return 1;
    case WM_SETFOCUS: return focus = true, back = platNow(), shiftAsks(false), 0;
    case WM_KILLFOCUS: return focus = false, shiftAsks(true), put(PE_AWAY), 0;
    case WM_SETCURSOR:
      if (LOWORD(b) == HTCLIENT) return SetCursor(grabbed ? nullptr : LoadCursorW(nullptr, IDC_ARROW)), TRUE;
      break;
    case WM_SYSCOMMAND:
      if ((a & 0xfff0) == SC_MAXIMIZE) return put(PE_FULL), 0;  // the large button and a double click on the title
      if ((a & 0xfff0) == SC_KEYMENU || (a & 0xfff0) == SC_SCREENSAVE || (a & 0xfff0) == SC_MONITORPOWER) return 0;  // Alt opens no menu under the player's hands
      break;
    case WM_MOUSEMOVE:
      if (!grabbed) put(PE_MOVE, 0, false, (float)GET_X_LPARAM(b), (float)GET_Y_LPARAM(b));
      return 0;
    case WM_MOUSEWHEEL: return put(PE_WHEEL, 0, false, 0, GET_WHEEL_DELTA_WPARAM(a) / 120.f), 0;
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
      SetCapture(w);
      if (platNow() - back >= .2) put(PE_BUTTON, m == WM_LBUTTONDOWN ? 1 : 3, true, (float)GET_X_LPARAM(b), (float)GET_Y_LPARAM(b));  // a click that only brings the window back does nothing else
      return 0;
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
      if (!(a & (MK_LBUTTON | MK_RBUTTON))) ReleaseCapture();
      return put(PE_BUTTON, m == WM_LBUTTONUP ? 1 : 3, false, (float)GET_X_LPARAM(b), (float)GET_Y_LPARAM(b)), 0;
    case WM_INPUT: {
      RAWINPUT r;
      UINT n = sizeof r;
      if (grabbed && GetRawInputData((HRAWINPUT)b, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE) {
        static LONG px = 0, py = 0;
        static bool had = false;
        LONG dx = r.data.mouse.lLastX, dy = r.data.mouse.lLastY;
        if (r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) {  // over a remote desktop or in a virtual computer
          const LONG x = dx * GetSystemMetrics(SM_CXSCREEN) / 65535, y = dy * GetSystemMetrics(SM_CYSCREEN) / 65535;
          dx = had ? x - px : 0, dy = had ? y - py : 0, px = x, py = y, had = true;
        }
        if (dx || dy) put(PE_LOOK, 0, false, (float)dx, (float)dy);
      }
      break;
    }
  }
  return DefWindowProcW(w, m, a, b);
}
static bool make(const char *title, int w, int h, bool see) {
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  WNDCLASSEXW c{sizeof c};
  c.style = CS_OWNDC;
  c.lpfnWndProc = proc;
  c.hInstance = GetModuleHandleW(nullptr);
  c.hIcon = LoadIconW(c.hInstance, MAKEINTRESOURCEW(1));
  c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  c.lpszClassName = L"ForestCity";
  RegisterClassExW(&c);
  wchar_t t[200];
  MultiByteToWideChar(CP_UTF8, 0, title, -1, t, 200);
  RECT area{0, 0, 1600, 900};
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
  if (see) {
    const int sw = area.right - area.left, sh = area.bottom - area.top;
    w = std::min(sw >= 2560 ? sw * 70 / 100 : 1440, sw * 92 / 100), h = std::min(w * 9 / 16, sh * 85 / 100), w = h * 16 / 9;
  }
  const DWORD st = see ? WS_OVERLAPPEDWINDOW : WS_POPUP;
  RECT r{0, 0, w, h};
  AdjustWindowRect(&r, st, FALSE);
  const int ww = r.right - r.left, hh = r.bottom - r.top;
  W = CreateWindowExW(0, c.lpszClassName, t, st, see ? area.left + (area.right - area.left - ww) / 2 : 0, see ? area.top + (area.bottom - area.top - hh) / 2 : 0, ww, hh, nullptr, nullptr, c.hInstance, nullptr);
  if (!W) return false;
  W_ = w, H_ = h;
  DC = GetDC(W);
  PIXELFORMATDESCRIPTOR p{sizeof p, 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 24};
  const int f = ChoosePixelFormat(DC, &p);
  if (!f || !SetPixelFormat(DC, f, &p)) return false;
  HGLRC old = wglCreateContext(DC);  // only one of these can say how to make a new one
  if (!old || !wglMakeCurrent(DC, old)) return false;
  auto mk = (HGLRC(WINAPI *)(HDC, HGLRC, const int *))(void *)wglGetProcAddress("wglCreateContextAttribsARB");
  const int ca[] = {0x2091, 4, 0x2092, 1, 0x9126, 1, 0};  // 4.1, core
  C = mk ? mk(DC, nullptr, ca) : nullptr;
  wglMakeCurrent(nullptr, nullptr);
  wglDeleteContext(old);
  if (!C || !wglMakeCurrent(DC, C)) return false;
  HMODULE lib = GetModuleHandleW(L"opengl32.dll");
  const char *none = nullptr;
#define X(T, F) \
  F = (T)(void *)wglGetProcAddress(#F); \
  if ((uintptr_t)F <= 3 || (intptr_t)F == -1) F = (T)(void *)GetProcAddress(lib, #F); \
  if (!F) none = #F;
  GL_NEW(X)
#undef X
  if (none) return fprintf(stderr, "OpenGL lacks %s\n", none), false;
  fprintf(stderr, "OpenGL: %s, %s\n", glGetString(GL_RENDERER), glGetString(GL_VERSION));
  return true;
}
bool platHidden(int w, int h, bool) { return make("Forest City", w, h, false); }
bool platOpen(const char *title) {
  if (!make(title, 0, 0, true)) {
    MessageBoxW(nullptr, L"Forest City needs a graphics card with OpenGL 4.1.\n\nPlease install the newest driver from NVIDIA, AMD or Intel and try again.", L"Forest City", MB_ICONERROR);
    return false;
  }
  if (auto si = (BOOL(WINAPI *)(int))(void *)wglGetProcAddress("wglSwapIntervalEXT")) si(1);
  RAWINPUTDEVICE d{1, 2, 0, W};
  RegisterRawInputDevices(&d, 1, sizeof d);
  ShowWindow(W, SW_SHOW);
  SetForegroundWindow(W);
  shown = true;
  return true;
}
void platGrab(bool on) {
  if (on == grabbed) return;
  grabbed = on;
  if (on) clip(), SetCursor(nullptr);
  else ClipCursor(nullptr), SetCursor(LoadCursorW(nullptr, IDC_ARROW));
}
void platClose() {
  if (!W) return;
  platGrab(false);
  shiftAsks(true);
  ShowWindow(W, SW_HIDE);  // context stays: game's GL objects may still go away after this
}
void platBeat(bool on) {
  if (auto si = (BOOL(WINAPI *)(int))(void *)wglGetProcAddress("wglSwapIntervalEXT")) si(on);
}
void platCurrent() {
  if (C && wglGetCurrentContext() != C) wglMakeCurrent(DC, C);
}
void platGraphics(void *o[5]) { o[0] = DC, o[1] = C; }
const char *platGraphicsExtension() { return nullptr; }
static bool span = false;
static RECT area(HMONITOR one) {
  if (span) {
    const LONG x = GetSystemMetrics(SM_XVIRTUALSCREEN), y = GetSystemMetrics(SM_YVIRTUALSCREEN);
    return {x, y, x + GetSystemMetrics(SM_CXVIRTUALSCREEN), y + GetSystemMetrics(SM_CYVIRTUALSCREEN)};
  }
  MONITORINFO m{sizeof m};
  GetMonitorInfoW(one, &m);
  return m.rcMonitor;
}
void platSpan(bool on) {
  if (span == on) return;
  const HMONITOR one = MonitorFromWindow(W, MONITOR_DEFAULTTONEAREST);
  span = on;
  const RECT r = area(one);
  if (full) SetWindowPos(W, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED);
}
void platFull() {
  static WINDOWPLACEMENT was{sizeof was};
  full = !full, asked = false;
  if (full) {
    GetWindowPlacement(W, &was);
    was.showCmd = SW_SHOWNORMAL;  // back to its own size, neither large nor small
    if (IsZoomed(W) || IsIconic(W)) ShowWindow(W, SW_RESTORE);
    const RECT r = area(MonitorFromWindow(W, MONITOR_DEFAULTTONEAREST));
    SetWindowLongPtrW(W, GWL_STYLE, WS_POPUP | WS_VISIBLE);
    SetWindowPos(W, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED);
  } else {
    SetWindowLongPtrW(W, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
    SetWindowPlacement(W, &was);
    SetWindowPos(W, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
  }
}
bool platWhole() { return GetWindowLongPtrW(W, GWL_STYLE) & WS_POPUP; }
bool platNext(PlatEvent &o) {
  MSG m;
  while (Q.empty() && PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
    if (m.message == WM_QUIT) put(PE_CLOSE);
    else if (m.message == WM_KEYDOWN || m.message == WM_KEYUP) key(m, m.message == WM_KEYDOWN);
    else if ((m.message == WM_SYSKEYDOWN || m.message == WM_SYSKEYUP) && m.wParam != VK_F4 && m.wParam != VK_TAB) key(m, m.message == WM_SYSKEYDOWN);
    else DispatchMessageW(&m);
  }
  if (Q.empty()) return false;
  o = Q.front();
  for (volatile char &c : Q.front().text) c = 0;  // may have been a letter of a password
  Q.pop_front();
  return true;
}
void platType(bool) {}
void platPaste() {
  if (!OpenClipboard(W)) return;
  if (HANDLE h = GetClipboardData(CF_UNICODETEXT))
    if (const wchar_t *w = (const wchar_t *)GlobalLock(h)) {
      char b[4096];
      const int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, b, sizeof b, nullptr, nullptr);
      if (n > 1) platPasted.assign(b, n - 1), put(PE_PASTE);
      SecureZeroMemory(b, sizeof b);
      GlobalUnlock(h);
    }
  CloseClipboard();
}
bool platActive() { return focus; }
bool platVisible() { return shown; }
void platSize(int &w, int &h) { w = W_, h = H_; }
void platSwap() { SwapBuffers(DC); }
void platPointer(float &x, float &y) {
  POINT p{-1, -1};
  GetCursorPos(&p);
  ScreenToClient(W, &p);
  x = (float)p.x, y = (float)p.y;
}
char platLabel(int i) {
  static const unsigned char E[] = {30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50, 49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44};
  const UINT v = MapVirtualKeyW(MapVirtualKeyW(E[i], MAPVK_VSC_TO_VK), MAPVK_VK_TO_CHAR);
  return v > 32 && v < 127 ? (char)v : 0;
}
