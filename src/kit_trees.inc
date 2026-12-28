  // ---- trees ----
  // What grows in a city pack. A trunk that forks into limbs, and round the end of each a puff of tilted, folded boughs; the puffs lie on an egg or a dome. Each kind of
  // prop has one shape, turned and stretched from tree to tree (Prop::size). The pictures on the boughs are 7 to 10 of Renderer::makeLeaves.
  struct Bough {  // indices a to b of the mesh: a limb that ends at `at`, or a leafy bough round it. Left out where a wall, a wire or a bus is in the way, see World::woodMesh()
    uint32_t a, b;
    vec3 at;
    int on;  // the limb it hangs on goes first, -1: the trunk
  };
  std::vector<Bough> bough;
  struct Bone {
    std::vector<vec3> p;
    std::vector<float> r;
  };
  std::vector<Bone> bone;  // the trunk, then the limbs
  static constexpr float LEAF_BOUGH = .65f, LEAF_FIR = .85f, LEAF_FIRS = .92f;  // see LEAF_GLSL
  struct TreeForm {
    float r, y0, fork, peak, pt;  // half its width, foot of the crown, where the trunk forks, how far up the crown it is widest, .5 a round top to 1.1 a point
    int puffs, each, limbs;
    unsigned leaf;  // in October
  };
  static const TreeForm &treeForm(int kind);











  static int leafy(const TownTile::Tree &q);





  static float treeHigh(int kind);
  static vec2 treeSize(int kind, vec2 p, int size);








  static mat4 stand(const Prop &q);





  // A limb through p, thinner by r from point to point; each point is one ring.
  void limb(MB &m, const Bone &b, int seg);


















  // A folded card: from its foot o along g, half as wide as w, its spine lifted along n. dark: 0 deep in the crown .. 1 at its rim, for each corner; keep: which go first from afar.
  template <class N, class D>
  static void leafCard(MB &m, vec3 o, vec3 g, vec3 w, vec3 lift, N &&normal, D &&light, float keep) {
    m.st.rough = keep;  // the shader has its own; cook() reads this
    const uint32_t v = (uint32_t)m.out->v.size();
    for (int j = 0; j < 2; j++)
      for (int i = 0; i < 3; i++) {
        const vec3 p = o + g * (float)j + w * (float)(i - 1) + (i == 1 ? lift : vec3{0, 0, 0});
        m.vert(p, normal(p), {i * .5f, (float)j});
        m.out->v.back().c[3] = MB::b8(light(p));
      }
    for (uint32_t i = 0; i < 2; i++) m.tri(v + i, v + i + 1, v + i + 4), m.tri(v + i, v + i + 4, v + i + 3);
  }
  void grownTree(int kind);





































































































  void grownFir(int kind);















































  // Tiles far away: two or three pictures of the whole tree, as high and as wide as the near one.
  void farCards(vec3 c, float rx, float ry, int n, float lean, float turn, Finish st);















  void farSpruce(vec3 p, int kind, vec2 s);



  void farGrown(vec3 p, int kind, vec2 s);







