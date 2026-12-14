// Native implementation of the fire effect functions that upstream has not decompiled yet.
#include <math.h>
#include <stdlib.h>

#include <Black/EffectValues.h>
#include <Black/FireEffect.h>
#include <Black/FireGraphic.h>
#include <Black/MapCoords.h>
#include <Black/Object.h>
#include <Black/Reaction.h>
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

// BW1W120 00732ab0 BW1M119 inlined
void FireEffect::SetNextCaused(FireEffect* fire)
{
	NextCaused = fire;
}

// BW1W120 00732ac0 BW1M119 inlined
void FireEffect::SetFirstCaused(FireEffect* fire)
{
	FirstCaused = fire;
}

// BW1W120 00732ad0 BW1M119 011512f0
FireEffect* FireEffect::GetNextCaused()
{
	return NextCaused;
}

// BW1W120 00732ae0 BW1M119 011512b0
FireEffect* FireEffect::GetFirstCaused()
{
	return FirstCaused;
}

// BW1W120 00730a40 BW1M119 01154860
bool32_t FireEffect::IsHeadOfGroup()
{
	return GetFirstCaused() == this;
}

// The temperature at or above which an object counts as burning, whatever it is made of.
#define FIRE_ALWAYS_BURNING_TEMPERATURE 100.0f

// BW1W120 00730380 BW1M119 01155cb0
bool32_t FireEffect::IsAboveReactionTemperature()
{
	return Temperature >= FIRE_ALWAYS_BURNING_TEMPERATURE || GetObjectCombustionTemperature() <= Temperature;
}

// BW1W120 007303b0 BW1M119 01155be0
bool32_t FireEffect::IsLessThanReactionTemperature()
{
	return Temperature < FIRE_ALWAYS_BURNING_TEMPERATURE && GetObjectCombustionTemperature() > Temperature;
}

// BW1W120 00730600 BW1M119 01155710
float FireEffect::GetObjectsTotalHeat()
{
	return (GetObjectTemperature() - GetObjectMapTemperature()) * GetObjectHeatCapacity();
}

#define FIRE_SMOULDER_FRACTION        0.8f
#define FIRE_LIFE_FRACTION_MULTIPLIER 2.0f

// How far the burning object is from smouldering to blazing, from 0 to 1.
// BW1W120 007303e0 BW1M119 01155a90
float FireEffect::GetFireFraction()
{
	float smoulder = GetObjectCombustionTemperature() * FIRE_SMOULDER_FRACTION;
	float fraction = (Temperature - smoulder) / (GetObjectCombustionCeiling() - smoulder);
	float life_limit = BurningObject->GetLife() * FIRE_LIFE_FRACTION_MULTIPLIER;
	if (life_limit <= fraction)
	{
		fraction = life_limit;
	}
	if (fraction <= 0.0f)
	{
		return 0.0f;
	}
	return fraction < 1.0f ? fraction : 1.0f;
}

// Hands the fire that burns one object over to another, such as a tree that is replaced by its dead tree.
// BW1W120 007308f0 BW1M119 01154bb0
void FireEffect::CopyFromObjectToObject(Object* from, Object* to)
{
	if (from == NULL || to == NULL)
	{
		return;
	}
	FireEffect* fire = from->GetFireEffect();
	if (fire == NULL)
	{
		return;
	}
	FireEffect* copy = to->GetFireEffect();
	if (copy == NULL)
	{
		copy = Create(to, fire->GetPlayer(), fire->Source);
		if (copy == NULL)
		{
			return;
		}
	}
	fire->AddToMyFireGroup(copy);
	if (copy->Temperature < fire->Temperature)
	{
		copy->Temperature = fire->Temperature;
	}
	copy->PreviousTemperature = copy->Temperature;
}

// BW1W120 00730960 BW1M119 01154a80
void FireEffect::MoveFromObjectToObject(Object* from, Object* to)
{
	if (from == NULL || to == NULL)
	{
		return;
	}
	FireEffect* fire = from->GetFireEffect();
	if (fire == NULL)
	{
		return;
	}
	to->fire_effect = fire;
	from->fire_effect = NULL;
	if (fire->FireReaction != NULL)
	{
		fire->FireReaction->SetInitiatingObject(to);
	}
	fire->BurningObject = to;
}
