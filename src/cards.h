// ============================================================================
//  11h. FORTY CARDS OF LONDON
//     Red gum tins with a card in each, left at the places the cards show.
//     Eight sets of five: the note in one tin is the riddle to the next, and
//     the lid of the first one gives the riddle that begins every set. No
//     marker anywhere. The man who puts them out is made up, and so are his
//     cards. Album: things_page.h. Reward of a full set: gear.h.
// ============================================================================
struct Cards {
  enum When : uint8_t { ALWAYS, NIGHT, SNOW };
  static constexpr int N = 40, SET = 5, SETS = N / SET;
  struct Card {
    const char *name;
    float x, z;  // 0, 0: under the low bridge on Talbot Street
    When when;
    const char *hint, *back, *art;
    bool street = false;  // on the pavement nearest to there  // hint: how to find it, in the tin before it. art: see picture()
  };
  struct Set {
    const char *name;
    int gear;
    unsigned col;
  };
  static const Set &set(int i) {
    static const Set S[SETS] = {{"LOUD", Gear::RADIO, 0xd8622c},      {"DOWNTOWN", Gear::PASS, 0x2f7d6b},      {"WHERE THE RIVERS MEET", Gear::WINGS, 0x2f6fa8}, {"GUM AND IRON", Gear::WATCH, 0x9a3038},
                                {"MADE OF TREES", Gear::STICK, 0x7a5a2c}, {"AFTER DARK", Gear::SHINE, 0x4a4486}, {"HIGH UP", Gear::LENS, 0x5a8f3a},             {"SNOW DAYS", Gear::FLASK, 0x6a93b0}};
    return S[i];
  }
  static const Card &card(int i) {
    static const Card C[N] = {
        // ---- LOUD ----
        {"The Bandshell", 13, -591, ALWAYS, "A half of an eggshell in the big park downtown, and in summer it sings.", "Free concerts, and mosquitoes that know all the words.",
         "D;d e8e2d0 50 46 26;d 8a6a48 50 46 18;b 6a8f4a 0 50 100 18;b b8b0a0 20 46 60 8;b 2a2a30 40 34 3 12;d c89878 41 32 3;b a83030 56 34 4 12;d c89878 58 31 3"},
        {"Posters on Posters", 261, 172, ALWAYS, "York and Clarence. Bands outside in forty layers of paper, and trains keeping time behind.", "If you pulled off every poster, the wall would fall down.",
         "E;b 3a4a3a 14 20 72 36;p 2c3430 10 20 90 20 78 8 22 8;b e8d890 20 30 12 18;b d86a4a 30 28 12 16;b 6aa0c0 40 32 12 18;b e8e4da 50 28 10 15;b c050a0 58 33 12 16;b 1c1c20 74 30 9 26;b 4a4a50 0 56 100 12"},
        {"The Band", 3719.4f, 477, ALWAYS, "A singer, a guitar and an owl on the drums. They never miss a rehearsal: they have roots. Hamilton Road, a good way out.", "The quietest group in town. The neighbours have never once called.",
         "D;b 6a8f4a 0 50 100 18;b 8a5c34 18 22 13 32;d a8764a 24 19 7;l c8a060 12 34 24 30 3;b 7a4e2c 44 24 13 30;d a8764a 50 21 7;l e0b060 38 44 64 32 3;d e0b060 44 42 6;d 7a4e2c 78 36 10;d a8764a 74 32 4;d a8764a 82 32 4;d 1c1c20 74 32 1.6;d 1c1c20 82 32 1.6;b c04030 66 46 24 9"},
        {"Fifteen Minutes", 3664, 7160, ALWAYS, "South past the big highway, where bicycles go round and round. A wall there remembers fifteen minutes of a very loud night.", "The letters are gone. The wall kept its tan lines.",
         "D;b c9c4b4 6 18 88 36;l a29f97 16 30 84 30 4;l a29f97 24 38 76 38 3;b 5a5e64 6 14 88 5;b 7a7c80 0 54 100 14;b 3a3c42 46 42 10 12"},
        {"Dancing by the River", -3703, 1943, ALWAYS, "They danced here under the stars from 1935 on. Now there is a lawn, a sign and the river, all of them humming.", "One, two, three, one, two, three, watch the goose, two, three.",
         "N;b 24402c 0 48 100 20;d f4e8b0 78 14 6;l ffd870 6 20 50 28 1;l ffd870 50 28 94 20 1;d ffe8a0 20 23 2;d ffe8a0 35 26 2;d ffe8a0 50 28 2;d ffe8a0 65 26 2;d ffe8a0 80 23 2;b c04858 42 36 6 16;b 20202a 50 34 6 18;d d8a888 45 33 3;d d8a888 53 31 3"},
        // ---- DOWNTOWN ----
        {"The Periscope", 200.5f, 71.8f, ALWAYS, "The only submarine on King Street is parked under a shop. It still keeps a lookout.", "Up there it sees rain ten minutes before you do.",
         "D;b a85a3c 18 28 64 30;b 3a5048 18 44 64 14;b e8d8a8 24 46 20 10;b e8d8a8 56 46 20 10;b 5a6064 48 6 4 22;b 5a6064 48 6 11 5;d 8fd0f0 59 8.5 2;b 6a6a70 0 58 100 10"},
        {"Forty Games and an Eye", 162, -198, ALWAYS, "On Dundas a wall watches you with one eye, from on top of a pyramid. It wants a quarter.", "Your initials are still in there somewhere. Third place.",
         "E;b 8c806c 0 10 100 46;p b8975a 50 16 78 52 22 52;d e8dcc0 50 36 7;d 3c4a52 50 36 3.6;b 4c4238 30 54 40 3;b 5a5a60 0 57 100 11"},
        {"Good Evening", -115, -265, ALWAYS, "Richmond Street has a theatre with a ghost in the cheap seats. Wait where the queue would be.", "The ghost has a season ticket. He has never complained about the view.",
         "N;b 8a6a50 16 12 68 44;b c8a070 24 34 52 6;d ffe090 28 37 1.6;d ffe090 38 37 1.6;d ffe090 48 37 1.6;d ffe090 58 37 1.6;d ffe090 68 37 1.6;b 3a2820 40 42 20 14;b ffd890 42 44 7 12;b ffd890 51 44 7 12;d d8e8f0 64 22 4;b d8e8f0 60 22 8 7;b 44444c 0 56 100 12", true},
        {"A Tree for All Weathers", 522.2f, -200, ALWAYS, "In a street of real trees, three never drop a leaf: red, green and yellow. Somebody waits under the green one.", "Water it as often as you like. It rusts, but it is polite about it.",
         "D;b 8a8a90 0 54 100 14;l 4a5058 24 56 24 34 2;d d84838 24 24 11;l 4a5058 50 56 50 30 2;d 3aa050 50 20 13;l 4a5058 78 56 78 34 2;d e8c030 78 24 11"},
        {"The Can Opener", 0, 0, ALWAYS, "It has eaten more roofs than any winter. It says 3.3 metres and it means it.", "The bridge: undefeated.",
         "D;b 8f897c 0 14 16 44;b 8f897c 84 14 16 44;b 3a2a26 0 12 100 14;p e8c030 40 14 60 14 60 24 40 24;l 20202a 44 19 56 19 2;b 5a5a60 0 56 100 12;b e8e4da 26 34 42 20;p d8d4c8 26 34 46 26 68 34;b c04030 68 40 10 14;d 1c1c20 36 56 4;d 1c1c20 70 56 4"},
        // ---- WHERE THE RIVERS MEET ----
        {"The Forks", -620, 312, ALWAYS, "Two branches of one river shake hands here, and a thing that spits stands over it.", "North branch, south branch. They have been arguing about the name since.",
         "D;p 4a86a8 0 30 46 44 54 44 40 68 0 68;p 5a96b4 100 28 54 44 46 44 60 68 100 68;p 6a8f4a 30 28 70 28 54 44 46 44;l e8f4fc 50 44 34 20 1.5;l e8f4fc 50 44 50 14 1.5;l e8f4fc 50 44 66 20 1.5"},
        {"Horn Number Seven", -396, 109.3f, ALWAYS, "He stands by the museum, all aluminium, and people keep walking off with his nose.", "The rest of him weighs too much.",
         "D;b 6a8f4a 0 50 100 18;b 7a7e84 24 26 44 18;d 7a7e84 28 34 10;d 6a6e74 70 34 9;p c8ccd0 76 32 90 20 80 36;b 6a6e74 28 42 6 14;b 6a6e74 40 42 6 14;b 6a6e74 56 42 6 14;d 1c1c20 72 31 1.4"},
        {"Home Plate", -766, -3.6f, ALWAYS, "The oldest ground of its kind still in use, across the water from the horn. Stand where the ball does not want to be.", "Since 1877. The river has been over second base more often than some players.",
         "D;b 5a9a48 0 34 100 34;p b06a48 50 66 14 48 50 34 86 48;p 5a9a48 50 60 28 48 50 40 72 48;p f4f2ea 46 58 54 58 54 62 50 65 46 62;d f4f2ea 50 48 2;b 1d4033 36 16 28 12;b e8c860 40 19 20 2"},
        {"Blackfriars", -614, -597, ALWAYS, "An iron bow with no arrow. Horses knew it first. Up the north branch, where a street goes over in one jump.", "They took it apart, washed it and put it back. Nothing was left over.",
         "D;b 5a96b4 0 46 100 22;b c8c0b0 0 36 10 20;b c8c0b0 90 36 10 20;l 3a5a78 8 38 26 20 3;l 3a5a78 26 20 50 14 3;l 3a5a78 50 14 74 20 3;l 3a5a78 74 20 92 38 3;l 3a5a78 8 38 92 38 3;l 3a5a78 26 20 26 38 1.5;l 3a5a78 42 16 42 38 1.5;l 3a5a78 58 16 58 38 1.5;l 3a5a78 74 20 74 38 1.5", true},
        {"The Old House on the Bank", -468, -139, ALWAYS, "The oldest house in town looks down on the river and pretends not to see downtown behind it.", "Four generations of one family, and every one of them kept the umbrella stand.",
         "D;b 6a8f4a 0 50 100 18;b f0ece0 24 26 52 26;p 6a6058 20 26 80 26 68 14 32 14;b 38463c 30 32 6 9;b 38463c 42 32 6 9;b 38463c 64 32 6 9;b 5a3a2c 53 36 7 16;b f0ece0 18 40 64 2;d 4a7a3a 12 44 10;d 4a7a3a 88 44 10"},
        // ---- GUM AND IRON ----
        {"A Card in Every Pack", 1462, -649, ALWAYS, "Up under a roof on Adelaide the paint still chews gum. That is where I learned to wrap.", "I ran the wrapping machine. This one is short of forty cards. That was me.",
         "E;b a05840 10 14 80 42;l d8b088 16 21 84 21 4;b 38302c 18 30 10 10;b 38302c 34 30 10 10;b 38302c 56 30 10 10;b 38302c 72 30 10 10;p e87a90 40 46 62 46 62 56 40 56;b f4f2ea 45 46 12 10;b 5a5a60 0 56 100 12", true},
        {"Four Bolts", 3235, -1300, ALWAYS, "White as sugar, long as a street, and somebody has unscrewed its name tag. Follow the smell of nothing at all, east on Dundas.", "The plaque is missing. The crumbs were never found either.",
         "D;b f0ede4 6 16 88 40;b 8a949a 12 22 8 10;b 8a949a 26 22 8 10;b 8a949a 40 22 8 10;b 8a949a 54 22 8 10;b 8a949a 68 22 8 10;b d8d0c0 40 38 20 13;d 4a4a50 42 40 1.2;d 4a4a50 58 40 1.2;d 4a4a50 42 49 1.2;d 4a4a50 58 49 1.2;b 6a6a70 0 56 100 12"},
        {"Monday Smells of Toast", 2990, -1130, ALWAYS, "Around the corner from the bolts they toasted a good part of the country's breakfasts, and the wind along with them.", "Part of a complete street.",
         "E;b 9a4a38 10 22 60 34;b 8a4030 74 6 9 50;b e8c890 20 30 12 10;b e8c890 40 30 12 10;p e8a030 82 2 98 0 96 8 86 10;d e8a030 92 6 4;b 5a5a60 0 56 100 12", true},
        {"Engine 86", 2338, -903, ALWAYS, "Behind a small fence at the fairgrounds an old lady holds her breath. She has not missed a train since 1910, because she was one.", "Ring the bell. Nobody will arrive, but it feels right.",
         "D;b 6a8f4a 0 54 100 14;b 1c1c20 26 28 50 14;d 1c1c20 26 35 8;b 1c1c20 70 18 18 26;b 1c1c20 32 14 7 14;d b89040 52 25 4;d 3a3a40 34 50 7;d 3a3a40 52 50 7;d 3a3a40 70 50 7;l b0b4b8 34 50 70 50 1.5;d f4e8b0 20 32 2.5", true},
        {"Flour", -3768, -7728, ALWAYS, "North of town the creek still goes to work every morning. It grinds.", "Older than the country and it still gets up before you.",
         "D;b 5a96b4 0 54 100 14;b e8e2d4 26 22 46 34;p 7a4a3a 22 22 76 22 60 8 38 8;b 5a6a70 34 28 7 8;b 5a6a70 54 28 7 8;b 8a5c34 44 42 9 14;d 6a4a30 18 46 13;d 5a96b4 18 46 9;l 6a4a30 6 46 30 46 2;l 6a4a30 18 34 18 58 2"},
        // ---- MADE OF TREES ----
        {"The Thinker", 2204, 298.8f, ALWAYS, "Hamilton Road. Flat cap, bushy tail, and an adding machine. He has been at the same sum for years.", "The answer is forty. Then he starts again.",
         "D;b 6a8f4a 0 52 100 16;b 6a4a2c 36 44 28 14;d 9a6a3c 50 34 12;d a8764a 52 20 8;d 9a6a3c 34 26 9;d 9a6a3c 32 38 8;d 1c1c20 55 18 1.4;b 553824 44 11 17 4;b d8d0b8 60 40 12 8;b 3a3a40 60 36 12 5;p a8764a 45 12 47 7 50 12"},
        {"The Foreman", 2576, 355.5f, ALWAYS, "Same road, further from town. Teeth, a flat tail, and a tile that has to fit.", "Measured twice. It is still the same tile.",
         "D;b 6a8f4a 0 52 100 16;d 8a5c34 48 38 14;d 9a6a3c 50 22 9;p 6a4a2c 60 46 84 52 82 58 58 54;b f4f2ea 49 27 5 5;d 1c1c20 47 20 1.4;d 1c1c20 54 20 1.4;b e8c030 41 12 18 5", true},
        {"Never Photographed Well", 2801, 343, ALWAYS, "You will not need a blurry picture. He stands quite still on Hamilton Road, one arm in the air, and plays a saw like a guitar.", "Size of the shoes: yes.",
         "E;b 3a5a34 0 48 100 20;b 5a4028 38 22 24 32;d 6a4a2c 50 16 9;b 5a4028 30 26 8 20;b 5a4028 62 26 8 20;l c8a060 36 44 68 28 3;d c8a060 38 43 6;d 1c1c20 47 15 1.3;d 1c1c20 53 15 1.3"},
        {"After You", 3326.4f, 412.5f, ALWAYS, "The best dressed bear on Hamilton Road wears a tail coat and a hat. He insists that you go first.", "After you. No, after you.",
         "D;b 6a8f4a 0 52 100 16;d 5a3a24 50 38 15;d 6a4a2c 50 20 10;d 6a4a2c 42 12 3.5;d 6a4a2c 58 12 3.5;d a8764a 50 23 4;b 20202a 42 5 16 6;b 20202a 38 10 24 2;l 5a3a24 62 34 76 42 5;d 1c1c20 46 18 1.2;d 1c1c20 54 18 1.2"},
        {"Bamboo Not Included", 172.6f, 500, ALWAYS, "Two of them, brown and black, arms round each other, south of the tracks near downtown. Ontario wood inside.", "One is adopted. They both know which, and nobody minds.",
         "D;b 6a8f4a 0 52 100 16;d b07a42 34 40 11;d b07a42 34 24 8;d 1c1c20 28 17 3;d 1c1c20 40 17 3;d 1c1c20 31 24 2;d 1c1c20 37 24 2;d b07a42 66 42 10;d b07a42 66 28 7;d 1c1c20 61 22 2.6;d 1c1c20 71 22 2.6;d 1c1c20 63 28 1.8;d 1c1c20 69 28 1.8;l 4a8a3a 48 54 50 16 2"},
        // ---- AFTER DARK ----
        {"The Lights of Dundas East", 1770, -697, NIGHT, "After dark, go east on Dundas until the pavement glows. No ticket needed to stand in the light.", "Tonight: a story you have seen, told by people you know.",
         "N;b 5a4a40 20 10 60 46;b f4e8b0 28 28 44 12;l c03030 32 34 68 34 3;b c8b080 46 4 8 24;d ffe090 26 42 1.6;d ffe090 38 42 1.6;d ffe090 50 42 1.6;d ffe090 62 42 1.6;d ffe090 74 42 1.6;b 2a2020 42 44 16 12;b 3a3a44 0 56 100 12", true},
        {"First Light", -2082, -2444, NIGHT, "On the hill of the university there is a round roof that only opens for the dark. Come when it does.", "The light in that telescope left home before the city was here.",
         "N;b 24302a 0 50 100 18;b d8d4c8 32 32 36 22;d c8ccd0 50 32 18;b d8d4c8 32 32 36 22;p 10131c 46 14 54 14 54 32 46 32;l b0b4b8 48 30 62 12 3;d f4f4ff 16 12 1;d f4f4ff 28 22 1;d f4f4ff 78 10 1.4;d f4f4ff 88 24 1;b 3a2c24 46 42 8 12"},
        {"Two Screens", 11779, 5341, NIGHT, "Far out on Wilton Grove a horse of light has been running since your parents dated. Be there after dusk.", "Tune your radio. The good part starts when the windows fog up.",
         "N;b 1c2420 0 50 100 18;b e8ecf0 30 14 56 28;b 5a6a80 34 18 48 20;d e8d8a8 66 26 5;b 2a2a30 32 42 3 12;b 2a2a30 80 42 3 12;b 8a2c2c 10 54 18 7;b 34507a 38 54 18 7;b c8ccd0 66 54 18 7"},
        {"Somebody Brought Logs", -5268, 3996, NIGHT, "Out west the ground was dug away for gravel and the hole kept the parties. Look for a ring of black stones, at night.", "Nobody was there. Nobody saw anything. Great night.",
         "N;p 3a3428 0 30 30 44 0 68;p 3a3428 100 26 70 44 100 68;b 2c281e 0 48 100 20;p f07020 42 52 50 28 58 52;p ffc040 45 52 50 36 55 52;l 6a4a2c 36 54 64 50 4;l 6a4a2c 36 50 64 54 4;d 5a5a5a 32 56 3;d 5a5a5a 68 56 3;b 16141a 18 38 6 16;d 16141a 21 35 3;b 16141a 78 38 6 16;d 16141a 81 35 3"},
        {"Checkers", 6158.5f, -3720.5f, NIGHT, "East, by the big plant with eight wheels on everything, stands a chessboard on six legs. Planes can read it. You come at night.", "White has been about to move ever since they painted it.",
         "N;l 8a8e94 30 32 26 62 2;l 8a8e94 44 32 42 62 2;l 8a8e94 56 32 58 62 2;l 8a8e94 70 32 74 62 2;b e8e4da 26 14 48 20;b c03030 26 14 12 7;b c03030 50 14 12 7;b c03030 38 21 12 7;b c03030 62 21 12 7;b c03030 26 28 12 6;b c03030 50 28 12 6;d ff4030 50 9 2;b 22282a 0 60 100 8"},
        // ---- HIGH UP ----
        {"Trains Below Your Shoes", 404, 820, ALWAYS, "South of downtown there is a balcony with no house, for looking at a railway bridge.", "Count the wagons. Everybody loses count at sixty.",
         "D;b 5a96b4 0 54 100 14;p 6a8f4a 0 30 22 40 22 68 0 68;l 4a3a2e 14 34 100 34 4;l 4a3a2e 40 36 40 60 3;l 4a3a2e 70 36 70 60 3;b 7a2420 34 24 18 8;b 3a5a48 54 24 16 8;b a06a2c 72 24 16 8;l e8e4da 2 26 18 34 1.5"},
        {"Where the River Used to Go", -2097, 1629, ALWAYS, "The river left this bend behind long ago. A lookout is still waiting for it to come back.", "Three ponds in a horseshoe. For luck, hang it the other way up.",
         "D;b 6a8f4a 0 26 100 42;d 5a96b4 50 46 22;d 6a8f4a 50 42 13;b 6a8f4a 36 22 28 22;d 4a7a3a 14 34 9;d 4a7a3a 86 34 9;d 3a6a30 50 38 6;d 4a7a3a 8 50 7;d 4a7a3a 94 52 7"},
        {"All That Water", 5499, -6400, ALWAYS, "Northeast, a wall holds back a lake so that downtown can keep its shoes dry. Walk along the top.", "The spring of 1937 was a very wet one. This wall is what they learned from it.",
         "D;b 4a86a8 0 24 100 14;b b8b4a8 0 34 100 22;b 9a968a 14 38 8 18;b 9a968a 32 38 8 18;b 9a968a 50 38 8 18;b 9a968a 68 38 8 18;b 9a968a 86 38 8 18;b 5a96b4 0 56 100 12;l e8f4fc 27 38 27 58 3;l e8f4fc 63 38 63 58 3"},
        {"The Alps, Nearly", -7520, 4670, ALWAYS, "Out in Byron people pay to go up and come straight down again. Stand where they all turn round.", "Summit reached without oxygen. Snacks were consumed.",
         "S;p e8f0f6 0 60 46 14 100 60;b e8f0f6 0 58 100 10;l 5a6064 20 54 46 16 1.2;b c04030 28 38 5 4;b c04030 38 25 5 4;p 3a5a34 70 52 76 34 82 52;p 3a5a34 82 58 89 38 96 58;l d84838 50 24 60 40 1.5;d 20202a 60 39 2"},
        {"The Tower on the Hill", -1917, -2765, ALWAYS, "Every student in town has walked up to this tower late for something. You are not late. Go anyway.", "Knowledge is up here. The coffee is down there.",
         "D;p 6a8f4a 0 60 30 48 70 48 100 60 100 68 0 68;b b8b2a2 18 32 64 18;b c8c2b2 40 8 20 42;b a8a292 38 6 24 4;b a8a292 38 3 4 4;b a8a292 58 3 4 4;b 3a4048 47 14 6 10;b 3a4048 24 36 5 8;b 3a4048 33 36 4 8;b 3a4048 64 36 4 8;b 3a4048 72 36 5 8;b 4a3428 46 40 8 10"},
        // ---- SNOW DAYS ----
        {"Holy Roller", 29.5f, -752.2f, SNOW, "He came ashore, crossed half of Europe and parked in our park. I leave this one only when he wears white.", "Thirty tons, and he still lets the squirrels go first.",
         "S;b e8f0f6 0 52 100 16;b 5a6a3c 24 34 52 14;p 5a6a3c 36 34 42 22 62 22 66 34;l 4a5a30 38 27 12 25 3;b 2c2c28 22 46 56 9;d 4a4a44 30 51 3.5;d 4a4a44 42 51 3.5;d 4a4a44 54 51 3.5;d 4a4a44 66 51 3.5;p f4f8fc 40 22 44 18 60 18 64 22"},
        {"Round and Round", -123.5f, 145, SNOW, "Behind the market everybody goes in the same direction and nobody arrives. When there is snow.", "Beginners in the middle. Hot chocolate at the edge. Bruises everywhere.",
         "S;b 9a5a40 0 14 100 24;b e8d890 10 20 14 12;b e8d890 34 20 14 12;b e8d890 58 20 14 12;p c8e0ec 10 40 90 40 100 66 0 66;b c04858 34 34 5 14;d d8a888 36 31 3;b 34507a 58 38 5 14;d d8a888 60 35 3;l f4f8fc 26 54 50 58 1;l f4f8fc 52 60 74 56 1"},
        {"Slippery When Wet", -5452, 2871, SNOW, "He broke out of the park by the river and swam all the way to Ohio. He is back, and better in snow than you.", "They brought him home. He said the traffic on the lake was terrible.",
         "S;b e8f0f6 0 52 100 16;d 4a5660 44 42 15;p 4a5660 48 44 54 14 66 16 60 46;d 4a5660 61 16 7;p 4a5660 30 48 12 40 16 54;p 4a5660 52 52 66 60 48 58;d 1c1c20 63 14 1.4;d d84838 72 7 5;l e8e4da 68 7 76 7 1.2"},
        {"Boards Over Nothing", -6058, 1155, SNOW, "West, a path of planks goes out over a floor that is not there. In snow it creaks like an old joke.", "Do not feed the plants. Some of them feed themselves.",
         "S;b dce8f0 0 40 100 28;p 8a6a48 40 68 60 68 53 36 47 36;l e8f0f6 42 62 58 62 1;l e8f0f6 44 54 56 54 1;l e8f0f6 45 47 55 47 1;p 2f4a34 14 44 19 14 24 44;p 2f4a34 28 42 32 20 36 42;p 2f4a34 70 44 76 12 82 44;p 2f4a34 86 42 90 22 94 42;d 9ab0c0 24 56 6"},
        {"Six Letters", -474, 201.5f, SNOW, "Six letters stand by the river and spell the place out for people who forgot. Read them in the snow.", "You are here. So am I, or I was this morning.",
         "S;b e8f0f6 0 50 100 18;l c04030 7 32 7 50 3.6;l c04030 5.4 48.4 15 48.4 3.6;d c04030 25 41 8;d e8f0f6 25 41 4.4;l c04030 37 50 37 32 3.6;l c04030 37 33 46 49 3.6;l c04030 46 50 46 32 3.6;p c04030 51 32 56 32 61 36 61 46 56 50 51 50;p e8f0f6 54.6 36 56 36 57.6 38 57.6 44 56 46 54.6 46;d c04030 72 41 8;d e8f0f6 72 41 4.4;l c04030 84 50 84 32 3.6;l c04030 84 33 93 49 3.6;l c04030 93 50 93 32 3.6;b 5a96b4 0 62 100 6"}};
    return C[i];
  }
  static bool here() { return Parts::cards && gTown.on && gTown.file == "london-on"; }
  uint64_t have = 0;  // in the save
  bool bright = false;  // the page has something new to show: last
  int last = 0;
  vec3 at[N];
  char ready[N] = {};  // 1 the place is known, 2 there is none
  bool glint = false;  // he has been told what glints there

