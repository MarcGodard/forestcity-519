// ============================================================================
//  7b. NOISE IN DECIBELS
//     How loud things are in life, so that the mixer (audio.h) need not guess.
//     Sources give off power by octave; distance, air, soft ground and walls
//     take from it what they take outdoors; the far roads of the whole city are
//     added up from the map. Road vehicles: Directive (EU) 2015/996 (CNOSSOS),
//     table F-1. Air and ground: ISO 9613, parts 1 and 2.
// ============================================================================
struct Oct {  // power in the octaves 63 Hz .. 8 kHz, 1 is 0 dB
  enum { N = 8 };
  float v[N] = {};
  static float up(float dB) { return powf(10, dB * .1f); }
  static float down(float p) { return 10 * log10f(p + 1e-9f); }
  static Oct of(const float (&dB)[N], float more = 0) {
    Oct o;
    for (int i = 0; i < N; i++) o.v[i] = up(dB[i] + more);
    return o;
  }
  void add(const Oct &q, float k = 1) {
    for (int i = 0; i < N; i++) v[i] += q.v[i] * k;
  }
  Oct times(float k) const {
    Oct o = *this;
    for (float &x : o.v) x *= k;
    return o;
  }
  float loud() const {  // the sum as the ear weighs it (A)
    static const float a[N] = {.0024f, .0245f, .138f, .479f, 1, 1.318f, 1.259f, .776f};
    float s = 0;
    for (int i = 0; i < N; i++) s += v[i] * a[i];
    return s;
  }
  float dBA() const { return down(loud()); }
  Oct at(float dBA_) const { return times(up(dBA_) / std::max(1e-9f, loud())); }  // the same colour, that loud
};
static constexpr float FULL_DB = 95;  // dBA of a sound whose mean square is 1
static float ampOf(float dB) { return powf(10, (dB - FULL_DB) * .05f); }

static vec3 breeze(float hour, int day, float now);  // cycling.h

static float gHush = 0;  // how much of what is far off fresh snow swallows, 0 .. 1, see Ears::newSnow

// ---- what vehicles give off ----
struct HotSpot {  // a fire to be heard, filled by fire.h
  vec3 p;
  float k;
};
static std::vector<HotSpot> gHot;
struct Din {
  enum Class { CAR, VAN, LORRY, BIKE, PEDAL };
  static Class of(int kind) {
    return kind == VK_BMX ? PEDAL : VEH[kind].cls == VC_CAR ? kind == VK_TRUCK || kind == VK_BUS || kind == VK_PUMPER || longNose(kind) || kind == VK_TRAILER || armoured(kind) ? LORRY : kind == VK_VAN ? VAN : CAR : BIKE;
  }
  // Tyres on the road, power by octave. wet, snow (driven, on the road), loose (gravel, grass): 0 .. 1
  static Oct tyres(Class c, float v, float wet, float snow, float loose) {
    static const float A[3][8] = {{79.7f, 85.7f, 84.5f, 90.2f, 97.3f, 93.9f, 84.1f, 74.3f}, {84, 88.7f, 91.5f, 96.7f, 97.4f, 90.9f, 83.8f, 80.5f}, {87, 91.7f, 94.1f, 100.7f, 100.8f, 94.3f, 87.1f, 82.5f}},
                       B[3][8] = {{30, 41.5f, 38.9f, 25.7f, 32.5f, 37.2f, 39, 40}, {30, 35.8f, 32.6f, 23.8f, 30.1f, 36.2f, 38.3f, 40.1f}, {30, 33.5f, 31.3f, 25.4f, 31.8f, 37.1f, 38.6f, 40.6f}},
                       // water hisses out from under the tread, snow swallows the treble and stones crunch
                       W[8] = {0, 0, 0, 0, 1.5f, 5, 9, 10}, S[8] = {0, 1, 0, -3, -7, -8, -7, -6}, L[8] = {0, 3, 5, 6, 3, 4, 7, 8};
    Oct o;
    if (v < .3f || c >= BIKE + 1) return o;
    const int k = c == BIKE ? 0 : (int)c;
    const float s = log10f(std::max(v, 1.f) * 3.6f / 70), slow = smooth(.3f, 3, v);
    for (int i = 0; i < 8; i++) o.v[i] = Oct::up(A[k][i] + B[k][i] * s + W[i] * wet * (1 - snow) + S[i] * snow + L[i] * loose - (c == BIKE ? 5 : 0)) * slow;
    return o;
  }
  // The engine, all octaves together, in dBA: the sum of table F-1 at 50 km/h where it runs as it does there, and what is known of idling and of full throttle.
  static float engine(int kind, float rev, float load) {
    const Class c = of(kind);
    static const float idle[] = {70, 76, 86, 78, 0}, most[] = {97, 100, 106, 106, 0};
    const float more = kind == VK_STOCK ? 27 : kind == VK_MUSCLE || kind == VK_CHOPPER ? 6 : kind == VK_SPORT ? 4 : kind == VK_PICKUP ? 2 : kind == VK_TANK ? 14 : kind == VK_LAV ? 6 : kind == VK_PLANE ? 22 : armoured(kind) ? 8 : 0;
    const float r = powf(sat(rev), .7f);
    return idle[c] + more + (most[c] - idle[c]) * sat(r * (.55f + .45f * load) + .12f * load);
  }
  static const Oct &motorColour(bool heavy) {
    static const Oct o[2] = {Oct::of({94.5f, 87, 85.8f, 83.6f, 81.9f, 84.6f, 81, 73.8f}).at(0), Oct::of({104.4f, 99.7f, 100.3f, 99.6f, 98.7f, 94.5f, 89.9f, 83.9f}).at(0)};
    return o[heavy];
  }

