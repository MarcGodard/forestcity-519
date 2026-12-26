// A picture as a small jpg (baseline, colours at half size), for what the player sends himself, see trouble.h. The server takes these parts and no others.
struct Jpeg {
  // rgb: from the top left, three bytes a point. q 1 .. 100
  static std::string make(const uint8_t *rgb, int w, int h, int q) {
    Jpeg j;
    j.tables(q);
    j.head(w, h);
    const int mw = (w + 15) / 16, mh = (h + 15) / 16;
    int dc[3] = {0, 0, 0};
    for (int my = 0; my < mh; my++)
      for (int mx = 0; mx < mw; mx++) {
        float Y[4][64], C[2][64] = {};
        for (int y = 0; y < 16; y++)
          for (int x = 0; x < 16; x++) {
            const uint8_t *p = rgb + ((size_t)std::min(h - 1, my * 16 + y) * w + std::min(w - 1, mx * 16 + x)) * 3;
            const float r = p[0], g = p[1], b = p[2];
            Y[(y >> 3) * 2 + (x >> 3)][(y & 7) * 8 + (x & 7)] = .299f * r + .587f * g + .114f * b - 128;
            C[0][(y >> 1) * 8 + (x >> 1)] += (-.168736f * r - .331264f * g + .5f * b) * .25f;
            C[1][(y >> 1) * 8 + (x >> 1)] += (.5f * r - .418688f * g - .081312f * b) * .25f;
          }
        for (auto &b : Y) j.block(b, 0, dc[0]);
        for (int k = 0; k < 2; k++) j.block(C[k], 1, dc[k + 1]);
      }
    j.bits(0x7f, 7);
    j.o += "\xff\xd9";
    return j.o;
  }

