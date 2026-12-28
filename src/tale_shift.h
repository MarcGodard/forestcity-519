#pragma once
// SECOND SHIFT: a small plant that makes the hinges for school bus doors, one last order, and a favour at night. Plan: llm-wiki/tales/second-shift.md
namespace tale {
namespace shift {
enum { ROSA, WENDELL, IMRAN, GUS, LYLE, GUS_TUESDAY };

// In winter each keeps what he is known by, instead of the coat and the black toque that everybody gets.
Look cold(Look l, int topT, unsigned top, int pat = 0);





Look rosa();




Look wendell();




Look imran();




Look gus();





Look lyle();





Cond stage(int a, int b);


bool clock(float a, float b);
int right(const Memory &m);
Cond cups(int a, int b);


Cond poor();


bool tuesday(const Memory &m);
// ---- who is about, and when: it changes from chapter to chapter ----
When rosaIs();


When wendellIs();


When imranIs();


When gusIs();



// The only bridge that is too low for a truck stands at -614, -1120. The way round: Piccadilly, over the tracks on Richmond, back along Oxford.
void roof(Run &r, float);




// ---- the freight across Richmond Street: the gates are down from 17.39 to 19.07, it stands and backs up at 17.9 ----
const Trains::Cross *gates();




bool bell(Run &r, float);









void train(float to);


void shutOut(Run &r, float);






bool stands(Run &r, float);




















// Lyle, seen from behind: a man with time. He leaves when there is a car behind him, or the first stop sign would decide it; he keeps to red lights, which who drives for missions.h does
// not, and he dawdles when nobody is in his mirror.
void lyleDrives(Run &r, float dt);








































bool thumps(Run &r, float);



bool dawn(Run &r, float);











void after_(Run &r);











extern  const Spot DESK , DOCK , TRUCK , BUN ;
static const unsigned GREEN = 0x7f9a80, WHITE = 0xe6e6e2;

extern  const Story S ;
extern  Add add;
}  // namespace shift
}  // namespace tale
