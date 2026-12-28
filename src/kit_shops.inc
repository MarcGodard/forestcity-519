  // ---- what the plough leaves behind the kerbs in winter. Built only once snow lies ----
  // The banks themselves are also what a wheel feels, see Snow::bank().
  struct Bank {  // half a metre of it
    vec2 a, b, n;     // along the kerb, and away from the road
    vec2 na, nb;      // n at either end
    float ha, hb, wa, wb;  // height and width there
    int row;          // pieces with the same number hang together
  };
  static float lumps(float x, float y, uint32_t seed);










  static std::vector<std::pair<vec2, vec2>> crossings(const TownTile &t);


























  // The kerbs of a tile come as loose short pieces. They are strung together first: on a bend each piece for itself would lay its snow across that of the next.
  static std::vector<Bank> banksOf(const TownTile &t);


























































































  static bool packedRoad(const TownRoad &r);  // ploughed, never salted: driven hard and white
  // A white skin over the side streets, worn thin where the wheels run. The shader knows it as paint of kind 1; uv: metres from the middle, metres to the nearer end;
  // roughness: a tenth of its half width. Wider than the road, as asphalt often is; past the kerb the land hides it.
  void townPacked(const TownTile &t);



































  void townBanks(const TownTile &t);




















































































  // ---- shops of a city pack: each has its name over its own door, in the order they stand in along the wall ----
  // Two thousand names would fill the atlas many times over: all are set from four alphabets.
  const Town::Shop *shopNow = nullptr;  // the one shopLite() is building; else a made-up one from fascias()
  struct Type {
    vec4 uv[96];
    float w[96];  // in heights of a line
    float more;   // room in a line for what hangs under it, in heights
    float pad;    // that a picture is wider than its letter, on each side, in heights
    float lo[96], hi[96];  // where its paint begins and ends, from the middle of the line, in heights
  };
  static const int TYPES = 15;
   static Type tType[TYPES];
  static void paintTypes();






































  static float typeW(const Type &t, const std::string &s, float h);




  static vec2 inkOf(const Type &t, const std::string &s);





  struct Line {  // of a name on a building: lower left corner of its paint, along it, up it
    std::string of;
    int no;
    vec3 a, r, u;
  };
   static thread_local std::vector<Line> *written ;  // for the script word "letters", see linux/letters.inc
   static thread_local std::string signOf;
   static thread_local int signNo ;
  static void typeSet(MB &m, const Type &t, const std::string &s, float x, float y, float z, float h, unsigned ink, float emis);














  // A name as large as fits w x h, on two lines where that makes it larger.
  static void shopName(MB &m, const char *name, int type, float x, float y, float z, float w, float h, unsigned ink, float emis = .06f, bool wrap = true);

















  // Board, letters and trim by the name: every branch of a chain gets the same. Chains draw from a list of their own, in colours none of the known ones wears.
  static Fascia shopLook(const char *name, char trade);

















  static Fascia shopLook(const Town::Shop &s);











  static std::vector<int> shopsOn(const TownHouse &h, int wall);





  // The bays Town::settle() has dealt out; deal(k) fills those nobody has: art below zero is shop -1 - art of the house.
  template <class F>
  static std::vector<Module> shopBays(const TownHouse &h, const std::vector<int> &s, float w, F &&deal) {
    const int k = std::max(1, h.shop[s[0]].bays);
    std::vector<int> art(k, 1 << 20);
    for (int i : s) art[std::min(k - 1, h.shop[i].bay)] = -1 - i;
    std::vector<Module> o;
    if (h.shop[s[0]].share > 0) {
      for (int i : s) o.push_back({MD_SHOP, (h.shop[i].x - h.shop[i].share * .5f) * w, h.shop[i].share * w, -1 - i});
      return o;
    }
    for (int j = 0; j < k; j++) o.push_back({MD_SHOP, j * w / k, w / k, art[j] < 0 ? art[j] : deal(j)});
    return o;
  }
  // One shop has the whole of a wide low wall: a portal in its colours with large letters, and doors under it.
  void bigShop(MB &m, const Town::Shop &s, const Lot &l, float w, float H, const TownHouse &h, vec2 start, vec2 end);







































  // Boards on a wall that is no shop front: offices, flats, landmarks.
  void shopBoards(const TownHouse &h, float up);



















































  // A business in a house has a board on the lawn.
  void shopLawn(const TownHouse &h);
































  void shopCanopy(const TownHouse &h, const TownBox &b, float y);














