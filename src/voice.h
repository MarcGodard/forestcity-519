// ============================================================================
//  26d. VOICE
//      Players near each other speak while they hold a key. Off until he turns
//      it on under MULTIPLAYER, and only then, and only in a shared world, is
//      the microphone open; a mark beside the map shows it. What he says while
//      the key is down goes as Opus over the line of net.h, 40 ms at a time.
//      What the others say is mixed in last, on the way to the loudspeaker
//      (Audio::over): clips and replays make their own sound out of the diary,
//      so no voice can get into one. Nothing is kept anywhere. The server
//      (its src/voice.js) decides who hears whom.
//
//        microphone thread   said(): levels, packs, sends
//        thread of the line  came(): puts what arrives into a queue
//        sound thread        mix(): unpacks, evens out gaps, side, walls, phone
//        game                step(), hear(), draw()
// ============================================================================
#ifndef GAME_TEST
#include "../vendor/opus/include/opus.h"
#endif
#ifdef __APPLE__
#include "mic_mac.h"
#endif

// The codec behind few words, so that another could take its place.
struct Speech {
  static const int RATE = 48000, LONG = 1920, MOST = 250;  // 40 ms; bytes of one frame, as in the server's src/protocol.js
#ifdef GAME_TEST  // small programs around the game are built without the library
  bool packs() { return false; }
  bool opens() { return false; }
  void fresh() {}
  int pack(const float *, uint8_t *) { return 0; }
  bool open(const uint8_t *, int, float *) { return false; }
#else
  OpusEncoder *in = nullptr;
  OpusDecoder *out = nullptr;
  bool packs() {
    int bad = 0;
    if (in || !(in = opus_encoder_create(RATE, 1, OPUS_APPLICATION_VOIP, &bad)) || bad) return in && !bad;
    opus_encoder_ctl(in, OPUS_SET_BITRATE(24000));
    opus_encoder_ctl(in, OPUS_SET_MAX_BANDWIDTH(OPUS_BANDWIDTH_WIDEBAND));
    opus_encoder_ctl(in, OPUS_SET_SIGNAL(OPUS_SIGNAL_VOICE));
    opus_encoder_ctl(in, OPUS_SET_COMPLEXITY(5));
    return true;
  }
  bool opens() {
    int bad = 0;
    return out || ((out = opus_decoder_create(RATE, 1, &bad)) && !bad);
  }
  void fresh() {
    if (in) opus_encoder_ctl(in, OPUS_RESET_STATE);
    if (out) opus_decoder_ctl(out, OPUS_RESET_STATE);
  }
  int pack(const float *x, uint8_t *o) { return opus_encode_float(in, x, LONG, o, MOST); }
  // n 0: a frame that is missing, guessed from those before. Written by somebody else's program: only what has the right length, and no louder than full.
  bool open(const uint8_t *b, int n, float *o) {
    if (n && opus_packet_get_nb_samples(b, n, RATE) != LONG) return false;
    if (opus_decode_float(out, n ? b : nullptr, n, o, LONG, 0) != LONG) return false;
    for (int i = 0; i < LONG; i++) o[i] = o[i] == o[i] ? clampf(o[i], -1, 1) : 0;
    return true;
  }
#endif
};

struct Voices {
  enum Mode { OFF, PALS, ALL, MODES };  // nobody, contacts near by, everybody near by who wants that too
  enum How { NEAR, HOWS, LAST = 128 };
  static constexpr float REACH = 70;  // metres, as the server has them
  int mode = OFF;
  bool there = false;  // this server carries voice

