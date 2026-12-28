#pragma once
// ============================================================================
//  7b. NOISE IN DECIBELS
//     How loud things are in life, so that the mixer (audio.h) need not guess.
//     Sources give off power by octave; distance, air, soft ground and walls
//     take from it what they take outdoors; the far roads of the whole city are
//     added up from the map. Road vehicles: Directive (EU) 2015/996 (CNOSSOS),
//     table F-1. Air and ground: ISO 9613, parts 1 and 2.
// ============================================================================
struct Oct { // power in the octaves 63 Hz .. 8 kHz, 1 is 0 dB
  enum { N = 8 };
  float v[N] = {};
  static float up(float dB);
  static float down(float p);
  static Oct of(const float (&dB)[N], float more = 0);

  void add(const Oct &q, float k = 1);

  Oct times(float k) const;

  float loud() const;

  float dBA() const;
  Oct at(float dBA_) const; // the same colour, that loud
};
static constexpr float FULL_DB = 95; // dBA of a sound whose mean square is 1
float ampOf(float dB);

vec3 breeze(float hour, int day, float now); // cycling.h

extern float gHush; // how much of what is far off fresh snow swallows, 0 .. 1,
                    // see Ears::newSnow

// ---- what vehicles give off ----
struct HotSpot { // a fire to be heard, filled by fire.h
  vec3 p;
  float k;
};
extern std::vector<HotSpot> gHot;
struct Din {
  enum Class { CAR, VAN, LORRY, BIKE, PEDAL };
  static Class of(int kind);

  // Tyres on the road, power by octave. wet, snow (driven, on the road), loose
  // (gravel, grass): 0 .. 1
  static Oct tyres(Class c, float v, float wet, float snow, float loose);

  // The engine, all octaves together, in dBA: the sum of table F-1 at 50 km/h
  // where it runs as it does there, and what is known of idling and of full
  // throttle.
  static float engine(int kind, float rev, float load);

  static const Oct &motorColour(bool heavy);

  // ---- on the way to the ear ----
  // Share of the power that arrives, d metres off over ground of which `soft`
  // is grass (snow: up to 1.6). Not the direction, not what stands between.
  static Oct arrives(float d, float soft);

  static Oct behind(float k);

  static Oct snowed(float d);

  static Oct both(const Oct &a, const Oct &b);
};
// What a train gives off; where one is, trains.h says with Audio::run().
struct TrainDin {
  static const Oct &wheel();

  static const Oct &engine();

  // What of it arrives at the ear, 1 the loudness 15 m off. wide: a whole train
  // gives way with the distance like a line, half as fast.
  static Oct heard(const Oct &o, float d, float soft, bool wide);
};
// Some traffic goes by current. Only as long as somebody else drives it: he who
// takes one finds an engine, a gauge and a tank, which is all the game has.
extern float gCurrent; // that share of the newer ones; tests change it
bool byCurrent(int kind, uint32_t gen);

// ---- the roads of the city, as far as they can be heard ----
// Goes round the tiles about the ear, one or two a picture, and adds up what
// the traffic of every road gives off, by the hour. What is nearer than FAR0 is
// left to the cars one sees.
float townTraffic(float h, int day); // traffic.h
struct Roads {
  static constexpr float FAR0 = 140, FAR1 = 260; // from here on, in full
  enum { R = 6, SIDE = 2 * R + 1, BINS = 64 };
  Oct side[4], sum[4]; // from east, west, south and north. sum: of the round
                       // that is under way
  float highway =
      0; // for tests: share of the last round that came from highways, dBA
  int at = 0, tx = 1 << 30, tz = 0;
  bool ready = false;
  Oct give[6], go[BINS];
  static float binOf(float d); // 100 m .. 3 km
  // Vehicles a day on one lane, by rank. Estimated from what roads of each kind
  // usually carry; the counts of the City were not to be had (its server was
  // down).
  static float daily(int rank);

  static float hourly(int rank, float h, int day);

  static float lorries(int rank, float h, int day);
  void begin(vec3 p, float soft, float built);

  void round(vec3 p, float soft, float built, int tiles);

  void tile(int a, int b, vec3 p);
};

// ---- a noise with any eight octaves, for the audio thread ----
// White noise through eight pairs of band filters side by side; the octaves are
// given as mean squares and move slowly.
struct Band8 {
  enum { N = 8 };
  float a1[N], a2[N], a3[N], unit[N], s1[N] = {}, s2[N] = {}, u1[N] = {},
                                      u2[N] = {}, g[N] = {}, dg[N] = {};
  static constexpr float K = 1 / 1.15f;
  // Neighbours meet almost in opposite phase, so every second one is turned
  // over: added as they are, they cut a hole of 20 dB between each two octaves,
  // and all wind and tyres hiss through a comb.
  Band8() {
    for (int i = 0; i < N; i++) {
      const float f = 62.5f * (1 << i), t = tanf(PI * f / 44100);
      a1[i] = 1 / (1 + t * (t + K)), a2[i] = t * a1[i], a3[i] = t * a2[i];
      unit[i] =
          .53f *
          sqrtf(3 * 44100 / 2.f /
                (PI / 4 * f *
                 K)); // the noise has a mean square of 1/3. .53: as loud (dBA)
                      // as it was with those holes, which is how the town was
                      // balanced, within 1 dB; only wind over open ground,
                      // nearly all bass, is 4.5 dBA softer, and nights were
                      // approved by ear like that. Without it 5 to 6 dB more
    }
  }
  void to(const float *power, int n, float more = 1);

  float operator()(float x);
};
