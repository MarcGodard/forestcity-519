#pragma once
// ============================================================================
//  4b. ADVERTISING
//     Every ad of a city pack comes from ads/ads.json and the pictures beside
//     it (ads/README.md tells how). Which one hangs where follows from the
//     date and the place alone, so it is the same for everybody in one world.
//     Ads of outside businesses show only online, where views are counted.
// ============================================================================

// A PNG as RGB, by zlib alone: the same on every system. No Adam7, which tools/ads.py saves anew.
struct Picture {
  int w = 0, h = 0;
  std::vector<uint8_t> px;  // top row first
  std::string load(const std::string &path);























































};

struct Ads {
  enum Where { BILLBOARD, SIDE, BACK, SHELTER, WHERE_N };
  enum Owner { BUSINESS, MINE, MADE_UP };
  struct Form {
    const char *name;
    int w, h;  // most pixels, and by that the shape
  };
  static const Form &form(int w);



  struct Ad {
    std::string name, id, place, file;
    int where = 0, owner = BUSINESS, from = 0, until = 1 << 30;
    float share = .1f;
    vec4 uv;
  };
  std::vector<Ad> all;
  struct Board {
    std::string name;
    vec3 p;
    float yaw;
    int kind, faces;  // kind: 0 frame, 1 mast, 2 digital
    bool gone = false;  // no room for it here
    bool down = false;  // knocked over, and still in reach of the eye: see World::farBoards
  };
  std::vector<Board> board;
  std::map<std::pair<int, int>, std::vector<int>> boardIn;  // by tile

  static void grumble(const std::string &s);



  static std::string folder();



  static std::string text(const std::string &path);








  static std::string slug(const std::string &s);







  static std::string upper(std::string s);



  static int date(const std::string &s);




  static uint32_t mix(uint32_t a, uint32_t b);






  // ---- while the signs are painted ----
  void paint();































































  void boards();















  static bool within(const std::string &place, vec2 p, const std::string &name);





  // ---- who hangs where ----
  struct Spot {
    vec3 p;
    int n = 0;  // pictures it holds
    int shown[4] = {-1, -1, -1, -1}, want[4] = {-1, -1, -1, -1};
  };
  std::vector<Spot> spot;  // the billboards, then every bus stop: a prop's tag is one more than its number here
  bool online = false;
  int today = 0, key = -1;
  static int now();









  bool runs(const Ad &a) const;
  // How much of a spot each of these gets. Made-up ones share what the others leave.
  std::vector<float> parts(const std::vector<int> &l) const;








  int week() const;  // paper is changed on Mondays
  void spots();




  void plan();






























  // ---- what the camera sees ----
  vec3 eye{0, 0, 0}, fwd{1, 0, 0};
  float wide = .8f, high = .5f;  // half angles, tangents
  bool inView(vec3 p, float r) const;



  void frame(const View &v, float aspect, bool on, int day);


























  static constexpr float FAR = 900;  // billboards show this far
  bool changing = false;
  bool film = false;  // the program that films a clip: everything hangs as recorded, nothing changes and nothing is counted, see ClipTape::Hung
  long wall = 0;  // the second on the clocks of that time, 0: now
  int force = -1;  // for scripted takes: 1 as if online, 0 as if not
  long frames = 0;
  // Two pictures and whether there is a second face, as Kit::tagged() reads it. A digital one goes on by the clock on everybody's wall.
  uint32_t tagOf(uint32_t tag) const;














  const Ad *of(uint32_t tag, int face) const;




  // ---- buses: three pictures each, by the number of the bus ----
  struct Bus {
    int key = -1, ad[3] = {-1, -1, -1};
    long seen = 0;
  };
  std::unordered_map<uint32_t, Bus> bus;
  const int *onBus(uint32_t gen, vec3 p);































  // ---- how often ads of businesses are seen. Leaves this computer as totals, see Net::frame ----
  struct Offer {
    uint64_t spot;
    const Ad *ad;
    vec3 p;
  };
  std::vector<Offer> offers;  // of this picture: large and straight enough to read
  struct Look {
    float t = 0, last = -1e9f, counted = -1e9f;
  };
  std::map<std::pair<uint64_t, const Ad *>, Look> looks;
  std::map<std::string, int> sums;  // by ad
  static constexpr float LONG = 1, AGAIN = 300;  // seconds to read it; until the same one counts again
  void offer(uint64_t where, const Ad *a, vec3 p, vec3 n, float size);









  template <class F>
  void count(float t, F &&clear) {  // t: real seconds
    for (auto &o : offers) {
      Look &k = looks[{o.spot, o.ad}];
      if (t - k.counted < AGAIN || !clear(eye, o.p)) continue;
      k.t = t - k.last < .3f ? k.t + t - k.last : 0;
      k.last = t;
      if (k.t < LONG) continue;
      k.t = 0, k.counted = t;
      sums[o.ad->id]++;
    }
    if (looks.size() > 2000) looks.clear();
  }
  void list() const;

















  std::string report();







};
extern  Ads ads;