  // ---- the microphone's thread ----
  std::atomic<int> want{-1};  // how he speaks at this moment, -1: not
  std::atomic<bool> line{false};
  std::atomic<float> loud{0};  // of what he says, for the mark
  Speech his;
  struct {
    float x[Speech::LONG];
    int n = 0, how = -1, left = 0;
    uint8_t no = 0;
    float dc = 0, gain = 3;
  } say;
  static void take(void *self, const float *x, int n) { ((Voices *)self)->said(x, n); }
  void said(const float *x, int n) {
    for (int i = 0; i < n; i++) {
      const int w = want;
      if (say.how < 0) {  // the key is up: what comes is dropped here and has been nowhere
        if (w < 0) return void(loud = 0);
        say.how = w, say.n = 0, say.left = 3;
        his.fresh();
      }
      say.dc += (x[i] - say.dc) * .012f;  // nothing below 90 Hz
      say.x[say.n++] = x[i] == x[i] ? x[i] - say.dc : 0;
      if (say.n == Speech::LONG) frame(w);
    }
  }
  // Microphones differ by 30 dB: quietly brought to one level, and not while he only breathes.
  void frame(int w) {
    double e = 0;
    for (float v : say.x) e += v * v;
    const float r = sqrtf((float)(e / Speech::LONG)), to = r > .002f ? clampf(.11f / r, .3f, 10) : say.gain, g0 = say.gain;
    say.gain += (to - say.gain) * (to < say.gain ? .5f : .06f);
    for (int i = 0; i < Speech::LONG; i++) say.x[i] = tanhf(say.x[i] * lerp(g0, say.gain, i / (float)Speech::LONG));
    loud = std::min(1.f, r * say.gain * 5);
    const bool last = w != say.how && --say.left <= 0;  // a tenth of a second more, or the end of the word is missing
    uint8_t b[Speech::MOST];
    const int k = his.pack(say.x, b);
    say.n = 0;
    if (k > 0 && line) {
      std::string s;
      s += (char)4, s += (char)(say.how | (last ? LAST : 0)), s += (char)say.no++;
      s.append((const char *)b, k);
      sent += net.wire.send(false, std::move(s));
    }
    if (last) say.how = -1, loud = 0;
  }

  // ---- from the line's thread to that of the sound ----
  struct Packet {
    int how, no, n, id;
    uint8_t b[Speech::MOST];
  };
  static const int QN = 128;
  std::vector<Packet> ring = std::vector<Packet>(QN);
  std::atomic<uint32_t> head{0}, tail{0};
  bool came(const std::string &s) {  // true: it was a voice, and nobody else needs to see it
    if (s.empty() || s[0] != 5) return false;
    const int n = (int)s.size() - 5;
    const uint32_t h = head.load(std::memory_order_relaxed);
    if (n < 1 || n > Speech::MOST || !ready || !line || h - tail.load(std::memory_order_acquire) >= QN) return true;
    Packet &p = ring[h % QN];
    p.how = (uint8_t)s[1], p.no = (uint8_t)s[2], p.id = (uint8_t)s[3] | (uint8_t)s[4] << 8, p.n = n;
    memcpy(p.b, s.data() + 5, n);
    head.store(h + 1, std::memory_order_release);
    return true;
  }

  // ---- the sound thread ----
  // Where everybody is, from the game. Three copies as with Post.
  struct Place {
    int id = -1;
    float gain = 0, pan = 0, dull = 0;
  };
  struct Places {
    Place at[40];
    int n = 0;
  } put[3];
  std::atomic<int> mid{1};
  int back = 0, front_ = 2;
  static const int MANY = 8;
  struct Speaker {
    int key = -1;  // how << 16 | id
    Speech codec;
    Packet q[14];
    int n = 0, no = 0, lost = 0, deep = 2;  // no: the number that comes next; deep: how many frames he waits for before he plays, more on a line that stalls
    bool waits = true, ends = false;
    float buf[Speech::LONG + 3], age = 0, still = 0, calm = 0, g = 0, pan = 0, dull = 0, lp[2] = {}, rms = 0;
    double pos = 1;
  } who[MANY];
  std::atomic<bool> ready{false};
  std::atomic<int> heard[MANY];  // whose voice sounds at this moment, -1 nobody
  float duck = 1, spare[2][Speech::LONG];
  // For tests.
  std::atomic<long> sent{0}, got{0}, played{0}, guessed{0}, late{0}, skipped{0}, dry{0};
  double took = 0, most = 0;
  long calls = 0;

