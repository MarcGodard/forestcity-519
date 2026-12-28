#pragma once
// ============================================================================
//  THE TANK IN THE PARK
//     A Sherman III like the Holy Roller, which landed on D-Day, came home with
//     the 1st Hussars and stands in Victoria Park. Drives as one more kind of
//     car (VK_TANK): crash.h has the tracks, player.h the gun, this the shape.
//     Body frame as every vehicle: +x nose, +y up, +z right, road at y 0.
// ============================================================================
static const float TANK_LOW =
    -.17f; // no lower, or the barrel goes into the hull; the LAV's too
extern const vec3 TANK_RING; // middle of the turret ring
extern const vec3 TANK_GUN;  // where the gun tilts, from there
static const float TANK_BARREL = 2.05f, TANK_Z = 1.05f,
                   TANK_LINK =
                       .152f; // gun ahead of that; middle of a track; one shoe

void addMesh(Mesh &o, const Mesh &a, bool mirror);
struct TankArt {
  static Finish coat(float k = 1);
  static Finish iron();
  // Outline in x and y, counter-clockwise seen from +z, drawn out from z0 to
  // z1.
  static void prism(MB &m, const std::vector<vec2> &p, float z0, float z1);

  static void print(MB &m, vec3 at, vec3 right, vec3 up, float w, float h,
                    vec4 uv);

  // The way of a track round its wheels: place and heading of a shoe s metres
  // along. From the front down, back along the ground, up and forward over the
  // top.
  struct Path {
    std::vector<vec3> p; // x, y, metres so far
    float len = 0;
    Path() {
      std::vector<vec2> q;
      for (int i = 0; i <= 8; i++)
        q.push_back(vec2{2.32f, .76f} +
                    vec2{cosf(1.45f - i * .29f), sinf(1.45f - i * .29f)} *
                        .36f);
      for (int i = 0; i <= 12; i++)
        q.push_back({1.80f - i * .30f, .035f});
      for (int i = 0; i <= 8; i++)
        q.push_back(vec2{-2.36f, .66f} +
                    vec2{cosf(4.2f - i * .31f), sinf(4.2f - i * .31f)} * .32f);
      for (int i = 0; i <= 12; i++) {
        const float k = i / 12.f;
        q.push_back({lerp(-2.2f, 2.2f, k),
                     lerp(1.0f, 1.11f, k) - .05f * fabsf(sinf(k * PI * 3))});
      }
      q.push_back(q[0]);
      for (size_t i = 0; i < q.size(); i++) {
        if (i)
          len += ::len(q[i] - q[i - 1]);
        p.push_back({q[i].x, q[i].y, len});
      }
    }
    vec2 at(float s, vec2 &d) const;
  };
  static const Path &path();

  static void hull(Mesh &d, bool hi);

  // The army's own tank: extra plates welded on where the one from the park has
  // its name and mark. That one stays as it is.
  static void plates(Mesh &d);

  static void turret(Mesh &d, bool hi);

  static void gun(Mesh &d);

  static void shoe(Mesh &d);

  static void wheel(Mesh &d, float r, float w, bool teeth);

  // Seen from afar: all in one, tracks as dark bands.
  static void whole(Mesh &d);
};
