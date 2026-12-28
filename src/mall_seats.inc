  // The row and step are the same ones the builder used for the recliners.
  bool watching() const { return idle.kind == 5; }
  bool cinemaSeat(float dt) {
    if (watching()) {
      idle.t += dt;
      if (hero.mode != PM_FOOT || hero.busted || hero.dead || hero.heat > 0 || len(hero.p - idle.p) > 1.65f ||
          missions.cur >= 0 || !Mall::mason().open(Mall::CINEMA) || R.power(idle.cam) < .5f || !W.mallAt(hero.p))
        idle.kind = 0;
      else gDash.own("[E] Stand up");
      return true;
    }
    if (idle.kind || W.arcades.empty() || hero.mode != PM_FOOT || hero.dead || hero.busted || hero.heat > 0 ||
        missions.cur >= 0 || missions.ask || gDash.owned() || places.busy() || !player.ground || player.act != Player::A_MOVE) return false;
    const MallPaths *a = W.mallAt(hero.p);
    if (!a || a->mall->screens.empty() || !a->mall->cinemaRoom(hero.p) || !a->mall->open(Mall::CINEMA)) return false;
    const Mall &m = *a->mall;
    mat4 hall = m.cinemaFrame();
    for (auto &s : m.screens) {
      mat4 f = s.frame(hall);
      vec3 d = hero.p - xform(f, {0, m.base, 0}), forward = xdir(f, {0, 0, -1});
      float x = dot(d, xdir(f, {1, 0, 0})), z = -dot(d, forward);
      if (fabsf(x) >= (s.right - s.left) * .5f || z > -.52f || z < -s.depth()) continue;
      int i = (int)roundf(x / .99f + (s.seats() - 1) * .5f);
      i = std::max(0, std::min(i, s.seats() - 1));
      for (int j = 0; j < s.rows(); j++) {
        vec3 q = s.chair(i, j);
        if (z > q.z + .42f || fabsf(d.y - q.y) > .37f || len(vec2{x - q.x, z - q.z}) > 1.22f) continue;
        vec3 p = xform(f, q + vec3{0, m.base + .475f, 0});
        if (life.crowded(p, .6f)) continue;
        vec3 screen = xform(f, {0, m.base + 1.41f + s.height() * .5f, .57f - s.depth()});
        if (R.power(screen) < .5f) return false;
        gDash.own("[E] Watch the film");
        if (gKeys.act) {
          gKeys.act = false;
          player.hv = {};
          idle = {5, 0, p, forward, screen};
          halfScreen = s.halfWidth();
        }
        return true;
      }
      break;
    }
    return false;
  }

  float halfScreen = 0;
  void screenView(View &v) const {
    vec3 up{0, 1, 0}, right = cross(idle.way, up);
    vec3 eye = idle.p + up * (.76f * player.look.scale) + idle.way * .1f;
    vec3 centre = idle.cam - eye, side = right * halfScreen;
    vec3 axis = norm(norm(centre - side) + norm(centre + side));
    // A moment over his shoulder, then the picture from his seat.
    if (idle.t < 1.6f) {
      v.eye = eye - idle.way * .95f + right * (dot(centre, right) > 0 ? .46f : -.46f) + up * .29f;
      v.at = idle.cam - up * .85f;
      v.fov = 1.17f;
    } else {
      v.eye = eye;
      v.at = eye + axis;
      float span = acosf(sat(dot(norm(centre - side), axis)));
      v.fov = clampf(2 * atanf(tanf(span) * .77f), .38f, 1.43f);
    }
    v.live = false;
    v.roll = 0;
  }
  void showSeat() const {
    if (idle.t > 5) return;
    Ink::Dim fade(ink, sat(5 - idle.t));
    float x = ink.W * .5f - 58, y = ink.H - 34;
    ink.plate(x - 12, y - 18, 140, 36, .75f, 8);
    x += ink.keys(x, y, "E", 15) + 10;
    ink.text(FN_BODY, 18, x, y, Ink::C(0xfffbe3), "Stand up");
  }
