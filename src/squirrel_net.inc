// The only way out of a private stash is an explicit request to post one run.
struct Contest {
  struct Card {
    int id = 0, day = 0, points = 0, mode = 0, x = 0, z = 0, length = 0, links = 0, likes = 0;
    bool mine = false, approved = false, winner = false, liked = false;
    std::string name, title, place;
  };
  std::vector<Card> rows;
  std::string account, pending, done, error, which;
  int page = 0, today = 0, day = 0, id = 0, target = 0;
  std::string requested;
  int seq = 0;
  bool wantShare = false, wantName = false, wantLike = false;
  int wantDay = 0, wantPage = 0;
  double sent = 0;
  bool ready = false, sharing = false, named = false, more = false;
  Squirrel::Clip film;
  bool on() const { return ready && net.on() && account == net.who; }
  bool busy() const { return !pending.empty(); }
  void finish(const std::string &why = "") {
    done = pending;
    pending.clear();
    error = why;
  }
  void tick() {
    if (busy() && (!on() || net.clock-sent > 10)) finish("Lost the line. Try again.");
  }
  const Card *card(int no) const {
    for (auto &r : rows) if (r.id == no) return &r;
    return nullptr;
  }
  bool request(const char *action,int no = 0,const std::string &args = "",const std::string *tape = nullptr) {
    if (busy() || !on()) return false;
    pending = action;
    sent = net.clock;
    done.clear(), error.clear();
    target = no;
    // A late reply after a timeout cannot finish the next request.
    seq = seq == 2147483647 ? 1 : seq+1;
    Packer out;
    if (tape) out.u8(6), out.u8(named ? 3 : 1), out.u32(seq), out.s += *tape;
    else out.s = fmt("{\"t\":\"squirrel\",\"do\":\"%s\",\"seq\":%d,\"id\":%d%s}",action,seq,no,args.c_str());
    if (!net.wire.send(!tape,std::move(out.s))) finish("Busy line. Try again.");
    return true;
  }
  bool settings(bool share, bool name) {
    if (busy()) return false;
    wantShare = share, wantName = name;
    return request("settings",0,fmt(",\"sharing\":%s,\"named\":%s",share?"true":"false",name?"true":"false"));
  }
  bool list(const std::string &what, int d = 0, int n = 0) {
    if (busy()) return false;
    requested = what, wantDay = d, wantPage = n;
    return request("list",0,fmt(",\"which\":%s,\"day\":%d,\"page\":%d",Js::quote(what).c_str(),d,n));
  }
  bool watch(int no) {
    if (!card(no) || busy()) return false;
    film = {};
    return request("watch",no);
  }
  bool like(int no, bool yes) {
    if (busy()) return false;
    wantLike = yes;
    return request("like",no,yes ? ",\"on\":true" : ",\"on\":false");
  }
  bool remove(int no) { return request("remove",no); }
  int seconds(const Squirrel::Clip &c) const {
    if (!on() || !c.online || c.find.score < StuntScore::POST || c.find.tick < 0 ||
        squirrel.folder != "squirrel/online."+account || c.find.tape.size() < 113) return 0;
    Unpacker u(c.find.tape.data()+7,4);
    uint32_t age = (uint32_t)(uint64_t)(net.clock*1000)-u.u32();
    return age < 119000 ? 119-(int)(age/1000) : 0;
  }
  bool recent(const Squirrel::Clip &c) const { return seconds(c) > 0; }
  bool post(const Squirrel::Clip &c) {
    if (!sharing || c.sent || !recent(c)) return false;
    return request("post",0,"",&c.find.tape);
  }
  static bool number(const Js &v,int lo,int hi) {
    return v.kind == Js::NUM && !v.literal && v.n >= lo && v.n <= hi && v.n == floor(v.n);
  }
  static bool flag(const Js &v) { return v.kind == Js::NUM && v.literal && v.boolean; }
  static bool yes(const Js &v) { return flag(v) && v.n == 1; }
  static std::string text(const Js &v,int n) {
    if (v.kind != Js::STR || v.s.size() > (size_t)n) return "";
    for (size_t i = 0; i < v.s.size(); i++) {
      auto c = (unsigned char)v.s[i];
      if (c >= 32 && c < 127) continue;
      if ((c != 194 && c != 195) || ++i >= v.s.size()) return "";
      auto d = (unsigned char)v.s[i];
      if (d < (c == 194 ? 161 : 128) || d > 191) return "";
    }
    return v.s;
  }
  bool show(const Js &m) {
    auto &l = m["l"];
    auto what = m["which"].s;
    if ((what != "day" && what != "mine" && what != "best") || l.kind != Js::LIST || l.kids.size() > 12 ||
        !number(m["page"],0,10) || !number(m["today"],10957,47482) || !number(m["day"],10957,47482)) return false;
    if (!flag(m["more"]) || (yes(m["more"]) && (l.kids.size() != 12 || wantPage >= 10))) return false;
    if (what != requested || m["page"].n != wantPage || m["day"].n != (wantDay ? wantDay : m["today"].n) ||
        m["day"].n > m["today"].n || m["day"].n <= m["today"].n-14) return false;
    std::vector<Card> all;
    for (auto &v : l.kids) {
      const Js &q = v.second;
      if (!number(q["id"],1,2147483647) || !number(q["day"],10957,47482) || !number(q["points"],StuntScore::POST,99999) ||
          !number(q["mode"],0,3) || !number(q["length"],10,80) || !number(q["links"],1,64) || !number(q["likes"],0,1000000) ||
          !number(q["x"],-16128,12032) || !number(q["z"],-10496,17920)) return false;
      for (auto k : {"mine","approved","winner","liked"}) if (!number(q[k],0,1)) return false;
      Card r;
      r.id = (int)q["id"].n, r.day = (int)q["day"].n, r.points = (int)q["points"].n;
      r.mode = (int)q["mode"].n, r.length = (int)q["length"].n, r.links = (int)q["links"].n, r.likes = (int)q["likes"].n;
      r.mine = q["mine"].n, r.approved = q["approved"].n, r.winner = q["winner"].n, r.liked = q["liked"].n;
      r.name = text(q["name"],48), r.title = text(q["title"],28);
      r.x = (int)q["x"].n, r.z = (int)q["z"].n;
      r.place = districtName(districtAt({(float)r.x,0,(float)r.z}));
      if (r.day > m["today"].n || r.day <= m["today"].n-14 || (what == "day" && r.day != m["day"].n) ||
          (what == "best" && !r.winner) || (!r.approved && (what != "mine" || r.winner || r.likes))) return false;
      if (q["name"].kind != Js::STR || q["name"].s.size() > 80 ||
          (r.liked && (r.mine || !r.likes)) || (r.winner && !r.approved)) return false;
      if (r.title.empty() || (!r.approved && !r.mine) || (what == "mine" && !r.mine)) return false;
      for (auto &prev : all) if (r.id == prev.id || (r.winner && prev.winner && r.day == prev.day)) return false;
      all.push_back(r);
    }
    rows = std::move(all), page = (int)m["page"].n, more = yes(m["more"]), which = what;
    day = (int)m["day"].n, today = (int)m["today"].n;
    return true;
  }
  void reply(const Js &m);
  void receive(const std::string &data);
};
static Contest contest;

