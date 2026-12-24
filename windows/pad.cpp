// Game controllers on Windows. Xbox pads, and everything that says it is one, through XInput, which is loaded when the game runs. PlayStation and
// Switch pads, which XInput does not know, through raw input.
#define _WIN32_WINNT 0x0A00
#define NOMINMAX
#define UNICODE
#include <windows.h>

#include <xinput.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <string>
#include <thread>
#include <vector>

#include "pad_hid.h"

static bool testing = false, plugged = false;
static PlatPad fake;
static int count = 0;
static void press(PlatPad &p, uint32_t down) { p.hit |= down & ~p.down, p.down = down; }

// ---- XInput ----
struct Box {
  bool on = false;
  float low = 0, high = 0;
  double shakeT = 0;
  WORD sentA = 0, sentB = 0;
  double next = 0;  // asking for one that is not there takes long: seldom
  PlatPad p;
};
static Box box[4];
static void boxes() {
  typedef DWORD(WINAPI * Ask)(DWORD, XINPUT_STATE *);
  static const Ask ask = [] {
    for (const wchar_t *n : {L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll"})
      if (HMODULE m = LoadLibraryExW(n, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32))
        if (auto f = (Ask)(void *)GetProcAddress(m, "XInputGetState")) return fprintf(stderr, "controllers: %ls\n", n), f;
    return (Ask) nullptr;
  }();
  if (!ask) return;
  const double now = GetTickCount64() * .001;
  for (int i = 0; i < 4; i++) {
    Box &q = box[i];
    if (!q.on && now < q.next) continue;
    XINPUT_STATE s{};
    if (ask(i, &s) != ERROR_SUCCESS) {
      if (q.on) fprintf(stderr, "controller gone: %s\n", q.p.name);
      q.on = false, q.next = now + 1.5 + i * .3;
      continue;
    }
    const XINPUT_GAMEPAD &g = s.Gamepad;
    PlatPad &p = q.p;
    const bool fresh = !q.on;
    if (fresh) {
      p = PlatPad(), p.id = ++count, q.on = true;
      snprintf(p.name, sizeof p.name, "Xbox controller");
      fprintf(stderr, "controller: %s %d\n", p.name, i + 1);
    }
    auto side = [](SHORT v) { return v < 0 ? v / 32768.f : v / 32767.f; };
    p.lx = side(g.sThumbLX), p.ly = side(g.sThumbLY), p.rx = side(g.sThumbRX), p.ry = side(g.sThumbRY), p.lt = g.bLeftTrigger / 255.f, p.rt = g.bRightTrigger / 255.f;
    static const WORD K[PB_N] = {XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_B, XINPUT_GAMEPAD_X, XINPUT_GAMEPAD_Y, XINPUT_GAMEPAD_LEFT_SHOULDER, XINPUT_GAMEPAD_RIGHT_SHOULDER, 0, 0, XINPUT_GAMEPAD_BACK,
                                 XINPUT_GAMEPAD_START, XINPUT_GAMEPAD_LEFT_THUMB, XINPUT_GAMEPAD_RIGHT_THUMB, XINPUT_GAMEPAD_DPAD_UP, XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_LEFT, XINPUT_GAMEPAD_DPAD_RIGHT};
    uint32_t b = 0;
    for (int k = 0; k < PB_N; k++)
      if (g.wButtons & K[k]) b |= 1u << k;
    if (p.lt > (p.down >> PB_LT & 1 ? .15f : .3f)) b |= 1u << PB_LT;
    if (p.rt > (p.down >> PB_RT & 1 ? .15f : .3f)) b |= 1u << PB_RT;
    press(p, b);
    if (fresh) p.hit = 0;
  }
}

// ---- raw input ----
struct Hid {
  HANDLE h;
  PadHid kind;
  bool usb;
  int model;
  bool seen = false;  // it has sent something that could be read
  PlatPad p;
};
static std::vector<Hid> hids;
static std::vector<HANDLE> strange;  // controllers nobody here can read
static HWND ear;
// A Switch pad on the cable says nothing until it is spoken to. In a thread of its own: writing may hang on a pad that does not answer.
static void wake(std::wstring path) {
  HANDLE f = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
  if (f == INVALID_HANDLE_VALUE) return;
  for (int c : {2, 3, 2, 4, 0}) {  // greet, faster, greet, stay on the cable; then: whole reports, please
    BYTE b[64] = {0x80, (BYTE)c};
    if (!c) {
      const BYTE full[] = {0x01, 0, 0, 1, 0x40, 0x40, 0, 1, 0x40, 0x40, 0x03, 0x30};
      memcpy(b, full, sizeof full);
    }
    DWORD n;
    WriteFile(f, b, sizeof b, &n, nullptr);
    Sleep(60);
  }
  CloseHandle(f);
}
static void come(HANDLE h) {
  for (auto &q : hids)
    if (q.h == h) return;
  RID_DEVICE_INFO i{};
  UINT n = i.cbSize = sizeof i;
  if (GetRawInputDeviceInfoW(h, RIDI_DEVICEINFO, &i, &n) == (UINT)-1 || i.dwType != RIM_TYPEHID) return;
  const PadHid kind = padHidOf(i.hid.dwVendorId, i.hid.dwProductId);
  wchar_t path[512] = L"";
  n = 511;
  if (GetRawInputDeviceInfoW(h, RIDI_DEVICENAME, path, &n) == (UINT)-1 || wcsstr(path, L"IG_") || wcsstr(path, L"ig_")) return;  // IG_: XInput has it
  if (!kind) {
    if (i.hid.usUsagePage == 1 && (i.hid.usUsage == 4 || i.hid.usUsage == 5) && std::find(strange.begin(), strange.end(), h) == strange.end()) {
      strange.push_back(h);
      fprintf(stderr, "controller not known: %04lx:%04lx\n", i.hid.dwVendorId, i.hid.dwProductId);
    }
    return;
  }
  for (wchar_t *c = path; *c; c++) *c = towlower(*c);
  Hid q{h, kind, !wcsstr(path, L"{00001124"), (int)i.hid.dwProductId};  // the Bluetooth service for input devices is part of the name then
  snprintf(q.p.name, sizeof q.p.name, "%s", kind == PH_DS4 ? "DualShock 4" : kind == PH_DS5 ? "DualSense" : "Switch Pro Controller");
  q.p.make = kind == PH_SWITCH ? PAD_NINTENDO : PAD_SONY;
  hids.push_back(q);
  if (kind == PH_SWITCH && q.usb) std::thread(wake, std::wstring(path)).detach();
}
static void heard(HRAWINPUT in) {
  alignas(8) static BYTE b[4096];
  UINT n = sizeof b;
  if (GetRawInputData(in, RID_INPUT, b, &n, sizeof(RAWINPUTHEADER)) == (UINT)-1) return;
  const RAWINPUT &r = *(const RAWINPUT *)b;
  if (r.header.dwType != RIM_TYPEHID) return;
  for (auto &q : hids)
    if (q.h == r.header.hDevice)
      for (DWORD i = 0; i < r.data.hid.dwCount; i++) {
        PlatPad now = q.p;
        const BYTE *d = r.data.hid.bRawData + i * r.data.hid.dwSizeHid;
        const int size = (int)r.data.hid.dwSizeHid;
        if (padHidEmpty(q.model, d, size)) {
          if (q.seen) fprintf(stderr, "controller gone: %s\n", q.p.name);
          q.seen = false, q.p.down = q.p.hit = 0;
          continue;
        }
        if (!padHidRead(q.kind, q.usb, d, size, now)) continue;
        const uint32_t down = now.down;
        now.down = q.p.down;
        press(now, down);
        q.p = now;
        if (q.seen) continue;
        q.seen = true, q.p.id = ++count;  // a Switch pad over Bluetooth only speaks when something is pressed: that press counts
        fprintf(stderr, "controller: %s, %s\n", q.p.name, q.usb ? "cable" : "Bluetooth");
      }
}
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  if (m == WM_INPUT) heard((HRAWINPUT)b);
  if (m == WM_INPUT_DEVICE_CHANGE) {
    if (a == GIDC_ARRIVAL) come((HANDLE)b);
    else {
      strange.erase(std::remove(strange.begin(), strange.end(), (HANDLE)b), strange.end());
      for (size_t i = 0; i < hids.size(); i++)
        if (hids[i].h == (HANDLE)b) {
          fprintf(stderr, "controller gone: %s\n", hids[i].p.name);
          hids.erase(hids.begin() + i);
          break;
        }
    }
    return 0;
  }
  return DefWindowProcW(w, m, a, b);
}
static void listen() {
  WNDCLASSW c{};
  c.lpfnWndProc = proc, c.hInstance = GetModuleHandleW(nullptr), c.lpszClassName = L"ForestCityPads";
  RegisterClassW(&c);
  ear = CreateWindowExW(0, c.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, c.hInstance, nullptr);
  const RAWINPUTDEVICE d[] = {{1, 5, RIDEV_INPUTSINK | RIDEV_DEVNOTIFY, ear}, {1, 4, RIDEV_INPUTSINK | RIDEV_DEVNOTIFY, ear}};  // SINK: this window is never in front, the game's is
  if (!ear || !RegisterRawInputDevices(d, 2, sizeof d[0])) fprintf(stderr, "controllers: no raw input (%lu)\n", GetLastError());
  RAWINPUTDEVICELIST l[64];
  UINT n = 64;
  const UINT got = GetRawInputDeviceList(l, &n, sizeof l[0]);
  for (UINT i = 0; got != (UINT)-1 && i < got; i++) come(l[i].hDevice);
}

static void shakes();
int platPads(PlatPad *out, int most) {
  if (testing) {
    if (plugged && most) out[0] = fake, fake.hit = 0;
    return plugged && most;
  }
  if (!ear) listen();
  MSG m;
  while (PeekMessageW(&m, ear, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
  boxes();
  shakes();
  int n = 0;
  for (Box &q : box)
    if (q.on && n < most) out[n++] = q.p, q.p.hit = 0;
  for (Hid &q : hids)
    if (q.seen && n < most) out[n++] = q.p, q.p.hit = 0;
  return n;
}
const char *platPadNote() {
  if (strange.empty() || !hids.empty() || box[0].on || box[1].on || box[2].on || box[3].on) return "";
  return "This controller is one the game cannot read. It knows Xbox, PlayStation 4 and 5 and Switch Pro pads, and those with a switch for Xbox or XInput.";
}
bool platPadTest(const PlatPad *p) {  // in memory only: a script tries the game here, not the driver
  testing = true;
  if (p) {
    const bool had = plugged && fake.make == p->make;
    const PlatPad was = fake;
    fake = *p, fake.id = had ? was.id : ++count, fake.hit = had ? was.hit : 0;
    snprintf(fake.name, sizeof fake.name, "Forest City test pad");
    if (fake.lt > .3f) fake.down |= 1u << PB_LT;
    if (fake.rt > .3f) fake.down |= 1u << PB_RT;
    fake.hit |= fake.down & ~(had ? was.down : 0);
  }
  plugged = p;
  return true;
}
int platRims(PlatRim *, int) { return 0; }  // wheels: not read here yet
void platForce(int, float, float) {}
bool platRimTest(const PlatRim *) { return false; }
float platRimSeen(int *sent) {
  if (sent) *sent = 0;
  return 0;
}
// Renewed or gone after a tenth of a second, as on Linux; here at the next look at the pads, and XInput itself ends it with the program.
void platRumble(int pad, float low, float high) {
  for (Box &q : box)
    if (q.on && q.p.id == pad) q.low = low, q.high = high, q.shakeT = GetTickCount64() * .001;
}
static void shake(Box &q, int i, bool on) {
  typedef DWORD(WINAPI * Set)(DWORD, XINPUT_VIBRATION *);
  static const Set set = [] {
    for (const wchar_t *n : {L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll"})
      if (HMODULE m = GetModuleHandleW(n))
        if (auto f = (Set)(void *)GetProcAddress(m, "XInputSetState")) return f;
    return (Set) nullptr;
  }();
  const WORD a = on ? (WORD)(std::min(1.f, std::max(0.f, q.low)) * 65535) : 0, b = on ? (WORD)(std::min(1.f, std::max(0.f, q.high)) * 65535) : 0;
  if (!set || (a == q.sentA && b == q.sentB)) return;
  XINPUT_VIBRATION v{a, b};
  set(i, &v), q.sentA = a, q.sentB = b;
}
static void shakes() {
  for (int i = 0; i < 4; i++)
    if (box[i].on) shake(box[i], i, GetTickCount64() * .001 - box[i].shakeT < .1);
}
void platStill() {
  for (int i = 0; i < 4; i++)
    if (box[i].on) shake(box[i], i, false);
}
