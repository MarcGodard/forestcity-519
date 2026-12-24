// Game controllers on Windows: not read yet. XInput for pads and wheels through DirectInput come here.
#include "../src/plat_pad.h"
int platPads(PlatPad *, int) { return 0; }
const char *platPadNote() { return ""; }
bool platPadTest(const PlatPad *) { return false; }
