#pragma once
// HIGH WATER: old photographs, the flood of April 1937, and a tin that was only to be kept until the water went down. The people are made up.
// What is said as fact and where it stands written: llm-wiki/tales/high-water.md. Plan and lines there too; this file is right when they differ.
namespace tale {
namespace water {
enum { BENCH, IRIS, JO, STAN, PEGGY, LOU, BESIDE };  // BENCH and BESIDE: Iris and Jo again, by the river in the evening once all is over
Look iris();



Look jo();



Look joOut();



Look stan();



Look peggy();



Look lou();



extern  const Spot WALL , DAM , TIN , JOS ;

// The photographs, as cards.h draws: brown and cream, the street or the river as he saw it.
extern  const char *BRIDGE ;
extern  const char *STREETCAR ;
extern  const char *COAT ;
extern  const char *IRONS ;
extern  const char *TRAM ;
extern  const char *GOODCOAT ;

// He stands where the photographer stood and looks where he looked. The mark stays until he is on it, only then the bar tells how far he still has to turn.
Step frame(Spot s, const char *go_, const char *look);



















Step seek(const char *task, std::vector<Line> l);



Step stroll(std::vector<Spot> way);




// Lets the time pass until the sun stands right. Under a sky he has set himself it is always clear enough.
bool noon(vec3 s, const Weather::Sky &k);
bool late(vec3 s, const Weather::Sky &k);
Step light(bool (*good)(vec3, const Weather::Sky &), const char *task);

























// Half a minute without a step. The goose is one of wildlife.h, and means it.
bool posing(Run &r, float dt);


































bool evening(const Memory &m);
Cond byRiver();
void sit(Run &r);












// The tin in the roots until he has it, and Jo's camera out at the dam.
void things(Run *r, const Memory &, MB &b, const Snap &, const View &v);



























extern  const Story TALE ;
extern  Add add;
}  // namespace water
}  // namespace tale
