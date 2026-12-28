#pragma once
// Full Rocketbox adults for GRIDLOCK_SHOTS. Only the rocket cue loads these.
// Each actor keeps all the skin joints of its FBX, from pelvis to fingertips.
// The recordings move them relative to their parents, including the face.
struct RocketCast {
  static constexpr int N = 80, SIZE = 768;
  struct Key {
    int16_t t[3], x[3], y[3];
    static vec3 read(const int16_t *v);
    quat rot() const;
  };
  using Frame = std::array<Key, N>;
  struct Clip {
    float stride;
    std::vector<Frame> frames;
    mat4 local(int j, float frame) const;







  };
  struct Point {
    vec3 p, n;
    vec2 uv;
    uint8_t joint[4], weight[4], part, shade, pad[2];
  };
  struct Actor {
    mutable Skinning::Ref gpu;
    int8_t parent[N];
    mat4 inverse[N];
    std::vector<Point> points;
    std::vector<uint16_t> index;
    Clip walk, talk, stand;
    bool face[N];

    bool read(FILE *f, uint8_t *pixels);






























    void draw(Mesh &mesh, int layer, vec3 p, float yaw, float phase, int action, float seconds) const;








































  };
  std::vector<Actor> actor;
  bool load();
























};
extern  RocketCast rocketCast;
