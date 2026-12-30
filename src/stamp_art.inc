// The block prints use the same little drawing language as the cards. No hint means a blank frame.
const Stamps::Print &Stamps::print(int i) {
  static const Print p[] = {
    {"Market morning", "You went in for one tomato. You need a box.", "Walk round Covent Garden Market before noon.",
     "D;b f4d5a6 14 17 72 48;b 243347 20 30 60 31;p b34132 14 12 86 12 96 30 4 30;p fff1cf 26 12 36 12 32 30 19 30;p fff1cf 45 12 55 12 55 30 45 30;p fff1cf 64 12 74 12 81 30 68 30;b b27145 12 51 76 14;d ec5236 31 46 8;d f8ae34 49 45 9;d 90ae46 69 44 10;l 2a623f 29 40 32 34 3"},
    {"Exact change", "The driver knew where you were going. You didn't.", "Pay the fare on a London Transit bus.",
     "D;b 21639a 0 45 100 23;p 234673 14 13 75 7 89 49 28 55;p fff1cf 10 11 71 5 85 47 24 53;l c34231 17 21 73 15 5;l 294866 25 33 45 31 3;l 294866 27 40 51 38 3;d 234673 66 32 9;d fff1cf 66 32 5;d f9b139 14 53 10;d ffe29b 14 53 6"},
    {"Leg power", "Somebody put a hill on the way back.", "Ride a bicycle for a kilometre.",
     "E;p 36594b 0 32 100 57 100 68 0 68;d 1d2f39 24 38 16;d f7daa6 24 38 12;d 1d2f39 74 46 16;d f7daa6 74 46 12;l b43424 24 38 41 21 4;l b43424 41 21 50 42 4;l b43424 41 21 65 25 4;l b43424 65 25 50 42 4;l b43424 24 38 50 42 4;l 253444 61 14 74 46 4;l 253444 32 18 45 20 4;l 253444 61 14 72 12 4"},
    {"In no hurry", "Three cars have turned left since it went red.", "Wait ten seconds at a single red light.",
     "N;l a39470 0 10 100 10 3;b daa032 35 5 30 58;b 202433 39 8 22 52;d ff5843 50 18 8;d 564643 50 34 7;d 24413e 50 50 7;l fdd388 25 18 10 18 2;l fdd388 75 18 90 18 2"},
    {"Three point three", "The bridge kept the top few inches.", "Try taking a tall truck under the Talbot Street bridge.",
     "D;b 45303a 0 10 100 17;b 88766a 0 27 15 41;b 88766a 85 27 15 41;b ffbc30 33 7 34 19;l 292832 41 12 48 16 3;l 292832 48 16 41 21 3;l 292832 53 12 60 16 3;l 292832 60 16 53 21 3;b f6e2ba 19 37 45 21;p f6e2ba 19 37 26 20 38 36 64 37;b bd4230 64 41 16 17;d 192938 30 59 6;d 192938 69 59 6"},

    {"Four wheels down", "You meant to do that. You can say so now.", "Land a trick on the skateboard.",
     "D;p 304b63 0 49 100 28 100 68 0 68;l bc4336 18 37 75 23 8;l bc4336 15 38 7 33 6;l bc4336 73 24 85 13 6;d f6cd66 27 45 7;d f6cd66 69 35 7;l eadca2 19 59 61 49 2"},
    {"On the rail", "Somebody went to a lot of trouble to put stairs there.", "Grind a rail or a ledge.",
     "E;b 906e62 0 31 26 37;b 906e62 26 42 26 26;b 906e62 52 53 26 15;l 263543 17 17 17 32 4;l 263543 69 40 69 56 4;l 263543 3 11 94 51 5;l f5ece1 27 15 64 31 5;d 263543 32 22 3;d 263543 57 32 3"},
    {"A little pull", "The best part of the bus is on the outside.", nullptr,
     "E;b 314359 62 13 38 35;b f8d891 67 18 18 12;d 212733 81 50 10;b ca5034 65 35 9 4;l 263544 63 44 35 24 4;d 263544 30 19 6;l 263544 34 25 23 40 7;l 263544 23 39 35 55 5;l 263544 23 39 14 56 5;l 913637 5 58 45 58 5;d 202b3a 13 63 3;d 202b3a 36 63 3"},
    {"Short flight", "You missed a perfectly good piece of road.", "Make one of the stunt jumps.",
     "D;p 405366 0 50 25 40 25 68 0 68;p 405366 80 50 100 48 100 68 80 68;p d44c36 26 21 70 13 75 25 29 34;p b03f30 35 21 41 10 56 7 65 16;d 1e2b37 39 33 6;d 1e2b37 65 28 6;l fff6d5 7 28 20 25 3;l fff6d5 15 35 24 33 2"},
    {"Hydro call", "Somewhere a clock is blinking twelve.", nullptr,
     "N;l b9804c 20 62 66 11 7;l c88f59 45 10 73 34 4;l 8295a8 0 22 49 13 1;l 8295a8 0 29 65 29 1;p fdd651 81 25 65 45 78 45;p fdd651 73 41 85 41 68 61;d ffed99 61 13 3"},

    {"Gone fishing", "Back it went. The story stayed.", "Land a fish on the Thames or at Fanshawe Lake.",
     "D;b 287c83 0 19 100 49;p f7bb50 29 37 49 23 70 24 86 36 68 50 46 50;p f7bb50 32 37 11 23 12 51;p c85831 45 26 53 15 65 25;d 253845 72 33 4;l c85831 61 29 58 43 3;d d2f2ed 87 18 4;d d2f2ed 94 9 2;l 69b4aa 23 59 65 59 3", "SPRING TO FALL"},
    {"In the Thames", "You found a way across with no traffic.", "Swim fifty metres.",
     "D;b 2f858e 0 34 100 34;d 55342c 66 31 10;l b94d39 57 37 32 15 7;l b94d39 32 15 17 28 7;l e9f5df 8 42 71 42 4;l 81c9c3 29 53 92 53 4"},
    {"One storey down", "They looked both ways. You were the third way.", nullptr,
     "N;b 418094 0 52 100 16;b 9b8c79 0 26 100 7;b 9b8c79 10 32 9 24;b 9b8c79 81 32 9 24;b ddd7ba 32 13 39 10;b 5375ba 41 8 21 8;d 101721 41 23 4;d 101721 63 23 4;d f54236 47 6 3;d 59bfff 55 6 3;d d49161 48 51 6;l ffeab4 29 56 65 56 3"},
    {"The high road", "On one side, a lake. On the other, a decision.", "Walk on top of Fanshawe Dam.",
     "D;b 346f90 0 18 100 50;p a39984 0 20 100 35 100 44 0 30;p ded8be 0 15 100 30 100 35 0 20;l e0f0dc 14 31 5 64 9;l e0f0dc 36 34 25 64 9;l e0f0dc 58 37 45 64 9;l e0f0dc 80 40 65 64 9"},
    {"On the house", "The splash pad is the whole river.", nullptr,
     "E;b 29483f 0 45 100 23;b 337a92 0 53 100 15;l feefc8 50 57 49 10 4;l feefc8 49 57 27 24 4;l feefc8 49 57 72 24 4;d feefc8 49 6 2;d feefc8 20 22 3;d feefc8 79 22 3;l feefc8 33 59 66 59 2", "SPRING TO FALL"},

    {"Park and glide", "Your feet found the bandstand before you did.", "Go ice skating in Victoria Park.",
     "S;b cde3e9 0 43 100 25;p 283447 29 9 51 9 53 25 76 34 76 44 25 44;l 9e4540 47 16 54 15 3;l 9e4540 47 22 56 21 3;l 9e4540 51 28 61 26 3;l 5e7385 36 44 36 54 4;l 5e7385 65 44 65 54 4;l 5e7385 21 54 79 54 4;l 5e7385 78 54 83 48 3", "WINTER"},
    {"No brakes", "The hill is much longer on the way up.", "Finish a toboggan run on the golf course.",
     "S;p f9faf5 0 21 100 53 100 68 0 68;l bf4338 18 22 74 41 7;l bf4338 73 41 83 32 6;l 8c5544 24 31 71 47 3;l 8c5544 29 26 28 33 4;l 8c5544 64 38 62 44 4", "WINTER  /  SNOW"},
    {"Nothing but net", "Somebody on the next court saw it.", "Win a game of basketball.",
     "D;b ede3cc 9 7 54 33;b 2f4a5a 29 40 10 28;b b84d35 23 18 26 18;b ede3cc 26 21 20 15;l fff6d8 30 36 43 59 3;l fff6d8 67 36 54 59 3;l fff6d8 41 58 56 58 3;l bd4529 25 36 71 36 5;d fd9031 73 20 14;l 6e3a2a 62 14 83 26 2;l 6e3a2a 67 31 78 9 2", "CLEAR COURT"},
    {"Love all", "It was such a friendly score to start with.", "Win a game of tennis.",
     "D;b 20765e 0 0 100 68;l ded8b4 0 54 100 43 3;l 2b3742 15 60 52 28 7;d 2b3742 56 27 22;d bae0ba 56 27 18;l 549788 41 21 63 41 2;l 549788 48 14 71 34 2;l 549788 41 34 63 14 2;l 549788 49 40 71 20 2;d f1e553 79 49 10"},
    {"Chain mail", "No clubs. A fair bit of walking in the bushes.", "Win a round of disc golf.",
     "D;b 608452 0 47 100 21;b 485057 63 13 4 50;l 485057 52 17 60 37 2;l 485057 78 17 70 37 2;b f1af28 47 12 36 6;b f1af28 45 35 40 7;l b94337 13 32 42 26 6;l f1ebbf 2 39 21 35 2", "SPRING TO FALL"},

    {"End of the line", "Somebody said thanks from the back door.", "Drive a bus shift to the end of its route.",
     "D;b 435564 0 51 100 17;b f7e9c9 10 16 80 37;b 26465f 14 20 72 16;b 197eb3 10 39 80 7;b ecd8ba 29 20 3 17;b ecd8ba 46 20 3 17;b ecd8ba 63 20 3 17;d 1e2c3a 25 53 8;d 1e2c3a 73 53 8"},
    {"Back it in", "It fit the first time. Eventually.", "Deliver a trailer to its loading dock.",
     "E;b 394852 0 53 100 15;b ece0bc 5 15 56 33;b 47738b 66 25 16 25;b 47738b 79 36 15 14;b 213247 69 27 9 9;b a43d27 9 34 48 4;d 1c2530 14 51 6;d 1c2530 27 51 6;d 1c2530 63 51 6;d 1c2530 84 51 6"},
    {"Blue Monday", "You finally know which week it is.", "Finish a garbage round.",
     "D;b 506052 0 54 100 14;b f5eacf 24 27 50 17;l 876041 34 18 47 39 6;b 38956e 54 19 11 20;p 2077ab 16 32 84 32 77 60 23 60;b 235078 13 32 74 6;l cdeaea 41 51 50 43 4;l cdeaea 50 43 59 51 4;l cdeaea 43 54 57 54 4"},
    {"Out cold", "There is a small lake where the fire was.", "Finish a call with the fire engine.",
     "N;p c0442f 13 46 20 21 31 31 43 11 48 52;p ffad32 19 48 31 32 41 51;l 7acfee 38 30 85 14 6;l 7acfee 36 39 86 15 3;l f9ebcd 70 29 91 39 6;b c84635 78 22 15 33;b f5c641 74 17 23 7;b 4895a8 0 51 100 17"},
    {"Nobody asked", "No work order. Just a nicer street.", nullptr,
     "D;b 545c66 0 43 100 25;b d88121 18 22 46 23;b d88121 45 12 19 20;b 254056 49 15 12 11;d 293644 27 48 10;d 293644 57 48 10;p f6bd37 67 39 81 31 88 53 73 57;l f9f6df 0 58 61 58 3"},

    {"One more place", "They set the table a little longer tonight.", "Take a box of food from a grocer to a kitchen.",
     "D;b f5db9c 21 29 58 33;b b66e36 21 34 58 28;l 985931 27 23 12 7 7;d b83a32 45 24 11;d 85a440 66 21 13;p eeb465 21 34 79 34 91 45 9 45;b fff1d8 38 46 24 10"},
    {"Across together", "She had time to ask how your mother was.", "Walk a lady safely over the road.",
     "D;b 35495b 0 38 100 30;l e5e1cb 24 43 10 63 9;l e5e1cb 42 43 34 63 9;l e5e1cb 60 43 58 63 9;l e5e1cb 78 43 82 63 9;d e9e0c9 38 19 7;p 924f79 33 25 43 25 49 48 27 48;d 854832 58 12 7;b 315542 52 19 13 30;l 713f32 41 29 54 32 4"},
    {"A quiet hour", "Even your pockets stopped jingling.", "Sit in a church for an hour.",
     "E;b 4a3542 21 28 58 40;p 4a3542 14 32 50 6 86 32;d f5b74c 50 27 9;b 754a37 49 18 2 18;b 754a37 41 26 18 2;b f9d692 32 42 7 17;b f9d692 61 42 7 17;b 201f30 45 46 10 22"},
    {"Good name", "Somebody saved you a seat.", nullptr,
     "E;b 2b4c42 0 45 100 23;d 285441 22 23 16;b 533c34 19 29 6 22;b ab673d 32 26 51 7;b ab673d 32 36 51 6;b e69f5b 27 45 61 6;b 1f3033 34 51 4 10;b 1f3033 78 51 4 10"},
    {"The last word", "They went on living here after the end.", "See a local story through its last chapter.",
     "N;p a64032 8 18 92 18 92 58 8 58;p f5e8ba 12 12 50 20 50 55 12 47;p f5e8ba 50 20 88 12 88 47 50 55;l 94633d 50 21 50 53 2;l 94633d 19 23 41 28 2;l 94633d 19 31 40 36 2;l 94633d 58 28 80 23 2;b bf3931 69 16 6 23"},

    {"Rewind", "A bit of summer, still warm.", "Find one of Mina's lost tapes.",
     "E;b 263341 13 13 74 45;b 101f2b 19 19 62 21;d ecd8ae 32 29 9;d ecd8ae 68 29 9;d 414550 32 29 4;d 414550 68 29 4;b e56873 30 45 40 8"},
    {"Fresh gum", "The card lasted longer than the flavour.", "Open a red tin.",
     "D;b a3342d 17 19 66 39;b f5d5b2 22 23 56 31;p fff9df 36 10 67 6 73 46 42 50;p 4986a5 40 14 64 11 67 35 44 39;d fedd71 56 19 5;b b13a30 17 49 66 9"},
    {"Still in service", "Only the bell made it out of the station.", nullptr,
     "N;p e8a538 25 45 35 20 46 14 55 14 66 20 75 45;d fce19b 50 52 7;b ffd66d 20 43 60 7;b e8a538 46 7 8 10;l f7c77a 17 35 7 33 3;l f7c77a 80 26 91 19 3;l fde6b8 41 24 36 37 4"},
    {"All aboard", "London looks quite different going backwards.", "Ride in a passenger train.",
     "D;p 455860 39 39 61 39 96 68 4 68;l dcc696 33 49 67 49 4;l dcc696 20 59 80 59 4;b e6bb54 28 10 44 39;b 304654 32 16 36 16;d fcecb7 38 40 4;d fcecb7 62 40 4"},
    {"Upper berth", "An awful lot of headroom for this fare.", nullptr,
     "E;b 843d32 8 32 84 31;b 562f30 31 32 38 31;l dc8751 34 36 65 58 3;l dc8751 65 36 34 58 3;d 273039 55 9 5;l 273039 55 13 48 22 6;l 273039 48 21 64 24 5;l 273039 64 23 69 33 4;b 352832 5 30 90 4"},

    {"Heavy traffic", "The park has a very large parking space now.", "Get behind the controls of a tank.",
     "D;b 8e9e58 0 50 100 18;b 40553d 16 31 69 17;p 516342 32 31 41 17 64 17 72 31;l 384833 42 22 6 16 6;b 252e2b 19 47 62 9;d 252e2b 22 50 7;d 252e2b 78 50 7;d 9d9b6c 30 51 4;d 9d9b6c 44 51 4;d 9d9b6c 58 51 4;d 9d9b6c 72 51 4"},
    {"Over London", "The 401 fits under your thumb.", "Fly a hundred metres above the ground.",
     "D;b fff3d7 0 47 100 21;d fff3d7 13 46 12;d fff3d7 76 46 18;p bc4934 14 26 78 18 88 25 30 34;p bc4934 13 26 10 10 20 10 29 27;p 314958 43 25 60 23 32 48 21 48;p 314958 42 23 21 9 33 9 57 21"},
    {"Back in Delaware", "All that gas and you're right where you started.", "Set a lap time at Delaware Speedway.",
     "D;b 719252 0 34 100 34;l 323a44 25 8 25 63 4;b f7eacb 26 8 54 36;b 1c2933 26 8 14 12;b 1c2933 53 8 14 12;b 1c2933 40 20 13 12;b 1c2933 67 20 13 12;b 1c2933 26 32 14 12;b 1c2933 53 32 14 12"},
    {"Back to barracks", "Somebody has to put all that away.", nullptr,
     "E;b 514d3b 0 46 100 22;b 626842 20 24 60 31;p 363e30 12 26 28 12 72 12 88 26;b 222d29 36 33 28 22;b e2d099 48 18 4 11;b e2d099 44 21 12 4;l f2dda4 48 60 53 60 2"},
    {"The last line", "You took a little of the horizon home.", nullptr,
     "N;d fcc87e 50 28 13;b 142539 0 29 100 39;l 67d5cb 0 30 100 30 2;l 67d5cb 36 30 0 61 1;l 67d5cb 46 30 32 68 1;l 67d5cb 54 30 68 68 1;l 67d5cb 64 30 100 61 1;l 67d5cb 0 39 100 39 1;l 67d5cb 0 56 100 56 1;d fff8e1 20 12 1;d fff8e1 77 17 1"},

    {"First flakes", "It was summer at the other end of Oxford.", "Be out when the snow comes down.",
     "S;d 3f7299 50 34 28;l fff6dd 50 10 50 58 4;l fff6dd 29 22 71 46 4;l fff6dd 29 46 71 22 4;l fff6dd 42 12 50 20 3;l fff6dd 58 12 50 20 3;l fff6dd 42 56 50 48 3;l fff6dd 58 56 50 48 3", "SNOWFALL"},
    {"North of ordinary", "For once the green light was worth stopping for.", nullptr,
     "N;p 246069 0 9 32 24 32 42 0 34;p 30877c 32 24 61 6 61 28 32 42;p 459d88 61 6 100 19 100 41 61 28;l 70e7ae 0 30 32 42 4;l 70e7ae 32 42 61 26 4;l 70e7ae 61 26 100 39 4;p 0c1e27 0 58 65 42 100 52 100 68 0 68;d f9edbf 23 9 1;d f9edbf 79 6 1"},
    {"Up with the birds", "They had a much better sleep than you did.", nullptr,
     "E;d fdda72 51 44 21;b 524252 0 45 100 23;b 524252 13 21 12 27;b 524252 26 32 8 20;b 524252 72 27 16 24;l 332c38 41 15 48 19 2;l 332c38 48 19 55 14 2"},
    {"Four hours later", "You know where they keep the good broom.", "Work a four hour shift at a shop or a kitchen.",
     "D;b 364447 0 47 100 21;b b74231 16 20 68 37;b ffbc5c 16 32 68 5;b 25343e 45 30 10 11;l 25343e 35 20 35 11 5;l 25343e 35 11 65 11 5;l 25343e 65 11 65 20 5"},
    {"July in January", "You can put the lawn chairs back out.", nullptr,
     "S;b 29283d 12 22 76 6;d 362942 30 34 18;d 362942 70 34 18;d e78788 30 34 14;d e78788 70 34 14;d ffd379 70 32 8;l ffe3ce 21 34 30 25 3", "WINTER"}
  };
  static_assert(sizeof(p) / sizeof(*p) == N);
  return p[i];
}

