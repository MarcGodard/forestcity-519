// ============================================================================
//  23. FRONT END
//      The title over a flight through the city, the pause menu with its
//      pages, the options and the count of what the player has been up to.
//      Keyboard, mouse and controller.
// ============================================================================

struct Tally {  // since the game was started
  double way[4] = {};
  int stolen = 0, crashes = 0, wrecks = 0, busts = 0, wipes = 0;
  int cruisers = 0, armour = 0, birds = 0, army = 0, wave = 0;  // of the wrecks: police cars, tanks and LAVs, helicopters; armies beaten; wave: how many of this chase are counted
  bool shot = false;            // the helicopter that is falling is counted
  float air = 0, top = 0;
  long earned = 0, cashWas = 40;
  double secs = 0;
  float airT = 0;
  vec3 last, takeoff;
  int jumper = -1;
  uint32_t jumpGen = 0;
  bool seeded = false;
  float hitT = 9;
  int takenVeh = -1;
  uint32_t takenGen = 0;  // way: metres on foot, on the board, at the wheel, on two wheels
  void step(float dt) {
    secs += dt;
    hitT += dt;
    float d = len(flat(hero.p - last));
    if (seeded && d < 3) way[hero.mode == PM_BOARD ? 1 : hero.mode == PM_CAR ? 2 : hero.mode == PM_BIKE ? 3 : 0] += d;
    if (stamps.live && seeded && d < 3 && (hero.mode == PM_RIDE || hero.mode == PM_SWIM)) stamps.book.offFoot += d;
    last = hero.p;
    seeded = true;
    if (hero.cash > cashWas) earned += hero.cash - cashWas;
    cashWas = hero.cash;
    if (hero.riding()) top = std::max(top, len(hero.v) * 2.237f);
    for (auto &e : gEvents.last) {
      if (e.type == EV_ENTER && e.by == 0 && e.who >= 0 && (e.who != takenVeh || cars.v[e.who].gen != takenGen)) {
        stolen++;
        takenVeh = e.who;
        takenGen = cars.v[e.who].gen;
      }
      if (e.type == EV_CRASH && hero.riding() && e.who == hero.veh && e.mag > 4 && hitT > .8f) {
        crashes++;
        hitT = 0;
      }
      if (e.type == EV_WRECKED && e.by == 0 && e.who >= 0 && !cars.v[e.who].guest) {  // a friend's is whole again on his own computer
        const Vehicle &c = cars.v[e.who];
        wrecks++, cruisers += ofPolice(c.kind, c.col), armour += armoured(c.kind);
      }
      if (e.type == EV_WASTED) wipes++;
      if (e.type == EV_BUSTED) busts++;
    }
    if (police.heli.down && !shot) wrecks++, birds++;  // nobody but him shoots at it
    shot = police.heli.down;
    army += std::max(0, ::army.waves - wave);
    wave = ::army.waves;
    bool up = false;
    if (hero.mode == PM_BOARD)
      up = sk8.st == SK_AIR;
    else if (hero.riding() && hero.veh >= 0) {
      const Vehicle &c = cars.v[hero.veh];
      up = !(c.contact[0] || c.contact[1] || c.contact[2] || c.contact[3]) && len(c.v) > 3 && !flies(c.kind);
    }
    // Only a continuous jump and a landing on the same wheels count for distance.
    const uint32_t gen = hero.riding() && hero.veh >= 0 ? cars.v[hero.veh].gen : 0;
    if (!stamps.live || hero.dead || hero.busted || d >= 3 || jumper != hero.mode || gen != jumpGen) jumper = -1;
    if (up && airT == 0 && stamps.live) takeoff = hero.p, jumper = hero.mode, jumpGen = gen;
    if (!up && jumper >= 0) {
      if (airT > .35f && (hero.mode == PM_BOARD ? sk8.st != SK_BAIL : gen && cars.v[hero.veh].up().y > .5f))
        stamps.book.longest = std::max(stamps.book.longest, len(flat(hero.p - takeoff)));
      jumper = -1;
    }
    if (up) {
      airT += dt;
      if (airT > .35f) air = std::max(air, airT);
    } else
      airT = 0;
  }
};

struct Front {
  enum Page { HOME, KEYS, OPTIONS, STATS, CHART, ONLINE, CLIPS, UPDATE, PERSON, WHEEL, BANK, GAMES, PHONE, THINGS, CUSTOM, TALES, ASK, SENT, WRONG, VIEWS, QUITTING } page = HOME;
  int sel = 0, opt = 0, tab = GU_FOOT;
  bool above = false;  // sel counts the row of a new version, which comes on top while he is choosing: see onTop()
  float t = 0, pageT = 0;
  bool travel = false;  // to cities().at
  bool renew = false;   // closes to put in the new version
  bool quit = false, title = true, direct = false;  // direct pages return to play
  Tally tally;
  bool shake = true, invert = false;
  int sharp = 0;  // the option "Picture": 0 smooth, 1 sharp, 2 fast
  bool whole = false, turn = false;  // the window fills the screen, without a frame; it is to change that
  int gain = 2, sky = 0, startDay = 0;
  float startHour = 17.1f;  // options
  bool hourHis = false, dayHis = false;  // he has set those himself on the title: they hold for whatever he starts
  int play = -1;            // the place of the game to be loaded, by Game::menu
  bool fresh = false;       // a new one there
  int ask = 0, going = 0;   // questions of the page MULTIPLAYER: 1 which game comes along, 2 and 3 whether he means to start over. going: the world he has chosen
  vec2 mouse{-1, -1};
  bool moved = false, press = false, click = false, right = false;  // right: the other button has gone down
  bool later = false;  // whether the game may tell of speed and crashes he will say another time
  bool met = false;  // has been offered a character of his own
  int settle = 0;  // the map asks where he wants to live. 1: before he starts, 2: in the middle of a game
  float wheel = 0;  // from the window, in canvas units
  float rolled = 0, rollT = 0;
  // A trackpad sends many small pieces, a wheel whole notches: one step for each notch's worth, and not more than twenty in a second.
  int notch(float v, float dt) {
    rollT -= dt;
    if (v * rolled < 0 || (!v && rollT < -.3f)) rolled = 0;
    rolled += v;
    if (fabsf(rolled) < 1 || rollT > 0) return 0;
    const int s = rolled > 0 ? 1 : -1;
    rolled = 0, rollT = .05f;
    return s;
  }
  static std::string upper(std::string s) {
    for (char &c : s) c = (char)toupper((unsigned char)c);
    return s;
  }
  static float gainOf(int i) {
    static const float g[] = {.5f, .75f, 1, 1.4f, 2};
    return g[i];
  }
  void tick_(float p = 1.6f) { snd.play(SX_CLICK, .30f, 0, p); }
  void point(float x, float y) {
    x = views.across(x);
    vec2 q{x * ink.H * ink.pw / std::max(1, ink.ph), y * ink.H};
    if (len(q - mouse) > .3f) {
      if (mouse.x >= 0) pads.mouse(len(q - mouse));
      mouse = q;
      moved = true;
    }
  }  // x and y as shares of the picture

  // ---- a flight over the city ----
  struct Leg {
    vec3 e0, e1, a0, a1;
    float fov, hour, len;
  };
  int leg = -1;
  float legT = 0, fadeOut = 1;
  vec3 focus = startAt();
  static const std::vector<Leg> &legs() {
    if (gTown.on) {  // low over the first districts of the pack, each from the side the light is good
      static const std::vector<Leg> T = [] {
        std::vector<Leg> t;
        if (gTown.file == "london-on") {  // downtown alone, heights above the ground there. All five were flown: no tower and no crane in the way
          t = {{{-900, 45, 330}, {-640, 55, 240}, {-200, 40, 60}, {0, 45, 0}, .95f, 0, 13},          // the towers over the Forks
               {{420, 120, 420}, {100, 140, 520}, {0, 40, 0}, {0, 40, -40}, .95f, 0, 13},            // all of the core from the south
               {{650, 26, -230}, {330, 36, -115}, {0, 30, 0}, {-350, 30, 120}, .95f, 0, 12},         // down Dundas, past the armouries
               {{-260, 55, -760}, {-60, 65, -640}, {-20, 20, -400}, {60, 40, -100}, .95f, 0, 13},    // Richmond Row and Victoria Park
               {{200, 30, 600}, {90, 40, 260}, {0, 30, 0}, {-120, 40, -340}, .95f, 0, 12}};          // over the tracks and up Richmond
          for (Leg &l : t)
            for (vec3 *q : {&l.e0, &l.e1, &l.a0, &l.a1}) q->y += gTown.lift(q->x, q->z);
          return t;
        }
        const size_t n = std::min<size_t>(5, gTown.district.size());
        for (size_t i = 0; i < n; i++) {
          const vec2 c = gTown.district[i].p;
          const float a = .8f + i * 1.9f;
          const vec3 m{c.x, 0, c.y}, d{cosf(a), 0, sinf(a)}, s{-d.z, 0, d.x};
          t.push_back({m - d * 260.f + s * 90.f + vec3{0, 58, 0}, m - d * 70.f - s * 60.f + vec3{0, 74, 0}, m + d * 60.f + vec3{0, 12, 0}, m + d * 240.f + vec3{0, 26, 0}, .95f, i & 1 ? 18.3f : 17.4f, 13});
        }
        return t;
      }();
      if (!T.empty()) return T;
    }
    static const std::vector<Leg> L = {
        {{-812, 21, 420}, {-742, 33, -150}, {-330, 74, 90}, {-140, 92, -420}, .92f, 18.75f, 13},  // up the Hudson, past the ship and the piers
        {{bwayX(330) + 6, 9, 372}, {bwayX(60), 26, 96}, {bwayX(60) - 2, 32, 60}, {bwayX(-160) - 8, 34, -170}, 1.05f, 21.3f, 12},  // Times Square after dark
        {{-452, 60, -694}, {-905, 80, -728}, {-900, 58, -775}, {-1500, 72, -772}, .95f, 18.95f, 13},                              // the bridge, into the sunset
        {{505, 74, -1290}, {600, 112, -960}, {620, 66, -700}, {700, 84, 100}, .90f, 18.4f, 12},  // the park and the wall of towers behind it
        {{1120, 34, 384}, {700, 11, 381}, {500, 26, 380}, {-300, 34, 376}, .82f, 18.9f, 12}};    // 42nd Street, straight into the sun
    return L;
  }
  // Called once per frame on the title. Cuts happen in the dark, where a moment's wait for the new surroundings does not show.
  View fly(float dt) {
    const auto &L = legs();
    // A page can stay open for minutes. Keep the view that was behind its button.
    if (page == HOME || legT < .67f) legT += dt;
    // If the page opened during a fade, bring the same shot back up.
    if (leg >= 0) fadeOut = sat(fadeOut + (page == HOME && legT > L[leg].len - .56f ? -1.8f : 1.8f) * dt);
    if (leg < 0 || fadeOut <= 0) {
      leg = (leg + 1) % (int)L.size();
      legT = 0, fadeOut = 1;
      const Leg &l = L[leg];
      focus = {(l.e0.x + l.a0.x) * .5f, 0, (l.e0.z + l.a0.z) * .5f};
      gEnv.hour = gTown.on ? startHour : l.hour;
      W.stream(focus, {0, 0, 0}, true);
    }
    const Leg &l = L[leg];
    float u = sat(legT / l.len), w = u + .06f * sinf(u * TAU);
    View v;
    v.eye = lerp(l.e0, l.e1, w);
    v.at = lerp(l.a0, l.a1, w) + vec3{0, 1.2f * sinf(legT * .5f), 0};
    v.fov = l.fov;
    v.roll = .012f * sinf(legT * .37f);
    v.fade = sat(legT * 1.5f) * fadeOut;
    vec3 d = norm(flat(v.at - v.eye));
    focus = flat(v.eye) + d * std::min(70.f, len(flat(v.at - v.eye)) * .5f);
    gEnv.hour = gTown.on ? startHour : l.hour;
    return v;
  }
  void leave() {
    update.cancel();
    title = hourHis = dayHis = false;
    leg = -1;
    gEnv.hour = startHour;
    gEnv.day = startDay;
    W.stream(hero.p, {0, 0, 0}, true);
    hud.t = hud.playT = 0;
    hud.guideWas = -1;
  }  // from the title into the game

  // The hour and date a game goes on with. New York lives in 2002.
  static int dayOf(const SaveData &d) { return d.day > 0 && (d.day > Env::dayOf(2010, 1, 1)) == gTown.on ? d.day : first(); }
  void sun(const SaveData &d) {
    if (!hourHis) startHour = d.hour;
    if (!dayHis) startDay = dayOf(d);
  }

