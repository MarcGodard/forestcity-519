// ---- QR codes ----------------------------------------------------------------
// A short text (up to 106 bytes) as the square pattern phones read: bytes, versions 1 to 6, error correction M, after ISO 18004. Larger versions carry
// their number in the pattern as well, which nothing here needs.
struct QrCode {
  int n = 0;  // modules along a side, 0: the text was too long
  std::vector<uint8_t> dark, fixed;
  bool at(int x, int y) const { return dark[(size_t)y * n + x]; }
  static uint8_t mul(uint8_t a, uint8_t b) {  // in the field of 256 with x^8 + x^4 + x^3 + x^2 + 1
    int r = 0;
    for (int i = 7; i >= 0; i--) r = (r << 1) ^ ((r >> 7) * 0x11d) ^ ((b >> i & 1) * a);
    return (uint8_t)r;
  }
  static std::vector<uint8_t> check(const std::vector<uint8_t> &d, int k) {  // k Reed Solomon bytes for d
    std::vector<uint8_t> g(k, 0), r(k, 0);
    g[k - 1] = 1;
    for (uint8_t root = 1, i = 0; i < k; i++, root = mul(root, 2))
      for (int j = 0; j < k; j++) g[j] = mul(g[j], root) ^ (j + 1 < k ? g[j + 1] : 0);
    for (uint8_t b : d) {
      const uint8_t f = b ^ r[0];
      r.erase(r.begin());
      r.push_back(0);
      for (int j = 0; j < k; j++) r[j] ^= mul(g[j], f);
    }
    return r;
  }
  void put(int x, int y, bool d) {
    if (x < 0 || y < 0 || x >= n || y >= n) return;
    dark[(size_t)y * n + x] = d, fixed[(size_t)y * n + x] = 1;
  }
  static bool flips(int mask, int x, int y) {
    switch (mask) {
      case 0: return (x + y) % 2 == 0;
      case 1: return y % 2 == 0;
      case 2: return x % 3 == 0;
      case 3: return (x + y) % 3 == 0;
      case 4: return (x / 3 + y / 2) % 2 == 0;
      case 5: return x * y % 2 + x * y % 3 == 0;
      case 6: return (x * y % 2 + x * y % 3) % 2 == 0;
      default: return ((x + y) % 2 + x * y % 3) % 2 == 0;
    }
  }
  void form(int mask) {  // which mask and which level, twice, with check bits of their own
    const int d = 0 << 3 | mask;  // 0: level M
    int r = d;
    for (int i = 0; i < 10; i++) r = (r << 1) ^ ((r >> 9) * 0x537);
    const int b = (d << 10 | r) ^ 0x5412;
    auto bit = [&](int i) { return (b >> i & 1) != 0; };
    for (int i = 0; i < 6; i++) put(8, i, bit(i));
    put(8, 7, bit(6)), put(8, 8, bit(7)), put(7, 8, bit(8));
    for (int i = 9; i < 15; i++) put(14 - i, 8, bit(i));
    for (int i = 0; i < 8; i++) put(n - 1 - i, 8, bit(i));
    for (int i = 8; i < 15; i++) put(8, n - 15 + i, bit(i));
    put(8, n - 8, true);
  }
  int ugly() const {  // long runs, blocks, what looks like a corner, too much of one colour
    int s = 0, black = 0;
    for (int way = 0; way < 2; way++)
      for (int a = 0; a < n; a++) {
        int run = 0, last = -1, bits = 0;
        for (int b = 0; b < n; b++) {
          const int d = way ? at(a, b) : at(b, a);
          run = d == last ? run + 1 : 1;
          last = d;
          s += run == 5 ? 3 : run > 5 ? 1 : 0;
          bits = (bits << 1 | d) & 0x7ff;
          if (b >= 10 && (bits == 0x05d || bits == 0x5d0)) s += 40;
        }
      }
    for (int y = 0; y < n; y++)
      for (int x = 0; x < n; x++) {
        black += at(x, y);
        if (x && y && at(x, y) == at(x - 1, y) && at(x, y) == at(x, y - 1) && at(x, y) == at(x - 1, y - 1)) s += 3;
      }
    return s + abs(black * 20 - n * n * 10) / (n * n) * 10;
  }
  explicit QrCode(const std::string &t = "") {
    static const struct { int blocks, data, check; } V[7] = {{}, {1, 16, 10}, {1, 28, 16}, {1, 44, 26}, {2, 32, 18}, {2, 43, 24}, {4, 27, 16}};
    int v = 1;
    while (v < 7 && V[v].blocks * V[v].data < (int)t.size() + 2) v++;
    if (t.empty() || v > 6) return;
    n = 17 + 4 * v;
    dark.assign((size_t)n * n, 0), fixed = dark;
    // the text: what kind, how long, its bytes, then filling
    std::vector<uint8_t> all;
    int have = 0;
    auto bits = [&](int x, int k) {
      for (int i = k - 1; i >= 0; i--, have++) {
        if (have % 8 == 0) all.push_back(0);
        all.back() |= (x >> i & 1) << (7 - have % 8);
      }
    };
    bits(4, 4), bits((int)t.size(), 8);
    for (char c : t) bits((uint8_t)c, 8);
    const int room = V[v].blocks * V[v].data;
    bits(0, 4);
    for (int i = 0; (int)all.size() < room; i++) all.push_back(i & 1 ? 0x11 : 0xec);
    std::vector<std::vector<uint8_t>> part, code;
    for (int b = 0; b < V[v].blocks; b++) {
      part.emplace_back(all.begin() + b * V[v].data, all.begin() + (b + 1) * V[v].data);
      code.push_back(check(part.back(), V[v].check));
    }
    std::vector<uint8_t> out;  // the blocks shuffled into one another, so that a stain hurts each a little
    for (int i = 0; i < V[v].data; i++)
      for (auto &p : part) out.push_back(p[i]);
    for (int i = 0; i < V[v].check; i++)
      for (auto &p : code) out.push_back(p[i]);
    // what is the same in every code: rulers, three corners, the small square
    for (int i = 0; i < n; i++) put(6, i, i % 2 == 0), put(i, 6, i % 2 == 0);
    for (int k = 0; k < 3; k++)
      for (int y = -4; y <= 4; y++)
        for (int x = -4; x <= 4; x++) {
          const int d = std::max(abs(x), abs(y));
          put((k == 1 ? n - 4 : 3) + x, (k == 2 ? n - 4 : 3) + y, d != 2 && d != 4);
        }
    if (v > 1)
      for (int y = -2; y <= 2; y++)
        for (int x = -2; x <= 2; x++) put(n - 7 + x, n - 7 + y, std::max(abs(x), abs(y)) != 1);
    form(0);
    size_t i = 0;  // upwards and downwards in strips of two, from the right
    for (int r = n - 1; r >= 1; r -= 2) {
      if (r == 6) r = 5;
      for (int k = 0; k < n; k++)
        for (int j = 0; j < 2; j++) {
          const int x = r - j, y = (r + 1) & 2 ? k : n - 1 - k;
          const size_t q = (size_t)y * n + x;
          if (fixed[q]) continue;
          dark[q] = i < out.size() * 8 ? out[i >> 3] >> (7 - (i & 7)) & 1 : 0;
          i++;
        }
    }
    auto turn = [&](int m) {
      for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++)
          if (!fixed[(size_t)y * n + x] && flips(m, x, y)) dark[(size_t)y * n + x] ^= 1;
    };
    int best = 0, least = 1 << 30;
    for (int m = 0; m < 8; m++) {
      form(m), turn(m);
      if (const int s = ugly(); s < least) least = s, best = m;
      turn(m);
    }
    form(best), turn(best);
  }
};
