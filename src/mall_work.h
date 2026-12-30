// Short playable shifts. The clock keeps running through them, also online.
struct MallWork {
  enum Duty { KITCHEN, RECEIVING, SECURITY, CLOSING };
  static long wage(int k) { return (k == KITCHEN ? 19 : k == CLOSING ? 20 : 22) * Work::EASY * long(Work::HOURS); }
  static vec3 start(const Mall &p, int k) {
    if (k == SECURITY && p.staff.security.x) return p.world(p.staff.security);
    if (k == SECURITY) return p.world(p.desk) + yawDir(p.yaw + PI * .75f) * 2.2f;
    return p.world(k == KITCHEN ? p.staff.grill : p.staff.dock);
  }
  static void init() {
    if (!gTown.on || gTown.file != "london-on") return;
    for (auto m : {&Mall::white(), &Mall::west(), &Mall::mason()}) {
      const char *names[] = {"FOOD COURT JOB", "RECEIVING AND NIGHT SHIFT", "MALL SECURITY"};
      for (int k : {KITCHEN, RECEIVING, SECURITY}) {
        if (k != SECURITY && !m->staff.dock.x) continue;
        chart.fixed.push_back({start(*m, k) + vec3{0, 1, 0}, 0x7af08a, BI_WORK, false, names[k]});
      }
    }
  }
  const Mall *site = nullptr;
  int job = -1, stage = 0, left = 0, find = 0, colour = 0;
  float timeLeft = 0, care = 1, wipe = 0, quit = 0;
  int table = -1;
  tale::Grill grill;
  tale::Slips slips;
  tale::Play *panel = nullptr;
  static const char *bag(int i) {
    const char *tags[] = {"red bag, white handles", "blue bag, white handles", "red bag, black handles", "blue bag, black handles"};
    return tags[i];
  }
  // The four corner tables, west to east in each row.
  static vec3 place(const Mall &p, int i, bool tray) {
    if (!tray && p.staff.security.x) return p.world(p.staff.bags[i]) + vec3{0, .02f, 0};
    return p.world(p.court) + p.courtOffset({(i & 1 ? 1 : -1) * (tray ? 9.3f : 10.15f), tray ? .78f : .02f, (i & 2 ? 1 : -1) * 4.35f});
  }
  void offer() {
    if (missions.cur == Missions::MALL) {
      shopping.restT = .08f;
      return;
    }
    if (missions.cur >= 0 || missions.restT > 0 || hero.dead || hero.busted || hero.mode != PM_FOOT || gDash.owned() || places.busy() || gigs.phone()) return;
    auto floor = W.mallAt(hero.p);
    if (!floor) return;
    const Mall &m = *floor->mall;
    bool deskOnly = !m.staff.dock.x && !m.staff.dock.y;
    if (deskOnly && !m.staff.security.x) return;
    bool day = m.open();
    int which = -1;
    for (int k = 0; k <= CLOSING; k++) {
      if ((deskOnly && k != SECURITY) || day == (k == CLOSING)) continue;
      vec3 point = start(m, k);
      float d = len(hero.p - point);
      if (d > 30) continue;
      beacons.add(point, .54f, 0x7af08a, false);
      if (d < (k == KITCHEN ? .87f : 1.8f)) which = k;
    }
    if (which < 0) return;
    if (auto why = work.unavailable(); !why.empty()) return gDash.own(why);
    if (day && !m.open(Mall::SHOP, 60)) return gDash.own("Closing soon. Come back tomorrow for a shift.");
    const char *what[] = {"run the grill", "check invoices and bring in a delivery", "work security and find a lost bag", "clear the food court"};
    gDash.own(fmt("E to %s for $%ld  (%s)", what[which], wage(which), m.name));
    if (!gKeys.act) return;
    gKeys.act = false;
    missions.sideBegin(Missions::MALL);
    job = which, site = &m, stage = 0, wipe = quit = 0, table = -1, care = 1;
    life.staffPass = true;
    shopping.restT = .3f;
    left = 15, find = missions.r.i(4), colour = missions.r.i(4);
    timeLeft = job == SECURITY ? 155 : job == RECEIVING ? 75 : 110;
    if (job == KITCHEN) {
      grill = tale::Grill();
      panel = &grill;
      gDash.talk("COOK", "Hot in the middle, cold at the edges. Swap them round until all twelve are green.");
    } else if (job == RECEIVING) {
      slips = tale::Slips();
      panel = &slips;
      gDash.talk("RECEIVING", "Check the totals before you sign for the order. One mistake on every invoice.");
    } else if (job == SECURITY)
      gDash.talk(m.staff.security.x ? "SECURITY" : "GUEST SERVICES", std::string("Someone left a ") + bag((find + colour) % 4) + " by the tables. Can you bring it to me?");
    else gDash.talk("NIGHT CREW", "Four tables left. Wipe them down and bring the garbage out this way.");
    if (panel) panel->r = Rng(uint32_t(gTime * 977) + 31);
  }
  void paid() {
    long amount = wage(job);
    if (job == RECEIVING) amount = lroundf(amount * (.75f + care * .25f));
    work.clockOut();
    missions.quit("");
    snd.play(SX_PASSED, .65f);
    Work::paid(amount, "$" + commas(amount) + ". " + (job == CLOSING ? "Use the service door on your way out." : "Thanks for covering."));
  }
  void off() {
    life.staffPass = false;
    if (panel && tale::plays.now == panel) tale::plays.now = nullptr;
    site = nullptr;
    panel = nullptr;
    shopping.restT = .8f;
  }
  void step(float dt) {
    const Mall &p = *site;
    if (hero.heat > 0 || hero.mode != PM_FOOT) return missions.fail("They need someone on foot with a clean record.");
    if (panel) {
      bool done = tale::plays.tick(*panel, dt);
      if (panel->gone) return missions.quit("CLOCKED OUT EARLY");
      if (panel->bad >= panel->most) return missions.fail(job == KITCHEN ? "Too many burnt orders." : "Two invoices came back.");
      if (!done) return;
      panel = nullptr;
      if (job == KITCHEN) return paid();
      gDash.talk("RECEIVING", "Glass bottles for the grill. Keep to a walk and follow the yellow lines.");
    }
    quit = std::max(0.f, quit - dt);
    if (gKeys.retry) {
      gKeys.retry = false;
      if (quit > 0) return missions.quit("CLOCKED OUT EARLY");
      quit = 3;
    }
    if (quit > 0) gDash.own("Press T again to give up the shift.");
    if ((timeLeft -= dt) <= 0) return missions.fail("The next shift took over.");
    gDash.timer = timeLeft;
    if (job == RECEIVING) {
      float was = care;
      care = std::max(0.f, care - dt * .055f * std::max(0.f, len(flat(hero.v)) - 4.9f));
      if (int(was * 4) != int(care * 4) && was < 1) snd.play(SX_CLANK, .55f);
      if (care <= 0) return missions.fail("The bottles broke. Back to receiving.");
      gDash.meterName = "BOTTLES", gDash.meter = care;
    }
    bool night = job == CLOSING;
    if (job != SECURITY && stage < 2) {
      vec3 to = p.world(stage ? p.staff.corridor : p.staff.turn);
      missions.goal(to, "Follow the service hall to the food court", 1);
      if (len(hero.p - to) < 2.3f) stage++;
      return;
    }
    if (job == RECEIVING || !left) {
      vec3 to = start(p, job);
      if (job == RECEIVING) to = p.world(p.staff.grill) + p.courtOffset({2, 0, 2.6f});
      if (night && stage < 4) {
        vec3 back = p.world(stage == 2 ? p.staff.corridor : p.staff.turn);
        missions.goal(back, "Take the garbage down the service hall", 1);
        if (len(hero.p - back) < 2.3f) stage++;
        return;
      }
      const char *desk = p.staff.security.x ? "Return the bag to Security" : "Return the bag to Guest Services";
      missions.goal(to, night ? "Return to the loading dock" : job == SECURITY ? desk : "Deliver the drinks to the grill", .82f);
      if (len(hero.p - to) < 1.9f) {
        gDash.own(night ? "E to drop the garbage and sign out" : "E to hand it over");
        if (gKeys.act) { gKeys.act = false; paid(); }
      }
      return;
    }
    std::string task = night ? "Clear the four corner tables" : std::string(p.staff.security.x ? "Coffee court. Find the " : "Food court. Find the ") + bag((find + colour) % 4);
    if (len(hero.p - p.world(p.court)) > 19) return missions.goal(p.world(p.court), task, 1);
    float best = 2.05f;
    int at = -1;
    for (int i = 0; i < 4; i++) {
      if (!(left & (1 << i))) continue;
      vec3 q = place(p, i, night);
      if (night) beacons.add({q.x, q.y - .78f, q.z}, .69f, 0xffc030, false);
      float d = len(flat(q - hero.p));
      if (d < best) best = d, at = i;
    }
    missions.task(task);
    if (night) {
      if (at != table || !gKeys.held) wipe = 0;
      table = at;
      if (at < 0) return;
      gDash.own("Hold E to wipe the table and bag the trash");
      gDash.meterName = "CLEAN", gDash.meter = wipe;
      if (gKeys.held && !wipe) snd.play(SX_SPRAY, .45f);
      if (!gKeys.held || (wipe += dt * .85f) < 1) return;
      left &= ~(1 << at), wipe = 0;
    } else {
      if (at < 0) return;
      gDash.own(std::string("E to check the ") + bag((at + colour) % 4));
      if (!gKeys.act) return;
      gKeys.act = false;
      if (at != find) {
        left &= ~(1 << at);
        timeLeft -= 8;
        gDash.talk("CONTROL", "That one belongs to someone still eating. Keep looking.");
        snd.play(SX_CLANK, .41f);
        return;
      }
      left = 0;
    }
    snd.play(SX_CATCH, .55f);
  }
  // Only the local, high half of the snapshot flags. The wire takes the low half.
  void write(Snap &s) const {
    if (panel || s.mode != PM_FOOT) return;
    s.flags |= ((job + 1) | (left << 3) | (colour << 7) | (find << 9)) << 16;
  }
  static void draw(MB b, const Snap &s, const View &v) {
    int bits = s.flags >> 16;
    if (!bits || s.mode != PM_FOOT) return;
    const Mall *p = Mall::nearby({s.pos.x, s.pos.z});
    if (!p) return;
    int duty = (bits & 7) - 1, mask = (bits >> 3) & 15, tint = (bits >> 7) & 3;
    auto tote = [&](int i) {
      int which = (i + tint) % 4;
      b.st = Kit::insideMall(which % 2 ? 0x195cca : 0xce2726, .09f);
      b.box({0, .17f, 0}, {.175f, .17f, .078f});
      b.st = Kit::insideMall(which < 2 ? 0xf3f0dd : 0x18181c);
      for (float z : {-.06f, .06f}) {
        for (float x : {-.075f, .075f}) b.box({x, .389f, z}, {.009f, .065f, .009f});
        b.box({0, .45f, z}, {.08f, .009f, .009f});
      }
    };
    if (duty == RECEIVING || !mask) {
      vec3 hand = s.sk.j[J_HAR] + yawDir(s.heading + PI / 2) * .09f;
      b.X = mAt(hand - vec3{0, .45f, 0}, s.heading);
      if (duty == SECURITY) return tote((bits >> 9) & 3);
      if (duty == CLOSING) {
        b.st = Kit::insideMall(0x262734);
        b.cyl({0, -.08f, 0}, {0, .31f, 0}, .18f, .23f);
        b.cyl({0, .31f, 0}, {0, .455f, 0}, .23f, .025f);
        return;
      }
      b.st = Kit::insideMall(0xc79560);
      b.box({0, .15f, 0}, {.228f, .153f, .108f});
      b.st = Kit::insideMall(0x4d3729);
      b.box({0, .436f, 0}, {.136f, .017f, .014f});
      for (float x : {-.13f, .13f}) b.box({x, .36f, 0}, {.012f, .084f, .015f});
      b.st = Kit::insideMall(0xffecd1);
      b.box({0, .161f, .109f}, {.1f, .063f, .003f});
      return;
    }
    for (int i = 0; i < 4; i++) {
      if (!(mask & (1 << i))) continue;
      vec3 spot = place(*p, i, duty == CLOSING);
      if (len(spot - v.eye) > 42) continue;
      b.X = mAt(spot, p->yaw + .33f * i);
      if (duty == SECURITY) { tote(i); continue; }
      b.st = Kit::insideMall(0x934944);
      b.box({0, .014f, 0}, {.245f, .012f, .18f});
      b.st = Kit::insideMall(0xede8dd);
      b.cyl({.145f, .026f, 0}, {.145f, .23f, 0}, .048f, .064f, 8);
      b.box({-.05f, .036f, 0}, {.109f, .012f, .108f});
      b.st = Kit::insideMall(0xba6922);
      for (int j = 0; j < 5; j++) b.box({-.12f + j * .022f, .051f, j * .015f}, {.008f, .006f, .038f});
    }
  }
};
static MallWork mallWork;
void Missions::mallShift(float dt) { mallWork.step(dt); }
void Missions::mallOff() { mallWork.off(); }