  // ---- what the options do ----
  void apply(float dt) {
    t += dt;
    static const char *const tell = getenv("GRIDLOCK_SEASON");  // 0 .. 3, for pictures
    if (!startDay) {
      startDay = first();
      if (gTown.on && !hourHis) startHour = std::min(startHour, Env::daylight(startDay).y - 1.5f);  // a first look by daylight, in December too
    }
    if (static bool once = tell; once) once = false, startDay = gEnv.day = dayIn(atoi(tell) & 3);
    if (!gEnv.day) gEnv.day = startDay;
    gEnv.real = gTown.on;
    speed.sharp = sharp == 1, speed.slow.set = sharp;
    report.step(dt, title);
    if (title && page == HOME && !later && report.asks()) go(ASK), opt = -1;  // neither answer is suggested
    if (title) gEnv.day = startDay, update.title();
    if (title && update.phase == Update::SET) quit = renew = true;
    onTop();
    gEnv.season = Env::seasonOf(gEnv.day);
    const bool rosy = !title && gear.on(Gear::ROSE);
    weather.step(dt, sky, rosy, title || tally.secs < 1800);
    gEnv.pink = damp(gEnv.pink, rosy && !indoorsAt(Missions::game_head()) ? 1.f : 0.f, 2, dt);  // where he stands, not the camera, which dips under awnings; and never at a stroke
    shopping.weather();
  }
  // New York starts in the October it was built for, a town today; from there the days pass.
  static int today() {
    static const int day = [] {
      const time_t now = time(nullptr);
      const tm *q = localtime(&now);
      return Env::dayOf(q->tm_year + 1900, q->tm_mon + 1, q->tm_mday);
    }();
    return gTown.on ? day : Env::dayOf(2002, 10, 12);
  }
  static int first() { return gTown.on ? dayIn(Env::SUMMER) : today(); }  // of a new game: a first look in summer, whatever it is like outside
  static int dayIn(int season) {  // the middle of it, but autumn from the days of the fair on (kit_fair.inc), or today when that is in it
    static const int at[][2] = {{4, 28}, {7, 15}, {9, 17}, {1, 20}};
    int y, m, d;
    Env::dateOf(today(), y, m, d);
    return Env::seasonOf(today()) == season ? today() : Env::dayOf(y, at[season][0], at[season][1]);
  }
  int &date() { return title ? startDay : gEnv.day; }
  int dateNow() const { return title ? startDay : gEnv.day; }
  static float dusk() { return std::min(0.f, gEnv.late()) * .55f; }  // the golden hour comes sooner in winter
  int dayPart(float h) const {
    h = fmodf(h + 24, 24.f);
    if (gTown.on) {
      const vec2 l = Env::daylight(dateNow());
      return h < l.x - 1.2f ? 6 : h < l.x + 1.3f ? 0 : h < 11 ? 1 : h < 14 ? 2 : h < l.y - 1.6f ? 3 : h < l.y + .6f ? 4 : h < 23.4f ? 5 : 6;
    }
    const float d = dusk();
    return h < 5 ? 6 : h < 7.5f - d ? 0 : h < 11 ? 1 : h < 14 ? 2 : h < 17.6f + d ? 3 : h < 19.6f + d ? 4 : h < 23 ? 5 : 6;
  }
  bool sound = false;  // the page OPTIONS shows those of the sound
  const std::vector<int> &optRows() const {  // which options, from above
    static const std::vector<int> all{19, 9, 20, 21, 1, 2, 3, 11, 12, 7, 8, 13, 6, 4, 5, 10, 14, 15}, loud{16, 17, 18, 0};
    return sound ? loud : all;
  }
  int optTop = 0;
  void backToOptions(int id) {
    go(OPTIONS);
    const auto &rows = optRows();
    opt = (int)(std::find(rows.begin(), rows.end(), id) - rows.begin());
    tick_(1.3f);
  }
  static bool subpage(int id) { return id == 19 || id == 21 || id == 12 || id == 15; }
  static bool locked(int id) {
    return (gEnv.live && id >= 4 && id <= 6) || (id == 10 && !update.able()) || (id == 14 && !report.able());
  }
  void option(int i, int d) {
    float H[] = {6.2f - dusk() * 1.2f, 9.2f, 12.5f, 16 + dusk() * .5f, 18.4f + dusk(), 21.3f, .5f};
    if (gTown.on) {
      const vec2 l = Env::daylight(dateNow());
      H[0] = l.x + .2f, H[1] = std::max(9.2f, l.x + 1.4f), H[3] = std::min(16.f, l.y - 2.4f), H[4] = l.y - .8f, H[5] = std::max(21.3f, l.y + 1.6f);
    }
    if (!d) d = 1;
    if (locked(i)) return;
    tick_(d > 0 ? 1.8f : 1.5f);
    switch (i) {
      case 0:
        snd.music = !snd.music;
        break;
      case 1:
        shake = !shake;
        break;
      case 2:
        invert = !invert;
        break;
      case 3:
        gain = (gain + d + 5) % 5;
        break;
      case 4: {
        float &h = title ? startHour : gEnv.hour;
        h = H[(dayPart(h) + d + 7) % 7];
        hourHis |= title;
      } break;
      case 5:
        sky = (sky + d + 4) % 4;
        break;
      case 6:
        date() = dayIn((Env::seasonOf(date()) + d + 4) % 4);
        dayHis |= title;
        break;
      case 7:
        sim.on = !sim.on;
        break;
      case 8:
        sim.manual = !sim.manual;
        break;
      case 9:
        sharp = (sharp + (d < 0 ? 1 : 2)) % 3;
        break;
      case 10:
        update.ask = !update.ask;
        break;
      case 11:
        rims.shake = !rims.shake, rims.save();
        break;
      case 12:
        go(WHEEL);
        break;
      case 13:
        Gps::on = !Gps::on;
        break;
      case 14:
        report.choose(!report.telling());
        break;
      case 15:
        go(SENT);
        break;
      case 16:
      case 17:
      case 18:
        snd.vol[i - 16] = std::max(0, std::min(snd.vol[i - 16] + d, 10));
        break;
      case 19:
        sound = true, opt = 0;
        break;
      case 20:
        turn = true;
        break;
      case 21:
        go(VIEWS);
        break;
    }
  }
  static const int OPT_N = 22;
  std::string optValue(int i) const {
    static const char *D[] = {"DAWN", "MORNING", "NOON", "AFTERNOON", "GOLDEN HOUR", "NIGHT", "MIDNIGHT"}, *S[] = {"AS IT COMES", "CLEAR", "RAIN", "FOG"},
                      *Y[] = {"SPRING", "SUMMER", "AUTUMN", "WINTER"}, *G[] = {"SLOW", "EASY", "NORMAL", "QUICK", "FAST"};
    return i == 0   ? snd.music ? "ON" : "OFF"
           : i == 1 ? shake ? "ON" : "OFF"
           : i == 2 ? invert ? "ON" : "OFF"
           : i == 5 && gEnv.live ? "THE SAME FOR ALL"
           : i == 3 ? G[gain]
           : i == 4 ? D[dayPart(title ? startHour : gEnv.hour)]
           : i == 6 ? std::string(Y[Env::seasonOf(dateNow())]) + ", " + Env::date(dateNow(), false)
           : i == 7 ? sim.on ? "REALISTIC" : "ARCADE"
           : i == 11 ? rims.shake ? "ON" : "OFF"
           : i == 15 || i == 19 ? "OPEN"
           : i == 20 ? whole ? "ON" : "OFF"
           : i == 21 ? views.vr && views.three ? "BOTH ON" : views.vr ? "HEADSET ON" : views.three ? "THREE SCREENS" : "OPEN"
           : i >= 16 ? snd.vol[i - 16] ? fmt("%d %%", snd.vol[i - 16] * 10) : "OFF"
           : i == 14 ? !report.able() ? "NOT IN THIS BUILD" : report.telling() ? "ON" : "OFF"
           : i == 13 ? Gps::on ? "ON" : "OFF"
           : i == 12 ? rims.cur ? "OPEN" : rims.n ? "SET UP" : "NONE FOUND"
           : i == 10 ? !update.able() ? "NOT IN THIS BUILD" : update.ask ? "ON" : "OFF"
           : i == 9 ? sharp == 1 ? "SHARP" : sharp ? "FAST, SOFTER" : "SMOOTH"
           : i == 8 ? sim.manual ? "MANUAL" : "AUTOMATIC"
           : sky == 2 && gEnv.white > .5f ? "SNOW"
                    : S[sky];
  }

