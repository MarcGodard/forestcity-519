#pragma once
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
    int kind = SIDE, nd = -1, ph = 0;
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

  static vec3 side(vec3 d);  // right hand of a heading
  int add(vec3 p);



  int join(int a, int b, int kind, float lo, float hi);



























  // Puts a node on a link at the point nearest q, or returns the end that is close by.
  int split(int i, vec3 q);

























  int nearest(vec3 p, float maxD, int skip = 0) const;













  void tie(int n, float maxD, int kind, int skip);





  std::vector<int> strip(std::vector<vec3> p, int kind, float lo, float hi, bool closed = false);






  // A loop of pavement inside a kerb outline.
  void loop(const Poly &pad, float in, float walk, float y, int id, int kind, const std::function<bool(vec3, vec3)> &skip = nullptr);




















  static bool inside(const Poly &p, float x, float z);







  // Crosswalks: from every corner straight ahead to the nearest corner on the far side of the road.
  void crossings();

















































  int cellOf(vec3 p) const;



  // City packs: follow the pavements, then join their ends at junctions.
  void buildTown();

































































































































































































































































































  void build();






















































































































































  void index();















  template <class F>
  void near(vec3 p, float r, F &&fn) const {
    int a0 = (int)((p.x - r - MAP_X0) / CELL), a1 = (int)((p.x + r - MAP_X0) / CELL), b0 = (int)((p.z - r - MAP_Z0) / CELL),
        b1 = (int)((p.z + r - MAP_Z0) / CELL);
    for (int b = std::max(0, b0); b <= std::min(CZ - 1, b1); b++)
      for (int a = std::max(0, a0); a <= std::min(CX - 1, a1); a++)
        for (int i : cell[b * CX + a]) fn(i);
  }
  // The stretch of pavement nearest to p, -1 when there is none within r. s: how far along it.
  int find(vec3 p, float r, float *s = nullptr) const;














};
// ---- gestures, and the things people carry -----------------------------------
// All of it works from the snapshot: NpcS::hold says what the free hand is busy with, NpcS::phone how far into it, NpcS::kit what comes along.
enum Hold {
  HD_NONE,
  HD_CALL,
  HD_TEXT,
  HD_BOOTH,
  HD_PAPER,
  HD_SMOKE,
  HD_CAMERA,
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
       void refuse(MB &b, int kind);                                                                       // DIVE: rolling out of the way, NpcS::a seconds into it. DANCE: b which dance
enum KitBits { KT_UMBRELLA = 1, KT_DOG = 2, KT_LEFT = 8 };  // no children anywhere, no strollers either: people get run over here. LEFT: the right hand is loaded, so gestures use the left

// Everybody drawn lately, so that a snapshot can name its clothes even after its owner is gone.
struct Wardrobe {
  static const int N = 4096;
  std::vector<Look> l = std::vector<Look>(N), o = std::vector<Look>(N);
  std::vector<int8_t> dressed = std::vector<int8_t>(N, -1);
  std::vector<float> worn = std::vector<float>(N, -100.f);
  int at = 0;
  int put(const Look &k);








  void set(int i, const Look &k);
  const Look &out(int i);




  const Look &operator[](int i) const;
};  // worn: when somebody last had it on, so that a replay finds it
extern  Wardrobe gWardrobe;
#include "rocket_cast.h"
// The street can turn or stop under a stride. Remember where the shoe
// would lie flat, so the heel and ball can still roll over that spot.
// Only for nearby poses. A cut, rewind or new occupant forgets both feet.
struct Footwork {
  struct Shoe {
    vec3 at{}, dir{};
    float pitch = 0, lift = 0;
  } foot[2], from;
  vec3 last{}, offset[2]{}, velocity[2]{};
  float time = 0, swing[2]{}, progress = 0, launch = 0;
  int who = -1, stepping = -1;
  bool slow = false;

  void fit(Skel &k, const NpcS &n, const Look &l, float now);












































































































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
};
extern  std::vector<Shown> gShown;  // a line-up for pictures, see "folk" in linux/play.inc; empty in play

// Somebody a long way off: a coat, four sticks and a hat, a third of the work of drawPerson's coarsest level.
void drawFar(MB &b, const Skel &s, const Look &L);



































vec3 petCoat(int id);



float petSize(int id);




int heldBy(const NpcS &n, const Look &L);  // nobody has a second phone
Skel personSkel(const NpcS &n, const Look &L, const Snap &s);









































































































































































































































































// Feet on kerbs, stairs and slopes: each stands on the ground under it. The ground is taken a little before and behind as well, so a foot rises to the next step before it is there.
void footing(Skel &k, const NpcS &n, const Look &L, bool fine);





















// Where his eyes are: on the player when he is close, on whom he talks to, else about.
void eyesOf(const NpcS &n, const Skel &k, const Snap &s);







void dog(MB &b, const NpcS &n, bool fine);













































void leash(MB &b, vec3 a, vec3 c);











// What n has in his hands. k is his skeleton after personSkel.
void carry(MB &b, const NpcS &n, const Look &L, const Skel &k, const Snap &s, bool fine);

















































































































































































void pigeon(MB &b, const BirdS &q, int i, bool fine);


























































