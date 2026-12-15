#include "GameTimeConstants.h"
#include "PlannedMultiMapFixed.h"

#include "LandscapeConstants.h" /* For LandscapeExtent */
#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "FootpathLink.h"
#include "MultiMapFixedInfo.h"
#include "Game.h"

void PlannedMultiMapFixed::Draw() {}

bool32_t PlannedMultiMapFixed::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadIt(YAngle);
		file.ReadIt(scale);
		file.ReadIt(WasConstructed);
		file.ReadIt(field_0x34);
		file.ReadIt(CreationTurn);
		file.ReadPtr((GameThing**)&FootpathLink);
		file.ReadInfo((const GBaseInfo**)&info);
		return true;
	}
	return false;
}

bool32_t PlannedMultiMapFixed::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WriteIt(YAngle);
		file.WriteIt(scale);
		file.WriteIt(WasConstructed);
		file.WriteIt(field_0x34);
		file.WriteIt(CreationTurn);
		file.WritePtr(FootpathLink.Get());
		file.WriteInfo(info.Get());
		return true;
	}
	return false;
}

// BW1W120 00648780 BW1M119 0111f0f0
PlannedMultiMapFixed::PlannedMultiMapFixed(const MapCoords& coords, const GMultiMapFixedInfo* info_, float y_angle,
                                           float scale_)
{
	Pos = coords;
	WasConstructed = false;
	FootpathLink.Clear();
	YAngle = y_angle;
	scale = scale_;
	CreationTurn = GGame::g_game->data.GameTurn;
	info.Set(info_);
	field_0x34 = 0;
}

// BW1W120 00648910 BW1M119 inlined
float PlannedMultiMapFixed::GetDesireToBeRepaired()
{
	if (WasConstructed)
	{
		return info->DesireToBeRepaired;
	}
	return 0.0f;
}

// BW1W120 00648c50 BW1M119 0111e740
void PlannedMultiMapFixed::PostCreatePlanned(MultiMapFixed& fixed)
{
	if (fixed.FootpathLink != NULL)
	{
		fixed.FootpathLink->ToBeDeleted(true);
	}
	fixed.FootpathLink = FootpathLink.Get();
	FootpathLink.Clear();
	Town* town = GetTown();
	if (town != NULL)
	{
		town->CheckWhenNewBuildingCreated(fixed);
	}
}
