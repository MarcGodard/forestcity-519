#pragma once
// ---- QR codes ----------------------------------------------------------------
// A short text (up to 106 bytes) as the square pattern phones read: bytes, versions 1 to 6, error correction M, after ISO 18004. Larger versions carry
// their number in the pattern as well, which nothing here needs.
struct QrCode {
  int n = 0;  // modules along a side, 0: the text was too long
  std::vector<uint8_t> dark, fixed;
  bool at(int x, int y) const;
  static uint8_t mul(uint8_t a, uint8_t b);




  static std::vector<uint8_t> check(const std::vector<uint8_t> &d, int k);












  void put(int x, int y, bool d);



  static bool flips(int mask, int x, int y);











  void form(int mask);












  int ugly() const;




















  explicit QrCode(const std::string &t = "");



































































};
