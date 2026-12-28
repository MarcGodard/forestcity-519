#pragma once
// ============================================================================
//  23. FRONT END
//      The title over a flight through the city, the pause menu with its
//      pages, the options and the count of what the player has been up to.
//      Everything works from the keyboard and with the mouse.
// ============================================================================

struct Tally { // since the game was started
  double way[4] = {};
  int stolen = 0, crashes = 0, wrecks = 0, busts = 0, wipes = 0;
  int cruisers = 0, armour = 0, birds = 0, army = 0,
      wave = 0;      // of the wrecks: police cars, tanks and LAVs, helicopters;
                     // armies beaten; wave: how many of this chase are counted
  bool shot = false; // the helicopter that is falling is counted
  float air = 0, top = 0;
  long earned = 0, cashWas = 40;
  double secs = 0;
  float airT = 0;
  vec3 last;
  bool seeded = false;
  float hitT = 9;
  int takenVeh = -1;
  uint32_t takenGen =
      0; // way: metres on foot, on the board, at the wheel, on two wheels
  void step(float dt);
};

struct Front {
  enum Page {
    HOME,
    KEYS,
    OPTIONS,
    STATS,
    CHART,
    ONLINE,
    CLIPS,
    UPDATE,
    PERSON,
    WHEEL,
    BANK,
    GAMES,
    PHONE,
    THINGS,
    CUSTOM,
    TALES,
    ASK,
    SENT,
    WRONG
  } page = HOME;
  int sel = 0, opt = 0, tab = GU_FOOT;
  float t = 0, pageT = 0;
  bool travel = false; // to cities().at
  bool renew = false;  // closes to put in the new version
  bool quit = false, title = true, direct = false, asked = false;
  Tally
      tally; // asked: QUIT in the middle of a game wants a second press.
             // direct: the map was opened from the game and closes back into it
  bool shake = true, invert = false;
  int sharp = 0; // the option "Picture": 0 smooth, 1 sharp, 2 fast
  int gain = 2, sky = 0, startDay = 0;
  float startHour = 17.1f; // options
  bool hourHis = false,
       dayHis = false; // he has set those himself on the title: they hold for
                       // whatever he starts
  int play = -1;       // the place of the game to be loaded, by Game::menu
  bool fresh = false;  // a new one there
  int ask = 0, going = 0; // questions of the page MULTIPLAYER: 1 which game
                          // comes along, 2 and 3 whether he means to start
                          // over. going: the world he has chosen
  vec2 mouse{-1, -1};
  bool moved = false, press = false, click = false,
       right = false; // right: the other button has gone down
  bool later = false; // whether the game may tell of speed and crashes he will
                      // say another time
  bool met = false;   // has been offered a character of his own
  int settle = 0;  // the map asks where he wants to live. 1: before he starts,
                   // 2: in the middle of a game
  float wheel = 0; // from the window, in canvas units
  static std::string upper(std::string s);

  static float gainOf(int i);

  void tick_(float p = 1.6f);
  void point(float x, float y);

  // x and y as shares of the picture

  // ---- a flight over the city ----
  struct Leg {
    vec3 e0, e1, a0, a1;
    float fov, hour, len;
  };
  int leg = -1;
  float legT = 0;
  vec3 focus = startAt();
  static const std::vector<Leg> &legs();

  // Called once per frame on the title. Cuts happen in the dark, where a
  // moment's wait for the new surroundings does not show.
  View fly(float dt);

  void leave();

  // from the title into the game

  // The hour and date a game goes on with. New York lives in 2002.
  static int dayOf(const SaveData &d);
  void sun(const SaveData &d);

  // ---- what the options do ----
  void apply(float dt);

  // New York starts in the October it was built for, a town today; from there
  // the days pass.
  static int today();

  static int
  first(); // of a new game: a first look in summer, whatever it is like outside
  static int dayIn(int season);

  int &date();
  int dateNow() const;
  static float dusk(); // the golden hour comes sooner in winter
  int dayPart(float h) const;

  bool sound = false; // the page OPTIONS shows those of the sound
  const std::vector<int> &optRows() const;

  void option(int i, int d);

  static const int OPT_N = 20;
  std::string optValue(int i) const;

