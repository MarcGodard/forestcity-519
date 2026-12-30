// ---- the page CHARACTER of the menu ------------------------------------------
// Keep each group in sight beside a live preview.
struct PersonPage {
  enum { BODY, FACE, EYES, NOSE, MOUTH, HAIR, TOPS, LEGS, JEWELS, ARMS, TABS };
  enum { SHEET = 200, MINE, SURPRISE, UNDO, DONE };
  Person before;
  int outfit = 0, hair = 0;
  bool undo = false;
  int sheet = 0, row = 0, top = 0;
  bool first = false;  // before a new game
  float yaw = 0, angle = 0, wrist = 0, reach = .12f, zoom = 0, lift = .91f, t = 0;
  vec2 was{-1, -1};
  Rng luck{(uint32_t)time(nullptr) * 31u + 7};

  static Person &me() { return shopping.me; }
  void open(bool first_ = false) {
    first = first_, sheet = row = top = 0, yaw = -.23f, angle = wrist = zoom = 0, lift = .91f, t = 0, was = {-1, -1};
    undo = heldBefore = turning = false, drag = -1;
    if (!me().made()) me().hairOf(dressed(me(), shopping.outfit, shopping.hair, karma.step_), shopping.hair != 0);
    else if (shopping.hair) me().hairOf(player.look, true), me().hat(0), wear();  // what the barber did is his now
  }
  static void wear(int cut = 0) { shopping.dress(shopping.outfit, cut); }
  static bool own() { return !shopping.outfit && (me().v[Person::OWN] || !karma.step_); }
  std::vector<int> rows() const {
    typedef Person P;
    const int *v = me().v;
    std::vector<int> o{SHEET};
    const auto measures = [&](int first, int last) {
      for (int i = first; i <= last; ++i) o.push_back(P::SCULPT+i);
    };
    typedef Sculpt S;
    if (sheet == BODY) {
      o.insert(o.end(), {P::FEM, P::TALL, P::BUILD, P::SCULPT+S::MUSCLE, P::AGE, P::SKIN, P::FACE});
    } else if (sheet == FACE) {
      o.push_back(P::FACE);
      measures(S::WIDTH, S::JAW);
      measures(S::EARS, S::EAROUT);
      o.push_back(P::SCULPT+S::NECK);
    } else if (sheet == EYES) {
      o.push_back(P::EYES);
      measures(S::EYES, S::BROWS);
      o.push_back(P::GLASSES);
    } else if (sheet == NOSE) {
      measures(S::NOSE, S::NOSTRILS);
      o.push_back(P::FRECKLES);
    } else if (sheet == MOUTH) {
      measures(S::MOUTH, S::SMILE);
      measures(S::CHIN, S::CHINOUT);
      o.push_back(v[P::FEM] ? P::MAKEUP : P::BEARD);
    } else if (sheet == HAIR) {
      o.insert(o.end(), {P::HAIR, P::HAIRC, P::GREY, P::BROWS, v[P::FEM] ? P::MAKEUP : P::BEARD, P::GLASSES, P::HAT});
      if (me().hat()) o.push_back(P::HATC);
    } else if (sheet == JEWELS) {
      o.insert(o.end(), {P::EARRINGS, P::EARSIDE, P::PIERCING, P::METAL});
    } else if (sheet == ARMS) {
      o.insert(o.end(), {P::WATCH, P::WRIST, P::BRACELET, P::METAL, P::LEFTINK, P::RIGHTINK});
    } else {
      if (!own()) o.push_back(MINE);
      if (sheet == TOPS) {
        o.insert(o.end(), {P::TOP, P::TOPC});
        const int t = me().top();
        if (t <= 1 || (t >= 9 && t <= 11)) o.push_back(P::PRINT);
        if (second()) o.push_back(P::TOP2);
        if (me().canScarf()) o.push_back(P::SCARF);
        o.push_back(P::BAG);
        if (v[P::BAG]) o.push_back(P::BAGC);
      } else o.insert(o.end(), {P::LEGS, P::LEGSC, P::SHOE, P::SHOEC});
    }
    o.push_back(SURPRISE);
    if (undo) o.push_back(UNDO);
    o.push_back(DONE);
    return o;
  }
  // Keep the dyes together at the end without changing saved colour numbers.
  static int swatch(int id, int k) {
    if (id != Person::HAIRC) return k;
    static const int order[] = {0,14,1,15,2,16,17,6,3,20,18,4,19,5,7,21,8,9,10,11,12,13};
    return order[k];
  }
  static const char *second() {  // what else has a colour on such a top
    const int t = me().top();
    if (t == 6 || t == 10) return "Tie";
    if (t == 3 || t == 12 || t == 13) return "Shirt";
    return me().canScarf() && me().v[Person::SCARF] ? "Scarf" : nullptr;
  }
  static const char *name(int id) {
    static const char *n[Person::N] = {"", "", "Body", "Height", "Build", "Age", "Skin", "Hair", "Hair colour", "Beard", "Glasses", "Top", "Colour", "", "Trousers", "Colour", "Shoes", "Colour", "Hat", "Colour", "Face", "Eyes", "Make-up", "Freckles", ""};
    static const char *measure[Sculpt::N] = {
      "Face width", "Face length", "Temples", "Cheekbones", "Cheeks", "Jaw", "Chin width", "Chin length", "Chin depth", "Ear size", "Ear angle",
      "Eye size", "Spacing", "Eye tilt", "Eye depth", "Lid fold", "Brow ridge", "Brow angle", "Brow height",
      "Width", "Length", "Bridge", "Depth", "Tip angle", "Nostrils", "Width", "Height", "Upper lip", "Lower lip", "Corners", "Neck", "Muscle"
    };
    if (Person::slider(id)) return measure[id-Person::SCULPT];
    if (id == Person::EARRINGS) return "Earrings";
    if (id == Person::EARSIDE) return "Ear";
    if (id == Person::PIERCING) return "Nose";
    if (id == Person::METAL) return "All metal";
    if (id == Person::LEFTINK) return "Left tattoo";
    if (id == Person::RIGHTINK) return "Right tattoo";
    if (id == Person::WATCH) return "Watch";
    if (id == Person::WRIST) return "Watch wrist";
    if (id == Person::BRACELET) return "Other wrist";
    if (id == Person::BROWS) return "Brows";
    if (id == Person::GREY) return "Grey hair";
    if (id == Person::BAG) return "Bag";
    if (id == Person::BAGC) return "Bag colour";
    if (id == Person::PRINT) return "Pattern";
    if (id == Person::SCARF) return "Scarf";
    if (id == UNDO) return "UNDO SURPRISE";
    return id == Person::TOP2 ? second() : id == SHEET ? "" : id == MINE ? "PUT MY OWN CLOTHES ON" : id == SURPRISE ? "SURPRISE ME" : id == DONE ? "DONE" : n[id];
  }
  static std::string value(int id) {
    static const std::vector<const char *> n[Person::N] = {{}, {}, {"MAN", "WOMAN"}, {}, {"SLIGHT", "SLIM", "AVERAGE", "STURDY", "BROAD", "HEAVY", "VERY HEAVY"}, {"TWENTIES", "THIRTIES", "FORTIES", "FIFTIES", "SEVENTIES"}, {}, {"SHORT", "LONG", "AFRO", "SHAVED", "PONYTAIL", "BOB", "SPIKY", "CORNROWS", "RECEDING", "BUN", "MOHAWK", "CROP", "BRUSHED UP", "SHORT CURLS", "WAVY", "TAPER FADE", "HIGH PUFF", "COILS", "BALD", "SIDE PART"}, {},
      {"NONE", "GOATEE", "FULL", "STUBBLE", "MOUSTACHE", "MOUSTACHE + STUBBLE", "CHIN STRAP", "SHORT BOXED", "CHIN TUFT", "SIDEBURNS"}, {"NONE", "THIN FRAMES", "DARK FRAMES", "BROWN FRAMES", "SUNGLASSES", "THIN SUNGLASSES", "ROUND GOLD", "CAT EYE", "BROWLINE", "AVIATORS", "ROUND SUNGLASSES", "LARGE SUNGLASSES"}, {"T-SHIRT", "LONG SLEEVES", "HOODIE", "OPEN JACKET", "JACKET", "LONG COAT", "SUIT", "PUFFER", "TRACK TOP", "BUTTON SHIRT", "SHIRT AND TIE", "KNIT SWEATER", "DENIM JACKET", "LEATHER JACKET", "PARKA"}, {}, {}, {"STRAIGHT", "BAGGY", "SLIM", "SHORTS", "SKIRT", "JEANS", "PRESSED", "JOGGERS", "CARGO"}, {}, {"SKATE SHOES", "LEATHER SHOES", "BOOTS", "RUNNING SHOES", "HIGH TOPS", "CHELSEA BOOTS"}, {}, {"NONE", "BEANIE", "CAP", "CAP BACKWARDS", "BUCKET HAT", "FEDORA", "HIJAB", "TURBAN"}, {}, {}, {"BROWN", "HAZEL", "BLUE", "GREEN"}, {"NONE", "A LITTLE", "EVENING", "RED LIPS"}, {"NONE", "SOME"}, {}};
    if (id == Person::LEFTINK || id == Person::RIGHTINK) {
      static const char *ink[] = {"NONE", "WILD ROSES", "PINES", "COMPASS", "BANDS"};
      return ink[me().v[id]];
    }
    if (id >= Person::EARRINGS && id <= Person::WRIST) {
      static const char *options[][8] = {
        {"NONE", "STUD", "PEARL", "SMALL HOOP", "LARGE HOOP", "DOUBLE HOOP", "DROP", "STUD AND CUFF"},
        {"BOTH", "LEFT", "RIGHT"},
        {"NONE", "LEFT STUD", "RIGHT STUD", "LEFT RING", "RIGHT RING", "SEPTUM RING", "HORSESHOE"},
        {"SILVER", "GOLD", "ROSE GOLD", "BLACK STEEL"},
        {"NONE", "BLACK STRAP", "BROWN LEATHER", "METAL LINKS", "SPORT"},
        {"NONE", "BANGLES", "BEADS", "LEATHER BAND"},
        {"LEFT", "RIGHT"}
      };
      return options[id-Person::EARRINGS][me().v[id]];
    }
    if (id == Person::PRINT) {
      static const char *patterns[2][5] = {{"PLAIN", "STRIPES", "DOUBLE STRIPE", "LEAVES", "ARGYLE"}, {"PLAIN", "BUFFALO CHECK", "FINE CHECK", "PINSTRIPE", "TARTAN"}};
      return patterns[me().top() == 9 || me().top() == 10][me().v[id]];
    }
    if (id == Person::SCARF) return me().v[id] ? "WOOL" : "NONE";
    if (id == Person::BAG) return me().v[id] == 2 ? "SATCHEL" : me().v[id] ? "BACKPACK" : "NONE";
    if (id == Person::BROWS) {
      static const char *brows[] = {"NATURAL", "STRAIGHT", "ARCHED", "FINE"};
      return brows[me().v[id]];
    }
    if (id == Person::GREY) {
      static const char *grey[] = {"BY AGE", "NONE", "A LITTLE", "HALF", "MOSTLY", "SILVER"};
      return grey[me().v[id]];
    }
    if (id == Person::TALL) return fmt("%.0f CM", roundf(177 * me().scale()));
    if (id == Person::FACE) return fmt("%d OF %d", me().model() + 1, HEADS);
    return n[id].empty() ? "" : n[id][me().choice(id)];
  }
  void turn(int delta) { sheet = (sheet + delta + TABS) % TABS, row = top = 0, drag = -1; }
  void change(int id, int to) {
    Person &p = me();
    const int cut = id == UNDO ? hair : 0;
    if (id == MINE) p.v[Person::OWN] = 1, shopping.outfit = 0;
    else if (id == SURPRISE) {
      before = p, outfit = shopping.outfit, hair = shopping.hair, undo = true;
      p.surprise(luck), shopping.outfit = 0;
    } else if (id == UNDO) {
      p = before, shopping.outfit = outfit, undo = false;
      id = SURPRISE;
    } else {
      const int n = Person::count(id), k = (to + n) % n;
      if (id == Person::TOP) p.top(k);
      else if (id == Person::LEGS) p.legs(k);
      else if (id == Person::SHOE) p.shoes(k);
      else if (id == Person::FACE) p.model(k);
      else if (id == Person::HAIR) p.style(Person::cutNumber(k));
      else if (id == Person::BEARD) p.beard(k);
      else if (id == Person::GLASSES) p.frames(k);
      else if (id == Person::HAIRC) p.tint(k);
      else if (id == Person::HAT) p.hat(k);
      else p.v[id] = Person::slider(id) ? Sculpt::code(std::max(-4, std::min(4, to))) : k;
      if (((id >= Person::TOP && id <= Person::HATC) || (id >= Person::CUT && id <= Person::SCARF)) && !own())
        p.v[Person::OWN] = 1, shopping.outfit = 0;
    }
    if (id != SURPRISE) p.v[Person::FORM] = 1;
    wear(cut);
    const auto r = rows();
    if (const auto q = std::find(r.begin(), r.end(), id); q != r.end()) row = (int)(q - r.begin());
  }
  int current() const {
    const auto r = rows();
    return r[std::min(row, (int)r.size()-1)];
  }
  bool adjusting() const { return Person::slider(current()); }
  bool close(int id) const {
    if (id == DONE || id == SURPRISE || id == UNDO) return false;
    return sheet == JEWELS || (sheet >= FACE && sheet <= HAIR) || id == Person::AGE || id == Person::SKIN || id == Person::FACE;
  }

