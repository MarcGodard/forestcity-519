// ============================================================================
//  24. GAME LOOP + WINDOW
// ============================================================================

// He is let out the next morning at nine, and the city has had the night to clean up: walls stand again, wrecks, stolen cars and litter are gone. With others
// about, the clock is everybody's and stays; what he wrecked himself is cleared for all of them.
static void cityRests() {
  if (net.on())
    net.tidy();
  else {
    for (int id : gWrecks.hurt()) Net::mend(id);
    gWrecks.news.clear();
  }
  for (auto &c : cars.v)
    if (c.on && !c.guest && c.id != hero.veh && (c.wrecked || c.stolen || c.health < .7f) && !(missions.gift.i == c.id && missions.gift.gen == c.gen)) cars.remove(c.id);
  for (auto &b : debris.b) b.on = false;
  gLeaks.clear();
  police.clear();
  life.reset();
  W.restore();
  holes.tidied(hero.veh >= 0 ? cars.v[hero.veh].gen : 0);
  edge.restore();
  W.stream(hero.p, {0, 0, 0}, true);
}
static void nightInCells(long fee) {
  if (!gEnv.live) gEnv.pass(((gEnv.hour < 4 ? 9 : 33) - gEnv.hour) * 60);
  cityRests();
  const std::string fine = fee > 0 ? " and a fine of $" + commas(fee) : "";
  if (gEnv.live) gDash.say("RELEASED", "Some time in the cells" + fine + ". The city has cleaned up after you.", 0xe8e4da, 4);
  else gDash.say("RELEASED", "A night in the cells" + fine + ". It is nine in the morning, and the city has cleaned up after you.", 0xe8e4da, 4);
}
// Between two chapters of a story days or months go by. Shops, shifts, work of the phone, seasons and weather follow from the date; the bank pays for one day, as for every night.
static void weeksPass(int minutes, const std::string &line) {
  if (gEnv.live) return;
  if (hero.mode == PM_ENTER) player.stopEnter();
  if (hero.veh >= 0) cars.v[hero.veh].driver = DR_NONE, cars.v[hero.veh].in = VehCtl();
  player.toFoot(hero.p, hero.yaw);
  gigs.as = Gigs::OFF, gigs.stop();
  const std::string span = Stories::span(minutes);
  clockOn(minutes);
  hero.hp = hero.stamina = 1;
  for (size_t i = 0; i < stories.all_.size(); i++) stories.drop((int)i);
  estate.wake();
  cityRests();
  recd.low = std::max(recd.low, recd.count - 1), moments.kept.clear(), moments.open = false;  // no replay over that gap
  gDash.say(Env::date(gEnv.day) + ", " + Env::clock(gEnv.hour), span + ". " + line, Stories::COL, 5);
}
// They keep him six to ten hours, until it is day if that will do.
static void afterHospital(long fee) {
  const std::string bill = fee > 0 ? " The bed was free, the ambulance cost $" + commas(fee) + "." : "";
  if (gEnv.live) return gDash.say("PATCHED UP", "Good as new. The others did not wait." + bill, 0xe8e4da, 4);
  int h = 6;
  const auto light = [](float t) { return t = fmodf(t, 24), t >= 8 && t < 19; };
  while (h < 10 && !light(gEnv.hour + h)) h++;
  if (!light(gEnv.hour + h)) h = 8;
  gEnv.pass(h * 60);
  gDash.say("PATCHED UP", fmt("They kept you for %d hours. It is ", h) + Env::clock(gEnv.hour) + "." + bill, 0xe8e4da, 4);
}
// Alone, a broken house is put up again an hour after the last blow, as the server does it for two.
static void mendInTime() {
  static int n = 0;
  if (++n % 1200 || net.on() || !gTown.on) return;
  for (int id : gWrecks.hurt()) {
    const float at = gWrecks.of(id).at;
    const vec2 p = Wrecks::at(id);
    if (at >= 0 && gTime - at > 3600 && len(p - vec2{hero.p.x, hero.p.z}) > 200 && (!gWrecks.of(id).down || W.ready(id))) Net::mend(id);
  }
}

