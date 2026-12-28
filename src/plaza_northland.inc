// Northland, Highbury Avenue. Units 115 to 117 run north toward the department store.
// The three shops off the little indoor passage trade at its street doors.
void Plaza::northland(std::vector<Plaza> &rows, std::vector<TownLook> &looks, std::vector<TownThing> &things) {
  rows.push_back({NORTH_STORE, {2730.3f, -3830}, 6, {
    {5, 46.4f, 21, "SOUTHWEST MERCANTILE", 'C', 'w', 0x215588, 0xfff8ed}
  }});
  rows.push_back({NORTHLAND, {2734.3f, -3808}, 11, {
    {4, 8.3f, 3.5f, "PRO NAILS", 'n', 0, 0x774050, 0xfff4e8},
    {4, 12, 3.6f, "SPRINGBANK FOOD MARKET", 'G', 'g', 0xffcd13, 0xb62826},
    {4, 15.7f, 3.5f, "NORTHLAND BARBER SHOP", 'n', 'h', 0x282932, 0xf4efe5},
    {4, 21.9f, 6.7f, "NORTH BRANCH HAIR CO.", 'N', 'h', 0xf1e6cc, 0x291e1b},
    {0, 11.6f, 21, "KILWORTH FURNITURE", 'F', 0, 0xb6242c, 0xfff7e9},
    {0, 29.4f, 14, "THUAN KIEU", 'r', 'f', 0x75372a, 0xffeac5},
    {0, 49.4f, 25.5f, "BYRON PET SUPPLY", 'S', 0, 0xf6f2e9, 0x243977},
    {10, 10.2f, 19.6f, "LOONIE LANE", 'G', 'g', 0x205331, 0xffe032}
  }});
  rows.push_back({NORTH_MARKET, {2714.7f, -3710.9f}, 4, {}});
  // The 2017 pylon still casts its shadow south of the lights in the spring aerial.
  const vec2 at = highbury;
  for (const auto &q : things)
    if (len(q.p - at) < 7 && looks[q.look].is("type", "board")) return;
  things.push_back({int(looks.size()), at, 68 * PI/180, 0, 0});
  looks.emplace_back("type=board\nw=4.46\nh=.77\nd=.73\nboth=1\nfoot=1.49\nbg=474440\nblue=27487b\nred=82513e\n"
                     "rows=+NORTHLAND MALL,+SOUTHWEST MERCANTILE,!SPRINGBANK FOOD MARKET,LOONIE LANE,BYRON PET SUPPLY,THUAN KIEU,PRO NAILS\n");
}
