#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "MagicForestInfo.h"

#include "SpellForest.h"
#include "MapCoords.h"
#include "Object.h"
#include "Utils.h"

Spell* GMagicForestInfo::AllocSpell(GameThing* caster) const
{
	return NEW(14) SpellForest(MagicType, caster);
}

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
