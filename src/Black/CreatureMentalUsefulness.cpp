#include "GameTimeConstants.h"
#include "CreatureAttitudeConstants.h"
#include "CreatureMental.h"

#include "ColourConstants.h" /* For White */

#include "Creature.h"
#include "CreatureInitialDesireInfo.h"
#include "CreatureMentalBelief.h"
#include "InterfaceStatus.h"
#include "LeashStatus.h"
#include "Object.h"
#include "Utils.h"
#include <Black/CreatureDesireTableEntry.h>

#define CREATURE_ALREADY_INSPECTED_USEFULNESS     0.01f

const float MinimumUsefulness = 0.1f;

float CreatureMental::GetActivityObjectUsefulness(CreatureBelief* object, CREATURE_DESIRES desire)
{
	if (desire < NUM_CREATURE_DESIRES && CreatureInitialDesireInfo::GetInfo()[desire].Social != false &&
	    object->AssociatedBeliefs.count == 0 && object->GetType() != CREATURE_BELIEF_TYPE_CREATURE)
	{
		return 0.0f;
	}

	GInterfaceStatus* status = creature.Get()->GetInterfaceStatusLeashOn();
	if (status != NULL && status->LeashStatus->ObjectAttachedTo != NULL)
	{
		CreatureBelief* belief = GetBeliefAboutObject(status->LeashStatus->ObjectAttachedTo);
		if (belief != NULL)
		{
			CreatureBelief* associated = creature.Get()->AddBeliefAboutAssociatedObject(belief);
			if (associated != NULL && associated != object)
			{
				return 0.0f;
			}
		}
	}

	if (creature.Get()->IsConfinedToArea() != false &&
	    GUtils::GetDistanceInMetres(creature.Get()->Pos, object->Pos) > creature.Get()->ConfinementRadius)
	{
		if (desire != CREATURE_DESIRE_TO_HANG_AROUND_AT_HOME || object->Pointer->IsCitadelPart() == false)
		{
			return 0.0f;
		}
	}

	if (desire == CREATURE_DESIRE_ANGER && object->Pointer != NULL && object->Pointer->IsCreature() != false)
	{
		Creature* other = object->Pointer->CastCreature();
		if (other != NULL && (creature.Get()->Friends.IsThisInList(other) != false ||
		                      other->Friends.IsThisInList(creature.Get()) != false))
		{
			return 0.0f;
		}
	}

	DecisionTreeCollection* collection = &decision_tree_collection;
	return collection->ConvertUtilityToUsefulness(collection->GetActivityObjectUtility(object, desire));
}

float CreatureMental::GetUsefulnessOfUsingObject(CreatureBelief* object, CREATURE_ACTION action)
{
	return MinimumUsefulness;
}

// How useful an object is to act on for a desire: what the desire's own table says, what the creature has learnt about
// such objects, and how near the object is.
// BW1W120 004e9a70 BW1M119 01271bf0
float CreatureMental::GetObjectToActOnUsefulness(CreatureBelief* object, CREATURE_DESIRES desire)
{
	Creature* owner = creature.Get();
	if (owner->IsConfinedToArea() && GUtils::GetDistanceInMetres(owner->Pos, object->Pos) > owner->ConfinementRadius &&
	    !(desire == CREATURE_DESIRE_TO_HANG_AROUND_AT_HOME && object->Pointer->IsCitadelPart()))
	{
		return 0.0f;
	}

	float multiplier = 1.0f;
	float (GameThingWithPos::*usefulness_multiplier)(Creature*) =
		CreatureDesireTableEntry::Table[desire].UsefulnessMultiplier;
	if (usefulness_multiplier != NULL)
	{
		multiplier = (object->Pointer->*usefulness_multiplier)(owner);
	}
	if (desire == CREATURE_DESIRE_CURIOSITY)
	{
		Object* thing = dynamic_cast<Object*>(object->Pointer);
		if (thing != NULL && !thing->IsDoingSomethingInteresting(owner) &&
		    ObjectsInspected.Inspected[thing->GetCreatureBeliefType()] != 0)
		{
			multiplier = CREATURE_ALREADY_INSPECTED_USEFULNESS;
		}
	}
	float distance_priority = CalculateDistancePriority(desire, object);
	float utility =
		decision_tree_collection.agendas[DECISION_TREE_TYPE_ACTION_OBJECT].contents[desire]->BestTree.CalculateUtility(
			object);
	return decision_tree_collection.ConvertUtilityToUsefulness(utility) * distance_priority * multiplier;
}
