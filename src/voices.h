// ============================================================================
//  8b. VOICES
//     cities/voices.sounds, made by tools/voice_bake.py: the lines of
//     street_talk.inc, spoken. Ten people; everybody in the street gets one of
//     them by looks and keeps it. Without the file, people are heard as before.
// ============================================================================
struct Voices {
  static constexpr int RATE = 22050, LONGEST = RATE * 8, SLOTS = 24;
  static constexpr float LEVEL = .13f;  // loudest eighth of a second of every clip as the ear weighs it, near enough
  enum Kind : uint8_t { LINE, SHOUT, SCREAM, CHAT };  // CHAT: small talk for any day of the year, also the murmur of a crowd
  struct Who {
    bool fem;
    float age[2], skin[2];
  };
  struct Clip {
    uint8_t who, kind;
    uint32_t hash, n;
    size_t at;
  };
  std::vector<uint8_t> raw;
  std::vector<Who> who;
  std::vector<Clip> clip;
  std::unordered_map<uint64_t, int> by;  // who and line
  std::vector<float> slot[SLOTS];        // what is being said: filled by the main thread, read by the audio thread, taken again long after it was heard
  int next = 0, len[SLOTS] = {};

  static uint32_t hash(const char *s) {
    uint32_t h = 2166136261u;
    while (*s) h = (h ^ (uint8_t)*s++) * 16777619u;
    return h;
  }
  Voices() {
    if (getenv("GRIDLOCK_CALCULATED") || !gTown.on) return;  // the lines are London's
    const std::string path = Town::folder() + "/voices.sounds";
    if (FILE *f = fopen(path.c_str(), "rb")) {
      uint8_t b[65536];
      for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) raw.insert(raw.end(), b, b + n);
      fclose(f);
    }
    uint32_t h[4] = {};
    if (raw.size() > 16) memcpy(h, raw.data(), 16);
    size_t at = 16 + h[2] * (size_t)36;
    if (memcmp(h, "GRDV", 4) || h[1] != 1 || h[2] > 255 || at > raw.size()) {
      fprintf(stderr, "%s cannot be read, nobody speaks\n", path.c_str());
      return;
    }
    for (uint32_t i = 0; i < h[2]; i++) {
      const uint8_t *p = &raw[16 + i * 36];
      Who w;
      w.fem = p[16], memcpy(w.age, p + 20, 8), memcpy(w.skin, p + 28, 8);
      who.push_back(w);
    }
    for (uint32_t i = 0; i < h[3] && at + 12 <= raw.size(); i++) {
      Clip c;
      c.who = raw[at], c.kind = raw[at + 1], memcpy(&c.hash, &raw[at + 4], 4), memcpy(&c.n, &raw[at + 8], 4), c.at = at + 12;
      if (c.who >= who.size() || c.n > (uint32_t)LONGEST || (at = c.at + (c.n + 1) / 2) > raw.size()) break;
      by[(uint64_t)c.who << 32 | c.hash] = (int)clip.size();
      clip.push_back(c);
    }
    for (auto &s : slot) s.assign(LONGEST, 0.f);
  }
  bool on() const { return !clip.empty(); }
  int find(int w, const char *line) const {
    const auto q = by.find((uint64_t)w << 32 | hash(line));
    return q == by.end() ? -1 : q->second;
  }
  float secs(int c) const { return clip[c].n / (float)RATE; }
  void decode(const Clip &c, float *o) const {  // IMA ADPCM, as adpcm() in tools/voice_bake.py
    static const int16_t step[89] = {7,    8,    9,    10,   11,   12,   13,   14,   16,   17,   19,   21,    23,    25,    28,    31,    34,    37,    41,    45,    50,    55,   60,   66,   73,   80,   88,   97,   107,  118,
                                     130,  143,  157,  173,  190,  209,  230,  253,  279,  307,  337,  371,   408,   449,   494,   544,   598,   658,   724,   796,   876,   963,  1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066,
                                     2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484,  7132,  7845,  8630,  9493,  10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
    static const int8_t move[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
    int last = 0, ix = 0;
    for (uint32_t i = 0; i < c.n; i++) {
      const int q = raw[c.at + i / 2] >> (i & 1 ? 4 : 0) & 15, s = step[ix];
      const int d = (s >> 3) + (q & 4 ? s : 0) + (q & 2 ? s >> 1 : 0) + (q & 1 ? s >> 2 : 0);
      last = std::max(-32768, std::min(32767, q & 8 ? last - d : last + d));
      ix = std::max(0, std::min(88, ix + move[q & 7]));
      o[i] = last / 32768.f;
    }
  }
  int load(int c) {  // main thread only. The slot it lies in
    const int s = next = (next + 1) % SLOTS;
    decode(clip[c], slot[s].data());
    len[s] = (int)clip[c].n;
    return s;
  }
  std::vector<float> wave(int c) const {  // at 44.1 kHz
    std::vector<float> x(clip[c].n), w(clip[c].n * 2);
    decode(clip[c], x.data());
    for (size_t i = 0; i < w.size(); i++) w[i] = i & 1 ? .5f * (x[i / 2] + x[std::min(i / 2 + 1, x.size() - 1)]) : x[i / 2];
    return w;
  }
  std::vector<std::vector<float>> bank(Kind k, int each) const {  // each: how many of men, then as many of women
    std::vector<std::vector<float>> o;
    for (bool fem : {false, true}) {
      std::vector<int> all;
      for (size_t i = 0; i < clip.size(); i++)
        if (clip[i].kind == k && who[clip[i].who].fem == fem) all.push_back((int)i);
      for (int i = 0; i < each && !all.empty(); i++) o.push_back(wave(all[i % all.size()]));
    }
    return o;
  }
  // Which of them suits somebody. key: the same for the same person, so he keeps his voice.
  int pick(bool fem, float age, float skin, uint32_t key) const {
    int best = -1;
    float least = 1e9f;
    for (size_t i = 0; i < who.size(); i++) {
      const Who &w = who[i];
      const auto off = [](float x, const float *r) { return std::max({0.f, r[0] - x, x - r[1]}); };
      const float bad = (w.fem != fem) * 100 + 4 * off(age, w.age) + 3 * off(skin, w.skin) + .4f * ((key * 2654435761u + (uint32_t)i * 40503u) * 2246822519u >> 16) / 65536.f;
      if (bad < least) least = bad, best = (int)i;
    }
    return best;
  }
};
static Voices &voices_() {
  static Voices v;  // the first who asks reads the file
  return v;
}
