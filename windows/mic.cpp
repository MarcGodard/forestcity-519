// The microphone on Windows through WASAPI, shared mode, converted by Windows to what the game asks for.
#define _WIN32_WINNT 0x0A00
#define NOMINMAX
#include <windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <mmreg.h>

#include <atomic>
#include <chrono>
#include <memory>
#include <thread>
#include <vector>

enum { MIC_ASKING, MIC_ON, MIC_REFUSED, MIC_NONE };  // as in linux/port.h, whose names clash with windows.h
struct PlatMic {
  struct Shared {
    std::atomic<bool> stop{false}, done{false};
    std::atomic<int> state{MIC_ASKING};
  };
  std::shared_ptr<Shared> s = std::make_shared<Shared>();
};
template <class T>
struct Com {
  T *p = nullptr;
  ~Com() {
    if (p) p->Release();
  }
  T *operator->() { return p; }
};
// Until the end or until the device is gone. What to tell meanwhile: refused under Settings, Privacy, Microphone, or none there.
static int listen(PlatMic::Shared &s, int rate, void (*take)(void *, const float *, int), void *self) {
  Com<IMMDeviceEnumerator> all;
  Com<IMMDevice> dev;
  Com<IAudioClient> c;
  Com<IAudioCaptureClient> in;
  const auto why = [](HRESULT h) { return h == E_ACCESSDENIED ? MIC_REFUSED : MIC_NONE; };
  HRESULT h = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void **)&all.p);
  if (FAILED(h) || FAILED(h = all->GetDefaultAudioEndpoint(eCapture, eConsole, &dev.p)) || FAILED(h = dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void **)&c.p))) return why(h);
  WAVEFORMATEX f{WAVE_FORMAT_IEEE_FLOAT, 1, (DWORD)rate, (DWORD)rate * 4, 4, 32, 0};
  const DWORD how = 0x80000000 /* AUTOCONVERTPCM */ | 0x08000000 /* SRC_DEFAULT_QUALITY */;
  if (FAILED(h = c->Initialize(AUDCLNT_SHAREMODE_SHARED, how, 1000000, 0, &f, nullptr)) || FAILED(h = c->GetService(__uuidof(IAudioCaptureClient), (void **)&in.p)) || FAILED(h = c->Start())) return why(h);
  s.state = MIC_ON;
  std::vector<float> none;
  while (!s.stop) {
    UINT32 n = 0;
    if (FAILED(h = in->GetNextPacketSize(&n))) return why(h);
    if (!n) {
      Sleep(5);
      continue;
    }
    BYTE *b;
    DWORD flags = 0;
    if (FAILED(h = in->GetBuffer(&b, &n, &flags, nullptr, nullptr))) return why(h);
    if (flags & AUDCLNT_BUFFERFLAGS_SILENT) none.assign(n, 0.f);
    take(self, flags & AUDCLNT_BUFFERFLAGS_SILENT ? none.data() : (const float *)b, (int)n);
    in->ReleaseBuffer(n);
  }
  c->Stop();
  return MIC_NONE;
}
PlatMic *platMicOpen(int rate, void (*take)(void *, const float *, int), void *self) {
  PlatMic *m = new PlatMic;
  std::thread([s = m->s, rate, take, self] {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    while (!s->stop) {
      s->state = listen(*s, rate, take, self);
      for (int i = 0; i < 30 && !s->stop; i++) Sleep(100);  // allowed or plugged in later it is found
    }
    CoUninitialize();
    s->done = true;
  }).detach();
  return m;
}
int platMicState(PlatMic *m) { return m ? (int)m->s->state : (int)MIC_NONE; }
void platMicClose(PlatMic *m) {
  if (!m) return;
  m->s->stop = true;
  for (int i = 0; i < 60 && !m->s->done; i++) Sleep(5);
  delete m;
}
