#include <math.h> /* For cos, sin */

#include <LH3DDivers.h>                              /* For class FishRush */
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DMem.h>    /* For LH3DMem */

#include "GameTimeConstants.h"
#include "FishFarm.h"
#include "FishFarmInfo.h"
#include "Landscape.h" /* For GLandscape */
#include "Town.h"
#include <Black/GameOSFile.h>
#include <Black/Game.h>
#include <Black/MaxFloat.h>
#include <Black/Utils.h>

// BW1W120 00c37bf4 BW1M119 011cf510 (LHCombined Release)
extern bool32_t caca_jc_bodge;

uint32_t FishFarm::GetSaveType()
{
	return GAME_THING_TYPE_PILE_FISH_FARM;
}

bool FishFarm::InteractsWithPhysicsObjects()
{
	return false;
}

RESOURCE_TYPE FishFarm::GetResourceType()
{
	return RESOURCE_TYPE_FOOD;
}

bool32_t FishFarm::CreatureMustAvoid(Creature* param_1)
{
	return false;
}

PlannedMultiMapFixed* FishFarm::ConvertToPlanned()
{
	return NULL;
}

uint32_t FishFarm::GetCreatureBeliefType()
{
	return CREATURE_BELIEF_TYPE_FIELD;
}

bool32_t FishFarm::CanBePoodOn(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::CanBePickedUpByCreature(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::CanBeStompedOnByCreature(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::CanBeGivenToVillager(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::CanBePutInAStoragePit(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::CanBeDestroyedByStoning(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::CanBeExaminedByCreature(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::CanBeEatenByCreature(Creature* param_1)
{
	return true;
}

bool32_t FishFarm::CanBeSleptNextToByCreature(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::IsBeingBuilt(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::NeedsRepair(Creature* param_1)
{
	return false;
}

bool32_t FishFarm::IsLockedInInteract()
{
	return true;
}

void FishFarm::Draw() {}

bool32_t FishFarm::ValidForLockedSelectProcess(GInterfaceStatus* param_1)
{
	return true;
}

bool32_t FishFarm::NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* param_1)
{
	return true;
}

bool32_t FishFarm::NetworkUnfriendlyEndLockedSelect()
{
	return false;
}

float FishFarm::Get2DRadius()
{
	return 5.0f;
}

float FishFarm::GetMeshRadius() const
{
	return 5.0f;
}

MapCoords FishFarm::GetArrivePos()
{
	return Pos;
}

char* FishFarm::GetDebugText()
{
	return "FishFarm:";
}

void FishFarm::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	MultiMapFixed::ToBeDeleted(delete_now);
}

float FishFarm::GetHeightForHandAboveInteractObject()
{
	return 5.0f;
}

GPlayer* FishFarm::GetPlayer()
{
	if (GetTown())
	{
		return GetTown()->GetPlayer();
	}
	return NULL;
}

MapCoords FishFarm::GetDoorPos()
{
	return Pos;
}

Town* FishFarm::GetTown()
{
	return town.Get();
}

void FishFarm::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	InitialiseIsFixedForMapList();
	MultiChildrenArray.size = 1;
	MultiChildrenArray.array = NEW(298) MultiChild[MultiChildrenArray.size];
	if (!IsInMagicHand() && !IsUnavailableOrFlying())
	{
		InsertMapObject();
	}

	LHPoint center;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, center);
	uint8_t* waterCount = (uint8_t*)LH3DMem::AllocClear(FISH_FARM_SHORE_DIRECTIONS);
	int      found = -1;
	float    radius = FISH_FARM_SHORE_RADIUS_STEP;
	LHPoint  pos;
	caca_jc_bodge = false;
	while (found == -1 && radius < FISH_FARM_SHORE_RADIUS_MAX)
	{
		for (int i = 0; i < FISH_FARM_SHORE_DIRECTIONS; i++)
		{
			float angle = (i * TWO_PI) / FISH_FARM_SHORE_DIRECTIONS;
			pos.x = cos(angle) * radius;
			pos.y = 0.0f;
			pos.z = sin(angle) * radius;
			pos += center;
			LH3DMapCoords mapCoords(pos.x, pos.z);
			if (LH3DIsland::GetAltitude(mapCoords) == 0.0f)
			{
				if (++waterCount[i] == FISH_FARM_SHORE_WATER_REPEATS)
				{
					found = i;
					break;
				}
			}
			else
			{
				waterCount[i] = 0;
			}
		}
		radius += FISH_FARM_SHORE_RADIUS_STEP;
	}
	caca_jc_bodge = true;
	if (found != -1)
	{
		field_0x88 = (FishFarm_field_0x88_t*)NEW(340) FishRush(&pos, NULL);
	}
	else
	{
		field_0x88 = NULL;
	}
	LH3DMem::Free(waterCount);
}

// BW1W120 00ccfc78
GFishFarmInfo GFishFarmInfo::Infos[FISH_FARM_INFO_LAST];

GBaseInfo* GFishFarmInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = FISH_FARM_INFO_LAST;
	return Infos;
}

// BW1W120 0052c330 BW1M119 010df160
GFishFarmInfo::~GFishFarmInfo() {}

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