// What is worth a trip, on the map for good: what stands about to be flown or driven off with, and the odd things of the city. One sign for a whole row of planes.
static void showToys() {
  if (!gTown.on) return;
  const auto put = [](vec3 p, unsigned col, int icon, const char *name, float apart) {
    for (auto &b : chart.fixed)
      if (b.icon == icon && len(flat(b.p - p)) < apart) return;
    chart.fixed.push_back({p, col, icon, false, name});
  };
  for (auto &q : traffic.spot)
    if (q.kind == VK_PLANE) put(q.p, 0x8fd0f0, BI_PLANE, "PLANES", 150);
    else if (q.kind == VK_HELI) put(q.p, 0xf2c14e, BI_HELI, "HELICOPTER", 60);
    else if (q.kind == VK_TANK) put(q.p, 0x7d9a58, BI_TANK, "HOLY ROLLER", 60);
    else if (q.kind == VK_LAV) put(q.p, 0x7d9a58, BI_TANK, "ARMOURED VEHICLES", 150);
  if (gTown.file != "london-on") return;
  static const struct {
    const char *name;
    float x, z;
  } at[] = {{"FANSHAWE DAM", 5455, -6450}, {"WATER JETS", -622, 240}, {"MARKET RINK", -123.5f, 145}, {"SIFTON BOG BOARDWALK", -6058, 1155}, {"ENGINE 86", 2338, -903}};
  for (auto &q : at) put(gTown.up({q.x, 1, q.z}), 0xe8b0ff, BI_SIGHT, q.name, 1);
  if (gTown.oval.on) put(gTown.up({-13744, 1, 5768}), 0xe8b0ff, BI_SIGHT, "DELAWARE SPEEDWAY", 1);  // its gate
  for (auto &o : Kit::odds())
    if (o.name) put(gTown.up({o.x, 1, o.z}), 0xe8b0ff, BI_SIGHT, Net::keep(Front::upper(o.name)), 1);
}
struct Game {
  enum Mode { TITLE, PLAY, REPLAY, PAUSE } mode = TITLE;
  Input in;
  double acc = 0;
  Snap prev, cur, shown;
  float liveTime = 0;
  View seen;  // of the last picture, for devwatch.h
  int variant = 0;
  Moment clip;
  float hour0 = 0, rain0 = 0, wet0 = 0, fog0 = 0;
  double signals0 = 0;
  bool again = false;  // the weather to come back to; again: the same moment is shown once more
  const vec3 *begin = nullptr;  // for a film: the streets to load first. Not gTown.spawn, the spray shops and ramps stand around that
  // show is called between the stages with the share of the work that is done, so that the window can say something meanwhile.
  void init(const std::function<void(float)> &show = [](float) {}) {
    fitCars();
    for (int k = 0; k < VK_N; k++) (gHull.h[k] = Hull()).make(k);
    ink.init();
    R.makeNoise();
    show(.1f);
    R.init(show);
    recordedWalk.load();
    if (recordedWalk.on) recordedActions.load();
    if (bodyKit.load(); bodyKit.on) {
      UARM = .268f, FARM = .256f, SHOULDER = .047f, BROAD = .957f;
      std::vector<std::pair<int, const uint8_t *>> map;
      std::vector<float> metre(bodyKit.map.size(), 1.f);
      for (auto &q : bodyKit.map) map.push_back({q.s, q.px.data()});
      for (auto &q : bodyKit.part)
        if (q.kind == BodyKit::K_CLOTH) metre[q.tex - 2] = q.metre;
      for (size_t i = 2; i < bodyKit.map.size(); i++)
        if (bodyKit.map[i].metre > 0) metre[i - 2] = bodyKit.map[i].metre;
      R.people(map, metre, bodyKit.layer("lashes") - 8);
      for (auto &q : bodyKit.map) q.px = {};
    }
    shields.init();
    R.wetGlass = [](const mat4 &m, vec3 e, float w, float h) { shields.draw(m, e, w, h); };
    ui.init();
    show(.55f);
    W.init(show);
    seatPlaces();
    chart.init();
    estate.init();
    if (!gTown.on) Kit().puddles();
    {
      Mesh m;
      MB b(&m);
      buildBoard(b, Kit::tBoard);
      life.boardMesh.upload(m);
    }
    const vec3 at = begin ? *begin : startAt();
    W.stream(at, {0, 0, 0}, true);
    show(.75f);
    cars.init();
    show(.85f);
    bikeArt.init();
    helmetArt.init();
    show(.9f);
    life.init();
    traffic.init();
    showToys();
    work.init();
    mallWork.init();
    burgle.init(), burgle.initWatch();
    trades.init();
    sportsBegin(), sportsMap();
    bank.init();
    customShop.init();
    police.init();
    missions.init();
    stories.init();
    show(.95f);
    snd.prepare();
    sk8.respawn(at, 0);
    sk8.fade = 1;
    sk8.animate();
    for (int i = 0; i < 4; i++) tick(false);
    prev = cur;
    cam.snapTo(cur);
  }
  // One small thing of every kind in daylight, at night and in the rain, drawn behind the loading picture: the graphics driver finishes a shader when something
  // is first drawn with it, and nobody should meet that pause in the street.
  void warm(GLuint fb, int pw, int ph, float scale, const std::function<void(float)> &show = [](float) {}) {
    const Env sky = gEnv;
    const Puddle at = R.pud.empty() ? Puddle{-33, 0, 1, 1} : R.pud[0];
    View v;
    v.eye = {at.x - 5, 1.6f, at.z};
    v.at = {at.x, 1.4f, at.z};
    static const Mat mat[FM_N] = {M_METAL, M_ASPHALT, M_BRICK, M_SHOPWIN, M_SIGN, M_PANE, M_WEAR};
    GpuMesh one[FM_N];
    for (int k = 0; k < 2 * FM_N; k++) {
      const int f = k % FM_N;
      Mesh m;
      MB b(&m);
      b.st = S(0x808080, mat[f]);
      b.quad({at.x, .3f, at.z - 1}, {at.x, .3f, at.z + 1}, {at.x, 2, at.z + 1}, {at.x, 2, at.z - 1});
      if (!one[f].vb) one[f].upload(m);
      show((k + 1.f) / (2 * FM_N));
      R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
      gEnv.hour = k < FM_N ? 16 : 21.5f;
      gEnv.rain = gEnv.wet = k < FM_N ? 0 : 1;
      R.insts.clear();
      R.lights.clear();
      R.statics.assign(1, &one[f]);
      R.glassy = R.statics;
      R.fades.clear();
      R.fades.push_back({{&one[f]}, .25f + k % 4 * .25f, false});
      R.fades.push_back({{&one[f]}, k % 4 * .25f, true});
      R.inst(&one[f], mat4());
      for (R.thin = 1; R.thin < 4; R.thin++) R.inst(&one[f], mat4());
      R.thin = 0;
      R.light(v.at, {1, 1, 1}, 30);
      R.parts.assign(3, PartV());
      R.dyn.upload(m, true);
      R.render(v, v.at, fb, pw, ph);
    }
    ui.begin(pw, ph);
    ui.rect(0, 0, 1, 1, {0, 0, 0, 1});
    ui.flush(fb, pw, ph);
    ink.begin(fb, pw, ph);
    ink.box(0, 0, 1, 1, 0, {0, 0, 0, 1});
    chart.render(Chart::Eye(), 9);
    for (auto &q : one) q.free();
    R.statics.clear();
    R.glassy.clear();
    R.fades.clear();
    R.insts.clear();
    R.parts.clear();
    gEnv = sky;
    for (auto &c : R.cs) c = Renderer::Casc();
    R.roofAt = {1e9f, 0, 0};
    R.lastEye = {1e9f, 0, 0};
    for (bool &q : R.tqOn) q = false;
    R.gpuMs = 0;
    R.calm = 0;
    R.sharpness(1);
    R.stock();
    R.lite = false;  // as if nothing had happened
  }
  // A number that is none spreads to everything it touches. A car or a passer-by who has caught one is gone; the player is put back where he was well a moment
  // ago.
  static bool fine(vec3 p) { return fabsf(p.x) + fabsf(p.y) + fabsf(p.z) < 9e4f; }  // false for NaN as well
  void sane() {
    static vec3 well = startAt();
    static int n = 0;
    bool lost = false;
    for (auto &c : cars.v)
      if (c.on && !(fine(c.p) && fine(c.v) && fine(c.w) && fabsf(c.q.x) + fabsf(c.q.y) + fabsf(c.q.z) + fabsf(c.q.w) < 9)) {
        lost |= hero.veh == c.id;
        cars.remove(c.id);
      }
    for (auto &q : life.npc)
      if (q.on && !(fine(q.p) && fine(q.v))) q.on = false;
    if (lost || !(fine(hero.p) && fine(hero.v) && fabsf(hero.yaw) < 1e4f) ||
        (hero.mode == PM_BOARD && !(fine(sk8.pos) && fine(sk8.vel) && fabsf(sk8.yaw) < 1e4f))) {
      player.toFoot(Player::freeNear(well, well.y + 1), 0);
      player.board = true;
    } else if (++n % 60 == 0 && hero.mode != PM_RAGDOLL)
      well = hero.p;
  }
  // Cars that were the traffic's, a job's, a lot's or a police unit's and are nobody's now. The traffic takes them away once they are out of sight; else every
  // one would stand about for ever in the place of another, and after hours of play the streets are empty.
  void nobodys() {
    static uint32_t had[VEH_MAX];
    static int n = 0;
    if (++n % 120) return;
    for (auto &c : cars.v) {
      if (!c.on) continue;
      if (traffic.slot[c.id]) had[c.id] = c.gen;
      if (traffic.slot[c.id] || c.id == hero.veh || c.id == player.target) continue;
      bool own = missions.gift.i == c.id && missions.gift.gen == c.gen;
      auto is = [&](int car, uint32_t gen) { own |= car == c.id && gen == c.gen; };
      for (auto &q : police.u)
        if (q.on) is(q.car, q.gen);
      for (auto &q : missions.car) is(q.i, q.gen);
      for (auto &q : trades.lent) is(q.i, q.gen);
      for (auto &q : {trades.rig, trades.called, trades.cargo, trades.bed, trades.lorry, trades.paper.other[0], trades.paper.other[1], trades.paper.tail}) is(q.i, q.gen);
      if (fires.e.on) is(fires.e.car, fires.e.gen);
      is(trades.burning.i, trades.burning.gen);
      for (auto &q : lots.held) is(q.car, q.gen);
      own |= speedway.owns(c.id, c.gen);
      own |= stories.holds(c.id, c.gen);
      if (own) {
        had[c.id] = c.gen;
        continue;
      }
      if (had[c.id] != c.gen) continue;
      c.mission = false;
      if (c.driver == DR_PLAYER) c.driver = DR_NONE;
      if (c.driver > DR_PLAYER) {
        c.driver = DR_CIVIL;
        if (traffic.adopt(c.id, true)) continue;
        c.in = VehCtl();
        c.in.brk = 1;
      }
      for (auto &q : traffic.stray) is(q.car, q.gen);
      if (!own) traffic.stray.push_back({c.id, c.gen, gTime});
    }
  }
  // One 120 Hz step of the whole world.
  void tick(bool control) {
    stamps.live = control && mode == PLAY && Cards::here();
    Cost::Laps laps;
    laps.to("tick: player, keys");
    Input none;
    const Input &k = control && !beam.on() && !highScore.keys(in) && !missions.keys(in) && !casino.keys(in) && !estate.keys(in) && !garages.busy() && !fair.keys(in) && !burgle.keys(in) ? in : none;
    Input mute;
    if (missions.ask && &k != &none) mute = k, mute.hit[K_ACT] = mute.down[K_ACT] = false;  // E answers the phone, not a bumper or a pump
    const Input &keys = missions.ask && &k != &none ? mute : k;
    static double clock = 0;
    if ((float)clock != gTime) clock = gTime;
    clock += DT;
    gTime = (float)clock;
    if (gEnv.live) net.tock(DT);
    else {
      if (gEnv.calm) gEnv.lag += (Env::FAST - (double)gEnv.rate()) * DT / 60;
      gEnv.pass(gEnv.rate() * DT);
    }
    gEvents.flip();
    gDash.blips.clear();
    hero.look = norm(hero.mode == PM_BOARD ? yawDir(cam.yaw) : yawDir(mcam.yaw) + vec3{0, -sinf(mcam.pitch), 0});
    stuntStep(DT);
    beam.hold(DT, keys), beam.tell();
    player.step(keys, DT);
    if (hero.mode == PM_BOARD) {
      sk8.step(keys);
      hero.p = sk8.pos;
      hero.v = sk8.vel;
      hero.yaw = sk8.yaw;
      if (sk8.towCan >= 0)
        gDash.hint("[E] Grab the bumper", .25f);
      else if (sk8.tow >= 0 && sk8.towT < 4)
        gDash.hint("[A] [D] Swing, [SPACE] jump, [E] let go", .25f);
    }
    vec3 home = hero.p;
    if (mode == TITLE) hero.p = front.focus;  // on the title the city lives where the camera flies
    laps.to("tick: traffic");
    life.eye = hero.mode == PM_BOARD ? cam.eye : mcam.oldEye;
    life.facing = norm((hero.mode == PM_BOARD ? cam.tgt : mcam.oldAt) - life.eye);
    traffic.step(DT, hero.p);
    laps.to("tick: lots, rounds, police, trains");
    lots.step(hero.p);
    rounds.step(DT);
    police.step(DT);
    army.step(DT);
    for (auto &q : army.wreck) traffic.stray.push_back({q.first, q.second, gTime});
    army.wreck.clear();
    net.place();
    rivals.place();
    trains.step(DT);
    edge.step();
    laps.to("tick: cars (physics)");
    speedway.steer(DT);
    rivals.steer(DT);
    cars.step(DT);
    wires.spark(DT);
    laps.to("tick: people");
    life.karma = karma.v * .01f;
    int h = life.step(DT, hero.p, hero.v, hero.mode == PM_BOARD && sk8.st == SK_BAIL);
    if (h >= 0 && hero.mode == PM_BOARD) {
      sk8.bump(flat(life.npc[h].p - sk8.pos));
    }
    if (mode == TITLE)
      hero.p = home;
    else
      front.tally.step(DT), bank.step(DT, gEnv.live ? bank.own : gEnv.day, Bank::today());
    laps.to("tick: animals");
    wild.step(DT);
    laps.to("tick: jobs, shops, homes, tasks");
    beacons.list.clear();
    busPage.tick(DT);
    riding.step(DT);  // on a bus the keys are for that, unless the phone is out
    sports.step(DT);  // his game has the keys as long as it lasts
    rails.step(DT);
    fair.step(DT);
    burgle.hands(DT);  // a panel at a door: E is for that before anybody else asks
    if (fmodf(gTime, 1.f) < DT) thingsPage.tidy();
    gigs.listen();  // before the shops: a phone that asks and the door of an order come first
    tale::oak::work(DT);
    stories.step(DT);   // beside somebody of a story as well
    if (!W.arcades.empty()) mallWork.offer();
    if (highScore.on || !W.arcades.empty()) highScore.step();
    work.step();        // in its ring E is for the shift, also with a shop door in reach
    shopping.step(DT, estate.idle.kind);  // at the door of a shop E is for what it sells
    garages.step(DT);
    customShop.step();
    deeds.step(DT);
    greet(hero.p);
    old86.step(DT);
    casino.step(DT);
    carvings.step(DT);
    remember.step();
    cards.step();
    rivals.step(DT);
    speedway.step(DT);
    rivals.record();
    estate.step(DT);  // before the bed upstairs, which is at the same door
    fires.step(DT);  // before the trades: beside the truck E is for the hose
    trades.step(DT);
    golfCarts.step(DT);
    swept.step(DT);
    riding.ask(DT);   // at a stop: behind every door, see Keys
    rails.ask();
    burgle.step(DT);  // a door is the last thing E is for
    friends.step(DT);
    missions.step(DT);
    net.step(DT);
    mendInTime();
    nobodys();
    sane();
    if (stamps.live) stamps.step(DT);
    stamps.live = false;
    laps.to("tick: snapshot for replay");
    prev = cur;
    cur = Snap();
    cur.t = gTime;
    cur.hour = gEnv.hour, cur.rail = gEnv.railHour();
    if (hero.mode == PM_BOARD) sk8.write(cur);
    player.write(cur);
    if (missions.onBench()) missions.benchPose(cur);
    if (missions.cur == Missions::MALL) mallWork.write(cur);
    estate.write(cur);
    if (highScore.on) highScore.write(cur);
    tale::oak::tick(cur);
    if (shopping.order && !estate.idle.kind && !highScore.on && !handset.lift) shopping.carry(cur);
    if (mode == PLAY && handset.lift > 0 && !(cur.flags & SNF_TRAY) && !missions.talking() && !gHose.held && !player.deckOut &&
        (cur.mode != PM_FOOT || player.act == Player::A_MOVE) && (cur.mode != PM_BOARD || sk8.st == SK_GROUND))
      HandsetWorld::pose(cur, handset.lift, handset.fold);
    cars.write(cur);
    net.write(cur);
    life.write(cur);
    wild.write(cur);
    rounds.write(cur);
    police.write(cur);
    recd.push(cur);
    laps.to("tick: Squirrel");
    stunts.record(cur, mode == PLAY);
    laps.to("tick: effects");
    fx.step(cur, DT);
  }
  // Hands the audio thread everything that can be heard from the camera at this moment (45h_ears).
  void mix() {
    LAP("sound: what is heard (mix)");
    const bool rp = mode == REPLAY && replay.on, brd = shown.mode == PM_BOARD;
    const vec3 eye = rp ? replay.eye : brd ? cam.eye : mcam.oldEye;
    ears.title = mode == TITLE;
    if (squirrelReplay.loading) {
      ears.hear(cur,eye,replay.at-eye,true,true,1,[](int) { return false; },true);
      return;
    }
    if (squirrelReplay.on) {
      Env sky = gEnv;
      gEnv = squirrelReplay.cut.env;
      ears.hear(shown,eye,replay.at-eye,true,false,squirrelReplay.speed,[](int) { return false; },true);
      gEnv = sky;
      return;
    }
    ears.hear(shown, eye,
              rp    ? replay.at - eye
              : brd ? yawDir(cam.yaw)
                    : mcam.oldAt - eye,
              rp, mode == PAUSE, rp && replay.cur < replay.shots.size() ? replay.shots[replay.cur].speed : 1, [](int i) { return life.npc[i].look.fem; });
  }
  float wantRep = 0;
  void watchStunt() {
    nuts.watch = false;
    if (!nuts.on() || (nuts.page != SquirrelPage::DETAIL && nuts.page != SquirrelPage::ENTRY)) return;
    auto &r = squirrelReplay;
    if (!nuts.feature() || !r.load(nuts.feature()->find.tape,nuts.prize())) {
      squirrel.note = "Can't play this clip.";
      return;
    }
    wantRep = 0;
    W.hold = true;
    r.ahead = W.ahead, W.ahead = hero.p;
    r.age = 0, r.loading = r.on = true;
    liveTime = gTime;
    mode = REPLAY;
    replay.on = true;
    snd.play(SX_TAPE,.5f);
  }
  void startReplay() {
    if (mode != REPLAY && hero.mode == PM_BOARD && sk8.st != SK_GROUND && sk8.st != SK_BAIL) return;
    if (mode != REPLAY) {
      const Moment *b = moments.best();
      again = b && b->id == clip.id;
      clip = b ? *b : moments.ride();
    } else
      again = true;
    if (clip.beat.empty() && !clip.trick) return;
    variant = again ? variant + 1 : (int)replay.started + 1;
    W.hold = true;
    W.stream(recd.head(clip.trick ? clip.rec.t0 : clip.beat[0].t).pos, {0, 0, 0}, true);  // the place may have been left behind
    if (!replay.start(clip, variant)) {
      if (mode == REPLAY) endReplay();
      W.hold = false;
      return;
    }
    if (mode != REPLAY) {
      liveTime = gTime;
      hour0 = gEnv.hour;
      rain0 = gEnv.rain;
      wet0 = gEnv.wet;
      fog0 = gEnv.fog;
      signals0 = gSignals;
    }
    mode = REPLAY;
    snd.play(SX_TAPE, .8f);
  }
  void endReplay() {
    replay.on = false;
    mode = PLAY;
    W.hold = false;
    if (squirrelReplay.on) {
      squirrelReplay.on = squirrelReplay.loading = false;
      W.ahead = squirrelReplay.ahead;
      gTime = liveTime;
      W.rewound();
    } else {
      gTime = liveTime;
      gEnv.hour = hour0;
      gEnv.rain = rain0;
      gEnv.wet = wet0;
      gEnv.fog = fog0;
      gSignals = signals0;
      for (auto &q : R.rip) q.w = 0;
      fx.step(cur, 1e-4f);
    }
    snd.play(SX_TAPE, .5f, 0, 1.2f);
    acc = 0;
    hud.t = 0;
  }
  // ---- one game out, another in ----
  // Everything of the game before goes: what is his in the street and what he has broken, whoever is after him, what is under way. Then d. What a save does not
  // hold and a module still remembers has to be put back here, or in Saves::apply(), or one game inherits it from the other.
  void load(const SaveData &d, bool anew) {
    if (mode == REPLAY) endReplay();
    beam.quit();
    trades.setDown();
    fires.clear();
    if (hero.mode == PM_ENTER) player.stopEnter();
    if (hero.veh >= 0) cars.v[hero.veh].driver = DR_NONE;
    speedway.clear();
    sports.quit();
    riding.end(), riding.paid = -1e18, busPage.stopIt();
    player.toFoot(hero.p, hero.yaw);
    for (auto &q : missions.car)
      if (q.i >= 0 && cars.v[q.i].gen == q.gen) cars.remove(q.i);
    for (auto &c : cars.v)
      if (c.on && !c.guest && (c.his || c.stolen || c.wrecked || c.health < .7f)) cars.remove(c.id);
    if (!net.on()) {  // else Net::clear() has done it, and the ruins are those of the others
      for (int id : gWrecks.hurt()) Net::mend(id);
      gWrecks.news.clear();
    }
    for (auto &b : debris.b) b.on = false;
    gLeaks.clear(), gBoom.clear(), gFares.clear();
    life.reset();
    fair.stop();
    casino.at = -1, casino.phase = 0, casino.down = casino.won = casino.night = 0;
    garages.at = -1;
    customShop.wants = false;
    lowBridge = LowBridge();
    for (auto &q : lots.held) q.gone = false;
    shopping.restT = shopping.signT = 0, shopping.teller.clear();
    shopping.visitT = 0, shopping.parcels = 0;
    shopping.order = nullptr;
    for (float &t : karma.restT) t = 0;
    burgle.drop();
    army = Army(), police.back = false;
    estate.back = 0, estate.idle.kind = 0, estate.rings.clear(), estate.old.clear();
    places.spent = places.earned = 0, places.sprayed = 0;
    missions.shift = 0, missions.streak = missions.level = missions.calls = 0, missions.bus = Missions::BusRun(), missions.where.clear();
    missions.nurseV = missions.pull = -1, missions.nurseHp = missions.bell = missions.giftT = missions.tipT = missions.stuckT = 0;
    gEnv.slept = 0;
    moments.kept.clear(), moments.open = false;
    snd.play(SX_TAPE, .5f, 0, 1.2f);
    stunts.recent = {}, stunts.cue = -1, stunts.mode = -1;
    if (nuts.on()) gigs.row.clear();
    nuts.watch = false;
    squirrel.reset();
    saves.apply(d), beam.told = -1;
    estate.old.clear();
    gEnv.day = Front::dayOf(d);
    shopping.dress(d.outfit, d.hair);
    W.restore();
    holes.clear();
    trains.hurt.clear();
    edge.restore();
    if (anew) {  // as on the first day, on his board in the square
      missions.awake = -1, missions.callT = 0;
      hero.p = startAt();
      sk8.respawn(hero.p, 0);
      sk8.fade = 1;
      hero.mode = PM_BOARD, hero.yaw = 0, hero.v = {0, 0, 0};
    }
    settled();
  }
  // He stands somewhere else now: the streets there, and cameras that do not fly across town.
  void settled() {
    W.stream(hero.p, {0, 0, 0}, true);
    traffic.last = hero.p;
    const double secs = front.tally.secs;
    const float hour = gEnv.hour;
    const int day = gEnv.day;
    const Mode was = mode;
    mode = PLAY;
    tick(false);
    mode = was;
    front.tally.secs = secs, gEnv.hour = hour, gEnv.day = day;
    prev = cur;
    recd.low = std::max(recd.low, recd.count - 1);  // no replay goes back into the other game
    cam = ChaseCam(), mcam = ModeCam();
    cam.snapTo(cur);
    mcam.yaw = cam.yaw = hero.yaw;
    acc = 0;
  }
  void beamed() {  // in the dark: he is somewhere else, in the street as it is after any long way
    const int far_ = cam.mode;
    if (!beam.land()) return gDash.say("NOTHING THERE", "No free ground anywhere near.", 0xe8e4da, 3);
    if (hero.veh >= 0)
      for (auto &c : cars.v)  // what the place was chosen without: he stands there now, and Traffic::reset() lays the street round him
        if (c.on && c.id != hero.veh && !c.his && !c.mission && !c.guest && cars.mate(c) != &cars.v[hero.veh] && len(hero.p - c.p) < cars.v[hero.veh].s().half.x + c.s().half.x + 1) cars.remove(c.id);
    settled();
    cam.mode = far_;
    moments.kept.clear(), moments.open = false;
    traffic.last = {1e6f, 0, 0};
    tick(false);
    prev = cur;
  }
  void refund() {  // the wheel still turns: no money is lost on the way out
    if (highScore.on) highScore.finish(true);  // the record of a run he leaves in the middle
    front.tally.cashWas += casino.refund();
  }
  // A game alone, from the title or in place of the one he is in.
  void start(int i, bool anew) {
    const bool title = mode == TITLE, was = saves.place[i].has;
    refund();
    if (!saves.flush()) return gDash.say("NOT SAVED", "This game stays, since it could not be written.", 0xff5a4a, 6);
    saves.again();
    if (saves.place[i].has != was) return front.openGames();  // another copy of the game has been there
    SaveData d = saves.place[i].d;
    const bool empty = !saves.place[i].has;
    if (anew) {
      d = SaveData();
      d.born = (double)time(nullptr);
    }
    if (title) front.sun(d), d.hour = front.startHour, d.day = front.startDay;
    load(d, anew);
    saves.begin(d, i, !anew || empty);
    front.met = !anew;
    if (anew && front.meet()) return;
    if (title) front.leave(), acc = DT;
    mode = PLAY;
  }

