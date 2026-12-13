// Native, non-matching implementations of the Reaction functions that upstream has not decompiled yet.
#include <Black/Reaction.h>
#include <Black/GameOSFile.h>

#include <Black/Game.h>
#include <Black/GameInfo.h>
#include <Black/GameThingWithPos.h>
#include <Black/Living.h>
#include <Black/Map.h>
#include <Black/MapCellConstants.h>
#include <Black/MapCoords.h>
#include <Black/ReactionFunction.h>
#include <Black/SpellShield.h>
#include <Black/Utils.h>

#define REACTION_PRIORITY_RATIO_SCALE         20.0f
#define REACTION_PRIORITY_RATIO_OFFSET        10.0f
#define REACTION_MIN_SECONDS_BEFORE_SWITCH    10.0f
#define REACTION_MIN_SECONDS_BEFORE_INTERRUPT 1.0f

// BW1W120 006e3f90 BW1M119 0104c620
void Reaction::ApplyReactionToLivingObjectsAtSquare(long x, long z, GameThingWithPos* initiating_object,
                                                    Reaction* spreading_reaction, uint8_t reaction)
{
	MapCell* cell = JustMapXZ((unsigned short)x, (unsigned short)z).ToMap();
	for (Object* object = cell->FirstObjectMobile; object != NULL; object = object->GetMapChild(*cell))
	{
		Living* living = dynamic_cast<Living*>(object);
		if (living == NULL || !living->IsAvailableForReaction((REACTION)reaction))
		{
			continue;
		}
		if (SpellShield::IsThingShieldedFromReactionInitiator(living, initiating_object))
		{
			continue;
		}

		float    distance = (fabsf(GUtils::ConvertWholeDistanceToMeters(living->Pos.z) -
		                           GUtils::ConvertWholeDistanceToMeters(initiating_object->Pos.z)) +
		                     fabsf(GUtils::ConvertWholeDistanceToMeters(living->Pos.x) -
		                           GUtils::ConvertWholeDistanceToMeters(initiating_object->Pos.x))) *
		                    0.5f;
		uint32_t game_turns_before_reacting_again =
			(living->*ReactionFunction::Functions[reaction].NumGameTurnsBeforeReactingAgainFunction)(
				initiating_object, reaction, distance);

		if (living->IsAvailableForBeliefButNotReaction((REACTION)reaction))
		{
			if (living->CanReactAgain(spreading_reaction->type, game_turns_before_reacting_again))
			{
				living->UpdateHowImpressed(spreading_reaction, 1);
			}
			return;
		}

		if (living->reaction.Get() == NULL)
		{
			if (spreading_reaction->Priority(living, distance, NULL) > 0 &&
			    living->CanReactAgain(spreading_reaction->type, game_turns_before_reacting_again))
			{
				if (spreading_reaction->GameTurnStarted == 0)
				{
					spreading_reaction->GameTurnStarted = GGame::g_game->data.GameTurn;
				}
				living->StartReacting((REACTION)reaction, initiating_object, spreading_reaction);
			}
			continue;
		}

		Reaction* current_reaction = living->GetReaction();
		JustMapXZ current_reaction_pos(current_reaction->GetPos());
		float     distance_to_current = GUtils::GetDistanceInMetres(living->Pos, current_reaction_pos);
		float     current_priority =
			(float)living->GetReaction()->Priority(living, distance_to_current, spreading_reaction);
		float new_priority = (float)spreading_reaction->Priority(living, distance, NULL);

		if (spreading_reaction->type == living->GetReaction()->type &&
		    (!ReactionFunction::Functions[spreading_reaction->type].CanSwitchToSameType ||
		     living->reaction.Get() == spreading_reaction))
		{
			continue;
		}
		if (!(current_priority < new_priority))
		{
			continue;
		}

		float seconds_needed =
			current_priority / new_priority * REACTION_PRIORITY_RATIO_SCALE - REACTION_PRIORITY_RATIO_OFFSET;
		if (seconds_needed < REACTION_MIN_SECONDS_BEFORE_SWITCH)
		{
			seconds_needed = REACTION_MIN_SECONDS_BEFORE_SWITCH;
		}
		uint32_t game_turns_per_second = GGameInfo::Info.NumGameTicksPerSecond();
		float    seconds_reacting =
			(float)((GGame::g_game->data.GameTurn - living->GetGameTurnReactionStarted(living->reaction.Get()->type)) /
			        game_turns_per_second);
		if (seconds_reacting < seconds_needed)
		{
			if (seconds_reacting < REACTION_MIN_SECONDS_BEFORE_INTERRUPT ||
			    living->reaction.Get()->type != REACTION_REACT_TO_HAND_PICK_UP)
			{
				continue;
			}
		}

		living->SetReactionDoneWhen((REACTION)reaction);
		living->reaction.Get()->ReactingLivings.Remove(living);
		living->StartReacting((REACTION)reaction, initiating_object, spreading_reaction);
	}
}

// BW1W120 006e4990 BW1M119 0113d580
bool32_t Reaction::Save(GameOSFile& file)
{
	if (!GameThing::Save(file))
	{
		return false;
	}
	file.WritePtr((GameThing*)InitiatingObject);
	uint32_t count = ReactingLivings.GetSize();
	file.WriteIt(count);
	for (int i = (int)count - 1; i >= 0; i--)
	{
		Living* living = ReactingLivings.GetNthMember(i);
		file.WriteSafe((GameThing* const&)living);
	}
	file.WriteIt(Stealth);
	file.WriteIt(type);
	file.WritePtr((GameThing*)ReactionDance.Get());
	file.WriteIt(GameTurnStarted);
	file.WriteIt(Active);
	file.WritePtr((GameThing*)player);
	file.WriteIt(Radius);
	return true;
}

// BW1W120 006e4ba0 BW1M119 0113d100
bool32_t Reaction::Load(GameOSFile& file)
{
	if (!GameThing::Load(file))
	{
		return false;
	}
	file.ReadPtr((GameThing**)&InitiatingObject);
	long count;
	file.ReadIt(count);
	for (; count > 0; count--)
	{
		Living* living;
		file.ReadSafe((GameThing*&)living);
		ReactingLivings.Push(living);
	}
	file.ReadIt(Stealth);
	file.ReadIt(type);
	file.ReadPtr((GameThing**)&ReactionDance);
	file.ReadIt(GameTurnStarted);
	file.ReadIt(Active);
	file.ReadPtr((GameThing**)&player);
	file.ReadIt(Radius);
	return true;
}
