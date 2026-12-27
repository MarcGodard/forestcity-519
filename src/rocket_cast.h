// Full Rocketbox adults for GRIDLOCK_SHOTS. Only the rocket cue loads these.
// Each actor keeps all the skin joints of its FBX, from pelvis to fingertips.
// The recordings move them relative to their parents, including the face.
struct RocketCast {
  static constexpr int N = 80, SIZE = 768;
  struct Key {
    int16_t t[3], x[3], y[3];
    static vec3 read(const int16_t *v) { return vec3{float(v[0]), float(v[1]), float(v[2])} / 30000.f; }
    quat rot() const { return qbasis(read(x), read(y)); }
  };
  using Frame = std::array<Key, N>;
  struct Clip {
    float stride;
    std::vector<Frame> frames;
    mat4 local(int j, float frame) const {
      const int i = std::min(int(frame), int(frames.size()) - 2);
      const Key &a = frames[i][j], &b = frames[i+1][j];
      mat4 m = mQuat(qlerp(a.rot(), b.rot(), frame - i));
      const vec3 t = lerp(Key::read(a.t), Key::read(b.t), frame - i);
      m.m[12] = t.x, m.m[13] = t.y, m.m[14] = t.z;
      return m;
    }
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

    bool read(FILE *f, uint8_t *pixels) {
      static_assert(sizeof(Point) == 44 && sizeof(mat4) == 64 && sizeof(Key) == 18);
      uint32_t nv, ni, size, head;
      if (!fread(&nv, 4, 1, f) || !nv || nv > 65535 || !fread(&ni, 4, 1, f) || !ni || ni > 200000 || ni % 3) return false;
      if (!fread(&head, 4, 1, f) || !head || head >= N) return false;
      points.resize(nv);
      index.resize(ni);
      if (!fread(parent, sizeof parent, 1, f) || !fread(inverse, sizeof inverse, 1, f) ||
          fread(points.data(), sizeof(Point), nv, f) != nv || fread(index.data(), 2, ni, f) != ni) return false;
      for (int j = 0; j < N; j++) {
        if (parent[j] < (j ? 0 : -1) || parent[j] >= j) return false;
        face[j] = j && (parent[j] == int(head) || face[parent[j]]);
      }
      for (auto i : index) if (i >= nv) return false;
      for (const Point &v : points) {
        if (v.part > 2) return false;
        for (auto j : v.joint) if (j >= N) return false;
      }
      for (Clip *c : {&walk, &talk, &stand}) {
        if (!fread(&size, 4, 1, f) || size < 2 || size > 500 || !fread(&c->stride, 4, 1, f)) return false;
        c->frames.resize(size);
        if (fread(c->frames.data(), sizeof(Frame), size, f) != size) return false;
      }
      if (!(walk.stride > 1 && walk.stride < 2)) return false;
      const uLongf bytes = 3 * SIZE * SIZE * 4;
      if (!fread(&size, 4, 1, f) || !size || size > 2 * bytes) return false;
      std::vector<uint8_t> z(size);
      uLongf n = bytes;
      return fread(z.data(), 1, size, f) == size && uncompress(pixels, &n, z.data(), size) == Z_OK && n == bytes;
    }

    void draw(Mesh &mesh, int layer, vec3 p, float yaw, float phase, int action, float seconds) const {
      // The walk has no blinks. While walking, let the standing take move
      // just the eyes, lids and expression, independently of stride length.
      const float idle = fmodf(std::max(0.f, seconds) * 30, float(stand.frames.size() - 1));
      const float speech = clampf((seconds - 6) * 30, 0, float(talk.frames.size() - 1));
      const float step = (phase - floorf(phase)) * float(walk.frames.size() - 1);
      mat4 world[N], skin[N];
      for (int j = 0; j < N; j++) {
        const mat4 local = action == 2 ? talk.local(j, speech) : action == 1 || face[j] ? stand.local(j, idle) : walk.local(j, step);
        world[j] = (j ? world[parent[j]] : mYaw(yaw - PI / 2)) * local;
        skin[j] = world[j] * inverse[j];
      }
      if (R.skin.on) {
        if (!gpu) {
          std::vector<Skinning::Vertex> v(points.size());
          for (size_t i = 0; i < points.size(); i++) {
            const Point &q = points[i];
            v[i] = {q.p, q.n, q.uv, {255, 255, 255, q.shade}, {M_BODY, 0, uint8_t(layer + q.part), uint8_t(5 + q.part)}};
            memcpy(v[i].joint, q.joint, 4), memcpy(v[i].weight, q.weight, 4);
          }
          std::vector<vec4> none;
          gpu = R.skin.upload(v, index, none);
        }
        vec4 *a = R.skin.add(gpu, R.thin, p + vec3{0, .95f, 0}, skin, N);
        a[8] = {p.x, p.y, p.z, 1};
        return;
      }
      const uint32_t first = (uint32_t)mesh.v.size();
      for (const Point &v : points) {
        vec3 pos{}, normal{};
        for (int k = 0; k < 4; k++) {
          if (!v.weight[k]) continue;
          const mat4 &m = skin[v.joint[k]];
          const float w = v.weight[k] / 255.f;
          pos += xform(m, v.p) * w;
          normal += xdir(m, v.n) * w;
        }
        mesh.v.push_back({p + pos, norm(normal), v.uv, {255, 255, 255, v.shade}, {M_BODY, 0, uint8_t(layer + v.part), uint8_t(5 + v.part)}});
      }
      for (auto k : index) mesh.i.push_back(first + k);
    }
  };
  std::vector<Actor> actor;
  bool load() {
    if (R.castT) return true;
    FILE *f = fopen((Town::folder() + "/people.rigs").c_str(), "rb");
    char id[4];
    uint32_t count = 0;
    bool ok = f && fread(id, 1, 4, f) == 4 && !memcmp(id, "FCR2", 4) && fread(&count, 4, 1, f) && count && count <= 24;
    actor.resize(ok ? count : 0);
    std::vector<uint8_t> pixels(actor.size() * 3 * SIZE * SIZE * 4);
    for (size_t i = 0; i < actor.size() && ok; i++) ok = actor[i].read(f, pixels.data() + i * 3 * SIZE * SIZE * 4);
    if (f) fclose(f);
    if (!ok) {
      fprintf(stderr, "play: need people.rigs from tools/people/rocket_cast.py\n");
      return false;
    }
    glGenTextures(1, &R.castT);
    glActiveTexture(GL_TEXTURE0 + TU_B);
    glBindTexture(GL_TEXTURE_2D_ARRAY, R.castT);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_SRGB8_ALPHA8, SIZE, SIZE, count * 3, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, 8);
    fprintf(stderr, "play: loaded %u Rocketbox adults, %d bones each, %zu bytes per output vertex\n", count, N, sizeof(GVtx));
    return true;
  }
};
static RocketCast rocketCast;