  // ---- handling. Returns what the game should do ----
  enum Act { NOTHING, RESUME };
  std::vector<std::pair<const char *, int>> items() const {
    if (!title) {
      std::vector<std::pair<const char *, int>> o{{"RESUME", 0}, {"MAP", 1}, {"MULTIPLAYER", 11}, {"CLIPS", 12}, {"CHARACTER", 14}, {"GEAR", 16}, {"CONTROLS", 2},
              {"STATS", 3},  {"OPTIONS", 4}, {"QUIT", 5}};
      if (Stories::here()) o.insert(o.begin() + 2, {"STORIES", 17});
      if (!saves.away) o.insert(o.begin() + 2, {"SAVED GAMES", 15});
      if (report.able()) o.insert(o.end() - 1, {"REPORT A PROBLEM", 18});
      return o;
    }
    std::vector<std::pair<const char *, int>> o{{"SEASON", 9}, {"TIME OF DAY", 10}, {"CONTROLS", 2}, {"OPTIONS", 4}, {"QUIT", 5}};
    if (cities().file.size() > 1) o.insert(o.begin(), {"CITY", 8});
    o.insert(o.begin(), {"MULTIPLAYER", 11});
    if (saves.newest() >= 0)
      o.insert(o.begin(), {{"CONTINUE", 6}, {"NEW GAME", 7}, {"SAVED GAMES", 15}});
    else
      o.insert(o.begin(), {"PLAY", 7});
    if (above) o.insert(o.begin(), {"UPDATE", 13});
    return o;
  }
  // It comes while he is choosing: what he had chosen stays chosen. Its place at the title is always kept free, so nothing moves under his hand.
  void onTop() {
    if (const bool now = title && update.offer(); now != above) above = now, sel = std::max(0, sel + (now ? 1 : -1));
  }
  // Every pack in cities/, and New York for whoever started there: it is kept for later work and only opens by name (see chooseCity). Another city means another world: the program starts itself anew with it.
  struct Cities {
    std::vector<std::string> file, name;
    int at = 0, now = 0;
    Cities() {
      if (!gTown.on) file = {""}, name = {"New York"};
      for (auto &f : Town::list()) {
        const std::string t = Town::title(Town::folder() + "/" + f + ".city");
        if (t.empty()) continue;
        if (gTown.on && f == gTown.file) now = at = (int)file.size();
        file.push_back(f);
        name.push_back(t);
      }
    }
  };
  static Cities &cities() {
    static Cities c;
    return c;
  }
  // The small print beside an entry of the column.
  std::string note(int id) const {
    if (id == 8) return cities().name[cities().at];
    if (id == 11 && net.on()) return net.world + fmt(",  %d here", (int)net.guest.size() + 1);
    if (id == 13) return update.brief();
    if (id == 16) return cards.have && Cards::here() ? fmt("%d of %d cards", cards.count(), Cards::N) : "";
    if (id == 9 || id == 10) return optValue(id == 9 ? 6 : 4);
    if (id == 6) return Saves::line(saves.held);
    if (id == 15 && title) {
      int n = 0;
      for (auto &q : saves.place) n += q.has;
      return !saves.news.empty() ? "See the game of the older version" : fmt("%d of %d slots used", n, Saves::PLACES);
    }
    return "";
  }
  static const char *leaving() {
    if (saves.lost) return "This computer cannot save your game. You may lose progress.";
    if (saves.pending(saves.slot)) return "Your new game has not been saved. You will lose it.";
    if (missions.cur == Missions::GIG) return "This trip ends here. Your money and stars are saved.";
    if (missions.cur == Missions::STORY) return "This chapter starts over next time.";
    if (missions.cur >= 0) return "This job starts over next time.";
    return saves.away ? "Your online game stays in your account." : "Next time you start at home with all your things.";
  }
  void go(Page p) {
    if (page == CLIPS) clipPage.close();
    if (page == WHEEL) wheelPage.close();
    if (page == BANK) bank.close();
    if (page == PHONE) friends.close();
    if (page == GAMES) gamesPage.close();
    press = false;  // A release belongs to the page where the press began.
    ask = 0;
    if (p == OPTIONS && page == HOME) optTop = 0;
    if (p == ONLINE && page != PHONE) lobbyTop = 0;
    if (p == UPDATE) updatePage = Update::NONE;
    if (p == WHEEL) wheelPage.open();
    if (p == CLIPS) clipPage.open();
    if (p == PHONE) friends.open(), parentContact = {-1}, contactTop = older = 0, history = false;
    stories.sure = false;
    if (p == PERSON) personPage.open(), met = true;
    if (p == THINGS) thingsPage.open();
    if (p != ONLINE) account.close();
    else if (!net.token.empty()) net.call();
    page = p;
    pageT = 0;
    opt = firstRow = 0, sound = false;
    if (p == KEYS) tab = title ? GU_FOOT : hud.guide(hero.mode, hero.veh) % GU_N;
  }
  bool meet() {  // once, before the first steps of a new game
    if (met) return false;
    go(PERSON);
    personPage.open(true);
    return true;
  }
  void openGames(bool full = false) {
    go(GAMES);
    const int j = missions.cur;
    gamesPage.open(!title, full, title || j < 0 ? "" : j == Missions::GIG ? " The trip you are on ends." : " The job you are on starts over.");
  }
  void anew() {  // a new game alone: in a place that is free, or else he says which one goes
    saves.again();
    const int i = saves.vacant();
    if (i < 0) return openGames(true);
    play = i, fresh = true;
  }
  // ---- something is wrong here ----
  bool mayTell() const { return report.able() && page != WRONG && page != ASK && !trouble.want; }
  bool named() const { return page == ONLINE || page == PHONE || page == GAMES || page == CLIPS; }  // full of names, or of films with people in them
  void unnamed(std::vector<std::string> &o) const {
    const auto add = [&](const std::string &s) {
      if (s.size() > 1) o.push_back(s);
      for (size_t a = 0, b; a < s.size(); a = b + 1)  // over two lines a name comes in parts
        if (b = std::min(s.find(' ', a), s.size()); b - a > 2 && b - a < s.size()) o.push_back(s.substr(a, b - a));
    };
    for (auto &g : net.guest) add(g.second.name);
    for (auto *l : {&friends.card, &friends.gone, &friends.blocked})
      for (auto &c : *l) add(c.name);
    for (auto &h : friends.heard) add(h.name);
    add(net.me), add(friends.asks);
    if (o.empty()) o.push_back("\n");  // never empty: that would mean nothing is hidden
    std::stable_sort(o.begin(), o.end(), [](const std::string &a, const std::string &b) { return a.size() > b.size(); });
  }
  // Pages with a picture of their own, taken by a camera that is not his: a person who turns, a car on a stage.
  Pane portrait;
  bool preview() const { return page == GAMES || page == PERSON || page == THINGS || page == CUSTOM; }
  const char *pageName(bool pause) const {
    static const char *const N[] = {"pause", "controls", "options", "stats", "map", "multiplayer", "clips", "update", "character", "wheel", "bank", "saved games", "phone", "gear", "custom shop", "stories", "question", "what is sent", "problem", "vr and screens", "quit"};
    return pause && !trouble.street ? N[page] : "";
  }
  void openTrouble(bool play) {  // not go(): the page under it stays as it is
    trouble.play = play, trouble.page = page, trouble.live = true;
    account.live = gamesPage.typing = false;
    page = WRONG, pageT = 0;
  }
  void openPause() {
    title = above = false;
    direct = false;
    sel = 0;
    go(HOME);
    hud.help = false;
  }
  void openClips() {  // from the game, and back into it
    openPause();
    for (auto &q : items())
      if (q.second == 12) break;
      else sel++;
    go(CLIPS);
    direct = true;
  }
  void openBank(const std::string &name) {  // at its door
    openPause();
    go(BANK);
    bank.open(name);
    direct = true;
  }
  void openCustom() {  // in the bay of the custom shop
    openPause();
    go(CUSTOM);
    customShop.enter();
    direct = true;
  }
  void openThings() {
    openPause();
    go(THINGS);
    direct = true;
  }
  void openMap(bool fromGame) {
    hud.book[Hud::L_MAP].done = true;
    title = false;
    direct = fromGame;
    settle = 0;
    estate.aim = Homes::Aim();
    go(CHART);
    chart.open(hero.p);
    mouse = {-1, -1};
  }
  int over() const { return Menu::hit(mouse); }
  static bool adjustable(int id) { return id == 8 || id == 9 || id == 10; }
  Act steer(Input &in, float dt) {
    pageT += dt;
    const bool mv = moved, rc = right;
    bool ck = click;
    const float roll = wheel;  // for zooming
    const int wh = notch(roll, dt);
    moved = click = right = false;
    wheel = 0;
    bool ok = in.hit[K_OK] || (in.hit[K_OLLIE] && page != CHART) || in.hit[K_ACT] * (page != CHART),
         esc = in.hit[K_PAUSE] || (page != HOME && page != CHART && in.hit[K_HELP]);
    int dy = in.hit[K_DOWN] - in.hit[K_UP], dx = in.hit[K_RIGHT] - in.hit[K_LEFT];
    Act act = NOTHING;
    if (in.hit[K_MUSIC]) option(0, 1);
    int at = over();
    if (page == PHONE && history && (wh || (ck && (at == 97 || at == 98)))) {
      older += (wh ? wh > 0 : at == 97) ? 3 : -3;
      return NOTHING;
    }
    if (page == CUSTOM && customShop.turning) ck = false;
    if (ck && (at == 97 || at == 98)) dy = Menu::scroll[at - 97], ck = false;
    const bool zoomCar = page == CUSTOM && (at < 0 || at == 500);
    const bool writes = gamesPage.typing || (page == PHONE && friends.writing());  // the wheel must not end what he types
    if (wh && !zoomCar && !writes && (page == HOME || page == OPTIONS || page == VIEWS || page == WHEEL || page == ONLINE || page == PHONE || page == QUITTING || page == ASK || page == TALES || page == BANK || page == CLIPS || preview())) dy = wh > 0 ? -1 : 1;
    if (page == CHART) {
      if (press && !chart.held) chart.pressed = at;
      if (chart.held && (chart.moved || chart.pressed != at)) ck = false;
      if (ck && at >= 0) chart.held = chart.drag = false;
      if (esc || in.hit[K_METHOD] || in.hit[K_HELP] || (ck && at == 99)) {
        tick_(1.3f);
        if (chart.armed) return chart.armed = false, NOTHING;
        if (chart.pick) return chart.centre(), NOTHING;
        if (busPage.on && busPage.asked) return busPage.select(310), NOTHING;
        const int was = settle;
        if (settle) settle = 0, estate.asked = true;
        if (was == 1 && meet()) return NOTHING;
        if (direct) return RESUME;
        go(HOME);
        return NOTHING;
      }
      const bool jump = Beam::keys(in) || (chart.leaps && ((in.pad && in.hit[K_HARD]) || (ck && at == 101)));
      if (jump && gTown.on && !title && !settle) {
        if (const char *no = chart.armed ? nullptr : Beam::why()) chart.flash = no, chart.flashT = 0, snd.play(SX_CLICK, .6f, 0, .7f);
        else {
          if (busPage.on) busPage.toggle();
          chart.armed = !chart.armed;
          tick_(chart.armed ? 1.7f : 1.1f);
        }
        return chart.centre(), NOTHING;
      }
      if (in.hit[K_RESET] || (ck && at == 100)) {
        chart.look = {hero.p.x, hero.p.z};
        chart.flies = false;
        return chart.centre(), NOTHING;
      }
      if (in.hit[K_T] && transit.on && !settle) return chart.armed = false, busPage.toggle(), chart.centre(), tick_(), NOTHING;
      vec2 m = in.pad ? vec2{in.lx, -in.ly} : vec2{in.across(), -in.along()};
      const float zoom = in.down[K_ACT] - in.down[K_Q];
      if (mv || ck || press || rc) chart.pick = 0;
      else if (in.pad || (!chart.pick && len(m) > 0)) {
        if (!in.pad || len(m) > 0 || zoom) chart.centre();
        else chart.cur = {ink.W * .5f, ink.H * .5f};
      }
      if (busPage.on && ((!in.pad && in.hit[K_HARD]) || (in.pad && dx < 0 && chart.pick < 300)))
        chart.pick = chart.pick >= 300 ? 0 : busPage.choose(0, 0, 0), tick_();
      else if (chart.pick >= 300 && (dx || dy)) chart.pick = busPage.choose(chart.pick, dx, dy), tick_();
      else if (in.hit[K_ENTER] || (in.pad && dx > 0)) {
        if (chart.pick) chart.centre();
        else chart.next(1);
        tick_();
      } else if ((in.pad || chart.pick) && dy) chart.next(dy), tick_();
      if (chart.pick) m = {0, 0};
      ok |= in.hit[K_OLLIE];
      const int target = ck ? at : ok ? chart.pick ? chart.pick : Menu::hit(chart.cur) : -1;
      if (target >= 200) {
        if (target >= 300 && busPage.on) busPage.select(target);
        else if (target == 200 + Chart::LINES) chart.armed = false, busPage.toggle();
        else if (target < 300 && Chart::can(target - 200)) {
          const int icon = target - 200;
          const long bit = 1L << icon;
          if (chart.hidden(icon)) chart.off &= ~bit, chart.quiet &= ~bit;
          else chart.off |= bit, chart.quiet |= bit;
        }
        tick_();
      }
      int s = chart.steer(dt, m, zoom, roll, mouse, mv || ((ck || rc || press) && mouse.x >= 0), press, ck && target < 0, ok && target < 0);
      if (chart.beamed) {
        chart.beamed = false;
        if (!Beam::why()) return beam.begin(chart.beamTo), RESUME;
      }
      if (s) snd.play(SX_CLICK, .5f, 0, s == 1 ? 1.2f : .8f);
      if (chart.covered() || busPage.on || chart.armed) estate.aim = {};
      else estate.point(chart.view().back(chart.cur), chart.mag);
      if (gTown.on && !chart.covered() && !busPage.on && !chart.armed && (in.hit[K_HORN] || (rc && settle))) {
        const bool done = estate.move(chart.flash);
        chart.flashT = 0;
        if (!done) snd.play(SX_CLICK, .6f, 0, .7f);
        if (done && settle) {
          const int was = settle;
          if (settle == 1) estate.wake();
          settle = 0;
          return was == 1 && meet() ? NOTHING : RESUME;
        }
      }
      return NOTHING;
    }
    if (page == HOME) {
      auto it = items();
      int n = (int)it.size();
      // An offer can arrive between drawing the button and releasing the mouse.
      if (at >= 0) {
        const int id = at;
        at = -1;
        for (int i = 0; i < n; i++) if (it[i].second == id) at = i;
      }
      // A click on the end arrows is the same as A/D, even before a hover event.
      if (ck && at >= 0 && at < n && adjustable(it[at].second)) {
        const float u = mouse.x - stepLeft();
        if ((u >= 0 && u < 34) || u >= stepWidth() - 34) {
          sel = at;
          ck = false;
          dx = u < 34 ? -1 : 1;
        }
      }
      if (dx && it[std::min(sel, n - 1)].second == 8) {
        Cities &c = cities();
        c.at = (c.at + dx + (int)c.file.size()) % (int)c.file.size();
        tick_();
      }
      if (const int k = it[std::min(sel, n - 1)].second; dx && (k == 9 || k == 10)) option(k == 9 ? 6 : 4, dx);
      if (dy) sel = (sel + dy + n) % n, tick_();
      if (mv && !dy && at >= 0 && at < n && at != sel) sel = at, tick_();
      sel = std::min(sel, n - 1);
      if (ck && at >= 0 && at < n) sel = at, ok = true;
      if (esc && !title) return RESUME;
      if (ok) {
        in.down[K_OLLIE] = false;
        snd.play(SX_TAPE, .35f, 0, 1.5f);
        switch (it[sel].second) {
          case 0:
            act = RESUME;
            break;
          case 18:
            trouble.want = trouble.street = true;
            break;
          case 15:
            openGames();
            break;
          case 17:
            go(TALES);
            break;
          case 14:
            go(PERSON);
            break;
          case 16:
            go(THINGS);
            break;
          case 1:
            openMap(false);
            break;
          case 2:
            go(KEYS);
            break;
          case 3:
            go(STATS);
            break;
          case 4:
            go(OPTIONS);
            break;
          case 12:
            go(CLIPS);
            break;
          case 11:
            go(ONLINE);
            break;
          case 13:
            go(UPDATE);
            break;
          case 8:
            if (Cities &c = cities(); c.at == c.now)
              c.at = (c.at + 1) % (int)c.file.size();
            else
              travel = true;
            break;
          case 9:
            option(6, 1);
            break;
          case 10:
            option(4, 1);
            break;
          case 6:
            saves.again(), play = saves.newest(), fresh = false;
            break;
          case 7:
            anew();
            break;
          case 5:
            if (title) quit = true;
            else go(QUITTING);
            break;
        }
      }
      return act;
    }
    if (page == THINGS && in.hit[K_HARD]) esc = true;
    if (page == ASK || page == QUITTING || (page == TALES && stories.sure) || (page == THINGS && thingsPage.sure)) {
      if (esc || (ck && at == 99)) {
        if (page == TALES) return stories.sure = false, opt = 0, tick_(1.3f), NOTHING;
        if (page == THINGS) return thingsPage.sure = opt = 0, tick_(1.3f), NOTHING;
        if (page == ASK) later = true;
        return go(HOME), tick_(1.3f), NOTHING;
      }
      if (dy || dx) opt = opt < 0 ? dy + dx < 0 : opt ^ 1, tick_();
      if (mv && at >= 300 && at < 302) opt = at - 300;
      if (ck && at >= 300 && at < 302) opt = at - 300, ok = true;
      in.down[K_OLLIE] = false;
      if (ok && opt >= 0) {
        if (page == TALES) {
          if (opt && stories.steer(0, true, false, -1, -1)) return go(HOME), RESUME;
          return stories.sure = false, opt = 0, tick_(1.3f), NOTHING;
        }
        if (page == THINGS) {
          if (opt) thingsPage.act(thingsPage.sure, true);
          return thingsPage.sure = opt = 0, tick_(1.3f), NOTHING;
        }
        if (page == ASK) report.choose(opt == 0);
        else quit = opt == 1;
        go(HOME), tick_(1.8f);
      }
      return NOTHING;
    }
    if (page == WRONG) {
      in.down[K_OLLIE] = false;
      if (!trouble.steer(dx, dy, in.hit[K_OK], in.hit[K_PAUSE] || (ck && at == 99), ck && at >= 400 ? at - 400 : -1, mv && at >= 400 ? at - 400 : -1)) return NOTHING;
      page = (Page)trouble.page, pageT = 0, trouble.live = false;
      gamesPage.typing = page == GAMES && gamesPage.mode == GamesPage::TYPE;
      account.live = page == ONLINE;
      return trouble.play ? RESUME : NOTHING;
    }
    if (page == SENT) {
      if (dx || dy || wh) crashTab = !crashTab, tick_();
      if (ck && (at == 101 || at == 102)) crashTab = at == 102, tick_();
      if (ok || esc || (ck && at == 99)) backToOptions(15);
      return NOTHING;
    }
    if (page == PERSON) {
      const int tab = in.hit[K_T] - in.hit[K_Q];
      if (tab) dx = dy = 0, personPage.turn(tab), tick_();
      if (in.pad) personPage.yaw += in.mx * .0035f;
      else personPage.yaw += (in.down[K_SHOVE] - in.down[K_KICK]) * dt * 2.25f;
      if (!personPage.steer(dx, dy, ok, esc, ck, mv, press, mouse, at, dt)) return NOTHING;
      tick_(1.3f);
      in.down[K_OLLIE] = false;
      if (saves.on && saves.ours) saves.due = .5f;  // before that the older game on the disk stays, see Saves::quit()
      const bool out = personPage.first;
      go(HOME);
      return out ? RESUME : NOTHING;
    }
    if (page == CUSTOM) {
      const long had = hero.cash;
      const bool out = customShop.steer(in, dx, dy, ok, esc, ck, mv, press, mouse, at, zoomCar ? roll : 0, dt);
      tally.cashWas += hero.cash - had;
      if (!out) return NOTHING;
      tick_(1.3f);
      in.down[K_OLLIE] = false;
      go(HOME);
      return RESUME;
    }
    if (page == THINGS) {
      bool out = false;
      const int flip = (in.hit[K_T] - in.hit[K_Q]) * (in.pad ? 1 : -1);  // Q has always advanced the album
      if (thingsPage.steer(dx, dy, flip, ok, esc || (ck && at == 99), ck ? at - 400 : -1, mv && !dy ? at - 400 : -1, dt))
        go(HOME), tick_(1.3f), out = direct;
      in.down[K_OLLIE] = false;
      return out ? RESUME : NOTHING;
    }
    if (page == CLIPS) {
      const bool out = clipPage.steer(dx, dy, (float)(in.down[K_RIGHT] - in.down[K_LEFT]), ok, esc || (ck && at == 99), ck && at >= 400 ? at - 400 : -1, mv && at >= 400 ? at - 400 : -1, dt);
      if (out) go(HOME), tick_(1.3f);
      return out && direct ? RESUME : NOTHING;
    }
    if (page == TALES) {
      const bool back = esc || (ck && at == 99);
      in.down[K_OLLIE] = false;
      if (!stories.steer(dy, ok, back, ck ? at - 400 : -1, mv && !dy ? at - 400 : -1)) return NOTHING;
      go(HOME);
      if (back) tick_(1.3f);
      return direct || !back ? RESUME : NOTHING;
    }
    if (page == PHONE) {
      if (contactKeys(dx, dy, ok, esc, ck, mv, at)) {
        if (direct) return RESUME;
        go(ONLINE), backOnline(16), tick_(1.3f);
      }
      return NOTHING;
    }
    if (page == BANK) {
      const long had = hero.cash;
      if (ck && at == 400 + Bank::AMOUNT) dx = Menu::direction(at, mouse.x);
      const bool out = bank.steer(dx, dy, ok, esc || (ck && at == 99), ck ? at - 400 : -1, mv && !dy ? at - 400 : -1);
      tally.cashWas += hero.cash - had;  // his own money, not earned again
      if (out) go(HOME), tick_(1.3f);
      return out ? RESUME : NOTHING;
    }
    if (page == GAMES) {
      const int o = gamesPage.steer(dx, dy, ok, esc || (ck && at == 99), ck && at >= 400 ? at - 400 : -1, mv && at >= 400 ? at - 400 : -1);
      personPage.t += dt, personPage.yaw = wrapPi(personPage.yaw + dt * .35f);
      if (o == GamesPage::STAY) return NOTHING;
      tick_(1.3f);
      in.down[K_OLLIE] = false;
      if (o == GamesPage::GO && saves.runs(gamesPage.row) && !gamesPage.fresh) return go(HOME), RESUME;
      if (o == GamesPage::GO) play = gamesPage.row, fresh = gamesPage.fresh;
      if (title && saves.newest() < 0) sel = above;  // last save was deleted, only Play remains
      go(HOME);
      return NOTHING;
    }
    if (page == STATS && Cards::here()) {
      if (dx || dy) opt = !opt, tick_();
      if (wh) opt = wh < 0;
      if (ck && (at == 101 || at == 102)) opt = at - 101, tick_();
    }
    if (page == KEYS) {
      if (wh) dx = wh > 0 ? -1 : 1;
      if (dx) {
        tab = (tab + dx + GU_N) % GU_N;
        tick_();
      }
      if (ck && at >= 100 && at < 100 + GU_N) {
        tab = at - 100;
        tick_();
      }
    }
    auto pick = [&](const std::vector<Choice> &r) {
      const int n = (int)r.size();
      opt = std::min(opt, std::max(0, n - 1));
      if (dy && n) opt = (opt + dy % n + n) % n, tick_();
      if (mv && !dy && at >= 300 && at < 300 + n) opt = at - 300;
      const bool hit = ck && at >= 300 && at < 300 + n;
      if (hit) opt = at - 300;
      if (!n || (!hit && !ok)) return -1;
      tick_(1.8f);
      return r[opt].id;
    };
    if (page == OPTIONS || page == WHEEL || page == VIEWS) {
      const bool back = esc || (ck && at == 99);
      if (page == WHEEL && (wheelPage.sure || rims.listen >= 0)) {
        const int choice = back || !rims.n ? 0 : pick(wheelChoices());
        if (choice < 0) return NOTHING;
        if (wheelPage.sure) {
          if (choice == 1) rims.startOver(), rims.tryNote.clear();
          wheelPage.sure = false;
        } else if (choice == 1) rims.skip();
        else rims.tryLast = false, rims.stopHearing();
        opt = 0;
        return NOTHING;
      }
      if (back) {
        if (page == OPTIONS && !sound) go(HOME), tick_(1.3f);
        else backToOptions(page == VIEWS ? 21 : page == WHEEL ? 12 : 19);
        return NOTHING;
      }
      if (page == WHEEL && !rims.n) return NOTHING;
      int &i = page == OPTIONS ? opt : page == WHEEL ? wheelPage.at : viewsPage.at;
      const int n = (int)(page == OPTIONS ? optRows().size() : page == WHEEL ? wheelPage.rows().size() : viewsPage.rows().size());
      const int pointed = at - (page == OPTIONS ? 200 : 400);
      const bool hit = ck && pointed >= 0 && pointed < n;
      if (dy) i = (i + dy % n + n) % n, tick_();
      if (hit || (mv && !dy && pointed >= 0 && pointed < n)) i = pointed;
      if (dx || ok || hit) {
        const int d = dx ? dx : hit ? Menu::direction(at, mouse.x) : 1;
        if (page == OPTIONS) option(optRows()[i], d);
        else if (page == VIEWS) viewsPage.change(viewsPage.rows()[i], d);
        else {
          const auto &r = wheelPage.rows()[i];
          if (wheelPage.adjustable(r)) wheelPage.change(r, d);
          else if (!dx && r.kind != WheelPage::NUMBER) opt = 0, wheelPage.go(r);
        }
      }
      return NOTHING;
    }
    // A press on Cancel must never become Try again if the download just failed.
    if (page == UPDATE && updatePage == update.phase) {
      if (const int k = pick(renewal()); k >= 0) {
        opt = 0;
        if (k == 0) update.take();
        else if (k == 1) update.cancel();
        else if (k == 2) Net::show(Update::SITE);
        else go(HOME);
      }
    }
    if (page == ONLINE && account.open()) {  // typed keys go straight there
      if (ck && at >= 300) account.click(at - 300);
      if (ck && at == 99) account.back(), tick_(1.3f);
      if (const int k = in.hit[K_PAUSE] ? 53 : in.hit[K_OK] ? 36 : dy > 0 ? 125 : dy < 0 ? 126 : 0) {
        for (int i = 0; i < (k >= 125 ? std::abs(dy) : 1); i++) account.key(k, true, nullptr), account.key(k, false, nullptr);
        tick_(1.3f);
      }
      return NOTHING;
    }
    if (page == ONLINE) {
      if (net.phase != Net::LOBBY) ask = 0;
      if (ask && (esc || (ck && at == 99))) return backOnline(), tick_(1.3f), NOTHING;
      const bool cancel = net.phase == Net::SIGNIN && (esc || (ck && at == 99));
      if (const int k = cancel ? 1 : pick(online()); k >= 0) {
        if (k >= 100) {
          going = k - 100, net.bring = false;
          if (net.first()) ask = 1, opt = 0;
          else net.join(going);
        } else if (k == 10 || k == 11) ask = opt = 0, net.bring = k == 10, net.join(going);
        else if (k == 12) backOnline(ask == 1 ? 100 + going : 9);
        else if (k == 13 || k == 9) ask = k == 9 ? 2 : 3, opt = 0;
        else if (k == 14) ask = opt = 0, net.restart();
        else if (k == 0) net.call();
        else if (k == 1) {
          net.leave();
          if (account.browserRow >= 0) backOnline(8), account.entry(), account.at = account.browserRow;
          else backOnline(0);
          return NOTHING;
        } else if (k == 2) net.browse();
        else if (k == 3) net.say("{\"t\":\"worlds\"}");
        else if (k == 4) net.signOut(), opt = 0;
        else if (k == 5) net.leave(false);
        else if (k == 6) estate.seen = !estate.seen;
        else if (k == 16) go(PHONE);
        else if (k == 7) net.note.clear(), account.create();
        else if (k == 8) net.note.clear(), account.entry();
      }
    }
    if (esc || (ck && at == 99) || ((page == KEYS || page == STATS) && ok)) {
      go(HOME);
      tick_(1.3f);
    }
    return NOTHING;
  }
  bool crashTab = false;  // of the page SENT
  struct Choice {
    std::string name, more;
    int id;
    Menu::Style style = Menu::ACTION;
  };
  std::vector<Choice> online() const {  // what can be done on this page now: id 100 and up a world
    std::vector<Choice> o;
    const Choice near{"SEEN NEAR HOME", estate.seen ? "ON, friends can visit" : "OFF, hidden within a few blocks", 6};
    switch (net.phase) {
      case Net::OFF:
        if (net.token.empty()) return {{"CREATE ACCOUNT", "", 7}, {"SIGN IN", "", 8}, near, {"SIGN IN WITH BROWSER", "opens forestcity519.ca", 0}};
        return {{"CONNECT", "", 0}, near, {"SIGN OUT", "", 4}};
      case Net::SIGNIN:
        return {{"OPEN THE PAGE AGAIN", "", 2}, {"CANCEL", "", 1}};
      case Net::LOBBY:
        if (ask == 1 && net.has) return {{"PLAY THIS ONE ONLINE", "a copy goes online", 10}, {"KEEP THE ONLINE GAME", "", 11}, {"BACK", "", 12}};
        if (ask == 1) return {{"BRING IT ALONG", "a copy goes online", 10}, {"START FRESH", "a new character", 11}, {"BACK", "", 12}};
        if (ask == 2) return {{"KEEP MY GAME", "", 12}, {"START OVER", "", 13, Menu::DANGER}};
        if (ask == 3) return {{"NO, KEEP IT", "", 12}, {"YES, START OVER", "", 14, Menu::DANGER}};
        for (auto &w : net.worlds) o.push_back({w.name, w.players >= w.max ? "full" : fmt("%d of %d", w.players, w.max), 100 + w.id});
        o.push_back({"REFRESH WORLDS", "", 3});
        if (friends.on()) o.push_back({"CONTACTS", friends.brief(), 16});
        o.push_back(near);
        if (net.has) o.push_back({"START OVER", "reset your online game", 9, Menu::DANGER});
        o.push_back({"SIGN OUT", "", 4});
        return o;
      case Net::IN:
        if (friends.on()) o.push_back({"CONTACTS", friends.brief(), 16});
        for (auto &q : std::vector<Choice>{near, {"LEAVE THIS WORLD", game_() ? "back to your game alone" : "", 5}, {"SIGN OUT", "", 4}}) o.push_back(q);
        return o;
      default:
        return {{"CANCEL", "", 1}};
    }
  }
  void backOnline(int id = -1) {
    if (ask == 3 && id < 0) {
      ask = 2, opt = 0;
      return;
    }
    if (id < 0) id = ask == 1 ? 100 + going : 9;
    ask = opt = 0;
    const auto rows = online();
    for (int i = 0; i < (int)rows.size(); i++)
      if (rows[i].id == id) opt = i;
  }
  static std::vector<Choice> wheelChoices() {
    if (wheelPage.sure) return {{"KEEP SETTINGS", "", 0}, {"RESET WHEEL", "", 1, Menu::DANGER}};
    return {{"SKIP", rims.listen == Rims::RF_STEER ? "keep current steering" : "clear this binding", 1}, {"STOP SETUP", "", 0}};
  }
  int updatePage = Update::NONE;
  std::vector<Choice> renewal() const {
    const Choice site{"OPEN THE WEBSITE", "forestcity519.ca", 2}, no{"NOT NOW", "", 3};
    switch (updatePage) {
      case Update::THERE: return update.here.empty() ? std::vector<Choice>{{"UPDATE NOW", "", 0}, no} : std::vector<Choice>{site, no};
      case Update::LOADING: return {{"CANCEL", "", 1}};
      case Update::SORRY: return {{"TRY AGAIN", "", 0}, site, no};
      default: return {};
    }
  }
  int firstRow = 0, lobbyTop = 0;
  float prompt(float x, float y, float w, float &h, const std::string &heading, const std::string &words,
               const std::string &message, bool good, int n) {
    const bool loading = page == UPDATE && updatePage == Update::LOADING;
    const bool code = page == ONLINE && net.phase == Net::SIGNIN;
    const float extra = loading ? 26 : code ? 64 : 0;
    // Leave room to answer even when a long notice arrives.
    float size = 18, before;
    std::vector<std::string> body, status;
    for (;; size -= 2) {
      body = ink.fold(FN_BODY, size, words, w - 48);
      status = ink.fold(FN_BODY, size, message, w - 48);
      before = 88 + extra + (size + 6) * (body.size() + status.size());
      if (size <= 14 || before + 45 * std::min(n, 2) + 13 <= h) break;
    }
    h = std::min(h, before + 45 * n + 13);
    ink.plate(x, y, w, h, .94f, 10);
    Menu::heading(x, y, w, heading);
    const float q = Menu::lines(x, y + 72, body, WHITE, size);
    if (loading) {
      ink.box(x + 24, q + 8, w - 48, 12, 6, C(WHITE, .15f));
      if (update.share() > 0) ink.box(x + 24, q + 8, (w - 48) * update.share(), 12, 6, C(Menu::MINT));
    }
    if (code) ink.fit(FN_CAPS, 52, x + 24, q + 34, C(Menu::MINT), net.code, w - 48);
    Menu::lines(x, q + extra, status, good ? Menu::MINT : Menu::CORAL, size);
    h -= before + 18;
    return y + before;
  }
  void choices(float x, float y, float w, const std::string &heading, const std::string &words,
               const std::vector<Choice> &rows, const std::string &message = "") {
    const int n = (int)rows.size();
    const bool good = page == PHONE ? friends.good : !message.compare(0, 5, "Done.");
    float h = ink.H - y - 66;
    const float q = prompt(x, y, w, h, heading, words, message, good, n);
    if (rows.empty()) return;
    float room = w - 36;
    const int focus = page == PHONE ? friends.at : opt;
    int &top = page == PHONE && friends.who.empty() ? contactTop : page == ONLINE && !ask ? lobbyTop : firstRow;
    const int end = Menu::window(x + 18, q, room, h, n, focus, top, 45);
    for (int i = top; i < end; i++) {
      const auto &r = rows[i];
      Menu::row((page == PHONE ? 400 : 300) + i, x + 18, q + (i - top) * 45, room, 40, i == focus, r.name, r.more, r.style);
    }
  }
  void renewing(float x, float y, float w) {
    const int p = update.phase;
    if (p != updatePage) press = false;  // The buttons changed under the pointer.
    updatePage = p;
    const std::string s = p == Update::SORRY ? update.word
                          : p == Update::LOADING && !update.megabytes() ? "Starting the download..."
                          : p == Update::LOADING ? fmt("Downloading %s. %.0f of %.0f MB", update.version.c_str(), update.share() * update.megabytes(), update.megabytes())
                          : p != Update::THERE ? "Installing the update. The game will restart shortly."
                                               : "Version " + update.version + " is ready. " + (update.here.empty() ? "You have " GAME_VERSION ". The game will restart. Your saved games are safe." : update.here);
    choices(x, y, w, p == Update::THERE && update.here.empty() ? "UPDATE NOW?" : "UPDATE", s, renewal());
  }
  void form(float x, float y, float w, float h) {
    const auto rows = account.rows();
    const int n = (int)rows.size();
    float q = prompt(x, y, w, h, account.title(), account.text(), account.note, !account.bad, n);
    Ink::Dim dim(ink, account.busy() ? .45f : 1);
    float room = w - 36;
    const int end = Menu::window(x + 18, q, room, h, n, account.at, firstRow, 45);
    for (int i = firstRow; i < end; i++, q += 45) {
      const auto &r = rows[i];
      const bool on = i == account.at;
      const float mid = q + 20;
      if (Account::field(r.id)) {
        ink.box(x + 18, q, room, 40, 6, C(0x121016), {0, 0, 0, -1}, on ? 2 : 1, C(on ? Menu::MINT : 0x55776b));
        Menu::spot(x + 18, q, room, 40, 300 + i);
        ink.text(FN_CAPS, 17, x + 34, mid, C(Menu::SOFT), r.name);
        typed(r.id, x + 175, mid, room - 173, on && !account.busy());
      } else if (Account::tick(r.id)) {
        const vec4 fg = C(on ? FOREST : WHITE);
        Menu::row(300 + i, x + 18, q, room, 40, on, "");
        ink.box(x + 34, mid - 10, 20, 20, 4, C(FOREST, .12f), {0, 0, 0, -1}, 2, fg);
        if (account.ticked(r.id)) ink.box(x + 39, mid - 5, 10, 10, 2, fg);
        ink.fit(FN_BODY, 18, x + 66, mid, fg, r.name, room - 64);
      } else Menu::row(300 + i, x + 18, q, room, 40, on, r.name);
    }
  }
  // What is in a field. A password goes to the screen letter by letter, never as a string.
  void typed(int id, float x, float y, float room, bool on) {
    const Secret *q = account.secret(id);
    const char *p = q ? q->b : account.line(id)->data();
    const size_t n = q ? q->n : account.line(id)->size();
    const bool dots = id == Account::PASS && !account.show;
    const auto letter = [&](size_t i) {
      size_t end = i + 1;
      while (end < n && (p[end] & 0xc0) == 0x80) end++;
      return std::string(p + i, end - i);
    };
    const auto each = [&](size_t i) { return (p[i] & 0xc0) == 0x80 ? 0.f : dots ? 11.f : ink.width(FN_BODY, 20, letter(i)); };
    size_t from = n;
    float w = 0;
    while (from && w + each(from - 1) <= room - 12) w += each(--from);  // the end of it, when it is too long
    for (size_t i = from; i < n; i++) {
      if ((p[i] & 0xc0) == 0x80) continue;
      if (dots) ink.disc(x + 4.5f, y, 4, C(Ink::PAPER));
      else ink.text(FN_BODY, 20, x, y, C(Ink::PAPER), letter(i));
      x += each(i);
    }
    if (on && fmod(Net::real(), 1) < .55) ink.box(x + 1, y - 12, 2, 24, 0, C(Menu::MINT));
  }
  static bool game_();  // one alone waits for him, see Game::park()
  std::string asking() const {
    SaveData d;
    if (net.has) Saves::parse(net.save, d);
    const std::string it = GamesPage::lines(d, net.has ? Saves::where(d) : "");
    if (ask == 1 && net.has) {
      const SaveData a = net.along(saves.held);
      return "The game on this computer is further than the one in your account. Here: " + (a.title.empty() ? "" : "\"" + a.title + "\", ") + GamesPage::lines(a, Saves::where(a)) + ". Online: " + it + ". Which one do you want to play online? The games you play alone stay as they are.";
    }
    if (ask == 1) return "Your account has no online game yet. Do you want to bring \"" + Saves::called(saves.held) + "\" along, or start fresh? The game you play alone stays as it is, whatever you choose.";
    if (ask == 2) return "You will lose " + it + ". Your online stats will reset. You keep your account, name, sign-in and offline games.";
    if (ask == 3) return "This permanently deletes your online game.";
    return "Hello, " + net.me + ". Choose a world." + (net.has && !net.broken ? " Your online game: " + it + "." : "") +
           (title || missions.cur < 0 ? "" : missions.cur == Missions::GIG ? " Your trip waits until you are back." : " The job you are on starts over when you are back.");
  }
  void lobby(float x, float y, float w, float h) {
    if (account.open()) return form(x, y, w, h);
    std::string s;
    switch (net.phase) {
      case Net::OFF: s = net.token.empty() ? "A free account saves your progress. Nearby players see you and your name unless hidden near home. Contacts see you on the map unless you hide from them." : "You are signed in on this computer."; break;
      case Net::CALLING: s = net.farewell.empty() ? "Calling the server ..." : "Signing out ..."; break;
      case Net::CHECKING: s = "One moment ..."; break;
      case Net::SIGNIN: s = "Sign in only if the page in your browser shows this code."; break;
      case Net::LOBBY: s = asking(); break;
      case Net::JOINING: s = "Going there ..."; break;
      case Net::IN: {
        s = "You are in " + net.world + (net.guest.empty() ? ", alone so far." : " with ");
        int n = 0;
        for (auto &g : net.guest) {
          if (n == 12 || ink.fold(FN_BODY, 18, s + ", " + g.second.name, w - 48).size() > 6) break;
          s += (n++ ? ", " : "") + g.second.name;
        }
        if (n < (int)net.guest.size()) s += fmt(" and %zu more", net.guest.size() - n);
        if (n) s += ".";
        s += " Press Enter to chat on the street. London weather from Environment and Climate Change Canada.";
      }
    }
    choices(x, y, w, ask == 1 ? "CHOOSE YOUR ONLINE GAME" : ask ? "START OVER?" : "MULTIPLAYER", s, online(), net.note);
  }