  // The first row holds the tabs. A swatch or a mark on a slider gets its own hit box.
  bool steer(int dx, int dy, bool ok, bool esc, bool ck, bool mv, bool held, vec2 mouse, int at, float dt) {
    const auto tick = [] { snd.play(SX_CLICK, .30f, 0, 1.6f); };
    t += dt;
    const auto r = rows();
    const int n = (int)r.size();
    row = std::min(row, n - 1);
    const bool start = held && !heldBefore;
    heldBefore = held;
    if (!held || dx || dy || ok) {
      if (drag >= 0 || turning) ck = mv = false;
      turning = false, drag = -1;
    }
    if (dy) row = (row + dy + n) % n, tick();
    const int over = at >= 1000 ? (at - 1000) / 32 : at >= 300 && at < 300 + n ? at - 300 : -1;
    if (!dy && (mv || ck || start) && over >= 0 && over < n && !turning && drag < 0) row = over;
    const int id = r[row];
    if (start && over == row && at >= 1000 && Person::slider(id)) drag = id;
    if (start && mouse.x > stage) turning = true;
    if (drag >= 0 && held && (mv || start)) {
      const int step = (int)clampf(floorf(9 * (mouse.x - rail) / span), 0, 8) - 4;
      if (Sculpt::steps(me().v[drag]) != step) change(drag, step), tick();
    } else if (ck && over == row && at >= 1000) {
      const int k = (at - 1000) % 32;
      if (!row) turn(k - sheet);
      else if (Person::slider(id)) change(id, k - 4);
      else if (Person::paints(id) && k < Person::count(id)) change(id, swatch(id, k));
      tick();
    } else {
      if (ck && over == row) {
        if (id < Person::N) dx = Menu::direction(at, mouse.x);
        else ok = true;
      }
      if ((ok || dx) && id == SHEET) turn(dx ? dx : 1), tick();
      else if ((ok || dx) && id < Person::N) {
        if (Person::slider(id)) change(id, ok ? 0 : Sculpt::steps(me().v[id]) + dx);
        else if (id == Person::HAIRC) {
          const int n = Person::count(id);
          int k = 0;
          while (k < n && swatch(id,k) != me().tint()) ++k;
          change(id, swatch(id,(k+n+(dx ? dx : 1))%n));
        } else change(id, me().choice(id) + (dx ? dx : 1));
        tick();
      } else if (ok && id == DONE) return true;
      else if (ok) change(id, 0), tick();
    }
    if (held && turning && !start && was.x >= 0) yaw += (mouse.x - was.x) * .012f;
    was = mouse;
    yaw = wrapPi(yaw);
    const int focus = current();
    const bool shirt = sheet == TOPS && focus < Person::N;
    const bool shoes = focus == Person::SHOE || focus == Person::SHOEC;
    const bool head = close(focus);
    const bool arm = sheet == ARMS && (focus == SHEET || focus < Person::N);
    const bool ear = sheet == JEWELS && head && focus != Person::PIERCING;
    const int *v = me().v;
    const bool other = focus == Person::BRACELET || (focus == Person::METAL && !v[Person::WATCH]);
    const bool tattoo = focus == Person::LEFTINK || focus == Person::RIGHTINK;
    reach = damp(reach, tattoo ? .61f : .12f, 10, dt);
    const bool right = tattoo ? focus == Person::RIGHTINK : arm ? (v[Person::WRIST] != other) : ear ? v[Person::EARSIDE] != 1 : !(v[Person::PIERCING] % 2);
    const float side = arm ? 1.49f : ear ? 1.06f : sheet == JEWELS && head ? .37f : 0;
    angle = damp(angle, side ? .23f + (right ? -side : side) : 0, 10, dt);
    wrist = damp(wrist, arm ? (right ? 1.f : -1.f) : 0.f, 10, dt);
    zoom = damp(zoom, head ? (sheet == HAIR ? .91f : sheet == JEWELS ? 1.078f : 1.f) : arm ? (tattoo ? 1.029f : 1.105f) : shirt ? .55f : shoes ? .881f : 0.f, 10, dt);
    lift = damp(lift, head ? 1.581f : shirt ? 1.195f : shoes ? .211f : .91f, 10, dt);
    return esc || (ck && at == 99);
  }
  float rail = 0, span = 1, stage = 1e9f;
  bool heldBefore = false, turning = false;
  int drag = -1;

