// Skyline's plan faces Hyde Park Road. The strip reads south to north in their photographs.
void Plaza::oakridge(std::vector<Plaza> &rows) {
  rows.push_back({OAKRIDGE, {-5950.52f, 612.06f}, 6, {
    {0, 5.6f, 11.2f, "GORDONS", 'j', 0, 0, 0x18243e},
    {0, 15.5f, 8.6f, "WORTLEY FLOWERS", 'G', 0, 0, 0x245735},
    {0, 22.65f, 5.7f, "GOOD HEALTH NATURALLY", 'g', 'g', 0, 0xb33127},
    {0, 28.35f, 5.7f, "PERFECTION NAILS & SPA", 'n', 0, 0, 0x95202c},
    {0, 34.1f, 5.8f, "CUTS ON DUNDAS", 'N', 'h', 0, 0x982437},
    {0, 40.25f, 6.5f, "RED MAPLE PIZZA", 'P', 'f', 0xc54227, 0xfff1cd},
    {0, 46.75f, 6.5f, "RED MAPLE LEAF", 'S', 0, 0, 0xb4342d},
    {0, 55.4f, 10.8f, "TWO RIVERS PET FOODS", 'S', 0, 0x1b232f, 0xf6f7fa},
    {0, 63.43f, 5.26f, "DUNDAS SUBS", 'D', 'f', 0, 0x645119},
    {0, 69.22f, 6.32f, "GOZEN", 'r', 'f', 0x344a85, 0xfaf8f0},
    {0, 74.89f, 5.02f, "OAKRIDGE BARBERS", 'n', 'h', 0, 0x322c26},
    {0, 80, 5.2f, "THAMES CLEANERS", 'S', 0, 0, 0x29456b},
    {5, 6, 12, "OAKRIDGE DENTAL CARE", 'x', 0, 0, 0x333847},
    {5, 20.85f, 17.7f, "WEST LONDON PET HOSPITAL", 'x', 0, 0, 0x235542}
  }});
  rows.push_back({OAK_BANK, {-5899.75f, 578.14f}, 6, {
    {0, 12.92f, 13, "RIDOUT STREET BANK", 'O', 0, 0x9e2634, 0xffdd84}
  }});
  rows.push_back({OAK_DRUGS, {-5883, 705.14f}, 10, {
    {2, 2.39f, 4.74f, "RIDOUT DRUGS", 'X', 'p', 0x128889, 0xf6fffc}
  }});
  // The departments trade at the supermarket doors.
  rows.push_back({OAK_MARKET, {-6020.67f, 802.08f}, 21, {
    {9, 67, 7.6f, "KILWORTH PHARMACY", 'X', 'p', 0x387568, 0xf7f5df},
    {9, 75.2f, 8.8f, "GIBBONS FOODS", 'G', 'g', 0x204a77, 0xfffaf2},
    {9, 83.4f, 7.6f, "SOHO TAPROOM", 'B', 'b', 0x723337, 0xfff7df},
    {6, 9.4f, 15, "WOODFIELD FITNESS", 'O', 0, 0x272934, 0xfddd5c}
  }});
}

// From the jeweller's corner, parallel to Hyde Park Road.
bool Plaza::oakridgeLot(float x, float z) {
  return (x > 2 && x < 48 && z > -79 && z < -4) || (x > 6 && x < 42 && z > 22 && z < 110) ||
         (x > -121 && x < -24 && z > -6 && z < 13) || (x > -158 && x < -27 && z > 133 && z < 152);
}