  // ---- on the way to the ear ----
  // Share of the power that arrives, d metres off over ground of which `soft` is grass (snow: up to 1.6). Not the direction, not what stands between.
  static Oct arrives(float d, float soft) {
    static const float air[8] = {.0001f, .0004f, .001f, .0019f, .0037f, .0097f, .0328f, .117f};  // dB a metre at 10 degrees and 70% of humidity
    d = std::max(d, 1.f);
    const float g = std::max(0.f, 4.8f - 2.4f / d * (17 + 300 / d)) * soft, k = -20 * log10f(d) - 8;
    static const float low[8] = {.2f, .7f, 1.4f, 1.6f, 1.2f, .9f, .8f, .8f};  // most of it is lost where the wave off the ground cancels the other
    Oct o;
    for (int i = 0; i < 8; i++) o.v[i] = Oct::up(k - air[i] * d - g * low[i]);
    return o;
  }
  static Oct behind(float k) {  // a wall between, k 0 .. 1: low notes come round the corner
    static const float t[8] = {5, 6, 7, 9, 12, 14, 17, 19};
    Oct o;
    for (int i = 0; i < 8; i++) o.v[i] = Oct::up(-t[i] * k);
    return o;
  }
  static Oct snowed(float d) {  // loose snow is the best soft wall there is: little is left of the treble a street further on
    static const float t[8] = {2, 4, 6, 8, 11, 14, 16, 18};
    const float k = d <= 0 ? 0 : gHush * (.35f + .65f * smooth(4, 70, d));
    Oct o;
    for (int i = 0; i < 8; i++) o.v[i] = k > 0 ? Oct::up(-t[i] * k) : 1;
    return o;
  }
  static Oct both(const Oct &a, const Oct &b) {
    Oct o;
    for (int i = 0; i < 8; i++) o.v[i] = a.v[i] * b.v[i];
    return o;
  }
};
// What a train gives off; where one is, trains.h says with Audio::run().
struct TrainDin {
  static const Oct &wheel() {  // freight on jointed track, 15 m off, 40 km/h
    static const Oct o = Oct::of({78, 78, 79, 81, 80, 77, 71, 63}).at(82);
    return o;
  }
  static const Oct &engine() {
    static const Oct o = Oct::of({94, 93, 88, 84, 80, 75, 68, 58}).at(84);
    return o;
  }
  // What of it arrives at the ear, 1 the loudness 15 m off. wide: a whole train gives way with the distance like a line, half as fast.
  static Oct heard(const Oct &o, float d, float soft, bool wide) {
    const Oct a = Din::arrives(std::max(d, 5.f), soft), b = Din::arrives(15, 0);
    Oct q;
    for (int i = 0; i < 8; i++) q.v[i] = o.v[i] * a.v[i] / b.v[i] * (wide ? std::max(1.f, std::min(d, 250.f) / 15) : 1);
    return q;
  }
};
// Some traffic goes by current. Only as long as somebody else drives it: he who takes one finds an engine, a gauge and a tank, which is all the game has.
static float gCurrent = .11f;  // that share of the newer ones; tests change it
static bool byCurrent(int kind, uint32_t gen) { return (kind == VK_CROSS || kind == VK_SALOON || kind == VK_HATCH) && gen * 2654435761u >> 16 < 65536 * gCurrent; }

