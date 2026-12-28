// ---- the page CHARACTER of the menu ------------------------------------------
// The choices of person.h in two sheets, and the person himself beside them, turning in a painter's studio high over the town.
struct PersonPage {
  enum { SHEET = 100, MINE, SURPRISE, DONE };  // rows that are no number of a Person
  int sheet = 0, row = 0;
  bool first = false;  // before a new game
  float yaw = 0, zoom = 0, t = 0, still = 0;
  vec2 was{-1, -1};
  Rng luck{(uint32_t)time(nullptr) * 31u + 7};

  static Person &me() { return shopping.me; }
  void open(bool first_ = false) {
    first = first_, sheet = row = 0, yaw = -.35f, zoom = 0, t = 0, still = 1.5f, was = {-1, -1};
    if (!me().made()) me().hairOf(dressed(me(), shopping.outfit, shopping.hair, karma.step_));  // not of him in a toque
    else if (shopping.hair) me().hairOf(player.look), me().v[Person::HAT] = 0, wear();  // what the barber did is his now
  }
  static void wear() { shopping.dress(shopping.outfit, 0); }
  static bool own() { return !shopping.outfit && (me().v[Person::OWN] || !karma.step_); }
  std::vector<int> rows() const {
    typedef Person P;
    const int *v = me().v;
    std::vector<int> o{SHEET};
    if (!sheet) {
      o.insert(o.end(), {P::FEM, P::TALL, P::BUILD, P::AGE, P::SKIN, P::FACE, P::EYES, P::FRECKLES, P::HAIR, P::HAIRC, v[P::FEM] ? P::MAKEUP : P::BEARD, P::GLASSES});
    } else {
      if (!own()) o.push_back(MINE);
      o.insert(o.end(), {P::TOP, P::TOPC});
      if (second()) o.push_back(P::TOP2);
      o.insert(o.end(), {P::LEGS, P::LEGSC, P::SHOE, P::SHOEC, P::HAT});
      if (v[P::HAT]) o.push_back(P::HATC);
    }
    o.push_back(SURPRISE), o.push_back(DONE);
    return o;
  }
  static const char *second() {  // what else has a colour on such a top
    static const char *n[] = {nullptr, "Sleeves", nullptr, "Shirt", nullptr, nullptr, "Tie", nullptr, "Stripes"};
    return n[me().v[Person::TOP]];
  }
  static const char *name(int id) {
    static const char *n[Person::N] = {"", "", "Body", "Height", "Build", "Age", "Skin", "Hair", "Hair colour", "Beard", "Glasses", "Top", "Colour", "", "Trousers", "Colour", "Shoes", "Colour", "Hat", "Colour", "Face", "Eyes", "Make-up", "Freckles", ""};
    return id == Person::TOP2 ? second() : id == SHEET ? "" : id == MINE ? "PUT MY OWN CLOTHES ON" : id == SURPRISE ? "SURPRISE ME" : id == DONE ? "THAT IS ME" : n[id];
  }
  static std::string value(int id) {
    static const std::vector<const char *> n[Person::N] = {{}, {}, {"MAN", "WOMAN"}, {}, {"SLIGHT", "SLIM", "AVERAGE", "STURDY", "BROAD", "HEAVY", "VERY HEAVY"}, {"TWENTIES", "THIRTIES", "FORTIES", "FIFTIES", "SEVENTIES"}, {}, {"SHORT", "LONG", "AFRO", "SHAVED", "PONYTAIL", "BOB", "SPIKY", "CORNROWS", "RECEDING", "BUN", "MOHAWK", "SIDE PARTING", "BRUSHED UP", "SHORT CURLS", "WAVY"}, {},
      {"NONE", "GOATEE", "FULL", "STUBBLE"}, {"NONE", "THIN FRAMES", "DARK FRAMES", "BROWN FRAMES", "SUNGLASSES", "THIN SUNGLASSES"}, {"T-SHIRT", "LONG SLEEVES", "HOODIE", "OPEN JACKET", "JACKET", "LONG COAT", "SUIT", "WINTER JACKET", "TRACK TOP"}, {}, {}, {"STRAIGHT", "BAGGY", "SLIM", "SHORTS", "SKIRT"}, {}, {"SKATE SHOES", "LEATHER SHOES", "BOOTS"}, {}, {"NONE", "BEANIE", "CAP", "CAP BACKWARDS", "BUCKET HAT", "FEDORA"}, {}, {}, {"BROWN", "HAZEL", "BLUE", "GREEN"}, {"NONE", "A LITTLE", "EVENING", "RED LIPS"}, {"NONE", "SOME"}, {}};
    if (id == Person::TALL) return fmt("%.0f CM", roundf(177 * me().scale()));
    if (id == Person::FACE) return fmt("%d OF %d", me().v[id] + 1, FACES);
    return n[id].empty() ? "" : n[id][me().v[id]];
  }
  void change(int id, int to) {
    Person &p = me();
    if (id == MINE) p.v[Person::OWN] = 1, shopping.outfit = 0;
    else if (id == SURPRISE) p.surprise(luck), shopping.outfit = 0;
    else {
      const int n = Person::most(id) + 1;
      p.v[id] = (to + n) % n;
      if (id >= Person::TOP && !own()) p.v[Person::OWN] = 1, shopping.outfit = 0;  // what he picks he sees
    }
    p.v[Person::FORM] = 1;
    wear();
    const auto r = rows();  // a row above may have come or gone
    if (const auto q = std::find(r.begin(), r.end(), id); q != r.end()) row = (int)(q - r.begin());
  }
  bool face(int id) const { return id == Person::AGE || (id >= Person::SKIN && id <= Person::GLASSES) || (id >= Person::FACE && id < Person::N) || id == Person::HAT || id == Person::HATC; }

