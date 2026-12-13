// Native implementation of the storage pit construction that upstream has not decompiled yet.
#include <Black/GameOSFile.h>
#include <Black/StoragePit.h>

#include <Black/AbodeInfo.h>
#include <Black/Game3DObject.h>
#include <Black/MapCoords.h>
#include <Black/PileFood.h>
#include <Black/PileWood.h>
#include <Black/Pot.h>
#include <Black/PotInfo.h>
#include <Black/Player.h>
#include <Black/InterfaceStatus.h>
#include <Black/Rand.h>
#include <Black/Town.h>
#include <Black/TownDesireFlags.h>

namespace
{
enum
{
	FOOD_PILE_SPECIAL_POS_FIRST = 5,
	TOWN_DESIRE_FLAG_SPECIAL_POS_FIRST = 12,
};
} // namespace

// BW1W120 00732b90 BW1M119 inlined
StoragePit::StoragePit(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                       float food, int wood)
	: Abode(coords, info, town, y_angle, scale, food, wood)
{
	FoodPiles[0] = NULL;
	for (int i = 0; i < MAX_WOOD_PILES; i++)
	{
		WoodPiles[i] = NULL;
	}
}

// BW1W120 007336e0 BW1M119 0115a060
MapCoords StoragePit::GetTownDesireFlagPos(unsigned long index)
{
	MapCoords pos;
	GetSpecialPos(index + TOWN_DESIRE_FLAG_SPECIAL_POS_FIRST, &pos);
	return pos;
}

// BW1W120 00733350 BW1M119 0115a5e0
MapCoords StoragePit::GetResourcePos(RESOURCE_TYPE type, uint32_t index)
{
	MapCoords pos;
	if (type == RESOURCE_TYPE_FOOD)
	{
		GetSpecialPos(index + FOOD_PILE_SPECIAL_POS_FIRST, &pos);
		return pos;
	}
	if (type == RESOURCE_TYPE_WOOD)
	{
		GetSpecialPos(index, &pos);
		return pos;
	}
	return Pos;
}

// BW1W120 00732ea0 BW1M119 0115af50
void StoragePit::InitDesireFlags()
{
	Town* owner = GetTown();
	if (owner == NULL)
	{
		return;
	}
	for (int i = 0; i < TOWN_DESIRE_INFO_LAST; i++)
	{
		TownDesireFlags* flags = owner->town_desire_flags[i];
		if (flags != NULL)
		{
			MapCoords pos = GetTownDesireFlagPos(flags->Slot);
			flags->ActualMoveMapObject(pos);
		}
	}
}

namespace
{
// Pours as much of the remaining resource as the pile accepts, creating the pile if it does not exist yet.
template <class Pile>
void AddToPile(StoragePit* pit, Pile*& pile, RESOURCE_TYPE type, POT_INFO pot_info, uint32_t index, uint32_t& remaining,
               uint32_t& added, bool poisoned)
{
	if (pile == NULL)
	{
		pile = (Pile*)Pot::Create(pit->GetResourcePos(type, index), &GPotInfo::GetInfo()[pot_info], 0, pit, NULL, false,
		                          pit->GetYAngle(), 1.0f, false);
		pile->SetPoisoned(poisoned || pile->IsPoisoned());
	}
	if (pile != NULL && pile->IsAvailable())
	{
		uint32_t pile_added = pile->JustAddResource(type, remaining, poisoned);
		added += pile_added;
		remaining -= pile_added;
	}
}
} // namespace

// BW1W120 00732f60 BW1M119 01003d50
uint32_t StoragePit::AddResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool poisoned,
                                 const MapCoords* coords, int from_other_player)
{
	if (building_site != NULL && (type == RESOURCE_TYPE_WOOD || type == RESOURCE_TYPE_ANY))
	{
		return building_site->AddResource(type, amount, status, poisoned, NULL, 0);
	}
	uint32_t added = 0;
	if (type == RESOURCE_TYPE_FOOD)
	{
		for (uint32_t i = 0; i < MAX_FOOD_PILES && amount != 0; i++)
		{
			AddToPile(this, FoodPiles[i], type, (POT_INFO)(POT_INFO_STORAGE_PIT_FOOD_PILE + i), i, amount, added,
			          poisoned);
		}
	}
	else if (type == RESOURCE_TYPE_WOOD)
	{
		for (uint32_t i = 0; i < MAX_WOOD_PILES && amount != 0; i++)
		{
			AddToPile(this, WoodPiles[i], type, (POT_INFO)(POT_INFO_WOOD_PILE_1 + i), i, amount, added, poisoned);
		}
	}
	Town* owner = GetTown();
	if (GetResource(type) == 0 && added != 0 && owner != NULL)
	{
		owner->DesireDirty = true;
		owner->DesireDirtyTimer = 0;
	}
	return DoResourceAdding(type, added, status, poisoned, *coords, from_other_player);
}

