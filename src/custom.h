#pragma once
// ============================================================================
//  7a. CUSTOM CARS
//     What a custom shop has done to a car, as a handful of small numbers, a
//     byte each: they go into the save and into recordings. Paint
//     and graphics are drawn by coat() in the scene shader out of these numbers
//     and two pictures that all cars share, so a car costs no texture of its
//     own: 15 rows of four floats while it is in the picture, 240 bytes.
//     Rims: custom_parts.h. The shop and its page: custom_shop.h
// ============================================================================

struct Custom {
  enum {
    FINISH,
    PAINT /* 0: the paint it came with */,
    TWO,
    TWOC,
    STRIPE,
    STRIPEC,
    STRIPEW,
    FLAME,
    FLAMEC,
    FLAMEC2,
    FLAMEL,
    FLAMEO,
    RIM,
    RIMS,
    RIMC,
    CALIPER,
    WALL,
    N
  }; // they go into saves: a new one comes last
  static constexpr int COLOURS = 252,
                       METALS = 248; // the last four colours are bare metal
  uint8_t v[N] = {};
  bool operator==(const Custom &o) const;
  bool any() const;

  static int most(int i);

  // 0 nothing chosen, 1 to 7 white to black, then thirty hues in eight tones
  // each from deep to pale, and four metals
  static vec3 colour(int i);

  static int nearest(vec3 c);

  void mend();

  std::string hex() const;

  static Custom unhex(const std::string &s);

  bool painted() const;

  void plain();
};

// Every one that has been seen since the program began, each once: vehicles,
// recordings and pieces that fell off carry the number. Nothing is taken out,
// so that a recording always finds the car as it was. 0 is a car as it comes
// from the works, 1 the one in the shop, which changes with every key.
struct Kits {
  enum { BENCH = 1, MOST = 4000 };
  std::vector<Custom> all = std::vector<Custom>(2);
  int of(const Custom &c);

  const Custom &at(int i) const;
};
extern Kits gKits;

// ---- pictures all cars share: three flames in each of two. Not colours but
// the way to the nearest edge, so that they stay sharp close by ----
struct CustomArt {
  static constexpr int W = 1024, H = 512,
                       REACH =
                           24; // pixels a value of 0 or 1 is away from the edge
  static vec4 art[2];
  static void edt(std::vector<float> &f, int w, int h);

  static std::vector<float> signedOf(const std::vector<uint8_t> &on, int w,
                                     int h);

  static uint8_t pack(float lin);

  struct Lick {
    float v, len, w, sway,
        tip; // where it leaves the nose, how far back it reaches, half its
             // width, how much it swings and where its point ends up, all in
             // shares of the picture
    float from = .0f; // it parts from the rest here
  };
  // Tongues that swell, neck and run out into a point. Afterwards every crotch
  // between two is rounded out by r, as a painter lays his tape.
  static std::vector<float> flame(const std::vector<Lick> &all, float root,
                                  float r, float sharp);

  static void init();
};