  // Contacts share their actions with the phone. Only the menu has these buttons.
  int contactTop = 0, older = 0;
  bool history = false;
  Friends::Row parentContact{-1};
  bool contactKeys(int dx, int dy, bool ok, bool esc, bool ck, bool mv, int id) {
    auto &f = friends;
    const int i = id - 400, sure = f.sure;
    const bool more = f.more, list = f.who.empty();
    if (history && !f.at) older -= 3 * dx;
    if (ck && i >= 0 && i < (int)f.drawn.size()) {
      // The value changes the reply. Only its label sends it.
      const int action = f.drawn[i].does;
      if (action == Friends::SEND || Rivals::turns(action))
        for (auto &s : Menu::spots)
          if (s.id == id && mouse.x >= Menu::valueLeft(s.x, s.w))
            dx = Menu::direction(id, mouse.x), mv = true, ck = false;
    }
    if (ck && id == 96 && f.writing()) ok = true;
    if (ck && (id == 99 || id == 95)) esc = true;
    if (f.steer(dx, dy, ok, esc, ck ? i : -1, mv && !dy ? i : -1)) return true;
    if (list && !f.who.empty()) parentContact = f.on_, older = firstRow = 0;
    // Another player may have appeared at the top of the list.
    const bool returning = !list && f.who.empty();
    if (returning || (sure >= 0 && f.sure < 0) || (more && !f.more)) {
      const int action = returning ? parentContact.does : sure >= 0 ? sure : Friends::MORE;
      const auto rows = f.rows();
      for (int k = 0; k < (int)rows.size(); k++)
        if (rows[k].does == action && (!returning || (rows[k].id == parentContact.id && rows[k].a == parentContact.a))) f.at = k;
    }
    return false;
  }
  void contacts(float x, float y, float w, float h) {
    using F = Friends;
    auto &f = friends;
    f.drawn = f.rows();
    history = false;
    std::string head = f.who.empty() ? "CONTACTS" : f.who, words;
    if (!f.on()) words = net.phase == Net::LOBBY || net.phase == Net::IN ? "This server has no contacts yet." : "You are offline.";
    else if (f.sure >= 0) head = std::string(F::verb(f.sure)) + "?", words = f.question();
    else if (f.racing) {
      if (rivals.room.id) words = "In this race";
      else if (!rivals.best.empty()) words = "Choose a best lap to race against it.";
    } else if (f.who.empty()) {
      if (f.card.empty()) words = "Stand near a player and choose their name to trade numbers. Both of you must agree. No real phone numbers are shared.";
    } else if (const auto *c = f.by(f.ref)) {
      if (!f.more) return messages(x, y, w, h, *c);
      words = F::where(*c);
    } else if (F::in(f.gone, f.ref)) words = "Removed. You can still block or report this player for a week. Reports include their messages to you.";
    else if (f.shut(f.who)) words = "Blocked";
    else {
      for (auto &q : f.heard)
        if (q.name == f.who) words = "\"" + q.text + "\"";
    }
    std::vector<Choice> rows;
    for (auto &r : f.drawn) {
      Choice q{r.a, r.b, r.does};
      if (Rivals::turns(r.does)) q.style = Menu::STEP;
      if (r.does == F::SURE || r.does == F::REMOVE || r.does == F::BLOCK || r.does == F::REPORT) q.style = Menu::DANGER;
      if (r.does == F::SURE) q.name = F::verb(f.sure);
      if (r.does == F::BACK && f.sure >= 0) q.name = "CANCEL";
      if (r.does == F::ANSWER) q.more = "Accept request to trade numbers";
      if (r.does == F::ONE && q.more.empty()) q.more = "Blocked";
      if (r.does == F::ONE && q.more[0] == '"') {
        const auto l = ink.fold(FN_BODY, 18, q.more, (w - 124) * .45f - 18);
        if (l.size() > 1) q.more = l.front() + "...";
      }
      if (r.does == F::REMOVE) q.more = "from both phones";
      if (r.does == F::BLOCK) q.more = "stop contact in every world";
      if (r.does == F::REPORT) q.more = "report and block";
      if (r.does == F::UNSEEN) q.more = f.unseen ? "On, contacts see only your status" : "Off, contacts see your location";
      if (r.does == Rivals::PAGE) q.name = "RACES";
      rows.push_back(std::move(q));
    }
    choices(x, y, w, head, words, rows, f.note);
  }
  void messages(float x, float y, float w, float h, const Friends::Card &c) {
    auto &f = friends;
    ink.plate(x, y, w, h, .94f, 10);
    Menu::heading(x, y, w, c.name);
    float start = Menu::text(x, y + 68, w, Friends::where(c), Menu::SOFT);
    start = Menu::text(x, start, w, f.note, f.good ? Menu::MINT : Menu::CORAL) + 8;
    const float end = y + h - 148;
    struct Line { const Friends::Said *text; std::string words; };
    std::vector<Line> lines;
    for (auto &t : f.said)
      for (auto &s : ink.fold(FN_BODY, 18, t.text, w - 182)) lines.push_back({&t, std::move(s)});
    const int n = (int)lines.size(), count = std::max(1, (int)((end - start - 8) / 26));
    if (!n) Menu::text(x, start, w, "No messages yet. Messages stay here for 30 days.", Menu::SOFT);
    history = n > count;
    older = std::clamp(older, 0, std::max(0, n - count));
    int top = std::max(0, n - count - older);
    float room = w - 48;
    const int last = Menu::window(x + 24, start, room, count * 26 - 5, n, top, top, 26);
    for (int i = top; i < last;) {
      const auto *t = lines[i].text;
      int j = i;
      float width = 28;
      while (j < last && lines[j].text == t) width = std::max(width, ink.width(FN_BODY, 18, lines[j++].words));
      const float l = x + 24 + (t->mine ? room - width - 24 : 0);
      ink.box(l, start, width + 24, (j - i) * 26 - 2, 7, C(t->mine ? 0x235643 : Menu::DARK));
      ink.text(FN_BODY, 16, t->mine ? l - 8 : l + width + 32, start + 12, C(Menu::SOFT), Friends::since(t->at), t->mine ? 1 : -1);
      for (; i < j; i++, start += 26) ink.text(FN_BODY, 18, l + 12, start + 12, C(WHITE), lines[i].words);
    }
    if (f.writing()) {
      ink.box(x + 18, end, w - 36, 40, 6, C(Menu::DARK), {0, 0, 0, -1}, 2, C(Menu::MINT));
      std::string s = net.typed;
      while (ink.width(FN_BODY, 18, s) > w - 130) s.erase(0, 1);
      const float width = ink.text(FN_BODY, 18, x + 34, end + 20, C(WHITE), s);
      if (fmod(Net::real(), 1) < .55) ink.box(x + 36 + width, end + 9, 2, 22, 0, C(Menu::MINT));
      ink.text(FN_BODY, 16, x + w - 34, end + 20, C(Menu::SOFT), fmt("%zu / 160", net.typed.size()), 1);
      Menu::row(96, x + 18, end + 45, w - 36, 40, false, "SEND");
      Menu::row(95, x + 18, end + 90, w - 36, 40, false, "STOP WRITING");
      return;
    }
    Menu::row(400, x + 18, end, w - 36, 40, f.at == 0, "WRITE", "with the keyboard");
    Menu::row(401, x + 18, end + 45, w - 36, 40, f.at == 1, "SEND", Friends::quicks()[f.quick], Menu::STEP);
    Menu::row(402, x + 18, end + 90, w - 36, 40, f.at == 2, "REMOVE, BLOCK, REPORT");
  }

