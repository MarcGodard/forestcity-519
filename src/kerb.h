#pragma once
// ============================================================================
//  CARS AT THE KERB of a city pack
//     Along a street there is room for them where its lanes, as they are painted,
//     leave two metres free. How many stand there goes by the hour. What else
//     needs the kerb (hydrants, drives, stops, corners) is asked when somebody
//     first comes near, as only then is the land there loaded.
// ============================================================================








































float kerbFull(int kind, float h, int day, vec3 p);





// What stands against parking here, 0: nothing. 1 a hydrant, 2 a stop, 3 no kerb near, 4 a drive or not all of it on the road.
int kerbHeld(vec3 &p, float yaw, vec3 h);

































