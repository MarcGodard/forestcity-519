#pragma once
// ============================================================================
//  28. THE SECOND PROGRAM
//      Makes one clip out of a recording (ClipTape, clips.h) and ends: loads the
//      streets round it, plays it off screen picture by picture, lets the
//      sound be made for the same moments, and hands both to ffmpeg. It runs
//      beside the game, so it takes what processor and graphics have left.
// ============================================================================
#ifdef __linux__
struct Film {
  ClipTape tape;
  ClipJob job;
  ClipCtl *ctl = nullptr;
  int w = 1080, h = 1920;
  double t = 0;
  bool chase = false;  // a camera of its own, where the player sat behind the wheel
  vec3 way{0, 0, 0};
  float px = 0, py = 0, wide = 0;
  static double now();

  // ---- the camera ----
  View follow(const Snap &s, float dt);












  size_t lensAt(long n) const;




  // His own camera had a wall before it, or looked elsewhere, for longer than it takes to pass a lamp post.
  bool lost() const;







  float ownT = 0;    // seconds the camera of the film stays at least
  bool own = false;  // and whether it was the one last time
  View played(const Snap &s, float dt, bool &cut);

















  // A phone's picture is three times narrower than the one the camera was planned for. Turns it towards whom it is about, and steps back with the zoom until he
  // fits. cut: a new shot, nothing to glide from.
  void frame(View &v, const Snap &s, const Star &who, bool rig, bool cut, float dt);




































  // Who made it and where it is to be had, small, up on the left: apps lay their own things over the top edge, the right side and the lower third.
  void sign();











  // ---- the work ----
  bool fail(const char *why);




  static void settle(vec3 p, vec3 v, float far);







  bool make();


























































































































































































  bool shorten();











  static float rest();




  static bool sound(std::vector<float> &x, const std::string &file);















  // Ending gives everything back to the graphics card in one go, and the game beside it would miss a picture over that. A little at a time it does not notice.
  static void quietly();











  // list: files with jobs, one to a line. Each job gets a program of its own.
  [[noreturn]] static void run(const std::string &list);

















};
#endif
