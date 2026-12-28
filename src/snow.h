#pragma once
// ============================================================================
//  SNOW UNDER THE WHEELS
//     What lies on the ground in winter, wheel by wheel: how it holds and how
//     it drags. Follows from the map, the day and the weather alone, so that
//     everybody in one world stands on the same snow. The banks behind the
//     kerbs are built in kit_shops.inc, the tyres are in crash.h, how traffic
//     takes it is in traffic.h.
// ============================================================================
struct Snow {
  enum Kind : uint8_t { BARE, SALTED, PACKED, TRODDEN, DEEP, GLAZED };
  struct Feel {
    float grip = 1, drag = 0;  // of what a dry road gives; share of the load on the wheel
    Kind kind = BARE;
    bool white() const;
    int surf() const;  // for marks and what is thrown up
  };
  static bool lies();
  static float share();  // so that nobody loses his grip at once when it begins to lie

  // ---- the road at a place. Asked for by every wheel in every tick, so it is remembered by squares of 2 m ----
  enum { STOPS = 16, DECK = 32, HOLLOW = 64 };  // STOPS: where everybody brakes before a crossing; HOLLOW: where water gathers
  struct Level {
    int top = PACKED, low = PACKED;  // two roads where a bridge passes over another
    float deck = NONE;               // what lies lower than this is under the bridge
  };
  static constexpr float NONE = -1e4f;
  static const Level &level(float x, float z);










  static int road(float x, float z, float y = 1e9f);




  static Level survey(vec2 p);






























  static float over(const TownRoad &r, vec2 p);









  // ---- ice. In patches of some metres, up to a third of the ground: on bridges, where cars stop, in hollows. The shader draws it by the same formula, see iceAt() in renderer.h ----
  static float glaze(float x, float z);
  // How far it has formed on bridges, on roads, on salted roads. Under snow that lies wheels polish it, where salt does not get at it.
  static vec3 frozen();


  static bool icy();  // ice without snow
  static vec3 kept(int road);




  static bool sheltered(float x, float z, float y);





  static  bool rink ;  // for scripts: ice all over
  static float ice(float x, float z, float y = 1e9f);











  static float slip(float kg);




  // What ice leaves of the grip of a road without snow.
  static float black(float x, float z, int surf, float kg, float y = 1e9f);




  // How a driver takes a road: nobody sees the ice, but all know where it forms first.
  static float care(const TownRoad &r);



  // The squares around the camera for the shader, a few in every picture, the nearest first. Nothing to do where nothing freezes.
  static void chart(vec3 eye);
































  // surf: what the map says lies there, dry: how that holds in summer, on: it was built there (Ground::id), kg: weight of the vehicle.
  // Friction on winter tyres: wet and salted .6, packed .33, loose .3, ice .13, against .95 dry.
  static Feel at(float x, float z, int surf, float dry, bool on, float kg, float y = 1e9f);





































  // ---- what the plough has pushed over the kerb ----
  static float bank(float x, float z);

































  // ---- a footprint. right: which foot; scale: of the walker ----
  static bool foot(vec3 p, float yaw, bool right, float scale);















  // ---- those who are only moved along: traffic, other players. Two tracks behind the rear wheels, and what the wheels throw up ----
  static void trail(Vehicle &c);


































};
