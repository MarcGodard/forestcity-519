  // ---- what is to be seen of all this (included inside struct Burgle). Nothing marks a place that can be broken into but what stands before it ----
  GpuMesh rowMesh, pawnMesh;
  void drawLeaf(MB &b, const mat4 &X, Finish f, float y0, float y1, float x = 0) {  // a shut door, its handle on the right
    b.X = X;
    b.st = S(0x2e3034, M_PLAIN, .6f), b.bbox({x - .05f, y0, -.60f}, {x + .02f, y1 + .07f, .60f});
    b.st = f, b.bbox({x - .08f, y0 + .02f, -.51f}, {x, y1, .51f});
    b.st = S(0xb8bcc0, M_METAL, .3f, 0, .8f), b.ball({x - .13f, y0 + 1.0f, .40f}, {.035f, .035f, .035f}, 9, 6), b.bbox({x - .13f, y0 + .985f, .385f}, {x - .05f, y0 + 1.015f, .415f});
  }
  void drawSigns(MB &b, const mat4 &X, const Signs &s, float y, float t, float z = .95f) {
    b.X = X;
    if (s.alarm) {  // a white box high up with a red eye
      b.st = S(0xe8e6e0, M_PLAIN, .5f), b.bbox({-.10f, y + 2.5f, z}, {0, y + 2.75f, z + .22f});
      b.st = fmodf(t, 1.6f) < .12f ? S(0xff2a18, M_GLOW, .3f, 1) : S(0x5a1410, M_PLAIN, .3f), b.ball({-.11f, y + 2.56f, z + .11f}, {.02f, .02f, .02f}, 8, 5);
      b.st = S(0x2a5a9a, M_PLAIN, .5f), b.bbox({-.012f, y + 1.45f, z}, {0, y + 1.62f, z + .15f}), b.st = S(0xf2eee0, M_PLAIN, .5f), b.bbox({-.014f, y + 1.50f, z + .03f}, {0, y + 1.57f, z + .12f});
    }
    if (s.dog) {  // his bowl, licked clean, and a chewed ball
      b.st = S(0xa02c24, M_PLAIN, .35f), b.cyl({-.45f, y, -z}, {-.45f, y + .07f, -z}, .15f, .13f, 16, false), b.st = S(0xc8ccd0, M_METAL, .3f, 0, .7f), b.cyl({-.45f, y + .01f, -z}, {-.45f, y + .03f, -z}, .12f, .12f, 16, true);
      b.st = S(0xc8d040, M_CLOTH, .9f), b.ball({-.85f, y + .034f, -z + .25f}, {.034f, .034f, .034f}, 10, 7);
    }
  }
  static void drawGood(MB &b, const Good &g, vec3 p, float yaw) {
    const float k = .10f + .05f * g.places;
    b.X = mAt(p, yaw);
    b.st = S(g.col, g.shape == 0 ? M_PLAIN : g.shape == 3 ? M_METAL : M_PLAIN, g.shape == 0 ? .85f : .4f, 0, .4f);
    if (g.shape == 0) {
      b.bbox({-k, 0, -k * 1.3f}, {k, k * 1.6f, k * 1.3f});
      b.st = S(rgb(g.col) * 1.35f, M_PLAIN, .5f), b.bbox({-k - .002f, k * 1.55f, -.025f}, {k + .002f, k * 1.61f, .025f}), b.bbox({-k - .004f, k * .5f, -k * .7f}, {-k, k * 1.1f, k * .4f});
    } else if (g.shape == 1) {
      b.roundBox({0, k * .45f, 0}, {k * .9f, k * .45f, k * 1.3f}, .015f);
      b.st = S(rgb(g.col) * .45f, M_PLAIN, .25f), b.bbox({-k * .92f, k * .2f, -k}, {-k * .89f, k * .75f, k * .4f}), b.st = S(0xb8bcc0, M_METAL, .3f, 0, .7f), b.ball({-k * .92f, k * .45f, k * .8f}, {.018f, .018f, .018f}, 8, 5);
    } else if (g.shape == 2)
      b.cyl({0, 0, 0}, {0, .12f, 0}, .05f, .09f, 14, true), b.cyl({0, .12f, 0}, {0, .26f, 0}, .09f, .045f, 14, false);
    else if (g.shape == 3)
      for (float z : {-.09f, .09f}) b.cyl({0, 0, z}, {0, .03f, z}, .06f, .05f, 12, true), b.cyl({0, .03f, z}, {0, .30f, z}, .014f, .018f, 9, true), b.cyl({0, .30f, z}, {0, .33f, z}, .035f, .04f, 12, true);
    else {
      b.st = S(0x7a5a34, M_WOOD, .5f), b.bbox({-.02f, 0, -.36f}, {.02f, .5f, .36f});
      b.st = S(g.col, M_PLAIN, .7f), b.bbox({-.025f, .05f, -.31f}, {-.018f, .45f, .31f});
      b.st = S(0x4a3220, M_PLAIN, .8f), b.ball({-.03f, .2f, 0}, {.008f, .09f, .14f}, 12, 7), b.ball({-.03f, .3f, .12f}, {.008f, .05f, .06f}, 10, 6);
    }
    b.X = mat4();
  }
  void makeRow() {
    Mesh m;
    MB b(&m);
    const Finish wall = S(0xb8b4a4, M_CORRUGATE, .65f), roof = S(0x7a7c7c, M_CORRUGATE, .6f), door = S(0xc86a28, M_CORRUGATE, .55f), grey = S(0x5a5c60, M_PLAIN, .6f);
    b.st = wall, b.bbox({.12f, -.8f, -ROW}, {DEEP, 2.7f, ROW});
    b.st = roof, b.bbox({-.15f, 2.7f, -ROW - .15f}, {DEEP + .15f, 2.86f, ROW + .15f});
    b.st = S(0x9a9a96, M_STONE, .9f), b.bbox({-.9f, -.8f, -ROW}, {.12f, .015f, ROW});
    for (int i = 0; i < 5; i++) {
      const float z = (i - 2) * BAY;
      b.st = grey, b.bbox({0, 0, z - 1.45f}, {.13f, 2.45f, z - 1.3f}), b.bbox({0, 0, z + 1.3f}, {.13f, 2.45f, z + 1.45f}), b.bbox({0, 2.3f, z - 1.45f}, {.13f, 2.45f, z + 1.45f});
      b.st = door, b.bbox({.06f, 0, z - 1.3f}, {.13f, 2.3f, z + 1.3f});
      for (float y = .2f; y < 2.3f; y += .23f) b.st = S(rgb(0xc86a28) * .7f, M_PLAIN, .7f), b.bbox({.045f, y, z - 1.3f}, {.07f, y + .02f, z + 1.3f});
      b.st = S(0xb8bcc0, M_METAL, .35f, 0, .7f), b.bbox({.02f, .95f, z + .95f}, {.06f, 1.0f, z + 1.35f});
      b.st = S(0xf2eee0, M_PLAIN, .6f), b.bbox({.0f, 2.32f, z - .16f}, {.005f, 2.43f, z + .16f});
      b.st = S(0x1c1c20, M_PLAIN, .6f);
      for (int k = 0; k <= i; k++) b.bbox({-.004f, 2.34f, z - .12f + k * .05f}, {.0f, 2.41f, z - .10f + k * .05f});  // tally marks for a number
    }
    b.st = S(0xffffff, M_SIGN, .6f, .1f, 1), b.quadUV({-.17f, 2.25f + .65f, -2.4f}, {-.17f, 2.25f + .65f, 2.4f}, {-.17f, 3.65f, 2.4f}, {-.17f, 3.65f, -2.4f}, tStorage);
    b.st = grey, b.bbox({-.16f, 2.8f, -2.45f}, {-.10f, 3.7f, 2.45f});
    rowMesh.upload(m);
  }
  void makePawn() {
    Mesh m;
    MB b(&m);
    b.X = mTrans({-.34f, 0, 0});  // clear of whatever the wall has: windows, pipes, a plinth
    const Finish frame = S(0x3a2a4a, M_PLAIN, .45f), gold = S(0xd8a83a, M_METAL, .35f, 0, .6f), glass = S(0x0e1418, M_PLAIN, .08f);
    b.st = frame, b.bbox({0, 0, -2.5f}, {.36f, 3.45f, 2.5f}), b.bbox({-.16f, 0, -2.5f}, {0, .55f, 2.5f}), b.bbox({-.16f, 2.5f, -2.5f}, {0, 3.45f, 2.5f});
    for (float z : {-2.5f, .28f, 1.42f, 2.36f}) b.bbox({-.16f, .55f, z}, {0, 2.5f, z + .14f});
    b.bbox({-.16f, .55f, 1.5f}, {0, 2.5f, 2.5f});
    b.st = S(0xffe2a8, M_GLOW, .4f, .22f), b.quad({-.02f, .55f, -2.36f}, {-.02f, .55f, .28f}, {-.02f, 2.5f, .28f}, {-.02f, 2.5f, -2.36f});  // lit from behind
    Rng g(5);
    for (int i = 0; i < 9; i++) {  // guitars, clocks, a trombone: outlines before the light
      const float z = -2.2f + i * .27f;
      b.st = S(vec3{g.r(.1f, .4f), g.r(.06f, .25f), g.r(.05f, .2f)}, M_PLAIN, .6f);
      if (i % 3 == 0) b.ball({-.06f, .95f, z}, {.02f, .17f, .12f}, 14, 9), b.ball({-.06f, 1.18f, z}, {.02f, .12f, .09f}, 12, 8), b.bbox({-.07f, 1.2f, z - .02f}, {-.05f, 1.75f, z + .02f});
      else if (i % 3 == 1) b.cyl({-.07f, 1.1f, z}, {-.04f, 1.1f, z}, .12f, .12f, 18, true);
      else b.bbox({-.07f, .6f, z - .09f}, {-.04f, .6f + g.r(.25f, .7f), z + .09f});
    }
    b.st = glass, b.bbox({-.10f, .1f, .5f}, {-.06f, 2.4f, 1.36f});
    b.st = S(0x5a3a72, M_PLAIN, .4f), b.bbox({-.12f, .02f, .42f}, {-.05f, .9f, 1.42f}), b.bbox({-.12f, .9f, .42f}, {-.05f, 2.48f, .56f}), b.bbox({-.12f, .9f, 1.28f}, {-.05f, 2.48f, 1.42f}), b.bbox({-.12f, 2.36f, .42f}, {-.05f, 2.48f, 1.42f});
    b.st = S(0xffd890, M_GLOW, .4f, .15f), b.quad({-.051f, .9f, .56f}, {-.051f, .9f, 1.28f}, {-.051f, 2.36f, 1.28f}, {-.051f, 2.36f, .56f});
    b.st = S(0xffffff, M_SIGN, .6f, .22f, 1), b.quadUV({-.17f, 2.58f, -2.4f}, {-.17f, 2.58f, 2.4f}, {-.17f, 3.38f, 2.4f}, {-.17f, 3.38f, -2.4f}, tPawn);
    b.st = S(0x24242a, M_METAL, .5f, 0, .3f), b.bbox({-1.0f, 3.28f, 1.88f}, {0, 3.33f, 1.93f});
    b.st = gold;
    for (vec2 q : {vec2{-.92f, 3.08f}, vec2{-.58f, 3.08f}, vec2{-.75f, 2.86f}}) b.ball({q.x, q.y, 1.905f}, {.13f, .13f, .13f}, 18, 12);
    b.st = S(0x9a948a, M_STONE, .8f), b.bbox({-.5f, -.3f, .35f}, {0, .03f, 1.5f});
    pawnMesh.upload(m);
  }
  void draw(MB &b, const Snap &s, const View &v) {
    if (!gTown.on) return;
    const bool night_ = alone() && dark();
    for (size_t i = 0; i < all.size(); i++) {
      const Place &p = all[i];
      if (!p.ready || p.gone) continue;
      const float d = len(p.door - v.eye);
      if (d > 320) continue;
      if (p.kind == UNIT) {
        if (!rowMesh.vb) makeRow();
        R.inst(&rowMesh, mAt(p.row, p.in));
      }
      if (p.kind == WAGON) {
        static const vec3 paint[] = {rgb(0x7a3a28), rgb(0x3a5a48), rgb(0xa06a2c)};
        const vec3 c = paint[p.seed % 3];
        if (trains.shaped) R.inst(&trains.mesh[Trains::M_BOX], mAt(p.row, p.in + PI / 2), {c.x, c.y, c.z, 1});
      }
      if (d > 90) continue;
      const Signs g = signs(p);
      const mat4 X = mAt({p.door.x, 0, p.door.z}, p.in);
      const float y = p.kind == HOUSE ? p.door.y + CURB : gTown.lift(off(p.door, p.in, -.4f, 0, 0)) + CURB;
      if (p.kind == HOUSE) {
        const int k = Kit::homeVacant(p.home);
        const bool shut = leafOf == p.home;
        if (shut) {
          static const unsigned ink_[] = {0x7a2420, 0x24405a, 0x2a4a34, 0x3a2a22, 0x5a5a56};
          drawLeaf(b, X * mTrans({.10f, y + Kit::HF, 0}), S(ink_[p.seed % 5], M_PLAIN, .45f), 0, 2.08f);
          b.st = S(0x3a3e44, M_METAL, .45f, 0, .5f), b.bbox({-.16f, .84f, .30f}, {-.09f, .97f, .40f}), b.st = S(0x1c1e22, M_PLAIN, .4f), b.bbox({-.165f, .86f, .32f}, {-.16f, .92f, .38f});  // the box with the key for the agents
        }
        if (estate.owns(p.home)) {  // his now: the lamps burn, which the tile was built without
          const Kit::Home &h = Kit::homes()[(size_t)p.home];
          if (gEnv.lamps() && d < 40)
            for (auto &r : h.room) R.light(h.at((r.x0 + r.x1) * .5f, Kit::Home::fy(r.fl) + 2.2f, (r.z0 + r.z1) * .5f), {2.4f, 2.0f, 1.5f}, 5.5f);
          continue;
        }
        b.X = X * mTrans({0, y, 0});
        Rng r(p.seed + 3);
        for (int q = 0; q < 4; q++) {  // papers nobody takes in
          const float x = -.35f - r.f() * .5f, z = -.4f - r.f() * .5f, a = r.f() * .25f;
          b.st = S(q % 2 ? 0xe8e4d4 : 0xd8c8c0, M_PLAIN, .8f), b.cyl({x - a, .035f + (q > 2) * .05f, z - .16f}, {x + a, .035f + (q > 2) * .05f, z + .16f}, .034f, .034f, 9, true);
        }
        if (k == 2) {  // a sheet of plywood and what is left of the painters
          b.st = S(0xc8a068, M_PLY, .7f), b.X = X * mTrans({-.10f, y, 1.75f}) * mQuat(qaxis({0, 0, 1}, -.10f)), b.bbox({-.03f, 0, -.6f}, {0, 1.9f, .6f}), b.X = X * mTrans({0, y, 0});
          for (int q = 0; q < 3; q++) b.st = S(q == 1 ? 0xe8e4dc : 0xb8bcc0, M_METAL, .4f, 0, .4f), b.cyl({-.45f - q * .22f, 0, 1.0f + (q & 1) * .2f}, {-.45f - q * .22f, .2f, 1.0f + (q & 1) * .2f}, .09f, .09f, 14, true);
        }
        drawSigns(b, X, g, y + .35f, s.t);
      } else if (p.kind == DEPOT) {
        drawLeaf(b, X * mTrans({0, y, 0}), S(0x5a666c, M_PLAIN, .6f), 0, 2.1f, -.03f);
        b.st = S(0x9a9a96, M_STONE, .9f), b.bbox({-1.0f, -.4f, -.8f}, {0, .03f, .8f});
        b.st = S(0x3a3e42, M_METAL, .5f, 0, .4f), b.bbox({-.55f, 2.5f, -.75f}, {0, 2.56f, .75f});
        b.st = S(0xffffff, M_SIGN, .6f, 0, 1), b.quadUV({-.05f, 2.75f, -1.6f}, {-.05f, 2.75f, 1.6f}, {-.05f, 3.39f, 1.6f}, {-.05f, 3.39f, -1.6f}, tDepot[p.seed % 4]);
        b.st = S(0x2a2c30, M_PLAIN, .6f), b.bbox({-.045f, 2.72f, -1.63f}, {0, 3.42f, 1.63f});
        for (float z : {-1.5f, -1.38f}) b.st = S(0x9a7a50, M_WOOD, .85f), b.X = X * mTrans({-.22f, y, z - .5f}) * mQuat(qaxis({0, 0, 1}, -.16f)), b.bbox({-.05f, 0, -.55f}, {0, 1.15f, .5f});  // pallets against the wall
        drawSigns(b, X, g, y, s.t);
      } else if (p.kind == UNIT) {  // no padlock on this one, and leaves blown up against it
        b.X = mAt({p.door.x, p.row.y, p.door.z}, p.in);
        for (int k = 0; k < 5; k++) {
          const float z = (k - 2) * BAY - ((int)(p.seed % 5) - 2) * BAY;
          if (fabsf(z) > .1f) b.st = S(0xc8a038, M_METAL, .35f, 0, .7f), b.bbox({-.03f, .82f, z + 1.12f}, {.03f, .93f, z + 1.21f});
        }
        Rng r(p.seed);
        for (int k = 0; k < 26; k++) b.st = S(vec3{r.r(.25f, .55f), r.r(.15f, .3f), .06f}, M_PLAIN, .9f), b.ball({-.03f - r.f() * .35f, .025f, r.r(-1.2f, 1.2f)}, {.05f, .008f, .035f}, 5, 3);
        drawSigns(b, mAt({p.door.x, 0, p.door.z}, p.in), g, p.row.y, s.t, 1.46f);
      } else if (p.kind == WAGON) {  // the seal is off, and a crate stands below the door
        b.X = mAt({p.door.x, p.floor - 1.24f, p.door.z}, p.in);
        b.st = S(0x9a7a4a, M_WOOD, .85f), b.bbox({-.95f, -.3f, -.4f}, {-.25f, .42f, .4f});
        b.st = S(0xb8bcc0, M_METAL, .4f, 0, .6f), b.bbox({-.10f, 1.9f, -.9f}, {-.04f, 2.0f, -.3f});
        b.st = S(0x101012, M_PLAIN, .9f), b.bbox({-.09f, 1.35f, 1.32f}, {-.06f, 4.0f, 1.44f});  // not quite shut
      } else if (night_ && p.kind == SHOP)
        drawSigns(b, X, g, y, s.t, 1.0f);
    }
    for (auto &p : watch)
      if (p.ready && !p.gone && len(p.door - v.eye) < 90) {
        const mat4 X = mAt({p.door.x, gTown.lift(off(p.door, p.in, -.4f, 0, 0)) + CURB, p.door.z}, p.in);
        drawLeaf(b, X, S(0x3a5a48, M_PLAIN, .6f), 0, 2.1f, -.03f);
        b.st = S(0x9a9a96, M_STONE, .9f), b.bbox({-1.0f, -.4f, -.8f}, {0, .03f, .8f});
        b.st = S(0xffffff, M_SIGN, .6f, .05f, 1), b.quadUV({-.05f, 2.75f, -1.6f}, {-.05f, 2.75f, 1.6f}, {-.05f, 3.39f, 1.6f}, {-.05f, 3.39f, -1.6f}, tDepot[p.seed % 4]);
        b.st = S(0x2a2c30, M_PLAIN, .6f), b.bbox({-.045f, 2.72f, -1.63f}, {0, 3.42f, 1.63f});
        if (gEnv.lamps()) {  // this one has a lamp over the door
          b.st = S(0xfff0c8, M_GLOW, .4f, .8f), b.bbox({-.30f, 2.52f, -.14f}, {-.06f, 2.60f, .14f});
          R.light(xform(X, {-.4f, 2.45f, 0}), {2.0f, 1.7f, 1.2f}, 9);
        }
      }
    if (pawn.ready && !pawn.gone && len(pawn.door - v.eye) < 260) {
      if (!pawnMesh.vb) makePawn();
      const mat4 X = mAt(pawn.door, pawn.in);
      R.inst(&pawnMesh, X);
      if (pawnOpen() && gEnv.lamps() && len(pawn.door - v.eye) < 90) R.light(xform(X, {-.9f, 2.0f, -.4f}), {1.6f, 1.2f, .7f}, 7);
    }
    if (stir.fx == LIGHT && stir.t > .7f) {  // the lamp that hangs beside that door
      const float k = std::min(1.f, (9 - stir.t) * 2);
      b.X = mAt(stir.p + vec3{0, CURB, 0}, stir.in);
      vec3 at = xform(b.X, {-.5f, 2.6f, 0});
      if (stir.seen && stir.door.lamp.y > 0) {
        const vec3 l = stir.door.lamp;
        b.X = stir.door.X, at = xform(b.X, l + vec3{0, -.1f, .4f});
        b.st = S(0xffe2b4, M_GLOW, .5f, k), b.bbox(l - vec3{.05f, .092f, .05f}, l + vec3{.05f, .092f, .05f});
      }
      R.light(at, vec3{2.4f, 1.9f, 1.1f} * k, 11);
    }
    if (stir.seen && (stir.fx == CURTAIN || stir.fx == PEEP) && stir.t > .4f) peep(b);
    b.X = mat4();
    const bool here = room >= 0 || (phase == INSIDE && at >= 0) || (phase == TASK && way == PANEL);
    if (!here) return;
    if (room >= 0) R.inst(&den[room].gpu, mAt(roomAt, roomYaw));
    if (room >= 0 || (at >= 0 && all[(size_t)at].kind == HOUSE))
      for (auto &i : item)
        if (!i.taken && len(i.p - v.eye) < 30) drawGood(b, goods()[(size_t)i.good], i.p, i.yaw);
    if (dog.on) dog.draw(b, v);
    if (room >= 0 && alarmT > 0) {
      b.X = mAt(roomAt, roomYaw), b.st = fmodf(alarmT, .8f) < .4f ? S(0xff3020, M_GLOW, .3f, 1) : S(0x5a1410, M_PLAIN, .3f);
      b.ball(den[room].panel + vec3{.05f, .1f, .08f}, {.012f, .012f, .012f}, 8, 5), R.light(xform(b.X, den[room].panel + vec3{.4f, .1f, 0}), {.7f, .10f, .06f}, 3);
      b.X = mat4();
    }
    const bool own = len(flat(v.eye - s.pos)) < .6f;  // out of his own eyes, else out of his hand
    const vec3 e = own ? v.eye : s.pos + vec3{0, 1.45f, 0} + yawDir(s.heading) * .3f, f = own ? norm(v.at - v.eye) : hero.look;
    if (torch && (room >= 0 || insideHouse())) {
      const vec3 rt = norm(cross(f, vec3{0, 1, 0}));
      R.light(e + rt * .22f - vec3{0, .28f, 0}, {3.4f, 3.1f, 2.5f}, 24, norm(f + vec3{0, .02f, 0} - rt * .02f), .90f);
      R.light(e + f * .5f, {.10f, .10f, .09f}, 5);  // what the walls give back
    } else if (room >= 0)
      R.light(e, {.05f, .06f, .08f}, 9);  // eyes used to the dark
  }

  // One of the neighbours, pressed as flat as the gap between glass and curtain is, and only what fits the pane. The leaf is solid, nobody can stand behind it.
  void lookOut(MB &b, vec4 r, float x) const {
    static Mesh m;
    m.clear();
    MB o(&m);
    const Look l = CarArt::crewLook(seedOf({stir.p.x, stir.p.z}), DR_CIVIL);
    drawPerson(o, walkSkel({x, .02f, -.1f}, PI / 2, 0, 0, 0, 0, false, l, 0), l, 0);
    const uint32_t n0 = (uint32_t)b.out->v.size();
    for (Vtx v : m.v) {
      v.p = xform(b.X, {clampf(v.p.x, r.x, r.y), clampf(v.p.y, r.z, r.w), .014f + .029f * sat((v.p.z + .20f) / .30f)});
      v.n = norm(xdir(b.X, v.n));
      for (int k = 0; k < 3; k++) v.c[k] = (uint8_t)(v.c[k] * .16f);  // against the light, and no features: lids and lips lie too close behind each other for a depth as small as this
      v.c[3] = 255, v.m[0] = M_PLAIN, v.m[1] = 230, v.m[2] = v.m[3] = 0;
      b.out->v.push_back(v);
    }
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
      const vec3 p = m.v[m.i[k]].p, q = m.v[m.i[k + 1]].p, s = m.v[m.i[k + 2]].p;
      const float x0 = std::min({p.x, q.x, s.x}), x1 = std::max({p.x, q.x, s.x}), y0 = std::min({p.y, q.y, s.y}), y1 = std::max({p.y, q.y, s.y});
      if (x1 < r.x || x0 > r.y || y1 < r.z || y0 > r.w || cross(q - p, s - p).z <= 0) continue;  // outside, or its far side
      for (int e = 0; e < 3; e++) b.out->i.push_back(n0 + m.i[k + e]);
    }
  }
  // Somebody looks out: a hand draws one half of the curtain aside and a face comes into the gap, or the spy hole lights up and an eye covers it.
  void peep(MB &b) const {
    const Kit::FrontDoor &d = stir.door;
    const float t = stir.t, night_ = gEnv.lamps() ? 1.f : .25f, on = smooth(.4f, .7f, t) * smooth(8.4f, 7.9f, t);
    b.X = d.X;
    if (!d.curtain()) {
      const float eye = smooth(1.5f, 1.8f, t) * smooth(6.2f, 5.9f, t);
      b.st = S(vec3{1, .78f, .45f} * lerp(.9f, .02f, eye), M_GLOW, .3f, .9f * on * (1 - eye)), b.cyl({0, Kit::SPY, .008f}, {0, Kit::SPY, .0105f}, .0105f, .0105f, 12);
      return;
    }
    const vec4 r = d.pane();
    const float in = smooth(.9f, 1.9f, t) * smooth(6.6f, 5.7f, t), open = in * (.74f + .03f * sinf(t * 2.3f)), x = lerp(-.52f, -.06f, smooth(1.2f, 2.3f, t) * smooth(6.2f, 5.5f, t)) + .010f * sinf(t * 1.3f);
    if (in > .001f) b.st = S(vec3{.34f, .23f, .13f} * (gEnv.lamps() ? 1.f : .5f), M_PLAIN, .8f, .16f * on * night_), Kit::flatWall(b, r.x, r.y, r.z, r.w, .011f);  // the hall behind, only while the cloth is away from the pane: at rest it hangs nearer than this
    if (in > .02f) lookOut(b, r, x);
    // The cloth comes away from the pane to let the face in under it. The leaf is 10 cm back in the wall, so nobody sees that from the side.
    Kit::doorCurtain(b, r, lerp(.0105f, .047f, smooth(.4f, .9f, t) * smooth(7.4f, 6.7f, t)), d.cloth, open, .06f * in, .025f * on * night_);
    if (gEnv.lamps()) R.light(xform(b.X, {0, 1.5f, .5f}), vec3{.30f, .22f, .13f} * on, 3);
  }

  // ---- the panel ----
  void bar(float x, float y, float w, float h, float k, vec4 c) const { ink.box(x, y, w, h, h * .5f, Ink::C(0x101014, .55f)), k > .02f ? ink.box(x, y, std::max(h, w * sat(k)), h, h * .5f, c) : void(); }
  void hearBar(float x, float y, float w) const {
    const vec4 c = Ink::C(heard > .8f ? 0xe04030 : heard > .45f ? 0xe8a030 : 0x7ac080);
    ink.text(FN_CAPS, 12, x, y - 9, Ink::C(Ink::PAPER, .8f), sawHim > 0 ? "SOMEBODY IS LOOKING. WAIT" : called ? "SOMEBODY HAS CALLED" : hush > .35f ? "A CAR GOES BY: NOBODY HEARS YOU NOW" : "NOISE");
    bar(x, y, w, 9, heard, c);
    if (flash > .03f) ink.box(x - 2, y - 2, w + 4, 13, 6, Ink::C(0xffffff, .22f * flash));
  }
  void show(bool over_) {
    if (over_ || !gTown.on) return;
    if (phase == INSIDE && at >= 0 && inT > 0 && !hero.busted && !hero.dead) {
      const float w = 250, x = (ink.W - w) * .5f, y = 34;
      ink.plate(x - 16, y - 22, w + 32, alarmT > 0 || ringing > 0 ? 66.f : 42.f, .7f);
      hearBar(x, y, w);
      if (alarmT > 0 || ringing > 0) ink.text(FN_CAPS, 15, ink.W * .5f, y + 29, Ink::C(0xff6a50), ringing > 0 ? std::string("THE ALARM RINGS") : fmt("ALARM IN %d", (int)ceilf(alarmT)), 0);
      hud.take(x - 16, y - 22, w + 32, 66);
      return;
    }
    if (phase == PAWN) return showPawn();
    if (phase != CHOOSE && phase != TASK) return;
    const Place &p = all[(size_t)at];
    const Signs s = signs(p);
    const float w = 470, x = (ink.W - w) * .5f;
    static const char *const kind[] = {"A HOUSE FOR SALE", "A SHOP AFTER HOURS", "A WAREHOUSE", "A STORAGE UNIT", "A FREIGHT CAR"};
    if (phase == CHOOSE) {
      std::vector<std::string> see;
      if (p.kind == HOUSE) see.push_back(Kit::homeVacant(p.home) == 2 ? "Paint cans, plywood, no curtains. Nobody sleeps here yet." : "Papers on the step, a key box on the handle. Nobody lives here.");
      if (p.kind == SHOP) see.push_back(p.name + ". Dark, and the till stands open and empty.");
      if (p.kind == DEPOT) see.push_back("No lamp over the door, and no car in the yard.");
      if (p.kind == UNIT) see.push_back("The one without a padlock. Leaves have blown up against it.");
      if (p.kind == WAGON) see.push_back("The seal is off, and the door is not quite shut.");
      if (s.alarm) see.push_back("A red eye blinks over the door. It minds the door, not the window.");
      if (s.dog) see.push_back("A bowl, licked clean. Somebody with four legs works here.");
      if (s.ajar && ways(p) == 3) see.push_back("The small window is not quite shut.");
      if (s.keen) see.push_back("There is still a light on next door.");
      if (const Done *d = doneAt(p.door)) see.push_back(d->times > 1 ? "A better lock than last time. Again." : "A better lock than last time.");
      std::vector<std::string> l;
      for (auto &q : see)
        for (auto &k : ink.wrap(FN_BODY, 16, q, w - 44)) l.push_back(k);
      const int n = ways(p);
      const float h = 92 + l.size() * 20 + n * 34, y = ink.H - 60 - h;
      ink.plate(x, y, w, h, .9f);
      ink.text(FN_STEN, 22, ink.W * .5f, y + 24, Ink::C(Ink::CAB), kind[p.kind], 0);
      float q = y + 52;
      for (auto &k : l) ink.text(FN_BODY, 16, x + 22, q, Ink::C(Ink::PAPER), k), q += 20;
      static const char *const a[] = {"The door", "The window", "The lock"}, *b[] = {"quick, and it can be heard", "no alarm on it, and patience", "slow and quiet"};
      for (int i = 0; i < n; i++) {
        const int k = wayOf(p, i);
        if (i == pick) ink.box(x + 14, q + 2, w - 28, 30, 6, Ink::C(Ink::CAB, .22f));
        ink.text(FN_CAPS, 17, x + 28, q + 17, Ink::C(i == pick ? Ink::CAB : Ink::PAPER), a[k]), ink.text(FN_BODY, 15, x + w - 26, q + 17, Ink::C(Ink::DUST), b[k], 1);
        q += 34;
      }
      ink.text(FN_BODY, 14, ink.W * .5f, q + 14, Ink::C(Ink::DUST), "W S choose     E begin     F leave it", 0);
      return hud.take(x, y, w, h);
    }
    const float h = 168, y = ink.H - 60 - h, bx = x + 30, bw = w - 60, by = y + 62;
    ink.plate(x, y, w, h, .9f);
    static const char *const say[] = {"Hold E to lean on it. Just below where it creaks, it gives", "Hold D, gently: let go before it sings. When it sticks, let it be", "E when the needle is on the mark. There is no hurry", "E when the needle is on the mark. Quicker than a lock"};
    ink.fit(FN_BODY, 16, ink.W * .5f, y + 22, Ink::C(Ink::PAPER), say[way], w - 40, 0);
    if (way == LOCK || way == PANEL) {
      ink.box(bx, by, bw, 18, 9, Ink::C(0x101014, .6f));
      const float m = bx + bw * mark(), r = bw * width();
      ink.box(m - r, by, 2 * r, 18, 6, Ink::C(0x7ac080, rest > 0 ? .25f : .8f));
      ink.box(bx + bw * needleAt() - 2.5f, by - 7, 5, 32, 2, Ink::C(rest > 0 ? Ink::DUST : Ink::PAPER));
      for (int i = 0; i < pinsAll; i++) ink.disc(ink.W * .5f + (i - (pinsAll - 1) * .5f) * 24, by + 42, 7, Ink::C(i < pins ? Ink::CAB : 0x3a3a42), 1.5f, Ink::C(Ink::DUST, .7f));
    } else {
      const float lim = way == DOOR ? band : .62f;
      ink.box(bx, by, bw, 18, 9, Ink::C(0x101014, .6f));
      if (way == DOOR) ink.box(bx + bw * (band - .17f), by, bw * .17f, 18, 4, Ink::C(0x7ac080, .8f));
      ink.box(bx + bw * lim, by, bw * (1 - lim), 18, 6, Ink::C(0xc04030, .55f));
      ink.box(bx + bw * force - 2.5f, by - 7, 5, 32, 2, Ink::C(Ink::PAPER));
      bar(bx, by + 36, bw, 9, prog, Ink::C(Ink::CAB));
      if (way == WINDOW && rest > 0) ink.text(FN_CAPS, 14, ink.W * .5f, by + 9, Ink::C(Ink::CAB), "IT STICKS. HANDS OFF", 0);
    }
    if (way == PANEL) ink.text(FN_CAPS, 15, ink.W * .5f, y + h - 22, Ink::C(0xff6a50), fmt("ALARM IN %d", (int)ceilf(std::max(0.f, alarmT))), 0);
    else hearBar(bx, y + h - 24, bw);
    hud.take(x, y, w, h);
  }
  void showPawn() {
    const int n = (int)bag.size();
    const float w = 480, h = 118 + n * 30, x = (ink.W - w) * .5f, y = std::max(20.f, (ink.H - h) * .5f);
    ink.shade(x - 6, y - 2, w + 12, h + 12, 14, 14, Ink::C(0, .5f)), ink.box(x, y, w, h, 10, Ink::C(0xf4ead2)), ink.box(x, y, w, 38, 10, Ink::C(0x3a2a4a)), ink.box(x, y + 20, w, 18, 0, Ink::C(0x3a2a4a));
    ink.text(FN_CAPS, 18, x + 20, y + 19.5f, Ink::C(0xe8bc48), "LOST & PROFIT"), ink.text(FN_BODY, 14, x + w - 18, y + 19.5f, Ink::C(0xe8dcc0), "Pawnbroker", 1);
    ink.fit(FN_BODY, 16, x + 20, y + 58, Ink::C(0x4a3a2a), haggle, w - 40);
    long sum = 0;
    for (int i = 0; i < n; i++) {
      const Good &g = goods()[(size_t)bag[(size_t)i]];
      const long o = offer(bag[(size_t)i], 77);
      const float q = y + 90 + i * 30;
      sum += o;
      if (i == row) ink.box(x + 12, q - 14, w - 24, 28, 6, Ink::C(0xe8bc48, .5f));
      ink.fit(FN_BODY, 17, x + 22, q, Ink::C(0x24202a), g.name, w - 190), ink.text(FN_BODY, 13, x + w - 98, q, Ink::C(0x8a7a60), fmt("new $%ld", g.worth), 1), ink.text(FN_CAPS, 18, x + w - 22, q, Ink::C(0x2f7a48), fmt("$%ld", o), 1);
    }
    ink.text(FN_BODY, 15, ink.W * .5f, y + h - 18, Ink::C(0x4a3a2a), fmt("W S choose     E sell it     T all of it, $%s     F leave", commas(sum).c_str()), 0);
    hud.take(x, y, w, h);
  }
