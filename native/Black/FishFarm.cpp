// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/FishFarm.h>
#include <Black/FishFarmInfo.h>
#include <Black/GameOSFile.h>
#include <Black/Game.h>
#include <Black/MaxFloat.h>
#include <Black/Town.h>
#include <Black/Utils.h>
#include <LHALL/Released/Headers/LH3DDivers.h> /* For class FishRush */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

// BW1W120 00ccfc78
GFishFarmInfo GFishFarmInfo::Infos[FISH_FARM_INFO_LAST];

// BW1W120 0052c7b0 BW1M119 010e1820
FishFarm* FishFarm::Create(const MapCoords& coords, const GFishFarmInfo* info, Town* town)
{
	MapCoords centred = coords;
	centred.CentreOnMap();
	FishFarm* fish_farm = NEW(126) FishFarm(centred, info, town);
	if (fish_farm != NULL)
	{
		fish_farm->CallVirtualFunctionsForCreation(centred);
	}
	return fish_farm;
}

// BW1W120 0052c360 BW1M119 010e26d0
FishFarm::FishFarm(const MapCoords& coords, const GFishFarmInfo* info, Town* town)
	: MultiMapFixed(coords, info, 0.0f, 1.0f, 1.0f, 0)
{
	GGame::g_game->GameLists.FishFarms.AddToFirst(this);
	this->town = Town::GetNearestTownToPos(coords, TRIBE_TYPE_NONE, ABODE_TYPE_ANY, MaxFloat);
	if (this->town.Get() != NULL)
	{
		this->town.Get()->FishFarms.Add(this);
	}
	field_0x90[0] = 1.0f;
	field_0x90[1] = GetFoodValue(FOOD_TYPE_RESOURCE);
}

// BW1W120 0052d360 BW1M119 010e01a0
FishFarm* FishFarm::FindClosestFishFarm(const MapCoords& pos, float max_distance)
{
	FishFarm* closest = NULL;
	for (FishFarm* farm = GGame::g_game->GameLists.FishFarms.Get(); farm != NULL; farm = farm->next.Get())
	{
		float distance = GUtils::GetDistanceInMetres(pos, farm->Pos);
		if (distance < max_distance)
		{
			max_distance = distance;
			closest = farm;
		}
	}
	return closest;
}

// BW1W120 0052d1e0 BW1M119 01064e40
float FishFarm::GetFoodValue(FOOD_TYPE type)
{
	if (type == info->GetFoodType() || type == FOOD_TYPE_RESOURCE)
	{
		if ((GetFoodType() & FOOD_TYPE_RESOURCE) != 0)
		{
			return info->FoodValue;
		}
	}
	return 0.0f;
}

// BW1W120 0052c940 BW1M119 01007120
bool32_t FishFarm::GetNextPos(MapCoords& pos, uint32_t& index)
{
	if (index != 0)
	{
		return false;
	}
	index = 1;
	pos = Pos;
	return true;
}

// BW1W120 0052ca10 BW1M119 010e12e0
void FishFarm::InsertMapObject()
{
	MapCoords pos;
	uint32_t  index = 0;
	while (GetNextPos(pos, index))
	{
		InsertMapObjectToCellAssumeFixed(pos.ToMap());
	}
	Flags |= GAME_THING_WITH_POS_FLAG_IN_MAP;
}

// BW1W120 0052ca70 BW1M119 010e1230
void FishFarm::RemoveMapObject()
{
	MapCoords pos;
	uint32_t  index = 0;
	while (GetNextPos(pos, index))
	{
		RemoveMapObjectFromCell(pos.ToMap());
	}
	Flags &= ~GAME_THING_WITH_POS_FLAG_IN_MAP;
}

// BW1W120 0052c980 BW1M119 010e1390
bool32_t FishFarm::IsObjectInMap()
{
	MapCoords pos;
	uint32_t  index = 0;
	while (GetNextPos(pos, index))
	{
		Object* object = pos.GetFirstObjectFixed();
		while (object != this)
		{
			if (object == NULL)
			{
				return false;
			}
			object = object->GetMapChild(pos);
		}
	}
	return true;
}

// BW1W120 0052cad0 BW1M119 0109c180
Object* FishFarm::GetMapChild(const MapCell& cell)
{
	MapCoords pos;
	uint32_t  index = 0;
	while (GetNextPos(pos, index))
	{
		if (pos.MapX() == cell.GetX() && pos.MapZ() == cell.GetZ())
		{
			return MultiChildrenArray.array[index - 1].object.Get();
		}
	}
	return NULL;
}

// BW1W120 0052cb70 BW1M119 010e0ef0
void FishFarm::SetMapChild(Object* child, MapCell* cell)
{
	MapCoords pos;
	uint32_t  index = 0;
	while (GetNextPos(pos, index))
	{
		if (pos.MapX() == cell->GetX() && pos.MapZ() == cell->GetZ())
		{
			MultiChildrenArray.array[index - 1].object.Set(child);
			return;
		}
	}
}

// BW1W120 0052d130 BW1M119 01061af0
uint32_t FishFarm::Process()
{
	if (GGame::g_game->data.GetGameTurn() % static_cast<const GFishFarmInfo*>(info)->FishRegrowthInterval == 0)
	{
		field_0x90[1] += 1.0f;
	}
	if (field_0x90[1] < 0.0f)
	{
		field_0x90[1] = 0.0f;
	}
	else if (GetFoodValue(FOOD_TYPE_RESOURCE) < field_0x90[1])
	{
		field_0x90[1] = GetFoodValue(FOOD_TYPE_RESOURCE);
	}
	if (field_0x88 != NULL)
	{
		((FishRush*)field_0x88)->Density = field_0x90[1] / GetFoodValue(FOOD_TYPE_RESOURCE);
	}
	return true;
}

// BW1W120 0052d3b0 BW1M119 010dff40
bool32_t FishFarm::Save(GameOSFile& file)
{
	if (!MultiMapFixed::Save(file))
	{
		return false;
	}
	file.WriteSafe(villagers);
	file.WritePtr((GameThing*)town.Get());
	file.WriteIt(field_0x90[0]);
	file.WriteIt(field_0x90[1]);
	return true;
}

// BW1W120 0052d4f0 BW1M119 010dfcb0
bool32_t FishFarm::Load(GameOSFile& file)
{
	if (!MultiMapFixed::Load(file))
	{
		return false;
	}
	file.ReadSafe(villagers);
	file.ReadPtr((GameThing**)&town);
	file.ReadIt(field_0x90[0]);
	file.ReadIt(field_0x90[1]);
	return true;
}

// BW1W120 0052c6b0 BW1M119 010e1980
void FishFarm::DeleteDependancys()
{
	while (villagers.GetStart() != NULL)
	{
		villagers.GetStart()->payload->SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
	}
	Town* owner = town.Get();
	if (owner != NULL && owner->FishFarms.IsThisInList(this))
	{
		owner->FishFarms.Remove(this, true);
	}
	if (IsObjectInMap())
	{
		RemoveMapObject();
	}
	GGame::g_game->GameLists.FishFarms.Remove(this);
}

// BW1W120 0052c5c0 BW1M119 010e25a0
FishFarm::~FishFarm()
{
	if (field_0x88 != NULL)
	{
		delete (FishRush*)field_0x88;
		field_0x88 = NULL;
	}
	if (IsAvailable())
	{
		DeleteDependancys();
	}
}
