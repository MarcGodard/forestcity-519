// What src/heaven.h says, for tools/sky_check.py. Lines on stdin: "at day hour lat lon" (hour UTC, day since 1970) or "star day hour lat lon ra dec" or "rise day zone lat lon" or "ecl day hour0 hour1 lat lon"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "../src/math.h"
#include "../src/heaven.h"
int main() {
  char w[16];
  Heaven::Now o;
  while (scanf("%15s", w) == 1) {
    double d, h, a, b;
    if (!strcmp(w, "ecl")) {
      double h1;
      scanf("%lf %lf %lf %lf %lf", &d, &h, &h1, &a, &b);
      for (double t = h; t < h1; t += 1 / 60.) Heaven::look((int)d, t, 0, {a, b, 0}, o), printf("%.4f %.5f %.5f %.3f %.3f %.2f\n", t, o.covered, o.dimmed, len(o.shade), o.umbra, o.body[Heaven::SUN].up);
      puts("end");
      continue;
    }
    scanf("%lf %lf %lf %lf", &d, &h, &a, &b);
    const Heaven::Place P{a, b, 0};
    if (!strcmp(w, "at")) {
      Heaven::look((int)d, h, 0, P, o);
      for (int i = 0; i < Heaven::BODIES; i++) {
        const auto &q = o.body[i];
        const double pa = i == 1 ? atan2(dot(q.axis, norm(cross(vec3{-0.f, 1, 0}, q.bare))), 0) : 0;
        printf("%d %.5f %.5f %.2f %.4f %.3f %.3f\n", i, q.az, q.up, q.mag, q.lit, q.size / Heaven::DEG * 3600, pa);
      }
      const vec3 e = -o.body[1].bare, l = o.body[1].light;  // where on the moon the city and the sun stand overhead
      printf("moon %.3f %.3f %.3f %.3f\n", atan2(dot(e, o.moon[1]), dot(e, o.moon[0])) / Heaven::DEG, asin(dot(e, o.moon[2])) / Heaven::DEG, atan2(dot(l, o.moon[1]), dot(l, o.moon[0])) / Heaven::DEG,
             asin(dot(l, o.moon[2])) / Heaven::DEG);
    } else if (!strcmp(w, "star")) {
      double ra, de;
      scanf("%lf %lf", &ra, &de);
      Heaven::look((int)d, h, 0, P, o);
      const vec3 q = Heaven::star(o, ra, de, true), k = Heaven::polar(ra * Heaven::DEG, de * Heaven::DEG);
      const Heaven::Star *n = &Heaven::stars()[0];
      for (auto &s : Heaven::stars())
        if (dot(s.at, k) > dot(n->at, k)) n = &s;
      const vec3 g = norm(o.map({n->at.x, n->at.y, n->at.z}) + o.speed);  // the one that is drawn
      printf("%.5f %.5f %.5f %.5f %.2f %.2f\n", fmod(atan2(q.x, -q.z) / Heaven::DEG + 360, 360), asin(q.y) / Heaven::DEG, fmod(atan2(g.x, -g.z) / Heaven::DEG + 360, 360), asin(g.y) / Heaven::DEG, n->mag, n->bv);
    } else {  // rise and set of the upper rim, sun and moon, minutes of that day by its clocks
      for (int i = 0; i < 2; i++) {
        double was = 0, r = -1, s = -1;
        for (int m = 0; m <= 1440; m++) {
          Heaven::look((int)d, m / 60., h, P, o);
          const auto &q = o.body[i];
          const double up = q.up + q.size / 2 / Heaven::DEG + 34 / 60.;
          if (m && was < 0 && up >= 0) r = m - up / (up - was);
          if (m && was >= 0 && up < 0) s = m - up / (up - was);
          was = up;
        }
        printf("%.1f %.1f\n", r, s);
      }
      const auto t0 = std::chrono::steady_clock::now();
      for (int i = 0; i < 1000; i++) Heaven::look((int)d, i * .01, h, P, o);
      fprintf(stderr, "one look: %.1f us\n", std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 1000);
    }
  }
}
