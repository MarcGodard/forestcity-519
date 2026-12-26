// The microphone on a Mac: AudioQueue hands over what the game asks for, AVFoundation (opened as the game runs, so that nothing more has to be linked) says
// whether the player allows it. The question the system asks shows NSMicrophoneUsageDescription; without that line in the bundle macOS would end the program.
enum { MIC_ASKING, MIC_ON, MIC_REFUSED, MIC_NONE };
struct PlatMic {
  struct Shared {
    std::atomic<bool> stop{false}, done{false};
    std::atomic<int> state{MIC_ASKING};
    void (*take)(void *, const float *, int) = nullptr;
    void *self = nullptr;
  };
  std::shared_ptr<Shared> s = std::make_shared<Shared>();
};
// 0 not asked yet, 1 may not, 2 refused, 3 allowed
static long micAllowed(bool ask) {
  static void *lib = dlopen("/System/Library/Frameworks/AVFoundation.framework/AVFoundation", RTLD_NOW);
  const id c = lib ? (id)objc_getClass("AVCaptureDevice") : nullptr;
  if (!c || !class_getClassMethod((Class)c, sel_registerName("authorizationStatusForMediaType:"))) return 3;  // so old that nobody is asked
  const CFStringRef sound = CFSTR("soun");
  const long now = ((long (*)(id, SEL, CFStringRef))objc_msgSend)(c, sel_registerName("authorizationStatusForMediaType:"), sound);
  if (ask && !now) ((void (*)(id, SEL, CFStringRef, void (^)(signed char)))objc_msgSend)(c, sel_registerName("requestAccessForMediaType:completionHandler:"), sound, ^(signed char){});
  return now;
}
static void micCame(void *p, AudioQueueRef q, AudioQueueBufferRef b, const AudioTimeStamp *, UInt32, const AudioStreamPacketDescription *) {
  PlatMic::Shared &s = *(PlatMic::Shared *)p;
  if (s.stop) return;
  s.take(s.self, (const float *)b->mAudioData, (int)(b->mAudioDataByteSize / 4));
  AudioQueueEnqueueBuffer(q, b, 0, nullptr);
}
static PlatMic *platMicOpen(int rate, void (*take)(void *, const float *, int), void *self) {
  PlatMic *m = new PlatMic;
  m->s->take = take, m->s->self = self;
  std::thread([s = m->s, rate] {
    const auto rest = [&](int tenths) {
      for (int i = 0; i < tenths && !s->stop; i++) usleep(100000);
    };
    for (bool asked = false; !s->stop; asked = true) {
      const long may = micAllowed(!asked);
      if (may != 3) {
        s->state = may ? MIC_REFUSED : MIC_ASKING;
        rest(3);
        continue;
      }
      AudioStreamBasicDescription f = {(double)rate, kAudioFormatLinearPCM, (UInt32)kAudioFormatFlagsNativeFloatPacked, 4, 1, 4, 1, 32, 0};
      AudioQueueRef q = nullptr;
      if (AudioQueueNewInput(&f, micCame, s.get(), nullptr, nullptr, 0, &q)) q = nullptr;
      for (int i = 0; q && i < 6; i++) {
        AudioQueueBufferRef b;
        if (!AudioQueueAllocateBuffer(q, 480 * 4, &b)) AudioQueueEnqueueBuffer(q, b, 0, nullptr);
      }
      const bool runs = q && !AudioQueueStart(q, nullptr);
      s->state = runs ? MIC_ON : MIC_NONE;
      if (runs)
        for (int still = 0; still < 50 && !s->stop; usleep(20000)) {  // it says "not running" for a moment at the start as well; for a second: the device is gone
          UInt32 on = 0, n = sizeof on;
          still = !AudioQueueGetProperty(q, kAudioQueueProperty_IsRunning, &on, &n) && on ? 0 : still + 1;
        }
      if (q) AudioQueueDispose(q, true);  // waits for the last call of micCame
      if (!s->stop) s->state = MIC_NONE, rest(30);
    }
    s->done = true;
  }).detach();
  return m;
}
static int platMicState(PlatMic *m) { return m ? (int)m->s->state : (int)MIC_NONE; }
static void platMicClose(PlatMic *m) {
  if (!m) return;
  m->s->stop = true;
  for (int i = 0; i < 60 && !m->s->done; i++) usleep(5000);
  delete m;
}
