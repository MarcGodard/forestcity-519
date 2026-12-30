#include "squirrel_art.inc"
#include "handset_squirrel.inc"

// The folding phone. Both faces use Ink's batch. The hinge runs from (0,300) to (300,300).
struct Handset {
  float lift = 0, fold = 0, press = 0, pointerT = 0;
  vec2 point{150, 365};
  int launch = 0;
  float repeat = 0, nearbyT = 0;
  int onLine = -1;
  static bool active() { return gigs.phone() || riding.open; }
  static bool choosing() { return !gigs.row.empty() || ridingList(); }
  static constexpr float scale = .94f;
  static constexpr unsigned snow = 0xf6fbff, mint = 0x78f5c9, night = 0x07132a;
  static vec4 c(unsigned h, float a = 1) {
    const vec3 q = rgb(h);
    return {q.x, q.y, q.z, a};
  }
  static bool home() { return !gigs.row.empty() && gigs.title.empty(); }
  static bool timetable() { return !gigs.row.empty() && gigs.row[0].does == Gigs::BUSMAP; }
  static bool onJob() { return gigs.row.size() >= 2 && (gigs.row[1].does == Gigs::DROP || gigs.row[1].does == Gigs::CONFIRM) && !gigs.job.empty(); }
  static int first() { return std::max(0, (int)gigs.at - 6); }
  static int over(vec2 p) {
    if (p.x < 18 || p.x > 282) return -1;
    if (p.y > 524 && p.y < 579) return p.x > 198 ? -2 : ridingList() ? (int)riding.at : (int)gigs.at;
    if (nuts.on()) return nuts.over(p.y);
    if (ridingList()) return p.y < 140 || p.y >= 512 ? -1 : fromStop() + (int)((p.y - 140) / 62);
    if (home()) {
      if (p.y < 264 || p.y > 519) return -1;
      return (int)((p.y - 264) / 85) * 3 + (int)((p.x - 18) / 88);
    }
    if (gigs.browsing()) {
      if (p.y >= 471 && p.y < 518) return gigs.placesOnPage() + (p.x > 150);
      return p.y < 134 || p.y >= 134 + gigs.placesOnPage() * 110 ? -1 : (int)((p.y - 134) / 110);
    }
    if (timetable()) return p.y < 103 || p.y >= 516 ? -1 : first() + (int)((p.y - 103) / 59);
    if (chapter()) return p.y < 318 || p.y >= 510 ? -1 : (int)((p.y - 318) / 48);
    if (shelf()) return p.y < 107 || p.y >= 299 ? -1 : fromStory() + (int)((p.y - 107) / 48);
    if (onJob()) {
      if (gigs.row[1].does == Gigs::CONFIRM) return p.y < 403 || p.y > 511 ? -1 : (int)(p.y >= 457);
      if (p.y < 462 || p.y > 508) return -1;
      if (p.x < 55 || p.x > 245) return -3;
      return (int)gigs.at;
    }
    return p.y < 123 || p.y >= 515 ? -1 : first() + (int)((p.y - 123) / 56);
  }
  void keys(Input &in, float dt) {
    if (!choosing()) return;  // The folded offer leaves the mouse on the street, and Enter to the chat.
    if (in.hit[K_OK]) in.hit[K_OK] = false, in.hit[K_ACT] = true;
    if (gigs.inBook()) return bookKeys(in, dt);
    const bool bus = ridingList();
    if (in.hit[K_BACK]) in.hit[K_T] = true;
    if (bus) in.hit[K_ENTER] = false;
    size_t &at = bus ? riding.at : gigs.at;
    const int n = bus ? stopCount() : (int)gigs.row.size(), old = (int)at;
    const bool moved = !pads.on && (in.mx || in.my);
    if (n && (moved || in.hit[K_TOUCH])) {
      point.x = clampf(point.x + in.mx, 16, 284);
      point.y = clampf(point.y + in.my, 16, 584);
      in.mx = in.my = 0;
      pointerT = 2;
      const int i = over(point);
      if (i == -3 && in.hit[K_TOUCH]) at = (old + (point.x < 150 ? n - 1 : 1)) % n;
      if (i >= 0 && i < n) {
        at = i;
        if (in.hit[K_TOUCH]) in.hit[K_ACT] = true;
      }
      if (i == -2 && in.hit[K_TOUCH]) in.hit[K_T] = true;
    }
    if (bus && in.hit[K_T]) {
      in.hit[K_T] = in.hit[K_ACT] = false;
      riding.open = false;
      riding.noticeT = 0;
      return;
    }
    if (!n) return;
    const auto arrows = [&](const bool *k) {
      return k[K_NAVR] - k[K_NAVL] + (k[K_NAVD] - k[K_NAVU]) * (home() ? 3 : 1);
    };
    int d = arrows(in.hit) + (in.wheel < 0) - (in.wheel > 0);
    in.wheel = 0;
    if (d || !arrows(in.down)) repeat = .35f;
    else if ((repeat -= dt) <= 0) d = arrows(in.down), repeat = .115f;
    for (int i = K_NAVU; i <= K_BACK; i++) in.hit[i] = false;
    if (d) at = (old + d + n * 4) % n, pointerT = 0;
    if (old != (int)at) {
      if (shelf()) stories.sure = false;
      if (bus) riding.openT = 0;
      else gigs.pageT = 0;
      press = 1;
      snd.play(SX_TAP, .28f, 0, 1.65f);
    }
  }
  void step(float dt) {
    nuts.step();
    post(dt);
    if (gigs.inBook() && mail.town && !mail.at && fold > .97f) mail.unread = false;
    const bool ridingNotice = riding.on && riding.noticeT > 0 && riding.door < 0;
    if (friends.live && !gigs.inBook()) friends.close();
    if (rivals.shutPhone) rivals.shutPhone = false, gigs.row.clear();
    if (rivals.wantPage) {
      rivals.wantPage = false;
      if (!gigs.phone()) gigs.title = "Contacts", gigs.at = 0, gigs.row = {{Gigs::BOOK, "Contacts", nullptr}}, openBook(), mail.town = false, friends.toTrack(), snd.play(SX_TAP, .5f, 0, 1.4f);
    }
    const int who = caller();
    if (who >= 0 && who != onLine) snd.play(SX_BUZZ, .6f);
    onLine = who;
    const bool up = (active() || ridingNotice || message() || who >= 0) && !hero.dead && !hero.busted;
    const bool open = up && choosing();
    if (!lift && !up) return;
    const float d = std::min(dt, .05f);
    const float before = fold;
    if (open && lift > .84f) fold = sat(fold + d * 2.65f);
    if (!open) fold = sat(fold - d * 3.55f);
    if (fold >= .89f && before < .89f) snd.play(SX_HINGE, .54f);
    if (fold <= .14f && before > .14f) snd.play(SX_HINGE, .62f, 0, .81f);
    if (up) lift = sat(lift + d * 4.5f);
    else if (fold < .25f) lift = sat(lift - d * 5.2f);
    press = std::max(0.f, press - 6 * d);
    if (timetable() && (nearbyT -= dt) <= 0) {
      nearbyT = 1;
      for (auto &q : busPage.nearby) {
        q.metres = len(transit.stop[q.stop].p - vec2{hero.p.x, hero.p.z});
        if (q.way >= 0 && q.when < Transit::now() - 15) {
          const auto a = transit.next(q.stop, Transit::now(), 1);
          if (a.empty()) q.way = -1;
          else q.way = transit.trip[a[0].trip].way, q.when = a[0].t;
        }
      }
    }
    if (home()) {
      for (auto &q : gigs.row) {
        if (q.does == Gigs::GO_DRIVE) q.no = gigs.bar(Gigs::DRIVER);
        if (q.does == Gigs::GO_BRING) q.no = gigs.bar(Gigs::COURIER);
      }
    }
    pointerT = std::max(0.f, pointerT - dt);
    hud.phoneRoom = 308.f * smooth(0, .52f, lift);
    hud.phoneOffer = up && !gigs.offer.empty();
    hud.phoneKeys = open || hud.phoneOffer;
    hud.phoneBack = nuts.on() ? nuts.page != SquirrelPage::ROOT : gigs.inBook() && pads.on && !friends.who.empty();
    hud.phoneWrite = gigs.inBook() && friends.writing() && !pads.on;
    if (!lift) point = {150, 365}, pointerT = 0;
  }
  static void lens(float x, float y, float r) {
    ink.disc(x, y, r, c(0x080914), 1.6f, c(0x769194));
    ink.ring(x, y, r * .72f, .9f, c(0x303453));
    ink.disc(x, y, r * .54f, c(0x122747));
    ink.disc(x, y, r * .32f, c(0x010109));
    ink.disc(x - r * .25f, y - r * .32f, r * .14f, c(0x85dcfe, .8f));
    ink.disc(x + r * .19f, y + r * .29f, r * .1f, c(0x906cf6));
  }
  static void rail(float x, float y, float h) {
    ink.box(x, y, 6, h, 3, c(0xedfffa), c(0x526666), 1, c(0x14262f));
    ink.box(x + 1.5f, y + 4, 2, h - 8, 1, c(0x748589), c(0xdaf8e5));
  }
  static void body(float top) {
    const float h = 600 - top;
    ink.shade(-3, top + 9, 306, h, 42, 18, c(0, .56f));
    ink.box(0, top, 300, h, 39, c(0xd5ede3), c(0x476965), 1.5f, c(0x12212b));
    ink.box(2, top + 2, 296, h - 6, 37, c(0x456666), c(0xc0d3c7), 1.2f, c(0xe6fbf1));
    ink.box(5, top + 4, 290, h - 10, 34, c(0x020610), c(0x091021), 1.6f, c(0x0f1a1f));
    for (float x : {1.f, 295.f}) {
      ink.box(x, 544, 4, 4, .5f, c(0x324545));
      ink.box(x, top + 52, 4, 4, .5f, c(0x324545));
      ink.grad(x, 451, 4, 77, c(snow, .02f), c(snow, .45f));
    }
    rail(298, 360, 41);
  }
  static void hinge() {
    for (float x : {-3.f, 292.f}) {
      ink.box(x, 285, 11, 30, 3, c(0x1d3941), c(0x070d18), 1, c(0x0b141c));
      ink.grad(x + 1, 287, 9, 10, c(0x446866), c(0xd4e9da));
      ink.grad(x + 1, 297, 9, 15, c(0xffffff), c(0x35464e));
      ink.box(x + 1, 300, 9, 1.4f, 0, c(0x0a1e28));
    }
    ink.grad(9, 289, 282, 10, c(0, 0), c(0, .13f));
    ink.grad(9, 299, 282, 10, c(snow, .095f), c(snow, 0));
  }
  static void status(bool clock) {
    if (clock) ink.text(FN_BODY, 14, 33, 32, c(snow), Env::clock(gEnv.hour));
    else ink.text(FN_CAPS, 14, 33, 32, c(snow), "LONDON");
    for (int i = 0; i < 4; i++) ink.box(212 + i * 4, 37 - 3 * (i + 1), 3, 3 * (i + 1), 1, c(snow));
    ink.box(236, 26, 25, 12, 3, c(0x142442), c(0x142442), 1.2f, c(snow));
    ink.box(262, 29, 2, 6, 1, c(snow));
    ink.box(238, 28, 21 - gEnv.hour * .43f, 8, 1.5f, c(mint));
  }
  static void sky() {
    const bool dark = gEnv.night() > .45f;
    const int ic = gEnv.rain > .1f ? gEnv.white > .5f ? IC_SNOW : IC_RAIN : gEnv.fog > .25f ? IC_FOG : dark ? IC_MOON : IC_SUN;
    ink.icon(ic, 238, 70, 30, c(ic == IC_SUN ? 0xffdf8b : snow));
    if (gEnv.cloud > .55f && gEnv.rain <= .1f && ic != IC_FOG) {
      ink.disc(244, 75, 7, c(0xdceeff));
      ink.box(232, 74, 25, 8, 4, c(0xdceeff));
    }
    ink.fit(FN_BODY, 20, 244, 103, c(snow), fmt("%.0f°C", gEnv.air()), 71, 0);
  }
  // A print of Blackfriars Bridge, looking down the Thames towards town.
  static void london() {
    const float dark = gEnv.night(), sun = sat(gEnv.sunAt(gEnv.day, gEnv.hour).y);
    const float day = smooth(.01f, .65f, sun);
    const auto wash = [&](unsigned midday, unsigned dusk, unsigned midnight) {
      const vec3 q = lerp(lerp(rgb(dusk), rgb(midday), day), rgb(midnight), dark);
      return vec4{q.x, q.y, q.z, 1};
    };
    const auto horizon = wash(0x8dd3de, 0xffae77, 0x725296);
    ink.box(10, 10, 280, 579, 30, wash(0x164175, 0x24275b, 0x070e2d), c(0x030b1e));
    ink.grad(10, 48, 280, 134, c(0x5253a1, 0), wash(0x438bc2, 0xd46083, 0x263871));
    ink.grad(10, 182, 280, 50, wash(0x438bc2, 0xd46083, 0x263871), horizon);
    const float x0 = 80 + 24 * cosf(gEnv.hour * PI / 12), y0 = 202 - sun * 28;
    ink.disc(x0, y0, 24, c(0xffefad, 1 - dark));
    if (dark > 0) {
      for (int i = 1; i < 27; i++) ink.disc(17 + (i * 77 % 263), 53 + i * 37 % 112, i % 5 ? .65f : 1, c(snow, dark * .8f));
      ink.disc(75, 176, 23, c(0xcdefff, dark));
      ink.disc(83, 170, 21, c(0x243769, dark));
    }
    for (int i = 0; i < 5; i++)
      ink.box(12 + (i * 49 % 192), 151 + i * 9, 39 + i * 6, 2 + i % 3, 2, c(0xffe5ce, .46f * (1 - dark)));
    for (int i = 0; i < 20; i++) {
      const float h = 10 + (i * 67 % 22);
      ink.box(10 + i * 14, 224 - h, 14, h, 0, wash(0x597e9e, 0x965a7e, 0x433a70));
    }
    const auto tower = [&](float x, float y, float w) {
      ink.box(x, y, w, 223 - y, 0, wash(0x204872, 0x3e335e, 0x171d42));
      ink.box(x, y, w * .26f, 223 - y, 0, c(0xffc78c, .32f - .21f * dark));
      for (int i = 0; y + 5 + 5 * i < 220; i++)
        ink.box(x + w * .35f, y + 4 + 5 * i, w * (i % 3 ? .49f : .28f), 1.4f, 0, c(i % 4 ? 0xb0c9e9 : 0xffd487, i % 4 ? .29f : .50f + .42f * dark));
    };
    tower(98, 186, 17);
    tower(124, 165, 19);
    tower(149, 157, 19);
    tower(173, 183, 20);
    tower(199, 142, 34);
    for (float x : {202.f, 211.f, 220.f}) ink.box(x, 142, 1, 74, 0, c(0xc3e3ff, .42f));
    ink.box(207, 127, 18, 20, 0, c(0x233b60));
    for (int i = 0; i < 4; i++) {
      const float x = 200 + i * 8;
      ink.poly({{x, 140}, {x + 4, 128}, {x + 8, 140}}, c(0x84a1b8));
      ink.box(x, 140, 8, 16, 0, c(i % 2 ? 0x304e72 : 0x58799b));
    }
    ink.box(199, 155, 34, 3, 0, c(night));
    tower(242, 178, 23);
    for (int i = 0; i < 40; i++) ink.disc(21 + i * 6.6f, 219 - i * 41 % 11, 6 + i % 6, wash(0x163e50, 0x312a4b, 0x131733));
    ink.grad(10, 222, 280, 133, wash(0x609dba, 0xde8384, 0x495385), c(0x14213d));
    for (int i = 0; i < 31; i++) ink.box(17 + i * 37 % 222, 224 + i * 43 % 99, 16 + i % 11, 1.6f, .8f, c(0xffe4b0, .55f - i * .014f));
    const auto bow = [](float x) { const float t = (x - 150) / 126; return 210 + 36 * t * t; };
    for (int i = 0; i < 14; i++) {
      const float x = 24 + 18 * i;
      stroke({x, bow(x)}, {x + 18, bow(x + 18)}, 5, c(night));
      stroke({x, bow(x) - 2}, {x + 18, bow(x + 18) - 2}, 1.5f, c(0x60a393));
      if (i) stroke({x, bow(x)}, {x, 246}, 2, c(night));
      if (i && i < 13) {
        stroke({x, bow(x)}, {x + 18, 246}, 1.3f, c(night));
        stroke({x + 18, bow(x + 18)}, {x, 246}, 1.3f, c(night));
      }
    }
    ink.box(10, 241, 280, 1.5f, 0, c(night));
    ink.box(10, 245, 280, 5, 0, c(night));
    for (float x : {15.f, 271.f}) ink.box(x, 249, 14, 14, 0, c(night));
    ink.grad(10, 250, 280, 105, c(night, 0), c(0x14213d));
    ink.grad(10, 355, 280, 203, c(0x14213d), c(0x040b1f, 0));
  }
  static void badge(float x, float y, int n) {
    if (n <= 0) return;
    const float r = n < 10 ? 10 : 14;
    ink.box(x - r, y - 10, 2 * r, 20, 10, c(0xff4359), c(0xe42f42), 1, c(snow));
    ink.text(FN_CAPS, 14, x, y, c(snow), fmt("%d", std::min(n, 99)), 0);
  }
  static void footer(const std::string &action, const char *back = "Close") {
    ink.box(22, 526, 256, 43, 17, c(0x203650), c(0x12263d), 1, c(0x39506b));
    const float x = 42 + ink.key(35, 547, "E", 13, mint);
    ink.fit(FN_BODY, 17, x, 548, c(snow), action, 193 - x);
    const float b = 209 + ink.key(203, 547, "T", 13, snow);
    ink.fit(FN_BODY, 15, b, 548, c(snow), back, 272 - b);
    ink.box(119, 578, 62, 3, 1.5f, c(snow, .65f));
  }
  static void icon(int i, float x, float y) {
    static const unsigned top[] = {0x63ffeb, 0xffcc5f, 0x6fa5ff, 0xe698ff, 0xfafdd8, 0x90e8fe, 0x8ff39a, 0xfdd9ac, 0xffce62};
    static const unsigned low[] = {0x18b7ba, 0xff6b27, 0x3353ce, 0x8138c8, 0x9becb5, 0x249ad4, 0x18bd73, 0xe8854d, 0xffac37};
    static const int symbols[] = {IC_CAR, IC_JOB, IC_TRUCK, IC_STORY, IC_PIN, IC_PHONE, IC_BANK, IC_TREE, IC_TAPE};
    ink.shade(x - 26, y - 22, 52, 53, 16, 5, c(0x010516, .62f));
    ink.box(x - 25, y - 25, 50, 50, 15, c(top[i]), c(low[i]), 1, c(snow, .42f));
    if (i == 1) {
      ink.ring(x, y - 10, 7, 3, c(night));
      ink.box(x - 14, y - 9, 28, 24, 4, c(night));
      ink.arc(x, y, 8, 2.5f, .2f, PI - .2f, c(0xffbe5b));
    } else if (i == 2) {
      ink.box(x - 13, y - 16, 26, 29, 5, c(snow));
      ink.box(x - 10, y - 10, 20, 13, 2, c(0x2e59bd));
      for (float a : {-8.f, 8.f}) {
        ink.disc(x + a, y + 8, 2, c(0x224884));
        ink.box(x + a - 3, y + 12, 6, 4, 1, c(snow));
      }
    } else if (i == 8) {
      SquirrelArt::logo(x,y,47,0xffbf49);
    } else {
      if (i == 4) {
        ink.line({x - 20, y + 11}, {x + 19, y - 9}, 5, c(snow));
        ink.line({x - 9, y - 19}, {x + 8, y + 19}, 4, c(snow));
      }
      ink.icon(symbols[i], x, y, 34, c(i == 4 ? 0xee3b4a : i == 3 || i == 5 ? snow : night));
    }
  }
  void desktop() const {
    london();
    const std::string clock = Env::clock(gEnv.hour);
    const auto digits = clock.substr(0, clock.size() - 3);
    const float z = ink.fit(FN_DIN, 57, 30, 86, c(snow), digits, 139);
    ink.text(FN_BODY, 15, 35 + ink.width(FN_DIN, z, digits), 96, c(snow), clock.substr(clock.size() - 2));
    ink.text(FN_BODY, 17, 32, 132, c(snow), Env::date(gEnv.day));
    sky();
    for (int i = 0; i < (int)gigs.row.size(); i++) {
      const float x = 62 + 88 * (i % 3), y = 297 + 85 * (i / 3);
      const bool on = i == (int)gigs.at;
      if (on) ink.box(x - 41, y - 34, 82, 81, 18, c(snow, .22f), c(snow, .10f), 1.6f, c(snow));
      Ink::Turn tap(ink, x, y, 0, on ? 1.04f - press * .13f : 1.f);
      icon(i, x, y);
      ink.fit(FN_BODY, 15.5f, x, y + 36, c(snow), gigs.row[i].s, 74, 0);
      if (gigs.row[i].does == Gigs::BIDS) {
        if (!gigs.choices.empty()) badge(x + 22, y - 22, (int)gigs.choices.size());
        else ink.disc(x + 22, y - 22, 6, c(mint), 1.5f, c(night));
      }
      if (i == 8 && nuts.newOne()) ink.disc(x+22,y-22,6,c(mint),1.5f,c(night));
      if (i == 3 && callingStory() >= 0) badge(x + 22, y - 22, 1);
      if (i == 5) badge(x + 22, y - 22, mail.unread + (friends.on() ? friends.fresh() + !friends.asks.empty() : 0));
      if (i == 7) badge(x + 22, y - 22, stamps.bright + cards.bright);
      if (i == 2 && busPage.follows) badge(x + 22, y - 22, 1);
    }
    const auto &r = gigs.row[gigs.at];
    footer(r.no ? r.no : r.does == Gigs::GO_DRIVE ? "Drive with CANOE" : r.does == Gigs::GO_BRING ? "Deliver food" : r.does == Gigs::BIDS ? "View offers" : "Open " + r.s);
  }
#include "handset_bus.inc"
#include "handset_local.inc"
#include "handset_contacts.inc"
#include "handset_stories.inc"
  static void list() {
    ink.box(10, 10, 280, 579, 30, c(0x183756), c(night));
    ink.fit(FN_CAPS, 30, 28, 84, c(snow), gigs.title, 244);
    if (gigs.title == "Wallet") {
      ink.box(25, 126, 250, 133, 22, c(0x87f8c7), c(0x26c499));
      ink.text(FN_BODY, 17, 45, 155, c(night), "In the bank");
      ink.fit(FN_CAPS, 43, 45, 208, c(night), "$" + commas(bank.has[0] + bank.has[1]), 208);
      const auto line = [&](float y, const char *s, long n) {
        ink.text(FN_BODY, 18, 32, y, c(snow), s);
        ink.text(FN_BODY, 19, 266, y, c(mint), "$" + commas(n), 1);
      };
      line(290, "Savings", bank.has[0]);
      line(326, "Investment", bank.has[1]);
      line(362, "Pocket", hero.cash);
      line(420, "Job income", gigs.earned);
      ink.text(FN_BODY, 16, 32, 455, c(snow), fmt("%d rides, %d deliveries", gigs.rides, gigs.drops));
      return footer("Home");
    }
    for (int i = first(); i < std::min(first() + 7, (int)gigs.row.size()); i++) {
      const float y = 150 + (i - first()) * 56;
      const bool on = i == (int)gigs.at;
      ink.box(23, y - 25, 254, 50, 12, c(on ? mint : 0x203953));
      const auto words = ink.wrap(FN_BODY, 17, gigs.row[i].s, 228);
      for (size_t j = 0; j < words.size() && j < 2; j++) ink.fit(FN_BODY, 17, 36, y + (words.size() > 1 ? j * 20.f - 10.f : 0), c(on ? night : snow), words[j], 228);
    }
    footer("Choose");
  }
#include "handset_jobs.inc"
  void cover() const {
    ink.box(3, 301, 294, 295, 34, c(0xb6d6cd), c(0x557c80), 1.5f, c(0xe9ffeb));
    ink.box(9, 307, 282, 282, 30, c(0x040816), c(0x0e2133), 2, c(0x263843));
    ink.box(149, 314, 133, 56, 26, c(0x17212b), c(0x09101d), 1.3f, c(0x526470));
    lens(178, 342, 23);
    lens(231, 342, 23);
    ink.disc(267, 342, 6, c(0xfff8d6), 1.5f, c(0xd5ded1));
    Ink::Dim light(ink, smooth(.23f, .9f, lift) * (1 - smooth(.1f, .4f, fold)));
    ink.fit(FN_CAPS, 23, 25, 342, c(snow), Env::clock(gEnv.hour), 118);
    if (!gigs.offer.empty()) return offer();
    if (caller() >= 0) return call();
    if (message() && !active() && ink.blank.empty()) return preview();
    if (riding.on && riding.bus() && riding.bus()->to()) return nextStop();
    if (nuts.newOne()) return nuts.cover();
    ink.icon(IC_TREE, 150, 452, 78, c(mint));
    ink.text(FN_BODY, 19, 150, 525, c(snow), Env::date(gEnv.day), 0);
  }
  void draw() {
    if (hud.help || missions.talking() || hero.dead || hero.busted) return;
    if (!lift) {
      if (!gigs.as || missions.cur >= 0) return;
      const char *why = gigs.bar(gigs.as);
      const std::string s = std::string(Gigs::app(gigs.as)) + (why ? std::string(": ") + why : hero.heat > 0 ? ": lose the police" : ": waiting for an order");
      const float w = ink.width(FN_BODY, 15, s) + 40, y = hud.cornerY + 30, x = ink.W - 28 - w;
      for (auto &b : hud.busy)
        if (b.x < x + w && b.x + b.w > x && b.y < y + 26 && b.y + b.h > y) return;
      ink.plate(x, y, w, 26, .74f, 7);
      ink.icon(IC_PHONE, x + 15, y + 13, 15, c(Gigs::colour(gigs.as)));
      ink.text(FN_BODY, 15, x + 28, y + 13.5f, c(snow), s);
      return hud.take(x, y, w, 26);
    }
    const float t = smooth(0, 1, lift), a = PI * fold, slope = cosf(a);
    const float top = 300 + 300 * std::min(0.f, slope);
    const float x = ink.W - 24 - 300 * scale, y = lerp(465.f, 88.f, t) - top * scale * .5f;
    hud.take(x - 10, y + top * scale - 8, 300 * scale + 20, (600 - top) * scale + 16);
    Ink::Turn placement(ink, 0, 0, 0, scale);
    ink.tf.x = x + (1 - t) * 95;
    ink.tf.y = y + (1 - t) * 152;
    Ink::Turn tilt(ink, 150, 450, .19f * (1 - t) - .035f * sinf(a));
    const float turn = sinf(a);
    // Transform about the actual hinge in local coordinates, even as his hand tilts.
    const auto lid = [&](size_t start, bool outside) {
      if (fold == 0 || fold == 1) return;
      const auto &q = ink.tf;
      for (size_t i = start; i < ink.vb.size(); i++) {
        auto &v = ink.vb[i];
        const float u = v.x - q.x, w = v.y - q.y;
        const float h = (w * q.c - u * q.s) / (scale * scale) - 300;
        if (!outside && h >= 0) continue;
        const float k = 1 / (1 - fabsf(h) * turn * .00032f);
        const float dx = ((u * q.c + w * q.s) / (scale * scale) - 150) * (k - 1);
        const float dy = h * (k * fabsf(slope) - 1);
        v.x += dx * q.c - dy * q.s;
        v.y += dy * q.c + dx * q.s;
      }
    };
    if (slope > 0) {
      body(300);
      ink.box(8, 296, 284, 28, 10, c(0xc2d9d6), c(0x32464f), 1.4f, c(0x13212a));
      const size_t start = ink.vb.size();
      cover();
      ink.box(7, 310, 285, 280, 32, c(snow, turn * .10f), c(snow, .0f));
      ink.box(8, 581, 284, 15, 7, c(0xc7e5da, turn), c(0x284450, turn));
      lid(start, true);
    } else {
      const size_t start = ink.vb.size();
      body(0);
      rail(298, 96, 75);
      if (fold > .68f && choosing()) {
        Ink::Dim light(ink, smooth(.68f, .97f, fold));
        if (ridingList()) stops();
        else if (gigs.inBook()) contacts();
        else if (home()) desktop();
        else if (nuts.on()) nuts.draw(), footer(nuts.action(),nuts.page == SquirrelPage::ROOT ? "Close" : "Back");
        else if (gigs.browsing()) offers();
        else if (onJob()) trip();
        else if (timetable()) buses();
        else if (chapter() || shelf()) library();
        else list();
        status(!home());
        if (pointerT > 0) ink.disc(point.x, point.y, 6, c(snow, .92f), 1.5f, c(night));
      }
      ink.box(10, 10, 280, 280, 30, c(snow, turn * .14f), c(snow, 0));
      lens(150, 21, 5.6f);
      ink.box(126, 6, 48, 3, 1.5f, c(0x243340));
      lid(start, false);
    }
    hinge();
  }
};
static Handset handset;