       void lawHit(int i, vec3 at, vec3 dv, float dmg);  // an officer or gangster is struck: see the police module
       void lawShot(int i);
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
    AC_SMOKE,
    AC_PAPER,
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
    int pal = -1, mode = M_WALK, act = AC_NONE, lk = -1, link = -1, next = -1, mate = -1, site = -1, post = -1, car = -1, hold = HD_NONE, kit = 0, by = 0,
        pose = PK_NONE;
    bool ward = false;  // belongs into a hall: there is no pavement for him to go back to
    bool lead = true, jog = false, fan = false, tourist = false, vendor = false, jay = false, puppet = false, mood = false;
    const Lines *lines = nullptr;  // lk: his clothes in gWardrobe. lead: of a pair, the one who picks the way. pal: who sits next to him. by: who floored him.
                                   // mood: gets up angry. lines: what he will say when it sinks in. pose: for a puppet
    float lets = 0;  // seconds he has stood for a car that stands for him
    float lat = 0, t = 0, think = 0, stopT = 20, stun = 0, cool = 0, hp = 1, cheer = 0, clap = 0, phone = 0, talk = 0, gaze = 0, hype = 0, hypeT = 0,
          guts = .5f, stuck = 0, limp = 0, a = 0, b = 0, face = 0, bite = 0, eyeT = 0, dread = 0, downT = 0, lie = 0, fuss = 0, slow = 1, petYaw = 0, petPh = 0,
          petV = 0, gy = 0, yaw0 = 0, turn = 0, sp0 = 0, acc = 0;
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
  Span<Npc> folk();
  Span<const Npc> folk() const;  // passers-by only: the slots behind them mirror the police module's people
  void init();






  // ---- who is about, and how they get around ----
  static vec3 side(vec3 d);
  template <class F>
  static bool solidNear(vec3 p, float r, F &&fn) {
    bool o = false;
    W.near(p.x, p.z, r, [&](int, const Solid &s) { return o = fn(s); });
    return o;
  }
  static float toYaw(vec3 d);
  const WalkNet::Link &at(int i) const;
  static float hourly(float h, float day, float eve, float dead);





  // How busy the pavement is around p, 0..1 of the whole crowd.
  static float bustle(vec3 p);






















































  void leave(Npc &n);






  void part(int i);








  void drop(int i);






  void reset();






  bool seen(vec3 p) const;







  bool crowded(vec3 p, float rad, int skip = -1) const;




  int slot() const;





  // The walks near the player, weighted by how many people use them, and from that how far out he meets people and how far out figures.
  void poll();















































  // A place on the pavement between r0 and r1 metres from the player, busy streets first.
  int somewhere(float r0, float r1, float &s, float &lat, vec3 &p);













  // Puts a new person on the pavement close by. now: at once and anywhere, for a fresh start; otherwise only where the player cannot see it happen.
  int arrive(bool now);













































  void pair(int i, int m, float lat);





  // Room to stand at p? Moves p onto the floor and clear of what is close.
  static bool stand(vec3 &p);








  void shelter(Npc &n);











  // Makes somebody of him: clothes, pace, temper and what he carries, by place and hour.
  void cast(Npc &n);

































































  // ---- places to do something: benches, telephones, food carts, bus stops ----
  // Low walls, fountain rims and steps that people like to sit on. Tells where along a rail there is a face to dangle the legs from and room in front of it.
  void perches(const Rail &q, const Rail *twin);












































  void survey();
















































































  // The regulars of the skate block, who are always there.
  struct Post {
    vec3 p;
    float yaw;
    int act, mode;
    bool fan;
  };
  static const std::vector<Post> &posts();
























  int settle(vec3 p, float yaw, int mode, int act);



















  // Fills the fixed places: vendors at their carts, the skate block's regulars, some of the seats.
  void staff(bool now);

























































































  // ---- walking ----
  int carAt(vec3 p, float pad) const;








  // Is the stretch of road under a crosswalk free of cars that would get there before him?
  bool roadClear(const WalkNet::Link &l, float need) const;






















  bool mayCross(const Npc &n, const WalkNet::Link &l) const;







  // Which way at the next corner: seldom back, gladly over the road when the light allows it. away: the danger he runs from.
  int choose(bool jog, int from, const vec3 *away = nullptr);




























