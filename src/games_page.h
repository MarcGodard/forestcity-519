#pragma once
// ---- the page SAVED GAMES of the menu
// ---------------------------------------- Five places for games he plays
// alone, on a sheet at the left, and beside it whoever he is in the one that is
// chosen. The game online is not here: see Net::choose().
struct GamesPage {
  enum Mode { LIST, CARD, SURE, REALLY, TYPE } mode = LIST;
  enum Does { PLAY, RENAME, COPY, DELETE, BACK, KEEP, DO_IT };
  enum Out { STAY, LEAVE, GO };
  bool full = false; // he wants a new game and there is no place: one has to go
  int row = 0, at = 0; // the place; the button under it
  bool typing = false, bad = false, playing = false; // playing: from the pause
  std::string typed, note,
      busy; // busy: what ends when he takes another game now
  std::string name[Saves::PLACES], home[Saves::PLACES];
  Look look[Saves::PLACES];
  bool fresh = false; // GO: a new game in this place

  void open(bool playing_, bool full_, const std::string &busy_);

  void close();
  void read();

  const Saves::Place &here() const;
  const Look *who() const;
  struct Button {
    std::string s, more;
    int does;
  };
  std::vector<Button> buttons() const;

  static std::string lines(const SaveData &d, const std::string &home);

  std::string words() const;

  void say(const std::string &s, bool bad_ = false);
  void to(Mode m);

  Out act(int does);

  // Typed letters come here before the game sees them, see Account::key().
  bool key(int k, bool again, const char *text);

  void put(const std::string &s);

  Out steer(int dx, int dy, bool ok, bool esc, int hit, int over);

  template <class F>
  void draw(float x, float y, float w, float h, F &&spot) const {
    const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    ink.plate(x, y, w, h, .88f, 12);
    float q = y + 32;
    ink.fit(FN_STEN, 25, x + 28, q, C(Ink::CAB),
            mode == LIST ? full ? "ALL FIVE PLACES ARE TAKEN"
                                : "THE GAMES YOU PLAY ALONE"
                         : name[row],
            w - 56);
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    q = y + 70;
    if (mode == LIST) {
      if (full)
        ink.fit(FN_BODY, 18, x + 28, q + 12, C(Ink::PAPER),
                "Which one makes room for the new game?", w - 56),
            q += 30;
      const float rh = std::min(70.f, (y + h - 30 - q) / Saves::PLACES);
      for (int i = 0; i < Saves::PLACES; i++, q += rh) {
        const Saves::Place &p = saves.place[i];
        const bool on = i == row;
        const vec4 fg = C(on ? Ink::NIGHT : Ink::PAPER),
                   soft = C(on ? 0x4a3c10 : 0xc9c2ae);
        ink.box(x + 18, q + 2, w - 36, rh - 5, 8, C(on ? Ink::CAB : 0x24222a));
        spot(x + 18, q, w - 36, rh, i);
        ink.text(FN_STEN, 28, x + 46, q + rh * .5f, fg, fmt("%d", i + 1), 0);
        if (!p.has) {
          ink.text(FN_CAPS, 18, x + 74, q + rh * .5f,
                   p.bad ? C(0xff8a6a) : soft,
                   p.bad ? "CANNOT BE READ" : "FREE: A NEW GAME");
          continue;
        }
        const std::string when =
            saves.runs(i) ? "playing" : Saves::date(p.d.played);
        ink.text(FN_BODY, 16, x + w - 32, q + rh * .33f, soft, when, 1);
        ink.fit(FN_CAPS, 19, x + 74, q + rh * .33f, fg, name[i],
                w - 130 - ink.width(FN_BODY, 16, when));
        ink.fit(FN_BODY, 16, x + 74, q + rh * .69f, soft,
                "$" + commas(p.d.cash + p.d.bank[0] + p.d.bank[1]) + ",  " +
                    home[i] + ",  " + Saves::time_(p.d.secs),
                w - 110);
      }
    } else {
      q += 18;
      for (auto &l : ink.wrap(FN_BODY, 19, words(), w - 60))
        ink.text(FN_BODY, 19, x + 28, q, C(Ink::PAPER), l), q += 26;
      q += 14;
      if (mode == TYPE) {
        ink.box(x + 18, q - 14, w - 36, 42, 8, C(0x121016), {0, 0, 0, -1}, 2,
                C(Ink::CAB));
        const float e = ink.width(FN_BODY, 21, typed);
        ink.text(FN_BODY, 21, x + 32, q + 7,
                 C(typed.empty() ? Ink::DUST : Ink::PAPER),
                 typed.empty() ? "no name: home and date" : typed);
        if (fmod(Net::real(), 1) < .55)
          ink.box(x + 34 + e, q - 5, 2, 24, 0, C(Ink::CAB));
        q += 52;
      }
      int i = 0;
      for (auto &b : buttons()) {
        const bool on = i == at;
        ink.box(x + 18, q, w - 36, 40, 8, C(on ? Ink::CAB : 0x24222a));
        ink.text(FN_CAPS, 19, x + 34, q + 20.5f,
                 C(on ? Ink::NIGHT : Ink::PAPER), b.s);
        ink.text(FN_BODY, 17, x + w - 34, q + 20,
                 C(on ? Ink::NIGHT : Ink::DUST), b.more, 1);
        spot(x + 18, q - 1, w - 36, 42, 10 + i++);
        q += 46;
      }
    }
    if (!note.empty())
      ink.fit(FN_BODY, 17, x + 30, y + h - 16, C(bad ? 0xff8a6a : 0x7af08a),
              note, w - 60);
  }
};
extern GamesPage gamesPage;
