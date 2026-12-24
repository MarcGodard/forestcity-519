// ============================================================================
//  WHAT PEOPLE WEAR OUTSIDE, BY SEASON
//     A Look is who somebody is and what he wears in summer. outside() puts on
//     what the weather asks for: a pure function of the look, the season and
//     the day's usual temperature, so it draws no random number of anybody
//     else's and only the clothes change with the season. The wardrobe
//     (street_life.h) keeps the result while he is about.
// ============================================================================

// How warm a day usually is in London, Ontario, kept within what its season stands for.
static float usualWarmth() {
  const float t = 8 - 13.5f * cosf(TAU * (Env::yearDay(gEnv.day) - 20) / 365.f);
  return gEnv.season == Env::WINTER ? clampf(t, -8, 2) : gEnv.season == Env::SUMMER ? 22 : clampf(t, 4, 14);
}
static Look outside(Look l, float t) {
  if (t > 16 || l.part == PART_INDOORS) return l;
  uint32_t h = 2166136261u;
  for (float v : {l.scale, l.bulk, l.skin.x, l.hair.x, l.top.x, l.top.z, l.pants.y, (float)l.seed, (float)l.face, (float)l.hairT}) h = (h ^ (uint32_t)(int)lroundf(v * 4000)) * 16777619u;
  Rng r(h);
  float u[16];
  for (float &v : u) v = r.f();
  const auto pick = [](std::initializer_list<unsigned> c, float k) { return rgb(c.begin()[std::min((int)c.size() - 1, (int)(k * c.size()))]); };
  const bool cold = t < 3, gang = l.part == PART_GANG, runs = l.part == PART_RUNS;
  l.part = PART_INDOORS;  // dressed: not once more
  const auto gloves = [&](float p) {
    if (u[0] < p) l.wear |= WR_GLOVES, l.glove = pick({0x1c1d21, 0x3a2a20, 0x4a4d55, 0x6a2028, 0x2a3348}, u[1]);
  };
  const auto toque = [&](float p) {
    if (l.hatT > 3 || l.hatT == 1 || u[2] > p) return;
    l.hatT = 1, l.capBack = false;
    l.hat = pick({0x23262e, 0x7c1a24, 0x33456a, 0x5a5e66, 0xb8b4aa, 0x3d5a3f, 0x8a4a24, 0x1c1d21, 0x9a7a3a, 0x5a3a5a}, u[3]);
    if (l.hairT == 10) l.hairT = 3;
  };
  const auto trousers = [&] {
    if (l.wear & WR_SHORTS || l.skirt) l.pants = pick({0x23262e, 0x2f3a4e, 0x3b4d6e, 0x4a4434, 0x343841, 0x1c1d21}, u[4]);
    l.wear &= ~WR_SHORTS, l.skirt = false;
  };
  if (l.wear & WR_BELT) {  // police and guards wear what they are given
    l.longS = true;
    if (cold) gloves(.8f);
    return l;
  }
  if (runs) {
    if (cold ? u[5] < .06f : u[5] < (t - 4) * .08f) return l;  // the hardy ones
    if (l.topT == 0) l.topT = 6, l.stripes = true, l.trim = l.top.x + l.top.y + l.top.z > .5f ? rgb(0x2a2c34) : rgb(0xb8b4aa);
    l.longS = true;
    trousers();
    if (cold) l.phones = false, toque(.75f), gloves(.7f);
    return l;
  }

  // ---- legs and feet
  if (l.skirt && u[6] < (cold ? .45f : .75f)) l.trim = pick({0x1c1a1e, 0x23262e, 0x3a2c2c}, u[7]);
  else if (l.skirt || cold || u[6] > (t - 9) * .08f) trousers();
  if (cold && l.shoeT != 2 && u[8] < .72f) {
    l.shoeT = 2, l.sole = rgb(0x1a1816);
    l.shoe = pick({0x2a1c14, 0x1c1c20, 0x6a4a2a, 0x4a4d52, 0x3a2a20, 0x8a6a44}, u[9]);
  }

  // ---- the top
  const bool thin = l.topT == 0, jacket = l.topT == 1 || l.topT == 2 || l.topT == 6;
  const vec3 was = l.top;
  const float k = u[10];
  enum { AS_IS, PUFFER, COAT, JACKET, HOODIE, SWEATER } on = AS_IS;
  if (cold) {
    if (l.wear & (WR_APRON | WR_VEST)) on = l.wear & WR_APRON ? HOODIE : JACKET;
    else if (gang) on = thin ? JACKET : AS_IS;
    else if (l.topT == 4) on = k < .8f ? COAT : AS_IS;
    else if (thin || l.topT == 6 || (jacket && k < .75f)) on = u[11] < (l.fem ? .38f : .42f) ? PUFFER : u[11] < (l.fem ? .72f : .60f) ? COAT : JACKET;
  } else if (thin && !(l.wear & WR_APRON)) {
    const float c = (14 - t) * .1f;  // 0 on a mild day, 1 on a raw one
    on = k < .22f * c ? PUFFER : k < .36f * c ? COAT : k < .26f + .34f * c ? JACKET : k < .50f + .32f * c ? HOODIE : k < .78f + .22f * c ? SWEATER : l.longS ? AS_IS : t > 11 ? AS_IS : SWEATER;
    if (l.wear & (WR_VEST | WR_TIE)) on = on == PUFFER || on == HOODIE ? JACKET : on;
  }
  if (on != AS_IS && on != SWEATER) l.stripes = false, l.wear &= ~(WR_TIE | WR_PATCH | WR_POUCH | WR_BADGE);
  if (on == PUFFER || on == COAT || (on == JACKET && cold))
    if (!gang && u[12] > .22f)
      l.top = worn(on == PUFFER && u[13] < .28f ? pick({0xa83226, 0x2f6a9a, 0xb07a24, 0x5a3a7a, 0x2f6a4a}, u[14]) : pick({0x23262e, 0x3a3d44, 0x2a3348, 0x5c5546, 0x3f4638, 0x4c2a2e, 0x1c1d21, 0x4a5868, 0x6a5a48, 0x857c6a}, u[14]), .6f);
  if (on == PUFFER) l.topT = 5, l.open = false;
  if (on == COAT) l.topT = 3, l.open = false, l.skirt = l.skirt && l.fem;
  if (on == JACKET) {
    l.topT = 2, l.open = !cold && u[13] < .5f;
    l.top2 = was;
  }
  if (on == HOODIE) l.topT = 1;
  if (on == SWEATER || (thin && on == AS_IS && cold)) l.top2 = l.top;
  if (on != AS_IS || cold) l.longS = true;
  if (cold && (l.topT == 2 || l.topT == 3 || l.topT == 5) && !(l.wear & (WR_VEST | WR_BRASS)) && u[15] < (l.topT == 5 ? .5f : .38f)) {  // a hoodie under it, or the hood of a parka
    l.wear |= WR_HOOD;
    l.hood = l.topT == 2 && !gang ? was : l.top * .85f;
  } else if (cold && (l.topT == 2 || l.topT == 3) && !(l.wear & (WR_BRASS | WR_VEST)) && u[13] > .35f) {
    if (!(l.wear & WR_SCARF)) l.top2 = pick({0x9c3040, 0xb0a890, 0x34507a, 0x6a6f3a, 0x8a5a86, 0xb07a24, 0x3a3d44}, u[7]);
    l.wear |= WR_SCARF, l.open = false;
  }
  if (l.hatT == 5) l.hat = l.top;  // his hood is up
  if (l.wear & WR_APRON) l.hatT = l.hatT == 2 ? 0 : l.hatT;
  toque(cold ? .74f : .30f * (14 - t) * .1f);
  if (cold) gloves(.68f);
  return l;
}
static Look outside(const Look &l) { return outside(l, usualWarmth()); }
// He who has never chosen anything gets a jacket and a toque in winter. Only drawn: the save and the wire know nothing of it.
static Look wintered(Look l) {
  if (gEnv.season != Env::WINTER) return l;
  l.topT = 2, l.longS = true, l.open = l.stripes = false;
  l.top2 = l.top;
  if (l.hatT != 1) l.hat = l.hatT ? l.hat : rgb(0x7c1a24), l.hatT = 1, l.capBack = false;
  l.wear = (l.wear & ~WR_SHORTS) | WR_GLOVES, l.glove = rgb(0x1c1d21);
  return l;
}