  void start() {  // on the game's thread, before anybody can speak
    if (ready) return;
    for (auto &h : heard) h = -1;
    bool all = his.packs();
    for (Speaker &s : who) all &= s.codec.opens();
    ready = all;
  }
  void sort(const Packet &p) {
    const int key = (p.how & ~LAST) << 16 | p.id;
    Speaker *s = nullptr;
    for (Speaker &q : who)
      if (q.key == key) s = &q;
    if (!s)
      for (Speaker &q : who)
        if (q.key < 0) s = &q;
    if (!s) return;
    got++;
    if (s->key < 0) s->key = key, s->n = 0, s->waits = true, s->deep = 2, s->rms = s->g = 0;
    if (s->waits && !s->n) {
      if (s->still > .3f) s->codec.fresh();
      s->ends = false, s->age = 0;
      if (s->still > .3f || s->lost == 0) s->no = p.no;
    }
    s->still = 0;
    if ((int8_t)(p.no - s->no) < 0) return void(late++);
    int i = s->n;
    while (i > 0 && (int8_t)(p.no - s->q[i - 1].no) < 0) i--;
    if (s->n == 14) {  // seconds at once, after a long stall: the oldest go
      if (!i) return void(late++);
      for (int k = 1; k < s->n; k++) s->q[k - 1] = s->q[k];
      s->n--, i--, skipped++;
      s->no = s->q[0].no;
    }
    for (int k = s->n; k > i; k--) s->q[k] = s->q[k - 1];
    s->q[i] = p, s->n++;
  }
  static void unpack(Speaker &s, float *o) {
    if (!s.codec.open(s.q[0].b, s.q[0].n, o)) std::fill(o, o + Speech::LONG, 0.f);
    s.no = (uint8_t)(s.q[0].no + 1), s.ends = s.q[0].how & LAST;
    for (int k = 1; k < s.n; k++) s.q[k - 1] = s.q[k];
    s.n--;
  }
  // The next 40 ms of a speaker behind buf[3]. False: nothing to say now.
  bool next(Speaker &s) {
    float *o = s.buf + 3;
    if (s.waits) {
      if (!s.n || (s.n < s.deep && s.age < s.deep * .04f && !(s.q[s.n - 1].how & LAST))) return false;
      s.waits = false, s.lost = 0;
      s.no = s.q[0].no;
      memset(s.buf, 0, 3 * sizeof(float));
      unpack(s, o), played++;
      for (int i = 0; i < 96; i++) o[i] *= i / 96.f;
      return true;
    }
    if (s.ends) return s.waits = true, s.lost = 0, false;
    // Behind after a stall: leave some out rather than speak late for good, first where he takes a breath.
    int over = s.n > s.deep + 5 ? 3 : s.n > s.deep + 2 || (s.n > s.deep && s.rms < .012f) ? 1 : 0;
    const bool cut = over > 0;
    if (cut) unpack(s, spare[0]), skipped++;
    while (--over > 0 && s.n > 1) unpack(s, spare[1]), skipped++;
    if (s.n) {
      const int gap = (uint8_t)(s.q[0].no - s.no);
      if (gap && gap < 3) {
        s.codec.open(nullptr, 0, o) ? void() : std::fill(o, o + Speech::LONG, 0.f);
        s.no = (uint8_t)(s.no + 1), guessed++;
      } else
        unpack(s, o), played++;
      s.lost = 0;
      if ((s.calm += .04f) > 8 && s.deep > 2) s.deep--, s.calm = 0;
    } else if (s.lost < 2) {  // the line has stalled: two frames of guessing, then silence, and next time he waits a little longer
      s.codec.open(nullptr, 0, o) ? void() : std::fill(o, o + Speech::LONG, 0.f);
      if (++s.lost == 2)
        for (int i = 0; i < Speech::LONG; i++) o[i] *= 1 - i / (float)Speech::LONG;
      guessed++;
    } else {
      s.waits = true, s.calm = 0, s.deep = std::min(6, s.deep + 1), dry++;
      return false;
    }
    if (cut)
      for (int i = 0; i < 480; i++) o[i] = lerp(spare[0][i], o[i], i / 480.f);
    if (s.ends)
      for (int i = 0; i < 480; i++) o[Speech::LONG - 1 - i] *= i / 480.f;
    double e = 0;
    for (int i = 0; i < Speech::LONG; i++) e += o[i] * o[i];
    s.rms = sqrtf((float)(e / Speech::LONG));
    return true;
  }
  // After everything else, straight into what goes to the loudspeaker.
  void mix(float *L, float *R, int n) {
    if (!ready) return;
    const auto t0 = std::chrono::steady_clock::now();
    if (mid.load(std::memory_order_relaxed) & 4) front_ = mid.exchange(front_, std::memory_order_acq_rel) & 3;
    const Places &pl = put[front_];
    uint32_t t = tail.load(std::memory_order_relaxed);
    for (const uint32_t h = head.load(std::memory_order_acquire); t != h; t++)
      if (line) sort(ring[t % QN]);
    tail.store(t, std::memory_order_release);
    if (!line)
      for (Speaker &s : who) s.key = -1, s.n = 0, s.waits = true;
    for (int i = 0; i < n; i += 64) some(pl, L + i, R + i, std::min(64, n - i));
    for (int i = 0; i < MANY; i++) heard[i] = who[i].key >= 0 && !who[i].waits ? who[i].key : -1;
    const double d = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    took += d, most = std::max(most, d), calls++;
  }
  void some(const Places &pl, float *L, float *R, int n) {
    const float dt = n / Mixer::SR;
    float v[2][64] = {}, act = 0;
    for (Speaker &s : who) {
      if (s.key < 0) continue;
      if (s.n) s.age += dt;
      if (s.waits && !s.n && (s.still += dt) > 1.5f) {  // his place is free
        s.key = -1;
        continue;
      }
      float x[64];
      bool any = false;
      for (int i = 0; i < n; i++) {
        if ((int)s.pos + 2 >= Speech::LONG + 3 || s.waits) {
          if (!s.waits) s.pos -= Speech::LONG, memcpy(s.buf, s.buf + Speech::LONG, 3 * sizeof(float));
          if (!next(s)) {
            s.pos = 1;
            std::fill(x + i, x + n, 0.f);
            break;
          }
        }
        const int k = (int)s.pos;
        const float f = (float)(s.pos - k), *b = s.buf + k, c = (b[1] - b[-1]) * .5f, d = b[-1] - 2.5f * b[0] + 2 * b[1] - .5f * b[2], e = (b[2] - b[-1]) * .5f + 1.5f * (b[0] - b[1]);
        x[i] = ((e * f + d) * f + c) * f + b[0];
        s.pos += Speech::RATE / Mixer::SR;
        any = true;
      }
      if (any) play(s, pl, x, n, v, act);
    }
    const float to = (want >= 0 ? .4f : 1.f) * (1 - .4f * std::min(1.f, act)), d0 = duck;  // the street steps back for a voice, and further while he speaks: or his microphone hears it all
    duck += (to - duck) * (1 - expf(-(to < duck ? 14 : 3) * dt));
    for (int i = 0; i < n; i++) {
      const float g = lerp(d0, duck, (i + 1) / (float)n);
      for (int k = 0; k < 2; k++) {
        float &o = (k ? R : L)[i];
        o = o * g + v[k][i] * (want >= 0 ? .6f : 1.f);
        if (const float a = fabsf(o); a > .7f) o = (o < 0 ? -1.f : 1.f) * (.7f + .19f * tanhf((a - .7f) / .19f));  // the ceiling of Mixer::chunk
      }
    }
  }
  void play(Speaker &s, const Places &pl, float *x, int n, float (*v)[64], float &act) {
    const Place *p = nullptr;
    for (int i = 0; i < pl.n; i++)
      if (pl.at[i].id == (s.key & 0xffff)) p = &pl.at[i];
    const float g1 = p ? p->gain * 1.5f * std::min(1.f, .16f / std::max(.01f, s.rms)) : 0, g0 = s.g, p0 = s.pan, k = 1 - expf(-18 * n / Mixer::SR);  // one who shouts into his microphone is no louder than the rest
    s.g += (g1 - s.g) * k;
    if (p) s.pan += (p->pan - s.pan) * k, s.dull += (p->dull - s.dull) * k;
    const float a = 1 - expf(-TAU * 9000 * powf(.07f, s.dull) / Mixer::SR);  // 9 kHz in the open, 630 Hz behind a wall
    for (int i = 0; i < n; i++) {
      s.lp[0] += (x[i] - s.lp[0]) * a, s.lp[1] += (s.lp[0] - s.lp[1]) * a;
      const float u = (i + 1) / (float)n, y = s.lp[1] * lerp(g0, s.g, u), q = lerp(p0, s.pan, u);
      v[0][i] += y * (q > 0 ? 1 - .75f * q : 1), v[1][i] += y * (q < 0 ? 1 + .75f * q : 1);
    }
    act += s.g * s.rms * 9;
  }

