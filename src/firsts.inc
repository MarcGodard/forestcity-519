// A save from before the book has no dates for these. Put them all in with one notice.
void Stamps::remember(const SaveData &d) {
  auto recall = [&](int i, bool done) {
    if (done && !has(i)) book.day[i] = -1, count++, old++;
  };
  recall(FARE, d.busCoin);
  recall(TRICK, !book.kept && d.combo > 0);
  recall(GRIND, !book.kept && !d.skated.empty());
  recall(LEAP, d.jumps);
  if (!book.fish && sports.best(Sport::FISH)) book.fish = 1, book.moreFish = true;
  recall(FISH, sports.best(Sport::FISH));
  recall(RINK, !book.kept && sports.best(Sport::SHINNY));
  recall(SLED, sports.best(Sport::SLED));
  recall(HOOPS, sports.won(Sport::HOOPS));
  recall(TENNIS, sports.won(Sport::TENNIS));
  recall(DISC, sports.won(Sport::DISC));
  recall(HAUL, d.trades[Trades::HAUL]);
  recall(BINS, d.trades[Trades::BINS]);
  recall(FIRE, d.trades[Trades::FIRE]);
  recall(PEW, d.prayed);
  recall(NEIGHBOUR, d.karma >= 25);
  for (const auto &q : stories.all_) recall(STORY, q.m.over());
  recall(TAPE, d.tapes);
  recall(CARD, d.cards);
  recall(TANK, !book.kept && (d.armour || d.army));  // the old tally only knew the armour that went down
  recall(LAP_TIME, d.oval > 0 || d.ovalWins);
  recall(ARMY, d.army);
  recall(SHIFT, d.shifts || d.shiftLast > 0);
}

// A cruiser or an officer on the span, close enough to hear the swimmer.
static bool policeAbove(vec3 p) {
  const auto above = [p](vec3 q) {
    if (q.y < p.y + 1.8f || len2(flat(q - p)) > 14 * 14) return false;
    const int k = gMap.nearest(q, nullptr, {}, false, 8);
    if (k < 0) return false;
    const Lane &l = gMap.lane[k];
    return (size_t)l.road < gTown.road.size() && gTown.road[l.road].bridge() && W.ground(p.x, p.z, q.y + 1).y > p.y + 1;
  };
  for (const Squad &u : police.u)
    if (u.on && u.law && u.car >= 0 && cars.v[u.car].gen == u.gen && above(cars.v[u.car].p)) return true;
  for (const Actor &a : police.a)
    if (a.on && !a.out && a.role != AR_THUG && above(a.p)) return true;
  return false;
}

// Count a street just once, even when a hundred blocks of it have separate lanes.
static int streetBits(char c) {
  return c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= '0' && c <= '9' ? c - '0' : 0;
}

void Stamps::streets() {
  static const auto names = [] {
    std::vector<bool> seen(gTown.str.size());
    std::vector<int> ids;
    for (const TownRoad &r : gTown.road)
      if ((r.fwd || r.back) && *gTown.text(r.name) && !seen[r.name]) seen[r.name] = true, ids.push_back(r.name);
    return ids;
  }();
  named = (int)names.size(), driven = 0;
  for (int i : names)
    if ((size_t)(i / 4) < book.streets.size() && (streetBits(book.streets[i / 4]) & (1 << (i % 4)))) driven++;
}

void Stamps::street(int i) {
  if (!*gTown.text(i)) return;
  const size_t n = i / 4;
  if (book.streets.size() <= n) book.streets.resize(n + 1, '0');
  const int bits = streetBits(book.streets[n]), add = 1 << (i % 4);
  if (!(bits & add)) driven++, book.streets[n] = "0123456789abcdef"[bits | add];
}