  // ---- handling. Returns what the game should do ----
  enum Act { NOTHING, RESUME };
  struct Spot {
    float x, y, w, h;
    int id;
  };
  std::vector<Spot> spots; // spots: what the mouse can hit, as drawn last
  std::vector<std::pair<const char *, int>> items() const;

  // Every pack in cities/, and New York for whoever started there: it is kept
  // for later work and only opens by name (see chooseCity). Another city means
  // another world: the program starts itself anew with it.
  struct Cities {
    std::vector<std::string> file, name;
    int at = 0, now = 0;
    Cities() {
      if (!gTown.on)
        file = {""}, name = {"New York"};
      for (auto &f : Town::list()) {
        const std::string t = Town::title(Town::folder() + "/" + f + ".city");
        if (t.empty())
          continue;
        if (gTown.on && f == gTown.file)
          now = at = (int)file.size();
        file.push_back(f);
        name.push_back(t);
      }
    }
  };
  static Cities &cities();

  // The small print under an entry of the column.
  std::string note(int id) const;

  void go(Page p);

  bool meet();

  void openGames(bool full = false);

  void anew();

  // ---- something is wrong here ----
  bool mayTell() const;
  bool named() const; // full of names, or of films with people in them
  void unnamed(std::vector<std::string> &o) const;

  const char *pageName(bool pause) const;

  void openTrouble(bool play);

  void openPause();

  void openClips();

  void openBank(const std::string &name);

  void openTales();

  void openCustom();

  void openThings();

  void openPhone();

  void openMap(bool fromGame);

  int over() const;

  static bool adjustable(int id);
  Act steer(Input &in, float dt);

  float valueX = 0;
  bool crashTab = false; // of the page SENT
  struct Choice {
    std::string name, more;
    int id;
  };
  std::vector<Choice> online() const;

  static std::vector<Choice> renewal();

  void renewing(float x, float y, float w);

  // A page of the account: fields, ticks and buttons under each other.
  void form(float x, float y, float w);

  // What is in a field. A password goes to the screen letter by letter, never
  // as a string.
  void typed(int id, float x, float y, float room, bool on);

  static bool game_(); // one alone waits for him, see Game::park()
  std::string asking() const;

  void lobby(float x, float y, float w);

  // ---- how it looks ----
  static vec4 C(unsigned h, float a = 1);
  static void foot(const std::vector<KeyRow> &r);

  static constexpr unsigned SILVER = 0xe0ebe6, FOREST = 0x062c23,
                            WHITE = 0xf6faf7;

  static void emblem(float x, float y, float h);

  void logo(float x, float y, float room);

  static float titleX();
  static float titleWidth();
  static float stepWidth();
  static float stepLeft();
  void titleMenu();

  void column(float x, float y, float a);

  void header(const char *s, float x, float y);

  void draw(const Snap &s, float dt);

  // Once, before anything of the kind has left this computer. ESC, or closing
  // the window, is no answer: the next start asks again.
  void question(float x, float y, float w);

  void sent(float x, float y, float w, float h);

  void keys(float x, float y, float w, float h);

  float optRow =
      43; // closer together where the plate is cut short by the picture
  void options(float x, float y, float w);

  static std::string far(double m);

  std::vector<std::pair<const char *, std::string>> figures() const;

  void summary(float x, float y, float w);

  void stats(float x, float y, float w);

  // ---- the end of the story: names, numbers and what is left, rolling past on
  // the right while the game goes on ----
  void credits(float t);

  // Build code too: a test copy carries the number of the last release.
  static std::string edition();

  // The picture that stands while the city is being put up; k: how much of it
  // is done. The name is where the title will have it.
  void loading(float k, GLuint fb, int pw, int ph);

  // ---- everything flat, once per frame ----
  void paint(bool play, bool tape, const Snap &s, const View &v, float dt,
             GLuint fb, int pw, int ph);
};
extern Front front;
int skyOption();

// ---- between the running game and the file
// ------------------------------------ take() reads everything SaveData knows
// out of the modules, apply() puts it back: he stands outside home, healthy and
// unknown to the police, and the phone is about to ring. What a job was in the
// middle of is not kept.
