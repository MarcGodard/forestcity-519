#include "math.h"
#include "prelude.h"

// The shared mutable globals declared in math.h. Exactly one instance each,
// program-wide: before the TU split they were plain statics in the single TU;
// as header statics in a multi-TU build every .cpp got its own copy (and TUs
// that only read gTime saw it folded to 0), which broke shared clocks/keys
// (Wardrobe expiry, signal clocks, walk timing).
Rng gRng(77);
float gSignalJump = -1e9f;
double gSignals = 0;
float gTime = 0;
Keys gKeys;
