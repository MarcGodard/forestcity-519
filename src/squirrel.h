// Private replays live beside the saved games. The game and its online save stay small.
struct Squirrel {
  using Cut = ClipTape::Pocket;
  static constexpr int ROOM = 36;
  struct Clip {
    Stunts::Find find;
    std::string place;
    int icon = IC_TAPE, length = 0, links = 0, hard = 0;
    bool online = false, sent = false;
    bool read(std::string tape, int date, bool shared = false, int x = 0, int z = 0) {
      Cut cut;
      if (date < 10957 || date > 47482 || !cut.read(tape) || cut.city) return false;
      StuntScore score(cut);
      if (score.points < StuntScore::KEEP) return false;
      auto &peak = cut.frames[score.peak];
      if (shared) {
        // The server rounds the millimetres to metres and hides the sender's clock.
        if (cut.clock != 1 || std::abs(cut.env.day-date) > 1 || floor(peak.x/1000.+.5) != x || floor(peak.z/1000.+.5) != z)
          return false;
      }
      place = districtName(districtAt(peak.pos));
      length = ((int)cut.frames.size()-1)/3;
      links = score.links, hard = score.hard;
      icon = cut.mode == PM_BOARD ? IC_BOARD : cut.mode == PM_CAR ? IC_CAR : cut.mode != PM_BIKE ? IC_WALK :
             cut.kind == VK_BMX ? IC_BMX : IC_MOTO;
      online = cut.clock != 0;
      find = {std::move(tape),score.title(cut),-1,score.points,date};
      return true;
    }
    std::string bytes() const {
      Packer w;
      w.raw("SQS1",4), w.u16(find.date), w.s += find.tape;
      w.u32(Cut::sum(w.s.data(),w.s.size()));
      return std::move(w.s);
    }
    bool load(const std::string &s) {
      if (s.size() < 10 || s.size() > Cut::LIMIT+10 || s.compare(0,4,"SQS1")) return false;
      Unpacker crc(s.data()+s.size()-4,4), r(s.data()+4,2);
      return crc.u32() == Cut::sum(s.data(),s.size()-4) && read(s.substr(6,s.size()-10),r.u16());
    }
  };
  Clip local[ROOM], fresh;
  std::string folder;
  bool broken[ROOM]{};
  int loaded = 0, lost = 0;
  std::vector<int> order, leaders, slots;

  static std::string directory() {
    // By when the game was begun: a new one in the same slot must not find the clips of the deleted one. Saves of the first versions have no date.
    if (!saves.away) return saves.held.born > 0 ? fmt("squirrel/game.%lld",(long long)saves.held.born) : fmt("squirrel/game%d",saves.slot+1);
    return Net::known(saves.tag.account) ? "squirrel/online."+saves.tag.account : "";
  }
  static std::string filename(int i) { return fmt("%02d.sq",i+1); }
  int vacant() const {
    for (int i = 0; i < ROOM; i++) if (!broken[i] && local[i].find.tape.empty()) return i;
    return -1;
  }
  void rank() {
    order.clear(), leaders.clear(), slots.clear();
    for (int i = 0; i < ROOM; i++) if (!local[i].find.tape.empty()) order.push_back(i);
    std::stable_sort(order.begin(),order.end(),[&](int i, int j) {
      auto &a = local[i].find, &b = local[j].find;
      return a.date == b.date ? a.score > b.score : a.date > b.date;
    });
    for (int i : order)
      if (leaders.empty() || local[leaders.back()].find.date != local[i].find.date) leaders.push_back(i);
    slots = order;
    for (int i = 0; i < ROOM; i++) if (broken[i]) slots.push_back(i);
  }
  bool winner(int i) const { return std::find(leaders.begin(),leaders.end(),i) != leaders.end(); }
  bool reading() const { return loaded < ROOM; }
  void scan() {
    // Leave time for the street between two full tapes.
    for (int n = 0; reading() && n < 2;) {
      int i = loaded++;
      std::string s;
      int state = saves.read(folder+"/"+filename(i),s);
      if (state == Saves::NONE) continue;
      if (state != Saves::READ || !local[i].load(s)) broken[i] = true, lost++;
      n++;
    }
    if (!reading()) rank();
  }
  std::future<bool> writing;
  int pending = -1;
  bool erase = false;
  std::string note;
  bool busy() const { return writing.valid(); }
  void reset() {
    if (busy()) writing.get();
    folder.clear();
    for (auto &c : local) c = {};
    for (bool &b : broken) b = false;
    loaded = lost = 0;
    fresh = {};
    order.clear(), leaders.clear(), slots.clear();
    note.clear();
  }
  void begin() {
    const std::string dir = directory();
    if (folder != dir || dir.empty()) {
      reset();
      folder = dir;
      if (folder.empty()) loaded = ROOM;
      else scan();
    }
    note.clear();
    // Freeze the find when he opens the app. Another trick must not change the button.
    if (!busy()) {
      fresh = {};
      auto &q = stunts.recent;
      if (q.tick >= 0 && fresh.read(q.tape,q.date)) fresh.find.tick = q.tick;
    }
  }
  void change(int i, bool remove) {
    if (busy() || reading()) return;
    if (i < 0) { note = "Full! Remove a clip first."; return; }
    if (folder.empty() || directory() != folder) { note = "No stash here."; return; }
    if (!remove && !saves.dir.empty() && !access((saves.dir+"/"+folder+"/"+filename(i)).c_str(),F_OK)) {
      folder.clear();  // a second running game has put a clip here
      begin();
      note = "Stash changed. Try again.";
      return;
    }
    pending = i, erase = remove;
    bool trial = saves.dir.empty() && getenv("GRIDLOCK_SHOTS");
    std::string name = filename(i), dir = saves.dir.empty() ? "" : saves.dir+"/"+folder, s = remove ? "" : fresh.bytes();
    note.clear();
    writing = std::async(std::launch::async,[dir,name,s=std::move(s),remove,trial]() {
      if (trial) return true;
      if (dir.empty()) return false;
      if (remove) return unlink((dir+"/"+name).c_str()) == 0;
      return Saves::write(dir,name,s,0600);
    });
  }
  bool finish() {
    if (!busy() || writing.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return false;
    if (!writing.get()) { note = erase ? "Could not remove it." : "Could not save it."; return false; }
    if (erase) {
      local[pending] = {};
      if (broken[pending]) broken[pending] = false, lost--;
    } else {
      if (fresh.find.tick == stunts.recent.tick) stunts.recent = {};
      local[pending] = std::move(fresh);
      fresh = {};
    }
    rank();
    return true;
  }
};
static Squirrel squirrel;

#include "squirrel_net.inc"
