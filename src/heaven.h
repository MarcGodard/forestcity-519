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
  std::vector<uint8_t> open() const {
    std::vector<uint8_t> z, o(raw);
    unsigned v = 0;
    int bits = 0;
    for (int i = 0; i < n; i++) {
      const char c = text[i];
      const int q = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
      if (q < 0) continue;
      v = v << 6 | q, bits += 6;
      if (bits >= 8) bits -= 8, z.push_back((uint8_t)(v >> bits));
    }
    uLongf k = (uLongf)raw;
    if (uncompress(o.data(), &k, z.data(), (uLong)z.size()) != Z_OK) std::fill(o.begin(), o.end(), 0);
    return o;
  }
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
    V operator+(V b) const { return {x + b.x, y + b.y, z + b.z}; }
    V operator-(V b) const { return {x - b.x, y - b.y, z - b.z}; }
    V operator*(double s) const { return {x * s, y * s, z * s}; }
    double dot(V b) const { return x * b.x + y * b.y + z * b.z; }
    double len() const { return sqrt(dot(*this)); }
    V norm() const { return *this * (1 / len()); }
    V rx(double a) const { return {x, y * cos(a) - z * sin(a), y * sin(a) + z * cos(a)}; }
    V rz(double a) const { return {x * cos(a) - y * sin(a), x * sin(a) + y * cos(a), z}; }
    operator vec3() const { return {(float)x, (float)y, (float)z}; }
  };
  static V polar(double lon, double lat, double r = 1) { return {r * cos(lat) * cos(lon), r * cos(lat) * sin(lon), r * sin(lat)}; }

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
    vec3 map(V v) const {
      const vec3 q = v;
      return {dot(star[0], q), dot(star[1], q), dot(star[2], q)};
    }
  };

  static double turn(double deg) { return fmod(deg, 360.) * DEG; }
  static double julian(int day, double hour, double zone) { return 2440587.5 + day + (hour - zone) / 24; }

  // How far the air lifts what stands h degrees high, in degrees (Saemundsson). Just under the horizon it still does, further down it does not matter.
  static double lift(double h) { return h > 89 ? 0 : 1.02 / 60 / tan((std::max(h, -1.) + 10.3 / (std::max(h, -1.) + 5.11)) * DEG) * (h < -1 ? std::max(0., (h + 6) / 5) : 1); }
  static vec3 lifted(vec3 d) {
    const double h = asin(clampf(d.y, -1, 1)) / DEG, k = (h + lift(h)) * DEG, f = sqrt(std::max(1e-12, 1. - (double)d.y * d.y));
    return {(float)(d.x / f * cos(k)), (float)sin(k), (float)(d.z / f * cos(k))};
  }

  // Heliocentric, ecliptic and equinox of the date. p as in VSOP_N: Mercury, Venus, Earth, Mars, Jupiter, Saturn. T: thousands of years from 2000
  static V planet(int p, double T) {
    static int from[6] = {-1};
    if (from[0] < 0) {
      int n = 0, f[6];
      for (int i = 0; i < 6; i++) {
        f[i] = n;
        for (int v = 0; v < 3; v++)
          for (int k = 0; k < 4; k++) n += VSOP_N[i][v][k];
      }
      for (int i = 5; i >= 0; i--) from[i] = f[i];
    }
    const double(*t)[3] = VSOP + from[p];
    double o[3] = {};
    for (int v = 0; v < 3; v++) {
      double pw = 1;
      for (int k = 0; k < 4; k++, pw *= T)
        for (int n = VSOP_N[p][v][k]; n > 0; n--, t++) o[v] += pw * (*t)[0] * cos((*t)[1] + (*t)[2] * T);
    }
    return polar(o[0], o[1], o[2]);
  }

  // Meeus, tables 47.A and 47.B: multiples of elongation, anomaly of sun and moon, distance from the node; then longitude and distance, or latitude.
  static V moon(double T, double &node, double &arg) {  // km, ecliptic and mean equinox of the date. T: hundreds of years from 2000
    static const int LR[][6] = {
        {0, 0, 1, 0, 6288774, -20905355}, {2, 0, -1, 0, 1274027, -3699111}, {2, 0, 0, 0, 658314, -2955968}, {0, 0, 2, 0, 213618, -569925}, {0, 1, 0, 0, -185116, 48888},
        {0, 0, 0, 2, -114332, -3149}, {2, 0, -2, 0, 58793, 246158}, {2, -1, -1, 0, 57066, -152138}, {2, 0, 1, 0, 53322, -170733}, {2, -1, 0, 0, 45758, -204586},
        {0, 1, -1, 0, -40923, -129620}, {1, 0, 0, 0, -34720, 108743}, {0, 1, 1, 0, -30383, 104755}, {2, 0, 0, -2, 15327, 10321}, {0, 0, 1, 2, -12528, 0},
        {0, 0, 1, -2, 10980, 79661}, {4, 0, -1, 0, 10675, -34782}, {0, 0, 3, 0, 10034, -23210}, {4, 0, -2, 0, 8548, -21636}, {2, 1, -1, 0, -7888, 24208},
        {2, 1, 0, 0, -6766, 30824}, {1, 0, -1, 0, -5163, -8379}, {1, 1, 0, 0, 4987, -16675}, {2, -1, 1, 0, 4036, -12831}, {2, 0, 2, 0, 3994, -10445},
        {4, 0, 0, 0, 3861, -11650}, {2, 0, -3, 0, 3665, 14403}, {0, 1, -2, 0, -2689, -7003}, {2, 0, -1, 2, -2602, 0}, {2, -1, -2, 0, 2390, 10056},
        {1, 0, 1, 0, -2348, 6322}, {2, -2, 0, 0, 2236, -9884}, {0, 1, 2, 0, -2120, 5751}, {0, 2, 0, 0, -2069, 0}, {2, -2, -1, 0, 2048, -4950},
        {2, 0, 1, -2, -1773, 4130}, {2, 0, 0, 2, -1595, 0}, {4, -1, -1, 0, 1215, -3958}, {0, 0, 2, 2, -1110, 0}, {3, 0, -1, 0, -892, 3258},
        {2, 1, 1, 0, -810, 2616}, {4, -1, -2, 0, 759, -1897}, {0, 2, -1, 0, -713, -2117}, {2, 2, -1, 0, -700, 2354}, {2, 1, -2, 0, 691, 0},
        {2, -1, 0, -2, 596, 0}, {4, 0, 1, 0, 549, -1423}, {0, 0, 4, 0, 537, -1117}, {4, -1, 0, 0, 520, -1571}, {1, 0, -2, 0, -487, -1739},
        {2, 1, 0, -2, -399, 0}, {0, 0, 2, -2, -381, -4421}, {1, 1, 1, 0, 351, 0}, {3, 0, -2, 0, -340, 0}, {4, 0, -3, 0, 330, 0},
        {2, -1, 2, 0, 327, 0}, {0, 2, 1, 0, -323, 1165}, {1, 1, -1, 0, 299, 0}, {2, 0, 3, 0, 294, 0}, {2, 0, -1, -2, 0, 8752}};
    static const int B[][5] = {
        {0, 0, 0, 1, 5128122}, {0, 0, 1, 1, 280602}, {0, 0, 1, -1, 277693}, {2, 0, 0, -1, 173237}, {2, 0, -1, 1, 55413}, {2, 0, -1, -1, 46271}, {2, 0, 0, 1, 32573},
        {0, 0, 2, 1, 17198}, {2, 0, 1, -1, 9266}, {0, 0, 2, -1, 8822}, {2, -1, 0, -1, 8216}, {2, 0, -2, -1, 4324}, {2, 0, 1, 1, 4200}, {2, 1, 0, -1, -3359},
        {2, -1, -1, 1, 2463}, {2, -1, 0, 1, 2211}, {2, -1, -1, -1, 2065}, {0, 1, -1, -1, -1870}, {4, 0, -1, -1, 1828}, {0, 1, 0, 1, -1794}, {0, 0, 0, 3, -1749},
        {0, 1, -1, 1, -1565}, {1, 0, 0, 1, -1491}, {0, 1, 1, 1, -1475}, {0, 1, 1, -1, -1410}, {0, 1, 0, -1, -1344}, {1, 0, 0, -1, -1335}, {0, 0, 3, 1, 1107},
        {4, 0, 0, -1, 1021}, {4, 0, -1, 1, 833}, {0, 0, 1, -3, 777}, {4, 0, -2, 1, 671}, {2, 0, 0, -3, 607}, {2, 0, 2, -1, 596}, {2, -1, 1, -1, 491},
        {2, 0, -2, 1, -451}, {0, 0, 3, -1, 439}, {2, 0, 2, 1, 422}, {2, 0, -3, -1, 421}, {2, 1, -1, 1, -366}, {2, 1, 0, 1, -351}, {4, 0, 0, 1, 331},
        {2, -1, 1, 1, 315}, {2, -2, 0, -1, 302}, {0, 0, 1, 3, -283}, {2, 1, 1, -1, -229}, {1, 1, 0, -1, 223}, {1, 1, 0, 1, 223}, {0, 1, -2, -1, -220},
        {2, 1, -1, -1, -220}, {1, 0, 1, 1, -185}, {2, -1, -2, -1, 181}, {0, 1, 2, 1, -177}, {4, 0, -2, -1, 176}, {4, -1, -1, -1, 166}, {1, 0, 1, -1, -164},
        {4, 0, 1, -1, 132}, {1, 0, -1, -1, -119}, {4, -1, 0, -1, 115}, {2, -2, 0, 1, 107}};
    const double L = turn(218.3164477 + 481267.88123421 * T - .0015786 * T * T), D = turn(297.8501921 + 445267.1114034 * T - .0018819 * T * T),
                 M = turn(357.5291092 + 35999.0502909 * T - .0001536 * T * T), N = turn(134.9633964 + 477198.8675055 * T + .0087414 * T * T),
                 F = turn(93.2720950 + 483202.0175233 * T - .0036539 * T * T), A1 = turn(119.75 + 131.849 * T), A2 = turn(53.09 + 479264.290 * T),
                 A3 = turn(313.45 + 481266.484 * T), E = 1 - .002516 * T;
    double l = 3958 * sin(A1) + 1962 * sin(L - F) + 318 * sin(A2), r = 0,
           b = -2235 * sin(L) + 382 * sin(A3) + 175 * (sin(A1 - F) + sin(A1 + F)) + 127 * sin(L - N) - 115 * sin(L + N);
    const auto e = [&](int m) { return m == 0 ? 1 : abs(m) == 1 ? E : E * E; };
    for (auto &q : LR) {
      const double a = q[0] * D + q[1] * M + q[2] * N + q[3] * F;
      l += e(q[1]) * q[4] * sin(a), r += e(q[1]) * q[5] * cos(a);
    }
    for (auto &q : B) b += e(q[1]) * q[4] * sin(q[0] * D + q[1] * M + q[2] * N + q[3] * F);
    node = L - F, arg = F;
    return polar(L + l * 1e-6 * DEG, b * 1e-6 * DEG, 385000.56 + r * .001);
  }

  // hour by the clocks there, zone: how far those are ahead of UTC.
  static void look(int day, double hour, double zone, const Place &at, Now &o) {
    const double ut = julian(day, hour, zone) - 2451545, tt = ut + 69.2 / 86400, T = tt / 36525, K = T / 10;
    // nutation, its four longest terms
    const double Om = turn(125.04452 - 1934.136261 * T), S2 = 2 * turn(280.4665 + 36000.7698 * T), M2 = 2 * turn(218.3165 + 481267.8813 * T), SEC = DEG / 3600,
                 psi = (-17.20 * sin(Om) - 1.32 * sin(S2) - .23 * sin(M2) + .21 * sin(2 * Om)) * SEC, dev = (9.20 * cos(Om) + .57 * cos(S2) + .10 * cos(M2) - .09 * cos(2 * Om)) * SEC,
                 mean = (23.4392911 - .0130042 * T) * DEG, tilt = mean + dev;
    const auto equ = [&](V ecl) { return ecl.rz(psi).rx(tilt); };  // from the ecliptic and mean equinox of the date to its true equator
    const double lst = turn(280.46061837 + 360.98564736629 * ut + .000387933 * T * T + at.lon) + psi * cos(tilt), la = at.lat * DEG, g = at.turn * DEG;
    const auto here = [&](V e) {
      const double s = e.x * cos(lst) + e.y * sin(lst), east = e.y * cos(lst) - e.x * sin(lst), north = cos(la) * e.z - sin(la) * s;
      return V{east * cos(g) - north * sin(g), sin(la) * e.z + cos(la) * s, -(north * cos(g) + east * sin(g))};
    };
    const double u = atan(.99664719 * tan(la));
    const V me = polar(lst, 0, cos(u) * EARTH) + V{0, 0, .99664719 * sin(u) * EARTH + .25 * sin(la)};  // the city stands 250 m above the sea
    const auto put = [&](Look &q, V e, double radius) {  // e: from the middle of the earth, km
      const V v = e - me, n = v.norm(), h = here(n);
      q.bare = h, q.d = lifted(h);
      q.up = asin(std::max(-1., std::min(1., h.y))) / DEG;
      const double east = h.x * cos(g) - h.z * sin(g), north = -h.x * sin(g) - h.z * cos(g);
      q.az = fmod(atan2(east, north) / DEG + 360, 360.);
      q.ra = fmod(atan2(n.y, n.x) / DEG + 360, 360.), q.dec = asin(n.z) / DEG;
      q.size = (float)(2 * asin(radius / v.len()));
      return v;
    };
    // precession from 2000 (IAU 1976), then nutation
    const double ze = (2306.2181 * T + .30188 * T * T) * SEC, zz = (2306.2181 * T + 1.09468 * T * T) * SEC, th = (2004.3109 * T - .42665 * T * T) * SEC;
    const auto prec = [&](V v) {
      v = v.rz(ze);
      v = V{cos(th) * v.x - sin(th) * v.z, v.y, sin(th) * v.x + cos(th) * v.z}.rz(zz);
      return equ(v.rx(-mean));
    };
    const V ax = here(prec({1, 0, 0})), ay = here(prec({0, 1, 0})), az = here(prec({0, 0, 1}));
    o.star[0] = V{ax.x, ay.x, az.x}, o.star[1] = V{ax.y, ay.y, az.y}, o.star[2] = V{ax.z, ay.z, az.z};

    const double step = .5 / 365250;  // half a day
    const V earth = planet(2, K), vel = (planet(2, K + step) - planet(2, K - step));  // vel: astronomical units a day
    o.speed = here(equ(vel * (1 / 173.1446)));
    const double R = earth.len();
    const V sun = equ((earth + vel * -(R / 173.1446)) * -AU);
    Look &s = o.body[SUN];
    put(s, sun, 695700);
    s.mag = -26.74f, s.far = (float)R;

    double node, arg;
    const V m = equ(moon(T, node, arg));
    Look &mo = o.body[MOON];
    const V seen = put(mo, m, 1737.4), toSun = (sun - m).norm();
    mo.far = (float)seen.len();
    mo.light = here(toSun);
    const double ph = acos(std::max(-1., std::min(1., -toSun.dot(seen.norm())))) / DEG;
    mo.lit = (float)((1 + cos(ph * DEG)) / 2);
    mo.mag = (float)(-12.73 + .026 * ph + 4e-9 * ph * ph * ph * ph + 5 * log10(seen.len() / 384400));
    // Cassini: its equator leans 1.54 degrees against the ecliptic, the other way than its orbit does, and one face stays with us
    const auto own = [&](V v) { return here(equ(v.rz(arg + 180 * DEG).rx(-1.5424 * DEG).rz(node))); };
    o.moon[0] = own({1, 0, 0}), o.moon[1] = own({0, 1, 0}), o.moon[2] = own({0, 0, 1});
    mo.axis = o.moon[2];

    // eclipses
    const V away = (sun * -1).norm();
    const double along = m.dot(away), Rm = 1737.4, Re = EARTH + 75, D = sun.len();  // the air makes the shadow a little larger
    const V off = away * along - m;
    o.shade = here(off * (1 / Rm));
    o.umbra = (float)((Re - along * (695700 - Re) / D) / Rm), o.half = (float)((Re + along * (695700 + Re) / D) / Rm);
    const float a = (float)(off.len() / Rm);
    o.dimmed = along > 0 ? smooth(o.umbra + 1, o.umbra - 1, a) * .9995f + .35f * smooth(o.half + 1, o.umbra + 1, a) * (1 - smooth(o.umbra + 1, o.umbra - 1, a)) : 0;
    {
      const double r1 = s.size / 2, r2 = mo.size / 2, d = acos(std::min(1., (sun - me).norm().dot(seen.norm())));
      if (d >= r1 + r2) o.covered = 0;
      else if (d <= fabs(r1 - r2)) o.covered = (float)std::min(1., r2 * r2 / (r1 * r1));
      else {
        const double c1 = acos((d * d + r1 * r1 - r2 * r2) / (2 * d * r1)), c2 = acos((d * d + r2 * r2 - r1 * r1) / (2 * d * r2));
        o.covered = (float)((r1 * r1 * (c1 - sin(2 * c1) / 2) + r2 * r2 * (c2 - sin(2 * c2) / 2)) / (r1 * r1 * PI));
      }
    }

    static const struct {
      int p;
      double radius, ra, dec;  // km, and where its north pole points
    } P[] = {{0, 2439.7, 281.01, 61.41}, {1, 6051.8, 272.76, 67.16}, {3, 3396.2, 317.68, 52.89}, {4, 71492, 268.06, 64.50}, {5, 60268, 40.59, 83.54}};
    for (int k = 0; k < 5; k++) {
      Look &q = o.body[MERCURY + k];
      double wait = 0;  // days its light is on the way
      V p, e;
      for (int i = 0; i < 2; i++) {
        p = planet(P[k].p, K - wait / 365250), e = earth - vel * wait;  // the earth as it was then: that takes care of aberration too
        wait = (p - e).len() / 173.1446;
      }
      const V to = equ(p - e);
      put(q, to * AU, P[k].radius);
      const double r = p.len(), far = (p - e).len(), i = acos(std::max(-1., std::min(1., (r * r + far * far - R * R) / (2 * r * far)))) / DEG, base = 5 * log10(r * far);
      q.far = (float)far, q.lit = (float)((1 + cos(i * DEG)) / 2);
      q.light = here(equ(p * (-1 / r)));
      const V pole = prec(polar(P[k].ra * DEG, P[k].dec * DEG));
      q.axis = here(pole);
      const double B = -pole.dot(to.norm());
      if (k == 4) q.ring = (float)B;
      q.mag = (float)(base + (k == 0   ? -.42 + .0380 * i - .000273 * i * i + 2e-6 * i * i * i
                              : k == 1 ? -4.40 + .0009 * i + .000239 * i * i - 6.5e-7 * i * i * i
                              : k == 2 ? -1.52 + .016 * i
                              : k == 3 ? -9.40 + .005 * i
                                       : -8.88 + .044 * i - 2.60 * fabs(B) + 1.25 * B * B));
    }
  }

  // A star by its place in the catalogues, in degrees for the equinox of 2000; bare: without the air that lifts it.
  static vec3 star(const Now &o, double ra, double dec, bool bare = false) {
    const vec3 d = norm(o.map(polar(ra * DEG, dec * DEG)) + o.speed);
    return bare ? d : lifted(d);
  }
  struct Star {
    vec3 at;  // axes of 2000
    float mag, bv;
  };
  static const std::vector<Star> &stars() {  // brightest first, down to magnitude 6.5
    static const std::vector<Star> all = [] {
      const std::vector<uint8_t> b = STAR_PACK.open();
      const uint8_t *p = b.data();
      const int n = STARS;
      std::vector<Star> o(n);
      for (int i = 0; i < n; i++) {
        const int ra = p[i] | p[n + i] << 8 | (p[4 * n + i] & 15) << 16, de = p[2 * n + i] | p[3 * n + i] << 8 | p[4 * n + i] >> 4 << 16;
        o[i] = {polar(ra * TAU / 1048576., (de / 1048575. - .5) * 180 * DEG), (p[5 * n + i] | p[6 * n + i] << 8) * .01f - 2, p[7 * n + i] * .01f - .5f};
      }
      return o;
    }();
    return all;
  }
};
