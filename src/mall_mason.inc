// From pictures: CF plans (Retail Insider 2020, accessibility plan 2025,
// Maplevia 2026), 2016 renovation gallery, London 2026 aerial. Bay depths
// estimated. Survey coordinates are pixels on the rotated city aerial.
// Both the games floor and the street lobby stay public after mall hours.
bool Mall::gamesRoom(vec3 pt) const {
  if (seed != 15344) return false;
  mat4 f = gamesFrame();
  vec3 d = pt - world({411, 776});
  float x = dot(d, xdir(f, {1, 0, 0})), z = dot(d, xdir(f, {0, 0, 1}));
  if (x > 40 && x < 52 && z > 47 && z < 67.5f) return true;
  if (!rise && d.y < roof - .25f) return false;
  return (x > -19.5f && x < 51.3f && z > 8 && z < 66.8f) || (x > 1 && x < 18 && z > -1.2f && z <= 8);
}

// The same aisles for the tile builder and the player.
template <class F> void Mall::cabinets(F machine) {
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 3; j++)
      for (int k = 0; k < 4; k++)
        for (int s : {0, 1}) {
          bool race = (i + j) % 3 == 0;
          float x = (j == 2 ? 18.f : -13.f + j * 11) + (k - 1.5f) * 1.32f;
          machine(x, 14 + i * 6.55f + (s ? -.48f : .48f), s * PI, race ? 0 : 1 + (k + j + i + 3) % 4, race);
        }
  for (float z : {14.f, 21.f, 28.f, 35.f}) {
    for (float x : {6.37f, 13.62f})
      for (int j = -1; j <= 1; j++)
        machine(x, z + j * 1.31f, x < 10 ? -PI / 2 : PI / 2, 1 + (int(z) + j) % 4, false);
  }
}

bool Mall::cinemaRoom(vec3 pt) const {
  if (seed != 15344 || rise) return false;
  vec3 d = pt - world({995, 549});
  mat4 f = cinemaFrame();
  float x = dot(d, xdir(f, {1, 0, 0})), z = dot(d, xdir(f, {0, 0, 1}));
  return z > -69.4f && z < .22f && (z < -30.5f ? x > -49.3f && x < 16.3f : x > -12.7f && x < 11.3f);
}

