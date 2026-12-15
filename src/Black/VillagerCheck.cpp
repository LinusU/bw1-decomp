#include "GameTimeConstants.h"
#include "Villager.h"

#include "chlasm/GStates.h"

#include "Abode.h"
#include "Field.h"
#include "FishFarm.h"
#include "Map.h"
#include "MultiMapFixed.h"
#include "ObjectInfo.h"
#include "Object.h"
#include "Player.h"
#include "Town.h"
#include "TownCentre.h"
#include "Tree.h"
#include "Utils.h"
#include "VillagerInfo.h"

#define INTERACT_SEARCH_SPIRAL_SIZE  9
#define INTERACT_DESIRE_MAX_DISTANCE 6.0f
#define INTERACT_MIN_DESIRE          0.001f

static float GetInteractWeight(Villager* villager, Object* object)
{
	float distance = object->GetDistanceFromObject((Object*)villager);
	if (!(distance > 0.0f))
		distance = 0.0f;
	float desire = villager->CalculateDesireChangeByDistance(distance, INTERACT_DESIRE_MAX_DISTANCE);
	return desire * ((const GObjectInfo*)object->info)->VillagerInteractDesire;
}

bool32_t Villager::InteractDecideWhatToDoForOtherVillager()
{
	return 0;
}

bool32_t Villager::InteractDecideWhatToDo()
{
	return DecideWhatToDo();
}

bool32_t Villager::CheckMoveHouse(Object* object)
{
	Abode* abode = dynamic_cast<Abode*>(object);
	if (abode != NULL)
	{
		float fullness;
		if (IsChild())
			fullness = abode->GetPercentAbodeFullWithChildren();
		else
			fullness = abode->GetPercentAbodeFullWithAdults();
		if (fullness < 1.0f)
		{
			ForceMoveVillagerToAbode(abode);
			return true;
		}
		Town* town = abode->GetTown();
		if (town != NULL)
			return CheckMoveIntoTown(*town);
	}
	return false;
}

bool32_t Villager::CheckMoveIntoTown(Town& target_town)
{
	// TODO: ~6% (diff-alignment artifact) — tail-duplication-asymmetry (OPEN). Logic verified
	// identical to target: FindAbodeWithSpaceInTown, else IsSpaceForNewVillager, else town_centre
	// (0x9a4), else AbodeList.head (0x754), then ForceMoveVillagerToAbode + return true. The only
	// difference is block layout: the target shares ONE `xor eax,eax` return-false tail reached by
	// two `je`s (from !space and head==NULL); our build duplicates it (a no-xor fall-through return
	// on the head==NULL path). Both this nested form and an early-return-for-success form compile to
	// byte-identical output (6.1%), so it is compiler-controlled, not source-fixable here.
	Abode* abode = target_town.FindAbodeWithSpaceInTown(this, 0.0f);
	if (abode == NULL)
	{
		if (!target_town.IsSpaceForNewVillager())
			return false;
		abode = target_town.town_centre;
		if (abode == NULL)
		{
			abode = target_town.AbodeList.head;
			if (abode == NULL)
				return false;
		}
	}
	ForceMoveVillagerToAbode(abode);
	return true;
}

bool32_t Villager::CheckInteractWithAnimal()
{
	return false;
}

bool32_t Villager::CheckInteractWithWorshipSite()
{
	return false;
}

bool32_t Villager::CheckInteractWithAbode()
{
	MultiMapFixed* mmf = dynamic_cast<MultiMapFixed*>((Object*)TargetThing);
	if (mmf != NULL && mmf->IsAvailable())
	{
		bool sameTown;
		if ((!mmf->IsBuilt() || mmf->GetDesireToBeRepaired() > 0.0f) && mmf->GetPlayer() == GetPlayer() &&
		    ((sameTown = mmf->GetTown() == GetTown()) || mmf->IsTownCentre()))
		{
			if (!sameTown)
				ForceMoveVillagerToAbode((Abode*)mmf);
			if (SetupBuildingObject(mmf) == 1)
			{
				GetPlayer()->MakeCreatureEmpathiseWithPlayerTownDesire(TOWN_DESIRE_INFO_FOR_ABODES, 0.5f, Pos);
				return true;
			}
			return DecideWhatToDo();
		}
		if (CheckMoveHouse(mmf) == 1)
			return true;
		if (mmf->GetPlayer() != GetPlayer())
		{
			TradeTown = mmf->GetTown();
			SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
			return true;
		}
		if (mmf->IsWorkshop())
		{
			SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
			return true;
		}
		if (GetAbode() == mmf)
			return GoHome();
	}
	return false;
}

