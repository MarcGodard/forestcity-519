// From pictures: McCOR Westmount Commons leasing plans and photographs,
// 2026 City aerial, mapped passages and shop positions. Metres along the ridge.
// Depths and office divisions estimated. Only the main arcade is public here.
const Mall &Mall::west() {
  static const auto floor = [](bool upper) {
    Mall m(37655, "WESTMOUNT COMMONS", {-3478, 3927}, {}, 1, -10, 32.26f, upper ? 6.32f : 5.52f);
    m.hours = Week("720-1020;540-1080;540-1080;540-1080;540-1080;540-1080;600-1080;");
    m.quiet = true;
    m.court = {-6, 36}, m.square = {66, 36}, m.desk = {-71, 36};
    m.hall({{-86, 36}, {78, 36}});
    m.descents.push_back({{-13, 35.1f}, {-23.5f, 35.1f}});
    m.gallery({-13, 36}, {-23.5f, 36}, 1.85f, Gallery::PAIR);
    m.gallery({-8, 22.62f}, {10, 11.94f}, 2.72f, Gallery::VOID_ROOM);
    m.gallery({-11.9f, 36}, {2.5f, 36}, 5.04f);
    for (float x : {-79.f, -53.f, 6.f, 33.f, 59.f}) m.gallery({x, 36}, {x + (x == 59 ? 13 : 19), 36}, 3.36f);
    if (upper) {
      m.rise = 5.52f;
      m.X.m[13] += m.rise;
      m.court = {-6, 42.7f};
      for (float x : {-65.f, -34.f, 23.f, 53.f}) {
        m.units.push_back({x, 16});
        m.units.push_back({x, 56});
        m.vents.push_back({x + 5, 57});
      }
      m.lights = {{{-50, 36}, 34, 4.25f, 3.74f, 5}, {{-7, 36}, 8.94f, 7.72f, 6.2f, 5},
                  {{37, 36}, 34.94f, 4.25f, 3.74f, 5}, {{1, 17.28f}, 10.46f, 2.72f, 2.69f, 5, -.5355f}};
      // Recess the offices so a broken pane cannot match the floor below.
      m.row({-86, 27.8f}, {-19, 27.8f}, 2.5f,
            {window('O', "WESTMOUNT PHYSIOTHERAPY", 2), window('O', "West London Family Health Clinic", 2),
             window('O', "London Health Sciences"), {'V', "OFFICE SPACE"}});
      m.row({-19, 27.8f}, {78, 27.8f}, 2.5f,
            {window('O', "Westmount Family Physicians", 2), window('O', "Conway & Hubley"),
             {'V', "FOR LEASE"}, window('O', "London Digestive Disease Institute", 2),
             window('O', "Laser Eye & Aesthetics"), {'V', "OFFICE SPACE", 2}});
      m.row({78, 44.2f}, {-86, 44.2f}, 2.5f,
            {{'V', "WESTMOUNT COMMONS", 2}, window('O', "Stiller Financial"), window('O', "Ontario West Insurance Brokers", 2),
             window('O', "ADMINISTRATION"), window('O', "South London Neighbourhood Resource Centre", 2),
             {'V', "OFFICE SPACE"}, window('O', "Forward House of London"), {'V', "FOR LEASE"}, window('O', "Arc Financial")});
      m.wall({{-86, 44.2f}, {-86, 27.8f}});
      m.wall({{78, 27.8f}, {78, 44.2f}});
    }
    return m;
  };
  static const Mall offices = floor(true);
  static const Mall plan = [] {
    Mall m = floor(false);
    m.above = &offices;
    m.footprints = {{-3478, 3927, 309, 241}};
    m.doors = {{{-6.4f, 78.8f}, 8.97f, "WESTMOUNT"}, {{14.5f, 3.3f}, 8.97f, "WESTMOUNT"}};
    m.hall({{-6.4f, 78}, {-6.4f, 36}});
    m.hall({{-13, 36}, {-12.3f, 23}, {14.5f, 7}, {14.5f, 4}});

    // The passage from Viscount opens into the coffee court.
    m.wall({{-11.6f, 44}, {-11.6f, 51}});
    m.row({-11.6f, 57}, {-11.6f, 51}, 2.5f, {window('H', "Canadian Cobblers")});
    m.row({-11.6f, 69}, {-11.6f, 57}, 9, {{'C', "Holland Tailors"}});
    m.row({-11.6f, 76}, {-11.6f, 69}, 2.5f, {window('N', "Vi.LashYou")});
    m.wall({{-11.6f, 76}, {-11.6f, 79}});
    m.wall({{-1.2f, 79}, {-1.2f, 76}});
    m.row({-1.2f, 59}, {-1.2f, 76}, 2.5f, {window('G', "HURON CANDY CO.", 2), window('J', "Doaa Jewellery")});
    m.wall({{-1.2f, 44}, {-1.2f, 51}});
    m.row({-1.2f, 51}, {-1.2f, 59}, 2.5f, {window('E', "519 PHONE CO.")});
    m.row({-11.6f, 44}, {-21, 44}, 6.9f, {{'Y', "FOREST CITY COFFEE", 1, COFFEE}});
    m.row({-21, 44}, {-32, 44}, 13, {{'C', "La Tika Fashions"}});
    m.row({-32, 44}, {-58, 44}, 2.5f, {{'V', "WESTMOUNT COMMONS", 2}, window('G', "Awani Home & Gift")});
    m.row({-58, 44}, {-76, 44}, 11, {{'N', "Diamond Cuts"}, {'X', "SOHO APOTHECARY"}});
    m.row({-76, 44}, {-86, 44}, 2.5f, {window('O', "Cummins Optical")});
    m.row({-86, 44}, {-86, 28}, 2.5f, {window('O', "WOODFIELD FITNESS")});
    m.row({-86, 28}, {-18, 28}, 2.5f,
          {window('O', "SECURITY"), window('O', "Western Driving Academy"), {'V', "FOR LEASE", 2},
           window('O', "Harmain Travel"), window('G', "Global Pics & Supply"), window('O', "DENTIST")});

    // The second lantern runs diagonally to the north lot.
    m.wall({{-18, 28}, {-18, 20}, {9.5f, 3.5f}, {9.5f, 3}});
    m.wall({{19.5f, 3}, {19.5f, 10}, {-8, 26}, {-8, 28}});
    m.row({-8, 28}, {14, 28}, 2.f, {window('O', "WORTLEY EYEWEAR"), window('E', "DORCHESTER MOBILE")});
    m.row({14, 28}, {78, 28}, 2.5f,
          {window('N', "Camellia Beauty Clinic"), {'V', "FOR LEASE"}, window('O', "City of London", 2), {'V', "WESTMOUNT COMMONS", 2}});
    m.row({78, 28}, {78, 44}, 2.5f, {window('C', "MEDWAY THREADS")});
    m.row({78, 44}, {32, 44}, 2.5f,
          {{'V', "NOW LEASING", 2}, window('N', "Jaydancin"), window('N', "AROX Beauty"), {'V', "FOR LEASE"}});
    m.row({32, 44}, {20, 44}, 13, {{'C', "RIVERSIDE WOMAN"}});
    m.row({20, 44}, {5, 44}, 2.5f, {window('N', "THAMES SKIN & NAILS")});
    m.row({5, 44}, {-1.2f, 44}, 6.6f, {{'R', "H & H Food Court"}});
    m.machines = {{{-17.48f, 22}, -PI / 2, "RIDOUT STREET BANK"}};
    m.staff.security = {-82, 29.42f};
    for (int i = 0; i < 4; i++) m.staff.bags[i] = {i & 1 ? 1.02f : -9.17f, i & 2 ? 38.71f : 32.76f};
    m.checkouts();
    return m;
  }();
  return plan;
}