  // What a save does not say about the game he leaves for the one online. He comes back to the same spot, and nobody there has noticed.
  struct Stand {
    bool on = false, ours = true;
    SaveData d;
    std::set<uint32_t> bought;  // which of the cars are honestly his
    bool lies = false, board = false;  // lies: he was down or under arrest, so he comes back at home
    vec3 p;
    float yaw = 0, look = 0, hp = 1, stamina = 1, heat = 0, hour = 0;
    int day = 0, veh = -1;
    std::vector<std::pair<Vehicle, Bike>> car;  // what is his in the street
    Missions::Slot gift;
    bool foot = true;
    Gigs::Held gig;
  } stand;
  bool park() {
    refund();
    trades.setDown();
    fires.clear();
    speedway.quit();
    if (!saves.flush()) return false;
    stand = Stand();
    if (!saves.on) return true;  // from the title
    sports.quit();
    riding.drop();  // he comes back to the pavement, not to where the bus was
    stand.on = true, stand.ours = saves.ours;
    stand.bought.insert(missions.bought_.begin(), missions.bought_.end());
    stand.d = saves.take(), stand.d.played = saves.held.played;
    stand.lies = hero.dead || hero.busted;
    stand.p = burgle.outside(), stand.yaw = hero.yaw, stand.look = hero.mode == PM_BOARD ? cam.yaw : mcam.yaw;
    stand.board = hero.mode == PM_BOARD;
    stand.hp = hero.hp, stand.stamina = hero.stamina, stand.heat = hero.heat;
    stand.hour = gEnv.hour, stand.day = gEnv.day;
    stand.veh = hero.riding() ? hero.veh : -1;
    stand.gift = missions.gift;
    stand.gig = gigs.hold();
    for (auto &c : cars.v)
      if (c.on && !c.guest && !c.wrecked && (c.his || c.id == stand.veh)) stand.car.push_back({c, gBikes[c.id]});
    return true;
  }
  void unpark() {
    const Stand o = stand;
    stand = Stand();
    load(o.d, false);
    saves.begin(o.d, saves.slot, o.ours);
    gEnv.hour = o.hour, gEnv.day = o.day;
    if (o.lies) return;
    std::map<uint32_t, Missions::Slot> now;  // by what they were
    int in = -1;
    for (auto &q : o.car) {
      for (auto &c : cars.v)  // whoever has driven up meanwhile
        if (c.on && !c.his && len(c.p - q.first.p) < 7) cars.remove(c.id);
      int i = cars.spawn(q.first.kind, q.first.p, 0);
      if (i < 0) {
        int far_ = -1;
        for (auto &c : cars.v)
          if (!c.his && !c.mission && (far_ < 0 || len(c.p - o.p) > len(cars.v[far_].p - o.p))) far_ = c.id;
        if (far_ < 0) continue;
        cars.remove(far_), i = cars.spawn(q.first.kind, q.first.p, 0);
        if (i < 0) continue;
      }
      Vehicle &c = cars.v[i];
      const uint32_t gen = c.gen;
      c = q.first, c.id = i, c.gen = gen, c.driver = DR_NONE, c.tow = -1;
      if (c.dent >= 0) c.dent = gDents.put(c.d), c.dentAt = gDents.puts;  // the old shape may be written over by now
      gBikes[i] = q.second, gBikes[i].gen = gen;
      now[q.first.gen] = {i, gen};
      if (o.bought.count(q.first.gen)) missions.bought_.push_back(gen);
      if (q.first.id == o.veh) in = i;
    }
    const auto moved = [&](Missions::Slot s) { return s.i >= 0 && now.count(s.gen) ? now[s.gen] : Missions::Slot(); };
    if (const auto g = moved(o.gift); g.i >= 0) {
      if (missions.gift.i >= 0 && cars.v[missions.gift.i].gen == missions.gift.gen) cars.remove(missions.gift.i);
      missions.gift = g;
    }
    W.stream(o.p, {0, 0, 0}, true);
    if (in >= 0) {
      const Vehicle was = cars.v[in];
      hero.p = was.p, hero.yaw = o.yaw;
      cars.v[in].stolen = true, front.tally.takenVeh = in, front.tally.takenGen = was.gen;  // neither a theft nor one more ride
      player.target = in, player.takeWheel();
      Vehicle &c = cars.v[in];
      c.stolen = was.stolen, c.engine = was.engine, c.mode = VM_SIM;
      player.wire = 0;
      hero.v = c.v;
    } else {
      player.toFoot(o.p, o.yaw);
      hero.p = o.p;
      if (o.board) {
        sk8.respawn(o.p, o.yaw);
        hero.mode = PM_BOARD;
      }
    }
    hero.hp = o.hp, hero.stamina = o.stamina;
    gigs.resume(o.gig, moved);
    settled();
    hero.heat = o.heat;
    mcam.yaw = cam.yaw = o.look;
    gEnv.hour = o.hour, gEnv.day = o.day;
  }
  // A world has opened: from the menu straight into its streets, or, after a broken line, unnoticed.
  void come() {
    net.entered = false;
    if (net.back && saves.away) return net.sky();
    if (mode == REPLAY) endReplay();
    const bool title = mode == TITLE;
    SaveData d;
    bool anew = false;
    if (!net.choose(d, saves.on ? saves.take() : saves.held, anew) || !park()) {  // he must not lose the one for the other
      net.leave(false);
      net.note = "Your games cannot be written on this computer, so you stay in this one.";
      return;
    }
    net.lamps(0, true);  // before the streets fill
    load(d, anew);
    saves.away = true;
    saves.begin(d, saves.slot, true);
    net.saveT = net.clock - 45;  // the first one soon
    if (title) front.leave(), acc = DT;
    front.go(Front::HOME);  // whatever page was open is closed properly: one of them lends a clip to the network
    mode = PLAY;
    front.met = !anew;
    if (gTown.on && !estate.asked && !estate.moved && estate.deeds.empty() && !estate.bar()) {  // his first time among others: where does he want to live?
      mode = PAUSE;
      front.openMap(true);
      front.settle = anew ? 1 : 2;
      memset(in.hit, 0, sizeof in.hit);
    } else if (anew) {
      mode = PAUSE;
      front.openPause();
      front.meet();
    }
    net.sky();
  }
  // Out of the world again, by himself, thrown out, or because the line has been gone for a minute: back to the game alone, which waits with the menu open.
  void home() {
    refund();
    saves.flush(true);
    if (net.again) net.leave(), net.note = "The line is gone. Your online game is kept, and goes on when you connect again.";
    saves.away = false;
    net.home();
    if (stand.on) {
      unpark();
      mode = PAUSE;
      front.openPause();
    } else {
      load(SaveData(), true);
      saves.rest();
      mode = TITLE;
      front.title = true, front.leg = -1, front.sel = 0;
    }
    front.above = front.title && update.offer();
    for (auto &q : front.items())
      if (q.second == 11) break;
      else front.sel++;
    front.page = Front::ONLINE, front.pageT = 0, front.opt = front.ask = 0;  // not go(): that would call the server, and throw him out elsewhere
    memset(in.hit, 0, sizeof in.hit);
  }
  // ---- a pad ----
  Pads::Where doing() const {
    Pads::Where w;
    w.ctx = mode == TITLE || mode == PAUSE ? front.page == Front::CHART ? Pads::CHART : Pads::MENU : mode == REPLAY ? (int)Pads::TAPE : (casino.at >= 0 || mallWork.panel || highScore.on) ? (int)Pads::CASINO : Hud::guide(hero.mode, hero.veh);
    w.phone = mode == PLAY && handset.choosing();
    w.cabinet = mode == PLAY && highScore.on;
    w.person = w.ctx == Pads::MENU && (front.page == Front::PERSON || front.page == Front::THINGS || front.page == Front::CUSTOM);
    if (w.ctx == Pads::BOARD) w.air = sk8.st == SK_AIR, w.loose = sk8.st != SK_GROUND || sk8.manual, w.bumper = sk8.tow >= 0 || sk8.towCan >= 0;
    if (hero.veh < 0) return w;
    w.gears = sim.on && sim.manual;
    if (w.ctx == Pads::BMX || w.ctx == Pads::MOTO) w.air = gBikes[hero.veh].mode == BM_AIR || gBikes[hero.veh].mode == BM_QUARTER, w.loose = gBikes[hero.veh].mode != BM_ROLL || gBikes[hero.veh].man;
    w.plane = cars.v[hero.veh].kind == VK_PLANE;
    return w;
  }
  // What the hands feel: the motor of a wheel, those of a pad.
  void hands(float dt, bool here) {
    if (!here) rims.tryT = -1;
    const bool play = mode == PLAY && here && !hero.dead, wheel = play && hero.veh >= 0 && hero.mode == PM_CAR;
    float pull = 0, soft = 0, slide = 0, speed = 0;
    if (wheel) {
      const Vehicle &c = cars.v[hero.veh];
      speed = len(flat(c.v));
      const float at = c.in.steer, roll = sat(speed / 4);
      pull = -at * .12f * (1 - roll);  // standing, the rubber only twists
      if (!sim.on || flies(c.kind) || armoured(c.kind))
        pull -= at * .4f * roll;
      else
        pull += sim.pull * Sim::share(c.kind == VK_STOCK) * roll + sim.kick + sim.rough * .6f * sinf(gTime * 130) * sinf(gTime * 41);
      soft = .12f + .2f * sat(speed / 25);
      if (speed > 4) slide = sat((fabsf(dot(c.v, norm(cross(c.fwd(), c.up())))) / speed - .12f) * 3);
    }
    rims.force(tanhf(pull * 1.7f), soft, wheel, dt);  // little pulls are to be felt, great ones have an end
    if (!pads.p.id) return;
    const bool on = play && pads.on && rims.shake;
    const float low = std::max(player.shake, sk8.shake) * 1.5f, high = wheel ? slide * .35f + sim.rough * .8f + fabsf(sim.kick) * .4f : 0;
    const float age = gTime - snd.buzzAt;
    const float buzz = age >= 0 && age < .46f && fmodf(age, .27f) < .17f ? .42f : 0;
    platRumble(pads.p.id, on && low > .04f ? sat(low) : 0, on ? sat(high + buzz) : 0);
  }
  // Before every picture: reads the pad into in, and the keys it holds into want. True when it was touched.
  bool feed(bool *want, float dt, bool here) {
    bool lost = false;
    bool touched = pads.step(in, want, dt, doing(), here, &lost);
    if (touched) rims.on = false;
    touched |= rims.step(in, want, dt, doing(), here, &lost, hero.veh);
    if (rims.on) pads.on = false;
    if (rims.saidT > 0 && mode == PLAY) gDash.hint(rims.said, rims.saidT), rims.saidT = 0;
    hands(dt, here);
    if (lost && mode == PLAY) mode = PAUSE, front.openPause();
    if (pads.saidT > 0 && mode == PLAY) gDash.hint(pads.said, pads.saidT), pads.saidT = 0;
    return touched;
  }
  // Keys that act on the game itself. Returns false when nothing below should see this frame's presses.
  void menu(float dt) {
    auto pressed = [&](Key k) {
      bool h = in.hit[k];
      in.hit[k] = false;
      return h;
    };  // consumed here, so a frame without a sim tick cannot toggle twice
    front.apply(dt);
    if (mode != PLAY && (net.to.empty() || !friends.live)) net.typing = false;
    trouble.live = (mode == TITLE || mode == PAUSE) && front.page == Front::WRONG;
    if (!trouble.live && trouble.stage == Trouble::SENDING) trouble.step();
    if (pressed(K_WRONG) && front.mayTell()) trouble.want = true, trouble.street = false;
    account.live = (mode == TITLE || mode == PAUSE) && front.page == Front::ONLINE;
    if (net.entered) come();
    clips.step(dt, in.down[K_CLIP], mode == PLAY && !net.typing, mode == REPLAY && !squirrelReplay.on);
    if (mode == PLAY && nuts.watch) {
      watchStunt();
      memset(in.hit,0,sizeof in.hit);
      return;
    }
    if (mode == REPLAY && squirrelReplay.on) {
      if (pressed(K_PAUSE) || pressed(K_BACK) || pressed(K_T) || pressed(K_OLLIE) || pressed(K_OK) || pressed(K_ACT)) {
        endReplay();
        in.down[K_OLLIE] = false;
      } else if (pressed(K_REPLAY) || pressed(K_CAM) || pressed(K_TOUCH)) {
        if (!squirrelReplay.loading) squirrelReplay.plan(squirrelReplay.angle+1);
      }
      memset(in.hit,0,sizeof in.hit);
      return;
    }
    if (clips.wants) {
      clips.wants = false;
      if (mode == REPLAY) endReplay();
      mode = PAUSE;
      front.openClips();
      memset(in.hit, 0, sizeof in.hit);
      return;
    }
    if (mode == PLAY && handset.launch) {
      mode = PAUSE;
      if (handset.launch == Gigs::PLAN) front.openMap(true);
      else if (handset.launch == Gigs::ALBUM) front.openThings(), thingsPage.tab = 2;
      else front.openClips();
      handset.launch = 0;
      memset(in.hit, 0, sizeof in.hit);
      return;
    }
    if (busPage.wants && mode == PLAY) {
      busPage.wants = false;
      mode = PAUSE;
      front.openMap(true);
      busPage.on = false, busPage.toggle();
      if (busPage.requested >= 0) {
        busPage.stop = busPage.requested;
        chart.look = transit.stop[busPage.stop].p;
        chart.magTo = 1.25f;
        busPage.requested = -1;
      }
      memset(in.hit, 0, sizeof in.hit);
      return;
    }
    if (customShop.wants && mode == PLAY) {
      customShop.wants = false;
      mode = PAUSE;
      front.openCustom();
      memset(in.hit, 0, sizeof in.hit);
      return;
    }
    if (!shopping.teller.empty() && mode == PLAY) {
      mode = PAUSE;
      front.openBank(shopping.teller);
      shopping.teller.clear();
      memset(in.hit, 0, sizeof in.hit);
      return;
    }
    if (mode == TITLE || mode == PAUSE) {
      if (front.steer(in, dt) == Front::RESUME) {
        if (mode == TITLE) {
          front.leave();
          acc = DT;
        }
        mode = PLAY;
      }
      if (front.play >= 0) {
        const int i = front.play;
        front.play = -1;
        start(i, front.fresh);
      }
      memset(in.hit, 0, sizeof in.hit);
      return;
    }  // the title, the pause menu and the big map
    if (mode == PLAY && handset.active() && (!net.typing || friends.writing()) && !missions.talking()) handset.keys(in, dt);
    if (beam.on() && mode == PLAY)
      for (int k = 0; k < K_COUNT; k++) in.hit[k] &= k == K_PAUSE;
    const bool stunt = (hero.mode == PM_BOARD ? in.down[K_OLLIE] || sk8.st != SK_GROUND || sk8.charging
                                                                  : hero.mode == PM_BIKE && hero.veh >= 0 && (in.down[K_OLLIE] || gBikes[hero.veh].mode != BM_ROLL));
    if (mode == PLAY && in.hit[K_METHOD] && !stunt && !hero.dead && !hero.busted) {
      in.hit[K_METHOD] = false;
      mode = PAUSE;
      const bool stop = Riding::afoot() && !riding.on && riding.stop >= 0 && riding.stood > .4f;  // its panel says so
      front.openMap(true);
      if (stop && !busPage.on) busPage.toggle();
      return;
    }  // M is a grab in the air and the map everywhere else
    if (mode == PLAY && in.hit[K_HARD] && hero.mode == PM_FOOT && !hero.dead && !hero.busted && !missions.talking() && !places.busy()) {
      mode = PAUSE;
      front.openThings();
      memset(in.hit, 0, sizeof in.hit);
      return;
    }
    if (mode == PLAY && net.on() && in.hit[K_OK] && !missions.talking() && !places.busy() && casino.at < 0 && !highScore.on) {
      in.hit[K_OK] = false;
      net.type();
    }
    if (pressed(K_MUSIC)) snd.button();
    if (pressed(K_HELP)) hud.help = !hud.help;
    pressed(K_FULL);
    bool cam_ = pressed(K_CAM), pause = pressed(K_PAUSE), rep = pressed(K_REPLAY);
    if (mode == REPLAY) {
      if (pause || in.hit[K_OLLIE] || in.hit[K_OK] || in.hit[K_ENTER]) {
        endReplay();
        in.down[K_OLLIE] = false;
        memset(in.hit, 0, sizeof in.hit);
      } else if (cam_ || rep)
        startReplay();
    } else if (pause && mode == PLAY) {
      mode = PAUSE;
      front.openPause();
    } else if (mode == PLAY && rep) {
      startReplay();
      if (mode != REPLAY) wantRep = 1.8f;
    } else if (cam_ && mode == PLAY && visor.kind != Visor::SCREEN) {
      visor.recentre();  // his own eyes are the only camera
    } else if (cam_ && mode == PLAY) {
      cam.mode = (cam.mode + 1) % 3;
      mcam.mode = (mcam.mode + 1) % (hero.mode == PM_CAR ? 4 : 3);
    }
    if (mode == PLAY && wantRep > 0) {
      wantRep -= dt;
      if (hero.mode != PM_BOARD || (sk8.st == SK_GROUND && sk8.landT > .35f)) {
        wantRep = 0;
        startReplay();
      }
    }  // Z in the air is kept until the landing
  }
  // Advances the replay or the world by dt and returns the camera for this frame. The test harness calls this too.
  bool filmed = false;  // another camera than the one that follows him has the picture
  View advance(float dt, bool fixed = false) {
    View v;
    bool was = mode == REPLAY;
    LAP("frame: camera, menu, clips");
    net.frame(dt);
    account.frame();
    menu(dt);
    if (mode != REPLAY && saves.away && !net.shared()) home();
    if (mode == REPLAY && squirrelReplay.on) {
      if (squirrelReplay.loading && !squirrelReplay.prepare(dt)) {
        shown = cur;
        v.at = hero.p, v.eye = hero.p + vec3{0,1,3};
        replay.eye = v.eye, replay.at = v.at;
      } else if (!squirrelReplay.step(dt,shown,v)) endReplay();
      else {
        gTime += dt*squirrelReplay.speed;  // rain, water and tiles that come in go by it
        W.stream(shown.pos,shown.vel);
        sim.seat = sim.glass = sim.scope = false;
      }
    } else if (mode == REPLAY) {
      float sdt = 0;
      if (!replay.step(dt, sdt))
        endReplay();
      else {
        shown = replay.snap;
        gTime = shown.t;
        gEnv.hour = shown.hour;
        const auto &x = recd.extra((long)replay.t);
        gEnv.rain = x.rain;
        gEnv.wet = x.wet;
        gEnv.fog = x.fog;
        gSignals = x.signals;
        W.stream(shown.pos, {0, 0, 0});
        fx.step(shown, sdt);
        v = replay.view();
        sim.seat = sim.glass = sim.scope = false;
      }
    }
    if (mode != REPLAY) {
      if (mode == PLAY) {
        if (shopping.visitT > 0) shopping.visitT = std::max(0., shopping.visitT - dt);
        float g = Front::gainOf(front.gain);
        if (visor.kind == Visor::SCREEN) mcam.look(in.mx * g, in.my * (front.invert ? -g : g));
        else visor.steer(in, g, dt);
      }
      if (mode == PLAY && beam.step(dt)) beamed();
      if (mode != PAUSE && !was) acc += dt;
      int n = 0;
      while (acc >= DT * .999 && n < 8) {
        tick(mode == PLAY);
        acc -= DT;
        n++;
        memset(in.hit, 0, sizeof in.hit);
        in.wheel = 0;  // like hit it waits for a tick: a fast screen has pictures without one
      }
      if (n == 8 || fixed) acc = 0;
      LAP("frame: mixSnap, camera");
      mixSnap(shown, prev, cur, fixed ? 1.f : (float)(acc / DT));
      if (!front.shake) shown.shake = sk8.shake = 0;
      float cd = mode == PAUSE ? 0 : dt;
      if (shown.mode == PM_BOARD) {
        v = cam.update(shown, sk8, cd, mode == TITLE);
        mcam.yaw = cam.yaw;
        mcam.init = true;
      } else {
        const int own = mcam.mode;
        if (visor.live && visor.fits(shown, false) == Visor::SEAT) mcam.mode = 3;  // behind the wheel, whatever C has chosen
        v = mcam.update(shown, cd);
        mcam.mode = own;
        cam.yaw = mcam.yaw;
      }
      if (mode == TITLE) v = front.fly(dt), sim.seat = sim.glass = sim.scope = false;
      const vec3 e = v.eye;
      if (mode == PAUSE) estate.film(v);
      if (mode == PLAY) {
        missions.film(v);
        estate.film(v);
        fair.film(v);
        if (highScore.on) highScore.film(v);
        v.fade *= 1 - beam.dark();
        if (len(v.eye - e) > .05f) sim.seat = sim.glass = sim.scope = false;  // somebody else's camera
        clips.see(v, sim.seat || sim.glass);
        LAP("frame: Saves::step");
        saves.step(dt);
      }
      filmed = len(v.eye - e) > .05f || highScore.on || estate.watching() || estate.dining() || tale::plays.whole();
    }
    if (!(fine(v.eye) && fine(v.at) && fabsf(v.fov) < 4)) {
      cam = ChaseCam();
      mcam = ModeCam();
      cam.snapTo(cur);
      mcam.yaw = cam.yaw;
      v = View();
      v.at = hero.p + vec3{0, 1.2f, 0};
      v.eye = v.at + vec3{-3, 1, 0};
    }
    if (mode == PLAY) handset.step(dt);
    else if (gigs.inBook()) friends.close(), gigs.row.clear();
    if (mode == REPLAY || mode == PAUSE) memset(in.hit, 0, sizeof in.hit), in.wheel = 0;
    in.any = false;
    in.mx = in.my = 0;
    pads.at = doing();  // a menu may have closed since: the hints are for what is on the screen now
    if (mode != REPLAY) W.stream(mode == TITLE ? front.focus : hero.p, hero.v);
    LAP("frame: edge.stream");
    edge.stream(v.eye);
    if (!squirrelReplay.on) tale::domeView(v);
    return v;
  }
  void frame(float dt, GLuint fb, int pw, int ph, float scale) {
    dt = std::min(dt, .05f);
    View v = seen = advance(dt);
    mix();
    if (visor.live && !trouble.want) headset(v, dt, pw, ph);
    else draw(v, dt, fb, pw, ph, scale);
  }
  // The same picture for a headset: through his own eyes with the writing on a sheet of glass, or all of it on a large screen. See vr.h.
  void headset(View v, float dt, int pw, int ph) {
    const int w = Headset::SW, h = Headset::SH;
    const bool menu = mode == PAUSE && !front.preview();
    const bool eyes = visor.place(shown, v, filmed || (mode != PLAY && !menu), mode == PAUSE || mode == TITLE, dt);
    R.narrow = visor.narrow, R.head = eyes, R.roam = true, R.most = 2, sim.vr = eyes, views.now = false;
    if (eyes) {
      leaveBackdrop();
      v.fade *= 1 - places.dark();
      for (int i = 0; i < 2; i++) R.lenses[i].fb = visor.set.take(i);
      scene(v, dt, 0, visor.set.w, visor.set.h, R.scale);
      R.lenses.clear(), gWide = 0;
      const GLuint fb = visor.set.take(2);
      Pane::wipe(fb, 0, 0, w, h, 0);
      gSheet.on = gSheet.clear = true;
      front.paint(mode == PLAY, false, shown, v, dt, fb, w, h);
      gSheet.on = gSheet.clear = false;
    } else
      show(v, dt, visor.set.take(2), w, h, R.scale);
    if (mode != PLAY && front.mouse.x >= 0 && mode != REPLAY) {  // the pointer of the window is not there
      ink.begin(visor.set.at(2), w, h);
      const vec2 m = front.mouse;
      ink.poly({m, m + vec2{0, 25}, m + vec2{7, 19}, m + vec2{17, 18}}, Ink::C(0x000000));
      ink.poly({m + vec2{1.5f, 3.5f}, m + vec2{1.5f, 21}, m + vec2{6, 16.5f}, m + vec2{13, 16.3f}}, Ink::C(0xffffff));
      ink.flush();
    }
    visor.finish(pw, ph);
    sim.vr = R.head = false, R.narrow = 0;
  }
  void wideScene(const View &v, float dt, GLuint fb, int pw, int ph, float scale) {
    const int w = pw / 3;
    views.lenses(v, pw, ph, sim.seat);
    for (Facet &q : R.lenses) q.fb = fb;
    if (3 * w < pw) Pane::wipe(fb, 3 * w, 0, pw - 3 * w, ph, 1);
    gWide = Views::reach(), gSheet.VP = R.lenses[0].P(R.nearZ, R.farZ) * R.lenses[0].V();
    scene(v, dt, fb, w, ph, scale);
    R.lenses.clear(), gWide = 0;
  }
  // Keep the same view behind the live portrait without drawing the city twice.
  Pane backdrop;
  void leaveBackdrop() {
    if (!backdrop.tex) return;
    for (Pane *p : {&backdrop, &front.portrait}) {
      glDeleteTextures(1, &p->tex), glDeleteFramebuffers(1, &p->fb);
      p->tex = p->fb = 0;
    }
  }
  void portrait(View v, float dt, GLuint fb, int pw, int ph, float scale) {
    if (!backdrop.tex || backdrop.w != pw || backdrop.h != ph) {
      const GLuint bg = backdrop.take(pw, ph);
      if (mode == TITLE) v.fade = 1;
      if (views.now) wideScene(v, dt, bg, pw, ph, scale);
      else scene(v, dt, bg, pw, ph, scale);
    }
    backdrop.lay(backdrop.tex, fb, 0, 0, pw, ph, false);
    const bool games = front.page == Front::GAMES, gearPage = front.page == Front::THINGS;
    if ((games && !gamesPage.who()) || (gearPage && (thingsPage.sure || (thingsPage.tab && !thingsPage.self())))) return;
    const int side = std::max(64, ph * 7 / 10);
    if (front.page == Front::CUSTOM) return customShop.scene(hero.p, front.portrait.take(side, side), side, side, scale);
    personPage.scene(mode == TITLE ? front.focus : hero.p, front.portrait.take(side, side), side, side, scale, games || gearPage, games ? gamesPage.who() : gearPage ? &player.look : nullptr);
  }
  // Three screens side by side in one window. Pages with a stage stay on the middle one.
  void three(View v, float dt, GLuint fb, int pw, int ph, float scale, bool bare) {
    const int w = pw / 3;
    v.fade *= 1 - places.dark();
    R.most = 3;
    if (!bare && (mode == TITLE || mode == PAUSE) && front.preview()) portrait(v, dt, fb, pw, ph, scale);
    else wideScene(v, dt, fb, pw, ph, scale), gSheet.on = true;
    gSheet.clear = true;
    front.paint(mode == PLAY || (bare && mode == PAUSE), mode == REPLAY, shown, v, dt, visor.pane.take(w, ph), w, ph);
    gSheet.on = gSheet.clear = false;
    visor.pane.lay(visor.pane.tex, fb, w, 0, w, ph, true);
    glViewport(0, 0, pw, ph);
  }
  // Straight down like an aerial photograph, so many metres high, north up: ground, roads and paint alone. What stands over 5.5 m is in front of the near plane.
  void chartOf(vec3 at, float metres, int pw, int ph) {
    constexpr float H = 400;
    View v;
    v.eye = at + vec3{0, H, 0}, v.at = at, v.up = {0, 0, -1};
    v.fov = 2 * atanf(metres * .5f / H);
    const float was = R.nearZ;
    R.nearZ = H - 5.5f, R.flatLight = true;
    R.resize(pw, ph);
    R.insts.clear(), R.lights.clear();
    static Mesh none;
    none.clear();
    W.draw(v.eye, {0, -1, 0});
    R.insts.clear();
    R.dyn.upload(none, true);
    R.render(v, at, 0, pw, ph);
    R.nearZ = was, R.flatLight = false;
  }
  void draw(const View &v, float dt, GLuint fb, int pw, int ph, float scale) {
    if (trouble.want) front.unnamed(ink.blank);
    show(v, dt, fb, pw, ph, scale);
    if (!trouble.want) return;
    ink.blank.clear();
    trouble.take(pw, ph, report.facts(mode == TITLE, front.pageName(mode == PAUSE)));
    if (mode == REPLAY) endReplay();
    const bool play = mode == PLAY;
    if (play) mode = PAUSE, front.openPause();
    front.openTrouble(play);
    memset(in.hit, 0, sizeof in.hit);
  }
  void show(const View &v, float dt, GLuint fb, int pw, int ph, float scale) {
    const bool bare = trouble.want && (trouble.street || front.named());  // the street without the page over it
    if (!visor.live) R.most = 1, R.roam = false;
    if (bare || !front.preview() || (mode != TITLE && mode != PAUSE)) leaveBackdrop();
    if (views.now = !visor.live && !fb && views.fits(pw, ph); views.now) return three(v, dt, fb, pw, ph, scale, bare);
    if (!bare && (mode == TITLE || mode == PAUSE) && front.preview()) portrait(v, dt, fb, pw, ph, scale);
    else scene(v, dt, fb, pw, ph, scale);
    if (Cost::without(Cost::OVER)) return;
    LAP("draw: HUD (front.paint)");
    front.paint(mode == PLAY || (bare && mode == PAUSE), mode == REPLAY, shown, v, dt, fb, pw, ph);
    R.stamp("HUD");
  }
  // Whoever looks out of a vehicle, at the wheel or as a passenger, sits dry; on two wheels nobody does.
  void cabin(vec3 eye) {
    R.cab[0] = R.cab[1] = R.cab[2] = {0, 0, 0, 9};
    for (const VehS &c : shown.veh_) {
      if (c.kind < 0 || VEH[c.kind].cls != VC_CAR || len(c.p - eye) > 12) continue;
      const VehSpec &q = VEH[c.kind];
      const vec3 x[3] = {qrot(c.q, {1, 0, 0}), qrot(c.q, {0, 1, 0}), qrot(c.q, {0, 0, 1})}, m = c.p + x[1] * q.cy;
      const float h[3] = {q.half.x, q.half.y + .06f, q.half.z + .04f};
      if (fabsf(dot(eye - m, x[0])) > h[0] || fabsf(dot(eye - m, x[1])) > h[1] || fabsf(dot(eye - m, x[2])) > h[2]) continue;
      for (int k = 0; k < 3; k++) R.cab[k] = {x[k].x / h[k], x[k].y / h[k], x[k].z / h[k], -dot(x[k], m) / h[k]};
      return;
    }
  }
  void scene(const View &v, float dt, GLuint fb, int pw, int ph, float scale) {  // without anything written over it
    if (squirrelReplay.loading) return;
    const bool stash = squirrelReplay.on;
    const Env sky = gEnv;
    if (stash) {
      gEnv = squirrelReplay.cut.env;
      std::swap<WiperState>(shields,squirrelReplay.glass);
      ads.portable = true;
    }
    gFolkEye = v.eye, gFolkEyeOn = true;
    R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
    R.insts.clear();
    R.lights.clear();
    Cost::Laps laps;
    laps.to("draw: ads, edge, lanterns");
    sim.over = sim.glass && !R.lite && !sim.seat;  // from the seat he sees the mirrors on the car
    gBehind = (sim.glass && shown.mode == PM_CAR && !R.lite) || gWide > 8;
    if (!stash) ads.frame(v, (float)pw / std::max(1, ph), net.on(), gEnv.day);
    for (float y : {0.f, -1.6f, 1.6f})
      if (W.mallAt(v.at + vec3{0, y, 0})) W.hallAt = gTime;
    W.draw(v.eye, norm(v.at - v.eye));
    edge.draw(v.eye, norm(v.at - v.eye));
    Snow::chart(v.eye);
    Wet::chart(v.eye);
    // turf.draw(v.eye);  // off: from 5 m on single blades stand out as black specks on a sunny lawn. Needs their shade fixed first
    cabin(v.eye);
    {
      const VehS *c = shown.veh >= 0 && shown.mode == PM_CAR ? &shown.veh_[shown.veh] : nullptr;
      shields.step(shown.t, c && gEnv.rain > .02f && W.ray(c->p + vec3{0, VEH[c->kind].half.y * 2 + .4f, 0}, {0, 1, 0}, 30) < 29.9f, c ? dot(shown.vel, qrot(c->q, {1, 0, 0})) : 0, v.eye);
      if (c && shields.swept && mode == PLAY && shelled(c->kind) && carArt.shield[c->kind].blades && !(c->broken >> VP_GLASS_F & 1))
        snd.play(shields.swept > 4 ? SX_WIPE_DRY : SX_WIPE, sim.seat ? .16f : .05f, 0, 1.35f / shields.motor[Windshields::OWN].T);
    }
    lanternLights(v.eye);
    static Mesh m;
    m.clear();
    MB b(&m, true);
    const Snap &s = shown;
    if (!gTown.on) Kit::westLive(b, v.eye);
    for (auto a : W.arcades)
      if (a->mall->above && !gWrecks.of(a->house).down) Kit::mallTreads(b, *a->mall, s.t, v.eye);
    laps.to("draw: player");
    if (stash) squirrelReplay.actors(b,s,v);
    else if (gBeamThin && mode != REPLAY) {
      static Mesh h;
      static GpuMesh him;
      h.clear();
      MB q(&h, true);
      R.thin = gBeamThin;
      if (gBeamThin < 4) player.draw(q, s, v), him.upload(h, true), R.inst(&him, mat4());
      R.thin = 0;
    } else if (!(mode == PLAY && highScore.on && len(v.eye - highScore.screen) < 1))
      player.draw(b, s, v);
    R.thin = stash ? 0 : gBeamThin;
    if (R.thin < 4 && (s.flags & SNF_BOARD) && (s.mode == PM_BOARD || (len(s.boardP - v.eye) > .62f && len(v.eye - s.sk.j[J_HEAD]) > .42f)))
      R.inst(&life.boardMesh, mTrans(s.boardP) * mQuat(s.boardQ));
    R.thin = 0;
    laps.to("draw: people");
    if (!stash && !Cost::without(Cost::PEOPLE)) life.draw(b, s, v), police.draw(b, s, v);
    laps.to("draw: cars and riders");
    if (!Cost::without(Cost::CARS)) drawRiders(b, s, v);
    if (mode != REPLAY) net.draw(b, s, v);
    if (!stash) holes.draw(v), wires.draw();
    if (!Cost::without(Cost::CARS)) cars.draw(s, v, stash);
    laps.to("draw: signals");
    if (!stash) traffic.drawSignals(b, v.eye);  // also draws riders in live traffic
    if (stash) places.draw(b,s,v);  // keep the launch ramps and leave the jobs out
    else {
      laps.to("draw: trains, animals, jobs, rest");
      rounds.draw(b, s, v);
      fires.draw(b, s, v);
      if (mode == PLAY && net.on()) {
        static const double t0 = Net::real();
        ads.count((float)(Net::real() - t0), [](vec3 a, vec3 b) { return W.clear(a, b); });
      }
      trains.draw(b, s, v);
      swings.draw(b, s, v);
      wild.draw(b, s, v);
      if (!gTown.on) harbor.draw(b, v);
      missions.draw(b, s, v);
      MallWork::draw(b, s, v);
      Trades::cables(b, s, v);
      stories.draw(b, s, v);
      tale::domeDraw(b, v), tale::locals::roads();
      if (mode != REPLAY) beam.draw(s, v);
      riding.draw(b, s, v);
      rails.draw(b, s, v);
      fair.draw(b, s, v);
      speedway.draw(b, v);
      sportsDraw(b, s, v);
      garages.draw(v);
      customShop.drawBay(v);
      deeds.draw(b, s, v);
      if (mode != REPLAY) burgle.draw(b, s, v);
      if (mode != REPLAY) cards.draw(b, v, s.t);
    }
    laps.to("draw: moving mesh to the card (dyn.upload)");
    R.dyn.upload(m, true);
    laps.to("draw: particles");
    if (stash) squirrelReplay.effects(v);
    else fx.emitQuads(v);
    laps.to("draw: rest");
    R.render(v, s.pos + vec3{0, .8f, 0}, fb, pw, ph);
    if (stash) {
      ads.portable = false;
      std::swap<WiperState>(shields,squirrelReplay.glass);
      gEnv = sky;
    }
  }
};
static Game game;
bool Front::game_() { return game.stand.on; }

