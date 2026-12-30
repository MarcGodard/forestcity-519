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
  std::string load(const std::string &path) {  // what is wrong with it, or nothing
    std::vector<uint8_t> b;
    if (FILE *f = fopen(path.c_str(), "rb")) {
      uint8_t k[65536];
      for (size_t n; b.size() < (32u << 20) && (n = fread(k, 1, sizeof k, f)) > 0;) b.insert(b.end(), k, k + n);
      fclose(f);
    } else
      return "there is no such picture";
    const auto u32 = [&](size_t i) { return (uint32_t)b[i] << 24 | b[i + 1] << 16 | b[i + 2] << 8 | b[i + 3]; };
    if (b.size() < 33 || memcmp(b.data(), "\x89PNG\r\n\x1a\n", 8)) return "that is no PNG";
    w = (int)u32(16), h = (int)u32(20);
    const int deep = b[24], type = b[25];
    if (w < 1 || h < 1 || w > 4096 || h > 4096) return "it is too large";
    if (b[28] || !(deep == 8 || ((type == 0 || type == 3) && (deep == 1 || deep == 2 || deep == 4)))) return "it is saved in a rare way";
    const int ch = type == 0 || type == 3 ? 1 : type == 4 ? 2 : type == 2 ? 3 : type == 6 ? 4 : 0;
    if (!ch) return "it is saved in a rare way";
    std::vector<uint8_t> z, pal(768, 0), clear(256, 255);
    for (size_t i = 8; i + 12 <= b.size();) {
      const size_t n = u32(i);
      if (n > b.size() - i - 12) break;
      if (!memcmp(&b[i + 4], "IDAT", 4)) z.insert(z.end(), &b[i + 8], &b[i + 8] + n);
      if (!memcmp(&b[i + 4], "PLTE", 4)) memcpy(pal.data(), &b[i + 8], std::min<size_t>(n, 768));
      if (!memcmp(&b[i + 4], "tRNS", 4) && type == 3) memcpy(clear.data(), &b[i + 8], std::min<size_t>(n, 256));
      i += n + 12;
    }
    const size_t row = ((size_t)w * ch * deep + 7) / 8, bpp = (size_t)std::max(1, ch * deep / 8);
    std::vector<uint8_t> raw((row + 1) * h);
    uLongf got = (uLongf)raw.size();
    if (z.empty() || uncompress(raw.data(), &got, z.data(), (uLong)z.size()) != Z_OK || got != raw.size()) return "the file is damaged";
    px.resize((size_t)w * h * 3);
    std::vector<uint8_t> up(row, 0);
    for (int y = 0; y < h; y++) {
      uint8_t *q = &raw[(row + 1) * y + 1];
      const int f = q[-1];
      if (f > 4) return "the file is damaged";
      for (size_t i = 0; i < row; i++) {
        const int a = i >= bpp ? q[i - bpp] : 0, c = i >= bpp ? up[i - bpp] : 0, o = up[i], p = a + o - c, pa = abs(p - a), pb = abs(p - o), pc = abs(p - c);
        q[i] += (uint8_t)(f == 1 ? a : f == 2 ? o : f == 3 ? (a + o) / 2 : f == 4 ? (pa <= pb && pa <= pc ? a : pb <= pc ? o : c) : 0);
      }
      memcpy(up.data(), q, row);
      for (int x = 0; x < w; x++) {
        uint8_t c[4] = {0, 0, 0, 255};
        if (ch == 1) {
          const int v = q[(size_t)x * deep / 8] >> (8 - deep - x * deep % 8) & ((1 << deep) - 1);
          for (int k = 0; k < 3; k++) c[k] = type == 3 ? pal[v * 3 + k] : (uint8_t)(v * 255 / ((1 << deep) - 1));
          if (type == 3) c[3] = clear[v];
        } else {
          const uint8_t *s = q + (size_t)x * ch;
          for (int k = 0; k < 3; k++) c[k] = ch == 2 ? s[0] : s[k];
          if (ch != 3) c[3] = s[ch - 1];
        }
        for (int k = 0; k < 3; k++) px[((size_t)y * w + x) * 3 + k] = (uint8_t)((c[k] * c[3] + 255 * (255 - c[3])) / 255);  // see-through is white paper
      }
    }
    return "";
  }
};

struct Ads {
  enum Where { BILLBOARD, SIDE, BACK, SHELTER, WHERE_N };
  enum Owner { BUSINESS, MINE, MADE_UP };
  struct Form {
    const char *name;
    int w, h;  // most pixels, and by that the shape
  };
  static const Form &form(int w) {  // tools/ads.py has the same table
    static const Form f[] = {{"billboard", 1000, 500}, {"bus-side", 960, 208}, {"bus-back", 640, 192}, {"shelter", 400, 576}};
    return f[w];
  }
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

