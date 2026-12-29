// ============================================================================
//  2b. WEATHER
//     The one place that decides which sky there is; everybody else reads gEnv.
//     With others it is the sky over the real London, told by the server. Alone
//     it follows from date and hour, so that a day is the same day after
//     loading: spells of some hours, dry and wet, as the month has them. The
//     option Weather comes before that, and the pink glasses before everything.
//     Only in a city pack; New York keeps the sky its story was built for.
// ============================================================================
static vec3 breeze(float hour, int day, float now);  // cycling.h
struct Weather {
  struct Sky {
    float fall = 0, white = 0;  // how hard it rains or snows, and whether it is snow
    float fog = 0, cloud = 0;
    float lies = 0;             // snow on the ground
    float temp = 10;
    float wind = 14;            // km/h at the airport, only from the server
    float wet = -1;             // how wet the roads are, told by the server; below 0: an older one that does not know
  };
  Sky real;           // over London, see Net::sky
  Sky is;             // on its way to what it should be
  float wet = 0;
  float heard = 0;    // how wet it was in the shared world when he was last there, and when that was
  double heardAt = -1e9;
  bool jump = true;   // at once: he has just come here, or slept, or turned the calendar
  double was = 0;
  int season = -1;
  bool swept = false; // he races, see rivals.h: a dry track under a clear sky whatever the weather, or nobody could race from November to April
  int still = 0;      // for scripts: 1 dry, with the ground of the season, 2 whatever they have set
  enum Option { COMES, CLEAR, RAIN, FOG };

