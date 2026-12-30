// Portable ClipTape. Keep the player at 30 Hz and a few neighbours at 10 Hz.
// Only small integers travel. The receiving game supplies the city and plans the shots.
#include <zlib.h>
struct ClipTape::Pocket {
  static constexpr int STEP = 4, LAST = 240, LIMIT = 92 * 1024;
  static constexpr int CARS = 8, PEOPLE = 10, GUESTS = 2;
  static constexpr int LIGHTS = VL_HEAD | VL_LEFT | VL_RIGHT | VL_BRAKE | VL_REVERSE;
  static constexpr int FLAGS = SNF_GROUND | SNF_GRIND | SNF_METAL | SNF_WET | SNF_MANUAL | SNF_LAND | SNF_BRAKE | SNF_BOARD;
  static_assert(Person::N == 81 && J_N == 23 && BX_N == 10, "keep the SQ01 layout");

  struct Frame {
    Skel sk;
    vec3 pos, vel, up, boardP;
    quat boardQ;
    float heading = 0;
    int flags = 0, wheels = 0, ms = 0;
    int32_t x = 0, y = 0, z = 0;  // keep millimetres for scoring the same run on two machines
    VehS ride;
  };
  struct Other {
    vec3 pos, boardP;
    quat boardQ;
    Skel sk;
  };
  template<class T> struct Track {
    int first = 0;
    Look look;
    bool board = false;
    std::vector<T> path;
  };
  std::vector<Frame> frames;
  std::vector<Track<VehS>> traffic;
  std::vector<Track<NpcS>> crowd;
  std::vector<Track<Other>> others;
  uint32_t clock = 0;
  int mode = 0, kind = -1, city = 0;
  Env env;
  Look me;
  bool riding() const { return mode == PM_CAR || mode == PM_BIKE; }
  static bool allowed(int k) {
    return (k >= VK_CAB && k <= VK_BUS && k != VK_POLICE) || (k >= VK_SPORTBIKE && k <= VK_BMX) || modern(k) || k == VK_STOCK || k == VK_CART;
  }
  static bool safe(const VehS &v) {
    return allowed(v.kind) && !hauls(v.kind, v.col) && !ofPolice(v.kind, v.col) && !(v.lights & (VL_FIRE | VL_SIREN | VL_STILL)) && v.burn <= 0;
  }
  static void colour(Packer &w, vec3 v) {
    for (float c : {v.x,v.y,v.z}) w.u8((int)roundf(sat(c) * 255));
  }
  static vec3 colour(Unpacker &r) { return {r.u8()/255.f, r.u8()/255.f, r.u8()/255.f}; }
  static void clothes(Packer &w, const Look &l) {
    for (vec3 c : {l.skin, l.hair, l.top, l.top2, l.pants, l.shoe, l.hat}) colour(w, c);
    w.u8(l.fem), w.u8(l.hairT), w.u8(l.topT), w.u8(l.hatT), w.u8((int)roundf(l.scale * 100));
  }
  static bool clothes(Unpacker &r, Look &l) {
    l.skin = colour(r), l.hair = colour(r), l.top = colour(r), l.top2 = colour(r), l.pants = colour(r), l.shoe = colour(r), l.hat = colour(r);
    int fem = r.u8();
    l.fem = fem != 0, l.hairT = r.u8(), l.topT = r.u8(), l.hatT = r.u8(), l.scale = r.u8() * .01f;
    return fem <= 1 && l.hairT <= 23 && l.topT <= 6 && l.hatT <= 10 && l.scale >= .8f && l.scale <= 1.2f;
  }
  static bool rotation(Unpacker &r, quat &q) {
    q = {r.i16(32000), r.i16(32000), r.i16(32000), r.i16(32000)};
    float n = q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w;
    if (fabsf(n - 1) > .002f) return false;
    q = qnorm(q);
    return true;
  }
  static bool body(const Skel &sk, vec3 p) {
    for (vec3 j : sk.j) if (len(j - p) > 3.5f) return false;
    auto bone = [&](int i, int j, float lo, float hi) {
      const float d = len(sk.j[i] - sk.j[j]);
      return d >= lo && d <= hi;
    };
    if (!bone(J_PELVIS,J_CHEST,.19f,.59f) || !bone(J_CHEST,J_NECK,.05f,.29f) || !bone(J_NECK,J_HEAD,.05f,.25f) ||
        !bone(J_HEAD,J_LOOK,.08f,.34f) || !bone(J_HIPL,J_HIPR,.09f,.4f) || !bone(J_SHL,J_SHR,.14f,.66f)) return false;
    for (int i : {0,1}) {
      int h = J_HIPL + 3*i, s = J_SHL + 3*i;
      if (!bone(h,J_PELVIS,.025f,.23f) || !bone(h,h+1,.18f,.72f) || !bone(h+1,h+2,.18f,.72f) ||
          !bone(s,J_CHEST,.05f,.4f) || !bone(s,s+1,.09f,.65f) || !bone(s+1,s+2,.09f,.65f) ||
          !bone(h+2,J_TOEL+i,.01f,.38f) || !bone(h+2,J_SOL+i,.01f,.22f) || !bone(s+2,J_PML+i,0,.24f)) return false;
    }
    return true;
  }
  static uint32_t sum(const char *p, size_t n) { return (uint32_t)crc32(0, (const Bytef *)p, (uInt)n); }

