#pragma once
// ONE MORE SUMMER: an older man with a small garage in Old East gets the car of
// his youth back on the road. The people are made up, and so is the garage; the
// streets are not.
namespace tale {
namespace garage {
enum { WALT, KEN, EDNA, NORA, BUYER };
enum { HERS = 1, SOLD, YOURS }; // the note "end": what became of the car
Look walt();

Look ken();

Look edna();

Look nora();

Look buyer();

extern const Spot WORKSHOP, BENCH;
static const unsigned RUST = 0x6a5a4c, DUST = 0x4d473f, PRIMER = 0x7c8084,
                      BLUE = 0x2456a8;
// What is left of it: his shop does your cars for half of what others ask.
void bench(Run &r);

extern const Story S;
extern Add add;
} // namespace garage
} // namespace tale
