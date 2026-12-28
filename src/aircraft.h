#pragma once
// ============================================================================
//  WHAT FLIES
//     A four-seat training plane and an air ambulance. Both drive as one more
//     kind of car (VK_PLANE, VK_HELI): here is the shape, crash.h has the air.
//     Body frame as every vehicle: +x nose, +y up, +z right, ground at y 0.
// ============================================================================
extern  const vec3 HELI_MAST, PLANE_PROP;
static const float WING_TIP = 5.45f, WING_Y = 2.12f, ROTOR_R = 5.0f, PLANE_STALL = 25;

struct AirArt {
  static Ring ring(float x, float y, float h, float w, vec3 c);
  static void both(MB &m, vec3 a, vec3 b, vec3 c, vec3 d);
  // A flat surface with a rounded nose between two sections: le, te: x of its front and back edge, t half as thick.
  static void wing(MB &m, vec3 a, float ac, vec3 b, float bc, float t);







  static void plane(Mesh &o, bool fine);


































  static void prop(Mesh &o);









  static void heli(Mesh &o, bool fine);






























  static void rotor(Mesh &o);












  static void tail(Mesh &o);





};
