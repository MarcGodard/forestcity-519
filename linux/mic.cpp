// The microphone through ALSA "default". Opened by its own thread: that can take its time, and the game must not wait for it.
#include "port.h"

#include <alsa/asoundlib.h>

#include <atomic>
#include <chrono>
#include <memory>
#include <thread>

struct PlatMic {
  struct Shared {
    std::atomic<bool> stop{false}, done{false};
    std::atomic<int> state{MIC_ASKING};
  };
  std::shared_ptr<Shared> s = std::make_shared<Shared>();
};
static snd_pcm_t *micOpen(int rate) {
  snd_pcm_t *p = nullptr;
  if (snd_pcm_open(&p, "default", SND_PCM_STREAM_CAPTURE, SND_PCM_NONBLOCK) < 0) return nullptr;
  if (snd_pcm_set_params(p, SND_PCM_FORMAT_FLOAT, SND_PCM_ACCESS_RW_INTERLEAVED, 1, (unsigned)rate, 1, 60000) < 0 || snd_pcm_start(p) < 0) return snd_pcm_close(p), nullptr;
  return p;
}
PlatMic *platMicOpen(int rate, void (*take)(void *, const float *, int), void *self) {
  PlatMic *m = new PlatMic;
  std::thread([s = m->s, rate, take, self] {
    float b[480];
    while (!s->stop) {
      snd_pcm_t *p = micOpen(rate);
      s->state = p ? MIC_ON : MIC_NONE;
      while (p && !s->stop) {
        const int w = snd_pcm_wait(p, 100);
        const snd_pcm_sframes_t k = w < 0 ? w : snd_pcm_readi(p, b, 480);
        if (k > 0 && !s->stop) take(self, b, (int)k);
        else if (k < 0 && k != -EAGAIN && (snd_pcm_recover(p, (int)k, 1) < 0 || snd_pcm_start(p) < 0)) break;  // pulled out
      }
      if (p) snd_pcm_close(p);
      for (int i = 0; i < 30 && !s->stop; i++) std::this_thread::sleep_for(std::chrono::milliseconds(100));  // none there: plugged in later it is found
    }
    s->done = true;
  }).detach();
  return m;
}
int platMicState(PlatMic *m) { return m ? (int)m->s->state : (int)MIC_NONE; }
void platMicClose(PlatMic *m) {
  if (!m) return;
  m->s->stop = true;
  for (int i = 0; i < 60 && !m->s->done; i++) std::this_thread::sleep_for(std::chrono::milliseconds(5));  // one that hangs in the system is left behind, and hands over nothing any more
  delete m;
}
