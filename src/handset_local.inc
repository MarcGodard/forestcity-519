// Inside Handset. Local conversations never go through the multiplayer address book.
  struct Text {
    std::string from, words, when, reply;
    Work::Shift shift;
    int app = 0;
  };
  struct Mail {
    std::vector<Text> texts;
    float delay = 90, cover = 0;
    bool town = false, unread = false, invited = false, called = false;
    int at = 0;
  } mail;
  static Text thanks(const tale::Memory &m) {
    const std::string key = m.of->key;
    if (key == "kettle") return {"Doreen", m.get("said") ?
        "Alf brought the kettle back. On loan, he says. Due in 2064. Thanks for telling him, dear." :
        "Found my good tart tin in the last box. Come by hungry. Thank you for taking that box."};
    if (key == "garage") return {"Walt", m.get("end") == tale::garage::SOLD ?
        "Rained all night. First dry morning in the shop in years. Thanks. I miss that car." :
        "Heard a Bandit on Dundas. Stood up to look. Still do that. Thanks for the summer."};
    if (key == "water") return {"Jo", "I went on Sunday. Told her where the tin had been. Stayed till the sprinklers came on. Thank you."};
    if (key == "shift") return {"Rosa", m.get("cookies") ?
        "Gus was early on Tuesday. Made him go round again past the cookie works. Thanks for that." :
        "Press nine is so loud I can't hear the phone. Best sound in London. Thank you."};
    if (key == "oval") return {"Denise", "Found my nine sixteenths. In my own pocket. You can stop looking. Thanks for making room."};
    if (key == "oak") return {"Beth", "I took soup across the street. Got two dinners and a pie back. I get it now. Thanks."};
    return {};
  }
  void loadMail() {
    mail = Mail(), work.worked = Work::Shift();
    for (auto &s : stories.all_) {
      if (!s.m.over() || !s.m.get("texted")) continue;
      Text t = thanks(s.m);
      if (!t.from.empty()) mail.texts.push_back(t);
    }
  }
  Text nextText() {
    const auto &j = work.worked;
    if (!mail.invited && j.job && !work.rest() && (gEnv.live || j.until() >= (int)(gEnv.hour * 60) + 60 * Work::HOURS + 30)) {
      mail.invited = true;
      const std::string name = j.job->what;
      const std::string line = name == "coffee shop" ? "Cover a shift? Someone ordered 18 different coffees. In one car." :
                               name == "garage" ? "Can you cover a shift? Found the ten millimetre socket. Should be a good day." :
                               name == "supermarket" ? "Can you take a shift? The carts are halfway to St. Thomas again." :
                               name == "restaurant kitchen" ? "Could you take a shift? Everyone in London wants fries at once." :
                               "Can you cover another shift? We saved your favourite mug.";
      return {plainly(std::string(j.job->map).substr(0, std::string(j.job->map).find(" JOB"))), line + fmt(" Four hours, $%ld.", j.pay()), "", "", j};
    }
    const auto &r = gigs.regular;
    if (!mail.called && r.app && gigs.rating >= 4 && !gigs.bar(r.app)) {
      mail.called = true;
      const std::string name = net.on() && !net.me.empty() ? net.me : "Dex";
      return {r.name, r.app == Gigs::DRIVER ?
          "Asked for you by name, " + name + ". Another ride? Even the train on Richmond was good company with you." :
          "Hey " + name + ", can you do another delivery? You found my door on the first try. My family still can't.", "", "", {}, r.app};
    }
    if (Stories::on()) for (auto &s : stories.all_) {
      if (!s.m.over() || s.m.get("texted")) continue;
      Text t = thanks(s.m);
      if (t.from.empty()) continue;
      s.m.set("texted", 1), stories.changes++;
      return t;
    }
    return {};
  }
  void post(float dt) {
    if (!Stories::here()) return;
    const bool safe = missions.cur < 0 && !stories.run_ && !police.wanted() && !hero.dead && !hero.busted &&
                      !places.busy() && !missions.talking() && !Gigs::sitting() && !riding.on && !active() && !hud.help;
    if (!safe || request() || friends.newsT > 0) mail.cover = 0;
    mail.cover = std::max(0.f, mail.cover - dt);
    mail.delay = std::max(0.f, mail.delay - dt);
    if (mail.delay > 0 || !safe || request() || friends.newsT > 0 || mail.unread || missions.restT > 0 || missions.failT > 0 || net.typing || !gDash.line.empty() ||
        !gDash.big.empty() || !stamps.pending.empty() || (friends.on() && friends.fresh())) return;
    Text t = nextText();
    if (t.from.empty()) {
      mail.delay = 20;
      return;
    }
    t.when = Env::clock(gEnv.hour);
    mail.texts.insert(mail.texts.begin(), t);
    mail.delay = 360, mail.cover = 8, mail.unread = true;
    gigs.nextT = std::max(gigs.nextT, mail.cover + 2);
    snd.play(SX_BUZZ, .6f);
  }
  static bool playersWaiting() { return friends.on() && (friends.fresh() || !friends.asks.empty()); }
  void openBook() {
    bookCount = scroll = mail.at = 0;
    mail.town = !mail.texts.empty() && !playersWaiting() && (mail.unread || !friends.on());
    friends.open();
  }
  bool tabs() const { return !mail.texts.empty() && friends.on() && friends.who.empty(); }
  std::string answer(const Text &t) const {
    if (t.shift.job) return "Pin shift";
    if (!t.app || gigs.regular.taken) return t.reply.empty() ? "Say thanks" : "Close";
    if (missions.cur >= 0 || missions.restT > 0) return "Between jobs only";
    if (police.wanted()) return "Lose the police";
    if (gigs.rating < 4) return "Need 4 stars";
    if (const char *q = gigs.bar(t.app)) return q;
    return std::string("See ") + Gigs::app(t.app) + " offer";
  }
  void reply() {
    auto &t = mail.texts[mail.at];
    if (mail.at == 0) mail.unread = false;
    if (t.shift.job) {
      gDash.pin = Work::at(*t.shift.job), gDash.pinOn = true;
      t.reply = "I've got the address.";
      gigs.row.clear();
      gDash.hint("Shift marked on the map", 2);
    } else if (t.app && !gigs.regular.taken) {
      if (missions.cur >= 0 || missions.restT > 0 || police.wanted() || gigs.rating < 4 || gigs.bar(t.app))
        return snd.play(SX_TAP, .4f, 0, .7f);
      gigs.as = t.app, gigs.requested = true, gigs.nextT = 3;
      gigs.row.clear(), gigs.clearChoices(), gigs.showBids();
      t.reply = "I'll look for you.";
    } else if (!t.reply.empty()) gigs.row.clear();
    else t.reply = "Good to hear from you!";
    snd.play(SX_TAP, .5f, 0, 1.3f);
  }
  void directory() const {
    for (int i = 0; i < 2; i++) {
      const bool on = i == (int)mail.town;
      const float x = 23 + 130 * i;
      ink.box(x, 92, 124, 32, 12, c(on ? mint : 0x102f46));
      ink.text(FN_BODY, 15, x + 61, 108, c(on ? night : snow), i ? "London" : "Players", 0);
      ink.icon(IC_CHEV, x + (i ? 111 : 13), 108, 10, c(on ? night : mint), Ink::Fx(), i ? PI * .5f : -PI * .5f);
      if (i ? mail.unread : playersWaiting()) ink.disc(x + 113, 93, 5, c(0xff4359));
    }
  }
  void localTexts() {
    const Text &t = mail.texts[mail.at];
    const auto pale = c(0xadd6ee);
    const float y = tabs() ? 153 : 126;
    portrait(47, y, t.from, 0);
    ink.fit(FN_CAPS, 20, 74, y, c(mint), t.from, 126);
    ink.fit(FN_BODY, 14, 273, y, pale, t.when, 68, 1);
    float size = 17;
    auto lines = ink.fold(FN_BODY, size, t.words, 223);
    while (lines.size() > 5 && size > 12) lines = ink.fold(FN_BODY, --size, t.words, 223);
    const float bottom = y + 40 + lines.size() * 20;
    ink.disc(28, bottom - 5, 5, c(0x28506a));
    ink.box(24, y + 27, 249, bottom - y - 27, 15, c(0x28506a));
    for (size_t i = 0; i < lines.size(); ++i) ink.fit(FN_BODY, size, 37, y + 44 + 20 * i, c(snow), lines[i], 223);
    if (!t.reply.empty()) {
      ink.box(62, bottom + 9, 212, 32, 14, c(mint));
      ink.disc(271, bottom + 36, 5, c(mint));
      ink.fit(FN_BODY, 16, 168, bottom + 25, c(night), t.reply, 190, 0);
    } else if (t.shift.job) {
      const int end = t.shift.until();
      const std::string note = work.rest() ? "Rest before the next shift" : gEnv.live || end >= 2880 ? "Open all day" :
          end < (int)(gEnv.hour * 60) + 60 * Work::HOURS ? "No shifts right now" : "Start by " + Week::clock(end - (int)Work::HOURS * 60);
      ink.fit(FN_BODY, 16, 150, bottom + 23, c(mint), note, 244, 0);
    } else if (t.app) ink.text(FN_BODY, 16, 150, bottom + 23, c(mint), "Big tip for five stars", 0);
    bookFrom = std::min(std::max(bookFrom, std::max(0, mail.at - 2)), std::max(0, std::min(mail.at, (int)mail.texts.size() - 3))), bookCount = std::min(3, (int)mail.texts.size()), bookTop = 355;
    for (int i = bookFrom; i < bookFrom + bookCount; i++) {
      const bool on = i == mail.at;
      const auto &a = mail.texts[i];
      const float v = bookTop + (i - bookFrom) * 53 + 26;
      ink.box(22, v - 23, 256, 46, 13, c(on ? 0xd5faff : 0x12334b));
      portrait(48, v, a.from, 0);
      ink.fit(FN_BODY, 16, 74, v, c(on ? night : snow), a.from, 110);
      ink.fit(FN_BODY, 14, 266, v, on ? c(0x185270) : pale, a.app ? Gigs::app(a.app) : a.shift.job ? "Shift" : "Story", 80, 1);
    }
    footer(answer(t));
  }
