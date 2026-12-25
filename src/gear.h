// ---- what he owns and has on besides clothes ----
// By number, in the save of the character. A number this version does not know is kept as it is.
struct Gear {
  enum { ROSE = 1, DECK };  // ROSE: round pink glasses, it is always July behind them. DECK: his skateboard, on: he has it with him, else it stays at home
  static constexpr uint64_t FIRST = 1ull << DECK;  // what everybody begins with
  static constexpr int MOST = 64;
  uint64_t owned = FIRST, worn = FIRST;
  bool has(int k) const { return owned >> k & 1; }
  bool on(int k) const { return has(k) && worn >> k & 1; }
  void give(int k) { owned |= 1ull << k; }
  void wear(int k, bool yes) { worn = yes ? worn | 1ull << k : worn & ~(1ull << k); }
};
static Gear gear;
