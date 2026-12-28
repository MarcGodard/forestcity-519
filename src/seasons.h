#pragma once
// ============================================================================
//  WHAT PEOPLE WEAR OUTSIDE, BY SEASON
//     A Look is who somebody is and what he would wear on a day like any
//     other. outside() turns that into what the weather asks for: a pure function of the look, the season and
//     the day's usual temperature, so it draws no random number of anybody
//     else's and only the clothes change with the season. The wardrobe
//     (street_life.h) keeps the result while he is about.
// ============================================================================

// How warm a day usually is in London, Ontario, kept within what its season stands for.
float usualWarmth();



// Something over what he has on: 1 hoodie, 2 jacket, 3 coat, 5 puffer. What lay on the old top is gone.
void over(Look &l, int topT);



void toque(Look &l, vec3 col);



vec3 pickOf(std::initializer_list<unsigned> c, float k);
// July: what is thick stays at home, the uniforms are the light ones.
Look summery(Look l, const float *u, bool runs);












































// What hangs in the hall in London from November to March: seven of ten black, charcoal, navy or grey, then olive, brown and wine; one in twelve is bright.
vec3 coatColour(bool fem, bool coat, float a, float b);





Look outside_(Look l, float t);



















































































Look outside(const Look &l, float t);




Look outside(const Look &l);
// For who is dressed anew in every picture: the same all season, whatever the date.
Look outsideAll(const Look &l);
// He who has never chosen anything gets a jacket and a toque in winter, but a haircut he paid for stays in sight. Only drawn: the save and the wire know nothing of it.
Look wintered(Look l, bool haircut);







