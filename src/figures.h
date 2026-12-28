#pragma once
// ============================================================================
//  6b. FIGURES
//     From a Look to somebody made of the parts in bodies.h: who he is (face,
//     build, age), what he wears, and what his face and hands do just now.
// ============================================================================
extern vec3
    gFolkEye; // where the picture is taken from, for the level of detail
extern bool gFolkEyeOn;
struct Figures {
  std::unordered_map<uint64_t, Figure> all;
  long now = 0; // people drawn so far
  static uint64_t keyOf(const Look &l);

  static vec3 cloth(vec3 c); // white is kept below burning out in the sun
  // A face: the number picks its features, the town number shifts all of them a
  // little, so that no two are the same.
  static void features(const Look &L, float *w);

  static uint8_t hairByte(vec3 h, int hi2);

  static void dress(const Look &L, Figure &f);

  Figure &of(const Look &L);

  // Finished meshes may take 96 MB together. Above that whatever nobody has
  // seen for the longest time goes, an old level before a new one.
  size_t held = 0;
  float madeAt = -1;
  void thin();

  static int levelOf(const Skel &s, const Look &L, int lod);

  // Things in his hands. Bags are lofts of (height, half width, half depth,
  // forward) that hang straight down.
  struct Row {
    float y, w, d, z;
  };
  static void sack(MB &m, const mat4 &X, std::initializer_list<Row> rows,
                   vec3 col, uint8_t made, float square, int nc);

  static void carried(MB &m, const Skel &s, const Look &L, bool fine);

  static mat4 headFrame(const Skel &s, float grown);

  // Glasses, in front of the eyes this face has: gap says how far apart they
  // are.
  static void glasses(MB &m, const mat4 &X, const Look &L, float gap,
                      bool fine);

  static void phones(MB &m, const mat4 &X, const Look &L);

  void draw(MB &m, const Skel &s, const Look &L, int lod);
};
extern Figures figures;
