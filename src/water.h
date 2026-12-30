// ---- London's water places: where they are, and what the ground and the ice do there. Built by kit_water.inc, moved by fx_water.inc ----
struct Waters {
  enum { E_JET = 10, E_DAM, E_RINK };  // Emitter::kind
  static bool here() { return gTown.on && gTown.file == "london-on"; }

  // Fanshawe Dam. Its frame: x upstream across the road, y from the crest, z south along the crest.
  static constexpr float DAM_X = 5499.4f, DAM_Z = -6442, CREST = 18.8f, SPAN = 34.8f;
  static constexpr float FACE = -15.2f, TOE = FACE - 10.2f, GATE = 10.1f;  // x of the downstream face, of the foot of the chutes, of the gates
  static mat4 dam() { return mAt({DAM_X, CREST, DAM_Z}, atan2f(-7.7f, 73.4f)); }
  static bool onDam(vec2 p) { return fabsf(p.x - DAM_X) < 22 && fabsf(p.y - DAM_Z) < 42 && here(); }  // it has its own parapets
  static const std::vector<float> &piers() {  // z of the five between the six gates
    static const std::vector<float> z{-23.65f, -11.65f, .38f, 12.95f, 25.05f};
    return z;
  }
  // Contour lines run past a dam as if it were not there, so the road sagged by four metres in its middle. The heights are levelled as they are read; water stays where it is.
  static void level(Town &t) {
    if (t.file != "london-on") return;
    const mat4 X = dam();
    const vec3 e = xdir(X, {1, 0, 0}), d = xdir(X, {0, 0, 1});
    for (size_t i = 0; i < t.hill.size(); i++) {
      const vec3 q{t.x0 + (i % t.gx) * Town::G - DAM_X, 0, t.z0 + (i / t.gx) * Town::G - DAM_Z};
      if (dot(q, e) < -24 || dot(q, e) > 27 || fabsf(dot(q, d)) > 56) continue;
      const int up = (int)(CREST * 100) - t.hill[i];
      if (up > 0) t.hill[i] += up, t.deep[i] += up;
    }
  }

  // The rink at the market. Its frame: x along Talbot Street, z away from it; y from the ice.
  static constexpr float RINK_L = 18, RINK_W = 18.5f, GAP0 = 1.2f, GAP1 = 3.4f;  // gap in the boards, along the side at Talbot Street
  static mat4 rink() {
    static const mat4 X = [] {
      mat4 m = mAt({-124.3f, 0, 142.9f}, atan2f(.932f, .363f));  // its z axis points away from the market
      float y = -1e9f;
      for (float u : {0.f, 6.f, 12.f, RINK_L})
        for (float v : {0.f, 6.f, 12.f, RINK_W}) {
          const vec3 p = xform(m, {u, 0, -v});
          y = std::max(y, gTown.lift(p));
        }
      m.m[13] = y + CURB + .06f;
      return m;
    }();
    return X;
  }
  static constexpr int ICE = -7;  // Solid::house of what is there in winter only
  static bool onIce(vec3 p) {
    if (gEnv.season != Env::WINTER || fabsf(p.x + 112) > 22 || fabsf(p.z - 148) > 22 || !here()) return false;
    const mat4 X = rink();
    const vec3 q = p - vec3{X.m[12], X.m[13], X.m[14]};
    const float u = dot(q, xdir(X, {1, 0, 0})), v = -dot(q, xdir(X, {0, 0, 1}));
    return u > 0 && v > 0 && u < RINK_L && v < RINK_W && fabsf(q.y) < .3f;
  }

  // The jets, on the west bank of the Forks. Small ones 7:00 to 23:00, the big one five minutes in fifteen, all off in winter.
  static constexpr float JET_X = -649, JET_Z = 196.4f;
  static bool jets() { return gEnv.season != Env::WINTER && gEnv.hour >= 7 && gEnv.hour < 23; }

  // Engine 86, inside the fence the map has. x: ahead, y from the grass.
  static mat4 engine() { return mAt({2338.0f, gTown.lift(2338.0f, -903.3f) + CURB, -903.3f}, -.366f); }