  // Moves n's goal along his link and over to the next one. Returns false while he has to wait at the kerb.
  bool follow(Npc &n, float ahead, bool panic);
































  // Picks a heading towards the goal that is free of walls, things, cars and people, and slows him behind others. Called a few times a second for each person.
  void steer(Npc &n, int i, float speed, bool keep);
































































































  static constexpr float BODY = .40f;  // two of them never come closer than that, middle to middle; only a pair on a bench or in somebody's arms may
  // Keeps people out of each other. Soft at the elbows, so a crowd squeezes past, but nobody goes through a body: two who meet head on slide by to the right.
  void apart(float dt);


























  // ---- voices ----
  static bool up(const Npc &n);  // on his feet and able to react
  static bool upset(const Npc &n);


  // One voice at a time in a huddle, and nothing that was heard a moment ago. loud: he speaks over whatever is being said.
  void speak(Npc &n, const Lines &l, bool loud = false);








































  static void voiced(Npc &n);





  static void aloud(const Npc &n, int clip, float vol);
  void shout(Npc &n, float vol);







  void look(Npc &n, vec3 at, float t);



  // A big combo was banked, or somebody flew over a taxi: whoever saw it goes off.
  void cheer(vec3 at, float amt);
  // A small trick: whoever is close looks up, and one or two like it.
  void admire(vec3 at);







  void applaud(vec3 at, float amt, float R, const Lines &l);











  void gasp(vec3 at, const Lines &l);











  // ---- changes of heart ----
  // Back to the ordinary business of the day.
  void resume(Npc &n);
















































  void startle(Npc &n, vec3 at, float k);



  // Runs from a place for t seconds; the timid duck where they are when it is close.
  void flee(int i, vec3 from, float t);

































  // Something frightening at `at`: everybody within R hears it and most of them run, the nearest first.
  void alarm(vec3 at, float R, const Lines &l, float t);






























  // Curious people come over, keep to their own pavement, and stand around it.
  void gather(vec3 at_, float R, float share, const Lines &l);


































  // How many people within r metres of p can see what goes on there.
  int witness(vec3 p, float r_) const;





  // Somebody saw it, and somebody has a telephone.
  void report(vec3 at, float R, float share);






















  // ---- what just happened ----
  void hear(float dt, bool bailed);

























































































  // A fight breaks out: some leave, some watch, somebody always knows better.
  void brawl(vec3 at, int victim);






















  // A vehicle ran into somebody.
  void struck(const Event &e);












































  // ---- being hit ----
  // A free ragdoll. When all are taken, whoever has been lying still the longest, best out of sight, goes on lying there without one.
  int limp(int i);

































  // Shot: nobody gets up from that as from a stumble. Who is still alive lies there for a good while.
  void shot(int i);




  // A blow at a point, dv is the change of speed it gives, dmg how much of him it takes (1 is all). Light ones stagger, harder ones floor him.
  void hit(int i, vec3 at_, vec3 dv, float dmg);




















































  // Hit, and still standing: some have had enough of this town.
  void provoke(int i, vec3 from);






















  // What the owner has to say depends on what he has just lost.
  static const Lines &robbed(int car);




  // Puts somebody on the ground here who was somewhere else until now: a driver pulled out of his car. from: his pose this instant; car: what he fell out of.
  int eject(vec3 p, float yaw, const Look &k, const Skel *from = nullptr, vec3 v = {0, 0, 0}, int car = -1);





































  // A driver gets out of his car by himself and stands at p. mood 0: he is angry and has a word with the player, 1: he runs for it. Returns his slot or -1.
  int stepOut(vec3 p, float yaw, const Look &k, int mood);




















































  // For the police and the missions: somebody who does only what the caller says. The caller writes p, v, yaw, pose, a and b each tick; walking, falling over
  // and drawing are done here.
  int hire(const Look &k, vec3 p, float yaw);




















  void release(int i);







  // ---- one person, one tick ----
  static float kerbSide(const WalkNet::Link &l);  // which hand the road is on: 1 right, -1 left
  void unseat(Npc &n);





  void sit(Npc &n, const Site &s);








  bool aimedAt(const Npc &n) const;






  // Cars that are about to go through somebody: he throws himself aside at the last moment, or steps back in time.
  void threats(float dt);


































































  // Now and then somebody near the player says something that fits what he is doing.
  void chatter();































































  // Something to stop for: whatever is near on this pavement, or just a moment to himself.
  void pause(int i);





































































































  static bool blocked(vec3 p, float rad);






  // Lying about, then getting up.
  void ragged(Npc &n, int i, float dt);







































































  // The phase that keeps the feet where they are while the body moves on.
  static void stride(Npc &n, float dt);













  void heel(Npc &n, float dt);



















  // Returns true when the player ran into him.
  bool person(int i, float dt, bool bailed);
























































































































































































































































































































































































































































































































































































