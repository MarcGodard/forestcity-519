// Just enough JSON: what is missing or of another kind reads as nothing.
struct Js {
  enum Kind { NIL, NUM, STR, LIST, MAP } kind = NIL;
  double n = 0;
  std::string s;
  std::vector<std::pair<std::string, Js>> kids;
  const Js &operator[](const char *k) const {
    static const Js none;
    for (auto &q : kids)
      if (kind == MAP && q.first == k) return q.second;
    return none;
  }
  int i(int lo, int hi) const { return kind == NUM && n == n ? (int)std::max<double>(lo, std::min<double>(hi, n)) : lo; }
  static Js read(const std::string &t) {
    const char *p = t.c_str();
    return value(p, 0);
  }
  static std::string quote(const std::string &s) {
    std::string o = "\"";
    for (unsigned char c : s)
      if (c == '"' || c == '\\') o += '\\', o += (char)c;
      else if (c < 32) o += fmt("\\u%04x", c);
      else o += (char)c;
    return o + "\"";
  }

 private:
  static void skip(const char *&p) {
    while (*p && isspace((unsigned char)*p)) p++;
  }
  static std::string text(const char *&p) {
    std::string o;
    for (p++; *p && *p != '"'; p++) {
      if (*p != '\\') {
        o += *p;
        continue;
      }
      if (!*++p) break;
      if (*p == 'n') o += '\n';
      else if (*p == 't') o += '\t';
      else if (*p == 'u') {
        unsigned v = 0;
        for (int k = 0; k < 4 && isxdigit((unsigned char)p[1]); k++) v = v * 16 + (unsigned)(isdigit((unsigned char)p[1]) ? p[1] - '0' : (p[1] | 32) - 'a' + 10), p++;
        if (v < 128) o += (char)v;
        else if (v < 2048) o += (char)(192 | v >> 6), o += (char)(128 | (v & 63));
        else o += '?';
      } else o += *p;
    }
    if (*p) p++;
    return o;
  }
  static Js value(const char *&p, int deep) {
    Js v;
    skip(p);
    if (*p == '"') v.kind = STR, v.s = text(p);
    else if ((*p == '{' || *p == '[') && deep < 8) {
      const bool map = *p == '{';
      const char end = map ? '}' : ']';
      v.kind = map ? MAP : LIST;
      p++;
      for (skip(p); *p && *p != end; skip(p)) {
        std::string k;
        if (map) {
          if (*p != '"') return v;
          k = text(p);
          skip(p);
          if (*p != ':') return v;
          p++;
        }
        const char *was = p;
        v.kids.push_back({k, value(p, deep + 1)});
        skip(p);
        if (*p == ',') p++;
        else if (p == was) return v;
      }
      if (*p) p++;
    } else if (*p == '-' || isdigit((unsigned char)*p)) {
      char *e;
      v.kind = NUM, v.n = strtod(p, &e), p = e;
    } else
      while (isalpha((unsigned char)*p)) v.n = v.n || *p == 't', v.kind = NUM, p++;  // true, false, null
    return v;
  }
};
