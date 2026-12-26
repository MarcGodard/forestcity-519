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
//      Calls go to a contact, by the phone of the game, and sound like one.
//      Radios are for a crew of up to eight whom one of them has let in: one
//      channel, six kilometres, bought once in a sports shop.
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
  enum How { NEAR, CALL, RADIO, LAST = 128 };  // 16 to 48 more on what comes by radio: how far it is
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
  std::vector<Packet> belt = std::vector<Packet>(QN);
  std::atomic<uint32_t> head{0}, tail{0};
  bool came(const std::string &s) {  // true: it was a voice, and nobody else needs to see it
    if (s.empty() || s[0] != 5) return false;
    const int n = (int)s.size() - 5;
    const uint32_t h = head.load(std::memory_order_relaxed);
    if (n < 1 || n > Speech::MOST || !ready || !line || h - tail.load(std::memory_order_acquire) >= QN) return true;
    Packet &p = belt[h % QN];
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
    int far = 0;       // by radio, 0 to 3
    Svf hi, lo;        // the narrow band of a phone or a radio
    float hiss = 0, crackle = 0;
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
    const int key = (p.how & 15) << 16 | p.id;
    Speaker *s = nullptr;
    for (Speaker &q : who)
      if (q.key == key) s = &q;
    if (!s)
      for (Speaker &q : who)
        if (q.key < 0) s = &q;
    if (!s) return;
    got++;
    if (s->key < 0) s->key = key, s->n = 0, s->waits = true, s->deep = 2, s->rms = s->g = s->hiss = 0, s->hi = s->lo = Svf();
    if (s->waits && !s->n) {
      if (s->still > .3f) s->codec.fresh();
      s->ends = false, s->age = 0;
      if (s->still > .3f || s->lost == 0) s->no = p.no;
    }
    s->still = 0, s->far = p.how >> 4 & 3;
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
      if (line) sort(belt[t % QN]);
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
      const int how = s.key >> 16;
      if (how == NEAR && any) play(s, pl, x, n, v, act);
      if (how == CALL && any) phone(s, x, n, v, act);
      if (how == RADIO && (any || s.hiss > .001f)) wireless(s, x, n, any, v, act);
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

  static float even(const Speaker &s) { return std::min(4.f, .13f / std::max(.02f, s.rms)); }
  void phone(Speaker &s, const float *x, int n, float (*v)[64], float &act) {
    s.hi.set(340, .8f), s.lo.set(3300, .8f);
    const float g = even(s);
    for (int i = 0; i < n; i++) {
      const float y = tanhf(s.lo.lp(s.hi.hp(x[i])) * g * 1.6f) * .75f;
      v[0][i] += y * .8f, v[1][i] += y;  // the phone is at his right ear
    }
    act += .8f;
  }
  // Pressed flat, some noise, more the farther it is, in the end with holes; and when the other one lets go a short rush of nothing.
  void wireless(Speaker &s, const float *x, int n, bool any, float (*v)[64], float &act) {
    static const float NOISE[4] = {.012f, .03f, .07f, .14f};
    s.hi.set(480, .9f), s.lo.set(2700, 1.1f);
    const float g = even(s), h0 = s.hiss, to = any ? NOISE[s.far] : 0;
    s.hiss = any ? to : std::max(0.f, s.hiss - n / Mixer::SR * .9f);
    for (int i = 0; i < n; i++) {
      if (s.far == 3 && any && (nz() + 1) * .5f < .00012f) s.crackle = 1;
      s.crackle *= .9994f;
      const float u = lerp(h0, s.hiss, (i + 1) / (float)n), y = any ? x[i] * g * 2.6f * (1 - .85f * std::min(1.f, s.crackle * 1.4f)) : 0;
      const float o = tanhf(s.lo.lp(s.hi.hp(y + nz() * (u * 2.2f + .3f * s.crackle * (any ? 1 : 0)))) * 1.3f) * .5f;
      v[0][i] += o, v[1][i] += o * .85f;
    }
    act += any ? .8f : 0;
  }
  Hiss nz{4711};

  // ---- calls and the crew: what the server says, and what he asks of it ----
  enum Line { NONE, CALLING, RINGS, OPEN };
  struct {
    int st = NONE;
    std::string ref;
    double at = 0, bell = 0;
  } call;
  struct Mate {
    int n = 0;
    std::string name;
    bool on = false, me = false, boss = false;
  };
  std::vector<Mate> crew;
  std::string wanted;  // the ref of who wants him in his crew
  double wantedAt = 0;
  float cardA = 0;
  static bool owns() { return gear.on(Gear::WALKIE); }  // with him, not at home
  bool tuned() const { return on() && crew.size() > 1 && owns(); }
  bool boss() const { return crew.empty() || crew[0].me; }
  static std::string nameOf(const std::string &ref) {
    const Friends::Card *c = friends.by(ref);
    return c ? c->name : "Somebody";
  }
  bool busy() const {  // one of the others has the channel
    for (auto &h : heard)
      if (h >= 0 && h >> 16 == RADIO) return true;
    return false;
  }
  void ring(const std::string &ref) {
    if (on() && call.st == NONE) Friends::tell("call", Friends::key(ref));
  }
  void answer(bool yes) {
    if (call.st == RINGS) Friends::tell("answer", yes ? "\"yes\":1" : "\"yes\":0");
  }
  void hangUp() {
    if (call.st == RINGS) answer(false);
    else if (call.st != NONE) Friends::tell("hangup", "\"v\":1");
  }
  void joins(bool yes) {
    if (!wanted.empty()) Friends::tell("crewyes", yes ? "\"yes\":1" : "\"yes\":0"), wanted.clear();
  }
  bool said(const Js &m) {
    const std::string &t = m["t"].s, &s = m["s"].s, ref = Friends::isRef(m["ref"].s) ? m["ref"].s : "";
    if (t == "call") {
      const std::string who = nameOf(ref);
      if (s == "over") {
        if (call.st == CALLING && m["why"].s == "none") friends.word(who + " does not answer.", false);
        else if (call.st == OPEN) friends.word("The call with " + who + " is over.", true);
        call.st = NONE;
        snd.play(SX_CLICK, .5f, 0, .7f);
      } else if (!ref.empty()) {
        call.st = s == "calling" ? CALLING : s == "rings" ? RINGS : OPEN, call.ref = ref, call.at = Net::real(), call.bell = 0;
        if (call.st == OPEN) snd.play(SX_CLICK, .6f, 0, 1.3f);
      }
    } else if (t == "missed")
      friends.word(nameOf(ref) + " has tried to call you." + (mode == OFF ? " Voice is off: MULTIPLAYER, VOICE." : ""), true);
    else if (t == "crew") {
      const size_t was = crew.size();
      crew.clear();
      for (auto &q : m["l"].kids)
        if (crew.size() < 8) crew.push_back({q.second["n"].i(0, 7), Net::plain(q.second["name"].s, 40), q.second["on"].n != 0, q.second["me"].n != 0, q.second["boss"].n != 0});
      if (crew.size() > was) friends.word(owns() ? "Your crew has a channel: hold 6 to speak to all of them." : "You are in the crew. For its radio you need one: sports shops have them.", true);
      else if (crew.empty() && was) friends.word("You are in no crew any more.", true);
    } else if (t == "crewask" && !ref.empty())
      wanted = ref, wantedAt = Net::real(), snd.play(SX_PAGER, .6f);
    else if (t == "crewasked")
      friends.word("Asked " + Net::plain(m["name"].s, 40) + ". There is half a minute to answer.", true);
    else
      return false;
    return true;
  }
  // In a tick, before friends.h: E and T, when they are for nothing else.
  void step() {
    if (!wanted.empty() && (Net::real() - wantedAt > 28 || !net.on())) wanted.clear();
    if (call.st == NONE && wanted.empty()) return;
    if (!net.on() || hero.dead || hero.busted || places.busy() || missions.talking() || Gigs::sitting() || !Friends::mine()) return;
    const bool asked = call.st == RINGS || (!wanted.empty() && Net::real() - wantedAt > Friends::SOON);
    Keys::claim(Keys::NUMBER);
    if (asked && gKeys.act.hit) gKeys.act = false, call.st == RINGS ? answer(true) : joins(true);
    else if (gKeys.retry.hit) {
      if (call.st == RINGS) gKeys.retry = false, answer(false);
      else if (asked) gKeys.retry = false, joins(false);
      else if (call.st != NONE) gKeys.retry = false, hangUp();
    }
  }
  // On the page of friends.h. c: the contact whose page it is, null for the list.
  void rows(std::vector<Friends::Row> &o, const Friends::Card *c) const {
    if (!on()) return;
    if (c) {
      if (call.st == RINGS && call.ref == c->ref) o.push_back({Friends::CALLS, "ANSWER", "calls you"});
      else if (call.st != NONE && call.ref == c->ref) o.push_back({Friends::CALLS, "HANG UP", call.st == OPEN ? "you are speaking" : ""});
      else if (call.st == NONE) o.push_back({Friends::CALLS, "CALL", c->on ? "hold ~ to speak" : "is away", "", "", !c->on});
      if (boss() && owns() && crew.size() < 8 && std::none_of(crew.begin(), crew.end(), [&](const Mate &q) { return q.name == c->name; })) o.push_back({Friends::LET_IN, "INTO MY CREW", "one channel on the radio for all of you", "", "", !c->on});
      return;
    }
    if (call.st == RINGS) o.push_back({Friends::CALLS, nameOf(call.ref), "calls you: answer"});
    if (!wanted.empty()) o.push_back({Friends::LET_IN, nameOf(wanted), "wants you in his crew: yes"});
    for (auto &q : crew) o.push_back({Friends::MATE, q.name, q.me ? owns() ? "you, hold 6 to speak" : "you, without a radio" : boss() ? "ENTER puts out of the crew" : q.boss ? "leads the crew" : "", fmt("%d", q.n), &q == &crew[0] ? "YOUR CREW" : "", false, q.on ? 0x4ac070u : 0x6a665cu});
    if (!crew.empty()) o.push_back({Friends::QUIT, "LEAVE THE CREW"});
  }
  bool act(const Friends::Row &r, const std::string &ref) {
    if (r.does == Friends::CALLS) call.st == RINGS ? answer(true) : call.st == NONE ? r.dim ? void() : ring(ref) : hangUp();
    else if (r.does == Friends::LET_IN) ref.empty() ? joins(true) : r.dim ? void() : Friends::tell("crew", "\"add\":\"" + ref + "\"");
    else if (r.does == Friends::QUIT) Friends::tell("crew", "\"leave\":1");
    else if (r.does == Friends::MATE) boss() ? Friends::tell("crew", "\"drop\":" + r.id) : void();
    else return false;
    return true;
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
    if (m["t"].s == "welcome") there = m["voice"].n, told.clear(), call.st = NONE, crew.clear(), wanted.clear();
    return there && said(m);
  }
  bool pressed = false;
  void press(bool down, bool radio) {  // a call has the key for itself while it lasts: those near by do not hear it
    int to = !on() ? -1 : radio && tuned() ? (int)RADIO : down ? call.st == OPEN ? (int)CALL : (int)NEAR : -1;
    if (to == RADIO && want != RADIO && busy()) to = -1;  // one at a time
    if (radio && !pressed && on()) {
      if (to == RADIO) snd.play(SX_CLICK, .35f, 0, 1.9f);
      else if (tuned()) snd.play(SX_CLICK, .5f, 0, .6f);
      else gDash.hint(!owns() ? "No radio with you. Sports shops have them." : "Your radio has nobody on its channel: let a contact into your crew, on his page in your phone.", 4);
    }
    pressed = radio, want = to;
  }
  void frame() {  // every picture, also in the menu
    if (mode != OFF) start();
    const bool up = on();
    line = up;
    if (!up) want = -1;
    if (up && !mic) mic = tried() ? micOpen ? micOpen(Speech::RATE, take, this) : nullptr : platMicOpen(Speech::RATE, take, this);
    if (!up && mic) shut();
    if ((call.st == CALLING || call.st == RINGS) && Net::real() - call.bell > 3) call.bell = Net::real(), snd.play(SX_PHONE, call.st == RINGS ? .5f : .12f);
    if (net.phase != Net::IN) call.st = NONE, wanted.clear();
    if (there && (net.phase == Net::LOBBY || net.phase == Net::IN))
      if (const std::string s = fmt("{\"t\":\"voice\",\"on\":%d,\"all\":%d,\"radio\":%d}", mode != OFF, mode == ALL, owns()); s != told) told = s, net.say(s);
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
        if (h == id) return true;  // NEAR is 0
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
    const float x = 232, y = ink.H - 86;  // over the row of keys
    ink.disc(x, y, 17, Ink::C(speaks_ && !bad ? 0xc8402a : Ink::NIGHT, .82f));
    sign(x, y, 21, Ink::C(Ink::PAPER, bad ? .5f : 1), 0, bad);
    float q = x + 28;
    if (speaks_) {
      const std::string s = bad ? "No microphone" : want == RADIO ? "You speak by radio" : want == CALL ? "You speak on the phone" : "You speak";
      ink.text(FN_CAPS, 16, q, y, Ink::C(bad ? 0xff8a6a : Ink::PAPER), s, -1, Hud::ol(2));
      if (!bad)
        for (int i = 0; i < 5; i++) ink.box(q + ink.width(FN_CAPS, 16, s) + 10 + 7 * i, y - 6, 5, 12, 1, Ink::C(loud > i * .2f + .04f ? 0x7af08a : 0x55524a));
    } else {
      q += ink.key(q, y, "~", 12) + 7;
      ink.text(FN_BODY, 15, q, y, Ink::C(Ink::DUST), call.st == OPEN ? "Phone" : "Speak", -1, Hud::ol(1.6f));
      if (tuned()) {
        q += ink.width(FN_BODY, 15, "Phone") + 14;
        q += ink.key(q, y, "6", 12) + 7;
        ink.text(FN_BODY, 15, q, y, Ink::C(Ink::DUST), "Radio", -1, Hud::ol(1.6f));
      }
    }
    int n = 0;
    for (auto &h : heard)
      if (const int k = h; k >= 0 && n < 4) {
        std::string who;
        if (k >> 16 == CALL) who = nameOf(call.ref) + ", on the phone";
        else if (k >> 16 == RADIO) {
          for (auto &c : crew)
            if (c.n == (k & 0xffff)) who = c.name + ", by radio";
        } else if (const auto g = net.guest.find(k & 0xffff); g != net.guest.end()) who = g->second.name;
        if (!who.empty()) ink.text(FN_BODY, 16, x - 14, y - 34 - 21 * n++, Ink::C(0x7af08a), who, -1, Hud::ol(2));
      }
    hud.take(x - 18, y - 24 - 21 * n, 210, 44 + 21 * n);
    card();
  }
  // Somebody calls or wants him in his crew: a card as for a number. A call that goes on: a small plate.
  void card() {
    const bool rings = call.st == RINGS, asks = rings || !wanted.empty();
    cardA = damp(cardA, asks ? 1.f : 0.f, 11, 1 / 60.f);
    if (gigs.phone() || missions.talking()) return;
    const bool keys = Friends::mine();
    if (asks) {
      Ink::Dim dim(ink, cardA);
      const vec4 dark = Ink::C(0x24282c);
      const float w = 312, H = 142;
      const auto [x, y] = Friends::room(ink.W - 28 - w, ink.H * .5f - 130 + 30 * (1 - cardA), w, H);
      Friends::shell(x, y, w, H, rings ? 0x2f5a8a : 0x7a5a2c, rings ? "CALLS YOU" : "A PLACE IN HIS CREW?");
      ink.fit(FN_CAPS, 22, x + 22, y + 66, dark, nameOf(rings ? call.ref : wanted), w - 44);
      ink.text(FN_BODY, 16, x + 22, y + 89, dark, rings ? "hold ~ to speak once it is open" : "one channel on the radio");
      float k = x + 22, q = y + 116;
      if (keys) {
        k += ink.key(k, q, "E", 15, Ink::CAB) + 7;
        ink.text(FN_BODY, 18, k, q, dark, "Yes");
        k += ink.width(FN_BODY, 18, "Yes") + 24;
        k += ink.key(k, q, "T", 15) + 7;
        ink.text(FN_BODY, 18, k, q, dark, "No");
      } else
        ink.text(FN_BODY, 16, k, q, Ink::C(0x6a665c), "Step aside to answer");
      hud.take(x, y, w, H);
    }
    if (call.st != CALLING && call.st != OPEN) return;
    const float w = 312, H = 58;
    const auto [x, y] = Friends::room(ink.W - 28 - w, hud.cornerY + 62, w, H);
    ink.plate(x, y, w, H, .82f, 9);
    ink.icon(IC_PHONE, x + 20, y + 19, 16, Ink::C(0x7af08a));
    ink.fit(FN_CAPS, 16, x + 36, y + 19.5f, Ink::C(Ink::PAPER), nameOf(call.ref), w - 130);
    const int s = (int)(Net::real() - call.at);
    ink.text(FN_BODY, 15, x + 36, y + 41, Ink::C(Ink::DUST), call.st == OPEN ? fmt("%d:%02d", s / 60, s % 60) : std::string("It rings ..."));
    if (keys) {
      const float k = ink.width(FN_BODY, 14, "Hang up");
      ink.text(FN_BODY, 14, x + w - 14, y + 41, Ink::C(Ink::DUST), "Hang up", 1);
      ink.key(x + w - 14 - k - 7 - ink.keysW("T", 11), y + 41, "T", 11);
    }
    hud.take(x, y, w, H);
  }
};
static Voices voices;
void Friends::spoken(std::vector<Row> &o, const Card *c) { voices.rows(o, c); }
bool Friends::spoke(const Row &r, const std::string &ref) { return voices.act(r, ref); }
bool Net::phone(const Js &m) { return voices.hear(m) || friends.hear(m); }
bool Net::voiced(int id) { return voices.speaks(id); }
static const bool gVoiceWired = [] {
  Audio::over = [](float *l, float *r, int n) { voices.mix(l, r, n); };
  net.wire.early = [](const std::string &s) { return voices.came(s); };
  return true;
}();
