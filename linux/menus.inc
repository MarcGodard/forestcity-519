// Sample pages for pictures, including questions that usually need an account or a full disk.
// menu=page,title,variant,saves,offer,detail,disk. Disk makes an isolated test folder.
// checkmenu=-1,slot checks play. For saves check mode, for a character the tab or 100 + value.
std::string menuDir;
bool menuMiss = false;  // after a wrong turn, do not press OK on a different action
void menuSample(const float *n) {
  menuMiss = false;
  const int p = (int)n[0], k = (int)n[2];
  if (p < Front::HOME || p > Front::QUITTING || k < 0 || !net.token.empty() || net.wire.state != Wire::IDLE) {
    fprintf(stderr, "menu FAIL invalid sample or not a blank profile\n");
    menuMiss = true;
    return;
  }
  const bool title = n[1] != 0;
  if (saves.pen.joinable()) saves.pen.join();
  saves.settle();
  saves.on = saves.away = saves.lost = false;
  saves.off = true;
  trouble.want = trouble.live = false;
  saves.dir.clear(), menuDir.clear();
  front.crashTab = false, front.going = 0;
  rims.file.clear();  // hearing a pretend wheel must not save its setup
  views.file.clear(), account.email.clear();
  rims.saidT = pads.saidT = 0;
  net.phase = Net::OFF, net.again = net.has = false, net.note.clear();
  net.worlds.clear(), net.guest.clear();
  friends.close(), friends = Friends();
  rivals.room = Rivals::Room(), rivals.open.clear(), rivals.best.clear(), rivals.there = false, rivals.note.clear();
  front.openPause();
  game.mode = title ? Game::TITLE : Game::PAUSE;
  front.title = title, front.later = true, front.t = 3, front.settle = 0;
  front.mouse = {-1,-1}, front.moved = front.click = front.press = false;
  update.version = "9.12.3", update.here.clear();
  update.phase = n[4] || p == Front::UPDATE ? Update::THERE : Update::NONE;
  if (p == Front::UPDATE) {
    if (k == 1) update.here = "Download the new version from the website.";
    if (k == 2) update.phase = Update::LOADING;
    if (k == 3) update.phase = Update::OPENING;
    if (k == 4) update.phase = Update::SORRY, update.word = "The new version could not be loaded. Nothing has changed.";
  }
  front.above = title && update.offer();
  if (title && front.leg < 0) front.fly(0);
  if (title) front.legT = p == Front::HOME && n[5] ? n[5] : 2, front.fadeOut = 1;
  rims.n = 0, rims.cur = nullptr;
  for (int i = 0; i < Saves::PLACES; i++) {
    auto &a = saves.place[i];
    a.d = SaveData();
    a.has = i < n[3], a.bad = false;
    if (!a.has) continue;
    a.d.title = i ? fmt("Evening drive %d", i) : "WESTMOUNT WWWWWWWWWWWWWWWWWWWW";
    if (!i && p == Front::GAMES && n[5]) a.d.title = std::string(60, 'W') + " (copy)";
    if (!i && n[6] == 2) a.d.title = "Original";
    a.d.played = (double)time(nullptr) - (i + 1) * 86400;
    a.d.cash = i ? 4350 : 987654321, a.d.bank[0] = 7654321, a.d.secs = 3933021;
  }
  saves.held = saves.place[0].has ? saves.place[0].d : SaveData();
  saves.slot = 0;
  // A fresh folder for walks through real load, rename, copy and delete.
  if (n[6]) {
    const char *root = getenv("GRIDLOCK_SAVES");
    const std::string tmp = std::string(root ? root : "") + fmt("/menus-%d-%.6f", (int)getpid(), Net::real());
    if (!root || !*root || mkdir(tmp.c_str(), 0700) != 0) menuMiss = true;
    for (int i = 0; i < Saves::PLACES && !menuMiss; i++)
      if (saves.place[i].has && !Saves::write(tmp, Saves::name(i), Saves::text(saves.place[i].d))) menuMiss = true;
    if (n[6] == 3 && !menuMiss)
      menuMiss = !Saves::write(tmp, Saves::OPTIONS, "music 0\nshake 0\ninvert 1\nmouse 4\nweather 3\narcade 1\nstick 1\nsharp 2\nfull_screen 1\nturns 0\nvolume 3 4 5\nend\n");
    if (menuMiss) return (void)fprintf(stderr, "menu FAIL could not make sample games\n");
    saves.open(tmp), menuDir = tmp;
  }
  // Match the highlight of the route that brought him here.
  const int parent[] = {k,2,4,3,1,11,12,13,title ? 7 : 14,4,0,title && k >= 5 ? 7 : 15,11,16,0,17,0,4,18,4,5};
  // Exercise the City row without loading another pack.
  auto &cities = front.cities();
  static const size_t installed = cities.file.size();
  cities.at = cities.now;
  cities.file.resize(installed), cities.name.resize(installed);
  if (title && p == Front::HOME && k == 8 && installed == 1) {
    cities.file.push_back(cities.file.front());
    cities.name.push_back("Another city, Ontario");
  }
  const auto choices = front.items();
  for (int i = 0; i < (int)choices.size(); i++)
    if (choices[i].second == parent[p]) front.sel = i;
  if (p == Front::CHART) front.openMap(false), front.settle = k;
  else if (p == Front::BANK) {
    bank.acc = k == 1, bank.days = k ? 7 : 0;
    bank.has[0] = k ? Bank::MOST : 0, bank.has[1] = k ? 5800999 : 0;
    bank.grown[0] = k ? 100000 : 0, bank.grown[1] = k ? -12345 : 0;
    for (int i = 0; i < Bank::WEEK; i++) bank.week[i] = i % 2 ? 80 - i * 2 : -40 + i * 3;
    hero.cash = k ? Bank::POCKET : 40;
    front.openBank("London Community Credit Union");
  } else if (p == Front::CUSTOM && hero.veh >= 0) front.openCustom(), customShop.sheet = k % CustomShop::SHEETS;
  else if (p == Front::WRONG) trouble.want = true, trouble.street = !title;
  else if (p != Front::CUSTOM) front.go((Front::Page)p);
  front.pageT = 2;
  switch (p) {
    case Front::HOME:
      if (title && (k == 9 || k == 10)) front.startDay = Front::dayIn(Env::SUMMER), front.startHour = 12.5f;
      break;
    case Front::CUSTOM:
      if (hero.veh >= 0) {
        auto &c = cars.v[hero.veh];
        c.own = 0;
        missions.owns = {{c.kind, 0}};
        missions.wear(0, customShop.was, c.col);
        hero.cash = n[5] == 2 ? 10000 : 40;
        if (n[5] == 1) {
          const int sample[] = {2, 12, 4, 25, 2, 163, 4, 1, 44, 12, 1, 2, 4, 1, 228, 81, 1};
          for (int i = 0; i < Custom::N; i++) customShop.set(i, sample[i]);
        }
      }
      break;
    case Front::QUITTING: saves.lost = k == 1; break;
    case Front::KEYS: front.tab = k % GU_N; break;
    case Front::OPTIONS: front.sound = k == 1; break;
    case Front::SENT: front.crashTab = k != 0; break;
    case Front::ASK: front.opt = -1; break;
    case Front::STATS: front.opt = k != 0; break;
    case Front::TALES:
      stories.init();
      gEnv.day = Front::dayIn(Env::SUMMER), front.sky = 0;
      stories.row = k, stories.top = 0;
      for (auto &s : stories.all_) s.m.n = n[5] == 1 ? (int)s.m.of->chapter.size() : 0, s.asked = -1;
      gDash.pinOn = n[5] == 2;
      fprintf(stderr, "menu stories %zu rows\n", stories.rows().size());
      break;
    case Front::PERSON:
      if (n[5]) {
        shopping.me = Person();
        shopping.me.v[Person::OWN] = 1;
        shopping.outfit = shopping.hair = 0, personPage.open(), PersonPage::wear();
      }
      personPage.first = title, personPage.sheet = k % PersonPage::TABS;
      break;
    case Front::CHART: {
      const int detail = (int)n[5];
      if (busPage.on) busPage.toggle();
      busPage.stopIt();
      chart.off = Chart::OFF0, chart.quiet = 0, gDash.pinOn = false;
      places.tapes = detail == 3 ? TAPE_N : 0;
      cards.have = detail == 3 ? (1ull << Cards::N) - 1 : 0;
      if (detail == 1) chart.look = {estate.flat0.p.x, estate.flat0.p.z};
      if (detail == 2 && !Homes::all().empty()) chart.look = Homes::all().front().door, chart.magTo = 2;
      if (detail == 3) chart.armed = true;
      if (detail >= 4 && transit.on && !transit.stop.empty()) {
        busPage.toggle();
        if (detail == 5 && !transit.route.empty()) busPage.route = 0;
        if (detail == 6) {
          int most = 0;
          for (int i = 1; i < (int)transit.stop.size(); i++)
            if (transit.stop[i].routes.size() > transit.stop[most].routes.size()) most = i;
          chart.look = transit.stop[most].p, busPage.stop = most;
        }
        if (detail >= 7) {
          if (detail == 7) busPage.seek({hero.p.x, hero.p.z}, "Your location");
          else {
            const auto &list = transit.stop;
            for (size_t i = 0; i < list.size(); i += list.size() / 12 + 1) {
              busPage.seek(list[i].p, list[i].name);
              if (busPage.plan.size() >= 2) break;
            }
          }
          if (detail == 9 && !busPage.plan.empty()) {
            busPage.plan.resize(4, busPage.plan.front());
            busPage.goalName = std::string(120, 'W');
            auto &legs = busPage.plan.front().leg;
            const auto copy = legs;
            while (legs.size() < 7) legs.push_back(copy[(legs.size() - 1) % copy.size()]);
          }
          busPage.frame();
          fprintf(stderr, "menu trips %zu to %s\n", busPage.plan.size(), busPage.goalName.c_str());
        }
      }
      break;
    }
    case Front::THINGS:
      if (n[5]) {
        gear = Gear(), hero.weapon = WP_FISTS, thingsPage = ThingsPage();
        for (int i = 1; i < Gear::ARMS; i++) hero.has[i] = false;
        cards.reset(0);
        if (n[5] == 3) {
          for (int i = 1; i < Gear::KNOWN; i++) {
            gear.need(i), gear.wear(i, i == Gear::PACK), gear.take(i, i < 8);
          }
          for (int i = 1; i < Gear::ARMS; i++) gear.armHome[i] = true;
        }
        if (n[5] == 4) gear.gone(Gear::DECK);
        if (n[5] == 5) gear.need(Gear::COAT);
        if (n[5] == 2 || n[5] == 6) {
          if (n[5] == 6) gear.give(Gear::COAT);
          gear.need(Gear::LIGHTS), gear.need(Gear::KIT), gear.need(Gear::FLASK);
          gear.give(Gear::ARM + 1);
        }
        shopping.dress(shopping.outfit, shopping.hair);
      }
      if (k == 4) cards.have = (1ull << Cards::N) - 1;
      if (k == 1) cards.have = 127;
      thingsPage.tab = k % 3, thingsPage.at = k == 4 ? Cards::N : 0;
      break;
    case Front::GAMES:
      gamesPage.playing = !title, gamesPage.full = k >= 5, gamesPage.row = 0;
      gamesPage.busy.clear(), gamesPage.note.clear(), gamesPage.read(), gamesPage.typed = gamesPage.name[0];
      gamesPage.to((GamesPage::Mode)(k % 5));
      break;
    case Front::VIEWS:
      viewsPage.at = std::min(k, (int)viewsPage.rows().size() - 1), viewsPage.top = 0;
      break;
    case Front::WHEEL:
      rims.n = k != 0;
      if (k) {
        rims.dev[0] = PlatRim();
        strcpy(rims.dev[0].name, "Driving wheel and pedals");
        strcpy(rims.dev[0].key, "sample");
        if (n[5]) rims.tell("Driving wheel and pedals with a separate gear lever and handbrake can be set up under Options, Steering wheel");
        auto &a = rims.setup();
        a.b[Rims::RF_STEER] = {"sample", 1, 0, -1, 0, 1};
        a.b[Rims::RF_GAS] = {"sample", 1, 1, 0, 0, 1};
        a.b[Rims::RF_UP] = {"sample", 2, 4};
        rims.dev[0].axis[0] = -.6f, rims.dev[0].axis[1] = .5f;
        wheelPage.at = wheelPage.top = std::min(k - 1, (int)wheelPage.rows().size() - 1);
      }
      break;
    case Front::ONLINE:
      if (k >= 1 && k <= 4) account.email = n[5] ? std::string(242, 'W') + "@example.test" : "averylongaddresswithoutabreakforlayouttesting@example.test";
      if (k == 1 || k == 2) account.turn(k == 1 ? Account::CREATE : Account::ENTRY);
      if (k == 3 || k == 4) {
        account.turn(k == 3 ? Account::CREATE : Account::ENTRY), account.at = k == 3 ? 5 : 4;
        account.turn(Account::CODE), account.own = k == 4, account.fresh = k == 3;
        if (n[5] == 2) account.note = std::string(120, 'W'), account.bad = true;
      }
      if (k == 5) net.phase = Net::NAMING, account.turn(Account::NAME), account.name = "WestmountDriver12345";
      if (k == 6) net.phase = Net::SIGNIN, net.code = "EXAMPLE", account.browserRow = n[5] ? 5 : -1;
      if (k >= 7) {
        net.phase = k == 13 ? Net::IN : Net::LOBBY, net.me = "WestmountDriver12345", net.world = "London";
        net.worlds = {{0,6,12,"Forest City"}, {1,12,12,"London after dark"}};
        if (k == 12)
          for (int i = 2; i < 15; i++) net.worlds.push_back({i,2,12,fmt("An exceptionally long world name %d", i)});
        net.has = k != 8, net.save = Saves::text(saves.held), friends.there = true;
        if (k == 13 && n[5]) {
          for (int i = 0; i < 18; i++) net.guest[i].name = std::string(18, 'W') + fmt("%02d", i);
          net.note = std::string(120, 'W');
        }
        front.ask = k == 8 || k == 9 ? 1 : k == 10 ? 2 : k == 11 ? 3 : 0;
      }
      break;
    case Front::PHONE: {
      net.phase = k >= 14 && k <= 18 ? Net::IN : Net::LOBBY;
      friends.there = true, rivals.there = net.on();
      net.world = "London";
      const Friends::Card card{"0000000000000001", "WestmountDriver12345", "London", true, 2};
      if (k != 5) friends.card = {card};
      if (k == 19) {
        friends.card.clear();
        friends.heard.push_back({card.name, std::string(320, 'W'), Net::real()});
        if (n[5]) friends.who = card.name, friends.note = std::string(120, 'W');
      } else if (k == 20) friends.there = false;
      else if (k == 6) {
        for (int i = 2; i < 18; i++) friends.card.push_back({fmt("%016d", i), fmt("Friend %d", i), "London", i % 2 != 0, 0});
        friends.blocked = {{"0000000000000020", "BlockedPlayer"}};
        friends.gone = {{"0000000000000019", "FormerFriend"}};
      } else if (k && k != 5) {
        friends.who = card.name, friends.ref = card.ref;
        friends.said = {{false, Net::real(), "See you at the park!"}};
        friends.more = k == 2 || k == 3 || k == 7 || k == 8;
        if (k == 3 || k == 7 || k == 8) friends.sure = k == 3 ? Friends::BLOCK : k == 7 ? Friends::REMOVE : Friends::REPORT;
        if (k == 9 || k == 10) {
          friends.card.clear();
          (k == 9 ? friends.gone : friends.blocked).push_back(card);
        }
        if (k == 11) {
          for (int i = 0; i < 14; i++) friends.add(i % 2, fmt("Message %d", i + 1), (14 - i) * 200);
          friends.add(true, std::string(320, 'W'), 1);
        }
        if (k == 12) net.type(card.ref), net.typed = std::string(160, 'W');
        if (k == 13) friends.ref.clear(), friends.heard.push_back({card.name, "Hello!", Net::real()}), friends.card.clear();
        if (k == 4 || (k >= 14 && k <= 18)) {
          friends.leave(), friends.racing = true, friends.who = "Races";
          if (k == 14) {
            rivals.open = {{1, 5, 8, card.name}, {2, 3, 5, "OtherDriver", true}};
            for (int i = 0; i < 10; i++) rivals.best.push_back({fmt("%016d", i), fmt("Driver %d", i), 22000 + i * 115, Net::real() - i * 77});
          }
          if (k >= 15) {
            auto &r = rivals.room;
            r.id = r.host = 1, r.me = k == 17 ? 2 : 1, r.phase = k == 18 ? "run" : "open", r.street = k == 16;
            r.m = {{1, 0, card.name}, {2, 1, "OtherDriver"}};
          }
        }
      }
      break;
    }
    case Front::CLIPS:
      if (k) {
        clipPage.file = {"Forest City 2026-12-29 Sample.mp4"};
        clipPage.at = clipPage.first = 0, clipPage.to = 25;
        clipPage.mode = (ClipPage::Mode)((k - 1) % 4);
      }
      break;
    default: break;
  }
}

