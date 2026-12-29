// A line of a GRIDLOCK_SHOTS list for races among friends (src/rivals.h), included by play.inc. Several games on one server, each with its own list, saves and $GRIDLOCK_TOKEN:
//   rivals role laps cars secs log word...  role: host opens a race and starts it, join comes into the first one it hears of, solo laps against the clock, watch only stands about. In real time, driven by the
//   driver of the game. log: a file for where every car is drawn and where it is, or -. Words: n=2 the host waits for so many; rub=26 two cars side by side at 26 m/s that lean on each other; pin=x,z through town to there; leave=30 breaks the line so many seconds after green, quit=30 leaves in good order,
//   stall=30,4 stands still for 4 s; menu=30,9 is in the menu for 9 s; cut=30 his line breaks and comes back, together with menu while he is in it; again=2 so many races; fps=60; skill=0.9; wide=1 keeps beside the line; pic=name,20,mode a picture then, camera of the game or (mode 1) from above, mode 2 once the result is there; ghost=1 solo against the first of the board;
//   page=name,t the phone with the page of the races
//   wheelfeel grip secs  a lap as with a steering wheel, without the help keys get: how far the hands turn, how the front tyres slip and what the motor of the wheel does
struct RivalTake {
  static inline FILE *out = nullptr;
  static float word(const char *l, const char *w, float none, float *two = nullptr) {
    const char *q = strstr(l, (std::string(" ") + w + "=").c_str());
    if (!q) return none;
    float a = none, b = 0;
    sscanf(q + strlen(w) + 2, "%f,%f", &a, &b);
    if (two) *two = b;
    return a;
  }
  static void cars_() {
    if (!out || rivals.st != Rivals::RUN) return;
    for (size_t i = 0; i < speedway.e.size(); i++) {
      auto &e = speedway.e[i];
      const Vehicle *c = speedway.car(e);
      if (!c) continue;
      fprintf(out, "C %.3f %.1f %zu %d %.3f %.3f %.4f %.2f %.2f %.0f %d %.3f %.1f %.2f %d %.1f\n", rivals.steps, rivals.now(), i, rivals.own[i], c->p.x, c->p.z, c->yaw(), c->v.x, c->v.z, rivals.far_[i].lag * 1000, c->airy, c->health, e.s, e.left, e.place, c->hitT < .02f ? c->hitV : 0.f);
    }
  }
  static void feel(float mu, float secs) {
    OvalTake::friday(12), gEnv.day++, speedway.clear();
    Speedway::Entry a;
    a.you = true, a.mu = mu, a.skill = 1, a.car = speedway.put(VK_STOCK, 20, 0, stockPaint(1), 25);
    if (a.car < 0) return;
    a.gen = cars.v[a.car].gen;
    speedway.e.push_back(a), speedway.order = {0}, speedway.enter(a.car), speedway.robot = true, speedway.stage = Speedway::GREEN, speedway.laps = 999;
    float most = 0, last = 0, bin[12] = {}, turned[12] = {};
    int n[12] = {};
    for (int i = 0; i < secs * 120; i++) {
      gEnv.hour = 12;
      auto &q = speedway.e[0];
      Vehicle &c = cars.v[q.car];
      q.nerve = 1, q.push = 9, q.snap = 0;
      speedway.track(DT), speedway.steer(DT);
      const float v = dot(c.v, c.fwd()), wb = c.s().axF - c.s().axR, lock = std::min(c.s().steer, atanf(wb * 9.81f * c.s().grip * c.s().hold * 1.12f / std::max(v * v, 1.f)) + .055f);
      c.in.steer = clampf(c.steer + clampf(c.in.steer * lock - c.steer, -2.2f * DT, 2.2f * DT), -c.s().steer, c.s().steer) / c.s().steer, c.in.direct = true;  // a pair of hands
      cars.step(DT);
      const float slip = fabsf(atan2f(dot(c.v + cross(c.w, c.fwd() * c.s().axF), c.right()), std::max(3.f, v)) - c.steer) * 57.3f, out_ = tanhf((sim.pull * Sim::share(true) + sim.kick) * 1.7f);
      const int k = std::min(11, (int)slip);
      bin[k] += fabsf(out_), n[k]++, turned[k] += fabsf(c.in.steer) * 450, most = std::max(most, fabsf(c.in.steer) * 450);
      if (i % 60 == 0 && i < 22 * 120) fprintf(stderr, "wheelfeel s %.0f %.1f m/s hands %+.0f deg slip %.1f motor %+.2f left %+.1f\n", q.s, v, c.in.steer * 450, slip, out_, q.left);
      if (q.last != last) fprintf(stderr, "wheelfeel lap %.3f\n", last = q.last);
    }
    for (int k = 0; k < 12; k++) fprintf(stderr, "wheelfeel front slip %d to %d deg: %.1f s, motor %.2f, hands %.0f deg\n", k, k + 1, n[k] / 120.f, bin[k] / std::max(1, n[k]), turned[k] / std::max(1, n[k]));
    fprintf(stderr, "wheelfeel hands %.0f deg at the most, full lock %.0f deg of the wheels\n", most, cars.v[speedway.e[0].car].s().steer * 57.3f);
    speedway.robot = false, speedway.clear();
  }
  static bool line(const char *l) {
    if (float mu, s; sscanf(l, "wheelfeel %f %f", &mu, &s) == 2) return feel(mu, s), true;
    char role[16], log[300];
    int laps, field;
    float secs;
    if (sscanf(l, "rivals %15s %d %d %f %299s", role, &laps, &field, &secs, log) != 5) return false;
    const std::string r = role;
    out = strcmp(log, "-") ? fopen(log, "w") : nullptr;
    const float fps = word(l, "fps", 60), quit = word(l, "quit", 1e9f), leave = word(l, "leave", 1e9f);
    const float rub = word(l, "rub", 0);
    float stallT = 0, pinZ = 0, menuT = 0;
    const float cut = word(l, "cut", 1e9f), menu = word(l, "menu", 1e9f, &menuT);
    double menuTill = 0;
    const float stall = word(l, "stall", 1e9f, &stallT);
    const float pinX = word(l, "pin", 0, &pinZ);
    int n = (int)word(l, "n", 1), again = (int)word(l, "again", 1);
    char pic[200] = "", page[200] = "";
    float picT = 1e9f, picM = 0, pageT = 1e9f;
    if (const char *q = strstr(l, " pic=")) sscanf(q, " pic=%199[^,],%f,%f", pic, &picT, &picM);
    if (const char *q = strstr(l, " page=")) sscanf(q, " page=%199[^,],%f", page, &pageT);
    const std::string kept = pic;
    game.mode = Game::PLAY, front.title = false, hero.hp = 1, hero.heat = 0;
    const vec2 at{318.f + 6 * getpid() % 60, -906};
    ::W.stream({at.x, 0, at.y}, {0, 0, 0}, true);
    player.toFoot(onLand({at.x, gTown.lift(at.x, at.y) + 1, at.y}), 0);
    net.token = getenv("GRIDLOCK_TOKEN") ? getenv("GRIDLOCK_TOKEN") : "", net.want = 1, net.call();
    rivals.robot = true;
    const double t0 = Net::real();
    double inAt = 0, asked = 0, slow = 0, busy = 0;
    std::string phase;
    int st = -1, host = 0, runs = 0, raced = 0, frames = 0, shots = 0;
    bool stalled = false, chosen = false;
    vec3 from;
    for (long i = 0; Net::real() - t0 < secs; i++) {
      while (Net::real() < t0 + i / fps) usleep(300);
      if (Net::real() - (t0 + i / fps) > .05) i = (long)((Net::real() - t0) * fps);
      const double a = Net::real();
      if (Net::real() < menuTill) game.mode = Game::PAUSE;
      else if (front.settle || game.mode == Game::PAUSE) front.settle = 0, estate.asked = true, front.go(Front::HOME), game.mode = Game::PLAY;
      game.advance(1 / fps, true);
      const double b = Net::real();
      if (rivals.st == Rivals::RUN) busy += b - a, frames++, slow = std::max(slow, b - a);
      if (net.on() && !inAt) inAt = b, from = hero.p;
      const auto &m = rivals.room;
      static bool up = false;
      if (up != net.on()) up = net.on(), fprintf(stderr, "rivals line %s at %.1f: %s\n", up ? "up" : "down", b - t0, net.note.c_str());
      const float T = m.go > 0 ? (float)((rivals.now() - m.go) * .001) : -99;
      if (inAt && b - inAt > 2 && b - asked > 1.5) {
        if (r == "host" && !m.id && raced < again) asked = b, rivals.ask("open", fmt("\"laps\":%d,\"cars\":%d", laps, field));
        if (rub > 0 && rivals.st == Rivals::RUN && speedway.e.size() > 1) {  // side by side at one speed, and every ten seconds two seconds of leaning on each other
        Speedway::Entry *me = speedway.me(), *o = me == &speedway.e[0] ? &speedway.e[1] : &speedway.e[0];
        const float d = me ? speedway.gapTo(*me, o->s) : 0;
        if (me) me->cap = clampf(rub + d * 1.2f, 8, 40), me->skill = 1, me->push = 9, me->nerve = 1;
        rivals.lean = me && T > 14 && fmodf(T, 10) < 2 && fabsf(d) < 3 ? .10f * (o->left < me->left ? 1.f : -1.f) : 0;
      }
      if (r == "host" && pinX && m.phase == "open" && !m.street) asked = b, gDash.pin = {pinX, 0, pinZ}, gDash.pinOn = true, rivals.turn({Rivals::WHERE}, 1);
        else if (r == "host" && m.phase == "open" && (int)m.m.size() >= n && raced < again && (rivals.st == Rivals::HOME || rivals.st == Rivals::SHED) && places.dipT < 0) asked = b, rivals.ask("start");
        if (r == "join" && !m.id && !rivals.open.empty() && !raced) asked = b, rivals.ask("join", fmt("\"id\":%d", rivals.open[0].id));
        if (r == "solo" && rivals.st == Rivals::HOME && !chosen) {
          asked = b;
          if (word(l, "ghost", 0) <= 0) chosen = true, rivals.alone();
          else if (rivals.best.empty()) rivals.ask("laps");
          else chosen = true, rivals.ghostAsked = true, rivals.ask("ghost", "\"ref\":\"" + rivals.best[0].ref + "\"");
        }
      }
      if (rivals.onStreet() && T > 18 + 4 * m.me && !rivals.arrived && len(vec2{hero.p.x, hero.p.z} - m.to) > 30) player.toFoot({m.to.x + 5, gTown.lift(m.to.x + 5, m.to.y) + 1, m.to.y}, 0);  // he has got there
      if (r == "solo" && rivals.st == Rivals::LAPS && !speedway.e.empty()) rivals.robot = true;
      if (m.phase != phase || (int)rivals.st != st || m.host != host || m.runs != runs) {
        fprintf(stderr, "rivals %.2f: %s, stage %d, host %d runs %d me %d, %zu in it, cars %zu, clock %+.2f ms trip %.1f, hero %.0f %.0f mode %d\n", b - t0, m.phase.c_str(), (int)rivals.st, m.host, m.runs, m.me, m.m.size(), m.slot.size(), rivals.ahead, rivals.tries.empty() ? 0 : rivals.tries.back().trip, hero.p.x, hero.p.z, (int)hero.mode);
        if (m.phase == "done" && phase != "done") {
          raced++;
          fprintf(stderr, "rivals RESULT");
          for (auto &q : m.end) fprintf(stderr, " %d:%d:%d:%d", q.slot, q.laps, q.ms, q.best);
          fprintf(stderr, " | flag");
          for (int o : speedway.order) fprintf(stderr, " %d", o);
          fprintf(stderr, "\nrivals cost %.2f ms a frame, worst %.1f\n", busy / std::max(1, frames) * 1000, slow * 1000);
        }
        phase = m.phase, st = rivals.st, host = m.host, runs = m.runs;
      }
      if (r == "solo" && speedway.lap > 0 && i % 60 == 0) fprintf(stderr, "rivals solo: lap %.3f best %.3f gap %+.2f ghost %d board %zu %d\n", speedway.lap, speedway.lapBest, speedway.ghostGap, speedway.ghostOn, rivals.best.size(), rivals.best.empty() ? 0 : rivals.best[0].ms);
      if (i % 2 == 0) cars_();
      if (T > leave) fprintf(stderr, "rivals: gone at %.1f\n", T), fflush(nullptr), _exit(0);
      if (T > quit && m.id) rivals.ask("leave"), fprintf(stderr, "rivals: leaves at %.1f\n", T);
      if (T > menu && !stalled) stalled = true, menuTill = Net::real() + menuT, fprintf(stderr, "rivals: into the menu\n");
      if (static bool cut_ = false; !cut_ && (T > cut || (menuTill > 0 && Net::real() > menuTill - menuT + cut - menu))) cut_ = true, net.wire.hang(), net.phase = Net::OFF, net.again = true, net.lostT = net.clock, net.retry = net.clock + 5, net.clear(), fprintf(stderr, "rivals: line cut\n");
      if (T > stall && !stalled) stalled = true, usleep((useconds_t)(stallT * 1e6));
      const auto shot = [&](const std::string &name, int mode) {
        View v = game.advance(1 / fps, true);
        if (mode == 1 && hero.veh >= 0) v.at = cars.v[hero.veh].p, v.eye = v.at + cars.v[hero.veh].fwd() * -13.f + vec3{0, 7, 0};
        for (int k = 0; k < 6; k++) Take::picture(v, 1 / 60.f, 1280, 720, 1, true, k == 5);
        Take::save(name.c_str(), 1280, 720);
      };
      if ((picM == 2 ? m.phase == "done" : r == "solo" ? speedway.lap > 0 && b - inAt > picT : T > picT) && *pic) shot(kept, (int)picM), *pic = 0;
      if (inAt && b - inAt > pageT && *page) {
        rivals.wantPage = true;
        for (int k = 0; k < 90; k++) game.advance(1 / 60.f, true);
        shot(page, 0), *page = 0;
      }
      if (r != "watch" && raced >= again && (rivals.st == Rivals::SHED || m.street) && m.phase == "open") {
        rivals.ask("leave");
        for (int k = 0; k < 240; k++) usleep(10000), game.advance(1 / 60.f, true);
        fprintf(stderr, "rivals home: %.1f m from where he was, stage %d, mode %d, stock cars left %d\n", len(flat(hero.p - from)), (int)rivals.st, (int)hero.mode, (int)std::count_if(cars.v, cars.v + VEH_MAX, [](const Vehicle &c) { return c.on && c.kind == VK_STOCK; }));
        break;
      }
    }
    if (out) fclose(out);
    out = nullptr;
    return true;
  }
};
