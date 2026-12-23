// What stands on signs and what people say in New York, and what it is in any other town: every painted text and every spoken line goes through here() on its
// way out. A city's file adds its own under "words" and wins over these. {CITY} {City} {REGION} {Region} {AREA} come from the file too. New York never looks here.
static const char *const TOWN_WORDS[][2] = {
    // people
    {"I almost dropped my knish!", "I almost dropped my coffee!"},
    {"Only in New York.", "Only in {City}."},
    {"Hey, I'm walkin' here!", "Hey, I'm walking here!"},
    {"That's it, I'm movin' to Jersey!", "That's it, I'm moving to the country!"},
    {"And that's why I take the subway.", "And that's why I take the bus."},
    {"Alternate side parking, huh?", "Creative parking, eh?"},
    {"Fuhgeddaboudit!", "Forget about it!"},
    {"Take it to the Garden!", "Take it to the arena!"},
    {"I grew up on Flatbush Avenue!", "I grew up around here!"},
    {"I boxed Golden Gloves, ya bum!", "I played junior hockey, pal!"},
    {"That's it. I'm movin' to Florida.", "That's it. I'm moving to Florida."},
    {"Is this heaven? No... it's Midtown.", "Is this heaven? No... it's {City}."},
    {"You can't steal the CROSSTOWN!", "You can't steal the BUS!"},
    {"I got forty bucks and a MetroCard!", "I got forty bucks and a bus pass!"},
    {"I'm tellin' ya, best slice in the city.", "I'm telling you, best pizza in town."},
    {"She moved to HOBOKEN.", "She moved to TORONTO."},
    {"Two bedrooms, eighteen hundred. Can you believe it?", "Two bedrooms, nine hundred. Can you believe it?"},
    {"The seven train? Don't get me started.", "The bus schedule? Don't get me started."},
    {"Rent-controlled! Since 1974!", "Same house since 1974!"},
    {"Excuse me, is this the Empire State?", "Excuse me, which way is downtown?"},
    {"Everything is so TALL!", "It's so GREEN here!"},
    {"Honey, get the billboard in!", "Honey, get the church in!"},
    {"Which way is Times Square?", "Which way is the market?"},
    {"Are we in Brooklyn?", "Are we lost?"},
    {"Eight million people and I step in gum.", "The whole street and I step in gum."},
    {"I walked thirty blocks today. Thirty!", "I walked all the way across town. All the way!"},
    {"Best city in the world. Worst parking.", "Nice town. Terrible left turns."},
    {"Midtown! I'm going to Midtown!", "Downtown! I'm going downtown!"},
    {"Huh. Page Six is all lies.", "Huh. The council's at it again."},
    {"They blew it in the ninth.", "They blew it in the third."},
    {"Smile! You're in New York!", "Smile! You're in {City}!"},
    {"City that never sleeps. I'm tryin' to.", "Everything closes at nine. Everything."},
    {"Hold the last train!", "Hold the last bus!"},
    {"You can see Jersey from here. Sorry.", "You can see my house from here."},
    {"Watch out for the horses.", "Watch out for the geese."},
    {"In the HUDSON?! Oh, buddy, no.", "In the RIVER?! Oh, buddy, no."},
    {"Don't shoot! I'm a baseball fan, I've suffered enough!", "Don't shoot! I'm a hockey fan, I've suffered enough!"},
    {"Longest light in the city.", "Longest light in town."},
    // trucks, vans, buses, plates
    {"FANCY PRODUCE  -  HUNTS POINT, BRONX  -  SINCE 1931", "FRESH PRODUCE  -  {CITY}  -  SINCE 1931"},
    {"TEL 718-555-0144", "TEL {AREA}-555-0144"},
    {"EMPIRE STATE", "{CITY}"},
    {"5 BOROUGHS - 1 LOW RATE", "CITY WIDE - 1 LOW RATE"},
    {"212-555-0170", "{AREA}-555-0170"},
    {"KEEPING NEW YORK COOL", "KEEPING {CITY} COOL"},
    {"ARTHUR AVENUE", "BAKED IN {CITY}"},
    {"IN THEATERS OCTOBER 18", "IN CINEMAS OCTOBER 18"},
    {"wake up, New York.", "wake up, {City}."},
    {"A NEW MUSICAL  -  NOW IN PREVIEWS  -  W 45 ST", "A NEW MUSICAL  -  ON STAGE NOW"},
    {"BIG APPLE", "{CITY}"},
    {"212-555-0119", "{AREA}-555-0119"},
    {"Hester St. Flowers", "Main St. Flowers"},
    {"M42  CROSSTOWN - PIERS", "2  DOWNTOWN"},
    {"M11  9 AV - ABINGDON SQ", "6  UNIVERSITY"},
    {"M104  BROADWAY - 41 ST", "13  SOUTH MALL"},
    {"METRO TRANSIT", "CITY TRANSIT"},
    {"NEW YORK", "{REGION}"},
    {"HELL'S KITCHEN", "{CITY}"},
    // shops
    {"44 GOURMET", "CORNER GOURMET"},
    {"CURTAIN CALL DELI", "THE LUNCH COUNTER"},
    {"PASTRAMI * MATZO BALL SOUP", "SOUP * SANDWICHES * PIE"},
    {"MIKE & TONY'S DELI", "MIKE & TONY'S VARIETY"},
    {"HEROS * SALADS * COLD BEER", "SUBS * MILK * LOTTERY * ICE"},
    {"COFFEE  LOTTO  CIGARS  ICE", "COFFEE  LOTTERY  MILK  ICE"},
    {"EMPIRE GRILL & DELI", "MAPLE GRILL"},
    {"NEW APPLE MARKET", "FOREST VARIETY"},
    {"BEER * SODA * PHONE CARDS", "MILK * POP * PHONE CARDS"},
    {"HELL'S KITCHEN PIE CO", "DOWNTOWN PIE CO"},
    {"SLICES  GARLIC KNOTS  CALZONE", "SLICES  WINGS  PANZEROTTI"},
    {"HALAL * TAXI DRIVERS WELCOME", "HALAL * FAMILY DINING"},
    {"MIDTOWN BEAN CO.", "THE BEAN COMPANY"},
    {"FRANKS & TROPICAL DRINKS", "HOT DOGS & SMOOTHIES"},
    {"9TH AVENUE FISH", "DOWNTOWN FISH & CHIPS"},
    {"LIVE LOBSTER * WE STEAM", "HALIBUT * PERCH * TAKE OUT"},
    {"I LOVE GIFTS NYC", "CARDS & GIFTS"},
    {"T-SHIRTS 5 FOR $10 * LUGGAGE", "WRAP * CANDLES * FRAMES"},
    {"BIG CITY SOUVENIRS", "THE GIFT SHOP"},
    {"POSTCARDS * CAPS * STATUES", "POSTCARDS * CAPS * MAPLE SYRUP"},
    {"BROADWAY BAZAAR", "THE BAZAAR"},
    {"GRAND SLAM CAPS", "FACE OFF SPORTS"},
    {"JERSEYS * HATS * MEMORABILIA", "SKATES * STICKS * SHARPENING"},
    {"8TH AVE VIDEO & GIFT", "VIDEO & GIFT"},
    {"DIGITAL * LENSES * TAX FREE", "DIGITAL * LENSES * REPAIR"},
    {"7TH AVE LEATHER", "THE LEATHER SHOP"},
    {"UPTOWN BRIDAL", "FOREVER BRIDAL"},
    {"HARBOR DRUGS", "MAIN STREET DRUGS"},
    {"BEEKMAN APOTHECARY", "THE OLD APOTHECARY"},
    {"CARIBBEAN $299  LONDON $349", "CUBA $499  FLORIDA $299"},
    {"MANHATTAN MAIL & BOX", "MAIL & BOX"},
    {"PRINCE ST LAUNDRY", "SUDS LAUNDRY"},
    {"COLUMBUS CUTS", "MAIN STREET BARBERS"},
    {"PARIS  NEW YORK  TOKYO", "PARIS  MONTREAL  {CITY}"},
    {"9TH AVE LOCKSMITH", "CITY LOCKSMITH"},
    {"PETS OF MIDTOWN", "HAPPY TAILS PETS"},
    {"MIDTOWN PLAZA INN", "PLAZA INN"},
    {"KINGS OF CANARSIE", "KINGS OF THE ROAD"},
    {"HALF PRICE TICKETS", "BOX OFFICE"},
    {"DOWNTOWN BOARDS", "DOWNTOWN BOARDS"},
    {"BEER * COLD CUTS * LOTTO * ATM", "MILK * SNACKS * LOTTERY * ATM"},
    {"SLICES * CALZONES * HOT HEROS", "SLICES * PANZEROTTI * SUBS"},
    {"COFFEE * DONUTS * EGG ON A ROLL", "COFFEE * DONUTS * CHILI"},
    {"BOROUGH COMICS", "HERO COMICS"},
    {"DELANCEY FABRICS", "STITCHES FABRICS"},
    {"ELDRIDGE PAWN", "CITY PAWN"},
    {"FULTON HARDWARE", "MAIN HARDWARE"},
    {"WINE * SPIRITS * COLD BEER", "WINE * SPIRITS * BEER"},
    // on the street
    {"KNISH  1.50", "SAUSAGE  2.50"},
    {"SERVICE CHANGE", "ROUTE CHANGE"},
    {"NO TRAINS", "DETOUR"},
    {"THIS WEEKEND. TAKE SHUTTLE", "THIS WEEKEND. BUSES REROUTED"},
    {"PRODUCE  *  BROOKLYN NY", "PRODUCE  *  {CITY}"},
    {"DJs * SKATE JAM * FOOD * OCT 12 * WEST 47TH ST.", "DJs * SKATE JAM * FOOD * OCT 12 * DOWNTOWN"},
    {"W 47TH ST.", "DOWNTOWN"},
    {"i <3 orchard st", "i <3 my street"},
    {"SK8 NYC", "SK8 {AREA}"},
    {"U.S. MAIL", "MAIL"},
    {"borough wireless", "city wireless"},
    {"HUDSON & EAST BANK", "FARMERS & MERCHANTS BANK"},
    {"WAKE UP, NEW YORK", "WAKE UP, {CITY}"},
    {"GOOD EVENING, GOTHAM", "GOOD EVENING, {CITY}"},
};
static void loadWords() {  // once the city is known and before anything is painted
  gWords.clear();
  if (!gTown.on) return;
  auto low = [](std::string s) {
    for (size_t i = 1; i < s.size(); i++)
      if (isalpha((unsigned char)s[i - 1])) s[i] = (char)tolower(s[i]);
    return s;
  };
  auto up = [](std::string s) {
    for (char &c : s) c = (char)toupper(c);
    return s;
  };
  const size_t k = gTown.name.find(',');
  const std::string city = up(gTown.name.substr(0, k)), region = up(gTown.say("region", k == std::string::npos ? "" : gTown.name.c_str() + std::min(gTown.name.size(), k + 2)));
  const std::pair<const char *, std::string> fill[] = {{"{CITY}", city}, {"{City}", low(city)}, {"{REGION}", region.empty() ? city : region}, {"{Region}", low(region)}, {"{AREA}", gTown.say("area", "555")}};
  auto put = [&](const std::string &a, std::string b) {
    for (auto &f : fill)
      for (size_t i; (i = b.find(f.first)) != std::string::npos;) b.replace(i, strlen(f.first), f.second);
    gWords[a] = b;
  };
  for (auto &w : TOWN_WORDS) put(w[0], w[1]);
  for (size_t a = 0; (a = gTown.look.find("\nword=", a)) != std::string::npos; a++) {  // word=old|new
    const size_t e = gTown.look.find('\n', a + 1), m = gTown.look.find('|', a);
    if (m < e) put(gTown.look.substr(a + 6, m - a - 6), gTown.look.substr(m + 1, e - m - 1));
  }
}
