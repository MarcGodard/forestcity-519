#pragma once
// Pose a dressed mesh once for all views, including the shadow maps.
// Transform feedback writes exactly GVtx. Only the draw's base vertex
// changes between people sharing the same clothes and index buffer.
extern const char *VS_SKIN;

struct Skinning {
  struct Vertex {
    vec3 p, n;
    vec2 uv;
    uint8_t c[4], m[4], joint[4], weight[4];
    vec4 detail;
  };
  struct Model {
    GLuint input = 0, vb = 0, ib = 0, output = 0, texture = 0;
    std::vector<Chunk> ch;
    int vertices = 0, indices = 0;
    size_t bytes = 0;
    void free();
  };
  using Ref = std::shared_ptr<Model>;
  struct Job {
    Ref model;
    GpuMesh mesh; // borrows the model's output VAO while this picture is drawn
    int thin, rows;
    vec4 data[249];
  };
  std::vector<Ref> resident;
  std::vector<Job> job;
  size_t used = 0, capacity = 0;
  Prog prog;
  GLint pose = 0;
  GLuint buffer = 0;
  bool on = true;
  long long meshes = 0, poses = 0, oldBytes = 0, bodies = 0, native = 0;
  void init();

  // Called once per new outfit and level, or once per full library rig.
  template <class Index>
  Ref upload(const std::vector<Vertex> &v, const std::vector<Index> &index,
             std::vector<vec4> &detail) {
    Ref r = std::make_shared<Model>();
    resident.push_back(r);
    r->vertices = (int)v.size(), r->indices = (int)index.size();
    std::vector<uint32_t> indices;
    indices.reserve(index.size());
    for (Fam f : {FM_BODY, FM_BASE}) { // reflective stripes on the fire suit
                                       // use the plain material
      Chunk c{};
      c.fam = f;
      c.first[0] = (uint32_t)indices.size();
      for (size_t i = 0; i < index.size(); i += 3)
        if (famOf(v[index[i]].m[0]) == f)
          indices.insert(indices.end(), index.begin() + i,
                         index.begin() + i + 3);
      c.n[0] = (uint32_t)indices.size() - c.first[0];
      if (c.n[0])
        r->ch.push_back(c);
    }
    glGenVertexArrays(1, &r->input);
    glBindVertexArray(r->input);
    glGenBuffers(1, &r->vb);
    glBindBuffer(GL_ARRAY_BUFFER, r->vb);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(Vertex), v.data(),
                 GL_STATIC_DRAW);
    for (int i = 0; i < 7; i++)
      glEnableVertexAttribArray(i);
    glVertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex),
                          (void *)offsetof(Vertex, p));
    glVertexAttribPointer(1, 3, GL_FLOAT, 0, sizeof(Vertex),
                          (void *)offsetof(Vertex, n));
    glVertexAttribPointer(2, 2, GL_FLOAT, 0, sizeof(Vertex),
                          (void *)offsetof(Vertex, uv));
    glVertexAttribIPointer(3, 2, GL_UNSIGNED_INT, sizeof(Vertex),
                           (void *)offsetof(Vertex, c));
    glVertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, 0, sizeof(Vertex),
                          (void *)offsetof(Vertex, joint));
    glVertexAttribPointer(5, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex),
                          (void *)offsetof(Vertex, weight));
    glVertexAttribPointer(6, 4, GL_FLOAT, 0, sizeof(Vertex),
                          (void *)offsetof(Vertex, detail));
    glGenBuffers(1, &r->ib);
    GpuMesh out;
    out.vb = buffer, out.ib = r->ib;
    out.layout(r->output);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * 4, indices.data(),
                 GL_STATIC_DRAW);
    if (!detail.empty()) {
      detail.resize((detail.size() + 255) & ~size_t(255));
      glGenTextures(1, &r->texture);
      glActiveTexture(GL_TEXTURE0 + TU_A);
      glBindTexture(GL_TEXTURE_2D, r->texture);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, 256,
                   (GLsizei)(detail.size() / 256), 0, GL_RGBA, GL_FLOAT,
                   detail.data());
    }
    r->bytes = v.size() * sizeof(Vertex) + indices.size() * 4 +
               detail.size() * sizeof(vec4);
    Cost::sent += r->bytes, Cost::held += r->bytes;
    if (Cost::on)
      meshes += r->bytes;
    return r;
  }

  vec4 *add(const Ref &model, int thin, vec3 centre, const mat4 *bone,
            int count);

  void run();
};