const Mall &Mall::masonUpper() {
  static const Mall plan = [] {
    Mall m(15344, "MASONVILLE PLACE", {-2368, -4695}, {625, 470}, .309375f, -66.7f, 8.6f, 6.7f);
    m.rise = 5.9f;
    m.X.m[13] += m.rise;
    m.doors = {{{402, 343}, 8, "MASONVILLE PLACE  1"}, {{844, 268}, 8, "MASONVILLE PLACE  2"}};
    m.court = {782, 398}, m.desk = {707, 484}, m.square = {538, 493};
    m.lights = {{{384, 487}, 4.6f, 4.6f, 1.7f, 2}, {{450, 487}, 4.6f, 4.6f, 1.7f, 2},
                {{538, 493}, 10, 3.5f, 0, 3}, {{609, 487}, 4.6f, 4.6f, 1.7f, 2}, {{674, 487}, 4.6f, 4.6f, 1.7f, 2},
                {{735, 465}, 7.6f, 4.7f, 1.8f, 1, -PI / 4}, {{773, 402}, 9.2f, 5.3f, 2, 1, -PI / 4},
                {{538, 591}, 4, 3.7f, 0, 3}, {{751, 591}, 4, 3.7f, 0, 3},
                {{583, 703}, 14, 3, 0, 3}, {{705, 703}, 15, 3, 0, 3}};
    // Anchor membranes, banks of air handlers and kitchen stacks from the
    // city orthophoto. Heights and maintenance stairs are estimates.
    m.decks = {{{-178, 3}, {-123, 69}, 1.95f, 0x85857b, {-123, 28}, PI, false, -PI / 4},
               {{-115, -144}, {-37, -83}, 1.82f, 0xb9b8af, {-62, -83}, -PI / 2, false, -PI / 4},
               {{95, 49}, {133, 112}, 3.35f, 0xa9aba8, {95, 90}, 0, false, -PI / 4},
               {{16, -76}, {95, -17}, 2.15f, 0x939590, {38, -17}, -PI / 2, false, -PI / 4},
               {{1, 84}, {26, 103}, 1.38f, 0xb1aea4, {1, 97}, 0, false}};
    m.units = {{-162, -22}, {-155, -14}, {-152, -26}, {-143, -43}, {-133, -63}, {-127, -46}, {-125, -21},
               {-116, -35}, {-107, -26}, {-101, -21}, {-113, -16}, {-139, 15}, {-81, -15}, {-81, -7},
               {-62, -13}, {-51, -12}, {-14, -1}, {6, -1}, {23, 10}, {24, 42}, {-13, 34}, {6, 48},
               {-38, -65}, {-21, -82}, {14, -108}, {29, -98}, {45, -82}, {48, -58}, {37, -45}, {8, -36},
               {59, -48}, {74, -8}, {81, 20}, {87, 13}, {100, 19}, {112, 6}, {118, 0}, {124, -37},
               {135, -26}, {148, -13}, {154, -7}, {55, 29}, {49, 47}, {39, 79}, {28, 79}, {-9, 79},
               {-22, 79}, {-23, 96}, {35, 98}, {62, 62}, {-69, 97}, {-55, 108}, {-89, 135}, {-66, 130},
               {-79, 159}, {-71, 156}, {-57, 144}, {-47, 119}};
    for (float x : {5.f, 11.f, 17.f, 23.f})
      for (float z : {88.f, 94.f, 100.f}) m.units.push_back({x, z});
    m.vents = {{-169, -27}, {-153, -46}, {-143, -52}, {-137, -29}, {-126, -12}, {-120, -13}, {-113, -2},
               {-93, -21}, {-88, 2}, {-71, -10}, {-65, 12}, {-45, -3}, {-43, -21}, {-33, -16}, {-19, -7},
               {-4, -1}, {14, -8}, {27, 12}, {36, 24}, {46, -47}, {53, -51}, {68, -35}, {73, -30},
               {68, -23}, {76, -22}, {83, -11}, {88, -7}, {104, 6}, {69, 36}, {61, 41}, {54, 56},
               {2, 42}, {2, 48}, {-11, 51}, {-22, 52}, {-31, 52}, {-44, 54}, {61, 74}, {47, 92},
               {-99, 121}, {-78, 110}, {-66, 111}, {-50, 107}, {-45, 114}, {-79, 165}, {-56, 135}};
    m.ducts = {{{-143, -43}, {-124, -24}}, {{-127, -46}, {-101, -21}}, {{-86, -19}, {-86, -3}},
               {{-72, -15}, {-72, -5}}, {{-62, -13}, {-51, -13}}, {{-31, 52}, {-11, 52}},
               {{-9, 47}, {-9, 59}}, {{-9, 59}, {49, 59}}, {{49, 59}, {49, 47}}, {{26, 57}, {26, 44}},
               {{55, 29}, {38, 46}}, {{81, 20}, {94, 7}}, {{124, -37}, {154, -7}}, {{-79, 159}, {-57, 137}}};
    m.hall({{191, 384}, {231, 384}, {335, 488}, {699, 488}, {807, 380}, {853, 291}});
    m.hall({{404, 347}, {300, 451}});
    m.hall({{538, 490}, {538, 703}, {754, 703}, {754, 470}});
    m.hall({{538, 703}, {410, 831}});

    // The pairs by H&M, dining, and Tip Top. The centre court has a stair.
    m.gallery({204, 384}, {168, 384}, 1.85f, Gallery::PAIR);
    m.gallery({736, 462}, {762, 436}, 1.85f, Gallery::PAIR);
    m.gallery({587, 692}, {551, 692}, 1.85f, Gallery::PAIR);
    m.descents.push_back({{384, 1023}, {409, 998}});
    m.gallery(m.descents.back().a, m.descents.back().b, 1.74f, Gallery::STEPS);
    m.gallery({544, 501}, {544, 536}, 2.65f, Gallery::STEPS);
    for (int x : {337, 401, 467, 590, 655}) m.gallery({float(x), 488}, {float(x + 41), 488}, 3.15f);
    m.gallery({538, 557}, {538, 621}, 2.85f);
    m.gallery({625, 703}, {687, 703}, 3.1f);
    m.gallery({753, 532}, {753, 632}, 2.8f);
    // Two service flights behind receiving. Their positions are inferred.
    m.descents.push_back({{421, 568}, {455, 568}});
    m.gallery(m.descents.back().a, m.descents.back().b, 1.4f, Gallery::STEPS);
    m.stairs = {{{463, 568}, {501, 568}}};
    m.staffRooms = {{{418, 562}, {502, 574}}};
    m.wall({{419, 562}, {419, 574}, {463, 574}});
    m.wall({{502, 562}, {502, 574}});
    // Keep the auditorium block clear up to the roof.
    m.gallery({996.71f, 323.28f}, {1145.28f, 471.85f}, 19.25f, Gallery::VOID_ROOM);

    // The former Sears wing. The high entrance runs behind the fashion anchor.
    m.row({148, 348}, {192, 348}, 43, {{'B', "SPRINGBANK GRILL HOUSE"}});
    m.wall({{131, 408}, {131, 365}, {148, 348}});
    m.wall({{192, 348}, {204, 360}});
    m.wall({{337, 391}, {374, 365}});
    // Offset the glass from the shop below. Broken panes travel by x and z.
    m.row({204, 360}, {287, 441}, {230, 334}, {286, 386}, {{'C', "RICHMOND WOMAN"}});
    m.row({287, 441}, {337, 391}, {286, 386}, {311, 365}, {{'C', "RICHMOND WOMAN"}});
    m.row({263, 463}, {208, 408}, {211, 515}, {177, 481}, {{'C', "CARLING OUTFITTERS"}});
    m.row({208, 408}, {131, 408}, {177, 481}, {74, 445}, {{'C', "CARLING OUTFITTERS"}});
    m.wall({{263, 463}, {318, 518}});
    m.wall({{402, 377}, {428, 344}});
    m.row({320, 459}, {453, 459}, {402, 377}, {453, 377}, {{'C', "RICHMOND WOMAN"}});
    m.row({453, 459}, {693, 459}, 40,
          {{'C', "SOUTHWEST OUTFITTERS", 2}, {'C', "OLD NORTH APPAREL"}, {'Y', "RIVER TEA CO."}, {'N', "SPRINGBANK BEAUTY"},
           {'N', "OLD NORTH SKIN CARE"}, {'J', "THAMES TIME"}, {'J', "ARVA GOLD & SILVER"}, {'J', "FORKS JEWELLERS"}});
    m.row({502, 518}, {318, 518}, 44,
          {{'H', "KENSINGTON FOOTWEAR", 2}, {'N', "BLACK SQUIRREL BEAUTY"}, {'Y', "TALBOT SWEETS"},
           {'C', "RIVER DENIM"}, {'O', "WOODFIELD OPTICAL"}, {'C', "NORTH LONDON WOMAN", 2}});
    m.row({726, 518}, {575, 518}, 45,
          {{'C', "RED MAPLE APPAREL"}, {'C', "TALBOT OUTFITTERS"}, {'C', "NORTH BRANCH BOUTIQUE"}, {'H', "OLD COURTHOUSE FOOTWEAR"}});
    // High side of the dining escalators, past the former Bay to entrance 2.
    m.row({693, 459}, {814, 338}, {693, 419}, {789, 313},
          {{'O', "KENSINGTON OPTICAL"}, {'O', "OLD COURTHOUSE OPTICAL"}, {'V', "MASONVILLE PLACE", 3},
           {'O', "SOUTHWEST OPTICAL", 2}});
    m.wall({{814, 338}, {796, 320}, {832, 258}});
    m.row({873, 326}, {791, 408}, {901, 348}, {855, 408},
          {{'B', "FOREST CITY GRILL HOUSE", 3}, {'C', "WHARNCLIFFE THREADS", 4}});
    m.row({791, 408}, {791, 480}, {855, 408}, {855, 480}, {{'C', "TALBOT OUTFITTERS"}});
    m.wall({{858, 284}, {839, 303}, {873, 326}});
    m.row({575, 563}, {575, 606}, 38, {{'C', "TALBOT COLLECTION"}});
    m.row({726, 675}, {726, 563}, 36,
          {{'C', "WHARNCLIFFE THREADS", 3}, {'C', "WOODFIELD CURVE", 2}, {'C', "TALBOT LEATHER", 2}});
    m.row({575, 606}, {575, 674}, 38, {{'N', "RIVER COSMETICS"}});
    m.row({613, 674}, {690, 674}, 68, {{'C', "RIVERSIDE WOMAN"}, {'N', "WOODFIELD BEAUTY", 2}});
    m.row({791, 480}, {791, 691}, 55,
          {{'C', "WHARNCLIFFE THREADS", 2}, {'C', "WESTERN LEATHER"}, {'O', "WORTLEY EYEWEAR"}, {'C', "RIVERSIDE BASICS"},
           {'N', "BLACK SQUIRREL HAIR CO."}, {'C', "MEDWAY CLOTHING CO.", 3}});
    m.row({794, 733}, {533, 733}, 86, {{'C', "BUFF BRICK THREADS", 3}, {'C', "NORTH BRANCH INTIMATES"}, {'E', "519 COMPUTERS", 2}, {'C', "MEDWAY THREADS", 3}});
    // Tip Top and the run past the games shop to the former Target.
    m.wall({{791, 691}, {794, 733}});
    m.row({502, 685}, {502, 574}, 39,
          {{'C', "TALBOT TAILORS", 2}, {'C', "WESTERN & GRACE"}, {'N', "WORTLEY SKIN CARE"}});
    m.row({415, 780}, {502, 693}, {387, 752}, {463, 685},
          {{'G', "FOREST CITY GIFTS"}, {'O', "RIVERSIDE TRAVEL"}, {'G', "BANDSHELL GAMES", 1.6f}});
    m.wall({{502, 693}, {502, 685}});
    m.row({533, 733}, {453, 813}, {533, 819}, {481, 841}, {{'C', "MEDWAY THREADS"}});
    m.row({453, 813}, {418, 778}, 0, {{'G', "HIGH SCORE", 1, GAMES_LINK}});
    m.wall({{418, 778}, {415, 780}, {370, 735}});
    m.wall({{481, 841}, {517, 877}});
    m.anchors = {{{434, 796}, 47, 72}};
    m.machines = {{{374, 500}, PI, "RIDOUT STREET BANK"}};
    m.checkouts();
    mat4 games = m.gamesFrame();
    for (float x : {26.64f, 34.64f, 42.64f})
      m.counters.push_back({xform(games, {x, m.base, 13.56f}), xdir(games, {0, 0, 1}), "THE PIN GRILL", 'f', GAMES, "steak and fries", true});
    return m;
  }();
  return plan;
}

