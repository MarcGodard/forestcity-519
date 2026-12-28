// The handset in his right palm. Only the pose travels to other players.
struct HandsetWorld {
  static vec3 target(const Skel &k, bool car, float open) {
    const vec3 *j = k.j;
    const vec3 up = norm(j[J_CHEST] - j[J_PELVIS]), rt = norm(j[J_SHR] - j[J_SHL]), f = norm(cross(up, rt));
    const float scale = len(j[J_CHEST] - j[J_PELVIS]) / .36f;
    return j[J_CHEST] + (f * .285f + rt * (car ? .246f : .125f) - up * (.034f + .066f * open)) * scale;
  }
  static void pose(Snap &s, float lift, float fold) {
    const float a = smooth(0, 1, lift);
    if (a <= 0 || s.item || (s.flags & (SNF_HIDE | SNF_BAIL))) return;
    const bool car = s.mode == PM_CAR;
    if (!car && s.mode != PM_FOOT && s.mode != PM_RIDE && s.mode != PM_BOARD && s.mode != PM_BIKE) return;
    s.phoneLift = a, s.phoneFold = fold;
    vec3 *j = s.sk.j;
    s.sk.hid &= ~2;
    const vec3 up = norm(j[J_CHEST] - j[J_PELVIS]), rt = norm(j[J_SHR] - j[J_SHL]), f = norm(cross(up, rt));
    vec3 &el = j[J_ELR], &ha = j[J_HAR], &p = j[J_PMR];
    const vec3 sh = j[J_SHR], palm = p - ha;
    const float upper = len(el - sh), lower = len(ha - el);
    const vec3 goal = target(s.sk, car, fold);
    ha = lerp(ha, goal, a) + f * (.09f * sinf(a * PI));
    el = ik2(sh, ha, upper, lower, lerp(norm(el - sh), rt * .4f - up, a));
    const vec3 fd = norm(ha - el);
    const vec3 face = norm(j[J_HEAD] - ha);
    p = ha + lerp(palm, norm(projPlane(face - rt * .24f, fd)) * .094f, a);
    const float glance = a * (car || s.mode == PM_BIKE ? .33f : .74f);
    j[J_LOOK] = lerp(j[J_LOOK], j[J_HEAD] - face * .20f, glance);
  }
  static void draw(MB &b, const Skel &k, float lift, float fold) {
    if (lift < .14f) return;
    const vec3 *j = k.j;
    const vec3 h = j[J_HAR], d = norm(h - j[J_ELR]), pm = norm(projPlane(j[J_PMR] - h, d));
    const vec3 grip = h + d * .091f + pm * .052f;
    const vec3 normal = norm(j[J_HEAD] - grip), rt = norm(projPlane(j[J_SHR] - j[J_SHL], normal));
    const vec3 up = cross(normal, rt), hinge = grip + up * .035f;
    const mat4 base = frame(rt, up, normal, hinge);
    const float lit = smooth(.28f, .96f, lift);
    const mat4 was = b.X;
    b.X = base;
    b.st = S(0x668687, M_METAL, .32f, 0, .7f);
    b.cyl({-.040f, 0, 0}, {.040f, 0, 0}, .004f, .004f, 8);
    for (int lid = 0; lid < 2; lid++) {
      if (lid) b.X = base * mQuat(qaxis({1, 0, 0}, PI * (1 - fold)));
      const float y = lid ? .041f : -.041f;
      b.st = S(0xafd6ca, M_METAL, .31f, 0, .65f);
      b.roundBox({0, y, -.0045f}, {.039f, .041f, .004f}, .003f);
      b.st = S(0x102335, M_PLAIN, .25f);
      b.box({0, y, -.0085f}, {.036f, .038f, .0006f});
      b.st = S(lid ? 0x1d4385 : 0x111b38, M_GLOW, .22f, lit * .30f);
      b.box({0, y, 0}, {.036f, .039f, .0005f});
      if (fold < .55f) continue;
      if (!lid) {
        static constexpr unsigned colour[] = {0x26b698, 0xe4741f, 0x285fd4, 0xb44deb, 0xd8dd66, 0x42aadb, 0x28af53, 0xda7838, 0xe03c54};
        for (int i = 0; i < 9; i++) {
          b.st = S(colour[i], M_GLOW, .2f, lit * .26f);
          b.box({(i % 3 - 1) * .022f, -.012f - (i / 3) * .023f, .0007f}, {.006f, .006f, .0003f}, 31);
        }
      } else {
        b.st = S(0xb1eaff, M_GLOW, .2f, lit * .24f);
        b.box({-.012f, .057f, .0007f}, {.017f, .006f, .0003f}, 31);
        b.box({.024f, .057f, .0007f}, {.005f, .005f, .0003f}, 31);
        b.st = S(0x0a1730, M_PLAIN, .35f);
        for (int i = 0; i < 7; i++) {
          const float h = i == 5 ? .017f : .004f + (i * 5 % 7) * .0014f;
          b.box({(i - 3) * .010f, .003f + h, .0007f}, {.005f, h, .0003f}, 31);
        }
      }
    }
    for (float x : {.010f, .026f}) {
      b.st = S(0x080b18, M_METAL, .2f, 0, .6f);
      b.cyl({x, .012f, -.008f}, {x, .012f, -.012f}, .007f, .007f, 9);
    }
    if (fold < .6f) {
      b.st = S(0x306c92, M_GLOW, .24f, lit * .28f);
      b.box({0, .048f, -.0094f}, {.031f, .022f, .0005f});
    }
    b.X = was;
    if (gEnv.night() > .12f && lit > 0)
      R.light(grip + normal * .042f + up * (.03f * fold), vec3{.34f, .61f, .96f} * (lit * gEnv.night() * (.58f + .42f * fold)), .86f);
  }
  static void guest(MB &b, const Skel &k, bool car) {
    // Check wrist and grip together so a wave or an ordinary steering pose stays empty.
    const vec3 h = k.j[J_HAR], p = k.j[J_PMR] - h;
    if (fabsf(len(p) - .094f) > .005f) return;
    const float a = len(h - target(k, car, 0)), z = len(h - target(k, car, 1));
    if (std::min(a, z) < .024f && dot(norm(p), norm(k.j[J_HEAD] - h)) > .6f) draw(b, k, 1, z < a ? 1 : 0);
  }
};
