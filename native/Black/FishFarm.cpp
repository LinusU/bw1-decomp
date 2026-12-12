// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/FishFarm.h>
#include <Black/FishFarmInfo.h>
#include <Black/Game.h>
#include <Black/MaxFloat.h>
#include <Black/Town.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

// BW1W120 00ccfc78
GFishFarmInfo GFishFarmInfo::Infos[FISH_FARM_INFO_LAST];

// BW1W120 0052c7b0 BW1M119 010e1820
FishFarm* FishFarm::Create(const MapCoords& coords, const GFishFarmInfo* info, Town* town)
{
	MapCoords centred = coords;
	centred.CentreOnMap();
	FishFarm* fish_farm = NEW(126) FishFarm(centred, info, town);
	if (fish_farm != NULL)
	{
		fish_farm->CallVirtualFunctionsForCreation(centred);
	}
	return fish_farm;
}