// Reopen only the temporary options file made for this walk.
void menuPrefs() {
  std::string s;
  if (menuDir.empty() || saves.dir != menuDir || saves.on || !saves.flush() ||
      saves.read(Saves::OPTIONS, s) != Saves::READ || s != Saves::text(Saves::wishes())) {
    menuMiss = true;
    return (void)fprintf(stderr, "menu FAIL options file\n");
  }
  Saves::options(Options{});
  saves.open(menuDir);
  menuMiss = Saves::text(Saves::wishes()) != s;
  fprintf(stderr, "options %s after reload\n", menuMiss ? "FAIL" : "ok");
}

void menuSave(int slot, const std::string &name) {
  std::string file;
  SaveData d;
  const int r = saves.read(Saves::name(slot), file);
  const bool ok = name.empty() ? r == Saves::NONE : r == Saves::READ && Saves::parse(file, d) && d.title == name;
  fprintf(stderr, "slot %s %d\n", ok ? "ok" : "FAIL", slot);
  menuMiss = !ok;
}

void menuAim(int id, float u) {
  for (auto &s : Menu::spots)
    if (s.id == id) {
      const float x = (s.x + s.w * (u > 0 ? u : .5f)) / ink.W;
      front.point(views.now ? (x + 1) / 3 : x, (s.y + s.h * .5f) / ink.H);
      if (front.over() == id) return;
      break;
    }
  menuMiss = true;
  front.mouse = {-1, -1};
  fprintf(stderr, "menu FAIL page %d cannot point at %d\n", front.page, id);
}