  // ---- the game ----
  PlatMic *mic = nullptr;
  std::string told;  // what the server knows of his wishes
  static bool tried() { return getenv("GRIDLOCK_SHOTS"); }  // a film run never opens a real microphone: see VoiceTest in linux/play.inc
  static inline PlatMic *(*micOpen)(int, void (*)(void *, const float *, int), void *) = nullptr;
  bool on() const { return mode != OFF && there && ready && net.on(); }
  int state() const { return !mic ? (int)MIC_NONE : tried() ? (int)MIC_ON : platMicState(mic); }
  void shut() {
    if (mic && !tried()) platMicClose(mic);
    mic = nullptr, say.how = -1, loud = 0;
  }
  void stop() { line = false, want = -1, shut(); }
  bool hear(const Js &m) {
    if (m["t"].s == "welcome") there = m["voice"].n, told.clear();
    return false;
  }
  void press(bool down) { want = down && on() ? (int)NEAR : -1; }
  void frame() {  // every picture, also in the menu
    if (mode != OFF) start();
    const bool up = on();
    line = up;
    if (!up) want = -1;
    if (up && !mic) mic = tried() ? micOpen ? micOpen(Speech::RATE, take, this) : nullptr : platMicOpen(Speech::RATE, take, this);
    if (!up && mic) shut();
    if (there && (net.phase == Net::LOBBY || net.phase == Net::IN))
      if (const std::string s = fmt("{\"t\":\"voice\",\"on\":%d,\"all\":%d}", mode != OFF, mode == ALL); s != told) told = s, net.say(s);
  }
  void turn() { mode = (mode + 1) % MODES; }