  // ---- how it looks ----
  static vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
  static void foot(const std::vector<KeyRow> &r) {
    float x = titleX(), y = ink.H - 36, width = 0;
    for (auto &e : r) width += ink.keysW(e.k, 13) + ink.width(FN_BODY, 16, e.d) + 30;
    const float k = std::min(1.f, (ink.W - 2 * x + 22) / std::max(1.f, width));
    for (auto &e : r) {
      x += ink.keys(x, y, e.k, 13 * k) + 8 * k;
      x += ink.text(FN_BODY, 16 * k, x, y, C(Ink::PAPER), e.d, -1, Hud::ol(1.6f)) + 22 * k;
    }
  }
  static constexpr unsigned SILVER = 0xe0ebe6, FOREST = Menu::DARK, WHITE = Menu::WHITE;

  static void emblem(float x, float y, float h) {  // the pine, h high, y its middle
    const float cy = y - h * .5f;
    ink.box(x, cy, h, h, h * .095f, C(SILVER));
    ink.box(x + h * .04f, cy + h * .04f, h * .92f, h * .92f, h * .07f, C(SILVER), C(SILVER), h * .03f, C(FOREST));
    const float cx = x + h * .5f;
    for (int i = 0; i < 3; i++) {
      float r = h * (.17f + i * .04f), top = cy + h * (.15f + i * .14f);
      ink.poly({{cx, top}, {cx + r, top + h * .27f}, {cx - r, top + h * .27f}}, C(FOREST));
    }
    ink.box(cx - h * .04f, y, h * .08f, h * .32f, 0, C(FOREST));
    ink.box(cx - h * .26f, cy + h * .79f, h * .52f, h * .05f, 0, C(FOREST));
  }
  void logo(float x, float y, float room) {
    const float h = std::min(82.f, room * .15f);
    emblem(x, y, h);
    Ink::Fx f;
    f.track = -.025f;
    f.drop = 2, f.oc = C(FOREST, .5f);
    ink.fit(FN_CAPS, 123, x + h * 1.2f, y, C(SILVER), "FOREST CITY", room - h * 1.2f, -1, f);
  }

