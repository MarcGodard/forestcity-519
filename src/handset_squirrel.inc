// The phone supplies the pointer, keys, wheel and pad. Keep a row for each target.
struct SquirrelPage : SquirrelArt {
  using Clip = Squirrel::Clip;
  using Card = Contest::Card;
  enum Page { ROOT, STASH, DAYS, DETAIL, REMOVE, RULES, HUB, FEED, ENTRY, DOWN, PREFS, OFFER, SENT } page = ROOT, from = ROOT;
  enum Action { KEEP, OPEN, SHOW, PRIZES, INFO, FILMS, PLAY, FORGET, CONFIRM, BACK,
                CITY, TODAY, BEST, MINE, SETUP, SHARE, NAME, SEND, REVIEW, POST, VIEW, GET, LIKE,
                TAKE, PULL, MORE, PREV, OLDER, NEWER, ROOM };
  static constexpr unsigned plum = 0x3d2b3d, rust = 0x9d371e, pea = 0xb4e7ce;
  int slot = -1, chosen = 0, entry = 0, row = 0, tab = 0, scroll = 0;
  bool room = false, refresh = false, watch = false, online = false, waiting = false, offering = false;
  static bool on() { return !gigs.row.empty() && gigs.row[0].does == Gigs::NUTS; }
  static bool newOne() { return stunts.recent.tick >= 0; }
  static bool justNow() { return newOne() && recd.count-stunts.recent.tick < 1440; }
  bool gallery() const { return page == STASH || page == DAYS; }
  const std::vector<int> &list() const { return page == DAYS ? squirrel.leaders : squirrel.slots; }
  const Clip *feature() const {
    if (page == ENTRY) return contest.on() && contest.card(entry) ? &contest.film : nullptr;
    // Sharing settings must keep the selected entry even if an older clip ranks higher.
    if (page == DETAIL || page == REMOVE || page == OFFER || (page == PREFS && offering))
      return &squirrel.local[slot];
    if (!squirrel.fresh.find.tape.empty()) return &squirrel.fresh;
    if (!squirrel.order.empty()) return &squirrel.local[squirrel.order.front()];
    return nullptr;
  }
  bool prize() const {
    if (page == ENTRY) return contest.card(entry) && contest.card(entry)->winner;
    return page == ROOT || squirrel.winner(slot);
  }
  static void add(int a, std::string title) { gigs.row.push_back({Gigs::NUTS,std::move(title),nullptr,a}); }
  void show(Page next, int focus = 0) {
    page = next;
    gigs.title = "Squirrel";
    gigs.row.clear();
    if (page == ROOT) {
      if (feature()) {
        if (feature() == &squirrel.fresh) {
          if (squirrel.vacant() < 0) add(ROOM,"Make room in stash");
          else add(KEEP,"Stash this clip");
        }
        else add(OPEN,"Your latest best");
      }
      if (online) add(CITY,"Stunt of the Day");
      add(SHOW,"My stash");
      add(PRIZES,online ? "My daily bests" : "Golden Acorns");
      add(INFO,"How it works");
      add(FILMS,"Video clips");
    } else if (gallery()) {
      for (int i : list()) add(OPEN,squirrel.broken[i] ? "Unreadable clip" : squirrel.local[i].find.title);
      if (list().empty()) add(BACK,"Back to Squirrel");
    } else if (page == DETAIL) {
      add(PLAY,"Watch replay");
      if (online && contest.recent(*feature()) && !feature()->sent) add(SEND,"Enter daily contest");
      add(FORGET,"Remove from stash");
    } else if (page == REMOVE || page == DOWN) {
      add(BACK,"Keep it");
      if (page == REMOVE) add(CONFIRM,"Yes, remove it");
      else add(PULL,"Yes, take it down");
    } else if (page == HUB) {
      add(TODAY,"Today's stunts");
      add(BEST,"Golden Acorns");
      add(MINE,"My posts");
      add(SETUP,"Sharing");
    } else if (page == FEED) {
      for (auto &r : contest.rows) add(VIEW,r.title);
      if (contest.more) add(MORE,"Next page");
      if (contest.page) add(PREV,"Previous page");
      if (contest.which == "day") {
        if (contest.day < contest.today) add(NEWER,"Next day");
        if (contest.day > contest.today-13) add(OLDER,"Previous day");
      }
      if (gigs.row.empty()) add(BACK,"Back to contest");
    } else if (page == ENTRY) {
      if (auto r = contest.card(entry)) {
        add(GET,"Watch replay");
        if (r->mine) add(TAKE,"Take down");
        else if (r->day == contest.today) add(LIKE,r->liked ? "Unlike" : "Like");
      } else add(BACK,"Back to contest");
    } else if (page == PREFS) {
      add(SHARE,"Sharing");
      add(NAME,"Show my name");
      if (offering && contest.sharing) add(REVIEW,"Review entry");
      else add(BACK,"Done");
    } else if (page == OFFER) {
      add(POST,"Send for review");
      add(SETUP,"Change sharing");
    } else if (page == SENT) {
      add(MINE,"My posts");
      add(BACK,"Back to stash");
    } else add(BACK,"Back to Squirrel");
    gigs.at = std::clamp(focus,0,(int)gigs.row.size()-1);
    scroll = std::max(0,(int)gigs.at-4);
    gigs.pageT = 0;
  }
  void open() {
    room = refresh = watch = waiting = offering = false;
    online = contest.on() && gTown.on && gTown.file == "london-on";
    squirrel.begin();
    show(ROOT);
  }
  void reply() {
    waiting = false;
    if (!contest.error.empty()) {
      if (page == FEED) refresh = false;
      squirrel.note = contest.error;
      return;
    }
    if (contest.done == "list") {
      int focus = 0;
      if (refresh) {
        focus = row;
        for (int i = 0; i < (int)contest.rows.size(); i++) if (contest.rows[i].id == entry) focus = i;
        refresh = false;
      }
      show(FEED,focus);
    }
    if (contest.done == "like") refresh = true, show(ENTRY,1);
    if (contest.done == "watch" && page == ENTRY) watch = true;
    if (contest.done == "post") squirrel.local[slot].sent = true, show(SENT);
    if (contest.done == "settings") show(PREFS,(int)gigs.at);
    if (contest.done == "remove") {
      contest.film = {};
      show(HUB,2);
      waiting = contest.list("mine");
    }
  }
  void step() {
    contest.tick();
    if (on() && online && !contest.on()) {
      gigs.row.clear();
      waiting = watch = false;
    }
    if (on() && waiting && !contest.busy()) reply();
    if (on() && squirrel.reading()) {
      squirrel.scan();
      if (!squirrel.reading()) show(ROOT);
    }
    if (squirrel.finish() && on()) {
      if (squirrel.erase && room) room = false, show(ROOT);
      else if (squirrel.erase) show(from == DAYS ? DAYS : STASH,chosen);
      else {
        slot = squirrel.pending;
        from = STASH;
        auto &all = squirrel.order;
        chosen = (int)(std::find(all.begin(),all.end(),slot)-all.begin());
        show(DETAIL);
      }
    }
    // Keep the row under the pointer in place until it reaches an edge.
    if (on() && grid()) scroll = std::clamp(scroll,(int)gigs.at-4,(int)gigs.at);
  }
  void back() {
    switch (page) {
    case ROOT: gigs.row.clear(); break;
    case REMOVE: if (squirrel.broken[slot]) show(STASH,chosen); else show(DETAIL); break;
    case OFFER: show(DETAIL); break;
    case STASH: room = false; show(ROOT); break;
    case DETAIL: show(from,chosen); break;
    case SENT: show(STASH,chosen); break;
    case PREFS: if (offering) show(DETAIL); else show(HUB,3); break;
    case DOWN: show(ENTRY); break;
    case ENTRY:
      show(FEED,row);
      if (refresh) waiting = contest.list(contest.which,contest.day,contest.page);
      break;
    case FEED: show(HUB,tab); break;
    case HUB: show(ROOT,feature() ? 1 : 0); break;
    default: show(ROOT);
    }
  }
  void choose(bool leave, int &launch) {
    squirrel.note.clear();
    bool busy = squirrel.busy() || squirrel.reading() || waiting || (online && contest.busy());
    if (leave) {
      if (busy) gigs.row.clear(), waiting = watch = false;
      else back();
      return;
    }
    if (busy || (online && !contest.on())) return;
    int action = gigs.row[gigs.at].item;
    if (action == KEEP) squirrel.change(squirrel.vacant(),false);
    if (action == ROOM) room = true, show(STASH,Squirrel::ROOM-1);
    if (action == OPEN) {
      chosen = (int)gigs.at, from = page;
      slot = gallery() ? list()[chosen] : squirrel.order.front();
      show(squirrel.broken[slot] ? REMOVE : DETAIL);
    }
    if (action == SHOW) show(STASH);
    if (action == PRIZES) show(DAYS);
    if (action == INFO) show(RULES);
    if (action == FILMS) gigs.row.clear(), launch = Gigs::FILMS;
    if (action == PLAY) watch = true;
    if (action == FORGET) show(REMOVE);
    if (action == CONFIRM) squirrel.change(slot,true);
    if (action == BACK) back();
    if (action == CITY) show(HUB);
    if (action == SEND || action == REVIEW) {
      if (contest.recent(*feature())) offering = true, show(contest.sharing ? OFFER : PREFS);
      else show(DETAIL), squirrel.note = "Entry closed. Still in your stash.";
    }
    if (action == SETUP) offering = page == OFFER, show(PREFS);
    if (action == SHARE) waiting = contest.settings(!contest.sharing,contest.named);
    if (action == NAME) waiting = contest.settings(contest.sharing,!contest.named);
    if (action == POST) {
      waiting = contest.post(*feature());
      if (!waiting) show(DETAIL), squirrel.note = "Entry closed. Still in your stash.";
    }
    if (action == TODAY || action == MINE || action == BEST) {
      tab = action == TODAY ? 0 : action == BEST ? 1 : 2;
      waiting = contest.list(action == TODAY ? "day" : action == BEST ? "best" : "mine");
    }
    if (action == MORE || action == PREV) waiting = contest.list(contest.which,contest.day,contest.page+(action == MORE ? 1 : -1));
    if (action == OLDER || action == NEWER) waiting = contest.list("day",contest.day+(action == OLDER ? -1 : 1));
    if (action == VIEW && gigs.at < contest.rows.size()) {
      row = (int)gigs.at;
      entry = contest.rows[row].id;
      show(ENTRY);
    }
    if (action == GET) waiting = contest.watch(entry);
    if (action == LIKE && contest.card(entry)) waiting = contest.like(entry,!contest.card(entry)->liked);
    if (action == TAKE) show(DOWN);
    if (action == PULL) waiting = contest.remove(entry);
  }
  int first() const { return scroll; }
  bool grid() const { return (gallery() && !list().empty()) || (page == FEED && !contest.rows.empty()); }
  float top() const { return 518.f-46.f*gigs.row.size(); }
  int over(float y) const {
    if (grid()) return y < 183 || y >= 518 ? -1 : first()+(int)((y-183)/67);
    if (page == ROOT && feature() && y > 99 && y < top()) return 0;
    return y < top() || y >= 518 ? -1 : (int)((y-top())/46);
  }
  void mast() const {
    ink.box(10,10,280,579,30,c(0x372335),c(fur));
    std::string note = squirrel.reading() ? "Digging..." : squirrel.busy() ? "One moment..." : waiting ? "Calling Squirrel..." : squirrel.note;
    if (note.empty() && page == STASH && room) note = "Full! Pick a clip to remove.";
    if (!note.empty()) {
      ink.box(22,49,256,42,13,c(plum));
      ink.fit(FN_BODY,18,150,70,c(gold),note,242,0);
      return;
    }
    ink.disc(47,70,21,c(gold));
    logo(47,70,40);
    ink.text(FN_MARK,31,78,71,c(cream),"Squirrel");
    glint(254,61,9,gold);
    glint(264,76,5,orange);
  }
  static void ribbon(float x, float y) {
    ink.disc(x,y,31,c(0xffdf7c));
    for (int k = 0; k < 12; k++) {
      Ink::Turn turn(ink,x,y,k*PI/6);
      ink.box(x-1,y-40,2,6,1,c(cream));
    }
    acorn(x,y,54);
    glint(x-24,y-21,8);
    glint(x+29,y+9,6);
  }
  static std::string when(int d) {
    int today = Stunts::day(time(nullptr));
    return d == today ? "Today" : d == today-1 ? "Yesterday" : Env::date(d,false);
  }
  static void ticket(float y, float h) {
    ink.box(22,y,256,h,18,c(gold),c(orange));
    for (float x : {22.f,278.f}) ink.disc(x,y+h-43,6,c(0x302032));
    for (float x = 34; x < 268; x += 9) ink.box(x,y+h-44,5,1.6f,.8f,c(fur,.44f));
  }
  static void caption(float y, const std::string &s, unsigned color = cream, float size = 18) {
    ink.fit(FN_BODY,size,150,y,c(color),s,239,0);
  }
  static void title(float y, const std::string &s, float size = 24) {
    ink.fit(FN_CAPS,size,150,y,c(gold),s,244,0);
  }
  static void card(const std::string &label, const std::string &name, int score, int icon, bool won,
                   const std::string &place, int length, bool small) {
    const int bottom = small ? 230 : 272;
    ticket(102,bottom-102);
    ink.text(FN_CAPS,15,38,small ? 120 : 126,c(rust),label);
    ink.fit(FN_BODY,small ? 22 : 25,38,small ? 144 : 159,c(fur),name,146);
    const auto number = commas(score);
    float size = small ? 25 : 32;
    ink.fit(FN_CAPS,size,38,small ? 170 : 198,c(fur),number,98);
    ink.text(FN_CAPS,14,44+std::min(98.f,ink.width(FN_CAPS,size,number)),small ? 172 : 202,c(rust),"PTS");
    float y = small ? 145 : 165;
    if (won) ribbon(228,y);
    else {
      ink.disc(228,y,33,c(cream));
      ink.icon(icon,228,y,45,c(fur));
      glint(202,y-29,9), glint(255,y+30,6);
    }
    ink.fit(FN_BODY,17,38,bottom-21,c(fur),place,152);
    ink.text(FN_BODY,16,262,bottom-21,c(fur),fmt("%.1f s",length*.1),1);
  }
  void banner() const {
    if (page == REMOVE && squirrel.broken[slot]) {
      title(136,"UNREADABLE CLIP");
      ink.disc(150,218,49,c(plum));
      ink.icon(IC_TAPE,150,218,61,c(gold));
      caption(305,fmt("Can't read the clip in slot %d.",slot+1));
      caption(344,"Remove it to free up the slot?");
      caption(375,"You can't undo this.",pea,17);
      return;
    }
    auto p = feature();
    if (!p) {
      float up = online ? 43 : 0;
      ticket(102,218-up);
      ink.disc(150,172-up*.4f,55-up*.36f,c(0xffde85));
      logo(141,176-up*.4f,106-up*.7f,0xffde85);
      acorn(198-up*.4f,177-up*.4f,28);
      glint(205-up*.4f,145-up*.4f,8);
      glint(92+up*.4f,194-up*.4f,7);
      glint(83+up*.4f,183-up*.4f,4);
      ink.text(FN_MARK,24,150,251-up,c(fur),"Got any tricks?",0);
      caption(298-up,"Land one. We'll catch the replay.",fur,17);
      return;
    }
    auto &f = p->find;
    bool fresh = p == &squirrel.fresh;
    bool won = !fresh && prize();
    card(fresh ? "FRESH FIND" : won ? (online ? "PERSONAL BEST" : "GOLDEN ACORN") : "IN YOUR STASH",
         f.title,f.score,p->icon,won,p->place,p->length,page == ROOT && online);
    if (page == ROOT) return;
    if (page == REMOVE) {
      title(312,"REMOVE FROM STASH?",19);
      caption(353,"This copy will be gone for good.");
      caption(381,online ? "Your posts will stay up." : "Even we can't dig it up.",pea,16);
      return;
    }
    if (page == OFFER) {
      title(302,contest.recent(*p) ? "SEND THIS CLIP?" : "ENTRY CLOSED",20);
      caption(331,contest.named ? "With my player name" : "Without my name",pea);
      caption(363,"If approved, everyone can see it.",cream,17);
      caption(389,"Winners may appear on social media.",cream,17);
      return;
    }
    float y = top() < 400 ? 294 : 312;
    title(y,Env::date(f.date,false),18);
    caption(y+33,p->links > 1 ? fmt("%d moves in a row",p->links) : "Clean landing");
    caption(y+60,p->sent ? "Sent. See My posts for status." :
            !online ? "Private on this computer" : f.score < StuntScore::POST ? "Private. 500 points to enter." :
            !contest.recent(*p) ? "Only fresh online runs can enter." : "Private until you send it.",pea,16);
  }
  static void hub() {
    // Keep the skyline behind the prize.
    ink.box(22,102,256,150,17,c(0xff9c51),c(0xffdc77));
    ink.disc(152,164,54,c(0xffe996));
    for (int k = 0; k < 14; k++) {
      float x = 27+k*17.6f, h = 21+(k*29%43);
      ink.box(x,225-h,17,h,1,c(0xa44936));
      for (float y = 230-h; y < 218; y += 8)
        for (int j = 0; j < 2; j++) ink.box(x+3+7*j,y,4,4,0,c(0xffb25a));
    }
    ink.box(22,211,256,42,14,c(0x422337));
    ink.box(22,206,256,17,0,c(0x422337));
    ink.disc(64,171,35,c(0xffd166));
    logo(64,174,72,0xffd166);
    ribbon(152,156);
    glint(221,137,11);
    glint(241,154,7);
    glint(90,125,6);
    ink.fit(FN_MARK,24,150,228,c(cream),"Stunt of the Day",235,0);
    caption(277,"London, Ontario   /   500+ points",gold,17);
    caption(304,"Top score wins. Likes break ties.",cream,17);
  }
  static int iconFor(int mode) {
    return mode == PM_BOARD ? IC_BOARD : mode == PM_CAR ? IC_CAR : mode == PM_BIKE ? IC_MOTO : IC_WALK;
  }
  static std::string by(const Card &r) {
    return r.name.empty() || !ink.blank.empty() ? (r.mine ? "You, anonymously" : "Black Squirrel") : r.name;
  }
  void shared() const {
    const auto *r = contest.card(entry);
    if (!r) return title(235,"Clip unavailable");
    card(!r->approved ? "IN REVIEW" : r->winner ? "GOLDEN ACORN" : "STUNT OF THE DAY",
         r->title,r->points,iconFor(r->mode),r->winner,r->place,r->length,false);
    if (page == DOWN) {
      title(309,"TAKE THIS DOWN?",21);
      caption(351,"It will leave the contest.");
      caption(380,"Your private stash stays put.",pea,17);
      return;
    }
    caption(305,by(*r),gold,22);
    caption(336,Env::date(r->day,false),pea,16);
    if (!r->approved) return caption(377,"Only you and the reviewer can see it.");
    ink.box(95,355,110,42,21,c(plum));
    ink.icon(IC_HEART,122,376,23,c(r->liked ? 0xff776f : gold));
    ink.text(FN_CAPS,21,162,377,c(cream),commas(r->likes),0);
  }
  void feed() const {
    bool day = contest.which == "day", mine = contest.which == "mine";
    int n = (int)contest.rows.size();
    ink.fit(FN_CAPS,24,28,121,c(gold),day ? "DAILY STUNTS" : mine ? "MY POSTS" : "GOLDEN ACORNS",185);
    if (n) ink.fit(FN_BODY,16,270,120,c(cream),contest.more || contest.page ? fmt("Page %d",contest.page+1) :
                   fmt("%d / %d",std::min(n,(int)gigs.at+1),n),56,1);
    ink.fit(FN_BODY,17,28,154,c(pea),day ? Env::date(contest.day,false) : mine ? "Even clips waiting for review" : "London's best each day",244);
    if (!n) {
      ribbon(150,240);
      ink.fit(FN_MARK,23,150,314,c(gold),mine ? "Nothing posted" : "All quiet here",240,0);
      caption(351,mine ? "Enter a fresh clip from your stash." : "Clips appear after review.",cream,17);
      return;
    }
    for (int j = first(); j < (int)gigs.row.size() && j < first()+5; j++) {
      float y = 216+67*(j-first());
      bool hot = j == (int)gigs.at;
      auto fg = c(hot ? fur : cream), hi = c(hot ? rust : gold);
      ink.box(22,y-30,256,60,12,c(hot ? gold : plum));
      if (j >= n) {
        ink.text(FN_BODY,19,150,y,fg,gigs.row[j].s,0);
        continue;
      }
      auto &r = contest.rows[j];
      if (r.winner) acorn(46,y,37);
      else ink.icon(iconFor(r.mode),46,y,30,c(hot ? fur : gold));
      ink.fit(FN_BODY,19,72,y-10,fg,r.title,134);
      ink.fit(FN_CAPS,18,265,y-10,hi,commas(r.points),55,1);
      ink.fit(FN_BODY,15,72,y+13,c(hot ? plum : pea),
              !r.approved ? "In review" : day ? by(r) : when(r.day),137);
      if (r.approved) {
        ink.icon(IC_HEART,222,y+13,15,r.liked ? c(hot ? rust : 0xff776f) : fg);
        ink.fit(FN_BODY,15,265,y+13,fg,std::to_string(r.likes),33,1);
      }
    }
  }
  static void preferences() {
    title(123,"SHARING");
    caption(163,"Only clips you choose are sent.");
    caption(190,"A reviewer checks each entry.");
    caption(217,"Winners may go on social media.");
    ink.box(22,245,256,112,16,c(plum));
    caption(266,"Switch off your name to hide it",pea,17);
    caption(290,"on past entries too.",pea,17);
    caption(319,"Sharing off stops new posts.",cream,17);
    caption(342,"Take clips down in My posts.",cream,17);
  }
  static void sent() {
    title(130,"SENT FOR REVIEW");
    ink.disc(150,220,60,c(gold));
    logo(143,220,105);
    acorn(200,229,38);
    glint(211,179,10);
    glint(83,247,7);
    caption(314,"We'll squirrel it away",cream,21);
    caption(343,"until it's approved.",cream,21);
    caption(386,"Take it down any time in My posts.",pea,17);
  }
  void shelf() const {
    bool prizes = page == DAYS;
    ink.fit(FN_CAPS,25,28,121,c(gold),prizes ? "GOLDEN ACORNS" : "MY STASH",189);
    ink.text(FN_BODY,16,270,120,c(cream),fmt("%d / %d",list().empty() ? 0 : (int)gigs.at+1,(int)list().size()),1);
    ink.fit(FN_BODY,16,28,154,c(cream),prizes ? "Your best stunt each day" : fmt("Private   /   %d of %d spots used",(int)list().size(),Squirrel::ROOM),244);
    if (list().empty()) {
      ribbon(150,281);
      ink.text(FN_MARK,23,150,364,c(gold),"Nothing buried.",0);
      ink.fit(FN_BODY,17,150,400,c(cream),"Stash a stunt to start your collection.",236,0);
      return;
    }
    for (int j = first(); j < (int)list().size() && j < first()+5; j++) {
      int i = list()[j];
      auto &clip = squirrel.local[i];
      auto &f = clip.find;
      float y = 216+67*(j-first());
      bool hot = j == (int)gigs.at;
      ink.box(22,y-30,256,60,12,c(hot ? gold : plum));
      if (squirrel.broken[i]) {
        auto fg = c(hot ? fur : cream);
        ink.icon(IC_TAPE,46,y,30,fg);
        ink.text(FN_BODY,19,72,y-10,fg,"Unreadable clip");
        ink.text(FN_BODY,15,72,y+13,c(hot ? plum : pea),fmt("Slot %d   /   Review removal",i+1));
        continue;
      }
      if (squirrel.winner(i)) acorn(46,y,37);
      else ink.icon(clip.icon,46,y,30,c(hot ? fur : gold));
      ink.fit(FN_BODY,19,72,y-10,c(hot ? fur : cream),f.title,134);
      ink.fit(FN_CAPS,18,265,y-10,c(hot ? rust : gold),commas(f.score),55,1);
      ink.fit(FN_BODY,15,72,y+13,c(hot ? plum : pea),when(f.date)+"   /   "+clip.place,193);
    }
  }
  void rules() const {
    ink.text(FN_CAPS,23,29,123,c(gold),"STUNT OF THE DAY");
    ink.text(FN_BODY,18,29,163,c(cream),"Land a jump. Slide down a rail.");
    ink.text(FN_BODY,18,29,188,c(cream),"Link tricks for a bigger score.");
    ink.text(FN_BODY,18,29,224,c(cream),"Stay clear of trouble. No chases,");
    ink.text(FN_BODY,18,29,249,c(cream),"no one hurt. Stick the landing.");
    ink.text(FN_BODY,18,29,286,c(cream),fmt("From %d points, stash the replay.",StuntScore::KEEP));
    ink.text(FN_BODY,18,29,311,c(cream),"Your best each day takes gold.");
    ink.text(FN_BODY,18,29,336,c(cream),"Midnight in London starts a day.");
    ink.box(22,368,256,75,15,c(plum));
    acorn(54,406,43);
    ink.text(FN_CAPS,17,89,392,c(gold),online ? "ONLINE CONTEST" : "PRIVATE STASH");
    ink.fit(FN_BODY,16,89,419,c(cream),online ? "500+ points. Send within 2 min." : "Kept on this computer.",173);
  }
  void buttons() const {
    for (int j = 0; j < (int)gigs.row.size(); j++) {
      auto &row = gigs.row[j];
      int a = row.item;
      float y = top()+23+j*46;
      bool hot = (int)gigs.at == j;
      ink.box(22,y-20,256,40,13,c(hot ? cream : plum));
      auto colour = c(hot ? fur : cream);
      if (a == PRIZES || a == BEST || a == CITY) acorn(46,y,29);
      else if (a == PLAY || a == OPEN || a == GET || a == TODAY) ink.poly({{40.f,y-9},{56,y},{40.f,y+9}},colour);
      else if (a == KEEP) {
        ink.box(37,y-2,18,4,2,colour);
        ink.box(44,y-9,4,18,2,colour);
      } else if (a == LIKE) ink.icon(IC_HEART,46,y,23,c(hot ? rust : 0xff776f));
      else if (a == FORGET || a == CONFIRM || a == TAKE || a == PULL) ink.box(37,y-2,18,4,2,colour);
      else if (a == BACK) {
        ink.line({49,y-6},{42,y},3,colour), ink.line({42,y},{49,y+6},3,colour);
      } else ink.icon(a == SHOW ? IC_BOARD : a == INFO ? IC_STAR : a == NAME ? IC_SMILE :
                      a == SHARE || a == SETUP ? IC_KEY : a == SEND || a == REVIEW || a == POST ? IC_FLAG : IC_TAPE,46,y,21,colour);
      ink.fit(FN_BODY,19,71,y,colour,row.s,155);
      if (a == SHARE || a == NAME || a == SETUP) {
        bool yes = a == NAME ? contest.named : contest.sharing;
        ink.text(FN_CAPS,16,244,y,c(hot ? rust : yes ? pea : gold),yes ? "ON" : "OFF",1);
      }
      if (a == SEND || a == POST) {
        int left = contest.seconds(*feature());
        ink.text(FN_CAPS,16,244,y,c(hot ? rust : gold),left ? fmt("%d:%02d",left/60,left%60) : "CLOSED",1);
      }
      if (a == SHOW) ink.text(FN_CAPS,17,244,y,c(hot ? rust : gold),std::to_string(squirrel.slots.size()),1);
      if (a != BACK) ink.line({255,y-5},{261,y},2,colour), ink.line({261,y},{255,y+5},2,colour);
    }
  }
  void draw() const {
    mast();
    if (gallery()) shelf();
    else if (page == RULES) rules();
    else if (page == HUB) hub();
    else if (page == FEED) feed();
    else if (page == ENTRY || page == DOWN) shared();
    else if (page == PREFS) preferences();
    else if (page == SENT) sent();
    else banner();
    if (!grid()) buttons();
    else if (gigs.row.size() > 5) {
      float h = 328.f/gigs.row.size();
      ink.box(281,186,3,328,1.5f,c(plum));
      ink.box(281,186+h*first(),3,5*h,1.5f,c(gold));
    }
  }
  const char *action() const {
    switch (gigs.row[gigs.at].item) {
    case KEEP: return "Stash privately";
    case OPEN: return gallery() && squirrel.broken[list()[gigs.at]] ? "Review" : "View clip";
    case VIEW: return "View clip";
    case LIKE: return contest.card(entry) && contest.card(entry)->liked ? "Unlike" : "Like";
    case REVIEW: return "Review";
    case NAME: case SHARE: return "Switch";
    case POST: return "Send";
    case TAKE: case PULL: return "Take down";
    case PLAY: case GET: return "Watch";
    case BACK: return "Back";
    case FORGET: case CONFIRM: return "Remove";
    default: return "Open";
    }
  }
  static void cover() {
    auto &q = stunts.recent;
    ink.box(23,386,254,181,20,c(gold),c(orange));
    logo(150,429,70,0xffb749);
    ink.text(FN_MARK,24,150,478,c(fur),"Squirrel",0);
    ink.fit(FN_BODY,20,150,516,c(fur),q.title,216,0);
    ink.text(FN_CAPS,20,150,544,c(fur),commas(q.score),0);
  }
};
static SquirrelPage nuts;
