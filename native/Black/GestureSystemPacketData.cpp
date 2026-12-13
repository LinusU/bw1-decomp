// Native, non-matching implementation of the part of GestureSystemPacketData that upstream has not decompiled yet.
#include <Black/GestureSystemPacketData.h>
#include <Black/Landscape.h>
#include <Black/MapCoords.h>

// BW1W120 0057c960 BW1M119 013352b0
void GestureSystemPacketData::SetCastPosition(const MapCoords& coords)
{
	GLandscape::ConvertMapCoordToLandscapePoint(coords, Position);
}
