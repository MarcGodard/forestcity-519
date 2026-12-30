// The same take on the phone and in the clip maker. Only the local game chooses a camera.
struct SquirrelReplay : SquirrelArt {
  using Cut = ClipTape::Pocket;
  Cut cut;
  Snap a, b;
  WiperState glass;
  Fx trail;
  int nextMark = 0;
  float effectTime = 0;
  vec3 tracks[4] = {};
  int contact = 0;
  bool on = false, prize = false, loading = false, reel = false;
  vec3 ahead;
  StuntScore::Move main = StuntScore::ROAD;
  int last = 0, peak = 0, angle = 0;
  double frame = 0;
  int over = 0;
  float gap = 0;
  // Keep the car he cleared in the picture, including the road beneath it.
  float below(float i) const { return gap * smooth(26,6,fabsf(i-over)); }
  float speed = 1, age = 0, span = 0;
  Curve body, way, lens, aim;
  std::vector<Ramp> ramps;
  std::vector<float> zoom;
  std::string title, place, score;
  vec3 centre(const Cut::Frame &f) const {
    if (cut.mode == PM_CAR) return f.ride.p + qrot(f.ride.q,{0,VEH[cut.kind].cy,0});
    if (cut.mode == PM_BIKE) return (f.ride.p + f.sk.j[J_HEAD])*.5f;
    if (cut.mode == PM_BOARD) return (f.sk.j[J_HEAD] + f.boardP)*.5f;
    return f.sk.j[J_PELVIS];
  }
  bool load(const std::string &bytes, bool gold_) {
    if (!gTown.on || gTown.file != "london-on" || !cut.read(bytes) || cut.city) return false;
    StuntScore s(cut);
    if (s.points < StuntScore::KEEP) return false;
    last = (int)cut.frames.size()-1, peak = s.peak, main = s.main;
    over = s.cleared, gap = s.clearance;
    title = s.title(cut), score = commas(s.points), prize = gold_;
    place = districtName(districtAt(cut.frames[peak].pos));
    body.v.clear(), way.v.clear();
    vec3 d = yawDir(cut.frames[peak].heading);
    for (auto &f : cut.frames) {
      body.v.push_back(centre(f));
      if (len(flat(f.vel)) > .8f) d = norm(flat(f.vel));
      way.v.push_back(d);
    }
    body.soften(2,1);
    way.soften(7,2);
    // Slow down through the apex, leaving the approach and run out at full speed.
    ramps = {{4.*std::max(peak-10,s.start),4.*std::min(peak+12,s.end),.40f,40,50}};
    return true;
  }
  // Keep the return trip in memory. A distant view can take several pictures to build.
  bool prepare(float dt) {
    const vec3 focus = cut.frames[peak].pos, start = cut.frames.front().pos;
    W.stream(focus,(start-focus)/1.6f,false,true);
    age += dt;
    if (age < 8 && (!W.whole(focus,90,300,false) || !W.whole(start,60,170,false))) return false;
    plan(0);
    return true;
  }
  float room(vec3 p, vec3 eye, int i) const {
    vec3 ray = eye-p;
    float l = len(ray);
    if (l < .1f) return 0;
    vec3 d = ray/l;
    float clear = W.sight(p,d,l+.35f,true)-.32f;
    // Test the full length of each passing car, including between its samples.
    float u = (i%3)/3.f;
    for (auto &track : cut.traffic) {
      int j = i/3-track.first;
      if (j < 0 || j >= (int)track.path.size()) continue;
      auto &v = track.path[j], &w = track.path[std::min(j+1,(int)track.path.size()-1)];
      const auto &q = VEH[v.kind];
      vec3 to = p - lerp(v.p,w.p,u);
      if (len(to) > l+q.half.x+3) continue;
      auto inv = qconj(qlerp(v.q,w.q,u));
      vec3 o = qrot(inv,to), dir = qrot(inv,d);
      float near = 0, far = l+.4f;
      auto slab = [&](float x, float v, float h) {
        h += .28f;
        if (fabsf(v) < .0001f) {
          if (fabsf(x) > h) far = -1;
          return;
        }
        float a = (-h-x)/v, b = (h-x)/v;
        near = std::max(near,std::min(a,b)), far = std::min(far,std::max(a,b));
      };
      slab(o.x,dir.x,q.half.x);
      slab(o.y-q.cy,dir.y,q.half.y);
      slab(o.z,dir.z,q.half.z);
      if (near <= far) clear = std::min(clear,near-.16f);
    }
    auto person = [&](vec3 position) {
      vec3 to = position-p;
      float t = dot(flat(to),flat(d))/std::max(.01f,dot(flat(d),flat(d)));
      vec3 r = d*t-to;
      if (t > 0 && t < l+.35f && len(flat(r)) < .47f && r.y > -.1f && r.y < 2) clear = std::min(clear,t-.4f);
    };
    for (auto &track : cut.crowd) {
      int j = i/3-track.first;
      if (j < 0 || j >= (int)track.path.size()) continue;
      person(lerp(track.path[j].p,track.path[std::min(j+1,(int)track.path.size()-1)].p,u));
    }
    for (auto &track : cut.others) {
      int j = i/3-track.first;
      if (j < 0 || j >= (int)track.path.size()) continue;
      person(lerp(track.path[j].pos,track.path[std::min(j+1,(int)track.path.size()-1)].pos,u));
    }
    return sat(clear/l);
  }
  // A vertical film needs room for the full turn, including both ends of a car.
  void portrait() {
    zoom.assign(last+1,0);
    for (int i = 0; i <= last; i++) {
      auto &q = cut.frames[i];
      vec3 forward = norm(aim.v[i]-lens.v[i]), right = norm(cross(forward,{0,1,0})), up = cross(right,forward);
      float want = span * (cut.mode == PM_CAR ? .73f : .89f) / std::max(.1f,len(body.v[i]-lens.v[i]));
      auto fit = [&](vec3 p, float r) {
        vec3 d = p-lens.v[i];
        float w = (fabsf(dot(right,d))+r)*16/9/.84f, h = (fabsf(dot(up,d))+r)/.40f;
        want = std::max(want,std::max(w,h)/std::max(.1f,dot(forward,d)-r));
      };
      if (cut.mode != PM_CAR) {
        for (vec3 j : q.sk.j) fit(j,.1f);
        if (q.flags & SNF_BOARD) {
          vec3 d = qrot(q.boardQ,{.4f,0,0});
          fit(q.boardP+d,.08f), fit(q.boardP-d,.08f);
        }
      }
      if (cut.riding()) {
        const auto &v = VEH[cut.kind];
        for (int k = 0; k < 8; k++)
          fit(q.ride.p+qrot(q.ride.q,{k&1 ? v.half.x : -v.half.x,v.cy+(k&2 ? v.half.y : -v.half.y),k&4 ? v.half.z : -v.half.z}),0);
      }
      if (over) fit(body.v[i]-vec3{0,below(i)+.35f,0},0);
      // Open the lens before he turns broadside. Keep it steady during a flip.
      float angle = clampf(2*atanf(want),.42f,1.92f);
      for (int j = 0; j <= last; j++) zoom[j] = std::max(zoom[j],angle-.015f*std::max(0,abs(i-j)-5));
    }
    auto before = zoom;
    for (int i = 0; i <= last; i++) {
      float sum = 0;
      for (int k = -5; k <= 5; k++) sum += before[std::clamp(i+k,0,last)];
      zoom[i] = sum/11;
    }
  }
  void plan(int variant, bool tall = false) {
    glass = WiperState();
    trail = Fx();
    contact = nextMark = 0;
    effectTime = 0;
    reel = tall;
    loading = false;
    angle = variant%3;
    age = 0, frame = 0, speed = 1;
    bool car = cut.mode == PM_CAR;
    span = car ? std::max(4.f,2*VEH[cut.kind].half.x) : cut.mode == PM_BIKE ? 2.55f : 2.f;
    // Try both sides and a trailing camera. Value a clear landing most.
    float best = -1e6f;
    for (int k = 0; k < 8; k++) {
      Curve e, target;
      float sign = ((k+angle)&1) ? -1.f : 1.f;
      float value = -float(k/2)*.025f*last;
      for (int i = 0; i <= last; i++) {
        vec3 p = body.v[i], f = way.v[i];
        if (len(f) < .2f) f = yawDir(cut.frames[i].heading);
        f = norm(f);
        vec3 side{-f.z,0,f.x};
        float turn = smooth(peak-42.f,peak+42.f,(float)i);
        float lead = angle == 0 ? lerp(.86f,-.76f,turn) : angle == 1 ? lerp(-1.5f,-.22f,turn) : lerp(1.8f,.35f,turn);
        float rise = angle == 0 ? -.17f : angle == 1 ? .69f : .10f;
        // Look down the lane to show the squeeze, or under the wheels to see daylight.
        if (car && main == StuntScore::SLIDE) rise += .65f, lead -= .35f;
        if (car && main == StuntScore::PASS) lead -= 1.6f, rise += .96f;
        if (car && main == StuntScore::SIDE) lead += 2.25f, rise += .17f;
        if (car && main == StuntScore::AIR) rise += .44f*(1-smooth(peak-34.f,peak-7.f,(float)i));
        if (k >= 2) lead = k >= 6 ? -12.f : k >= 4 ? -2.7f : -1.65f, rise = k >= 6 ? .97f : k >= 4 ? .64f : .15f;
        float away = span*(angle == 0 ? 1.42f : angle == 1 ? 1.84f : 2.3f);
        vec3 eye = p + (norm(side*sign+f*lead)+vec3{0,rise,0})*away;
        eye.y = std::max(eye.y,W.ground(eye.x,eye.z,p.y+.45f).y+.32f);
        float free = room(p,eye,i);
        value -= (1-free)*(abs(i-peak)<21 ? 10.f : 3.f);
        e.v.push_back(eye);
        target.v.push_back(p+f*(span*(car ? .115f : .17f)));
      }
      if (value > best) lens = std::move(e), aim = std::move(target), best = value;
    }
    // Close up before a wall instead of jumping in and out as it goes by.
    std::vector<float> distance;
    for (int i = 0; i <= last; i++) distance.push_back(room(body.v[i],lens.v[i],i));
    for (int i = 0; i <= last; i++) {
      float k = 1;
      for (int j = std::max(0,i-9); j <= std::min(i+9,last); j++) k = std::min(k,distance[j]+.075f*abs(j-i));
      lens.v[i] = lerp(body.v[i],lens.v[i],std::max(.46f,k));
    }
    lens.soften(2,1);
    for (int i = 0; i <= last; i++) {
      if (reel) aim.v[i] = lerp(body.v[i],aim.v[i],.32f);
      aim.v[i].y -= below(i)*.49f;
    }
    if (reel) portrait();
    on = true;
  }
  // Use the recorded slip and the ground here. The tape cannot request effects.
  void tyres(const Cut::Frame &f) {
    auto &v = f.ride;
    int down = 0;
    float slip = fabsf(dot(f.vel,qrot(v.q,{0,0,1})));
    float k = std::min(v.slide,sat((slip-2.4f)/6));
    if (k > .12f && cut.env.snow <= .5f) {
      for (int w = 0; w < 4; w++) {
        int bit = 1 << w;
        if (!(f.wheels & bit)) continue;
        vec3 p = v.p + qrot(v.q,wheelHub(v.kind,w,v.susp[w],nullptr));
        Ground g = W.ground(p.x,p.z,p.y);
        if (fabsf(p.y-VEH[v.kind].wheelR-g.y) > .14f || g.surf == SF_WATER) continue;
        p.y = g.y+.012f;
        down |= bit;
        bool soft = g.surf == SF_GRASS || g.surf == SF_DIRT;
        float length = len(tracks[w]-p);
        if ((contact & bit) && length < 2.5f && length > .02f) {
          trail.skid(tracks[w],p,VEH[v.kind].wheelW*.92f,soft ? .35f+.4f*k : k,g.surf);
          if (trail.r.chance(k*(soft ? .82f : .60f)*(1-cut.env.wet)))
            trail.run({0,Fx::A_TYRE,0,0,trail.r.next(),p,f.vel*.25f,{},k,soft ? 1.f : 0.f,0,0,0});
        }
        tracks[w] = p;
      }
    }
    contact = down;
  }
  void effects(const View &v) {
    trail.shades.swap(fx.shades);
    trail.emitQuads(v,true);
  }
  bool step(float dt, Snap &shown, View &v) {
    if (frame > last) return false;
    int i = (int)frame;
    cut.picture(i,a), cut.picture(std::min(last,i+1),b);
    mixSnap(shown,a,b,(float)(frame-i));
    float elapsed = shown.t-effectTime;
    effectTime = shown.t;
    if (cut.mode == PM_CAR && main == StuntScore::SLIDE)
      while (nextMark <= i) tyres(cut.frames[nextMark++]);
    if (cut.mode == PM_BOARD) trail.grind(shown,elapsed);
    trail.moveParticles(elapsed);
    double t = frame*Curve::STEP;
    v.eye = lens.at(t), v.at = aim.at(t);
    vec3 p = body.at(t);
    v.focus = len(p-v.eye);
    float half = span*(cut.mode == PM_CAR ? .555f : cut.mode == PM_BIKE ? .63f : .72f);
    half += below((float)frame)*.32f;
    v.fov = clampf(2*atan2f(half,v.focus),.42f,1.39f);
    if (reel) {
      v.fov = lerp(zoom[i],zoom[std::min(last,i+1)],(float)(frame-i));
      // Leave the rail and wheels clear of the award.
      vec3 d = v.at-v.eye;
      vec3 up = norm(cross(cross(d,{0,1,0}),d));
      v.at -= up*(len(d)*.095f*tanf(v.fov*.5f));
    }
    v.dof = over ? .13f : .28f;
    v.sat = 1.08f;
    replay.eye = v.eye, replay.at = v.at;
    age += dt;
    speed = Replay::rate(frame*4,ramps);
    frame += dt*30*speed;
    return true;
  }
  // The cast is anonymous and independent of the people in the viewer's game.
  void actors(MB &m, const Snap &s, const View &v) const {
    const FaceNow before = gFace;
    gFace = {};
    if (cut.mode != PM_CAR || !noCabin(cut.kind)) {
      Player::itemGrip(0,0,cut.mode == PM_CAR);
      drawPerson(m,s.sk,cut.me,0);
      if (!cut.riding()) fx.feet(s.sk,len(s.pos-v.eye));
    }
    for (int i = 0; i < (int)cut.crowd.size(); i++) {
      auto &n = s.npc[i];
      if (n.id < 0) continue;
      gFace = {};
      const auto &l = cut.crowd[i].look;
      Skel sk = personSkel(n,l,s);
      float d = len(n.p-v.eye);
      drawPerson(m,sk,l,lodFor(d));
      fx.feet(sk,d);
    }
    for (auto &p : cut.others) {
      float at = s.t*10-p.first;
      if (at < 0 || at >= p.path.size()) continue;
      int j = (int)at;
      auto &x = p.path[j], &y = p.path[std::min(j+1,(int)p.path.size()-1)];
      float u = at-j;
      Skel sk;
      for (int k = 0; k < J_N; k++) sk.j[k] = lerp(x.sk.j[k],y.sk.j[k],u);
      gFace = {};
      drawPerson(m,sk,p.look,lodFor(len(x.pos-v.eye)));
      if (p.board) R.inst(&life.boardMesh,mTrans(lerp(x.boardP,y.boardP,u))*mQuat(qlerp(x.boardQ,y.boardQ,u)));
    }
    gFace = before;
  }
  void signature() const {
    float x = ink.W*.5f;
    auto outline = Hud::ol(2,fur,1);
    ink.disc(45,100,19,c(gold));
    logo(45,100,37);
    ink.text(FN_MARK,23,73,92,c(cream),"Squirrel",-1,outline);
    ink.text(FN_CAPS,13,76,114,c(gold),"FOREST CITY   /   LONDON, ON",-1,outline);
    float up = smooth(.10f,.43f,age);
    if (up <= 0) return;
    Ink::Dim light(ink,up);
    float y = 542+(1-up)*24;
    Ink::Turn tilt(ink,x,y,-.04f);
    ink.box(x-147,y-32,294,64,16,c(fur,.95f));
    ink.fit(FN_MARK,23,x-64,y-10,c(cream),title,195);
    ink.fit(FN_CAPS,16,x-62,y+14,c(gold),score+" PTS   /   "+place,190);
    ink.disc(x-112,y,25,c(gold));
    ink.box(x-79,y-56,143,30,9,c(gold));
    ink.text(FN_CAPS,17,x-7,y-41,c(fur),"STUNT OF THE DAY",0);
    float win = smooth(peak-7.f,peak+3.f,(float)frame);
    if (win <= 0) logo(x-112,y,46);
    else {
      Ink::Turn pop(ink,x-112,y,0,win+.22f*sinf(PI*win));
      SquirrelPage::ribbon(x-112,y);
    }
  }
  void overlay() const {
    if (reel && !loading) return signature();
    float y = ink.H-38;
    if (loading) {
      float x = ink.W*.5f, mid = ink.H*.5f;
      ink.box(0,0,ink.W,ink.H,0,c(0x342233),c(0x102b28));
      ink.disc(x,mid-48,48,c(gold));
      logo(x,mid-48,92);
      ink.text(FN_MARK,34,x,mid+42,c(cream),"Squirrel",0);
      ink.text(FN_CAPS,19,x,mid+83,c(gold),"LOADING   /   "+place,0);
      for (int i = -1; i <= 1; i++) ink.disc(x+i*16,mid+116,4+1.6f*sinf(8*age-i),c(cream));
      ink.key(36,y,"P",13);
      ink.text(FN_BODY,17,43+ink.keyW("P",13),y,c(cream),"Back");
      return;
    }
    ink.box(24,22,257,66,17,c(fur,.95f));
    ink.disc(57,55,23,c(gold));
    if (prize) acorn(57,55,40);
    else logo(57,55,42);
    ink.fit(FN_BODY,23,91,43,c(cream),title,175);
    ink.fit(FN_CAPS,16,91,68,c(gold),score+"   /   "+place,176);
    ink.box(24,y-17,225,34,12,c(fur,.90f));
    float x = 36;
    for (auto k : {KeyRow{"Z","New angle"},KeyRow{"P","Back"}}) {
      ink.key(x,y,k.k,13);
      x += ink.keyW(k.k,13)+7;
      ink.text(FN_BODY,17,x,y,c(cream),k.d);
      x += ink.width(FN_BODY,17,k.d)+16;
    }
    ink.box(0,ink.H-5,ink.W,5,0,c(fur,.7f));
    ink.box(0,ink.H-5,ink.W*sat((float)frame/last),5,0,c(gold));
  }
};
static SquirrelReplay squirrelReplay;