  // True when he is done. at: 300 + row, 1000 + 32 * row + colour, or 99.
  bool steer(int dx, int dy, bool ok, bool esc, bool ck, bool mv, bool held, vec2 mouse, int at, float dt) {
    const auto tick = [](float p = 1.6f) { snd.play(SX_CLICK, .30f, 0, p); };
    t += dt;
    const auto r = rows();
    const int n = (int)r.size();
    row = std::min(row, n - 1);
    if (dy) row = (row + dy + n) % n, tick();
    const int over = at >= 1000 ? (at - 1000) / 32 : at >= 300 && at < 300 + n ? at - 300 : -1;
    if ((mv || ck) && over >= 0 && over < n && !(held && turning)) row = over;
    const int id = r[row];
    bool go = false;
    if (ck && over == row) {
      if (at >= 1000) change(id, (at - 1000) % 32), tick(1.8f);
      else if (id == SHEET) dx = (mouse.x < sheetX) == sheet;
      else if (id < Person::N) dx = mouse.x < valueX ? -1 : 1;
      else go = true;
    } else if (ok) go = true;
    if (dx && id == SHEET) sheet ^= 1, tick(1.8f);
    else if (dx && id < Person::N) change(id, me().v[id] + dx), tick(dx > 0 ? 1.8f : 1.5f);
    else if (go && id == SHEET) sheet ^= 1, tick(1.8f);
    else if (go && id == DONE) return true;
    else if (go) change(id, id < Person::N ? me().v[id] + 1 : 0), tick(1.8f);
    if (!held) turning = false;
    else if (was.x >= 0 && mouse.x > stage) {  // the button is down beside the sheet: he is turned by hand
      turning = true;
      yaw += (mouse.x - was.x) * .012f, still = 3;
    }
    was = mouse;
    if ((still -= dt) < 0) yaw += dt * .55f;
    yaw = wrapPi(yaw);
    zoom = damp(zoom, face(id) ? 1.f : 0.f, 6, dt);
    return esc || (ck && at == 99);
  }
  float valueX = 0, sheetX = 0, stage = 1e9f;
  bool turning = false;

  void draw(float x, float y, float w, float h, const std::function<void(float, float, float, float, int)> &spot) {
    const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    ink.plate(x, y, w, h, .88f, 12);
    stage = x + w;
    const auto r = rows();
    const float rh = std::min(41.f, (h - 24) / r.size()), vw = 306, vx = x + w - vw - 24;
    valueX = vx + vw * .5f, sheetX = x + w * .5f;
    for (int i = 0; i < (int)r.size(); i++) {
      const int id = r[i];
      const float yy = y + 12 + rh * (i + .5f), bh = rh - 6;
      const bool on = i == row;
      if (id < Person::N && Person::paints(id)) {  // before the row they lie on: the first that is hit counts
        const int n = Person::most(id) + 1;
        for (int k = 0; k < n; k++) spot(vx + k * vw / n, yy - rh * .5f, vw / n, rh, 1000 + i * 32 + k);
      }
      spot(x + 12, yy - rh * .5f, w - 24, rh, 300 + i);
      if (id == SHEET) {
        static const char *n[] = {"PERSON", "CLOTHES"};
        const float hw = (w - 24) / 2;
        for (int k = 0; k < 2; k++) {
          const float a = x + 12 + k * hw;
          ink.box(a + 2, yy - bh * .5f, hw - 4, bh, 7, C(k == sheet ? Ink::CAB : 0x24222a, k == sheet && !on ? .72f : 1));
          ink.text(FN_CAPS, 19, a + hw * .5f, yy + .5f, C(k == sheet ? Ink::NIGHT : Ink::PAPER), n[k], 0);
        }
        continue;
      }
      if (id >= Person::N) {
        ink.box(x + 14, yy - bh * .5f, w - 28, bh, 7, C(on ? Ink::CAB : 0x3e3a46));
        ink.text(FN_CAPS, 19, x + w * .5f, yy + .5f, C(on ? Ink::NIGHT : Ink::PAPER), id == DONE && first ? "THAT IS ME, LET ME OUT" : name(id), 0);
        continue;
      }
      if (on) ink.box(x + 14, yy - rh * .5f + 1.5f, w - 28, rh - 3, 7, C(0x34313b));
      ink.text(FN_BODY, 20, x + 28, yy, C(Ink::PAPER), name(id));
      if (const unsigned *c = Person::paints(id)) {
        const int n = Person::most(id) + 1;
        const float s = vw / n;
        for (int k = 0; k < n; k++) {
          const bool his = k == me().v[id];
          if (his) ink.box(vx + k * s - 1, yy - bh * .5f - 1, s + 2, bh + 2, 4, C(on ? Ink::CAB : Ink::PAPER));
          else ink.box(vx + k * s + .5f, yy - bh * .5f + 3, s - 1, bh - 6, 4, C(0x55525e));
          ink.box(vx + k * s + 1.5f, yy - bh * .5f + (his ? 2 : 4), s - 3, bh - (his ? 4 : 8), 3, C(c[k]));
        }
        continue;
      }
      ink.box(vx, yy - bh * .5f, vw, bh, 6, C(on ? Ink::CAB : 0x24222a));
      ink.text(FN_CAPS, 17, vx + vw * .5f, yy + .5f, C(on ? Ink::NIGHT : Ink::PAPER), value(id), 0);
      for (float s : {-1.f, 1.f}) ink.icon(IC_CHEV, vx + vw * .5f + s * (vw * .5f - 15), yy, 12, C(on ? Ink::NIGHT : Ink::DUST), Ink::Fx(), s * PI / 2);
    }
  }
  std::string note() const {
    return first ? "You can change all of this later: PAUSE, CHARACTER." : shopping.outfit ? "He wears what he bought last." : !own() ? "His karma has dressed him." : "";
  }

