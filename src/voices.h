#pragma once
// ============================================================================
//  8b. VOICES
//     cities/voices.sounds, made by tools/voice_bake.py: the lines of
//     street_talk.inc, spoken. Ten people; everybody in the street gets one of
//     them by looks and keeps it. Without the file, people are heard as before.
// ============================================================================
struct Voices {
  static constexpr int RATE = 22050, LONGEST = RATE * 8, SLOTS = 24;
  static constexpr float LEVEL = .13f; // loudest eighth of a second of every
                                       // clip as the ear weighs it, near enough
  enum Kind : uint8_t {
    LINE,
    SHOUT,
    SCREAM,
    CHAT
  }; // CHAT: small talk for any day of the year, also the murmur of a crowd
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
  std::unordered_map<uint64_t, int> by; // who and line
  std::vector<float>
      slot[SLOTS]; // what is being said: filled by the main thread, read by the
                   // audio thread, taken again long after it was heard
  int next = 0, len[SLOTS] = {};

  static uint32_t hash(const char *s);

  Voices() {
    if (getenv("GRIDLOCK_CALCULATED") || !gTown.on)
      return; // the lines are London's
    const std::string path = Town::folder() + "/voices.sounds";
    if (FILE *f = fopen(path.c_str(), "rb")) {
      uint8_t b[65536];
      for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;)
        raw.insert(raw.end(), b, b + n);
      fclose(f);
    }
    uint32_t h[4] = {};
    if (raw.size() > 16)
      memcpy(h, raw.data(), 16);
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
      c.who = raw[at], c.kind = raw[at + 1], memcpy(&c.hash, &raw[at + 4], 4),
      memcpy(&c.n, &raw[at + 8], 4), c.at = at + 12;
      if (c.who >= who.size() || c.n > (uint32_t)LONGEST ||
          (at = c.at + (c.n + 1) / 2) > raw.size())
        break;
      by[(uint64_t)c.who << 32 | c.hash] = (int)clip.size();
      clip.push_back(c);
    }
    for (auto &s : slot)
      s.assign(LONGEST, 0.f);
  }
  bool on() const;
  int find(int w, const char *line) const;

  float secs(int c) const;
  void decode(const Clip &c, float *o) const;

  int load(int c);

  std::vector<float> wave(int c) const;

  std::vector<std::vector<float>> bank(Kind k, int each) const;

  // Which of them suits somebody. key: the same for the same person, so he
  // keeps his voice.
  int pick(bool fem, float age, float skin, uint32_t key) const;
};
Voices &voices_();