// ---- the roads of the city, as far as they can be heard ----
// Goes round the tiles about the ear, one or two a picture, and adds up what the traffic of every road gives off, by the hour. What is nearer than FAR0 is left to the cars one sees.
static float townTraffic(float h, int day);  // traffic.h
struct Roads {
  static constexpr float FAR0 = 140, FAR1 = 260;  // from here on, in full
  enum { R = 6, SIDE = 2 * R + 1, BINS = 64 };
  Oct side[4], sum[4];  // from east, west, south and north. sum: of the round that is under way
  float highway = 0;    // for tests: share of the last round that came from highways, dBA
  int at = 0, tx = 1 << 30, tz = 0;
  bool ready = false;
  Oct give[6], go[BINS];
  static float binOf(float d) { return log2f(std::max(d, 100.f) / 100) * 13; }  // 100 m .. 3 km
  // Vehicles a day on one lane, by rank. Estimated from what roads of each kind usually carry; the counts of the City were not to be had (its server was down).
  static float daily(int rank) {
    static const float n[] = {15000, 6000, 6500, 3500, 900, 260};
    return n[std::max(0, std::min(5, rank))];
  }
  static float hourly(int rank, float h, int day) {  // share of the day in this hour. A highway goes on at night, with lorries
    const float t = townTraffic(h, day) / 12;
    return rank < 2 ? .72f * t + .28f / 24 : t;
  }
  static float lorries(int rank, float h, int day) { return rank < 2 ? std::min(.6f, .13f / 24 / hourly(rank, h, day)) : rank < 4 ? .03f : .008f; }
  void begin(vec3 p, float soft, float built) {
    const float h = gEnv.hour, snow = sat(gEnv.snow), wet = gEnv.wet;
    static const float kmh[] = {104, 80, 58, 54, 48, 38};
    for (int k = 0; k < 6; k++) {
      const float v = kmh[k] / 3.6f * (1 - .15f * snow), n = daily(k) * hourly(k, h, gEnv.day) / 3600 / v, l = lorries(k, h, gEnv.day), quiet = std::max(k > 1 ? snow : .3f * snow, gHush);
      give[k] = Oct();
      give[k].add(Din::tyres(Din::CAR, v, wet, quiet, 0), n * (1 - l)), give[k].add(Din::tyres(Din::LORRY, v, wet, quiet, 0), n * l);
      give[k].add(Din::motorColour(false), n * (1 - l) * Oct::up(88)), give[k].add(Din::motorColour(true), n * l * Oct::up(100));
    }
    for (int b = 0; b < BINS; b++) {
      const float d = 100 * exp2f(b / 13.f), house = -10 * built * (1 - expf(-d / 260));  // rows of houses let through what comes over the roofs and between them
      go[b] = Din::both(Din::arrives(d, soft + .6f * snow), Din::snowed(d)).times(Oct::up(house));
    }
    (void)p;
  }
  void round(vec3 p, float soft, float built, int tiles) {
    if (!gTown.on) return;
    if (!ready) tiles = SIDE * SIDE - at;
    for (; tiles > 0; tiles--) {
      if (at == 0) tx = gTown.ix(p.x), tz = gTown.iz(p.z), begin(p, soft, built);
      const int a = tx + at % SIDE - R, b = tz + at / SIDE - R;
      if (a >= 0 && b >= 0 && a < gTown.nx && b < gTown.nz) tile(a, b, p);
      if (++at < SIDE * SIDE) continue;
      at = 0;
      for (int i = 0; i < 4; i++) side[i] = sum[i], sum[i] = Oct();
      ready = true;
    }
  }
  void tile(int a, int b, vec3 p) {
    const bool out = abs(a - tx) > 3 || abs(b - tz) > 3;  // that far off only highways and main roads count
    for (int id : gTown.roadsIn[(size_t)b * gTown.nx + a]) {
      const TownRoad &r = gTown.road[id];
      if (r.tunnel() || (out && r.rank > 2)) continue;
      const Oct &g = give[std::max(0, std::min(5, r.rank))];
      const float lanes = (float)(r.fwd + r.back);
      for (size_t i = 0; i + 1 < r.p.size(); i++) {
        const vec3 s = r.p[i], e = r.p[i + 1];
        const float L = len(flat(e - s));
        const int n = std::max(1, (int)(L / 45));
        for (int k = 0; k < n; k++) {
          const vec3 q = lerp(s, e, (k + .5f) / n);
          if (gTown.ix(q.x) != a || gTown.iz(q.z) != b) continue;  // a road over the edge is in both tiles
          const float dx = q.x - p.x, dz = q.z - p.z, d2 = dx * dx + dz * dz;
          if (d2 < FAR0 * FAR0) continue;
          const float d = sqrtf(d2), w = L / n * lanes * smooth(FAR0, FAR1, d);
          const Oct &t = go[std::min((int)BINS - 1, (int)binOf(d))];
          Oct &x = sum[dx > 0 ? 0 : 1], &z = sum[dz > 0 ? 2 : 3];
          const float wx = w * dx * dx / d2, wz = w * dz * dz / d2;
          for (int j = 0; j < 8; j++) {
            const float y = g.v[j] * t.v[j];
            x.v[j] += y * wx, z.v[j] += y * wz;
          }
        }
      }
    }
  }
};

