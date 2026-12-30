// ============================================================================
//  28. THE SECOND PROGRAM
//      Makes one clip out of a recording (ClipTape, clips.h) and ends: loads the
//      streets round it, plays it off screen picture by picture, lets the
//      sound be made for the same moments, and hands both to ffmpeg. It runs
//      beside the game, so it takes what processor and graphics have left.
// ============================================================================
#ifdef __linux__
struct Film {
  ClipTape tape;
  ClipJob job;
  ClipCtl *ctl = nullptr;
  int w = 1080, h = 1920;
  double t = 0;
  bool chase = false;  // a camera of its own, where the player sat behind the wheel
  vec3 way{0, 0, 0};
  float px = 0, py = 0, wide = 0;
  static double now() { return platNow(); }

  // ---- the camera ----
  View follow(const Snap &s, float dt) {
    const Body b = bodyAt({}, (long)t);
    const vec3 f = flat(b.v), d = len(f) > 1.5f ? norm(f) : yawDir(s.heading);
    way = len(way) < .5f ? d : norm(lerp(way, d, 1 - expf(-3.2f * dt)) + vec3{1e-4f, 0, 0});
    View v;
    v.at = b.c + vec3{0, .35f * b.k, 0};
    const float room = 3.3f * b.k + .4f;
    const vec3 back = norm(way * -1.f + vec3{0, .30f, 0});
    v.eye = v.at + back * std::max(1.6f, std::min(room, W.sight(v.at, back, room + .4f) - .3f));
    v.eye.y = std::max(v.eye.y, W.ground(v.eye.x, v.eye.z, v.eye.y + .5f).y + .4f);
    v.fov = 1.05f;
    return v;
  }
  size_t lensAt(long n) const {
    const auto &L = tape.lens;
    const size_t i = (size_t)(std::upper_bound(L.begin(), L.end(), n, [](long a, const Lens &l) { return a < l.n; }) - L.begin());
    return i ? i - 1 : 0;
  }
  // His own camera had a wall before it, or looked elsewhere, for longer than it takes to pass a lamp post.
  bool lost() const {
    for (long n = (long)t; n < (long)t + 40; n += 10) {
      const View &v = tape.lens[lensAt(std::min(n, tape.b))].v;
      const vec3 p = bodyAt({}, std::min(n, tape.b)).c, d = p - v.eye;
      if (dot(d, norm(v.at - v.eye)) > .6f && W.clear(v.eye, p)) return false;
    }
    return true;
  }
  float ownT = 0;    // seconds the camera of the film stays at least
  bool own = false;  // and whether it was the one last time
  View played(const Snap &s, float dt, bool &cut) {
    const auto &L = tape.lens;
    if (chase || L.empty()) return follow(s, dt);
    ownT = lost() ? 1.2f : ownT - dt;
    const bool was = own;
    own = ownT > 0;
    cut |= own != was;
    if (own) return follow(s, was ? dt : 9);
    size_t i = lensAt((long)t);
    View v = L[i].v;
    if (i + 1 < L.size() && L[i + 1].n - L[i].n < 9 && len(L[i + 1].v.eye - v.eye) < 4) {
      const float k = sat((float)(t - L[i].n) / (L[i + 1].n - L[i].n));
      const View &n = L[i + 1].v;
      v.eye = lerp(v.eye, n.eye, k), v.at = lerp(v.at, n.at, k), v.fov = lerp(v.fov, n.fov, k), v.keep = lerp(v.keep, n.keep, k);
    }
    v.fade = 1;
    return v;
  }
  // A phone's picture is three times narrower than the one the camera was planned for. Turns it towards whom it is about, and steps back with the zoom until he
  // fits. cut: a new shot, nothing to glide from.
  void frame(View &v, const Snap &s, const Star &who, bool rig, bool cut, float dt) {
    const float asp = (float)w / h, tv = tanf(v.fov * .5f);
    const bool tall = asp < 1;
    float want = tv * (tall ? 1.22f : 1);
    if (!rig) {
      const vec3 f = norm(v.at - v.eye), r = norm(cross(f, v.up)), u = cross(r, f);
      const int id = who.veh >= 0 ? who.veh : who.veh == -1 && (s.mode == PM_CAR || s.mode == PM_BIKE) ? s.veh : -1;
      const Body b = bodyAt(who, (long)t);
      const vec3 to = (id >= 0 && s.veh_[id].kind >= 0 ? s.veh_[id].p + qrot(s.veh_[id].q, {0, VEH[s.veh_[id].kind].cy, 0}) : who.veh == -1 ? s.sk.j[J_PELVIS] : b.c) - v.eye;
      const float z = dot(to, f);
      if (z > .6f) {
        const float x = dot(to, r) / z, y = dot(to, u) / z, th = want * asp;
        const float gx = tall ? x - clampf(x, -.16f * th, .16f * th) : x - clampf(x, -.5f * th, .5f * th), gy = y - clampf(y, -.30f * want, .26f * want), k = cut ? 1 : 1 - expf(-7 * dt);
        px += (gx - px) * k, py += (gy - py) * k;
        float mx = 0, my = 0;
        auto see = [&](vec3 p) {
          const vec3 d = p - v.eye;
          const float q = std::max(.5f, dot(d, f));
          mx = std::max(mx, fabsf(dot(d, r) / q - px)), my = std::max(my, fabsf(dot(d, u) / q - py));
        };
        if (id >= 0 && s.veh_[id].kind >= 0) {
          const VehS &c = s.veh_[id];
          const VehSpec &q = VEH[c.kind];
          for (int i = 0; i < 8; i++) see(c.p + qrot(c.q, {i & 1 ? q.half.x : -q.half.x, q.cy + (i & 2 ? q.half.y : -q.half.y), i & 4 ? q.half.z : -q.half.z}));
        } else
          for (int i = 0; i < 4; i++) see(v.eye + to + r * (i & 1 ? .55f : -.55f) * b.k + u * (i & 2 ? 1.f : -1.f) * b.k);
        want = std::max(want, std::max(mx / asp, my) * 1.14f);
      }
      const float L = len(v.at - v.eye);
      v.at = v.eye + norm(f + r * px + u * py) * L;
    } else
      px = py = 0;
    want = std::min(want, tall ? 1.3f : 1.f * std::max(1.f, tv));
    wide = cut || wide <= 0 ? want : wide + (want - wide) * (1 - expf(-(want > wide ? 12 : 2.2f) * dt));
    v.fov = 2 * atanf(wide);
  }

