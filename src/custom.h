// ============================================================================
//  7a. CUSTOM CARS
//     What a custom shop has done to a car, as sixty-four small numbers, a byte
//     each: they go into the save, into recordings and to other players. Paint
//     and graphics are drawn by coat() in the scene shader out of these numbers
//     and three pictures that all cars share, so a car costs no texture of its
//     own: 27 rows of four floats while it is in the picture, 432 bytes.
//     Rims and other parts: custom_parts.h. The shop and its page: custom_shop.h
// ============================================================================

struct Custom {
  enum {
    FINISH, PAINT /* 0: the paint it came with */, TWO, TWOC, MIRROR, CALIPER, STRIPE, STRIPEC, STRIPEW, SIDE, SIDEC, FLAME, FLAMEC, FLAMEC2, FLAMEL, FLAMEO, PIN, PINC,
    NUMBER /* 0 none, else one more than it */, NUMC, DISC, TEXT, TEXTC = TEXT + 12, FONT, WHERE, RIM, RIMS, RIMC, WALL, HEIGHT, TINT, PIPE, WING, SCOOP, RACK, GLOW, BAR,
    PLATE, TYRE = PLATE + 8, BRAKE, SPRING, TUNE, TRIM, N = 64
  };
  static constexpr int LETTERS = 12, SIGNS = 8, COLOURS = 252, METALS = 248;  // the last four colours are bare metal
  uint8_t v[N] = {};
  bool operator==(const Custom &o) const { return !memcmp(v, o.v, N); }
  bool any() const {
    for (uint8_t q : v)
      if (q) return true;
    return false;
  }
  // how many there are to choose from; 0: a colour, -1: a letter
  static int most(int i) {
    if (i >= TEXT && i < TEXTC || i >= PLATE && i < TYRE) return -1;
    switch (i) {
      case FINISH: return 6;
      case TWO: return 5;
      case STRIPE: return 6;
      case STRIPEW: return 5;
      case SIDE: return 7;
      case FLAME: return 8;
      case FLAMEL: return 3;
      case FLAMEO: return 3;
      case PIN: return 4;
      case NUMBER: return 101;
      case DISC: return 4;
      case FONT: return 3;
      case WHERE: return 3;
      case RIM: return 11;
      case RIMS: return 4;
      case WALL: return 5;
      case HEIGHT: return 5;
      case TINT: return 5;
      case PIPE: return 4;
      case WING: return 4;
      case SCOOP: return 3;
      case RACK: return 3;
      case BAR: return 2;
      case TYRE: return 4;
      case BRAKE: case SPRING: case TUNE: return 3;
      case TRIM: return 3;
      case PAINT: case TWOC: case MIRROR: case CALIPER: case STRIPEC: case SIDEC: case FLAMEC: case FLAMEC2: case PINC: case NUMC: case TEXTC: case RIMC: case GLOW: return 0;
    }
    return 1;
  }
  // 0 nothing chosen, 1 to 7 white to black, then thirty hues in eight tones each from deep to pale, and four metals
  static vec3 colour(int i) {
    if (i <= 0) return {.5f, .5f, .5f};
    if (i < 8) return rgb(std::array<unsigned, 7>{0xf1f1ee, 0xcfd2d4, 0xa3a8ac, 0x6b7074, 0x3c4043, 0x1f2123, 0x0b0c0e}[i - 1]);
    if (i >= METALS) return rgb(std::array<unsigned, 4>{0xeceef0, 0xe0b04a, 0xb07848, 0x6a6e74}[std::min(3, i - METALS)]);
    static const vec2 tone[] = {{.92f, .20f}, {.94f, .36f}, {.93f, .54f}, {.90f, .72f}, {.86f, .90f}, {.62f, .90f}, {.40f, .92f}, {.20f, .93f}};
    const vec2 t = tone[(i - 8) & 7];
    const float h = ((i - 8) >> 3) / 5.f;
    const auto ch = [&](float k) {
      const float a = fmodf(k + h, 6);
      return t.y * (1 - t.x * std::max(0.f, std::min(1.f, std::min(a, 4 - a))));
    };
    return {ch(5), ch(3), ch(1)};
  }
  static int nearest(vec3 c) {
    int b = 1;
    float d = 1e9f;
    for (int i = 1; i < METALS; i++)
      if (const float e = len2(colour(i) - c); e < d) d = e, b = i;
    return b;
  }
  std::string word(int at, int n) const {
    std::string s;
    for (int i = 0; i < n && v[at + i]; i++) s += (char)v[at + i];
    return s;
  }
  std::string text() const { return word(TEXT, LETTERS); }
  std::string plate() const { return word(PLATE, SIGNS); }
  static const char *signs() { return " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-&."; }
  static bool sign(char c) { return c && strchr(signs(), c); }
  void write(int at, int n, const std::string &s) {
    memset(v + at, 0, n);
    for (int i = 0; i < n && i < (int)s.size(); i++) v[at + i] = (uint8_t)s[i];
  }
  // Whatever came from a file or from somebody else: into bounds, and no word that others should not have to read.
  void mend() {
    for (int i = 0; i < N; i++) {
      const int m = most(i);
      if (m > 0) v[i] = v[i] < m ? v[i] : 0;
      else if (!m) v[i] = v[i] < COLOURS ? v[i] : 0;
    }
    for (int at : {(int)TEXT, (int)PLATE}) {
      const int n = at == TEXT ? LETTERS : SIGNS;
      std::string s = word(at, n);
      for (char &c : s)
        if (!sign(c)) c = ' ';
      while (!s.empty() && s.back() == ' ') s.pop_back();
      while (!s.empty() && s[0] == ' ') s.erase(0, 1);
      write(at, n, fit(s) ? s : "");
    }
  }
  // Letters in figures and letters twice over do not get a word through. The lists are turned by thirteen so that nobody has to read them here.
  static bool fit(const std::string &t) {
    static const char *in[] = {"shpx", "fuvg", "phag", "avtt", "snttbg", "ergneq", "juber", "fyhg", "crqb", "qvyqb", "ovgpu", "wvmm", "obare", "gjng", "xvxr", "cravf", "intvan", "nahf", "pyvg", "wvunq", "nffubyr", "uvgyre", "xxx", "puvax", "jnax", "genaal", "zbyrfg",
                                // makes and sponsors: nothing here is a real one
                                "sreenev", "cbefpur", "gblbgn", "ubaqn", "puriebyrg", "pbeirggr", "zhfgnat", "avffna", "fhoneh", "zbovyv", "erqohyy", "tbbqlrne", "zvpuryva", "cveryyv", "ynzobetu", "grfyn", "ulhaqnv", "ibyxfjn", "zreprqrf", "pnqvyynp", "pnzneb", "gvzubegba", "zbafgrerare", "zbcne", "zvgfhovfu", "puelfyre"},
                      *whole[] = {"nff", "nffrf", "snt", "gvg", "gvgf", "fcvp", "tbbx", "pbba", "qlxr", "ubzb", "nany", "frk", "cbea", "pbpx", "qvpx", "cvff", "cevpx", "obbo", "obbof", "encr", "encrq", "encvfg", "phz", "anmv", "anmvf", "ff", "fcrez", "ubr", "ubrf", "sbeq", "ozj", "nhqv", "wrrc", "tzp", "furyy", "rffb"};
    static const auto turned = [](const char *s) {
      std::string o;
      for (; *s; s++) o += *s >= 'a' && *s <= 'z' ? (char)('A' + (*s - 'a' + 13) % 26) : *s;
      return o;
    };
    const auto once = [](const std::string &s) {
      std::string o;
      for (char c : s)
        if (o.empty() || o.back() != c) o += c;
      return o;
    };
    std::string all;
    std::vector<std::string> part(1);
    for (char c : t) {
      static const char *a = "0134578", *b = "OIEASTB";
      if (const char *q = strchr(a, c); q && c) c = b[q - a];
      if (c >= 'A' && c <= 'Z') all += c, part.back() += c;
      else if (!part.back().empty()) part.push_back("");
    }
    const std::string o = once(all);
    for (const char *w : in) {
      const std::string q = turned(w);
      if (all.find(q) != std::string::npos || (q.size() > 3 && o.find(once(q)) != std::string::npos)) return false;
    }
    part.push_back(all);
    for (const char *w : whole)
      if (const std::string q = turned(w); std::find(part.begin(), part.end(), q) != part.end()) return false;
    return true;
  }
  std::string hex() const {
    int n = N;
    while (n && !v[n - 1]) n--;
    std::string s;
    for (int i = 0; i < n; i++) s += fmt("%02x", v[i]);
    return s;
  }
  static Custom unhex(const std::string &s) {
    Custom c;
    const auto d = [](char q) { return q >= '0' && q <= '9' ? q - '0' : q >= 'a' && q <= 'f' ? q - 'a' + 10 : 0; };
    for (int i = 0; i < N && i * 2 + 1 < (int)s.size(); i++) c.v[i] = (uint8_t)(d(s[i * 2]) << 4 | d(s[i * 2 + 1]));
    c.mend();
    return c;
  }
  void plain() {  // what a respray covers
    for (int i = FINISH; i < RIM; i++)
      if (i != CALIPER) v[i] = 0;
  }
};