static int menuRow() {
  switch (front.page) {
    case Front::HOME: {
      const auto items = front.items();
      return front.sel >= 0 && front.sel < (int)items.size() ? items[front.sel].second : -1;
    }
    case Front::OPTIONS: return front.opt >= 0 && front.opt < (int)front.optRows().size() ? front.optRows()[front.opt] : -1;
    case Front::CHART: return chart.pick;
    case Front::KEYS: return front.tab;
    case Front::WHEEL: return wheelPage.sure || rims.listen >= 0 ? front.opt : wheelPage.at;
    case Front::VIEWS: return viewsPage.at;
    case Front::GAMES: return gamesPage.mode == GamesPage::LIST ? gamesPage.row : gamesPage.at;
    case Front::ONLINE: return account.open() ? account.at : front.opt;
    case Front::PHONE: return friends.at;
    case Front::TALES: return stories.row;
    case Front::THINGS: return thingsPage.sure ? front.opt : thingsPage.tab == 2 ? thingsPage.stamp : thingsPage.tab ? thingsPage.at : thingsPage.row;
    case Front::PERSON: return personPage.row;
    case Front::CUSTOM: return customShop.row;
    case Front::BANK: return bank.row;
    case Front::CLIPS: return clipPage.row;
    case Front::WRONG: return trouble.at;
    case Front::SENT: return front.crashTab;
    default: return front.opt;
  }
}