void Missions::gigIdle(float dt) { gigs.idle(dt, riding.open); }

void Gigs::open(bool trip) {
  row.clear(), title.clear();
  const bool news = Handset::playersWaiting() || handset.mail.unread;
  const bool story = missions.cur == Missions::STORY;
  trip = trip && missions.cur == Missions::GIG && !job.empty();
  if (story) {
    title = "Stories";
    row = {{AWAY, "Keep going", nullptr}, {TALES, "All stories", nullptr}, {TALEEND, "Leave it for another day", nullptr}};
  } else if (trip) {
    title = app(as);
    row = {{AWAY, "Keep going", nullptr}, {DROP, !aboard ? "Cancel this trip" : as == DRIVER ? "Let " + job[0].who + " out here" : "Give up the order", nullptr}};
  } else {
    row = {{as == DRIVER ? BIDS : GO_DRIVE, "CANOE", as == DRIVER ? nullptr : bar(DRIVER)},
           {as == COURIER ? BIDS : GO_BRING, "CHIPMUNK", as == COURIER ? nullptr : bar(COURIER)},
           {BUSES, "Buses", transit.on ? nullptr : "No service"},
           {TALES, "Stories", Stories::here() ? nullptr : "No stories"},
           {PLAN, "Map", nullptr}, {BOOK, "Contacts", nullptr},
           {WALLET, "Wallet", nullptr}, {ALBUM, "Stamps", Cards::here() ? nullptr : "London only"}, {NUTS, "Squirrel", nullptr}};
  }
  if ((story || trip) && friends.on()) row.push_back({BOOK, "Contacts", nullptr});
  at = trip || story ? 0 : nuts.justNow() ? 8 : news ? 5 : Handset::callingStory() >= 0 ? 3 : as == COURIER || (!as && bar(DRIVER)) ? 1 : 0;
  pageT = 0;
  for (size_t i = 0; i < row.size() && row[at].no; i++) at = (at + 1) % row.size();
  snd.play(SX_TAP, .5f, 0, 1.4f);
}

