// Adult walks and runs from Microsoft Rocketbox, fitted by tools/people/rocket_motion.py.
// Metres and directions in forward, up, right order. The distance travelled,
// the foot on the ground and the hand carrying something belong to the game.
struct RecordedWalk {
  enum { HIPS, BELT, BACK, SHOULDERS, GAZE, ARM, FOREARM, PALM, KNEE, SHOE, SIDE = 5, COUNT = 15 };
  int16_t frames[10][40][COUNT][3];
  bool on = false;

  void load() {
    on = false;
    if (const char *s = getenv("GRIDLOCK_MOTION"); s && !strcmp(s, "0")) return;
    if (FILE *f = fopen((Town::folder() + "/people.motion").c_str(), "rb")) {
      char id[4];
      on = fread(id, 1, 4, f) == 4 && !memcmp(id, "FCW2", 4) && fread(frames, sizeof frames, 1, f) == 1;
      fclose(f);
    }
  }
  struct Pose {
    vec3 v[COUNT];
    float weight = 0, run = 0;
  };
  static float running(float speed) { return smooth(1.65f, 2.85f, speed); }
  static float contact(float run, float stride) { return lerp(.62f, std::min(.62f, .81f / stride), run); }
  Pose sample(const Look &l, float phase, float weight, float speed) const {
    Pose pose{};
    if (!on || weight <= 0) return pose;
    pose.weight = weight;
    pose.run = running(speed);
    const float fast = smooth(3.3f, 5.6f, speed);
    const int walk = (l.age > .72f ? 2 : (l.seed / 7 + 1) & 1) * 2 + l.fem;
    float t = phase * 40;
    int i = (int)t % 40;
    auto add = [&](int take, float gain) {
      if (gain <= 0) return;
      const auto &a = frames[take][i], &b = frames[take][(i + 1) % 40];
      for (int k = 0; k < COUNT; k++) {
        auto axis = [&](int j) { return lerp((float)a[k][j], (float)b[k][j], t - floorf(t)) * (gain / 16384.f); };
        pose.v[k] += vec3{axis(0), axis(1), axis(2)};
      }
    };
    add(walk, 1 - pose.run);
    add(6 + l.fem, pose.run * (1 - fast));
    add(8 + l.fem, fast);
    return pose;
  }

  static void body(const Pose &pose, BodyIn &b, vec3 p, vec3 F, const Look &l, const Bearing &bg, float phase, float stride) {
    const float a = pose.weight;
    if (a <= 0) return;
    const vec3 U{0, 1, 0}, R = cross(F, U);
    auto world = [&](int i) { const vec3 t = pose.v[i]; return F * t.x + U * t.y + R * t.z; };
    const vec3 hip = pose.v[HIPS];
    const float run = pose.run, duty = contact(run, stride);
    vec3 pelvis = p + F * (hip.x + .008f) + U * (.926f + hip.y - .009f * bg.stoop - .024f * run) + R * (hip.z * bg.sway);
    b.hipR = norm(lerp(b.hipR, world(BELT), a));
    b.shR = norm(lerp(b.shR, world(SHOULDERS), a));
    b.spine = norm(lerp(b.spine, norm(world(BACK) + F * (.045f + bg.lean + .17f * bg.stoop - .03f * l.belly)), a));
    b.look = norm(b.look + world(GAZE) * a);
    for (int q = 0; q < 2; q++) {
      const float sign = q ? 1.f : -1.f;
      float c = phase + (q ? 0 : .5f);
      c -= floorf(c);
      const vec3 shoe = pose.v[SHOE + SIDE * q];
      // Roll on the heel, then on the ball. The two pivots have fixed world
      // positions until toe off. The source recordings slide a little here.
      float x = (.5f * duty - c) * stride - .055f, lift = 0, side = sign * lerp(l.fem ? .062f : .082f, .052f, run) * bg.wide;
      if (c > duty) {
        float u = (c - duty) / (1 - duty), swing = sinf(PI * u);
        // Limit the backswing on a long airborne stride. The shoe still
        // travels the whole distance between push-off and landing.
        float travel = stride * (1 - duty), slope = lerp(travel, std::min(travel, .82f), run);
        x += (travel - slope) * u + (stride * duty + slope) * u * u * (3 - 2 * u);
        side += swing * clampf(shoe.z, -.045f, .045f);
        // A shoe in midair in the recording may still be on the road here.
        // Spread the rise across the swing, especially on a change of pace.
        float clear = clampf(shoe.y, 0, .14f + .26f * run);
        lift = bg.lift * swing * (.018f + clear * (.98f - .20f * swing));
      }
      float pitch = clampf(shoe.x, -1.26f, .46f);
      if (c < duty) {
        float t = .62f * c / duty;
        pitch = std::max(0.f, pitch) * smooth(.15f, .03f, t) + std::min(0.f, pitch) * smooth(.32f, .46f, t);
      }
      // Roll off the ball before lifting a running foot. Otherwise the
      // straight trailing leg pulls the hips down again just after toe off.
      float roll = smooth(.55f * duty, duty, c) * smooth(duty + .23f, duty, c);
      pitch = lerp(pitch, std::min(pitch, -.96f), roll * run);
      vec3 flatF = norm(F + R * (sign * bg.toe)), d = flatF * cosf(pitch) + U * sinf(pitch), up = U * cosf(pitch) - flatF * sinf(pitch);
      vec3 an = p + F * x + R * side + U * lift + (flatF - d) * (pitch < 0 ? .13f : -.06f) + up * ANKLE;
      vec3 &ankle = q ? b.anR : b.anL, &toe = q ? b.toeR : b.toeL, &sole = q ? b.upR : b.upL, &knee = q ? b.kneeR : b.kneeL;
      ankle = lerp(ankle, an, a), toe = lerp(toe, an + d * .15f, a), sole = norm(lerp(sole, up, a));
      knee = lerp(knee, world(KNEE + SIDE * q), a);
      // Lower the hips smoothly when either leg would reach full extension.
      const vec3 delta = pelvis + b.hipR * (sign * .095f) - U * .03f - an;
      const float reach = THIGH + SHIN - .006f;
      float gap = delta.y - sqrtf(std::max(.01f, reach * reach - delta.x * delta.x - delta.z * delta.z));
      pelvis.y -= .5f * (gap + sqrtf(gap * gap + .000225f));
    }
    b.pelvis = lerp(b.pelvis, pelvis, a);
  }

