// Game controllers: evdev, no library. Which button is which follows Documentation/input/gamepad.rst and what the drivers do in truth.
// Files in /dev/input open for the player at the screen because systemd marks joysticks (uaccess); no root, no group needed.
#include "../src/plat_pad.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static const char *const TEST = "Forest City test pad";
static bool testing = false;
static std::string note;

struct Pad {
  int node = 0, fd = -1;
  PlatPad p;
  bool spec = false;   // X and Y by place as the kernel's rules say. xpad and everything that copies it has them the other way round
  bool gas = false;    // Xbox over Bluetooth: triggers on GAS and BRAKE, right stick on Z and RZ
  bool analog = false; // triggers have an axis
  int val[ABS_CNT] = {}, lo[ABS_CNT] = {}, hi[ABS_CNT] = {};
  float axis(int a) const { return hi[a] > lo[a] ? std::clamp((val[a] - lo[a]) * 2.f / (hi[a] - lo[a]) - 1, -1.f, 1.f) : 0; }
  bool old = false;    // first Xbox One pad over Bluetooth: ten buttons counted up without the kernel's gaps
  int button(int code) const {
    static const int ROW[] = {PB_A, PB_B, PB_X, PB_Y, PB_LB, PB_RB, PB_VIEW, PB_MENU, PB_L3, PB_R3};
    if (old) return code >= BTN_SOUTH && code < BTN_SOUTH + 10 ? ROW[code - BTN_SOUTH] : -1;
    switch (code) {
      case BTN_SOUTH: return PB_A;
      case BTN_EAST: return PB_B;
      case BTN_NORTH: return spec ? PB_Y : PB_X;
      case BTN_WEST: return spec ? PB_X : PB_Y;
      case BTN_TL: return PB_LB;
      case BTN_TR: return PB_RB;
      case BTN_TL2: return analog ? -1 : PB_LT;
      case BTN_TR2: return analog ? -1 : PB_RT;
      case BTN_SELECT: case KEY_BACK: return PB_VIEW;
      case BTN_START: return PB_MENU;
      case BTN_THUMBL: return PB_L3;
      case BTN_THUMBR: return PB_R3;
      case BTN_DPAD_UP: return PB_UP;
      case BTN_DPAD_DOWN: return PB_DOWN;
      case BTN_DPAD_LEFT: return PB_LEFT;
      case BTN_DPAD_RIGHT: return PB_RIGHT;
    }
    return -1;
  }
  void set(int b, bool on) {
    if (b < 0) return;
    if (on && !(p.down >> b & 1)) p.hit |= 1u << b;
    p.down = on ? p.down | 1u << b : p.down & ~(1u << b);
    if (!analog && b == PB_LT) p.lt = on;
    if (!analog && b == PB_RT) p.rt = on;
  }
  void moved(int a, int v) {
    if (a < 0 || a >= ABS_CNT) return;
    val[a] = v;
    if (a == ABS_HAT0X) set(PB_LEFT, v < 0), set(PB_RIGHT, v > 0);
    if (a == ABS_HAT0Y) set(PB_UP, v < 0), set(PB_DOWN, v > 0);
    const int rx = gas ? ABS_Z : ABS_RX, ry = gas ? ABS_RZ : ABS_RY, lt = gas ? ABS_BRAKE : ABS_Z, rt = gas ? ABS_GAS : ABS_RZ;
    p.lx = axis(ABS_X), p.ly = -axis(ABS_Y), p.rx = axis(rx), p.ry = -axis(ry);
    if (!analog) return;
    p.lt = axis(lt) * .5f + .5f, p.rt = axis(rt) * .5f + .5f;
    set(PB_LT, p.lt > (p.down >> PB_LT & 1 ? .15f : .3f)), set(PB_RT, p.rt > (p.down >> PB_RT & 1 ? .15f : .3f));
  }
  void ask() {  // everything as it is now: after plugging in, and when the kernel had to drop events
    unsigned char k[KEY_CNT / 8 + 1] = {};
    for (int a = 0; a < ABS_CNT; a++)
      if (hi[a] > lo[a])
        if (input_absinfo q{}; ioctl(fd, EVIOCGABS(a), &q) >= 0) moved(a, q.value);
    if (ioctl(fd, EVIOCGKEY(sizeof k), k) >= 0)
      for (int c = 0; c < KEY_CNT; c++)
        if (const int b = button(c); b >= 0 && !(b >= PB_UP && hi[ABS_HAT0X] > lo[ABS_HAT0X]) && !(analog && (b == PB_LT || b == PB_RT))) set(b, k[c / 8] >> (c % 8) & 1);
  }
  bool read_() {  // false: it is gone
    input_event e[64];
    static_assert(sizeof e / 64 == sizeof(input_event), "");
    bool lost = false;
    for (;;) {
      const ssize_t n = read(fd, e, sizeof e);
      if (n < 0 && errno == EINTR) continue;
      if (n < 0 && errno == EAGAIN) break;
      if (n <= 0) return false;
      for (size_t i = 0; i < n / sizeof *e; i++) {
        if (e[i].type == EV_SYN && e[i].code == SYN_DROPPED) lost = true;
        if (e[i].type == EV_ABS) moved(e[i].code, e[i].value);
        if (e[i].type == EV_KEY && e[i].value != 2) set(button(e[i].code), e[i].value);
      }
    }
    if (lost) ask();
    return true;
  }
};
static std::vector<Pad> pads;

