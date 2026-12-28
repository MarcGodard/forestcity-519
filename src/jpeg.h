#pragma once
// A picture as a small jpg (baseline, colours at half size), for what the player sends himself, see trouble.h. The server takes these parts and no others.
struct Jpeg {
  // rgb: from the top left, three bytes a point. q 1 .. 100
  static std::string make(const uint8_t *rgb, int w, int h, int q);
























 private:
  std::string o;
  uint32_t acc = 0;
  int have = 0;
  uint8_t qt[2][64];
  uint16_t code[4][256];  // brightness: DC, AC, colour: DC, AC
  uint8_t size[4][256] = {};
  static const uint8_t *zig();




  // The usual tables of the standard (annex K), how many codes of each length and what they mean.
  static const std::vector<uint8_t> &huff(int i);



















  void tables(int q);

















  void two(int v);
  void head(int w, int h);












  void bits(uint32_t v, int n);







  static void wave(float *p, int step);













  void put(int v, int n);
  static int wide(int v);




  void block(float *b, int colour, int &dc);





















};
