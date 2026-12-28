#pragma once
// ============================================================================
//  8. AUDIO
//     Every sound is synthesised by this file, apart from those of
//     recordings.h. One-shots, voices and the 48-bar boom-bap tape are rendered
//     into memory by worker threads at start-up; engines, tyres, sirens,
//     wheels, grinds, water, weather and the city are generated live in the
//     Core Audio callback, which never locks, allocates or does unbounded work.
//     The radio stations are played by a small studio on a thread of its own, a
//     bar ahead of what is heard.
// ============================================================================

enum Sfx {
  SX_POP,
  SX_LAND,
  SX_CATCH,
  SX_PUSH,
  SX_CLANK,
  SX_SCRAPE,
  SX_BAIL,
  SX_SPLASH,
  SX_CHEER,
  SX_HORN,
  SX_WHOOSH,
  SX_TAPE,
  SX_FLUTTER,
  SX_BANK,
  SX_CURB,
  SX_SHOUT,
  SX_OOH,
  SX_JOINT,
  SX_DROP,
  SX_CRASH,
  SX_THUD,
  SX_SCRAPE_CAR,
  SX_GLASS,
  SX_BOOM,
  SX_SHOT,
  SX_SMG,
  SX_PUNCH,
  SX_SWING,
  SX_DOOR,
  SX_START,
  SX_SHIFT,
  SX_SKID,
  SX_CASH,
  SX_STAR,
  SX_RICO,
  SX_RELOAD,
  SX_BELL,
  SX_CLICK,
  SX_SCREAM,
  SX_STEP,
  SX_STEP_SOFT,
  SX_STEP_METAL,
  SX_STEP_WOOD,
  SX_STEP_WET,
  SX_STROKE,
  SX_DEBRIS,
  SX_AIRBRAKE,
  SX_BACKFIRE,
  SX_WHISTLE,
  SX_TAXI,
  SX_GULL,
  SX_PIGEON,
  SX_BIRD,
  SX_FERRY,
  SX_JACKHAMMER,
  SX_HAMMER,
  SX_SAW,
  SX_THUNDER,
  SX_BARK,
  SX_PAGER,
  SX_PASSED,
  SX_FAILED,
  SX_CHECKPOINT,
  SX_SPRAY,
  SX_BLOWER,
  SX_BLOWOUT,
  SX_CHATTER,
  SX_SHUTTER,
  SX_PHONE,
  SX_GOOSE,
  SX_HISS,
  SX_LOCO,
  SX_WHEELS,
  SX_PACKER,
  SX_WIPE,
  SX_WIPE_DRY,
  SX_BEAM,
  SX_ROBIN, // from here on see town_sounds.inc
  SX_CARDINAL,
  SX_CHICKADEE,
  SX_JAY,
  SX_CROW,
  SX_CHURCH,
  SX_BUSDOOR,
  SX_STEP_SNOW,
  SX_STEP_GRAVEL,
  SX_STEP_LEAVES,
  SX_STRIDE, // a skate pushes off
  SX_ICESTOP,
  SX_PUCK, // on a stick
  SX_BOARDS,
  SX_POST,
  SX_BOUNCE,
  SX_RIM,
  SX_NET,
  SX_CHAIN,
  SX_CHIME,  // before somebody speaks over the loudspeakers
  SX_RACKET, // a tennis ball on strings
  SX_SQUEAK, // rubber soles stopping on a hard court
  SX_ARC,    // current jumping from a wire that is down
  SX_VOICE,  // somebody says a line, see voices.h
  SX_N
};

// What goes on instead of happening once. Whoever runs it says so every tick
// with Audio::run(); it stops by itself when nobody does.
enum Run {
  RUN_WHEELS,
  RUN_LOCO,
  RUN_WINCH,
  RUN_HYDRAULIC,
  RUN_PACKER,
  RUN_PLOUGH,
  RUN_PLOUGH_SNOW,
  RUN_SPREADER,
  RUN_SPRAY,
  RUN_LEGS,
  RUN_GLIDE,
  RUN_SLED,
  RUN_REEL,
  RUN_PA,
  RUN_N
}; // the first two: trains, amount in m/s
struct RunSpec {
  float dB; // ten metres off, at amount 1
  float f, tone,
      sag; // a motor or a pump: Hz, how much of it, how far it drops under load
  float f1, q1, a1, f2, q2, a2; // two bands of noise
  float shake, grain;           // how unevenly it runs; hard knocks a second
};
extern const RunSpec
    RUNS[RUN_N]; // a man over loudspeakers, no word of it to be made out
struct Svf {     // state-variable filter, stable while its cutoff moves
  float s1 = 0, s2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;
  Svf &set(float f, float q, float sr = 44100);

  float bp(float x);

  float lp(float x);

  float hp(float x);
};
struct Hiss {
  uint32_t s;
  explicit Hiss(uint32_t q = 12345);
  float operator()();
};
bool isStep(int s);
float osc(float cycles);

// sine of a phase in turns
typedef std::vector<float> Wave;
#include "recordings.h"
#include "voices.h"

// ---- one-shots, rendered once ----
struct Foley {
  static constexpr float SR = 44100;
  Hiss nz{777};
  Rng r{31};
  static Wave len(float s);
  static void level(Wave &w, float peak);

  void mode(Wave &w, float at, float f, float decay, float amp);

  void burst(Wave &w, float at, float f, float q, float decay, float amp,
             float attack = .0004f);

  void deck(Wave &w, float at, float amp, float p);

  // seven plies of maple, struck
  void ring(Wave &w, float at, float amp, float p, float sus);

  // A person: glottal pulses with breath, pushed through four formants that
  // glide between two or three vowels.
  struct Vowel {
    float f1, f2, f3;
  };
  enum { V_A, V_E, V_I, V_O, V_U, V_AE };
  void voice(Wave &w, float at, float dur, float f0, float f1,
             std::initializer_list<int> vow, float size, float amp,
             float breath, float hStart = 0);

  static void room(Wave &w, float amt);

#include "living_sounds.inc"
  std::vector<Wave> make(int kind);

  void drop(Wave &w, float at, float f, float amp);

  // a bubble: short sine that glides up
  void crowd(std::vector<Wave> &out, int v, bool happy);
};

// ---- the tape: an original 48-bar beat, sequenced the way a sampler would
// play it ----
struct Tape {
  static constexpr float SR = 29400, BPM = 90, STEP = 60 / BPM / 4;
  static const int BARS = 48;
  Hiss nz{99};
  Rng r{7};
  Wave out;
  static float hz(float midi);
  static void put(Wave &o, const Wave &s, float t, float g, float pitch = 1,
                  float from = 0, float len = 9);

  Wave drum(int k);

  // One bar of "record": electric piano, strings and a little top line, played
  // by a band that never existed.
  Wave record(const float *ch, const float *top);

  void build();
};
// ---- a talking machine
// ------------------------------------------------------- Phonemes in, cartoon
// speech out: one buzzing larynx, four gliding formants and a hiss for the
// consonants. The street shouts with it, and so do the radio announcers.
//   a fAther  A cAt  e bEd  i bEEt  I bIt  o bOAt  O bOUght  u bOOt  U bUt  E
//   thE  r bIRd   w y l R m n N   b d g p t k   s z S(h) C(h) j f v T(h) D(th
//   in the) h   ' stresses the next vowel   : lengthens the last sound   space
//   and comma pause
struct Mouth {
  static constexpr float SR = 44100;
  struct Ph {
    char c;
    float f1, f2, f3, v, n, nf, d;
  }; // three formants, voicing, amount and pitch of noise, seconds
  struct Voice {
    float f0 = 120, size = 1, rate = 1, breath = .04f, swing = 1;
  };
  Hiss nz;
  Rng r;
  explicit Mouth(uint32_t seed = 5);
  static const Ph *find(char c);

  struct Seg {
    float t0, t1;
    const Ph *p;
    float stress;
    bool burst, pause, breathy;
  };
  // Says s into w from `at` seconds on and returns when it ends. tune: a midi
  // note for every vowel in turn, to sing instead (a negative one holds the
  // note before).
  float say(Wave &w, float at, const char *s, const Voice &q, float amp,
            const float *tune = nullptr);
};

// ---- the noises of the city, rendered once
// -----------------------------------
struct Noises : Foley {
  enum { VOX = 10 }; // shouts per kind of voice: low ones first, then high ones
  static void drive(Wave &w, float g);

  // Sheet metal giving way: n blows within T seconds, each one ringing a few
  // modes of a plate.
  void crumple(Wave &w, float at, float T, int n, float amp, float p);

  // Glass on asphalt: a shower of small bright pieces, some of which bounce.
  void tinkle(Wave &w, float at, float T, int n, float amp);

  void clatter(Wave &w, float at, float amp, float p, int n = 6);

  // Noise through a low-pass that closes: smoke, rubble and air after a bang.
  void roar(Wave &w, float at, float f0, float f1, float close, float decay,
            float amp, float rough = 0);

  void sweep(Wave &w, float at, float d, float f0, float f1, float bend,
             float amp, float hiss = 0);

  void whoosh(Wave &w, float at, float d, float f0, float f1, float amp);

  void bell(Wave &w, float at, float f, float d, float a);

  void sing(Wave &w, float at, const char *s, float hz, float size, float amp,
            float rate = 1, float swing = 1);

  std::vector<Wave> city(int kind);

  // The end of a job, played by a small brass section: up and proud, or down
  // and out. Original tunes.
  void jingle(std::vector<Wave> &out, bool won);

  static float noteHz(int m);
#include "town_sounds.inc"
  std::vector<Wave> get(int kind);
};
// ---- engines
// ----------------------------------------------------------------- An engine
// is a train of explosions blown down a pipe. Each cylinder fires at its own
// place in the two turns of the crank, a little stronger or weaker than its
// neighbours; the pulse is rounded by the valve (sharper with the throttle
// open), rings in the exhaust, and leaves through the silencer. Uneven firing
// gives a V8 its burble and a V-twin its limp.
struct MotorSpec {
  int cyl;
  float at[8];
  int bank;
  float uneven, idle,
      red; // at: when each cylinder fires, 0..1 over two turns. bank: bit set =
           // second exhaust pipe. uneven: how much the cylinders differ
  float pipe, back, shut, open, silOff,
      silOn; // pipe: length in milliseconds there and back, and how much
             // returns. shut, open: corner of the pulse in Hz off and on the
             // throttle. sil: corner of the silencer
  float body, bodyG, intake, intakeG, knock, knockF, whine, teeth, lope, rasp,
      gain; // resonance of the box, roar of the air filter, rattle and its
            // pitch, gear whine and its order, wandering idle, distortion
};
extern const MotorSpec MOTOR[VK_N]; // stock car: no silencers to speak of
extern const MotorSpec MOWER;
struct Motor {
  enum { CAP = 1024 };
  float ph = 0, carry[2] = {}, p1[2] = {}, p2[2] = {}, ret[2] = {},
        line[2][CAP] = {}, tilt[8] = {}, env = 0, kn = 0, s1 = 0, s2 = 0,
        dc = 0, walk = 0, wob = 0;
  int w = 0, k = 0;
  Svf box, air, tap, shell;
  Hiss nz{4711};
  void reset(uint32_t seed);

  // Adds n samples to o. r0..r1: revs per minute across the block, load: 0..1,
  // g0..g1: loudness.
  void run(const MotorSpec &m, float *o, int n, float r0, float r1, float load,
           float g0, float g1, float dop);
};

// ---- horns, one chord per kind of vehicle: up to four reeds, brightness, and
// how quickly it speaks ----
struct HornSpec {
  float f[4];
  float cut, attack, level;
};
extern const HornSpec HORN[VK_N];

// What the audio thread is told about one vehicle, every frame.
struct RideIn {
  uint32_t key = 0;
  int kind = 0;
  bool own = false, engine = false;
  float rpm = 0, load = 0, speed = 0, slip = 0, scrape = 0, pedal = 0,
        spray = 0, soft = 0, deck = 0;
  bool horn = false, beep = false;
  float gain = 0, pan = 0, dop = 1, dull = 0;
  float road[8] = {},
        eng = 0; // at the ear: tyres and wind by octave, the engine as a whole
  bool current = false; // electric
}; // key: which vehicle, 0 = none. soft: wheels on grass or earth, deck: on the
   // steel of the bridge. dull: 0 clear .. 1 behind walls
