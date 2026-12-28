#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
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
#include "TotemStatue.h"
#include "Town.h"
#include "TownCentre.h"
#include "Tree.h"
#include "Utils.h"
#include "VillagerInfo.h"
#include "WorshipSite.h"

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

// BW1W120 00756d30 BW1M119 0157b5f0
bool32_t Villager::InteractDecideWhatToDoForOtherVillager()
{
	MapCoords searchPos = Pos;
	int       count = INTERACT_SEARCH_SPIRAL_SIZE;
	long      spiralX = 1;
	long      spiralZ = 1;
	do
	{
		for (Object* object = searchPos.GetFirstObjectFixed(); object != NULL; object = object->GetMapChild(searchPos))
		{
			if (object != this && object->IsAvailable() && object->IsAbode() &&
			    CheckMoveHouse(dynamic_cast<Abode*>(object)) == 1)
			{
				return true;
			}
		}
		count--;
		searchPos += *GUtils::Spiral(spiralX, spiralZ);
	} while (count != 0);
	return DecideWhatToDo();
}

// BW1W120 00756e10 BW1M119 0157b580
bool32_t Villager::InteractDecideWhatToDo()
{
	return DecideWhatToDo();
}

// BW1W120 00757180 BW1M119 0157b170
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

// BW1W120 00757210 BW1M119 0157b080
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

// BW1W120 00757260 BW1M119 0157b040
bool32_t Villager::CheckInteractWithAnimal()
{
	return false;
}

// BW1W120 00757270 BW1M119 0157ad60
bool32_t Villager::CheckInteractWithWorshipSite()
{
	MultiMapFixed* target = dynamic_cast<MultiMapFixed*>((Object*)TargetThing);
	if ((!target->IsBuilt() || target->GetDesireToBeRepaired() > 0.0f) && target->GetPlayer() == GetPlayer() &&
	    SetupBuildingObject(target) == 1)
	{
		if (GetPlayer() != NULL)
			GetPlayer()->MakeCreatureEmpathiseWithPlayerTownDesire(TOWN_DESIRE_INFO_TO_BUILD, 0.5f, Pos);
		return true;
	}
	Town* town = GetTown();
	if (town == NULL)
		return false;
	WorshipSite* site = GetWorshipSite();
	if (site == NULL)
		return false;
	GPlayer* player = site->GetPlayer();
	if (TargetThing->GetPlayer() != player || !site->IsFunctional())
		return false;
	if (GetPlayer() != NULL)
		GetPlayer()->MakeCreatureEmpathiseWithPlayerTownDesire(TOWN_DESIRE_INFO_FOR_SUPPLY_WORSHIP, 0.5f, Pos);
	if (CheckNeededForWorship() == 1)
		return true;
	float percentage = 1.0 / town->GetPopulation() + town->worship_percentage;
	if (!(percentage > 1.0f) && town->GetTotemStatue() != NULL)
		town->GetTotemStatue()->SetWorshipPercentage(percentage);
	if (CheckNeededForWorship() == 1)
		return true;
	return false;
}

// BW1W120 00757420 BW1M119 0157aa80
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

// BW1W120 00757590 BW1M119 0157a940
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

// BW1W120 00757610 BW1M119 0157a800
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

// BW1W120 00757690 BW1M119 0157a6d0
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

// BW1W120 00757720 BW1M119 0157a690
bool32_t Villager::CheckInteractWithBall()
{
	return false;
}

// BW1W120 00757730 BW1M119 0157a650
bool32_t Villager::CheckInteractWithPot()
{
	return true;
}

// BW1W120 00757740 BW1M119 0157a610
bool32_t Villager::CheckInteractWithRock()
{
	return true;
}

// BW1W120 00757750 BW1M119 0157a5c0
bool32_t Villager::CheckInteractWithFootBall()
{
	return false;
}

// BW1W120 00757760 BW1M119 0157a420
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

// BW1W120 00757820 BW1M119 0157a390
void Villager::SetDiscipleFollower(VILLAGER_DISCIPLE disciple_type)
{
	Flags |= VILLAGER_FLAG_DISCIPLE_FOLLOWER;
	DiscipleType = disciple_type;
	SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
}

// BW1W120 00757850 BW1M119 0157a340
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
