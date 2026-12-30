// ============================================================================
//  11. STREET LIFE
//     The crowd: who is about at this hour, where they are going, what they
//     stop for, and what they make of the player. Pigeons and dogs. Traffic and
//     the police follow at the end.
// ============================================================================

// ---- what people say ---------------------------------------------------------
// One table for each situation. Life::speak picks a line nobody nearby is using and that has not been heard lately.
struct Lines {
  const char *const *v;
  int n;
  const char *const *here = nullptr;  // in a city pack, see street_talk.inc
  int nHere = 0;
  const char *const *GRUFF = nullptr, *const *PLAIN = nullptr, *const *KIND = nullptr;  // to him, by his karma
  int nGRUFF = 0, nPLAIN = 0, nKIND = 0;
  bool felt(const char *s) const {  // kept for one of those moods
    for (int i = 0; i < nGRUFF; i++)
      if (!strcmp(GRUFF[i], s)) return true;
    for (int i = 0; i < nKIND; i++)
      if (!strcmp(KIND[i], s)) return true;
    return false;
  }
};
#define SAY(name, ...)                                 \
  static const char *const name##_v[] = {__VA_ARGS__}; \
  static Lines name{name##_v, (int)(sizeof name##_v / sizeof *name##_v)};

// the player on wheels
SAY(L_NEAR, "Watch it!", "Yo!", "Hey, I'm walkin' here!", "Whoa!", "Slow down!", "Sidewalk's for walkin'!", "You crazy?!", "Easy, hotshot!",
    "Where's the fire, kid?", "My knees can't take this.", "You got brakes on that thing?", "Learn to steer!", "I almost dropped my knish!", "Nice. Real nice.",
    "Your mother know you do this?")
SAY(L_BUMP, "Ow! What the--", "Are you KIDDING me?", "My coffee!", "Unbelievable!", "I'm calling the cops!", "Every. Single. Day.", "That was my good hip!",
    "You're paying for this suit!", "I just had this cleaned!", "Only in New York.", "I'll sue! My cousin's a lawyer!", "What am I, a speed bump?")
SAY(L_GASP, "Ohhh!", "Ooh, that hurt.", "You good?", "He's okay!", "Oof!", "Walk it off!", "Shake it off, kid!", "I felt that from here.",
    "That's gonna leave a mark.", "Put some ice on it!", "Somebody get him a bagel.", "And THAT is why I take the bus.")
SAY(L_CHEER, "YOOO!", "Did you see that?!", "That was crazy!", "Aw, sick!", "Get it!", "Do it again!", "Off the hook!", "Somebody film this kid!",
    "How is that even possible?", "Ten outta ten!", "My man!", "That's what I'm talkin' about!", "Bananas! Absolutely bananas!", "Kid's got rubber bones!",
    "Ma, you gotta see this!", "I'd pay to see that!", "Physics just quit!")
SAY(L_STUNT, "Did that thing just FLY?!", "He jumped it! He JUMPED it!", "Is this a movie?", "Where's the camera crew?", "Whoa-ho-ho!",
    "I gotta get my eyes checked.", "They do that every day here?", "Who gave him a license?!", "That's comin' outta the deposit!", "Look, up in the sky!")
SAY(L_WATCH, "This kid's pretty good.", "I used to skate. Then I got knees.", "Show us something!", "Do a kickflip!", "Is this gonna be on TV?",
    "My nephew does that. Not that good.", "Go big or go home!", "Keep it movin', kid!", "Five bucks says he falls.", "Ten says he doesn't.")
// cars and crashes
SAY(L_DODGE, "WHOA!", "Are you out of your MIND?!", "It's a SIDEWALK!", "Watch where you're goin'!", "Hey! HEY!", "You drive like my mother-in-law!",
    "The road's over THERE!", "Sweet mercy!", "Who taught you to drive?!", "I got a family!", "That's it, I'm movin' to Jersey!", "You nearly took my hat off!")
SAY(L_HORN, "Yeah, yeah, I hear ya!", "Honk at THIS!", "Lean on it, why don't ya!", "Hold your horses!", "I'm walkin' here!", "What, you got a baby in there?",
    "Go around!", "Relax, pal!")
SAY(L_CRASH, "Ooh, that's gonna cost him.", "Somebody call 911!", "Everybody okay?", "Did you see that?!", "And that's why I take the subway.",
    "There goes his insurance.", "That'll buff right out.", "He came outta nowhere!", "I saw the whole thing!", "Is that a hubcap?",
    "Alternate side parking, huh?", "Wait'll the wife hears about this.", "That was a nice car, too.")
SAY(L_LOOK, "What happened here?", "Give 'em some room, people!", "Anybody a doctor?", "I'm getting a picture of this.",
    "Nothin' to see here. Move over, I can't see.", "Oh, this is gonna be on the news.", "Is he breathing? He's breathing.", "Somebody get the guy some water!")
SAY(L_ROAD, "Come on, come on...", "Longest light in the city.", "Walk. Don't walk. Make up your mind.", "I could've been there by now.",
    "After you. No, after you.", "This light hates me.", "Is this thing even working?")
// guns, fists and trouble
SAY(L_GUN, "GUN!", "RUN!", "He's got a gun!", "Get down! GET DOWN!", "Oh no, oh no, oh no--", "Somebody call the cops!", "Not today! NOT TODAY!",
    "Get inside! Go!", "Move! Move! Move!", "I am NOT dying on a Tuesday!")
SAY(L_BOOM, "WHAT WAS THAT?!", "It's gonna blow!", "Everybody back!", "RUN! RUN!", "Holy smokes!", "My ears!", "Get away from the car!")
SAY(L_FIGHT, "Fight! Fight!", "Hey, break it up!", "Hit him with the left!", "Fuhgeddaboudit!", "I got five on the little guy!", "Take it to the Garden!",
    "Somebody do something! Not me.", "Ooooh, he felt that!", "Leave him alone!", "What is this, a hockey game?")
SAY(L_ANGRY, "You wanna go? Let's GO!", "Big mistake, pal!", "Oh, now you done it!", "You picked the wrong guy!", "I boxed Golden Gloves, ya bum!",
    "C'mere! C'MERE!", "Nobody touches the hat!", "That all you got?!", "I grew up on Flatbush Avenue!", "Put 'em up!")
SAY(L_HURT, "Ow! What's your problem?!", "Oh, COME on!", "Why?!", "What'd I ever do to you?", "Somebody help!", "Take the wallet! Take it!",
    "You're nuts! NUTS!", "Leave me alone!", "I have a dentist appointment!", "Not the face!")
SAY(L_RISE, "Ooh, my back...", "Did anybody get the plate?", "I'm alright. I'm alright.", "What hit me?", "I'm gonna feel that tomorrow.", "Where's my shoe?",
    "I need to sit down.", "That's it. I'm movin' to Florida.", "Is this heaven? No... it's Midtown.", "Ow. Ow. Ow. Ow.")
SAY(L_JACKED, "HEY! THAT'S MY CAR!", "Get outta my car!", "Stop! THIEF!", "I still got payments on that!", "My sandwich is in there!",
    "You won't get far, it's outta gas!", "That's my BROTHER'S car!", "Bring that back! BRING IT BACK!", "I just had it washed!")
SAY(L_JACKBIKE, "HEY! THAT'S MY BIKE!", "Get offa my bike!", "Stop! THIEF!", "My lunch is on that!", "I only just got that!",
    "It pulls to the left! Serves you right!", "That's my BROTHER'S bike!", "Bring that back! BRING IT BACK!", "I locked it! I ALWAYS lock it!")
SAY(L_JACKBUS, "HEY! That's a city BUS!", "There's people on there!", "You need exact change, pal!", "You can't steal the CROSSTOWN!", "Fine! YOU drive it!",
    "I got a schedule to keep!", "Bring that back! BRING IT BACK!")
SAY(L_JACKTRUCK, "HEY! THAT'S MY TRUCK!", "I got deliveries in there!", "The boss is gonna KILL me!", "Stop! THIEF!", "There's a piano in there!",
    "Bring that back! BRING IT BACK!")
SAY(L_JACKAMBU, "HEY! That's an AMBULANCE!", "Somebody's waiting for that!", "Are you SICK?! No? Then get OUT!", "Bring that back! BRING IT BACK!")
SAY(L_JACKCOP, "That's a POLICE car, genius!", "You are in SO much trouble!", "Officer needs assistance! And a ride!",
    "Bring back that car! My lunch is in it!", "Stop! That's city property!")
SAY(L_YANK, "Outta the car! OUT!", "Gimme my car back!", "Got ya, ya punk!", "This is MY seat!")
SAY(L_COPS, "Hello, 911? You're not gonna believe this.", "Yeah, police? Send everybody.", "Officer! OFFICER!", "Yes, I'll hold. I'll HOLD?!",
    "I need the cops, corner of right here!", "He's wearing... clothes. Regular clothes!", "Yes ma'am, I can describe him.",
    "They're putting me on hold again!")
SAY(L_AIMED, "Okay! Okay! Easy!", "Take it, take whatever you want!", "I got forty bucks and a MetroCard!",
    "Don't shoot! I'm a baseball fan, I've suffered enough!", "Be cool, man. Be cool.", "Hands are up! See? Up!")
SAY(L_FLEE, "AAAH!", "Help!", "Outta my way!", "Go, go, go!", "Taxi! TAXI!", "He's nuts!", "I'm too young! I'm fifty-three!", "Somebody stop him!", "Mommyyy!")
// daily life
SAY(L_PHONE, "I'm on the corner. No, the OTHER corner.", "Can you hear me now? ...Now?", "Buy low! Low! LOW!", "You're breaking up. No, the phone!",
    "I'm five minutes away. (I'm not.)", "Tell him I'm in a meeting.", "Ma. Ma. MA. I ate.", "So I says to him, I says...",
    "What do you mean the deal fell through?", "I got nights and weekends free!", "Who is this? No, who is THIS?", "Yeah, I'm in the city. It's loud.",
    "He sent it by fax. By FAX!", "No, you hang up.", "I paid three hundred for this phone.")
SAY(L_CHAT, "So he says to me, he says...", "Get outta here!", "No! He did NOT.", "Two bedrooms, eighteen hundred. Can you believe it?",
    "I'm tellin' ya, best slice in the city.", "You gotta see this show.", "She moved to HOBOKEN.", "That's what I said!",
    "It's not the heat, it's the humidity.", "Next year's their year. I can feel it.", "Rent-controlled! Since 1974!",
    "And then the pigeon took the WHOLE sandwich.", "I don't cook. I have menus.", "The seven train? Don't get me started.", "You call that a bagel?",
    "He's an actor. So, a waiter.")
SAY(L_TOURIST, "Excuse me, is this the Empire State?", "Everything is so TALL!", "Honey, get the billboard in!", "Which way is Times Square?",
    "Are we in Brooklyn?", "Say cheese!", "It smells... historic.", "Is that a real cowboy?", "The guidebook said nothing about this.",
    "Eleven dollars for a SANDWICH?", "Do we tip him?", "I think that man is famous.", "Look! Steam! From the street!", "One more picture. Just one more.")
SAY(L_BIZ, "Outta the way, I'm late.", "Move it, people!", "Sell. SELL!", "I need it yesterday.", "Lunch is for interns.", "Synergy. Remember that word.",
    "I bill by the minute, pal.", "The market's down again...")
SAY(L_WALK, "Smells like pretzels.", "Pigeons. Rats with wings.", "Where'd I park?", "Love this town.", "Eight million people and I step in gum.",
    "Is that a cloud? I don't trust it.", "Coffee first. Then the world.", "They're digging up the street AGAIN?", "I walked thirty blocks today. Thirty!",
    "Every shoe store has a going-out-of-business sale. For ten years.", "Best city in the world. Worst parking.", "Home team lost again.")
SAY(L_VEND, "Hot dogs! Get 'em while they're hot!", "Mustard, onions, the works!", "Pretzels here! Pretzels!", "Three dollars, my friend!",
    "Cold soda! Ice cold!", "Hey boss, you hungry?", "Best dog in the city! Ask anybody!", "Who's next? You? You!", "No sauerkraut? Who raised you?")
SAY(L_BUY, "One with everything.", "Extra mustard, chief.", "That's a hot dog.", "Three dollars? It was one-fifty!", "Mmm. Worth it.",
    "Hold the onions, I got a date.", "Keep the change.")
SAY(L_HAIL, "TAXI!", "Yo, taxi!", "Hey! Over here!", "He was empty! He was EMPTY!", "Midtown! I'm going to Midtown!", "Come on, light's on!",
    "Fifteen minutes. Fifteen!")
SAY(L_PAPER, "Huh. Page Six is all lies.", "They blew it in the ninth.", "Says here it might rain.", "Seven letters... 'nuisance'...", "Rents are up. Shocker.",
    "Horoscope says stay home.")
SAY(L_PIC, "Say cheese!", "Smile! You're in New York!", "A little to the left!", "This is going in the album.", "Did you blink? You blinked.",
    "Twenty-four exposures, make it count.")
SAY(L_JOG, "On your left!", "Pace... is... good...", "Six more miles!", "Coming through!", "Why do I do this?")
SAY(L_DOG, "Good boy!", "He doesn't bite. Much.", "Come on, do your business.", "Leave the pigeon alone, Rocky.", "Heel! HEEL! ...Close enough.",
    "He's a rescue. So am I.")
SAY(L_RAIN, "Five bucks for this umbrella. Five!", "There goes my hair.", "Told ya it was gonna rain.", "Every cab's taken. Of course.",
    "I just HAD these shoes shined!", "Nice weather for ducks.")
SAY(L_NIGHT, "City that never sleeps. I'm tryin' to.", "You know a place that's open?", "One more, then home.", "I love this town at night.",
    "Which way's the after-party?", "Hold the last train!")
SAY(L_PARK, "You forget you're in the city.", "Smell that? Trees!", "Watch out for the horses.", "Leaves are turning.", "I'd live here if they let me.",
    "Did that squirrel just wink at me?")
SAY(L_BRIDGE, "Don't look down.", "What a view, huh?", "Halfway! I think.", "You can see Jersey from here. Sorry.", "It's windy up here!",
    "Get the skyline behind us!")
SAY(L_JERSEY, "We got parking here, y'know.", "That's the best view of the city. From HERE.", "City people...", "Right on red, buddy!",
    "Tomatoes are comin' in nice.", "Nobody pumps their own gas.", "Turnpike's a mess.")
SAY(L_DANCE, "Drop it!", "That's my JOINT!", "Turn it up!", "Ayyyy!", "Uh! Uh!", "Rock with it!", "Who brought the tape? RESPECT.")
SAY(L_STARE, "Can I help you?", "You want somethin'?", "Do I know you?", "What are you lookin' at?", "Personal space, pal.", "Nice shoes.",
    "I don't have any change.")
SAY(L_THANKS, "Thanks, bub.", "Watch your step.", "'Scuse me.", "Pardon.", "Comin' through.")
SAY(L_SPLASH, "He went IN!", "In the HUDSON?! Oh, buddy, no.", "Man overboard!", "You're gonna need shots for that.", "Hope he can swim!")
#undef SAY
#include "street_talk.inc"
// ---- where people walk -------------------------------------------------------
// Straight stretches of pavement, crosswalks, park paths, the bridge's walkways and the plaza, joined at nodes. Every link exists twice, once for each
// direction. Built once from the map; what stands in the way is seen by the walkers themselves.
struct WalkNet {
  enum Kind { SIDE, CROSS, PATH, DRIVE, PLAZA, DECK, PIER, TOWN };  // DRIVE: the park loop, shared with joggers. DECK: the bridge
  struct Link {
    int a = 0, b = 0, rev = 0;
    vec3 p, d;
    float len = 0, lo = -1, hi = 1;
    int nd = -1;
    uint8_t kind = SIDE, ph = 0, trail = 1;  // Town::Path kind, 3 for the Parkway
  };  // lo..hi: room to either side, right positive. nd, ph: the signal and the traffic a crosswalk waits for, nd -1 without one
  struct Node {
    vec3 p;
    std::vector<int> out;
  };
  std::vector<Node> node;
  std::vector<Link> link;
  static constexpr float CELL = 40;
  int CX = 100, CZ = 66;
  std::vector<std::vector<int>> cell;
  struct Corner {
    int n;
    const Poly *pad;
    int id;
  };
  std::vector<Corner> corner;
  std::deque<Poly> own;

  static vec3 side(vec3 d) { return {-d.z, 0, d.x}; }  // right hand of a heading
  int add(vec3 p) {
    node.push_back({p, {}});
    return (int)node.size() - 1;
  }
  int join(int a, int b, int kind, float lo, float hi) {
    vec3 e = node[b].p - node[a].p;
    float L = len(e);
    if (a == b || L < .1f) return -1;
    int i = (int)link.size();
    Link l;
    l.a = a;
    l.b = b;
    l.rev = i + 1;
    l.p = node[a].p;
    l.d = e / L;
    l.len = L;
    l.lo = lo;
    l.hi = hi;
    l.kind = kind;
    link.push_back(l);
    l.a = b;
    l.b = a;
    l.rev = i;
    l.p = node[b].p;
    l.d = l.d * -1.f;
    l.lo = -hi;
    l.hi = -lo;
    link.push_back(l);
    node[a].out.push_back(i);
    node[b].out.push_back(i + 1);
    return i;
  }
  // Puts a node on a link at the point nearest q, or returns the end that is close by.
  int split(int i, vec3 q, float margin = 2.5f, int through = -1) {
    Link A = link[i];
    float s = clampf(dot(q - A.p, A.d), 0, A.len);
    if (s < margin && (through < 0 || s <= A.len * .5f)) return A.a;
    if (A.len - s < margin) return A.b;
    const vec3 p = A.p + A.d * s;
    int m = through >= 0 && len(q - p) < .08f ? through : add(p), r = A.rev, n = (int)link.size();
    Link f = A, g = link[r];
    link[i].b = m;
    link[i].len = s;
    link[r].b = m;
    link[r].len = A.len - s;
    f.a = m;
    f.p = node[m].p;
    f.len = A.len - s;
    f.rev = r;
    g.a = m;
    g.p = node[m].p;
    g.len = s;
    g.rev = i;
    link.push_back(f);
    link.push_back(g);
    link[i].rev = n + 1;
    link[r].rev = n;
    node[m].out.push_back(n);
    node[m].out.push_back(n + 1);
    return m;
  }
  int nearest(vec3 p, float maxD, int skip = 0) const {  // brute force, for building; skip: bit per kind
    int b = -1;
    float bd = maxD;
    for (size_t i = 0; i < link.size(); i++) {
      const Link &l = link[i];
      if (skip >> l.kind & 1) continue;
      float s = clampf(dot(p - l.p, l.d), 0, l.len), d = len(p - l.p - l.d * s);
      if (d < bd) {
        bd = d;
        b = (int)i;
      }
    }
    return b;
  }
  void tie(int n, float maxD, int kind, int skip) {
    int l = nearest(node[n].p, maxD, skip | 1 << CROSS);
    if (l < 0) return;
    int m = split(l, node[n].p);
    if (m != n) join(n, m, kind, -1, 1);
  }
  std::vector<int> strip(std::vector<vec3> p, int kind, float lo, float hi, bool closed = false) {
    std::vector<int> o;
    for (vec3 q : p) o.push_back(add(q));
    for (size_t i = 0; i + 1 < o.size(); i++) join(o[i], o[i + 1], kind, lo, hi);
    if (closed) join(o.back(), o[0], kind, lo, hi);
    return o;
  }
  // A loop of pavement inside a kerb outline.
  void loop(const Poly &pad, float in, float walk, float y, int id, int kind, const std::function<bool(vec3, vec3)> &skip = nullptr) {
    Poly q = insetPoly(pad, [&](vec2) { return in; });
    if (q.size() < 3) return;
    float sg = polyArea(q) > 0 ? 1.f : -1.f;
    own.push_back(pad);
    std::vector<int> n;
    for (vec2 c : q) {
      n.push_back(add({c.x, y, c.y}));
      corner.push_back({n.back(), &own.back(), id});
    }
    for (size_t i = 0; i < n.size(); i++) {
      int a = n[i], b = n[(i + 1) % n.size()];
      vec3 e = node[b].p - node[a].p;
      if (len(e) < .5f || (skip && skip(node[a].p, node[b].p))) continue;
      vec3 r = side(norm(e));
      vec2 inw = vec2{-e.z, e.x} * sg;
      bool in_ = r.x * inw.x + r.z * inw.y > 0;
      float k = in - .75f, w = walk - in - .45f;
      join(a, b, kind, in_ ? -k : -w, in_ ? w : k);
    }
  }
  static bool inside(const Poly &p, float x, float z) {
    float s = polyArea(p) > 0 ? 1.f : -1.f;
    for (size_t i = 0; i < p.size(); i++) {
      vec2 a = p[i], b = p[(i + 1) % p.size()];
      if (((b.x - a.x) * (z - a.y) - (b.y - a.y) * (x - a.x)) * s < 0) return false;
    }
    return true;
  }
  // Crosswalks: from every corner straight ahead to the nearest corner on the far side of the road.
  void crossings() {
    const vec3 D[4] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}};
    std::vector<std::vector<int>> grid(CX * CZ);
    for (size_t i = 0; i < corner.size(); i++) grid[cellOf(node[corner[i].n].p)].push_back((int)i);
    for (size_t i = 0; i < corner.size(); i++)
      for (int k = 0; k < 4; k++) {
        vec3 c = node[corner[i].n].p;
        if (inside(*corner[i].pad, c.x + D[k].x * 4, c.z + D[k].z * 4)) continue;
        int best = -1;
        float bd = 36;
        int g = cellOf(c);
        for (int dz = -1; dz <= 1; dz++)
          for (int dx = -1; dx <= 1; dx++) {
            int h = g + dz * CX + dx;
            if (h < 0 || h >= CX * CZ) continue;
            for (int j : grid[h])
              if (corner[j].id != corner[i].id) {
                vec3 e = node[corner[j].n].p - c;
                float a = dot(e, D[k]);
                if (a > 9 && a < bd && len(e - D[k] * a) < 4.2f) {
                  bd = a;
                  best = j;
                }
              }
          }
        if (best <= (int)i) continue;
        vec3 m = (c + node[corner[best].n].p) * .5f;
        int nd = -1;
        float nb = 30;
        for (size_t q = 0; q < gMap.node.size(); q++)
          if (gMap.node[q].signal) {
            float d = len(gMap.node[q].p - m);
            if (d < nb) {
              nb = d;
              nd = (int)q;
            }
          }
        int l = join(corner[i].n, corner[best].n, CROSS, -1.5f, 1.5f);
        if (l >= 0)
          for (int q : {l, l + 1}) {
            link[q].nd = nd;
            link[q].ph = k < 2 ? 0 : 1;
            if (nd >= 0 && len(gMap.node[nd].p - vec3{264, 0, -912}) < 1) {
              const bool r = dot(m - gMap.node[nd].p, side(link[q].d)) > 0;
              link[q].lo = r ? -.2f : -2;
              link[q].hi = r ? 2 : .2f;
            }
          }  // at the rotary they keep off the ring
      }
  }
  int cellOf(vec3 p) const {
    int a = std::max(0, std::min(CX - 1, (int)((p.x - MAP_X0) / CELL))), b = std::max(0, std::min(CZ - 1, (int)((p.z - MAP_Z0) / CELL)));
    return b * CX + a;
  }
  // City packs: follow the pavements, then join their ends at junctions.
  void pavements() {
    const Town::Glance few;
    CX = (int)((MAP_X1 - MAP_X0) / CELL) + 1;
    CZ = (int)((MAP_Z1 - MAP_Z0) / CELL) + 1;
    const auto asphalt = [](vec3 p) {
      const TownClass k = gTown.at(p.x, p.z);
      return k == TC_ROAD || k == TC_SETT;
    };
    const auto paved = [](vec3 p) {
      const TownClass k = gTown.at(p.x, p.z);
      return k == TC_WALK || k == TC_PATH || k == TC_APRON || k == TC_PAVED;
    };
    const auto cross = [&](int a, int b) {
      if (!paved(node[a].p) || !paved(node[b].p)) return -1;
      return join(a, b, CROSS, -1.1f, 1.1f);
    };
    struct End {
      float a;
      int n[2] = {-1, -1}, road, ph;
    };  // a leg of a junction: its heading, and the pavement on its right and left, seen from the middle
    std::vector<std::vector<End>> leg(gTown.node.size());
    std::vector<std::vector<vec2>> gate(gTown.node.size());  // of a plaza or a school, with a light and no pavement: its heading and phase
    std::vector<std::vector<float>> inside(gTown.node.size());  // headings of the short pieces between the halves of roads that cross
    for (size_t i = 0; i < gTown.road.size(); i++) {
      const TownRoad &r = gTown.road[i];
      if (gMap.node[r.n0].signal && gMap.node[r.n1].signal && gTown.uncrossed(r, Kit::Way(r.p).len_)) {
        const vec3 a = r.p[1] - r.p[0], b = r.p[r.p.size() - 2] - r.p.back();
        inside[r.n0].push_back(atan2f(a.z, a.x)), inside[r.n1].push_back(atan2f(b.z, b.x));
      }
      if (r.rank > 4 && !r.town())
        for (int s = 0; s < 2; s++)
          if (const int nd = s ? r.n1 : r.n0; gMap.node[nd].signal && gMap.node[nd].rx >= 1)
            for (int l : gMap.node[nd].in)
              if (gMap.lane[l].road == (int)i && gMap.lane[l].left < 0) {
                const vec3 d = s ? r.p[r.p.size() - 2] - r.p.back() : r.p[1] - r.p[0];
                gate[nd].push_back({atan2f(d.z, d.x), (float)gMap.lane[l].phase});
              }
      if (!r.town() || r.high() || r.tunnel()) continue;
      const float w = r.core() && !r.dips ? 1.5f : .45f;
      const Kit::Way way(r.p);
      const auto back = [&](int nd) { return gMap.crossed(nd) == (int)i ? 0 : std::max(gMap.node[nd].rx, .2f) + 2.8f; };
      const float a = back(r.n0), b = way.len_ - back(r.n1);
      if (b - a < 6 && r.walks[0].empty()) continue;
      End e[2];
      for (int s = 0; s < (r.twin ? 1 : 2); s++) {
        const auto &steps = r.walks[s];
        auto point = [&](float q, float o) {
          vec3 d, c = way.at(q, &d);
          const vec3 out = vec3{-d.z, 0, d.x} * (s ? -1.f : 1.f);
          vec3 at = flat(c) + out * o + vec3{0, CURB, 0};
          // Where the centre line is off, find the walk beyond the asphalt.
          if (steps.empty() && !r.dips && asphalt(at)) {
            auto walk = [&](float u) { const vec3 p = at + out * u; return gTown.at(p.x, p.z) == TC_WALK; };
            float u = .25f;
            while (u <= 9 && !walk(u)) u += .25f;
            if (u <= 9) {
              float v = u;
              while (v < u + 3 && walk(v + .25f)) v += .25f;
              at = at + out * ((u + v) * .5f);
            }
          }
          if (float u, v; const Underpass *k = r.dips ? gTown.cutAt(at.x, at.z) : nullptr)  // behind the low wall
            if (k->find(at.x, at.z, u, v) && fabsf(v) < k->W && k->zone(v) != Underpass::OUT) {
              const vec2 m = k->at(u, (v < 0 ? -1 : 1) * (k->R + k->W) * .5f);
              at.x = m.x, at.z = m.y;
            }
          return r.atop ? gTown.onLand(at) : gTown.up(at);
        };
        const auto wet = [&](float q) {  // where two streets meet at a flat angle the pavement of one would run on in the lanes of the other, and who walks there holds up a whole crossing
          return !r.dips && gMap.nearest(point(q, std::max(r.hw, r.walk(s, q > 0 ? std::nextafter(q, 0.f) : q))), nullptr, {0, 0, 0}, false, 2) >= 0;
        };
        auto run = [&](float start, float end) {
          const bool first = start - a < 5, final = b - end < 5;
          while (end - start > 7 && wet(start)) start += 1;
          while (end - start > 7 && wet(end)) end -= 1;
          if (end - start < 4 || wet(start) || wet(end)) return;  // a short piece amid a wide crossing: no pavement at all
          std::vector<vec3> p;
          p.push_back(point(start, r.walk(s, start)));
          if (steps.empty()) {
            const float step = r.dips ? 5 : 15;
            for (float q = start + step; q < end; q += step) p.push_back(point(q, r.walk(s, q)));
          } else {
            // Keep the bends. Short links leave no room to turn back.
            for (float q = floorf(start / 5) * 5 + 2.5f; q < end; q += 5) {
              if (q - start < 3 || end - q < 3) continue;
              const vec3 v = point(q, r.walk(s, q));
              if (len(v - p.back()) < 3) continue;
              if (p.size() > 1) {
                const vec3 u = p[p.size() - 2], d = v - u;
                if (len(d) < 16 && len(p.back() - u - d * .5f) < .12f) p.pop_back();
              }
              p.push_back(v);
            }
          }
          const vec3 last = point(end, r.walk(s, std::nextafter(end, start)));
          // A tiny last link could leave the crossing detached from its strip.
          while (p.size() > 1 && len(last - p.back()) < 3) p.pop_back();
          if (p.size() == 1 && len(last - p.back()) < 3.6f) return;
          p.push_back(last);
          // Wait on the sidewalk in line with the ramp. A skew crossing
          // meets the two sidewalks at different distances from the corner.
          for (int h : {0, 1}) {
            if (!(h ? final : first) || !r.line || r.dips) continue;
            const Town::Ramp *q = r.line->stop[h].walk;
            if (!q) continue;
            const vec3 A{q->a.x, 0, q->a.y}, B{q->b.x, 0, q->b.y};
            vec3 d;
            way.at(h ? end : start, &d);
            const bool towardB = dot(B - A, side(d)) * (s ? -1 : 1) > 0;
            const vec3 rim = towardB ? B : A, out = norm(towardB ? B - A : A - B);
            const vec3 tip = h ? p.back() : p.front();
            if (len(flat(tip) - rim) > 11) continue;
            // Follow the paint to dry land, leaving room at the kerb.
            vec3 at = rim + out * clampf(dot(tip - rim, out), -1.f, 3.f);
            while (dot(at - rim, out) < 4 && (!paved(at) || !paved(at - out * .8f))) at = at + out * .25f;
            if (dot(at - rim, out) >= 4) continue;
            at.y = gTown.height(at.x, at.z);
            // Trim any short pieces behind the new end. Never cut the
            // corner across a traffic lane to reach it.
            const auto from = [&](size_t k) { return p[h ? p.size() - 1 - k : k]; };
            const vec3 away = h ? -d : d;
            size_t k = 1;
            while (k < p.size() && dot(from(k) - at, away) < 3) k++;
            if (k == p.size()) continue;
            const vec3 v = from(k) - at, u = norm(v);
            bool clear = true;
            for (float x = .5f; x < std::min(12.f, len(v)); x += 1)
              if (!paved(at + u * x)) { clear = false; break; }
            if (!clear) continue;
            if (h) p.resize(p.size() - k + 1);
            else p.erase(p.begin(), p.begin() + k - 1);
            (h ? p.back() : p.front()) = at;
          }
          int prev = -1;
          for (size_t j = 1; j < p.size(); j++) {
            if (asphalt((p[j - 1] + p[j]) * .5f)) { prev = -1; continue; }
            if (prev < 0) prev = add(p[j - 1]);
            if (first && j == 1) e[0].n[s] = prev;
            const int next = add(p[j]);
            join(prev, next, r.core() ? SIDE : TOWN, -w, w);
            prev = next;
          }
          if (final) e[1].n[1 - s] = prev;
        };
        // Clip runs to the corners. A loose end has only the link back.
        if (steps.empty()) run(a, b);
        for (size_t j = 0; j < steps.size();) {
          if (steps[j] < 0) { j++; continue; }
          const float start = std::max(a, 5.f * j);
          while (j < steps.size() && steps[j] >= 0) j++;
          run(start, j == steps.size() ? b : std::min(b, 5.f * j));
        }
      }
      vec3 d0, d1;
      way.at(0, &d0);
      way.at(way.len_, &d1);
      e[0].a = atan2f(d0.z, d0.x);
      e[1].a = atan2f(-d1.z, -d1.x);
      for (int s = 0; s < 2; s++) {
        const int nd = s ? r.n1 : r.n0;
        e[s].road = (int)i;
        e[s].ph = gMap.armPhase[i * 2 + s];
        leg[nd].push_back(e[s]);
      }
    }
    // One marked crossing can join sidewalks on different roads or
    // land on a refuge with no street running along it. Build it once,
    // with the signal phase of its road, also where cars only leave.
    struct Landing {
      vec3 p{};
      int walk = -1, at = -1;
      bool dry = false;
      Landing *island = nullptr;
    };
    struct Crossing { int nd = -1, ph = 0; Landing end[2]; bool joined = false; };
    using Band = std::array<float, 4>;
    const auto band = [](const Town::Ramp &q) { return Band{q.a.x, q.a.y, q.b.x, q.b.y}; };
    std::map<Band, Crossing> marked;
    for (const auto &r : gTown.road) if (r.line)
      for (int e : {0, 1}) {
        const int nd = e ? r.n1 : r.n0;
        const auto *q = r.line->stop[e].walk;
        if (!gMap.node[nd].signal || !q || !(q->flags & 1)) continue;
        auto &c = marked[band(*q)];
        const int me = (int)(&r - gTown.road.data());
        bool comes = c.nd < 0;
        for (int l : gMap.node[nd].in) comes |= gMap.lane[l].road == me;
        if (comes) c.nd = nd, c.ph = gMap.armPhase[me * 2 + e];
      }
    index();
    const auto clear = [&](vec3 a, vec3 b) {
      const int n = 1 + (int)(len(b - a) * 2);
      for (int i = 1; i < n; i++) if (!paved(lerp(a, b, (float)i / n))) return false;
      return true;
    };
    std::vector<Landing *> loose;
    for (auto &[v, c] : marked) {
      const vec3 p[] = {{v[0], 0, v[1]}, {v[2], 0, v[3]}};
      for (int i : {0, 1}) {
        Landing &e = c.end[i];
        const vec3 d = norm(p[i] - p[!i]);
        vec3 a = p[i];
        while (len(a - p[i]) < 5 && (!paved(a) || !paved(a - d * .7f))) a = a + d * .25f;
        if (len(a - p[i]) >= 5) continue;
        a.y = gTown.height(a.x, a.z);
        e.p = a, e.dry = true;
        float best = 9;
        near(a, 12, [&](int l) {
          for (int j : {link[l].a, link[l].b}) {
            const vec3 b = node[j].p;
            const float dist = len(a - b);
            if (dist < best && paved(b) && clear(a, b)) best = dist, e.walk = j;
          }
        });
      }
      for (int i : {0, 1})
        if (c.end[i].walk < 0 && c.end[!i].walk >= 0 && c.end[i].dry) loose.push_back(&c.end[i]);
    }
    // Two crossings can meet across a short stretch of paved island.
    for (auto *a : loose) for (auto *b : loose)
      if (a != b && !a->island && !b->island && len(a->p - b->p) < 9 && clear(a->p, b->p))
        a->island = b, b->island = a;
    for (auto &[v, c] : marked) {
      auto &a = c.end[0], &b = c.end[1];
      if ((a.walk < 0 && !a.island) || (b.walk < 0 && !b.island)) continue;
      const vec3 across = side(norm(flat(b.p - a.p)));
      for (auto &e : c.end) {
        if (e.walk >= 0 && (len(node[e.walk].p - e.p) < .85f ||
            (len(node[e.walk].p - e.p) < 3.5f && fabsf(dot(across, node[e.walk].p - e.p)) < .1f))) e.at = e.walk;
        else if (e.island && e.island->at >= 0 && len(e.p - e.island->p) < .85f) e.at = e.island->at;
        else {
          e.at = add(e.p);
          const int n = e.walk >= 0 ? e.walk : e.island->at;
          if (n >= 0) join(n, e.at, TOWN, -.4f, .4f);
        }
      }
      const int l = cross(a.at, b.at);
      if (l >= 0) {
        for (int j : {l, l + 1}) link[j].nd = c.nd, link[j].ph = c.ph;
        c.joined = true;
      }
    }
    for (size_t k = 0; k < leg.size(); k++) {
      auto &v = leg[k];
      std::sort(v.begin(), v.end(), [](const End &a, const End &b) { return a.a < b.a; });
      const bool lit = gMap.node[k].signal;
      for (size_t i = 0; i < v.size(); i++) {
        const End &e = v[i], &f = v[(i + 1) % v.size()];
        if (v.size() > 1 && e.n[0] >= 0 && f.n[1] >= 0 && len(node[e.n[0]].p - node[f.n[1]].p) < 26) {
          const vec2 *g = nullptr;  // they go over an entrance: with its light
          const auto turn = [&](float to) { return fmodf(to - e.a + 2 * TAU, TAU); };
          for (auto &q : gate[k])
            if (turn(q.x) < turn(f.a)) g = &q;
          bool amid = false;  // from one median to the other: right through the middle of the crossing
          for (float q : inside[k]) amid |= turn(q) > .01f && turn(q) < turn(f.a);
          if (!g && asphalt((node[e.n[0]].p + node[f.n[1]].p) * .5f)) amid = true;
          const int l = amid ? -1 : g ? cross(e.n[0], f.n[1]) : join(e.n[0], f.n[1], TOWN, -.4f, .4f);
          if (g && l >= 0)
            for (int q : {l, l + 1}) link[q].nd = (int)k, link[q].ph = (int)g->y;
        }
        if (v.size() == 2 && !lit) continue;
        if (const int own = gMap.crossed((int)k); own >= 0 && own != e.road) continue;
        const TownRoad &r = gTown.road[e.road];
        if (lit && r.line) {
          const auto *q = r.line->stop[r.n1 == (int)k].walk;
          if (q && (q->flags & 1) && marked.at(band(*q)).joined) continue;
        }
        int right = e.n[0], left = e.n[1];
        if (right < 0 || left < 0) {
          // A pavement round the corner can serve as the landing.
          if (r.twin || r.walks[0].empty() || v.size() < 3) continue;
          const vec3 d{cosf(e.a), 0, sinf(e.a)};
          auto landing = [&](int n, float sign) {
            if (n < 0) return -1;
            const vec3 q = node[n].p - gMap.node[k].p;
            const float off = dot(q, side(d)) * sign;
            return off >= r.hw && off <= r.hw + 9 && fabsf(dot(q, d) - gMap.node[k].rx - 2.8f) < 5 ? n : -1;
          };
          if (right < 0) right = landing(f.n[1], 1);
          if (left < 0) left = landing(v[(i + v.size() - 1) % v.size()].n[0], -1);
          if (right < 0 || left < 0) continue;
        }
        if (lit && gTown.uncrossed(r, Kit::Way(r.p).len_)) continue;  // nothing is painted there either
        const int l = cross(right, left);
        if (l >= 0 && lit)
          for (int q : {l, l + 1}) link[q].nd = (int)k, link[q].ph = e.ph;
      }
    }
  }
  void buildTown() {
    if (gTown.paths.empty()) {
      pavements();
      return index();
    }
    // Survey the paths while the sidewalks are built. Join in map order.
    auto roads = std::async(std::launch::async | std::launch::deferred, [this] { pavements(); });
    Town::Glance few;
    struct Piece { vec2 a, b; int trail; };
    std::vector<Piece> pieces;
    for (const auto &path : gTown.paths) {
      const int trail = path.name.find("THAMES VALLEY PARKWAY") != std::string::npos ? 3 : path.kind;
      for (size_t k = 1; k < path.p.size(); k++) {
        vec2 a = path.p[k - 1], b = path.p[k];
        // The Parkway skirts the turning circles at Harris Park Gate and Becher.
        if (gTown.file == "london-on" && trail == 3) {
          if (b.x == -557 && b.y == 2) {
            pieces.push_back({a, {-561, -4}, trail});
            a = {-561, -4}, b = {-561, 2};
          }
          if (a.x == -557 && a.y == 2) a = {-561, 2};
          if (a.x == -545 && a.y == 37) a.x -= .8f;
          if (b.x == -545 && b.y == 37) b.x -= .8f;
          if (a.x == -598 && a.y == 373) {
            a = {-598.6f, 371.3f};
            pieces.push_back({a, {-596, 371.7f}, trail});
            pieces.push_back({{-596, 371.7f}, {-595, 373}, trail});
          }
        }
        if (len(b - a) > .5f) pieces.push_back({a, b, trail});
      }
    }
    // Keep neighbouring tiles in the same Glance.
    const auto tile = [](vec2 p) { return gTown.iz(p.y) / 8 * gTown.nx + gTown.ix(p.x) / 8; };
    std::stable_sort(pieces.begin(), pieces.end(), [&](const Piece &a, const Piece &b) { return tile(a.a) < tile(b.a); });
    // The map is rounded to metres. Cut it at the actual kerb, fence or shore.
    std::vector<vec3> sample;
    std::vector<uint8_t> bad;
    std::vector<TownClass> ground;
    std::vector<float> room;
    std::vector<vec2> fence(2);
    std::map<int, std::vector<Solid>> decks;
    TownTile area;
    const auto hazard = [](TownClass k) { return k == TC_ROAD || k == TC_SETT || k == TC_DECK || k == TC_WATER || k == TC_HARD; };
    const auto survey = [&](vec2 a, vec2 b, float width) {
      const float L = len(b - a);
      const vec2 d = norm(b - a), mid = (a + b) * .5f;
      const int n = 1 + (int)(L * (L < 12 ? 6 : 2));
      sample.resize(n + 1);
      bad.resize(n + 1);
      ground.resize(n + 1);
      room.assign(n + 1, width);
      for (int i = 0; i <= n; i++) {
        const vec2 p = a + (b - a) * (float(i) / n);
        TownClass k;
        const float h = gTown.height(p.x, p.y, 1e9f, &k);
        sample[i] = {p.x, h, p.y};
        ground[i] = k;
        bad[i] = hazard(k) || k == TC_LOT || k == TC_PITCH;
        for (float sign : {-1.f, 1.f}) {
          const auto steep = [&](float r) {
            TownClass q;
            const float y = gTown.height(p.x - sign * d.y * r, p.y + sign * d.x * r, 1e9f, &q);
            return hazard(q) || fabsf(y - h) > .28f;
          };
          if (!bad[i] && steep(width + .16f)) {
            room[i] = .16f;
            bad[i] = steep(.26f);
          }
        }
      }
      // Use the same banks and clearance as the bridge the player sees.
      for (int z = gTown.iz(std::min(a.y, b.y)); z <= gTown.iz(std::max(a.y, b.y)); z++)
        for (int x = gTown.ix(std::min(a.x, b.x)); x <= gTown.ix(std::max(a.x, b.x)); x++) {
          const int id = z * gTown.nx + x;
          auto [it, fresh] = decks.try_emplace(id);
          if (fresh) {
            Kit k;
            area.x0 = gTown.x0 + x * Town::T, area.z0 = gTown.z0 + z * Town::T;
            for (int r : gTown.roadsIn[id])
              if (gTown.road[r].high()) k.townDeck(area, gTown.road[r], true, false, 24);
            it->second.swap(k.sol);
          }
          for (const Solid &s : it->second) {
            if (fabsf(mid.x - s.cx) + fabsf(mid.y - s.cz) > L + 2 * (s.hx + s.hz + 2)) continue;
            for (int i = 0; i <= n; i++) {
              const vec3 p = sample[i];
              float u, v;
              if (!s.local(p.x, p.z, u, v, width + .3f)) continue;
              if (s.y0 > p.y + 2) {
                // A seam of asphalt at the lip of the span.
                if (i && i < n && ground[i] == TC_ROAD && ground[i - 1] == TC_WALK && ground[i + 1] == TC_WALK &&
                    gMap.nearest(p, nullptr, {}, true, 3.2f) < 0) bad[i] = false;
              } else if (s.top(clampf(u, -s.hx, s.hx)) > p.y + .24f || s.surf == SF_ASPHALT) bad[i] = true;
            }
          }
        }
      const auto block = [&](const std::vector<vec2> &p, float w) {
        if (p.size() > 2) {
          const float r = L * .5f + w;
          const vec2 edge = p.front() - mid;
          if (fabsf(edge.x) > r && std::all_of(p.begin(), p.end(), [&](vec2 q) { return (q.x - mid.x) * (edge.x > 0 ? 1 : -1) > r; })) return;
          if (fabsf(edge.y) > r && std::all_of(p.begin(), p.end(), [&](vec2 q) { return (q.y - mid.y) * (edge.y > 0 ? 1 : -1) > r; })) return;
        }
        if (!Kit::inWalls(mid, d, {L * .5f + w, w}, p)) return;
        for (int i = 0; i <= n; i++)
          if (Kit::inWalls({sample[i].x, sample[i].z}, d, {w + .34f, w}, p)) bad[i] = true;
      };
      const auto bar = [&](vec2 u, vec2 v, float w) {
        if (fabsf(mid.x - u.x) + fabsf(mid.y - u.y) > L + 2 * (w + len(v - u))) return;
        fence[0] = u, fence[1] = v;
        block(fence, w);
      };
      for (int z = gTown.iz(std::min(a.y, b.y) - 80); z <= gTown.iz(std::max(a.y, b.y) + 80); z++)
        for (int x = gTown.ix(std::min(a.x, b.x) - 80); x <= gTown.ix(std::max(a.x, b.x) + 80); x++) {
          const auto &t = gTown.get(x, z);
          for (const auto &h : t.house)
            if (h.y0 < 2.2f && !h.p.empty()) block(h.p, width + .24f);
          for (const auto &f : t.fixed) {
            if (fabsf(f.p.x - mid.x) + fabsf(f.p.y - mid.y) > L + 5) continue;
            if (f.kind == TownTile::FX_BENCH || f.kind == TownTile::FX_RACK) {
              const vec3 u = yawDir(f.yaw);
              bar(f.p - vec2{u.x, u.z} * .85f, f.p + vec2{u.x, u.z} * .85f, width + .56f);
            }
          }
          for (const auto &q : t.fence) if (!(q.kind & TownTile::Fence::OPEN)) bar(q.a, q.b, width + .22f);
          // The quay rail stands 55 cm inland.
          for (size_t k = 0; k < t.brim.size() && k < t.edge[1].size(); k++)
            if (t.brim[k].x < -.015f) {
              const auto e = t.edge[1][k];
              bar({e.x, e.y}, {e.z, e.w}, width + .78f);
            }
          for (const auto &w : t.wall)
            for (size_t k = 1; k < w.p.size(); k++) bar(w.p[k - 1], w.p[k], width + .4f);
        }
      // Fairways, tees and bunkers crossed by London's mapped trails (OpenStreetMap).
      if (gTown.file == "london-on") {
        bar({-10774, 5727}, {-10739, 5708}, 8);
        bar({-7350, 1221}, {-7499, 1290}, 18);
        bar({-2424, 9525}, {-2320, 9488}, 12);
        bar({6658, -6654}, {6640, -6716}, 20);
        bar({8649, 684}, {8617, 668}, 12);
        bar({8632, 858}, {8809, 753}, 18);
        bar({8809, 753}, {9020, 745}, 25);
        bar({9020, 745}, {8979, 676}, 20);
        bar({-4521, 2509}, {-4572, 2542}, 10);
        bar({-4347, 2489}, {-4206, 2400}, 12);
        bar({8147, 1425}, {8175, 1556}, 46);
      }
      for (const auto &h : Grounds::holes()) bar({h.x0, h.z0}, {h.x1, h.z1}, 6);
      for (const auto &w : Golf::ways())
        if (w.hi.x + 3 > std::min(a.x, b.x) && w.lo.x - 3 < std::max(a.x, b.x) && w.hi.y + 3 > std::min(a.y, b.y) && w.lo.y - 3 < std::max(a.y, b.y))
          for (size_t k = 1; k < w.p.size(); k++) bar(w.p[k - 1], w.p[k], 2);
      return n;
    };
    struct Span { vec3 a, b; float width; int trail; };
    std::vector<Span> spans;
    spans.reserve(pieces.size() * 3 / 2);
    for (auto &q : pieces) {
      if (few.own.size() >= 96) few.own.clear();
      const int n = survey(q.a, q.b, q.trail == 2 ? .34f : q.trail == 1 ? .48f : .65f);
      for (int i = 0; i < n; i++) {
        if (bad[i] || (i && bad[i - 1] && hazard(ground[i - 1]))) continue;
        int j = i;
        while (j < n && !bad[j + 1] && fabsf(sample[j + 1].y - sample[j].y) < .46f) j++;
        if (j < n && bad[j + 1] && hazard(ground[j + 1])) j--;
        // Distant walkers stand on the chord between nodes.
        while (j > i) {
          int k = j;
          for (;;) {
            float worst = .16f;
            int cut = k;
            for (int u = i + 4; u <= k - 4; u++) {
              const float h = fabsf(sample[u].y - lerp(sample[i].y, sample[k].y, float(u - i) / (k - i)));
              if (h > worst) worst = h, cut = u;
            }
            if (cut == k) break;
            k = cut;
          }
          if (len(sample[k] - sample[i]) >= (i || k < n ? 2.f : .9f)) {
            const float w = *std::min_element(room.begin() + i, room.begin() + k + 1);
            spans.push_back({sample[i], sample[k], w, q.trail});
          }
          i = k;
        }
      }
    }
    roads.get();
    const int first = (int)link.size(), start = (int)node.size();
    node.reserve(start + pieces.size() * 3 / 2);
    link.reserve(first + pieces.size() * 3);
    std::map<std::pair<int, int>, int> ends;
    const auto end = [&](vec3 p) {
      int &id = ends[{(int)roundf(p.x * 16), (int)roundf(p.z * 16)}];
      if (!id) id = add(p) + 1;
      return id - 1;
    };
    for (const auto &q : spans) {
      const int a = end(q.a), b = end(q.b);
      const int i = join(a, b, PATH, -q.width, q.width);
      if (i >= 0) link[i].trail = link[i + 1].trail = q.trail;
    }
    index();
    // Record cuts before changing the links in the spatial index.
    struct Cut { int area, l, n; float s; };
    std::vector<Cut> cuts;
    const auto cut = [&](int i, int m, float s) {
      const vec3 p = link[i].p;
      cuts.push_back({tile({p.x, p.z}), i, m, s});
    };
    for (int i = first; i < (int)link.size(); i += 2) {
      const Link &l = link[i];
      near(l.p + l.d * (l.len * .5f), l.len * .5f + 10, [&](int j) {
        if (j >= i) return;
        const Link &r = link[j];
        if (r.kind == CROSS || l.a == r.a || l.a == r.b || l.b == r.a || l.b == r.b) return;
        const float den = cross(l.d, r.d).y;
        if (fabsf(den) < .04f) return;
        const float s = cross(r.p - l.p, r.d).y / den, t = cross(r.p - l.p, l.d).y / den;
        if (s < 0 || t < 0 || s > l.len || t > r.len || fabsf(l.p.y + l.d.y * s - r.p.y - r.d.y * t) > .45f) return;
        const int m = end(l.p + l.d * s);
        cut(i, m, s);
        cut(j, m, t);
      });
    }
    const int last = (int)node.size();
    for (int m = start; m < last; m++) {
      if (node[m].out.empty() || node[m].out.size() > 2) continue;
      const Link &l = link[node[m].out[0]];
      const vec3 p = l.p;
      const bool tip = node[m].out.size() == 1;
      float best = tip ? 6.f : 1.5f;
      int hit = -1;
      float at = 0;
      near(p, 12, [&](int j) {
        const Link &r = link[j];
        if (r.a == m || r.b == m || r.a == l.b || r.b == l.b) return;
        if (!tip && r.kind == PATH) return;
        float s = clampf(dot(p - r.p, r.d), 0, r.len);
        if (r.kind == CROSS) s = s < r.len * .5f ? 0 : r.len;
        const vec3 e = r.p + r.d * s - p;
        const float d = len(e);
        if (d >= best || (r.kind == PATH && d > 4) || fabsf(e.y) > .5f || (tip && dot(e, l.d) > .45f * d)) return;
        best = d, hit = j, at = s;
      });
      if (hit >= 0) cut(hit, m, at);
    }
    std::sort(cuts.begin(), cuts.end(), [](Cut a, Cut b) {
      if (a.area != b.area) return a.area < b.area;
      return a.l != b.l ? a.l < b.l : a.s != b.s ? a.s > b.s : a.n < b.n;
    });
    cuts.erase(std::unique(cuts.begin(), cuts.end(), [](Cut a, Cut b) { return a.l == b.l && a.n == b.n && a.s == b.s; }), cuts.end());
    for (auto c : cuts) {
      const vec3 p = node[c.n].p;
      const Link &l = link[c.l];
      const int m = l.kind == CROSS ? (c.s == 0 ? l.a : l.b) : split(c.l, p, 1.6f, c.n);
      if (c.n == m) continue;
      const vec3 q = node[m].p;
      const float d = len(q - p);
      if (d < .1f || d > 6 || fabsf(q.y - p.y) > std::min(.55f, .45f * d)) continue;
      bool joined = false;
      for (int j : node[m].out) if (link[j].b == c.n) joined = true;
      if (joined) continue;
      const int n = survey({p.x, p.z}, {q.x, q.z}, .32f);
      if (std::find(bad.begin(), bad.end(), true) != bad.end()) continue;
      bool level = true;
      for (int i = 0; i <= n; i++)
        if (fabsf(lerp(p.y, q.y, float(i) / n) - sample[i].y) > .24f) level = false;
      if (!level) continue;
      const float w = *std::min_element(room.begin(), room.end());
      join(c.n, m, PATH, -w, w);
    }
    index();
  }
  void build() {
    if (gTown.on) return buildTown();
    // the city's own blocks; the pavements of 57th Street under the bridge approach belong to the viaduct
    for (auto &b : gMap.block) {
      if (b.special == BK_PARK || (b.special == BK_BRYANT && b.n == 40)) continue;
      int k = 0;
      for (auto &p : b.pad)
        if (fabsf(polyArea(p)) > 260)
          loop(p, 2.4f, 5.1f, CURB, b.id * 4 + k++, SIDE,
               [](vec3 a, vec3 c) { return fabsf(a.z - BR_Z) < 14 && fabsf(c.z - BR_Z) < 14 && std::min(a.x, c.x) < avX(A10) - 9; });
    }
    {
      Poly pk = {{272, -1405}, {784, -1405}, {784, -921}, {272, -921}};
      loop(pk, 2.4f, 4.7f, CURB, 9000, SIDE);
      for (int s = 0; s < 2; s++) {
        float z = stZ(60) + 8.4f;
        int l = nearest({s ? 781.6f : 274.4f, CURB, z}, 3);
        if (l >= 0) corner.push_back({split(l, {s ? 781.6f : 274.4f, CURB, z}), corner.back().pad, 9000});
      }
    }
    auto stops = [&](float x, float z0, float z1, float y, int kind, float lo, float hi, std::vector<float> at, float out, int id) {
      std::vector<vec3> p{{x, y, z0}};
      std::sort(at.begin(), at.end());
      for (float z : at)
        if (z > z0 + 3 && z < z1 - 3) p.push_back({x, y, z});
      p.push_back({x, y, z1});
      own.push_back({{x - out, z0}, {x + out, z0}, {x + out, z1}, {x - out, z1}});
      const Poly *pad = &own.back();
      auto n = strip(p, kind, lo, hi);
      for (int q : n) corner.push_back({q, pad, id});
      return n;
    };
    std::vector<float> zs;
    for (int n = ST_LO; n <= ST_HI; n++)
      for (float s : {-1.f, 1.f}) zs.push_back(stZ(n) + s * (stHW(n) + 2.4f));
    const float RZ = RAMP_FOOT.z, G = RAMP_HW + 3;
    for (vec2 z : {vec2{-985, RZ - G}, vec2{RZ + G, 1000}}) {
      stops(-454.9f, z.x, z.y, CURB, SIDE, -.6f, 1.0f, zs, 3, 9001);
      std::vector<vec3> p;
      for (float a = z.x + 4; a < z.y; a += 38) p.push_back({-471.5f, CURB, a});
      auto n = strip(p, PIER, -3.2f, 3.2f);
      for (size_t i = 1; i < n.size(); i += 3) tie(n[i], 20, PIER, 1 << PIER);
    }
    {
      const float x = avX(A1) + 8 + 2.4f;
      float z = stZ(ST_HI);
      for (int s : {59, 42, 34, 32}) {
        float e = s == 32 ? stZ(33) : stZ(s) - stHW(s);
        stops(x, z + 2.4f, e - 2.4f, CURB, SIDE, -1.7f, 1.7f, zs, 3, 9100 + s);
        z = s == 32 ? 0 : stZ(s) + stHW(s);
      }
    }
    // Jersey: two columns of blocks, and one pavement along either edge of town
    std::vector<float> nz;
    for (float q : NJ_ST)
      for (float s : {-1.f, 1.f}) nz.push_back(q + s * (NJ_HW + 1.7f));
    const float NY = NJ_Y + CURB;
    for (int k = 0; k < 9; k++)
      for (int c = 0; c < 2; c++) {
        float a = NJ_ST[k] + NJ_HW, b = NJ_ST[k + 1] - NJ_HW;
        if (!c && k == 2) a = BR_Z + TOLL_HW;
        if (!c && k == 1) b = BR_Z - TOLL_HW;
        Poly q = c ? Poly{{NJ_AV[2] + NJ_HW, a}, {NJ_AV[1] - NJ_HW, a}, {NJ_AV[1] - NJ_HW, b}, {NJ_AV[2] + NJ_HW, b}}
                   : Poly{{NJ_AV[1] + NJ_HW, a}, {NJ_AV[0] - NJ_HW, a}, {NJ_AV[0] - NJ_HW, b}, {NJ_AV[1] + NJ_HW, b}};
        loop(q, 1.8f, 3.5f, NY, 9200 + k * 2 + c, TOWN);
      }
    for (int s = 0; s < 2; s++) {
      float x = s ? NJ_AV[0] + NJ_HW + 2 : NJ_AV[2] - NJ_HW - 1.8f, h = s ? BR_HW + 3 : 11;
      stops(x, NJ_ST[0], BR_Z - h, NY, TOWN, -1.2f, 1.2f, nz, 3, 9300 + s * 4);
      stops(x, BR_Z + h, NJ_ST[9], NY, TOWN, -1.2f, 1.2f, nz, 3, 9301 + s * 4);
    }
    crossings();
    for (int k = 0; k < (int)link.size(); k += 2)
      if (link[k].kind == CROSS && link[k].p.x < NJ_SHORE && link[k].nd >= 0 && len(gMap.node[link[k].nd].p - link[k].p) > 24) link[k].nd = link[k + 1].nd = -1;
    // the bridge, with a gap to look both ways where the ramps join
    for (float s : {-1.f, 1.f}) {
      int last = -1;
      float w0 = s > 0 ? -559 : -566, w1 = s > 0 ? -535 : -550;
      std::vector<float> xs;
      for (float x = -104; x > w1 + 6; x -= 24) xs.push_back(x);
      xs.push_back(w1 + 3);
      xs.push_back(w0 - 3);
      for (float x = w0 - 24; x > BR_X2 + 6; x -= 24) xs.push_back(x);
      xs.push_back(BR_X2 - 1);
      for (float x : xs) {
        int n = add({x, x < BR_X2 ? NY : bridgeY(x) + .17f, BR_Z + s * 11.5f});
        if (last >= 0)
          join(last, n, x == w0 - 3 ? CROSS : DECK, -.75f, .75f);
        else
          tie(n, 16, SIDE, 0);
        last = n;
      }
      tie(last, 45, TOWN, 1 << DECK);
    }
    // Central Park
    const auto &ways = Kit::East::ways();
    size_t first = node.size();
    for (auto &w : ways) {
      std::vector<vec3> p;
      int n = (int)w.p.size(), k = w.road ? 4 : 3;
      for (int i = 0; i < n; i += k) p.push_back({w.p[i].x, terrainY(w.p[i].x, w.p[i].y) + .02f, w.p[i].y});
      if ((n - 1) % k) p.push_back({w.p[n - 1].x, terrainY(w.p[n - 1].x, w.p[n - 1].y) + .02f, w.p[n - 1].y});
      bool loop_ = &w == &ways[0];
      if (loop_) p.pop_back();
      float h = w.w * .5f - .45f;
      auto o = strip(p, w.road ? DRIVE : PATH, -h, h, loop_);
      if (!loop_)
        for (int e : {o.front(), o.back()}) {
          int b = -1;
          float bd = 12;
          for (size_t i = 0; i < node.size(); i++)
            if (std::find(o.begin(), o.end(), (int)i) == o.end()) {
              float d = len(node[i].p - node[e].p);
              if (d < bd && i >= first) {
                bd = d;
                b = (int)i;
              }
            }
          if (b >= 0)
            join(e, b, PATH, -h, h);
          else
            tie(e, 9, PATH, 1 << PATH | 1 << DRIVE);
        }
    }
    // the skate block: a loop through the plaza, and ways over the closed street
    auto pl = strip({{-.5f, CURB, 10.4f},
                     {.8f, CURB, 14.4f},
                     {-1.f, CURB, 27},
                     {-1, CURB, 36},
                     {6.4f, CURB, 37.2f},
                     {7, CURB, 41},
                     {-7.4f, 1.4f, 41},
                     {-20, 1.4f, 37.4f},
                     {-34.4f, 1.4f, 36},
                     {-34.2f, CURB, 26.6f},
                     {-35.6f, CURB, 21.6f},
                     {-31, CURB, 15},
                     {-22, CURB, 14.1f},
                     {-12, CURB, 14.7f}},
                    PLAZA, -.8f, .8f, true);
    tie(pl[0], 6, PLAZA, 1 << PLAZA);
    tie(pl[12], 9, PLAZA, 1 << PLAZA);
    for (float x : {-37.f, 6.f, 30.f, 47.f}) {
      int a = nearest({x, CURB, -8.4f}, 3, 1 << PLAZA), b = nearest({x, CURB, 8.4f}, 3, 1 << PLAZA);
      if (a < 0 || b < 0) continue;
      a = split(a, {x, CURB, -8.4f});
      b = split(b, {x, CURB, 8.4f});
      join(a, b, PLAZA, -1.4f, 1.4f);
    }
    index();
  }
  void index() {
    cell.assign((size_t)CX * CZ, {});
    for (int i = 0; i < (int)link.size(); i++)
      if (link[i].rev > i) {
        int last = -1;
        const Link &l = link[i];
        for (float s = 0;; s += 10) {
          int c = cellOf(l.p + l.d * std::min(s, l.len));
          if (c != last) cell[c].push_back(i);
          last = c;
          if (s >= l.len) break;
        }
      }
    corner.clear();
    own.clear();
  }
  template <class F>
  void near(vec3 p, float r, F &&fn) const {
    int a0 = (int)((p.x - r - MAP_X0) / CELL), a1 = (int)((p.x + r - MAP_X0) / CELL), b0 = (int)((p.z - r - MAP_Z0) / CELL),
        b1 = (int)((p.z + r - MAP_Z0) / CELL);
    for (int b = std::max(0, b0); b <= std::min(CZ - 1, b1); b++)
      for (int a = std::max(0, a0); a <= std::min(CX - 1, a1); a++)
        for (int i : cell[b * CX + a]) fn(i);
  }
  // The stretch of pavement nearest to p, -1 when there is none within r. s: how far along it.
  int find(vec3 p, float r, float *s = nullptr, bool street = false) const {
    int b = -1;
    float bd = r, bs = 0;
    near(p, r, [&](int i) {
      const Link &l = link[i];
      if (street && gTown.on && l.kind == PATH) return;
      float q = clampf(dot(p - l.p, l.d), 0, l.len), d = len(p - l.p - l.d * q) + (l.kind == CROSS ? 2 : 0);
      if (d < bd) {
        bd = d;
        b = i;
        bs = q;
      }
    });
    if (s) *s = bs;
    return b;
  }
};
// ---- gestures, and the things people carry -----------------------------------
// All of it works from the snapshot: NpcS::hold says what the free hand is busy with, NpcS::phone how far into it, NpcS::kit what comes along.
enum Hold {
  HD_NONE,
  HD_CALL,
  HD_TEXT,
  HD_BOOTH,
  HD_PAPER,
  HD_CAMERA = 6,
  HD_EAT,
  HD_MAP,
  HD_HAIL,
  HD_NOD,
  HD_DANCE,
  HD_DIVE,
  HD_TONGS,
  HD_POINT,
  HD_FOLD,
  HD_LIMP,
  HD_RIDE,   // from here on the crew of a garbage truck, see collection.h: on its step, b: which side; the others: a how far he stoops, b how high he throws or tips it
  HD_REACH,  // nothing in the hands yet
  HD_BAG,
  HD_BAGS,
  HD_CAN,  // and on in the order of Refuse
  HD_GREEN,
  HD_TINS,
  HD_PAPERS,
  HD_CAN0,
  HD_BLUE0,
  HD_HOSE  // both hands on a nozzle, a: how far it points up. See fire.h
};
static void refuse(MB &b, int kind);                                                                       // DIVE: rolling out of the way, NpcS::a seconds into it. DANCE: b which dance
enum KitBits { KT_UMBRELLA = 1, KT_DOG = 2, KT_LEFT = 8 };  // no children anywhere, no strollers either: people get run over here. LEFT: the right hand is loaded, so gestures use the left

// Everybody drawn lately, so that a snapshot can name its clothes even after its owner is gone.
struct Wardrobe {
  static const int N = 4096;
  std::vector<Look> l = std::vector<Look>(N), o = std::vector<Look>(N);
  std::vector<int8_t> dressed = std::vector<int8_t>(N, -1);
  std::vector<float> worn = std::vector<float>(N, -100.f);
  int at = 0;
  int put(const Look &k) {
    for (int i = 0; i < N; i++) {
      at = (at + 1) % N;
      if (gTime - worn[at] > 30 || gTime < worn[at]) break;
    }
    set(at, k);
    worn[at] = gTime;
    return at;
  }
  void set(int i, const Look &k) { l[i & (N - 1)] = k, dressed[i & (N - 1)] = -1; }
  const Look &out(int i) {  // as he is seen: dressed once for a season
    i &= N - 1;
    if (dressed[i] != gEnv.season) dressed[i] = (int8_t)gEnv.season, o[i] = outside(l[i]);
    return o[i];
  }
  const Look &operator[](int i) const { return l[i & (N - 1)]; }
};  // worn: when somebody last had it on, so that a replay finds it
static Wardrobe gWardrobe;
#include "rocket_cast.h"
// The street can turn or stop under a stride. Remember where the shoe
// would lie flat, so the heel and ball can still roll over that spot.
// Only for nearby poses. A cut, rewind or new occupant forgets both feet.
struct Footwork {
  struct Shoe {
    vec3 at{}, dir{};
    float pitch = 0, lift = 0;
  } foot[2], from;
  vec3 last{}, offset[2]{}, velocity[2]{}, knee[2]{};
  float time = 0, swing[2]{}, phase[2]{}, progress = 0, launch = 0;
  int who = -1, stepping = -1;
  bool slow = false, running = false;
  float pace = 0;

  // The body can stop immediately. Give the swinging leg time to finish its step.
  NpcS stride(const NpcS &n, float now) {
    const float dt = now - time;
    NpcS sample = n;
    if (who != n.id || dt < 0 || dt > .15f || len(n.p-last) > .14f+dt*8) {
      pace = n.speed;
    } else if (pace != n.speed) {
      // Slow the change of pose while the elbows come up and the heel lifts.
      const float rate = pace < 1.8f ? 10.f : pace > 2.5f ? 22.f : 6.f;
      const float low = pace > 2.5f ? std::max(2.5f, pace - rate * dt) : pace - rate * dt;
      const float high = pace < 1.8f ? std::min(1.8f, pace + rate * dt) : pace + rate * dt;
      pace = clampf(n.speed, low, high);
      sample.speed = pace;
    }
    return sample;
  }
  void fit(Skel &k, const NpcS &n, const Look &l, float now) {
    if ((n.pose != PK_NONE && n.pose != PK_RUN) || n.hold == HD_RIDE || n.hold == HD_DANCE ||
        n.hold == HD_DIVE || n.hold == HD_LIMP || n.react > .1f || n.cheer > .02f) {
      who = -1;
      return;
    }
    // The run rolls over fixed contacts. Keep its pace for the next landing.
    if (n.speed >= 2.5f || (pace >= 2.5f && n.speed > .55f)) {
      running = true;
      time = now, who = n.id, last = n.p;
      return;
    }
    const float sc = l.scale, dt = clampf(now - time, 0, .15f);
    const vec3 F = yawDir(n.yaw), U{0, 1, 0}, R = cross(F, U);
    const bool reset = running || who != n.id || now < time || now - time > .15f || len(n.p - last) > .14f + dt * 8;
    running = false;
    const bool small = n.speed < (!reset && slow ? .66f : .55f);
    launch = reset ? 1 : small ? 0 : sat(launch + dt * 5);
    const float duty = .61f, release = runWeight(n.speed);
    bool changed = small || launch < 1;
    vec3 pole[2];
    if (reset || !small) stepping = -1;
    for (int q = 0; q < 2; q++) {
      const int h = q ? J_HIPR : J_HIPL;
      const vec3 a = k.j[h + 2], d = norm(k.j[q ? J_TOER : J_TOEL] - a), dir = norm(flat(d));
      pole[q] = k.j[h + 1] - (k.j[h] + a) * .5f + F * .012f;
      const float cs = dot(d, dir);
      const vec2 roll = shoeRoll(d.y, cs);
      Shoe next{flat(a) - dir * (roll.x * sc), dir, atan2f(d.y, cs), std::max(0.f, a.y - n.p.y - roll.y * sc)};
      const Shoe target = next;
      float c = n.phase / TAU + (q ? 0 : .5f);
      c -= floorf(c);
      const float air = smooth(duty, .98f, c);
      Shoe &s = foot[q];
      if (reset) {
        s = next;
        offset[q] = velocity[q] = {};
      } else if (!small) {
        // A new landing takes the position from the clip. During the
        // swing, give back any correction made on the previous support.
        // Slowing down can move toe off back past the shoe. Only a new
        // cycle is a fresh landing.
        const bool landed = c < phase[q] && !slow;
        if (slow || (air == 0 && !landed)) offset[q] = s.at - next.at;
        if (landed) offset[q] = {};
        const float limit = sc * .19f;
        if (air == 0 && len(offset[q]) > limit) offset[q] = norm(offset[q]) * limit;
        next.at += offset[q] * (1 - air);
        if (launch < 1) {
          next.at = lerp(s.at, next.at, launch);
          next.pitch = lerp(s.pitch, next.pitch, launch);
          next.lift = lerp(s.lift, next.lift, launch);
        }
        float turn = sat((air - swing[q]) / std::max(.001f, 1 - swing[q]));
        if (dot(s.dir, dir) > .6f && !landed) next.dir = norm(lerp(s.dir, dir, turn));
        // A new stride can place the swinging shoe much farther ahead.
        // Give it time to get there without snapping the knee straight.
        const vec3 origin = s.at + flat(n.p - last);
        const vec3 travel = next.at - origin + U * (next.lift - s.lift);
        const float reach = dt * std::max(4.8f * sc, n.speed * 2.95f);
        if (dot(travel, travel) > reach * reach) {
          const vec3 step = travel * (reach / len(travel));
          next.at = origin + flat(step);
          next.lift = s.lift + step.y;
        }
        const float rollLimit = dt * std::max(14.f, n.speed * 12.f);
        next.pitch = s.pitch + clampf(next.pitch - s.pitch, -rollLimit, rollLimit);
        if (release > 0) {
          next.at = lerp(next.at, target.at, release);
          next.dir = norm(lerp(next.dir, target.dir, release));
          next.pitch = lerp(next.pitch, target.pitch, release);
          next.lift = lerp(next.lift, target.lift, release);
        }
        if (dt > 0) velocity[q] = (next.at - s.at) / dt;
        s = next;
      }
      if (!changed) {
        const vec3 delta = s.at - target.at;
        changed = dot(delta, delta) > .000001f || dot(s.dir, dir) < .99999f || fabsf(s.pitch - target.pitch) > .001f || fabsf(s.lift - target.lift) > .001f;
      }
      swing[q] = air, phase[q] = c;
    }
    if (small && !reset && dt > 0) {
      // Take short alternating steps to gather the feet or turn in place.
      // The supporting shoe stays put while the other crosses the ground.
      const vec3 lead = flat(n.p - last) * (.14f / dt);
      Shoe aim[2];
      float worst = .072f * sc;
      int take = -1;
      for (int q = 0; q < 2; q++) {
        vec3 out = R * (q ? 1.f : -1.f);
        bool back = q == ((n.id % 5) & 1);
        aim[q].at = flat(n.p) + lead + (F * (back ? -.015f : .06f) + out * (l.fem ? .085f : .105f)) * sc;
        aim[q].dir = norm(F + out * (back ? .16f : .36f));
        Shoe &s = foot[q];
        float error = len(s.at - aim[q].at) + .15f * len(s.dir - aim[q].dir) + 4 * s.lift;
        if (error > worst) worst = error, take = q;
        if (q != stepping) {
          s.pitch = damp(s.pitch, 0, 11, dt);
          s.lift = std::max(0.f, s.lift - dt * .6f);
        }
      }
      if (stepping < 0 && take >= 0) stepping = take, from = foot[take], progress = 0;
      if (stepping >= 0) {
        Shoe &s = foot[stepping], goal = aim[stepping];
        progress = sat(progress + dt * 4.8f);
        float w = smooth(0, 1, progress);
        vec3 v = velocity[stepping];
        if (len(v) > 2.f) v = norm(v) * 2.f;
        s.at = lerp(from.at, goal.at, w) + v * (progress * (1 - progress) * (1 - progress) / 4.8f);
        float start = atan2f(from.dir.z, from.dir.x);
        s.dir = yawDir(start + wrapPi(atan2f(goal.dir.z, goal.dir.x) - start) * w);
        s.pitch = from.pitch * (1 - w);
        float lift = sinf(PI * progress);
        s.lift = from.lift * (1 - w) + .042f * sc * lift * lift;
        if (progress >= 1) stepping = -1;
      }
      for (int q = 0; q < 2; q++) if (q != stepping) velocity[q] = {};
    }
    slow = small, time = now, last = n.p, who = n.id;
    // A straight, steady stride already plants the shoe. Only solve again after a correction.
    if (!changed) {
      knee[0] = k.j[J_HIPL + 1] - n.p, knee[1] = k.j[J_HIPR + 1] - n.p;
      return;
    }
    float lower = 0;
    for (int q = 0; q < 2; q++) {
      const int h = q ? J_HIPR : J_HIPL;
      const Shoe &s = foot[q];
      vec3 d = s.dir * cosf(s.pitch) + U * sinf(s.pitch), up = U * cosf(s.pitch) - s.dir * sinf(s.pitch);
      const vec2 roll = shoeRoll(d.y, up.y);
      k.j[h + 2] = s.at + U * (n.p.y + s.lift + roll.y * sc) + s.dir * (roll.x * sc);
      k.j[q ? J_SOR : J_SOL] = k.j[h + 2] - up * (ANKLE * sc);
      k.j[q ? J_TOER : J_TOEL] = k.j[h + 2] + d * (.15f * sc);
      vec3 v = k.j[h] - k.j[h + 2];
      float reach = (THIGH + SHIN - .0012f) * sc;
      float gap = v.y - sqrtf(std::max(.01f, reach * reach - dot(flat(v), flat(v)))) - lower;
      lower += std::max(0.f, gap);
    }
    for (int j : {J_PELVIS, J_HIPL, J_HIPR, J_CHEST, J_NECK, J_HEAD, J_LOOK, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR})
      k.j[j].y -= std::min(lower, .09f * sc);
    float rise = 0;
    for (int q = 0; q < 2; q++) {
      int h = q ? J_HIPR : J_HIPL;
      vec3 was = k.j[h + 2];
      k.j[h + 1] = ik2(k.j[h], k.j[h + 2], THIGH * sc, SHIN * sc, pole[q]);
      // Near full extension even a small change of reach can snap the
      // knee. Limit its swing, letting the shoe follow the shin.
      const vec3 delta = k.j[h + 1] - n.p - knee[q];
      const float step = dt * 4.85f * sc;
      if (!reset && dot(delta, delta) > step * step) {
        // On the sphere about the hip, part of that distance is already
        // spent following the hip. Use the rest to turn the thigh.
        const float thigh = THIGH * sc;
        const vec3 prev = n.p + knee[q] - k.j[h], dir = (k.j[h+1] - k.j[h]) / thigh;
        const float radius = std::max(.001f,len(prev)), radial = radius-thigh;
        const float chord = sqrtf(std::max(0.f,step*step-radial*radial)/(radius*thigh));
        const vec3 axis = prev/radius, travel = dir-axis;
        k.j[h+1] = k.j[h] + norm(axis + travel*sat(chord/std::max(.0001f,len(travel))))*thigh;
        k.j[h + 2] = k.j[h + 1] + norm(was - k.j[h + 1]) * (SHIN * sc);
        rise = std::max(rise, was.y - k.j[h + 2].y - foot[q].lift);
      }
      knee[q] = k.j[h + 1] - n.p;
      k.j[q ? J_TOER : J_TOEL] += k.j[h + 2] - was;
      k.j[q ? J_SOR : J_SOL] += k.j[h + 2] - was;
    }
    if (rise > 0) {
      for (auto &p : k.j) p.y += rise;
      for (vec3 &p : knee) p.y += rise;
    }
  }
};
struct Shown {
  NpcS n;
  Look l;
  int action = 0;
  Skel sample{};
  int rig = -1;
  bool keepPace = false;
  float rigTime = 0;
  Footwork feet;
  int gesture = -1;
};
static std::vector<Shown> gShown;  // a line-up for pictures, see "folk" in linux/play.inc; empty in play

// Somebody a long way off: a coat, four sticks and a hat, a third of the work of drawPerson's coarsest level.
static void drawFar(MB &b, const Skel &s, const Look &L) {
  const vec3 *j = s.j;
  const vec3 up = norm(j[J_CHEST] - j[J_PELVIS]), hr = norm(j[J_HIPR] - j[J_HIPL]), sr = norm(j[J_SHR] - j[J_SHL]), f = norm(cross(up, hr)),
             T = L.top * std::min(1.f, .62f / std::max(L.top.x, std::max(L.top.y, L.top.z)));
  const float w = L.bulk * (L.topT == 0 ? 1 : 1.1f);
  const bool longs = L.topT == 3 || L.skirt, bare = L.wear & WR_SHORTS;
  vec3 lo = j[J_PELVIS] - up * (longs ? .50f : .14f), c = L.wear & WR_VEST ? vec3{.80f, .30f, .04f} : T, leg = legColour(L),
       arm = L.topT == 0 && !L.longS ? L.skin : T;
  Ring r[] = {{lo, f * (.13f * w), hr * (.185f * w), L.skirt && L.topT != 3 ? L.pants : c * .85f, M_CLOTH},
              {j[J_PELVIS] + up * .13f, f * (.115f * w), hr * (.165f * w), c, M_CLOTH},
              {j[J_CHEST] + up * .02f, f * (.125f * w), sr * (.20f * w), c, M_CLOTH},
              {j[J_NECK] - up * .01f, f * .055f, sr * .075f, c * .9f, M_CLOTH}};
  b.loft(r, 4, 5);
  for (int q = 0; q < 2; q++) {
    int h = q ? J_HIPR : J_HIPL, a = q ? J_SHR : J_SHL;
    b.st = S(leg, M_CLOTH, .9f);
    b.cyl(j[h], j[h + 1], .085f, .068f, 4, false);
    b.st = S(bare ? L.skin : leg, M_CLOTH, .9f);
    b.cyl(j[h + 1], j[h + 2], .066f, .054f, 4, false);
    b.st = S(L.shoe, M_CLOTH, .7f);
    b.cyl(j[h + 2] - vec3{0, .035f, 0}, j[q ? J_TOER : J_TOEL], .050f, .030f, 3, false);
    b.st = S(T, M_CLOTH, .9f);
    b.cyl(j[a], j[a + 1], .056f * w, .050f * w, 3, false);
    b.st = S(arm, M_CLOTH, .9f);
    b.cyl(j[a + 1], j[a + 2], .048f, .036f, 3, false);
  }
  vec3 fw = norm(j[J_LOOK] - j[J_HEAD]);
  b.st = S(L.skin, M_FLESH, .55f);
  b.ball(j[J_HEAD] + fw * .012f, {.088f, .122f, .088f}, 5, 4);
  b.st = S(L.hatT ? L.hat : L.hair, M_CLOTH, .9f);
  b.ball(j[J_HEAD] - fw * .025f + vec3{0, .045f, 0}, {.098f, .100f, .098f}, 5, 3);
  if (L.bag == 1) {
    b.st = S(L.bagC, M_CLOTH, .9f);
    b.box(j[J_CHEST] - f * .19f - up * .06f, {.09f, .19f, .09f});
  }
}
static vec3 petCoat(int id) {
  static const unsigned c[] = {0x8a5c34, 0x2a2420, 0xb09468, 0xc8bca8, 0x5a4030, 0xa8743c};
  return rgb(c[(unsigned)id % 6]);
}
static float petSize(int id) {
  static const float s[] = {1.f, .92f, .55f, .62f, 1.12f, .5f};
  return s[(unsigned)id * 7 % 6];
}

static int heldBy(const NpcS &n, const Look &L) { return L.hold == 1 && (n.hold == HD_CALL || n.hold == HD_TEXT) ? HD_NONE : n.hold; }  // nobody has a second phone
static Skel personSkel(const NpcS &n, const Look &L, const Snap &s, bool nearFeet = false) {
  if (n.hold == HD_DIVE) return clipSkel(n.p, n.yaw, CL_ROLL, n.a, L);
  Skel k = npcSkel(n, L, s, nearFeet && n.hold != HD_RIDE);
  if (n.pose == PK_SIT && (recordedWalk.on || n.a >= 1))
    for (int h : {(int)J_HIPL, (int)J_HIPR}) {
      float g = W.ground(k.j[h + 2].x, k.j[h + 2].z, n.p.y).y + (recordedWalk.on ? ANKLE * L.scale : .085f) - k.j[h + 2].y;
      if (g > .005f && g < .5f) {
        for (int q : {h + 2, (int)(h == J_HIPL ? J_TOEL : J_TOER), (int)(h == J_HIPL ? J_SOL : J_SOR)}) k.j[q].y += g;
        k.j[h + 1] = ik2(k.j[h], k.j[h + 2], THIGH * L.scale, SHIN * L.scale, yawDir(n.yaw) + vec3{0, .3f, 0});
      }  // feet up on a step
    }
  if (n.pose == PK_SIT && n.a < 1) {
    const bool front = recordedWalk.on && n.b >= 0;
    vec3 f = yawDir(n.yaw), g = n.p + f * ((n.b < 0 ? -.55f : .55f) * (front ? 1 : 1 - n.a));
    g.y = std::max(W.ground(g.x, g.z, n.p.y + .05f).y, n.p.y - .52f);
    const Skel stand = walkSkel(g, n.yaw, n.phase, 0, 0, 0, false, L, n.id), seat = k;
    float t = smooth(0, 1, n.a);
    k = blendSkel(stand, seat, t);
    if (!front) return k;  // picnic tables are approached from behind
    // Bend forward as the weight comes off the seat. Set each foot
    // separately, then bend the knees to reach it throughout the descent.
    const vec3 up{0, 1, 0}, right = cross(f, up);
    quat lean = qaxis(right, -.43f * sinf(t * PI));
    vec3 hip = k.j[J_PELVIS];
    for (int j : {J_CHEST, J_NECK, J_HEAD, J_LOOK, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR})
      k.j[j] = hip + qrot(lean, k.j[j] - hip);
    for (int q = 0; q < 2; q++) {
      int h = q ? J_HIPR : J_HIPL;
      float a = q ? smooth(.27f, .65f, n.a) : smooth(0, .32f, n.a);
      vec3 lift = up * (.035f * sinf(PI * a));
      const vec3 pole = k.j[h + 1] - (k.j[h] + k.j[h + 2]) * .5f;
      for (int j : {h + 2, (int)(q ? J_TOER : J_TOEL), (int)(q ? J_SOR : J_SOL)})
        k.j[j] = lerp(stand.j[j], seat.j[j], a) + lift;
      vec3 was = k.j[h + 2];
      k.j[h + 1] = ik2(k.j[h], k.j[h + 2], THIGH * L.scale, SHIN * L.scale, pole);
      k.j[q ? J_TOER : J_TOEL] += k.j[h + 2] - was;
      k.j[q ? J_SOR : J_SOL] += k.j[h + 2] - was;
      // Sweep around the knee before resting the hand on the lap.
      int arm = q ? J_SHR : J_SHL;
      vec3 &hand = k.j[arm + 2], start = hand;
      hand += (right * (q ? .10f : -.10f) + up * .096f) * (sinf(PI * t) * L.scale);
      k.j[arm + 1] = ik2(k.j[arm], hand, UARM * L.scale, FARM * L.scale, k.j[arm + 1] - (k.j[arm] + start) * .5f);
      k.j[q ? J_PMR : J_PML] += hand - start;
    }
    // Keep following the same gesture or held object as the weight shifts.
  }
  if (n.pose == PK_RAGDOLL || n.pose == PK_FALLEN || n.pose == PK_COWER || n.pose == PK_PUNCH || n.pose == PK_HANDSUP || n.pose == PK_AIM) return k;
  const vec3 F = yawDir(n.yaw), U{0, 1, 0}, Rt{-F.z, 0, F.x};
  vec3 *j = k.j;
  const float sc = L.scale, t0 = s.t;
  const int id = n.id;
  const bool left = n.kit & KT_LEFT;
  const float S0 = left ? -1.f : 1.f;
  bool moved_ = false;
  auto reach = [&](int q, vec3 h, float w, vec3 pole, vec3 palm) {
    moved_ = true;
    if (w > .05f) k.hid &= ~(1 << q);
    int a = q ? J_SHR : J_SHL;
    vec3 e = lerp(j[a + 2], h, w);
    j[a + 1] = ik2(j[a], e, UARM * sc, FARM * sc, pole);
    int pm = q ? J_PMR : J_PML;
    j[pm] = lerp(j[pm] - j[a + 2] + e, e + palm, w);
    j[a + 2] = e;
  };
  const int fr = left ? 0 : 1;
  vec3 lk = norm(j[J_LOOK] - j[J_HEAD]);
  if (fabsf(n.gaze) > .01f) lk = qrot(qaxis(U, -n.gaze), lk);
  const vec3 ch = j[J_CHEST], hd = j[J_HEAD];
  float w = smooth(0, 1, n.phone);
  const vec3 out = Rt * S0;
  if (w > .01f) switch (heldBy(n, L)) {
      case HD_CALL:
      case HD_BOOTH:
        reach(fr, hd + callAt(out, F) * sc, w, callElbow(out, F), out * -.07f);
        break;
      case HD_TEXT:
        reach(fr, ch + F * .25f - U * .05f + out * .05f, w, out * .5f - U, norm(U * .65f - F * .75f) * .072f);  // the screen in his palm looks at him
        lk = lerp(lk, norm(F * .75f - U * .7f), w);
        break;
      case HD_EAT: {
        float u = fmodf(t0 * .30f + id * .61f, 1.f), up = smooth(0, .18f, u) * smooth(.45f, .32f, u);
        reach(fr, lerp(ch + F * .24f + out * .08f - U * .14f, hd + F * .135f - U * .08f, up), w, out * .6f - U, F * -.05f + U * -.05f);
        break;
      }
      case HD_CAMERA:
        for (int q = 0; q < 2; q++) {
          const vec3 side = q ? Rt : -Rt;
          reach(q, hd + (F * .207f - U * .12f + side * .096f) * sc, w, side * .48f - U, side * -.07f);
        }
        lk = lerp(lk, norm(F - U*.10f), w);
        break;
      case HD_PAPER:
      case HD_MAP: {
        vec3 c = ch + F * .34f + U * (n.pose == PK_SIT ? .02f : .06f);
        for (int q = 0; q < 2; q++) {
          if ((!q && L.hold) || (q && left)) continue;
          float z = q ? 1.f : -1.f;
          reach(q, c + Rt * (z * .25f), w, Rt * z * .8f - U, Rt * (z * -.03f) + U * .07f);
        }
        lk = lerp(lk, norm(F * .8f - U * .45f), w * .9f);
        break;
      }
      case HD_HAIL:
        reach(fr, j[fr ? J_SHR : J_SHL] + U * (.46f + .03f * sinf(t0 * 5 + id)) + F * .20f + out * .06f, w, out + F * .2f, F * .07f);
        break;
      case HD_POINT:
        reach(fr, j[fr ? J_SHR : J_SHL] + yawDir(n.yaw + n.gaze) * .52f + U * .10f, w, out - U * .4f, U * -.07f);
        break;
      case HD_FOLD:
        for (int q = 0; q < 2; q++) reach(q, ch + (foldAt(q, {}, Rt, F, girthOf(L))) * sc, w, Rt * (q ? 1.2f : -1.2f) - U - F * .2f, q ? F * -.068f - U * .015f : F * -.065f - U * .02f);
        moved_ = false;
        break;
      case HD_TONGS: {
        float a = t0 * 1.4f + id;
        for (int q = 0; q < 2; q++) {
          float z = q ? 1.f : -1.f;
          reach(q, ch + F * (.36f + .05f * sinf(a * (q ? 1.f : .7f))) + Rt * (z * .15f + .06f * sinf(a * .6f)) - U * (.26f - .03f * sinf(a * 2.1f)), w,
                Rt * z * .8f - U, U * -.07f);
        }
        lk = lerp(lk, norm(F * .8f - U * .5f), w * .5f * (1 + sinf(a * .3f)));
        break;
      }
      case HD_LIMP: {
        float d = .5f + .5f * sinf(n.phase);
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR})
          j[q] += (F * .10f - U * (.05f + .03f * d) + out * .03f) * w;
        reach(fr, j[left ? J_HIPL : J_HIPR] + out * .11f + F * .06f + U * .06f, w, out - F * .4f, out * -.07f);
        lk = norm(lk - U * .35f);
        break;
      }
      case HD_RIDE: {  // both hands on the bar beside the opening
        const vec3 bar = n.p + F * .24f + Rt * (n.b * .23f);
        for (int q = 0; q < 2; q++) reach(q, bar + U * (q == (n.b > 0) ? 1.52f : 1.22f), w, Rt * (q ? .8f : -.8f) - U, F * .06f);
        break;
      }
      case HD_HOSE: {
        const vec3 d = F * cosf(n.a) + U * sinf(n.a), g = j[J_CHEST] + F * .34f + Rt * .12f - U * .10f;
        const vec3 back = F * -.05f;  // he leans into it
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR}) j[q] = j[q] - back * w;
        reach(1, g - d * .02f, w, Rt * .6f - U, Rt * -.06f), reach(0, g + d * .24f - Rt * .02f, w, Rt * -.7f - U * .6f, U * .06f);
        lk = norm(F + U * (n.a * .5f - .05f));
        break;
      }
      case HD_REACH:
      case HD_BAG:
      case HD_BAGS:
      case HD_CAN:
      case HD_GREEN:
      case HD_TINS:
      case HD_PAPERS:
      case HD_CAN0:
      case HD_BLUE0: {
        const float stoop = sat(n.a), up = sat(n.b);
        const vec3 c = j[J_PELVIS], sink = U * (-.20f * stoop) - F * (.10f * stoop);
        const quat bend = qaxis(Rt, -.95f * stoop + .10f * up);
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR}) j[q] = c + qrot(bend, j[q] - c) + sink;
        for (int q : {J_PELVIS, J_HIPL, J_HIPR}) j[q] += sink;
        for (int h : {(int)J_HIPL, (int)J_HIPR}) j[h + 1] = ik2(j[h], j[h + 2], THIGH * sc, SHIN * sc, F + U * .2f);
        lk = norm(lk - U * (.7f * stoop));
        const bool sack = n.hold == HD_BAG || n.hold == HD_BAGS;
        for (int q = 0; q < 2; q++) {
          const float z = q ? 1.f : -1.f;
          if (n.hold == HD_BAG && !q && up < .05f && stoop < .05f) continue;  // one in the right hand
          const vec3 sh = j[q ? J_SHR : J_SHL];
          const vec3 h = sack ? sh + Rt * (z * .10f) + F * (.04f + .46f * up + .12f * stoop) - U * (.50f - .42f * up)
                              : (j[J_SHL] + j[J_SHR]) * .5f + Rt * (z * .24f) + F * (.34f + .14f * up) - U * (.34f + .16f * stoop - .26f * up);
          reach(q, h, w, Rt * (z * .7f) - U, sack ? U * -.07f : Rt * (z * -.06f));
        }
        break;
      }
      case HD_NOD: {
        float t = t0 * TAU * 1.5f, nod = .5f + .5f * cosf(t), sw = sinf(t * .5f) * .022f;
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR}) j[q] += Rt * (sw * w);
        lk = norm(lk - U * (.25f * nod * w));
        j[J_HEAD] += (F * .018f - U * .010f) * (nod * w);
        break;
      }
      case HD_DANCE: {  // two-step on the beat, arms by style
        float t = t0 * TAU * 1.5f * .5f, b = sinf(t), dip = fabsf(cosf(t));
        int kind = (int)(n.b + .5f);
        vec3 mv = Rt * (.085f * b * w) - U * (.06f * dip * w);
        for (int q : {J_PELVIS, J_HIPL, J_HIPR}) j[q] += mv;
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR}) j[q] += mv * 1.25f + F * (.03f * sinf(t * 2) * w);
        for (int q = 0; q < 2; q++) {
          int h = q ? J_HIPR : J_HIPL, an = h + 2;
          float z = q ? 1.f : -1.f, lift = std::max(0.f, z * -b) * .10f * w;
          vec3 d = Rt * (z * .05f * w) + F * (.10f * z * b * w) + U * lift;
          j[an] += d;
          j[q ? J_TOER : J_TOEL] += d;
          j[q ? J_SOR : J_SOL] += d;
          j[h + 1] = ik2(j[h], j[an], THIGH * sc, SHIN * sc, F + Rt * (z * .35f));
        }
        for (int q = 0; q < 2; q++) {
          float z = q ? 1.f : -1.f, a = t * 2 + (q ? 0 : PI);
          vec3 sh = j[q ? J_SHR : J_SHL], h = kind == 0   ? sh + F * (.30f + .08f * sinf(a)) + U * (-.10f + .16f * cosf(a)) + Rt * (z * .08f)
                                              : kind == 1 ? sh + U * (.36f + .10f * sinf(a)) + Rt * (z * .20f) + F * .10f
                                                          : sh + Rt * (z * (.40f + .06f * b)) + U * (.10f * sinf(t + z)) + F * (.12f * b * z);
          reach(q, h, w, Rt * z - U * (kind == 1 ? -.2f : .6f), U * -.06f);
        }
        break;
      }
      default:
        break;
    }
  if (n.talk > .01f && recordedActions.active() && !n.hold && !n.kit && !n.item && !L.hold && !L.bag && n.speed < 1.85f &&
      n.react < .1f && n.cheer < .1f && n.clap < .05f) {
    // Follow the recorded gestures with free hands. The game still decides
    // who has the floor and where the speaker looks.
    using W = RecordedWalk;
    auto speak = recordedActions.sample(2, L.fem, t0 + (id % 113) * 1.71f);
    auto axis = [&](int i) { vec3 v = speak.v[i]; return F * v.x + U * v.y + Rt * v.z; };
    float weight = n.talk * smooth(1.85f, .5f, n.speed);
    for (int q = 0; q < 2; q++) {
      vec3 u = axis(W::ARM + q * W::SIDE), v = axis(W::FOREARM + q * W::SIDE);
      vec3 reachAt = j[q ? J_SHR : J_SHL] + (u * UARM + v * FARM) * sc;
      if (n.pose == PK_SIT) reachAt.y = lerp(reachAt.y, std::max(reachAt.y, j[J_PELVIS].y + .17f * sc), smooth(0, .8f, n.a));
      int sh = q ? J_SHR : J_SHL;
      vec3 pole = j[sh + 1] - (j[sh] + j[sh + 2]) * .5f;
      reach(q, reachAt, weight, lerp(pole, (u - v) * .13f, weight), axis(W::PALM + q * W::SIDE) * (.07f * sc));
    }
    lk = norm(lerp(lk, axis(W::GAZE), .32f * weight));
  } else if (n.talk > .05f && n.hold != HD_PAPER && n.hold != HD_CAMERA) {
    float t = t0 * 2.3f + id;
    for (int q = 0; q < 2; q++) {
      if ((q == fr && w > .3f) || (!q && L.hold) || (q && left)) continue;
      float z = q ? 1.f : -1.f, e = n.talk * smooth(-.2f, .5f, sinf(t * (q ? 1.f : .8f) + (q ? 0 : 2)));
      int a = q ? J_SHR : J_SHL;
      reach(q, j[a] + F * (.30f + .05f * sinf(t * 2.1f)) + U * (-.20f + .10f * sinf(t * 1.7f + q)) - Rt * (z * .04f), e * .9f, Rt * z * .6f - U, U * .07f);
    }
    lk = norm(lk + U * (.09f * n.talk * sinf(t * 2.7f)));
  }
  if (n.clap > .02f && n.cheer < .3f && !left && !L.hold) {
    float e = smooth(0, .3f, n.clap), g = .03f + .08f * fabsf(sinf(t0 * 13 + id * 2));
    vec3 c = ch + F * .32f + U * .02f;
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      reach(q, c + Rt * (z * g), e, Rt * (z * .8f) - U, Rt * (z * -.07f));
    }
  }
  if (n.cheer > .04f && n.react < .5f && w < .5f) {
    float e = smooth(0, .3f, n.cheer), t = t0 * 9 + id * 1.9f;
    int kind = id % 3;
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      if ((kind == 1 && !q) || (q && left) || (!q && L.hold)) continue;
      vec3 h = kind == 2 ? hd + U * .10f + Rt * (z * .13f) - F * .02f
                         : j[q ? J_SHR : J_SHL] + U * (.40f + .11f * sinf(t + q * kind * 2.f)) + Rt * (z * .13f) + F * .12f;
      reach(q, h, e, Rt * z + F * .3f - U * (kind == 2 ? -.3f : .4f), F * .06f);
    }
  }  // both arms up, one fist pumping, or hands on the head in disbelief
  if (n.kit & KT_UMBRELLA)
    reach(fr, ch + F * .20f + out * .13f - U * .06f, 1, out * .6f - U, out * -.08f);
  if ((n.kit & KT_DOG) && !(n.kit & KT_UMBRELLA && left)) {
    vec3 d = norm(n.pet - n.p);
    reach(0, j[J_HIPL] - Rt * .12f + d * .16f + U * .05f, 1, -F - U * .4f - Rt * .4f, Rt * .07f);
  }
  j[J_LOOK] = j[J_HEAD] + norm(lk) * (.2f * sc);
  if (n.lean && (n.pose == PK_NONE || n.pose == PK_RUN))  // the body goes ahead of the feet when he sets off and stays behind when he stops
    for (int q = 0; q < J_N; q++)
      if (q != J_ANL && q != J_ANR && q != J_TOEL && q != J_TOER && q != J_SOL && q != J_SOR) j[q] += F * (n.lean * .00075f * smooth(.1f, 1.7f, j[q].y - n.p.y));
  if (moved_) clearArms(k, L);
  return k;
}

// Feet on kerbs, stairs and slopes: each stands on the ground under it. The ground is taken a little before and behind as well, so a foot rises to the next step before it is there.
static void footing(Skel &k, const NpcS &n, const Look &L, bool fine) {
  if ((n.pose != PK_NONE && n.pose != PK_RUN) || n.hold == HD_RIDE) return;  // RIDE: on the step of a truck
  const vec3 F = yawDir(n.yaw);
  float d[2], most = 0;
  for (int q = 0; q < 2; q++) {
    const vec3 a = k.j[q ? J_ANR : J_ANL] + F * .05f;
    const auto at = [&](float o) { return clampf(W.ground(a.x + F.x * o, a.z + F.z * o, n.p.y + .3f).y - n.p.y, -.24f, .24f); };
    d[q] = fine ? (at(-.10f) + at(0) + at(.10f)) / 3 : (at(-.06f) + at(.06f)) / 2;
    most = std::max(most, fabsf(d[q]));
  }
  if (most < .012f) return;
  const float low = std::min(0.f, std::max(d[0], d[1])) + std::min(0.f, std::min(d[0], d[1])) * .5f;  // no leg grows
  for (vec3 &p : k.j) p.y += low;
  for (int q = 0; q < 2; q++) {
    const int h = q ? J_HIPR : J_HIPL, to = q ? J_TOER : J_TOEL, so = q ? J_SOR : J_SOL;
    const vec3 pole = k.j[h + 1] - (k.j[h] + k.j[h + 2]) * .5f + F * .05f, was = k.j[h + 2];
    k.j[h + 2].y += d[q] - low;
    k.j[h + 1] = ik2(k.j[h], k.j[h + 2], THIGH * L.scale, SHIN * L.scale, pole);
    const vec3 by = k.j[h + 2] - was;
    k.j[to] += by, k.j[so] += by;
  }
}
// Where his eyes are: on the player when he is close, on whom he talks to, else about.
static void eyesOf(const NpcS &n, const Skel &k, const Snap &s, bool inside = false) {
  const vec3 hd = k.j[J_HEAD], f = k.j[J_LOOK] - hd, to = s.sk.j[J_HEAD] - hd;
  const vec2 e = darting(s.t, n.id);
  gFace.side = e.x, gFace.up = e.y, gFace.talk = n.talk;
  // Reuse the action in the snapshot so that the fingers also move in a replay.
  HandNow &hand = gFace.hands[n.kit & KT_LEFT ? 0 : 1];
  const float w = smooth(.08f, .85f, n.phone);
  if (n.pose == PK_HANDSUP) gFace.hands[0] = gFace.hands[1] = {HP_SPREAD, .96f};
  else if (n.pose == PK_NONE || n.pose == PK_SIT) switch (n.hold) {
    case HD_CALL:
    case HD_TEXT: hand = {HP_MOBILE, w}; break;
    case HD_BOOTH: hand = {HP_HANDLE, w}; break;
    case HD_POINT: hand = {HP_POINT, w}; break;
    case HD_HAIL: hand = {HP_SPREAD, w}; break;
    case HD_FOLD:
      gFace.hands[0] = {HP_SPREAD, .43f * w};
      gFace.hands[1] = {HP_SPREAD, .19f * w};
      break;
    case HD_CAMERA: gFace.hands[0] = gFace.hands[1] = {HP_SHUTTER, w}; break;
  }
  const vec3 forward = norm(f), right = norm(cross(forward, hd - k.j[J_NECK])), up = cross(right, forward);
  vec3 target = to;
  const bool text = n.hold == HD_TEXT && w > .6f;
  if (text) {
    const int q = n.kit & KT_LEFT ? 0 : 1;
    target = xform(BodyKit::palm(k, q), {0, -.088f, q ? -.031f : .031f}) - hd;
  }
  const float d = len(target);
  if (text || (d > .3f && d < 6 && dot(target, forward) > .83f*d && fmodf(s.t * .13f + n.id * .37f, 1) < .6f)) {
    const vec3 aim = norm(target);
    gFace.side = clampf(3.1f * dot(aim, right), -1, 1);
    gFace.up = clampf(5.2f * dot(aim, up), -1, 1);
  }
  if (!inside) {
    const vec3 sun = gEnv.sunAt(gEnv.day, gEnv.hour);
    gFace.glare = smooth(.02f, .22f, sun.y) * smooth(.30f, .94f, dot(sun,forward)) * (1 - sat(gEnv.cloud));
    gFace.cold = smooth(2, -14, gEnv.temp);
  }
  gFace.fear = n.pose == PK_COWER || n.pose == PK_HANDSUP ? 1.f : sat(n.react);
  gFace.joy = sat(n.cheer + n.clap);
}

static void dog(MB &b, const NpcS &n, bool fine) {
  const int id = n.id;
  const float s = petSize(id), ph = n.petPh;
  const vec3 c = petCoat(id), dk = c * .7f;
  const bool small = s < .7f;
  b.X = mAt(n.pet, n.petYaw) * mQuat({0, 0, 0, 1});
  for (int k = 0; k < 12; k++) b.X.m[k] *= s;
  auto G = [&](float x, float y, float h, float w, vec3 col) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, col, M_CLOTH, .9f}; };
  const int seg = fine ? 9 : 5;
  float bob = .008f * sinf(ph * 2), nod = .02f * sinf(ph);
  Ring body[] = {G(-.33f, .46f + bob, .03f, .04f, dk),  G(-.29f, .455f + bob, .085f, .075f, c), G(-.10f, .45f + bob, .09f, .085f, c),
                 G(.12f, .445f - bob, .115f, .095f, c), G(.26f, .475f - bob, .095f, .080f, c),  G(.36f, .56f - bob + nod * .4f, .070f, .055f, c)};
  b.loft(body, 6, seg);
  float hy = .64f - bob + nod;
  Ring head[] = {G(.34f, hy, .05f, .05f, c), G(.40f, hy + .01f, .072f, .064f, c), G(.47f, hy, .062f, .055f, c),
                 G(.51f, hy - .025f, .036f, .036f, small ? c : dk), G(.60f, hy - .035f, .028f, .028f, dk)};
  b.loft(head, 5, seg);
  if (fine) {
    b.st = S(0x141210, M_PLAIN, .3f);
    b.ball({.61f, hy - .02f, 0}, {.014f, .012f, .014f}, 6, 4);
    for (float z : {-.036f, .036f}) b.ball({.485f, hy + .03f, z}, {.009f, .009f, .007f}, 5, 4);
  }
  for (float z : {-1.f, 1.f}) {
    b.st = S(dk, M_CLOTH, .9f);
    vec3 r{.39f, hy + .06f, z * .045f};
    if (id & 1)
      b.quad(r, r + vec3{.05f, 0, z * .012f}, r + vec3{.035f, -.10f, z * .035f}, r + vec3{-.01f, -.08f, z * .03f});
    else
      b.cyl(r - vec3{0, .02f, 0}, r + vec3{-.012f, .075f, z * .012f}, .024f, .003f, 4, false);
  }
  for (int q = 0; q < 4; q++) {
    bool front = q < 2;
    float z = q & 1 ? .055f : -.055f, a = ph + (q == 0 || q == 3 ? 0 : PI), x = front ? .23f : -.24f, sw = sinf(a) * .11f, up = std::max(0.f, cosf(a)) * .05f;
    b.st = S(c * .92f, M_CLOTH, .9f);
    vec3 h{x, .42f, z}, f{x + sw, .02f + up, z}, k{x + sw * .5f + (front ? .015f : -.045f), .22f + up * .5f, z};
    b.cyl(h, k, .042f, .026f, fine ? 6 : 4, false);
    b.cyl(k, f, .026f, .018f, fine ? 6 : 4, false);
    if (fine) b.box(f + vec3{.012f, -.005f, 0}, {.028f, .014f, .019f});
  }
  b.st = S(c, M_CLOTH, .9f);
  float wag = sinf(ph * .9f + n.phase * 3) * .06f;
  b.cyl({-.32f, .49f, 0}, {-.46f, .60f, wag}, .022f, .010f, 5, false);
  b.st = S(0xa02a20, M_CLOTH, .6f);
  b.cyl({.315f, .53f, 0}, {.345f, .57f, 0}, .078f, .072f, 8, false);
  b.X = mat4();
}
static void leash(MB &b, vec3 a, vec3 c) {
  b.st = S(0x7a2420, M_CLOTH, .7f);
  vec3 p = a;
  const float L = len(c - a), sag = std::max(0.f, 1.35f - L) * .3f + .03f;
  for (int i = 1; i <= 5; i++) {
    float t = i / 5.f;
    vec3 q = lerp(a, c, t) - vec3{0, sag * 4 * t * (1 - t), 0};
    b.cyl(p, q, .006f, .006f, 3, false);
    p = q;
  }
}

// A tourist carries the same camera by its strap or in both hands.
static void touristCamera(MB &b, const Skel &k, const Look &L, vec3 F, vec3 U, float lift, bool fine, bool flash) {
  const mat4 was = b.X;
  const vec3 *j = k.j;
  const float sc = L.scale;
  const vec3 up = norm(j[J_NECK]-j[J_CHEST]), side = norm(j[J_SHR]-j[J_SHL]), front = norm(cross(up,side));
  const float depth = .143f*L.bulk + .045f*L.belly + (L.topT ? .035f : .019f);
  const vec3 rest = j[J_CHEST] + (front*depth-up*.124f)*sc;
  float half = .065f;
  vec3 at = rest, x = norm(front-up*.21f), z = side;
  if (lift > 0) {
    const mat4 l = BodyKit::palm(k, 0), r = BodyKit::palm(k, 1);
    const vec3 a = xform(l, vec3{.030f, -.088f, .027f} * sc), d = xform(r, vec3{.030f, -.088f, -.027f} * sc);
    const vec3 aim = norm(F * .7f + xdir(l, {-1,0,0}) + xdir(r, {-1,0,0}));
    x = norm(lerp(x,aim,lift));
    z = norm(lerp(z,norm(cross(x,U)+(d-a)*4.f),lift));
    at = lerp(rest,(a+d)*.5f,lift);
    half = lerp(half,clampf(len(d-a)*.5f,.060f,.076f),lift);
  }
  if (L.wear & WR_CAMERA) {
    b.st = S(0x222329, M_CLOTH, .8f);
    for (float s : {-1.f,1.f}) {
      const vec3 neck = j[J_NECK] + side*(s*.072f*sc) - up*(.012f*sc);
      const vec3 end = at + z*(s*half) + up*.018f;
      const vec3 bend = front*(.052f+.024f*lift)-up*(.114f*lift)+side*(.009f*s);
      vec3 last = neck;
      for (int i=1; i<=5; ++i) {
        const float t = .2f*i;
        const vec3 here = lerp(neck,end,t) + bend*(4*t*(1-t)*sc);
        b.cyl(last, here, .0045f,.0045f,4,false);
        last = here;
      }
    }
  }
  b.X = BodyKit::fr(x, norm(cross(z,x)), norm(projPlane(z,x)), at);
  b.st = S(0x26272a, M_PLAIN, .46f);
  if (fine) b.roundBox({}, {.015f, .031f, half}, .004f);
  else b.box({}, {.015f, .031f, half});
  b.st = S(0x131518, M_RUBBER, .66f);
  b.box({0, .034f, -.003f}, {.019f,.007f,.019f});
  b.cyl({.014f,0,0}, {.068f,0,0}, .030f, .032f, fine ? 20 : 9);
  if (fine) {
    b.st = S(0x646567, M_METAL, .32f, 0, .7f);
    b.box({0,.027f,0}, {.0154f,.002f,half});
    b.cyl({.015f,0,0}, {.021f,0,0}, .0315f,.0315f,20,false);
    b.cyl({0,.031f,half-.018f}, {0,.037f,half-.018f}, .007f,.006f,12);
    b.st = S(0x38393d, M_PLAIN, .41f);
    b.cyl({0,.031f,-half+.019f}, {0,.036f,-half+.019f}, .010f,.010f,14);
    for (int i=0; i<5; ++i) {
      const float t = .029f + i * .004f;
      b.cyl({t,0,0}, {t+.002f,0,0}, .0325f,.0325f,18,false);
    }
    b.roundBox({-.016f, .032f, -.003f}, {.007f,.009f,.013f}, .003f);
    b.st = S(0x080c10, M_PLAIN, .16f);
    b.box({-.0155f,-.004f,-.002f}, {.001f,.022f,.034f});
    b.box({-.023f,.032f,-.003f}, {.001f,.006f,.01f});
    b.cyl({.068f,0,0}, {.069f,0,0}, .027f,.027f,20);
  }
  b.st = S(0x152530, M_PLAIN, .10f, .05f);
  b.cyl({.069f,0,0}, {.070f,0,0}, .022f,.021f, fine ? 18 : 9);
  if (fine) {
    b.st = S(0x080c11, M_PLAIN, .15f);
    b.cyl({.070f,0,0}, {.0707f,0,0}, .017f,.014f,18);
    b.st = S(0x302339, M_PLAIN, .12f, .03f);
    b.cyl({.0707f,0,0}, {.071f,0,0}, .012f,.011f,16);
    b.st = S(0x06060a, M_PLAIN, .16f);
    b.cyl({.071f,0,0}, {.0715f,0,0}, .007f,.006f,9);
    b.st = S(0x869eb2, M_PLAIN, .15f);
    b.cyl({.070f,.009f,-.008f}, {.072f,.009f,-.008f}, .002f,.002f,8);
  }
  b.st = flash ? S(0xffffff, M_GLOW, .5f, 9) : S(0xbcbdbc, M_PLAIN, .26f);
  b.box({.019f,.035f,-.003f}, {.001f,.004f,.012f});
  b.X = was;
}

// What n has in his hands. k is his skeleton after personSkel.
static void carry(MB &b, const NpcS &n, const Look &L, const Skel &k, const Snap &s, bool fine) {
  const vec3 F = yawDir(n.yaw), U{0, 1, 0}, Rt{-F.z, 0, F.x}, *j = k.j;
  const bool left = n.kit & KT_LEFT;
  const int ha = left ? J_HAL : J_HAR;
  const float S0 = left ? -1.f : 1.f;
  const bool up = n.pose == PK_NONE || n.pose == PK_SIT;
  if (n.pose == PK_SIT && n.b == -2 && n.a > .5f) {  // a tray on his half of the table
    MB tray(b.out);
    tray.X = mAt(n.p + F * .46f + U * .31f, n.yaw);
    tray.st = Kit::insideMall(n.id % 3 ? 0x5b2633 : 0x425466);
    tray.box({}, {.164f, .009f, .236f});
    tray.st = Kit::insideMall(0xf5ebd4);
    tray.box({0, .012f, -.07f}, {.142f, .004f, .133f});
    tray.cyl({.068f, .01f, .15f}, {.068f, .158f, .15f}, .041f, .056f, 8);
    tray.cyl({0, .017f, -.05f}, {0, .067f, -.05f}, .069f, .096f, 8);
    tray.st = Kit::insideMall(n.id % 2 ? 0xce8737 : 0x93a543);
    tray.cyl({0, .067f, -.05f}, {0, .082f, -.05f}, .087f, .065f, 8);
    tray.st = Kit::insideMall(0x9e2427);
    tray.cyl({.068f, .159f, .15f}, {.068f, .17f, .15f}, .06f, .058f, 8);
    if (fine) tray.cyl({.068f, .17f, .15f}, {.044f, .235f, .14f}, .004f, .004f, 4);
  }
  const bool shooting = up && heldBy(n,L) == HD_CAMERA;
  if ((shooting && n.phone > .5f) || (bodyKit.on && (L.wear & WR_CAMERA))) {
    const float lift = shooting ? smooth(.26f,.85f,n.phone) : 0;
    touristCamera(b,k,L,F,U,lift,fine,lift>.96f && fmodf(s.t * .29f + n.id * .43f, 1.f) < .02f);
  }
  if (n.phone > .5f && up) switch (heldBy(n, L)) {
      case HD_CALL:
      case HD_BOOTH: {
        vec3 h = j[ha], fc = Rt * -S0, d = norm(U * .95f - F * .30f);
        mat4 X = b.X;
        b.X = mTrans(h + d * .05f + fc * .035f) * mQuat(qbasis(d, fc));
        if (n.hold == HD_BOOTH) {
          b.st = S(0x101112, M_RUBBER, .5f);
          b.cyl({-.10f, 0, 0}, {.10f, 0, 0}, .014f, .014f, 6);
          for (float x : {-.10f, .10f}) b.cyl({x, 0, 0}, {x, .028f, 0}, .030f, .030f, 8);
          b.X = X;
          vec3 a = h - d * .05f, c = n.p + F * .52f + U * 1.30f;
          b.st = S(0x9aa0a4, M_METAL, .35f, 0, .8f);
          vec3 p = a;
          for (int i = 1; i <= 5; i++) {
            float t = i / 5.f;
            vec3 q = lerp(a, c, t) - U * (.30f * 4 * t * (1 - t) * .5f);
            b.cyl(p, q, .007f, .007f, 4, false);
            p = q;
          }
        } else {
          b.X = X;
          Figures::mobile(b, k, left ? 0 : 1, L.scale, false, fine);
        }
        break;
      }
      case HD_TEXT:
        Figures::mobile(b, k, left ? 0 : 1, L.scale, true, fine);
        break;
      case HD_EAT: {
        vec3 c = j[ha] + F * .05f + U * .045f;
        b.st = S(0xc8904c, M_PLAIN, .8f);
        for (float z : {-.018f, .018f}) b.cyl(c - Rt * .065f + F * z, c + Rt * .065f + F * z, .020f, .020f, 6);
        b.st = S(0x9a3a20, M_PLAIN, .4f);
        b.cyl(c - Rt * .080f + U * .014f, c + Rt * .080f + U * .014f, .015f, .015f, 6);
        b.st = S(0xe0b020, M_PLAIN, .4f);
        b.cyl(c - Rt * .060f + U * .029f, c + Rt * .060f + U * .029f, .004f, .004f, 4);
        break;
      }
      case HD_PAPER:
      case HD_MAP: {
        bool map = n.hold == HD_MAP;
        vec3 a = j[J_HAL], c = j[J_HAR];
        if (len(c - a) < .3f) {
          a = lerp(a, c, .5f) - Rt * .24f;
          c = a + Rt * .48f;
        }
        vec3 m = (a + c) * .5f + F * .07f, u = norm(U * .9f + F * .40f) * (map ? .20f : .29f), lo = u * -.62f;
        a += u * .1f;
        c += u * .1f;
        m += u * .1f;
        for (int q = 0; q < 2; q++) {
          vec3 e = q ? c + Rt * .07f : a - Rt * .07f;
          b.st = S(map ? 0xd8dcb0 : 0xd6d0c0, M_PLAIN, .9f);
          if (q)
            b.quad(m + lo, e + lo, e + u, m + u);
          else
            b.quad(e + lo, m + lo, m + u, e + u);
          if (fine) {
            vec3 nn = norm(cross(q ? e - m : m - e, u));
            b.st = S(map ? 0x5a9a6a : 0x5a5850, M_PLAIN, .9f);
            for (float sd : {-1.f, 1.f})
              for (int i = 0; i < 6; i++) {
                float v0 = -.52f + i * .235f, x0 = .10f + .12f * ((i * 7 + n.id) % 3);
                vec3 o = nn * (.004f * sd), g0 = lerp(m, e, x0) + u * v0 + o, g1 = lerp(m, e, .92f) + u * v0 + o, h = u * (i == 5 ? .16f : .06f);
                if ((dot(nn, F) * sd > 0) == (q == 1))
                  b.quad(g0, g1, g1 + h, g0 + h);
                else
                  b.quad(g1, g0, g0 + h, g1 + h);
              }
          }
        }
        break;
      }
      case HD_BAG:
      case HD_BAGS:
      case HD_CAN:
      case HD_GREEN:
      case HD_TINS:
      case HD_PAPERS:
      case HD_CAN0:
      case HD_BLUE0: {
        const mat4 X = b.X;
        const quat face = qbasis(F, U);
        if (n.hold <= HD_BAGS)
          for (int q = n.hold == HD_BAGS ? 0 : 1; q < 2; q++) b.X = mTrans(j[q ? J_HAR : J_HAL] - U * .50f + Rt * (q ? .06f : -.06f)) * mQuat(face), refuse(b, 0);
        else {
          const int kind = n.hold - HD_CAN + 1;
          const float deep = kind == 1 || kind == 5 ? .52f : kind == 2 ? .42f : .30f;  // from the grip to its foot
          b.X = mTrans((j[J_HAL] + j[J_HAR]) * .5f) * mQuat(qmul(face, qaxis({0, 0, 1}, -2.0f * sat(n.b)))) * mTrans({.04f, -deep, 0});
          refuse(b, kind);
        }
        b.X = X;
        break;
      }
      case HD_TONGS: {
        vec3 c = j[J_HAR] + F * .04f;
        b.st = S(0xc0c4c8, M_METAL, .3f, 0, .9f);
        for (float z : {-.012f, .012f}) b.cyl(c, c + F * .20f - U * .06f + Rt * z, .005f, .005f, 4, false);
        break;
      }
      default:
        break;
    }
  if (n.kit & KT_UMBRELLA && up) {  // eight ribs, tipped a little forward
    static const unsigned col[] = {0x17181c, 0x17181c, 0x1c2438, 0x6a1a20, 0x1f3a2c, 0xc8a020, 0x24407a, 0x2a2a2e};
    vec3 ax = norm(U + F * .12f), h = j[ha] - ax * .10f, t = h + ax * .92f;
    if (t.y < j[J_HEAD].y + .30f) t = t + ax * (j[J_HEAD].y + .30f - t.y);
    b.st = S(0x9a9ea2, M_METAL, .3f, 0, .8f);
    b.cyl(h, t + ax * .05f, .007f, .006f, 5, false);
    b.st = S(0x2a1a12, M_WOOD, .5f);
    b.cyl(h, h + ax * .10f, .013f, .013f, 6);
    vec3 e = norm(cross(ax, F)), f = cross(e, ax);
    b.st = S(col[(unsigned)n.id * 5 % 8], M_CLOTH, .55f);
    const int N = fine ? 8 : 6;
    for (int i = 0; i < N; i++) {
      float p = TAU * i / N, q = TAU * (i + 1) / N;
      auto R0 = [&](float a, float r, float d) { return t + (e * cosf(a) + f * sinf(a)) * r - ax * d; };
      vec3 a0 = R0(p, .32f, .05f), a1 = R0(q, .32f, .05f), c0 = R0(p, .56f, .19f), c1 = R0(q, .56f, .19f);
      uint32_t v = b.vert(t, ax, {0, 0});
      b.vert(a0, a0 - h, {0, 0});
      b.vert(a1, a1 - h, {0, 0});
      b.tri(v, v + 2, v + 1);
      b.quad(a0, a1, c1, c0);
    }
  }
  if (n.kit & KT_DOG && n.pose != PK_RAGDOLL && n.pose != PK_FALLEN) {
    dog(b, n, fine);
    if (fine) {
      float z = petSize(n.id);
      leash(b, j[J_HAL], n.pet + yawDir(n.petYaw) * (.33f * z) + vec3{0, .60f * z, 0});
    }
  }
  (void)L;
}

static void pigeon(MB &b, const BirdS &q, int i, bool fine) {
  bool pale = i % 5 == 0;
  vec3 c = pale         ? rgb(0xd8d2c8)
           : i % 3 == 0 ? rgb(0x8a8f98)
                        : rgb(0x6d747e),
       dk = pale ? rgb(0x9a7a66) : rgb(0x363c46), nk = pale ? rgb(0xb8a494) : rgb(0x3d6a5e);
  float fl = q.fly, pk = q.peck * (1 - fl), walk = sinf(q.flap) * .012f * (1 - fl);
  b.X = mAt(q.p + vec3{0, .095f, 0}, q.yaw) * mQuat(qaxis({0, 0, 1}, lerp(.30f - pk * .98f, .05f, fl)));
  auto G = [&](float x, float y, float h, float w, vec3 col) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, col, M_CLOTH, .8f}; };
  Ring body[] = {G(-.200f, .004f, .004f, .030f + .035f * fl, dk),
                 G(-.125f, .006f, .013f, .032f, dk),
                 G(-.080f, .006f, .038f, .042f, c),
                 G(-.01f, .004f, .058f, .058f, c),
                 G(.045f, .014f, .054f, .050f, c),
                 G(.075f, .026f, .036f, .036f, c),
                 G(.087f, .032f, .024f, .023f, c),
                 G(.093f, .036f, 0, 0, c)};
  b.loft(body, 8, fine ? 9 : 5);
  vec3 hd = vec3{.092f + walk + pk * .030f, .096f - pk * .040f, 0};
  Ring neck[] = {{{.040f, .024f, 0}, {.024f, .036f, 0}, {0, 0, .044f}, c, M_CLOTH, .6f},
                 {{.070f + pk * .008f, .054f - pk * .008f, 0}, {.027f, .010f, 0}, {0, 0, .034f}, nk, M_CLOTH, .45f},
                 {hd - vec3{.007f, .016f, 0}, {.020f, .004f, 0}, {0, 0, .021f}, nk * 1.1f, M_CLOTH, .45f}};
  b.loft(neck, 3, fine ? 9 : 5);
  b.st = S(dk * 1.15f, M_CLOTH, .7f);
  b.ball(hd, {.026f, .022f, .020f}, fine ? 9 : 5, fine ? 6 : 4);
  if (fine) {
    b.st = S(0x2a2624, M_PLAIN, .5f);
    b.cyl(hd + vec3{.018f, -.003f, 0}, hd + vec3{.043f, -.011f, 0}, .007f, .002f, 5);
    b.st = S(0xe8842a, M_PLAIN, .3f);
    for (float s : {-.017f, .017f}) b.ball(hd + vec3{.008f, .004f, s}, {.004f, .004f, .003f}, 5, 4);
  }
  if (fl > .06f) {
    float a = sinf(q.flap) * .95f * fl + .15f, a2 = a + sinf(q.flap - .9f) * .5f * fl;
    for (float s : {-1.f, 1.f}) {
      auto P = [&](float x, float l1, float l2) { return vec3{x, .036f + sinf(a) * l1 + sinf(a2) * l2, s * (.03f + cosf(a) * l1 + cosf(a2) * l2)}; };
      for (int k = 0; k < 2; k++) {
        vec3 v[2][4] = {{P(-.07f, 0, 0), P(.055f, 0, 0), P(.065f, .13f * fl, 0), P(-.075f, .13f * fl, 0)},
                        {P(-.075f, .13f * fl, 0), P(.065f, .13f * fl, 0), P(.005f, .13f * fl, .17f * fl), P(-.055f, .13f * fl, .13f * fl)}};
        b.st = S(k ? dk : c * .92f, M_CLOTH);
        b.quad(v[k][0], v[k][1], v[k][2], v[k][3]);
      }
    }
  } else
    for (float s : {-1.f, 1.f}) {
      Ring wing[] = {{{.035f, .016f, s * .043f}, {0, .026f, 0}, {0, 0, .010f}, c * .95f},
                     {{-.03f, .018f, s * .047f}, {0, .032f, 0}, {0, 0, .012f}, c * .9f},
                     {{-.075f, .014f, s * .040f}, {0, .024f, 0}, {0, 0, .010f}, dk},
                     {{-.165f, .010f, s * .014f}, {0, .007f, 0}, {0, 0, .005f}, dk}};
      b.loft(wing, 4, fine ? 6 : 4);
    }
  b.X = mAt(q.p, q.yaw);
  b.st = S(0xc4604a, M_PLAIN, .6f);
  if (fl < .5f && fine)
    for (float s : {-1.f, 1.f}) {
      float st = s * sinf(q.flap * .5f) * .028f;
      b.cyl({.005f, .075f, s * .020f}, {.012f + st, .006f, s * .022f}, .0045f, .0035f, 5, false);
      b.box({.026f + st, .004f, s * .022f}, {.018f, .003f, .009f});
    }
  b.X = mat4();
}

static void lawHit(int i, vec3 at, vec3 dv, float dmg);  // an officer or gangster is struck: see the police module
static void lawShot(int i);
static bool guestSeated(vec3 seat);  // net.h
struct Life {
  enum Mode {
    M_WALK,
    M_GO,
    M_ACT,
    M_SIT,
    M_STAND,
    M_FLEE,
    M_COWER,
    M_GAWK,
    M_FIGHT,
    M_DIVE,
    M_DOWN,
    M_CHASE,
    M_HANDS,
    M_PUPPET
  };  // GO: heading for a spot to do something; ACT: doing it. STAND: has a place of his own. CHASE: after the car that was taken from him. PUPPET: another
      // module moves this one
  enum Act {
    AC_NONE,
    AC_SHOP,
    AC_TEXT,
    AC_CALL,
    AC_BOOTH,
    AC_PAPER = 6,
    AC_PHOTO,
    AC_CHAT,
    AC_HAIL,
    AC_BUY,
    AC_VEND,
    AC_BUS,
    AC_NOD,
    AC_DANCE,
    AC_WATCH,
    AC_COPS,
    AC_MAP,
    AC_REST
  };
  struct Npc {
    bool on = false;
    int id = 0;
    vec3 p, v;
    float yaw = 0, want = 1.3f, sp = 0, phase = 0, react = 0, sayT = 0;
    const char *say = nullptr;
    Look look;
    int rag = -1;
    int voice = -1;     // of voices.h
    uint32_t tone = 0;  // and how high he has it
    bool aloud = false;  // what he says can be heard
    int8_t feel = 0;     // Life::mood of his last words
    bool other = false;  // lines: about somebody else, not the player
    int pal = -1, mode = M_WALK, act = AC_NONE, lk = -1, link = -1, next = -1, mate = -1, site = -1, post = -1, car = -1, hold = HD_NONE, kit = 0, by = 0,
        pose = PK_NONE;
    int mall = 0, seatProp = -1;
    bool depart = false;
    bool ward = false;  // belongs into a hall: there is no pavement for him to go back to
    bool lead = true, jog = false, fan = false, tourist = false, vendor = false, jay = false, puppet = false, mood = false;
    const Lines *lines = nullptr;  // lk: his clothes in gWardrobe. lead: of a pair, the one who picks the way. pal: who sits next to him. by: who floored him.
                                   // mood: gets up angry. lines: what he will say when it sinks in. pose: for a puppet
    float lets = 0;  // seconds he has stood for a car that stands for him
    float lat = 0, t = 0, think = 0, stopT = 20, stun = 0, cool = 0, hp = 1, cheer = 0, clap = 0, phone = 0, talk = 0, gaze = 0, hype = 0, hypeT = 0,
          guts = .5f, stuck = 0, limp = 0, a = 0, b = 0, face = 0, bite = 0, eyeT = 0, dread = 0, downT = 0, lie = 0, fuss = 0, slow = 1, petYaw = 0, petPh = 0,
          petV = 0, gy = 0, sp0 = 0, acc = 0;
    vec3 dir{1, 0, 0}, goal, home, slide, from, eye, pet,
        was;  // t: seconds left, or since it began. dread: until fear takes over, fuss: how long it then lasts, from: of what. eye: what he looks at for eyeT
              // seconds. guts: 0 timid .. 1 brave. was: where he stood when last checked for progress. gy: the floor under him
  };
  struct Site {
    int kind;
    vec3 p;
    float yaw;
    int who = -1;
    float cool = 0;
  };  // a place to do something: see survey()
  enum SiteKind {
    ST_SEAT,
    ST_PICNIC,
    ST_BOOTH,
    ST_VEND,
    ST_COUNTER,
    ST_NEWS,
    ST_BUS,
    ST_BUSSEAT,
    ST_LEDGE,
    ST_WAIT,
    ST_NURSE
  };  // LEDGE: a wall or a rim that skaters use as well. WAIT, NURSE: in the hall of a hospital, for as long as he lives
  struct Bird {
    vec3 p, v, home, tgt;
    float yaw = 0, flap = 0, t = 0, fly = 0, peck = 0, pt = 0, scare = -1, top = 0, low = 0;
    int st = 0;
  };  // st: -1 none, 0 on the ground, 1 in the air
  Ragdoll rag[RAG_N];
  int ragOf[RAG_N];
  Npc npc[NPC_ALL];
  Bird bird[PIGEONS];
  Rng r{4242};
  GpuMesh boardMesh;
  WalkNet net;
  std::vector<Site> sites;
  std::vector<std::pair<float, int>> pool;
  int ids = 0;
  long tick = 0;  // pool: running length of the walks near the player
  vec3 me{1e6f, 0, 1e6f}, mv, seenAt{1e6f, 0, 1e6f}, poolAt{1e6f, 0, 1e6f}, nestAt{1e6f, 0, 1e6f};
  float spd = 0, hitT[NPC_N] = {}, hushT = 0, fightT = 0, gawkT = 0, calling = 0, wingT = -9;
  int seenVer = -1, count = 0;
  vec3 eye, facing;
  bool wasBailed = false;
  const char *heard[32] = {};
  int heardAt = 0;
  struct Call {
    vec3 p;
    float t;
  };
  std::vector<Call> calls;  // people who got through to the police: where the trouble was, and when (gTime). The police module empties it

  template <class T>
  struct Span {
    T *b, *e;
    T *begin() const { return b; }
    T *end() const { return e; }
  };
  Span<Npc> folk() { return {npc, npc + NPC_N}; }
  Span<const Npc> folk() const { return {npc, npc + NPC_N}; }  // passers-by only: the slots behind them mirror the police module's people
  void init() {
    for (int &i : ragOf) i = -1;
    net.build();
    nestAt = me;
    for (Bird &b : bird) b.st = -1;
  }

  // ---- who is about, and how they get around ----
  static vec3 side(vec3 d) { return {-d.z, 0, d.x}; }
  template <class F>
  static bool solidNear(vec3 p, float r, F &&fn) {
    bool o = false;
    W.near(p.x, p.z, r, [&](int, const Solid &s) { return o = fn(s); });
    return o;
  }
  static float toYaw(vec3 d) { return atan2f(d.z, d.x); }
  const WalkNet::Link &at(int i) const { return net.link[i]; }
  static float hourly(float h, float day, float eve, float dead) {
    float n = smooth(20.5f, 23.5f, h) + smooth(6.5f, 4.5f, h) * (h < 12), e = smooth(17, 19.5f, h) * (1 - smooth(21.5f, 24, h)),
          rush = expf(-(h - 8.4f) * (h - 8.4f)) + expf(-(h - 12.7f) * (h - 12.7f)) + expf(-(h - 17.6f) * (h - 17.6f));
    float w = lerp(lerp(day, eve, e), dead, sat(n));
    return w * (1 + .22f * rush * (1 - sat(n)));
  }
  // How busy the pavement is around p, 0..1 of the whole crowd.
  static float bustle(vec3 p) {
    const float h = gEnv.hour;
    float a;
    if (gTown.on) {  // down town people walk; further out they drive, and one meets somebody with a dog
      const float k = smooth(2600, 500, len(vec2{p.x, p.z}));
      a = lerp(.030f, .60f, k * k);
      for (auto &q : gTown.district)
        if (strstr(gTown.text(q.name), "UNIVERSITY")) a = std::max(a, .30f * smooth(700, 350, len(q.p - vec2{p.x, p.z})));
      return hourly(h, a, a * (.35f + .65f * k), a * .15f) * (1 - .28f * gEnv.rain);
    }
    if (p.x > 262 && p.x < 640 && p.z > -10 && p.z < 400)
      a = hourly(h, .97f, 1.1f, .55f);
    else if (p.x > -96 && p.x < 80 && fabsf(p.z) < 75)
      a = hourly(h, .74f, .74f, .40f);
    else
      switch (districtAt(p)) {
        case DS_THEATER:
          a = hourly(h, .85f, 1.f, .38f);
          break;
        case DS_MIDTOWN:
          a = hourly(h, .95f, .75f, .20f);
          break;
        case DS_GARMENT:
          a = hourly(h, .88f, .6f, .16f);
          break;
        case DS_EAST:
          a = hourly(h, .74f, .62f, .16f);
          break;
        case DS_TURTLE:
          a = hourly(h, .52f, .46f, .14f);
          break;
        case DS_UPPER:
          a = hourly(h, .56f, .5f, .14f);
          break;
        case DS_HELLS:
          a = hourly(h, .50f, .56f, .20f);
          break;
        case DS_PARK:
          a = hourly(h, .62f, .4f, .07f);
          break;
        case DS_PIERS:
          a = hourly(h, .22f, .18f, .05f);
          break;
        case DS_BRIDGE:
          a = hourly(h, .20f, .16f, .04f);
          break;
        case DS_JERSEY:
          a = hourly(h, .16f, .14f, .04f);
          break;
        default:
          a = hourly(h, .2f, .15f, .05f);
      }
    return a * (1 - .28f * gEnv.rain);
  }

  void leave(Npc &n) {
    if (n.site >= 0 && n.site < (int)sites.size()) {
      sites[n.site].who = -1;
      sites[n.site].cool = r.r(4, 20);
    }
    n.site = -1;
  }
  void part(int i) {
    Npc &n = npc[i];
    if (n.mate >= 0) {
      npc[n.mate].mate = -1;
      npc[n.mate].lead = true;
    }
    n.mate = -1;
    n.lead = true;
  }
  void drop(int i) {
    Npc &n = npc[i];
    leave(n);
    part(i);
    if (n.rag >= 0) ragOf[n.rag] = -1;
    n = Npc();
  }
  void reset() {
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && !((npc[i].want == 0 || npc[i].mode == M_PUPPET) && len(npc[i].p - me) < 60)) drop(i);
    sites.clear();
    seenVer = -1;
    for (Bird &b : bird) b.st = -1;
  }
  bool seen(vec3 p) const {
    vec3 d = p - me;
    float L = len(d);
    if (gTown.on) {
      const vec3 to = p - eye;
      if (L < 13) return true;
      if (dot(to, facing) < -2 && !(gBehind && L < 115)) return false;
      return W.clear(eye, p + vec3{0, 1.65f, 0});
    }
    if (L > 130) return false;
    const float ahead = dot(flat(d) / L, norm(flat(hero.look)));
    if (L > 13 && ahead < .05f && !(gBehind && ahead < -.6f && L < 100)) return false;  // or in the mirror
    return W.clear(me + vec3{0, 2.2f, 0}, p + vec3{0, 1.3f, 0});
  }
  bool crowded(vec3 p, float rad, int skip = -1) const {
    for (int i = 0; i < NPC_N; i++)
      if (i != skip && npc[i].on && len(npc[i].p - p) < rad) return true;
    return false;
  }
  int slot() const {
    for (int i = NPC_N; i-- > 0;)
      if (!npc[i].on) return i;
    return -1;
  }

  // Walking at 1.3 m/s, 46.8 pass an hour for one present per 100 m.
  static float footfall(vec3 p, const WalkNet::Link &l) {
    const float h = gEnv.hour;
    const bool weekend = Env::weekday(gEnv.day) % 6 == 0;
    const auto near = [&](float x, float z, float radius) {
      return smooth(radius * 1.5f, radius * .65f, len(vec2{p.x - x, p.z - z}));
    };
    const float campus = std::max({near(-1940, -2670, 720), near(-2188, -2051, 210), near(3950, -3130, 420)});
    if (l.kind == WalkNet::PATH && campus < .5f) {
      const float park = std::max({near(-553, 65, 500), near(107, -543, 180), near(-1300, -1610, 370), near(-5970, 2630, 710)});
      const float fair = (1 - .88f * gEnv.rain) * (gEnv.season == Env::WINTER ? .46f : 1.f) * (1 - .6f * gEnv.snow);
      const float day = smooth(5, 9, h) * smooth(22, 18, h) * (1 - .98f * gEnv.night());
      float rate = lerp(l.trail == 2 ? .36f : .56f, 1.85f, park);
      if (l.trail == 3) rate = lerp(1.25f, 2.55f, park);
      return rate * fair * (weekend ? 1.f : .65f) * (.006f + day);
    }
    // 4,490 over 16 hours on both sides of Dundas (City, September 2021).
    static const float hours[] = {.20f, .14f, .09f, .025f, .02f, .05f, .14f, .36f, .72f, .64f, .66f, .79f,
                                  1, 1, .83f, .82f, .89f, .94f, .67f, .5f, .43f, .37f, .3f, .25f};
    const int i = ((int)h % 24 + 24) % 24;
    float share = lerp(hours[i], hours[(i + 1) % 24], h - (int)h);
    const float am = smooth(6, 8, h) * smooth(11, 8, h), pm = smooth(13, 16.5f, h) * smooth(19, 17, h);
    const auto peaks = [&](float morning, float noon, float evening) {
      return noon + am * (morning / hours[8] - noon) + pm * (evening / hours[17] - noon);
    };
    const float row = smooth(115, 28, fabsf(p.x + 85 - .37f * (std::min(p.z + 767, 0.f) + std::max(0.f, p.z + 245)))) * smooth(-1220, -900, p.z) * smooth(160, 0, p.z);
    float rate = .07f + .6f * near(54, -54, 430);
    rate = std::max(rate, 4.42f * near(0, -12, 176));
    rate = std::max(rate, 2.55f * near(271, -45, 236));
    rate = std::max(rate, 2.8f * row);
    // Kent at Talbot and Ridout, Dundas at Quebec, Wonderland at Beaverbrook.
    rate = std::max(rate, peaks(.64f, .62f, .65f) * near(-346, -398, 110));
    rate = std::max(rate, peaks(.15f, .19f, .22f) * near(-470, -353, 100));
    rate = std::max(rate, peaks(.28f, .36f, .56f) * near(2010, -785, 700));
    rate = std::max(rate, peaks(.35f, .27f, .625f) * near(-3710, -480, 390));
    rate = std::max(rate, peaks(.3f, .32f, .59f) * std::max(near(-6769, 2658, 210), near(2140, 5440, 420)));
    rate = std::max(rate, .66f * near(-247, 1303, 250));
    if (campus > 0) {
      int year, month, day;
      Env::dateOf(gEnv.day, year, month, day);
      rate = std::max(rate, campus * (weekend ? .64f : month >= 5 && month <= 8 ? 1.1f : peaks(4, 7, 9)));
    }
    if (weekend) share *= lerp(.48f, 1.04f, smooth(7, 11, h));
    share *= 1 + .7f * row * smooth(-130, -360, p.z) * std::max(smooth(18, 20, h), smooth(2, 0, h));
    return rate * share * (1 - .32f * gEnv.rain);
  }

  // The walks near the player, weighted by how many people use them, and from that how far out he meets people and how far out figures.
  void poll() {
    struct Run {
      int link;
      float w, c, off;
    };
    std::vector<Run> v;
    poolAt = me;
    const bool london = gTown.file == "london-on";
    std::vector<int> streets;
    net.near(me, 160, [&](int i) { streets.push_back(i); });
    if (gTown.on) {
      std::sort(streets.begin(), streets.end());
      streets.erase(std::unique(streets.begin(), streets.end()), streets.end());
    }
    for (int i : streets) {
      const auto &l = at(i);
      if (l.kind == WalkNet::CROSS) continue;
      float q = dot(me - l.p, l.d);
      vec3 c = l.p + l.d * clampf(q, 0, l.len);
      float off = len(flat(me - l.p - l.d * q));
      if (off > 158 || fabsf(c.y - me.y) > 14) continue;
      if (london) {
        if (l.kind == WalkNet::PATH && (l.len < 2 || (l.len < 30 && net.node[l.a].out.size() == 1 && net.node[l.b].out.size() == 1))) continue;
        v.push_back({i, footfall(c, l), q, off});
        continue;
      }
      const bool ave = fabsf(l.d.x) < .5f;
      float w = l.kind == WalkNet::SIDE    ? (ave ? 1.25f : .55f)
                : l.kind == WalkNet::PLAZA ? 1.5f
                : l.kind == WalkNet::DRIVE ? .8f
                : l.kind == WalkNet::PIER  ? .6f
                : l.kind == WalkNet::TOWN  ? .7f
                                           : 1.f;
      const int ds = districtAt(c + vec3{0, 5, 0});
      if (l.kind == WalkNet::SIDE && inPark(l.p.x, l.p.z)) w = .6f;
      if (ds == DS_THEATER && c.x > 264 && c.x < 616 && ave) w = c.z > -90 ? 3.2f : 2.2f;
      if (c.x < -98 && l.kind == WalkNet::SIDE) w *= .7f;
      v.push_back({i, w * bustle(c), q, off});
    }
    auto span = [&](const Run &u, float R) {
      if (u.off >= R) return 0.f;
      float h = sqrtf(R * R - u.off * u.off);
      return std::max(0.f, std::min(at(u.link).len, u.c + h) - std::max(0.f, u.c - h));
    };
    auto mass = [&](float R) {
      float m = 0;
      for (auto &u : v) m += u.w * span(u, R);
      return m * (london ? .01f : .18f);
    };
    for (rIn = london ? 50 : 74; rIn > 34 && mass(rIn) > 58; rIn -= 4) {
    }
    wantIn = std::min(60.f, mass(rIn));
    for (rOut = 150; rOut > 90 && mass(rOut) - wantIn > FAR_N - 14; rOut -= 6) {
    }
    wantFar = std::min(FAR_N - 14.f, mass(rOut) - wantIn);
    if (london) {
      Rng lot(net.cellOf(me) + gEnv.day * 17 + (int)gEnv.hour * 223);
      wantIn = floorf(wantIn + lot.f());
      wantFar = floorf(wantFar + lot.f());
    }
    pool.clear();
    float sum = 0;
    for (auto &u : v)
      if (float m = u.w * span(u, rOut); m > 0) pool.push_back({sum += m, u.link});
  }
  // A place on the pavement between r0 and r1 metres from the player, busy streets first.
  int somewhere(float r0, float r1, float &s, float &lat, vec3 &p) {
    if (pool.empty()) return -1;
    size_t k = std::lower_bound(pool.begin(), pool.end(), std::make_pair(r.f() * pool.back().first, -1)) - pool.begin();
    if (k >= pool.size()) return -1;
    int id = r.chance(.5f) ? pool[k].second : at(pool[k].second).rev;
    const auto &l = at(id);
    float c = dot(me - l.p, l.d), a = std::max(0.f, c - r1), b = std::min(l.len, c + r1);
    if (b <= a) return -1;
    s = r.r(a, b);
    lat = r.r(l.lo, l.hi) * .85f;
    p = l.p + l.d * s + side(l.d) * lat;
    float d = len(p - me);
    return d < r0 || d > r1 ? -1 : id;
  }
  // Puts a new person on the pavement close by. now: at once and anywhere, for a fresh start; otherwise only where the player cannot see it happen.
  int arrive(bool now) {
    int i = slot();
    if (i < 0) return -1;
    float s, lat;
    vec3 p;
    int id = somewhere(now ? 3.5f : 16, rIn, s, lat, p);
    if (id < 0 || crowded(p, .9f) || !stand(p, at(id)) || (!now && seen(p)) || carAt(p, .5f) >= 0) return -1;
    const auto &l = at(id);
    Npc &n = npc[i];
    n = Npc();
    n.on = true;
    n.id = ++ids & 0x7fff;
    n.link = id;
    n.lat = lat;
    n.p = p;
    n.dir = l.d;
    n.yaw = toYaw(l.d);
    cast(n);
    n.sp = n.sp0 = n.want;  // walking already: no first step
    n.v = l.d * n.want;
    n.gy = p.y;
    if (n.jog || n.kit || n.tourist || !r.chance(gTown.on ? .34f : .24f)) return i;
    int m = slot();
    const float offset = (lat > 0 ? -1.f : 1.f) * (gTown.on ? .68f : .72f);
    if (gTown.on && l.kind == WalkNet::PATH && (lat + offset < l.lo || lat + offset > l.hi)) return i;
    vec3 e = p + side(l.d) * offset;
    if (m < 0 || !stand(e, l) || (gTown.on && (crowded(e, .65f, i) || (!now && seen(e))))) return i;
    if (gTown.on && l.kind == WalkNet::PATH && carAt(e, .5f) >= 0) return i;
    Npc &o = npc[m];
    o = Npc();
    o.on = true;
    o.id = ++ids & 0x7fff;
    o.link = id;
    o.p = e;
    o.gy = e.y;
    o.dir = l.d;
    o.yaw = n.yaw;
    o.look = randomLook(r);
    localDress(o.look,e);
    if (o.look.bag > 1) o.look.bag = 0;
    o.look.hold = 0;
    o.want = n.want = std::min(n.want, 1.25f);
    pair(i, m, offset);
    o.v = n.v;
    o.sp = o.sp0 = n.sp;
    o.guts = r.f();
    o.lk = gWardrobe.put(o.look);
    if (gEnv.rain > .3f && r.chance(.6f)) shelter(o);
    return i;
  }
  void pair(int i, int m, float lat) {
    npc[m].lead = false;
    npc[m].mate = i;
    npc[i].mate = m;
    npc[m].lat = lat;
  }
  // Room to stand at p? Moves p onto the floor and clear of what is close.
  static bool stand(vec3 &p, const WalkNet::Link &l) {
    const bool path = gTown.on && l.kind == WalkNet::PATH;
    Ground g = W.ground(p.x, p.z, p.y + (path ? .4f : .9f));
    if (g.y < p.y - .9f || (g.y > p.y + .4f && solidNear(p, .1f, [](const Solid &s) { return s.thin; }))) return false;
    vec3 q{p.x, g.y, p.z}, nn;
    W.collide(q, .30f, .34f, 1.7f, nn);
    if (len(flat(q - p)) > .5f) return false;
    p = {q.x, W.ground(q.x, q.z, g.y + .4f).y, q.z};
    return !blocked(p, .2f);
  }
  void shelter(Npc &n) {
    if (n.kit) return;
    n.kit |= KT_UMBRELLA;
    if (n.look.bag == 2 || n.look.bag == 3) {
      n.kit |= KT_LEFT;
      if (n.look.hold) {
        n.look.hold = 0;
        n.lk = gWardrobe.put(n.look);
      }
    }
    n.hold = HD_NONE;
  }
  // Give a few regulars their local clothes without changing the street's random sequence.
  static void localDress(Look &l, vec3 p, bool sitting=false) {
    if (gTown.file!="london-on" || l.part!=PART_STREET || (l.hatT>=6 && l.hatT<=8) ||
        l.wear & (WR_BELT|WR_BADGE|WR_VEST|WR_APRON|WR_CAMERA|WR_BRASS)) return;
    const bool market=fabsf(p.x+57)<113 && fabsf(p.z-115)<109;
    const bool campus=hypotf(p.x+1918,p.z+2745)<575 || hypotf(p.x-3950,p.z+3130)<392;
    Rng lot=ownDice(l,13312577u);
    if (campus && l.age<.44f && lot.chance(.88f)) {
      l.part=PART_CAMPUS;
      // Choose before the seat or a walking companion rules out a bag.
      if (!sitting && !l.bag && lot.chance(.72f)) l.bag=lot.chance(.74f) ? 1 : 4;
    } else if (market && gEnv.hour<16 && l.age>.21f && lot.chance(.44f)) l.part=PART_MARKET;
    else if (sitting && l.age>.64f) l.part=PART_PARK;
    else if (!sitting && fabsf(p.x)<503 && fabsf(p.z+156)<415 && gEnv.hour>7 && gEnv.hour<18 && lot.chance(.38f)) l.part=PART_OFFICE;
  }
  // Makes somebody of him: clothes, pace, temper and what he carries, by place and hour.
  void cast(Npc &n) {
    const vec3 p = n.p;
    const int ds = districtAt(p), kind = at(n.link).kind;
    const float h = gEnv.hour, u = r.f();
    const bool light = h > 6.2f && h < 20, times = ds == DS_THEATER && p.x > 200;
    n.want = r.r(1.05f, 1.62f);
    n.lat = clampf(n.lat, at(n.link).lo, at(n.link).hi);
    n.look = randomLook(r);
    localDress(n.look,p);
    n.want *= 1 - .32f * smooth(.5f, 1.05f, n.look.age);
    const bool green = kind == WalkNet::PATH || kind == WalkNet::DRIVE || kind == WalkNet::PIER,
               home = kind == WalkNet::TOWN || ds == DS_HELLS || ds == DS_TURTLE || ds == DS_UPPER;
    if ((times || ds == DS_BRIDGE) && u < .34f) {
      n.look = roleLook(RL_TOURIST, r);
      n.tourist = true;
    } else if (ds == DS_MIDTOWN && light && u < .30f)
      n.look = roleLook(RL_CLERK, r);
    else if (light && u < (kind == WalkNet::DRIVE ? .55f : green ? .20f : home ? .05f : ds == DS_BRIDGE ? .5f : .012f)) {
      Look &l = n.look;
      l = citizenLook(r);
      l.topT = r.chance(.5f) ? 0 : 6;
      l.stripes = l.topT == 6;
      l.longS = l.topT == 6;
      l.open = l.skirt = false;
      l.wear = r.chance(.65f) ? WR_SHORTS : 0;
      l.bag = l.hold = 0;
      l.hatT = r.chance(.25f) ? 2 : 0;
      l.shoeT = 0;
      l.shoe = rgb(0xd8d4ca);
      l.baggy = 1.1f;
      l.phones = !l.hatT && r.chance(.6f);
      l.belly = 0;
      l.bulk = std::min(l.bulk, 1.02f);
      l.part = PART_RUNS;
      n.jog = true;
      n.want = r.r(2.7f, 3.5f);
    } else if (u > (green || home ? .84f : .965f) && light) {
      n.kit = KT_DOG;
      n.look.bag = n.look.bag > 1 ? 0 : n.look.bag;
      n.look.hold = 0;
      n.pet = n.p + n.dir * .8f;
      n.petYaw = n.yaw;
      n.want = r.r(.95f, 1.2f);
    }
    n.guts = r.f();
    n.jay = r.chance(.42f);
    n.stopT = r.r(3, 38);
    n.phase = r.r(0, 6);
    if (n.look.bag == 2 || n.look.bag == 3) n.kit |= KT_LEFT;
    if (gEnv.rain > .3f && !n.jog) {
      if (r.chance(.68f))
        shelter(n);
      else
        n.want = std::min(2.05f, n.want * 1.4f);
    }
    if (!n.kit && !n.look.hold && r.chance(.07f)) {
      n.hold = HD_CALL;
      n.phone = 1;
      n.act = AC_CALL;
      n.t = r.r(15, 60);
    } else if (!n.kit && !n.look.hold && !n.jog && r.chance(green && h < 13 ? .13f : .03f))
      n.look.hold = 2;
    n.lk = gWardrobe.put(n.look);
  }

  // ---- places to do something: benches, telephones, food carts, bus stops ----
  // Low walls, fountain rims and steps that people like to sit on. Tells where along a rail there is a face to dangle the legs from and room in front of it.
  void perches(const Rail &q, const Rail *twin) {
    if (twin) {
      vec3 a = (q.p[0] + twin->p[0]) * .5f, b = (q.p[1] + twin->p[1]) * .5f;
      if (a.y > b.y) std::swap(a, b);
      vec3 u = norm(flat(b - a)), s = side(u);
      const float base = W.ground(a.x - u.x * .6f, a.z - u.z * .6f, a.y + .1f).y;
      for (float o : {-.32f, .32f})
        for (float t = -.3f; t < 1.4f; t += .07f) {
          vec3 p = a + u * t + s * o;
          p.y = W.ground(p.x, p.z, base + .7f).y;
          if (p.y < base + .40f || p.y > base + .66f) continue;
          sites.push_back({ST_SEAT, p + u * .10f, toYaw(-u)});
          break;
        }
      return;
    }
    for (size_t i = 0; i + 1 < q.p.size(); i++) {
      vec3 a = q.p[i], e = q.p[i + 1] - a;
      float L = len(e);
      if (L < .5f || fabsf(e.y) > .1f * L) continue;
      e = e / L;
      for (float t = std::min(.8f, L * .5f); t < L - .2f; t += 1.9f) {
        vec3 m = a + e * t;
        if (((int)floorf(m.x * 3) * 7 + (int)floorf(m.z * 3) * 13) % 3 == 0 || len(m - me) > 70 || sites.size() > 90) continue;
        bool tight = false;
        for (auto &s : sites) tight |= len(s.p - m) < 1.1f;
        if (tight) continue;
        for (float o : {1.f, -1.f}) {
          if (o * q.side > 0) continue;
          vec3 d = flat(side(e)) * o, f = m + d * .75f;
          float g = W.ground(f.x, f.z, m.y - .1f).y, h = m.y - g;
          if (h < .34f || h > .68f || g < waterY(f.x, f.z)) continue;
          f.y = g;
          if (blocked(f, .2f)) continue;
          float r_ = W.ray({m.x + d.x * .8f, m.y - .12f, m.z + d.z * .8f}, -d, .95f, true);
          if (r_ > .9f) continue;
          vec3 p = m + d * (.8f - r_ - .15f);
          if (fabsf(W.ground(p.x, p.z, m.y + .2f).y - m.y) > .12f || W.ray(p + vec3{0, .5f, 0}, -d, .35f) < .3f) continue;
          p.y = m.y;
          if (net.find(p, 13) >= 0) sites.push_back({ST_LEDGE, p, toYaw(d)});
          break;
        }
      }
    }
  }
  void survey() {
    std::vector<Site> old;
    old.swap(sites);
    seenAt = me;
    seenVer = W.version;
    auto put = [&](int k, vec3 p, float yaw) { sites.push_back({k, p, yaw}); };
    const float R = 92;
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE && t->dist(me) < R) {
        for (int i = t->rail0; i < t->rail0 + t->nrail; i++) {
          const Rail &q = W.rails[i];
          if (!q.name || q.p.size() < 2 || q.p[0].y < -100) continue;
          if (strstr(q.name, "Fountain") || (strstr(q.name, "Ledge") && strcmp(q.name, "Stoop Ledge") && strcmp(q.name, "Hubba Ledge")) ||
              !strcmp(q.name, "Circle Bench") || !strcmp(q.name, "Park Wall") || !strcmp(q.name, "Monument Ring") || !strcmp(q.name, "Square Stage")) {
            perches(q, nullptr);
            continue;
          }
          if (q.p.size() != 2) continue;
          vec3 f = norm(q.p[1] - q.p[0]), m = (q.p[0] + q.p[1]) * .5f;
          if (len(m - me) > R) continue;
          if (!strcmp(q.name, "Park Bench") || !strcmp(q.name, "Dugout Bench")) {
            vec3 b = m + side(f) * .20f;
            for (float o : {-.55f, .45f}) put(ST_SEAT, b + f * o, toYaw(side(f) * -1.f));
          } else if (!strcmp(q.name, "Picnic Table") && i + 1 < t->rail0 + t->nrail && W.rails[i + 1].name == q.name) {
            vec3 m2 = (W.rails[i + 1].p[0] + W.rails[i + 1].p[1]) * .5f;
            if (len(m2 - m) > .9f || len(m2 - m) < .5f) continue;
            vec3 u = norm(m2 - m), c = (m + m2) * .5f;
            c.y -= .305f;
            put(ST_PICNIC, c - u * .74f + f * .3f, toYaw(u));
            put(ST_PICNIC, c + u * .74f - f * .1f, toYaw(u * -1.f));
          } else if (!strcmp(q.name, "Stoop Ledge")) {
            if (i + 3 < t->rail0 + t->nrail && !strcmp(W.rails[i + 3].name ? W.rails[i + 3].name : "", "Stoop Ledge") &&
                len(W.rails[i + 3].p[0] - q.p[0]) < 4) {
              perches(W.rails[i + 1], &W.rails[i + 2]);
              i += 3;
            }
          }
        }
        for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
          const Prop &q = W.props[i];
          if (q.broken || len(q.p - me) > R) continue;
          vec3 f = yawDir(q.yaw), s = side(f);
          if (q.kind == PR_PHONE)
            put(ST_BOOTH, q.p + f * .74f, wrapPi(q.yaw + PI));
          else if (q.kind == PR_HOTDOG) {
            put(ST_VEND, q.p + f * .1f - s * .86f, wrapPi(q.yaw + PI / 2));
            for (float x : {-.35f, .45f}) put(ST_COUNTER, q.p + f * x + s * 1.02f, wrapPi(q.yaw - PI / 2));
          } else if (q.kind == PR_CART) {
            put(ST_VEND, q.p + f * .1f + s * .10f, wrapPi(q.yaw - PI / 2));
            for (float x : {-.4f, .45f}) put(ST_COUNTER, q.p + f * x - s * 1.42f, wrapPi(q.yaw + PI / 2));
          } else if (q.kind == PR_NEWSSTAND)
            for (float z : {-1.f, .2f, 1.2f}) put(ST_NEWS, q.p + f * 1.15f + s * z, wrapPi(q.yaw + PI));
          else if (q.kind == PR_SHELTER || q.kind == PR_SHELTER_B) {
            for (float x : {-.6f, .5f}) put(ST_BUSSEAT, q.p + f * x + s * .33f + vec3{0, .53f, 0}, wrapPi(q.yaw - PI / 2));
            for (float x : {-1.5f, 1.3f}) put(ST_BUS, q.p + f * x - s * .15f, wrapPi(q.yaw - PI / 2));
          }
        }
      }
    if (gTown.on)
      for (auto &w : Kit::wards()) {
        if (len(w.floor(w.N * .5f, 0) - me) > 170) continue;  // further than populate() keeps its people: a site that goes would leave them standing on their chairs
        for (size_t i = 0; i < w.chair.size(); i++)
          if ((i * 7 + 3) % (w.er ? 6 : 4) == 0) put(ST_WAIT, w.floor(w.chair[i].x, w.chair[i].z) + vec3{0, w.rooms == "casino" ? .7f : .47f, 0}, wrapPi(w.yaw() + w.chair[i].y));
        for (vec3 q : w.staff) put(ST_NURSE, w.floor(q.x, q.z), wrapPi(w.yaw() + q.y));
      }
    std::vector<int> to(old.size(), -1);
    for (size_t i = 0; i < old.size(); i++)
      if (old[i].who >= 0 || old[i].cool > 0)
        for (size_t k = 0; k < sites.size(); k++)
          if (sites[k].kind == old[i].kind && len(sites[k].p - old[i].p) < .05f) {
            sites[k].who = old[i].who;
            sites[k].cool = old[i].cool;
            to[i] = (int)k;
            break;
          }
    for (auto &n : folk())
      if (n.on && n.site >= 0) {
        n.site = n.site < (int)to.size() ? to[n.site] : -1;
        if (n.site < 0 && n.mode != M_WALK) resume(n);
      }
  }
  // The regulars of the skate block, who are always there.
  struct Post {
    vec3 p;
    float yaw;
    int act, mode;
    bool fan;
  };
  static const std::vector<Post> &posts() {
    if (gTown.on) {  // round the fire in the old gravel pit, on some nights. All grown up
      static const std::vector<Post> pit = [] {
        std::vector<Post> l;
        const auto add = [&](float x, float z, float up, int act, int mode, float turn = 0) {
          const float X = Kit::PIT_X + x, Z = Kit::PIT_Z + z;
          l.push_back({{X, CURB + gTown.lift(X, Z) + up, Z}, wrapPi(atan2f(-z, -x) + turn), act, mode, false});
        };
        for (vec3 q : Kit::pitLogs())
          for (float s : {-.55f, .5f})
            if (l.size() < 6) add(q.x + cosf(q.z) * s, q.y + sinf(q.z) * s, .43f, AC_REST, M_SIT);
        add(-3.4f, 3.1f, 0, AC_CHAT, M_STAND, .7f), add(-4.1f, 2.4f, 0, AC_WATCH, M_STAND, -.8f);
        add(4.0f, 3.4f, 0, AC_DANCE, M_STAND), add(5.0f, 2.5f, 0, AC_NOD, M_STAND), add(4.2f, -2.9f, 0, AC_DANCE, M_STAND, .5f), add(-1.7f, -4.0f, 0, AC_NOD, M_STAND);
        return l;
      }();
      return pit;
    }
    static const std::vector<Post> o = {{{-9.3f, CURB, 21.0f}, 2.3f, AC_NOD, M_STAND, true},      {{-8.0f, CURB, 22.4f}, 2.8f, AC_DANCE, M_STAND, true},
                                        {{-8.6f, CURB, 24.3f}, -2.4f, AC_NOD, M_STAND, true},     {{-11.9f, CURB, 20.6f}, .9f, AC_DANCE, M_STAND, true},
                                        {{11.0f, CURB, 19.5f}, .7f, AC_WATCH, M_STAND, true},     {{13.0f, CURB, 34.6f}, -.6f, AC_WATCH, M_STAND, true},
                                        {{-22.5f, CURB, 15.2f}, 1.2f, AC_WATCH, M_STAND, true},   {{-24.6f, CURB, 24.6f}, -.5f, AC_PHOTO, M_STAND, true},
                                        {{31.4f, CURB, 20.2f}, 2.6f, AC_WATCH, M_STAND, true},    {{32.3f, CURB, 21.1f}, 2.9f, AC_WATCH, M_STAND, true},
                                        {{-30.4f, CURB, 9.8f}, -PI / 2, AC_WATCH, M_STAND, true}, {{4.4f, CURB, -8.0f}, PI / 2, AC_WATCH, M_STAND, true}};
    return o;
  }
  int settle(vec3 p, float yaw, int mode, int act) {
    int i = slot();
    if (i < 0) return -1;
    Npc &n = npc[i];
    n = Npc();
    n.on = true;
    n.id = ++ids & 0x7fff;
    n.look = randomLook(r);
    if (mode == M_SIT || n.look.bag == 2 || n.look.bag == 3) n.look.bag = 0;
    n.p = n.home = n.goal = p;
    n.yaw = n.face = yaw;
    n.dir = yawDir(yaw);
    n.mode = mode;
    n.act = act;
    n.guts = r.f();
    n.phase = r.r(0, 6);
    n.link = net.find(p, 14);
    n.a = mode == M_SIT ? 1 : 0;
    return i;
  }
  // Fills the fixed places: vendors at their carts, the skate block's regulars, some of the seats.
  void staff(bool now) {
    auto free_ = [&](vec3 p) {
      float d = len(p - me);
      return d < 85 && !crowded(p, .6f) && (now || d > (gTown.on ? 72 : 60) || !seen(p));
    };
    const auto &ps = posts();
    const bool party = gTown.on && Kit::pitParty();
    if (gTown.on && !party)
      for (int i = 0; i < NPC_N; i++)
        if (npc[i].on && npc[i].post >= 0 && !seen(npc[i].p)) drop(i);  // gone home, nobody saw when
    if (gTown.on ? party && len(vec2{me.x - Kit::PIT_X, me.z - Kit::PIT_Z}) < 110 : len(me - vec3{-10, 0, 10}) < 110)
      for (size_t k = 0; k < ps.size(); k++) {
        bool has = false;
        for (auto &n : folk()) has |= n.on && n.post == (int)k;
        if (has || !free_(ps[k].p)) continue;
        int i = settle(ps[k].p, ps[k].yaw, ps[k].mode, ps[k].act);
        if (i < 0) return;
        Npc &n = npc[i];
        n.post = (int)k;
        n.fan = ps[k].fan;
        for (int t = 0; party && t < 20 && ((n.look.hatT > 5 && n.look.hatT < 9) || n.look.wear & (WR_BELT | WR_BADGE | WR_VEST | WR_APRON | WR_BRASS | WR_TIE)); t++) n.look = randomLook(r);  // nobody comes from work in a cook's hat
        n.look.hold = 0;
        if (n.mode == M_SIT || n.look.bag == 2 || n.look.bag == 3) n.look.bag = 0;
        n.b = (float)(k % 3);
        n.lk = gWardrobe.put(n.look);
      }
    const float busy = sat(bustle(me)), h = gEnv.hour;
    const bool darkOrWet = gEnv.night() > .25f || gEnv.rain >= .4f;
    const auto seats = [&](const Site &s) {
      if (s.kind != ST_BUSSEAT && gTown.file == "london-on") {
        const int i = net.find(s.p, 10);
        if (i >= 0 && at(i).kind == WalkNet::PATH)
          return darkOrWet ? 0.f : sat(footfall(s.p, at(i)) * (s.kind == ST_LEDGE ? .045f : .31f));
      }
      return busy * (s.kind == ST_LEDGE ? .45f : 1.f);
    };
    int sat_ = 0;
    for (auto &n : folk()) sat_ += n.on && n.site >= 0 && n.mode == M_SIT;
    for (size_t k = 0; k < sites.size(); k++) {
      Site &s = sites[k];
      const bool seat = s.kind == ST_SEAT || s.kind == ST_LEDGE || s.kind == ST_PICNIC || s.kind == ST_BUSSEAT;
      if (s.who >= 0) {
        if (darkOrWet && seat && s.kind != ST_BUSSEAT && npc[s.who].mode == M_SIT && seats(s) == 0 && !seen(s.p)) drop(s.who);
        continue;
      }
      if (s.cool > 0 && (s.cool -= 1) > 0) continue;
      if (seat && (sat_ >= 16 || gEnv.rain >= .4f)) continue;
      if (!seat && s.kind != ST_WAIT && s.kind != ST_NURSE && s.kind != ST_VEND) continue;
      if (!free_(s.p)) continue;
      if (s.kind == ST_WAIT || s.kind == ST_NURSE) {
        if (fabsf(W.ground(s.p.x, s.p.z, s.p.y + .3f).y - s.p.y) > .85f) continue;  // the hall is not built yet
        const bool works = s.kind == ST_NURSE;
        const int i = settle(s.p, s.yaw, works ? M_STAND : M_SIT, works ? AC_NONE : r.chance(.4f) ? AC_PAPER : AC_REST);
        if (i < 0) return;
        Npc &n = npc[i];
        if (works) {
          n.look = roleLook(RL_NURSE, r);
          for (auto &w : Kit::wards())
            if (w.rooms == "casino" && len(w.floor(w.N * .5f, 0) - s.p) < 25) {  // dealers in black, with a red tie
              n.look = roleLook(RL_CLERK, r);
              n.look.top = n.look.pants = rgb(0x17181c), n.look.top2 = rgb(0xf0eee8), n.look.trim = rgb(0xa01c22), n.look.wear = WR_TIE, n.look.hatT = 0;
            }
        }
        n.look.bag = n.look.hold = 0;
        n.look.part = works ? PART_DRESSED : PART_INDOORS;
        n.ward = true;
        n.site = (int)k;
        s.who = i;
        n.lk = gWardrobe.put(n.look);
        continue;
      }
      if (s.kind == ST_VEND) {
        if (h < 6 || (h > 23 && busy < .5f)) continue;
        int i = settle(s.p, s.yaw, M_STAND, AC_VEND);
        if (i < 0) return;
        Npc &n = npc[i];
        Look &l = n.look;
        l = roleLook(RL_COOK, r);
        l.top = rgb(r.chance(.5f) ? 0xf0ede4 : 0x3a5a8a);
        l.topT = 0;
        l.longS = r.chance(.5f);
        l.hatT = 2;
        l.hat = rgb(r.chance(.5f) ? 0xc21d1d : 0xe0b020);
        l.wear = WR_APRON;
        n.vendor = true;
        n.hold = HD_TONGS;
        n.phone = 1;
        n.site = (int)k;
        s.who = i;
        n.lk = gWardrobe.put(l);
      } else if (r.chance((now ? .55f : .03f) * seats(s))) {
        int i = settle(s.p, s.yaw, M_SIT, r.chance(.25f) ? AC_PAPER : r.chance(.2f) ? AC_BUY : AC_REST);
        if (i < 0) return;
        Npc &n = npc[i];
        localDress(n.look,s.p,true);
        n.site = (int)k;
        s.who = i;
        n.t = r.r(30, 160);
        n.fan = s.p.x > -48 && s.p.x < 46 && s.p.z > 6 && s.p.z < 46;
        n.lk = gWardrobe.put(n.look);
        sat_++;
        if (n.act == AC_PAPER) n.look.hold = 0, n.hold = HD_PAPER, n.lk = gWardrobe.put(n.look);
      }
    }
  }

  // ---- walking ----
  int carAt(vec3 p, float pad) const {
    for (auto &c : cars.v)
      if (c.on && fabsf(c.p.x - p.x) < 8 && fabsf(c.p.z - p.z) < 8) {
        vec3 q = c.local(p);
        const vec3 h = c.s().half;
        if (fabsf(q.x) < h.x + pad && fabsf(q.z) < h.z + pad && q.y > -1.6f && q.y < 2.6f) return c.id;
      }
    return -1;
  }
  // Is the stretch of road under a crosswalk free of cars that would get there before him?
  bool roadClear(const WalkNet::Link &l, float need) const {
    vec3 rt = side(l.d);
    const float far_ = gTown.on ? 110 : 60;
    for (auto &c : cars.v) {
      if (!c.on || fabsf(c.p.x - l.p.x) > far_ || fabsf(c.p.z - l.p.z) > far_ || fabsf(c.p.y - l.p.y) > 4) continue;
      vec3 q = c.p - l.p;
      float s = dot(q, l.d), o = dot(q, rt);
      if (s < -1 || s > l.len + 1) continue;
      float v = -dot(c.v, rt) * sgn(o), gap = fabsf(o) - c.s().half.x - 1.8f;
      if (gap < 0 && len(c.v) > .6f) return false;
      if (l.nd >= 0 && c.mode == VM_RAIL && c.lane >= 0 && gap > -2 * c.s().half.x &&
          gMap.light(l.nd, l.ph, gTime - 10) != SG_RED) {  // whom the lights have caught in the middle is let out first, for ten seconds
        const Lane &q = gMap.lane[c.lane];
        const vec3 e = q.p.back() - l.p;
        if (q.link && q.n0 == l.nd && gMap.lamp(q, gTime) != SG_GREEN &&
            (gap < 0 || (fabsf(dot(e, rt)) < 5 && dot(e, l.d) > 0 && dot(e, l.d) < l.len && o * dot(gMap.node[l.nd].p - l.p, rt) > 0)))
          return false;
      }
      if (gap < 0 && gap > -2 * c.s().half.x) continue;
      if (v > .8f && gap / v < need) return false;
    }
    return true;
  }
  bool mayCross(const Npc &n, const WalkNet::Link &l) const {
    float T = l.len / 1.9f;
    if (l.nd >= 0) {
      if (gMap.walk(l.nd, l.ph, gTime, clampf(T - 1.5f, 4, 12)) && roadClear(l, 2.2f)) return true;
      return n.jay && len(l.p - me) < 70 && gMap.light(l.nd, l.ph, gTime) != SG_GREEN && roadClear(l, T + 1.5f);
    }
    return roadClear(l, T * .8f);
  }
  // Which way at the next corner: seldom back, gladly over the road when the light allows it. away: the danger he runs from.
  int choose(bool jog, int from, const vec3 *away = nullptr) {
    const auto &l = at(from);
    const auto &out = net.node[l.b].out;
    int best = l.rev;
    float bw = -1;
    for (int o : out) {
      if (o == l.rev && out.size() > 1) continue;
      const auto &q = at(o);
      float w = r.f() + .25f * std::max(0.f, dot(q.d, l.d));
      if (away)
        w = dot(q.d, norm(flat(q.p - *away))) + .2f * r.f() - (q.kind == WalkNet::CROSS && !roadClear(q, 3) ? 2.f : 0.f);
      else {
        if (q.kind == WalkNet::CROSS) {
          w *= q.nd < 0 ? .6f : .45f;
          if (q.nd >= 0 && gMap.walk(q.nd, q.ph, gTime, 6)) w += .55f;
          if (len(q.p + q.d * q.len - me) > 100) w *= .5f;
        }
        if (jog && (q.kind == WalkNet::DRIVE || q.kind == WalkNet::PIER || q.kind == WalkNet::DECK || (gTown.on && q.kind == WalkNet::PATH))) w += .8f;
        if (jog && q.kind == WalkNet::CROSS) w -= .5f;
        if (l.kind == WalkNet::DRIVE && q.kind != WalkNet::DRIVE && !jog) w += .2f;
        if (l.kind == WalkNet::PLAZA && q.kind == WalkNet::PLAZA) w += .5f;
      }
      if (w > bw) {
        bw = w;
        best = o;
      }
    }
    return best;
  }
  // Moves n's goal along his link and over to the next one. Returns false while he has to wait at the kerb.
  bool follow(Npc &n, float ahead, bool panic) {
    const auto *l = &at(n.link);
    float s = dot(n.p - l->p, l->d);
    if (n.next < 0 || at(n.next).a != l->b) n.next = choose(n.jog, n.link, panic ? &n.from : nullptr);
    const auto *x = &at(n.next);
    bool cross = x->kind == WalkNet::CROSS && l->kind != WalkNet::CROSS,
         go = !cross || panic || (n.lead || n.mate < 0 ? s < l->len - 2.6f || mayCross(n, *x) : true);
    if (cross && go && !panic && s > l->len - 2.6f && n.bite <= 0) n.bite = 3;  // he has made up his mind and does not turn back for a few seconds
    if (cross && !go && n.bite > 0) go = true;
    // On the way back the goal meets him half the lookahead before the end.
    float turn = n.next == l->rev ? 1.8f : dot(x->d, l->d) < .5f && !cross ? 1.5f : .8f;
    if (gTown.on && l->kind == WalkNet::PATH) turn = std::min(turn, l->len * .45f);
    if (s > l->len - turn && go) {
      n.link = n.next;
      n.next = -1;
      l = &at(n.link);
      n.next = choose(n.jog, n.link, panic ? &n.from : nullptr);
      x = &at(n.next);
      s = dot(n.p - l->p, l->d);
      n.lat = clampf(n.lat, l->lo, l->hi);
      if (l->kind != WalkNet::CROSS && !panic) n.lat = damp(n.lat, r.r(l->lo, l->hi) * .8f, 1, .7f);
    }
    float t = s + ahead;
    if (gTown.on && l->kind == WalkNet::PATH && n.next == l->rev) t = std::min(t, l->len);
    vec3 rt = side(l->d);
    if (t <= l->len || (cross && !go)) {
      n.goal = l->p + l->d * std::min(t, l->len + (cross && !go ? 0.f : 9.f)) + rt * n.lat;
      if (cross && !go && s > l->len - 2.6f) {
        if (gTown.on && l->kind == WalkNet::PATH) n.goal = x->p - x->d * .25f;
        else n.goal = l->p + l->d * l->len + x->d * 1.25f + side(x->d) * clampf(n.lat, -1.5f, 1.5f);
        return false;
      }
    } else {
      const float over = gTown.on && x->kind == WalkNet::PATH ? std::min(x->len, t - l->len) : t - l->len;
      n.goal = x->p + x->d * over + side(x->d) * clampf(n.lat, x->lo, x->hi);
    }
    return true;
  }
  // Picks a heading towards the goal that is free of walls, things, cars and people, and slows him behind others. Called a few times a second for each person.
  void steer(Npc &n, int i, float speed, bool keep) {
    vec3 g = flat(n.goal - n.p);
    float D = len(g);
    if (D < .04f) {
      n.slow = 0;
      return;
    }
    g = g / D;
    const float base = toYaw(g), was = toYaw(n.dir);
    static const float off[] = {0, .3f, -.3f, .6f, -.6f, .95f, -.95f, 1.35f, -1.35f, 1.9f, -1.9f}, T[] = {.35f, .7f, 1.1f, 1.6f, 2.2f};
    const Solid *sol[64];
    int ns = 0;
    const float y = n.p.y, pad = .30f;
    W.near(n.p.x, n.p.z, 2.6f, [&](int, const Solid &s) {
      float u, v;
      if (ns < 64 && std::max(s.ya, s.yb) > y + .30f && s.y0 < y + 1.75f && s.local(n.p.x, n.p.z, u, v, 2.6f)) sol[ns++] = &s;
      return false;
    });
    const Vehicle *car[8];
    int nc = 0;
    for (auto &c : cars.v)
      if (nc < 8 && c.on && fabsf(c.p.x - n.p.x) < 9 && fabsf(c.p.z - n.p.z) < 9 && fabsf(c.p.y - y) < 3) car[nc++] = &c;
    const Npc *per[12];
    int np = 0;
    bool me_ = false;
    for (int k = 0; k < NPC_N && np < 12; k++)
      if (k != i && npc[k].on && k != n.mate && fabsf(npc[k].p.x - n.p.x) < 3.6f && fabsf(npc[k].p.z - n.p.z) < 3.6f && fabsf(npc[k].p.y - y) < 1.4f)
        per[np++] = &npc[k];
    me_ = len(me - n.p) < 4 && spd < 3 && hero.veh < 0;
    const auto *l = n.link >= 0 && keep ? &at(n.link) : nullptr;
    const bool edge = !l || l->kind == WalkNet::PLAZA || l->kind == WalkNet::PIER || l->kind == WalkNet::DECK || l->kind == WalkNet::PATH;
    float bc = 1e9f, bf = 0;
    vec3 bd = g;
    for (float o : off) {
      float c = fabsf(o) * .60f - .05f * o + .14f * fabsf(wrapPi(base + o - was)), fr = 2.4f;
      if (c >= bc) continue;  // Obstacles can only add to the cost.
      vec3 d = yawDir(base + o);
      for (float t : T) {
        if (t > D + .3f) break;
        vec3 q = n.p + d * t;
        bool hit = false;
        for (int k = 0; k < ns && !hit; k++) {
          float u, v;
          hit = sol[k]->local(q.x, q.z, u, v, pad) && sol[k]->top(clampf(u, -sol[k]->hx, sol[k]->hx)) > y + .36f;
        }
        for (int k = 0; k < nc && !hit; k++) {
          vec3 w = car[k]->local(q);
          const vec3 h = car[k]->s().half;
          hit = fabsf(w.x) < h.x + pad && fabsf(w.z) < h.z + pad;
        }
        if (!hit && edge && t > .6f && t < 1.7f) {
          const Ground ground = W.ground(q.x, q.z, y + .6f);
          hit = ground.y < y - .55f;
          if (!hit && gTown.on && l && l->kind == WalkNet::PATH && (n.next < 0 || at(n.next).kind != WalkNet::CROSS))
            hit = ground.surf == SF_WATER || (ground.surf == SF_ASPHALT && gMap.nearest(q, nullptr, {}, true, 3.2f) >= 0);
        }
        if (hit) {
          fr = t - .2f;
          break;
        }
      }
      if (fr < 2.3f) c += 9 * (1 - fr / 2.4f) + (fr < .3f ? 25 : 0);
      if (l) {
        vec3 q = n.p + d * std::min(1.7f, D) - l->p;
        float e = dot(q, side(l->d)), over = std::max(l->lo - .2f - e, e - l->hi - .2f), was_ = dot(n.p - l->p, side(l->d));
        if (over > 0 && dot(q, l->d) > 1 && dot(q, l->d) < l->len - 1) c += std::min(over, 2.f) * 4 + (was_ > l->lo - .3f && was_ < l->hi + .3f ? 1.f : 0.f);
      }
      for (int k = -1; k < np; k++) {
        if (k < 0 && !me_) continue;
        vec3 a = flat((k < 0 ? me : per[k]->p) - n.p), rel = d * speed - (k < 0 ? flat(mv) : per[k]->v);
        float ww = dot(rel, rel), t = ww > 1e-3f ? clampf(dot(a, rel) / ww, 0, 2.4f) : 0, md = len(a - rel * t),
              R = k < 0 ? .8f : .66f + (per[k]->kit & KT_DOG ? .3f : 0);
        if (md < R) c += (R - md) / R * 2.4f / (.35f + t);
      }
      if (c < bc) {
        bc = c;
        bd = d;
        bf = fr;
      }
    }
    n.dir = bd;
    float sl = bf < .32f ? 0 : sat(bf / .8f);
    for (int k = 0; k < np; k++) {
      vec3 a = flat(per[k]->p - n.p);
      float ah = dot(a, bd);
      if (ah > .1f && ah < 1.25f && fabsf(dot(a, side(bd))) < .42f) {
        float vf = std::max(0.f, dot(per[k]->v, bd));
        sl = std::min(sl, clampf((vf + (ah - .72f) * 1.5f) / std::max(.3f, speed), .0f, 1.f));
      }
    }
    bool halts = false;
    if (l && l->kind == WalkNet::CROSS && l->nd >= 0 && gMap.light(l->nd, l->ph, gTime - 6) != SG_RED)
      for (int k = 0; k < nc; k++) {  // he stops for a car the lights have caught in the junction
        const Vehicle &c = *car[k];
        if (c.mode != VM_RAIL || c.lane < 0 || len(c.v) > 2.5f || !gMap.lane[c.lane].link || gMap.lane[c.lane].n0 != l->nd ||
            gMap.lamp(gMap.lane[c.lane], gTime) == SG_GREEN || (n.lets > 2.5f && len(c.v) < .3f))
          continue;
        const vec3 w = c.local(n.p), t = c.local(n.p + bd * 1.3f), h = c.s().half;
        if (!(w.x > 0 && fabsf(w.z) < h.z + .9f) && (fabsf(t.z) < h.z + .9f || w.z * t.z < 0) && t.x > h.x && t.x < h.x + 6) sl = 0, halts = true;
      }
    n.lets = halts ? n.lets + n.think : std::max(0.f, n.lets - n.think * .1f);
    n.slow = sl;
  }
  static constexpr float BODY = .40f;  // two of them never come closer than that, middle to middle; only a pair on a bench or in somebody's arms may
  // Keeps people out of each other. Soft at the elbows, so a crowd squeezes past, but nobody goes through a body: two who meet head on slide by to the right.
  void apart(float dt) {
    static int id[NPC_N];
    int n = 0;
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && npc[i].rag < 0 && npc[i].mode != M_DOWN) id[n++] = i;
    for (int a = 0; a < n; a++) {
      Npc &p = npc[id[a]];
      for (int b = a + 1; b < n; b++) {
        Npc &q = npc[id[b]];
        float dx = q.p.x - p.p.x, dz = q.p.z - p.p.z, m = dx * dx + dz * dz;
        if (m > .3f || fabsf(p.p.y - q.p.y) > 1.2f) continue;
        float L = sqrtf(m), R = p.mate == id[b] ? .46f : .54f;
        if (L >= R) continue;
        vec3 u = L > .01f ? vec3{dx / L, 0, dz / L} : yawDir((float)id[a]);
        bool fa = p.mode == M_SIT || p.mode == M_STAND || p.mode == M_PUPPET, fb = q.mode == M_SIT || q.mode == M_STAND || q.mode == M_PUPPET;
        if (fa && fb) continue;
        float k = (R - L) * std::min(1.f, 9 * dt);
        if (L < BODY) {
          k = std::max(k, std::min(BODY - L, 3 * dt));  // at most as fast as two who walk towards each other
          const vec3 w = q.v - p.v;
          if (dot(w, u) < -.3f) u = norm(u + vec3{u.z, 0, -u.x} * .7f);
        }
        if (!fa) p.p -= u * (fb ? k : k * .5f);
        if (!fb) q.p += u * (fa ? k : k * .5f);
      }
    }
  }
  // ---- voices ----
  static bool up(const Npc &n) { return n.on && n.rag < 0 && n.mode != M_DOWN && n.mode != M_DIVE; }  // on his feet and able to react
  static bool upset(const Npc &n) {
    return n.mode == M_FLEE || n.mode == M_COWER || n.mode == M_FIGHT || n.mode == M_CHASE || n.mode == M_HANDS || n.mode == M_DIVE;
  }
  // One voice at a time in a huddle, and nothing that was heard a moment ago. loud: he speaks over whatever is being said.
  float karma = 0;  // his, -1..1: people feel it
  // -1 short with him, 1 sorry and glad to see him. At either end all of them, about none of them in the middle.
  int mood() {
    const float k = gTown.on ? clampf(karma * 1.12f, -1, 1) : 0;
    return r.chance(fabsf(k)) ? (k < 0 ? -1 : 1) : 0;
  }
  void speak(Npc &n, const Lines &l, bool loud = false, bool him = true) {  // him: it is said to the player
    if ((n.sayT > 0 && !loud) || len(n.p - me) > 24) return;
    int near = 0;
    for (auto &m : folk())
      if (&m != &n && m.on && m.sayT > .3f && m.say) {
        near += len(m.p - me) < 22;
        if (!loud && len(m.p - n.p) < 4.5f) return;
      }
    if (near >= (loud ? 6 : 4)) return;
    const char *w = nullptr, *again = nullptr;
    const bool cold = gEnv.season == Env::WINTER || gEnv.air() < 4, fair = !cold && gEnv.air() > 19 && gEnv.rain < .1f && gEnv.night() < .5f;
    const Kit::Past *past = &l == &L_CHAT || &l == &L_WALK || &l == &L_NIGHT || &l == &L_PARK ? Kit::pastNear({n.p.x, n.p.z}, 90) : nullptr;  // what stood here, for those who knew it
    const Voices &vo = voices_();
    voiced(n);
    const int feel = l.KIND && him ? mood() : 0;
    n.feel = (int8_t)feel;
    const char *const *own = feel < 0 ? l.GRUFF : feel > 0 ? l.KIND : l.PLAIN;
    const int nOwn = feel < 0 ? l.nGRUFF : feel > 0 ? l.nKIND : l.nPLAIN;
    for (int k = 0; k < 14; k++) {
      const char *q = own && gTown.on && (feel || r.i(l.nHere + nOwn) < nOwn * 2) ? own[r.i(nOwn)]
                      : past && k < 3 && r.chance(.4f)                             ? past->say[r.i((int)past->say.size())]
                      : gTown.on && l.here                                         ? l.here[r.i(l.nHere)]
                                                                                   : here(l.v[r.i(l.n)]);
      if (!feel && l.KIND && gTown.on && l.felt(q)) continue;
      if ((*q == '*' && !cold) || (*q == '+' && !fair)) continue;
      q += *q == '*' || *q == '+';
      if (vo.on() && k < 10 && !(past && k < 3) && vo.find(n.voice, q) < 0) continue;  // rather something he can say aloud
      bool old = false, just = false;
      for (const char *h : heard) old |= h == q;
      if (!old) {
        w = q;
        break;
      }
      for (int j = 1; j < 7; j++) just |= heard[(heardAt - j) & 31] == q;
      if (own && !just && (!again || vo.find(n.voice, q) >= 0)) again = q;  // the lists of a mood are short: rather once more than nothing
    }
    if (!w) w = again;
    if (!w) return;
    heard[heardAt++ & 31] = w;
    n.say = w;
    n.sayT = 1.5f + .034f * (float)strlen(w);
    n.aloud = false;
    if (const int c = vo.on() ? vo.find(n.voice, w) : -1; c >= 0) {
      const Lines *calm[] = {&L_WALK, &L_CHAT, &L_PHONE, &L_THANKS, &L_STARE, &L_BIZ, &L_PAPER, &L_NIGHT, &L_PARK, &L_RAIN, &L_BRIDGE, &L_BUY, &L_DOG, &L_ROAD, &L_TOURIST, &L_WATCH, &L_COPS, &L_PIC, &L_LOOK, &L_JOG},
                  *mid[] = {&L_NEAR, &L_BUMP, &L_GASP, &L_HORN, &L_RISE, &L_CRASH, &L_STUNT, &L_AIMED, &L_VEND, &L_DANCE};
      float vol = 1;
      for (auto *q : calm) vol = q == &l ? .22f : vol;
      for (auto *q : mid) vol = q == &l ? .5f : vol;
      aloud(n, c, vol);
      n.sayT = std::max(n.sayT, vo.secs(c) + .3f), n.aloud = true;
    }
  }
  static void voiced(Npc &n) {  // his for good
    if (!voices_().on() || n.voice >= 0) return;
    const float lum = dot(n.look.skin, vec3{.3f, .6f, .1f});
    n.tone = (uint32_t)(n.look.seed * 31 + n.look.face * 7 + (int)(n.look.scale * 1000) + (int)(n.look.hair.x * 997));
    n.voice = voices_().pick(n.look.fem, n.look.age, sat((lum - .2f) / .5f), n.tone);
  }
  static void aloud(const Npc &n, int clip, float vol) { snd.voice(clip, n.p + vec3{0, 1.6f, 0}, vol, .95f + .1f * (n.tone % 101) / 100.f, (uint32_t)n.id + 1); }
  void shout(Npc &n, float vol, bool him = false) {  // him: at the player, so by his karma
    if (n.aloud && n.sayT > 0) return;  // he is saying something
    const int feel = him ? mood() : 0;
    if (feel > 0 || (him && n.sayT > 0 && n.feel > 0)) return;
    voiced(n);
    if (const int c = voices_().on() ? voices_().find(n.voice, feel < 0 || (!(him && gTown.on) && r.chance(.5f)) ? "Hey! Watch it!" : "Whoa, whoa, whoa!") : -1; c >= 0)
      aloud(n, c, std::min(1.f, vol * 2));
    else
      noiseAt(SX_SHOUT, n.p, vol, n.look.fem ? r.r(1.45f, 1.7f) : r.r(.85f, 1.05f));
  }
  void look(Npc &n, vec3 at, float t) {
    n.eye = at;
    n.eyeT = std::max(n.eyeT, t);
  }
  // A big combo was banked, or somebody flew over a taxi: whoever saw it goes off.
  void cheer(vec3 at, float amt) { applaud(at, amt, 24, L_CHEER); }
  // A small trick: whoever is close looks up, and one or two like it.
  void admire(vec3 at) {
    int c = 0;
    for (auto &n : folk())
      if (up(n) && !upset(n) && len(n.p - at) < 12) {
        look(n, at, 1.8f);
        if (c < 3 && n.hypeT <= 0 && r.chance(.3f)) n.hype = r.r(.25f, .45f), n.hypeT = r.r(.2f, .8f), n.lines = &L_CHEER, c++;
      }
  }
  void applaud(vec3 at, float amt, float R, const Lines &l) {
    int c = 0;
    for (auto &n : folk())
      if (up(n) && !upset(n) && len(n.p - at) < R) {
        n.hype = amt * r.r(.6f, 1);
        n.hypeT = r.r(.05f, .5f);
        n.lines = &l;
        look(n, at, 2.5f);
        c++;
      }
    if (c) noiseAt(SX_CHEER, at, (.30f * amt + .12f) * sat(.5f + c * .1f), r.r(.95f, 1.08f));
  }
  void gasp(vec3 at, const Lines &l) {
    int c = 0;
    for (auto &n : folk())
      if (up(n) && !upset(n) && len(n.p - at) < 15) {
        n.react = std::max(n.react, .55f);
        look(n, at, 2.5f);
        if (r.chance(.4f)) speak(n, l);
        c++;
      }
    if (c) noiseAt(SX_OOH, at, .16f + .02f * std::min(c, 8), r.r(.95f, 1.05f));
  }

  // ---- changes of heart ----
  // Back to the ordinary business of the day.
#include "mall_life.inc"
  void resume(Npc &n) {
    if (n.mall) {
      n.mode = M_WALK, n.act = AC_NONE, n.hold = HD_NONE;
      n.t = n.a = n.b = n.fuss = n.dread = 0;
      n.next = n.link = n.seatProp = -1;
      n.goal = n.p, n.stopT = r.r(8, 28);
      if (n.mall != GUARD) n.mall = CUSTOMER;
      return;
    }
    if (n.ward) {
      n.act = AC_NONE;
      n.hold = HD_NONE;
      n.t = n.a = n.b = n.fuss = n.dread = 0;
      n.next = n.link = -1;
      if (n.site >= 0 && sites[n.site].kind == ST_WAIT && len(n.p - sites[n.site].p) < 1.5f) return sit(n, sites[n.site]);
      n.mode = M_STAND;
      if (n.site < 0 || sites[n.site].kind == ST_WAIT) n.home = n.p;
      n.goal = n.home;
      n.face = n.yaw;
      return;
    }
    if (!n.vendor && !n.ward) leave(n);
    n.act = AC_NONE;
    n.hold = HD_NONE;
    n.t = n.a = n.b = 0;
    n.next = -1;
    n.stopT = r.r(12, 50);
    n.dread = 0;
    if (n.puppet) {
      n.mode = M_PUPPET;
      return;
    }
    if (n.vendor) {
      n.mode = M_STAND;
      n.act = AC_VEND;
      return;
    }
    if (n.post >= 0) {
      n.mode = M_STAND;
      n.act = posts()[n.post].act;
      n.b = (float)(n.post % 3);
      return;
    }
    int l = n.link >= 0 && len(at(n.link).p + at(n.link).d * clampf(dot(n.p - at(n.link).p, at(n.link).d), 0, at(n.link).len) - n.p) < 6 ? n.link
                                                                                                                                         : net.find(n.p, 34);
    if (l < 0 && gTown.on) l = net.find(n.p, 150);  // out of a car in the middle of a wide crossing: there he would stand in the way for good
    if (l < 0) {
      n.mode = M_STAND;
      n.home = n.goal = n.p;
      n.face = n.yaw;
      return;
    }
    if (dot(at(l).d, yawDir(n.yaw)) < 0) l = at(l).rev;
    n.link = l;
    n.mode = M_WALK;
    n.lat = clampf(dot(n.p - at(l).p, side(at(l).d)), at(l).lo, at(l).hi);
  }
  void startle(Npc &n, vec3 at, float k) {
    n.react = std::max(n.react, k);
    look(n, at, 1.8f);
  }
  // Runs from a place for t seconds; the timid duck where they are when it is close.
  void flee(int i, vec3 from, float t) {
    Npc &n = npc[i];
    if (!up(n) || n.puppet) return;
    n.dread = 0;
    n.from = from;
    if (n.mode == M_FLEE || n.mode == M_COWER) {
      n.fuss = std::max(n.fuss, n.t + t * .7f);
      return;
    }
    bool sat_ = n.mode == M_SIT;
    part(i);
    if (!n.vendor && !n.ward) leave(n);
    if (sat_) unseat(n);
    n.act = AC_NONE;
    n.hold = HD_NONE;
    n.kit &= ~KT_UMBRELLA;
    n.t = n.a = 0;
    n.fuss = t * r.r(.8f, 1.3f);
    n.next = -1;
    n.think = 0;
    if (n.ward || (len(n.p - from) < 13 && n.guts < .26f)) {
      n.mode = M_COWER;
      n.fuss = t * r.r(.5f, .9f);
      return;
    }
    n.mode = M_FLEE;
    if (n.mall) return;
    int l = net.find(n.p, 30);
    if (l >= 0) n.link = l;
    if (n.link >= 0) {
      const auto &q = at(n.link);
      if (dot(q.d, n.p - from) < 0) n.link = q.rev;
      n.lat = clampf(dot(n.p - at(n.link).p, side(at(n.link).d)), at(n.link).lo, at(n.link).hi);
    }
  }
  // Something frightening at `at`: everybody within R hears it and most of them run, the nearest first.
  void alarm(vec3 at, float R, const Lines &l, float t) {
    float best = 1e9f;
    int who = -1;
    for (int i = 0; i < NPC_N; i++) {
      Npc &n = npc[i];
      if (!up(n) || n.puppet) continue;
      float d = len(n.p - at);
      if (d > R) continue;
      if (n.mode == M_FLEE || n.mode == M_COWER) {
        n.from = at;
        n.fuss = std::max(n.fuss, n.t + t * .5f);
        continue;
      }
      startle(n, at, d < R * .5f ? .9f : .5f);
      if (n.mode == M_FIGHT && r.chance(.5f)) continue;
      if (n.dread <= 0 && r.chance(1.1f - .7f * d / R)) {
        n.dread = r.r(.06f, .35f) + d * .012f;
        n.from = at;
        n.fuss = t;
        n.lines = &l;
        if (d < best) {
          best = d;
          who = i;
        }
      }
    }
    if (who >= 0 && fightT <= 0) {
      fightT = .8f;
      noiseAt(SX_SCREAM, npc[who].p, .5f, r.r(.92f, 1.12f));
    }
  }
  // Curious people come over, keep to their own pavement, and stand around it.
  void gather(vec3 at_, float R, float share, const Lines &l) {
    int c = 0;
    for (auto &n : folk()) c += n.on && n.mode == M_GAWK && len(n.eye - at_) < 6;
    for (int i = 0; i < NPC_N && c < 11; i++) {
      Npc &n = npc[i];
      if (!up(n) || upset(n) || n.mode == M_GAWK || n.vendor || n.ward || n.post >= 0 || n.jog || n.puppet || n.link < 0 || n.want == 0 ||
          (n.mode == M_SIT && !r.chance(.3f)))
        continue;
      float d = len(n.p - at_);
      if (d > R || !r.chance(share)) continue;
      if (at(n.link).kind == WalkNet::CROSS) continue;
      const auto &q = at(n.link);
      float s = dot(at_ - q.p, q.d) + r.r(-3.2f, 3.2f), o = dot(at_ - q.p, side(q.d)), e = clampf(o, q.lo, q.hi);
      if (s < -9 || s > q.len + 9) continue;
      s = clampf(s, .5f, q.len - .5f);
      e = clampf(e - sgn(e) * r.r(0, 1.3f), q.lo, q.hi);
      vec3 g = q.p + q.d * s + side(q.d) * e, u = flat(g - at_);
      float m = len(u);
      if (m < 2.6f) g += (m > .1f ? u / m : q.d) * (2.6f - m);
      if (crowded(g, .55f, i)) continue;
      if (n.mode == M_SIT) unseat(n);
      part(i);
      leave(n);
      n.mode = M_GAWK;
      n.goal = g;
      n.goal.y = n.p.y;
      n.t = 0;
      n.fuss = r.r(9, 24);
      n.act = r.chance(.22f) ? AC_PHOTO : r.chance(.18f) ? AC_COPS : AC_NONE;
      n.hold = HD_NONE;
      n.lines = &l;
      look(n, at_, n.fuss);
      c++;
    }
  }
  // How many people within r metres of p can see what goes on there.
  int witness(vec3 p, float r_) const {
    int c = 0;
    for (auto &n : folk())
      if (up(n) && !n.puppet && n.mode != M_COWER && len(n.p - p) < r_ && W.clear(n.p + vec3{0, 1.6f, 0}, p + vec3{0, 1.2f, 0})) c++;
    return c;
  }
  // Somebody saw it, and somebody has a telephone.
  void report(vec3 at, float R, float share) {
    if (calling > 0) return;
    for (int k = 0, i0 = r.i(NPC_N); k < NPC_N; k++) {
      int i = (i0 + k) % NPC_N;
      Npc &n = npc[i];
      if (!up(n) || n.puppet || n.vendor || n.mode == M_COWER || n.mode == M_FIGHT || n.mode == M_SIT || n.look.hold || n.kit) continue;
      float d = len(n.p - at);
      if (d > R || d < 5 || !r.chance(share) || !W.clear(n.p + vec3{0, 1.6f, 0}, at + vec3{0, 1.2f, 0})) continue;
      part(i);
      leave(n);
      n.mode = M_ACT;
      n.act = AC_COPS;
      n.t = r.r(6, 9);
      n.face = toYaw(at - n.p);
      n.eye = at;
      n.eyeT = n.t;
      n.goal = n.p;
      n.from = at;
      calling = 12;
      return;
    }
  }

  // ---- what just happened ----
  void hear(float dt, bool bailed) {
    if (bailed && !wasBailed) gasp(me, L_GASP);
    wasBailed = bailed;
    calling -= dt;
    for (const Event &e : gEvents.last) switch (e.type) {
        case EV_SHOT:
          alarm(e.p, 44, L_GUN, 11);
          if (e.by == 0) report(e.p, 60, .3f);
          break;
        case EV_EXPLODE:
          for (int i = 0; i < NPC_N; i++)
            if (npc[i].on) {
              vec3 d = npc[i].p + vec3{0, .9f, 0} - e.p;
              float l = len(d);
              if (l < 9) {
                float k = 1 - l / 9;
                hit(i, npc[i].p + vec3{0, .8f, 0}, norm(d) * (3 + 11 * k) + vec3{0, 2 + 4 * k, 0}, k * 1.2f);
              }
            }
          alarm(e.p, 62, L_BOOM, 14);
          report(e.p, 90, .5f);
          break;
        case EV_WRECKED:
          gather(e.p, 30, .3f, L_LOOK);
          break;
        case EV_PUNCH:
          if (e.who >= 0 && e.who < PED_HERO) {
            brawl(e.p, e.who);
          }
          break;
        case EV_JACK:
          if (e.by == 0) {
            for (auto &n : folk())
              if (up(n) && len(n.p - e.p) < 16) startle(n, e.p, .5f);
            report(e.p, 45, .5f);
          }
          break;
        case EV_CRASH:
          if (e.mag > 4.5f) {
            bool first = true;
            for (auto &n : folk())
              if (up(n) && !upset(n)) {
                float d = len(n.p - e.p);
                if (d > 12 + e.mag * 1.4f) continue;
                startle(n, e.p, d < 9 ? .8f : .35f);
                if (first && d < 22 && r.chance(.3f)) {
                  speak(n, L_CRASH);
                  first = false;
                }
              }
            if (e.mag > 8 && gawkT <= 0) {
              gawkT = 5;
              gather(e.p, 26, .4f, L_LOOK);
              if (e.by == 0) report(e.p, 40, .25f);
            }
          }
          break;
        case EV_PED_HIT:
          struck(e);
          break;
        case EV_HORN: {
          int c = 0;
          for (auto &n : folk())
            if (up(n) && !upset(n) && len(n.p - e.p) < 9 && ++c < 5) {
              startle(n, e.p, len(n.p - e.p) < 5 ? .6f : .2f);
              if (n.link >= 0 && at(n.link).kind == WalkNet::CROSS && r.chance(.3f)) speak(n, L_HORN, false, e.by == DR_PLAYER);
            }
          break;
        }
        case EV_TRICK:
          applaud(e.p, sat(e.mag / 4000.f + .35f), 30, L_STUNT);
          break;
        case EV_AIR:
          if (e.by == 0 && e.mag > .8f) applaud(e.p, sat(e.mag * .45f), 34, L_STUNT);
          break;
        case EV_BAIL:
          if (e.by == 0) gasp(e.p, L_GASP);
          break;
        case EV_SPLASH:
          gasp(e.p, L_SPLASH);
          if (e.mag > 3) gather(e.p, 30, .3f, L_SPLASH);
          break;
        case EV_WASTED:
          gather(e.p, 24, .4f, L_LOOK);
          break;
        default:
          break;
      }
    gawkT -= dt;
  }
  // A fight breaks out: some leave, some watch, somebody always knows better.
  void brawl(vec3 at, int victim) {
    for (int i = 0; i < NPC_N; i++) {
      Npc &n = npc[i];
      if (i == victim || !up(n) || upset(n) || n.puppet) continue;
      float d = len(n.p - at);
      if (d > 13) continue;
      startle(n, at, d < 5 ? .7f : .3f);
      if (fightT > 0) continue;
      if (n.guts < .34f && d < 9) {
        n.dread = r.r(.1f, .6f);
        n.from = at;
        n.fuss = 7;
        n.lines = &L_FLEE;
      } else if (r.chance(.25f))
        speak(n, L_FIGHT);
    }
    if (fightT <= 0) {
      fightT = 3;
      gather(at, 14, .45f, L_FIGHT);
      report(at, 40, .4f);
      noiseAt(SX_OOH, at, .22f, r.r(.95f, 1.05f));
    }
  }
  // A vehicle ran into somebody.
  void struck(const Event &e) {
    if (e.who < 0 || e.who >= NPC_N) {
      if (e.by != 0) gather(e.p, 22, .4f, L_LOOK);
      return;
    }
    Npc &n = npc[e.who];
    if (!n.on || gTime - hitT[e.who] < .03f) return;
    const Vehicle *c = nullptr;
    float bd = 6;
    for (auto &q : cars.v)
      if (q.on && len(q.v) > .7f) {
        vec3 l = q.local(n.p);
        float d = len(vec3{std::max(0.f, fabsf(l.x) - q.s().half.x), 0, std::max(0.f, fabsf(l.z) - q.s().half.z)});
        if (d < bd) {
          bd = d;
          c = &q;
        }
      }
    if (!c || n.rag >= 0) return;
    vec3 cv = flat(c->v), out = flat(n.p - c->p);
    out = norm(out - norm(cv) * dot(out, norm(cv)) * .4f);
    if (e.mag < 2.4f) {
      n.slide = out * (1.2f + e.mag * .5f);
      n.stun = .5f;
      n.react = 1;
      speak(n, L_DODGE, false, e.by == 0);
      shout(n, .3f, e.by == 0);
      if (!upset(n)) {
        n.dread = .4f;
        n.from = c->p;
        n.fuss = 4;
      }
      return;
    }
    float v = std::min(len(cv), 24.f);
    hit(e.who, n.p + vec3{0, .7f + r.r(-.2f, .2f), 0}, cv * .85f + out * (1 + v * .10f) + vec3{0, 1.2f + v * .13f, 0}, sat((v - 4) / 13) * r.r(.8f, 1.2f));
    const int by = cars.culprit(*c);
    n.by = by;
    for (auto &m : folk())
      if (up(m) && !upset(m) && len(m.p - n.p) < 20) startle(m, n.p, .8f);
    noiseAt(SX_OOH, n.p, .3f, r.r(.9f, 1.05f));
    gather(n.p, 26, .5f, L_LOOK);
    if (by == DR_PLAYER) report(n.p, 60, .7f);
  }

  // ---- being hit ----
  // A free ragdoll. When all are taken, whoever has been lying still the longest, best out of sight, goes on lying there without one.
  int limp(int i) {
    for (int k = 0; k < RAG_N; k++)
      if (ragOf[k] < 0) {
        ragOf[k] = i;
        return k;
      }
    int b = -1;
    float bs = -1;
    for (int k = 0; k < RAG_N; k++) {
      const Npc &n = npc[ragOf[k]];
      float s = rag[k].t + rag[k].still * 3 + (n.hp <= 0 ? 4 : 0) + (seen(n.p) ? 0 : 30) + len(n.p - me) * .1f;
      if (rag[k].upT >= 0) s += 6;
      if (s > bs) {
        bs = s;
        b = k;
      }
    }
    Npc &o = npc[ragOf[b]];
    vec3 u = flat(rag[b].p[J_NECK] - rag[b].p[J_PELVIS]);
    if (rag[b].upT >= 0) {
      o.p = rag[b].foot;
      o.yaw = rag[b].yaw;
      o.rag = -1;
      o.v = {0, 0, 0};
      resume(o);
    } else {
      o.yaw = toYaw(u) + PI;
      o.rag = -1;
      o.mode = M_DOWN;
      o.downT = 6;
    }
    ragOf[b] = i;
    return b;
  }
  // Shot: nobody gets up from that as from a stumble. Who is still alive lies there for a good while.
  void shot(int i) {
    if (i >= NPC_N) return lawShot(i);
    Npc &n = npc[i];
    if (n.on && n.hp > 0 && (n.rag >= 0 || n.mode == M_DOWN)) n.lie = r.r(22, 45);
  }
  // A blow at a point, dv is the change of speed it gives, dmg how much of him it takes (1 is all). Light ones stagger, harder ones floor him.
  void hit(int i, vec3 at_, vec3 dv, float dmg) {
    if (i >= NPC_N) {
      lawHit(i, at_, dv, dmg);
      return;
    }
    Npc &n = npc[i];
    if (!n.on) return;
    hitT[i] = gTime;
    n.hp -= dmg;
    n.by = 0;
    float k = len(dv);
    vec3 from = n.p - norm(flat(dv)) * 1.2f;
    if (n.rag >= 0) {
      if (rag[n.rag].upT >= 0) {
        Skel s = rag[n.rag].skel(n.look);
        rag[n.rag].start(s, {0, 0, 0});
      }
      rag[n.rag].hit(at_, dv);
      return;
    }
    if (n.mode == M_DOWN) return;
    bool sat_ = n.mode == M_SIT;
    if (k < 2.2f && n.hp > 0) {
      if (sat_) unseat(n);
      n.slide = flat(dv) * 1.1f;
      n.stun = .42f;
      n.react = 1;
      speak(n, n.mode == M_FIGHT ? L_ANGRY : L_HURT, true);
      shout(n, .3f);
      if (n.mode != M_FIGHT) provoke(i, from);
      return;
    }
    Skel s = sat_                ? walkSkel(n.p, n.yaw, n.phase, 0, 0, 0, true, n.look, n.id)
             : n.mode == M_DIVE  ? clipSkel(n.p, n.yaw, CL_ROLL, n.a, n.look)
             : n.mode == M_COWER ? clipSkel(n.p, n.yaw, CL_COWER, .3f, n.look)
                                 : walkSkel(n.p, n.yaw, n.phase, n.sp, 1, 0, false, n.look, n.id);
    part(i);
    if (!n.vendor && !n.ward) leave(n);
    int q = limp(i);
    n.rag = q;
    n.mood = n.mode == M_FIGHT || n.guts > .74f;
    n.mode = M_WALK;
    n.act = AC_NONE;
    n.hold = HD_NONE;
    n.kit &= KT_LEFT | KT_DOG;
    n.stun = n.dread = n.downT = 0;
    n.cheer = n.clap = 0;
    n.from = from;
    rag[q].start(s, n.v);
    rag[q].hit(at_, dv);
    shout(n, .45f);
    if (n.hp > 0) speak(n, L_HURT, true);
  }
  // Hit, and still standing: some have had enough of this town.
  void provoke(int i, vec3 from) {
    Npc &n = npc[i];
    if (n.puppet) return;
    bool armed = hero.weapon >= WP_PISTOL;
    if (n.guts > (armed ? .97f : .62f) && !(n.kit & KT_DOG) && hero.veh < 0) {
      part(i);
      if (!n.vendor && !n.ward) leave(n);
      n.mode = M_FIGHT;
      n.t = 0;
      n.a = 9;
      n.b = 0;
      n.kit &= ~KT_UMBRELLA;
      n.hold = HD_NONE;
      n.fuss = r.r(12, 26);
      n.next = -1;
      speak(n, L_ANGRY, true);
    } else {
      n.dread = .35f;
      n.from = from;
      n.fuss = 9;
      n.lines = &L_FLEE;
    }
  }
  // What the owner has to say depends on what he has just lost.
  static const Lines &robbed(int car) {
    const int k = car >= 0 ? cars.v[car].kind : 0;
    if (car >= 0 && medic(k, cars.v[car].col)) return L_JACKAMBU;
    return VEH[k].cls != VC_CAR ? L_JACKBIKE : k == VK_BUS ? L_JACKBUS : k == VK_TRUCK || k == VK_VAN || k == VK_PUMPER ? L_JACKTRUCK : k == VK_POLICE ? L_JACKCOP : L_JACKED;
  }
  // Puts somebody on the ground here who was somewhere else until now: a driver pulled out of his car. from: his pose this instant; car: what he fell out of.
  int eject(vec3 p, float yaw, const Look &k, const Skel *from = nullptr, vec3 v = {0, 0, 0}, int car = -1) {
    int i = slot();
    if (i < 0) {
      float b = 0;
      for (int q = 0; q < NPC_N; q++)
        if (npc[q].rag < 0 && !npc[q].puppet) {
          float s = len(npc[q].p - p) + (seen(npc[q].p) ? 0 : 80) + (npc[q].want == 0 ? -200 : 0);
          if (s > b) {
            b = s;
            i = q;
          }
        }
      if (i < 0) return -1;
      drop(i);
    }
    Npc &n = npc[i];
    n = Npc();
    n.on = true;
    n.id = ++ids & 0x7fff;
    n.look = k;
    n.look.hold = 0;
    if (n.look.bag == 2 || n.look.bag == 3) n.look.bag = 0;
    n.lk = gWardrobe.put(n.look);
    n.p = p;
    n.yaw = yaw;
    n.dir = yawDir(yaw);
    n.guts = r.f();
    n.want = r.r(1.2f, 1.6f);
    n.stopT = 60;
    n.link = net.find(p, 34);
    hit(i, p + vec3{0, 1.1f, 0}, yawDir(yaw) * 2.6f + vec3{0, .4f, 0}, .05f);
    n.car = car;
    n.mood = false;
    n.sayT = 0;
    speak(n, robbed(car), true);
    if (from && n.rag >= 0) rag[n.rag].start(*from, v, {0, 0, 0}, car);
    return i;
  }
  // A driver gets out of his car by himself and stands at p. mood 0: he is angry and has a word with the player, 1: he runs for it. Returns his slot or -1.
  int stepOut(vec3 p, float yaw, const Look &k, int mood) {
    int i = slot();
    if (i < 0) {
      float b = 0;
      for (int q = 0; q < NPC_N; q++)
        if (npc[q].rag < 0 && !npc[q].puppet) {
          float s = len(npc[q].p - p) + (seen(npc[q].p) ? 0 : 80);
          if (s > b) {
            b = s;
            i = q;
          }
        }
      if (i < 0) return -1;
      drop(i);
    }
    Npc &n = npc[i];
    n = Npc();
    n.on = true;
    n.id = ++ids & 0x7fff;
    n.look = k;
    n.look.hold = 0;
    if (n.look.bag == 2 || n.look.bag == 3) n.look.bag = 0;
    n.lk = gWardrobe.put(n.look);
    n.p = n.was = p;
    n.gy = p.y;
    n.yaw = yaw;
    n.dir = yawDir(yaw);
    n.guts = mood ? .2f : r.r(.5f, 1);
    n.want = r.r(1.2f, 1.6f);
    n.stopT = 60;
    n.link = net.find(p, 34);
    if (mood) {
      n.dread = .15f;
      n.from = me;
      n.fuss = r.r(7, 12);
      n.lines = &L_FLEE;
    } else if (n.guts > .72f && hero.veh < 0 && hero.weapon < WP_PISTOL) {
      n.mode = M_FIGHT;
      n.a = 9;
      n.fuss = r.r(8, 15);
      speak(n, L_ANGRY, true);
    } else {
      n.mode = M_ACT;
      n.act = AC_REST;
      n.goal = p;
      n.face = yaw;
      n.fuss = r.r(5, 9);
      look(n, me + vec3{0, 1, 0}, 6);
      speak(n, L_ANGRY, true);
      shout(n, .4f);
    }
    return i;
  }
  // For the police and the missions: somebody who does only what the caller says. The caller writes p, v, yaw, pose, a and b each tick; walking, falling over
  // and drawing are done here.
  int hire(const Look &k, vec3 p, float yaw) {
    int i = slot();
    if (i < 0)
      for (int q = 0; q < NPC_N; q++)
        if (npc[q].on && npc[q].rag < 0 && !npc[q].puppet && len(npc[q].p - me) > 25 && !seen(npc[q].p)) {
          drop(q);
          i = q;
          break;
        }
    if (i < 0) return -1;
    Npc &n = npc[i];
    n = Npc();
    n.on = n.puppet = true;
    n.id = ++ids & 0x7fff;
    n.look = k;
    n.lk = gWardrobe.put(k);
    n.p = p;
    n.yaw = yaw;
    n.mode = M_PUPPET;
    return i;
  }
  void release(int i) {
    Npc &n = npc[i];
    n.puppet = false;
    n.gy = n.p.y;
    n.link = net.find(n.p, 34);
    n.guts = r.f();
    if (n.mode == M_PUPPET) resume(n);
  }
  // ---- one person, one tick ----
  static float kerbSide(const WalkNet::Link &l) { return l.hi > -l.lo ? -1.f : 1.f; }  // which hand the road is on: 1 right, -1 left
  void unseat(Npc &n) {
    vec3 f = yawDir(n.yaw) * (n.b < 0 ? -.55f : .55f);
    if (n.b == -2 && n.mall) {  // slide sideways out of a booth
      vec3 d = side(yawDir(n.yaw)) * .98f;
      vec3 ground = n.p - vec3{0, .475f, 0};
      if (!blocked(ground + d, .24f)) f = d;
      else if (!blocked(ground - d, .24f)) f = -d;
    }
    n.p += f;
    n.p.y = W.ground(n.p.x, n.p.z, n.p.y + .2f).y;
    n.a = n.b = 0;
  }
  void sit(Npc &n, const Site &s) {
    n.mode = M_SIT;
    if (n.look.bag) n.look.bag = 0, n.lk = gWardrobe.put(n.look);
    n.p = s.p;
    n.yaw = n.face = s.yaw;
    n.a = 0;
    n.b = s.kind == ST_PICNIC ? -1.f : 0.f;
    n.v = n.slide = {0, 0, 0};
    n.sp = 0;
  }
  bool aimedAt(const Npc &n) const {
    if (hero.aim < .6f || hero.weapon < WP_PISTOL || hero.veh >= 0) return false;
    vec3 d = n.p + vec3{0, 1.1f, 0} - (me + vec3{0, 1.5f, 0});
    float L = len(d);
    return L < 13 && dot(d / std::max(L, .1f), norm(hero.look)) > cosf(std::min(.5f, .45f / std::max(L, .8f) + .05f));
  }

  // Cars that are about to go through somebody: he throws himself aside at the last moment, or steps back in time.
  void threats(float dt) {
    for (auto &c : cars.v) {
      float v = len(flat(c.v));
      if (!c.on || v < 2.4f || len(c.p - me) > 95) continue;
      vec3 f = flat(c.v) / v, rt = side(f);
      const float hx = c.s().half.x + (ploughs(c.kind, c.col) && gEnv.snow > .5f ? 1.3f : 0), w = c.s().half.z + (hx > c.s().half.x ? .85f : .38f);
      const int by = cars.culprit(c);
      const bool wild = by == DR_PLAYER || by == DR_NONE || by == DR_RACER || by == DR_COP;
      for (int i = 0; i < NPC_N; i++) {
        Npc &n = npc[i];
        if (!up(n) || fabsf(n.p.y - c.p.y) > 2.5f) continue;
        vec3 d = flat(n.p - c.p);
        float ah = dot(d, f) - hx, o = dot(d, rt);
        if (ah < -.6f || ah > v * 1.5f + 2 || fabsf(o) > w + 2.2f) continue;
        float t = std::max(0.f, ah) / v;
        const bool on = fabsf(o) < w;
        if (n.puppet) {  // does what he is told until he has to jump for it: from then on he is his own man
          if (!on || t > .8f || v < 3.6f) continue;
          release(i);
        }
        if (!wild && (!on || t > .45f)) continue;
        if (n.mode == M_SIT && t > .5f) {
          startle(n, c.p, .8f);
          continue;
        }
        if (on && t < .62f + .18f * n.guts && v > 3.6f) {
          if (n.stun > 0 || (n.id * 7 + (int)c.gen) % 11 == 0) continue;
          float s = fabsf(o) > .1f ? sgn(o) : n.id & 1 ? 1.f : -1.f;
          vec3 a = n.p + vec3{0, .8f, 0};
          if (W.ray(a, rt * s, 2.4f, true) < 2.2f && W.ray(a, rt * -s, 2.6f, true) > 2.5f && fabsf(o) < .6f) s = -s;
          if (n.mode == M_SIT) unseat(n);
          part(i);
          if (!n.vendor && !n.ward) leave(n);
          n.mode = M_DIVE;
          n.a = 0;
          n.t = 0;
          n.dir = norm(rt * s + f * .25f);
          n.yaw = toYaw(n.dir);
          n.from = c.p;
          n.hold = HD_NONE;
          n.kit &= KT_LEFT | KT_DOG;
          n.act = AC_NONE;
          n.slide = n.dir * 1.2f;
          speak(n, L_DODGE, true, by == DR_PLAYER);
          shout(n, .4f, by == DR_PLAYER);
          if (by == DR_PLAYER) gEvents.push(EV_PED_SCARED, n.p, v, i, 0);
        } else if (wild && t < 1.5f && n.cool <= 0 && len(c.v) > 4) {
          vec3 out = rt * (fabsf(o) > .1f ? sgn(o) : 1.f);
          n.cool = 1.6f;
          n.react = std::max(n.react, .9f);
          look(n, c.p, 2);
          if (n.mode == M_SIT) continue;
          if (W.ray(n.p + vec3{0, .8f, 0}, out, 1.6f, true) > 1.3f && W.ground(n.p.x + out.x, n.p.z + out.z, n.p.y + .4f).y > n.p.y - .4f)
            n.slide = out * clampf((w + .9f - fabsf(o)) * 3.4f, 1.f, 5.5f);
          if (r.chance(.5f)) speak(n, L_DODGE, false, by == DR_PLAYER);
          if (r.chance(.4f)) shout(n, .3f, by == DR_PLAYER);
          if (c.p.y > n.p.y - .05f && r.chance(.6f)) {
            n.dread = .5f;
            n.from = c.p;
            n.fuss = 5;
            n.lines = &L_DODGE, n.other = by != DR_PLAYER;
          }
        }
      }
    }
    (void)dt;
  }
  // Now and then somebody near the player says something that fits what he is doing.
  void chatter() {
    if (hushT > 0) return;
    hushT = r.r(1.6f, 4.2f);
    for (int k = 0, i0 = r.i(NPC_N); k < NPC_N; k++) {
      Npc &n = npc[(i0 + k) % NPC_N];
      if (!up(n) || upset(n) || n.sayT > 0 || n.puppet) continue;
      float d = len(n.p - me);
      if (d > 17) continue;
      if (d < 1.5f && spd < .3f && hero.veh < 0 && n.sp < .3f) {
        speak(n, L_STARE);
        return;
      }
      if (d < 1.8f && spd > .5f && n.sp > .5f && hero.mode == PM_FOOT) {
        speak(n, L_THANKS);
        return;
      }
      if (d < 5 && hero.mode == PM_FOOT && gTown.on && r.chance(fabsf(karma) * .5f)) {  // his name goes before him
        look(n, me, 2);
        speak(n, L_THANKS);
        return;
      }
      const Lines *l = &L_WALK;
      const int kind = n.link >= 0 ? at(n.link).kind : WalkNet::SIDE, ds = districtAt(n.p);
      if (n.act == AC_COPS)
        l = &L_COPS;
      else if (n.hold == HD_CALL || n.hold == HD_BOOTH)
        l = &L_PHONE;
      else if (n.vendor)
        l = &L_VEND;
      else if (n.hold == HD_HAIL)
        l = &L_HAIL;
      else if (n.act == AC_BUY || n.hold == HD_EAT)
        l = &L_BUY;
      else if (n.hold == HD_PAPER)
        l = &L_PAPER;
      else if (n.act == AC_PHOTO)
        l = n.mode == M_GAWK ? &L_LOOK : &L_PIC;
      else if (n.act == AC_DANCE || n.act == AC_NOD)
        l = &L_DANCE;
      else if (n.fan && hero.mode == PM_BOARD)
        l = &L_WATCH;
      else if (n.mode == M_GAWK)
        l = &L_LOOK;
      else if ((n.mate >= 0 || (n.mode == M_SIT && n.pal >= 0)) && r.chance(.75f))
        l = &L_CHAT;
      else if (n.kit & KT_DOG)
        l = &L_DOG;
      else if (n.jog)
        l = &L_JOG;
      else if (n.tourist)
        l = kind == WalkNet::DECK ? &L_BRIDGE : &L_TOURIST;
      else if (gEnv.rain > .3f && r.chance(.5f))
        l = &L_RAIN;
      else if (n.slow == 0 && n.next >= 0 && at(n.next).kind == WalkNet::CROSS)
        l = &L_ROAD;
      else if (kind == WalkNet::DECK)
        l = &L_BRIDGE;
      else if (kind == WalkNet::TOWN && !gTown.on)
        l = &L_JERSEY;
      else if (kind == WalkNet::PATH || kind == WalkNet::DRIVE)
        l = &L_PARK;
      else if (gEnv.night() > .6f && r.chance(.4f))
        l = &L_NIGHT;
      else if (ds == DS_MIDTOWN && n.look.bag == 3)
        l = &L_BIZ;
      speak(n, *l);
      return;
    }
  }
  // Something to stop for: whatever is near on this pavement, or just a moment to himself.
  void pause(int i) {
    Npc &n = npc[i];
    n.stopT = r.r(7, 26);
    const auto &l = at(n.link);
    if (l.kind == WalkNet::CROSS || l.kind == WalkNet::DRIVE || n.jog || n.limp > 0 || (n.mate >= 0 && !n.lead)) return;
    if (gTown.on && gMap.nearest(n.p + l.d * 1.1f, nullptr, {0, 0, 0}, true, 2.4f) >= 0) return;  // where a path crosses a road nobody stands about
    float s = dot(n.p - l.p, l.d);
    if (l.kind != WalkNet::PATH && l.kind != WalkNet::PLAZA && (s < 5 || s > l.len - 5)) return;
    if (gTown.on && l.kind == WalkNet::PATH && (s < 2 || s > l.len - 3 || l.hi < .3f)) return;
    auto go = [&](vec3 g, float yaw, int act, float t) {
      n.mode = M_GO;
      n.goal = g;
      n.goal.y = n.p.y;
      n.face = yaw;
      n.act = act;
      n.fuss = t;
      n.t = 0;
      n.think = 0;
    };
    const bool alone = n.mate < 0, hands = !n.kit && !n.look.hold;
    const vec3 rt = side(l.d);
    if (alone && !(n.kit & KT_DOG))
      for (size_t k = 0; k < sites.size(); k++) {
        Site &q = sites[k];
        vec3 d = q.p - n.p;
        if (q.who >= 0 || q.cool > 0 || q.kind == ST_VEND || fabsf(d.x) > 8 || fabsf(d.z) > 8 || fabsf(d.y) > 1.2f || dot(d, l.d) < -1 || crowded(q.p, .5f, i))
          continue;
        float w = q.kind == ST_COUNTER  ? .5f
                  : q.kind == ST_BOOTH  ? .3f
                  : q.kind == ST_NEWS   ? .3f
                  : q.kind == ST_BUS    ? .25f
                  : q.kind == ST_PICNIC ? 0.f
                  : gEnv.rain > .3f     ? 0.f
                                        : .22f;
        if (n.kit && q.kind != ST_BUS) w = 0;
        if (!r.chance(w)) continue;
        if (gTown.on && l.kind == WalkNet::PATH && !W.clear(n.p + vec3{0, .5f, 0}, q.p + vec3{0, .5f, 0})) continue;
        if (q.kind == ST_COUNTER) {
          bool open = false;
          for (auto &m : folk()) open |= m.on && m.vendor && m.mode == M_STAND && len(m.p - q.p) < 3.2f;
          if (!open) continue;
        }
        n.site = (int)k;
        q.who = i;
        bool seat = q.kind == ST_SEAT || q.kind == ST_BUSSEAT || q.kind == ST_LEDGE;
        go(seat ? q.p + yawDir(q.yaw) * .55f : q.p, q.yaw,
           q.kind == ST_COUNTER            ? AC_BUY
           : q.kind == ST_BOOTH            ? AC_BOOTH
           : q.kind == ST_NEWS             ? AC_SHOP
           : q.kind == ST_BUS              ? AC_BUS
           : r.chance(.4f) && !n.look.hold ? AC_PAPER
                                           : AC_REST,
           seat                   ? r.r(25, 90)
           : q.kind == ST_BUS     ? r.r(20, 60)
           : q.kind == ST_BOOTH   ? r.r(14, 40)
           : q.kind == ST_COUNTER ? r.r(7, 12)
                                  : r.r(5, 12));
        return;
      }
    const bool street = l.kind == WalkNet::SIDE || l.kind == WalkNet::TOWN;
    const float ks = kerbSide(l), u = r.f();
    if (hero.mode == PM_BOARD && len(n.p - me) < 17 && r.chance(.6f)) {
      go(n.p + l.d * .8f, toYaw(me - n.p), AC_WATCH, r.r(5, 14));
      return;
    }
    if (street && alone && hands && u < .10f && districtAt(n.p) != DS_JERSEY) {
      vec3 g = l.p + l.d * (s + 2) + rt * (ks * 1.75f);
      if (!blocked(g, .3f) && !crowded(g, 1, i)) {
        go(g, toYaw(rt * ks), AC_HAIL, r.r(7, 18));
        return;
      }
    }
    if (street && u < .62f && (gTown.on || l.p.y < 1)) {  // a shop window, or the wall between two of them to lean and wait at
      vec3 o = l.p + l.d * (s + r.r(1.5f, 3)) + vec3{0, 1.2f, 0};
      float w = W.ray(o, rt * -ks, 5.2f);
      if (w > .9f && w < 5) {
        vec3 g = o + rt * (-ks * (w - (u < .40f ? .75f : .42f))) - vec3{0, 1.2f, 0};
        if (!crowded(g, .8f, i) && !blocked(g, .22f)) {
          bool shop = u < .40f || !alone;
          go(g, toYaw(rt * (shop ? -ks : ks)) + r.r(-.15f, .15f),
             shop    ? AC_SHOP
             : hands ? (r.chance(.5f)   ? AC_REST
                        : r.chance(.5f) ? AC_PAPER
                                        : AC_CALL)
                     : AC_REST,
             shop ? r.r(4, 11) : r.r(12, 40));
          return;
        }
      }
    }
    vec3 g = n.p + l.d * 1.1f + rt * ((street ? -ks : n.id & 1 ? 1.f : -1.f) * .7f);
    if (gTown.on && l.kind == WalkNet::PATH) g = spot(l, s + 1.1f, n.id & 1 ? l.hi : l.lo);
    if (blocked(g, .3f) || crowded(g, .9f, i)) return;
    const float in = toYaw(rt * (street ? ks : -1.f)) + r.r(-.6f, .6f);
    if (!alone) {
      go(g, toYaw(l.d), AC_CHAT, r.r(6, 18));
      return;
    }
    if (!hands) return;
    if (n.tourist) {
      go(g, r.r(0, TAU), r.chance(.7f) ? AC_PHOTO : AC_MAP, r.r(5, 13));
      return;
    }
    go(g, in, r.chance(.4f) ? AC_TEXT : r.chance(.5f) ? AC_CALL : AC_REST, r.r(6, 18));
  }
  static bool blocked(vec3 p, float rad) {
    return solidNear(p, rad, [&](const Solid &s) {
      float u, v;
      return std::max(s.ya, s.yb) > p.y + .3f && s.y0 < p.y + 1.7f && s.local(p.x, p.z, u, v, rad) && s.top(clampf(u, -s.hx, s.hx)) > p.y + .3f;
    });
  }

  // Lying about, then getting up.
  void ragged(Npc &n, int i, float dt) {
    Ragdoll &q = rag[n.rag];
    const bool out = n.hp <= 0 || (n.lie > 0 && !n.puppet);
    if (out && q.settled()) {
      n.lie -= dt;
      n.downT += dt;
      q.t += dt;
    } else
      q.step(dt);
    vec3 b = q.p[J_PELVIS];
    if (q.upT >= 0) {
      n.p = q.foot;
      n.yaw = q.yaw;
    } else
      n.p = {b.x, std::min(b.y, W.ground(b.x, b.z, b.y + .3f).y), b.z};
    n.v = n.slide = {0, 0, 0};
    n.sp = 0;
    n.react = 0;
    if (q.upT < 0) {
      if (!out && q.settled() && q.t > .9f) q.rise();
      return;
    }
    if (!q.standing()) return;
    n.p = q.foot;
    n.yaw = n.face = q.yaw;
    n.dir = yawDir(n.yaw);
    ragOf[n.rag] = -1;
    n.rag = -1;
    n.kit &= ~KT_UMBRELLA;
    n.a = n.b = 0;
    if (q.slam > 5 || n.hp < .55f || n.lie < 0) n.limp = n.lie < 0 ? r.r(25, 50) : r.r(9, 24);
    n.lie = 0;
    n.stun = .3f;
    n.gy = n.p.y;
    if (n.puppet) {
      n.mode = M_PUPPET;
      return;
    }
    if (n.car >= 0) {
      const Vehicle &c = cars.v[n.car];
      if (c.on && len(c.p - n.p) < 45 && n.guts > .3f) {
        n.mode = M_CHASE;
        n.t = 0;
        n.limp = 0;
        n.fuss = 6 + 12 * n.guts;
        speak(n, robbed(n.car), true);
        shout(n, .5f);
        return;
      }
      n.car = -1;
      report(n.p, 40, 1);
      resume(n);
      n.dread = .25f;
      n.from = c.p;
      n.fuss = 6;
      n.lines = &L_FLEE;
      n.limp = 0;
      return;
    }
    if (n.mood && n.by == 0) {
      provoke(i, n.from);
      if (n.mode == M_FIGHT) return;
    }
    speak(n, L_RISE, true);
    resume(n);
    if (n.mode == M_WALK && n.by == 0 && len(n.p - me) < 12 && n.limp <= 0) {
      n.dread = .2f;
      n.from = me;
      n.fuss = 7;
    }
    n.stopT = 30;
  }
  // The phase that keeps the feet where they are while the body moves on.
  static void stride(Npc &n, float dt) {
    if (n.sp0 == 0 && n.sp > 0)
      n.phase = TAU * ((n.id % 5) & 1 ? .17f : .67f);  // start on the foot carrying the weight
    const float v = n.sp, was = floorf(n.phase / PI);
    n.phase += v * dt * TAU / cycleOf(n.look, v);
    n.acc = damp(n.acc, dt > 0 ? clampf((v - n.sp0) / dt * .30f, -1, 1) : 0, 7, dt), n.sp0 = v;
    if (const float now = floorf(n.phase / PI); now != was && v > .3f && Snow::lies() && len(n.p - hero.p) < 32) Snow::foot(n.p, n.yaw, (int)now & 1, n.look.scale);
    if (n.phase > 1000 * TAU) n.phase -= 1000 * TAU;
  }
  void heel(Npc &n, float dt) {  // the dog: keeps to his left on a slack leash and stops to sniff
    vec3 g = n.p + yawDir(n.yaw) * (n.sp > .3f ? .95f : .5f) - side(yawDir(n.yaw)) * .55f, d = flat(g - n.pet);
    float L = len(d);
    if (len(n.pet - n.p) > 4) {
      n.pet = g;
      n.petV = 0;
    }
    float v = n.sp < .3f && L < .7f ? 0 : clampf(L * 2.6f, 0, std::max(1.6f, n.sp * 1.5f));
    n.petV = damp(n.petV, v, 6, dt);
    if (L > .02f) n.pet += d * (std::min(n.petV * dt, L) / L);
    if (L > .15f && n.petV > .1f) n.petYaw += wrapPi(toYaw(d) - n.petYaw) * (1 - expf(-6 * dt));
    vec3 nn;
    if ((tick + n.id) % 4 == 0) {
      W.collide(n.pet, .17f, .3f, .6f, nn);
      n.pet.y = damp(n.pet.y, W.ground(n.pet.x, n.pet.z, n.p.y + .5f).y, 14, dt * 4);
    }
    n.petPh += n.petV * dt * 7.6f / petSize(n.id);
    if (n.petV < .05f) n.petPh += dt * .4f;
  }

  // Returns true when the player ran into him.
  bool person(int i, float dt, bool bailed) {
    Npc &n = npc[i];
    if (n.lk < 0) {
      n.lk = gWardrobe.put(n.look);
      n.home = n.goal = n.p;
      n.face = n.yaw;
      n.gy = n.p.y;
      if (n.want == 0) n.mode = M_STAND;
    }
    n.sayT -= dt;
    n.stun -= dt;
    n.cool -= dt;
    n.eyeT -= dt;
    n.bite -= dt;
    n.limp -= dt;
    n.cheer = std::max(0.f, n.cheer - dt * .42f);
    n.clap = std::max(0.f, n.clap - dt * .3f);
    if (n.rag >= 0) {
      ragged(n, i, dt);
      return false;
    }
    if (n.mode == M_DOWN) {
      n.downT += dt;
      if (n.hp > 0 && n.downT > 14 && (n.lie -= dt) <= 0) {
        n.limp = 15, n.lie = 0;
        resume(n);
      }
      return false;
    }
    if (n.puppet) {
      n.sp = len(flat(n.v));
      stride(n, dt);
      return false;
    }
    const vec3 to = flat(n.p - me), at0 = n.p;
    const float d = len(to), dy = me.y - n.p.y;
    const bool near = d < 38, slot_ = (tick + i) % 4 == 0;
    bool hit_ = false;
    if (n.hypeT > 0 && (n.hypeT -= dt) <= 0) {
      if (n.fan || r.chance(.55f))
        n.cheer = std::max(n.cheer, n.hype);
      else
        n.clap = 1;
      if (r.chance(.4f)) speak(n, n.lines ? *n.lines : L_CHEER);
    }
    if (n.dread > 0 && (n.dread -= dt) <= 0 && up(n) && !upset(n)) {
      const Lines *l = n.lines;
      flee(i, n.from, n.fuss);
      if (r.chance(.5f)) speak(n, l ? *l : L_FLEE, false, !n.other);
      if (r.chance(.3f)) shout(n, .35f);
    }
    if (slot_ && (tick + i) % 12 == 0 && d < 14 && hero.aim > .3f && up(n) && !upset(n) && hero.weapon >= WP_PISTOL && !hero.dead &&
        W.clear(n.p + vec3{0, 1.5f, 0}, me + vec3{0, 1.3f, 0})) {
      if (aimedAt(n) && n.guts > .24f && d < 11) {
        if (n.mode == M_SIT) unseat(n);
        part(i);
        if (!n.vendor && !n.ward) leave(n);
        n.mode = M_HANDS;
        n.t = 0;
        n.a = 0;
        n.hold = HD_NONE;
        n.kit &= ~KT_UMBRELLA;
        n.fuss = r.r(1.6f, 4);
        speak(n, L_AIMED, true);
      } else if (d < 11) {
        startle(n, me, .8f);
        n.dread = r.r(.1f, .7f);
        n.from = me;
        n.fuss = 9;
        n.lines = &L_GUN;
      }
    }

    // ---- what he is about: where to, how fast, and what his hands do
    float speed = 0, face = n.face, arm = 0, talk = 0;
    bool keep = false, turnTo = false, collide = true;
    const bool excited = n.cheer > .22f && d < 24;
    const Npc *m = n.mate >= 0 ? &npc[n.mate] : nullptr;
    n.t += dt;
    switch (n.mode) {
      case M_WALK: {
        if (n.mall) {
          speed = mallMove(n);
          break;
        }
        if (n.link < 0) {
          n.link = net.find(n.p, 34);
          if (n.link < 0) {
            n.mode = M_STAND;
            n.home = n.goal = n.p;
            n.face = n.yaw;
            break;
          }
        }
        keep = true;
        arm = n.hold ? 1.f : 0.f;
        if (n.hold == HD_CALL && n.act == AC_CALL && n.t > 45) {
          n.hold = HD_NONE;
          n.act = AC_NONE;
        }
        if (n.hold == HD_EAT && n.t > 28) n.hold = HD_NONE;
        if (n.limp > 0 && n.hold == HD_NONE) n.hold = HD_LIMP;
        if (n.hold == HD_LIMP && n.limp <= 0) n.hold = HD_NONE;
        if (m && !n.lead) {
          n.link = m->link;
          n.next = m->next;
          keep = false;
          if (m->mode == M_WALK) {
            vec3 u = len(m->v) > .2f ? norm(m->v) : yawDir(m->yaw);
            n.goal = m->p + u * .9f + side(u) * n.lat;
            float a = dot(m->p - n.p, u);
            if (gTown.on && n.link >= 0 && at(n.link).kind == WalkNet::PATH) {
              const auto &l = at(n.link);
              float offset = clampf(m->lat + n.lat, l.lo, l.hi) - m->lat;
              const float behind = fabsf(offset) < .55f ? .78f : 0;
              n.goal = m->p + u * (.9f - behind) + side(u) * offset;
              a -= behind;
            }
            speed = clampf(m->sp + a * 1.3f, 0, 2);
            if (m->sp < .1f && len(m->p - n.p) < 1.3f) speed = 0;
            turnTo = speed < .05f;
            face = m->yaw;
          } else {
            n.goal = m->goal + yawDir(m->face) * .85f;
            speed = std::min(n.want, len(flat(n.goal - n.p)) * 2);
            turnTo = true;
            face = m->act == AC_CHAT ? m->face + PI : m->face;
            if (speed < .25f) speed = 0;
          }
          if (len(m->p - n.p) > 9) part(i);
          break;
        }
        bool go = n.slow > 0 || slot_ ? follow(n, 2.6f, false) : true;
        const auto &l = at(n.link);
        speed = n.want * (n.limp > 0 ? .56f : 1.f);
        if (l.kind == WalkNet::CROSS) {
          bool late = l.nd < 0 || !gMap.walk(l.nd, l.ph, gTime, 2.5f);
          speed = std::max(speed, late ? 2.05f : 1.35f);
          if (n.limp > 0) speed = 1;
        }
        if (!go) {
          float D = len(flat(n.goal - n.p));
          speed = D < .35f ? 0 : std::min(speed, D * 1.8f);
          turnTo = speed == 0;
          face = toYaw(at(n.next).d);
          if (speed == 0) n.slow = 0;
        }
        if (excited && l.kind != WalkNet::CROSS) {
          speed = 0;
          turnTo = true;
          face = toYaw(-to);
        } else if (l.kind != WalkNet::CROSS && go && (n.stopT -= dt) < 0)
          pause(i);
        break;
      }
      case M_GO: {
        float D = len(flat(n.goal - n.p));
        speed = std::min(n.want, D * 2.4f + .1f);
        if (D < .10f || (n.t > 5 && D < .4f)) {
          n.t = 0;
          n.p.x = D < .1f ? n.goal.x : n.p.x;
          n.p.z = D < .1f ? n.goal.z : n.p.z;
          if (n.site >= 0 && n.site < (int)sites.size() &&
              (sites[n.site].kind == ST_SEAT || sites[n.site].kind == ST_BUSSEAT || sites[n.site].kind == ST_LEDGE))
            sit(n, sites[n.site]);
          else
            n.mode = M_ACT;
        } else if (n.t > 9)
          resume(n);
        break;
      }
      case M_ACT:
      case M_STAND: {
        const bool stand = n.mode == M_STAND;
        vec3 h = stand ? n.home : n.goal;
        float D = len(flat(h - n.p));
        if (D > (stand ? .14f : .35f) && n.stun <= 0 && n.cool < .3f && n.want > 0) {
          n.goal = h;
          speed = std::min(1.3f, D * 1.9f);
        }
        turnTo = speed < .3f;
        arm = 1;
        if (n.fan && d < 26 && hero.veh < 0 && (spd > 1 || d < 7)) face = toYaw(-to);
        if (excited) {
          face = toYaw(-to);
          arm = 0;
        }
        switch (n.act) {
          case AC_TEXT:
            n.hold = HD_TEXT;
            break;
          case AC_CALL:
            n.hold = HD_CALL;
            break;
          case AC_BOOTH:
            n.hold = HD_BOOTH;
            break;
          case AC_PAPER:
            n.hold = HD_PAPER;
            break;
          case AC_PHOTO:
            n.hold = HD_CAMERA;
            break;
          case AC_MAP:
            n.hold = HD_MAP;
            break;
          case AC_HAIL:
            n.hold = HD_HAIL;
            arm = sinf(gTime * .8f + i) > -.45f ? 1.f : 0.f;
            break;
          case AC_BUY:
            n.hold = n.t > n.fuss * .55f ? HD_EAT : HD_NONE;
            if (n.t < n.fuss * .5f) talk = 1;
            break;
          case AC_VEND:
            n.hold = HD_TONGS;
            if (d < 3 && hero.veh < 0) look(n, me, .3f);
            break;
          case AC_NOD:
            n.hold = HD_NOD;
            break;
          case AC_DANCE:
            n.hold = HD_DANCE;
            break;
          case AC_COPS:
            n.hold = HD_CALL;
            talk = .5f;
            if (n.t > n.fuss) {
              calls.push_back({n.from, gTime});
              if (calls.size() > 8) calls.erase(calls.begin());
            }
            break;
          case AC_CHAT:
            talk = 1;
            break;
          case AC_WATCH:
            if (n.fan || hero.mode == PM_BOARD) {
              n.hold = n.guts > .5f ? HD_FOLD : HD_NONE;
              if (d < 30) look(n, me + vec3{0, 1, 0}, .3f);
            }
            break;
          case AC_BUS:
            if (n.link >= 0) look(n, n.p + yawDir(n.face - .9f) * 9, .2f);
            break;
          default:
            break;
        }
        if (!stand && n.t > n.fuss && !excited) {
          int eat = n.act == AC_BUY ? HD_EAT : HD_NONE;
          if (m) {
            npc[n.mate].stopT = 30;
            npc[n.mate].mode = M_WALK;
          }
          resume(n);
          n.hold = eat;
          if (n.site >= 0) leave(n);
        }
        break;
      }
      case M_SIT: {
        const bool leaving = n.t > n.fuss && !n.vendor && !n.ward && n.post < 0 && n.fuss > 0;  // on a log by the fire he stays
        n.a = clampf(n.a + (leaving ? -dt : dt) * 1.5f, 0, 1);
        collide = false;
        turnTo = true;
        arm = n.act == AC_PAPER && n.a > .95f ? 1.f : 0.f;
        if (n.act == AC_PAPER) n.hold = HD_PAPER;
        if (n.mall && n.seatProp != -2 && (n.seatProp < 0 || n.seatProp >= (int)W.props.size() || W.props[n.seatProp].broken)) {
          flee(i, me, 10);
          break;
        }
        if (!n.mall && n.site < 0 && n.post < 0 && !leaving) n.fuss = .01f;
        if ((tick + i) % 90 == 0) {
          n.pal = -1;
          for (int k = 0; k < NPC_N; k++)
            if (k != i && npc[k].on && npc[k].mode == M_SIT && len(npc[k].p - n.p) < 1.5f) n.pal = k;
        }
        if (n.pal >= 0 && npc[n.pal].mode != M_SIT) n.pal = -1;
        if (n.act == AC_BUY) n.hold = HD_EAT, arm = n.a > .95f ? 1.f : 0.f;
        if (leaving && n.a <= 0) {
          unseat(n);
          resume(n);
        }
        break;
      }
      case M_FLEE: {
        if (n.mall) {
          speed = mallMove(n);
          break;
        }
        if (n.link >= 0) {
          follow(n, 3.2f, true);
          speed = n.limp > 0 ? 1.4f : lerp(3.6f, 5.3f, fmodf(n.id * .377f, 1.f)) * lerp(1.f, .72f, smooth(6, 14, n.t));
          keep = n.t > 1.2f;
        } else {
          n.goal = n.p + norm(flat(n.p - n.from)) * 5;
          speed = 4;
        }
        if (n.t > n.fuss && len(n.p - n.from) > 13) {
          n.v = n.v * .6f;
          resume(n);
          n.react = .5f;
        } else if (n.t > n.fuss + 6)
          resume(n);
        break;
      }
      case M_COWER:
        n.a = clampf(n.a + (n.t > n.fuss ? -dt * 2 : dt * 4), 0, 1);
        if (n.t > n.fuss && n.a <= 0) {
          vec3 f = n.from;
          resume(n);
          if (len(f - n.p) < 15 && !n.ward) n.guts = std::max(n.guts, .26f), flee(i, f, 6);
        }
        break;  // now he runs: whoever only ducks again never gets up
      case M_HANDS: {
        turnTo = true;
        face = toYaw(-to);
        look(n, me + vec3{0, 1.4f, 0}, .3f);
        bool still = aimedAt(n) && !hero.dead;
        if (still) n.fuss = std::max(n.fuss, n.t + .7f);
        if (n.t > n.fuss) flee(i, me, 10);
        break;
      }
      case M_GAWK: {
        float D = len(flat(n.goal - n.p));
        speed = D > .15f && n.t < 9 ? std::min(n.want * 1.35f, D * 2) : 0;
        turnTo = speed < .3f;
        face = toYaw(n.eye - n.p);
        if (turnTo) {
          arm = 1;
          n.hold = n.act == AC_PHOTO                       ? HD_CAMERA
                   : n.act == AC_COPS                      ? HD_CALL
                   : n.id % 5 == 0 && fmodf(n.t, 6) < 2.5f ? HD_POINT
                   : n.id % 3 == 0                         ? HD_FOLD
                                                           : HD_NONE;
          if (r.chance(.05f * dt)) speak(n, *n.lines);
          talk = n.id % 4 == 1 ? .8f : 0;
        }
        n.eyeT = .3f;
        if (n.t > n.fuss) resume(n);
        break;
      }
      case M_DIVE:
        n.a += dt;
        n.sp = 0;
        speed = 0;
        n.v = n.dir * (4.4f * smooth(.02f, .12f, n.a) * smooth(.75f, .42f, n.a));
        if (n.a > .78f) {
          n.v = {0, 0, 0};
          n.a = 0;
          n.stun = .25f;
          vec3 f = n.from;
          if (n.guts > .55f) {
            resume(n);
            n.stopT = 20;
            look(n, f, 3);
            n.react = .4f;
          } else {
            n.mode = M_WALK;
            flee(i, f, 6);
          }
        }
        break;
      case M_CHASE: {
        const Vehicle &c = cars.v[std::max(0, n.car)];
        bool mine = c.on && hero.veh == n.car;
        vec3 g = c.p - c.right() * (c.s().half.z + .45f) * sgn(-dot(n.p - c.p, c.right()));
        n.goal = g;
        float D = len(flat(g - n.p));
        speed = D < .3f ? 0 : 5.4f;
        look(n, c.p + vec3{0, 1, 0}, .3f);
        if (fmodf(n.t, 2.6f) < dt) {
          speak(n, robbed(n.car));
          shout(n, .35f);
        }
        if (mine && D < .75f && len(c.v) < 2.2f && hero.mode == PM_CAR && n.t > .6f) {
          gEvents.push(EV_JACK, n.p, 0, n.car, DR_CIVIL);
          speak(n, L_YANK, true);
          shout(n, .5f);
          n.car = -1;
          n.mode = M_FIGHT;
          n.t = 0;
          n.a = 9;
          n.fuss = 14;
          n.cool = 1.2f;
          break;
        }
        if (n.t > n.fuss || !mine || D > 60) {
          n.car = -1;
          resume(n);
          if (n.mode == M_WALK) {
            n.mode = M_ACT;
            n.act = AC_COPS;
            n.goal = n.p;
            n.face = toYaw(c.p - n.p);
            n.from = c.p;
            n.t = 0;
            n.fuss = 7;
          }
        }
        break;
      }
      case M_FIGHT: {  // his turn: circle in, and swing when there is somebody to hit
        static const float LEN[] = {.42f, .5f, .6f, .7f}, AT[] = {.10f, .15f, .21f, .24f};
        bool on = hero.mode == PM_FOOT || hero.mode == PM_BOARD;
        n.goal = me;
        look(n, me + vec3{0, 1.5f, 0}, .3f);
        int k = (int)n.b;
        turnTo = true;
        face = toYaw(-to);
        if (n.a < 9) {
          float a0 = n.a;
          n.a += dt;
          if (a0 < AT[k] && n.a >= AT[k] && on && d < 1.25f && fabsf(dy) < 1) {
            float f = k == 3 ? 4.2f : k == 2 ? 3 : 1.4f;
            gEvents.push(EV_PUNCH, me + vec3{0, 1.35f, 0} + norm(to) * .15f, f, PED_HERO, DR_CIVIL);
            noiseAt(SX_PUNCH, me, .6f, r.r(.9f, 1.1f));
          }
          if (n.a > LEN[k] + .1f) {
            n.a = 9;
            n.cool = r.r(.25f, .9f);
          }
        } else if (d > .98f)
          speed = d > 2 ? 4.6f : 1.5f;
        else if (n.cool <= 0 && on && n.stun <= 0) {
          n.a = 0;
          n.b = (float)(r.chance(.12f) ? 3 : r.i(3));
        }
        if (n.t > n.fuss || d > 24 || hero.dead || (hero.veh >= 0 && d > 3)) {
          speak(n, L_ANGRY);
          resume(n);
        }
        break;
      }
      default:
        break;
    }

    // ---- the player close by: a near miss gets a sidestep, contact a stumble
    const vec3 sd = spd > .1f ? flat(mv) / spd : vec3{1, 0, 0};
    const bool level = fabsf(dy) < 1.35f && hero.veh < 0 && hero.mode != PM_RAGDOLL && !hero.dead, fast = hero.mode == PM_BOARD || spd > 4;
    if (n.mode == M_SIT && hero.mode == PM_BOARD && spd > 2.4f && d < 13 && n.site >= 0 && (sites[n.site].kind == ST_LEDGE || sites[n.site].kind == ST_SEAT)) {
      float ah = dot(to, sd);
      if (ah > 0 && ah < spd * 1.25f + 1 && len(to - sd * ah) < 1.1f) {
        n.slide = yawDir(n.yaw) * 3.6f;
        unseat(n);
        resume(n);
        n.cool = 1.7f;
        look(n, me, 3);
        speak(n, L_NEAR);
        shout(n, .2f, true);
      }
    }  // hops off the ledge before the board arrives
    if (!bailed && level && fast && n.stun <= 0 && n.mode != M_SIT && n.mode != M_DIVE && n.mode != M_FIGHT && spd > 2.4f && d < 9) {
      float ah = dot(to, sd);
      vec3 off = to - sd * ah;
      float w = len(off);
      if (n.cool > 0 && ah > -.3f && ah < 6) n.cool = std::max(n.cool, .7f);
      if (ah > 0 && ah < spd * .80f + .4f && w < .85f && (n.cool < .55f || (w < .6f && len(n.slide) < 1))) {
        vec3 away = w > .06f ? off / w : side(sd) * (i & 1 ? 1.f : -1.f);
        auto free = [&](vec3 u) { return !blocked(n.p + u * .55f, .22f) && !blocked(n.p + u, .22f); };
        if (!free(away)) {
          if (free(-away))
            away = -away;
          else
            away = sd;
        }
        float need = std::max(.35f, 1.f - w * (dot(away, off) > 0 ? 1.f : -1.f));
        n.slide = away * (need * 5.2f);
        n.cool = 1.5f;
        look(n, me, 2.5f);
        if (n.mode == M_GO || n.mode == M_ACT) resume(n);
        if (r.chance(.65f)) {
          speak(n, L_NEAR);
          shout(n, .22f, true);
        }
      }
    }
    if (!bailed && level && n.stun <= 0 && d < .47f && spd > (hero.mode == PM_BOARD ? 1.1f : 3.4f) && n.mode != M_FIGHT && dy > -1.2f &&
        (n.mode != M_SIT || hero.mode == PM_BOARD)) {
      hit_ = true;
      n.stun = 1.4f;
      n.cool = 2.2f;
      look(n, me, 3);
      if (n.mode != M_SIT) n.slide = norm(sd + norm(to + sd * .01f) * .7f) * std::min(4.8f, 2.6f + spd * .28f);
      if (n.mode == M_GO || n.mode == M_ACT) resume(n);
      speak(n, L_BUMP, true);
      shout(n, .34f, true);
    }

    // ---- move
    if (n.stun > 0 || (n.cool > .6f && n.mode != M_FIGHT && n.mode != M_FLEE && n.mode != M_CHASE)) speed = 0;
    if (n.mode == M_WALK && trains.bars(n.p, n.dir)) speed = 0;
    if (n.mode != M_DIVE) {
      if (speed > .05f && (n.think -= dt) <= 0) {
        n.think = (near ? .10f : .22f) + .04f * (i & 3) * .5f;
        steer(n, i, speed, keep);
      }
      vec3 want = n.dir * (speed * (speed > 0 && n.next >= 0 && n.slow == 0 && n.mode == M_WALK ? 0.f : n.slow));
      if (speed <= .05f) want = {0, 0, 0};
      n.v = damp(n.v, want, n.stun > 0 ? 5 : n.mode == M_FLEE ? 4 : 6.5f, dt);
    }
    n.slide = damp(n.slide, {0, 0, 0}, 5.2f, dt);
    if (n.mode != M_SIT) {
      n.p += (n.v + n.slide) * dt;
      const bool moves = dot(n.v, n.v) + dot(n.slide, n.slide) > .01f;
      const bool path = gTown.on && n.mode == M_WALK && n.link >= 0 && at(n.link).kind == WalkNet::PATH;
      if (moves && collide && (near || slot_)) {
        vec3 nn;
        W.collide(n.p, .23f, path ? .24f : .34f, 1.7f, nn);
      }
      if (slot_ && moves) {
        for (auto &c : cars.v)
          if (carNear(c, n.p, .5f))
            for (float h : {.5f, 1.1f}) {
              vec3 nn;
              float dp = carBall(c, n.p + vec3{0, h, 0}, .26f, nn);
              if (dp > 0) n.p += norm(flat(nn)) * std::min(dp, .12f);
            }
      }
      if (near || slot_) n.gy = W.ground(n.p.x, n.p.z, n.p.y + (path ? .24f : .45f)).y;
      n.p.y = n.p.y < n.gy ? damp(n.p.y, n.gy, 16, dt) : std::max(n.gy, n.p.y - std::max(.4f, (n.p.y - n.gy) * 9) * dt);
    }
    float sp = len(flat(n.p - at0 - n.slide * dt)) / dt;
    n.sp = n.mode == M_SIT || n.mode == M_DIVE ? 0 : damp(n.sp, sp > 12 ? 0 : sp, 14, dt);
    if (n.sp < .04f) n.sp = 0;
    stride(n, dt);
    if (n.kit & KT_DOG) heel(n, dt);
    if (speed > .5f && n.mode != M_FIGHT) {
      n.stuck += dt;
      if (n.stuck > 2.2f) {
        if (len(flat(n.p - n.was)) < .45f) unstick(n, i);
        n.stuck = 0;
        n.was = n.p;
      }
    } else {
      n.stuck = 0;
      n.was = n.p;
    }
    const vec3 mvd = n.v;
    if (n.mode != M_SIT && n.mode != M_DIVE) {
      if (dot(flat(mvd), flat(mvd)) > .06f && !turnTo)
        face = toYaw(mvd);
      else if (n.cool > .1f && n.mode != M_FLEE)
        face = toYaw(-to);
      else if (!turnTo)
        face = n.yaw;
      float cap = n.mode == M_FLEE || n.mode == M_FIGHT ? 9.f : 4.5f;
      n.yaw = wrapPi(n.yaw + clampf(wrapPi(face - n.yaw) * (1 - expf(-(cap + 2.5f) * dt)), -cap * dt, cap * dt));
    }

    // ---- the finer points of his pose
    if (n.mode == M_SIT && n.pal >= 0 && n.act != AC_PAPER) m = &npc[n.pal];
    const int other = m ? (int)(m - npc) : -1;
    const bool pals = m && len(m->p - n.p) < 2 && n.cool <= 0 && n.cheer < .05f && n.mode != M_FLEE;
    if (pals) {
      bool first = std::min(i, other) == i;
      talk = (sinf(gTime * .55f + std::min(i, other) * 1.7f) > 0) == first ? 1.f : 0.f;
    }
    float tr = n.stun > 0 ? .9f * smooth(.1f, 1.f, n.stun) : n.cool > .75f && n.cool < 1.6f ? .8f : 0;
    n.react = damp(n.react, tr, tr > n.react ? 12 : 2.2f, dt);
    n.talk = damp(n.talk, talk, 4, dt);
    if (n.cool > 0 || n.cheer > .1f) arm = 0;
    n.phone = damp(n.phone, n.hold ? arm : 0, 5, dt);
    float gz = 0;
    vec3 look_ = n.eye;
    bool eye = n.eyeT > 0;
    if (!eye && d < (n.fan ? 26.f : 7.f) && fabsf(dy) < 6 && ((hero.mode == PM_BOARD && spd > 2) || n.fan || bailed || n.cool > 0)) {
      eye = true;
      look_ = me;
    }
    if (!eye && gTime - gLoudT < .5f && d < 13 && (n.id * 7 + (int)(gTime / 6)) % 3 == 0) eye = true, look_ = gLoudAt;  // whose music is that
    if (!eye && pals) {
      eye = true;
      look_ = m->p;
    }
    if (eye)
      gz = wrapPi(toYaw(look_ - n.p) - n.yaw);
    else if (n.mode == M_WALK && !n.jog)
      gz = .35f * sinf(gTime * .31f + n.id) * smooth(.4f, .9f, sinf(gTime * .17f + n.id * 2.3f));
    if (fabsf(gz) > 2.0f || (n.phone > .5f && n.hold != HD_CALL && n.hold != HD_FOLD && n.hold != HD_POINT && n.hold != HD_TONGS)) gz = 0;
    n.gaze = damp(n.gaze, clampf(gz, -1.15f, 1.15f), 5, dt);
    return hit_;
  }
  // No progress for a while: turn round, or give up on what he was heading for.
  void unstick(Npc &n, int i) {
    if (n.mall && n.mode == M_WALK) {
      n.goal = n.p;
      n.dir = -n.dir;
      return;
    }
    if (n.mode == M_WALK && n.link >= 0 && (n.lead || n.mate < 0)) {
      n.lat = -n.lat;
      n.think = 0;
      if (++n.b >= 2) {
        n.b = 0;
        n.link = at(n.link).rev;
        n.next = -1;
        n.dir = at(n.link).d;
      }
    } else if (n.mode == M_WALK)
      part(i);
    else if (n.mode == M_FLEE) {
      if (n.link >= 0) {
        n.link = at(n.link).rev;
        n.next = -1;
      }
      if (n.guts < .5f) {
        n.mode = M_COWER;
        n.t = n.a = 0;
        n.fuss = 4;
      }
    } else if (n.mode == M_STAND)
      n.home = n.p;
    else if (n.mode == M_GAWK)
      n.goal = n.p;
    else if (n.mode != M_FIGHT)
      resume(n);
  }
  // ---- pigeons ----
  static bool openGround(vec3 p) {
    return !solidNear(p, .4f, [&](const Solid &s) {
      float u, v;
      return !(s.thin && s.yb > p.y + 40) && s.local(p.x, p.z, u, v, .16f) && s.y0 < p.y + .3f && s.top(clampf(u, -s.hx, s.hx)) > p.y + .05f;
    });
  }
  static bool openSky(vec3 p) { return W.ground(p.x, p.z, p.y + 6).y < p.y + .3f; }  // he comes from above, not under an awning
  vec3 roost(vec3 c) {
    for (int k = 0; k < 14; k++) {
      vec3 p = c + vec3{r.r(-2.8f, 2.8f), 0, r.r(-1.8f, 1.8f)};
      Ground g = W.ground(p.x, p.z, c.y + .6f);
      p.y = g.y;
      if (fabsf(p.y - c.y) < .8f && g.n.y > .97f && openGround(p) && openSky(p)) return p;
    }
    return c;
  }
  // Finds two or three spots with room for a flock: the plaza first, then lawns, piers and quiet stretches of pavement.
  void nest() {
    vec3 h[3];
    int n = 0;
    if (len(me - vec3{-14, 0, 24}) < 60) {
      h[n++] = {-24, CURB, 24.2f};
      h[n++] = {-3, CURB, 31};
      h[n++] = {-14, CURB, 24.6f};
    }
    for (int k = 0; k < 60 && n < 3; k++) {
      vec3 p = me + yawDir(r.r(0, TAU)) * r.r(9, 48);
      int l = net.find(p, 14, nullptr, true);
      if (l < 0) continue;
      const auto &q = at(l);
      bool green = q.kind == WalkNet::PATH || q.kind == WalkNet::PIER || q.kind == WalkNet::PLAZA;
      if (q.kind == WalkNet::CROSS || q.kind == WalkNet::DRIVE || q.kind == WalkNet::DECK || (!green && k < 30)) continue;
      p.y = q.p.y;
      if (!green) p = q.p + q.d * clampf(dot(p - q.p, q.d), 0, q.len) + side(q.d) * r.r(q.lo, q.hi);
      Ground g = W.ground(p.x, p.z, p.y + 1);
      if (fabsf(g.y - p.y) > 1.2f || g.y < waterY(p.x, p.z) + .1f) continue;
      p.y = g.y;
      if (!openGround(p) || !openSky(p) || carAt(p, 1.5f) >= 0) continue;
      bool far = true;
      for (int i = 0; i < n; i++) far &= len(h[i] - p) > 9;
      if (far) h[n++] = p;
    }
    for (int i = 0; i < PIGEONS; i++) {
      Bird &b = bird[i];
      if (b.st > 0 && len(b.p - me) < 60) continue;
      if (!n || gEnv.night() > .7f || gEnv.rain > .6f) {
        b.st = -1;
        continue;
      }
      vec3 c = h[i < 5 ? 0 : i < 8 ? std::min(1, n - 1) : n - 1];
      if (b.st == 0 && len(b.p - me) < 30 && len(b.home - c) < 60) continue;
      b = Bird();
      b.home = b.p = b.tgt = roost(c);
      b.yaw = r.r(0, 6);
      b.t = r.r(0, 5);
    }
    nestAt = me;
  }
  void flock(float dt) {
    if (tick % 120 == 0 && (len(me - nestAt) > 34 || bird[0].st < 0)) nest();
    bool scared = false;
    vec3 rise;
    vec3 loud;
    float boom = 0;
    for (const Event &e : gEvents.last)
      if (e.type == EV_SHOT || e.type == EV_EXPLODE || (e.type == EV_CRASH && e.mag > 4)) {
        loud = e.p;
        boom = 40;
      }
    for (int i = 0; i < PIGEONS; i++) {
      Bird &b = bird[i];
      if (b.st < 0) continue;
      b.t -= dt;
      const float ds = len(b.p - me);
      if (b.scare > 0) b.scare -= dt;
      if (b.st == 0) {  // on the ground: potter about, peck, look up
        b.pt += dt;
        float pk = 0;
        if (b.t < 0) {
          b.t = r.r(.7f, 2.6f);
          b.pt = 0;
          float c = r.f();
          b.v = {0, 0, 0};
          if (c < .45f)
            b.peck = std::max(b.peck, .01f);
          else if (c < .85f) {
            b.peck = 0;
            for (int k = 0; k < 6; k++) {
              vec3 h = b.home - b.p;
              float a = len(flat(h)) > 2.2f && k < 4 ? toYaw(h) + r.r(-.5f, .5f) : b.yaw + r.r(-1.3f, 1.3f) * (1 + k * .3f);
              vec3 u = yawDir(a);
              float L = r.r(.3f, .8f);
              if (openGround(b.p + u * (L * .5f)) && openGround(b.p + u * (L + .15f)) &&
                  fabsf(W.ground(b.p.x + u.x * L, b.p.z + u.z * L, b.p.y + .3f).y - b.p.y) < .2f) {
                b.v = u * .34f;
                b.t = L / .34f;
                break;
              }
            }
          } else
            b.peck = 0;
        }
        bool eat = b.peck > 0;
        if (eat) pk = std::max(0.f, sinf(b.pt * 13)) * (sinf(b.pt * 3.1f + i) > -.35f ? 1.f : 0.f);
        b.peck = eat ? std::max(.01f, damp(b.peck, pk, 30, dt)) : damp(b.peck, 0, 20, dt);
        if (len(b.v) > .05f) b.yaw += wrapPi(toYaw(b.v) - b.yaw) * (1 - expf(-9 * dt));
        if ((tick + i) % 6 == 0) {
          for (auto &n : folk())
            if (n.on && n.sp > .3f) {
              vec3 a = flat(b.p - n.p);
              float L = len(a), m = n.kit & KT_DOG ? 1.7f : n.sp > 2 ? 1.5f : .95f;
              if (L < m && L > .01f && fabsf(n.p.y - b.p.y) < .5f) {
                if ((L < .45f || n.sp > 2 || n.kit & KT_DOG) && b.scare <= 0)
                  b.scare = .05f;
                else {
                  vec3 u = a / L;
                  if (openGround(b.p + u * .3f)) {
                    b.v = u * .75f;
                    b.t = std::max(b.t, .3f);
                    b.peck = 0;
                  }
                }
              }
            }
          for (auto &c : cars.v)
            if (c.on && fabsf(c.p.x - b.p.x) < 12 && fabsf(c.p.z - b.p.z) < 12 && len(c.v) > 1.5f && len(c.p - b.p) < 3.2f + len(c.v) * .45f && b.scare <= 0)
              b.scare = r.r(.01f, .2f);
        }
        b.p += b.v * dt;
        if ((tick + i) % 4 == 0) b.home.y = W.ground(b.p.x, b.p.z, b.p.y + .3f).y;
        b.p.y = damp(b.p.y, b.home.y, 12, dt);
        b.fly = damp(b.fly, 0, 9, dt);
        b.flap += len(b.v) * 42 * dt;
        if (ds < 1.6f + spd * .28f && spd > 1.2f && fabsf(b.p.y - me.y) < 2.5f && b.scare <= 0) b.scare = .01f + r.r(0, .10f) * ds;
        if (len(b.p - loud) < boom && b.scare <= 0) b.scare = r.r(.02f, .3f);
        if (b.scare > 0 && b.scare - dt <= 0) {
          b.scare = -1;
          vec3 aw = norm(flat(b.p - me) + flat(r.dir()) * 1.2f);
          b.v = {aw.x * 3.2f, r.r(3.6f, 5.2f), aw.z * 3.2f};
          b.st = 1;
          b.t = r.r(4.5f, 8.5f);
          b.tgt = roost(b.home);
          b.peck = 0;
          if (ds < 40) scared = true, rise = b.p;
          for (auto &o : bird)
            if (o.st == 0 && o.scare <= 0 && len(o.p - b.p) < 1.6f) o.scare = r.r(.06f, .35f);
        }
      } else {  // in the air: wheel around together, then glide back down
        bool down = b.t < 0;
        if (down && b.t > -.1f && len(b.tgt - me) < 5 && spd > 1) b.t = 1.5f;
        float a = gTime * .55f + (i % 7) * .16f + b.home.x, rad = 9 + (i % 5) * .8f;
        vec3 tgt = down ? b.tgt + vec3{0, std::max(0.f, len(flat(b.tgt - b.p)) * .55f - .4f), 0}
                        : b.home + vec3{cosf(a) * rad, 8.5f + (i % 4) * .7f, sinf(a) * rad * .7f},
             to = tgt - b.p;
        float L = len(to), vm = down ? std::min(6.5f, L * 1.7f + .5f) : 7.f;
        b.v = damp(b.v, norm(to) * vm, down ? 3.2f : 1.5f, dt);
        if ((tick + i) % 5 == 0) {
          float top = W.ground(b.p.x + b.v.x * .2f, b.p.z + b.v.z * .2f, b.p.y + 6).y;
          b.top = b.p.y < top + .25f && len(flat(b.tgt - b.p)) > .3f ? 26.f : 0;
          b.low = W.ground(b.p.x, b.p.z, b.p.y + .2f).y;
          if (down && b.t < -5 && b.low > b.p.y - 4) b.tgt = {b.p.x, b.low, b.p.z};  // something is in the way of his place: he sits down on it
        }
        b.v.y += b.top * dt;
        b.p += b.v * dt;
        b.yaw += wrapPi(toYaw(b.v) - b.yaw) * (1 - expf(-8 * dt));
        bool glide = !down && b.v.y < .4f && sinf(gTime * .9f + i) > .2f;
        b.flap += dt * (glide ? 6 : 36);
        b.fly = damp(b.fly, 1, 14, dt);
        b.p.y = std::max(b.p.y, b.low);
        if (down && len(b.p - b.tgt) < .12f) {
          b.st = 0;
          if (fabsf(b.p.y - b.home.y) > .3f) b.home = b.p;
          b.home.y = b.p.y;
          b.v = {0, 0, 0};
          b.t = r.r(.4f, 1.4f);
          b.peck = 0;
          b.scare = -1;
        }
      }
    }
    if (scared) {
      const float p = r.r(.92f, 1.1f);
      if (fabsf(gTime - wingT) > .35f) {
        wingT = gTime;
        noiseAt(SX_FLUTTER, rise, .55f, p);
      }
    }  // they go up one after another, but it is one rush of wings
  }
  // ---- the crowd beyond ----
  // Past a few dozen metres people are only figures: they follow the pavement and the lights and nothing else. One who comes close becomes somebody, and
  // somebody who wanders off becomes a figure again.
  enum FarBits { FG_JOG = 16, FG_STILL = 32, FG_TOUR = 64, FG_RUN = 128 };
  struct Fig {
    int link = -1, next = -1, look = 0, id = 0, kit = 0, mate = -1;
    float s = 0, lat = 0, want = 1.3f, v = 0, wait = 0, to = 0;
  };  // mate: the figure he walks behind. to: where he would rather walk, to pass a lamp post
  Fig fig[FAR_N];
  int figs = 0;
  float rIn = 60, rOut = 130, wantIn = 30, wantFar = 100;  // rIn: people live within, rOut: figures within
  vec3 spot(const WalkNet::Link &l, float s, float lat) const {
    if (gTown.on && l.kind == WalkNet::PATH) lat = clampf(lat, l.lo, l.hi);
    return l.p + l.d * s + side(l.d) * lat;
  }
  static float figPhase(int kit, float s, const Look &l) { return s * TAU / cycleOf(l, kit & FG_RUN ? 4.5f : kit & FG_JOG ? 3.1f : 1.4f); }
  int blank() const {
    for (int i = 0; i < FAR_N; i++)
      if (fig[i].link < 0) return i;
    return -1;
  }
  void lose(int i) {
    for (Fig &o : fig)
      if (o.mate == i) o.mate = -1;
    fig[i].link = -1;
  }

  void newcomer(bool now) {
    int i = blank();
    float s, lat;
    vec3 p;
    if (i < 0) return;
    int id = somewhere(now ? rIn : spd > 6 ? rIn + 25 : rIn, rOut, s, lat, p);
    if (id < 0) return;
    const float d = len(p - me);
    // On the move they come in over the far rim ahead, small and in sight as they may be, or the street in front would run empty: all that comes unseen comes behind.
    const bool rim = gTown.on && !now && spd > 3 && d > std::min(rOut - 9, std::max(rOut - 35, 105.f)) && dot(p - me, mv) > 0;
    if (gTown.on ? !now && (spd > 3 ? !rim : seen(p)) : !now && d < rOut - 9 && (seen(p) || (spd > 8 && d < 80))) return;
    if (gTown.on && at(id).kind == WalkNet::PATH && blocked(p, .32f)) return;
    Npc n;
    n.link = id;
    n.p = p;
    n.dir = at(id).d;
    n.yaw = toYaw(n.dir);
    n.lat = lat;
    cast(n);
    Fig &f = fig[i];
    f = Fig();
    f.link = id;
    f.s = s;
    f.lat = f.to = n.lat;
    f.want = n.jog ? 3.1f : n.want;
    f.look = n.lk;
    f.kit = n.kit | (n.jog ? FG_JOG : 0) | (n.tourist ? FG_TOUR : 0);
    f.id = ++ids & 0x7fff;
    figs++;
    if (n.jog || n.kit || n.tourist || !r.chance(gTown.on ? .34f : .24f)) return;
    const float beside = f.lat + (f.lat > 0 ? -.68f : .68f);
    if (gTown.on && at(id).kind == WalkNet::PATH && (beside < at(id).lo || beside > at(id).hi)) return;
    if (gTown.on) {
      const vec3 p = spot(at(id), s, beside);
      if ((!now && !rim && seen(p)) || (at(id).kind == WalkNet::PATH && blocked(p, .32f))) return;
    }
    int m = blank();
    if (m < 0) return;
    Look k = randomLook(r);
    localDress(k,n.p);
    if (k.bag > 1) k.bag = 0;
    k.hold = 0;
    f.want = std::min(f.want, 1.25f);
    Fig &o = fig[m];
    o = f;
    o.look = gWardrobe.put(k);
    o.id = ++ids & 0x7fff;
    o.mate = i;
    o.lat = o.to = beside;
    if (gEnv.rain > .3f) o.kit |= KT_UMBRELLA;
    figs++;
  }
  // A figure is close enough to be looked at: gives him a body. The two of a pair come together.
  bool promote(int i) {
    Fig &f = fig[i];
    if (f.mate >= 0 && fig[f.mate].link >= 0) return promote(f.mate);
    int m = -1;
    for (int k = 0; k < FAR_N; k++)
      if (fig[k].link >= 0 && fig[k].mate == i) m = k;
    int a[2] = {i, m}, who[2] = {-1, -1};
    for (int k = 0; k < 2; k++) {
      if (a[k] < 0) continue;
      Fig &g = fig[a[k]];
      int q = slot();
      if (q < 0) break;
      const auto &l = at(g.link);
      vec3 p = spot(l, g.s, g.lat);
      if (!stand(p, l)) {
        p = spot(l, g.s, 0);
        if (!stand(p, l)) break;
      }
      if (carAt(p, .3f) >= 0 || crowded(p, .45f)) break;
      const vec3 old = spot(l, g.s, g.lat);
      if (gTown.on && len(old - p) > .5f && (seen(old) || seen(p))) break;
      Npc &n = npc[q];
      n = Npc();
      n.on = true;
      n.id = g.id;
      n.lk = g.look;
      n.look = gWardrobe[g.look];
      n.link = g.link;
      n.lat = g.lat;
      n.p = p;
      n.gy = p.y;
      n.dir = l.d;
      n.yaw = n.face = toYaw(l.d);
      n.want = g.want;
      n.v = l.d * g.v;
      n.sp = n.sp0 = g.v;
      n.phase = figPhase(g.kit, g.s, n.look);
      n.kit = g.kit & 15;
      n.jog = g.kit & FG_JOG;
      n.tourist = g.kit & FG_TOUR;
      n.guts = r.f();
      n.jay = r.chance(.42f);
      n.stopT = r.r(2, 30);
      if (n.kit & KT_DOG) {
        n.pet = p + l.d * .8f;
        n.petYaw = n.yaw;
      }
      if (g.kit & FG_RUN) {
        n.dread = .05f;
        n.from = p - l.d * 9;
        n.fuss = 5;
      }
      who[k] = q;
    }
    if (who[0] < 0) return false;
    if (who[1] >= 0) pair(who[0], who[1], fig[m].lat - f.lat);
    if (who[1] >= 0) fig[m].link = -1, figs--;
    lose(i);
    figs--;
    return true;
  }
  // And back again. Only somebody who is simply walking along.
  bool demote(int i) {
    Npc &n = npc[i];
    if (n.mode != M_WALK || n.link < 0 || n.rag >= 0 || n.dread > 0 || n.stun > 0 || n.limp > 0 || n.puppet || n.vendor || n.ward || n.post >= 0 || n.car >= 0 ||
        n.want == 0 || n.hp < .7f || n.cheer > .1f)
      return false;
    if (n.mate >= 0 && !n.lead) return demote(n.mate);
    int m = n.mate, a = blank();
    if (a < 0) return false;
    if (m >= 0 && (npc[m].mode != M_WALK || npc[m].rag >= 0 || figs + 2 > FAR_N)) return false;
    if (gTown.on) {
      const auto &l = at(n.link);
      for (int k : {i, m}) if (k >= 0) {
        const vec3 p = npc[k].p;
        const float s = clampf(dot(p - l.p, l.d), 0, l.len);
        const float lat = clampf(dot(p - l.p, side(l.d)), l.lo, l.hi);
        const vec3 q = spot(l, s, lat);
        if (len(q - p) > .5f && (seen(p) || seen(q))) return false;
        if (k == m && fabsf(dot(p - n.p, l.d)) > .7f && seen(p)) return false;
      }
    }
    auto put = [&](int k, const Npc &q) {
      Fig &f = fig[k];
      const auto &l = at(n.link);
      f = Fig();
      f.link = n.link;
      f.s = clampf(dot(q.p - l.p, l.d), 0, l.len);
      const float pad = gTown.on ? 0 : 1;
      f.lat = clampf(dot(q.p - l.p, side(l.d)), l.lo - pad, l.hi + pad);
      f.want = q.want;
      f.to = f.lat;
      f.v = q.sp;
      f.look = q.lk;
      f.id = q.id;
      f.kit = q.kit | (q.jog ? FG_JOG : 0) | (q.tourist ? FG_TOUR : 0);
      figs++;
    };
    put(a, n);
    if (m >= 0) {
      int b = blank();
      if (b >= 0) {
        put(b, npc[m]);
        fig[b].mate = a;
      }
      drop(m);
    }
    drop(i);
    return true;
  }
  static bool thinning(int have, float want) {
    return have > want + (want > 0 ? 2 : 0) && gTown.file == "london-on";
  }
  void figures(float dt) {
    const float rain = gEnv.rain;
    for (int i = (int)(tick & 1); i < FAR_N; i += 2) {
      Fig &f = fig[i];
      if (f.link < 0) continue;
      const auto *l = &at(f.link);
      const auto *before = l;
      const float was = f.s, lateral = f.lat;
      const float h = dt * 2;
      if (f.mate >= 0) {
        const Fig &o = fig[f.mate];
        if (o.link < 0)
          f.mate = -1;
        else {
          f.link = o.link;
          f.s = o.s;
          f.v = o.v;
          f.lat += clampf(o.lat + (f.lat > o.lat ? .68f : -.68f) - f.lat, -.6f * h, .6f * h);
          const auto &q = at(f.link);
          if (gTown.on && q.kind == WalkNet::PATH && fabsf(clampf(o.lat, q.lo, q.hi) - clampf(f.lat, q.lo, q.hi)) < .55f)
            f.s = std::max(0.f, o.s - .78f);
          f.kit = (f.kit & ~(FG_STILL | FG_RUN)) | (o.kit & (FG_STILL | FG_RUN));
        }
      } else {
        float want = f.kit & FG_RUN ? 4.5f : f.want;
        if (l->kind == WalkNet::CROSS) want = std::max(want, 1.5f);
        if (f.s > l->len - .1f) {
          if (f.next < 0) {
            f.next = choose(f.kit & FG_JOG, f.link);
            if (at(f.next).kind == WalkNet::CROSS && at(f.next).nd < 0 && l->kind == WalkNet::CROSS) f.next = l->rev;
            f.wait = 0;
          }
          const auto &x = at(f.next);
          bool go = x.kind != WalkNet::CROSS || x.nd < 0 || f.kit & FG_RUN || gMap.walk(x.nd, x.ph, gTime, clampf(x.len / 1.6f - 2, 4, 12));
          if (go) {
            f.link = f.next;
            f.next = -1;
            f.s = 0;
            l = &x;
            f.to = clampf(f.to, x.lo, x.hi);
          } else {
            want = 0;
            if ((f.wait += h) > 50) f.next = -1;
          }
        }
        if (want == 0) f.v = 0;
        f.v = damp(f.v, want, 5, h);
        f.s += f.v * h;
        // Ease in from the edge before the offset swings round a corner.
        const float to = gTown.on && l->len - f.s < 3 ? clampf(f.to, -.65f, .65f) : f.to;
        f.lat += clampf(to - f.lat, -.6f * h, .6f * h);
        f.kit = f.v < .1f ? f.kit | FG_STILL : f.kit & ~FG_STILL;
        if (f.kit & FG_RUN && (f.wait += h) > 9) f.kit &= ~FG_RUN, f.wait = 0;
      }
      const auto &step = at(f.link);
      if (gTown.on && before != &step) {
        // Keep the same side of the pavement on turning back.
        f.lat = clampf(lateral, before->lo, before->hi);
        if (dot(before->d, step.d) < 0) f.to = f.lat = -f.lat;
      }
      if (gTown.on && step.kind == WalkNet::PATH && (before != &step || (tick / 2 + i) % 4 == 0) &&
          blocked(spot(step, std::min(step.len, f.s + .18f), f.lat), .32f)) {
        f.link = before->rev;
        f.s = before->len - was;
        f.to = f.lat = -lateral;
        f.mate = f.next = -1;
      }
      if ((tick / 2 + i) % 16 == 0) {
        const auto &q = at(f.link);
        if (f.v > .5f && f.mate < 0 && q.kind != WalkNet::CROSS) {
          const auto shut = [&](float lat) { return blocked(spot(q, std::min(q.len, f.s + 2), lat), .3f); };
          if (shut(f.to))
            for (float o : {.7f, -.7f, 1.4f, -1.4f, 2.1f, -2.1f})
              if (f.to + o > q.lo && f.to + o < q.hi && !shut(f.to + o)) {
                f.to += o;
                break;
              }
        }
        if (f.mate < 0 && f.v > .3f && q.kind != WalkNet::CROSS) {  // nobody walks through another out there either: who comes towards him, or is just ahead, is passed on the right
          float l = 0, r = 0;  // how far the one beside him reaches: both have to get past
          for (const Fig &o : fig)
            if (o.link >= 0 && o.mate == i) (o.lat < f.lat ? l : r) = .68f;
          for (int j = 0; j < FAR_N; j++) {
            const Fig &o = fig[j];
            if (j == i || o.link < 0 || o.mate == i || (o.link != f.link && o.link != q.rev)) continue;
            const bool meets = o.link != f.link;
            const float ds = (meets ? q.len - o.s : o.s) - f.s, lat = meets ? -o.lat : o.lat;
            if (ds < 0 || ds > (meets ? 7.f : 1.8f) || (!meets && o.v >= f.v) || lat < f.to - l - .62f || lat > f.to + r + .62f) continue;
            const float to = lat + .72f + l;
            f.to = to + r < q.hi - .15f ? to : std::max(q.lo + .15f + l, lat - .72f - r);
          }
        }
        const vec3 p = spot(q, f.s, f.lat);
        float d = len(flat(p - me));
        if (rain > .3f && !(f.kit & (15 | FG_JOG)) && f.id % 3) f.kit |= KT_UMBRELLA;
        if (rain < .1f) f.kit &= ~KT_UMBRELLA;
        const bool surplus = d >= rIn && thinning(figs, wantFar);
        if ((surplus || d > rOut + 7 || fabsf(q.p.y - me.y) > 30) && (!gTown.on || (!seen(p) && !seen(spot(*before, was, lateral))))) {
          lose(i);
          figs--;
        } else if (d < rIn && f.mate < 0 && !promote(i) && d < rIn - 9 && f.s > 1 && at(f.link).kind != WalkNet::CROSS && !makeRoom()) {
          f.link = at(f.link).rev;
          f.s = at(f.link).len - f.s;
          f.lat = -f.lat;
          f.to = -f.to;
          f.next = -1;
        }
      }
    }
  }
  // All bodies are taken and one more is needed: somebody strolling at the edge gives his up.
  bool makeRoom() {
    int b = -1;
    float bd = rIn - 12;
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && npc[i].mode == M_WALK) {
        float d = len(npc[i].p - me) + (seen(npc[i].p) ? 0 : 20);
        if (d > bd) {
          bd = d;
          b = i;
        }
      }
    return b >= 0 && slot() < 0 && demote(b);
  }
  static bool passing(const Npc &n) {
    return (n.site < 0 && n.post < 0 && !n.puppet && !n.mall && n.link >= 0) || gTown.file != "london-on";
  }
  int tally() {
    count = 0;
    for (auto &n : folk()) count += n.on && passing(n);
    return count;
  }
  void fill() {
    for (Fig &f : fig) f.link = -1;
    figs = 0;
    staff(true);
    for (int k = 0; k < 900 && tally() < wantIn; k++) arrive(true);
    for (Npc &n : folk())
      if (n.on && n.mode == M_WALK) n.stopT *= r.f();
    for (int k = 0; k < 2400 && figs < wantFar; k++) newcomer(true);
  }
  void populate(float dt) {
    if (tick % 60 == 0) {
      tally();
      staff(false);
      for (auto &q : folk())
        if (q.on && q.lk >= 0) gWardrobe.worn[q.lk] = gTime;
      for (auto &q : fig)
        if (q.link >= 0) gWardrobe.worn[q.look] = gTime;
    }
    int i = (int)(tick % NPC_N);
    Npc &n = npc[i];
    if (n.on && !n.puppet && !n.mall) {
      vec3 d = n.p - me;
      float L = len(flat(d));
      const bool walker = passing(n);
      const float radius = walker ? rIn : 74;
      const bool far = L > radius + 45 || fabsf(d.y) > 40;
      const bool quiet = walker && n.mode == M_WALK && thinning(count, wantIn);
      const bool surplus = L > 24 && (quiet || L > radius + 8 || (spd > 7 && L > 45) || count > wantIn + 14 || n.downT > 40);
      if (L > radius + 5 && demote(i))
        count -= walker;
      else if ((far && !gTown.on) || ((far || surplus) && !seen(n.p))) {
        drop(i);
        count -= walker;
      } else if (n.on && gEnv.rain > .3f && !n.kit && !n.jog && n.mode == M_WALK && !n.look.hold && r.chance(.08f))
        shelter(n);
      else if (gEnv.rain < .1f)
        n.kit &= ~KT_UMBRELLA;
    }
    if (count < wantIn * .7f && count < NPC_N - 4) {
      if (const int j = arrive(false); j >= 0) count += gTown.on && npc[j].mate >= 0 ? 2 : 1;
    }
    if (figs < wantFar && (!gTown.on || spd > 8 || tick % 4 == 0))
      for (int k = 0; k < (spd > 8 ? 4 : 2) && figs < wantFar; k++) newcomer(false);
    figures(dt);
  }

  // One tick of everybody. Returns the slot of someone the player ran into, or -1.
  int step(float dt, vec3 sp, vec3 sv, bool bailed) {
    tick++;
    float jump = len(sp - me);
    me = sp;
    mv = sv;
    spd = len(flat(sv));
    bool fresh = jump > 30;
    if (fresh) reset();
    if (fresh || ((W.version != seenVer || len(flat(me - seenAt)) > 28) && tick % 12 == 0)) survey();
    if (fresh || len(flat(me - poolAt)) > 14 || (tick % 600 == 0 && gTown.file == "london-on")) poll();
    hear(dt, bailed);
    if (tick % 3 == 0) threats(dt * 3);
    if ((visiting || !W.arcades.empty()) && (fresh || tick % 36 == 1 || (!visiting && tick % 8 == 0))) mallCrowd(fresh);
    if (fresh)
      fill();
    else
      populate(dt);
    hushT -= dt;
    fightT -= dt;
    chatter();
    int hit = -1;
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && person(i, dt, bailed)) hit = i;
    apart(dt);
    flock(dt);
    return hit;
  }
  void write(Snap &s) const {
    for (int i = 0; i < NPC_N; i++) {
      const Npc &n = npc[i];
      NpcS o;
      if (!n.on) {
        s.npc[i] = o;
        continue;
      }
      o.id = (int16_t)n.id;
      o.look = (int16_t)n.lk;
      o.p = n.p;
      o.yaw = n.yaw;
      o.phase = n.phase;
      o.speed = n.sp;
      o.lean = (int8_t)lroundf(n.acc * 100);
      o.react = n.react;
      o.cheer = n.cheer;
      o.phone = n.phone;
      o.talk = n.talk;
      o.clap = n.clap;
      o.gaze = n.gaze;
      o.hold = (int8_t)n.hold;
      o.kit = (int8_t)n.kit;
      o.pet = n.pet;
      o.petYaw = n.petYaw;
      o.petPh = n.petPh;
      o.a = n.a;
      o.b = n.b;
      if (n.rag >= 0) {
        o.pose = PK_RAGDOLL;
        o.a = (float)n.rag;
        s.rag[n.rag].npc = (int16_t)i;
        s.rag[n.rag].k = rag[n.rag].skel(n.look);
        s.npc[i] = o;
        continue;
      }
      switch (n.mode) {
        case M_FLEE:
        case M_CHASE:
          o.pose = PK_RUN;
          o.b = n.mode == M_FLEE && n.limp <= 0 ? .85f * sat(n.t) * (n.id % 3 ? 1.f : 0.f) : 0;
          if (n.limp > 0 || n.sp < 2) o.pose = PK_NONE;
          break;
        case M_COWER:
          o.pose = PK_COWER;
          break;
        case M_HANDS:
          o.pose = PK_HANDSUP;
          break;
        case M_SIT:
          o.pose = PK_SIT;
          break;
        case M_DOWN:
          o.pose = PK_FALLEN;
          o.a = .5f;
          break;
        case M_FIGHT:
          o.pose = n.sp > 1.2f ? PK_RUN : PK_PUNCH;
          if (n.sp > 1.2f) o.b = 0;
          break;
        case M_DIVE:
          o.hold = HD_DIVE;
          break;
        case M_PUPPET:
          o.pose = (int16_t)n.pose;
          break;
        default:
          if (n.sp > 2.1f) {
            o.pose = PK_RUN;
            o.b = 0;
          }
      }
      s.npc[i] = o;
    }
    for (int i = 0; i < FAR_N; i++) {
      const Fig &f = fig[i];
      FarS &o = s.far[i];
      if (f.link < 0) continue;
      o.link = f.link;
      o.look = (int16_t)f.look;
      o.id = (int16_t)f.id;
      o.lat = (int8_t)clampf(f.lat * 16, -127, 127);
      o.kit = (uint8_t)f.kit;
      o.s = f.s;
    }
    for (int i = 0; i < PIGEONS; i++) {
      const Bird &b = bird[i];
      s.bird[i] = {b.st < 0 ? vec3{0, -50, 0} : b.p, b.yaw, b.flap, b.fly, b.peck};
    }
  }
  // Everybody in view, from a snapshot. The nearest get every detail; how near counts by their size on the screen.
  void draw(MB &b, const Snap &s, const View &v) {
    const vec3 f = norm(v.at - v.eye), rt = norm(cross(f, vec3{0, 1, 0})), up = cross(rt, f);
    const float fy = tanf(v.fov * .5f), ty = std::max(fy, gWide), tx = std::max(fy * R.W / std::max(1, R.H), gWide), zoom = fy / tanf(.5f);
    struct D {
      float d;
      int i;
    };
    const bool london = gTown.file == "london-on";
    const float farDetail = london ? 48 : 58;
    D q[NPC_N];
    int n = 0;
    for (int i = 0; i < NPC_N; i++) {
      const NpcS &o = s.npc[i];
      if (o.id < 0) continue;
      vec3 d = o.p + vec3{0, .9f, 0} - v.eye;
      float L = len(d), z = dot(d, f), m = L < 25 ? 3.2f : 1.4f;
      if (gBehind && z < 0 && L < 70) z = -z;  // in the mirror
      if ((!gTown.on && L > 135) || z < -m || fabsf(dot(d, rt)) > std::max(z, 0.f) * tx * 1.03f + m || fabsf(dot(d, up)) > std::max(z, 0.f) * ty * 1.03f + m + 1) continue;
      q[n++] = {L * zoom, i};
    }
    std::sort(q, q + n, [](const D &a, const D &c) { return a.d < c.d; });
    for (int k = 0; k < n; k++) {
      const NpcS &o = s.npc[q[k].i];
      bool inside = !W.arcades.empty() && W.mallAt(o.p);
      const Look &l = gWardrobe.out(o.look);
      int lod = q[k].d < 8.5f && k < 7 ? 0 : q[k].d < 25 && k < 30 ? 1 : 2;
      static Footwork feet[NPC_N];
      Footwork &step = feet[q[k].i];
      const NpcS pose = lod < 2 ? step.stride(o,s.t) : o;
      Skel sk = personSkel(pose, l, s, lod < 2);
      if (lod < 2) {
        step.fit(sk, o, l, s.t);
        if (pose.speed < 2.5f) footing(sk, o, l, !lod);
      }
      if (!lod) eyesOf(o, sk, s, inside);
      const bool walking = london && !inside && (o.pose == PK_NONE || o.pose == PK_RUN) && !o.hold;
      if (walking && q[k].d >= farDetail) drawFar(b, sk, l);
      else if (bodyKit.on && !l.hero && (inside || (walking && q[k].d >= 20)))
        ::figures.draw(b, sk, l, lod, q[k].d < 8.5f ? 0 : q[k].d < 20 ? 2 : 3);
      else drawPerson(b, sk, l, lod);
      gFace = {};
      fx.feet(sk, len(o.p - v.eye));
      if (q[k].d < 60 && (o.hold || o.kit || (lod < 2 && (l.wear & WR_CAMERA)))) carry(b, o, l, sk, s, lod == 0);
    }
    for (Shown &o : gShown) {
      if (o.rig >= 0) {
        rocketCast.actor[o.rig].draw(*b.out, 3 * o.rig, o.n.p, o.n.yaw, o.n.phase / TAU, o.action, o.rigTime);
        continue;
      }
      Skel sk = o.action ? o.sample : personSkel(o.feet.stride(o.n,s.t), o.l, s);
      if (!o.action) o.feet.fit(sk, o.n, o.l, s.t);
      if (o.action == 3 || (!o.action && o.n.pose == PK_SIT)) {
        b.st = S(0x755139, M_CLOTH, .8f);
        const float h = o.action ? .485f * o.l.scale : .46f;
        b.X = mAt(o.n.p - vec3{0, o.action ? 0.f : h, 0}, o.n.yaw);
        b.box({.065f, h - .025f, 0}, {.235f, .025f, .29f});
        b.st = S(0x283333, M_CLOTH, .6f);
        for (float x : {-.11f, .24f})
          for (float z : {-.23f, .23f}) b.box({x, h / 2 - .025f, z}, {.02f, h / 2 - .025f, .02f});
        b.X = mat4();
      }
      const float d = len(o.n.p + vec3{0, .9f, 0} - v.eye) * zoom;
      if (d < 25) footing(sk, o.n, o.l, d < 8.5f), eyesOf(o.n, sk, s, false);
      if (o.gesture >= 0) gFace.hands[0] = gFace.hands[1] = {o.gesture, 1};
      if (d < 58) drawPerson(b, sk, o.l, d < 8.5f ? 0 : d < 25 ? 1 : 2);
      else drawFar(b, sk, o.l);
      gFace = {};
      if (o.n.hold || o.n.kit || (o.l.wear & WR_CAMERA)) carry(b, o.n, o.l, sk, s, d < 8.5f);
    }
    for (const FarS &o : s.far) {
      if ((size_t)o.link >= net.link.size()) continue;
      const auto &l = net.link[o.link];
      NpcS k;
      k.p = spot(l, o.s, o.lat / 16.f);
      vec3 d = k.p + vec3{0, .9f, 0} - v.eye;
      float L = len(d), z = dot(d, f);
      if (gBehind && L < 110) z = fabsf(z);
      if (z < 0 || fabsf(dot(d, rt)) > z * tx + 1.5f || fabsf(dot(d, up)) > z * ty + 2) continue;
      k.yaw = toYaw(l.d);
      k.id = o.id;
      k.kit = o.kit & 15;
      const Look &w = gWardrobe.out(o.look);
      k.phase = figPhase(o.kit, o.s, w);
      k.speed = o.kit & FG_STILL ? 0 : o.kit & FG_RUN ? 4.5f : o.kit & FG_JOG ? 3.1f : 1.4f;
      k.pet = k.p + l.d * .9f - side(l.d) * .5f;
      k.petYaw = k.yaw;
      k.petPh = o.s * 7.6f;
      Skel sk = personSkel(k, w, s);
      if (L * zoom < farDetail)
        drawPerson(b, sk, w, 2), fx.feet(sk, L);
      else
        drawFar(b, sk, w);
      if (k.kit && L * zoom < 80) carry(b, k, w, sk, s, false);
    }
    for (int i = 0; i < PIGEONS; i++) {
      const BirdS &o = s.bird[i];
      vec3 d = o.p - v.eye;
      float L = len(d);
      if (L < 55 && dot(d, f) > -1) pigeon(b, o, i, L * zoom < 12);
    }
  }
};
static Life life;
// ---- traffic -----------------------------------------------------------------
// Everybody who drives in the neighbourhood is an Agent that follows the lanes of gMap. The ones close to the player also hold a slot in `cars`, on rails, so
// that they can be hit, stolen and heard; the rest exist only here and are handed to the vehicle renderer as extra VehS, so a car looks the same on both sides
// of that border and the streets stay full as far as one can see. Parked cars work the same way: every legal space has its car for good, and only the nearest
// ones are real. The code is in 73_traffic.inc.
struct Take;
struct Rounds;
struct Buses;
struct GolfCarts;
struct Traffic {
  static const int AG = 560, KEEP = 14, FAR_N = 30 * 29;  // agents; slots of `cars` left to others; far records kept, 30 a second for as long as a replay can reach back
  // How many of its own the traffic makes real, and how many of those may stand parked. The rest of the pool is for wrecks: without room the living are only drawn, and shots and people go through them.
  static const int ROOM = 98, STAND = 54, DRIVE = 58;
  static constexpr float SIGHT = 300, GONE = 330, INF = 1e9f;
  static const uint32_t PARKED = 0x40000000, HOMES = 0x20000000;               // agents appear in the open no nearer than SIGHT; from PARKED on it is the gen of a parked car, from PARKED + HOMES on of one at a house
  enum Stage : uint8_t { T_DRIVE, T_HIT, T_BACK, T_YARD };         // on the lane; knocked off it, physics has the car; steering back to it; off the road on a bus route or the Parkway
  enum Halt : uint8_t { H_NONE, H_BUS, H_FARE, H_GOODS, H_LEAVE, H_ROUND };  // bus stop; a cab letting somebody in or out; a van double-parked with its hazards on; a garbage truck before the houses, see collection.h
  enum { WAY = 8 };  // pieces of road a driver knows of ahead. Outside city packs only the first four
  struct Agent {
    bool on = false;
    uint8_t kind = 0;
    Stage st = T_DRIVE;
    Halt halt = H_NONE;
    int8_t drv = DR_CIVIL;
    uint32_t gen = 0;
    vec3 col;
    int car = -1;  // car: slot in cars, or -1
    int plan[WAY] = {-1, -1, -1, -1, -1, -1, -1, -1}, back[2] = {-1, -1};
    float s = 0, v = 0, acc = 0, want = 0;  // plan: this lane and the next pieces of the way. s: front axle along plan[0]. want: acceleration asked for
    vec3 F, T, p, dir{1, 0, 0};
    bool rig = false;  // a tractor with a trailer. U: middle between the trailer's axles, tail: its slot in cars or -1, tgen, tcol: its gen and paint
    vec3 U, tcol{1, 1, 1};
    int tail = -1;
    uint32_t tgen = 0;
    float home = 0;  // where across his lane he rides when nothing is in the way: on a bicycle in the lane for those
    float lat = 0, latV = 0, latT = 0, steer = 0, odo = 0;  // front and rear axle on the road, middle of the body, heading. lat: how far the front axle is
                                                            // right of the lane's middle, latT: where it should be
    float zeal = -1, shy = 0;  // in a city pack: how far over the limit he goes, 0 the slowest of those who keep up .. 1, see goes(); shy: km/h he stays under it instead. Below 0: goes by pace
    float pace = 1, head = 1.2f, s0 = 2, A = 2, off = 1,
          rude = 0;  // share of the speed limit, headway, standing gap, acceleration, distance kept from the stop line, 0 polite .. 1 cab driver on a bad day
    float wait = 0, slow = 0, clear = 0, give = 0, honk = 0, panic = 0, way = 0, haltT = 0, haltS = 0, haltLat = 0, mindT = 0, sigT = 0, dive = 0, diveV = 0,
          roll = 0, tm = 0, age = 0, quiet = 0, back_ = 0, lastBack = 0, push = 0, asked = 0, squeeze = 0;  // squeeze: seconds left to go out of turn, where everybody waits for everybody
    bool blind = false;  // one in fifty does not look far behind him before he changes lanes
    int stops = -1;  // the lane at the end of which he has begun to stop on yellow
    int path = -1;  // on the Parkway: link in WalkNet
    int bus = -1;   // of a line: its place in Buses::run
    int lead = -1;  // whom he follows, however far ahead
    int askLane = -1, haltLane = -1, sig = 0,
        foe = -1;  // wait: seconds held up by something other than a light; slow: seconds in this queue, red lights included; clear: a siren is behind him and
                   // he makes room by going on over the crossing, give: he stops short of it because one is coming from the side; way: seconds left of making
                   // way; back_: metres still to reverse; push: somebody in front needs him to back up; askLane: stuck and asking to be let into that lane;
                   // shut: somebody is in the way of moving over; foe: what is in front, see Ob
    uint32_t ticket = 0;
    float knot = 0;  // seconds he has stood in a ring of cars who all wait for each other, below 0: it was his turn a moment ago
    float hark = 0, heard = 0, nigh = 0;  // seconds he still minds a siren, for how long he has heard it by now, and how many metres behind him it is
    int8_t from = 0, aside = 1;  // it comes up behind him, 1, or towards him, -1; and to which side he makes room, 1 right
    float part = 0;  // seconds left to make room for the siren of the player, from standing as well
    int edge = -1;   // the path at whose beginning he stands for that, over the line at a red light
    int lets = -1;  // for whom he has gone back, that one's gen, and how much longer he waits for him to get past
    uint32_t letsG = 0;
    float letsT = 0;
    float cede = 0;  // seconds for which he stays back, so that the one before him gets by
    int whom = -1;   // the driver he lets go at the junction
    int halted = -1;  // the lane at whose stop sign he has stood
    float stood = 0;  // and for how many seconds since
    long at = 0;
    int lights = 0;
    bool shut = false, run = false, limp = false, late = false, vacant = false;
    vec3 fear;  // at: tick of the last move    // ticket: order of entering the junction; run: going through on this yellow; late: the brakes are on
    float cd[3] = {};
    char why = 0;  // why: what the junction in front makes him wait for: l the light, x no room beyond it, w the next light or who stands before it, k one who already waits in the middle, o somebody across his way, c somebody crossing, y right of way (for tests).
                   // held: distance to the car ahead, the junction, anything else (for tests)
  };
  struct Ob {
    vec3 p, f, v;
    float hx, hz;
    int who, next;
  };  // something solid on or near the road, as a box. who: agent index, 1000 + slot in cars, 2000 + pedestrian, 3000 the player on foot
  struct Geo {
    bool line = true, level = true;
    vec3 d;
    std::vector<vec3> t;
    std::vector<float> lim;
    float vmin = 99, pr = 0, early = 0, ease = 1, out = INF;  // out: metres from its start to where it leaves the map, for lanes that lead nowhere else
    int from = -1;
    bool shut = false, halt = false;  // halt: a stop sign at its end
    std::vector<int> over;
    float ends = INF;             // of a town: from here on it runs into the lane beside it
    int into = -1;                // which one that is
    bool tight = false;           // a short piece between two junctions, where a car hardly fits: they are driven as one
    float post = 0;               // of a town: km/h on the sign; 0: a turn over a junction, or no town
    bool minor = false;           // of a town, a path over a junction without lights: somebody there goes before him
    bool spare = false;           // of a town: a second lane to turn left from, which nobody uses
    bool left = false;            // of a town: whoever is on it turns left at the next junction or right behind it
    bool calm = false;            // where nobody speeds: by a school or a park, in the heart of the city
    std::vector<int> up;          // of a town: the paths that lead into it
    bool blind = false;           // of a town: all ways on end in a turn back
    std::vector<int> feed;        // of such a piece: the paths that lead into it
  };  // per lane: straight, flat, its direction, tangents and speed limits at its points, lowest limit, right of way, and for links the lane they leave. shut:
      // nobody drives there: it lies over another road's lane, or is a turn that would only hold others up; ease: how well the traffic gets away at the end of
      // it, 1 as usual; early: how much sooner than at its end one has to stop because a path across the junction cuts the corner; over: lanes of another road
      // that this one crosses at a flat angle without a junction
  struct Clash {
    int o;
    float a0, a1, b0, b1;
    bool merge, big = false;
  };  // where another path across the junction comes too close: stretch of this one, stretch of the other. merge: side by side for a while, not across. big: only for one that swings out
  struct Spot {
    vec3 p;
    float yaw = 0;
    uint32_t id = 0;  // gen of its car: from PARKED on. The same in every game, as a wreck goes to the other players by it
    int8_t kind = -1;
    bool locked = false, medic = false, kept = false, golf = false;  // golf: of the row at a clubhouse, see golf.h
    uint8_t kerb = 0;    // at a kerb, see kerb.h: 1 of a street with shops, 2 before houses
    int8_t clear = -1;   // is that kerb for parking? -1: not asked yet
    uint8_t lot = 0;  // on a parking lot: how full it has to be for this one to be taken, of 255. 0: somebody lives here
    bool home = false, pit = false, in = true;  // home: on a driveway, and lot goes by who is at home. in: whether it stands there now; changes only out of sight
    uint8_t display = 0;  // dealer stock
    uint32_t met = 0;              // the last round in which it was near
    vec3 col;
    int car = -1;
    float gone = -INF;
  };  // a parking space and the car in it; gone: when that car was taken away
  struct FarS {
    vec3 p;
    float v, yaw, pitch, odo;
    uint32_t gen;
    int lights;
    uint8_t kind, r, g, b;
  };
  struct Ask {
    int lane, who;
    float s;
  };
  struct Act {
    int lane;
    float want;
    float a, b;  // from there to there it is in reach: a highway may run on for kilometres
  };
  struct Hit {
    float d = INF, v = 0;
    int who = -1;
  };
  std::vector<Agent> ag;
  std::vector<Geo> geo;
  std::vector<std::vector<Clash>> clash;
  std::vector<std::vector<float>> stops;
  std::vector<Spot> spot;
  std::vector<std::vector<int>> spotBin;
  void townSpots();
  void dealers();
  void kerbSpots();
  std::vector<uint8_t> drove;  // tiles whose driveways are in spot
  uint32_t round = 0;
  float fullAt = -1;  // hour of the last look at who is in
  static int8_t anyCar(Rng &q, int where);
  void bin(int i) { spotBin[((int)floorf(spot[i].p.x / 40) & 63) * 64 + ((int)floorf(spot[i].p.z / 40) & 63)].push_back(i); }
  bool wanted(const Spot &k) const;
  bool occupied(const Spot &k, const Vehicle *const *still = nullptr, int n = VEH_MAX) const;
  vec3 ride{1e9f, 0, 0};  // where what the player owns waits for him: nobody else parks there
  bool driveways(vec3 c);
  void homeCars(int a, int b, std::vector<Spot> &out);
  std::vector<Act> act;
  std::vector<Ask> asks;
  std::vector<int> ord, near_;
  std::vector<int> lo, hi, touched;  // ord: agents by lane and distance; lo..hi: the part of it on each lane
  std::vector<Ob> ob;
  std::vector<int> cell;
  std::vector<std::vector<FarS>> rec;
  std::vector<float> recT;
  long recN = 0;
  std::vector<VehS> extra;
  struct Stray {
    int car;
    uint32_t gen;
    float t;
    bool soon = false;  // left after a chase: gone as soon as nobody sees it
  };
  std::vector<Stray> stray;
  float rushed = -1e9f;  // gTime when the player last moved with his siren on
  int gaveUp = 0;  // drivers who could not steer back onto a lane and got out
  uint32_t slot[VEH_MAX] = {};  // gen of the car this module put in each slot of `cars`, 0 for other people's
  Rng r{313};
  long tick = 0;
  uint32_t tickets = 0;
  vec3 last{1e6f, 0, 0}, mid{1e6f, 0, 0}, spotMid{1e6f, 0, 0};
  vec3 onCross{0, 0, 0};  // somebody on the arm of the player is getting over the road here, see deeds.h; 0 nobody
  vec3 crossTo{0, 0, 0};  // and where to
  float actT = 0, jam = 0, hum = 0, hornAt = 0, clock_ = 0, ease = 1;
  bool ready = false;
  int kerb = 0;  // ease: share of the usual traffic, set by a running job every tick. clock_: the time the drivers live in; behind gTime while the streets are
                 // being filled. kerb: parked cars close enough to want a slot
  float px_[32] = {};
  vec3 pp[32], pd[32];
  int pn = 0;
  std::vector<int> cand;

  void init();
  void step(float dt, vec3 c);
  void drawSignals(MB &b, vec3 eye);
  void kerbs(vec3 c);
  void gather(const Snap &s, const View &v);  // gather fills `extra` for the renderer
  // For the police and the missions: take a car out of traffic for good (it keeps its driver and becomes VM_SIM), or give a VM_SIM car with a driver back to
  // it. The second returns false when it does not stand on a lane.
  void release(int car);
  void harden(vec3 o, vec3 d, float far_);
  void keepFree(Spot &k) {  // something of the game itself stands there
    if (k.car >= 0) slot[k.car] = 0, cars.remove(k.car), k.car = -1;
    k.gone = 1e9f;  // for good
  }
  bool adopt(int car, bool steer = false);
  bool fetch(int car);
  void sweep(vec3 p, float R);  // adopt: takes over a car with its driver, steer: also one that stands askew; fetch: somebody on foot takes what stands about;
                                // sweep: nobody within R of p any more, for places nobody can see
  int count(int *moving = nullptr) const {
    int n = 0, m = 0;
    for (auto &a : ag)
      if (a.on) {
        n++;
        m += a.v > 1;
      }
    if (moving) *moving = m;
    return n;
  }

 private:
  friend struct TrafficTest;
  void reset(vec3 c);
  void survey();
  void limits();
  void coverage(vec3 c);
  void eval(int id, float s, vec3 &p, vec3 &d) const;
  void along(const Agent &a, float ds, vec3 &p, vec3 &d) const;
  void sort();
  void obstacles();
  void refill(vec3 c);
  float density(int lane) const;
  float goes(const Agent &a, int lane) const;
  bool nearing(const Agent &a, int lane, int path, float more, float me, float mine, float his, bool merge) const;
  int kindFor(int lane);
  bool put(int lane, float s, bool open, int haul = 0, int bus = -1);  // haul: a truck of collection day, see hauls(); bus: one of a line
  void drop(Agent &a);
  int pick(const Agent &a, int lane);
  void extend(Agent &a, int from);
  void think(int i);
  void ponder(int i, float dt);
  void move(int i, float dt);
  void parkway(vec3 c, bool fresh);
  void pedal(Agent &a, float dt);
  void axles(Agent &a, vec3 t, float dt);
  void stand(Agent &a);
  float homeOf(const Agent &a) const;
  float kerbRoom(const Agent &a, int lane, float s, float want) const;
  int beside(const Agent &a, float lat, float slack = .5f) const;  // who it is, see Ob, or -1; slack: metres more than his own length
  bool knotted(int i) const;
  bool yields(const Agent &a) const;
  bool leaves(const Agent &a, float lat) const;
  int blocker(const Agent &a, int n) const;
  int bump(const Agent &a) const;  // whom he would run into before he can stop, see Ob, or -1
  bool coming(const Agent &a, int lane, float s, float from, float to, float care = 1) const;
  float space(const Agent &a, int me, float way, int *who = nullptr) const;
  bool against(const Agent &a) const;
  Hit probe(const Agent &a, float lat, float margin);
  float junction(Agent &a, float &hold);
  void gather_(const Agent &a, float reach);
  bool change(int i, int to, float gain);
  void promote(vec3 c);
  bool wake(int i);
  bool set(Spot &k);
  void sync(int i, float dt);
  void crashed(int i, float dt);
  bool rejoin(Agent &a, bool loose = false);
  void getOut(Agent &a, int mood);
  void parked(vec3 c);
  void hear(vec3 c);
  void blow(Agent &a, float loud);
  void record();
  static constexpr float RIG = 20.13f;  // metres from the front axle of a tractor to the end of its trailer
  float rearOf(const Agent &a) const { return a.rig ? RIG : VEH[a.kind].axF + VEH[a.kind].half.x; }
  static vec3 trailer(const Agent &a, vec3 &d) { return d = norm(a.T - a.U), a.U - d * VEH[VK_TRAILER].axR; }  // its middle and heading
  void drag(Agent &a);
  void loosen(Agent &a);
  float noseOf(const Agent &a) const { return VEH[a.kind].half.x - VEH[a.kind].axF; }
  int leaving = 0;  // how many have pulled over before a road that is closed
  friend struct ::Rounds;
  friend struct ::Buses;
  friend struct ::GolfCarts;
  friend struct ::Take;  // linux/play.inc counts who goes in plain sight
  static bool over(vec3 p, vec3 d) {  // a bus there would stand on him: beside it he may wait
    const vec3 e = flat(hero.p - p);
    return fabsf(dot(e, d)) < VEH[VK_BUS].half.x + 1.5f && fabsf(e.x * d.z - e.z * d.x) < VEH[VK_BUS].half.z + .4f;
  }
  static bool seen(vec3 p, float reach = INF);
  static bool shown(const Agent &a, float reach = INF) { return seen(a.p, reach) || (a.rig && seen(a.U, reach)); }
  static uint8_t b8(float x) { return (uint8_t)clampf(x * 255 + .5f, 0, 255); }
};
static Traffic traffic;
