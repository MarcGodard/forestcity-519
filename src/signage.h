#pragma once
// ============================================================================
//  3. SIGNAGE + TEXT
//     Core Graphics paints every shop sign, poster and tag into one atlas at
//     start-up, and bakes the HUD typefaces.
// ============================================================================

extern  const char *F_COND , *F_HELV , *F_MARK , *F_IMPACT ,
                  *F_FUTURA , *F_COPPER , *F_BRUSH , *F_ROCK ,
                  *F_CHALK , *F_VCR ,
                  *F_SCRIPT , *F_COMIC , *F_ROUND , *F_GEO , *F_THIN ,
                  *F_BOOK , *F_STENCIL , *F_UNCIAL , *F_FAT ;

extern  std::unordered_map<std::string, std::string> gWords;  // New York's words -> those of the town that is loaded (town_words.h); empty in New York
const char *here(const char *s);





struct Paint {  // thin drawing helper around a CGContext, y up, pixels
  CGContextRef g;
  float w, h;
  void col(vec3 c, float a = 1);



  void fill(unsigned c, float x, float y, float W, float H, float a = 1);



  void all(unsigned c);
  void frame(unsigned c, float inset, float lw);




  void disc(unsigned c, float x, float y, float rx, float ry = -1, float a = 1);




  void ring(unsigned c, float x, float y, float r, float lw);




  void line(unsigned c, float x0, float y0, float x1, float y1, float lw);







  void poly(unsigned c, std::vector<vec2> p, float a = 1);






  // Centred text, shrunk to fit maxW. align: -1 left, 0 centre, 1 right. outline > 0 draws a stroke behind the fill.
  void text(const char *s, const char *font, float size, float x, float y, unsigned c, float maxW = 1e9f, int align = 0, unsigned oc = 0, float outline = 0,
            float rot = 0);









































};

struct Atlas {  // pages of a texture array. A UV's page is the whole part of its u, so any mesh can use any page
  static const int N = 2048;
  static constexpr size_t BYTES = (size_t)N * N * 4;
  std::vector<uint8_t *> page;
  std::vector<CGContextRef> ctx;
  int cx = 4, cy = 4, rowH = 0;
  void turn();







  void begin();
  // Paints a w x h pixel picture (at most 2040 each way) and returns its UVs as (left, bottom, right, top). Similar heights in a row pack best.
  vec4 add(int w, int h, const std::function<void(Paint &)> &fn);




















  // The same for a picture that is there already: RGB, top row first. Its rim goes on a little, so that nothing shines through from afar.
  vec4 add(int w, int h, const uint8_t *rgb);










  void finish();




























};
extern  Atlas gAtlas;

// ---- HUD text and shapes, in a virtual 720-high canvas ----------------------
enum Font { T_COND, T_MARK, T_VCR, T_COUNT };
struct UI {
  struct V {
    float x, y, u, v, r, g, b, a;
  };
  struct Glyph {
    float u0, v0, u1, v1, w, h, ox, oy, adv;
  };
  std::vector<V> vb;
  Glyph gl[T_COUNT][96];
  float cap[T_COUNT];
  float W = 1280, H = 720;
  static constexpr float BAKE = 88;
  void init();



















































  // Lettering for the animated screens: four long lines that scroll, then words of 512 x 128 pixels. The order is the one the screen shader asks for.
  static void words();






















  void quad(vec2 a, vec2 b, vec2 c, vec2 d, vec4 t, vec4 ca, vec4 cb);






  void rect(float x, float y, float w, float h, vec4 c);
  void grad(float x, float y, float w, float h, vec4 a, vec4 b);
  void line(vec2 a, vec2 b, float t, vec4 c);



  float width(Font f, float sz, const std::string &s, float track = 0);








  // y is the vertical centre of the capitals. align -1/0/1.
  void text(Font f, float sz, float x, float y, vec4 col, const std::string &s, int align = -1, float slant = 0, float track = 0);











  void outlined(Font f, float sz, float x, float y, vec4 col, const std::string &s, int align = -1, float slant = 0, float t = 2,
                vec4 oc = {.05f, .04f, .06f, 1});








  void begin(int pw, int ph);




  void flush(GLuint fb, int pw, int ph);














};
extern  UI ui;