// Scallops, a hairline and the name of the town. Height .9 of the width.
void Stamps::picture(int i, float x, float y, float w) {
  const float a = w * .024f, h = w * .9f;
  const vec4 paper = Ink::C(0xfff2cf), blue = Ink::C(0x203748);
  ink.box(x + a, y + a, w - 2 * a, h - 2 * a, 0, paper);
  for (int j = 0; j < 14; j++)
    for (float v : {y + a, y + h - a}) ink.box(x + (j + .5f) * w / 14 - a, v - a, 2 * a, 2 * a, a * .4f, paper);
  for (int j = 0; j < 12; j++)
    for (float u : {x + a, x + w - a}) ink.box(u - a, y + (j + .5f) * h / 12 - a, 2 * a, 2 * a, a * .4f, paper);
  ink.box(x + .055f * w, y + .055f * w, w * .89f, w * .625f, 0, blue);
  Cards::picture(print(i).art, x + .066f * w, y + .067f * w, w * .868f);
  ink.text(FN_CAPS, w * .095f, x + .064f * w, y + .765f * w, blue, "LONDON");
  ink.text(FN_STEN, w * .125f, x + .935f * w, y + .764f * w, blue, fmt("%02d", i + 1), 1);
}

void Stamps::show(float dt) {
  if (!old && pending.empty()) return;
  if (!ink.blank.empty() || (net.on() && !net.chat.empty() && net.chat.back().t < 12)) return;
  if (hero.dead || hero.busted || hud.help || hud.helpA > .01f || hud.sceneA > .01f || missions.talking() || missions.ask || missions.roll > 0 || places.busy() || casino.at >= 0 ||
      !gDash.line.empty() || !gDash.big.empty() || !gDash.task.empty() || (missions.cur >= 0 && gDash.tipT > 0) || net.typing || gigs.phone()) return;
  const float w = 424, h = old ? 46 : 128, x = 26, y = 272;
  for (const auto *boxes : {&hud.busy, &hud.speechBoxes})
    for (const auto &b : *boxes)
      if (b.x < x + w + 6 && b.x + b.w > x - 6 && b.y < y + h + 6 && b.y + b.h > y - 6) return;
  hud.take(x, y, w, h);
  const float end = old ? 4.f : 5.f;
  const float was = age;
  age += dt;
  if (age >= end) {
    if (old) old = 0;
    else pending.erase(pending.begin());
    age = 0;
    return;
  }
  Ink::Dim dim(ink, sat((end - age) * 3));
  ink.plate(x, y, w, h, .94f, 9);
  if (old) {
    ink.fit(FN_BODY, 18, x + 18, y + 23, Ink::C(Ink::PAPER), fmt("Already in your book at Gear   /   %d stamp%s", old, old == 1 ? "" : "s"), w - 36);
    return;
  }
  const int i = pending.front(), n = count - (int)pending.size() + 1, r = rank(n);
  const Print &p = print(i);
  const float t = .15f;
  if (was < t && age >= t) snd.play(SX_THUD, .56f, 0, 1.45f);
  {
    const float k = 1 + .42f * (1 - smooth(0, t, age)) - .07f * (1 - smooth(t, .27f, age));
    Ink::Turn turn(ink, x + 65, y + 64, -.08f, k);
    picture(i, x + 14, y + 18, 102);
  }
  const float left = x + 132, room = w - 145;
  ink.fit(FN_CAPS, 19, left, y + 23, Ink::C(Ink::CAB), Cards::upper(p.name), room);
  float yy = y + 51;
  for (auto &s : ink.wrap(FN_BODY, 17, p.line, room)) ink.text(FN_BODY, 17, left, yy, Ink::C(Ink::PAPER), s), yy += 21;
  const std::string prize = i == EDGE ? "Pocket horizon in Gear" : n == ranks[r].need ? std::string(ranks[r].name) + "  /  " + ranks[r].gift : "Gear  /  Stamps   +1 butter tart";
  ink.fit(FN_BODY, 15, left, y + 107, Ink::C(Ink::CAB), prize, room);
}
