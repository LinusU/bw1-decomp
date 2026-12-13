// Native implementation of the fire effect functions that upstream has not decompiled yet.
#include <Black/EffectValues.h>
#include <Black/FireEffect.h>
#include <Black/MapCoords.h>
#include <Black/Object.h>

// What an object has to be able to receive to catch fire; the same values the fire's own spreading uses.
static EffectValues NearFireBurnValues(EFFECT_TYPE_BURN, 100.0f, NULL, 1.0f, NULL);

// Lets an object that has just appeared catch fire from any burning object standing where it does.
// BW1W120 00730860 BW1M119 0101c060
void FireEffect::CheckToSeeIfObjectIsNearOnFireObject(Object* object)
{
	if (!object->IsEffectReceiver(&NearFireBurnValues))
	{
		return;
	}
	MapCoords pos;
	object->GetDefaultFireCentrePos(&pos);
	if (!pos.InBounds())
	{
		return;
	}
	for (Object* other = pos.FindType(OBJECT_TYPE_ANY, NULL); other != NULL;
	     other = pos.FindType(OBJECT_TYPE_ANY, other))
	{
		if (other != object && other->GetFireEffect() != NULL)
		{
			other->GetFireEffect()->ApplyHeatToCloseObject(object);
		}
	}
}
