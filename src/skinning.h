// Pose a dressed mesh once for all views, including the shadow maps.
// Transform feedback writes exactly GVtx. Only the draw's base vertex
// changes between people sharing the same clothes and index buffer.
static const char *VS_SKIN = R"GLSL(
layout(location=0) in vec3 aP;
layout(location=1) in vec3 aN;
layout(location=2) in vec2 aUV;
layout(location=3) in uvec2 aFinish;
layout(location=4) in vec4 aJoint;
layout(location=5) in vec4 aWeight;
layout(location=6) in vec4 aDetail;
out vec3 position;
flat out uint normalBits;
out vec2 uv;
flat out uint colour;
flat out uint material;
uniform sampler2D detail;
uniform vec4 pose[249];  // nine controls, up to 80 affine matrices in rows
vec4 readAt(int i){ return texelFetch(detail,ivec2(i&255,i>>8),0); }
mat3x4 bone(int i){
  int b=9+i*3;
  return mat3x4(pose[b],pose[b+1],pose[b+2]);
}
mat3x4 blendBones(ivec4 j,vec4 w){
  mat3x4 m=bone(j.x)*w.x;
  if(w.y>0.) m+=bone(j.y)*w.y;
  if(w.z>0.) m+=bone(j.z)*w.z;
  if(w.w>0.) m+=bone(j.w)*w.w;
  return m;
}
// Where a knee bends, push the loose hem out around each thigh.
vec3 hem(vec3 p,float off){
  if(off>0. && pose[2].w>0.){
    for(int k=4;k<=6;k+=2){
      vec3 a=pose[k].xyz,d=pose[k+1].xyz;
      float t=clamp(dot(p-a,d)/max(dot(d,d),1e-10),.15,1.);
      float r=(mix(.088,.070,t)+pose[5].w*(1.-t))*pose[4].w+off;
      vec3 c=a+d*t,v=p-c;
      float l=length(v);
      if(l<r && l>.01) p=c+v*(r/l);
    }
  }
  return p;
}
vec3 neighbour(int i){
  vec4 p=readAt(i);
  return hem(vec4(p.xyz,1.)*blendBones(ivec4(readAt(i+1)),readAt(i+2)),p.w);
}
void main(){
  vec3 p=aP,localN=aN;
  int start=int(aDetail.x),count=int(aDetail.y)&15,edges=int(aDetail.y)>>4;
  // Only the selected finger pose needs fetching, regardless of how many are available.
  if(aDetail.w>=3.){
    vec2 h=aDetail.w==3.?pose[1].yz:vec2(pose[1].w,pose[2].x);
    vec4 d=readAt(start+int(h.x));
    p+=d.xyz*h.y;
    ivec3 b=(ivec3(int(d.w))>>ivec3(0,8,16))&255;
    localN=mix(aN,(vec3(b)-128.)/127.,h.y);
  }
  // Sparse face changes and the triangles round a cloth point. A seam shares its neighbours.
  for(int i=0;i<count;i++){
    vec4 d=readAt(start+i);
    int k=int(d.w);
    p+=d.xyz*(pose[k>>2][k&3]*(k==1?.65:1.));
  }
  mat3x4 m=blendBones(ivec4(aJoint),aWeight);
  position=hem(vec4(p,1.)*m,aDetail.z);
  vec3 n=vec4(localN,0.)*m;
  if(edges>0 && pose[3].w>0.){
    n=vec3(0.);
    for(int i=0;i<edges;i++){
      ivec2 edge=ivec2(readAt(start+count+i).xy);
      n+=cross(neighbour(edge.x)-position,neighbour(edge.y)-position);
    }
    if(dot(n,n)<1.e-20) n=vec3(0.,1.,0.);
  }
  n*=inversesqrt(max(dot(n,n),1.e-30));
  uvec3 q=uvec3(ivec3(clamp(n,-1.,1.)*511.+512.5)-512)&1023u;
  normalBits=q.x|(q.y<<10)|(q.z<<20);
  if(aDetail.w==2. && pose[0].y<.04) position=pose[3].xyz;
  position+=pose[8].xyz;
  uv=aUV-(aDetail.w==1.?pose[2].yz:vec2(0.));
  colour=aFinish.x;
  material=aFinish.y;
  gl_Position=vec4(position,1.);
}
)GLSL";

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
    void free() {
      glDeleteVertexArrays(1, &input), glDeleteVertexArrays(1, &output);
      glDeleteBuffers(1, &vb), glDeleteBuffers(1, &ib);
      if (texture) glDeleteTextures(1, &texture);
      Cost::held -= bytes;
    }
  };
  using Ref = std::shared_ptr<Model>;
  struct Job {
    Ref model;
    GpuMesh mesh;  // borrows the model's output VAO while this picture is drawn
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
  void init() {
    static const char *const fields[] = {"position", "normalBits", "uv", "colour", "material"};
    prog = makeProg("skin", VS_SKIN, "void main(){}", "", false, false, fields);
    prog.i("detail", TU_A);
    pose = prog.u("pose[0]");
    glGenBuffers(1, &buffer);
    if (const char *s = getenv("GRIDLOCK_SKIN")) on = strcmp(s, "0") != 0;
  }

  // Called once per new outfit and level, or once per full library rig.
  template<class Index>
  Ref upload(const std::vector<Vertex> &v, const std::vector<Index> &index, std::vector<vec4> &detail) {
    Ref r = std::make_shared<Model>();
    resident.push_back(r);
    r->vertices = (int)v.size(), r->indices = (int)index.size();
    std::vector<uint32_t> indices;
    indices.reserve(index.size());
    for (Fam f : {FM_BODY, FM_BASE}) {  // reflective stripes on the fire suit use the plain material
      Chunk c{};
      c.fam = f;
      c.first[0] = (uint32_t)indices.size();
      for (size_t i = 0; i < index.size(); i += 3)
        if (famOf(v[index[i]].m[0]) == f) indices.insert(indices.end(), index.begin() + i, index.begin() + i + 3);
      c.n[0] = (uint32_t)indices.size() - c.first[0];
      if (c.n[0]) r->ch.push_back(c);
    }
    glGenVertexArrays(1, &r->input);
    glBindVertexArray(r->input);
    glGenBuffers(1, &r->vb);
    glBindBuffer(GL_ARRAY_BUFFER, r->vb);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(Vertex), v.data(), GL_STATIC_DRAW);
    for (int i = 0; i < 7; i++) glEnableVertexAttribArray(i);
    glVertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), (void *)offsetof(Vertex, p));
    glVertexAttribPointer(1, 3, GL_FLOAT, 0, sizeof(Vertex), (void *)offsetof(Vertex, n));
    glVertexAttribPointer(2, 2, GL_FLOAT, 0, sizeof(Vertex), (void *)offsetof(Vertex, uv));
    glVertexAttribIPointer(3, 2, GL_UNSIGNED_INT, sizeof(Vertex), (void *)offsetof(Vertex, c));
    glVertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, 0, sizeof(Vertex), (void *)offsetof(Vertex, joint));
    glVertexAttribPointer(5, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), (void *)offsetof(Vertex, weight));
    glVertexAttribPointer(6, 4, GL_FLOAT, 0, sizeof(Vertex), (void *)offsetof(Vertex, detail));
    glGenBuffers(1, &r->ib);
    GpuMesh out;
    out.vb = buffer, out.ib = r->ib;
    out.layout(r->output);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * 4, indices.data(), GL_STATIC_DRAW);
    if (!detail.empty()) {
      detail.resize((detail.size() + 255) & ~size_t(255));
      glGenTextures(1, &r->texture);
      glActiveTexture(GL_TEXTURE0 + TU_A);
      glBindTexture(GL_TEXTURE_2D, r->texture);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, 256, (GLsizei)(detail.size() / 256), 0, GL_RGBA, GL_FLOAT, detail.data());
    }
    r->bytes = v.size() * sizeof(Vertex) + indices.size() * 4 + detail.size() * sizeof(vec4);
    Cost::sent += r->bytes, Cost::held += r->bytes;
    if (Cost::on) meshes += r->bytes;
    return r;
  }

  vec4 *add(const Ref &model, int thin, vec3 centre, const mat4 *bone, int count) {
    if (used == job.size()) job.emplace_back();
    Job &j = job[used++];
    j.model = model, j.thin = thin, j.rows = 9 + 3 * count;
    j.mesh.c = centre, j.mesh.h = {1, 1, 1};
    j.mesh.vao = model->output, j.mesh.ch = model->ch, j.mesh.n = model->indices;
    std::fill_n(j.data, 9, vec4{});
    for (int i = 0; i < count; i++)
      for (int k = 0; k < 3; k++) {
        const float *p = bone[i].m + k;
        j.data[9 + 3 * i + k] = {p[0], p[4], p[8], p[12]};
      }
    if (Cost::on) {
      bodies++, native += count == 80;
      oldBytes += model->vertices * sizeof(GVtx) + model->indices * 4;
    }
    return j.data;
  }

  void run() {
    // Eviction can happen halfway through dressing a crowd. Hold even
    // those meshes until the last view that uses them has finished.
    resident.erase(std::remove_if(resident.begin(), resident.end(), [](const Ref &r) {
      if (r.use_count() != 1) return false;
      r->free();
      return true;
    }), resident.end());
    size_t n = 0;
    for (size_t i = 0; i < used; i++) {
      if (!job[i].model) {
        job[i].mesh.posed = -1;
        continue;
      }
      job[i].mesh.posed = (int)n;
      n += job[i].model->vertices;
    }
    if (!n) return;
    size_t size = n * sizeof(GVtx);
    glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER, buffer);
    if (size > capacity) {
      Cost::held -= capacity;
      capacity = (size + 1048575) & ~size_t(1048575);
      Cost::held += capacity;
      glBufferData(GL_TRANSFORM_FEEDBACK_BUFFER, capacity, nullptr, GL_STREAM_COPY);
    }
    glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, buffer);
    glEnable(GL_RASTERIZER_DISCARD);
    glActiveTexture(GL_TEXTURE0 + TU_A);
    prog.use();
    glBeginTransformFeedback(GL_POINTS);
    for (size_t i = 0; i < used; i++) {
      Job &j = job[i];
      if (!j.model) continue;
      glBindTexture(GL_TEXTURE_2D, j.model->texture);
      glBindVertexArray(j.model->input);
      glUniform4fv(pose, j.rows, &j.data[0].x);
      glDrawArrays(GL_POINTS, 0, j.model->vertices);
      Cost::calls++, Cost::sent += j.rows * sizeof(vec4);
      if (Cost::on) poses += j.rows * sizeof(vec4);
      j.model.reset();
    }
    glEndTransformFeedback();
    glDisable(GL_RASTERIZER_DISCARD);
    glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, 0);
  }
};
