// The left hand rests on the table. It locates the tray in a replay and for a guest.
struct MallTray {
  enum { BURGER = 1, BOWL, WRAP, COFFEE, CONE, SNACK, DRINK, SLICE, CHICKEN, FISH, STEAK, SALAD, SUSHI, TACO, DOGS };
  static int order(const char *dish) {
    if (strstr(dish, "burger")) return BURGER;
    if (strstr(dish, "slice")) return SLICE;
    if (strstr(dish, "chicken")) return CHICKEN;
    if (strstr(dish, "fish")) return FISH;
    if (strstr(dish, "steak")) return STEAK;
    if (strstr(dish, "salad")) return SALAD;
    if (strstr(dish, "sushi")) return SUSHI;
    if (strstr(dish, "tacos")) return TACO;
    if (strstr(dish, "hot dogs")) return DOGS;
    if (strstr(dish, "scoops")) return CONE;
    if (strstr(dish, "bubble tea")) return DRINK;
    if (strstr(dish, "smoothie")) return DRINK;
    if (strstr(dish, "coffee") || strstr(dish, "latte") || strstr(dish, "cinnamon") || strstr(dish, "pretzel")) return COFFEE;
    if (strstr(dish, "popcorn") || strstr(dish, "sweets")) return SNACK;
    if (strstr(dish, "sandwich") || strstr(dish, "gyro") || strstr(dish, "sub ")) return WRAP;
    return BOWL;
  }
  static bool fork(int food) {
    return food == BOWL || food == SALAD || food == STEAK || food == FISH || food == CHICKEN;
  }
  static void carry(Snap &s, float scale, int food) {
    s.flags |= food << 12;
    vec3 *j = s.sk.j;
    const vec3 f = yawDir(s.heading), up{0, 1, 0}, side = cross(f, up);
    s.sk.hid = 0;
    vec3 mid = (j[J_SHL] + j[J_SHR]) * .5f + (f * .278f - up * .278f) * scale;
    for (int q : {0, 1}) {
      int arm = q ? J_SHR : J_SHL;
      vec3 out = q ? side : -side, hand = mid + out * .209f;
      j[arm + 1] = ik2(j[arm], hand, UARM * scale, FARM * scale, out * .77f - up - f * .81f);
      j[arm + 2] = hand;
      j[q ? J_PMR : J_PML] = hand + up * .071f;
    }
  }
  static void pose(Skel &k, vec3 p, vec3 f, float time, float scale, int food, bool lap) {
    const vec3 up{0, 1, 0}, side = cross(f, up);
    vec3 *j = k.j;
    k.hid = 0;
    float t = fmodf(time, 4.8f);
    float bite = smooth(.65f, 1.54f, t) * (1 - smooth(2.21f, 3.26f, t));
    float reach = food == CONE ? .215f : food == DRINK ? .204f : fork(food) || food == SUSHI ? .162f :
                  food == SLICE ? .262f : food == COFFEE ? .161f : .191f;
    vec3 tray = lap ? p - up * .135f - f * .165f : p;
    vec3 rest = tray + f * .42f + side * .124f + up * (food == CONE ? .52f : .43f);
    rest += f * (.024f * sinf(time * 3.3f)) + up * (.018f * cosf(time * 4));
    vec3 lip = j[J_HEAD] + f * reach + side * .037f - up * (food == CONE ? .203f : food == DRINK ? .212f : .123f);
    vec3 gaze = norm(f + side * (.1f * sinf(time * .79f)) - up * (.43f - bite * .31f));
    if (lap) gaze = norm(lerp(norm(j[J_LOOK] - j[J_HEAD]), gaze, .19f + bite * .56f));
    if (food == SNACK) {
      rest = tray + f * .446f + side * .077f + up * (.518f + .009f * sinf(time * 5));
      lip = j[J_HEAD] + gaze * .124f - norm(projPlane(up, gaze)) * .063f + side * .022f;
    }
    j[J_LOOK] = j[J_HEAD] + gaze * len(j[J_LOOK] - j[J_HEAD]);
    for (int q : {0, 1}) {
      int arm = q ? J_SHR : J_SHL;
      float s = q ? 1.f : -1.f;
      vec3 hand = q ? lerp(rest, lip, bite) : tray + f * .34f + up * .355f - side * .225f;
      if (q) hand += up * ((lap ? .137f : .065f) * bite * (1 - bite) * 4) + side * (.019f * sinf(time * 1.3f));
      // For finger food aim the fingertips, then step back to the wrist.
      float tip = q && food == SNACK ? .103f * scale : 0;
      j[arm + 1] = ik2(j[arm], hand, UARM * scale, FARM * scale + tip, side * (.77f * s) - up - f * .47f);
      if (tip) hand -= norm(hand - j[arm + 1]) * tip;
      j[arm + 2] = hand;
      j[q ? J_PMR : J_PML] = hand - side * (.082f * s) + f * (q ? -.024f : .052f);
    }
  }
  static bool carrying(const Skel &k, vec3 side) {
    const vec3 span = k.j[J_HAR] - k.j[J_HAL];
    return dot(span, side) > .4f && fabsf(span.y) < .06f;
  }
  static bool palmsUp(const Skel &k) {
    // Earlier clips have both palms facing inwards.
    return k.j[J_PMR].y - k.j[J_HAR].y > .049f && k.j[J_PML].y - k.j[J_HAL].y > .049f;
  }
  static void hands(const Skel &k, float yaw) {
    if (carrying(k, cross(yawDir(yaw), {0, 1, 0})) && palmsUp(k))
      gFace.hands[0] = gFace.hands[1] = {HP_TRAY, 1};
  }
  static void draw(MB b, const Skel &k, float yaw, int flags) {
    const int food = (flags & SNF_TRAY) >> 12;
    vec3 f = yawDir(yaw), up{0, 1, 0}, side = cross(f, up);
    const Finish paper = Kit::insideMall(0xf7ebd3), red = Kit::insideMall(0xa63628), bread = Kit::insideMall(0xd59547);
    const Finish dark = Kit::insideMall(0x5a2b19), green = Kit::insideMall(0x8ca847), gold = Kit::insideMall(0xefbe44);
    // Both hands span the rim when carrying. At the table the right comes inside it.
    const bool held = carrying(k, side);
    const vec3 offset = palmsUp(k) ? f * .061f + up * .035f : up * .027f;
    const vec3 centre = held ? (k.j[J_HAL] + k.j[J_HAR]) * .5f + offset :
                              k.j[J_HAL] + f * .12f + side * .225f - up * .044f;
    b.X = mAt(centre, yaw);
    b.st = Kit::insideMall(0x24474d);
    b.box({}, {.154f, .009f, .202f});
    for (float s : {-1.f, 1.f}) {
      b.box({s * .15f, .012f, 0}, {.004f, .009f, .202f});
      b.box({0, .012f, s * .198f}, {.15f, .009f, .004f});
    }
    b.st = paper;
    b.box({0, .011f, 0}, {.14f, .002f, .188f});
    if (food != DRINK && food != CONE) {
      b.st = food == COFFEE ? dark : red;
      b.cyl({.055f, .014f, -.117f}, {.055f, .151f, -.117f}, .039f, .053f, 12);
      b.st = paper;
      b.cyl({.055f, .086f, -.117f}, {.055f, .109f, -.117f}, .047f, .05f, 12);
      b.cyl({.055f, .15f, -.117f}, {.055f, .165f, -.117f}, .057f, .054f, 12);
      if (food != COFFEE) b.cyl({.055f, .164f, -.117f}, {.023f, .241f, -.117f}, .004f, .004f, 6);
    }
    auto bun = [&](MB b) {
      b.st = bread;
      for (float z : {-.023f, .023f})
        b.ball({0, 0, z}, {.082f, .032f, .02f}, 9, 5);
      b.st = food == DOGS ? red : dark;
      b.cyl({-.089f, .012f, 0}, {.089f, .012f, 0}, .017f, .017f, 8);
      for (int i = -4; i <= 4; i++) {
        b.st = food == DOGS ? gold : i % 2 ? green : red;
        b.box({i * .016f, .031f, .005f * sinf(i * 2.f)}, {.009f, .004f, food == DOGS ? .004f : .013f});
      }
    };
    if (food == DOGS) {
      b.st = bread;
      b.ball({-.074f, .046f, -.116f}, {.054f, .033f, .052f}, 10, 6);
      MB second = b;
      second.X = b.X * mTrans({0, .045f, -.017f});
      bun(second);
    } else if (food == SUSHI) {
      b.st = Kit::insideMall(0x2c2120);
      b.box({0, .019f, .043f}, {.084f, .007f, .107f});
      for (int i = 0; i < 6; i++) {
        vec3 p{.06f * (i % 2 - .5f), .026f, -.02f + .058f * (i / 2)};
        b.st = Kit::insideMall(0x223b29);
        b.cyl(p, p + up * .034f, .027f, .027f, 8);
        b.st = paper;
        b.cyl(p + up * .034f, p + up * .037f, .023f, .023f, 8);
        b.st = i % 2 ? green : Kit::insideMall(0xd97852);
        b.box(p + up * .037f, {.011f, .002f, .011f});
      }
    } else if (food == STEAK || food == FISH || food == CHICKEN) {
      b.st = paper;
      b.cyl({0, .016f, .048f}, {0, .033f, .048f}, .089f, .115f, 16);
      for (int i = 0; i < 9; i++) {
        b.st = i < 7 ? gold : green;
        float x = (i % 4 - 1.5f) * .026f;
        b.cyl({x, .043f, .091f}, {x + .035f * sinf(i), .05f + i * .003f, .145f}, .009f, .009f, 5);
      }
      b.st = food == STEAK ? Kit::insideMall(0x783b25) : bread;
      if (food == CHICKEN)
        for (int i = -1; i <= 1; i++) b.ball({.049f * i, .055f, .014f}, {.03f, .022f, .048f}, 7, 4);
      else b.ball({0, .05f, .017f}, {.085f, .022f, .048f}, 9, 5);
      if (food == STEAK) {
        b.st = dark;
        for (int i = -2; i <= 2; ++i) b.box({.022f * i, .071f, .017f}, {.002f, .001f, .029f});
      }
    } else if (food == SNACK) {
      b.st = red;
      b.cyl({0, .013f, .06f}, {0, .159f, .06f}, .057f, .082f, 16);
      b.st = paper;
      b.cyl({0, .054f, .06f}, {0, .11f, .06f}, .065f, .075f, 16);
      b.cyl({0, .154f, .06f}, {0, .163f, .06f}, .085f, .085f, 16);
      Finish corn = Kit::insideMall(0xffde95);
      b.st = corn;
      b.cyl({0, .163f, .06f}, {0, .187f, .06f}, .079f, .044f, 14);
      for (int i = 0; i < 36; i++) {
        float r = .0123f * sqrtf(float(i));
        b.st = i % 3 ? paper : corn;
        b.ball({r * cosf(i * 2.4f), .195f - r * .32f, .06f + r * sinf(i * 2.4f)}, {.014f, .012f, .016f}, 5, 3);
      }
    } else if (food == BOWL || food == SALAD) {
      b.st = paper;
      b.cyl({0, .013f, .05f}, {0, .082f, .05f}, .066f, .098f, 16);
      b.st = food == SALAD ? green : gold;
      b.cyl({0, .082f, .05f}, {0, .094f, .05f}, .088f, .063f, 14);
      for (int i = 0; i < 16; i++) {
        b.st = i % 3 == 0 ? red : i % 2 ? green : Kit::insideMall(0x4b7833);
        float r = i % 2 ? .069f : .041f;
        b.ball({r * cosf(i * 2.4f), .093f, .05f + r * sinf(i * 2.4f)}, {.015f, .007f + .003f * (i % 4), .012f}, 5, 3);
      }
    } else if (food == BURGER || food == WRAP) {
      b.st = red;
      b.box({0, .042f, .024f}, {.058f, .029f, .038f});
      b.st = gold;
      for (int i = 0; i < 10; i++) {
        float x = .018f * (i % 5 - 2), z = .012f + .024f * (i / 5);
        b.cyl({x, .06f, z}, {x * 1.55f, .129f + .022f * sinf(i * 5.f), z}, .009f, .009f, 4);
      }
    }
    if (held && (food == SNACK || fork(food) || food == SUSHI)) return;
    if (food == SNACK) {
      vec3 hand = k.j[J_HAR], arm = norm(hand - k.j[J_ELR]);
      vec3 grip = hand + arm * .105f + norm(projPlane(k.j[J_PMR] - hand, arm)) * .033f;
      b.X = mAt(grip, yaw);
      b.st = paper;
      b.ball({}, {.016f, .012f, .013f}, 5, 3);
      b.ball({.009f, .009f, 0}, {.012f, .01f, .01f}, 5, 3);
      return;
    }
    if (held) {
      float h = food == CONE || food == DRINK ? .109f : food == WRAP ? .052f : .06f;
      if (food == SLICE || food == TACO || food == DOGS) b.X = mAt(centre + side * (food == DOGS ? .084f : .064f) + up * h, yaw);
      else if (food == WRAP) b.X = mAt(centre - f * .015f + side * .119f + up * h, yaw + PI / 2);
      else b.X = mAt(centre - f * .06f + side * .11f + up * h, yaw);
      if (food == CONE) {
        b.st = paper;
        b.cyl({0, -.095f, 0}, {0, -.014f, 0}, .041f, .038f, 9);
      }
    } else b.X = mAt(k.j[J_HAR] + up * .035f - side * .046f, yaw);
    if (food == BURGER) {
      b.st = bread;
      b.cyl({0, -.042f, 0}, {0, -.022f, 0}, .059f, .066f, 12);
      b.ball({0, .024f, 0}, {.067f, .031f, .067f}, 12, 6);
      b.st = dark;
      b.cyl({0, -.023f, 0}, {}, .067f, .068f, 12);
      b.st = gold;
      b.box({}, {.054f, .003f, .054f});
      b.st = green;
      b.cyl({0, .003f, 0}, {0, .011f, 0}, .069f, .071f, 9);
    } else if (food == WRAP) {
      b.st = bread;
      b.cyl({0, 0, -.086f}, {0, 0, .087f}, .035f, .036f, 10);
      b.st = paper;
      b.cyl({}, {0, 0, .09f}, .037f, .039f, 10);
      b.st = green;
      b.ball({0, 0, -.088f}, {.028f, .032f, .011f}, 7, 4);
    } else if (food == SLICE) {
      vec3 a{-.145f, 0, 0}, c{.066f, 0, -.077f}, d{.066f, 0, .077f};
      b.st = gold;
      b.quad(a, d, c, c);
      b.st = bread;
      b.quad(a, c, d, d);
      b.cyl(c, d, .016f, .016f, 7);
      b.st = red;
      for (int i = 0; i < 3; i++) {
        vec3 p{i == 0 ? -.055f : .015f, 0, i == 0 ? 0.f : i == 1 ? .028f : -.028f};
        b.cyl(p, p + up * .004f, .02f, .02f, 7);
      }
    } else if (food == DOGS || food == TACO) {
      bun(b);
    } else if (food == CONE) {
      b.st = bread;
      b.cyl({0, -.09f, 0}, {0, .054f, 0}, .006f, .049f, 10);
      b.st = paper;
      b.ball({0, .065f, 0}, {.054f, .048f, .054f}, 10, 6);
      b.st = Kit::insideMall(0xdb8e90);
      b.ball({0, .122f, 0}, {.048f, .045f, .048f}, 10, 6);
    } else if (food == DRINK) {
      b.st = Kit::insideMall(0xe0a052);
      b.cyl({0, -.095f, 0}, {0, .064f, 0}, .039f, .05f, 12);
      b.st = paper;
      b.cyl({0, .062f, 0}, {0, .073f, 0}, .055f, .051f, 12);
      b.cyl({0, .073f, 0}, {-.057f, .134f, 0}, .005f, .005f, 6);
    } else if (food == COFFEE) {
      b.st = paper;
      b.cyl({0, -.046f, 0}, {}, .032f, .043f, 10);
      b.st = bread;
      b.ball({}, {.048f, .035f, .048f}, 10, 5);
      b.st = dark;
      for (int i = 0; i < 6; i++) b.ball({.028f * sinf(i), .026f, .028f * cosf(i)}, {.006f, .005f, .006f}, 5, 3);
    } else {
      if (food == SUSHI) {
        b.st = bread;
        for (float z : {-.014f, .014f}) b.cyl({.113f, -.042f, .08f + z}, {-.056f, .018f, -.04f + z * .53f}, .003f, .003f, 5);
      } else if (fork(food)) {
        b.st = paper;
        b.cyl({.03f, -.044f, .05f}, {-.056f, .012f, -.04f}, .006f, .006f, 5);
      }
      b.st = food == SALAD ? green : food == STEAK ? dark : food == SUSHI ? paper : gold;
      b.ball({-.056f, .014f, -.04f}, {.023f, .017f, .02f}, 7, 4);
    }
  }
};