// ---- what the window needs besides Cocoa, kept apart so that it can be tried without one ----
// Everything that can be held down: key codes 0-127, then shift, control and the two mouse buttons.
enum { SRC_SHIFT = 128, SRC_CTRL, SRC_LEFT, SRC_RIGHT, SRC_PAD, SRC_N = SRC_PAD + K_COUNT };  // PAD: one for each key, pressed by a controller
static int mapKey(int code) {
  if (code >= SRC_PAD) return code - SRC_PAD;
  static const std::pair<int, int> k[] = {
      {13, K_UP},         {126, K_UP},        {1, K_DOWN},       {125, K_DOWN}, {0, K_LEFT},   {123, K_LEFT}, {2, K_RIGHT},  {124, K_RIGHT},
      {49, K_OLLIE},      {38, K_KICK},       {40, K_HEEL},      {37, K_SHOVE}, {32, K_TRE},   {34, K_HARD},  {31, K_IMP},   {45, K_INDY},
      {46, K_METHOD},     {6, K_REPLAY},      {8, K_CAM},        {15, K_RESET}, {11, K_MUSIC}, {35, K_PAUSE}, {53, K_PAUSE}, {48, K_HELP},
      {3, K_ENTER},       {5, K_BOARD},       {4, K_HORN},       {14, K_ACT},   {12, K_Q},     {7, K_X},      {9, K_V},      {17, K_T},
      {18, K_1},          {19, K_2},          {20, K_3},         {21, K_4},     {23, K_5},     {16, K_CLIP}, {29, K_WRONG},     {36, K_OK},    {76, K_OK},    {SRC_SHIFT, K_MANUAL},
      {SRC_CTRL, K_X}, {SRC_LEFT, K_FIRE}, {SRC_RIGHT, K_AIM}};
  for (auto &q : k)
    if (q.first == code) return q.second;
  return -1;
}
struct Held {
  bool on[SRC_N] = {};
  int bound[SRC_N] = {};  // keep the same key through putting the phone away
  // An action stays down as long as one of its sources is: letting go of W does not stop who holds the up arrow too.
  void set(int src, bool d, Input &in) {
    if (src < 0 || src >= SRC_N || on[src] == d) return;
    on[src] = d;
    if (d && src < SRC_PAD) pads.keys();
    if (d) {
      bound[src] = mapKey(src);
      if ((game.mode == Game::PLAY && handset.choosing()) || squirrelReplay.on) {
        if (src >= 123 && src <= 126) bound[src] = K_NAVU + bound[src] - K_UP;
        if (src == SRC_LEFT || src == SRC_RIGHT) bound[src] = src == SRC_LEFT ? K_TOUCH : K_BACK;
      }
    }
    const int k = bound[src];
    if (d && src < SRC_PAD) rims.keys(k);
    if (d) in.any = true;
    if (k < 0) return;
    bool any = false;
    for (int i = 0; i < SRC_N && !any; i++) any = on[i] && bound[i] == k;
    if (any && !in.down[k]) in.hit[k] = true;
    in.down[k] = any;
  }
  bool pad(float dt, bool here) {
    bool want[K_COUNT] = {};
    const bool touched = game.feed(want, dt, here);
    for (int k = 0; k < K_COUNT; k++) set(SRC_PAD + k, want[k], game.in);
    return touched;
  }
  void none(Input &in) {
    memset(on, 0, sizeof on);
    in.still();
    pads.letGo();
    platStill();
    memset(in.down, 0, sizeof in.down);
    memset(in.hit, 0, sizeof in.hit);
    in.mx = in.my = in.wheel = 0;
  }
};
// The time between two pictures as the game should see it, and how often to show one. The clock is read at odd moments, but pictures appear on the beat of the
// screen, so a step close to a whole number of beats becomes one; what was cut off is paid back little by little, so the game never runs fast or slow. A screen
// with more than 90 beats a second gets a picture on every beat only while the work fits with room to spare: an even 60 looks better than a 120 that stumbles.
struct Pacer {
  double hz = 60, last = 0, owe = 0, flip = 0, off = 0, due = 0;
  int each = 1, good = 0, bad = 0, rest = 0, slip = 0;
  int tried = 0;
  bool trying = false;  // the picture is made softer to see whether every beat can be had
  bool loose = false, smooth = true;  // smooth: every beat of a fast screen, at the price of a softer picture
  int pause = 600;  // pictures until the next try, longer after each that failed
  static constexpr int SOON = 90;
  int easy = 0, need = SOON;  // pictures in a row that every beat would have had room for as they are, and how many are asked for: twice as many after each time it did not last
  float low = .72f;           // how soft a picture on every beat may be
  float cpu = 0;
  int held = 0, since = 0;  // pictures on every beat; since: this time
  void screen(double h) {
    if (!(h >= 24 && h <= 500)) h = 60;
    if (fabs(h - hz) < .5) return;
    hz = h;
    each = h > 90 ? 2 : 1;
    good = bad = rest = easy = since = 0;
    owe = 0;
  }
  float step(double t) {
    double dt = last > 0 ? std::max(0., t - last) : 1 / hz;
    last = t;
    if (dt > .05) {
      owe = 0;
      return .05f;
    }
    const double P = 1 / hz, n = std::max(1., floor(dt / P + .5));
    off += (fabs(dt - n * P) / P - off) * .03;
    if (off > .22) return (float)dt;  // off: how far from the beat it usually is; a machine that keeps no beat gets the plain time
    owe += dt - n * P;
    if (fabs(owe) > 2 * P) {
      owe -= dt - n * P;
      return (float)dt;
    }
    const double fix = clampf((float)(owe * .05), (float)(-.05 * P), (float)(.05 * P));
    owe -= fix;
    return (float)(n * P + fix);
  }
  // What processor and graphics needed for the picture, in ms: the slower one counts.
  void cost(float cpu_, float gpu) {
    const float ms = std::max(cpu_, gpu);
    cpu += (cpu_ - cpu) * .05f;
    if (hz <= 90) return;
    if (rest > 0) rest--;
    const double P = 1000 / hz;
    if (each == 1) {
      const bool all = !smooth || cpu_ > .95 * P || R.scale < R.least + .02f;  // nothing left to give; else a softer picture is already on its way
      bad = ms > .95 * P ? bad + 3 * all : std::max(0, bad - 1);
      if (bad > 60) {
        each = 2;
        bad = good = 0;
        rest = pause, pause = std::min(pause * 2, 9600);
        need = since < 10 * hz ? std::min(need * 2, 9600) : std::max(need / 2, SOON);
        since = easy = 0;
      }
    } else {
      good = ms < .92 * P ? good + 1 : 0;
      // What was measured needs no try and so no rest: an arrival that stumbled is over, and the place it led to may be an empty one.
      // Both are smoothed: one slow picture among many does not count.
      const bool room = cpu < .86f * P && gpu < .86 * P && (smooth ? R.fits(.86f * (float)P) > low + .03f : R.scale == 1);
      easy = room ? easy + 1 : std::max(0, easy - 8);
      if ((good > 40 && rest <= 0 && (trying || (R.scale == 1 && ms < .80 * P))) || easy > need) {
        each = 1;
        good = bad = easy = since = 0;
      }
    }
  }
  bool softer = false;
  // Tells the renderer how long it may take. A place too heavy for every beat even at the lowest sharpness gets the sharp picture back, for ten seconds at first.
  void tell(bool smooth_, bool soft = false) {  // soft: much softer still, for every beat of a very wide screen
    if (smooth_ != smooth || soft != softer) smooth = smooth_, softer = soft, rest = 0, pause = 600, easy = 0, need = SOON;
    const float P = (float)(1000 / hz);
    low = soft ? .6f : .72f;
    const bool able = hz > 90 && smooth && cpu < .65f * P;  // a processor too slow for it is not helped by fewer points
    // Not tried blindly: only where the card would keep up at a sharpness that is still allowed, told from what it needs now.
    trying = each > 1 && able && rest <= 0 && tried <= 180 && R.gpuMs > 0 && R.fits(.86f * P) > low + (trying ? -.06f : .03f);
    const bool fast = each == 1 ? hz > 90 && smooth : trying;
    if (tried > 0 && !fast) rest = pause, pause = std::min(pause * 2, 9600);  // given up, for whatever reason: the picture was soft for nothing
    tried = trying ? tried + 1 : 0;
    since += each == 1;
    if (each == 1 && ++held > 3600) held = 0, pause = 600;
    R.least = fast ? low : .55f;  // softer than that a sharp picture on every other beat is the better one
    R.budget = std::min(13.5f, P * (fast ? each == 1 ? .90f : .86f : hz > 90 ? 1.62f : .82f));
  }
  // Seconds to hold a finished picture back so that it goes out on the right beat. Whether handing it over waits for the screen differs from system to system:
  // if it does, flip tells where the beat is, and if not, an even distance to the last one has to do; the hair less lets a delay that crept in wear off.
  double wait(double t) {
    double e = (each > 1 || loose) && flip > 0 ? std::max(flip + (each - .45) / hz, due + (each - .002) / hz) : t;
    if (e < t || e - t > .1) e = t;
    due = e;
    return e - t;
  }
  // The picture was handed over from a to b. For a window that nobody sees, and on some systems always, the program is not held up then: it would draw hundreds
  // a second and empty the battery. Half a second of that and the clock keeps the beat, until the screen does again.
  void shown(double a, double b) {
    if (loose) {
      slip = b - a > .0015 ? slip + 1 : 0;
      if (slip > 10) {
        loose = false;
        slip = 0;
      }
    } else {
      slip = b - flip < .7 / hz ? slip + 1 : std::max(0, slip - 1);
      if (slip > 30) {
        loose = true;
        slip = 0;
      }
    }
    flip = b;
  }
};