  // One uninterrupted pass of each neighbour, nearest first. Slot numbers stay here.
  struct Pass {
    int slot = 0, a = 0, b = 0;
    uint32_t id = 0;
    float closest = 0;
  };
  template<class F> static void passes(Packer &w, std::vector<Pass> &all, int most, F write) {
    std::stable_sort(all.begin(), all.end(), [](auto &a, auto &b){ return a.closest < b.closest; });
    if ((int)all.size() > most) all.resize(most);
    w.u8((int)all.size());
    for (auto &p : all) {
      w.u8(p.a), w.u8(p.b);
      write(p);
    }
  }
  static void background(Packer &w, long a, int last) {
    std::vector<Pass> cars_, people, guests;
    int car[VEH_MAX] = {}, person[NPC_N] = {};
    auto add = [](std::vector<Pass> &all, int slot, int &at, int f, uint32_t id, float d) {
      if (!at || all[at-1].id != id || all[at-1].b + 1 != f) {
        all.push_back({slot,f,f,id,d});
        at = (int)all.size();
      } else {
        auto &p = all[at-1];
        p.b = f, p.closest = std::min(p.closest, d);
      }
    };
    auto find = [&](int f, int id) -> const Stunts::Bystander * {
      for (auto &g : stunts.guests[(a + 12*f) % Recorder::CAP / 12].near)
        if (g.id == id) return &g;
      return nullptr;
    };
    for (int f = 0; f <= last; f++) {
      long i = a + 12*f;
      const Snap &s = recd.head(i);
      for (int j = 0; j < VEH_MAX; j++) {
        auto &v = recd.veh(i,j);
        if (s.veh == j || !safe(v)) continue;
        float d = len(v.p - s.pos);
        if (d < 55) add(cars_, j, car[j], f, v.gen, d);
      }
      for (int j = 0; j < NPC_N; j++) {
        auto &n = recd.npc(i,j);
        if (n.id < 0 || n.look < 0 || n.item || (n.pose != PK_NONE && n.pose != PK_RUN)) continue;
        float d = len(n.p - s.pos);
        if (d < 32) add(people, j, person[j], f, n.id, d);
      }
      for (auto &g : stunts.guests[i % Recorder::CAP / 12].near) {
        if (g.id < 0 || !body(g.pose.sk,g.pose.p)) continue;
        int at = (int)guests.size();
        while (at && guests[at-1].slot != g.id) at--;
        add(guests, g.id, at, f, g.pose.board, len(g.pose.p - s.pos));
      }
    }
    passes(w,cars_,CARS,[&](Pass &p) {
      auto &v = recd.veh(a+12*p.a,p.slot);
      w.u8(v.kind), colour(w,v.col), w.u8(v.driver == DR_CIVIL);
      for (int f = p.a; f <= p.b; f++) {
        long i = a+12*f;
        auto &q = recd.veh(i,p.slot);
        w.v16(q.p-recd.head(i).pos, 256), w.q16(q.q);
        w.u8(q.lights & LIGHTS), w.i8(q.steer*100), w.i16(wrapPi(q.spinF)*10000), w.i16(wrapPi(q.spinR)*10000);
      }
    });
    passes(w,people,PEOPLE,[&](Pass &p) {
      clothes(w,gWardrobe[recd.npc(a+12*p.a,p.slot).look]);
      for (int f = p.a; f <= p.b; f++) {
        long i = a+12*f;
        auto &q = recd.npc(i,p.slot);
        w.v16(q.p-recd.head(i).pos, 256), w.i16(wrapPi(q.yaw)*10000), w.i16(wrapPi(q.phase)*10000);
        w.u8((int)(clampf(q.speed,0,10)*20)), w.u8(q.pose == PK_RUN);
      }
    });
    // A rider makes sense only if their vehicle made the cut too.
    guests.erase(std::remove_if(guests.begin(),guests.end(),[&](const Pass &p) {
      for (int f = p.a; f <= p.b; f++) {
        auto &g = *find(f,p.slot);
        if (g.pose.inside && std::none_of(cars_.begin(),cars_.end(),[&](const Pass &car) {
          return car.slot == g.car && car.a <= f && car.b >= f;
        })) return true;
      }
      return false;
    }),guests.end());
    passes(w,guests,GUESTS,[&](Pass &p) {
      clothes(w,find(p.a,p.slot)->look);
      w.u8(p.id);
      for (int f = p.a; f <= p.b; f++) {
        auto &q = find(f,p.slot)->pose;
        w.v16(q.p-recd.head(a+12*f).pos,256);
        for (vec3 j : q.sk.j) {
          vec3 d = (j - q.p)*55;
          w.i8(d.x), w.i8(d.y), w.i8(d.z);
        }
        if (p.id) w.v16(q.boardP-q.p,1000), w.q16(q.boardQ);
      }
    });
  }

