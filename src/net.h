#pragma once
// ============================================================================
//  26. OTHER PLAYERS
//      A shared world is everybody's own game with the others drawn into it:
//      where they are, how they stand, what they drive, say and have wrecked.
//      The other half is forestcity-519-server (src/protocol.js): a change of
//      the bytes needs VERSION up in both. Whatever comes in was written by
//      somebody else's program, so every number is brought into its range.
// ============================================================================

// Numbers into bytes and back, little endian. A reader past the end gives zeros and says so in bad.
struct Packer {
  std::string s;
  void raw(const void *p, size_t n);
  void u8(int v);
  void i8(float v);
  void u16(unsigned v);
  void u32(uint32_t v);
  void f32(float v);
  void i16(float v);
  void v16(vec3 v, float k);
  void q16(quat q);
};
struct Unpacker {
  const char *p, *e;
  bool bad = false;
  Unpacker(const char *b, size_t n) : p(b), e(b + n) {}
  template <class T>
  T get() {
    T v = T();
    if ((size_t)(e - p) < sizeof v) return bad = true, v;
    memcpy(&v, p, sizeof v);
    p += sizeof v;
    return v;
  }
  int u8();
  int i8();
  int u16();
  uint32_t u32();
  float i16(float k);
  float f32(float most);



  vec3 v16(float k);



  quat q16();







};

struct Net {
  static const int VERSION = 11;
  static constexpr float LATE = .13f;  // seconds others are shown behind the time: two of their pictures and a little
  enum Phase { OFF, CALLING, SIGNIN, LOBBY, JOINING, IN, CHECKING, NAMING } phase = OFF;  // CHECKING, NAMING: signing in without the browser, see account.h
  struct World {
    int id, players, max;
    std::string name;
  };
  std::vector<World> worlds;
  std::string me, code, url, note, world, save;  // code: what the browser must show too; note: what went wrong; save: the account's progress, as a save file
  bool entered = false;                          // set once when a world opens; the menu takes it from there
  bool again = false;                            // the line broke in the middle of a game: try to come back
  bool back = false;                             // that world is the one he was in a moment ago
  bool thrown = false;                           // his account plays somewhere else now
  std::string town;                              // where that save is at home, when that is not here
  std::string who;                               // a number of the account: its name may have letters this game cannot show
  std::string sid;                               // the id of that save, see mine()
  bool has = false, broken = false, bring = false;  // there is one; it cannot be read here; he brings the game he plays alone as his first one online
  std::deque<std::pair<std::string, std::string>> sent;  // saves on their way: id and text

  std::string pass;                              // a session of the website, handed over once instead of a key
  bool knows = false, asks = false, listed = true, expired = false;  // the server knows that way; it wants a name (wrong: what is the matter with the last); the key has run out
  std::string wrong;
  std::string farewell;  // a key that is to be ended: this computer has forgotten it already
  double greetT = 0;

  // ---- one instant of another player ----
  struct Pose {
    double t = 0;
    vec3 p, v;
    int mode = 0, flags = 0, item = 0;
    float yaw = 0;
    vec3 aim;
    Skel sk;
    bool board = false, car = false, inside = false;
    vec3 boardP, carP;
    quat boardQ, carQ;
    VehS veh;
    vec3 carV;
  };
  struct Guest {
    std::string name;
    Look look;
    bool dressed = false, plain = false, shorn = false;  // plain: has never chosen anything; shorn: but his hair
    std::deque<Pose> was;
    double off = 1e9, heard = 0;
    int car = -1;
    uint32_t gen = 0;
    Pose now;  // as shown at this tick
    bool here = false;
    std::string says;
    float sayT = 99;
  };
  std::map<int, Guest> guest;

  // ---- what lies about ----
  struct Junk {
    bool house = false, mine = false, gone = false, fresh = false;
    int prop = -1;  // which kind of pole, fence or sign. It stands again when its street is built anew
    uint32_t ref = 0;
    vec3 p;
    std::string body;
    int car = -1;
    uint32_t gen = 0;
    float sink = 0, look = 0;
  };
  std::map<int, Junk> junk;
  std::deque<std::pair<int, vec3>> felled;    // poles, fences and signs knocked over since the last report: kind and foot
  float layT = 0;
  std::set<int> struck;                       // houses hit since the last report
  std::map<int, std::pair<uint32_t, float>> smashed;  // slot -> which car, and since when it has lain still
  std::set<uint32_t> told;                    // cars of his that the server knows
  std::map<uint32_t, std::pair<vec3, std::string>> left;  // what he told, for when he comes back and his own is gone

  struct Line {
    std::string who, text;
    float t = 0;
  };
  std::deque<Line> chat;
  bool typing = false, shift = false;
  std::string typed, to;  // to: the contact he writes to, on the page of friends.h; empty: said on the street

  Wire wire;
  std::string token;
  bool greeted = false;
  bool placed = false, hid = false;  // the server knows where he is in this world; and that nobody else may
  int hidX = 0, hidZ = 0;
  double hidT = 0;
  double sendT = 0, lookT = 0, statT = 0, saveT = 0, clock = 0, joinT = 0, retry = 0, skyT = 0, adT = 0, lostT = 0;
  double wall = 0, rail = 0, railT = 0;  // hours since 1970 at skyT, on the clocks of London and in the timetable of the trains; railT: the latter as shown
  float utc = 0;
  int want = 0, last = -1;
  std::string sentLook;
  uint32_t lastGen = 0;
  double statSent = 0;
  std::string dir;