// One vehicle as heard. Everything is smoothed here, since news arrives once a
// picture and the ear hears every step.
struct Ride {
  RideIn in;
  uint32_t key = 0;
  Motor motor;
  Svf t1, t2, wd, sk, sn, hf, sc[3], tw, sq2[2];
  Hiss nz{9};
  float rpm = 0, load = 0, speed = 0, slip = 0, scrape = 0, gain = 0, pan = 0,
        dop = 1, dull = 0, run = 0, hornE = 0, hornT = 0, boost = 0, whis = 0,
        wob = 0, hp[4] = {}, beepT = 0, beepP = 0, tick = 0, tock = 0, seam = 0,
        chain = 0, link = 0, lp1 = 0, lp2 = 0, el1 = 0, el2 = 0, eng = 0,
        roadP[8] = {}, humG = 0, hum[2] = {}, popT = 0, wasLoad = 0, grain = 0,
        soft = 0, deck = 0, spray = 0, last = 0, held = 0;
  Band8 road;
  int pops = 0, was = 0; // was: kind of the vehicle that key stands for
  bool stopped = true;
  struct Cue {
    int sfx;
    float vol, pitch;
  }; // one-shots it wants played: shifts, backfires, air brakes
  // Renders n samples and returns whether anything sounded. o: horn, sliding
  // and all that, before distance; q: tyres and engine as they arrive. natural:
  // how loud that motor is by itself.
  template <class M, class F>
  bool run_(float *o, float *q_, int n, M &&natural, F &&cue) {
    const float SR = 44100, dt = n / SR;
    if (in.key != key) {
      gain *= expf(-90 * dt);
      if (gain < .002f && eng < 1e-4f && humG < 1e-4f) {
        key = in.key;
        float p = in.pan;
        RideIn q = in;
        Hiss z = nz;
        *this = Ride();
        in = q;
        key = q.key;
        was = q.kind;
        nz = z;
        pan = p;
        dop = q.dop;
        dull = q.dull;
        rpm = q.rpm;
        load = q.load;
        speed = q.speed;
        soft = q.soft;
        deck = q.deck;
        spray = q.spray;
        run = q.engine;
        stopped = q.speed < 1;
        motor.reset(q.key);
      }
    }
    if (!key)
      return false;
    auto e = [&](float &v, float t, float r) {
      float a = v;
      v += (t - v) * (1 - expf(-r * dt));
      return a;
    };
    const RideIn t =
        in.key == key
            ? in
            : RideIn{key,
                     was}; // dies away as what it is, not as what comes next
    const int kind = std::max(0, std::min((int)VK_N - 1, t.kind));
    const MotorSpec &m = MOTOR[kind];
    const bool two = VEH[kind].cls != VC_CAR,
               heavy = kind == VK_TRUCK || kind == VK_BUS ||
                       kind == VK_PUMPER || longNose(kind) || armoured(kind);
    e(gain, in.key == key ? t.gain : 0, 14);
    e(dop, t.dop, 12);
    float r0 = e(rpm, t.engine ? std::max(t.rpm, m.idle * .92f) : 0,
                 t.own ? 26 : 12),
          run0 = e(run, t.engine ? 1.f : 0.f, 9),
          h0 = e(hornE, t.horn ? 1.f : 0.f, t.horn ? HORN[kind].attack : 60);
    e(load, t.engine ? t.load : 0, t.own ? 22 : 7);
    e(speed, t.speed, 12);
    e(slip, t.slip, t.slip > slip ? 26 : 13);
    e(scrape, t.scrape, t.scrape > scrape ? 40 : 12);
    e(pan, t.pan, 14);
    e(dull, t.dull, 9);
    e(soft, t.soft, 9);
    e(deck, t.deck, 6);
    e(spray, t.spray, 3);
    const float eng0 = e(eng, in.key == key && !t.current ? t.eng : 0,
                         in.key != key ? 90
                         : t.own       ? 18
                                       : 10);
    memset(o, 0, sizeof(float) * n);
    memset(q_, 0, sizeof(float) * n);
    const float hum0 =
        e(humG,
          in.key == key && t.current && speed < 11
              ? t.eng * smooth(11, 7, speed) * smooth(.1f, .8f, speed)
              : 0,
          in.key != key ? 90 : 9);
    if (gain < .0008f && t.gain < .0008f && eng < 1e-5f && humG < 1e-5f &&
        in.key == key)
      return false;
    if (m.cyl && run > .002f && std::max(eng, eng0) > 1e-5f) {
      const float k =
          1 / natural(kind, (rpm - m.idle) / (m.red - m.idle), load);
      motor.run(m, q_, n, std::max(200.f, r0), std::max(200.f, rpm), load,
                run0 * eng0 * k, run * eng * k, dop);
      if (dull > .004f) {
        const float a = 1 - .955f * sqrtf(sat(dull));
        for (int i = 0; i < n; i++)
          el1 += (q_[i] - el1) * a, el2 += (el1 - el2) * a, q_[i] = el2;
      } else
        el1 = el2 = q_[n - 1];
    }
    if (humG > 1e-5f) { // electric: so that people hear it come, a soft chord
                        // that climbs with the speed
      const float f = 190 + 24 * speed;
      for (int i = 0; i < n; i++) {
        for (int k = 0; k < 2; k++)
          hum[k] += f * (k ? 1.502f : 1) * dop / SR, hum[k] -= floorf(hum[k]);
        q_[i] += (osc(hum[0]) + .7f * osc(hum[1]) + .3f * osc(hum[0] * 2) +
                  .4f * nz()) *
                 (hum0 + (humG - hum0) * (i + 1) / n);
      }
    }
    const float rev = m.cyl ? sat((rpm - m.idle) / (m.red - m.idle)) : 0;
    // lifting off at high revs: unburnt fuel goes bang in the pipe. Lorries
    // sigh instead.
    if (t.engine && wasLoad > .72f && load < .5f && rev > .5f) {
      wasLoad = 0;
      if (kind == VK_MUSCLE || kind == VK_SPORT || kind == VK_SPORTBIKE ||
          kind == VK_CHOPPER) {
        pops = 1 + (int)(3 * fabsf(nz()));
        popT = .07f;
      } else if (heavy)
        cue(Cue{SX_AIRBRAKE, .10f, 1.7f});
    } else if (load > .8f)
      wasLoad = load;
    if (pops > 0 && (popT -= dt) < 0) {
      pops--;
      popT = .06f + .16f * fabsf(nz());
      cue(Cue{SX_BACKFIRE, (.18f + .22f * fabsf(nz())) * (t.own ? 1.f : .8f),
              .9f + .3f * fabsf(nz())});
    }
    if (speed > 5)
      stopped = false;
    else if (!stopped && speed < .5f) {
      stopped = true;
      if (heavy)
        cue(Cue{SX_AIRBRAKE, .34f, kind == VK_BUS ? .92f : 1.08f});
    }
    // turbo
    if (heavy) {
      e(boost, load * smooth(.1f, .7f, rev), load > boost ? 1.6f : 4);
      const float f = (1400 + 5200 * boost) * dop;
      tw.set(f, 7);
      if (boost > .02f)
        for (int i = 0; i < n; i++) {
          whis += f / SR;
          whis -= floorf(whis);
          o[i] += (osc(whis) * .020f + tw.bp(nz()) * .05f) * boost;
        }
    }
    // tyres on the road, water thrown up by them, air around the body: colour
    // and loudness come from the ear
    static const float none[8] = {};
    for (int k = 0; k < 8; k++)
      roadP[k] += ((in.key == key ? t.road : none)[k] - roadP[k]) *
                  (1 - expf(-(in.key == key ? 14 : 90) * dt));
    road.to(roadP, n);
    if (kind == VK_TANK &&
        speed > .3f) // link after link falls on the road: even noise is rain,
                     // or a radio without a station
      for (int i = 0; i < n; i++) {
        link += speed / .19f / SR, link -= floorf(link);
        const float c = .5f + .5f * osc(link);
        q_[i] += road(nz()) * (.3f + 2.2f * c * c * c);
      }
    else
      for (int i = 0; i < n; i++)
        q_[i] += road(nz());
    if (deck > .002f && speed > .5f) {
      const float dk = deck * powf(sat(speed / 38), 1.25f) *
                       (heavy ? 1.5f
                        : two ? .6f
                              : 1) *
                       .20f,
                  dp = 38.f + speed * 7.1f;
      for (int i = 0; i < n; i++) {
        chain += dp / SR;
        chain -= floorf(chain);
        o[i] += (osc(chain) + .6f * osc(chain * 2) + .3f * osc(chain * 5)) *
                dk * (.8f + .2f * nz());
      }
    }
    // tyres sliding: rubber that sticks and lets go, so grains of noise ringing
    // in three narrow bands. No steady note and no slow waver, else it is a
    // voice that screams. A little slide only scrubs. In the wet they only
    // hiss.
    if (slip > .004f) {
      const float dry = (1 - .8f * spray) * (1 - soft),
                  hard = smooth(.25f, .85f, slip),
                  base = (heavy                ? 620
                          : two                ? 1250
                          : kind == VK_COMPACT ? 1120
                                               : 980) *
                         (.94f + .10f * slip) * dop,
                  lv = slip * (.4f + .6f * sat(speed / 9 + .3f));
      sk.set(base, 9);
      sq2[0].set(base * 1.37f, 11);
      sq2[1].set(base * 2.23f, 8);
      sn.set(700 + 500 * slip - 300 * soft, .5f);
      for (int i = 0; i < n; i++) {
        const float x = nz();
        wob += (nz() * nz() * 9 - wob) *
               .012f; // how it chatters, unevenly, some hundred times a second
        const float g = clampf(.55f + 1.5f * wob, .1f, 1.6f), y = x * g;
        const float ring = tanhf(4.5f * (sk.bp(y) * 1.5f + sq2[0].bp(y) * 1.1f +
                                         sq2[1].bp(y) * .55f));
        o[i] +=
            (ring * .34f * hard * dry +
             sn.bp(x) * (.42f + .20f * spray + .3f * soft) * (.7f + .3f * g)) *
            lv;
      }
    }
    if (scrape > .004f) {
      sc[0].set(560, 3);
      sc[1].set(1480 + 500 * scrape, 4);
      sc[2].set(3350, 3);
      for (int i = 0; i < n; i++) {
        float x = nz();
        if (nz() > .985f)
          grain = nz() * 2.4f;
        grain *= .90f;
        float y = x * .45f + grain;
        o[i] += (sc[0].bp(y) * .8f + sc[1].bp(y) * .75f +
                 sc[2].bp(x * .5f + grain) * .4f) *
                scrape * .62f;
      }
    }
    // seams between the plates of the bridge go by under both axles
    if (deck > .5f && speed > 3) {
      seam += speed * dt;
      float wb = VEH[kind].axF - VEH[kind].axR;
      if (last < 15 && seam >= 15)
        cue(Cue{SX_JOINT, .10f + .012f * speed, .55f});
      if (seam >= 15 + wb) {
        cue(Cue{SX_JOINT, .09f + .011f * speed, .52f});
        seam -= 15;
      }
      last = seam;
    }
    if ((hornE > .001f || h0 > .001f) &&
        HORN[kind].f[0] > 0) { // not all have one: a chord of no notes was 0 /
                               // 0 and silenced the whole mix for good. A cab
                               // always taps twice before it leans on it
      const HornSpec &q = HORN[kind];
      if (hornT == 0)
        for (float &p : hp)
          p = 0;
      hornT += dt;
      float tap = kind == VK_CAB
                      ? smooth(.13f, .11f, hornT) + smooth(.20f, .22f, hornT)
                      : 1;
      hf.set(q.cut * dop, .8f);
      int c = 0;
      for (float f : q.f)
        c += f > 0;
      for (int i = 0; i < n; i++) {
        float x = 0, u = (float)i / n, ev = (h0 + (hornE - h0) * u) * tap;
        for (int k = 0; k < c; k++) {
          hp[k] += q.f[k] * dop * (1 - .04f * (1 - ev)) / SR;
          hp[k] -= floorf(hp[k]);
          x += tanhf(2.7f * osc(hp[k]) + 1.1f * osc(hp[k] * 2 + .13f));
        }
        o[i] += (hf.lp(x) + .10f * x) * ev * q.level * .16f / sqrtf((float)c);
      }
    } else
      hornT = 0;
    if (t.beep && ((kind >= VK_VAN && kind <= VK_BUS) || kind == VK_PUMPER ||
                   longNose(kind))) {
      beepT += dt;
      if (beepT > 1)
        beepT -= 1;
      float on = beepT < .5f ? .10f : 0;
      for (int i = 0; i < n; i++) {
        held += (on - held) * .004f;
        beepP += 1080 * dop / SR;
        beepP -= floorf(beepP);
        o[i] += tanhf(2.5f * osc(beepP)) * held;
      }
    } else if (held > 1e-5f)
      for (int i = 0; i < n; i++) {
        held *= .995f;
        beepP += 1080 / SR;
        beepP -= floorf(beepP);
        o[i] += tanhf(2.5f * osc(beepP)) * held;
      }
    if (kind == VK_BMX && speed > .4f) {
      float hz = t.pedal > .1f ? 5 + speed * 3.3f : speed * 17;
      tick += hz * dt;
      if (tick > 1) {
        tick -= floorf(tick);
        tock = 1;
      }
      float a = t.pedal > .1f ? .45f : .90f;
      hf.set(t.pedal > .1f ? 2400 : 4300, 3);
      sk.set(1500, 4);
      for (int i = 0; i < n; i++) {
        tock *= t.pedal > .1f ? .985f : .93f;
        float x = nz() * tock;
        o[i] += (hf.bp(x) + .5f * sk.bp(x)) * a;
      }
    } // freewheel ticking, or the chain taking the strain
    return true;
  }
};