  // Who made it and where it is to be had, small, up on the left: apps lay their own things over the top edge, the right side and the lower third.
  void sign() {
    const bool tall = h > w;
    const float x = tall ? 26 : 34, y = tall ? 122 : 46, z = tall ? 26 : 30;
    ink.begin(0, w, h);
    Ink::Dim d(ink, .86f);
    Front::emblem(x, y, z);
    Ink::Fx f = Hud::ol(1.5f, 0x101510, 1);
    ink.text(FN_CAPS, z * .62f, x + z * 1.25f, y - z * .20f, Ink::C(0xffffff), "FOREST CITY", -1, f);
    ink.text(FN_BODY, z * .44f, x + z * 1.27f, y + z * .32f, Ink::C(0xffffff), "forestcity519.ca", -1, f);
    ink.flush();
  }

  // ---- the work ----
  bool fail(const char *why) {
    if (ctl) snprintf(ctl->text, sizeof ctl->text, "%s", why), ctl->state = 3;
    fprintf(stderr, "film: %s\n", why);
    return false;
  }
  static void settle(vec3 p, vec3 v, float far) {  // the streets round here, as they melt in while one drives, but waited for
    static int patience = 60000;  // half a minute in all: better a clip with a gap than none
    for (;;) {
      W.stream(p, v);
      if (W.whole(p, 118, far) || --patience < 0) return;
      usleep(500);
    }
  }
  bool make() {
    const double t0 = now();
    if (!tape.read(job.tape)) return fail("The recording of this clip is from an older version of the game.");
    if (gTown.on ? tape.city != gTown.file : !tape.city.empty()) return fail("The city of this clip is not there any more.");
    if (job.wide) w = 1920, h = 1080;
    if (!platHidden(1920, 1920, true)) return fail("The graphics driver cannot draw off screen.");
    tape.before();
    saves.open("");
    net.open("");
    saves.told = true;
    const vec3 begin = ((const Snap *)&tape.data[tape.tick[0].head])->pos;
    game.begin = &begin;
    game.init();
    game.begin = nullptr;
    tape.after();
    front.title = false;
    gStory = false;
    game.mode = Game::REPLAY;
    W.hold = true;
    sim.seat = sim.glass = sim.scope = false;
    Snap &s = game.shown;
    Replay &r = replay;
    const bool cut = tape.edited;
    if (cut) {
      r.shots = tape.cut.shots, r.cast = tape.cut.cast, r.bump = tape.cut.bump, r.film = tape.cut.film, r.seed = tape.cut.seed;
      if (r.shots.empty()) return fail("There is nothing on this recording.");
      r.cur = 0, r.t = t = r.shots[0].a, r.whole = true;
    } else {
      r.shots.clear();
      t = tape.start;
      int in = 0;
      for (auto &l : tape.lens) in += l.inside;
      chase = in * 8 > (int)tape.lens.size();
    }
    r.on = true;
    const float dt = 1.f / job.fps;
    float all = 0;
    if (cut)
      for (auto &q : r.shots) all += Replay::playLen(q.a, q.b, q.ramp, q.pace);
    else
      all = (float)(tape.b - tape.start) / 120;
    const float from = clampf(job.from, 0, std::max(0.f, all - 1)), to = std::min(job.to, all);

    auto set = [&](float step) {  // the world as it was at t
      gTime = s.t;
      gEnv.hour = s.hour;
      const auto &x = recd.extra((long)t);
      gEnv.rain = x.rain, gEnv.wet = x.wet, gEnv.fog = x.fog, gSignals = x.signals;
      hero.p = s.pos, hero.v = s.vel, hero.yaw = s.heading;
      if (!tape.lens.empty()) ads.wall = tape.lens[lensAt((long)t)].wall;
      settle(s.pos, s.vel, 1000);
      tape.fell();
      traffic.kerbs(s.pos);
      fx.step(s, step);
    };
    size_t shot = 0;
    auto look = [&](bool first) {
      View v;
      if (cut) {
        v = r.view();
        const Shot &o = r.shots[r.cur];
        frame(v, s, r.cast[o.who].who, Replay::bolted(o.type) || o.type == SH_TOP, first || shot != r.cur, dt);
        shot = r.cur;
      } else {
        v = played(s, dt, first);
        frame(v, s, {}, false, first, dt);
      }
      r.eye = v.eye, r.at = v.at;
      return v;
    };
    const vec3 p0 = recd.head(cut ? (long)t : tape.start).pos, p1 = recd.head(tape.b).pos;
    fprintf(stderr, "film: ticks %ld to %ld, from %.0f %.0f to %.0f %.0f, %zu parked cars, %zu characters\n", tape.start, tape.b, p0.x, p0.z, p1.x, p1.z, tape.spot.size(), tape.cast.size());
    recd.sample(t, s);
    r.snap = s;  // a camera bolted to a car asks where it is before the first step
    W.stream(s.pos, {0, 0, 0}, true);
    settle(s.pos, {0, 0, 0}, 1450);
    if (!cut) {  // engines are running when it begins, and smoke hangs where it hung
      const double a = std::max((double)tape.a, t + from * 120 - 150);
      const double goal = t + from * 120;
      for (t = a; t < goal - 1; t += 120 * dt) recd.sample(t, s), set(dt), look(t == a), hear(false);
      t = goal;
      recd.sample(t, s);
    }
    set(dt);
    if (cut) {
      float sdt = 0;
      for (float a = 0; a < from; a += dt)
        if (r.step(dt, sdt)) t = r.t, s = r.snap, set(sdt), look(false), hear(false);
      for (int i = 0; i < job.fps / 2; i++) look(i == 0 && from <= 0), hear(false);
    }
    {
      const View v = look(from <= 0 && cut);
      for (int i = 0; i < 10; i++) game.scene(v, dt, 0, w, h, 1);  // shadows and exposure find their level
    }
    auto advance = [&] {
      bool more = true;
      float sdt = dt;
      if (cut) {
        more = r.step(dt, sdt);
        if (more) t = r.t, s = r.snap;
      } else {
        t += 120 * dt;
        if (t > tape.b) more = false;
        else recd.sample(t, s);
      }
      if (more) set(cut ? sdt : dt);
      return more;
    };
    return encode(t0,std::max(1,(int)((to-from)*job.fps)),[&] { return look(false); },advance);
  }