// BW1W120 00732f30 BW1M119 0115aeb0
void StoragePit::MakeFunctional()
{
	Abode::MakeFunctional();
	Town* owner = GetTown();
	if (owner != NULL)
	{
		GetTown()->SetStoragePit(this);
	}
}

// BW1W120 00732e80 BW1M119 0115b080
void StoragePit::CallVirtualFunctionsForCreation(const MapCoords&)
{
	Abode::CallVirtualFunctionsForCreation(Pos);
	Game3dObject->UpdateMelting();
}

// BW1W120 00732d60 BW1M119 0115b120
StoragePit* StoragePit::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                               float food, int wood)
{
	StoragePit* pit = NEW(110) StoragePit(coords, info, town, y_angle, scale, food, wood);
	if (pit == NULL)
	{
		return NULL;
	}
	pit->CallVirtualFunctionsForCreation(coords);
	pit->FoodPiles[0] = (PileFood*)Pot::Create(pit->GetResourcePos(RESOURCE_TYPE_FOOD, 0),
	                                           &GPotInfo::GetInfo()[POT_INFO_STORAGE_PIT_FOOD_PILE], 0, pit, NULL,
	                                           false, pit->GetYAngle(), 1.0f, false);
	for (int i = 0; i < MAX_WOOD_PILES; i++)
	{
		pit->WoodPiles[i] = (PileWood*)Pot::Create(pit->GetResourcePos(RESOURCE_TYPE_WOOD, i),
		                                           &GPotInfo::GetInfo()[POT_INFO_WOOD_PILE_1 + i], 0, pit, NULL, false,
		                                           pit->GetYAngle(), 1.0f, false);
	}
	pit->InitDesireFlags();
	return pit;
}

// BW1W120 00733400 BW1M119 inlined
MapCoords StoragePit::GetResourceNearestEdge(RESOURCE_TYPE, Object*, int)
{
	return GetArrivePos();
}

namespace
{
void RemoveFromPile(PotStructure* pile, RESOURCE_TYPE type, uint32_t& remaining, uint32_t& removed)
{
	if (pile != NULL)
	{
		uint32_t pile_removed = pile->JustRemoveResource(type, remaining, NULL);
		removed += pile_removed;
		remaining -= pile_removed;
	}
}
} // namespace

// BW1W120 007332a0 BW1M119 0115a790
uint32_t StoragePit::RemoveResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool* param_4)
{
	uint32_t removed = 0;
	if (type == RESOURCE_TYPE_FOOD)
	{
		for (int i = MAX_FOOD_PILES - 1; i >= 0 && amount != 0; i--)
		{
			RemoveFromPile(FoodPiles[i], type, amount, removed);
		}
	}
	else if (type == RESOURCE_TYPE_WOOD)
	{
		for (int i = MAX_WOOD_PILES - 1; i >= 0 && amount != 0; i--)
		{
			RemoveFromPile(WoodPiles[i], type, amount, removed);
		}
	}
	if (removed != 0)
	{
		DoResourceRemoving(type, removed, status, param_4);
	}
	return removed;
}

namespace
{
bool IsPilePoisoned(Pot* pile)
{
	return pile != NULL && pile->IsAvailable() && pile->IsPoisoned();
}

void PoisonPile(Pot* pile, RESOURCE_TYPE type, int poisoned)
{
	if (pile != NULL && pile->IsAvailable())
	{
		pile->SetPoisonedResource(type, poisoned || pile->IsPoisoned());
	}
}
} // namespace

// BW1W120 00733550 BW1M119 inlined
bool StoragePit::IsPoisonedResource(RESOURCE_TYPE type)
{
	if (type == RESOURCE_TYPE_FOOD)
	{
		for (int i = 0; i < MAX_FOOD_PILES; i++)
		{
			if (IsPilePoisoned(FoodPiles[i]))
			{
				return true;
			}
		}
	}
	else if (type == RESOURCE_TYPE_WOOD)
	{
		for (int i = 0; i < MAX_WOOD_PILES; i++)
		{
			if (IsPilePoisoned(WoodPiles[i]))
			{
				return true;
			}
		}
	}
	return false;
}

// BW1W120 007336b0 BW1M119 0115a140
bool StoragePit::IsPoisoned()
{
	return IsPoisonedResource(RESOURCE_TYPE_FOOD) || IsPoisonedResource(RESOURCE_TYPE_WOOD);
}

// BW1W120 007335f0 BW1M119 0115a1f0
void StoragePit::SetPoisonedResource(RESOURCE_TYPE type, int poisoned)
{
	if (type == RESOURCE_TYPE_FOOD)
	{
		PoisonPile(FoodPiles[0], type, poisoned);
	}
	else if (type == RESOURCE_TYPE_WOOD)
	{
		for (int i = 0; i < MAX_WOOD_PILES; i++)
		{
			PoisonPile(WoodPiles[i], type, poisoned);
		}
	}
}