// ---- sirens
// ------------------------------------------------------------------
struct SirenIn {
  uint32_t key = 0;
  float gain = 0, pan = 0, dop = 1, dull = 0;
  bool near = false;
}; // near: the driver is close to somebody and switches from the slow wail to
   // the yelp
struct Siren {
  SirenIn in;
  uint32_t key = 0;
  float gain = 0, pan = 0, dop = 1, dull = 0, t = 0, ph = 0, mixN = 0, hold = 0,
        blip = 0, lp1 = 0;
  Svf a, b;
  bool yelp = false;
  Hiss nz{77};
  bool run(float *o, int n);
};
// ---- the studio
// -------------------------------------------------------------- Instruments,
// effects and a mixing desk for the radio stations. It runs on the radio's own
// thread and is asked for one bar at a time: players put notes on six tracks,
// the desk treats and mixes them, and whatever still rings carries over into
// the next bar.
float saw(float &p, float inc);

float hzOf(float midi);
struct Verb { // eight crossing delay lines
  float line[8][4096] = {}, lp[8] = {};
  int at = 0;
  float len = 1, keep = .8f, damp = .4f;
  void set(float size, float k, float d);

  void run(float in, float &l, float &r);
};
struct Tap {
  std::vector<float> b;
  int at = 0;
  Tap() : b(65536, 0.f) {}
  float get(float d) const;

  void put(float x);
};
struct Amp { // a hot valve amplifier and its loudspeaker
  Svf hp, c1, c2, pk, dip;
  float last = 0, dc = 0;
  bool on = false;
  float run(float x, float g);
};
enum Drum {
  D_KICK,
  D_SNARE,
  D_GHOST,
  D_HAT,
  D_OPEN,
  D_RIDE,
  D_CRASH,
  D_TOM1,
  D_TOM2,
  D_TOM3,
  D_CLAP,
  D_RIM,
  D_SHAKER,
  D_TAMB,
  D_CONGA,
  D_TUMBA,
  D_SLAP,
  D_MUTE,
  D_BELL,
  D_BELL2,
  D_CLAVE,
  D_GUIRO,
  D_TIMB1,
  D_TIMB2,
  D_SHELL,
  D_TAP,
  D_SWISH,
  DRUMS
};
enum Track { TR_DRUM, TR_BASS, TR_KEYS, TR_GTR, TR_LEAD, TR_VOX, TRACKS };
enum Kitty { KIT_FUNK, KIT_CLUB, KIT_ROCK, KIT_LATIN, KIT_JAZZ, KIT_DEM };

struct Studio {
  static constexpr float SR = 44100;
  enum { CAP = 44100 * 9 };
  std::vector<float> L[TRACKS], R[TRACKS];
  Hiss nz{5};
  Rng r{1};
  Wave kit[DRUMS];
  Mouth mouth{3};
  float S = .1f, sw = 0;
  int kitNow = -1,
      hot = CAP; // S: length of a sixteenth, sw: how late the off-beats come.
                 // hot: how much of the tracks may hold sound
  Verb verb;
  Tap echoL, echoR, cho;
  Amp ampL, ampR;
  Svf f1, f2, f3, f4, f5, f6;
  float duck = 1, lfo = 0, agc = 1, rms = .1f, lim = 1, ap[2][4] = {};
  Svf tilt[4];
  Studio() {
    for (auto &v : L)
      v.assign(CAP, 0.f);
    for (auto &v : R)
      v.assign(CAP, 0.f);
  }
  void wipe();

  void shift(int n);

  float T(float step) const;

  // when a sixteenth falls, in seconds from the start of the bar
  struct Out {
    float *l, *r;
    int n;
    float a, b;
  };
  Out out(int tr, float t, float dur, float v, float pan);

  // ---- drums ----
  void metal(Wave &w, float f, float d, float hp, float mixN);

  void skin(Wave &w, float f, float bend, float d, float a, float bd = 40);

  void fizz(Wave &w, float f, float q, float d, float a, float att = 3000,
            bool hp = false);

  void drums(int style);

  void hit(int d, float t, float v, float pan = 0, float pitch = 1,
           float cut = 9);

  // A line of sixteenths: x hit, X accent, g ghost, o the open version, any
  // other character rests.
  void line(const char *s, int d, float v, float pan = 0, int open = -1,
            int from = 0, float human = .004f);

  // ---- strings ----
  // A plucked string: a burst of noise runs round a delay line and loses its
  // edge on every lap. T60: seconds to fade, bright 0..1, pos: where it is
  // picked.
  template <class F>
  void string_(float t, float dur, float m, float v, float T60, float bright,
               float pos, F &&sink) {
    float f = hzOf(m), damp_ = .5f * (1 - .85f * bright), P = SR / f - damp_,
          g = powf(10, -3 * P / SR / T60);
    int N = (int)P;
    float fr = P - N;
    float buf[2048] = {};
    if (N < 4 || N > 2000)
      return;
    float lp = 0, k = .15f + .8f * bright * (.5f + .5f * v), pr = 0;
    std::vector<float> e(N + 1);
    for (float &x : e) {
      lp += (nz() - lp) * k;
      x = lp;
    }
    int d = std::max(1, (int)(N * pos));
    for (int i = 0; i <= N; i++)
      buf[i] = (e[i] - (i >= d ? e[i - d] : 0) * .8f) * v / sqrtf(k);
    int w = N + 1, n = (int)(dur * SR), rel = 900;
    int i0 = std::max(0, (int)(t * SR));
    for (int i = 0; i < n + rel && i0 + i < CAP; i++) {
      float a = buf[(w - N) & 2047], b = buf[(w - N - 1) & 2047],
            x = a + (b - a) * fr,
            y = (x * (1 - damp_) + pr * damp_) * (i < n ? g : g * .985f);
      pr = x;
      buf[w & 2047] = y;
      w++;
      sink(i0 + i, y * (i < n ? 1 : (float)(n + rel - i) / rel) *
                       std::min(1.f, i / 24.f));
    }
  }
  void guitar(float t, float dur, float m, float v, float pan,
              float bright = .75f, float T60 = 1.6f);

  void strum(float t, float dur, std::initializer_list<float> ms, float v,
             float pan, float bright, float T60, bool up = false,
             float gap = .006f);

  // Fifths into both amplifiers, played twice for width. mute: the heel of the
  // hand on the strings.
  void power(float t, float dur, float root, float v, bool mute = false,
             bool third = false);

  // ---- basses ----
  enum BassKind { B_FINGER, B_PICK, B_DISCO, B_UPRIGHT, B_SYNTH };
  void bass(int kind, float t, float dur, float m, float v);

  // ---- keys ----
  void partial(const Out &o, float f, float decay, float a, float rel,
               float dur);

  void piano(float t, float dur, float m, float v, float pan = 0);

  void rhodes(float t, float dur, float m, float v, float pan = 0,
              int tr = TR_KEYS);

  void vibes(float t, float dur, float m, float v, float pan = 0);

  void organ(float t, float dur, float m, float v, float pan = 0);

  // ---- bowed, blown and sung ----
  struct Syn {
    float a = .01f, rel = .1f, cut0 = 400, cut1 = 3000, fall = 4, q = .8f,
          det = .006f, vib = 0, scoop = 0, drop = 0;
    int n = 3;
  }; // attack, release, filter at the start and at its height, how fast it
     // closes again, detune, vibrato, slide in from below and off at the end
  void synth(int tr, float t, float dur, float m, float v, float pan,
             const Syn &s);

  void brass(float t, float dur, std::initializer_list<float> ms, float v,
             float drop = 0);

  void strings(float t, float dur, std::initializer_list<float> ms, float v,
               float a = .18f);

  // A single horn: buzz through a narrow bell with breath in it. kind 0: muted
  // trumpet, 1: tenor saxophone, 2: open trumpet, 3: flute.
  void wind(int kind, float t, float dur, float m, float v, float pan = 0,
            float slide = 0);

  // A sung vowel gliding into another, or a consonant opening into it. size: 1
  // a man, 1.17 a woman.
  void vox(float t, float dur, float m, float v, const char *vow, float size,
           float pan = 0, float breath = .05f, int tr = TR_VOX);

  void gang(float t, float dur, float m, float v, const char *vow, int n = 5);

  void say(float t, const char *s, const Mouth::Voice &q, float v,
           const float *tune = nullptr);

  // Noise and a buzz swept back and forth under the hand of a DJ.
  void scratch(float t, float dur, float v, int strokes, float base = 240);

  void riser(float t, float dur, float v, bool down = false);
};
// ---- the stations
// ------------------------------------------------------------ Every station
// plays its own band live: a full arrangement of about two minutes, then the
// announcer, then the next version in another key with other riffs. All tunes
// are original.
enum Station {
  ST_OFF,
  ST_CRATE,
  ST_MIRROR,
  ST_GUTTER,
  ST_CANDELA,
  ST_BLUE,
  ST_CHATTER,
  ST_TAPE,
  ST_N,
  ST_LIVE = 32
}; // from ST_LIVE on: what is really on the air, live_radio.h
extern const char *ST_NAME[ST_N];
extern const char *ST_STYLE[ST_N];

struct Band : Studio {
  struct Form {
    float bpm;
    int bars, brk;
  }; // tempo, length of the tune and of the break after it
  static Form form(int st, int v);

  static float barLen(int st, int v);
  struct Nt {
    float s, len;
    float n;
  }; // step, length in steps, pitch
  typedef std::vector<Nt> Riff;
  int K = 0;
  float kickT[8] = {};
  int kicks = 0;
  void kick(float t, float v);

  // A tune written over one harmony may meet another: a note a semitone above
  // something in the chord moves to the nearest chord note that is not. strict:
  // nor a semitone below.
  static float safe(float n, const float *h, int c, bool strict = false);

  static bool in(int b, int a, int e);
  void fill(int d1, int d2, int d3, int from, float v);

  // ---- CRATE: breaks, a lazy bass, horns, a DJ and somebody who rhymes ----
  void crate(int v, int b);

  void fit(float t, float dur, const char *s, Mouth::Voice q, float v);

  // ---- MIRRORBALL: four on the floor ----
  float sweepTo = 9000,
        lift =
            1; // lift: how loud the broadcast compressor lets this bar be;
               // without it every break is pulled up and no chorus ever lands
  void mirror(int v, int b);

  void robot(float t, float dur, float m, float v, const char *vow);

  // ---- GUTTER: up-strokes in the verse, everything in the chorus ----
  void gutter(int v, int b);

  // ---- LA CANDELA: a salsa band, and on the other side of the record a dembow
  // ----
  void salsa(int v, int b);

  static float fold(float m);

  void dembow(int v, int b);

  // ---- BLUE HOUR: brushes, a walking bass and a horn with a sock in it ----
  void blue(int v, int b);

  static float low(float m);

  // ---- CHATTER: a host who knows everything, callers who know better ----
  void chatter(int v, int b);

  // ---- between the tunes ----
  // The station's four notes, sung in three parts.
  void jingle(int st, float t);

  void bell_(float t, float m, float v);

  void talk(int st, int v, int b);

  // Writes bar b of version v and mixes it. Returns the number of stereo frames
  // put into o.
  int bar(int st, int v, int b, std::vector<float> &o);

  // The mixing desk: levels, effects and the broadcast compressor of each
  // station.
  void desk(int st, int v, bool brk, float *o, int n);