const Mall &Mall::mason() {
  static const Mall plan = [] {
    Mall m(15344, "MASONVILLE PLACE", {-2368, -4695}, {625, 470}, .309375f, -66.7f, 8.6f, 5.9f);
    m.above = &masonUpper();
    m.footprints = {{-2368, -4695, 268, 336}, {-2335, -4824, 84, 80}, {-2441, -4725, 72, 116},
                    {-2460, -4710, 12, 17}, {-2461, -4709, 14, 20}, {-2300, -4836, 10, 23}, {-2289, -4797, 4, 4},
                    {-2449, -4584, 107, 106}, {-2279, -4576, 90, 98}};
    m.doors = {{{1029, 610}, 8, "MASONVILLE PLACE  3"}, {{846, 803}, 9, "MASONVILLE PLACE  4"},
               {{530, 864}, 9, "MASONVILLE PLACE  5"}, {{158, 262}, 7, "MASONVILLE PLACE  6"},
               {{247, 917}, 7.6f, "TALBOT MERCANTILE", false, SHOP}, {{368, 1039}, 8, "HIGH SCORE", false, GAMES_DOOR},
               {{1064, 529}, 9.1f, "SILVER MAPLE CINEMAS", false, CINEMA_DOOR},
               {{412, 579}, 4.2f, "RECEIVING", true}};
    m.court = {788, 407}, m.desk = {706, 484}, m.square = {538, 493};
    m.hall({{158, 262}, {158, 338}, {196, 383}, {301, 488}, {708, 488}, {813, 383}});
    m.hall({{538, 488}, {538, 703}, {732, 703}, {843, 592}, {742, 491}});
    m.hall({{540, 703}, {437, 802}, {293, 946}, {247, 917}});
    m.hall({{465, 799}, {530, 864}});
    m.hall({{732, 703}, {840, 811}});
    m.hall({{845, 592}, {1029, 610}});
    m.galleries = m.above->galleries;
    m.descents = m.above->descents;

    // Entrance 6 beside the former Sears. Clinics between Thaifoon and the showroom.
    m.row({175, 255}, {175, 291}, {218, 238}, {205, 291}, {{'b', "Thaifoon"}});
    m.row({175, 291}, {175, 331}, {205, 291}, {205, 317}, {{'O', "NORTH BRANCH HEARING"}, {'O', "MEDWAY DENTAL"}});
    m.row({138, 338}, {138, 302}, {106, 338}, {109, 316}, {{'B', "RIVER PASTRY HOUSE"}});
    m.wall({{138, 302}, {142, 274}});
    m.wall({{175, 255}, {172, 248}});
    m.wall({{175, 331}, {191, 347}});
    m.row({191, 347}, {230, 386}, 44, {{'A', "519 AUTO SALES"}});
    m.row({230, 386}, {308, 464}, {261, 355}, {308, 412}, {{'C', "DORCHESTER CLOTHING CO."},
          {'C', "TALBOT UNDERGROUND"}, {'H', "BLACK SQUIRREL SHOES"}, {'H', "RED MAPLE FOOTWEAR"}});
    m.row({308, 464}, {690, 464}, 47, {{'C', "THAMES SPORT", 2.6f}, {'C', "BYRON CLOTHING CO.", 2},
          {'E', "TALBOT MOBILE"}, {'N', "TWO RIVERS SKIN & NAILS", 1.8f}, {'C', "BYRON THREADS", 1.4f},
          {'H', "GIBBONS FOOTWEAR"}, {'C', "OLD COURTHOUSE APPAREL", 2}, {'C', "GREENWAY ATHLETICS", 2}});
    // The dock faces the service court. Staff partitions are estimated.
    m.staff = {{773.05f, 363.63f}, {412, 555.5f}, {504.5f, 555.5f}, {504.5f, 506}};
    m.staff.turnAngle = -PI / 4;
    m.staffRooms = {{{399, 550}, {513, 580}}, {{497, 511}, {512, 550}}};
    m.wall({{400, 579}, {400, 550}});
    m.wall({{421, 579}, {421, 574}, {455, 574}, {455, 562}, {421, 562}});
    m.wall({{455, 562}, {467, 562}});
    m.wall({{512, 511}, {512, 561}});
    m.row({497, 511}, {280, 511}, 39, {{'C', "FANSHAWE BASICS", 3}, {'N', "BUFF BRICK HAIR CO."},
          {'G', "NORTH ARCADE"}, {'C', "ARVA OUTFITTERS", 2}, {'E', "519 PHONE CO."}});
    m.wall({{280, 511}, {274, 500}});
    m.row({274, 500}, {244, 470}, 48, {{'N', "BUFF BRICK TATTOO"}});
    m.row({244, 470}, {180, 406}, 110, {{'S', "THE FORKS OUTDOORS"}});
    m.wall({{138, 338}, {124, 352}, {124, 391}, {139, 406}, {180, 406}});
    m.row({512, 677}, {512, 561}, 45, {{'C', "THAMES CLASSICS"}, {'C', "KENSINGTON APPAREL"}, {'N', "SPRINGBANK SKIN & NAILS"}});
    m.row({735, 511}, {565, 511}, 46, {{'C', "MAITLAND INTIMATES"}, {'Y', "ARVA BEAN CO."}, {'G', "FORKS FINDS"}, {'C', "KILWORTH APPAREL", 2}, {'J', "BYRON JEWELLERS"}});
    m.row({565, 557}, {565, 632}, 43, {{'n', "Hair Effects"}, {'C', "DORCHESTER THREADS", 2}, {'J', "SPRINGBANK GOLD & SILVER"}});
    m.row({565, 632}, {608, 675}, {608, 632}, {608, 653}, {{'N', "MAITLAND BEAUTY"}});
    m.wall({{608, 675}, {608, 677}});
    m.row({608, 677}, {726, 677}, 61, {{'H', "BANDSHELL SHOES"}, {'C', "HURON SPORTING GOODS", 2}, {'G', "OLD COURTHOUSE HOBBIES"}});
    m.row({734, 729}, {535, 729}, 85, {{'X', "COVENT PHARMACY", 3}, {'U', "MEDWAY LINEN"}, {'H', "CARLING FOOTWEAR"}, {'C', "MEDWAY THREADS", 2}});
    // The opposite bank of counters backs onto the cinema wing.
    m.row({690, 464}, {745, 409}, {690, 417}, {724, 388},
          {{'J', "THAMES JEWELLERS"}, {'N', "FOREST CITY BOTANICALS"}, {'C', "TWO RIVERS APPAREL"}, {'R', "RICHMOND SUSHI"}, {'E', "SOUTHWEST PHONE CO."}});
    m.wall({{745, 409}, {740, 404}});
    m.row({740, 404}, {819, 325}, 21,
          {{'Y', "FOREST CITY COFFEE", 1.2f}, {'R', "KENSINGTON SANDWICH CO."}, {'R', "BLACKFRIARS WOK"},
           {'R', "NORTH BRANCH GRILL HOUSE"}, {'R', "THAMES BURGER BAR"}, {'R', "TALBOT WOK"}, {'R', "RIVERSIDE RICE"}});
    m.wall({{819, 325}, {844, 350}});
    m.row({844, 350}, {844, 401}, 20,
          {{'r', "Caribe Poke"}, {'R', "FORKS GYRO"}, {'G', "MASONVILLE VARIETY"}, {'R', "BUFF BRICK KITCHEN"}});
    m.row({844, 401}, {790, 455}, {858, 415}, {804, 469},
          {{'R', "BANDSHELL EATERY"}, {'R', "SPRINGBANK CHICKEN"}, {'R', "RIO TALBOT"}, {'R', "BUFF BRICK BURGERS"}, {'Y', "SUNRISE JUICE"}});

    // From the lower escalator down to SilverCity and the bus entrance.
    m.row({804, 469}, {908, 573}, {829, 444}, {933, 548},
          {{'G', "WORTLEY BOOKS", 2}, {'G', "KILWORTH MUSIC", 2}, {'H', "TALBOT STREET SHOES", 2},
           {'E', "WORTLEY PHONE CO."}, {'C', "FOREST CITY CAPS"}, {'N', "RIVERSIDE BATH"}, {'Y', "THAMES SWEETS"},
           {'Y', "HURON DINER"}, {'G', "TALBOT NUTRITION"}});
    m.row({908, 573}, {966, 573}, {933, 548}, {966, 548},
          {{'Y', "RICHMOND BUBBLE TEA"}, {'Y', "BLACK SQUIRREL COFFEE"}});
    m.row({840, 575}, {745, 480}, {808, 575}, {737, 504},
          {{'O', "SOUTHWEST LOANS"}, {'E', "WOODFIELD PHONE CO."}, {'E', "RIVERSIDE WIRELESS"}, {'E', "HURON ELECTRONICS"},
           {'E', "OLD COURTHOUSE MOBILE"}, {'J', "FORKS TIMEPIECES"}});
    m.wall({{745, 480}, {735, 511}});
    m.row({744, 676}, {840, 580}, {737, 632}, {808, 575},
          {{'N', "THAMES SKIN & NAILS"}, {'G', "SOHO GIFTS"}, {'C', "THAMES APPAREL", 2}, {'G', "RIDOUT GIFTS"}, {'N', "BLACKFRIARS SKIN & NAILS"}});
    m.wall({{840, 580}, {840, 575}});
    m.wall({{735, 511}, {737, 632}, {744, 676}, {726, 677}});
    m.row({960, 616}, {860, 616}, {960, 646}, {876, 652},
          {{'h', "London Shoe Renew"}, {'r', "The Green Window"}, {'C', "GIBBONS OUTFITTERS"},
           {'Y', "RICHMOND POPCORN"}, {'n', "The Gentleman's Barber"}, {'Y', "OLD COURTHOUSE SWEETS"}});
    m.wall({{980, 614}, {960, 616}});
    m.wall({{966, 573}, {966, 520}});
    m.row({966, 520}, {1024, 578}, 0, {{'G', "SILVER MAPLE CINEMAS", 1, CINEMA_LINK}});
    m.wall({{1024, 578}, {1040, 600}});
    m.row({860, 616}, {768, 708}, {863, 664}, {810, 708},
          {{'C', "SPRINGBANK APPAREL"}, {'Y', "WORTLEY PRETZELS"}, {'E', "NORTH BRANCH MOBILE"}, {'Y', "GIBBONS COFFEE"}});
    m.row({768, 708}, {835, 775}, {810, 708}, {858, 752},
          {{'C', "MEDWAY CLOTHING CO.", 2}, {'E', "ORCHARD PHONES"}, {'Y', "BLACK SQUIRREL COFFEE", 2}});
    m.wall({{835, 775}, {855, 792}});
    m.wall({{734, 729}, {820, 815}, {826, 819}});
    // Entrance 5. The community office across from the shoe shop is being fitted out.
    m.wall({{512, 677}, {511, 694}});
    m.row({420, 785}, {511, 694}, {393, 758}, {473, 677},
          {{'H', "RIVER FOOTWEAR", 2}, {'E', "COVENT ELECTRONICS", 1.6f}, {'Y', "WORTLEY ROLLS"}});
    m.row({535, 729}, {498, 766}, {535, 814}, {522, 790}, {{'C', "MEDWAY THREADS"}});
    m.wall({{535, 814}, {559, 835}});
    m.row({462, 804}, {518, 860}, {450, 815}, {506, 872}, {{'V', "COMMUNITY OFFICE   /   COMING SOON"}});
    m.wall({{518, 860}, {523, 870}});
    m.row({450, 815}, {420, 785}, 0, {{'D', "TALBOT MERCANTILE   +   TALBOT HOME CO."}});
    m.wall({{393, 758}, {367, 732}});
    m.wall({{506, 872}, {506, 888}});
    // The corner lobby belongs to the entertainment floor.
    m.wall({{312, 983}, {356, 939}, {421, 1004}});
    m.anchors = {{{435, 800}, 42, 68}, {{212, 438}, 22, 36}, {{995, 549}, 51, 92}};
    m.machines = {{{499, 474}, 0, "RIDOUT STREET BANK"}};
    m.checkouts();
    // Twelve screens including one large format. Aisles inside the wing are estimated.
    m.screens = {{-49, -39, false}, {-39, -29, false}, {-29, -19, false}, {-19, -9, false}, {-9, 0, false}, {0, 16, false},
                 {-49, -38, true}, {-38, -27, true}, {-27, -16, true}, {-16, -6, true}, {-1, 7.5f, true}, {7.5f, 16, true}};
    mat4 movies = m.cinemaFrame();
    for (float z : {-12.f, -16.f, -20.f, -24.f})
      m.counters.push_back({xform(movies, {-8, m.base, z}), xdir(movies, {1, 0, 0}), "SILVER MAPLE CINEMAS", 'c', CINEMA, "popcorn and a pop", true});
    mat4 store = m.along({411, 776}, {463, 828});
    for (float x : {-13.f, -9.5f, -.5f, 3.f})
      m.counters.push_back({xform(store, {x, m.base, 58}), xdir(store, {0, 0, -1}), "TALBOT MERCANTILE", 'w', SHOP, nullptr, true});
    return m;
  }();
  return plan;
}

