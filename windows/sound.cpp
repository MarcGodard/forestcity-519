// Sound out on Windows through WASAPI, shared mode: Windows converts to what the device runs at. A device that goes away is replaced by the new default.
#define _WIN32_WINNT 0x0A00
#define NOMINMAX
#define INITGUID
#include <windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <mmreg.h>
#include <avrt.h>

#include <atomic>
#include <string>
#include <thread>
#include <vector>

struct PlatSound {
  std::atomic<bool> stop{false};
  std::thread t;
};
template <class T>
struct Com {
  T *p = nullptr;
  ~Com() {
    if (p) p->Release();
  }
  T *operator->() { return p; }
};
// Plays until the end or until the device is gone.
static void play(PlatSound *s, int rate, void (*fill)(void *, float *, float *, int), void *self, HANDLE ring) {
  Com<IMMDeviceEnumerator> all;
  Com<IMMDevice> dev;
  Com<IAudioClient> c;
  Com<IAudioRenderClient> out;
  if (FAILED(CoCreateInstance(CLSID_MMDeviceEnumerator, nullptr, CLSCTX_ALL, IID_IMMDeviceEnumerator, (void **)&all.p)) || FAILED(all->GetDefaultAudioEndpoint(eRender, eConsole, &dev.p)) ||
      FAILED(dev->Activate(IID_IAudioClient, CLSCTX_ALL, nullptr, (void **)&c.p)))
    return;
  LPWSTR id = nullptr;
  dev->GetId(&id);
  const std::wstring mine = id ? id : L"";
  CoTaskMemFree(id);
  WAVEFORMATEX f{WAVE_FORMAT_IEEE_FLOAT, 2, (DWORD)rate, (DWORD)rate * 8, 8, 32, 0};
  const DWORD how = AUDCLNT_STREAMFLAGS_EVENTCALLBACK | 0x80000000 /* AUTOCONVERTPCM */ | 0x08000000 /* SRC_DEFAULT_QUALITY */;
  UINT32 size = 0;
  if (FAILED(c->Initialize(AUDCLNT_SHAREMODE_SHARED, how, 400000, 0, &f, nullptr)) || FAILED(c->SetEventHandle(ring)) || FAILED(c->GetBufferSize(&size)) || FAILED(c->GetService(IID_IAudioRenderClient, (void **)&out.p)) ||
      FAILED(c->Start()))
    return;
  std::vector<float> l(size), r(size);
  for (int n = 0; !s->stop; n++) {
    WaitForSingleObject(ring, 200);
    UINT32 busy = 0;
    if (FAILED(c->GetCurrentPadding(&busy))) return;
    if (const UINT32 k = size - busy) {
      BYTE *b;
      if (FAILED(out->GetBuffer(k, &b))) return;
      fill(self, l.data(), r.data(), (int)k);
      for (UINT32 i = 0; i < k; i++) ((float *)b)[i * 2] = l[i], ((float *)b)[i * 2 + 1] = r[i];
      out->ReleaseBuffer(k, 0);
    }
    if (n % 100 == 99) {  // headphones plugged in: follow
      Com<IMMDevice> now;
      LPWSTR w = nullptr;
      if (SUCCEEDED(all->GetDefaultAudioEndpoint(eRender, eConsole, &now.p)) && SUCCEEDED(now->GetId(&w)) && w && mine != w) return CoTaskMemFree(w);
      CoTaskMemFree(w);
    }
  }
  c->Stop();
}
PlatSound *platSoundOpen(int rate, void (*fill)(void *, float *, float *, int), void *self) {
  PlatSound *s = new PlatSound;
  s->t = std::thread([=] {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    DWORD task = 0;
    HANDLE pro = AvSetMmThreadCharacteristicsW(L"Games", &task), ring = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    while (!s->stop) {
      play(s, rate, fill, self, ring);
      for (int i = 0; i < 5 && !s->stop; i++) Sleep(100);
    }
    CloseHandle(ring);
    if (pro) AvRevertMmThreadCharacteristics(pro);
    CoUninitialize();
  });
  return s;
}
void platSoundClose(PlatSound *s) {
  if (!s) return;
  s->stop = true;
  s->t.join();
  delete s;
}
