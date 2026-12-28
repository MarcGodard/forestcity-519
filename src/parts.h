#pragma once
// ---- which of the newest parts of the game this version has ----
// Off means nobody meets it: no prompt, no page, nothing for sale, nothing in
// the city. Games saved with a part on keep what they have. For tests: script
// word newest=k,on, k in the order below.
struct Parts {
  static bool limit; // room for four things, ten with the backpack, weapons
                     // count. Off: everything fits, as before. gear.h
  static bool wares; // boots, coat, lamps, backpack in the sports shops, first
                     // aid kits in the drug stores. shopping.h
  static bool cards; // the forty tins and the album. cards.h
  static bool fair;  // the Western Fair in September. Before the city loads, or
                     // its solids stay as they were. kit_fair.inc
  static bool coach; // passenger trains to ride. rails.h
  static bool freight; // ladder and roof of freight cars. rails.h
};