  static bool closed(int kind, unsigned broken, float door) {  // sitting in it, with nothing open or broken
    if (kind < 0 || VEH[kind].cls != VC_CAR) return false;
    for (int g : {VP_GLASS_F, VP_GLASS_R, VP_GLASS_L, VP_GLASS_RT, VP_DOOR_FL, VP_DOOR_FR})
      if (broken >> g & 1) return false;
    return fabsf(door) < .1f;
  }
  // How a voice carries: full up to two metres, a tenth at thirty, gone at seventy.
  static float carry(float d) { return powf(1 + std::max(0.f, d - 2) / 6, -1.35f) * smooth(REACH, REACH - 16, d); }
  // Who is where, for the ear: from his head, not from the camera, but left and right as he sees them.
  void hear(const Snap &s) {
    if (!line) return;
    Places &o = put[back];
    o.n = 0;
    const bool rides = riding.on && riding.bus() && riding.bus()->to(), in = hero.riding() && hero.veh >= 0;
    const int bus = rides ? riding.bus()->to()->trip & 4095 : -1;
    const bool shut = rides || (in && closed(cars.v[hero.veh].kind, cars.v[hero.veh].broken, cars.v[hero.veh].door));
    const vec3 me = s.pos + vec3{0, in || rides ? 1.1f : 1.55f, 0};
    for (auto &q : net.guest) {
      const Net::Guest &g = q.second;
      if (!g.here || o.n == 40) continue;
      const Net::Pose &w = g.now;
      const vec3 at = w.inside ? w.carP + vec3{0, 1.1f, 0} : w.sk.j[J_HEAD];
      const float d = len(at - me);
      if (d > REACH + 5) continue;
      Place &p = o.at[o.n++];
      p.id = q.first;
      const int line_ = Net::lineOf(w);
      if ((bus >= 0 && line_ == bus) || (in && w.inside && d < 1.6f)) {  // the same vehicle: nothing between them, and no street
        p.gain = std::max(.75f, carry(d)), p.pan = ears.pan(at) * .5f, p.dull = 0;
        continue;
      }
      const vec3 dir = (at - me) / std::max(.1f, d);
      const bool wall = d > 1.5f && W.ray(me, dir, d - .4f) < d - .5f;
      const float a = wall ? .8f : 0, b = shut ? .45f : 0, c = line_ >= 0 || (w.inside && closed(w.veh.kind, w.veh.broken, w.veh.door)) ? .45f : 0;
      p.gain = carry(d) * (wall ? .35f : 1) * (b > 0 ? .55f : 1) * (c > 0 ? .55f : 1), p.pan = ears.pan(at), p.dull = 1 - (1 - a) * (1 - b) * (1 - c);
    }
    back = mid.exchange(back | 4, std::memory_order_acq_rel) & 3;
  }
  bool speaks(int id) const {
    if (line)
      for (auto &h : heard)
        if (h == id) return true;  // near by: how is 0
    return false;
  }

