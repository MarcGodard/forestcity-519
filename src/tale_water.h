// HIGH WATER: old photographs, the flood of April 1937, and a tin that was only to be kept until the water went down. The people are made up.
// What is said as fact and where it stands written: llm-wiki/tales/high-water.md. Plan and lines there too; this file is right when they differ.
namespace tale {
namespace water {
enum { BENCH, IRIS, JO, STAN, PEGGY, LOU, BESIDE };  // BENCH and BESIDE: Iris and Jo again, by the river in the evening once all is over
static Look iris() {
  Look l = folk(73, true, .97f, 3, 0xb9aa82, 0x3c3f4a);
  return l.hairT = 9, l.hair = rgb(0xe6e4de), l.hatT = 3, l.hat = rgb(0x3a4a5c), l.glasses = 1, l.scale = .92f, l.bag = 4, l.top2 = l.trim = rgb(0xd8d2c2), l.town = 40, l;
}
static Look jo() {
  Look l = folk(29, true, .4f, 0, 0x37474f, 0x2e3440);
  return l.longS = true, l.hairT = 11, l.glasses = 1, l.wear = WR_APRON, l.town = 118, l;
}
static Look joOut() {
  Look l = jo();
  return l.wear = 0, l.topT = 2, l.top = rgb(0x4a5a48), l;
}
static Look stan() {
  Look l = folk(64, false, .95f, 2, 0x7a2430, 0x4a4a44);
  return l.hatT = 2, l.hat = rgb(0x7a2430), l.town = 77, l;
}
static Look peggy() {
  Look l = folk(87, true, 1, 3, 0x35589a, 0x55504c);
  return l.hairT = 13, l.hair = rgb(0xf0eee8), l.scale = .9f, l.top2 = l.trim = rgb(0xe4dccb), l.town = 201, l;
}
static Look lou() {
  Look l = folk(52, false, .9f, 2, 0x4c4236, 0x34302c);
  return l.hatT = 4, l.hat = rgb(0x3c3228), l.town = 163, l;
}
static const Spot WALL = at(-732, -486, 20), DAM = at(5496.9f, -6380, 270), TIN = at(-4725.1f, 3096.9f), JOS = kerb(-188, -1236);

// The photographs, as cards.h draws: brown and cream, the street or the river as he saw it.
static const char *BRIDGE = "D;b dccca4 0 0 100 48;b b8a47c 0 38 100 10;p c8b48a 0 48 100 48 100 68 0 68;p a08c64 30 68 70 68 55 44 45 44;l 4a3a24 6 62 14 26 2.6;l 4a3a24 14 26 30 12 2.6;l 4a3a24 30 12 42 34 1.8;l 4a3a24 94 62 86 26 2.6;"
                            "l 4a3a24 86 26 70 12 2.6;l 4a3a24 70 12 58 34 1.8;l 4a3a24 30 12 70 12 2;l 4a3a24 36 23 64 23 1.4;l 4a3a24 20 20 22 58 1.4;l 4a3a24 30 12 32 53 1.4;l 4a3a24 80 20 78 58 1.4;l 4a3a24 70 12 68 53 1.4;l 5a482e 6 56 44 43 1.4;l 5a482e 94 56 56 43 1.4";
static const char *STREETCAR = "D;b dccca4 0 0 100 48;b b8a47c 0 12 24 38;b a8946c 24 18 18 32;b b49e74 80 8 20 42;b a08c64 42 14 38 34;b 7a6848 4 18 5 7;b 7a6848 14 18 5 7;b 7a6848 28 23 4 6;b 7a6848 35 23 4 6;b 7a6848 88 14 5 7;b c8b48a 0 48 100 20;"
                               "l 8a7650 0 57 100 55 .9;l 8a7650 0 61 100 59 .9;l 5a482e 0 12 100 9 .6;l 4a3a24 44 27 54 11 .9;b 5a482e 20 27 44 24;b e8dcb8 23 31 5 8;b e8dcb8 31 31 5 8;b e8dcb8 39 31 5 8;b e8dcb8 47 31 5 8;b e8dcb8 56 31 6 10;b 8a7650 20 42 44 2;d 3a2c1a 29 52 3;"
                               "d 3a2c1a 55 52 3;p 8f7b55 81 54 84 54 66 68 58 68;b 3a2c1a 81 12 2 42;d f0e6c8 82 11 2.6";
static const char *COAT = "D;b dccca4 0 0 100 44;p a8946c 0 30 100 24 100 46 0 46;b 9a865e 0 42 100 8;b c8b48a 0 50 100 18;l 6a583a 0 42 100 42 1.4;d d8c29a 40 20 4.4;b 3a2c1a 35 14 10 3;p 3a2c1a 33 26 47 26 50 56 30 56;l 3a2c1a 45 29 64 24 3.4;d d8c29a 66 23.4 1.8;l 3a2c1a 36 56 36 65 3;l 3a2c1a 44 56 44 65 3";
static const char *IRONS = "Blackfriars Bridge, 1937. He stood on the west side and looked straight through it.";
static const char *TRAM = "Dundas Street, about noon. On the back: Still asking for her. Taken after the flood of April 1937. The last streetcars here ran in November 1940.";
static const char *GOODCOAT = "Fanshawe Dam, low sun, in his good coat.";

// He stands where the photographer stood and looks where he looked. The mark stays until he is on it, only then the bar tells how far he still has to turn.
static Step frame(Spot s, const char *go_, const char *look) {
  return until([=](Run &r, float dt) {
    float yaw;
    const vec3 p = s.at(&yaw);
    const float d = len(flat(p - hero.p)), off = dot(norm(flat(hero.look) + vec3{1e-5f, 0, 0}), yawDir(yaw));
    if (r.t <= dt) r.keep();  // T goes back to here
    if (d < 45) shopping.restT = std::max(shopping.restT, .05f);
    if (d > 2.5f || !r.afoot()) {
      if (d < 12 && !r.afoot()) gDash.hint("Get out for that", .2f);
      return r.still = 0, missions.goal(p, go_, 1.5f), false;
    }
    missions.goal(p, look, 1.5f);
    gDash.hint("This is the spot. Turn until you see what is in the picture", .2f);
    gDash.meter = sat((off + .2f) / 1.12f), gDash.meterName = "LOOK WHERE HE LOOKED";
    r.still = off > .92f ? r.still + dt : 0;
    if (r.still < 1) return false;
    snd.play(SX_CHECKPOINT, .5f);
    return true;
  }, go_);
}
static Step seek(const char *task, std::vector<Line> l) {  // talk, with where to find them
  Step s = talk(std::move(l));
  return s.task = task, s;
}
static Step stroll(std::vector<Spot> way) {
  return follow(IRIS, std::move(way), "Walk with Iris").also([](Run &r, float dt) {
    if (r.still > 10 && r.still - dt <= 10) r.say(IRIS, "It will be here tomorrow, dear. So will I, I expect.");
  });
}
// Lets the time pass until the sun stands right. Under a sky he has set himself it is always clear enough.
static bool noon(vec3 s, const Weather::Sky &k) { return s.z > 0 && s.y > .1f && fabsf(s.x) < .16f * s.z && k.cloud < .6f && k.fall < .05f; }
static bool late(vec3 s, const Weather::Sky &k) { return s.x < 0 && s.y > .03f && s.y < .17f && k.cloud < .6f && k.fall < .05f; }
static Step light(bool (*good)(vec3, const Weather::Sky &), const char *task) {
  return until([=](Run &r, float dt) {
    shopping.restT = std::max(shopping.restT, .05f);
    const bool set = skyOption() || gear.on(Gear::ROSE);
    int n = r.waits;
    int fair = 0;  // it has to last twenty minutes, or it is gone when he looks up
    if ((r.waitT -= dt) <= 0 || fabsf(gEnv.hour - r.seekT) > .1f)  // once a second and after a wait, it looks through days
      for (r.waitT = 1, r.seekT = gEnv.hour, n = 0; n < 8 * 1440; n += 5) {
        const float h = gEnv.hour + n / 60.f;
        const int day = gEnv.day + (int)(h / 24);
        const bool is = good(gEnv.sunAt(day, fmodf(h, 24)), set ? Weather::Sky() : Weather::spell(day, fmodf(h, 24)));
        fair = is ? fair + 1 : 0;
        if (is && !n) break;
        if (fair == 5) {
          n -= 20;
          break;
        }
      }
    r.waits = n;
    if (!n || n >= 8 * 1440) return true;
    const int day = (int)(gEnv.hour * 60 + n) / 1440;
    if (r.afoot() && hero.heat <= 0 && r.ask("wait until " + Env::clock(fmodf(gEnv.hour + n / 60.f, 24)) + (day > 1 ? fmt(", %d days on, when the sun is out", day) : day ? " tomorrow, when the sun is out" : "")))
      places.dip([n] { clockOn(n + 1); });
    return false;
  }, task);
}
// Half a minute without a step. The goose is one of wildlife.h, and means it.
static bool posing(Run &r, float dt) {
  const vec3 p = r.land(DAM);
  const float d = len(flat(p - hero.p));
  if (!r.afoot()) gDash.hint("Get out for that", .2f);
  if (d > 2.4f || !r.afoot()) return r.still = 0, missions.goal(p, "Stand on his mark", 1), false;
  missions.noGoal("Do not move your feet");
  if (len(flat(hero.v)) > .15f) {
    if (r.still > 2) {
      if (++r.snaps >= 3) return wild.air = 0, r.m.set("blurred", 1), snd.play(SX_SHUTTER), true;
      r.say(JO, r.snaps > 1 ? "You moved again. Once more, then I take what I get." : "You moved. From the top.");
    }
    r.still = 0, wild.air = 0;
  }
  const float was = r.still;
  r.still += dt;
  const auto at_ = [&](float t) { return was < t && r.still >= t; };
  Wildlife::Goose &g = wild.g[0];
  if (r.still > 6) wild.air = 5, wild.honk = 9, g.up = 0;  // in the air as far as the others know: the cars on the dam would scare it off
  if (at_(6) && !(wild.flock == 1 && len(flat(g.p - hero.p)) < 12)) {
    wild.flock = 1, wild.spot = 0, wild.stroll = 60;
    g = Wildlife::Goose();
    g.p = onLand(hero.p + vec3{-4.4f, .5f, -3.6f}), g.low = g.p.y, g.st = Wildlife::GROUND, g.t = 9, g.tgt = wild.home = g.p;
    g.yaw = atan2f(hero.p.z - g.p.z, hero.p.x - g.p.x);
    noiseAt(SX_GOOSE, g.p, .9f, 1);
  }
  if (at_(8)) r.say(JO, "There is a goose coming. Don't look.");
  if (at_(13)) g.nipped = false, noiseAt(SX_HISS, g.p, .8f, 1);
  if (r.still > 13) g.st = Wildlife::CHARGE, g.t = 2;
  if (at_(19)) r.say(JO, "It is quite close now.");
  gDash.meter = sat(r.still / 30), gDash.meterName = "HOLD STILL";
  if (r.still < 30) return false;
  wild.air = 0;
  snd.play(SX_SHUTTER);
  return true;
}
static bool evening(const Memory &m) { return m.over() && gEnv.hour >= 17 && gEnv.hour < 20 && gEnv.rain < .18f; }
static Cond byRiver() { return {evening}; }
static void sit(Run &r) {
  const vec3 p = r.land(WALL);
  if (!evening(r.m) || hero.mode != PM_FOOT || !near2(p, hero.p, 3.2f, 3)) return;
  if (r.m.get("sat") == gEnv.day || !r.ask("stay with them for a while")) return;
  r.m.set("sat", gEnv.day);
  static const char *S[] = {"Nobody says much. The river does the talking.", "Jo has brought tea. Iris has brought a map, in case.", "A heron stands on the other side and pretends not to know you."};
  places.dip([w = S[gEnv.day % 3]] {
    gEnv.pass(20), hero.hp = 1;
    gDash.say(Env::clock(gEnv.hour), w, Stories::COL, 4);
  });
  karma.add(1, "Stayed by the river");
}

// The tin in the roots until he has it, and Jo's camera out at the dam.
static void things(Run *r, const Memory &, MB &b, const Snap &, const View &v) {
  if (!r) return;
  if (!strcmp(r->ch.key, "hill")) {
    bool there = false;
    for (size_t i = std::max(0, r->at); i < r->ch.step.size(); i++) there |= r->ch.step[i].kind == Step::TAKE;
    const vec3 p = TIN.at();
    if (!there || len(p - v.eye) > 80 || !Driver::loaded(p)) return;
    b.X = mAt(onLand(p), .6f);
    b.st = ::S(0x2f5a46, M_METAL, .55f), b.box({0, .055f, 0}, {.15f, .06f, .105f});
    b.st = ::S(0xa8874a, M_METAL, .45f), b.box({0, .118f, 0}, {.156f, .012f, .111f});
    b.st = ::S(0xcfc4a4, M_PLAIN, .9f), b.box({0, .131f, 0}, {.09f, .002f, .045f});
    b.st = ::S(0x77726a, M_PLAIN, .95f), b.box({.06f, .16f, -.02f}, {.10f, .03f, .09f});
  } else if (!strcmp(r->ch.key, "still")) {
    const vec3 p{5497.1f, 0, -6374.4f};
    if (len(flat(p - v.eye)) > 90 || !Driver::loaded(p + vec3{0, gTown.lift(p.x, p.z), 0})) return;
    b.X = mAt(onLand(p + vec3{0, gTown.lift(p.x, p.z) + 1, 0}));
    b.st = ::S(0x8a6238, M_WOOD, .6f);
    for (int k = 0; k < 3; k++) {
      const vec3 d = yawDir(k * TAU / 3 + PI / 2);
      b.cyl(d * .42f, vec3{0, 1.12f, 0} + d * .05f, .014f, .018f, 8);
    }
    b.box({0, 1.27f, .06f}, {.12f, .12f, .03f});
    b.box({0, 1.27f, -.14f}, {.09f, .09f, .02f});
    b.st = ::S(0x1c1a1a, M_CLOTH, .9f), b.box({0, 1.27f, -.04f}, {.08f, .08f, .10f}), b.box({0, 1.36f, .12f}, {.15f, .05f, .10f});
    b.st = ::S(0xb08d4a, M_METAL, .3f), b.cyl({0, 1.27f, -.16f}, {0, 1.27f, -.22f}, .035f, .035f, 16);
  }
}

static const Story TALE = {
    "water", "HIGH WATER", "Old photographs, a river, and a tin to be kept until the water went down. The people are made up. The water was not.",
    {
        {"IRIS", iris, WALL, When().if_(byRiver()), {{"Stay a while, dear. It is only a river tonight."}}},
        {"IRIS", iris, kerb(-877, -560), When().hours(9, 20).if_(!byRiver()), {{"Mind the puddle. It has been there since I moved in."}, {"Another one is on its way, dear. He took a lot of pictures.", after("stand")}, {"Jo comes by on Thursdays now. She brings her own tea.", over()}}},
        {"JO", jo, kerb(-188, -1236), When().hours(10, 18).if_(!byRiver()), {{"If it is torn, I can mend it. If it is digital, I can't."}, {"The plates are drying. Don't breathe near the door.", after("glass")}, {"She hangs over my bench now. The wedding one.", over()}}},
        {"STAN", stan, at(-784, -50, 45), When().hours(11, 18), {{"Best seat in the city, and I'm not even sitting."}, {"I asked my brother. It was iron. He says I said stone.", after("three")}}},
        {"PEGGY", peggy, kerb(40, -460), When().hours(11, 17), {{"Lovely day. I've seen worse Mondays."}, {"You found her people. Good. Somebody should.", over()}}},
        {"LOU", lou, kerb(-94, 97), When().hours(9, 17), {{"Need something? I know a fellow."}, {"1952, the dam? Then who held it back? Don't tell me.", after("three")}}},
        {"JO", joOut, at(-732.8f, -484.2f, 10), When().if_(byRiver()), {}},
    },
    {},
    {
        {"stand", "STAND WHERE HE STOOD", IRIS, nullptr, When().hours(9, 19),
         {
             talk({{IRIS, "You have young eyes. Mine have read too many street names."},
                   {IRIS, "My father took this in 1937. I know what is in it. I want to know where his feet were."},
                   {YOU, "Why his feet?"},
                   {IRIS, "He put something away once, dear, and he only ever told me in pictures."}}),
             frame(at(-673, -609, 10), "Stand where he stood: the west end of Blackfriars Bridge", "Look straight through the bridge, to the other side").photo(BRIDGE, IRONS),
             say({{YOU, "On the back it says: From here I could see which side would get wet."}}),
             choose("Look round. Which side lies lower?", {{"This one, the west side, behind the dyke", "side", 1}, {"The downtown side, across the bridge", "side", 2}}).photo(BRIDGE, "On the back: From here I could see which side would get wet."),
             say({{IRIS, "Look again, dear. On which side do you climb a wall to see the river?", is("side", 2)}, {IRIS, "This one. Yes. There was a dyke then, too. In April of 1937 the river came over the top of it.", is("side")}}),
             talk({{IRIS, "The west side. Ours. Streets and streets of it."},
                   {IRIS, "He was nineteen. Milk in the morning, and that night a boat."},
                   {IRIS, "So that is where he began. There are more of them. I'll ring you."}}),
         },
         {{100, 1, "Found where he stood"}}, "Both feet found"},
        {"noon", "THE SHADOW ON DUNDAS", IRIS, "Iris here, with the photographs. The next one has a shadow in it. Come by before noon, if you can.", When().days(1).hours(9, 14).dry(),
         {
             talk({{IRIS, "Dundas Street, and a streetcar. The shadow of a lamp post runs straight at him."},
                   {YOU, "Then the sun was behind the post."},
                   {IRIS, "And it was the middle of the day. Take the picture along. You won't find a streetcar there now, dear, only the place."},
                   {IRIS, "Stand where he stood, and then tell me what year he took it."},
                   {IRIS, "Two things I know. He asked after the water, so it is after April of 1937."},
                   {IRIS, "And Dundas had the last streetcars. A snowstorm finished them in November of 1940."}}),
             frame(at(392.2f, -179.3f, 100), "Stand where he stood: Dundas, a few steps east of Wellington", "Look across Dundas, past the lamp post").photo(STREETCAR, TRAM),
             light(noon, "Wait for noon, when the shadows point at you as in the picture").photo(STREETCAR, TRAM),
             choose("What year did he take this picture?", {{"1935", "year", 2}, {"1939", "year", 1}, {"1946", "year", 3}}).photo(STREETCAR, TRAM),
             say({{IRIS, "Before the water? He had nobody to ask for yet, dear. Once more.", is("year", 2)}, {IRIS, "The streetcars were long gone by then, dear. Once more.", is("year", 3)}}),
             choose("What year did he take this picture?", {{"1935", nullptr, 0, !is("year", 2)}, {"1939", nullptr, 0}, {"1946", nullptr, 0, !is("year", 3)}}).if_(!is("year")).photo(STREETCAR, TRAM),
             say({{IRIS, "Thirty-nine! You would have liked the map room.", is("year")}, {IRIS, "Thirty-nine it is. After the water, before the snow.", !is("year")}, {IRIS, "Two years, and he was still asking. Asking for whom?"}}),
         },
         {{220, 1, "Read an old picture", -1, 0, 0, is("year")}, {150, 1, "Read an old picture", -1, 0, 0, !is("year")}}, "Somebody he never found"},
        {"three", "THREE WHO REMEMBER", IRIS, "It's Iris. I have found three people who know her name. It is three names. Come and see me.", When().days(1).hours(11, 16).dry(),
         {
             talk({{IRIS, "Somebody gave him something to keep, the night of the water. Three people say they know who."},
                   {IRIS, "They can't stand each other. Hear all three, and then tell me whom you believe."},
                   {IRIS, "One thing to go by. The dam at Fanshawe was finished in 1952. It was built because of all that."}}),
             seek("Hear Stan, by the ball park off Wilson Avenue", {{STAN, "Carter. Mrs. Carter. I stood on Blackfriars and watched, up on those big stone arches."},
                   {YOU, "You were there?"},
                   {STAN, "Well, not me. My brother. He'd tell it better. He'd tell it longer."}}),
             seek("Hear Lou, on the square at the market", {{LOU, "Foyle, with an F. My father knew a fellow."},
                   {LOU, "It would have been a lot worse, too, but the dam at Fanshawe held it back."}}),
             seek("Hear Peggy, on Clarence Street by Victoria Park", {{PEGGY, "I was five. It was a Monday. My shoes went down the stairs without me."},
                   {PEGGY, "He came to Mrs. Doyle's window, upstairs, in a boat with no paint on it."},
                   {PEGGY, "She gave him a tin before she gave him her hand."}}),
             choose("Iris is on the phone. Whose name is it?", {{"Mrs. Carter, says Stan", "name", 1}, {"Mrs. Foyle, says Lou", "name", 2}, {"Mrs. Doyle, says Peggy", "name", 3}}),
             say({{IRIS, "On stone arches, was he? You have stood on that bridge, dear. It is iron. Well, we'll see.", is("name", 1)},
                  {IRIS, "Held back by a dam, fifteen years early. That's a good dam. Well, we'll see.", is("name", 2)},
                  {IRIS, "Peggy. Yes. The others have told it so often that it's theirs now.", is("name", 3)}}),
         },
         {{270, 2, "Heard three people out", -1, 0, 0, is("name", 3)}, {150, 2, "Heard three people out", -1, 0, 0, !is("name", 3)}}, "A boat with no paint"},
        {"glass", "GLASS", IRIS, "Iris. I have a box that must not be dropped, and I am seventy-nine. Come by, would you?", When().days(1).hours(10, 16),
         {
             talk({{IRIS, "Twelve glass plates. His negatives. Nobody has looked at them since he died."},
                   {IRIS, "Jo on Piccadilly Street can print them. Now they only have to cross Richmond Street."},
                   {IRIS, "On foot, by bus, on a sled, I don't mind. Softly."}}),
             take(kerb(-877, -553), BOX, "the box of glass", "Take the box of glass"),
             give(JO, "the glass", "Bring the glass to Jo on Piccadilly Street, all twelve").smooth("GLASS", "cracked"),
             talk({{JO, "Put it down. No. There. Softly."},
                   {JO, "Twelve. People usually bring me eleven and a story.", !is("cracked")},
                   {JO, "Eleven, and a story. Go on. I like the stories.", is("cracked")},
                   {JO, "Wilson Avenue? My gran had a room there, till the water. She was a Doyle. They didn't say much."},
                   {JO, "One of these he took out at the dam. Give me a few days."}}),
         },
         {{200, 1, "Carried it softly", -1, 0, 0, !is("cracked")}, {120, 1, "Carried it", -1, 0, 0, is("cracked")}}, "Mind the step"},
        {"row", "THE WAY HE ROWED", IRIS, "It's Iris. I am going to walk along the river this evening, and I would like an arm. The wall, near the bridge.", When().days(1).hours(17, 20).dry(),
         {
             talk({{IRIS, "Give me your arm. It's not for me, it's so you don't run."}}),
             stroll({at(-742, -462), at(-748, -440)}),
             say({{IRIS, "He rowed here. Not on the river. Here, where the gardens are."}}),
             stroll({at(-748, -417), at(-744, -385)}),
             say({{IRIS, "He said the quiet was the odd thing. No motors. Just people saying thank you, out of windows."}}),
             stroll({at(-742, -345), at(-738, -315)}),
             say({{IRIS, "Five people died along this river. One was a London man, swept out of a rescue boat."}, {IRIS, "He never told me that. I had to find it in the paper."}}),
             stroll({at(-733, -285), at(-729, -260)}),
             say({{IRIS, "They wrote down how many houses. Eleven hundred. They never wrote down the pianos."}}),
             stroll({at(-714, -210), at(-702, -173)}),
             talk({{IRIS, "I grew up behind this dyke. I thought all rivers had one."}, {IRIS, "One thing, and the boat is waiting. What do you take?"}}),
             choose("One thing, and the boat is waiting", {{"The pictures", "one", 1}, {"The cat", "one", 2}, {"Dry socks", "one", 3}}),
             talk({{IRIS, "So would I. That's the trouble with this family.", is("one", 1)}, {IRIS, "Good. The cat would not have taken you.", is("one", 2)}, {IRIS, "Ha! The only sensible answer I ever got.", is("one", 3)}, {IRIS, "Off you go. I'll stand here a little."}}),
         },
         {{0, 4, "Walked slowly"}}, "Slowly is also a way to get there", WALL},
        {"still", "HOLD STILL", JO, "Jo, with the plates. One is at Fanshawe Dam and I need somebody in his shoes. I'm out here until the light goes.", When().days(1).hours(10, 16).dry(),
         {
             talk({{JO, "That's him, on the new dam, in his good coat. He's pointing at something."},
                   {JO, "Nobody dresses up to point at a duck. I want the same light and the same place."},
                   {JO, "The shutter is open half a minute. Don't be interesting."}}),
             light(late, "The sun has to be low, as in the picture").photo(COAT, GOODCOAT),
             go(DAM, "Stand on his mark", 2).onFoot().photo(COAT, GOODCOAT),
             until(posing),
             say({{JO, "Got it. You can breathe. The goose never moved either. Professional.", !is("blurred")}, {JO, "You look like weather. It'll do.", is("blurred")}}),
             talk({{JO, "On the back it says: Not here. Where the water never comes. Chestnut Hill."}, {JO, "Never heard of it. Ask your map lady."}}),
         },
         {{200, 1, "Stood still for once"}}, "One goose, slightly blurred", at(5497, -6372, 270)},
        {"hill", "CHESTNUT HILL", IRIS, "Chestnut Hill! Jo told me. I kept that map for thirty-five years. Come and see me, quick.", When().days(1).hours(9, 17),
         {
             talk({{IRIS, "Chestnut Hill. Thirty-five years, and nobody ever asked for that one."},
                   {IRIS, "The city pumped its water up there, and then the hill was called after that."},
                   {IRIS, "So which hill, dear?"}}),
             choose("Which one was Chestnut Hill?", {{"The hill at the university", "hill", 2}, {"The old gravel pit in Byron", "hill", 3}, {"Reservoir Hill", "hill", 1}}),
             say({{IRIS, "High and dry, but nobody pumped anything up there. Once more.", is("hill", 2)}, {IRIS, "A pit, dear? That is a hill the wrong way up. Once more.", is("hill", 3)}}),
             choose("Which one was Chestnut Hill?", {{"The hill at the university", nullptr, 0, !is("hill", 2)}, {"The old gravel pit in Byron", nullptr, 0, !is("hill", 3)}, {"Reservoir Hill", nullptr, 0}}).if_(!is("hill")),
             say({{IRIS, "Reservoir Hill, on Springbank Drive. Go on. My knees stay here."}}),
             go(kerb(-4780, 2944), "Go to the foot of Reservoir Hill, on Springbank Drive", 12),
             find(TIN, 200, NOTHING, "Up the path in the middle of the wood, where it bends. In the roots").if_(!is("cracked")).help("Straight up from Springbank Drive, not to the left"),
             find(TIN, 200, NOTHING, "Up on the hill, where a path bends. The rest of the plate is missing").if_(is("cracked")).help("Three paths bend up here. Try the one in the middle"),
             take(TIN, NOTHING, "the tin", "Take the tin"),
             choose("On the lid: MRS. M. DOYLE. KEEP DRY.", {{"Open it", "open", 1}, {"It is not mine to open", "open", 0}}),
             say({{YOU, "A wedding picture. Eleven dollars. A key, for a door that floated away.", is("open")},
                  {YOU, "Iris? I have it. I looked.", is("open")},
                  {IRIS, "Of course you looked. Is it dry?", is("open")},
                  {YOU, "Iris? I have it. There is a name on it. Doyle.", !is("open")},
                  {IRIS, "And you left the lid on. You have more manners than I have.", !is("open")},
                  {IRIS, "Doyle! Peggy will be unbearable.", !is("name", 3)}}),
         },
         {{250, 2, "Found what he hid"}}, "All these years, and dry"},
        {"doyle", "TILL THE WATER GOES DOWN", IRIS, "Iris. The tin is on my table and I can't sleep for it. Come by, and bring your good memory.", When().days(1).hours(11, 17),
         {
             talk({{IRIS, "He was to keep it till the water went down. That was all she said."}, {IRIS, "I know where every street in this town is, and I don't know where she went."}, {IRIS, "Somebody told you, dear. You have been carrying it about. Who gets the tin?"}}),
             choose("Who gets the tin?", {{"Peggy, who saw it", "who", 2}, {"The library", "who", 3}, {"Jo", "who", 1}}),
             say({{IRIS, "They would number it and be very kind to it. Think. Who said that name, and didn't notice?", is("who", 3)}}),
             choose("Who gets the tin?", {{"Peggy, who saw it", "who", 2}, {"Jo", "who", 4}}).if_(is("who", 3)),
             give(PEGGY, "the tin", "Bring the tin to Peggy, by Victoria Park").if_(is("who", 2)),
             talk({{PEGGY, "Me? No, no. I only lost shoes."}, {PEGGY, "Give it to somebody who lost her. She had family. One of them mends things, I heard."}}).if_(is("who", 2)),
             until([](Run &r, float) {  // Iris takes a cab: she can only be put down where he does not see it
               const vec3 p = JOS.at();
               missions.goal(p, "Bring the tin to Jo on Piccadilly Street");
               return len(flat(p - hero.p)) < 100;
             }),
             put(IRIS, kerb(-184.8f, -1238)),
             give(JO, "the tin", "Bring the tin to Jo on Piccadilly Street"),
             talk({{YOU, "This was Mrs. Doyle's. He was to keep it till the water went down."},
                   {JO, "That's my gran's hand."},
                   {JO, "You looked. It's all right. I'd have looked. Is that her? She had hair!", is("open")},
                   {JO, "You carried it here and never looked. Stay. You'll look now.", !is("open")},
                   {JO, "She always said a boy had gone off with it. A nice boy, she said. With a boat."}}),
             talk({{IRIS, "You said you would take the pictures. He took hers.", is("one", 1)},
                   {IRIS, "No cat in it, then? Well. You can't have everything.", is("one", 2)},
                   {IRIS, "And dry, after all that. You two would have got on.", is("one", 3)},
                   {JO, "Somebody should tell her he didn't. I go Sundays. I'll tell her Sunday."}}),
         },
         {{600, 8, "Brought it home", -1, 0, 0, is("who", 1)}, {400, 8, "Brought it home", -1, 0, 0, !is("who", 1)}}, "The water went down"},
    },
    sit, {}, things};
static Add add(TALE);
}  // namespace water
}  // namespace tale
