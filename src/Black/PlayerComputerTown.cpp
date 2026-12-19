#include "SubCollide.h"
#include <windows.h> /* For min, max */

#include "GameTimeConstants.h"
#include "PlayerComputer.h"

#include "Abode.h"
#include "BuildingSite.h"
#include "Citadel.h"
#include "Field.h"
#include "FieldTypeInfo.h"
#include "FishFarm.h"
#include "Forest.h"
#include "Game.h"
#include "InterfaceStatus.h"
#include "Object.h"
#include "PileResource.h"
#include "Player.h"
#include "Rand.h"
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include "PlannedAbode.h"
#include "MagicEffectInfo.h"
#include "Scaffold.h"
#include "Totem.h"
#include "MultiMapFixed.h"
#include "ScaffoldInfo.h"
#include "AbodeInfo.h"
#include "SpellIcon.h"
#include "StoragePit.h"
#include "TotemStatue.h"
#include "Town.h"
#include "TownSpellIcon.h"
#include "TownCentre.h"
#include "Tree.h"
#include "TreeInfo.h"
#include "Utils.h"
#include "Villager.h"
#include "FireEffect.h"
#include "VillagerInfo.h"
#include "VillagerStateTableInfo.h"
#include "Workshop.h"
#include "WorshipSite.h"
#include "WorshipSpellIcon.h"

#if defined(VERSION_BW1W100)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) < 1452 ? (line) : (line) - 1)
#endif
#define COMPUTER_PLAYER_DISTANCE_SIGMOID_THRESHOLD     (-0.9f)
#define COMPUTER_PLAYER_MIN_FIELD_DESIRE               0.1f
#define COMPUTER_PLAYER_FOOD_RATIO_BIAS                0.001f
#define COMPUTER_PLAYER_NEAR_RESOURCE_DISTANCE         250.0f
#define COMPUTER_PLAYER_VILLAGER_SEARCH_STEPS          36
#define COMPUTER_PLAYER_REPAIR_LIFE_THRESHOLD          0.9f
#define COMPUTER_PLAYER_SCAFFOLD_SEARCH_DISTANCE_BONUS 50.0f
#define COMPUTER_PLAYER_SCAFFOLD_MAX_VILLAGERS         175
#define COMPUTER_PLAYER_SCAFFOLD_UNUSABLE_FLAGS                                                                        \
	(GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE | GAME_THING_WITH_POS_FLAG_IN_CREATURE_HAND |               \
	 GAME_THING_WITH_POS_FLAG_IN_PHYSICS)
#define COMPUTER_PLAYER_LOCATION_ATTEMPTS          4
#define COMPUTER_PLAYER_LOCATION_RADIUS_RATIO      (2.0f / 3.0f)
#define COMPUTER_PLAYER_LOCATION_MIN_DISTANCE      0.5f
#define COMPUTER_PLAYER_CAST_REQUEST_SCALE         0.01f
#define COMPUTER_PLAYER_CHARGE_UP_MAX_DISTANCE     200.0f
#define COMPUTER_PLAYER_TAKE_VILLAGER_HAND_SPEED   900.0f
#define COMPUTER_PLAYER_TAKE_VILLAGER_MIN_DISTANCE 50.0f
#define COMPUTER_PLAYER_MIN_REST_DESIRE            0.2f
#define COMPUTER_PLAYER_SHIELD_DESIRE              1.0f
#define COMPUTER_PLAYER_PHYSICAL_SHIELD_DESIRE     0.9f
#define COMPUTER_PLAYER_TAKE_VILLAGER_MIN_REST     0.25f
#define COMPUTER_PLAYER_TAKE_VILLAGER_MAX_DESIRE   0.75
#define COMPUTER_PLAYER_TOWN_DROP_RADIUS_SCALE     1.25
#define COMPUTER_PLAYER_DISCIPLE_MIN_BREEDERS      2.0f
#define COMPUTER_PLAYER_DISCIPLE_SHARE_EPSILON     0.001f
#define COMPUTER_PLAYER_DISCIPLE_ADULT_RATIO       0.5f
#define COMPUTER_PLAYER_DISCIPLE_SHARE_WEIGHT      0.25
#define COMPUTER_PLAYER_TAKE_OVER_SPELL_BONUS      0.5f
#define COMPUTER_PLAYER_TAKE_OVER_INFLUENCE_SCALE  0.85
#define COMPUTER_PLAYER_TAKE_OVER_NEARNESS_SCALE   0.5f
#define COMPUTER_PLAYER_TAKE_OVER_NEARNESS_BASE    0.5

static uint32_t UnusedStatic = 0;

float GComputerPlayer::GetDesireDistanceModifier(float distance, float max_distance)
{
	return GUtils::SigmoidThreshold(COMPUTER_PLAYER_DISTANCE_SIGMOID_THRESHOLD, -(distance / max_distance));
}

float GComputerPlayer::GetDesireDistanceModifier(GameThingWithPos* object)
{
	return GetDesireDistanceModifier(GetHandPos().GetDistance(object->Pos), GetMaxDistance());
}

float GComputerPlayer::GetMaxDistance()
{
	return GetPlayer()->InfluencePower;
}

float GComputerPlayer::FindTownThatHasBeedAttacked(GPlayer** attacker, Town** town)
{
	float bestDesire = 0.0f;
	*town = NULL;
	for (Town* candidate = GetPlayer()->towns.Get(); candidate != NULL; candidate = candidate->next)
	{
		for (uint32_t i = 0; i < _PLAYER_NAME_COUNT; i++)
		{
			PLAYER_TYPE type = GGame::g_game->GetPlayer(i)->type;
			if ((type == PLAYER_TYPE_HUMAN || type == PLAYER_TYPE_COMPUTER) && i != GetPlayer()->player_number)
			{
				if (candidate->PlayerInteract[i].Aggression > 0.0f)
				{
					float lastDamageTurn = (float)candidate->PlayerInteract[i].LastDamageTurn;
					float aggression = min(candidate->PlayerInteract[i].Aggression * 2.0f, 1.0f);
					float age = min(((float)GGame::g_game->GetGameTurn() - lastDamageTurn) * (1.0f / 1200.0f), 1.0f);
					float recency = 1.0f - age;
					float decay = recency;
					for (int j = 0; j < 2; j++)
					{
						decay *= recency;
					}
					float desire = aggression * decay;
					if (desire > bestDesire || *town == NULL)
					{
						*town = candidate;
						bestDesire = desire;
						*attacker = GGame::g_game->GetPlayer(i);
					}
				}
			}
		}
	}
	return bestDesire;
}

float GComputerPlayer::FindTownToLookAfterAndReturnHowMuchTownNeedsFood(CPDesireNode& node)
{
	Town* bestTown = NULL;
	float bestDesire = 0.0f;
	for (Town* town = Player->towns.head; town != NULL; town = town->next)
	{
		float desire = town->GetDesire(TOWN_DESIRE_INFO_FOR_FOOD);
		if (desire > bestDesire)
		{
			bestDesire = desire;
			bestTown = town;
		}
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
		float    needed = bestTown->CalculateFoodNeededForWholeTown();
		uint32_t actual = bestTown->CalculateActualAmountOfFood();
		node.Argument.IntValue = needed - actual;
		return bestDesire;
	}
	return 0.0f;
}

float GComputerPlayer::FindTreeAndReturnWoodDesireAndNearness(CPDesireNode& node)
{
	MapCoords handPos = GetPlayer()->GetLeaderInterfaceStatus()->GetHandMapCoords();
	float     bestDesire = 0.0f;
	Tree*     bestTree = NULL;
	for (LHLinkedNode<GComputerSeen*>* seen = Seen.GetStart(); seen != NULL; seen = seen->next.Get())
	{
		GameThing* thing = seen->payload->Target;
		Forest*    forest = dynamic_cast<Forest*>(thing);
		if (forest != NULL)
		{
			float treeCount = (float)forest->Trees0.GetSize();
			if (treeCount != 0.0f)
			{
				Tree* tree = forest->GetForestCentreTree();
				if (tree != NULL && !tree->IsControlledByScript())
				{
					float effectiveness = ActionEffectivenessAtPos(tree->Pos);
					treeCount = treeCount * (tree->GetWoodValue() * effectiveness);
					float modifier = GetDesireDistanceModifier(tree->GetDistanceFromObject(handPos), GetMaxDistance());
					float desire = modifier * treeCount;
					desire = ActionEffectivenessAtPos(tree->Pos) * desire;
					if (desire > bestDesire)
					{
						bestDesire = desire;
						bestTree = tree;
					}
				}
			}
		}
		else
		{
			Tree* tree = dynamic_cast<Tree*>(thing);
			if (tree != NULL && !tree->IsControlledByScript())
			{
				float woodValue = (float)tree->GetInfo()->WoodValue;
				float modifier = GetDesireDistanceModifier(tree->GetDistanceFromObject(handPos), GetMaxDistance());
				float desire = modifier * woodValue;
				if (desire > bestDesire)
				{
					bestDesire = desire;
					bestTree = tree;
				}
			}
		}
	}
	if (bestTree != NULL)
	{
		node.RelevantObject = bestTree;
		return GetDesireDistanceModifier(bestTree);
	}
	return 0.0f;
}

float GComputerPlayer::FindTownToLookAfterAndReturnHowMuchTownNeedsWood(CPDesireNode& node)
{
	Town* bestTown = NULL;
	float bestDesire = 0.0f;
	for (Town* town = Player->towns.head; town != NULL; town = town->next)
	{
		if (town->GetStoragePit() != NULL)
		{
			float desire = town->GetDesire(TOWN_DESIRE_INFO_FOR_WOOD);
			if (desire > bestDesire)
			{
				bestDesire = desire;
				bestTown = town;
			}
		}
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
		return bestDesire;
	}
	return 0.0f;
}

