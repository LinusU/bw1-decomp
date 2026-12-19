#include "PlayerComputer.h"

#include <windows.h> /* For min */

#include "Citadel.h"
#include "CitadelHeart.h"
#include "Creature.h"
#include "Game.h"
#include "Object.h"
#include "Player.h"
#include "MapCoords.h"
#include "Town.h"
#include "WorshipSpellIcon.h"
#include "Utils.h"

#define COMPUTER_PLAYER_THROWN_AT_MAX_TURNS 20.0f

float GComputerPlayer::FindOtherPlayerAndReturnHowMuchStuffHeIsThrowingAtMe(CPDesireNode& node)
{
	Citadel* citadel = Player->citadel.Get();
	if (citadel != NULL)
	{
		CitadelHeart* heart = citadel->heart.Get();
		if (heart != NULL)
		{
			uint32_t lastImpactTurn = heart->LastImpactTurn;
			if (lastImpactTurn != 0)
			{
				float turnsSinceImpact = GGame::g_game->GetGameTurn() - lastImpactTurn;
				if (turnsSinceImpact > 20.0f)
				{
					float desire = turnsSinceImpact * (1.0f / 600.0f);
					desire = min(desire, 1.0f);
					float result = 1.0f - desire;
					node.RelevantObject = heart;
					return result;
				}
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindOtherPlayerAndReturnHowMuchAggressiveMagicHeIsChuckingAtMe(CPDesireNode& node)
{
	return 0.0f;
}

float GComputerPlayer::FindOtherCreatureAndReturnHowAggressiveAndNear(CPDesireNode& node)
{
	float     best = 0.0f;
	Creature* best_creature = NULL;
	float     max_distance = GetPlayer()->InfluencePower + 1.0f;
	for (LHLinkedNode<Creature*>* list_node = Creature::CreatureList.GetStart(); list_node != NULL;
	     list_node = list_node->next.Get())
	{
		Creature* creature = list_node->payload;
		if (creature == GetCreature())
		{
			continue;
		}
		GPlayer* owner = Player;
		if (creature->Pos.CalculateMostInfluentialPlayer() != owner)
		{
			continue;
		}
		if (owner->citadel.Get() == NULL)
		{
			continue;
		}
		if (creature->GetPlayer() != NULL && creature->GetPlayer()->IsAllied(GetPlayer()) == true)
		{
			continue;
		}
		float distance = creature->Pos.GetDistance(Player->citadel.Get()->Pos);
		float score = GUtils::GetDistanceModifier(distance, max_distance);
		for (Town* town = Player->towns.head; town != NULL; town = town->next)
		{
			distance = creature->Pos.GetDistance(town->GetAreaCentre());
			if (town->GetRadius() * 1.2f > distance)
			{
				score = score + 1.0f;
			}
			score = GUtils::GetDistanceModifier(distance, town->influence) + score;
		}
		if (score > best)
		{
			best = score;
			best_creature = creature;
		}
	}
	if (best_creature == NULL)
	{
		return 0.0f;
	}
	node.RelevantObject = best_creature;
	if (best < 1.0f)
	{
		return best;
	}
	return 1.0f;
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchMannaForPhysicalShieldSpell(CPDesireNode& node)
{
	Object* object = dynamic_cast<Object*>(node.GetParentObject());
	if (object != NULL)
	{
		if (!IsSpellAtPos(object->Pos, MAGIC_TYPE_PHYSICAL_SHIELD, 0.0f))
		{
			return min(FindSpellIconAndReturnDesireToCast(node, MAGIC_TYPE_PHYSICAL_SHIELD, object->Pos) * 2.0f, 1.0f);
		}
	}
	return 0.0f;
}

float GComputerPlayer::DesireToThrowObjectToDamageCreature(Object* object)
{
	if (object->CanBeThrownByPlayer())
	{
		if (object->PhysicallyDestroysAbodes() || object->IsTree())
		{
			return object->GetWeight();
		}
	}
	return 0.0f;
}

float GComputerPlayer::DesireToThrowObjectToImpress(Object* object)
{
	if (object->CanBeThrownByPlayer())
	{
		if (!object->PhysicallyDestroysAbodes())
		{
			return object->GetImpressiveValue() + object->GetArtifactImpressiveModifier();
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindThingToThrowAndReturnNearnessAndSizeOfObject(CPDesireNode& node)
{
	float     nearness = 1.0f;
	Creature* target = dynamic_cast<Creature*>(node.GetParentObject());
	Creature* mine = GetPlayer()->creature.Get();
	if (target != NULL)
	{
		bool near_enough = true;
		if (mine != NULL)
		{
			float distance = target->Pos.GetDistance(mine->Pos);
			float limit = (GetHeightOfCreatureIgnoringShrinkingNearCitadel(*mine) +
			               GetHeightOfCreatureIgnoringShrinkingNearCitadel(*target)) *
			              2.0f;
			if (limit <= 30.0f)
			{
				limit = 30.0f;
			}
			else
			{
				limit = (GetHeightOfCreatureIgnoringShrinkingNearCitadel(*mine) +
				         GetHeightOfCreatureIgnoringShrinkingNearCitadel(*target)) *
				        2.0f;
			}
			near_enough = !(distance < limit);
		}
		if (!near_enough)
		{
			return 0.0f;
		}
		MapCoords nearest;
		nearest.SetWholeX(0);
		nearest.SetWholeZ(0);
		nearest.SetAltitude(0.0f);
		if (!GetPlayer()->FindNearestPosInsideInfluence(target->Pos, nearest))
		{
			return 0.0f;
		}
		nearness = ActionEffectivenessAtPosTowards(nearest, target->Pos);
	}
	Object* found =
		GetHandPos().FindObjectForComputerPlayer(*this, &GComputerPlayer::DesireToThrowObjectToDamageCreature, 250.0f);
	if (found == NULL)
	{
		return 0.0f;
	}
	node.RelevantObject = found;
	return nearness;
}

bool32_t GComputerPlayer::CastShieldToProtect(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	Object*           object = dynamic_cast<Object*>(node.GetParentObject());
	if (!ValidateObject(object != NULL, "No Object Set") || !ValidateObject(icon != NULL, "No Icon Set"))
	{
		return 0;
	}
	float      radius = object->GetRadius() * 2.0f;
	MAGIC_TYPE type = icon->GetMagicType();
	if (!ValidateObject(!IsSpellAtPos(object->GetInteractPos(), type, radius), "Spell Shield aready there"))
	{
		return 0;
	}
	ActionState->AddSubAction(PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT,
	                          PlayerSubActionArgument::CreateList(NEW(236) PlayerSubActionArgument(icon)));
	ActionState->AddSubAction(PLAYER_SUB_ACTION_CAST_SHIELD_AT_POS,
	                          PlayerSubActionArgument::CreateList(
								  NEW(238) PlayerSubActionArgument(object->GetInteractPos().GetLHPoint()),
								  NEW(239) PlayerSubActionArgument((int)type), NEW(240) PlayerSubActionArgument(radius),
								  NEW(241) PlayerSubActionArgument(icon)));
	return 1;
}

bool32_t GComputerPlayer::UseCreatureAsDiversionAgainstPlayer(CPDesireNode& node)
{
	return false;
}

bool32_t GComputerPlayer::ThrowRockAtCreature(CPDesireNode& node)
{
	GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetRelevantObject());
	GameThing*        parentObject = node.GetParentObject();
	if (ValidateObject(object != NULL, "Nothing to throw"))
	{
		if (ValidateObject(parentObject != NULL, "No town"))
		{
			Creature* creature = parentObject->CastCreature();
			ValidateObject(creature != NULL, "No creature");
			if (creature != NULL)
			{
				LHPoint point = creature->Pos.GetLHPoint();
				if (ActionPickupObject(object))
				{
					ActionState->AddSubAction(
						PLAYER_SUB_ACTION_THROW_OBJECT_IN_HAND_AT_POS,
						PlayerSubActionArgument::CreateList(NEW(270) PlayerSubActionArgument(point)));
					return true;
				}
			}
		}
	}
	return false;
}

float GComputerPlayer::FindThingToThrowAtTownAndReturnNearnessAndSizeOfObject(CPDesireNode& node)
{
	MapCoords villagers;
	MapCoords nearest;
	nearest.SetWholeX(0);
	nearest.SetWholeZ(0);
	nearest.SetAltitude(0.0f);
	Town* town = dynamic_cast<Town*>(node.GetParentObject());
	if (town == NULL)
	{
		return 0.0f;
	}
	float flying_boredom = town->belief.BoredomMultiplier[REACTION_REACT_TO_FLYING_OBJECT];
	float nearness = town->GetPosWhereVillagersAre(GetHandPos(), villagers);
	if (nearness < 1.0f)
	{
		nearness = town->GetPosWhereVillagersAre(GetHandPos(), villagers);
		if (nearness <= 0.01f)
		{
			return 0.0f;
		}
	}
	else
	{
		nearness = 1.0f;
	}
	if (!GetPlayer()->FindNearestPosInsideInfluence(villagers, nearest))
	{
		return 0.0f;
	}
	float   score = ActionEffectivenessAtPosTowards(nearest, villagers) * (nearness * flying_boredom);
	Object* found =
		ActionState->Pos.FindObjectForComputerPlayer(*this, &GComputerPlayer::DesireToThrowObjectToImpress, 250.0f);
	if (found == NULL)
	{
		return 0.0f;
	}
	node.RelevantObject = found;
	node.Argument.PointValue = villagers.GetLHPoint();
	return score;
}

float GComputerPlayer::DesireToThrowObjectToDamageTown(Object* object)
{
	if (object->CanBeThrownByPlayer() && object->PhysicallyDestroysAbodes())
	{
		return object->GetWeight();
	}
	return 0.0f;
}