// Every one that has been seen since the program began, each once: vehicles, recordings and pieces that fell off carry the number. Nothing is taken out, so
// that a recording always finds the car as it was. 0 is a car as it comes from the works, 1 the one in the shop, which changes with every key.
struct Kits {
  enum { BENCH = 1, MOST = 4000 };
  std::vector<Custom> all = std::vector<Custom>(2);
  int of(const Custom &c) {
    if (!c.any()) return 0;
    for (size_t i = 2; i < all.size(); i++)
      if (all[i] == c) return (int)i;
    if (all.size() >= MOST) return 0;
    all.push_back(c);
    return (int)all.size() - 1;
  }
  const Custom &at(int i) const { return all[i > 0 && i < (int)all.size() ? i : 0]; }
};
static Kits gKits;

// ---- pictures all cars share: three flames in each of two, and the letters. Not colours but the way to the nearest edge, so that they stay sharp close by ----
struct CustomArt {
  static constexpr int W = 1024, H = 512, REACH = 24;                 // pixels a value of 0 or 1 is away from the edge
  static constexpr int GW = 40, GH = 64, COLS = 10, ROWS = 4, GR = 7;  // one letter
  inline static vec4 art[2], font;
  inline static float wide[3][41] = {};  // of each letter, as a share of its cell
  static void edt(std::vector<float> &f, int w, int h) {  // squared distances, Felzenszwalb and Huttenlocher
    const int m = std::max(w, h);
    std::vector<float> d(m), z(m + 1), q(m);
    std::vector<int> p(m);
    const auto line = [&](int n, auto get, auto set) {
      int k = 0;
      for (int i = 0; i < n; i++) q[i] = get(i);
      p[0] = 0, z[0] = -1e20f, z[1] = 1e20f;
      for (int i = 1; i < n; i++) {
        float s;
        while ((s = ((q[i] + (float)i * i) - (q[p[k]] + (float)p[k] * p[k])) / (2.f * (i - p[k]))) <= z[k]) k--;
        k++, p[k] = i, z[k] = s, z[k + 1] = 1e20f;
      }
      k = 0;
      for (int i = 0; i < n; i++) {
        while (z[k + 1] < i) k++;
        d[i] = (float)(i - p[k]) * (i - p[k]) + q[p[k]];
      }
      for (int i = 0; i < n; i++) set(i, d[i]);
    };
    for (int x = 0; x < w; x++) line(h, [&](int i) { return f[(size_t)i * w + x]; }, [&](int i, float a) { f[(size_t)i * w + x] = a; });
    for (int y = 0; y < h; y++) line(w, [&](int i) { return f[(size_t)y * w + i]; }, [&](int i, float a) { f[(size_t)y * w + i] = a; });
  }
  static std::vector<float> signedOf(const std::vector<uint8_t> &on, int w, int h) {  // above 0 inside
    std::vector<float> a(on.size()), b(on.size());
    for (size_t i = 0; i < on.size(); i++) a[i] = on[i] ? 0 : 1e9f, b[i] = on[i] ? 1e9f : 0;
    edt(a, w, h), edt(b, w, h);
    for (size_t i = 0; i < on.size(); i++) a[i] = on[i] ? sqrtf(b[i]) - .5f : .5f - sqrtf(a[i]);
    return a;
  }
  static uint8_t pack(float lin) {  // the atlas is read as sRGB
    lin = clampf(lin, 0, 1);
    return (uint8_t)(255 * (lin <= .0031308f ? lin * 12.92f : 1.055f * powf(lin, 1 / 2.4f) - .055f) + .5f);
  }
  struct Lick {
    float v, len, w, sway, tip;  // where it leaves the nose, how far back it reaches, half its width, how much it swings and where its point ends up, all in shares of the picture
    float from = .0f;            // it parts from the rest here
  };
  // Tongues that swell, neck and run out into a point. Afterwards every crotch between two is rounded out by r, as a painter lays his tape.
  static std::vector<float> flame(const std::vector<Lick> &all, float root, float r, float sharp) {
    const int w = W * 2, h = H * 2;
    std::vector<uint8_t> on((size_t)w * h);
    const auto disc = [&](float x, float y, float q) {
      for (int j = std::max(0, (int)(y - q)); j <= std::min(h - 1, (int)(y + q)); j++) {
        const float d = q * q - (j - y) * (j - y);
        if (d < 0) continue;
        const float e = sqrtf(d);
        for (int i = std::max(0, (int)(x - e)); i <= std::min(w - 1, (int)(x + e)); i++) on[(size_t)j * w + i] = 1;
      }
    };
    for (int j = 0; j < h; j++) {
      const float q = root * w * (1 + .10f * sinf(j * .021f));
      for (int i = 0; i < (int)q; i++) on[(size_t)j * w + i] = 1;
    }
    for (const Lick &l : all) {
      const vec2 a{l.from, l.v}, b{l.from + l.len * .34f, l.v + l.sway}, c{l.from + l.len * .62f, l.v - l.sway * 1.15f}, d{l.from + l.len, l.v + l.tip};
      for (int i = 0; i <= 1600; i++) {
        const float t = i / 1600.f, s = 1 - t;
        const vec2 p = a * (s * s * s) + b * (3 * s * s * t) + c * (3 * s * t * t) + d * (t * t * t);
        const float belly = sharp > .5f ? 1 - t : (1 - .30f * expf(-(t - .13f) * (t - .13f) * 160)) * powf(s, .72f) * (.86f + .34f * sinf(PI * std::min(1.f, t * 1.25f)));
        disc(p.x * w, p.y * h, std::max(.7f, l.w * h * belly));
      }
    }
    std::vector<float> d = signedOf(on, w, h);
    const float R_ = r * h;
    for (size_t i = 0; i < on.size(); i++) on[i] = d[i] > -R_;
    d = signedOf(on, w, h);
    for (float &q : d) q -= R_;  // the points keep their shape, the crotches do not
    std::vector<float> o((size_t)W * H);
    for (int j = 0; j < H; j++)
      for (int i = 0; i < W; i++) {
        const size_t k = ((size_t)j * 2 * w) + i * 2;
        o[(size_t)j * W + i] = (d[k] + d[k + 1] + d[k + w] + d[k + w + 1]) * .125f;
      }
    return o;
  }
  static void init() {
    typedef std::vector<Lick> L;
    // v 0 is the middle of the hood, .5 the shoulder, 1 the sill. u 1 lies 3.4 m behind the nose
    static const L hot{{.00f, .37f, .050f, .000f, .000f}, {.105f, .30f, .040f, .034f, -.020f}, {.205f, .39f, .046f, -.040f, .035f}, {.315f, .27f, .036f, .036f, -.012f}, {.420f, .44f, .046f, -.034f, .030f}, {.530f, .72f, .050f, .040f, -.045f}, {.635f, .52f, .040f, -.045f, .040f}, {.735f, .80f, .048f, .042f, -.050f}, {.835f, .46f, .040f, -.036f, .030f}, {.930f, .60f, .040f, .030f, -.020f}};
    static const L old{{.00f, .24f, .060f, .000f, .000f}, {.135f, .28f, .056f, .030f, -.040f}, {.275f, .22f, .052f, -.030f, .030f}, {.415f, .27f, .056f, .026f, -.030f}, {.550f, .38f, .058f, -.040f, .036f}, {.690f, .30f, .054f, .036f, -.040f}, {.830f, .36f, .056f, -.034f, .030f}, {.960f, .25f, .046f, .020f, -.016f}};
    static const L thin{{.00f, .42f, .026f, .000f, .000f}, {.070f, .34f, .024f, .060f, -.050f}, {.150f, .44f, .028f, -.066f, .070f}, {.240f, .30f, .022f, .070f, -.060f}, {.320f, .46f, .028f, -.060f, .040f}, {.410f, .36f, .022f, .070f, -.050f}, {.490f, .88f, .030f, -.070f, .080f}, {.570f, .60f, .024f, .080f, -.070f}, {.650f, .93f, .030f, -.070f, .060f}, {.735f, .55f, .024f, .076f, -.070f}, {.815f, .84f, .028f, -.070f, .060f}, {.900f, .50f, .022f, .050f, -.050f}, {.960f, .66f, .022f, -.030f, .010f}};
    static const L hook{{.00f, .34f, .052f, .000f, .000f}, {.130f, .30f, .050f, .100f, -.105f}, {.270f, .36f, .054f, -.100f, .110f}, {.410f, .33f, .046f, .100f, -.080f}, {.550f, .62f, .056f, -.110f, .120f}, {.700f, .74f, .056f, .110f, -.120f}, {.850f, .58f, .052f, -.100f, .070f}};
    static const L straight{{.00f, .36f, .072f, .000f, .000f}, {.165f, .40f, .070f, .000f, -.010f}, {.330f, .36f, .070f, .000f, .000f}, {.500f, .88f, .070f, .000f, .000f}, {.665f, .70f, .070f, .000f, .000f}, {.830f, .52f, .070f, .000f, .000f}, {.985f, .36f, .066f, .000f, .000f}};
    static const L blade{{.00f, .30f, .035f, .000f, .000f}, {.120f, .36f, .034f, .012f, .050f}, {.250f, .40f, .034f, .014f, .060f}, {.380f, .44f, .036f, .014f, .066f}, {.520f, .96f, .050f, -.020f, -.030f}, {.640f, .78f, .040f, -.020f, -.045f}, {.760f, .62f, .036f, -.020f, -.055f}, {.880f, .46f, .032f, -.020f, -.060f}};
    std::vector<float> d[6];
    std::vector<std::thread> job;
    for (int i = 0; i < 6; i++) job.emplace_back([&, i] {
      d[i] = i == 0 ? flame(hot, .045f, .020f, 0) : i == 1 ? flame(old, .055f, .026f, 0) : i == 2 ? flame(thin, .030f, .011f, 0) : i == 3 ? flame(hook, .040f, .006f, 1) : i == 4 ? flame(straight, .030f, .012f, 1) : flame(blade, .020f, .004f, 1);
    });
    for (auto &q : job) q.join();
    std::vector<uint8_t> px((size_t)W * H * 3);
    for (int k = 0; k < 2; k++) {
      for (size_t i = 0; i < (size_t)W * H; i++)
        for (int c = 0; c < 3; c++) px[((H - 1 - i / W) * W + i % W) * 3 + c] = pack(.5f + d[k * 3 + c][i] / (2 * REACH));  // top row first
      art[k] = gAtlas.add(W, H, px.data());
    }
    letters();
  }
  static void letters() {
    static const char *face[] = {F_IMPACT, F_ROCK, F_BRUSH};
    const int Z = 4, w = GW * COLS, h = GH * ROWS;
    std::vector<uint8_t> px((size_t)w * h * 3, 0);
    for (int f = 0; f < 3; f++) {
      const int cw = GW * Z, ch = GH * Z;
      for (int c = 1; c < 40; c++) {
        std::vector<uint8_t> g((size_t)cw * ch, 0);
        CGColorSpaceRef cs = CGColorSpaceCreateDeviceGray();
        CGContextRef x = CGBitmapContextCreate(g.data(), cw, ch, 8, cw, cs, kCGImageAlphaNone);
        CGColorSpaceRelease(cs);
        Paint p{x, (float)cw, (float)ch};
        const char s[2] = {Custom::signs()[c], 0};
        p.text(s, face[f], ch * (f == 2 ? .82f : .92f), cw * .5f, ch * .5f, 0xffffff, cw * .84f);
        CGContextRelease(x);
        int lo = cw, hi = 0;
        for (int j = 0; j < ch; j++)
          for (int i = 0; i < cw; i++) {
            uint8_t &q = g[(size_t)j * cw + i];
            q = q > 127;
            if (q) lo = std::min(lo, i), hi = std::max(hi, i);
          }
        wide[f][c] = hi > lo ? (hi - lo) / (float)cw : .3f;
        const std::vector<float> d = signedOf(g, cw, ch);
        for (int j = 0; j < GH; j++)
          for (int i = 0; i < GW; i++) {
            float a = 0;
            for (int q = 0; q < Z * Z; q++) a += d[(size_t)(j * Z + q / Z) * cw + i * Z + q % Z];
            px[((size_t)((c / COLS) * GH + j) * w + (c % COLS) * GW + i) * 3 + f] = pack(.5f + a / (Z * Z * Z) / (2 * GR));
          }
      }
      wide[f][0] = .34f;
    }
    font = gAtlas.add(w, h, px.data());
  }
};