  bool has(int i) const { return have >> i & 1; }
  int count() const {
    int n = 0;
    for (int i = 0; i < N; i++) n += has(i);
    return n;
  }
  bool whole() const { return here() && count() == N && places.tapes == TAPE_N; }  // and every lost tape: beam.h is his for good
  bool full(int s) const { return (have >> (s * SET) & 31) == 31; }
  bool told(int i) const { return have && (i % SET == 0 || has(i - 1) || has(i)); }  // has read the riddle of it
  static bool out(const Card &c) { return c.when == ALWAYS || (c.when == NIGHT ? gEnv.hour >= 20.5f || gEnv.hour < 5.5f : Snow::lies()); }
  static vec2 place(const Card &c) {
    if (c.x || c.z) return {c.x, c.z};
    for (auto &r : gTown.rail)
      if (r.low()) return {r.mid().x + 6, r.mid().z + 6};
    return {1e6f, 0};
  }
  void seat(int i) {
    vec2 q = place(card(i));
    if (card(i).street) {
      const vec3 w = pavement({q.x, 0, q.y});
      q = {w.x, w.z};
    }
    const float y = gTown.lift(q.x, q.y);
    const vec3 p = Player::freeNear({q.x, y + .3f, q.y}, y + 1.2f);
    ready[i] = 2;
    if (!Player::roomAt(p) || fabsf(p.y - y) > 3) return;
    vec3 d = flat(vec3{q.x, 0, q.y} - p), n;
    vec3 t = p + (len(d) > .3f ? norm(d) * .35f : vec3{0, 0, 0});  // close to what it belongs to
    W.collide(t, .12f, .05f, .3f, n);
    t.y = W.ground(t.x, t.z, p.y + .3f).y;
    if (fabsf(t.y - p.y) > .4f) t = p;
    at[i] = t, ready[i] = 1;
  }
  void reset(uint64_t h) { have = h & ((1ull << N) - 1), glint = have, bright = false; }
  void take(int i) {
    stamps.earn(Stamps::CARD);
    have |= 1ull << i;
    bright = true, last = i;
    const Card &c = card(i);
    const int s = i / SET;
    snd.play(SX_CATCH, .6f, 0, 1.5f);
    gDash.say(fmt("CARD %d: ", i + 1) + upper(c.name), fmt("%d of %d", count(), N), set(s).col | 0x303030, 3.5f);
    if (count() == 1) {
      gDash.talk("NOTE IN THE TIN", "Forty cards of this town, a tin for each. If you can find your way without being told, you may keep them.");
      gDash.talk("NOTE IN THE TIN", "The lid tells you where all eight sets begin. Look under GEAR, CARDS.");
    } else if (!full(s) && i % SET < SET - 1 && !has(i + 1))
      gDash.talk("NOTE IN THE TIN", card(i + 1).hint, 9);
    if (full(s)) {
      const int g = set(s).gear;
      gDash.say(std::string("SET COMPLETE: ") + set(s).name, Gear::kind(g).does, 0x7af08a, 5);
      shopping.handed(g);
      snd.play(SX_CASH, .6f);
    }
    if (count() == N) {
      places.pay(4000);
      gDash.say("ALL FORTY", "+$4,000. And one more card, at the end of the album.", 0xffc020, 8);
      gDash.talk("NOTE IN THE LAST TIN", "Well. You looked. Hardly anybody looks. The last card is the only one I had to make by hand.", 9);
    }
  }
  void step() {
    if (!here()) return;
    static int n = 0;
    n++;
    for (int i = n % 8; i < N; i += 8) {
      if (has(i) || ready[i] == 1) continue;
      const vec2 q = place(card(i));
      const float d = len(q - vec2{hero.p.x, hero.p.z});
      if (d > 90) ready[i] = 0;
      else if (d < 60 && !ready[i] && Driver::loaded({q.x, 0, q.y})) seat(i);
    }
    if (hero.dead || hero.busted || hero.mode != PM_FOOT || missions.talking()) return;
    for (int i = 0; i < N; i++) {
      if (has(i) || ready[i] != 1 || fabsf(at[i].x - hero.p.x) > 16 || !out(card(i))) continue;
      const float d = len(flat(at[i] - hero.p));
      if (!glint && d < 14 && gDash.tipT <= 0) glint = true, gDash.hint("Something red glints over there, low down", 6);
      if (d > 1.5f || fabsf(at[i].y - hero.p.y) > 1.6f || gDash.owned()) continue;
      gDash.own("E: open the tin");
      if (gKeys.act) gKeys.act = false, take(i);
      return;
    }
  }
  void draw(MB &m, const View &v, float t) const {
    if (!here()) return;
    for (int i = 0; i < N; i++) {
      if (has(i) || ready[i] != 1 || !out(card(i))) continue;
      const float d = len(at[i] - v.eye);
      if (d > 60) continue;
      const mat4 was = m.X;
      m.X = mAt(at[i], i * 1.7f);
      m.st = S(0xa8221e, M_METAL, .3f, 0, .35f), m.bbox({-.10f, 0, -.065f}, {.10f, .045f, .065f});
      m.st = S(0xd8cfa8, M_METAL, .25f, 0, .4f), m.bbox({-.104f, .045f, -.069f}, {.104f, .062f, .069f});
      m.st = S(0xa8221e, M_PLAIN, .4f), m.bbox({-.05f, .062f, -.03f}, {.05f, .064f, .03f});
      if (card(i).when == NIGHT) m.st = S(0x9af0a0, M_GLOW, .5f, .35f), m.bbox({-.02f, .064f, -.02f}, {.02f, .067f, .02f});
      else if (d > 4 && fmodf(t + i, 3.2f) < .12f) m.st = S(0xffffff, M_GLOW, .3f, .9f), m.ball({.09f, .07f, .05f}, {.02f, .02f, .02f}, 5, 3);  // the lid in the light
      m.X = was;
    }
  }
  static std::string upper(const char *s) {
    std::string o;
    for (; *s; s++) o += (char)toupper((unsigned char)*s);
    return o;
  }

