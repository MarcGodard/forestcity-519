// From pictures: Cherryhill Village Mall directory, London Tourism, City
// aerial and mapped walks. The kiosk splits the hall in front of the optical.
// The bays between the grocery, food court, library and pharmacy are estimates.
const Mall &Mall::cherry() {
  static const Mall plan = [] {
    Mall m(50885, "CHERRYHILL VILLAGE MALL", {-2076, -756}, {}, 1, -20.9f, -8.49f, 6.57f);
    m.hours = Week("720-1020;540-1200;540-1200;540-1200;540-1200;540-1200;540-1080;");
    m.footprints = {{-2076, -756, 270, 163}};
    m.quiet = true;
    m.court = {-13, 22}, m.desk = {-36, 27}, m.square = {63, 27};
    m.doors = {{{-83, 41.5f}, 7.6f, "CHERRYHILL"}, {{-15.87f, 46}, 4.92f, "CHERRYHILL"},
               {{-12.24f, -19.55f}, 7.6f, "CHERRYHILL"}, {{88.1f, 41.25f}, 7.6f, "CHERRYHILL"}};
    m.hall({{-83, 41.5f}, {-80, 37.9f}, {-80, 27}, {-42, 27}, {-42, 23}, {-30, 23}, {-30, 27}, {80, 27}, {88, 41}});
    m.hall({{-42, 27}, {-42, 31}, {-30, 31}, {-30, 27}});
    m.hall({{-15.9f, 46}, {-13, 27}, {-12.3f, -19.5f}});
    m.lights = {{{-55, 27}, 13, 1.62f, .96f, 3}, {{42, 27}, 16, 1.62f, .96f, 3},
                {{69, -2}, 3.45f, 3.45f, 1.5f, 2, PI / 4}};
    m.units = {{-107, 3}, {-63, 4}, {-38, 9}, {14, 13}, {43, 5}, {107, 17}, {111, -12}};
    m.vents = {{-113, 19}, {-62, -5}, {-26, 3}, {11, -4}, {25, -9}, {60, -13}, {84, 3}, {90, -15}};

    // Grocery entrance and west arcade.
    m.wall({{-85, 40.3f}, {-85, 36}});
    m.row({-85, 36}, {-85, 21}, 2.5f, {window('G', "THE FORKS GROCERS")});
    m.row({-85, 21}, {-61, 21}, 2.5f, {window('C', "Get Lucky Binz"), window('G', "Westown Variety"), window('H', "Westown Shoe Clinic")});
    m.row({-61, 21}, {-50, 21}, 10, {{'H', "Ingeborg's"}});
    m.row({-50, 21}, {-34, 21}, 2.5f, {window('O', "Cherryhill Family Dentistry"), window('E', "RazTech"), window('J', "Karat Fine Jewellery")});
    m.wall({{-75, 33}, {-75, 45}});
    m.row({-55, 33}, {-75, 33}, 2.5f, {window('G', "SPRINGBANK BARGAINS", 2), window('O', "Tailor's Touch")});
    m.row({-44, 33}, {-55, 33}, 9, {{'C', "WORTLEY THREADS"}});
    m.row({-27, 33}, {-44, 33}, 2.5f, {window('N', "Unique Nails"), window('O', "Cherry Hill Optical")});

    // North entrance and the counters encircling the tables.
    m.wall({{-34, 21}, {-27, 21}});
    m.row({-27, 21}, {-27, 7}, 6.7f, {{'R', "Little Panda"}, {'R', "BLACKFRIARS BURGER CO."}});
    m.row({-27, 7}, {-17.5f, 7}, 6.4f, {{'Y', "Donut Cafe"}});
    m.row({-17.5f, 7}, {-17.5f, -14}, 2.5f, {window('O', "Canadian Hearing Services"), {'V', "FOR LEASE", 2}});
    m.wall({{-17.5f, -14}, {-17.5f, -19.6f}});
    m.wall({{-7, -19.6f}, {-7, -14}});
    m.row({-7, -14}, {-7, 1}, 2.5f, {window('O', "Elegance Schools"), window('G', "Good Health Naturally")});
    m.wall({{-7, 1}, {-7, 7}});
    m.row({-7, 7}, {0, 7}, 6, {{'Y', "Chelsey's Bakery"}});
    m.row({0, 7}, {0, 21}, {2.5f, 7}, {2.5f, 18.5f}, {window('C', "Casual City"), window('C', "Knock Out Fashions")});
    m.row({-19, 33}, {-27, 33}, 6.5f, {{'R', "MEDWAY PIZZERIA"}});
    m.wall({{-19, 33}, {-19, 45}});
    m.wall({{-9, 46}, {-9, 33}});
    m.row({9, 33}, {-9, 33}, 6.5f, {{'R', "Mexican Taco"}, {'R', "Mother Hubbard's", 2}});

    // East arcade. The reading room sits below the diamond lantern.
    m.row({0, 21}, {20, 21}, {2.5f, 18.5f}, {20, 18.5f}, {window('C', "Just For You"), window('G', "Mystique"), window('G', "Sunshine Gifts")});
    m.row({20, 21}, {31, 21}, 10, {{'C', "House of Victor"}});
    m.row({31, 21}, {58, 21}, 2.5f, {window('E', "Camera Canada"), window('O', "WESTERN COUNTIES BANK"), window('O', "POST OFFICE")});
    m.row({58, 21}, {82, 21}, 39.5f, {{'L', "London Public Library", 1, LIBRARY}});
    m.row({82, 21}, {94, 21}, 2.5f, {window('C', "The Real Thrift")});
    m.row({94, 21}, {94, 36}, 2.5f, {window('X', "COVENT PHARMACY")});
    m.wall({{94, 36}, {94, 37.4f}});
    m.wall({{77, 33}, {83, 45.5f}});
    m.row({77, 33}, {30, 33}, 2.5f, {window('O', "Passport Canada", 2), window('X', "DORCHESTER TRADING CO."), window('O', "Vanier"), window('N', "Allure Brows")});
    m.row({30, 33}, {21, 33}, 9, {{'N', "The Barber Shop"}});
    m.row({21, 33}, {9, 33}, 6, {{'R', "THAMES ROTISSERIE"}, {'Y', "SWEET CORNER COFFEE"}});
    m.machines = {{{44, 21.51f}, 0, "WESTERN COUNTIES BANK"}};
    m.checkouts();
    return m;
  }();
  return plan;
}