  // a and b are inclusive recording ticks, on a tenth of a second.
  static std::string gather(long a, long b) {
    if (a < recd.oldest() || b >= recd.count || a%12 || b%12 || b-a < 120 || b-a > LAST*STEP) return {};
    if (gTown.on && gTown.file != "london-on") return {};
    const Snap &first = recd.head(a);
    const bool rides = first.mode == PM_CAR || first.mode == PM_BIKE;
    if (rides && (first.veh < 0 || first.veh >= VEH_MAX)) return {};
    bool online = true;
    for (long i = a; i <= b; i++) {
      auto &m = stunts.ring[i%Recorder::CAP];
      const Snap &s = recd.head(i);
      if (!m.clean || s.mode != first.mode || (s.flags & ~FLAGS) || ((s.flags ^ first.flags) & SNF_BOARD)) return {};
      if (rides && (s.veh != first.veh || recd.veh(i,s.veh).gen != recd.veh(a,s.veh).gen || !safe(recd.veh(i,s.veh)))) return {};
      online &= m.visible;
    }
    // A pause or a broken connection leaves a perfectly good private clip.
    uint32_t start = online ? stunts.ring[a%Recorder::CAP].clock : 0;
    for (long i = a+STEP; start && i <= b; i += STEP) {
      auto now = stunts.ring[i%Recorder::CAP].clock;
      // Match the server's 200 ms tolerance before offering a contest entry.
      if (std::abs((now-start) - (i-a)*1000./120) > 200) start = 0;
    }
    Packer w;
    w.s.reserve(LIMIT);
    w.raw("SQ01",4), w.u8(!gTown.on), w.u8(first.mode), w.u8((b-a)/STEP);
    w.u32(start), w.u16(gEnv.day);
    w.u32((unsigned)(clampf(first.hour,0,24)*3600)), w.u32((unsigned)(clampf(first.rail,0,24)*3600));
    for (float x : {gEnv.rain,gEnv.wet,gEnv.fog,gEnv.cloud,gEnv.snow,gEnv.white}) w.u8((int)(sat(x)*255));
    for (int x : shopping.me.v) w.u8(x);
    w.u16(shopping.outfit), w.u16(shopping.hair), w.u8(karma.step_ + 2);
    if (rides) {
      auto &v = recd.veh(a,first.veh);
      w.u8(v.kind), colour(w,v.col);
    }
    for (long i = a; i <= b; i += STEP) {
      const Snap &s = recd.head(i);
      auto &m = stunts.ring[i%Recorder::CAP];
      w.u16(start ? m.clock-start : 0);
      for (float x : {s.pos.x,s.pos.y,s.pos.z}) {
        if (!(fabsf(x) < 30000)) return {};
        w.u32((uint32_t)(int32_t)roundf(x*1000));
      }
      w.v16(s.vel,100), w.v16(s.up,30000), w.i16(wrapPi(s.heading)*10000), w.u16(s.flags), w.u8(m.wheels);
      for (vec3 j : s.sk.j) w.v16(j-s.pos,1000);
      if (s.flags & SNF_BOARD) w.v16(s.boardP-s.pos,1000), w.q16(s.boardQ);
      if (!rides) continue;
      auto &v = recd.veh(i,s.veh);
      w.v16(v.p-s.pos,1000), w.q16(v.q);
      w.i16(v.steer*10000), w.i16(v.lean*5000);
      for (float x : v.susp) w.i16(x*10000);
      w.i16(wrapPi(v.spinF)*10000), w.i16(wrapPi(v.spinR)*10000);
      w.u8(v.lights & LIGHTS), w.u16((unsigned)clampf(v.rpm,0,16000)), w.i8(v.thr*100), w.u8(v.engine), w.u8(v.gear+1), w.u8((int)(sat(v.slide)*255));
      if (s.mode == PM_BIKE) {
        for (int j = 0; j < 3; j++) w.i16(wrapPi(v.ex[j])*10000);
        for (int j = 3; j < BX_N; j++) w.i8(v.ex[j]*100);
      }
    }
    background(w,a,(int)(b-a)/12);
    w.u32(sum(w.s.data(),w.s.size()));
    return w.s.size() <= LIMIT ? std::move(w.s) : std::string();
  }

