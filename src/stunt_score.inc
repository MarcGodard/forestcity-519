// Score what survives on the small tape. A second judge runs on the server.
struct StuntScore {
  using Cut = ClipTape::Pocket;
  using Frame = Cut::Frame;
  enum Move { ROAD, AIR, GRIND, MANUAL, NOSE, SIDE, SLIDE, PASS };
  static constexpr int KEEP = 300, POST = 500;
  int points = 0, links = 0, hard = 0, passes = 0, rotations = 0;
  int best = 0, start = 0, peak = 0, end = 0, metres = 0;
  Move main = ROAD;
  int cleared = 0;
  float clearance = 0;

  static Move move(int mode, int flags, int wheels, vec3 v, quat q) {
    float speed = len(flat(v));
    if (mode == PM_SWIM) return ROAD;
    if (mode != PM_CAR) {
      if (flags & SNF_GRIND) return GRIND;
      if (!(flags & SNF_GROUND)) return AIR;
      if (flags & SNF_MANUAL && speed > 2) return MANUAL;
      return ROAD;
    }
    if (!wheels) return AIR;
    if (speed < 6) return ROAD;
    vec3 right = qrot(q,{0,0,1});
    if ((wheels == 5 && right.y > .24f) || (wheels == 10 && right.y < -.24f)) return SIDE;
    if (speed > 10 && fabsf(dot(flat(v),right)) > speed*.35f && dot(flat(v),qrot(q,{1,0,0})) > 0 &&
        qrot(q,{0,1,0}).y > .85f) return SLIDE;
    return ROAD;
  }
  static Move move(const Cut &c, int i) {
    auto &f = c.frames[i];
    return move(c.mode,f.flags,f.wheels,f.vel,f.ride.q);
  }
  void mark(Move m, int a, int top, int b, int distance, int value, int place = 0) {
    links++;
    points += value;
    hard += place;
    if (value + place > best) {
      best = value + place, main = m, start = a, peak = top, end = b, metres = distance;
    }
  }
  static double ground(const Frame &a, const Frame &b) {
    return std::hypot(double(b.x-a.x),double(b.z-a.z));
  }
  // Measure over two frames so a deck wobbling in place earns no turns.
  static float spin(quat a, quat b) {
    return 2*acosf(std::min(1.f,fabsf(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w)));
  }
  void section(const Cut &c, Move m, int a, int b) {
    const auto &f = c.frames;
    const int n = b-a, mid = (a+b)/2;
    int top = a;
    double path = 0;
    float angle = 0;
    for (int i = a; i < b; i++) {
      if (f[i].y > f[top].y) top = i;
      if ((i-a)%2) continue;
      int j = std::min(i+2,b);
      path += ground(f[i],f[j]);
      if (c.mode == PM_BOARD) angle += spin(f[i].boardQ,f[j].boardQ);
      else if (c.riding()) angle += spin(f[i].ride.q,f[j].ride.q);
    }
    int d = int((path+500)/1000), fall = (f[a].y-f[b].y+500)/1000;
    if (m == AIR) {
      // Ignore curbs, suspension bounce, ordinary jogging jumps and flights without a takeoff.
      if (a < 9 || n < 10 || top == b-1 || f[top].y-std::min(f[a].y,f[b-1].y) < 100) return;
      d = int((ground(f[a],f[b])+500)/1000);
      int rise = (f[top].y-f[a].y+50)/100;
      if (c.mode == PM_FOOT && (n < 29 || (fall < 2 && d < 8))) return;
      if (c.mode == PM_CAR) {
        // A jump has an arc. Wheel contacts alone can vanish over uneven ground.
        int h = (n-1)/2;
        if (n < 16 || d < 7 || 2*f[mid].y-f[mid-h].y-f[mid+h].y < 4*h*h) return;
        if (f[a+2].vel.y - f[b-2].vel.y < (n-4)*.17f) return;
      }
      if (rise < 2 && fall < 1 && n < 20) return;
      if (c.kind == VK_BMX) {
        for (int k : {BX_BARS,BX_WHIP}) {
          float turn = fabsf(f[b].ride.ex[k] - f[a].ride.ex[k]);
          angle += TAU*std::min(3,int(turn/TAU+.1f));
        }
      }
      if (d < 2 && angle < PI) return;
      int halves = std::min(8,int(angle/PI+.13f));
      rotations += halves;
      int value = 4*n + 5*rise + d*(c.mode == PM_CAR ? 12 : 16) + halves*120;
      mark(m,a,std::max(a+n/4,std::min(top,b-n/4)),b,d,value,40*std::min(8,std::max(0,fall-1)));
    } else if (m == GRIND && n >= 9 && d >= 2) {
      // A snap onto a rail may move the board. The slide itself follows its speed.
      double travel = 0;
      for (int i = a; i < b; i++) travel += len(flat(f[i].vel))/30.;
      if (fabs(path/1000.-travel) > .75+.15*travel) return;
      int rail = (f[mid].flags & SNF_METAL) ? 80 : 0;
      mark(m,a,mid,b,d,70 + 5*n + 14*d,rail + 50*std::min(6,std::max(0,fall)));
    } else if (m == MANUAL && n >= 21 && d >= 4) {
      // Allow the first few frames to lift, then look for the actual balance.
      int back = 0, front = 0;
      for (int i = a; i < b; i++) {
        if (c.mode == PM_BOARD) {
          if (fabsf(dot(f[i].up,qrot(f[i].boardQ,{1,0,0}))) > .12f) back++;
        } else {
          float lift = qrot(f[i].ride.q,{1,0,0}).y;
          if (lift > .22f && f[i].wheels == 4) back++;
          if (lift < -.22f && f[i].wheels == 1) front++;
        }
      }
      if (2*std::max(back,front) < n) return;
      mark(back > front ? MANUAL : NOSE,a,mid,b,d,5*n + 7*d);
    } else if (m == SIDE && n >= 12 && d >= 4) {
      mark(m,a,mid,b,d,160 + 13*n + 10*d);
    } else if (m == SLIDE && n >= 18 && d >= 12 && angle > .55f) {
      mark(m,a,mid,b,d,4*n + 8*d + 95*std::min(5,int(angle/1.57f)));
    }
  }
  // A close pass must cross the other vehicle's path in relative motion.
  // Use the nearest point between samples, even when two cars meet at speed.
  void traffic(const Cut &c) {
    for (auto &p : c.traffic) {
      int n = (int)p.path.size();
      if (n < 6) continue;
      auto relative = [&](int j) { return p.path[j].p - c.frames[3*(p.first+j)].pos; };
      float nearest = 100, closing = 0, above = 0;
      int at = 0;
      for (int j = 1; j < n; j++) {
        vec3 a = relative(j-1), b = relative(j), v = flat(b-a);
        float vv = dot(v,v);
        if (vv < .01f) continue;
        float t = -dot(flat(a),v)/vv;
        if (t < 0 || t > 1) continue;
        vec3 near = lerp(a,b,t);
        float dist = len(flat(near));
        if (dist < nearest) nearest = dist, closing = sqrtf(vv), above = -near.y, at = j;
      }
      // See both approach and exit. A sudden change of speed is no pass.
      if (at < 3 || at+2 >= n || closing < 1.1f) continue;
      int i = 3*(p.first+at);
      if (i+15 >= (int)c.frames.size() || len(flat(c.frames[i].vel)) < 13) continue;
      vec3 axis = norm(flat(relative(at)-relative(at-1)));
      if (dot(relative(at-3),axis) > -2.4f || dot(relative(at+2),axis) < 2.4f) continue;
      bool steady = true;
      for (int j = at-2; j <= at+1; j++) {
        vec3 v = p.path[j].p - p.path[j-1].p;
        if (len(p.path[j+1].p - p.path[j].p - v) > .75f) steady = false;
      }
      if (!steady) continue;
      int k = p.path[0].kind;
      bool car = k <= VK_LIMO || modern(k) || k == VK_STOCK;
      if (main == AIR && !cleared && i > start && i < end && car && nearest < .85f && above > 2.1f && above < 8) {
        hard += 220;
        cleared = i-1, clearance = above;
      }
      float width = (c.mode == PM_CAR ? .93f : .37f) + (shelled(k) ? .93f : .37f);
      if (passes >= 4 || fabsf(above) >= 1.25f || nearest < width || nearest > width+.82f) continue;
      bool moving = len(flat(p.path[at+1].p-p.path[at-2].p)) > .6f;
      passes++;
      mark(PASS,i-4,i,i+3,0,moving ? 155 : 80,closing > 3 && moving ? 145 : 60);
    }
  }
  explicit StuntScore(const Cut &c) {
    int last = (int)c.frames.size()-1;
    if (last < 30 || c.mode == PM_SWIM) return;
    // Leave room to see it land and roll away.
    for (int i = last-14; i <= last; i++) {
      auto &f = c.frames[i];
      if (move(c,i) != ROAD || (c.riding() && qrot(f.ride.q,{0,1,0}).y < .68f)) return;
    }
    if (c.riding() && c.kind != VK_BMX && len(flat(c.frames[last].vel)) < 3) return;
    for (int i = 0; i < last;) {
      Move m = move(c,i);
      if (m == ROAD) { i++; continue; }
      int a = i++;
      while (i < last) {
        if (move(c,i) == m) i++;
        else if (i+1 < last && move(c,i) == ROAD && move(c,i+1) == m) i += 2;
        else break;
      }
      section(c,m,a,i);
    }
    if (c.riding()) traffic(c);
    if (!links) return;
    // A second move or a tight landing makes a line. Repeating moves has a ceiling.
    points = (points + std::min(500,hard)) * (10 + std::min(4,links-1)) / 10;
    points = std::min(99999,points);
  }
  std::string title(const Cut &c) const {
    switch (main) {
    case GRIND: return fmt("%d m grind",metres);
    case SIDE: return fmt("%d m on two wheels",metres);
    case MANUAL: return fmt("%d m %s",metres,c.mode == PM_BIKE && c.kind != VK_BMX ? "wheelie" : "manual");
    case NOSE: return fmt("%d m %s",metres,c.kind == VK_BMX ? "nose manual" : "stoppie");
    case SLIDE: return fmt("%d m drift",metres);
    case PASS: return passes > 1 ? fmt("%d close calls",passes) : "That was close";
    case AIR:
      if (cleared) return fmt("%d m over a car",metres);
      if (c.mode == PM_BOARD && rotations >= 2) return links > 1 ? "Flip combo" : "Deck flip";
      if (c.kind == VK_BMX && rotations >= 2) return links > 1 ? "BMX combo" : "BMX spin";
      return fmt("%d m jump",metres);
    default: return "";
    }
  }
};