  // ---- alone ----
  static float noise(double t, uint32_t seed) {  // smooth, 0 .. 1
    const double f = floor(t);
    const auto at = [&](long long k) {
      uint64_t h = (uint64_t)k * 0x9e3779b97f4a7c15ull ^ (uint64_t)seed * 0xc2b2ae3d27d4eb4full;
      h = (h ^ h >> 30) * 0xbf58476d1ce4e5b9ull, h = (h ^ h >> 27) * 0x94d049bb133111ebull;
      return (float)((h ^ h >> 31) >> 40) / 16777216.f;
    };
    const float u = (float)(t - f);
    return lerp(at((long long)f), at((long long)f + 1), u * u * (3 - 2 * u));
  }
  static float turn(int day, float k) { return cosf(TAU * (Env::yearDay(day) - k) / 365.f); }
  // The mean of the month in London, warmest at three, no two days alike.
  static float usual(int day, float hour) { return 8.2f - 13.2f * turn(day, 21) + 9 * (noise(day + hour / 24., 5) - .5f) + 4 * cosf(TAU * (hour - 15) / 24); }
  static float winter(int day) { return smooth(.72f, .90f, turn(day, 30)); }  // from Christmas to the first of March: then it always lies
  static Sky spell(int day, float hour) {
    const double h = day * 24. + hour;
    Sky o;
    const float storm = .62f * noise(h / 8, 1) + .38f * noise(h / 3.1, 2), from = .66f - .03f * turn(day, 330);  // November is the greyest
    const float falls = smooth(from, from + .10f, storm);
    o.fall = falls * lerp(.3f, .95f, noise(h / 5, 3));
    o.cloud = smooth(from - .30f, from - .02f, storm);
    o.temp = usual(day, hour) - 2 * o.cloud * smooth(8, 12, hour) * smooth(20, 16, hour);
    if (falls > 0) o.temp += (o.temp > 1 ? std::max(o.temp, 2.f) - o.temp : 0) * falls;
    o.white = o.temp < 1;
    o.fog = (1 - falls) * smooth(.70f, .86f, noise(h / 7, 4)) * smooth(3, 5, hour) * smooth(10.5f, 8, hour) * (1 - .8f * smooth(.2f, .9f, -turn(day, 21)));
    return o;
  }
  // How deep it lies, in cm: what has fallen in the last four weeks and has not melted.
  static float depth(int day, float hour) {
    static long was = -1;
    static float d = 0;
    const long step = day * 8L + (long)(hour / 3);
    if (step == was) return d;
    was = step, d = 0;
    for (long s = step - 8 * 28; s <= step; s++) {
      const int q = (int)(s / 8);
      const Sky w = spell(q, (float)(s % 8) * 3);
      d += w.white > .5f ? w.fall * 2.2f : 0;
      d = std::max(d - std::max(0.f, w.temp) * (.14f + .3f * w.fall) - .03f, 5 * winter(q));
    }
    return d;
  }
  // Share of the water on a road that goes in an hour: twenty minutes for all of it in the sun of July, an hour and a half on a grey day in fall, most of a night
  // near freezing. wind: at head height, m/s.
  static float drying(const Sky &s, float up, float wind) {
    const float warm = s.temp > 0 ? .24f + .046f * s.temp : .24f * smooth(-14, 0, s.temp) + .03f;
    return warm * (1 + 1.7f * std::max(0.f, up) * (1 - s.cloud)) * (.6f + .4f * std::min(wind, 3.f)) * (1 - .8f * sat(s.fog));
  }
  // How fast tracks in the snow go, 1: in five minutes of play. Slowly on a cold still day, sooner in wind, sun and thaw, soonest while it falls.
  static float fading() {
    const float up = std::max(0.f, gEnv.sunAt(gEnv.day, gEnv.hour).y), wind = len(breeze(gEnv.hour, gEnv.day, 0));
    return .50f + .10f * std::min(wind, 5.f) + .8f * up * (1 - sat(gEnv.cloud)) + .5f * sat(gEnv.temp / 4) + 3.2f * sat(gEnv.rain);
  }
  static float damp(const Sky &s) { return sat(s.fall * 1.25f); }
  // How wet the road is after so many hours of this sky: rain fills it in some minutes. Never above what a shower of that strength leaves, unless it was wetter before.
  static float soak(float wet, const Sky &s, float up, float wind, float hours) {
    const float to = damp(s);
    return wet < to ? std::min(to, wet + 9 * hours) : std::max(to, wet - drying(s, up, wind) * hours);
  }
  // Alone all of it follows from the spells: what the last day and a half has left on the road.
  static float left(int day, float hour) {
    float wet = 0;
    for (float back = 36; back > 0; back -= .25f) {
      float h = hour - back;
      int d = day;
      while (h < 0) h += 24, d--;
      wet = soak(wet, spell(d, h), gEnv.sunAt(d, h).y, len(breeze(h, d, 0)), .25f);
    }
    return wet;
  }
  Sky alone(int option, bool calm) const {
    if (!gTown.on) return old(option);
    Sky o = spell(gEnv.day, gEnv.hour);
    o.lies = sat((depth(gEnv.day, gEnv.hour) - .5f) / 3.5f);
    if (o.lies > .5f) o.temp = std::min(o.temp, 2.5f);
    if (calm) o.fall = o.fog = 0, o.cloud = std::min(o.cloud, .25f);
    if (option) o.fall = option == RAIN ? .85f : 0, o.fog = option == FOG ? .75f : 0, o.cloud = option == RAIN ? 1 : option == FOG ? .5f : .1f;
    if (option == RAIN && o.lies > .5f) o.white = 1, o.temp = std::min(o.temp, .9f);
    return o;
  }
  static Sky old(int option) {
    Sky o;
    o.lies = o.white = gEnv.season == Env::WINTER;
    o.temp = o.lies > 0 ? -3.f : gEnv.season == Env::SUMMER ? 24 : 12;
    o.fall = option == RAIN ? .85f : 0, o.fog = option == FOG ? .75f : 0;
    return o;
  }
  static Sky july() {
    Sky o;
    o.cloud = .12f, o.temp = lerp(19, 26, 1 - gEnv.night());
    return o;
  }