float GComputerPlayer::FindFieldAndReturnHowNearIsField(CPDesireNode& node)
{
	Field* bestField = NULL;
	float  bestDesire = COMPUTER_PLAYER_MIN_FIELD_DESIRE;
	for (Town* town = Player->towns.head; town != NULL; town = town->next)
	{
		for (LHLinkedNode<Field*>* fieldNode = town->FieldList.GetStart(); fieldNode != NULL;
		     fieldNode = fieldNode->next.Get())
		{
			Field* field = fieldNode->payload;
			float  desire = (field->FoodAmount + COMPUTER_PLAYER_FOOD_RATIO_BIAS) /
			                (field->type_info->MaxFood + COMPUTER_PLAYER_FOOD_RATIO_BIAS);
			desire = desire * GUtils::GetDistanceModifier(GetHandPos().GetDistance(field->Pos),
			                                              COMPUTER_PLAYER_NEAR_RESOURCE_DISTANCE);
			desire = desire * ActionEffectivenessAtPos(field->Pos);
			if (desire > bestDesire)
			{
				bestDesire = desire;
				bestField = field;
			}
		}
	}
	if (bestField != NULL)
	{
		node.RelevantObject = bestField;
		return bestDesire;
	}
	return 0.0f;
}

float GComputerPlayer::FindFishFarmAndReturnHowNearIsFishFarm(CPDesireNode& node)
{
	FishFarm* bestFishFarm = NULL;
	float     bestDesire = 0.0f;
	for (Town* town = Player->towns.head; town != NULL; town = town->next)
	{
		for (LHLinkedNode<FishFarm*>* farmNode = town->FishFarms.GetStart(); farmNode != NULL;
		     farmNode = farmNode->next.Get())
		{
			FishFarm* fishFarm = farmNode->payload;
			float     desire = fishFarm->GetPercentFull();
			desire = desire * GUtils::GetDistanceModifier(GetHandPos().GetDistance(fishFarm->Pos),
			                                              COMPUTER_PLAYER_NEAR_RESOURCE_DISTANCE);
			desire = desire * ActionEffectivenessAtPos(fishFarm->Pos);
			if (desire > bestDesire)
			{
				bestDesire = desire;
				bestFishFarm = fishFarm;
			}
		}
	}
	if (bestFishFarm != NULL)
	{
		node.RelevantObject = bestFishFarm;
		return bestDesire;
	}
	return 0.0f;
}

float GComputerPlayer::FindPotOfOtherTownAndReturnOneMinusHowMuchTownDesiresFood(CPDesireNode& node)
{
	return FindOtherTownToGetResourceFrom(node, TOWN_DESIRE_INFO_FOR_FOOD);
}

float GComputerPlayer::FindPotOfOtherTownAndReturnOneMinusHowMuchTownDesiresWood(CPDesireNode& node)
{
	return FindOtherTownToGetResourceFrom(node, TOWN_DESIRE_INFO_FOR_WOOD);
}

float GComputerPlayer::FindOtherTownToGetResourceFrom(CPDesireNode& node, TOWN_DESIRE_INFO desire_type)
{
	GameThing* parentObject = node.GetParentObject();
	if (parentObject != NULL)
	{
		float         wanted = node.Parent->Desire;
		RESOURCE_TYPE resourceType = desire_type != TOWN_DESIRE_INFO_FOR_FOOD ? RESOURCE_TYPE_WOOD : RESOURCE_TYPE_FOOD;
		Town*         bestTown = NULL;
		float         bestDesire = 0.0f;
		float         amount = wanted * 1000.0f;
		if (amount > 50.0f)
		{
			for (Town* town = Player->towns.head; town != NULL; town = town->next)
			{
				if (town != parentObject && town->GetStoragePit() != NULL &&
				    town->GetStoragePit()->GetResource(resourceType) > (uint32_t)amount)
				{
					float desire = town->GetRawDesire(desire_type) < 1.0f ? town->GetRawDesire(desire_type) : 1.0f;
					desire = desire * ActionEffectivenessAtPos(town->GetStoragePit()->Pos);
					if (desire < wanted)
					{
						desire = 1.0f - desire;
						if (desire > bestDesire)
						{
							bestDesire = desire;
							bestTown = town;
						}
					}
				}
			}
			if (bestTown != NULL)
			{
				StoragePit* pit = bestTown->GetStoragePit();
				int         numPiles = resourceType != RESOURCE_TYPE_FOOD ? 5 : 1;
				for (int index = numPiles - 1; index >= 0; index--)
				{
					PileResource* pile = pit->GetResourcePile(resourceType, index);
					if (pile != NULL && pile->ResourceAmount != 0)
					{
						node.Argument.FloatValue = amount;
						node.RelevantObject = pile;
						return bestDesire;
					}
				}
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchMannaForFoodSpell(CPDesireNode& node)
{
	const MapCoords* pos = NULL;
	Town*            town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		Object* dropObject = town->GetResourceDropObject(RESOURCE_TYPE_FOOD);
		if (dropObject != NULL)
		{
			pos = &dropObject->Pos;
			return FindSpellIconAndReturnDesireToCast(node, MAGIC_TYPE_FOOD, *pos);
		}
	}
	else
	{
		GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetParentObject());
		if (object != NULL)
		{
			pos = &object->Pos;
		}
	}
	return FindSpellIconAndReturnDesireToCast(node, MAGIC_TYPE_FOOD, *pos);
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchMannaForWoodSpell(CPDesireNode& node)
{
	const MapCoords* pos = NULL;
	Town*            town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		Object* dropObject = town->GetResourceDropObject(RESOURCE_TYPE_WOOD);
		if (dropObject != NULL)
		{
			pos = &dropObject->Pos;
			return FindSpellIconAndReturnDesireToCast(node, MAGIC_TYPE_WOOD, *pos);
		}
	}
	else
	{
		GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetParentObject());
		if (object != NULL)
		{
			pos = &object->Pos;
			return FindSpellIconAndReturnDesireToCast(node, MAGIC_TYPE_WOOD, *pos);
		}
		BuildingSite* site = dynamic_cast<BuildingSite*>(node.GetParentObject());
		if (site != NULL && site->GetBuilding() != NULL)
		{
			pos = &site->GetBuilding()->Pos;
		}
	}
	return FindSpellIconAndReturnDesireToCast(node, MAGIC_TYPE_WOOD, *pos);
}

bool32_t GComputerPlayer::GiveObjectToStoragePit(CPDesireNode& node)
{
	Object* object = dynamic_cast<Object*>(node.GetChildObject());
	Town*   town = dynamic_cast<Town*>(node.GetRelevantObject());
	if (ValidateObject(object != NULL, "No Object") && ValidateObject(town != NULL, "No Object"))
	{
		Object* dropObject = town->GetResourceDropObject(object->GetResourceType());
		if (ValidateObject(dropObject != NULL, "No Place To Drop Object") && ActionPickupObject(object))
		{
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
				PlayerSubActionArgument::CreateList(NEW(378) PlayerSubActionArgument(dropObject)));
			return true;
		}
	}
	return false;
}

bool32_t GComputerPlayer::GetFoodFromOtherTownForStoragePit(CPDesireNode& node)
{
	Object* object = dynamic_cast<Object*>(node.GetRelevantObject());
	Town*   town = dynamic_cast<Town*>(node.GetParentObject());
	if (ValidateObject(object != NULL, "No Object") && ValidateObject(town != NULL, "No Object"))
	{
		Object* dropObject = town->GetResourceDropObject(object->GetResourceType());
		if (ValidateObject(dropObject != NULL, "No Place To Drop Object"))
		{
			int amount = node.Argument.FloatValue;
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_MOVE_HAND_TO_POS,
				PlayerSubActionArgument::CreateList(NEW(403) PlayerSubActionArgument(object->Pos.GetLHPoint())));
			ActionState->AddSubAction(PLAYER_SUB_ACTION_CREATE_FOOD_FROM_CONTAINER,
			                          PlayerSubActionArgument::CreateList(NEW(405) PlayerSubActionArgument(object),
			                                                              NEW(406) PlayerSubActionArgument(amount)));
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
				PlayerSubActionArgument::CreateList(NEW(407) PlayerSubActionArgument(dropObject)));
			return true;
		}
	}
	return false;
}

bool32_t GComputerPlayer::GetFoodFromOtherTownForObject(CPDesireNode& node)
{
	Object* object = dynamic_cast<Object*>(node.GetRelevantObject());
	Object* byObject = dynamic_cast<Object*>(node.GetParentObject());
	if (ValidateObject(object != NULL, "No Object") && ValidateObject(byObject != NULL, "No Object"))
	{
		int amount = node.Parent->Argument.IntValue;
		ActionState->AddSubAction(
			PLAYER_SUB_ACTION_MOVE_HAND_TO_POS,
			PlayerSubActionArgument::CreateList(NEW(429) PlayerSubActionArgument(object->Pos.GetLHPoint())));
		ActionState->AddSubAction(PLAYER_SUB_ACTION_CREATE_FOOD_FROM_CONTAINER,
		                          PlayerSubActionArgument::CreateList(NEW(431) PlayerSubActionArgument(object),
		                                                              NEW(432) PlayerSubActionArgument(amount)));
		ActionState->AddSubAction(PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
		                          PlayerSubActionArgument::CreateList(NEW(433) PlayerSubActionArgument(byObject)));
		return true;
	}
	return false;
}

