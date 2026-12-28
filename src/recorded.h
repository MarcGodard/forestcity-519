#pragma once
// Adult walks and runs from Microsoft Rocketbox, fitted by
// tools/people/rocket_motion.py. Metres and directions in forward, up, right
// order. The distance travelled, the foot on the ground and the hand carrying
// something belong to the game.
struct RecordedWalk {
  enum {
    HIPS,
    BELT,
    BACK,
    SHOULDERS,
    GAZE,
    ARM,
    FOREARM,
    PALM,
    KNEE,
    SHOE,
    SIDE = 5,
    COUNT = 15
  };
  int16_t frames[10][40][COUNT][3];
  bool on = false;

  void load();

  struct Pose {
    vec3 v[COUNT];
    float weight = 0, run = 0;
  };
  static float running(float speed);
  static float contact(float run, float stride);
  Pose sample(const Look &l, float phase, float weight, float speed) const;

  static void body(const Pose &pose, BodyIn &b, vec3 p, vec3 F, const Look &l,
                   const Bearing &bg, float phase, float stride);

  static void arm(const Pose &pose, const BodyIn &b, vec3 F, int q,
                  const Bearing &bg, float fat, vec3 &h, vec3 &el, vec3 &pm);
};
extern RecordedWalk recordedWalk;

// The upper body can keep moving while the legs are placed by the game.
// The last two tracks describe the toes for full body comparisons in play.
struct RecordedActions {
  struct Frame {
    int16_t v[17][3];
  };
  std::array<std::vector<Frame>, 12> clips;
  bool load();

  bool active() const;
  RecordedWalk::Pose sample(int k, bool fem, float seconds,
                            vec3 *toes = nullptr) const;
};
extern RecordedActions recordedActions;