void Net::acorn(const Js &m) {
  auto &c = contest;
  if (m["t"].s == "welcome") {
    c = {};
    c.account = m["who"].s;
    c.ready = known(c.account) && Contest::number(m["squirrel"],1,1) &&
              Contest::flag(m["sharing"]) && Contest::flag(m["named"]);
    c.sharing = Contest::yes(m["sharing"]), c.named = Contest::yes(m["named"]);
    return;
  }
  if (c.on()) c.reply(m);
}

void Contest::reply(const Js &m) {
  if (!busy() || m["do"].s != pending || !number(m["seq"],seq,seq)) return;
  const char *bad = "Bad reply from Squirrel.";
  if (m["error"].kind != Js::NIL) {
    auto why = text(m["error"],60);
    return finish(why.empty() ? bad : why);
  }
  if (pending == "settings") {
    if (!flag(m["sharing"]) || !flag(m["named"]) || yes(m["sharing"]) != wantShare || yes(m["named"]) != wantName)
      return finish(bad);
    sharing = wantShare, named = wantName;
  } else if (pending == "list") {
    if (!show(m)) return finish(bad);
  } else {
    if (!number(m["id"],1,2147483647) || (target && m["id"].n != target)) return finish(bad);
    if (pending == "like") {
      auto a = card(target);
      if (!a || a->mine || !a->approved || a->day != today || !number(m["winner"],0,1) ||
          !number(m["likes"],wantLike ? 1 : 0,1000000) || !number(m["liked"],wantLike,wantLike)) return finish(bad);
      for (auto &r : rows) {
        if (r.id == target) r.likes = (int)m["likes"].n, r.liked = wantLike, r.winner = m["winner"].n;
        else if (m["winner"].n && r.day == today) r.winner = false;
      }
    } else if (pending != "post" && pending != "remove") return finish(bad);
    id = (int)m["id"].n;
  }
  finish();
}

void Net::acorn(const std::string &data) {
  if (contest.on()) contest.receive(data);
}

void Contest::receive(const std::string &data) {
  if (pending != "watch" || data.size() < 9 || data.size() > ClipTape::Pocket::LIMIT+9 || data[0] != 6) return;
  Unpacker r(data.data()+1,8);
  if (r.u32() != (unsigned)target || r.u32() != (unsigned)seq) return;
  const auto *a = card(target);
  Squirrel::Clip next;
  if (!a || !next.read(data.substr(9),a->day,true,a->x,a->z) || next.find.score != a->points || next.find.title != a->title ||
      next.length != a->length || next.links != a->links || (unsigned char)data[14] != a->mode)
    return finish("Bad recording. Skipped.");
  film = std::move(next);
  finish();
}
