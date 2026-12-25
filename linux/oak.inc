  // Words for src/tale_oak.h and src/stray.h
  static bool oak(const Cue &c) {  // true: it was one of them
    const float *n = c.n;
    if (c.what == "lay") {  // what lies on the ground round x, z: a letter for every half metre, north up. # is a wall
      static const char K[] = "rwgLWofsyPdpaAvbS_";
      ::W.stream({n[0], 0, n[1]}, {0, 0, 0}, true);
      for (float z = n[1] - n[3] / 2; z <= n[1] + n[3] / 2; z += .5f) {
        std::string s = fmt("lay %7.1f ", z);
        for (float x = n[0] - n[2] / 2; x <= n[0] + n[2] / 2; x += .5f) {
          vec3 p{x, gTown.lift(x, z) + 1, z}, q;
          p = onLand(p);
          s += Life::blocked(p, .2f) ? '#' : K[std::min<int>(gTown.at(x, z), TC_N)];
        }
        fprintf(stderr, "%s\n", s.c_str());
      }
      fprintf(stderr, "lay from x %.1f\n", n[0] - n[2] / 2);
      return true;
    }
    if (c.what == "outage") return R.outage = {n[0], n[1], n[2], n[3]}, true;  // x, z, radius, 1: no current there
    if (c.what == "kevin") {  // the dog: ahead, right, 0 stands 1 sits 2 sniffs 3 wags, speed it goes to the right at
      Stray &k = tale::oak::kevin;
      const vec3 f = yawDir(hero.yaw), s{-f.z, 0, f.x}, p = hero.p + f * n[0] + s * n[1];
      k.put(p + vec3{0, .5f, 0}, atan2f(s.z, s.x) + n[4]);
      if (n[3] > 0) k.go(p + yawDir(k.yaw) * 60, n[3]);
      k.wantSit = n[2] == 1, k.wantSniff = n[2] == 2, k.happyTo = n[2] == 3;
      return true;
    }
    if (c.what == "oakrooms") {
      const Kit::Home *h = tale::oak::house();
      if (!h) return true;
      fprintf(stderr, "home door %.2f %.2f yaw %.1f N %.2f L %.2f R %.2f floors %d garage %d\n", h->door.x, h->door.y, h->yaw() * 180 / PI, h->N, h->L, h->R, h->floors, h->garage);
      for (auto &r : h->room) fprintf(stderr, "room %d x %.2f %.2f z %.2f %.2f way %.2f wide %.2f\n", r.kind, r.x0, r.x1, r.z0, r.z1, r.d, r.w);
      return true;
    }
    return false;
  }
