#pragma once
// ============================================================================
//  26c. FRIENDS
//      The contacts in his phone: people met in a shared world who have said
//      yes as well, texts between them, whether he hides from them on the map,
//      and whom he has blocked. No digits: a "number" is only a place in the
//      other phone. An offer comes up on the street, E and T answer it;
//      everything else is on a page of its own, from the phone (T) or under
//      MULTIPLAYER. The server keeps it all by account (its src/friends.js) and
//      names a contact by a ref that means nothing to anybody else. Names and
//      whatever else others have written pass Net::plain() before anybody draws
//      them. An older server never says that it has a phone: then there is none
//      of this.
// ============================================================================

struct Friends {
  struct Card {
    std::string ref, name, world;
    bool on = false;
    int fresh = 0;
  };
  struct Said {
    bool mine;
    double at;
    std::string text;
  };
  struct Heard {
    std::string name, text;
    double at;
  };
  struct Spot {
    std::string ref;
    vec3 p;
  };
  std::vector<Card> card, blocked,
      gone; // gone: no contacts any more since less than a week, to be blocked
            // or reported
  std::vector<Said> said; // texts with the one whose page is open
  std::deque<Heard>
      heard; // who has said something on the street, the last line of each
  std::vector<Spot> spot_; // contacts on the map
  double spotT = 0;
  std::string news, newsOf; // a text that has just come
  float newsT = 0;
  bool there = false;  // this server has contacts
  bool unseen = false; // he is on nobody's map
  bool wants = false;  // the page is to be opened from the street
  std::string asks;    // who has offered his number just now
  double askAt = 0; // the real time: the page can be open meanwhile, and then
                    // the game stands still
  float cardA = 0, metT = 0;
  std::string met; // the one beside him, and how long already
  std::string note;
  bool good = false, live = false; // about note; the page is before him
  static constexpr float
      LASTS = 25,
      SOON = .8f, REACH = 12,
      EAR = 100; // seconds an offer stays up, and those before it takes an
                 // answer: that key was meant for something else; the last two
                 // as the server has them, metres

  bool on() const;
  const Card *of(const std::string &name) const;

  bool shut(const std::string &name) const;

  static const Card *in(const std::vector<Card> &l, const std::string &ref);

  float asked() const;
  int fresh() const;

  const Card *by(const std::string &ref) const;
  static bool isRef(const std::string &s);
  static void tell(const char *t, const std::string &more);
  static std::string named(const std::string &n);

  // ---- what the server says ----
  static Card read(const Js &j);

  void sort();

  bool hear(const Js &m);

  void add(bool mine, const std::string &s, int ago);

  void hears(const Js &m);

  static std::string key(const std::string &ref);
  void word(const std::string &s, bool well);

  // ---- on the street ----
  static float away(const Net::Guest &g);
  static bool still(vec3 v);
  bool free() const;
  void answer(bool yes);

  void frame();

  static bool
  mine(); // E and T are for whatever else he stands at, and a moment longer
  void onMap();

  void step(float dt);

  void draw(bool help);

  // Where nothing else of the picture has its place yet: there, under what is
  // there, or at the left, where he does not hide himself. The card of a house
  // for sale stands where this one would.
  static std::pair<float, float> room(float x, float y, float w, float h);

  void notice() const;

  static void shell(float x, float y, float w, float h, unsigned col,
                    const std::string &title);

  std::string brief() const;

  // ---- the page ----
  enum Does {
    ANSWER,
    ONE,
    TRADE,
    WRITE,
    SEND,
    UNSEEN,
    MORE,
    REMOVE,
    BLOCK,
    REPORT,
    UNBLOCK,
    BACK,
    SURE
  };
  struct Row {
    int does;
    std::string a, b,
        id;           // id: a ref, or the name of somebody who is no contact
    std::string head; // over the first of its kind
    bool dim = false;
    unsigned dot = 0;
  };
  std::string who, ref;   // the one whose page it is, empty: the list. ref is
                          // empty for who is no contact
  bool more = false;      // of a contact: what is seldom needed
  int quick = 0, was = 0; // was: the row of the list he came from
  mutable std::vector<Row> drawn; // what the mouse points at
  Row on_{-1}; // the row the cursor is on: others may come and go around it
  int at = 0, sure = -1; // sure: what he is asked about once more
  void open();

  void close();
  void leave();
  void hush();

  bool writing() const;
  static const std::vector<const char *> &quicks();

  static std::string since(double at);

  static std::string metres(float d);
  static std::string where(const Card &c);
  const Net::Guest *guest(const std::string &name) const;

  std::vector<Row> rows() const;

  static const char *verb(int does);
  std::string question() const;

  void act(const Row &r);

  void top();
  void back();