  // No progress for a while: turn round, or give up on what he was heading for.
  void unstick(Npc &n, int i);




























  // ---- pigeons ----
  static bool openGround(vec3 p);





  vec3 roost(vec3 c);








  // Finds two or three spots with room for a flock: the plaza first, then lawns, piers and quiet stretches of pavement.
  void nest();








































  void flock(float dt);































































































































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
  vec3 spot(const WalkNet::Link &l, float s, float lat) const;
  static float figPhase(int kit, float s, const Look &l);
  int blank() const;




  void lose(int i);





  void newcomer(bool now);







































  // A figure is close enough to be looked at: gives him a body. The two of a pair come together.
  bool promote(int i);


























































  // And back again. Only somebody who is simply walking along.
  bool demote(int i);



































  void figures(float dt);




















































































  // All bodies are taken and one more is needed: somebody strolling at the edge gives his up.
  bool makeRoom();












  int tally();




  void fill();








  void populate(float dt);






























  // One tick of everybody. Returns the slot of someone the player ran into, or -1.
  int step(float dt, vec3 sp, vec3 sv, bool bailed);

























  void write(Snap &s) const;

























































































  // Everybody in view, from a snapshot. The nearest get every detail; how near counts by their size on the screen.
  void draw(MB &b, const Snap &s, const View &v);


























































































};
extern  Life life;
// ---- traffic -----------------------------------------------------------------
// Everybody who drives in the neighbourhood is an Agent that follows the lanes of gMap. The ones close to the player also hold a slot in `cars`, on rails, so
// that they can be hit, stolen and heard; the rest exist only here and are handed to the vehicle renderer as extra VehS, so a car looks the same on both sides
// of that border and the streets stay full as far as one can see. Parked cars work the same way: every legal space has its car for good, and only the nearest
// ones are real. The code is in 73_traffic.inc.
struct Take;
struct Rounds;
struct Buses;
struct Traffic {
  static const int AG = 560, KEEP = 14, FAR_N = 30 * 29;  // agents; slots of `cars` left to others; far records kept, 30 a second for as long as a replay can reach back
  // How many of its own the traffic makes real, and how many of those may stand parked. The rest of the pool is for wrecks: without room the living are only drawn, and shots and people go through them.
  static const int ROOM = 98, STAND = 54, DRIVE = 58;
  static constexpr float SIGHT = 300, GONE = 330, INF = 1e9f;
  static const uint32_t PARKED = 0x40000000, HOMES = 0x20000000;               // agents appear in the open no nearer than SIGHT; from PARKED on it is the gen of a parked car, from PARKED + HOMES on of one at a house
  enum Stage : uint8_t { T_DRIVE, T_HIT, T_BACK, T_YARD };         // on the lane; knocked off it, physics has the car; steering back to it; a bus on a plaza or campus, where there are no lanes, see buses.h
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
    bool locked = false, medic = false, kept = false;
    uint8_t kerb = 0;    // at a kerb, see kerb.h: 1 of a street with shops, 2 before houses
    int8_t clear = -1;   // is that kerb for parking? -1: not asked yet
    uint8_t lot = 0;  // on a parking lot: how full it has to be for this one to be taken, of 255. 0: somebody lives here
    bool home = false, pit = false, in = true;  // home: on a driveway, and lot goes by who is at home. in: whether it stands there now; changes only out of sight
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
  void kerbSpots();
  std::vector<uint8_t> drove;  // tiles whose driveways are in spot
  uint32_t round = 0;
  float fullAt = -1;  // hour of the last look at who is in
  static int8_t anyCar(Rng &q, int where);
  void bin(int i);
  bool wanted(const Spot &k) const;
  bool occupied(const Spot &k) const;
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
  void keepFree(Spot &k);



  bool adopt(int car, bool steer = false);
  bool fetch(int car);
  void sweep(vec3 p, float R);  // adopt: takes over a car with its driver, steer: also one that stands askew; fetch: somebody on foot takes what stands about;
                                // sweep: nobody within R of p any more, for places nobody can see
  int count(int *moving = nullptr) const;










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
  float rearOf(const Agent &a) const;
  static vec3 trailer(const Agent &a, vec3 &d);  // its middle and heading
  void drag(Agent &a);
  void loosen(Agent &a);
  float noseOf(const Agent &a) const;
  int leaving = 0;  // how many have pulled over before a road that is closed
  friend struct ::Rounds;
  friend struct ::Buses;
  friend struct ::Take;  // linux/play.inc counts who goes in plain sight
  static bool over(vec3 p, vec3 d);



  static bool seen(vec3 p, float reach = INF);
  static bool shown(const Agent &a, float reach = INF);
  static uint8_t b8(float x);
};
extern  Traffic traffic;