// The same approach and phase as Police::rules. Once a quarter second is enough.
void Stamps::road(const Vehicle &c, float dt) {
  float s;
  const int k = gMap.nearest(c.p, &s, c.fwd(), false, 5);
  int red = -1;
  if (k >= 0) {
    const Lane &l = gMap.lane[k];
    if ((size_t)l.road < gTown.road.size() && len2(flat(c.v)) > 1) street(gTown.road[l.road].name);
    if (len2(flat(c.v)) < .25f && l.len - s < 24 && l.n1 >= 0 && gMap.node[l.n1].signal && !inBox(l) && gMap.lamp(l, gTime) == SG_RED)
      red = l.n1;
  }
  if (red < 0 || red != signal) stopped = 0;
  signal = red;
  if (red >= 0) {
    book.lights += dt;
    stopped += dt;
    if (stopped >= 10) earn(RED);
  }
}

void Stamps::step(float dt) {
  if (hero.dead || hero.busted) {
    night = signal = -1;
    return;
  }
  const vec3 p = hero.p;
  const float metres = len(flat(hero.v)) * dt;
  const Vehicle *c = hero.riding() && hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
  book.highest = std::max(book.highest, p.y + 246.4f);  // London pack's zero above sea level
  static_assert(VK_N <= 64 && ST_LIVE + 60 <= 96);
  const int st = snd.station;
  if ((snd.pocket || (c && c->s().cls != VC_BICYCLE)) && st > ST_OFF && st != ST_TAPE && st < 96) book.dial[st] += dt;
  if (c) {
    book.driving[c->kind] += dt;
    if (c->kind == VK_TANK) earn(TANK);
    if (c->s().cls == VC_BICYCLE && (book.cycled += metres) >= 1000) earn(PEDAL);
  } else if (hero.mode == PM_RIDE) {
    if (riding.on) book.bus += metres;
    if (gRail.on == Rails::COACH) earn(TRAIN);
    if (gRail.on == Rails::ROOF) earn(FREIGHT);
  } else if (hero.mode == PM_SWIM) {
    if ((book.swum += metres) >= 50) earn(SWIM);
    if (Waters::jets() && len2(flat(p - vec3{Waters::JET_X, 0, Waters::JET_Z})) < 22 * 22) earn(JETS);
  } else if (hero.mode == PM_FOOT) {
    if (gEnv.hour >= 6 && gEnv.hour < 12 && len2(flat(p - vec3{-112, 0, 148})) < 38 * 38) earn(MARKET);
    if (Waters::onDam({p.x, p.z}) && fabsf(p.y - Waters::CREST) < 2) earn(DAM);
  }

  // The stop is a metre further back on wheels. The camera can get there long before him.
  if (!has(EDGE) && (hero.mode == PM_FOOT || hero.mode == PM_BOARD || (c && !flies(c->kind))) &&
      gTown.outside(p) >= EdgeAt::END - (c ? 4.2f : 3.2f)) earn(EDGE);

  sample += dt;
  if (sample < .25f) return;
  dt = sample, sample = 0;
  if (c && !flies(c->kind)) road(*c, dt);
  else signal = -1;
  if (c && flies(c->kind) && p.y - gTown.land(p.x, p.z) >= 100) earn(FLIGHT);
  if (hero.mode == PM_SWIM && !has(BELOW) && policeAbove(p)) earn(BELOW);
  if (gEnv.rose && Env::seasonOf(gEnv.day) == Env::WINTER) earn(ROSE);
  if (gEnv.white > .5f && gEnv.rain > .04f && !gEnv.rose) earn(SNOW);
  if (R.night.aurora > .1f && gEnv.cloud < .7f && (gEnv.hour < 6 || gEnv.hour >= 20)) earn(LIGHTS);

  // Awake at midnight through six, with no jump of the clock for bed, work or a story. Among others it goes on while he is in a menu.
  const double now = gEnv.day * 24. + gEnv.hour;
  if (now < clock || now - clock > (gEnv.live ? .5 : .02)) night = -1;
  else if (clock < gEnv.day * 24.) night = gEnv.day;
  if (night == gEnv.day && gEnv.hour >= 6) book.nights++, earn(DAWN), night = -1;
  clock = now;
}
