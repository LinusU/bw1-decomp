// Native, non-matching implementations of the GMagicForestInfo functions that upstream has not decompiled yet.
#include <Black/MagicForestInfo.h>

#include <Black/MapCoords.h>
#include <Black/Object.h>
#include <Black/SpellForest.h>
#include <Black/Utils.h>

// Nothing can be planted within the reach of a building.
// BW1W120 005fadf0 BW1M119 inlined
static bool32_t IsClearOfAbodes(const MapCoords& coords)
{
	for (Object* abode = coords.FindType(OBJECT_TYPE_ABODE, NULL); abode != NULL;
	     abode = coords.FindType(OBJECT_TYPE_ABODE, abode))
	{
		MapCoords centre;
		centre.Clear();
		abode->GetDefaultFireCentrePos(&centre);
		if (abode->Get2DRadius() > GUtils::GetDistanceInMetres(coords, centre))
		{
			return false;
		}
	}
	return true;
}

// BW1W120 005fae80 BW1M119 013b4900
bool32_t GMagicForestInfo::CanCast(const MapCoords& coords, GameThing* caster) const
{
	return coords.InBounds() && coords.IsLand() && IsClearOfAbodes(coords) && SpellForest::ValidPlaceForTree(coords);
}