  static void grumble(const std::string &s) {
    static std::set<std::string> said;
    if (said.insert(s).second) fprintf(stderr, "ads: %s\n", s.c_str());
  }
  static std::string folder() {
    const std::string c = Town::folder();
    return c.size() > 6 ? c.substr(0, c.size() - 6) + "ads" : "ads";
  }
  static std::string text(const std::string &path) {
    std::string o;
    if (FILE *f = fopen(path.c_str(), "rb")) {
      char k[4096];
      for (size_t n; o.size() < (4u << 20) && (n = fread(k, 1, sizeof k, f)) > 0;) o.append(k, n);
      fclose(f);
    }
    return o;
  }
  static std::string slug(const std::string &s) {
    std::string o;
    for (unsigned char c : s)
      if (isalnum(c) && c < 128) o += (char)tolower(c);
      else if (!o.empty() && o.back() != '-') o += '-';
    while (!o.empty() && o.back() == '-') o.pop_back();
    return o.substr(0, 40);
  }
  static std::string upper(std::string s) {
    for (char &c : s) c = (char)toupper((unsigned char)c);
    return s;
  }
  static int date(const std::string &s) {  // 2027-01-31, or -1
    int y, m, d;
    if (s.size() != 10 || sscanf(s.c_str(), "%4d-%2d-%2d", &y, &m, &d) != 3 || m < 1 || m > 12 || d < 1 || d > 31 || y < 2000 || y > 2200) return -1;
    return Env::dayOf(y, m, d);
  }
  static uint32_t mix(uint32_t a, uint32_t b) {
    a ^= b * 0x9e3779b1u;
    a = (a ^ a >> 15) * 0x85ebca6bu;
    a = (a ^ a >> 13) * 0xc2b2ae35u;
    return a ^ a >> 16;
  }