  // An SQ01 never goes through the native, build-specific tape reader.
  bool stunt(const char *file, bool winner) {
    const double t0 = now();
    FILE *in = !strcmp(file,"-") ? stdin : fopen(file,"rb");
    if (!in) return fail("Cannot open the Squirrel recording.");
    std::string bytes(ClipTape::Pocket::LIMIT+1,0);
    bytes.resize(fread(bytes.data(),1,bytes.size(),in));
    bool complete = feof(in) && !ferror(in);
    if (in != stdin) fclose(in);
    auto &r = squirrelReplay;
    if (!complete || !r.cut.read(bytes) || r.cut.city) return fail("Invalid Squirrel recording.");
    if (StuntScore(r.cut).points < StuntScore::POST) return fail("Below the contest score.");
    if (!gTown.load("london-on")) return fail("London is missing.");
    if (!winner) w = 960, h = 540;
    job.mark = false;
    if (!platHidden(w,h,true)) return fail("The graphics driver cannot draw off screen.");
    gEnv = r.cut.env;
    saves.open("");
    net.open("");
    saves.told = true;
    game.begin = &r.cut.frames.front().pos;
    game.init();
    game.begin = nullptr;
    front.title = false;
    gStory = false;
    game.mode = Game::REPLAY;
    sim.seat = sim.glass = sim.scope = false;
    W.hold = replay.on = true;
    if (!r.load(bytes,winner)) return fail("Cannot play this Squirrel recording.");
    settle(r.cut.frames.front().pos,{},1450);
    settle(r.cut.frames[r.peak].pos,{},1000);
    r.plan(0,winner);
    View v;
    const float dt = 1.f/job.fps;
    auto advance = [&] {
      if (!r.step(dt,game.shown,v)) return false;
      gTime = game.shown.t;
      settle(game.shown.pos,game.shown.vel,1000);
      return true;
    };
    if (!advance()) return fail("Empty recording.");
    for (int i = 0; i < 10; i++) game.scene(v,dt,0,w,h,1);
    return encode(t0,(int)ceilf((r.last+1)/.4f),[&] { return v; },advance);
  }
  [[noreturn]] static void runStunt(const char *file, const std::string &output, bool winner) {
    signal(SIGPIPE,SIG_IGN);
    alarm(900);
    umask(0077);
    static Film f;
    static ClipCtl status{};
    f.ctl = &status;
    bool ok = false;
    std::string dir = output.substr(0,output.rfind('/')+1)+".squirrel-XXXXXX";
    if (output.size() <= 4 || output.substr(output.size()-4) != ".mp4" || !access(output.c_str(),F_OK))
      f.fail("Choose a new .mp4 file.");
    else if (!mkdtemp(dir.data())) f.fail("Cannot create a private work folder beside the film.");
    else {
      if (char *path = realpath(dir.c_str(),nullptr)) {
        f.job.ctl = f.job.out = std::string(path)+"/clip";
        free(path);
        f.log = f.job.out+".log";
        if (f.stunt(file,winner)) {
          const std::string film = f.job.out+".mp4";
          ok = !link(film.c_str(),output.c_str());
          if (!ok) f.fail("Cannot save the video under this name.");
          unlink(film.c_str());
        }
        if (!ok) {
          if (FILE *l = fopen(f.log.c_str(),"r")) {
            char line[512];
            while (fgets(line,sizeof line,l)) fputs(line,stderr);
            fclose(l);
          }
        }
        unlink(f.log.c_str());
      }
      rmdir(dir.c_str());
    }
    fflush(stderr);
    _exit(ok ? 0 : 1);
  }
  std::string log;
  std::vector<float> left, right, pcm;
  void hear(bool take) {
    const int n = (int)(Audio::SR/job.fps);
    left.assign(n,0), right.assign(n,0);
    game.mix();
    snd.render(left.data(),right.data(),n);
    for (int i = 0; take && i < n; i++) pcm.push_back(left[i]), pcm.push_back(right[i]);
  }
  template<class Camera, class Step>
  bool encode(double t0, int frames, Camera look, Step advance) {
    const float dt = 1.f/job.fps;
    if (log.empty()) log = Clips::cache()+"/ffmpeg.log";
    ctl->took[0] = (float)(now() - t0);
    ctl->state = 1;

    // pictures go out through a pipe, three of them on their way at a time
    const std::string raw = job.ctl + ".film", wav = job.ctl + ".sound", part = job.out + fmt(".%d.part", (int)getpid());
    std::vector<std::string> a{"ffmpeg", "-nostdin", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "bgr0", "-s", fmt("%dx%d", w, h), "-r", fmt("%d", job.fps), "-i", "pipe:0", "-vf",
                               "vflip,scale=out_color_matrix=bt709:out_range=tv,format=yuv420p"};
    for (auto &x : Tool::h264()) a.push_back(x);
    for (auto &x : {std::string("-f"), std::string("mp4"), raw}) a.push_back(x);
    int pipe_[2];
    if (!Tool::pair(pipe_)) return fail("The computer has no room for one more program.");
    fcntl(pipe_[1], F_SETPIPE_SZ, 1 << 20);
    const pid_t enc = Tool::run(a, pipe_[0], -1, log);
    ::close(pipe_[0]);
    const double t1 = now();
    const size_t size = (size_t)w * h * 4;
    GLuint pbo[3];
    glGenBuffers(3, pbo);
    for (GLuint b : pbo) glBindBuffer(GL_PIXEL_PACK_BUFFER, b), glBufferData(GL_PIXEL_PACK_BUFFER, size, nullptr, GL_STREAM_READ);
    int n = 0, out = 0;
    bool good = enc > 0;
    auto send = [&] {
      glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo[out++ % 3]);
      if (const char *m = (const char *)glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, size, GL_MAP_READ_BIT)) {
        for (size_t i = 0; good && i < size;) {
          const ssize_t k = ::write(pipe_[1], m + i, size - i);
          if (k > 0) i += (size_t)k;
          else if (errno != EINTR) good = false;
        }
        glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
      } else
        good = false;
    };
    double work = 0;
    bool more = true;
    for (; n < frames && good && more; n++) {
      const double b = now();
      const View v = look();
      hear(true);
      game.scene(v, dt, 0, w, h, 1);
      if (squirrelReplay.reel) {
        ink.begin(0,w,h);
        squirrelReplay.signature();
        ink.flush();
      } else if (job.mark) sign();
      glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
      glPixelStorei(GL_PACK_ALIGNMENT, 1);
      glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo[n % 3]);
      glReadPixels(0, 0, w, h, GL_BGRA, GL_UNSIGNED_BYTE, nullptr);
      glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
      glFinish();
      const double e = now() - b;
      if (n >= 2) send();
      work += e;
      ctl->done = (float)(n + 1) / frames;
      if (ctl->play) usleep((useconds_t)(std::min(.1, e * rest()) * 1e6));  // room for the game
      more = advance();
    }
    while (out < n && good) send();
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    ::close(pipe_[1]);
    good = Tool::wait(enc) && good;
    fprintf(stderr, "film: at the end %s\n", ClipTape::standing(game.shown.pos).c_str());
    ctl->took[1] = (float)(now() - t1), ctl->took[3] = (float)(work / std::max(1, n) * 1000);
    const double t2 = now();
    if (good) good = sound(pcm, wav);
    if (good)
      good = Tool::wait(Tool::run({"ffmpeg", "-nostdin", "-v", "error", "-y", "-i", raw, "-i", wav, "-map", "0:v", "-map", "1:a", "-c:v", "copy", "-c:a", "aac", "-b:a", "192k", "-ar", "48000", "-map_metadata", "-1",
                                   "-movflags", "+faststart", "-f", "mp4", part}, -1, -1, log));
    unlink(raw.c_str()), unlink(wav.c_str());
    const std::string name = good ? ClipJob::settle(part, job.out) : "";
    if (name.empty()) return unlink(part.c_str()), fail(("The video could not be written. " + log + " says why.").c_str());
    ctl->took[2] = (float)(now() - t2);
    snprintf(ctl->text, sizeof ctl->text, "%s", name.c_str());
    ctl->state = 2;
    fprintf(stderr, "film: %s, %d pictures, loading %.1f s, filming %.1f s (%.1f ms of work each), packing %.1f s\n", name.c_str(), n, ctl->took[0], ctl->took[1], ctl->took[3], ctl->took[2]);
    return true;
  }
  bool shorten() {
    const std::string part = job.out + fmt(".%d.part", (int)getpid());
    std::vector<std::string> a{"ffmpeg", "-nostdin", "-v", "error", "-y", "-ss", fmt("%.3f", job.from), "-to", fmt("%.3f", job.to), "-i", job.cut, "-map_metadata", "-1"};
    for (auto &s : Tool::h264()) a.push_back(s);
    for (const char *s : {"-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart", "-f", "mp4"}) a.push_back(s);
    a.push_back(part);
    const std::string name = Tool::wait(Tool::run(a, -1, -1, Clips::cache() + "/ffmpeg.log")) ? ClipJob::settle(part, job.out) : "";
    if (name.empty()) return unlink(part.c_str()), fail(("The cut could not be saved. " + Clips::cache() + "/ffmpeg.log says why.").c_str());
    snprintf(ctl->text, sizeof ctl->text, "%s", name.c_str());
    ctl->state = 2;
    return true;
  }
  static float rest() {
    static const char *e = getenv("GRIDLOCK_CLIP_REST");  // for measuring
    static const float k = e ? (float)atof(e) : 1.5f;
    return k;
  }
  static bool sound(std::vector<float> &x, const std::string &file) {  // as loud as others in the feed, without a click at either end
    float top = 1e-4f;
    for (float v : x) top = std::max(top, fabsf(v));
    const float g = std::min(3.f, .89f / top);
    const size_t n = x.size() / 2, in = 400, off = std::min<size_t>(n / 4, 9000);
    std::vector<int16_t> o(x.size());
    for (size_t i = 0; i < x.size(); i++) {
      const size_t k = i / 2;
      o[i] = (int16_t)(clampf(x[i] * g * std::min(1.f, (float)k / in) * std::min(1.f, (float)(n - k) / off), -1, 1) * 32767);
    }
    FILE *f = fopen(file.c_str(), "wb");
    if (!f) return false;
    const uint32_t by = (uint32_t)o.size() * 2, r = (uint32_t)Audio::SR, h[11] = {0x46464952, by + 36, 0x45564157, 0x20746d66, 16, 0x20001, r, r * 4, 0x100004, 0x61746164, by};
    const bool ok = fwrite(h, 4, 11, f) == 11 && fwrite(o.data(), 2, o.size(), f) == o.size();
    return !fclose(f) && ok;
  }
  // Ending gives everything back to the graphics card in one go, and the game beside it would miss a picture over that. A little at a time it does not notice.
  static void quietly() {
    int n = 0;
    for (auto &t : W.tile) {
      for (GpuMesh *m : {&t->mesh, &t->glass, &t->far, &t->bank})
        if (m->vb) m->free(), n++;
      for (auto &q : t->wood)
        if (q.m.vb) q.m.free(), n++;
      if (n >= 6) n = 0, glFinish(), usleep(4000);
    }
    for (GLuint i = 1; i < 400; i++)
      if (glIsTexture(i)) glDeleteTextures(1, &i), glFinish(), usleep(4000);
  }
  // list: files with jobs, one to a line. Each job gets a program of its own.
  [[noreturn]] static void run(const std::string &list) {
    setpriority(PRIO_PROCESS, 0, 19);
    signal(SIGPIPE, SIG_IGN);
    alarm(900);  // nobody may be left to end one that hangs
    const size_t e = list.find('\n');
    const std::string file = list.substr(0, e);
    static Film f;
    bool ok = f.job.read(file) && (f.ctl = ClipCtl::open(f.job.ctl, false));
    if (ok) ok = f.job.cut.empty() ? f.make() : f.shorten();
    if (e != std::string::npos) {
      unlink(file.c_str()), unlink(f.job.ctl.c_str());
      setenv("GRIDLOCK_CLIP", list.substr(e + 1).c_str(), 1);
      execl("/proc/self/exe", "forest-city", gTown.on ? gTown.file.c_str() : "new-york", (char *)nullptr);
    }
    fflush(stderr);
    if (f.ctl && f.ctl->play && f.ctl->state == 2 && f.job.cut.empty()) quietly();
    _exit(ok ? 0 : 1);  // threads that build streets are still at it
  }
};
#endif
