// ---- the page SAVED GAMES of the menu ----------------------------------------
// Five places for games he plays alone, on a sheet at the left, and beside it whoever he is in the one that is chosen. The game online is not here: see Net::choose().
struct GamesPage {
  enum Mode { LIST, CARD, SURE, REALLY, TYPE } mode = LIST;
  enum Does { PLAY, RENAME, COPY, DELETE, BACK, KEEP, DO_IT };
  enum Out { STAY, LEAVE, GO };
  bool full = false;  // he wants a new game and there is no place: one has to go
  int row = 0, at = 0, top = 0;  // the place; the button under it
  bool typing = false, bad = false, playing = false;  // playing: from the pause
  std::string typed, note, busy;                      // busy: what ends when he takes another game now
  std::string name[Saves::PLACES], home[Saves::PLACES];
  Look look[Saves::PLACES];
  bool fresh = false;  // GO: a new game in this place

  void open(bool playing_, bool full_, const std::string &busy_) {
    mode = LIST, at = top = 0, playing = playing_, full = full_, typing = bad = fresh = false, busy = busy_;
    note.clear();
    if (playing) saves.flush();  // so that his own row says how it is now
    saves.again();
    row = saves.slot;
    if (!full && !saves.news.empty()) say(saves.news), saves.news.clear();
    read();
    personPage.yaw = -.35f, personPage.zoom = 0;
  }
  void close() { typing = false; }
  // Before the first save the slot on disk can still be empty or hold the old game.
  Saves::Place live;
  const Saves::Place &place(int i) const { return saves.pending(i) ? live : saves.place[i]; }
  void read() {
    if (saves.pending(saves.slot)) live = {true, false, saves.take()};
    for (int i = 0; i < Saves::PLACES; i++) {
      if (!place(i).has) continue;
      const SaveData &d = place(i).d;
      name[i] = Saves::called(d), home[i] = Saves::where(d);
      Karma k;
      k.set(d.karma);
      look[i] = dressed(d.person, d.outfit, d.hair, k.step_);
    }
  }
  const Saves::Place &here() const { return place(row); }
  const Look *who() const { return here().has ? &look[row] : nullptr; }
  struct Button {
    std::string s, more;
    int does;
  };
  std::vector<Button> buttons() const {
    if (mode == SURE || mode == REALLY)
      return {{"KEEP GAME", "", KEEP}, {full ? "REPLACE GAME" : "DELETE GAME", "", DO_IT}};
    if (mode == TYPE) return {{"SAVE NAME", "", DO_IT}, {"CANCEL", "", KEEP}};
    const bool here = saves.runs(row);
    const char *info = here ? "Playing now" : !playing ? "" :
                       saves.pending(saves.slot) ? "Leaves your unsaved game" : "Saves your current game first";
    std::vector<Button> b{{here ? "RESUME" : "PLAY", info, PLAY},
                          {"RENAME", "", RENAME}, {"COPY", saves.vacant() < 0 ? "No free slots" : "To a free slot", COPY}};
    if (!here) b.push_back({"DELETE", "", DELETE});
    b.push_back({"BACK", "", BACK});
    return b;
  }
  static std::string lines(const SaveData &d, const std::string &home) {
    const long b = d.bank[0] + d.bank[1];
    const int n = (int)d.rides.size();
    return "$" + commas(d.cash) + (b ? ", $" + commas(b) + " in the bank" : "") + ", " + home + (n ? fmt(", %d car", n) + (n > 1 ? "s" : "") : "") + ", " + Saves::time_(d.secs) + " played";
  }
  std::string words() const {
    if (mode == TYPE) return "Leave the name blank to use your home and start date.";
    if (mode == REALLY) return name[row] + (full ? " will be lost when you start a new game." : " will be deleted.") + " You cannot undo this.";
    return name[row] + ". " + lines(here().d, home[row]) +
           (saves.pending(row) ? ". Waiting for the first save." : ". Last played " + Saves::date(here().d.played) + ".") +
           (mode == CARD && playing && !saves.runs(row) ? busy : "");
  }
  void say(const std::string &s, bool bad_ = false) { note = s, bad = bad_; }
  void to(Mode m) { mode = m, at = top = 0, typing = m == TYPE; }