bool32_t Villager::CheckInteractWithField()
{
	Field* field = dynamic_cast<Field*>((Object*)TargetThing);
	if (field->GetPlayer() == GetPlayer())
	{
		if (SetFarmerGotoField(field, 1) == 1)
		{
			if (GetPlayer() != NULL)
				GetPlayer()->MakeCreatureEmpathiseWithPlayerTownDesire(TOWN_DESIRE_INFO_FOR_FOOD, 0.5f, Pos);
			return true;
		}
	}
	return false;
}

bool32_t Villager::CheckInteractWithFishFarm()
{
	FishFarm* fishFarm = dynamic_cast<FishFarm*>((Object*)TargetThing);
	if (fishFarm->GetPlayer() == GetPlayer())
	{
		if (VillagerBecomesFisherman(fishFarm) == 1)
		{
			if (GetPlayer() != NULL)
				GetPlayer()->MakeCreatureEmpathiseWithPlayerTownDesire(TOWN_DESIRE_INFO_FOR_FOOD, 0.5f, Pos);
			return true;
		}
	}
	return false;
}

bool32_t Villager::CheckInteractWithTree()
{
	Tree* tree = dynamic_cast<Tree*>((Object*)TargetThing);
	if (tree != NULL && FindTreeNearVillager(&tree))
	{
		if (GetPlayer() != NULL)
			GetPlayer()->MakeCreatureEmpathiseWithPlayerTownDesire(TOWN_DESIRE_INFO_FOR_WOOD, 0.5f, Pos);
		SetTopState(VILLAGER_STATE_FORESTER_ARRIVES_AT_FOREST);
		return ForesterArrivesAtForest();
	}
	SetTopState(VILLAGER_STATE_INTERACT_DECIDE_WHAT_TO_DO);
	return true;
}

bool32_t Villager::CheckInteractWithBall()
{
	return false;
}

bool32_t Villager::CheckInteractWithPot()
{
	return true;
}

bool32_t Villager::CheckInteractWithRock()
{
	return true;
}

bool32_t Villager::CheckInteractWithFootBall()
{
	return false;
}

bool32_t Villager::CheckInteractWithVillager()
{
	Villager* other = dynamic_cast<Villager*>((Object*)TargetThing);
	if (other != NULL && other->IsFunctional())
	{
		if (other->GetPlayer() == GetPlayer() && IsSexuallyActive() && other->IsSexuallyActive() &&
		    ((const GVillagerInfo*)info)->sex != ((const GVillagerInfo*)other->info)->sex)
		{
			MakeVillagesMeet(other, VILLAGER_STATE_START_HAVING_SEX, 0.562f);
			TargetThing = other;
			other->TargetThing = this;
			return true;
		}
		MakeVillagesMeet(other, VILLAGER_STATE_VILLAGER_GOSSIPS, 3.0f);
		return true;
	}
	return false;
}

void Villager::SetDiscipleFollower(VILLAGER_DISCIPLE disciple_type)
{
	Flags |= VILLAGER_FLAG_DISCIPLE_FOLLOWER;
	DiscipleType = disciple_type;
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
}

bool32_t Villager::CheckInteractWithMagicLiving()
{
	return false;
}

bool32_t Villager::FindCloseObjectsForInteract(LHOrderedLinkedList<SortedObject>* objects, const MapCoords& pos)
{
	if (objects == NULL)
		return false;
	MapCoords searchPos = pos;
	long      spiralX = 1;
	long      spiralZ = 1;
	bool32_t  found = false;
	for (int count = INTERACT_SEARCH_SPIRAL_SIZE; count != 0; count--)
	{
		if (searchPos.InBounds())
		{
			for (MapCellIterator it = searchPos.GetFirstIterator(); it.object != NULL;)
			{
				Object* object = it.object;
				if (object != this && object->IsAvailable())
				{
					float weight = GetInteractWeight(this, object);
					if (weight > INTERACT_MIN_DESIRE)
					{
						OrderedNode<SortedObject>* node = new OrderedNode<SortedObject>((SortedObject*)object, NULL);
						OrderedNode<SortedObject>* previous = NULL;
						OrderedNode<SortedObject>* current = objects->head;
						while (current != NULL)
						{
							if (GetInteractWeight(this, current->data) < weight)
								break;
							previous = current;
							current = current->next;
						}
						node->next = current;
						if (previous == NULL)
							objects->head = node;
						else
							previous->next = node;
						objects->count++;
						found = true;
					}
				}
				it.object = object->GetMapChild(*it.cell);
				it.MoveToMobileObsIfNeededAndPoss();
			}
		}
		searchPos += *GUtils::Spiral(spiralX, spiralZ);
	}
	return found;
}
