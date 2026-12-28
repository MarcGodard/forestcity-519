#pragma once
// Just enough JSON: what is missing or of another kind reads as nothing.
struct Js {
  enum Kind { NIL, NUM, STR, LIST, MAP } kind = NIL;
  double n = 0;
  std::string s;
  std::vector<std::pair<std::string, Js>> kids;
  const Js &operator[](const char *k) const;





  int i(int lo, int hi) const;
  // line: where a typing mistake made it stop, from 1, or 0. What was read until there is still in it.
  static Js read(const std::string &t, int *line = nullptr);








  static std::string quote(const std::string &s);








 private:
  static void skip(const char *&p);


  static std::string text(const char *&p, const char *&bad);






















  static Js value(const char *&p, int deep, const char *&bad);

































};