  // ---- while the signs are painted ----
  void paint() {
    if (!gTown.on) return;
    boards();
    std::vector<vec2> where;  // to try a place on
    for (auto &q : board) where.push_back({q.p.x, q.p.z});
    for (auto &q : townStops())
      if (q.shelter) where.push_back({q.p.x, q.p.z});
    const std::string t = text(folder() + "/ads.json");
    int line = 0;
    const Js file = Js::read(t, &line);
    if (line) grumble(fmt("ads.json has a typing mistake at or just before line %d, and ads after it may be missing. See python3 tools/ads.py check", line));
    if (file["ads"].kind != Js::LIST) return grumble(t.empty() ? "no ads/ads.json, every spot stays empty" : "ads.json cannot be read, every spot stays empty");
    float area = 0;
    for (int form_ = 0; form_ < WHERE_N; form_++)  // like beside like: packs best
      for (auto &kid : file["ads"].kids) {
        const Js &j = kid.second;
        const std::string at = j["where"].s;
        int w = 0;
        while (w < WHERE_N && at != form(w).name) w++;
        const std::string me = "\"" + j["name"].s + "\" (" + (at.empty() ? "nowhere" : at) + "): ";
        if (w == WHERE_N) {
          grumble(me + "\"where\" must be billboard, bus-side, bus-back or shelter. Left out");
          continue;
        }
        if (w != form_) continue;
        Ad a;
        a.where = w, a.name = j["name"].s, a.place = upper(j["place"].s), a.file = j["picture"].s;
        a.id = slug(a.name) + "/" + at;
        const std::string o = j["owner"].s;
        a.owner = o == "mine" ? MINE : o == "made-up" ? MADE_UP : BUSINESS;
        if (!o.empty() && o != "mine" && o != "made-up" && o != "business") grumble(me + "\"owner\" is mine, business or made-up. Taken as business");
        if (j["share"].kind == Js::NUM) a.share = clampf((float)j["share"].n, 0, 100) / 100;
        std::string bad;
        if (slug(a.name).empty()) bad = "it needs a name";
        if (a.share <= 0 && a.owner != MADE_UP) bad = "with a share of 0 it never shows";
        for (const char *k : {"name", "picture", "where", "owner", "from", "until", "place"})
          if (j[k].kind != Js::NIL && j[k].kind != Js::STR) bad = std::string("\"") + k + "\" must be words in quotes";
        for (const char *k : {"from", "until"})
          if (const std::string d = j[k].s; !d.empty()) {
            const int n = date(d);
            if (n < 0) bad = std::string("\"") + k + "\" must look like 2027-01-31";
            (*k == 'f' ? a.from : a.until) = n;
          }
        if (a.file.empty() || a.file.find('/') != std::string::npos) bad = "\"picture\" must be the name of a file in ads/";
        if (!a.place.empty() && (w == SIDE || w == BACK)) grumble(me + "a bus drives everywhere, \"place\" does nothing"), a.place.clear();
        if (bad.empty() && !a.place.empty()) {
          bool any = false;
          for (size_t i = 0; i < where.size() && !any; i++) any = (i < board.size()) == (w == BILLBOARD) && within(a.place, where[i], i < board.size() ? board[i].name : "");
          if (!any) bad = "there is no such spot at \"" + j["place"].s + "\"";
        }
        Picture p;
        if (bad.empty()) bad = p.load(folder() + "/" + a.file);
        const Form &f = form(w);
        if (bad.empty() && fabsf((float)p.w / p.h / ((float)f.w / f.h) - 1) > .04f) bad = "it has the wrong shape";
        if (bad.empty() && (p.w > f.w + 8 || p.h > f.h + 8)) bad = "it is too large";
        if (bad.empty() && (area += (p.w + 8.f) * (p.h + 8)) > 8.f * Atlas::N * Atlas::N) bad = "there are too many ads already";
        if (!bad.empty()) {
          grumble(me + a.file + ": " + bad + ". Left out. See python3 tools/ads.py check");
          continue;
        }
        a.uv = gAtlas.add(p.w, p.h, p.px.data());
        all.push_back(a);
      }
  }
  void boards() {
    const Js file = Js::read(text(Town::folder() + "/" + gTown.file + ".boards.json"));
    for (auto &kid : file["boards"].kids) {
      const Js &j = kid.second;
      Board b;
      b.name = j["name"].s;
      const float x = clampf((float)j["x"].n, -4e4f, 4e4f), z = clampf((float)j["z"].n, -4e4f, 4e4f);
      if (gTown.outside({x, 0, z}) > 0) continue;
      b.p = {x, gTown.lift(x, z), z};
      b.yaw = (float)j["yaw"].n * PI / 180;
      b.kind = j["kind"].s == "digital" ? 2 : j["kind"].s == "pole" ? 1 : 0;
      b.faces = j["faces"].i(1, 2);
      boardIn[{gTown.ix(x), gTown.iz(z)}].push_back((int)board.size());
      board.push_back(b);
    }
  }
  static bool within(const std::string &place, vec2 p, const std::string &name) {  // a part of town, or words out of the name of the spot
    const int d = gTown.districtOf(p.x, p.y);
    if (d >= 0 && upper(gTown.text(gTown.district[d].name)) == place) return true;
    return !name.empty() && upper(name).find(place) != std::string::npos;
  }