  // Where station st is at time t (seconds since the world began): which
  // version of the tune, which bar and how far into it.
  static void tune(int st, double t, int &v, int &b, double &into);
};
// ---- on the air
// -------------------------------------------------------------- The studio
// works on its own thread and hands finished blocks over through a ring that
// needs no lock. Stations keep to the clock whether anybody listens or not, so
// coming back finds the tune further on.
struct Radio {
  enum { BLK = 1024, QN = 160 };
  struct Blk {
    int serial, n;
    float s[BLK * 2];
  };
  std::unique_ptr<Blk[]> q{new Blk[QN]};
  std::atomic<uint32_t> head{0}, tail{0};
  std::atomic<int> want{0};
  std::atomic<bool> quit{false};
  static std::atomic<double> clock, boot; // the stations of the game keep to
                                          // one clock, whichever set plays them
  static std::atomic<bool> first;
  std::thread th;
  bool live = false;
  bool guest = false; // somebody else's set: no lead in  // want: station in
                      // the low byte, a serial number above it
  std::unique_ptr<Band> band;
  int have = 0, v = 0, b = 0;
  std::vector<float> bar;
  size_t at = 0;
  double spent = 0;
  Receiver air;
  std::atomic<double> heard{-99};
  // Studio side: makes and queues one block. Returns false when there is
  // nothing to do.
  bool pump();

  void start(double t0);

  void stop();

  // Listener side, audio thread only.
  int pos = 0;
  float c[2] = {}, p[2] = {}, fr = 0, on = 0;
  bool dry = true;
  float hiss = 0;
  uint32_t rnd = 1;
  bool fetch();

  void read(float *l, float *r, int n, float step);
};
// ---- everything the ear needs to know
// ---------------------------------------- Filled once a picture from the Snap
// on screen (45g_ears) and handed to the audio thread whole.
struct Scene {
  // on the board: speed over the ground, which ground, grinding, flying
  float roll = 0, grind = 0, grindMetal = 1, air = 0;
  int under = 0;
  // things that stand somewhere: loudness and side
  float hydrant = 0, hydrantPan = 0, fountain = 0, fountainPan = 0, steam = 0,
        steamPan = 0, boom = 0, boomPan = 0, works = 0, worksPan = 0,
        subway = 0, crowdPan = 0;
  struct Chat {
    uint32_t key = 0;
    bool high = false;
    float gain = 0, pan = 0;
  } chat[2];
  // the air: traffic hum, murmur, park, river, weather
  float hum = 0, crowd = 0, birds = 0, pigeons = 0, gulls = 0, water = 0,
        fall = 0, rain = 0, roof = 0, wet = 0, day = 1,
        core = 1; // hum: the bed in dBA, for tests
  float bed[2][8] = {},
        gusts[2][8] = {}; // left and right, mean squares by octave (noise.h):
                          // what goes on evenly, and what comes with the wind
  float bug[4] = {}, temp = 15; // far field crickets, far tree crickets,
                                // cicadas, spring peepers: loudness
  struct Bug {
    uint32_t key = 0;
    int kind = 0;
    float gain = 0, pan = 0;
  } singer[6]; // the few that can be told apart, each at its place in the grass
               // or the hedge
  bool spring = false;       // which of the two field crickets it is
  float mow = 0, mowPan = 0; // somebody's lawn mower or snow blower
  bool held = false;         // the pause page: nothing out there is listened to
  float pane = 0; // rain on the window and the roof of the room he is in
  float room = 0, snow = 0; // 1 between four walls; how much snow lies about
  bool town = false;        // a city pack: a middling town, not Midtown
  int season = 2;
  void hush(float k);

  struct Machine {
    uint32_t key = 0;
    int kind = 0;
    float gain = 0, amount = 0, pan = 0, dull = 0;
  } mach[4]; // see Run
  struct Loud {
    uint32_t key = 0;
    int st = 0; // kept tuned from some way off, so that it is there when he can
                // be heard
    float gain = 0, pan = 0, open = 0, dull = 0, dop = 1;
  } loudCar; // somebody with his radio on for the whole street
  RideIn ride[7];
  SirenIn siren[3];
  float rotor = 0, rotorPan = 0, rotorDop = 1, rotorNear = 0, fire = 0,
        firePan = 0; // the police helicopter: loudness, side, doppler, 1 when
                     // it hangs right overhead; the nearest burning car
  float wall[6] = {60, 60, 60, 60, 60, 60},
        street = .8f; // metres to the facades around the listener; how much of
                      // the sky line is closed
  float inside = 0, radio = 0, radioPan = 0, radioDull = 0,
        theme = 0; // inside: 1 in a shut car. radio: how loud the car's set is
                   // from here. theme: the tape as music of the title, from no
                   // place at all
  float fuzz = 0, deep = 0; // past the border of a city pack: how much of the
                            // radio is static, a hum from below
  float slow = 1, tape = 1,
        master = .85f; // pitch of the world in slow motion, speed of the music
};
struct Post {
  Scene s[3];
  std::atomic<int> mid{1};
  int back = 0, front = 2;
  Scene &put();
  void send();
  const Scene &get();

}; // three copies: the writer and the reader each own one, the freshest waits
   // in the middle

// Two sets: his own, and one for whoever drives by with the windows down. When
// he turns to the station that is on over there he takes that very line over:
// the song goes on where he heard it.
struct Dial {
  Radio r[2];
  std::atomic<int> at{0};
  Dial() { r[1].guest = true; }
  Radio *operator->();
  const Radio *operator->() const;
  Radio &theirs();
};

struct Mixer {
  static constexpr float SR = 44100;
  enum {
    CH = 32,
    VN = 56,
    QN = 256,
    RIDES = 7,
    ECHO = 65536,
    LINES = 8,
    HALL = 8192
  };
  struct Ev {
    int sfx, var;
    float vol, pan, pitch, dull;
    int wait;
    bool near;
    uint32_t who = 0;
  };
  struct Voice {
    uint32_t who = 0;
    const float *d = nullptr;
    int n = 0, wait = 0;
    float pos = 0, step = 1, gl = 0, gr = 0, last = 0, a = 1, lp = 0, echo = 0;
    bool near = false;
    int part = 8;
  }; // near: at the listener's own place, never muffled by the car around him
  Ev ring[QN];
  std::atomic<uint32_t> head{0}, tail{0};
  Post post;
  Dial radio;
  std::atomic<bool> music{true};
  std::atomic<int> vol[3]{
      10, 10, 10}; // everything, radio and music, all the rest: 0 to 10
  float volNow[3] = {1, 1, 1}, volWas = 1; // eased, of the audio thread
  std::atomic<int> station{0};
#ifdef PORTED
  PlatSound *unit = nullptr;
#else
  AudioUnit unit = nullptr;
#endif
  std::vector<Wave> bank[SX_N];
  std::atomic<bool> up[SX_N] = {}, songUp{false}, talkUp{false};
  Wave song, babble[4];
  // state owned by the audio thread
  Scene in;
  Voice vs[VN];
  Hiss nz{12345};
  int turn[SX_N] = {}, takes[SX_N] = {}; // takes: of one voice, where a sound
                                         // has several, see recordings.h
  float g[12] = {}, surf[6] = {1}, sSpeed = 0, sPan = 0, sTape = 1, sCut = .3f,
        dist[2] = {}, next[2] = {.4f, .4f}, wheel = 0, grit[2] = {}, slip = 0,
        popL = 0, popR = 0, punch = 0, duck = 1, duck0 = 1, lfo[6] = {},
        hornT = 6, lim = 1, brown = 0, pink = 0;
  double pos = 0;
  Svf fr[6], fg[9], fw[6], fc[6], fm[3], fair;
  float drift[6] = {}, chat[6] = {}, hall[LINES][HALL] = {}, hallLp[LINES] = {},
        hallAt[LINES] = {}, hallT = 0;
  int hallW = 0;
  Svf rumble[2];
  Ride ride[RIDES];
  Siren siren[3];
  struct Amb {
    float hum = 0, crowd = 0, crowdPan = 0, leaves = 0, water = 0, crickets = 0,
          wind = 0, fall = 0, rain = 0, roof = 0, steam = 0, steamPan = 0,
          inside = 0, street = .5f, sub = 0, fuzz = 0, deep = 0, heli = 0,
          hydPan = 0, founPan = 0, radio = 0, radioPan = 0, radioDull = 0;
  } am;
  float talk[2] = {}, talkPan[2] = {};
  uint32_t talkKey[2] = {};
  double talkPos[2] = {}, babPos = 0;
  Svf fa[16], fb[8], fh[3], ff[3];
  float gust = 0, gustT = 0, bug[3] = {}, bugT[3] = {}, bugG[3] = {}, roll2 = 0,
        subT = 20, subE = 0, rail = 0, heliT = 70, heliE = 0, heliP = 0,
        blade = 0, tailR = 0, turb = 0, rotG = 0, rotP = 0, rotD = 1, rotN = 0,
        fireG = 0, fireP = 0, spark = 0, themeG = 0, birdT[3] = {2, 3, 4},
        workT = 3, barkT = 25, ferryT = 30, thunT = 20, farT = 12, farE = 0,
        farP = 0, inL[2] = {}, inR[4] = {}, tuneE = 0, tuneP = 0, fuzzT = 0,
        fuzzG = 0, fuzzW = 0, deepP[3] = {}, rl1[2] = {}, rr1[2] = {},
        mGain = 0, was[2] = {}, gone[2] = {};
  int heard = 0, workKind = 0;
  std::vector<float> echo = std::vector<float>(ECHO, 0.f);
  uint32_t ew = 0;
  float eTap[6] = {9000, 9000, 9000, 9000, 9000, 9000}, eGain[6] = {}, eLp = 0;

  enum Part {
    P_AIR = 1,
    P_CARS = 2,
    P_STEPS = 4,
    P_REST = 8,
    P_THEIRS = 16
  }; // the bed of the place, vehicles one by one, feet, everything else
  int only = ~0; // for tests: which of them are played
  // What the waves and motors make of themselves, mean amplitude as the ear
  // weighs it, so that they can be asked for in dBA. Filled in as they are
  // made.
  float loud[SX_N] = {}, motorLoud[VK_N][4][3] = {}, mowLoud = 0;
  std::atomic<bool> tuned_{false};
  struct Weigh { // the A curve, near enough: six poles
    float l[4] = {}, h[2] = {};
    float operator()(float x);
  };
  static float loudest(const Wave &w);

  void tuneMotors();

  float motorOf(int k, float rev, float load) const;

  struct Weave { // many short looks into one long recording, each from another
                 // place and laid over the last: it never comes round
    double p[2] = {};
    float u[2] = {0, .5f}, T = 2.5f;
    template <class U>
    float get(const Wave &b, float step, float least, float edge, U &&uni) {
      float x = 0;
      const size_t N = b.size();
      for (int k = 0; k < 2; k++) {
        const float t = u[k], w = smooth(0, edge, t) *
                                  smooth(.5f + edge, .5f,
                                         t); // edge .5: always two of them,
                                             // less: one after the other
        if (w > 0) {
          const size_t i = (size_t)p[k] % N;
          x += (b[i] + (b[(i + 1) % N] - b[i]) * (float)(p[k] - floor(p[k]))) *
               w;
        }
        p[k] += step;
        if (p[k] >= N)
          p[k] -= N;
        u[k] += 1 / (T * SR);
        if (u[k] >= 1)
          u[k] = 0, p[k] = uni() * (N - 2), T = least * (1 + .8f * uni());
      }
      return x;
    }
  };
  struct Machine {
    Svf a, b;
    Hiss nz{8191};
    float ph = 0, sway = 0, hit = 0, gain = 0, pan = 0, dull = 0, lp = 0,
          amount = 0;
    uint32_t key = 0;
    int kind = 0;
    // Its own noise, as loud as it comes: see runLoud
    void run(float *o, int n, float slow);

  } machine[4];
  float runLoud[RUN_N] = {};
  Svf pa[2];
  Weave speaker;
  void machines(int n);

  float volFor(int s, float dB)
      const; // the volume at which its loudest moment has so many dBA
  float uni();
  // Start a one-shot. If every voice is busy the one nearest its end is
  // replaced and its last sample fades out instead of clicking.
  void spawn(int t, float vol, float pan, float pitch, int wait = 0,
             int var = -1, float dull = 0, bool near = false, uint32_t who = 0);

  // Sound of urethane on each surface: three noise bands (Hz, gain), loose
  // grit, and the seams that go by underneath.
  struct Ground6 {
    float f0, a0, f1, a1, f2, a2, grit, seam, hit, tone;
  };
  static const Ground6 &under(int i);

  void render(float *L, float *Rr, int n);

  // Controls move once per chunk; every gain is ramped across it so nothing
  // steps.
  float wl[CH], wr[CH], nl[CH], nr[CH], send[CH],
      ech[CH]; // the world outside, the listener's own place, what goes to the
               // reverb and to the echo between the houses
  void add(const float *x, int n, float g0, float g1, float pan, float rev,
           float *l, float *r);

  void chunk(float *L, float *Rr, int n);

