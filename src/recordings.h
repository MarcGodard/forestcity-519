// ============================================================================
//  8a. RECORDINGS
//     cities/world.sounds, made by tools/sound_bake.py: real dogs, doors,
//     horns, thunder and feet in place of the calculated ones of audio.h.
//     Without the file, or for a sound not in it, the calculated one stays.
// ============================================================================
struct Recordings {
  struct Kind {
    int takes = 0;  // of one voice; the voices follow each other
    std::vector<std::vector<float>> w;
  };
  std::map<std::string, Kind> all;
  Recordings() {
    const std::string path = Town::folder() + "/world.sounds";
    std::vector<uint8_t> z;
    if (FILE *f = fopen(path.c_str(), "rb")) {
      uint8_t b[65536];
      for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) z.insert(z.end(), b, b + n);
      fclose(f);
    }
    uint32_t h[3] = {};
    if (z.size() > 12) memcpy(h, z.data(), 12);
    std::vector<uint8_t> b;
    if (!memcmp(h, "GRDS", 4) && h[1] == 1 && h[2] < 128u << 20) b = Town::inflate_(z.data() + 12, z.size() - 12, h[2]);
    if (b.empty()) {
      fprintf(stderr, "%s cannot be read, every sound is calculated\n", path.c_str());
      return;
    }
    for (size_t at = 0; at + 20 <= b.size();) {
      char name[17] = "";
      uint16_t n[2];
      memcpy(name, &b[at], 16), memcpy(n, &b[at + 16], 4), at += 20;
      Kind k;
      k.takes = n[1];
      for (int i = 0; i < n[0] * n[1]; i++) {
        uint32_t len = 0;
        if (at + 4 <= b.size()) memcpy(&len, &b[at], 4), at += 4;
        if (!len || len > (b.size() - at) / 2) return;
        std::vector<float> w(len);
        int16_t s = 0, d;
        for (uint32_t q = 0; q < len; q++, at += 2) memcpy(&d, &b[at], 2), s = (int16_t)(s + d), w[q] = s / 32768.f;
        k.w.push_back(std::move(w));
      }
      if (!k.w.empty()) all[name] = std::move(k);
    }
  }
  static Kind *of(int sfx) {  // each kind is asked for once and may be emptied
    static const std::map<int, const char *> names = {
        {SX_BARK, "BARK"}, {SX_CROW, "CROW"}, {SX_GULL, "GULL"}, {SX_GOOSE, "GOOSE"}, {SX_JAY, "JAY"}, {SX_ROBIN, "ROBIN"}, {SX_CHURCH, "CHURCH"},
        {SX_THUNDER, "THUNDER"}, {SX_GLASS, "GLASS"}, {SX_HORN, "HORN"}, {SX_DOOR, "DOOR"}, {SX_STEP, "STEP"}, {SX_STEP_SOFT, "STEP_SOFT"},
        {SX_STEP_WOOD, "STEP_WOOD"}, {SX_STEP_METAL, "STEP_METAL"}, {SX_STEP_WET, "STEP_WET"}, {SX_STEP_SNOW, "STEP_SNOW"}, {SX_STEP_GRAVEL, "STEP_GRAVEL"},
        {SX_STEP_LEAVES, "STEP_LEAVES"}, {SX_STEP_STAIR, "STEP_STAIR"}, {SX_JACKHAMMER, "JACKHAMMER"}, {SX_HAMMER, "HAMMER"}, {SX_AIRBRAKE, "AIRBRAKE"}, {SX_BUSDOOR, "BUSDOOR"}};
    const auto n = names.find(sfx);
    if (n == names.end()) return nullptr;
    static Recordings r;  // the first worker that asks reads it, the others wait
    const auto k = r.all.find(n->second);
    return k == r.all.end() ? nullptr : &k->second;
  }
};
