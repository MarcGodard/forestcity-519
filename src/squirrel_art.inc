// A black squirrel with a question mark for a tail.
struct SquirrelArt {
  static constexpr unsigned fur = 0x211925, cream = 0xfff1d3, orange = 0xff853d, gold = 0xffc655;
  static vec4 c(unsigned h, float alpha = 1) { return Ink::C(h,alpha); }
  static void logo(float x, float y, float size, unsigned paper = gold) {
    Ink::Turn pose(ink,x,y,0,size/50);
    const auto black = c(fur);
    ink.disc(x-10,y-5,12,black);
    ink.arc(x-4,y-3,14,8,.49f*PI,PI,black);
    ink.disc(x-7,y-4,6,c(paper));
    ink.disc(x-8,y-6,4,black);
    ink.disc(x+2,y+7,10,black);
    ink.box(x-2,y+12,18,5,2.5f,black);
    ink.box(x+3,y-7,12,20,6,black);
    ink.poly({{x+3,y-8},{x+2,y-20},{x+12,y-9}},black);
    ink.disc(x+11,y-6,8,black);
    ink.box(x+10,y-7,12,6,3,black);
    ink.disc(x+14,y-7,2,c(cream));
    ink.arc(x+3,y+9,6,1.6f,4.64f,6.22f,c(paper));
    ink.line({x+12,y+6},{x+19,y+4},4,black);
    ink.disc(x+19,y+4,2,black);
  }
  static void glint(float x, float y, float r, unsigned colour = cream) {
    ink.poly({{x-r,y},{x,y-r*.22f},{x+r,y},{x,y+r*.22f}},c(colour));
    ink.poly({{x,y-r},{x+r*.22f,y},{x,y+r},{x-r*.22f,y}},c(colour));
  }
  static void acorn(float x, float y, float size) {
    Ink::Turn tilt(ink,x,y,.22f,size/60);
    ink.box(x-3,y-29,7,16,3,c(fur));
    ink.line({x,y-25},{x+6,y-30},6,c(fur));
    ink.line({x,y-27},{x+5,y-31},2,c(gold));
    ink.poly({{x-11,y+21},{x+11,y+21},{x,y+30}},c(fur));
    ink.box(x-20,y-9,40,35,17,c(0xffe782),c(0xe77913),2.5f,c(fur));
    ink.arc(x,y+6,14,4,1.9f,3,c(0xfffbe4));
    ink.box(x-23,y-21,46,21,10,c(0xffcc55),c(0xb05112),2.5f,c(fur));
    for (int k = -2; k <= 2; k++) {
      ink.poly({{x+7*k-3,y-10},{x+7*k,y-14},{x+7*k+3,y-10},{x+7*k,y-6}},c(0x853717));
    }
    ink.box(x-13,y-17,15,2,1,c(cream));
  }
};

// Enough time to notice the find, with no interruption to the next trick.
static float squirrelCue(float y) {
  const auto &q = stunts.recent;
  float age = (recd.count-q.tick)/120.f;
  if (missions.cur >= 0 || !gTown.on || q.tick < 0 || q.tick != stunts.cue || age >= 3.5f || age < 0 || hud.phoneRoom > 0 || y > ink.H-275) return y;
  using A = SquirrelArt;
  float enter = smooth(0,.19f,age);
  Ink::Dim dim(ink,enter*smooth(3.5f,3.f,age));
  float x = 28 - 26*(1-enter), kw = ink.keyW("T",13);
  float w = 205 + kw;
  ink.shade(x,y+3,w,49,13,7,A::c(0x130e19,.26f));
  ink.box(x,y,w,49,13,A::c(A::fur,.96f));
  ink.box(x+4,y+4,41,41,10,A::c(A::gold));
  A::logo(x+24.5f,y+24.5f,42);
  ink.fit(FN_BODY,18,x+54,y+15,A::c(A::cream),q.title,136);
  ink.text(FN_BODY,15,x+54,y+35,A::c(A::gold),"Stash in Squirrel");
  ink.key(x+w-kw-10,y+25,"T",13);
  hud.take(x,y,w,49);
  return y+56;
}
