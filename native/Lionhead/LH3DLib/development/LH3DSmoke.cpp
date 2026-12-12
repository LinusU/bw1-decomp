// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Lionhead/LH3DLib/development/LH3DMist.h>
#include <Lionhead/LH3DLib/development/LH3DSmoke.h>

// BW1W120 00e9a100 BW1M119 012d35ec (LHCombined Release)
LHPoint g_pos_hand(-10000.0f, 0.0f, 0.0f);
// BW1W120 00e9a110 BW1M119 012d35f8 (LHCombined Release)
LHPoint g_wind_hand(1.0f, 0.0f, 0.0f);
// BW1W120 00e9a120 BW1M119 012d3604 (LHCombined Release)
LH3DMist* LH3DMist::g_first_mist;