  static float titleX() { return std::min(52.f, ink.W * .04f); }
  static float titleWidth() { return ink.W < 1000 ? std::min(464.f, ink.W - 2 * titleX()) : std::min(464.f, ink.W * .36f); }
  static float stepWidth() { return Menu::valueWidth(titleWidth()); }
  static float stepLeft() { return Menu::valueLeft(titleX(), titleWidth()); }
  static float pauseWidth() { return std::clamp(ink.W * .26f, 252.f, 352.f); }
  void mainMenu(bool beside) {
    const float x = titleX(), w = title ? titleWidth() : pauseWidth();
    if (title) {
      Ink::Dim d(ink, smooth(0, .4f, t));
      logo(x, 82, std::min(ink.W - 2 * x, 618.f));
      ink.box(x, 147, 44, 3, 1, C(SILVER));
      Ink::Fx f;
      f.track = .115f;
      ink.fit(FN_CAPS, 19, x + 57, 149, C(WHITE), gTown.on ? upper(cities().name[cities().now]) : "MIDTOWN MANHATTAN", w - 57, -1, f);
    } else {
      ink.box(x, 35, 64, 64, 8, C(Menu::MINT));
      for (float u : {17.f, 36.f}) ink.box(x + u, 49, 11, 36, 2, C(FOREST));
      ink.text(FN_CAPS, 76, x + 80, 67, C(Menu::MINT), "PAUSED", -1, Hud::ol(2, FOREST, 2));
    }
    if (page != HOME && !beside) return;
    const auto it = items();
    const bool reserve = title && it.front().second != 13;
    const float row = title ? std::min(58.f, (ink.H - 253) / (it.size() + reserve)) : std::min(48.f, (ink.H - 183) / it.size());
    Ink::Dim d(ink, title ? smooth(.16f, .42f, t) : 1);
    for (int i = 0; i < (int)it.size(); i++) {
      const int id = it[i].second;
      const float y = title ? id == 13 ? 182 : 192 + row * (i + reserve) : 122 + row * i;
      Menu::row(page == HOME ? id : -1, x, y, w, row - 5, page == HOME && i == sel, it[i].first,
                note(id), id == 13 ? Menu::UPDATE : adjustable(id) ? Menu::STEP : Menu::ACTION, 26, page != HOME && i == sel);
    }
  }
  void mapBar() {
    const float w = ink.W;
    ink.box(0, 0, w, 66, 0, C(0x071b16, .96f));
    ink.box(0, ink.H - 64, w, 64, 0, C(0x071b16, .96f));
    ink.text(FN_CAPS, 32, 28, 32, C(Menu::MINT), "MAP");
    const char *leave = chart.armed ? "Cancel" : chart.pick ? "Map" : settle ? "Keep flat" : "Back";
    Menu::tab(99, w - 124, 13, 106, 40, chart.focus == 99, upper(leave).c_str());
    Menu::tab(100, w - 235, 13, 106, 40, chart.focus == 100, "FIND ME");
    const float right = w - (chart.leaps ? 376 : 265);
    if (chart.leaps) Menu::tab(101, w - 346, 13, 106, 40, chart.armed || chart.focus == 101, "TRAVEL");
    ink.fit(FN_BODY, 18, 106, 33, C(Menu::WHITE), chart.here, right - 246);
    float m = 200;
    for (float q : {100.f, 50.f, 20.f, 10.f})
      if (m * chart.mag > 110) m = q;
    if (!gTown.on) m *= .9144f;
    const float left = right - m * chart.mag;
    ink.line({left, 43}, {right, 43}, 2, C(Menu::WHITE));
    for (float q : {left, right}) ink.line({q, 38}, {q, 44}, 2, C(Menu::WHITE));
    ink.text(FN_BODY, 16, (left + right) * .5f, 27, C(Menu::WHITE), gTown.on ? fmt("%.0f m", m) : fmt("%.0f ft", m / .3048f), 0);
    std::vector<KeyRow> keys;
    if (chart.pick >= 300) keys.push_back({pads.on ? "ARROWS" : "W A S D", "Choose"});
    else if (chart.pick) keys.push_back({pads.on ? "ROWS" : "W S", "Choose"});
    else {
      keys = {{"W A S D", "Move"}, {"Q E", "Zoom"}, {"R", "Find me"}, {pads.on ? "ROWS" : "F", "Map key"}};
      if (transit.on && !settle) keys.push_back({"T", busPage.on ? "Hide buses" : "Buses"});
      if (busPage.on) keys.push_back({pads.on ? "ROUTES" : "I", busPage.asked ? "Trips" : "Routes"});
      if (chart.leaps && !chart.armed) keys.push_back({pads.on ? "I" : "SHIFT T", "Travel"});
      if (estate.aim.kind >= Homes::Aim::FLAT && !estate.here(estate.aim) && !forSale() && !estate.bar()) keys.push_back({"H", "Live here"});
    }
    const bool pin = gDash.pinOn && len(chart.eye.to({gDash.pin.x, gDash.pin.z}) - chart.cur) < 16;
    const int id = chart.focus;
    if (id >= 200 || !chart.covered())
      keys.push_back({"ENTER", id >= 300 ? "Select" : id >= 200 ? "Switch" : chart.armed ? "Travel here" :
                      busPage.on ? "Stop or trip" : pin ? "Remove pin" : "Set pin"});
    keys.push_back({pads.on ? "M" : "ESC", leave});
    foot(keys);
  }
  void layPortrait(float x, float y, float w, float h) {
    ink.flush();
    portrait.lay(portrait.tex, ink.fb, roundf(x / ink.px), roundf((ink.H - y - h) / ink.px),
                 roundf(w / ink.px), roundf(h / ink.px), false, {w / std::max(w, h), h / std::max(w, h)});
  }
  void draw(const Snap &s, float dt) {
    // A single panel of a three screen window can be taller than it is wide.
    const float minimum = page == CHART ? 900.f : page == CUSTOM ? 840.f : page == CLIPS || page == WRONG ? 944.f : 640.f;
    if (ink.W < minimum) {
      ink.H *= minimum / ink.W;
      ink.px = ink.H / std::max(1, ink.ph);
      ink.W = minimum;
    }
    const float W_ = ink.W, H = ink.H;
    if (page == CHART) chart.focus = chart.pick ? chart.pick : Menu::hit(chart.cur);
    Menu::spots.clear();
    if (page == CHART) {
      mapNeeds(settle);
      if (settle && busPage.on) busPage.toggle();
      if (settle && !chart.choosingHome) chart.quiet &= ~(1L << BI_HOME);
      chart.choosingHome = settle;
      chart.leaps = gTown.on && cards.whole() && !gEnv.live && !settle;
      if (mouse.x < 0 && !chart.pick) chart.centre();
      chart.big(s, dt);
      estate.mapCard(chart.cur, settle);
      mapBar();
      return;
    }
    if (title) {
      float a = smooth(0, .8f, t);
      const float left = titleX();
      ink.side(0, 0, left + 840, H, C(FOREST, .97f * a), C(FOREST, 0));
      ink.grad(0, 0, W_, 195, C(FOREST, .36f * a), C(FOREST, 0));
      ink.grad(0, H - 150, W_, 150, C(FOREST, 0), C(FOREST, .88f * a));
    } else {
      ink.box(0, 0, W_, H, 0, C(Ink::NIGHT, .40f));
      ink.side(0, 0, titleX() + 760, H, C(FOREST, .80f), C(FOREST, 0));
      ink.grad(0, H - 110, W_, 110, C(FOREST, 0), C(FOREST, .72f));
    }
    const float left = titleX(), by = title ? 182 : 122;
    // Both devices can arrive together. Keep their names above the heading.
    const bool noWheel = page == WHEEL && !rims.n;
    const char *pad = pads.saidT > 0 ? pads.said.c_str() : noWheel ? "" : platPadNote();
    const bool rim = rims.saidT > 0 && page != WHEEL;
    if (*pad) ink.fit(FN_BODY, 16, W_ - left, rim ? 10 : 19, C(WHITE), pad, W_ - 2 * left, 1, Hud::ol(1.6f));
    if (rim) ink.fit(FN_BODY, 16, W_ - left, *pad ? 27 : 19, C(WHITE), rims.said, W_ - 2 * left, 1, Hud::ol(1.6f));
    const bool beside = W_ >= (page == KEYS ? 1390 : page == CLIPS ? 1300 : 1000) && page != ASK && page != WRONG && !preview() && !direct;
    mainMenu(beside);
    if (page == THINGS) {
      const float w = std::min(W_ - 2 * left, 1160.f);
      std::vector<KeyRow> keys;
      if (thingsPage.sure) {
        const float room = std::min(w, 620.f);
        choices(left, by, room, "SEND HOME?", ThingsPage::up(thingsPage.sure) + " will stay at home until you pick it up.",
                {{"CANCEL", "", 0}, {"SEND HOME", "", 1}});
        Menu::back(left, by, room);
        keys = {{"W S", "Choose"}, {"ENTER", "Select"}};
      } else {
        thingsPage.draw(left, by, w, 532, keys, [&](float x, float y, float room, float height) {
          const float h = std::min(height, room * 1.48f), width = std::min(room, h);
          layPortrait(x + (room - width) * .5f, y, width, h);
        });
        Menu::back(left, by, w);
      }
      keys.push_back({"ESC", "Back"});
      return foot(keys);
    }
    if (preview()) {
      const float x = left, y = by, h = std::min(590.f, H - y - 66);
      const float w = std::clamp(W_ * .56f, 408.f, 650.f);
      const bool car = page == CUSTOM, editor = page == PERSON;
      if (car) customShop.draw(x, y, w, h);
      else if (editor) personPage.draw(x, y, w, h);
      else gamesPage.draw(x, y, w, h);
      Menu::back(x, y, w, editor ? "Done" : car ? "Leave" : "Back");
      const float l = x + w + 20, room = W_ - l - x;
      if (car || editor || gamesPage.who()) {
        const std::string note = editor ? personPage.note() : "";
        const float ph = car ? std::min(h, room) : std::min(h - (editor ? 38 : 0), room * 1.48f);
        const float pw = std::min(room, car ? 1.25f * ph : ph);
        if (car) Menu::spot(l, y, pw, ph, 500);
        ink.plate(l, y, pw, ph + (note.empty() ? 0 : 38), .94f, 10);
        if (!note.empty()) ink.fit(FN_BODY, 17, l + pw * .5f, y + ph + 14, C(Menu::WHITE), note, pw - 28, 0);
        layPortrait(l + 8, y + 8, pw - 16, ph - 16);
      }
      if (car) {
        std::vector<KeyRow> keys = {{"Q T", "Section"}, {"W S", "Choose"}};
        if (!customShop.row || customShop.sheet != CustomShop::BILL) keys.push_back({"A D", "Change"});
        keys.push_back({pads.on ? "MOUSE" : "J L", "Turn"});
        if (!pads.on) keys.push_back({"I K", "Tilt"});
        keys.push_back({pads.on ? "ZOOM" : "Z X", "Zoom"});
        if (customShop.sheet == CustomShop::BILL && customShop.row) keys.push_back({"ENTER", "Select"});
        keys.push_back({"ESC", "Leave"});
        foot(keys);
      } else if (editor) {
        const int id = personPage.current();
        std::vector<KeyRow> keys = {{"Q T", "Section"}, {"W S", "Choose"}};
        if (id < Person::N || id == PersonPage::SHEET) keys.push_back({"A D", "Change"});
        keys.push_back({pads.on ? "MOUSE" : "J L", "Turn"});
        if (personPage.adjusting() || id > PersonPage::SHEET) keys.push_back({"ENTER", personPage.adjusting() ? "Reset" : "Select"});
        keys.push_back({"ESC", "Done"});
        foot(keys);
      } else foot({{gamesPage.typing && !pads.on ? "TAB" : "W S", "Choose"}, {"ENTER", "Select"}, {"ESC", "Back"}});
      return;
    }
    const float bx = beside ? left + (title ? titleWidth() : pauseWidth()) + 28 : left;
    const float bw = std::min(W_ - bx - left, beside ? 948.f : 1160.f);
    const float bh = std::min(H - by - 66, page == OPTIONS && sound ? 259.f :
                              page == STATS ? 478.f : page == SENT && crashTab && report.crashNow().empty() ? 202.f : 532.f);
    if (page == WRONG) {
      trouble.draw(bx, by, bw, bh, [](GLuint t, float x, float y, float w, float h) { clipPage.panes.push_back({t, x, y, w, h}); });
      if (trouble.stage != Trouble::WRITE) foot({{"ESC", "Back"}});
      else if (trouble.at) foot({{"W S", "Choose"}, {"ENTER", "Select"}, {"ESC", "Cancel"}});
      else foot({{"ENTER", "Done writing"}, {"ESC", "Cancel"}});
      return;
    }
    if (page == HOME) {
      std::vector<KeyRow> help{{"W S", "Choose"}};
      const auto it = items();
      const int id = sel >= 0 && sel < (int)it.size() ? it[sel].second : -1;
      if (title && adjustable(id)) help.push_back({"A D", "Change"});
      help.push_back({"ENTER", id == 8 && cities().at != cities().now ? "Go there" : "Select"});
      if (!title) help.push_back({"ESC", "Resume"});
      foot(help);
      if (!title) {
        const float w = std::min(352.f, W_ - 2 * left - pauseWidth() - 24);
        summary(W_ - left - w, by, w);
      } else if (W_ >= 660) {
        Hud::Fx f = Hud::ol(2, 0x101010, 1);
        f.track = .12f;
        ink.fit(FN_CAPS, 17, W_ - left, H - 36, C(SILVER), "FOREST CITY  /  519  /  " + edition(), W_ - 2 * left - 380, 1, f);
        if (update.misplaced()) ink.fit(FN_BODY, 19, W_ - left, H - 55, C(WHITE), Update::MOVE, W_ - 2 * left - titleWidth() - 24, 1, Hud::ol(2, 0x101010, 1));
      }
      return;
    }
    Ink::Dim in(ink, smooth(0, .12f, pageT));
    if (noWheel) {
      choices(bx, by, bw, "STEERING WHEEL", WheelPage::missing(), {});
      foot({{"ESC", "Back"}});
      return Menu::back(bx, by, bw);
    }
    const bool setup = page == WHEEL && (wheelPage.sure || rims.listen >= 0);
    const bool wait = page == TALES && stories.sure;
    if (page != UPDATE && page != ASK && page != QUITTING && page != ONLINE && page != PHONE && !setup && !wait) ink.plate(bx, by, bw, bh, .92f, 10);
    if (page == KEYS) keys(bx, by, bw, bh);
    if (page == OPTIONS) options(bx, by, bw, bh);
    if (page == STATS) stats(bx, by, bw);
    if (page == ASK) question(bx, by, bw);
    if (page == QUITTING) {
      const bool loss = saves.lost || saves.pending(saves.slot);
      choices(bx, by, bw, loss ? "QUIT WITHOUT SAVING?" : "SAVE AND QUIT?", leaving(),
              {{"CANCEL", "", 0}, {loss ? "QUIT ANYWAY" : "SAVE AND QUIT", "", 1, Menu::DANGER}});
    }
    if (page == SENT) sent(bx, by, bw, bh);
    if (page == ONLINE) lobby(bx, by, bw, bh);
    if (page == UPDATE) renewing(bx, by, bw);
    if (page == CLIPS) clipPage.draw(bx, by, bw, bh, Menu::item);
    if (page == VIEWS) viewsPage.draw(bx, by, bw, bh);
    if (setup)
      choices(bx, by, bw, wheelPage.sure ? "RESET WHEEL?" : "SET UP STEERING WHEEL",
              wheelPage.sure ? "This removes your button assignments and pedal and steering settings for this wheel." : rims.ask(), wheelChoices());
    else if (page == WHEEL) wheelPage.draw(bx, by, bw, bh);
    if (page == PHONE) contacts(bx, by, bw, bh);
    if (wait) {
      const int i = stories.rows()[stories.row];
      choices(bx, by, bw, "PASS TIME?", std::string(stories.book()[i]->title) + ". " + Stories::span(stories.left(i)) +
              ". You will have 90 minutes to get there.", {{"CANCEL", "", 0}, {"PASS TIME", "", 1}});
    } else if (page == TALES) {
      std::vector<KeyRow> keys{{"W S", "Choose"}};
      if (const char *action = stories.page(bx, by, bw, bh)) keys.push_back({"ENTER", action});
      keys.push_back({"ESC", "Back"});
      foot(keys);
      return Menu::back(bx, by, bw);
    }
    if (page == BANK) bank.draw(bx, by, bw);
    Menu::back(bx, by, bw, page == ASK ? "Later" : "Back");
    if (page == ASK) return;
    if (page == STATS && Cards::here())
      foot({{"A D", "Switch stats"}, {"ESC", "Back"}});
    else if (page == KEYS)
      foot({{"A D", "Section"}, {"ESC", "Back"}});
    else if (setup)
      foot({{"W S", "Choose"}, {"ENTER", "Select"}, {"ESC", rims.listen >= 0 ? "Stop" : "Back"}});
    else if (page == WHEEL) {
      const auto &r = wheelPage.rows()[wheelPage.at];
      if (wheelPage.adjustable(r)) foot({{"W S", "Choose"}, {"A D", "Change"}, {"ESC", "Back"}});
      else if (r.kind == WheelPage::NUMBER) foot({{"W S", "Choose"}, {"ESC", "Back"}});
      else foot({{"W S", "Choose"}, {"ENTER", "Select"}, {"ESC", "Back"}});
    }
    else if (page == CLIPS) {
      std::vector<KeyRow> help;
      if (clipPage.mode != ClipPage::SEND) {
        help.push_back({"W S", "Choose"});
        if (clipPage.mode == ClipPage::CUT) help.push_back({"A D", "Earlier, later"});
        else if (clipPage.mode == ClipPage::LIST && clipPage.file.size() > 1) help.push_back({"A D", "Other clips"});
        help.push_back({"ENTER", "Select"});
      }
      help.push_back({"ESC", "Back"});
      foot(help);
    }
    else if (page == BANK)
      foot({{"W S", "Choose"}, {"A D", bank.row == Bank::AMOUNT ? "Change" : "Switch account"}, {"ENTER", bank.row == Bank::AMOUNT ? "Next amount" : "Select"}, {"ESC", "Back"}});
    else if (page == ONLINE && account.open() && account.busy())
      foot({{"ESC", "Cancel"}});
    else if (page == ONLINE && account.open())
      foot({{pads.on ? "W S" : "TAB", "Next"}, {"ENTER", "Select"}, {"ESC", "Back"}});
    else if (page == PHONE) {
      if (friends.writing()) return foot({{"ENTER", "Send"}, {"ESC", "Stop writing"}});
      std::vector<KeyRow> keys;
      if (friends.drawn.size() > 1) keys.push_back({"W S", "Choose"});
      if (friends.at < (int)friends.drawn.size()) {
        const auto &r = friends.drawn[friends.at];
        if (r.does == Friends::WRITE && history) keys.push_back({"A D", "Read messages"});
        if (r.does == Friends::SEND || Rivals::turns(r.does)) keys.push_back({"A D", "Change"});
        if (!r.dim) keys.push_back({"ENTER", r.does == Friends::SEND ? "Send" : "Select"});
      }
      keys.push_back({"ESC", "Back"});
      foot(keys);
    }
    else if (page == UPDATE && renewal().empty())
      foot({{"ESC", "Back"}});
    else if (page == ONLINE || page == UPDATE || page == TALES || page == QUITTING)
      foot({{"W S", "Choose"}, {"ENTER", "Select"}, {"ESC", "Back"}});
    else if (page == SENT)
      foot({{"A D", "Switch report"}, {"ESC", "Back"}});
    else if (page == OPTIONS || page == VIEWS) {
      const int id = page == OPTIONS ? optRows()[opt] : -1;
      std::vector<KeyRow> help{{"W S", "Choose"}};
      if (!locked(id)) help.push_back(subpage(id) ? KeyRow{"ENTER", "Select"} : KeyRow{"A D", "Change"});
      help.push_back({"ESC", "Back"});
      foot(help);
    } else
      foot({{"ESC", "Back"}});
  }
  // Once, before anything of the kind has left this computer. ESC, or closing the window, is no answer: the next start asks again.
  void question(float x, float y, float w) {
    choices(x, y, w, "SEND PERFORMANCE AND CRASH REPORTS?",
            "After you play, the game sends how fast it ran. After a crash, it sends where the program broke and where you were in the city. "
            "Reports include the game version, system, graphics card, processor, memory and picture settings. "
            "They exclude your name, account, files, writing, addresses and anything that identifies this computer later. "
            "See what gets sent or change your choice in Options.", {{"SEND", "", 0}, {"DO NOT SEND", "", 1}});
    foot({{"W S", "Choose"}, {"ENTER", "Select"}, {"ESC", "Ask me next time"}});
  }
  void sent(float x, float y, float w, float h) {
    Menu::heading(x, y, w, "WHAT IS SENT");
    Menu::tabs(x, y, w, crashTab, "AFTER PLAY", "CRASH");
    const std::string say = !report.able() ? "This test build sends no reports." : std::string(report.telling() ? "Reports are on. " : "Reports are off. ") +
                            (crashTab ? "Crash reports include these details and the location in the program as numbers." :
                             speed.enough() ? "Reports go out when you quit or next start." : "Reports require at least 20 seconds of play.");
    const float yy = Menu::text(x, y + 72, w, say);
    const std::string data = crashTab ? report.crashNow() : report.speedNow();
    if (data.empty()) Menu::text(x, yy + 4, w, "No details available.", Menu::SOFT);
    else Trouble::table(x + 28, yy + 4, w - 56, y + h - 46 - yy, data, 16);
    ink.fit(FN_BODY, 16, x + 24, y + h - 22, C(Menu::SOFT), "Reports you write with 0 only go out when you select Send.", w - 48);
  }
  void keys(float x, float y, float w, float h) {
    const KeySheet &k = keySheet(tab);
    const float step = std::min(54.f, (w - 265) / GU_N);
    float q = x + 18;
    for (int i = 0; i < GU_N; i++, q += step) {
      const bool on = i == tab;
      Menu::row(100 + i, q, y + 12, step - 5, 40, on, "");
      ink.icon(keySheet(i).icon, q + (step - 5) * .5f, y + 32, std::min(26.f, step - 10), C(on ? FOREST : WHITE));
    }
    ink.fit(FN_CAPS, 26, q + 14, y + 32, C(Menu::MINT), k.name, x + w - 136 - q);
    ink.box(x + 18, y + 59, w - 36, 1, 0, C(Menu::MINT, .4f));
    float z = 18;
    while (z > 11 && Hud::list(tab, 0, 0, w - 50, h - 92, z, false) > h - 92) z -= .5f;
    Hud::list(tab, x + 26, y + 84, w - 50, h - 92, z);
  }
  void options(float x, float y, float w, float h) {
    static const char *N[OPT_N] = {"Menu and skateboard music", "Camera shake", "Invert look", "Mouse speed", "Time of day", "Weather", "Season",
        "Driving", "Gearbox", "Picture", "Check for updates", "Vibration", "Steering wheel", "Turn by turn", "Send reports", "What is sent",
        "Master volume", "Radio and music", "Game sounds", "Sound", "Full screen", "Headset and screens"};
    Menu::heading(x, y, w, sound ? "SOUND" : "OPTIONS");
    const auto &rows = optRows();
    const int n = (int)rows.size();
    float room = w - 36;
    const int end = Menu::window(x + 18, y + 74, room, h - (sound ? 92 : 132), n, opt, sound ? firstRow : optTop, 43);
    const int top = sound ? firstRow : optTop;
    for (int k = top; k < end; k++) {
      const int i = rows[k];
      std::string name = i == 8 && !sim.on ? "Realistic gearbox" : N[i];
      if (i == 20) name += std::string(" (") + FULL_KEY + ")";
      Menu::row(200 + k, x + 18, y + 74 + (k - top) * 43, room, 38, k == opt, name, optValue(i),
                subpage(i) || locked(i) ? Menu::ACTION : Menu::STEP);
    }
    if (sound) return;
    const int i = rows[opt];
    const char *help = i == 14 || i == 15 ? "Reports include performance, crashes, location and system details. No name, account or files."
                     : i == 19 ? "Adjust volume and music."
                     : i == 9 ? "Use Fast for smoother play or Sharp for more detail."
                     : i == 21 ? "Set up a headset or a window across three screens."
                     : i == 12 ? "Set up your wheel, pedals and gear lever."
                     : i == 7 ? "Choose Realistic to use a manual gearbox."
                     : i == 10 && !update.able() ? "This build cannot check for updates."
                     : i == 8 && !sim.on ? "Arcade driving always uses automatic gears."
                     : i >= 4 && i <= 6 && gEnv.live ? "Everyone online shares the same time and weather." : "";
    Menu::text(x, y + h - 58, w, help, Menu::SOFT);
  }
  static std::string far(double m) {
    if (gTown.on) return m < 10000 ? fmt("%.2f km", m * .001) : fmt("%.1f km", m * .001);
    return m * 6.2137e-4 < 10 ? fmt("%.2f mi", m * 6.2137e-4) : fmt("%.1f mi", m * 6.2137e-4);
  }
  std::vector<std::pair<const char *, std::string>> figures() const {
    const Tally &q = tally;
    int sec = (int)q.secs;
    return {{"Time played", fmt("%dh %02dm %02ds", sec / 3600, sec / 60 % 60, sec % 60)},
            {"Cash", "$" + commas(hero.cash)},
            {"Money made", "$" + commas(q.earned)},
            {"Best combo", commas(sk8.best)},
            {"Longest airtime", fmt("%.1f s", q.air)},
            {"Top speed", gTown.on ? fmt("%.0f km/h", q.top * 1.609f) : fmt("%.0f mph", q.top)},
            {"Rides taken", fmt("%d", q.stolen)},
            {"Crashes", fmt("%d", q.crashes)},
            {"Vehicles destroyed", fmt("%d", q.wrecks)},
            {"Busted", fmt("%d", q.busts)},
            {"Wiped out", fmt("%d", q.wipes)},
            {"Trick score", commas(sk8.score)},
            {"Police cars destroyed", fmt("%d", q.cruisers)},
            {"Tanks and LAVs destroyed", fmt("%d", q.armour)},
            {"Helicopters shot down", fmt("%d", q.birds)},
            {"Armies beaten back", fmt("%d", q.army)}};
  }
  static void figure(float x, float y, float w, const std::pair<const char *, std::string> &f) {
    const float label = std::min(w * .54f, ink.width(FN_BODY, 18, f.first));
    ink.fit(FN_BODY, 18, x, y, C(Menu::SOFT), f.first, label);
    ink.fit(FN_BODY, 20, x + w, y, C(WHITE), f.second, w - label - 12, 1);
  }
  void summary(float x, float y, float w) {
    const auto f = figures();
    ink.plate(x, y, w, 282, .92f, 10);
    Menu::heading(x, y, w, "SO FAR");
    float q = y + 85;
    for (int i : {0, 1, 3, 4, 6, 7}) figure(x + 24, q, w - 48, f[i]), q += 34;
    if (!gDash.task.empty()) {
      const float h = 32 + ink.fold(FN_BODY, 18, gDash.task, w - 48).size() * 24;
      ink.plate(x, y + 296, w, h, .92f, 10);
      Menu::text(x, y + 312, w, gDash.task);
    }
  }
  void stats(float x, float y, float w) {
    auto f = figures();
    const auto &b = stamps.book;
    Menu::heading(x, y, w, "STATS");
    if (Cards::here()) {
      Menu::tabs(x, y, w, opt, "LONDON", "RECORDS");
      ink.fit(FN_BODY, 18, x + 108, y + 32, C(WHITE), f[0].second, std::max(122.f, w - 530));
      if (!opt) {
        int ride = -1, dial = -1;
        for (int i = 0; i < VK_N; i++)
          if (b.driving[i] > (ride < 0 ? 0 : b.driving[ride])) ride = i;
        for (int i = 1; i < ST_LIVE + (int)liveStations().size(); i++)
          if ((i < ST_TAPE || i >= ST_LIVE) && b.dial[i] > (dial < 0 ? 0 : b.dial[dial])) dial = i;
        const int grams = sports.best(Sport::FISH), red = (int)b.lights;
        const auto metres = [](double m) { return m < 1000 ? fmt("%.0f m", m) : far(m); };
        f = {{"Stamps", fmt("%d / %d", stamps.count, (int)Stamps::N)},
             {"Rank in town", Stamps::ranks[stamps.level()].name},
             {"Streets driven", fmt("%d / %d   %.2f%%", stamps.driven, stamps.named, stamps.driven * 100. / std::max(1, stamps.named))},
             {"Nights up", fmt("%d", b.nights)},
             {"On the bus", metres(b.bus)},
             {"Highest elevation", fmt("%.0f m", b.highest)},
             {"By bicycle", metres(b.cycled)},
             {"Longest jump", fmt("%.1f m", b.longest)},
             {"At red lights", fmt("%dh %02dm %02ds", red / 3600, red / 60 % 60, red % 60)},
             {"Poles down", fmt("%d", b.poles)},
             {"Favourite ride", ride < 0 ? "None yet" : VEH[ride].name},
             {"Swimming", metres(b.swum)},
             {"Favourite station", dial < 0 ? "None yet" : dial < ST_LIVE ? ST_NAME[dial] : liveStations()[dial - ST_LIVE].name},
             {"Fish caught", fmt("%d%s", b.fish, b.moreFish ? "+" : "")},
             {"Good deeds", fmt("%d", karma.deeds)},
             {"Biggest fish", grams ? fmt("%.3f kg", grams * .001) : "None yet"}};
      } else f[0] = {"Best lap at Delaware", speedway.best > 0 ? fmt("%.2f s", speedway.best) : "None yet"};
    }
    const float cw = (w - 18) * .5f;
    for (size_t i = 0; i < f.size(); i++) {
      const float xx = x + 24 + (i % 2) * cw, yy = y + 84 + (i / 2) * 37;
      figure(xx, yy, cw - 30, f[i]);
      if (i + 2 < f.size()) ink.box(xx, yy + 18, cw - 30, 1, 0, C(Menu::MINT, .22f));
    }
    float yy = y + 394;
    double way[4] = {std::max(0., tally.way[0] - b.offFoot), tally.way[1], tally.way[2], tally.way[3]};
    double all = 1;
    for (double q : way) all += q;
    static const char *N[4] = {"On foot", "On the board", "At the wheel", "On two wheels"};
    static const unsigned K[4] = {0x92cbff, Menu::MINT, 0xc9b3ff, Menu::CORAL};
    static const int I[4] = {IC_WALK, IC_BOARD, IC_CAR, IC_MOTO};
    float xx = x + 28, bw = w - 56;
    ink.box(xx, yy, bw, 12, 6, C(0x34313b));
    for (int i = 0; i < 4; i++) {
      float q = (float)(way[i] / all) * bw;
      if (q > 1) ink.box(xx, yy, q, 12, 3, C(K[i]));
      xx += q;
    }
    float qw = bw / 4;
    for (int i = 0; i < 4; i++) {
      float px = x + 28 + i * qw;
      ink.icon(I[i], px + 11, yy + 40, 22, C(K[i]));
      ink.fit(FN_BODY, 16, px + 28, yy + 32, C(Menu::SOFT), N[i], qw - 34);
      ink.fit(FN_BODY, 18, px + 28, yy + 52, C(WHITE), far(way[i]), qw - 34);
    }
  }

