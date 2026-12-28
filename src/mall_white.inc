// From pictures: Westdell, White Oaks Mall Commercial plan 1 (792 x 1224,
// October 2026) and gallery, White Oaks store directory and Guest Services.
// The perimeter follows the pack. Partitions behind the shops are estimates.
const Mall &Mall::white() {
  static const Mall plan = [] {
    Mall m(62131, "WHITE OAKS", {2040, 5809}, {378, 548}, .4f, -10.25f, 18.75f, 7.6f);
    m.footprints = {{2040, 5809, 308, 357}, {2046, 5642, 7, 6}, {2174, 5763, 15, 15}, {2064, 5636, 31, 7},
                    {2062, 5687, 143, 114}, {2145, 5854, 99, 76}, {2075, 5904, 35, 34}};
    m.doors = {{{187, 160}, 6, m.name}, {{514, 134}, 13, "SOUTHWEST MERCANTILE", false, NORTH},
               {{736, 500}, 9, m.name}, {{730, 668}, 9, m.name}, {{545, 784}, 9, "FOREST CITY FURNITURE", false, SHOP},
               {{424, 853}, 10, m.name}, {{100, 834}, 4.6f, m.name}, {{42, 383}, 5, m.name},
               {{284, 221}, 4, "RECEIVING", true}, {{407, 710}, 3.8f, "SERVICE", true},
               {{660, 267}, 4.8f, "RECEIVING", true}};
    m.court = {382, 570}, m.desk = {230, 676}, m.square = {182, 296};
    m.lights = {{m.court, 13.6f, 5.55f, 3}, {m.desk, 6, 6, 3.6f, 1}, {m.square, 7, 6.6f, 2.5f, 2},
                {{181, 235}, 16, 2, 0, 3, PI / 2}, {{228, 343}, 14, 2, 0, 3, PI / 4},
                {{111, 382}, 4.14f, 4.14f, 2.48f, 2}, {{79, 382}, 8.2f, 1.61f, 0, 3},
                {{111, 409}, 6.4f, 2, 0, 3, PI / 2}, {{111, 519}, 10, 2, 0, 3, PI / 2},
                {{174, 603}, 18, 2, 0, 3, PI / 4}, {{289, 738}, 22, 2, 0, 3, PI / 4},
                {{111, 808}, 4.34f, 4.34f, 2.62f, 2}, {{165, 747}, 24, 2, 0, 3, -PI / 4}, {{228, 809}, 40, 2, 0, 3},
                {{216, 499}, 5, 3, 0, 3}, {{337, 499}, 6, 3, 0, 3},
                {{675, 499}, 15, 1.8f, 0, 3}, {{518, 426}, 4, 2, 0, 3}, {{528, 573}, 5, 2, 0, 3}};
    // From the 2026 city aerial. Heights estimated from the pack and shadows.
    m.decks = {{{-16, -158}, {105, -66}, 2.4f, 0x999587, {4, -66}, -PI / 2, true},
               {{27, 22}, {118, 74}, 2.9f, 0x454345, {27, 37}, 0, false}};
    m.units = {{-10, -152},{-2, -152},{10, -143},{25, -110},{60, -143},{91, -143},{60, -110},{91, -110},
               {60, -80},{91, -80},{-97, -110},{-121, -45},{-122, -17},{-80, -18},{-47, -15},
               {-22, -24},{-9, -24},{-14, -2},{-5, -2},{10, -2},{24, 4},{23, -21},{38, -27},{38, -40},
               {63, -39},{86, -19},{119, -8},{56, -4},{55, 7},{-6, 20},{-6, 29},{-13, 44},{10, 51},
               {17, 48},{81, 28},{38, 36},{57, 51},{109, 60},{137, 49},{-110, 80},{-85, 118},{-44, 136},{-17, 115}};
    m.vents = {{-109, -143},{-94, -143},{-59, -133},{-66, -116},{-59, -107},{-84, -80},{-125, -85},
               {-97, -54},{-60, -39},{-28, -38},{-26, -52},{-7, -54},{12, -45},{42, -54},{98, -46},
               {-24, -12},{-11, -13},{-4, -10},{1, -10},{9, -10},{16, -12},{26, -11},{38, -12},
               {43, 16},{51, 16},{71, 16},{104, 16},{-24, 10},{-22, 27},{-13, 35},{-8, 54},{-22, 57},{14, 42},
               {-87, 1},{-103, 15},{-79, 34},{-71, 23},{-42, 40},{-74, 84},{-52, 78},{-34, 94},{-115, 64}};
    for (int x = -61; x <= 3; x += 13)
      for (float z : {130.f, 146.f, 159.f}) m.vents.push_back({float(x), z});
    m.ducts = {{{-14, -7},{24, -7}},{{19, -7},{19, -22}},{{0, -7},{0, -16}},{{-10, 23},{-10, 42}},
               {{-10, 42},{8, 42}},{{13, 44},{13, 50}},{{38, -37},{60, -37}},{{38, 39},{57, 39}},{{57, 39},{57, 50}}};
    m.hall({{181, 169}, {181, 296}, {323, 438}});
    m.hall({{181, 296}, {111, 366}, {111, 540}, {250, 679}, {420, 849}});
    m.hall({{41, 382}, {111, 382}});
    m.hall({{111, 499}, {434, 499}, {474, 426}, {558, 426}, {600, 499}, {731, 499}});
    m.hall({{434, 499}, {477, 572}, {559, 572}, {600, 499}});
    m.hall({{112, 809}, {364, 809}});
    m.hall({{107, 810}, {230, 687}, {322, 595}});

    // Bradley Avenue, the sports anchor and the diagonal to the centre.
    m.row({168, 270}, {168, 177}, 0, {{'C', "THE FORKS OUTDOORS"}});
    m.wall({{168, 177}, {168, 166}});
    m.wall({{168, 270}, {155, 285}, {155, 301}, {98, 358}});
    for (int z : {199, 213, 238, 252, 266}) m.stock('C', {96, (float)z}, {153, (float)z}, 3, 90);
    m.row({193, 176}, {193, 269}, 61, {{'O', "RIDOUT STREET BANK", 3}, {'H', "SOUTHWEST FOOTWEAR", 2}, {'n', "Ace of Fades"}, {'G', "DUNDAS NOVELTIES", 2}});
    m.wall({{193, 167}, {193, 176}});
    m.row({193, 269}, {324, 400}, {254, 269}, {330, 342},
          {{'C', "GIBBONS OUTDOORS", 3}, {'E', "COVENT ELECTRONICS", 2}, {'U', "OLD NORTH KITCHEN", 2}, {'C', "THE FORKS OUTFITTERS", 3}, {'C', "WORTLEY THREADS", 2}});
    m.row({324, 400}, {348, 424}, 7, {{'E', "COVENT WIRELESS"}});
    m.row({98, 358}, {52, 312}, {77, 370}, {36, 343}, {{'C', "FOREST CITY CLOTHING CO."}});
    m.wall({{98, 358}, {89, 370}, {36, 370}});

    // North anchor and the short arcade in front of it.
    m.wall({{331, 143}, {331, 394}, {482, 394}});
    m.wall({{307, 223}, {307, 298}, {323, 314}, {323, 393}});
    m.wall({{263, 223}, {263, 266}, {307, 310}, {307, 316}});
    m.row({482, 394}, {546, 394}, 0, {{'D', "SOUTHWEST MERCANTILE"}});
    m.wall({{546, 394}, {641, 394}, {641, 320}});
    for (int x : {352, 367, 382, 397, 412, 427, 442, 457, 472, 487, 502, 526, 541, 556, 571, 586, 601, 616}) {
      float u = (float)x;
      for (int z : {180, 245, 313}) m.stock(x < 420 ? 'D' : x < 460 ? 'X' : x > 545 ? 'C' : 'P', {u, (float)z}, {u, z + 48.f}, 2.6f, 90);
    }
    m.row({550, 170}, {615, 170}, 19, {{'N', "KENSINGTON SKIN & NAILS"}, {'C', "GIBBONS OUTFITTERS"}});
    m.row({418, 416}, {499, 416}, 21, {{'H', "TALBOT BOOTS"}, {'J', "SPRINGBANK GOLD & SILVER"}});
    m.row({530, 416}, {626, 416}, 21, {{'G', "RIVER TOOLS"}, {'C', "TALBOT OUTFITTERS", 2}});

    // The west entrance and the long gallery west of the food court.
    m.row({98, 570}, {98, 393}, {29, 564}, {51, 398},
          {{'N', "WOODFIELD BEAUTY", 2}, {'U', "KITCHEN & TABLE", 3}, {'N', "BLACK SQUIRREL HAIR CO."}, {'C', "HURON CLOTHING CO.", 2}, {'J', "OLD SOUTH DESIGN"}});
    m.row({125, 395}, {125, 489}, {159, 395}, {167, 446}, {{'C', "THE FORKS APPAREL", 2}, {'G', "FORKS VARIETY", 3}});
    m.row({186, 334}, {125, 395}, {204, 365}, {162, 395}, {{'C', "WESSEX COLLECTION"}, {'E', "WHARNCLIFFE MOBILE"}, {'N', "WELLINGTON BEAUTY"}});
    m.row({329, 477}, {186, 334}, {314, 489}, {204, 365},
          {{'Y', "OLD COURTHOUSE SWEETS", 2}, {'n', "The Barber Plus"}, {'J', "DUNDAS GOLDSMITHS"}, {'C', "TALBOT MENSWEAR", 2}, {'C', "PICCADILLY WOMAN", 3}});
    m.row({125, 489}, {314, 489}, {168, 448}, {277, 458},
          {{'X', "COVENT PHARMACY", 4}, {'c', "Continental"}, {'H', "BANDSHELL SHOES", 2}, {'G', "COVENT GIFTS"}, {'C', "RIVER CAPS"}, {'J', "CLEAR CUT CRYSTAL", 2}});
    m.row({121, 509}, {121, 544}, 21, {{'o', "Squints Optical"}, {'J', "WORTLEY JEWELLERS"}});
    m.row({323, 509}, {144, 509}, {270, 563}, {169, 544},
          {{'J', "TWO RIVERS JEWELS"}, {'C', "KILWORTH APPAREL", 2}, {'H', "CARLING FOOTWEAR", 2}, {'N', "BANDSHELL BEAUTY"}, {'V', "AVAILABLE", 2}});
    m.row({123, 547}, {231, 655}, {169, 545}, {218, 607},
          {{'G', "SOHO GIFTS"}, {'N', "TWO RIVERS SKIN & NAILS", 2}, {'C', "BLACK CREEK SUPPLY", 2}, {'N', "THAMES SKIN & NAILS"}, {'J', "HURON JEWELLERS"}, {'E', "SOUTHWEST PHONE CO."}});
    m.row({232, 655}, {281, 606}, {220, 607}, {252, 565}, {{'G', "WOODFIELD GAMES"}, {'N', "COVENT SOAP CO."}});
    m.row({212, 672}, {99, 559}, {167, 717}, {68, 603},
          {{'C', "BYRON CLOTHING CO.", 2}, {'N', "BLACKFRIARS SKIN & NAILS"}, {'C', "WHARNCLIFFE THREADS", 2}, {'G', "DUNDAS TOYS"}, {'C', "THAMES APPAREL"}, {'C', "RICHMOND WOMAN", 2}});
    m.wall({{98, 570}, {99, 559}});

    // The stalls numbered 192 to 217 wrap round two sides of the dining room.
    m.row({342, 429}, {342, 489}, 14, {{'E', "FORKS PHONE CO."}, {'E', "WOODFIELD ELECTRONICS"}});
    m.row({357, 489}, {425, 489}, {357, 433}, {411, 433}, {{'C', "WHARNCLIFFE THREADS", 2}, {'J', "ARVA GOLD & SILVER"}});
    m.row({425, 489}, {456, 434}, {414, 432}, {430, 420}, {{'C', "ARVA OUTFITTERS"}});
    m.row({283, 589}, {330, 542}, 13, {{'R', "BLACK SQUIRREL DINER"}, {'R', "COURTHOUSE KITCHEN"}, {'R', "DUNDAS SUBS"}, {'R', "BUFF BRICK BURGERS"}});
    m.row({330, 542}, {330, 511}, 7, {{'G', "TALBOT MOVIES"}, {'R', "RIVER GRILL"}});
    m.row({347, 539}, {435, 539}, 28, {{'R', "HURON DINER"}, {'R', "DORCHESTER DINER"}, {'R', "TALBOT WOK", 1.4f}, {'R', "FORKS GYRO"}, {'R', "RIO TALBOT"}, {'R', "SPRINGBANK CHICKEN"}, {'R', "BUFF BRICK KITCHEN"}});
    m.row({466, 580}, {416, 580}, 22, {{'Y', "FOREST CITY COFFEE", 1.4f}, {'R', "WOK & RICE"}, {'R', "TALBOT CHICKEN"}});
    m.row({416, 580}, {393, 603}, {416, 602}, {406, 604}, {{'H', "SOUTH LONDON SHOES"}});
    m.row({376, 606}, {313, 606}, 79, {{'C', "FACTORY APPAREL"}});
    m.row({308, 609}, {253, 664}, {308, 680}, {289, 700}, {{'G', "SOHO BOOKS"}, {'E', "519 PHONE CO."}, {'Y', "WORTLEY ICE CREAM"}});
    m.wall({{387, 605}, {387, 636}});
    m.stairs.push_back({{387, 640}, {423, 640}});
    m.wall({{387, 644}, {387, 694}, {521, 694}, {521, 707}});
    m.wall({{378, 606}, {378, 703}, {400, 703}, {400, 710}});
    m.wall({{314, 694}, {365, 694}, {365, 701}, {314, 701}});
    m.row({520, 605}, {388, 605}, 0, {{'V', "COMING SOON   FOOTBALL CENTRE"}});
    m.wall({{520, 605}, {520, 694}});

    // Wellington Road. An island of shops between the two runs of the gallery.
    m.row({478, 436}, {441, 500}, {511, 436}, {487, 499}, {{'C', "MIDDLESEX KNITS", 2}, {'c', "Stilla"}, {'E', "OLD COURTHOUSE MOBILE"}});
    m.row({441, 500}, {478, 563}, {487, 499}, {498, 508}, {{'C', "TWO RIVERS APPAREL"}, {'H', "RED MAPLE FOOTWEAR", 2}});
    m.row({478, 563}, {555, 563}, {505, 512}, {555, 528}, {{'C', "MEDWAY DENIM", 2}, {'G', "KILWORTH MUSIC"}});
    m.row({555, 563}, {587, 501}, {555, 528}, {542, 495}, {{'C', "NORTH STAR FASHION"}, {'E', "ARVA CELL"}});
    m.row({587, 501}, {551, 436}, {541, 495}, {514, 436}, {{'C', "DORCHESTER THREADS", 2}, {'V', "AVAILABLE"}});
    m.wall({{478, 436}, {551, 436}});
    m.row({568, 427}, {605, 489}, {640, 427}, {654, 489}, {{'C', "RIDOUT CLOTHING CO."}, {'H', "BLACK SQUIRREL SHOES"}});
    m.row({655, 489}, {722, 489}, {655, 425}, {690, 437}, {{'R', "TALBOT ALE HOUSE", 2}, {'Y', "BLACKFRIARS BREAD CO."}});
    m.row({730, 511}, {605, 511}, {724, 586}, {575, 569}, {{'O', "BLACKFRIARS BANK"}, {'C', "WORTLEY TAILORS"}, {'C', "OXFORD FASHION", 1.5f}});
    m.row({665, 603}, {551, 603}, 14, {{'V', "AVAILABLE"}, {'V', "AVAILABLE"}, {'V', "AVAILABLE"}});
    m.wall({{520, 694}, {520, 651}, {566, 651}});
    m.row({623, 651}, {566, 651}, 0, {{'U', "FOREST CITY FURNITURE"}});
    m.wall({{623, 651}, {665, 651}, {690, 682}, {730, 682}});
    // The compact store has its own snack bar. Its position is estimated.
    m.row({629, 663}, {648, 663}, 11, {{'Y', "FOREST CITY SNACK BAR", 1, SNACK}});
    for (int z : {671, 690, 709, 735, 754}) {
      float v = (float)z;
      if (z != 690 && z != 709) m.stock('U', {555, v}, {587, v}, 5);
      m.stock('U', {z == 690 || z == 709 ? 648.f : 605.f, v}, {z == 671 ? 654.f : 709.f, v}, 5);
    }

    // Two diagonals meet at Guest Services. Three fashion anchors face north.
    m.row({91, 801}, {199, 693}, {59, 779}, {166, 696},
          {{'n', "Moda Fina Salon"}, {'o', "Govinda Galleries"}, {'O', "SOUTHWEST OPTICAL", 2}, {'O', "WORTLEY EYEWEAR"}});
    m.row({227, 689}, {122, 794}, {227, 742}, {177, 765},
          {{'C', "SPRINGBANK APPAREL", 2}, {'C', "THE RACK"}, {'G', "TALBOT TABLETOP"}, {'Y', "THAMES SWEETS"}, {'n', "Hot Nails"}});
    m.row({332, 794}, {227, 689}, {275, 780}, {227, 742},
          {{'G', "GAMES ON TALBOT"}, {'E', "519 PHONE CO."}, {'E', "WOODFIELD PHONE CO."}, {'C', "RIVER PRINTS"}, {'G', "BANDSHELL CARDS"}});
    m.row({122, 794}, {332, 794}, {148, 781}, {304, 781},
          {{'o', "White Oaks Ticket Centre", 2}, {'V', "AVAILABLE"}, {'N', "RIVER BEAUTY"}, {'o', "London Physical Therapy Clinic", 2}, {'c', "Vava"}, {'V', "AVAILABLE"}, {'G', "THE DICE BOX", 2}});
    m.row({248, 672}, {414, 838}, {299, 705}, {458, 810},
          {{'g', "Guided by Our Gifts"}, {'G', "SOHO GIFTS"}, {'E', "TALBOT MOBILE"}, {'C', "RED MAPLE DENIM"}, {'Y', "BROWNED CAFE"}, {'C', "TALBOT COLLECTION", 2}});
    m.row({207, 820}, {123, 820}, {204, 890}, {144, 859},
          {{'C', "WELLINGTON MENSWEAR", 2}, {'V', "AVAILABLE"}, {'o', "White Oaks Mall Dental Clinic", 2}, {'j', "The Shiny Company"}});
    m.row({330, 820}, {207, 820}, {330, 944}, {210, 944}, {{'C', "MEDWAY THREADS"}, {'C', "KENSINGTON OUTFITTERS"}});
    m.row({397, 861}, {330, 820}, {397, 968}, {331, 968}, {{'C', "CARLING OUTFITTERS"}});
    m.staff = {{348.7f, 535}, {408, 699}, {382.5f, 699}, {382.5f, 603}};
    m.staffRooms = {{{261, 211}, {330, 310}}, {{641, 237}, {698, 320}},
                    {{377, 604}, {521, 722}}, {{343, 510}, {435, 539}}, {{417, 580}, {466, 603}}};
    m.anchors = {{{168, 223}, 57, 64}, {{594, 651}, 62, 68}};
    m.machines = {{{181, 226}, 0, "RIDOUT STREET BANK"}, {{613, 499}, PI / 2, "BLACKFRIARS BANK"}, {{202, 499}, PI / 2, "RIDOUT STREET BANK"}};
    m.checkouts();
    for (int i = 0; i < 8; i++) {
      float x = (i < 4 ? -1 : 1) * (3.2f + (i % 4) * 3.3f);
      m.counters.push_back({m.world({514 + x / m.scale, 158}), xdir(m.X, {0, 0, 1}), "SOUTHWEST MERCANTILE", 'g', NORTH, nullptr});
    }
    return m;
  }();
  return plan;
}
