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
  // The file has knee directions but no bend angles. Keep the small eye movements.
  vec3 gaze(const Look &l, float phase) const {
    if (!on) return {};
    const int take = (l.age > .72f ? 2 : (l.seed / 7 + 1) & 1) * 2 + l.fem;
    const float t = phase * 40;
    const int i = (int)t % 40;
    const auto &a = frames[take][i][GAZE], &b = frames[take][(i + 1) % 40][GAZE];
    return {0, lerp(float(a[1]), float(b[1]), t - i) / 16384, lerp(float(a[2]), float(b[2]), t - i) / 16384};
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