  // Never take a slot, mesh, wardrobe index or pointer from a recording.
  template<class T> bool range(Unpacker &r, Track<T> &p) {
    p.first = r.u8();
    int last = r.u8();
    if (last < p.first || last*3 >= (int)frames.size()) return false;
    p.path.resize(last-p.first+1);
    return true;
  }
  // Test the path between samples in the vehicle's axes. A torso must stay out of the bodywork.
  static bool through(vec3 a, vec3 b, int k) {
    bool bike = !shelled(k);
    float x = bike ? .75f : k == VK_CART ? 1.f : k == VK_BUS ? 5.8f : k == VK_TRUCK || k == VK_LIMO ? 3.5f :
              k == VK_VAN ? 2.6f : 1.8f;
    float lo = 0, hi = 1;
    auto slab = [&](float p,float q,float low,float high) {
      if (fabsf(q-p) < .0001f) return p >= low && p <= high;
      float u = (low-p)/(q-p), v = (high-p)/(q-p);
      lo = std::max(lo,std::min(u,v)), hi = std::min(hi,std::max(u,v));
      return lo <= hi;
    };
    float z = bike ? .2f : k == VK_CART ? .55f : .76f;
    return slab(a.z,b.z,-z,z) && slab(a.x,b.x,-x,x) &&
           slab(a.y,b.y,.05f,k == VK_BUS || k == VK_TRUCK || k == VK_VAN ? 1.9f : 1.05f);
  }
  bool clearOfPeople() const {
    auto check = [&](int start,int end,auto car) {
      auto clear = [&](int a,int b,auto torso) {
        vec3 prev;
        int first = std::max(a,start), last = std::min(b,end);
        for (int f = first; f <= last; f++) {
          auto &v = car(f);
          vec3 here = qrot(qconj(v.q),torso(f)-v.p);
          if (through(f == first ? here : prev,here,v.kind)) return false;
          prev = here;
        }
        return true;
      };
      if (!riding() && !clear(start,end,[&](int f){ return frames[3*f].sk.j[J_PELVIS]; })) return false;
      for (auto &p : crowd)
        if (!clear(p.first,p.first+(int)p.path.size()-1,[&](int f){ return p.path[f-p.first].p+vec3{0,.85f,0}; })) return false;
      // Visitors without boards may be seated in traffic.
      for (auto &p : others)
        if ((p.board || car(start).driver == DR_PLAYER) &&
            !clear(p.first,p.first+(int)p.path.size()-1,[&](int f){ return p.path[f-p.first].sk.j[J_PELVIS]; })) return false;
      return true;
    };
    if (riding() && !check(0,(int)frames.size()/3,[&](int f) -> const VehS & { return frames[3*f].ride; })) return false;
    for (auto &p : traffic)
      if (!check(p.first,p.first+(int)p.path.size()-1,[&](int f) -> const VehS & { return p.path[f-p.first]; })) return false;
    return true;
  }
  bool background(Unpacker &r) {
    int n = r.u8();
    if (n > CARS) return false;
    traffic.resize(n);
    int id = 1;
    for (auto &p : traffic) {
      if (!range(r,p)) return false;
      VehS v;
      v.kind = r.u8(), v.col = colour(r);
      int driver = r.u8();
      if (!safe(v) || driver > 1) return false;
      v.driver = driver ? DR_CIVIL : DR_NONE;
      v.gen = ++id;
      int f = p.first;
      for (auto &q : p.path) {
        q = v;
        vec3 d = r.v16(256);
        q.p = frames[f*3].pos + d;
        if (len(d) > 56 || !rotation(r,q.q)) return false;
        // A repeated track cannot count as two near misses.
        if (riding() && len(q.p-frames[f*3].ride.p) < .5f) return false;
        for (const auto &other : traffic) {
          if (&other == &p) break;
          int j = f-other.first;
          if (j >= 0 && j < (int)other.path.size() && len(q.p-other.path[j].p) < .5f) return false;
        }
        q.lights = r.u8(), q.steer = r.i8()*.01f, q.spinF = r.i16(10000), q.spinR = r.i16(10000);
        if ((q.lights & ~LIGHTS) || fabsf(q.spinF) > 3.142f || fabsf(q.spinR) > 3.142f) return false;
        if (f > p.first) {
          auto &prev = p.path[f-p.first-1];
          if (len(q.p-prev.p) > 14 || fabsf(qmul(qconj(q.q),prev.q).w) < .65f) return false;
          if (f >= p.first+2 && len(q.p-prev.p-(prev.p-p.path[f-p.first-2].p)) > 5) return false;
          q.spinF = lerpAng(prev.spinF,q.spinF,1), q.spinR = lerpAng(prev.spinR,q.spinR,1);
        }
        f++;
      }
    }
    n = r.u8();
    if (n > PEOPLE) return false;
    crowd.resize(n);
    id = 0;
    for (auto &p : crowd) {
      if (!range(r,p) || !clothes(r,p.look)) return false;
      int f = p.first;
      for (auto &q : p.path) {
        vec3 d = r.v16(256);
        q.id = q.look = id, q.p = frames[f*3].pos+d;
        q.yaw = r.i16(10000), q.phase = r.i16(10000), q.speed = r.u8()*.05f;
        int runs = r.u8();
        if (len(d) > 33 || runs > 1 || q.speed > 10 || fabsf(q.yaw) > 3.142f || fabsf(q.phase) > 3.142f) return false;
        q.pose = runs ? PK_RUN : PK_NONE;
        if (f > p.first) {
          auto &prev = p.path[f-p.first-1];
          if (len(q.p-prev.p) > 2) return false;
          q.phase = lerpAng(prev.phase,q.phase,1);
        }
        f++;
      }
      id++;
    }
    n = r.u8();
    if (n > GUESTS) return false;
    others.resize(n);
    for (auto &p : others) {
      if (!range(r,p) || !clothes(r,p.look)) return false;
      int board = r.u8(), f = p.first;
      if (board > 1) return false;
      p.board = board != 0;
      for (auto &q : p.path) {
        vec3 d = r.v16(256);
        q.pos = frames[f*3].pos+d;
        if (len(d) > 33 || (f > p.first && len(q.pos-p.path[f-p.first-1].pos) > 14)) return false;
        for (vec3 &j : q.sk.j) j = q.pos + vec3{r.i8()/55.f,r.i8()/55.f,r.i8()/55.f};
        if (!body(q.sk,q.pos)) return false;
        if (board) {
          q.boardP = q.pos + r.v16(1000);
          if (len(q.boardP-q.pos) > 2 || !rotation(r,q.boardQ)) return false;
        }
        f++;
      }
    }
    return !r.bad && r.p == r.e;
  }

