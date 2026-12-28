#pragma once
// ============================================================================
//  2b. WEATHER
//     The one place that decides which sky there is; everybody else reads gEnv.
//     With others it is the sky over the real London, told by the server. Alone
//     it follows from date and hour, so that a day is the same day after
//     loading: spells of some hours, dry and wet, as the month has them. The
//     option Weather comes before that, and the pink glasses before everything.
//     Only in a city pack; New York keeps the sky its story was built for.
// ============================================================================
       vec3 breeze(float hour, int day, float now);  // cycling.h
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
  int still = 0;      // for scripts: 1 dry, with the ground of the season, 2 whatever they have set
  enum Option { COMES, CLEAR, RAIN, FOG };

  // ---- alone ----
  static float noise(double t, uint32_t seed);









  static float turn(int day, float k);
  // The mean of the month in London, warmest at three, no two days alike.
  static float usual(int day, float hour);
  static float winter(int day);  // from Christmas to the first of March: then it always lies
  static Sky spell(int day, float hour);












  // How deep it lies, in cm: what has fallen in the last four weeks and has not melted.
  static float depth(int day, float hour);













  // Share of the water on a road that goes in an hour: twenty minutes for all of it in the sun of July, an hour and a half on a grey day in fall, most of a night
  // near freezing. wind: at head height, m/s.
  static float drying(const Sky &s, float up, float wind);



  // How fast tracks in the snow go, 1: in five minutes of play. Slowly on a cold still day, sooner in wind, sun and thaw, soonest while it falls.
  static float fading();



  static float damp(const Sky &s);
  // How wet the road is after so many hours of this sky: rain fills it in some minutes. Never above what a shower of that strength leaves, unless it was wetter before.
  static float soak(float wet, const Sky &s, float up, float wind, float hours);



  // Alone all of it follows from the spells: what the last day and a half has left on the road.
  static float left(int day, float hour);









  Sky alone(int option, bool calm) const;









  static Sky old(int option);






  static Sky july();





  // Ice where no snow lies. Follows from the sky of this moment and from what is wet, without a memory of its own, so it melts as it came. In a shared world wet differs with the hour one came;
  // there only what the server says counts, and all stand on the same ice: how wet it is (from an older server: what falls), what thaws out of the snow by day, and fog that freezes to the road.
  static void freeze(float wet);










  // Once a picture, after date and season. rosy: he has the pink glasses on. calm: the first minutes of a new game, and the title.
  void step(float dt, int option, bool rosy, bool calm);
































};
extern  Weather weather;