  // Ice where no snow lies. Follows from the sky of this moment and from what is wet, without a memory of its own, so it melts as it came. In a shared world wet differs with the hour one came;
  // there only what the server says counts, and all stand on the same ice: how wet it is (from an older server: what falls), what thaws out of the snow by day, and fog that freezes to the road.
  static void freeze(float wet) {
    Env &e = gEnv;
    e.water = wet;
    if (!gTown.on) {
      e.ice = {};
      return;
    }
    const float water = std::max({wet, .6f * smooth(0, .2f, e.snow), .4f * smooth(.2f, .7f, e.fog)}), k = smooth(.08f, .45f, water);
    e.ice = vec3{smooth(1.3f, -.8f, e.temp), smooth(0, -3, e.temp), .75f * smooth(-2.5f, -9, e.temp)} * k;  // a bridge has cold air below it too; salt keeps water from freezing, down to some degrees
  }

  // Once a picture, after date and season. rosy: he has the pink glasses on. calm: the first minutes of a new game, and the title.
  void step(float dt, int option, bool rosy, bool calm) {
    if (rosy) gEnv.season = Env::SUMMER;
    gEnv.rose = rosy;
    const double now = gEnv.day * 24. + gEnv.hour, hours = std::max(0., now - was);
    if (fabs(now - was) > .15 || season != gEnv.season) jump = true;
    was = now, season = gEnv.season;
    if (swept) {
      gEnv.rain = gEnv.white = gEnv.fog = gEnv.snow = gEnv.wet = 0, gEnv.cloud = .2f, gEnv.temp = 14, jump = true;  // jump: afterwards all of it is there again
      return freeze(0);
    }
    if (still > 1) return freeze(gEnv.wet);
    if (still) {
      gEnv.snow = gEnv.white = gEnv.season == Env::WINTER;
      gEnv.temp = usual(gEnv.day, gEnv.hour), gEnv.ice = {};
      return;
    }
    const Sky to = rosy ? july() : gEnv.live ? real : alone(option, calm);
    const auto go = [&](float &v, float w, float k) { v = jump ? w : v < w ? std::min(w, v + k * dt) : std::max(w, v - k * dt); };
    if (is.fall < .02f) is.white = to.white;  // what falls changes over while nothing does
    go(is.white, to.white, .05f);
    go(is.fall, to.fall, .06f), go(is.fog, to.fog, .03f), go(is.cloud, to.cloud, .04f), go(is.lies, to.lies, .02f), go(is.temp, to.temp, .2f);
    is.wind = to.wind;
    const float up = gEnv.sunAt(gEnv.day, gEnv.hour).y, wind = gEnv.live ? is.wind / 14 : len(breeze(gEnv.hour, gEnv.day, 0));
    if (!gTown.on)
      go(wet, damp(is), wet < damp(is) ? .05f : .015f);
    else if (!jump)
      wet = soak(wet, is, up, wind, (float)hours);
    else if (!gEnv.live)
      wet = option || calm || rosy ? damp(is) : left(gEnv.day, gEnv.hour);
    else  // the server tells of now alone: what he has seen here himself before the line broke, else as if it had been like this
      wet = std::max(damp(is), now - heardAt < 6 && now > heardAt ? heard - drying(is, up, wind) * (float)(now - heardAt) : 0.f);
    if (gEnv.live && !rosy && real.wet >= 0) jump ? wet = real.wet : wet += clampf(real.wet - wet, -.01f * dt, .01f * dt);  // both dry by the same rule, so this is little
    if (gEnv.live) heard = wet, heardAt = now;
    jump = false;
    gEnv.rain = is.fall, gEnv.white = is.white, gEnv.fog = is.fog, gEnv.cloud = is.cloud, gEnv.snow = is.lies, gEnv.temp = is.temp, gEnv.wet = wet;
    freeze(!gEnv.live || rosy ? wet : real.wet >= 0 ? real.wet : damp(is));
  }
};
static Weather weather;
