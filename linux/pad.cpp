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
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

static const char *const TEST = "Forest City test pad", *const TESTRIM = "Forest City test wheel";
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
// ---- wheels and the like ----
struct Rim {
  int node = 0, fd = -1;
  PlatRim r;
  int lo[ABS_CNT] = {}, hi[ABS_CNT] = {};
  static int button(int code) { return code >= BTN_MISC && code < BTN_MISC + 0x60 ? code - BTN_MISC : code >= BTN_TRIGGER_HAPPY && code < BTN_TRIGGER_HAPPY + 32 ? code - BTN_TRIGGER_HAPPY + 0x60 : -1; }
  void set(int b, bool on) {
    if (b < 0 || b >= PlatRim::BUTTONS) return;
    if (on && !r.on(b)) r.hit[b / 32] |= 1u << (b % 32);
    r.down[b / 32] = on ? r.down[b / 32] | 1u << (b % 32) : r.down[b / 32] & ~(1u << (b % 32));
  }
  void moved(int a, int v) {
    if (a < 0 || a >= PlatRim::AXES) return;
    if (a == ABS_HAT0X) set(PlatRim::HAT + 2, v < 0), set(PlatRim::HAT + 3, v > 0);
    else if (a == ABS_HAT0Y) set(PlatRim::HAT, v < 0), set(PlatRim::HAT + 1, v > 0);
    else if (hi[a] > lo[a]) r.axis[a] = std::clamp((v - lo[a]) * 2.f / (hi[a] - lo[a]) - 1, -1.f, 1.f);
  }
  void ask() {
    unsigned char k[KEY_CNT / 8 + 1] = {};
    for (int a = 0; a < ABS_CNT; a++)
      if (hi[a] > lo[a])
        if (input_absinfo q{}; ioctl(fd, EVIOCGABS(a), &q) >= 0) moved(a, q.value);
    if (ioctl(fd, EVIOCGKEY(sizeof k), k) >= 0)
      for (int c = 0; c < KEY_CNT; c++) set(button(c), k[c / 8] >> (c % 8) & 1);
  }
  bool read_() {
    input_event e[64];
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
static std::vector<Rim> rims;

// ---- forces ----
// A thread of its own passes them on, since a wheel may take its time to answer. Each force is sent with an end a quarter of a second away and is renewed while it
// lasts, so that nothing pulls on when the program stands still; when it is gone the kernel takes its forces off by itself.
struct Motor {
  int id, fd;
  bool rim, damper;
  std::atomic<float> a{0}, b{0};  // pull and damping, or the low and the high motor
  std::atomic<double> t{0};
  std::atomic<float> sentA{0}, sentB{0};
  double sentT = 0;
  int one = -1, two = -1;  // effects in the device
  bool ready = false;
  Motor(int id_, int fd_, bool rim_, bool damper_) : id(id_), fd(fd_), rim(rim_), damper(damper_) {}
  ~Motor() { close(fd); }
  static double now() {
    timespec q;
    clock_gettime(CLOCK_MONOTONIC, &q);
    return q.tv_sec + q.tv_nsec * 1e-9;
  }
  void tell(int code, int v) {
    input_event e{};
    e.type = EV_FF, e.code = code, e.value = v;
    if (write(fd, &e, sizeof e) < 0) return;
  }
  void send(ff_effect &e, int &slot, bool on) {
    if (!on && slot < 0) return;
    e.id = slot;
    e.replay.length = 250;
    if (ioctl(fd, EVIOCSFF, &e) < 0) return;
    slot = e.id;
    tell(slot, on);
  }
  void work() {
    const double n = now();
    const bool live = n - t < .1;
    const float x = live ? (float)a : 0, y = live ? (float)b : 0;
    const bool any = x != 0 || y != 0;
    if (x == sentA && y == sentB && (!any || n - sentT < .1)) return;
    if (!any || fabsf(x - sentA) > .002f || fabsf(y - sentB) > .002f || n - sentT > .1) {
      if (!ready) {
        ready = true;
        tell(FF_GAIN, 0xffff);
        if (rim) tell(FF_AUTOCENTER, 0);  // the wheel's own spring would pull against the game's
      }
      if (rim) {
        ff_effect e{};
        e.type = FF_CONSTANT, e.direction = 0x4000, e.u.constant.level = (short)(std::clamp(x, -1.f, 1.f) * 32767);
        send(e, one, x != 0);
        if (damper) {
          ff_effect d{};
          d.type = FF_DAMPER;
          const short k = (short)(std::clamp(y, 0.f, 1.f) * 32767);
          for (auto &q : d.u.condition) q.right_saturation = q.left_saturation = 0x7fff, q.right_coeff = q.left_coeff = k;
          send(d, two, y > 0);
        }
      } else {
        ff_effect e{};
        e.type = FF_RUMBLE, e.u.rumble.strong_magnitude = (unsigned short)(std::clamp(x, 0.f, 1.f) * 65535), e.u.rumble.weak_magnitude = (unsigned short)(std::clamp(y, 0.f, 1.f) * 65535);
        send(e, one, any);
      }
      sentA = x, sentB = y, sentT = n;
    }
  }
};
static auto &motors = *new std::vector<std::shared_ptr<Motor>>;  // never taken down: the thread still looks at them while the program ends
static auto &motorsLock = *new std::mutex;
static void motorOf(int id, float a, float b) {
  static std::atomic<bool> runs{false};
  std::lock_guard<std::mutex> l(motorsLock);
  for (auto &m : motors)
    if (m->id == id) {
      m->a = a, m->b = b, m->t = Motor::now();
      if ((a != 0 || b != 0) && !runs.exchange(true))
        std::thread([] {
          for (;;) {
            std::vector<std::shared_ptr<Motor>> all;
            {
              std::lock_guard<std::mutex> l(motorsLock);
              all = motors;
            }
            for (auto &q : all) q->work();
            all.clear();
            usleep(3000);
          }
        }).detach();
    }
}
void platForce(int rim, float pull, float damp) { motorOf(rim, pull, damp); }
void platRumble(int pad, float low, float high) { motorOf(pad, low, high); }
void platStill() {
  std::vector<std::shared_ptr<Motor>> all;
  {
    std::lock_guard<std::mutex> l(motorsLock);
    for (auto &m : motors) m->t = 0;
    all = motors;
  }
  if (all.empty()) return;
  for (int i = 0; i < 20; i++) {  // until the thread has passed it on, but not for ever
    bool quiet = true;
    for (auto &m : all) quiet &= m->sentA == 0 && m->sentB == 0;
    if (quiet) return;
    usleep(3000);
  }
}
static void motorAdd(int id, int fd, bool rim, bool damper) {
  const int f = dup(fd);
  std::lock_guard<std::mutex> l(motorsLock);
  if (f >= 0) motors.push_back(std::make_shared<Motor>(id, f, rim, damper));
}
static void motorGone(int id) {
  std::lock_guard<std::mutex> l(motorsLock);
  motors.erase(std::remove_if(motors.begin(), motors.end(), [&](auto &m) { return m->id == id; }), motors.end());
}

static bool noted(const char *path, const std::string &name, int &fd) {
  fd = open(path, O_RDWR | O_NONBLOCK | O_CLOEXEC);
  if (fd < 0) fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);  // good enough without forces
  if (fd < 0 && (errno == EACCES || errno == EPERM)) note = name + " is plugged in, but Linux does not let the game read it. Sign in at this screen, or add yourself to the group input.";
  return fd >= 0;
}
static int count = 0;
static void look() {
  note.clear();
  DIR *d = opendir("/dev/input");
  if (!d) return;
  while (dirent *e = readdir(d)) {
    int node;
    if (sscanf(e->d_name, "event%d", &node) != 1) continue;
    if (std::any_of(pads.begin(), pads.end(), [&](const Pad &q) { return q.node == node; }) || std::any_of(rims.begin(), rims.end(), [&](const Rim &q) { return q.node == node; })) continue;
    // sysfs tells what it is without opening it: keyboards and mice are none of our business
    const auto key = words(node, "capabilities/key"), abs = words(node, "capabilities/abs"), ff = words(node, "capabilities/ff");
    const long maker = strtol(line(node, "id/vendor").c_str(), nullptr, 16), model = strtol(line(node, "id/product").c_str(), nullptr, 16);
    const std::string name = line(node, "name"), path = "/dev/input/" + std::string(e->d_name);
    if ((name == TEST || name == TESTRIM) != testing) continue;
    if (has(key, BTN_SOUTH) && has(abs, ABS_X) && has(abs, ABS_Y) && !has(ff, FF_CONSTANT) && !has(abs, ABS_WHEEL)) {  // pads shake, wheels pull
      Pad q;
      q.node = node;
      if (!noted(path.c_str(), name, q.fd)) continue;
      q.p.id = ++count;
      snprintf(q.p.name, sizeof q.p.name, "%s", name.c_str());
      q.p.make = maker == 0x054c ? PAD_SONY : maker == 0x057e ? PAD_NINTENDO : PAD_XBOX;
      q.old = maker == 0x045e && model == 0x02e0;
      q.spec = maker == 0x054c || maker == 0x057e;
      q.gas = has(abs, ABS_GAS) && has(abs, ABS_BRAKE) && !has(abs, ABS_RX);
      q.analog = q.gas || (has(abs, ABS_Z) && has(abs, ABS_RZ) && has(abs, ABS_RX));
      for (int a = 0; a < ABS_CNT; a++)
        if (input_absinfo o{}; has(abs, a) && ioctl(q.fd, EVIOCGABS(a), &o) >= 0) q.lo[a] = o.minimum, q.hi[a] = o.maximum;
      q.ask();
      q.p.hit = 0;
      pads.push_back(q);
      if (has(ff, FF_RUMBLE)) motorAdd(q.p.id, q.fd, false, false);
      fprintf(stderr, "controller: %s\n", name.c_str());
      continue;
    }
    // axes, but none of the things that point: pads to draw on, touch screens, mice, keyboards, and the sensors inside a pad
    bool axis = false, button = false;
    for (int a : {ABS_X, ABS_Y, ABS_Z, ABS_RX, ABS_RY, ABS_RZ, ABS_THROTTLE, ABS_RUDDER, ABS_WHEEL, ABS_GAS, ABS_BRAKE}) axis |= has(abs, a);
    for (int b = BTN_MISC; b < BTN_MISC + 0x60; b++) button |= (b < BTN_LEFT || b > BTN_TASK) && (b < BTN_DIGI || b >= BTN_WHEEL) && has(key, b);
    const bool most = has(abs, ABS_Z) || has(abs, ABS_RZ) || has(abs, ABS_RX) || has(abs, ABS_WHEEL) || has(abs, ABS_GAS) || has(abs, ABS_BRAKE) || has(abs, ABS_THROTTLE) || has(abs, ABS_RUDDER);
    if (!axis || !(button || most) || has(key, BTN_TOUCH) || has(key, BTN_TOOL_PEN) || has(key, BTN_LEFT) || has(key, KEY_A) || has(abs, ABS_MT_SLOT) || has(words(node, "properties"), INPUT_PROP_ACCELEROMETER) || maker == 0x056a) continue;  // the last: Wacom, whose tablets have a part with nothing but buttons and a ring
    Rim q;
    q.node = node;
    if (!noted(path.c_str(), name, q.fd)) continue;
    q.r.id = ++count;
    snprintf(q.r.name, sizeof q.r.name, "%s", name.c_str());
    snprintf(q.r.key, sizeof q.r.key, "%04lx:%04lx", maker & 0xffff, model & 0xffff);
    for (int k = 2; k < 10 && std::any_of(rims.begin(), rims.end(), [&](const Rim &o) { return !strcmp(o.r.key, q.r.key); }); k++) snprintf(q.r.key, sizeof q.r.key, "%04lx:%04lx#%d", maker & 0xffff, model & 0xffff, k);  // two boxes with the same board in them
    for (int a = 0; a < ABS_CNT; a++)
      if (input_absinfo o{}; has(abs, a) && ioctl(q.fd, EVIOCGABS(a), &o) >= 0 && o.maximum > o.minimum) {
        q.lo[a] = o.minimum, q.hi[a] = o.maximum;
        if (a < ABS_HAT0X || a > ABS_HAT0Y) q.r.has |= 1ull << a;
      }
    q.r.force = has(ff, FF_CONSTANT) && (fcntl(q.fd, F_GETFL) & O_ACCMODE) == O_RDWR;
    q.ask();
    memset(q.r.hit, 0, sizeof q.r.hit);
    rims.push_back(q);
    if (q.r.force) motorAdd(q.r.id, q.fd, true, has(ff, FF_DAMPER));
    fprintf(stderr, "wheel or pedals: %s (%s)%s\n", name.c_str(), q.r.key, q.r.force ? ", with force" : "");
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
      close(pads[i].fd), motorGone(pads[i].p.id);
      pads.erase(pads.begin() + i);
    }
  for (size_t i = 0; i < rims.size();)
    if (rims[i].read_())
      i++;
    else {
      fprintf(stderr, "wheel or pedals gone: %s\n", rims[i].r.name);
      close(rims[i].fd), motorGone(rims[i].r.id);
      rims.erase(rims.begin() + i);
    }
  if (news) look();
  int n = 0;
  for (auto &q : pads) {
    if (n < most) out[n++] = q.p;
    q.p.hit = 0;
  }
  return n;
}
int platRims(PlatRim *out, int most) {
  int n = 0;
  for (auto &q : rims) {
    if (n < most) out[n++] = q.r;
    memset(q.r.hit, 0, sizeof q.r.hit);
  }
  return n;
}
const char *platPadNote() { return note.c_str(); }

// The test devices answer when they are told to pull or shake, so that the whole way of a force can be tried.
static std::atomic<float> felt{0};
static std::atomic<int> feltN{0};
static void answers(std::atomic<int> &fd) {
  std::thread([f = (int)fd, &fd] {
    float level[16] = {};
    double until[16] = {};
    while (fd == f) {
      input_event e;
      while (read(f, &e, sizeof e) == sizeof e) {
        if (e.type == EV_UINPUT && e.code == UI_FF_UPLOAD) {
          uinput_ff_upload u{};
          u.request_id = e.value;
          ioctl(f, UI_BEGIN_FF_UPLOAD, &u);
          if (u.effect.type == FF_CONSTANT) level[u.effect.id & 15] = u.effect.u.constant.level / 32767.f, feltN++;
          if (u.effect.type == FF_RUMBLE) level[u.effect.id & 15] = (u.effect.u.rumble.strong_magnitude + u.effect.u.rumble.weak_magnitude) / 65535.f, feltN++;
          u.retval = 0;
          ioctl(f, UI_END_FF_UPLOAD, &u);
        } else if (e.type == EV_UINPUT && e.code == UI_FF_ERASE) {
          uinput_ff_erase u{};
          u.request_id = e.value;
          ioctl(f, UI_BEGIN_FF_ERASE, &u);
          level[u.effect_id & 15] = 0, until[u.effect_id & 15] = 0, feltN++;
          u.retval = 0;
          ioctl(f, UI_END_FF_ERASE, &u);
        } else if (e.type == EV_FF && e.code < 16)
          until[e.code] = e.value ? Motor::now() + .25 : 0;  // as a real one keeps to the length
      }
      float all = 0;
      for (int i = 0; i < 16; i++) all += Motor::now() < until[i] ? level[i] : 0;
      felt = all;
      usleep(1000);
    }
    close(f);
  }).detach();
}

// A virtual device through /dev/uinput, laid out as xpad, hid-playstation or hid-nintendo do it, so that a script goes the whole way through the kernel.
bool platPadTest(const PlatPad *p) {
  static std::atomic<int> fd{-1};
  static int make;
  testing = true;
  if (fd >= 0 && (!p || p->make != make)) ioctl(fd, UI_DEV_DESTROY), fd = -1;  // its thread closes the file
  if (!p) return true;
  const bool sony = p->make == PAD_SONY, keys = p->make != PAD_XBOX, pulls = p->make != PAD_NINTENDO;  // keys: triggers are buttons too. pulls: they have an axis
  const int west = keys ? BTN_WEST : BTN_NORTH, north = keys ? BTN_NORTH : BTN_WEST;
  const int KEY[] = {BTN_SOUTH, BTN_EAST, west, north, BTN_TL, BTN_TR, BTN_TL2, BTN_TR2, BTN_SELECT, BTN_START, BTN_THUMBL, BTN_THUMBR};
  const int top = sony ? 255 : 32767, low = sony ? 0 : -32768, pull = sony ? 255 : 1023;
  if (fd < 0) {
    make = p->make;
    fd = open("/dev/uinput", O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return false;
    ioctl(fd, UI_SET_EVBIT, EV_KEY), ioctl(fd, UI_SET_EVBIT, EV_ABS), ioctl(fd, UI_SET_EVBIT, EV_FF), ioctl(fd, UI_SET_FFBIT, FF_RUMBLE);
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
    s.id.bustype = BUS_USB, s.id.vendor = sony ? 0x054c : keys ? 0x057e : 0x045e, s.id.product = sony ? 0x0ce6 : keys ? 0x2009 : 0x028e, s.ff_effects_max = 16;
    snprintf(s.name, sizeof s.name, "%s", TEST);
    if (ioctl(fd, UI_DEV_SETUP, &s) < 0 || ioctl(fd, UI_DEV_CREATE) < 0) {
      close(fd), fd = -1;
      return false;
    }
    answers(fd);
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

// A wheel like a Logitech G29 through /dev/uinput.
bool platRimTest(const PlatRim *p) {
  static std::atomic<int> fd{-1};
  testing = true;
  if (!p) {
    if (fd >= 0) ioctl(fd, UI_DEV_DESTROY), fd = -1;  // its thread closes the file
    return true;
  }
  static const int AX[] = {ABS_X, ABS_Y, ABS_Z, ABS_RZ};
  if (fd < 0) {
    fd = open("/dev/uinput", O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return false;
    ioctl(fd, UI_SET_EVBIT, EV_KEY), ioctl(fd, UI_SET_EVBIT, EV_ABS), ioctl(fd, UI_SET_EVBIT, EV_FF);
    for (int i = 0; i < 25; i++) ioctl(fd, UI_SET_KEYBIT, i < 16 ? BTN_JOYSTICK + i : BTN_TRIGGER_HAPPY + i - 16);
    ioctl(fd, UI_SET_FFBIT, FF_CONSTANT), ioctl(fd, UI_SET_FFBIT, FF_AUTOCENTER), ioctl(fd, UI_SET_FFBIT, FF_GAIN);
    for (int a : {ABS_X, ABS_Y, ABS_Z, ABS_RZ, ABS_HAT0X, ABS_HAT0Y}) {
      uinput_abs_setup s{};
      s.code = a, s.absinfo.minimum = a >= ABS_HAT0X ? -1 : 0, s.absinfo.maximum = a >= ABS_HAT0X ? 1 : a == ABS_X ? 65535 : 255;
      s.absinfo.value = a >= ABS_HAT0X ? 0 : a == ABS_X ? 32768 : 255;
      ioctl(fd, UI_ABS_SETUP, &s);
    }
    uinput_setup s{};
    s.id.bustype = BUS_USB, s.id.vendor = 0x046d, s.id.product = 0xc24f, s.ff_effects_max = 16;
    snprintf(s.name, sizeof s.name, "%s", TESTRIM);
    if (ioctl(fd, UI_DEV_SETUP, &s) < 0 || ioctl(fd, UI_DEV_CREATE) < 0) return close(fd), fd = -1, false;
    answers(fd);
  }
  std::vector<input_event> e;
  auto put = [&](int type, int code, int v) {
    input_event q{};
    q.type = type, q.code = code, q.value = v;
    e.push_back(q);
  };
  for (int a : AX) put(EV_ABS, a, (int)lroundf((std::clamp(p->axis[a], -1.f, 1.f) * .5f + .5f) * (a == ABS_X ? 65535 : 255)));
  for (int i = 0; i < 25; i++) put(EV_KEY, i < 16 ? BTN_JOYSTICK + i : BTN_TRIGGER_HAPPY + i - 16, p->on(i < 16 ? 0x20 + i : 0x60 + i - 16));
  put(EV_ABS, ABS_HAT0X, p->on(PlatRim::HAT + 3) - p->on(PlatRim::HAT + 2)), put(EV_ABS, ABS_HAT0Y, p->on(PlatRim::HAT + 1) - p->on(PlatRim::HAT));
  put(EV_SYN, SYN_REPORT, 0);
  return write(fd, e.data(), e.size() * sizeof e[0]) == (ssize_t)(e.size() * sizeof e[0]);
}
float platRimSeen(int *sent) {
  if (sent) *sent = feltN;
  return felt;
}