  // ---- the skateboard ----
  template <class E> void board(int n, E &ease) {
    const float dt = n / SR, inv = 1.f / n, gate = in.roll > .05f ? 1.f : 0.f;
    if (gate > 0)
      ease(sSpeed, in.roll, 26);
    float v = sSpeed;
    const int id = in.under;
    Ground6 G{};
    for (int i = 0; i < 6; i++) {
      ease(surf[i], i == id ? 1 : 0, 34);
      const Ground6 &q = under(i);
      float w = surf[i];
      G.f0 += q.f0 * w;
      G.a0 += q.a0 * w;
      G.f1 += q.f1 * w;
      G.a1 += q.a1 * w;
      G.f2 += q.f2 * w;
      G.a2 += q.a2 * w;
      G.grit += q.grit * w;
    }
    const Ground6 &now = under(id);
    float o[4],
        tg[4] = {gate * powf(sat(v / 9), .85f), in.grind * in.grindMetal,
                 in.grind * (1 - in.grindMetal), in.air};
    static const float rt[4] = {30, 45, 45, 14};
    for (int i = 0; i < 4; i++)
      o[i] = ease(g[i], tg[i], rt[i]);
    if (g[0] + g[1] + g[2] + g[3] <= 0)
      return;
    if (g[0] > 0) {
      float k = .78f + .035f * v;
      fr[0].set(G.f0 * (.9f + .02f * v), 1.5f);
      fr[1].set(G.f1 * k, .85f);
      fr[2].set(G.f2 * k, .75f);
      fr[3].set(1850 * k, 2.6f);
      fr[4].set(3300 * k, 2.2f);
      fr[5].set(5600, 3);
    }
    if (g[1] > 0) {
      static const float f[] = {587, 1162, 1931, 2874, 4210, 6350},
                         q[] = {9, 17, 21, 19, 13, 9};
      for (int i = 0; i < 6; i++) {
        drift[i] = clampf(drift[i] * .992f + nz() * .10f, -1, 1);
        chat[i] = damp(chat[i], .35f + .65f * uni(), 40, dt);
        fg[i].set(f[i] * (1 + .035f * drift[i]) * (.93f + .09f * in.grind),
                  q[i]);
      }
    }
    if (g[2] > 0) {
      fg[6].set(480 + 260 * in.grind, .9f);
      fg[7].set(1350 + 300 * in.grind, 1.1f);
      fg[8].set(3100, .8f);
    }
    fair.set(300 + 620 * g[3], .8f);
    // seams under the front and back trucks: ka-clack, at the spacing drawn on
    // the ground
    if (g[0] > .01f)
      for (int k = 0; k < 2; k++) {
        dist[k] = now.seam > 0 ? dist[k] + v * dt : 0;
        if (now.seam > 0 && dist[k] > next[k]) {
          dist[k] = std::min(dist[k] - next[k], .1f);
          float jt = id == 2 || id == 5 ? .5f : .04f;
          next[k] = now.seam * (1 + jt * nz());
          if (k == 0 && id != 2 && id != 5)
            dist[1] = next[1] - .43f;
          float am_ = now.hit * (.16f + .84f * sat(v / 8)) * (k ? .8f : 1) *
                      (.8f + .2f * nz());
          spawn(SX_JOINT, am_ * .46f, 0,
                now.tone * (.94f + .10f * uni()) * in.slow, (int)(uni() * n),
                -1, 0, true);
        }
      }
    const float rot = v / .173f / SR;
    for (int i = 0; i < n; i++) {
      float u = (i + 1) * inv, w = nz(), w2 = nz(), mono = 0;
      auto G2 = [&](int k) { return o[k] + (g[k] - o[k]) * u; };
      pink += (w - pink) * .22f;
      if (g[0] > 0) {
        float a = G2(0);
        wheel += rot;
        if (wheel > 1)
          wheel -= 1;
        if (uni() < .0045f + .0030f * v)
          grit[0] = nz();
        if (nz() > .985f)
          grit[1] = nz() * .6f;
        float gx = grit[0] + grit[1];
        grit[0] *= .55f;
        grit[1] *= .5f;
        float am_ = 1 + .16f * osc(wheel) + .07f * osc(wheel * 3 + .3f);
        float x = (fr[0].bp(w) * G.a0 * 1.9f + fr[1].bp(w2) * G.a1 +
                   fr[2].bp(w) * G.a2 * .8f +
                   (fr[3].bp(gx) * 1.5f + fr[4].bp(gx)) * G.grit * 1.7f) *
                  am_;
        float hs = fr[5].bp(w2) * .035f * a;
        mono += (x * .46f + hs) * a;
      }
      if (g[1] > 0) {
        slip = .985f * slip + .015f * w2;
        float x = (w * .55f + (nz() > .97f ? nz() * 2.2f : 0)) * (1 + 5 * slip),
              y = 0;
        static const float a[] = {.62f, .85f, .95f, .80f, .60f, .45f};
        for (int k = 0; k < 6; k++)
          y += fg[k].bp(x) * a[k] * chat[k];
        mono += (y * 1.15f + (w - pink) * .05f) * G2(1) * 1.0f;
      }
      if (g[2] > 0) {
        slip = .985f * slip + .015f * w2;
        if (nz() > .93f)
          grit[1] = nz() * 1.4f;
        grit[1] *= .72f;
        float x = (w * .6f + grit[1] * 1.3f) * (1 + 6 * slip);
        mono +=
            (fg[6].bp(x) * 1.25f + fg[7].bp(x) * .75f + fg[8].bp(x) * .22f) *
            G2(2) * .30f;
      }
      if (g[3] > 0)
        mono += fair.bp(w2) * G2(3) * .05f;
      send[i] += mono * .22f;
      nl[i] += mono;
      nr[i] += mono;
    }
  }

  // ---- water, steam and people that stand somewhere ----
  template <class E> void places(int n, E &ease) {
    const float dt = n / SR, inv = 1.f / n;
    float h0 = ease(g[4], in.hydrant, 8), f0 = ease(g[5], in.fountain, 8),
          s0 = ease(am.steam, in.steam, 6);
    ease(am.hydPan, in.hydrantPan, 8);
    ease(am.founPan, in.fountainPan, 8);
    ease(am.steamPan, in.steamPan, 8);
    if (uni() < (g[4] * 85 + g[5] * 120) * dt) {
      bool h = uni() * (g[4] + g[5]) < g[4];
      spawn(SX_DROP, (h ? .10f * g[4] : .17f * g[5]) * uni(),
            clampf(nz() * .5f + (h ? am.hydPan : am.founPan), -1, 1),
            .6f + 1.1f * uni());
    }
    if (g[4] + g[5] > .004f) {
      fw[0].set(1250, .5f);
      fw[1].set(1500, .5f);
      fw[2].set(3900, .6f);
      fw[3].set(4300, .6f);
      fw[4].set(230, .8f);
      fw[5].set(720, .7f);
      const float k5 = .8f + .2f * osc(lfo[0]),
                  hl = 1 - .6f * std::max(0.f, am.hydPan),
                  hr = 1 + .6f * std::min(0.f, am.hydPan),
                  fl = 1 - .6f * std::max(0.f, am.founPan),
                  fr_ = 1 + .6f * std::min(0.f, am.founPan);
      for (int i = 0; i < n; i++) {
        float u = (i + 1) * inv, w = nz(), w2 = nz(), h = h0 + (g[4] - h0) * u,
              f = (f0 + (g[5] - f0) * u) * k5, a = fw[0].bp(w),
              b = fw[1].bp(w2), c = fw[2].bp(w2), d = fw[3].bp(w),
              lo = fw[4].bp(w), md = fw[5].bp(w2);
        wl[i] += (a * .34f + c * .26f + lo * .32f) * h * .55f * hl +
                 (md * .20f + a * .16f + c * .05f) * f * .5f * fl;
        wr[i] += (b * .34f + d * .26f + lo * .32f) * h * .55f * hr +
                 (md * .20f + b * .16f + d * .05f) * f * .5f * fr_;
      }
    }
    if (am.steam > .002f) {
      fa[0].set(3300, .6f);
      fa[1].set(6900, .7f);
      float x[CH];
      for (int i = 0; i < n; i++) {
        float w = nz();
        x[i] = fa[0].bp(w) + .6f * fa[1].bp(w);
      }
      add(x, n, s0 * .10f, am.steam * .10f, am.steamPan, .1f, wl, wr);
    }
    // a burning car: flames fluttering, and seams and tyres that pop
    const float fg0 = ease(fireG, in.fire, 5);
    ease(fireP, in.firePan, 8);
    if (fireG > .002f) {
      ff[0].set(210, .8f);
      ff[1].set(2300 + 1400 * uni(), 1.2f);
      ff[2].set(780, .7f);
      float x[CH];
      for (int i = 0; i < n; i++) {
        const float w = nz();
        if (uni() < .0011f)
          spark = .5f + 1.5f * uni() * uni();
        spark *= .984f;
        pink += (w - pink) * .22f;
        x[i] = ff[0].bp(pink) *
                   (1.0f + .7f * osc(lfo[3] * 7 + osc(lfo[2] * 5) * .4f)) +
               ff[2].bp(w) * .10f + ff[1].bp(w * spark) * 1.1f;
      }
      add(x, n, fg0 * .42f, fireG * .42f, fireP, .15f, wl, wr);
    }
    // two people talking nearby: the same babble, each from another place in it
    for (int k = 0; k < 2; k++) {
      const auto &c = in.chat[k];
      bool same = c.key == talkKey[k];
      float a = ease(talk[k], same ? c.gain : 0, same ? 8 : 25);
      if (!same && talk[k] < .002f) {
        talkKey[k] = c.key;
        talkPan[k] = c.pan;
        one[k] = Weave(), one[k].T = 5;
        for (int j = 0; j < 2; j++)
          one[k].p[j] = (c.key * 7919 % 44100) * 4.0 + j * 9e4;
      }
      ease(talkPan[k], c.pan, 8);
      const Wave &b = babble[2 + (c.high ? 1 : 0)];
      if (talk[k] > .001f && talkUp.load(std::memory_order_acquire) &&
          b.size() > 9) {
        float x[CH];
        for (int i = 0; i < n; i++) {
          x[i] = one[k].get(b, in.slow, 3.5f, .04f, [&] { return uni(); });
        }
        add(x, n, a * in.room, talk[k] * in.room, talkPan[k], .15f, nl, nr);
        add(x, n, a * (1 - in.room), talk[k] * (1 - in.room), talkPan[k], .15f,
            wl, wr);
      }
    }
  }

  // ---- the city, the weather, the park, the river ----
  Band8 bedB[2];
  float bedP[2][8] = {}, sway[4] = {}, tap[2] = {}, frog[6] = {},
        frogT[6] = {.1f, .3f, .2f, .5f, .4f, .6f}, frogP[6] = {}, lapT = 1,
        lapE = 0, lapP = 0, lapV = 0, buzz = 0, cicT = 6, cicE = 0, cicP = 0,
        mowG = 0, mowP = 0, mowW = 0, lp3 = 0, fanP = 0, fanN = 0, fanG = 1,
        eBug[4] = {}, eRoom = 0;
  int lapN = 0;
  Motor mower;
  Weave many[2], one[2];
  // One insect. What a song is built of was measured on the recordings of
  // "Singing Insects of North America" (orthsoc.org/sina: 488, 489, 585, 543,
  // 584; none of them is in the game):
  //   spring field cricket, May to July: 4 pulses of 19 ms every 33 ms, a chirp
  //   every 0.4 s and very uneven, 4.9 kHz at 26 degrees fall field cricket,
  //   end of July to the frosts: 4 or 5 pulses of 26 ms every 46 ms, a chirp
  //   every 0.75 s, 4.7 kHz at 24 degrees snowy tree cricket, July to October:
  //   8 (or 5) soft pulses in groups of 2, 3 and 3, all animals in step, (F -
  //   40) / 13 chirps a second; 2.2 kHz at 18 degrees, 2.9 at 25 striped ground
  //   cricket: 9 pulses every 12 ms, twice a second, 7.4 kHz. Narrow-winged
  //   tree cricket: 71 pulses a second for some seconds, a breath, on again, 3
  //   kHz
  // Every pulse is a clean tone (second harmonic 30 to 37 dB down) that sinks a
  // little, and between the chirps there is nothing. Noise in its place, or a
  // dozen at once, is a cicada.
  enum { FIELD, SNOWY, GROUND, TRILL, NEAR = 6, CR = NEAR + 5 };
  struct Cricket {
    uint32_t key = 0;
    int kind = FIELD, n = 4;
    float own = 0, pan = 0, gain = 0, bout = 0, t = 0, next = 1, g = 0, ph = 0;
    bool on = true;
  } cr[CR];
  float beatT = 0;
  // Rain drop by drop: each a short tone of what it falls on. In a room those
  // on the pane, the sill and the roof, in a car on its lid, outdoors on what
  // is near him.
  struct Drop {
    float ph = 0, f = 0, e = 0, fade = 0, l = 0, r = 0, click = 0;
  } drop_[28];
  int dropAt = 0;
  void falls(float lo, float hi, float fade, float amp, float click);