  // ---- the pictures: 100 by 68, a letter for the sky and then  p colour x y ...  a convex shape, b colour x y w h  a box, d colour x y r  a disc, l colour x y x y t  a line ----
  static void picture(const char *a, float x, float y, float w) {
    const float k = w / 100;
    const char s = *a;
    const auto C = [](unsigned c) { return Ink::C(c); };
    static const unsigned top[] = {0x86b8d8, 0xd87a4a, 0x10131c, 0xa8bccc}, low[] = {0xdce8e0, 0xf0c890, 0x2c3450, 0xdce6ee};
    const int q = s == 'D' ? 0 : s == 'E' ? 1 : s == 'N' ? 2 : 3;
    ink.box(x, y, w, 68 * k, 0, C(top[q]), C(low[q]));
    const auto X = [&](float u) { return x + clampf(u, 0, 100) * k; };
    const auto Y = [&](float v) { return y + clampf(v, 0, 68) * k; };
    for (const char *c = strchr(a, ';'); c; c = strchr(c, ';')) {
      const char op = c[1];
      c += 2;
      char *e;
      const vec4 col = C((unsigned)strtoul(c, &e, 16));
      float n[16];
      int m = 0;
      while (*e && *e != ';' && m < 16) {
        char *was = e;
        n[m] = strtof(e, &e);
        if (e == was) break;
        m++;
      }
      c = e;
      if (op == 'b' && m == 4) ink.box(X(n[0]), Y(n[1]), X(n[0] + n[2]) - X(n[0]), Y(n[1] + n[3]) - Y(n[1]), 0, col);
      else if (op == 'd' && m == 3) ink.disc(X(n[0]), Y(n[1]), n[2] * k, col);
      else if (op == 'l' && m == 5) ink.line({X(n[0]), Y(n[1])}, {X(n[2]), Y(n[3])}, n[4] * k, col);
      else if (op == 'p' && m >= 6) {
        std::vector<vec2> v;
        for (int i = 0; i + 1 < m; i += 2) v.push_back({X(n[i]), Y(n[i + 1])});
        ink.poly(v, col);
      }
    }
    if (q == 3)
      for (int i = 0; i < 26; i++) ink.disc(x + fmodf(i * 37.3f, 98) * k + k, y + fmodf(i * 23.7f, 64) * k + 2 * k, .6f * k, Ink::C(0xffffff, .85f));
  }
};
static Cards cards;
