#pragma once
// ---- rooms behind doors that the map does not have: a warehouse, a shop after hours, a storage unit, a freight car ----
// Built of boxes round their own way in: x inwards from the door, y up from the floor, z to the right. One stands at a time, inside the walls of the real building, see Burgle::enter().
struct Den {
  enum Kind { DEPOT, SHOP, UNIT, WAGON, KINDS };
  struct Box {
    vec3 lo, hi;
    int surf;
  };
  struct Spot {  // room for something worth taking: its middle, on what it stands
    vec3 p;
    float yaw;
  };
  int kind = 0;
  float N = 0, L = 0, R = 0, H = 0;  // how far in, to the left, to the right, up
  std::vector<Box> box;
  std::vector<Spot> spot;
  vec3 back, panel, basket, hide;  // back: before the other way out; panel: where the alarm hangs; basket: where the dog sleeps; hide: where somebody would crouch
  bool hasBack = false;
  Mesh m;
  GpuMesh gpu;

  void put(vec3 a, vec3 b, Finish f, int surf = -1);






  void rod(vec3 a, vec3 b, float r, Finish f, int n = 10);




  void shell(float n, float l, float r, float h, Finish floor, Finish wall, Finish top, int surf);







  void leaf(float x, float z, bool far_, Finish f);




  void carton(float x, float y, float z, float a, float b, float c, Rng &g, int surf = -1);





  void pallet(float x, float z, Rng &g, int load);









  void shelf(float x0, float x1, float z, float deep, float s, Rng &g, bool heavy);






















  void keypad(vec3 p);




  // Something of a house or a hut that fits nowhere better.
  void chair(float x, float z, Finish f);





  void build(int k);





















































































};