bool32_t GComputerPlayer::CastSpellInStoragePit(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	Town*             town = dynamic_cast<Town*>(node.GetParentObject());
	ValidateObject(icon != NULL, "No icon");
	if (icon != NULL)
	{
		MAGIC_TYPE type = icon->GetMagicType();
		if (ValidateObject(town != NULL, "No Town Set"))
		{
			Object* storagePit =
				town->GetResourceDropObject(type == MAGIC_TYPE_WOOD ? RESOURCE_TYPE_WOOD : RESOURCE_TYPE_FOOD);
			if (ValidateObject(storagePit != NULL, "No Town storage pit"))
			{
				CastSpellFromGestureOrIcon(icon);
				return CastSpell(storagePit, icon, 0.0f);
			}
		}
	}
	return false;
}

bool32_t GComputerPlayer::RaiseTotemInTown(CPDesireNode& node)
{
	Town* town = dynamic_cast<Town*>(node.GetRelevantObject());
	if (town != NULL && town->town_centre != NULL)
	{
		TotemStatue* statue = town->town_centre->totem_statue.Get();
		if (statue != NULL)
		{
			float raiseAmount = node.Argument.FloatValue;
			ActionState->AddSubAction(PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT,
			                          PlayerSubActionArgument::CreateList(NEW(478) PlayerSubActionArgument(statue),
			                                                              NEW(478)
			                                                                  PlayerSubActionArgument(GetHandSpeed())));
			ActionState->AddSubAction(PLAYER_SUB_ACTION_RAISE_TOTEM,
			                          PlayerSubActionArgument::CreateList(NEW(480) PlayerSubActionArgument(statue),
			                                                              NEW(481)
			                                                                  PlayerSubActionArgument(raiseAmount)));
			ActionState->AddSubAction(PLAYER_SUB_ACTION_WAIT,
			                          PlayerSubActionArgument::CreateList(NEW(482) PlayerSubActionArgument(3.0f)));
			return true;
		}
	}
	return false;
}

float GComputerPlayer::FindWorshipSiteAndReturnHowHungryIsWorshipSite(CPDesireNode& node)
{
	Citadel* citadel = GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		WorshipSite* bestSite = NULL;
		float        bestDesire = 0.0f;
		for (int i = 0; i < MAX_WORSHIP_SITES; i++)
		{
			WorshipSite* site = citadel->WorshipSites[i];
			if (site != NULL)
			{
				float desire = site->CalculateDesireForFood();
				if (desire > bestDesire)
				{
					bestDesire = desire;
					bestSite = site;
				}
			}
		}
		if (bestSite != NULL)
		{
			node.RelevantObject = bestSite;
			node.Argument.IntValue = bestSite->CalculateFoodNeededFromTown();
			return bestDesire;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::GiveObjectToWorshipSite(CPDesireNode& node)
{
	GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetChildObject());
	WorshipSite*      site = dynamic_cast<WorshipSite*>(node.GetRelevantObject());
	if (object != NULL && site != NULL)
	{
		MapCoords foodPos;
		site->GetFoodPos(&foodPos);
		if (ActionPickupObject(object))
		{
			ActionState->AddSubAction(PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
			                          PlayerSubActionArgument::CreateList(NEW(533) PlayerSubActionArgument(site)));
			return true;
		}
	}
	return false;
}

float GComputerPlayer::FindBuildingSiteAndReturnHowMuchBuildingSiteNeedsWood(CPDesireNode& node)
{
	BuildingSite* bestSite = NULL;
	float         bestDesire = 0.0f;
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		for (LHLinkedNode<BuildingSite*>* siteNode = town->BuildingSiteList.GetStart(); siteNode != NULL;
		     siteNode = siteNode->next.Get())
		{
			BuildingSite* site = siteNode->payload;
			if (site->IsAvailable() && site->GetBuilding() != NULL && site->GetWoodNeededToBuild() > 0.0f &&
			    (!site->IsBuilt() || site->GetDesireToBeRepaired() > 0.0f))
			{
				float woodRatio = min(site->GetResource(RESOURCE_TYPE_WOOD) / site->GetWoodNeededToBuild(), 1.0f);
				float woodRatioCubed = woodRatio;
				for (int i = 0; i < 2; i++)
				{
					woodRatioCubed *= woodRatio;
				}
				float desire = ActionEffectivenessAtPos(site->GetBuilding()->Pos) * (1.0f - woodRatioCubed);
				if (desire > bestDesire)
				{
					bestDesire = desire;
					bestSite = site;
				}
			}
		}
		if (bestSite != NULL)
		{
			node.RelevantObject = bestSite;
			return bestDesire;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindBuildingSiteAndReturnHowMuchBuildingSiteNeedsWorkers(CPDesireNode& node)
{
	BuildingSite* bestSite = NULL;
	float         bestDesire = 0.0f;
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		for (LHLinkedNode<BuildingSite*>* siteNode = town->BuildingSiteList.GetStart(); siteNode != NULL;
		     siteNode = siteNode->next.Get())
		{
			BuildingSite* site = siteNode->payload;
			if (site->IsAvailable() && site->GetBuilding() != NULL && site->GetMaxVillagersNeededToBuild() > 0 &&
			    site->GetBuildersNeeded() > 0 && (!site->IsBuilt() || site->GetDesireToBeRepaired() > 0.0f))
			{
				float villagerDesire = site->GetDesireForVillagers();
				float builderRatio = min((float)town->stats.NumDisciples[VILLAGER_DISCIPLE_BUILDER] /
				                             (float)site->GetMaxVillagersNeededToBuild(),
				                         1.0f);
				float desire =
					ActionEffectivenessAtPos(site->GetBuilding()->Pos) * ((1.0f - builderRatio) * villagerDesire);
				if (desire > bestDesire)
				{
					bestDesire = desire;
					bestSite = site;
				}
			}
		}
		if (bestSite != NULL)
		{
			node.RelevantObject = bestSite;
			return bestDesire;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::GiveObjectToBuildingSite(CPDesireNode& node)
{
	GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetChildObject());
	BuildingSite*     site = dynamic_cast<BuildingSite*>(node.GetRelevantObject());
	if (object != NULL && site != NULL && site->IsAvailable())
	{
		MapCoords dropPos;
		site->GetPosForWoodDropOffNotIfOneThere(dropPos);
		if (ActionPickupObject(object))
		{
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
				PlayerSubActionArgument::CreateList(NEW(632) PlayerSubActionArgument(dropPos.GetLHPoint()),
			                                        NEW(632) PlayerSubActionArgument(GetHandSpeed())));
			return true;
		}
	}
	return false;
}

bool32_t GComputerPlayer::GiveWoodToBuildingSite(CPDesireNode& node)
{
	GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetChildObject());
	BuildingSite*     site = dynamic_cast<BuildingSite*>(node.GetRelevantObject());
	if (object != NULL && site != NULL && site->IsAvailable())
	{
		MapCoords dropPos = site->GetResourceDropPosForComputerPlayer(RESOURCE_TYPE_WOOD);
		if (ActionPickupObject(object))
		{
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
				PlayerSubActionArgument::CreateList(NEW(651) PlayerSubActionArgument(dropPos.GetLHPoint()),
			                                        NEW(651) PlayerSubActionArgument(GetHandSpeed())));
			return true;
		}
	}
	return false;
}

bool32_t GComputerPlayer::DropObjectByObject(CPDesireNode& node)
{
	GameThingWithPos* dropObject = dynamic_cast<GameThingWithPos*>(node.GetChildObject());
	GameThingWithPos* byObject = dynamic_cast<GameThingWithPos*>(node.GetRelevantObject());
	if (ValidateObject(dropObject != NULL, "No Drop Object") && ValidateObject(byObject != NULL, "No By Object"))
	{
		float     angle = GUtils::Get3DAngleFromXZ(dropObject->GetInteractPos(), byObject->GetInteractPos());
		float     distance = byObject->GetRadius() * (1.25 + GAME_FLOAT_RAND(666, 0.25f)) + dropObject->GetRadius();
		MapCoords dropPos = byObject->Pos + GUtils::GetPosFromAngle(angle, distance);
		if (ActionPickupObject(dropObject))
		{
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
				PlayerSubActionArgument::CreateList(NEW(671) PlayerSubActionArgument(dropPos.GetLHPoint()),
			                                        NEW(671) PlayerSubActionArgument(GetHandSpeed())));
			return true;
		}
	}
	return false;
}

bool32_t GComputerPlayer::CastSpellOnWorshipSite(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	WorshipSite*      site = dynamic_cast<WorshipSite*>(node.GetParentObject());
	if (icon != NULL && site != NULL)
	{
		MAGIC_TYPE type = icon->GetMagicType();
		MapCoords  foodPos;
		site->GetFoodPos(&foodPos);
		CastSpellFromGestureOrIcon(icon);
		return CastSpell(foodPos, icon, 0.0f);
	}
	return false;
}

bool32_t GComputerPlayer::CastSpellOnBuildingSite(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	BuildingSite*     site = dynamic_cast<BuildingSite*>(node.GetParentObject());
	if (icon != NULL && site != NULL)
	{
		MapCoords dropPos = site->GetResourceDropPosForComputerPlayer(RESOURCE_TYPE_WOOD);
		CastSpellFromGestureOrIcon(icon);
		return CastSpell(dropPos, icon, 0.0f);
	}
	return false;
}