  // ---- who hangs where ----
  struct Spot {
    vec3 p;
    int n = 0;  // pictures it holds
    int shown[4] = {-1, -1, -1, -1}, want[4] = {-1, -1, -1, -1};
  };
  std::vector<Spot> spot;  // the billboards, then every bus stop: a prop's tag is one more than its number here
  bool online = false;
  int today = 0, key = -1;
  static int now() {  // the real date: contracts run by it, whatever day it is in the game
    static int day = 0;
    static float at = -1e9f;
    if (fabsf(gTime - at) > 30 || !day) {
      const time_t t = time(nullptr);
      const tm *q = localtime(&t);
      day = Env::dayOf(q->tm_year + 1900, q->tm_mon + 1, q->tm_mday), at = gTime;
    }
    return day;
  }
  bool runs(const Ad &a) const { return today >= a.from && today <= a.until && (online || a.owner != BUSINESS); }
  // How much of a spot each of these gets. Made-up ones share what the others leave.
  std::vector<float> parts(const std::vector<int> &l) const {
    float real = 0;
    int made = 0;
    for (int i : l) all[i].owner == MADE_UP ? (void)made++ : (void)(real += all[i].share);
    const float k = real > 1 || (!made && real > 0) ? 1 / real : 1, rest = made ? std::max(0.f, 1 - real * k) / made : 0;
    std::vector<float> o;
    for (int i : l) o.push_back(all[i].owner == MADE_UP ? rest : all[i].share * k);
    return o;
  }
  int week() const { return (today + 3) / 7; }  // paper is changed on Mondays
  void spots() {
    if (!spot.empty()) return;
    for (auto &b : board) spot.push_back({b.p, b.kind == 2 ? 4 : b.faces});
    for (auto &q : townStops()) spot.push_back({q.p, q.shelter ? 2 : 0});
  }
  void plan() {
    spots();
    std::vector<float> due(all.size());
    for (size_t i = 0; i < all.size(); i++) due[i] = (mix(week(), (uint32_t)i + 7) & 1023) / 1024.f;  // so that others come first every week
    for (size_t s = 0; s < spot.size(); s++) {
      Spot &q = spot[s];
      const bool big = s < board.size();
      std::vector<int> l;
      for (size_t i = 0; i < all.size(); i++)
        if (all[i].where == (big ? BILLBOARD : SHELTER) && runs(all[i]) && (all[i].place.empty() || within(all[i].place, {q.p.x, q.p.z}, big ? board[s].name : ""))) l.push_back((int)i);
      const std::vector<float> part = parts(l);
      std::set<std::string> beside;  // names on the signs around, as far as they are given out
      for (size_t o = big ? 0 : board.size(); o < s; o++)
        if (len(spot[o].p - q.p) < (big ? 450 : 260))
          for (int k = 0; k < spot[o].n; k++)
            if (spot[o].want[k] >= 0) beside.insert(all[spot[o].want[k]].name);
      for (int k = 0; k < q.n; k++) {
        for (size_t i = 0; i < l.size(); i++) due[l[i]] += part[i];
        int best = -1;
        for (int easy = 0; easy < 3 && best < 0; easy++)  // in a crowd, then only not twice on one, then anything
          for (size_t i = 0; i < l.size(); i++) {
            bool twice = false;
            for (int m = 0; m < k; m++) twice |= all[q.want[m]].name == all[l[i]].name;
            if ((easy < 2 && twice) || (easy < 1 && beside.count(all[l[i]].name)) || part[i] <= 0) continue;
            if (best < 0 || due[l[i]] > due[best]) best = l[i];
          }
        q.want[k] = best;
        if (best >= 0) due[best] -= 1;
      }
    }
  }
  // ---- what the camera sees ----
  vec3 eye{0, 0, 0}, fwd{1, 0, 0};
  float wide = .8f, high = .5f;  // half angles, tangents
  bool inView(vec3 p, float r) const {
    const vec3 d = p - eye;
    return dot(d, fwd) > cosf(atanf(sqrtf(wide * wide + high * high)) + atanf(r / std::max(1.f, len(d)))) * len(d) || len(d) < r;
  }
  void frame(const View &v, float aspect, bool on, int day) {
    frames++;
    eye = v.eye, fwd = norm(v.at - v.eye);
    high = std::max(gWide, tanf(v.fov * .5f)), wide = std::max(gWide, high * aspect);
    offers.clear();
    if (!gTown.on || film) return;
    if (force >= 0) on = force;
    online = on;
    today = on && day ? day : now();
    if (const int k = today * 2 + on; k != key) {
      const bool first = key < 0;
      key = k;
      plan();
      if (first)
        for (Spot &s : spot) memcpy(s.shown, s.want, sizeof s.want);
      changing = !first;
    }
    if (!changing || frames % 10) return;
    changing = false;  // others go up only where nobody is looking
    for (size_t i = 0; i < spot.size(); i++) {
      Spot &s = spot[i];
      if (!memcmp(s.shown, s.want, sizeof s.want)) continue;
      const bool big = i < board.size();
      if (len(s.p - eye) > (big ? FAR : 210) || !inView(s.p + vec3{0, 4, 0}, 12)) memcpy(s.shown, s.want, sizeof s.want);
      else changing = true;
    }
  }
  static constexpr float FAR = 900;  // billboards show this far
  bool changing = false;
  bool portable = false;  // no ad placement travels in a stunt
  bool film = false;  // the program that films a clip: everything hangs as recorded, nothing changes and nothing is counted, see ClipTape::Hung
  long wall = 0;  // the second on the clocks of that time, 0: now
  int force = -1;  // for scripted takes: 1 as if online, 0 as if not
  long frames = 0;
  // Two pictures and whether there is a second face, as Kit::tagged() reads it. A digital one goes on by the clock on everybody's wall.
  uint32_t tagOf(uint32_t tag) const {
    const size_t i = tag - 1;
    if (i >= spot.size()) return 1u << 30;
    const Spot &s = spot[i];
    int a = s.shown[0], b = s.shown[1], two = 1;
    if (i < board.size()) {
      two = board[i].faces == 2;
      if (board[i].kind == 2) {
        const long t = (wall ? wall : (long)time(nullptr)) / 10;
        a = s.shown[t % 4], b = s.shown[(t + 2) % 4];
      }
      if (!two) b = -1;
    }
    if (portable) a = b = -1;
    return 1u << 30 | (uint32_t)two << 20 | (uint32_t)(b + 1) << 10 | (uint32_t)(a + 1);
  }
  const Ad *of(uint32_t tag, int face) const {
    const int i = (int)(tag >> (face ? 10 : 0) & 1023) - 1;
    return i >= 0 && i < (int)all.size() ? &all[i] : nullptr;
  }

