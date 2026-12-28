  // ---- houses for sale: things of type "home" in a city's file (tools/city_homes.py). Everything inside follows from the size of the house, so it is the same every time. ----
  // Coordinates of a home: x in through the front door, z to the right as one enters, y above the pavement. An outer wall is HW thick, a floor lies HF and HF + HU up.
  static constexpr float HW = .3f, HF = .4f, HS = 3, HU = HS + .1f - .4f, HG = 5.9f;  // HS: height of a storey, HU: from floor to floor, HG: the garage, along the front and as deep
  enum HomeRoom { HR_LIVING, HR_KITCHEN, HR_DINING, HR_BED, HR_BATH, HR_POWDER, HR_STUDY };
  struct Home {
    vec2 door, in, side;
    float N, L, R, up, foot;  // how far in, to the left, to the right; ground floor's height above the sea; dollars a square foot
    int floors, seed;
    bool garage;
    std::string street, area;
    struct Room {
      int kind, fl;
      float x0, x1, z0, z1, d, w;  // d: middle of the way in along x, w: its width
      bool right() const;
    };
    std::vector<Room> room;
    float h0 = -.7f, h1 = .7f;               // the hall, from front to back
    float s0 = 1.6f, s1 = 1.6f + 14 * .26f;  // stairs, along its left side
    static constexpr float SW = .95f;
    int beds = 0, baths = 0;
    long price = 0;
    int sqft = 0;
    vec3 at(float x, float y, float z) const;



    float yaw() const;
    static float fy(int fl);
    void strip(int fl, bool right, float a, float b, std::vector<std::pair<int, float>> k);























    void plan();





























    // Where one lies or sits in a room, as homeRoom() furnishes it: head: 1 on the pillow, way: from the feet to it, or the way he looks from the toilet.
    bool spot(const Room &r, vec3 &p, vec3 &way) const;
















    long down() const;
    // Where he is: 0 outside, else floor + 1. q: his place in its coordinates.
    int inside(vec3 p, vec3 &q) const;





  };
  static const std::vector<Home> &homes();



















  // Houses for sale that nobody lives in and nobody watches: locked at night, no lamp on, see burgle.h. 1 empty, 2 being done up, 0 any other. By lot of the place, far apart, so that a new
  // bake only moves some of them.
  static int homeVacant(int i);

















  static bool homeOut(vec3 p, vec3 &to);


























  // ---- any other dwelling of a city pack, for who wants to live there: a Home of which only the door, the street and the drive are known ----
  static bool dwelling(const TownHouse &h);





  static float houseOff(const TownHouse &h, vec2 q);









  template <class F>
  static void housesNear(vec2 q, float r, F &&fn) {
    for (int b = gTown.iz(q.y - r); b <= gTown.iz(q.y + r); b++)
      for (int a = gTown.ix(q.x - r); a <= gTown.ix(q.x + r); a++)
        for (auto &h : gTown.get(a, b).house) fn(h);
  }
  // Where its front door is, as townHouse(), townOldHouse() and townBlock() draw it. False: nobody can live there, for want of a door, a street or dry ground before it.
  static bool homeAt(const TownHouse &h, Home &o);






























































   static std::atomic<bool> homeSold[512];  // told by homes.h, read by the workers that build tiles
  static int homeOf(const TownHouse &h);








  // The windows of a house in the suburbs, as townHouse() draws them. way: see houseFront(). fn(storey, which, middle, foot, width, height).
  template <class F>
  static void houseWindows(float w, bool front, vec2 way, int floors, float F_, F &&fn) {
    const float dx = front ? way.y : -9, gw = front ? way.x : 0;
    for (int f = 0; f < floors; f++) {
      const float y = f * F_ + (f ? .95f : 1.2f), wh = std::min(1.35f, F_ - 1.35f);
      if (wh < .5f) continue;
      const int n = std::max(1, (int)(w / (front ? 2.9f : 4.2f)));
      for (int k = 0; k < n; k++) {
        const float x = (k + .5f) * w / n;
        if (!f && front && (fabsf(x - dx) < 1.6f || (gw > 0 && x < gw + 1.7f))) continue;
        fn(f, k, x, y, front && !f ? 1.6f : 1.1f, wh);
      }
    }
  }
  struct HomePane {  // a window one can look through. side: 0 front, 1 right, 2 back, 3 left; a, b: along it (z in front and behind, else x)
    int side, fl;
    float a, b, y0, y1;
  };
  // Opens the house: cuts door and windows out of what is drawn since `from`, and puts walls, floors, rooms and furniture in. In place of townSolid().
  void townHome(const TownHouse &h, int id, const Mark &from);




































































  struct Gap {
    float a, b, y0, y1;
  };
  // deep: with a second skin in the hollow behind it, or the sun creeps in along the corners.
  // A wall with openings in it, seen from the side n looks to: from u0 to u1 along `along`, at p. Its back is open.
  void homeLining(const mat4 &X, vec3 p, vec3 along, float u0, float u1, float y0, float y1, std::vector<Gap> g, Finish f, bool deep = true);



















  void homeBox(const mat4 &X, vec3 lo, vec3 hi, Finish f, int surf = -1);



  static unsigned homeInk(const Home &h, int room, std::initializer_list<unsigned> c);
  // Outer walls from inside, the walls between, floors, ceilings, stairs.
  void homeShell(const Home &q, const mat4 &X, const std::vector<HomePane> &win);









































































































































































  static std::vector<Gap> cutTo(const std::vector<Gap> &g, float a, float b);





  static Finish homePaint(const Home &h, int i);







  bool homeDark = false;  // of the one that is being built: nobody has left a light on
  void homeLamp(const mat4 &X, vec3 p, float k, float r);







  // Furniture. u runs along the hall, v from the hall to the outer wall; what does not fit is left out, and before the way in there is always room.
  void homeRoom(const Home &q, const Home::Room &r, const mat4 &X, const std::vector<HomePane> &win);





















































































































































































































  void homeSign(const Home &q, int id);














  void homeBoard(int tag);

















