#pragma once
// ---- opening hours as tools/city_hours.py put them into a pack: the real ones, or none at all ----
struct Week {
  std::vector<std::array<int, 2>> day[8];  // from Sunday, in minutes since midnight; an end after 1440 is on the next day. The last: public holidays
  bool feasts = false;                     // somebody says what holds on those; else they are days like any other
  explicit Week(const std::string &s);










  static bool holiday(int date);








  const std::vector<std::array<int, 2>> &on(int date) const;
  // When it closes, in minutes since midnight of that date; -1 when it is closed. m may lie days ahead.
  int till(int date, int m) const;










  int next(int date, int m) const;






  static std::string clock(int m);





  static const char *dayName(int w);



  std::string now(int date, float hour) const;







  static std::string times(const std::vector<std::array<int, 2>> &d);




  std::string all() const;










};