  // ---- buses: three pictures each, by the number of the bus ----
  struct Bus {
    int key = -1, ad[3] = {-1, -1, -1};
    long seen = 0;
  };
  std::unordered_map<uint32_t, Bus> bus;
  const int *onBus(uint32_t gen, vec3 p) {  // right, left, behind
    Bus &b = bus[gen];
    if (b.key != key && (b.key < 0 || b.seen < frames - 2 || len(p - eye) > 200 || !inView(p, 8))) {
      b.key = key;
      for (int k = 0; k < 3; k++) {
        std::vector<int> l;
        for (size_t i = 0; i < all.size(); i++)
          if (all[i].where == (k == 2 ? BACK : SIDE) && runs(all[i])) l.push_back((int)i);
        const std::vector<float> part = parts(l);
        b.ad[k] = -1;
        for (int go = 0; go < 9; go++) {
          double u = gen * .6180339887 + (mix(week(), k) & 1023) / 1024. + go * .37;
          u -= floor(u);
          int at = -1;
          for (size_t i = 0; i < l.size(); i++)
            if (part[i] > 0) {
              at = l[i];
              if ((u -= part[i]) < 0) break;
            }
          b.ad[k] = at;
          bool twice = false;
          for (int m = 0; m < k; m++) twice |= at >= 0 && b.ad[m] >= 0 && all[b.ad[m]].name == all[at].name;
          if (!twice) break;
        }
      }
    }
    b.seen = frames;
    if (bus.size() > 300)
      for (auto i = bus.begin(); i != bus.end();) i = i->second.seen < frames - 600 ? bus.erase(i) : std::next(i);
    return bus[gen].ad;
  }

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
  void offer(uint64_t where, const Ad *a, vec3 p, vec3 n, float size) {
    if (!online || film || !a || a->owner != BUSINESS) return;
    const vec3 d = eye - p;
    const float l = std::max(.5f, len(d)), c = dot(d, n) / l;
    if (c < .35f || size * c / l < .045f) return;
    const vec3 r = norm(cross(fwd, vec3{0, 1, 0})), u = cross(r, fwd), q = p - eye;
    const float z = dot(q, fwd);
    if (z < .5f || fabsf(dot(q, r)) > z * wide * .92f || fabsf(dot(q, u)) > z * high * .92f) return;
    offers.push_back({where, a, p + n * .3f});
  }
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
  void list() const {
    for (auto &a : all) {
      int n = 0, all_ = 0;
      for (size_t i = 0; i < spot.size(); i++)
        if ((i < board.size() ? BILLBOARD : SHELTER) == a.where)
          for (int k = 0; k < spot[i].n; k++) all_++, n += spot[i].want[k] >= 0 && &all[spot[i].want[k]] == &a;
      fprintf(stderr, "ad %s: %d of %d\n", a.id.c_str(), n, all_);
    }
    for (size_t i = 0; i < spot.size(); i++)
      if (spot[i].n) {
        const vec2 p{spot[i].p.x, spot[i].p.z};
        const bool b = i < board.size();
        fprintf(stderr, "spot %zu %s %.1f %.1f yaw %.0f ground %d%s:", i, b ? board[i].name.c_str() : "shelter", p.x, p.y, b ? board[i].yaw * 180 / PI : 0.f, (int)gTown.at(p.x, p.y), b && board[i].gone ? " NO ROOM" : "");
        for (int k = 0; k < spot[i].n; k++) fprintf(stderr, " %s/%s", spot[i].shown[k] < 0 ? "-" : all[spot[i].shown[k]].id.c_str(), spot[i].want[k] == spot[i].shown[k] ? "" : "changing");
        fputc('\n', stderr);
      }
    for (auto &q : sums) fprintf(stderr, "seen %s: %d times\n", q.first.c_str(), q.second);
  }
  std::string report() {  // what there is to tell since the last time, as a message to the server
    std::string o;
    int n = 0;
    for (auto &q : sums)
      if (n++ < 40) o += (o.empty() ? "" : ",") + ("[" + Js::quote(q.first)) + fmt(",%d]", q.second);
    sums.clear();
    return o.empty() ? o : "{\"t\":\"ads\",\"seen\":[" + o + "]}";
  }
};
static Ads ads;
