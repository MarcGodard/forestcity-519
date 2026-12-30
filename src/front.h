// ============================================================================
//  23. FRONT END
//      The title over a flight through the city, the pause menu with its
//      pages, the options and the count of what the player has been up to.
//      Everything works from the keyboard and with the mouse.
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
  enum Page { HOME, KEYS, OPTIONS, STATS, CHART, ONLINE, CLIPS, UPDATE, PERSON, WHEEL, BANK, GAMES, PHONE, THINGS, CUSTOM, TALES, ASK, SENT, WRONG, VIEWS } page = HOME;
  int sel = 0, opt = 0, tab = GU_FOOT;
  bool above = false;  // sel counts the row of a new version, which comes on top while he is choosing: see onTop()
  float t = 0, pageT = 0;
  bool travel = false;  // to cities().at
  bool renew = false;   // closes to put in the new version
  bool quit = false, title = true, direct = false, asked = false;
  Tally tally;  // asked: QUIT in the middle of a game wants a second press. direct: the map was opened from the game and closes back into it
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
  float legT = 0;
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
    legT += dt;
    if (leg < 0 || legT >= L[leg].len) {
      leg = (leg + 1) % (int)L.size();
      legT = 0;
      const Leg &l = L[leg];
      focus = {(l.e0.x + l.a0.x) * .5f, 0, (l.e0.z + l.a0.z) * .5f};
      gEnv.hour = gTown.on ? startHour : l.hour;
      W.stream(focus, {0, 0, 0}, true);
    }
    const Leg &l = L[leg];
    float u = legT / l.len, w = u + .06f * sinf(u * TAU);
    View v;
    v.eye = lerp(l.e0, l.e1, w);
    v.at = lerp(l.a0, l.a1, w) + vec3{0, 1.2f * sinf(t * .5f), 0};
    v.fov = l.fov;
    v.roll = .012f * sinf(t * .37f);
    v.fade = sat(legT * 1.5f) * sat((l.len - legT) * 1.8f);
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
    static const std::vector<int> all{19, 1, 2, 3, 4, 5, 6, 7, 8, 9, 20, 10, 11, 12, 21, 13, 14, 15}, loud{16, 17, 18, 0};
    return sound ? loud : all;
  }
  void option(int i, int d) {
    float H[] = {6.2f - dusk() * 1.2f, 9.2f, 12.5f, 16 + dusk() * .5f, 18.4f + dusk(), 21.3f, .5f};
    if (gTown.on) {
      const vec2 l = Env::daylight(dateNow());
      H[0] = l.x + .2f, H[1] = std::max(9.2f, l.x + 1.4f), H[3] = std::min(16.f, l.y - 2.4f), H[4] = l.y - .8f, H[5] = std::max(21.3f, l.y + 1.6f);
    }
    if (!d) d = 1;
    if (gEnv.live && i >= 4 && i <= 6) return;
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
           : i == 15 ? "SHOW ME"
           : i == 19 ? "SET IT UP"
           : i == 20 ? whole ? "ON" : "OFF"
           : i == 21 ? views.vr && views.three ? "BOTH ON" : views.vr ? "HEADSET ON" : views.three ? "THREE SCREENS" : "SET IT UP"
           : i >= 16 ? snd.vol[i - 16] ? fmt("%d %%", snd.vol[i - 16] * 10) : "OFF"
           : i == 14 ? !report.able() ? "NOT IN THIS BUILD" : report.telling() ? "ON" : "OFF"
           : i == 13 ? Gps::on ? "ON" : "OFF"
           : i == 12 ? rims.cur ? "SET IT UP" : rims.n ? "NEW: SET IT UP" : "NONE FOUND"
           : i == 10 ? !update.able() ? "NOT IN THIS BUILD" : update.ask ? "ON" : "OFF"
           : i == 9 ? sharp == 1 ? "SHARP" : sharp ? "FAST, SOFTER" : "SMOOTH"
           : i == 8 ? !sim.on ? "ARCADE: AUTOMATIC" : sim.manual ? "MANUAL" : "AUTOMATIC"
           : sky == 2 && gEnv.white > .5f ? "SNOW"
                    : S[sky];
  }

  // ---- handling. Returns what the game should do ----
  enum Act { NOTHING, RESUME };
  struct Spot {
    float x, y, w, h;
    int id;
  };
  std::vector<Spot> spots;  // spots: what the mouse can hit, as drawn last
  std::vector<std::pair<const char *, int>> items() const {
    if (!title) {
      std::vector<std::pair<const char *, int>> o{{"RESUME", 0}, {"MAP", 1}, {"MULTIPLAYER", 11}, {"CLIPS", 12}, {"CHARACTER", 14}, {"GEAR", 16}, {"CONTROLS", 2},
              {"STATS", 3},  {"OPTIONS", 4}, {!asked ? "QUIT" : saves.lost ? "QUIT AND LOSE IT?" : "SAVE AND QUIT?", 5}};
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
    if (update.offer()) o.insert(o.begin(), {"UPDATE", 13});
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
    if (page != HOME && title) return "";
    if (id == 8) {
      Cities &c = cities();
      return c.name[c.at] + (c.at == c.now ? "" : "   ENTER: go there");
    }
    if (id == 11) return net.on() ? (page == HOME ? net.world + ",  " : "") + fmt("%d here", (int)net.guest.size() + 1) : "";  // beside an open page is no room for the name
    if (id == 13) return update.brief();
    if (id == 16) return cards.have && Cards::here() ? fmt("%d of %d cards", cards.count(), Cards::N) : "";
    if (id == 9 || id == 10) return optValue(id == 9 ? 6 : 4);
    if (id == 6) return Saves::line(saves.held);
    if (id == 15 && title) {
      int n = 0;
      for (auto &q : saves.place) n += q.has;
      return !saves.news.empty() ? "See the game of the older version" : fmt("%d of %d places", n, Saves::PLACES);
    }
    if (!asked) return "";
    if (id == 5 && !title)
      return saves.lost          ? "The save file cannot be written on this computer."
             : missions.cur == Missions::GIG ? "This trip ends here. Your money and your stars are saved."
             : missions.cur == Missions::STORY ? "The chapter you are in starts over next time."
             : missions.cur >= 0 ? "The job you are on starts over next time."
             : saves.away ? "Your online game is kept in your account."
                                 : "Next time you start at home, with all you have.";
    return "";
  }
  void go(Page p) {
    if (page == CLIPS) clipPage.close();
    if (page == WHEEL) wheelPage.close();
    if (page == BANK) bank.close();
    if (page == PHONE) friends.close();
    if (page == GAMES) gamesPage.close();
    ask = 0;
    if (p == WHEEL) wheelPage.open();
    if (p == CLIPS) clipPage.open();
    if (p == PHONE) friends.open();
    stories.sure = false;
    if (p == PERSON) personPage.open(), met = true;
    if (p == THINGS) thingsPage.open();
    if (p != ONLINE) account.close();
    else if (!net.token.empty()) net.call();
    page = p;
    pageT = 0;
    opt = 0, sound = false;
    asked = false;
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
  bool staged() const { return page == GAMES || page == PERSON || page == THINGS || page == CUSTOM; }
  const char *pageName(bool pause) const {
    static const char *const N[] = {"pause", "controls", "options", "stats", "map", "multiplayer", "clips", "update", "character", "wheel", "bank", "saved games", "phone", "gear", "custom shop", "stories", "question", "what is sent", "problem", "vr and screens"};
    return pause && !trouble.street ? N[page] : "";
  }
  void openTrouble(bool play) {  // not go(): the page under it stays as it is
    trouble.play = play, trouble.page = page;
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
  int over() const {
    for (auto &s : spots)
      if (mouse.x >= s.x && mouse.x < s.x + s.w && mouse.y >= s.y && mouse.y < s.y + s.h) return s.id;
    return -1;
  }
  static bool adjustable(int id) { return id == 8 || id == 9 || id == 10; }
  Act steer(Input &in, float dt) {
    pageT += dt;
    const bool mv = moved, rc = right;
    bool ck = click;
    const float wh = wheel;
    moved = click = right = false;
    wheel = 0;
    bool ok = in.hit[K_OK] || (in.hit[K_OLLIE] && page != CHART) || in.hit[K_ACT] * (page != CHART),
         esc = in.hit[K_PAUSE] || (page != HOME && page != CHART && in.hit[K_HELP]);
    int dy = in.hit[K_DOWN] - in.hit[K_UP], dx = in.hit[K_RIGHT] - in.hit[K_LEFT];
    Act act = NOTHING;
    if (in.hit[K_MUSIC]) option(0, 1);
    int at = over();
    if (page == CHART) {
      chart.leaps = cards.whole() && !gEnv.live && !title;
      if (Beam::keys(in) && gTown.on && !title && !settle) {
        in.hit[K_T] = false;
        if (const char *no = chart.armed ? nullptr : Beam::why()) chart.flash = no, chart.flashT = 0, snd.play(SX_CLICK, .6f, 0, .7f);
        else chart.armed = !chart.armed, tick_(chart.armed ? 1.7f : 1.1f);
      }
      if (chart.armed && in.hit[K_PAUSE]) return chart.armed = false, tick_(1.1f), NOTHING;
      if (esc || in.hit[K_METHOD] || in.hit[K_HELP]) {
        tick_(1.3f);
        const int was = settle;
        if (settle) settle = 0, estate.asked = true;
        if (was == 1 && meet()) return NOTHING;
        if (direct) return RESUME;
        go(HOME);
        return NOTHING;
      }
      if (in.hit[K_T] && transit.on && !settle) busPage.toggle(), tick_();
      if (in.hit[K_RESET]) {
        chart.look = {hero.p.x, hero.p.z};
        chart.cur = {ink.W * .5f, ink.H * .5f};
      }
      vec2 m{in.across(), -in.along()};
      if (in.pad) {  // the stick moves the land under a cursor in the middle, up and down on the cross send it to the switches of the legend
        m = {in.lx, -in.ly};
        if (len(m) > 0 || dx || in.down[K_ACT] || in.down[K_Q] || in.hit[K_RESET]) chart.pick = 0;
        if (dy) chart.next(dy), tick_();
        chart.cur = chart.picked();
      }
      int s = chart.steer(dt, m, (float)(in.down[K_ACT] - in.down[K_Q]), wh, mouse, mv, press, ck, in.hit[K_OK] || in.hit[K_OLLIE]);
      if (chart.beamed) {
        chart.beamed = false;
        if (!Beam::why()) return beam.begin(chart.beamTo), RESUME;
      }
      if (s) snd.play(SX_CLICK, .5f, 0, s == 1 ? 1.2f : .8f);
      chart.rowAt(chart.cur) ? void(estate.aim = {}) : estate.point(chart.view().back(chart.cur), chart.mag);
      if (gTown.on && (in.hit[K_HORN] || (rc && settle))) {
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
      // A click on the end arrows is the same as A/D, even before a hover event.
      if (ck && at >= 0 && at < n && adjustable(it[at].second)) {
        const float u = mouse.x - stepLeft();
        if ((u >= 0 && u < 34) || u >= stepWidth() - 34) {
          sel = at;
          asked = ck = false;
          dx = u < 34 ? -1 : 1;
        }
      }
      if (dx && it[std::min(sel, n - 1)].second == 8) {
        Cities &c = cities();
        c.at = (c.at + dx + (int)c.file.size()) % (int)c.file.size();
        tick_();
      }
      if (const int k = it[std::min(sel, n - 1)].second; dx && (k == 9 || k == 10)) option(k == 9 ? 6 : 4, dx);
      if (dy) {
        sel = (sel + dy + n) % n;
        asked = false;
        tick_();
      }
      if (mv && at >= 0 && at < n && at != sel) {
        sel = at;
        asked = false;
        tick_();
      }
      sel = std::min(sel, n - 1);
      if (ck && at >= 0 && at < n) {
        asked = asked && at == sel;
        sel = at;
        ok = true;
      }
      if (esc && !title) return RESUME;
      if (esc) asked = false;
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
          default:
            quit = title || asked;
            asked = true;
        }
      }
      return act;
    }
    if (page == ASK) {
      if (esc) return later = true, go(HOME), tick_(1.3f), NOTHING;
      if (dy || dx) opt = opt < 0 ? dy + dx < 0 : opt ^ 1, tick_();
      if (mv && at >= 300 && at < 302) opt = at - 300;
      if (ck && at >= 300 && at < 302) opt = at - 300, ok = true;
      in.down[K_OLLIE] = false;
      if (ok && opt >= 0) report.choose(opt == 0), go(HOME), tick_(1.8f);
      return NOTHING;
    }
    if (page == WRONG) {
      in.down[K_OLLIE] = false;
      if (!trouble.steer(dx, dy, in.hit[K_OK], in.hit[K_PAUSE], ck && at >= 400 ? at - 400 : -1, mv && at >= 400 ? at - 400 : -1)) return NOTHING;
      page = (Page)trouble.page, pageT = 0;
      return trouble.play ? RESUME : NOTHING;
    }
    if (page == SENT && dx) crashTab = !crashTab, tick_();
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
      const bool out = customShop.steer(in, dx, dy, ok, esc, ck, mv, press, mouse, at, wh, dt);
      tally.cashWas += hero.cash - had;
      if (!out) return NOTHING;
      tick_(1.3f);
      in.down[K_OLLIE] = false;
      go(HOME);
      return RESUME;
    }
    if (page == THINGS) {
      bool out = false;
      if (in.hit[K_HARD]) esc = true;
      if (thingsPage.steer(dx, dy, in.hit[K_Q], ok, esc || (ck && at == 99), ck && at >= 400 ? at - 400 : -1, mv && at >= 400 ? at - 400 : -1, mouse.x, dt)) go(HOME), tick_(1.3f), out = direct;
      in.down[K_OLLIE] = false;
      return out ? RESUME : NOTHING;
    }
    if (page == CLIPS) {
      const bool out = clipPage.steer(dx, dy, (float)(in.down[K_RIGHT] - in.down[K_LEFT]), ok, esc || (ck && at == 99), ck && at >= 400 ? at - 400 : -1, mv && at >= 400 ? at - 400 : -1, dt);
      if (out) go(HOME), tick_(1.3f);
      return out && direct ? RESUME : NOTHING;
    }
    if (page == TALES) {
      const bool pin = gDash.pinOn;
      if (!stories.steer(dy, ok, esc || (ck && at == 99), ck && at >= 400 && at < 500 ? at - 400 : -1, mv && at >= 400 && at < 500 ? at - 400 : -1)) return NOTHING;
      in.down[K_OLLIE] = false;
      if (direct || (ok && !esc) || pin != gDash.pinOn) return go(HOME), RESUME;
      go(HOME), tick_(1.3f);
      return NOTHING;
    }
    if (page == PHONE) {
      if (friends.steer(dx, dy, ok, esc || (ck && at == 99), ck && at >= 400 ? at - 400 : -1, mv && at >= 400 ? at - 400 : -1)) {
        if (direct) return RESUME;
        go(ONLINE), tick_(1.3f);
      }
      return NOTHING;
    }
    if (page == BANK) {
      const long had = hero.cash;
      const bool out = bank.steer(dx, dy, ok, esc || (ck && at == 99), ck && at >= 400 ? at - 400 : -1, mv && at >= 400 ? at - 400 : -1);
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
      go(HOME);
      return NOTHING;
    }
    if (page == WHEEL) {
      if (wh != 0) wheelPage.top -= (int)(sgn(wh) * std::max(1.f, fabsf(wh) / 30));  // draw() keeps it within the list
      if (wheelPage.steer(dx, dy, ok, esc || (ck && at == 99), ck && at >= 400 ? at - 400 : -1, mv && at >= 400 ? at - 400 : -1, mouse.x < wheelPage.half)) go(OPTIONS), opt = 12, tick_(1.3f);
      return NOTHING;
    }
    if (page == VIEWS) {
      if (viewsPage.steer(dx, dy, ok, esc || (ck && at == 99), ck && at >= 400 ? at - 400 : -1, mv && at >= 400 ? at - 400 : -1, mouse.x < viewsPage.half)) go(OPTIONS), opt = 14, tick_(1.3f);
      return NOTHING;
    }
    if (page == STATS && Cards::here()) {
      if (dx || dy) opt = !opt, tick_();
      if (wh) opt = wh < 0;
      if (ck && (at == 101 || at == 102)) opt = at - 101, tick_();
    }
    if (page == KEYS) {
      if (dx) {
        tab = (tab + dx + GU_N) % GU_N;
        tick_();
      }
      if (ck && at >= 100 && at < 100 + GU_N) {
        tab = at - 100;
        tick_();
      }
    }
    if (page == OPTIONS) {
      const auto &row = optRows();
      const int n = (int)row.size();
      if (dy) {
        opt = (opt + dy + n) % n;
        tick_();
      }
      if (mv && at >= 200 && at < 200 + n) opt = at - 200;
      if (dx)
        option(row[opt], dx);
      else if (ok)
        option(row[opt], 1);
      else if (ck && at >= 200 && at < 200 + n) {
        opt = at - 200;
        option(row[opt], mouse.x < valueX ? -1 : 1);
      }
      if (page != OPTIONS) return NOTHING;  // the ENTER that opened a page does not close it
    }
    if (page == UPDATE) {
      const auto r = renewal();
      const int n = (int)r.size();
      opt = std::min(opt, std::max(0, n - 1));
      if (dy && n) opt = (opt + dy + n) % n, tick_();
      if (mv && at >= 300 && at < 300 + n) opt = at - 300;
      const bool hit = ck && at >= 300 && at < 300 + n;
      if (hit) opt = at - 300;
      if (n && (hit || ok)) {
        tick_(1.8f);
        const int k = r[opt].id;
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
      if (pads.on)  // letters need a keyboard, everything else goes with a pad too
        if (const int k = in.hit[K_PAUSE] ? 53 : in.hit[K_OK] ? 36 : dy > 0 ? 125 : dy < 0 ? 126 : 0) account.key(k, true, nullptr), account.key(k, false, nullptr), tick_(1.3f);
      opt = 0;
      return NOTHING;
    }
    if (page == ONLINE) {
      if (net.phase != Net::LOBBY) ask = 0;
      if (ask && (esc || (ck && at == 99))) return ask = opt = 0, tick_(1.3f), NOTHING;
      const auto r = online();
      const int n = (int)r.size();
      opt = std::min(opt, std::max(0, n - 1));
      if (dy && n) opt = (opt + dy + n) % n, tick_();
      if (mv && at >= 300 && at < 300 + n) opt = at - 300;
      const bool hit = ck && at >= 300 && at < 300 + n;
      if (hit) opt = at - 300;
      if (n && (hit || ok)) {
        tick_(1.8f);
        const int k = r[opt].id;
        if (k >= 100) {
          going = k - 100, net.bring = false;
          if (net.first()) ask = 1, opt = 0;
          else net.join(going);
        } else if (k == 10 || k == 11) ask = opt = 0, net.bring = k == 10, net.join(going);
        else if (k == 12) ask = opt = 0;
        else if (k == 13 || k == 9) ask = k == 9 ? 2 : 3, opt = 0;
        else if (k == 14) ask = opt = 0, net.restart();
        else if (k == 0) net.call();
        else if (k == 1) net.leave();
        else if (k == 2) net.browse();
        else if (k == 3) net.say("{\"t\":\"worlds\"}");
        else if (k == 4) net.signOut(), opt = 0;
        else if (k == 5) net.leave(false);
        else if (k == 6) estate.seen = !estate.seen;
        else if (k == 16) go(PHONE);
        else if (k == 7) net.note.clear(), account.create();
        else if (k == 8) net.note.clear(), account.entry();
      }
    }
    if (page == OPTIONS && sound && (esc || (ck && at == 99))) return sound = false, opt = 0, tick_(1.3f), NOTHING;
    if (esc || (ck && at == 99) || (page != OPTIONS && page != ONLINE && page != UPDATE && page != HOME && ok)) {
      go(HOME);
      tick_(1.3f);
    }
    return NOTHING;
  }
  float valueX = 0;
  bool crashTab = false;  // of the page SENT
  struct Choice {
    std::string name, more;
    int id;
  };
  std::vector<Choice> online() const {  // what can be done on this page now: id 100 and up a world
    std::vector<Choice> o;
    const Choice near{"SEEN NEAR HOME", estate.seen ? "ON: others see you there, friends can visit" : "OFF: others do not see you within a few blocks of home", 6};
    switch (net.phase) {
      case Net::OFF:
        if (net.token.empty()) return {{"CREATE ACCOUNT", "", 7}, {"SIGN IN", "", 8}, near, {"SIGN IN WITH THE BROWSER", "opens forestcity519.ca", 0}};
        return {{"CONNECT", "", 0}, near, {"SIGN OUT", "", 4}};
      case Net::SIGNIN:
        return {{"OPEN THE PAGE AGAIN", "", 2}, {"CANCEL", "", 1}};
      case Net::LOBBY:
        if (ask == 1 && net.has) return {{"PLAY THIS ONE ONLINE", "a copy goes online", 10}, {"KEEP THE ONLINE GAME", "", 11}, {"BACK", "", 12}};
        if (ask == 1) return {{"BRING IT ALONG", "a copy goes online", 10}, {"START FRESH", "a new character", 11}, {"BACK", "", 12}};
        if (ask == 2) return {{"KEEP MY GAME", "", 12}, {"START OVER", "", 13}};
        if (ask == 3) return {{"NO, KEEP IT", "", 12}, {"YES, START OVER", "", 14}};
        for (auto &w : net.worlds) o.push_back({w.name, w.players >= w.max ? "full" : fmt("%d of %d", w.players, w.max), 100 + w.id});
        o.push_back({"LOOK AGAIN", "", 3});
        if (friends.on()) o.push_back({"CONTACTS", friends.brief(), 16});
        o.push_back(near);
        if (net.has) o.push_back({"START OVER", "your online game from the beginning", 9});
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
  static std::vector<Choice> renewal() {
    const Choice site{"OPEN THE WEBSITE", "forestcity519.ca", 2}, no{"NOT NOW", "", 3};
    switch (update.phase) {
      case Update::THERE: return update.here.empty() ? std::vector<Choice>{{"UPDATE NOW", "", 0}, no} : std::vector<Choice>{site, no};
      case Update::LOADING: return {{"CANCEL", "", 1}};
      case Update::SORRY: return {{"TRY AGAIN", "", 0}, site, no};
      default: return {};
    }
  }
  void renewing(float x, float y, float w) {
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "NEW VERSION");
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    const int p = update.phase;
    const std::string s = p == Update::SORRY ? update.word
                          : p == Update::LOADING ? fmt("Loading version %s: %.0f of %.0f MB.", update.version.c_str(), update.share() * update.megabytes(), update.megabytes())
                          : p != Update::THERE ? "Unpacking. The game starts again by itself in a moment."
                                               : "New version " + update.version + " is ready. " + (update.here.empty() ? "Update now? You have " GAME_VERSION ". The game closes and starts again by itself. Your saved games stay." : update.here);
    float yy = y + 88;
    for (auto &l : ink.wrap(FN_BODY, 19, s, w - 60)) ink.text(FN_BODY, 19, x + 28, yy, C(Ink::PAPER), l), yy += 26;
    if (p == Update::LOADING) {
      ink.box(x + 28, yy, w - 56, 14, 7, C(0x24222a));
      ink.box(x + 28, yy, std::max(14.f, (w - 56) * update.share()), 14, 7, C(Ink::CAB));
      yy += 28;
    }
    yy += 22;
    int i = 0;
    for (auto &q : renewal()) {
      const bool on = i == opt;
      ink.box(x + 18, yy - 20, w - 36, 40, 8, C(on ? Ink::CAB : 0x24222a));
      ink.text(FN_CAPS, 19, x + 34, yy + .5f, C(on ? Ink::NIGHT : Ink::PAPER), q.name);
      ink.text(FN_BODY, 17, x + w - 34, yy, C(on ? Ink::NIGHT : Ink::DUST), q.more, 1);
      spots.push_back({x + 18, yy - 21, w - 36, 42, 300 + i++});
      yy += 46;
    }
  }
  // A page of the account: fields, ticks and buttons under each other.
  void form(float x, float y, float w) {
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), account.title());
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    float yy = y + 88;
    for (auto &l : ink.wrap(FN_BODY, 19, account.text(), w - 60)) ink.text(FN_BODY, 19, x + 28, yy, C(Ink::PAPER), l), yy += 26;
    for (auto &l : ink.wrap(FN_BODY, 18, account.note, w - 60)) ink.text(FN_BODY, 18, x + 28, yy, C(account.bad ? 0xff8a6a : Ink::CAB), l), yy += 25;
    yy += 22;
    Ink::Dim dim(ink, account.busy() ? .45f : 1);
    int i = 0;
    for (auto &r : account.rows()) {
      const bool on = i == account.at, field = Account::field(r.id), tick = Account::tick(r.id);
      const vec4 fg = C(on && !field ? Ink::NIGHT : Ink::PAPER);
      if (field) ink.box(x + 18, yy - 20, w - 36, 40, 8, C(0x121016), {0, 0, 0, -1}, on ? 2 : 1, C(on ? Ink::CAB : 0x5a5548));
      else ink.box(x + 18, yy - 20, w - 36, 40, 8, C(on ? Ink::CAB : 0x24222a, tick && !on ? 0 : 1));
      spots.push_back({x + 18, yy - 21, w - 36, 42, 300 + i++});
      if (tick) {
        ink.box(x + 34, yy - 10, 20, 20, 4, C(on ? Ink::CAB : 0x121016), {0, 0, 0, -1}, 2, fg);
        if (account.ticked(r.id)) ink.box(x + 39, yy - 5, 10, 10, 2, fg);
        ink.text(FN_BODY, 19, x + 66, yy, fg, r.name);
      } else
        ink.text(FN_CAPS, field ? 16 : 19, x + 34, yy + .5f, field ? C(Ink::DUST) : fg, r.name);
      if (field) typed(r.id, x + 190, yy, w - 36 - 190, on && !account.busy());
      yy += 46;
    }
  }
  // What is in a field. A password goes to the screen letter by letter, never as a string.
  void typed(int id, float x, float y, float room, bool on) {
    const Secret *q = account.secret(id);
    const char *p = q ? q->b : account.line(id)->data();
    const size_t n = q ? q->n : account.line(id)->size();
    const bool dots = id == Account::PASS && !account.show;
    const auto each = [&](size_t i) { return (p[i] & 0xc0) == 0x80 ? 0.f : dots ? 11.f : ink.width(FN_BODY, 20, std::string(1, p[i])); };
    size_t from = n;
    float w = 0;
    while (from && w + each(from - 1) <= room - 12) w += each(--from);  // the end of it, when it is too long
    for (size_t i = from; i < n; i++) {
      if ((p[i] & 0xc0) == 0x80) continue;
      if (dots) ink.disc(x + 4.5f, y, 4, C(Ink::PAPER));
      else ink.text(FN_BODY, 20, x, y, C(Ink::PAPER), std::string(1, p[i]));
      x += each(i);
    }
    if (on && fmod(Net::real(), 1) < .55) ink.box(x + 1, y - 12, 2, 24, 0, C(Ink::CAB));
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
    if (ask == 2) return "Start over online? Gone would be: " + it + ". Your numbers in the list of players go back to zero. Your account, your player name and your sign-in stay, and so do the games you play alone.";
    if (ask == 3) return "Really start over? You cannot get your online game back.";
    return "Hello, " + net.me + ". Choose a world." + (net.has && !net.broken ? " Your online game: " + it + "." : "") +
           (title || missions.cur < 0 ? "" : missions.cur == Missions::GIG ? " Your trip waits until you are back." : " The job you are on starts over when you are back.");
  }
  void lobby(float x, float y, float w) {
    if (account.open()) return form(x, y, w);
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "THE SAME STREETS, WITH OTHERS");
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    std::string s;
    switch (net.phase) {
      case Net::OFF: s = net.token.empty() ? "You need an account. It is free, and shows how far you have come. While you play, others see your name, and you when you are near them, but not within a few blocks of home. Contacts in the phone of the game always see you on the map, unless you hide from them." : "You are signed in on this computer."; break;
      case Net::CALLING: s = net.farewell.empty() ? "Calling the server ..." : "Signing out ..."; break;
      case Net::CHECKING: s = "One moment ..."; break;
      case Net::SIGNIN: s = "Sign in on the page that has opened in your browser. It must show this code:"; break;
      case Net::LOBBY: s = asking(); break;
      case Net::JOINING: s = "Going there ..."; break;
      case Net::IN: {
        s = "You are in " + net.world + (net.guest.empty() ? ", alone so far." : " with ");
        int n = 0;
        for (auto &g : net.guest)
          if (n++ < 12) s += (n > 1 ? ", " : "") + g.second.name;
        if (n > 12) s += fmt(" and %d more", n - 12);
        if (n) s += ".";
        s += " ENTER on the street lets you say something. The weather is that of London now, by Environment and Climate Change Canada.";
      }
    }
    float yy = y + 88;
    for (auto &l : ink.wrap(FN_BODY, 19, s, w - 60)) ink.text(FN_BODY, 19, x + 28, yy, C(Ink::PAPER), l), yy += 26;
    if (net.phase == Net::SIGNIN) ink.text(FN_STEN, 62, x + 28, yy + 30, C(Ink::CAB), net.code), yy += 84;
    if (!net.note.empty())
      for (auto &l : ink.wrap(FN_BODY, 18, net.note, w - 60)) ink.text(FN_BODY, 18, x + 28, yy, C(net.note.compare(0, 5, "Done.") ? 0xff8a6a : 0x7af08a), l), yy += 25;
    yy += 22;
    int i = 0;
    for (auto &q : online()) {
      const bool on = i == opt;
      ink.box(x + 18, yy - 20, w - 36, 40, 8, C(on ? Ink::CAB : 0x24222a));
      ink.text(FN_CAPS, 19, x + 34, yy + .5f, C(on ? Ink::NIGHT : Ink::PAPER), q.name);
      ink.text(FN_BODY, 17, x + w - 34, yy, C(on ? Ink::NIGHT : Ink::DUST), q.more, 1);
      spots.push_back({x + 18, yy - 21, w - 36, 42, 300 + i++});
      yy += 46;
    }
  }

  // ---- how it looks ----
  static vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
  static void foot(const std::vector<KeyRow> &r) {
    float x = 60, y = ink.H - 36;
    for (auto &e : r) {
      x += ink.keys(x, y, e.k, 13) + 8;
      ink.text(FN_BODY, 16, x, y, C(Ink::PAPER), e.d, -1, Hud::ol(1.6f));
      x += ink.width(FN_BODY, 16, e.d) + 22;
    }
  }
  static constexpr unsigned SILVER = 0xe0ebe6, FOREST = 0x062c23, WHITE = 0xf6faf7, AMBER = 0xffb81c;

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
    ink.fit(FN_CAPS, 123, x + h * 1.2f, y, C(SILVER), "FOREST CITY", room - h * 1.2f, -1, f);
  }

  static float titleX() { return std::min(60.f, ink.W * .07f); }
  static float titleWidth() { return std::min(496.f, ink.W - 2 * titleX()); }
  static float stepWidth() { return titleWidth() * .52f; }
  static float stepLeft() { return titleX() + titleWidth() - stepWidth() - 9; }
  void titleMenu() {
    const auto it = items();
    const float x = titleX(), w = titleWidth();
    const bool offer = update.offer();
    const float gap = 12, row = std::min(59.f, (ink.H - 308 - gap) / (it.size() + !offer));
    {
      Ink::Dim d(ink, smooth(0, .4f, t));
      logo(x, 119, std::min(ink.W - 2 * x, 654.f));
      ink.box(x, 196, 44, 3, 1, C(SILVER));
      Ink::Fx f;
      f.track = .115f;
      ink.fit(FN_CAPS, 19, x + 57, 198, C(WHITE), gTown.on ? upper(cities().name[cities().now]) : "MIDTOWN MANHATTAN", w - 57, -1, f);
    }
    for (int i = 0; i < (int)it.size(); i++) {
      const int id = it[i].second;
      const bool on = i == sel;
      const bool fresh = id == 13;  // a new version: the one amber thing on this page, a little apart and breathing, so that nobody takes it for one more setting
      const float y = 247 + (fresh ? 0 : gap + row * (i + !offer)), mid = y + (row - 5) * .5f;
      const vec4 fg = C(fresh ? Ink::NIGHT : on ? FOREST : WHITE);
      Ink::Dim d(ink, smooth(.22f + i * .04f, .46f + i * .04f, t));
      if (fresh) {
        const float b = .5f + .5f * sinf(t * 2.6f), o = 3 + 4 * b;
        ink.box(x - o, y - o, w + 2 * o, row - 5 + 2 * o, 5 + o, C(AMBER, .16f + .20f * b));
        if (on) ink.box(x - 3, y - 3, w + 6, row + 1, 8, C(WHITE));
        ink.box(x, y, w, row - 5, 5, C(on ? 0xffd15c : AMBER));
      } else
        ink.box(x, y, w, row - 5, 5, on ? C(SILVER) : C(FOREST, .86f));
      const std::string detail = note(id);
      const float label = std::min(w * .43f, ink.width(FN_CAPS, 26, it[i].first));
      ink.fit(FN_CAPS, 26, x + 19, mid, fg, it[i].first, label);
      if (adjustable(id)) {
        const float l = stepLeft(), sw = stepWidth();
        ink.box(l, mid - 17, sw, 34, 4, C(on ? FOREST : WHITE, on ? .10f : .09f));
        ink.fit(FN_BODY, 18, l + sw * .5f, mid, fg, detail, sw - 66, 0);
        for (float dir : {-1.f, 1.f})
          ink.icon(IC_CHEV, l + sw * .5f + dir * (sw * .5f - 17), mid, 13, on ? fg : C(SILVER), Ink::Fx(), dir * PI / 2);
      } else if (!detail.empty())
        ink.fit(FN_BODY, 19, x + w - 19, mid, on || fresh ? fg : C(0xd1d8df), detail, w - label - 52, 1);
      else if (on)
        ink.icon(IC_CHEV, x + w - 27, mid, 17, fg, Ink::Fx(), PI / 2);
      spots.push_back({x, y, w, row - 5, i});
    }
  }
  void column(float x, float y, float a) {
    Ink::Dim d(ink, a);
    auto it = items();
    float yy = y;
    const float row = std::min(50.f, (ink.H - 62 - y) / it.size()), z = std::min(36.f, row * .92f), hb = std::min(56.f, row * 1.1f);
    for (int i = 0; i < (int)it.size(); i++) {
      const std::string small = note(it[i].second);
      bool on = i == sel && page == HOME, here = i == sel && page != HOME;
      float w = ink.width(FN_STEN, z, it[i].first), in = smooth(.03f * i, .18f + .03f * i, title ? t - .7f : pageT + (page == HOME ? 0 : 9)),
            xx = x - 36 * (1 - in);
      Ink::Dim q(ink, in);
      const float nx = xx + w + 24, room = (page != HOME ? 380 : ink.W < 660 || title || yy > 425 ? ink.W - 20 : ink.W - 360) - nx;  // up to the page, or to SO FAR, or below that to the edge
      const bool said = !small.empty() && room > 40;
      if (on) {
        ink.brush(xx - 88, yy - hb * .5f, w + 186 + (said ? std::min(room, ink.width(FN_BODY, 19, small)) : 0), hb, C(Ink::CAB), .13f + i * .17f, .98f);
        ink.text(FN_STEN, z + 2, xx, yy, C(Ink::NIGHT), it[i].first);
      } else
        ink.text(FN_STEN, z, xx, yy, C(here ? Ink::CAB : Ink::PAPER, page == HOME || here ? 1 : .55f), it[i].first, -1, Hud::ol(2.6f, Ink::NIGHT, 2));
      if (page == HOME) spots.push_back({x - 26, yy - row * .5f, 260.f, row, i});
      if (said) ink.fit(FN_BODY, 19, nx, yy + 2, on ? C(Ink::NIGHT) : C(Ink::PAPER, page == HOME || here ? .92f : .55f), small, room, -1, on ? Ink::Fx() : Hud::ol(2));
      yy += row;
    }
  }
  void header(const char *s, float x, float y) {
    Ink::Turn r(ink, x, y, -.03f);
    float w = ink.width(FN_STEN, 58, s);
    ink.brush(x - 96, y - 43, w + 226, 86, C(Ink::CAB), .37f, .98f * smooth(0, .16f, pageT + .06f));
    ink.text(FN_STEN, 58, x, y, C(Ink::NIGHT), s);
  }
  void draw(const Snap &s, float dt) {
    const float W_ = ink.W, H = ink.H;
    spots.clear();
    if (rims.saidT > 0 && page != WHEEL) ink.fit(FN_BODY, 16, W_ - 30, 44, C(Ink::PAPER, .9f), rims.said, W_ * .8f, 1, Hud::ol(1.6f));
    if (pads.saidT > 0 || *platPadNote()) ink.fit(FN_BODY, 16, W_ - 30, 22, C(Ink::PAPER, .9f), pads.saidT > 0 ? pads.said : platPadNote(), W_ * .8f, 1, Hud::ol(1.6f));
    if (page == CHART) {
      mapNeeds(settle);
      chart.leave = settle ? "Keep the flat" : "Back";
      chart.big(s, dt);
      estate.mapCard(chart.cur, settle);
      return;
    }
    if (page == PERSON) {
      const auto spot = [&](float x, float y, float w, float h, int id) { spots.push_back({x, y, w, h, id}); };
      ink.grad(0, H - 110, W_, 110, C(Ink::NIGHT, 0), C(Ink::NIGHT, .6f));
      header("CHARACTER", 66, 74);
      personPage.draw(60, 136, std::min(500.f, W_ * .5f), H - 136 - 70, spot);
      ink.text(FN_BODY, 17, W_ - 40, 40, C(Ink::PAPER), personPage.note(), 1, Hud::ol(2));
      std::vector<KeyRow> keys = {{"Q T", "Section"}, {"W S", "Choose"}, {"A D", "Change"}, {pads.on ? "MOUSE" : "J L", "Turn"}};
      if (personPage.adjusting()) keys.push_back({"ENTER", "Reset"});
      keys.push_back({"ESC", "Done"});
      foot(keys);
      return;
    }
    if (page == CUSTOM) {
      ink.grad(0, H - 110, W_, 110, C(Ink::NIGHT, 0), C(Ink::NIGHT, .6f));
      header("CUSTOM WORKS", 66, 74);
      customShop.draw(40, 128, std::min(590.f, W_ * .5f), std::min(H - 128 - 62, 470.f), [&](float x, float y, float w, float h, int id) { spots.push_back({x, y, w, h, id}); });
      foot({{"W S", "Choose"}, {"A D", "Change"}, {"Q T", "Page"}, {"MOUSE", "Turn"}, {"ESC", "Leave without paying"}});
      return;
    }
    if (page == THINGS) {
      ink.grad(0, H - 110, W_, 110, C(Ink::NIGHT, 0), C(Ink::NIGHT, .6f));
      if (thingsPage.tab && !thingsPage.self()) ink.box(0, 0, W_, H, 0, C(Ink::NIGHT, .55f));
      header("GEAR", 66, 74);
      thingsPage.draw(60, 136, W_, H - 136 - 70, [&](float x, float y, float w, float h, int id) { spots.push_back({x, y, w, h, 400 + id}); });
      std::vector<KeyRow> keys{{"W S", "Choose"}, {"ENTER", "Put on, use"}, {"A D", "Home, with you"}, {"Q", "Cards"}, {"ESC", "Back"}};
      if (!Cards::here()) keys.erase(keys.begin() + 3);
      if (thingsPage.tab) keys = {{"W A S D", "Look through"}, {"Q", thingsPage.tab == 1 ? "Stamps" : "Gear"}, {"ESC", "Back"}};
      if (thingsPage.tab == 2) keys.insert(keys.begin() + 1, {"ENTER", "Eat one"});
      foot(keys);
      return;
    }
    if (page == WRONG) {
      ink.box(0, 0, W_, H, 0, C(Ink::NIGHT, .6f));
      header("SOMETHING IS WRONG", 66, 74);
      trouble.draw([&](float x, float y, float w, float h, int id) { spots.push_back({x, y, w, h, 400 + id}); }, [](GLuint t, float x, float y, float w, float h) { clipPage.panes.push_back({t, x, y, w, h}); });
      foot(trouble.stage == Trouble::WRITE ? std::vector<KeyRow>{{"ENTER", trouble.at ? "Do it" : "Done writing"}, {"ESC", "Back, nothing is sent"}} : std::vector<KeyRow>{{"ENTER", "Back"}});
      return;
    }
    if (page == GAMES) {
      ink.grad(0, H - 110, W_, 110, C(Ink::NIGHT, 0), C(Ink::NIGHT, .6f));
      header("SAVED GAMES", 66, 74);
      const float w = std::min(560.f, W_ * .56f);
      gamesPage.draw(60, 136, w, std::min(H - 136 - 70, 470.f), [&](float x, float y, float w, float h, int id) { spots.push_back({x, y, w, h, 400 + id}); });
      foot(gamesPage.mode == GamesPage::TYPE ? std::vector<KeyRow>{{"ENTER", "Done"}, {"ESC", "Leave it as it was"}} : std::vector<KeyRow>{{"W S", "Choose"}, {"ENTER", "Select"}, {"ESC", "Back"}});
      return;
    }
    if (title) {
      float a = smooth(0, .8f, t);
      ink.side(0, 0, std::max(W_ * .70f, 850.f), H, C(FOREST, .94f * a), C(FOREST, 0));
      ink.grad(0, H - 150, W_, 150, C(FOREST, 0), C(FOREST, .88f * a));
    } else {
      ink.box(0, 0, W_, H, 0, C(Ink::NIGHT, .40f));
      ink.side(0, 0, W_ * .75f, H, C(Ink::NIGHT, .72f), C(Ink::NIGHT, 0));
    }
    const float bx = page == ASK ? 74 : 392, bw = std::min(W_ - bx - 44, 900.f), by = title ? 128 : 160,
                bh = std::min(H - by - 74, page == OPTIONS ? 116 + optRows().size() * 43 - 10.f
                                           : page == STATS ? 478.f
                                           : page == UPDATE ? 330.f
                                           : page == ASK ? 376.f
                                                           : 999.f);
    if (title) {
      if (page == HOME)
        titleMenu();
      else {
        logo(60, 70, std::min(ink.W - 120, 480.f));
        if (page != ASK) column(74, 300, 1);
      }
    } else {
      header(page == HOME ? "PAUSED" : page == KEYS ? "CONTROLS" : page == STATS ? "STATS" : page == ONLINE ? "MULTIPLAYER" : page == CLIPS ? "CLIPS" : page == BANK ? "THE BANK" : page == PHONE ? "YOUR PHONE" : page == TALES ? "STORIES" : page == WHEEL ? "STEERING WHEEL" : page == SENT ? "WHAT IS SENT" : page == VIEWS ? "VR AND SCREENS" : "OPTIONS", 66, 88);
      column(74, 200, 1);
    }
    if (page == HOME) {
      foot({{"W S", "Choose"}, {"ENTER", "Select"}, title ? KeyRow{"A D", "Change"} : KeyRow{"ESC", "Back to the street"}});
      if (W_ < 660) return;
      if (!title)
        summary(W_ - 340, 200, 296);
      else {
        Hud::Fx f = Hud::ol(2, 0x101010, 1);
        f.track = .12f;
        ink.text(FN_CAPS, 17, W_ - 60, H - 36, C(SILVER), "FOREST CITY  /  519  /  " + edition(), 1, f);
        if (update.misplaced()) ink.fit(FN_BODY, 19, W_ - 60, H - 64, C(WHITE), Update::MOVE, W_ - 60 - titleX(), 1, Hud::ol(2, 0x101010, 1));
      }
      return;
    }
    Ink::Dim in(ink, smooth(0, .12f, pageT));
    ink.plate(bx, by, bw, bh, .88f, 12);
    if (page == KEYS) keys(bx, by, bw, bh);
    optRow = std::min(43.f, (bh - 136) / (optRows().size() - 1));
    if (page == OPTIONS) options(bx, by, bw);
    if (page == STATS) stats(bx, by, bw);
    if (page == ASK) return question(bx, by, bw);
    if (page == SENT) sent(bx, by, bw, bh);
    if (page == ONLINE) lobby(bx, by, bw);
    if (page == UPDATE) renewing(bx, by, bw);
    if (page == CLIPS) clipPage.draw(bx, by, bw, bh, [&](float x, float y, float w, float h, int id) { spots.push_back({x, y, w, h, 400 + id}); });
    if (page == VIEWS) viewsPage.draw(bx, by, bw, bh, [&](float x, float y, float w, float h, int id) { spots.push_back({x, y, w, h, 400 + id}); });
    if (page == WHEEL) wheelPage.draw(bx, by, bw, bh, [&](float x, float y, float w, float h, int id) { spots.push_back({x, y, w, h, 400 + id}); });
    if (page == PHONE) friends.draw(bx, by, bw, bh, [&](float x, float y, float w, float h, int id) { spots.push_back({x, y, w, h, 400 + id}); });
    if (page == TALES) stories.page(bx, by, bw, bh, [&](float x, float y, float w, float h, int id) { spots.push_back({x, y, w, h, 400 + id}); });
    if (page == BANK) bank.draw(bx, by, bw, bh, [&](float x, float y, float w, float h, int id) { spots.push_back({x, y, w, h, 400 + id}); });
    const float ex = bx + bw - 96;
    ink.text(FN_BODY, 15, ex + 40, by + 24, C(Ink::PAPER, .8f), "Back");
    ink.key(ex, by + 24, "ESC", 11.5f);
    spots.push_back({ex - 8, by + 6, 84, 36, 99});
    if (page == STATS && Cards::here())
      foot({{"A D", "Other figures"}, {"ESC", "Back"}});
    else if (page == KEYS)
      foot({{"A D", "Other vehicles"}, {"ESC", "Back"}});
    else if (page == WHEEL && rims.listen >= 0)
      foot(rims.listen == Rims::RF_STEER ? std::vector<KeyRow>{{"ESC", "Stop"}} : std::vector<KeyRow>{{"ENTER", "There is none"}, {"ESC", "Stop"}});
    else if (page == WHEEL)
      foot({{"W S", "Choose"}, {"A D", "Change"}, {"ENTER", "Do it"}, {"ESC", "Back"}});
    else if (page == CLIPS && clipPage.mode == ClipPage::SEND)
      foot({{"ESC", "Back"}});
    else if (page == CLIPS)
      foot({{"A D", clipPage.mode == ClipPage::CUT ? "Earlier, later" : "Other clips"}, {"W S", "Choose"}, {"ENTER", "Do it"}, {"ESC", "Back"}});
    else if (page == BANK)
      foot({{"W S", "Choose"}, {"A D", bank.row == Bank::AMOUNT ? "Less, more" : "Other account"}, {"ENTER", "Do it"}, {"ESC", "Back to the street"}});
    else if (page == ONLINE && account.open())
      foot({{"TAB", "Next"}, {"ENTER", "Go on"}, {"ESC", "Back"}});
    else if (page == PHONE && friends.writing())
      foot({{"ENTER", "Send"}, {"ESC", "Stop writing"}});
    else if (page == ONLINE || page == UPDATE || page == PHONE || page == TALES)
      foot({{"W S", "Choose"}, {"ENTER", "Select"}, {"ESC", "Back"}});
    else if (page == SENT)
      foot({{"A D", "Speed, crash"}, {"ESC", "Back"}});
    else if (page == OPTIONS || page == VIEWS)
      foot({{"W S", "Choose"}, {"A D", "Change"}, {"ESC", "Back"}});
    else
      foot({{"ESC", "Back"}});
  }
  // Once, before anything of the kind has left this computer. ESC, or closing the window, is no answer: the next start asks again.
  void question(float x, float y, float w) {
    ink.fit(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "MAY THE GAME TELL US HOW IT RUNS?", w - 56);
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    float yy = y + 86;
    for (const char *s : {"After you play, the game sends how fast it ran, and after a crash where in the program it broke, together with its version, your system, graphics card, processor, memory and picture settings.",
                          "It never sends your name, your account, your files, what you wrote or an address, and nothing that would let us recognise your computer another day. A crash report also says where in the city the game was."}) {
      for (auto &l : ink.wrap(FN_BODY, 19, s, w - 60)) ink.text(FN_BODY, 19, x + 28, yy, C(Ink::PAPER), l), yy += 25;
      yy += 9;
    }
    yy += 16;
    for (int i = 0; i < 2; i++, yy += 46) {
      const bool on = i == opt;
      ink.box(x + 18, yy - 20, w - 36, 40, 8, C(on ? Ink::CAB : 0x24222a));
      ink.text(FN_CAPS, 19, x + 34, yy + .5f, C(on ? Ink::NIGHT : Ink::PAPER), i ? "DO NOT SEND" : "SEND");
      spots.push_back({x + 18, yy - 21, w - 36, 42, 300 + i});
    }
    ink.fit(FN_BODY, 16, x + 28, yy, C(Ink::DUST), "You can change this and see exactly what is sent under OPTIONS.", w - 56);
    foot({{"W S", "Choose"}, {"ENTER", "Select"}, {"ESC", "Ask me next time"}});
  }
  void sent(float x, float y, float w, float h) {
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), crashTab ? "AFTER A CRASH" : "AFTER YOU HAVE PLAYED");
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    float yy = y + 82;
    const std::string say = !report.able() ? "Nothing: this build has no version, and sends nothing." : std::string(report.telling() ? "" : "Nothing, for it is switched off. Switched on, it would be this. ") +
                            (crashTab ? "These lines as they are now, and which part of the program it was in: lines of numbers, no contents." : speed.enough() ? "This, as it stands now, once at the end or at the next start." : "This, once at the end or at the next start. So far too little to be sent: less than 20 seconds on the street.");
    for (auto &l : ink.wrap(FN_BODY, 18, say, w - 60)) ink.text(FN_BODY, 18, x + 28, yy, C(Ink::PAPER), l), yy += 24;
    Trouble::table(x + 28, yy + 4, w - 56, y + h - 46 - yy, crashTab ? report.crashNow() : report.speedNow(), 16);
    ink.fit(FN_BODY, 15, x + 28, y + h - 22, C(Ink::DUST), "What you write yourself with the key 0 goes only when you press SEND there, whatever is set here.", w - 56);
  }
  void keys(float x, float y, float w, float h) {
    const KeySheet &k = keySheet(tab);
    float q = x + 22;
    for (int i = 0; i < GU_N; i++) {
      bool on = i == tab;
      ink.box(q, y + 12, 46, 40, 8, C(on ? Ink::CAB : 0x34313b));
      ink.icon(keySheet(i).icon, q + 23, y + 32, 27, C(on ? Ink::NIGHT : Ink::PAPER));
      spots.push_back({q, y + 10, 50, 44, 100 + i});
      q += 52;
    }
    ink.fit(FN_STEN, 25, q + 14, y + 33, C(Ink::PAPER), k.name, x + w - 100 - q);
    ink.checkRow(x + 22, y + 62, w - 44, 3.6f, .85f);
    float z = 16.5f;
    while (z > 11 && Hud::list(tab, 0, 0, w - 50, h - 92, z, false) > h - 92) z -= .5f;
    Hud::list(tab, x + 26, y + 84, w - 50, h - 92, z);
  }
  float optRow = 43;  // closer together where the plate is cut short by the picture
  void options(float x, float y, float w) {
    static const char *N[OPT_N] = {"Music in the menu and on the board", "Camera shake", "Invert look", "Mouse speed", "Time of day", "Weather", "Season", "Driving", "Gearbox", "Picture", "Look for updates", "Vibration", "Steering wheel", "Turn by turn", "Send speed and crashes", "What is sent", "Everything", "Radio and music", "Street, engines and all the rest", "Sound",
#ifdef __APPLE__
                                    "Full screen"
#else
                                    "Full screen (F11)"
#endif
                                    , "Headset, three screens"
    };
    static const int I[OPT_N] = {IC_RADIO, IC_TAPE, IC_CHEV, IC_ARROW, IC_SUN, IC_RAIN, IC_TREE, IC_CAR, IC_WRENCH, IC_TAPE, IC_ARROW, IC_TAPE, IC_CAR, IC_ARROW, IC_WRENCH, IC_CHEV, IC_RADIO, IC_RADIO, IC_CAR, IC_RADIO, IC_TAPE, IC_CAR};
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), sound ? "SOUND" : "HOW YOU LIKE IT");
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    const float vw = 236, vx = x + w - vw - 30;
    valueX = vx + vw * .5f;
    const auto &row = optRows();
    for (int k = 0; k < (int)row.size(); k++) {
      const int i = row[k];
      float yy = y + 94 + k * optRow;
      bool on = k == opt;
      if (on) ink.box(x + 18, yy - optRow * .5f + 1.5f, w - 36, optRow - 3, 8, C(0x34313b));
      ink.icon(I[i], x + 46, yy, 23, C(on ? Ink::CAB : Ink::PAPER));
      ink.text(FN_BODY, 21, x + 74, yy, C(Ink::PAPER), N[i]);
      ink.box(vx, yy - std::min(15.f, optRow * .5f - 1), vw, std::min(30.f, optRow - 2), 6, C(on ? Ink::CAB : 0x24222a));
      ink.text(FN_CAPS, 17, vx + vw * .5f, yy + .5f, C(on ? Ink::NIGHT : Ink::PAPER), optValue(i), 0);
      if (i != 8 || sim.on)  // ARCADE has no gearbox to choose
        for (float s : {-1.f, 1.f}) ink.icon(IC_CHEV, vx + vw * .5f + s * (vw * .5f - 15), yy, 12, C(on ? Ink::NIGHT : Ink::DUST), Ink::Fx(), s * PI / 2);
      spots.push_back({x + 18, yy - optRow * .5f, w - 36, optRow, 200 + k});
    }
    if (!sound) ink.fit(FN_BODY, 15, x + 74, y + 94 + (row.size() - 1) * optRow + optRow * .5f + 8, C(Ink::DUST), "How fast it ran, and where in the program and the city it broke, with version and machine. Never your name, account or files.", w - 104);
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
  void summary(float x, float y, float w) {
    auto f = figures();
    const int pick[] = {0, 1, 3, 4, 6, 7};
    float h = 58 + 6 * 29.f;
    ink.plate(x, y - 28, w, h, .80f, 10);
    ink.text(FN_STEN, 20, x + 18, y - 6, C(Ink::CAB), "SO FAR");
    ink.checkRow(x + 16, y + 10, w - 32, 3, .8f);
    for (int i = 0; i < 6; i++) {
      float yy = y + 34 + i * 29;
      ink.text(FN_BODY, 17, x + 18, yy, C(Ink::PAPER), f[pick[i]].first);
      ink.fit(FN_STEN, 20, x + w - 18, yy, C(0xffffff), f[pick[i]].second, w - 48 - ink.width(FN_BODY, 17, f[pick[i]].first), 1);
    }
    if (!gDash.task.empty()) {
      auto l = ink.wrap(FN_BODY, 18, gDash.task, w - 60);
      float yy = y - 28 + h + 12, hh = 16 + l.size() * 22.f;
      ink.plate(x, yy, w, hh, .80f, 7);
      ink.stripes(x, yy, 9, hh, 0, 11, C(Ink::CAB), C(Ink::NIGHT));
      for (size_t i = 0; i < l.size(); i++) ink.text(FN_BODY, 18, x + 24, yy + 19 + i * 22, C(Ink::PAPER), l[i]);
    }
  }
  void stats(float x, float y, float w) {
    auto f = figures();
    const auto &b = stamps.book;
    const bool town = Cards::here();
    if (town) {
      ink.fit(FN_STEN, 24, x + 26, y + 28, C(Ink::CAB), "TIME PLAYED    " + f[0].second, w - 440);
      for (int i = 0; i < 2; i++) {
        const float u = x + w - 405 + i * 143;
        ink.box(u, y + 12, 136, 32, 6, C(i == opt ? Ink::CAB : 0x12322b));
        ink.text(FN_CAPS, 16, u + 68, y + 28, C(i == opt ? Ink::NIGHT : Ink::PAPER), i ? "RECORDS" : "LONDON", 0);
        spots.push_back({u, y + 12, 136, 32, 101 + i});
      }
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
    } else ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "THE STORY SO FAR");
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    const float cw = (w - 30) / 2;
    for (size_t i = 0; i < f.size(); i++) {
      const float xx = x + 28 + (i % 2) * cw, yy = y + 82 + (i / 2) * 37;
      const float label = std::min(cw * .56f, ink.width(FN_BODY, 18, f[i].first));
      ink.fit(FN_BODY, 18, xx, yy, C(Ink::PAPER), f[i].first, label);
      ink.fit(FN_STEN, 22, xx + cw - 26, yy, C(0xffffff), f[i].second, cw - label - 38, 1);
      ink.box(xx, yy + 17, cw - 26, 1.2f, 0, C(Ink::DUST, .35f));
    }
    float yy = y + 394;
    double way[4] = {std::max(0., tally.way[0] - b.offFoot), tally.way[1], tally.way[2], tally.way[3]};
    double all = 1;
    for (double q : way) all += q;
    static const char *N[4] = {"On foot", "On the board", "At the wheel", "On two wheels"};
    static const unsigned K[4] = {0x86c8ff, Ink::GO, Ink::CAB, 0xff7a4a};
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
      ink.fit(FN_BODY, 15, px + 28, yy + 32, C(Ink::PAPER, .85f), N[i], qw - 34);
      ink.text(FN_STEN, 18, px + 28, yy + 50, C(0xffffff), far(way[i]));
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
    logo(x, 119, std::min(ink.W - 2 * x, 654.f));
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