  void drops(int n, float &gust_);

  // Crickets chirp by the warmth (Dolbear: the faster the warmer), a cicada
  // saws for a quarter of a minute on a hot afternoon, and in April the small
  // frogs peep in every ditch.
  template <class E> void insects(int n, E &ease) {
    const float dt = n / SR, T = in.temp,
                rate = clampf((1.8f * T - 8) / 37, .22f, 1.4f),
                quick = clampf(
                    (T + 3) / 28, .4f,
                    1.25f); // 1 at 25 degrees: chirps, and the wings within one
    float g0[4];
    bool any = false;
    for (int k = 0; k < 4; k++)
      g0[k] = ease(eBug[k], in.bug[k], .8f), any |= eBug[k] > 1e-5f;
    for (int k = 0; k < NEAR; k++)
      any |= in.singer[k].gain > 1e-5f || cr[k].g > .002f;
    if (!any)
      return;
    for (int k = 0; k < CR; k++) {
      Cricket &q = cr[k];
      float want = 0, side = q.pan;
      if (k < NEAR) {
        const auto &b = in.singer[k];
        if (b.key != q.key && q.g < .002f)
          q = {}, q.key = b.key, q.kind = b.kind,
          q.own = -.78f + .4f * ((float)(b.key >> 16 & 255) / 127.5f - 1),
          q.pan = side = b.pan, q.bout = 10 + 40 * uni(), q.t = 0,
          q.next = uni();
        if (b.key == q.key)
          want = b.gain, side = b.pan;
      } else {
        if (!q.key)
          q.key = k, q.kind = k == CR - 1 ? TRILL : FIELD, q.own = nz(),
          q.pan = side = q.kind == TRILL ? .2f : (k - NEAR - 1.5f) * .5f,
          q.on = uni() < .6f, q.bout = 20 * uni();
        want = q.kind == TRILL ? eBug[1] : eBug[0];
      }
      if ((q.bout -= dt) < 0)
        q.on = !q.on, q.bout = q.on       ? 15 + 60 * uni()
                               : k < NEAR ? 3 + 9 * uni()
                                          : 8 + 25 * uni();
      q.gain += (want - q.gain) * (1 - expf(-6 * dt)),
          q.pan += (side - q.pan) * (1 - expf(-12 * dt));
      q.g += ((q.on && want > 0 ? 1.f : 0.f) - q.g) *
             (1 - expf(-(want > 0 ? 2.5f : 14) * dt));
    }
    if (eBug[2] > 1e-5f && (cicT -= dt) < 0) {
      if (cicE <= 0)
        cicE = 1, cicP = nz() * .7f;
      cicT = 25 + 65 * uni();
    }
    if (cicE > 0)
      cicE = std::max(0.f, cicE - dt / 15);
    const float sing = cicE > 0 ? smooth(1, .6f, cicE) * smooth(0, .2f, cicE)
                                : 0; // one after the other: six seconds up, six
                                     // at the top, three down
    fc[1].set(5900, 3.5f), fc[2].set(7300, 5), fc[3].set(2950, 12);
    const float beat =
        rate * 37 / 13 /
        SR; // all snowy tree crickets of a neighbourhood keep one time
    float out[2][CH] = {};
    for (int k = 0; k < CR; k++) {
      Cricket &q = cr[k];
      if (q.g < .002f)
        continue;
      const bool snowy = q.kind == SNOWY;
      // spacing of the pulses and how long one lasts, in seconds; the note; how
      // much it sinks
      const float step = (q.kind == FIELD    ? in.spring ? .033f : .046f
                          : snowy            ? .016f
                          : q.kind == GROUND ? .0115f
                                             : .0141f) /
                         quick,
                  lasts = step * (q.kind == FIELD ? .68f
                                  : snowy         ? .95f
                                                  : .88f);
      const float f = q.kind == FIELD    ? (in.spring ? 4850 : 4650) +
                                               38 * (T - 25) + 260 * q.own
                      : snowy            ? 2880 + 68 * (T - 25) + 35 * q.own
                      : q.kind == GROUND ? 7500 + 60 * (T - 22) + 150 * q.own
                                         : 3000 + 60 * (T - 25);
      const float al = q.g * q.gain * (1 - std::max(0.f, q.pan) * .8f),
                  ar = q.g * q.gain * (1 + std::min(0.f, q.pan) * .8f),
                  lag = .012f * std::max(0.f, 1 + q.own),
                  back = k < NEAR ? .06f : .3f;
      float bt = beatT;
      for (int i = 0; i < n; i++) {
        if (snowy) {
          if ((bt += beat) >= 1)
            bt -= 1, q.n = uni() < .15f ? 5 : 8;
          q.t = bt / (beat * SR) - lag;
        } else if ((q.t += 1 / SR) >= q.next) {
          q.t = 0;
          const float u = uni();
          if (q.kind == FIELD)
            q.n = in.spring ? 3 + (u > .15f) + (u > .9f) : 4 + (u > .6f),
            q.next =
                (in.spring ? .29f + .16f * uni() + (uni() < .2f ? .4f : 0)
                           : .62f + .22f * uni() + (uni() < .08f ? .5f : 0)) /
                rate * (1 + .12f * q.own);
          else if (q.kind == GROUND)
            q.n = 9 + (u > .7f), q.next = (.36f + .13f * uni()) / rate;
          else
            q.n = (int)((2.5f + 3 * u) / step),
            q.next = q.n * step + .3f + 1.2f * uni();
          q.next = std::max(q.next, (q.n + 1) * step);
        }
        if (q.t < 0)
          continue;
        int p;
        float x;
        if (snowy) { // two, three and three
          const float w = step * 1.7f;
          float t = q.t;
          int first = 0, size = 2;
          while (first < q.n && t > (size - 1) * step + w)
            t -= (size - 1) * step + w, first += size, size = 3;
          const int j = std::min(size - 1, (int)(t / step));
          p = first + j, x = (t - j * step) / lasts;
        } else
          p = (int)(q.t / step), x = (q.t - p * step) / lasts;
        if (p >= q.n || x >= 1)
          continue;
        const float e =
            sinf(PI * x) * (q.kind == FIELD ? p == 0   ? .55f
                                              : p == 1 ? .85f
                                                       : 1.f
                            : q.kind == TRILL
                                ? sat(p / 12.f)
                                : .7f + .3f * sinf(PI * (p + .5f) / q.n));
        q.ph += f * (1 + (q.kind == FIELD ? .05f : .015f) * (.5f - x)) / SR,
            q.ph -= floorf(q.ph);
        const float s = (osc(q.ph) + .02f * osc(2 * q.ph)) * e;
        out[0][i] += s * al, out[1][i] += s * ar,
            send[i] += s * q.gain * q.g * back;
      }
    }
    beatT += beat * n, beatT -= floorf(beatT);
    const float inv = 1.f / n;
    for (int i = 0; i < n; i++) {
      const float u = (i + 1) * inv;
      const auto G = [&](int k) { return g0[k] + (eBug[k] - g0[k]) * u; };
      float l = out[0][i], r = out[1][i];
      if (sing > 0) {
        buzz += 92 / SR, buzz -= floorf(buzz);
        const float x = nz(), s = (fc[1].bp(x) + .6f * fc[2].bp(x)) *
                                  (.35f + .65f * fabsf(osc(buzz))) * sing *
                                  G(2) * 4.6f;
        l += s * (1 - cicP), r += s * (1 + cicP);
      }
      if (eBug[3] > 1e-5f) {
        const float g = G(3);
        for (int k = 0; k < 6; k++) {
          if ((frogT[k] -= 1 / SR) < 0)
            frogT[k] = .35f + .75f * uni();
          const float t = frogT[k];
          if (t > .16f)
            continue;
          frogP[k] += (2750 + 70 * k + 190 * (1 - t / .16f)) / SR,
              frogP[k] -= floorf(frogP[k]);
          const float s = osc(frogP[k]) * sinf(PI * t / .16f) * g * .9f;
          (k & 1 ? r : l) += s, (k & 1 ? l : r) += s * .45f;
        }
        const float s = fc[3].bp(nz()) * g * 5; // and hundreds further off
        l += s, r += s * .9f;
      }
      wl[i] += l, wr[i] += r;
    }
  }
  template <class E> void air(int n, E &ease) {
    const float inv = 1.f / n, dt = n / SR;
    Amb &a = am;
    const float cr0 = ease(a.crowd, in.crowd, 2.5f),
                fa0 = ease(a.fall, in.fall, 7), ro0 = ease(a.roof, in.roof, 5);
    ease(a.water, in.water, 1.2f), ease(a.rain, in.rain, 1);
    ease(a.crowdPan, in.crowdPan, 3);
    gustT -= dt;
    if (gustT < 0) {
      gustT = 1.5f + 5 * uni();
      gust = uni();
    }
    roll2 += (gust - roll2) * (1 - expf(-.9f * dt));
    const float gs = (.35f + .9f * roll2) * (.35f + .9f * roll2) * 1.3f;
    // what comes from all over the city never stands still: it swells and sinks
    // by a few dB, each side and each half of the notes by itself, and never
    // the same way twice
    const float hold = expf(-dt / 2.6f),
                kick = 2.0f * sqrtf(1 - hold * hold) * 1.73f;
    float mod[4];
    for (int k = 0; k < 4; k++)
      sway[k] = sway[k] * hold + nz() * kick,
      mod[k] = Oct::up(clampf(sway[k], -5, 5) - .5f);
    float p[2][8];
    for (int e = 0; e < 2; e++) {
      for (int k = 0; k < 8; k++)
        p[e][k] = in.bed[e][k] * mod[e * 2 + (k > 3)] + in.gusts[e][k] * gs,
        bedP[e][k] += (p[e][k] - bedP[e][k]) * (1 - expf(-9 * dt));
      bedB[e].to(bedP[e], n);
    }
    const float whole = am.sub;
    ease(am.sub, subE * in.subway, 3);
    fa[2].set(72, 1.4f);
    fa[3].set(190, .8f);
    const bool sub = whole + am.sub > .002f, rn = a.rain > .002f,
               rf = a.roof > .002f, wt = a.water > .002f, wd = a.fall > .002f;
    if (wd) {
      fa[13].set(230 + 260 * roll2 + 700 * a.fall, .9f);
      fa[14].set(420 + 200 * roll2 + 1500 * a.fall, .8f);
    }
    const float dp0 = ease(a.deep, in.deep, .7f);
    // Still water at a bank: every few seconds a small wave of two to five soft
    // drops, never in a beat, and a trickle at the stones when he stands right
    // there
    if (wt && a.water > .02f) {
      if ((lapT -= dt) < 0)
        lapT = .5f - 5.5f * logf(uni() + .01f), lapN = 2 + (int)(3.9f * uni()),
        lapP = nz() * .8f, lapV = .4f + .6f * uni();
      if (lapN > 0 && (lapE -= dt) < 0)
        lapE = .05f + .16f * uni(), lapN--,
        spawn(SX_DROP,
              volFor(SX_DROP, 41) * a.water * lapV * (.4f + .6f * uni()),
              clampf(lapP + nz() * .15f, -1, 1), .34f + .34f * uni());
      if (uni() < 1.6f * a.water * a.water * dt)
        spawn(SX_DROP, volFor(SX_DROP, 33) * uni(), nz() * .6f,
              .7f + .9f * uni());
    }
    if ((rn || in.pane > .01f) &&
        uni() < (in.room > .5f ? 1.1f * in.pane : 5 * a.rain) * lull * dt)
      spawn(SX_DROP, .012f * uni() * uni() * a.rain, nz(), .7f + 1.2f * uni());
    // it comes in waves, harder and softer within half a minute
    if ((lullT -= dt) < 0)
      lullT = 3 + 9 * uni(), lullTo = .3f + 1.5f * uni() * uni() + .3f * uni();
    lull += (lullTo - lull) * (1 - expf(-.45f * dt));
    if (rn || rf || in.pane > .01f)
      drops(n, lull);
    for (int i = 0; i < n; i++) {
      const float u = (i + 1) * inv, w = nz(), w2 = nz(), c = nz();
      auto R2 = [&](float p, float q) { return p + (q - p) * u; };
      pink += (w - pink) * .22f;
      brown = brown * .991f + w * .05f;
      float l = bedB[0](.6f * c + .8f * w), r = bedB[1](.6f * c + .8f * w2);
      if (sub) {
        float s = (fa[2].bp(brown) * .40f + fa[3].bp(brown) * .16f) *
                  R2(whole, am.sub);
        l += s;
        r += s;
      }
      if (a.deep + dp0 >
          .001f) { // two tones that are not quite one, and their octave
        static const float hz[] = {55, 55.4f, 110.3f}, g_[] = {.5f, .42f, .16f};
        float s = 0;
        for (int k = 0; k < 3; k++)
          deepP[k] += hz[k] / SR, deepP[k] -= floorf(deepP[k]),
              s += osc(deepP[k]) * g_[k];
        s *= R2(dp0, a.deep) * .075f;
        l += s;
        r += s;
      }
      if (wd) {
        const float q = R2(fa0, a.fall) * .36f;
        l += fa[13].bp(w) * q;
        r += fa[14].bp(w2) * q * .9f;
      }
      wl[i] += l;
      wr[i] += r;
    }
    insects(n, ease);
    // somebody's lawn mower three gardens on, or after a snowfall his blower
    const float mw0 = ease(mowG, in.mow, 1.2f);
    if (mowG > 1e-5f && tuned_.load(std::memory_order_acquire)) {
      float x[CH] = {};
      mowW = clampf(mowW * .9996f + nz() * .02f, -1, 1);
      const float rpm = 2850 + 170 * mowW, at = 1 / mowLoud;
      mower.run(MOWER, x, n, rpm, rpm, .5f, at, at, in.slow);
      ease(mowP, in.mowPan, .6f);
      for (int i = 0; i < n; i++)
        lp3 += (x[i] - lp3) * .16f, x[i] = lp3 * 1.6f;
      add(x, n, mw0, mowG, mowP, .4f, wl, wr);
    }
    // the crowd's murmur, wide
    if (a.crowd > .002f && talkUp.load(std::memory_order_acquire) &&
        babble[0].size() > 9) {
      const float pl = 1 - .5f * std::max(0.f, a.crowdPan),
                  pr = 1 + .5f * std::min(0.f, a.crowdPan), k = in.room;
      for (int i = 0; i < n; i++) {
        const float v = cr0 + (a.crowd - cr0) * (i + 1) * inv,
                    x = many[0].get(babble[0], in.slow, 1.6f, .5f,
                                    [&] { return uni(); }) *
                        v,
                    y = many[1].get(babble[1], in.slow, 1.6f, .5f, [&] {
                      return uni();
                    }) * v;
        wl[i] += x * pl * (1 - k), wr[i] += y * pr * (1 - k);
        nl[i] += x * pl * k,
            nr[i] += y * pr * k; // in a room those one hears are in it too
        send[i] += (x + y) * .10f;
      }
    }
    // a helicopter crosses now and then; the one of the police stays
    if (heliE > 0)
      heliE -= dt;
    const float hu = heliE / 22,
                by = heliE > 0 ? powf(sinf(PI * sat(hu)), 2) *
                                     (in.town ? .022f : .055f * in.core)
                               : 0,
                rg0 = rotG;
    const bool law = in.rotor > by;
    rotG += ((law ? in.rotor : by) - rotG) * (1 - expf(-5 * dt));
    if (rotG > .0008f) {
      ease(rotP,
           law ? in.rotorPan : clampf((hu - .5f) * 1.6f * heliP, -.9f, .9f), 5);
      ease(rotD, law ? in.rotorDop : in.slow, 5);
      ease(rotN, law ? in.rotorNear : .1f, 3);
      float x[CH];
      copter(x, n);
      add(x, n, rg0, rotG, rotP, .16f, wl, wr);
    }
    // and a siren somewhere across town
    if (farE > 0) {
      const float T = in.town ? 34 : 17;
      farE -= dt;
      float u = farE / T,
            s = in.town ? powf(sinf(PI * sat(u)), 2) * ampOf(45) * 1.6f *
                              (.4f + .6f * in.core)
                        : powf(sinf(PI * sat(u)), 2) * .012f * in.core;
      float x[CH];
      for (int i = 0; i < n; i++) {
        farW += (in.town ? .21f : .17f) / SR, farW -= floorf(farW);
        const float w = in.town ? farW < .62f ? smooth(0, .62f, farW)
                                              : 1 - smooth(.62f, 1, farW)
                                : .5f + .5f * osc(farW);
        farP +=
            (in.town ? 560 + 640 * w : 780 + 330 * (2 * w - 1)) * in.slow / SR;
        farP -= floorf(farP);
        farL += (tanhf(1.8f * osc(farP)) - farL) *
                .16f; // the treble stays behind on the way
        x[i] = farL;
      }
      add(x, n, s, s, farS + .5f * (u - .5f), 1.6f, wl, wr);
    }
  }
  float mineL[CH], mineR[CH];
  bool mineOn = false;
  struct {
    uint32_t key = 0;
    float gain = 0, pan = 0, open = 0, dull = 0, dop = 1, a = 0, b = 0, c = 0;
    Svf hi, mid;
  } lc;
  // Bass comes through the sheet metal, the rest only where a window is down.
  void theirs(int n);

