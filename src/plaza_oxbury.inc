// Oxbury Centre, Westdell leasing plan and Oxford Street photographs, 2026.
// The short passages beside the pharmacy trade at their outside doors.
void Plaza::oxbury(std::vector<Plaza> &rows) {
  // An older pack puts a bank and a restaurant on the gym's raised sign tower.
  rows.push_back({OX_PANEL, {3110.53f, -2578.91f}, 4, {}});
  rows.push_back({OXBURY, {3053.22f, -2551.77f}, 29, {
    {10, 54.91f, 10, "MIDDLESEX FOODS", 'G', 'g', 0x196943, 0xffdc51},
    {8, 4.98f, 7.4f, "OXBURY PHARMACY", 'x', 'p', 0x40434b, 0xf6f3ed},
    {6, 6.31f, 3.9f, "DIAMOND NAILS", 'n', 0, 0x29252e, 0xff555c},
    {5, 3.42f, 6.3f, "FORKS PHONE CO.", 'E', 0, 0xbd4e20, 0xf9f9ed},
    {5, 12.44f, 10.9f, "OLD COURTHOUSE SERVICES", 'O', 0, 0x181822, 0xf4f5ed},
    {5, 22.84f, 7.2f, "EAST END PIZZA", 'P', 'f', 0x211c23, 0xff585c},
    {3, 6.66f, 11.9f, "OXBURY BARBER SHOP", 'n', 'h', 0xada9a6, 0x231e24},
    {2, 3.18f, 6.23f, "BUFF BRICK NOODLE HOUSE", 'R', 'f', 0x17151b, 0xfc4540},
    {1, 7.03f, 13.7f, "TALBOT INDIAN KITCHEN", 'R', 'f', 0x4d505b, 0xffdb94},
    {1, 18.14f, 8.1f, "WORTLEY VAPOUR", 'S', 0, 0x1c2027, 0xebf2ff},
    {1, 49.73f, 6.9f, "MEDWAY FITNESS", 'O', 0, 0x414151, 0xdb6caa},
    {1, 66.24f, 22, "LOONIE LANE", 'G', 'g', 0x2c4a3c, 0xecd83c},
    {1, 82, 8.8f, "RED MAPLE LEAF", 'S', 0, 0xf0f1ee, 0xa83f43},
    {1, 91.2f, 9.4f, "RIDOUT HEARING", 'O', 0, 0xe9eaed, 0x254175}
  }});
}

// Along Oxford and down the Mornington side, measured from the noodle shop.
bool Plaza::oxburyLot(float x, float z) {
  return (x > -134 && x < 127 && z > -64 && z < 13) || (x > -132 && x < -92 && z > 0 && z < 88);
}
