// Native, non-matching implementations of the GMagicObjectInfo functions that upstream has not decompiled yet.
#include <Black/MagicObjectInfo.h>

#include <Black/MapCoords.h>

// BW1W120 005fba00 BW1M119 013b63e0
bool32_t GMagicObjectInfo::CanCast(const MapCoords& coords, GameThing* caster) const
{
	return coords.IsLand() != 0;
}
