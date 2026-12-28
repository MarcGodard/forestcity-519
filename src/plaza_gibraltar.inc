// The market directory and OSM stalls, grouped at the entrances. Some have weekday service.
Plaza Plaza::gibraltar(std::vector<Week> &weeks) {
  const int market = int(weeks.size()), daily = market+1, store = market+2, frozen = market+3, bbq = market+4;
  weeks.emplace_back("540-1020;;;;;;540-1020;-");
  weeks.emplace_back("540-1020;540-1020;540-1020;540-1020;540-1020;540-1020;540-1020;-");
  weeks.emplace_back("540-1020;600-1020;600-1020;600-1020;600-1020;600-1020;540-1020;-");
  weeks.emplace_back("540-1020;;600-1080;600-1080;600-1080;600-1080;540-1020;-");
  weeks.emplace_back("660-1020;;;;;;660-1020;-");
  return {GIBRALTAR, {5204.41f, -2067.03f}, 17, {
    {6, 7, 4, "SMOKELESS JOE'S", 's', 0, 0x202527, 0xf5db8b},
    {7, 3, 3, "COUSIN FAB'S", 'p', 'f', 0x922c27, 0xffedbd, market},
    {7, 6.4f, 3, "LIN'S BUBBLE TEA", 'y', 'c', 0xefe3cc, 0x9b3361, market},
    {7, 9.8f, 3, "DI'S FRESH CUT FRIES", 'r', 'f', 0xf7bc40, 0x642128, market},
    {7, 15.4f, 5, "BINGE BINS", 's', 0, 0xe9af28, 0x222328, store},
    {10, 3.3f, 3, "IRIE BITES CAFE", 'r', 'f', 0x246444, 0xffd639, market},
    {10, 6.7f, 3, "MEAT KANDY", 'r', 'f', 0x372326, 0xfbd9ab, bbq},
    {10, 10.1f, 3, "LONDON SOUVLAKI", 'r', 'f', 0x1c4f7b, 0xffefe0, market},
    {10, 13.5f, 3, "PUFFED AND STUFFED", 'r', 'f', 0xc45339, 0xffefe0, market},
    {10, 20, 3, "JARED'S BAKED GOODS", 'y', 'c', 0xe1cfaa, 0x7c3630, market},
    {10, 23.4f, 3, "LIL' SLICE OF HEAVEN", 'y', 'c', 0x753847, 0xffe8d0, market},
    {10, 26.8f, 3, "CHIC'S PIEROGI", 'r', 'f', 0xba322c, 0xf2deb8, market},
    {10, 32.5f, 5, "CRAKLIN'S BEST FISH AND CHIPS", 'r', 'f', 0x2f495d, 0xfffff6},
    {10, 39.8f, 5, "BOB'S ULTIMATE MEATS", 'g', 'g', 0xeae2cc, 0x94221f, market},
    {10, 48, 7, "PROSPECTOR FROZEN FOODS", 'g', 'g', 0x88241e, 0xfef6e2, frozen},
    {12, 7, 9, "TRUE VALUE FOODS", 'g', 'g', 0xf0d271, 0xac3027, daily},
    {14, 9, 3, "EAST END PIERCING", 'N', 0, 0x202527, 0xeee1ce, market},
    {14, 12.4f, 3, "CELLCARE MOBILES & ELECTRONICS", 'e', 0, 0xdddddf, 0x202636, market},
    {14, 16, 4, "TOTO'S ELECTRONICS", 'e', 0, 0x2d384e, 0xfed44f},
    {14, 31, 6, "BEAR'S DEN NATIVE CRAFTS", 's', 0, 0x6d3927, 0xffedbf, store},
    {15, 6.2f, 2, "MR. BURRITO", 'r', 'f', 0x81261e, 0xfbe393, market},
    {15, 8.33f, 2, "THAT DAVE GUY", 'r', 'f', 0xe8e4cf, 0x202327, market},
    {15, 20.7f, 5, "ED'S POUTINE", 'r', 'f', 0xce3930, 0xfef3cc}
  }};
}
