// Native implementations of CreatureMental functions that upstream has not decompiled yet.
#include <Black/CreatureMental.h>

#include <Black/Arena.h>
#include <Black/Citadel.h>
#include <Black/Creature.h>
#include <Black/CreatureLook.h>
#include <Black/CreatureMentalBelief.h>
#include <Black/CreaturePhysical.h>
#include <Black/CreatureSubAction.h>
#include <Black/Creature3D.h>
#include <Black/CreatureDesireTableEntry.h>
#include <Black/Town.h>
#include <Black/Utils.h>
#include <Black/Villager.h>

#define CREATURE_LOST_TRACKED_OBJECT_FEAR_DIVISOR 1.3f
#define CREATURE_ALREADY_INSPECTED_USEFULNESS     0.01f

static bool IsDeleted(const GameThing* thing)
{
	return (thing->Flags & GAME_THING_FLAG_UNAVAILABLE) != 0;
}

// Clears a pointer to a deleted object and reports whether it did so.
template <typename T> static bool ClearIfDeleted(T*& thing)
{
	if (thing != NULL && IsDeleted(thing))
	{
		thing = NULL;
		return true;
	}
	return false;
}

static bool IsBeliefDeleted(const CreatureBelief* belief)
{
	return belief != NULL && belief->Pointer != NULL && IsDeleted(belief->Pointer);
}

template <typename T> static void RemoveDeletedFromList(LHLinkedList<T*>& list)
{
	LHLinkedNode<T*>* next;
	for (LHLinkedNode<T*>* node = list.GetStart(); node != NULL; node = next)
	{
		next = node->next.Get();
		if (IsDeleted(node->payload))
		{
			list.Remove(node->payload);
		}
	}
}

// BW1W120 004d83c0 BW1M119 01256b70
void CreatureMental::RemoveBeliefsAboutDeletedObjects()
{
	bool32_t changed = false;
	for (unsigned long list_index = 0; list_index < sizeof(beliefs.lists) / sizeof(beliefs.lists[0]); list_index++)
	{
		CreatureBeliefList& list = beliefs.lists[list_index];
		CreatureBelief*     next;
		for (CreatureBelief* belief = list.Head; belief != NULL; belief = next)
		{
			next = belief->Next;
			if (!IsDeleted(belief->Pointer))
			{
				continue;
			}
			if (IsBeliefCurrentlyUsedInAgenda(belief))
			{
				changed = true;
			}
			bool32_t plan_cleared = false;
			for (unsigned long desire = 0; desire < NUM_CREATURE_DESIRES; desire++)
			{
				if (belief->IsUsedInPlan((CREATURE_DESIRES)desire))
				{
					agenda.PlanState.plans[desire].Clear();
					plan_cleared = true;
				}
			}
			if (plan_cleared)
			{
				agenda.PlanState.Initialise(this);
			}
			list.Remove(belief);

			CreaturePhysical* physical = creature.Get()->physical;
			if (belief->Pointer == physical->Creature3d->HeldObject || belief->Pointer == physical->ObjectCarried)
			{
				physical->ObjectCarried = NULL;
				physical->Creature3d->HeldObject = NULL;
				changed = true;
			}
			if (agenda.ForcedActionBelief == belief)
			{
				agenda.ForcedActionFunction = NULL;
				agenda.ForcedActionBelief = NULL;
			}
			DeleteBelief(belief);
		}
	}

	CreatureSubActionAgenda& sub_actions = agenda.SubActionAgenda;
	for (unsigned long i = sub_actions.GetSubActionIndex(); i < sub_actions.NumSubActions; i++)
	{
		CreatureSubAction& sub_action = sub_actions.SubActions[i];
		if (sub_action.Belief != NULL && sub_action.Belief->Pointer != NULL &&
		    !sub_action.Belief->Pointer->IsAvailable())
		{
			sub_actions.ClearSubActionAgenda();
			changed = true;
		}
		if (sub_action.OrderTarget != NULL && IsDeleted(sub_action.OrderTarget))
		{
			sub_actions.ClearSubActionAgenda();
			changed = true;
		}
	}

	Creature* owner = creature.Get();
	if (changed)
	{
		if (agenda.CurrentPlan.CreatureDesire == CREATURE_DESIRE_FEAR)
		{
			desires.MakeDesireLeastDominant(CREATURE_DESIRE_FEAR, owner->GetInfo(),
			                                CREATURE_LOST_TRACKED_OBJECT_FEAR_DIVISOR);
		}
		owner->SendCandidateHelpScript(CREATURE_HELP_TYPE_FAILURE_EXPLANATION,
		                               CREATURE_FAILURE_EXPLANATION_CREATURE_LOST_OBJECT_HE_WAS_TRACKING, NULL, NULL,
		                               0);
		ReconsiderDecision();
	}

	RemoveDeletedFromList(owner->ControlledVillagers);

	if (LookState.ScriptFocus && LookState.ScriptFocusType == CREATURE_LOOK_FOCUS_TYPE_OBJECT &&
	    LookState.ScriptFocusObject != NULL && IsDeleted(LookState.ScriptFocusObject))
	{
		LookState.ScriptFocusObject = NULL;
		LookState.ScriptFocus = false;
	}
	if (agenda.MimicState.Mimicking && ClearIfDeleted(agenda.MimicState.Object))
	{
		ReconsiderDecision();
	}
	ClearIfDeleted(owner->InteractingObject);
	ClearIfDeleted(agenda.CreatedObject);
	ClearIfDeleted(AttitudeToPlayer.ObservedAction.Object);
	ClearIfDeleted(AttitudeToPlayer.ObservedAction.AssociatedObject);
	ClearIfDeleted(agenda.ObjectToThrowInPile);

	CreatureBelief* previous_beliefs[] = {agenda.PreviousPlan.ActivityObject, agenda.PreviousPlan.ObjectToActOn,
	                                      agenda.PreviousPlan.ObjectToUse};
	for (CreatureBelief* belief : previous_beliefs)
	{
		if (IsBeliefDeleted(belief))
		{
			agenda.PreviousPlan.Clear();
		}
	}

	ClearIfDeleted(owner->LastTownSeen);
	ClearIfDeleted(owner->LastCitadelSeen);
	ClearIfDeleted(owner->LastTownImpressed);

	if (owner->ReactionObject.Get() != NULL && !owner->ReactionObject.Get()->IsAvailable())
	{
		owner->StopReacting();
		owner->FinishActionUnsuccessfully("lost reaction object", true, true);
	}

	if (IsBeliefDeleted(agenda.belief))
	{
		agenda.belief = NULL;
	}
	ClearIfDeleted(agenda.SpellSeedTown);
	if (IsBeliefDeleted(CitadelHeartBelief))
	{
		CitadelHeartBelief = NULL;
	}
	ClearIfDeleted(VisionState.ThingToLookAt.Thing);

	RemoveDeletedFromList(owner->Friends);

	ClearIfDeleted(owner->arena);
	ClearIfDeleted(owner->LastDroppedObject);
	ClearIfDeleted(owner->LastCreatureTargetObject);
	ClearIfDeleted(agenda.SubActionAgenda.Partner);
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