// Test the actual hit rectangles from the last picture, including which one wins an overlap.
void menuCheck(int expected, int wanted, int state) {
  if (expected == -1) {
    menuMiss = game.mode != Game::PLAY || (wanted >= 0 && (!saves.on || saves.slot != wanted)) ||
               (state >= 0 && state < 2 && (int)gDash.pinOn != state);
    if (state >= 1000) {  // The bay has closed. Check both the car in the street and his garage.
      const Vehicle *v = customShop.mine();
      const Custom &kit = state == 1040 ? customShop.was : customShop.now;
      menuMiss |= !v || hero.cash != state - 1000 || !(gKits.at(v->kit) == kit) || missions.dress.empty() || !(missions.dress.front() == kit);
    }
    fprintf(stderr, "menu %s playing %d slot %d expected %d\n", menuMiss ? "FAIL" : "ok", game.mode == Game::PLAY, saves.slot, wanted);
    return;
  }
  const vec2 was = front.mouse;
  int bad = 0;
  for (auto &s : Menu::spots) {
    front.mouse = {s.x + s.w * .5f, s.y + s.h * .5f};
    if (s.x < 0 || s.y < 0 || s.w <= 0 || s.h <= 0 || s.x + s.w > ink.W + .1f || s.y + s.h > ink.H + .1f || front.over() != s.id) {
      fprintf(stderr, "menu FAIL page %d spot %d at %.1f %.1f size %.1f %.1f hits %d\n", front.page, s.id, s.x, s.y, s.w, s.h, front.over());
      bad++;
    }
  }
  front.mouse = was;
  const int row = menuRow();
  menuMiss = (wanted >= 0 && row != wanted) || front.page != expected || (game.mode != Game::TITLE && game.mode != Game::PAUSE);
  const auto need = [&](int id) {
    for (auto &s : Menu::spots) if (s.id == id) return;
    fprintf(stderr, "menu FAIL page %d row %d missing spot %d\n", front.page, row, id);
    bad++;
  };
  switch (front.page) {
    case Front::HOME:
      for (auto &q : front.items()) need(q.second);
      break;
    case Front::CUSTOM: {
      need(99), need(500);
      for (int i = 0; i < CustomShop::SHEETS; i++) need(200 + i);
      if (row) {
        need(300 + row);
        const int id = customShop.rows()[row];
        const int n = id >= CustomShop::SHADE && id < CustomShop::SHEET ? 8 : CustomShop::hued(id) ? CustomShop::strip(id) : 0;
        for (int i = 0; i < n; i++) need(1000 + 64 * row + i);
      }
      break;
    }
    case Front::CHART:
      need(99), need(100);
      if (chart.leaps) need(101);
      if (row) need(row);
      if (transit.on && !front.settle) need(200 + Chart::LINES);
      for (auto &p : chart.panels)
        if (p.x < 0 || p.y < 66 || p.x + p.w > ink.W || p.y + p.h > ink.H - 64) {
          fprintf(stderr, "menu FAIL map panel at %.1f %.1f size %.1f %.1f\n", p.x, p.y, p.w, p.h);
          bad++;
        }
      if (busPage.on) {
        if (busPage.asked) {
          need(310);
          if (!busPage.plan.empty()) need(311);
          for (int i = 0; i < (int)busPage.plan.size(); i++) need(300 + i);
        } else for (int i = 0; i < (int)transit.route.size(); i++) need(400 + i);
      }
      break;
    case Front::GAMES:
      need(99);
      if (gamesPage.mode == GamesPage::LIST)
        for (int i = 0; i < Saves::PLACES; i++) need(400 + i);
      else need(410 + row);
      break;
    case Front::PERSON:
      need(99);
      for (int i = 0; i < PersonPage::TABS; i++) need(1000 + i);
      if (row) need(300 + row);
      break;
    case Front::OPTIONS: need(200 + front.opt); break;
    case Front::KEYS:
      for (int i = 0; i < GU_N; i++) need(100 + i);
      break;
    case Front::TALES:
      need(99);
      if (stories.sure) need(300), need(301);
      else need(400 + row);
      break;
    case Front::BANK:
      need(99), need(400 + Bank::CARD), need(401 + Bank::CARD);
      for (int i = 0; i < Bank::ROWS; i++) need(400 + i);
      break;
    case Front::THINGS:
      need(99);
      if (thingsPage.sure) need(300), need(301);
      else {
        if (Cards::here()) need(490), need(491), need(492);
        if (!thingsPage.tab && !thingsPage.rows().empty()) need(400 + row);
        if (thingsPage.tab == 1)
          for (int i = 0; i < Cards::N + (cards.count() == Cards::N); i++) need(400 + i);
        if (thingsPage.tab == 2) {
          for (int i = 0; i < Stamps::N; i++) need(400 + i);
          need(495);
        }
      }
      break;
    case Front::SENT: need(101), need(102); break;
    case Front::UPDATE:
      need(99);
      for (int i = 0, n = (int)front.renewal().size(); i < n; i++) need(300 + i);
      break;
    case Front::STATS:
      if (Cards::here()) need(101), need(102);
      need(99);
      break;
    case Front::WRONG:
      need(99), need(401);
      if (trouble.stage == Trouble::WRITE) need(400), need(402);
      break;
    case Front::CLIPS: {
      std::vector<int> ids;
      clipPage.rows(ids);
      for (int i = 0; i < (int)ids.size(); i++) need(400 + i);
      need(99);
      break;
    }
    case Front::QUITTING:
    case Front::ASK: need(300), need(301), need(99); break;
    case Front::PHONE:
      need(99);
      if (friends.writing()) need(95), need(96);
      else if (friends.on()) need(400 + row);
      break;
    case Front::ONLINE: need(99), need(300 + row); break;
    case Front::VIEWS: need(400 + row); break;
    case Front::WHEEL:
      need(99);
      if (wheelPage.sure || rims.listen >= 0) need(300), need(301);
      else if (rims.n) need(400 + row);
      break;
    default: break;
  }
  if (state != -1 && !menuMiss) {
    int value = -1;
    if (front.page == Front::WHEEL) {
      if (wheelPage.sure) value = 200;
      else if (rims.listen >= 0) value = 100 + rims.listen;
      else if (rims.cur) value = rims.cur->turns;
    }
    if (front.page == Front::CUSTOM) {
      const int id = customShop.rows()[row];
      if (state >= 1000) value = 1000 + customShop.total();
      else if (state >= 100 && id < CustomShop::SHEET) value = 100 + customShop.now.v[id % CustomShop::SHADE];
      else if (state >= 40) value = 40 + (customShop.near_ < 1);
      else if (state >= 30) value = 30 + (customShop.still > 0);
      else if (state >= 20) value = 20 + customShop.bad;
      else if (state >= 10) value = 10 + customShop.dusk;
      else value = customShop.sheet;
    }
    if (front.page == Front::CHART) {
      if (state >= 500 && state % 100 <= Chart::PATHS) value = 500 + state % 100 + 100 * chart.hidden(state % 100);
      else if (state >= 100) value = 100 + busPage.route;
      else if (state >= 30) value = 30 + busPage.at;
      else if (state >= 20) value = 20 + gDash.pinOn;
      else if (state >= 10) value = 10 + estate.aim.kind;
      else value = chart.armed ? 7 : !busPage.on ? busPage.follows ? 6 : 0 : busPage.asked ? busPage.plan.empty() ? 4 : 5 :
                   busPage.stop >= 0 ? 3 : busPage.route >= 0 ? 2 : 1;
    }
    if (front.page == Front::VIEWS) value = views.*(viewsPage.rows()[viewsPage.at].v);
    if (front.page == Front::ONLINE) value = state >= 10 ? 10 + front.ask : (int)account.page;
    if (front.page == Front::PHONE) {
      if (state >= 400) value = 400 + front.older;
      else if (state >= 300) value = 300 + rivals.room.cars;
      else if (state >= 200) value = 200 + rivals.room.laps;
      else if (state >= 100) value = 100 + (int)net.typed.size();
      else value = !friends.on() ? 9 : friends.racing ? 8 : friends.who.empty() ? 0 :
                   friends.sure >= 0 ? 4 + friends.sure - Friends::REMOVE : friends.more ? 3 :
                   friends.writing() ? 2 : 10 + friends.quick;
    }
    if (front.page == Front::THINGS) {
      if (state >= 500) value = 500 + hero.weapon;
      else if (state >= 400) value = 400 + (int)gear.on(Gear::COAT);
      else if (state >= 300) value = 300 + thingsPage.swap();
      else if (state >= 200) value = 200 + stamps.book.eaten;
      else if (state >= 100) value = 100 + gear.load();
      else if (state >= 10) value = 10 + thingsPage.sure;
      else value = thingsPage.tab;
    }
    if (front.page == Front::UPDATE) value = front.updatePage;
    if (front.page == Front::HOME) value = front.quit;
    if (front.page == Front::HOME || front.page == Front::OPTIONS) {
      if (state >= 30) value = 30 + (front.cities().at != front.cities().now);
      else if (state >= 20) value = 20 + front.dayPart(front.title ? front.startHour : gEnv.hour);
      else if (state >= 10) value = 10 + Env::seasonOf(front.dateNow());
    }
    if (front.page == Front::TALES) value = stories.sure ? 1 + front.opt : 0;
    if (front.page == Front::BANK)
      value = state >= 2000 ? 2000 + bank.has[bank.acc] : state >= 1000 ? 1000 + hero.cash : 100 * bank.acc + bank.sum;
    if (front.page == Front::QUITTING) value = saves.lost || saves.pending(saves.slot);
    if (front.page == Front::WRONG) value = state >= 100 ? 100 + (int)trouble.say.size() : (int)trouble.stage;
    if (front.page == Front::CLIPS) value = clipPage.mode;
    if (front.page == Front::GAMES) value = gamesPage.mode + (gamesPage.full ? 5 : 0) +
        (state >= 10 && saves.pending(gamesPage.row) && gamesPage.here().has ? 10 : 0);
    if (front.page == Front::PERSON) {
      const int id = personPage.current();
      value = personPage.sheet + (personPage.first ? 10 : 0);
      if (state >= 100 && id < Person::N) value = 100 + PersonPage::me().choice(id);
    }
    if (front.page == Front::OPTIONS) {
      const Options d = Saves::wishes();
      const int v[] = {d.music, d.shake, d.invert, d.gain, value, d.sky, value, !d.arcade, d.stick, d.sharp, d.updates, rims.shake,
                       value, d.turns, value, value, d.vol[0], d.vol[1], d.vol[2], value, d.full};
      if (row >= 0 && row <= 20) value = v[row];
    }
    if (state != value) {
      fprintf(stderr, "menu FAIL page %d row %d value %d expected %d\n", front.page, row, value, state);
      menuMiss = true;
    }
  }
  if (bad) menuMiss = true;
  fprintf(stderr, "menu %s title %d page %d row %d expected %d/%d spots %zu canvas %.0f %.0f\n",
          bad || menuMiss ? "FAIL" : "ok",
          front.title, front.page, row, expected, wanted, Menu::spots.size(), ink.W, ink.H);
}