// BW1W120 007335d0 BW1M119 0115a370
void StoragePit::SetPoisoned(bool32_t poisoned)
{
	SetPoisonedResource(RESOURCE_TYPE_FOOD, poisoned);
}

// BW1W120 007338d0 BW1M119 01159ba0
bool32_t StoragePit::Save(GameOSFile& file)
{
	if (!Abode::Save(file))
	{
		return false;
	}
	file.WritePtrArray((GameThing**)FoodPiles, MAX_FOOD_PILES);
	file.WritePtrArray((GameThing**)WoodPiles, MAX_WOOD_PILES);
	return true;
}

// BW1W120 00733920 BW1M119 01159b00
bool32_t StoragePit::Load(GameOSFile& file)
{
	if (!Abode::Load(file))
	{
		return false;
	}
	file.ReadPtrArray((GameThing**)FoodPiles);
	file.ReadPtrArray((GameThing**)WoodPiles);
	return true;
}

namespace
{
template <class Pile> void ReleasePile(Pile*& pile, int delete_now)
{
	if (pile != NULL && pile->IsAvailable())
	{
		pile->SetMultiMapFixed(NULL);
		pile->ToBeDeleted(delete_now);
		pile = NULL;
	}
}
} // namespace

// BW1W120 00732c30 BW1M119 0115b4d0
void StoragePit::ToBeDeleted(int delete_now)
{
	DeleteDependancys();
	for (int i = 0; i < MAX_FOOD_PILES; i++)
	{
		ReleasePile(FoodPiles[i], delete_now);
	}
	for (int i = 0; i < MAX_WOOD_PILES; i++)
	{
		ReleasePile(WoodPiles[i], delete_now);
	}
	Abode::ToBeDeleted(delete_now);
}

// BW1W120 00732cd0 BW1M119 0115b390
void StoragePit::DeleteDependancys()
{
	Town* owner = GetTown();
	if (owner != NULL)
	{
		Abode* replacement = NULL;
		if (owner->GetStoragePit() == this)
		{
			for (replacement = GetTown()->AbodeList.Get(); replacement != NULL; replacement = replacement->next)
			{
				if ((replacement->GetInfo()->AbodeType & ABODE_TYPE_STORAGE_PIT) && replacement->IsFunctional() &&
				    this != replacement)
				{
					break;
				}
			}
		}
		GetTown()->SetStoragePit(dynamic_cast<StoragePit*>(replacement));
	}
	Abode::DeleteDependancys();
}

// BW1W120 00732c10 BW1M119 0115b630
void StoragePit::Delete()
{
	DeleteDependancys();
	Abode::Delete();
}

// How much more of the resource the pit holds than its piles can take.
// BW1W120 00733260 BW1M119 0115a910
int StoragePit::CalulateAmountOverMaximum(RESOURCE_TYPE type)
{
	if (type == RESOURCE_TYPE_WOOD)
	{
		return GetResource(type) - MAX_WOOD_PILES * GPotInfo::GetInfo()[POT_INFO_WOOD_PILE_1].MaxResource;
	}
	return GetResource(type) - GPotInfo::GetInfo()[POT_INFO_STORAGE_PIT_FOOD_PILE].MaxResource;
}

// BW1W120 00733810 BW1M119 0115a360
bool32_t StoragePit::DoCreatureMimicAfterAddingResource(RESOURCE_TYPE type, GInterfaceStatus& status)
{
	if (MultiMapFixed::DoCreatureMimicAfterAddingResource(type, status))
	{
		return true;
	}
	DETECTED_PLAYER_ACTION action;
	bool                   fromOwnStore = status.MultiPickupPlayer == status.GetPlayer();
	if (type == RESOURCE_TYPE_FOOD)
	{
		if (fromOwnStore)
		{
			action = DETECTED_PLAYER_ACTION_PUT_FOOD_IN_STORAGE_PIT;
		}
		else
		{
			action = GAME_RAND(688, 2) != 0 ? DETECTED_PLAYER_ACTION_STEAL_FOOD_FROM_STORAGE_PIT
			                                : DETECTED_PLAYER_ACTION_STEAL_FOOD_FROM_FARM;
		}
	}
	else
	{
		action = fromOwnStore ? DETECTED_PLAYER_ACTION_PUT_WOOD_IN_STORAGE_PIT
		                      : DETECTED_PLAYER_ACTION_STEAL_WOOD_FROM_STORAGE_PIT;
	}
	status.GetPlayer()->ConsiderMakingCreatureMimicPlayer(&status, action, this, MAGIC_TYPE_NONE);
	return true;
}