void Gigs::page(float dt) {
  if (nuts.on()) {
    if (yes || no) {
      snd.play(SX_TAP,.45f,0,no ? .9f : 1.4f);
      nuts.choose(no,handset.launch);
    }
    return;
  }
  if (!title.empty() && row[0].does >= TRADE && (pageT += dt) > 9) return row.clear();
  if (no) {
    if (browsing()) {
      rest();
      if (requested) requested = false, clearChoices();
    }
    riding.noticeT = friends.newsT = handset.mail.cover = 0;
    if (Handset::caller() >= 0) gDash.line.front().caller = -1;
    return row.clear();
  }
  if (!yes) return;
  if (inBook()) {
    if (handset.mail.town) handset.reply();
    return;
  }
  const int does = row[at].does;
  if (does == TAKE) {
    if (!readable(at) || hero.heat > 0 || bar(as) || missions.restT > 0) return snd.play(SX_TAP, .4f, 0, .7f);
    selectBid(at);
    return accept();
  }
  if (requested && browsing()) requested = false, clearChoices();
  if (does == CHAPTER) return Handset::pickStory();
  if (does == BUSMAP) {
    busPage.wants = true;
    busPage.requested = row[at].item < 0 ? -1 : busPage.nearby[row[at].item].stop;
  }
  if (row[at].no) return snd.play(SX_TAP, .5f, 0, .7f);
  row.clear();
  snd.play(SX_TAP, .6f, 0, 1.2f);
  if (does >= TRADE) return tradeTake(does - TRADE);
  if (does == NUTS) return nuts.open();
  if (does == HOME) return open(missions.cur >= 0);
  if (does == BIDS) return showBids();
  if (does == GO_OFF) as = OFF, offer.clear(), clearChoices(), gDash.say("OFFLINE", "The phone goes back in the pocket", 0xe8e4da, 2);
  if (does == GO_DRIVE || does == GO_BRING) {
    if (const char *q = bar(does == GO_DRIVE ? DRIVER : COURIER)) return gDash.hint(std::string("Not now: ") + q, 2.5f);
    as = does == GO_DRIVE ? DRIVER : COURIER;
    offer.clear(), clearChoices(), nextT = 3;
    return showBids();
  }
  if (does == DROP && !job.empty()) {
    row = {{AWAY, "Keep going", nullptr}, {CONFIRM, "Yes, cancel trip", nullptr}};
    at = 0;
  }
  if (does == CONFIRM && !job.empty()) giveUp();
  if (does == TALES) return Handset::openStories();
  if (does == TALEEND) return stories.leave();
  if (does == BUSEND) busPage.stopIt();
  if (does == BUSES) {
    title = "Buses";
    row.push_back({BUSMAP, "Routes and trips", nullptr});
    if (busPage.follows) row.push_back({BUSEND, "End the bus trip", nullptr});
    busPage.close();
    for (int i = 0; i < (int)busPage.nearby.size(); i++) row.push_back({BUSMAP, transit.stop[busPage.nearby[i].stop].name, nullptr, i});
    row.push_back({HOME, "Home", nullptr});
    at = 0, pageT = 0;
  }
  if (does == BOOK) {
    title = "Contacts", at = 0, row = {{BOOK, "Contacts", nullptr}};
    handset.openBook();
  }
  if (does == WALLET) title = "Wallet", at = 0, row = {{HOME, "Home", nullptr}};
  if (does == PLAN || does == ALBUM || does == FILMS) handset.launch = does;
}
