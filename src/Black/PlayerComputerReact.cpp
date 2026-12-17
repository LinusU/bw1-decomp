#include "PlayerComputer.h"

#include <windows.h> /* For min */

#include "Citadel.h"
#include "CitadelHeart.h"
#include "ColourConstants.h" /* For White */
#include "Creature.h"
#include "CreatureAttitudeConstants.h"
#include "Game.h"
#include "GameTimeConstants.h"
#include "MapCoords.h"
#include "Object.h"
#include "Player.h"
#include "Town.h"
#include "Utils.h"
#include "WorshipSpellIcon.h"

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
	float     highestThreat = 0.0f;
	float     maxDistance = GetPlayer()->GetInfluencePower() + 1.0f;
	Creature* mostThreatening = NULL;
	for (LHLinkedNode<Creature*>* creatureNode = Creature::CreatureList.GetStart(); creatureNode != NULL;
	     creatureNode = creatureNode->next.Get())
	{
		Creature* creature = creatureNode->payload;
		if (creature != GetCreature() && creature->Pos.CalculateMostInfluentialPlayer() == Player &&
		    Player->GetCitadel() != NULL &&
		    (creature->GetPlayer() == NULL || creature->GetPlayer()->IsAllied(GetPlayer()) != true))
		{
			float citadelDistance = creature->Pos.GetDistance(Player->GetCitadel()->Pos);
			float citadelModifier = GUtils::GetDistanceModifier(citadelDistance, maxDistance);
			float threat = citadelModifier;
			for (Town* town = Player->towns.Get(); town != NULL; town = town->next)
			{
				float townDistance = creature->Pos.GetDistance(town->GetAreaCentre());
				if (townDistance < town->GetRadius() * 1.2f)
				{
					threat += 1.0f;
				}
				float townModifier = GUtils::GetDistanceModifier(townDistance, town->GetInfluence());
				threat += townModifier;
			}
			if (threat > highestThreat)
			{
				highestThreat = threat;
				mostThreatening = creature;
			}
		}
	}
	if (mostThreatening != NULL)
	{
		node.RelevantObject = mostThreatening;
		return min(highestThreat, 1.0f);
	}
	return 0.0f;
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
		if (mine != NULL)
		{
			float distance = target->Pos.GetDistance(mine->Pos);
			if (distance < max((GetHeightOfCreatureIgnoringShrinkingNearCitadel(*mine) +
			                    GetHeightOfCreatureIgnoringShrinkingNearCitadel(*target)) *
			                       2.0f,
			                   COMPUTER_PLAYER_THROW_MIN_CREATURE_DISTANCE))
			{
				return 0.0f;
			}
		}
		MapCoords nearest((unsigned short)0, (unsigned short)0);
		if (!GetPlayer()->FindNearestPosInsideInfluence(target->Pos, nearest))
		{
			return 0.0f;
		}
		nearness = ThrowEffectivenessAtPos(nearest, target->Pos);
	}
	Object* found = GetHandPos().FindObjectForComputerPlayer(
		*this, &GComputerPlayer::DesireToThrowObjectToDamageCreature, COMPUTER_PLAYER_THROW_SEARCH_DISTANCE);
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
	if (ValidateObject(object != NULL, "No Object Set") && ValidateObject(icon != NULL, "No Icon Set"))
	{
		float      radius = object->GetRadius() * 2.0f;
		MAGIC_TYPE magicType = icon->GetMagicType();
		if (ValidateObject(!IsSpellAtPos(object->GetInteractPos(), magicType, radius), "Spell Shield aready there"))
		{
			ActionState->AddSubAction(PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT,
			                          PlayerSubActionArgument::CreateList(NEW(236) PlayerSubActionArgument(icon)));
			ActionState->AddSubAction(PLAYER_SUB_ACTION_CAST_SHIELD_AT_POS,
			                          PlayerSubActionArgument::CreateList(
										  NEW(238) PlayerSubActionArgument(object->GetInteractPos().GetLHPoint()),
										  NEW(239) PlayerSubActionArgument(magicType),
										  NEW(240) PlayerSubActionArgument(radius),
										  NEW(241) PlayerSubActionArgument(icon)));
			return true;
		}
	}
	return false;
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
	Town*     town = dynamic_cast<Town*>(node.GetParentObject());
	if (town == NULL)
	{
		return 0.0f;
	}
	float boredom = town->belief.BoredomMultiplier[REACTION_REACT_TO_FLYING_OBJECT];
	float nearness = min(town->GetPosWhereVillagersAre(GetHandPos(), villagers), 1.0f);
	if (nearness <= COMPUTER_PLAYER_MIN_VILLAGERS_NEARNESS)
	{
		return 0.0f;
	}
	MapCoords nearest((unsigned short)0, (unsigned short)0);
	if (!GetPlayer()->FindNearestPosInsideInfluence(villagers, nearest))
	{
		return 0.0f;
	}
	nearness = ThrowEffectivenessAtPos(nearest, villagers) * (nearness * boredom);
	Object* found = GetHandPos().FindObjectForComputerPlayer(*this, &GComputerPlayer::DesireToThrowObjectToImpress,
	                                                         COMPUTER_PLAYER_THROW_SEARCH_DISTANCE);
	if (found == NULL)
	{
		return 0.0f;
	}
	node.RelevantObject = found;
	node.Argument.PointValue = villagers.GetLHPoint();
	return nearness;
}

float GComputerPlayer::DesireToThrowObjectToDamageTown(Object* object)
{
	if (object->CanBeThrownByPlayer() && object->PhysicallyDestroysAbodes())
	{
		return object->GetWeight();
	}
	return 0.0f;
}