// ---- a noise with any eight octaves, for the audio thread ----
// White noise through eight pairs of band filters side by side; the octaves are given as mean squares and move slowly.
struct Band8 {
  enum { N = 8 };
  float a1[N], a2[N], a3[N], unit[N], s1[N] = {}, s2[N] = {}, u1[N] = {}, u2[N] = {}, g[N] = {}, dg[N] = {};
  static constexpr float K = 1 / 1.15f;
  // Neighbours meet almost in opposite phase, so every second one is turned over: added as they are, they cut a hole of 20 dB between each two octaves, and all wind and tyres hiss through a comb.
  Band8() {
    for (int i = 0; i < N; i++) {
      const float f = 62.5f * (1 << i), t = tanf(PI * f / 44100);
      a1[i] = 1 / (1 + t * (t + K)), a2[i] = t * a1[i], a3[i] = t * a2[i];
      unit[i] = .53f * sqrtf(3 * 44100 / 2.f / (PI / 4 * f * K));  // the noise has a mean square of 1/3. .53: as loud (dBA) as it was with those holes, which is how the town was balanced, within 1 dB; only wind over open ground, nearly all bass, is 4.5 dBA softer, and nights were approved by ear like that. Without it 5 to 6 dB more
    }
  }
  void to(const float *power, int n, float more = 1) {  // where every octave is after n samples
    for (int i = 0; i < N; i++) dg[i] = (sqrtf(std::max(0.f, power[i]) * more) * unit[i] - g[i]) / n;
  }
  float operator()(float x) {
    float y = 0;
    for (int i = 0; i < N; i++) {
      float v3 = x - s2[i], v1 = a1[i] * s1[i] + a2[i] * v3, v2 = s2[i] + a2[i] * s1[i] + a3[i] * v3;
      s1[i] = 2 * v1 - s1[i], s2[i] = 2 * v2 - s2[i];
      v3 = v1 * K - u2[i], v1 = a1[i] * u1[i] + a2[i] * v3, v2 = u2[i] + a2[i] * u1[i] + a3[i] * v3;
      u1[i] = 2 * v1 - u1[i], u2[i] = 2 * v2 - u2[i];
      g[i] += dg[i];
      y += i & 1 ? -v1 * K * g[i] : v1 * K * g[i];
    }
    return y;
  }
};
