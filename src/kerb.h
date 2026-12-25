// ============================================================================
//  CARS AT THE KERB of a city pack
//     Along a street there is room for them where its lanes, as they are painted,
//     leave two metres free. How many stand there goes by the hour. What else
//     needs the kerb (hydrants, drives, stops, corners) is asked when somebody
//     first comes near, as only then is the land there loaded.
// ============================================================================
inline void Traffic::kerbSpots() {
  std::vector<bool> buses(gTown.road.size());
  for (auto &w : transit.way)
    for (int i : w.item)
      if (i >= 0 && i / 2 < (int)buses.size()) buses[i / 2] = true;
  for (size_t id = 0; id < gTown.road.size(); id++) {
    const TownRoad &r = gTown.road[id];
    if (!r.line || r.rank < 2) continue;
    const Kit::Way w(r.p);
    const bool shops = r.core() || r.rank < 5;
    if (w.len_ < 30) continue;
    Rng q((uint32_t)id * 7919 + 4711);
    if (r.rank == 5 && buses[id]) continue;  // it would not get by
    for (int side = 0; side < 2; side++) {
      const float sg = side ? -1.f : 1.f;
      const bool on = !r.back || !side;  // he stands the way he came
      // the last fifteen metres before a stop line are for those who queue, the first ten past a crossing for those who come out of it
      const float a = gMap.node[r.n0].rx + (on ? 17 : 23), b = w.len_ - gMap.node[r.n1].rx - (on ? 23 : 17);
      for (float s = a + q.r(0, 3); s < b; s += q.r(6.3f, 7.2f)) {
        // in clumps: before some doors everybody stops, before others nobody
        const float busy = .5f + .5f * sinf(s * .045f + (float)(id % 97) + side * 2.1f);
        if (!q.chance(r.core() ? .62f + .3f * busy : r.rank < 5 ? .10f + .45f * busy : .08f + .42f * busy * busy) || !kerbParks(r, side, s) || !kerbParks(r, side, std::max(0.f, s - 7)) || !kerbParks(r, side, s + 7)) continue;
        // where the others have to go round him over the other lane: one here and there, and none where they queue, or nobody gets by him any more
        if (::kerbRoom(r, side, s) <= 2.25f && (s < a + 25 || s > b - 25 || !q.chance(.3f))) continue;
        vec3 d, c = w.at(s, &d);
        Spot o;
        o.kind = anyCar(q, whereIs(c));
        const vec3 h = VEH[o.kind].half, n = vec3{-d.z, 0, d.x} * sg;
        if (h.x > 2.95f || h.z > 1.12f) continue;
        o.p = flat(c) + n * (r.hw - h.z - q.r(.16f, .38f));
        o.p.y = gTown.lift(o.p);
        o.yaw = atan2f(on ? d.z : -d.z, on ? d.x : -d.x) + q.r(-.022f, .022f);
        o.locked = q.chance(.75f);
        o.kerb = shops ? 1 : 2;
        o.lot = (uint8_t)(1 + q.i(255));
        spot.push_back(o);
      }
    }
  }
}
static float kerbFull(int kind, float h, int day, vec3 p) {  // of those who might stand there, how many do. Nobody may from three to five in winter
  static const float shop[24] = {.42f, .30f, .16f, .05f, .05f, .07f, .14f, .30f, .55f, .78f, .90f, .97f, 1, .97f, .94f, .92f, .92f, .95f, .97f, .95f, .90f, .82f, .70f, .55f};
  static const float home[24] = {.92f, .92f, .92f, .90f, .90f, .90f, .88f, .78f, .62f, .55f, .53f, .53f, .55f, .55f, .55f, .58f, .64f, .72f, .80f, .86f, .90f, .92f, .93f, .93f};
  const float bins = kind == 2 && h > 4 && h < 17 && Rounds::due(p, day) ? .4f : 1;  // on the morning of collection the truck has to get to the kerb
  return bins * byClock(kind == 1 ? shop : home, h) * (kind == 2 && h > 2.8f && h < 5.2f && (day % 365 < 119 || day % 365 > 304) ? .06f : 1);
}
// What stands against parking here, 0: nothing. 1 a hydrant, 2 a stop, 3 no kerb near, 4 a drive or not all of it on the road.
static int kerbHeld(vec3 &p, float yaw, vec3 h) {
  const vec3 f = yawDir(yaw), n{-f.z, 0, f.x};
  const float half = h.x;
  float to = 0, off = 9;  // where the kerb really is: the asphalt is wider here and narrower there than the road is said to be
  for (float s : {1.f, -1.f})
    for (float o = .5f; o < std::min(off, 3.6f); o += .1f)
      if (!Town::low(gTown.at(p.x + n.x * o * s, p.z + n.z * o * s))) {
        to = s, off = o;
        break;
      }
  if (!to) return 3;
  if (off - h.z - .27f < -.2f) return 3;  // the road is narrower than it is said to be: a bus would not get by
  p += n * (to * (off - h.z - .27f));
  to *= h.z + .27f + .4f;
  const vec2 q{p.x, p.z};
  for (int b = gTown.iz(q.y - 8); b <= gTown.iz(q.y + 8); b++)
    for (int a = gTown.ix(q.x - 8); a <= gTown.ix(q.x + 8); a++)
      for (auto &x : gTown.get(a, b).fixed)
        if (x.kind == TownTile::FX_HYDRANT)
          if (const vec2 w = x.p - q; fabsf(w.x * f.x + w.y * f.z) < half + 3 && fabsf(w.x * n.x + w.y * n.z) < 6) return 1;
  for (auto &t : townStops())  // the bus pulls in from behind
    if (const vec3 w = flat(t.p - p); len(w) < 30 && fabsf(dot(w, n)) < 7) {
      const float along = dot(w, t.d.x * f.x + t.d.z * f.z < 0 ? -f : f);
      if (along > -10 - half && along < 20 + half) return 2;
    }
  for (auto &t : gCross.strip)
    if (len(flat(t.p - p)) < 14 + half) return 4;
  // all of it on asphalt, and behind the kerb no drive
  for (float e = -half - .9f; e <= half + .95f; e += .6f) {
    const vec2 c{q.x + f.x * e, q.y + f.z * e};
    if (gTown.at(c.x, c.y) != TC_ROAD || Town::low(gTown.at(c.x + n.x * to, c.y + n.z * to))) return 4;
  }
  return 0;
}
