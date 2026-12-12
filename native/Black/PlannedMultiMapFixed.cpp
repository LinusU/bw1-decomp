// Native implementation of the planned multi-map-fixed constructors that upstream has not decompiled yet.
#include <Black/Game.h>
#include <Black/MapCoords.h>
#include <Black/MultiMapFixedInfo.h>
#include <Black/PlannedMultiMapFixed.h>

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
