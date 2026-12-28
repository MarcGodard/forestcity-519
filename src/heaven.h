#pragma once
// ============================================================================
//  1b. THE SKY AS IT IS
//     Where sun, moon, planets and stars stand over a place at a moment, to a
//     few hundredths of a degree: planets from the longest terms of VSOP87,
//     the moon after Meeus (Astronomical Algorithms, chapters 47 and 53),
//     stars from the Bright Star Catalogue. Phases and eclipses follow from
//     that by themselves. heavens() below Env tells it for this moment;
//     night.inc draws it. Checked against JPL and USNO: tools/sky_check.py
// ============================================================================
#include <zlib.h>
struct Packed {
  int raw, n;
  const char *text;
  std::vector<uint8_t> open() const;














};
#include "heaven_data.inc"

struct Heaven {
  enum Body { SUN, MOON, MERCURY, VENUS, MARS, JUPITER, SATURN, BODIES };
  struct Place {
    double lat, lon, turn;  // degrees; turn: how far the map is turned against north
  };
  static constexpr Place LONDON{42.98, -81.25, 0}, YORK{40.75, -73.99, 29};
  static constexpr double DEG = 3.14159265358979323846 / 180, AU = 149597870.7, EARTH = 6378.137;

  struct V {
    double x = 0, y = 0, z = 0;
    V operator+(V b) const;
    V operator-(V b) const;
    V operator*(double s) const;
    double dot(V b) const;
    double len() const;
    V norm() const;
    V rx(double a) const;
    V rz(double a) const;
    operator vec3() const { return {(float)x, (float)y, (float)z}; }
  };
  static V polar(double lon, double lat, double r = 1);

  // Everything in the axes of the map: x east, y up, z south.
  struct Look {
    vec3 d;                      // towards it as it is seen, lifted by the air
    vec3 bare;                   // the same without air
    vec3 light{0, 1, 0};         // from it towards the sun: which side of it is lit
    vec3 axis{0, 1, 0};          // its north pole, for bands and rings
    float size = 0;              // across, in radians
    float mag = 0, lit = 1;      // magnitude above the air, and which share of the disc is lit
    float far = 0;               // km for the moon, else astronomical units
    float ring = 0;              // Saturn: sine of how far its rings are open, above 0 their north side
    double az = 0, up = 0;       // degrees from north over east, and above the horizon, without air
    double ra = 0, dec = 0;      // degrees, equinox of the date, as seen from here
  };
  struct Now {
    Look body[BODIES];
    vec3 star[3];      // rows: from the axes of the year 2000 to those of the map, without air
    vec3 speed;        // of the earth in parts of that of light: moves all stars by up to 20 seconds of arc
    vec3 moon[3];      // axes of the moon itself: towards the middle of its near side, its east, its north
    vec3 shade;        // from the moon to the axis of the earth's shadow, in radii of the moon
    float umbra = 0, half = 0;  // radii of that shadow and of its soft rim, likewise
    float covered = 0;          // share of the sun behind the moon
    float dimmed = 0;           // share of its light the moon loses to the earth's shadow
    vec3 map(V v) const;



  };

  static double turn(double deg);
  static double julian(int day, double hour, double zone);

  // How far the air lifts what stands h degrees high, in degrees (Saemundsson). Just under the horizon it still does, further down it does not matter.
  static double lift(double h);
  static vec3 lifted(vec3 d);




  // Heliocentric, ecliptic and equinox of the date. p as in VSOP_N: Mercury, Venus, Earth, Mars, Jupiter, Saturn. T: thousands of years from 2000
  static V planet(int p, double T);




















  // Meeus, tables 47.A and 47.B: multiples of elongation, anomaly of sun and moon, distance from the node; then longitude and distance, or latitude.
  static V moon(double T, double &node, double &arg);







































  // hour by the clocks there, zone: how far those are ahead of UTC.
  static void look(int day, double hour, double zone, const Place &at, Now &o);







































































































  // A star by its place in the catalogues, in degrees for the equinox of 2000; bare: without the air that lifts it.
  static vec3 star(const Now &o, double ra, double dec, bool bare = false);



  struct Star {
    vec3 at;  // axes of 2000
    float mag, bv;
  };
  static const std::vector<Star> &stars();













};
