#pragma once
// ---- the field of the speedway: twenty stock cars of the same kind, told
// apart by their paint. The paint is what a car carries over the wire, in saves
// and in replays, so it also says which number it has and what is written on
// it. Cars, colours, numbers and drivers are made up. Body: car_stock.inc ----
struct StockPaint {
  int no;
  unsigned col, two, ink;  // of the body, of the stripe low on its sides and
                           // over the hood, of the number
  const char *who, *board; // driver, and whose name is on the quarter panel
  float skill;             // 0..1, see racing.h
};
static constexpr int STOCKS = 25; // the first 19 race, then the house car, then
                                  // number 1 of tale_oval.h in its five coats
extern const StockPaint RACER[STOCKS];
static constexpr int STOCK_RENT = 19;
vec3 stockPaint(int i);
int stockOf(vec3 col);

extern vec4 stockNo[STOCKS], stockBoard[STOCKS], stockWho[STOCKS], stockTape;
void paintStock(Atlas &A);
