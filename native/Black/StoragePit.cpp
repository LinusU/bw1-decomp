// Native implementation of the storage pit construction that upstream has not decompiled yet.
#include <Black/StoragePit.h>

#include <Black/Game3DObject.h>
#include <Black/MapCoords.h>
#include <Black/PileFood.h>
#include <Black/PileWood.h>
#include <Black/Pot.h>
#include <Black/PotInfo.h>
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