 private:
  std::string o;
  uint32_t acc = 0;
  int have = 0;
  uint8_t qt[2][64];
  uint16_t code[4][256];  // brightness: DC, AC, colour: DC, AC
  uint8_t size[4][256] = {};
  static const uint8_t *zig() {
    static const uint8_t z[64] = {0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,  12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,  7,  14, 21, 28,
                                  35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};
    return z;
  }
  // The usual tables of the standard (annex K), how many codes of each length and what they mean.
  static const std::vector<uint8_t> &huff(int i) {
    static const std::vector<uint8_t> T[4] = {
        {0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11},
        {0,    2,    1,    3,    3,    2,    4,    3,    5,    5,    4,    4,    0,    0,    1,    0x7d, 0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31,
         0x41, 0x06, 0x13, 0x51, 0x61, 0x07, 0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xa1, 0x08, 0x23, 0x42, 0xb1, 0xc1, 0x15, 0x52, 0xd1, 0xf0, 0x24, 0x33, 0x62, 0x72,
         0x82, 0x09, 0x0a, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x43, 0x44, 0x45, 0x46, 0x47,
         0x48, 0x49, 0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79,
         0x7a, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9,
         0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8,
         0xd9, 0xda, 0xe1, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa},
        {0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11},
        {0,    2,    1,    2,    4,    4,    3,    4,    7,    5,    4,    4,    0,    1,    2,    0x77, 0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06,
         0x12, 0x41, 0x51, 0x07, 0x61, 0x71, 0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91, 0xa1, 0xb1, 0xc1, 0x09, 0x23, 0x33, 0x52, 0xf0, 0x15, 0x62, 0x72, 0xd1,
         0x0a, 0x16, 0x24, 0x34, 0xe1, 0x25, 0xf1, 0x17, 0x18, 0x19, 0x1a, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x43, 0x44, 0x45, 0x46,
         0x47, 0x48, 0x49, 0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78,
         0x79, 0x7a, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7,
         0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6,
         0xd7, 0xd8, 0xd9, 0xda, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa}};
    return T[i];
  }
  void tables(int q) {
    static const uint8_t L[64] = {16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22, 29, 51, 87, 80, 62,
                                  18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92, 49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99},
                         K[16] = {17, 18, 24, 47, 18, 21, 26, 66, 24, 26, 56, 99, 47, 66, 99, 99};
    const int s = q < 50 ? 5000 / std::max(1, q) : 200 - 2 * q;
    for (int i = 0; i < 64; i++) {
      const int c = i % 8 < 4 && i < 32 ? K[i / 8 * 4 + i % 8] : 99;
      qt[0][i] = (uint8_t)std::min(255, std::max(1, (L[i] * s + 50) / 100));
      qt[1][i] = (uint8_t)std::min(255, std::max(1, (c * s + 50) / 100));
    }
    for (int t = 0; t < 4; t++) {
      const auto &h = huff(t);
      int c = 0;
      size_t at = 16;
      for (int l = 0; l < 16; l++, c <<= 1)
        for (int k = 0; k < h[l]; k++) code[t][h[at]] = (uint16_t)c++, size[t][h[at++]] = (uint8_t)(l + 1);
    }
  }
  void two(int v) { o += (char)(v >> 8), o += (char)v; }
  void head(int w, int h) {
    o += "\xff\xd8\xff\xe0", two(16), o.append("JFIF\0\1\1\0\0\1\0\1\0\0", 14);
    for (int k = 0; k < 2; k++) {
      o += "\xff\xdb", two(67), o += (char)k;
      for (int i = 0; i < 64; i++) o += (char)qt[k][zig()[i]];
    }
    o += "\xff\xc0", two(17), o += (char)8, two(h), two(w), o.append("\3\1\x22\0\2\x11\1\3\x11\1", 10);
    for (int t = 0; t < 4; t++) {
      o += "\xff\xc4", two((int)huff(t).size() + 3), o += (char)((t & 1) << 4 | t >> 1);
      for (uint8_t v : huff(t)) o += (char)v;
    }
    o += "\xff\xda", two(12), o.append("\3\1\0\2\x11\3\x11\0\x3f\0", 10);
  }
  void bits(uint32_t v, int n) {
    acc = acc << n | (v & ((1u << n) - 1)), have += n;
    while (have >= 8) {
      const char c = (char)(acc >> (have - 8));
      o += c, have -= 8;
      if (c == (char)0xff) o += '\0';
    }
  }
  static void wave(float *p, int step) {  // eight values into eight frequencies
    static const std::array<float, 64> c = [] {
      std::array<float, 64> t;
      for (int u = 0; u < 8; u++)
        for (int x = 0; x < 8; x++) t[u * 8 + x] = (u ? .5f : .35355339f) * cosf((2 * x + 1) * u * PI / 16);
      return t;
    }();
    float r[8];
    for (int u = 0; u < 8; u++) {
      r[u] = 0;
      for (int x = 0; x < 8; x++) r[u] += c[u * 8 + x] * p[x * step];
    }
    for (int u = 0; u < 8; u++) p[u * step] = r[u];
  }
  void put(int v, int n) { bits((uint32_t)(v < 0 ? v - 1 : v), n); }
  static int wide(int v) {
    int n = 0;
    for (v = abs(v); v; v >>= 1) n++;
    return n;
  }
  void block(float *b, int colour, int &dc) {
    for (int i = 0; i < 8; i++) wave(b + i * 8, 1);
    for (int i = 0; i < 8; i++) wave(b + i, 8);
    int v[64];
    for (int i = 0; i < 64; i++) v[i] = (int)lroundf(b[zig()[i]] / qt[colour][zig()[i]]);
    const int D = colour * 2, A = D + 1, d = v[0] - dc, n = wide(d);
    dc = v[0];
    bits(code[D][n], size[D][n]);
    if (n) put(d, n);
    int last = 63, zeros = 0;
    while (last && !v[last]) last--;
    for (int i = 1; i <= last; i++) {
      if (!v[i]) {
        zeros++;
        continue;
      }
      for (; zeros > 15; zeros -= 16) bits(code[A][0xf0], size[A][0xf0]);
      const int k = wide(v[i]), s = zeros << 4 | k;
      bits(code[A][s], size[A][s]), put(v[i], k), zeros = 0;
    }
    if (last < 63) bits(code[A][0], size[A][0]);
  }
};
