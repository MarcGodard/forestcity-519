#pragma once
// ============================================================================
//  16. TRAFFIC
//     Who is on the road, where they appear and which of them are real cars.
//     How they drive is in 73a_drivers.inc, what is drawn in
//     73b_trafficdraw.inc.
// ============================================================================

// What a bus of a line does otherwise than the rest, see buses.h
int busWay(const Traffic::Agent &a,
           int slot); // its path over the junction behind plan[slot], -1 none
                      // from this lane
float busGoes(const Traffic::Agent &a, float post); // km/h
bool busMind(int i, float dt); // lanes and stops. True: that is all for now
void busYard(int i, float dt); // drives where there are no lanes
float busHold(
    const Traffic::Agent &a);    // metres to where it leaves the street while
                                 // somebody is in the way there, else 99
void busBack(Traffic::Agent &a); // it is on a lane again after a knock
bool busCreeps(
    const Traffic::Agent &a); // it has stood so long among people on foot that
                              // it goes on at a walk, and they make way
void busStep(float dt);
void busFill(); // those that are about at this hour, after the player has been
                // moved
// ---- the road, prepared
// ------------------------------------------------------

// The point ds ahead of (or behind) the front axle, along the way this driver
// is going.

// How deep two boxes lie in each other, seen from above; below 0: apart.
float deep(vec3 p, vec3 f, float hx, float hz, vec3 q, vec3 g, float gx,
           float gz);

// Who stands on the next n pieces of his way, whatever lane he belongs to; -1
// nobody.

static const float TIGHT =
    11; // metres between two junctions where no car can stand
// What the signs of a town say, lane by lane, and where people keep to it.

// What people in Ontario drive, in hundredths. Statistics Canada, light
// vehicles registered in 2024 (The Daily, 2025-10-17): multi-purpose
// vehicles 41.9, passenger cars 35.0, pickups and vans together 23.1; new ones
// of early 2025 five pickups to one van. The average is 10.5 years old (S&P
// Global), so of the shells of the nineties one in twenty is left. where: 0
// anywhere, 1 down town, 2 the country, 3 before homes.
void fleet(float *w, int where, float hour);

int whereIs(vec3 p);

// City packs: cars at the kerbs of quiet streets and in rows on every parking
// lot, always the same ones.

// Cars on the driveways of one tile: always the same ones, whichever way the
// player came. So nothing here may ask what the tiles beside it were given.

// Those of the tiles round c: near ones at once, the rest one at a time. True
// when there are new ones.

// ---- who, where and how many
// ------------------------------------------------- A day in a town where
// people drive to work: share of its worst quarter hour, by the hour. Saturdays
// and Sundays start late and have no rush. Checked against cars counted at a
// line across the road (word gate of linux/play.inc) times the City's daily
// volumes: the City has no hours, so those are the shares of Toronto's streets
// with 20,000 to 45,000 cars a day (Midblock Vehicle Volume Counts, open data,
// 760 weekdays of 221 places, 2015 on): 5.4 % of a day at noon, 7.4 at
// 17:00, 2.4 at 23:00. At 23:00 the main crossings have 0.8 to 1.0 of that,
// Friday and Saturday nights no more.
float byClock(const float (&k)[24], float h);

float townTraffic(float h, int day);

float lotsFull(float h);

float homesFull(float h, int day);

#include "kerb.h"

// Cars per metre of lane at this hour. Midtown is slow all day and only thins
// out in the small hours; the theatres keep their streets busy until midnight.

// Of the lane l: the road of the pack it runs along, or none.
const TownRoad *townOf(const Lane &l);
// The side of its road with a bicycle lane right beside it, 0 right of the
// road, 1 left; or -1.
int bikeSide(const Lane &l);

bool hauled(const TownRoad *r); // where tractors with trailers go

// Could the player notice something appearing at p? Behind him, round a corner
// or beyond reach he could not.

// How fast he drives on this lane where nothing holds him up, on a dry road.

// Puts a new driver on a lane. open: even where the player can see it, for
// filling the streets at the start.

// Axles on the path, the body between them. Used when a car first appears or
// comes back to its lane from nowhere.

// The axles of the trailer follow the coupling, which sits right over those of
// the tractor.

// He drives no more: his trailer stays, on the coupling or off it.

// The player has been moved: start again around the new place, with queues at
// the lights as if it had always been there.

// The lanes in reach and how many cars each should carry. The road the player
// is on, and what he can look along, gets its full share.

// ---- the tick
// ---------------------------------------------------------------- Agents in
// the order they stand on their lanes. The order hardly changes from tick to
// tick, so sorting by insertion is next to free.

// Everything a driver must not run into, hashed by place.

// ---- which of them are real
// -------------------------------------------------- The nearest drivers hold
// slots in `cars`. Either side of the border looks the same, so this may happen
// in plain sight.

// Whether two bodies meet as seen from above, by their boxes. f, g: which way
// they face, h, w: their halves.
bool meet(vec3 p, vec3 f, vec3 h, vec3 q, vec3 g, vec3 w);