// Use the cheap cues at 10 Hz. Cut and judge once, after a quiet second.
void Stunts::watch(const Snap &s, const Mark &m) {
  using Cut = ClipTape::Pocket;
  long t = recd.count-1;
  if (s.veh >= 0 && !Cut::safe(s.veh_[s.veh])) return;
  bool active = StuntScore::move(s.mode,s.flags,m.wheels,s.vel,s.veh >= 0 ? s.veh_[s.veh].q : quat()) != StuntScore::ROAD;
  if (!active && hero.riding() && len(flat(s.vel)) >= 13) {
    for (auto &v : s.veh_) {
      if (v.kind < 0 || &v == &s.veh_[s.veh]) continue;
      vec3 d = v.p-s.pos;
      if (dot(d,d) < 24 && Cut::safe(v)) { active = true; break; }
    }
  }
  if (active) {
    if (first < 0) first = t;
    last = t;
    return;
  }
  if (first < 0 || t-last < 132) return;
  long a = std::max({first-156,t-960,((std::max(since,recd.low)+11)/12)*12});
  first = last = -1;
  if (t-a < 180) return;
  auto data = Cut::gather(a,t);
  Cut cut;
  if (!cut.read(data)) { rejects++, fault = cut.fault; return; }
  StuntScore score(cut);
  if (score.points < StuntScore::KEEP || (t-recent.tick < 1200 && score.points <= recent.score)) return;
  since = t;
  recent = {std::move(data),score.title(cut),t,score.points,day(time(nullptr))};
  if (cue < 0 || t-cue > 1800) cue = t;
  seen++;
}