static std::string line(int node, const char *what) {
  char b[512] = "";
  if (FILE *f = fopen(("/sys/class/input/event" + std::to_string(node) + "/device/" + what).c_str(), "r")) {
    if (!fgets(b, sizeof b, f)) *b = 0;
    fclose(f);
  }
  b[strcspn(b, "\n")] = 0;
  return b;
}
static std::vector<unsigned long> words(int node, const char *what) {  // lowest first
  std::vector<unsigned long> o;
  const std::string s = line(node, what);
  for (const char *p = s.c_str(); *p;) {
    char *e;
    o.insert(o.begin(), strtoul(p, &e, 16));
    if (e == p) break;
    for (p = e; *p == ' ';) p++;
  }
  return o;
}
static bool has(const std::vector<unsigned long> &w, int bit) {
  const size_t n = sizeof(long) * 8, i = bit / n;
  return i < w.size() && w[i] >> (bit % n) & 1;
}
static void look() {
  note.clear();
  DIR *d = opendir("/dev/input");
  if (!d) return;
  while (dirent *e = readdir(d)) {
    int node;
    if (sscanf(e->d_name, "event%d", &node) != 1) continue;
    if (std::any_of(pads.begin(), pads.end(), [&](const Pad &q) { return q.node == node; })) continue;
    // sysfs tells what it is without opening it: keyboards and mice are none of our business
    const auto key = words(node, "capabilities/key"), abs = words(node, "capabilities/abs");
    if (!has(key, BTN_SOUTH) || !has(abs, ABS_X) || !has(abs, ABS_Y)) continue;
    const std::string name = line(node, "name");
    if ((name == TEST) != testing) continue;
    Pad q;
    q.node = node;
    q.fd = open(("/dev/input/" + std::string(e->d_name)).c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (q.fd < 0) {
      if (errno == EACCES || errno == EPERM) note = name + " is plugged in, but Linux does not let the game read it. Sign in at this screen, or add yourself to the group input.";
      continue;
    }
    static int count = 0;
    q.p.id = ++count;
    snprintf(q.p.name, sizeof q.p.name, "%s", name.c_str());
    const long maker = strtol(line(node, "id/vendor").c_str(), nullptr, 16);
    q.p.make = maker == 0x054c ? PAD_SONY : maker == 0x057e ? PAD_NINTENDO : PAD_XBOX;
    q.old = maker == 0x045e && strtol(line(node, "id/product").c_str(), nullptr, 16) == 0x02e0;
    q.spec = maker == 0x054c || maker == 0x057e;
    q.gas = has(abs, ABS_GAS) && has(abs, ABS_BRAKE) && !has(abs, ABS_RX);
    q.analog = q.gas || (has(abs, ABS_Z) && has(abs, ABS_RZ) && has(abs, ABS_RX));
    for (int a = 0; a < ABS_CNT; a++)
      if (input_absinfo o{}; has(abs, a) && ioctl(q.fd, EVIOCGABS(a), &o) >= 0) q.lo[a] = o.minimum, q.hi[a] = o.maximum;
    q.ask();
    q.p.hit = 0;
    pads.push_back(q);
    fprintf(stderr, "controller: %s\n", name.c_str());
  }
  closedir(d);
}
int platPads(PlatPad *out, int most) {
  static int watch = -2;
  bool news = false;
  if (watch == -2) {
    watch = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (watch >= 0) inotify_add_watch(watch, "/dev/input", IN_CREATE | IN_ATTRIB | IN_DELETE);  // ATTRIB: the right to read comes a moment after the file
    news = true;
  }
  alignas(inotify_event) char b[4096];
  while (watch >= 0 && read(watch, b, sizeof b) > 0) news = true;
  for (size_t i = 0; i < pads.size();)
    if (pads[i].read_())
      i++;
    else {
      fprintf(stderr, "controller gone: %s\n", pads[i].p.name);
      close(pads[i].fd);
      pads.erase(pads.begin() + i);
    }
  if (news) look();
  int n = 0;
  for (auto &q : pads) {
    if (n < most) out[n++] = q.p;
    q.p.hit = 0;
  }
  return n;
}
const char *platPadNote() { return note.c_str(); }

// A virtual device through /dev/uinput, laid out as xpad, hid-playstation or hid-nintendo do it, so that a script goes the whole way through the kernel.
bool platPadTest(const PlatPad *p) {
  static int fd = -1;
  static int make;
  testing = true;
  if (fd >= 0 && (!p || p->make != make)) ioctl(fd, UI_DEV_DESTROY), close(fd), fd = -1;
  if (!p) return true;
  const bool sony = p->make == PAD_SONY, keys = p->make != PAD_XBOX, pulls = p->make != PAD_NINTENDO;  // keys: triggers are buttons too. pulls: they have an axis
  const int west = keys ? BTN_WEST : BTN_NORTH, north = keys ? BTN_NORTH : BTN_WEST;
  const int KEY[] = {BTN_SOUTH, BTN_EAST, west, north, BTN_TL, BTN_TR, BTN_TL2, BTN_TR2, BTN_SELECT, BTN_START, BTN_THUMBL, BTN_THUMBR};
  const int top = sony ? 255 : 32767, low = sony ? 0 : -32768, pull = sony ? 255 : 1023;
  if (fd < 0) {
    make = p->make;
    fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return false;
    ioctl(fd, UI_SET_EVBIT, EV_KEY), ioctl(fd, UI_SET_EVBIT, EV_ABS);
    for (int i = 0; i < 12; i++)
      if (keys || (i != PB_LT && i != PB_RT)) ioctl(fd, UI_SET_KEYBIT, KEY[i]);
    for (int a : {ABS_X, ABS_Y, ABS_RX, ABS_RY, ABS_Z, ABS_RZ, ABS_HAT0X, ABS_HAT0Y}) {
      uinput_abs_setup s{};
      const bool hat = a >= ABS_HAT0X, trig = a == ABS_Z || a == ABS_RZ;
      if (trig && !pulls) continue;
      s.code = a;
      s.absinfo.minimum = hat ? -1 : trig ? 0 : low;
      s.absinfo.maximum = hat ? 1 : trig ? pull : top;
      s.absinfo.value = hat || trig ? 0 : (top + low + 1) / 2;
      ioctl(fd, UI_ABS_SETUP, &s);
    }
    uinput_setup s{};
    s.id.bustype = BUS_USB, s.id.vendor = sony ? 0x054c : keys ? 0x057e : 0x045e, s.id.product = sony ? 0x0ce6 : keys ? 0x2009 : 0x028e;
    snprintf(s.name, sizeof s.name, "%s", TEST);
    if (ioctl(fd, UI_DEV_SETUP, &s) < 0 || ioctl(fd, UI_DEV_CREATE) < 0) {
      close(fd), fd = -1;
      return false;
    }
  }
  std::vector<input_event> e;
  auto put = [&](int type, int code, int v) {
    input_event q{};
    q.type = type, q.code = code, q.value = v;
    e.push_back(q);
  };
  auto stick = [&](float v) { return (int)lroundf(low + (std::clamp(v, -1.f, 1.f) * .5f + .5f) * (top - low)); };
  put(EV_ABS, ABS_X, stick(p->lx)), put(EV_ABS, ABS_Y, stick(-p->ly)), put(EV_ABS, ABS_RX, stick(p->rx)), put(EV_ABS, ABS_RY, stick(-p->ry));
  if (pulls) put(EV_ABS, ABS_Z, (int)(p->lt * pull)), put(EV_ABS, ABS_RZ, (int)(p->rt * pull));
  for (int i = 0; i < 12; i++)
    if (keys || (i != PB_LT && i != PB_RT)) put(EV_KEY, KEY[i], (p->down >> i & 1) || (i == PB_LT && p->lt > .1f) || (i == PB_RT && p->rt > .1f));
  put(EV_ABS, ABS_HAT0X, (p->down >> PB_RIGHT & 1) - (p->down >> PB_LEFT & 1)), put(EV_ABS, ABS_HAT0Y, (p->down >> PB_DOWN & 1) - (p->down >> PB_UP & 1));
  put(EV_SYN, SYN_REPORT, 0);
  return write(fd, e.data(), e.size() * sizeof e[0]) == (ssize_t)(e.size() * sizeof e[0]);
}
