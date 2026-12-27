// Offline reader for Microsoft Rocketbox. Pipe one FBX to rocket_fbx.py.
// Build with g++ -std=c++17 -O2 -Ibuild/people/ufbx tools/people/rocket_fbx.cpp build/people/ufbx/ufbx.c -o build/people/readfbx
#include "ufbx.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static void fail(ufbx_error &err) {
  char msg[1024];
  ufbx_format_error(msg, sizeof(msg), &err);
  fprintf(stderr, "%s\n", msg);
  exit(1);
}
static void word(uint32_t x) { fwrite(&x, 4, 1, stdout); }
static void real(float x) { fwrite(&x, 4, 1, stdout); }
static void name(ufbx_string s) {
  word(s.length);
  if (s.length) fwrite(s.data, 1, s.length, stdout);
}
static void matrix(const ufbx_matrix &m) {
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 4; j++) real(m.v[3 * j + i]);
}
static void geometry(ufbx_node *node) {
  auto m = node->mesh;
  auto skin = m->skin_deformers.data[0];
  word(node->typed_id);
  matrix(node->geometry_to_world);
  word(node->materials.count);
  for (auto mat : node->materials) {
    name(mat->name);
    auto tex = mat->fbx.diffuse_color.texture;
    name(tex ? tex->relative_filename : ufbx_string{});
  }
  word(skin->clusters.count);
  for (auto c : skin->clusters) {
    word(c->bone_node->typed_id);
    matrix(c->geometry_to_bone);
    matrix(c->bind_to_world);
  }
  word(m->num_vertices);
  word(skin->max_weights_per_vertex);
  for (size_t i = 0; i < m->num_vertices; i++) {
    auto v = skin->vertices.data[i];
    for (size_t k = 0; k < skin->max_weights_per_vertex; k++) {
      if (k < v.num_weights) {
        auto w = skin->weights.data[v.weight_begin + k];
        real(w.cluster_index);
        real(w.weight);
      } else {
        real(0);
        real(0);
      }
    }
  }
  word(m->num_triangles);
  std::vector<uint32_t> corners(3 * m->max_face_triangles);
  for (size_t i = 0; i < m->num_faces; i++) {
    size_t count = ufbx_triangulate_face(corners.data(), corners.size(), m, m->faces.data[i]);
    for (size_t k = 0; k < 3 * count; k++) {
      auto a = corners[k];
      auto p = ufbx_get_vertex_vec3(&m->vertex_position, a);
      auto n = ufbx_get_vertex_vec3(&m->vertex_normal, a);
      auto uv = m->vertex_uv.exists ? ufbx_get_vertex_vec2(&m->vertex_uv, a) : ufbx_vec2{};
      real(m->vertex_indices.data[a]);
      real(m->face_material.count ? m->face_material.data[i] : 0);
      real(p.x); real(p.y); real(p.z);
      real(n.x); real(n.y); real(n.z);
      real(uv.x); real(uv.y);
    }
  }
}
int main(int argc, char **argv) {
  if (argc != 3) return 2;
  bool motion = !strcmp(argv[1], "motion");
  ufbx_load_opts opt{};
  opt.target_axes = ufbx_axes_right_handed_y_up;
  opt.target_unit_meters = 1;
  opt.generate_missing_normals = true;
  ufbx_error err{};
  auto s = ufbx_load_file(argv[2], &opt, &err);
  if (!s) fail(err);
  double fps = s->settings.frames_per_second, start = s->anim->time_begin, span = s->anim->time_end - start;
  word(s->nodes.count);
  for (auto n : s->nodes) {
    name(n->name);
    word(n->parent ? n->parent->typed_id : UINT32_MAX);
    matrix(n->node_to_world);
  }
  real(fps);
  real(start);
  real(span);
  if (motion) {
    int steps = (int)round(span * fps);
    if (steps < 0 || steps > 20000) return 3;
    word(steps + 1);
    for (int i = 0; i <= steps; i++) {
      auto frame = ufbx_evaluate_scene(s, s->anim, start + span * i / (steps ? steps : 1), nullptr, &err);
      if (!frame) fail(err);
      for (auto n : frame->nodes) matrix(n->node_to_world);
      ufbx_free_scene(frame);
    }
  } else {
    for (auto n : s->nodes)
      if (n->mesh && n->mesh->skin_deformers.count) geometry(n);
    word(UINT32_MAX);
  }
  ufbx_free_scene(s);
  return ferror(stdout) ? 1 : 0;
}
