// Just enough JSON: what is missing or of another kind reads as nothing.
struct Js {
  enum Kind { NIL, NUM, STR, LIST, MAP } kind = NIL;
  bool boolean = false, literal = false;  // Keep the old numeric reading of true, false and null for callers that want it.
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
  // line: where a typing mistake made it stop, from 1, or 0. What was read until there is still in it.
  static Js read(const std::string &t, int *line = nullptr) {
    const char *p = t.c_str(), *bad = nullptr;
    if (!t.compare(0, 3, "\xef\xbb\xbf")) p += 3;  // the mark some editors put first
    const Js v = value(p, 0, bad);
    skip(p);
    if (!bad && (*p || v.kind == NIL)) bad = p;
    if (line) *line = bad ? 1 + (int)std::count(t.c_str(), bad, '\n') : 0;
    return v;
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
  static std::string text(const char *&p, const char *&bad) {
    const char *const from = p;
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
    else if (!bad) bad = from;
    return o;
  }
  static Js value(const char *&p, int deep, const char *&bad) {
    Js v;
    skip(p);
    if (*p == '"') v.kind = STR, v.s = text(p, bad);
    else if ((*p == '{' || *p == '[') && deep < 8) {
      const bool map = *p == '{';
      const char end = map ? '}' : ']';
      v.kind = map ? MAP : LIST;
      p++;
      for (skip(p); *p && *p != end; skip(p)) {
        std::string k;
        if (map) {
          if (*p != '"') return bad = bad ? bad : p, v;
          k = text(p, bad);
          skip(p);
          if (*p != ':') return bad = bad ? bad : p, v;
          p++;
        }
        const char *was = p;
        v.kids.push_back({k, value(p, deep + 1, bad)});
        skip(p);
        if (*p == ',') p++;
        else if (p == was) return bad = bad ? bad : p, v;
        else if (*p != end && !bad) bad = p;  // no comma: reads on all the same
      }
      if (*p) p++;
      else if (!bad) bad = p;
    } else if (*p == '-' || isdigit((unsigned char)*p)) {
      char *e;
      v.kind = NUM, v.n = strtod(p, &e), p = e;
    } else {
      const char *from = p;
      while (isalpha((unsigned char)*p)) v.literal = true, v.n = v.n || *p == 't', v.kind = NUM, p++;
      v.boolean = (p-from == 4 && !memcmp(from,"true",4)) || (p-from == 5 && !memcmp(from,"false",5));
      if (!v.boolean && !(p-from == 4 && !memcmp(from,"null",4)) && !bad) bad = from;
    }
    return v;
  }
};
