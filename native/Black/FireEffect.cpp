// Native implementation of the fire effect functions that upstream has not decompiled yet.
#include <math.h>
#include <stdlib.h>

#include <Black/EffectValues.h>
#include <Black/FireEffect.h>
#include <Black/FireGraphic.h>
#include <Black/MapCoords.h>
#include <Black/Object.h>
#include <Black/Villager.h>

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

// Warms or cools the burning object by the heat, but by no more than the limit asks for.
// BW1W120 00730630 BW1M119 01155630
void FireEffect::AddHeat(float heat, float max_change)
{
	float change = heat / GetObjectHeatCapacity();
	if (fabsf(max_change) < fabsf(change))
	{
		change = max_change;
	}
	Temperature += change;
}

// Heats an object that an effect hits, setting it alight when the effect carries enough fire.
// BW1W120 00730670 BW1M119 01155470
void FireEffect::ApplyEffectToFireEffectIfNecessary(Object* object, EffectValues& values)
{
	Object* target = (Object*)object->GetActualObjectToEffect(values.GetCausedPlayer(), true);
	if (target == NULL)
	{
		return;
	}
	float temperature = ConvertToTemperature(values);
	if (temperature == 0.0f)
	{
		return;
	}
	FireEffect* fire = target->GetFireEffect();
	if (fire == NULL)
	{
		if (temperature <= 0.0f)
		{
			return;
		}
		fire = Create(target, values.GetPlayer(), values.AppliedBy);
		if (fire == NULL)
		{
			return;
		}
	}
	float difference = fire->GetObjectMapTemperature() + temperature - fire->GetObjectTemperature();
	fire->AddHeat(ConvertTempDiffToHeatValue(difference), difference);
	if (target->IsVillager(NULL) && ((Villager*)target)->GetFinalState() != VILLAGER_STATE_ON_FIRE)
	{
		((Villager*)target)->SetupOnFire(NULL);
	}
}

// Sets an object alight, lighting it up to the given fraction of the way from its combustion temperature to its
// combustion ceiling.
// BW1W120 0072ef60 BW1M119 01157d90
void FireEffect::SetOnFire(Object* object, float temperature)
{
	FireEffect* fire = object->GetFireEffect();
	if (fire == NULL)
	{
		fire = Create(object, object->GetPlayer(), NULL);
		if (fire == NULL)
		{
			return;
		}
	}
	fire->Temperature = fire->GetObjectCombustionTemperature() + fire->GetObjectCombustionCeiling() * temperature;
}

// Replaces the flame graphic of the fire. The flames are particles, so BW1_NO_PSYS=1 leaves a fire without any, which
// the fire's own update and drawing cope with; otherwise the flames have to be ported before a fire can start.
// BW1W120 00730ad0 BW1M119 01154630
FireGraphic* FireEffect::CreateSprites()
{
	if (Graphic != NULL)
	{
		delete Graphic;
		Graphic = NULL;
	}
	if (getenv("BW1_NO_PSYS") == NULL)
	{
		BW1_UNIMPLEMENTED("FireGraphic flames");
	}
	return Graphic;
}