  Out act(int does) {
    const bool was = mode == TYPE;
    note.clear();
    if (does == PLAY) return fresh = false, GO;
    if (does == RENAME) typed = here().d.title, to(TYPE);
    else if (does == COPY) {
      const int j = saves.vacant();
      if (j < 0) return say("All five slots are full. Delete a game first.", true), STAY;
      if (!saves.copy(row, Net::plain(name[row], 60) + " (copy)")) return say("It could not be written.", true), STAY;
      read(), row = j, to(LIST), say("Game copied.");
    } else if (does == DELETE) to(SURE);
    else if (does == BACK) to(LIST);
    else if (does == KEEP) {
      const bool card = was || !full;
      to(card ? CARD : LIST);
      if (card) at = was ? 1 : 3;
    } else if (was) {
      while (!typed.empty() && typed.back() == ' ') typed.pop_back();
      if (!saves.rename_(row, typed)) say("It could not be written.", true);
      read(), to(CARD), at = 1;
    } else if (mode == SURE) to(REALLY);
    else if (full) return fresh = true, GO;
    else if (!saves.drop(row)) to(CARD), say("It could not be deleted.", true);
    else to(LIST), say("Deleted.");
    return STAY;
  }
  // Typed letters come here before the game sees them, see Account::key().
  bool key(int k, bool again, const char *text) {
    if (k == 53) {
      if (!again) act(KEEP);
    } else if (k == 36 || k == 76) {
      if (!again) act(buttons()[at].does);
    } else if (k == 125 || k == 126 || k == 48) at ^= 1;
    else if (k == 51) {
      while (typed.size() > 1 && (typed.back() & 0xc0) == 0x80) typed.pop_back();
      if (!typed.empty()) typed.pop_back();
    } else if (text) put(text);
    return true;
  }
  void put(const std::string &s) { typed = Net::plain(typed + s, std::max<size_t>(30, typed.size())); }