  // Restore the same slots at every sample so mixSnap can interpolate as usual.
  void picture(int i, Snap &s) const {
    const Frame &f = frames[i];
    s = Snap();
    s.t = i/30.f, s.hour = env.hour, s.rail = env.rail;
    s.mode = mode, s.pos = f.pos, s.vel = f.vel, s.up = f.up, s.heading = f.heading, s.flags = f.flags;
    s.sk = f.sk, s.boardQ = f.boardQ, s.boardP = f.boardP;
    if (riding()) s.veh = 0, s.veh_[0] = f.ride;
    for (int k = 0; k < (int)traffic.size(); k++) {
      auto &p = traffic[k];
      int j = i/3 - p.first;
      if (j < 0 || j >= (int)p.path.size()) continue;
      VehS &v = s.veh_[k+1];
      v = p.path[j];
      if (j+1 < (int)p.path.size()) {
        auto &b = p.path[j+1];
        float t = (i%3)/3.f;
        v.p = lerp(v.p,b.p,t), v.q = qlerp(v.q,b.q,t);
        v.spinF = lerp(v.spinF,b.spinF,t), v.spinR = lerp(v.spinR,b.spinR,t);
        v.steer = lerp(v.steer,b.steer,t);
      }
    }
    for (int k = 0; k < (int)crowd.size(); k++) {
      auto &p = crowd[k];
      int j = i/3 - p.first;
      if (j < 0 || j >= (int)p.path.size()) continue;
      NpcS &v = s.npc[k];
      v = p.path[j];
      if (j+1 < (int)p.path.size()) {
        auto &b = p.path[j+1];
        float t = (i%3)/3.f;
        v.p = lerp(v.p,b.p,t), v.yaw = lerpAng(v.yaw,b.yaw,t), v.phase = lerp(v.phase,b.phase,t);
        v.speed = lerp(v.speed,b.speed,t);
      }
    }
  }

