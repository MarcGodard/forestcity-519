// macOS Cocoa window and main(). Was src/window_mac.h in the single-file build.
#include "game_headers.h"
// ---- Cocoa, spoken through the Objective-C runtime --------------------------
template <class Ret, class... A> static Ret msg(id o, const char *s, A... a) {
  return ((Ret (*)(id, SEL, A...))objc_msgSend)(o, sel_registerName(s), a...);
}
static id cls(const char *n) { return (id)objc_getClass(n); }
static id nsstr(const char *s) {
  return msg<id>(cls("NSString"), "stringWithUTF8String:", s);
}
static bool can(id o, const char *s) {
  return o && msg<signed char>(o, "respondsToSelector:", sel_registerName(s));
}
static CGRect msgRect(id o, const char *s) {
#if defined(__x86_64__)
  CGRect r;
  ((void (*)(CGRect *, id, SEL))objc_msgSend_stret)(&r, o, sel_registerName(s));
  return r;
#else
  return msg<CGRect>(o, s);
#endif
}
static CGRect toBacking(id v, CGRect a) {
#if defined(__x86_64__)
  CGRect r;
  ((void (*)(CGRect *, id, SEL, CGRect))objc_msgSend_stret)(
      &r, v, sel_registerName("convertRectToBacking:"), a);
  return r;
#else
  return msg<CGRect>(v, "convertRectToBacking:", a);
#endif
}
// What a program in a folder of its own keeps in a file: its name for the menu
// bar and the Dock, and that it is a game.
__attribute__((used, section("__TEXT,__info_plist"))) static const char INFO[] =
    R"(<?xml version="1.0" encoding="UTF-8"?><plist version="1.0"><dict><key>CFBundleName</key><string>Forest City</string><key>CFBundleDisplayName</key><string>Forest City</string><key>LSApplicationCategoryType</key><string>public.app-category.games</string><key>NSHighResolutionCapable</key><true/></dict></plist>)";
static double now() {
  static mach_timebase_info_data_t tb;
  if (!tb.denom)
    mach_timebase_info(&tb);
  return (double)mach_absolute_time() * tb.numer / tb.denom * 1e-9;
}

struct Window {
  id app = nullptr, win = nullptr, view = nullptr, ctx = nullptr;
  Held held;
  Pacer pace;
  bool quit = false, ready = false, fresh = true, grabbed = false, busy = false,
       menus = true, turning = false;
  int pw = 1, ph = 1;
  float scale = 1;
  double hidden = 0,
         touched =
             0; // fresh: the picture's place on the screen has changed; busy: a
                // picture is being made; turning: on the way to or from full
                // screen, when the system may take the keys away for a moment
  // Looking around with the mouse holds the pointer still and hides it. Both
  // calls count, so each is made once.
  void grab(bool on) {
    if (on == grabbed)
      return;
    grabbed = on;
    CGAssociateMouseAndMouseCursorPosition(!on);
    if (on)
      CGDisplayHideCursor(kCGDirectMainDisplay);
    else
      CGDisplayShowCursor(kCGDirectMainDisplay);
  }
  bool full() const {
    return msg<unsigned long>(win, "styleMask") & (1UL << 14);
  }
  bool seen() const { return msg<unsigned long>(win, "occlusionState") & 2; }
  bool inside(CGPoint q, float edge) const {
    const CGSize b = msgRect(view, "bounds").size;
    return q.x >= edge && q.y >= edge && q.x < b.width - edge && q.y < b.height;
  }
  // The player has gone elsewhere: nothing stays pressed, the pointer is free
  // and the street waits.
  void away() {
    held.none(game.in);
    account.let();
    front.press = false;
    if (turning)
      return;
    grab(false);
    if (ready && game.mode == Game::PLAY) {
      game.mode = Game::PAUSE;
      front.openPause();
    }
  }
  // The gas is W and CMD lies next to the handbrake: a shortcut that would end
  // the game in the middle of it is asked for twice. The mouse, the Dock and a
  // logout are taken at their word.
  bool sure() {
    const id ev = msg<id>(app, "currentEvent");
    if (!ready || (game.mode != Game::PLAY && game.mode != Game::REPLAY) ||
        !ev || msg<unsigned long>(ev, "type") != 10 ||
        now() - msg<double>(ev, "timestamp") > 1)
      return true;
    if (game.mode == Game::REPLAY)
      game.endReplay();
    away();
    front.sel = (int)front.items().size() - 1;
    front.asked = true;
    return false;
  }
  bool active() const { return msg<signed char>(app, "isActive"); }
  void come() {
    if (can(app, "activateIgnoringOtherApps:"))
      msg<void>(app, "activateIgnoringOtherApps:", (signed char)1);
  }
  void leave() {
    static bool done = false;
    if (done)
      return;
    done = true;
    report.leave(false);
    platStill();
    saves.quit(); // first: the line may be slow
    account.quit();
    net.bye();
    grab(false);
    msg<void>(win, "orderOut:", (id) nullptr);
    snd.stop();
    W.shut();
    report.bye(!front.renew &&
               !front.travel); // last: nobody waits for it at the screen
  } // may come from the end of main or from the menu, a logout, the Dock