  Out steer(int dx, int dy, bool ok, bool esc, int hit, int over) {
    const auto click = [](float p) { snd.play(SX_CLICK, .3f, 0, p); };
    if (mode == LIST) {
      const int n = Saves::PLACES;
      if (esc) return LEAVE;
      if (dy) row = (row + dy + n) % n, note.clear(), click(1.6f);
      if (over >= 0 && over < n && over != row) row = over, note.clear(), click(1.6f);
      if (hit >= 0 && hit < n) row = hit, ok = true;
      if (!ok) return STAY;
      click(1.8f);
      if (here().bad) return say("This one cannot be read just now. Its file is still in the folder of the games.", true), STAY;
      if (!here().has) return fresh = true, GO;
      return to(full && !saves.runs(row) ? SURE : CARD), note.clear(), STAY;
    }
    const auto b = buttons();
    const int n = (int)b.size();
    if (esc && mode == REALLY) return click(1.3f), to(SURE), STAY;
    if (esc) return click(1.3f), act(mode == CARD ? BACK : KEEP);
    if (dy || (dx && mode != CARD)) at = (at + (dy ? dy : dx) + n) % n, click(1.6f);
    if (over >= 10 && over < 10 + n) at = over - 10;
    if (hit >= 10 && hit < 10 + n) at = hit - 10, ok = true;
    return ok ? click(1.8f), act(b[at].does) : STAY;
  }
  void draw(float x, float y, float w, float h) {
    const bool list = mode == LIST;
    const auto b = list ? std::vector<Button>() : buttons();
    const std::string title = list ? full ? "ALL SLOTS FULL" : "SAVED GAMES" :
                              mode == CARD ? fmt("SLOT %d", row + 1) : typing ? "RENAME GAME" :
                              mode == REALLY ? full ? "REPLACE IT FOR GOOD?" : "DELETE IT FOR GOOD?" :
                              full ? "REPLACE GAME?" : "DELETE GAME?";
    const std::string info = list ? full ? "Which game should the new one replace?" : "" : words();
    const float bottom = note.empty() ? 13 : 26 + 24 * ink.fold(FN_BODY, 18, note, w - 48).size();
    const float head = 74 + 24 * ink.fold(FN_BODY, 18, info, w - 48).size() + (info.empty() ? 0 : 12);
    const float step = list ? std::min(68.f, (h - head - bottom) / Saves::PLACES) : 45;
    const int count = (int)b.size();
    const int shown = list ? Saves::PLACES : std::clamp((int)((h - head - bottom) / step) - typing, 1, count);
    h = head + step * (shown + typing) + bottom;
    ink.plate(x, y, w, h, .94f, 10);
    Menu::heading(x, y, w, title);
    Menu::text(x, y + 72, w, info);
    float q = y + head;
    if (list) {
      for (int i = 0; i < Saves::PLACES; i++, q += step) {
        const auto &p = place(i);
        const bool on = i == row;
        const auto fg = Ink::C(on ? Menu::DARK : Menu::WHITE), sub = Ink::C(on ? Menu::DARK : Menu::SOFT);
        const float mid = q + (step - 5) * .5f;
        Menu::row(400 + i, x + 18, q, w - 36, step - 5, on, fmt("%d", i + 1));
        if (!p.has) {
          ink.text(FN_CAPS, 20, x + 66, mid, p.bad && !on ? Ink::C(Menu::CORAL) : fg, p.bad ? "CANNOT READ GAME" : "NEW GAME");
          continue;
        }
        const std::string when = saves.runs(i) ? "Playing now" : Saves::date(p.d.played);
        ink.text(FN_BODY, 16, x + w - 34, mid - 11, sub, when, 1);
        const float room = w - 114 - ink.width(FN_BODY, 16, when);
        std::string label = name[i];
        if (ink.width(FN_BODY, 18, label) > room) {
          const auto parts = ink.fold(FN_BODY, 18, label, room - 16);
          label = parts.empty() ? "" : parts.front() + "...";
        }
        ink.fit(FN_BODY, 18, x + 66, mid - 11, fg, label, room);
        ink.fit(FN_BODY, 16, x + 66, mid + 11, sub, "$" + commas(p.d.cash + p.d.bank[0] + p.d.bank[1]) + ",  " + home[i] + ",  " + Saves::time_(p.d.secs), w - 100);
      }
    } else {
      if (typing) {
        ink.box(x + 18, q, w - 36, 40, 6, Ink::C(Menu::DARK), {0, 0, 0, -1}, 2, Ink::C(Menu::MINT));
        size_t from = 0;
        while (from < typed.size() && ink.width(FN_BODY, 20, typed.substr(from)) > w - 80)
          ink.letter(FN_BODY, typed, from), ++from;
        const float e = ink.text(FN_BODY, 20, x + 34, q + 20, Ink::C(Menu::WHITE), typed.substr(from));
        if (fmod(Net::real(), 1) < .55) ink.box(x + 36 + e, q + 8, 2, 24, 0, Ink::C(Menu::MINT));
        q += step;
      }
      float room = w - 36;
      const int end = Menu::window(x + 18, q, room, step * shown - 5, count, at, top, step);
      for (int i = top; i < end; i++, q += step) {
        const bool danger = b[i].does == DELETE || (!typing && b[i].does == DO_IT);
        Menu::row(410 + i, x + 18, q, room, 40, i == at, b[i].s, b[i].more, danger ? Menu::DANGER : Menu::ACTION);
      }
    }
    if (!note.empty()) Menu::text(x, q + 6, w, note, bad ? Menu::CORAL : Menu::MINT);
  }
};
static GamesPage gamesPage;
