#pragma once
// ============================================================================
//  THE LAV FROM OXFORD STREET
//     An eight wheeled armoured vehicle of the LAV 6.0 class, as built in
//     London: 7.83 m long, 3.25 wide, 3.27 to the top of the sight, 28.6 t.
//     One more kind of car (VK_LAV) with four contact points: crash.h works out
//     where eight wheels carry it, this has the shape.
//     Body frame as every vehicle: +x nose, +y up, +z right, road at y 0.
// ============================================================================
extern  const vec3 LAV_RING, LAV_GUN;  // turret ring; where the gun tilts, from there
static const float LAV_BARREL = 2.45f, LAV_R = .59f, LAV_TRACK = 1.25f;
extern  const float LAV_AX[4] ;  // the first two steer
static const float LAV_BUMP = .20f;                           // how far above its place at rest a wheel can go

struct LavArt {
  static Finish coat(float k = 1);
  static Finish iron();
  static Finish glass();
  // A flat plate that looks away from `in`, whichever way round it is given.
  static void plate(MB &m, vec3 a, vec3 b, vec3 c, vec3 d, vec3 in);







  static void bolts(MB &m, vec3 a, vec3 b, int n, vec3 out, float r = .022f);





  // Cross-section of the hull, right half from the belly up: keel, under the sponson at the hull and at its edge, shoulder, edge of the roof.
  struct Rib {
    float x;
    vec2 p[5];  // z, y
  };
  static vec3 on(const Rib &r, int i, float s);
  static const std::vector<Rib> &ribs();








  static void shell(MB &m);















  static vec3 glacis(float x, float z, float up = 0);





  static void hull(Mesh &d, bool hi);
































































































  static void turret(Mesh &d, bool hi);









































  static void gun(Mesh &d);











  static void wheel(Mesh &d, bool hi);
































  static void ring(MB &m, float r0, float r1, float z0, float z1, int n);





  // What glows: 0 left headlamps, 1 right, 2 tail, 3 brakes, 4 and 5 indicators left and right, 6 reversing. Order of CarLit.
  static void lamp(Mesh &d, int k);















  static void whole(Mesh &d);








};