  // Sifton Bog: the boardwalk as OpenStreetMap has it, from the parking lot to the pond.
  static const std::vector<vec2> &walk() {
    static const std::vector<vec2> p{
        {-6066.0f, 1098.8f}, {-6069.0f, 1100.8f}, {-6071.0f, 1102.9f}, {-6075.4f, 1110.9f}, {-6075.5f, 1113.0f}, {-6073.2f, 1120.6f}, {-6069.8f, 1127.9f}, {-6067.6f, 1134.3f},
        {-6066.5f, 1138.2f}, {-6063.6f, 1146.3f}, {-6062.6f, 1150.2f}, {-6060.3f, 1158.7f}, {-6058.0f, 1165.6f}, {-6054.9f, 1172.5f}, {-6049.5f, 1184.9f}, {-6043.8f, 1197.2f},
        {-6042.6f, 1201.0f}, {-6037.5f, 1219.5f}, {-6035.8f, 1223.0f}, {-6033.2f, 1225.6f}, {-6027.7f, 1230.3f}, {-6024.8f, 1235.6f}, {-6024.3f, 1238.9f}, {-6024.6f, 1246.5f},
        {-6024.1f, 1249.4f}, {-6018.9f, 1260.6f}, {-6012.2f, 1278.5f}, {-6012.6f, 1280.9f}, {-6019.0f, 1285.7f}, {-6021.0f, 1286.5f}, {-6027.0f, 1287.1f}, {-6033.1f, 1287.4f},
        {-6038.0f, 1286.4f}, {-6044.5f, 1283.4f}, {-6048.0f, 1282.0f}, {-6058.4f, 1279.8f}, {-6065.3f, 1278.8f}, {-6077.1f, 1278.3f}, {-6083.5f, 1275.3f}, {-6085.5f, 1275.2f},
        {-6090.4f, 1277.4f}, {-6096.3f, 1280.8f}, {-6107.7f, 1282.3f}, {-6111.0f, 1283.7f}, {-6122.0f, 1293.9f}, {-6130.5f, 1305.7f}, {-6135.4f, 1312.0f}, {-6144.8f, 1315.0f},
        {-6154.7f, 1317.9f}, {-6165.0f, 1315.8f}, {-6171.7f, 1316.2f}};
    return p;
  }
  static bool bog(const TownTile &t) { return t.x0 < -5990 && t.x0 + Town::T > -6225 && t.z0 < 1380 && t.z0 + Town::T > 1085 && here(); }
  static float offWalk(vec2 q) {
    float d = 1e9f;
    const auto &p = walk();
    for (size_t i = 1; i < p.size(); i++) {
      const vec2 a = p[i - 1], e = p[i] - a, w = q - a;
      d = std::min(d, len(w - e * clampf(dot(w, e) / dot(e, e), 0, 1)));
    }
    return d;
  }
  // Nothing the map or its baker planted stands here.
  static bool keepOff(vec2 p) {
    if (p.x < -5990 && p.x > -6225 && p.y > 1085 && p.y < 1380 && here()) return offWalk(p) < 1.9f || (p.x < -6085 && (offWalk(p) < 14 || len(p - vec2{-6181, 1330}) < 48));  // round the pond the bog lies open
    if (fabsf(p.x + 112) < 22 && fabsf(p.y - 148) < 22 && here()) {
      const mat4 X = rink();
      const vec3 q = vec3{p.x, 0, p.y} - vec3{X.m[12], 0, X.m[14]};
      const float u = dot(q, xdir(X, {1, 0, 0})), v = -dot(q, xdir(X, {0, 0, 1}));
      return u > -1 && v > -1 && u < RINK_L + 1 && v < RINK_W + 1;
    }
    if (fabsf(p.x - 2338) < 15 && fabsf(p.y + 903.3f) < 15 && here()) {
      const mat4 X = engine();
      const vec3 q = vec3{p.x, 0, p.y} - vec3{X.m[12], 0, X.m[14]};
      return fabsf(dot(q, xdir(X, {1, 0, 0}))) < 11.5f && fabsf(dot(q, xdir(X, {0, 0, 1}))) < 2.6f;
    }
    return false;
  }
};
static void levelRinks(Town &t);  // grounds.h
// A mall stands where its plan says, the pack keeps the height its lot had. Foundation, holes and rubble go by h.base.
void Town::slab(TownHouse &h) {
  if (auto m = Mall::building(h)) h.base = m->base;
}
void Town::level() { Waters::level(*this), levelRinks(*this), Mall::level(*this); }
