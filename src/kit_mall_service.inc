  // A covered stair off a receiving corridor. Cut through both faces of the
  // roof. Wheels and feet take one slope under the treads.
  void mallStair(const Mall &p, const Mall::Line &run, bool fine) {
    MB m = mb();
    m.X = p.along(run.a, run.b);
    const float w = len(run.b - run.a) * p.scale, h = p.roof;
    m.st = S(0x8c9394, M_METAL, .57f);
    m.box({w / 2, h + 2.85f, 0}, {w / 2 + .25f, .13f, 1.7f});
    for (float z : {-1.4f, 1.4f}) m.box({w / 2, h + 1.37f, z}, {w / 2 + .1f, 1.4f, .105f});
    m.box({0, h + 1.37f, 0}, {.115f, 1.4f, 1.37f});
    m.box({w, h + 2.55f, 0}, {.12f, .22f, 1.4f});
    if (!fine) return;
    hold(m, {-.11f, h, -1.4f}, {.11f, h + 2.84f, 1.4f}, SF_METAL, false);
    hold(m, {0, h + 2.72f, -1.6f}, {w, h + 3, 1.6f}, SF_METAL, false);
    hold(m, {w - .09f, 0, -1.4f}, {w + .09f, h, 1.4f}, SF_CONCRETE, false);
    m.st = insideMall(0x565854);
    m.box({0, 4.12f, 0}, {.14f, .32f, 1.4f});
    MB front = on(m.X, {0, 0, 0}, {-1, 0, 0});
    shopName(front, "ROOF ACCESS", 0, 0, 4.13f, .145f, 2.26f, .23f, 0xfaf6db, .23f);
    for (float z : {-1.4f, 1.4f}) {
      m.st = insideMall(0xa8a8a1);
      m.box({w / 2, h / 2, z}, {w / 2, h / 2, .11f});
      hold(m, {0, 0, z - .11f}, {w, h + 2.82f, z + .11f}, SF_CONCRETE, false);
      m.st = insideMall(0xf2b63b, .06f);
      m.cyl({0, .98f, z * .81f}, {w, h + .98f, z * .81f}, .038f, .038f, 8);
      for (float t : {.05f, .25f, .45f, .65f, .85f})
        m.cyl({w * t, h * t + .96f, z * .82f}, {w * t, h * t + .8f, z}, .023f, .023f, 6);
      m.st = insideMall(0xfffada, .67f, .63f);
      for (float t : {.15f, .45f, .75f}) m.box({w * t, h * t + 2.61f, z * .91f}, {.5f, .064f, .041f});
    }
    int steps = int(ceilf(h / .18f));
    for (int i = 0; i < steps; i++) {
      float y = h * (i + 1) / steps, x = w * i / steps;
      m.st = insideMall(i % 2 ? 0x656668 : 0x696a6c);
      m.bbox({x, y - h / steps, -1.33f}, {x + w / steps, y, 1.33f});
      m.st = insideMall(0xe2ba69);
      m.box({x + .019f, y, 0}, {.026f, .004f, 1.3f});
    }
    vec3 o = xform(m.X, {w * .5f, 0, 0});
    solid(SOL_WEDGE, o, {w * .5f, 0, 1.33f}, atan2f(m.X.m[2], m.X.m[0]), o.y - .01f, o.y, o.y + h, SF_CONCRETE);
  }
  void mallPallet(const Mall &p, vec2 at, float turn) {
    MB m = mb();
    m.X = mAt(p.at(at), p.yaw + turn);
    m.st = insideMall(0xb89368, 0, 1);
    for (float x : {-.53f, 0.f, .53f}) m.box({x, .074f, 0}, {.055f, .074f, .47f});
    for (int i = -2; i <= 2; i++) m.box({0, .152f, .192f * i}, {.61f, .02f, .076f});
    Rng r(int(at.x * 573 + at.y));
    int h = r.i(3) + 2;
    for (int i = 0; i < h; i++)
      for (float x : {-.295f, .295f})
        for (float z : {-.23f, .23f}) {
          float y = .33f + .32f * i;
          m.st = insideMall(r.chance(.5f) ? 0xc19055 : 0xbf9d76);
          m.box({x, y, z}, {.289f, .158f, .227f});
          m.st = insideMall(0x916639);
          m.box({x, y + .01f, z}, {.033f, .151f, .23f});
          m.st = insideMall(0xf5f1df);
          m.box({x + .136f, y, z}, {.09f, .069f, .23f});
        }
    hold(m, {-.6f, 0, -.46f}, {.6f, h * .32f + .17f, .46f}, SF_WOOD);
  }
  void mallHiring(MB m, vec3 at, const char *trade, const char *line, bool night = false) {
    m.X = m.X * mTrans(at);
    m.st = insideMall(0x24564d, .1f, night ? .63f : 0);
    m.box({}, {.506f, .34f, .034f});
    m.st = insideMall(0xfff7df, .017f, night ? .63f : 0);
    m.box({0, -.06f, .036f}, {.478f, .246f, .006f});
    shopName(m, "NOW HIRING", 0, 0, .264f, .04f, .91f, .106f, 0xffffff, .24f);
    shopName(m, trade, 0, 0, .046f, .05f, .88f, .13f, 0x202733, .075f);
    shopName(m, line, 0, 0, -.164f, .05f, .88f, .079f, 0x9a382a, .075f);
  }
  void whiteService(const Mall &p) {
    MB m = mb();
    m.X = mAt(p.at({408, 694}), p.yaw);
    m.st = insideMall(0x6d7373, .05f, .63f);
    m.box({0, 1.48f, .096f}, {1.54f, .975f, .012f});
    m.st = insideMall(0xd7d5c7, 0, .63f);
    m.box({0, 1.46f, .111f}, {1.49f, .907f, .008f});
    m.st = insideMall(0x434c4f);
    m.box({0, 2.44f, .207f}, {1.58f, .049f, .14f});
    m.st = insideMall(0xfffadd, .54f, .63f);
    m.box({0, 2.386f, .297f}, {1.48f, .017f, .045f});
    for (int i = 0; i < 4; i++) {
      float x = i % 2 ? 1.f : -1.f, y = i < 2 ? 1.812f : 1.09f;
      m.st = insideMall(i == 3 ? 0xffc74c : 0xf9f6ee, .04f, .63f);
      m.box({x, y, .136f}, {.21f, .297f, .008f});
      m.st = insideMall(0x424849, 0, .63f);
      for (int j = 0; j < 9; j++) m.box({x, y + .21f - j * .052f, .151f}, {.17f - .01f * (j % 4), j ? .006f : .026f, .002f});
    }
    mallHiring(m, {0, 1.55f, .163f}, "RECEIVING", "PLUS NIGHT CLEANING", true);
    m.st = insideMall(0x292f36);
    m.box({0, 2.88f, .138f}, {1.54f, .384f, .036f});
    shopName(m, "FOOD COURT   LEFT", 0, 0, 2.9f, .181f, 2.78f, .216f, 0xfffed9, .29f);
    m.X = mAt(p.at({382.5f, 693}), p.yaw + PI);
    m.box({0, 3.12f, 0}, {1.45f, .33f, .045f});
    shopName(m, "DOCK   LEFT", 0, 0, 3.13f, .052f, 2.52f, .251f, 0xfffed9, .32f);
    m.X = p.along({382.5f, 606}, {382.5f, 703});
    m.st = insideMall(0x777872);
    m.box({19.4f, .015f, 0}, {19.4f, .009f, 1.71f});
    for (float s : {-1.f, 1.f}) {
      m.st = insideMall(0xe6bb4b, .021f);
      m.box({19.4f, .026f, 1.29f * s}, {19.4f, .002f, .042f});
      m.st = insideMall(0x5e6363);
      m.cyl({0, 3.88f, s}, {38.8f, 3.88f, s}, .139f, .139f, 8);
      for (int i = 0; i < 6; i++) {
        float x = 2.9f + i * 5.9f;
        if (s < 0 && (i == 2 || i == 5)) continue;
        m.st = insideMall(0x565b5a);
        m.box({x, 1.21f, s * 1.695f}, {.74f, 1.21f, .041f});
        m.st = insideMall(0x798081);
        m.box({x, 1.17f, s * 1.645f}, {.671f, 1.17f, .027f});
        m.st = insideMall(0xc4c7c1);
        m.box({x, .185f, s * 1.61f}, {.65f, .141f, .016f});
        m.box({x + .49f, 1.08f, s * 1.59f}, {.103f, .026f, .049f});
      }
    }
    for (float x : {0.f, 8.f, 16.f, 24.f, 32.f}) {
      m.st = insideMall(0x363b3c);
      m.box({x, 3.66f, 0}, {.045f, .075f, 1.7f});
      m.st = insideMall(0xf6fffc, .78f, .63f);
      m.box({x, 3.55f, 0}, {.083f, .051f, .704f});
    }
    m = on(m.X, {}, {-1, 0, 0});
    m.st = insideMall(0x23494d);
    m.box({0, 2.92f, 0}, {1.8f, .365f, .12f});
    shopName(m, "SERVICE & RECEIVING", 0, 0, 2.97f, .13f, 3.19f, .233f, 0xfafae6, .17f);
    shopName(m, "STAFF ONLY", 0, 0, 2.696f, .13f, 1.19f, .13f, 0xffd88f);
    for (vec2 q : {vec2{380, 623}, vec2{380, 668}, vec2{384, 679}, vec2{393, 696}, vec2{416, 701},
                   vec2{296, 233}, vec2{276, 236}, vec2{283, 251}, vec2{293, 242}, vec2{271, 254},
                   vec2{652, 280}, vec2{648, 284}, vec2{654, 258}, vec2{641, 264}}) mallPallet(p, q, q.x * .538f);
  }