// Six metres between the two floors, but the survey shows only four and a half
// between the west lot and the bus stops. The slab lies so that the low doors
// are cut in by up to a metre and the high ones filled by one and a half.
// cm added to the survey at each node of the 16 m grid, first at -2544, -4864.
// Solved once: level at the ten doors, no node of a triangle under a lower
// shop, hall or screen above its floor, the survey at the edge, even slopes between.
// A change of base, of a door or of the land in the pack needs it solved again.
void Mall::masonGrade(Town &t) {
  static const int16_t cut[][24] = {
      {0, 0, 0, 0, 0, 0, 0, 0, 0, -26, -113, -115, -163, -144, -134, -124, 0, 0, 0, 0, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0, -17, -66, -194, -153, -139, -130, -121, -111, -99, 0, 0, 0, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0, 15, -15, -145, -136, -123, -117, -110, -100, -88, -42, -23, -13, -6, -1, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 42, 92, 108, 106, -116, -109, -109, -103, -94, -83, -58, -38, -22, -9, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 77, 204, 247, 236, -3, -118, -112, -102, -91, -80, -69, -48, -27, -9, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 11, 62, 192, 235, -275, -199, -149, -124, -106, -92, -77, -62, -59, -29, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, -16, -33, -88, -340, -283, -220, -169, -136, -112, -93, -72, -60, -49, -28, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, -42, -91, -172, -324, -274, -223, -178, -143, -116, -94, -73, -60, -50, -35, -14, 0, 0, 0},
      {0, 0, 0, 0, 0, -23, -62, -115, -185, -258, -268, -222, -181, -146, -117, -94, -75, -60, -56, -49, -20, 0, 0, 0},
      {0, 0, 0, 0, 0, -29, -68, -124, -195, -256, -264, -220, -179, -144, -114, -90, -70, -55, -42, -30, -19, -6, 0, 0},
      {0, 0, 0, 0, -6, -24, -57, -117, -214, -306, -260, -215, -174, -138, -108, -83, -63, -47, -33, -20, -8, -4, 0, 0},
      {0, 0, 0, 0, -1, -5, -20, -74, -238, -305, -254, -207, -164, -127, -97, -73, -53, -37, -23, -10, -5, -2, 0, 0},
      {0, 0, 0, -1, 7, 27, 55, 81, -361, -301, -245, -194, -149, -111, -81, -58, -40, -25, -13, -1, 0, 0, 0, 0},
      {0, 0, 0, -10, 3, 50, 134, 166, -359, -291, -230, -176, -127, -87, -58, -38, -24, -13, -2, 8, 5, 3, 2, 0},
      {0, 0, 0, -44, -33, 35, 139, 171, -348, -273, -209, -151, -97, -52, -26, -14, -6, 1, 8, 10, 9, 6, 4, 2},
      {0, 0, -61, -131, -128, -46, -6, -373, -310, -242, -180, -121, -62, -10, 10, 11, 12, 14, 18, 16, 13, 9, 6, 2},
      {0, 0, -111, -293, -302, -319, -318, -295, -253, -202, -149, -92, -31, 23, 41, 34, 28, 26, 26, 23, 18, 12, 7, 2},
      {0, -30, -90, -157, -179, -217, -233, -225, -200, -163, -119, -69, -16, 46, 72, 55, 41, 34, 32, 32, 23, 15, 7, 0},
      {0, -30, -63, -84, -105, -146, -170, -171, -156, -130, -96, -56, -12, 39, 66, 56, 44, 38, 35, 34, 28, 17, 8, 0},
      {-9, -27, -48, -67, -86, -111, -128, -131, -123, -105, -80, -47, -14, 17, 36, 40, 39, 37, 36, 36, 36, 19, 7, 0},
      {-8, -20, -34, -49, -65, -82, -94, -103, -98, -87, -70, -38, -14, 6, 17, 28, 33, 35, 36, 36, 36, 16, 0, 0},
      {-5, -11, -19, -31, -44, -56, -65, -70, -68, -59, -44, -23, -9, 3, 12, 20, 29, 34, 36, 28, 21, 9, 0, 0},
      {0, 0, 0, -14, -23, -33, -41, -45, -43, -36, -23, 0, -2, 3, 9, 17, 29, 34, 26, 19, 12, 0, 0, 0},
      {0, 0, 0, 0, 0, -13, -20, -24, -25, -21, -12, 0, 0, 0, 5, 9, 16, 18, 16, 11, 6, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, -9, -11, -9, -5, 0, 0, 0, 0, 0, 6, 8, 7, 5, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0},
  };
  constexpr int x0 = -2544, z0 = -4864;
  for (int j = 0; j < int(sizeof cut / sizeof *cut); j++)
    for (int i = 0; i < 24; i++) {
      const float x = (x0 + i * Town::G - t.x0) / Town::G, z = (z0 + j * Town::G - t.z0) / Town::G;
      if (x < 0 || z < 0 || x >= t.gx || z >= t.nz * 16) continue;
      const int k = int(z) * t.gx + int(x);
      t.hill[k] += cut[j][i], t.deep[k] += cut[j][i];
    }
}