  static void arm(const Pose &pose, const BodyIn &b, vec3 F, int q, const Bearing &bg, float fat, vec3 &h, vec3 &el, vec3 &pm) {
    const float a = pose.weight;
    if (a <= 0) return;
    const float sign = q ? 1.f : -1.f;
    const vec3 R = cross(F, vec3{0, 1, 0});
    auto world = [&](int i) { const vec3 t = pose.v[i + q * SIDE]; return F * t.x + vec3{0, t.y, 0} + R * t.z; };
    const float swing = .5f + .5f * bg.swing * (1 + sign * bg.odd);
    vec3 u = world(ARM), v = world(FOREARM);
    vec3 adjust = F * (dot(u, F) * (swing - 1)) + R * (sign * fat);
    u = norm(u + adjust), v = norm(v + adjust);
    // Let the hand skim the hip on its way past. Keep the forward swing and the running take.
    const vec3 sh = shoulderAt(b, q), out = R * sign;
    const float wide = dot(sh - b.pelvis, out), ease = 1 - pose.run;
    const float reach = .187f + fat + .17f * (wide - .17f);
    const float elbow = (reach - wide) / UARM;
    u = norm(u + out * ((elbow - dot(u, out)) * (.74f * ease)));
    const float pass = dot(sh - b.pelvis + u * UARM + v * FARM, F);
    const float in = .046f*smooth(.081f,.286f,pass);
    const float wrist = (reach - in - wide - dot(u, out) * UARM) / FARM;
    v = norm(v + out * ((wrist - dot(v, out)) * (.90f * ease)));
    h = lerp(h, sh + u * UARM + v * FARM, a);
    el = lerp(el, norm(u - v - F * .018f), a);
    // The palm direction sets the wrist. Its length curls the fingers
    // into a loose fist as the arms come up to run.
    pm = norm(world(PALM)) * lerp(.07f, .096f, pose.run);
  }
};
static RecordedWalk recordedWalk;

// The upper body can keep moving while the legs are placed by the game.
// The last two tracks describe the toes for full body comparisons in play.
struct RecordedActions {
  struct Frame { int16_t v[17][3]; };
  std::array<std::vector<Frame>, 12> clips;
  bool load() {
    FILE *file = fopen((Town::folder() + "/people.actions").c_str(), "rb");
    char id[4];
    bool ok = file && fread(id, 1, 4, file) == 4 && !memcmp(id, "FCA1", 4);
    for (auto &clip : clips) {
      uint32_t count;
      if (!(ok = ok && fread(&count, 4, 1, file) == 1 && count >= 2 && count <= 2000)) break;
      clip.resize(count);
      ok = fread(clip.data(), sizeof(Frame), count, file) == count;
    }
    if (file) fclose(file);
    if (!ok) clips = {};
    return ok;
  }
  bool active() const { return recordedWalk.on && !clips[0].empty(); }
  RecordedWalk::Pose sample(int k, bool fem, float seconds, vec3 *toes = nullptr) const {
    const auto &clip = clips[(k - 1) * 2 + fem];
    const float last = (float)clip.size() - 1, f = std::max(0.f, seconds * 30);
    const float t = k == 4 ? std::min(f, last) : fmodf(f, last);
    const int i = std::min((int)t, (int)last - 1);
    auto track = [&](int j) {
      auto axis = [&](int a) { return lerp((float)clip[i].v[j][a], (float)clip[i + 1].v[j][a], t - i) / 16384; };
      return vec3{axis(0), axis(1), axis(2)};
    };
    RecordedWalk::Pose pose;
    pose.weight = 1;
    for (int j = 0; j < RecordedWalk::COUNT; j++) pose.v[j] = track(j);
    if (toes) toes[0] = track(15), toes[1] = track(16);
    return pose;
  }
};
static RecordedActions recordedActions;
