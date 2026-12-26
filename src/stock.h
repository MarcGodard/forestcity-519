// ---- the field of the speedway: twenty stock cars of the same kind, told apart by their paint. The paint is what a car carries over the wire, in saves and in
// replays, so it also says which number it has and what is written on it. Cars, colours, numbers and drivers are made up. Body: car_stock.inc ----
struct StockPaint {
  int no;
  unsigned col, two, ink;   // of the body, of the stripe low on its sides and over the hood, of the number
  const char *who, *board;  // driver, and whose name is on the quarter panel
  float skill;              // 0..1, see racing.h
};
static constexpr int STOCKS = 25;  // the first 19 race, then the house car, then number 1 of tale_oval.h in its five coats
static const StockPaint RACER[STOCKS] = {{27, 0xc8241f, 0xf2f0ea, 0xf6f4ee, "R. Haverkamp", "BANKED TURN TIRE", .93f},   {8, 0x1d4fa3, 0xf0c22c, 0xf4d23c, "D. Pinnegar", "LOBO GRAVEL", .97f},
                                         {41, 0x17181b, 0x59d06a, 0x6be07c, "T. Olmsted", "GROOVE 98", .90f},            {5, 0xf1efe8, 0x1c3f8c, 0x1a1b1e, "J. Vandersar", "HALF MILE WELDING", .95f},
                                         {63, 0xe9b71d, 0x17181b, 0x17181b, "K. Brisbois", "KILWORTH TOWING", .84f},     {19, 0x14694a, 0xe9e6da, 0xf4f1e6, "M. Tuckey", "THREE WIDE RADIATORS", .88f},
                                         {72, 0xe0641a, 0x1b1c1f, 0xf6f4ee, "P. Szabo", "LOOSE NUT GARAGE", .81f},       {3, 0x7d8a94, 0xc4231e, 0xc4231e, "L. Forsythe", "SECOND GROOVE COFFEE", .92f},
                                         {90, 0x5b2a7c, 0xf0eee8, 0xf4f2ea, "A. Dekker", "RIVER FRIES", .78f},           {14, 0x57b4dc, 0x18305c, 0x16294e, "S. Munro", "KOMOKA COLLISION", .86f},
                                         {36, 0xf4f2ec, 0xd8541c, 0xd8541c, "B. Gillies", "THAMES RADIATOR", .83f},      {88, 0x2a2d31, 0xe03a8c, 0xf05aa4, "C. Trudell", "PINK SLIP PAYROLL", .89f},
                                         {11, 0xa61c22, 0x15161a, 0xf0c63a, "W. Akins", "ARVA FEED", .80f},              {52, 0x27a06c, 0x17181b, 0xf6f4ee, "E. Lucas", "GIDEON SOD", .75f},
                                         {77, 0x162a55, 0xe4552a, 0xf6f4ee, "N. Harasym", "NIGHT SHIFT ELECTRIC", .87f}, {24, 0xd9cfb2, 0x7a2222, 0x7a2222, "G. Whitlock", "OLD MILL FLOORS", .73f},
                                         {66, 0x8bbf2c, 0x1b1c1f, 0x1b1c1f, "O. Reyes", "DELAWARE DRAINS", .79f},        {7, 0x3a78c8, 0xf2f0ea, 0xf6f4ee, "H. Campeau", "CATFISH CREEK BAIT", .85f},
                                         {31, 0x6a3b22, 0xe8c46a, 0xf0d488, "V. Santos", "MOUNT BRYDGES BRICK", .77f},   {50, 0xb9bdc0, 0x2154a8, 0x2154a8, "THE HOUSE CAR", "RENTED BY THE NIGHT", .0f},
                                         {1, 0x6f4a33, 0x54392a, 0x9a7c5e, "HUBERT", "", .0f},                           {1, 0x8b8e90, 0x6a6d70, 0x1a1b1e, "LEFTS ONLY", "YOUR NAME HERE", .0f},
                                         {1, 0x2f7a3a, 0xe8e4d4, 0xf4f1e6, "LEFTS ONLY", "WOODHULL TURF", .0f},          {1, 0xf0c419, 0x17181b, 0x17181b, "LEFTS ONLY", "MAUDE TOWS", .0f},
                                         {1, 0xd8c8a4, 0x5a3420, 0x5a3420, "LEFTS ONLY", "THIRD CUP COFFEE", .0f}};
static constexpr int STOCK_RENT = 19;
static inline vec3 stockPaint(int i) { return {(RACER[i].col >> 16 & 255) / 255.f, (RACER[i].col >> 8 & 255) / 255.f, (RACER[i].col & 255) / 255.f}; }
static inline int stockOf(vec3 col) {  // which of them wears it; any other paint is that of the house car
  for (int i = 0; i < STOCKS; i++)
    if (len(col - stockPaint(i)) < .004f) return i;
  return STOCK_RENT;
}
static vec4 stockNo[STOCKS], stockBoard[STOCKS], stockWho[STOCKS], stockTape;
static void paintStock(Atlas &A) {  // with the other prints for vehicles
  for (int i = 0; i < STOCKS; i++) {
    const StockPaint &q = RACER[i];
    const unsigned body = q.col, dark = (body >> 16 & 255) + (body >> 8 & 255) + (body & 255) > 380 ? 0xf6f4ee : 0x101114;
    stockNo[i] = A.add(230, 180, [&](Paint &p) { p.text(std::to_string(q.no).c_str(), F_HELV, 190, 115, 90, q.ink, 214, 0, q.ink == 0xf6f4ee || q.ink == 0xf4f2ea ? 0x101114 : dark == q.ink ? 0x101114 : dark, 9, .06f); });
    stockBoard[i] = A.add(420, 60, [&](Paint &p) { p.text(q.board, F_COND, 54, 210, 30, q.ink, 410); });
    stockWho[i] = A.add(240, 30, [&](Paint &p) { p.text(q.who, F_COND, 27, 120, 15, q.ink, 232); });
  }
  stockTape = A.add(300, 150, [](Paint &p) {  // small stickers behind the front wheel, of nobody
    const unsigned c[] = {0xe8e6dc, 0xc8281e, 0x1d4a9c, 0xf0c22c, 0x17181b, 0x2a8a50};
    const char *w[] = {"RIMCO", "FAST OIL", "PLUGS", "BELT CO", "GASKET", "SHOCKS", "BOLT IT", "HOSE", "PISTON", "FILTER", "CLUTCH", "GEARS"};
    for (int i = 0; i < 12; i++) {
      const float x = i % 3 * 98 + 4, y = i / 3 * 36 + 4;
      p.fill(c[(i * 5 + i / 3) % 6], x, y, 92, 32);
      p.text(w[i], F_COND, 24, x + 46, y + 16, (i * 5 + i / 3) % 6 == 0 || (i * 5 + i / 3) % 6 == 3 ? 0x17181b : 0xf2f0ea, 86);
    }
  });
}
