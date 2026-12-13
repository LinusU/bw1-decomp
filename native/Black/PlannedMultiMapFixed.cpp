// Native implementation of the planned multi-map-fixed constructors that upstream has not decompiled yet.
#include <Black/Game.h>
#include <Black/MapCoords.h>
#include <Black/MultiMapFixedInfo.h>
#include <Black/FootpathLink.h>
#include <Black/MultiMapFixed.h>
#include <Black/PlannedMultiMapFixed.h>
#include <Black/Town.h>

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