  // ---- how it looks ----
  const char *trouble() const {
    const int s = state();
    if (!on() || s == MIC_ON) return nullptr;
    return s == MIC_ASKING ? "Waiting for the microphone. The system may be asking you about it." : s == MIC_REFUSED ? "The system does not let the game have the microphone. You still hear the others." : "No microphone found. You still hear the others.";
  }
  std::string brief() const {
    if (mode == OFF) return "OFF: you hear nobody and nobody hears you";
    if (net.on() && !there) return "ON, but this server has no voice yet";
    return mode == ALL ? "ON: everybody near by who wants that too" : "ON: your contacts near by";
  }
  // A microphone with three waves, or crossed out.
  static void sign(float x, float y, float s, vec4 c, float wave, bool crossed) {
    ink.box(x - s * .19f, y - s * .5f, s * .38f, s * .62f, s * .19f, c);
    ink.arc(x, y - s * .08f, s * .34f, s * .09f, 0, PI, c);
    ink.box(x - s * .045f, y + s * .26f, s * .09f, s * .2f, 0, c), ink.box(x - s * .2f, y + s * .42f, s * .4f, s * .09f, s * .04f, c);
    if (crossed) ink.line({x - s * .42f, y + s * .45f}, {x + s * .42f, y - s * .5f}, s * .11f, Ink::C(0xff6a4a));
    for (int i = 0; i < 3; i++)
      if (wave > i * .3f + .05f)
        for (int k = 0; k < 2; k++) ink.arc(x, y - s * .15f, s * (.55f + .2f * i), s * .08f, k ? PI - .6f : -.6f, k ? PI + .6f : .6f, c);
  }
  void draw(bool help) {  // beside the map in the corner, as long as the microphone is open
    if (!on() || help) return;
    const bool speaks_ = want >= 0, bad = state() != MIC_ON;
    const float x = 232, y = ink.H - 44;
    ink.disc(x, y, 17, Ink::C(speaks_ && !bad ? 0xc8402a : Ink::NIGHT, .82f));
    sign(x, y, 21, Ink::C(Ink::PAPER, bad ? .5f : 1), 0, bad);
    float q = x + 28;
    if (speaks_) {
      const std::string s = bad ? "No microphone" : "You speak";
      ink.text(FN_CAPS, 16, q, y, Ink::C(bad ? 0xff8a6a : Ink::PAPER), s, -1, Hud::ol(2));
      if (!bad)
        for (int i = 0; i < 5; i++) ink.box(q + ink.width(FN_CAPS, 16, s) + 10 + 7 * i, y - 6, 5, 12, 1, Ink::C(loud > i * .2f + .04f ? 0x7af08a : 0x55524a));
    } else {
      q += ink.key(q, y, "~", 12) + 7;
      ink.text(FN_BODY, 15, q, y, Ink::C(Ink::DUST), "Speak", -1, Hud::ol(1.6f));
    }
    int n = 0;
    for (auto &h : heard)
      if (const int k = h; k >= 0 && n < 4)
        if (const auto g = net.guest.find(k & 0xffff); g != net.guest.end()) ink.text(FN_BODY, 16, x - 14, y - 34 - 21 * n++, Ink::C(0x7af08a), g->second.name + " speaks", -1, Hud::ol(2));
    hud.take(x - 18, y - 24 - 21 * n, 190, 44 + 21 * n);
  }
};
static Voices voices;
bool Net::phone(const Js &m) { return voices.hear(m) || friends.hear(m); }
bool Net::voiced(int id) { return voices.speaks(id); }
static const bool gVoiceWired = [] {
  Audio::over = [](float *l, float *r, int n) { voices.mix(l, r, n); };
  net.wire.early = [](const std::string &s) { return voices.came(s); };
  return true;
}();
