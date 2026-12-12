// Native, non-matching implementations of the Living reaction functions that upstream has not decompiled yet.
#include <Black/Living.h>

#include <Black/Game.h>
#include <Black/MapCoords.h>
#include <Black/Reaction.h>
#include <Black/ReactionFunction.h>
#include <Black/Utils.h>

// BW1W120 005f1270 BW1M119 0104e360
void Living::ProcessReaction()
{
	if (reaction.Get() == NULL)
	{
		return;
	}
	if (!reaction->IsAvailable())
	{
		StopReacting();
		return;
	}
	GameThingWithPos* object = ReactionObject.Get();
	if (object == NULL || !object->IsAvailable())
	{
		StopReactingAndSetState();
		return;
	}
	int32_t game_turns_reacting = GGame::g_game->data.GameTurn - GetGameTurnReactionStarted(reaction->type);
	float   distance = GUtils::GetDistanceInMetres(Pos, object->Pos);
	int32_t game_turns_to_react = (this->*ReactionFunction::Functions[reaction->type].NumGameTurnsToReactFunction)(
		object, reaction->type, distance);
	if (game_turns_reacting > game_turns_to_react)
	{
		StopReactingAndSetState();
	}
}