  std::string page_;
  std::string key_() const;
  // True: leave. hit, over: what the mouse has clicked and lies on, -1 nothing.
  bool steer(int dx, int dy, bool ok, bool esc, int hit, int over);

  template <class F>
  void draw(float x, float y, float w, float h, F &&spot) const {
    const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    ink.fit(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB),
            who.empty() ? "CONTACTS" : who, w - 160);
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    float q = y + 86;
    const auto say = [&](const std::string &s, unsigned c) {
      for (auto &l : ink.fold(FN_BODY, 18, s, w - 60))
        ink.text(FN_BODY, 18, x + 28, q, C(c), l), q += 25;
    };
    const auto r = rows();
    drawn = r;
    if (!on())
      say(net.phase == Net::LOBBY || net.phase == Net::IN
              ? "This server has no phone book yet."
              : "There is no line to the others just now.",
          Ink::PAPER);
    else if (sure >= 0)
      say(question(), Ink::PAPER);
    else if (who.empty() && card.empty())
      say("Nobody yet. Stand next to another player and press E, or choose him "
          "here while he is near: if he says yes as well, you are in each "
          "other's phone. It is the phone of the game: no real phone number is "
          "asked for.",
          Ink::PAPER);
    else if (by(ref))
      ink.text(FN_BODY, 17, x + w - 124, y + 24, C(Ink::DUST), where(*by(ref)),
               1);
    else if (in(gone, ref))
      say("No contact any more. For a week you can still block and report " +
              who + ", and what " + who + " has written to you goes along.",
          Ink::PAPER);
    else if (!who.empty() && !shut(who))
      for (auto &h : heard)
        if (h.name == who)
          say("\"" + h.text + "\"", Ink::PAPER);
    const bool thread = on() && by(ref) && sure < 0 && !more;
    if (thread) { // the rows stay at the bottom, the texts above them
      const float low = y + h - 18 - 42 * r.size();
      if (!note.empty())
        ink.fit(FN_BODY, 17, x + 28, low - 12, C(good ? 0x7af08a : 0xff8a6a),
                note, w - 60);
      talk(x + 28, y + 70, w - 56, low - (note.empty() ? 6 : 28));
      q = low;
    }
    if (!note.empty() && !thread)
      say(note, good ? 0x7af08a : 0xff8a6a);
    if (!thread)
      q += 4;
    // As many rows as there is room for, with the one he is on among them.
    const float end = y + h - 14, step = 42;
    const int n = (int)r.size();
    int from = std::max(0, std::min(at, n - 1));
    for (float room = end - q - step;
         from > 0 && (room -= step + (r[from - 1].head.empty() ? 0 : 26)) >= 0;)
      from--;
    for (int i = from; i < n; i++) {
      if (!r[i].head.empty()) {
        if (q + 26 + step > end)
          break;
        ink.text(FN_CAPS, 14, x + 30, q + 12, C(Ink::DUST), r[i].head, -1),
            q += 26;
      }
      if (q + step > end)
        break;
      if (r[i].does == WRITE && writing())
        field(x + 18, q, w - 36);
      else
        row(r[i], i == at, x + 18, q, w - 36, spot, i);
      if (r[i].does == SEND && i == at)
        for (int k : {0, 1})
          ink.icon(IC_CHEV,
                   x + w - (k ? 34 : 72 + ink.width(FN_BODY, 16.5f, r[i].b)),
                   q + 18.5f, 12, C(Ink::NIGHT), Ink::Fx(),
                   (k ? 1 : -1) * PI / 2);
      q += step;
    }
  }
  // The texts, the last one at the bottom, as many as fit.
  void talk(float x, float top, float w, float low) const;

  static void field(float x, float q, float w);

  static void clip(Face f, float sz, float x, float y, vec4 c, std::string s,
                   float room);

  template <class F>
  static void row(const Row &r, bool on, float x, float q, float w, F &&spot,
                  int i) {
    const vec4 fg = Ink::C(on ? Ink::NIGHT : r.dim ? Ink::DUST : Ink::PAPER);
    const float m = q + 18.5f, a = x + (r.dot ? 38 : 16);
    ink.box(x, q, w, 37, 8, Ink::C(on ? Ink::CAB : 0x24222a));
    if (r.dot)
      ink.disc(x + 21, m, 6, Ink::C(r.dot));
    ink.fit(FN_CAPS, 18, a, m + .5f, fg, r.a, w * .5f - 20);
    clip(FN_BODY, 16.5f, x + w - (r.does == SEND && on ? 40 : 16), m,
         Ink::C(on ? Ink::NIGHT : Ink::DUST), r.b, w * .5f - 30);
    spot(x, q, w, 37, i);
  }
};
extern Friends friends;
