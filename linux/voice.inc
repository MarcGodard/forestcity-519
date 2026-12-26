// Voice without a microphone and without a loudspeaker, for the words "voices" and "ears" of play.inc. Only film runs get here.
// $GRIDLOCK_MIC, a WAV file with 48000 samples a second, one channel, 16 bits, is what he says: the sample that belongs to this moment of the clock all programs of this computer share,
// so what comes out in another game tells the whole delay. "ears" pulls the sound as a loudspeaker would and writes it to $GRIDLOCK_SAVES/ears.wav; the first sample's time is printed.
struct VoiceTest {
  static inline std::vector<int16_t> tape;
  static PlatMic *mic(int rate, void (*take)(void *, const float *, int), void *self) {
    static bool runs = false;
    FILE *f = getenv("GRIDLOCK_MIC") ? fopen(getenv("GRIDLOCK_MIC"), "rb") : nullptr;
    if (!f) return nullptr;
    fseek(f, 44, SEEK_SET);
    tape.resize(48000 * 60);
    tape.resize(fread(tape.data(), 2, tape.size(), f));
    fclose(f);
    if (tape.empty()) return nullptr;
    if (!runs) std::thread([=] {
      float b[480];
      for (long k = (long)(Net::real() * 100);; k++) {
        while (Net::real() * 100 < k + 1) usleep(500);  // ten milliseconds are handed over once they are past
        for (int i = 0; i < 480; i++) b[i] = tape[(size_t)((k * 480 + i) % (long)tape.size())] / 32768.f;
        if (voices.mic) take(self, b, 480);
      }
    }).detach();
    runs = true;
    return (PlatMic *)&tape;
  }
  static void log(float t) {
    const Voices::Places &o = voices.put[voices.mid & 3];
    fprintf(stderr, "voice t %.1f line %d mic %d speaks %d call %d crew %zu", t, (int)voices.line, voices.state(), (int)voices.want, voices.call.st, voices.crew.size());
    for (int i = 0; i < o.n; i++)
      if (const auto g = net.guest.find(o.at[i].id); g != net.guest.end()) fprintf(stderr, " | %s %.1f m gain %.3f pan %.2f dull %.2f heard %d", g->second.name.c_str(), len(g->second.now.p - hero.p), o.at[i].gain, o.at[i].pan, o.at[i].dull, voices.speaks(o.at[i].id));
    fprintf(stderr, "\n");
  }
  static void ears(float secs, bool all) {
    if (!snd.radio->live) snd.prepare();
    std::thread([=] {
      const int n = 441;
      std::vector<int16_t> o;
      float l[n], r[n];
      voices.took = voices.most = 0, voices.calls = 0;
      for (auto *q : {&voices.sent, &voices.got, &voices.played, &voices.guessed, &voices.late, &voices.skipped, &voices.dry}) *q = 0;
      const double t0 = Net::real();
      double own = 0;
      for (int k = 0; k < secs * 100; k++) {
        while (Net::real() < t0 + k * .01) usleep(500);
        std::fill(l, l + n, 0.f), std::fill(r, r + n, 0.f);
        const double a = Net::real();
        if (all) snd.Mixer::render(l, r, n);
        own += Net::real() - a;
        voices.mix(l, r, n);
        for (int i = 0; i < n; i++) o.push_back((int16_t)(l[i] * 32767)), o.push_back((int16_t)(r[i] * 32767));
      }
      const char *dir = getenv("GRIDLOCK_SAVES");
      if (FILE *f = dir ? fopen((std::string(dir) + "/ears.wav").c_str(), "wb") : nullptr) {
        const uint32_t by = (uint32_t)o.size() * 2, h[11] = {0x46464952, by + 36, 0x45564157, 0x20746d66, 16, 0x20001, 44100, 44100 * 4, 0x100004, 0x61746164, by};
        fwrite(h, 4, 11, f), fwrite(o.data(), 2, o.size(), f), fclose(f);
      }
      fprintf(stderr, "ears: from %.4f, sent %ld got %ld played %ld guessed %ld late %ld skipped %ld dry %ld; sound thread %.1f us of 10000 for voices, most %.0f, %.0f for all else\n", t0, (long)voices.sent, (long)voices.got, (long)voices.played, (long)voices.guessed,
              (long)voices.late, (long)voices.skipped, (long)voices.dry, voices.took / std::max(1L, voices.calls) * 1e6, voices.most * 1e6, own / (secs * 100) * 1e6);
    }).detach();
  }
};
static const bool gVoiceTest = (Voices::micOpen = VoiceTest::mic, true);