  // ---- the end of the story: names, numbers and what is left, rolling past on the right while the game goes on ----
  void credits(float t) {
    struct Row {
      int kind;
      std::string a, b;
    };
    std::vector<Row> l;
    auto big = [&](const char *s) { l.push_back({0, s, ""}); };
    auto row = [&](const std::string &a, const std::string &b) { l.push_back({1, a, b}); };
    auto one = [&](const char *s) { l.push_back({2, s, ""}); };
    auto gap = [&] { l.push_back({3, "", ""}); };
    big("THE BLOCK STAYS");
    one("Four parking spaces. One half pipe.");
    one("No bulldozers.");
    gap();
    big("WITH");
    row("Dex", "as the driver");
    row("Mina", "was right");
    row("Murray", "cried nine times");
    row("Mo", "still short two guys");
    row("Lorraine", "adopted a ferry");
    row("Vic Lazlo", "is editing. Do not call");
    row("Bea, Dot & Fay", "banned from bridge");
    row("Chip", "is learning to push");
    row("Preston Lott", "is looking for a space");
    gap();
    big("THE BILL");
    auto f = figures();
    for (int i : {0, 2, 4, 5, 6, 7, 8, 9, 10, 3}) row(f[i].first, f[i].second);
    gap();
    big("STILL OUT THERE");
    auto left = [&](const char *n, int a, int b) { row(n, a >= b ? "all of them!" : fmt("%d of %d", a, b)); };
    left("Lost tapes", places.tapes, TAPE_N);
    left("Stunt jumps", places.jumps, JUMP_N);
    left("Skate spots", __builtin_popcount(missions.beaten), SPOT_N);
    left("Street races", __builtin_popcount(missions.raced), RACE_N);
    left("Murray's Motors", missions.bought, STOCK_N);
    if (!missions.wanted.empty()) left("Adoption list", LIST_N - (int)missions.wanted.size(), LIST_N);
    gap();
    one("No quarters were harmed.");
    one("Several were spent.");
    gap();
    big("THANK YOU FOR PLAYING");
    one("The city is yours now.");
    one("Somebody has to skate it.");
    const float w = 390, x = ink.W - w - 26, y0 = 168, y1 = ink.H - 250;
    float y = y1 + 20 - t * 40, a = sat(t * .8f), end = y;
    for (auto &r : l) end += r.kind == 0 ? 46 : r.kind == 3 ? 34 : 28;
    a *= sat((end - y0) / 60);
    if (a <= 0) {
      missions.roll = -1;
      return;
    }
    ink.plate(x, y0 - 10, w, y1 - y0 + 20, .62f * a, 9);
    for (auto &r : l) {
      float h = r.kind == 0 ? 46 : r.kind == 3 ? 34 : 28, m = y + h * .5f, k = a * sat((m - y0 - 8) / 34) * sat((y1 - 8 - m) / 34);
      y += h;
      if (k <= .01f || r.kind == 3) continue;
      if (r.kind == 0)
        ink.fit(FN_STEN, 29, x + w * .5f, m, C(Ink::CAB, k), r.a, w - 40, 0);
      else if (r.kind == 2)
        ink.fit(FN_BODY, 18, x + w * .5f, m, C(Ink::PAPER, k), r.a, w - 40, 0);
      else {
        ink.text(FN_BODY, 17, x + 22, m, C(Ink::PAPER, .8f * k), r.a);
        ink.fit(FN_STEN, 18, x + w - 22, m, C(0xffffff, k), r.b, w - 60 - ink.width(FN_BODY, 17, r.a), 1);
      }
    }
  }

  // Build code too: a test copy carries the number of the last release.
  static std::string edition() {
    if (!isdigit((unsigned char)*GAME_VERSION)) return "TEST BUILD";
    std::string b = std::string(GAME_BUILD).substr(0, 7);
    for (char &c : b) c = toupper((unsigned char)c);
    return "VERSION " GAME_VERSION + (b.empty() ? "" : "  /  " + b);
  }

  // The picture that stands while the city is being put up; k: how much of it is done. The name is where the title will have it.
  void loading(float k, GLuint fb, int pw, int ph) {
    Renderer::tex(TU_NOISE, GL_TEXTURE_2D, R.noise);
    ink.begin(fb, pw, ph);
    const float x = titleX();
    ink.box(0, 0, ink.W, ink.H, 0, C(FOREST), C(0x12463a));
    ink.box(0, ink.H - 86, ink.W, 86, 0, C(0x041f19));
    logo(x, 82, std::min(ink.W - 2 * x, 618.f));
    Hud::Fx f;
    f.track = .06f;
    ink.text(FN_CAPS, 19, x, ink.H - 112, C(WHITE),
             k < .55f   ? "MIXING PAINT"
             : k < .76f ? "POURING ASPHALT"
             : k < .92f ? "WAXING CARS"
                        : "WAKING EVERYBODY UP",
             -1, f);
    ink.text(FN_CAPS, 19, ink.W - x, ink.H - 112, C(SILVER), edition(), 1, f);
    const int n = 24;
    const float w = (ink.W - 2 * x) / n;
    for (int i = 0; i < n; i++) {
      const float a = sat(k * n - i);
      ink.box(x + i * w, ink.H - 50, w * .56f, 14, 2, C(SILVER, .16f + .84f * a));
    }
    ink.flush();  // the dashes of a road
  }