  // In place of the street: always a clear morning, whatever goes on below. who: somebody else than he is now.
  void scene(vec3 town, GLuint fb, int pw, int ph, float scale, bool else_ = false, const Look *who = nullptr) {
    const Env env = gEnv;
    const float clock = gTime;
    gEnv.hour = 10.5f, gEnv.utc = 0, gEnv.rain = gEnv.wet = gEnv.fog = gEnv.snow = gEnv.white = gEnv.cloud = 0, gEnv.rose = false, gEnv.season = Env::SUMMER, gEnv.real = false;
    gTime = t;
    R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
    R.insts.clear(), R.lights.clear();
    R.edge.k = {0, 0, 0, 0}, R.edge.dark = 0;  // of the street, which sets both again for its next picture
    const vec3 p{floorf(town.x), 420, floorf(town.z)}, sun = norm(flat(Env::orb(gEnv.hour, gEnv.dec())));
    const float a = atan2f(sun.z, sun.x) + .62f;
    const vec3 f{cosf(a), 0, sinf(a)}, rt = cross(vec3{0, 1, 0}, f);  // f: from him to the eye
    static Mesh m, wall;
    m.clear();
    MB b(&m, true);
    if (wall.v.empty())
      ::sheet(wall, 24, 40, [](float u, float v) {  // floor and wall in one, without a corner
        const float q = v * 16, z = (u - .5f) * 26, R_ = 2.5f, e = 7 - q;
        if (e > -3) return vec3{e, 0, z};
        const float k = (-3 - e) / R_;
        return k < PI / 2 ? vec3{-3 - R_ * sinf(k), R_ * (1 - cosf(k)), z} : vec3{-3 - R_, R_ + (k - PI / 2) * R_ * 2, z};
      }, [](float, float, vec3) { return slot(C_SKIN); });
    Finish pal[C_N];
    pal[C_SKIN] = S(0x5f7a70, M_PLAIN, .95f);
    stamp(b, wall, frame(f, {0, 1, 0}, cross(f, vec3{0, 1, 0}), p), pal);
    const Look l = else_ ? who ? *who : Look() : me().made() || shopping.outfit ? player.look : dressed(me(), 0, shopping.hair, karma.step_);  // without what only the winter put on him
    if (!else_ || who) drawPerson(b, walkSkel(p, a + yaw, 0, 0, 0, 0, false, l, 0), l, 0);
    R.dyn.upload(m, true);
    View v;
    const float s = l.scale, dist = lerp(5.2f, 1.75f, zoom), high = lerp(.93f, 1.55f * s, zoom);
    v.fov = .46f;
    const float side = dist * tanf(v.fov * .5f) * (float)pw / std::max(1, ph) * .46f;  // he stands in the free part of the picture
    v.at = p + vec3{0, high, 0} - rt * side;
    v.eye = v.at + f * dist + vec3{0, lerp(.35f, .04f, zoom), 0};
    R.render(v, p + vec3{0, .8f, 0}, fb, pw, ph);
    gEnv = env, gTime = clock;
  }
};
static PersonPage personPage;