  void open() {
    app = msg<id>(cls("NSApplication"), "sharedApplication");
    msg<signed char>(app, "setActivationPolicy:", (long)0);
    msg<void>(cls("NSWindow"),
              "setAllowsAutomaticWindowTabbing:", (signed char)0);
    menuBar();
    Class dc = objc_allocateClassPair(objc_getClass("NSObject"),
                                      "GridlockDelegate", 0);
    auto add = [&](const char *s, IMP f, const char *t) {
      class_addMethod(dc, sel_registerName(s), f, t);
    };
    add("windowShouldClose:", (IMP)onClose, "c@:@");
    add("windowDidResignKey:", (IMP)onAway, "v@:@");
    add("applicationDidResignActive:", (IMP)onAway, "v@:@");
    for (const char *s :
         {"windowDidResize:", "windowDidMove:", "windowDidChangeScreen:",
          "windowDidChangeBackingProperties:", "windowDidEnterFullScreen:",
          "windowDidExitFullScreen:", "windowDidFailToEnterFullScreen:",
          "windowDidFailToExitFullScreen:", "windowDidDeminiaturize:",
          "applicationDidChangeScreenParameters:"})
      add(s, (IMP)onPlace, "v@:@");
    add("windowWillEnterFullScreen:", (IMP)onTurn, "v@:@");
    add("windowWillExitFullScreen:", (IMP)onTurn, "v@:@");
    add("applicationShouldTerminate:", (IMP)onTerminate, "Q@:@");
    add("applicationSupportsSecureRestorableState:", (IMP)onYes, "c@:@");
    objc_registerClassPair(dc);
    id del = msg<id>((id)dc, "new");
    msg<void>(app, "setDelegate:", del);
    id main = msg<id>(cls("NSScreen"), "mainScreen");
    CGRect scr =
        main ? msgRect(main, "visibleFrame") : CGRectMake(0, 0, 1280, 800);
    double w = std::min(1440.0, scr.size.width * .92),
           h = std::min(w * .5625, scr.size.height * .9);
    w = h / .5625;
    win = msg<id>(
        msg<id>(cls("NSWindow"), "alloc"),
        "initWithContentRect:styleMask:backing:defer:", CGRectMake(0, 0, w, h),
        (unsigned long)(1 | 2 | 4 | 8), (unsigned long)2, (signed char)0);
    msg<void>(win, "setTitle:", nsstr("Forest City"));
    msg<void>(win, "center");
    msg<void>(win, "setReleasedWhenClosed:", (signed char)0);
    msg<void>(win, "setCollectionBehavior:", (unsigned long)(1 << 7));
    msg<void>(win, "setAcceptsMouseMovedEvents:", (signed char)1);
    msg<void>(win, "setContentMinSize:", CGSizeMake(640, 360));
    msg<void>(win,
              "setColorSpace:", msg<id>(cls("NSColorSpace"), "sRGBColorSpace"));
    msg<void>(win,
              "setBackgroundColor:", msg<id>(cls("NSColor"), "blackColor"));
    msg<void>(win, "setDelegate:", del);
    // GRIDLOCK_SOFT: a Mac without graphics chip draws by itself, picture by
    // picture. Only for trying out that it starts
    const uint32_t attr[] = {99 /*profile*/,
                             0x4100 /*4.1 core*/,
                             5 /*double buffer*/,
                             8 /*colour*/,
                             24,
                             getenv("GRIDLOCK_SOFT") ? 0u : 73u /*accelerated*/,
                             0};
    id pf = msg<id>(msg<id>(cls("NSOpenGLPixelFormat"), "alloc"),
                    "initWithAttributes:", attr);
    if (!pf) {
      fprintf(stderr, "OpenGL 4.1 is not available on this Mac.\n");
      gaveUp("window", "OpenGL 4.1", "not to be had");
      CFUserNotificationDisplayAlert(
          0, kCFUserNotificationStopAlertLevel, nullptr, nullptr, nullptr,
          CFSTR("Forest City cannot start"),
          CFSTR("It needs a graphics chip with OpenGL 4.1, which this Mac does "
                "not offer."),
          nullptr, nullptr, nullptr, nullptr);
      exit(1);
    }
    ctx = msg<id>(msg<id>(cls("NSOpenGLContext"), "alloc"),
                  "initWithFormat:shareContext:", pf, (id) nullptr);
    view = msg<id>(win, "contentView");
    msg<void>(view, "setWantsBestResolutionOpenGLSurface:", (signed char)1);
    msg<void>(ctx, "setView:", view);
    msg<void>(ctx, "makeCurrentContext");
    int one = 1;
    msg<void>(ctx, "setValues:forParameter:", &one,
              (long)222 /*swap interval*/);
    msg<void>(app, "finishLaunching");
    msg<void>(win, "makeKeyAndOrderFront:", (id) nullptr);
    come();
    icon();
    labels();
  }
  // Keys are taken by their place, so W A S D lie under the same fingers on
  // every keyboard. What is printed on them differs: the system is asked, and
  // the keycaps on the screen say Z Q S D in Paris. Letters the game has no
  // type for stay as they are.
  static void labels(const void *layout = nullptr) {
    typedef CFTypeRef (*Current)();
    typedef CFTypeRef (*Property)(CFTypeRef, CFTypeRef);
    typedef OSStatus (*Translate)(const void *, uint16_t, uint16_t, uint32_t,
                                  uint32_t, uint32_t, uint32_t *, unsigned long,
                                  unsigned long *, UniChar *);
    static const Current current =
        (Current)dlsym(RTLD_DEFAULT, "TISCopyCurrentKeyboardLayoutInputSource");
    static const Property property =
        (Property)dlsym(RTLD_DEFAULT, "TISGetInputSourceProperty");
    static const Translate translate =
        (Translate)dlsym(RTLD_DEFAULT, "UCKeyTranslate");
    static const uint8_t CODE[] = {0,  11, 8,  2,  14, 3,  5,  4,  34,
                                   38, 40, 37, 46, 45, 31, 35, 12, 15,
                                   1,  17, 32, 9,  13, 7,  16, 6};
    if (!current || !property || !translate)
      return;
    const CFTypeRef src = layout ? nullptr : current();
    if (src)
      if (const CFTypeRef d =
              property(src, CFSTR("TISPropertyUnicodeKeyLayoutData")))
        layout = CFDataGetBytePtr((CFDataRef)d);
    for (int i = 0; i < 26; i++) {
      uint32_t dead = 0;
      unsigned long n = 0;
      UniChar c[4] = {};
      ink.label[i] = (char)('A' + i);
      if (layout && !translate(layout, CODE[i], 3, 0, 40, 1, &dead, 4, &n, c) &&
          n == 1 && c[0] > 32 && c[0] < 127)
        ink.label[i] = (char)toupper(c[0]);
    }
    if (src)
      CFRelease(src);
  }
  // The picture in the Dock: a cab-yellow plate with the name on it.
  void icon() {
    if (gTown.on)
      return; // Forest City.app has its own
    const int N = 512;
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGContextRef g = CGBitmapContextCreate(nullptr, N, N, 8, N * 4, cs,
                                           kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(cs);
    if (!g)
      return;
    Paint p{g, (float)N, (float)N};
    const CGRect r = CGRectMake(50, 50, 412, 412);
    CGPathRef edge = CGPathCreateWithRoundedRect(r, 92, 92, nullptr);
    CGContextSaveGState(g);
    CGContextSetShadow(g, CGSizeMake(0, -8), 14);
    p.col(rgb(0xfbb51c));
    CGContextAddPath(g, edge);
    CGContextFillPath(g);
    CGContextRestoreGState(g);
    CGContextAddPath(g, edge);
    CGContextClip(g);
    for (int i = 0; i < 18; i++)
      for (int j = 0; j < 2; j++)
        p.fill((i + j) % 2 ? 0xf7f0de : 0x14131a, 50 + i * 23.f, 92 + j * 23.f,
               23.5f, 23.5f);
    p.text("GRID", F_IMPACT, 196, 256, 366, 0x14131a, 344);
    p.text("LOCK", F_IMPACT, 196, 256, 218, 0x14131a, 344);
    p.disc(0xe5361f, 386, 122, 84, 76);
    p.text("'02", F_MARK, 134, 382, 124, 0xffffff, 136, 0, 0x14131a, 13, .12f);
    CGImageRef im = CGBitmapContextCreateImage(g);
    id ns = msg<id>(msg<id>(cls("NSImage"), "alloc"),
                    "initWithCGImage:size:", im, CGSizeMake(N, N));
    msg<void>(app, "setApplicationIconImage:", ns);
    msg<void>(ns, "release");
    CGImageRelease(im);
    CGContextRelease(g);
    CGPathRelease(edge);
  }
  void menuBar() {
    id bar = msg<id>(cls("NSMenu"), "new");
    auto entry = [&](id m, const char *t, const char *act, const char *key,
                     unsigned long mods) {
      id i = msg<id>(msg<id>(cls("NSMenuItem"), "alloc"),
                     "initWithTitle:action:keyEquivalent:", nsstr(t),
                     act ? sel_registerName(act) : (SEL) nullptr, nsstr(key));
      msg<void>(i, "setKeyEquivalentModifierMask:", mods);
      msg<void>(m, "addItem:", i);
      return i;
    };
    auto column = [&](const char *t) {
      id m =
          msg<id>(msg<id>(cls("NSMenu"), "alloc"), "initWithTitle:", nsstr(t));
      msg<void>(entry(bar, t, nullptr, "", 0), "setSubmenu:", m);
      return m;
    };
    const unsigned long CMD = 1UL << 20, OPT = 1UL << 19;
    auto line = [](id m) {
      msg<void>(m, "addItem:", msg<id>(cls("NSMenuItem"), "separatorItem"));
    };
    id m = column("Forest City");
    entry(m, "Hide Forest City", "hide:", "h", CMD);
    entry(m, "Hide Others", "hideOtherApplications:", "h", CMD | OPT);
    entry(m, "Show All", "unhideAllApplications:", "", 0);
    line(m);
    entry(m, "Quit Forest City", "terminate:", "q", CMD);
    m = column("Window");
    entry(m, "Minimize", "performMiniaturize:", "m", CMD);
    entry(m, "Zoom", "performZoom:", "", 0);
    entry(m, "Enter Full Screen", "toggleFullScreen:", "f", CMD);
    line(m);
    entry(m, "Close", "performClose:", "w", CMD);
    msg<void>(app, "setMainMenu:", bar);
  }
  // Hands everything that has happened since the last picture to the game or to
  // the system.
  void pump() {
    const id mode = nsstr("kCFRunLoopDefaultMode");
    while (id ev = msg<id>(
               app, "nextEventMatchingMask:untilDate:inMode:dequeue:", ~0UL,
               (id) nullptr, mode, (signed char)1))
      if (!event(ev))
        msg<void>(app, "sendEvent:", ev);
  }
  // One event; true when nobody else needs to see it. Types: 1-4 buttons down
  // and up, left and right, 5 6 7 pointer moves, 10 11 key down and up, 12
  // shift and its friends, 22 wheel.
  bool event(id ev) {
    const unsigned long ty = msg<unsigned long>(ev, "type"),
                        mods = msg<unsigned long>(ev, "modifierFlags");
    const bool cmd = mods & (1UL << 20);
    touched = now();
    if (!ready)
      return ty == 10 && !cmd;
    Input &in = game.in;
    if (ty == 10) {
      const int c = msg<unsigned short>(ev, "keyCode");
      const bool again =
          msg<signed char>(ev, "isARepeat") || (c < SRC_SHIFT && held.on[c]);
      if (cmd && !again) {
        const char *v = msg<const char *>(
            msg<id>(ev, "charactersIgnoringModifiers"), "UTF8String");
        if (!v || (*v != 'v' && *v != 'V') || !account.wants())
          return false;
        const id s = msg<id>(msg<id>(cls("NSPasteboard"), "generalPasteboard"),
                             "stringForType:", nsstr("public.utf8-plain-text"));
        std::string t = s ? msg<const char *>(s, "UTF8String") : "";
        account.paste(t);
        wipe(t);
        return true;
      }
      const id typed = msg<id>(ev, "characters");
      if (account.key(c, true,
                      typed && !cmd ? msg<const char *>(typed, "UTF8String")
                                    : ""))
        return true;
      if (net.key(c, true, nullptr))
        return true;
      if (!again && c < SRC_SHIFT)
        held.set(c, true, in);
      return true;
    } // kept from the system, which would beep. A key that is held when CMD
      // goes down is no shortcut
    if (ty == 11) {
      if (const int c = msg<unsigned short>(ev, "keyCode"); c < SRC_SHIFT)
        account.key(c, false, ""), held.set(c, false, in);
      return !cmd;
    }
    if (ty == 12) {
      account.key(SRC_SHIFT, mods & (1UL << 17), "");
      net.key(SRC_SHIFT, mods & (1UL << 17), nullptr);
      held.set(SRC_SHIFT, mods & (1UL << 17), in);
      held.set(SRC_CTRL, mods & (1UL << 18), in);
      return false;
    }
    const bool move = ty == 5 || ty == 6 || ty == 7 || ty == 27;
    if (!move && ty != 22 && !(ty >= 1 && ty <= 4))
      return false;
    if (ty == 2)
      held.set(SRC_LEFT, false, in);
    if (ty == 4)
      held.set(SRC_RIGHT, false, in);
    if (move && grabbed) {
      in.mx += (float)msg<double>(ev, "deltaX");
      in.my += (float)msg<double>(ev, "deltaY");
      pads.mouse((float)(fabs(msg<double>(ev, "deltaX")) +
                         fabs(msg<double>(ev, "deltaY"))));
      return false;
    }
    if (ty == 22 &&
        grabbed) { // a slow notch of a mouse says .1 only, a fast one 10
      const float y = (float)msg<double>(ev, "deltaY");
      in.wheel += msg<signed char>(ev, "hasPreciseScrollingDeltas")
                      ? y
                      : sgn(y) * (y != 0);
      return false;
    }
    if (msg<id>(ev, "window") != win || !msg<signed char>(app, "isActive"))
      return false;
    const CGPoint q = msg<CGPoint>(ev, "locationInWindow");
    const CGSize b =
        msgRect(view, "bounds")
            .size; // a click that only brings the window back does nothing else
    if (game.mode == Game::TITLE || game.mode == Game::PAUSE) {
      if (ty == 22)
        front.wheel += (float)msg<double>(ev, "deltaY");
      else
        front.point((float)(q.x / b.width), (float)(1 - q.y / b.height));
      if (ty == 1)
        front.press = inside(q, 0);
      if (ty == 3)
        front.right = inside(q, 0);
      if (ty == 2) {
        front.click = front.press;
        front.press = false;
      }
      return false;
    } // the menus and the map follow the pointer
    if (ty == 1 && !grabbed) {
      if (game.mode == Game::PLAY && inside(q, full() ? 0 : 6))
        grab(true);
    } else if (ty == 1)
      held.set(SRC_LEFT, true, in);
    if (ty == 3 && grabbed)
      held.set(SRC_RIGHT, true, in);
    return ty <= 4 && grabbed; // the first click only takes hold of the mouse;
                               // the rim is for changing the window's size
  }
  // Follows the size of the window, the sharpness of its screen and the
  // screen's beat.
  void place() {
    const CGRect b = toBacking(view, msgRect(view, "bounds"));
    const int w = std::max(1, (int)b.size.width),
              h = std::max(1, (int)b.size.height);
    if (!fresh && w == pw && h == ph)
      return;
    fresh = false;
    pw = w;
    ph = h;
    msg<void>(ctx, "update");
    scale = getenv("GRIDLOCK_SOFT") ? .12f : std::min(1.f, 1700.f / pw);
    id s = msg<id>(win, "screen");
    double hz = 0;
    if (can(s, "maximumFramesPerSecond"))
      hz = (double)msg<long>(s, "maximumFramesPerSecond");
    if (s && hz < 24) {
      id n = msg<id>(msg<id>(s, "deviceDescription"),
                     "objectForKey:", nsstr("NSScreenNumber"));
      if (CGDisplayModeRef m = n ? CGDisplayCopyDisplayMode(
                                       msg<unsigned int>(n, "unsignedIntValue"))
                                 : nullptr) {
        hz = CGDisplayModeGetRefreshRate(m);
        CGDisplayModeRelease(m);
      }
    }
    pace.screen(hz);
    speed.full = full();
  }
  void show() {
    double t = now();
    const double due = t + pace.wait(t);
    if (due > t) {
      glFlush();
      if (t = now(); t < due)
        usleep((useconds_t)((due - t) * 1e6));
      t = now();
    }
    msg<void>(ctx, "flushBuffer");
    pace.shown(t, now());
  } // the graphics chip gets its work before the wait, so that the picture is
    // finished when its turn comes
  void picture() {
    if (busy)
      return;
    busy = true;
    id fp = msg<id>(cls("NSAutoreleasePool"), "new");
    const double t0 = now();
    const float dt = pace.step(t0);
    place();
    if (held.pad(dt, active()))
      touched = t0;
    game.frame(dt, 0, pw, ph, scale * R.scale);
    if (!R.dozing)
      pace.cost((float)(now() - t0) * 1000, R.gpuMs),
          pace.tell(front.sharp != 1, front.sharp == 2);
    speed.picture(t0, (now() - t0) * 1000, R.gpuMs,
                  game.mode == Game::PLAY && !R.dozing, pw, ph, pace.hz);
    show();
    msg<void>(fp, "drain");
    busy = false;
  }
  void loading(float k) {
    id fp = msg<id>(cls("NSAutoreleasePool"), "new");
    pump();
    static bool on = false;
    if (!on && !(on = active()))
      come();
    place();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    front.loading(k, 0, pw, ph);
    msg<void>(ctx, "flushBuffer");
    msg<void>(fp, "drain");
    if (quit) {
      update.turned();
      leave();
      exit(0);
    }
  }
  void run() {
    open();
    report.window();
    saves.open(Saves::folder());
    net.open(Saves::folder());
    rims.open(Saves::folder());
    game.init([this](float k) { loading(k); });
    game.warm(0, pw, ph, scale, [this](float k) { loading(.95f + .05f * k); });
    game.in = Input();
    held.none(game.in);
    ready = true;
    picture();
    snd.start();
    CFRunLoopTimerRef tick = CFRunLoopTimerCreate(
        nullptr, 0, 1 / 60., 0, 0,
        [](CFRunLoopTimerRef, void *w) { ((Window *)w)->picture(); }, &timer);
    CFRunLoopAddTimer(
        CFRunLoopGetMain(), tick,
        CFSTR(
            "NSEventTrackingRunLoopMode")); // while the window is being resized
                                            // or a menu is open the system does
                                            // not come back to the loop below
    while (!quit && !front.quit && !front.travel) {
      id fp = msg<id>(cls("NSAutoreleasePool"), "new");
      pump();
      const bool m0 = menus;
      menus = game.mode == Game::TITLE || game.mode == Game::PAUSE;
      if (menus)
        grab(false);
      else if (m0) {
        front.press = false;
        if (active() &&
            inside(msg<CGPoint>(win, "mouseLocationOutsideOfEventStream"), 0))
          grab(true);
      }
      if (menus != m0)
        labels(); // back in the street the mouse looks around again
      const bool here = active(), see = seen();
      ears.away = !here || (hidden > 0 && now() - hidden > 1);
      if (!here)
        away();
      R.dozing = !see || !here ||
                 (game.mode == Game::PAUSE &&
                  now() - touched >
                      15); // in the background and behind a locked screen there
                           // is no sound, and a menu that nobody touches needs
                           // no sixty pictures a second
      if (see) {
        hidden = 0;
        if (R.dozing)
          usleep(40000);
        picture();
      } else {
        const double t = now();
        if (hidden == 0)
          hidden = t;
        if (t - hidden > 1)
          away();
        usleep(50000);
        static int n = 0;
        if (++n % 10 == 0)
          picture();
      } // nobody can see the window: two pictures a second keep the title in
        // step
      msg<void>(fp, "drain");
    }
    CFRunLoopTimerInvalidate(tick);
    CFRelease(tick);
    leave();
  }
  CFRunLoopTimerContext timer = {0, this, nullptr, nullptr, nullptr};
  static signed char onClose(id, SEL, id);
  static void onAway(id, SEL, id);
  static void onPlace(id, SEL, id);
  static void onTurn(id, SEL, id);
  static unsigned long onTerminate(id, SEL, id);
  static signed char onYes(id, SEL, id) { return 1; }
};
static Window window;
signed char Window::onClose(id, SEL, id) {
  window.quit |= window.sure();
  return 0;
}
void Window::onAway(id, SEL what, id) {
  if (strstr(sel_getName(what), "application"))
    window.turning = false;
  window.away();
}
void Window::onPlace(id, SEL what, id) {
  window.fresh = true;
  if (strstr(sel_getName(what), "FullScreen"))
    window.turning = false;
}
void Window::onTurn(id, SEL, id) { window.turning = true; }
unsigned long Window::onTerminate(id, SEL, id) {
  if (!window.sure())
    return 0;
  window.leave();
  return 1;
}

int main(int argc, char **argv) {
  update.first();
  report.first();
  chooseCity(argc, argv);
  id pool = msg<id>(cls("NSAutoreleasePool"), "new");
  window.run();
  if (front.renew)
    update.leave();
  if (front.travel)
    goToCity(front.cities().file[front.cities().at]);
  msg<void>(pool, "drain");
  return 0;
}