  // ---- everything flat, once per frame ----
  void paint(bool play, bool tape, const Snap &s, const View &v, float dt, GLuint fb, int pw, int ph) {
    ink.begin(fb, pw, ph);
    if (play && tale::plays.whole()) tale::plays.draw(false);  // he looks through a telescope: nothing else on the screen
    else if (play && highScore.on && !hud.help) highScore.draw();
    else if (play && (estate.watching() || estate.dining()) && !hud.help) estate.showSeat();
    else if (play) {
      ui.begin(pw, ph);
      player.sight(v);
      ui.flush(fb, pw, ph);
      if (player.peers() && player.aimW > .5f)  // what the binoculars leave to see
        for (int i = 0; i < 48; i++) {
          const vec2 m{ink.W * .5f, ink.H * .5f}, a{cosf(i * TAU / 48), sinf(i * TAU / 48)}, b{cosf((i + 1.02f) * TAU / 48), sinf((i + 1.02f) * TAU / 48)};
          ink.poly({m + a * (ink.H * .47f), m + a * ink.W, m + b * ink.W, m + b * (ink.H * .47f)}, Ink::C(0x050506));
        }
      // In a portrait window the phone and the radar share a corner.
      const bool narrow = ink.W < 530 && handset.choosing() && !hud.help && !missions.talking() && !hero.dead && !hero.busted;
      {
        Ink::Dim focus(ink, narrow ? 0.f : 1.f);
        hud.live(sk8, s, v, dt, mallWork.panel != nullptr);
      }
      estate.draw(hud.help);
      casino.draw(hud.help);
      if (ink.blank.empty()) net.tags(v);
      handset.draw();
      stories.card(hud.help);
      tale::plays.draw(hud.help);
      riding.show(hud.help);
      fair.show();
      burgle.show(hud.help);
      speedway.show(hud.help);
      rivals.show(hud.help);
      sports.show(hud.help);
      hud.take(20, ink.H - 206, 184, 206);
      Ink::Dim d(ink, (hero.dead || hero.busted ? sat(1 - hero.deadT * 2.5f) : 1.f) * (1 - hud.sceneA));
      mapNeeds(false);
      chart.radar(s, v, dt, 28 + 84, ink.H - 28 - 84, 84, narrow ? 0.f : ink.dim);
      gps.draw(chart.route, chart.wayAt, s.pos, !narrow && !hud.help && !missions.talking());
      if (!trouble.want) stamps.show(dt);
    }
    if (play && places.dark() > 0) ink.box(0, 0, ink.W, ink.H, 0, Ink::C(0x000000, places.dark()));
    if (play && missions.roll > 5 && !missions.talking()) credits(missions.roll - 5);
    if (play) {
      if (ink.blank.empty()) net.talk();
      saves.mark();
      hud.ending();
    }
    if (tape && squirrelReplay.on) squirrelReplay.overlay();
    else {
      if (tape) hud.tape(replay, dt);
      if (play || tape) clipPage.corner(dt, tape);
    }
    if (!play && !tape && !(trouble.want && (trouble.street || named()))) draw(s, dt);  // on the title too
    ink.flush();
    clipPage.paint(fb, pw, ph);
  }
};
static Front front;
void Rivals::front_(int veh, uint32_t gen) { front.tally.takenVeh = veh, front.tally.takenGen = gen; }
static int skyOption() { return front.sky; }
// What the server adds up for him and, without his name, for the city. Its FIELDS.md has the names and limits; the older one skips what it does not know.
static std::string firsts() {
  if (!Cards::here()) return "";
  const auto &b = stamps.book;
  const auto whole = [](double v, double most) { return (long long)std::clamp(v, 0., most); };
  const auto row = [&](const char *k, const double *v, int n) {
    while (n && v[n - 1] < 1) n--;
    std::string o = fmt(",\"%s\":[", k);
    for (int i = 0; i < n; i++) o += fmt(i ? ",%lld" : "%lld", whole(v[i], 1e9));
    return o + "]";
  };
  return fmt(",\"swum\":%lld,\"cycled\":%lld,\"bus\":%lld,\"red\":%lld,\"poles\":%d,\"fish\":%d,\"nights\":%d", whole(b.swum, 1e10), whole(b.cycled, 1e10), whole(b.bus, 1e10), whole(b.lights, 1e9), b.poles, b.fish, b.nights) +
         fmt(",\"highest\":%.2f,\"jump\":%.2f,\"streets\":%d,\"streetTotal\":%d,\"stamps\":%d", b.highest, std::min(front.tally.air, 60.f), stamps.driven, stamps.named, stamps.count) +
         row("vehicles", b.driving, VK_N) + row("stations", b.dial, 96);
}
void Net::report(bool file, bool now) {
  if (!saves.away) return;  // the numbers of a game alone are nobody's business
  if (now) front.tally.cashWas += casino.refund();
  const Tally &q = front.tally;
  say(fmt("{\"t\":\"stats\",\"stats\":{\"cash\":%ld,\"karma\":%d,\"earned\":%ld,\"jobs\":%d,\"combo\":%ld,\"crashes\":%d,\"deeds\":%d", hero.cash, (int)karma.v, q.earned, __builtin_popcountll(missions.done), (long)sk8.best, q.crashes, karma.deeds) + firsts() + "}}");
  if (!file || (saves.busy && !now)) return;
  saveT = clock;
  auto &l = saves.tag.ids;
  const std::string base = bases(), to = id();
  if (l.size() > 7) l.erase(l.begin() + 1);  // the first is what the server has for certain
  l.push_back(to);
  if (now) saves.flush(true);
  else saves.put(true, true);
  sent.push_back({to, Saves::text(saves.held)});
  if (sent.size() > 8) sent.pop_front();
  const std::string m = "{\"t\":\"save\",\"id\":\"" + to + "\",\"base\":" + base + ",\"text\":" + Js::quote(sent.back().second) + "}";
  if (now) say(m);
  else out = m;
}
// ---- between the running game and the file ------------------------------------
// take() reads everything SaveData knows out of the modules, apply() puts it back: he stands outside home, healthy and unknown to the police, and the phone is
// about to ring. What a job was in the middle of is not kept.
Options Saves::wishes() {
  Options d;
  d.music = snd.music;
  for (int i = 0; i < 3; i++) d.vol[i] = snd.vol[i];
  d.shake = front.shake;
  d.invert = front.invert;
  d.sharp = front.sharp;
  d.full = front.whole != front.turn;
  d.hide = chart.off, d.quiet = chart.quiet;
  d.updates = update.ask;
  d.turns = Gps::on;
  d.gain = front.gain;
  d.sky = front.sky;
  d.mute = ears.mute;
  d.view[0] = cam.mode;
  d.view[1] = mcam.mode;
  d.arcade = !sim.on;
  d.stick = sim.manual;
  d.seen = estate.seen;
  d.wide = clips.wide, d.unsigned_ = !clips.mark, d.uncued = !clips.cue, d.clip = clips.secs;
  return d;
}
void Saves::options(const Options &d) {
  snd.music = d.music;
  for (int i = 0; i < 3; i++) snd.vol[i] = d.vol[i];
  front.shake = d.shake;
  front.invert = d.invert;
  front.sharp = d.sharp;
  front.turn = d.full != front.whole;
  chart.off = d.hide & Chart::CAN, chart.quiet = d.quiet & chart.off;
  update.ask = d.updates;
  Gps::on = d.turns;
  front.gain = d.gain;
  front.sky = d.sky;
  ears.mute = d.mute;
  cam.mode = std::min(d.view[0], 2);
  mcam.mode = d.view[1];
  sim.on = !d.arcade;
  sim.manual = d.stick;
  estate.seen = d.seen;
  clips.wide = d.wide, clips.mark = !d.unsigned_, clips.cue = !d.uncued, clips.secs = d.clip;
  hud.seeded = false;
}
void Saves::front_(const SaveData &d) { front.sun(d); }
std::array<long, 16> Saves::marks() const {
  long w = 0;
  for (int k : missions.wanted) w |= 1L << k;
  return {(long)missions.done,
          missions.bought,
          (long)missions.owns.size(),
          (long)missions.beaten,
          (long)missions.raced,
          (long)(missions.best * 100),
          w,
          places.tapes + stamps.count * 100L + stamps.book.eaten * 10000L,
          places.jumps,
          places.spent,
          gigs.rides + gigs.drops * 100000L,
          (estate.veil[0] << 20) + estate.moved * 2 + estate.asked,
          burgle.sum(),
          bank.has[0] ^ bank.has[1] << 5 ^ bank.days,
          sports.sum() ^ highScore.best[0] ^ (highScore.best[1] << 1),
          stories.changes * 0x1000003L + (long)(work.last & 0xffffff) ^ (long)(gear.owned * 3 + gear.worn + gear.with * 5 + gear.armHome[1] * 7 + gear.armHome[2] * 11 + gear.armHome[3] * 13 & 0xffffff) ^ (long)(cards.have * 0x9e3779b97f4a7c15ull >> 40)};
}
SaveData Saves::take() const {
  SaveData d;
  d.title = held.title, d.born = held.born;
  if (away) d.city = city();
  const Missions &M = missions;
  const Tally &q = front.tally;
  d.jobs = M.done;
  d.cash = hero.cash + speedway.owed();
  d.weapon = hero.weapon;
  d.armor = hero.armor;
  d.guns = 0;
  for (int i = 0; i < WP_N; i++) d.armHome |= (uint64_t)gear.armHome[i] << i, d.shotsHome[i] = gear.shotsHome[i];
  for (int i = 0; i < WP_N; i++) {
    d.guns |= (uint64_t)hero.has[i] << i;
    d.ammo[i] = hero.ammo[i];
  }
  d.rides = M.owns, d.dress = M.dress, d.dress.resize(d.rides.size());
  d.pick = (int)M.pick;
  d.bought = M.bought;
  d.outfit = shopping.outfit, d.hair = shopping.hair, d.person = shopping.me;
  d.karma = karma.v, d.prayed = deeds.prayed, d.shiftDay = work.day, d.shifts = work.shifts, d.shiftLast = (double)work.last, d.deeds = karma.deeds, d.food = karma.box, d.owned = gear.owned, d.worn = gear.worn | (gear.here(Gear::DECK) ? Gear::FIRST : 0), d.with = gear.with, d.cards = cards.have, d.sip = thingsPage.sip, d.fairDay = fair.wonDay, d.fairWon = fair.won[0] | fair.won[1] << 1 | fair.won[2] << 2;
  d.gigStars = gigs.rating, d.gigRides = gigs.rides, d.gigDrops = gigs.drops, d.gigPaid = gigs.earned, d.busCoin = riding.coin;
  std::copy(trades.done, trades.done + Trades::KINDS, d.trades), std::copy(trades.care, trades.care + Trades::KINDS, d.tradeCare), d.tradePaid = trades.earned;
  d.oval = speedway.best, d.ovalDay = speedway.day, d.ovalRuns = speedway.starts, d.ovalWins = speedway.wins, d.ovalTop = speedway.top, d.ovalEight = speedway.ahead8;
  std::copy(sports.kept, sports.kept + Sports::KEEP, d.sport);
  std::copy(highScore.best, highScore.best + 2, d.cabinet);
  std::copy(bank.has, bank.has + 2, d.bank), std::copy(bank.grown, bank.grown + 2, d.bankNew), std::copy(bank.week, bank.week + Bank::WEEK, d.bankWeek);
  d.bankEver = bank.ever, d.bankOwn = bank.own, d.bankReal = bank.real, d.bankRest = bank.rest, d.bankLuck = bank.luck, d.bankDays = bank.days;
  d.tales = stories.save();
  burgle.save(d.loot, d.bare), d.nights = burgle.nights, d.watch = burgle.guard.day;
  d.homes = estate.deeds, d.moved = estate.moved, d.settled = estate.asked, std::copy(estate.veil, estate.veil + 2, d.veil);
  d.gone = M.giftGone;
  d.asked = M.pitched;
  for (int k : M.wanted) d.list |= 1ull << k;
  d.races = M.raced;
  d.spots = M.beaten;
  d.lap = M.best;
  for (int i = 0; i < TAPE_N; i++) d.tapes |= (uint64_t)places.tape[i] << i;
  for (int i = 0; i < JUMP_N; i++) d.jumps |= (uint64_t)places.jump[i] << i;
  d.score = sk8.score;
  d.combo = sk8.best;
  d.skated = sk8.spots;
  d.hour = gEnv.live ? held.hour : replay.on && hour >= 0 ? hour : gEnv.hour;  // among others the clock is everybody's
  d.day = gEnv.live ? held.day : gEnv.day;
  d.book = stamps.book, d.book.kept = true;
  d.secs = q.secs;
  std::copy(q.way, q.way + 4, d.way);
  d.earned = q.earned;
  d.stolen = q.stolen;
  d.crashes = q.crashes;
  d.wrecks = q.wrecks;
  d.cruisers = q.cruisers;
  d.armour = q.armour;
  d.birds = q.birds;
  d.army = q.army;
  d.busts = q.busts;
  d.wipes = q.wipes;
  d.air = q.air;
  d.top = q.top;
  for (int i = 0; i < Hud::L_N; i++) {
    d.known |= (uint64_t)hud.book[i].done << i;
    d.told[i] = hud.book[i].told;
  }
  d.coach[0] = hud.hint;
  d.coach[1] = (int)hud.did;
  d.coach[2] = (int)std::min(99.f, hud.prompts);
  d.pinned = gDash.pinOn;
  d.edge = edge.told;
  d.pin[0] = gDash.pin.x;
  d.pin[1] = gDash.pin.z;
  d.mend();
  return d;
}
void Saves::apply(const SaveData &d) {
  Missions &M = missions;
  if (hero.mode == PM_ENTER) player.stopEnter();
  if (hero.veh >= 0) {
    cars.v[hero.veh].driver = DR_NONE;
    cars.v[hero.veh].in = VehCtl();
  }
  M.clean();
  M.cur = -1;
  M.story = M.rerun = M.face = M.fresh = M.enter = false;
  M.after = nullptr;
  M.failed = M.save.m = -1;
  M.failT = M.restT = 0;
  M.call.clear();
  M.callT = 2.5f;
  M.awake = 0;
  M.roll = -1;
  M.dawn = 24;
  for (auto &a : M.act) a.on = false;
  for (auto &a : M.host) a.on = false;
  M.race = Race();
  M.done = M.told = (uint32_t)d.jobs;
  M.bought = d.bought;
  karma.set(d.karma);
  karma.deeds = d.deeds;
  deeds.reset(d.prayed, d.food);
  work.day = d.shiftDay, work.shifts = d.shifts, work.last = (long long)d.shiftLast;
  std::copy(d.bank, d.bank + 2, bank.has), std::copy(d.bankNew, d.bankNew + 2, bank.grown), std::copy(d.bankWeek, d.bankWeek + Bank::WEEK, bank.week);
  bank.ever = d.bankEver, bank.own = d.bankOwn, bank.real = d.bankReal, bank.rest = d.bankRest, bank.luck = d.bankLuck, bank.days = d.bankDays, bank.seen = false;
  stamps.load(d.book);
  gear.set(d.owned, d.worn, d.with), cards.reset(d.cards), thingsPage.sip = d.sip;
  fair.wonDay = d.fairDay;
  for (int i = 0; i < 3; i++) fair.won[i] = d.fairWon >> i & 1;
  weather.jump = true;
  shopping.me = d.person;
  shopping.dress(d.outfit, d.hair);
  gigs.reset(d.gigStars, d.gigRides, d.gigDrops, d.gigPaid);
  riding.coin = d.busCoin;
  trades.reset(d.trades, d.tradeCare, d.tradePaid);
  speedway.best = d.oval, speedway.day = d.ovalDay, speedway.starts = d.ovalRuns, speedway.wins = d.ovalWins, speedway.top = d.ovalTop, speedway.ahead8 = d.ovalEight;
  sports.reset(d.sport);
  highScore.on = false;
  std::copy(d.cabinet, d.cabinet + 2, highScore.best);
  stories.load(d.tales);
  handset.loadMail();
  if (Cards::here()) stamps.remember(d);
  M.pitched = d.asked;
  M.raced = (uint32_t)d.races;
  M.beaten = (uint32_t)d.spots;
  M.best = d.lap;
  M.wanted.clear();
  for (auto &q : LIST)
    if (d.list >> q.kind & 1) M.wanted.push_back(q.kind);
  if (M.gift.i >= 0 && cars.v[M.gift.i].on && cars.v[M.gift.i].gen == M.gift.gen) cars.remove(M.gift.i);
  M.gift = Missions::Slot();
  M.owns = d.rides, M.dress = d.dress, M.dress.resize(M.owns.size()), M.bought_.clear();
  M.pick = d.rides.empty() ? 0 : (size_t)d.pick;
  M.garage = d.rides.empty() ? (int)VK_SPORT : d.rides[M.pick].first;
  M.garageCol = d.rides.empty() ? 0xd8201a : d.rides[M.pick].second;
  M.giftGone = d.gone && d.rides.empty();
  places.tapes = places.jumps = places.rage = 0;
  for (int i = 0; i < TAPE_N; i++) places.tapes += places.tape[i] = d.tapes >> i & 1;
  for (int i = 0; i < JUMP_N; i++) places.jumps += places.jump[i] = d.jumps >> i & 1;
  for (float &b : places.back) b = 0;
  places.coins.clear();
  places.spray = places.fly = -1;
  places.dipT = places.landT = -1;
  places.dipDo = nullptr;
  places.freebie = places.camOn = places.wasUp = false;
  places.rageT = 0;
  places.rageSum = 0;
  police.clear();
  hero.dead = hero.busted = false;
  hero.deadT = hero.heat = hero.aim = 0;
  hero.hp = hero.stamina = 1;
  hero.cash = d.cash;
  hero.armor = d.armor;
  hero.weapon = d.weapon;
  for (int i = 0; i < WP_N; i++) {
    gear.armHome[i] = i && d.armHome >> i & 1 && !(d.guns >> i & 1), gear.shotsHome[i] = d.shotsHome[i];
    hero.has[i] = d.guns >> i & 1;
    hero.ammo[i] = d.ammo[i];
  }
  if (d.deeds > 0 && !gear.has(Gear::ROSE)) gear.give(Gear::ROSE);  // from before there were any. After the weapons, which take room
  sk8.cb = Combo();
  sk8.score = d.score;
  sk8.best = d.combo;
  sk8.spots = d.skated;
  sk8.recent.clear();
  gEnv.hour = d.hour;
  Tally &q = front.tally;
  q = Tally();
  q.secs = d.secs;
  std::copy(d.way, d.way + 4, q.way);
  q.earned = d.earned;
  q.cashWas = d.cash;
  q.stolen = d.stolen;
  q.crashes = d.crashes;
  q.wrecks = d.wrecks;
  q.cruisers = d.cruisers;
  q.armour = d.armour;
  q.birds = d.birds;
  q.army = d.army;
  q.wave = army.waves;
  q.shot = police.heli.down;
  q.busts = d.busts;
  q.wipes = d.wipes;
  q.air = d.air;
  q.top = d.top;
  gDash.big.clear();
  gDash.line.clear();
  gDash.bigT = gDash.lineT = gDash.tipT = 0;
  gDash.pinOn = d.pinned;
  edge.told = d.edge;
  gDash.pin = {d.pin[0], 0, d.pin[1]};
  for (int i = 0; i < Hud::L_N; i++) {
    hud.book[i].done = d.known >> i & 1;
    hud.book[i].told = d.told[i];
    hud.book[i].at = -999;
  }
  hud.lesson = -1;
  hud.hint = d.coach[0];
  hud.did = (unsigned)d.coach[1];
  hud.prompts = d.coach[2];
  hud.hintT = hud.hintDone = 0;
  hud.cash = hud.cashFrom = (double)d.cash;
  hud.gain = 0;
  hud.shown = (double)d.score;
  hud.weapWas = d.weapon;
  hud.starsWas = 0;
  hud.seeded = false;
  burgle.restore(d.loot, d.bare), burgle.nights = d.nights, burgle.guard.day = d.watch;
  estate.moved = d.moved, estate.asked = d.settled;
  std::copy(d.veil, d.veil + 2, estate.veil);  // none yet: ring() makes one
  estate.restore(d.homes);
  estate.wake();
}
