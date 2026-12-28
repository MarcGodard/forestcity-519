#pragma once
// ============================================================================
//  11b'. REPAIR GARAGES
//     Real garages of a city pack that work as in life: things of type
//     "garage" in tools/cities/<name>.json, built by kit_garage.inc. In opening
//     hours the doors are up; a customer drives into a free bay, pays by the
//     damage and leaves with a sound car. They are honest people: a stolen car
//     is turned away, and nothing else is on offer.
//     Every other garage stays a shop with "a" on its door, see shopping.h.
// ============================================================================
struct Garages {
  std::vector<std::vector<float>> up;  // how far each door is open, 0..1
  int at = -1;                         // where a car is being seen to
  uint32_t gen = 0, done = 0;          // which one; the last that was
  long due = 0;                        // paid when the work is done
  float t = 0, look = 0;
  int struck = 0;
  static constexpr float WORK = 6;  // seconds

  static bool open(const Kit::Garage &g);
  static std::string clock(int h);
  static std::string hours(const Kit::Garage &g);
  // Ontario, 2026: an hour in the shop is 120 dollars; parts and the glass, lamps, doors and wheels that are gone; 13 percent tax. No charge for a look.
  static long price(const Vehicle &c);





  static bool hurt(const Vehicle &c);
  static vec3 in(const Kit::Garage &g, const Kit::Garage::Bay &b, vec3 p);  // x: out of the door

  // Out of hours a door stays up while he is in there or under it, while his car is, and while any car stands in the doorway.
  static bool held(const Kit::Garage &g, const Kit::Garage::Bay &b, bool up_);












  void doors(const Kit::Garage &g, std::vector<float> &u, float dt);





















  bool busy() const;
  void step(float dt);
















  void serve(int i);





































  void work(float dt);


















  GpuMesh leaf;  // one garage door, 1 x 1 m
  void draw(const View &v);





























};
extern  Garages garages;