bool32_t GComputerPlayer::GetVillagersDesireToBePickedUp(Villager* villager, float& distance)
{
	if (villager->IsVillagerAvailable() && !villager->IsChild() && villager->IsReachable())
	{
		int anim = GVillagerStateTableInfo::GetInfo()[villager->GetFinalState()].Anim;
		villager->GetLife();
		if (anim == -1 && (villager->Flags & VILLAGER_FLAG_AT_WORSHIP_SITE) == 0 && !villager->IsDisciple() &&
		    villager->building_site == NULL && !villager->IsControlledByScript())
		{
			float distanceModifier =
				GUtils::GetDistanceModifier(GetHandPos().GetDistance(villager->GetInteractPos()), GetMaxDistance());
			float desire = villager->GetLife() * distanceModifier;
			if (ActionEffectivenessAtPos(villager->Pos) * desire > distance)
			{
				distance = distanceModifier;
				return true;
			}
		}
	}
	return false;
}

float GComputerPlayer::FindFreeVillagerInTownAndReturnDesireToPickup(CPDesireNode& node)
{
	GameThing* parent = dynamic_cast<GameThing*>(node.GetParentObject());
	MapCoords  handPos = GetHandPos();
	float      distance = 0.0f;
	Villager*  bestVillager = NULL;
	if (ValidateObject(parent != NULL, "No object"))
	{
		Town* town = parent->GetTown();
		if (town == NULL)
		{
			BuildingSite* site = dynamic_cast<BuildingSite*>(parent);
			if (site == NULL)
			{
				return 0.0f;
			}
			WorshipSite* worshipSite = dynamic_cast<WorshipSite*>(site->GetBuilding());
			if (worshipSite == NULL)
			{
				return 0.0f;
			}
			town = worshipSite->Towns.GetStart() != NULL ? worshipSite->Towns.GetStart()->payload : NULL;
		}
		if (ValidateObject(town != NULL, "No town"))
		{
			for (Abode* abode = town->AbodeList.head; abode != NULL; abode = abode->next)
			{
				for (Villager* villager = abode->villagers.head; villager != NULL; villager = villager->next)
				{
					if (GetVillagersDesireToBePickedUp(villager, distance))
					{
						bestVillager = villager;
					}
				}
			}
			if (bestVillager != NULL)
			{
				node.RelevantObject = bestVillager;
				return distance;
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindFreeBreederInTownAndReturnDesireToPickup(CPDesireNode& node)
{
	GameThing* parent = dynamic_cast<GameThing*>(node.GetParentObject());
	Town*      town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		Villager* candidates[SEX_TYPE_LAST] = {NULL, NULL};
		bool      breederPresent[SEX_TYPE_LAST] = {false, false};
		for (Abode* abode = town->AbodeList.head; abode != NULL; abode = abode->next)
		{
			for (Villager* villager = abode->villagers.head; villager != NULL; villager = villager->next)
			{
				if (villager->IsVillagerAvailable() && (villager->Flags & VILLAGER_FLAG_AT_WORSHIP_SITE) == 0 &&
				    !villager->IsReachable() && !villager->IsChild() && villager->IsSexuallyActive() == true &&
				    !villager->IsControlledByScript())
				{
					SEX_TYPE sex = villager->GetInfo()->sex;
					if (villager->IsDisciple())
					{
						if (villager->DiscipleType == VILLAGER_DISCIPLE_BREEDER)
						{
							breederPresent[sex] = true;
						}
					}
					else if (candidates[sex] == NULL)
					{
						candidates[sex] = villager;
					}
				}
			}
		}
		for (int sexIndex = 0; sexIndex < SEX_TYPE_LAST; sexIndex++)
		{
			if (!breederPresent[sexIndex] && candidates[sexIndex] != NULL)
			{
				node.RelevantObject = candidates[sexIndex];
				return 1.0f;
			}
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindFreeVillagerInAreaAndReturnDesireToPickup(CPDesireNode& node)
{
	MapCoords pos = GetHandPos();
	float     distance = 0.0f;
	Object*   bestVillager = NULL;
	int       steps = COMPUTER_PLAYER_VILLAGER_SEARCH_STEPS;
	long      spiralX = 1;
	long      spiralZ = 1;
	do
	{
		for (Object* object = pos.FindType(OBJECT_TYPE_VILLAGER, NULL); object != NULL;
		     object = pos.FindType(OBJECT_TYPE_VILLAGER, object))
		{
			if (GetVillagersDesireToBePickedUp((Villager*)object, distance))
			{
				bestVillager = object;
			}
		}
		if (bestVillager != NULL)
		{
			node.RelevantObject = bestVillager;
			return distance;
		}
		steps--;
		pos += *GUtils::Spiral(spiralX, spiralZ);
	} while (steps != 0);
	return 0.0f;
}

float GComputerPlayer::FindTownToDefendAndReturnHowMuchTownNeedsDefending(CPDesireNode& node)
{
	GPlayer* attacker = dynamic_cast<GPlayer*>(node.GetParentObject());
	Town*    town = NULL;
	float    desire = FindTownThatHasBeedAttacked(&attacker, &town);
	if (town != NULL)
	{
		node.RelevantObject = town;
		if (node.Parent != NULL && node.Parent->GetRelevantObject() == NULL)
		{
			node.Parent->RelevantObject = attacker;
		}
		return desire;
	}
	return 0.0f;
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchMannaForShieldSpell(CPDesireNode& node)
{
	Town* town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		float physical = 0.0f;
		float magic = 0.0f;
		float highest;
		if (town->GetHighestTownEffectMagicAndPhysical(highest, magic, physical))
		{
			MAGIC_TYPE type = MAGIC_TYPE_SHIELD;
			if (magic <= physical)
			{
				type = MAGIC_TYPE_PHYSICAL_SHIELD;
			}
			MapCoords         areaCentre = town->GetAreaCentre();
			WorshipSpellIcon* icon = NULL;
			if (!IsSpellAtPos(areaCentre, type, 0.0f))
			{
				float desire = FindSpellIconAndReturnDesireToCast(type, areaCentre, &icon) * highest * 2.0f;
				if (icon != NULL)
				{
					node.RelevantObject = icon;
					return desire;
				}
			}
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::CastShieldOnTownObject(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	Town*             town = dynamic_cast<Town*>(node.GetParentObject());
	if (ValidateObject(town != NULL, "No Town") && ValidateObject(icon != NULL, "No Town"))
	{
		if (!IsSpellAtPos(town->GetAreaCentre(), icon->GetMagicType(), 0.0f) && CastSpellFromGestureOrIcon(icon))
		{
			return CastSpell(town->GetAreaCentre(), icon, town->GetRadius());
		}
		ValidateObject(false, "Shield already there");
	}
	return false;
}

bool32_t GComputerPlayer::CastShieldOnObject(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	Object*           object = dynamic_cast<Object*>(node.GetParentObject());
	if (ValidateObject(object != NULL, "No Objects") && ValidateObject(icon != NULL, "No Town"))
	{
		if (!IsSpellAtPos(object->Pos, icon->GetMagicType(), 0.0f) && CastSpellFromGestureOrIcon(icon))
		{
			return CastSpell(object->Pos, icon, object->GetRadius() * COMPUTER_PLAYER_SHIELD_RADIUS_SCALE);
		}
		ValidateObject(false, "Shield already there");
	}
	return false;
}

float GComputerPlayer::FindTownAndReturnHowMuchIWantToTakeOver(CPDesireNode& node)
{
	GPlayer* player = dynamic_cast<GPlayer*>(node.GetParentObject());
	Town*    town = NULL;
	if (player != NULL)
	{
		float desire = FindBestTownToTakeOver(player, &town);
		if (town != NULL)
		{
			node.RelevantObject = town;
			return desire;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindAnyPlayersTownAndReturnHowMuchIWantToTakeOver(CPDesireNode& node)
{
	Town*    bestTown = NULL;
	Town*    town = NULL;
	float    bestDesire = 0.0f;
	GPlayer* player = GGame::g_game->GetNextPlayerAndNeutral(NULL);
	while (player != NULL)
	{
		if (player != GetPlayer() && !player->IsAllied(GetPlayer()))
		{
			float desire = FindBestTownToTakeOver(player, &town);
			if (town != NULL && desire > bestDesire)
			{
				bestDesire = desire;
				bestTown = town;
			}
		}
		player = GGame::g_game->GetNextPlayerAndNeutral(player);
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
	}
	return bestDesire;
}

float GComputerPlayer::FindTownAndReturnHowMuchIWantToDestroy(CPDesireNode& node)
{
	return FindTownAndReturnHowMuchIWantToTakeOver(node);
}

float GComputerPlayer::FindBestTownToTakeOver(GPlayer* player, Town** town)
{
	float ownPopulation = (float)GetPlayer()->TotalPopulation;
	if (GetPlayer()->GetCitadel() != NULL)
	{
		GetPlayer();
	}
	else
	{
		GetHandPos();
	}
	float bestDesire = 0.0f;
	for (Town* candidate = player->towns.head; candidate != NULL; candidate = candidate->next)
	{
		float spellBonus = 0.0f;
		for (TownSpellIcon* icon = candidate->SpellIconList.head; icon != NULL; icon = icon->next)
		{
			if (!GetPlayer()->IsMagicTypeEnabled(icon->GetMagicType()))
			{
				spellBonus += COMPUTER_PLAYER_TAKE_OVER_SPELL_BONUS;
				if (CastRequestCount[icon->GetMagicType()] != 0)
				{
					spellBonus += COMPUTER_PLAYER_TAKE_OVER_SPELL_BONUS;
				}
			}
		}
		float populationRatio;
		if (ownPopulation != 0.0f)
		{
			populationRatio = (float)(candidate->stats.NumAdults + candidate->stats.NumChildren) / ownPopulation;
		}
		else
		{
			populationRatio = spellBonus + 1.0f;
		}
		float influenceRatio = 0.0f;
		if (!player->IsNeutral())
		{
			if (GetPlayer()->InfluencePower > 0.0f)
			{
				influenceRatio = min(1.0f, player->InfluencePower / GetPlayer()->InfluencePower) *
				                 COMPUTER_PLAYER_TAKE_OVER_INFLUENCE_SCALE;
			}
			else
			{
				influenceRatio = 0.0f;
			}
		}
		float distanceModifier =
			GetDesireDistanceModifier(GetHandPos().GetDistance(candidate->Pos), COMPUTER_PLAYER_NEAR_RESOURCE_DISTANCE);
		float nearness =
			distanceModifier * COMPUTER_PLAYER_TAKE_OVER_NEARNESS_SCALE + COMPUTER_PLAYER_TAKE_OVER_NEARNESS_BASE;
		float desire = (populationRatio + spellBonus) * candidate->GetDesireToBeTakenOver(GetPlayer());
		desire = desire * (1.0f - influenceRatio);
		desire = desire * nearness;
		if (desire > bestDesire)
		{
			bestDesire = desire;
			*town = candidate;
		}
	}
	if (bestDesire < 1.0f)
	{
		return bestDesire;
	}
	return 1.0f;
}

float GComputerPlayer::FindAbodeAndReturnDesireToRepair(CPDesireNode& node)
{
	float  lowestLife = 1.0f;
	Abode* weakestAbode = NULL;
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		for (Abode* abode = town->AbodeList.head; abode != NULL; abode = abode->next)
		{
			float life = abode->GetLife();
			float desire = ActionEffectivenessAtPos(abode->Pos) * life;
			if (desire < lowestLife)
			{
				lowestLife = desire;
				weakestAbode = abode;
			}
		}
	}
	if (weakestAbode != NULL)
	{
		node.RelevantObject = weakestAbode;
		float urgency = 1.0f - lowestLife * lowestLife;
		if (lowestLife < COMPUTER_PLAYER_REPAIR_LIFE_THRESHOLD)
		{
			urgency = 1.0f;
		}
		return urgency;
	}
	return 0.0f;
}

float GComputerPlayer::FindBurningAbodeAndReturnHowSensibleToReact(CPDesireNode& node)
{
	Abode* abode = dynamic_cast<Abode*>(node.GetParentObject());
	if (abode != NULL && abode->GetFireEffect() != NULL && abode->GetFireEffect()->IsAboveReactionTemperature())
	{
		node.RelevantObject = abode;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::FindDamagedAbodeAndReturnHowSensibleToReact(CPDesireNode& node)
{
	Abode* abode = dynamic_cast<Abode*>(node.GetParentObject());
	if (abode != NULL && abode->GetFireEffect() == NULL)
	{
		node.RelevantObject = abode;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::FindUnprotectedAbodeAndReturnHowSensibleToReact(CPDesireNode& node)
{
	Abode* abode = dynamic_cast<Abode*>(node.GetParentObject());
	if (abode != NULL)
	{
		bool isProtected;
		if (abode->GetFireEffect() != NULL)
		{
			isProtected = IsSpellAtPos(abode->Pos, MAGIC_TYPE_SHIELD, 0.0f);
		}
		else
		{
			isProtected = IsSpellAtPos(abode->Pos, MAGIC_TYPE_PHYSICAL_SHIELD, 0.0f);
		}
		if (!isProtected)
		{
			node.RelevantObject = abode;
			return 1.0f;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindSpellIconAndReturnHowPosibleIsShieldSpell(CPDesireNode& node)
{
	Abode* abode = dynamic_cast<Abode*>(node.GetParentObject());
	if (GetPlayer()->GetCitadel() != NULL && abode != NULL)
	{
		MAGIC_TYPE type = MAGIC_TYPE_SHIELD;
		if (abode->GetFireEffect() == NULL || IsSpellAtPos(abode->Pos, type, 0.0f))
		{
			type = MAGIC_TYPE_PHYSICAL_SHIELD;
			if (IsSpellAtPos(abode->Pos, type, 0.0f))
			{
				return 0.0f;
			}
		}
		return FindSpellIconAndReturnDesireToCast(node, type, abode->Pos);
	}
	return 0.0f;
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchMannaForWaterSpell(CPDesireNode& node)
{
	const MapCoords* noPosition = NULL;
	return min(FindSpellIconAndReturnDesireToCast(node, MAGIC_TYPE_WATER, *noPosition) * 2.0f, 1.0f);
}

float GComputerPlayer::FindScaffoldAndReturnHowSensibleToCombine(CPDesireNode& node)
{
	float abodesDesire = 0.0f;
	float civicDesire = 0.0f;
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		abodesDesire += town->GetRawDesire(TOWN_DESIRE_INFO_FOR_ABODES);
		civicDesire += town->GetRawDesire(TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING);
	}
	if (civicDesire > abodesDesire)
	{
		Scaffold* scaffold = NULL;
		FindScaffoldAndDesireToUse(&scaffold);
		if (scaffold != NULL)
		{
			node.RelevantObject = scaffold;
			return 1.0f;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindScaffoldAndReturnHowSuitibleToCombine(CPDesireNode& node)
{
	Scaffold* scaffold = dynamic_cast<Scaffold*>(node.GetParentObject());
	if (scaffold != NULL)
	{
		Scaffold* other = scaffold;
		FindScaffoldAndDesireToUse(&other);
		if (other != scaffold)
		{
			node.RelevantObject = other;
			return 1.0f;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::CombineTwoScaffolds(CPDesireNode& node)
{
	Scaffold* firstScaffold = dynamic_cast<Scaffold*>(node.GetRelevantObject());
	Scaffold* secondScaffold = dynamic_cast<Scaffold*>(node.GetChildObject());
	if (ValidateObject(firstScaffold != NULL, "No First Scaffold") &&
	    ValidateObject(secondScaffold != NULL, "No Second Scaffold") && ActionPickupObject(secondScaffold))
	{
		ActionState->AddSubAction(
			PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
			PlayerSubActionArgument::CreateList(NEW(1268) PlayerSubActionArgument(firstScaffold)));
		return true;
	}
	return false;
}

float GComputerPlayer::FindScaffoldAndReturnHowSensibleToUse(CPDesireNode& node)
{
	Scaffold* scaffold = NULL;
	FindScaffoldAndDesireToUse(&scaffold);
	if (scaffold != NULL)
	{
		node.RelevantObject = scaffold;
		return 1.0f;
	}
	return 0.0f;
}

float GComputerPlayer::FindScaffoldAndDesireToUse(Scaffold** scaffold)
{
	MapCoords handPos = GetHandPos();
	float     bestDesire = 0.0f;
	Scaffold* bestScaffold = NULL;
	float     maxDistance = GetPlayer()->InfluencePower + COMPUTER_PLAYER_SCAFFOLD_SEARCH_DISTANCE_BONUS;
	float     desire;
	float     distanceModifier;
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		for (Abode* abode = town->AbodeList.head; abode != NULL; abode = abode->next)
		{
			if (abode->IsWorkshop())
			{
				for (LHLinkedNode<Scaffold*>* scaffoldNode = ((Workshop*)abode)->Scaffolds.GetStart();
				     scaffoldNode != NULL; scaffoldNode = scaffoldNode->next.Get())
				{
					Scaffold* candidate = scaffoldNode->payload;
					if (candidate != NULL && candidate != *scaffold && candidate->IsAvailableToBeBuiltWith() &&
					    !(candidate->GameThingWithPos::Flags & COMPUTER_PLAYER_SCAFFOLD_UNUSABLE_FLAGS))
					{
						distanceModifier =
							GUtils::GetDistanceModifier(handPos.GetDistance(candidate->GetInteractPos()), maxDistance);
						desire = distanceModifier;
						switch (candidate->GetScaffoldValue())
						{
						case 1:
						case 2:
							desire =
								(town->GetRawDesire(TOWN_DESIRE_INFO_FOR_ABODES) * 0.75f + 0.25f) * distanceModifier;
							if (town->stats.MaxVillagersInAbodes > COMPUTER_PLAYER_SCAFFOLD_MAX_VILLAGERS)
							{
								desire = 0.0f;
							}
							break;
						case 3:
						case 4:
						case 5:
							desire = (town->GetRawDesire(TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING) * 0.75 + 0.25) *
							         distanceModifier;
							break;
						case 7:
							desire = min(distanceModifier * 2.0f, 1.0f);
							break;
						}
						float scaffoldDesire = ActionEffectivenessAtPos(candidate->Pos) * desire;
						if (scaffoldDesire > bestDesire)
						{
							bestDesire = scaffoldDesire;
							bestScaffold = candidate;
						}
					}
				}
			}
		}
	}
	if (bestScaffold != NULL)
	{
		*scaffold = bestScaffold;
		return desire;
	}
	return 0.0f;
}

float GComputerPlayer::FindLocationAndReturnHowSuitibleToApply(CPDesireNode& node)
{
	Scaffold* scaffold = dynamic_cast<Scaffold*>(node.GetParentObject());
	if (scaffold != NULL)
	{
		int           scaffoldValue = scaffold->GetScaffoldValue();
		MapCoords     scaffoldPos = scaffold->Pos;
		float         bestDesire = 0.0f;
		Town*         bestTown = NULL;
		MapCoords     bestPos;
		PlannedAbode* planned = PlannedAbode::CreateNoInit(scaffoldPos, NULL, NULL, 0.0f, 1.0f);
		for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
		{
			float desire = 1.0f;
			if ((uint32_t)scaffoldValue <= 2)
			{
				desire = town->GetRawDesire(TOWN_DESIRE_INFO_FOR_ABODES);
				if (town->stats.MaxVillagersInAbodes > COMPUTER_PLAYER_SCAFFOLD_MAX_VILLAGERS)
				{
					desire = 0.0f;
				}
			}
			else if ((uint32_t)scaffoldValue < 5)
			{
				desire = town->GetRawDesire(TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING);
			}
			else if (scaffoldValue == 7)
			{
				desire = 1.0f;
			}
			float radius = town->GetRadius();
			float distance = GAME_FLOAT_RAND(1403, radius * COMPUTER_PLAYER_LOCATION_RADIUS_RATIO) +
			                 radius * COMPUTER_PLAYER_LOCATION_MIN_DISTANCE;
			float angle = GAME_FLOAT_RAND(1404, TWO_PI);
			for (int attempt = COMPUTER_PLAYER_LOCATION_ATTEMPTS; attempt != 0; attempt--)
			{
				MapCoords pos = town->GetAreaCentre() + GUtils::GetPosFromAngle(angle, distance);
				pos.MakeInBounds();
				if (town->TryToCreateNewBuildingAt(&planned, pos, scaffold->GetScaffoldValue(), TRIBE_TYPE_NONE, NULL,
				                                   -1, false) &&
				    !IsSlopeTOM(pos.WholeX(), pos.WholeZ()) && desire > bestDesire)
				{
					bestDesire = desire;
					bestTown = town;
					bestPos = pos;
				}
				angle += QUARTER_PI_F;
			}
		}
		planned->ToBeDeleted(false);
		if (bestTown != NULL)
		{
			node.RelevantObject = bestTown;
			node.Argument.PointValue = bestPos.GetLHPoint();
			return bestDesire;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::DropObjectAtPos(CPDesireNode& node)
{
	GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetRelevantObject());
	if (ValidateObject(object != NULL, "No Drop Object"))
	{
		CPDesireNode* child = node.GetRelevantChild();
		if (ValidateObject(child != NULL, "No Child Node"))
		{
			LHPoint dropPoint = child->Argument.PointValue;
			if (ActionPickupObject(object))
			{
				ActionState->AddSubAction(
					PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
					PlayerSubActionArgument::CreateList(NEW(1452) PlayerSubActionArgument(dropPoint),
				                                        NEW(1452) PlayerSubActionArgument(GetHandSpeed())));
				return true;
			}
		}
	}
	return false;
}

float GComputerPlayer::FindWorkShopAndReturnHowSensibleToFillWithWood(CPDesireNode& node)
{
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		for (Abode* abode = town->AbodeList.head; abode != NULL; abode = abode->next)
		{
			if (abode->IsWorkshop() && abode->IsFunctional() && ((Workshop*)abode)->GetSpaceInStore() != 0 &&
			    abode->GetResource(RESOURCE_TYPE_WOOD) < GScaffoldInfo::GetInfo()->WoodValue)
			{
				Workshop* workshop = (Workshop*)abode;
				node.RelevantObject = workshop;
				return (float)workshop->GetSpaceInStore() / workshop->GetInfo()->MaxNumMobileObjectsToProduce;
			}
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::PickupWoodFromPile(CPDesireNode& node)
{
	GameThingWithPos* pile = dynamic_cast<GameThingWithPos*>(node.GetRelevantObject());
	GameThingWithPos* toObject = dynamic_cast<GameThingWithPos*>(node.GetParentObject());
	if (toObject == NULL)
	{
		BuildingSite* site = dynamic_cast<BuildingSite*>(node.GetParentObject());
		if (site != NULL)
		{
			toObject = site->GetBuilding();
		}
	}
	if (ValidateObject(pile != NULL, "No Pile") && ValidateObject(toObject != NULL, "No to object") &&
	    ValidateObject(pile->GetResource(RESOURCE_TYPE_WOOD) > 0, "No wood in Object"))
	{
		int woodAmount = pile->GetResource(RESOURCE_TYPE_WOOD);
		ActionState->AddSubAction(PLAYER_SUB_ACTION_CREATE_WOOD_FROM_CONTAINER,
		                          PlayerSubActionArgument::CreateList(NEW(1504) PlayerSubActionArgument(pile),
		                                                              NEW(1504) PlayerSubActionArgument(woodAmount)));
		ActionState->AddSubAction(PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_ON_OBJECT,
		                          PlayerSubActionArgument::CreateList(NEW(1505) PlayerSubActionArgument(toObject)));
		return true;
	}
	return false;
}

float GComputerPlayer::FindSpellIconAndReturnHowSutibleToCastToImpress(CPDesireNode& node)
{
	Town* town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		GameThingWithPos* storagePit =
			(GameThingWithPos*)town->GetStoragePitObjectForComputerPlayer(RESOURCE_TYPE_FOOD);
		const MapCoords* pos = NULL;
		if (storagePit != NULL)
		{
			pos = &storagePit->Pos;
		}
		float             foodDesire = town->GetRawDesire(TOWN_DESIRE_INFO_FOR_FOOD);
		float             woodDesire = town->GetRawDesire(TOWN_DESIRE_INFO_FOR_WOOD);
		WorshipSpellIcon* woodIcon;
		float woodSpellDesire = FindSpellIconAndReturnDesireToCast(MAGIC_TYPE_WOOD, *pos, &woodIcon) * foodDesire;
		WorshipSpellIcon* foodIcon;
		float foodSpellDesire = FindSpellIconAndReturnDesireToCast(MAGIC_TYPE_FOOD, *pos, &foodIcon) * woodDesire;
		WorshipSpellIcon* icon;
		float             desire;
		if (foodSpellDesire > woodSpellDesire)
		{
			icon = foodIcon;
			desire = foodSpellDesire;
		}
		else if (woodSpellDesire != 0.0f)
		{
			icon = woodIcon;
			desire = woodSpellDesire;
		}
		else
		{
			return 0.0f;
		}
		if (icon != NULL && storagePit != NULL)
		{
			node.RelevantObject = icon;
			return desire;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchMannaForAggressiveSpell(CPDesireNode& node)
{
	MapCoords         pos;
	WorshipSpellIcon* icon;
	Town*             town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		MultiMapFixed* target = town->GetBestAttackObject(GetHandPos());
		if (target == NULL)
		{
			pos = town->GetAreaCentre();
		}
		else
		{
			pos = target->Pos;
		}
	}
	else
	{
		GameThingWithPos* object = dynamic_cast<GameThingWithPos*>(node.GetParentObject());
		if (object != NULL)
		{
			pos = object->Pos;
		}
	}
	float desire = FindSpellIconAndReturnDesireToCast(&GComputerPlayer::BestAggressiveSpellToCast, pos, &icon);
	if (icon != NULL)
	{
		node.RelevantObject = icon;
	}
	return desire;
}

float GComputerPlayer::BestAggressiveSpellToCast(MAGIC_TYPE type, const MapCoords& pos)
{
	return GMagicEffectInfo::GetInfo()[type].AggressiveAttackValue;
}

bool32_t GComputerPlayer::AttackTownWithSpells(CPDesireNode& node)
{
	GameThing* parent = node.GetParentObject();
	ValidateObject(parent != NULL, "No town");
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	ValidateObject(icon != NULL, "No spell icon man");
	if (parent != NULL && icon != NULL)
	{
		Object* target;
		Town*   town = dynamic_cast<Town*>(parent);
		if (town != NULL)
		{
			target = town->GetBestAttackObject(GetHandPos());
			if (!ValidateObject(target != NULL, "Town has no object to attack"))
			{
				return false;
			}
		}
		else
		{
			target = dynamic_cast<Object*>(parent);
			if (!ValidateObject(target != NULL, "Not an reconized object to attack"))
			{
				return false;
			}
		}
		MAGIC_TYPE type = icon->GetMagicType();
		if (CastSpellFromGestureOrIcon(icon))
		{
			return CastSpell(target, icon, 0.0f);
		}
	}
	return false;
}

float GComputerPlayer::FindSpellIconAndReturnHowMuchItNeedsCharging(CPDesireNode& node)
{
	WorshipSpellIcon* bestIcon = NULL;
	float             bestDesire = 0.0f;
	Citadel*          citadel = GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		for (int siteIndex = 0; siteIndex < MAX_WORSHIP_SITES; siteIndex++)
		{
			WorshipSite* site = citadel->WorshipSites[siteIndex];
			if (site != NULL)
			{
				if (site->IsBuilt() && site->GetNumberVillagersWorshipping() != 0)
				{
					for (WorshipSpellIcon* icon = site->IconList.head; icon != NULL; icon = icon->next)
					{
						if (!icon->Charging && icon->ChantStore == 0.0f)
						{
							uint32_t requested = CastRequestCount[icon->GetMagicType()];
							if (requested != 0)
							{
								float desire = min(requested * COMPUTER_PLAYER_CAST_REQUEST_SCALE, 1.0f);
								if (desire > bestDesire)
								{
									bestDesire = desire;
									bestIcon = icon;
								}
							}
						}
					}
				}
				else if (!site->IsBuilt() && site->IsRepaired())
				{
					site->BuildBy(1.0f);
				}
			}
		}
	}
	if (bestIcon != NULL)
	{
		node.RelevantObject = bestIcon;
		return bestDesire;
	}
	return 0.0f;
}

bool32_t GComputerPlayer::ChargeUpSpellIcon(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	if (ValidateObject(icon != NULL, "No spell icon man"))
	{
		MAGIC_TYPE type = icon->GetMagicType();
		if (GUtils::GetDistanceInMetres(GetHandPos(), icon->Pos) < COMPUTER_PLAYER_CHARGE_UP_MAX_DISTANCE)
		{
			ActionState->AddSubAction(PLAYER_SUB_ACTION_MOVE_HAND_TO_OBJECT,
			                          PlayerSubActionArgument::CreateList(NEW(1708) PlayerSubActionArgument(icon)));
		}
		else
		{
			ActionState->AddSubAction(PLAYER_SUB_ACTION_MAKE_GESTURE,
			                          PlayerSubActionArgument::CreateList(NEW(1713) PlayerSubActionArgument(type),
			                                                              NEW(1714) PlayerSubActionArgument(0)));
		}
		ActionState->AddSubAction(PLAYER_SUB_ACTION_MAKE_WORSHIPPERS_CHANT_FOR_SPELL_NO_WAIT,
		                          PlayerSubActionArgument::CreateList(NEW(1717) PlayerSubActionArgument(type),
		                                                              NEW(1718) PlayerSubActionArgument(icon)));
		return true;
	}
	return false;
}

float GComputerPlayer::FindWorshipSiteAndReturnHowMuchWorshipSiteNeedsVillagers(CPDesireNode& node)
{
	WorshipSite* bestSite = NULL;
	float        bestDesire = 0.0f;
	Citadel*     citadel = GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		for (int siteIndex = 0; siteIndex < MAX_WORSHIP_SITES; siteIndex++)
		{
			WorshipSite* site = citadel->WorshipSites[siteIndex];
			if (site != NULL)
			{
				float desire = site->GetDesireForVillagerAvailableFromTown();
				if (desire > bestDesire)
				{
					bestDesire = desire;
					bestSite = site;
				}
			}
		}
		if (bestSite != NULL)
		{
			node.RelevantObject = bestSite;
			return bestDesire;
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindTotemAndReturnDesireToRaise(CPDesireNode& node)
{
	return 0.0f;
}

float GComputerPlayer::FindVillagerAndReturnDesireToBeTakenToWorshipSite(CPDesireNode& node)
{
	WorshipSite* site = dynamic_cast<WorshipSite*>(node.GetParentObject());
	Villager*    bestVillager = NULL;
	float        bestDesire = 0.0f;
	if (site != NULL)
	{
		MapCoords gatePos;
		site->GetGatePos(&gatePos);
		for (LHLinkedNode<Town*>* townNode = site->Towns.GetStart(); townNode != NULL; townNode = townNode->next.Get())
		{
			Town* town = townNode->payload;
			float desire = town->GetDesireToGiveWorshippers();
			if (desire > bestDesire)
			{
				Villager* found = NULL;
				for (Abode* abode = town->AbodeList.head; abode != NULL && found == NULL; abode = abode->next)
				{
					for (Villager* villager = abode->villagers.head; villager != NULL; villager = villager->next)
					{
						if (villager->IsAvailableForWorshipSite(false) && villager->IsReachable() &&
						    gatePos.GetDistance(villager->Pos) > COMPUTER_PLAYER_TAKE_VILLAGER_MIN_DISTANCE &&
						    ActionEffectivenessAtPos(villager->Pos) > 0.0f)
						{
							found = villager;
							break;
						}
					}
				}
				if (found == NULL)
				{
					for (Villager* villager = town->HomelessList.head; villager != NULL; villager = villager->next)
					{
						if (villager->IsAvailableForWorshipSite(false) &&
						    gatePos.GetDistance(villager->Pos) > COMPUTER_PLAYER_TAKE_VILLAGER_MIN_DISTANCE)
						{
							found = villager;
							break;
						}
					}
				}
				if (found != NULL)
				{
					bestDesire = desire;
					bestVillager = found;
				}
			}
		}
		if (bestVillager != NULL)
		{
			node.RelevantObject = bestVillager;
			return bestDesire;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::PerformTakeVillagerToWorshipSite(CPDesireNode& node)
{
	Villager*    villager = dynamic_cast<Villager*>(node.GetRelevantObject());
	WorshipSite* site = dynamic_cast<WorshipSite*>(node.GetParentObject());
	if (ValidateObject(villager != NULL, "No Villager") && ValidateObject(site != NULL, "No Worship Site"))
	{
		MapCoords gatePos;
		if (site->GetGatePos(&gatePos) && ActionPickupObject(villager))
		{
			ActionState->AddSubAction(PLAYER_SUB_ACTION_MOVE_HAND_TO_POS,
			                          PlayerSubActionArgument::CreateList(
										  NEW(1874) PlayerSubActionArgument(gatePos.GetLHPoint()),
										  NEW(1875) PlayerSubActionArgument(COMPUTER_PLAYER_TAKE_VILLAGER_HAND_SPEED)));
			ActionState->AddSubAction(PLAYER_SUB_ACTION_WAIT,
			                          PlayerSubActionArgument::CreateList(NEW(1877) PlayerSubActionArgument(1.0f)));
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
				PlayerSubActionArgument::CreateList(NEW(1879) PlayerSubActionArgument(gatePos.GetLHPoint()),
			                                        NEW(1880) PlayerSubActionArgument(GetHandSpeed())));
		}
		return true;
	}
	return false;
}

float GComputerPlayer::FindWorshipSiteAndReturnHowMuchWorshipSiteNeedsRest(CPDesireNode& node)
{
	WorshipSite* bestSite = NULL;
	float        bestDesire = 0.0f;
	Citadel*     citadel = GetPlayer()->GetCitadel();
	if (citadel != NULL)
	{
		for (int siteIndex = 0; siteIndex < MAX_WORSHIP_SITES; siteIndex++)
		{
			WorshipSite* site = citadel->WorshipSites[siteIndex];
			if (site != NULL && site->GetNumberVillagersWorshipping() != 0)
			{
				float desire = site->CalculateDesireForRest();
				if (desire < COMPUTER_PLAYER_MIN_REST_DESIRE)
				{
					desire = 0.0f;
				}
				if (desire > bestDesire)
				{
					bestDesire = desire;
					bestSite = site;
				}
			}
		}
		if (bestSite != NULL)
		{
			node.RelevantObject = bestSite;
			return min(bestDesire * 2.0f, 1.0f);
		}
	}
	return 0.0f;
}

float GComputerPlayer::FindVillagerAndReturnDesireToBeTakenToTown(CPDesireNode& node)
{
	WorshipSite* site = dynamic_cast<WorshipSite*>(node.GetParentObject());
	Villager*    bestVillager = NULL;
	float        bestDesire = 0.0f;
	if (site != NULL && site->CalculateDesireForRest() > COMPUTER_PLAYER_TAKE_VILLAGER_MIN_REST)
	{
		for (LHLinkedNode<Villager*>* villagerNode = site->Worshippers.GetStart(); villagerNode != NULL;
		     villagerNode = villagerNode->next.Get())
		{
			Villager* villager = villagerNode->payload;
			float     desire = 1.0f - villager->GetLife();
			if (desire > bestDesire && villager->GetTown() != NULL)
			{
				bestDesire = desire;
				bestVillager = villager;
			}
		}
		if (bestVillager != NULL)
		{
			node.RelevantObject = bestVillager;
			if (bestDesire > COMPUTER_PLAYER_TAKE_VILLAGER_MAX_DESIRE)
			{
				return 1.0f;
			}
			return bestDesire;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::PerformTakeVillagerToTown(CPDesireNode& node)
{
	WorshipSite* site = dynamic_cast<WorshipSite*>(node.GetParentObject());
	Villager*    villager = dynamic_cast<Villager*>(node.GetRelevantObject());
	if (ValidateObject(villager != NULL, "No Villager") && ValidateObject(site != NULL, "No Worship Site") &&
	    ValidateObject(villager->GetTown() != NULL, "Villager has no town"))
	{
		Abode*    abode = villager->GetAbode();
		MapCoords dropPos;
		if (abode == NULL && villager->GetTown()->GetTownCentre() != NULL)
		{
			abode = villager->GetTown()->GetTownCentre();
		}
		if (abode != NULL)
		{
			float angle = GUtils::Get3DAngleFromXZ(abode->Pos, abode->GetArrivePos());
			float distance = abode->GetRadius() * COMPUTER_PLAYER_TOWN_DROP_RADIUS_SCALE + villager->GetRadius();
			dropPos = abode->Pos + GUtils::GetPosFromAngle(angle, distance);
		}
		else
		{
			dropPos = villager->GetTown()->Pos;
		}
		if (ActionPickupObject(villager))
		{
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
				PlayerSubActionArgument::CreateList(NEW(1990) PlayerSubActionArgument(dropPos.GetLHPoint()),
			                                        NEW(1991) PlayerSubActionArgument(GetHandSpeed())));
			return true;
		}
	}
	return false;
}

float GComputerPlayer::FindTownAndReturnDesireToDefendAgainstBeliefAttack(CPDesireNode& node)
{
	float bestDesire = 0.0f;
	Town* bestTown = NULL;
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		float desire = town->belief.GetBeliefChangeInPlayerDesire(GetPlayer());
		float beliefNeeded = town->GetBeliefNeededOrLeft(GetPlayer());
		if (desire > 0.0f && beliefNeeded != 0.0f && desire > bestDesire)
		{
			bestDesire = desire;
			bestTown = town;
		}
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
		return bestDesire;
	}
	return 0.0f;
}

float GComputerPlayer::FindSpellIconAndReturnDesireToUseAgainsBeliefAttack(CPDesireNode& node)
{
	Town* town = dynamic_cast<Town*>(node.GetRelevantObject());
	if (town != NULL && town->GetTownBeliefAttackDefendObject() != NULL)
	{
		WorshipSpellIcon* icon = NULL;
		float             desire =
			FindSpellIconAndReturnDesireToCast(&GComputerPlayer::BestShieldSpellToCast, town->GetAreaCentre(), &icon);
		desire *= town->GetBeliefAttackImportanceMultiplier(GetPlayer());
		if (icon != NULL)
		{
			node.RelevantObject = icon;
			return desire;
		}
	}
	return 0.0f;
}

float GComputerPlayer::BestShieldSpellToCast(MAGIC_TYPE type, const MapCoords& pos)
{
	if (type == MAGIC_TYPE_SHIELD)
	{
		if (!IsSpellAtPos(pos, type, 0.0f))
		{
			return COMPUTER_PLAYER_SHIELD_DESIRE;
		}
	}
	else if (type == MAGIC_TYPE_PHYSICAL_SHIELD)
	{
		if (!IsSpellAtPos(pos, type, 0.0f))
		{
			return COMPUTER_PLAYER_PHYSICAL_SHIELD_DESIRE;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::CastShieldToDefendAgainstBeliefAttack(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	Town*             town = dynamic_cast<Town*>(node.GetParentObject());
	if (ValidateObject(town != NULL, "No Town") && ValidateObject(icon != NULL, "No Object"))
	{
		MAGIC_TYPE type = icon->GetMagicType();
		GameThing* defendObject = town->GetTownBeliefAttackDefendObject();
		if (ValidateObject(defendObject != NULL, "No town object to defend"))
		{
			CastSpellFromGestureOrIcon(icon);
			CastSpell(town->GetAreaCentre(), icon, town->GetRadius());
			return true;
		}
	}
	return false;
}

float GComputerPlayer::FindParentTownAndReturnDesireToFulfillFoodDesire(CPDesireNode& node)
{
	Town* town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		float rawDesire = town->GetRawDesire(TOWN_DESIRE_INFO_FOR_FOOD);
		float desire = town->GetBeliefAttackImportanceMultiplier(GetPlayer()) * rawDesire;
		node.RelevantObject = town;
		return min(desire, 1.0f);
	}
	return 0.0f;
}

float GComputerPlayer::FindParentTownAndReturnDesireToFulfillWoodDesire(CPDesireNode& node)
{
	Town* town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		float rawDesire = town->GetRawDesire(TOWN_DESIRE_INFO_FOR_WOOD);
		float desire = town->GetBeliefAttackImportanceMultiplier(GetPlayer()) * rawDesire;
		node.RelevantObject = town;
		return min(desire, 1.0f);
	}
	return 0.0f;
}

float GComputerPlayer::FindVillagerAndReturnDesireToMakeDisciple(CPDesireNode& node)
{
	Town* town = dynamic_cast<Town*>(node.GetParentObject());
	if (town != NULL)
	{
		if ((float)town->stats.NumDisciples[VILLAGER_DISCIPLE_BREEDER] < COMPUTER_PLAYER_DISCIPLE_MIN_BREEDERS)
		{
			float breederDesire = FindFreeBreederInTownAndReturnDesireToPickup(node);
			if (breederDesire > 0.0f)
			{
				node.Argument.IntValue = VILLAGER_DISCIPLE_BREEDER;
				return breederDesire;
			}
		}
		float totemDesire;
		if (town->totem.Get() != NULL)
		{
			totemDesire = town->totem.Get()->GetWorshipPercentage();
		}
		else
		{
			totemDesire = 0.0f;
		}
		float totalDisciples = COMPUTER_PLAYER_DISCIPLE_SHARE_EPSILON;
		for (uint32_t discipleIndex = 0; discipleIndex < VILLAGER_DISCIPLE_LAST; discipleIndex++)
		{
			totalDisciples += town->stats.NumDisciples[discipleIndex];
		}
		float    bestDesire = 0.0f;
		uint32_t bestDisciple = VILLAGER_DISCIPLE_NONE;
		for (uint32_t disciple = VILLAGER_DISCIPLE_FARMER; disciple < VILLAGER_DISCIPLE_LAST; disciple++)
		{
			const DiscipleInfo* info = &GVillagerInfo::GetDiscipleInfo()[disciple];
			if (info->desire_i_fulfil != TOWN_DESIRE_INFO_NONE)
			{
				float availableAdults =
					town->stats.NumAdults * (1.0f - totemDesire) * COMPUTER_PLAYER_DISCIPLE_ADULT_RATIO;
				if (availableAdults != 0.0f)
				{
					float share =
						(town->stats.NumDisciples[disciple] + COMPUTER_PLAYER_DISCIPLE_SHARE_EPSILON) / totalDisciples;
					float weight = (1.0f - share) * COMPUTER_PLAYER_DISCIPLE_SHARE_WEIGHT;
					float filled = min(totalDisciples / availableAdults, 1.0f);
					float desire = town->GetDesire(info->desire_i_fulfil) * (1.0f - filled) * weight;
					if (desire > bestDesire)
					{
						bestDesire = desire;
						bestDisciple = disciple;
					}
				}
			}
		}
		if (bestDisciple != VILLAGER_DISCIPLE_NONE)
		{
			node.Argument.IntValue = bestDisciple;
			return FindFreeVillagerInTownAndReturnDesireToPickup(node) * bestDesire;
		}
	}
	return 0.0f;
}

bool32_t GComputerPlayer::MakeVillagerDisciple(CPDesireNode& node)
{
	Villager* villager = dynamic_cast<Villager*>(node.GetRelevantObject());
	Town*     town = dynamic_cast<Town*>(node.GetParentObject());
	if (ValidateObject(villager != NULL, "No Villager") && ValidateObject(town != NULL, "No Town"))
	{
		villager->SetVillagerDisciple(NULL, (VILLAGER_DISCIPLE)node.Argument.IntValue, true);
		if (ActionPickupObject(villager))
		{
			ActionState->AddSubAction(
				PLAYER_SUB_ACTION_DROP_OBJECT_IN_HAND_AT_POS,
				PlayerSubActionArgument::CreateList(NEW(2202) PlayerSubActionArgument(villager->Pos.GetLHPoint()),
			                                        NEW(2202) PlayerSubActionArgument(GetHandSpeed())));
			return true;
		}
	}
	return false;
}

bool32_t GComputerPlayer::CastSpellOnWorshippers(CPDesireNode& node)
{
	WorshipSpellIcon* icon = dynamic_cast<WorshipSpellIcon*>(node.GetRelevantObject());
	WorshipSite*      site = dynamic_cast<WorshipSite*>(node.GetParentObject());
	if (icon != NULL && site != NULL)
	{
		MAGIC_TYPE type = icon->GetMagicType();
		Villager*  weakestVillager = NULL;
		float      lowestLife = 1.0f;
		for (LHLinkedNode<Villager*>* villagerNode = site->Worshippers.GetStart(); villagerNode != NULL;
		     villagerNode = villagerNode->next.Get())
		{
			Villager* villager = villagerNode->payload;
			if (villager->GetFinalState() != VILLAGER_STATE_HIDING_AT_WORSHIP_SITE)
			{
				float life = villager->GetLife();
				if (life < lowestLife)
				{
					lowestLife = life;
					weakestVillager = villager;
				}
			}
		}
		if (ValidateObject(weakestVillager != NULL, "No villager to heal") && CastSpellFromGestureOrIcon(icon))
		{
			return CastSpell(weakestVillager->Pos, icon, 0.0f);
		}
	}
	return false;
}

float GComputerPlayer::FindTownAndReturnDesireToProtect(CPDesireNode& node)
{
	Town* bestTown = NULL;
	float bestDesire = 0.0f;
	for (Town* town = GetPlayer()->towns.Get(); town != NULL; town = town->next)
	{
		float highest = 0.0f;
		float magic = 0.0f;
		float physical = 0.0f;
		if (town->GetHighestTownEffectMagicAndPhysical(highest, magic, physical) && highest > bestDesire)
		{
			MAGIC_TYPE type;
			if (physical > magic)
			{
				type = MAGIC_TYPE_PHYSICAL_SHIELD;
			}
			else
			{
				type = MAGIC_TYPE_SHIELD;
			}
			if (!IsSpellAtPos(town->GetAreaCentre(), type, 0.0f))
			{
				bestDesire = highest;
				bestTown = town;
			}
		}
	}
	if (bestTown != NULL)
	{
		node.RelevantObject = bestTown;
		return bestDesire;
	}
	return 0.0f;
}

float GComputerPlayer::FindTownAndReturnHowMuchTownNeedsPopulation(CPDesireNode& node)
{
	uint32_t townsLeft = GetPlayer()->towns.count;
	if (townsLeft != 0)
	{
		uint32_t startIndex = GAME_RAND(2290, townsLeft);
		Town*    town = GetPlayer()->towns.Get();
		while (town != NULL && startIndex != 0)
		{
			town = town->next;
			startIndex--;
		}
		do
		{
			if (town == NULL)
			{
				return 0.0f;
			}
			if ((float)town->stats.NumDisciples[VILLAGER_DISCIPLE_BREEDER] < COMPUTER_PLAYER_DISCIPLE_MIN_BREEDERS)
			{
				node.RelevantObject = town;
				return 1.0f;
			}
			town = town->next;
			if (town == NULL)
			{
				town = GetPlayer()->towns.Get();
			}
			townsLeft--;
		} while (townsLeft != 0);
	}
	return 0.0f;
}