  void draw(float x, float y, float w, float h) {
    stage = x + w;
    const auto r = rows();
    static const char *tabs[TABS] = {"BODY", "FACE", "EYES", "NOSE", "MOUTH", "HAIR", "TOPS", "LEGS", "JEWELS", "ARMS"};
    ink.plate(x, y, w, h, .94f, 10);
    Menu::heading(x, y, w, first ? "NEW CHARACTER" : "CHARACTER");
    const float tw = (w - 31) / 5;
    for (int k = 0; k < TABS; ++k) {
      const float a = x + 18 + k % 5 * tw, b = y + 72 + k / 5 * 41;
      Menu::tab(1000 + k, a, b, tw - 5, 36, k == sheet && !row, tabs[k], k == sheet && row);
    }
    float room = w - 36;
    const float step = 42;
    const int end = Menu::window(x + 18, y + 162, room, h - 180, (int)r.size() - 1, row - 1, top, step);
    rail = x + 18 + room * .34f, span = room * .66f - 10;
    for (int i = top + 1; i <= end; i++) {
      const int id = r[i];
      const bool on = i == row;
      const float q = y + 162 + step * (i - top - 1), mid = q + 18.5f;
      if (id >= Person::N) {
        Menu::row(300 + i, x + 18, q, room, 37, on, id == DONE && first ? "START GAME" : name(id));
      } else if (!Person::slider(id) && !Person::paints(id)) {
        Menu::row(300 + i, x + 18, q, room, 37, on, name(id), value(id), Menu::STEP);
      } else {
        const auto fg = Menu::rail(300 + i, x + 18, q, room, 37, on, name(id), rail);
        const int n = Person::count(id);
        const float pitch = span / n;
        const unsigned *paint = Person::paints(id);
        if (!paint) ink.box(rail + pitch * .5f, mid - 1, pitch * 8, 2, 1, Ink::C(on ? Menu::DARK : Menu::SOFT, .5f));
        for (int k = 0; k < n; k++) {
          const float l = rail + k * pitch;
          Menu::spot(l, q, pitch, 37, 1000 + i * 32 + k);
          if (paint) {
            const bool mine = swatch(id, k) == me().choice(id);
            ink.box(l + .5f, q + (mine ? 2 : 6), pitch - 1, mine ? 33 : 25, 3, Ink::C(paint[swatch(id, k)]),
                    {0, 0, 0, -1}, mine ? 2 : 1, mine ? fg : Ink::C(Menu::SOFT, .4f));
          } else {
            const bool mine = Sculpt::steps(me().v[id]) + 4 == k;
            const float a = mine ? 12 : 2, b = mine ? 22 : k == 4 ? 14 : 7;
            ink.box(l + (pitch - a) * .5f, mid - b * .5f, a, b, mine ? 4 : 1, fg);
          }
        }
      }
    }
  }
  static bool covered(const Look &l) { return l.hairT == 1 || l.hairT == 5 || l.hairT == 14; }
  std::string note() const {
    if (sheet == ARMS && current() != DONE && current() != SURPRISE && current() != UNDO && !player.look.bareWrists())
      return "Preview in short sleeves";
    if (sheet == JEWELS && close(current()) && covered(player.look)) return "Preview with hair up";
    return first ? "You can change your look later from Pause." : shopping.outfit ? "Wearing a shop outfit" : !own() ? "Dressed by karma" : "";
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
    pal[C_SKIN] = S(0x626462, M_PLAIN, .95f);
    stamp(b, wall, frame(f, {0, 1, 0}, cross(f, vec3{0, 1, 0}), p), pal);
    Look l = else_ ? who ? *who : Look() : me().made() || shopping.outfit ? player.look : dressed(me(), 0, shopping.hair, karma.step_);  // without what only the winter put on him
    if (!else_) {
      const int id = current();
      if (close(id)) l.bag = 0;
      if (sheet == JEWELS && close(id)) {
        if (covered(l)) l.hairT = 9;
        l.hatT = 0, l.phones = false;
      }
      if (sheet == ARMS && (id == SHEET || id < Person::N)) {
        l.bag = l.topT = l.hold = l.wear = l.pat = 0;
        l.shirt = l.longS = l.open = false;
      }
      if (sheet >= FACE && sheet <= HAIR && close(id) && id != Person::HAT && id != Person::HATC) {
        l.hatT = 0;
        if (me().made()) l.hairT = me().style();
        if ((sheet < HAIR && id != Person::GLASSES) || id == Person::BROWS) l.glasses = 0;
      }
    }
    vec3 aim = p + vec3{0, else_ ? .93f : lift*l.scale, 0};
    if (!else_ || who) {
      const Skel sk = walkSkel(p, a + yaw + (else_ ? 0 : angle), 0, 0, 0, 0, false, l, 0, false, 0, !else_);
      if (!else_ && fabsf(wrist) > .001f) {
        const int j = wrist > 0 ? J_HAR : J_HAL;
        aim = lerp(aim,lerp(sk.j[j],sk.j[j-1],reach),fabsf(wrist));
      }
      drawPerson(b, sk, l, 0);
    }
    R.dyn.upload(m, true);
    View v;
    const float s = l.scale, dist = else_ ? 5.2f : lerp(4.75f, 1.08f, zoom)*s;
    const float high = else_ ? .93f : lift*s;
    v.fov = .46f;
    v.at = aim;
    v.eye = v.at + f * dist + vec3{0, lerp(.35f, .04f, zoom) + .22f * smooth(.75f, .30f, high), 0};
    R.render(v, p + vec3{0, .8f, 0}, fb, pw, ph);
    gEnv = env, gTime = clock;
  }
};
static PersonPage personPage;
