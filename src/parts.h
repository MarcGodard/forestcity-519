// ---- which of the newest parts of the game this version has ----
// Off means nobody meets it: no prompt, no page, nothing for sale, nothing in the city. Games saved with a part on keep what they have. For tests: script word newest=k,on, k in the order below.
struct Parts {
  inline static bool limit = true;   // room for four things, ten with the backpack, weapons count. Off: everything fits, as before. gear.h
  inline static bool wares = true;   // boots, coat, lamps, backpack in the sports shops, first aid kits in the drug stores. shopping.h
  inline static bool cards = true;   // the forty tins and the album. cards.h
  inline static bool fair = true;    // the Western Fair in September. Before the city loads, or its solids stay as they were. kit_fair.inc
  inline static bool coach = true;   // passenger trains to ride. rails.h
  inline static bool freight = true; // ladder and roof of freight cars. rails.h
};