// Something else stands in this space: what the player left there, or the place
// his own car has.

// For a film: only the spaces its recording brought along, each as it was then.

// Nobody drives on in that.
bool broke(const Vehicle &c);
bool inLane(const Vehicle &c);
// The kerb. A space keeps its car; when somebody drives it away the space stays
// empty for a while.

// Before his shell or bullet flies: the first car it would meet that is only
// drawn becomes real, however far.

// ---- how they drive
// ---------------------------------------------------------- think() looks at
// the road ahead and asks for an acceleration, move() carries it out, ponder()
// takes the slower decisions: lanes, stops, horns.

bool longTurn(int kind);        // so long that it takes a turn wide
extern const float HANDS[VK_N]; // how briskly each kind takes a bend

// Whatever lies near the next `reach` metres of the way.

float slope(const Traffic::Agent &a);

// metres to the side per metre ahead a driver is prepared to steer
float swing(const Traffic::Agent &a);

// clear road needed in front to get round something
// How far the way is clear if the driver moves over to `lat`, measured from the
// front bumper.

// Is somebody right next to this car on the side it wants to move to?

// Is the player, or a car that is not driven by the lanes, coming up on the
// side this car would move to? from, to: metres right of the middle of the
// lane, there s along it.

// Does somebody come the other way, or stand there? Then nobody pulls out into
// that lane: they would face each other for good. Who has waited long is let
// through, see think().

// Room in front of the bumper (way 1) or behind the car (way -1), straight
// along the body.

// How hard the driver who is being asked would brake and pull away, as a share
// of what he does on a dry road. Set by think(), 1 outside winter.
extern float gFoot;
extern bool gBrisk; // the lights are what he waits for, or drives over a
                    // crossing with some: a queue there closes up while it gets
                    // going. Without lights that only fills the crossing
float follow(float gap, float vl, float v, float A, float T, float s0);

// A little more than it takes to stand after d metres: nobody brakes harder
// than that for what stands still.
float enough(float d, float v);
// Behind something that drives. In a city pack nobody stands on the brakes
// because a car that is hardly slower has moved in close ahead: as hard as it
// takes, and he drops back.
float trail(float gap, float vl, float v, float A, float T, float s0);

float eta(float d, float v, float A); // seconds for d metres, speeding up
float halt(float d, float v);

// to come to rest d ahead

// Does somebody come to the path across a junction in less than `me` seconds
// who is not on the lane before it yet? more: metres from the start of that
// lane.

// The junction in front: lights, room beyond it and whose turn it is. Returns
// the acceleration it allows; hold is set when something other than a light is
// the reason to wait.

// The rules above go by lanes, and lanes of different roads lie on top of each
// other where they meet at a flat angle. This one goes by the bodies: whoever
// has the other in front of him stops.

// A bicycle keeps to the lane for those where there is one beside its own.

// How far he pulls over to stop there: as he wants, but not into a bicycle
// lane.

// Has he heard the siren, and got over the surprise? A learner takes longer.

// Could the siren get past where he is, with him that far right of the middle
// of his lane? Whoever stands beside him counts as well; who drives is gone by
// then.

// Does everybody he waits for wait for him in the end? Then nobody would ever
// go. One of such a ring at a time tries to get out.

// Hands the agent's state to its vehicle.

// ---- decisions
// ---------------------------------------------------------------

// Moves over to lane `to` when that is worth `gain` m/s2 and nobody is in the
// way.

// ---- what happens to them
// ----------------------------------------------------

// The driver leaves the car where it is. mood 0: he has a word with the player
// first; 1: he runs.

// Physics has this car. When it has come to rest its driver collects himself
// and drives on, limps on, or gives up.

// A car that stands more or less along a lane is put back on its rails exactly
// where it is. loose: he has tried to steer back for a while and stands in a
// crossing: any path not too far off his heading will do, or he would leave the
// car there and nobody gets by.

// An abandoned car or motorcycle stands in the way: whoever walks closest goes
// there, gets in and drives on.

// ---- what is drawn
// ----------------------------------------------------------- The drivers
// without a slot in `cars` are written down thirty times a second for as long
// as a replay can reach back.

// Vehicles for the renderer beyond those in the snapshot: far traffic as it was
// at that moment, and the cars at the kerbs.

const std::vector<VehS> &farTraffic(const Snap &s, const View &v);

// ---- signals
// ----------------------------------------------------------------- Lamps in
// the housings of Kit::signalHeads, as instances of a few small meshes. They
// depend on the time and gSignals alone; a clip brings the latter along, see
// ClipTape.
struct SignalArt {
  enum { LAMP = 0, HAND = 3, MAN = 4, LEFT = 5, BOX = 6 };
  GpuMesh m[7];
  std::vector<std::vector<Kit::SignalHead>> head;
  void init();
};
extern SignalArt signalArt;
// Behind a bus or a truck the camera rides at the height of the lights, and one
// of them could fill the whole picture.
float overSignals(vec3 eye);
