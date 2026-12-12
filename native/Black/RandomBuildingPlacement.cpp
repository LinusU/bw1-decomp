// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/RandomBuildingPlacement.h>
#include <Black/SetupGameData.h>

// BW1W120 00d4f594
GPlayer* RandomBuildingPlacement::PlacementPlayer;

// BW1W120 00d4f128
setupgamedata setupgamedata::Current;
