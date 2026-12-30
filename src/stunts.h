// What the replay alone cannot tell about a stunt.
struct Stunts {
  struct Mark {
    uint32_t clock = 0;
    int wheels = 0;
    bool clean = false, visible = false;
  } ring[Recorder::CAP];
  // The normal replay has their vehicles but loses the people when they go away.
  struct Bystander {
    int id = -1, car = -1;
    Net::Pose pose;
    Look look;
  };
  struct Crowd {
    Bystander near[2];
  } guests[Recorder::CAP / 12];
  float hp = 0;
  struct Find {
    std::string tape, title;
    long tick = -1;
    int score = 0, date = 0;
  } recent;
  long cue = -1, since = 0, first = -1, last = -1;
  int mode = -1, seen = 0, rejects = 0, fault = 0;
  void watch(const Snap &s, const Mark &m);

  // His own days go by real London midnights, even when he plays at a different hour.
  static int day(time_t now) {
    const int utc = (int)(now / 86400);
    return utc - (now % 86400 < -3600 * Env::clockOf(utc, 0));
  }

  static bool clean(const Snap &s) {
    if (hero.dead || hero.busted || police.wanted() || s.flags & SNF_BAIL || s.item || s.law.heli) return false;
    if (s.mode != PM_BOARD && s.mode != PM_CAR && s.mode != PM_BIKE && s.mode != PM_FOOT && s.mode != PM_SWIM) return false;
    if (hero.riding()) {
      const Vehicle &v = cars.v[hero.veh];
      if (v.wrecked || v.siren || v.burn > 0 || (v.hitT < .1f && v.hitV > 11)) return false;
    }
    for (auto &e : gEvents.now) {
      if (e.by != DR_PLAYER && len(e.p - s.pos) > 65) continue;
      if (e.type == EV_CRASH && e.who == hero.veh && hero.riding() && e.mag > 9) return false;
      switch (e.type) {
      case EV_PED_HIT: case EV_COP_HIT: case EV_SHOT: case EV_PUNCH: case EV_JACK: case EV_EXPLODE:
      case EV_BAIL: case EV_WASTED: case EV_BUSTED: case EV_WRECKED: return false;
      }
    }
    for (auto &q : s.rag) if (q.npc >= 0 && q.npc < NPC_ALL && len(s.npc[q.npc].p - s.pos) < 65) return false;
    for (auto &v : s.veh_) if (v.kind >= 0 && (v.lights & (VL_FIRE | VL_SIREN)) && len(v.p - s.pos) < 65) return false;
    return true;
  }
  void record(const Snap &s, bool playing) {
    // Test every tick, including those between two pictures of the shorter tape.
    auto &q = ring[(recd.count - 1) % Recorder::CAP];
    q = {};
    q.clean = playing && gTown.on && gTown.file == "london-on" && hero.hp >= hp && clean(s);
    hp = hero.hp;
    long i = recd.count - 1;
    if (!q.clean || mode != s.mode || i <= recd.low + 1) {
      mode = s.mode, since = i + !q.clean, first = last = -1;
    }
    if (!q.clean) return;
    if (hero.riding())
      for (int i = 0; i < 4; i++) if (cars.v[hero.veh].contact[i]) q.wheels |= 1 << i;
    q.visible = net.on() && !estate.veiled(s.pos, 8);
    if (q.visible) q.clock = (uint32_t)(uint64_t)(net.clock * 1000);
    if (i%12) return;
    auto &row = guests[(recd.count - 1) % Recorder::CAP / 12].near;
    row[0].id = row[1].id = -1;
    if (!q.visible) return watch(s,q);
    float best[2] = {32, 32};
    for (auto &e : net.guest) {
      const Net::Guest &g = e.second;
      auto &p = g.now;
      if (!g.here || p.flags & (SNF_HIDE | SNF_BAIL) || p.item || p.mode > PM_BIKE || estate.veiled(p.p, 8)) continue;
      if (p.inside && (g.car < 0 || noCabin(p.veh.kind))) continue;
      float d = len(p.p - s.pos);
      if (!(d < best[1])) continue;
      int i = d < best[0] ? 0 : 1;
      if (!i) row[1] = row[0], best[1] = best[0];
      best[i] = d;
      row[i] = {e.first, g.car, p, g.look};
    }
    watch(s,q);
  }
};
static Stunts stunts;

#include "pocket.inc"
#include "stunt_score.inc"