  bool on() const;
  bool pretend = false;  // only the clock of others, for tests
  bool shared() const;  // a line that breaks for a moment does not throw the sun about
  static double real();
  static const char *server();



  static const char *keep(const std::string &s);



  static std::string plain(const std::string &s, size_t n);









  // ---- coming and going ----
  void open(const std::string &folder);








  void remember();




  void call();




  // With a session of the website, in place of the key he does not have yet.
  bool enter(const std::string &session);










  void christen(const std::string &name, bool list);
  void dial();




  void leave(bool all = true);






  void tidy();  // what he has wrecked goes, for everybody
  void seen();


  void bye();




  void signOut();









  static std::string signout(const std::string &key);
  void part();


  void join(int id);







  void say(const std::string &s);
  std::string wear() const;
  void greet();






  // Only a page of the server the game itself has called, so nobody can send him anywhere else.
  bool browse() const;










  static bool show(const std::string &url);


















  void drop(Guest &g);



  void clear();













  // ---- once a picture, whether the game stands still or not ----
  void frame(float dt);






































  void report(bool file, bool now = false);  // front.h, once the tally is known. file: with his game, on the disk first. now: he is about to be gone
  std::string out;         // that message, while the pen writes the same to the disk

  // ---- his game online ----
  // Every save has an id of its own, and goes to the server with those it grew out of. The server takes it only if what it has is one of them, so nothing old ever
  // goes over something newer. Here the same: the copy on this computer counts only while the server's id is one of its own, then it is that one or later.
  static std::string id();



  static bool known(const std::string &s);
  static std::string tagged(const std::string &s);  // none: the account has never had one. old: from before there were ids
  std::string bases() const;




  // The copy on this computer, if it is of this account and nothing newer is on the server.
  bool mine(SaveData &d, Tag &t, std::string &text) const;







  // The game on this computer that could go online. Version 0.1 had one game for both, and sent it only while he was in a world: then the furthest one here.
  SaveData along(const SaveData &alone) const;






  bool first() const;







  // Which game he has here, before it is loaded. alone: the one he could bring along. anew: another one begins. False: what gives way could not be kept.
  bool choose(SaveData &d, const SaveData &alone, bool &anew);


















  // He begins again. Told to the server with the id he has seen, so that a message that comes twice or late does nothing.
  void restart();

  bool phone(const Js &m);  // friends.h. True: it was for the contacts alone
  void hear(const Js &m);























































































































  void elsewhere();



  void line(const std::string &who, const std::string &s);




  void list(const Js &w);




  // The clocks of this world, now. Everybody has to agree on that of the trains to a fraction of a second.
  double wallNow() const;
  double railNow() const;
  static void split(double t, int &day, float &hour);
  // Signals run on the clock of the trains, in real seconds. now: nobody has seen them for a while. Else it is drawn there gently, so no green goes out under somebody.
  void lamps(float dt, bool now = false);




  double tockT = 0;  // real(), at the last tick
  void home();  // whoever calls this puts the hour of his own game back
  void sky();





  // Every tick, in place of the game's own clock. That of the trains is drawn gently to the server's: ticks come in bursts, and a train must not jerk.
  void tock(float dt);









  void sky(const Js &c);









  void meet(const Js &p);






  static void dress(Guest &g, const Js &l);








  // ---- positions ----
  void tell();


















































  static bool read(Unpacker &r, Pose &o);










































  void near(const std::string &s);





















  // How he stands at this moment, between two pictures of his, or a little ahead of the last one.
  static bool at(const std::deque<Pose> &w, double t, Pose &o);



































  // ---- every tick, before the cars move: each guest's car stands where he has it, solid for everything that runs into it ----
  static int lineOf(const Pose &o);




  // The same bus runs here too, a few metres on or behind: he sits in that one.
  static bool seated(Pose &o, int line);










  void place();
































  // Into the picture of this tick: the cars as their drivers' games drew them.
  void write(Snap &s);












  const Snap *game_ = nullptr;

  void step(float dt);




  // ---- wreckage ----
  static int houses(int id, bool &ok);








  static void mend(int id);





  void send(bool house, uint32_t ref, vec3 p, const std::string &body);


  // Looks for what he has broken. A car counts once it has come to rest; a building at once.
  void watch(float dt);



























































  // A pole, fence or sign that another player knocked over, if its street is there by now.
  static void fell(Junk &j);















  // Somebody else's: noted here, and put into the street once the player is near.
  void lie(const Js &w, bool now);












































  static bool seen(vec3 p);



  void rubbish();






















































  bool raise(Junk &j);




































  // ---- how it looks ----
  void draw(MB &b, const Snap &s, const View &v);
















  void tags(const View &v) const;

















  void talk() const;



















  // ---- typing. Keys come as places on the keyboard; the letters are those printed there, the rest as on an American one ----
  bool key(int k, bool down, char (*label)(int));
























  void type(const std::string &ref = "");
};
extern  Net net;
