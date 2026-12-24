// ---- opening hours as tools/city_hours.py put them into a pack: the real ones, or none at all ----
struct Week {
  std::vector<std::array<int, 2>> day[8];  // from Sunday, in minutes since midnight; an end after 1440 is on the next day. The last: public holidays
  bool feasts = false;                     // somebody says what holds on those; else they are days like any other
  explicit Week(const std::string &s) {  // "540-1020,1080-1320;;...;-"
    size_t a = 0;
    for (auto &d : day) {
      const size_t e = std::min(s.find(';', a), s.size());
      int from, to;
      if (&d == day + 7) feasts = s.substr(std::min(a, s.size()), e - std::min(a, s.size())) != "-" && a <= s.size();
      for (size_t i = a; i < e; i = std::min(s.find(',', i), e) + 1)
        if (sscanf(s.c_str() + i, "%d-%d", &from, &to) == 2 && from >= 0 && from < to && from < 1440 && to <= from + 1440) d.push_back({from, to});
      a = e + 1;
    }
  }
  static bool holiday(int date) {  // of Ontario
    int y, m, d;
    Env::dateOf(date, y, m, d);
    const bool mon = Env::weekday(date) == 1;
    const int a = y % 19, b = y / 100, c = y % 100, h = (19 * a + b - b / 4 - (b - (b + 8) / 25 + 1) / 3 + 15) % 30, l = (32 + 2 * (b % 4) + 2 * (c / 4) - h - c % 4) % 7, q = (a + 11 * h + 22 * l) / 451,
              e = h + l - 7 * q + 114;  // Easter Sunday, after Meeus
    return (m == 1 && d == 1) || (m == 2 && mon && d > 14 && d < 22) || date == Env::dayOf(y, e / 31, e % 31 + 1) - 2 || (m == 5 && mon && d > 17 && d < 25) || (m == 7 && d == 1) || (m == 9 && mon && d < 8) ||
           (m == 10 && mon && d > 7 && d < 15) || (m == 12 && (d == 25 || d == 26));
  }
  const std::vector<std::array<int, 2>> &on(int date) const { return day[feasts && holiday(date) ? 7 : Env::weekday(date)]; }
  // When it closes, in minutes since midnight of that date; -1 when it is closed. m may lie days ahead.
  int till(int date, int m) const {
    int end = -1;
    for (bool more = true; more && end < 7 * 1440;) {  // on into the next day where one span meets another
      more = false;
      const int t = end < 0 ? m : end, now = t / 1440;
      for (int k = now - 1; k <= now; k++)
        for (auto &s : on(date + k))
          if (t >= s[0] + k * 1440 && t < s[1] + k * 1440) end = std::max(end, s[1] + k * 1440), more = true;
    }
    return end;
  }
  int next(int date, int m) const {  // when it opens again, likewise; -1 not within a week
    int o = -1;
    for (int k = 0; k < 9 && o < 0; k++)
      for (auto &s : on(date + k))
        if (const int t = s[0] + k * 1440; t > m && (o < 0 || t < o)) o = t;
    return o;
  }
  static std::string clock(int m) {
    m %= 1440;
    if (m % 720 == 0) return m ? "noon" : "midnight";
    const int h = (m / 60 + 11) % 12 + 1;
    return std::to_string(h) + (m % 60 ? (m % 60 < 10 ? ":0" : ":") + std::to_string(m % 60) : "") + (m < 720 ? " AM" : " PM");
  }
  static const char *dayName(int w) {
    static const char *N[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    return N[w];
  }
  std::string now(int date, float hour) const {  // "Open until 9 PM", "Closed. Opens Monday at 9 AM"
    const int m = (int)(hour * 60), t = till(date, m);
    if (t >= 7 * 1440) return "Open 24 hours";
    if (t >= 0) return "Open until " + (t - m >= 1440 ? std::string(dayName(Env::weekday(date + (t - 1) / 1440))) + " at " : std::string()) + clock(t);
    const int o = next(date, m);
    if (o < 0) return "Closed";
    return std::string("Closed. Opens ") + (o < 1440 ? "" : o < 2880 ? "tomorrow " : std::string(dayName(Env::weekday(date + o / 1440))) + " ") + "at " + clock(o);
  }
  static std::string times(const std::vector<std::array<int, 2>> &d) {
    std::string o = d.empty() ? " closed" : "";
    for (size_t k = 0; k < d.size(); k++) o += k ? " and " : " ", o += d[k][1] - d[k][0] == 1440 ? std::string("24 hours") : clock(d[k][0]) + " to " + clock(d[k][1]);
    return o;
  }
  std::string all() const {  // "Mon to Fri 9 AM to 9 PM, Sat 9 AM to 6 PM, Sun closed", as on the door
    std::string o;
    for (int i = 0, j; i < 7; i = j) {
      const auto &d = day[(i + 1) % 7];
      for (j = i + 1; j < 7 && day[(j + 1) % 7] == d; j++) {}
      const auto brief = [](int k) { return std::string(dayName((k + 1) % 7)).substr(0, 3); };
      o += (o.empty() ? "" : ", ") + (j - i == 7 ? std::string("Every day") : brief(i) + (j - i > 1 ? (j - i > 2 ? " to " : " and ") + brief(j - 1) : ""));
      o += times(d);
    }
    return o + (feasts ? ", holidays" + times(day[7]) : "");
  }
};