  Weigh ear, ear2;
  float quiet = 1e-4f, held_ = 1e-4f, lift = 0, liftG = 1;
  float lull = 1, lullTo = 1, lullT = 3, roofHit = 0, farW = 0, farL = 0,
        farS = -.35f;
  // Two blades slapping the air a dozen times a second, a tail rotor that
  // buzzes and a turbine that whines. Far away only the slap is left.
  void copter(float *x, int n);

  // ---- things that happen by chance: distant horns, birds, trains, trouble
  // ----
  void chance(float dt);

  // ---- traffic, sirens ----
  void vehicles(int n);

  // ---- boom box and car radio ----
  template <class E> void tunes(int n, E &ease) {
    const float inv = 1.f / n;
    ease(sPan, in.boomPan, 9);
    ease(sTape, in.tape, 7);
    ease(sCut, lerp(.16f, .72f, sat(in.boom)), 6);
    const int SN =
                  songUp.load(std::memory_order_acquire) ? (int)song.size() : 0,
              st = station.load(std::memory_order_relaxed);
    const float dk = 1.9f * (1 - .7f * (1 - duck));
    const float b0 = ease(g[6], music ? in.boom : 0.f, 5);
    const float th0 = ease(themeG, music ? in.theme : 0.f, 1.6f);
    const bool box = (g[6] > 0 || themeG > .001f) && SN > 4;
    // turning the dial: a burst of static and a whistle that slides away
    if (st != heard) {
      heard = st;
      if (in.radio > .02f)
        tuneE = 1;
      mGain = 0;
      gone[0] += was[0];
      gone[1] += was[1];
    }
    const float r0 = ease(am.radio, st == ST_OFF ? 0 : in.radio, 7), t0 = tuneE;
    tuneE = std::max(0.f, tuneE - n / SR / .6f);
    ease(am.radioPan, in.radioPan, 8);
    ease(am.radioDull, in.radioDull, 6);
    const bool set = am.radio > .001f || r0 > .001f;
    if (in.fuzz > 0 ||
        am.fuzz >
            .001f) { // the station comes and goes, each time for less long
      ease(am.fuzz, in.fuzz, 4);
      if ((fuzzT -= n / SR) < 0) {
        const bool lost = fuzzW < .5f && uni() < .15f + am.fuzz;
        fuzzW = lost ? .55f + .45f * uni() : .35f * am.fuzz * uni();
        fuzzT = lost ? .04f + .9f * am.fuzz * uni()
                     : .03f + .8f * (1 - am.fuzz) * uni();
      }
    } else
      fuzzW = fuzzG = am.fuzz = 0;
    float bl[CH], br[CH];
    if (box || (set && st == ST_TAPE)) {
      fm[0].set(
          (themeG > .01f || (st == ST_TAPE && set) ? .72f : sCut) * 14000 + 700,
          .6f);
      fm[1].set(95, .7f);
      fm[2].set(2600, .8f);
      for (int i = 0; i < n; i++) {
        int p = (int)pos;
        float f = (float)(pos - p), a = song[p], b = song[(p + 1) % SN];
        pos += Tape::SR / SR * sTape;
        if (pos >= SN)
          pos -= SN;
        float m = fm[1].hp(fm[0].lp(a + (b - a) * f));
        bl[i] = m + fm[2].bp(m) * .30f;
      }
    }
    if (box)
      for (int i = 0; i < n; i++) {
        float m = bl[i] * (b0 + (g[6] - b0) * (i + 1) * inv) * .225f * dk;
        wl[i] += m * (1 - .6f * std::max(0.f, sPan));
        wr[i] += m * (1 + .6f * std::min(0.f, sPan));
        send[i] += m * .16f;
      }
    if (box && themeG > .001f)
      for (int i = 0; i < n; i++) {
        const float m =
            bl[i] * (th0 + (themeG - th0) * (i + 1) * inv) * .36f * dk;
        nl[i] += m;
        nr[i] += m;
        send[i] += m * .10f;
      }
    if (!set) {
      if (st == ST_OFF)
        am.radio = 0;
      was[0] = was[1] = 0;
      return;
    }
    if (st == ST_TAPE) {
      if (!SN)
        return;
      memcpy(br, bl, sizeof(float) * n);
    } else
      radio->read(bl, br, n, sTape);
    mineOn = true, memcpy(mineL, bl, sizeof(float) * n),
    memcpy(mineR, br, sizeof(float) * n);
    const float a = 1 - expf(-TAU * 16000 * powf(.018f, am.radioDull) / SR),
                pl = 1 - .7f * std::max(0.f, am.radioPan),
                pr = 1 + .7f * std::min(0.f, am.radioPan),
                wide = 1 - sat(am.radioDull * 3);
    fb[1].set(75, .7f);
    fb[2].set(75, .7f);
    fb[3].set(3400, .7f);
    const bool out = in.radioDull > .01f;
    for (int i = 0; i < n; i++) {
      mGain += (1 - mGain) * .0004f;
      float v = (r0 + (am.radio - r0) * (i + 1) * inv) *
                (st == ST_TAPE ? .42f : .50f) * dk,
            l = was[0] = bl[i] * mGain, r = was[1] = br[i] * mGain;
      l += gone[0];
      r += gone[1];
      gone[0] *= .985f;
      gone[1] *= .985f;
      if (t0 > 0) {
        float e = t0 + (tuneE - t0) * (i + 1) * inv;
        e = sinf(PI * sat(e));
        tuneP += (400 + 2600 * e * e) / SR;
        tuneP -= floorf(tuneP);
        float s = (fb[3].bp(nz()) * .5f + .10f * osc(tuneP)) * e;
        l = l * (1 - e) + s;
        r = r * (1 - e) + s;
      }
      if (fuzzW + fuzzG > .001f) {
        fuzzG += (fuzzW - fuzzG) * .01f;
        const float s = fb[3].bp(nz()) * .22f * fuzzG +
                        (uni() < .0012f * fuzzG ? nz() * .5f : 0);
        l = l * (1 - fuzzG) + s;
        r = r * (1 - fuzzG) + s;
      }
      l = fb[1].hp(l);
      r = fb[2].hp(r);
      if (wide < 1) {
        float m = (l + r) * .5f;
        l = m + (l - m) * wide;
        r = m + (r - m) * wide;
      }
      rl1[0] += (l - rl1[0]) * a;
      rl1[1] += (rl1[0] - rl1[1]) * a;
      rr1[0] += (r - rr1[0]) * a;
      rr1[1] += (rr1[0] - rr1[1]) * a;
      l = rl1[1] * v * pl;
      r = rr1[1] * v * pr;
      if (out) {
        wl[i] += l;
        wr[i] += r;
        send[i] += (l + r) * .1f;
      } else {
        nl[i] += l;
        nr[i] += r;
      }
    }
  }

  // ---- one-shots ----
  void shots(int n);
};
// ---- the game's side of the sound
// -------------------------------------------- Runs on the main thread. Every
// sound the simulation asks for is written into a diary with its time and
// place; once a picture the new entries are placed around the camera and handed
// to the mixer (45h_ears). A replay reads the same entries again at its own
// pace.
struct Audio : Mixer {
  enum Where { AT_HERO, AT_PLACE, AT_SCREEN, AT_RUN }; // AT_RUN: sfx is a Run
  struct Note {
    float t = 0;
    vec3 p;
    float vol = 0, pan = 0, pitch = 1;
    int16_t sfx = 0;
    int8_t where = 0;
    int16_t clip = -1; // SX_VOICE: which
    uint32_t who = 0;  // and who says it: whatever he said before ends there
  };
  enum {
    NOTES = 2048
  }; // AT_SCREEN: menus and money, no place in the world and not part of a
     // replay
  std::vector<Note> note = std::vector<Note>(NOTES);
  long notes = 0, told = 0;
  std::vector<std::thread> crew;
  std::atomic<int> job{0}, left{1};
  bool begun = false;
  int serial = 0;
  float tuned = -99, genMs = 0; // tuned: when the dial was last touched