  int fault = 0;
  bool read(const std::string &s) {
    if (s.size() < 116 || s.size() > LIMIT || s.compare(0,4,"SQ01")) return fault = __LINE__, false;
    Unpacker crc(s.data()+s.size()-4,4);
    if (crc.u32() != sum(s.data(),s.size()-4)) return fault = __LINE__, false;
    Unpacker r(s.data()+4,s.size()-8);
    city = r.u8(), mode = r.u8();
    int last = r.u8();
    if (city > 1 || last < 30 || last > LAST || last%3 || (mode > PM_BIKE && mode != PM_SWIM)) return fault = __LINE__, false;
    clock = r.u32(), env.day = r.u16();
    uint32_t hour = r.u32(), rail = r.u32();
    if (hour > 86400 || rail > 86400 || env.day < 10957 || env.day > 47482) return fault = __LINE__, false;
    env.hour = hour / 3600.f, env.rail = rail / 3600.f, env.railDay = env.day, env.real = !city;
    env.season = Env::seasonOf(env.day);
    env.rain = r.u8()/255.f, env.wet = r.u8()/255.f, env.fog = r.u8()/255.f, env.cloud = r.u8()/255.f, env.snow = r.u8()/255.f, env.white = r.u8()/255.f;
    Person person;
    for (int i = 0; i < Person::N; i++) if ((person.v[i] = r.u8()) > Person::most(i)) return fault = __LINE__, false;
    int outfit = r.u16(), hair = r.u16(), step = r.u8();
    if (outfit > 9999 || hair > 9999 || step > 4) return fault = __LINE__, false;
    me = dressed(person,outfit,hair,step-2);
    VehS car;
    kind = -1;
    if (riding()) {
      kind = car.kind = r.u8(), car.col = colour(r), car.gen = 1, car.driver = DR_PLAYER;
      if (!safe(car) || (mode == PM_CAR) != shelled(kind)) return fault = __LINE__, false;
    }
    frames.clear();
    frames.reserve(last+1);
    for (int i = 0; i <= last; i++) {
      Frame &f = frames.emplace_back();
      const Frame &prev = frames[i ? i-1 : 0];
      f.ms = r.u16();
      if ((!i || !clock) && f.ms) return fault = __LINE__, false;
      if (f.ms > 15000 || f.ms < prev.ms || f.ms > prev.ms + 1500) return fault = __LINE__, false;
      f.x = r.get<int32_t>(), f.y = r.get<int32_t>(), f.z = r.get<int32_t>();
      f.pos = {f.x*.001f,f.y*.001f,f.z*.001f};
      if (f.pos.y < -125 || f.pos.y > 500) return fault = __LINE__, false;
      if (city ? fabsf(f.pos.x) > 5000 || fabsf(f.pos.z) > 5000
               : f.pos.x < -16128 || f.pos.x > 12032 || f.pos.z < -10496 || f.pos.z > 17920) return fault = __LINE__, false;
      f.vel = r.v16(100), f.up = r.v16(30000), f.heading = r.i16(10000), f.flags = r.u16(), f.wheels = r.u8();
      if (fabsf(len(f.up)-1) > .002f || fabsf(f.heading) > 3.142f || len(f.vel) > (riding() ? 125 : 65)) return fault = __LINE__, false;
      if ((f.flags & ~FLAGS) || (f.flags & SNF_METAL && !(f.flags & SNF_GRIND)) || ((f.flags ^ prev.flags) & SNF_BOARD)) return fault = __LINE__, false;
      if ((mode == PM_BOARD && !(f.flags & SNF_BOARD)) || (riding() && (f.flags & SNF_BOARD)) || (mode == PM_CAR && f.flags)) return fault = __LINE__, false;
      if (mode == PM_FOOT && (f.flags & ~(SNF_GROUND | SNF_BOARD))) return fault = __LINE__, false;
      if ((f.flags & SNF_GRIND) && (f.flags & SNF_GROUND)) return fault = __LINE__, false;
      if ((!riding() && f.wheels) || f.wheels > 15 || (mode == PM_BIKE && f.wheels & ~5)) return fault = __LINE__, false;
      if (i) {
        // The board snaps to a rail. Otherwise the next position follows from speed.
        float dv = len(f.vel-prev.vel);
        float margin = ((f.flags ^ prev.flags) & SNF_GRIND) ? 1.1f : .26f + dv/60;
        if (dv > (riding() ? 32 : 21) || len(f.pos-prev.pos) > (riding() ? 4.5f : 2.6f) ||
            len(f.pos-prev.pos-(prev.vel+f.vel)/60.f) > margin) return fault = __LINE__, false;
      }
      for (vec3 &j : f.sk.j) j = f.pos + r.v16(1000);
      // The London bus driver sits over five metres forward of the centre.
      if (kind != VK_BUS && !body(f.sk,f.pos)) return fault = __LINE__, false;
      if (i) for (int k = 0; k < J_N; k++)
        if (len((f.sk.j[k]-f.pos) - (prev.sk.j[k]-prev.pos)) > 1.6f) return fault = __LINE__, false;
      if (f.flags & SNF_BOARD) {
        f.boardP = f.pos + r.v16(1000);
        if (len(f.boardP-f.pos) > 1.8f || !rotation(r,f.boardQ)) return fault = __LINE__, false;
        if (i) {
          auto a = prev.boardQ, b = f.boardQ;
          if (len((f.boardP-f.pos)-(prev.boardP-prev.pos)) > .75f || fabsf(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w) < .55f)
            return fault = __LINE__, false;
        }
      }
      if (!riding()) continue;
      VehS &v = f.ride;
      v = car;
      v.p = f.pos + r.v16(1000);
      if (len(v.p-f.pos) > 1 || !rotation(r,v.q)) return fault = __LINE__, false;
      if (kind == VK_BUS) {
        vec3 seat = v.p + qrot(v.q,{5.30f,1.39f,-.62f});
        if (!body(f.sk,seat) || len(f.sk.j[J_PELVIS]-seat) > .18f) return fault = __LINE__, false;
      }
      v.steer = r.i16(10000), v.lean = r.i16(5000);
      if (fabsf(v.steer) > 1.5f || fabsf(v.lean) > 2) return fault = __LINE__, false;
      for (float &x : v.susp) {
        x = r.i16(10000);
        if (x < 0 || x > (mode == PM_CAR ? 1.45f : 1.f)) return fault = __LINE__, false;
      }
      v.spinF = r.i16(10000), v.spinR = r.i16(10000);
      if (fabsf(v.spinF) > 3.142f || fabsf(v.spinR) > 3.142f) return fault = __LINE__, false;
      v.lights = r.u8(), v.rpm = r.u16(), v.thr = r.i8()*.01f;
      int engine = r.u8(), gear = r.u8();
      if ((v.lights & ~LIGHTS) || v.rpm > 16000 || fabsf(v.thr) > 1 || engine > 1 || gear > 13) return fault = __LINE__, false;
      v.engine = engine != 0, v.gear = (int8_t)(gear-1), v.slide = r.u8()/255.f;
      if (mode == PM_BIKE) {
        for (int j = 0; j < 3; j++) if (fabsf(v.ex[j] = r.i16(10000)) > 3.142f) return fault = __LINE__, false;
        for (int j = 3; j < BX_N; j++) if (fabsf(v.ex[j] = r.i8()*.01f) > 1) return fault = __LINE__, false;
      }
      if (i) {
        auto &q = prev.ride;
        if (len((v.p-f.pos)-(q.p-prev.pos)) > .6f || dot(qrot(v.q,{0,1,0}),qrot(q.q,{0,1,0})) < .6f ||
            dot(qrot(v.q,{1,0,0}),qrot(q.q,{1,0,0})) < .6f) return fault = __LINE__, false;
        v.spinF = lerpAng(q.spinF,v.spinF,1), v.spinR = lerpAng(q.spinR,v.spinR,1);
        for (int j = 0; j < 3; j++) v.ex[j] = lerpAng(q.ex[j],v.ex[j],1);
      }
    }
    if (r.bad || !background(r)) return fault = __LINE__, false;
    if (!clearOfPeople()) return fault = __LINE__, false;
    return true;
  }
};
