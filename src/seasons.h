// ============================================================================
//  WHAT PEOPLE WEAR OUTSIDE, BY SEASON
//     A Look is who somebody is and what he would wear on a day like any
//     other. outside() turns that into what the weather asks for: a pure function of the look, the season and
//     the day's usual temperature, so it draws no random number of anybody
//     else's and only the clothes change with the season. The wardrobe
//     (street_life.h) keeps the result while he is about.
// ============================================================================

// How warm a day usually is in London, Ontario, kept within what its season stands for.
static float usualWarmth() {
  const float t = 8 - 13.5f * cosf(TAU * (Env::yearDay(gEnv.day) - 20) / 365.f);
  return gEnv.season == Env::WINTER ? clampf(t, -8, 2) : gEnv.season == Env::SUMMER ? 22 : clampf(t, 4, 14);
}
// Something over what he has on: 1 hoodie, 2 jacket, 3 coat, 5 puffer. What lay on the old top is gone.
static void over(Look &l, int topT) {
  l.topT = topT, l.longS = true, l.open = l.stripes = false;
  l.wear &= ~(WR_TIE | WR_PATCH | WR_POUCH | WR_BADGE);
}
static void toque(Look &l, vec3 col) {
  l.hatT = 1, l.hat = col, l.capBack = false;
  if (l.hairT == 10) l.hairT = 3;  // no crest fits under it
}
static vec3 pickOf(std::initializer_list<unsigned> c, float k) { return rgb(c.begin()[std::min((int)c.size() - 1, (int)(k * c.size()))]); }
// July: what is thick stays at home, the uniforms are the light ones.
static Look summery(Look l, const float *u, bool runs) {
  l.wear &= ~(WR_SCARF | WR_GLOVES | WR_HOOD);
  if (l.wear & WR_BRASS) {  // a doorman's jacket instead of his coat
    l.topT = 2, l.open = false;
    return l;
  }
  const bool thick = l.topT == 3 || l.topT == 5, job = l.wear & (WR_VEST | WR_APRON | WR_TIE | WR_BADGE), office = l.topT == 4;
  if (l.hatT == 1 || l.hatT == 5 || (l.hatT == 4 && u[2] < .8f)) l.hatT = 0;
  if (!l.hatT && !job && !office && u[3] < (l.fem ? .08f : .30f)) {
    l.hatT = u[3] < .05f ? 3 : 2;
    l.hat = worn(pickOf({0x33456a, 0xb8b4aa, 0x2a2c30, 0x7c1a24, 0x3d5a3f, 0x8a7a5a}, u[0]), .55f);
  }
  l.capBack = false;  // without its peak it looks like a toque
  if (!l.glasses && u[5] < .16f) l.glasses = u[5] < .10f ? 4 : 5;
  if (l.shoeT == 2 && !(l.wear & WR_VEST)) l.shoeT = 0, l.sole = rgb(0xc8c4ba), l.shoe = pickOf({0xc8c4ba, 0x6a6c70, 0x33415c, 0x2a2b30, 0x8c8478}, u[9]);
  if (office && u[10] < .30f) return l;  // some have to wear the suit

  // ---- the top: a T-shirt, a shirt or blouse, now and then something with sleeves for the evening
  if (l.wear & WR_APRON) {
    l.topT = 0, l.longS = u[10] < .3f, l.top2 = l.top;
    return l;
  }
  const bool keeps = l.topT == 0 || ((l.topT == 1 || l.topT == 2 || l.topT == 6) && !runs && u[10] < .10f);
  if (!keeps) {
    if (!(l.wear & WR_VEST) && (thick || office || u[12] < .5f))
      l.top = worn(l.fem ? pickOf({0xc8c4ba, 0x8aa0b8, 0xb86a6a, 0xc09a5a, 0x7a9a86, 0x9a86a8, 0xb0a890, 0x4a6a8a}, u[14]) : pickOf({0xc0bcb2, 0x8aa0b8, 0x4a6a8a, 0x6a7a5a, 0xa8906a, 0x8a4a42, 0x74777c, 0x33456a}, u[14]), .6f);
    l.topT = 0, l.open = l.stripes = false;
    l.longS = !runs && (office || u[11] < .16f);
    l.top2 = l.top;
    if (office && !l.fem && u[13] < .6f) l.wear |= WR_TIE;
  } else if (l.topT == 0 && l.longS && !job && u[11] > .20f) l.longS = false;
  if (l.wear & WR_VEST) l.longS = false;

  // ---- legs
  const float bare = runs ? .85f : l.wear & WR_VEST ? .15f : office || job || l.shoeT == 1 ? .04f : l.fem ? .34f : .46f;
  if (l.skirt) {
    if (u[7] < .85f) l.trim = l.skin;
  } else if (l.fem && !runs && !(l.wear & (WR_VEST | WR_BADGE | WR_SHORTS)) && u[8] < .30f)
    l.skirt = true, l.trim = l.skin, l.pants = worn(pickOf({0x33456a, 0x8a4a5a, 0xa8926a, 0x5a7a6a, 0xb0aca2, 0x2a2c34}, u[4]), .6f);
  else if (!(l.wear & WR_SHORTS) && u[6] < bare)
    l.wear |= WR_SHORTS, l.pants = worn(pickOf({0xa8946a, 0x5a6d8e, 0x3a3d44, 0x6a6f58, 0x8f8778, 0x33456a}, u[4]), .6f);
  else if (!(l.wear & WR_SHORTS) && (thick || office) && u[4] < .75f)
    l.pants = worn(pickOf({0xa8946a, 0x8f8778, 0x5a6d8e, 0x74777c, 0x47597a}, u[4] / .75f), .5f);
  return l;
}
// What hangs in the hall in London from November to March: seven of ten black, charcoal, navy or grey, then olive, brown and wine; one in twelve is bright.
static vec3 coatColour(bool fem, bool coat, float a, float b) {
  if (a < .08f) return worn(pickOf({0x6a2622, 0x24507a, 0x7a5a2c, 0x2f5a44, 0x7a7e86}, b), .7f);
  if (a < .62f) return worn(pickOf({0x17181b, 0x1c1d21, 0x1c1d21, 0x23262e, 0x2b2d33, 0x1f2a40, 0x232c40, 0x3a3d44}, b), .8f);
  if (coat) return worn(pickOf({0x7a6248, 0x4a4d55, 0x3b332c, 0x5a5e66, 0x4a2228, 0x8a8072}, b), .7f);
  return fem ? worn(pickOf({0x4a4d55, 0x3f4638, 0x4a2228, 0x857c6a, 0x5c5546, 0xa09a8c, 0x35453e, 0x6a5a48}, b), .7f) : worn(pickOf({0x4a4d55, 0x3f4638, 0x474a36, 0x5c5546, 0x5a5e66, 0x4a3a2c, 0x35453e, 0x6a5a48}, b), .7f);
}
static Look outside_(Look l, float t) {
  const bool hot = t > 16;
  if (l.part == PART_DRESSED || (l.part == PART_INDOORS && !hot)) return l;
  uint32_t h = 2166136261u;
  for (float v : {l.scale, l.bulk, l.skin.x, l.hair.x, l.top.x, l.top.z, l.pants.y, (float)l.seed, (float)l.face, (float)l.hairT}) h = (h ^ (uint32_t)(int)lroundf(v * 4000)) * 16777619u;
  Rng r(h);
  float u[24];
  for (float &v : u) v = r.f();
  const bool cold = t < 3, runs = l.part == PART_RUNS;
  if (cold) l.wear &= ~(WR_CAMERA | WR_POUCH), l.hatT = l.hatT == 3 ? 0 : l.hatT;  // nobody comes for the sights
  l.part = PART_DRESSED;  // not once more
  const auto gloves = [&](float p) {
    if (u[0] < p) l.wear |= WR_GLOVES, l.glove = pickOf({0x1c1d21, 0x1c1d21, 0x2b2d33, 0x3a2a20, 0x2a3348}, u[1]);
  };
  const auto warmHat = [&](float p) {  // toques: mostly black and grey, one in ten in a colour
    if (l.hatT == 1 || (l.hatT <= 3 && u[2] < p)) toque(l, worn(pickOf({0x1c1d21, 0x1c1d21, 0x1c1d21, 0x23262e, 0x2b2d33, 0x3a3d44, 0x5a5e66, 0x74777c, 0x2a3348, 0x1f2a40, 0x9a968a, 0x3f4638, 0x4a1a22, 0x5c5546, 0x3a2a20, 0x1c1d21, 0x4a4d55, 0x7a6236, 0x6a2028, 0x2c4a3a}, u[3]), .55f));
  };
  const auto trousers = [&] {
    if (l.wear & WR_SHORTS || l.skirt || (cold && !(l.wear & (WR_VEST | WR_APRON | WR_BADGE | WR_BRASS)) && (l.pants.y > l.pants.x * 1.2f || (dot(l.pants, vec3{.21f, .72f, .07f}) > .30f && u[18] < .96f)))) l.pants = pickOf({0x23262e, 0x2f3a4e, 0x3b4d6e, 0x2a3650, 0x4a4434, 0x343841, 0x1c1d21, 0x3b4d6e, 0x1c1d21}, u[4]);
    l.wear &= ~WR_SHORTS, l.skirt = false;
  };
  if (hot) return summery(l, u, runs);
  if (runs) {
    if (cold ? u[5] < .06f : u[5] < (t - 4) * .08f) return l;  // the hardy ones
    if (l.topT == 0) l.topT = 6, l.stripes = true, l.trim = l.top.x + l.top.y + l.top.z > .5f ? rgb(0x2a2c34) : rgb(0xb8b4aa);
    l.longS = true;
    trousers();
    if (cold) l.phones = false, warmHat(.75f), gloves(.7f);
    return l;
  }

  // ---- legs and feet
  if (l.skirt && u[6] < (cold ? .45f : .75f)) l.trim = pickOf({0x1c1a1e, 0x23262e, 0x3a2c2c}, u[7]);
  else if (l.skirt || cold || u[6] > (t - 9) * .08f) trousers();
  if (cold && (l.shoeT == 2 || u[8] < .80f)) {
    l.shoeT = 2, l.sole = rgb(0x1a1816);
    l.shoe = pickOf({0x2a1c14, 0x1c1c20, 0x1c1c20, 0x4a3626, 0x3a3d42, 0x2a201a, 0x1c1a1a, 0x6e5238}, u[9]);
  }

  if (cold && l.shoeT == 0 && dot(l.shoe, vec3{.21f, .72f, .07f}) > .35f && u[20] < .85f) l.shoe = pickOf({0x23262e, 0x3a3d44, 0x4a4d52, 0x2a3348}, u[9]);  // salt eats white ones

  // ---- the top
  const bool thin = l.topT == 0, jacket = l.topT == 1 || l.topT == 2 || l.topT == 6;
  const vec3 was = l.top;
  const float raw = sat((14 - t) * .1f);  // 0 on a mild day, 1 on a cold one
  const float k = u[10];
  enum { AS_IS, PUFFER, COAT, JACKET, HOODIE, SWEATER } on = AS_IS;
  if (cold) {
    if (l.wear & (WR_APRON | WR_VEST)) on = l.wear & WR_APRON ? HOODIE : JACKET;
    else if (l.topT == 4) on = k < .8f ? COAT : AS_IS;
    else if (thin || l.topT == 6 || (jacket && k < .75f)) on = u[11] < (l.fem ? .38f : .42f) ? PUFFER : u[11] < (l.fem ? .72f : .60f) ? COAT : JACKET;
  } else if (thin && !(l.wear & WR_APRON)) {
    on = k < .06f * raw ? PUFFER : k < .13f * raw ? COAT : k < .22f + .30f * raw ? JACKET : k < .46f + .28f * raw ? HOODIE : k < .78f + .22f * raw ? SWEATER : l.longS ? AS_IS : t > 11 ? AS_IS : SWEATER;
    if (l.wear & (WR_VEST | WR_TIE)) on = on == PUFFER || on == HOODIE ? JACKET : on;
  } else if (!cold && !(l.wear & WR_BRASS) && (l.topT == 5 || l.topT == 3) && u[16] > .15f + .30f * raw)
    on = k < .55f ? JACKET : k < .80f ? HOODIE : SWEATER;  // the warm things stay at home most days
  if (!cold && (l.hatT == 1 || l.wear & WR_SCARF) && u[17] > .15f + .40f * raw) l.hatT = l.hatT == 1 ? 0 : l.hatT, l.wear &= ~WR_SCARF;
  if (on != AS_IS && on != SWEATER) over(l, on == PUFFER ? 5 : on == COAT ? 3 : on == JACKET ? 2 : 1);
  if (on == PUFFER || on == COAT || (on == JACKET && cold))
      l.top = coatColour(l.fem, on == COAT, u[13], u[14]);
  else if (cold && (l.topT == 5 || l.topT == 3 || l.topT == 2) && !(l.wear & (WR_BRASS | WR_VEST)))
    l.top = coatColour(l.fem, l.topT == 3, u[13], u[14]);  // his own thick one
  else if (on == JACKET && u[12] < .7f)
    l.top = coatColour(l.fem, false, .3f + .7f * u[13], u[14]);
  if (on == COAT) l.skirt = l.skirt && l.fem;
  if (on == JACKET) l.open = !cold && u[13] < .5f, l.top2 = was;
  if (on == SWEATER) l.topT = 0;
  if (on == SWEATER || (thin && on == AS_IS && cold)) l.top2 = l.top;
  if (on != AS_IS || cold) l.longS = true;
  if (cold && (l.topT == 2 || l.topT == 3 || l.topT == 5) && !(l.wear & (WR_VEST | WR_BRASS)) && u[15] < (l.topT == 5 ? .5f : .38f)) {  // a hoodie under it, or the hood of a parka
    l.wear |= WR_HOOD;
    l.hood = l.topT == 2 ? was : l.top * .85f;
  } else if (cold && (l.topT == 2 || l.topT == 3) && !(l.wear & (WR_BRASS | WR_VEST)) && u[13] > .35f) {
    if (!(l.wear & WR_SCARF)) l.top2 = pickOf({0x3a3d44, 0x5a5e66, 0x5a1c26, 0x2a3348, 0x857c6a, 0x4a4d55, 0x1c1d21, 0x4c5a48, 0x7a3a34}, u[7]);
    l.wear |= WR_SCARF, l.open = false;
  }
  if (l.hatT == 5) l.hat = l.top;  // his hood is up
  else if (l.wear & WR_HOOD && u[19] < .24f) l.hatT = 5, l.hat = l.hood, l.wear &= ~WR_HOOD;  // up as well
  if (l.wear & WR_APRON) l.hatT = l.hatT == 2 ? 0 : l.hatT;
  warmHat(cold ? .74f : .30f * (14 - t) * .1f);
  if (cold) gloves(.68f);
  if (cold && l.wear & WR_SCARF) l.top2 = pickOf({0x3a3d44, 0x5a5e66, 0x5a1c26, 0x2a3348, 0x857c6a, 0x4a4d55, 0x1c1d21, 0x4c5a48, 0x7a3a34}, u[7]);
  return l;
}
// Pick the workday clothes first. The weather still gets the last word about coats.
static Look workday(Look l, float t) {
  Rng r=ownDice(l, 16471123u);
  const int part=l.part;
  const float cut=r.f(), dye=r.f();
  const bool hot=t>16;
  l.longS=!hot;
  l.open=l.stripes=l.skirt=l.capBack=false;
  l.wear=0;
  if (l.hatT<6) l.hatT=0;
  l.trim=l.skin;
  l.baggy=r.r(.97f,1.21f);
  l.pants=pickOf({0x252831,0x394255,0x313742,0x51535b,0x756f60,0x43473a},r.f());
  if (part==PART_CAMPUS) {
    l.topT=hot ? 0 : cut<.53f ? 1 : cut<.71f ? 2 : 0;
    l.top=worn(pickOf({0x492e66,0xada7a5,0x333435,0x402844,0x77777e,0xb9b8ad,0x403a56,0x395043},dye),.75f);
    l.top2=rgb(r.chance(.5f) ? 0xbdbbb2 : 0x373842);
    l.shoeT=0;
    l.shoe=pickOf({0xbab9b0,0x22242b,0x78797d,0x6a4440},r.f());
    if (!l.bag && r.chance(.72f)) l.bag=r.chance(.74f) ? 1 : 4;
    l.bagC=pickOf({0x23262a,0x454751,0x343240,0x675944},r.f());
  } else if (part==PART_OFFICE) {
    l.topT=cut<.35f ? 4 : 0;
    l.longS=true;
    l.top=l.topT==4 ? (l.pants=pickOf({0x30343d,0x252a36,0x575554},dye)) :
          pickOf({0xb4bcc6,0x9babb7,0xb6a8a8,0x9694a3,0xc2c0bb},dye);
    l.shoeT=1;
    l.shoe=rgb(r.chance(.4f) ? 0x403027 : 0x1d1c1e);
    l.trim=pickOf({0x57343c,0x434558,0x3b4541},r.f());
    if (!l.fem && cut<.72f && !l.topT) l.wear=WR_TIE;
    if (l.fem && r.chance(.31f)) l.skirt=true;
    l.baggy=1.02f;
  } else {
    const bool farm=part==PART_MARKET;
    l.topT=!hot && cut<.24f ? 2 : 0;
    l.top=pickOf({0x55413d,0x605b4e,0x484f44,0x363c47,0x694044,0x5c686f},dye);
    l.top2=rgb(0x9c9993);
    if (l.hatT==0 && cut<.65f) l.hatT=farm ? 2 : cut<.2f ? 4 : 3, l.hat=l.pants;
    if (!farm && !l.glasses && r.chance(.6f)) l.glasses=1+r.i(3);
    l.shoeT=farm ? 2 : r.i(2);
    l.shoe=pickOf({0x44342a,0x27282a,0x645242},r.f());
    l.baggy=1.27f;
  }
  if (l.bag==4) l.bagC=pickOf({0x352825,0x483932,0x252629,0x343842,0x464638,0x2f3233},r.f());
  const Look base=l;
  l=outside_(base,t);
  tailored(l);
  if (t<3) return l;
  if (part==PART_OFFICE) {
    l.wear&=~WR_SHORTS;
    l.pants=base.pants;
    l.legT=2;
    if (l.hatT<=4) l.hatT=0;
    if (!l.topT) l.longS=l.shirt=true, l.pat=cut<.52f ? 0 : cut<.80f ? 3 : 2;
  } else if (part==PART_MARKET) {
    l.wear&=~WR_SHORTS;
    l.skirt=false;
    l.pants=base.pants;
    l.legT=cut<.63f ? 1 : 4;
    l.shoeT=2, l.shoe=base.shoe;
    if (!l.topT) l.longS=l.shirt=true, l.pat=cut<.4f ? 1 : cut<.83f ? 5 : 2;
  } else if (part==PART_PARK && !l.topT) {
    l.longS=true, l.shirt=hot || cut>.66f;
    l.pat=l.shirt ? (cut<.55f ? 2 : 0) : (cut<.40f ? 12 : 8);
  } else if (part==PART_CAMPUS && !l.topT && !l.shirt) {
    l.pat=cut<.24f ? 11 : cut<.52f ? 4 : cut<.71f ? 7 : 0;
  }
  return l;
}
static Look outside(const Look &l, float t) {
  if (l.part>=PART_CAMPUS && l.part<=PART_PARK) return workday(l,t);
  Look o = outside_(l, t);
  if (l.part != PART_DRESSED) tailored(o);
  return o;
}
static Look outside(const Look &l) { return outside(l, usualWarmth()); }
// For who is dressed anew in every picture: the same all season, whatever the date.
static Look outsideAll(const Look &l) { return outside(l, gEnv.season == Env::WINTER ? -3.f : gEnv.season == Env::SUMMER ? 22.f : 9.f); }
// He who has never chosen anything gets a jacket and a toque in winter, but a haircut he paid for stays in sight. Only drawn: the save and the wire know nothing of it.
static Look wintered(Look l, bool haircut) {
  if (gEnv.season != Env::WINTER) return l;
  over(l, 2);
  l.top2 = l.top;
  if (!haircut) toque(l, l.hatT ? l.hat : rgb(0x7c1a24));
  l.wear = (l.wear & ~WR_SHORTS) | WR_GLOVES, l.glove = rgb(0x1c1d21);
  return l;
}
