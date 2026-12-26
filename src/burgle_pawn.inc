  // ---- LOST & PROFIT, the invented pawnbroker (included inside struct Burgle). Its front stands before a bare wall near Dundas Street that no shop of the map has ----
  Place pawn{SHOP, {4403.6f, -1700.3f}};
  int row = 0;
  std::string haggle;
  static long offer(int good, uint32_t seed) {  // a third or so, by his mood of the day
    const long w = goods()[(size_t)good].worth;
    return std::max(1L, w * (30 + (long)(mix(seed + (uint32_t)good, (uint32_t)gEnv.day) % 15)) / 100);
  }
  static bool pawnOpen() { return gEnv.hour >= 10 && gEnv.hour < 23; }
  static bool wallFor(const TownHouse &h, Place &p) {
    if ((h.kind != TB_ROW && h.kind != TB_STORE && h.kind != TB_OFFICE) || *gTown.text(h.name) || h.y0 > 0 || h.H < 4 || gTown.looks[h.look].has("name")) return false;
    const size_t n = h.p.size();
    for (size_t e = 0; e < n; e++) {
      const vec2 a = h.p[(e + 1) % n], b = h.p[e];
      const float w = len(b - a);
      bool bare = w > 5.4f;
      for (auto &s : h.shop) bare = bare && s.wall != (int)e;
      if (!bare) continue;
      const vec2 r = (b - a) * (1 / w), in{r.y, -r.x};
      for (float f : {.5f, .3f, .7f}) {
        const vec2 q = a + r * std::max(2.6f, std::min(w - 2.6f, w * f));
        bool ok = true;
        for (float x : {-.8f, -1.8f, -3.f})
          for (float z : {-2.3f, 0.f, 2.3f}) ok = ok && ground(q + in * x + r * z);
        if (!ok) continue;
        p.door = {q.x, gTown.lift(q.x - in.x, q.y - in.y) + CURB, q.y}, p.in = atan2f(in.y, in.x);
        return true;
      }
    }
    return false;
  }
  void seatPawn() {
    pawn.ready = true, pawn.gone = true;
    float best = 110;
    Kit::housesNear(pawn.hint, best, [&](const TownHouse &h) {
      Place q = pawn;
      if (const float d = Kit::houseOff(h, pawn.hint); d < best && wallFor(h, q)) best = d, pawn = q, pawn.gone = false;
    });
  }
  bool pawnStep() {  // true: he stands at it
    if (gTown.file != "london-on") return false;
    if (!pawn.ready && len(pawn.hint - vec2{hero.p.x, hero.p.z}) < 420) seatPawn();
    if (!pawn.ready || pawn.gone || len(flat(hero.p - off(pawn.door, pawn.in, -.8f, 0, .9f))) > 1.9f || fabsf(hero.p.y - pawn.door.y) > 2.5f || missions.cur >= 0) return false;
    if (!pawnOpen()) return gDash.hint("LOST & PROFIT is closed. He opens at 10 AM and stays up late.", .2f), true;
    if (hero.heat > 0) return gDash.hint("The blind comes down. \"Never saw you,\" says the blind.", .2f), true;
    if (bag.empty()) return gDash.hint("LOST & PROFIT: \"Bring me something, and we will be sad about it together.\"", .2f), true;
    gDash.hint(fmt("E: show him what you have, %d %s  (LOST & PROFIT)", (int)bag.size(), bag.size() == 1 ? "thing" : "things"), .2f);
    if (!gKeys.act) return true;
    gKeys.act = false;
    phase = PAWN, row = 0, t = 0;
    static const char *const hi[] = {"\"Your late uncle again? He had a lot of things.\"", "\"I do not ask. I only sigh.\"", "\"Put it on the cloth. Not that cloth.\"", "\"Fell off a truck, I expect. Sad, how trucks are.\"", "\"New? No. Nothing in here is new. That is the charm.\""};
    haggle = hi[mix((uint32_t)gEnv.day, (uint32_t)bag.size()) % 5];
    return true;
  }
  void counter(const Hands &k) {
    if (bag.empty()) return void(phase = IDLE);
    const int n = (int)bag.size(), was = row;
    t += DT;
    if (k.up) row = (row + n - 1) % n;
    if (k.down) row = (row + 1) % n;
    if (row != was) snd.play(SX_CLICK, .3f, 0, 1.4f);
    row = std::min(row, n - 1);
    if (t < .25f || (!k.go && !k.retry)) return;
    long sum = 0;
    if (k.retry) {
      for (int g : bag) sum += offer(g, 77);
      bag.clear();
    } else
      sum = offer(bag[(size_t)row], 77), bag.erase(bag.begin() + row), row = std::max(0, std::min(row, n - 2));
    weigh(), places.pay(sum), snd.play(SX_CASH, .6f);
    static const char *const bye[] = {"\"I am robbing myself.\"", "\"My children will ask why there is no supper.\"", "\"It has a scratch. It had one when you came in, too.\"", "\"For you, because it rains. Does it rain?\"", "\"You drive a hard bargain, and badly.\""};
    haggle = bye[(size_t)(sum + n) % 5];
    if (bag.empty()) phase = IDLE, gDash.say("SOLD", "$" + commas(sum) + ". " + haggle, 0xd8a83a, 4);
  }
