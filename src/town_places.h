#pragma once
// Shops, pickups, tapes, skate spots and races of a city pack: the lists of New
// York, seated on the pavements of the city that is loaded. Offsets from the
// start are kept, so what was round the corner there is round the corner here.
bool townLot(vec3 c, float r);

vec3 townLotNear(vec3 p, float r);

void seatPlaces();

// Things of the city's file that have something to say to whoever comes near,
// once each time he comes.
void greet(vec3 p);
