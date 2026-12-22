// Sound out through ALSA "default", which PipeWire and PulseAudio both serve.
#include "port.h"

#include <alsa/asoundlib.h>

#include <algorithm>
#include <atomic>
#include <thread>
#include <vector>

struct PlatSound {
  snd_pcm_t *p = nullptr;
  std::atomic<bool> stop{false};
  std::thread t;
};
PlatSound *platSoundOpen(int rate, void (*fill)(void *, float *, float *, int), void *self) {
  PlatSound *s = new PlatSound;
  if (snd_pcm_open(&s->p, "default", SND_PCM_STREAM_PLAYBACK, 0) < 0 ||
      snd_pcm_set_params(s->p, SND_PCM_FORMAT_FLOAT, SND_PCM_ACCESS_RW_INTERLEAVED, 2, (unsigned)rate, 1, 40000) < 0) {
    fprintf(stderr, "no sound: ALSA default device unavailable\n");
    if (s->p) snd_pcm_close(s->p);
    delete s;
    return nullptr;
  }
  s->t = std::thread([=] {
    const int N = 512;
    std::vector<float> l(N), r(N), b(N * 2);
    while (!s->stop) {
      fill(self, l.data(), r.data(), N);
      for (int i = 0; i < N; i++) b[i * 2] = l[i], b[i * 2 + 1] = r[i];
      for (int at = 0; at < N && !s->stop;) {
        const snd_pcm_sframes_t k = snd_pcm_writei(s->p, &b[at * 2], N - at);
        if (k >= 0)
          at += (int)k;
        else if (snd_pcm_recover(s->p, (int)k, 1) < 0)
          std::this_thread::sleep_for(std::chrono::milliseconds(100));  // device gone: keep trying
      }
    }
  });
  return s;
}
void platSoundClose(PlatSound *s) {
  if (!s) return;
  s->stop = true;
  s->t.join();
  snd_pcm_close(s->p);
  delete s;
}
