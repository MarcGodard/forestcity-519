#pragma once
// ============================================================================
//  11h. FORTY CARDS OF LONDON
//     Red gum tins with a card in each, left at the places the cards show.
//     Eight sets of five: the note in one tin is the riddle to the next, and
//     the lid of the first one gives the riddle that begins every set. No
//     marker anywhere. The man who puts them out is made up, and so are his
//     cards. Album: things_page.h. Reward of a full set: gear.h.
// ============================================================================
struct Cards {
  enum When : uint8_t { ALWAYS, NIGHT, SNOW };
  static constexpr int N = 40, SET = 5, SETS = N / SET;
  struct Card {
    const char *name;
    float x, z;  // 0, 0: under the low bridge on Talbot Street
    When when;
    const char *hint, *back, *art;
    bool street = false;  // on the pavement nearest to there  // hint: how to find it, in the tin before it. art: see picture()
  };
  struct Set {
    const char *name;
    int gear;
    unsigned col;
  };
  static const Set &set(int i);




  static const Card &card(int i);



























































































  static bool here();
  uint64_t have = 0;  // in the save
  bool bright = false;  // the page has something new to show: last
  int last = 0;
  vec3 at[N];
  char ready[N] = {};  // 1 the place is known, 2 there is none
  bool glint = false;  // he has been told what glints there

  bool has(int i) const;
  int count() const;




  bool whole() const;  // and every lost tape: beam.h is his for good
  bool full(int s) const;
  bool told(int i) const;  // has read the riddle of it
  static bool out(const Card &c);
  static vec2 place(const Card &c);





  void seat(int i);
















  void reset(uint64_t h);
  void take(int i);























  void step();





















  void draw(MB &m, const View &v, float t) const;















  static std::string upper(const char *s);





  // ---- the pictures: 100 by 68, a letter for the sky and then  p colour x y ...  a convex shape, b colour x y w h  a box, d colour x y r  a disc, l colour x y x y t  a line ----
  static void picture(const char *a, float x, float y, float w);


































};
extern  Cards cards;
