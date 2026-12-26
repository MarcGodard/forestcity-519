// ---- rooms behind doors that the map does not have: a warehouse, a shop after hours, a storage unit, a freight car ----
// Built of boxes round their own way in: x inwards from the door, y up from the floor, z to the right. One stands at a time, inside the walls of the real building, see Burgle::enter().
struct Den {
  enum Kind { DEPOT, SHOP, UNIT, WAGON, KINDS };
  struct Box {
    vec3 lo, hi;
    int surf;
  };
  struct Spot {  // room for something worth taking: its middle, on what it stands
    vec3 p;
    float yaw;
  };
  int kind = 0;
  float N = 0, L = 0, R = 0, H = 0;  // how far in, to the left, to the right, up
  std::vector<Box> box;
  std::vector<Spot> spot;
  vec3 back, panel, basket, hide;  // back: before the other way out; panel: where the alarm hangs; basket: where the dog sleeps; hide: where somebody would crouch
  bool hasBack = false;
  Mesh m;
  GpuMesh gpu;

  void put(vec3 a, vec3 b, Finish f, int surf = -1) {
    const vec3 lo{std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}, hi{std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)};
    MB k(&m);
    k.st = f;
    k.bbox(lo, hi);
    if (surf >= 0) box.push_back({lo, hi, surf});
  }
  void rod(vec3 a, vec3 b, float r, Finish f, int n = 10) {
    MB k(&m);
    k.st = f;
    k.cyl(a, b, r, r, n, true);
  }
  void shell(float n, float l, float r, float h, Finish floor, Finish wall, Finish top, int surf) {
    N = n, L = l, R = r, H = h;
    const float t = .25f;
    put({-t, -t, -L - t}, {N + t, 0, R + t}, floor, surf);
    put({-t, H, -L - t}, {N + t, H + t, R + t}, top, SF_WOOD);
    put({-t, 0, -L - t}, {0, H, R + t}, wall, SF_BRICK), put({N, 0, -L - t}, {N + t, H, R + t}, wall, SF_BRICK);
    put({0, 0, -L - t}, {N, H, -L}, wall, SF_BRICK), put({0, 0, R}, {N, H, R + t}, wall, SF_BRICK);
  }
  void leaf(float x, float z, bool far_, Finish f) {  // a door in the wall across x
    const float s = far_ ? -1.f : 1.f;
    put({x, 0, z - .56f}, {x + s * .03f, 2.18f, z + .56f}, S(0x3a3c40, M_PLAIN, .5f)), put({x, 0, z - .48f}, {x + s * .06f, 2.1f, z + .48f}, f);
    put({x + s * .06f, .98f, z + .30f}, {x + s * .12f, 1.03f, z + .42f}, S(0xb8bcc0, M_METAL, .3f, 0, .8f));
  }
  void carton(float x, float y, float z, float a, float b, float c, Rng &g, int surf = -1) {
    const vec3 col = rgb(0xa8824e) * g.r(.75f, 1.1f);
    put({x - a, y, z - b}, {x + a, y + c, z + b}, S(col, M_PLAIN, .85f), surf);
    put({x - a - .002f, y + c - .002f, z - .03f}, {x + a + .002f, y + c + .003f, z + .03f}, S(rgb(0xd8c79a), M_PLAIN, .4f));
    if (g.chance(.5f)) put({x - a - .004f, y + c * .4f, z - b * .5f}, {x - a, y + c * .7f, z + b * .3f}, S(0xe8e4d8, M_PLAIN, .6f));
  }
  void pallet(float x, float z, Rng &g, int load) {  // load: layers of cartons
    const Finish w = S(0x9a7a50, M_WOOD, .85f);
    for (float a : {-.5f, 0.f, .5f}) put({x - .6f, 0, z + a - .05f}, {x + .6f, .1f, z + a + .05f}, w);
    for (float a = -.55f; a < .5f; a += .19f) put({x + a, .1f, z - .55f}, {x + a + .13f, .13f, z + .55f}, w);
    for (int i = 0; i < load; i++)
      for (float a : {-.29f, .29f})
        for (float b : {-.27f, .27f})
          if (i + 1 < load || g.chance(.8f)) carton(x + a, .13f + i * .36f, z + b, .275f, .255f, .35f, g);
    box.push_back({{x - .6f, 0, z - .55f}, {x + .6f, .13f + load * .36f, z + .55f}, SF_WOOD});
  }
  void shelf(float x0, float x1, float z, float deep, float s, Rng &g, bool heavy) {  // against or before a wall; s: the way it looks along z
    const Finish post = heavy ? S(0x2a4a8a, M_METAL, .5f, 0, .3f) : S(0x9aa0a4, M_METAL, .45f, 0, .4f), board = heavy ? S(0xc8641e, M_METAL, .5f, 0, .2f) : S(0xd8d6d0, M_PLAIN, .5f);
    const float up = heavy ? 3.4f : 1.9f, step = heavy ? 1.25f : .45f, z1 = z + s * deep;
    for (float x = x0; x < x1 + .01f; x += std::max(.5f, (x1 - x0) / (heavy ? 3 : 2)))
      for (float q : {z, z1 - s * .06f}) put({x - .03f, 0, q}, {x + .03f, up, q + s * .06f}, post);
    for (float y = heavy ? step : .12f; y < up; y += step) {
      put({x0, y - .05f, z}, {x1, y, z1}, board);
      const bool free_ = heavy ? y < 1.4f : y > .9f && y < 1.2f;
      const float mid = (x0 + x1) * .5f;
      if (free_) spot.push_back({{mid, y, z + s * deep * .55f}, s > 0 ? PI / 2 : -PI / 2});
      for (float x = x0 + .3f; x < x1 - .2f;) {
        const float a = heavy ? g.r(.22f, .42f) : g.r(.06f, .15f);
        if (!(free_ && fabsf(x + a - mid) < a + .42f) && g.chance(.8f)) {
          if (heavy) carton(x + a, y, z + s * deep * .5f, a, deep * .4f, g.r(.35f, .8f), g);
          else put({x, y, z + s * .06f}, {x + 2 * a, y + g.r(.12f, .32f), z1 - s * .05f}, S(vec3{g.r(.2f, .85f), g.r(.2f, .8f), g.r(.2f, .8f)}, M_PLAIN, .5f));
        }
        x += 2 * a + (heavy ? .12f : .03f);
      }
    }
    if (heavy)
      for (float x = x0 + .3f; x < x1 - .4f; x += 1.0f) carton(x + .2f, 0, z + s * deep * .5f, .34f, deep * .4f, g.r(.4f, .9f), g);
    box.push_back({{x0 - .03f, 0, std::min(z, z1)}, {x1 + .03f, up, std::max(z, z1)}, SF_METAL});
  }
  void keypad(vec3 p) {  // on the wall across x
    panel = p;
    put(p + vec3{0, -.12f, -.09f}, p + vec3{.04f, .12f, .09f}, S(0xe4e2dc, M_PLAIN, .5f)), put(p + vec3{.04f, .02f, -.06f}, p + vec3{.045f, .09f, .06f}, S(0x274a2c, M_PLAIN, .3f));
    for (int i = 0; i < 9; i++) put(p + vec3{.04f, -.09f + i / 3 * .035f, -.05f + i % 3 * .037f}, p + vec3{.05f, -.065f + i / 3 * .035f, -.025f + i % 3 * .037f}, S(0x55585c, M_PLAIN, .5f));
  }
  // Something of a house or a hut that fits nowhere better.
  void chair(float x, float z, Finish f) {
    put({x - .22f, .42f, z - .22f}, {x + .22f, .48f, z + .22f}, f), put({x + .18f, .48f, z - .22f}, {x + .23f, .95f, z + .22f}, f);
    for (float a : {-.2f, .16f})
      for (float b : {-.2f, .16f}) put({x + a, 0, z + b}, {x + a + .04f, .42f, z + b + .04f}, f);
  }

  void build(int k) {
    *this = Den();
    kind = k;
    Rng g(9001 + k * 77);
    const Finish wood = S(0x7a5a38, M_WOOD, .7f), dark = S(0x26282c, M_PLAIN, .5f), steel = S(0xa8acb0, M_METAL, .35f, 0, .7f), white = S(0xe8e6e0, M_PLAIN, .5f);
    if (k == DEPOT) {
      shell(16, 5, 6, 4.4f, S(0x7c7e7e, M_STONE, .8f), S(0xb4b8b4, M_CORRUGATE, .6f), S(0x8a8e90, M_CORRUGATE, .6f), SF_CONCRETE);
      leaf(0, 0, false, S(0x4a5a62, M_PLAIN, .5f)), keypad({.0f, 1.45f, -1.1f});
      put({.8f, .001f, -.9f}, {15.2f, .006f, -.8f}, S(0xd8b020, M_PAINT, .6f)), put({.8f, .001f, .8f}, {15.2f, .006f, .9f}, S(0xd8b020, M_PAINT, .6f));  // the way between the racks
      shelf(3.2f, 7.4f, -2.1f, 1.0f, -1, g, true), shelf(8.6f, 12.8f, -2.1f, 1.0f, -1, g, true), shelf(3.2f, 7.4f, 1.7f, 1.0f, 1, g, true);
      shelf(8.6f, 12.8f, 1.7f, 1.0f, 1, g, true), shelf(4.2f, 8.4f, 5.95f, 1.0f, -1, g, true);
      pallet(10.6f, 5.0f, g, 3), pallet(12.2f, 5.1f, g, 2), pallet(14.6f, -4.1f, g, 4), pallet(2.0f, -4.2f, g, 2);
      for (float x = 0; x < 16.1f; x += 4)  // ribs of the hall
        for (float z : {-5.f, 5.82f}) put({x - .1f, 0, z}, {x + .1f, 4.4f, z + .18f}, S(0x8e9494, M_METAL, .5f, 0, .3f));
      for (float x : {4.f, 8.f, 12.f}) put({x - .08f, 4.1f, -5}, {x + .08f, 4.4f, 6}, S(0x8e9494, M_METAL, .5f, 0, .3f)), put({x - 1, 4.0f, -.12f}, {x + 1, 4.08f, .12f}, S(0xd8dcdc, M_PLAIN, .5f));
      put({15.94f, 0, -1.7f}, {16, 3.3f, 1.7f}, S(0xc8ccc8, M_CORRUGATE, .5f));  // the roller door
      put({15.9f, 0, -1.85f}, {16, 3.5f, -1.7f}, S(0x2a2c30, M_PLAIN, .5f)), put({15.9f, 0, 1.7f}, {16, 3.5f, 1.85f}, S(0xd8b020, M_PLAIN, .5f));
      // a desk by the way in, for papers and a thermos
      put({.5f, .70f, 3.4f}, {1.2f, .74f, 5.0f}, wood), put({.5f, 0, 3.4f}, {1.2f, .7f, 3.45f}, dark), put({.5f, 0, 4.95f}, {1.2f, .7f, 5.0f}, dark), box.push_back({{.5f, 0, 3.4f}, {1.2f, .74f, 5.0f}, SF_WOOD});
      put({.6f, .74f, 3.6f}, {.9f, .75f, 3.82f}, white), put({.66f, .75f, 3.62f}, {.95f, .76f, 3.84f}, S(0xe8d890, M_PLAIN, .6f)), rod({.7f, .74f, 4.8f}, {.7f, .98f, 4.8f}, .045f, S(0x2a5a3a, M_METAL, .4f, 0, .4f));
      chair(1.7f, 4.2f, dark), spot.push_back({{.85f, .74f, 4.3f}, 0});
      put({0, 1.5f, 3.7f}, {.02f, 2.1f, 4.6f}, S(0xc89a60, M_PLAIN, .8f)), put({.02f, 1.7f, 3.8f}, {.025f, 2.0f, 4.05f}, white), put({.02f, 1.6f, 4.2f}, {.025f, 1.95f, 4.45f}, S(0xf0dca0, M_PLAIN, .7f));
      // a fork lift, plugged in for the night
      put({13.0f, .25f, 3.4f}, {14.5f, .95f, 4.5f}, S(0xe0981c, M_CARPAINT, .4f)), put({14.2f, .95f, 3.4f}, {14.7f, 1.25f, 4.5f}, dark), put({13.6f, .95f, 3.7f}, {14.1f, 1.1f, 4.2f}, dark);
      for (float x : {13.1f, 14.4f})
        for (float z : {3.45f, 4.45f}) rod({x, .24f, z - .1f}, {x, .24f, z + .1f}, .24f, S(0x17181a, M_RUBBER, .9f), 14), rod({x - .05f, .95f, z}, {x - .05f, 2.1f, z}, .03f, dark, 6);
      put({13.0f, 2.08f, 3.4f}, {14.4f, 2.13f, 4.5f}, dark), put({12.8f, .06f, 3.6f}, {12.92f, 2.5f, 3.72f}, steel), put({12.8f, .06f, 4.2f}, {12.92f, 2.5f, 4.32f}, steel);
      put({11.8f, .06f, 3.62f}, {12.8f, .1f, 3.74f}, steel), put({11.8f, .06f, 4.18f}, {12.8f, .1f, 4.3f}, steel), box.push_back({{12.7f, 0, 3.4f}, {14.7f, 2.1f, 4.5f}, SF_METAL});
      spot.push_back({{14.6f, .13f + 4 * .36f, -4.1f}, 0}), spot.push_back({{2.0f, .13f + 2 * .36f, -4.2f}, 0});
      put({15.95f, 0, -3.36f}, {16, 2.1f, -2.4f}, S(0x5a6a72, M_PLAIN, .5f)), put({15.9f, 2.25f, -3.2f}, {15.98f, 2.45f, -2.55f}, S(0x40d070, M_GLOW, .4f, .5f));  // way out
      back = {15.2f, 0, -2.88f}, hasBack = true, basket = {2.6f, 0, 5.2f}, hide = {14.6f, 0, 5.3f};
      put({2.2f, 0, 4.9f}, {3.0f, .06f, 5.6f}, S(0x7a3a34, M_CLOTH, .95f));  // the blanket of the dog, whether he is in or not
    } else if (k == SHOP) {
      shell(8.4f, 3, 3, 3, S(0x9c9488, M_PLAIN, .35f), S(0xd8d4c8, M_PLAIN, .6f), S(0xe4e2dc, M_PLAIN, .8f), SF_CONCRETE);
      leaf(0, 0, false, steel), keypad({.0f, 1.45f, -.95f});
      put({0, .5f, -2.8f}, {.02f, 2.4f, -1.3f}, S(0x101418, M_PLAIN, .15f)), put({0, .5f, 1.0f}, {.02f, 2.4f, 2.8f}, S(0x101418, M_PLAIN, .15f));  // the window from inside, blinds down
      for (float y = .55f; y < 2.4f; y += .09f) put({.02f, y, 1.02f}, {.05f, y + .06f, 2.78f}, white), put({.02f, y, -2.78f}, {.05f, y + .06f, -1.32f}, white);
      shelf(1.0f, 3.2f, -2.98f, .42f, 1, g, false), shelf(3.5f, 5.6f, -2.98f, .42f, 1, g, false), shelf(1.0f, 3.2f, 2.98f, .42f, -1, g, false);
      put({2.0f, 0, -.65f}, {3.2f, .8f, .25f}, wood, SF_WOOD), put({1.95f, .8f, -.7f}, {3.25f, .84f, .3f}, white), spot.push_back({{2.6f, .84f, -.2f}, 0});
      put({4.3f, 0, .9f}, {4.85f, .98f, 2.98f}, S(0x3a4a58, M_PLAIN, .5f), SF_WOOD), put({4.25f, .98f, .85f}, {4.9f, 1.02f, 2.98f}, wood), spot.push_back({{4.55f, 1.02f, 2.5f}, PI});
      put({4.4f, 1.02f, 1.3f}, {4.8f, 1.14f, 1.75f}, dark), put({4.6f, 1.14f, 1.35f}, {4.64f, 1.42f, 1.7f}, dark), put({4.59f, 1.17f, 1.37f}, {4.6f, 1.4f, 1.68f}, S(0x284058, M_GLOW, .3f, .10f));  // the till, asleep and empty
      put({4.4f, .985f, 1.32f}, {4.42f, 1.0f, 1.7f}, steel);
      put({5.8f, 0, -3}, {5.9f, 3, -.55f}, white, SF_WOOD), put({5.8f, 0, .55f}, {5.9f, 3, 3}, white, SF_WOOD), put({5.8f, 2.15f, -.55f}, {5.9f, 3, .55f}, white);  // the room behind
      shelf(6.2f, 8.2f, -2.98f, .5f, 1, g, false);
      carton(7.8f, 0, 2.4f, .4f, .35f, .5f, g, SF_WOOD), carton(7.75f, .5f, 2.45f, .3f, .3f, .4f, g), carton(6.9f, 0, 2.6f, .3f, .3f, .45f, g, SF_WOOD), spot.push_back({{6.9f, .45f, 2.6f}, 0});
      put({6.0f, .72f, 1.2f}, {6.6f, .76f, 1.9f}, wood), put({6.0f, 0, 1.2f}, {6.05f, .72f, 1.9f}, wood), put({6.55f, 0, 1.2f}, {6.6f, .72f, 1.9f}, wood), box.push_back({{6.0f, 0, 1.2f}, {6.6f, .76f, 1.9f}, SF_WOOD});
      rod({6.3f, .76f, 1.4f}, {6.3f, .85f, 1.4f}, .04f, S(0xb84030, M_PLAIN, .4f));  // somebody's mug
      leaf(8.4f, .2f, true, S(0x5a5048, M_PLAIN, .5f)), put({8.34f, 2.25f, -.1f}, {8.4f, 2.42f, .5f}, S(0x40d070, M_GLOW, .4f, .5f));
      back = {7.7f, 0, .2f}, hasBack = true, basket = {7.2f, 0, -1.6f}, hide = {7.6f, 0, 1.4f};
    } else if (k == UNIT) {
      shell(5.6f, 1.6f, 1.6f, 2.6f, S(0x8a8a86, M_STONE, .85f), S(0xc4c4bc, M_CORRUGATE, .6f), S(0xa8aaa8, M_CORRUGATE, .6f), SF_CONCRETE);
      put({0, 0, -1.3f}, {.05f, 2.25f, 1.3f}, S(0xc86a28, M_CORRUGATE, .5f)), put({.05f, .1f, -.2f}, {.09f, .14f, .2f}, steel);  // the roll door, pulled down behind him
      panel = {0, 1.4f, -1.45f};
      put({3.4f, .14f, .55f}, {5.3f, .42f, 1.5f}, S(0x6a4a5a, M_CLOTH, .95f)), put({3.4f, .42f, 1.25f}, {5.3f, .85f, 1.5f}, S(0x6a4a5a, M_CLOTH, .95f)), put({3.4f, .14f, .55f}, {3.6f, .62f, 1.5f}, S(0x6a4a5a, M_CLOTH, .95f)), put({5.1f, .14f, .55f}, {5.3f, .62f, 1.5f}, S(0x6a4a5a, M_CLOTH, .95f));
      box.push_back({{3.4f, 0, .55f}, {5.3f, .45f, 1.5f}, SF_WOOD}), spot.push_back({{4.3f, .43f, .9f}, -PI / 2});  // a sofa nobody wanted and nobody threw away
      carton(1.3f, 0, 1.2f, .3f, .3f, .45f, g, SF_WOOD), carton(1.32f, .45f, 1.22f, .28f, .28f, .4f, g), carton(2.1f, 0, 1.2f, .32f, .3f, .5f, g, SF_WOOD), spot.push_back({{2.1f, .5f, 1.2f}, 0});
      put({1.6f, 0, -1.58f}, {3.0f, .78f, -1.05f}, wood, SF_WOOD), put({1.55f, .78f, -1.59f}, {3.05f, .82f, -1.0f}, wood), spot.push_back({{2.0f, .82f, -1.3f}, PI / 2}), spot.push_back({{2.7f, .82f, -1.3f}, PI / 2});
      for (float y : {.1f, .33f, .56f}) put({1.65f, y, -1.05f}, {2.95f, y + .2f, -1.03f}, S(0x8a6a48, M_WOOD, .6f)), put({2.25f, y + .09f, -1.03f}, {2.35f, y + .12f, -1.0f}, steel);
      rod({4.0f, 0, -1.3f}, {4.0f, 1.45f, -1.3f}, .02f, steel), rod({4.0f, 1.4f, -1.3f}, {4.0f, 1.7f, -1.3f}, .17f, S(0xd8c090, M_PLAIN, .8f), 14), rod({4.0f, 0, -1.3f}, {4.0f, .03f, -1.3f}, .14f, steel, 14);
      carton(4.8f, 0, -1.2f, .35f, .32f, .55f, g, SF_WOOD), carton(5.2f, .55f, -1.2f, .2f, .3f, .3f, g), spot.push_back({{4.7f, .55f, -1.2f}, 0});
      for (float x : {3.25f, 3.32f}) put({x, 0, -1.55f}, {x + .02f, 1.9f, -1.47f}, S(x > 3.3f ? 0xd83848 : 0xd83848, M_PLAIN, .3f));  // skis
      basket = {3.0f, 0, 0}, hide = {5.1f, 0, -.4f};
    } else {
      shell(2.7f, 8.2f, 8.2f, 2.75f, S(0x6a5236, M_WOOD, .85f), S(0x7e6242, M_WOOD, .8f), S(0x9a9a94, M_METAL, .6f, 0, .3f), SF_WOOD);
      for (float z = -8; z < 8.1f; z += 1.0f)
        for (float x : {0.f, 2.64f}) put({x, 0, z - .04f}, {x + .06f, 2.75f, z + .04f}, S(0x8a8c88, M_METAL, .6f, 0, .3f));
      put({0, .05f, -1.5f}, {.07f, 2.6f, 1.5f}, S(0x8a4a30, M_CORRUGATE, .6f)), put({2.63f, .05f, -1.5f}, {2.7f, 2.6f, 1.5f}, S(0x8a4a30, M_CORRUGATE, .6f));
      panel = {0, 1.4f, 1.9f};
      Rng q(41);
      for (float z = -7.6f; z < -2.4f; z += .95f)
        for (float x : {.45f, 1.05f, 2.25f})
          if (int n = 1 + q.i(3); !(x > 1.5f && z > -4)) {
            for (int i = 0; i < n; i++) carton(x, i * .5f, z, .28f, .4f, .49f, q);
            box.push_back({{x - .28f, 0, z - .4f}, {x + .28f, n * .5f, z + .4f}, SF_WOOD});
          }
      spot.push_back({{2.2f, 0, -3.1f}, PI}), spot.push_back({{1.65f, 0, -2.0f}, PI / 2});
      for (float z = 4.2f; z < 7.6f; z += 1.3f) {
        put({1.5f, .0f, z - .5f}, {2.6f, 1.0f, z + .5f}, S(0x9a7a4a, M_WOOD, .8f), SF_WOOD);
        for (float y : {.0f, .45f, .9f}) put({1.48f, y, z - .52f}, {2.62f, y + .1f, z + .52f}, S(0x7a5c34, M_WOOD, .8f));
        spot.push_back({{1.9f, 1.0f, z}, PI});
      }
      put({.3f, 0, 6.4f}, {1.1f, .55f, 7.6f}, S(0x55626a, M_PLAIN, .6f), SF_WOOD), put({.28f, .5f, 6.38f}, {1.12f, .56f, 7.62f}, steel);  // a chest that is not on any list
      basket = {1.0f, 0, 3.0f}, hide = {.8f, 0, 5.6f};
    }
    MB(&m).X = mat4();
  }
};