  // Sounds the player makes himself, or that belong to the screen. Volume 1 is
  // loud.
  void play(int sfx, float vol = 1, float pan = 0, float pitch = 1);

  // Sounds that happen somewhere. vol is how loud it is from a few steps away;
  // distance, direction, walls and the time sound takes to arrive are worked
  // out here.
  void at(int sfx, vec3 p, float vol = 1, float pitch = 1);

  void voice(int clip, vec3 p, float vol, float pitch,
             uint32_t who); // vol 1: he shouts
  // Something that goes on: say it every tick as long as it does. amount: how
  // fast or how hard, 0 .. 1. A few times a second it goes into the diary, so a
  // replay and a clip have it too.
  void run(int kind, vec3 p, float amount);

  Note said[24];
  // A footfall at speed v on a kind of ground.
  enum { STONES = 100, LEAVES }; // grounds that only the ear knows
  static int underfoot(vec3 p, int surf);

  void step(int surf, bool wet, float v);

  static int stepSfx(int surf, bool wet);

  void jot(const Note &q);
  void push(const Ev &e);

  // The dial. Station 0 is off, the last one is the skate tape.
  std::string stationName() const;
  std::string stationStyle() const;

  int prevStation() const;

  // At the wheel. k: 0..4 straight to one of the first five, 5 the one before,
  // 6 off, or back on where it was.
  void dialTo(int k);

  int lastOn = -1;
  int nextStation() const;

  void tune(int st);

  int heardSt = -1; // what was on in the car that drove by, when, and what it
                    // said the song was
  float heardT = -99;
  std::string heardSong;
  // The set of that car: which station it needs, 0 none. One line at the most,
  // and none that his own set has already.
  void theirsTo(int st);

  bool pocket = false; // the little radio of gear.h is on
  // The B key: the next station at the wheel, or on foot with a radio in his
  // pocket; the tape on or off anywhere else.
  void button();

  // Hands the work of making every sound to a few threads and returns at once;
  // each kind can be heard as soon as it is done.
  void prepare();

  void make(int k);

  std::atomic<int> halves{0};
  float cost[SX_N] = {};
  std::chrono::steady_clock::time_point born;
  // Many people talking at once (two loops, one for each ear) and one person
  // talking to another (a low and a high voice). The words are nonsense.
  // Fourteen at once out of what the voices of voices.h can say.
  bool realMurmur(int half);

  static void even(Wave &w);

  void murmur(int half);

  bool settled() const;
  void join();

  void render(float *L, float *Rr, int n);

  // offline: waits for the sounds to be made
#ifndef PORTED
  static OSStatus cb(void *self, AudioUnitRenderActionFlags *,
                     const AudioTimeStamp *, UInt32, UInt32 n,
                     AudioBufferList *io) {
    if (io->mNumberBuffers < 2) {
      for (UInt32 i = 0; i < io->mNumberBuffers; i++)
        memset(io->mBuffers[i].mData, 0, io->mBuffers[i].mDataByteSize);
      return noErr;
    }
    ((Audio *)self)
        ->Mixer::render((float *)io->mBuffers[0].mData,
                        (float *)io->mBuffers[1].mData, (int)n);
    return noErr;
  }
  // Tells an output unit where the samples come from and what they look like.
  // The unit converts them to whatever the device runs at, also when the player
  // plugs in something else.
  bool wire(AudioUnit u) {
    AURenderCallbackStruct rc = {cb, this};
    AudioStreamBasicDescription f = {
        SR,
        kAudioFormatLinearPCM,
        (UInt32)kAudioFormatFlagsNativeFloatPacked |
            (UInt32)kAudioFormatFlagIsNonInterleaved,
        4,
        1,
        4,
        2,
        32,
        0};
    return !AudioUnitSetProperty(u, kAudioUnitProperty_SetRenderCallback,
                                 kAudioUnitScope_Input, 0, &rc, sizeof rc) &&
           !AudioUnitSetProperty(u, kAudioUnitProperty_StreamFormat,
                                 kAudioUnitScope_Input, 0, &f, sizeof f);
  }
#endif
  void start();

  void stop();

  ~Audio() { stop(); }
};
extern Audio snd;
// ---- the ears
// ---------------------------------------------------------------- Once a
// picture this looks at the Snap on screen and writes down what can be heard
// from the camera: which engines, how far, behind which walls, what the place
// sounds like. It reads the live world only for things that do not move, so a
// replay sounds as it looks.
extern vec3 gLoudAt; // where his own radio can be heard by those on the
                     // pavement, and when that was
extern float gLoudT;
struct Ears {
  struct Track {
    uint32_t gen = 0;
    vec3 p, v;
    float acc = 0, load = 0, rpm = 0, crank = 0, pedal = 0, skid = 0,
          scrape = 0, wall = 0, block = 0, score = 0, d = 0, sp = 0, still = 0,
          lean = 0, dB = 0;
    Oct road;      // at the ear, by octave
    float eng = 0; // the same for the engine, amplitude
    int gear = 0, horn = 0;
    bool seen = false, shift = false, current = false;
  }; // skid, scrape: fed by the diary, they die away by themselves. wall: 1
     // when something solid stands between. horn: 1 heard, -1 left out, 0
     // silent. still: seconds at rest, lean: seconds of this honk, a long one
     // is a stuck horn and always heard
  struct Person {
    int id = -1, pose = 0;
    float ph = 0, quiet = 0, cry = -1;
  }; // cry: seconds until a frightened person finds his voice, so a crowd does
     // not scream as one
  Track tr[VEH_MAX];
  Person who[NPC_N];
  float lastT = -1, wall[6] = {60, 60, 60, 60, 60, 60}, street = .8f,
        strokeT = 0, screamT = 0, dive = 0;
  int tick = 0, look_ = 0, ground = 0, radioCar = -1, wasIn = -1;
  uint32_t radioGen = 0;
  int dial[VEH_MAX] = {};
  uint32_t dialGen[VEH_MAX] = {};
  bool mute = false, rode = false, wasReplay = false;
  vec3 eye, right{0, 0, 1}, lastPos;
  Rng r{606};
  // Some sounds are rationed. A few horns, voices and wings are a city; forty a
  // minute from the same six samples are a machine. rate: per second; urgent
  // ones may run into debt.
  struct Ration {
    float n, most, rate;
    void fill(float dt);
    bool take(float urgent = 0);

  } horns{2, 2, .28f}, voices{3, 3, .55f}, wings{1, 1, .06f}, sparks{2, 2, 5},
      bangs{4, 4, 9};
  Audio::Note lately[8];
  int late = 0;
  float busy = 0, airWall = 0, copT = 4;
  bool title = false, away = false;
  vec3 airP, airV; // busy: how much has just gone off; the more, the less each
                   // new bang adds
  struct Spot {
    float g = 0, pan = 0;
  } near_[3], works;
  float grate = 0, water = 0, height = 0, indoors = 0, under_ = 0;
  Roads roads;
  float strike = 0, mowT = 70, mowG = 0, mowS = 0;
  int strikes = 0, wasHour = -1, bellAt = -1, bellSfx = 0;
  std::vector<vec3> tower;
  bool looked = false;
  float dt_ = 0, now_ = 0, fresh = 0;
  bool rp_ = false;
  uint32_t seated =
      0; // the bus he rides in; none in a replay, which is seen from outside
  // 1 while it falls, less by the hour after: it is driven on, packed and
  // thaws, and then it swallows less.
  static float newSnow();

  int site = -1;

  static float fall(float d, float ref);
  float pan(vec3 p, float soft = 3) const;

  float hidden(vec3 p) const;

  // What the thing itself gives off, in dBA ten metres away, at volume 1 where
  // the game says how hard; 0: not of this list, see reach().
  static float life(int s);

  // Loud things are pressed together, or everything else would have to be a
  // whisper: from 78 dBA on two thirds of what is more is left out.
  static float pressed(float dB);
  // How far a one-shot carries, in metres to half its loudness.
  static float reach(int s);

  // Turns one entry of the diary into something to play.
  void tell(const Audio::Note &q, const Snap &s, float slow, bool rp);

  struct Spoke {
    vec3 p;
    float till = -1;
  } spoke[8]; // who is saying a line just now: he does not mumble or scream
              // over it
  int spokeAt = 0;
  bool speaks(vec3 p) const;

  // A vehicle's state from two pictures of it. Cars on rails have no engine of
  // their own, so they get a gearbox here.
  void drive(Track &t, const VehS &v, float dt);

  struct Going {
    Audio::Note q{-9, {}, 0, 0, 1, -1, 0};
    uint32_t key = 0;
    float wall = 0;
  } going[24];
  uint32_t goings = 0;
  // Machines and blades, the four loudest of them. Trains go into the bed of
  // the place, see outdoors().
  void runs(Scene &o, const Snap &s, float cold);

  Scene last; // what was handed over most recently, for tests
  void hear(const Snap &s, vec3 from, vec3 look, bool rp, bool paused,
            float rate, const std::function<bool(int)> &woman);

  void rides(Scene &o, const Snap &s, bool own, bool rp, float slow,
             float cold);

  static constexpr float msq =
      3.1623e-10f; // from power in dB to the mean square of a sample:
                   // 10^(-FULL_DB / 10)
  // What he drives himself. From behind it, it sounds as it does in the street,
  // but the engine a little nearer and the tyres a little further off than they
  // are: a driver hears his motor through the body of the car. On the seat the
  // body keeps out the treble and booms, 58 dBA at 50 km/h and 69 at 100, and
  // the wind comes with the cube of the speed.
  void ownCar(RideIn &q, const Track &t, const VehS &c, bool radio);

  static bool onBridge(vec3 p);

  // Feet, voices and the murmur of everybody around.
  void people(Scene &o, const Snap &s, float dt, float slow, bool own,
              const std::function<bool(int)> &woman);

  // Somebody with his radio on so loud that the street has it too. Few do; more
  // of them on warm days, when the windows are down. Which station: what people
  // in such a car listen to.
  static float loudShare; // tests set it
  static int taste(uint32_t h, int kind);

  uint32_t loudGen = 0;
  float loudT = 0;
  void louds(Scene &o, const Snap &s, bool own, bool rp, float slow,
             float cold);

  int loudSt = 0;
  float loudTurn = 0, loudSince = 0;

  // The helicopter of the police, a car on fire, and the voices in a patrol
  // car's radio.
  void overhead(Scene &o, const Snap &s, float dt, float slow, bool own,
                float cold);

  // What the place itself sounds like.
  static bool roofed(vec3 p);

  // a lid, a deck or a canopy overhead
  void place(Scene &o, const Snap &s, bool brd, float cold);

  // Between four walls: a lid close overhead and something solid on nearly
  // every side.
  void within(Scene &o, vec3 p);

  static float ampSum(const float (&e)[8]);

  // What the place sounds like without anybody near: the far roads, and all
  // that hums and blows in a town.
  void outdoors(Scene &o, vec3 p, int moving, float cold);

  // The old churches have a bell that strikes the hour from eight in the
  // morning to nine at night, and all of those ring for a while on Sunday
  // before the service.
  void ring(int times);

  void towers();

  void bells(const Snap &s);

  // The crickets one can count. The ground is laid out in squares of 12 m, and
  // lots drawn for the night say in which of them one sits, so he is still
  // there when somebody comes back, and turns with the head. Whoever walks up
  // to him silences him; when it has been still for a while he goes on.
  struct {
    uint32_t key = 0;
    vec3 p;
    int kind = 0;
    float shy = 0;
  } bug_[6];
  void singers(Scene &o, const Snap &s, float field, float tree, float low,
               float cold);

  // On a dry summer's day somebody mows; when it has snowed somebody blows his
  // drive free. One at a time, some gardens on, for a minute or two.
  void mowers(Scene &o, const Snap &s, float cold);

  // City packs have no districts to look things up by: what is built, planted
  // and wet around the ear is taken from the map itself.
  struct {
    float
        core = .5f,
        folk = .02f, green = .1f, shore = 300, wet = 0, soft = .3f, built = .5f,
        packed = .3f,
        yard =
            0; // soft: share of the ground that is not paved. built: how
               // closely houses stand. packed: how white the road is in winter
  } around;
  void surroundings(vec3 p);

  // The slower questions: grates, hydrants, building sites. A few times a
  // second is enough.
  void survey(vec3 p);

  // The set in the player's car: loud at the wheel, muffled through the doors
  // when he has got out.
  void wireless(Scene &o, const Snap &s, bool own, bool rp);
};
extern Ears ears;
